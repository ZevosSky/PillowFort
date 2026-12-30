///========================================================
/// @author Gary Yang
/// @brief  Chapter 56's supplied test: the plants' wind on the CPU, one stage per section
/// @copyright (C) Gary 2026
///========================================================
// The reader raises this as the chapter grows the code: 1 in section 1 (the fronts become the world wind's), 2 in section 2
// (a tree bends from its foot: the root-pinned bend, the distances where the wind stops, and the one height a species'
// materials share), 3 in section 3 (the branch's sway, the leaves' flutter and the materials that take them), 4 in section 4
// (the understory's margin), 5 in section 5 (the trees' and the casters' margins), 6 in section 6 (the instance record the lean
// pass writes), 7 in section 7 (the clouds' offset from the wind), and one stage for each later section that adds something
// the test can check. Everything that names a type or a header a section adds is compiled only from that stage, so this file
// builds at stage 0 with none of the chapter's code. No device is created.
#define PF_TEST_STAGE 0   // raised in each section of Chapter 56

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <map>
#include <string>
#include <utility>
#include <vector>

#if PF_TEST_STAGE >= 1
#include "PillowFort/Demos/Grass/GrassField.h"
#include "PillowFort/VulkanGraphics/FrameData.h"
#include "PillowFort/VulkanGraphics/WorldWind.h"
#endif
#if PF_TEST_STAGE >= 2
#include "PillowFort/Demos/Horizon/ImpostorMath.h"   // TREE_MESH_ENTER
#include "PillowFort/Demos/Horizon/PlantWindTable.h"   // speciesWindHeight, plantMaterialWind
#include "PlantWindSource.h"
#endif
#if PF_TEST_STAGE >= 6
#include "PillowFort/VulkanGraphics/SceneRenderer.h"   // makeInstanceRecord, MaterialWind
#endif

namespace {

int g_failures = 0;
int g_checks = 0;

[[maybe_unused]] void check(bool condition, const char* message)   // unused at stage 0
{
    ++g_checks;
    if (!condition) { ++g_failures; std::cout << "FAIL: " << message << "\n"; }
}

#if PF_TEST_STAGE >= 1

using namespace pf;
using vulkan_graphics::WorldWind;
using vulkan_graphics::WorldWindSettings;
using vulkan_graphics::WorldWindState;

// ------------------------------------------------------------------------------------------------
// Stage 1 (section 1): a front is a fact of the island
// ------------------------------------------------------------------------------------------------
static_assert(sizeof(shared::WindFronts) == 64, "the fronts are 64 bytes, as the shader reads them");
// At least: a later chapter may append to the block, and moves nothing in it.
static_assert(sizeof(shared::FrameData) >= (PF_TEST_STAGE >= 2 ? 544 : 512) && offsetof(shared::FrameData, windFronts) == 448,
              "FrameData carries the fronts at 448, after the wind (and from section 2 the plants' block at 512, to 544)");
static_assert(sizeof(demos::grass::GrassParameters) == 720, "the grass's block stays 720 bytes");

// The thirteen fronts, by hand: the one place this test names them, with the ends of each range. A row whose range is
// wrong is SettingRowsTests' to find; this list is what Publish's clamp is checked against.
struct Front
{
    const char* name;
    float WorldWindSettings::* member;
    float shared::WindFronts::* field;
    float min, max;
};

const Front FRONTS[] = {
    { "frontSpeed",       &WorldWindSettings::frontSpeed,       &shared::WindFronts::frontSpeed,       0.3f, 2.0f },
    { "gustSpacing",      &WorldWindSettings::gustSpacing,      &shared::WindFronts::gustSpacing,      6.0f, 60.0f },
    { "gustJitter",       &WorldWindSettings::gustJitter,       &shared::WindFronts::gustJitter,       0.0f, 0.45f },
    { "gustCrestLength",  &WorldWindSettings::gustCrestLength,  &shared::WindFronts::gustCrestLength,  4.0f, 80.0f },
    { "gustCrestBend",    &WorldWindSettings::gustCrestBend,    &shared::WindFronts::gustCrestBend,    0.0f, 0.6f },
    { "gustOccupancy",    &WorldWindSettings::gustOccupancy,    &shared::WindFronts::gustOccupancy,    0.0f, 1.0f },
    { "gustLengthMin",    &WorldWindSettings::gustLengthMin,    &shared::WindFronts::gustLengthMin,    0.5f, 30.0f },
    { "gustLengthMax",    &WorldWindSettings::gustLengthMax,    &shared::WindFronts::gustLengthMax,    0.5f, 30.0f },
    { "frontSizeFloor",   &WorldWindSettings::frontSizeFloor,   &shared::WindFronts::frontSizeFloor,   0.0f, 1.0f },
    { "rippleSpacing",    &WorldWindSettings::rippleSpacing,    &shared::WindFronts::rippleSpacing,    2.0f, 12.0f },
    { "rippleJitter",     &WorldWindSettings::rippleJitter,     &shared::WindFronts::rippleJitter,     0.0f, 0.45f },
    { "rippleOccupancy",  &WorldWindSettings::rippleOccupancy,  &shared::WindFronts::rippleOccupancy,  0.0f, 1.0f },
    { "rippleBaseline",   &WorldWindSettings::rippleBaseline,   &shared::WindFronts::rippleBaseline,   0.0f, 1.0f },
};

bool sameBits(const void* a, const void* b, size_t size) { return std::memcmp(a, b, size) == 0; }

WorldWindSettings coast() { return { .towardDegrees = -90.0f, .speed = 5.5f, .strength = 0.6f, .gustSize = 15.0f }; }

// The published value of one front, after one Configure of `settings`.
shared::WindFronts published(const WorldWindSettings& settings, bool& accepted)
{
    WorldWind wind;
    accepted = static_cast<bool>(wind.Configure(settings));
    return wind.State().fronts;
}

// Chapter 53's packed grass block for the defaults, under the coast's wind after ten seconds of drift, as 720 bytes of hex:
// captured from the reference tree before Chapter 56 touched it, by the same call this test makes.
const char* const GOLDEN_GRASS_720 =
    "209ea03c7263503dc736243c0000803fae82813ebe96c23ed3b3723d0000803fd3b3723d7263503db4d3c83c0000803f"
    "9a99993f0000204200000000000000000000000000000000000000000000000000000000000000000000000000000000"
    "000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000"
    "000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000"
    "3333b33e295c0f3dcdcccc3dcdcccc3d3333333fae47613d6666e63e0000003f0000804028000000400d0300c0270900"
    "000040410000804000002041000048429a99193e0ad7a33d00004842020000000000803f000000000000000000000000"
    "000000000000803f000000000000000000000000000000000000803f000000000000000000000000000000000000803f"
    "00000000000000000000000000000000bd5ee53ef54daf3ef53bb63d0000803f000080bf2ebd3b3301005cc294562136"
    "000000000000000000000000cdcccc3e0000b0409a99193f000070410000000000000000000000000000c03f3333b33e"
    "9a99193fcdcccc3e0000003f9a99193f0000003f0000803ff628dc3e0ad7a33d9a99993e0000c841000000000000803f"
    "0000000000000000000000000000000000000042000040410000803f0000000000000000000000000000000000000000"
    "000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000"
    "a08601000000803f01000000010000000000803f000088416666e63e00008041cdcccc3e3333733f000040400000c040"
    "9a99193e3333b33ecdcc4c3e000070406666e63ecdcc0c3fcdcc4c3ecdcc4c3fcdcc4c3e9a99193e0000803e3333b33e"
    "0000c03f00001041cdcc4c3f9a99993fcdcccc3d0ad7233c9a99193f3333333fcdcccc3e000000400000c03f0000003f";

std::vector<unsigned char> goldenBytes()
{
    std::vector<unsigned char> bytes;
    const std::string text = GOLDEN_GRASS_720;
    for (size_t at = 0; at + 1 < text.size(); at += 2)
    {
        bytes.push_back(static_cast<unsigned char>(std::stoi(text.substr(at, 2), nullptr, 16)));
    }
    return bytes;
}

// Prints where a packed block first differs from the golden: the byte offset and, when a wind-response row owns that
// float, its GrassParameters field. A mismatch here means the earlier chapters' arithmetic differs from the reference's.
void reportFirstDifference(const demos::grass::GrassParameters& packed, const std::vector<unsigned char>& golden)
{
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&packed);
    for (size_t at = 0; at < golden.size() && at < sizeof(packed); ++at)
    {
        if (bytes[at] == golden[at]) { continue; }
        std::string field = "no wind-response row's field (a front float, a vertex-setting or a padding word)";
        for (const auto& row : demos::grass::WIND_RESPONSE_SETTINGS)
        {
            if (row.field == nullptr) { continue; }
            const size_t offset = static_cast<size_t>(reinterpret_cast<const char*>(&(packed.*(row.field))) - reinterpret_cast<const char*>(&packed));
            if (at >= offset && at < offset + sizeof(float)) { field = std::string("GrassParameters::") + row.name; break; }
        }
        std::cout << "  first differing byte: offset " << at << " (" << field << "), got " << std::hex << static_cast<int>(bytes[at])
                  << ", recorded " << static_cast<int>(golden[at]) << std::dec << "\n";
        return;
    }
}

// The defaults, packed by the real PackParameters, with `settings` for the world wind (the coast's, drifted ten seconds).
demos::grass::GrassParameters packedUnder(const WorldWindSettings& settings, bool& accepted)
{
    WorldWind wind;
    accepted = static_cast<bool>(wind.Configure(coast()));   // the wind the grass is given
    const bool second = static_cast<bool>(wind.Configure(settings));   // a bad value is turned away, and the first stays
    accepted = accepted && second;
    for (int frame = 0; frame < 600; ++frame) { wind.Advance(1.0f / 60.0f); }
    demos::grass::GrassField field;
    demos::grass::GrassFrame frame{};
    frame.wind = wind.State();
    return field.PackParameters(demos::grass::GrassSettings{}, frame);
}

// Chapter 56 section 1: the fronts' frame pivots about the viewer. A point's coordinates in the fronts' pattern, as a reader forms
// them from the published floats: frame = point - frontSpeed * (offset + correction), then along and across.
struct PatternCoords
{
    double along;
    double across;
};

PatternCoords patternCoords(const WorldWindState& state, glm::dvec2 point)
{
    const double s = static_cast<double>(state.fronts.frontSpeed);
    const glm::dvec2 travel{ static_cast<double>(state.direction.z) + static_cast<double>(state.fronts.travelCorrectionX),
                             static_cast<double>(state.direction.w) + static_cast<double>(state.fronts.travelCorrectionY) };
    const glm::dvec2 frame = point - s * travel;
    const glm::dvec2 along{ static_cast<double>(state.direction.x), static_cast<double>(state.direction.y) };
    const glm::dvec2 across{ -along.y, along.x };
    return { glm::dot(frame, along), glm::dot(frame, across) };
}

double armLength(const WorldWindState& state, glm::dvec2 point)
{
    const double s = static_cast<double>(state.fronts.frontSpeed);
    return glm::length(point - s * glm::dvec2(static_cast<double>(state.direction.z) + state.fronts.travelCorrectionX,
                                              static_cast<double>(state.direction.w) + state.fronts.travelCorrectionY));
}

