# Assets/Scenes/make_scots_pine.py
# Writes a Scots pine into Horizon/Plants/: ScotsPine.usda, and the picture of its bark,
# Textures/scotspinebark.png. Run from Assets/Scenes/, beside make_horizon_plants.py, whose tools it uses:
#     python make_scots_pine.py [--normals] [--no-pictures] [--bare]
# Plain Python 3, standard library only. Not part of the build: what it writes is committed. It takes about half a
# minute, nearly all of it for the bark; --no-pictures leaves the picture as it is, and --bare the needles away.
#
# What makes a Scots pine is its outline: a long bare trunk, and on top a flat crown in separate clouds, with sky
# between them. So this tree is planned from its clouds inwards. A table (BOUGHS) says where they hang; a crooked
# bough grows from the trunk to each; twigs grow from the bough up to the cloud's roof, and carry the needles. The
# needles are Textures/pine.png, EZ-Tree's (see make_horizon_plants.py), as the other pine's are, with a bluer tint.
#
# And it is its bark: thick grey plates on the lowest third of the trunk, thin orange skin above and on all boughs.
# Both are in one picture, the plates below, the skin on top; bark_heights says how it lies on the tree.
#
# --normals also writes the bark's relief as a normal map, Textures/scotspinebark-normal.png (green points up the
# picture), from the heights that the picture is painted from. The tree does not use it. On the lowest part of the
# trunk the picture is 0.66 m wide and 5.8 m high (PICTURE), and the deepest crack is 24 mm deep (DEEP).
#
# The file keeps the plant-space contract of Chapter 39, section 2, as the other plants do; `check` looks.

import math
import os
import random
import sys
from array import array
from itertools import accumulate

import make_horizon_plants as plants
from make_horizon_plants import (BARE, BARK_H, BARK_HIGH, BARK_W, BARK_WIDE, GOLDEN, NO_PICTURES, OUT, UP, Cells,
                                 Frame, Mesh, Skeleton, add, bark, card, cone, cross, crown_box, dot, ellipsoid,
                                 grown_wood, mix, noise, normalize, ramp, relief, scale, sha256, sub, write,
                                 write_bark, write_png)

NORMALS = "--normals" in sys.argv[1:]

# --- The plan of the tree (metres; degrees round the trunk, seen from above) ------------------------------------------

HEIGHT = 15.0
STEP, SECTIONS = 0.8, 16   # the trunk: from one section to the next, and how many

# Where the trunk's middle is, by height: (height, x, z). It leaves the ground straight up.
TRUNK = [(0.0, 0.0, 0.0), (2.4, 0.03, -0.02), (4.8, 0.17, 0.02), (7.2, 0.27, 0.16), (9.6, 0.12, 0.30),
         (11.6, -0.20, 0.24), (13.2, -0.42, 0.10)]

# A bough: how high it leaves the trunk; in which direction, how far out and how high its cloud hangs, and the cloud's
# radius; how many smaller clouds hang beside that; and whether a tuft sits half-way.
BOUGHS = [(8.2, 205, 2.7, 9.5, 0.85, 1, 0), (8.7, 335, 3.4, 10.3, 1.05, 2, 0), (9.3, 88, 3.5, 10.8, 1.10, 2, 1),
          (9.8, 262, 3.3, 11.3, 1.00, 1, 1), (10.3, 22, 3.3, 12.0, 1.15, 2, 1), (10.6, 150, 3.2, 12.2, 1.20, 2, 1),
          (10.9, 300, 2.9, 12.7, 1.15, 2, 1), (11.2, 205, 2.7, 13.1, 1.10, 1, 1), (11.5, 62, 2.2, 13.2, 1.20, 2, 0),
          (11.8, 345, 1.2, 13.9, 1.05, 1, 0), (12.1, 125, 1.1, 14.0, 1.15, 1, 0), (12.4, 235, 1.0, 14.2, 1.05, 1, 0)]

# What is left of dead boughs: height, direction, length, thickness. The last has a few twigs left.
STUBS = [(5.6, 292, 0.10, 0.024), (6.6, 40, 0.16, 0.024), (7.3, 160, 0.34, 0.026), (7.9, 300, 1.30, 0.030)]

ROOM = 0.235               # square metres of a cloud's roof for each twig
CARDS = 7                  # crossed pairs of cards on a twig
SPRIG = (0.42, 0.74)       # how tall a card is
GIRTH, RULE = 0.205, 2.3   # the trunk's radius at a man's height, and Leonardo's rule (see make_horizon_plants.py)

