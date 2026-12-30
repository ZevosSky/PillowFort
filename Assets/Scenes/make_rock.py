# Assets/Scenes/make_rock.py
# Writes the rock in the sea (Chapter 31): Rock.usda, and three pictures in Textures/: its colour, its normal map, and how much of
# the sky each place sees together with its roughness. Run it once, in this folder:
#     python make_rock.py             a minute and a half
#     python make_rock.py 512         small pictures in a few seconds, to try a change
# Plain Python 3, standard library only. Not part of the build: what it writes is committed.
# Y is up, in metres. No normals are written, so the importer gives every facet its own (Chapter 14), which suits a rock.

import math
import os
import random
import struct
import sys
import zlib
from array import array
from operator import mul


# --- Pictures ---------------------------------------------------------------------------------------------

def write_png(path, width, height, pixel, palette=None):
    """An 8-bit PNG. Row 0 is the top row of the picture, t = 1 of a texture coordinate. `pixel` is a function: pixel(x, y)
    gives (r, g, b), 0 to 255. Or it is the bytes of the whole picture. With a `palette`, a list of up to 256 colours,
    there is only one byte for each texel, the number of its colour."""
    data = pixel
    if callable(pixel): data = bytes(max(0, min(255, round(c))) for y in range(height) for x in range(width) for c in pixel(x, y))
    line = width if palette else 3 * width
    before, rows = bytes(line), bytearray()
    small = bytes(min(v, 256 - v) for v in range(256))      # how far a byte is from 0, either way round
    for y in range(height):
        row = data[y * line:(y + 1) * line]; tries = [bytes(row)]
        if not palette:                                     # the row as differences: to its left, to the row above, to both,
            left, corner, guess = bytes(3) + row[:-3], bytes(3) + before[:-3], bytearray()      # or to the best guess of the three
            for a, b, c, d in zip(row, left, before, corner):
                p, q, r = abs(c - d), abs(b - d), abs(b + c - d - d)
                guess.append((a - (b if p <= q and p <= r else c if q <= r else d)) & 255)
            tries += [bytes([(a - b) & 255 for a, b in zip(row, left)]), bytes([(a - b) & 255 for a, b in zip(row, before)]),
                      bytes([(a - (b + c >> 1)) & 255 for a, b, c in zip(row, left, before)]), bytes(guess)]
        best = min(range(len(tries)), key=lambda k: sum(tries[k].translate(small)))             # the smallest numbers pack best
        rows.append(best); rows += tries[best]; before = row
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 3 if palette else 2, 0, 0, 0)))
        if palette: f.write(chunk(b"PLTE", bytes(c for color in palette for c in color)))
        f.write(chunk(b"IDAT", zlib.compress(bytes(rows), 9)) + chunk(b"IEND", b""))


