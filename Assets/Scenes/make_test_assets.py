# Assets/Scenes/make_test_assets.py
# Writes the four textures MaterialTest.usda uses, and MaterialSweep.usda. Run once,
# from Assets/Scenes/:
#     python make_test_assets.py
# Plain Python 3, standard library only. Not part of the build: what it writes is
# committed like any other asset.
import math, os, struct, zlib

os.makedirs("Textures", exist_ok=True)

def write_png(name, width, height, pixel):          # pixel(x, y) -> (r, g, b, a), 0-255
    rows = b"".join(b"\x00" + bytes(c for x in range(width) for c in pixel(x, y))
                    for y in range(height))          # row 0 is the TOP of the image
    def chunk(kind, data):
        return (struct.pack(">I", len(data)) + kind + data +
                struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF))
    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)   # 8-bit RGBA
    with open(name, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) +
                chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))

# Eight grey bands whose sRGB byte values you can read back off the screen.
BANDS = [0, 32, 64, 96, 128, 160, 188, 255]
write_png("Textures/GreyBands.png", 256, 32, lambda x, y: (BANDS[x // 32],) * 3 + (255,))

# A checkerboard: 8 x 8 squares, two greys. Tiled across the floor, it is what
# mipmaps exist for.
def checker(x, y):
    v = 200 if ((x // 32) + (y // 32)) % 2 == 0 else 60
    return (v, v, v, 255)
write_png("Textures/Checker.png", 256, 256, checker)

# A normal map: a 4 x 4 grid of round bumps. OpenGL convention, like Blender's:
# +X right, +Y UP the image, +Z out of the surface; stored as n * 0.5 + 0.5.
def bumps(x, y):
    u = (x % 64 - 31.5) / 28.0
    v = -(y % 64 - 31.5) / 28.0                      # image rows run down; +Y is up
    r2 = u * u + v * v
    nx, ny, nz = (u, v, math.sqrt(1.0 - r2)) if r2 < 1.0 else (0.0, 0.0, 1.0)
    return (round((nx * 0.5 + 0.5) * 255), round((ny * 0.5 + 0.5) * 255),
            round((nz * 0.5 + 0.5) * 255), 255)
write_png("Textures/Bumps.png", 256, 256, bumps)

# A leaf: green, with alpha 255 inside an ellipse and 0 outside.
def leaf(x, y):
    u, v = (x - 127.5) / 120.0, (y - 127.5) / 60.0
    inside = u * u + v * v < 1.0
    return (60, 140, 40, 255 if inside else 0)
write_png("Textures/Leaf.png", 256, 256, leaf)

# Two rows of spheres, roughness 0 to 1 left to right: plastic in front, gold behind, and a
# camera that frames them.
# Ten materials that differ in two numbers - too repetitive to type by hand.
ROUGHNESS = [0.0, 0.25, 0.5, 0.75, 1.0]
ROWS = [("Plastic", (0.6, 0.6, 0.6), 0.0, 0.0), ("Gold", (1.0, 0.77, 0.34), 1.0, -1.25)]
materials, spheres = [], []
for row, color, metallic, z in ROWS:
    for i, roughness in enumerate(ROUGHNESS):
        name = f"{row}{i}"
        materials.append(f"""
        def Material "{name}"
        {{
            token outputs:surface.connect = </MaterialSweep/Materials/{name}/Surface.outputs:surface>

            def Shader "Surface"
            {{
                uniform token info:id = "UsdPreviewSurface"
                color3f inputs:diffuseColor = {color}
                float inputs:metallic = {metallic}
                float inputs:roughness = {roughness}
                token outputs:surface
            }}
        }}""")
        spheres.append(f"""
    def Sphere "{name}Sphere" (
        prepend apiSchemas = ["MaterialBindingAPI"]
    )
    {{
        double radius = 0.4
        double3 xformOp:translate = ({(i - 2) * 1.0}, 0.5, {z})
        uniform token[] xformOpOrder = ["xformOp:translate"]
        rel material:binding = </MaterialSweep/Materials/{name}>
    }}""")

with open("MaterialSweep.usda", "w") as f:
    f.write("#usda 1.0\n(\n    defaultPrim = \"MaterialSweep\"\n    metersPerUnit = 1\n    upAxis = \"Y\"\n)\n\n")
    f.write("def Xform \"MaterialSweep\"\n{\n    def Scope \"Materials\"\n    {")
    f.write("".join(materials))
    f.write("\n    }\n")
    f.write("".join(spheres))
    f.write("""

    def Camera "Camera"
    {
        float focalLength = 24
        float verticalAperture = 24
        float2 clippingRange = (0.1, 100)
        double3 xformOp:translate = (0, 2, 6.5)
        float xformOp:rotateX = -12
        uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:rotateX"]
    }""")
    f.write("\n}\n")
