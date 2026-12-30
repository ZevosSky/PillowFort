# Assets/Scenes/make_beech.py
# Writes a beech into Horizon/Plants/: BeechTree.usda, and the two pictures that it wears, Textures/beech.png, a
# spray of leaves, and Textures/beechbark.png. Run once, from Assets/Scenes/:
#     python make_beech.py [--bare] [--no-pictures] [--normals]
# Plain Python 3, standard library only. Not part of the build: what it writes is committed. It takes about half
# a minute, nearly all of it for the bark. --bare leaves the leaves out, --no-pictures keeps the pictures as they
# are, and --normals writes one more, Textures/beechbark-normal.png: which way the bark looks at every texel, for a
# shader that reads a normal map. (That of the plants does not.)
#
# Its tools are those of make_horizon_plants.py, which lies beside it: the frame that turns, the wood that can
# carry, the bark round it, the cards, the fields of numbers from which a bark is painted, the writer of the file.
# The head of that script says what every plant keeps to (Chapter 39 section 2), and this one keeps to it. Three
# things are the beech's own, and here: it is planned from its leaves back to its trunk; its bark goes round the
# trunk once, so that one side can be green and no scar is seen twice; and its leaves are painted, vein by vein.

import math
import os
import random
import struct
import sys
import zlib
from itertools import accumulate

import make_horizon_plants as plants
from make_horizon_plants import (BARK_H, BARK_HIGH, BARK_MEANS, BARK_W, GOLDEN, OUT, UP, Frame, Mesh, Skeleton, add,
                                 along, bark, card, crests, cross, crown_box, crowned, dot, grown_wood, mix, noise,
                                 normalize, number, png_chunk, proxy, ramp, relief, scale, sha256, sub, write,
                                 write_bark)

NORMALS = "--normals" in plants.FLAGS


# --- Growing: from the light back to the trunk ----------------------------------------------------------------
# A beech is a dome of leaves, and inside of it is bare, because what stands in the dark dies. So it is planned from
# the outside in. First come places in the light, spread over the dome, as far from each other as can be. Every
# bough gets those that lie nearest to its aim, and forks into a branch to each. To both sides of a branch grow its
# fans: thin, and level, with all their leaves in one flat layer. A spray is what one card shows: a twig with about
# a hundred leaves.

def place(r, y, around):
    return r * math.cos(around), y, r * math.sin(around)


def pointing(heading, pitch):
    """A frame whose axis points toward an angle round the trunk, `pitch` radians above the level; its side is
    level, and its front looks up."""
    axis = place(math.cos(pitch), math.sin(pitch), heading)
    side = (-math.sin(heading), 0.0, math.cos(heading))
    return Frame(side, axis, cross(side, axis))


def line(a, toward, b, n, frame, rng, sway=0.02):
    """A branch from a to b, in n sections of one length: it leaves a in the direction `toward`, bends over to b,
    and on its way wanders a little to the sides, by `sway` of its length."""
    long = math.dist(a, b)
    knee = add(a, scale(toward, 0.5 * long))
    aside = [scale(normalize([rng.gauss(0.0, 1.0) for _ in range(3)]), s * long) for s in (sway, 0.6 * sway)]
    fine = []                                                  # first 48 short pieces of the curve
    for q in (i / 48.0 for i in range(49)):
        p = mix(mix(a, knee, q), mix(knee, b, q), q)           # a parabola: it leaves toward the knee and ends from it
        fine.append(add(p, add(scale(aside[0], math.sin(math.pi * q)), scale(aside[1], math.sin(2.0 * math.pi * q)))))
    way = list(accumulate((math.dist(p, q) for p, q in zip(fine, fine[1:])), initial=0.0))
    points, k = [a], 0
    for far in (way[-1] * i / n for i in range(1, n + 1)):     # then the ends of the sections on it, evenly
        while k < 47 and way[k + 1] < far:
            k += 1
        points.append(mix(fine[k], fine[k + 1], (far - way[k]) / (way[k + 1] - way[k])))
    sections = []
    for i, p in enumerate(points):
        frame = frame.toward(normalize(sub(points[min(i + 1, n)], points[max(i - 1, 0)])), math.pi)
        sections.append((p, frame, 0.0))                       # how thick it is, grown_wood finds out
    return sections


