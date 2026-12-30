# Assets/Scenes/make_horizon_plants.py
# Writes Chapter 39's plants into Horizon/Plants/: OakTree.usda, PineTree.usda, Bush.usda, Fern.usda and
# Flower.usda, and the four pictures it draws, Textures/fern.png, flower.png, oakbark.png and pinebark.png. Run
# once, from Assets/Scenes/:
#     python make_horizon_plants.py [--bare] [--no-crop] [--flip-v] [--black-fill] [--no-pictures]
# Plain Python 3, standard library only. Not part of the build: what it writes is committed. It takes less than a
# minute, nearly all of it for the two barks; --no-pictures leaves the pictures as they are.
#
# The way the trees grow, branch on branch, and the way their leaves are laid as cards, follow EZ-Tree by
# Daniel Greenheck (https://github.com/dgreenheck/ez-tree, commit dcf309b), and so do the numbers of the oak,
# the pine and the bush by which they grow. (How thick their branches are, the feet of the trunks and the barks
# are not from there.) This program was written from reading EZ-Tree's src/lib/tree.js; it is offered under
# EZ-Tree's licence, which follows. The leaf pictures oak.png, pine.png and ash.png in Horizon/Plants/Textures/
# are EZ-Tree's, unchanged.
#
#     MIT License
#
#     Copyright (c) 2024 Daniel Greenheck
#
#     Permission is hereby granted, free of charge, to any person obtaining a copy
#     of this software and associated documentation files (the "Software"), to deal
#     in the Software without restriction, including without limitation the rights
#     to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
#     copies of the Software, and to permit persons to whom the Software is
#     furnished to do so, subject to the following conditions:
#
#     The above copyright notice and this permission notice shall be included in all
#     copies or substantial portions of the Software.
#
#     THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
#     IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
#     FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
#     AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
#     LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
#     OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
#     SOFTWARE.
#
# Every plant is an Xform with three children, LOD0, LOD1 and LOD2, each one Mesh, as Chapter 37's props are,
# and keeps Chapter 39 section 2's plant-space contract: it stands at the origin, y = 0 is the ground, and its
# stem leaves the ground along +Y; every card has t = 0 at its base, which the importer turns into the
# engine's uv.y = 1; every leaf's normal points away from the middle of the leaves (a fern's from a point under
# its foot, because its fronds look up); and the materials are <Plant>Bark first where the plant has one (the
# fern has none), then <Plant>Leaf, <Plant>Head or <Plant>Far, at every level.

import hashlib
import math
import os
import random
import struct
import sys
import zlib
from itertools import accumulate

OUT = os.path.join("Horizon", "Plants")
FLAGS = set(sys.argv[1:])
BARE       = "--bare" in FLAGS         # section 1: the branches, and no leaves
NO_CROP    = "--no-crop" in FLAGS      # section 2's control: every card the picture's whole square
FLIP_V     = "--flip-v" in FLAGS       # section 2's control: every picture upside down on its card
BLACK_FILL = "--black-fill" in FLAGS   # section 8's control: black under the drawn pictures' clear texels
NO_PICTURES = "--no-pictures" in FLAGS   # only the shapes

GOLDEN = math.pi * (3.0 - math.sqrt(5.0))   # the golden angle, 137.5 degrees, in radians
UP = (0.0, 1.0, 0.0)


# --- Vectors, and a frame that turns -----------------------------------------------------------------------