// The angle the published direction turned between two states, from the floats, in double.
double publishedTurn(const WorldWindState& before, const WorldWindState& after)
{
    const double ox = before.direction.x, oy = before.direction.y, nx = after.direction.x, ny = after.direction.y;
    return std::atan2(ox * ny - oy * nx, ox * nx + oy * ny);
}

WorldWindSettings turning(float speed, float toward)
{
    return { .towardDegrees = toward, .speed = speed, .strength = 0.6f, .gustSize = 15.0f, .turnRate = 30.0f };
}

// A wind that has blown toward -90 for 30 frames with the pivot set (so it is active), then told to blow toward `to`.
void startTurn(WorldWind& wind, float speed, float to, bool setPivot, glm::vec2 pivot)
{
    wind.Configure(turning(speed, -90.0f));
    for (int frame = 0; frame < 30; ++frame)
    {
        if (setPivot) { wind.SetPivot(pivot); }
        wind.Advance(1.0f / 60.0f);
    }
    wind.Configure(turning(speed, to));
}

double ulpOf(double magnitude)
{
    const float m = static_cast<float>(std::abs(magnitude));
    return static_cast<double>(std::nextafter(m, std::numeric_limits<float>::infinity()) - m);
}

void stage1Pivot()
{
    const glm::vec2 camera{ -380.0f, 700.0f };

    // 1. No turn: the correction is 0 and the published state is bit-equal to a wind with no pivot ever set.
    {
        WorldWind withPivot;
        WorldWind noPivot;
        withPivot.Configure(turning(5.5f, -90.0f));
        noPivot.Configure(turning(5.5f, -90.0f));
        bool equal = true;
        for (int frame = 0; frame < 600; ++frame)
        {
            withPivot.SetPivot(camera + glm::vec2(0.01f * static_cast<float>(frame), 0.0f));   // a walking viewer
            withPivot.Advance(1.0f / 60.0f);
            noPivot.Advance(1.0f / 60.0f);
            equal = equal && sameBits(&withPivot.State(), &noPivot.State(), sizeof(WorldWindState));
        }
        check(equal && withPivot.TravelCorrection() == glm::dvec2(0.0) && withPivot.State().fronts.travelCorrectionX == 0.0f &&
              withPivot.State().fronts.travelCorrectionY == 0.0f,
              "without a turn the correction stays exactly 0 and the state is bit-equal to a wind with no pivot");
        // planted control: a turn does move it
        WorldWind turned;
        startTurn(turned, 5.5f, 97.0f, true, camera);
        for (int frame = 0; frame < 100; ++frame)
        {
            turned.SetPivot(camera);
            turned.Advance(1.0f / 60.0f);
        }
        check(turned.TravelCorrection() != glm::dvec2(0.0), "control: across a turn the correction is not 0, so the check above can see it");
    }

    // 2. No pivot ever set: the correction stays exactly 0 through a whole turn (today's pivot).
    {
        WorldWind wind;
        startTurn(wind, 5.5f, 97.0f, false, camera);
        for (int frame = 0; frame < 400; ++frame) { wind.Advance(1.0f / 60.0f); }
        check(wind.TravelCorrection() == glm::dvec2(0.0) && wind.State().fronts.travelCorrectionX == 0.0f &&
              wind.State().fronts.travelCorrectionY == 0.0f && wind.State().direction.x > 0.99f,
              "with no pivot ever set the correction is exactly 0 through a 187 degree turn");
    }

    // 3 and 4. Across every turn frame: the pivot's coordinates are continuous (in a moving wind, less the carry), and a
    // foot D away sweeps D x dtheta. Controls: R's sense flipped; no correction.
    for (const float speed : { 0.0f, 5.5f })
    {
        WorldWind wind;
        startTurn(wind, speed, 97.0f, true, camera);
        double worstJump = 0.0, bestFlipped = 1.0e300, bestNone = 1.0e300;
        double worstSweep[3] = { 0.0, 0.0, 0.0 };
        const double distances[3] = { 20.0, 100.0, 300.0 };
        int turnFrames = 0;
        bool finite = true;
        for (int frame = 0; frame < 400; ++frame)
        {
            const WorldWindState before = wind.State();
            wind.SetPivot(camera);
            wind.Advance(1.0f / 60.0f);
            const WorldWindState after = wind.State();
            finite = finite && std::isfinite(after.fronts.travelCorrectionX) && std::isfinite(after.fronts.travelCorrectionY);
            const double dtheta = publishedTurn(before, after);
            if (dtheta == 0.0) { continue; }
            ++turnFrames;
            const glm::dvec2 p(camera);
            const double s = static_cast<double>(after.fronts.frontSpeed);
            const double carry = s * static_cast<double>(speed) * (1.0 / 60.0);
            const PatternCoords a = patternCoords(before, p);
            const PatternCoords b = patternCoords(after, p);
            const double tol = 1.0e-3 + armLength(after, p) * 4.0e-7;
            worstJump = std::max(worstJump, std::max(std::abs(b.along - (a.along - carry)), std::abs(b.across - a.across)) / tol);
            // control: the same step with R's sense flipped (the correction a wrong sign would publish)
            const glm::dvec2 F = s * glm::dvec2(static_cast<double>(before.direction.z) + before.fronts.travelCorrectionX,
                                                static_cast<double>(before.direction.w) + before.fronts.travelCorrectionY) +
                                 carry * glm::dvec2(before.direction.x, before.direction.y);
            const glm::dvec2 arm = p - F;
            const double c = std::cos(-dtheta), sn = std::sin(-dtheta);
            const glm::dvec2 Fflip = p - glm::dvec2(c * arm.x - sn * arm.y, sn * arm.x + c * arm.y);
            WorldWindState fake = after;
            const glm::dvec2 corr = Fflip / s - glm::dvec2(after.direction.z, after.direction.w);
            fake.fronts.travelCorrectionX = static_cast<float>(corr.x);
            fake.fronts.travelCorrectionY = static_cast<float>(corr.y);
            const PatternCoords f = patternCoords(fake, p);
            bestFlipped = std::min(bestFlipped, std::max(std::abs(f.along - (a.along - carry)), std::abs(f.across - a.across)) / tol);
            WorldWindState none = after;
            none.fronts.travelCorrectionX = none.fronts.travelCorrectionY = 0.0f;
            const PatternCoords n = patternCoords(none, p);
            bestNone = std::min(bestNone, std::max(std::abs(n.along - (a.along - carry)), std::abs(n.across - a.across)) / tol);
            for (int k = 0; k < 3 && speed == 0.0f; ++k)
            {
                const glm::dvec2 foot = p + glm::dvec2(distances[k], 0.0);
                const PatternCoords fa = patternCoords(before, foot);
                const PatternCoords fb = patternCoords(after, foot);
                const double moved = std::hypot(fb.along - fa.along, fb.across - fa.across);
                worstSweep[k] = std::max(worstSweep[k], std::abs(moved / (distances[k] * std::abs(dtheta)) - 1.0));
            }
        }
        std::cout << "speed " << speed << ": " << turnFrames << " turn frames, worst pivot jump " << worstJump
                  << " tolerances; flipped sense at best " << bestFlipped << ", no correction at best " << bestNone
                  << "; sweep error 20/100/300 m " << worstSweep[0] << " / " << worstSweep[1] << " / " << worstSweep[2] << "\n";
        check(turnFrames > 300 && finite, "the guided turn has its 300+ frames and the correction stays finite");
        check(worstJump <= 1.0, "across a turn the pivot's along and across coordinates do not move");
        check(bestFlipped > 10.0, "control: with R's sense flipped the pivot jumps tens of tolerances, so the check sees a sign error");
        check(bestNone > 10.0, "control: with no correction the pivot jumps tens of tolerances, so the check sees today's pivot");
        if (speed == 0.0f)
        {
            check(worstSweep[0] < 0.02 && worstSweep[1] < 0.02 && worstSweep[2] < 0.02,
                  "a foot 20, 100 and 300 m from the pivot sweeps D x dtheta (within 2 per cent)");
        }
    }
    // Control for the sweep: with no pivot, a foot 20 m from the camera sweeps its distance from the origin, not 20 m.
    {
        WorldWind wind;
        startTurn(wind, 0.0f, 97.0f, false, camera);
        const glm::dvec2 foot = glm::dvec2(camera) + glm::dvec2(20.0, 0.0);
        const WorldWindState before = wind.State();
        wind.Advance(1.0f / 60.0f);
        const WorldWindState after = wind.State();
        const PatternCoords fa = patternCoords(before, foot), fb = patternCoords(after, foot);
        const double moved = std::hypot(fb.along - fa.along, fb.across - fa.across);
        check(moved > 20.0 * 20.0 * std::abs(publishedTurn(before, after)),
              "control: with no pivot a foot 20 m away sweeps far more than D x dtheta (today's pivot)");
    }

#if PF_TEST_STAGE >= 7   // needs WorldWind::Offset(), the double sum of the travel, which section 7 adds
    // 5. A pivot 10 km away, 1000 turns: the correction stays finite and the published float's error at the pivot has a bound.
    {
        const glm::vec2 farPivot{ 10000.0f, 0.0f };
        WorldWindSettings settings = turning(5.5f, 0.0f);
        settings.turnRate = 180.0f;
        WorldWind wind;
        wind.Configure(settings);
        for (int frame = 0; frame < 30; ++frame)
        {
            wind.SetPivot(farPivot);
            wind.Advance(1.0f / 60.0f);
        }
        double worstError = 0.0, largestCorrection = 0.0, largestTravel = 0.0;
        bool finite = true;
        int turned = 0;
        const int frames = 1000 * 120;   // 3 degrees a frame: 120 frames a turn
        for (int frame = 0; frame < frames; ++frame)
        {
            // The wanted direction stays 90 degrees ahead of the wind, so it never arrives and keeps turning.
            WorldWindSettings next = settings;
            const float now = vulkan_graphics::blowsTowardDegrees(glm::vec2(wind.State().direction.x, wind.State().direction.y));
            next.towardDegrees = std::fmod(now + 90.0f + 540.0f, 360.0f) - 180.0f;
            wind.Configure(next);
            wind.SetPivot(farPivot);
            const WorldWindState before = wind.State();
            wind.Advance(1.0f / 60.0f);
            const WorldWindState& state = wind.State();
            if (publishedTurn(before, state) != 0.0) { ++turned; }
            finite = finite && std::isfinite(state.fronts.travelCorrectionX) && std::isfinite(state.fronts.travelCorrectionY);
            // the reader's own float arithmetic at the pivot, against the double the owner holds
            const float s = state.fronts.frontSpeed;
            const glm::vec2 t(state.direction.z, state.direction.w);
            const glm::vec2 c(state.fronts.travelCorrectionX, state.fronts.travelCorrectionY);
            const glm::vec2 read = farPivot - s * (t + c);
            const glm::dvec2 truth = glm::dvec2(farPivot) - static_cast<double>(s) * (wind.Offset() + wind.TravelCorrection());
            worstError = std::max(worstError, std::max(std::abs(static_cast<double>(read.x) - truth.x), std::abs(static_cast<double>(read.y) - truth.y)));
            largestCorrection = std::max(largestCorrection, std::max(std::abs(wind.TravelCorrection().x), std::abs(wind.TravelCorrection().y)));
            largestTravel = std::max(largestTravel, std::max(std::abs(wind.Offset().x), std::abs(wind.Offset().y)));
        }
        // Worst case, term by term (half an ulp each, front speed at most 1 here): the float of the offset, of the
        // correction, their sum, the product with the front speed, and the subtraction from the pivot.
        const double sum = largestTravel + largestCorrection;
        const double bound = 0.5 * (ulpOf(largestTravel) + ulpOf(largestCorrection) + ulpOf(sum) + ulpOf(sum) + ulpOf(10000.0 + sum));
        std::cout << "pivot 10 km away, " << frames << " frames, " << turned << " of them turning: largest |correction| " << largestCorrection
                  << " m, largest |offset| " << largestTravel << " m, worst reader error at the pivot " << worstError
                  << " m, derived bound " << bound << " m\n";
        check(finite && turned > frames * 9 / 10, "the correction stays finite over 1000 turns with a pivot 10 km away");
        check(worstError <= bound, "the published float's error at a pivot 10 km away stays under the derived bound");
        check(bound < 0.5, "and the bound is under half a metre at 10 km after 1000 turns");
        check(worstError > 0.01 * bound, "control: the error is above a hundredth of the bound, so the comparison has teeth");
    }

#endif

    // 6. Moving the pivot in the middle of a turn changes no published value on that frame; the next turn step uses it.
    {
        WorldWind a, b;
        startTurn(a, 5.5f, 97.0f, true, camera);
        startTurn(b, 5.5f, 97.0f, true, camera);
        for (int frame = 0; frame < 100; ++frame)
        {
            a.SetPivot(camera);
            b.SetPivot(camera);
            a.Advance(1.0f / 60.0f);
            b.Advance(1.0f / 60.0f);
        }
        const glm::vec2 elsewhere{ 2339.0f, 1041.0f };   // a bookmark jump
        a.SetPivot(camera);
        b.SetPivot(elsewhere);
        a.Advance(1.0f / 60.0f);
        b.Advance(1.0f / 60.0f);
        check(sameBits(&a.State(), &b.State(), sizeof(WorldWindState)), "moving the pivot mid-turn changes no published value on that frame");
        a.SetPivot(camera);
        b.SetPivot(elsewhere);
        a.Advance(1.0f / 60.0f);
        b.Advance(1.0f / 60.0f);
        check(!sameBits(&a.State(), &b.State(), sizeof(WorldWindState)),
              "control: the next turn step does use the new pivot, so the two winds then differ");
    }

    // 7. A non-finite pivot is ignored: the wind keeps the last finite one, and the correction stays finite.
    {
        WorldWind a;
        WorldWind b;
        startTurn(a, 5.5f, 97.0f, true, camera);
        startTurn(b, 5.5f, 97.0f, true, camera);
        const float nan = std::numeric_limits<float>::quiet_NaN();
        const float inf = std::numeric_limits<float>::infinity();
        bool equal = true;
        for (int frame = 0; frame < 100; ++frame)
        {
            a.SetPivot(camera);
            b.SetPivot(camera);
            b.SetPivot(frame % 2 == 0 ? glm::vec2(nan, camera.y) : glm::vec2(camera.x, -inf));
            a.Advance(1.0f / 60.0f);
            b.Advance(1.0f / 60.0f);
            equal = equal && sameBits(&a.State(), &b.State(), sizeof(WorldWindState));
        }
        check(equal && std::isfinite(b.State().fronts.travelCorrectionX) && std::isfinite(b.State().fronts.travelCorrectionY),
              "a non-finite pivot is ignored: the wind keeps the last finite one and the correction stays finite");
    }
}
void stage1()
{
    // Publish owns the clamp: a value past either end of its range reaches the readers at the end.
    {
        bool allClamped = true;
        for (const Front& front : FRONTS)
        {
            for (const float value : { front.max * 100.0f + 1.0f, front.min - 1000.0f })
            {
                WorldWindSettings settings = coast();
                settings.*(front.member) = value;
                bool accepted = false;
                const shared::WindFronts fronts = published(settings, accepted);
                float expected = value > front.max ? front.max : front.min;
                if (std::string(front.name) == "gustLengthMax" && value < front.min) { expected = settings.gustLengthMin; }   // the crossed rule
                const bool held = accepted && fronts.*(front.field) == expected;
                if (!held) { std::cout << "      " << front.name << " = " << value << " published " << fronts.*(front.field) << ", wanted " << expected << "\n"; }
                allClamped = allClamped && held;
            }
        }
        check(allClamped, "each of the 13 fronts is held at the end of its range by Publish, not by its reader");
    }

    // A value inside its range goes through bit for bit.
    {
        WorldWindSettings settings = coast();
        float step = 0.2f;
        for (const Front& front : FRONTS)
        {
            settings.*(front.member) = front.min + (front.max - front.min) * step;
            step += 0.05f;
        }
        settings.gustLengthMin = 4.0f;   // the pair in order: the minimum below the maximum
        settings.gustLengthMax = 9.0f;
        bool accepted = false;
        const shared::WindFronts fronts = published(settings, accepted);
        bool same = accepted;
        for (const Front& front : FRONTS)
        {
            const float want = settings.*(front.member);
            same = same && sameBits(&(fronts.*(front.field)), &want, sizeof(float));
        }
        check(same, "an in-range value is published unchanged, bit for bit");
        check(fronts.travelCorrectionX == 0.0f && fronts.travelCorrectionY == 0.0f && fronts.padding2 == 0.0f, "the block's padding float and the travel correction are 0 before any turn");
    }

    // The longest push is never shorter than the shortest.
    {
        bool allOrdered = true;
        const std::pair<float, float> pairs[] = { { 20.0f, 5.0f }, { 29.0f, 1.0f }, { 40.0f, 5.0f }, { 3.0f, 3.0f }, { 0.0f, 0.0f } };
        for (const auto& pair : pairs)
        {
            WorldWindSettings settings = coast();
            settings.gustLengthMin = pair.first;
            settings.gustLengthMax = pair.second;
            bool accepted = false;
            const shared::WindFronts fronts = published(settings, accepted);
            allOrdered = allOrdered && accepted && fronts.gustLengthMax >= fronts.gustLengthMin;
        }
        WorldWindSettings crossed = coast();
        crossed.gustLengthMin = 20.0f;
        crossed.gustLengthMax = 5.0f;
        bool accepted = false;
        const shared::WindFronts fronts = published(crossed, accepted);
        check(allOrdered && fronts.gustLengthMin == 20.0f && fronts.gustLengthMax == 20.0f,
              "a crossed pair (min 20, max 5) is published as 20 and 20: the longest gust is never shorter than the shortest");
    }

    // A non-finite value of any of the 13 is turned away, as the wind's own six are, and the wind keeps what it had.
    {
        const float nan = std::numeric_limits<float>::quiet_NaN();
        const float infinity = std::numeric_limits<float>::infinity();
        bool allRefused = true;
        for (const Front& front : FRONTS)
        {
            for (const float value : { nan, infinity, -infinity })
            {
                WorldWind wind;
                allRefused = allRefused && static_cast<bool>(wind.Configure(coast()));
                wind.Advance(1.0f);
                const WorldWindState kept = wind.State();
                WorldWindSettings settings = coast();
                settings.*(front.member) = value;
                allRefused = allRefused && !wind.Configure(settings) && sameBits(&wind.State(), &kept, sizeof(kept));
            }
        }
        check(allRefused, "a NaN or an infinity in any of the 13 is rejected by Configure, and the state is kept");
    }

    // The block reaches the frame by the one copy applyWorldWind makes.
    {
        WorldWind wind;
        WorldWindSettings settings = coast();
        settings.gustSpacing = 31.5f;
        settings.rippleBaseline = 0.4375f;
        check(static_cast<bool>(wind.Configure(settings)), "a valid wind is accepted");
        wind.Advance(1.0f / 60.0f);
        shared::FrameData frame = vulkan_graphics::makeFrameData(glm::mat4(1.0f), glm::mat4(1.0f), glm::vec3(0.0f), 0.0f, 0.0f);
        vulkan_graphics::applyWorldWind(frame, wind.State());
        check(sameBits(&frame.windFronts, &wind.State().fronts, sizeof(shared::WindFronts)) && frame.windFronts.gustSpacing == 31.5f &&
              frame.windFronts.rippleBaseline == 0.4375f,
              "applyWorldWind copies the 13 fronts into FrameData bit for bit");
    }

    // The grass's packed block is Chapter 53's, byte for byte: its 13 front floats now come from the world wind, and the
    // other 19 settings still come from its own table.
    {
        const std::vector<unsigned char> golden = goldenBytes();
        check(golden.size() == sizeof(demos::grass::GrassParameters), "the recorded block is 720 bytes");
        bool accepted = false;
        const demos::grass::GrassParameters packed = packedUnder(coast(), accepted);
        check(accepted && golden.size() == sizeof(packed) && sameBits(&packed, golden.data(), sizeof(packed)),
              "PackParameters on a default GrassField under the default world wind gives Chapter 53's 720 bytes");
        if (golden.size() != sizeof(packed) || !sameBits(&packed, golden.data(), sizeof(packed))) { reportFirstDifference(packed, golden); }

        // A front setting that Configure turns away leaves the wind, and so the grass's block, as it was.
        WorldWindSettings bad = coast();
        bad.gustSpacing = std::numeric_limits<float>::quiet_NaN();
        const demos::grass::GrassParameters kept = packedUnder(bad, accepted);
        check(!accepted && golden.size() == sizeof(kept) && sameBits(&kept, golden.data(), sizeof(kept)),
              "a non-finite front setting is refused and the packed block is still Chapter 53's 720 bytes");
        if (golden.size() != sizeof(kept) || !sameBits(&kept, golden.data(), sizeof(kept))) { reportFirstDifference(kept, golden); }
    }

    stage1Pivot();
}