def few_colors(r, g, b, count=256):
    """The `count` colours that stand best for all the texels, whose reds, greens and blues are three rows of bytes; and for
    each texel the number of the nearest one."""
    def pile(colors):
        wide, axis = max((max(c[k] for c in colors) - min(c[k] for c in colors), k) for k in range(3))
        return wide * len(colors) ** 0.5, axis, colors
    every = max(1, len(r) // 20000); piles = [pile(list(zip(r[::every], g[::every], b[::every])))]
    while len(piles) < count:                               # one pile of colours; the widest is cut in two at its middle, again and again
        piles.sort(key=lambda p: p[0]); wide, axis, colors = piles.pop()
        colors = sorted(colors, key=lambda c: c[axis]); half = len(colors) // 2
        piles += [pile(colors[:half]), pile(colors[half:])]
    palette = sorted((tuple(round(sum(c[k] for c in colors) / len(colors)) for k in range(3)) for wide, axis, colors in piles), key=sum)
    nearest, numbers = {}, bytearray()
    for r, g, b in zip(r, g, b):
        key = (r >> 2, g >> 2, b >> 2)
        if key not in nearest:
            far = lambda k: 2 * (palette[k][0] - r) ** 2 + 3 * (palette[k][1] - g) ** 2 + (palette[k][2] - b) ** 2
            nearest[key] = min(range(count), key=far)
        numbers.append(nearest[key])
    return palette, numbers


def srgb(linear):
    """A linear colour component, 0 to 1, as the byte of a colour picture."""
    c = max(0.0, min(1.0, linear))
    return 255.0 * (12.92 * c if c <= 0.0031308 else 1.055 * c ** (1.0 / 2.4) - 0.055)


# --- Writing USD ------------------------------------------------------------------------------------------

def material(root, name, color, roughness, metallic=0.0, pictures=None, wrapT="repeat"):
    """One UsdPreviewSurface. `pictures` may have "color" (sRGB), "normal" (a tangent-space normal map, linear) and
    "orm" (linear: red the occlusion, green the roughness, blue the metal). A picture takes the place of the
    number: nothing is written beside a connection (Chapter 15). But `color` stays in the file, for whoever cannot
    read the picture."""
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
                token inputs:wrapT = "{wrapT}"{extra}
                float2 inputs:st.connect = <{at}/TexCoord.outputs:result>
                float outputs:r
                float outputs:g
                float outputs:b
                float3 outputs:rgb
            }}"""
    lines = ['uniform token info:id = "UsdPreviewSurface"']
    lines.append(f"color3f inputs:diffuseColor.connect = <{at}/Color.outputs:rgb>" if "color" in pictures else f"color3f inputs:diffuseColor = {color}")
    if "orm" in pictures:
        lines += [f"float inputs:occlusion.connect = <{at}/Orm.outputs:r>", f"float inputs:roughness.connect = <{at}/Orm.outputs:g>",
                  f"float inputs:metallic.connect = <{at}/Orm.outputs:b>"]
    else:
        lines += [f"float inputs:roughness = {roughness}", f"float inputs:metallic = {metallic}"]
    if "normal" in pictures:
        lines.append(f"normal3f inputs:normal.connect = <{at}/Normal.outputs:rgb>")
    lines.append("token outputs:surface")
    body = "\n                ".join(lines)
    nodes = ""
    if "color" in pictures:
        nodes += texture("Color", pictures["color"], "sRGB", f"\n                float4 inputs:fallback = {color[:-1]}, 1)")
    if "orm" in pictures:
        nodes += texture("Orm", pictures["orm"], "raw")
    if "normal" in pictures:
        nodes += texture("Normal", pictures["normal"], "raw", "\n                float4 inputs:scale = (2, 2, 2, 1)\n                float4 inputs:bias = (-1, -1, -1, 0)")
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


# --- The rock: what it needs to calculate ------------------------------------------------------------------

def add(a, b, k=1.0):  return (a[0] + b[0] * k, a[1] + b[1] * k, a[2] + b[2] * k)
def sub(a, b):         return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def dot(a, b):         return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b):       return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def length(a):         return math.sqrt(dot(a, a))
def unit(a):           return add((0, 0, 0), a, 1.0 / (length(a) or 1.0))

def step(a, b, x):
    """0 at a, 1 at b, and smooth in between. a may be the bigger one."""
    x = (x - a) / (b - a)
    return 0.0 if x <= 0.0 else 1.0 if x >= 1.0 else x * x * (3.0 - 2.0 * x)

def noise_table(seed):
    """64 x 64 x 64 numbers, about -1 to 1, that go over into each other smoothly and begin again at the end. They are made from
    coarse to fine: 8 numbers a side, then three times twice as many, with new ones of about half the size on top."""
    dice = random.Random(seed); n, size = 8, 1.0; table = [dice.uniform(-1, 1) for _ in range(n ** 3)]
    def finer(table, stride):                                # twice as many along one axis, where neighbours stand `stride` apart
        out = []
        for start in range(0, len(table), n * stride):
            rows = [table[start + i * stride:start + (i + 1) * stride] for i in range(n)]
            for i, row in enumerate(rows):
                for other in (rows[i - 1], rows[(i + 1) % n]): out += [0.75 * p + 0.25 * q for p, q in zip(row, other)]
        return out
    while n < 64:
        for stride in (n * n, n, 1): table = finer(table, stride)
        n *= 2; size *= 0.55; table = [q + dice.uniform(-size, size) for q in table]
    k = 0.36 / math.sqrt(sum(q * q for q in table) / len(table)); wide = []
    for i in range(65):                                      # one layer, row and column more, the first ones again:
        for j in range(65):                                  # so noise() never has to look round the corner
            at = (i & 63) * 4096 + (j & 63) * 64; row = [q * k for q in table[at:at + 64]]; wide += row + row[:1]
    return wide
NOISE = noise_table(1)

def noise(x, y, z, table=NOISE):
    x += 6400.0; y += 6400.0; z += 6400.0; i = int(x); j = int(y); k = int(z); x -= i; y -= j; z -= k
    n = (i & 63) * 4225 + (j & 63) * 65 + (k & 63); m = n + 4225
    a = table[n]; a += (table[n + 1] - a) * z; b = table[n + 65]; b += (table[n + 66] - b) * z; a += (b - a) * y
    c = table[m]; c += (table[m + 1] - c) * z; b = table[m + 65]; b += (table[m + 66] - b) * z; c += (b - c) * y
    return a + (c - a) * x


# --- The rock: its shape -----------------------------------------------------------------------------------
# A ball with a radius of 7 m, in 24 rings of 48 facets. The sea cuts it 3 m above its middle.
#
# It is made of beds of stone that lie on each other. They lean to the right (+X) and a little to the front (+Z), and the
# rings lean with them: two for each bed, one round its upper edge and one round its foot. So the edges of the facets are
# the edges of the beds. Hard beds are massive. Soft ones fall into thin layers and stand back, and then the hard bed
# below them is a bench.

RINGS, SEGMENTS, RADIUS, SEA = 24, 48, 7.0, 3.0
WATERLINE = 6.3                                              # SPRAY_ROCK_WATERLINE: from this circle the waves throw their spray
LEAN, TOWARD = math.radians(17), math.radians(10)
UP = (math.sin(LEAN) * math.cos(TOWARD), math.cos(LEAN), math.sin(LEAN) * math.sin(TOWARD))       # across the beds
DOWN = (math.cos(LEAN) * math.cos(TOWARD), -math.sin(LEAN), math.cos(LEAN) * math.sin(TOWARD))    # along them, the way that water runs
ALONG = cross(UP, DOWN)                                                                           # along them, level
TOP = 6.48                                                   # the upper side of the highest bed; then how thick each is, and is it hard?
BEDS = [(0.42, True), (0.55, False), (0.92, True), (0.34, False), (0.62, True), (0.46, False), (1.40, True), (0.50, False),
        (1.10, True), (0.90, False)]
JOINTS = math.radians(18), math.radians(104)                 # two sets of cracks go across all beds; the way each of them faces

def place(u, v, b): return add(add(add((0, 0, 0), UP, b), DOWN, u), ALONG, v)

def outside(p):
    """Above 0 where the sea and the frost have taken the stone away."""
    x, y, z = p; around = math.atan2(-z, x); wide = math.hypot(x, z)
    reach = 1 / math.hypot(math.cos(around) / 8.4, math.sin(around) / 8.1)
    reach *= 1 + 0.03 * math.sin(3 * around + 0.6) + 0.03 * math.sin(5 * around + 2.0)
    for at, broad, deep in ((-68, 0.12, 0.17), (150, 0.16, 0.12), (60, 0.15, 0.10)):              # three gullies
        reach *= 1 - deep * math.exp(-(math.remainder(around - math.radians(at), 2 * math.pi) / broad) ** 2)
    return max((wide / reach) ** 2.8 + (abs(y) / 7.7) ** 2.8 - 1, wide / 7.4 - 1,
               y - 7.6 + (x + 1.45) * math.tan(math.radians(28)),                                 # its back falls to the right,
               y - 7.7 - (x + 1.65) * math.tan(math.radians(41)),                                 # one face to the left,
               y - 7.7 + (z - 2.1 - 0.12 * x) * math.tan(math.radians(47)),                       # one to the front,
               y - 7.7 - (z + 3.3 + 0.10 * x) * math.tan(math.radians(57)))                       # and one to the back

def lift(p): return 0.13 * noise(p[0] * 3.0, p[1] * 3.0, p[2] * 3.0 + 20)

def worn(p):
    """A little out of its place, together with its neighbours. And where the sea meets it the rock is fuller: the waves throw their
    spray from a circle of 6.3 m, and about half of its points have to lie inside the stone. All this along the beds, so that
    every layer stays where it is."""
    x, y, z = p[0] * 4.0, p[1] * 4.0, p[2] * 4.0
    x, y, z = add(add(p, DOWN, 0.24 * noise(x, y, z)), ALONG, 0.24 * noise(x, y + 30, z))
    k = 1 + 0.08 * step(0.6, 4.2, y) * step(7.2, 4.8, y)
    if y > 0: k = min(k, (7.3 - 0.3 * step(0.8, 2.6, y)) / math.hypot(x, z))                      # but nowhere too far
    q = (x * k, y - (k - 1) * (x * math.cos(TOWARD) + z * math.sin(TOWARD)) * math.tan(LEAN), z * k)
    return add(q, UP, lift(q))

def shape(seed=84):
    """The points of all rings from the top to the bottom, and the levels between the beds, from UP's point of view."""
    dice = random.Random(seed); levels = [TOP]
    for thick, hard in BEDS: levels.append(levels[-1] - thick)
    middles = [(-2.4 * step(2.0, 6.8, b), 0.1 * step(2.0, 6.8, b)) for b in levels]              # the top is not above the ball's middle
    def reach(k, a):
        """From the middle of bed k in the direction a: how far is it to the outside, at the bed's foot?"""
        near, far = 0.0, 9.5
        for _ in range(20):
            r = (near + far) / 2
            if outside(place(middles[k][0] + r * math.cos(a), middles[k][1] + r * math.sin(a), levels[k + 1])) > 0: far = r
            else: near = r
        return near
    # The 48 points of a ring stand in groups. Between two groups goes a joint, and there the wall of a bed can step in or out.
    groups, around = [], []
    while len(around) < SEGMENTS:
        left = SEGMENTS - len(around); n = min(left, dice.choice([3, 3, 4, 4, 5, 6])); n = left if left - n < 3 else n
        groups.append(range(len(around), len(around) + n)); a, wide = (2 * math.pi * k / SEGMENTS for k in (len(around), n))
        around += [a + 0.035 + (wide - 0.07) * i / (n - 1) for i in range(n)]
    def wall(k):
        """How far out bed k stands at its foot, for each of the 48 points."""
        far, out, i = [reach(k, a) for a in around], [0.0] * SEGMENTS, 0
        while i < len(groups):
            group = list(groups[i]); i += 1
            if i < len(groups) and dice.random() < 0.35: group += groups[i]; i += 1               # one wall for two groups
            a = (around[group[0]] + around[group[-1]]) / 2                                        # it would like to face the way that a joint does
            turn = min((math.remainder(JOINTS[0] + q * math.pi / 2 - a, 2 * math.pi) for q in range(-1, 5)), key=abs)
            face = a + turn * 0.5 + dice.uniform(-0.08, 0.08)
            d = sum(far[p] * math.cos(around[p] - face) for p in group) / len(group)
            d += (dice.choice([0.12, 0.05, 0.0, -0.1, -0.5]) if BEDS[k][1] else dice.uniform(-0.55, -0.25)) * min(1.0, d / 4)
            for p in group: out[p] = max(0.6 * far[p], min(1.06 * far[p], d / math.cos(around[p] - face)))
        return out
    # From the bottom up: the foot of a bed stands inside the edge of the bed below it, point by point on the same 48 rays.
    walls = [wall(k) for k in range(len(BEDS))]; rings, edge = [], None
    for k in reversed(range(len(BEDS))):
        middle, low, thick = middles[k], middles[k + 1], levels[k] - levels[k + 1]; foot, top = [], []
        for i, a in enumerate(around):
            shift = (middle[0] - low[0]) * math.cos(a) + (middle[1] - low[1]) * math.sin(a); r = walls[k][i] + shift
            if edge and place(low[0] + r * math.cos(a), low[1] + r * math.sin(a), levels[k + 1])[1] > -0.5: r = min(r, edge[i] - 0.08)
            slant = (0.08 if BEDS[k][1] else 0.28) + 1.1 * math.tan(LEAN) * max(0.0, math.cos(a))                   # so that nothing hangs over
            foot.append(r); top.append(r - shift - thick * slant)
        rings = [(levels[k], middle, top), (levels[k + 1], low, foot)] + rings; edge = top
    rings.insert(0, (levels[0], middles[0], [0.45 * r for r in rings[0][2]]))
    start, left = math.acos(levels[-1] / RADIUS), RINGS - 1 - len(rings)
    for polar in (start + (math.pi - start) * i / (left + 1) for i in range(1, left + 1)):        # what is always under water is a plain ball
        rings.append((RADIUS * math.cos(polar), (0, 0), [RADIUS * math.sin(polar)] * SEGMENTS))
    points = [place(*middles[0], levels[0])]
    points += [place(m[0] + r * math.cos(a), m[1] + r * math.sin(a), b) for b, m, ring in rings for r, a in zip(ring, around)]
    return [worn(p) for p in points + [place(0, 0, -RADIUS)]], levels

