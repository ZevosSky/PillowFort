# Assets/Scenes/make_birch.py
# Writes a silver birch into Horizon/Plants/: BirchTree.usda, and the two pictures that it draws, Textures/birchbark.png
# and birch.png. Run once, from Assets/Scenes/:
#     python make_birch.py [--normals] [--no-pictures] [--bare]
# Plain Python 3, standard library only. Not part of the build: what it writes is committed. It takes half a minute,
# most of it for the bark. --no-pictures leaves the pictures as they are; --bare leaves out the leaves; --normals writes
# the bark's true normals as well, as Textures/birchbark-normal.png, which nothing in the program reads yet.
#
# It needs make_horizon_plants.py beside it, and takes from there what a birch has in common with the oak and the pine:
# the tubes of the wood and how one comes out of the bark of another, the leaf cards, the noise, and the writing of the
# file. That script's head says what the file of a plant has to keep to. How a birch grows is here, and how its bark and
# its leaves are painted.

import math
import os
import random
import struct
import sys
import zlib
from array import array
from bisect import bisect_left

from make_horizon_plants import (BARE, BARK_H, BARK_HIGH, BARK_MEANS, BARK_W, BARK_WIDE, GOLDEN, NO_PICTURES, OUT, UP,
                                 Cells, Frame, Limb, Mesh, Skeleton, add, bark, card, cone, cross, crown_box, crowned,
                                 dot, ellipsoid, mix, noise, normalize, number, png_chunk, ramp, relief, scale, sha256,
                                 sub, way_out, write, write_bark)

NORMALS = "--normals" in sys.argv

LEAVES, WOODLAND = (0.150, 0.246, 0.045), (0.112, 0.196, 0.038)   # the leaves' mean colour: in the picture, in the wood

# `crop`: the columns of the leaves' picture that hold any leaf. `middle`: how high in the crown the point is from which
# the leaves' normals point away; it is low, so that most of them look up. `fill`: how large the stand-in's ball is, as
# a share of the crown's box, so that it covers as much of the screen as LOD1 does. `proxy` is for `write`.
BIRCH = dict(name="BirchTree", seed=17, crop=(306 / 1024, 723 / 1024), middle=0.12, fill=0.97, proxy="ball on a trunk",
             pictures={"Leaf": "birch.png", "Bark": "birchbark.png"},
             tint=tuple(w / l for w, l in zip(WOODLAND, LEAVES)),
             colours={"Bark": (0.58, 0.55, 0.49), "Far": WOODLAND})   # Bark: the mean of the white
HEIGHT = 15.0                            # metres
DOWN = (0.0, -1.0, 0.0)


# --- Which part of the bark's picture is where on the tree ------------------------------------------------------
# One picture holds all the barks of a birch, one above the other. At its foot is the black, cracked cork that a trunk
# has near the ground. Then comes the white, which can follow on itself: a trunk wears it again and again, to the top.
# Above that it turns into the brown of a twig, and stays brown to the picture's upper edge. A trunk is white where it
# is thick and brown where it is thin, and so is every bough.

FOOT_ROWS, RUN = 416, 448                # rows of texels: the foot's, and the white's, after which it begins anew
CHANGE, TWIG = 880, 984                  # the rows, from the bottom, where the white begins to turn brown, and is brown
WIDE, HIGH = 0.96, 2.56                  # metres: the piece of bark in the picture, on the trunk at a man's height
FOOT_TOP = 1.15                          # metres: so high the foot reaches on the trunk
WHITE_AT, BROWN_AT = 0.020, 0.010        # metres: with this radius a branch is still white; with this one it is brown

# Under every bough a birch has a black mark, like a moustache. Each round of the white has four of them, and the boughs
# leave the trunk where they are. Boughs want to stand at the golden angle, a turn of 0.382 after the last one. Four of
# them are not a whole number of turns: so the picture winds round the trunk on its way up, by what is missing.
TURN = GOLDEN / (2.0 * math.pi)
SPIRAL = 2.0 - 4.0 * TURN                # turns round the trunk for each round of the white
MARKS = [(up, (0.05 + TURN * k + SPIRAL * up + further) % 1.0)     # how far up in the white, how far across the picture
         for k, up, further in ((0, 0.145, 0.01), (1, 0.350, -0.03), (2, 0.655, 0.025), (3, 0.865, 0.02))]


def girth(h):
    """The trunk's radius at a height, without the swelling of its foot. All in metres."""
    return 0.166 * max(0.0, 1.0 - h / (HEIGHT + 0.2)) ** 0.85


# For every centimetre above the foot, how many rounds of the white have gone by. On a thin stem they are shorter, but
# not by as much as it is thin.
CLIMB = [0.0]
while FOOT_TOP + 0.01 * len(CLIMB) < HEIGHT:
    CLIMB.append(CLIMB[-1] + 0.01 / (HIGH * RUN / BARK_H)
                 * math.sqrt(WIDE / (2.0 * math.pi * girth(FOOT_TOP + 0.01 * len(CLIMB)))))


def rounds_at(h):
    """How many rounds of the white lie below a height on the trunk."""
    x = max(0.0, min(len(CLIMB) - 1.001, 100.0 * (h - FOOT_TOP)))
    return CLIMB[int(x)] + (CLIMB[int(x) + 1] - CLIMB[int(x)]) * (x % 1.0)


def height_at(rounds):
    """The same the other way round."""
    i = max(1, min(len(CLIMB) - 1, bisect_left(CLIMB, rounds)))
    return FOOT_TOP + 0.01 * (i - 1 + (rounds - CLIMB[i - 1]) / (CLIMB[i] - CLIMB[i - 1]))


# --- Growing ----------------------------------------------------------------------------------------------------

class Branch(Limb):
    """A limb that knows how thick it is: `radius` where it begins, and nothing at its tip."""

    def __init__(self, parent, place, sections, radius):
        super().__init__(parent.level + 1 if parent else 0, sections, 0, parent)
        self.place, self.radius, self.long = place, radius, self.step * (len(sections) - 1)

    def thick(self, far):
        return self.radius * max(0.0, 1.0 - far / self.long) ** 0.75 if self.parent else girth(far)

    def where(self, radius):
        """How far along it is as thin as that; 0 if it is never thicker."""
        return self.long * (1.0 - min(1.0, radius / self.radius) ** (1.0 / 0.75))


def aim(direction, spin=0.0):
    """A frame whose axis points along `direction`, turned about that by `spin`."""
    axis = normalize(direction)
    side = normalize(cross(axis, (0.0, 0.0, 1.0) if abs(axis[2]) < 0.8 else UP))
    return Frame(side, axis, cross(side, axis)).turned(axis, spin)


def line(point, frame, length, pieces, pitch, sway, rng):
    """A branch's sections: `pieces` equal pieces, from `point` on. How steeply it points at each is said by `pitch`, a
    function of the way along it (0 to 1), in degrees above the level. `sway`: how far it wanders aside, in radians."""
    sections = []
    for i in range(pieces + 1):
        rise = math.radians(max(-88.0, min(88.0, pitch(i / pieces))))
        frame = frame.toward(UP, rise - math.asin(max(-1.0, min(1.0, frame.axis[1]))))
        sections.append((point, frame, 0.0))
        point = add(point, scale(frame.axis, length / pieces))
        frame = frame.turned(UP, rng.uniform(-sway, sway))
    return sections