#endif   // PF_TEST_STAGE >= 1

#if PF_TEST_STAGE >= 2

// ------------------------------------------------------------------------------------------------
// Stage 2 (section 2): a tree bends from its foot
// ------------------------------------------------------------------------------------------------
static_assert(offsetof(shared::FrameData, plantWind) == 512 && sizeof(shared::PlantWind) == 32, "the plants' block lies at 512 and has 32 bytes");

namespace pw = pf::plant_wind;

// The wind a coast has after ten seconds, as the world wind publishes it: the three blocks every plant function takes.
struct World
{
    glm::vec4          direction;
    glm::vec4          gust;
    shared::WindFronts fronts;
};

World coastWind(float speed = 5.5f, float gustSize = 15.0f)
{
    WorldWind wind;
    wind.Configure({ .towardDegrees = -90.0f, .speed = speed, .strength = 0.6f, .gustSize = gustSize });
    for (int frame = 0; frame < 600; ++frame) { wind.Advance(1.0f / 60.0f); }
    return { wind.State().direction, wind.State().gust, wind.State().fronts };
}

// The defaults of Horizon's "Plants in the wind" rows, copied by hand from PlantWindSettings in HorizonDemo.h.
shared::PlantWind oakNumbers()
{
    return { .trunkFrequency = 0.5f, .trunkDamping = 0.3f, .steadyLean = 0.04f, .gustLean = 0.30f, .rippleWeight = 0.3f,
             .branchMetres = 0.15f, .flutterMetres = 0.03f, .spare = 0.0f };
}

// A small deterministic stream, so no check depends on a seed the machine chose.
struct Stream
{
    uint32_t state = 12345u;
    float next()   // [0, 1)
    {
        state = state * 1664525u + 1013904223u;
        return static_cast<float>(state >> 8) * (1.0f / 16777216.0f);
    }
    float between(float low, float high) { return low + (high - low) * next(); }
};