# In the form of the old plants' tables, for the tools that read them. `levels` is empty: this tree grows by the plan.
PINE = dict(name="ScotsPine", seed=1759, evergreen=True, tips=False, root=True, levels=(), proxy="clouds",
            crop=(111 / 1024, 913 / 1024), pictures={"Leaf": "pine.png", "Bark": "scotspinebark.png"},
            # pine.png's needles average (0.118, 0.180, 0.031); times this (0.080, 0.124, 0.048). Far is bluer, as they are
            # from afar: the smaller pictures mix in the bluish texels between the needles.
            tint=(0.68, 0.69, 1.55), colours={"Bark": (0.212, 0.110, 0.059), "Far": (0.061, 0.118, 0.072)},
            wood=dict(foot=(0.05, 0.14, 0.60, 0.05), collar=0.45, collars=len(BOUGHS), rings=(-0.3, 0.0, 0.14, 0.34),
                      crook=[], spokes=[(0, 0.9), (22, 1.0), (52, 0.0), (80, 0.7), (104, 0.6), (132, 0.0), (158, 0.35),
                                        (184, 1.0), (206, 0.9), (236, 0.0), (262, 0.8), (285, 0.7), (312, 0.1),
                                        (336, 0.3)]))
BARK_NAME, LEAF_NAME, FAR_NAME = (PINE["name"] + part for part in ("Bark", "Leaf", "Far"))
plants.BARK_MEANS["scotspinebark.png"] = (0.360, 0.187, 0.100)   # as light as a photograph; a tint brings it to Bark


# --- Growing: lines of wood, and clouds of needles --------------------------------------------------------------------

def toward(angle, up=0.0):
    a = math.radians(angle)
    return (math.cos(a), up, math.sin(a))


def smooth(points, x):
    """The values at x of a smooth line through `points`, each (x, value, ...); level at the first of them."""
    i = max(0, sum(p[0] <= x for p in points[:-1]) - 1)
    a, b, before, after = points[i], points[i + 1], points[max(i - 1, 0)], points[min(i + 2, len(points) - 1)]
    span, t = b[0] - a[0], (x - a[0]) / (b[0] - a[0])
    values = []
    for k in range(1, len(a)):
        rise = (b[k] - before[k]) / (b[0] - before[0]) * span if i else 0.0
        fall = (after[k] - a[k]) / (after[0] - a[0]) * span
        values.append(a[k] + (b[k] - a[k]) * t * t * (3 - 2 * t) + (rise * (1 - t) - fall * t) * t * (1 - t))
    return values


class Wood:
    """A line of wood: its points; how many sides its tube has; the wood that carries it, and where on that it begins
    (2.5: half-way from its third point to its fourth); its thickness, if that does not follow from what hangs on it:
    branches, and cards."""

    def __init__(self, points, sides, parent=None, place=0.0, thick=None):
        self.points, self.sides, self.parent, self.place, self.thick = points, sides, parent, place, thick
        self.level = parent.level + 1 if parent else 0
        self.last = len(points) - 1
        self.branches, self.cards = [], []
        if parent:
            parent.branches.append(self)

    def at(self, place):
        i = min(int(place), self.last - 1)
        return mix(self.points[i], self.points[i + 1], place - i)

    def carries(self, place=-1.0):
        """How many cards hang beyond a place."""
        return len(self.cards) + sum(branch.carries() for branch in self.branches if branch.place > place)


def crooked(a, b, leave, arrive, n, wild, rng):
    """A line from a to b in n pieces. It starts in the direction `leave`, ends in `arrive`, and has a knee at every
    joint, now a small one and now a large one, as the boughs of an old pine do."""
    span = math.dist(a, b)
    c, d = add(a, scale(leave, 0.40 * span)), sub(b, scale(arrive, 0.34 * span))
    points, off = [], (0.0, 0.0, 0.0)
    for i in range(n + 1):
        t = i / n
        p = mix(mix(mix(a, c, t), mix(c, d, t), t), mix(mix(c, d, t), mix(d, b, t), t), t)   # a Bezier curve
        if 0 < i < n:
            knee = (rng.uniform(-1.0, 1.0), rng.uniform(-0.7, 0.7), rng.uniform(-1.0, 1.0))
            off = add(scale(off, 0.35), scale(knee, wild if rng.random() < 0.4 else 0.45 * wild))
            p = add(p, scale(off, min(1.0, 2.0 * i / n, 2.0 * (n - i) / n)))
        points.append(p)
    return points


