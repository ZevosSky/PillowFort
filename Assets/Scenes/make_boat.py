# Assets/Scenes/make_boat.py
# Writes the sea's boat (Chapter 32): Boat.usda, a small open working boat with a wheelhouse, and the nine
# pictures it wears, Textures/Boat*.png. Run once, from Assets/Scenes/:
#     python make_boat.py [--no-pictures]
# Plain Python 3, standard library only. Not part of the build: what it writes is committed. It takes half a
# minute, nearly all of it for the pictures; --no-pictures leaves them as they are, while you change the shape.
#
# Y-up and in metres. Three meshes with one material each: the hull with what hangs on it, the deck with what
# stands on it, and the cabin. No normals are authored, so the importer gives every face its own (Chapter 14),
# which suits a hull of flat plates. A mast, a rope and a tyre are made of flat faces, too: their normal maps
# tilt the light across each face as the round thing would.
#
# The order: tools, the boat's lines, noise, pictures, shapes, paint; then the hull, the deck and the cabin,
# each with its painters, its pictures and its shape.

import math
import os
import random
import struct
import sys
import time
import zlib

NO_PICTURES = "--no-pictures" in sys.argv
rng = random.Random(32)


# --- Pictures ---------------------------------------------------------------------------------------------

def write_png(path, width, height, rows):
    """An 8-bit RGB PNG. `rows` has the bytes of each row, the top one first: that is t = 1 of a texture
    coordinate. Every row is stored as what changes from its left neighbour or from the row above, whichever is
    less: zlib packs that better."""
    byte = [d & 255 for d in range(256)] + [d & 255 for d in range(-255, 0)]     # a difference, as a byte
    size = [min(d & 255, -d & 255) for d in range(256)]                          # how far from 0 it is
    packed, above = bytearray(), bytes(3 * width)
    for row in rows:
        left = bytes(map(byte.__getitem__, map(int.__sub__, row, bytes(3) + row[:-3])))
        up = bytes(map(byte.__getitem__, map(int.__sub__, row, above)))
        packed += b"\x01" + left if sum(map(size.__getitem__, left)) < sum(map(size.__getitem__, up)) else b"\x02" + up
        above = row
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(bytes(packed), 9)) + chunk(b"IEND", b""))


def srgb(linear):
    """A linear colour component, 0 to 1, as the byte of a colour picture."""
    c = max(0.0, min(1.0, linear))
    return 255.0 * (12.92 * c if c <= 0.0031308 else 1.055 * c ** (1.0 / 2.4) - 0.055)


# --- Writing USD ------------------------------------------------------------------------------------------

def material(root, name, color, roughness, metallic=0.0, pictures=None):
    """One UsdPreviewSurface. `pictures` may have "color" (sRGB), "normal" (a tangent-space normal map, linear) and
    "orm" (linear: red the occlusion, green the roughness, blue the metal). A picture takes the place of the
    number: nothing is written beside a connection (Chapter 15)."""
    pictures = pictures or {}
    at = f"/{root}/Materials/{name}"
    def texture(node, file, space, extra=""):
        return f"""

            def Shader "{node}"
            {{
                uniform token info:id = "UsdUVTexture"
                asset inputs:file = @{file}@
                token inputs:sourceColorSpace = "{space}"
                token inputs:wrapS = "repeat"
                token inputs:wrapT = "repeat"{extra}
                float2 inputs:st.connect = <{at}/TexCoord.outputs:result>
                float outputs:r
                float outputs:g
                float outputs:b
                float3 outputs:rgb
            }}"""
    lines = ['uniform token info:id = "UsdPreviewSurface"']
    lines.append(f"color3f inputs:diffuseColor.connect = <{at}/Color.outputs:rgb>" if "color" in pictures
                 else f"color3f inputs:diffuseColor = {color}")
    if "orm" in pictures:
        lines += [f"float inputs:occlusion.connect = <{at}/Orm.outputs:r>",
                  f"float inputs:roughness.connect = <{at}/Orm.outputs:g>",
                  f"float inputs:metallic.connect = <{at}/Orm.outputs:b>"]
    else:
        lines += [f"float inputs:roughness = {roughness}", f"float inputs:metallic = {metallic}"]
    if "normal" in pictures:
        lines.append(f"normal3f inputs:normal.connect = <{at}/Normal.outputs:rgb>")
    lines.append("token outputs:surface")
    body = "\n                ".join(lines)
    nodes = ""
    if "color" in pictures:
        nodes += texture("Color", pictures["color"], "sRGB")
    if "orm" in pictures:
        nodes += texture("Orm", pictures["orm"], "raw")
    if "normal" in pictures:
        nodes += texture("Normal", pictures["normal"], "raw", """
                float4 inputs:scale = (2, 2, 2, 1)
                float4 inputs:bias = (-1, -1, -1, 0)""")
    if pictures:
        nodes += """

            def Shader "TexCoord"
            {
                uniform token info:id = "UsdPrimvarReader_float2"
                string inputs:varname = "st"
                float2 outputs:result
            }"""
    return f"""
        def Material "{name}"
        {{
            token outputs:surface.connect = <{at}/Surface.outputs:surface>

            def Shader "Surface"
            {{
                {body}
            }}{nodes}
        }}"""


def mesh(root, name, points, faces, materialName, uvs=None):
    """One Mesh, without normals. `uvs`, if given, has one list per face with one (s, t) per corner; t = 0 is the bottom
    row of a picture."""
    counts = ", ".join(str(len(face)) for face in faces)
    indices = ", ".join(str(i) for face in faces for i in face)
    pointText = ", ".join(f"({x:.4f}, {y:.4f}, {z:.4f})" for x, y, z in points)
    st = ""
    if uvs:
        st = "\n        texCoord2f[] primvars:st = [" + ", ".join(f"({s:.4f}, {t:.4f})" for face in uvs for s, t in face) \
             + '] (\n            interpolation = "faceVarying"\n        )'
    return f"""
    def Mesh "{name}" (
        prepend apiSchemas = ["MaterialBindingAPI"]
    )
    {{
        uniform token subdivisionScheme = "none"
        int[] faceVertexCounts = [{counts}]
        int[] faceVertexIndices = [{indices}]
        point3f[] points = [{pointText}]{st}
        rel material:binding = </{root}/Materials/{materialName}>
    }}"""


def write(fileName, root, materials, meshes):
    with open(fileName, "w", newline="\n") as f:
        f.write(f'#usda 1.0\n(\n    defaultPrim = "{root}"\n    metersPerUnit = 1\n    upAxis = "Y"\n)\n\n')
        f.write(f'def Xform "{root}"\n{{\n    def Scope "Materials"\n    {{')
        f.write("".join(materials))
        f.write("\n    }\n")
        f.write("".join(meshes))
        f.write("\n}\n")


# --- Small tools ------------------------------------------------------------------------------------------

def add(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def scale(a, s): return (a[0] * s, a[1] * s, a[2] * s)
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def mix(a, b, t): return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t)
def length(a): return math.sqrt(dot(a, a))
def normalize(a): return scale(a, 1.0 / length(a))


def ramp(low, high, x):
    """0 up to `low`, 1 from `high` on, smooth between them. With `low` above `high` it falls instead."""
    t = max(0.0, min(1.0, (x - low) / (high - low)))
    return t * t * (3.0 - 2.0 * t)


# --- The boat's lines ---------------------------------------------------------------------------------------
# The origin is the boat's centre of mass, low in the hull: the keel is 0.25 m below it and the deck 0.85 m
# above. The bow points along -Z, the way a camera looks. The hull is the deck's outline joined to a
# narrower, flat bottom: seven side panels, the deck, and the bottom. Every face is listed counter-clockwise
# seen from outside.
deck = [(-1.2, 3.0), (1.2, 3.0), (1.2, 0.0), (1.0, -1.8), (0.0, -3.2), (-1.0, -1.8), (-1.2, 0.0)]
bottom = [(x * 0.7, z if z > -3.0 else -2.4) for x, z in deck]
hullPoints = [(x, 0.85, z) for x, z in deck] + [(x, -0.25, z) for x, z in bottom]
n = len(deck)
sides = [[i, n + i, n + (i + 1) % n, (i + 1) % n] for i in range(n)]
deckFace = [i for i in range(n)]                   # the outline runs counter-clockwise seen from above
bottomFace = [n + i for i in range(n)][::-1]       # so the bottom, seen from below, is the reverse


# A low wall, the bulwark, stands on the deck's edge and leans out a little. Its foot follows the deck's corners,
# but the rail on its head is one smooth curve, and it rises toward the bow: that line, the sheer, makes a boat
# of the box.

def sheer(z):
    """How high the bulwark is."""
    return 0.22 + 0.36 * (max(0.0, 1.2 - z) / 4.5) ** 2 + 0.05 * (max(0.0, z - 1.2) / 1.8) ** 2


def curve(t):
    """The rail seen from above, from the straight side (t = 0) round the shoulder to the stem (t = 1): a Bezier curve."""
    a, b, c, d = (1.0 - t) ** 3, 3.0 * t * (1.0 - t) ** 2, 3.0 * t * t * (1.0 - t), t ** 3
    return (1.23 * (a + b) + 1.10 * c + 0.045 * d, 0.9 * a - 1.55 * b - 2.2 * c - 3.36 * d)


def lengths(line):
    """How far every point of a line is from its first, along the line."""
    far = [0.0]
    for a, b in zip(line, line[1:]):
        far.append(far[-1] + math.dist(a, b))
    return far


# One side, from the stern to the stem, as (x, z): the rail in small steps, then the points where the bulwark's
# flat pieces meet, on the deck's edge and on the rail.
railCurve = [(1.23, 3.03 - 0.02 * i) for i in range(106)] + [curve(i / 200.0) for i in range(1, 201)]
halfFeet = [(1.2, 3.0), (1.2, 1.5), (1.2, 0.0), (1.1333, -0.6), (1.0667, -1.2), (1.0, -1.8),
            (0.8, -2.08), (0.6, -2.36), (0.4, -2.64), (0.2, -2.92), (0.04, -3.144)]
halfHeads = [min(railCurve, key=lambda p: math.dist(p, foot)) for foot in halfFeet]
halfHeads[0], halfHeads[-1] = railCurve[0], railCurve[-1]
halfFar = lengths(halfHeads)
RAIL = halfFar[-1]                                 # the rail's length


def alongRail(z):
    """Where a place on the boat's side is, in metres along the rail from the stern."""
    i = min(range(len(railCurve)), key=lambda k: abs(railCurve[k][1] - z))
    return lengths(railCurve[:i + 1])[-1]


TYRES = (2.10, 0.45, -1.25)                        # where a tyre hangs on either side, z
CLEAT = 2.36                                       # where the mooring rope is made fast on the rail, z
HUNG = [alongRail(z) for z in TYRES]
SCUPPERS = (0.62, 2.15, 3.70)                      # openings in the bulwark that let water off the deck, along the rail
MAST, PIPE = (0.0, 0.34), (-0.30, -0.62)           # on the roof, x and z


# --- Noise ------------------------------------------------------------------------------------------------
# Fields as large as a picture, about -1 to 1, that fit onto themselves at all four edges.

WIDTH, HEIGHT = 1024, 512       # texels of every picture of the boat


def noise(across, up, layers):
    """Random numbers on a coarse grid of `across` x `up`, drawn large and smooth; then the same twice as fine and
    half as strong, and so on. A grid that is finer one way than the other gives streaks."""
    total = [[0.0] * WIDTH for _ in range(HEIGHT)]
    strength, sumOfAll = 1.0, sum(0.5 ** i for i in range(layers))
    for _ in range(layers):
        grid = [[rng.uniform(-1.0, 1.0) * strength / sumOfAll for _ in range(across)] for _ in range(up)]
        def places(count, texels):       # for each texel the two grid points beside it, and how far it is between them
            for i in range(texels):
                f = i * count / texels
                yield int(f), (int(f) + 1) % count, ramp(0.0, 1.0, f % 1.0)
        columns = list(places(across, WIDTH))
        wide = [[row[a] + (row[b] - row[a]) * t for a, b, t in columns] for row in grid]
        for y, (a, b, t) in enumerate(places(up, HEIGHT)):
            total[y] = [s + p + (q - p) * t for s, p, q in zip(total[y], wide[a], wide[b])]
        across, up, strength = across * 2, up * 2, strength * 0.5
    return total