points, levels = shape()

def corner(ring, segment): return 0 if ring == 0 else len(points) - 1 if ring == RINGS else 1 + (ring - 1) * SEGMENTS + segment % SEGMENTS
def corners(r, s): return [points[corner(*q)] for q in ((r, s), (r + 1, s), (r + 1, s + 1), (r, s + 1))]
faces = [[corner(0, 0), corner(1, s), corner(1, s + 1)] for s in range(SEGMENTS)]                 # the cap round the top
faces += [[corner(r, s), corner(r + 1, s), corner(r + 1, s + 1), corner(r, s + 1)] for r in range(1, RINGS - 1) for s in range(SEGMENTS)]
faces += [[corner(RINGS, 0), corner(RINGS - 1, s + 1), corner(RINGS - 1, s)] for s in range(SEGMENTS)]      # and the one round the bottom

def facet(face):
    """The normal of a facet, the same as the importer's, its area and its middle."""
    q = [points[i] for i in face]; n = (0.0, 0.0, 0.0)
    for a, b in zip(q, q[1:] + q[:1]): n = add(n, cross(a, b))
    return unit(n), length(n) / 2, tuple(sum(p[c] for p in q) / len(q) for c in range(3))
FACETS = [[facet(face) for face in faces[r * SEGMENTS:(r + 1) * SEGMENTS]] for r in range(RINGS)]

