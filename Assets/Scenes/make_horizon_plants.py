# Assets/Scenes/make_horizon_plants.py
# Writes Chapter 39's plants into Horizon/Plants/: OakTree.usda, PineTree.usda, Bush.usda, Fern.usda and
# Flower.usda, and the two pictures it draws, Textures/fern.png and Textures/flower.png. Run once, from
# Assets/Scenes/:
#     python make_horizon_plants.py [--bare] [--no-crop] [--flip-v] [--black-fill]
# Plain Python 3, standard library only. Not part of the build: what it writes is committed.
#
# The way the trees grow, branch on branch, and the way their leaves are laid as cards, follow EZ-Tree by
# Daniel Greenheck (https://github.com/dgreenheck/ez-tree, commit dcf309b), and so do the numbers of the oak,
# the pine and the bush. This program was written from reading EZ-Tree's src/lib/tree.js; it is offered
# under EZ-Tree's licence, which follows. The leaf pictures oak.png, pine.png and ash.png in
# Horizon/Plants/Textures/ are EZ-Tree's, unchanged.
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
# engine's uv.y = 1; every leaf's normal points away from the middle of the leaves; and the materials are
# <Plant>Bark first where the plant has one (the fern has none), then <Plant>Leaf, <Plant>Head or <Plant>Far,
# at every level.

import hashlib
import math
import os
import random
import struct
import sys
import zlib

OUT = os.path.join("Horizon", "Plants")
FLAGS = set(sys.argv[1:])
BARE       = "--bare" in FLAGS         # section 1: the branches, and no leaves
NO_CROP    = "--no-crop" in FLAGS      # section 2's control: every card the picture's whole square
FLIP_V     = "--flip-v" in FLAGS       # section 2's control: every picture upside down on its card
BLACK_FILL = "--black-fill" in FLAGS   # section 8's control: black under the drawn pictures' clear texels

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


def spread(count, start, angle, sections, rng):
    """Where `count` things leave a branch: one in each of `count` equal stretches from `start` to the tip,
    at a random point of it; turned round the branch by the golden angle, so that no two line up; tilted
    from it by an angle in degrees, drawn from `angle`, a (low, high) range."""
    offset = 2.0 * math.pi * rng.random()
    places = []
    for i in range(count):
        t = start + (i + rng.random()) * (1.0 - start) / count
        point, frame, radius = along(sections, t)
        frame = frame.turned(frame.axis, offset + i * GOLDEN + rng.uniform(-0.3, 0.3))
        frame = frame.turned(frame.side, math.radians(rng.uniform(*angle)))
        places.append((t, point, frame, radius))
    return places


def children(plant, level, sections, rng, out):
    p = plant["levels"][level]
    for t, point, frame, radius in spread(plant["levels"][level - 1]["children"], p["start"], p["angle"],
                                          sections, rng):
        length = p["length"] * ((1.0 - t) if plant["evergreen"] else 1.0)   # an evergreen grows a cone
        grow(plant, level, point, frame, length, p["radius"] * radius, rng, out)


def leaf_size(plant, rng):
    leaf = plant["leaves"]
    return leaf["size"] * (1.0 + rng.uniform(-leaf["variance"], leaf["variance"]))


def leaves(plant, sections, rng, out):
    leaf = plant["leaves"]
    for t, point, frame, radius in spread(leaf["count"], leaf["start"], leaf["angle"], sections, rng):
        out.leaves.append((point, frame, leaf_size(plant, rng)))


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
    """A branch: a ring of `segments` points round each section, joined by quads. Ring point k sits at the
    angle 2 pi k / segments; the first point is repeated at the end, so that u can run from 0 to 1 round it."""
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