class Beech:
    """A beech while it grows. `out` gets its branches, each after the one that carries it, and its sprays."""

    def __init__(self, tree):
        self.tree, self.dome, self.rng, self.out = tree, tree["dome"], random.Random(tree["seed"]), Skeleton()

    def reach(self, y, around, inset=0.0):
        """How far the crown reaches out from the trunk at a height, toward an angle: high above its widest place,
        shallow below it, and nowhere quite even. `inset`: the same dome, so many metres further in."""
        d = self.dome
        above = y > d["widest"]
        up = (y - d["widest"]) / ((d["top"] - inset if above else d["low"] + inset) - d["widest"])
        if up >= 1.0:
            return 0.0
        uneven = (1.0 + 0.055 * math.sin(2.0 * around + 1.0) + 0.05 * math.sin(3.0 * around + 0.55 * y)
                  + 0.03 * math.sin(5.0 * around - 1.1 * y))
        power = 2.4 if above else 2.6                          # 2 would be a ball; more has shoulders
        return (d["reach"] - inset) * uneven * (1.0 - up ** power) ** (1.0 / power)

    def share(self, p):
        """How far out a place is: 0 at the trunk's middle, 1 on the dome."""
        return math.hypot(p[0], p[2]) / max(0.5, self.reach(p[1], math.atan2(p[2], p[0])))

    def grow(self):
        """The trunk; the places in the light, each given to a bough; and the boughs, with all that they carry."""
        rng, tree, top = self.rng, self.tree, self.dome["top"]
        trunk = line((0.0, 0.0, 0.0), UP, (0.10, tree["fork"], -0.06), 9, Frame(), rng, 0.004)
        self.out.branches.append((0, trunk, 0))

        boughs = []   # how high each leaves the trunk, its aim, and the places in the light that it gets
        for j in range(tree["boughs"]):
            s = (j + rng.uniform(0.2, 0.8)) / tree["boughs"]
            high, around = 4.35 + (tree["fork"] - 4.7) * s, 0.7 + j * GOLDEN + rng.uniform(-0.2, 0.2)
            y = high + 2.6 + 0.5 * s
            boughs.append((high, place(0.8 * self.reach(y, around), y, around), []))
        boughs.append((tree["fork"], (0.1, top - 1.6, 0.1), []))     # the trunk's own tip carries on as the last

        high, low = top - 0.75, self.dome["low"] + 0.75
        for k in range(tree["ends"]):
            y = high - (high - low) * (k + 0.5) / tree["ends"]       # on a ball, equal heights hold equal areas
            around = k * GOLDEN + rng.uniform(-0.15, 0.15)
            r = self.reach(y, around, 0.75) * rng.uniform(0.94, 1.04)
            p = place(r, y + rng.uniform(-0.2, 0.1) + 0.35 * max(0.0, 1.0 - k / 4.0), around)
            min(boughs, key=lambda b: math.dist(b[1], p) + 0.6 * max(0.0, b[0] + 0.3 - p[1]))[2].append(p)

        for high, _, places in boughs:
            if places:
                self.bough(trunk, high / tree["fork"], places)
        return self.out

    def bough(self, trunk, t, places):
        """It leaves the trunk steeply, bends out toward the middle of its places, and ends half way there; the
        straightest of its branches carries on from its tip, the others leave it before."""
        rng = self.rng
        start, frame, _ = along(trunk, t)
        middle = scale(tuple(map(sum, zip(*places))), 1.0 / len(places))
        if t < 1.0:
            end = add(mix(start, middle, 0.56), (0.0, 0.25, 0.0))
            flat = normalize((end[0] - start[0], 0.0, end[2] - start[2]))
            bough = line(start, normalize(add(scale(flat, 0.72), UP)), end, 5, frame, rng)
        else:
            bough = line(trunk[-1][0], frame.axis, mix(start, middle, 0.45), 3, frame, rng)
        self.out.branches.append((1, bough, 0))
        tip, frame, _ = bough[-1]
        places = sorted(places, key=lambda p: -dot(normalize(sub(p, tip)), frame.axis))
        for i, p in enumerate(places[1:], 1):
            fork, at_fork, _ = along(bough, 0.50 + 0.45 * (len(places) - i - 0.6 * rng.random()) / len(places))
            self.branch(fork, at_fork, p, 1.0)
        self.branch(tip, frame, places[0], 1.4)

    def branch(self, start, frame, end, straight):
        """A branch to a place in the light, and its fans, by turns to the left and to the right, the last from its
        tip. If none of these lives, it does not either."""
        rng, before = self.rng, len(self.out.branches)
        toward = normalize(add(scale(frame.axis, straight), normalize(sub(end, start))))
        branch = line(start, toward, end, 3, frame, rng)
        self.out.branches.append((2, branch, 0))
        count, side = max(2, round(math.dist(start, end) / self.tree["apart"])), rng.choice((-1.0, 1.0))
        for k in range(count):
            point, frame, _ = along(branch, 0.2 + 0.8 * (k + rng.uniform(0.25, 0.75)) / count)
            steep = abs(frame.axis[1])
            a = frame.axis if steep < 0.93 else point          # one that stands upright has its fans on the outer side
            self.fan(point, frame, math.atan2(a[2], a[0]) + side * rng.uniform(0.85, 1.25) * (1.0 + 0.5 * steep))
            side = -side
        point, frame, _ = branch[-1]
        self.fan(point, frame, math.atan2(frame.axis[2], frame.axis[0]), tip=True)
        if len(self.out.branches) == before + 1:
            self.out.branches.pop()

    def fan(self, start, frame, heading, tip=False):
        """A thin branch that soon lies level and hangs a little at its end, as long as the dome lets it be; to both
        sides of it its sprays, some of them two in a row. In the dark, near the trunk, it dies."""
        rng, top, leaves = self.rng, self.dome["top"], self.tree["leaves"]
        branches, sprays = len(self.out.branches), len(self.out.leaves)
        way, rise, long = place(1.0, 0.0, heading), max(0.0, frame.axis[1]), 0.0
        while long < 2.1 and self.share(add(start, scale(way, long + 0.75))) < 1.0:
            long += 0.1
        long = max(0.55 if start[1] < top - 3.0 else 0.25, long * rng.uniform(0.85, 1.05))
        end = add(start, add(scale(way, long), (0.0, long * (0.35 * rise - 0.10 + rng.uniform(-0.06, 0.06)), 0.0)))
        toward = frame.axis if tip else normalize(add(way, (0.0, 0.25 + 0.5 * rise, 0.0)))
        fan = line(start, toward, end, 2 if long > 1.3 else 1, frame, rng)
        self.out.branches.append((3, fan, 0))
        count, side = max(3, round(long / leaves["gap"])), rng.choice((-1.0, 1.0))
        for k in range(count):
            t = 0.10 + 0.86 * (k + rng.uniform(0.2, 0.8)) / count
            turn, size = side * rng.uniform(0.70, 1.10) * (1.0 - 0.3 * t), leaves["size"] * rng.uniform(0.84, 1.16)
            further = self.spray(along(fan, t)[0], heading + turn, size)
            if 0.05 < t < 0.75 and rng.random() < 0.72:
                self.spray(further, heading + turn * rng.uniform(0.55, 0.95), size * rng.uniform(0.84, 1.04))
            side = -side
        for turn in (rng.uniform(-0.35, 0.0), rng.uniform(0.0, 0.35)):
            self.spray(end, heading + turn, leaves["size"] * rng.uniform(0.9, 1.15))
        if self.share(end) < 0.42 and end[1] < top - 3.0 or math.hypot(end[0], end[2]) < 2.7 and end[1] < 5.5:
            del self.out.branches[branches:], self.out.leaves[sprays:]

    def spray(self, start, heading, size):
        """In the shade of the lower crown a spray lies level; on the flanks it hangs over the one below it, as a
        tile of a roof does; and up in the sun the shoots rise, and turn any way. Gives the place where another can
        go on."""
        rng, d, y = self.rng, self.dome, start[1]
        sun = ramp(d["low"] + 2.0, d["top"] - 2.0, y)
        flank = 1.0 - max(0.0, (y - d["widest"]) / (d["top"] - d["widest"]))
        hang = self.tree["hang"] * min(1.0, self.share(start)) ** 2 * flank ** 0.7
        pitch = 0.10 + 0.40 * (1.0 - flank) ** 2 - hang + rng.uniform(-1.0, 1.0) * (0.22 + 0.24 * sun)
        frame = pointing(heading, pitch)
        roll = rng.choice((-1.0, 1.0)) * rng.uniform(0.20 + 0.30 * sun, 0.75 + 0.50 * sun)
        roll += rng.choice((0.0, math.pi))                     # half of them show the other side of the picture
        self.out.leaves.append((start, frame.turned(frame.axis, roll), size))
        return add(start, scale(frame.axis, 0.62 * size))