cloud = salt = grain = drips = flakes = None
if not NO_PICTURES:
    cloud = noise(8, 4, 5)        # lumps, from a metre down to a few centimetres
    salt = noise(256, 128, 2)     # grit
    grain = noise(6, 110, 4)      # wood: long streaks along a picture's rows
    drips = noise(240, 5, 3)      # what has run down: streaks along its columns
    flakes = noise(44, 22, 4)     # where paint comes off
ALL, DOWN = WIDTH - 1, HEIGHT - 1     # a field's row is field[y & DOWN], and its texel row[x & ALL]
tones = [rng.uniform(0.93, 1.05) for _ in range(64)]     # no two boards have quite the same


# --- Pictures in pieces -----------------------------------------------------------------------------------

class Piece:
    """A rectangle of the three pictures: its left edge, its top, its size in texels, and what its painter
    measures it in, `wide` by `high`. `at` turns such a place into a texture coordinate."""

    def __init__(self, x, y, w, h, wide, high):
        self.x, self.y, self.w, self.h, self.wide, self.high = x, y, w, h, wide, high

    def at(self, u, v):
        return ((self.x + u / self.wide * self.w) / WIDTH, 1.0 - (self.y + (1.0 - v / self.high) * self.h) / HEIGHT)


SRGB = [round(srgb(i / 2047.0)) for i in range(4096)]     # by int(colour * 2047), so that nothing over 1 falls out
PAD = 4                                                   # texels painted beyond a piece's edges, for the smaller mip levels


class Atlas:
    """The three pictures of one material: colour, normal map, and occlusion with roughness and metal. They are
    painted together, piece by piece; where a piece lies is laid out by hand."""

    def __init__(self, name, ground):
        self.name = name
        self.color = [bytearray(bytes(SRGB[int(c * 2047)] for c in ground) * WIDTH) for _ in range(HEIGHT)]
        self.normal = [bytearray(b"\x80\x80\xff" * WIDTH) for _ in range(HEIGHT)]
        self.orm = [bytearray(b"\xff\x99\x00" * WIDTH) for _ in range(HEIGHT)]

    def paint(self, x, y, w, h, wide, high, painter, bend=None, dense=None):
        """Paints a piece. painter(v, y) gives the painter of one row of texels, and that one gives, for (u, x), the
        colour, how open the place is to the sky, roughness, metal, and its height in metres. The heights
        become the normal map; `dense` is the texels in a metre, where `wide` is not in metres. `bend` tilts it
        besides, for a round thing: see `rounded`, `turned` and `bentRail`."""
        piece = Piece(x, y, w, h, wide, high)
        if NO_PICTURES:
            return piece
        columns = [(i, (i + 0.5 - x) / w * wide) for i in (range(WIDTH) if w == WIDTH else range(x - PAD, x + w + PAD))]
        rows = [(j, (1.0 - (j + 0.5 - y) / h) * high) for j in range(y - PAD, y + h + PAD)]
        first, heights = 3 * columns[0][0], []
        for j, v in rows:
            texel, line, color, orm = painter(v, j), [], bytearray(), bytearray()
            for i, u in columns:
                (r, g, b), sky, rough, metal, z = texel(u, i)
                color.extend((SRGB[int(r * 2047)], SRGB[int(g * 2047)], SRGB[int(b * 2047)]))
                orm.extend((int(sky * 255.0), int(max(0.04, min(0.95, rough)) * 255.0), int(metal * 255.0)))
                line.append(z)
            heights.append(line)
            if 0 <= j < HEIGHT:
                self.color[j][first:first + len(color)] = color
                self.orm[j][first:first + len(orm)] = orm
        half = (dense or w / wide) / 2.0
        along, across = bend or (None, None)
        bends = [along(u) if along else 0.0 for i, u in columns]
        for k, (j, v) in enumerate(rows):
            if not 0 <= j < HEIGHT:
                continue
            here, above, below = heights[k], heights[max(k - 1, 0)], heights[min(k + 1, len(heights) - 1)]
            slopeV, share = across(v) if across else (0.0, 0.0)
            line = bytearray()
            for a, b, c, d, slope in zip(here[:1] + here[:-1], here[1:] + here[-1:], above, below, bends):
                nx, ny = slope * share - (b - a) * half, slopeV - (c - d) * half
                n = 127.0 / math.sqrt(nx * nx + ny * ny + 1.0)
                line.extend((int(128.5 + nx * n), int(128.5 + ny * n), int(128.5 + n)))
            self.normal[j][first:first + len(line)] = line
        return piece

    def write(self):
        files = {}
        for kind, rows in (("color", self.color), ("normal", self.normal), ("orm", self.orm)):
            files[kind] = f"Textures/Boat{self.name}{kind.capitalize()}.png"
            if not NO_PICTURES:
                write_png(files[kind], WIDTH, HEIGHT, [bytes(row) for row in rows])
        return files


# A bend is two functions: the slope along a piece at u, and at v the slope up it with the share of the first.

def arc(sides, place):
    """The slope that makes one face of a prism with so many sides look round, at a place 0 to 1 across the face: there
    the circle's normal has the sine (2 place - 1) sin(180 / sides)."""
    s = max(-0.95, min(0.95, (2.0 * place - 1.0) * math.sin(math.pi / sides)))
    return s / math.sqrt(1.0 - s * s)


def rounded(sides):
    """For a strip that goes round a bar, a rope or a pipe with so many sides."""
    return None, lambda v: (arc(sides, v), 0.0)


def turned(profile, segments, closed=0.0):
    """For a piece of `lathe`: one of the segments round the axis, with the profile's faces above one another, each 1
    high. It rounds off the edges between the faces and those between the segments. `closed`: how far the first
    and the last face turn away from faces that are not there."""
    ways = [(b[0] - a[0], b[1] - a[1]) for a, b in zip(profile, profile[1:])]
    angles = [math.atan2(up, out) for out, up in ways]
    turns = [closed] + [(b - a + math.pi) % (2.0 * math.pi) - math.pi for a, b in zip(angles, angles[1:])] + [closed]
    def across(v):
        i = max(0, min(len(ways) - 1, int(v)))
        f = max(0.0, min(1.0, v - i))
        return math.tan(0.5 * (turns[i + 1] * f - turns[i] * (1.0 - f))), ways[i][1] / math.hypot(*ways[i])
    return lambda u: arc(segments, u), across


def bentRail(way):
    """For the bulwark, outside (way 1) or inside (-1): it hides the edges between the flat pieces. At an edge the light
    falls as if the surface already looked halfway to the next piece."""
    ways = [math.atan2(a[0] - b[0], a[1] - b[1]) for a, b in zip(halfHeads, halfHeads[1:])]
    turns = [0.0] + [b - a for a, b in zip(ways, ways[1:])] + [0.0]
    def along(u):
        i = max(0, min(len(ways) - 1, sum(f <= u for f in halfFar) - 1))
        f = max(0.0, min(1.0, (u - halfFar[i]) / (halfFar[i + 1] - halfFar[i])))
        return math.tan(0.5 * (turns[i + 1] * f - turns[i] * (1.0 - f)))
    return along, lambda v: (0.0, way)


# --- Shapes -----------------------------------------------------------------------------------------------

UP = (0.0, 1.0, 0.0)


class Shape:
    """Points, and faces with a texture coordinate at every corner, counter-clockwise seen from outside."""

    def __init__(self):
        self.points, self.known, self.faces, self.uvs = [], {}, [], []
        self.place = None                       # if it is set, it moves what is built at the origin to its place

    def face(self, corners, uvs):
        indices = []
        for p in corners:
            key = tuple(round(c, 4) + 0.0 for c in (self.place(p) if self.place else p))
            if key not in self.known:
                self.known[key] = len(self.points)
                self.points.append(key)
            indices.append(self.known[key])
        self.faces.append(indices)
        self.uvs.append(list(uvs))

    def triangles(self):
        return sum(len(face) - 2 for face in self.faces)


def board(shape, strip, a, b, c, d, low=0.0, high=1.0, start=None):
    """A four-sided face that wears a strip of wood or iron: its longer way along the strip, from a random place on, and its
    shorter way across the strip, from `low` to `high`. With a `start`, the way from a to b goes along the strip."""
    if start is None:
        if length(sub(a, b)) + length(sub(c, d)) < length(sub(b, c)) + length(sub(d, a)):
            a, b, c, d = b, c, d, a
        start = rng.uniform(0.0, strip.wide if strip.w == WIDTH else strip.wide - length(sub(b, a)))
    ahead = normalize(sub(b, a))
    shape.face([a, b, c, d], [strip.at(start + dot(sub(p, a), ahead), v) for p, v in ((a, low), (b, low), (c, high), (d, high))])


def solid(shape, strip, low, high, skip=""):
    """A body with six sides between two rings of four corners each, both counter-clockwise seen from the end of
    `high`. `skip` leaves sides out: 0 to 3 by their first corner, s the start (low), e the end (high)."""
    for i in range(4):
        if str(i) not in skip:
            j = (i + 1) % 4
            board(shape, strip, low[i], low[j], high[j], high[i])
    if "s" not in skip:
        board(shape, strip, *low[::-1])
    if "e" not in skip:
        board(shape, strip, *high)


def block(shape, strip, x0, x1, y0, y1, z0, z1, skip="s"):
    """An upright box. Its sides: 0 aft, 1 starboard, 2 forward, 3 port, s the bottom, e the top."""
    ring = [(x0, z1), (x1, z1), (x1, z0), (x0, z0)]
    solid(shape, strip, [(x, y0, z) for x, z in ring], [(x, y1, z) for x, z in ring], skip)


def beam(shape, strip, a, b, wide, high, up=UP, end=None, skip=""):
    """A straight bar from a to b, `wide` across and `high` along `up`; `end` gives the two at b if they differ. Its
    sides, looking from a to b: 0 right, 1 under, 2 left, 3 on top."""
    ahead = normalize(sub(b, a))
    side = normalize(cross(ahead, up))
    top = cross(side, ahead)
    def ring(p, w, h):
        return [add(p, add(scale(top, s * h / 2.0), scale(side, r * w / 2.0))) for s, r in ((1, 1), (-1, 1), (-1, -1), (1, -1))]
    solid(shape, strip, ring(a, wide, high), ring(b, *(end or (wide, high))), skip)


def circle(centre, right, up, radius, sides, turn=0.5):
    """The corners of a regular polygon, counter-clockwise for who sees `right` on the right and `up` above."""
    angles = [2.0 * math.pi * (k + turn) / sides for k in range(sides)]
    return [add(centre, add(scale(right, radius * math.cos(a)), scale(up, radius * math.sin(a)))) for a in angles]


def disc(shape, piece, corners, u, v, across, up):
    """A flat round face; it wears an oval of a piece round (u, v)."""
    angles = [2.0 * math.pi * k / len(corners) for k in range(len(corners))]
    shape.face(corners, [piece.at(u + across * math.cos(a), v + up * math.sin(a)) for a in angles])


def tube(shape, strip, path, radii, sides, caps=""):
    """A round bar, a rope or a pipe along a path. Its strip is bent for a prism of four sides; one with more takes only the
    middle of it, where the tilt is right. `caps`: s closes its start, e its end."""
    if not isinstance(radii, (list, tuple)):
        radii = [radii] * len(path)
    far, rings, side = lengths(path), [], None
    for i, p in enumerate(path):
        ahead = normalize(sub(path[min(i + 1, len(path) - 1)], path[max(i - 1, 0)]))
        if side is None:
            side = normalize(cross(ahead, UP if abs(ahead[1]) < 0.9 else (1.0, 0.0, 0.0)))
        side = normalize(sub(side, scale(ahead, dot(side, ahead))))
        rings.append(circle(p, side, cross(ahead, side), radii[i], sides))
    half = 0.5 * math.sin(math.pi / sides) / math.sin(math.pi / 4.0)
    for a, b, u0, u1 in zip(rings, rings[1:], far, far[1:]):
        for k in range(sides):
            n = (k + 1) % sides
            places = ((u0, 0.5 + half), (u0, 0.5 - half), (u1, 0.5 - half), (u1, 0.5 + half))
            shape.face([a[k], a[n], b[n], b[k]], [strip.at(u, v) for u, v in places])
    for name, ring in (("s", rings[0][::-1]), ("e", rings[-1])):
        if name in caps:
            disc(shape, strip, ring, 0.1, 0.5, radii[0], 0.1)


