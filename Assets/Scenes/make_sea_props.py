# Assets/Scenes/make_sea_props.py
# Writes the sea's two props: Boat.usda, a 6 m open boat with a cabin (Chapter 32), and Rock.usda, a
# lumpy rock 14 m across (Chapter 31). Run once, from Assets/Scenes/:
#     python make_sea_props.py
# Plain Python 3, standard library only. Not part of the build: what it writes is committed.
# Both are Y-up and in metres. No normals are authored, so the importer gives every face its own
# (Chapter 14), which suits a boat made of flat panels and a rock made of facets.

import math


def material(root, name, color, roughness):
    return f"""
        def Material "{name}"
        {{
            token outputs:surface.connect = </{root}/Materials/{name}/Surface.outputs:surface>

            def Shader "Surface"
            {{
                uniform token info:id = "UsdPreviewSurface"
                color3f inputs:diffuseColor = {color}
                float inputs:roughness = {roughness}
                token outputs:surface
            }}
        }}"""


def mesh(root, name, points, faces, materialName):
    counts = ", ".join(str(len(face)) for face in faces)
    indices = ", ".join(str(i) for face in faces for i in face)
    pointText = ", ".join(f"({x:.4f}, {y:.4f}, {z:.4f})" for x, y, z in points)
    return f"""
    def Mesh "{name}" (
        prepend apiSchemas = ["MaterialBindingAPI"]
    )
    {{
        uniform token subdivisionScheme = "none"
        int[] faceVertexCounts = [{counts}]
        int[] faceVertexIndices = [{indices}]
        point3f[] points = [{pointText}]
        rel material:binding = </{root}/Materials/{materialName}>
    }}"""


def write(fileName, root, materials, meshes):
    with open(fileName, "w") as f:
        f.write(f'#usda 1.0\n(\n    defaultPrim = "{root}"\n    metersPerUnit = 1\n    upAxis = "Y"\n)\n\n')
        f.write(f'def Xform "{root}"\n{{\n    def Scope "Materials"\n    {{')
        f.write("".join(materials))
        f.write("\n    }\n")
        f.write("".join(meshes))
        f.write("\n}\n")


# The boat. Its origin is its centre of mass, low in the hull: the keel is 0.25 m below it and the deck
# 0.85 m above. The bow points along -Z, the way a camera looks. The hull is the deck's outline joined
# to a narrower, flat bottom: seven side panels, the deck, and the bottom. Every face is listed
# counter-clockwise seen from outside.
deck = [(-1.2, 3.0), (1.2, 3.0), (1.2, 0.0), (1.0, -1.8), (0.0, -3.2), (-1.0, -1.8), (-1.2, 0.0)]
bottom = [(x * 0.7, z if z > -3.0 else -2.4) for x, z in deck]
hullPoints = [(x, 0.85, z) for x, z in deck] + [(x, -0.25, z) for x, z in bottom]
n = len(deck)
sides = [[i, n + i, n + (i + 1) % n, (i + 1) % n] for i in range(n)]
deckFace = [[i for i in range(n)]]                 # the outline runs counter-clockwise seen from above
bottomFace = [[n + i for i in range(n)][::-1]]     # so the bottom, seen from below, is the reverse

# The cabin: a box on the deck, toward the stern.
def box(x0, x1, y0, y1, z0, z1):
    p = [(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1), (x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)]
    faces = [[0, 1, 2, 3], [5, 4, 7, 6], [4, 0, 3, 7], [1, 5, 6, 2], [3, 2, 6, 7], [4, 5, 1, 0]]
    return p, faces

cabinPoints, cabinFaces = box(-0.7, 0.7, 0.85, 1.85, -0.4, 1.6)

write("Boat.usda", "Boat",
      [material("Boat", "Hull", "(0.80, 0.80, 0.78)", 0.4),
       material("Boat", "Deck", "(0.45, 0.30, 0.18)", 0.8),
       material("Boat", "Cabin", "(0.55, 0.62, 0.70)", 0.5)],
      [mesh("Boat", "Hull", hullPoints, sides + bottomFace, "Hull"),
       mesh("Boat", "Deck", hullPoints, deckFace, "Deck"),
       mesh("Boat", "Cabin", cabinPoints, cabinFaces, "Cabin")])


# The rock: a sphere of radius 7 m cut into 24 rings of 48 facets, each point pushed in or out by a few
# smooth waves over the sphere, so the outline is irregular but has no overhangs worth speaking of.
rings, segments, radius = 24, 48, 7.0
rockPoints = [(0.0, radius * 0.95, 0.0)]                       # the top
for ring in range(1, rings):
    polar = math.pi * ring / rings                               # 0 at the top, pi at the bottom
    for segment in range(segments):
        around = 2.0 * math.pi * segment / segments
        lump = 1.0 + 0.12 * math.sin(3.0 * around + 1.3) * math.sin(2.0 * polar) \
                   + 0.06 * math.sin(7.0 * around) * math.sin(5.0 * polar + 0.7)
        r = radius * lump
        rockPoints.append((r * math.sin(polar) * math.cos(around), r * math.cos(polar),
                           -r * math.sin(polar) * math.sin(around)))
rockPoints.append((0.0, -radius, 0.0))                           # the bottom
last = len(rockPoints) - 1
rockFaces = []
for segment in range(segments):                                  # the cap round the top
    rockFaces.append([0, 1 + segment, 1 + (segment + 1) % segments])
for ring in range(rings - 2):                                    # quads between rings
    for segment in range(segments):
        a = 1 + ring * segments + segment
        b = 1 + ring * segments + (segment + 1) % segments
        rockFaces.append([a, a + segments, b + segments, b])
for segment in range(segments):                                  # the cap round the bottom
    a = 1 + (rings - 2) * segments
    rockFaces.append([last, a + (segment + 1) % segments, a + segment])

write("Rock.usda", "Rock",
      [material("Rock", "Stone", "(0.28, 0.26, 0.24)", 0.9)],
      [mesh("Rock", "Rock", rockPoints, rockFaces, "Stone")])