const glm::vec3 CAMERA(0.0f, 2.0f, 0.0f);

// A foot within `radius` metres of the camera (on the ground there: y 0).
glm::vec3 footWithin(Stream& stream, float radius)
{
    const float angle = stream.between(0.0f, 6.2831853f);
    const float away  = radius * std::sqrt(stream.next());
    return { away * std::cos(angle), 0.0f, away * std::sin(angle) };
}

// The kernel's main, as far as the front frame: the grass kernel's lines copied by hand (GrassGenerateKernel.glsl 294-301),
// then Chapter 53's frontResponse for each layer. What a clump of grass at this foot would answer, with this spring.
float kernelFrontAnswer(glm::vec2 xz, float naturalFrequency, float damping, const World& world, float rippleWeight)
{
    using namespace pf::demos::grass;
    const glm::vec2 windAlong(world.direction.x, world.direction.y);
    const glm::vec2 windAcross(-windAlong.y, windAlong.x);
    const glm::vec2 windTravel(world.direction.z, world.direction.w);
    const glm::vec2 correction(world.fronts.travelCorrectionX, world.fronts.travelCorrectionY);   // Chapter 56 section 1
    const glm::vec2 frontFrame = xz - world.fronts.frontSpeed * (windTravel + correction);   // the frame the fronts keep still in
    const float     alongWind  = glm::dot(frontFrame, windAlong);
    const float     acrossWind = glm::dot(frontFrame, windAcross);
    const float     frontMetresPerSecond = std::max(world.fronts.frontSpeed * world.gust.z, MIN_FRONT_SPEED);
    const float     zeta = std::clamp(damping, MIN_DAMPING, MAX_DAMPING);
    const shared::WindFronts& f = world.fronts;
    const float gust = frontResponse(alongWind, acrossWind, naturalFrequency, zeta, frontMetresPerSecond, 0.0f,
                                     std::max(f.gustSpacing, MIN_FRONT_METRES), f.gustJitter,
                                     std::max(f.gustCrestLength, MIN_FRONT_METRES), f.gustCrestBend, f.gustOccupancy,
                                     f.gustLengthMin, std::max(f.gustLengthMax, f.gustLengthMin), 0.0f, f.frontSizeFloor, GUST_SALT).x;
    const float ripple = frontResponse(alongWind, acrossWind, naturalFrequency, zeta, frontMetresPerSecond, 0.0f,
                                       std::max(f.rippleSpacing, MIN_FRONT_METRES), f.rippleJitter, RIPPLE_CREST_LENGTH,
                                       RIPPLE_CREST_BEND, f.rippleOccupancy, RIPPLE_LENGTH_MIN, RIPPLE_LENGTH_MAX,
                                       f.rippleBaseline, f.frontSizeFloor, RIPPLE_SALT).x;
    return gust + rippleWeight * ripple;
}

// The check on the three distances, as a function so it can be shown a wrong answer: the trunk's fade ends before the cut,
// and the cut before the handover to impostors.
bool distancesOrdered(float fadeStart, float fadeEnd, float cut, float handover)
{
    return fadeStart < fadeEnd && fadeEnd < cut && cut < handover;
}

float lengthOf(glm::vec3 v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }

void stage2()
{
    const World             world = coastWind();
    const shared::PlantWind oak   = oakNumbers();

    // Roots unmoved. A vertex at the foot's height (or below it: a root flare) is not moved by any lean, however large, in
    // any of eight directions and at three radii. The lean is the real one, from the trunk at 24 feet, and its extremes.
    {
        Stream stream;
        bool   unmoved = true;
        float  worst   = 0.0f;
        for (int feet = 0; feet < 24; ++feet)
        {
            const glm::vec3 foot   = footWithin(stream, 300.0f);
            const float     height = stream.between(0.9f, 14.0f);
            const float     lean   = pw::plantTrunkLean(foot, height, CAMERA, world.direction, world.gust, world.fronts, oak);
            for (const float tip : { height * lean, 0.3f * height, -0.3f * height, 5.0f * height })
            {
                for (int direction = 0; direction < 8; ++direction)
                {
                    const float angle = 0.785398f * static_cast<float>(direction);
                    for (const float radius : { 0.0f, 0.4f, 2.0f })
                    {
                        for (const float below : { 0.0f, -0.5f, -3.0f })
                        {
                            const glm::vec3 root = foot + glm::vec3(radius * std::cos(angle), below, radius * std::sin(angle));
                            float           s    = 1.0f;
                            const glm::vec3 moved = pw::bendPlant(root, foot, height, glm::vec2(world.direction.x, world.direction.y), tip, s);
                            const float     off  = lengthOf(moved - root);
                            worst   = std::max(worst, off);
                            unmoved = unmoved && off < 1e-5f && s == 0.0f;
                        }
                    }
                }
            }
        }
        if (!unmoved) { std::cout << "      worst root displacement " << worst << " m\n"; }
        check(unmoved, "a root (at the foot's height or below it) is not moved by any lean, from any side: s is 0 and the point stays");
    }

    // The distance to the foot is kept: the shear moves a point along the wind and the pull-back puts it at its old distance,
    // so a crown swings on an arc and does not stretch. Points from the foot to above the crown, near the trunk and out to a
    // branch's reach; the feet are near the origin, since a float at 300 m has already lost 3e-5 m.
    {
        Stream stream;
        bool   kept  = true;
        float  worst = 0.0f;
        for (int feet = 0; feet < 24; ++feet)
        {
            const glm::vec3 foot   = footWithin(stream, 8.0f);
            const float     height = stream.between(0.9f, 14.0f);
            const float     lean   = pw::plantTrunkLean(foot, height, CAMERA, world.direction, world.gust, world.fronts, oak);
            const glm::vec2 along(world.direction.x, world.direction.y);
            for (const float tip : { height * lean, 0.3f * height, -0.3f * height })
            {
                for (int point = 0; point < 40; ++point)
                {
                    const glm::vec3 vertex = foot + glm::vec3(stream.between(-0.35f, 0.35f) * height, stream.between(0.0f, 1.3f) * height,
                                                              stream.between(-0.35f, 0.35f) * height);
                    float           s;
                    const glm::vec3 moved = pw::bendPlant(vertex, foot, height, along, tip, s);
                    const float     error = std::abs(lengthOf(moved - foot) - lengthOf(vertex - foot));
                    const float     allowed = 1e-5f;
                    worst = std::max(worst, error);
                    kept  = kept && error < allowed;
                }
            }
        }
        if (!kept) { std::cout << "      worst change of distance " << worst << " m\n"; }
        check(kept, "a bent point is as far from the foot as it was, within 1e-5 m");

        // The normal stays a unit vector and does not change when nothing leans.
        const glm::vec2 along(world.direction.x, world.direction.y);
        const glm::vec3 normal = glm::normalize(glm::vec3(0.3f, 0.8f, -0.5f));
        const glm::vec3 same   = pw::bendNormal(normal, along, 10.0f, 0.0f, 0.7f);
        const glm::vec3 tilted = pw::bendNormal(normal, along, 10.0f, 2.0f, 0.7f);
        check(lengthOf(same - normal) < 1e-6f && std::abs(lengthOf(tilted) - 1.0f) < 1e-5f && lengthOf(tilted - normal) > 1e-3f,
              "the normal is unchanged by a lean of 0, a unit vector by any other, and it does tilt");
    }

    // Where the wind stops: the trunk's fade ends before the cut, and the cut before the handover to impostors (490 m).
    {
        namespace horizon = pf::demos::horizon;
        check(distancesOrdered(pw::PLANT_TRUNK_FADE_START, pw::PLANT_TRUNK_FADE_END, pw::PLANT_CUT, horizon::TREE_MESH_ENTER),
              "the trunk's fade ends before the cut, and the cut before TREE_MESH_ENTER");
        check(!distancesOrdered(400.0f, 450.0f, 500.0f, 490.0f) && !distancesOrdered(400.0f, 470.0f, 460.0f, 490.0f) &&
              !distancesOrdered(450.0f, 400.0f, 460.0f, 490.0f),
              "the ordering check fails for a cut past the handover, a fade past the cut, and a fade that ends before it starts");
        check(pw::plantTrunkFade(0.0f) == 1.0f && pw::plantTrunkFade(pw::PLANT_TRUNK_FADE_START) == 1.0f &&
              pw::plantTrunkFade(pw::PLANT_TRUNK_FADE_END) == 0.0f && pw::plantTrunkFade(pw::PLANT_CUT) == 0.0f,
              "the trunk's fade is 1 up to its start and 0 from its end");
        bool falling = true;
        float before = 1.0f;
        for (float metres = 400.0f; metres <= 450.0f; metres += 2.5f)
        {
            const float fade = pw::plantTrunkFade(metres);
            falling = falling && fade <= before && fade >= 0.0f && fade <= 1.0f;
            before  = fade;
        }
        check(falling, "between its two ends the fade falls from 1 to 0 and never rises");
        // At the foot of the fade's end the trunk does not lean at all, with a steady lean that would otherwise move it.
        const glm::vec3 far(pw::PLANT_TRUNK_FADE_END + 1.0f, 2.0f, 0.0f);
        check(pw::plantTrunkLean(far, 12.0f, CAMERA, world.direction, world.gust, world.fronts, oak) == 0.0f &&
              pw::plantTrunkLean(glm::vec3(100.0f, 0.0f, 0.0f), 12.0f, CAMERA, world.direction, world.gust, world.fronts, oak) != 0.0f,
              "a trunk past the end of the fade has no lean, and the same trunk at 100 m has one");
    }

    // The one height a species' materials share: Horizon's RegisterPlantWind calls this same function. The oak's bark (material
    // 1) and leaf (2) are 12.13 m at LOD0 and LOD1; its stand-in is a smaller shape (10.83 m) with its own bark (3) and leaf
    // (4) materials, and one it shares with the real levels (2).
    {
        namespace horizon = pf::demos::horizon;
        const auto name = [](uint32_t material) { return "Material" + std::to_string(material); };
        const std::map<uint32_t, float> real{ { 1u, 12.13f }, { 2u, 12.13f } };
        const std::map<uint32_t, float> standIn{ { 2u, 10.83f }, { 3u, 10.83f }, { 4u, 10.83f } };
        const horizon::SpeciesWindHeight oakTable = horizon::speciesWindHeight("OakTree", real, real, standIn, name);
        bool every = oakTable.ok && oakTable.materials.size() == 4 && oakTable.height == 12.13f;
        for (const auto& entry : oakTable.materials) { every = every && entry.second == 12.13f; }
        check(every, "a stand-in of another height (10.83 m) leaves every material of the species at the real levels' 12.13 m");

        // Control: LOD1 has a material 1 m short that LOD0 does not use (a material both levels use takes the taller mesh).
        const std::map<uint32_t, float> lod1Extra{ { 1u, 12.13f }, { 5u, 11.13f } };
        const horizon::SpeciesWindHeight named = horizon::speciesWindHeight("OakTree", real, lod1Extra, standIn, name);
        check(!named.ok && named.materials.empty() && named.error.find("OakTree") != std::string::npos &&
              named.error.find("Material1") != std::string::npos && named.error.find("Material5") != std::string::npos,
              "a material 1 m off the others fails, with no table, and the message names the species and both materials");
        const horizon::SpeciesWindHeight nothing = horizon::speciesWindHeight("Fern", {}, {}, standIn, name);
        check(nothing.ok && nothing.height == 0.0f && nothing.materials.size() == 3,
              "a species with no real material is rigid (height 0) and its stand-in takes that");
    }

    // A tree and a clump of grass at one foot get the same answer: the plants' header against the kernel's lines, copied
    // by hand into this test. It catches the two copies drifting apart; it cannot catch the kernel itself changing.
    {
        Stream stream;
        bool   same  = true;
        int    moved = 0;   // corrected feet whose answer differs from the same wind's without the correction
        for (const float speed : { 0.04f, 0.3f, 5.5f, 16.0f })   // 0.04 m/s is under the floor on the fronts' speed
        {
            for (const glm::vec2 correction : { glm::vec2(0.0f), glm::vec2(37.5f, -12.25f) })   // none, and a turned wind's
            {
                World varied = coastWind(speed, 15.0f);
                varied.fronts.travelCorrectionX = correction.x;
                varied.fronts.travelCorrectionY = correction.y;
                World straight = varied;   // the same wind with no correction, for the control
                straight.fronts.travelCorrectionX = 0.0f;
                straight.fronts.travelCorrectionY = 0.0f;
                for (int feet = 0; feet < 40; ++feet)
                {
                    const glm::vec3 foot      = footWithin(stream, 800.0f);
                    const glm::vec2 xz(foot.x, foot.z);
                    const float     frequency = 6.2831853f * stream.between(0.2f, 2.0f);
                    const float     damping   = stream.between(0.1f, 0.6f);
                    const float     weight    = stream.between(0.0f, 1.0f);
                    const float     plants    = pw::plantFrontAnswer(xz, frequency, damping, varied.direction, varied.gust, varied.fronts, weight);
                    const float     clump     = kernelFrontAnswer(xz, frequency, damping, varied, weight);
                    same = same && plants == clump;
                    if (correction != glm::vec2(0.0f) && plants != kernelFrontAnswer(xz, frequency, damping, straight, weight))
                    {
                        ++moved;
                    }
                }
            }
        }
        check(same, "a plant's front answer is the grass kernel's, bit for bit, at 320 feet, four wind speeds (one under the speed floor) and two travel corrections (none, and a turned wind's)");
        check(moved > 100, "control: the correction moves the answer at most of the 160 corrected feet, so the check above reads it");
    }

    // plantTrunkLean's guards.
    {
        const glm::vec3 foot(30.0f, 0.0f, -20.0f);
        const float     height = 12.13f;
        shared::PlantWind steadyOnly = oak;   // steady lean not 0, so a calm wind that were not guarded would still lean
        steadyOnly.steadyLean = 0.1f;
        World noGust = world;
        noGust.gust.y = 0.0f;   // the gust switch off: the world wind publishes a gust size under 0.5 m as none
        World noSpeed = world;
        noSpeed.gust.z = 0.0f;
        check(pw::plantTrunkLean(foot, height, CAMERA, world.direction, world.gust, world.fronts, steadyOnly) != 0.0f,
              "with the wind on the same plant leans (so the zeros below are the guards)");
        check(pw::plantTrunkLean(foot, height, CAMERA, noGust.direction, noGust.gust, noGust.fronts, steadyOnly) == 0.0f &&
              pw::plantTrunkLean(foot, height, CAMERA, noSpeed.direction, noSpeed.gust, noSpeed.fronts, steadyOnly) == 0.0f,
              "a calm wind (no gust, or no speed) leans nothing, though the steady lean and the speed are not 0");
        check(pw::plantTrunkLean(foot, 0.0f, CAMERA, world.direction, world.gust, world.fronts, steadyOnly) == 0.0f &&
              pw::plantTrunkLean(foot, -1.0f, CAMERA, world.direction, world.gust, world.fronts, steadyOnly) == 0.0f,
              "a rigid plant (a height of 0) leans nothing, with the wind on");
        shared::PlantWind still{};
        check(pw::plantTrunkLean(foot, height, CAMERA, world.direction, world.gust, world.fronts, still) == 0.0f,
              "a plant whose four amounts are 0 leans nothing");
        const glm::vec3 past(pw::PLANT_TRUNK_FADE_END + 20.0f, 0.0f, 0.0f);
        check(pw::plantTrunkLean(past, height, CAMERA, world.direction, world.gust, world.fronts, steadyOnly) == 0.0f,
              "a plant past the trunk's fade leans nothing, with a steady lean that would lean it");
    }

    // The soft stop: the lean stays under 0.3 of the height however far the raw lean goes, on either side of upright
    // (a trunk that rings back past upright after a push has a negative raw lean), and the stop is odd in the lean.
    {
        const float     stop = pw::PLANT_LEAN_LIMIT * (1.0f + 1e-6f);   // one rounding of the division
        const glm::vec3 foot(20.0f, 0.0f, 10.0f);
        bool            under = true;
        float           most  = 0.0f;
        for (const float steady : { 0.1f, 0.5f, 5.0f, 50.0f })
        {
            shared::PlantWind big = oak;
            big.steadyLean = steady;
            big.gustLean   = 0.0f;
            const float lean = pw::plantTrunkLean(foot, 12.0f, CAMERA, world.direction, world.gust, world.fronts, big);
            most  = std::max(most, std::abs(lean));
            under = under && lean > 0.0f && lean <= stop;
        }
        check(under && most > 0.25f, "a raw lean from 0.03 to 13 gives a lean of at most 0.3, and the largest comes close to it");

        // Negative: a huge gust lean rings the trunk both ways; scan feet along the wind so some are past upright.
        shared::PlantWind ringing = oak;
        ringing.steadyLean = 0.0f;
        ringing.gustLean   = 40.0f;
        float least = 0.0f, greatest = 0.0f;
        bool  bounded = true;
        Stream stream;
        for (int feet = 0; feet < 600; ++feet)
        {
            const glm::vec3 where = footWithin(stream, 150.0f);
            const float lean = pw::plantTrunkLean(where, 12.0f, CAMERA, world.direction, world.gust, world.fronts, ringing);
            least    = std::min(least, lean);
            greatest = std::max(greatest, lean);
            bounded  = bounded && std::abs(lean) <= stop;
        }
        if (!bounded || least > -0.25f) { std::cout << "      ringing lean from " << least << " to " << greatest << "\n"; }
        check(bounded && least < -0.25f && greatest > 0.25f,
              "a trunk that rings back past upright (a negative raw lean far past 0.3) is held to -0.3 too, as the positive side is");

        // Odd: with no gust term the lean is the steady one, and the stop gives the negative of the lean's negative.
        bool odd = true;
        for (const float steady : { 0.02f, 0.1f, 0.5f, 3.0f })
        {
            shared::PlantWind up = oak, down = oak;
            up.steadyLean = steady;   up.gustLean = 0.0f;
            down.steadyLean = -steady; down.gustLean = 0.0f;
            const float positive = pw::plantTrunkLean(foot, 12.0f, CAMERA, world.direction, world.gust, world.fronts, up);
            const float negative = pw::plantTrunkLean(foot, 12.0f, CAMERA, world.direction, world.gust, world.fronts, down);
            odd = odd && positive > 0.0f && negative == -positive;
        }
        check(odd, "the lean is odd: a steady lean of -x gives exactly the negative of the lean of x");
    }
}