def lathe(shape, pieces, centre, axis, profile, segments, shake=0.0, first=0):
    """A profile turned round an axis: a tyre, a coil, a lifebuoy. The profile is a list of (radius, how far along the axis)
    and runs up the outside, inward over the top and down the inside. A piece holds one segment, with the
    profile's faces above one another, each 1 high, from its face `first` on; the segments take the pieces in turn."""
    axis = normalize(axis)
    side = normalize(cross(UP if abs(axis[1]) < 0.9 else (0.0, 0.0, 1.0), axis))
    rings = []
    for out in circle((0.0, 0.0, 0.0), side, cross(axis, side), 1.0, segments):
        shaken = [(r + rng.uniform(-shake, shake), h + (rng.uniform(-shake, shake) if h > 0.0 else 0.0)) for r, h in profile]
        rings.append([add(centre, add(scale(out, r), scale(axis, h))) for r, h in shaken])
    for j in range(segments):
        a, b, piece = rings[j], rings[(j + 1) % segments], pieces[j % len(pieces)]
        for i in range(len(profile) - 1):
            low, high = first + i + 0.02, first + i + 0.98
            places = ((0.0, low), (piece.wide, low), (piece.wide, high), (0.0, high))
            shape.face([a[i], b[i], b[i + 1], a[i + 1]], [piece.at(u, v) for u, v in places])


def skin(shape, piece, rows, us, vs):
    """A surface through rows of points. The rows run from right to left seen from outside, and each lies above the
    one before; us has a place along the piece for every point of a row, vs one across it for every row."""
    for (a, v0), (b, v1) in zip(zip(rows, vs), zip(rows[1:], vs[1:])):
        for j in range(len(us) - 1):
            places = ((us[j + 1], v0), (us[j], v0), (us[j], v1), (us[j + 1], v1))
            shape.face([a[j + 1], a[j], b[j], b[j + 1]], [piece.at(u, v) for u, v in places])


# --- Paint ------------------------------------------------------------------------------------------------
# Colours are linear, as the shaders use them.

WHITE = (0.64, 0.63, 0.58)            # the topsides
BLUE = (0.038, 0.105, 0.135)          # the bulwark, the hatch, and the stripe at the water's line
OXIDE = (0.150, 0.036, 0.024)         # the bottom
CREAM = (0.60, 0.55, 0.43)            # the wheelhouse
GREY = (0.37, 0.365, 0.335)           # its roof
PALE = (0.42, 0.44, 0.38)             # inside the bulwark
PRIMER = (0.30, 0.27, 0.22)           # what shows where paint has come off: old wood and old primer
OILED = (0.180, 0.095, 0.045)         # hardwood under oil
WORN = (0.330, 0.230, 0.140)          # the same, where it is rubbed dry
TARRED = (0.052, 0.036, 0.024)        # and under many coats of tar
WEATHERED = (0.255, 0.225, 0.182)     # boards that nobody oils
RUST = (0.170, 0.062, 0.022)
DIRT = (0.110, 0.100, 0.075)
WEED = (0.045, 0.060, 0.022)
ROPE = (0.400, 0.320, 0.205)
STEEL = (0.260, 0.265, 0.265)
RED = (0.330, 0.078, 0.040)           # the lifebuoy and the buoy
BLACK = (0.018, 0.018, 0.019)


def hidden(distance, size):
    """The share of the sky that a long wall of height `size` hides from the ground at this distance from its foot, or
    that a roof hides from the wall below it."""
    distance = max(distance, 0.0)
    return 0.5 * (1.0 - distance / math.sqrt(distance * distance + size * size))


def stained(color, stain, amount):
    return mix(color, stain, min(0.85, amount)) if amount > 0.0 else color


def chipped(color, rough, z, loss, below, g=0.0):
    """Colour, roughness and height where `loss` above 0 has taken the paint off: what is below shows, with its grain g."""
    if loss <= 0.0:
        return color, rough, z
    loss = min(1.0, 11.0 * loss)
    return mix(color, scale(below, 1.0 + 0.5 * g), 0.87 * loss), rough + 0.3 * loss, z - 0.0007 * loss


def wood(y, turn):
    """Seven rows of grain beside each other. A painter takes the one that the lumps say: so the grain wanders."""
    return [grain[(2 * y + turn + n) & DOWN] for n in range(-3, 4)]


def timber(oil, dry, wear, rough, turn, joints=0.0, edges=(0.0, 1.0), rubbed=(), bolts=0.0):
    """A strip of wood, its grain along the strip; v runs 0 to 1 across. `wear`: how dry it is. `edges`: where a board's
    edges lie, which are worn, and so are the places `rubbed` along it, (u, half its width). `joints`: a slanting
    joint every so many metres; `bolts`: a bolt's head every so many. `turn` takes other noise for another strip."""
    def row(v, y):
        c, s, off, rows = cloud[(5 * y + turn) & DOWN], salt[y & DOWN], flakes[(2 * y + turn) & DOWN], wood(y, turn)
        worn = wear + 0.50 * ramp(0.12, 0.0, min(abs(v - e) for e in edges))
        def texel(u, x):
            i = x & ALL
            g = rows[3 + int(2.9 * c[i])][i]
            dryness = worn + 0.45 * c[i] + 0.35 * off[i]
            for middle, half in rubbed:
                dryness += 0.75 * ramp(half, 0.3 * half, abs(u - middle))
            dryness = max(0.0, min(1.0, dryness))
            tone, z = (1.0 + 0.42 * g + 0.06 * s[i]) * (0.78 if g < -0.45 else 1.0), 0.0006 * g
            if joints and abs((u + 0.12 * v) % joints - 0.5 * joints) < 0.007:
                tone, z = tone * 0.4, z - 0.002
            if bolts and math.hypot(u % bolts - 0.5 * bolts, 0.085 * (v - 0.5)) < 0.011:
                return mix(BLACK, RUST, 0.4), 0.92, 0.7, 0.0, 0.003
            return scale(mix(oil, dry, dryness), tone), 0.92, rough + 0.25 * dryness + 0.1 * g, 0.0, z
        return texel
    return row


def laid(v, y):
    """A strip of rope: strands that wind round it."""
    c, s = cloud[(7 * y) & DOWN], salt[y & DOWN]
    slant = 0.51 * math.asin(max(-0.98, min(0.98, 1.44 * v - 0.72)))
    def texel(u, x):
        strand = abs((u / 0.040 + slant) % 1.0 - 0.5) * 2.0        # 0 in the middle of a strand, 1 between two
        deep = strand ** 3
        tone = (1.0 - 0.62 * deep) * (1.0 + 0.16 * c[x & ALL] + 0.12 * s[x & ALL])
        return scale(ROPE, tone), 1.0 - 0.5 * deep, 0.88, 0.0, -0.0045 * strand * strand
    return texel


def iron(v, y):
    """Galvanized steel with some rust, for strips and round small things."""
    c, s, g = cloud[(6 * y + 40) & DOWN], salt[y & DOWN], grain[(2 * y) & DOWN]
    def texel(u, x):
        i = x & ALL
        rust = max(0.0, min(1.0, 2.5 * (c[i] + 0.35 * s[i] + 0.10)))
        return mix(scale(STEEL, 1.0 + 0.12 * g[i]), RUST, rust), 0.95, 0.70 + 0.20 * rust, 0.75 * (1.0 - rust), 0.0004 * rust
    return texel


def plain(color, rough, dirty=0.12):
    """One colour with a little dirt, for small round things and lamps."""
    def row(v, y):
        c, s = cloud[(4 * y) & DOWN], salt[y & DOWN]
        def texel(u, x):
            i = x & ALL
            return stained(scale(color, 1.0 + 0.12 * c[i] + 0.06 * s[i]), DIRT, dirty + 0.4 * c[i]), 0.92, rough, 0.0, 0.0
        return texel
    return row


# --- The hull: its pictures ---------------------------------------------------------------------------------

PLANK = 1.1 / 8                    # eight planks from the bottom to the deck


def planked(sweep, dirty, rusty, tyres=(), worn=lambda u: 0.0, soot=None):
    """Lapped planks under paint: the bottom's up to 0.14 m above the origin, then the stripe, then the topsides. Each plank
    stands out at its lower edge, over the one below it. `sweep`: how far the laps rise toward the bow; `dirty`
    and `rusty`: what has run down in every column; `tyres`: where one swings and scuffs; `worn`: where more
    paint is lost; `soot`: where the exhaust is."""
    def row(v, y):
        c, c2, s = cloud[y & DOWN], cloud[(y + 200) & DOWN], salt[y & DOWN]
        g, g2, d, off = grain[(3 * y) & DOWN], grain[y & DOWN], drips[y & DOWN], flakes[y & DOWN]
        stripe, topsides = ramp(0.387, 0.393, v), ramp(0.462, 0.468, v)
        paint = mix(mix(OXIDE, BLUE, stripe), WHITE, topsides)
        below = mix((0.20, 0.085, 0.055), PRIMER, stripe)              # what a chip shows
        gloss = 0.56 + 0.22 * (1.0 - stripe) * ramp(0.24, 0.36, v)     # smooth where it is wet, dull just above
        rise = sweep * math.sin(math.pi * min(1.0, max(0.0, v / 1.1))) / 6.53 ** 2
        weedy = 0.95 * ramp(0.40, 0.24, v)                             # weed and slime below the water's line,
        scum = 0.30 * ramp(0.62, 0.44, v) * stripe                     # and the grey that the water leaves above it
        fall = ramp(0.35, 1.0, v)                                      # what runs down gets thinner
        shade = 0.55 + 0.45 * ramp(1.06, 0.93, v)                      # below the rubbing strake
        bare = 0.12 * ramp(0.90, 1.0, v) + 0.10 * ramp(0.56, 0.44, v) - 0.64
        def texel(u, x):
            i = x & ALL
            lump = c[i]
            f = (v - rise * u * u) / PLANK
            k = math.floor(f)
            over, under = (f - k) * PLANK, (1.0 - f + k) * PLANK        # above the plank's own edge, below the next one's
            color = scale(paint, tones[k + 8] * (1.0 + 0.05 * lump + 0.05 * g[i] + 0.025 * s[i]))
            if sweep and k == 5 and 1.35 < u < 3.40:                    # a plank that has been replaced
                color = (color[0] * 0.98, color[1] * 0.95, color[2] * 0.86)
            sky, rough, z = shade, gloss + 0.12 * lump, 0.1 * under + 0.0004 * g[i]
            run = fall * (0.62 + 0.75 * d[i])                           # grey from the scuppers, brown from the bolts
            color = stained(color, DIRT, dirty[i] * run + 0.05 + 0.06 * lump + scum * (0.8 + d[i]))
            if rusty[i] > 0.02:
                color = stained(color, RUST, rusty[i] * run)
            loss = off[i] + 0.35 * c2[i] + bare + worn(u) + (0.13 if over < 0.015 else 0.0)
            for middle in tyres:                                        # smears of rubber round a tyre
                if abs(u - middle) < 0.48:
                    e = ((u - middle) / 0.30) ** 2 + ((v - 0.80) / 0.32) ** 2
                    color = stained(color, (0.05, 0.05, 0.05), ramp(1.9, 0.9, e) * min(0.6, 0.30 + 0.9 * g2[i] + 0.5 * lump))
                    loss += 0.10 * ramp(2.2, 1.2, e)
            color, rough, z = chipped(color, rough, z, loss, below, g[i])
            if weedy > 0.0:
                color = stained(color, WEED, weedy * (0.62 + 0.9 * lump + 0.6 * d[i]))
            if soot:
                e = ((u - soot[0]) / 0.10) ** 2 + ((v - soot[1]) / 0.10) ** 2
                color = stained(color, BLACK, math.exp(-e) * (0.85 + 0.5 * lump))
            # The shadow below a lap, and the dirt in it. A texel that the edge crosses has a share of both sides.
            deep = 0.5 + under / 0.0068 if under < 0.0034 else 0.5 - over / 0.0068 if over < 0.0034 else 1.0 - under / 0.030
            if deep > 0.0:
                sky *= 1.0 - 0.55 * deep
                color = scale(color, 1.0 - 0.58 * deep * deep)
            elif 0.012 < over < 0.027 and abs((u / 0.155 + 0.5 * (k & 1)) % 1.0 - 0.5) < 0.040:
                color, z = scale(color, 0.68), z + 0.001                # a rivet
            return color, sky, rough, 0.0, z
        return texel
    return row


