# Assets/Scenes/make_cornell_box.py
# Writes CornellBox.usda: the Cornell box, from the measurements Cornell's Program of Computer
# Graphics published for it (millimetres, here metres). Run once, from Assets/Scenes/:
#     python make_cornell_box.py
# Plain Python 3, standard library only. Not part of the build: what it writes is committed.
#
# The room is lit only by a rect light under the ceiling opening, with the opening itself drawn as
# an emissive quad. The renderer adds emissive as a glow, so the quad is what you see and the rect
# light is what lights the room. The dome at intensity 0 removes the viewer's flat ambient: the
# picture is the ceiling light's direct light alone, with no light bouncing between the walls.

WHITE = "(0.725, 0.71, 0.68)"
RED = "(0.63, 0.065, 0.05)"
GREEN = "(0.14, 0.45, 0.091)"
LIGHT_RADIANCE = (17.0, 12.0, 4.0)

# Each quad: millimetres, as published. Winding is fixed below, so the order here does not matter.
WALLS = {
    "Floor":    ([(552.8, 0, 0), (0, 0, 0), (0, 0, 559.2), (549.6, 0, 559.2)], "White"),
    "Ceiling":  ([(556.0, 548.8, 0), (556.0, 548.8, 559.2), (0, 548.8, 559.2), (0, 548.8, 0)], "White"),
    "BackWall": ([(549.6, 0, 559.2), (0, 0, 559.2), (0, 548.8, 559.2), (556.0, 548.8, 559.2)], "White"),
    "RedWall":  ([(552.8, 0, 0), (549.6, 0, 559.2), (556.0, 548.8, 559.2), (556.0, 548.8, 0)], "Red"),
    "GreenWall": ([(0, 0, 559.2), (0, 0, 0), (0, 548.8, 0), (0, 548.8, 559.2)], "Green"),
}
SHORT_BLOCK = [
    [(130.0, 165.0, 65.0), (82.0, 165.0, 225.0), (240.0, 165.0, 272.0), (290.0, 165.0, 114.0)],
    [(290.0, 0.0, 114.0), (290.0, 165.0, 114.0), (240.0, 165.0, 272.0), (240.0, 0.0, 272.0)],
    [(130.0, 0.0, 65.0), (130.0, 165.0, 65.0), (290.0, 165.0, 114.0), (290.0, 0.0, 114.0)],
    [(82.0, 0.0, 225.0), (82.0, 165.0, 225.0), (130.0, 165.0, 65.0), (130.0, 0.0, 65.0)],
    [(240.0, 0.0, 272.0), (240.0, 165.0, 272.0), (82.0, 165.0, 225.0), (82.0, 0.0, 225.0)],
]
TALL_BLOCK = [
    [(423.0, 330.0, 247.0), (265.0, 330.0, 296.0), (314.0, 330.0, 456.0), (472.0, 330.0, 406.0)],
    [(423.0, 0.0, 247.0), (423.0, 330.0, 247.0), (472.0, 330.0, 406.0), (472.0, 0.0, 406.0)],
    [(472.0, 0.0, 406.0), (472.0, 330.0, 406.0), (314.0, 330.0, 456.0), (314.0, 0.0, 456.0)],
    [(314.0, 0.0, 456.0), (314.0, 330.0, 456.0), (265.0, 330.0, 296.0), (265.0, 0.0, 296.0)],
    [(265.0, 0.0, 296.0), (265.0, 330.0, 296.0), (423.0, 330.0, 247.0), (423.0, 0.0, 247.0)],
]
# The opening in the ceiling, 1 mm below it so the two never share a depth.
LIGHT_QUAD = [(343.0, 547.8, 227.0), (343.0, 547.8, 332.0), (213.0, 547.8, 332.0), (213.0, 547.8, 227.0)]
ROOM_CENTRE = (278.0, 274.4, 279.6)


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def centre(points):
    return tuple(sum(p[i] for p in points) / len(points) for i in range(3))


def facing(quad, toward):
    """The quad's corners, counter-clockwise seen from `toward` (USD's right-handed front face)."""
    normal = cross(sub(quad[1], quad[0]), sub(quad[2], quad[0]))
    return quad if dot(normal, sub(toward, centre(quad))) > 0 else list(reversed(quad))


def away(quad, inside):
    """The quad's corners, counter-clockwise seen from outside a block whose middle is `inside`."""
    c = centre(quad)
    return facing(quad, tuple(2 * c[i] - inside[i] for i in range(3)))


