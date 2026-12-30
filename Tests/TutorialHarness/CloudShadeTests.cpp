///========================================================
/// @author Gary Yang
/// @brief  Chapter 62's supplied test: the clouds' new arithmetic on the CPU, one stage per section
/// @copyright (C) Gary 2026
///========================================================
// The reader raises this as the chapter grows the code: 0 before it (the numbers the text uses, and none of the chapter's
// code), 1 in section 2 (three numbers in one word), 2 in section 3 (the tiles of the fine cube), 3 in section 6 (the sun's way
// through the layer) and 4 in section 7 (where a point finds its shade). Every stage from 1 on calls the functions of
// Shaders/Include/CloudMath.h, the same text the shaders compile. No device is created: what the GPU makes of them is on the
// screen, not here.
#define PF_TEST_STAGE 0   // raised in sections 2, 3, 6 and 7 of Chapter 62

// Each breaks this test's own copy of a step, not your code, and must then fail. 1: the light goes straight up through the
// layer, however low the sun is, so stage 3 fails. 2: the lookup leaves out the offset, so stage 4 finds shade without its
// cloud. 3: the lookup does not ask whether the shade is on, so stage 4 fails. Set it back to 0.
#define CLOUD_TEST_CONTROL 0

#if PF_TEST_STAGE >= 1
#include "CloudMath.h"
#endif

#include <glm/glm.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <set>
#include <string>
#include <vector>

