# Assets/Scenes/make_bump_test.py
# Writes BumpTest.usda and RockTest.usda, the two scenes of Chapter 15's third page, and two of their pictures,
# Textures/OakBarkNormal.png and Textures/DomeHeights.png. Run it in Assets/Scenes/; it takes half a minute:
#     python make_bump_test.py
# Plain Python 3, standard library only. Not part of the build: what it writes is committed like any other asset.
# The rock's three pictures are not made here. They are cut out of ambientCG's Rock 045: see THIRD_PARTY_NOTICES.md.
import math, re, struct, zlib

import make_horizon_plants as plants   # it paints the oak's bark, and knows how deep it is

DEEP = 0.015   # metres from height 0 to height 1 of the oak's bark. A few places lie below 0 or above 1: 17.9 mm in all.
SHOWN = 1.0    # metres: the trunk and the boards show this much of the bark's picture, from its foot up


def write_png(path, kind, rows):
    """8 bits for each number: kind 0 is grey, kind 2 is red, green, blue. Every row says how it differs from the one above."""
    width = len(rows[0]) // (3 if kind == 2 else 1)
    data, above = bytearray(), bytes(len(rows[0]))
    for row in rows:
        data += b"\x02" + bytes((a - b) & 255 for a, b in zip(row, above))
        above = row
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + plants.png_chunk(b"IHDR", struct.pack(">IIBBBBB", width, len(rows), 8, kind, 0, 0, 0))
                + plants.png_chunk(b"IDAT", zlib.compress(bytes(data), 9)) + plants.png_chunk(b"IEND", b""))


def oak_heights():
    """The heights that make_horizon_plants.py paints the oak's bark from, 0 to 1, a row for each row of the picture."""
    caught, relief = [], plants.relief

    def look(heights):
        caught.append(heights)
        return relief(heights)

    plants.relief = look
    next(plants.oak_bark())   # it works out all heights before it paints the first row
    plants.relief = relief
    return caught[0]


def bark_normals(heights):
    """The bark's true normals: x to the right, y up the picture, each n * 0.5 + 0.5. Only for the part that is shown, and
    a little more. The rest stays flat, and so the file stays small."""
    width, height = plants.BARK_W, plants.BARK_H
    across, down = plants.BARK_WIDE / width, plants.BARK_HIGH / height   # metres from texel to texel
    first = int(height * (1.0 - SHOWN / plants.BARK_HIGH)) - 16
    rows = [bytes((128, 128, 255)) * width] * first
    for y in range(first, height):
        row, above, below = heights[y], heights[y - 1], heights[(y + 1) % height]
        texels = bytearray()
        for x in range(width):
            right = DEEP * (row[(x + 1) % width] - row[x - 1]) / (2.0 * across)
            up = DEEP * (above[x] - below[x]) / (2.0 * down)
            texels += bytes(int((n * 0.5 + 0.5) * 255.0 + 0.5) for n in plants.normalize((-right, -up, 1.0)))
        rows.append(bytes(texels))
    return rows


def dome(x, y):
    """How high the sixteen half balls of Bumps.png are, 0 to 255: each is 28 texels round and 28 texels high."""
    u, v = (x % 64 - 31.5) / 28.0, (y % 64 - 31.5) / 28.0
    return round(255.0 * math.sqrt(max(0.0, 1.0 - u * u - v * v)))


# --- The scenes ----------------------------------------------------------------------------------------------------

def number(x):
    text = f"{x:.6f}".rstrip("0").rstrip(".")
    return "0" if text in ("", "-0") else text


def numbers(rows):
    return ", ".join("(" + ", ".join(number(x) for x in row) + ")" for row in rows)


