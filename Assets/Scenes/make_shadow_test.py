# Assets/Scenes/make_shadow_test.py
# Writes ShadowTest.usda: Chapter 17's shadow scene, which Chapter 18 reuses for anti-aliasing.
# Run once, from Assets/Scenes/, after Chapter 15's make_test_assets.py (it uses Textures/Leaf.png):
#     python make_shadow_test.py
# Plain Python 3, standard library only. Not part of the build: what it writes is committed.

prims = []

def material(name, color, roughness, extra=""):
    return f"""
        def Material "{name}"
        {{
            token outputs:surface.connect = </ShadowTest/Materials/{name}/Surface.outputs:surface>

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

def box(name, centre, size, materialName, rotateZ=0.0):
    ops = '"xformOp:translate", "xformOp:rotateXYZ", "xformOp:scale"'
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
        float3 xformOp:rotateXYZ = (0, 0, {rotateZ})
        float3 xformOp:scale = {size}
        uniform token[] xformOpOrder = [{ops}]
        rel material:binding = </ShadowTest/Materials/{materialName}>
    }}""")

# The ground: 400 m square, so the last cascade (120 m) has something to fall on.
prims.append("""
    def Mesh "Ground" (
        prepend apiSchemas = ["MaterialBindingAPI"]
    )
    {
        uniform token subdivisionScheme = "none"
        int[] faceVertexCounts = [4]
        int[] faceVertexIndices = [0, 1, 2, 3]
        point3f[] points = [(-200, 0, 200), (200, 0, 200), (200, 0, -200), (-200, 0, -200)]
        texCoord2f[] primvars:st = [(0, 0), (1, 0), (1, 1), (0, 1)] (
            interpolation = "vertex"
        )
        rel material:binding = </ShadowTest/Materials/Ground>
    }""")

# Pillars from the camera out to about 150 m: every cascade gets shadows to show.
for row in range(12):
    for column in range(-3, 4):
        height = 1 + (column * 7 + row * 13) % 5
        box(f"Pillar_{row}_{column + 3}", (column * 9.0, height / 2.0, -row * 13.0),
            (2, height, 2), "Clay")

# Thin geometry near the camera: poles 3 cm wide and wires 2 cm thick, slightly tilted so their
# edges cross pixel rows - Chapter 18's aliasing test, and thin casters for this chapter's bias.
for i in range(12):
    box(f"Pole_{i}", (-6 + i * 1.1, 2.5, 12), (0.03, 5, 0.03), "White")
for i in range(6):
    box(f"Wire_{i}", (0, 1 + i * 0.7, 12), (14, 0.02, 0.02), "White", rotateZ=4.0)

# A sphere: a curved shadow terminator, where bias and acne are easiest to judge.
prims.append("""
    def Sphere "Ball" (
        prepend apiSchemas = ["MaterialBindingAPI"]
    )
    {
        double radius = 2
        double3 xformOp:translate = (8, 2, 6)
        uniform token[] xformOpOrder = ["xformOp:translate"]
        rel material:binding = </ShadowTest/Materials/White>
    }""")

# A leaf fence: Chapter 15's leaf texture repeated 4 x 4 on a double-sided quad, facing the camera.
# In Chapter 18 its edges are the alpha-to-coverage test. Its shadow falls behind it.
prims.append("""
    def Mesh "LeafFence" (
        prepend apiSchemas = ["MaterialBindingAPI"]
    )
    {
        uniform bool doubleSided = 1
        uniform token subdivisionScheme = "none"
        int[] faceVertexCounts = [4]
        int[] faceVertexIndices = [0, 1, 2, 3]
        point3f[] points = [(-12, 0, 8), (-6, 0, 8), (-6, 4, 8), (-12, 4, 8)]
        texCoord2f[] primvars:st = [(0, 0), (4, 0), (4, 4), (0, 4)] (
            interpolation = "vertex"
        )
        rel material:binding = </ShadowTest/Materials/LeafRepeat>
    }""")

# A leaf roof: the same leaves, flat at 3.5 m, so that their shadows land on open ground in front of
# the starting camera. They must be leaves, not a rectangle.
prims.append("""
    def Mesh "LeafRoof" (
        prepend apiSchemas = ["MaterialBindingAPI"]
    )
    {
        uniform bool doubleSided = 1
        uniform token subdivisionScheme = "none"
        int[] faceVertexCounts = [4]
        int[] faceVertexIndices = [0, 1, 2, 3]
        point3f[] points = [(2, 3.5, 20), (8, 3.5, 20), (8, 3.5, 14), (2, 3.5, 14)]
        texCoord2f[] primvars:st = [(0, 0), (4, 0), (4, 4), (0, 4)] (
            interpolation = "vertex"
        )
        rel material:binding = </ShadowTest/Materials/LeafRepeat>
    }""")

LEAF = """
        def Material "LeafRepeat"
        {
            token outputs:surface.connect = </ShadowTest/Materials/LeafRepeat/Surface.outputs:surface>

            def Shader "Surface"
            {
                uniform token info:id = "UsdPreviewSurface"
                color3f inputs:diffuseColor.connect = </ShadowTest/Materials/LeafRepeat/Image.outputs:rgb>
                float inputs:opacity.connect = </ShadowTest/Materials/LeafRepeat/Image.outputs:a>
                float inputs:opacityThreshold = 0.5
                token outputs:surface
            }

            def Shader "Image"
            {
                uniform token info:id = "UsdUVTexture"
                asset inputs:file = @Textures/Leaf.png@
                token inputs:sourceColorSpace = "sRGB"
                token inputs:wrapS = "repeat"
                token inputs:wrapT = "repeat"
                float2 inputs:st.connect = </ShadowTest/Materials/LeafRepeat/TexCoord.outputs:result>
                float3 outputs:rgb
                float outputs:a
            }

            def Shader "TexCoord"
            {
                uniform token info:id = "UsdPrimvarReader_float2"
                string inputs:varname = "st"
                float2 outputs:result
            }
        }"""

# The sun, low enough for long shadows: light travels towards (-0.63, -0.57, -0.53).
prims.append("""
    def DistantLight "Sun"
    {
        float inputs:intensity = 3
        bool inputs:normalize = 1
        float3 xformOp:rotateXYZ = (-35, 50, 0)
        uniform token[] xformOpOrder = ["xformOp:rotateXYZ"]
    }""")

# Where to start: 3 m up, 30 m back, looking a little down the rows. 20 mm on a 23 mm-tall gate
# is a 60 degree vertical field of view.
prims.append("""
    def Camera "Camera"
    {
        float focalLength = 20
        float verticalAperture = 23
        float2 clippingRange = (0.1, 1000)
        double3 xformOp:translate = (0, 3, 30)
        float3 xformOp:rotateXYZ = (-8, 0, 0)
        uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:rotateXYZ"]
    }""")

with open("ShadowTest.usda", "w") as f:
    f.write('#usda 1.0\n(\n    defaultPrim = "ShadowTest"\n    metersPerUnit = 1\n    upAxis = "Y"\n)\n\n')
    f.write('def Xform "ShadowTest"\n{\n    def Scope "Materials"\n    {')
    f.write(material("Ground", "(0.45, 0.45, 0.45)", 0.9))
    f.write(material("Clay", "(0.7, 0.45, 0.3)", 0.7))
    f.write(material("White", "(0.85, 0.85, 0.85)", 0.5))
    f.write(LEAF)
    f.write("\n    }\n")
    f.write("".join(prims))
    f.write("\n}\n")
