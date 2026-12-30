///========================================================
/// @author Gary Yang
/// @brief Chapter 54's particle effect on the CPU: the shapes, the clock and its bursts, the curves, the prewarm's arithmetic
/// @copyright (C) Gary 2026
///========================================================
// The shapes are EmitterShapes.h's, the same text the emit pass compiles; the clock is EmissionSchedule's. The checks are the contract the chapter states, one group at a time:
//   shapes   a disc holds 25 % of its points within half its radius and a ball 12.5 %, nothing leaves the shape, a sphere's
//            points sit on its skin, a box's inside its half-extent; the outward direction is a unit vector, falls back to the
//            cone at the centre, and is Chapter 21's randomInCone with a half-angle of pi, in distribution and point by point
//   clock    with no bursts the schedule is Chapter 21's floor-and-carry bit for bit; a burst fires in the one step that
//            contains it (steps own (start, end], the first after Play owns [0, end]), once per wrap, never negative
//   curves   Evaluate at the ends, between keys and at a repeated life (the later key wins); Validate refuses what cannot be
//            baked; the bake's end texels are colour x glow and size, bit for bit as half floats; an sRGB key is linearized once;
//            particleRampU(particleRampLife(i)) is texel i's centre; a two-key colour ramp is Chapter 21's straight mix
//   prewarm  K = ceil(T x 60) steps of T / K, and the pool the prewarm leaves is rate x E[min(L, T)], checked against a
//            birth-and-death simulation that draws lifetimes from the emit pass's formula
// The recording side (push words, prewarm's command stream, the ramp copy) is MirrorBatchTests'. No device is created.
#include <glm/glm.hpp>

#include "Particles/EmitterShapes.h"
#include "PillowFort/Demos/Particles/EmissionSchedule.h"
#include "PillowFort/Demos/Particles/ParticleCurves.h"
#include "PillowFort/Scene/ColorSpace.h"

#include <glm/gtc/packing.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

using namespace pf::demos::particles;

namespace {

int g_failures = 0;
int g_checks   = 0;

void check(bool condition, const char* name)
{
    ++g_checks;
    std::cout << (condition ? "PASS: " : "FAIL: ") << name << '\n';
    if (!condition) { ++g_failures; }
}

void note(const char* format, double a = 0.0, double b = 0.0, double c = 0.0, double d = 0.0)
{
    char line[256];
    std::snprintf(line, sizeof(line), format, a, b, c, d);
    std::cout << "      " << line << '\n';
}

// A fixed generator: the same numbers on every machine. next() is in [0, 1).
struct Random
{
    std::mt19937 engine;
    explicit Random(uint32_t seed) : engine(seed) {}
    float next() { return static_cast<float>(engine() >> 8) * (1.0f / 16777216.0f); }
};

// ------------------------------------------------------------------------------------------------
// Shapes
// ------------------------------------------------------------------------------------------------
// Chapter 21's randomInCone (ParticleEmit.comp.glsl), with the two random numbers passed in.
glm::vec3 chapter21RandomInCone(float u1, float u2, float halfAngle)
{
    const float cosTheta = glm::mix(1.0f, std::cos(halfAngle), u1);
    const float sinTheta = std::sqrt(std::max(0.0f, 1.0f - cosTheta * cosTheta));
    const float phi      = u2 * 6.28318530718f;
    return glm::vec3(sinTheta * std::cos(phi), cosTheta, sinTheta * std::sin(phi));
}

struct ShapeStats
{
    double insideHalf = 0.0;   // fraction within size / 2 of the centre
    double maxRadius  = 0.0;   // in units of size
    double minRadius  = 1e30;  // in units of size
    double maxAbsY    = 0.0;
    bool   finite     = true;
};

ShapeStats sample(uint32_t kind, float size, int count, uint32_t seed)
{
    Random rng(seed);
    ShapeStats stats;
    int inside = 0;
    for (int i = 0; i < count; ++i)
    {
        const float u0 = rng.next(), u1 = rng.next(), u2 = rng.next();
        const glm::vec3 p = emitterShapeOffset(kind, size, u0, u1, u2);
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) { stats.finite = false; }
        const double length = glm::length(p) / size;
        stats.maxRadius = std::max(stats.maxRadius, length);
        stats.minRadius = std::min(stats.minRadius, length);
        stats.maxAbsY   = std::max(stats.maxAbsY, static_cast<double>(std::abs(p.y)));
        if (glm::length(p) <= size * 0.5f) { ++inside; }
    }
    stats.insideHalf = static_cast<double>(inside) / count;
    return stats;
}