#endif   // PF_TEST_STAGE >= 2

#if PF_TEST_STAGE >= 3

// ------------------------------------------------------------------------------------------------
// Stage 3 (section 3): branches and leaves that stay attached
// ------------------------------------------------------------------------------------------------

// plantWindPoint with the coast's wind and the camera above, at one time: what a vertex of a plant at `foot` does.
glm::vec3 vertexMoved(const World& world, const shared::PlantWind& plant, glm::vec3 rest, glm::vec3 foot, float height,
                      float flutter, float uvY, float cardPhase, float time)
{
    float s = 0.0f, tip = 0.0f;
    return pw::plantWindPoint(rest, foot, height, 1.0f, flutter, uvY, cardPhase, time, CAMERA, world.direction, world.gust,
                              world.fronts, plant, s, tip);
}

bool sameVec(glm::vec3 a, glm::vec3 b) { return a.x == b.x && a.y == b.y && a.z == b.z; }

void stage3()
{
    const World             world = coastWind();
    const shared::PlantWind oak   = oakNumbers();

    // Everything at one rest position moves alike. A bark vertex and a leaf vertex of one plant at one rest position (two
    // submeshes, two materials) get the same branch sway and the same trunk bend; a leaf at a card's base (uv.y = 1) is not
    // moved by the flutter at all, so there it is the bark's twin exactly. And the flutter is real: the same leaf at the tip
    // (uv.y = 0) is somewhere else.
    {
        Stream stream;
        int    moved = 0, tipsMoved = 0, total = 0;
        bool   alike = true, baseStill = true;
        for (int feet = 0; feet < 60; ++feet)
        {
            const glm::vec3 foot   = footWithin(stream, 40.0f);
            const float     height = stream.between(3.0f, 14.0f);
            const glm::vec3 rest   = foot + glm::vec3(stream.between(-0.35f, 0.35f) * height, stream.between(0.2f, 1.1f) * height,
                                                      stream.between(-0.35f, 0.35f) * height);
            const float     time   = stream.between(0.0f, 20.0f);
            const float     phase  = stream.next();
            const glm::vec3 bark   = vertexMoved(world, oak, rest, foot, height, 0.0f, stream.next(), -1.0f, time);
            const glm::vec3 base   = vertexMoved(world, oak, rest, foot, height, 1.0f, 1.0f, phase, time);
            const glm::vec3 tip    = vertexMoved(world, oak, rest, foot, height, 1.0f, 0.0f, phase, time);
            shared::PlantWind noFlutter = oak;
            noFlutter.flutterMetres = 0.0f;
            const glm::vec3 barkB = vertexMoved(world, noFlutter, rest, foot, height, 0.0f, 0.3f, -1.0f, time);
            const glm::vec3 leafB = vertexMoved(world, noFlutter, rest, foot, height, 1.0f, 0.3f, phase, time);
            alike     = alike && sameVec(barkB, leafB);
            baseStill = baseStill && sameVec(bark, base);
            ++total;
            moved     += lengthOf(bark - rest) > 1e-4f ? 1 : 0;
            tipsMoved += lengthOf(tip - bark) > 1e-4f ? 1 : 0;
        }
        check(alike, "a bark vertex and a leaf vertex at one rest position get the same branch and trunk motion (no flutter amount)");
        check(baseStill, "a leaf at a card's base (uv.y = 1) moves exactly as the bark does at that rest position: flutter 0 there");
        check(moved >= total / 2 && tipsMoved >= total / 2,
              "the checks above are not vacuous: most of the 60 vertices move, and a card's tip moves off the bark's path");
    }

    // The flutter is continuous in the rest position: two cards a centimetre apart, with unrelated card phases, differ by at
    // most the small share a card adds (0.1 cycle) on top of one smooth noise, never by a seizure (an independent phase per
    // card). The plant here has only the flutter, so the displacement is the flutter's alone.
    {
        Stream            stream;
        shared::PlantWind only{};
        only.flutterMetres = 0.03f;
        const glm::vec3 foot(6.0f, 0.0f, 4.0f);
        const float     height = 12.13f;
        const float     drag   = pw::plantDragBend(world.gust.z);
        const float     bound  = 0.03f * 2.0f * drag * (1.0f + pw::PLANT_FLUTTER_GUST * pw::PLANT_ANSWER_MAX);
        float           worst  = 0.0f;
        for (int pairs = 0; pairs < 400; ++pairs)
        {
            const glm::vec3 rest = foot + glm::vec3(stream.between(-4.0f, 4.0f), stream.between(3.0f, 12.0f), stream.between(-4.0f, 4.0f));
            const float     time = stream.between(0.0f, 30.0f);
            const glm::vec3 beside = rest + glm::vec3(0.01f, 0.0f, 0.0f);
            const glm::vec3 a = vertexMoved(world, only, rest, foot, height, 1.0f, 0.0f, stream.next(), time) - rest;
            const glm::vec3 b = vertexMoved(world, only, beside, foot, height, 1.0f, 0.0f, stream.next(), time) - beside;
            worst = std::max(worst, lengthOf(a - b) / bound);
        }
        if (worst >= 0.7f) { std::cout << "      neighbouring cards differ by up to " << worst << " of the flutter's amplitude\n"; }
        check(worst < 0.7f, "two cards a centimetre apart with unrelated card phases differ by under 0.7 of the flutter amplitude");
    }

    // A ribbon (a negative card phase) takes the smooth noise alone, so its frond moves as one; and a card's two tip corners
    // share one key.
    {
        Stream            stream;
        shared::PlantWind only{};
        only.flutterMetres = 0.03f;
        const glm::vec3 foot(6.0f, 0.0f, 4.0f);
        bool            same = true;
        for (int pairs = 0; pairs < 40; ++pairs)
        {
            const glm::vec3 rest = foot + glm::vec3(stream.between(-4.0f, 4.0f), stream.between(3.0f, 12.0f), stream.between(-4.0f, 4.0f));
            const float     time = stream.between(0.0f, 30.0f);
            const glm::vec3 a = vertexMoved(world, only, rest, foot, 12.13f, 1.0f, 0.2f, -1.0f, time);
            const glm::vec3 b = vertexMoved(world, only, rest, foot, 12.13f, 1.0f, 0.2f, -0.5f, time);
            same = same && sameVec(a, b);
            const uint32_t k = 4u * static_cast<uint32_t>(pairs) + 3u;   // a card's corners: BL k-3, BR k-2, TR k-1, TL k
            same = same && pw::plantCardPhase(k - 1u, 0.9f, foot) == pw::plantCardPhase(k, 0.1f, foot);
        }
        check(same, "every ribbon takes the smooth noise alone (any negative card phase), and a card's two tip corners share one phase");
    }

    // The fades end where they should: the flutter by 80 m and the branch by 150 m, before the trunk's begins, and a vertex
    // past them gets no motion from them (the plant has only the branch and the flutter amounts, no lean).
    {
        shared::PlantWind only{};
        only.branchMetres  = 0.15f;
        only.flutterMetres = 0.03f;
        check(pw::PLANT_FLUTTER_FADE_END < pw::PLANT_BRANCH_FADE_END && pw::PLANT_BRANCH_FADE_END < pw::PLANT_TRUNK_FADE_START &&
              pw::plantBranchFade(pw::PLANT_BRANCH_FADE_END) == 0.0f && pw::plantFlutterFade(pw::PLANT_FLUTTER_FADE_END) == 0.0f &&
              pw::plantBranchFade(pw::PLANT_BRANCH_FADE_START) == 1.0f && pw::plantFlutterFade(pw::PLANT_FLUTTER_FADE_START) == 1.0f,
              "the flutter's fade ends at 80 m and the branch's at 150 m, both before the trunk's fade begins");
        const glm::vec3 foot(200.0f, 0.0f, 0.0f);
        const glm::vec3 rest = foot + glm::vec3(1.0f, 8.0f, 1.0f);
        check(sameVec(vertexMoved(world, only, rest, foot, 12.13f, 1.0f, 0.0f, 0.4f, 3.0f), rest),
              "past 150 m a plant with only branch and flutter amounts does not move");
    }

    // The branch answer is held to its range, however the fronts add up.
    {
        Stream stream;
        float  most = 0.0f;
        for (int points = 0; points < 2000; ++points)
        {
            const World     varied = coastWind(stream.between(1.0f, 16.0f), 15.0f);
            const glm::vec2 where(stream.between(-300.0f, 300.0f), stream.between(-300.0f, 300.0f));
            most = std::max(most, std::abs(pw::plantBranchAnswer(where, varied.direction, varied.gust, varied.fronts, 1.0f)));
        }
        check(most <= pw::PLANT_ANSWER_MAX && most > 0.5f, "the branch answer never leaves [-1.5, 1.5], and reaches well into it");
    }

    // The material rule: every leaf material flutters, no bark does, nor any other (a flower's head is a petal disc, not a leaf
    // card, and the flower's blades are FlowerBark; the far stand-ins are proxies), and every one takes the plant's height and a bend gain of at most 1.
    {
        bool leavesFlutter = true, othersStill = true, numbers = true;
        for (const char* name : { "OakTreeLeaf", "PineTreeLeaf", "FernLeaf", "BushLeaf" })
        {
            const glm::vec3 wind = demos::horizon::plantMaterialWind(name, 5.0f);
            leavesFlutter = leavesFlutter && wind.z == 1.0f;
            numbers       = numbers && wind.x == 5.0f && wind.y == demos::horizon::PLANT_BEND_GAIN && wind.y <= 1.0f;
        }
        for (const char* name : { "OakTreeBark", "PineTreeBark", "FlowerBark", "BushBark", "FlowerHead", "OakTreeFar", "PineTreeFar", "BushFar" })
        {
            const glm::vec3 wind = demos::horizon::plantMaterialWind(name, 5.0f);
            othersStill = othersStill && wind.z == 0.0f;
            numbers     = numbers && wind.x == 5.0f && wind.y == demos::horizon::PLANT_BEND_GAIN;
        }
        check(leavesFlutter, "every leaf material (the oak's, the pine's, the fern's and the bush's) flutters");
        check(othersStill, "no bark flutters (FlowerBark and BushBark included), nor a flower's head, nor a far stand-in");
        check(numbers, "the rule passes the wind height through and gives every plant material the whole bend gain, which is at most 1");
    }
}

