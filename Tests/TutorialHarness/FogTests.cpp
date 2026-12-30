///========================================================
/// @author Gary Yang
/// @brief  Chapter 60's supplied test: the fog's arithmetic on the CPU, one stage per section
/// @copyright (C) Gary 2026
///========================================================
// The reader raises this as the chapter grows the code: 0 before it (the numbers the text uses, and none of the chapter's
// code), 1 in section 2 (how much light gets through), 2 in section 3 (the phase function, and steps that add up), 3 in
// section 4 (where the fog ends), 4 in section 6 (the slices of the block) and 5 in section 12 (last frame's cells). Every
// stage from 1 on calls the functions of Shaders/Include/FogMath.h, the same text the shaders compile. No device is created:
// what the GPU makes of them is on the screen, not here.
#define PF_TEST_STAGE 0   // raised in sections 2, 3, 4, 6 and 12 of Chapter 60

// Each breaks this test's own copy of a step, not your code, and must then fail. 1: a step takes its light times its length
// instead of its own share, so stage 2 finds that two steps are not one. 2: slices of equal thickness, so stage 4 fails.
// 3: last frame's place looked up with this frame's camera, so stage 5 fails. Set it back to 0.
#define FOG_TEST_CONTROL 0

#if PF_TEST_STAGE >= 1
#include "FogMath.h"
#endif

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <random>

