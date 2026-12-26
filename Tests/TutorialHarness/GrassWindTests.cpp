///========================================================
/// @author Gary Yang
/// @brief Chapter 53's grass wind response on the CPU: the name table, the spring, the fronts, the soft stop and their guards
/// @copyright (C) Gary 2026
///========================================================
// The six functions (dragBend, hash01, crestNoise, stepResponse, frontResponse, softLimit) are GrassWindSource.h's, the
// same text the generation kernel compiles. The checks are the contract the model states: the name table (its rows
// are contiguous and in order, its ranges bound what it stores, the defaults' "Log values" line is the one recorded),
// the hash against values recomputed from Random.glsl's definition, dragBend and frontResponse against known answers (frontResponse against
// a sum of RK4-integrated pushes), the spring is the closed form of its equation, a front never pops (no jump at its
// slot changes or cell borders, and no second difference of a fine sweep above what the response's curvature allows), the lean never reaches its limit, and a zero-filled parameter block gives
// numbers. springOf, gustAnswer and rippleAnswer below are hand copies of what the kernel's main does with the
// parameters (its guards, its arguments to frontResponse): main's own wiring is not covered, so a change to main's
// guards has to be made in those copies too. No device is created.
#include "Grass/GrassWindSource.h"
#include "PillowFort/VulkanGraphics/WorldWind.h"
#include "PillowFort/Demos/Grass/GrassField.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

using namespace pf::demos::grass;
using pf::vulkan_graphics::WorldWind;
using pf::vulkan_graphics::WorldWindSettings;