class Cloud:
    """A flat heap of needles: its middle, its radius, a little longer along its bough than across it; its roof looks
    up, and by `lean` out. `bough`: the number of the bough that it hangs on."""

    def __init__(self, bough, middle, angle, radius, lean, rng):
        self.bough, self.middle, self.radius = bough, middle, radius
        self.thick = (0.12 + 0.30 * radius) * rng.uniform(0.7, 1.4)
        askew = (rng.uniform(-0.1, 0.1), 1.0, rng.uniform(-0.1, 0.1))
        self.up = normalize(add(askew, scale(toward(angle), lean)))
        self.along = normalize(sub(toward(angle), scale(self.up, dot(toward(angle), self.up))))
        self.across = cross(self.up, self.along)
        self.reach = 1.18 * radius, 0.88 * radius
        self.lobes = [(k, rng.uniform(0.0, 2.0 * math.pi), much * rng.uniform(0.5, 1.0))
                      for k, much in ((2, 0.15), (3, 0.17), (5, 0.13))]
        self.hills = [(rng.uniform(-3.0, 3.0), rng.uniform(-3.0, 3.0), rng.uniform(0.0, 2.0 * math.pi))
                      for _ in range(4)]

    def roof(self, share, angle):
        """A place on the roof, `share` of the way from its middle to its edge; and which way is out of the cloud."""
        edge = share * (1.0 + sum(much * math.sin(k * angle + begin) for k, begin, much in self.lobes))
        x, z = edge * math.cos(angle), edge * math.sin(angle)
        flat = add(scale(self.along, x * self.reach[0]), scale(self.across, z * self.reach[1]))
        hill = sum(math.sin(a * x + b * z + c) for a, b, c in self.hills) / 4.0
        high = self.thick * (1.0 - share ** 2.2) + 0.24 * hill
        out = add(scale(normalize(flat), 1.15 * share), scale(self.up, 1.0 - 0.62 * share * share))
        return add(self.middle, add(flat, scale(self.up, high))), normalize(out)

    def normal(self, p, heart, crown):
        """How a needle at p is lit: as on a ball, pressed flat, round the cloud's middle; a little as on its tuft
        alone, and a little as on the crown as a whole."""
        d, n = sub(p, self.middle), (0.0, 0.0, 0.0)
        for axis, reach in ((self.along, self.reach[0]), (self.up, 0.75 * self.radius), (self.across, self.reach[1])):
            n = add(n, scale(axis, dot(d, axis) / reach ** 2))
        around = add(scale(normalize(sub(p, heart)), 0.45), scale(normalize(sub(p, crown)), 0.30))
        return normalize(add(normalize(n), around))


def fill(cloud, woods, rng):
    """Twigs, from the wood that runs through a cloud up to its roof, spread evenly like the seeds of a sunflower; and
    on each a tuft of cards: one that goes on from the twig, the others leaning out all round it, but not down."""
    n = max(2, round(math.pi * cloud.reach[0] * cloud.reach[1] / ROOM))
    start = rng.uniform(0.0, 2.0 * math.pi)
    for i in range(n):
        share = math.sqrt((i + 0.5) / n) * rng.uniform(0.86, 1.18)
        tip, out = cloud.roof(share, start + i * GOLDEN + rng.uniform(-0.3, 0.3))
        tip, best = sub(tip, scale(out, 0.22)), (1e9,)
        for wood in woods:                                  # where it leaves the wood: near, but not too near
            for k in range(9):
                place = wood.last * (0.45 if wood.level == 1 else 0.25)
                place += (wood.last - 0.02 - place) * k / 8.0
                far = math.dist(wood.at(place), sub(tip, scale(out, 0.30)))
                if math.dist(wood.at(place), tip) > 0.22 and far < best[0]:
                    best = far, wood, place
        _, wood, place = best
        twig = Wood([wood.at(place), tip], 3, wood, place)
        frame = Frame().toward(out, math.pi)
        frame = frame.turned(out, rng.uniform(0.0, 2.0 * math.pi))
        heart = sub(tip, scale(out, 0.12))
        deep = 0.24 + 0.55 * cloud.thick * (1.0 - share * share)    # how far down the cards go: more in the middle
        for k in range(CARDS):
            f = frame.turned(out, k * GOLDEN)
            if k:
                f = f.turned(f.side, math.radians(rng.uniform(30.0, 62.0))).toward(UP, 0.15)
                f = f.toward(UP, max(0.0, -0.9 * f.axis[1]))
            base = sub(tip, scale(out, 0.10 + deep * k / CARDS))
            twig.cards.append((base, f, rng.uniform(*SPRIG), cloud, heart))


def trunk_radius(place):
    """The bare trunk's, by its sections."""
    return GIRTH * (1.10 - 0.42 * place / SECTIONS)