def material(scene, name, color, normal=None, raw=False, roughness=0.8):
    """A UsdPreviewSurface. `color` is three numbers, or a picture; a `raw` picture holds numbers and no color."""
    home = f"/{scene}/Materials/{name}"
    picture = isinstance(color, str)
    text = f"""
        def Material "{name}"
        {{
            token outputs:surface.connect = <{home}/Surface.outputs:surface>

            def Shader "Surface"
            {{
                uniform token info:id = "UsdPreviewSurface"
"""
    if picture:
        text += f"                color3f inputs:diffuseColor.connect = <{home}/Color.outputs:rgb>\n"
    else:
        text += f"                color3f inputs:diffuseColor = ({', '.join(number(c) for c in color)})\n"
    text += f"                float inputs:roughness = {number(roughness)}\n"
    if normal:
        text += f"                normal3f inputs:normal.connect = <{home}/Normal.outputs:rgb>\n"
    text += "                token outputs:surface\n            }\n"

    def texture(shader, path, space, more=""):
        return f"""
            def Shader "{shader}"
            {{
                uniform token info:id = "UsdUVTexture"
                asset inputs:file = @{path}@
                token inputs:sourceColorSpace = "{space}"
                token inputs:wrapS = "repeat"
                token inputs:wrapT = "repeat"
{more}                float2 inputs:st.connect = <{home}/TexCoord.outputs:result>
                float3 outputs:rgb
            }}
"""

    if picture:
        text += texture("Color", color, "raw" if raw else "sRGB")
    if normal:
        text += texture("Normal", normal, "raw", "                float4 inputs:scale = (2, 2, 2, 1)\n"
                                                 "                float4 inputs:bias = (-1, -1, -1, 0)\n")
    if picture or normal:
        text += """
            def Shader "TexCoord"
            {
                uniform token info:id = "UsdPrimvarReader_float2"
                string inputs:varname = "st"
                float2 outputs:result
            }
"""
    return text + "        }\n"


def mesh(scene, name, worn, faces, points, uvs=None, normals=None):
    text = f"""
    def Mesh "{name}" (
        prepend apiSchemas = ["MaterialBindingAPI"]
    )
    {{
        int[] faceVertexCounts = [{', '.join(str(len(face)) for face in faces)}]
        int[] faceVertexIndices = [{', '.join(str(i) for face in faces for i in face)}]
        point3f[] points = [{numbers(points)}]
"""
    if normals:
        text += f'        normal3f[] normals = [{numbers(normals)}] (\n            interpolation = "vertex"\n        )\n'
    if uvs:
        text += f'        texCoord2f[] primvars:st = [{numbers(uvs)}] (\n            interpolation = "vertex"\n        )\n'
    return text + f"""        uniform token subdivisionScheme = "none"
        rel material:binding = </{scene}/Materials/{worn}>
    }}
"""


def board(scene, name, worn, left, bottom, width, height, picture):
    """An upright board that faces +Z. One picture covers `picture` metres of it, from its lower left corner on."""
    right, top, u, v = left + width, bottom + height, width / picture[0], height / picture[1]
    return mesh(scene, name, worn, [(0, 1, 2, 3)], [(left, bottom, 0), (right, bottom, 0), (right, top, 0), (left, top, 0)],
                [(0, 0), (u, 0), (u, v), (0, v)])


def trunk(scene, x, z, height, girth, picture, sides=32):
    """An upright trunk, `girth` metres round, and the cut on top of it. The picture lies on it as on a board."""
    radius = 0.5 * girth / sides / math.sin(math.pi / sides)   # its flat sides together are `girth` wide
    turns = [i / sides for i in range(sides + 1)]
    ring = [(math.sin(2.0 * math.pi * t), math.cos(2.0 * math.pi * t)) for t in turns]
    points = [(x + radius * a, y, z + radius * b) for y in (0.0, height) for a, b in ring]
    uvs = [(t * girth / picture[0], y / picture[1]) for y in (0.0, height) for t in turns]
    n = sides + 1
    return (mesh(scene, "OakTrunk", "Bark", [(i, i + 1, i + 1 + n, i + n) for i in range(sides)], points, uvs,
                 [(a, 0.0, b) for _ in range(2) for a, b in ring])
            + mesh(scene, "OakTrunkTop", "Wood", [(sides, i, i + 1) for i in range(sides - 1)] + [(sides, sides - 1, 0)],
                   points[n:n + sides] + [(x, height, z)]))


def camera(name, x, y, z, down):
    return f"""
    def Camera "{name}"
    {{
        float focalLength = 35
        float verticalAperture = 24
        float2 clippingRange = (0.05, 100)
        double3 xformOp:translate = ({number(x)}, {number(y)}, {number(z)})
        float xformOp:rotateX = {number(-down)}
        uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:rotateX"]
    }}
"""


def floor(scene, x):
    return mesh(scene, "Floor", "Floor", [(0, 1, 2, 3)], [(x - 6, 0, 6), (x + 6, 0, 6), (x + 6, 0, -6), (x - 6, 0, -6)])


