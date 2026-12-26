# Assets/Terrain/make_island.py
# Writes Chapter 36's heightmap: Island/Island.png, a 16-bit grayscale PNG of an island in a shallow sea,
# 4096 x 4096 texels at 8 m each (32,768 m across), with its height range in the file's text chunks; and
# Chapter 38's material map: Island/IslandMaterials0.png and IslandMaterials1.png, what the ground is made of.
# Run once, from Assets/Terrain/:
#     python make_island.py
# Plain Python 3, standard library only. Not part of the build: the PNG it writes is committed (in Git LFS).
# It takes a little over two minutes on a desktop CPU and up to 2.7 GiB of memory; `python make_island.py
# --quick` makes a small preview in seconds instead.
#
# How it works, in four steps (Chapter 36 section 7):
#   1. the shape, on a coarse grid of 1024 x 1024 cells of 32 m: a coastline bent by noise, and mountains
#      wherever a sum of noise octaves is high, taller toward the middle of the island;
#   2. erosion: raindrops that run downhill, pick up soil where they speed up and drop it where they slow
#      down, carving valleys; first on grids four and two times coarser, for the long valleys, then on it;
#   2b. (Chapter 38) on the same grid, six weights for what the ground is made of: sand, grass, soil, scree,
#      rock and snow, from the heights, the slopes, and the footprints the last raindrops left;
#   3. the grid enlarged four times, to 8 m texels, with a smooth curve through the coarse heights, and small
#      noise added on land for detail the coarse grid could not hold;
#   4. heights from HEIGHT_MIN to HEIGHT_MAX written as 0 to 65535.
#
# The committed run printed:
#     size 4096 x 4096 at 8 m (32,768 m), seed 36, work grid 1024, 1000000 droplets; heights -166.0 to
#     954.4 m, stored -200 to 1000 m
# with Python 3.13 on Linux. Another Python version or C library makes a similar island, not this one
# (Chapter 36 section 7 says why), so the committed PNG is the reference. Chapter 38: the material map comes
# from the same run, and the three files are one set: never mix a rerun's map with the committed island.

import argparse
import array
import hashlib
import itertools
import math
import os
import random
import struct
import time
import zlib

# The numbers the committed Island.png was made with. Change them and run again for another island.
SIZE          = 4096       # texels per side of the PNG
TEXEL         = 8.0        # metres per texel: the map is SIZE * TEXEL = 32,768 m across
WORK          = 1024       # cells per side of the grid steps 1 and 2 work on: 32 m each
SEED          = 36
ISLAND_RADIUS = 10500.0    # metres from the centre to the coast, on average
PEAK          = 950.0      # metres: the highest point after erosion, under the clouds' 1,500 m
SEA_FLOOR     = -160.0     # metres: the sea floor far from the coast
DROPLETS      = 1000000    # raindrops on erosion's finest grid (step 2), about one per cell; a quarter, and a
                           # sixteenth, of that on the grids 2 and 4 times coarser
HEIGHT_MIN    = -200.0     # metres stored as 0
HEIGHT_MAX    = 1000.0     # metres stored as 65535: steps of 1,200 / 65,535 = 1.8 cm


# --- Step 1: noise ---------------------------------------------------------------------------------------

# Catmull-Rom's four weights for a point a fraction t of the way from sample 1 to sample 2: a smooth curve
# through every sample, used both to make noise from a coarse random lattice and, in step 3, to enlarge.
def catmull_rom(t):
    t2, t3 = t * t, t * t * t
    return (-0.5 * t3 + t2 - 0.5 * t,
            1.5 * t3 - 2.5 * t2 + 1.0,
            -1.5 * t3 + 2.0 * t2 + 0.5 * t,
            0.5 * t3 - 0.5 * t2)


# One line of samples made `factor` times longer. `line` holds the coarse samples with two extra at each
# end, so line[2] is coarse sample 0. Output sample i sits at coarse position (i + 0.5) / factor - 0.5, so
# every output sample with the same i % factor has the same four weights: one list comprehension each.
def enlarge_line(line, factor, count):
    out = [0.0] * count
    n = count // factor
    for phase in range(factor):
        p = (phase + 0.5) / factor - 0.5
        base = math.floor(p)
        w0, w1, w2, w3 = catmull_rom(p - base)
        k = base + 1   # index in `line` of the first of the four samples, for output column 0
        out[phase::factor] = [w0 * a + w1 * b + w2 * c + w3 * d for a, b, c, d in
                              zip(line[k:k + n], line[k + 1:k + 1 + n], line[k + 2:k + 2 + n], line[k + 3:k + 3 + n])]
    return out