def ribbon(mesh, material, sections, width, narrowing):
    """A frond or a blade: a flat strip along a branch, `width` metres across its frame's side and narrowing by
    `narrowing` of that to its tip, facing its frame's front; u across it, t = 0 at its base."""
    first = len(mesh.points)
    for ring, (point, frame, radius) in enumerate(sections):
        t = ring / (len(sections) - 1)
        for u in (0.0, 1.0):
            across = (u - 0.5) * width * (1.0 - narrowing * t)
            mesh.vertex(add(point, scale(frame.side, across)), frame.front, (u, 1.0 - t if FLIP_V else t))
    for ring in range(len(sections) - 1):
        a = first + 2 * ring
        mesh.quad(material, a, a + 1, a + 3, a + 2)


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
    """Round +Y, from radius r0 at height y0 to r1 at y1: a trunk (r1 > 0), or a cone to a point (r1 = 0)."""
    def ring(r, y, lean):
        return [mesh.vertex((r * math.cos(a), y, -r * math.sin(a)), normalize((math.cos(a), lean, -math.sin(a))), (0.0, 0.0))
                for a in (2.0 * math.pi * s / sides for s in range(sides))]
    lean = (r0 - r1) / (y1 - y0)   # how far the side leans in: its normal leans up as much
    ring0 = ring(r0, y0, lean)
    if r1 > 0.0:
        ring1 = ring(r1, y1, lean)
        for s in range(sides):
            mesh.quad(material, ring0[s], ring0[(s + 1) % sides], ring1[(s + 1) % sides], ring1[s])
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


