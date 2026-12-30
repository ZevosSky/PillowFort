# Assets/Scenes/make_sky_test.py
# Writes Chapter 23's sky test: Textures/SkyDirections.hdr, a lat-long HDR image whose color in every
# direction d is 0.5 + 0.5 d, and SkyTest.usda, a small scene under a DomeLight that shows it. Run once,
# from Assets/Scenes/:
#     python make_sky_test.py
# Plain Python 3, standard library only. Not part of the build: what it writes is committed.

import math

WIDTH, HEIGHT = 512, 256

# Chapter 23 section 4: the direction through the centre of texel (x, y) of a lat-long image, in
# OpenEXR's convention, which UsdLux's DomeLight uses: longitude +pi at the left edge, 0 in the middle;
# latitude +pi/2 at the top.
def direction(x, y):
    longitude = (0.5 - (x + 0.5) / WIDTH) * 2.0 * math.pi
    latitude = (0.5 - (y + 0.5) / HEIGHT) * math.pi
    return (math.cos(latitude) * math.sin(longitude), math.sin(latitude), math.cos(latitude) * math.cos(longitude))

# Radiance's RGBE: three 8-bit mantissas sharing one exponent, the brightest channel's.
def rgbe(r, g, b):
    brightest = max(r, g, b)
    if brightest < 1e-32:
        return (0, 0, 0, 0)
    mantissa, exponent = math.frexp(brightest)   # brightest = mantissa * 2^exponent, mantissa in [0.5, 1)
    scale = mantissa * 256.0 / brightest
    return (int(r * scale), int(g * scale), int(b * scale), exponent + 128)

# One scanline in the run-length format every .hdr reader expects: a 4-byte marker, then each of the
# four channels in turn, as packets of at most 128 bytes copied as they are (no runs: simple, and valid).
def scanline(pixels):
    out = bytearray([2, 2, WIDTH >> 8, WIDTH & 255])
    for channel in range(4):
        values = [pixel[channel] for pixel in pixels]
        for start in range(0, WIDTH, 128):
            chunk = values[start:start + 128]
            out.append(len(chunk))
            out.extend(chunk)
    return out

with open("Textures/SkyDirections.hdr", "wb") as image:
    image.write(f"#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y {HEIGHT} +X {WIDTH}\n".encode("ascii"))
    for y in range(HEIGHT):
        row = []
        for x in range(WIDTH):
            d = direction(x, y)
            row.append(rgbe(0.5 + 0.5 * d[0], 0.5 + 0.5 * d[1], 0.5 + 0.5 * d[2]))
        image.write(scanline(row))

# The scene: a small floor, a ball and a box to see the dome light on, a camera at eye height looking
# down -Z, and the dome. Y-up and in metres, so the dome's +Y pole is the world's up.
SCENE = """#usda 1.0
(
    defaultPrim = "SkyTest"
    metersPerUnit = 1
    upAxis = "Y"
)

def Xform "SkyTest"
{
    def Camera "Camera"
    {
        float focalLength = 18
        float verticalAperture = 24
        float2 clippingRange = (0.1, 1000)
        double3 xformOp:translate = (0, 1.6, 4)
        uniform token[] xformOpOrder = ["xformOp:translate"]
    }

    def Cube "Floor"
    {
        double size = 1
        double3 xformOp:translate = (0, -0.05, 0)
        float3 xformOp:scale = (6, 0.1, 6)
        uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:scale"]
    }

    def Sphere "Ball"
    {
        double radius = 0.6
        double3 xformOp:translate = (-1, 0.6, 0)
        uniform token[] xformOpOrder = ["xformOp:translate"]
    }

    def Cube "Box"
    {
        double size = 1
        double3 xformOp:translate = (1, 0.5, 0)
        uniform token[] xformOpOrder = ["xformOp:translate"]
    }

    # The sky: the image above, unturned, at intensity 1 - so the background shows its values as they are.
    def DomeLight "Sky"
    {
        asset inputs:texture:file = @Textures/SkyDirections.hdr@
        token inputs:texture:format = "latlong"
        float inputs:intensity = 1
    }
}
"""

with open("SkyTest.usda", "w") as scene:
    scene.write(SCENE)