# A whole grid made `factor` times larger: every row, then every column (the same four weights per phase,
# applied to whole rows at once).
def enlarge(grid, factor, count):
    rows = [enlarge_line(row, factor, count) for row in grid]
    n = count // factor
    out = [None] * count
    for phase in range(factor):
        p = (phase + 0.5) / factor - 0.5
        base = math.floor(p)
        w0, w1, w2, w3 = catmull_rom(p - base)
        k = base + 1
        for j in range(n):
            a, b, c, d = rows[k + j], rows[k + j + 1], rows[k + j + 2], rows[k + j + 3]
            out[j * factor + phase] = [w0 * x0 + w1 * x1 + w2 * x2 + w3 * x3 for x0, x1, x2, x3 in zip(a, b, c, d)]
    return out


# One octave of value noise on a count x count grid: random values in [-1, 1] on a lattice `spacing` cells
# apart, joined by the smooth curve. `spacing` divides `count`.
def value_noise(rng, count, spacing):
    n = count // spacing + 4
    lattice = [[rng.uniform(-1.0, 1.0) for _ in range(n)] for _ in range(n)]
    return enlarge(lattice, spacing, count)


def smoothstep(edge0, edge1, x):
    t = min(max((x - edge0) / (edge1 - edge0), 0.0), 1.0)
    return t * t * (3.0 - 2.0 * t)


