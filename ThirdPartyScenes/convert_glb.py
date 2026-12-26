"""ThirdPartyScenes/convert_glb.py - convert a small glTF binary (.glb) model to a USD asset with three levels
of detail, for the Horizon demo (Chapter 37).

Not part of any build: the way the models in this folder were made, and the way to make them again from the
downloads (THIRD_PARTY_NOTICES.md says where each came from). Plain Python 3, standard library only; no
Blender needed.

    python convert_glb.py <in.glb> <out.usda> <height in metres>

The model here, from ThirdPartyScenes/:

    python convert_glb.py Kenney/source/tree.glb Kenney/MiniArenaTree.usda 10

Plant it in the Horizon demo by saving the result as Assets/Scenes/Horizon/Broadleaf.usda (Chapter 37 section
10), or look at it on its own with `--demo USD --scene <path to the .usda>` (all three levels show at once
there). The palette it reads, Textures/colormap.png, must lie beside the .glb, where the file names it.

- Reads the first mesh of the file's first scene: positions, and indices as triangles. One mesh, one node,
  no node transform: what Kenney's kits export. Anything else stops with a message.
- Its texture is a palette (Kenney's colormap.png): every triangle takes the texel under the middle of its
  three texture coordinates, converted from sRGB to linear; the palette's shades are reduced to four colours
  (k-means, weighted by area), and the triangles of one colour become one material, listed as a GeomSubset.
  The flat pipeline the demo draws with has no textures (Chapter 37 section 2), so this is how the model
  keeps its colours, and four materials are four runs, where every shade would be a draw of its own.
- Scaled so it stands <height> metres tall, with its lowest point at y = -0.5: half a metre sinks into the
  ground, as the procedural props' plinths do.
- LOD0 is the model. LOD1 is the same model with its vertices clustered: every vertex moves to the average of
  the vertices in its cell of a grid an eighth of the height across, whose lines lie at whole multiples of
  that from the origin (y = 0, half a metre above the model's lowest point), and a triangle with two corners
  in one cell is dropped. LOD2 is two four-sided cones base to base around its bounds, in the area-weighted
  average of LOD0's colours.
- Keeps the material's doubleSided: a double-sided mesh is drawn with no culling (Chapter 11 section 7),
  which an open model needs (this one has holes where its parts meet) and which costs fragments; the
  proxy is closed and single-sided.
- Writes no normals: the importer gives every face its own (Chapter 14).
- Prints what it found: alpha mode, double-sidedness, triangle counts per level, the colours.
"""
import json
import math
import os
import struct
import sys
import zlib


def fail(message):
    raise SystemExit(f"convert_glb: {message}")


# --- glTF binary -------------------------------------------------------------------------------------------

def readGlb(path):
    data = open(path, "rb").read()
    if len(data) < 20:
        fail("too short to be a .glb")
    magic, version, length = struct.unpack_from("<III", data, 0)
    if magic != 0x46546C67 or version != 2 or length > len(data):
        fail("not a glTF 2.0 binary")
    chunks, offset = {}, 12
    while offset + 8 <= length:
        size, kind = struct.unpack_from("<II", data, offset)
        chunks[kind] = data[offset + 8:offset + 8 + size]
        offset += 8 + size
    if 0x4E4F534A not in chunks or 0x004E4942 not in chunks:
        fail("missing the JSON or the binary chunk")
    return json.loads(chunks[0x4E4F534A].decode("utf-8")), chunks[0x004E4942]


COMPONENTS = {5121: ("B", 1), 5123: ("H", 2), 5125: ("I", 4), 5126: ("f", 4)}
WIDTH = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}