# --- How the bark lies on the wood -----------------------------------------------------------------------------
# The picture is as wide as the trunk's girth and goes round it once. Its lowest texels are at the ground. The trunk
# shows it up to 3.5 m; above that it turns from the trunk's grey to the brown of twigs.

AROUND = 1.5                 # metres: how wide the bark's picture is; how high, BARK_HIGH says: 4 m
BROWNER = (3.50, 3.83)       # metres: between these two heights of the picture it turns brown,
TWIGS = (3.83, 3.97)         # and between these it is


def lay_beech_bark(tree, limbs):
    """Which part of the picture every limb wears: a strip as wide as half its girth. A bough has the trunk's grey,
    from a height of its own; a branch, on its way from its base to its tip, turns brown; and a fan is brown. The
    tool `bark` is asked to write down how far round a point is (0 to 1) and how many metres along the limb, and
    `wear` turns these two into a place in the picture."""
    own, step = random.Random(tree["seed"] + 2), limbs[0].step
    for limb in limbs:
        limb.around, limb.u, limb.v, limb.per_metre = 1, 0.0, 0.0, 1.0
        low, high = ((0.0, 0.0), (step, 3.0 * step), BROWNER, TWIGS)[limb.level]
        start, rate = own.uniform(0.0, high - low), 1.0
        if limb.level == 2:
            start, rate = 0.0, (high - low) / (limb.rings[-1][3] - limb.rings[0][3])
        thick = sum(ring[2] for ring in limb.rings) / len(limb.rings)
        limb.strip = own.random(), math.pi * thick / AROUND, start, rate, low, high


def zigzag(x, span):
    """0 up to `span` and back again, for ever."""
    return span - abs(x % (2.0 * span) - span)


def wear(limb, a, far):
    """Where in the picture a point is, `a` of the way round a limb and `far` metres along it. The trunk shows the
    picture once, up to the end of its third section, and from there on goes down and up again between the first and
    the third, so that the green foot does not come back. A branch wears its strip there and back again: so it has
    no seam."""
    if limb.parent is None:
        s = limb.step
        return a, (abs(far) if far < 3.0 * s else 3.0 * s - zigzag(far - 3.0 * s, 2.0 * s)) / BARK_HIGH
    u, wide, start, rate, low, high = limb.strip
    return u + wide * (1.0 - abs(1.0 - 2.0 * a)), (low + zigzag(start + far * rate, high - low)) / BARK_HIGH


# --- Levels --------------------------------------------------------------------------------------------------

def corners(point, frame, size, crop):
    """The four corners of a spray, as the tool `card` lays them."""
    return [add(add(point, scale(frame.side, (u - 0.5) * size)), scale(frame.axis, t * size))
            for u, t in ((crop[0], 0.0), (crop[1], 0.0), (crop[1], 1.0), (crop[0], 1.0))]


def box_of(points):
    return [f(p[k] for p in points) for f in (min, max) for k in range(3)]


def mesh_beech(tree, skeleton, limbs, detail, centre, box, outermost):
    """LOD0 or LOD1 (`detail`): the wood, each order with its number of sides (0: left out) and every `stride`th
    ring; and of the sprays every `every`th, `grow` times as large. Those that touch the tree's `box` stay as they
    are, and the others are not let out of it: so both levels have the same outline, and the wind bends both
    alike."""
    mesh, drawn, material = Mesh(), {}, tree["name"] + "Bark"
    for limb in limbs:
        sides, first = detail["sides"][limb.level], len(mesh.uvs)
        if sides:
            bark(mesh, material, tree["wood"], limb, sides, limb.every(detail["stride"][limb.level]), drawn)
            mesh.uvs[first:] = [wear(limb, a, far) for a, far in mesh.uvs[first:]]
    first, grow = len(mesh.points), detail["grow"]
    for i, (point, frame, size) in enumerate(() if plants.BARE else skeleton.leaves):
        if i not in outermost:
            if i % detail["every"]:
                continue
            point = sub(point, scale(frame.axis, 0.5 * (grow - 1.0) * size))              # it grows about its middle
            size *= grow
            own = box_of(corners(point, frame, size, tree["crop"]))
            point = tuple(point[k] + max(0.0, box[k] - own[k]) - max(0.0, own[k + 3] - box[k + 3]) for k in range(3))
        card(mesh, tree["name"] + "Leaf", point, frame, size, False, tree["crop"])
    crowned(mesh, first, centre)
    return mesh