def mesh_level(plant, skeleton, detail, centre):
    """LOD0 or LOD1 (`detail`): every branch as a tube or a ribbon, through every `stride`th section with
    `segments` times as many sides; and every `every`th leaf card, `grow` times as large, so that fewer cards
    still fill the crown."""
    mesh = Mesh()
    name = plant["name"]
    stride = detail.get("stride", 1)
    fronds = 0
    for level, sections, segments in skeleton.branches:
        p = plant["levels"][level]
        if p.get("shape") == "ribbon":   # a frond or a blade
            fronds += 1
            keep = detail.get("fronds", 1)
            if keep == 0 or (fronds - 1) % keep:
                continue
            first = len(mesh.points)
            ribbon(mesh, name + p["material"], kept(sections, stride), p["width"], p["narrowing"])
            if p["material"] == "Leaf":
                crowned(mesh, first, centre)
        elif p.get("shape", "tube") == "tube":
            tube(mesh, name + "Bark", kept(sections, stride), max(3, round(segments * detail.get("segments", 1.0))))
    if "leaves" in plant and not BARE:
        for index, (point, frame, size) in enumerate(skeleton.leaves):
            if index % detail.get("every", 1) == 0:
                first = len(mesh.points)
                card(mesh, name + "Leaf", point, frame, size * detail.get("grow", 1.0), True, plant["crop"])
                crowned(mesh, first, centre)
    if "head" in plant:   # the flower's head, on the stem's tip: crossed cards and, at LOD0, a flat one
        tip, frame, radius = skeleton.branches[0][1][-1]
        size = plant["head"]["size"]
        middle = add(tip, scale(frame.axis, 0.5 * size))
        first = len(mesh.points)
        card(mesh, name + "Head", tip, frame, size, True, None)
        if detail.get("flat", True):
            flat = frame.turned(frame.side, math.radians(90.0 - plant["head"]["tilt"]))
            card(mesh, name + "Head", sub(middle, scale(flat.axis, 0.5 * size)), flat, size, False, None)
        crowned(mesh, first, tip)   # away from the stem's tip: the head lights like a dome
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
    metres; a root under the trunk; and the three levels."""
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
    if plant["root"]:   # the trunk's foot goes 1 m into the ground, so that it stands in a slope (Chapter 37)
        level, sections, segments = skeleton.branches[0]
        skeleton.branches[0] = (level, [((0.0, -1.0, 0.0),) + sections[0][1:]] + sections[1:], segments)
    low, high = crown_box(skeleton)
    centre = mix(low, high, 0.5)
    levels = [mesh_level(plant, skeleton, detail, centre) for detail in plant["lod"]]
    if plant["proxy"]:
        levels.append(proxy(plant, low, high, skeleton.branches[0][1][0][2]))
    else:
        levels.append(levels[1])   # small enough that LOD1 stands in for itself
    return levels


# --- Pictures (section 8): the fern's frond and the flower's head, drawn ---------------------------------------

def write_png(path, width, height, rgba):
    """An 8-bit RGBA PNG: a signature, then chunks of length, type, data and a CRC: the header, the pixels
    (each row behind a 0, 'no filter') compressed by zlib, and the end."""
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
    rows = b"".join(b"\x00" + bytes(rgba[y * width * 4:(y + 1) * width * 4]) for y in range(height))
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


def segment_distance(p, a, b):
    """How far p is from the line segment a-b, and how far along it (0 to 1) the nearest point is."""
    ab, ap = (b[0] - a[0], b[1] - a[1]), (p[0] - a[0], p[1] - a[1])
    span = ab[0] * ab[0] + ab[1] * ab[1]
    t = max(0.0, min(1.0, (ap[0] * ab[0] + ap[1] * ab[1]) / span)) if span > 0.0 else 0.0
    return math.hypot(ap[0] - t * ab[0], ap[1] - t * ab[1]), t


def paint(width, height, shapes):
    """A picture of strokes. Each shape is (a, b, r0, r1, colour): a stroke from a to b, r0 texels wide at a
    and r1 at b, rounded at its ends. A texel's alpha falls from 1 to 0 over the two texels across the
    stroke's edge, so a mip level never sees a hard step; its colour is the nearest stroke's. Clear texels
    take the mean colour of the leaf (--black-fill: black), so that a mip level, which averages texels, does
    not darken the leaf's edge."""
    alpha = [0.0] * (width * height)
    colour = [None] * (width * height)
    for a, b, r0, r1, rgb in shapes:
        x0, x1 = int(min(a[0], b[0]) - max(r0, r1) - 2), int(max(a[0], b[0]) + max(r0, r1) + 3)
        y0, y1 = int(min(a[1], b[1]) - max(r0, r1) - 2), int(max(a[1], b[1]) + max(r0, r1) + 3)
        for y in range(max(y0, 0), min(y1, height)):
            for x in range(max(x0, 0), min(x1, width)):
                d, t = segment_distance((x + 0.5, y + 0.5), a, b)
                cover = max(0.0, min(1.0, 0.5 - (d - (r0 + (r1 - r0) * t)) / 2.0))
                i = y * width + x
                if cover > alpha[i]:
                    alpha[i], colour[i] = cover, rgb
    covered = [colour[i] for i in range(width * height) if alpha[i] >= 0.5]
    mean = tuple(round(sum(c[k] for c in covered) / len(covered)) for k in range(3))
    fill = (0, 0, 0) if BLACK_FILL else mean
    rgba = bytearray()
    for i in range(width * height):
        rgba += bytes(colour[i] if colour[i] else fill) + bytes([round(255 * alpha[i])])
    return rgba


def fern_picture():
    """256 x 1024: a frond, base at the bottom. A stem up the middle, and 24 pairs of leaflets that grow longer
    to a third of the way up and shorter to the tip, angled toward it."""
    shapes = [((128.0, 1024.0), (128.0, 16.0), 5.0, 1.5, (52, 84, 34))]
    for pair in range(24):
        s = 0.12 + 0.85 * pair / 23.0                   # how far up the frond, 0 at the base, 1 at the tip
        length = 118.0 * (0.55 + 0.45 * s / 0.33 if s < 0.33 else 1.0 - 0.9 * (s - 0.33) / 0.67)
        y = 1024.0 - 1000.0 * s
        for side in (-1.0, 1.0):
            tip = (128.0 + side * length * 0.94, y - length * 0.34)   # 20 degrees up from the level
            shapes.append(((128.0, y), tip, 9.0 * (0.5 + 0.5 * length / 118.0), 1.5, (66, 108, 44)))
    return paint(256, 1024, shapes)