namespace {

int         g_failures = 0;
int         g_checks   = 0;
const char* g_last     = nullptr;   // a check in a loop says its line once, not two thousand times

void check(bool condition, const char* message)
{
    ++g_checks;
    if (condition) { return; }
    ++g_failures;
    if (message != g_last) { std::cout << "FAIL: " << message << "\n"; }
    g_last = message;
}

bool closeTo(double a, double b, double tolerance) { return std::abs(a - b) <= tolerance; }

void stage0()
{
    // The two predictions of section 1, at 0.03 per metre: the wall at 20 m, and the sky, which has no distance at all.
    check(closeTo(std::exp(-0.03 * 20.0), 0.549, 0.001), "a wall 20 m away keeps 55 % of its light");
    check(std::exp(-0.03 * 10000.0) < 1e-100, "ten kilometres of the same fog leave nothing");
    // Section 5: how many of twelve steps over 20 m land in a beam 2 m thick, wherever the beam lies.
    int fewest = 12, most = 0;
    for (double start = 0.0; start < 18.0; start += 0.01)
    {
        int inside = 0;
        for (int i = 0; i < 12; ++i)
        {
            const double at = (i + 0.5) * 20.0 / 12.0;
            inside += at >= start && at < start + 2.0;
        }
        fewest = std::min(fewest, inside);
        most   = std::max(most, inside);
    }
    check(fewest == 1 && most == 2, "the count of steps in a beam is not what section 5 works out");
}

#if PF_TEST_STAGE >= 1

using namespace pf::shared;

void stage1()
{
    check(fogTransmittance(0.0f, 1000.0f) == 1.0f, "no fog lets everything through");
    check(closeTo(fogTransmittance(0.03f, 20.0f), 0.5488, 1e-4), "0.03 per metre leaves 55 % after 20 m");
    check(closeTo(fogTransmittance(0.03f, 8.0f) * fogTransmittance(0.03f, 12.0f), fogTransmittance(0.03f, 20.0f), 1e-6),
          "8 m and then 12 m let through what 20 m do");
    const FogData none{};
    check(none.density == 0.0f && none.flags == 0u, "a FogData of zeros is no fog");
    check(sizeof(FogData) == 128 && offsetof(FogData, lastLens) == 112, "FogData lies as std140 lays it");
}

#endif
#if PF_TEST_STAGE >= 2

// Section 3's loop for a point `metres` away whose air is lit everywhere: the light that arrives, for a source of 1.
double marchLit(float density, float metres, int steps)
{
    const float keep  = fogTransmittance(density, metres / static_cast<float>(steps));
    double      light = 0.0;
    double      left  = 1.0;
    for (int i = 0; i < steps; ++i)
    {
#if FOG_TEST_CONTROL == 1
        light += left * density * metres / steps;
#else
        light += left * (1.0 - keep);
#endif
        left *= keep;
    }
    return light;
}

void stage2()
{
    // Over every direction there is, the shares add up to all of it, however far the fog leans.
    for (const float lean : { 0.0f, 0.3f, 0.55f, 0.9f })
    {
        double    sum = 0.0;
        const int n   = 20000;
        for (int i = 0; i < n; ++i)
        {
            const double cosAngle = -1.0 + 2.0 * (i + 0.5) / n;
            sum += fogPhase(static_cast<float>(cosAngle), lean) * 2.0 * 3.14159265358979 * (2.0 / n);
        }
        check(closeTo(sum, 1.0, 2e-3), "the phase function adds up to 1 over the sphere");
    }
    check(closeTo(fogPhase(-1.0f, 0.0f), 0.0795775, 1e-6) && closeTo(fogPhase(1.0f, 0.0f), 0.0795775, 1e-6),
          "without a lean every direction gets 1 / 4 pi");
    check(fogPhase(1.0f, 0.55f) > 20.0f * fogPhase(-1.0f, 0.55f), "at 0.55 far more light goes on than comes back");

    // Even fog has one answer, 1 - e^(-density x metres), and the number of steps must not change it.
    const double whole = 1.0 - std::exp(-0.03 * 20.0);
    check(closeTo(marchLit(0.03f, 20.0f, 1), whole, 1e-5), "one step finds the whole answer");
    check(closeTo(marchLit(0.03f, 20.0f, 2), whole, 1e-5), "two steps add up to one");
    check(closeTo(marchLit(0.03f, 20.0f, 12), whole, 1e-5), "twelve steps add up to one");
}

#endif
#if PF_TEST_STAGE >= 3

void stage3()
{
    check(fogShare(60.0f, 20.0f) == 1.0f, "a wall 20 m away is reached through fog all the way");
    check(closeTo(fogShare(60.0f, 120.0f), 0.5, 1e-6), "of the way to a wall at 120 m, half lies in 60 m of fog");
    check(fogShare(60.0f, 1.0e6f) * 1.0e6f <= 60.001f, "even the sky has no more than 60 m of fog in front of it");
    check(fogShare(60.0f, -5.0f) == 1.0f, "a point behind the camera changes nothing");
}

#endif
#if PF_TEST_STAGE >= 4

float sliceDistance(float slice, float reach)
{
#if FOG_TEST_CONTROL == 2
    return reach * slice / static_cast<float>(FOG_SLICES);
#else
    return fogSliceDistance(slice, reach);
#endif
}

void stage4()
{
    for (const float reach : { 20.0f, 60.0f, 400.0f })
    {
        check(closeTo(sliceDistance(0.0f, reach), 0.0, 1e-6), "the first slice begins at the camera");
        check(closeTo(sliceDistance(FOG_SLICES, reach), reach, reach * 1e-4), "the last one ends at the reach");
        float before = -1.0f;
        for (int i = 0; i <= FOG_SLICES; ++i)
        {
            const float at = sliceDistance(static_cast<float>(i), reach);
            check(at > before, "every slice begins behind the one before it");
            check(closeTo(fogSliceAt(at, reach), i, 0.01), "a slice's distance leads back to the slice");
            before = at;
        }
        const float first = sliceDistance(1.0f, reach);
        const float last  = reach - sliceDistance(FOG_SLICES - 1.0f, reach);
        check(first < reach / 1000.0f, "the slice at the camera is thinner than a thousandth of the reach");
        check(last / first > 100.0f && last / first < FOG_THICKENING, "the last slice is over a hundred times as thick");
    }
}

#endif
#if PF_TEST_STAGE >= 5

struct Eye
{
    glm::mat4 view;
    glm::mat4 projection;
    glm::vec3 position;
};

// A camera as Chapter 10 builds it: right-handed, looking down its -Z, y down on the screen.
Eye eyeAt(glm::vec3 position, float yaw, float pitch)
{
    const glm::vec3 ahead{ std::cos(pitch) * std::sin(yaw), std::sin(pitch), -std::cos(pitch) * std::cos(yaw) };
    glm::mat4       projection = glm::perspectiveRH_ZO(glm::radians(60.0f), 16.0f / 9.0f, 0.1f, 200.0f);
    projection[1][1]           = -projection[1][1];
    return { glm::lookAtRH(position, position + ahead, glm::vec3(0.0f, 1.0f, 0.0f)), projection, position };
}

// The middle of a cell in the world, written out here with the inverse of the camera instead of the shader's fogRay.
glm::vec3 middleOf(const Eye& eye, glm::vec3 cell, float reach)
{
    const float     away = fogSliceDistance(cell.z + 0.5f, reach);
    const glm::vec2 ndc{ (cell.x + 0.5f) / FOG_CELLS_X * 2.0f - 1.0f, (cell.y + 0.5f) / FOG_CELLS_Y * 2.0f - 1.0f };
    const glm::vec4 view{ ndc.x / eye.projection[0][0] * away, ndc.y / eye.projection[1][1] * away, -away, 1.0f };
    return glm::vec3(glm::inverse(eye.view) * view);
}

void stage5()
{
    const float     reach = 60.0f;
    const Eye       last  = eyeAt({ 1.0f, 1.7f, 5.2f }, 1.5f, 0.06f);
    const glm::vec4 lens{ last.projection[0][0], last.projection[1][1], reach, 0.0f };

    std::mt19937                          random(60);
    std::uniform_real_distribution<float> any(0.0f, 1.0f);
    int                                   outside = 0;
    for (int i = 0; i < 2000; ++i)
    {
        const glm::vec3 cell{ std::floor(any(random) * FOG_CELLS_X), std::floor(any(random) * FOG_CELLS_Y),
                              std::floor(any(random) * FOG_SLICES) };
        const glm::vec3 own = (cell + 0.5f) / glm::vec3(FOG_CELLS_X, FOG_CELLS_Y, FOG_SLICES);

        // A camera that stood still finds every cell where it was.
        const glm::vec3 still = fogLastPlace(last.view, lens, middleOf(last, cell, reach));
        check(glm::length(still - own) < 2e-3f, "standing still, a cell was where it is");

        // One step ahead and a little to the side. Go there and back: the place the function names, turned into a point of the
        // world with last frame's camera, must be the point it was asked about.
        const Eye       now   = eyeAt({ 1.7f, 1.7f, 5.1f }, 1.45f, 0.02f);
        const glm::vec3 point = middleOf(now, cell, reach);
#if FOG_TEST_CONTROL == 3
        const glm::vec3 place = fogLastPlace(now.view, lens, point);
#else
        const glm::vec3 place = fogLastPlace(last.view, lens, point);
#endif
        if (glm::any(glm::lessThan(place, glm::vec3(0.0f))) || glm::any(glm::greaterThan(place, glm::vec3(1.0f)))) { ++outside; continue; }
        const glm::vec3 lastCell = place * glm::vec3(FOG_CELLS_X, FOG_CELLS_Y, FOG_SLICES) - 0.5f;
        const glm::vec3 again    = middleOf(last, lastCell, reach);
        check(glm::length(again - point) < 0.02f + 0.002f * glm::length(point - last.position), "a cell's place last frame is the same piece of air");
    }
    check(outside > 20 && outside < 1000, "some cells at the edge were not in last frame's block, and most were");
    const glm::vec3 behind = fogLastPlace(last.view, lens, last.position - glm::vec3(5.0f, 0.0f, 0.0f));
    check(behind.z < 0.0f, "a point behind last frame's camera was nowhere in its block");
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
#if PF_TEST_STAGE >= 5
    stage5();
#endif
    if (g_failures != 0)
    {
        std::cout << g_failures << " of " << g_checks << " checks failed, stage " << PF_TEST_STAGE << ".\n";
        return 1;
    }
    std::cout << "PASS: fog, stage " << PF_TEST_STAGE << " (" << g_checks << " checks)\n";
    return 0;
}