def add(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def scale(a, s): return (a[0] * s, a[1] * s, a[2] * s)
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def mix(a, b, t): return add(a, scale(sub(b, a), t))


def normalize(a):
    length = math.sqrt(dot(a, a))
    return scale(a, 1.0 / length) if length > 0.0 else UP


def ramp(low, high, x):
    """0 up to `low`, 1 from `high` on, smooth between them; with `low` above `high` it falls."""
    t = (x - low) / (high - low)
    return 0.0 if t <= 0.0 else 1.0 if t >= 1.0 else t * t * (3.0 - 2.0 * t)


def rotate(v, axis, angle):
    """Rodrigues' rotation (Chapter 10): v turned by `angle` radians about the unit vector `axis`."""
    c, s = math.cos(angle), math.sin(angle)
    return add(add(scale(v, c), scale(cross(axis, v), s)), scale(axis, dot(axis, v) * (1.0 - c)))


class Frame:
    """Which way a branch points: three unit vectors at right angles, `axis` along the branch and `side` and
    `front` across it. Turning a frame turns all three."""

    def __init__(self, side=(1.0, 0.0, 0.0), axis=UP, front=(0.0, 0.0, 1.0)):
        self.side, self.axis, self.front = side, axis, front

    def turned(self, about, angle):
        return Frame(rotate(self.side, about, angle), rotate(self.axis, about, angle), rotate(self.front, about, angle))

    def toward(self, target, strength):
        """Turned toward `target` by `strength` radians, never past it; a negative strength turns away."""
        about = cross(self.axis, target)
        sine = math.sqrt(dot(about, about))
        if sine < 1e-6:
            return self
        full = math.atan2(sine, dot(self.axis, target))
        return self.turned(scale(about, 1.0 / sine), max(-full, min(full, strength)))


# --- Growing. Every random number is drawn here, so all three levels of a plant share one skeleton ----------

class Skeleton:
    def __init__(self):
        self.branches = []   # (level, sections, segments); a section is (point, frame, radius)
        self.leaves = []     # (point, frame, size)


def grow(plant, level, origin, frame, length, radius, rng, out, shape=None):
    """One branch, section by section, into out.branches; then the branches it carries, or its leaves. Its
    sections and segments are its level's, or `shape`'s: a tip carrying on takes its parent's."""
    p = plant["levels"][level]
    n, segments = shape or (p["sections"], p["segments"])
    sections = []
    for i in range(n + 1):
        r = radius * (1.0 - i / n) if plant["evergreen"] else radius * (1.0 - p["taper"] * i / n)
        sections.append((origin, frame, r))
        origin = add(origin, scale(frame.axis, length / n))
        g = p["gnarl"] * max(1.0, 1.0 / math.sqrt(max(r, 1e-4)))   # a thin branch wanders more
        frame = frame.turned(frame.side, rng.uniform(-g, g))
        frame = frame.turned(frame.front, rng.uniform(-g, g))
        frame = frame.turned(frame.axis, p["twist"])
        frame = frame.toward(UP, plant["force"] / max(r, 1e-4))   # toward the light, more where thin
    out.branches.append((level, sections, segments))
    tip, tip_frame, tip_radius = sections[-1]
    if level + 1 < len(plant["levels"]):
        children(plant, level + 1, sections, rng, out)
        if plant["tips"]:                                   # a broadleaf's branch carries on from its tip
            grow(plant, level + 1, tip, tip_frame, plant["levels"][level + 1]["length"], tip_radius, rng, out,
                 (n, segments))
    elif "leaves" in plant:
        leaves(plant, sections, rng, out)
        if plant["tips"]:
            out.leaves.append((tip, tip_frame, leaf_size(plant, rng)))


def along(sections, t):
    """The point, frame and radius t of the way along a branch, from its base (0) to its tip (1); the frame
    is the nearer section's."""
    n = len(sections) - 1
    i = min(int(t * n), n - 1)
    f = t * n - i
    (a, frame_a, r_a), (b, frame_b, r_b) = sections[i], sections[i + 1]
    return mix(a, b, f), frame_a if f < 0.5 else frame_b, r_a + (r_b - r_a) * f


def spread(count, start, angle, sections, rng, end=1.0):
    """Where `count` things leave a branch: one in each of `count` equal stretches from `start` to `end`, the
    tip unless told otherwise, at a random point of it; turned round the branch by the golden angle, so that no
    two line up; tilted from it by an angle in degrees, drawn from `angle`, a (low, high) range."""
    offset = 2.0 * math.pi * rng.random()
    places = []
    for i in range(count):
        t = start + (i + rng.random()) * (end - start) / count
        point, frame, radius = along(sections, t)
        frame = frame.turned(frame.axis, offset + i * GOLDEN + rng.uniform(-0.3, 0.3))
        frame = frame.turned(frame.side, math.radians(rng.uniform(*angle)))
        places.append((t, point, frame, radius))
    return places


def children(plant, level, sections, rng, out):
    p = plant["levels"][level]
    for t, point, frame, radius in spread(plant["levels"][level - 1]["children"], p["start"], p["angle"],
                                          sections, rng, p.get("end", 1.0)):
        length = p["length"] * ((1.0 - t) if plant["evergreen"] else 1.0)   # an evergreen grows a cone
        grow(plant, level, point, frame, length, p["radius"] * radius, rng, out)


def leaf_size(plant, rng):
    leaf = plant["leaves"]
    return leaf["size"] * (1.0 + rng.uniform(-leaf["variance"], leaf["variance"]))


def leaves(plant, sections, rng, out):
    leaf = plant["leaves"]
    for t, point, frame, radius in spread(leaf["count"], leaf["start"], leaf["angle"], sections, rng):
        out.leaves.append((point, frame, leaf_size(plant, rng)))


# --- The wood: a line that grew becomes a branch that can carry ----------------------------------------------
# grow gives every branch a line. How thick it is comes from here. Leonardo da Vinci saw it: all the branches of a
# tree at one height, put together, are as thick as its trunk. So a branch is as thick at every place as the leaves
# beyond it ask for, and a twig, which has none beyond its tip, ends in a point. The trunk gets a foot with roots,
# and a branch a collar where it comes out of the bark. Nothing here draws from the plant's own random numbers.

class Limb:
    """A branch as wood: the line that grew, who carries it, and the rings of its tube, each (its middle, its frame,
    its radius, how many metres along the branch it stands)."""

    def __init__(self, level, sections, segments, parent):
        self.level, self.sections, self.segments, self.parent = level, sections, segments, parent
        self.step = math.dist(sections[-2][0], sections[-1][0])   # metres from one section to the next
        self.place = None        # how many metres along its parent it leaves it; None: it carries on from the tip
        self.children, self.leaves, self.start = [], 0, 0.0
        self.rings, self.carrier = [], None   # carrier: the branch out of whose bark it comes

    def carries(self, far):
        """How many leaves hang beyond a place: its own, which `leaves` has spread from `start` to the tip, and those
        of every branch that leaves it there or further out."""
        t = far / (self.step * (len(self.sections) - 1))
        own = self.leaves * min(1.0, (1.0 - t) / (1.0 - self.start))
        return own + sum(limb.carries(0.0) for limb in self.children if limb.place is None or limb.place >= far)

    def at(self, far):
        """The line's point and frame, and the radius it grew with, `far` metres along it."""
        i = max(0, min(len(self.sections) - 2, int(far / self.step)))
        (a, frame_a, r_a), (b, frame_b, r_b) = self.sections[i], self.sections[i + 1]
        t = far / self.step - i
        side = normalize(mix(frame_a.side, frame_b.side, t))
        axis = normalize(cross(mix(frame_a.front, frame_b.front, t), side))
        return mix(a, b, t), Frame(side, axis, cross(side, axis)), r_a + (r_b - r_a) * t

    def every(self, stride):
        """The rings that a coarser level keeps: the first, those round every `stride`th section and round the tip,
        and any that stands between two sections, because it has a reason."""
        ends = [self.step * i for i in range(len(self.sections))]
        wanted = kept(ends, stride)
        return [i for i, ring in enumerate(self.rings) if i == 0 or ring[3] in wanted or ring[3] not in ends]


def nearest(line, p):
    """Where a line of points is nearest to p: in which stretch, how far along that (0 to 1), and the place itself."""
    best = None
    for i, (a, b) in enumerate(zip(line, line[1:])):
        ab = sub(b, a)
        t = max(0.0, min(1.0, dot(sub(p, a), ab) / max(dot(ab, ab), 1e-12)))
        gap = math.dist(p, mix(a, b, t))
        if best is None or gap < best[0]:
            best = (gap, i, t, mix(a, b, t))
    return best[1:]


def way_out(limb):
    """How many metres along its line a branch comes out of the wood of its parent, and of its parent's parent, and
    out of which of the two it comes last. (Wood is taken as round here.)"""
    far, out, carrier = 0.0, 0.0, None
    while far < limb.step and far - out < 0.1:
        p = limb.at(far)[0]
        for tree in (limb.parent, limb.parent.parent):
            if tree:
                i, t, middle = nearest([ring[0] for ring in tree.rings], p)
                thick = tree.rings[i][2] + (tree.rings[i + 1][2] - tree.rings[i][2]) * t
                if 0.0 < i + t < len(tree.rings) - 1.0 and math.dist(p, middle) < thick:   # not past one of its ends
                    out, carrier = far, tree
        far += 0.01
    return out, carrier


def between(points, x):
    """The value at x of a curve through `points`, each (x, value), that lies level at every one of them; 0 outside."""
    for (a, p), (b, q) in zip(points, points[1:]):
        if a <= x <= b:
            return p + (q - p) * ramp(a, b, x)
    return 0.0


def grown_wood(plant, skeleton):
    """The skeleton's branches as limbs, each after the one that carries it: how thick they are, where their rings
    stand (round every section that grew, and a few more where the shape asks for them), and how their bark lies."""
    w, own = plant["wood"], random.Random(plant["seed"] + 1)   # own: a second generator, for where the bark begins
    limbs, last, collars = [], {}, w["collars"]
    for level, sections, segments in skeleton.branches:        # a branch was written down after its parent
        limb = last[level] = Limb(level, sections, segments, last.get(level - 1))
        limbs.append(limb)
        if limb.parent:
            limb.parent.children.append(limb)
            if sections[0][0] != limb.parent.sections[-1][0]:
                i, t, _ = nearest([section[0] for section in limb.parent.sections], sections[0][0])
                limb.place = (i + t) * limb.parent.step
        if level + 1 == len(plant["levels"]):
            limb.leaves, limb.start = plant["leaves"]["count"] + plant["tips"], plant["leaves"]["start"]

    for limb in limbs:
        def thick(far):
            if plant["evergreen"]:      # a spire is as thick as it grew
                return limb.at(far)[2]
            return w["girth"] * (limb.carries(far) / limbs[0].carries(0.0)) ** (1.0 / w["rule"])

        places, out, r = [limb.step * i for i in range(1, len(limb.sections))], 0.0, 1.0
        if limb.parent is None:         # the trunk; with a root it goes 1 m into the ground, to stand in a slope
            places += [-1.0 if plant["root"] else 0.0, *w["rings"]]
        elif limb.place is None:
            places.append(0.0)
        else:
            out, limb.carrier = way_out(limb)
            r = thick(out)
            places.append(out)
            if limb.level == 1 and collars > 0:   # a ring more: where the collar ends, or in it if a section ends it
                places.append(out + (0.8 if limb.step > out + 1.5 * r else 2.2) * r)
                collars -= 1
        for far in sorted(places):
            middle, frame, _ = limb.at(max(far, 0.0))
            radius = thick(max(far, 0.0))
            if limb.parent is None:
                middle = add(middle, (between(w["crook"], far), min(far, 0.0), between(w["crook"], far + 0.9)))
            elif limb.carrier:
                radius *= 1.0 + w["collar"] * math.exp((out - far) / (0.9 * r))
            limb.rings.append((middle, frame, radius, far))
        lay_bark(w, limb, own)
    return limbs


def lay_bark(w, limb, own):
    """How the bark's picture lies on a branch: whole times round it, so that there is no seam, and along it in the
    same proportion, so that it is nowhere drawn out. On a thin branch it is finer than on the trunk."""
    if limb.parent is None:
        limb.around, limb.u, limb.per_metre = 2, 0.0, 1.0 / BARK_HIGH
    else:
        long = limb.rings[-1][3] - limb.rings[0][3]
        thick = sum(0.5 * (a[2] + b[2]) * (b[3] - a[3]) for a, b in zip(limb.rings, limb.rings[1:])) / long   # the mean
        if limb.place is None:      # it carries on where its parent's bark ends
            limb.around, limb.u, limb.v = limb.parent.around, limb.parent.u, limb.parent.v_end
        else:
            limb.around, limb.u, limb.v = 1, own.random(), own.uniform(0.2, 0.45)
        limb.per_metre = 1.0 / (BARK_HIGH * min(1.0, 2.0 * math.pi * thick / (limb.around * BARK_WIDE)))
    limb.v_end = bark_v(w, limb, limb.rings[-1][3])


def bark_v(w, limb, far, away=0.0):
    """How high in the bark's picture a place is. The oak's picture has a green foot, and a trunk shows it once only:
    past the height `turn` the picture runs back down. The more a side is `away` from north (0 to 1), the higher in the
    picture it begins, by `lift` metres at most."""
    if limb.parent:
        return limb.v + (far - limb.rings[0][3]) * limb.per_metre
    return (min(far, 2.0 * w.get("turn", 1e9) - far) + away * w.get("lift", 0.0)) * limb.per_metre


# --- Meshing -------------------------------------------------------------------------------------------------

class Mesh:
    """Points with their normals and texture coordinates, and triangles, each naming its material."""

    def __init__(self):
        self.points, self.normals, self.uvs, self.triangles = [], [], [], []
        self.cards = 0
        self.bases = []   # every card's two base corners, for main's check

    def vertex(self, p, n, uv):
        self.points.append(p)
        self.normals.append(n)
        self.uvs.append(uv)
        return len(self.points) - 1

    def quad(self, material, a, b, c, d):   # counter-clockwise, seen from the front
        self.triangles += [(material, a, b, c), (material, a, c, d)]


def kept(sections, stride):
    """Every `stride`th section, and always the tip."""
    chosen = sections[::stride]
    return chosen if (len(sections) - 1) % stride == 0 else chosen + [sections[-1]]


def tube(mesh, material, sections, segments):
    """A stem: a ring of `segments` points round each section, joined by quads. Ring point k sits at the angle
    2 pi k / segments; the first point is repeated at the end, so that u can run from 0 to 1 round it."""
    first = len(mesh.points)
    for ring, (point, frame, radius) in enumerate(sections):
        for k in range(segments + 1):
            angle = 2.0 * math.pi * k / segments
            out = add(scale(frame.side, math.cos(angle)), scale(frame.front, math.sin(angle)))
            mesh.vertex(add(point, scale(out, radius)), out, (k / segments, ring % 2))
    for ring in range(len(sections) - 1):
        for k in range(segments):
            a = first + ring * (segments + 1) + k
            mesh.quad(material, a, a + segments + 1, a + segments + 2, a + 1)


def swelling(w, far, root):
    """How many times as thick as its bole a trunk is at a height: a slow swelling, a flare near the ground, and on the
    back of a root (`root`: how strong it is) much more."""
    far = max(far, 0.35 * far, -0.1)   # in the ground it spreads more slowly, and from 0.3 m down no more
    swell, flare, spread, rib = w["foot"]
    return (1.0 + swell * math.exp(-far / 1.8) + flare * math.exp(-far / 0.3)
            + root * (spread * math.exp(-far / 0.24) + rib * math.exp(-far / 2.0)))


def through(rings, p):
    """Where the half-line from the middle of a branch toward p comes out of its bark, as it was meshed; and the way
    it points."""
    i, t, middle = nearest([ring[0] for ring in rings], p)
    axis = normalize(sub(rings[i + 1][0], rings[i][0]))
    corners = [sub(mix(a, b, t), middle) for a, b in zip(rings[i][1], rings[i + 1][1])]
    toward = sub(p, middle)
    toward = normalize(sub(toward, scale(axis, dot(toward, axis))))
    across = cross(axis, toward)
    for a, b in zip(corners, corners[1:] + corners[:1]):   # the side of the ring that the half-line crosses
        ha, hb = dot(a, across), dot(b, across)
        if ha * hb <= 0.0 and ha != hb:
            far = dot(mix(a, b, ha / (ha - hb)), toward)
            if far > 0.0:
                return add(middle, scale(toward, far)), toward
    return p, toward


def heading(a, p, b):
    """Which way a line through a, p and b runs at p: as a parabola through the three does. Where the line ends, a or b
    is None."""
    if a is None or b is None:
        return sub(b or p, a or p)
    before, after = math.dist(a, p), math.dist(p, b)
    return add(scale(sub(p, a), after / before), scale(sub(b, p), before / after))


def bark(mesh, material, w, limb, sides, keep, drawn):
    """A branch's tube: `sides` points round each ring that `keep` names, joined by quads, and by single triangles
    where it ends in a point. A side branch begins in the bark of its carrier: its first ring is laid on that, a little
    below it. For this `drawn` has the rings of all branches before it. A ring's first point is repeated at its end,
    so that u can go all the way round."""
    spokes = [(2.0 * math.pi * k / sides, 0.0) for k in range(sides)]
    if limb.parent is None and "spokes" in w:
        spokes = [(math.radians(angle), root) for angle, root in w["spokes"]]
    rings, normals = [], []
    for middle, frame, radius, far in limb.rings:
        outs = [add(scale(frame.side, math.cos(angle)), scale(frame.front, math.sin(angle))) for angle, _ in spokes]
        thick = [radius * (swelling(w, far, root) if limb.parent is None else 1.0) for _, root in spokes]
        points = [add(middle, scale(out, r)) for out, r in zip(outs, thick)]
        facing = outs if radius < 1e-6 else []            # a tip is lit as if it were round
        if limb.carrier and not rings:                    # the first ring: laid on the bark
            axis, laid, lit = limb.carrier.at(limb.place if limb.carrier is limb.parent else 0.0)[1].axis, [], []
            for out in outs:
                wide = radius * (1.0 + 0.45 * max(0.0, -dot(out, axis)))       # the collar reaches further down than up
                p, toward = through(drawn[limb.carrier], add(middle, scale(out, wide)))
                laid.append(add(p, scale(toward, -0.1 * radius)))
                lit.append(normalize(add(scale(toward, 0.65), scale(out, 0.35))))     # almost as the bark round it
            turn = dot(cross(sub(laid[1], laid[0]), sub(laid[-1], laid[0])), frame.axis)
            points, facing = (laid, lit) if turn < 0.0 else (points, outs)      # some thin ones would be turned over
        rings.append((middle, points))
        normals.append(facing)
    first = 1 if limb.carrier else 0     # the first ring that is the branch's own
    for i in range(first, len(rings)):
        middle, points = rings[i]
        for k, p in enumerate(points) if not normals[i] else ():   # at right angles to the ways along and round
            below, above = rings[i - 1][1][k] if i > first else None, rings[i + 1][1][k] if i + 1 < len(rings) else None
            n = normalize(cross(heading(below, p, above), heading(points[k - 1], p, points[(k + 1) % sides])))
            normals[i].append(n if dot(n, sub(p, middle)) > 0.0 else scale(n, -1.0))
    before, north = None, math.radians(w.get("north", 0.0))
    for i in keep:
        ring, tip = [], limb.rings[i][2] < 1e-6
        for k in range(sides + 1):
            angle = spokes[k % sides][0]
            u = limb.u + limb.around * (angle / (2.0 * math.pi) + k // sides)
            v = bark_v(w, limb, limb.rings[i][3], 0.5 - 0.5 * math.cos(angle - north))
            ring.append(mesh.vertex(rings[i][1][k % sides], normals[i][k % sides], (u, v)))
        for k in range(sides) if before else ():
            if tip:
                mesh.triangles.append((material, before[k], ring[k], before[k + 1]))
            else:
                mesh.quad(material, before[k], ring[k], ring[k + 1], before[k + 1])
        before = ring
    drawn[limb] = [rings[i] for i in keep]


def ribbon(mesh, material, sections, stride, width, outline):
    """A frond or a blade: a flat strip along a branch, through every `stride`th section. It faces its frame's
    back, which looks up where the branch leans out; t = 0 at its base. Its picture is `width` metres wide, and
    at each section the strip is cut to the share of that which `outline` names, its u over the same columns:
    as wide as the leaf is there, and no wider. A strip that ends in a point ends in one triangle."""
    before = None
    for i in kept(list(range(len(sections))), stride):
        point, frame, radius = sections[i]
        t = i / (len(sections) - 1)
        ring = []
        for u in (0.5 - 0.5 * outline[i], 0.5 + 0.5 * outline[i]) if outline[i] else (0.5,):
            p = add(point, scale(frame.side, (0.5 - u) * width))
            ring.append(mesh.vertex(p, scale(frame.front, -1.0), (u, 1.0 - t if FLIP_V else t)))
        if before and len(ring) == 2:
            mesh.quad(material, before[0], before[1], ring[1], ring[0])
        elif before:
            mesh.triangles.append((material, before[0], before[1], ring[0]))
        before = ring


def card(mesh, material, point, frame, size, crossed, crop):
    """A leaf card: `size` metres tall, its base's middle on the branch, rising along the frame's axis, and as
    wide as the columns of the picture that hold any leaf, u0 to u1 of it (`crop`). Crossed: a second card
    through the same axis, at a right angle to the first."""
    u0, u1 = (0.0, 1.0) if NO_CROP or crop is None else crop
    for across in ([frame.side, frame.front] if crossed else [frame.side]):
        corners = []
        for u, t in ((u0, 0.0), (u1, 0.0), (u1, 1.0), (u0, 1.0)):
            p = add(add(point, scale(across, (u - 0.5) * size)), scale(frame.axis, t * size))
            corners.append(mesh.vertex(p, frame.front, (u, 1.0 - t if FLIP_V else t)))
        mesh.quad(material, *corners)
        mesh.bases += corners[:2]
    mesh.cards += 1


def ellipsoid(mesh, material, centre, radii, rings, segments):
    """A crown's stand-in: a ball stretched to `radii`, with the stretched ball's normals."""
    def point(polar, around):
        unit = (math.sin(polar) * math.cos(around), math.cos(polar), -math.sin(polar) * math.sin(around))
        p = add(centre, (unit[0] * radii[0], unit[1] * radii[1], unit[2] * radii[2]))
        return mesh.vertex(p, normalize((unit[0] / radii[0], unit[1] / radii[1], unit[2] / radii[2])), (0.0, 0.0))
    top, bottom = point(0.0, 0.0), point(math.pi, 0.0)
    rows = [[point(math.pi * r / rings, 2.0 * math.pi * s / segments) for s in range(segments)] for r in range(1, rings)]
    for s in range(segments):
        t = (s + 1) % segments
        mesh.triangles.append((material, top, rows[0][s], rows[0][t]))
        for r in range(rings - 2):
            mesh.quad(material, rows[r][s], rows[r + 1][s], rows[r + 1][t], rows[r][t])
        mesh.triangles.append((material, bottom, rows[-1][t], rows[-1][s]))


def cone(mesh, material, r0, r1, y0, y1, sides):
    """Round +Y, from radius r0 at height y0 to r1 at y1: a trunk (r1 > 0), which wears its bark as LOD0's does, or a
    cone to a point (r1 = 0)."""
    def ring(r, y, lean, points):   # a trunk's first point is repeated at the end, for the bark's u
        return [mesh.vertex((r * math.cos(a), y, -r * math.sin(a)), normalize((math.cos(a), lean, -math.sin(a))),
                            (2.0 * s / sides, y / BARK_HIGH) if r1 > 0.0 else (0.0, 0.0))
                for s, a in ((s, 2.0 * math.pi * s / sides) for s in range(points))]
    lean = (r0 - r1) / (y1 - y0)   # how far the side leans in: its normal leans up as much
    ring0 = ring(r0, y0, lean, sides + 1 if r1 > 0.0 else sides)
    if r1 > 0.0:
        ring1 = ring(r1, y1, lean, sides + 1)
        for s in range(sides):
            mesh.quad(material, ring0[s], ring0[s + 1], ring1[s + 1], ring1[s])
    else:
        apex = mesh.vertex((0.0, y1, 0.0), UP, (0.0, 0.0))
        for s in range(sides):
            mesh.triangles.append((material, ring0[s], ring0[(s + 1) % sides], apex))


# --- Levels --------------------------------------------------------------------------------------------------

def percentile(values, p):
    ordered = sorted(values)
    return ordered[min(len(ordered) - 1, int(p * (len(ordered) - 1)))]


def crown_box(skeleton):
    """The box round the middle of the leaves, from 3 % to 97 % of them along each axis: the crown, without
    the odd leaf that sticks out. Without leaves (--bare), round the branches' tips."""
    points = [p for point, frame, size in skeleton.leaves for p in (point, add(point, scale(frame.axis, size)))]
    if not points:
        points = [sections[-1][0] for level, sections, segments in skeleton.branches]
    low = tuple(percentile([p[k] for p in points], 0.03) for k in range(3))
    high = tuple(percentile([p[k] for p in points], 0.97) for k in range(3))
    return low, high


def crowned(mesh, first, centre):
    """Section 2: every vertex from `first` on is foliage, so its normal points away from the crown's middle,
    the same normal seen from either face."""
    for i in range(first, len(mesh.points)):
        mesh.normals[i] = normalize(sub(mesh.points[i], centre))


def mesh_level(plant, skeleton, limbs, detail, centre):
    """LOD0 or LOD1 (`detail`): every branch as a tube or a ribbon, through every `stride`th section, a tree's or a
    bush's with as many `sides` as the table says; of the ribbons the first `fronds`, and of the leaf cards every
    `every`th, `grow` times as wide or as large, so that fewer of them still fill the crown."""
    mesh = Mesh()
    name = plant["name"]
    stride = detail.get("stride", 1)
    fronds = 0
    drawn = {}
    for limb in limbs:
        kind = (limb.level, limb.segments)
        sides = detail["sides"].get(kind, detail["sides"].get("others", limb.segments))
        keep = detail.get("rings", {}).get(kind) or limb.every(stride)
        bark(mesh, name + "Bark", plant["wood"], limb, sides, keep, drawn)
    for level, sections, segments in skeleton.branches:
        p = plant["levels"][level]
        if p.get("shape") == "ribbon":   # a frond or a blade
            fronds += 1
            if fronds > detail.get("fronds", fronds):   # the golden angle has spread the first few all round
                continue
            first = len(mesh.points)
            ribbon(mesh, name + p["material"], sections, stride, p["width"] * detail.get("grow", 1.0),
                   detail.get("outline", p["outline"]))
            if p["material"] == "Leaf":
                crowned(mesh, first, centre)
        elif detail.get("spike"):   # a stem from afar: two tall triangles, crossed as a head's cards are. They stand on
            # their points, which the grass hides, and carry the head on their broad ends, just under its golden middle.
            foot, (tip, frame, radius) = sections[0][0], sections[-1]
            top = mix(foot, tip, 0.92)
            for across, facing in ((frame.side, frame.front), (scale(frame.front, -1.0), frame.side)):
                edge = scale(across, 1.4 * radius)   # wider than the stem, because the lower half is thinner
                corners = (foot, add(top, edge), sub(top, edge))
                mesh.triangles.append((name + "Bark", *(mesh.vertex(corner, facing, (0.0, 0.0)) for corner in corners)))
        elif p.get("shape", "tube") == "tube" and not limbs:
            tube(mesh, name + "Bark", kept(sections, stride), segments)
    if "leaves" in plant and not BARE:
        for index, (point, frame, size) in enumerate(skeleton.leaves):
            if index % detail.get("every", 1) == 0:
                first = len(mesh.points)
                card(mesh, name + "Leaf", point, frame, size * detail.get("grow", 1.0), True, plant["crop"])
                crowned(mesh, first, centre)
    if "head" in plant:   # the flower's head: a crossed pair and a third card, all three through the stem's tip
        tip, frame, radius = skeleton.branches[0][1][-1]
        size = plant["head"]["size"]
        nod = frame.turned(frame.side, -math.radians(plant["head"]["lean"]))
        pair, third = nod.turned(nod.axis, 0.25 * math.pi), nod.turned(nod.side, -0.5 * math.pi)
        first = len(mesh.points)
        for turned, crossed in ((pair, True), (third, False)):
            card(mesh, name + "Head", sub(tip, scale(turned.axis, 0.5 * size)), turned, size, crossed, None)
        crowned(mesh, first, sub(tip, scale(frame.axis, size)))   # away from below it: the head lights like a dome
    return mesh


def proxy(plant, low, high, trunk):
    """LOD2: a solid stand-in for the crown, fitted to the leaves' box and scaled by the plant's proxy_grow, so
    that it covers as much of the screen as LOD1 does (section 2's exit check measured it): more than the box
    for a dense crown, whose cards stick out past it, less for a sparse one, which the box overstates; on a
    trunk where the plant has one. Drawn in <Plant>Far, the colour the crown has from afar."""
    mesh = Mesh()
    name = plant["name"]
    centre = mix(low, high, 0.5)
    radii = scale(sub(high, low), 0.5 * plant["proxy_grow"])
    if plant["proxy"] == "ball":
        ellipsoid(mesh, name + "Far", centre, radii, 3, 6)
    elif plant["proxy"] == "ball on a trunk":
        cone(mesh, name + "Bark", trunk, 0.6 * trunk, -1.0, centre[1], 4)
        ellipsoid(mesh, name + "Far", centre, radii, 4, 8)
    else:   # "two cones on a trunk"
        width, height = max(radii[0], radii[2]), high[1] - low[1]
        cone(mesh, name + "Bark", trunk, 0.6 * trunk, -1.0, low[1] + 0.3 * height, 4)
        cone(mesh, name + "Far", width, 0.0, low[1], low[1] + 0.7 * height, 6)
        cone(mesh, name + "Far", 0.65 * width, 0.0, low[1] + 0.4 * height, high[1] + 0.05 * height, 6)
    return mesh


def build(plant):
    """The skeleton, grown once from the plant's seed and scaled so that its top is at the plant's height in
    metres; the wood of a tree or a bush; and the three levels."""
    rng = random.Random(plant["seed"])
    skeleton = Skeleton()
    first = plant["levels"][0]
    grow(plant, 0, (0.0, 0.0, 0.0), Frame(), first["length"], first["radius"], rng, skeleton)
    tops = [section[0][1] for level, sections, segments in skeleton.branches for section in sections]
    tops += [point[1] + frame.axis[1] * size for point, frame, size in skeleton.leaves]
    s = plant["height"] / max(tops)
    skeleton.branches = [(level, [(scale(p, s), f, r * s) for p, f, r in sections], segments)
                         for level, sections, segments in skeleton.branches]
    skeleton.leaves = [(scale(p, s), f, size * s) for p, f, size in skeleton.leaves]
    low, high = crown_box(skeleton)
    centre = (0.0, plant["middle"], 0.0) if "middle" in plant else mix(low, high, 0.5)
    limbs = grown_wood(plant, skeleton) if "wood" in plant else []
    levels = [mesh_level(plant, skeleton, limbs, detail, centre) for detail in plant["lod"]]
    if plant["proxy"]:
        levels.append(proxy(plant, low, high, skeleton.branches[0][1][0][2]))
    else:
        levels.append(levels[1])   # small enough that LOD1 stands in for itself
    return levels


# --- Pictures (section 8): the fern's frond and the flower's head, drawn ---------------------------------------

def png_chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)


def write_png(path, width, height, rgba):
    """An 8-bit RGBA PNG: a signature, then chunks of length, type, data and a CRC: the header, the pixels
    (each row behind a 0, 'no filter') compressed by zlib, and the end."""
    rows = b"".join(b"\x00" + bytes(rgba[y * width * 4:(y + 1) * width * 4]) for y in range(height))
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
                + png_chunk(b"IDAT", zlib.compress(rows, 9)) + png_chunk(b"IEND", b""))