void checkShapes()
{
    constexpr int   N = 200000;
    constexpr float R = 2.0f;

    const ShapeStats disc = sample(EMITTER_SHAPE_DISC, R, N, 11);
    note("disc: %.4f within R/2 (area says 0.25), max radius %.6f R", disc.insideHalf, disc.maxRadius);
    check(std::abs(disc.insideHalf - 0.25) <= 0.01, "disc: 25 % +- 1 % of the points lie within R/2 (area grows as r squared)");
    check(disc.maxRadius <= 1.0 + 1e-5, "disc: no point is outside R");
    check(disc.maxAbsY == 0.0, "disc: every point is in the XZ plane (y is exactly 0)");

    const ShapeStats ball = sample(EMITTER_SHAPE_BALL, R, N, 12);
    note("ball: %.4f within R/2 (volume says 0.125), max radius %.6f R", ball.insideHalf, ball.maxRadius);
    check(std::abs(ball.insideHalf - 0.125) <= 0.01, "ball: 12.5 % +- 1 % of the points lie within R/2 (volume grows as r cubed)");
    check(ball.maxRadius <= 1.0 + 1e-5, "ball: no point is outside R");

    const ShapeStats sphere = sample(EMITTER_SHAPE_SPHERE, R, N, 13);
    check(sphere.minRadius >= 1.0 - 1e-4 && sphere.maxRadius <= 1.0 + 1e-4, "sphere: every point is at radius R");

    // A box: the size is its half-extent on every axis.
    {
        Random rng(14);
        double maxAbs = 0.0, sum[3] = {}, centreCube = 0.0;
        bool inside = true;
        for (int i = 0; i < N; ++i)
        {
            const float u0 = rng.next(), u1 = rng.next(), u2 = rng.next();
            const glm::vec3 p = emitterShapeOffset(EMITTER_SHAPE_BOX, R, u0, u1, u2);
            for (int axis = 0; axis < 3; ++axis)
            {
                if (std::abs(p[axis]) > R) { inside = false; }
                maxAbs = std::max(maxAbs, static_cast<double>(std::abs(p[axis])));
                sum[axis] += p[axis];
            }
            if (std::abs(p.x) < R * 0.5f && std::abs(p.y) < R * 0.5f && std::abs(p.z) < R * 0.5f) { centreCube += 1.0; }
        }
        check(inside, "box: every coordinate is within the half-extent");
        check(maxAbs > 0.99 * R, "box: the points reach the faces (the half-extent is used in full, not half of it)");
        check(std::abs(sum[0]) / N < 0.01 * R && std::abs(sum[1]) / N < 0.01 * R && std::abs(sum[2]) / N < 0.01 * R,
              "box: centred on the emitter on every axis");
        check(std::abs(centreCube / N - 0.125) <= 0.01, "box: 12.5 % of the points lie in the inner half-size cube (uniform in volume)");
    }

    // The point and a kind this header does not know add no offset.
    check(emitterShapeOffset(EMITTER_SHAPE_POINT, R, 0.3f, 0.6f, 0.9f) == glm::vec3(0.0f), "point: no offset");
    check(emitterShapeOffset(9u, R, 0.3f, 0.6f, 0.9f) == glm::vec3(0.0f), "an unknown kind: no offset");
    check(disc.finite && ball.finite && sphere.finite, "every shape gives finite points");

    // Corner cases of the generator: u = 0 and u close to 1.
    {
        const glm::vec3 a = emitterShapeOffset(EMITTER_SHAPE_DISC, R, 0.0f, 0.0f, 0.0f);
        const glm::vec3 b = emitterShapeOffset(EMITTER_SHAPE_BALL, R, 0.0f, 0.0f, 0.0f);
        const float     top = 1.0f - 1.0f / 16777216.0f;
        const glm::vec3 c = emitterShapeOffset(EMITTER_SHAPE_DISC, R, top, top, top);
        const glm::vec3 d = emitterShapeOffset(EMITTER_SHAPE_BALL, R, top, top, top);
        check(glm::length(a) == 0.0f && glm::length(b) == 0.0f, "disc and ball: u0 = 0 is the centre");
        check(glm::length(c) <= R * (1.0f + 1e-5f) && glm::length(d) <= R * (1.0f + 1e-5f), "disc and ball: u0 just below 1 stays inside R");
    }
}

