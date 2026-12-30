# Assets/Terrain/make_ground.py
# Makes three of the six pictures of the ground (Chapter 38), each with its normals and its heights: a beach, 6 m wide, the scree
# under a cliff, 5 m wide, and the rock of the cliff itself, 8 m wide. It writes Color.png, Normal.png and Height.png into
# Ground/Sand/, Ground/Scree/ and Ground/Rock/. Run it once, in this folder:
#     python make_ground.py                 all nine files, in two to three minutes
#     python make_ground.py 512 scree       only one of the three (sand, scree, rock), and small, to try a change
# Plain Python 3, standard library only. Not part of the build: what it writes is committed.
#
# A map is a list of rows, the top one first. x goes to the right and y down the picture, z is up, and all lengths are metres.
# A map has no edges: what leaves it on the right comes in again on the left, and so it is with top and bottom. That is what `% N`
# is for, and it is why the pictures have no seam.

import math
import os
import random
import struct
import sys
import time
import zlib
from array import array
from functools import lru_cache
from itertools import accumulate, groupby, repeat
from operator import add, mul, sub

N = next((int(word) for word in sys.argv[1:] if word.isdigit()), 1024)      # texels along a side: 1024, 512 or 256
START = time.time()

def say(*words): print(f"{time.time() - START:5.1f} s ", *words, flush=True)


# --- Maps without edges -----------------------------------------------------------------------------------

def finer(rows):
    """Twice as many numbers across and twice as many down, with a smooth surface through the old ones."""
    wide = []
    for row in rows:
        out = [0.0] * (2 * len(row))
        out[0::2] = [0.75 * p + 0.25 * q for p, q in zip(row, row[-1:] + row[:-1])]
        out[1::2] = [0.75 * p + 0.25 * q for p, q in zip(row, row[1:] + row[:1])]
        wide.append(out)
    near = [(row, other) for i, row in enumerate(wide) for other in (wide[i - 1], wide[(i + 1) % len(wide)])]
    return [[0.75 * p + 0.25 * q for p, q in zip(row, other)] for row, other in near]

@lru_cache(None)                                                  # some clouds are wanted more than once
def clouds(seed, count, fade, stop=1, last=1.0):
    """Noise from coarse to fine, with the mean 0 and the spread 1. It begins with count x count random numbers and makes them
    finer again and again. Each time new random numbers come on top, `fade` times as large as the last ones, until they stand
    `stop` texels apart. `last` weakens the finest, those from texel to texel."""
    chance = random.Random(seed).random; size = 1.0; rows = [[chance() - 0.5 for _ in range(count)] for _ in range(count)]
    while count < N:
        rows = finer(rows); count *= 2; size *= fade * (last if count == N else 1.0)
        if N / count >= stop: rows = [[p + size * (chance() - 0.5) for p in row] for row in rows]
    mean = sum(map(sum, rows)) / N / N; spread = math.sqrt(sum(sum([(p - mean) ** 2 for p in row]) for row in rows) / N / N)
    return [array("f", [(p - mean) / spread for p in row]) for row in rows]

def blur(rows, r, passes=1):
    """The mean of the (2r + 1) x (2r + 1) texels around each one. In two passes it is nearly a bell."""
    k = 1.0 / (2 * r + 1)
    for _ in range(passes):
        out = []
        for row in rows:
            sums, total = [0.0], 0.0
            for p in row[-r:] + row + row[:r]: total += p; sums.append(total)
            out.append(array("f", [(b - a) * k for a, b in zip(sums, sums[2 * r + 1:])]))
        rows, out = out, []; total = [sum(column) for column in zip(*(rows[y % N] for y in range(-r, r + 1)))]
        for y in range(N):
            out.append(array("f", [p * k for p in total]))
            total = [p + b - a for p, a, b in zip(total, rows[(y - r) % N], rows[(y + r + 1) % N])]
        rows = out
    return rows

def slow_part(rows, count):
    """What changes slowly from place to place: the means of count x count squares, and a smooth surface through them."""
    s = N // count; out = []
    for j in range(count):
        column = [sum(c) for c in zip(*rows[j * s:j * s + s])]
        out.append([sum(column[i * s:i * s + s]) / s / s for i in range(count)])
    while len(out) < N: out = finer(out)
    return out

def evened(rows, much):
    """The same picture with less of what is lighter or darker over half a metre and more: it would come back in every repeat."""
    slow = slow_part(rows, 8); mean = sum(map(sum, rows)) / N / N
    return [array("f", [p * (1 + much * (mean / q - 1)) for p, q in zip(a, b)]) for a, b in zip(rows, slow)]

def without_stripes(rows):
    """From a hill one looks along the rows of the picture, or its columns, or its diagonals, and sees only the mean of each. Where some that
    lie side by side are lighter than the others there is a stripe, all over the slope. So each gives up what it has too much of."""
    across, down, rising, falling = [], [0.0] * N, [0.0] * N, [0.0] * N; turned = lambda line, k: line[k:] + line[:k]
    for y, row in enumerate(rows):
        across.append(sum(row)); down = list(map(add, down, row))
        rising = list(map(add, rising, turned(row, -y))); falling = list(map(add, falling, turned(row, y)))
    mean = sum(across) / N; r = N // 60; lines = []
    for line in (across, down, rising, falling):                  # only what 2r + 1 of them have in common: a single one makes no stripe
        sums = [0.0] + list(accumulate(line[-r:] + line + line[:r]))
        lines.append([((q - p) / (2 * r + 1) - mean) / N for p, q in zip(sums, sums[2 * r + 1:])])
    across, down, rising, falling = lines
    return [array("f", [p - a - b - c - across[y] for p, a, b, c in zip(row, down, turned(rising, y), turned(falling, -y))])
            for y, row in enumerate(rows)]

def without_waves(rows, limit):
    """A picture is a sum of waves. Some of them fit only one to eight times into it, and where one of these is stronger than the rest, the
    eye finds it again in every repeat. So a wave that fits k times into the picture may not be higher than limit(k)."""
    n = 32; s = N // n; cells = []; extra = [[0.0] * n for _ in range(n)]                         # 32 x 32 means are enough to see them
    for j in range(n):
        column = [sum(c) for c in zip(*rows[j * s:j * s + s])]; cells.append([sum(column[i * s:i * s + s]) / s / s for i in range(n)])
    turn = [(math.cos(2 * math.pi * i / n), math.sin(2 * math.pi * i / n)) for i in range(n)]
    for across, down in ((i, j) for i in range(9) for j in range(-8, 9) if (i, j) > (0, 0) and math.hypot(i, j) < 8.5):
        wave = [[turn[(across * x + down * y) % n] for x in range(n)] for y in range(n)]          # its cosine and its sine in every cell
        a, b = (2 / n / n * sum(p * w[k] for row, line in zip(cells, wave) for p, w in zip(row, line)) for k in (0, 1))
        high = math.hypot(a, b); most = limit(math.hypot(across, down))
        if high > most:
            k = 1 - most / high; extra = [[p + k * (a * c + b * d) for p, (c, d) in zip(row, line)] for row, line in zip(extra, wave)]
    while len(extra) < N: extra = finer(extra)
    return [array("f", map(sub, row, line)) for row, line in zip(rows, extra)]


