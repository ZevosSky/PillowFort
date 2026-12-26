# Assets/Scenes/make_many_lights.py
# Writes ManyLights.usda: Chapter 22's night scene. 256 small coloured lights - SceneRenderer's
# MAX_LIGHTS - over a field of pillars and spheres, each light reaching about 10 m. Run once, from
# Assets/Scenes/:
#     python make_many_lights.py [lights per side]
# A smaller side, such as 4 or 8, writes the same field with 16 or 64 lights, for finding where forward
# and deferred cross over (section 11). Plain Python 3, standard library only. Not part of the build:
# commit what it writes.
import colorsys, random, sys

random.seed(22)
SIDE    = int(sys.argv[1]) if len(sys.argv) > 1 else 16   # 16 x 16 = 256 lights
SPACING = 64.0 / SIDE   # metres between lights: the grid always spans the same 64 m
# A sphere light with normalize = 1 has radiant intensity intensity / 4 (Chapter 16 section 2), so 4 is
# an intensity of 1, and Chapter 16's automatic range, where I / d^2 falls to 0.01, is 10 m.
INTENSITY = 4.0

prims = []

def material(name, color, roughness, metallic=0.0):
    return f"""
        def Material "{name}"
        {{
            token outputs:surface.connect = </ManyLights/Materials/{name}/Surface.outputs:surface>

            def Shader "Surface"
            {{
                uniform token info:id = "UsdPreviewSurface"
                color3f inputs:diffuseColor = {color}
                float inputs:roughness = {roughness}
                float inputs:metallic = {metallic}
                token outputs:surface
            }}
        }}"""

# The ground: 80 m square, the lights' grid with a margin.
prims.append("""
    def Mesh "Ground" (
        prepend apiSchemas = ["MaterialBindingAPI"]
    )
    {
        uniform token subdivisionScheme = "none"
        int[] faceVertexCounts = [4]
        int[] faceVertexIndices = [0, 1, 2, 3]
        point3f[] points = [(-40, 0, 40), (40, 0, 40), (40, 0, -40), (-40, 0, -40)]
        texCoord2f[] primvars:st = [(0, 0), (1, 0), (1, 1), (0, 1)] (
            interpolation = "vertex"
        )
        rel material:binding = </ManyLights/Materials/Ground>
    }""")

# Pillars and spheres on an 8 m grid, between the lights: things to light, and things in front of
# other things, so the forward pass shades some pixels more than once.
for row in range(8):
    for column in range(8):
        x = (column - 3.5) * 8.0
        z = (row - 3.5) * 8.0
        height = 2.0 + (row * 5 + column * 3) % 4
        prims.append(f"""
    def Cube "Pillar_{row}_{column}" (
        prepend apiSchemas = ["MaterialBindingAPI"]
    )
    {{
        double size = 1
        double3 xformOp:translate = ({x:.1f}, {height / 2:.1f}, {z:.1f})
        float3 xformOp:scale = (0.8, {height:.1f}, 0.8)
        uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:scale"]
        rel material:binding = </ManyLights/Materials/Clay>
    }}""")
        prims.append(f"""
    def Sphere "Ball_{row}_{column}" (
        prepend apiSchemas = ["MaterialBindingAPI"]
    )
    {{
        double radius = 0.7
        double3 xformOp:translate = ({x + 4.0:.1f}, 0.7, {z + 4.0:.1f})
        uniform token[] xformOpOrder = ["xformOp:translate"]
        rel material:binding = </ManyLights/Materials/{'Gold' if (row + column) % 3 == 0 else 'Polished'}>
    }}""")

# The lights: a jittered grid, each at its own height and in its own hue.
for row in range(SIDE):
    for column in range(SIDE):
        x = (column - (SIDE - 1) / 2) * SPACING + random.uniform(-1.0, 1.0)
        z = (row - (SIDE - 1) / 2) * SPACING + random.uniform(-1.0, 1.0)
        y = random.uniform(0.4, 1.6)
        r, g, b = colorsys.hsv_to_rgb(random.random(), 0.65, 1.0)
        prims.append(f"""
    def SphereLight "Light_{row}_{column}"
    {{
        color3f inputs:color = ({r:.3f}, {g:.3f}, {b:.3f})
        float inputs:intensity = {INTENSITY}
        bool inputs:normalize = 1
        float inputs:radius = 0.05
        double3 xformOp:translate = ({x:.2f}, {y:.2f}, {z:.2f})
        uniform token[] xformOpOrder = ["xformOp:translate"]
    }}""")

header = f"""#usda 1.0
(
    defaultPrim = "ManyLights"
    metersPerUnit = 1
    upAxis = "Y"
)

def Xform "ManyLights"
{{
    def Scope "Materials"
    {{{material("Ground", "(0.5, 0.5, 0.5)", 0.7)}{material("Clay", "(0.6, 0.5, 0.42)", 0.5)}{material("Polished", "(0.8, 0.8, 0.8)", 0.2)}{material("Gold", "(1.0, 0.78, 0.34)", 0.3, 1.0)}
    }}

    # Low over the field, looking along it: near lights large, far ones packed together.
    def Camera "Camera"
    {{
        float focalLength = 18
        float verticalAperture = 24
        float2 clippingRange = (0.1, 200)
        double3 xformOp:translate = (0, 5, 38)
        float xformOp:rotateX = -10
        uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:rotateX"]
    }}

    # Night: a faint blue sky, so nothing is pure black.
    def DomeLight "Sky"
    {{
        color3f inputs:color = (0.5, 0.6, 1)
        float inputs:intensity = 0.02
    }}
"""
with open("ManyLights.usda", "w") as out:
    out.write(header + "".join(prims) + "\n}\n")
print(f"ManyLights.usda: {SIDE * SIDE} lights")
