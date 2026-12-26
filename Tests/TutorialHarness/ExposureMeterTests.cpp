///========================================================
/// @author Gary Yang
/// @brief  Chapter 59's supplied test: the exposure meter's arithmetic on the CPU, one stage per section
/// @copyright (C) Gary 2026
///========================================================
// The reader raises this as page 2 of the chapter grows the code: 0 before it (one check of the grey the text uses, and
// none of the chapter's code), 1 in section 4 (stops, grey and the bars), 2 in section 6 (the average of a range of bars)
// and 3 in section 7 (settling over time). Every stage from 1 on calls the functions of Shaders/Include/ExposureMath.h,
// the same text the shaders compile. No device is created: what the GPU counts is checked on the panel, not here.
#define PF_TEST_STAGE 0   // raised in sections 4, 6 and 7 of Chapter 59

// Set to 1 to settle by a fixed share of the way each frame instead of settleStops: stage 3 must then fail, because the
// picture settles faster at 144 frames a second than at 30. Set to 2 to average every bar, the darkest and the brightest
// included: stage 2 must then fail. Both break this test's own copy of a step, not your code. Set it back to 0.
#define EXPOSURE_TEST_CONTROL 0

#if PF_TEST_STAGE >= 1
#include "ExposureMath.h"
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

namespace {

int g_failures = 0;
int g_checks   = 0;

void check(bool condition, const char* message)
{
    ++g_checks;
    if (!condition) { ++g_failures; std::cout << "FAIL: " << message << "\n"; }
}

bool closeTo(double a, double b, double tolerance) { return std::abs(a - b) <= tolerance; }

// What the Gradient demo hands the scene target for a colour typed as 0 to 255 (Chapter 09): the sRGB decode.
double decodeSrgb(int level)
{
    const double x = level / 255.0;
    return x <= 0.04045 ? x / 12.92 : std::pow((x + 0.055) / 1.055, 2.4);
}

void stage0()
{
    // Half a bar is a sixteenth of a stop. 118 is the 8-bit grey nearest to 18 %.
    check(std::abs(std::log2(decodeSrgb(118) / 0.18)) < 1.0 / 16.0, "118 of 255 is within half a bar of 18 % grey");
}

#if PF_TEST_STAGE >= 1

using namespace pf::shared;

uint barOf(float luminance) { return barFromStops(stopsFromLuminance(luminance)); }

// ------------------------------------------------------------------------------------------------
// Stage 1 (section 4): stops, grey and the bars
// ------------------------------------------------------------------------------------------------
void stage1()
{
    check(stopsFromLuminance(EXPOSURE_GREY) == 0.0f, "middle grey is exactly 0 stops");
    check(barOf(EXPOSURE_GREY) == 64u && stopsFromBar(64u) == 0.0f, "grey falls in bar 64, whose centre is exactly 0 stops");
    check(barOf(static_cast<float>(decodeSrgb(118))) == 64u, "the Gradient demo's 118 falls in the same bar");

    check(closeTo(stopsFromLuminance(2.0f * EXPOSURE_GREY), 1.0, 1e-6), "twice as bright is one stop up");
    check(closeTo(stopsFromLuminance(0.25f * EXPOSURE_GREY), -2.0, 1e-6), "a quarter as bright is two stops down");
    check(barOf(2.0f * EXPOSURE_GREY) == 72u && barOf(0.5f * EXPOSURE_GREY) == 56u, "a stop is eight bars");

    bool near = true, rising = true;
    uint previous = 0u;
    for (float stops = -8.0f; stops <= 7.875f; stops += 0.001f)
    {
        const uint bar = barFromStops(stops);
        near     = near && std::abs(stopsFromBar(bar) - stops) <= 1.0f / 16.0f + 1e-5f;
        rising   = rising && bar >= previous;
        previous = bar;
    }
    check(near, "every brightness from -8 to +7.9 stops is within half a bar of its bar's centre");
    check(rising, "a brighter pixel never falls in a darker bar");

    // A broken or extreme pixel must still land in the array.
    check(barOf(0.0f) == 0u && barOf(-1.0f) == 0u, "black and a negative value go to the darkest bar");
    check(barOf(65504.0f) == 127u, "the brightest value the scene target holds goes to the last bar");
    check(barOf(std::numeric_limits<float>::infinity()) == 127u, "infinity goes to the last bar");
    check(barOf(std::numeric_limits<float>::quiet_NaN()) < 128u, "a NaN lands inside the array");
}

#endif   // PF_TEST_STAGE >= 1

#if PF_TEST_STAGE >= 2

// ------------------------------------------------------------------------------------------------
// Stage 2 (section 6): the average of a range of bars
// ------------------------------------------------------------------------------------------------
using Bars = std::array<uint, EXPOSURE_BAR_COUNT>;

float average(Bars bars, float lowShare, float highShare)
{
#if EXPOSURE_TEST_CONTROL == 2
    lowShare = 0.0f; highShare = 1.0f;
#endif
    return averageStops(bars.data(), lowShare, highShare);
}

// The same number the slow way: write every pixel's bar centre down in order, dark to bright, and average the ones
// between the two shares. The two pixels the ends fall in count for the part inside.
double averageBySorting(const Bars& bars, double lowShare, double highShare)
{
    std::vector<double> sorted;
    for (uint i = 0u; i < EXPOSURE_BAR_COUNT; ++i) { sorted.insert(sorted.end(), bars[i], stopsFromBar(i)); }
    const double low = lowShare * double(sorted.size()), high = highShare * double(sorted.size());
    double sum = 0.0, counted = 0.0;
    for (size_t i = 0; i < sorted.size(); ++i)
    {
        const double inside = std::max(std::min(double(i + 1), high) - std::max(double(i), low), 0.0);
        sum     += inside * sorted[i];
        counted += inside;
    }
    return counted > 0.0 ? sum / counted : 0.0;
}

void stage2()
{
    // A plain picture: every pixel in one bar, whatever the range.
    bool plain = true;
    for (uint bar = 0u; bar < EXPOSURE_BAR_COUNT; ++bar)
    {
        Bars bars{};
        bars[bar] = 1920u * 1080u;
        plain = plain && closeTo(average(bars, 0.4f, 0.9f), stopsFromBar(bar), 1e-5);
    }
    check(plain, "a plain picture's average is its own bar's centre");
    Bars grey{};
    grey[64] = 1280u * 720u;
    check(average(grey, 0.4f, 0.9f) == 0.0f, "a plain grey picture averages exactly 0 stops");
    check(average(Bars{}, 0.4f, 0.9f) == 0.0f, "no pixels at all average 0, not a NaN");

    // Section 6's picture on paper: 100 pixels in eight bars, a stop apart from -4 to +3.
    Bars paper{};
    const std::array<uint, 8> counts{ 30u, 5u, 10u, 20u, 15u, 10u, 6u, 4u };
    for (size_t i = 0; i < counts.size(); ++i) { paper[32u + 8u * i] = counts[i]; }
    check(closeTo(average(paper, 0.4f, 0.9f), -0.4, 1e-5), "the text's hundred pixels average -0.4 stops from 40 to 90 %");
    check(closeTo(average(paper, 0.0f, 1.0f), -1.41, 1e-5), "and -1.41 stops when every pixel counts");

    // What is left out does not matter: the darkest 40 % and the brightest 10 % can be anything.
    Bars lamp = paper;
    lamp[88] = 0u; lamp[127] += 4u;       // the four brightest pixels become a lamp
    lamp[32] = 0u; lamp[0] += 30u;        // the thirty darkest become black
    check(closeTo(average(lamp, 0.4f, 0.9f), average(paper, 0.4f, 0.9f), 1e-5), "a brighter lamp and a blacker backdrop change nothing");
    check(average(lamp, 0.0f, 1.0f) < average(paper, 0.0f, 1.0f) - 0.5f, "though they do move the average of every pixel");

    // Against the slow way, on pictures nobody chose.
    std::mt19937 random(59);
    bool same = true;
    for (int picture = 0; picture < 200; ++picture)
    {
        Bars bars{};
        const uint used = 1u + random() % 40u;
        for (uint i = 0u; i < used; ++i) { bars[random() % 128u] += random() % 400u; }
        const float low  = float(random() % 80u) / 100.0f;
        const float high = float(81u + random() % 20u) / 100.0f;
        same = same && closeTo(average(bars, low, high), averageBySorting(bars, low, high), 2e-3);
    }
    check(same, "200 random pictures average the same as their pixels written down in order");
    check(average(paper, 0.9f, 0.4f) == 0.0f, "a range that ends before it starts counts nothing");
}

#endif   // PF_TEST_STAGE >= 2

#if PF_TEST_STAGE >= 3

// ------------------------------------------------------------------------------------------------
// Stage 3 (section 7): settling over time
// ------------------------------------------------------------------------------------------------
float settle(float stops, float target, float seconds)
{
#if EXPOSURE_TEST_CONTROL == 1
    (void)seconds;
    return stops + (target - stops) * 0.05f;
#else
    return settleStops(stops, target, seconds);
#endif
}

float settleFor(float stops, float target, float duration, int framesPerSecond)
{
    const int frames = static_cast<int>(std::lround(duration * float(framesPerSecond)));
    for (int i = 0; i < frames; ++i) { stops = settle(stops, target, 1.0f / float(framesPerSecond)); }
    return stops;
}

void stage3()
{
    // The same half second, cut into 15, 30 and 72 frames.
    const float slow = settleFor(0.0f, 2.0f, 0.5f, 30), fast = settleFor(0.0f, 2.0f, 0.5f, 144);
    check(closeTo(slow, fast, 1e-4), "half a second settles as far at 30 frames a second as at 144");
    check(closeTo(slow, settleFor(0.0f, 2.0f, 0.5f, 60), 1e-4), "and at 60");
    check(closeTo(slow, 2.0 * (1.0 - std::exp(-0.75)), 1e-4), "up: e^-0.75 of the way is left after half a second");
    check(closeTo(settleFor(2.0f, 0.0f, 0.5f, 30), 2.0 * std::exp(-1.5), 1e-4), "down is twice as fast: e^-1.5 is left");

    check(settle(1.25f, -2.0f, 0.0f) == 1.25f, "no time, no step");
    check(settle(0.5f, 0.5f, 0.1f) == 0.5f, "at the target it stays there");
    bool within = true;
    for (const float seconds : { 0.001f, 0.0167f, 0.1f, 1.0f, 60.0f })
    {
        const float up = settle(-1.0f, 2.0f, seconds), down = settle(2.0f, -1.0f, seconds);
        within = within && up > -1.0f && up <= 2.0f && down < 2.0f && down >= -1.0f;
    }
    check(within, "no step, however long, passes the target");
    check(closeTo(settleFor(-3.0f, 2.0f, 4.0f, 60), 2.0, 0.02), "five stops up are all but done in four seconds");
}

#endif   // PF_TEST_STAGE >= 3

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
    if (g_failures != 0)
    {
        std::cout << g_failures << " of " << g_checks << " checks failed, stage " << PF_TEST_STAGE << ".\n";
        return 1;
    }
    std::cout << "PASS: exposure meter, stage " << PF_TEST_STAGE << " (" << g_checks << " checks)\n";
    return 0;
}