def grow_bough(trunk, number, rng):
    """A bough of the table: from the trunk to its cloud; the branches that spread through that; and a branch to each
    smaller cloud beside it, and to a tuft half-way."""
    height, angle, reach, high, radius, lumps, tuft = BOUGHS[number]
    start, out = trunk.at(height / STEP), toward(angle)
    cloud = Cloud(number, add(scale(out, reach), (0.0, high, 0.0)), angle, radius, 0.02 + 0.045 * reach, rng)
    end = add(cloud.middle, add(scale(out, 0.55 * radius), (0.0, 0.05, 0.0)))
    slope = (end[1] - start[1]) / max(0.5, math.hypot(end[0] - start[0], end[2] - start[2]))
    early = ramp(8.0, 12.6, height)                         # low boughs leave flat and rise late, high ones rise first
    leave, arrive = toward(angle, slope * (0.3 + 1.5 * early)), toward(angle, slope * (1.1 - 0.85 * early))
    long = math.dist(start, end)
    line = crooked(start, end, normalize(leave), normalize(arrive), max(5, round(long / 0.5)), 0.042 * long, rng)
    bough = Wood(line, 6, trunk, height / STEP)

    def branch(place, tip, turn, onward, n, wild):
        begin = bough.at(place)
        leave = normalize(add(normalize(sub(tip, begin)), scale(out, onward)))
        return Wood(crooked(begin, tip, leave, normalize(toward(turn, 0.55)), n, wild, rng), 4, bough, place)

    woods, n = [bough], max(2, round(3.0 * radius))
    for k in range(n):                                      # to the left and to the right by turns
        side, share = (-1.0, 1.0)[k % 2], (k + 0.5) / n
        turn = angle + side * (140.0 - 100.0 * share) + rng.uniform(-15.0, 15.0)
        tip = add(cloud.middle, add(scale(toward(turn), 0.70 * radius), (0.0, 0.3 * cloud.thick, 0.0)))
        woods.append(branch((0.50 + 0.40 * share) * bough.last, tip, turn, 0.5, 3, 0.06))
    fill(cloud, woods, rng)
    side = rng.choice((-1.0, 1.0))
    for k in range(lumps):
        side = -side
        small, turn = radius * rng.uniform(0.52, 0.72), angle + 60.0 * side
        middle = add(add(cloud.middle, scale(toward(angle + 90.0 * side), rng.uniform(0.75, 1.05) * radius)),
                     add(scale(out, -rng.uniform(0.35, 1.0) * radius), (0.0, rng.uniform(-0.45, 0.25), 0.0)))
        place = (max(0.25, min(0.75, 1.0 - 1.9 * radius / long)) + 0.05 * k) * bough.last
        wood = branch(place, add(middle, scale(toward(turn), 0.4 * small)), turn, 0.5, 4, 0.08)
        fill(Cloud(number, middle, turn, small, 0.1, rng), [wood], rng)
    if tuft:
        place, turn = rng.uniform(0.28, 0.42) * bough.last, angle + side * rng.uniform(40.0, 80.0)
        middle = add(bough.at(place), scale(normalize(toward(turn, 1.2)), rng.uniform(0.35, 0.5)))
        fill(Cloud(number, middle, turn, 0.26, 0.1, rng), [branch(place, middle, turn, 0.2, 2, 0.04)], rng)


def dead_wood(trunk, height, angle, long, thick, rng):
    """A bough that died: a peg, broken off short, or a bare branch with a few twigs."""
    begin, out = trunk.at(height / STEP), normalize(toward(angle, rng.uniform(-0.25, 0.05)))
    root = add(begin, scale(out, 1.12 * trunk_radius(height / STEP)))       # just outside the bark
    end = add(root, scale(normalize(add(out, tuple(rng.uniform(-0.12, 0.12) for _ in range(3)))), long))
    if long < 1.0:
        Wood([begin, root, mix(root, end, 1.0 - 0.6 * thick / long), end], 4, trunk, height / STEP, thick)
        return
    dead = Wood([begin, *crooked(root, end, out, out, 4, 0.07 * long, rng)], 4, trunk, height / STEP, thick)
    for side, place in ((-1.0, 2.3), (1.0, 3.1), (-1.0, 3.9)):
        way = add(add(scale(cross(out, UP), side), scale(out, 0.7)), (0.0, rng.uniform(-0.2, 0.3), 0.0))
        end = add(dead.at(place), scale(normalize(way), rng.uniform(0.25, 0.55)))
        Wood([dead.at(place), end], 3, dead, place, 0.35 * thick)


# --- From lines to wood -----------------------------------------------------------------------------------------------

def framed(points):
    """A frame at every point of a line; from one to the next it turns no more than it has to."""
    frames, frame = [], Frame()
    for before, after in zip(points[:1] + points, points[1:] + points[-1:]):
        frame = frame.toward(normalize(sub(after, before)), math.pi)
        frames.append(frame)
    return frames


def flatten(wood, everything, skeleton):
    """Writes a line of wood down as the old tools want it, with its radii, and after it all that it carries. It is as
    thick as the needles beyond each place ask for; the trunk and the boughs also grow thinner with their length."""
    sections = []
    for i, (point, frame) in enumerate(zip(wood.points, framed(wood.points))):
        if wood.thick:
            radius = wood.thick * (1.0 - 0.38 * max(0, i - 1) / max(1, wood.last - 2))
        else:
            radius = trunk_radius(i) if wood.level == 0 else GIRTH * (0.84 - 0.16 * i / wood.last)
            radius *= (wood.carries(i) / everything) ** (1.0 / RULE)
        sections.append((point, frame, 0.0 if i == wood.last else radius))
        if radius == 0.0:
            break                                           # it carries nothing from here on: it ends in a point
    skeleton.branches.append((wood.level, sections, wood.sides))
    skeleton.leaves += wood.cards
    for branch in wood.branches:
        if branch.carries() or branch.thick:
            flatten(branch, everything, skeleton)