def segment_distance(p, a, b):
    """How far p is from the line segment a-b, and how far along it (0 to 1) the nearest point is."""
    ab, ap = (b[0] - a[0], b[1] - a[1]), (p[0] - a[0], p[1] - a[1])
    span = ab[0] * ab[0] + ab[1] * ab[1]
    t = max(0.0, min(1.0, (ap[0] * ab[0] + ap[1] * ab[1]) / span)) if span > 0.0 else 0.0
    return math.hypot(ap[0] - t * ab[0], ap[1] - t * ab[1]), t


def paint(width, height, shapes, mean=None):
    """A picture of strokes, each laid over those before it. Each shape is (a, b, r0, r1, colour0, colour1, rim):
    a stroke from a to b, r0 texels wide at a and r1 at b, rounded at its ends. Its colour runs from colour0 to
    colour1 and falls to `rim` times that toward its edge, as if the leaf curled under. A texel's alpha falls from
    1 to 0 over the two texels across the stroke's edge, so a mip level never sees a hard step. All colours are
    then moved alike until the leaf's mean colour is `mean`, if there is one. Clear texels take the mean colour
    (--black-fill: black), so that a mip level, which averages texels, does not darken the leaf's edge."""
    alpha = [0.0] * (width * height)
    colour = [None] * (width * height)
    for a, b, r0, r1, colour0, colour1, rim in shapes:
        x0, x1 = int(min(a[0], b[0]) - max(r0, r1) - 2), int(max(a[0], b[0]) + max(r0, r1) + 3)
        y0, y1 = int(min(a[1], b[1]) - max(r0, r1) - 2), int(max(a[1], b[1]) + max(r0, r1) + 3)
        for y in range(max(y0, 0), min(y1, height)):
            for x in range(max(x0, 0), min(x1, width)):
                d, t = segment_distance((x + 0.5, y + 0.5), a, b)
                r = r0 + (r1 - r0) * t
                cover = min(1.0, 0.5 - (d - r) / 2.0)
                if cover > 0.0:
                    i = y * width + x
                    rgb = scale(mix(colour0, colour1, t), 1.0 - (1.0 - rim) * min(1.0, d / max(r, 0.5)) ** 2)
                    colour[i] = mix(colour[i], rgb, cover) if colour[i] else rgb
                    alpha[i] = max(alpha[i], cover)
    covered = [colour[i] for i in range(width * height) if alpha[i] >= 0.5]
    drawn = tuple(sum(c[k] for c in covered) / len(covered) for k in range(3))
    move = sub(mean, drawn) if mean else (0.0, 0.0, 0.0)
    fill = (0, 0, 0) if BLACK_FILL else tuple(round(c) for c in add(drawn, move))
    rgba = bytearray()
    for i in range(width * height):
        a = round(255 * alpha[i])
        rgba += bytes(max(0, min(255, round(c))) for c in add(colour[i], move)) if a else bytes(fill)
        rgba.append(a)
    return rgba