def bulwark(paint, primer, lower, ropes=()):
    """The bulwark's boards, outside or inside, 0 to 0.36 up. `lower`: how much stands at its foot; `ropes`: where one hangs
    over it and rubs."""
    def row(v, y):
        c, c2, s, g = cloud[(y + 90) & DOWN], cloud[(y + 330) & DOWN], salt[y & DOWN], grain[(3 * y + 60) & DOWN]
        d, off = drips[(y + 100) & DOWN], flakes[(y + 330) & DOWN]
        upper, seam = v > 0.185, abs(v - 0.185)
        shade = (1.0 - hidden(0.36 - v, 0.05)) * (1.0 - hidden(v, lower))
        foot = ramp(0.10, 0.0, v)
        bare = 0.12 * ramp(0.29, 0.36, v) + 0.08 * foot + (0.10 if 0.0 < v - 0.185 < 0.015 else 0.0) - 0.62
        def texel(u, x):
            i = x & ALL
            lump = c[i]
            if 0.030 < v < 0.095 and min(abs(u - middle) for middle in SCUPPERS) < 0.125:
                return BLACK, 0.25, 0.9, 0.0, -0.004
            color = scale(paint, tones[20 + upper + int(u / 2.3)] * (1.0 + 0.10 * lump + 0.07 * g[i] + 0.04 * s[i]))
            color = stained(color, DIRT, 0.08 + 0.18 * d[i] + 0.35 * foot * (0.8 + lump))
            loss = off[i] + 0.35 * c2[i] + bare
            for middle in ropes:
                loss += 0.60 * ramp(0.045, 0.0, abs(u - middle + 0.02 * lump))
            color, rough, z = chipped(color, 0.60 + 0.12 * lump, 0.0005 * g[i], loss, primer, g[i])
            if seam < 0.008:
                return scale(color, 0.45 + 60.0 * seam), shade * 0.7, rough, 0.0, z - 0.002
            return color, shade, rough, 0.0, z
        return texel
    return row


def rudder(v, y):
    """The rudder's blade: the bottom's paint, and the bulwark's blue above it."""
    c, d, g, off = cloud[(y + 20) & DOWN], drips[y & DOWN], grain[(2 * y + 9) & DOWN], flakes[(y + 40) & DOWN]
    paint, weedy = mix(OXIDE, BLUE, ramp(0.387, 0.393, v)), 0.95 * ramp(0.42, 0.24, v)
    def texel(u, x):
        i = x & ALL
        loss = off[i] + 0.18 * ramp(0.05, 0.0, min(u, 0.25 - u)) - 0.5
        color, rough, z = chipped(scale(paint, 1.0 + 0.10 * c[i] + 0.10 * g[i]), 0.6, 0.0005 * g[i], loss, PRIMER, g[i])
        return stained(color, WEED, weedy * (0.6 + 0.9 * c[i] + 0.6 * d[i])), 0.95, rough, 0.0, z
    return texel


def tyre(v, y):
    """One of the parts round a tyre: tread, shoulder, side and hole above one another; v is 0 to 4."""
    c, s = cloud[(3 * y) & DOWN], salt[y & DOWN]
    def texel(u, x):
        i = x & ALL
        color, z = scale((0.024, 0.024, 0.025), 1.0 + 0.35 * c[i] + 0.2 * s[i]), 0.0
        if v < 1.0 and (abs(v - 0.35) < 0.05 or abs(v - 0.70) < 0.05 or abs((u + 0.5 * (v > 0.525)) % 1.0 - 0.5) < 0.09):
            color, z = scale(color, 0.45), -0.004                       # the tread's grooves
        elif abs(v - 2.45) < 0.10:
            z = 0.0015                                                  # a ridge round the side
        dusty = 0.25 + 0.3 * c[i] if 1.0 < v < 3.0 else 0.1
        return stained(color, (0.12, 0.115, 0.10), dusty), 0.9 if v < 3.0 else 0.45, 0.78, 0.0, z
    return texel


def runs(x, w, wide, places):
    """What has run down from some places, for every column of the picture that holds a piece at x, w texels wide: the places
    are (u, half its width, how strong)."""
    us = [(i + 0.5 - x) / w * wide for i in range(WIDTH)]
    return [min(1.0, sum(strong * math.exp(-((u - middle) / half) ** 2) for middle, half, strong in places)) for u in us]


TYRE = [(0.250, 0.012), (0.262, 0.110), (0.226, 0.150), (0.155, 0.140), (0.140, 0.020)]     # its profile: radius, and how far out
SIDE = 6.531                       # the deck's edge from the stern to the stem

hullPictures = Atlas("Hull", OXIDE)
sideDirt = runs(4, 980, SIDE, [(u + d, 0.045, 0.50) for u in SCUPPERS for d in (-0.07, 0.03, 0.09)] + [(5.2, 0.2, 0.12)])
sideRust = runs(4, 980, SIDE, [(0.235 + 0.47 * k, 0.012, 0.52 if k in (0, 5, 10) else 0.24) for k in range(13)]
                + [(5.62, 0.03, 0.40), (6.42, 0.05, 0.30)])
sternDirt = runs(4, 364, 2.4, [(0.50, 0.05, 0.45), (0.62, 0.04, 0.40), (1.76, 0.06, 0.45), (1.88, 0.04, 0.35)])
sternRust = runs(4, 364, 2.4, [(1.155, 0.016, 0.60), (1.245, 0.014, 0.55), (0.72, 0.012, 0.25), (1.70, 0.012, 0.30)])
sidePaint = planked(0.10, sideDirt, sideRust, [3.0 - z for z in TYRES], lambda u: 0.16 * ramp(6.1, 6.5, u) + 0.10 * ramp(0.10, 0.0, u))
sternPaint = planked(0.0, sternDirt, sternRust, worn=lambda u: 0.10 * ramp(0.12, 0.0, min(u, 2.4 - u)), soot=(0.62, 0.64))
strakeWood = timber(TARRED, scale(WORN, 0.75), -0.02, 0.62, 0, 1.7, (0.0, 0.3, 0.7, 1.0), [(u, 0.30) for u in HUNG], 0.425)
sidePiece = hullPictures.paint(4, 4, 980, 168, SIDE, 1.1, sidePaint)
outerPiece = hullPictures.paint(4, 180, 980, 64, RAIL, 0.36, bulwark(BLUE, (0.30, 0.30, 0.26), 0.04, HUNG), bentRail(1.0))
sternPiece = hullPictures.paint(4, 252, 364, 168, 2.4, 1.1, sternPaint)
rudderPiece = hullPictures.paint(376, 252, 44, 148, 0.30, 0.95, rudder)
tyrePiece = hullPictures.paint(428, 252, 48, 112, 1.0, 4.0, tyre, turned(TYRE, 14), dense=420.0)
hullWood = hullPictures.paint(488, 252, 528, 22, 3.5, 1.0, timber(OILED, WORN, 0.22, 0.62, 23))
strakeStrip = hullPictures.paint(0, 428, WIDTH, 30, 6.8, 1.0, strakeWood)
hullRope = hullPictures.paint(0, 468, WIDTH, 14, 6.8, 1.0, laid, rounded(4), dense=500.0)
hullIron = hullPictures.paint(0, 492, WIDTH, 16, 6.8, 1.0, iron, rounded(4))


# --- The hull: its shape ------------------------------------------------------------------------------------

hull, onDeck, cabin = Shape(), Shape(), Shape()

# The planks: along both sides the same picture, from the stern to the stem, and one of its own for the stern.
run = [0.0, 3.0, 4.811, SIDE]                      # the deck's corners, in metres along its edge
for i, face in enumerate(sides):
    corners = [hullPoints[k] for k in face]
    if i == 0:
        hull.face(corners, [sternPiece.at(x + 1.2, y + 0.25) for x, y, z in corners])
    else:
        a, b = (run[i - 1], run[i]) if i < 4 else (run[7 - i], run[6 - i])
        hull.face(corners, [sidePiece.at(u, y + 0.25) for u, (x, y, z) in zip((a, a, b, b), corners)])
corners = [hullPoints[k] for k in bottomFace]
hull.face(corners, [sidePiece.at(3.0 - z, 0.15 + 0.12 * x) for x, y, z in corners])


def outward(line):
    """For a line seen from above, (x, z), that goes round the boat from the bow along starboard: at every point which way is
    out, and at a bend a little longer than 1, so that a line drawn beside it keeps its distance."""
    ways = [((b[1] - a[1]) / math.dist(a, b), (a[0] - b[0]) / math.dist(a, b)) for a, b in zip(line, line[1:])]
    ways = ways[:1] + ways + ways[-1:]
    return [((a + c) / (1.0 + a * c + b * d), (b + d) / (1.0 + a * c + b * d)) for (a, b), (c, d) in zip(ways, ways[1:])]


def beside(line, distance):
    return [(x + distance * a, z + distance * b) for (x, z), (a, b) in zip(line, outward(line))]


def raised(line, heights, lift=0.0):
    """A line seen from above, at these heights, or all of it at one height."""
    heights = heights if isinstance(heights, list) else [heights] * len(line)
    return [(x, y + lift, z) for (x, z), y in zip(line, heights)]


def port(p):
    """The same place on the other side of the boat."""
    return (-p[0], p[1], p[2])


# The bulwark all the way round: from the stem along starboard, across the stern, and along port back to the stem.
feet = halfFeet[::-1] + [(0.0, 3.0)] + [(-x, z) for x, z in halfFeet]
heads = halfHeads[::-1] + [(0.0, 3.03)] + [(-x, z) for x, z in halfHeads]
far = halfFar[::-1] + [1.23] + halfFar
tops = [0.85 + sheer(z) + (0.03 if x == 0.0 else 0.0) for x, z in heads]
skin(hull, outerPiece, [raised(feet, 0.85), raised(heads, tops)], far, (0.0, 0.36))


def bulwarkAt(z):
    """The bulwark on starboard at z: its foot, its head, and which way is out."""
    x = 1.2 if z > 0.0 else 1.2 + z / 9.0 if z > -1.8 else (z + 3.2) / 1.4
    out = (1.0, 0.0, 0.0) if z > 0.0 else (0.9939, 0.0, -0.1104) if z > -1.8 else (0.8137, 0.0, -0.5812)
    head = min(railCurve, key=lambda p: math.dist(p, (x, z)))
    return (x, 0.85, z), (head[0], 0.85 + sheer(head[1]), head[1]), out


# The rubbing strake: a thick, dark plank round the hull at the deck's height, that takes the knocks of a quay. It
# goes round the corners in small pieces.
line = beside([(0.0, -3.2), (1.0, -1.8), (1.2, 0.0), (1.2, 3.0), (-1.2, 3.0), (-1.2, 0.0), (-1.0, -1.8), (0.0, -3.2)], 0.055)
strake = [line[0]]
for a, b, c in zip(line, line[1:], line[2:]):
    before, after = math.dist(a, b), math.dist(b, c)
    turn = math.acos(((b[0] - a[0]) * (c[0] - b[0]) + (b[1] - a[1]) * (c[1] - b[1])) / before / after)
    radius, pieces = (0.0, 0) if turn < 0.2 else (0.9, 4) if turn < 1.0 else (0.05, 2)
    start = [b[k] + (a[k] - b[k]) * radius * math.tan(turn / 2.0) / before for k in (0, 1)]
    end = [b[k] + (c[k] - b[k]) * radius * math.tan(turn / 2.0) / after for k in (0, 1)]
    for t in [i / pieces for i in range(pieces + 1)] if pieces else [0.0]:
        strake.append(tuple((1.0 - t) ** 2 * start[k] + 2.0 * t * (1.0 - t) * b[k] + t * t * end[k] for k in (0, 1)))