# --- Out they go: colours, normals and heights ---------------------------------------------------------------

def write_png(path, rows, palette=None):
    """An 8-bit PNG with one byte for each texel: a grey, or the number of its colour in a palette."""
    small = bytes(min(v, 256 - v) for v in range(256)); above = bytes(N); out = bytearray()
    for row in rows:
        tries = [row]
        if not palette:                                           # a grey row packs better as differences: to its left, to the row
            left = bytes(1) + row[:-1]                            # above, or to the mean of both. The smallest numbers win.
            tries += [bytes([(p - q) & 255 for p, q in zip(row, left)]), bytes([(p - q) & 255 for p, q in zip(row, above)]),
                      bytes([(p - (q + r >> 1)) & 255 for p, q, r in zip(row, left, above)])]
        best = min(range(len(tries)), key=lambda k: sum(tries[k].translate(small))); out.append(best); out += tries[best]; above = row
    def chunk(kind, data): return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", N, N, 8, 3 if palette else 0, 0, 0, 0)))
        if palette: f.write(chunk(b"PLTE", bytes(c for color in palette for c in color)))
        f.write(chunk(b"IDAT", zlib.compress(bytes(out), 9)) + chunk(b"IEND", b""))
    say(f"{path}: {os.path.getsize(path) / 1024:.0f} KB")