def fern_picture():
    """256 x 1024: a frond, base at the bottom: a pale midrib and leaflets on either side, by turns, longest a third of
    the way up and closer together as they get shorter. Each has a rib of its own, is cut down to it into two rows of
    lobes, the row toward the frond's tip in the light, and is broadest near the midrib. So the gaps widen outward, and
    at a quarter and an eighth of the size the frond's edge is still a comb. The leaf's mean colour is (66, 108, 44)."""
    rng = random.Random(3)
    shapes = []
    s, side = 0.08, -1.0   # how far up the frond a leaflet stands, 0 at the base, 1 at the tip; and on which side
    while s < 0.985:
        size = 0.38 + 0.62 * math.sin(5.61 * (s - 0.08)) if s < 0.36 else 1.0 - 0.97 * ((s - 0.36) / 0.64) ** 1.12
        gap = 66.0 * (0.22 + 0.78 * size)   # to the next leaflet on its side
        reach = 119.0 * size * rng.uniform(0.92, 1.03)
        rise = math.radians(4.0 + 40.0 * s ** 1.25 + rng.uniform(-3.0, 3.0))   # flatter at the base than at the tip
        length, wide = reach / math.cos(rise), 0.5 * min(gap, 0.75 * reach + 5.0)
        tone = rng.uniform(0.92, 1.08) * (0.84 + 0.28 * min(1.0, 1.5 * s))     # darker at the base
        green, pale = scale(mix((68.0, 119.0, 55.0), (87.0, 130.0, 44.0), s), tone), scale((97.0, 138.0, 69.0), tone)
        along = (side * math.cos(rise), -math.sin(rise), 0.0)
        bend = rng.uniform(0.08, 0.18) * length

        def rib(q):   # the point q of the way along the leaflet, which bends toward the frond's tip
            return add((128.0, 1024.0 * (1.0 - s) - bend * q * q, 0.0), scale(along, length * q))

        shapes.append((rib(0.0), rib(0.9), 3.2, 1.0, scale(green, 0.92), scale(green, 1.05), 0.9))   # joins the lobes
        lobes = max(3, round(length / 12.0))
        for k in range(lobes, 0, -1):
            for light, over, back in ((1.14, side, 0.65), (0.82, -side, 0.45)):   # toward the tip, toward the base
                q = (k - back) / lobes
                half = wide * min(0.6 + 2.0 * q, 1.32 * (1.0 - q ** 1.25))
                r = 0.51 * length / lobes * (1.0 - 0.35 * q * q)
                toward = normalize(add(scale((along[1], -along[0], 0.0), over), scale(along, 0.25 + 0.5 * q)))
                tip = add(rib(q), scale(toward, max(half - 0.7 * r, 0.5) * rng.uniform(0.94, 1.06)))
                lit = scale(green, light * (0.86 + 0.22 * q) * rng.uniform(0.94, 1.06))
                shapes.append((rib(q), tip, r, 0.62 * r, scale(lit, 0.93), scale(lit, 1.07), 0.72))
        shapes += [(rib(0.0), rib(0.5), 2.3, 1.5, pale, pale, 0.8), (rib(0.5), rib(0.97), 1.5, 0.8, pale, pale, 0.8)]
        s, side = s + 0.5 * gap / 1024.0, -side
    # The midrib, and the brown of its foot over it, which runs out in a point.
    shapes.append(((128.0, 1026.0), (128.0, 10.0), 5.6, 1.0, (138.0, 152.0, 92.0), (116.0, 150.0, 76.0), 0.68))
    shapes.append(((128.0, 1026.0), (128.0, 760.0), 7.0, 0.5, (74.0, 70.0, 42.0), (128.0, 144.0, 84.0), 0.7))
    return paint(256, 1024, shapes, (66.0, 108.0, 44.0))