void checkDirections()
{
    constexpr int N = 200000;
    const glm::vec3 cone = glm::normalize(glm::vec3(0.3f, 0.9f, -0.2f));
    const uint32_t  outward = EMITTER_SHAPE_LAUNCH_OUTWARD;

    // Unit, finite, away from the centre.
    {
        Random rng(21);
        bool unit = true, away = true;
        for (int i = 0; i < N; ++i)
        {
            const uint32_t kind = 1u + static_cast<uint32_t>(rng.next() * 4.0f);
            const glm::vec3 offset = emitterShapeOffset(kind, 1.5f, rng.next(), rng.next(), rng.next());
            if (glm::dot(offset, offset) <= 1.0e-12f) { continue; }
            const glm::vec3 d = emitterLaunchDirection(kind | outward, offset, cone);
            const bool finite = std::isfinite(d.x) && std::isfinite(d.y) && std::isfinite(d.z);
            if (!finite || std::abs(glm::length(d) - 1.0f) > 1e-5f) { unit = false; }
            if (finite && glm::dot(d, glm::normalize(offset)) < 1.0f - 1e-5f) { away = false; }
        }
        check(unit, "outward direction: finite and unit length for every sampled offset");
        check(away, "outward direction: parallel to the offset from the centre");
    }

    // Without the bit the cone decides, whatever the offset.
    {
        Random rng(22);
        bool allCone = true;
        for (int i = 0; i < 1000; ++i)
        {
            const glm::vec3 offset = emitterShapeOffset(EMITTER_SHAPE_BALL, 1.0f, rng.next(), rng.next(), rng.next());
            if (emitterLaunchDirection(EMITTER_SHAPE_BALL, offset, cone) != cone) { allCone = false; }
        }
        check(allCone, "outward bit clear: the launch direction is the cone's, whatever the offset");
    }

    // The exact centre, and inside the micrometre where "away" is not reliable.
    check(emitterLaunchDirection(EMITTER_SHAPE_BALL | outward, glm::vec3(0.0f), cone) == cone,
          "outward at the exact centre: falls back to the cone direction");
    check(emitterLaunchDirection(EMITTER_SHAPE_BALL | outward, glm::vec3(5.0e-7f, 0.0f, 0.0f), cone) == cone,
          "outward within a micrometre of the centre: falls back to the cone direction");
    {
        const glm::vec3 d = emitterLaunchDirection(EMITTER_SHAPE_BALL | outward, glm::vec3(0.0f, 0.0f, 2.0e-5f), cone);
        check(std::abs(d.z - 1.0f) < 1e-6f && std::abs(d.x) < 1e-6f, "outward just beyond a micrometre: away from the centre");
    }

    // Chapter 21's randomInCone at a half-angle of pi is the whole sphere, uniform in y.
    {
        const float pi = 3.14159274f;
        Random rng(23);
        std::array<int, 10> binsShape{}, binsCone{};
        double sum[3] = {};
        double worst = 0.0;
        for (int i = 0; i < N; ++i)
        {
            const float u1 = rng.next(), u2 = rng.next();
            const glm::vec3 a = emitterRandomDirection(u1, u2);
            const glm::vec3 b = chapter21RandomInCone(u1, u2, pi);
            worst = std::max(worst, static_cast<double>(glm::length(a - b)));
            ++binsShape[static_cast<size_t>(std::min(9, static_cast<int>((a.y + 1.0f) * 5.0f)))];
            ++binsCone[static_cast<size_t>(std::min(9, static_cast<int>((b.y + 1.0f) * 5.0f)))];
            sum[0] += a.x; sum[1] += a.y; sum[2] += a.z;
        }
        bool uniform = true, same = true;
        for (size_t bin = 0; bin < binsShape.size(); ++bin)
        {
            const double s = static_cast<double>(binsShape[bin]) / N, c = static_cast<double>(binsCone[bin]) / N;
            if (std::abs(s - 0.1) > 0.005) { uniform = false; }
            if (std::abs(s - c) > 0.005) { same = false; }
        }
        note("mean y %.5f, worst point difference from randomInCone(pi) %.2e", sum[1] / N, worst);
        check(std::abs(sum[1] / N) < 0.01 && std::abs(sum[0] / N) < 0.01 && std::abs(sum[2] / N) < 0.01, "random direction: the mean is the origin (mean y about 0)");
        check(uniform, "random direction: y is uniform (each tenth of [-1, 1] holds 10 % +- 0.5 %)");
        check(same, "random direction: the same y histogram as Chapter 21's randomInCone at pi");
        check(worst < 2e-3, "random direction: the same point as Chapter 21's randomInCone at pi for the same two numbers");
    }
}

// ------------------------------------------------------------------------------------------------
// The clock
// ------------------------------------------------------------------------------------------------
// Runs `steps` steps of `dt` and returns the births each gave.
std::vector<double> run(EmissionSchedule& schedule, const EmissionSettings& settings, double rate, double dt, int steps,
                        double& carry)
{
    std::vector<double> births;
    for (int i = 0; i < steps; ++i) { births.push_back(schedule.Advance(settings, rate, dt, carry)); }
    return births;
}

bool bitsEqual(double a, double b) { return std::bit_cast<uint64_t>(a) == std::bit_cast<uint64_t>(b); }

void checkChapter21Sequence()
{
    // Chapter 21's expression, from docs/Tutorial/21-GPU-Particles.md (RecordCompute):
    //   wanted = rate * dt + carry;  whole = floor(wanted);  carry = wanted - whole;
    Random rng(31);
    EmissionSchedule schedule;
    EmissionSettings settings;   // looping, no bursts
    double carryOracle = 0.0, carry = 0.0;
    bool same = true;
    int  mismatches = 0;
    for (int i = 0; i < 300000; ++i)
    {
        const float r  = rng.next();
        const float dt = r < 0.05f ? 0.0f : (r < 0.1f ? rng.next() * 0.5f : rng.next() * 0.04f);
        const float rate = r < 0.3f ? 4000.0f : (r < 0.4f ? 0.0f : rng.next() * 20000.0f);
        const double wanted = static_cast<double>(rate) * static_cast<double>(dt) + carryOracle;
        const double whole  = std::floor(wanted);
        carryOracle         = wanted - whole;
        const double got    = schedule.Advance(settings, static_cast<double>(rate), static_cast<double>(dt), carry);
        if (!bitsEqual(got, whole) || !bitsEqual(carry, carryOracle)) { same = false; ++mismatches; }
    }
    if (!same) { note("%.0f steps differ from Chapter 21's floor-and-carry", static_cast<double>(mismatches)); }
    check(same, "no bursts: births and carry equal Chapter 21's floor-and-carry bit for bit over 300000 random steps");

    // The average that expression exists for: 4000 per second at 60 Hz is 66.67 a step.
    EmissionSchedule steady;
    double c = 0.0, total = 0.0;
    for (int i = 0; i < 6000; ++i) { total += steady.Advance(settings, 4000.0, static_cast<double>(1.0f / 60.0f), c); }
    check(std::abs(total + c - 400000.0) < 1.0, "no bursts: 4000 per second at 60 Hz for 100 s births 400000 in all, the fractions carried");
}

