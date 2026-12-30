# Assets/Scenes/make_forest.py
# Writes Forest.usda: a PointInstancer of trees and a few instanceable rocks. Run once,
# from Assets/Scenes/:
#     python make_forest.py [trees per side]
# Plain Python 3, standard library only. Not part of the build: commit what it writes.
import math, random, sys

SIDE = int(sys.argv[1]) if len(sys.argv) > 1 else 64      # 64 x 64 = 4096 trees
SPACING = 2.0
random.seed(19)

positions, orientations, scales, proto = [], [], [], []
for z in range(SIDE):
    for x in range(SIDE):
        px = (x - SIDE / 2) * SPACING + random.uniform(-0.6, 0.6)
        pz = (z - SIDE / 2) * SPACING + random.uniform(-0.6, 0.6)
        positions.append(f"({px:.3f}, 0, {pz:.3f})")
        # A random turn about +Y, as a quaternion (real, i, j, k) - written as half floats.
        angle = random.uniform(0.0, 2.0 * math.pi)
        orientations.append(f"({math.cos(angle / 2):.4f}, 0, {math.sin(angle / 2):.4f}, 0)")
        s = random.uniform(0.7, 1.3)
        scales.append(f"({s:.3f}, {s * random.uniform(0.8, 1.4):.3f}, {s:.3f})")
        proto.append(str(random.randint(0, 1)))
# Every 97th tree is hidden through invisibleIds - ids default to the instance's index.
invisible = [str(i) for i in range(0, SIDE * SIDE, 97)]

def material(name, color, roughness):
    return f"""
        def Material "{name}"
        {{
            token outputs:surface.connect = </Forest/Materials/{name}/Surface.outputs:surface>

            def Shader "Surface"
            {{
                uniform token info:id = "UsdPreviewSurface"
                color3f inputs:diffuseColor = {color}
                float inputs:roughness = {roughness}
                token outputs:surface
            }}
        }}"""

def cube(name, size, scale, translate, mat):
    return f"""
                def Cube "{name}" (
                    prepend apiSchemas = ["MaterialBindingAPI"]
                )
                {{
                    double size = {size}
                    float3 xformOp:scale = {scale}
                    double3 xformOp:translate = {translate}
                    uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:scale"]
                    rel material:binding = </Forest/Materials/{mat}>
                }}"""

rocks = []
for i in range(6):
    angle = i / 6 * 2 * math.pi
    rocks.append(f"""
    def Xform "Rock{i}" (
        instanceable = true
        prepend references = </Forest/Library/Rock>
    )
    {{
        double3 xformOp:translate = ({8 * math.cos(angle):.3f}, 0, {8 * math.sin(angle):.3f})
        float3 xformOp:rotateXYZ = (0, {math.degrees(angle):.1f}, 0)
        uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:rotateXYZ"]
    }}""")

with open("Forest.usda", "w") as f:
    f.write(f"""#usda 1.0
(
    defaultPrim = "Forest"
    metersPerUnit = 1
    upAxis = "Y"
)

def Xform "Forest"
{{
    def Scope "Materials"
    {{{material("Bark", "(0.30, 0.18, 0.09)", 0.9)}{material("Leaves", "(0.10, 0.35, 0.08)", 0.7)}{material("Stone", "(0.45, 0.45, 0.42)", 0.8)}{material("Ground", "(0.25, 0.22, 0.18)", 1.0)}
    }}

    # Templates: a class is never drawn by itself, only through what references it.
    class Xform "Library"
    {{
        def Xform "Rock"
        {{{cube("Body", 1, "(1.2, 0.6, 0.9)", "(0, 0.3, 0)", "Stone")}{cube("Top", 1, "(0.6, 0.4, 0.5)", "(0.2, 0.75, 0)", "Stone")}
        }}
    }}

    def Mesh "Ground" (
        prepend apiSchemas = ["MaterialBindingAPI"]
    )
    {{
        int[] faceVertexCounts = [4]
        int[] faceVertexIndices = [0, 1, 2, 3]
        point3f[] points = [(-80, 0, 80), (80, 0, 80), (80, 0, -80), (-80, 0, -80)]
        uniform token subdivisionScheme = "none"
        rel material:binding = </Forest/Materials/Ground>
    }}

    # High above the forest's near edge: the whole forest in view.
    def Camera "Camera"
    {{
        float focalLength = 24
        float verticalAperture = 24
        float2 clippingRange = (0.1, 500)
        double3 xformOp:translate = (0, 60, 110)
        float xformOp:rotateX = -30
        uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:rotateX"]
    }}
{"".join(rocks)}

    def PointInstancer "Trees"
    {{
        rel prototypes = [</Forest/Trees/Prototypes/Pine>, </Forest/Trees/Prototypes/Oak>]
        int[] protoIndices = [{", ".join(proto)}]
        point3f[] positions = [{", ".join(positions)}]
        quath[] orientations = [{", ".join(orientations)}]
        float3[] scales = [{", ".join(scales)}]
        int64[] invisibleIds = [{", ".join(invisible)}]

        # Under the instancer: drawn only through its instances.
        def Scope "Prototypes"
        {{
            def Xform "Pine"
            {{{cube("Trunk", 1, "(0.25, 1.2, 0.25)", "(0, 0.6, 0)", "Bark")}{cube("Crown", 1, "(1.2, 1.6, 1.2)", "(0, 2.0, 0)", "Leaves")}
            }}
            def Xform "Oak"
            {{{cube("Trunk", 1, "(0.3, 1.0, 0.3)", "(0, 0.5, 0)", "Bark")}{cube("Crown", 1, "(1.8, 1.0, 1.8)", "(0, 1.5, 0)", "Leaves")}
            }}
        }}
    }}
}}
""")