def flower_picture():
    """256 x 256: a daisy, seen from above. 21 white petals, greyer toward the middle, each of three ridges side
    by side that end in three teeth; and a golden middle, whose florets stand at the golden angle, as a daisy's do."""
    rng = random.Random(5)
    shapes = []
    centre, gold = (128.0, 128.0, 0.0), (206.0, 146.0, 28.0)
    for petal in range(21):
        angle = 2.0 * math.pi * petal / 21.0 + rng.uniform(-0.04, 0.04)
        out, across = (math.cos(angle), math.sin(angle), 0.0), (-math.sin(angle), math.cos(angle), 0.0)
        reach, white = rng.uniform(107.0, 117.0), scale((246.0, 244.0, 236.0), rng.uniform(0.94, 1.0))
        for ridge, shorter in ((-1.0, 4.0), (1.0, 4.0), (0.0, 0.0)):
            base = add(centre, add(scale(out, 26.0), scale(across, 2.2 * ridge)))
            tip = add(centre, add(scale(out, reach - shorter), scale(across, 5.8 * ridge)))
            shapes.append((base, tip, 4.0, 6.4, (184.0, 188.0, 166.0), white, 0.84))
    shapes.append((centre, centre, 33.0, 33.0, gold, gold, 0.66))
    for floret in range(170):
        r, angle = 31.0 * math.sqrt((floret + 0.5) / 170.0), floret * GOLDEN
        place = add(centre, (r * math.cos(angle), r * math.sin(angle), 0.0))
        gold = scale((252.0, 210.0, 66.0), (0.8 + 0.2 * r / 31.0) * rng.uniform(0.92, 1.0))
        shapes.append((place, place, 2.5, 2.5, gold, gold, 0.66))
    return paint(256, 256, shapes)


# --- Barks: two pictures that repeat ---------------------------------------------------------------------------
# A bark is painted from its relief: first how high it is at every texel, then the colour that such a height has. The
# shader that lights the plants knows no relief, so the picture brings it along: dark where little of the sky is seen,
# a trifle lighter where the bark looks up, and no shadow to one side. Every field of numbers here fits onto itself at
# all four edges, and is a function: a row of the picture in, the numbers of that row out.

BARK_W, BARK_H = 512, 1024               # texels of a bark's picture
BARK_WIDE, BARK_HIGH = 0.75, 4.0         # metres: how large it is on a trunk
COARSE = 4                               # what changes slowly is worked out at every fourth texel only
# Their means, linear: as light as a photograph would be. A tint brings them to the colour of the bark (see `write`).
BARK_MEANS = {"oakbark.png": (0.24, 0.21, 0.17), "pinebark.png": (0.30, 0.215, 0.15)}


def noise(rng, across, up, layers=1, fall=0.5):
    """Random numbers on a grid of `across` x `up` points, drawn large and smooth; then the same twice as fine and
    `fall` as strong, and so on: about -1 to 1."""
    grids, strength, everything = [], 1.0, sum(fall ** i for i in range(layers))
    for _ in range(layers):
        places = [x * across / BARK_W for x in range(BARK_W)]
        ways = [(int(f), (int(f) + 1) % across, ramp(0.0, 1.0, f % 1.0)) for f in places]
        points = [[rng.uniform(-1.0, 1.0) * strength / everything for _ in range(across)] for _ in range(up)]
        grids.append([[line[a] + (line[b] - line[a]) * t for a, b, t in ways] for line in points])
        across, up, strength = min(2 * across, BARK_W), min(2 * up, BARK_H), strength * fall

    def row(y):
        total = [0.0] * BARK_W
        for grid in grids:
            f = y * len(grid) / BARK_H
            t = ramp(0.0, 1.0, f % 1.0)
            total = [s + a + (b - a) * t for s, a, b in zip(total, grid[int(f)], grid[(int(f) + 1) % len(grid)])]
        return total
    return row


