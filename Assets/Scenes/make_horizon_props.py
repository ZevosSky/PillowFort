# Assets/Scenes/make_horizon_props.py
# Writes Chapter 37's props into Horizon/: Pine.usda, Broadleaf.usda, Rock.usda, House.usda,
# Landmark_Lighthouse.usda, Landmark_Tower.usda and Landmark_Keep.usda. Run once, from Assets/Scenes/:
#     python make_horizon_props.py
# Plain Python 3, standard library only. Not part of the build: what it writes is committed.
#
# Every asset is an Xform with three children, LOD0, LOD1 and LOD2, each one Mesh: the detailed shape, a
# simpler one, and a proxy of a few triangles in the asset's average colour. USD's own way to say "these
# are alternatives" is a variant set, which TinyUSDZ drops (Chapter 13), so the levels are siblings and the
# demo shows one at a time. A Mesh with several materials lists its faces per material as GeomSubsets
# (Chapter 14). All Y-up and in metres, faces counter-clockwise seen from outside, no normals (the
# importer gives every face its own, which suits these faceted shapes), and polygons of three or four
# sides only. y = 0 is where the asset meets the ground; everything below it is a plinth that sinks into a
# slope, as the grass's standing stones do (Chapter 25).

import math
import os

OUT = "Horizon"


class Shape:
    """Points, and faces that each name a material."""

    def __init__(self):
        self.points = []
        self.faces = []   # (material, [point indices])

    def point(self, p):
        self.points.append(p)
        return len(self.points) - 1

    def face(self, material, indices):
        self.faces.append((material, list(indices)))

    def polygon(self, material, indices):
        # Polygons of more than four sides as a fan of triangles, so the importer never has to.
        if len(indices) <= 4:
            self.face(material, indices)
        else:
            for i in range(1, len(indices) - 1):
                self.face(material, [indices[0], indices[i], indices[i + 1]])

    def triangles(self):
        return sum(len(indices) - 2 for _, indices in self.faces)

    def average(self, colors):
        # The colour the whole shape reads as from far away: every face's colour weighted by its area.
        total, weight = [0.0, 0.0, 0.0], 0.0
        for material, indices in self.faces:
            a = self.points[indices[0]]
            for i in range(1, len(indices) - 1):
                b, c = self.points[indices[i]], self.points[indices[i + 1]]
                u = [b[k] - a[k] for k in range(3)]
                v = [c[k] - a[k] for k in range(3)]
                cross = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
                area = 0.5 * math.sqrt(sum(x * x for x in cross))
                total = [total[k] + area * colors[material][k] for k in range(3)]
                weight += area
        return tuple(round(t / weight, 3) for t in total)


def frustum(shape, material, r0, r1, y0, y1, sides, top=True, bottom=True, turn=0.0):
    """A cone cut flat at the top (r1 > 0) or a cone to a point (r1 == 0), around +Y."""
    ring0, ring1 = [], []
    for i in range(sides):
        a = turn + 2.0 * math.pi * i / sides
        ring0.append(shape.point((r0 * math.cos(a), y0, -r0 * math.sin(a))))
    if r1 > 0.0:
        for i in range(sides):
            a = turn + 2.0 * math.pi * i / sides
            ring1.append(shape.point((r1 * math.cos(a), y1, -r1 * math.sin(a))))
        for i in range(sides):
            j = (i + 1) % sides
            shape.face(material, [ring0[i], ring0[j], ring1[j], ring1[i]])
        if top:
            shape.polygon(material, ring1)
    else:
        apex = shape.point((0.0, y1, 0.0))
        for i in range(sides):
            shape.face(material, [ring0[i], ring0[(i + 1) % sides], apex])
    if bottom:
        shape.polygon(material, ring0[::-1])


def diamond(shape, material, r, y0, ym, y1, sides, turn=0.0):
    """Two cones base to base: a ring of `sides` points at ym, a point above at y1 and one below at y0."""
    ring = []
    for i in range(sides):
        a = turn + 2.0 * math.pi * i / sides
        ring.append(shape.point((r * math.cos(a), ym, -r * math.sin(a))))
    top, bottom = shape.point((0.0, y1, 0.0)), shape.point((0.0, y0, 0.0))
    for i in range(sides):
        j = (i + 1) % sides
        shape.face(material, [ring[i], ring[j], top])
        shape.face(material, [ring[j], ring[i], bottom])