#endif   // PF_TEST_STAGE >= 3

#if PF_TEST_STAGE >= 4

// ------------------------------------------------------------------------------------------------
// Stage 4 (section 4): the understory, keyed by where it stands
// ------------------------------------------------------------------------------------------------

// The margin under test, as a function of what the plant is: the bound of PlantWindSource.h.
float marginOf(float height, float bend, const shared::PlantWind& plant)
{
    return pw::plantWindBound(height, bend, plant.branchMetres, plant.flutterMetres, 1.0f);
}

void stage4()
{
    const World world = coastWind();
    const glm::vec2 along(world.direction.x, world.direction.y);

    // E_u holds. An understory plant's cards are ribbons that flutter (a fern, a bush's leaf; a flower does not, but flutter 1 is the margin's safe maximum) on a plant at
    // most 1.2 times its table height; its vertices sit anywhere inside its rest sphere. Drive every input the motion has to
    // the worst it can be: both answers (the branch spring's at both ends of its clamp), the wind at the top of its row (30
    // m/s), the raw lean far past the soft stop in both directions (and just under it), uv.y 0 and 1, the whole bend and half
    // of it, the amounts at their defaults and at the ends of their rows. The test sets the answers through plantWindMoved,
    // which the shader calls with the real ones. Nothing may be moved farther than E.
    {
        Stream             stream;
        shared::PlantWind  amounts[2] = { oakNumbers(), oakNumbers() };
        amounts[1].branchMetres  = 1.0f;     // the ends of Horizon's rows
        amounts[1].flutterMetres = 0.2f;
        float worst = 0.0f, worstSprig = 0.0f;
        int   checked = 0;
        for (const float height : { 0.6f, 1.08f, 1.8f, 2.9f })   // up to the tallest species' height times 1.2
        {
            for (const shared::PlantWind& plant : amounts)
            {
                for (const float bend : { 1.0f, 0.5f })
                {
                    const float margin = marginOf(height, bend, plant);
                    for (int sample = 0; sample < 400; ++sample)
                    {
                        const glm::vec3 foot  = footWithin(stream, 30.0f);
                        const float     angle = stream.between(0.0f, 6.2831853f);
                        const float     reach = stream.next() < 0.3f ? 0.5f * height : stream.between(0.0f, 0.5f * height);
                        const glm::vec3 rest  = foot + glm::vec3(reach * std::cos(angle), stream.between(0.02f, 1.05f) * height,
                                                                 reach * std::sin(angle));
                        for (const float answer : { -pw::PLANT_ANSWER_MAX, 0.0f, pw::PLANT_ANSWER_MAX })
                        {
                            for (const float rawLean : { 10.0f, -10.0f, 0.29f, -0.29f })
                            {
                                for (const float uvY : { 0.0f, 1.0f })
                                {
                                    const float time = stream.between(0.0f, 30.0f);
                                    const float tip  = height * bend * pw::plantSoftStop(rawLean);   // the trunk's fade is 1 here
                                    float       s    = 0.0f;
                                    const glm::vec3 moved = pw::plantWindMoved(rest, foot, height, bend, 1.0f, uvY, -1.0f, time,
                                        CAMERA, along, 30.0f, tip, answer, plant, s);
                                    const float ratio = lengthOf(moved - rest) / margin;
                                    worst = std::max(worst, ratio);
                                    ++checked;
                                    // The sprig alone: no trunk, no branch, to see the third term is needed.
                                    shared::PlantWind sprigOnly = plant;
                                    sprigOnly.branchMetres      = 0.0f;
                                    const glm::vec3 lifted = pw::plantWindMoved(rest, foot, height, bend, 1.0f, uvY, -1.0f, time,
                                        CAMERA, along, 30.0f, 0.0f, answer, sprigOnly, s);
                                    const float sprigBound = margin - pw::plantWindBound(height, bend, plant.branchMetres, 0.0f, 1.0f);
                                    worstSprig = std::max(worstSprig, lengthOf(lifted - rest) / sprigBound);
                                }
                            }
                        }
                    }
                }
            }
        }
        std::cout << "      E_u: the worst vertex moves " << worst << " of the margin over " << checked
                  << " points; the sprig alone, " << worstSprig << " of its term\n";
        check(worst <= 1.0f, "every vertex of an understory plant stays within E_u of its rest position at the clamped maxima");
        check(worst > 0.25f && worstSprig > 0.5f, "the check above is not vacuous: the motion reaches a real share of E_u, and of its sprig term");
    }

    // The bound's own shape: 0 with no bend, the three terms add, the branch's metres scale by height only below the oak's, and
    // a larger plant or a larger bend is never given a smaller margin.
    {
        check(pw::plantWindBound(2.0f, 0.0f, 1.0f, 0.2f, 1.0f) == 0.0f, "no bend, no margin");
        const float t = pw::plantWindBound(2.0f, 1.0f, 0.0f, 0.0f, 1.0f);
        const float b = pw::plantWindBound(2.0f, 1.0f, 0.15f, 0.0f, 1.0f) - t;
        const float f = pw::plantWindBound(2.0f, 1.0f, 0.0f, 0.03f, 1.0f) - t;
        check(std::abs(t - 0.31f * 2.0f) < 1e-6f && std::abs(b - 2.0f * 0.15f * (2.0f / pw::PLANT_H_REF) * 1.5f) < 1e-6f &&
              std::abs(f - 2.0f * 1.75f * 0.03f) < 1e-6f,
              "E = T + B + F with T = 0.31 h, B = 2 * 0.15 * (h / 12.13) * 1.5 and F = 2 * 1.75 * 0.03 at 2 m");
        check(pw::plantWindBound(2.0f, 1.0f, 0.15f, 0.03f, 0.0f) < pw::plantWindBound(2.0f, 1.0f, 0.15f, 0.03f, 1.0f) &&
              pw::plantWindBound(1.0f, 1.0f, 0.15f, 0.03f, 1.0f) < pw::plantWindBound(2.0f, 1.0f, 0.15f, 0.03f, 1.0f),
              "a material that does not flutter has the smaller margin, and a taller plant the larger");
    }
}