def few_colors(red, green, blue):
    """The 256 colours that stand best for all texels, and for each texel the number of the nearest one. With one byte for a texel
    in place of three the files are half as large, and the grain hides the steps."""
    def pile(colors):
        wide, c = max((max(q[c] for q in colors) - min(q[c] for q in colors), c) for c in range(3))
        return wide * len(colors) ** 0.5, c, colors
    every = len(red) // 20000 | 1; piles = [pile(list(zip(red[::every], green[::every], blue[::every])))]
    while len(piles) < 256:                                       # one pile of colours; the widest is cut in two at its middle
        piles.sort(key=lambda p: p[0]); wide, c, colors = piles.pop(); colors.sort(key=lambda q: q[c])
        piles += [pile(colors[:len(colors) // 2]), pile(colors[len(colors) // 2:])]
    palette = sorted((tuple(sum(q[c] for q in colors) / len(colors) for c in range(3)) for wide, c, colors in piles), key=sum)
    # Colours that differ by less than 4 share a drawer, and the first one in it decides for all of them. From the back to the front: so the first one stays.
    drawer = bytes(v >> 2 for v in range(256)); drawers = list(zip(*(c.translate(drawer) for c in (red, green, blue)))); nearest = {}
    for key, (r, g, b) in dict(zip(reversed(drawers), zip(reversed(red), reversed(green), reversed(blue)))).items():
        far = [2 * (p - r) ** 2 + 3 * (q - g) ** 2 + (s - b) ** 2 for p, q, s in palette]; nearest[key] = far.index(min(far))
    return palette, bytes(map(nearest.__getitem__, drawers))

def rows_of(numbers): return [bytes(numbers[y * N:y * N + N]) for y in range(N)]

def linear(byte):
    c = byte / 255
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4

def srgb(light):
    c = min(1.0, light)
    return 255 * (12.92 * c if c <= 0.0031308 else 1.055 * c ** (1 / 2.4) - 0.055)

def write_color(path, color, target):
    """The colour picture, encoded for a screen. Its mean, in linear light, has to be `target`: the guide prints that number."""
    curve = bytes(int(srgb(i / 4095) + 0.5) for i in range(4096)); planes = []
    for rows, goal in zip(color, target):
        k = 4095 * goal * N * N / sum(map(sum, rows)); planes.append(bytes([curve[min(4095, int(p * k))] for row in rows for p in row]))
    palette, numbers = few_colors(*planes); count = [numbers.count(i) for i in range(256)]
    # 256 colours, rounded to bytes, miss it by a little. So all of them move a little, and each is rounded up or down, whichever makes up
    # for the ones before it.
    columns = []
    for goal, column in zip(target, zip(*palette)):
        light = [linear(byte) for byte in column]; k = goal * N * N / sum(n * p for n, p in zip(count, light)); off, column = 0.0, []
        for n, p in zip(count, light):
            down = int(srgb(p * k)); byte = min((down, down + 1), key=lambda byte: abs(off + n * (linear(byte) - p * k)))
            off += n * (linear(byte) - p * k); column.append(byte)
        columns.append(column)
    write_png(path, rows_of(numbers), list(zip(*columns)))
    say("    its mean, linear: " + ", ".join(f"{sum(n * linear(byte) for n, byte in zip(count, column)) / N / N:.4f}" for column in columns))

def write_normals(path, height, cell):
    """Which way the ground faces: red to the right, green up the picture, blue out of the ground. It is read off the height: from the
    texel on the left to the one on the right the ground rises by so much, so here it leans to the left. Walls count as less steep."""
    red, green, blue = bytearray(), bytearray(), bytearray(); k = 0.5 / cell
    for y in range(N):
        row = height[y]
        for left, right, above, below in zip(row[-1:] + row[:-1], row[1:] + row[:1], height[y - 1], height[(y + 1) % N]):
            x, up = (left - right) * k, (below - above) * k; s = 1 / (1 + math.sqrt(x * x + up * up) / 3); x *= s; up *= s
            s = 127 / math.sqrt(1 + x * x + up * up)              # so long that the arrow (x, up, 1) gets the length 1
            red.append(int(128.5 + x * s)); green.append(int(128.5 + up * s)); blue.append(int(128.5 + s))
    palette, numbers = few_colors(red, green, blue); write_png(path, rows_of(numbers), [tuple(round(c) for c in q) for q in palette])

def write_height(path, height, low, high, middle):
    """The heights as bytes, 0 to 255. One texel in a hundred is lower than `low`, one in a hundred higher than `high`, and the mean
    is `middle`: the guide calculates with these three. A straight line takes care of the first two, and a bend in it of the third."""
    order = sorted(p for row in height[::4] for p in row[::4]); a, b = order[len(order) // 100], order[len(order) * 99 // 100]
    def byte(p, bend):
        t = (p - a) / (b - a)
        return max(0, min(255, int(255 * (low + (high - low) * (t ** bend if 0 < t < 1 else t)) + 0.5)))
    least, most = 0.2, 5.0
    for _ in range(30):                                           # which bend? Try the middle, and go on in the right half
        bend = math.sqrt(least * most); mean = sum(byte(p, bend) for p in order[::8]) / len(order[::8]) / 255
        least, most = (bend, most) if mean > middle else (least, bend)
    rows = [bytes([byte(p, bend) for p in row]) for row in height]; write_png(path, rows); order = sorted(b"".join(rows))
    say(f"    1st percentile {order[N * N // 100] / 255:.3f}, 99th {order[N * N * 99 // 100] / 255:.3f}, mean {sum(order) / N / N / 255:.3f}")


# --- The scree: a heap of broken stones -------------------------------------------------------------------
# Nobody draws a stone here. Stones fall on a heap, and all the rest is read off the heap.

SCREE = 5.0                                                       # metres of ground in the picture
SIZES = [(0.40, 0.55, 20, 14), (0.25, 0.40, 105, 14), (0.15, 0.25, 300, 3), (0.09, 0.15, 560, 4), (0.05, 0.09, 1000, 7),
         (0.025, 0.05, 2200, 10), (0.012, 0.025, 2600, 14)]       # so large, from and to; how many; and each has the choice of so many places

def scree():
    # 1. The stones, the largest first. Each is what a few planes leave between them, and each has a grey of its own. The number 53
    #    starts the dice: of a dozen heaps this is the one in which no stone catches the eye.
    stones, faces = throw_stones(random.Random(53)); say(len(stones), "stones with", len(faces) - 1, "faces")

    # 2. They fall on a heap, one after the other. The top of a stone is the lowest of its planes, and where that is higher than the
    #    heap, the stone lies on top. Two cells for each texel, across and down, so that the edges come out smooth.
    height, face = pile_up(stones, 2 * N); say("they lie on a heap")

    # 3. The texels of the picture: their height, and the grey of the stone on top. No edge stays quite straight.
    height, light, warm, seen = to_texels(height, face, faces); say("in texels")

    # 4. From near no face is flat: chips, lumps, creases and grain, and on old stones a little lichen.
    lichen = roughen(height, light, warm, seen, faces, SCREE / N)

    # 5. What stands out wears off.
    height = wear_edges(height); say("seen from near")

    # 6. The shade in the gaps, from the height alone: how much of the sky does each texel see?
    sky = sky_seen(height, SCREE / N); say("the shade")

    # 7. The colours: the grey of each stone, dust where it is deep, and all of it times the shade. Then goes what is lighter than the
    #    rest over half a metre and more, or in a stripe: from a hill the eye would find it again in every repeat.
    color = finish(paint_scree(height, light, warm, lichen, sky), lambda grey: without_stripes(evened(grey, 0.85))); say("the colours")

    # 8. Three files. The colour is scaled to its mean, the normals are read off the height, and the height is scaled to its percentiles.
    write_color("Ground/Scree/Color.png", color, (0.198, 0.174, 0.137))
    write_normals("Ground/Scree/Normal.png", height, SCREE / N)
    write_height("Ground/Scree/Height.png", height, 0.14, 0.66, 0.40)

def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]
def unit(a): k = 1 / math.sqrt(dot(a, a)); return a[0] * k, a[1] * k, a[2] * k

def break_stone(dice, size):
    """The planes along which a stone of about `size` metres broke. The stone is what they leave between them. Each plane has a
    direction (x, y, z), in which it looks out of the stone, and a distance from the stone's middle."""
    # Three axes at right angles, long, broad and short. The short one is more or less upright: a stone lies on its broad side.
    up = unit((dice.gauss(0, 0.38), dice.gauss(0, 0.38), 1)); long = unit(cross(up, (dice.gauss(0, 1), dice.gauss(0, 1), 0.1)))
    axes = long, cross(up, long), up; half = size * dice.uniform(0.48, 0.62), size * dice.uniform(0.40, 0.52), size * dice.uniform(0.27, 0.46)
    planes = []; block = dice.random() < 0.33
    if block:                                                     # a block: two planes across each axis, and then a few corners off
        for axis, far in zip(axes, half):
            for side in (1, -1): planes.append((unit([side * p + dice.gauss(0, 0.2) for p in axis]), far * dice.uniform(0.8, 1.0)))
    cuts = dice.randint(3, 5) if block else dice.randint(9, 13)   # or a splinter: broken anyhow
    while cuts:
        n = unit([dice.gauss(0, 1) for _ in range(3)]); parts = [abs(dot(n, axis)) * far for axis, far in zip(axes, half)]
        if all(dot(n, other) < 0.82 for other, far in planes):    # but not nearly the same way as one that is there
            planes.append((n, sum(parts) * dice.uniform(0.62, 0.86) if block else math.hypot(*parts) * dice.uniform(0.62, 1.0))); cuts -= 1
    return planes, half[2]

def grey_of(dice, size):
    """How light a stone is, and how warm its grey. No large stone may be the lightest by far, or the only brown one: the eye would find it
    again in every repeat. The small ones may be anything."""
    luck = dice.random(); warm = dice.uniform(-0.25, 0.25); light = math.exp(dice.uniform(-0.45, 0.24) if size > 0.15 else dice.uniform(-0.30, 0.27))
    if size > 0.1: return light, warm + (0.35 if luck > 0.86 else -0.3 if luck > 0.76 else 0.0)
    return light * (1.2 if luck < 0.08 else 0.75 if luck < 0.16 else 1.0), warm + (0.7 if luck > 0.9 else -0.5 if luck > 0.82 else 0.0)

def loneliness(place, size, others):
    """How far a place is from the nearest of the other large stones, the short way round, and measured in their sizes."""
    gap = lambda p, q: math.remainder(p - q, SCREE)
    return min((math.hypot(gap(place[0], x), gap(place[1], y)) / (size + other) for x, y, other in others), default=9)

class Stone: still = None                                         # where it has always been, if it has never moved

def show_faces(dice, stone, planes, faces, light, warm, own):
    """The planes of a loose stone that one sees from above, and a grey for each. What looks down is hidden, and what hangs over is as good as
    a steep wall."""
    stone.planes = []
    for (x, y, z), far in sorted(planes, key=lambda plane: plane[0][2]):
        if z > -0.6:
            stone.planes.append((len(faces), x, y, max(z, 0.13), far))
            faces.append((min(1.45, light * math.exp(dice.gauss(0, 0.09))), warm, *own))

def throw_stones(dice, sizes=SIZES):
    """All stones, the largest first, and one list of all their faces. A face is: how light, how warm; where in the noise it begins, how rough,
    how speckled, and whether lichen grows on it."""
    stones, faces, large = [], [], []
    for least, most, count, choice in sizes:
        for _ in range(count):
            stone = Stone(); size = stone.size = least * (most / least) ** dice.random(); planes, stone.thick = break_stone(dice, size)
            # The places where it may come to rest. The large ones keep away from each other: each has taken the loneliest already.
            stone.places = [(dice.uniform(0, SCREE), dice.uniform(0, SCREE)) for _ in range(choice)]
            if size >= 0.25:
                stone.places = [max(stone.places, key=lambda place: loneliness(place, size, large))]; large.append((*stone.places[0], size))
            light, warm = grey_of(dice, size)
            own = [dice.randrange(N) for _ in range(3)], dice.uniform(0.6, 1.4), dice.uniform(0.10, 0.20), size > 0.07 and dice.random() < 0.4
            show_faces(dice, stone, planes, faces, light, warm, own); stones.append(stone)
    return stones, faces + [(0.75, 0.8, [0, 0, 0], 1.4, 0.16, False)]        # the last face of all is the bare ground

def come_to_rest(stone, height, cell):
    """Where a stone stays: x, y and z of its middle, and how the heap makes it lean: so much up for each metre to the right, and down."""
    if stone.still: return stone.still
    side = len(height); r = 0.36 * stone.size; high = lambda x, y: height[int(y / cell) % side][int(x / cell) % side]
    # It rolls: of its places it takes the deepest.
    x, y = min(stone.places, key=lambda p: sum(high(p[0] + i * r, p[1] + j * r) for i, j in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1))))
    # There it feels for the heap at nine points, leans the way they rise, and sinks until it lies on the third highest.
    spots = [(i * r, j * r) for i, j in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1), (0.6, 0.6), (-0.6, 0.6), (0.6, -0.6), (-0.6, -0.6))]
    under = [high(x + i, y + j) for i, j in spots]; k = 0.6 / sum(i * i for i, j in spots)
    right = max(-0.7, min(0.7, k * sum(h * i for h, (i, j) in zip(under, spots))))
    down = max(-0.7, min(0.7, k * sum(h * j for h, (i, j) in zip(under, spots))))
    return x, y, sorted(h - right * i - down * j for h, (i, j) in zip(under, spots))[6] + (0.7 if stone.size > 0.05 else 1.0) * stone.thick, right, down