strake.append(line[-1])
buried = beside(strake, -0.07)
rows = [raised(buried, 0.748), raised(strake, 0.778), raised(strake, 0.845), raised(buried, 0.874)]
skin(hull, strakeStrip, rows, lengths(strake), (0.0, 0.3, 0.7, 1.0))

# The stem: a post along the bow's edge that stands on above the rail, with a band of iron down its front. Its
# height, its front, its back.
stem = [(-0.25, -2.42, -2.25), (0.10, -2.72, -2.50), (0.50, -3.03, -2.80), (0.85, -3.29, -3.00), (1.15, -3.41, -3.22),
        (1.52, -3.46, -3.31)]
rings = [[(-0.05, y, rear), (0.05, y, rear), (0.05, y, front), (-0.05, y, front)] for y, front, rear in stem]
band = [((0.016, y, front - 0.006), (-0.016, y, front - 0.006)) for y, front, rear in stem]
for i in range(len(stem) - 1):
    solid(hull, strakeStrip, rings[i], rings[i + 1], "0se" if i < 3 else "se" if i < 4 else "s")
    if i < 4:
        board(hull, hullIron, *band[i], *band[i + 1][::-1], 0.35, 0.65)

# The rudder hangs on the stern by two iron straps. Its tiller reaches over the rail to the bench.
block(hull, hullWood, -0.034, 0.034, -0.24, 1.24, 3.068, 3.15)
blade = [(-0.24, 3.15), (-0.24, 3.29), (-0.12, 3.335), (0.12, 3.345), (0.36, 3.325), (0.56, 3.26), (0.68, 3.15)]
for x in (0.018, -0.018):
    ring = [(x, y, z) for y, z in (blade[::-1] if x > 0.0 else blade)]
    hull.face(ring, [rudderPiece.at(z - 3.09, y + 0.25) for _, y, z in ring])
for (y0, z0), (y1, z1) in zip(blade, blade[1:]):       # its edge
    ring = [(-0.018, y0, z0), (0.018, y0, z0), (0.018, y1, z1), (-0.018, y1, z1)]
    hull.face(ring, [rudderPiece.at(0.035 + x, y + 0.25) for x, y, z in ring])
for y, z in ((0.19, 3.27), (0.60, 3.22)):
    block(hull, hullIron, -0.040, 0.040, y, y + 0.032, 2.99, 3.158, "")
    block(hull, hullIron, -0.024, 0.024, y, y + 0.032, 3.158, z, "")
tube(hull, hullWood, [(0.0, 1.205, 3.13), (0.0, 1.27, 2.72), (0.0, 1.35, 2.22)], [0.028, 0.024, 0.016], 6, "se")

# The engine's exhaust, a black pipe in the stern.
ends = [circle((-0.58, 0.39, z), (1.0, 0.0, 0.0), UP, 0.036, 8) for z in (2.98, 3.055, 3.048)]
for k in range(8):
    m = (k + 1) % 8
    places = ((0.3, 0.45), (0.33, 0.45), (0.33, 0.55), (0.3, 0.55))
    hull.face([ends[0][k], ends[0][m], ends[1][m], ends[1][k]], [strakeStrip.at(u, v) for u, v in places])
disc(hull, sternPiece, ends[2], 0.62, 0.64, 0.01, 0.01)

# Old tyres as fenders. Each hangs on a rope from the rail, leans on the rubbing strake, and so has its top a little out.
for side, z in [(side, z) for side in (1, -1) for z in TYRES]:
    foot, head, out = bulwarkAt(z)
    rail, y = math.hypot(head[0] - foot[0], head[2] - foot[2]), head[1]
    if side < 0:
        foot, out = port(foot), port(out)
    middle, way = add(add(foot, scale(out, 0.008)), (0.0, -0.265, 0.0)), add(scale(out, 0.978), (0.0, -0.208, 0.0))
    lathe(hull, [tyrePiece], middle, way, TYRE, 14)
    # The rope: how far out from the deck's edge, and how high. Up through the tyre, over the rail, and down inside it.
    path = [(0.165, 0.705), (0.212, 0.745), (0.190, 0.840), (rail + 0.046, y + 0.012), (rail + 0.030, y + 0.041),
            (rail - 0.075, y + 0.041), (rail - 0.098, y - 0.03)]
    tube(hull, hullRope, [add((foot[0], up, foot[2]), scale(out, o)) for o, up in path], 0.012, 4)


# --- The deck: its pictures ---------------------------------------------------------------------------------

BOARD = 0.108                      # a deck board's width
butts = [rng.uniform(0.0, 2.3) for _ in range(64)]          # where each board's ends lie
hues = [rng.uniform(-1.0, 1.0) for _ in range(64)]
hues[4] = hues[29] = 2.0           # two boards have been replaced
# What stands on the deck and hides the sky from the boards beside it: x, x, z, z, and how high.
standing = [(-0.70, 0.70, -1.0, 0.35, 1.9), (-0.36, 0.36, -1.36, -1.0, 1.9), (-0.50, 0.50, 0.98, 1.96, 0.22),
            (-0.92, 0.92, 2.50, 2.92, 0.30), (-0.98, -0.62, 0.92, 1.50, 0.36), (-1.05, -0.55, 1.90, 2.40, 0.12),
            (0.76, 1.04, 2.12, 2.40, 0.25)]


def edgeOfDeck(x, z):
    """How far a place on the deck is from the deck's edge."""
    x = abs(x)
    return min(1.2 - x, 3.0 - z, (1.2 - x) * 0.9939 + z * 0.1104, (1.0 - x) * 0.8137 + (z + 1.8) * 0.5812)


def boards(v, y):
    """The deck from above: boards along the boat with dark seams between them, and a wider one along the edge."""
    c, c2, s = cloud[y & DOWN], cloud[(y + 170) & DOWN], salt[y & DOWN]
    x = 1.2 - v
    a = abs(x) - 0.075                                      # the board in the middle is wider
    k = 0 if a < 0.0 else int(a / BOARD) + 1
    seam = min(abs(a % BOARD), BOARD - a % BOARD) if a > -0.03 else 1.0
    k = k if x > 0.0 else 32 - k
    tone, rows = 1.0 + 1.5 * (tones[30 + k % 32] - 1.0), wood(y, 37 * k)
    plank = mix(WEATHERED, (0.300, 0.222, 0.145), max(0.0, 0.35 + 0.45 * hues[k]))
    near = [b for b in standing if b[0] - 0.8 < x < b[1] + 0.8]
    side, before = ramp(0.42, 0.0, abs(x - 0.72)), 0.7 * ramp(1.1, 0.8, abs(x))
    def texel(u, i):
        i &= ALL
        z0, lump, g = 3.0 - u, c[i], rows[3 + int(2.9 * c2[i])][(i + 97 * k) & ALL]
        e = edgeOfDeck(x, z0)
        if e < -0.05:                                       # beyond the deck: nobody sees it
            return WEATHERED, 1.0, 0.8, 0.0, 0.0
        sky = 1.0 - hidden(e - 0.05, 0.26)
        for x0, x1, z1, z2, high in near:
            d = max(x0 - x, x - x1, z1 - z0, z0 - z2)
            if d < 1.2:
                sky *= 1.0 - 0.9 * hidden(d, high)
        # Where people walk, from the door aft and along the wheelhouse, the boards are pale and smooth.
        walk = side * ramp(-1.2, -0.4, z0) * ramp(2.75, 2.3, z0) + before * ramp(0.40, 0.0, abs(z0 - 0.66))
        damp = max(0.0, min(1.0, 1.2 * ramp(0.34, 0.06, e) + 0.9 * c2[(i + 60) & ALL] - 0.25 - 0.5 * walk))
        light = tone * (1.0 + 0.30 * g + 0.14 * lump + 0.05 * s[i]) * (0.84 + 0.34 * walk) * (0.8 if g < -0.45 else 1.0)
        color = scale(mix(plank, (0.115, 0.105, 0.070), 0.62 * damp), light)
        # A seam, a board's end, or the seam of the board along the edge: how much of it lies in this texel.
        gap = 0.17 - e if 0.10 < e < 0.17 else min(seam, abs((u + butts[k]) % 2.3 - 1.15), e - 0.17) if e > 0.17 else 1.0
        gap = ramp(0.0095, 0.0025, gap)
        if gap > 0.0:
            color, sky = mix(color, (0.040, 0.035, 0.030), gap), sky * (1.0 - 0.25 * gap)
        elif 0.020 < seam < 0.034 and abs((u + 0.1) % 0.46 - 0.23) < 0.008 and e > 0.17:
            color = scale(color, 0.62)                      # a nail
        return color, sky, 0.80 - 0.14 * walk - 0.30 * damp, 0.0, 0.0006 * g - 0.0025 * gap
    return texel


def lid(v, y):
    """The hatch's lid from above, 1.00 by 0.98: five boards under the bulwark's blue, which feet have worn off."""
    c, s, off, k = cloud[(y + 260) & DOWN], salt[y & DOWN], flakes[(y + 120) & DOWN], int(v / 0.196)
    seam, rows = min(v % 0.196, 0.196 - v % 0.196), wood(y, 53 * k)
    def texel(u, x):
        i = x & ALL
        lump, g = c[i], rows[3 + int(2.9 * c[i])][(i + 211 * k) & ALL]
        edge = min(v, 0.98 - v, u, 1.0 - u)
        if seam < 0.005 and edge > 0.02:
            return scale(BLUE, 0.25), 0.6, 0.8, 0.0, -0.003
        color = scale(BLUE, tones[50 + k] * (1.0 + 0.12 * g + 0.15 * lump + 0.06 * s[i]))
        for low in (0.294, 0.686):                          # dirt round the rings
            color = stained(color, DIRT, 0.5 * ramp(0.10, 0.03, math.hypot(u - 0.5, v - low)))
        # Worn through along the edges, and in the middle, first on the grain's ridges.
        middle = ramp(0.62, 0.0, math.hypot((u - 0.62) / 0.55, (v - 0.45) / 0.50))
        rubbed = 0.42 * ramp(0.035, 0.0, edge) + 0.40 * middle + 0.18 * ramp(0.02, 0.0, seam)
        loss = 0.6 * (off[i] + 0.35 * g + 0.30 * lump + rubbed - 0.46)
        color, rough, z = chipped(color, 0.62 + 0.1 * lump, 0.0006 * g, loss, (0.30, 0.235, 0.165), g)
        return color, 1.0, rough, 0.0, z
    return texel


def coiled(v, y):
    """One part round a coil: 15 turns of rope, 3 to each of the profile's five faces."""
    c, s, k = cloud[(5 * y) & DOWN], salt[y & DOWN], math.floor(3.0 * v)
    f = 2.0 * (3.0 * v - k) - 1.0                           # across one turn, -1 to 1
    high = math.sqrt(max(0.0, 1.0 - f * f))
    def texel(u, x):
        strand = abs((2.0 * u + 0.55 * f + 0.37 * k) % 1.0 - 0.5) * 2.0
        tone = (0.35 + 0.65 * high) * (1.0 - 0.45 * strand ** 3) * (1.0 + 0.2 * c[x & ALL] + 0.14 * s[x & ALL]) * tones[k % 16]
        return scale(ROPE, tone), 0.35 + 0.65 * high, 0.88, 0.0, 0.010 * high - 0.0025 * strand * strand
    return texel