def grown():
    """The whole tree: all its wood, and every card, so large that the highest card's top is at HEIGHT."""
    rng, skeleton = random.Random(PINE["seed"]), Skeleton()
    line = [(x, STEP * i, z) for i in range(SECTIONS + 1) for x, z in [smooth(TRUNK, STEP * i)]]
    trunk = Wood(line, len(PINE["wood"]["spokes"]))
    for number in range(len(BOUGHS)):
        grow_bough(trunk, number, rng)
    for stub in STUBS:
        dead_wood(trunk, *stub, rng)
    flatten(trunk, trunk.carries(), skeleton)
    s = HEIGHT / max(card_top(base, frame, size) for base, frame, size, *_ in skeleton.leaves)
    skeleton.branches = [(level, [(scale(p, s), f, r) for p, f, r in sections], sides)
                         for level, sections, sides in skeleton.branches]
    for cloud in {leaf[3] for leaf in skeleton.leaves}:
        cloud.middle = scale(cloud.middle, s)
    skeleton.leaves = [(scale(p, s), f, size * s, cloud, scale(heart, s))
                       for p, f, size, cloud, heart in skeleton.leaves]
    limbs = grown_wood(PINE, skeleton)
    for limb in limbs:              # a bough comes out of the trunk's bark with a collar; finer wood simply begins inside
        if limb.level > 1:          # what carries it
            limb.carrier, limb.rings[0] = None, (*limb.sections[0], 0.0)
    return skeleton, limbs


# --- How the bark lies ------------------------------------------------------------------------------------------------
# In the picture's lower part are the plates, in its upper part is the skin, and between them the one turns into the
# other. The trunk starts in the plates, runs down through them to the picture's foot, and at 2.4 m it turns and runs up
# through everything. From there on, and on every bough, the bark runs back and forth in the skin. It turns only where a
# ring stands. A dead bough has lost its skin: it is grey. A twig is brown: it lies where the plates end.

CRUST, SKIN, END = 0.47, 0.72, 0.985   # up to CRUST: plates; from SKIN on: skin; from END on it turns to plates again
TRUNK_BARK = [(-1.0, 0.36), (-0.3, 0.47), (2.4, 0.027), (4.8, CRUST), (7.2, 0.74)]   # metres up (in the plan), how high in
                                     # the picture; few cracks cross the row in which it turns
SPIRAL = 0.11                        # the share of its width by which the picture slips round the trunk on each metre: a
                                     # pine's grain is a screw
PICTURE, DEEP = (0.66, 5.8), 0.024   # metres: the picture on the lowest part of the trunk, and its deepest crack


def bark_heights(limb, rings):
    """How high in the picture each of these rings of a limb lies."""
    bough = limb
    while bough.level > 1:
        bough = bough.parent
    dead, twig = bough.level == 1 and bough.segments == 4, limb.segments == 3
    low, high = (0.05, 0.45) if dead else (0.50, 0.57) if twig else (0.74, 0.955)   # clear of what lies beside them
    rng = random.Random(round(1000.0 * limb.rings[-1][3]) + 7 * len(limb.rings))
    v, way, heights = rng.uniform(low, high), rng.choice((-1.0, 1.0)), []
    for i, ring in enumerate(rings):
        far, radius, up = limb.rings[ring][3], limb.rings[ring][2], limb.rings[ring][3] * STEP / limb.step
        if limb.parent is None and up < TRUNK_BARK[-1][0] + 0.1:
            k = min(sum(p[0] < up - 1e-6 for p in TRUNK_BARK[1:]), len(TRUNK_BARK) - 2)
            (a, v_a), (b, v_b) = TRUNK_BARK[k:k + 2]
            v, way = v_a + (v_b - v_a) * (up - a) / (b - a), 1.0
        elif i:
            _, _, last_radius, last_far = limb.rings[rings[i - 1]]
            wide = 2.0 * math.pi * max(0.004, 0.5 * (radius + last_radius)) / limb.around      # the picture's, in metres
            step = min((far - last_far) / (wide * BARK_HIGH / BARK_WIDE), 0.95 * (high - low))
            if i == 1 and limb.parent:
                v = heights[0] = min(max(v, low + step), high) if way < 0.0 else max(min(v, high - step), low)
            if not low <= v + way * step <= high:
                way = 1.0 if v - low < high - v else -1.0
            v = max(low, min(high, v + way * step))
        heights.append(v)
    return heights


# --- Levels -----------------------------------------------------------------------------------------------------------

def card_top(base, frame, size):
    """How high the highest corner of a crossed pair of cards is."""
    return base[1] + size * max(t * frame.axis[1] + (u - 0.5) * across[1] for t in (0.0, 1.0) for u in PINE["crop"]
                                for across in (frame.side, frame.front))