void checkBursts()
{
    EmissionSettings settings;
    settings.duration = 1.0f;
    settings.looping  = true;

    // A burst at 0.51 s on a 1 s loop, steps of a quarter second: the steps containing 0.51, 1.51, 2.51.
    {
        settings.bursts = {};
        settings.bursts[0] = { 0.51f, 100 };
        EmissionSchedule schedule;
        double carry = 0.0;
        const std::vector<double> births = run(schedule, settings, 0.0, 0.25, 12, carry);
        std::vector<double> expected(12, 0.0);
        expected[2] = expected[6] = expected[10] = 100.0;
        check(births == expected, "burst at 0.51 s, loop 1 s, steps of 0.25 s: fires on the steps containing 0.51, 1.51 and 2.51 and no other");
        check(schedule.BurstsFired() == 3, "burst at 0.51 s: BurstsFired counts the three");
    }

    // On a step boundary: once, in the step it ends.
    {
        settings.bursts = {};
        settings.bursts[0] = { 0.5f, 7 };
        EmissionSchedule schedule;
        double carry = 0.0;
        const std::vector<double> births = run(schedule, settings, 0.0, 0.25, 8, carry);
        std::vector<double> expected(8, 0.0);
        expected[1] = expected[5] = 7.0;
        check(births == expected, "burst on a step boundary (0.5 s, steps of 0.25 s): fires once per loop, in the step it ends");
    }

    // A step across several wraps fires every crossing.
    {
        settings.bursts = {};
        settings.bursts[0] = { 0.3f, 10 };
        EmissionSchedule schedule;
        double carry = 0.0;
        const double first = schedule.Advance(settings, 0.0, 3.5, carry);   // [0, 3.5]: 0.3, 1.3, 2.3, 3.3
        check(first == 40.0, "one step of 3.5 s from Play on a 1 s loop: four crossings of a burst at 0.3 s");
        const double second = schedule.Advance(settings, 0.0, 3.0, carry);  // (3.5, 6.5]: 4.3, 5.3, 6.3
        check(second == 30.0, "a later step of 3 s: every crossing in (3.5, 6.5] fires");
        EmissionSchedule other;
        other.Advance(settings, 0.0, 0.1, carry);
        const double mid = other.Advance(settings, 0.0, 3.5, carry);   // (0.1, 3.6]: 0.3, 1.3, 2.3, 3.3
        check(mid == 40.0, "a step of 3.5 s from 0.1 s: four crossings");
    }

    // A burst at 0 fires on Play's first step, and again on every loop and on every Play.
    {
        settings.bursts = {};
        settings.bursts[0] = { 0.0f, 5 };
        EmissionSchedule schedule;
        double carry = 0.0;
        std::vector<double> births = run(schedule, settings, 0.0, 0.25, 8, carry);
        std::vector<double> expected(8, 0.0);
        expected[0] = expected[3] = 5.0;   // at 0, then at 1.0 (the step ending there)... and 2.0 below
        expected[7] = 5.0;
        check(births == expected, "burst at 0: fires on the first step, then at each loop's end step");
        schedule.Play();
        check(schedule.Advance(settings, 0.0, 0.25, carry) == 5.0, "burst at 0: Play restarts the clock and the first step fires it again");
        EmissionSchedule zero;
        check(zero.Advance(settings, 0.0, 0.0, carry) == 0.0 && zero.Advance(settings, 0.0, 0.25, carry) == 5.0,
              "burst at 0: a first step of no time fires nothing and does not use up the start");
    }

    // A burst at exactly the duration fires (looping and not).
    {
        settings.bursts = {};
        settings.bursts[0] = { 1.0f, 3 };
        EmissionSchedule schedule;
        double carry = 0.0;
        std::vector<double> births = run(schedule, settings, 0.0, 0.25, 8, carry);
        std::vector<double> expected(8, 0.0);
        expected[3] = expected[7] = 3.0;
        check(births == expected, "burst at exactly the duration (looping): fires in the step that ends on it, every loop");

        settings.looping = false;
        EmissionSchedule once;
        births = run(once, settings, 0.0, 0.25, 8, carry);
        expected.assign(8, 0.0);
        expected[3] = 3.0;
        check(births == expected, "burst at exactly the duration (not looping): fires once, then the effect is over");
        settings.looping = true;
    }

    // A burst past the duration never fires.
    {
        settings.bursts = {};
        settings.bursts[0] = { 1.5f, 9 };
        EmissionSchedule schedule;
        double carry = 0.0;
        const std::vector<double> births = run(schedule, settings, 0.0, 0.25, 12, carry);
        check(std::all_of(births.begin(), births.end(), [](double b) { return b == 0.0; }), "a burst later than the duration never fires");
    }
}

