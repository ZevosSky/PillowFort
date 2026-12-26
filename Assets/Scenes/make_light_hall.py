# Assets/Scenes/make_light_hall.py
# Writes LightHall.usda: Chapter 60's dark hall, where sunlight through tall windows shows as beams.
# Run once, from Assets/Scenes/:
#     python make_light_hall.py
# Plain Python 3, standard library only. Not part of the build: what it writes is committed.

prims = []

def material(name, color, roughness):
    return f"""
        def Material "{name}"
        {{
            token outputs:surface.connect = </LightHall/Materials/{name}/Surface.outputs:surface>

            def Shader "Surface"
            {{
                uniform token info:id = "UsdPreviewSurface"
                color3f inputs:diffuseColor = {color}
                float inputs:roughness = {roughness}
                token outputs:surface
            }}
        }}"""

# A unit cube centred on the origin, as a Mesh: 8 corners, 6 counter-clockwise quads. No normals are
# authored, so the importer gives each face its own (Chapter 14).
CUBE_POINTS = "[(-0.5, -0.5, 0.5), (0.5, -0.5, 0.5), (0.5, 0.5, 0.5), (-0.5, 0.5, 0.5), (-0.5, -0.5, -0.5), (0.5, -0.5, -0.5), (0.5, 0.5, -0.5), (-0.5, 0.5, -0.5)]"
CUBE_INDICES = "[0, 1, 2, 3, 5, 4, 7, 6, 4, 0, 3, 7, 1, 5, 6, 2, 3, 2, 6, 7, 4, 5, 1, 0]"

# A box from its lowest corner to its highest one, in metres.
def box(name, low, high, materialName):
    centre = tuple(round((a + b) / 2, 4) for a, b in zip(low, high))
    size   = tuple(round(b - a, 4) for a, b in zip(low, high))
    prims.append(f"""
    def Mesh "{name}" (
        prepend apiSchemas = ["MaterialBindingAPI"]
    )
    {{
        uniform token subdivisionScheme = "none"
        int[] faceVertexCounts = [4, 4, 4, 4, 4, 4]
        int[] faceVertexIndices = {CUBE_INDICES}
        point3f[] points = {CUBE_POINTS}
        double3 xformOp:translate = {centre}
        float3 xformOp:scale = {size}
        uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:scale"]
        rel material:binding = </LightHall/Materials/{materialName}>
    }}""")

# The hall: 26 m along X, 11 m across Z, 7.5 m high. Its walls, floor and roof are half a metre
# thick, so that the shadow map finds no gap where they meet.
LENGTH, WIDTH, HEIGHT, THICK = 26.0, 11.0, 7.5, 0.5
box("Floor",     (-THICK, -THICK, -THICK), (LENGTH + THICK, 0, WIDTH + THICK),               "Floor")
box("Roof",      (-THICK, HEIGHT, -THICK), (LENGTH + THICK, HEIGHT + THICK, WIDTH + THICK),  "Stone")
box("ShadeWall", (-THICK, 0, -THICK),      (LENGTH + THICK, HEIGHT, 0),                      "Stone")
box("EndWall_0", (-THICK, 0, 0),           (0, HEIGHT, WIDTH),                               "Stone")
box("EndWall_1", (LENGTH, 0, 0),           (LENGTH + THICK, HEIGHT, WIDTH),                  "Stone")

# The sun's wall: five windows 2.4 m wide and 4.4 m high, each with one upright bar and two cross
# bars. The bars are what makes the stripes in a beam.
left = -THICK
for i in range(5):
    a = 1.6 + i * 5.0
    b = a + 2.4
    box(f"Pier_{i}",      (left, 0, WIDTH),                (a, HEIGHT, WIDTH + THICK),           "Stone")
    box(f"Sill_{i}",      (a, 0, WIDTH),                   (b, 1.4, WIDTH + THICK),              "Stone")
    box(f"Lintel_{i}",    (a, 5.8, WIDTH),                 (b, HEIGHT, WIDTH + THICK),           "Stone")
    box(f"Upright_{i}",   (a + 1.14, 1.4, WIDTH + 0.2),    (a + 1.26, 5.8, WIDTH + 0.3),         "Iron")
    box(f"CrossBar_{i}0", (a, 2.80, WIDTH + 0.2),          (b, 2.90, WIDTH + 0.3),               "Iron")
    box(f"CrossBar_{i}1", (a, 4.25, WIDTH + 0.2),          (b, 4.35, WIDTH + 0.3),               "Iron")
    left = b
box("Pier_5", (left, 0, WIDTH), (LENGTH + THICK, HEIGHT, WIDTH + THICK), "Stone")

# Two rows of columns, and benches on both sides of the aisle.
for i in range(4):
    x = 5.3 + i * 5.0
    box(f"Column_{i}0", (x - 0.35, 0, 1.85), (x + 0.35, HEIGHT, 2.55), "Stone")
    box(f"Column_{i}1", (x - 0.35, 0, 8.45), (x + 0.35, HEIGHT, 9.15), "Stone")
for i in range(9):
    x = 7.0 + i * 1.6
    for side, (z0, z1) in enumerate(((2.8, 4.7), (6.3, 8.2))):
        box(f"Seat_{i}{side}", (x, 0, z0),        (x + 0.45, 0.45, z1), "Wood")
        box(f"Back_{i}{side}", (x + 0.45, 0, z0), (x + 0.55, 0.95, z1), "Wood")

# The sun, 30 degrees up and warm: light travels towards (-0.45, -0.50, -0.74), in through the
# windows and a little toward the camera.
prims.append("""
    def DistantLight "Sun"
    {
        color3f inputs:color = (1, 0.86, 0.66)
        float inputs:intensity = 7
        bool inputs:normalize = 1
        float3 xformOp:rotateXYZ = (-30, 31.3, 0)
        uniform token[] xformOpOrder = ["xformOp:rotateXYZ"]
    }""")

# A dome so dim that the hall is dark wherever the sun does not reach.
prims.append("""
    def DomeLight "Sky"
    {
        color3f inputs:color = (0.62, 0.78, 1)
        float inputs:intensity = 0.05
    }""")

# Where to start: at the near end of the aisle, at eye height, looking down the hall. 20 mm on a
# 23 mm-tall gate is a 60 degree vertical field of view.
prims.append("""
    def Camera "Camera"
    {
        float focalLength = 20
        float verticalAperture = 23
        float2 clippingRange = (0.1, 200)
        double3 xformOp:translate = (1, 1.7, 5.2)
        float3 xformOp:rotateXYZ = (3.6, -93.6, 0)
        uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:rotateXYZ"]
    }""")

materials = (material("Stone", (0.6, 0.57, 0.52), 0.9) + material("Floor", (0.35, 0.33, 0.3), 0.8)
             + material("Wood", (0.3, 0.2, 0.12), 0.7) + material("Iron", (0.12, 0.12, 0.13), 0.6))
with open("LightHall.usda", "w", newline="\n") as f:
    f.write(f"""#usda 1.0
(
    defaultPrim = "LightHall"
    metersPerUnit = 1
    upAxis = "Y"
)

def Xform "LightHall"
{{
    def Scope "Materials"
    {{{materials}
    }}
{"".join(prims)}
}}
""")