def mesh_level(skeleton, limbs, coarse):
    """LOD0; or LOD1 (`coarse`): without the twigs, and with every second ring and every third card only. That card is
    larger, but its tip stays where it was, and so does the outline. No card stands higher than HEIGHT."""
    mesh, drawn = Mesh(), {}
    for limb in limbs:
        rings, sides = list(range(len(limb.rings))), limb.segments
        if coarse and sides == 3:
            continue
        if coarse and limb.parent:
            rings, sides = limb.every(2), {6: 4, 4: 3}[sides]
        elif coarse:                                        # the trunk: where its bark turns, and where it is crooked
            wanted = [-1.0, -0.3, 0.0, 0.34] + [limb.step * i for i in (3, 6, 9, 11, 13, 15, 16)]
            rings = [i for i in rings if limb.rings[i][3] in wanted]
        first = len(mesh.points)
        bark(mesh, BARK_NAME, PINE["wood"], limb, sides, rings, drawn)
        for i, (ring, v) in enumerate(zip(rings, bark_heights(limb, rings))):
            for k in range(first + i * (sides + 1), first + (i + 1) * (sides + 1)):
                mesh.uvs[k] = (mesh.uvs[k][0] + (0.0 if limb.parent else SPIRAL * limb.rings[ring][3]), v)
    if BARE:
        return mesh
    leaves = skeleton.leaves
    crown = scale(tuple(sum(leaf[0][k] for leaf in leaves) for k in range(3)), 1.0 / len(leaves))
    highest = max(range(len(leaves)), key=lambda i: card_top(*leaves[i][:3]))   # this one is in both levels
    every, grow = (3, 1.5) if coarse else (1, 1.0)
    for base, frame, size, cloud, heart in leaves[highest % every::every]:
        base, size, first = sub(base, scale(frame.axis, (grow - 1.0) * size)), grow * size, len(mesh.points)
        base = sub(base, (0.0, max(0.0, card_top(base, frame, size) - HEIGHT), 0.0))
        card(mesh, LEAF_NAME, base, frame, size, True, PINE["crop"])
        for k in range(first, len(mesh.points)):
            mesh.normals[k] = cloud.normal(mesh.points[k], heart, crown)
    return mesh


def stand_in(skeleton):
    """LOD2: a trunk with four sides, and six flat balls of eight triangles, each in place of the clouds of one to four
    boughs that hang together. A ball with so few corners is larger than what it stands for: so all together cover as
    much of the screen as LOD1's clouds. The trunk's bark runs once through the picture, from grey to orange."""
    mesh = Mesh()
    cone(mesh, BARK_NAME, 1.1 * GIRTH, 0.6 * GIRTH, -1.0, 11.0, 4)
    mesh.uvs = [(u, 0.15 if p[1] < 0.0 else 0.95) for (u, _), p in zip(mesh.uvs, mesh.points)]
    for boughs in ((0,), (1,), (2,), (3, 7), (4, 8, 10), (5, 6, 9, 11)):
        part = Skeleton()
        part.leaves = [leaf[:3] for leaf in skeleton.leaves if leaf[3].bough in boughs]
        low, high = crown_box(part)
        ellipsoid(mesh, FAR_NAME, mix(low, high, 0.5), scale(sub(high, low), 0.5 * 1.35), 2, 4)
    return mesh


# --- The bark's picture: plates, and skin -----------------------------------------------------------------------------
# As in make_horizon_plants.py: first the relief, then its colours, dark where little of the sky is seen. What lies on
# the trunk where the plates end is drawn out along it more than twice as much as elsewhere; so the pattern is pressed
# together there beforehand (`lie`). It fits onto itself at all four edges.