def trunk_line(rng):
    """The trunk's sections, one every quarter of a metre: three waves on top of each other make it a little crooked."""
    waves = [(size, 2.0 * math.pi / long, rng.uniform(0.0, 2.0 * math.pi), rng.uniform(0.0, 2.0 * math.pi))
             for size, long in ((0.13, 12.0), (0.035, 4.6), (0.010, 2.1))]

    def middle(h):
        return (sum(size * (math.sin(k * h + a) - math.sin(a)) for size, k, a, b in waves), h,
                sum(size * (math.sin(k * h + b) - math.sin(b)) for size, k, a, b in waves))
    return [(middle(0.25 * i), aim(sub(middle(0.25 * i + 0.1), middle(0.25 * i - 0.1))), 0.0) for i in range(61)]


def below_top(point, frame, size):
    """The size of a leaf card, or less if it would reach higher than the trunk's tip: that is the tree's height."""
    half = max(0.5 - BIRCH["crop"][0], BIRCH["crop"][1] - 0.5)
    up = max(0.0, frame.axis[1]) + half * max(abs(frame.side[1]), abs(frame.front[1]))   # its highest corner, at size 1
    return min(size, max(0.0, HEIGHT - point[1]) / max(up, 1e-6))


class Crown:
    """The birch while it grows: its limbs, each after the one that carries it, and its leaf cards, as (point, frame,
    size). Each part of the crown has a `size` for its cards, and `hang`: how much its twigs hang down, 0 to 1."""

    def __init__(self, rng):
        self.rng, self.leaves = rng, []
        trunk = Branch(None, None, trunk_line(rng), 0.0)
        trunk.step, trunk.long = 0.25, HEIGHT                # it is measured by its height
        self.limbs = [trunk]

    def strand(self, point, out, cards, size, hang):
        """A thin twig that leaves along `out` and hangs down: leaf cards, each from the tip of the one before it."""
        rng, axis = self.rng, normalize(add(scale(out, 1.0 - hang), scale(DOWN, hang)))
        for _ in range(cards):
            axis = normalize(add(axis, (rng.uniform(-0.2, 0.2), rng.uniform(-0.1, 0.1), rng.uniform(-0.2, 0.2))))
            frame = aim(axis, rng.uniform(0.0, math.pi))
            long = below_top(point, frame, size * rng.uniform(0.75, 1.25))
            if long < 0.1:
                break
            self.leaves.append((point, frame, long))
            point = add(point, scale(axis, long))
            axis = normalize(add(axis, scale(DOWN, 0.9 * hang)))

    def strands(self, limb, start, gap, hang, longer, size):
        """Strands along a branch from `start` of the way on, one every `gap` metres, and one from its tip. `longer`:
        how likely it is that one has a second card; a third is less likely."""
        rng, far = self.rng, start * limb.long + gap * self.rng.random()
        while far < limb.long - 0.3 * gap:
            point, frame, _ = limb.at(far)
            around = rng.uniform(0.0, 2.0 * math.pi)
            out = add(scale(frame.side, math.cos(around)), scale(frame.front, math.sin(around)))
            out = add(scale(frame.axis, 0.8), out)
            if rng.random() < 0.2:                           # some stand up, or the branch would have a smooth back
                self.strand(point, normalize(add(out, scale(UP, 0.9))), 1, 0.85 * size, 0.1)
            else:
                cards = 1 + (rng.random() < longer) + (rng.random() < 0.4 * longer)
                self.strand(point, normalize(out), cards, size, hang * rng.uniform(0.6, 1.12))
            far += gap * rng.uniform(0.7, 1.3)
        self.strand(limb.sections[-1][0], limb.sections[-1][1].axis, 1 + (rng.random() < longer), size, 0.6 * hang)

    def bough(self, h, angle, share):
        """A bough, which comes out of the trunk at the height h, `share` of the way up the crown; and all that it
        carries. It rises steeply, keeps on for a third of its length, and then its own weight bends it down."""
        rng, trunk, thick = self.rng, self.limbs[0], girth(h)
        reach = 0.16 + 3.5 * min(1.0, 0.5 + 1.4 * share) * (1.0 - share ** 2.0) ** 1.1     # widest at a third of it
        first = 46.0 + 18.0 * share + rng.uniform(-7.0, 7.0)                               # degrees above the level
        slope = math.tan(math.radians(first))
        length = min(reach * rng.uniform(0.76, 1.14), 0.9 * (HEIGHT - h) / math.sin(math.radians(first)))
        fall = (52.0 + 34.0 * min(1.0, length / 3.0)) * (1.0 - 0.7 * ramp(0.55, 1.0, share)) * rng.uniform(0.6, 1.15)
        hang, size = 0.82 - 0.50 * ramp(0.5, 1.0, share), 0.48 - 0.22 * ramp(0.6, 1.0, share)

        def pitch(t):
            return first + 6.0 * math.sin(math.pi * min(1.0, 2.0 * t)) - fall * ramp(0.36, 1.12, t)
        place = h - 0.012 - thick * slope                    # its line begins in the middle of the trunk
        foot, frame, _ = trunk.at(place)
        out = add(scale(frame.side, math.cos(angle)), scale(frame.front, math.sin(angle)))
        sections = line(foot, aim(add(out, scale(UP, slope))), length, max(3, round(length / 0.45)), pitch, 0.12, rng)
        bough = Branch(trunk, place, sections, min(0.0095 * length + 0.003, 0.42 * thick))
        self.limbs.append(bough)
        count = round(1.6 + 2.5 * length) if length > 0.5 else 0
        for k in range(count):                               # its branches: to the left and to the right by turns
            t = 0.27 + 0.70 * (k + rng.random()) / count
            point, frame, _ = bough.at(t * bough.long)
            over = normalize(sub(UP, scale(frame.axis, dot(UP, frame.axis))))
            aside = scale(cross(frame.axis, over), 1.0 if k % 2 else -1.0)
            wide, roll = math.radians(rng.uniform(36.0, 60.0)), math.radians(rng.uniform(-20.0, 45.0))
            aside = add(scale(aside, math.cos(roll)), scale(over, math.sin(roll)))
            way = add(scale(frame.axis, math.cos(wide)), scale(aside, math.sin(wide)))
            long = max(0.25, min(1.3, 0.44 * length * (1.08 - 0.62 * t) * rng.uniform(0.75, 1.25)))
            begin, end = math.degrees(math.asin(way[1])), -rng.uniform(15.0, 70.0) * hang / 0.8
            sections = line(point, aim(way), long, 3 if long > 0.8 else 2,
                            lambda s: begin + (end - begin) * s ** 1.2, 0.14, rng)
            thin = min(0.006 * long + 0.0022, 0.6 * bough.thick(t * bough.long))
            branch = Branch(bough, t * bough.long, sections, thin)
            self.limbs.append(branch)
            self.strands(branch, 0.2, 0.195, hang, 0.55 * hang, size)
        self.strands(bough, 0.42 if count else 0.15, 0.21, hang, 0.5 * hang, size)


