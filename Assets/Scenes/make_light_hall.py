# Assets/Scenes/make_light_hall.py
# Writes Chapter 60's dark hall, where sunlight through tall windows shows as beams: LightHall.usda, and the pictures it
# wears, Textures/Hall*.png. Run once, from Assets/Scenes/:
#     python make_light_hall.py [--no-pictures] [Floor Wood ...]
# Plain Python 3, standard library only. Not part of the build: what it writes is committed. It takes about a
# minute, nearly all of it for the pictures. --no-pictures leaves them as they are, while you change the shape; with
# names it paints only these.
#
# Y-up and in metres. X runs along the hall, Z across it, and the sun comes in at Z = 11. No normals are authored, so
# the importer gives every face its own (Chapter 14): the columns have eight flat sides, and where a moulding is
# round, its normal map bends the light.
#
# In the shade the program has one ambient light, the same from all sides. A surface there shows its colour times its
# occlusion, and nothing else. So the occlusion pictures hold what the shade is made of: dark corners, the depth of a
# window, the sides of a column that look away from the light, and the floor round everything that stands on it. The
# normal maps speak where the sun is.
#
# The order: tools, pictures, USD; then the walls, the windows, the floor, the columns and the benches, each with its
# picture and its shape; and last the sun, the sky and the camera.

import math
import os
import random
import struct
import sys
import time
import zlib
from array import array

NO_PICTURES = "--no-pictures" in sys.argv
NAMES = [argument for argument in sys.argv[1:] if not argument.startswith("--")]
started = time.perf_counter()


# --- Tools --------------------------------------------------------------------------------------------------

X, Y, Z = (1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)


def add(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def scale(a, s): return (a[0] * s, a[1] * s, a[2] * s)
def back(a): return scale(a, -1.0)
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def ramp(low, high, x):
    """0 up to `low`, 1 from `high` on, smooth between them. With `low` above `high` it falls instead."""
    t = max(0.0, min(1.0, (x - low) / (high - low)))
    return t * t * (3.0 - 2.0 * t)


def noise(size, across, up, layers, rng):
    """A field as large as a picture, about -1 to 1, that fits onto itself at all four edges: random numbers on a grid of
    `across` x `up`, drawn large and smooth; then the same twice as fine and half as strong, and so on. A grid
    that is finer one way than the other gives streaks."""
    width, height = size
    total = [[0.0] * width for _ in range(height)]
    strength, sumOfAll = 1.0, sum(0.5 ** i for i in range(layers))
    for _ in range(layers):
        grid = [[rng.uniform(-1.0, 1.0) * strength / sumOfAll for _ in range(across)] for _ in range(up)]
        def places(count, texels):       # for each texel the two grid points beside it, and how far it is between them
            phase = rng.random()
            for i in range(texels):
                f = i * count / texels + phase
                yield int(f) % count, (int(f) + 1) % count, ramp(0.0, 1.0, f % 1.0)
        columns = list(places(across, width))
        wide = [[row[a] + (row[b] - row[a]) * t for a, b, t in columns] for row in grid]
        for y, (a, b, t) in enumerate(places(up, height)):
            total[y] = [s + p + (q - p) * t for s, p, q in zip(total[y], wide[a], wide[b])]
        across, up, strength = across * 2, up * 2, strength * 0.5
    return [array("f", row) for row in total]


def blend(start, *parts):
    """A row of numbers: `start`, and to it some rows of noise, each times its own strength."""
    row, strength = parts[0]
    result = [start + strength * x for x in row]
    for row, strength in parts[1:]:
        result = [r + strength * x for r, x in zip(result, row)]
    return result


def stones(total, least, most, rng):
    """The lengths of the stones in a row that fills `total` metres, none of them outside the two limits."""
    while True:
        row = []
        while total - sum(row) > most:
            row.append(round(rng.uniform(least, most), 3))
        if total - sum(row) >= least:
            return row + [total - sum(row)]


def spread(row, spare=0.0):
    """Where each piece of a row begins, when the pieces have these lengths and `spare` metres are left free on both sides
    of each."""
    places, s = [], 0.0
    for length in row:
        places.append(s + spare)
        s += length + 2.0 * spare
    return places


def stacked(strips, spare):
    """Lays strips above one another on a picture, each (name, height), and gives their places: from and to."""
    return {name: (t, t + high) for (name, high), t in zip(strips, spread([high for name, high in strips], spare))}


# --- Pictures -----------------------------------------------------------------------------------------------

def write_png(path, width, height, rows, palette=None):
    """An 8-bit PNG. `rows` has the bytes of each row, the top one first: three to a texel (RGB), or with a `palette` of
    colours one, the colour's number. PNG may store a row as it is, or as the change from its left neighbour or
    from the row above: the whole picture is tried all three ways, and the smallest is kept."""
    step = 1 if palette else 3
    ways, above = [bytearray(), bytearray(), bytearray()], bytes(step * width)
    for row in rows:
        ways[0] += b"\0" + row
        ways[1] += b"\1" + bytes([(a - b) & 255 for a, b in zip(row, bytes(step) + row)])
        ways[2] += b"\2" + bytes([(a - b) & 255 for a, b in zip(row, above)])
        above = row
    packed = min((zlib.compress(bytes(way), 6) for way in ways), key=len)
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
    head = chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 3 if palette else 2, 0, 0, 0))
    colours = chunk(b"PLTE", b"".join(bytes(c) for c in palette)) if palette else b""
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + head + colours + chunk(b"IDAT", packed) + chunk(b"IEND", b""))


def srgb(linear):
    """A linear colour component, 0 to 1, as the byte of a colour picture."""
    c = max(0.0, min(1.0, linear))
    return round(255.0 * (12.92 * c if c <= 0.0031308 else 1.055 * c ** (1.0 / 2.4) - 0.055))


