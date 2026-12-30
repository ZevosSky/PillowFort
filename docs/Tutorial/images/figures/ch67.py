"""Chapter 67, Where the Water Runs: authored figures.

@author Gary Yang
@brief Figures for 67-Where-The-Water-Runs.md
@copyright (C) Gary 2026
"""
from heapq import heappop, heappush

from figure_kit import *

# The page's small land, row by row: heights in metres, and 0 is the sea. Next to it what the page says about it.
LAND = [[5, 1, 2, 4, 9],
        [7, 8, 9, 6, 3],
        [0, 0, 0, 0, 0]]
WATER = {5: 5, 1: 4, 2: 4, 4: 4, 7: 7, 8: 8, 9: 9, 6: 6, 3: 3}   # how high the sea stands when it reaches them
TURNS = [3, 4, 2, 1, 5, 6, 7, 8, 9, 9]                          # the heights of the ten squares, in the flood's order
ROW = [0, 6, 3, 8, 5]                                           # the page's row, and behind it rock


def flood(rows):
    """waterFlow's first walk (Source/PillowFort/Demos/Horizon/WaterFlow.cpp) for a land that is written down as rows."""
    high, wide = len(rows), len(rows[0])
    level, to, order, waiting = {}, {}, [], []
    for z in range(high):
        for x in range(wide):
            if rows[z][x] <= 0:
                level[x, z], to[x, z] = 0, (x, z)
                order.append((x, z))
    turn = 0
    while turn < high * wide:
        if turn == len(order):
            order.append(heappop(waiting)[2])
        x, z = order[turn]
        steepest = 0
        for dz, dx in ((0, -1), (0, 1), (-1, 0), (1, 0), (-1, -1), (-1, 1), (1, -1), (1, 1)):
            there = (x + dx, z + dz)
            if not (0 <= there[0] < wide and 0 <= there[1] < high):
                continue
            if there not in level:
                level[there] = max(rows[there[1]][there[0]], level[x, z])
                to[there] = (x, z)
                heappush(waiting, (level[there], there[1] * wide + there[0], there))
            slope = (level[x, z] - level[there]) / math.hypot(dx, dz)
            if slope > steepest:
                steepest, to[x, z] = slope, there
        turn += 1
    return level, to, order


CELL, EDGE = 84, 20


def tint(height):
    """Low ground is green, high ground is sand-coloured."""
    share = min(height / 9, 1)
    low, high = (0xCF, 0xE6, 0xCF), (0xF6, 0xDD, 0xAE)
    return "#" + "".join(f"{round(a + (b - a) * share):02x}" for a, b in zip(low, high))


def land_cells(f, water=None):
    """The squares of the small land. With `water`, a square that lies under water is blue."""
    for z, row in enumerate(LAND):
        for x, height in enumerate(row):
            left, top = EDGE + x * CELL, EDGE + z * CELL
            wet = height > 0 and water and water[x, z] > height
            f.rect(left, top, CELL, CELL, BLUE if height == 0 else BLUE_FILL if wet else tint(height), WHITE, 2)
            if height == 0:
                f.text(left + CELL / 2, top + CELL / 2, "sea", 16, "italic", WHITE, "middle")


def a_small_land():
    f = Figure("a-small-land", 5 * CELL + 2 * EDGE, 3 * CELL + 2 * EDGE,
               "A land of ten squares seen from above, five in a row, and below them five squares of sea. The heights in "
               "metres are, from left to right, 5, 1, 2, 4 and 9 in the upper row, and 7, 8, 9, 6 and 3 in the row beside the sea.",
               source="67-Where-The-Water-Runs.md, section 2 (A flood from the sea)", parameters={"metres": LAND})
    land_cells(f)
    for z, row in enumerate(LAND):
        for x, height in enumerate(row):
            if height:
                f.text(EDGE + (x + 0.5) * CELL, EDGE + (z + 0.5) * CELL, str(height), 26, "bold", anchor="middle")
    return f