namespace {

int g_failures = 0;

void check(bool condition, const char* name)
{
    std::cout << (condition ? "PASS: " : "FAIL: ") << name << '\n';
    if (!condition) { ++g_failures; }
}

void note(const char* format, double a, double b = 0.0, double c = 0.0, double d = 0.0, double e = 0.0)
{
    char line[256];
    std::snprintf(line, sizeof(line), format, a, b, c, d, e);
    std::cout << "      " << line << '\n';
}

// The guards, salts and the ripples' constants are GrassWindSource.h's, the kernel's own, so a guard changed there is
// the one these checks run under.
constexpr float TWO_PI = 6.2831853f;

// ------------------------------------------------------------------------------------------------
// The kernel's main, as far as the wind: the arguments to frontResponse, derived the way main derives them.
// ------------------------------------------------------------------------------------------------
struct Spring
{
    float frontMetresPerSecond;
    float dampingRatio;
    float tipLag;
    float baseFrequency;   // 2 pi springFrequency: the spring spread's noise is the kernel's gradient noise, so a
                           // check chooses where in the spread it stands
    float spread;
};

Spring springOf(const GrassParameters& grass)
{
    Spring spring;
    spring.frontMetresPerSecond = std::max(grass.frontSpeed * grass.windSpeed, MIN_FRONT_SPEED);
    spring.dampingRatio         = std::clamp(grass.springDamping, MIN_DAMPING, MAX_DAMPING);
    spring.tipLag               = std::max(grass.tipLag, 0.0f);
    spring.baseFrequency        = TWO_PI * grass.springFrequency;
    spring.spread               = grass.springSpread;
    return spring;
}

// smoothNoise01 = 0.5 is the middle of the spread; 0 and 1 are its ends: (2 n - 1) is -1, 0, 1.
float naturalFrequencyAt(const Spring& spring, float spreadStep)
{
    return spring.baseFrequency * (1.0f + spring.spread * spreadStep);
}

vec2 gustAnswer(const GrassParameters& grass, const Spring& spring, float naturalFrequency, float alongWind, float acrossWind)
{
    return frontResponse(alongWind, acrossWind, naturalFrequency, spring.dampingRatio, spring.frontMetresPerSecond, spring.tipLag,
                         std::max(grass.gustSpacing, MIN_FRONT_METRES), grass.gustJitter,
                         std::max(grass.gustCrestLength, MIN_FRONT_METRES), grass.gustCrestBend, grass.gustOccupancy,
                         grass.gustLengthMin, std::max(grass.gustLengthMax, grass.gustLengthMin),
                         /* baseline: gusts have none */ 0.0f, grass.frontSizeFloor, GUST_SALT);
}

vec2 rippleAnswer(const GrassParameters& grass, const Spring& spring, float naturalFrequency, float alongWind, float acrossWind)
{
    return frontResponse(alongWind, acrossWind, naturalFrequency, spring.dampingRatio, spring.frontMetresPerSecond, spring.tipLag,
                         std::max(grass.rippleSpacing, MIN_FRONT_METRES), grass.rippleJitter,
                         RIPPLE_CREST_LENGTH, RIPPLE_CREST_BEND, grass.rippleOccupancy, RIPPLE_LENGTH_MIN,
                         RIPPLE_LENGTH_MAX, grass.rippleBaseline, grass.frontSizeFloor, RIPPLE_SALT);
}

// The defaults, packed as PackParameters packs them, under the coast's wind after ten seconds of drift.
GrassParameters defaultParameters()
{
    WorldWind wind;
    wind.Configure(WorldWindSettings{ .towardDegrees = -90.0f, .speed = 5.5f, .strength = 0.6f, .gustSize = 15.0f });
    for (int frame = 0; frame < 600; ++frame) { wind.Advance(1.0f / 60.0f); }
    GrassField field;
    GrassFrame frame{};
    frame.wind = wind.State();
    return field.PackParameters(GrassSettings{}, frame);
}

// ------------------------------------------------------------------------------------------------
// (a), (b): the spring against its equation
// ------------------------------------------------------------------------------------------------
// x'' + 2 zeta w0 x' + w0^2 x = w0^2 for t > 0, x = x' = 0 at 0, by classical Runge-Kutta in double.
struct Reference
{
    double dt;
    std::vector<double> samples;   // x at every `every` steps
    int every;
};

Reference integrate(double w0, double zeta, double seconds, double dt, int every)
{
    Reference out{ dt, {}, every };
    double x = 0.0, v = 0.0;
    const auto acceleration = [&](double position, double velocity) { return w0 * w0 * (1.0 - position) - 2.0 * zeta * w0 * velocity; };
    const long long steps = static_cast<long long>(std::llround(seconds / dt));
    for (long long step = 0; step <= steps; ++step)
    {
        if (step % every == 0) { out.samples.push_back(x); }
        const double k1x = v,                    k1v = acceleration(x, v);
        const double k2x = v + 0.5 * dt * k1v,   k2v = acceleration(x + 0.5 * dt * k1x, v + 0.5 * dt * k1v);
        const double k3x = v + 0.5 * dt * k2v,   k3v = acceleration(x + 0.5 * dt * k2x, v + 0.5 * dt * k2v);
        const double k4x = v + dt * k3v,         k4v = acceleration(x + dt * k3x, v + dt * k3v);
        x += dt / 6.0 * (k1x + 2.0 * k2x + 2.0 * k3x + k4x);
        v += dt / 6.0 * (k1v + 2.0 * k2v + 2.0 * k3v + k4v);
    }
    return out;
}

void checkSpringAgainstEquation()
{
    struct Case { double hertz, zeta; };
    // The default spring, the ends of the clamped damping range, and a few between; frequencies across the slider's range.
    const Case cases[] = { { 0.8, 0.2 }, { 0.8, 0.02 }, { 0.8, 0.95 }, { 0.3, 0.5 }, { 3.0, 0.1 }, { 1.5, 0.9 }, { 3.0, 0.02 } };
    double worst = 0.0;
    for (const Case& spring : cases)
    {
        const double w0 = 6.283185307179586 * spring.hertz;
        // dt = 1/(4000 f): w0 dt = 1.6e-3, so classical RK4's error (w0 dt)^5 is below 1e-13: the reference is exact here.
        const double dt = 1.0 / (4000.0 * spring.hertz);
        const int every = 20;
        const double seconds = 6.0;
        const Reference reference = integrate(w0, spring.zeta, seconds, dt, every);
        double caseWorst = 0.0;
        for (size_t index = 0; index < reference.samples.size(); ++index)
        {
            const double t = double(index) * double(every) * dt;
            const float got = stepResponse(static_cast<float>(t), static_cast<float>(w0), static_cast<float>(spring.zeta));
            caseWorst = std::max(caseWorst, std::abs(double(got) - reference.samples[index]));
        }
        worst = std::max(worst, caseWorst);
        // Tolerance: the closed form is a float evaluation. Its sin and cos arguments reach w_d t = w0 sqrt(1 - zeta^2) t,
        // about 113 radians at most (3 Hz, zeta 0.02, 6 s), each rounded to 2^-24 relative, so 7e-6 radians of phase; the
        // bracket multiplies by up to 1 + zeta / sqrt(1 - zeta^2) = 4 at zeta 0.95, where the argument is only about 9
        // radians. The two worst cases do not meet, so 3e-5 (with the exp's own rounding) is more than what accumulates.
        char name[160];
        std::snprintf(name, sizeof(name), "stepResponse matches the RK4 integration at %.1f Hz, zeta %.2f (worst %.2e)",
                      spring.hertz, spring.zeta, caseWorst);
        check(caseWorst <= 3.0e-5, name);
    }
    note("worst error over all cases %.2e (tolerance 3e-5)", worst);
}

void checkSpringShape()
{
    check(stepResponse(0.0f, 5.0f, 0.2f) == 0.0f && stepResponse(-1.0f, 5.0f, 0.2f) == 0.0f &&
          stepResponse(-1.0e-9f, 5.0f, 0.2f) == 0.0f && stepResponse(-1.0e9f, 5.0f, 0.2f) == 0.0f,
          "stepResponse is exactly 0 at and before t = 0");
    const double zeta = 0.2;
    const double w0 = TWO_PI * 0.8;
    const double expected = std::exp(-zeta * 3.14159265358979 / std::sqrt(1.0 - zeta * zeta));
    const double peakTime = 3.14159265358979 / (w0 * std::sqrt(1.0 - zeta * zeta));
    const double peak = double(stepResponse(float(peakTime), float(w0), float(zeta))) - 1.0;
    note("first peak overshoot %.5f, expected exp(-zeta pi / sqrt(1 - zeta^2)) = %.5f", peak, expected);
    check(std::abs(peak - expected) < 1.0e-3 && std::abs(expected - 0.527) < 1.0e-3, "the first peak at zeta 0.2 overshoots by 0.527");
    // It is the first peak and the highest point before the second trough: nothing before it is higher, and a step to
    // either side is lower.
    bool isMaximum = true;
    for (double t = 0.0; t < 2.0 * peakTime; t += peakTime / 500.0)
    {
        isMaximum = isMaximum && double(stepResponse(float(t), float(w0), float(zeta))) - 1.0 <= peak + 1.0e-6;
    }
    check(isMaximum, "no point before 2 half-periods rises above the first peak");
}

// ------------------------------------------------------------------------------------------------
// (c): the fronts are continuous
// ------------------------------------------------------------------------------------------------
// A bound on how fast an answer can change, from what it is made of. A front contributes
//   weight * (x(ts) - x(te)),   ts = lead / v, te = (lead - push) / v,   weight = size * (1 - smoothstep(...)).
// x lies in [0, XMAX], XMAX = 1 + exp(-zeta pi / sqrt(1 - zeta^2)), so |x(ts) - x(te)| <= XMAX; x' is at most
// w0 / sqrt(1 - zeta^2) in size, and the weight falls off with slope at most 1.5 / ((FRONT_FADE_END - FRONT_FADE_START)
// spacing). The loop covers FRONT_SLOTS fronts, so the answer, a sum of them, moves by at most
// FRONT_SLOTS times one front's.
struct Layer
{
    float spacing, jitter, crestLength, crestBend, occupancy, lengthMin, lengthMax, baseline, sizeFloor;
};

Layer gustLayer(const GrassParameters& g)
{
    return { std::max(g.gustSpacing, MIN_FRONT_METRES), g.gustJitter, std::max(g.gustCrestLength, MIN_FRONT_METRES), g.gustCrestBend,
             g.gustOccupancy, g.gustLengthMin, std::max(g.gustLengthMax, g.gustLengthMin), 0.0f, g.frontSizeFloor };
}

Layer rippleLayer(const GrassParameters& g)
{
    return { std::max(g.rippleSpacing, MIN_FRONT_METRES), g.rippleJitter, RIPPLE_CREST_LENGTH, RIPPLE_CREST_BEND, g.rippleOccupancy,
             RIPPLE_LENGTH_MIN, RIPPLE_LENGTH_MAX, g.rippleBaseline, g.frontSizeFloor };
}

struct Slopes { double along, across; };   // largest change of either component per metre

Slopes slopeBound(const Layer& layer, const Spring& spring, float naturalFrequency)
{
    const double zeta = spring.dampingRatio;
    const double root = std::sqrt(1.0 - zeta * zeta);
    const double xMax = 1.0 + std::exp(-zeta * 3.14159265358979 / root);
    const double xSlope = double(naturalFrequency) / root;
    const double v = spring.frontMetresPerSecond;
    const double weightSlope = 1.5 / ((double(FRONT_FADE_END) - double(FRONT_FADE_START)) * layer.spacing);
    // One front, moving along: the weight changes with the lead, and the two spring answers with ts and te.
    const double along = weightSlope * xMax + 2.0 * xSlope / v;
    // One front, moving across: the crest noise has slope at most 1.875 per cell, so across d/dc of anything it feeds is
    // 1.875 / crestLength per metre. It moves the size (through the occupancy ramp and the size noise), the front's
    // place (by crestBend spacings) and the push length.
    const double q = 1.875 / layer.crestLength;
    const double sizeSlope = q / double(OCCUPANCY_RAMP) + q * (1.0 - layer.sizeFloor);
    const double leadSlope = layer.crestBend * layer.spacing * q;
    const double pushSlope = (layer.lengthMax - layer.lengthMin) * q;
    const double across = sizeSlope * xMax + weightSlope * leadSlope * xMax + xSlope * (2.0 * leadSlope + pushSlope) / v;
    return { FRONT_SLOTS * along, FRONT_SLOTS * across };
}

// Sweep one coordinate in steps of `step` over `count` steps from `from` and report the largest change of either
// component against the bound for one step.
template <typename Answer>
double largestChange(Answer answer, float from, float step, int count)
{
    vec2 previous = answer(from);
    double largest = 0.0;
    for (int index = 1; index <= count; ++index)
    {
        const vec2 current = answer(from + step * float(index));
        largest = std::max(largest, double(std::max(std::abs(current.x - previous.x), std::abs(current.y - previous.y))));
        previous = current;
    }
    return largest;
}

// A jump at b is a difference across b that does not shrink with the distance: for a continuous answer the change over
// [b - e, b + e] is 2 s e (s its slope there), for a jump J it is J + 2 s e. Measure it at e and at e / 10 and
// extrapolate the linear part away: J = (10 d(e / 10) - d(e)) / 9. Each component keeps its sign until after the
// extrapolation, so a jump against the local slope reads as itself, not as a smaller difference of sizes. This needs no
// guess at the slope, which swings by a factor of two or three within a fraction of a ripple's period. It is made only
// at the places a jump is known to be possible (where the loop's first slot changes, where the crest noise changes
// cell), with a fixed slack (JUMP_SLACK, below); a jump anywhere else is the second-difference sweeps' business.
template <typename Answer>
double boundaryJump(Answer answer, float b, float epsilon)
{
    const vec2   wide   = answer(b + epsilon) - answer(b - epsilon);
    const vec2   narrow = answer(b + 0.1f * epsilon) - answer(b - 0.1f * epsilon);
    const double jumpX  = (10.0 * double(narrow.x) - double(wide.x)) / 9.0;
    const double jumpY  = (10.0 * double(narrow.y) - double(wide.y)) / 9.0;
    return std::max(std::abs(jumpX), std::abs(jumpY));
}

// What boundaryJump may read with no jump present: the answer's own rounding and the extrapolation's remainder.
// The largest value the unmutated test reads over its 564 boundaries is printed ("largest extrapolated jump") and is
// 6.06e-6 in the saved Release and Debug logs. The slack is 3.3 times that and 500 times below a 0.01 rad pop (the
// smallest jump the controls make is 0.1). The coordinates the probes reach are printed too: 11.5 spacings along (the
// ripples' fixed -23 m, at their crowded 2 m spacing) and 6.75 crest cells across (the ripples' fixed 27 m), and the
// loop reaches 8 slots beyond, so a gust lead stays under 256 m. The coordinates' rounding there is part of what the
// probes read, so the measured 6.06e-6 already includes it: the slack rests on that measurement, not on a worst-case
// product of an ulp and a slope (which would not fit under it). Far from the origin it would not hold: an ulp at
// 600 m, 6e-5, is what made a fixed slack too small there.
constexpr double JUMP_SLACK = 2.0e-5;

// Where a jump can hide between two samples. A sweep of equal steps h samples f(x_i), x_i = x_0 + i h, and checks the
// second difference f(x + h) - 2 f(x) + f(x - h) of every component. A jump J between two samples shows as about J in
// the two second differences around it, while a smooth f gives about h^2 |f''|: so a bound on the curvature, plus the
// answer's rounding, says how large a second difference may be with no jump, and a pop above it is caught wherever it
// lies, not only on a sample.
template <typename Answer>
double largestSecondDifference(Answer answer, float from, float step, int count)
{
    vec2 before = answer(from);
    vec2 here   = answer(from + step);
    double largest = 0.0;
    for (int index = 2; index <= count; ++index)
    {
        const vec2 after = answer(from + step * float(index));
        largest = std::max(largest, double(std::max(std::abs(double(after.x) - 2.0 * double(here.x) + double(before.x)),
                                                    std::abs(double(after.y) - 2.0 * double(here.y) + double(before.y)))));
        before = here;
        here   = after;
    }
    return largest;
}

// The curvature of one front's contribution g(c) u(c) D(c), where g is its size, u its fade and D = s(ts) - s(te) the
// difference of the two spring answers, with the arithmetic, using the spring's own numbers (r = sqrt(1 - zeta^2)):
//   s'(t)  = (w0 / r) e^(-zeta w0 t) sin(wd t)                          so |s'|  <= S1 = w0 / r
//   s''(t) = w0^2 e^(-zeta w0 t) (cos(wd t) - (zeta / r) sin(wd t))     so |s''| <= S2 = w0^2 / r   (w0^2 at t = 0+)
// s is 0 before t = 0 and its slope is 0 at 0, so s is C1 with a bounded s'': the jump of s'' at 0 is no kink, and a
// second difference of s is at most h^2 S2. 0 <= s <= XMAX = 1 + exp(-zeta pi / r), so |D| <= XMAX.
//   Along the wind, ts = lead / v and te = (lead - push) / v, lead = position - along, so d/dalong is -d/dlead, and g
//   does not depend on along. The fade u = 1 - smoothstep over Delta = (FRONT_FADE_END - FRONT_FADE_START) spacings
//   has |u'| <= 1.5 / Delta and |u''| <= 6 / Delta^2 (smoothstep'' = (6 - 12 t) / Delta^2); |D'| <= 2 S1 / v and
//   |D''| <= 2 S2 / v^2. With g, u <= 1:  (u D)'' <= XMAX u'' + 2 u' D' + D''.
//   Across the wind every noise has slope at most 1.875 per cell (the quintic's f' maximum) and curvature at most
//   10 / sqrt(3) = 5.774 per cell^2 (its f'' maximum, at t = 0.21), so q1 = 1.875 / crestLength and q2 = 5.774 /
//   crestLength^2 per metre. The size g = r(c) m(c) (the occupancy ramp r over OCCUPANCY_RAMP, times m = floor + (1 -
//   floor) noise) has g' <= q1 / ramp + q1 (1 - floor) and g'' <= q2 / ramp + 2 (q1 / ramp) q1 (1 - floor) + q2 (1 -
//   floor). The front's place moves by crestBend spacings of noise (lead' <= l1 = bend spacing q1, lead'' <= l2 = bend
//   spacing q2) and its push length by (lengthMax - lengthMin) of noise (p1, p2 likewise), so ts' <= l1 / v, te' <=
//   (l1 + p1) / v, D' <= S1 (ts' + te'), D'' <= S2 (ts'^2 + te'^2) + S1 (ts'' + te''); u' <= (1.5 / Delta) l1 and
//   u'' <= (6 / Delta^2) l1^2 + (1.5 / Delta) l2. The product rule gives (g u D)'' <= g'' XMAX + u'' XMAX + D'' +
//   2 g' u' XMAX + 2 g' D' + 2 u' D'. A clamp of the ramp has no curvature but a kink: the slope of g jumps by q1 /
//   ramp at each edge, and a second difference across a kink is h times the jump of slope, at most h (q1 / ramp)
//   XMAX per kink. The sweep allows two kinks in one window of 2 h, and prints the measured ratio to its bound.
// FRONT_SLOTS fronts add, each with weight at most 1.
struct Curvature { double along, across, kink; };

Curvature curvatureBound(const Layer& layer, const Spring& spring, float naturalFrequency)
{
    const double zeta  = spring.dampingRatio;
    const double root  = std::sqrt(1.0 - zeta * zeta);
    const double xMax  = 1.0 + std::exp(-zeta * 3.14159265358979 / root);
    const double s1    = double(naturalFrequency) / root;
    const double s2    = double(naturalFrequency) * double(naturalFrequency) / root;
    const double v     = spring.frontMetresPerSecond;
    const double delta = (double(FRONT_FADE_END) - double(FRONT_FADE_START)) * layer.spacing;
    const double u1    = 1.5 / delta, u2 = 6.0 / (delta * delta);
    const double d1    = 2.0 * s1 / v, d2 = 2.0 * s2 / (v * v);
    const double along = xMax * u2 + 2.0 * u1 * d1 + d2;

    const double q1 = 1.875 / layer.crestLength, q2 = 5.774 / (double(layer.crestLength) * layer.crestLength);
    const double ramp = OCCUPANCY_RAMP, floorOf = layer.sizeFloor;
    const double g1 = q1 / ramp + q1 * (1.0 - floorOf);
    const double g2 = q2 / ramp + 2.0 * (q1 / ramp) * q1 * (1.0 - floorOf) + q2 * (1.0 - floorOf);
    const double l1 = layer.crestBend * layer.spacing * q1, l2 = layer.crestBend * layer.spacing * q2;
    const double p1 = (layer.lengthMax - layer.lengthMin) * q1, p2 = (layer.lengthMax - layer.lengthMin) * q2;
    const double ts1 = l1 / v, te1 = (l1 + p1) / v, ts2 = l2 / v, te2 = (l2 + p2) / v;
    const double dc1 = s1 * (ts1 + te1);
    const double dc2 = s2 * (ts1 * ts1 + te1 * te1) + s1 * (ts2 + te2);
    const double uc1 = u1 * l1, uc2 = u2 * l1 * l1 + u1 * l2;
    const double across = g2 * xMax + uc2 * xMax + dc2 + 2.0 * g1 * uc1 * xMax + 2.0 * g1 * dc1 + 2.0 * uc1 * dc1;
    return { FRONT_SLOTS * along, FRONT_SLOTS * across, (q1 / ramp) * xMax };
}

// What the second difference of the answer's own rounding can be. Each spring answer takes a time argument lead / v
// whose lead carries a coordinate or a slot position of magnitude `magnitude` (a float, so a relative error of 2^-24):
// an error of magnitude 2^-24 / v seconds, times |s'| <= S1, plus a few ulps (2^-24 each, times the value 2, 8 in all)
// of the closed form's own arithmetic. One front has two springs in each component (start and end of the push); the
// second difference weighs three samples by 1, 2, 1 (4 in all); up to FRONT_SLOTS fronts add.
double roundingSlack(const Spring& spring, float naturalFrequency, double magnitude)
{
    const double ulp = 1.0 / 16777216.0;
    const double s1  = double(naturalFrequency) / std::sqrt(1.0 - double(spring.dampingRatio) * spring.dampingRatio);
    const double perSpring = s1 * magnitude * ulp / spring.frontMetresPerSecond + 8.0 * ulp;
    return 4.0 * FRONT_SLOTS * 2.0 * perSpring;
}

// The sweeps' steps. The smallest pop the contract cares about is POP radians; the bounds above are compared with it
// (the ratios are printed), so a pop of that size is far above what a smooth answer gives. The across step is smaller
// because a kink's second difference is h times its slope jump, not h^2.
constexpr float  ALONG_STEP  = 0.005f;    // m, along the wind
constexpr float  ACROSS_STEP = 0.0005f;   // m, across the wind
constexpr double POP         = 0.01;      // rad

void checkFrontContinuity()
{
    const GrassParameters defaults = defaultParameters();
    // A rough, crowded setting inside the sliders' ranges too: the most irregular spacing, the most bend, every crest
    // occupied, the shortest spacings.
    GrassParameters crowded = defaults;
    crowded.gustSpacing = 6.0f; crowded.gustJitter = 0.45f; crowded.gustCrestBend = 0.6f; crowded.gustOccupancy = 1.0f;
    crowded.rippleSpacing = 2.0f; crowded.rippleJitter = 0.45f; crowded.rippleOccupancy = 1.0f;
    crowded.gustLengthMax = 30.0f; crowded.gustLengthMin = 0.5f;
    struct Setting { const char* name; GrassParameters grass; };
    const Setting settings[] = { { "defaults", defaults }, { "crowded", crowded } };

    // The answers take the frame coordinates (along and across the wind) directly, and every probe stays near the origin:
    // the along sweeps run from -4 to +4 spacings of the layer (the loop's first slot changes at each whole spacing, 8
    // times); the boundary probes across run over -3 to +3 crest cells (the crest noise changes cell at each whole
    // cell: 5 borders inside, at -2 to +2) and the second-difference sweeps across over -1.5 to +1.5 cells (3 borders,
    // at -1, 0, 1); the fixed coordinates are along 0, 9.1 and -23 m and across 0, 3.7, -11.2 and 27 m. What that
    // reaches, in spacings and cells of each layer, is measured and printed below.

    bool alongOk = true, acrossOk = true, boundaryOk = true, alongSecondOk = true, acrossSecondOk = true;
    double worstRatioAlong = 0.0, worstRatioAcross = 0.0, worstBoundary = 0.0;
    double worstAlongSecond = 0.0, worstAcrossSecond = 0.0, worstAlongSecondRatio = 0.0, worstAcrossSecondRatio = 0.0;
    double largestAlongBound = 0.0, largestAcrossBound = 0.0, largestAlongRounding = 0.0, largestAcrossRounding = 0.0;
    double largestAlongCurve = 0.0, largestAcrossCurve = 0.0, largestAcrossKink = 0.0;
    double reachAlongSpacings = 0.0, reachAcrossCells = 0.0, reachSpeed = 1.0e9;
    int boundaries = 0;
    for (const Setting& setting : settings)
    {
        const GrassParameters& grass = setting.grass;
        std::cout << "  setting: " << setting.name << '\n';
        const Spring spring = springOf(grass);
        reachSpeed = std::min(reachSpeed, double(spring.frontMetresPerSecond));
        for (float spreadStep : { -1.0f, 0.0f, 1.0f })
        {
            const float w0 = naturalFrequencyAt(spring, spreadStep);
            for (int layerIndex = 0; layerIndex < 2; ++layerIndex)
            {
                const Layer layer = layerIndex == 0 ? gustLayer(grass) : rippleLayer(grass);
                const Slopes slopes = slopeBound(layer, spring, w0);
                const Curvature curve = curvatureBound(layer, spring, w0);
                const auto answerAt = [&](float along, float across)
                {
                    return layerIndex == 0 ? gustAnswer(grass, spring, w0, along, across) : rippleAnswer(grass, spring, w0, along, across);
                };
                // The magnitude of the coordinates the lead is made from: the sweeps' reach plus the 8 slots beyond.
                const double rounding = roundingSlack(spring, w0, std::max(4.0 * layer.spacing, 23.0) + 8.0 * layer.spacing);
                // Along: across fixed at several values, from -4 to +4 spacings of the layer in 0.05 m steps. Every
                // first-slot change inside is crossed.
                const float ds = 0.05f;
                const int steps = int(std::ceil(8.0f * layer.spacing / ds));
                const float alongStart = -4.0f * layer.spacing;
                for (float across0 : { 0.0f, 3.7f, -11.2f, 27.0f })
                {
                    reachAcrossCells = std::max(reachAcrossCells, double(std::abs(across0) / layer.crestLength));
                    const double largest = largestChange([&](float along) { return answerAt(along, across0); }, alongStart, ds, steps);
                    const double bound = slopes.along * ds * 1.001 + 2.0e-5;
                    worstRatioAlong = std::max(worstRatioAlong, largest / bound);
                    alongOk = alongOk && largest <= bound;
                    // The bound above is loose (it allows several times what an answer moves, and a jump of 0.1 can
                    // pass it); the second differences are the check for a jump between two samples.
                    const float h = ALONG_STEP;
                    const int fineSteps = int(std::ceil(8.0f * layer.spacing / h));
                    const double second = largestSecondDifference([&](float along) { return answerAt(along, across0); }, alongStart, h, fineSteps);
                    const double curveTerm = double(h) * h * curve.along;
                    const double bound2 = curveTerm + rounding;
                    worstAlongSecond = std::max(worstAlongSecond, second);
                    worstAlongSecondRatio = std::max(worstAlongSecondRatio, second / bound2);
                    largestAlongBound = std::max(largestAlongBound, bound2);
                    largestAlongRounding = std::max(largestAlongRounding, rounding);
                    largestAlongCurve = std::max(largestAlongCurve, curveTerm);
                    alongSecondOk = alongSecondOk && second <= bound2;
                    // Where the loop's first slot changes: along = k spacings, for every k in the sweep.
                    const int first = int(std::floor(alongStart / layer.spacing)) + 1;
                    for (int k = first; k < first + 8; ++k)
                    {
                        const double jump = boundaryJump([&](float along) { return answerAt(along, across0); }, float(k) * layer.spacing, 0.01f);
                        worstBoundary = std::max(worstBoundary, jump);
                        boundaryOk = boundaryOk && jump <= JUMP_SLACK;
                        ++boundaries;
                    }
                }
                reachAlongSpacings = std::max(reachAlongSpacings, 4.0);
                // Across: along fixed, from -3 to +3 crest cells of the layer in 0.02 m steps.
                const float dc = 0.02f;
                const int acrossSteps = int(std::ceil(6.0f * layer.crestLength / dc));
                const float acrossStart = -3.0f * layer.crestLength;
                for (float along0 : { 0.0f, 9.1f, -23.0f })
                {
                    reachAlongSpacings = std::max(reachAlongSpacings, double(std::abs(along0) / layer.spacing));
                    const double largest = largestChange([&](float across) { return answerAt(along0, across); }, acrossStart, dc, acrossSteps);
                    const double bound = slopes.across * dc * 1.001 + 2.0e-5;
                    worstRatioAcross = std::max(worstRatioAcross, largest / bound);
                    acrossOk = acrossOk && largest <= bound;
                    // The second differences: -1.5 to +1.5 cells.
                    const float h = ACROSS_STEP;
                    const float fineStart = -1.5f * layer.crestLength;
                    const int fineSteps = int(std::ceil(3.0f * layer.crestLength / h));
                    const double second = largestSecondDifference([&](float across) { return answerAt(along0, across); }, fineStart, h, fineSteps);
                    const double curveTerm = double(h) * h * curve.across;
                    const double kinkTerm = 2.0 * double(h) * curve.kink;
                    const double bound2 = curveTerm + kinkTerm + rounding;
                    worstAcrossSecond = std::max(worstAcrossSecond, second);
                    worstAcrossSecondRatio = std::max(worstAcrossSecondRatio, second / bound2);
                    largestAcrossBound = std::max(largestAcrossBound, bound2);
                    largestAcrossRounding = std::max(largestAcrossRounding, rounding);
                    largestAcrossCurve = std::max(largestAcrossCurve, curveTerm);
                    largestAcrossKink = std::max(largestAcrossKink, kinkTerm);
                    acrossSecondOk = acrossSecondOk && second <= bound2;
                    // Where the crest noise changes cell: across = k crest lengths.
                    const int first = int(std::floor(acrossStart / layer.crestLength)) + 1;
                    for (int k = first; k < first + 8; ++k)
                    {
                        if (float(k) * layer.crestLength > 3.0f * layer.crestLength - 1.0f) { break; }
                        const double jump = boundaryJump([&](float across) { return answerAt(along0, across); }, float(k) * layer.crestLength, 0.01f);
                        worstBoundary = std::max(worstBoundary, jump);
                        boundaryOk = boundaryOk && jump <= JUMP_SLACK;
                        ++boundaries;
                    }
                }
                reachAcrossCells = std::max(reachAcrossCells, 3.0);
            }
        }
    }
    note("largest change per 0.05 m step along the wind: %.2f of the derived bound", worstRatioAlong);
    note("largest change per 0.02 m step across the wind: %.2f of the derived bound", worstRatioAcross);
    note("%.0f boundaries crossed; the largest extrapolated jump at any of them: %.2e (JUMP_SLACK 2e-5)", double(boundaries), worstBoundary);
    note("probes reach %.1f spacings along (the ripples' fixed 23 m is the most) and %.2f crest cells across; slowest front %.2f m/s", reachAlongSpacings, reachAcrossCells, reachSpeed);
    note("along second differences (h 0.005 m): largest %.2e, largest bound %.2e (largest terms: curvature %.2e + rounding %.2e)", worstAlongSecond, largestAlongBound, largestAlongCurve, largestAlongRounding);
    note("along: the largest second difference is %.3f of its own bound; the largest bound is %.3f of a 0.01 rad pop", worstAlongSecondRatio, largestAlongBound / POP);
    note("across second differences (h 0.0005 m): largest %.2e, largest bound %.2e (largest terms: curvature %.2e + kinks %.2e + rounding %.2e)", worstAcrossSecond, largestAcrossBound, largestAcrossCurve, largestAcrossKink, largestAcrossRounding);
    note("across: the largest second difference is %.3f of its own bound; the largest bound is %.3f of a 0.01 rad pop", worstAcrossSecondRatio, largestAcrossBound / POP);
    check(alongOk, "frontResponse changes along the wind by no more than the (loose) bound derived from its slopes");
    check(alongSecondOk && largestAlongBound < 0.25 * POP, "no pop of 0.01 rad anywhere along the wind: every second difference of the 0.005 m sweeps is under the bound from the response's curvature");
    check(boundaryOk, "no jump where the loop's first slot changes (a front leaves or enters the 8 slots) or where the crest noise changes cell");
    check(acrossOk, "frontResponse changes across the wind by no more than the (loose) bound derived from its slopes");
    check(acrossSecondOk && largestAcrossBound < 0.5 * POP, "no pop of 0.01 rad anywhere across the wind: every second difference of the 0.0005 m sweeps is under the bound from the response's curvature and kinks");
}

// ------------------------------------------------------------------------------------------------
// (d): the soft stop
// ------------------------------------------------------------------------------------------------
void checkSoftLimit()
{
    GrassParameters grass{};
    bool below = true, strictNearLimit = true, odd = true, monotonic = true;
    float firstAtLimit = 0.0f, firstLimit = 0.0f;
    double largestRatio = 0.0;
    // y = x / (1 + r^4)^(1/4) in float: for large r the 1 is lost and the two roots round, so y moves by an ulp or two
    // from one sample to the next and may land a few ulps above the limit. Allow 4 x 2^-24 relative to the limit; the
    // strict "below" is checked where the gap to the limit (more than 6 % at 2 x limit) dwarfs rounding.
    const double slack = 4.0 / 16777216.0;
    for (float limit : { 0.8f, 0.3f, 1.15f, 0.05f })
    {
        grass.leanLimit = limit;
        float previous = softLimit(grass, -100.0f);
        for (int step = -10000; step <= 10000; ++step)
        {
            const float x = float(step) * 0.01f;
            const float y = softLimit(grass, x);
            const bool withinLimit = double(std::abs(y)) <= double(limit) * (1.0 + slack);
            if (!withinLimit && firstAtLimit == 0.0f) { firstAtLimit = std::abs(x); firstLimit = limit; }
            below = below && withinLimit;
            if (std::abs(x) <= 2.0f * limit) { strictNearLimit = strictNearLimit && std::abs(y) < limit; }
            odd = odd && softLimit(grass, -x) == -y;
            monotonic = monotonic && double(y) >= double(previous) - double(limit) * slack;
            previous = y;
            largestRatio = std::max(largestRatio, double(std::abs(y)) / limit);
        }
    }
    note("largest |softLimit| / leanLimit over |x| <= 100: %.9f", largestRatio);
    if (!below) { note("first |x| at which the result is above the limit: %.2f (leanLimit %.2f)", firstAtLimit, firstLimit); }
    check(below, "softLimit never exceeds leanLimit (to float rounding) for |x| up to 100");
    check(strictNearLimit, "softLimit stays strictly below leanLimit for |x| up to twice the limit");
    check(odd, "softLimit is odd");
    check(monotonic, "softLimit never decreases as the lean grows (to float rounding)");
    // Where the kernel's leans live: the soft stop is nearly the lean itself well inside the limit.
    grass.leanLimit = 0.8f;
    check(std::abs(softLimit(grass, 0.1f) - 0.1f) < 1.0e-4f && softLimit(grass, 0.0f) == 0.0f, "softLimit is nearly the identity far inside the limit");
}

// ------------------------------------------------------------------------------------------------
// The hash, against values recomputed from Random.glsl's definition
// ------------------------------------------------------------------------------------------------
// Random.glsl defines pcgHash as: state = v * 747796405 + 2891336453; word = ((state >> ((state >> 28) + 4)) ^ state) *
// 277803737; result = (word >> 22) ^ word, all in 32 bits. On the CPU GrassWindSource.h's pcgHash calls grassClumpHash,
// which takes the same steps. The literals below were worked out from that definition by a separate program
// (Python, explicit 32-bit wraparound): they were not computed by this C++ or copied from its output:
//   v = 0:     state 2891336453, shift 14, word 129708028, result 129708002
//   v = 1:     state 3639132858, shift 17, word 2831083678, result 2831084092
//   v = 12345: state  258269778, shift  4, word 4099845855, result 4099845390
// hash01(j, k, salt) = (pcgHash(j * 73856093 ^ k * 19349663 ^ salt * 83492791) >> 8) / 2^24, the products in 32 bits
// (a negative j or k is its two's complement). The top 24 bits, as integers, for four inputs:
//   (0, 0, 0): argument 0, pcgHash 129708002, >> 8 = 506671
//   (3, -5, 1): argument 4093025861, pcgHash 2659702668, >> 8 = 10389463
//   (-7, 2, 10): argument 3533843821, pcgHash 2218362070, >> 8 = 8665476
//   (5, 9, 16): argument 1409055542, pcgHash 3140920434, >> 8 = 12269220
// Dividing by 2^24 is exact in float.
void checkHash()
{
    check(pcgHash(0u) == 129708002u && pcgHash(1u) == 2831084092u && pcgHash(12345u) == 4099845390u,
          "pcgHash matches values recomputed from Random.glsl's definition (inputs 0, 1 and 12345)");
    check(hash01(0, 0, 0u) == 506671.0f / 16777216.0f && hash01(3, -5, 1u) == 10389463.0f / 16777216.0f &&
              hash01(-7, 2, 10u) == 8665476.0f / 16777216.0f && hash01(5, 9, 16u) == 12269220.0f / 16777216.0f,
          "hash01 matches values recomputed from the same definition (four lattice points, one negative, three salts)");
}

// ------------------------------------------------------------------------------------------------
// dragBend and frontResponse against known answers
// ------------------------------------------------------------------------------------------------
void checkDragBendKnown()
{
    GrassParameters grass{};
    grass.dragKnee = 9.0f;
    // pressure = (speed / knee)^2, bend = pressure / (1 + pressure): at the knee 1/2, at twice the knee 4/5.
    const float atKnee = dragBend(grass, 9.0f), atTwice = dragBend(grass, 18.0f);
    note("dragBend at the knee %.6f (0.5), at twice the knee %.6f (0.8)", atKnee, atTwice);
    check(std::abs(atKnee - 0.5f) < 1.0e-6f && std::abs(atTwice - 0.8f) < 1.0e-6f && dragBend(grass, 0.0f) == 0.0f,
          "dragBend is 0 at no wind, 0.5 at the knee and 0.8 at twice the knee");
}

double smoothstepD(double from, double to, double x)
{
    const double t = std::clamp((x - from) / (to - from), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

// A damped spring x'' + 2 zeta w0 x' + w0^2 x = w0^2 u(t), at rest at time `from`, pushed by u = 1 on [from, until) and
// u = 0 after, integrated by RK4 to time `at` (0 if the push has not started). This is the step answer and its delayed
// step subtracted, by linearity, without the closed form.
double pushedSpring(double w0, double zeta, double from, double until, double at)
{
    if (at <= from) { return 0.0; }
    double x = 0.0, v = 0.0;
    const auto advance = [&](double t0, double t1, double force)
    {
        if (t1 <= t0) { return; }
        const long long n = static_cast<long long>(std::ceil((t1 - t0) * 4000.0 * w0 / 6.283185307179586));
        const double dt = (t1 - t0) / double(n);
        const auto accel = [&](double position, double velocity) { return w0 * w0 * (force - position) - 2.0 * zeta * w0 * velocity; };
        for (long long step = 0; step < n; ++step)
        {
            const double k1x = v,                    k1v = accel(x, v);
            const double k2x = v + 0.5 * dt * k1v,   k2v = accel(x + 0.5 * dt * k1x, v + 0.5 * dt * k1v);
            const double k3x = v + 0.5 * dt * k2v,   k3v = accel(x + 0.5 * dt * k2x, v + 0.5 * dt * k2v);
            const double k4x = v + dt * k3v,         k4v = accel(x + dt * k3x, v + dt * k3v);
            x += dt / 6.0 * (k1x + 2.0 * k2x + 2.0 * k3x + k4x);
            v += dt / 6.0 * (k1v + 2.0 * k2v + 2.0 * k3v + k4v);
        }
    };
    advance(from, std::min(until, at), 1.0);
    if (at > until) { advance(until, at, 0.0); }
    return x;
}

// The same noise as crestNoise, written again here from hash01 alone (lattice spacing 1, quintic blend).
double crestNoiseD(double crestCoordinate, int frontIndex, unsigned salt)
{
    const double lower = std::floor(crestCoordinate);
    const double f = crestCoordinate - lower;
    const double fade = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    const int cell = static_cast<int>(lower);
    const double a = hash01(frontIndex, cell, salt), b = hash01(frontIndex, cell + 1, salt);
    return a + (b - a) * fade;
}

struct FrontCase
{
    double spacing, jitter, crestLength, crestBend, occupancy, lengthMin, lengthMax, baseline, sizeFloor;
    unsigned salt;
};

// frontResponse from its description: 8 fronts from slot floor(along / spacing), each a push of its own length that
// began lead / v seconds ago, each weighted by its size and the fade, and the tip a tip-lag earlier. The salts are
// written as numbers here (salt + 1 slot jitter, + 6 crest bend, + 3 occupancy, + 4 size, + 5 length), and so are the
// ramp (0.3) and the fade (3.4 to 5.4 spacings).
vec2 frontReference(const FrontCase& c, double along, double across, double w0, double zeta, double speed, double tipLag)
{
    const double crest = across / c.crestLength;
    const int firstSlot = static_cast<int>(std::floor(along / c.spacing));
    double x = 0.0, y = 0.0;
    for (int k = 0; k < 8; ++k)
    {
        const int index = firstSlot + k;
        const double slot = (double(index) + c.jitter * (2.0 * double(hash01(index, 0, c.salt + 1u)) - 1.0)) * c.spacing;
        const double position = slot + c.crestBend * c.spacing * (crestNoiseD(crest, index, c.salt + 6u) - 0.5);
        const double lead = position - along;
        const double occupancyNoise = crestNoiseD(crest, index, c.salt + 3u);
        const double sizeNoise = crestNoiseD(crest, index, c.salt + 4u);
        const double lengthNoise = crestNoiseD(crest, index, c.salt + 5u);
        double size = std::clamp((occupancyNoise - (1.0 - c.occupancy)) / 0.3, 0.0, 1.0) * (c.sizeFloor + (1.0 - c.sizeFloor) * sizeNoise);
        size = c.baseline + (1.0 - c.baseline) * size;
        const double length = c.lengthMin + (c.lengthMax - c.lengthMin) * lengthNoise;
        const double weight = size * (1.0 - smoothstepD(3.4 * c.spacing, 5.4 * c.spacing, lead));
        if (weight <= 0.0) { continue; }
        // The push began lead / speed seconds before now and ended (lead - length) / speed seconds before now.
        x += weight * pushedSpring(w0, zeta, -lead / speed, -(lead - length) / speed, 0.0);
        y += weight * pushedSpring(w0, zeta, -lead / speed, -(lead - length) / speed, -tipLag);
    }
    return vec2(float(x), float(y));
}

void checkFrontKnownAnswers()
{
    const double w0 = 5.0, zeta = 0.2, tipLag = 0.4;
    const auto compare = [&](const FrontCase& c, const char* name, double speed, std::initializer_list<float> alongs, std::initializer_list<float> acrosses)
    {
        double worst = 0.0, largest = 0.0;
        for (float along : alongs)
        {
            for (float across : acrosses)
            {
                const vec2 got = frontResponse(along, across, float(w0), float(zeta), float(speed), float(tipLag), float(c.spacing), float(c.jitter),
                                               float(c.crestLength), float(c.crestBend), float(c.occupancy), float(c.lengthMin), float(c.lengthMax),
                                               float(c.baseline), float(c.sizeFloor), c.salt);
                const vec2 want = frontReference(c, along, across, w0, zeta, speed, tipLag);
                worst = std::max(worst, double(std::max(std::abs(got.x - want.x), std::abs(got.y - want.y))));
                largest = std::max(largest, double(std::max(std::abs(want.x), std::abs(want.y))));
            }
        }
        std::cout << "      " << name << ": largest reference answer " << largest << ", worst difference " << worst << '\n';
        return worst <= 5.0e-5 && largest > 0.1;
    };
    // Jitter 0, crest bend 0, baseline 1 and one push length: no noise reaches the answer, so this is the spring and the
    // fade alone, against the sum of pushed springs (.x now, .y a tip lag earlier).
    // At 3 m/s a front 34 m or more behind (the fade starts at 3.4 spacings) pushed 11 s ago and has decayed by e^(-11), so
    // this plain case, whose fronts are at most 70 m ahead, reaches the fade only with answers near 1e-5: it checks the
    // spring and the tip lag, and the fade next.
    const FrontCase plain{ 10.0, 0.0, 20.0, 0.0, 1.0, 4.0, 4.0, 1.0, 0.5, 0u };
    check(compare(plain, "plain fronts", 3.0, { 0.0f, 3.7f, -12.3f, 25.1f }, { 0.0f, 17.3f }),
          "frontResponse equals the sum of RK4-integrated pushes (jitter 0, bend 0, baseline 1): the spring and the tip lag, both components");
    // The fade: at 40 m/s the fronts 34 to 54 m ahead (3.4 to 5.4 spacings of 10 m) pushed 0.85 to 1.35 s ago, still
    // ringing, with a push of 30 m (0.75 s), so their weights (1 down to 0) change the answer by order 0.1 or more.
    const FrontCase faded{ 10.0, 0.0, 20.0, 0.0, 1.0, 30.0, 30.0, 1.0, 0.5, 0u };
    check(compare(faded, "fronts in the fade", 40.0, { 0.0f, 3.7f, -12.3f, 25.1f }, { 0.0f, 17.3f }),
          "frontResponse equals the sum of RK4-integrated pushes for fronts 3.4 to 5.4 spacings behind: the fade's weights, both components");
    // Everything on: the slot jitter, the crest bend, the occupancy, size and length noises, with the gust layer's and the
    // ripple layer's own salts as numbers (0 and 10).
    const FrontCase gust{ 12.0, 0.4, 15.0, 0.5, 0.9, 2.0, 7.0, 0.0, 0.15, 0u };
    const FrontCase ripple{ 3.0, 0.45, 4.0, 0.8, 0.6, 1.0, 2.0, 0.2, 0.15, 10u };
    check(compare(gust, "gust layer", 3.0, { 1.3f, -20.2f, 7.7f }, { 6.7f, -9.1f }),
          "frontResponse equals the sum of RK4-integrated pushes with every noise on, the gusts' (salt 0 written as a number)");
    check(compare(ripple, "ripple layer", 3.0, { 1.3f, -20.2f, 7.7f }, { 6.7f, -9.1f }),
          "frontResponse equals the sum of RK4-integrated pushes with every noise on, the ripples' (salt 10 written as a number)");
    check(GUST_SALT == 0u && RIPPLE_SALT == 10u, "the layers' salts are 0 and 10, the numbers the known answers above use");
}

// ------------------------------------------------------------------------------------------------
// (e): a zero-filled block gives numbers
// ------------------------------------------------------------------------------------------------
void checkGuards()
{
    const GrassParameters zero{};
    const Spring spring = springOf(zero);   // main's guards: speed, damping, tip lag
    bool finite = true;
    const auto finiteVec = [](vec2 v) { return std::isfinite(v.x) && std::isfinite(v.y); };

    // (A speed past about 1.8e19 m/s squares to infinity in float and gives inf / inf: far outside any slider.)
    for (float windSpeed : { 0.0f, 0.5f, 5.5f, 40.0f, 1.0e4f, 1.0e10f })
    {
        const float bend = dragBend(zero, windSpeed);
        finite = finite && std::isfinite(bend) && bend >= 0.0f && bend <= 1.0f;
    }
    for (float lean : { -1.0e30f, -100.0f, -1.0f, 0.0f, 0.3f, 2.0f, 1.0e6f })
    {
        finite = finite && std::isfinite(softLimit(zero, lean));
    }
    const float frequencies[] = { 0.0f, 0.5f, 5.0f, 20.0f, 1.0e3f };
    for (float w0 : frequencies)
    {
        for (float along = -1000.0f; along <= 1000.0f; along += 7.3f)
        {
            for (float across = -300.0f; across <= 300.0f; across += 11.9f)
            {
                finite = finite && finiteVec(gustAnswer(zero, spring, w0, along, across));
                finite = finite && finiteVec(rippleAnswer(zero, spring, w0, along, across));
            }
        }
        for (float t : { -1.0e30f, -1.0f, 0.0f, 1.0e-30f, 1.0f, 100.0f, 1.0e30f })
        {
            const float step = stepResponse(t, w0, MIN_DAMPING);
            const float stepHigh = stepResponse(t, w0, MAX_DAMPING);
            finite = finite && std::isfinite(step) && std::isfinite(stepHigh);
        }
    }
    // The hash and the noise take any integer.
    for (int j : { -2147483647 - 1, -100000, -1, 0, 1, 99999, 2147483647 })
    {
        for (int k : { -2147483647 - 1, -1, 0, 1, 2147483647 })
        {
            const float h = hash01(j, k, GUST_SALT);
            finite = finite && std::isfinite(h) && h >= 0.0f && h < 1.0f;
        }
        const float n = crestNoise(float(j) * 0.37f, j, RIPPLE_SALT);
        finite = finite && std::isfinite(n) && n >= 0.0f && n <= 1.0f;
    }
    check(finite, "a zero-filled GrassParameters, under the guards this test copies from the kernel's main, gives finite numbers (no NaN, no infinity) over the sweep");

    // The zero block above has no occupied crest, so every front weighs 0 and the loop never divides. Here only the
    // guarded fields are zero: occupancy and baseline are at their defaults, so fronts have weight and the divisions by
    // the front speed, the spacing and the crest length, and the spring's root, are reached.
    GrassParameters guarded = defaultParameters();
    guarded.frontSpeed = 0.0f; guarded.windSpeed = 0.0f; guarded.gustSpacing = 0.0f; guarded.rippleSpacing = 0.0f;
    guarded.gustCrestLength = 0.0f; guarded.springDamping = 0.0f; guarded.tipLag = 0.0f; guarded.leanLimit = 0.0f;
    guarded.dragKnee = 0.0f;
    bool guardedFinite = true;
    bool anyWeight = false;
    for (float damping : { 0.0f, 1.0f, 50.0f })
    {
        guarded.springDamping = damping;
        const Spring spring2 = springOf(guarded);
        for (float w0 : frequencies)
        {
            for (float along = -300.0f; along <= 300.0f; along += 3.1f)
            {
                for (float across = -100.0f; across <= 100.0f; across += 5.3f)
                {
                    const vec2 gust = gustAnswer(guarded, spring2, w0, along, across);
                    const vec2 ripple = rippleAnswer(guarded, spring2, w0, along, across);
                    guardedFinite = guardedFinite && finiteVec(gust) && finiteVec(ripple);
                    anyWeight = anyWeight || gust.x != 0.0f || ripple.x != 0.0f;
                }
            }
        }
    }
    for (float lean : { -1.0e3f, -1.0f, 0.0f, 0.3f, 1.0e3f })
    {
        guardedFinite = guardedFinite && std::isfinite(softLimit(guarded, lean));
    }
    guardedFinite = guardedFinite && std::isfinite(dragBend(guarded, 5.5f)) && std::isfinite(dragBend(guarded, 0.0f));
    check(anyWeight, "the guarded block's fronts carry weight, so the guards are exercised");
    check(guardedFinite, "with only the guarded fields at zero (under the guards this test copies from the kernel's main), fronts of weight still give finite numbers");
}

// ------------------------------------------------------------------------------------------------
// (f): the name table
// ------------------------------------------------------------------------------------------------
// A row stores its member through a pointer to member and its name through the macro's own stringizing, so the two
// cannot disagree; what a hand-kept list would add is the order. GrassSettings keeps the 32 floats contiguous in group
// order (10 gusts, 5 ripples, 4 spring, 5 lean, 4 blades, 4 shading), so the check is that consecutive rows' offsets
// rise by exactly 4 bytes.
size_t offsetOf(float GrassSettings::* member)
{
    const GrassSettings settings{};
    return static_cast<size_t>(reinterpret_cast<const char*>(&(settings.*member)) - reinterpret_cast<const char*>(&settings));
}

// The "Log values" output (after its "[INFO] " prefix) for default GrassSettings under the Grass demo's default world wind
// (GrassDemo.h: 5.5 m/s, strength 0.6, gust size 10 m), recorded when the table was written.
const char* const EXPECTED_DEFAULT_LINE =
    "Wind response: frontSpeed=1.00 gustSpacing=17.0 gustJitter=0.45 gustCrestLength=16.0 gustCrestBend=0.40 gustOccupancy=0.95 "
    "gustLengthMin=3.0 gustLengthMax=6.0 frontSizeFloor=0.15 swellWeight=0.35 rippleStrength=0.20 rippleSpacing=3.75 "
    "rippleJitter=0.45 rippleOccupancy=0.55 rippleBaseline=0.20 springFrequency=0.80 springDamping=0.20 springSpread=0.15 "
    "tipLag=0.25 steadyLean=0.350 gustLean=1.500 dragKnee=9.0 leanLimit=0.80 impostorLean=1.20 bladeLagSpread=0.10 "
    "bladeFlutter=0.010 crosswindShrink=0.60 swingStraighten=0.70 gustBrightness=0.40 layLight=2.00 rootRoughness=1.50 "
    "farHighlight=0.50 | world wind: speed=5.5m/s strength=0.60 gustSize=10.0m";

void checkNameTable()
{
    bool contiguous = true;
    for (size_t index = 1; index < WIND_RESPONSE_SETTINGS.size(); ++index)
    {
        const size_t before = offsetOf(WIND_RESPONSE_SETTINGS[index - 1].member);
        const size_t here   = offsetOf(WIND_RESPONSE_SETTINGS[index].member);
        if (here != before + sizeof(float)) { std::cout << "      row " << index << " (" << WIND_RESPONSE_SETTINGS[index].name << ") is not 4 bytes after row " << index - 1 << '\n'; }
        contiguous = contiguous && here == before + sizeof(float);
    }
    check(contiguous, "the table's rows are GrassSettings' floats in declaration order: each member 4 bytes after the one before");

    const WorldWindSettings world{ .towardDegrees = 20.0f, .speed = 5.5f, .strength = 0.6f, .gustSize = 10.0f };
    const std::string defaultLine = windResponseLine(GrassSettings{}, world);
    if (defaultLine != EXPECTED_DEFAULT_LINE) { std::cout << "      got: " << defaultLine << '\n'; }
    check(defaultLine == EXPECTED_DEFAULT_LINE, "the \"Log values\" line for default GrassSettings under the Grass demo's default world wind is byte-identical to the recorded output");

    GrassSettings edited;
    float used = -1.0f;
    bool clamped = true;
    const auto applied = applyWindResponse(edited, "gustJitter=0", used, clamped);
    const std::string editedLine = windResponseLine(edited, world);
    check(static_cast<bool>(applied) && used == 0.0f && !clamped && editedLine.find(" gustJitter=0.00 ") != std::string::npos,
          "gustJitter=0 through the table's lookup shows gustJitter=0.00 in the line");

    GrassSettings over;
    check(static_cast<bool>(applyWindResponse(over, "gustJitter=5", used, clamped)) && clamped && used == 0.45f && over.gustJitter == 0.45f,
          "a value past the range is clamped to it and reported");
    GrassSettings bad;
    const auto unknown = applyWindResponse(bad, "nosuch=1", used, clamped);
    const auto malformed = applyWindResponse(bad, "gustJitter=abc", used, clamped);
    const auto missing = applyWindResponse(bad, "gustJitter", used, clamped);
    check(!unknown && std::string(unknown.message()).find("frontSpeed") != std::string::npos && !malformed && !missing &&
          bad.gustJitter == GrassSettings{}.gustJitter, "an unknown name or malformed number fails, lists the names, and changes nothing");

    // Edge cases: each must fail with a message and leave the settings alone.
    const char* const BAD_ASSIGNMENTS[] = { "gustJitter=nan", "gustJitter=inf", "gustJitter=", "=1", "gustJitter=1x", " gustJitter=1", "gustJitter= 1" };
    bool edgeFailuresHold = true;
    for (const char* assignment : BAD_ASSIGNMENTS)
    {
        GrassSettings untouched;
        const auto result = applyWindResponse(untouched, assignment, used, clamped);
        const bool held = !result && !std::string(result.message()).empty() && untouched.gustJitter == GrassSettings{}.gustJitter;
        if (!held) { std::cout << "      bad assignment not refused cleanly: " << assignment << '\n'; }
        edgeFailuresHold = edgeFailuresHold && held;
    }
    check(edgeFailuresHold, "nan, inf, an empty value, an empty name, trailing text and stray spaces all fail and change nothing");

    // Each row's range: a huge value stores its max, a hugely negative one its min, against a hand-written list.
    struct Bounds { const char* name; float min; float max; };
    const Bounds EXPECTED_BOUNDS[] = {
        { "frontSpeed", FRONT_SPEED_RANGE.min, FRONT_SPEED_RANGE.max }, { "gustSpacing", GUST_SPACING_RANGE.min, GUST_SPACING_RANGE.max },
        { "gustJitter", GUST_JITTER_RANGE.min, GUST_JITTER_RANGE.max }, { "gustCrestLength", GUST_CREST_LENGTH_RANGE.min, GUST_CREST_LENGTH_RANGE.max },
        { "gustCrestBend", GUST_CREST_BEND_RANGE.min, GUST_CREST_BEND_RANGE.max }, { "gustOccupancy", GUST_OCCUPANCY_RANGE.min, GUST_OCCUPANCY_RANGE.max },
        { "gustLengthMin", GUST_LENGTH_RANGE.min, GUST_LENGTH_RANGE.max }, { "gustLengthMax", GUST_LENGTH_RANGE.min, GUST_LENGTH_RANGE.max },
        { "frontSizeFloor", FRONT_SIZE_FLOOR_RANGE.min, FRONT_SIZE_FLOOR_RANGE.max }, { "swellWeight", SWELL_WEIGHT_RANGE.min, SWELL_WEIGHT_RANGE.max },
        { "rippleStrength", RIPPLE_STRENGTH_RANGE.min, RIPPLE_STRENGTH_RANGE.max }, { "rippleSpacing", RIPPLE_SPACING_RANGE.min, RIPPLE_SPACING_RANGE.max },
        { "rippleJitter", RIPPLE_JITTER_RANGE.min, RIPPLE_JITTER_RANGE.max }, { "rippleOccupancy", RIPPLE_OCCUPANCY_RANGE.min, RIPPLE_OCCUPANCY_RANGE.max },
        { "rippleBaseline", RIPPLE_BASELINE_RANGE.min, RIPPLE_BASELINE_RANGE.max }, { "springFrequency", SPRING_FREQUENCY_RANGE.min, SPRING_FREQUENCY_RANGE.max },
        { "springDamping", SPRING_DAMPING_RANGE.min, SPRING_DAMPING_RANGE.max }, { "springSpread", SPRING_SPREAD_RANGE.min, SPRING_SPREAD_RANGE.max },
        { "tipLag", TIP_LAG_RANGE.min, TIP_LAG_RANGE.max }, { "steadyLean", STEADY_LEAN_RANGE.min, STEADY_LEAN_RANGE.max },
        { "gustLean", GUST_LEAN_RANGE.min, GUST_LEAN_RANGE.max }, { "dragKnee", DRAG_KNEE_RANGE.min, DRAG_KNEE_RANGE.max },
        { "leanLimit", LEAN_LIMIT_RANGE.min, LEAN_LIMIT_RANGE.max }, { "impostorLean", IMPOSTOR_LEAN_RANGE.min, IMPOSTOR_LEAN_RANGE.max },
        { "bladeLagSpread", BLADE_LAG_SPREAD_RANGE.min, BLADE_LAG_SPREAD_RANGE.max }, { "bladeFlutter", BLADE_FLUTTER_RANGE.min, BLADE_FLUTTER_RANGE.max },
        { "crosswindShrink", CROSSWIND_SHRINK_RANGE.min, CROSSWIND_SHRINK_RANGE.max }, { "swingStraighten", SWING_STRAIGHTEN_RANGE.min, SWING_STRAIGHTEN_RANGE.max },
        { "gustBrightness", GUST_BRIGHTNESS_RANGE.min, GUST_BRIGHTNESS_RANGE.max }, { "layLight", LAY_LIGHT_RANGE.min, LAY_LIGHT_RANGE.max },
        { "rootRoughness", ROOT_ROUGHNESS_RANGE.min, ROOT_ROUGHNESS_RANGE.max }, { "farHighlight", FAR_HIGHLIGHT_RANGE.min, FAR_HIGHLIGHT_RANGE.max },
    };
    bool rangesHold = sizeof(EXPECTED_BOUNDS) / sizeof(EXPECTED_BOUNDS[0]) == WIND_RESPONSE_SETTINGS.size();   // the one hand-kept list of the names
    for (size_t index = 0; rangesHold && index < WIND_RESPONSE_SETTINGS.size(); ++index)
    {
        const WindResponseSetting& row = WIND_RESPONSE_SETTINGS[index];
        GrassSettings high;
        GrassSettings low;
        const bool okHigh = static_cast<bool>(applyWindResponse(high, std::string(row.name) + "=1e30", used, clamped));
        const bool okLow = static_cast<bool>(applyWindResponse(low, std::string(row.name) + "=-1e30", used, clamped));
        const bool same = std::string(row.name) == EXPECTED_BOUNDS[index].name && okHigh && okLow
                          && high.*(row.member) == EXPECTED_BOUNDS[index].max && low.*(row.member) == EXPECTED_BOUNDS[index].min;
        if (!same) { std::cout << "      row " << index << " (" << row.name << ") has the wrong range\n"; }
        rangesHold = rangesHold && same;
    }
    check(rangesHold, "every row stores its own range's max for a huge value and its min for a hugely negative one");
}

} // namespace

int main()
{
    checkNameTable();
    checkHash();
    checkDragBendKnown();
    checkFrontKnownAnswers();
    checkSpringAgainstEquation();
    checkSpringShape();
    checkFrontContinuity();
    checkSoftLimit();
    checkGuards();
    if (g_failures != 0)
    {
        std::cout << g_failures << " checks failed.\n";
        return 1;
    }
    std::cout << "PASS: grass wind contract: the name table, the hash, dragBend, the spring, the fronts, the soft stop and the guards.\n";
    return 0;
}
