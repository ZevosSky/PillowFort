"""Chapter 40, Forests to the Horizon: authored figures.

@author Gary Yang
@brief Figures for 40-Forests-To-The-Horizon.md
@copyright (C) Gary 2026
"""
from pathlib import Path
import math
import re

from figure_kit import *

CHAPTER = Path(__file__).resolve().parents[2] / "40-Forests-To-The-Horizon.md"


def chapter_numbers():
    """The bake grid and the handover distances, as the chapter states them."""
    text = " ".join(CHAPTER.read_text(encoding="utf-8").split())   # one line, so wrapped sentences match
    elevations = [int(v) for v in re.findall(r"-?\d+", re.search(r"The elevations are ([-\d, and]+) degrees", text).group(1))]
    assert "from eight azimuths and seven elevations" in text
    enter, exit_ = map(float, re.search(r"The enter distance is (\d+) m and the exit distance is (\d+) m", text).groups())
    pool = float(re.search(r"which reaches at least (\d+) m from the camera", text).group(1))
    reach = float(re.search(r"out to its (\d+) m `TREE_REACH`", text).group(1))
    near, far = map(int, re.search(r"85 degree row are about (\d+) degrees apart, on the 10 degree row about (\d+)",
                                   text).groups())
    return elevations, 8, enter, exit_, pool, reach, near, far


def neighbour_angle(elevation, azimuth_step):
    """The angle between two baked directions on one row, azimuth_step apart: the great circle, not the row."""
    e, a = math.radians(elevation), math.radians(azimuth_step)
    return math.degrees(math.acos(math.sin(e) ** 2 + math.cos(e) ** 2 * math.cos(a)))