def box(shape, material, x0, x1, y0, y1, z0, z1, skip=()):
    p = [shape.point(q) for q in [(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1),
                                  (x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)]]
    faces = {"front": [0, 1, 2, 3], "back": [5, 4, 7, 6], "left": [4, 0, 3, 7], "right": [1, 5, 6, 2],
             "top": [3, 2, 6, 7], "bottom": [4, 5, 1, 0]}
    for name, f in faces.items():
        if name not in skip:
            shape.face(material, [p[i] for i in f])


def gable(shape, material, gableMaterial, x0, x1, y0, y1, z0, z1):
    """A roof over x0..x1, z0..z1: two slopes from the eaves at y0 to a ridge at y1 along z, and the two
    triangular gable ends in the walls' material."""
    xm = 0.5 * (x0 + x1)
    a, b = shape.point((x0, y0, z1)), shape.point((x1, y0, z1))
    c, d = shape.point((x1, y0, z0)), shape.point((x0, y0, z0))
    e, f = shape.point((xm, y1, z1)), shape.point((xm, y1, z0))
    shape.face(material, [b, c, f, e])        # the +x slope
    shape.face(material, [d, a, e, f])        # the -x slope
    shape.face(material, [d, c, b, a])        # the underside of the eaves
    shape.face(gableMaterial, [a, b, e])      # the gable facing +z
    shape.face(gableMaterial, [c, d, f])      # the gable facing -z


def lumpy(shape, material, radius, rings, segments, squash, seed):
    """A sphere of `rings` rings and `segments` facets round, flattened to `squash` of its height, every
    point moved in or out by a few smooth waves (the sea's rock, Chapter 31, smaller)."""
    top = shape.point((0.0, radius * squash, 0.0))
    ring = []
    for r in range(1, rings):
        polar = math.pi * r / rings
        row = []
        for s in range(segments):
            around = 2.0 * math.pi * s / segments
            lump = 1.0 + 0.13 * math.sin(3.0 * around + seed) * math.sin(2.0 * polar) \
                       + 0.07 * math.sin(5.0 * around + 2.0 * seed) * math.sin(3.0 * polar + 0.7)
            q = radius * lump
            row.append(shape.point((q * math.sin(polar) * math.cos(around), q * math.cos(polar) * squash,
                                    -q * math.sin(polar) * math.sin(around))))
        ring.append(row)
    bottom = shape.point((0.0, -radius * squash, 0.0))
    for s in range(segments):
        shape.face(material, [top, ring[0][s], ring[0][(s + 1) % segments]])
    for r in range(rings - 2):
        for s in range(segments):
            t = (s + 1) % segments
            shape.face(material, [ring[r][s], ring[r + 1][s], ring[r + 1][t], ring[r][t]])
    for s in range(segments):
        shape.face(material, [bottom, ring[-1][(s + 1) % segments], ring[-1][s]])


def moved(shape, start, offset):
    """Moves the points added since `start` by `offset`."""
    for i in range(start, len(shape.points)):
        x, y, z = shape.points[i]
        shape.points[i] = (x + offset[0], y + offset[1], z + offset[2])


# --- Writing ------------------------------------------------------------------------------------------------

def materialText(root, name, color):
    return f"""
        def Material "{name}"
        {{
            token outputs:surface.connect = </{root}/Materials/{name}/Surface.outputs:surface>

            def Shader "Surface"
            {{
                uniform token info:id = "UsdPreviewSurface"
                color3f inputs:diffuseColor = ({color[0]}, {color[1]}, {color[2]})
                float inputs:roughness = 0.8
                token outputs:surface
            }}
        }}"""