def a_small_land_after_the_flood():
    level, to, order = flood(LAND)
    dry = [p for p in order if LAND[p[1]][p[0]] > 0]
    assert [LAND[z][x] for x, z in dry] == TURNS and order[5:] == dry
    assert all(level[x, z] == WATER[LAND[z][x]] for x, z in dry)

    f = Figure("a-small-land-after-the-flood", 5 * CELL + 2 * EDGE, 3 * CELL + 2 * EDGE + 34,
               "The small land once more, with the order in which the sea reaches its squares, how high it stands then, and an "
               "arrow to the square that takes the rain. First comes the 3, at 3 metres. Then the 4, the 2 and the 1, all three at "
               "4 metres, then 5, 6, 7 and 8, and last the two 9s. The arrows lead from the 5 through 1, 2 and 4 to the 3, and from "
               "there into the sea. The other squares beside the sea lead straight into it, and the upper 9 into the 3.",
               source="67-Where-The-Water-Runs.md, section 2 (the answer to the small land)",
               parameters={"metres": LAND, "order": TURNS, "water": [level[p] for p in dry]})
    land_cells(f, level)
    for turn, (x, z) in enumerate(dry, 1):
        left, top = EDGE + x * CELL, EDGE + z * CELL
        f.circle(left + CELL - 17, top + 17, 11.5, WHITE, GRAY, 1.2)
        f.text(left + CELL - 17, top + 17, str(turn), 13, "bold", anchor="middle")
        f.text(left + CELL / 2, top + 36, str(LAND[z][x]), 24, "bold", anchor="middle")
        f.text(left + CELL / 2, top + 57, f"water {level[x, z]}", 13, "bold" if level[x, z] > LAND[z][x] else "regular", BLUE, "middle")
    for x, z in dry:   # an arrow lies on the border that the water crosses
        dx, dz = to[x, z][0] - x, to[x, z][1] - z
        middle = (EDGE + (x + 0.5 + dx / 2) * CELL, EDGE + (z + 0.5 + dz / 2) * CELL)
        reach = 14 / math.hypot(dx, dz)
        f.arrow([(middle[0] - dx * reach, middle[1] - dz * reach), (middle[0] + dx * reach, middle[1] + dz * reach)], INK, 3, 12)
    y = EDGE + 3 * CELL + 20
    f.circle(EDGE + 12, y, 11.5, WHITE, GRAY, 1.2)
    f.text(EDGE + 12, y, "1", 13, "bold", anchor="middle")
    f.text(EDGE + 32, y, "its turn", 13.5, fill=GRAY)
    f.arrow([(EDGE + 118, y), (EDGE + 148, y)], INK, 3, 12)
    f.text(EDGE + 158, y, "who takes its water", 13.5, fill=GRAY)
    return f


def two_hollows_in_a_row():
    level, _, _ = flood([[20] * 6, ROW + [20], [20] * 6])
    water = [level[x, 1] for x in range(5)]
    assert water == [0, 6, 6, 8, 8] and [w - g for w, g in zip(water, ROW)] == [0, 0, 3, 0, 3]

    step, base, scale, left = 70, 214, 17, 24
    f = Figure("two-hollows-in-a-row", 6 * step + 2 * left, 262,
               "The row of squares from the side: the sea, then ground of 6, 3, 8 and 5 metres, and then rock. Water stands on the "
               "square of 3 metres up to 6 metres, and on the square of 5 metres up to 8 metres, 3 metres deep in both. Arrows show it "
               "running over the 8 into the first hollow, and over the 6 into the sea.",
               source="67-Where-The-Water-Runs.md, section 1 (A line that ends too early)", parameters={"ground": ROW, "water": water})
    f.rect(left, base, step, 14, BLUE)   # the sea, whose surface is height 0
    f.text(left + step / 2, base + 32, "sea", 15, "italic", BLUE, "middle")
    for x in range(1, 6):
        ground = ROW[x] if x < 5 else 11.2
        x0, top = left + x * step, base - ground * scale
        f.rect(x0, top, step, base + 14 - top, tint(ground) if x < 5 else HAIR, WHITE, 2)
        f.text(x0 + step / 2, base + 32, f"{ground} m" if x < 5 else "rock", 15, "bold", anchor="middle")
        if x < 5 and water[x] > ground:
            f.rect(x0, base - water[x] * scale, step, (water[x] - ground) * scale, BLUE_FILL)
            f.line([(x0, base - water[x] * scale), (x0 + step, base - water[x] * scale)], BLUE, 2.4)
            f.text(x0 + step / 2, base - (water[x] + ground) / 2 * scale, "3 m deep", 13, fill=BLUE, anchor="middle")
    for x in (1, 3):   # over the rim, and down on its other side
        rim = base - ROW[x] * scale
        f.arrow([(left + (x + 1) * step - 8, rim - 10), (left + x * step + 2, rim - 10), (left + x * step - 13, rim + 22)], BLUE, 2.6, 11)
    return f


FIGURES = [two_hollows_in_a_row, a_small_land, a_small_land_after_the_flood]