def outline(level):
    """How far out the stone reaches at a level, in the 96 directions from which the waves throw their spray (SprayTypes.h)."""
    far, rays = [0.0] * 96, [(math.cos(2 * math.pi * i / 96), math.sin(2 * math.pi * i / 96)) for i in range(96)]
    for face in faces:
        first, *others = (points[i] for i in face)
        for b, c in zip(others, others[1:]):                 # its triangles, and where the level cuts each of them
            cut = [add(p, sub(q, p), (level - p[1]) / (q[1] - p[1])) for p, q in ((first, b), (b, c), (c, first)) if (p[1] - level) * (q[1] - level) < 0]
            if len(cut) == 2:
                for i, (x, z) in enumerate(rays):            # on which side of the ray lies each end of the cut?
                    p, q = (x * end[2] - z * end[0] for end in cut)
                    if p * q <= 0 and p != q: end = add(cut[0], sub(cut[1], cut[0]), p / (p - q)); far[i] = max(far[i], x * end[0] + z * end[2])
    return far

def report():
    """The numbers that the guide and the simulation count on."""
    steep = min(n[1] for row, line in zip(FACETS, range(RINGS)) for s, (n, area, c) in enumerate(row) if min(p[1] for p in corners(line, s)) > 0)
    top, wide = max(p[1] for p in points) - SEA, max(math.hypot(p[0], p[2]) for p in points if p[1] > 0)
    print(sum(len(f) - 2 for f in faces), f"triangles. The top is {top:.2f} m above the mean sea level. Above y = 0 it reaches {wide:.2f} m,",
          f"and where it hangs over most, a normal has y = {steep:.2f}.")
    for level in (SEA, SEA - 1, SEA + 1):
        far = outline(level); inside = sum(r > WATERLINE for r in far)
        print(f"Its edge at y = {level:.0f}: least {min(far):.2f} m, greatest {max(far):.2f} m, mean {sum(far) / 96:.2f} m; {inside} of 96 points inside.")


# --- The rock: how it lies in the pictures -----------------------------------------------------------------
# Once around in s, from the bottom to the top in t. A ring gets as many rows of texels as it is wide, in metres, and few
# if it is under water.