def crests(rng, count, spread, wander, soft, lying=False):
    """About `count` crests side by side across the picture, or with `lying` one above the other, that bend, fork and
    end as the ridges of a bark do: 1 on a crest, -1 in the middle between two, near 0 where one forks. They are a sum
    of waves that differ a little in length (`spread`); each changes its strength and its place on its way, about
    `wander` times. With complex numbers the sum tells its size too, and divided by that all crests are alike."""
    along, across = (BARK_W, BARK_H) if lying else (BARK_H, BARK_W)
    slow, reach = along // COARSE, round(2.3 * wander)

    def circle(turns, n):
        return [complex(math.cos(a), math.sin(a)) for a in (2.0 * math.pi * turns * i / n for i in range(n))]
    changes = [(math.exp(-0.5 * (m / wander) ** 2), circle(m, slow)) for m in range(-reach, reach + 1)]
    sums, power = [[0j] * (slow if lying else across) for _ in range(across if lying else slow)], 0.0
    for k in range(max(1, round(count - 2.3 * spread)), round(count + 2.3 * spread) + 1, 2 if lying else 1):
        share, strength = math.exp(-0.5 * ((k - count) / spread) ** 2), [0j] * slow
        for weight, turning in changes:
            c = complex(rng.gauss(0.0, 1.0), rng.gauss(0.0, 1.0)) * share * weight
            power += 2.0 * (share * weight) ** 2
            strength = [s + c * t for s, t in zip(strength, turning)]
        wave = circle(k, across)
        for i, p in enumerate(wave if lying else strength):
            sums[i] = [s + p * t for s, t in zip(sums[i], strength if lying else wave)]
    ways = [(i // COARSE, (i // COARSE + 1) % slow, i % COARSE / COARSE) for i in range(along)]
    soft *= power

    def row(y):
        if lying:
            total = [sums[y][i] + (sums[y][j] - sums[y][i]) * t for i, j, t in ways]
        else:
            i, j, t = ways[y]
            total = [a + (b - a) * t for a, b in zip(sums[i], sums[j])]
        return [z.real / math.sqrt(z.real * z.real + z.imag * z.imag + soft) for z in total]
    return row


class Cells:
    """Cells round scattered points, `across` x `up` of them in the picture, each about `long` times as high as wide:
    every place belongs to the point that is nearest to it (Voronoi). Heights are measured `long` times too short, so
    that the nearest is one of nine."""

    def __init__(self, rng, across, up, long, scatter=0.85):
        self.across, self.up, self.long = across, up, long
        self.wide, self.high = BARK_WIDE / across, BARK_HIGH / up / long
        self.points = [[(rng.random() * scatter + 0.5 - 0.5 * scatter, rng.random() * scatter + 0.5 - 0.5 * scatter)
                        for _ in range(across)] for _ in range(up)]
        luck = [rng.random() for _ in range(across * up)]
        self.near, self.borders = [], []   # by square of the grid, the points in and round it; by point, its borders
        for j in range(up):
            for i in range(across):
                self.near.append([self.point(i + a, j + b) for b in (-1, 0, 1) for a in (-1, 0, 1)])
                x, y, n = self.point(i, j)
                lines = []
                for qx, qy, m in (self.point(i + a, j + b) for b in range(-2, 3) for a in range(-2, 3) if a or b):
                    d = math.hypot(qx - x, qy - y)
                    lines.append((0.5 * d, (qx - x) / d, (qy - y) / d, (luck[n] + luck[m]) % 1.0))
                self.borders.append(sorted(lines))   # half the way to another point, and the direction; nearest first

    def point(self, i, j):
        x, y = self.points[j % self.up][i % self.across]
        return (i + x) * self.wide, (j + y) * self.high, (j % self.up) * self.across + i % self.across

    def ask(self, x, y):
        """For a place, in metres from the picture's left edge and down from its top: whose cell it is in, how far the
        nearest border is, how upright that is (0 to 1), and a random number that the border has for its own."""
        x, y = x % BARK_WIDE, y % BARK_HIGH / self.long
        best = border = 1e9
        for qx, qy, n in self.near[int(y / self.high) % self.up * self.across + int(x / self.wide) % self.across]:
            d = (qx - x) * (qx - x) + (qy - y) * (qy - y)
            if d < best:
                best, who, px, py = d, n, qx, qy
        x, y, far = x - px, y - py, math.sqrt(best)
        for half, ux, uy, luck in self.borders[who]:
            if half - far > border:
                break                   # and no other can be nearer
            d = half - x * ux - y * uy
            if d < border:
                border, upright, its = d, ux, luck
        return who, border, abs(upright), its


def blur(rows, rx, ry):
    """Every number becomes the mean of those up to rx beside it and up to ry above and below it."""
    n, h, wide, out = 2 * rx + 1, len(rows), [], []
    for row in rows:
        sums = list(accumulate(row[-rx:] + row + row[:rx], initial=0.0))
        wide.append([(b - a) / n for a, b in zip(sums, sums[n:])])
    total = [sum(column) for column in zip(*(wide[y % h] for y in range(-ry, ry + 1)))]
    for y in range(h):
        out.append([t / (2 * ry + 1) for t in total])
        total = [t + a - b for t, a, b in zip(total, wide[(y + ry + 1) % h], wide[y - ry])]
    return out


def relief(heights):
    """How light the texels of each row are because of their heights: darker where walls hide the sky, near by or
    further round, and a trifle lighter where the bark looks up than where it looks down."""
    far, close = blur(heights, 11, 4), blur(heights, 3, 1)
    for y, row in enumerate(heights):
        lit = []
        for h, a, b, above, below in zip(row, far[y], close[y], heights[y - 1], heights[(y + 1) % BARK_H]):
            sky = max(0.3, min(1.25, 1.0 + 0.58 * min(h - a, 0.12) + 0.85 * min(h - b, 0.05)))
            lit.append(sky * (1.0 + 0.45 * max(-0.3, min(0.3, below - above))))
        yield lit


def oak_bark():
    """An oak's: deep furrows that fork and close again on their way up, and lesser ones between them; ridges that
    cracks break into blocks, grey on their backs. Near the ground a green film, higher on one half of the picture."""
    rng = random.Random(4)
    slow, quick = noise(rng, 3, 10, 2), noise(rng, 8, 40, 2)
    rough, chips = noise(rng, 64, 150, 3, 0.6), noise(rng, 48, 80, 4, 0.65)
    cracks, where = crests(rng, 60.0, 15.0, 10.0, 0.15, lying=True), noise(rng, 22, 34, 2)
    deep, lesser, many = crests(rng, 14.0, 4.0, 11.0, 0.20), crests(rng, 26.0, 5.0, 13.0, 0.25), noise(rng, 8, 24, 3)
    fibre, grain = noise(rng, 256, 100, 2), noise(rng, 512, 1024)
    patch, pale = noise(rng, 5, 18, 3), noise(rng, 9, 36, 3)
    green, moss = noise(rng, 14, 60, 4, 0.6), noise(rng, 256, 512, 2)

    def bent(row, by):   # the row, read `by` texels further on
        ways = [(int(x), x % 1.0) for x in (BARK_W + x + s for x, s in enumerate(by))]
        return [row[i % BARK_W] + (row[(i + 1) % BARK_W] - row[i % BARK_W]) * t for i, t in ways]

    heights, faces = [], []
    for y in range(BARK_H):
        sway = [12.0 * a + 6.0 * b for a, b in zip(slow(y), quick(y))]          # texels: no furrow is straight
        big, small = bent(deep(y), sway), bent(lesser(y), [1.2 * s for s in sway])
        row, face = [], []
        for d, l, c, o, r, k, m, f in zip(big, small, cracks(y), where(y), rough(y), chips(y), many(y), fibre(y)):
            o = ramp(-0.2, 0.3, o)                                              # where the cracks are open
            bite = ramp(0.60, 0.98, c) * o                                      # they bite into the furrows' walls
            d += 0.30 * r - 0.38 * bite + 0.36 * m                              # where lesser ones are many, it closes
            l += 0.34 * r - 0.30 * bite
            high = min(0.70 * ramp(-1.08, -0.02, d) + 0.30 * ramp(-0.2, 0.75, d),
                       1.0 - (0.05 + 0.50 * ramp(-0.35, 0.55, m)) * (1.0 - ramp(-0.85, 0.05, l)))
            back = ramp(0.35, 0.8, high)
            row.append(high + back * (0.16 * k - 0.34 * ramp(0.88, 0.985, c) * (0.3 + 0.7 * o)) + 0.05 * f)
            face.append(0.08 * f * (0.4 + 0.6 * back) + 0.27 * k * back)
        heights.append(row)
        faces.append(face)

    ground, brown, grey = (0.027, 0.018, 0.012), (0.103, 0.069, 0.042), (0.142, 0.113, 0.082)
    light, film = (0.205, 0.182, 0.147), (0.062, 0.074, 0.023)
    side = [0.75 + 0.35 * math.cos(2.0 * math.pi * (x / BARK_W - 0.3)) for x in range(BARK_W)]
    for y, lit in enumerate(relief(heights)):
        up = (BARK_H - 0.5 - y) / BARK_H * BARK_HIGH                            # metres above the ground
        damp = max(math.exp(-up / 0.42), math.exp((up - BARK_HIGH) / 0.10))     # the picture's top is under the ground
        row, fields = [], (heights[y], faces[y], lit, grain(y), patch(y), pale(y), green(y), moss(y), side)
        for h, face, tone, g, p, q, n, z, s in zip(*fields):
            colour = mix(ground, brown, ramp(0.0, 0.65, h))
            colour = mix(colour, grey, min(1.0, ramp(0.45, 1.0, h) * (0.8 + 0.6 * p)))
            colour = mix(colour, light, 0.7 * ramp(0.80, 1.12, h + 0.4 * face) * ramp(-0.25, 0.45, q))
            colour = scale(colour, tone * (1.0 + face + 0.12 * p) * (1.0 + 0.07 * g))
            wet = damp * s + 0.35 * n
            if wet > 0.38:
                colour = mix(colour, scale(film, 0.40 + 0.7 * h + 0.5 * z), 0.72 * ramp(0.38, 0.95, wet))
            row.append(colour)
        yield row


def pine_bark():
    """A pine's: long plates between fissures, the upright ones wider than those that lie. A plate is a heap of thin
    scales, like pieces of a puzzle, each with a colour of its own, in small flakes; those beside a fissure lie deeper.
    Near the ground it is darker and greyer, above it is redder."""
    rng = random.Random(5)
    sway, bend, sag, dip = noise(rng, 3, 9, 2), noise(rng, 9, 28, 2), noise(rng, 5, 14, 2), noise(rng, 12, 40, 2)
    jag, jog, rough = noise(rng, 36, 100, 3, 0.6), noise(rng, 36, 100, 3, 0.6), noise(rng, 64, 180, 3, 0.6)
    fibre, grain, lumps = noise(rng, 200, 160, 2), noise(rng, 512, 1024), noise(rng, 12, 40, 4, 0.6)
    plates, scales, flakes = Cells(rng, 7, 11, 3.6, 0.95), Cells(rng, 22, 80, 1.5), Cells(rng, 40, 170, 1.4)
    dice = [(rng.random(), rng.random()) for _ in flakes.near]                  # how light each is, and its colour

    def fissure(border, upright, its):
        """How high the bark is there, 0 on the ground of a fissure and 1 on a plate; and how high its scales lie."""
        half = (0.0025 + 0.0100 * its ** 1.3) * (0.25 + 0.75 * ramp(0.15, 0.75, upright))     # metres: half its width
        grown = 0.65 * ramp(0.30, 0.10, (7.0 * its) % 1.0)                                    # some have grown together
        return max(ramp(0.25 * half, 1.1 * half + 0.004, border), grown), ramp(half, half + 0.026, border)
    beds = [fissure(*plates.ask(x, y * scales.long)[1:]) for x, y, _ in (nine[4] for nine in scales.near)]

    heights, faces, wide, high = [], [], BARK_WIDE / BARK_W, BARK_HIGH / BARK_H
    for y in range(BARK_H):
        row, face, bends = [], [], zip(sway(y), bend(y), sag(y), dip(y), jag(y), jog(y))
        for x, ((a, b, c, d, i, j), r, f, l) in enumerate(zip(bends, rough(y), fibre(y), lumps(y))):
            px, py = (x + 16.0 * a + 15.0 * b) * wide, (y + 8.0 * c + 4.0 * d) * high   # no border is straight,
            i, j = 8.0 * i * wide, 3.2 * j * high                                       # and none is smooth
            _, border, upright, its = plates.ask(px + 0.5 * i, py + 0.5 * j)
            one, rim, _, shade = scales.ask(px + i, py + j)
            two, crack, _, open_ = flakes.ask(px + 1.3 * i, py + 1.3 * j)
            bed, step = beds[one]
            plate = fissure(border + 0.0018 * r, upright, its)[0] * (0.25 + 0.75 * bed)
            rim = (1.0 - ramp(0.0004, 0.0022, rim + 0.0006 * r)) * (0.35 + 0.65 * shade)
            crack = 1.0 - ramp(0.0003, 0.0016, crack) if open_ > 0.45 else 0.0
            (light, hue), (light2, hue2) = dice[one], dice[two]
            lies = 0.10 * light + 0.05 * light2 - 0.10 * rim - 0.05 * crack + 0.10 * l
            row.append(plate * (0.75 + 0.25 * step) + lies * ramp(0.3, 0.7, plate))
            tone = (0.62 + 0.40 * step) * (1.0 + 0.10 * f + 0.12 * l) * (0.86 + 0.20 * light + 0.12 * light2)
            face.append((plate, 0.62 * hue + 0.33 * hue2 + 0.30 * l + 0.14 * (1.0 - step),
                         tone * (1.0 - (0.38 * rim + 0.22 * crack) * plate)))
        heights.append(row)
        faces.append(face)

    ground, brown = (0.042, 0.025, 0.016), (0.150, 0.091, 0.054)
    rust, buff = (0.220, 0.118, 0.062), (0.208, 0.153, 0.110)
    for y, lit in enumerate(relief(heights)):
        up = (BARK_H - 0.5 - y) / BARK_H * BARK_HIGH
        red = ramp(0.4, 1.8, up) * ramp(3.95, 3.45, up)
        row = []
        for (plate, hue, tone), light, g in zip(faces[y], lit, grain(y)):
            colour = mix(brown, rust, min(1.0, ramp(0.45, 0.85, hue) * (0.5 + 0.6 * red)))
            colour = mix(colour, buff, min(1.0, ramp(0.52, 0.22, hue) * (0.95 - 0.35 * red)))
            tone *= light * (0.82 + 0.25 * red) * (1.0 + 0.07 * g)
            row.append(scale(mix(ground, colour, ramp(0.05, 0.80, plate)), tone))
        yield row


def few_colours(texels):
    """256 colours that stand for all of a picture's, the darkest first, and each texel's number among them. All colours
    lie in one box. The box with the most to tell apart is cut in two, across its longest side, so that half of its
    texels lie on either side; and so on, until there are 256 (Heckbert's median cut). Each stands for its mean."""
    sums = {}   # by colour (those less than 4 apart count as one): its texels, and their red, green and blue together
    for r, g, b in texels:
        s = sums.setdefault((r >> 2, g >> 2, b >> 2), [0, 0, 0, 0])
        s[0] += 1
        s[1] += r
        s[2] += g
        s[3] += b

    def box(cells):
        spans = [max(c[k] for c in cells) - min(c[k] for c in cells) for k in range(3)]
        side = spans.index(max(spans))
        return spans[side] * sum(sums[c][0] for c in cells) ** 0.6, sorted(cells, key=lambda c: c[side])
    boxes = [box(list(sums))]
    while len(boxes) < 256:
        boxes.sort()
        _, cells = boxes.pop()
        half, cut = 0.5 * sum(sums[c][0] for c in cells), 0
        while half > 0.0 and cut < len(cells) - 1:
            half -= sums[cells[cut]][0]
            cut += 1
        boxes += [box(cells[:cut]), box(cells[cut:])]
    means = []
    for _, cells in boxes:
        n = sum(sums[c][0] for c in cells)
        means.append((tuple(round(sum(sums[c][k] for c in cells) / n) for k in (1, 2, 3)), cells))
    means.sort(key=lambda m: sum(m[0]))
    number = {c: i for i, (_, cells) in enumerate(means) for c in cells}
    return [colour for colour, _ in means], [number[r >> 2, g >> 2, b >> 2] for r, g, b in texels]


def write_bark(path, rows):
    """A bark's picture as a PNG with a palette: 256 colours, and a byte for each texel. All colours are first made
    lighter alike, so that their mean is the one in BARK_MEANS."""
    texels, mean = [t for row in rows for t in row], BARK_MEANS[os.path.basename(path)]
    r, g, b = (4095.0 * m * len(texels) / sum(t[k] for t in texels) for k, m in enumerate(mean))
    linear = [i / 4095.0 for i in range(4096)]
    srgb = [round(255.0 * (12.92 * c if c <= 0.0031308 else 1.055 * c ** (1.0 / 2.4) - 0.055)) for c in linear]
    colours, numbers = few_colours([(srgb[min(4095, int(t[0] * r))], srgb[min(4095, int(t[1] * g))],
                                     srgb[min(4095, int(t[2] * b))]) for t in texels])
    rows = b"".join(b"\x00" + bytes(numbers[y * BARK_W:(y + 1) * BARK_W]) for y in range(BARK_H))
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", struct.pack(">IIBBBBB", BARK_W, BARK_H, 8, 3, 0, 0, 0))
                + png_chunk(b"PLTE", b"".join(bytes(colour) for colour in colours))
                + png_chunk(b"IDAT", zlib.compress(rows, 9)) + png_chunk(b"IEND", b""))


# --- Writing -------------------------------------------------------------------------------------------------

def number(x, places=4):
    text = f"{x:.{places}f}".rstrip("0").rstrip(".")
    return "0" if text in ("", "-0") else text


def material_text(root, name, colour=None, picture=None, tint=(1.0, 1.0, 1.0)):
    """A UsdPreviewSurface in `colour` (linear); or, with a picture, its colour and its alpha from one
    UsdUVTexture, so the importer uploads it once, its colour scaled by `tint` and its alpha cut at 0.5; or, with
    both, a bark: the picture repeats, nothing is cut, and the colour stands beside the connection, for whoever
    does not read pictures. (Where both are there, the connection counts.)"""
    path = f"/{root}/Materials/{name}"
    if picture is None:
        rgb = f"({number(colour[0], 3)}, {number(colour[1], 3)}, {number(colour[2], 3)})"
        return f"""
        def Material "{name}"
        {{
            token outputs:surface.connect = <{path}/Surface.outputs:surface>

            def Shader "Surface"
            {{
                uniform token info:id = "UsdPreviewSurface"
                color3f inputs:diffuseColor = {rgb}
                float inputs:roughness = 0.8
                token outputs:surface
            }}
        }}"""
    scale_text = ", ".join(number(c, 3) for c in tint)
    opaque = colour is not None
    wrap = "repeat" if opaque else "clamp"
    rgb = ", ".join(number(c, 3) for c in colour or ())
    beside = f"color3f inputs:diffuseColor = ({rgb})\n                " if opaque else ""
    cut = "" if opaque else f"""
                float inputs:opacity.connect = <{path}/Picture.outputs:a>
                float inputs:opacityThreshold = 0.5"""
    alpha = "" if opaque else "\n                float outputs:a"
    return f"""
        def Material "{name}"
        {{
            token outputs:surface.connect = <{path}/Surface.outputs:surface>

            def Shader "Surface"
            {{
                uniform token info:id = "UsdPreviewSurface"
                {beside}color3f inputs:diffuseColor.connect = <{path}/Picture.outputs:rgb>{cut}
                float inputs:roughness = 0.8
                token outputs:surface
            }}

            def Shader "Picture"
            {{
                uniform token info:id = "UsdUVTexture"
                asset inputs:file = @Textures/{picture}@
                token inputs:sourceColorSpace = "sRGB"
                token inputs:wrapS = "{wrap}"
                token inputs:wrapT = "{wrap}"
                float4 inputs:scale = ({scale_text}, 1)
                float2 inputs:st.connect = <{path}/Reader.outputs:result>
                float3 outputs:rgb{alpha}
            }}

            def Shader "Reader"
            {{
                uniform token info:id = "UsdPrimvarReader_float2"
                string inputs:varname = "st"
                float2 outputs:result
            }}
        }}"""


def mesh_text(root, name, mesh, double_sided):
    """One Mesh of triangles, with a normal and a uv per point, and its triangles as one GeomSubset per
    material, in the order the materials first appear."""
    materials = []
    for material, *_ in mesh.triangles:
        if material not in materials:
            materials.append(material)
    order = [t for m in materials for t in mesh.triangles if t[0] == m]
    points = ", ".join(f"({number(x)}, {number(y)}, {number(z)})" for x, y, z in mesh.points)
    normals = ", ".join(f"({number(x, 3)}, {number(y, 3)}, {number(z, 3)})" for x, y, z in mesh.normals)
    uvs = ", ".join(f"({number(u)}, {number(v)})" for u, v in mesh.uvs)
    indices = ", ".join(f"{a}, {b}, {c}" for _, a, b, c in order)
    subsets, face = "", 0
    for material in materials:
        count = sum(1 for t in order if t[0] == material)
        faces = ", ".join(str(i) for i in range(face, face + count))
        face += count
        subsets += f"""

        def GeomSubset "{material}" (
            prepend apiSchemas = ["MaterialBindingAPI"]
        )
        {{
            uniform token elementType = "face"
            uniform token familyName = "materialBind"
            int[] indices = [{faces}]
            rel material:binding = </{root}/Materials/{material}>
        }}"""
    return f"""
    def Mesh "{name}"
    {{
        uniform bool doubleSided = {1 if double_sided else 0}
        uniform token subdivisionScheme = "none"
        int[] faceVertexCounts = [{", ".join("3" for _ in order)}]
        int[] faceVertexIndices = [{indices}]
        point3f[] points = [{points}]
        normal3f[] normals = [{normals}] (
            interpolation = "vertex"
        )
        texCoord2f[] primvars:st = [{uvs}] (
            interpolation = "vertex"
        )
        uniform token subsetFamily:materialBind:familyType = "nonOverlapping"{subsets}
    }}"""


def write(plant, levels):
    root = plant["name"]
    used = []
    for mesh in levels:
        for material, *_ in mesh.triangles:
            if material not in used:
                used.append(material)
    path = os.path.join(OUT, root + ".usda")
    with open(path, "w", newline="\n") as f:
        f.write(f'#usda 1.0\n(\n    defaultPrim = "{root}"\n    metersPerUnit = 1\n    upAxis = "Y"\n)\n\n')
        f.write(f'def Xform "{root}"\n{{\n    def Scope "Materials"\n    {{')
        for material in used:
            part = material[len(root):]   # Bark, Leaf, Head or Far
            colour, picture = plant["colours"].get(part), plant["pictures"].get(part)
            tint = plant.get("tint", (1.0, 1.0, 1.0))
            if part == "Bark" and picture:   # the mean of the picture, times this, is the colour of the bark
                tint = tuple(c / m for c, m in zip(colour, BARK_MEANS[picture]))
            f.write(material_text(root, material, colour, picture, tint))
        f.write("\n    }\n")
        for i, mesh in enumerate(levels):
            f.write(mesh_text(root, f"LOD{i}", mesh, double_sided=plant["proxy"] is None or i < 2))
        f.write("\n}\n")
    counts = "; ".join(f"LOD{i} {len(m.triangles)} triangles, {m.cards} cards" for i, m in enumerate(levels))
    far = plant["colours"].get("Far")
    print(f"{root}: {counts}" + (f"; far colour {far}" if far else ""))
    return path


# --- The plants ----------------------------------------------------------------------------------------------
# Per level of branches: `children` it carries; for the level below the trunk, where they start along their
# parent (`start`, 0 to 1, up to `end` where one is given), the angle they leave it at (degrees, a range);
# `length`, and `radius` as a share of the parent's radius where they leave it; `sections` along and `segments`
# round; `taper`, how much thinner the tip is; `gnarl`, how much each section wanders (radians, at a radius of
# 1); `twist`, its turn about itself (radians a section). `force` turns each section toward +Y, by force /
# radius radians at most, or away from it where it is negative: a frond arches, and most where it is thin.
# Lengths and radii are EZ-Tree's units until build scales the plant to `height` metres; widths are metres.
# `crop`: the columns of the leaf picture that hold any leaf, as u0 and u1 (section 2); `outline`: the same for
# a strip, as shares of its `width`, section by section. `middle`: how high the crown's middle lies, for the
# normals; under the ground, the fern's fronds look up. Colours are linear.
# `wood`, of a tree or a bush: `girth`, the trunk's radius (metres), and `rule`, the power to which the radii of its
# branches add up to its own (Leonardo's is 2; measured trees lie between 1.8 and 2.6); a spire keeps the radii that it
# grew with. `spokes`: where the points of the trunk's rings stand round it (degrees), and how strong the root is there;
# `foot`: how much the trunk swells near the ground, how much it flares, and how much further a root and the rib above
# it reach; `rings`: the heights of rings beside those of the sections (metres); `crook`: how far the trunk's middle
# stands off its line, by height, because no tree is a pipe; `collar`: how much thicker a branch is where it comes out
# of the bark, and `collars`, how many of the trunk's branches get a ring more for it; `turn`, `north` (degrees) and
# `lift`: see bark_v. In `lod`, `sides` and `rings` go by a branch's order and the sides that it grew with. A twig that
# ends in a point needs half the triangles of one with an open end; the trunk has got the others.

BARK = (0.16, 0.10, 0.06)   # Chapter 37's

OAK = dict(name="OakTree", seed=35729, height=12.0, evergreen=False, tips=True, force=0.02, root=True,
           levels=[dict(children=6, length=37.24, radius=1.41, sections=8, segments=7, taper=0.73, gnarl=0.0, twist=-0.23),
                   dict(children=4, start=0.49, angle=(54, 54), length=11.08, radius=0.9, sections=6, segments=5,
                        taper=0.42, gnarl=-0.1, twist=0.42),
                   dict(children=3, start=0.06, angle=(58, 58), length=12.39, radius=0.69, sections=3, segments=3,
                        taper=0.69, gnarl=-0.15, twist=0.0),
                   dict(start=0.12, angle=(32, 32), length=7.16, radius=1.19, sections=1, segments=3, taper=0.75,
                        gnarl=0.09, twist=0.0)],
           leaves=dict(count=18, start=0.16, angle=(42, 42), size=2.5, variance=0.7),
           crop=(177 / 1024, 846 / 1024), pictures={"Leaf": "oak.png", "Bark": "oakbark.png"},
           tint=(0.551, 0.664, 0.682),   # oak.png's leaves average (0.127, 0.226, 0.044); times this, Leaves
           colours={"Bark": (0.12, 0.09, 0.06), "Far": (0.07, 0.15, 0.03)},   # Far: Chapter 37's Leaves
           proxy="ball on a trunk", proxy_grow=1.2,
           wood=dict(girth=0.225, rule=2.4, foot=(0.10, 0.16, 0.60, 0.05), collar=0.45, collars=6,
                     spokes=[(0, 1.0), (19, 0.9), (48, 0.0), (76, 0.55), (102, 0.0), (128, 1.15), (147, 1.05),
                             (174, 0.0), (201, 0.7), (227, 0.0), (254, 0.95), (272, 1.05), (301, 0.0), (330, 0.35)],
                     rings=(-0.3, 0.0, 0.12, 0.26, 0.46, 1.2, 2.0, 2.85, 3.65), turn=3.65, north=234, lift=0.3,
                     crook=[(0.0, 0.0), (1.0, 0.03), (2.1, -0.03), (3.2, 0.024), (4.6, -0.02), (6.0, 0.0), (9.0, 0.0)]),
           lod=[dict(sides={(0, 7): 14, (1, 5): 7, (1, 7): 5, (2, 7): 3, (3, 7): 3}),
                dict(sides={(0, 7): 14, (1, 5): 7, (1, 7): 5, "others": 3}, stride=3, every=4, grow=1.6,
                     rings={(0, 7): (0, 2, 5, 7, 9, 12, 15, 17), (1, 5): (0, 3, 5, 7), (1, 7): (0, 3, 8),
                            (2, 5): (0, 2, 4, 6), (3, 5): (0, 2, 4, 6),
                            (2, 7): (0, 2, 4, 6, 8), (3, 7): (0, 2, 4, 6, 8)})])

PINE = dict(name="PineTree", seed=13977, height=14.0, evergreen=True, tips=False, force=-0.003, root=True,
            levels=[dict(children=82, length=50.0, radius=1.05, sections=12, segments=8, taper=0.7, gnarl=0.05, twist=0.0),
                    dict(start=0.27, angle=(110, 110), length=23.87, radius=0.36, sections=5, segments=3, taper=0.7,
                         gnarl=0.08, twist=0.0)],
            leaves=dict(count=30, start=0.09, angle=(39, 39), size=1.435, variance=0.201),
            crop=(111 / 1024, 913 / 1024), pictures={"Leaf": "pine.png", "Bark": "pinebark.png"},
            tint=(0.339, 0.611, 1.290),   # pine.png's needles average (0.118, 0.180, 0.031); times this, Needles
            colours={"Bark": BARK, "Far": (0.04, 0.11, 0.04)},   # Far: Chapter 37's Needles
            proxy="two cones on a trunk", proxy_grow=0.42,
            wood=dict(foot=(0.0, 0.12, 0.42, 0.02), collar=0.5, collars=15, rings=(-0.3, 0.06, 0.36), crook=[],
                      spokes=[(0, 0.9), (22, 1.0), (55, 0.0), (86, 0.7), (107, 0.6), (140, 0.0),
                              (171, 1.0), (195, 1.1), (230, 0.0), (263, 0.8), (285, 0.7), (322, 0.0)]),
            lod=[dict(sides={(0, 8): 12}),
                 dict(sides={(0, 8): 12, "others": 3}, stride=2, every=3, grow=1.35,
                      rings={(0, 8): (0, 1, 3, 5, 6, 8, 9, 11, 12, 13, 14, 15)})])

BUSH = dict(name="Bush", seed=45590, height=1.4, evergreen=False, tips=True, force=0.0, root=False,
            levels=[dict(children=8, length=0.1, radius=0.58, sections=3, segments=3, taper=0.7, gnarl=0.11, twist=0.3),
                    dict(children=3, start=0.53, angle=(21.5, 21.5), length=15.3, radius=0.95, sections=3, segments=3,
                         taper=0.7, gnarl=0.09, twist=-0.07),
                    dict(start=0.33, angle=(62.6, 62.6), length=8.0, radius=0.76, sections=2, segments=3, taper=0.7,
                         gnarl=0.05, twist=0.0)],
            leaves=dict(count=6, start=0.0, angle=(55, 55), size=3.9, variance=0.717),
            crop=(177 / 1024, 846 / 1024), pictures={"Leaf": "oak.png", "Bark": "oakbark.png"},
            tint=(0.787, 0.752, 0.909),   # oak.png's leaves, lighter and yellower: (0.10, 0.17, 0.04)
            colours={"Bark": (0.12, 0.09, 0.06), "Far": (0.10, 0.17, 0.04)},
            proxy="ball", proxy_grow=1.2,
            wood=dict(girth=0.042, rule=2.0, foot=(0.0, 0.0, 0.0, 0.0), collar=0.3, collars=0, rings=(), crook=[]),
            lod=[dict(sides={(1, 3): 5}),
                 dict(sides={"others": 3}, stride=3, every=2, grow=1.41, rings={(1, 3): (0, 1, 2, 3)})])

# The fern's wide angle and force, and the flower's height and its blades' length, are odd numbers for a reason:
# with them the engine finds balls of 1.956 m and 0.276 m round the two (section 9), which the chapter counts with.
FERN = dict(name="Fern", seed=114725, height=0.9, evergreen=False, tips=False, force=-0.2078, root=False,
            levels=[dict(children=9, length=0.05, radius=1.0, sections=1, segments=3, taper=0.0, gnarl=0.0,
                         twist=0.0, shape=None),
                    dict(start=0.0, angle=(23, 61.75), length=1.0, radius=1.0, sections=5, segments=2, taper=0.5,
                         gnarl=0.04, twist=0.0, shape="ribbon", material="Leaf", width=0.4,
                         outline=(0.1, 0.82, 1.0, 0.82, 0.57, 0.1))],
            crop=None, middle=-0.6, pictures={"Leaf": "fern.png"},
            colours={},
            proxy=None,
            lod=[dict(), dict(stride=3, fronds=5, grow=1.35, outline=(0.9, 0, 0, 1.0, 0, 0.1))])   # sections 0, 3, 5

FLOWER = dict(name="Flower", seed=65, height=0.4025, evergreen=False, tips=False, force=-0.000923, root=False,
              levels=[dict(children=2, length=0.4, radius=0.01, sections=3, segments=3, taper=0.3, gnarl=0.00868,
                           twist=0.0),
                      dict(start=0.02, end=0.4, angle=(16, 34), length=0.1989, radius=0.5, sections=3, segments=2,
                           taper=0.3, gnarl=0.0, twist=0.0, shape="ribbon", material="Bark", width=0.04,
                           outline=(0.4, 1.0, 0.75, 0.0))],
              head=dict(size=0.14, lean=54.7),   # degrees: the cards stand as a cube's faces do on its corner
              crop=None, pictures={"Head": "flower.png"},
              colours={"Bark": (0.11, 0.21, 0.05)},   # the stem and its two blades
              proxy=None,
              lod=[dict(), dict(stride=3, spike=True, grow=2.2)])

PLANTS = [OAK, PINE, BUSH, FERN, FLOWER]


def sha256(path):
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


def main():
    os.makedirs(os.path.join(OUT, "Textures"), exist_ok=True)   # the first run makes the folders
    written, bases = [], set()
    for plant in PLANTS:
        levels = build(plant)
        written.append(write(plant, levels))
        bases |= {round(mesh.uvs[i][1], 4) for mesh in levels for i in mesh.bases}
    names = ("fern.png", "flower.png", "oakbark.png", "pinebark.png")
    pictures = [os.path.join(OUT, "Textures", name) for name in names]
    if not NO_PICTURES:
        write_png(pictures[0], 256, 1024, fern_picture())
        write_png(pictures[1], 256, 256, flower_picture())
        write_bark(pictures[2], oak_bark())
        write_bark(pictures[3], pine_bark())
    written += [path for path in pictures if os.path.exists(path)]

    print(f"cards: base t = {', '.join(number(t) for t in sorted(bases))}")   # section 2's contract, checked
    for path in written:
        print(f"{sha256(path)}  {path}")


if __name__ == "__main__":
    main()