def build_beech(tree):
    """The tree, grown once and scaled so that its highest leaf is at its height; and its three levels."""
    skeleton, crop = Beech(tree).grow(), tree["crop"]
    s = tree["height"] / max(c[1] for spray in skeleton.leaves for c in corners(*spray, crop))
    skeleton.branches = [(level, [(scale(p, s), f, r) for p, f, r in sections], n)
                         for level, sections, n in skeleton.branches]
    skeleton.leaves = [(scale(p, s), f, size * s) for p, f, size in skeleton.leaves]
    limbs = grown_wood(tree, skeleton)
    lay_beech_bark(tree, limbs)

    boxes = [box_of(corners(*spray, crop)) for spray in skeleton.leaves]
    ends = [(f, k + j) for f, j in ((min, 0), (max, 3)) for k in range(3)]                  # the six sides of a box
    outermost = {f(range(len(boxes)), key=lambda i: boxes[i][k]) for f, k in ends}
    box = [f(b[k] for b in boxes) for f, k in ends]
    low, high = crown_box(skeleton)
    levels = [mesh_beech(tree, skeleton, limbs, detail, mix(low, high, 0.5), box, outermost)
              for detail in tree["lod"]]
    box0, box1 = (box_of(mesh.points) for mesh in levels)
    apart = max(abs(a - b) for a, b in zip(box0, box1))
    print(f"the boxes of LOD0 and LOD1 differ by {1000.0 * apart:.1f} mm at most; the top is at {box1[4]:.3f} m")
    if apart > 0.01 and not plants.BARE:
        sys.exit("The wind bends a tree by one height: LOD0 and LOD1 have to agree to 1 cm (PlantWindTable.h).")

    far = proxy(tree, low, high, tree["wood"]["girth"])
    for i in range(10):                  # its trunk, two rings of five points: the picture once, without the twigs'
        far.uvs[i] = 0.5 * far.uvs[i][0], 0.0 if i < 5 else 0.9
    return levels + [far]


# --- The leaves: a picture of one spray --------------------------------------------------------------------------

LEAF_TEXELS = 512                        # on a spray of 80 cm a texel is 1.6 mm: at 3 m, less than a pixel
LEAF_MEAN = (0.115, 0.212, 0.040)        # linear: the mean of its leaves; the tint makes of it the colour in the wood


class Canvas:
    """A square picture in the making: for every texel its colour (linear), None where there is nothing yet, and its
    alpha. x runs to the right and y up, in texels, from the lower left corner."""

    def __init__(self, size):
        self.size, self.colour, self.alpha = size, [None] * (size * size), [0.0] * (size * size)

    def within(self, base, way, wide, back, front):
        """The texels of a turned rectangle that begins `back` before the point `base` and ends `front` beyond it,
        along the unit vector `way`, and reaches `wide` to both sides: of each its number, and how far it is from
        base, along the way and to its left."""
        left, last = (-way[1], way[0]), self.size - 1
        ys = [base[1] + way[1] * a + left[1] * c for a in (back, front) for c in (-wide, wide)]
        for y in range(max(0, int(min(ys))), min(last, int(max(ys)) + 1) + 1):
            dy, x0, x1 = y + 0.5 - base[1], 0.0, float(last)
            for slope, start, least, most in ((way[0], dy * way[1], back, front),
                                              (left[0], dy * left[1], -wide, wide)):
                if abs(slope) > 1e-6:
                    a, b = sorted(((least - start) / slope, (most - start) / slope))
                    x0, x1 = max(x0, base[0] + a - 0.5), min(x1, base[0] + b - 0.5)
                elif not least <= start <= most:
                    x1 = -1.0
            for x in range(math.ceil(x0), int(x1) + 1 if x1 >= x0 else 0):
                dx = x + 0.5 - base[0]
                yield (last - y) * self.size + x, dx * way[0] + dy * way[1], dx * left[0] + dy * left[1]

    def lay(self, i, colour, cover):
        self.colour[i] = mix(self.colour[i], colour, cover) if self.colour[i] else colour
        self.alpha[i] = max(self.alpha[i], cover)


def half_width(q):
    """How wide a beech's leaf is, from its base (0) to its tip (1), as a share of its greatest half width: round at
    the base, widest before the middle, and drawn out to a point."""
    return 2.07 * q ** 0.60 * (1.0 - q) ** 0.84 if 0.0 < q < 1.0 else 0.0


def draw_leaf(canvas, rng, base, heading, long, light, fold, under=False):
    """One leaf: where its base is, the direction of its midrib, its length in texels; how light it is; how far it
    is turned about its midrib (-1 to 1), which makes it narrower and one half of it lighter than the other; and
    whether it shows its `under` side. Its veins are straight, side by side, and its edge waves from vein to
    vein."""
    way, bend = (math.cos(heading), math.sin(heading)), rng.uniform(-0.09, 0.09) * long
    half = 0.318 * long * rng.uniform(0.94, 1.08) * (1.0 - 0.38 * fold * fold)
    veins, shift = rng.choice((7, 7, 8)), rng.random()
    waves = [(rng.uniform(0.008, 0.028), rng.random()) for _ in range(2)]        # of its right edge and of its left
    n = int(long) + 2
    wide = [[half * half_width(i / long) * (1.0 + a * math.sin(2.0 * math.pi * (veins * (i / long) ** 0.9 + p)))
             for i in range(n + 1)] for a, p in waves]
    lean = [[1.0 / math.hypot(1.0, 0.5 * (w[min(n, i + 1)] - w[max(0, i - 1)])) for i in range(n + 1)] for w in wide]

    soft = 0.085 * long                                                      # first its shade, on what lies below it
    for i, a, c in canvas.within((base[0], base[1] - 0.03 * long), way, half + abs(bend) + soft, -soft, long + soft):
        if canvas.colour[i]:
            q = a / long
            off = max(abs(c - bend * q * q) - half * half_width(min(0.97, max(0.03, q))), -a, a - long, 0.0)
            canvas.colour[i] = scale(canvas.colour[i], 1.0 - 0.42 * max(0.0, 1.0 - off / soft) ** 2)

    green = mix((0.066, 0.150, 0.030), (0.150, 0.290, 0.040), rng.uniform(0.25, 0.80))
    if light > 1.25:
        green = mix(green, (0.185, 0.330, 0.032), 0.5)                           # the sun shines through it
    pale = mix(green, (0.30, 0.42, 0.13), 0.55)
    if under:
        green, pale = mix(green, (0.20, 0.29, 0.13), 0.75), (0.30, 0.38, 0.19)
    shine, at, beside = 0.0 if under else rng.uniform(0.0, 0.35) ** 1.5, rng.uniform(0.2, 0.7), rng.uniform(-0.6, 0.6)
    apart = 0.80 * long / veins
    for i, a, c in canvas.within(base, way, half + abs(bend) + 2.0, 0.0, long):
        q, k = a / long, min(n - 1, int(a))
        c -= bend * q * q
        side, s = 1 if c > 0.0 else 0, abs(c)
        w = wide[side][k] + (wide[side][k + 1] - wide[side][k]) * (a - k)
        cover = 0.5 + 0.5 * (w - s) * lean[side][k]                          # from 0 to 1 across two texels of its edge
        if cover <= 0.0:
            continue
        r = s / max(w, 1.0)
        p = ((a - 0.92 * s * (1.0 - 0.18 * r)) / apart + 0.3 * shift + 0.5 * side) % 1.0     # where between two veins
        bulge = math.cos(2.0 * math.pi * (p - 0.30))
        tone = light * (1.0 + (0.2 if side else -0.2) * fold) * (0.82 + 0.30 * q ** 0.8) * (1.07 - 0.20 * r * r)
        tone *= 1.0 + 0.075 * bulge * (1.0 - 0.3 * r)
        vein = max(0.0, 1.0 - 0.73 * apart * min(p, 1.0 - p) / 0.95) * (0.60 - 0.30 * r) if q > 0.06 else 0.0
        rib = 0.85 * max(0.0, 1.0 - max(0.0, s - 0.75 + 0.55 * q) / 0.9)
        colour = scale(mix(green, pale, max(vein, rib)), tone)
        if shine:
            glint = math.exp(-((q - at) / 0.22) ** 2 - (((r if side else -r) - beside) / 0.45) ** 2)
            colour = mix(colour, (0.42, 0.52, 0.42), shine * glint * (0.7 + 0.3 * bulge))
        canvas.lay(i, colour, min(1.0, cover))


