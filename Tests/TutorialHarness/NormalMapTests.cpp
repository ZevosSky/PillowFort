///========================================================
/// @author Gary Yang
/// @brief  The supplied test of Chapter 15's page 3: normals out of heights, on the CPU, one stage per section
/// @copyright (C) Gary 2026
///========================================================
// The reader raises this as the page grows the code: 0 before it (how a normal is stored, and none of the page's code), 1 in
// section 16 (shapes whose normals are known) and 2 in section 17 (heights in metres, and how many metres a picture covers).
// It opens no file and makes no device.
#define PF_TEST_STAGE 0   // raised in sections 16 and 17 of Chapter 15

// 1 turns green round in the test's own copy of every map, not in your code. The ramp that rises toward the top must then
// fail. If it did not, this test could not tell up from down. Set it back to 0.
#define BUMP_TEST_CONTROL 0

#if PF_TEST_STAGE >= 1
#include "PillowFort/Scene/NormalMap.h"
#endif

#include <glm/glm.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <iostream>
#include <string>
#include <vector>

namespace {

using Bytes = std::array<int, 3>;   // red, green, blue

constexpr Bytes FLAT{ 128, 128, 255 };

int         g_failures = 0;
int         g_checks   = 0;
std::string g_last;   // what is wrong in many texels is said once, for the first of them

void check(bool condition, const std::string& what, const std::string& details = {})
{
    ++g_checks;
    if (condition) { return; }
    ++g_failures;
    if (what != g_last) { std::cout << "FAIL: " << what << details << "\n"; }
    g_last = what;
}

// How a map stores a normal: each of its three numbers times 0.5, plus 0.5, times 255, to the nearest whole number.
Bytes stored(const glm::dvec3& n)
{
    const glm::dvec3 bytes = glm::floor((n * 0.5 + 0.5) * 255.0 + 0.5);
    return { static_cast<int>(bytes.x), static_cast<int>(bytes.y), static_cast<int>(bytes.z) };
}

void stage0()
{
    const double half = std::sqrt(0.5);   // a slope of 45 degrees
    check(stored({ 0.0, 0.0, 1.0 }) == FLAT, "a flat place is stored as 128 128 255");
    check(stored({ -half, 0.0, half }) == Bytes{ 37, 128, 218 }, "45 degrees up to the right is stored as 37 128 218");
    check(stored({ 0.0, -half, half }) == Bytes{ 128, 37, 218 }, "45 degrees up to the top is stored as 128 37 218");
}

#if PF_TEST_STAGE >= 1

using pf::scene::TextureImage;

// The heights of a picture, one for each texel, from a function of column and row. Row 0 is the top.
template <typename HeightAt>
std::vector<float> heightsOf(uint32_t width, uint32_t height, HeightAt heightAt)
{
    std::vector<float> heights;
    for (uint32_t y = 0; y < height; ++y)
    {
        for (uint32_t x = 0; x < width; ++x)
        {
            heights.push_back(static_cast<float>(heightAt(static_cast<double>(x), static_cast<double>(y))));
        }
    }
    return heights;
}

// What every map must be, whatever the heights are. Returns the test's own copy.
TextureImage looked(TextureImage map, uint32_t width, uint32_t height)
{
    if (map.width != width || map.height != height || map.pixels.size() != size_t(width) * height * 4)
    {
        std::cout << "FAIL: the map must be as large as the picture, with four bytes for each texel\n";
        std::exit(1);
    }
    bool opaque = true;
    for (size_t i = 0; i < map.pixels.size(); i += 4)
    {
        opaque &= map.pixels[i + 3] == 255;
#if BUMP_TEST_CONTROL == 1
        map.pixels[i + 1] = static_cast<uint8_t>(std::min(255, 256 - map.pixels[i + 1]));
#endif
    }
    check(opaque, "alpha must be 255 everywhere");
    check(!map.srgb, "normals are no color: srgb must be false");
    return map;
}

// The map of heights whose unit is one texel: 45 degrees where the height grows by 1 from one texel to the next.
TextureImage mapInTexels(const std::vector<float>& heights, uint32_t width, uint32_t height, float strength)
{
#if PF_TEST_STAGE >= 2
    return looked(pf::scene::normalMapFromHeights(heights, width, height, glm::vec2(1.0f), strength), width, height);
#else
    return looked(pf::scene::normalMapFromHeights(heights, width, height, strength), width, height);
#endif
}

Bytes bytesAt(const TextureImage& map, uint32_t x, uint32_t y)
{
    const uint8_t* texel = &map.pixels[4 * (size_t(y) * map.width + x)];
    return { texel[0], texel[1], texel[2] };
}

void checkTexel(const TextureImage& map, uint32_t x, uint32_t y, const Bytes& wanted, const char* shape)
{
    const Bytes is = bytesAt(map, x, y);
    check(is == wanted, shape, std::format(", column {}, row {}: must be {} {} {}, is {} {} {}", x, y, wanted[0], wanted[1],
                                           wanted[2], is[0], is[1], is[2]));
}

// Half a ball in the middle of a square picture. A point of a ball of radius 1 is its own normal.
struct HalfBall
{
    uint32_t size;     // texels
    double   radius;   // texels