def meshText(root, name, shape):
    counts = ", ".join(str(len(f)) for _, f in shape.faces)
    indices = ", ".join(str(i) for _, f in shape.faces for i in f)
    points = ", ".join(f"({x:.3f}, {y:.3f}, {z:.3f})" for x, y, z in shape.points)
    materials = []
    for material, _ in shape.faces:
        if material not in materials:
            materials.append(material)
    subsets = ""
    for material in materials:
        faces = ", ".join(str(i) for i, (m, _) in enumerate(shape.faces) if m == material)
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
        uniform token subdivisionScheme = "none"
        int[] faceVertexCounts = [{counts}]
        int[] faceVertexIndices = [{indices}]
        point3f[] points = [{points}]
        uniform token subsetFamily:materialBind:familyType = "nonOverlapping"{subsets}
    }}"""


def write(root, colors, levels):
    """levels: LOD0, LOD1 and LOD2, each a Shape. LOD2 is drawn in a material of its own, Far, the
    area-weighted average of LOD0's colours."""
    colors = dict(colors)
    colors["Far"] = levels[0].average(colors)
    levels[2].faces = [("Far", f) for _, f in levels[2].faces]
    used = []
    for shape in levels:
        for material, _ in shape.faces:
            if material not in used:
                used.append(material)
    os.makedirs(OUT, exist_ok=True)   # the first run makes the folder
    path = os.path.join(OUT, root + ".usda")
    with open(path, "w") as f:
        f.write(f'#usda 1.0\n(\n    defaultPrim = "{root}"\n    metersPerUnit = 1\n    upAxis = "Y"\n)\n\n')
        f.write(f'def Xform "{root}"\n{{\n    def Scope "Materials"\n    {{')
        f.write("".join(materialText(root, m, colors[m]) for m in used))
        f.write("\n    }\n")
        f.write("".join(meshText(root, f"LOD{i}", shape) for i, shape in enumerate(levels)))
        f.write("\n}\n")
    print(f"{path}: {', '.join(str(s.triangles()) for s in levels)} triangles; far colour {colors['Far']}")


# --- The assets ---------------------------------------------------------------------------------------------
# Colours are linear, as UsdPreviewSurface's diffuseColor is.

# A pine, 12 m tall: a trunk and three stacked cones; then two; then one four-sided pyramid.
PINE = {"Bark": (0.16, 0.10, 0.06), "Needles": (0.04, 0.11, 0.04)}
pine = [Shape(), Shape(), Shape()]
frustum(pine[0], "Bark", 0.35, 0.20, -1.0, 4.0, 8, top=False, bottom=False)
for r, y0, y1 in [(3.2, 2.5, 7.0), (2.5, 5.0, 9.5), (1.7, 7.5, 12.0)]:
    frustum(pine[0], "Needles", r, 0.0, y0, y1, 12)
frustum(pine[1], "Bark", 0.35, 0.20, -1.0, 4.0, 4, top=False, bottom=False)
for r, y0, y1 in [(3.2, 2.5, 8.5), (2.3, 6.0, 12.0)]:
    frustum(pine[1], "Needles", r, 0.0, y0, y1, 7)
frustum(pine[2], "Needles", 3.0, 0.0, -1.0, 12.0, 4)
write("Pine", PINE, pine)

# A broadleaf tree, 10 m tall: a trunk and a lumpy crown; then a coarser crown; then an octahedron.
BROADLEAF = {"Bark": (0.16, 0.10, 0.06), "Leaves": (0.07, 0.15, 0.03)}
broadleaf = [Shape(), Shape(), Shape()]
frustum(broadleaf[0], "Bark", 0.40, 0.25, -1.0, 4.5, 8, top=False, bottom=False)
start = len(broadleaf[0].points)
lumpy(broadleaf[0], "Leaves", 3.6, 7, 12, 0.8, 1.1)
moved(broadleaf[0], start, (0.0, 6.8, 0.0))
frustum(broadleaf[1], "Bark", 0.40, 0.25, -1.0, 4.5, 4, top=False, bottom=False)
start = len(broadleaf[1].points)
lumpy(broadleaf[1], "Leaves", 3.6, 4, 6, 0.8, 1.1)
moved(broadleaf[1], start, (0.0, 6.8, 0.0))
diamond(broadleaf[2], "Leaves", 3.6, -1.0, 6.8, 10.0, 4)
write("Broadleaf", BROADLEAF, broadleaf)