def net(v, y):
    """A heap of fishing net."""
    c, c2, s = cloud[(4 * y) & DOWN], cloud[(3 * y + 99) & DOWN], salt[y & DOWN]
    def texel(u, x):
        i = (4 * x) & ALL
        a, b = u + 0.12 * c[i], v + 0.12 * c2[i]
        mesh = min(abs(((a + b) * 24.0) % 1.0 - 0.5), abs(((a - b) * 24.0) % 1.0 - 0.5)) * 2.0
        tone = (1.15 - 0.75 * mesh) * (1.0 + 0.5 * c2[(3 * x) & ALL] + 0.2 * s[x & ALL])
        return scale((0.050, 0.105, 0.082), tone), 0.90 - 0.35 * mesh, 0.85, 0.0, 0.02 * c[i] - 0.004 * mesh
    return texel


def slats(v, y):
    """A fish box's side: three slats with gaps between them."""
    k = min(2, int(v * 3.0))
    gap = min(v * 3.0 - k, 1.0 - v * 3.0 + k)
    c, s, g = cloud[(3 * y + 300) & DOWN], salt[y & DOWN], grain[(2 * y + 71 * k) & DOWN]
    def texel(u, x):
        i = x & ALL
        if gap < 0.10 and 0.05 < v < 0.95:
            return (0.03, 0.026, 0.02), 0.5, 0.9, 0.0, -0.004
        light = tones[k + 9] * (1.0 + 0.5 * g[i] + 0.25 * c[i] + 0.1 * s[i]) * (1.0 + 0.3 * ramp(0.25, 0.12, gap))
        return scale((0.31, 0.245, 0.165), light), 0.95, 0.8, 0.0, 0.0007 * g[i]
    return texel


def tin(v, y):
    """A bucket's side; it is darker inside, from v = 3 on."""
    texel = iron(v, y)
    def inside(u, x):
        color, sky, rough, metal, z = texel(u, x)
        return scale(color, 0.5), 0.4, 0.85, 0.5 * metal, z
    return inside if v > 2.9 else texel


COIL = [(0.245, 0.0), (0.252, 0.075), (0.215, 0.115), (0.145, 0.115), (0.110, 0.070), (0.112, 0.0)]
HANDLE = [(0.050, 0.0), (0.043, 0.011), (0.034, 0.011), (0.027, 0.0)]
BUCKET = [(0.105, 0.0), (0.140, 0.24), (0.148, 0.245), (0.135, 0.250), (0.100, 0.06)]
BUOY = [(0.092, -0.068), (0.115, 0.0), (0.094, 0.066), (0.046, 0.108), (0.030, 0.118), (0.026, 0.150)]

deckPictures = Atlas("Deck", WEATHERED)
deckPiece = deckPictures.paint(4, 4, 816, 316, 6.2, 2.4, boards)
lidPiece = deckPictures.paint(832, 4, 144, 140, 1.0, 0.98, lid)
coilPiece = deckPictures.paint(832, 152, 44, 120, 1.0, 5.0, coiled, turned(COIL, 16), dense=450.0)
netPiece = deckPictures.paint(884, 152, 92, 64, 0.56, 0.36, net)
ringPiece = deckPictures.paint(988, 4, 24, 36, 1.0, 3.0, iron, turned(HANDLE, 8), dense=300.0)
bucketPiece = deckPictures.paint(988, 48, 24, 80, 1.0, 4.0, tin, turned(BUCKET, 10), dense=300.0)
buoyPiece = deckPictures.paint(988, 136, 24, 80, 1.0, 5.0, plain(RED, 0.64, 0.18), turned(BUOY, 9, math.radians(35)), dense=300.0)
innerPiece = deckPictures.paint(4, 328, 980, 36, RAIL, 0.36, bulwark(PALE, PRIMER, 0.6), bentRail(-1.0))
rubbed = [(u, 0.07) for u in HUNG] + [(alongRail(CLEAT), 0.22), (1.75, 0.45)]      # by the ropes, and where one climbs aboard
railWood = timber(OILED, WORN, 0.20, 0.64, 77, 1.7, (0.0, 0.22, 0.78, 1.0), rubbed)
capStrip = deckPictures.paint(0, 372, WIDTH, 26, 6.8, 1.0, railWood)
paleStrip = deckPictures.paint(0, 406, WIDTH, 16, 6.8, 1.0, timber(PALE, PRIMER, -0.05, 0.60, 31))
boardStrip = deckPictures.paint(0, 430, WIDTH, 24, 6.8, 1.0, timber(scale(WEATHERED, 0.8), (0.34, 0.29, 0.22), 0.45, 0.60, 140))
slatStrip = deckPictures.paint(0, 462, WIDTH, 20, 6.8, 1.0, slats)
deckRope = deckPictures.paint(0, 490, WIDTH, 8, 6.8, 1.0, laid, rounded(4), dense=500.0)
deckIron = deckPictures.paint(0, 504, WIDTH, 8, 6.8, 1.0, iron, rounded(4))


# --- The deck: its shape, and what stands on it -------------------------------------------------------------

corners = [hullPoints[k] for k in deckFace]
onDeck.face(corners, [deckPiece.at(3.0 - z, 1.2 - x) for x, y, z in corners])

# Inside the bulwark: its boards, and the timbers that hold it up. On its head lies the rail.
skin(onDeck, innerPiece, [raised(beside(heads, -0.045), tops), raised(beside(feet, -0.045), 0.85)], far, (0.36, 0.0))
for z in (2.45, 1.80, 1.20, 0.60, 0.0, -0.60, -1.20, -1.75, -2.15, -2.55):
    foot, head, out = bulwarkAt(z)
    foot, head = sub(foot, scale(out, 0.062)), sub(head, scale(out, 0.062))
    beam(onDeck, paleStrip, foot, head, 0.055, 0.05, out, skip="se3")
    beam(onDeck, paleStrip, port(foot), port(head), 0.055, 0.05, port(out), skip="se3")
outer, inner, middle = beside(heads, 0.035), beside(heads, -0.085), beside(heads, -0.045)
inner[0], inner[-1] = (0.0, inner[0][1]), (0.0, inner[-1][1])
rows = [raised(line, tops, lift) for line, lift in
        zip((heads, outer, outer, inner, inner, middle), (-0.004, -0.004, 0.030, 0.030, -0.004, -0.004))]
skin(onDeck, capStrip, rows, far, (0.10, 0.0, 0.22, 0.78, 1.0, 0.90))

# Three-cornered knees hold the rail together, one in the bow and one in each of the stern's corners.

def knee(places, heights):
    x, z = places[0]
    onDeck.face(raised(places, heights, 0.027), [capStrip.at(5.0 + p - x, 0.5 + 0.8 * (q - z)) for p, q in places])


knee([inner[0], inner[-2], inner[1]], [tops[0], tops[1], tops[1]])
corner = len(halfFeet) - 1
(x, z), y = inner[corner], tops[corner]
knee([(x, z), (x, z - 0.24), (x - 0.24, z)], [y] * 3)
knee([(-x, z), (0.24 - x, z), (-x, z - 0.24)], [y] * 3)

# The hatch over the engine: a frame and a lid, with two iron bars and two rings to lift it by.
for x, z0, z1, y0, y1, low, high in ((0.46, 1.02, 1.92, 0.85, 1.02, 0.01, 0.18), (0.50, 0.98, 1.96, 1.02, 1.065, 0.0, 0.045)):
    ring = [(-x, z1), (x, z1), (x, z0), (-x, z0)]
    for (a, b), (c, d) in zip(ring, ring[1:] + ring[:1]):
        places = ((0.02, low), (0.94, low), (0.94, high), (0.02, high))
        onDeck.face([(a, y0, b), (c, y0, d), (c, y1, d), (a, y1, b)], [lidPiece.at(u, v) for u, v in places])
onDeck.face([(x, 1.065, z) for x, z in ring], [lidPiece.at(x + 0.5, 1.96 - z) for x, z in ring])
for x in (-0.33, 0.33):
    block(onDeck, deckIron, x - 0.022, x + 0.022, 1.060, 1.071, 0.975, 1.965)
for z in (1.274, 1.666):
    lathe(onDeck, [ringPiece], (0.0, 1.062, z), UP, HANDLE, 8)

# A bench across the stern.
for z in (2.50, 2.715):
    block(onDeck, boardStrip, -0.93, 0.93, 1.185, 1.215, z, z + 0.195, "")
for x in (-0.72, 0.0, 0.72):
    block(onDeck, paleStrip, x - 0.025, x + 0.025, 0.85, 1.185, 2.54, 2.87, "se")


def fishBox(centre, angle, full):
    """A box of slats, 0.56 by 0.34. The upper one is open, and holds a net and its buoy."""
    c, s = math.cos(angle), math.sin(angle)
    onDeck.place = lambda p: (centre[0] + c * p[0] + s * p[2], centre[1] + p[1], centre[2] - s * p[0] + c * p[2])
    block(onDeck, slatStrip, -0.17, 0.17, 0.0, 0.17, -0.28, 0.28, "se" if full else "s")
    if full:
        outer = [(-0.17, 0.28), (0.17, 0.28), (0.17, -0.28), (-0.17, -0.28)]
        inner = [(x * 0.90, z * 0.94) for x, z in outer]
        for i in range(4):
            a, b, c1, d = outer[i], outer[(i + 1) % 4], inner[(i + 1) % 4], inner[i]
            board(onDeck, boardStrip, *raised([a, b, c1, d], 0.17))
            board(onDeck, slatStrip, *raised([c1, d], 0.02), *raised([d, c1], 0.17))
        heap = [[(0.102 * (i - 1.5), 0.12 if i in (0, 3) or j in (0, 4) else rng.uniform(0.17, 0.22), 0.1315 * (j - 2))
                 for i in range(4)] for j in range(5)]
        for j in range(4):
            for i in range(3):
                corners = [heap[j + 1][i], heap[j + 1][i + 1], heap[j][i + 1], heap[j][i]]
                onDeck.face(corners, [netPiece.at(0.28 + z, 0.18 + x) for x, y, z in corners])
        lathe(onDeck, [buoyPiece], (0.01, 0.235, 0.09), (0.45, 1.0, 0.65), BUOY, 9)
    onDeck.place = None


fishBox((-0.80, 0.85, 1.21), 0.05, False)
fishBox((-0.79, 1.02, 1.20), -0.07, True)

# A bucket, and a step below the wheelhouse's door.
lathe(onDeck, [bucketPiece], (0.90, 0.85, 2.26), UP, BUCKET, 10)
disc(onDeck, bucketPiece, circle((0.90, 0.905, 2.26), (1.0, 0.0, 0.0), (0.0, 0.0, -1.0), 0.101, 10), 0.5, 3.5, 0.3, 0.3)
grip = [(0.90 + 0.146 * math.cos(a), 1.075 + 0.05 * math.sin(a), 2.26 + 0.10 * math.sin(a))
        for a in (0.0, 0.8, 1.57, 2.34, math.pi)]
tube(onDeck, deckIron, grip, 0.005, 3)
block(onDeck, boardStrip, 0.12, 0.60, 0.85, 0.96, 0.37, 0.57)

# A coil of rope, whose end is made fast to one of the two cleats on the rail.
lathe(onDeck, [coilPiece], (-0.80, 0.85, 2.12), UP, COIL, 16, 0.006)
path = [(-0.70, 0.955, 1.95), (-0.86, 0.950, 1.93), (-1.03, 0.90, 2.02), (-1.115, 0.92, 2.16), (-1.150, 1.10, 2.26),
        (-1.175, 1.155, 2.30), (-1.21, 1.163, CLEAT)]
tube(onDeck, deckRope, path, 0.012, 4)
y = 0.85 + sheer(CLEAT) + 0.030
for x in (-1.205, 1.205):
    block(onDeck, deckIron, x - 0.013, x + 0.013, y, y + 0.045, CLEAT - 0.045, CLEAT + 0.045, "se")
    for end in (-0.125, 0.125):
        beam(onDeck, deckIron, (x, y + 0.045, CLEAT), (x, y + 0.058, CLEAT + end), 0.030, 0.028, UP, (0.016, 0.016), "s")