def pile_up(stones, side):
    """The heart of it: the stones fall on a heap, one after the other. It makes two maps of side x side cells, seen
    from above: how high the heap is there, in metres, and the number of the face that one sees."""
    cell = SCREE / side
    height = [array("f", [0.0]) * side for _ in range(side)]
    face = [array("i", [-1]) * side for _ in range(side)]       # -1: the last face of the list, the bare ground
    for stone in stones:
        x0, y0, z0, right, down = come_to_rest(stone, height, cell)
        # Each of its planes is a height over the ground: so high at the stone's middle, and so much more for each
        # metre to the right and down.
        planes = [(right - nx / nz, down - ny / nz, z0 + far / nz, number)
                  for number, nx, ny, nz, far in stone.planes]
        reach = 0.85 * stone.size
        for y in range(int((y0 - reach) / cell), int((y0 + reach) / cell) + 1):
            heights, faces = height[y % side], face[y % side]   # past an edge it goes on at the other side
            line = [(a * cell, z + b * (y * cell - y0) - a * x0, number) for a, b, z, number in planes]
            for x in range(int((x0 - reach) / cell), int((x0 + reach) / cell) + 1):
                # The top of the stone is the lowest of its planes here. As soon as one of them is lower than the
                # heap, the stone is, too, and nobody sees it.
                top, heap = 99.0, heights[x % side]
                for a, z, number in line:
                    z += a * x
                    if z <= heap: break
                    if z < top: top, seen = z, number
                else: heights[x % side], faces[x % side] = top, seen                      # no break: it lies on top
    return height, face

def to_texels(height, face, faces):
    """From cells to texels: how high each is, how light and how warm its grey is, and which face it shows. A texel is two cells wide. And
    nothing in a heap is as straight as a ruler, so each looks a few millimetres beside its place. There it covers parts of three cells."""
    aside, along = clouds(18, 32, 0.66, 3), clouds(19, 32, 0.66, 3); far = 2.2 * N / 1024; side = 2 * N
    lights, warmths = [f[0] for f in faces], [f[1] for f in faces]; high, light, warm, seen = [], [], [], []
    for y in range(N):
        h, l, w, s = [], [], [], []
        for x, right, down in zip(range(N), aside[y], along[y]):
            u = 2 * x + side + far * right; v = 2 * y + side + far * down; i, j = int(u), int(v); f, g = u - i, v - j
            i, k, m = i % side, (i + 1) % side, (i + 2) % side; a, b, c = height[j % side], height[(j + 1) % side], height[(j + 2) % side]
            top, middle, bottom = (1 - f) * a[i] + a[k] + f * a[m], (1 - f) * b[i] + b[k] + f * b[m], (1 - f) * c[i] + c[k] + f * c[m]
            h.append(0.25 * ((1 - g) * top + middle + g * bottom))
            a, b = face[j % side], face[(j + 1) % side]; four = a[i], a[k], b[i], b[k]; s.append(b[k])
            l.append(0.25 * sum([lights[n] for n in four])); w.append(0.25 * sum([warmths[n] for n in four]))
        high.append(array("f", h)); light.append(array("f", l)); warm.append(array("f", w)); seen.append(array("i", s))
    return high, light, warm, seen

@lru_cache(None)
def chips():
    """A broken face from near: the same heap once more, a tiny one, 256 texels wide, made of chips that are 3 to 13 texels long. So it has
    straight edges. How much higher than the mean is each texel, counted in texels, and how much lighter?"""
    stones, faces = throw_stones(random.Random(9), [(0.14, 0.26, 700, 2), (0.07, 0.14, 2200, 3)]); height, face = pile_up(stones, 256)
    tones = [math.log(f[0]) for f in faces]; low = sum(map(sum, height)) / 65536; dark = sum(tones[n] for row in face for n in row) / 65536
    again = N // 256 + 1                                          # so often side by side: then a piece of it can begin anywhere
    return ([array("f", [(p - low) * 256 / SCREE for p in row]) * again for row in height],
            [array("f", [tones[n] - dark for n in row]) * again for row in face])

def roughen(high, light, warm, seen, faces, texel):
    """A broken face from near: grain, lumps, creases and chips. They change how high a texel stands and how light it is, and each stone has
    its own piece of them. From a few metres away nothing is left of the finest, because the smaller pictures take the means. What comes
    back is how much lichen covers a texel: it grows on some of the stones."""
    twice = lambda rows: [array("f", row) * 2 for row in rows]; lichen = []
    grain, lumps = twice(clouds(11, 32, 0.95, 1, 0.6)), twice(clouds(15, 32, 0.62, 4)); turned = twice(zip(*clouds(15, 32, 0.62, 4))); bumps, tones = chips()
    for y, (h, l, w) in enumerate(zip(high, light, warm)):
        x = 0; spots = array("f", bytes(4 * N))
        for n, stretch in groupby(seen[y]):                       # one stretch of the row after the other, each on one face
            end = x + len(list(stretch)); at = slice(x, end); (i, j, k), rough, speck, old = faces[n][2:]
            own = list(zip(grain[(y + j) % N][x + i:end + i], lumps[(y + i) % N][x + k:end + k], turned[(y + j) % N][x + k:end + k]))
            chip = slice((x + j) % 256, (x + j) % 256 + end - x); bump, tone = bumps[(y + i) % 256][chip], tones[(y + i) % 256][chip]; x = end
            h[at] = array("f", [p + rough * (0.0008 * g + 0.0016 * b + 0.0024 * (0.8 - abs(m))) + 1.5 * speck * texel * c
                                for p, (g, b, m), c in zip(h[at], own, bump)])
            l[at] = array("f", [p * max(0.3, 1.04 + speck * (g + 0.06 * g * abs(g)) + 0.05 * (b - abs(m)) + 5 * speck * c)
                                for p, (g, b, m), c in zip(l[at], own, tone)])
            w[at] = array("f", [p + 0.25 * b for p, (g, b, m) in zip(w[at], own)])
            if old: spots[at] = array("f", [max(0.0, min(0.5, 1.4 * (b + 0.25 * (0.8 - abs(m)) + 0.6 * g - 1.15))) for g, b, m in own])
        lichen.append(spots)
    return lichen