void checkNonLooping()
{
    EmissionSettings settings;
    settings.duration = 1.0f;
    settings.looping  = false;
    EmissionSchedule schedule;
    double carry = 0.0, total = 0.0;
    std::vector<double> births;
    for (int i = 0; i < 8; ++i) { births.push_back(schedule.Advance(settings, 100.0, 0.25, carry)); total += births.back(); }
    check(total == 100.0 && births[3] == 25.0 && births[4] == 0.0 && births[7] == 0.0,
          "not looping: 100 per second for a 1 s effect births exactly 100, then none");
    check(schedule.IsFinished() && !schedule.IsPlaying() && schedule.Time(settings) == 1.0, "not looping: finished at the duration, the clock stays on it");

    // A step that overshoots the end gets only the time inside the effect.
    EmissionSchedule over;
    double c = 0.0, sum = 0.0;
    for (int i = 0; i < 5; ++i) { sum += over.Advance(settings, 100.0, 0.4, c); }
    check(std::abs(sum + c - 100.0) < 1e-9, "not looping: steps of 0.4 s birth the rate's worth of exactly 1 s, the overshoot is not paid for");

    // Stop: no more births, the carry kept.
    EmissionSettings loop;
    EmissionSchedule stopped;
    double d = 0.0;
    stopped.Advance(loop, 70.0, 0.01, d);
    const double carryBefore = d;
    stopped.Stop();
    const double after = stopped.Advance(loop, 70.0, 0.5, d);
    check(after == 0.0 && !stopped.IsPlaying() && d == carryBefore, "Stop: no births from a stopped clock, and the carry is left as it was");
    stopped.Play();
    check(stopped.IsPlaying() && stopped.Advance(loop, 70.0, 0.5, d) >= 34.0, "Play after Stop: births resume");
}

void checkUntickLoopingAndCarry()
{
    // The named case: unticking Looping after the clock has run past the duration.
    {
        EmissionSettings settings;
        settings.duration = 1.0f;
        settings.bursts[0] = { 0.5f, 20 };
        settings.bursts[1] = { 1.0f, 30 };
        EmissionSchedule schedule;
        double carry = 0.0;
        for (int i = 0; i < 11; ++i) { schedule.Advance(settings, 0.0, 0.25, carry); }   // 2.75 s into a looping effect
        settings.looping = false;
        bool nonNegative = true, finite = true;
        for (int i = 0; i < 6; ++i)
        {
            const double births = schedule.Advance(settings, 0.0, 0.25, carry);
            if (births < 0.0) { nonNegative = false; }
            if (!std::isfinite(births)) { finite = false; }
        }
        check(nonNegative && finite, "unticking Looping after several loops: no step gives negative or non-finite births");
        check(schedule.IsFinished(), "unticking Looping past the duration: the effect is finished");
    }

    // Fuzz: random steps, bursts, toggles, Play and Stop. No negative births, the carry in [0, 1), bursts never in the carry.
    bool nonNegative = true, carryRange = true, finite = true;
    const std::array<double, 5> steps{ 0.0, 0.016, 0.1, 0.7, 2.5 };
    for (uint32_t seed = 1; seed <= 300; ++seed)
    {
        Random rng(seed);
        EmissionSettings settings;
        settings.duration = rng.next() < 0.5f ? 1.0f : (rng.next() < 0.5f ? 0.3f : 2.5f);
        settings.looping  = rng.next() < 0.5f;
        for (int b = 0; b < EmissionSettings::MAX_BURSTS; ++b)
        {
            settings.bursts[static_cast<size_t>(b)] = { rng.next() * 3.0f, rng.next() < 0.7f ? static_cast<int>(rng.next() * 50.0f) : 0 };
        }
        EmissionSchedule schedule;
        double carry = 0.0;
        for (int step = 0; step < 400; ++step)
        {
            const float r = rng.next();
            if (r < 0.1f) { settings.looping = !settings.looping; }
            else if (r < 0.12f) { schedule.Play(); }
            else if (r < 0.14f) { schedule.Stop(); }
            const double rate = rng.next() < 0.5f ? 0.0 : static_cast<double>(rng.next()) * 5000.0;
            const double dt   = steps[static_cast<size_t>(rng.next() * 5.0f)];
            const double births = schedule.Advance(settings, rate, dt, carry);
            if (!std::isfinite(births)) { finite = false; }
            if (births < 0.0) { nonNegative = false; }
            if (!(carry >= 0.0 && carry < 1.0)) { carryRange = false; }
        }
    }
    check(nonNegative, "fuzz (300 runs, toggling Looping, Play and Stop at random): births are never negative");
    check(finite, "fuzz: births are always finite");
    check(carryRange, "fuzz: the carry stays in [0, 1)");

    // Bursts never enter the carry: two clocks on the same steps, one with bursts, share every carry bit.
    {
        Random rng(77);
        EmissionSettings withBursts, without;
        withBursts.bursts[0] = { 0.2f, 40 };
        withBursts.bursts[1] = { 0.9f, 3 };
        EmissionSchedule a, b;
        double carryA = 0.0, carryB = 0.0;
        bool sameCarry = true, extraWhole = true;
        double bursts = 0.0;
        for (int i = 0; i < 20000; ++i)
        {
            const double dt   = static_cast<double>(rng.next() * 0.05f);
            const double rate = static_cast<double>(rng.next()) * 8000.0;
            const double x    = a.Advance(withBursts, rate, dt, carryA);
            const double y    = b.Advance(without, rate, dt, carryB);
            if (!bitsEqual(carryA, carryB)) { sameCarry = false; }
            if (x < y || std::floor(x - y) != x - y) { extraWhole = false; }
            bursts += x - y;
        }
        check(sameCarry, "bursts do not enter the carry: with and without bursts the carry is the same bit for bit");
        check(extraWhole, "bursts add whole particles, never a fraction, and never take any away");
        check(bursts > 0.0, "the carry comparison did include bursts that fired");
    }
}