# In the bow a post to moor the boat by, with some turns of rope, and an anchor.
block(onDeck, capStrip, -0.055, 0.055, 0.85, 1.30, -2.10, -1.99)
tube(onDeck, deckIron, [(-0.17, 1.20, -2.045), (0.17, 1.20, -2.045)], 0.012, 4, "se")
lathe(onDeck, [coilPiece], (0.0, 0.98, -2.045), UP, [(0.077, 0.0), (0.094, 0.03), (0.094, 0.10), (0.077, 0.13)], 8, 0.0, 1)
crown, ahead, across = (-0.36, 0.885, -2.14), normalize((0.14, 0.0, -0.60)), normalize((0.60, 0.0, 0.14))


def onAnchor(a, b):
    """A place `a` metres beside the anchor's crown and `b` behind it."""
    return add(crown, sub(scale(across, a), scale(ahead, b)))


beam(onDeck, deckIron, onAnchor(0.0, 0.62), crown, 0.030, 0.034)
for s in (-1.0, 1.0):
    beam(onDeck, deckIron, crown, onAnchor(0.15 * s, 0.045), 0.040, 0.034, skip="se")
    beam(onDeck, deckIron, onAnchor(0.15 * s, 0.045), onAnchor(0.245 * s, 0.17), 0.036, 0.032, UP, (0.018, 0.02), "s")
    beam(onDeck, deckIron, onAnchor(0.185 * s, 0.115), onAnchor(0.27 * s, 0.225), 0.12, 0.012, UP, (0.012, 0.010), "s")
path = [onAnchor(0.0, 0.60), (-0.40, 0.866, -1.50), (-0.16, 0.864, -1.62), (-0.10, 0.864, -1.88), (-0.085, 1.0, -2.03)]
tube(onDeck, deckRope, path, 0.012, 4)


# --- The cabin: its walls -----------------------------------------------------------------------------------
# A wheelhouse with six walls: a side, a slanting corner, the front, and so round to the back with the door. It is as
# high as a person needs, 1.90 m from the deck to the eaves, and looks out at the height of a person's eyes. So that
# it does not look top-heavy, its walls lean in.

FOOT, HEAD = 0.85, 2.75            # where the walls begin and end
LEAN = (0.08, 0.14, 0.18, 0.14, 0.08, 0.0)      # how far each comes in on the way
plan = [(0.72, 0.35), (0.66, -1.00), (0.34, -1.36), (-0.34, -1.36), (-0.66, -1.00), (-0.72, 0.35)]


def shifted(line, distances):
    """A closed outline whose edges are moved out by a distance each, or in where it is negative."""
    edges = []
    for (x0, z0), (x1, z1), distance in zip(line, line[1:] + line[:1], distances):
        d = math.hypot(x1 - x0, z1 - z0)
        a, b = (z0 - z1) / d, (x1 - x0) / d
        edges.append((a, b, a * x0 + b * z0 + distance))
    corners = []
    for (a, b, c), (d, e, f) in zip(edges[-1:] + edges, edges):       # where each edge meets the one before it
        k = a * e - b * d
        corners.append(((c * e - b * f) / k, (a * f - c * d) / k))
    return corners


def closed(line):
    return line + line[:1]


def around(y, out=0.0):
    """The walls' outline at the height y, or a line `out` metres before them."""
    return shifted(plan, [out - lean * (y - FOOT) / (HEAD - FOOT) for lean in LEAN])


upper = around(HEAD)


class Wall:
    """One wall. `at` gives the place u metres along its foot from the left, v up it, and `out` before it."""

    def __init__(self, i):
        j = (i + 1) % 6
        a, b, c, d = *raised([plan[i], plan[j]], FOOT), *raised([upper[j], upper[i]], HEAD)
        self.corner, self.along, self.wide = a, normalize(sub(b, a)), length(sub(b, a))
        self.left, self.right = dot(sub(d, a), self.along), dot(sub(c, a), self.along)     # where its upper corners are
        rise = sub(sub(d, a), scale(self.along, self.left))
        self.up, self.high = normalize(rise), length(rise)
        self.out = cross(self.along, self.up)

    def at(self, u, v, out=0.0):
        return add(self.corner, add(scale(self.along, u), add(scale(self.up, v), scale(self.out, out))))

    def build(self, piece, holes, mirrored):
        """The wall itself, round its holes (u0, u1, v0, v1)."""
        us = sorted({u for hole in holes for u in hole[:2]})
        vs = [0.0] + sorted({v for hole in holes for v in hole[2:]}) + [self.high]
        def line(v):
            t = v / self.high
            return [self.left * t] + us + [self.wide + (self.right - self.wide) * t]
        for v0, v1 in zip(vs, vs[1:]):
            low, high = line(v0), line(v1)
            for a, b, c, d in zip(low, low[1:], high[1:], high):
                if not any(h[0] < (a + b) / 2.0 < h[1] and h[2] < (v0 + v1) / 2.0 < h[3] for h in holes):
                    places = ((a, v0), (b, v0), (c, v1), (d, v1))
                    cabin.face([self.at(u, v) for u, v in places],
                               [piece.at(self.wide - u if mirrored else u, v) for u, v in places])

    def frame(self, hole, pane, wide=0.048, proud=0.022, deep=0.022, start=0.0):
        """A wooden frame round a hole, and what fills it: glass, or the door. It stands `proud` of the wall, and the pane lies
        `deep` behind the wall; all of it begins `start` before the wall."""
        u0, u1, v0, v1 = hole
        inner = [(u0, v0), (u1, v0), (u1, v1), (u0, v1)]
        outer = [(u0 - wide, v0 - wide), (u1 + wide, v0 - wide), (u1 + wide, v1 + wide), (u0 - wide, v1 + wide)]
        front, back = start + proud, start - deep
        for i in range(4):
            a, b, c, d = outer[i], outer[(i + 1) % 4], inner[(i + 1) % 4], inner[i]
            board(cabin, trimStrip, self.at(*a, front), self.at(*b, front), self.at(*c, front), self.at(*d, front))
            board(cabin, trimStrip, self.at(*a, start), self.at(*b, start), self.at(*b, front), self.at(*a, front), 0.0, 0.4)
            board(cabin, trimStrip, self.at(*d, front), self.at(*c, front), self.at(*c, back), self.at(*d, back), 0.6, 1.0)
        cabin.face([self.at(u, v, back) for u, v in inner], [pane.at(u - u0, v - v0) for u, v in inner])


walls = [Wall(i) for i in range(6)]
back, wallHigh = walls[5], walls[0].high
SILL, LINTEL = 1.12, 1.74          # the windows, above the deck; a person's eyes are at 1.63 m
sideHoles = [(0.15, 0.61, SILL, LINTEL), (0.76, 1.15, SILL, LINTEL)]
cornerHole, frontHole, backHole = (0.05, 0.31, SILL, LINTEL), (0.10, 0.58, SILL, LINTEL), (0.17, 0.565, 1.18, 1.68)
doorHole = (0.72, 1.30, 0.08, 1.80)

# The roof is wider than the walls, most of all over the door, and higher along the middle.
eaves = shifted(upper, (0.12, 0.15, 0.18, 0.15, 0.12, 0.36))
half, roofBack = max(x for x, z in eaves), max(z for x, z in eaves)
roofWide, roofLong = 2.0 * half, roofBack - min(z for x, z in eaves)


def crownOf(x):
    """How high the roof is at x."""
    return HEAD + 0.045 + 0.080 * (1.0 - (x / half) ** 2)


# --- The cabin: its pictures --------------------------------------------------------------------------------

def boarded(wide, eave, holes):
    """A wall of narrow upright boards under paint. `eave`: how far the roof stands over; water has run down from the lower
    corners of its windows."""
    falls = [(u, hole[2] - 0.05) for hole in holes for u in (hole[0] - 0.03, hole[1] + 0.03)]
    def row(v, y):
        c, c2, s = cloud[(y + 50) & DOWN], cloud[(y + 290) & DOWN], salt[y & DOWN]
        d, off = drips[(y + 40) & DOWN], flakes[(y + 60) & DOWN]
        shade = (1.0 - hidden(wallHigh - v, eave)) * (1.0 - 0.6 * hidden(v, 0.5))
        foot = ramp(0.45, 0.0, v)
        near = [(u0, 0.55 * ramp(v0 - 0.65, v0, v)) for u0, v0 in falls if v < v0]
        def texel(u, x):
            i = x & ALL
            k = math.floor(u / 0.092)
            seam, post = min(u % 0.092, 0.092 - u % 0.092), min(u, wide - u) - 0.045
            if post < 0.012:                                # an upright at either end covers the corner
                k, seam = 50, abs(post)
            color = scale(CREAM, (0.5 + 0.5 * tones[(k + 12) & 63]) * (1.0 + 0.05 * c[i] + 0.03 * s[i]))
            color, rough, z = chipped(color, 0.60 + 0.12 * c[i], 0.0003 * c[i] + (0.006 if post < 0.0 else 0.0),
                                      off[i] + 0.35 * c2[i] + 0.12 * foot + (0.10 if post < 0.0 else 0.0) - 0.68, PRIMER)
            dirty = 0.07 + 0.10 * d[i] + 0.38 * foot * (0.75 + c[i])
            for u0, strong in near:
                dirty += strong * math.exp(-((u - u0) / 0.022) ** 2) * (0.7 + 0.8 * d[i])
            color = stained(color, (0.150, 0.110, 0.065), dirty)
            gap = ramp(0.0085, 0.0020, seam)
            return scale(color, 1.0 - 0.50 * gap), shade * (1.0 - 0.25 * gap), rough, 0.0, z - 0.002 * gap
        return texel
    return row


def canvas(v, y):
    """The roof from above, from its back edge on: painted canvas on boards that show through, with two seams across it.
    Water stands along its edges, and rust has run down from the stovepipe."""
    c, c2, s, off = cloud[(y + 130) & DOWN], cloud[(y + 400) & DOWN], salt[y & DOWN], flakes[y & DOWN]
    seam, pipeU, pipeV = min(abs(v - roofLong / 3.0), abs(v - roofLong / 1.5)), PIPE[0] + half, roofBack - PIPE[1]
    mastV = roofBack - MAST[1]
    def texel(u, x):
        i = x & ALL
        edge, gap = min(u, roofWide - u, v, roofLong - v), abs((u - half + 0.08) % 0.16 - 0.08)
        color = scale(GREY, 1.0 + 0.12 * c[i] + 0.05 * s[i])
        dirty = 0.14 + 0.95 * c2[i] + 0.50 * ramp(0.22, 0.03, edge) + 0.22 * ramp(0.014, 0.0, gap)
        color = stained(color, (0.150, 0.140, 0.105), dirty)
        pipe, mast = math.hypot(u - pipeU, v - pipeV), math.hypot(u - half, v - mastV)
        rust = 0.65 * ramp(0.14, 0.05, pipe) + 0.35 * ramp(0.14, 0.07, mast)
        if u < pipeU:
            rust += 0.50 * ramp(0.055, 0.0, abs(v - pipeV + 0.05 * c[i])) * ramp(-0.35, pipeU, u) * (0.7 + c2[i])
        color = stained(color, (0.200, 0.110, 0.055), rust)
        loss = off[i] + 0.35 * c2[(i + 500) & ALL] + 0.20 * ramp(0.05, 0.0, edge) - 0.66
        color, rough, z = chipped(color, 0.70 + 0.2 * c[i], 0.0, loss, (0.42, 0.39, 0.32))
        z += 0.0025 * ramp(0.020, 0.013, seam) - 0.0012 * ramp(0.014, 0.0, gap) + 0.0002 * ((x + y) & 1)
        if 0.013 < seam < 0.022:
            color = scale(color, 0.66)
        return color, 1.0, rough, 0.0, z
    return texel


def soffit(v, y):
    """The boards under the roof, in its shadow."""
    c, gap = cloud[(y + 77) & DOWN], ramp(0.016, 0.002, min(v % 0.115, 0.115 - v % 0.115))
    return lambda u, x: (scale(CREAM, (0.88 + 0.12 * c[x & ALL]) * (1.0 - 0.45 * gap)), 0.55, 0.65, 0.0, -0.002 * gap)