def impostor_views_and_handover():
    elevations, azimuths, enter, exit_, pool, reach, near, far = chapter_numbers()
    assert elevations == [-65, -40, -15, 10, 35, 60, 85], elevations
    assert (enter, exit_, pool, reach) == (490, 560, 592, 600)
    step = 360 / azimuths
    spacing = {e: neighbour_angle(e, step) for e in elevations}
    assert round(spacing[85]) == near == 4 and round(spacing[10]) == far == 44, spacing

    f = Figure("impostor-views-and-handover", 880, 600,
               "Above, the 56 baked directions of one species, 8 azimuths 45 degrees apart on each of 7 elevation rows "
               "from -65 to 85 degrees, drawn at their true spacing on the sphere: neighbours on the 85 degree row are "
               "about 4 degrees apart, on the 10 degree row about 44. Below, the handover by distance: a mesh tree "
               "stays a mesh until 560 m, an impostor becomes a mesh only inside 490 m, between the two a tree keeps "
               "last frame's owner, and the near pool reaches at least 592 m in every direction, inside its 600 m "
               "TREE_REACH.",
               kind="computed plot", source="40-Forests-To-The-Horizon.md, section 2 (Checkpoint 4: they stand "
                                            "still)",
               parameters={"azimuths": azimuths, "elevations": elevations, "meshEnterMetres": enter,
                           "meshExitMetres": exit_, "poolReachMetres": pool, "treeReachMetres": reach,
                           "neighbourDegrees": {str(e): round(spacing[e], 1) for e in elevations}})

    # The sphere, unrolled so that each row keeps its true length: a row at elevation e is cos(e) as long as
    # the equator, and its eight views are spread evenly along it (a sinusoidal map).
    cx, cy, half_w, half_h = 300, 214, 250, 128
    f.text(24, 28, "the baked directions, seen as the sphere they sample; each row drawn at its true length", 13.5,
           "italic", GRAY)

    def at(azimuth, elevation):
        return cx + azimuth / 180 * half_w * math.cos(math.radians(elevation)), cy - elevation / 90 * half_h

    rim = [at(-180, e) for e in range(-90, 91, 3)] + [at(180, e) for e in range(90, -91, -3)]
    f.polygon(rim, FILL, LINE, 1.2)
    for e in elevations:
        f.line([at(-180, e), at(180, e)], HAIR, 1.2)
    for k in range(azimuths):
        for e in elevations:
            x, y = at(-180 + k * step, e)
            f.circle(x, y, 4, GOLD_SOFT, GOLD, 1.3)
    # Azimuth wraps: past the last view on a row comes the first one again.
    wx, wy = at(180, 10)
    f.circle(wx, wy, 4, WHITE, GOLD, 1.3)
    f.text(wx - 10, wy + 18, "the first view again", 13, "italic", GRAY, "end")

    label_x = cx + half_w + 36
    head_y = cy - 85 / 90 * half_h - 30
    f.text(label_x + 34, head_y, "row", 13.5, "bold", GRAY, "end")
    f.text(label_x + 50, head_y, "its neighbours are", 13.5, "bold", GRAY)
    for e in elevations:
        y = cy - e / 90 * half_h
        f.text(label_x + 34, y, f"{e}°", 15, "bold", anchor="end")
        f.text(label_x + 50, y, f"about {round(spacing[e])}° apart", 15, fill=GOLD_TEXT if e in (85, 10) else INK)
    f.text(24, cy + half_h + 26, "8 views on every row, 45° apart in azimuth; beyond −65° and 85° the row clamps",
           13.5, "italic", GRAY)

    # The handover along the distance from the camera to the tree's framing centre, from 400 m out.
    top = cy + half_h + 104
    f.line([(24, top - 50), (856, top - 50)], HAIR, 1.2)
    f.text(24, top - 24, "each bar: where a tree keeps that owner; each arrow: where it changes", 13.5, "italic", GRAY)
    x0, x1, d0, d1 = 150, 850, 400.0, 630.0

    def dx(metres):
        return x0 + (x1 - x0) * (metres - d0) / (d1 - d0)

    mesh_y, impostor_y, axis_y = top + 34, top + 92, top + 140
    f.rect(dx(enter), mesh_y - 22, dx(exit_) - dx(enter), impostor_y - mesh_y + 44, TEAL_FILL, "none", radius=4)
    f.text((dx(enter) + dx(exit_)) / 2, top + 2, "keeps last frame’s owner", 13.5, "bold", TEAL, "middle")

    f.text(x0 - 22, mesh_y, "mesh", 15, "bold", BLUE, "end")
    f.text(x0 - 22, impostor_y, "impostor", 15, "bold", GOLD_TEXT, "end")
    f.rect(x0, mesh_y - 7, dx(exit_) - x0, 14, BLUE_FILL, BLUE, 1.4, 4)
    f.rect(dx(enter), impostor_y - 7, x1 - dx(enter), 14, GOLD_FILL, GOLD, 1.4, 4)
    f.arrow([(dx(exit_), mesh_y + 8), (dx(exit_), impostor_y - 9)], BLUE, 1.8)
    f.text(dx(exit_) + 10, (mesh_y + impostor_y) / 2, "past 560 m: impostor", 14, fill=BLUE)
    f.arrow([(dx(enter), impostor_y - 8), (dx(enter), mesh_y + 9)], GOLD, 1.8)
    f.text(dx(enter) - 10, (mesh_y + impostor_y) / 2, "inside 490 m: mesh", 14, fill=GOLD_TEXT, anchor="end")

    # The axis, broken at its start: everything nearer than 400 m is a mesh's.
    f.line([(x0 + 10, axis_y), (x1, axis_y)], INK, 1.6)
    f.line([(x0 - 4, axis_y + 6), (x0 + 2, axis_y - 6)], INK, 1.6)
    f.line([(x0 + 4, axis_y + 6), (x0 + 10, axis_y - 6)], INK, 1.6)
    for metres in (enter, exit_):
        f.line([(dx(metres), axis_y - 6), (dx(metres), axis_y + 6)], INK, 1.6)
        f.text(dx(metres), axis_y + 20, f"{metres:.0f} m", 14, "bold", anchor="middle")
    for metres, below in ((pool, True), (reach, False)):
        f.line([(dx(metres), axis_y - 6), (dx(metres), axis_y + 6)], TEAL, 1.6)
    f.text(dx(reach), axis_y - 18, "600", 13, fill=TEAL, anchor="middle")

    f.text((x0 + x1) / 2, axis_y + 44, "distance from the camera to the tree’s framing centre", 13.5, "italic", GRAY,
           "middle")
    pool_y = axis_y + 82
    f.rect(x0, pool_y - 6, dx(pool) - x0, 12, TEAL_FILL, TEAL, 1.3, 4)
    f.line([(dx(pool), axis_y + 6), (dx(pool), pool_y - 6)], TEAL, 1.2, "3 3")
    f.text(dx(pool), axis_y + 20, "592 m", 14, "bold", TEAL, "middle")
    f.text(x0 - 22, pool_y, "near pool", 15, "bold", TEAL, "end")
    f.text(x0 + 12, pool_y + 22, "reaches at least 592 m from the camera in every direction, inside its 600 m TREE_REACH", 13.5, "italic", GRAY)
    f.height = round(pool_y + 46)
    return f