class Picture:
    """The three pictures of one material: colour, normal map, and occlusion with roughness. `size` is in texels, and
    `metres` says how much wall or wood that is; past its edges it repeats. `mean` is its mean colour, linear.

    A row of texels is told by rows of numbers: tone (1 is the material's own colour, 0.5 half as bright), height in
    metres, occlusion and roughness; `hue`, which of the picture's `hues` a texel has; and `lean`, which tilts the
    normal up or down besides, for a moulding that is round and has flat faces. The heights become the normal map.

    The colours are few and lie in a palette, `tones` of them from `least` to `most` for every hue, so that a texel of
    the colour picture is one byte. The palette is fitted at the end so that the mean is exact. `fade` is the
    power of the tone for red, green and blue: it can make dark tones warmer than pale ones, as in wood. The other
    two pictures are smoother and may be smaller: `coarse` says how many times.

    With `copies` a picture holds the same stone more than once, side by side, and only the occlusion differs: once in
    the open, once in the shade. PNG packs a row that repeats itself into next to nothing."""

    def __init__(self, name, size, metres, mean, tones, least, most, hues=((1.0, 1.0, 1.0),), fade=(1.0, 1.0, 1.0),
                 coarse=(2, 4), copies=1):
        self.name, self.size, self.metres, self.mean, self.copies = name, size, metres, mean, copies
        self.tones, self.least, self.most, self.hues, self.fade, self.coarse = tones, least, most, hues, fade, coarse
        self.colors, self.heights, self.leans, self.orm, self.pile = [], [], [], [], []
        self.places = [(i + 0.5) / size[0] * metres[0] for i in range(size[0] // copies)]    # of a row's texels, in metres

    def at(self, s, t):
        """A place in metres, from the left and from the bottom, as a texture coordinate."""
        return (s / self.metres[0], t / self.metres[1])

    def rows(self):
        """Every row's number and its height above the bottom, from the top down."""
        for j in range(self.size[1]):
            yield j, (1.0 - (j + 0.5) / self.size[1]) * self.metres[1]

    def beside(self, row, spare=0.0):
        """For every texel of a row of stones: which one it lies in, how far it is from the nearer of that stone's two ends,
        and how far from its middle. `spare` as for `spread`."""
        number, near, middle, places = [], [], [], spread(row, spare)
        for s in self.places:
            k = max(k for k, place in enumerate(places) if s >= place - spare)
            off = s - places[k]
            number.append(k)
            near.append(min(abs(off), abs(row[k] - off)))
            middle.append(max(0.0, min(row[k], off)) - 0.5 * row[k])
        return number, near, middle

    def strip(self, strips, t):
        """The strip of the picture that the row at t belongs to, how far up it lies in it, and how high the strip is. The rows
        to spare beyond its edges mirror it: the texture filter reads across an edge, and further off, out of the smaller
        pictures, further across. It must find the same stone there, and not the next strip."""
        name, (low, high) = min(strips.items(), key=lambda strip: max(strip[1][0] - t, t - strip[1][1]))
        return name, high - low - abs(high - low - abs(t - low)), high - low

    def row(self, tone, height, sky, rough, hue=None, lean=None):
        """`sky`, the occlusion, is a row for each copy, or one row for all of them."""
        steps, least, per = self.tones, self.least, (self.tones - 1) / (self.most - self.least)
        numbers = [max(0, min(steps - 1, int((t - least) * per + 0.5))) for t in tone]
        self.colors.append(bytes([h * steps + n for n, h in zip(numbers, hue)] if hue else numbers) * self.copies)
        n, m = self.coarse
        self.pile.append(height)
        if len(self.pile) == n:                                         # the mean of n x n heights
            down = [sum(column) for column in zip(*self.pile)] if n > 1 else height
            mean = array("f", [sum(across) / (n * n) for across in zip(*(down[i::n] for i in range(n)))])
            self.heights.append(mean * self.copies)
            self.leans.append(lean[::n] * self.copies if lean else None)
            self.pile = []
        if (len(self.colors) - 1) % m == 0:
            line = bytearray(3 * (self.size[0] // m))
            skies = sky if isinstance(sky[0], list) else [sky] * self.copies
            line[0::3] = bytes([int(max(0.0, min(1.0, a)) * 255.0 + 0.5) for sky in skies for a in sky[m // 2::m]])
            line[1::3] = bytes([int(max(0.05, min(1.0, r)) * 255.0 + 0.5) for r in rough[m // 2::m]]) * self.copies
            self.orm.append(bytes(line))

    def write(self):
        width, height = self.size
        count = [0] * 256
        for row in self.colors:
            for i in set(row):
                count[i] += row.count(i)
        tones = [self.least + i * (self.most - self.least) / (self.tones - 1) for i in range(self.tones)]
        colours = [[self.mean[k] * hue[k] * tone ** self.fade[k] for k in range(3)] for hue in self.hues for tone in tones]
        mean = [sum(n * c[k] for n, c in zip(count, colours)) / (width * height) for k in range(3)]
        palette = [[srgb(c[k] * self.mean[k] / mean[k]) for k in range(3)] for c in colours]
        write_png(f"Textures/Hall{self.name}Color.png", width, height, self.colors, palette)

        width, height = len(self.heights[0]), len(self.heights)
        half, high = width / self.metres[0] / 2.0, height / self.metres[1] / 2.0
        normals = []
        for j, here in enumerate(self.heights):
            above, below, lean = self.heights[j - 1], self.heights[(j + 1) % height], self.leans[j]
            left, right = here[-1:] + here[:-1], here[1:] + here[:1]
            nx = [(a - b) * half for a, b in zip(left, right)]
            ny = [(b - a) * high for a, b in zip(above, below)]
            ny = [y + more for y, more in zip(ny, lean)] if lean else ny
            nz = [127.0 / math.sqrt(x * x + y * y + 1.0) for x, y in zip(nx, ny)]
            line = bytearray(3 * width)
            line[0::3] = bytes([int(128.5 + x * z) for x, z in zip(nx, nz)])
            line[1::3] = bytes([int(128.5 + y * z) for y, z in zip(ny, nz)])
            line[2::3] = bytes([int(128.5 + z) for z in nz])
            normals.append(bytes(line))
        write_png(f"Textures/Hall{self.name}Normal.png", width, height, normals)
        write_png(f"Textures/Hall{self.name}Orm.png", self.size[0] // self.coarse[1], len(self.orm), self.orm)


# --- Writing USD --------------------------------------------------------------------------------------------

def material(name):
    """One UsdPreviewSurface with the three pictures of a `Picture`: the colour (sRGB), the normal map, and "Orm" with the
    occlusion in red and the roughness in green."""
    at = f"/LightHall/Materials/{name}"
    def texture(node, space, extra=""):
        return f"""

            def Shader "{node}"
            {{
                uniform token info:id = "UsdUVTexture"
                asset inputs:file = @Textures/Hall{name}{node}.png@
                token inputs:sourceColorSpace = "{space}"
                token inputs:wrapS = "repeat"
                token inputs:wrapT = "repeat"{extra}
                float2 inputs:st.connect = <{at}/TexCoord.outputs:result>
                float outputs:r
                float outputs:g
                float3 outputs:rgb
            }}"""
    unpack = """
                float4 inputs:scale = (2, 2, 2, 1)
                float4 inputs:bias = (-1, -1, -1, 0)"""
    return f"""
        def Material "{name}"
        {{
            token outputs:surface.connect = <{at}/Surface.outputs:surface>

            def Shader "Surface"
            {{
                uniform token info:id = "UsdPreviewSurface"
                color3f inputs:diffuseColor.connect = <{at}/Color.outputs:rgb>
                float inputs:occlusion.connect = <{at}/Orm.outputs:r>
                float inputs:roughness.connect = <{at}/Orm.outputs:g>
                float inputs:metallic = 0
                normal3f inputs:normal.connect = <{at}/Normal.outputs:rgb>
                token outputs:surface
            }}{texture("Color", "sRGB")}{texture("Orm", "raw")}{texture("Normal", "raw", unpack)}

            def Shader "TexCoord"
            {{
                uniform token info:id = "UsdPrimvarReader_float2"
                string inputs:varname = "st"
                float2 outputs:result
            }}
        }}"""


shapes = []                             # every mesh of the hall, in the order of the file


class Shape:
    """Points, and faces with a texture coordinate at every corner, counter-clockwise seen from outside. It becomes one
    Mesh; `place` is where its origin stands in the hall, and `turned` a box, long and wide, in which it is turned half
    round after it was built."""

    def __init__(self, name, picture, place=(0.0, 0.0, 0.0), turned=None):
        self.name, self.picture, self.place, self.turned = name, picture, place, turned
        self.points, self.known, self.faces, self.uvs = [], {}, [], []
        shapes.append(self)

    def face(self, corners, places):
        """`places` has a place in metres on the picture for every corner."""
        indices = []
        for p in corners:
            p = (self.turned[0] - p[0], p[1], self.turned[1] - p[2]) if self.turned else p
            key = tuple(round(c, 4) + 0.0 for c in p)
            if key not in self.known:
                self.known[key] = len(self.points)
                self.points.append(key)
            indices.append(self.known[key])
        self.faces.append(indices)
        self.uvs.append([self.picture.at(*place) for place in places])

    def rect(self, origin, right, up, low, high, s, t, turn=(1, 1)):
        """A rectangle in the plane through `origin`, from `low` to `high` along `right` and `up`, as somebody sees them who
        looks at its front. Its left lower corner lies at (s, t) on the picture; `turn` mirrors it there."""
        (u0, v0), (u1, v1) = low, high
        corners = [add(origin, add(scale(right, u), scale(up, v))) for u, v in ((u0, v0), (u1, v0), (u1, v1), (u0, v1))]
        ds, dt = turn[0] * (u1 - u0), turn[1] * (v1 - v0)
        self.face(corners, [(s, t), (s + ds, t), (s + ds, t + dt), (s, t + dt)])

    def band(self, lines):
        """A surface through lines that lie above one another. A line is (left end, right end, s there, s here, t), seen from
        the front."""
        for (a, b, s0, s1, t0), (c, d, s2, s3, t1) in zip(lines, lines[1:]):
            self.face([a, b, d, c], [(s0, t0), (s1, t0), (s3, t1), (s2, t1)])

    def box(self, low, high, s, t):
        """The six sides of a box, all in the tone that the picture has at (s, t)."""
        corners = [(x, y, z) for x in (low[0], high[0]) for y in (low[1], high[1]) for z in (low[2], high[2])]
        for side in ((1, 5, 7, 3), (4, 0, 2, 6), (0, 1, 3, 2), (5, 4, 6, 7), (3, 7, 6, 2), (0, 4, 5, 1)):
            self.face([corners[i] for i in side], [(s, t), (s + 0.02, t), (s + 0.02, t + 0.02), (s, t + 0.02)])

    def triangles(self):
        return sum(len(face) - 2 for face in self.faces)

    def usd(self):
        def group(p):
            return "(" + ", ".join(f"{round(c, 4) + 0.0:.4f}".rstrip("0").rstrip(".") for c in p) + ")"
        move = "" if self.place == (0.0, 0.0, 0.0) else f"""
        double3 xformOp:translate = {group(self.place)}
        uniform token[] xformOpOrder = ["xformOp:translate"]"""
        return f"""
    def Mesh "{self.name}" (
        prepend apiSchemas = ["MaterialBindingAPI"]
    )
    {{
        uniform token subdivisionScheme = "none"
        int[] faceVertexCounts = [{", ".join(str(len(face)) for face in self.faces)}]
        int[] faceVertexIndices = [{", ".join(str(i) for face in self.faces for i in face)}]
        point3f[] points = [{", ".join(group(p) for p in self.points)}]
        texCoord2f[] primvars:st = [{", ".join(group(st) for face in self.uvs for st in face)}] (
            interpolation = "faceVarying"
        ){move}
        rel material:binding = </LightHall/Materials/{self.picture.name}>
    }}"""


# --- The hall -----------------------------------------------------------------------------------------------
# 26 m along X, 11 m across Z, 7.5 m high. Its walls, floor and roof are half a metre thick, so that the shadow map finds
# no gap where they meet. Each wall, and the floor, has a core, a plain box, and the stones that one sees lie in front
# of it. No two faces lie in one plane: they would flicker.

LENGTH, WIDTH, HEIGHT, THICK = 26.0, 11.0, 7.5, 0.5
WINDOWS = [1.6 + i * 5.0 for i in range(5)]        # where each window begins, x: they are 2.4 m wide,
WIDE, SILL, HEAD = 2.4, 1.4, 5.8        # and go from 1.4 to 5.8 m
CORE, EXTRA = 0.015, 0.005              # how far a core lies behind the stones, and how far it reaches into the next one
COLUMNS, ROW = [5.3 + i * 5.0 for i in range(4)], 2.2     # the columns: x, and how far their two rows are from the walls, z
SLAB = 0.64                             # half the width of the square slab on a column's head
COURSE = WIDTH / 15.0                   # the floor: 15 courses of slabs along the hall, 73 cm wide,
STEP, RISE = LENGTH - 3.0 * COURSE, 0.16           # and 3 across it on the step at the far end, which is 16 cm high
PEWS = [7.0 + 1.6 * i for i in range(9)]           # where each bench begins, x: nine on either side of the aisle,
PEW, PEWS_FROM, PEWS_TO = 0.55, 2.8, 4.7           # 0.55 m deep, and 2.8 to 4.7 m from the wall

rng = random.Random(60)                 # for everything that is laid; the floor starts it anew, and every picture has its own


# --- The walls: their picture --------------------------------------------------------------------------------
# Dressed stone in courses, and calm: this chapter looks for faint bands of light on it. So its colour stays within 4 % of
# the mean, and the joints are hardly to be seen. A strip of the picture is one course of a wall, or a few. "field" has
# no beginning and no end. The next ones grow dark at both ends, for the corners of the hall: a wall uses their
# middle, and an end only where its corner is. The last three are for the windows: the frame beside and above an
# opening, and its sides, half a metre deep, which lie in the shade of the wall.

STONE = Picture("Stone", (1024, 808), (6.4, 5.05), (0.6, 0.57, 0.52), 32, 0.955, 1.045, coarse=(1, 4))
ROWS = stacked((("plinth", 0.45), ("band", 0.20), ("field", 1.20), ("corner", 0.40), ("top", 0.90), ("jamb", 0.25),
                ("head", 0.35), ("side", 0.50)), 0.05)                      # with eight texels to spare on both sides of each
BEDS = {"field": [0.4, 0.4, 0.4], "top": [0.4, 0.5]}                      # strips with more than one course
CORNER = 0.6                            # how far the dark of a corner reaches
WEDGES = 9                              # the stones over a window
WEDGE = 2.8 / WEDGES


def paintStone(p):
    rng = random.Random(601)
    cloud, grit, tool = noise(p.size, 13, 10, 5, rng), noise(p.size, 512, 404, 1, rng), noise(p.size, 330, 43, 2, rng)
    corner = [1.0 - 0.38 * max(0.0, 1.0 - min(s, p.metres[0] - s) / CORNER) ** 3 for s in p.places]
    # By the distance from a joint, in millimetres: how much darker the stone is there, and how much deeper.
    dark = [0.030 * ramp(0.006, 0.001, e / 1000.0) for e in range(60)]
    drop = [0.0016 * ramp(0.016, 0.0, e / 1000.0) ** 2 for e in range(60)]
    courses = {}
    for name, (low, high) in ROWS.items():
        for k, bed in enumerate(BEDS.get(name, [high - low])):
            if name in ("jamb", "side"):
                row = [0.4] * 16
            elif name == "head":
                row = ([WEDGE] * WEDGES + [0.4]) * 2
            else:
                row = stones(p.metres[0], *{"plinth": (1.1, 1.5), "band": (0.9, 1.4)}.get(name, (0.65, 1.0)), rng)
            number, near, middle = p.beside(row)
            look = [(rng.uniform(0.984, 1.016), rng.uniform(-0.005, 0.005)) for _ in row]       # a stone's tone and tilt
            courses[name, k] = (near, [look[k][0] for k in number], [look[k][1] * m for k, m in zip(number, middle)])
    for j, t in p.rows():
        name, low, tall = p.strip(ROWS, t)
        beds = spread(BEDS.get(name, [tall])) + [tall]
        k = max(k for k, bed in enumerate(beds[:-1]) if low >= bed)
        near, tones, tilt = courses[name, k]
        high, joint, sky, edge = tall - low, min(low - beds[k], beds[k + 1] - low), 1.0, 0.0      # the bed joint; a pale edge
        if name == "plinth":                                            # its face, and from 0.365 on the slope above it
            joint, edge = 1.0, 0.016 * ramp(0.02, 0.0, abs(low - 0.365))
            sky = 1.0 - 0.45 * max(0.0, 1.0 - low / 0.3) ** 2 - 0.25 * ramp(0.05, 0.0, high)
        elif name == "top":
            sky = 1.0 - 0.45 * max(0.0, 1.0 - high / 0.9) ** 3
        elif name in ("jamb", "head"):                                  # a bevel, a face, and the edge that meets the wall
            joint, edge = 1.0, 0.012 * (ramp(0.012, 0.0, abs(low - 0.045)) + ramp(0.012, 0.0, abs(high - 0.035)))
            sky = 1.0 - 0.35 * ramp(0.045, 0.0, high)
        elif name == "side":                                            # from the hall outward: deepest where the bars are
            joint, edge = 1.0, 0.012 * (ramp(0.012, 0.0, low) + ramp(0.012, 0.0, high))
            sky = 0.72 - 0.20 * ramp(0.0, 0.2, low) + 0.08 * ramp(0.3, 0.5, low)
        if name == "head":                                              # wedges: their joints point to one place far below
            wide = WEDGE * (1.0 + 0.45 * low)
            near = [(0.5 - abs(((s % 3.2 - 1.4) / wide + 0.5 * WEDGES) % 1.0 - 0.5)) * wide for s in p.places]
        e = [int(1000.0 * min(n, joint, 0.059)) for n in near]
        tone = blend(1.0, (cloud[j], 0.012), (grit[j], 0.007), (tool[j], 0.006))
        height = blend(0.0, (cloud[j], 0.0022), (grit[j], 0.00006), (tool[j], 0.00022))
        sky = [sky] * p.size[0] if name in ("field", "jamb", "head", "side") else [sky * a for a in corner]
        p.row([max(0.967, min(1.033, a * b + edge - dark[i])) for a, b, i in zip(tone, tones, e)],
              [h + a - drop[i] for h, a, i in zip(height, tilt, e)], sky, blend(0.90, (cloud[j], 0.05)))


# The roof is one calm face of plaster. It is a little darker than the walls all over, because the windows' light falls down.
# A tile is as long as the columns stand apart and half as wide as their two rows do. The picture holds it twice: plain,
# and with the shade round the slab on a column's head.
PLASTER = Picture("Plaster", (1280, 424), (10.0, 3.3), (0.6, 0.57, 0.52), 32, 0.955, 1.045, copies=2)


def paintPlaster(p):
    rng = random.Random(602)
    size = (p.size[0] // 2, p.size[1])
    cloud, grit = noise(size, 8, 5, 6, rng), noise(size, 320, 212, 1, rng)
    for j, t in p.rows():
        tone, height = blend(1.0, (cloud[j], 0.030), (grit[j], 0.006)), blend(0.0, (cloud[j], 0.0035), (grit[j], 0.0001))
        shade = [math.hypot(max(0.0, abs(s - 2.5) - SLAB), max(0.0, abs(t - 1.65) - SLAB)) for s in p.places]
        shade = [0.86 * (1.0 - 0.24 * max(0.0, 1.0 - d / 0.4) ** 2 - 0.18 * ramp(1.0, 0.0, d)) for d in shade]
        p.row(tone, height, [[0.86] * size[0], shade], [0.92] * size[0])


# --- The walls: their shape ----------------------------------------------------------------------------------
# The courses, from the floor up: the plinth, two courses, and a low one that ends at the windows' sills; eleven to their
# heads; and four more to the roof. A course is one long face, or a few, and each begins somewhere else in the picture.

# (strip, how far up in the strip, from, to)
COURSES = [("plinth", 0.0, 0.0, 0.4), ("field", 0.0, 0.4, 0.8), ("field", 0.0, 0.8, 1.2), ("band", 0.0, 1.2, SILL)]
COURSES += [("field", 0.0, SILL + 0.4 * k, SILL + 0.4 * (k + 1)) for k in range(13)]
COURSES += [("top", 0.0, 6.6, 7.0), ("top", 0.4, 7.0, HEIGHT)]
PLINTH = 0.06                           # how far the plinth stands out
DEEP, INTO = -0.03, HEIGHT + 0.02       # the walls reach a little into the floor, and their cores into the roof


class Wall:
    """One wall of the hall, from the inside: a plane from `origin` along `right`. The sunny wall is made of many meshes,
    but its courses run through all of them. `pieces` has for every course the stretches (from, to) that show
    one stretch of the picture, and where that begins (s, t)."""

    def __init__(self, origin, right, length):
        self.origin, self.right, self.length = origin, right, length
        self.pieces = []
        for name, off, low, high in COURSES:
            corner = ROWS["corner" if name == "field" else name][0] + off
            pieces = [(0.0, CORNER, 0.0, corner), (length - CORNER, length, STONE.metres[0] - CORNER, corner)]
            if name == "field":
                s, t = rng.uniform(0.0, STONE.metres[0]), ROWS[name][0] + 0.4 * rng.randrange(3)
                pieces.append((CORNER, length - CORNER, s, t))
            else:
                u, s = CORNER, CORNER + rng.uniform(0.0, 4.0)
                while u < length - CORNER - 1e-6:
                    end = min(u + STONE.metres[0] - CORNER - s, length - CORNER)
                    pieces.append((u, end, s, corner))
                    u, s = end, CORNER
            self.pieces.append(pieces)

    def build(self, shape, start, end, low=0.0, high=HEIGHT):
        """The stones of the wall from `start` to `end`, in all courses between two heights."""
        front = add(self.origin, scale(cross(self.right, Y), PLINTH))
        for (name, off, v0, v1), pieces in zip(COURSES, self.pieces):
            for u0, u1, s, t in pieces if low - 1e-6 < v0 and v1 < high + 1e-6 else []:
                a, b = max(u0, start), min(u1, end)
                if a >= b - 1e-6:
                    continue
                s += a - u0
                if name == "plinth":
                    shape.rect(front, self.right, Y, (a, DEEP), (b, 0.345), s, t)
                    lines = []                                          # and the slope that leads back to the wall
                    for plane, up, v in ((front, 0.345, 0.365), (self.origin, v1, 0.45)):
                        p = add(plane, add(scale(self.right, a), scale(Y, up)))
                        lines.append((p, add(p, scale(self.right, b - a)), s, s + b - a, t + v))
                    shape.band(lines)
                else:
                    shape.rect(self.origin, self.right, Y, (a, v0), (b, v1), s, t)


def outside(shape, origin, right, length, low, high):
    """The outer side of a wall: three courses at a time."""
    while low < high - 1e-6:
        top = min(high, low + 1.2)
        shape.rect(origin, right, Y, (0.0, low), (length, top), rng.uniform(0.0, STONE.metres[0]), ROWS["field"][0])
        low = top


SHADE, NEAR = Wall((0.0, 0.0, 0.0), X, LENGTH), Wall((0.0, 0.0, WIDTH), back(Z), WIDTH)
FAR, SUNNY = Wall((LENGTH, 0.0, 0.0), Z, WIDTH), Wall((LENGTH, 0.0, WIDTH), back(X), LENGTH)
INNER, OUTER, GROUND = WIDTH, WIDTH + THICK, -0.012                      # the sunny wall's two sides, and the floor's core

# The meshes keep the order of the viewer's list: the floor, which is built further down, the roof, and the walls.
floor = Shape("Floor", None)

roof = Shape("Roof", PLASTER)
xs = [-THICK] + [x - 2.5 for x in COLUMNS] + [COLUMNS[-1] + 2.5, LENGTH + THICK]           # the edges of its tiles
zs = [-THICK, ROW - 1.65, ROW + 1.65, WIDTH - ROW - 1.65, WIDTH - ROW + 1.65, OUTER]
for n, (x0, x1) in enumerate(zip(xs, xs[1:])):
    for m, (z0, z1) in enumerate(zip(zs, zs[1:])):
        s = 5.0 if 1 <= n <= 4 and m in (1, 3) else 0.0                  # the tiles with a column in their middle
        roof.rect((0.0, HEIGHT, 0.0), X, Z, (x0, z0), (x1, z1), s + (x0 - xs[1]) % 5.0, (z0 - zs[1]) % 3.3)
roof.rect((0.0, HEIGHT + THICK, 0.0), X, back(Z), (-THICK, -OUTER), (LENGTH + THICK, THICK), 0.0, 0.0)
for x, z, right, length in ((-THICK, -THICK, Z, WIDTH), (LENGTH + THICK, OUTER, back(Z), WIDTH),
                            (LENGTH + THICK, -THICK, back(X), LENGTH), (-THICK, OUTER, X, LENGTH)):
    roof.rect((x, HEIGHT, z), right, Y, (0.0, 0.0), (length + 2.0 * THICK, THICK), 0.0, 0.0)

wall = Shape("ShadeWall", STONE)
wall.box((-THICK + CORE, DEEP, -THICK + CORE), (LENGTH + THICK - CORE, INTO, -CORE), 1.0, 1.0)
SHADE.build(wall, 0.0, LENGTH)
outside(wall, (LENGTH + THICK, 0.0, -THICK), back(X), LENGTH + 2.0 * THICK, GROUND, HEIGHT)
outside(wall, (LENGTH + THICK, 0.0, 0.0), back(Z), THICK, GROUND, HEIGHT)
outside(wall, (-THICK, 0.0, -THICK), Z, THICK, GROUND, HEIGHT)

wall = Shape("EndWall_0", STONE)
wall.box((-THICK + 2.0 * CORE, DEEP - EXTRA, -CORE - EXTRA), (-CORE, INTO + EXTRA, WIDTH + CORE + EXTRA), 1.0, 1.0)
NEAR.build(wall, 0.0, WIDTH)
outside(wall, (-THICK, 0.0, 0.0), Z, WIDTH, GROUND, HEIGHT)

wall = Shape("EndWall_1", STONE)
wall.box((LENGTH + CORE, DEEP - EXTRA, -CORE - EXTRA), (LENGTH + THICK - 2.0 * CORE, INTO + EXTRA, WIDTH + CORE + EXTRA),
         1.0, 1.0)
FAR.build(wall, 0.0, WIDTH)
outside(wall, (LENGTH + THICK, 0.0, WIDTH), back(Z), WIDTH, GROUND, HEIGHT)


# --- The windows --------------------------------------------------------------------------------------------
# What cuts the beams is the opening and its bars, and the bars are where the stripes in a beam come from. So the stone
# frame round an opening keeps out of the light's way: its inner edge is a bevel, and the sill's nose falls away faster
# than the sun does.

IRON = Picture("Iron", (256, 128), (0.8, 0.4), (0.12, 0.12, 0.13), 64, 0.4, 2.2, hues=((1.0, 1.0, 1.0), (1.35, 0.98, 0.72)))


def paintIron(p):
    rng = random.Random(603)
    cloud, grit = noise(p.size, 9, 5, 4, rng), noise(p.size, 128, 64, 1, rng)
    for j, t in p.rows():
        rust = [int(a > 0.34) for a in blend(0.0, (cloud[j], 1.0), (grit[j], 0.4))]
        tone, height = blend(1.0, (cloud[j], 0.30), (grit[j], 0.12)), blend(0.0, (cloud[j], 0.0012), (grit[j], 0.00025))
        p.row(tone, height, [1.0] * p.size[0], [0.80 if r else 0.64 + 0.12 * a for r, a in zip(rust, cloud[j])], rust)


def bar(name, a, b, wide, deep, side, front):
    """An iron bar from a to b with its edges taken off. `side` and `front` are the two ways across it."""
    shape, along, s = Shape(name, IRON), sub(b, a), rng.uniform(0.0, 0.8)
    x, y, cut, length = wide / 2.0, deep / 2.0, 0.007, math.sqrt(dot(along, along))
    ring = [(-x + cut, -y), (x - cut, -y), (x, -y + cut), (x, y - cut), (x - cut, y), (-x + cut, y), (-x, y - cut),
            (-x, -y + cut)]
    for k, (p, q) in enumerate(zip(ring, ring[1:] + ring[:1])):
        p, q = (add(scale(side, c[0]), scale(front, c[1])) for c in (p, q))
        shape.face([add(a, p), add(a, q), add(b, q), add(b, p)],
                   [(s, 0.05 * k), (s, 0.05 * k + 0.05), (s + length, 0.05 * k + 0.05), (s + length, 0.05 * k)])


def pier(i, x0, x1):
    """The wall between two windows, or between a window and a corner of the hall."""
    shape = Shape(f"Pier_{i}", STONE)
    shape.box((x0 + CORE, DEEP, INNER + CORE), (x1 - CORE, INTO, OUTER - CORE), 1.0, 1.0)
    SUNNY.build(shape, LENGTH - min(x1, LENGTH), LENGTH - max(x0, 0.0))
    outside(shape, (x0, 0.0, OUTER), X, x1 - x0, GROUND, HEIGHT)
    if x0 < 0.0:
        outside(shape, (x0, 0.0, INNER), Z, THICK, GROUND, HEIGHT)
    if x1 > LENGTH:
        outside(shape, (x1, 0.0, OUTER), back(Z), THICK, GROUND, HEIGHT)
    for x, way in ((x1, -1.0), (x0, 1.0)):                               # where a window begins, and where the last one ended
        if not 0.0 < x < LENGTH:
            continue
        s, t = 0.4 * rng.randrange(16), ROWS["side"][0]                   # the opening's side, from the hall outward
        lines = [((x, SILL - 0.03, z), (x, HEAD, z), s - 0.03, s + HEAD - SILL, t + z - INNER) for z in (INNER, OUTER)]
        shape.band(lines if way < 0.0 else [(b, a, s1, s0, t) for a, b, s0, s1, t in lines])
        # The frame beside the opening: a bevel, a face 3 cm in front of the wall, and the edge that leads back to it.
        s, t, lines = 0.4 * rng.randrange(16), ROWS["jamb"][0], []
        for off, z, top, across in ((0.0, INNER, HEAD, 0.0), (0.03, INNER - 0.03, HEAD + 0.03, 0.045),
                                    (0.20, INNER - 0.03, HEAD + 0.03, 0.215), (0.20, INNER, HEAD + 0.03, 0.25)):
            lines.append(((x + way * off, SILL - 0.04, z), (x + way * off, top, z), s - 0.04, s + top - SILL, t + across))
        shape.band(lines if way > 0.0 else [(b, a, s1, s0, t) for a, b, s0, s1, t in lines])


def window(i, a):
    """The wall below and above a window that begins at x = a, and its bars."""
    b, middle, over = a + WIDE, a + WIDE / 2.0, 0.24
    sill = Shape(f"Sill_{i}", STONE)
    sill.box((a - CORE - EXTRA, DEEP - EXTRA, INNER + 2.0 * CORE), (b + CORE + EXTRA, SILL - 0.04, OUTER - 2.0 * CORE),
             1.0, 1.0)
    SUNNY.build(sill, LENGTH - b, LENGTH - a, 0.0, SILL)
    outside(sill, (a, 0.0, OUTER), X, WIDE, GROUND, SILL - 0.02)
    s, (t0, t1) = rng.uniform(0.0, 6.4), ROWS["side"]                      # its top falls 2 cm to the outside
    sill.band([((b, y, z), (a, y, z), s + WIDE, s, t) for y, z, t in ((SILL, INNER, t0), (SILL - 0.02, OUTER, t1))])
    s, t = rng.uniform(CORNER, 2.8), ROWS["band"][0]                       # and its nose stands 7 cm out into the hall
    nose = [(INNER, SILL - 0.17, 0.0), (INNER - 0.07, SILL - 0.15, 0.05), (INNER - 0.07, SILL - 0.05, 0.15), (INNER, SILL, 0.2)]
    sill.band([((b + over, y, z), (a - over, y, z), s, s + WIDE + 2.0 * over, t + v) for z, y, v in nose])
    for x, corners in ((a - over, nose[::-1]), (b + over, nose)):
        sill.face([(x, y, z) for z, y, v in corners], [(s + z - INNER, t + y - SILL + 0.19) for z, y, v in corners])

    lintel = Shape(f"Lintel_{i}", STONE)
    lintel.box((a - CORE - EXTRA, HEAD + CORE, INNER + 2.0 * CORE), (b + CORE + EXTRA, INTO + EXTRA, OUTER - 2.0 * CORE),
               1.0, 1.0)
    SUNNY.build(lintel, LENGTH - b, LENGTH - a, HEAD, HEIGHT)
    outside(lintel, (a, 0.0, OUTER), X, WIDE, HEAD, HEIGHT)
    lintel.rect((a, HEAD, INNER), X, Z, (0.0, 0.0), (WIDE, THICK), rng.uniform(0.0, 6.4), t0)
    s, t, half, face = 1.4 + 3.2 * rng.randrange(2), ROWS["head"][0], WIDE / 2.0, INNER - 0.03
    for lines in (((half, HEAD, INNER, 0.0), (half + 0.03, HEAD + 0.03, face, 0.045)),
                  ((half + 0.2, HEAD + 0.03, face, 0.045), (half + 0.2, HEAD + 0.31, face, 0.315),
                   (half + 0.2, HEAD + 0.31, INNER, 0.35))):
        lintel.band([((middle + w, y, z), (middle - w, y, z), s - w, s + w, t + v) for w, y, z, v in lines])
    for x, z, right in ((a - 0.2, face, Z), (b + 0.2, INNER, back(Z))):
        lintel.rect((x, HEAD + 0.03, z), right, Y, (0.0, 0.0), (0.03, 0.28), s + 1.0, t + 0.045)

    # The bars stand in the middle of the wall: the upright one 12 cm wide, the two that cross it 10 cm high.
    deep = INNER + THICK / 2.0
    bar(f"Upright_{i}", (middle, SILL - 0.03, deep), (middle, HEAD + 0.01, deep), 0.12, 0.10, X, back(Z))
    bar(f"CrossBar_{i}0", (a - 0.01, 2.85, deep), (b + 0.01, 2.85, deep), 0.10, 0.094, Y, Z)
    bar(f"CrossBar_{i}1", (a - 0.01, 4.30, deep), (b + 0.01, 4.30, deep), 0.10, 0.094, Y, Z)


left = -THICK
for i, a in enumerate(WINDOWS):
    pier(i, left, a)
    window(i, a)
    left = a + WIDE
pier(len(WINDOWS), left, LENGTH + THICK)


# --- The floor: its picture ----------------------------------------------------------------------------------
# Big slabs in fifteen equal courses along the hall. The columns stand where the third and the fourth course from a wall meet,
# and the middle one is the aisle. The picture holds 28 slabs in four rows, and every slab of the floor is a face of its
# own that wears one of them, turned one way or the other, and never the same as a slab near it. The joints are painted
# and not built: a gap of 9 mm would flicker when you walk.
#
# The picture holds all 28 twice: on the left in the open, on the right in the shade of what stands on the floor. There each
# slab was painted for one course: beside the wall, or among the benches; and six of them for one place: where the
# benches begin and end, and round the foot of a column.

FLOOR = Picture("Floor", (4096, 1024), (13.8, 3.26), (0.35, 0.33, 0.30), 84, 0.25, 1.70,
                hues=((1.02, 1.0, 0.965), (1.0, 1.0, 1.0), (0.985, 1.0, 1.03)), copies=2)
SPARE = 8.0 * FLOOR.metres[0] / FLOOR.size[0]      # eight texels round every slab that go on with it
# The rows of the picture, by how much people walk on such slabs, which wears them smooth, with the lengths of the slabs.
SLABS = {"rough": [0.95, 0.70, 1.10, 0.85, 0.65, 1.15, 1.12], "field": [0.80, 1.05, 0.90, 0.70, 1.15, 0.75, 1.17],
         "side": [COURSE, COURSE, 1.10, 0.95, 1.06, 0.92, 1.02], "aisle": [1.22, 0.80, 1.05, 0.75, 1.00, 0.88, 0.82]}
WALKED = {"rough": 0.15, "field": 0.35, "side": 0.55, "aisle": 1.0}
SHELF = stacked([(name, COURSE) for name in SLABS] + [("mortar", 0.05)], SPARE)
# Some slabs are cracked across, some have veins of calcite, and on some the mason's chisel still shows: the row, the slab,
# and which way each line goes, in degrees.
CRACKS = {("rough", 6): [112], ("field", 4): [65], ("side", 6): [97], ("aisle", 0): [104]}
VEINS = {("rough", 3): [30, 38, 150], ("field", 1): [160, 20], ("field", 6): [48, 55], ("side", 3): [10, 25],
         ("side", 5): [125], ("aisle", 2): [35, 28, 140], ("aisle", 5): [170]}
TOOLED = {("rough", 0): 52, ("rough", 4): 128, ("field", 5): 45, ("side", 2): 133}
# The course, counted from the wall, for which a slab was painted in the shade, and the left edge of those with a place.
AMONG = {0: [("rough", k) for k in (0, 1, 3, 4, 6)] + [("aisle", 6)], 3: [("side", k) for k in (3, 4, 5, 6)],
         4: [("field", k) for k in (0, 3, 4, 5, 6)] + [("rough", 5), ("aisle", 5)], 6: [("aisle", k) for k in (0, 1, 2, 3, 4)]}
AMONG[5] = AMONG[4]                     # all of these two courses lies under the benches and between them
PLACES = {("side", 0): (3, COLUMNS[1]), ("side", 1): (3, COLUMNS[3]), ("side", 2): (3, COLUMNS[0] + COURSE),
          ("field", 1): (4, 6.40), ("field", 2): (5, 6.25), ("rough", 2): (6, 6.45)}
FOOTING = [("side", 0), ("side", 1)]    # the square slabs: four of them lie round the foot of a column
# In the open: the smooth ones for the aisle, and any of the others everywhere else.
AISLE = [("aisle", k) for k in range(7)] + AMONG[3]
OPEN = [(name, k) for name in ("rough", "field", "side") for k in range(7) if (name, k) not in FOOTING]


def shade(x, z):
    """How much of the hall's light reaches a place on the floor: half of it at a wall, at the foot of a column and between the
    benches, and all of it half a metre further off."""
    def dim(off, reach): return 1.0 - 0.5 * max(0.0, 1.0 - max(0.0, off) / reach) ** 2
    result = dim(z - PLINTH, 0.4)
    result *= dim(math.hypot(max(0.0, PEWS[0] - x, x - PEWS[-1] - PEW), max(0.0, PEWS_FROM - z, z - PEWS_TO)), 0.45)
    for column in COLUMNS:
        a, b = abs(x - column), abs(z - ROW)
        result *= dim(max(a, b, (a + b) / math.sqrt(2.0)) - FOOT[0][0], 0.33)      # from the eight sides of the foot
    return result


floor.picture = FLOOR


def paintFloor(p):
    rng = random.Random(604)
    size, texel = (p.size[0] // 2, p.size[1]), p.size[0] / p.metres[0]
    wave, mottle, fine = noise(size, 15, 8, 4, rng), noise(size, 40, 20, 5, rng), noise(size, 190, 95, 3, rng)
    grit, stain, wander = noise(size, 1024, 512, 1, rng), noise(size, 12, 7, 3, rng), noise(size, 90, 45, 3, rng)
    scuff, lit = noise(size, 70, 300, 2, rng), [[1.0] * size[0]] * 2
    # By the distance from a slab's edge, in half millimetres: how pale it is, how much dirt lies there, how deep it is, its
    # occlusion, and how rough it is.
    near = [e / 2000.0 for e in range(120)]
    pale, dirt = [1.0 - 0.58 * ramp(0.0065, 0.0030, d) for d in near], [0.17 * ramp(0.055, 0.004, d) for d in near]
    drop = [0.0050 * ramp(0.022, 0.002, d) ** 2 + 0.003 * ramp(0.0065, 0.003, d) for d in near]
    sky, rub = [1.0 - 0.45 * ramp(0.009, 0.003, d) for d in near], [0.20 * ramp(0.05, 0.004, d) for d in near]

    where = {slab: (n, 11.6) for n, slabs in AMONG.items() for slab in slabs}
    where.update(PLACES)
    courses = {}
    for name, row in SLABS.items():
        (t0, t1), places = SHELF[name], spread(row, SPARE)
        number, near, middle = p.beside(row, SPARE)
        def tilt(): return rng.uniform(-0.008, 0.008)
        look = [(rng.uniform(0.82, 1.14), rng.randrange(3), tilt(), tilt()) for _ in row]        # a slab's tone, hue and tilt
        lines = []
        for depth, marks in ((1.0, CRACKS), (0.0, VEINS)):
            for (course, k), ways in marks.items():
                for way in ways if course == name else []:
                    s0, across = places[k], math.radians(way + 90.0)
                    at = (s0 + row[k] * rng.uniform(0.35, 0.65), t0 + (t1 - t0) * rng.uniform(0.35, 0.65))
                    lines.append((depth, s0, s0 + row[k], at, math.cos(across), math.sin(across), rng.uniform(0.6, 1.0)))
        tones, hue, slopeT = ([look[k][n] for k in number] for n in (0, 1, 3))
        slopeS = [look[k][2] * m for k, m in zip(number, middle)]
        hollow = [1.0 - 4.0 * (m / row[k]) ** 2 for k, m in zip(number, middle)]
        # Where the slabs lie, in the open and in the shade: at a column's foot, or where nothing is near; and at their places.
        begin = [[(3, COLUMNS[0]) if (name, k) in FOOTING else (1, 2.0) for k in range(7)], [where[name, k] for k in range(7)]]
        lies = [[(copy[k][0], copy[k][1] + 0.5 * row[k] + m) for k, m in zip(number[2::4], middle[2::4])] for copy in begin]
        courses[name] = (near, tones, hue, slopeS, slopeT, hollow, lines, lies, places)

    for j, t in p.rows():
        name, low, tall = p.strip(SHELF, t)
        if name == "mortar":                                            # what lies under the slabs, and in their joints
            p.row(blend(0.42, (fine[j], 0.05)), [0.0] * size[0], [0.55] * size[0], [0.95] * size[0])
            continue
        ends, tones, hue, slopeS, slopeT, hollow, lines, lies, places = courses[name]
        if j % 4 == 0:                                                  # the light falls off softly: every fourth texel will do
            lit = [[a for n, x in copy for a in [shade(x, n * COURSE + low)] * 4] for copy in lies]
        side, up, walked = min(low, tall - low), low - 0.5 * tall, WALKED[name]
        near = [n if n < side else side for n in ends]
        if side < 0.05:                                                 # the corners are the first to break
            near = [n - (0.05 - e) * (1.0 - side / 0.05) * max(0.1, 0.1 + 2.4 * a) if e < 0.05 else n
                    for n, e, a in zip(near, ends, stain[j])]
        edge = [int(2000.0 * max(0.0, min(0.0595, n + 0.0035 * a))) for n, a in zip(near, wander[j])]
        dirty = [int(2000.0 * max(0.0, min(0.0595, n + 0.040 * a))) for n, a in zip(near, mottle[j])]
        pit = [3.0 * (a - 0.40) if a > 0.40 and b > -0.05 else 0.0 for a, b in zip(fine[j], wave[j])]
        worn = walked * (1.0 - (2.0 * up / tall) ** 2)                  # feet have hollowed the middle of a slab

        tone = blend(1.0, (mottle[j], 0.19), (fine[j], 0.13), (grit[j], 0.07), (scuff[j], 0.02 + 0.06 * walked))
        tone = [s * (a - 0.36 * h - (0.45 * (b - 0.35) if b > 0.35 else 0.0) - dirt[d]) * pale[e]
                for s, a, h, b, d, e in zip(tones, tone, pit, stain[j], dirty, edge)]
        height = blend(0.0, (wave[j], 0.0125), (mottle[j], 0.0019), (fine[j], 0.0004), (grit[j], 0.00005))
        height = [a + s + b * up - 0.004 * worn * c - 0.0016 * h - drop[e]
                  for a, s, b, c, h, e in zip(height, slopeS, slopeT, hollow, pit, edge)]
        for (course, k), way in TOOLED.items():
            if course == name:
                a, b = 400.0 * math.cos(math.radians(way)), 400.0 * math.sin(math.radians(way)) * t
                for i in range(int((places[k] + 0.03) * texel), int((places[k] + SLABS[name][k] - 0.03) * texel)):
                    cut = max(0.0, min(1.0, 0.5 + 1.6 * wave[j][i])) * math.sin(p.places[i] * a + b + 3.0 * fine[j][i])
                    tone[i] *= 1.0 + 0.03 * cut
                    height[i] += 0.00022 * cut
        for depth, s0, s1, at, a, b, strong in lines:                   # the distance from a line that wavers
            middle, reach = at[0] - (t - at[1]) * b / a, 0.05 / abs(a)
            first, last = int(max(s0 * texel + 1, (middle - reach) * texel)), int(min(s1 * texel - 1, (middle + reach) * texel))
            for i in range(first, last):
                off = abs((p.places[i] - at[0]) * a + (t - at[1]) * b + 0.028 * stain[j][i] + 0.012 * wander[j][i])
                if depth and off < 0.016:
                    tone[i] *= 1.0 - 0.45 * ramp(0.0050, 0.0008, off) - 0.10 * ramp(0.016, 0.0, off)
                    height[i] -= 0.0030 * ramp(0.0050, 0.0008, off) + 0.0010 * ramp(0.016, 0.0, off)
                elif not depth and off < 0.0055:
                    tone[i] *= 1.0 + 0.24 * strong * ramp(0.0055, 0.0005, off) * max(0.0, 0.7 + mottle[j][i])
        rough = blend(0.76 - 0.11 * walked - 0.13 * worn, (mottle[j], 0.12), (fine[j], 0.08))
        p.row(tone, height, [[sky[e] * a for e, a in zip(edge, row)] for row in lit],
              [r + 0.3 * h + rub[e] for r, h, e in zip(rough, pit, edge)], hue)


# --- The floor: its shape ------------------------------------------------------------------------------------

laid = []                               # every slab that lies: its picture, and its middle along and across the courses


def lay(slabs, start, end, across, seams):
    """One course from `start` to `end`, of some of the picture's slabs, as (from, to, slab). As a mason would, it lets no joint
    meet one of the course before (`seams`), and leaves no sliver at the end. It lays no picture near itself, and a
    cracked slab only now and then."""
    apart = 2.6
    while True:
        result, u, apart = [], start, 0.995 * apart                      # it asks for a little less at every new try
        def fits(slab):
            long = SLABS[slab[0]][slab[1]]
            middle, rest = u + long / 2.0, end - u - long
            if rest > 1e-6 and (rest <= 0.45 or any(abs(u + long - seam) <= 0.05 * apart for seam in seams)):
                return False
            if slab in CRACKS and rng.random() < 0.85:
                return False
            for other, x, z in laid + [(slab, (a + b) / 2.0, across) for a, b, slab in result]:
                far = apart if abs(across - z) < 0.1 else 0.6 * apart    # in the same course further than in the next one
                if other == slab and abs(across - z) < 2.0 and abs(middle - x) < far:
                    return False
            return True
        while u < end - 1e-6:
            fit = [slab for slab in slabs if fits(slab)]
            if not fit:
                break
            slab = rng.choice(fit)
            result.append((u, min(end, u + SLABS[slab[0]][slab[1]]), slab))
            u = result[-1][1]
        else:
            laid.extend((slab, (a + b) / 2.0, across) for a, b, slab in result)
            return result


def put(corner, right, up, long, slab, turn, shaded, wide=COURSE, start=0.0):
    """One slab, or as much of it as fits: `corner` is its left lower one, seen from above. `turn` lays it the other way round,
    along and across."""
    (low, high), row = SHELF[slab[0]], SLABS[slab[0]]
    s = spread(row, SPARE)[slab[1]] + (row[slab[1]] if turn[0] < 0 else 0.0) + (FLOOR.metres[0] / 2.0 if shaded else 0.0)
    floor.rect(corner, right, up, (0.0, 0.0), (long, wide), s, low + start if turn[1] > 0 else high - start, turn)
    return s


def fixed(n):
    """What has its place in the n-th course from a wall: (from, to, slab, which way round along the hall, in the shade)."""
    result, long = [], lambda slab: SLABS[slab[0]][slab[1]]
    for slab, (course, x) in PLACES.items():
        if course == n and slab not in FOOTING:                         # where the benches begin
            result.append((x, x + long(slab), slab, 1, True))
            end = PEWS[0] + PEWS[-1] + PEW - x
            if n > 3:                                                   # and where they end; in the fourth a column stands there
                result.append((end - long(slab), end, slab, -1, True))
    for i, x in enumerate(COLUMNS if n in (2, 3) else []):              # two square slabs, one on either side of the axis
        for way in (-1, 1):
            shaded = n == 3 and i > 0
            slab = FOOTING[int(i == 3 and way > 0) if shaded else (i + (way > 0)) % 2]
            result.append((min(x, x + COURSE * way), max(x, x + COURSE * way), slab, way, shaded))
    return sorted(result)


floor.box((-THICK, -THICK, -THICK), (LENGTH + THICK, GROUND, OUTER), 0.5, SHELF["mortar"][0])
rng.seed(61)
seams = []
for course in range(15):
    n, sunny = min(course, 14 - course), course > 7                     # counted from the nearer wall
    row, u, across = [], 0.0, (course + 0.5) * COURSE
    for a, b, slab, way, shaded in fixed(n) + [(STEP, STEP, None, 1, False)]:
        if a > u + 1e-6:                                                # from the last slab with a place to this one
            dim = n == 0 or n in AMONG and u > PEWS[0] and a < PEWS[-1] + 1.2
            slabs = AMONG[n] if dim else AISLE if n == 7 else [slab for slab in OPEN if n != 2 or slab not in AMONG[3]]
            row += [(c, d, other, rng.choice((1, -1)), dim) for c, d, other in lay(slabs, u, a, across, seams)]
        if slab:
            row.append((a, b, slab, way, shaded))
        u = b
    for a, b, slab, way, shaded in row:
        # What was painted for its place has the wall below it on the picture, or in the third course the columns' axis.
        up = rng.choice((1, -1)) if not shaded and slab not in FOOTING else (1 if n == 2 else -1) * (-1 if sunny else 1)
        put((a, 0.0, (course + 1) * COURSE), X, back(Z), b - a, slab, (way, up), shaded)
    seams = [b for a, b, slab, way, shaded in row[:-1]]

# The step: three courses across the hall, and the front of the first one with its edge taken off. The last lies in the shade of
# the wall.
seams = []
for n in range(3):
    x = STEP + n * COURSE
    row = lay(AMONG[0] if n == 2 else OPEN, 0.0, WIDTH, x + 100.0, seams)
    for a, b, slab in row:
        turn = rng.choice((1, -1))
        if n > 0:
            put((x, RISE, a), Z, X, b - a, slab, (turn, -1), n == 2)
            continue
        s, t = put((x + 0.02, RISE, a), Z, X, b - a, slab, (turn, 1), False, COURSE - 0.02, 0.02), SHELF[slab[0]][0]
        floor.band([((u, y, a), (u, y, b), s, s + turn * (b - a), t + v) for u, y, v in
                    ((x, 0.0, 0.0), (x, RISE - 0.018, 0.15), (x + 0.02, RISE, 0.17))])
    seams = [b for a, b, slab in row[:-1]]


# --- The columns: their picture ------------------------------------------------------------------------------
# Piers of eight sides, built of drums, with a moulded foot and head, and a square slab on it that carries the roof. A profile
# is a list of points: how far the flat side is from the axis, the height, and whether the edge there is soft (1) or sharp
# (0). The picture has a strip for each of the eight sides, which goes on without an end; and beside them the three
# profiles, unrolled, four times over: for a side that faces the windows, looks past them, stands across, or looks away.

FOOT = [(0.415, -0.01, 0), (0.415, 0.215, 0), (0.390, 0.240, 0), (0.400, 0.262, 1), (0.405, 0.285, 1), (0.398, 0.310, 1),
        (0.375, 0.328, 0), (0.350, 0.338, 0), (0.342, 0.365, 1), (0.350, 0.392, 0), (0.362, 0.402, 1), (0.362, 0.424, 1),
        (0.342, 0.438, 0), (0.328, 0.462, 1), (0.320, 0.520, 0)]
SHAFT = [(0.320, 0.520, 0), (0.317, 2.6, 0), (0.311, 4.7, 0), (0.302, 6.590, 0)]
CROWN = [(0.302, 6.590, 0), (0.322, 6.600, 1), (0.330, 6.625, 1), (0.322, 6.650, 0), (0.304, 6.660, 0), (0.308, 6.780, 1),
         (0.326, 6.880, 1), (0.360, 6.960, 1), (0.412, 7.020, 0), (0.412, 7.050, 0), (0.440, 7.062, 1), (0.456, 7.095, 1),
         (0.446, 7.130, 0), (0.480, 7.145, 0), (0.500, 7.170, 0), (0.500, 7.265, 0), (0.530, 7.290, 0), (0.530, 7.335, 0)]
TOP = [(0.450, 7.330, 0), (SLAB - 0.035, 7.330, 0), (SLAB, 7.365, 0), (SLAB, HEIGHT + 0.01, 0)]       # the slab: from below, up
DRUMS = [0.42, 0.36, 0.44, 0.38, 0.40, 0.36, 0.44]                          # the heights of the drums in the picture: 2.8 m
SIDE, TEXELS = 0.265, (92, 52, 8)       # how wide a side is; the texels of a side, of a profile, and to spare at their edges
COLUMN = Picture("Column", (1024, 1024), (1024 * SIDE / 92, 2.8), (0.6, 0.57, 0.52), 84, 0.55, 1.35,
                 hues=((1.006, 1.0, 0.985), (1.0, 1.0, 1.0), (0.992, 1.0, 1.015)))
PROFILES = ((FOOT, 0.03), (CROWN, 0.72), (TOP, 1.85))                      # and where each begins on the picture


def light(k):
    """How much of the hall's light reaches side k of a column: side 2 faces the windows, side 6 looks away from them."""
    return 0.80 + 0.20 * math.sin(math.radians(45.0 * k))


def along(profile):
    """How far every point of a profile is from its first, along it."""
    far = [0.0]
    for a, b in zip(profile, profile[1:]):
        far.append(far[-1] + math.dist(a[:2], b[:2]))
    return far


def unrolled(profile, others, step):
    """For every texel along a profile: how much sky a small patch there sees past the rest of the profile and past `others`;
    how the light is bent round a soft edge; and how near a texel is to an edge that stands out."""
    lines, far = [(a[:2], b[:2]) for a, b in zip(profile, profile[1:])], along(profile)
    ways = [math.atan2(b[1] - a[1], b[0] - a[0]) for a, b in lines]
    turns = [0.0] + [(b - a) * p[2] for a, b, p in zip(ways, ways[1:], profile[1:])] + [0.0]
    result, d = [], 0.5 * step
    while d < far[-1]:
        i = max(k for k in range(len(lines)) if far[k] <= d)
        f = (d - far[i]) / (far[i + 1] - far[i])
        (ax, ay), (bx, by) = lines[i]
        px, py, seen, whole = ax + (bx - ax) * f, ay + (by - ay) * f, 0.0, 0.0
        for degrees in range(-75, 76, 15):
            angle, weight = ways[i] - math.pi / 2.0 + math.radians(degrees), math.cos(math.radians(degrees))
            dx, dy, whole = math.cos(angle), math.sin(angle), whole + weight
            for (x0, y0), (x1, y1) in lines[:i] + lines[i + 1:] + others:
                ex, ey = x1 - x0, y1 - y0
                cut = dx * ey - dy * ex or 1e-12
                reach, place = ((x0 - px) * ey - (y0 - py) * ex) / cut, ((x0 - px) * dy - (y0 - py) * dx) / cut
                if 1e-4 < reach < 0.5 and 0.0 <= place <= 1.0:
                    break
            else:
                seen += weight
        lean = math.tan(0.5 * (turns[i + 1] * f - turns[i] * (1.0 - f)))
        result.append((seen / whole, lean, ramp(0.012, 0.0, min(d - far[i], far[i + 1] - d)) if ax > 0.33 else 0.0))
        d += step
    return result


def paintColumn(p):
    rng = random.Random(605)
    cloud, fine, grit = noise(p.size, 9, 9, 5, rng), noise(p.size, 110, 110, 3, rng), noise(p.size, 512, 512, 1, rng)
    run = noise(p.size, 80, 5, 3, rng)                                    # what has run down a column
    side, wide, spare = TEXELS
    shaft = 8 * side + 2 * spare                                        # so many texels of a row belong to the eight sides,
    rest = p.size[0] - shaft                                            # and so many to the profiles
    # Beyond the first side the last one goes on, and beyond the last the first.
    round_ = [(s - spare * SIDE / side) % (8 * SIDE) for s in p.places[:shaft]]
    arris = [min(s % SIDE, SIDE - s % SIDE) for s in round_]
    lit = [light(min(7, int(s / SIDE))) for s in round_] + [light(2 + i // (wide + 2 * spare)) for i in range(rest)]
    step, lines = p.metres[1] / p.size[1], lambda profile: [(a[:2], b[:2]) for a, b in zip(profile, profile[1:])]
    # What stands in the light of each: the floor; the slab; the head and the roof.
    seen = [[((0.3, 0.0), (0.9, 0.0))], lines(TOP), lines(CROWN) + [((0.3, HEIGHT), (1.4, HEIGHT))]]
    parts = [(at, unrolled(profile, others, step)) for (profile, at), others in zip(PROFILES, seen)]
    drums = []
    for n, (low, high) in enumerate((low, low + high) for low, high in zip(spread(DRUMS), DRUMS)):
        split = (rng.randrange(4) + 0.5) * SIDE                          # some drums are two stones: where these meet
        look = [(rng.uniform(0.95, 1.05), rng.randrange(3), rng.uniform(-0.006, 0.006)) for _ in range(2)]
        half = [int(n % 3 == 1 and split <= s < split + 4 * SIDE) for s in round_]
        seam = [min(abs(s - split), abs(s - split - 4 * SIDE)) if n % 3 == 1 else 1.0 for s in round_]
        drums.append((low, high, seam, [look[h][0] for h in half] + [1.0] * rest, [look[h][1] for h in half] + [1] * rest,
                      [look[h][2] for h in half] + [0.0] * rest))
    for j, t in p.rows():
        low, high, seam, tones, hue, tilt = next(d for d in drums if d[0] <= t < d[1] or d is drums[-1])
        bed = min(t - low, high - t)
        near = [min(bed, s) + 0.0012 * a for s, a in zip(seam, fine[j])]
        joint = [ramp(0.0042, 0.0012, d) for d in near] + [0.0] * rest
        soft = [ramp(0.014, 0.0, d) for d in near] + [0.0] * rest
        bent = [ramp(0.010, 0.0, d + 0.004 * a) for d, a in zip(arris, fine[j])] + [0.0] * rest    # the edge between two sides
        start, part = min(parts, key=lambda part: max(part[0] - t, t - part[0] - len(part[1]) * step))
        far = len(part) - abs(len(part) - abs((t - start) / step))        # beyond its ends a profile is mirrored
        sky, lean, edge = part[min(len(part) - 1, int(far))]
        base = [1.0] * shaft + [(1.0 + 0.06 * edge) * (1.0 - 0.22 * ramp(0.75, 0.25, sky))] * rest       # dirt in the hollows
        sky = [1.0] * shaft + [0.30 + 0.70 * sky] * rest
        tone = blend(1.0, (cloud[j], 0.08), (fine[j], 0.07), (grit[j], 0.05), (run[j], 0.05), (bent, 0.05))
        height = blend(0.0, (cloud[j], 0.0036), (fine[j], 0.0008), (grit[j], 0.00004))
        height = [h + a * (t - low) - 0.0024 * b * b - 0.0014 * x - 0.0010 * y * y
                  for h, a, b, x, y in zip(height, tilt, bent, joint, soft)]
        p.row([a * s * b * (1.0 - 0.20 * x) for a, s, b, x in zip(tone, tones, base, joint)], height,
              [a * b * (1.0 - 0.16 * x) for a, b, x in zip(lit, sky, joint)], blend(0.82, (cloud[j], 0.10)), hue,
              [0.0] * shaft + [lean] * rest)


# --- The columns: their shape --------------------------------------------------------------------------------

def around(shape, sides, profile, at, places):
    """A profile that stands round the axis with so many sides. `places` gives, for the way a side looks, in eighths of a turn,
    its two edges on the picture."""
    for k in range(0, 8, 8 // sides):
        out = (math.cos(math.radians(45.0 * k)), 0.0, math.sin(math.radians(45.0 * k)))
        right, half, (s0, s1), lines = cross(Y, out), math.tan(math.pi / sides), places(k), []
        for (r, y, soft), d in zip(profile, along(profile)):
            middle = add(scale(out, r), scale(Y, y))
            lines.append((sub(middle, scale(right, r * half)), add(middle, scale(right, r * half)), s0, s1, at + d))
        shape.band(lines)


def column(name, n, x, z):
    """The n-th column. Each begins with another drum of the picture than the one before."""
    shape, texel, (side, wide, spare) = Shape(name, COLUMN, (x, 0.0, z)), SIDE / TEXELS[0], TEXELS
    def strip(k): return (spare + k * side) * texel, (spare + (k + 1) * side) * texel
    def profile(k):                                                     # 0 faces the windows, 3 looks away from them
        first = 8 * side + 3 * spare + min(3, abs(k - 2), 8 - abs(k - 2)) * (wide + 2 * spare)
        return first * texel, (first + wide) * texel
    around(shape, 8, FOOT, PROFILES[0][1], profile)
    around(shape, 8, SHAFT, spread(DRUMS)[3 * n % 7], strip)
    around(shape, 8, CROWN, PROFILES[1][1], profile)
    around(shape, 4, TOP, PROFILES[2][1], profile)


for i, x in enumerate(COLUMNS):
    column(f"Column_{i}0", 2 * i, x, ROW)
    column(f"Column_{i}1", 2 * i + 1, x, WIDTH - ROW)


# --- The benches: their picture ------------------------------------------------------------------------------
# Oak pews: two ends with a curved outline, a seat that slopes back, a closed front below it, and a back of frames and
# panels under a rail. The picture is strips of wood, the grain along them, without an end; only the ends of the
# benches are pictures of their own, three of them side by side.

WOOD = Picture("Wood", (1024, 1152), (3.0, 2.4), (0.30, 0.20, 0.12), 256, 0.12, 2.2, fade=(0.90, 1.0, 1.16))
# The strips, in texels: 480 are a metre, and 8 are to spare on both sides of each.
HIGH = (("edge", 28), ("bevel", 20), ("rail", 60), ("stile", 60), ("panel", 164), ("seat", 220), ("front", 204), ("end", 268))
BOARDS = stacked([(name, high / 480.0) for name, high in HIGH], 8.0 / 480.0)
FEET = 0.03                             # an end stands so far from the left edge of its metre
RINGS = {"rail": 5, "stile": 6, "panel": 13, "seat": 17, "front": 14, "end": 19}      # how many year rings lie across a strip
KNOTS = [("panel", 0.35, 0.14, 0.012), ("panel", 1.90, 0.21, 0.016), ("seat", 2.45, 0.34, 0.010), ("front", 1.15, 0.15, 0.017),
         ("end", 1.45, 0.31, 0.013)]                                      # the strip, the place on it, and the radius
# The outline of an end, from the back foot over the top and the elbow to the front foot: x from the front, and y.
OUTLINE = [(0.545, 0.0), (0.550, 0.03), (0.550, 0.912), (0.537, 0.940), (0.508, 0.950), (0.472, 0.934), (0.442, 0.897),
           (0.410, 0.838), (0.373, 0.773), (0.321, 0.714), (0.250, 0.674), (0.170, 0.656), (0.090, 0.654), (0.032, 0.648),
           (0.006, 0.624), (0.000, 0.588), (0.012, 0.548), (0.030, 0.505), (0.030, 0.125), (0.022, 0.100), (0.000, 0.080),
           (0.000, 0.0)]


def inside(p, x):
    """For a row of the picture that shows the ends of a bench x metres from their front: how far each texel is from the
    outline. There are three ends, one to a metre, and they lie on their backs: up is to the right."""
    near = [9.0] * p.size[0]
    for (x0, y0), (x1, y1) in zip(OUTLINE, OUTLINE[1:] + OUTLINE[:1]):
        ex, ey = x1 - x0, y1 - y0
        square, across, first = ex * ex + ey * ey, x - x0, (x - x0) * ex - y0 * ey
        for i, s in enumerate(p.places):
            y = s % 1.0 - FEET
            k = max(0.0, min(1.0, (first + y * ey) / square))
            d = (across - k * ex) ** 2 + (y - y0 - k * ey) ** 2
            if d < near[i]:
                near[i] = d
    return [math.sqrt(d) for d in near]


def paintWood(p):
    rng = random.Random(606)
    cloud, bend, worn = noise(p.size, 5, 8, 4, rng), noise(p.size, 4, 10, 3, rng), noise(p.size, 14, 14, 4, rng)
    grain, pores, grit = noise(p.size, 5, 128, 4, rng), noise(p.size, 120, 1024, 1, rng), noise(p.size, 512, 512, 1, rng)
    texels, down = p.size
    for j, t in p.rows():
        name, low, tall = p.strip(BOARDS, t)
        high, v = tall - low, low / tall
        ring, push, knot = [(v + 0.17 * a) * RINGS.get(name, 1) for a in bend[j]], [9.0 * a for a in cloud[j]], [0.0] * texels
        for board, s, at, r in KNOTS:                                     # the grain goes round a knot
            off = (low - at) / r
            if board == name and abs(off) < 5.0:
                for i, place in enumerate(p.places):
                    u = ((place - s + 1.5) % 3.0 - 1.5) / r
                    if abs(u) < 9.0:
                        d = math.sqrt((u / 1.8) ** 2 + off * off)
                        ring[i] += math.copysign(1.5 * math.exp(-0.30 * d * d), off)
                        push[i] += math.copysign(9.0 * math.exp(-0.30 * d * d), off)
                        knot[i] = max(knot[i], ramp(1.5, 0.3, d))
        line = [grain[(j + int(a)) % down][i] for i, a in enumerate(push)]
        late = [max(0.0, 1.0 - 3.6 * (r % 1.0)) for r in ring]                # a year ends in a dark line, full of pores
        pore = [max(0.0, a - 0.30) for a in pores[j]]

        base, sky, slit = 1.0, 1.0, 0.0                                     # tone; occlusion; the gap between two boards
        rub = 0.32 * ramp(0.010, 0.0, min(low, high))                        # edges are rubbed pale
        if name == "seat":                                                # from its front to its back
            base, sky = 1.05 - 0.16 * ramp(0.80, 1.0, v), 1.0 - 0.45 * ramp(0.72, 1.0, v)
            rub, slit = rub + 0.22 * ramp(0.1, 0.35, v) * ramp(0.95, 0.6, v), ramp(0.0035, 0.001, abs(low - 0.23))
        elif name == "front":                                             # from the floor up to the seat, whose shade it is in
            base, sky = 0.94 - 0.22 * ramp(0.14, 0.0, v), (0.30 + 0.62 * ramp(1.0, 0.25, v)) * (1.0 - 0.45 * ramp(0.10, 0.0, v))
            slit = ramp(0.0035, 0.001, abs(low - 0.20))
        elif name == "panel":                                             # years of dirt lie along its edges
            base, sky, rub = 0.98 - 0.30 * ramp(0.016, 0.0, min(low, high)), 1.0 - 0.38 * ramp(0.035, 0.0, min(low, high)), 0.0
        elif name == "bevel":
            base, sky, rub = 1.12 - 0.40 * v, 1.0 - 0.35 * v, 0.0
        rub, sky, groove = [rub] * texels, [sky * (1.0 - 0.4 * slit)] * texels, [0.0] * texels
        if name == "end":                                                 # a hollow line runs along the outline
            near = inside(p, low)
            groove = [ramp(0.009, 0.001, abs(d - 0.036)) for d in near]
            rub = [0.35 * ramp(0.009, 0.0, d) - 0.05 * ramp(0.036, 0.040, d) for d in near]
            sky = [(1.0 - 0.22 * a) * (1.0 - 0.45 * ramp(FEET + 0.12, FEET, s % 1.0)) for a, s in zip(groove, p.places)]

        tone = blend(1.0, (line, 0.46), (cloud[j], 0.16), (grit[j], 0.07))
        tone = [base * (a + r * (0.7 + 0.8 * w)) * (1.0 - 0.30 * f * (0.7 + 0.7 * o))
                for a, r, w, f, o in zip(tone, rub, worn[j], late, pores[j])]
        tone = [a * (1.0 - 0.55 * o) * (1.0 - 0.72 * k) * (1.0 - 0.20 * g) * (1.0 - 0.62 * slit)
                for a, o, k, g in zip(tone, pore, knot, groove)]
        height = blend(-0.0022 * slit, (line, 0.0006), (cloud[j], 0.0014), (late, -0.0003), (pore, -0.0006),
                       (groove, -0.0042), (knot, 0.0008))
        p.row(tone, height, sky, blend(0.56, (line, 0.12), (cloud[j], -0.08), (worn[j], 0.14)))


# --- The benches: their shape --------------------------------------------------------------------------------
# Each stays inside 0.55 x 0.95 x 1.9 m. It is built with its front at x = 0 and its back at x = 0.55, and then turned round:
# who sits on it looks along the hall, at the step.

LONG, BOARD = PEWS_TO - PEWS_FROM, 0.055           # how long a bench is, and how thick its ends are


def triangulated(outline):
    """Cuts a flat outline, counter-clockwise, into triangles: the smallest corner that sticks out, again and again."""
    left, result = list(range(len(outline))), []
    def turn(a, b, c): return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
    while len(left) > 2:
        ears = []
        for n, k in enumerate(left):
            ear = (left[n - 1], k, left[(n + 1) % len(left)])
            a, b, c = (outline[i] for i in ear)
            others = [outline[i] for i in left if i not in ear]
            if turn(a, b, c) > 1e-9 and not any(min(turn(a, b, q), turn(b, c, q), turn(c, a, q)) >= -1e-9 for q in others):
                ears.append((math.dist(a, c), n, ear))
        size, n, ear = min(ears)
        result.append(ear)
        del left[n]
    return result


EARS = triangulated(OUTLINE)
cut = dict.fromkeys(BOARDS, 0)          # how many places each strip has been cut at


def begins(name, length=0.0):
    """Where the next board begins on its strip: the golden ratio's share of 3 m further than the last one, which does not
    soon come back near a place it has left. The picture has few knots, and they would be known again, so only every
    ninth place may give a board with one."""
    while True:
        cut[name] += 1
        s = 3.0 * (0.618034 * cut[name] % 1.0)
        if cut[name] % 9 == 0 or not any(strip == name and (at - s) % 3.0 < length for strip, at, across, r in KNOTS):
            return s


def board(shape, name, a, b, c, d, low=0.0, high=1.0):
    """A four-sided board whose grain runs from a to b. It wears its strip from `low` to `high` of the strip's width."""
    (t0, t1), way = BOARDS[name], sub(b, a)
    length = math.sqrt(dot(way, way))
    s, way = begins(name, length), scale(way, 1.0 / length)
    low, high = t0 + low * (t1 - t0), t0 + high * (t1 - t0)
    shape.face([a, b, c, d], [(s + dot(sub(p, a), way), t) for p, t in ((a, low), (b, low), (c, high), (d, high))])


def panelled(shape, origin, right, up, wide, high, lower, upper):
    """A frame with three panels in it, seen from its front: two rails that run all the way, `lower` and `upper` high, four
    stiles between them, and a bevel round each panel."""
    out, stile, post, bevel = cross(right, up), 0.075, 0.065, 0.014          # an outer stile, an inner one
    def at(u, v, deep=0.0): return add(origin, add(add(scale(right, u), scale(up, v)), scale(out, -deep)))
    panel = (wide - 2.0 * stile - 2.0 * post) / 3.0
    starts, top = [stile + i * (panel + post) for i in range(3)], high - upper
    # A rail is one board, but it has a corner wherever a stile meets it, so that no gap opens between the faces.
    corners = [u for s in starts for u in (s, s + panel)]
    for outer, inner, t, order in ((0.0, lower, BOARDS["rail"][0], 1), (high, top, BOARDS["rail"][1], -1)):
        s = begins("rail")
        line = [(0.0, outer), (wide, outer), (wide, inner)] + [(u, inner) for u in corners[::-1]] + [(0.0, inner)]
        for a, b in zip(line[1:], line[2:]):
            fan = [line[0], a, b][::order]
            shape.face([at(u, v) for u, v in fan], [(s + u, t + v - outer) for u, v in fan])
    for u0, u1 in zip([0.0] + [s + panel for s in starts], starts + [wide]):
        board(shape, "stile", at(u1, lower), at(u1, top), at(u0, top), at(u0, lower), 0.05, 0.05 + 7.5 * (u1 - u0))
    for u in starts:
        ring = [(u, lower), (u + panel, lower), (u + panel, top), (u, top)]
        deep = [(u + bevel, lower + bevel), (u + panel - bevel, lower + bevel), (u + panel - bevel, top - bevel),
                (u + bevel, top - bevel)]
        for k in range(4):
            board(shape, "bevel", at(*ring[k]), at(*ring[(k + 1) % 4]), at(*deep[(k + 1) % 4], 0.013), at(*deep[k], 0.013))
        board(shape, "panel", *(at(*p, 0.013) for p in deep))


def bench(i, side, x, z):
    """A bench is two meshes: the seat with the boards below it, and the back with the two ends that carry it all."""
    seat, rest = (Shape(f"{part}_{i}{side}", WOOD, (x, 0.0, z), (PEW, LONG)) for part in ("Seat", "Back"))
    # The two ends: each has two faces, and the edge that runs round them. The three pictures take turns.
    t0, t1 = BOARDS["edge"]
    for n, (z0, z1) in enumerate(((0.0, BOARD), (LONG - BOARD, LONG))):
        for depth, order, s in ((z0, -1, (i + 2 * side + 2 * n) % 3), (z1, 1, (i + 2 * side + 2 * n + 1) % 3)):
            for ear in EARS:
                corners = [OUTLINE[k] for k in ear[::order]]
                rest.face([(*c, depth) for c in corners], [(s + FEET + c[1], BOARDS["end"][0] + c[0]) for c in corners])
        s = begins("edge")
        for a, b in zip(OUTLINE, OUTLINE[1:]):
            far = s + math.dist(a, b)
            rest.face([(*a, z1), (*a, z0), (*b, z0), (*b, z1)], [(s, t0), (s, t1), (far, t1), (far, t0)])
            s = far
    # What lies between them reaches a little into them. From the floor up: the front, and the seat with its rounded nose.
    z0, z1 = BOARD - 0.004, LONG - BOARD + 0.004
    line = [(0.095, 0.0), (0.095, 0.413), (0.044, 0.411), (0.035, 0.420), (0.037, 0.437), (0.049, 0.447), (0.466, 0.417)]
    wears = [("front", 0.0, 0.98), ("front", 0.98, 0.86), ("edge", 0.0, 0.2), ("edge", 0.2, 0.6), ("edge", 0.6, 1.0),
             ("seat", 0.0, 0.93)]
    for a, b, (name, low, high) in zip(line, line[1:], wears):
        board(seat, name, (*a, z0), (*a, z1), (*b, z1), (*b, z0), low, high)
    board(seat, "seat", (0.4945, 0.0, z1), (0.4945, 0.0, z0), (0.4945, 0.412, z0), (0.4945, 0.412, z1), 0.98, 0.08)

    # The back leans by five degrees: its two sides, and the rail on it, which stays a little lower than the ends.
    lean = (0.0888, 0.99605, 0.0)
    panelled(rest, (0.4625, 0.412, z0), Z, lean, z1 - z0, 0.492, 0.085, 0.075)
    panelled(rest, (0.4945, 0.412, z1), back(Z), lean, z1 - z0, 0.492, 0.075, 0.075)
    rail = [(0.492, 0.885), (0.480, 0.894), (0.480, 0.920), (0.493, 0.935), (0.530, 0.935), (0.543, 0.921), (0.543, 0.894),
            (0.534, 0.885)]
    for k, (a, b) in enumerate(zip(rail, rail[1:])):
        board(rest, "rail", (*a, z0), (*a, z1), (*b, z1), (*b, z0), 0.12 * k, 0.12 * k + 0.12)


for i, x in enumerate(PEWS):
    bench(i, 0, x, PEWS_FROM)
    bench(i, 1, x, WIDTH - PEWS_TO)


# --- The light, and where to start ---------------------------------------------------------------------------
# The sun, 30 degrees up and warm: light travels towards (-0.45, -0.50, -0.74), in through the windows and a little toward
# the camera. A dome so dim that the hall is dark wherever the sun does not reach. And the camera: at the near end of
# the aisle, at eye height, looking down the hall. 20 mm on a 23 mm-tall gate is a 60 degree vertical field of view.

LIGHTS = """
    def DistantLight "Sun"
    {
        color3f inputs:color = (1, 0.86, 0.66)
        float inputs:intensity = 7
        bool inputs:normalize = 1
        float3 xformOp:rotateXYZ = (-30, 31.3, 0)
        uniform token[] xformOpOrder = ["xformOp:rotateXYZ"]
    }
    def DomeLight "Sky"
    {
        color3f inputs:color = (0.62, 0.78, 1)
        float inputs:intensity = 0.05
    }
    def Camera "Camera"
    {
        float focalLength = 20
        float verticalAperture = 23
        float2 clippingRange = (0.1, 200)
        double3 xformOp:translate = (1, 1.7, 5.2)
        float3 xformOp:rotateXYZ = (3.6, -93.6, 0)
        uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:rotateXYZ"]
    }"""


# --- Writing it all -----------------------------------------------------------------------------------------

PICTURES = [(STONE, paintStone), (PLASTER, paintPlaster), (FLOOR, paintFloor), (COLUMN, paintColumn), (WOOD, paintWood),
            (IRON, paintIron)]
with open("LightHall.usda", "w", newline="\n") as f:
    f.write(f"""#usda 1.0
(
    defaultPrim = "LightHall"
    metersPerUnit = 1
    upAxis = "Y"
)

def Xform "LightHall"
{{
    def Scope "Materials"
    {{{"".join(material(picture.name) for picture, paint in PICTURES)}
    }}
{"".join(shape.usd() for shape in shapes)}{LIGHTS}
}}
""")
triangles = sum(shape.triangles() for shape in shapes)
print(f"LightHall.usda: {len(shapes)} meshes, {triangles} triangles, {len(PICTURES)} materials,"
      f" {os.path.getsize('LightHall.usda') / 1024:.0f} KB")

for picture, paint in PICTURES:
    if NO_PICTURES or NAMES and picture.name not in NAMES:
        continue
    since = time.perf_counter()
    paint(picture)
    picture.write()
    sizes = [os.path.getsize(f"Textures/Hall{picture.name}{kind}.png") / 1024 for kind in ("Color", "Normal", "Orm")]
    print(f"{picture.name}: colour, normal map, occlusion with roughness: {', '.join(f'{size:.0f}' for size in sizes)} KB,"
          f" {time.perf_counter() - since:.0f} s")
print(f"{time.perf_counter() - started:.0f} s in all")