def wear_edges(height):
    """Takes the slow ups and downs out of the heap. Then it rounds what stands out from the mean of the texels around it, here more and there less.
    And what is left stands out a little more: an edge has to be an edge."""
    height = without_stripes([array("f", [p - q for p, q in zip(a, b)]) for a, b in zip(height, slow_part(height, 8))]); tough = clouds(18, 32, 0.66, 3); out = []
    for rows in zip(height, blur(height, 1), tough):
        worn = [(min(p, 0.4 * p + 0.6 * (q + 0.006 + 0.002 * t)), q) for p, q, t in zip(*rows)]
        out.append(array("f", [p + 0.6 * max(-0.004, min(0.004, p - q)) for p, q in worn]))
    return out

def finish(color, even, calm=0.0):
    """The same colours without what the eye would find again in every repeat. `even` takes stripes or slow waves out of their grey. `calm`:
    how much of what is lighter or darker than the mean, over a hand's width, is taken away. Then each texel moves a little further away
    from the mean of its neighbours, as a camera does it: that makes edges sharp. Red, green and blue all change by the same factor. So no
    place changes its hue, and a dark gap stays dark."""
    grey = [array("f", [(r + g + b) / 3 for r, g, b in zip(*rows)]) for rows in zip(*color)]; mean = sum(map(sum, grey)) / N / N; factor = []
    for rows in zip(grey, even(grey), blur(grey, 1), blur(grey, N // 128) if calm else grey):
        factor.append(array("f", [(1 + (e - g) / mean + 0.7 * max(-0.6, min(0.8, g / near - 1))) * (mean / around) ** calm
                                  for g, e, near, around in zip(*rows)]))
    return [[array("f", map(mul, row, line)) for row, line in zip(rows, factor)] for rows in color]

def sky_seen(height, cell):
    """How much of the sky each texel sees, 0 to 1. It looks in eight directions, up to 26 texels far: how steeply does the heap rise there?
    The steeper, the less sky."""
    reach = [r * N / 1024 for r in (1.5, 4, 10, 26) if r * N >= 1024]                             # so many texels away
    slopes = [[array("f", [p / cell / r for p in row]) for row in height] for r in reach]         # the height by that: a difference is a slope
    ways = []; out = []
    for a in (math.pi * (k + 0.5) / 4 for k in range(8)):
        ways.append([(round(r * math.cos(a)), round(r * math.sin(a)), rows) for r, rows in zip(reach, slopes)])
    for y in range(N):
        steepest = []
        for way in ways:                                          # what rises less than 0.2 hides nothing
            there = [(rows[(y + down) % N], right, rows[y]) for right, down, rows in way]
            steepest.append(map(max, repeat(0.2), *[map(sub, row[right:] + row[:right], here) for row, right, here in there]))
        out.append(array("f", [sum([1 / (1 + (slope - 0.2) ** 2) for slope in eight]) / 8 for eight in zip(*steepest)]))
    return out

def paint_scree(height, light, warm, lichen, sky):
    """Red, green and blue, linear."""
    near, around = blur(height, 1), blur(height, max(1, N // 256), 2); dust, rubbed = clouds(21, 32, 0.8), clouds(19, 32, 0.66, 3); color = [], [], []
    for rows in zip(height, light, warm, lichen, sky, near, around, dust, rubbed):
        red, green, blue = [], [], []
        for h, grey, tint, grown, seen, close, wide, d, e in zip(*rows):
            grey *= 0.27 * (1 + (28 + 16 * e) * max(-0.004, min(0.003, h - close)))               # an edge that stands out is rubbed pale
            r, g, b = grey * (1 + 0.10 * tint), grey, grey * (1 - 0.13 * tint)
            if grown: r += (0.325 - r) * grown; g += (0.32 - g) * grown; b += (0.265 - b) * grown
            # Dust lies where it is deeper than around, and where one sees little sky. And there it is darker, too.
            deep = max(0.0, min(0.8, 60 * (wide - h) + 0.45 * d + 1.6 * (1 - seen) - 1.0)); shade = 0.42 + 0.58 * seen * seen
            red.append((r + (0.245 - r) * deep) * shade); green.append((g + (0.215 - g) * deep) * shade); blue.append((b + (0.172 - b) * deep) * shade)
        for whole, row in zip(color, (red, green, blue)): whole.append(array("f", row))
    return color


# --- The rock: a wall that has broken, and has not fallen yet ---------------------------------------------------
# The same heap again. But most of what one sees has never moved: it is the rock itself. This picture stands on cliffs, and it lies on
# slopes. So its beds are only a hint: the rock has broken in three directions, the large pieces more often along the beds than across
# them, and no block is longer than two metres.

ROCK = 8.0                                                        # metres of rock in the picture
SMALL = SCREE / ROCK                                              # pile_up makes heaps of 5 m: this one is built small, and made large again

def rock():
    # 1. The wall breaks into pieces, and they break again, until there are blocks of all sizes. Then comes the rubble. The number 14
    #    starts the dice: of thirty walls this is the calmest.
    dice = random.Random(14); blocks, cards, stones, faces = [], [], [], []
    for piece in big_pieces(dice): break_up(dice, piece, cards, blocks)
    for block in sorted(blocks, key=lambda block: -block.out): set_block(dice, block, stones, faces)    # the highest first: that is quicker
    count = len(stones); drop_rubble(dice, stones, faces); faces.append((0.7, 0.4, [0, 0, 0], 1.4, 0.16, False))
    size = sorted(block.long for block in blocks); say(f"{len(blocks)} blocks, {size[0]:.2f} to {size[-1]:.2f} m long, half of them over",
        f"{size[len(size) // 2]:.2f} m; {count - len(blocks)} sheets on them; {len(stones) - count} loose stones")

    # 2. The heap, as for the scree. The wall stands about 44 cm out of the ground, and the deepest crack ends 32 cm above it.
    height, face = pile_up(stones, 2 * N); height = [array("f", [max(p / SMALL, 0.32) for p in row]) for row in height]
    say("they are in their places")

    # 3. Texels, chips and grain, worn edges and shade, as for the scree. But from far away no place may stand out. So no slow wave in
    #    the height is steeper than 2 %: one that fits k times into the picture is ROCK / k long. And where a hand's width is higher or
    #    lower than the rest, a fifth of that goes.
    height, light, warm, seen = to_texels(height, face, faces); roughen(height, light, warm, seen, faces, ROCK / N)
    height = without_waves(wear_edges(height), lambda k: 0.02 * ROCK / k / (2 * math.pi))
    height = [array("f", [p - 0.2 * q for p, q in zip(*rows)]) for rows in zip(height, blur(height, N // 128))]; say("seen from near")
    sky = sky_seen(height, ROCK / N); say("the shade")

    # 4. The colours: the grey of each block, faint stains that do not care for the cracks, a little lichen, dust. And no slow wave that is
    #    lighter or darker than the mean by more than 2 %; and of what a hand's width is lighter or darker than the mean, a third goes.
    def even(grey): mean = sum(map(sum, grey)) / N / N; return without_waves(grey, lambda k: 0.02 * mean)
    color = finish(paint_rock(height, light, warm, sky), even, 0.34); say("the colours")

    # 5. Three files.
    write_color("Ground/Rock/Color.png", color, (0.271, 0.258, 0.195))
    write_normals("Ground/Rock/Normal.png", height, ROCK / N)
    write_height("Ground/Rock/Height.png", height, 0.22, 0.89, 0.53)

def side_of(shape, x, y, nx, ny, gap):
    """One side of a straight cut through the point (x, y): the side to which (nx, ny) does not look. A shape is a list of its corners,
    (x, y, gap), and from each to the next runs a crack that is so wide."""
    out = []
    for (a, b, g), (c, d, _) in zip(shape, shape[1:] + shape[:1]):
        here, there = (a - x) * nx + (b - y) * ny, (c - x) * nx + (d - y) * ny
        if here <= 0: out.append((a, b, g))
        if (here <= 0) != (there <= 0):                           # this side of the shape is cut: here is a new corner
            t = here / (here - there); out.append((a + t * (c - a), b + t * (d - b), gap if here <= 0 else g))
    return out

def measure(shape):
    """The middle of the box round a shape, its area, how long its longest line is from corner to corner, and which way that runs."""
    xs, ys, _ = zip(*shape); x, y = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2; sides = list(zip(shape, shape[1:] + shape[:1]))
    area = sum((a - x) * (d - y) - (c - x) * (b - y) for (a, b, _), (c, d, _) in sides) / 2
    long, way = max((math.hypot(a - c, b - d), math.atan2(b - d, a - c)) for i, (a, b, _) in enumerate(shape) for c, d, _ in shape[:i])
    return x, y, abs(area), long, way

def roundness(shape):
    """Near 1 for a shape that is as broad as it is long, near 0 for a splinter or a sharp point."""
    around, sharp = 0.0, 1.0
    for a, b, c in zip(shape, shape[1:] + shape[:1], shape[2:] + shape[:2]):
        u, v = (a[0] - b[0], a[1] - b[1]), (c[0] - b[0], c[1] - b[1]); m = math.hypot(*u) * math.hypot(*v); around += math.hypot(*u)
        if m > 1e-6: sharp = min(sharp, 2.0 - 1.67 * (u[0] * v[0] + u[1] * v[1]) / m)
    return 12.6 * measure(shape)[2] / around ** 2 * sharp

def part_of(piece, shape, further=0.0, right=0.0, down=0.0, lighter=0.0, warmer=0.0):
    """A part of a piece, behind the same front. Or its front stands further out, leans another way, or has another grey."""
    new = Stone(); new.shape = shape; new.x, new.y, new.area, new.long, new.way = measure(shape)
    new.out = piece.out + piece.right * (new.x - piece.x) + piece.down * (new.y - piece.y) + further
    new.right, new.down = piece.right + right, piece.down + down  # so much further out for each metre to the right, and down
    new.light, new.warm = max(-0.15, min(0.11, piece.light + lighter)), max(-0.3, min(0.3, piece.warm + warmer)); return new

def big_pieces(dice):
    """Twenty pieces, about two metres long and a little less high. Each has a middle, and to it belongs all that is nearer to it than
    to any other middle."""
    wall = Stone(); wall.x = wall.y = wall.right = wall.down = wall.light = wall.warm = 0.0; wall.out = 0.44; pieces = []
    middles = [((i + 0.5 * (j % 2) + dice.uniform(-0.33, 0.33)) * ROCK / 4, (j + dice.uniform(-0.25, 0.25)) * ROCK / 5) for j in range(5) for i in range(4)]
    for x, y in middles:
        shape = [(x - 4, y - 4, 0), (x + 4, y - 4, 0), (x + 4, y + 4, 0), (x - 4, y + 4, 0)]
        for a, b in ((u + i * ROCK - x, v + j * ROCK - y) for u, v in middles for i in (-1, 0, 1) for j in (-1, 0, 1)):       # past an edge, too
            if 0 < math.hypot(a, b) < 5: shape = side_of(shape, x + a / 2, y + b / 2, a, b, 0.008)
        pieces.append(part_of(wall, shape))
    return pieces

def break_up(dice, piece, cards, blocks):
    """Breaks a piece in two, and each half again. A card says how long a piece may be to stay as it is: so there are blocks of all sizes
    everywhere."""
    if not cards: cards += [0.4, 0.6, 0.85, 1.15, 1.45, 1.75]; dice.shuffle(cards)
    if piece.long <= cards.pop() or piece.long < 0.36: blocks.append(piece); return
    beds = math.radians(dice.gauss(-4, 13)); best = 0.0
    if 0.55 < piece.long < 1.5 and dice.random() < 0.14: part_in_layers(dice, piece, beds, blocks); return
    # It tries nine breaks, along the beds or in one of two other directions, and takes the one that leaves the rounder halves.
    for _ in range(9):
        way = dice.choice([beds, beds, math.radians(dice.gauss(76, 11)), math.radians(dice.gauss(76, 11)), math.radians(dice.gauss(128, 13))])
        t = dice.uniform(-0.22, 0.22) * piece.long; x, y = piece.x + t * math.cos(piece.way), piece.y + t * math.sin(piece.way)
        nx, ny = -math.sin(way), math.cos(way); gap = dice.choice([0.0, 0.003, 0.006, 0.010, 0.018])
        halves = side_of(piece.shape, x, y, nx, ny, gap), side_of(piece.shape, x, y, -nx, -ny, gap)
        if min(map(len, halves)) < 3: continue
        good = min(map(roundness, halves)) * min(1.0, min(measure(half)[2] for half in halves) / piece.area / 0.3)
        if way == beds and piece.long > 1.0: good *= 1.4          # a large piece would rather part along the beds
        if good > best: best, one, two, along = good, *halves, way == beds
    if not best: blocks.append(piece); return
    # What one half wins, the other one loses: it stands further out, leans another way, is lighter or warmer. Along the beds more than
    # across. So there is no large dark place, whatever the dice show.
    moves = dice.random() < (0.9 if along else 0.5); luck = lambda: dice.choice((-1, 1)) * dice.uniform(0.5, 1.3)
    turn = dice.uniform(0, 2 * math.pi); lean = 0.14 * dice.uniform(0.4, 1.0) * moves; further = 0.095 * piece.long ** 0.75 * luck() * moves
    lighter = 0.12 * luck() * (1.15 if along else 0.6 if moves else 0.25); warmer = 0.28 * luck() * (1.0 if moves else 0.3)
    change = further, lean * math.cos(turn), lean * math.sin(turn), lighter, warmer; share = measure(two)[2] / piece.area
    for half, k in ((one, share), (two, share - 1)): break_up(dice, part_of(piece, half, *(k * c for c in change)), cards, blocks)

def part_in_layers(dice, piece, way, blocks):
    """A piece that has parted along its beds, into a short stack of layers. Each one is broken across, so none runs on for long."""
    nx, ny = -math.sin(way), math.cos(way); far = [(x - piece.x) * nx + (y - piece.y) * ny for x, y, _ in piece.shape]
    at, rest, sign = min(far), piece.shape, 1
    while rest:
        at += dice.uniform(0.09, 0.24); layer, rest, sign = rest, None, -sign; x, y = piece.x + at * nx, piece.y + at * ny
        if at < max(far) - 0.08: layer, rest = side_of(layer, x, y, nx, ny, 0.004), side_of(layer, x, y, -nx, -ny, 0.004)
        layer = part_of(piece, layer, sign * dice.uniform(0.008, 0.028), 0, 0, sign * dice.uniform(0.02, 0.10))
        a = way + math.pi / 2 + dice.gauss(0, 0.3); t = dice.uniform(-0.25, 0.25) * layer.long
        x, y = layer.x + t * math.cos(way), layer.y + t * math.sin(way)
        for k in (1, -1):
            half = side_of(layer.shape, x, y, -k * math.sin(a), k * math.cos(a), dice.choice([0.0, 0.006, 0.012]))
            if len(half) < 3 or measure(half)[2] < 1e-3: continue
            blocks.append(part_of(layer, half, dice.uniform(-0.015, 0.015), 0, 0, dice.uniform(-0.05, 0.05)))

def set_block(dice, block, stones, faces):
    """A block that is still in its place, and perhaps a sheet that still hangs on it: what is left of a layer that has come off."""
    own = [dice.randrange(N) for _ in range(3)], dice.uniform(1.8, 3.0), dice.uniform(0.05, 0.12), False
    out = max(0.35, min(0.56, block.out)); corners = [(x - block.x, y - block.y, gap) for x, y, gap in block.shape]
    def face(paler):
        faces.append((min(1.25, math.exp(block.light + dice.gauss(paler, 0.6 * paler))), block.warm, *own)); return len(faces) - 1
    def cut(planes, way, steep, far):                             # a plane that looks this way, is so steep, and so far from the middle
        planes.append((face(0.06), math.cos(way), math.sin(way), steep, far))
    def put(planes, out):
        stone = Stone(); stone.size = (max(max(abs(x), abs(y)) for x, y, _ in corners) + 0.05) / 0.85 * SMALL; stones.append(stone)
        stone.still = block.x * SMALL, block.y * SMALL, 0.0, 0.0, 0.0
        planes = [(number, nx, ny, nz, (far + nz * out) * SMALL) for number, nx, ny, nz, far in planes]
        stone.planes = planes[:1] + sorted(planes[1:], key=lambda plane: plane[3])              # its front, then the steep ones first
    front = [(face(0.0), -block.right, -block.down, 1.0, 0.0)]; walls = []
    for (x, y, gap), (u, v, _) in zip(corners, corners[1:] + corners[:1]):
        way = math.atan2(u - x, y - v); way += math.pi if x * math.cos(way) + y * math.sin(way) < 0 else 0.0
        cut(walls, way, 0.13 if dice.random() < 0.62 else dice.uniform(0.3, 1.1), x * math.cos(way) + y * math.sin(way) - gap / 2)
        if math.hypot(u - x, v - y) > 0.25 and dice.random() < 0.35:        # a side breaks at a corner: from there it goes on another way
            t = dice.uniform(0.15, 0.85); way += dice.choice((-1, 1)) * dice.uniform(0.05, 0.22); steep = dice.choice([0.13, 0.13, 0.4, 0.9])
            cut(walls, way, steep, (x + t * (u - x)) * math.cos(way) + (y + t * (v - y)) * math.sin(way) - gap / 2)
    # Corners have come off, and parts of the front.
    planes = front + walls
    for x, y, _ in corners:
        if dice.random() < 0.3:
            way = math.atan2(y, x) + dice.gauss(0, 0.35); steep = dice.choice([0.2, 0.5, 1.0, 1.8]) * dice.uniform(0.7, 1.3)
            cut(planes, way, steep, math.hypot(x, y) * dice.uniform(0.62, 0.93))
    for _ in range(int(block.long / 0.3 + dice.random())):
        cut(planes, dice.uniform(0, 7), dice.uniform(1.0, 4.5), block.long * dice.uniform(0.0, 0.38))
    if block.long > 0.42 and dice.random() < 0.4:
        sheet = [(face(0.0), *front[0][1:])] + walls
        for _ in range(dice.choice([1, 2, 2, 3])):
            cut(sheet, dice.uniform(0, 7), dice.choice([0.13, 0.2, 0.4, 0.9]), block.long * dice.uniform(-0.08, 0.30))
        put(sheet, out + dice.uniform(0.008, 0.028))
    put(planes, out)

def drop_rubble(dice, stones, faces):
    """What has broken out of the wall, 2 to 35 cm large, the largest first. It rolls to where the wall is deep, as the scree does, but one
    stone in nine stays where it falls. And every square metre gets its share."""
    sizes = sorted((0.022 * 16 ** dice.random() ** 2.3 for _ in range(2400)), reverse=True)
    for i, size in enumerate(sizes):
        stone = Stone(); stone.size = size * SMALL; planes, stone.thick = break_stone(dice, stone.size)
        left, top = 5 * i % 8, (5 * i // 8 * 3 + i) % 8           # of 64 stones, each falls into another square metre
        stone.places = [((left + dice.random()) * SMALL, (top + dice.random()) * SMALL) for _ in range(12 if i % 9 else 1)]
        own = [dice.randrange(N) for _ in range(3)], dice.uniform(0.6, 1.4), dice.uniform(0.10, 0.20), False
        show_faces(dice, stone, planes, faces, math.exp(dice.uniform(-0.14, 0.08)), dice.uniform(-0.3, 0.3), own); stones.append(stone)

def even_spots(seed):
    """Spots of half a metre, about as light as dark, and none that stands out."""
    rows = clouds(seed, 16, 0.72, 2)
    return [array("f", [math.tanh(1.6 * (p - q)) for p, q in zip(a, b)]) for a, b in zip(rows, slow_part(rows, 4))]

def paint_rock(height, light, warm, sky):
    """Red, green and blue, linear."""
    near, around = blur(height, 1), blur(height, max(1, N // 256), 2); dust, rubbed = clouds(21, 32, 0.8), clouds(19, 32, 0.66, 3); color = [], [], []
    stains, hues, lichen = even_spots(43), even_spots(44), clouds(46, 128, 0.7, 2, 0.7)
    for rows in zip(height, light, warm, sky, near, around, dust, rubbed, stains, hues, lichen):
        red, green, blue = [], [], []
        for h, grey, tint, seen, close, wide, d, e, stain, hue, grown in zip(*rows):
            grey *= 0.21 * (1 + (22 + 14 * e) * max(-0.005, min(0.004, h - close))) * (1 + 0.05 * stain); tint += 0.35 * hue
            r, g, b = grey * (1.03 + 0.085 * tint), grey, grey * (0.94 - 0.12 * tint)
            grown = min(0.55, 1.6 * (grown + 0.7 * stain - 0.5 * hue - 1.75))                      # lichen, where the rock is pale and cool
            if grown > 0: r += (0.29 - r) * grown; g += (0.29 - g) * grown; b += (0.245 - b) * grown
            deep = max(0.0, min(0.7, 28 * (wide - h) + 0.4 * d + 1.4 * (1 - seen) - 1.0)); shade = 0.46 + 0.54 * seen * seen
            red.append((r + (0.200 - r) * deep) * shade); green.append((g + (0.178 - g) * deep) * shade); blue.append((b + (0.145 - b) * deep) * shade)
        for whole, row in zip(color, (red, green, blue)): whole.append(array("f", row))
    return color


# --- The sand: ripples that the wind made ------------------------------------------------------------------

BEACH = 6.0                                                       # metres of ground in the picture
RIPPLES = 10, 58                                                  # so many crests along its two sides: 10 cm apart, and a little aslant
BITS = [(520, 0.004, 0.008, 1.0, 0.0010, (0.68, 0.63, 0.54)), (260, 0.004, 0.009, 1.0, 0.0010, (0.20, 0.17, 0.14)),      # broken shell, dark grains
        (60, 0.009, 0.019, 1.4, 0.0035, (0.68, 0.63, 0.55)), (40, 0.008, 0.017, 1.3, 0.0035, (0.55, 0.42, 0.33)),        # shells, white and brown
        (60, 0.008, 0.018, 1.3, 0.0045, (0.25, 0.23, 0.21)), (70, 0.008, 0.016, 1.8, 0.0020, (0.15, 0.11, 0.07)),        # small stones, seaweed
        (45, 0.03, 0.08, 14, 0.0025, (0.24, 0.17, 0.10)), (60, 0.03, 0.09, 18, 0.0015, (0.60, 0.51, 0.33))]              # twigs, straw
                                                                  # how many; how long, from and to; how many times as long as broad; how high; colour

def sand():
    # 1. Where the crests stand: the wind has no plan, but neighbours have to agree.
    X, Y = wind_field(3); say("the wind")

    # 2. The ripples there, their grains, and the dark ones that gather in the troughs.
    height, color = ripples(X, Y); say("the ripples")

    # 3. What the sea and the wind left.
    strew(random.Random(36), height, color); say("the bits")

    # 4. Damp patches and stripes would come back in every repeat. Then three files, as for the scree.
    color = [without_stripes(evened(rows, 0.9)) for rows in color]
    write_color("Ground/Sand/Color.png", color, (0.345, 0.314, 0.223))
    write_normals("Ground/Sand/Normal.png", height, BEACH / N)
    write_height("Ground/Sand/Height.png", height, 0.24, 0.74, 0.53)

def wind_field(seed, count=128, steps=40):
    """Each of count x count places has an arrow (X, Y), and its direction says how far the crests there are shifted. The arrows begin at
    random. In each step they turn a little to their neighbours and grow towards the length 1. But here and there they cannot agree: once
    round such a place they turn once round, too, and in its middle there is no arrow. There a crest ends, or two become one."""
    dice = random.Random(seed); X, Y = ([[dice.gauss(0, 0.5) for _ in range(count)] for _ in range(count)] for _ in range(2))
    def pull(Z, y):
        z = Z[y]; near = zip(z, z[-1:] + z[:-1], z[1:] + z[:1], Z[y - 1], Z[(y + 1) % count])
        return [0.16 * (left + right) + 0.09 * (above + below) - 0.5 * own for own, left, right, above, below in near]
    for _ in range(steps):
        rows = [(X[y], Y[y], pull(X, y), pull(Y, y)) for y in range(count)]
        X = [[p + a + 0.2 * p * (1 - p * p - q * q) for p, q, a in zip(x, y, dx)] for x, y, dx, dy in rows]
        Y = [[q + b + 0.2 * q * (1 - p * p - q * q) for p, q, b in zip(x, y, dy)] for x, y, dx, dy in rows]
    while len(X) < N: X, Y = finer(X), finer(Y)
    return X, Y

def cross_section(t):
    """A ripple from the side, for t from 0 to 1: a long way up against the wind, a crest, and a short way down."""
    if t < 0.68: t /= 0.68; return 0.35 * t + 0.65 * t * t * (1.6 - 0.6 * t)
    return ((1 - t) / 0.32) ** 1.5

def ripples(X, Y):
    """The height of the sand, and its colour, linear."""
    side = [cross_section(i / 2048) for i in range(2048)]; side = [sum(side[(i + j) % 2048] for j in range(-60, 61, 12)) / 11 for i in range(2048)]
    mean = sum(side) / 2048; side = [t - mean for t in side]      # the crest a little rounded, and the mean at 0
    bend, strong = clouds(31, 4, 0.5, 40), clouds(32, 8, 0.7, 8); grain, lumps, damp = clouds(33, 64, 0.95), clouds(34, 32, 0.7, 3), clouds(35, 8, 0.6, 8)
    height, color, chance = [], ([], [], []), random.Random(37).random; turn = 2048 / (2 * math.pi)
    for y in range(N):
        high, red, green, blue = [], [], [], []; row = RIPPLES[1] * 2048 * y / N; step = RIPPLES[0] * 2048 / N
        for x, a, b, w, s, g, l, p in zip(range(N), X[y], Y[y], bend[y], strong[y], grain[y], lumps[y], damp[y]):
            # Which part of a ripple is here? The crests lie in rows, shifted by the arrow, and bent. Where there is no arrow, there is no crest.
            wave = side[int(row + step * x + turn * (math.atan2(b, a) + 1.6 * w + 0.12 * l)) & 2047]
            tall = min(1.0, math.sqrt(a * a + b * b)) ** 1.5 * (0.0128 + 0.0024 * s); dust = chance() - 0.5
            high.append(tall * wave + 0.0008 * l + 0.0003 * g + 0.0011 * dust + 0.0012 * p)
            # Dark grains gather in the troughs, and a few coarse ones, light or dark, lie everywhere.
            light = 1 + 0.045 * g + 0.02 * l + 0.10 * dust + (0.13 if dust > 0.475 else -0.17 if dust < -0.46 else 0.0) - 0.025 * p
            light += (0.16 if wave < 0 else 0.05) * wave * (1 + 0.25 * p); warm = 0.012 * p - 0.05 * wave + 0.02 * (chance() - 0.5)
            red.append(0.45 * light * (1 + warm)); green.append(0.40 * light); blue.append(0.28 * light * (1 - 1.5 * warm))
        for whole, one in zip((height, *color), (high, red, green, blue)): whole.append(array("f", one))
    return height, color

def strew(dice, height, color):
    """Shells, small stones, twigs. They lie in the troughs: of five places each takes the deepest."""
    for count, least, most, slim, high, tint in BITS:
        for _ in range(count):
            x, y = min(((dice.uniform(0, N), dice.uniform(0, N)) for _ in range(5)), key=lambda p: height[int(p[1]) % N][int(p[0]) % N])
            long = 0.5 * dice.uniform(least, most) * N / BEACH; broad = max(0.45, long / slim); shade = dice.uniform(0.8, 1.15); r = math.ceil(long + 1)
            a, bow = (dice.gauss(0, 0.8), dice.uniform(-0.12, 0.12)) if slim > 5 else (dice.uniform(0, math.pi), 0.0); c, s = math.cos(a), math.sin(a)
            for j in range(int(y) - r, int(y) + r + 1):
                for i in range(int(x) - r, int(x) + r + 1):
                    u = (i - x) * c + (j - y) * s; v = (j - y) * c - (i - x) * s + bow * (u * u / long - 0.4 * long); d = math.hypot(u / long, v / broad)
                    k = min(1.0, (1 - d) * broad + 0.5)           # how much of the texel it covers
                    if k > 0:
                        height[j % N][i % N] += high * k * (1 - 0.5 * min(1.0, d * d))
                        for rows, t in zip(color, tint): rows[j % N][i % N] += (t * shade - rows[j % N][i % N]) * k

if __name__ == "__main__":
    for name, make in (("sand", sand), ("scree", scree), ("rock", rock)):
        if name in sys.argv or not {"sand", "scree", "rock"} & set(sys.argv): make()