def trees_of_a_square(x0, z0, size):
    """The trees of the island in a square, and which of the five each is, by dice and by the rule: Terrain.cpp's TreeInCell, ForestDensity and
    SpeciesInCell, line for line and in the same 32-bit numbers. Also the heights of the square, one for every 8 m."""
    f, u = np.float32, np.uint32
    texels = np.asarray(Image.open(ISLAND)).astype(np.uint16)

    def pcg_hash(v):
        s = v * u(747796405) + u(2891336453)
        w = ((s >> ((s >> u(28)) + u(4))) ^ s) * u(277803737)
        return (w >> u(22)) ^ w

    def random_float(state):
        state = pcg_hash(state)
        return state, (state >> u(8)).astype(f) * f(1 / 16777216)

    def bits(i):
        return np.asarray(i).astype(np.int64).astype(u)

    def smoothstep(a, b, x):
        t = np.clip((x - f(a)) / (f(b) - f(a)), f(0), f(1))
        return t * t * (f(3) - f(2) * t)

    def mix(a, b, t):
        return a * (f(1) - t) + b * t

    def value_noise(x, y):
        cx, cy = np.floor(x), np.floor(y)
        fx, fy = x - cx, y - cy
        ux, uy = fx * fx * (f(3) - f(2) * fx), fy * fy * (f(3) - f(2) * fy)
        at = lambda i, j: random_float(bits(cx + i) * u(7919) ^ pcg_hash(bits(cy + j)))[1]
        return mix(mix(at(0, 0), at(1, 0), ux), mix(at(0, 1), at(1, 1), ux), uy)

    def texel_of(x, z):
        return [np.floor(((v + f(origin)) / f(32768) + f(0.5)) * f(4096)).astype(np.int64) for v, origin in ((x, 7300), (z, 400))]

    def texel_height(i, j):
        return f(-200) + texels[np.clip(j, 0, 4095), np.clip(i, 0, 4095)].astype(f) / f(65535) * f(1200)

    def forest_density(x, z):
        i, j = texel_of(x, z)
        h = texel_height(i, j)
        dx = (texel_height(i + 2, j) - texel_height(i - 2, j)) / f(32)
        dz = (texel_height(i, j + 2) - texel_height(i, j - 2)) / f(32)
        noise = f(0.6) * value_noise(x / f(500), z / f(500)) \
            + f(0.4) * value_noise((f(0.8) * x - f(0.6) * z) / f(190), (f(0.6) * x + f(0.8) * z) / f(190))
        return smoothstep(4, 20, h) * (f(1) - smoothstep(600, 760, h)) * (f(1) - smoothstep(0.45, 0.8, np.sqrt(dx * dx + dz * dz))) \
            * smoothstep(0.38, 0.62, noise)

    def numbers_of(cx, cz, salt, count):
        state, out = bits(cx) * u(2654435761) ^ pcg_hash(bits(cz) + u(salt)), []
        for _ in range(count):
            state, value = random_float(state)
            out.append(value)
        return out

    with np.errstate(over="ignore"):
        cz, cx = (c.ravel() for c in np.meshgrid(np.arange(z0 // 16 - 1, (z0 + size) // 16 + 2), np.arange(x0 // 16 - 1, (x0 + size) // 16 + 2), indexing="ij"))
        a, b, _, _, _, grows = numbers_of(cx, cz, 40503, 6)
        x, z = ((c.astype(f) + f(0.1) + f(0.8) * r) * f(16) for c, r in ((cx, a), (cz, b)))
        density = forest_density(x, z)
        keep = (grows < density) & (x >= x0) & (x < x0 + size) & (z >= z0) & (z < z0 + size)
        cx, cz, x, z, density = (v[keep] for v in (cx, cz, x, z, density))
        height, group, r = texel_height(*texel_of(x, z)), value_noise(x / f(110), z / f(110)), numbers_of(cx, cz, 7, 4)
        cold = r[0] < smoothstep(250, 350, height - f(350) * np.maximum(group - f(0.5), f(0)))
        sand = r[1] < f(1) - smoothstep(10, 25, height)
        light = r[2] < smoothstep(0.15, 0.6, f(1) - density)
        rule = np.select([sand, light & cold, light, cold, r[3] < smoothstep(0.35, 0.6, group)], [4, 4, 2, 1, 3], 0)
        dice = (r[0] * f(5)).astype(int)
    (i0, j0), (i1, j1) = texel_of(f(x0), f(z0)), texel_of(f(x0 + size), f(z0 + size))
    return x, z, dice, rule, texel_height(*np.meshgrid(np.arange(i0, i1 + 2), np.arange(j0, j1 + 2)))


def two_maps_of_one_wood():
    x0, z0, size = 1900, -3400, 2000   # the square "by the sea" of TreeSpeciesTests.cpp
    x, z, dice, rule, heights = trees_of_a_square(x0, z0, size)
    printed = re.search(r"by the sea: OakTree (\d+), PineTree (\d+), BirchTree (\d+), BeechTree (\d+), ScotsPine (\d+)",
                        TREES_PAGE.read_text(encoding="utf-8")).groups()
    assert np.bincount(rule, minlength=5).tolist() == list(map(int, printed)), np.bincount(rule, minlength=5)

    f = Figure("two-maps-of-one-wood", 880, 518,
               "Two maps of the same two kilometres of coast, one dot for each tree, colored by its kind. On the left the five "
               "colors are mixed evenly. On the right they lie in patches, birches line the edges of the woods, and only Scots "
               "pines stand near the beach.",
               kind="computed plot", source="ForestsFiveKindsOfTrees.md, section 7 (Checkpoint 10: a wood with an edge)",
               parameters={"corner": [x0, z0], "metres": size, "trees": int(len(x)),
                           "dice": np.bincount(dice, minlength=5).tolist(), "rule": np.bincount(rule, minlength=5).tolist()})
    from contourpy import contour_generator   # Matplotlib's own

    side, top, scale = 416.0, 46.0, 416.0 / size
    step = 8 * scale
    ground = contour_generator(np.arange(heights.shape[1]) * step, np.arange(heights.shape[0]) * step, heights, fill_type="OuterOffset")
    tenth = lambda v: f"{v:.1f}".removesuffix(".0")   # fine enough for a dot, and half as long
    f.defs.append(f'<clipPath id="square"><rect x="0" y="0" width="{number(side)}" height="{number(side)}"/></clipPath>')
    for left, name, kinds in ((16.0, "by dice", dice), (448.0, "by the rule", rule)):
        f.text(left + 2, 26, name, 15, "bold")
        layers = [f'<rect x="0" y="0" width="{number(side)}" height="{number(side)}" fill="#f7f6f1"/>']
        for low, high, fill in ((-300, 0, "#cfe2f1"), (0, 10, "#ead9a8"), (10, 25, "#f5ecd2")):   # sea; nothing but sand; less and less sand
            d = "".join("M" + "L".join(f"{tenth(px)} {tenth(py)}" for px, py in points[a:b]) + "Z"
                        for points, offsets in zip(*ground.filled(low, high)) for a, b in zip(offsets[:-1], offsets[1:]))
            layers.append(f'<path fill="{fill}" fill-rule="evenodd" d="{d}"/>')
        for kind in (0, 3, 1, 2, 4):
            dots = "".join(f"M{tenth(px)} {tenth(py)}h0" for px, py in zip((x[kinds == kind] - x0) * scale, (z[kinds == kind] - z0) * scale))
            if dots:
                layers.append(f'<path fill="none" stroke="{TREE_COLORS[kind]}" stroke-width="2.7" stroke-linecap="round" d="{dots}"/>')
        f.add(f'<g transform="translate({number(left)} {number(top)})" clip-path="url(#square)">' + "".join(layers) + "</g>")
        f.rect(left, top, side, side, stroke=HAIR)
    at = 18.0
    for kind, word in ((0, "oak"), (3, "beech"), (2, "birch"), (4, "Scots pine"), (1, "old pine")):
        f.circle(at + 5, 488, 5, TREE_COLORS[kind])
        at = f.text(at + 16, 488, word, 14)[2] + 20
    for fill, word in (("#ead9a8", "sand"), ("#f5ecd2", "some sand")):
        f.rect(at + 4, 481, 22, 14, fill, HAIR)
        at = f.text(at + 34, 488, word, 14)[2] + 20
    f.line([(864 - 500 * scale, 488), (864, 488)], INK, 2)
    f.text(864 - 500 * scale - 10, 488, "500 m", 14, anchor="end")
    return f


def whom_a_leaf_asks():
    f = Figure("whom-a-leaf-asks", 880, 320,
               "A leaf from its edge, twice. The sun stands at the upper right, the eye at the lower left. On the left "
               "the place that asks the shadow map has been moved toward the eye. It lies behind the leaf, in its "
               "shadow. On the right it has stayed on the leaf, and the sunlight reaches it.",
               source="ForestsLeavesThatGlow.md, section 12 (Whom do you ask about the shadow?)",
               parameters={"sunDegrees": 38, "movedBy": "one texel of the shadow map, drawn three times too large"})
    sx, sy = unit(38)                 # the way to the sun, on the page
    tx, ty = -sy, sx                  # along the leaf: it stands straight in the sun
    half, thick = 66.0, 5.0           # half the leaf's length, half its thickness

    def panel(left, moved):
        cx, cy = left + 226.0, 152.0

        def at(along, sun):           # a point: so far along the leaf, so far toward the sun
            return cx + along * tx + sun * sx, cy + along * ty + sun * sy

        far = 118.0
        f.polygon([at(-half, 0), at(half, 0), at(half, -far), at(-half, -far)], GRID)
        for along in (-94, -47, 0, 47, 94):          # the sunlight, all from one direction; two rays pass the leaf
            f.arrow([at(along, 96), at(along, 14 if abs(along) < half else -14)], GOLD, 1.7, 10)
        f.polygon([at(-half, -thick), at(half, -thick), at(half, 0), at(-half, 0)], GREEN)
        f.polygon([at(-half, 0), at(half, 0), at(half, thick), at(-half, thick)], GOLD_SOFT)

        eye = at(24, -150)
        f.line([eye, at(24, -thick)], GRAY, 1.2, dash="5 5")
        f.circle(*eye, 9, WHITE, INK, 1.8)
        f.circle(*eye, 3.4, INK)
        f.text(eye[0] - 16, eye[1] + 2, "you", 14.5, anchor="end")
        sunny = at(0, 108)
        f.text(sunny[0] + 2, sunny[1] - 6, "from the sun", 14.5, fill=GOLD_TEXT)
        end = at(-half, 0)
        f.text(end[0] - 10, end[1] + 2, "the leaf", 14.5, anchor="end", fill=GREEN)
        dark = at(-30, -84)
        f.text(dark[0], dark[1], "its shadow", 14, "italic", GRAY, anchor="middle")

        if moved:
            p, q = at(24, -thick), at(24, -38)
            f.arrow([p, at(24, -29)], RED, 2.4, 9)
            f.circle(*q, 6.5, WHITE, RED, 3)
            f.line([(q[0] + 8, q[1] + 6), (left + 268, 246)], RED, 1.2)
            f.lines(left + 274, 246, ["moved toward you", "by one texel"], 14, fill=RED)
        else:
            q = at(24, 0)
            f.circle(*q, 6.5, WHITE, TEAL, 3)
            f.line([(q[0] + 5, q[1] + 9), (left + 268, 244)], TEAL, 1.2)
            f.text(left + 274, 247, "not moved", 14, fill=TEAL)

    panel(0, True)
    panel(440, False)
    f.line([(440, 24), (440, 296)], HAIR, 1.2)
    f.text(220, 298, "The map says: in shadow.", 15, "bold", RED, anchor="middle")
    f.text(660, 298, "The map says: lit.", 15, "bold", TEAL, anchor="middle")
    return f


def whose_samples():
    f = Figure("whose-samples", 880, 268,
               "A pixel with four samples, twice. On the left two trees take the same two samples, and two are left for "
               "the ground behind them. On the right each tree has begun at another sample. Together they cover three, "
               "and one is left.",
               source="ForestsTheSkyThroughACrown.md, section 18 (Whose samples?)",
               parameters={"samples": 4, "share": 0.5})
    spots = [(0.375, 0.125), (0.875, 0.375), (0.125, 0.625), (0.625, 0.875)]   # Vulkan's standard places for four samples
    side, top = 104, 58
    front, back = GREEN, GOLD

    def pixel(x, owner):              # owner: for each sample the color of the tree that covers it, or None
        f.rect(x, top, side, side, FILL, LINE, 1.5)
        for i, (u, v) in enumerate(spots):
            px, py = x + 12 + u * (side - 24), top + 12 + v * (side - 24)
            f.circle(px, py, 9, owner[i] or WHITE, owner[i] or GRAY, 2)

    def panel(left, second, below, color):
        first = [front, front, None, None]
        for x, title in ((22, "in front"), (168, "behind it"), (314, "together")):
            f.text(left + x + side / 2, top - 16, title, 14.5, anchor="middle")
        pixel(left + 22, first)
        f.text(left + 147, top + side / 2 + 6, "+", 20, anchor="middle")
        pixel(left + 168, second)
        f.text(left + 293, top + side / 2 + 6, "=", 20, anchor="middle")
        pixel(left + 314, [a or b for a, b in zip(first, second)])
        f.lines(left + 220, top + side + 36, below, 15, "bold", color, anchor="middle")

    panel(0, [back, back, None, None], ["The same two samples:", "half of the ground shows."], RED)
    panel(440, [None, back, back, None], ["Each tree begins somewhere else:", "a quarter of the ground shows."], TEAL)
    f.line([(440, 24), (440, 244)], HAIR, 1.2)
    return f


FIGURES = [impostor_views_and_handover, two_maps_of_one_wood, whom_a_leaf_asks, whose_samples]