namespace {

int                   g_failures = 0;
int                   g_checks   = 0;
std::set<std::string> g_said;   // a check in a loop says its line once, for the first case that failed

// Says what was expected and what came. `at` names the case, where one check has many.
void report(const char* what, const std::string& at, const double* expected, const double* came, int count)
{
    ++g_failures;
    if (!g_said.insert(what).second) { return; }
    const auto print = [count](const double* values) {
        for (int i = 0; i < count; ++i) { std::cout << (i == 0 ? "" : ", ") << values[i]; }
    };
    std::cout << std::setprecision(9) << "FAIL: " << what << (at.empty() ? "" : ", at ") << at << "\n      expected ";
    print(expected);
    std::cout << "\n      came     ";
    print(came);
    std::cout << "\n";
}

// Written so that a NaN fails: every comparison with one is false.
bool closeTo(double expected, double came, double tolerance) { return std::abs(expected - came) <= tolerance; }

// Without a tolerance the two must be equal, to the last bit.
void expect(const char* what, double expected, double came, double tolerance = 0.0, const std::string& at = {})
{
    ++g_checks;
    if (!closeTo(expected, came, tolerance)) { report(what, at, &expected, &came, 1); }
}

template <glm::length_t N, class A, class B>
void expect(const char* what, const glm::vec<N, A>& expected, const glm::vec<N, B>& came, double tolerance = 0.0,
            const std::string& at = {})
{
    ++g_checks;
    double wanted[N];
    double got[N];
    bool   same = true;
    for (glm::length_t i = 0; i < N; ++i)
    {
        wanted[i] = static_cast<double>(expected[i]);
        got[i]    = static_cast<double>(came[i]);
        same      = same && closeTo(wanted[i], got[i], tolerance);
    }
    if (!same) { report(what, at, wanted, got, N); }
}

constexpr double PI = 3.14159265358979;

void stage0()
{
    // Section 1: who blurs the clouds? A texel of the cube is 2 / 256 of the distance wide; the finest noise has 700 m on 32 texels.
    const double cubeTexel = 2.0 / 256.0;
    expect("overhead, 1500 m away, the cube's texel is 12 m wide", 12.0, 1500.0 * cubeTexel, 0.5);
    expect("the finest noise texel is 22 m wide", 22.0, 700.0 / 32.0, 0.5);
    expect("the two are the same at 2.8 km", 2800.0, 700.0 / 32.0 / cubeTexel, 1.0);

    // Section 6: 100 m of cloud at 0.01 per metre, with the sun overhead and at 30 degrees, as greys of the map.
    expect("a sun overhead gets through as grey 94", 94.0, std::round(255.0 * std::exp(-0.01 * 100.0)));
    expect("a sun at 30 degrees as grey 35", 35.0, std::round(255.0 * std::exp(-0.01 * 100.0 / std::sin(PI / 6.0))));
    expect("the weather's 40 km are five repeats of the shape's 8 km", 5.0, 40000.0 / 8000.0);
}

#if PF_TEST_STAGE >= 1

using namespace pf::shared;

void stage1()
{
    // Everything off: the word is the old switch, and the numbers come back as exactly 0 and exactly 1.
    expect("switched off, the word is the old 0", 0u, cloudLayerWord(0u, 0.0f, 1.0f));
    expect("switched off, with the slab, the word is the old 1", 1u, cloudLayerWord(1u, 0.0f, 1.0f));
    for (const std::uint32_t slab : { 0u, 1u })
    {
        expect("switched off, there are no fine wisps", 0.0, cloudFineShare(slab));
        expect("switched off, the firmness is exactly 1", 1.0, cloudFirmness(slab));
    }

    expect("a slab, 0.25 and 3 in one word", 1u + 64u * 256u + 32u * 65536u, cloudLayerWord(1u, 0.25f, 3.0f));
    expect("0.25 comes back as 64 / 255", 64.0f / 255.0f, cloudFineShare(cloudLayerWord(1u, 0.25f, 3.0f)));
    expect("3 comes back as 3", 3.0, cloudFirmness(cloudLayerWord(1u, 0.25f, 3.0f)));
    expect("everything as high as it goes", 1u + 255u * 256u + 240u * 65536u, cloudLayerWord(1u, 1.0f, 16.0f));

    // Every pair of numbers the word can hold, with and without the slab. If one ran into another's bits, some pair would show it.
    for (std::uint32_t slab = 0; slab <= 1; ++slab)
    {
        for (int share = 0; share <= 255; ++share)
        {
            for (int firmness = 0; firmness <= 255; ++firmness)
            {
                const glm::vec3     asked{ static_cast<float>(slab), static_cast<float>(share) / 255.0f,
                                           1.0f + static_cast<float>(firmness) / 16.0f };
                const std::uint32_t word = cloudLayerWord(slab, asked.y, asked.z);
                expect("slab, share and firmness come back as they went in", asked,
                       glm::vec3(static_cast<float>(word & 255u), cloudFineShare(word), cloudFirmness(word)));
                expect("the top 8 bits stay free", 0u, word >> 24);
            }
        }
    }

    // A slider stops between two steps, too. Then the nearest one counts, never one further away.
    for (int i = 0; i <= 1000; ++i)
    {
        const float share    = static_cast<float>(i) / 1000.0f;
        const float firmness = 1.0f + 15.0f * share;
        expect("a share comes back as its nearest 255th", share, cloudFineShare(cloudLayerWord(0u, share, 1.0f)), 0.5 / 255.0 + 1e-6);
        expect("a firmness comes back as its nearest 16th", firmness, cloudFirmness(cloudLayerWord(0u, 0.0f, firmness)), 0.5 / 16.0 + 1e-5);
    }
}

#endif
#if PF_TEST_STAGE >= 2

// Whether a texel of the cube looks up. Vulkan's rule for cube images: face 2 is +Y and face 3 is -Y, and on the four sides row 0
// is the top. This is worked out from the direction, not from the tiles.
bool looksUp(int face, int row, int faceSize)
{
    if (face == 2 || face == 3) { return face == 2; }
    return 1.0 - 2.0 * (row + 0.5) / faceSize > 0.0;
}

// Marches every tile of a cube once and counts how often each texel was met.
void marchTiles(int faceSize, bool upperHalfOnly)
{
    const std::string         size = "faces of " + std::to_string(faceSize);
    const auto                index = [faceSize](int x, int y, int face) {
        return (static_cast<std::size_t>(face) * faceSize + y) * faceSize + x;
    };
    std::vector<std::uint8_t> times(index(0, 0, 6), std::uint8_t{ 0 });
    for (std::uint32_t tile = 0; tile < cloudTileCount(faceSize); ++tile)
    {
        const glm::ivec3 first = cloudTile(tile, faceSize);
        const glm::ivec3 last{ faceSize - CLOUD_FACE_SIZE, faceSize - CLOUD_FACE_SIZE, 5 };
        const glm::ivec3 inside = glm::clamp(first, glm::ivec3(0), last);
        expect("a tile lies in the cube", inside, first, 0.0, size + ", tile " + std::to_string(tile));
        if (inside != first) { continue; }
        for (int y = first.y; y < first.y + CLOUD_FACE_SIZE; ++y)
        {
            for (int x = first.x; x < first.x + CLOUD_FACE_SIZE; ++x) { ++times[index(x, y, first.z)]; }
        }
    }

    for (int face = 0; face < 6; ++face)
    {
        int         wanted = 0, came = 0;   // of the first texel that is wrong, if there is one
        std::string where;
        for (int y = 0; y < faceSize && where.empty(); ++y)
        {
            for (int x = 0; x < faceSize && where.empty(); ++x)
            {
                wanted = !upperHalfOnly || looksUp(face, y, faceSize) ? 1 : 0;
                came   = times[index(x, y, face)];
                if (came == wanted) { continue; }
                where = size + ", face " + std::to_string(face) + ", texel (" + std::to_string(x) + ", " + std::to_string(y) + ")";
            }
        }
        expect("how often a round of all tiles marches a texel", wanted, came, 0.0, where);
    }
}

void stage2()
{
    expect("the coarse cube has six tiles", 6u, cloudTileCount(CLOUD_FACE_SIZE));
    expect("the fine cube has twelve", 12u, cloudTileCount(CLOUD_FACE_FINE));
    for (int face = 0; face < 6; ++face)
    {
        expect("a tile of the coarse cube is its face, as before", glm::ivec3(0, 0, face), cloudTile(static_cast<std::uint32_t>(face), CLOUD_FACE_SIZE));
    }
    expect("fine tile 0 begins the top face", glm::ivec3(0, 0, 2), cloudTile(0u, CLOUD_FACE_FINE));
    expect("fine tile 3 is the top's last quarter", glm::ivec3(256, 256, 2), cloudTile(3u, CLOUD_FACE_FINE));
    expect("fine tile 4 begins the side +X", glm::ivec3(0, 0, 0), cloudTile(4u, CLOUD_FACE_FINE));
    expect("fine tile 5 is its other half", glm::ivec3(256, 0, 0), cloudTile(5u, CLOUD_FACE_FINE));
    expect("fine tile 8 begins the side +Z", glm::ivec3(0, 0, 4), cloudTile(8u, CLOUD_FACE_FINE));
    expect("fine tile 11 is the last of the side -Z", glm::ivec3(256, 0, 5), cloudTile(11u, CLOUD_FACE_FINE));

    marchTiles(CLOUD_FACE_SIZE, false);   // six whole faces, as before
    marchTiles(CLOUD_FACE_FINE, true);    // all that looks up, and nothing below the horizon
}

#endif
#if PF_TEST_STAGE >= 3

// The unit direction toward a sun so many degrees above the horizon; turned from +X toward +Z.
glm::vec3 sunAt(double elevation, double turned)
{
    const double up = elevation * PI / 180.0, around = turned * PI / 180.0;
    return glm::vec3(std::cos(up) * std::cos(around), std::sin(up), std::cos(up) * std::sin(around));
}

// The same for a given height of the direction, for suns so near the horizon that degrees would not say it.
glm::vec3 sunOfHeight(float height)
{
    const float flat = std::sqrt(1.0f - height * height);
    return glm::vec3(0.6f * flat, height, 0.8f * flat);
}

// A layer of cloud: where it begins and ends, in metres up, and how much of the light a metre of it takes.
struct Layer
{
    float bottom;
    float top;
    float extinction;
};

// This test's copy of the loop in CloudShade.comp.glsl: the light that gets from the sun down to a place of the layer's base.
// `cloudAt(x, z)` is how much cloud stands over a place, 0 to 1.
template <class CloudAt>
double lightThrough(const Layer& layer, glm::dvec2 entry, glm::vec3 toSun, CloudAt cloudAt)
{
    const int        steps = 32;
    const glm::dvec2 slope = cloudShadeSlope(toSun);
    const double     climb = static_cast<double>(layer.top - layer.bottom) / steps;
    double           cloud = 0.0;
    for (int i = 0; i < steps; ++i)
    {
        const glm::dvec2 at = entry + slope * ((i + 0.5) * climb);
        cloud += cloudAt(at.x, at.y) * climb;
    }
#if CLOUD_TEST_CONTROL == 1
    return std::exp(-cloud * layer.extinction);
#else
    return std::exp(-cloud * layer.extinction * cloudShadePath(toSun));
#endif
}

void stage3()
{
    expect("the slope toward (0.6, 0.8, 0)", glm::vec2(0.75f, 0.0f), cloudShadeSlope({ 0.6f, 0.8f, 0.0f }), 1e-6);
    expect("the slope toward (0, 0.8, -0.6): z has its own place", glm::vec2(0.0f, -0.75f), cloudShadeSlope({ 0.0f, 0.8f, -0.6f }), 1e-6);
    expect("the path toward (0.6, 0.8, 0)", 1.25, cloudShadePath({ 0.6f, 0.8f, 0.0f }), 1e-6);
    expect("the path to a sun overhead", 1.0, cloudShadePath(sunAt(90.0, 0.0)), 1e-6);
    expect("the path to a sun at 30 degrees", 2.0, cloudShadePath(sunAt(30.0, 0.0)), 1e-5);

    // From 3 degrees up: go along the ray for `path` metres, and you are one metre higher and `slope` further on.
    for (int elevation = 3; elevation <= 90; ++elevation)
    {
        for (int turned = 0; turned < 360; turned += 45)
        {
            const std::string at    = std::to_string(elevation) + " degrees up, turned by " + std::to_string(turned);
            const glm::vec3   toSun = sunAt(elevation, turned);
            const glm::vec2   slope = cloudShadeSlope(toSun);
            const float       path  = cloudShadePath(toSun);
            expect("the path is 1 / sin(elevation)", 1.0 / std::sin(elevation * PI / 180.0), path, 1e-5 * path, at);
            expect("the path along the ray climbs one metre and moves by the slope", glm::vec3(slope.x, 1.0f, slope.y), toSun * path, 1e-5 * path, at);
        }
    }

    // A sun at, just above and below the horizon. All of them count as one at 3 degrees, and nothing is divided by zero.
    const float horizon = cloudShadePath(sunOfHeight(0.0f));
    expect("the path to a sun on the horizon", 20.025, horizon, 1e-3);
    for (const float height : { 0.05f, 0.01f, 1e-4f, 1e-30f, 0.0f, -0.0f, -1e-30f, -1e-4f, -0.01f, -0.05f })
    {
        const std::string at    = "a height of " + std::to_string(height);
        const glm::vec3   toSun = sunOfHeight(height);
        expect("near the horizon the path hardly changes", horizon, cloudShadePath(toSun), 0.03, at);
        expect("near the horizon the slope still leads toward the sun", glm::vec2(12.0f, 16.0f), cloudShadeSlope(toSun), 0.03, at);
    }
    expect("10 degrees below the horizon the slope still leads toward the sun", std::cos(PI / 18.0) / 0.05, cloudShadeSlope(sunAt(-10.0, 0.0)).x, 1e-3);
    expect("a sun straight below has no slope", glm::vec2(0.0f), cloudShadeSlope({ 0.0f, -1.0f, 0.0f }));
    expect("and the shortest path", 1.0, cloudShadePath({ 0.0f, -1.0f, 0.0f }));

    // The slab: cloud everywhere, 100 m thick, 0.01 per metre. Its answer is known for every sun: e^(-thickness x extinction / sin).
    const Layer slab{ 1500.0f, 1600.0f, 0.01f };
    const auto  full = [](double, double) { return 1.0; };
    expect("the slab under a sun overhead", std::exp(-1.0), lightThrough(slab, glm::dvec2(0.0), sunAt(90.0, 0.0), full), 1e-6);
    expect("the slab under a sun at 30 degrees", std::exp(-2.0), lightThrough(slab, glm::dvec2(0.0), sunAt(30.0, 0.0), full), 1e-6);
    for (int elevation = 3; elevation <= 90; ++elevation)
    {
        expect("the slab under any sun", std::exp(-1.0 / std::sin(elevation * PI / 180.0)),
               lightThrough(slab, glm::dvec2(1234.0, -567.0), sunAt(elevation, 200.0), full), 1e-5, std::to_string(elevation) + " degrees up");
    }
    expect("a clear sky takes nothing at all", 1.0, lightThrough(slab, glm::dvec2(0.0), sunAt(30.0, 0.0), [](double, double) { return 0.0; }));
}

#endif
#if PF_TEST_STAGE >= 4

constexpr double WIDTH = CLOUD_SHADE_WIDTH;
constexpr float  BASE  = 1500.0f;   // where the layer begins, metres up

// Where a point's light enters the clouds, worked out here in doubles: up to the layer's base along the ray to the sun, and back by
// what the wind has blown. In repeats of the map.
glm::dvec2 placeByHand(glm::vec3 point, glm::vec3 toSun, glm::dvec2 blown)
{
    const double rise = (static_cast<double>(BASE) - point.y) / std::max(static_cast<double>(toSun.y), 0.05);
    return glm::dvec2(point.x + toSun.x * rise - blown.x, point.z + toSun.z * rise - blown.y) / WIDTH;
}

// The sampler repeats the map, so whole repeats do not count: `came` is moved to the repeat next to `expected`.
void expectPlace(const char* what, glm::dvec2 expected, glm::dvec2 came, double tolerance, const std::string& at = {})
{
    expect(what, expected, came - glm::round(came - expected), tolerance, at);
}

glm::vec2 placeOf(glm::vec3 point, glm::vec3 toSun, glm::vec2 blown)
{
    return cloudShadePlace(point, toSun, cloudShadeOffset(toSun, BASE, blown));
}

// Clouds with a formula: they repeat every 40 km, and turning x or z round, or changing one for the other, makes others of them.
double stillClouds(double x, double z)
{
    return 0.5 + 0.3 * std::sin(2.0 * PI * (5.0 * x + 2.0 * z) / WIDTH) + 0.2 * std::sin(2.0 * PI * 3.0 * z / WIDTH + 1.0);
}

// This test's copy of cloudShade in Shadows.glsl, with the sampler written out: four texels of the map, blended, and past the last
// one the first again. A texel is marched when it is asked for.
double shadeAt(const ShadowData& data, const Layer& layer, glm::vec3 point)
{
#if CLOUD_TEST_CONTROL != 3
    if ((data.flags & SHADOW_FLAG_CLOUDS) == 0u) { return 1.0; }
#endif
    const glm::vec3 toSun = -glm::vec3(data.sunDirection);
#if CLOUD_TEST_CONTROL == 2
    const glm::vec2 offset{ 0.0f };
#else
    const glm::vec2 offset{ data.sunDirection.w, data.cloudOffsetZ };
#endif
    const glm::dvec2 texel = glm::dvec2(cloudShadePlace(point, toSun, offset)) * static_cast<double>(CLOUD_SHADE_SIZE) - 0.5;
    const glm::dvec2 first = glm::floor(texel);
    const glm::dvec2 share = texel - first;
    double           light = 0.0;
    for (const glm::dvec2 step : { glm::dvec2(0, 0), glm::dvec2(1, 0), glm::dvec2(0, 1), glm::dvec2(1, 1) })
    {
        const glm::dvec2 number = glm::mod(first + step, static_cast<double>(CLOUD_SHADE_SIZE));   // 0 to 1023, below 0 too
        const glm::dvec2 weight = glm::mix(1.0 - share, share, step);
        light += weight.x * weight.y * lightThrough(layer, (number + 0.5) * WIDTH / static_cast<double>(CLOUD_SHADE_SIZE), toSun, stillClouds);
    }
    return light;
}

// What ShadowMaps::WriteCloudShade puts into the block, for a sun and a wind.
ShadowData shadowDataFor(glm::vec3 toSun, glm::vec2 blown)
{
    const glm::vec2 offset = cloudShadeOffset(toSun, BASE, blown);
    ShadowData      data{};
    data.flags        = SHADOW_FLAG_CLOUDS;
    data.sunDirection = glm::vec4(-toSun, offset.x);
    data.cloudOffsetZ = offset.y;
    return data;
}

void stage4()
{
    // Worked out on the page.
    const glm::vec3 sun{ 0.6f, 0.8f, 0.0f };
    expect("the offset after 5 km of wind", glm::vec2(0.903125f, 0.0f), cloudShadeOffset(sun, BASE, { 5000.0f, 0.0f }), 1e-6);
    expect("the place of (1000, 200, -400) with it", glm::vec2(0.924375f, -0.01f),
           cloudShadePlace({ 1000.0f, 200.0f, -400.0f }, sun, { 0.903125f, 0.0f }), 1e-6);

    std::mt19937                          random(62);
    std::uniform_real_distribution<float> sideways(-5000.0f, 5000.0f), up(0.0f, 1000.0f), turn(0.0f, 360.0f);
    const std::array<double, 7>           suns{ 90.0, 35.0, 10.0, 3.0, 0.01, 0.0, -0.01 };
    for (int i = 0; i < 700; ++i)
    {
        const double      elevation = suns[static_cast<std::size_t>(i) % suns.size()];
        const std::string at        = "case " + std::to_string(i) + ", a sun " + std::to_string(elevation) + " degrees up";
        const glm::vec3   toSun     = sunAt(elevation, turn(random));
        const glm::vec3   point{ sideways(random), up(random), sideways(random) };
        const glm::vec2   blown{ 20.0f * sideways(random), 20.0f * sideways(random) };   // to 100 km, either way
        const glm::vec2   place = placeOf(point, toSun, blown);

        // 2e-5 of a repeat is 80 cm, a fiftieth of a texel: more than floats lose here, and far less than anybody sees.
        expectPlace("a point's place is where its light enters the clouds", placeByHand(point, toSun, blown), place, 2e-5, at);

        const glm::vec2 offset = cloudShadeOffset(toSun, BASE, blown);
        expect("the offset stays between 0 and 1", glm::clamp(offset, 0.0f, 1.0f), offset, 0.0, at);

        // Everything on one ray to the sun lies in the same shade. Below 3 degrees the ray that counts is steeper than the sun's.
        const float     higher = up(random);
        const glm::vec2 slope  = cloudShadeSlope(toSun);
        const glm::vec3 onRay  = point + glm::vec3(slope.x, 1.0f, slope.y) * higher;
        expectPlace("two points on one ray to the sun have one place", place, placeOf(onRay, toSun, blown), 2e-5, at);

        // The wind carries the shade with it: as much further for the point as for the clouds, and nothing has changed.
        const glm::vec2 gust{ sideways(random), sideways(random) };
        expectPlace("the shade slides with the wind", place, placeOf(point + glm::vec3(gust.x, 0.0f, gust.y), toSun, blown + gust), 2e-5, at);

        // 40 km further on the same clouds stand again. The wind that blew 40 km has changed nothing, either.
        const glm::vec2 further = placeOf(point + glm::vec3(CLOUD_SHADE_WIDTH, 0.0f, -CLOUD_SHADE_WIDTH), toSun, blown);
        expect("40 km further on, the place is one repeat further", glm::dvec2(place) + glm::dvec2(1.0, -1.0), glm::dvec2(further), 2e-5, at);
        const glm::vec2 later = placeOf(point, toSun, blown + glm::vec2(CLOUD_SHADE_WIDTH, -CLOUD_SHADE_WIDTH));
        expectPlace("40 km of wind bring the same clouds back", place, later, 2e-5, at);

        // A thousand kilometres of wind are 25 repeats: hours later the place is as exact as at the start.
        expectPlace("a million metres of wind leave the place as it was", placeOf(point, toSun, glm::vec2(0.0f)),
                    placeOf(point, toSun, { 1.0e6f, -1.0e6f }), 2e-5, at);
    }

    // The whole way, as the picture goes it: the map of clouds that stand still, read with the offset, against light that comes down
    // to the point through clouds that the wind has moved.
    const Layer layer{ BASE, 4000.0f, 0.0006f };
    for (int i = 0; i < 300; ++i)
    {
        const double    elevation = 15.0 + 75.0 * (i % 6) / 5.0;
        const glm::vec3 toSun     = sunAt(elevation, turn(random));
        const glm::vec3 point{ 4.0f * sideways(random), up(random), 4.0f * sideways(random) };
        const glm::vec2 blown     = i % 3 == 0 ? glm::vec2(0.0f) : glm::vec2(20.0f * sideways(random), 20.0f * sideways(random));

        const double climb = (static_cast<double>(layer.top) - layer.bottom) / 32.0;
        double       cloud = 0.0;
        for (int step = 0; step < 32; ++step)
        {
            const double rise = (layer.bottom + (step + 0.5) * climb - point.y) / toSun.y;   // metres along the ray
            cloud += stillClouds(point.x + toSun.x * rise - blown.x, point.z + toSun.z * rise - blown.y) * climb / toSun.y;
        }
        expect("the map gives a point the light that comes down to it", std::exp(-cloud * layer.extinction),
               shadeAt(shadowDataFor(toSun, blown), layer, point), 3e-3, "case " + std::to_string(i) + ", a sun " + std::to_string(elevation) + " degrees up");
    }

    // Across the seam of the map: the last texel and the first are neighbours, and no line shows on the ground.
    for (const float seam : { 0.0f, CLOUD_SHADE_WIDTH, -CLOUD_SHADE_WIDTH })
    {
        const ShadowData data   = shadowDataFor(sunAt(90.0, 0.0), glm::vec2(0.0f));
        const double     before = shadeAt(data, layer, { seam - 0.5f, 0.0f, 700.0f });
        const double     behind = shadeAt(data, layer, { seam + 0.5f, 0.0f, 700.0f });
        expect("the shade goes on across the seam", before, behind, 2e-3, "x = " + std::to_string(seam));
    }

    // Switched off: exactly 1, whatever else stands in the block. The switch is a bit of its own.
    expect("the shade's bit belongs to nobody else", 0u, SHADOW_FLAG_CLOUDS & (SHADOW_FLAG_ENABLED | SHADOW_FLAG_SHOW_CASCADES));
    ShadowData off = shadowDataFor(sun, { 5000.0f, 0.0f });
    off.flags      = SHADOW_FLAG_ENABLED | SHADOW_FLAG_SHOW_CASCADES;
    expect("switched off, all of the sun gets through", 1.0, shadeAt(off, layer, { 1000.0f, 200.0f, -400.0f }));
    expect("a ShadowData of zeros has no shade of clouds", 1.0, shadeAt(ShadowData{}, layer, { 1000.0f, 200.0f, -400.0f }));
    off.flags = SHADOW_FLAG_CLOUDS;
    expect("switched on without other shadows, the clouds dim it", 0.5, shadeAt(off, layer, { 1000.0f, 200.0f, -400.0f }), 0.45);
    expect("cloudOffsetZ lies where std140 lays it", 332u, static_cast<std::uint32_t>(offsetof(ShadowData, cloudOffsetZ)));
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
#if PF_TEST_STAGE >= 3
    stage3();
#endif
#if PF_TEST_STAGE >= 4
    stage4();
#endif
    if (g_failures != 0)
    {
        std::cout << g_failures << " of " << g_checks << " checks failed, stage " << PF_TEST_STAGE << ".\n";
        return 1;
    }
    std::cout << "PASS: better clouds, stage " << PF_TEST_STAGE << " (" << g_checks << " checks)\n";
    return 0;
}