def draw_twig(canvas, a, b, r0, r1):
    """A piece of a twig from a to b, r0 texels thick at a and r1 at b: brown, and lighter along its middle."""
    long = math.dist(a, b)
    for i, t, c in canvas.within(a, ((b[0] - a[0]) / long, (b[1] - a[1]) / long), r0 + 2.0, -r0, long + r1):
        q = min(1.0, max(0.0, t / long))
        r, off = r0 + (r1 - r0) * q, math.hypot(c, t - q * long)
        cover = 0.5 + 0.5 * (r - off)
        if cover > 0.0:
            tone = 0.55 + 0.75 * max(0.0, 1.0 - (off / max(r, 1.0)) ** 2)
            canvas.lay(i, scale((0.115, 0.085, 0.060), tone), min(1.0, cover))


def spray_picture(path):
    """A spray, its base at the bottom: a stem that turns a little at every knee, to the left, to the right, a shoot
    at each knee, by turns on both sides, and on the shoots the leaves, by turns too; all in one plane, as a beech
    holds them. Gives the first column that holds any leaf, and the first after the last one."""
    rng, canvas, s = random.Random(11), Canvas(LEAF_TEXELS), LEAF_TEXELS / 1024.0         # s: drawn for 1,024 texels
    twigs, front, back, stem = [], [], [], []

    def shoot(start, heading, steps, step, thick, side, order):
        bend = rng.uniform(0.02, 0.07) * (1.0 if heading < 0.5 * math.pi else -1.0)       # it bends forward
        for k in range(steps):
            turn = heading - 0.13 * side + rng.uniform(-0.06, 0.06)
            long = step * rng.uniform(0.85, 1.15) * (1.0 if k else 0.72)
            heading += bend
            there = (start[0] + long * math.cos(turn), start[1] + long * math.sin(turn))
            twigs.append((start, there, thick * (1.0 - 0.72 * k / steps), thick * (1.0 - 0.72 * (k + 1) / steps)))
            start, size = there, 126.0 * s * rng.uniform(0.80, 1.10) * (0.78 + 0.22 * min(1.0, k / 2.0))
            if k < steps - 1:
                front.append((start, heading + side * rng.uniform(0.50, 0.92), size, order + k))
            side = -side
        front.append((start, heading + rng.uniform(-0.25, 0.25), 126.0 * s * rng.uniform(0.88, 1.08), order + steps))

    here, side = (512.0 * s, 0.0), 1.0
    for k, steps in enumerate((4, 6, 7, 8, 8, 7, 7, 6, 5, 4, 3)):               # the longest a third of the way up
        long = (69.0 if k else 64.0) * s * rng.uniform(0.92, 1.08)
        turn = 0.5 * math.pi - 0.15 * side + rng.uniform(-0.04, 0.04)
        there = (here[0] + long * math.cos(turn), here[1] + long * math.sin(turn))
        twigs.append((here, there, (4.8 - 0.33 * k) * s, (4.8 - 0.33 * (k + 1)) * s))
        here = there
        stem.append(here)
        leaning = 0.5 * math.pi + side * (1.02 - 0.035 * k) * rng.uniform(0.92, 1.08)
        shoot(here, leaning, steps, 49.0 * s, 2.4 * s, side, 10 * k)
        side = -side
    shoot(here, 0.5 * math.pi, 3, 42.0 * s, 2.1 * s, side, 120)

    def lit(p):                                                 # outside the leaves have more light than near the branch
        return 0.84 + 0.28 * ramp(0.05, 0.85, math.dist(p, (512.0 * s, 0.0)) / LEAF_TEXELS)

    for k in range(56):                                         # leaves of other twigs, behind these and in their shade
        if k % 2:
            (x, y), h = stem[rng.randrange(len(stem) - 1)], 0.5 * math.pi
            p, h = (x + rng.uniform(-45, 45) * s, y + rng.uniform(-60, 40) * s), h + rng.uniform(-1.2, 1.2)
        else:
            (x, y), h, _, _ = rng.choice(front)
            p, h = (x + rng.uniform(-60, 60) * s, y + rng.uniform(-60, 20) * s), h + rng.uniform(-0.8, 0.8)
        back.append((p, h, 126.0 * s * rng.uniform(0.72, 1.0)))
    for p, h, size in back:
        draw_leaf(canvas, rng, p, h, size, rng.uniform(0.56, 0.84) * lit(p), rng.uniform(-0.8, 0.8))
    for twig in twigs:
        draw_twig(canvas, *twig)
    for p, h, size, _ in sorted(front, key=lambda leaf: leaf[3] + rng.uniform(-8.0, 8.0)):
        draw_leaf(canvas, rng, p, h, size * rng.uniform(0.84, 1.0), math.exp(rng.gauss(0.0, 0.23)) * lit(p),
                  rng.uniform(-1.0, 1.0), under=rng.random() < 0.09)

    leaf = [i for i, a in enumerate(canvas.alpha) if a >= 0.5]  # all become lighter alike, until their mean is LEAF_MEAN
    much = [m * len(leaf) / sum(canvas.colour[i][k] for i in leaf) for k, m in enumerate(LEAF_MEAN)]
    clear, texels = bytes(map(to_byte, LEAF_MEAN)) + b"\x00", bytearray()      # clear texels have it as well
    for colour, a in zip(canvas.colour, canvas.alpha):
        texels += bytes([*(to_byte(c * m) for c, m in zip(colour, much)), round(255.0 * a)]) if a > 0.0 else clear
    write_picture(path, LEAF_TEXELS, LEAF_TEXELS, 4, texels)
    return min(i % LEAF_TEXELS for i in leaf), max(i % LEAF_TEXELS for i in leaf) + 1