# A rock, 1 m in radius, flattened, a third of it below the ground; then coarser; then an octahedron.
ROCK = {"Stone": (0.25, 0.24, 0.22)}
rock = [Shape(), Shape(), Shape()]
for level, (rings, segments) in enumerate([(7, 12), (4, 6)]):
    start = len(rock[level].points)
    lumpy(rock[level], "Stone", 1.0, rings, segments, 0.7, 0.4)
    moved(rock[level], start, (0.0, 0.25, 0.0))
diamond(rock[2], "Stone", 1.0, -0.45, 0.25, 0.95, 4)
write("Rock", ROCK, rock)

# A house, 8 m by 6 m, its ridge 7 m up: a stone plinth 2 m deep, walls, a roof with eaves, a chimney, a
# door and windows; then walls and a plain roof; then one box.
HOUSE = {"Wall": (0.55, 0.50, 0.40), "Roof": (0.30, 0.07, 0.04), "Stone": (0.28, 0.27, 0.25),
         "Dark": (0.04, 0.035, 0.03)}
house = [Shape(), Shape(), Shape()]
box(house[0], "Stone", -4.1, 4.1, -2.0, 0.4, -3.1, 3.1, skip=("bottom",))
box(house[0], "Wall", -4.0, 4.0, 0.4, 4.0, -3.0, 3.0, skip=("bottom", "top"))
gable(house[0], "Roof", "Wall", -4.5, 4.5, 4.0, 7.0, -3.5, 3.5)
box(house[0], "Stone", 2.0, 2.8, 5.0, 8.0, 0.8, 1.6, skip=("bottom",))
box(house[0], "Dark", -0.6, 0.6, 0.4, 2.6, 3.0, 3.08, skip=("back",))          # the door, on +z
for x in (-2.6, 2.0):                                                            # two windows each side
    box(house[0], "Dark", x, x + 0.9, 1.5, 2.7, 3.0, 3.08, skip=("back",))
    box(house[0], "Dark", x, x + 0.9, 1.5, 2.7, -3.08, -3.0, skip=("front",))
box(house[1], "Wall", -4.0, 4.0, -2.0, 4.0, -3.0, 3.0, skip=("bottom", "top"))
gable(house[1], "Roof", "Wall", -4.0, 4.0, 4.0, 7.0, -3.0, 3.0)
box(house[2], "Wall", -4.0, 4.0, -2.0, 5.5, -3.0, 3.0, skip=("bottom",))
write("House", HOUSE, house)

# A lighthouse on the coast, 52 m tall: a tapering tower in red and white bands on a stone base, a gallery,
# a lamp room and a roof; then fewer sides and bands; then one tapering four-sided prism.
LIGHTHOUSE = {"White": (0.80, 0.80, 0.78), "Red": (0.55, 0.05, 0.04), "Stone": (0.28, 0.27, 0.25),
              "Lamp": (0.90, 0.75, 0.30), "Dark": (0.04, 0.035, 0.03)}
lighthouse = [Shape(), Shape(), Shape()]
for level, (sides, bands) in enumerate([(16, 6), (8, 3)]):
    shape = lighthouse[level]
    frustum(shape, "Stone", 6.0, 5.0, -6.0, 2.0, sides, bottom=False)
    for band in range(bands):
        y0 = 2.0 + 40.0 * band / bands
        y1 = 2.0 + 40.0 * (band + 1) / bands
        r0 = 4.0 - 1.5 * band / bands
        r1 = 4.0 - 1.5 * (band + 1) / bands
        frustum(shape, "Red" if band % 2 else "White", r0, r1, y0, y1, sides, top=False, bottom=False)
    frustum(shape, "Dark", 4.0, 4.0, 42.0, 43.0, sides)                     # the gallery
    frustum(shape, "Lamp", 2.0, 2.0, 43.0, 47.0, sides, top=False, bottom=False)
    frustum(shape, "Red", 2.6, 0.0, 47.0, 52.0, sides, bottom=True)
frustum(lighthouse[2], "White", 5.0, 2.0, -6.0, 52.0, 4, bottom=False, turn=math.pi / 4.0)
write("Landmark_Lighthouse", LIGHTHOUSE, lighthouse)