def make_shape(rng, work):
    cell = SIZE * TEXEL / work

    # Sums octaves of value noise from a lattice `first` cells apart down to `last`, each `gain` times as
    # strong as the one before, then shifts and scales the sum to an average of 0 and a spread (standard
    # deviation) of 1, so the numbers below mean the same for any seed.
    def fbm(first, last, gain):
        total = [[0.0] * work for _ in range(work)]
        weight = 1.0
        spacing = first
        while spacing >= last:
            noise = value_noise(rng, work, spacing)
            total = [[t + weight * v for t, v in zip(tr, nr)] for tr, nr in zip(total, noise)]
            weight *= gain
            spacing //= 2
        values = [t for tr in total for t in tr]
        mean = sum(values) / len(values)
        spread = math.sqrt(sum((t - mean) ** 2 for t in values) / len(values))
        return [[(t - mean) / spread for t in tr] for tr in total]

    bend = fbm(work // 2, work // 32, 0.6)       # the coastline: 16 km down to 1 km across
    massif = fbm(work // 4, 2, 0.55)             # where the mountains stand: 8 km down to 64 m
    crests = value_noise(rng, work, work // 16)  # ridge lines, 2 km apart

    heights = []
    for j in range(work):
        z = (j + 0.5 - work / 2) * cell
        row = []
        for i in range(work):
            x = (i + 0.5 - work / 2) * cell
            r = math.hypot(x, z) / (ISLAND_RADIUS * (1.0 + 0.12 * bend[j][i]))   # 1 at the coast
            dome = max(1.0 - r * r, 0.0)                    # 1 in the middle, 0 at the coast
            inland = smoothstep(1.0, 0.45, r)               # where the mountains rise
            m = max(massif[j][i] + 0.3, 0.0) ** 1.6         # mountains where the noise is high, lowland between
            ridge = (1.0 - abs(crests[j][i])) ** 3
            land = 6.0 + 120.0 * dome + 250.0 * inland * m * (0.8 + 0.2 * ridge)
            sea = SEA_FLOOR * smoothstep(1.0, 1.4, r) - 6.0
            blend = smoothstep(1.05, 0.95, r)
            row.append(sea + (land - sea) * blend)
        heights.append(row)
    return heights


# --- Step 2: erosion -------------------------------------------------------------------------------------

# Chapter 38: erosion's footprints, for the material map (step 2b). Each call of erode below replaces them, so
# after step 2 they are the last pass's, on the finest grid: how many droplet steps began nearest each cell,
# and how much soil they dropped there (in cells of height, as erode's heights are).
footprints = {}


# Raindrops, one at a time (Hans Theobald Beyer, "Implementation of a method for hydraulic erosion", 2015).
# Each starts somewhere at random with a little water and no soil, and steps one cell at a time downhill,
# keeping some of its direction (inertia). How much soil it can carry grows with how steeply it is falling,
# how fast it moves, and how much water it has left. Carrying less than that, it picks soil up; carrying
# more, or going uphill, it drops some. The soil comes from, and goes to, the four cells around it.
def erode(heights, work, droplets, rng):
    cell = SIZE * TEXEL / work   # metres per cell of this grid
    w = work
    h = array.array("d", (v / cell for row in heights for v in row))   # heights in cells: slopes are plain numbers
    INERTIA, CAPACITY, MIN_SLOPE = 0.1, 4.0, 0.01
    DEPOSIT, ERODE, EVAPORATE, GRAVITY, STEPS = 0.02, 0.15, 0.02, 4.0, 64
    sqrt = math.sqrt
    random01 = rng.random
    visits = footprints["visits"] = array.array("d", bytes(8 * w * w))      # Chapter 38
    settled = footprints["settled"] = array.array("d", bytes(8 * w * w))    # Chapter 38
    for _ in range(droplets):
        x = 1.0 + random01() * (w - 3)
        y = 1.0 + random01() * (w - 3)
        dx = dy = 0.0
        speed, water, soil = 1.0, 1.0, 0.0
        for _ in range(STEPS):
            ix, iy = int(x), int(y)
            fx, fy = x - ix, y - iy
            i = iy * w + ix
            h00, h10, h01, h11 = h[i], h[i + 1], h[i + w], h[i + w + 1]
            gx = (h10 - h00) * (1.0 - fy) + (h11 - h01) * fy
            gy = (h01 - h00) * (1.0 - fx) + (h11 - h10) * fx
            here = h00 + (h10 - h00) * fx + (h01 - h00) * fy + (h00 - h10 - h01 + h11) * fx * fy
            dx = dx * INERTIA - gx * (1.0 - INERTIA)
            dy = dy * INERTIA - gy * (1.0 - INERTIA)
            length = sqrt(dx * dx + dy * dy)
            if length < 1e-9:
                break
            dx /= length
            dy /= length
            x += dx
            y += dy
            if x < 1.0 or y < 1.0 or x >= w - 2 or y >= w - 2:
                break
            jx, jy = int(x), int(y)
            gx2, gy2 = x - jx, y - jy
            k = jy * w + jx
            a, b, c, d = h[k], h[k + 1], h[k + w], h[k + w + 1]
            there = a + (b - a) * gx2 + (c - a) * gy2 + (a - b - c + d) * gx2 * gy2
            if there < 0.0:
                break   # into the sea, which carries its soil away: the coast keeps its shape
            drop = there - here   # negative going downhill
            capacity = max(-drop, MIN_SLOPE) * speed * water * CAPACITY
            if soil > capacity or drop > 0.0:
                amount = min(drop, soil) if drop > 0.0 else (soil - capacity) * DEPOSIT
                soil -= amount
            else:
                amount = -min((capacity - soil) * ERODE, -drop)
                soil -= amount
            # Chapter 38: the footprint, in the cell the drop was nearest to. It draws nothing from rng and
            # leaves the four lines below as they are, so the heights come out exactly the same.
            near = i + (fx >= 0.5) + (fy >= 0.5) * w
            visits[near] += 1.0
            if amount > 0.0:
                settled[near] += amount
            # amount > 0 deposits, < 0 erodes; shared by the four cells the drop was among.
            h[i] += amount * (1.0 - fx) * (1.0 - fy)
            h[i + 1] += amount * fx * (1.0 - fy)
            h[i + w] += amount * (1.0 - fx) * fy
            h[i + w + 1] += amount * fx * fy
            speed = sqrt(max(speed * speed - drop * GRAVITY, 0.0))
            water *= 1.0 - EVAPORATE
    return [[h[j * w + i] * cell for i in range(w)] for j in range(w)]


# One pass of a 3 x 3 blur, mixed in by `amount`: rounds off the single-cell pits and spikes that soil
# taken from and given to only four cells can leave.
def soften(heights, amount):
    w = len(heights)
    out = []
    for j in range(w):
        up, row, down = heights[max(j - 1, 0)], heights[j], heights[min(j + 1, w - 1)]
        sums = [a + b + c for a, b, c in zip(up, row, down)]
        blurred = [(sums[max(i - 1, 0)] + sums[i] + sums[min(i + 1, w - 1)]) / 9.0 for i in range(w)]
        out.append([v + (bl - v) * amount for v, bl in zip(row, blurred)])
    return out


# A grid made `factor` times smaller: each coarse cell the average of the factor x factor cells it covers.
def shrink(heights, factor):
    n = len(heights) // factor
    out = []
    for j in range(n):
        rows = heights[j * factor:(j + 1) * factor]
        sums = [sum(column) for column in zip(*rows)]
        out.append([sum(sums[i * factor:(i + 1) * factor]) / (factor * factor) for i in range(n)])
    return out


# Erosion from coarse to fine: on a grid 4 times coarser, a raindrop's 64 steps run 4 times as far, so the
# big valleys are carved there first; each pass adds what it changed, enlarged, to the full grid.
def erode_coarse_to_fine(heights, work, rng):
    for factor in (4, 2, 1):
        coarse = shrink(heights, factor) if factor > 1 else heights
        count = work // factor
        eroded = erode(coarse, count, DROPLETS // (factor * factor), rng)
        change = [[e - c for e, c in zip(er, cr)] for er, cr in zip(eroded, coarse)]
        if factor > 1:
            padded = [[row[0]] * 2 + row + [row[-1]] * 2 for row in change]
            change = enlarge([padded[0]] * 2 + padded + [padded[-1]] * 2, factor, work)
        heights = [[h + c for h, c in zip(hr, cr)] for hr, cr in zip(heights, change)]
    return soften(heights, 0.5)


# --- Step 2b (Chapter 38): what the ground is made of ---------------------------------------------------

# Where the streams are soil: from SOIL_FROM drop steps per drop per cell (`v` in make_materials), fading in to
# full by SOIL_TO. Only the main channels reach them; lower them for more and wider streams of soil.
SOIL_FROM, SOIL_TO = 150.0, 420.0

# Where snow lies: from SNOW_LOW metres up, fading in to full by SNOW_HIGH, on ground gentler than
# SNOW_STEEP_FROM (metres up per metre across), gone by SNOW_STEEP_TO, where it slides off. Change them and
# run again for another snow line.
SNOW_LOW, SNOW_HIGH = 700.0, 820.0
SNOW_STEEP_FROM, SNOW_STEEP_TO = 0.9, 1.3

# The six weights, in the order the two files store them: IslandMaterials0.png holds the first three as red,
# green and blue, IslandMaterials1.png the last three. Weight i is in file i // 3, channel i % 3.
MATERIALS = ("sand", "grass", "soil", "scree", "rock", "snow")

# Rules that keep Island.png byte for byte the same while the map is made beside it:
#   1. recording the footprints (erode) draws nothing from rng;
#   2. erode's four `h[...] += amount * ...` lines are never rewritten (precomputing their weights would
#      change the order of the rounding, and the heights);
#   3. the map is made after the PEAK scale and before step 3, from heights step 3 does not change;
#   4. any noise a map ever needs comes from its own random.Random(SEED + 38), never from rng.


# The mean of the (2r + 1) x (2r + 1) cells around each cell, edges repeated: a running sum along every row,
# then along every column, so the cost does not grow with r.
def box_blur(grid, r):
    n = 2 * r + 1

    def along(rows):
        out = []
        for row in rows:
            running = [0.0, *itertools.accumulate([row[0]] * r + list(row) + [row[-1]] * r)]
            out.append([(b - a) / n for a, b in zip(running, running[n:])])
        return out

    return [list(column) for column in zip(*along([list(column) for column in zip(*along(grid))]))]


# How steep each cell is, as metres up per metre across, from the cells either side of it.
def slope_grid(heights, cell):
    w = len(heights)
    inv = 0.5 / cell
    out = []
    for j in range(w):
        up, row, down = heights[max(j - 1, 0)], heights[j], heights[min(j + 1, w - 1)]
        left, right = row[:1] + row[:-1], row[1:] + row[-1:]
        out.append([math.hypot((r - l) * inv, (d - u) * inv) for l, r, u, d in zip(left, right, up, down)])
    return out


# What each cell is made of: six weights that add up to 1. Painted in layers, each one's smooth mask laid
# over what is already there: grass everywhere, soil where many raindrops ran (the streams), scree below the
# cliffs where they dropped their soil, rock on the steep and bare above the trees, snow on the gentle tops,
# and sand by the sea. Every sea cell is sand: the sea floor at the waterline. Returns the two files' rows,
# 0 to 255 per weight, and each weight's sum over the land cells.
def make_materials(heights, droplets, cell):
    w = len(heights)
    flat = lambda a: [list(a[j * w:(j + 1) * w]) for j in range(w)]
    per_cell = w * w / droplets   # so the numbers below hold whatever DROPLETS is
    stream = box_blur([[v * per_cell for v in row] for row in flat(footprints["visits"])], 1)
    soil_dropped = box_blur(box_blur([[d * cell * per_cell for d in row] for row in flat(footprints["settled"])], 1), 1)
    slope = slope_grid(heights, cell)
    # How much of the 13 x 13 cells around each cell is cliff, steeper than 0.8.
    cliffs = box_blur([[1.0 if s > 0.8 else 0.0 for s in row] for row in slope], 6)
    rows0, rows1 = [], []
    land = [0.0] * 6
    for hr, sr, vr, dr, nr in zip(heights, slope, stream, soil_dropped, cliffs):
        row0, row1 = bytearray(), bytearray()
        for h, s, v, d, n in zip(hr, sr, vr, dr, nr):
            if h <= 0.0:
                weights = (1.0, 0.0, 0.0, 0.0, 0.0, 0.0)
            else:
                soil = smoothstep(SOIL_FROM, SOIL_TO, v)
                scree = smoothstep(0.04, 0.30, n) * (0.25 + 0.75 * smoothstep(10.0, 70.0, d))
                rock = smoothstep(0.65, 1.05, s)
                rock += (1.0 - rock) * 0.5 * smoothstep(640.0, 800.0, h)
                snow = smoothstep(SNOW_LOW, SNOW_HIGH, h) * (1.0 - smoothstep(SNOW_STEEP_FROM, SNOW_STEEP_TO, s))
                sand = (1.0 - smoothstep(2.5, 9.0, h)) * (1.0 - smoothstep(0.12, 0.30, s))
                # Grass first, then each layer over what is there: what it covers keeps (1 - its mask).
                weights = [0.0, 1.0, 0.0, 0.0, 0.0, 0.0]
                for index, mask in ((2, soil), (3, scree), (4, rock), (5, snow), (0, sand)):
                    weights = [weight * (1.0 - mask) for weight in weights]
                    weights[index] = mask
                land = [total + weight for total, weight in zip(land, weights)]
            stored = [int(weight * 255.0 + 0.5) for weight in weights]
            row0 += bytes(stored[0:3])
            row1 += bytes(stored[3:6])
        rows0.append(bytes(row0))
        rows1.append(bytes(row1))
    return rows0, rows1, land


def write_png_rgb(path, rows, size, notes):
    raw = b"".join(b"\0" + row for row in rows)   # filter type 0: every row as it is
    with open(path, "wb") as png:
        png.write(b"\x89PNG\r\n\x1a\n")
        png.write(png_chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0)))   # 8-bit RGB
        for key, value in notes:
            png.write(png_chunk(b"tEXt", key.encode("latin-1") + b"\0" + value.encode("latin-1")))
        png.write(png_chunk(b"IDAT", zlib.compress(raw, 9)))
        png.write(png_chunk(b"IEND", b""))


def sha256(path):
    with open(path, "rb") as file:
        return hashlib.sha256(file.read()).hexdigest()


# --- Steps 3 and 4: enlarge, add detail, write -----------------------------------------------------------

def png_chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)


def write_png(path, rows, size, notes):
    raw = bytearray()
    for row in rows:
        raw.append(0)                               # filter type 0: the row as it is
        values = array.array("H", row)
        if values.itemsize == 2 and array.array("H", [1]).tobytes() == b"\x01\x00":
            values.byteswap()                       # PNG stores 16-bit samples most significant byte first
        raw.extend(values.tobytes())
    with open(path, "wb") as png:
        png.write(b"\x89PNG\r\n\x1a\n")
        png.write(png_chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 16, 0, 0, 0, 0)))   # 16-bit gray
        for key, value in notes:
            png.write(png_chunk(b"tEXt", key.encode("latin-1") + b"\0" + value.encode("latin-1")))
        png.write(png_chunk(b"IDAT", zlib.compress(bytes(raw), 9)))
        png.write(png_chunk(b"IEND", b""))