// ------------------------------------------------------------------------------------------------
// The prewarm's arithmetic
// ------------------------------------------------------------------------------------------------
// ParticlesDemo::RecordCompute: K = ceil(T x 60) steps of T / K seconds, then the frame's own step.
int prewarmStepCount(float seconds) { return static_cast<int>(std::ceil(seconds * 60.0f)); }

// E[min(L, T)] for L uniform on [a, b]: the area under "still alive" from 0 to T.
double expectedMin(double T, double a, double b)
{
    if (T <= a) { return T; }
    if (T >= b) { return 0.5 * (a + b); }
    return a + ((b - a) * (b - a) - (b - T) * (b - T)) / (2.0 * (b - a));
}

void checkPrewarm()
{
    struct Row { float T; int K; };
    for (const Row row : { Row{ 0.0f, 0 }, Row{ 1.0f, 60 }, Row{ 3.0f, 180 }, Row{ 4.0f, 240 } })
    {
        const int K = prewarmStepCount(row.T);
        const float step = K > 0 ? row.T / static_cast<float>(K) : 0.0f;
        char name[160];
        std::snprintf(name, sizeof(name), "prewarm T = %.0f s: K = %d steps of T/K, which add up to T", static_cast<double>(row.T), row.K);
        check(K == row.K && std::abs(static_cast<double>(step) * K - row.T) <= 1e-5 * std::max(1.0, static_cast<double>(row.T))
                  && (K == 0 || std::abs(static_cast<double>(step) - 1.0 / 60.0) < 1e-6), name);
    }
    check(prewarmStepCount(0.001f) == 1 && prewarmStepCount(4.0f) <= 240, "prewarm: any T > 0 is at least one step, and the slider's 4 s is at most 240");

    // Rate 4000, life 3 +- 30 %: the pool the prewarm builds against the area under the alive line.
    const double rate = 4000.0, lifetime = 3.0, variation = 0.3;
    const double a = lifetime * (1.0 - variation), b = lifetime * (1.0 + variation);
    for (const float T : { 3.0f, 4.0f })
    {
        const int   K  = prewarmStepCount(T);
        const float dt = T / static_cast<float>(K);
        const double predicted = rate * expectedMin(T, a, b);

        double aliveSum = 0.0, expectedSum = 0.0;
        constexpr int RUNS = 20;
        for (int run = 0; run < RUNS; ++run)
        {
            Random rng(1000 + static_cast<uint32_t>(run));
            EmissionSchedule schedule;
            EmissionSettings settings;   // looping, no bursts
            double carry = 0.0;
            uint64_t alive = 0;
            for (int j = 0; j < K; ++j)
            {
                const double births = schedule.Advance(settings, rate, static_cast<double>(dt), carry);
                const double age = static_cast<double>(K - j) * static_cast<double>(dt);   // born in step j, simulated in steps j..K-1
                for (uint64_t n = 0; n < static_cast<uint64_t>(births); ++n)
                {
                    const double life = lifetime * (1.0 + variation * (static_cast<double>(rng.next()) * 2.0 - 1.0));
                    if (age < life) { ++alive; }
                }
                // The same step, in expectation: P(L > age) for L uniform on [a, b].
                const double p = age <= a ? 1.0 : (age >= b ? 0.0 : (b - age) / (b - a));
                expectedSum += births * p;
            }
            aliveSum += static_cast<double>(alive);
        }
        const double simulated = aliveSum / RUNS;
        expectedSum /= RUNS;
        note("T = %.0f s: predicted %.1f, simulated mean %.1f, step-wise expectation %.1f", static_cast<double>(T), predicted, simulated, expectedSum);
        char name[200];
        std::snprintf(name, sizeof(name), "prewarm T = %.0f s: rate x E[min(L, T)] is within 1 %% of a birth-and-death simulation", static_cast<double>(T));
        check(std::abs(simulated - predicted) <= 0.01 * predicted, name);
        std::snprintf(name, sizeof(name), "prewarm T = %.0f s: the area under the alive line is within 1 %% of the step-wise sum", static_cast<double>(T));
        check(std::abs(expectedSum - predicted) <= 0.01 * predicted, name);
    }
    check(std::abs(rate * expectedMin(4.0, a, b) - 12000.0) < 1e-6, "prewarm: at T >= the longest life the pool is rate x mean life (12000 at the defaults)");
    check(std::abs(rate * expectedMin(3.0, a, b) - 11100.0) < 0.5, "prewarm: at T = 3 s the area under the alive line is 11100 particles at the defaults");
}

// ------------------------------------------------------------------------------------------------
// The curves and the ramp they bake to
// ------------------------------------------------------------------------------------------------
double srgbToLinearDouble(double c) { return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4); }

uint16_t half(float value) { return glm::packHalf1x16(value); }
float    unhalf(uint16_t bits) { return glm::unpackHalf1x16(bits); }