# A watchtower on a hill, 62 m to the tip of its roof: a round stone shaft on a foundation 8 m deep, a ring
# of corbels, a wooden lookout and a pointed roof; then fewer sides and no corbels; then one tapering
# four-sided prism.
WATCHTOWER = {"Stone": (0.50, 0.47, 0.42), "Wood": (0.20, 0.12, 0.06), "Roof": (0.30, 0.07, 0.04)}
watchtower = [Shape(), Shape(), Shape()]
frustum(watchtower[0], "Stone", 6.0, 5.0, -8.0, 44.0, 16, top=False, bottom=False)
frustum(watchtower[0], "Stone", 5.0, 6.6, 44.0, 46.0, 16, top=False, bottom=False)       # the corbels
frustum(watchtower[0], "Wood", 6.6, 6.6, 46.0, 50.0, 16, top=False, bottom=False)        # the lookout
frustum(watchtower[0], "Roof", 7.4, 0.0, 50.0, 62.0, 16)
frustum(watchtower[1], "Stone", 6.0, 5.0, -8.0, 44.0, 8, top=False, bottom=False)
frustum(watchtower[1], "Wood", 6.6, 6.6, 44.0, 50.0, 8, top=False)
frustum(watchtower[1], "Roof", 7.4, 0.0, 50.0, 62.0, 8)
frustum(watchtower[2], "Stone", 6.0 * math.sqrt(2.0), 2.0, -8.0, 62.0, 4, bottom=False, turn=math.pi / 4.0)
write("Landmark_Tower", WATCHTOWER, watchtower)

# A keep on a summit, 86 m to the tip of its roof and 24 m square: a landmark is drawn big, to be seen from
# kilometres away. A foundation 12 m deep, battlements, slit windows, a pointed roof; then the keep and its
# roof; then one tapering box.
KEEP = {"Stone": (0.33, 0.31, 0.28), "Roof": (0.10, 0.11, 0.12), "Dark": (0.04, 0.035, 0.03)}
keep = [Shape(), Shape(), Shape()]
box(keep[0], "Stone", -12.0, 12.0, -12.0, 66.0, -12.0, 12.0, skip=("bottom",))
for i in range(7):                                                               # merlons, four sides
    a = -12.0 + 3.5 * i
    box(keep[0], "Stone", a, a + 2.0, 66.0, 69.0, 10.8, 12.0, skip=("bottom",))
    box(keep[0], "Stone", a, a + 2.0, 66.0, 69.0, -12.0, -10.8, skip=("bottom",))
    box(keep[0], "Stone", 10.8, 12.0, 66.0, 69.0, a, a + 2.0, skip=("bottom",))
    box(keep[0], "Stone", -12.0, -10.8, 66.0, 69.0, a, a + 2.0, skip=("bottom",))
for y in (24.0, 38.0, 52.0):                                                    # slit windows, four sides
    for x in (-6.0, 5.0):
        box(keep[0], "Dark", x, x + 1.0, y, y + 4.0, 12.0, 12.08, skip=("back",))
        box(keep[0], "Dark", x, x + 1.0, y, y + 4.0, -12.08, -12.0, skip=("front",))
        box(keep[0], "Dark", 12.0, 12.08, y, y + 4.0, x, x + 1.0, skip=("left",))
        box(keep[0], "Dark", -12.08, -12.0, y, y + 4.0, x, x + 1.0, skip=("right",))
frustum(keep[0], "Roof", 9.0 * math.sqrt(2.0), 0.0, 66.0, 86.0, 4, bottom=False, turn=math.pi / 4.0)
box(keep[1], "Stone", -12.0, 12.0, -12.0, 67.0, -12.0, 12.0, skip=("bottom", "top"))
frustum(keep[1], "Roof", 12.0 * math.sqrt(2.0), 0.0, 67.0, 86.0, 4, bottom=True, turn=math.pi / 4.0)
frustum(keep[2], "Stone", 12.5 * math.sqrt(2.0), 4.0, -12.0, 86.0, 4, bottom=False, turn=math.pi / 4.0)
write("Landmark_Keep", KEEP, keep)