def main():
    global SIZE, TEXEL, WORK, DROPLETS
    parser = argparse.ArgumentParser(description="Writes Chapter 36's heightmap and Chapter 38's material map.")
    parser.add_argument("--quick", action="store_true", help="a 1024 x 1024 preview and 256 x 256 maps, *Quick.png")
    args = parser.parse_args()
    output = "Island/Island.png"
    if args.quick:
        SIZE, TEXEL, WORK, DROPLETS, output = 1024, TEXEL * 4, 256, DROPLETS // 16, "Island/IslandQuick.png"
    rng = random.Random(SEED)
    start = time.time()

    def report(step):
        print(f"{step:<40} {time.time() - start:7.1f} s", flush=True)

    heights = make_shape(rng, WORK)
    report(f"1. shape, {WORK} x {WORK}")
    heights = erode_coarse_to_fine(heights, WORK, rng)
    report(f"2. erosion, {DROPLETS} droplets on the finest grid")

    # The highest point scaled to PEAK; the sea floor left as it is.
    highest = max(max(row) for row in heights)
    scale = PEAK / highest
    heights = [[v * scale if v > 0.0 else v for v in row] for row in heights]

    # Step 2b (Chapter 38): the material map, on the work grid, from these heights and the footprints.
    cell = SIZE * TEXEL / WORK
    rows0, rows1, land = make_materials(heights, DROPLETS, cell)
    suffix = "Quick" if args.quick else ""
    folder = os.path.dirname(output)
    os.makedirs(folder, exist_ok=True)
    material_files = []
    for layer, rows in enumerate((rows0, rows1)):
        path = os.path.join(folder, f"IslandMaterials{layer}{suffix}.png")
        names = MATERIALS[3 * layer:3 * layer + 3]
        write_png_rgb(path, rows, WORK, [("Software", "PillowFort Assets/Terrain/make_island.py"),
                                         ("Channels", f"R {names[0]}, G {names[1]}, B {names[2]}"),
                                         ("Seed", str(SEED)), ("CellMetres", f"{cell:g}")])
        material_files.append(path)
    land_cells = sum(1 for row in heights for v in row if v > 0.0)
    shares = ", ".join(f"{name} {100.0 * total / land_cells:.2f} %" for name, total in zip(MATERIALS, land))
    snow_km2 = land[5] * cell * cell / 1e6
    del rows0, rows1, land
    footprints.clear()
    report("2b. material map")

    # Step 3. Two extra samples at each edge for the curve's neighbours, copies of the edge.
    factor = SIZE // WORK
    padded = [[row[0]] * 2 + row + [row[-1]] * 2 for row in heights]
    padded = [padded[0]] * 2 + padded + [padded[-1]] * 2
    detail = [[0.0] * SIZE for _ in range(SIZE)]
    for spacing, metres in ((8, 2.4), (4, 1.2), (2, 0.6)):   # 64, 32, 16 m across
        noise = value_noise(rng, SIZE, spacing)
        detail = [[d + metres * v for d, v in zip(dr, nr)] for dr, nr in zip(detail, noise)]
    report("3a. detail noise")
    big = enlarge(padded, factor, SIZE)
    report(f"3b. enlarged to {SIZE} x {SIZE}")

    # Step 4. Detail only on land, fading in over the first 20 m above the sea.
    span = HEIGHT_MAX - HEIGHT_MIN
    rows = []
    for row, extra in zip(big, detail):
        out = []
        for v, e in zip(row, extra):
            v += e * min(max(v / 20.0, 0.0), 1.0)
            out.append(min(max(int((v - HEIGHT_MIN) / span * 65535.0 + 0.5), 0), 65535))
        rows.append(out)
    lowest = min(min(r) for r in rows) / 65535.0 * span + HEIGHT_MIN
    top = max(max(r) for r in rows) / 65535.0 * span + HEIGHT_MIN
    notes = [("Software", "PillowFort Assets/Terrain/make_island.py"),
             ("HeightMin", f"{HEIGHT_MIN:g}"), ("HeightMax", f"{HEIGHT_MAX:g}"), ("TexelMetres", f"{TEXEL:g}"),
             ("Seed", str(SEED)), ("Droplets", str(DROPLETS))]
    os.makedirs(os.path.dirname(output), exist_ok=True)
    write_png(output, rows, SIZE, notes)
    report(f"4. written, {output}")
    print(f"size {SIZE} x {SIZE} at {TEXEL:g} m ({SIZE * TEXEL:,.0f} m), seed {SEED}, work grid {WORK}, "
          f"{DROPLETS} droplets; heights {lowest:.1f} to {top:.1f} m, stored {HEIGHT_MIN:g} to {HEIGHT_MAX:g} m")
    # Chapter 38: what the land is made of, the snow's area, and the three files' fingerprints. Another Python
    # or C library makes a different set (Chapter 36 section 7): compare the shares, not the hashes.
    print(f"land: {shares}")
    print(f"snow {snow_km2:.3f} km2")
    for path in [output] + material_files:
        print(f"sha256 {sha256(path)}  {path}")


if __name__ == "__main__":
    main()