    glm::dvec2 at(double x, double y) const
    {
        const double middle = 0.5 * (size - 1.0);
        return { (x - middle) / radius, (middle - y) / radius };   // up is positive
    }
    double height(double x, double y) const { return std::sqrt(std::max(0.0, 1.0 - glm::dot(at(x, y), at(x, y)))); }

    // Every texel within `part` of the radius must be at most 1 byte off. Near the rim the ball is too steep for one texel.
    void Check(const TextureImage& map, double part, const char* shape) const
    {
        for (uint32_t y = 0; y < size; ++y)
        {
            for (uint32_t x = 0; x < size; ++x)
            {
                if (glm::length(at(x, y)) >= part) { continue; }
                const Bytes wanted = stored(glm::dvec3(at(x, y), height(x, y)));
                const Bytes is     = bytesAt(map, x, y);
                const int   off    = std::max({ std::abs(is[0] - wanted[0]), std::abs(is[1] - wanted[1]), std::abs(is[2] - wanted[2]) });
                check(off <= 1, shape, std::format(", column {}, row {}: must be {} {} {}, at most 1 off, is {} {} {}", x, y,
                                                   wanted[0], wanted[1], wanted[2], is[0], is[1], is[2]));
            }
        }
    }
};

void stage1()
{
    // A grey is as high as its byte says, whether the picture is a color or not. Green counts for more than red.
    for (const bool srgb : { false, true })
    {
        const TextureImage picture{ .name = "greys", .width = 5, .height = 1, .srgb = srgb,
            .pixels = { 0, 0, 0, 255,  51, 51, 51, 255,  128, 128, 128, 255,  255, 255, 255, 255,  0, 255, 0, 255 } };
        const std::vector<float> heights = pf::scene::heightsFromColor(picture);
        const float wanted[5] = { 0.0f, 51.0f / 255.0f, 128.0f / 255.0f, 1.0f, 0.7152f };
        check(heights.size() == 5, "heightsFromColor gives one height for each texel");
        for (size_t i = 0; i < std::min<size_t>(5, heights.size()); ++i)
        {
            check(std::abs(heights[i] - wanted[i]) < 1e-4f, "heightsFromColor", std::format(", texel {}: must be {:.4f}, is {:.4f}",
                                                                                          i, wanted[i], heights[i]));
        }
    }

    // 16 texels across and 12 down, so that nobody can take one for the other.
    constexpr uint32_t W = 16;
    constexpr uint32_t H = 12;
    const TextureImage flat     = mapInTexels(heightsOf(W, H, [](double, double) { return 0.5; }), W, H, 1.0f);
    const TextureImage toRight  = mapInTexels(heightsOf(W, H, [](double x, double) { return x; }), W, H, 1.0f);
    const TextureImage toTop    = mapInTexels(heightsOf(W, H, [](double, double y) { return 11.0 - y; }), W, H, 1.0f);
    const TextureImage across   = mapInTexels(heightsOf(W, H, [](double x, double) { return 8.0 - std::abs(x - 8.0); }), W, H, 1.0f);
    const TextureImage downward = mapInTexels(heightsOf(W, H, [](double, double y) { return 6.0 - std::abs(y - 6.0); }), W, H, 1.0f);
    for (uint32_t y = 0; y < H; ++y)
    {
        for (uint32_t x = 0; x < W; ++x)
        {
            checkTexel(flat, x, y, FLAT, "a flat picture");
        }
    }
    // The ramps do not fit onto themselves, so their outermost texels are left out.
    for (uint32_t y = 1; y + 1 < H; ++y)
    {
        for (uint32_t x = 1; x + 1 < W; ++x)
        {
            checkTexel(toRight, x, y, { 37, 128, 218 }, "a ramp up to the right");
        }
    }
    for (uint32_t y = 1; y + 1 < H; ++y)
    {
        for (uint32_t x = 1; x + 1 < W; ++x)
        {
            checkTexel(toTop, x, y, { 128, 37, 218 }, "a ramp up to the top");
        }
    }
    // Two roofs that go on without a step where the picture begins again: up and down across it, and from row to row.
    for (uint32_t y = 0; y < H; ++y)
    {
        for (uint32_t x = 0; x < W; ++x)
        {
            const Bytes slope = x % 8 == 0 ? FLAT : x < 8 ? Bytes{ 37, 128, 218 } : Bytes{ 218, 128, 218 };
            checkTexel(across, x, y, slope, "a roof across the picture");
        }
    }
    for (uint32_t y = 0; y < H; ++y)
    {
        for (uint32_t x = 0; x < W; ++x)
        {
            const Bytes slope = y % 6 == 0 ? FLAT : y < 6 ? Bytes{ 128, 218, 218 } : Bytes{ 128, 37, 218 };
            checkTexel(downward, x, y, slope, "a roof from the top to the bottom");
        }
    }

    // Half a ball, 28 texels high and 28 round: each dome of Bumps.png is one.
    const HalfBall ball{ 64, 28.0 };
    ball.Check(mapInTexels(heightsOf(64, 64, [&](double x, double y) { return ball.height(x, y); }), 64, 64, 28.0f), 0.9, "half a ball");
}

#endif
#if PF_TEST_STAGE >= 2

using pf::scene::MeshData;

// Adds a board to a mesh, as a part of its own: `metres` wide and high, with so many `pictures` laid across it and down it.
void addBoard(MeshData& mesh, uint32_t material, glm::vec2 metres, glm::vec2 pictures)
{
    const uint32_t first = static_cast<uint32_t>(mesh.vertices.size());
    for (const glm::vec2& corner : { glm::vec2(0.0f, 0.0f), glm::vec2(1.0f, 0.0f), glm::vec2(1.0f, 1.0f), glm::vec2(0.0f, 1.0f) })
    {
        mesh.vertices.push_back({ .position = glm::vec3(corner * metres, 0.0f), .normal = glm::vec3(0.0f, 0.0f, 1.0f),
                                  .uv = glm::vec2(corner.x, 1.0f - corner.y) * pictures, .tangent = glm::vec4(0.0f) });
    }
    mesh.submeshes.push_back({ .firstIndex = static_cast<uint32_t>(mesh.indices.size()), .indexCount = 6, .materialIndex = material });
    for (const uint32_t corner : { 0u, 1u, 2u, 0u, 2u, 3u }) { mesh.indices.push_back(first + corner); }
}

void checkSize(const MeshData& mesh, uint32_t material, glm::vec2 wanted, const char* what)
{
    const glm::vec2 is = pf::scene::metresPerPicture(mesh, material);
    check(glm::length(is - wanted) < 1e-4f, what, std::format(": must be {:.3f} x {:.3f} m, is {:.3f} x {:.3f} m", wanted.x, wanted.y,
                                                             is.x, is.y));
}

void stage2()
{
    // Texels of 2 mm x 4 mm, and 2 mm more from each to the next. To the right that is 45 degrees, to the top only half as steep.
    const glm::vec2    texel{ 0.002f, 0.004f };
    const TextureImage toRight = looked(pf::scene::normalMapFromHeights(heightsOf(16, 12, [](double x, double) { return x; }),
                                                                        16, 12, texel, 0.002f), 16, 12);
    const TextureImage toTop   = looked(pf::scene::normalMapFromHeights(heightsOf(16, 12, [](double, double y) { return 11.0 - y; }),
                                                                        16, 12, texel, 0.002f), 16, 12);
    checkTexel(toRight, 7, 5, { 37, 128, 218 }, "2 mm more every 2 mm to the right");
    checkTexel(toTop, 7, 5, { 128, 70, 242 }, "2 mm more every 4 mm to the top");

    // The ball of stage 1 in half as many texels, 2 mm each. It is as deep as before, and so it must look as before.
    const HalfBall ball{ 32, 14.0 };
    const std::vector<float> heights = heightsOf(32, 32, [&](double x, double y) { return ball.height(x, y); });
    ball.Check(looked(pf::scene::normalMapFromHeights(heights, 32, 32, glm::vec2(0.002f), 0.028f), 32, 32), 0.8,
               "half a ball, 28 mm high, in half the texels");

    MeshData board;
    addBoard(board, 1, { 0.75f, 2.0f }, { 1.0f, 0.5f });
    checkSize(board, 1, { 0.75f, 4.0f }, "a board with half a picture on its height");
    checkSize(board, 2, { 0.0f, 0.0f }, "a material that the board does not wear");

    MeshData mirrored;
    addBoard(mirrored, 1, { 0.75f, 2.0f }, { -1.0f, 0.5f });
    checkSize(mirrored, 1, { 0.75f, 4.0f }, "the same board, its picture mirrored");

    addBoard(board, 2, { 1.0f, 1.0f }, { 4.0f, 2.0f });
    checkSize(board, 1, { 0.75f, 4.0f }, "two materials in one mesh, the first");
    checkSize(board, 2, { 0.25f, 0.5f }, "two materials in one mesh, the second");

    MeshData twoSizes;
    addBoard(twoSizes, 1, { 2.0f, 2.0f }, { 2.0f, 2.0f });                  // 4 square metres, 1 m for a picture
    addBoard(twoSizes, 1, { 1.0f, 1.0f }, { 1.0f / 3.0f, 1.0f / 3.0f });    // 1 square metre, 3 m for a picture
    checkSize(twoSizes, 1, { 1.4f, 1.4f }, "a large board counts for more than a small one");

    addBoard(mirrored, 1, { 5.0f, 5.0f }, { 0.0f, 0.0f });
    checkSize(mirrored, 1, { 0.75f, 4.0f }, "a part that shows a single point of the picture does not count");
}

#endif

} // namespace

int main()
{
    stage0();
#if PF_TEST_STAGE >= 1
    stage1();
#endif
#if PF_TEST_STAGE >= 2
    stage2();
#endif
    if (g_failures != 0)
    {
        std::cout << g_failures << " of " << g_checks << " checks failed, stage " << PF_TEST_STAGE << ".\n";
        return 1;
    }
    std::cout << "PASS: normals out of heights, stage " << PF_TEST_STAGE << " (" << g_checks << " checks)\n";
    return 0;
}