def metres(points):
    return ", ".join(f"({x / 1000:.4f}, {y / 1000:.4f}, {z / 1000:.4f})" for x, y, z in points)


def mesh(name, quads, material, extra=""):
    counts = ", ".join("4" for _ in quads)
    indices = ", ".join(str(i) for i in range(4 * len(quads)))
    points = metres([p for quad in quads for p in quad])
    return f"""
    def Mesh "{name}" (
        prepend apiSchemas = ["MaterialBindingAPI"]
    )
    {{
        uniform token subdivisionScheme = "none"
        int[] faceVertexCounts = [{counts}]
        int[] faceVertexIndices = [{indices}]
        point3f[] points = [{points}]{extra}
        rel material:binding = </CornellBox/Materials/{material}>
    }}"""


def material(name, color, emissive=None):
    emission = f"\n                color3f inputs:emissiveColor = {emissive}" if emissive else ""
    return f"""
        def Material "{name}"
        {{
            token outputs:surface.connect = </CornellBox/Materials/{name}/Surface.outputs:surface>

            def Shader "Surface"
            {{
                uniform token info:id = "UsdPreviewSurface"
                color3f inputs:diffuseColor = {color}{emission}
                float inputs:roughness = 1
                token outputs:surface
            }}
        }}"""


prims = []
for name, (quad, mat) in WALLS.items():
    prims.append(mesh(name, [facing(quad, ROOM_CENTRE)], mat))
for name, block in [("ShortBlock", SHORT_BLOCK), ("TallBlock", TALL_BLOCK)]:
    inside = centre([p for quad in block for p in quad])
    prims.append(mesh(name, [away(quad, inside) for quad in block], "White"))
light_corners = facing(LIGHT_QUAD, (278.0, 0.0, 279.5))
prims.append(mesh("LightOpening", [light_corners], "Light"))

peak = max(LIGHT_RADIANCE)
light_x, light_y, light_z = (278.0 / 1000, 547.7 / 1000, 279.5 / 1000)
prims.append(f"""
    # Under the opening, facing down: a rect light shines along its -Z, and -90 degrees about X turns
    # that to -Y. Its width runs along X (130 mm), its height along Z (105 mm). normalize 0: intensity
    # times color is the radiance, the published ({LIGHT_RADIANCE[0]:g}, {LIGHT_RADIANCE[1]:g}, {LIGHT_RADIANCE[2]:g}).
    def RectLight "CeilingLight"
    {{
        color3f inputs:color = ({LIGHT_RADIANCE[0] / peak:.4f}, {LIGHT_RADIANCE[1] / peak:.4f}, {LIGHT_RADIANCE[2] / peak:.4f})
        float inputs:intensity = {peak:g}
        bool inputs:normalize = 0
        float inputs:width = 0.13
        float inputs:height = 0.105
        double3 xformOp:translate = ({light_x:.4f}, {light_y:.4f}, {light_z:.4f})
        float3 xformOp:rotateXYZ = (-90, 0, 0)
        uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:rotateXYZ"]
    }}

    # No ambient: a dome at intensity 0 replaces the viewer's flat ambient (Chapter 16).
    def DomeLight "NoAmbient"
    {{
        float inputs:intensity = 0
    }}

    # Cornell's camera: 800 mm in front of the opening, looking in (+Z, so turned 180 degrees about Y).
    # A 35 mm lens on a 25 mm gate is a 39.3 degree vertical field of view.
    def Camera "Camera"
    {{
        float focalLength = 35
        float verticalAperture = 25
        float2 clippingRange = (0.05, 100)
        double3 xformOp:translate = (0.278, 0.273, -0.8)
        float3 xformOp:rotateXYZ = (0, 180, 0)
        uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:rotateXYZ"]
    }}""")

with open("CornellBox.usda", "w") as f:
    f.write('#usda 1.0\n(\n    defaultPrim = "CornellBox"\n    metersPerUnit = 1\n    upAxis = "Y"\n)\n\n')
    f.write('def Xform "CornellBox"\n{\n    def Scope "Materials"\n    {')
    f.write(material("White", WHITE))
    f.write(material("Red", RED))
    f.write(material("Green", GREEN))
    f.write(material("Light", "(0.78, 0.78, 0.78)",
                     f"({LIGHT_RADIANCE[0]:g}, {LIGHT_RADIANCE[1]:g}, {LIGHT_RADIANCE[2]:g})"))
    f.write("\n    }\n")
    f.write("".join(prims))
    f.write("\n}\n")