def door(v, y):
    """The door, 0.58 by 1.72: oiled wood, with upright boards below and a window above."""
    c, rows = cloud[(y + 210) & DOWN], wood(y, 31)
    across = v < 0.12 or v > 1.60 or abs(v - 0.94) < 0.06
    def texel(u, x):
        i = x & ALL
        upright = min(u, 0.58 - u) < 0.09
        g = rows[3 + int(2.9 * c[i])][i] if across and not upright else grain[(3 * x) & DOWN][(2 * y) & ALL]
        light, sky, z = 1.0 + 0.45 * g + 0.15 * c[i], 0.88, 0.0006 * g
        inner = min(min(u, 0.58 - u) - 0.09, v - 0.12, 0.88 - v)        # how far inside the boards' panel
        if inner > 0.0:
            z -= 0.008
            if inner < 0.02:
                light, sky = light * (0.45 + 27.0 * inner), sky * (0.6 + 20.0 * inner)
            elif abs((u - 0.29) % 0.10 - 0.05) < 0.004:
                light, z = light * 0.4, z - 0.002
        worn = max(0.0, min(1.0, 0.18 + 0.8 * c[i] + 0.5 * ramp(0.35, 0.0, v)))
        return scale(mix(OILED, WORN, worn), light), sky, 0.60 + 0.2 * worn, 0.0, z
    return texel


def glass(v, y):
    """A pane, dark and smooth, with a little salt on it."""
    c = cloud[(y + 20) & DOWN]
    def texel(u, x):
        haze = max(0.0, 0.10 + 0.25 * c[x & ALL])
        return mix((0.010, 0.017, 0.020), (0.075, 0.085, 0.085), 0.35 * haze), 0.95, 0.05 + 0.22 * haze, 0.0, 0.0
    return texel


RING = [(0.235 + 0.052 * math.cos(math.radians(60 * k)), 0.052 * math.sin(math.radians(60 * k))) for k in range(-1, 5)]

cabinPictures = Atlas("Cabin", CREAM)
backPiece = cabinPictures.paint(4, 4, 216, 285, back.wide, wallHigh, boarded(back.wide, 0.36, [backHole]))
wallPiece = cabinPictures.paint(228, 4, 204, 285, walls[0].wide, wallHigh, boarded(walls[0].wide, 0.12, sideHoles))
cornerPiece = cabinPictures.paint(440, 4, 72, 285, walls[1].wide, wallHigh, boarded(walls[1].wide, 0.15, [cornerHole]))
frontPiece = cabinPictures.paint(520, 4, 102, 285, walls[2].wide, wallHigh, boarded(walls[2].wide, 0.18, [frontHole]))
roofPiece = cabinPictures.paint(630, 4, 228, 310, roofWide, roofLong, canvas)
doorPiece = cabinPictures.paint(866, 4, 88, 258, 0.58, 1.72, door)
whiteCork = cabinPictures.paint(962, 4, 26, 100, 1.0, 5.0, plain((0.62, 0.60, 0.55), 0.62), turned(RING, 12, math.radians(60)))
redCork = cabinPictures.paint(996, 4, 24, 100, 1.0, 5.0, plain(RED, 0.62), turned(RING, 12, math.radians(60)))
redLamp = cabinPictures.paint(962, 112, 12, 12, 1.0, 1.0, plain((0.22, 0.012, 0.010), 0.50, 0.0))
greenLamp = cabinPictures.paint(982, 112, 12, 12, 1.0, 1.0, plain((0.010, 0.13, 0.060), 0.50, 0.0))
clearLamp = cabinPictures.paint(1002, 112, 12, 12, 1.0, 1.0, plain((0.50, 0.50, 0.46), 0.50, 0.0), rounded(4))
panePiece = cabinPictures.paint(4, 297, 100, 100, 0.66, 0.66, glass)
soffitPiece = cabinPictures.paint(112, 297, 150, 140, roofWide, roofLong, soffit)
trimStrip = cabinPictures.paint(0, 450, WIDTH, 22, 6.8, 1.0, timber(scale(OILED, 0.85), WORN, 0.16, 0.62, 12))
sparStrip = cabinPictures.paint(0, 480, WIDTH, 10, 6.8, 1.0, timber(OILED, WORN, 0.30, 0.62, 57, edges=(-1.0, 2.0)), rounded(4))
cabinIron = cabinPictures.paint(0, 500, WIDTH, 10, 6.8, 1.0, iron, rounded(4))


# --- The cabin: its shape -----------------------------------------------------------------------------------

# The walls, with their windows. The port side wears the starboard side's picture, mirrored.
starboard, slant = (wallPiece, sideHoles), (cornerPiece, [cornerHole])
for i, (piece, holes) in enumerate((starboard, slant, (frontPiece, [frontHole]), slant, starboard, (backPiece, [backHole]))):
    if i in (3, 4):
        holes = [(walls[i].wide - u1, walls[i].wide - u0, v0, v1) for u0, u1, v0, v1 in holes]
    walls[i].build(piece, holes, i in (3, 4))
    for hole in holes:
        walls[i].frame(hole, panePiece)

# The door, with its window and its handle, and a lifebuoy beside it.
back.frame(doorHole, doorPiece, 0.05, 0.040, -0.014)
back.frame((0.85, 1.17, 1.16, 1.64), panePiece, 0.03, 0.016, -0.004, 0.014)
handle = [back.at(1.255, v, out) for v, out in ((0.94, 0.014), (0.94, 0.055), (1.08, 0.055), (1.08, 0.014))]
tube(cabin, cabinIron, handle, 0.009, 4)
lathe(cabin, [whiteCork, whiteCork, redCork], back.at(0.37, 0.58, 0.045), back.out, RING, 12)

# A plank round the walls' foot. Its lines run the other way than the walls: from right to left, seen from outside.
rows = [raised(closed(around(y, out))[::-1], y) for y, out in ((0.850, 0.020), (0.935, 0.020), (0.950, 0.0))]
skin(cabin, trimStrip, rows, lengths(closed(plan))[::-1], (0.0, 0.8, 1.0))

# A moulding below the windows, from one side of the door round to the other. It breaks the height of the walls.
rows = []
for y, out in ((1.815, 0.0), (1.820, 0.024), (1.866, 0.024), (1.876, 0.0)):
    near, far = ((plan[5][0] + u, plan[5][1] + out) for u in (doorHole[0] - 0.045, doorHole[1] + 0.045))
    rows.append(raised([near] + around(y, out)[::-1] + [far], y))
skin(cabin, trimStrip, rows, lengths([(x, z) for x, y, z in rows[0]]), (0.0, 0.2, 0.8, 1.0))


def ends(x):
    """Where the roof begins and ends at x: its front and its back edge."""
    hits = [z0 + (z1 - z0) * (x - x0) / (x1 - x0) for (x0, z0), (x1, z1) in zip(eaves, eaves[1:] + eaves[:1])
            if abs(x1 - x0) > 1e-6 and min(x0, x1) - 1e-6 <= x <= max(x0, x1) + 1e-6]
    return min(hits), max(hits)


# The roof: strips from the front to the back, boards below them, and a wooden edge all the way round.
cuts = sorted({round(x, 5) for x, z in eaves} | {0.0, 0.21, -0.21, 0.56, -0.56})
for x0, x1 in zip(cuts, cuts[1:]):
    places = [(x0, ends(x0)[1]), (x1, ends(x1)[1]), (x1, ends(x1)[0]), (x0, ends(x0)[0])]
    places = [p for i, p in enumerate(places) if math.dist(p, places[i - 1]) > 1e-4]       # the outermost have three corners
    cabin.face([(x, crownOf(x), z) for x, z in places], [roofPiece.at(x + half, roofBack - z) for x, z in places])
cabin.face(raised(eaves[::-1], HEAD - 0.006), [soffitPiece.at(x + half, roofBack - z) for x, z in eaves[::-1]])
gone = 0.0
for a, b in zip(eaves, eaves[1:] + eaves[:1]):
    between = [x for x in cuts if min(a[0], b[0]) + 1e-4 < x < max(a[0], b[0]) - 1e-4]
    between = between if b[0] > a[0] else between[::-1]
    line = [a] + [(x, a[1] + (b[1] - a[1]) * (x - a[0]) / (b[0] - a[0])) for x in between] + [b]
    for p, q in zip(line, line[1:]):
        board(cabin, trimStrip, *raised([p, q], HEAD - 0.006), *raised([q, p], [crownOf(q[0]), crownOf(p[0])]), start=gone)
        gone += math.dist(p, q)

# On the roof: two rails to hold on to, and an oar on two blocks.
for x in (-0.55, 0.55):
    y = crownOf(x)
    tube(cabin, sparStrip, [(x, y + 0.055, 0.47), (x * 0.97, y + 0.058, -0.68)], 0.016, 5, "se")
    for z in (0.42, -0.10, -0.62):
        block(cabin, sparStrip, x - 0.013, x + 0.013, y - 0.01, y + 0.05, z - 0.03, z + 0.03, "se")
y = crownOf(0.30)
tube(cabin, sparStrip, [(0.28, y + 0.030, -1.42), (0.31, y + 0.030, 0.08)], [0.018, 0.021], 5, "se")
beam(cabin, sparStrip, (0.31, y + 0.030, 0.06), (0.322, y + 0.030, 0.62), 0.045, 0.036, UP, (0.135, 0.014))
for z in (-1.0, -0.1):
    block(cabin, trimStrip, 0.24, 0.36, y - 0.01, y + 0.014, z - 0.02, z + 0.02)

# The lights that say which way a boat goes: green to starboard, red to port, each before a board.
for side, lamp in ((1.0, greenLamp), (-1.0, redLamp)):
    x, y = 0.63 * side, crownOf(0.63) - 0.01
    block(cabin, trimStrip, x - 0.008, x + 0.008, y, y + 0.130, -0.96, -0.76)
    x += 0.034 * side
    block(cabin, lamp, x - 0.026, x + 0.026, y + 0.020, y + 0.105, -0.89, -0.83, "")

# A stovepipe under its hat, a searchlight, and a short mast with a lamp.
x, z = PIPE
y = crownOf(x)
tube(cabin, cabinIron, [(x, y - 0.01, z), (x, y + 0.17, z)], 0.036, 7)
tube(cabin, cabinIron, [(x, y + 0.155, z), (x, y + 0.205, z)], [0.066, 0.014], 7, "se")
y = crownOf(0.0)
block(cabin, cabinIron, -0.03, 0.03, y - 0.01, y + 0.05, -1.29, -1.23, "se")
tube(cabin, cabinIron, [(0.0, y + 0.10, -1.18), (0.0, y + 0.10, -1.24), (0.0, y + 0.10, -1.33)], [0.030, 0.062, 0.068], 8, "s")
disc(cabin, clearLamp, circle((0.0, y + 0.10, -1.325), (-1.0, 0.0, 0.0), UP, 0.068, 8), 0.5, 0.5, 0.4, 0.1)
x, z = MAST
block(cabin, trimStrip, x - 0.06, x + 0.06, y - 0.01, y + 0.03, z - 0.06, z + 0.06)
tube(cabin, sparStrip, [(x, y + 0.02, z), (x, 3.05, z)], [0.032, 0.026], 6)
tube(cabin, cabinIron, [(x, 3.035, z), (x, 3.055, z)], 0.046, 6, "se")
tube(cabin, clearLamp, [(x, 3.05, z), (x, 3.130, z)], 0.037, 6)
tube(cabin, cabinIron, [(x, 3.130, z), (x, 3.170, z)], [0.048, 0.012], 6, "se")


# --- Out with it --------------------------------------------------------------------------------------------

materials, meshes, total = [], [], 0
for name, shape, pictures in (("Hull", hull, hullPictures), ("Deck", onDeck, deckPictures), ("Cabin", cabin, cabinPictures)):
    files = pictures.write()
    materials.append(material("Boat", name, None, None, pictures=files))
    meshes.append(mesh("Boat", name, shape.points, shape.faces, name, shape.uvs))
    total += shape.triangles()
    print(f"{name}: {shape.triangles()} triangles; " + ", ".join(f"{f} {os.path.getsize(f) // 1024} KB" for f in files.values()))
write("Boat.usda", "Boat", materials, meshes)
print(f"Boat.usda: {total} triangles, {os.path.getsize('Boat.usda') // 1024} KB; {time.process_time():.0f} s")