SRGB = [round(255.0 * (12.92 * c if c <= 0.0031308 else 1.055 * c ** (1.0 / 2.4) - 0.055))
        for c in (i / 4095.0 for i in range(4096))]


def to_byte(c):
    """A linear number, 0 to 1, as the byte that an sRGB picture has for it."""
    return SRGB[max(0, min(4095, round(4095.0 * c)))]


def write_picture(path, width, height, channels, texels):
    """A PNG with 3 or 4 channels of 8 bits. Every row holds how much each byte differs from the one to its left, or
    from the one above it, whichever is less together: that packs a smooth picture into half the bytes."""
    rows, above, long = [], bytes(width * channels), width * channels
    for y in range(height):
        row = bytes(texels[y * long:(y + 1) * long])
        ways = [bytes((a - b) & 255 for a, b in zip(row, other)) for other in (bytes(channels) + row, above)]
        cost = [sum(min(v, 256 - v) for v in way) for way in ways]
        rows.append(b"\x01" + ways[0] if cost[0] < cost[1] else b"\x02" + ways[1])
        above = row
    with open(path, "wb") as f:
        kind = 2 if channels == 3 else 6
        f.write(b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, kind, 0, 0, 0))
                + png_chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + png_chunk(b"IEND", b""))


# --- The bark: a picture that goes round the trunk once ------------------------------------------------------------
# A beech keeps the skin that it had as a young tree: thin, smooth, silver-grey. What one sees on it is what
# happened to it: branches that fell and left scars like closed eyes, wrinkles where the trunk grew thicker than its
# skin, tracks of the rain, lichen on the dry side, a green film on the damp one, and moss at the foot. As with the
# other barks, first comes how high it is at every texel, here in true millimetres, and then its colour.

# The scars: where round the trunk (0 to 1), and how high; half as wide, and half as high as the scar is (metres);
# how strong the brow over it is, and how far it hangs; how open the slit is; how far all leans (radians). A young
# scar is round, under a steep brow. The older it is, the more the growing trunk has drawn it out to the sides. None
# is higher than 3 m, because the trunk's picture turns back at 3.5 m, and one would see it and its mirror image.
SCARS = [(0.10, 2.42, 0.074, 0.044, 1.0, 2.9, 1.0, 0.05), (0.27, 1.22, 0.042, 0.036, 1.0, 4.2, 0.3, -0.10),
         (0.34, 3.00, 0.090, 0.050, 0.8, 2.3, 0.9, -0.06), (0.47, 2.02, 0.050, 0.042, 1.0, 3.9, 0.0, 0.08),
         (0.60, 0.98, 0.034, 0.026, 0.4, 2.6, 0.7, 0.20), (0.665, 2.72, 0.060, 0.034, 0.9, 3.4, 0.5, 0.10),
         (0.80, 1.62, 0.086, 0.052, 1.0, 2.6, 1.0, -0.04), (0.91, 2.84, 0.048, 0.044, 1.0, 4.4, 0.0, 0.0),
         (0.95, 1.30, 0.030, 0.026, 0.7, 3.6, 0.4, -0.15), (0.20, 1.86, 0.022, 0.016, 0.0, 0.0, 0.8, 0.10),
         (0.55, 2.52, 0.026, 0.018, 0.5, 3.0, 0.6, 0.0), (0.735, 2.22, 0.018, 0.014, 0.0, 0.0, 1.0, 0.25),
         (0.41, 1.50, 0.020, 0.016, 0.6, 3.6, 0.5, -0.2), (0.03, 0.72, 0.028, 0.018, 0.0, 0.0, 0.7, 0.05)]


def scar(x, y, a, b, brow, hang, slit):
    """A scar at a place x metres to the right of its middle and y above it: how much higher the skin is there (mm),
    and how dark. The place is swollen; on it lies the seal, rougher than the skin round it, with a wrinkle or two
    round its middle and a slit across; and over it the fold that once sat in the branch's armpit, like a brow."""
    rho = math.hypot(x / a, y / b)
    ring, seal = math.exp(-((rho - 1.0) / 0.24) ** 2), ramp(1.15, 0.80, rho)
    high, dark = 5.0 * math.exp(-(rho / 1.8) ** 2) - 1.2 * ring - 0.8 * seal, 0.17 * ring + 0.22 * seal
    if rho < 1.0:
        inner = max(0.0, math.cos(2.0 * math.pi * (2.1 * rho + 0.05)))
        high, dark = high - 0.8 * inner * inner, dark + 0.12 * inner
        t = 1.0 - (x / (0.78 * a)) ** 2
        if t > 0.0:
            gap = slit * ramp(1.0, 0.0, abs(y + 0.14 * b * t) / (0.30 * b * t + 0.0020))
            high, dark = high - 6.0 * gap, dark + 0.65 * gap
    q = abs(x) / (2.7 * a)
    if brow and q < 1.0:
        for rise, strong, thick in ((1.28, 1.0, 0.0095), (2.0, 0.35, 0.0055)):
            off = (y - b * (rise - hang * q ** 1.2)) / (thick * (1.0 - 0.45 * q))
            fold = brow * strong * (1.0 - q) ** 0.8
            high += fold * (1.8 * math.exp(-((off - 1.7) / 0.9) ** 2) - 2.4 * math.exp(-off * off))
            dark += fold * (0.30 * math.exp(-off * off) + 0.34 * math.exp(-9.0 * off * off))
    return high, min(1.0, dark)