def painted_bark():
    """The rows of the picture: how high every texel is, from 0 on the ground of a crack to 1 on a plate, and its colour
    (linear; three numbers for each) before the light falls on it."""
    rng = random.Random(8)
    sway, bend, sag, dip = noise(rng, 3, 18, 2), noise(rng, 10, 66, 2), noise(rng, 5, 30, 2), noise(rng, 12, 82, 2)
    jag, jog = noise(rng, 34, 200, 3, 0.62), noise(rng, 34, 200, 3, 0.62)
    torn, rough, fibre = noise(rng, 17, 86, 4, 0.60), noise(rng, 90, 480, 2, 0.6), noise(rng, 256, 240, 2)
    stain, patch, old = noise(rng, 9, 54, 3, 0.6), noise(rng, 6, 40, 3, 0.6), noise(rng, 4, 24, 3, 0.6)
    peel, flecks = noise(rng, 15, 138, 3, 0.62), noise(rng, 60, 390, 2, 0.6)
    plates, chips = Cells(rng, 10, 36, 1.45, 0.97), Cells(rng, 34, 280, 0.65, 0.95)
    dice = [(rng.random(), rng.random()) for _ in range(997)]           # how light something is, and its hue
    fields = (sway, bend, sag, dip, jag, jog, torn, rough, fibre, stain, patch, old, peel, flecks)

    ground, wall, brown = (0.034, 0.020, 0.013), (0.080, 0.046, 0.030), (0.150, 0.098, 0.068)
    grey, buff, ash, aged = (0.196, 0.160, 0.130), (0.262, 0.166, 0.114), (0.250, 0.234, 0.194), (0.330, 0.168, 0.088)
    red, orange, tan, paper = (0.372, 0.122, 0.040), (0.420, 0.168, 0.058), (0.440, 0.215, 0.092), (0.400, 0.255, 0.150)
    skins = ((red, orange), (orange, tan), (tan, orange), (paper, tan))

    def layers(level, most):
        """Which of the layers 0 to `most` lies open there; and how far it is on it: 0 at its own torn edge, 1 where the
        next one begins."""
        k = max(0, min(most, int(level)))
        return k, min(1.0, max(0.0, level - k))

    ups = [(BARK_H - 0.5 - y) / BARK_H for y in range(BARK_H)]
    press = [0.80 + 0.85 * ramp(CRUST - 0.03, CRUST + 0.05, v) * ramp(SKIN + 0.02, SKIN - 0.05, v) for v in ups]
    lie = [BARK_H * s / sum(press) for s in accumulate(press, initial=0.0)]
    wide, high = BARK_WIDE / BARK_W, BARK_HIGH / BARK_H
    heights, colours = [], []
    for v, z in zip(ups, lie):
        wrap = 1.0 - ramp(END, 1.0, v)
        orangeness = ramp(CRUST - 0.06, CRUST + 0.10, v) * wrap         # of the ground between the plates
        row, paint = array("f"), array("f")
        for x, (a, b, c, d, i, j, t, r, f, s, p, o, e, w) in enumerate(zip(*(field(z) for field in fields))):
            px, py = (x + 24.0 * a + 17.0 * b) * wide, (z + 7.0 * c + 4.0 * d) * high       # no crack is straight,
            i, j = 11.0 * i * wide, 2.9 * j * high                                          # and none is smooth
            chip, edge, _, open_ = chips.ask(px + 1.2 * i, py + 1.2 * j)
            light, hue = dice[chip % 997]
            uneven = 0.03 * math.cos(2.0 * math.pi * (x / BARK_W - 0.2)) + 0.03 * o        # on one side they reach higher
            deep, gone = 0.0, ramp(CRUST - 0.05, SKIN, v + uneven) * wrap
            if gone < 1.0:                                  # plates may be left: how far in from its crack is this in one?
                plate, border, upright, its = plates.ask(px + i, py + j)
                half = (0.0026 + 0.0100 * its ** 1.3) * (0.18 + 0.82 * ramp(0.40, 0.95, upright))   # half a crack
                deep = border - half + 0.0020 * r
                if its < 0.13 + 0.33 * ramp(0.75, 0.3, upright):     # two plates that have not parted yet
                    deep = max(deep, 0.007 + 0.005 * t)
                deep -= 0.042 * gone ** 1.7 + 0.110 * gone * (1.0 - gone) * (p + 0.4 * t)
            if deep > 0.0:                                  # a plate: up to five layers
                k, on = layers((deep / 0.0085 + 2.2 * t + 0.5) * (1.0 - 0.55 * gone), 4)
                crack = (1.0 - ramp(0.0003, 0.0018, edge)) * ramp(0.35, 0.75, open_)
                row.append(min(1.0, deep / 0.0040) * (0.42 + 0.13 * (k + ramp(0.0, 0.14, on))) * (1.0 - 0.45 * gone)
                           + 0.04 * r - 0.05 * crack)
                its_light, its_hue = dice[(plate * 31 + k * 101) % 997]
                hue = 0.65 * its_hue + 0.35 * hue
                tone = (0.66 + 0.38 * its_light + 0.12 * light + 0.05 * k + 0.12 * f) * (1.0 - 0.22 * crack)
                tone *= 1.0 - 0.45 * ramp(0.0065, 0.0, deep)
                tone *= 1.0 - 0.50 * ramp(0.76, 1.0, on) if k < 4 else 1.0         # in the shade of the next layer
                tone *= 1.0 + 0.16 * ramp(0.16, 0.02, on) if k else 1.0
                # Old layers are grey, fresh ones brown, or pale where a flake fell off.
                colour = mix(brown, grey, ramp(-0.35, 0.75, 0.30 * (k - 1) + 0.8 * s + 0.8 * (hue - 0.5)))
                colour = mix(wall, colour, ramp(-0.9, 0.8, k + hue))
                colour = mix(colour, buff, 0.85 * ramp(0.62, 0.90, hue + 0.25 * s))
                colour = mix(colour, ash, 0.60 * ramp(0.10, 0.60, p) * ramp(1.2, 3.2, k + hue))
                colour = mix(colour, aged, 0.45 * orangeness)
            else:                                           # the skin: four layers, thin as paper; or a crack's ground
                k, on = layers(1.75 + 2.6 * e + 0.55 * r, 3)
                crack = (1.0 - ramp(0.0002, 0.0016, edge)) * ramp(0.30, 0.75, open_)
                row.append(orangeness * (0.045 * (k + ramp(0.0, 0.12, on)) - 0.03 * crack))
                tone = (0.92 + 0.15 * light + 0.08 * f) * (1.0 - 0.22 * crack) * (1.0 - 0.28 * ramp(0.42, 0.75, w))
                tone *= 1.0 - 0.32 * ramp(0.78, 1.0, on) if k < 3 else 1.0
                colour = mix(*skins[k], min(1.0, 0.7 * hue + 0.35 * s + 0.15))
                colour = mix(colour, aged, 0.60 * ramp(-0.10, 0.60, o + 0.4 * s))
                colour = mix(ground, colour, orangeness)
            paint.extend(scale(colour, tone))
        heights.append(row)
        colours.append(paint)
    return heights, colours