def grow(rng):
    """The birch. Its boughs come from mark to mark up the trunk. Below the crown the marks are what dead boughs have
    left behind, and so are some in it: a quarter at its foot, half at its top. Which ones, the root of 2 says: its
    multiples leave gaps without any order."""
    tree, crown, n = Crown(rng), 3.5, 4 * int(rounds_at(3.5))
    while height_at(n // 4 + MARKS[n % 4][0]) < HEIGHT - 0.35:
        up, turn = MARKS[n % 4]
        h, angle = height_at(n // 4 + up), 2.0 * math.pi * (turn - SPIRAL * (n // 4 + up))
        n += 1
        share = (h - crown) / (HEIGHT - crown)               # how high in the crown it is, 0 to 1
        if h >= crown and math.sqrt(2.0) * n % 1.0 <= 0.75 - 0.25 * share:
            tree.bough(h, angle, share)
    tree.strands(tree.limbs[0], 0.95, 0.075, 0.15, 0.0, 0.27)    # and the last of the trunk is a twig itself
    return tree.limbs, tree.leaves


# --- The wood ---------------------------------------------------------------------------------------------------

ROOTS = dict(foot=(0.05, 0.16, 0.42, 0.05),       # see `wood` in make_horizon_plants.py
             spokes=[(0, 0.9), (24, 1.0), (58, 0.0), (90, 0.5), (118, 0.9), (150, 0.0), (180, 0.35), (206, 1.0),
                     (238, 0.1), (268, 0.0), (296, 1.0), (330, 0.25)])
COLLAR = 0.5                             # how much thicker a branch is where it comes out of the bark
SLANT = 0.38 / BARK_W                    # turns for each row: so a bough's strip of the picture misses the next marks


def trunk_rings():
    """The rings of the trunk: for each its height, how far the picture has turned there, and which row of it is there.
    The row is given twice, for what is below the ring and what is above it: at the end of each round of the white the
    picture jumps back to where the white began."""
    rounds = int(rounds_at(HEIGHT))
    while girth(height_at(rounds)) < WHITE_AT:
        rounds -= 1
    rings = [(h, 0.0, row, row) for h, row in ((-1.0, 60), (-0.3, 34), (0.0, 6), (0.12, 48), (0.3, 112), (0.6, 220),
                                               (FOOT_TOP, FOOT_ROWS))]
    for half in range(1, 2 * rounds + 1):                    # two for each round
        rows = (FOOT_ROWS + RUN // 2,) * 2 if half % 2 else (FOOT_ROWS + RUN, FOOT_ROWS)
        rings.append((height_at(0.5 * half), SPIRAL * 0.5 * half, *rows))
    top, turned = rings[-1][:2]                              # from here on it goes up into the brown
    rings[-1] = top, turned, FOOT_ROWS + RUN, FOOT_ROWS + RUN
    return rings + [(top + (HEIGHT - top) * t, turned, row, row)
                    for t, row in ((0.3, CHANGE + 40), (0.62, TWIG + 6), (0.8, TWIG + 26), (1.0, TWIG + 8))]


def branch_rings(limb, rng):
    """The same for a branch: a ring where it comes out of the bark, a second one for the end of its collar, and one for
    each section. It wears the picture forward and back again round itself, so that there is no seam: a strip of it that
    begins in one of the black marks if the branch is thick enough to be white, and ends in the brown."""
    out, limb.carrier = way_out(limb)
    r = limb.thick(out)
    places = [out] + [limb.step * i for i in range(1, len(limb.sections)) if limb.step * i > out + 0.02]
    if r > 0.007:
        places.insert(1, out + (0.8 if places[1] > out + 1.5 * r else 2.2) * r)
        places.sort()
    white, brown = max(out, limb.where(WHITE_AT)), max(out, limb.where(BROWN_AT))
    limb.strip = rng.random(), math.pi * r / WIDE            # where round the picture it begins, and how wide it is
    lowest = CHANGE - (white - out) / (HIGH / BARK_H)
    if white - out > 0.12:                                   # the mark over which the white is as long as it has to be
        def misfit(mark):
            return abs(math.log((CHANGE - FOOT_ROWS - RUN * mark[0]) / (CHANGE - lowest)))
        up, turn = min(MARKS, key=misfit)
        limb.strip, lowest = (turn, limb.strip[1]), FOOT_ROWS + RUN * up - 7.0

    def row(far, i):
        if far < white:
            return lowest + (CHANGE - lowest) * (far - out) / (white - out)
        if far < brown:
            return CHANGE + (TWIG + 4 - CHANGE) * min(1.0, (WHITE_AT - limb.thick(far)) / (WHITE_AT - BROWN_AT))
        return TWIG + (8 if i % 2 else 28)                   # to and fro in the brown
    rows = [row(far, i) for i, far in enumerate(places)]
    return [(far, SLANT * (min(CHANGE, row) - lowest), row, row) for far, row in zip(places, rows)]


def set_rings(limb, rng):
    """What `bark` wants to know of a limb, and `tube`: where the picture lies."""
    places = branch_rings(limb, rng) if limb.parent else trunk_rings()
    limb.dress = [place[1:] for place in places]
    for far, *_ in places:
        middle, frame, _ = limb.at(min(far, limb.long - 1e-6))
        radius = limb.thick(max(far, 0.0)) if far < limb.long - 1e-6 else 0.0
        if limb.parent:
            radius *= 1.0 + COLLAR * math.exp((places[0][0] - far) / (0.9 * limb.thick(places[0][0])))
        limb.rings.append((middle, frame, radius, far))
    limb.around, limb.u, limb.v, limb.per_metre = 1, 0.0, 0.0, 0.0     # `bark` counts how far round a point is, no more


def tube(mesh, limb, sides, keep, drawn):
    """A limb's tube, as `bark` makes it, and then its texture coordinates. Where the picture jumps back, the points of
    a ring are needed twice: with one row for the triangles below, and with another for those above."""
    first, wood = len(mesh.points), len(mesh.triangles)
    bark(mesh, "BirchTreeBark", ROOTS, limb, sides, keep, drawn)
    for j, i in enumerate(keep):
        turned, below, above = limb.dress[i]
        ring = range(first + j * (sides + 1), first + (j + 1) * (sides + 1))
        for n in ring:
            u = mesh.uvs[n][0]
            u = turned + (limb.strip[0] + limb.strip[1] * abs(2.0 * u - 1.0) if limb.parent else u)
            mesh.uvs[n] = (u, below / BARK_H)
        if above != below and i != keep[-1]:
            twin = {n: mesh.vertex(mesh.points[n], mesh.normals[n], (mesh.uvs[n][0], above / BARK_H)) for n in ring}
            for t in range(wood + 2 * sides * j, wood + 2 * sides * (j + 1)):
                mesh.triangles[t] = tuple(twin.get(corner, corner) for corner in mesh.triangles[t])


# --- Levels -----------------------------------------------------------------------------------------------------

def mesh_birch(limbs, leaves, centre, coarse):
    """LOD0, or LOD1 (`coarse`): the wood, and the leaf cards. LOD1 has fewer rings and three sides to a branch, and of
    the cards every fourth, larger, so that they still fill the crown."""
    mesh, drawn = Mesh(), {}
    for limb in limbs:
        n, thick = len(limb.rings), limb.rings[0][2]
        keep, sides = list(range(n)), 5 if thick > 0.026 else 4 if thick > 0.014 else 3
        if limb.parent is None:
            sides = len(ROOTS["spokes"])
            if coarse:                                       # the picture's jumps have to stay
                jumps = {i for i, (_, below, above) in enumerate(limb.dress) if below != above}
                keep = sorted(jumps | {0, 2, 4, 6, n - 5, n - 3, n - 1})
        elif coarse:
            keep, sides = sorted({0, *range(2, n - 1, 2), n - 1}) if limb.level == 1 else [0, n - 1], 3
        tube(mesh, limb, sides, keep, drawn)
    for index, (point, frame, size) in enumerate(leaves):
        if BARE or coarse and index % 4:
            continue
        first = len(mesh.points)
        size = below_top(point, frame, 1.78 * size) if coarse else size
        card(mesh, "BirchTreeLeaf", point, frame, size, True, BIRCH["crop"])
        crowned(mesh, first, centre)
    return mesh


def stand_in(low, high):
    """LOD2: a ball stretched to the crown, on a trunk with a black foot."""
    mesh, centre = Mesh(), mix(low, high, 0.5)
    for r0, r1, y0, y1, row0, row1 in ((0.20, 0.15, -1.0, 0.9, 20, 300),
                                       (0.15, 0.09, 0.9, centre[1], FOOT_ROWS + 40, FOOT_ROWS + RUN - 40)):
        first = len(mesh.points)
        cone(mesh, "BirchTreeBark", r0, r1, y0, y1, 4)
        for n in range(first, len(mesh.points)):             # its lower ring first, of five points
            mesh.uvs[n] = (0.5 * mesh.uvs[n][0], (row0 if n < first + 5 else row1) / BARK_H)
    ellipsoid(mesh, "BirchTreeFar", centre, scale(sub(high, low), 0.5 * BIRCH["fill"]), 4, 7)
    return mesh


# --- The bark's picture -----------------------------------------------------------------------------------------
# It is painted as the oak's is: how high the bark is at every texel, and which colour is there; and `relief` makes it
# dark where little of the sky is seen. `noise` gives fields of numbers that fit onto themselves at the picture's edges;
# those of the white are asked for rows that begin anew after RUN of them. Rows are counted from the bottom.

DEEP = 0.025                             # metres: how high the bark is where its height is 1
LEAN = SPIRAL * BARK_W / RUN             # texels for each row: the picture winds round the trunk, and so what stands
#                                          upright there leans here

PAPER, GREY, CREAM, PINK = (0.655, 0.628, 0.565), (0.40, 0.387, 0.360), (0.60, 0.525, 0.42), (0.53, 0.385, 0.27)
SLIT, RIM = (0.075, 0.057, 0.045), (0.27, 0.215, 0.16)
CORK, PALE, CRACK = (0.050, 0.043, 0.037), (0.135, 0.124, 0.110), (0.0085, 0.0070, 0.0060)
SKIN, DARK_SKIN, WART = (0.150, 0.070, 0.044), (0.066, 0.030, 0.021), (0.34, 0.26, 0.20)


def along(points, x):
    """The value at x of straight lines through `points`, each (x, value); the first and the last go on level."""
    for (a, p), (b, q) in zip(points, points[1:]):
        if x < b:
            return p + (q - p) * max(0.0, x - a) / (b - a)
    return points[-1][1]


def slits(rng):
    """The fine dark lines across the white, through which the bark breathes: for each row of the white and each texel,
    how dark it is there; and how light, because a slit has lips."""
    dark, light = [[0.0] * BARK_W for _ in range(RUN)], [[0.0] * BARK_W for _ in range(RUN)]

    def slit(x, row, long, thick, strong):
        slope, bow, phase = rng.uniform(-0.035, 0.035), rng.uniform(-1.3, 1.3), rng.uniform(0.0, 2.0 * math.pi)
        for i in range(-int(0.5 * long), int(0.5 * long) + 1):
            s = 2.0 * i / (long + 1.0)
            half = 0.5 * thick * (1.0 - s * s) ** 0.6 * (1.0 + 0.25 * math.sin(0.45 * i + phase))
            middle = row + slope * i + bow * s * s + 0.4 * math.sin(0.22 * i + phase)
            for r in range(int(middle - half - 2.5), int(middle + half + 3.5)):
                d, a, b = abs(r + 0.5 - middle) - half, r % RUN, int(x + i) % BARK_W
                lip = strong * (0.8 if r + 0.5 > middle else 0.5) * (1.0 - abs(d - 1.0)) * (1.0 - s * s)
                dark[a][b] = max(dark[a][b], strong * min(1.0, 0.5 - d))
                light[a][b] = max(light[a][b], lip)

    for _ in range(215):
        x, row, strong = rng.uniform(0.0, BARK_W), rng.uniform(0.0, RUN), rng.uniform(0.4, 1.0)
        long = min(56.0, rng.lognormvariate(3.0, 0.5))                     # texels: 2 to 10 cm
        for _ in range(1 if rng.random() < 0.62 else rng.randrange(2, 5)):    # some have others beside them
            long = max(9.0, long)
            slit(x, row, long, (0.95 + 0.022 * long) * rng.uniform(0.75, 1.3), strong)
            x, row = x + 0.5 * long + rng.uniform(4.0, 16.0), row + rng.uniform(-1.5, 1.5)
            long = min(56.0, long * rng.uniform(0.5, 1.4))
            x += 0.5 * long
    return dark, light


def black_places(rng):
    """Where the white has burst and black cork shows: above 0 inside, below 0 outside, down to -1. Near the ground
    these are diamonds, which grow into each other further down; higher up, the marks under the boughs. Two more fields:
    the folds over the marks, which are lines, and the soot under them."""
    black, folds, soots = ([[empty] * BARK_W for _ in range(BARK_H)] for empty in (-1.0, 0.0, 0.0))

    def put(field, x0, row0, wide, high, lean, value):
        for row in range(max(0, int(row0 - high)), min(BARK_H, int(row0 + high) + 1)):
            middle = x0 + lean * (row - row0)
            for x in range(int(middle - wide), int(middle + wide) + 1):
                field[row][x % BARK_W] = max(field[row][x % BARK_W], value(x - middle, row - row0))

    for j in range(-1, 10):                                  # diamonds, in rows; each between two of the row below
        for i in range(6):
            up, big = 44.0 * j + rng.uniform(-10.0, 10.0), rng.uniform(0.62, 1.28)
            wide = big * along([(0, 90), (130, 52), (240, 38), (330, 25), (410, 12), (470, 6)], up)
            high = math.sqrt(big) * along([(0, 75), (240, 46), (400, 30), (470, 18)], up)
            up = min(up, FOOT_ROWS - 3.0 - 1.3 * high - rng.uniform(0.0, 40.0))     # none in what follows on itself
            if up < 330.0 or rng.random() < 0.7:
                x = BARK_W * (i + 0.5 * (j % 2)) / 6.0 + rng.uniform(-13.0, 13.0)
                put(black, x, up, 1.2 * wide, 1.2 * high, 0.0, lambda x, y: 1.0 - abs(x) / wide - abs(y) / high)

    # A mark is an arch of two arms, with a corner of black under it. No two are of one size.
    for (up, turn), size, corner in zip(MARKS, (1.0, 0.74, 1.12, 0.88), (0.7, 1.5, 0.9, 1.3)):
        arms = size * rng.uniform(54.0, 74.0), size * rng.uniform(54.0, 74.0)
        drop, thick = size * rng.uniform(24.0, 36.0), size * rng.uniform(7.5, 10.0)

        def mark(x, y):
            s = abs(x) / arms[x > 0.0]
            if s > 1.0:
                return -1.0
            middle = -drop * s ** 1.25
            stroke = 1.0 - abs(y - middle) / (thick * (0.16 + 0.84 * (1.0 - s) ** 1.5))
            under = 0.8 - 0.8 * (middle - y) / (corner * drop * max(0.05, 1.0 - 2.4 * s)) if y < middle else -1.0
            return max(stroke, under, -1.0)

        def fold(x, y):
            s = min(1.0, abs(x) / arms[x > 0.0])
            lines = ((gap, abs(y + drop * s ** 1.25 - gap) / 1.3) for gap in (16, 22, 31))
            return 0.6 * (1.0 - s) * max(0.0, *((1.0 - d) / (1.0 + 0.07 * gap) for gap, d in lines))

        def soot(x, y):                                      # what the rain has washed out of the mark
            return 0.0 if y > 0.0 else 0.8 * (1.0 - abs(x) / 32.0) * min(1.0, (y + 58.0) / 40.0)
        row = FOOT_ROWS + up * RUN
        put(black, turn * BARK_W, row, 84.0, 60.0, LEAN, mark)
        put(folds, turn * BARK_W, row, 70.0, 50.0, LEAN, fold)
        put(soots, turn * BARK_W, row, 32.0, 58.0, LEAN, soot)
    for _ in range(9):                                       # and a few splits, which stand upright
        wide, high = rng.uniform(1.6, 3.4), rng.uniform(8.0, 19.0)
        x, row = rng.uniform(0.0, BARK_W), rng.uniform(FOOT_ROWS + 20.0, FOOT_ROWS + RUN - 20.0)
        put(black, x, row, wide, high, LEAN, lambda x, y: 0.9 - abs(x) / wide - abs(y) / high)
    return black, folds, soots


def birch_bark():
    """How high the bark is at every texel of its picture, and which colour it has there (linear): two lists of rows,
    from the top."""
    rng = random.Random(6)
    (dark, light), (black, folds, soots) = slits(rng), black_places(rng)
    # The white's fields: patches, bands and streaks across; where it is cream; how far a torn edge reaches to a side.
    patches, bands, streaks = noise(rng, 4, 5, 3), noise(rng, 5, 80, 3, 0.65), noise(rng, 20, 224, 2)
    creams, tears = noise(rng, 6, 12, 3), noise(rng, 16, 180, 3, 0.7)
    # The others': grain, a rough edge, lumps, on which side the cork reaches higher, two that make its cracks crooked,
    # and the fibres of young bark.
    grains, roughs, lumps, sides = (noise(rng, 512, 1024), noise(rng, 70, 200, 3, 0.6), noise(rng, 100, 220, 2),
                                    noise(rng, 3, 2, 2))
    jags, jogs, fibres = noise(rng, 40, 90, 3, 0.6), noise(rng, 40, 90, 3, 0.6), noise(rng, 180, 60, 2)
    blocks, crumbs = Cells(rng, 15, 24, 3.6), Cells(rng, 40, 70, 3.4)       # the cork's cracks, the coarse and the fine
    # Where the outermost skin has come off in a strip: its first row, how high it is, its middle, half its length, and
    # how red the skin under it is.
    strips = [(rng.uniform(0.0, RUN), rng.uniform(5.0, 13.0), rng.uniform(0.0, BARK_W), rng.uniform(40.0, 95.0),
               rng.random()) for _ in range(12)]

    def white(x, p, here, patch, band, streak, cream, tear, fibre, grain, slit, lip, soot):
        """The white, without what is black in it: height and colour. `p`: its row; `here`: the strips in that row."""
        grey = max(0.72 * ramp(-0.05, 0.7, patch + 0.55 * band), soot * ramp(-0.5, 0.5, band + 0.5 * fibre))
        colour = mix(mix(PAPER, GREY, grey), CREAM, 0.6 * ramp(0.05, 0.75, cream + 0.35 * band))
        tone, h = 1.0 + 0.11 * band + 0.07 * streak + 0.045 * grain, 0.012 * band + 0.010 * streak
        for first, high, middle, half, red in here:
            up, inside = (p - first) % RUN, half - abs((x - middle + 256.0) % BARK_W - 256.0) + 26.0 * tear
            low, high = 1.8 * tear, high + 1.8 * streak
            if inside > 0.0 and low < up < high:
                inside = min(1.0, inside / 5.0)
                colour, h = mix(colour, mix(CREAM, PINK, red), 0.6 * inside), h - 0.03 * inside
                if up > high - 1.4:                          # the skin above it stands off a little
                    tone *= 1.0 - 0.45 * inside
                elif up < low + 1.2:
                    tone *= 1.0 + 0.10 * inside
        return h - 0.035 * slit + 0.012 * lip, scale(mix(colour, SLIT, 0.95 * slit), tone * (1.0 + 0.10 * lip))

    def cork(x, y, jag, jog, rough, lump, patch, grain, open_):
        """The black cork: height and colour. `open_`: how deep its cracks are, 1 in the foot."""
        px, py = x * BARK_WIDE / BARK_W + 0.010 * jag, y * BARK_HIGH / BARK_H + 0.036 * jog      # as Cells measures
        _, wall, upright, luck = blocks.ask(px, py / blocks.long)
        crumb = crumbs.ask(px + 0.004 * jog, py / crumbs.long + 0.004 * jag)[1]
        wide = (0.0065 + 0.004 * luck) * (0.35 + 0.65 * ramp(0.15, 0.75, upright))        # a crack that lies is narrow
        deep, fine = open_ * (1.0 - ramp(0.0005, wide, wall)), 1.0 - ramp(0.0002, 0.0026, crumb)
        h = 0.22 - 0.92 * deep - 0.30 * fine * (1.0 - deep) + 0.13 * lump
        colour = mix(CORK, PALE, 0.8 * ramp(0.05, 0.40, h) * ramp(-0.5, 0.7, rough + lump + 0.4 * patch))
        return h, scale(mix(colour, CRACK, max(deep, 0.75 * fine)), 1.0 + 0.10 * grain + 0.25 * lump)

    heights, colours = [], []
    for y in range(BARK_H):
        row = BARK_H - 1 - y
        p = (row - FOOT_ROWS) % RUN
        again, brown, foot = p * BARK_H / RUN, ramp(CHANGE + 16, TWIG, row), row < FOOT_ROWS
        here = [strip for strip in strips if (p - strip[0]) % RUN < strip[1] + 4.0]
        fields = (patches(again), bands(again), streaks(again), creams(again), tears(again), fibres(y), grains(y),
                  dark[p], light[p], black[row], folds[row], soots[row], roughs(y), lumps(y), sides(y), jags(y),
                  jogs(y))
        heights.append([])
        colours.append([])
        for x, (patch, band, streak, cream, tear, fibre, grain, slit, lip, burst, fold, soot, rough, lump, side, jag,
                jog) in enumerate(zip(*fields)):
            slit = max(slit, fold)
            h, colour = white(x, p, here, patch, band, streak, cream, tear, fibre, grain, slit, lip, soot)
            if brown > 0.0:                                  # the white is torn into strips, and gone
                skin = mix(SKIN, DARK_SKIN, min(1.0, 1.1 * brown + 0.25 * patch))
                skin = scale(skin, 1.0 + 0.16 * band + 0.10 * fibre)
                if slit > 0.35:
                    skin = mix(skin, WART, 0.8 * slit)       # on young bark the slits are pale
                colour = mix(colour, skin, ramp(0.38, 0.62, brown + 0.30 * tear + 0.10 * streak))
            if burst > -0.9 or row < 205:
                if foot:                                     # near the ground all is black, on one side higher up
                    burst += 0.36 * side * ramp(0.0, 200.0, row) + 2.0 * ramp(205.0, 85.0, row)
                burst += 0.34 * rough + 0.30 * tear          # and its edge is ragged, most of all to the sides
            if burst > -0.12:
                deep, black_ = cork(x, y, jag, jog, rough, lump, patch, grain, 1.0 if foot else 0.45)
                cover = ramp(-0.02, 0.10, burst)
                colour = mix(mix(colour, RIM, 0.75 * ramp(-0.12, -0.02, burst)), black_, cover)
                h += (deep - h) * cover
            heights[-1].append(h)
            colours[-1].append(colour)
    return heights, colours


def lit_bark(heights, colours):
    """The rows of the picture: the colours, darker where the bark is deep. Each row is let go when it is done: half a
    million colours twice are much for one small script."""
    for y, tones in enumerate(relief(heights)):
        row, colours[y] = colours[y], None
        yield [scale(colour, tone) for colour, tone in zip(row, tones)]


def bark_normals(heights):
    """The bark's true normals, from the heights that its picture is painted from. On the trunk, at a man's height, the
    picture is 0.96 m wide and 2.56 m high (WIDE and HIGH). A height of 1 is 2.5 cm (DEEP), and from the highest ridge
    to the bottom of the deepest crack it is 2.9 cm. Red is along u, green up the picture; each is 0.5 + 0.5 times the
    normal's part."""
    rgba, across, up = bytearray(), 0.5 * DEEP * BARK_W / WIDE, 0.5 * DEEP * BARK_H / HIGH
    for y, row in enumerate(heights):
        for x, (above, below) in enumerate(zip(heights[y - 1], heights[(y + 1) % BARK_H])):
            normal = normalize(((row[x - 1] - row[(x + 1) % BARK_W]) * across, (below - above) * up, 1.0))
            rgba += bytes([*(round(127.5 + 127.5 * n) for n in normal), 255])
    return rgba


# --- The leaves' picture ----------------------------------------------------------------------------------------
# A twig with some 80 leaves, for a card that is half a metre high: its foot at the bottom, its tip at the top. Every
# leaf is painted for itself, those behind the twig first. A leaf is a rhombus with a long tip and teeth on teeth. Its
# two halves are folded a little, so that one is lighter than the other; its ribs run to the teeth. Some leaves shine,
# some let the light through, and of some one sees the pale underside. What lies under a leaf is darker, and has its
# shadow.

LEAF = 1024                              # texels, up and across
SUNNY, CLEAR, SHADY, UNDER = (0.112, 0.225, 0.030), (0.240, 0.400, 0.042), (0.050, 0.115, 0.019), (0.190, 0.285, 0.115)
GLOSS, RIB = (0.38, 0.47, 0.38), (0.085, 0.085, 0.038)
WOOD, YOUNG, STALK = (0.085, 0.040, 0.026), (0.150, 0.085, 0.040), (0.170, 0.190, 0.050)


def clouds(rng, n):
    """Smooth random numbers, -1 to 1, on a square of 256 x 256 texels that repeats, from a grid of n x n."""
    grid = [[rng.uniform(-1.0, 1.0) for _ in range(n)] for _ in range(n)]
    ways = [(int(x), (int(x) + 1) % n, ramp(0.0, 1.0, x % 1.0)) for x in (n * i / 256.0 for i in range(256))]
    lines = [[p + (q - p) * t for p, q in zip(grid[a], grid[b])] for a, b, t in ways]
    return [[row[a] + (row[b] - row[a]) * t for a, b, t in ways] for row in lines]


def half_width(t):
    """How wide half a leaf is, t of the way from its foot to its tip: 1 where it is widest."""
    if not 0.0 < t < 1.0:
        return 0.0
    return 1.0 - (1.0 - t / 0.28) ** 1.7 if t < 0.28 else (1.0 - ((t - 0.28) / 0.72) ** 1.5) ** 1.5


def texels(ends, spread):
    """The texels of the picture that lie within `spread` of the box round two points."""
    xs, ys = [e[0] for e in ends], [e[1] for e in ends]
    for y in range(max(0, int(min(ys) - spread)), min(LEAF, int(max(ys) + spread) + 1)):
        for x in range(max(0, int(min(xs) - spread)), min(LEAF, int(max(xs) + spread) + 1)):
            yield x, y


class Canvas:
    """The picture while it is painted: red, green and blue (linear), and how much of each texel is covered."""

    def __init__(self, rng):
        self.rgb = [array("f", bytes(4 * LEAF * LEAF)) for _ in range(3)]
        self.cover = array("f", bytes(4 * LEAF * LEAF))
        self.rng, self.fields = rng, (clouds(rng, 10), clouds(rng, 48), clouds(rng, 110))

    def lay(self, i, colour, cover):
        """A colour over what is there already."""
        under = self.cover[i]
        whole = cover + under * (1.0 - cover)
        for channel, c in zip(self.rgb, colour):
            channel[i] += (c - channel[i]) * (cover / whole)
        self.cover[i] = whole

    def stem(self, a, b, r0, r1, colour0, colour1):
        """A round piece of wood from a to b, r0 texels thick at a and r1 at b, lighter on one side."""
        dx, dy = b[0] - a[0], b[1] - a[1]
        long = math.hypot(dx, dy)
        for x, y in texels((a, b), max(r0, r1) + 1.5):
            px, py = x + 0.5 - a[0], y + 0.5 - a[1]
            t = max(0.0, min(1.0, (px * dx + py * dy) / (long * long)))
            d, r = math.hypot(px - t * dx, py - t * dy), r0 + (r1 - r0) * t
            if d < r + 0.5:
                q, side = d / max(r, 0.7), (px * dy - py * dx) / long / max(r, 0.7)
                colour = scale(mix(colour0, colour1, t), 1.0 - 0.35 * min(1.0, q * q) + 0.22 * side)
                self.lay(y * LEAF + x, colour, min(1.0, r - d + 0.5))

    def leaf(self, foot, angle, long, seen, bend, green, lit, clear, shine):
        """One leaf, `long` texels from the `foot` of its blade to its tip, which points `angle` from upright. For its
        left and its right half: how much of its width is `seen`, and how `lit` it is. `clear`: light comes through."""
        rng, (cloud, spots, net) = self.rng, self.fields
        dx, dy, wide = math.sin(angle), -math.cos(angle), 0.385 * long
        ribs, phase, tooth, cup = rng.uniform(6.6, 7.8), rng.random(), 0.036 * long, rng.uniform(-0.18, 0.22)
        swell, stray = [rng.uniform(-0.01, 0.075) for _ in range(16)], [rng.uniform(-0.13, 0.13) for _ in range(16)]
        ox, oy, sx, sy = rng.randrange(256), rng.randrange(256), rng.uniform(4.0, 9.0), rng.uniform(7.0, 14.0)

        def place(x, y):
            """Where a texel is on the leaf: how far inside its edge (less than 0: outside), how far from foot to tip (0
            to 1), how far to the right of the middle rib, and how wide the leaf is there."""
            x, y = x + 0.5 - foot[0], y + 0.5 - foot[1]
            far = x * dx + y * dy
            t = far / long
            across = y * dx - x * dy - bend * t * far
            if not 0.0 <= t <= 1.0:
                return -math.hypot(max(-far, far - long), across), t, across, 1.0
            half, z = seen[across > 0.0], ribs * t + phase
            edge = wide * half * half_width(t)
            teeth = (z % 1.0) ** 1.4 + 0.42 * (3.0 * z % 1.0) - 0.60
            teeth *= tooth * half * ramp(0.03, 0.2, t) * ramp(1.0, 0.86, t)
            return (edge + teeth - abs(across)) * 0.82, t, across, edge

        for x, y in texels((foot, (foot[0] + dx * long, foot[1] + dy * long)), 1.1 * wide + 18.0):
            i = y * LEAF + x
            d, t, across, edge = place(x, y)
            cover = min(1.0, d / 1.5 + 0.5)
            if cover < 1.0 and self.cover[i] > 0.0:          # what is under the leaf: near it is less light, and in its
                dark = 1.0 - 0.26 * min(1.0, max(0.0, 1.0 + d / 11.0))                               # shadow less still
                dark *= 1.0 - 0.40 * min(1.0, max(0.0, 0.25 * (place(x - sx, y - sy)[0] + 2.0)))
                for channel in self.rgb:
                    channel[i] *= dark
            if cover <= 0.0:
                continue
            w, right = abs(across), across > 0.0
            q = min(1.0, w / max(edge, 1.0))                 # 0 on the middle rib, 1 at the edge
            v = ribs * (t - 0.80 * w / seen[right] / long + 0.10 * q * q) + phase + 5.0      # counts the side ribs
            n = int(v)
            v = (v + (stray[n] if right else -stray[n])) % 1.0
            wave = swell[n] * math.sin(2.0 * math.pi * v)    # between two ribs the leaf bulges
            a, b, c = (field[(y + oy) & 255][(x + ox) & 255] for field in (cloud, spots, net))
            light = lit[right] * (1.0 + wave * (1.0 - 0.4 * q)) * (0.90 + 0.18 * t) * (1.0 + cup * (q - 0.4))
            light *= 1.0 + 0.11 * a + 0.05 * b + 0.045 * c
            colour = green[0] * (1.0 + 0.12 * a + 0.05 * b) * light, green[1] * light, green[2] * light
            rib = 0.62 * (1.0 - min(v, 1.0 - v) * long / ribs / 0.8) * ramp(0.02, 0.10, t) * (1.0 - 0.65 * q)
            if rib > 0.0:                                    # dark in a leaf that the light comes through, else light
                line_ = scale(colour, 0.8) if clear else add(scale(colour, 1.12), (0.020, 0.024, 0.012))
                colour = mix(colour, line_, rib)
            middle = min(1.0, 0.8 + 1.1 * (1.0 - t) - w)
            if middle > 0.0:
                colour = mix(colour, add(green, RIB), 0.6 * middle)
            if shine:
                gloss = shine * ramp(0.05, 0.4, t) * ramp(1.0, 0.6, t) * (0.75 + 0.8 * a + 0.4 * b + 4.0 * wave)
                colour = mix(colour, GLOSS, max(0.0, min(0.8, gloss)) * (1.0 if right else 0.15))
            if d < 2.4:                                      # a thin edge is lighter
                colour = scale(colour, 1.0 + (0.16 if clear else 0.08) * (1.0 - max(d, 0.0) / 2.4))
            self.lay(i, colour, cover)


def birch_twig():
    """The twig, painted."""
    rng = random.Random(7)
    canvas, behind, front, wood = Canvas(rng), [], [], []

    def stem(t):
        wave = 15.0 * math.sin(2.0 * math.pi * t) + 7.0 * (math.sin(4.0 * math.pi * t + 0.6) - math.sin(0.6))
        return 0.5 * LEAF + wave, 1026.0 - 1012.0 * t

    def leaf(node, toward, size, young):
        """A leaf on its stalk, from `node`; it points `toward`, an angle from upright."""
        size *= rng.uniform(0.84, 1.16)
        stalk, turned = size * rng.uniform(0.20, 0.38), toward * rng.uniform(1.0, 1.25)
        foot = node[0] + math.sin(turned) * stalk, node[1] - math.cos(turned) * stalk
        luck, open_, fold = rng.random(), rng.choice((1.0, 0.97, 0.92, 0.85, 0.7, 0.5)), rng.uniform(-0.2, 0.2)
        green = SUNNY if luck < 0.45 else CLEAR if luck < 0.70 else SHADY if luck < 0.89 else UNDER
        green = scale(mix(green, CLEAR, 0.35 * young), rng.uniform(0.84, 1.2))
        green = green[0] * rng.uniform(0.88, 1.16), green[1], green[2] * rng.uniform(0.8, 1.3)
        tilt, clear = rng.choice((-1.0, 1.0)) * rng.uniform(0.03, 0.24), 0.45 <= luck < 0.70
        shine = rng.uniform(0.3, 0.7) if not clear and rng.random() < 0.18 else 0.0
        pile = behind if rng.random() < 0.45 else front
        angle, long = toward * rng.uniform(0.45, 1.0) + rng.uniform(-0.2, 0.2), size * rng.uniform(0.84, 1.0)
        seen, bend = tuple(max(0.2, min(1.0, open_ + f)) for f in (fold, -fold)), rng.uniform(-0.18, 0.18)
        pile.append((node, foot, angle, long, seen, bend, green, (1.0 - tilt, 1.0 + tilt), clear, shine))

    for k in range(21):                                      # from the foot up: to the left and to the right by turns
        t, side = 0.030 + 0.0462 * k + rng.uniform(-0.006, 0.006), -1.0 if k % 2 else 1.0
        node, young = stem(t), 0.6 * t
        if k % 3 == 1 and k < 18:                            # a side twig, with a leaf opposite
            long = (200, 235, 225, 205, 180, 130)[k // 3] * rng.uniform(0.92, 1.08)
            angle, pieces, here, by = side * rng.uniform(0.62, 0.86), max(3, round(long / 42.0)), node, side
            for j in range(pieces):
                to = here[0] + math.sin(angle) * long / pieces, here[1] - math.cos(angle) * long / pieces
                wood.append((here, to, 2.2 - 1.3 * j / pieces, 2.2 - 1.3 * (j + 1) / pieces, WOOD, YOUNG))
                here, angle = to, 0.86 * angle + rng.uniform(-0.06, 0.06)
                leaf(here, angle + by * rng.uniform(0.4, 0.95), 92.0, j / pieces)
                if rng.random() < 0.5:
                    leaf(here, angle - by * rng.uniform(0.4, 0.9), 86.0, j / pieces)
                by = -by
            leaf(here, angle + rng.uniform(-0.2, 0.2), 88.0, 0.8)
            leaf(node, -side * rng.uniform(0.6, 1.1), 98.0, young)
        else:
            leaf(node, side * rng.uniform(0.5, 1.05), 100.0, young)
            if rng.random() < 0.6:                           # and a second one on the same spur, or opposite
                toward = side * rng.uniform(0.1, 0.5) if rng.random() < 0.4 else -side * rng.uniform(0.5, 1.0)
                leaf(node, toward, 94.0, young)
    leaf(stem(0.97), -0.25, 80.0, 0.9)
    leaf(stem(0.955), 0.45, 80.0, 0.9)

    def paint(leaves, light):
        for node, foot, angle, long, seen, bend, green, *rest in leaves:
            canvas.stem(node, foot, 1.3, 1.1, STALK, STALK)
            canvas.leaf(foot, angle, long, seen, bend, scale(green, light), *rest)
    paint(behind, 0.8)
    for i in range(60):
        r0, r1 = (3.6 - 2.5 * j / 60.0 for j in (i, i + 1))
        canvas.stem(stem(i / 60.0), stem((i + 1) / 60.0), r0, r1, WOOD, WOOD if i < 45 else YOUNG)
    for piece in wood:
        canvas.stem(*piece)
    rng.shuffle(front)
    paint(front, 1.0)
    return canvas


# --- Writing ----------------------------------------------------------------------------------------------------

def srgb(c):
    c = max(0.0, min(1.0, c))
    return 255.0 * (12.92 * c if c <= 0.0031308 else 1.055 * c ** (1.0 / 2.4) - 0.055)


def leaf_bytes(canvas):
    """The leaves' picture as bytes: all colours made lighter or darker alike, so that the leaves' mean is LEAVES. That
    is under the clear texels, too: a mip level is a mean of texels, and must not get another colour at a leaf's edge.
    In steps of 3, which nobody sees, and which make the file a third smaller."""
    solid = [i for i, cover in enumerate(canvas.cover) if cover >= 0.5]
    curve = [min(255, 3 * round(srgb(i / 4095.0) / 3.0)) for i in range(4096)]
    channels = [(channel, 4095.0 * mean * len(solid) / sum(channel[i] for i in solid))
                for channel, mean in zip(canvas.rgb, LEAVES)]
    rgba = bytearray(bytes((*(round(srgb(c)) for c in LEAVES), 0)) * (LEAF * LEAF))
    for i, cover in enumerate(canvas.cover):
        if cover > 0.03:
            rgba[4 * i:4 * i + 4] = bytes((*(curve[min(4095, int(channel[i] * by))] for channel, by in channels),
                                           min(255, 15 * round(17.0 * cover))))
    return rgba


def write_small_png(path, width, height, rgba):
    """An 8-bit RGBA PNG, like write_png's, but smaller: each row is written as its differences from the texels to the
    left or from the row above, whichever are smaller. zlib packs small numbers well."""
    rows, above = [], bytes(4 * width)
    for y in range(height):
        row = bytes(rgba[4 * width * y:4 * width * (y + 1)])
        tries = [(kind, bytes((a - b) & 255 for a, b in zip(row, other)))
                 for kind, other in ((1, bytes(4) + row[:-4]), (2, above))]
        rows.append(min((sum(min(d, 256 - d) for d in t), bytes([kind]) + t) for kind, t in tries)[1])
        above = row
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
                + png_chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + png_chunk(b"IEND", b""))


def write_pictures(bark_path, leaf_path, normals_path):
    heights, colours = birch_bark()
    rows = list(lit_bark(heights, colours))
    means = [[sum(colour[k] for colour in row) / BARK_W for row in rows] for k in range(3)]
    BARK_MEANS["birchbark.png"] = tuple(sum(mean) / BARK_H for mean in means)   # write_bark brings a picture's mean to
    write_bark(bark_path, rows)                                                 # this one, and so it stays as it is
    del rows
    if NORMALS:
        write_small_png(normals_path, BARK_W, BARK_H, bark_normals(heights))
        deepest = DEEP * (max(map(max, heights)) - min(map(min, heights)))
        print(f"birchbark-normal.png: {WIDE} m wide, {HIGH} m high; the deepest crack {number(100.0 * deepest, 1)} cm")
    write_small_png(leaf_path, LEAF, LEAF, leaf_bytes(birch_twig()))


def main():
    pictures = os.path.join(OUT, "Textures")
    os.makedirs(pictures, exist_ok=True)
    written = [os.path.join(pictures, name) for name in ("birchbark.png", "birch.png", "birchbark-normal.png")]
    if not NO_PICTURES:
        write_pictures(*written)

    limbs, leaves = grow(random.Random(BIRCH["seed"]))
    lots = random.Random(BIRCH["seed"] + 1)
    for limb in limbs:
        set_rings(limb, lots)
    crown = Skeleton()
    crown.leaves = leaves
    low, high = crown_box(crown)
    centre = 0.5 * (low[0] + high[0]), low[1] + BIRCH["middle"] * (high[1] - low[1]), 0.5 * (low[2] + high[2])
    levels = [mesh_birch(limbs, leaves, centre, False), mesh_birch(limbs, leaves, centre, True), stand_in(low, high)]
    tops = [max(p[1] for p in mesh.points) for mesh in levels[:2]]
    if max(abs(top - HEIGHT) for top in tops) > 0.01:
        sys.exit(f"LOD0 and LOD1 have to be {HEIGHT} m high, or the wind would bend them unlike: they are {tops}.")
    BARK_MEANS["birchbark.png"] = BIRCH["colours"]["Bark"]   # and so `write` gives it no tint: its colours are the true
    written.append(write(BIRCH, levels))

    boughs = sum(limb.level == 1 for limb in limbs)
    print(f"height {number(tops[0])} m; {boughs} boughs, {len(limbs)} limbs; crown from "
          f"({', '.join(number(c, 2) for c in low)}) to ({', '.join(number(c, 2) for c in high)})")
    bases = {round(mesh.uvs[i][1], 4) for mesh in levels for i in mesh.bases}
    print(f"cards: base t = {', '.join(number(t) for t in sorted(bases))}")
    for path in written:
        if os.path.exists(path):
            print(f"{sha256(path)}  {path}  {os.path.getsize(path) // 1000} KB")


if __name__ == "__main__":
    main()