def flower_picture():
    """256 x 256: five white petals round a golden middle, seen from above."""
    shapes = []
    for petal in range(5):
        angle = 2.0 * math.pi * petal / 5.0 + 0.3
        direction = (math.cos(angle), math.sin(angle))
        shapes.append(((128.0 + 34.0 * direction[0], 128.0 + 34.0 * direction[1]),
                       (128.0 + 92.0 * direction[0], 128.0 + 92.0 * direction[1]), 24.0, 30.0, (240, 238, 228)))
    shapes.append(((128.0, 128.0), (128.0, 128.0), 0.001, 26.0, (226, 178, 40)))
    return paint(256, 256, shapes)


# --- Writing -------------------------------------------------------------------------------------------------

def number(x, places=4):
    text = f"{x:.{places}f}".rstrip("0").rstrip(".")
    return "0" if text in ("", "-0") else text


def material_text(root, name, colour=None, picture=None, tint=(1.0, 1.0, 1.0)):
    """A UsdPreviewSurface in `colour` (linear); or, with a picture, its colour and its alpha from one
    UsdUVTexture, so the importer uploads it once, its colour scaled by `tint` and its alpha cut at 0.5. No
    colour is written beside the connection: TinyUSDZ would keep the colour and drop the connection."""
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
    return f"""
        def Material "{name}"
        {{
            token outputs:surface.connect = <{path}/Surface.outputs:surface>

            def Shader "Surface"
            {{
                uniform token info:id = "UsdPreviewSurface"
                color3f inputs:diffuseColor.connect = <{path}/Picture.outputs:rgb>
                float inputs:opacity.connect = <{path}/Picture.outputs:a>
                float inputs:opacityThreshold = 0.5
                float inputs:roughness = 0.8
                token outputs:surface
            }}

            def Shader "Picture"
            {{
                uniform token info:id = "UsdUVTexture"
                asset inputs:file = @Textures/{picture}@
                token inputs:sourceColorSpace = "sRGB"
                token inputs:wrapS = "clamp"
                token inputs:wrapT = "clamp"
                float4 inputs:scale = ({scale_text}, 1)
                float2 inputs:st.connect = <{path}/Reader.outputs:result>
                float3 outputs:rgb
                float outputs:a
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
            f.write(material_text(root, material, plant["colours"].get(part), plant["pictures"].get(part),
                                  plant.get("tint", (1.0, 1.0, 1.0))))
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
# parent (`start`, 0 to 1), the angle they leave it at (degrees, a range); `length`, and `radius` as a share
# of the parent's radius where they leave it; `sections` along and `segments` round; `taper`, how much
# thinner the tip is; `gnarl`, how much each section wanders (radians, at a radius of 1); `twist`, its turn
# about itself (radians a section). `force` turns each section toward +Y, by force / radius radians at most.
# Lengths and radii are EZ-Tree's units until build scales the plant to `height` metres; widths are metres.
# `crop`: the columns of the leaf picture that hold any leaf, as u0 and u1 (section 2). Colours are linear.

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
           crop=(177 / 1024, 846 / 1024), pictures={"Leaf": "oak.png"},
           tint=(0.551, 0.664, 0.682),   # oak.png's leaves average (0.127, 0.226, 0.044); times this, Leaves
           colours={"Bark": BARK, "Far": (0.07, 0.15, 0.03)},   # Far: Chapter 37's Leaves
           proxy="ball on a trunk", proxy_grow=1.2,
           lod=[dict(), dict(stride=3, segments=0.6, every=4, grow=1.6)])

PINE = dict(name="PineTree", seed=13977, height=14.0, evergreen=True, tips=False, force=-0.003, root=True,
            levels=[dict(children=82, length=50.0, radius=1.05, sections=12, segments=8, taper=0.7, gnarl=0.05, twist=0.0),
                    dict(start=0.27, angle=(110, 110), length=23.87, radius=0.36, sections=5, segments=3, taper=0.7,
                         gnarl=0.08, twist=0.0)],
            leaves=dict(count=30, start=0.09, angle=(39, 39), size=1.435, variance=0.201),
            crop=(111 / 1024, 913 / 1024), pictures={"Leaf": "pine.png"},
            tint=(0.339, 0.611, 1.290),   # pine.png's needles average (0.118, 0.180, 0.031); times this, Needles
            colours={"Bark": BARK, "Far": (0.04, 0.11, 0.04)},   # Far: Chapter 37's Needles
            proxy="two cones on a trunk", proxy_grow=0.42,
            lod=[dict(), dict(stride=2, every=3, grow=1.35)])

BUSH = dict(name="Bush", seed=45590, height=1.4, evergreen=False, tips=True, force=0.0, root=False,
            levels=[dict(children=8, length=0.1, radius=0.58, sections=3, segments=3, taper=0.7, gnarl=0.11, twist=0.3),
                    dict(children=3, start=0.53, angle=(21.5, 21.5), length=15.3, radius=0.95, sections=3, segments=3,
                         taper=0.7, gnarl=0.09, twist=-0.07),
                    dict(start=0.33, angle=(62.6, 62.6), length=8.0, radius=0.76, sections=2, segments=3, taper=0.7,
                         gnarl=0.05, twist=0.0)],
            leaves=dict(count=6, start=0.0, angle=(55, 55), size=3.9, variance=0.717),
            crop=(177 / 1024, 846 / 1024), pictures={"Leaf": "oak.png"},
            tint=(0.787, 0.752, 0.909),   # oak.png's leaves, lighter and yellower: (0.10, 0.17, 0.04)
            colours={"Bark": (0.12, 0.09, 0.06), "Far": (0.10, 0.17, 0.04)},
            proxy="ball", proxy_grow=1.2,
            lod=[dict(), dict(stride=3, every=2, grow=1.41)])

FERN = dict(name="Fern", seed=7, height=0.9, evergreen=False, tips=False, force=-0.12, root=False,
            levels=[dict(children=9, length=0.05, radius=1.0, sections=1, segments=3, taper=0.0, gnarl=0.0,
                         twist=0.0, shape=None),
                    dict(start=0.0, angle=(40, 70), length=1.0, radius=1.0, sections=5, segments=2, taper=0.0,
                         gnarl=0.04, twist=0.0, shape="ribbon", material="Leaf", width=0.25, narrowing=0.3)],
            crop=None, pictures={"Leaf": "fern.png"},
            colours={},
            proxy=None,
            lod=[dict(), dict(stride=3, fronds=2)])

FLOWER = dict(name="Flower", seed=11, height=0.4, evergreen=False, tips=False, force=0.0, root=False,
              levels=[dict(children=2, length=0.4, radius=0.006, sections=3, segments=4, taper=0.3, gnarl=0.005,
                           twist=0.0),
                      dict(start=0.1, angle=(35, 50), length=0.18, radius=1.0, sections=1, segments=2, taper=0.0,
                           gnarl=0.0, twist=0.0, shape="ribbon", material="Bark", width=0.025, narrowing=1.0)],
              head=dict(size=0.09, tilt=25.0),
              crop=None, pictures={"Head": "flower.png"},
              colours={"Bark": (0.06, 0.14, 0.04)},   # the stem and its two blades
              proxy=None,
              lod=[dict(), dict(stride=3, segments=0.75, fronds=0, flat=False)])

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
    write_png(os.path.join(OUT, "Textures", "fern.png"), 256, 1024, fern_picture())
    write_png(os.path.join(OUT, "Textures", "flower.png"), 256, 256, flower_picture())
    written += [os.path.join(OUT, "Textures", name) for name in ("fern.png", "flower.png")]

    print(f"cards: base t = {', '.join(number(t) for t in sorted(bases))}")   # section 2's contract, checked
    for path in written:
        print(f"{sha256(path)}  {path}")


if __name__ == "__main__":
    main()