def scars_of_row(up, warp, warp2):
    """What the scars do to the texels of a row `up` metres above the ground: how much higher they are (mm), how
    dark, how near to a scar, and how much rain runs over them out of one. (`warp` and `warp2` see to it that none
    is quite regular.)"""
    wide = AROUND / BARK_W
    high, dark, near, rain = ([0.0] * BARK_W for _ in range(4))
    for u, h, a, b, brow, hang, slit, lean in SCARS:
        dy, reach = up - h, int(3.4 * a / wide) + 2
        for i in range(int(u * BARK_W) - reach, int(u * BARK_W) + reach + 1) if -1.2 < dy < 4.0 * a else ():
            x, dx = i % BARK_W, (i + 0.5) * wide - u * AROUND
            if dy > -4.0 * a:
                e, k = scar(dx + 0.16 * a * warp[x], dy - lean * dx + 0.20 * b * warp2[x], a, b, brow, hang, slit)
                high[x] += e * min(1.0, a / 0.05)
                dark[x] = max(dark[x], k * max(0.3, 1.0 + 0.9 * warp2[x - 9] + 0.5 * warp[x - 5]))
                near[x] = max(near[x], math.exp(-(dx / (2.6 * a)) ** 2 - (dy / (2.4 * b)) ** 2))
            if dy < 0.0:
                runs = math.exp(-((dx + 0.012 * warp[x]) / (0.5 * a)) ** 2 + dy / (8.0 * a))
                rain[x] = max(rain[x], runs * min(1.0, -dy / b))
    return high, dark, near, rain


def beech_bark(tree):
    """The rows of the picture, from the top, each a list of colours (linear, before any light), and the heights
    (mm)."""
    rng, spokes = random.Random(6), [(angle / 360.0, root) for angle, root in tree["wood"]["spokes"]]
    cloud, spots, patch = noise(rng, 4, 11, 4, 0.6), noise(rng, 22, 60, 3), noise(rng, 5, 14, 5, 0.62)
    olive, crusts, small = noise(rng, 8, 21, 6, 0.6), noise(rng, 15, 40, 5, 0.58), noise(rng, 34, 90, 4, 0.6)
    lines, where = crests(rng, 150.0, 44.0, 11.0, 0.12, lying=True), noise(rng, 7, 26, 4, 0.6)
    lumps, warp, warp2 = noise(rng, 9, 20, 3), noise(rng, 24, 64, 2), noise(rng, 24, 64, 2)
    track, film, moss = noise(rng, 18, 3, 4, 0.6), noise(rng, 10, 26, 5, 0.6), noise(rng, 26, 70, 4, 0.6)
    grain, specks = noise(rng, 512, 1024), noise(rng, 170, 340)

    columns = [(x + 0.5) / BARK_W for x in range(BARK_W)]
    damp = [0.5 + 0.5 * math.cos(2.0 * math.pi * (u - tree["north"])) for u in columns]
    valley = []                                                 # how deep between two roots each column lies, 0 to 1
    for u in columns:
        (a, p), (b, q) = next(two for two in zip(spokes, spokes[1:] + [(1.0, spokes[0][1])]) if u <= two[1][0])
        valley.append(1.0 - min(1.0, p + (q - p) * ramp(a, b, u)))

    grey, pale, dun = (0.285, 0.283, 0.254), (0.385, 0.390, 0.350), (0.205, 0.203, 0.165)     # the skin, two lichens
    dark, wet, green = (0.075, 0.066, 0.054), (0.150, 0.152, 0.118), (0.158, 0.192, 0.075)
    mossy, twig = (0.050, 0.082, 0.018), (0.165, 0.143, 0.115)
    heights, colours = [], []
    for y in range(BARK_H):
        up = (BARK_H - 0.5 - y) / BARK_H * BARK_HIGH            # metres above the ground
        foot, ground, low = math.exp(-up / 0.34), math.exp(-up / 0.10), math.exp(-up / 0.9)
        row, face = [], []
        fields = (cloud(y), spots(y), patch(y), olive(y), crusts(y), small(y), lines(y), where(y), lumps(y), track(y),
                  film(y), moss(y), grain(y), specks(y), *scars_of_row(up, warp(y), warp2(y)), valley, damp)
        for c, s, p, o, q, r, l, w, m, t, f, z, g, n, e, k, near, runs, v, north in zip(*fields):
            fold = ramp(0.55, 1.0, l) * min(1.0, 0.08 + ramp(-0.02, 0.42, w + 0.4 * s) + 0.7 * near)   # a wrinkle
            dry = 0.30 * (p + 0.35 * (0.5 - north))                                     # where lichen likes it
            crust = max(ramp(0.13, 0.19, q + dry), 0.8 * ramp(0.24, 0.29, r + dry))     # it has a clear edge,
            rim = ramp(0.06, 0.12, q + dry) * (1.0 - crust)                             # and a dark line round it
            row.append(2.0 * m + 0.4 * s - 0.75 * fold + 0.35 * crust + 0.25 * n * (1.0 - crust) + e)
            colour = scale(grey, 1.0 + 0.26 * c + 0.08 * s + 0.20 * ramp(-0.1, 0.35, p))
            colour = mix(colour, dun, 0.55 * ramp(0.10, 0.22, o) * (1.0 - crust))
            colour = mix(colour, pale, (0.75 + 0.30 * s + 0.2 * c) * crust)
            colour = mix(colour, wet, min(0.75, 0.55 * ramp(0.12, 0.42, t) + 0.55 * runs))
            colour = mix(colour, green, 0.72 * ramp(0.42, 1.0, 0.62 * north + 0.50 * f + 0.42 * low + 0.12 * runs))
            colour = mix(colour, dark, min(1.0, 0.42 * fold + k + 0.16 * rim))
            colour = mix(colour, mossy, 0.88 * ramp(0.45, 0.80, foot * (0.42 + 0.38 * north + 0.25 * v) + 0.36 * z))
            colour = scale(colour, (1.0 + 0.05 * g + 0.07 * n) * (1.0 - 0.42 * v * foot) * (1.0 - 0.40 * ground))
            if up > BROWNER[0]:                                 # thin wood: brown, with pale pores
                own = scale(twig, 1.0 + 0.25 * s + 0.8 * ramp(0.35, 0.6, n))
                colour = mix(colour, own, ramp(*BROWNER, up))
            face.append(colour)
        heights.append(row)
        colours.append(face)
    return colours, heights