void checkCurves()
{
    // Evaluate: the first key's value before it, the last key's after, a straight line between.
    const ParticleCurve line = { { 0.0f, 1.0f }, { 0.5f, 3.0f }, { 1.0f, 5.0f } };
    check(Evaluate(line, 0.0f) == 1.0f && Evaluate(line, 1.0f) == 5.0f, "Evaluate: life 0 and life 1 give the end keys' values exactly");
    check(Evaluate(line, 0.25f) == 2.0f && Evaluate(line, 0.75f) == 4.0f, "Evaluate: between two keys it is the straight line (0.25 -> 2, 0.75 -> 4)");
    check(Evaluate(line, -1.0f) == 1.0f && Evaluate(line, 2.0f) == 5.0f, "Evaluate: before the first key and after the last, the end keys' values");
    const ParticleCurve step = { { 0.0f, 0.0f }, { 0.5f, 1.0f }, { 0.5f, 4.0f }, { 1.0f, 4.0f } };
    check(Evaluate(step, 0.5f) == 4.0f && Evaluate(step, 0.75f) == 4.0f, "Evaluate: at a repeated life the later key wins (a hard step)");
    check(Evaluate(step, 0.25f) == 0.5f, "Evaluate: just before a repeated life the line still heads for the earlier key");
    {
        ParticleLook hardStep;
        hardStep.glow = step;
        check(Validate(hardStep).empty(), "Validate: a repeated life (a hard step) is valid");
    }

    // Validate.
    const float nan = std::numeric_limits<float>::quiet_NaN();
    check(Validate(ParticleLook{}).empty(), "Validate: the default look is valid");
    {
        ParticleLook edge;
        edge.size  = { { 0.0f, 0.0f }, { 1.0f, MAX_PARTICLE_SIZE } };
        edge.glow  = { { 0.0f, 0.0f }, { 1.0f, MAX_PARTICLE_GLOW } };
        edge.color = { { 0.0f, glm::vec3(0.0f) }, { 1.0f, glm::vec3(1.0f) } };
        check(Validate(edge).empty(), "Validate: values exactly at the bounds are valid");
    }
    const auto rejects = [](const auto& edit, const char* name) {
        ParticleLook look;
        edit(look);
        check(!Validate(look).empty(), name);
    };
    rejects([](ParticleLook& look) { look.glow = { { 0.0f, 1.0f }, { 0.8f, 1.0f }, { 0.4f, 1.0f } }; }, "Validate: unsorted keys are rejected");
    rejects([](ParticleLook& look) { look.size = { { 0.0f, 0.1f }, { 1.5f, 0.1f } }; }, "Validate: a life above 1 is rejected");
    rejects([](ParticleLook& look) { look.size = { { -0.1f, 0.1f }, { 1.0f, 0.1f } }; }, "Validate: a life below 0 is rejected");
    rejects([](ParticleLook& look) { look.glow.count = MAX_LOOK_KEYS + 1; }, "Validate: more than 8 keys is rejected");
    rejects([](ParticleLook& look) { look.glow.count = 0; }, "Validate: a curve with no keys is rejected");
    rejects([nan](ParticleLook& look) { look.glow = { { 0.0f, nan }, { 1.0f, 1.0f } }; }, "Validate: a NaN value is rejected");
    rejects([nan](ParticleLook& look) { look.glow = { { nan, 1.0f }, { 1.0f, 1.0f } }; }, "Validate: a NaN life is rejected");
    rejects([nan](ParticleLook& look) { look.color = { { 0.0f, glm::vec3(nan) }, { 1.0f, glm::vec3(1.0f) } }; }, "Validate: a NaN color is rejected");
    rejects([](ParticleLook& look) { look.size = { { 0.0f, 0.1f }, { 1.0f, MAX_PARTICLE_SIZE * 1.01f } }; }, "Validate: a size over its bound is rejected");
    rejects([](ParticleLook& look) { look.glow = { { 0.0f, 1.0f }, { 1.0f, MAX_PARTICLE_GLOW * 1.01f } }; }, "Validate: a glow over its bound is rejected");
    rejects([](ParticleLook& look) { look.glow = { { 0.0f, -0.5f }, { 1.0f, 1.0f } }; }, "Validate: a negative glow is rejected");
    rejects([](ParticleLook& look) { look.color = { { 0.0f, glm::vec3(1.2f, 0.0f, 0.0f) }, { 1.0f, glm::vec3(1.0f) } }; }, "Validate: a color channel over 1 is rejected");

    // The bake's end texels: colour x glow, then size, bit for bit as half floats.
    ParticleLook look;
    look.color = { { 0.0f, glm::vec3(0.5f, 0.25f, 1.0f) }, { 1.0f, glm::vec3(0.0f, 0.75f, 0.5f) } };
    look.glow  = { { 0.0f, 2.0f }, { 1.0f, 0.5f } };
    look.size  = { { 0.0f, 0.3f }, { 1.0f, 0.7f } };
    check(Validate(look).empty(), "the bake test's look is valid");
    const ParticleRampTable table = Bake(look);
    const auto texel = [&](int i, int channel) { return table[static_cast<size_t>(i * 4 + channel)]; };
    {
        const int       last  = PARTICLE_RAMP_WIDTH - 1;
        const glm::vec3 start = pf::scene::srgbToLinear(look.color.keys[0].color) * 2.0f;
        const glm::vec3 end   = pf::scene::srgbToLinear(look.color.keys[1].color) * 0.5f;
        check(texel(0, 0) == half(start.r) && texel(0, 1) == half(start.g) && texel(0, 2) == half(start.b) && texel(0, 3) == half(0.3f),
              "bake: texel 0 is the first key's colour x glow, then its size, bit for bit as half floats");
        check(texel(last, 0) == half(end.r) && texel(last, 1) == half(end.g) && texel(last, 2) == half(end.b) && texel(last, 3) == half(0.7f),
              "bake: the last texel is the last key's colour x glow, then its size, bit for bit as half floats");
        check(unhalf(texel(0, 2)) == 2.0f, "bake: a white channel at glow 2 is 2 in the texel: the ramp is HDR");
    }

    // An sRGB key is linearized once: grey 0.5 is 0.2140411 linear (twice would give 0.0372).
    {
        ParticleLook grey;
        grey.color = { { 0.0f, glm::vec3(0.5f) }, { 1.0f, glm::vec3(0.5f) } };
        const ParticleRampTable greyTable = Bake(grey);
        const float want = static_cast<float>(srgbToLinearDouble(0.5));
        check(std::abs(unhalf(greyTable[0]) - want) < 1.0e-4f && std::abs(unhalf(greyTable[1]) - want) < 1.0e-4f,
              "bake: an sRGB key of 0.5 reads 0.2140 in the texel (linearized once)");
    }

    // particleRampU(particleRampLife(i)) is texel i's centre, (i + 0.5) / WIDTH.
    {
        bool centres = true;
        for (int i = 0; i < PARTICLE_RAMP_WIDTH; ++i)
        {
            const float u = particleRampU(particleRampLife(i));
            if (std::abs(u * static_cast<float>(PARTICLE_RAMP_WIDTH) - (static_cast<float>(i) + 0.5f)) > 1.0e-4f) { centres = false; }
        }
        check(centres, "ramp: particleRampU(particleRampLife(i)) lands on texel i's centre for all 256 texels");
        check(particleRampLife(0) == 0.0f && particleRampLife(PARTICLE_RAMP_WIDTH - 1) == 1.0f, "ramp: texel 0 holds life 0 and the last texel life 1");
    }

    // Glow 1 and two color keys: the texels are Chapter 21's straight mix of the two linear colours.
    {
        ParticleLook mix;
        mix.color = { { 0.0f, glm::vec3(1.0f, 0.75f, 0.35f) }, { 1.0f, glm::vec3(0.9f, 0.2f, 0.05f) } };
        mix.glow  = { { 0.0f, 1.0f }, { 1.0f, 1.0f } };
        const ParticleRampTable mixTable = Bake(mix);
        double worst = 0.0;
        for (int i = 0; i < PARTICLE_RAMP_WIDTH; ++i)
        {
            const double t = static_cast<double>(i) / (PARTICLE_RAMP_WIDTH - 1);
            for (int channel = 0; channel < 3; ++channel)
            {
                const double a    = srgbToLinearDouble(mix.color.keys[0].color[channel]);
                const double b    = srgbToLinearDouble(mix.color.keys[1].color[channel]);
                const double want = a + (b - a) * t;
                const double got  = static_cast<double>(unhalf(mixTable[static_cast<size_t>(i * 4 + channel)]));
                worst = std::max(worst, std::abs(got - want) / std::max(want, 1.0e-3));
            }
        }
        note("two-key colour ramp, glow 1: worst relative error against the straight mix %.2e", worst);
        check(worst < 2.0e-3, "ramp: a two-key colour ramp with glow 1 equals Chapter 21's straight mix at all 256 texels, within half precision");
    }

    // Colour x glow between keys: a glow key (life 0.3) that the colour does not have. At every texel
    // the texel is the two straight lines' product, worked out here in double.
    {
        ParticleLook product;
        product.color = { { 0.0f, glm::vec3(1.0f, 0.5f, 0.2f) }, { 1.0f, glm::vec3(0.2f, 0.4f, 1.0f) } };
        product.glow  = { { 0.0f, 0.0f }, { 0.3f, 4.0f }, { 1.0f, 1.0f } };
        const ParticleRampTable productTable = Bake(product);
        double worst = 0.0;
        for (int i = 0; i < PARTICLE_RAMP_WIDTH; ++i)
        {
            const double t    = static_cast<double>(i) / (PARTICLE_RAMP_WIDTH - 1);
            const double glow = t < 0.3 ? 4.0 * t / 0.3 : 4.0 + (1.0 - 4.0) * (t - 0.3) / 0.7;
            for (int channel = 0; channel < 3; ++channel)
            {
                const double a    = srgbToLinearDouble(product.color.keys[0].color[channel]);
                const double b    = srgbToLinearDouble(product.color.keys[1].color[channel]);
                const double want = (a + (b - a) * t) * glow;
                const double got  = static_cast<double>(unhalf(productTable[static_cast<size_t>(i * 4 + channel)]));
                worst = std::max(worst, std::abs(got - want) / std::max(want, 1.0e-3));
            }
        }
        note("colour x glow between keys: worst relative error against the product of the two lines %.2e", worst);
        check(worst < 2.0e-3, "bake: between keys a texel is colour(life) x glow(life), at all 256 texels, within half precision");
    }
}

} // namespace

int main()
{
    checkShapes();
    checkDirections();
    checkChapter21Sequence();
    checkBursts();
    checkNonLooping();
    checkUntickLoopingAndCarry();
    checkPrewarm();
    checkCurves();
    std::cout << g_checks << " checks.\n";
    if (g_failures != 0)
    {
        std::cout << g_failures << " checks failed.\n";
        return 1;
    }
    std::cout << "PASS: particle effect: the shapes, the clock and its bursts, the prewarm arithmetic and the curves.\n";
    return 0;
}