def accessor(gltf, binary, index):
    a = gltf["accessors"][index]
    view = gltf["bufferViews"][a["bufferView"]]
    form, size = COMPONENTS[a["componentType"]]
    width = WIDTH[a["type"]]
    stride = view.get("byteStride", size * width)
    start = view.get("byteOffset", 0) + a.get("byteOffset", 0)
    if start + stride * (a["count"] - 1) + size * width > len(binary):
        fail(f"accessor {index} runs past the end of the buffer")
    values = []
    for i in range(a["count"]):
        item = struct.unpack_from("<" + form * width, binary, start + i * stride)
        values.append(item if width > 1 else item[0])
    return values


# --- PNG, 8 bits per channel, RGB or RGBA, not interlaced ---------------------------------------------------

def readPng(path):
    data = open(path, "rb").read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        fail(f"{path} is not a PNG")
    offset, idat, header = 8, b"", None
    while offset + 8 <= len(data):
        size, kind = struct.unpack_from(">I4s", data, offset)
        body = data[offset + 8:offset + 8 + size]
        if kind == b"IHDR":
            header = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            idat += body
        offset += 12 + size
    width, height, depth, colorType, _, _, interlace = header
    if depth != 8 or colorType not in (2, 6) or interlace != 0:
        fail(f"{path}: only 8-bit RGB or RGBA without interlacing is read here")
    channels = 3 if colorType == 2 else 4
    raw = zlib.decompress(idat)
    row = width * channels
    pixels, previous = [], bytearray(row)
    for y in range(height):
        kind = raw[y * (row + 1)]
        line = bytearray(raw[y * (row + 1) + 1:(y + 1) * (row + 1)])
        for x in range(row):
            left = line[x - channels] if x >= channels else 0
            up = previous[x]
            corner = previous[x - channels] if x >= channels else 0
            if kind == 1:
                line[x] = (line[x] + left) & 255
            elif kind == 2:
                line[x] = (line[x] + up) & 255
            elif kind == 3:
                line[x] = (line[x] + (left + up) // 2) & 255
            elif kind == 4:
                p = left + up - corner
                pa, pb, pc = abs(p - left), abs(p - up), abs(p - corner)
                line[x] = (line[x] + (left if pa <= pb and pa <= pc else up if pb <= pc else corner)) & 255
        pixels.append(bytes(line))
        previous = line
    return width, height, channels, pixels


def toLinear(value):
    c = value / 255.0
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


# --- Levels -------------------------------------------------------------------------------------------------

def area(points, triangle):
    a, b, c = (points[i] for i in triangle)
    u = [b[k] - a[k] for k in range(3)]
    v = [c[k] - a[k] for k in range(3)]
    n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
    return 0.5 * math.sqrt(sum(x * x for x in n))


def cluster(points, triangles, cell):
    """Vertex clustering: every vertex moves to the average of the vertices in its grid cell, and a triangle
    with two corners in one cell has no area left and goes."""
    cellOf, members = [], {}
    for p in points:
        key = tuple(math.floor(p[k] / cell) for k in range(3))
        cellOf.append(key)
        members.setdefault(key, []).append(p)
    index, newPoints = {}, []
    for key, group in members.items():
        index[key] = len(newPoints)
        newPoints.append(tuple(sum(p[k] for p in group) / len(group) for k in range(3)))
    newTriangles = []
    for triangle, color in triangles:
        corners = [index[cellOf[i]] for i in triangle]
        if len(set(corners)) == 3:
            newTriangles.append((corners, color))
    return newPoints, newTriangles


def reduce(colored, points, count):
    """At most `count` colours: Lloyd's k-means over the triangles' colours, weighted by area, started from
    the colour with the most area and then each time the one furthest from those chosen. A palette often
    shades one colour in many steps; each step would be a material, a run, and a draw of its own."""
    weights = {}
    for triangle, color in colored:
        weights[color] = weights.get(color, 0.0) + area(points, triangle)
    colors = sorted(weights)
    distance = lambda a, b: sum((a[k] - b[k]) ** 2 for k in range(3))
    centres = [max(colors, key=lambda c: weights[c])]
    while len(centres) < min(count, len(colors)):
        centres.append(max(colors, key=lambda c: min(distance(c, m) for m in centres)))
    for _ in range(20):
        groups = [[] for _ in centres]
        for c in colors:
            groups[min(range(len(centres)), key=lambda i: distance(c, centres[i]))].append(c)
        centres = [tuple(sum(weights[c] * c[k] for c in g) / sum(weights[c] for c in g) for k in range(3))
                   if g else centres[i] for i, g in enumerate(groups)]
    nearest = {c: tuple(round(x, 3) for x in min(centres, key=lambda m: distance(c, m))) for c in colors}
    return [(triangle, nearest[color]) for triangle, color in colored]


def edges(colored, points):
    """How many edges are not shared by exactly two triangles, after joining corners at the same place: 0
    for a closed surface, which can be drawn with back faces culled."""
    weld, count = {}, {}
    for triangle, _ in colored:
        keys = [weld.setdefault(tuple(round(x, 4) for x in points[i]), len(weld)) for i in triangle]
        for a, b in ((0, 1), (1, 2), (2, 0)):
            edge = (min(keys[a], keys[b]), max(keys[a], keys[b]))
            count[edge] = count.get(edge, 0) + 1
    return sum(1 for n in count.values() if n != 2)


def main():
    if len(sys.argv) != 4:
        fail("usage: python convert_glb.py <in.glb> <out.usda> <height in metres>")
    source, target, height = sys.argv[1], sys.argv[2], float(sys.argv[3])
    gltf, binary = readGlb(source)
    meshes = gltf.get("meshes", [])
    nodes = [gltf["nodes"][n] for n in gltf["scenes"][gltf.get("scene", 0)]["nodes"]]
    if len(meshes) != 1 or len(nodes) != 1 or any(k in nodes[0] for k in ("matrix", "rotation", "scale")):
        fail("expected one mesh on one node, with no transform")
    primitives = meshes[0]["primitives"]
    if len(primitives) != 1 or primitives[0].get("mode", 4) != 4:
        fail("expected one primitive of triangles")
    primitive = primitives[0]
    material = gltf["materials"][primitive["material"]]
    print(f"material {material.get('name')}: alphaMode {material.get('alphaMode', 'OPAQUE')}, "
          f"doubleSided {material.get('doubleSided', False)}")

    points = accessor(gltf, binary, primitive["attributes"]["POSITION"])
    uvs = accessor(gltf, binary, primitive["attributes"]["TEXCOORD_0"])
    flat = accessor(gltf, binary, primitive["indices"])
    triangles = [flat[i:i + 3] for i in range(0, len(flat), 3)]

    # The palette, one colour per triangle.
    image = gltf["images"][gltf["textures"][material["pbrMetallicRoughness"]["baseColorTexture"]["index"]]["source"]]
    width, height_px, channels, pixels = readPng(os.path.join(os.path.dirname(source), image["uri"]))
    colored = []
    for triangle in triangles:
        u = sum(uvs[i][0] for i in triangle) / 3.0
        v = sum(uvs[i][1] for i in triangle) / 3.0
        x = min(max(int(u % 1.0 * width), 0), width - 1)
        y = min(max(int(v % 1.0 * height_px), 0), height_px - 1)
        texel = pixels[y][x * channels:x * channels + 3]
        colored.append((triangle, tuple(round(toLinear(c), 3) for c in texel)))

    found = len({color for _, color in colored})
    colored = reduce(colored, points, 4)
    print(f"{found} palette colours, reduced to {len({c for _, c in colored})}; "
          f"{edges(colored, points)} edges not shared by two triangles")

    # Stand it `height` metres tall, centred on x and z, its lowest point half a metre below y = 0.
    low = [min(p[k] for p in points) for k in range(3)]
    high = [max(p[k] for p in points) for k in range(3)]
    scale = height / (high[1] - low[1])
    centre = [(low[k] + high[k]) / 2.0 for k in range(3)]
    points = [((p[0] - centre[0]) * scale, (p[1] - low[1]) * scale - 0.5, (p[2] - centre[2]) * scale) for p in points]
    radius = max(max(abs(p[0]), abs(p[2])) for p in points)

    colors = sorted({color for _, color in colored})
    names = {color: f"Color{i}" for i, color in enumerate(colors)}
    total = sum(area(points, t) for t, _ in colored)
    far = tuple(round(sum(area(points, t) * c[k] for t, c in colored) / total, 3) for k in range(3))

    lod1Points, lod1 = cluster(points, colored, height / 8.0)
    lod2Points = [(radius * math.cos(a), height * 0.45, -radius * math.sin(a))
                  for a in (math.pi / 4.0 + i * math.pi / 2.0 for i in range(4))]
    lod2Points += [(0.0, height - 0.5, 0.0), (0.0, -0.5, 0.0)]
    lod2 = []
    for i in range(4):
        j = (i + 1) % 4
        lod2.append(([i, j, 4], far))
        lod2.append(([j, i, 5], far))
    names[far] = "Far"

    root = os.path.splitext(os.path.basename(target))[0]

    def materialText(name, color):
        return f"""
        def Material "{name}"
        {{
            token outputs:surface.connect = </{root}/Materials/{name}/Surface.outputs:surface>

            def Shader "Surface"
            {{
                uniform token info:id = "UsdPreviewSurface"
                color3f inputs:diffuseColor = ({color[0]}, {color[1]}, {color[2]})
                float inputs:roughness = 0.8
                token outputs:surface
            }}
        }}"""

    doubleSided = material.get("doubleSided", False)

    def meshText(name, meshPoints, meshTriangles, twoSided):
        order = sorted(range(len(meshTriangles)), key=lambda i: names[meshTriangles[i][1]])
        meshTriangles = [meshTriangles[i] for i in order]
        text = f"""
    def Mesh "{name}"
    {{
        uniform token subdivisionScheme = "none"
        uniform bool doubleSided = {"true" if twoSided else "false"}
        int[] faceVertexCounts = [{", ".join("3" for _ in meshTriangles)}]
        int[] faceVertexIndices = [{", ".join(str(i) for t, _ in meshTriangles for i in t)}]
        point3f[] points = [{", ".join(f"({x:.4f}, {y:.4f}, {z:.4f})" for x, y, z in meshPoints)}]
        uniform token subsetFamily:materialBind:familyType = "nonOverlapping\""""
        for color in sorted({c for _, c in meshTriangles}, key=lambda c: names[c]):
            faces = ", ".join(str(i) for i, (_, c) in enumerate(meshTriangles) if c == color)
            text += f"""

        def GeomSubset "{names[color]}" (
            prepend apiSchemas = ["MaterialBindingAPI"]
        )
        {{
            uniform token elementType = "face"
            uniform token familyName = "materialBind"
            int[] indices = [{faces}]
            rel material:binding = </{root}/Materials/{names[color]}>
        }}"""
        return text + "\n    }"

    with open(target, "w") as f:
        f.write(f'#usda 1.0\n(\n    defaultPrim = "{root}"\n    metersPerUnit = 1\n    upAxis = "Y"\n)\n\n')
        f.write(f'def Xform "{root}"\n{{\n    def Scope "Materials"\n    {{')
        f.write("".join(materialText(names[c], c) for c in colors + [far]))
        f.write("\n    }\n")
        f.write(meshText("LOD0", points, colored, doubleSided))
        f.write(meshText("LOD1", lod1Points, lod1, doubleSided))
        f.write(meshText("LOD2", lod2Points, lod2, False))
        f.write("\n}\n")
    print(f"{target}: scale {scale:.4f}, {height} m tall, {2.0 * radius:.2f} m across; triangles "
          f"{len(colored)}, {len(lod1)}, {len(lod2)}; {len(colors)} colours {colors}; far colour {far}")


if __name__ == "__main__":
    main()