def in_the_light(heights, colours):
    """The rows of the picture as they are written, under an even sky, and with a little grain."""
    grain = noise(random.Random(9), 512, 1024)
    lit = relief([array("f", (1.6 * h for h in row)) for row in heights])
    for y, (paint, lights) in enumerate(zip(colours, lit)):
        its = [light * (1.0 + 0.06 * g) for light, g in zip(lights, grain(y))]
        yield [(r * i, g * i, b * i) for r, g, b, i in zip(paint[0::3], paint[1::3], paint[2::3], its)]


def write_normals(path, heights):
    """The same relief as a normal map. A height of 1.1 is the top of the thickest plate."""
    across = 0.5 * DEEP / 1.1 / (PICTURE[0] / BARK_W)
    along = 0.5 * DEEP / 1.1 / (PICTURE[1] / BARK_H)
    rgba = bytearray()
    for y, row in enumerate(heights):
        above, below = heights[y - 1], heights[(y + 1) % BARK_H]
        for x in range(BARK_W):
            n = normalize((across * (row[x - 1] - row[(x + 1) % BARK_W]), along * (below[x] - above[x]), 1.0))
            rgba += bytes((round(127.5 + 127.5 * n[0]), round(127.5 + 127.5 * n[1]), round(127.5 + 127.5 * n[2]), 255))
    write_png(path, BARK_W, BARK_H, rgba)


# --- All of it --------------------------------------------------------------------------------------------------------

def check(levels):
    """What the engine asks of a tree, and what this one promises. (The wind bends all of a tree by one height, so its
    two real levels have to be equally high.)"""
    low, high = ([[f(p[k] for p in mesh.points) for k in range(3)] for mesh in levels] for f in (min, max))
    apart = max(abs(side[0][k] - side[1][k]) for side in (low, high) for k in (0, 2))
    lowest = min((mesh.points[i][1] for mesh in levels[:2] for name, *corners in mesh.triangles if name == LEAF_NAME
                  for i in corners), default=HEIGHT)
    faults = [text for wrong, text in (
        (not BARE and max(abs(high[i][1] - HEIGHT) for i in (0, 1)) > 0.01, "LOD0 and LOD1 are not both as high"),
        (apart > 0.3, "LOD0 and LOD1 have not the same outline"),
        (max(abs(corner[1] + 1.0) for corner in low) > 0.01, "a trunk does not reach 1 m into the ground"),
        (lowest < 8.0, "needles hang lower than 8 m"),
        (any(mesh.uvs[i][1] != 0.0 for mesh in levels for i in mesh.bases), "a card's foot has a t that is not 0"),
        (any(len(mesh.triangles) > n for mesh, n in zip(levels, (14000, 4500, 60))), "too many triangles")) if wrong]
    print(f"LOD0 {high[0][1]:.3f} m and LOD1 {high[1][1]:.3f} m high, their outlines within {apart:.2f} m; "
          f"lowest needle at {lowest:.2f} m: {'; '.join(faults) or 'good'}")
    if faults:
        sys.exit(1)


def main():
    textures = os.path.join(OUT, "Textures")
    os.makedirs(textures, exist_ok=True)
    skeleton, limbs = grown()
    levels = [mesh_level(skeleton, limbs, False), mesh_level(skeleton, limbs, True), stand_in(skeleton)]
    written = [write(PINE, levels)]
    check(levels)
    if not NO_PICTURES:
        heights, colours = painted_bark()
        written.append(os.path.join(textures, "scotspinebark.png"))
        write_bark(written[-1], in_the_light(heights, colours))
        if NORMALS:
            written.append(os.path.join(textures, "scotspinebark-normal.png"))
            write_normals(written[-1], heights)
    for path in written:
        print(f"{sha256(path)}  {path}")


if __name__ == "__main__":
    main()