WIDTH = int(sys.argv[1]) if len(sys.argv) > 1 else 2048
HEIGHT = WIDTH // 2
T = [1.0]
for r in range(RINGS):
    sides = [corners(r, s)[:2] for s in range(SEGMENTS)]
    T.append(T[-1] - 0.02 - sorted(length(sub(a, b)) * (0.12 + 0.88 * step(-0.6, 0.9, (a[1] + b[1]) / 2)) for a, b in sides)[SEGMENTS * 9 // 10])
T = [(t - T[-1]) / (T[0] - T[-1]) for t in T]                # t of each ring of points
S = [s / SEGMENTS for s in range(SEGMENTS + 1)]
uvs = [[((S[s] + S[s + 1]) / 2, 1.0), (S[s], T[1]), (S[s + 1], T[1])] for s in range(SEGMENTS)]
uvs += [[(S[s], T[r]), (S[s], T[r + 1]), (S[s + 1], T[r + 1]), (S[s + 1], T[r])] for r in range(1, RINGS - 1) for s in range(SEGMENTS)]
uvs += [[((S[s] + S[s + 1]) / 2, 0.0), (S[s + 1], T[RINGS - 1]), (S[s], T[RINGS - 1])] for s in range(SEGMENTS)]

def row_of(y, height):
    """The ring in which a row of texels lies, and how far down in it, 0 to 1."""
    t = 1.0 - (y + 0.5) / height; ring = next(r for r in range(RINGS) if t >= T[r + 1])
    return ring, (T[ring] - t) / (T[ring] - T[ring + 1])

def columns(width):
    """For each segment, the texels of a row that lie in it, and how far across it each one is, 0 to 1."""
    first = [(2 * s * width + SEGMENTS - 1) // (2 * SEGMENTS) for s in range(SEGMENTS + 1)]
    return [[(x, (x + 0.5) * SEGMENTS / width - s) for x in range(first[s], first[s + 1])] for s in range(SEGMENTS)]


# --- The rock: the stone -----------------------------------------------------------------------------------

def sky_seen():
    """How much of the sky each facet sees near its four corners. Every facet that stands over it takes its share away."""
    others = [(n, area, c) for row in FACETS for n, area, c in row if c[1] > -1.0]
    def seen(p, n):
        hidden = 0.0
        for m, area, q in others:
            x = q[0] - p[0]; y = q[1] - p[1]; z = q[2] - p[2]; above = n[0] * x + n[1] * y + n[2] * z
            if above > 0.0:
                facing = -(m[0] * x + m[1] * y + m[2] * z)
                if facing > 0.0: d = x * x + y * y + z * z; hidden += above * facing / d * area / (math.pi * d + area)
        return 1.0 - min(0.85, hidden)
    def quarters(r, s):
        n, area, c = FACETS[r][s]
        return [seen(add(add(p, sub(c, p), 0.15), n, 0.02), n) for p in corners(r, s)] if c[1] > -1.0 else [1.0] * 4
    return [[quarters(r, s) for s in range(SEGMENTS)] for r in range(RINGS)]
SEEN = sky_seen()

# What there is across the beds, for every centimetre from -8 to 9 m: which bed, which layer in it, how far the layer's face stands
# out (in metres), how light it is, how brown; and for each layer how long the blocks are that it breaks into.
BED, LAYER, OUT, TONE, WARM, LONG = [0] * 1700, [0] * 1700, [0.0] * 1700, [1.0] * 1700, [0.0] * 1700, []
HARD = [True] + [hard for thick, hard in reversed(BEDS)] + [True]
def lay_beds():
    dice = random.Random(4); at = 0
    for bed, top in enumerate(sorted(int(b * 100) + 800 for b in levels) + [1690]):
        hard = HARD[bed]; light = dice.uniform(0.98, 1.12) if hard else dice.uniform(0.78, 0.92); brown = dice.uniform(-0.6, 0.6) if hard else dice.uniform(0.2, 1.4)
        while at < top:
            end = at + dice.choice([26, 38, 60, 90] if hard else [4, 5, 7, 9, 13]); end = top if top - end < (14 if hard else 4) else end
            out = dice.uniform(0.0, 0.025) if hard else dice.uniform(-0.05, 0.015); tone = light * dice.uniform(0.92, 1.08); warm = brown + dice.uniform(-0.5, 0.5)
            for i in range(at, end):
                k = min(1.0, (min(i - at, end - i - 1) + 0.5) / (7.0 if hard else 2.5)) ** 0.5   # its edges are round
                BED[i], LAYER[i], TONE[i], WARM[i] = bed, len(LONG), tone, warm; OUT[i] = out * k - (0.030 if hard else 0.018) * (1 - k)
            LONG.append(dice.uniform(0.9, 1.9) if hard else max(0.16, dice.uniform(1.5, 5.0) * (end - at) / 100)); at = end
        for i in range(top - 2, top + 3): OUT[i] = -0.065; TONE[i] = 0.75                         # the gap between two beds
lay_beds()

def joints(seed, face):
    """One set of cracks: the way it faces; and for every centimetre from -9 to 9 m how far the next crack is, and which one that is."""
    dice = random.Random(seed); at, cracks = -9.0, []
    while at < 9.0: cracks.append(at); at += dice.choice([0.45, 0.7, 0.9, 1.3, 1.7])
    which = [min(range(len(cracks)), key=lambda k: abs(cracks[k] - i / 100 + 9.0)) for i in range(1800)]
    return place(math.cos(face), math.sin(face), 0), [abs(cracks[k] - i / 100 + 9.0) for i, k in enumerate(which)], which
(FACE1, WAY1, CRACK1), (FACE2, WAY2, CRACK2) = joints(2, JOINTS[0]), joints(3, JOINTS[1])
dice = random.Random(77); DICE = [dice.random() for _ in range(1024)]; OPEN = [max(0.0, d * 1.5 - 0.6) for d in DICE]
dice = random.Random(12); SAND = sum(([dice.uniform(-1, 1)] * dice.choice([3, 4, 6, 9]) for _ in range(60)), [])[:256]

def weed(x, y, z):
    """Above 0 where a patch of weed sits, up to about a metre above the mean sea level."""
    return 0.7 * noise(x * 5.5, y * 2.6 + 11, z * 5.5) + 0.6 * noise(x * 11.0, y * 6.0, z * 11.0 + 40) + min(0.20, 0.8 * (3.60 - y))

def stone(x, y, z, n0, n1, lifted, slope, cut, cut1, cut2, seen):
    """One point of the rock: how far it stands out, in metres, how much sky it sees, its roughness and its colour. n0 and n1 are
    noise, metres wide and an arm wide. slope is the y of the facet's normal; cut, cut1 and cut2 say how squarely the facet cuts
    through the beds and through the two sets of joints, 0 to 1."""
    n2 = noise(x * 13.0, y * 13.0 + 7, z * 13.0)             # a hand wide
    n3 = noise(y * 37.0, z * 37.0, x * 37.0 + 5)             # a finger wide
    n4 = NOISE[(int(z * 83.0 + 6400) & 63) * 4225 + (int(x * 83.0 + 6400) & 63) * 65 + (int(y * 83.0 + 6400) & 63)]      # the grain
    b = 100 * (x * UP[0] + y * UP[1] + z * UP[2] - lifted + 0.02 * n1 + 0.03 * n2 + 0.015 * n3) + 797.0 + 3.0 * cut; i = int(b); k = b - i
    bed, layer, tone, warm = BED[i], LAYER[i], TONE[i], WARM[i]; out = (OUT[i] * (1 - k) + OUT[i + 1] * k) * cut; hard = HARD[bed]
    # The layer has broken into blocks, and each stands out a little more or less than the next.
    q1 = x * FACE1[0] + y * FACE1[1] + z * FACE1[2] + 0.07 * n1 + 0.05 * n2 + 0.02 * n3 + 9.0
    q2 = x * FACE2[0] + y * FACE2[1] + z * FACE2[2] + 0.07 * n1 - 0.05 * n2 + 0.02 * n3 + 9.0
    block = DICE[(int((q1 if cut1 > cut2 else q2) / LONG[layer] + 7.3 * DICE[layer & 1023]) * 91 + layer * 37) & 1023]
    if hard: stand = -0.045 if block < 0.15 else 0.0 if block < 0.7 else 0.03
    else: stand = -0.03 if block < 0.25 else 0.0 if block < 0.7 else 0.02
    stand *= cut * (0.6 + 0.8 * n0)
    if cut < 0.75:                                           # the top of a bed is a pavement
        stand += (0.03 * DICE[(int(q1 * 1.4) * 57 + int(q2 * 1.1) * 23 + bed * 7) & 1023] - 0.015) * (1 - cut)
    # Joints go through whole beds.
    crack = 0.0; i = int(q1 * 100); wide = OPEN[(CRACK1[i] * 37 + bed * 11) & 1023] * step(0.60, 0.85, cut1)
    if wide > 0.05: crack = max(0.0, wide * (1 - WAY1[i] / (0.016 + 0.028 * wide)))
    i = int(q2 * 100); wide = OPEN[(CRACK2[i] * 53 + bed * 29) & 1023] * step(0.60, 0.85, cut2)
    if wide > 0.05: crack = max(crack, wide * (1 - WAY2[i] / (0.016 + 0.028 * wide)))
    # A hard bed shows fine lines, aslant: sand that a current once laid down. And its skin comes off in flakes.
    fine = flake = 0.0
    if hard:
        fine = SAND[int((b - (q1 + 0.6 * q2) * (34 if bed & 2 else -28)) * 2.0 + 4000) & 255] * cut
        flake = math.floor(2.4 * n1 + 1.7 * n2 + 0.4 * n3)
    pit = step(0.42, 0.75, n3 + 0.35 * n4 + 0.3 * n1); gap = max(0.0, -out - 0.02)
    calm = step(4.9, 3.6, y); high = (out + stand) * (1 - 0.4 * calm)                                # the waves have smoothed it further down
    high += (0.013 * flake + 0.024 * abs(n2) + 0.012 * n3) * (1 - 0.5 * calm) + 0.02 * n1 + 0.006 * fine + 0.005 * n4
    high -= 0.012 * pit + 0.08 * crack
    seen *= 1.0 - 0.7 * crack - 6.0 * gap; warm += 8.0 * gap  # rust seeps out between the beds
    v = 1 + 0.14 * n0 + 0.10 * n1 + 0.08 * n2 + 0.11 * n3 + 0.17 * n4 + 0.12 * (block - 0.5) + 0.07 * fine + 0.03 * (flake % 3 - 1)
    v *= tone * (1 - 0.55 * crack) * (1 - 0.22 * pit)
    red, green, blue, rough = 0.410 * v * (1 + 0.05 * warm), 0.381 * v, 0.350 * v * (1 - 0.08 * warm), 0.92
    # Above the spray there is lichen, grey and ochre.
    dry = step(5.7, 6.5, y + 0.5 * n1)
    if dry > 0:
        k = dry * step(0.26, 0.32, noise(x * 9.0 + 40, y * 9.0, z * 9.0) + 0.25 * n0 + 0.10 * slope + 0.22 * n3 + 0.15 * n4) * (0.55 + 0.4 * n4)
        if k > 0: red += (0.43 - red) * k; green += (0.435 - green) * k; blue += (0.38 - blue) * k; high += 0.004 * k
        k = dry * step(0.46, 0.54, noise(x * 26.0, y * 26.0 + 50, z * 26.0) - 0.45 * n0 + 0.3 * n1 + 0.3 * n4 - 0.10 * (y - 6.0)) * 0.6
        if k > 0: red += (0.36 - red) * k; green += (0.255 - green) * k; blue += (0.105 - blue) * k; high += 0.003 * k
        # What the birds leave: at the top, and down from the edges.
        k = step(6.0, 7.3, y) * step(0.26, 0.42, noise(x * 9.0, y * 1.8 + 11, z * 9.0) + 0.25 * n2 + 0.15 * n4 + 0.25 * slope * step(6.5, 7.3, y)) * 0.8
        if k > 0: red += (0.62 - red) * k; green += (0.61 - green) * k; blue += (0.56 - blue) * k
    # As high as the waves throw their water it is wet, and dark with it. At the upper edge the water runs down in tongues; what stands
    # out is dry first, and the cracks are dry last.
    tongue = 0.6 * noise(x * 4.0 + 20, y * 0.6, z * 4.0) + 0.9 * noise(x * 11.0, y * 1.1 + 40, z * 11.0)
    edge = y + (1.2 if tongue < 0 else 0.7) * tongue + 0.8 * step(6.2, 7.0, y) + 0.3 * n1 + 5.0 * high - 0.5 * crack - 4.0 * gap
    damp, wet = step(6.6, 6.0, edge), step(6.10, 5.92, edge)                                      # 3 m above the mean sea level
    if damp > 0:
        k = (1 - 0.15 * damp) * (1 - 0.50 * wet); red *= k; green *= k * (1 + 0.02 * wet); blue *= k * (1 - 0.05 * wet)
        rough += (0.75 + 0.12 * n4 - rough) * wet
    if wet > 0:
        # Near the sea a thin crust has made it black. On that sit barnacles, a fine pale crust in patches,
        k = 1 - wet * step(6.4, 4.8, y + 0.4 * n1 + 0.4 * tongue) * (0.52 + 0.3 * n1 + 0.3 * n2); red *= k; green *= k; blue *= k
        k = step(0.05, 0.30, noise(x * 7.0, y * 7.0, z * 7.0 + 30) + 0.3 * n2 - 0.6 * abs(y - 3.8))
        k *= 0.8 * step(-0.12, 0.35, n4 + 0.7 * n3 + 0.4 * n2)
        if k > 0: red += (0.23 - red) * k; green += (0.225 - green) * k; blue += (0.20 - blue) * k; high += 0.004 * k; rough += 0.1 * k
    if y < 5.0:
        # and weed, in patches too: cords that hang down side by side and hide the stone. If there is more of it a little higher up,
        # this is the lower edge of a patch, where every cord ends for itself; at the upper edge they all hold on.
        here = weed(x, y, z); ends = step(-0.04, 0.05, weed(x, y + 0.12, z) - here)
        cord = max(-0.3, 1 - 3.2 * abs(noise(x * 13.0, y * 2.4, z * 13.0))); thin = noise(x * 29.0, y * 4.0, z * 29.0)
        k = step(0.0, 0.07, here + ends * (0.30 * cord + 0.60 * thin - 0.10) + (1 - ends) * (0.12 * n2 + 0.08 * n3))
        if k > 0:
            v = 0.50 + 0.85 * cord + 1.1 * thin + 0.5 * here + 0.2 * n4; v = 0.2 if v < 0.2 else v
            red += (0.066 * v - red) * k; green += (0.055 * v - green) * k; blue += (0.022 * v - blue) * k
            high += (0.25 * high + 0.010 * cord + 0.006 * thin - high) * k; rough += (0.75 - rough) * k; seen *= 1 - 0.27 * k * (1 - cord)
        k = step(1.0, 0.2, y + 0.8 * n1)                     # under the lowest water it ends: pale stone with a pink crust
        if k > 0: v = 1 + 0.3 * n1 + 0.3 * n2; red += (0.46 * v - red) * k; green += (0.42 * v - green) * k; blue += (0.40 * v - blue) * k
    return high, max(0.05, seen), rough, red, green, blue


# --- The rock: its pictures -------------------------------------------------------------------------------

def stone_row(y):
    """One row of texels, each at its true place on its facet, so that nothing is stretched and there is no seam."""
    ring, g = row_of(y, HEIGHT); places = []; every = max(1, WIDTH // 256)
    for s, texels in enumerate(columns(WIDTH)):
        a, b, c, d = corners(ring, s); n = FACETS[ring][s][0]; q0, q1, q2, q3 = SEEN[ring][s]
        here = n[1], *(math.sqrt(max(0.0, 1 - dot(n, v) ** 2)) for v in (UP, FACE1, FACE2))
        low, high = (add(a, sub(b, a), g), sub(c, b)), (add(a, sub(c, d), g), sub(d, a))          # its two triangles: where the row begins, and which way it goes
        if ring == 0: low = high = add(add(a, sub(add(b, sub(c, b), 0.5), a), g), sub(c, b), -0.5), sub(c, b)
        for x, f in texels:
            if ring == 0: f = max(0.5 - g / 2, min(0.5 + g / 2, f))
            start, right = low if g >= f else high
            places.append((*add(start, right, f), (*here, (q0 * (1 - g) + q1 * g) * (1 - f) + (q3 * (1 - g) + q2 * g) * f)))
    broad = [(noise(x * 1.1, y * 1.1, z * 1.1), noise(x * 4.0 + 9, y * 4.0, z * 4.0), lift((x, y, z))) for x, y, z, here in places[::every]]
    broad.append(broad[0]); out = []                         # it changes slowly: every few texels are enough, and the others lie between them
    for i, (x, y, z, here) in enumerate(places):
        a, b = broad[i // every], broad[i // every + 1]; k = i % every / every
        out.append(stone(x, y, z, a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k, a[2] + (b[2] - a[2]) * k, *here))
    return zip(*out)

def darken(high, sky, color):
    """What lies deeper than its surroundings is darker and sees less of the sky; what stands out is lighter."""
    W, r = WIDTH, max(1, WIDTH // 512)
    for y in range(HEIGHT):
        above, here, below = (high[k * W:k * W + W] for k in (max(0, y - r), y, min(HEIGHT - 1, y + r)))
        k = [1.0 - 14.0 * ((p + q + s + t) * 0.25 - h) for p, q, s, t, h in zip(above, below, here[-r:] + here[:-r], here[r:] + here[:r], here)]
        k = [0.5 if v < 0.5 else 1.22 if v > 1.22 else v for v in k]; at = slice(y * W, y * W + W)
        for values in color: values[at] = array("f", map(mul, values[at], k))
        sky[at] = array("f", (v * min(1.0, q) for v, q in zip(sky[at], k)))

def half(values):
    """The same picture at half the size: the mean of every four texels."""
    out = array("f")
    for y in range(0, HEIGHT, 2):
        a, b = values[y * WIDTH:(y + 1) * WIDTH], values[(y + 1) * WIDTH:(y + 2) * WIDTH]
        out.extend((p + q + r + s) * 0.25 for p, q, r, s in zip(a[0::2], a[1::2], b[0::2], b[1::2]))
    return out

def normal_map(high, W, H):
    """Which way the stone falls: red to the right, green up the picture, blue out of the facet. Where two facets meet at a sharp edge,
    each turns a little to the other, so that the edge looks worn."""
    out = bytearray(); texels = columns(W)
    for y in range(H):
        ring, g = row_of(y, H); rows = (T[ring] - T[ring + 1]) * H
        above, here, below = (high[k * W:k * W + W] for k in (max(0, y - 1), y, min(H - 1, y + 1)))
        for s in range(SEGMENTS):
            a, b, c, d = corners(ring, s); n = FACETS[ring][s][0]
            right = add(sub(c, b), sub(d, a)); right = unit(add(right, n, -dot(right, n))); up = cross(n, right)      # the importer's tangent, and the bitangent
            tall, broad = (length(sub(a, b)) + length(sub(d, c))) / 2, length(sub(d, a)) * (1 - g) + length(sub(c, b)) * g
            sides = [(dot(m, right), dot(m, up), dot(m, n), 0.5 * step(0.03, 0.2, 1 - dot(m, n))) for m, *_ in
                     (FACETS[max(0, ring - 1)][s], FACETS[min(RINGS - 1, ring + 1)][s], FACETS[ring][s - 1], FACETS[ring][(s + 1) % SEGMENTS])]
            k = tall / rows * W / SEGMENTS / max(broad, 1e-3)                                     # where rows stand far closer than columns, or columns
            flatX, flatY = min(1.0, 2 / max(k, 1e-3)), min(1.0, 2 * k); steps = []                # than rows, their differences would make all steep
            for dx, dy in ((sub(c, b), sub(b, a)), (sub(d, a), sub(c, d))) if ring else ((sub(c, b), sub(add(b, sub(c, b), 0.5), a)),) * 2:
                xr, xu, yr, yu = dot(dx, right) * SEGMENTS / W, dot(dx, up) * SEGMENTS / W, dot(dy, right) / rows, dot(dy, up) / rows
                k = 2 * (xr * yu - xu * yr) or -1e-9; steps.append((yu / k, -xu / k, xr / k, -yr / k))                # from texels to metres, for each triangle
            for x, f in texels[s]:
                hx, hy = (here[(x + 1) % W] - here[x - 1]) * flatX, (below[x] - above[x]) * flatY; q = steps[0 if g >= f else 1]
                nx, ny, nz = -(hx * q[0] + hy * q[1]), -(hy * q[2] + hx * q[3]), 1.0; steep = math.hypot(nx, ny)
                if steep > 1.5: nx *= 1.5 / steep; ny *= 1.5 / steep
                wide = 0.13 + 1.5 * here[x]
                for way, (mx, my, mz, k) in zip((g * tall, (1 - g) * tall, f * broad, (1 - f) * broad), sides):
                    if way < wide: k *= (1 - way / wide) ** 1.5; nx += k * mx; ny += k * my; nz += k * (mz - 1)
                k = 127.5 / math.sqrt(nx * nx + ny * ny + nz * nz); out += bytes((int(nx * k + 128), int(ny * k + 128), int(max(0.0, nz) * k + 128)))
    return out

if __name__ == "__main__":
    high, sky, rough, *color = [array("f") for _ in range(6)]
    for y in range(HEIGHT):
        for whole, row in zip((high, sky, rough, *color), stone_row(y)): whole.extend(row)
    darken(high, sky, color)
    print("The mean of its colour, linear: " + ", ".join(f"{sum(c) / len(c):.3f}" for c in color))
    curve = bytes(int(srgb(i / 4095) + 0.5) for i in range(4096))
    color = [bytes(curve[max(0, min(4095, int(v * 4095)))] for v in c) for c in color]
    palette, numbers = few_colors(*color); write_png("Textures/RockColor.png", WIDTH, HEIGHT, numbers, palette)
    small = WIDTH // 2, HEIGHT // 2; write_png("Textures/RockNormal.png", *small, normal_map(half(high), *small))
    seen, dull = (bytes(max(0, min(255, int(v * 255 + 0.5))) for v in half(values)) for values in (sky, rough))
    palette, numbers = few_colors(seen, dull, bytes(len(seen))); write_png("Textures/RockOrm.png", *small, numbers, palette)
    write("Rock.usda", "Rock",
          [material("Rock", "Stone", "(0.28, 0.26, 0.24)", 0.9, wrapT="clamp",
                    pictures={"color": "Textures/RockColor.png", "normal": "Textures/RockNormal.png", "orm": "Textures/RockOrm.png"})],
          [mesh("Rock", "Rock", points, faces, "Stone", uvs)])
    report()