def in_light(colours, heights):
    """The bark's rows as the picture shows them. The tool `relief` takes heights of about 1; that is 9 mm here."""
    for row, light in zip(colours, relief([[h / 9.0 for h in row] for row in heights])):
        yield [scale(colour, much) for colour, much in zip(row, light)]


def write_normals(path, heights):
    """Which way the bark looks: x to the right of the picture, y up in it, z out of the bark, each from -1 to 1 as
    0 to 255. The heights are millimetres, and the picture is AROUND = 1.5 m wide and BARK_HIGH = 4 m high, so the
    slopes are true. The deepest crack in it is the slit of a large scar, 7 mm deep; a wrinkle has less than one."""
    across, upward, texels = 2000.0 * AROUND / BARK_W, 2000.0 * BARK_HIGH / BARK_H, bytearray()   # mm: two texels
    for y, row in enumerate(heights):
        above, below = heights[y - 1], heights[(y + 1) % BARK_H]
        for x in range(BARK_W):
            n = normalize(((row[x - 1] - row[(x + 1) % BARK_W]) / across, (below[x] - above[x]) / upward, 1.0))
            texels += bytes(round(127.5 + 127.5 * c) for c in n)
    write_picture(path, BARK_W, BARK_H, 3, texels)


# --- The beech -------------------------------------------------------------------------------------------------
# `dome`: how high the crown's top, its lowest and its widest place are, and how far it reaches there (metres,
# before all is scaled to `height`); `ends`: how many places in the light; `boughs`, besides the trunk's own tip,
# which carries on where the trunk ends, at the height `fork`; `apart`: metres from one fan of a branch to the next;
# `leaves`: how large a spray is, and how far it is from one to the next along a fan (`gap`), in metres; `hang`: how
# far the outermost ones hang (radians). `count` and `start` are for grown_wood: about how many sprays a fan has,
# and from where on. `north`: where round the trunk the damp side is (0 to 1). For the numbers of `wood` see
# make_horizon_plants.py; the roots stand where `spokes` says, five of them, each with a shoulder on both sides, and
# nothing in the valleys between.

FAR = (0.080, 0.165, 0.030)              # linear: the crown from afar, fresher than the oak's

BEECH = dict(name="BeechTree", seed=4, height=15.0, evergreen=False, tips=False, root=True, levels=range(4),
             dome=dict(top=15.0, low=4.2, widest=8.8, reach=4.9), ends=42, boughs=10, fork=10.8, apart=0.62,
             leaves=dict(size=0.80, gap=0.128, count=20, start=0.05), hang=0.75, north=0.70,
             pictures={"Leaf": "beech.png", "Bark": "beechbark.png"}, crop=(72 / LEAF_TEXELS, 445 / LEAF_TEXELS),
             colours={"Bark": (0.200, 0.201, 0.182), "Far": FAR},
             tint=tuple(f / m for f, m in zip(FAR, LEAF_MEAN)), proxy="ball on a trunk", proxy_grow=1.25,
             wood=dict(girth=0.25, rule=2.0, foot=(0.10, 0.12, 0.62, 0.17), collar=0.5, collars=11,
                       spokes=[(0, 0.50), (16, 1.20), (31, 0.55), (55, 0.0), (76, 0.30), (90, 0.75), (104, 0.30),
                               (124, 0.0), (144, 0.60), (158, 1.45), (173, 0.55), (199, 0.0), (218, 0.35), (233, 0.90),
                               (247, 0.35), (264, 0.0), (280, 0.45), (294, 1.10), (309, 0.40), (335, 0.0)],
                       rings=(-0.3, 0.0, 0.09, 0.20, 0.36, 0.65, 1.8),
                       crook=[(0.0, 0.0), (1.1, 0.016), (2.3, -0.014), (3.6, 0.012), (5.0, 0.0), (9.0, 0.0)]),
             lod=[dict(sides=(20, 6, 4, 3), stride=(1, 1, 1, 1), every=1, grow=1.0),
                  dict(sides=(20, 4, 3, 0), stride=(3, 2, 3, 0), every=3, grow=1.39)])

BARK_MEANS["beechbark.png"] = (0.30, 0.302, 0.272)      # the picture's mean, linear; `write` makes the bark's tint of it


def main():
    textures = os.path.join(OUT, "Textures")
    os.makedirs(textures, exist_ok=True)
    levels = build_beech(BEECH)
    written = [write(BEECH, levels)]
    bases = {round(mesh.uvs[i][1], 4) for mesh in levels for i in mesh.bases}
    print(f"cards: one a spray; base t = {', '.join(number(t) for t in sorted(bases))}")
    if not plants.NO_PICTURES:
        written.append(os.path.join(textures, "beech.png"))
        first, last = spray_picture(written[-1])
        print(f"the leaves are in columns {first} to {last - 1} of {LEAF_TEXELS}")
        if (first / LEAF_TEXELS, last / LEAF_TEXELS) != BEECH["crop"]:
            sys.exit("The table's `crop` cuts something off, or leaves something empty.")
    if not plants.NO_PICTURES or NORMALS:
        colours, heights = beech_bark(BEECH)
        if not plants.NO_PICTURES:
            written.append(os.path.join(textures, "beechbark.png"))
            write_bark(written[-1], in_light(colours, heights))
        if NORMALS:
            written.append(os.path.join(textures, "beechbark-normal.png"))
            write_normals(written[-1], heights)
    for path in written:
        print(f"{sha256(path)}  {path}, {os.path.getsize(path):,} bytes")


if __name__ == "__main__":
    main()