def refuse_doubles(text):
    """Two things with the same path, a camera and a mesh say. TinyUSDZ finds only the first of them, so the second gets the
    first one's material, or none. Nobody says so when the file is opened, and so it is said here."""
    path, taken = [], set()
    for indent, name in re.findall(r'^( *)def \w+ "(\w+)"', text, re.MULTILINE):
        path[len(indent) // 4:] = [name]
        if tuple(path) in taken:
            raise SystemExit("/" + "/".join(path) + " is there twice. Nothing was written.")
        taken.add(tuple(path))


def write_scene(name, about, materials, rest):
    lines = "".join(f"    # {line}\n" for line in about)
    text = (f'#usda 1.0\n(\n    defaultPrim = "{name}"\n    metersPerUnit = 1\n    upAxis = "Y"\n)\n\n'
            f'def Xform "{name}"\n{{\n{lines}\n    def Scope "Materials"\n    {{' + "".join(materials) + "    }\n"
            + "".join(rest) + "}\n")
    refuse_doubles(text)
    with open(name + ".usda", "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


def main():
    write_png("Textures/DomeHeights.png", 0, [bytes(dome(x, y) for x in range(256)) for y in range(256)])
    write_png("Textures/OakBarkNormal.png", 2, bark_normals(oak_heights()))

    # The page has the sun 20 degrees high, at an azimuth of 70 and of 290, so nothing 1 m high throws its shadow further back
    # than 0.94 m. The trunk stands behind that line, and no shadow falls on what the page looks at. And each camera has its
    # things between 30 and 74 % of the width, because panels cover the rest in a window of 1280 pixels.
    bark, true = "Horizon/Plants/Textures/oakbark.png", "Textures/OakBarkNormal.png"
    size, domes = (plants.BARK_WIDE, plants.BARK_HIGH), (0.256, 0.256)
    write_scene("BumpTest", ["Written by make_bump_test.py for Chapter 15. An oak's trunk, 1.5 m round, and two boards with the same",
                             "bark. BarkPainted brings the normals that the bark was painted from; OakTrunk and BarkGuess have only",
                             "its color.",
                             "Further right two small boards with sixteen half balls each: DomesGiven brings their normals, too, and",
                             "DomesHeights only their heights, as a color. One texel of theirs is 1 mm."],
                [material("BumpTest", "Bark", bark), material("BumpTest", "BarkPainted", bark, true),
                 material("BumpTest", "DomesGiven", "Textures/DomeHeights.png", "Textures/Bumps.png", raw=True),
                 material("BumpTest", "DomesHeights", "Textures/DomeHeights.png", raw=True),
                 material("BumpTest", "Wood", (0.42, 0.30, 0.18)), material("BumpTest", "Floor", (0.3, 0.3, 0.3), roughness=0.9)],
                [camera("Trunk", 0.6, 0.62, 2.2, 2), camera("Domes", 5.249, 0.628, 1.02, 0), floor("BumpTest", 2.5),
                 trunk("BumpTest", 0.0, -1.25, SHOWN, 1.5, size),
                 board("BumpTest", "BarkPainted", "BarkPainted", 0.42, 0.0, 0.4, SHOWN, size),
                 board("BumpTest", "BarkGuess", "Bark", 0.85, 0.0, 0.4, SHOWN, size),
                 board("BumpTest", "DomesGiven", "DomesGiven", 5.0, 0.5, *domes, domes),
                 board("BumpTest", "DomesHeights", "DomesHeights", 5.286, 0.5, *domes, domes)])

    color, normal, heights = (f"Textures/Rock045{part}.png" for part in ("Color", "Normal", "Height"))
    write_scene("RockTest", ["Written by make_bump_test.py for Chapter 15. One real rock on three boards. Somebody took many photographs",
                             "of it and worked out its shape from them. RockMeasured has the color and the measured normals, RockHeights",
                             "the measured heights in place of a color, and RockColor only the color. The picture covers 1.2 m."],
                [material("RockTest", "RockMeasured", color, normal, roughness=0.9),
                 material("RockTest", "RockHeights", heights, raw=True, roughness=0.9),
                 material("RockTest", "RockColor", color, roughness=0.9), material("RockTest", "Floor", (0.3, 0.3, 0.3), roughness=0.9)],
                [camera("Rocks", 0.71, 0.7, 2.9, 2), floor("RockTest", 0.78)]
                + [board("RockTest", name, name, left, 0.0, 0.5, 1.2, (1.2, 1.2))
                   for name, left in (("RockMeasured", 0.0), ("RockHeights", 0.53), ("RockColor", 1.06))])


if __name__ == "__main__":
    main()