#endif   // PF_TEST_STAGE >= 4

#if PF_TEST_STAGE >= 5

// ------------------------------------------------------------------------------------------------
// Stage 5 (section 5): shadows that follow the crown
// ------------------------------------------------------------------------------------------------

// The trunk's term alone, as the bound states it: reach * height * bend (PLANT_TRUNK_REACH is 0.31). `reach` is a parameter so
// a bound without the pull-back's chord factor (0.30) can be shown to this check.
float trunkTerm(float height, float bend, float reach) { return reach * height * bend; }

void stage5()
{
    const World world = coastWind();
    const glm::vec2 along(world.direction.x, world.direction.y);
    const glm::vec3 alongXZ(along.x, 0.0f, along.y);
    const glm::vec3 acrossXZ(-along.y, 0.0f, along.x);

    // What Horizon hands the culling, from the tables it reads: the pine's wind height (14.04 m, the taller of the two trees'; the
    // oak's is 12.13 m) and the largest scale a tree is placed at (Terrain::TreeInCell: 0.8 + 0.4 r). Both inputs are copied by hand
    // from HorizonDemo (the species' wind heights) and Terrain.cpp (TreeInCell's scale); the test does not read them from there.
    // (The birch, the beech and the Scots pine of Chapter 40 are taller, 15.00 m. The number stays: Chapter 56 prints what this test says
    // with it, and a larger tree only gets a larger margin.)
    constexpr float PINE_HEIGHT    = 14.04f;
    constexpr float TREE_SCALE_MAX = 1.2f;
    const auto treeBound = [&](const shared::PlantWind& amounts) {   // copied by hand from HorizonDemo::TreeWindBound
        return pw::plantWindBound(PINE_HEIGHT * TREE_SCALE_MAX, 1.0f, amounts.branchMetres, amounts.flutterMetres, 1.0f);
    };
    // What PrepareDraws grows a caster slot's bounds by: its own height (the material's wind height times the model's y scale),
    // the material's bend gain and flutter flag, and the frame's amounts.
    const auto casterBound = [&](float height, float bend, float flutter, const shared::PlantWind& amounts) {
        return pw::plantWindBound(height, bend, amounts.branchMetres, amounts.flutterMetres, flutter);
    };

    // The margins hold. A tree of any scale from 0.8 to 1.2 (a 14 m tree among them), crown and trunk, bark and leaf, uv.y 0 and
    // 1: drive every input to the worst it can be (both answers at both ends of their clamp, the wind at the top of its row, the
    // raw lean far past the soft stop in both directions and just under it, the whole bend and half of it, the amounts at their
    // defaults and at the ends of Horizon's rows) and nothing may move farther than the margin Horizon culls the camera's trees
    // by, nor farther than the margin PrepareDraws grows its own caster by.
    {
        Stream            stream;
        shared::PlantWind amounts[2] = { oakNumbers(), oakNumbers() };
        amounts[1].branchMetres  = 1.0f;
        amounts[1].flutterMetres = 0.2f;
        float worstTree = 0.0f, worstCaster = 0.0f;
        int   checked = 0;
        for (const float height : { 0.8f * PINE_HEIGHT, 12.13f, 14.0f, PINE_HEIGHT, TREE_SCALE_MAX * PINE_HEIGHT })
        {
            for (const shared::PlantWind& plant : amounts)
            {
                for (const float bend : { 1.0f, 0.5f })
                {
                    for (const float flutter : { 1.0f, 0.0f })
                    {
                        const float treeMargin   = treeBound(plant);   // Horizon's: at bend gain 1, whatever a material's own
                        const float casterMargin = casterBound(height, bend, flutter, plant);
                        for (int sample = 0; sample < 150; ++sample)
                        {
                            const glm::vec3 foot  = footWithin(stream, 30.0f);
                            const float     angle = stream.between(0.0f, 6.2831853f);
                            const bool      trunk = stream.next() < 0.25f;
                            const float     reach = trunk ? stream.between(0.0f, 0.05f) * height : stream.between(0.0f, 0.5f) * height;
                            const float     rise  = trunk ? stream.between(0.02f, 0.5f) : stream.between(0.4f, 1.05f);
                            const glm::vec3 rest  = foot + glm::vec3(reach * std::cos(angle), rise * height, reach * std::sin(angle));
                            for (const float answer : { -pw::PLANT_ANSWER_MAX, 0.0f, pw::PLANT_ANSWER_MAX })
                            {
                                for (const float rawLean : { 10.0f, -10.0f, 0.29f, -0.29f })
                                {
                                    for (const float uvY : { 0.0f, 1.0f })
                                    {
                                        const float time = stream.between(0.0f, 30.0f);
                                        const float tip  = height * bend * pw::plantSoftStop(rawLean);   // the trunk's fade is 1 here
                                        float       s    = 0.0f;
                                        const glm::vec3 moved = pw::plantWindMoved(rest, foot, height, bend, flutter, uvY,
                                            flutter > 0.0f ? stream.next() : -1.0f, time, CAMERA, along, 30.0f, tip, answer, plant, s);
                                        const float distance = lengthOf(moved - rest);
                                        worstTree   = std::max(worstTree, distance / std::max(treeMargin, 1e-6f));
                                        worstCaster = std::max(worstCaster, distance / std::max(casterMargin, 1e-6f));
                                        ++checked;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        std::cout << "      E: the worst tree vertex moves " << worstTree << " of the trees' margin, and " << worstCaster
                  << " of its caster's, over " << checked << " points\n";
        check(worstTree <= 1.0f, "every vertex of a tree stays within the trees' E of its rest position at the clamped maxima");
        check(worstCaster <= 1.0f, "every vertex of a caster stays within its own slot's E at the clamped maxima");
        check(worstTree > 0.25f && worstCaster > 0.25f, "the checks above are not vacuous: the motion reaches a real share of each margin");
    }

    // The trunk's term on its own, where the pull-back's chord is longest: the top of the crown (rise 1) upwind of the trunk, a
    // third of the height out, with the lean at its soft stop. There the chord is 1.0107 times the shear, so T needs its 1.012
    // factor (0.31 against 0.30): a margin without it is too small, and this check is the one that shows it.
    {
        const float height = 14.0f;
        float worst = 0.0f;
        int   checked = 0;
        for (const float bend : { 1.0f, 0.5f })
        {
            for (const float rawLean : { 10.0f, -10.0f, 0.29f, -0.29f })
            {
                const float tip = height * bend * pw::plantSoftStop(rawLean);
                for (int rise = 1; rise <= 21; ++rise)
                {
                    for (int out = 0; out <= 20; ++out)
                    {
                        for (int turn = 0; turn < 72; ++turn)
                        {
                            const float     angle = 6.2831853f * static_cast<float>(turn) / 72.0f;
                            const float     reach = 0.5f * height * static_cast<float>(out) / 20.0f;
                            const glm::vec3 foot(3.0f, 0.0f, -4.0f);
                            const glm::vec3 rest = foot + reach * (std::cos(angle) * alongXZ + std::sin(angle) * acrossXZ)
                                                 + glm::vec3(0.0f, height * static_cast<float>(rise) * 0.05f, 0.0f);
                            float s = 0.0f;
                            const glm::vec3 moved = pw::plantWindMoved(rest, foot, height, bend, 0.0f, 0.0f, -1.0f, 3.0f, CAMERA,
                                along, 30.0f, tip, 0.0f, shared::PlantWind{}, s);
                            worst = std::max(worst, lengthOf(moved - rest) / trunkTerm(height, bend, pw::PLANT_TRUNK_REACH));
                            ++checked;
                        }
                    }
                }
            }
        }
        std::cout << "      T: the worst trunk vertex moves " << worst << " of the trunk's term over " << checked << " points\n";
        check(worst <= 1.0f, "the trunk alone stays within T = 0.31 * height * bend, the pull-back's chord included");
        check(worst > 0.95f, "the check above is not vacuous: the worst chord is within 5 % of T");
    }

    // The margins' own shape: the trees' is the largest a tree can need, a caster's grows with its height and its bend, and a
    // caster whose bend is 0 has none.
    {
        const shared::PlantWind plant = oakNumbers();
        check(treeBound(plant) >= casterBound(PINE_HEIGHT * TREE_SCALE_MAX, 1.0f, 1.0f, plant), "the trees' margin is the caster's at the largest tree");
        check(casterBound(14.0f, 1.0f, 1.0f, plant) > casterBound(10.0f, 1.0f, 1.0f, plant) &&
              casterBound(14.0f, 1.0f, 1.0f, plant) > casterBound(14.0f, 0.5f, 1.0f, plant), "a taller caster and a larger bend get the larger margin");
        check(casterBound(14.0f, 0.0f, 1.0f, plant) == 0.0f, "a caster with no bend has no margin");
        check(pw::PLANT_TRUNK_REACH == 0.31f && pw::PLANT_ANSWER_MAX == 1.5f, "the constants the margins rest on are the ones section 4 states");
    }
}

#endif   // PF_TEST_STAGE >= 5

#if PF_TEST_STAGE >= 6

// ------------------------------------------------------------------------------------------------
// Stage 6 (section 6): the trunk once a frame
// ------------------------------------------------------------------------------------------------
static_assert(sizeof(shared::InstanceData) == 112, "an instance is 112 bytes, as the shaders' BentInstance reads it");
static_assert(INSTANCE_LEAN_OFFSET == 76 && INSTANCE_WIND_HEIGHT_OFFSET == 92, "the lanes are at bytes 76 and 92");

float floatAt(const shared::InstanceData& record, size_t byte)
{
    float value = 0.0f;
    std::memcpy(&value, reinterpret_cast<const unsigned char*>(&record) + byte, sizeof(value));
    return value;
}

uint32_t bitsAt(const shared::InstanceData& record, size_t byte)
{
    uint32_t value = 0;
    std::memcpy(&value, reinterpret_cast<const unsigned char*>(&record) + byte, sizeof(value));
    return value;
}

// A tree's model matrix: scale, a turn about y, and where it stands.
glm::mat4 plantWorld(glm::vec3 foot, float scale, float turn)
{
    glm::mat4 world(1.0f);
    world[0] = glm::vec4(scale * std::cos(turn), 0.0f, -scale * std::sin(turn), 0.0f);
    world[1] = glm::vec4(0.0f, scale, 0.0f, 0.0f);
    world[2] = glm::vec4(scale * std::sin(turn), 0.0f, scale * std::cos(turn), 0.0f);
    world[3] = glm::vec4(foot, 1.0f);
    return world;
}

void stage6()
{
    using vulkan_graphics::makeInstanceRecord;
    const float OAK_HEIGHT = 12.13f;   // the oak's wind height in plant space, the species' (LOD0's)

    // The record's layout: the lean is 0 (the pass writes it) at byte 76, the wind height is the material's times the model's
    // y-axis length at byte 92, the model is stored whole, and the rest of the normal matrix is the inverse transpose.
    {
        const glm::mat4 world = plantWorld({ 40.0f, 3.0f, -17.0f }, 1.2f, 0.7f);
        const shared::InstanceData record = makeInstanceRecord(world, OAK_HEIGHT);
        check(sizeof(record) == 112, "an instance record is 112 bytes");
        check(floatAt(record, INSTANCE_LEAN_OFFSET) == 0.0f, "the lean lane (byte 76) is 0: the pass writes it");
        check(floatAt(record, INSTANCE_WIND_HEIGHT_OFFSET) == OAK_HEIGHT * glm::length(glm::vec3(world[1])) &&
              floatAt(record, INSTANCE_WIND_HEIGHT_OFFSET) == record.normalMatrix[1].w,
              "the wind-height lane (byte 92) is the material's height times the model's y-axis length");
        check(std::memcmp(&record.model, &world, sizeof(world)) == 0, "the model matrix is stored whole");
        check(floatAt(record, 108) == 0.0f, "the third column's lane (byte 108) stays free: 0");
        const glm::mat3 expected = glm::transpose(glm::inverse(glm::mat3(world)));
        bool normalKept = true;
        for (int column = 0; column < 3; ++column)
        {
            for (int row = 0; row < 3; ++row) { normalKept = normalKept && record.normalMatrix[column][row] == expected[column][row]; }
        }
        check(normalKept, "the lanes sit beside an unchanged normal matrix: the three columns' xyz are the inverse transpose");
    }

    // One plant, three lists: its bark's, its leaves' and its shadow caster's records come from one world matrix and one material
    // height, and the species rule (section 2's speciesWindHeight, the text Horizon's RegisterPlantWind calls) is what decides that
    // height: the oak's stand-in box is 10.83 m against the species' 12.13, and the rule gives its materials the species'. A tree's
    // lean, which the pass works out from the foot and the height alone, is then one number for all three. The materials are
    // numbered as Horizon's are: 1 bark, 2 leaf, 3 the stand-in's own.
    {
        namespace horizon = pf::demos::horizon;
        const auto name = [](uint32_t material) { return std::string("Material") + std::to_string(material); };
        const std::map<uint32_t, float> real{ { 1u, OAK_HEIGHT }, { 2u, OAK_HEIGHT } };
        const std::map<uint32_t, float> standIn{ { 3u, 10.83f } };
        const horizon::SpeciesWindHeight table = horizon::speciesWindHeight("OakTree", real, real, standIn, name);
        check(table.ok && table.materials.size() == 3, "the species rule gives bark, leaf and stand-in materials one height");
        const auto heightOf = [&](uint32_t material) { return horizon::plantMaterialWind(name(material), table.materials.at(material)).x; };

        Stream stream;
        int    same = 0, total = 0;
        for (int plant = 0; plant < 50; ++plant)
        {
            const glm::mat4 world = plantWorld(footWithin(stream, 400.0f) + glm::vec3(0.0f, stream.between(0.0f, 30.0f), 0.0f),
                                               stream.between(0.8f, 1.2f), stream.between(0.0f, 6.28f));
            const shared::InstanceData bark   = makeInstanceRecord(world, heightOf(1u));
            const shared::InstanceData leaf   = makeInstanceRecord(world, heightOf(2u));
            const shared::InstanceData caster = makeInstanceRecord(world, heightOf(3u));
            const bool match = bitsAt(bark, INSTANCE_WIND_HEIGHT_OFFSET) == bitsAt(leaf, INSTANCE_WIND_HEIGHT_OFFSET) &&
                               bitsAt(bark, INSTANCE_WIND_HEIGHT_OFFSET) == bitsAt(caster, INSTANCE_WIND_HEIGHT_OFFSET) &&
                               std::memcmp(&bark.model[3], &caster.model[3], sizeof(glm::vec4)) == 0 &&
                               std::memcmp(&leaf.model[3], &caster.model[3], sizeof(glm::vec4)) == 0;
            same += match ? 1 : 0;
            ++total;
        }
        check(same == total, "a plant's bark, leaf and caster records carry the same foot and the same height bits");
    }

    // A non-plant's lanes are 0, and stay 0 over a slot that held a plant the call before: the record is built in a local and
    // stored whole, so no lane survives from the slot's last tenant. A material that registers no wind gives 0 too, and so does a
    // height that is not a number above 0.
    {
        shared::InstanceData slot = makeInstanceRecord(plantWorld({ 1.0f, 2.0f, 3.0f }, 1.1f, 0.3f), OAK_HEIGHT);
        slot.normalMatrix[0].w = 0.123f;   // what the pass wrote into it last frame
        check(slot.normalMatrix[1].w > 0.0f && slot.normalMatrix[0].w != 0.0f, "the slot held a plant with both lanes set");
        slot = makeInstanceRecord(plantWorld({ -9.0f, 0.0f, 4.0f }, 2.0f, 1.0f), 0.0f);
        check(floatAt(slot, INSTANCE_LEAN_OFFSET) == 0.0f && floatAt(slot, INSTANCE_WIND_HEIGHT_OFFSET) == 0.0f,
              "a rock stored over a plant's slot has both lanes 0");
        check(makeInstanceRecord(glm::mat4(1.0f), -3.0f).normalMatrix[1].w == 0.0f &&
              makeInstanceRecord(glm::mat4(1.0f), std::nanf("")).normalMatrix[1].w == 0.0f,
              "a negative or NaN height gives a rigid slot");

        vulkan_graphics::SceneRenderer renderer;
        renderer.SetMaterialWind(4, { OAK_HEIGHT, 1.0f, 1.0f });
        check(renderer.MaterialWind(4).x == OAK_HEIGHT && renderer.MaterialWind(2).x == 0.0f && renderer.MaterialWind(99).x == 0.0f,
              "a material that registers no wind, below or past the table, gives 0");
        const shared::InstanceData unregistered = makeInstanceRecord(plantWorld({ 5.0f, 0.0f, 5.0f }, 1.0f, 0.0f), renderer.MaterialWind(99).x);
        check(floatAt(unregistered, INSTANCE_WIND_HEIGHT_OFFSET) == 0.0f, "an unregistered material's record is rigid");
    }
}

#endif   // PF_TEST_STAGE >= 6

#if PF_TEST_STAGE >= 7

// ------------------------------------------------------------------------------------------------
// Stage 7 (section 7): Horizon's clouds on the wind aloft
// ------------------------------------------------------------------------------------------------

// What Horizon hands the clouds this frame: the free function of the world wind's own offset.
glm::vec2 cloudsOffset(const WorldWind& wind)
{
    return vulkan_graphics::cloudOffsetAloft(wind.Offset());
}

void stage7()
{
    const float dt = 1.0f / 60.0f;

    // 1.5 times the wind's offset, turned 25 degrees in the wind's own sense (blows-toward degrees, from -Z toward +X).
    {
        WorldWind wind;
        wind.Configure({ .towardDegrees = 0.0f, .speed = 10.0f, .strength = 0.0f, .gustSize = 15.0f });
        for (int frame = 0; frame < 60; ++frame) { wind.Advance(dt); }
        const glm::dvec2 own = wind.Offset();
        const glm::vec2  aloft = cloudsOffset(wind);
        check(std::abs(own.x) < 1.0e-9 && std::abs(own.y + 10.0) < 1.0e-3, "a second of 10 m/s toward -Z carries the wind 10 m");
        check(std::abs(glm::length(aloft) - 1.5 * glm::length(own)) < 1.0e-3, "the clouds' offset is 1.5 times the wind's");
        const float aloftDegrees = vulkan_graphics::blowsTowardDegrees(aloft);
        check(std::abs(aloftDegrees - 25.0f) < 1.0e-3f, "the clouds' offset is turned 25 degrees, toward +X from -Z");
        check(std::abs(aloft.x - 15.0f * std::sin(glm::radians(25.0f))) < 1.0e-3f &&
              std::abs(aloft.y + 15.0f * std::cos(glm::radians(25.0f))) < 1.0e-3f, "the offset's components follow (sin a, -cos a)");
        check(cloudsOffset(WorldWind{}) == glm::vec2(0.0f), "no wind, no offset");
    }

    // Continuous across a turn: toward -90 to toward 90 at 30 degrees a second (as --wind-turn-at does), 10 m/s. Each
    // frame's step is the wind's frame travel times 1.5 and no more: velocity times time would jump at the turn.
    {
        WorldWind wind;
        WorldWindSettings settings{ .towardDegrees = -90.0f, .speed = 10.0f, .strength = 0.0f, .gustSize = 15.0f };
        wind.Configure(settings);
        glm::vec2 last = cloudsOffset(wind);
        float worst = 0.0f, shortest = 1.0e9f;
        const float limit = 1.5f * 10.0f * dt * 1.001f;
        for (int frame = 1; frame <= 600; ++frame)
        {
            if (frame == 120) { settings.towardDegrees = 90.0f; wind.Configure(settings); }   // the turn begins
            wind.Advance(dt);
            const glm::vec2 now = cloudsOffset(wind);
            const float step = glm::length(now - last);
            worst = std::max(worst, step);
            shortest = std::min(shortest, step);
            last = now;
        }
        check(worst <= limit, "across a 180-degree turn no frame moves the clouds past 1.5 times the wind's frame travel");
        check(shortest > 0.5f * 1.5f * 10.0f * dt * 0.5f, "and none stalls: the clouds keep moving through the turn");
        std::cout << "stage 7: largest frame step " << worst << " m of a limit " << limit << " m\n";
    }

    // Still while the wind is paused, and while it is calm.
    {
        WorldWind wind;
        WorldWindSettings settings{ .towardDegrees = 40.0f, .speed = 8.0f, .strength = 0.3f, .gustSize = 15.0f };
        wind.Configure(settings);
        for (int frame = 0; frame < 120; ++frame) { wind.Advance(dt); }
        const glm::vec2 before = cloudsOffset(wind);
        settings.paused = true;
        wind.Configure(settings);
        for (int frame = 0; frame < 120; ++frame) { wind.Advance(dt); }
        const glm::vec2 pausedAfter = cloudsOffset(wind);
        check(sameBits(&before, &pausedAfter, sizeof(before)), "a paused wind leaves the clouds where they were");
        settings.paused = false;
        settings.speed = 0.0f;
        wind.Configure(settings);
        const glm::vec2 calmBefore = cloudsOffset(wind);
        for (int frame = 0; frame < 120; ++frame) { wind.Advance(dt); }
        const glm::vec2 calmAfter = cloudsOffset(wind);
        check(sameBits(&calmBefore, &calmAfter, sizeof(calmBefore)), "a calm wind leaves the clouds where they were");
    }
}

#endif   // PF_TEST_STAGE >= 7

} // namespace

int main()
{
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
#if PF_TEST_STAGE >= 6
    stage6();
#endif
#if PF_TEST_STAGE >= 7
    stage7();
#endif
    if (g_failures != 0)
    {
        std::cout << g_failures << " of " << g_checks << " checks failed, stage " << PF_TEST_STAGE << ".\n";
        return 1;
    }
    std::cout << "PASS: plant wind, stage " << PF_TEST_STAGE << " (" << g_checks << " checks)\n";
    return 0;
}
