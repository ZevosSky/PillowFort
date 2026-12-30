///========================================================
/// @author Gary Yang
/// @brief  Chapter 58's supplied test: the grass canopy's statistics on the CPU, one stage per section
/// @copyright (C) Gary 2026
///========================================================
// The reader raises this as the chapter grows the code: 0 in section 1 (Horizon's grass schedule and tiles, read from the
// engine as it is), 1 in section 2 (the gap law), 2 in section 3 (the cards' share), 3 in section 4 (the fold of the
// read-back capture), 4 in section 5 (the block's packing), 5 in section 7 (the visible layer's weights) and 6 in section 8
// (the hand-over: the cards' outer fade band). Stage 5 is section 7's: the terrain's visible layer; stage 6 is section 8's:
// the band's schedule, which needs no device (GrassField::PackParameters is a member of a class that holds one, so the
// band's packing is read in the engine, not here). Everything that names a type or a header a section adds is compiled only from that stage, so this
// file builds at stage 0 with none of the chapter's code. No device is created.
#define PF_TEST_STAGE 0   // raised in each section of Chapter 58

// Set to 1 to swap the cards' share for a wrong one inside this test: a ramp that ignores the band's narrowing
// near full density, D - b / 2. Stage 2 must then fail. Set to 2 to fold the capture with a wrong copy that averages each
// texel's unpremultiplied height (x / alpha) instead of dividing the sums: stage 3 must then fail. Set to 3 to sum the
// visible layer from the bottom row up instead of the top row down: stage 5 must then fail. Controls 1, 2 and 3 break
// this test's own copy of a step, not your code (control 3 breaks the weights loop in `layerWeights`; your loop is in the
// terrain's shader). Control 4 is the one that breaks your code, and has no switch here: in Shaders/Grass/GrassCanopy.h
// make grassCanopyLayerShare count a piece under the ground, `max(min(high, layerHeight) - low, 0.0f)` for
// `max(min(high, layerHeight) - max(low, 0.0f), 0.0f)`. Stage 5 must then fail (a slope rising above the eye, a wall across
// the ray and a crest the ray crosses each put pieces under the ground). Put the line back, and set the switch back to 0.
#define GRASS_CANOPY_TEST_CONTROL 0

#include "Grass/GrassClumpSource.h"
#include "PillowFort/Demos/Grass/GrassBounds.h"
#include "PillowFort/Demos/Grass/GrassField.h"
#if PF_TEST_STAGE >= 1
#include "Grass/GrassCanopy.h"
#endif
#if PF_TEST_STAGE >= 3
#include "PillowFort/Demos/Grass/GrassCanopyTable.h"
#include <glm/gtc/packing.hpp>
#endif
#if PF_TEST_STAGE >= 4
#include "Horizon/GrassCanopyBlock.h"
#include "PillowFort/Demos/Horizon/CoastalArea.h"
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <random>
#include <vector>

namespace {

using namespace pf::demos::grass;

int g_failures = 0;
int g_checks = 0;

void check(bool condition, const char* message)
{
    ++g_checks;
    if (!condition) { ++g_failures; std::cout << "FAIL: " << message << "\n"; }
}

bool closeTo(double a, double b, double tolerance)
{
    return std::abs(a - b) <= tolerance;
}

// ------------------------------------------------------------------------------------------------
// Stage 0 (section 1): Horizon's grass, as the engine has it
// ------------------------------------------------------------------------------------------------
// Horizon's grass settings are hand-copied here, so this test needs no device. They are CoastalArea's constructor's, which the
// program overrode only by command line until section 8; since then the program's own defaults set the reach to 120 m with a
// 30 m band (Main.cpp), and stage 6 checks that pair. Where each comes from:
//   CoastalArea.cpp, CoastalArea::CoastalArea, lines 44-47: bladesPerSide 24, maxDistance 42, densityStart 12, densityEnd 42.
//   GrassField.h, GrassSettings' defaults, which the constructor leaves alone: morphBand 4 (line 38), farDensity 0.15
//   (line 42), fadeBand 0.08 (line 43), clumpSize 1.5 (line 49), clumpPull 0.35 (line 50), clumpHeight 0.4 (line 52),
//   workSpan 4 (line 99); GrassField::TILE_SIZE 4 (line 226).
constexpr float CLUMP_SIZE = 1.5f, CLUMP_PULL = 0.35f, CLUMP_HEIGHT = 0.4f;
constexpr uint32_t WORK_SPAN = 4;
constexpr float REACH = 42.0f;

GrassParameters horizonGrass()
{
    GrassParameters grass{};
    grass.tileSize = GrassField::TILE_SIZE;
    grass.bladesPerSide = 24;
    // The clump's shape, which grassClumpBounds reads (stage 3): GrassSettings' defaults, which Horizon leaves alone.
    grass.shapeMin = { 0.35f, 0.035f, 0.10f, 0.10f };
    grass.shapeMax = { 0.70f, 0.055f, 0.45f, 0.50f };
    grass.clumpSize = CLUMP_SIZE;
    grass.clumpPull = CLUMP_PULL;
    grass.clumpFacing = 0.6f;
    grass.clumpHeight = CLUMP_HEIGHT;
    grass.morphBand = 4.0f;
    grass.densityStart = 12.0f;
    grass.densityEnd = 42.0f;
    grass.maxDistance = REACH;
    grass.farDensity = 0.15f;
    grass.fadeBand = 0.08f;
    return grass;
}

void stage0()
{
    const GrassParameters grass = horizonGrass();

    // The schedule: every clump grows inside densityStart, the population thins to farDensity by densityEnd.
    check(grassPopulationDensity(grass, 12.0f) == 1.0f, "the schedule is full at densityStart (12 m)");
    const float mixAt30 = 1.0f + (0.15f - 1.0f) * 0.6f;   // 18 of the 30 metres between 12 and 42
    check(closeTo(grassPopulationDensity(grass, 30.0f), mixAt30, 1e-6), "the schedule at 30 m is the mix of 1 and farDensity");
    check(closeTo(grassPopulationDensity(grass, 42.0f), 0.15, 1e-6), "the schedule ends at farDensity (42 m)");

    // The reach factor: 1 well inside, 0 at the reach, the last morphBand metres a smoothstep.
    check(grassPopulationReach(grass, 20.0f) == 1.0f, "the reach factor is 1 well inside the reach");
    check(grassPopulationReach(grass, 38.0f) == 1.0f, "the reach factor is 1 where its fade begins (42 - 4 m)");
    check(grassPopulationReach(grass, 42.0f) == 0.0f, "the reach factor is 0 at the reach");

    // One clump per grassClumpWidth squared: 4 blades of a 24-blade, 4 m tile are 0.6667 m wide.
    const float width = grassClumpWidth(grass);
    check(closeTo(1.0 / (double(width) * width), 2.25, 1e-4), "Horizon has 2.25 clumps per square metre");

    // The tiles the field is dispatched over, selected exactly as CoastalArea::Prepare does.
    const float rootReach = capturedClumpRootReach(CLUMP_SIZE, CLUMP_PULL, GrassField::TILE_SIZE, int(grass.bladesPerSide),
                                                   CLUMP_HEIGHT);
    for (const float reach : { 42.0f, 120.0f, 160.0f, 200.0f })
    {
        std::vector<GrassTile> tiles;
        tiles.reserve(GrassField::MAX_TILES);
        const auto selection = selectGrassPatches(1.7f, -3.2f, reach, rootReach, 32.0f, GrassField::TILE_SIZE, WORK_SPAN,
            GrassField::MAX_TILES, [](int, int, uint32_t) { return true; },
            [&](int x, int z, uint32_t span, uint32_t) { tiles.push_back({ .x = x, .z = z, .span = span }); });
        check(bool(selection) && selection.count == tiles.size() && selection.count > 0
              && selection.count <= GrassField::MAX_TILES, "the tiles of a reach are selected within MAX_TILES");

        // GrassField::Frame's ceiling (GrassField.cpp lines 190-210): the padded dispatch is the largest record times the count.
        uint32_t largest = 0;
        for (const GrassTile& tile : tiles) { largest = std::max(largest, grassWorkClumps(tile, grass.bladesPerSide)); }
        check(uint64_t(largest) * tiles.size() <= GrassField::MAX_DISPATCH_CLUMPS, "the padded dispatch holds its ceiling");
        std::cout << "reach " << reach << " m: " << selection.count << " tiles, " << selection.examined << " examined\n";
    }
}

#if PF_TEST_STAGE >= 1

// ------------------------------------------------------------------------------------------------
// Stage 1 (section 2): the gap law of a random field
// ------------------------------------------------------------------------------------------------
constexpr double PI = 3.14159265358979323846;

// The fraction of rays that meet no card. A card is a vertical rectangle, width w, height H, turned at random; the cards
// are a Poisson field of n per square metre of ground. Each ray draws its own field, over the strip its cards could touch
// (the ray's horizontal run, widened by half a card at each end and each side): that is the same field a large square would
// give, without the cost of the square, and it makes the rays independent, so the binomial error below is the true one.
double unhitFraction(double elevation, double n, double w, double H, int rays, std::mt19937& random)
{
    const double cosE = std::cos(elevation), sinE = std::sin(elevation), tanE = sinE / cosE;
    const double run = H / tanE;   // how far the ray travels across the ground while it climbs through the cards' height
    const double length = run + w, breadth = w;
    std::poisson_distribution<int> count(n * length * breadth);
    std::uniform_real_distribution<double> unit(0.0, 1.0);
    int clear = 0;
    for (int ray = 0; ray < rays; ++ray)
    {
        // The ray starts at the origin and heads along +x; z is across it.
        bool hit = false;
        for (int card = count(random); card > 0 && !hit; --card)
        {
            const double cx = -0.5 * w + unit(random) * length, cz = (unit(random) - 0.5) * breadth;
            const double yaw = 2.0 * PI * unit(random);
            const double s = std::sin(yaw), c = std::cos(yaw);
            if (std::abs(s) < 1e-12) { continue; }   // the card's plane is parallel to the ray
            // The card's plane is n . (p - centre) = 0 with n = (-s, c); the ray's ground point is (x, 0).
            const double x = cx - cz * c / s;
            if (x <= 0.0 || x * tanE > H) { continue; }   // behind the floor point, or above the card's top
            if (std::abs(c * (x - cx) - s * cz) <= 0.5 * w) { hit = true; }
        }
        if (!hit) { ++clear; }
    }
    return double(clear) / double(rays);
}

void stage1()
{
    // Section 2: the gap law, against rays through cards at random.
    const double w = 0.3, H = 1.0;
    const struct { double elevationDegrees, n; } cases[] = { { 45.0, 12.0 }, { 25.0, 1.5 }, { 8.0, 1.0 }, { 2.0, 0.5 } };
    std::mt19937 random(58u);
    constexpr int RAYS = 100000;
    for (const auto& item : cases)
    {
        const double elevation = item.elevationDegrees * PI / 180.0;
        // A card turned at random shows a mean width of (2 / pi) w, and its height H cos e from the side.
        const float area = float((2.0 / PI) * w * H * std::cos(elevation));
        const float tau = grassCanopyOpticalDepth(float(item.n), area, 1.0f, 1.0f, float(std::sin(elevation)));
        const double expected = std::exp(-double(tau));
        const double measured = unhitFraction(elevation, item.n, w, H, RAYS, random);
        const double tolerance = 4.0 * std::sqrt(expected * (1.0 - expected) / RAYS) + 0.003;
        std::cout << "elevation " << item.elevationDegrees << " deg, n " << item.n << ": tau " << tau
                  << ", gaps " << measured << " measured, " << expected << " from the law\n";
        check(tau >= 0.3f && tau <= 3.0f, "the case's optical depth is in the range the law is tested over");
        check(closeTo(measured, expected, tolerance), "the gaps rays find match exp(-tau)");
    }

    check(grassCanopyCover(0.0f) == 0.0f, "no optical depth hides nothing");
    check(grassCanopyCover(0.5f) < grassCanopyCover(1.0f) && grassCanopyCover(1.0f) < grassCanopyCover(2.0f),
          "the cover grows with the optical depth");
    check(grassCanopyCover(20.0f) > 0.999f, "a deep layer hides the ground");
    check(grassCanopyOpticalDepth(2.25f, 0.2f, 0.0f, 1.0f, 0.5f) == 0.0f, "nothing missing is nothing to hide");
    check(grassCanopyOpticalDepth(2.25f, 0.2f, 1.0f, 1.0f, 0.001f) == grassCanopyOpticalDepth(2.25f, 0.2f, 1.0f, 1.0f, GRASS_CANOPY_MIN_SINE),
          "ground seen edge-on is computed at the smallest sine");

}

#endif   // PF_TEST_STAGE >= 1

#if PF_TEST_STAGE >= 2

// ------------------------------------------------------------------------------------------------
// Stage 2 (section 3): the cards' share, against the generator
// ------------------------------------------------------------------------------------------------
// The cards' share under test: the chapter's, or with the control the wrong one.
float cardShare(float density, float fadeBand)
{
#if GRASS_CANOPY_TEST_CONTROL == 1
    const float b = fadeBand;
    return density >= 1.0f ? 1.0f : std::max(density - 0.5f * b, 0.0f);
#else
    return grassCardShare(density, fadeBand);
#endif
}

void stage2()
{
    // The share against the generator, averaged over the clumps' ranks.
    constexpr int STEPS = 100000;   // midpoint rule; 200,000 steps would double the run for no change at 1e-5
    const float bands[] = { 0.08f, 0.25f, 0.001f };
    const float habitats[] = { 1.0f, 0.55f, 0.2f };
    std::vector<float> densities;
    for (int step = 0; step <= 100; ++step) { densities.push_back(0.01f * float(step)); }
    for (const float extra : { 0.04f, 0.08f, 0.92f, 0.99f, 0.999f, 0.9999f }) { densities.push_back(extra); }
    double worst = 0.0;
    for (const float b : bands)
    {
        for (const float h : habitats)
        {
            for (const float D : densities)
            {
                double sum = 0.0;
                for (int i = 0; i < STEPS; ++i)
                {
                    sum += grassPopulationCoverage(D, h, (float(i) + 0.5f) / float(STEPS), b);
                }
                const double difference = std::abs(sum / STEPS / h - double(cardShare(D, b)));
                if (difference > 1e-5) { std::cout << "  band " << b << ", habitat " << h << ", density " << D << ": " << difference << "\n"; }
                worst = std::max(worst, difference);
            }
        }
    }
    std::cout << "the share and the generator's mean coverage differ by at most " << worst << "\n";
    check(worst < 1e-5, "the cards' share is the generator's mean coverage");

    // Along Horizon's schedule.
    const GrassParameters grass = horizonGrass();
    const float habitat = 0.55f;
    bool partition = true, innerFull = true, outerEmpty = true;
    for (float distance = 0.0f; distance <= REACH + 5.0f; distance += 0.25f)
    {
        const float density = grassPopulationDensity(grass, distance) * grassPopulationReach(grass, distance);
        const float share = cardShare(density, grass.fadeBand);
        // The reader's missing share, so a share or a missing share that drift apart fail here (control 1 breaks the share).
        const float missing = grassCanopyMissingShare(habitat, density, grass.fadeBand);
        partition = partition && closeTo(habitat * share + missing, habitat, 1e-6);
        if (distance <= grass.densityStart) { innerFull = innerFull && missing == 0.0f; }
        if (distance >= REACH) { outerEmpty = outerEmpty && closeTo(missing, habitat, 1e-6); }
    }
    check(partition, "along the schedule the cards and what is missing make up the habitat");
    check(innerFull, "nothing is missing inside densityStart");
    check(outerEmpty, "everything is missing at and past the reach");
    for (const float distance : { 12.0f, 20.0f, 30.0f, 41.0f })
    {
        const float density = grassPopulationDensity(grass, distance) * grassPopulationReach(grass, distance);
        std::cout << "at " << distance << " m the cards draw " << cardShare(density, grass.fadeBand) << " of the clumps\n";
    }
}

#endif   // PF_TEST_STAGE >= 2

#if PF_TEST_STAGE >= 3

// ------------------------------------------------------------------------------------------------
// Stage 3 (section 4): the fold of the read-back capture, against a capture built by hand
// ------------------------------------------------------------------------------------------------
// The capture as the GPU's copy lays it out, written here from the layout and not from the fold's indexing: three images
// back to back (material, normal and depth, face normal), each layer after layer, each layer 16 rows of 16 texels, 4 halves
// a texel; row 0 is the top of the image. The images hold values premultiplied by coverage, as the bake leaves them: it
// clears to 0 and writes alpha 1 where a blade covers, and the mips average, so a texel holds (value * alpha, alpha).
constexpr uint32_t SIDE = 16;

size_t halfOffset(uint32_t image, uint32_t layer, uint32_t y, uint32_t x, uint32_t channel)
{
    return ((size_t(image) * GRASS_CLUMP_LAYERS + layer) * SIDE * SIDE + size_t(y) * SIDE + x) * 4 + channel;
}

// GrassClumpBake.vert.glsl: azimuth = view % 8, elevation = (view / 8) % 7, variant = view / 56.
uint32_t bakeLayer(uint32_t variant, uint32_t elevation, uint32_t azimuth)
{
    return variant * 56 + elevation * 8 + azimuth;
}

#if GRASS_CANOPY_TEST_CONTROL == 2
// Control 2's wrong fold: the right one, but each row's height is the mean over its covered texels of x / alpha.
GrassCanopyTable wrongFold(const std::vector<uint16_t>& halves, const GrassParameters& parameters)
{
    GrassCanopyTable table = foldCanopyTable(halves, parameters);
    for (uint32_t y = 0; y < SIDE; ++y)
    {
        double sum = 0.0;
        int count = 0;
        for (uint32_t variant = 0; variant < GRASS_CLUMP_VARIANTS; ++variant)
        {
            for (uint32_t azimuth = 0; azimuth < GRASS_CLUMP_AZIMUTHS; ++azimuth)
            {
                const uint32_t layer = bakeLayer(variant, 1, azimuth);
                for (uint32_t x = 0; x < SIDE; ++x)
                {
                    const double alpha = glm::unpackHalf1x16(halves[halfOffset(0, layer, y, x, 3)]);
                    if (alpha <= 0.0) { continue; }
                    sum += glm::unpackHalf1x16(halves[halfOffset(0, layer, y, x, 0)]) / alpha;
                    ++count;
                }
            }
        }
        table.t[y] = count ? float(sum / count) : 0.0f;
    }
    return table;
}
#endif

void stage3()
{
    const GrassParameters grass = horizonGrass();
    std::vector<uint16_t> halves(size_t(3) * GRASS_CLUMP_LAYERS * SIDE * SIDE * 4, 0);
    auto put = [&](uint32_t image, uint32_t layer, uint32_t y, uint32_t x, glm::vec4 value)
    {
        for (uint32_t channel = 0; channel < 4; ++channel)
        {
            halves[halfOffset(image, layer, y, x, channel)] = glm::packHalf1x16(value[int(channel)]);
        }
    };

    // Coverage in eighths, so a half holds it exactly, varying across texels, layers and elevations. At elevation row 1, image
    // row 5 is bare and row 12 holds one texel, which carries the normals' check. The height x is in eighths too and does not
    // follow the coverage, so a mean of x / alpha is not the coverage-weighted mean.
    constexpr uint32_t BARE_ROW = 5, SINGLE_ROW = 12, SINGLE_VARIANT = 2, SINGLE_AZIMUTH = 3, SINGLE_X = 4;
    std::array<double, GRASS_CLUMP_ELEVATIONS> coverageSum{};
    std::array<double, SIDE> alphaSum{}, heightSum{};
    double wholeAlpha = 0.0, wholeHeight = 0.0;
    // Per variant, so the expectations below are means over the variants of products and not products of means: alpha
    // summed over a variant's layers of each elevation row, and over the layers and texels of each image row at row 1.
    std::array<std::array<double, GRASS_CLUMP_ELEVATIONS>, GRASS_CLUMP_VARIANTS> variantCoverage{};
    std::array<std::array<double, SIDE>, GRASS_CLUMP_VARIANTS> variantRowAlpha{};
    for (uint32_t variant = 0; variant < GRASS_CLUMP_VARIANTS; ++variant)
    {
        for (uint32_t elevation = 0; elevation < GRASS_CLUMP_ELEVATIONS; ++elevation)
        {
            for (uint32_t azimuth = 0; azimuth < GRASS_CLUMP_AZIMUTHS; ++azimuth)
            {
                const uint32_t layer = bakeLayer(variant, elevation, azimuth);
                for (uint32_t y = 0; y < SIDE; ++y)
                {
                    for (uint32_t x = 0; x < SIDE; ++x)
                    {
                        float alpha = float((variant * 5 + elevation * 3 + azimuth * 7 + y * 11 + x * 13) % 9) / 8.0f;
                        const float height = float((variant * 3 + azimuth + y * 5 + x * 7 + 1) % 9) / 8.0f;
                        if (elevation == 1 && y == BARE_ROW) { alpha = 0.0f; }
                        // Variant v is bare for its top 2v image rows and its bottom v rows at elevation row 1: the covered
                        // heights differ (16, 13, 10 and 7 rows), and so does each variant's coverage there.
                        if (elevation == 1 && (y < 2 * variant || y >= SIDE - variant)) { alpha = 0.0f; }
                        if (elevation == 1 && y == SINGLE_ROW)
                        {
                            alpha = variant == SINGLE_VARIANT && azimuth == SINGLE_AZIMUTH && x == SINGLE_X ? 0.5f : 0.0f;
                        }
                        put(0, layer, y, x, { height * alpha, 0.0f, 0.0f, alpha });
                        coverageSum[elevation] += alpha;
                        variantCoverage[variant][elevation] += alpha;
                        if (elevation == 1)
                        {
                            variantRowAlpha[variant][y] += alpha;
                            alphaSum[y] += alpha;
                            heightSum[y] += double(height) * alpha;
                            wholeAlpha += alpha;
                            wholeHeight += double(height) * alpha;
                        }
                    }
                }
            }
        }
    }

    // The one texel whose normal and face are known: coverage 0.5, so both are stored halved. The face points away from the
    // view (the fold flips it toward the view, as the fragment kernel does); the rounded normal leans off it.
    const uint32_t singleLayer = bakeLayer(SINGLE_VARIANT, 1, SINGLE_AZIMUTH);
    const glm::vec3 direction = grassClumpDirection(SINGLE_AZIMUTH, 1), right = grassClumpRight(SINGLE_AZIMUTH);
    const glm::vec3 up = glm::cross(direction, right);
    const glm::vec3 face0 = -direction, rounded0 = glm::normalize(-direction * 0.75f + right * 0.5f + up * 0.25f);
    put(1, singleLayer, SINGLE_ROW, SINGLE_X, glm::vec4(0.5f * rounded0, 0.0f));
    put(2, singleLayer, SINGLE_ROW, SINGLE_X, glm::vec4(0.5f * face0, 0.5f));

    // The expectation uses what the halves hold, unscaled by the coverage the fold divides out.
    const auto stored = [&](uint32_t image) -> glm::vec3
    {
        const size_t base = halfOffset(image, singleLayer, SINGLE_ROW, SINGLE_X, 0);
        return 2.0f * glm::vec3(glm::unpackHalf1x16(halves[base]), glm::unpackHalf1x16(halves[base + 1]),
                                glm::unpackHalf1x16(halves[base + 2]));
    };
    const glm::vec3 roundedStored = stored(1), faceStored = stored(2);
    const glm::vec3 oriented = grassClumpOrientNormal(roundedStored, faceStored, direction);
    const glm::vec3 flipped = glm::dot(faceStored, direction) < 0.0f ? -faceStored : faceStored;
    const glm::vec3 expectedNormal(glm::dot(oriented, right), glm::dot(oriented, up), glm::dot(oriented, direction));
    const glm::vec3 expectedFace(glm::dot(flipped, right), glm::dot(flipped, up), glm::dot(flipped, direction));

#if GRASS_CANOPY_TEST_CONTROL == 2
    const GrassCanopyTable table = wrongFold(halves, grass);
#else
    const GrassCanopyTable table = foldCanopyTable(halves, grass);
#endif
    check(table.valid, "the fold of a capture is valid");

    // The variants' squares differ in size, and so do their coverages (above), so the clump's mean area is a mean over the
    // variants of coverage x side^2, which a product of the two means does not equal.
    std::array<double, GRASS_CLUMP_VARIANTS> side{};
    double sideSquareSum = 0.0;
    for (uint32_t variant = 0; variant < GRASS_CLUMP_VARIANTS; ++variant)
    {
        side[variant] = grassClumpBounds(grass, variant).w;
        sideSquareSum += side[variant] * side[variant];
    }
    const double scaleSquare = 1.0 + double(CLUMP_HEIGHT) * CLUMP_HEIGHT / 3.0;   // E[scale^2] for scale 1 +- clumpHeight
    const double meanSideSquare = sideSquareSum / GRASS_CLUMP_VARIANTS;

    // Each elevation row's mean projected area: the mean over the variants of (that variant's coverage x its own side^2) x
    // E[scale^2], and coverage x cardArea must equal it.
    bool areaOk = true, productDiffers = false;
    for (uint32_t elevation = 0; elevation < GRASS_CLUMP_ELEVATIONS; ++elevation)
    {
        double meanArea = 0.0;
        for (uint32_t variant = 0; variant < GRASS_CLUMP_VARIANTS; ++variant)
        {
            meanArea += variantCoverage[variant][elevation] / double(8 * SIDE * SIDE) * side[variant] * side[variant];
        }
        meanArea = meanArea / GRASS_CLUMP_VARIANTS * scaleSquare;
        areaOk = areaOk && closeTo(double(table.coverage[elevation]) * table.cardArea, meanArea, 1e-4 * meanArea);
        // A product of means (mean coverage x mean side^2 x E[scale^2]) is another number here.
        const double productOfMeans = coverageSum[elevation] / double(32 * SIDE * SIDE) * meanSideSquare * scaleSquare;
        if (elevation == 1 && std::abs(productOfMeans - meanArea) > 1e-3 * meanArea) { productDiffers = true; }
    }
    check(areaOk, "each elevation row's coverage x card area is the mean over the variants of coverage x side^2 x E[scale^2]");
    check(productDiffers, "the synthetic capture tells a mean of products from a product of means at elevation row 1");

    // The covered height: each variant's side times its covered image rows (first to last, mean alpha above 1e-4) over 16,
    // averaged over the variants, times E[scale] = 1.
    double expectedHeight = 0.0, meanSide = 0.0;
    for (uint32_t variant = 0; variant < GRASS_CLUMP_VARIANTS; ++variant)
    {
        int first = -1, last = -1;
        for (uint32_t y = 0; y < SIDE; ++y)
        {
            if (variantRowAlpha[variant][y] / double(8 * SIDE) > 1e-4)
            {
                if (first < 0) { first = int(y); }
                last = int(y);
            }
        }
        expectedHeight += side[variant] * double(last - first + 1) / double(SIDE);
        meanSide += side[variant];
    }
    expectedHeight /= GRASS_CLUMP_VARIANTS;
    meanSide /= GRASS_CLUMP_VARIANTS;
    check(table.layerHeight > 0.0f && closeTo(table.layerHeight, expectedHeight, 1e-4 * expectedHeight),
          "the layer height is the mean over the variants of side x covered rows / 16");
    check(expectedHeight < 0.9 * meanSide, "the synthetic variants cover fewer rows than the whole image");
    std::cout << "layer height " << table.layerHeight << " m\n";

    // The rows at 0 degrees: c, the coverage-weighted height, and the bare row.
    bool cOk = true, tOk = true, finite = true;
    for (uint32_t y = 0; y < SIDE; ++y)
    {
        cOk = cOk && closeTo(table.c[y], alphaSum[y] / double(32 * SIDE), 1e-5);
        const double expectedT = alphaSum[y] > 0.0 ? heightSum[y] / alphaSum[y] : 0.0;
        tOk = tOk && closeTo(table.t[y], expectedT, 1e-5);
        finite = finite && std::isfinite(table.t[y]) && std::isfinite(table.normal[y].x) && std::isfinite(table.normal[y].y)
                 && std::isfinite(table.normal[y].z) && std::isfinite(table.face[y].x) && std::isfinite(table.face[y].y)
                 && std::isfinite(table.face[y].z);
    }
    check(cOk, "c is the mean alpha of each image row at elevation row 1");
    check(tOk, "t is the coverage-weighted mean: the sum of premultiplied x over the sum of alpha");
    check(table.c[BARE_ROW] == 0.0f && table.t[BARE_ROW] == 0.0f && glm::length(table.normal[BARE_ROW]) == 0.0f &&
          glm::length(table.face[BARE_ROW]) == 0.0f, "a row with no coverage has c, t and normals 0");
    check(finite, "no row's t, normal or face is NaN or infinite");
    check(closeTo(table.wholeT, wholeHeight / wholeAlpha, 1e-5), "the whole clump's t is the same weighted mean over all rows");

    // The known texel, in the view basis (right, up, toward the eye).
    check(glm::length(table.normal[SINGLE_ROW] - expectedNormal) < 2e-3f, "a known normal maps into the view basis");
    check(glm::length(table.face[SINGLE_ROW] - expectedFace) < 2e-3f, "a known face is flipped toward the eye and mapped");
    check(closeTo(table.face[SINGLE_ROW].z, 1.0, 2e-3), "a face that pointed away from the eye ends up toward it");

    // The card and the clumps: the mean square of the bounds' size times E[scale^2], and one clump per width squared.
    double area = 0.0;
    for (uint32_t variant = 0; variant < GRASS_CLUMP_VARIANTS; ++variant)
    {
        area += side[variant] * side[variant];
    }
    const double expectedArea = area / GRASS_CLUMP_VARIANTS * (1.0 + double(CLUMP_HEIGHT) * CLUMP_HEIGHT / 3.0);
    check(table.cardArea > 0.0f && closeTo(table.cardArea, expectedArea, 1e-4 * expectedArea),
          "the card area is the bounds' mean square times E[scale^2]");
    check(closeTo(table.clumpsPerSquareMetre, 2.25, 1e-4), "Horizon has 2.25 clumps per square metre in the table");
    std::cout << "card area " << table.cardArea << " m^2, " << table.clumpsPerSquareMetre << " clumps per square metre\n";
}

#endif   // PF_TEST_STAGE >= 3

#if PF_TEST_STAGE >= 4

// ------------------------------------------------------------------------------------------------
// Stage 4 (section 5): the table in its block
// ------------------------------------------------------------------------------------------------
// A table whose every value is its own number, so a value put in the wrong place cannot match by accident, and the packing
// of Horizon's grass settings (stage 0's), checked member by member against the header's comments.
void stage4()
{
    using pf::demos::horizon::GrassCanopyBlock;
    using pf::demos::horizon::makeGrassCanopyBlock;

    GrassParameters packed = horizonGrass();
    packed.rootColor = { 0.11f, 0.12f, 0.13f, 0.0f };
    packed.tipColor = { 0.21f, 0.22f, 0.23f, 0.0f };
    packed.dryColor = { 0.31f, 0.32f, 0.33f, 0.0f };
    packed.roughness = 0.41f;
    packed.rootRoughness = 0.42f;
    packed.specular = 0.43f;
    packed.translucency = 0.51f;
    packed.rootOcclusion = 0.52f;
    packed.highlightModel = 2;
    packed.gustBrightness = 0.54f;
    packed.debugView = 3;
    packed.clumpDryness = 0.8f;

    IslandGrassPush push{};
    push.groundAffinity = { 1.0f, 0.25f, 0.4f, 0.2f };
    push.conditions = { 0.0f, 0.6f, 2.0f, 0.7f };

    GrassCanopyTable table;
    table.valid = true;
    for (size_t elevation = 0; elevation < table.coverage.size(); ++elevation) { table.coverage[elevation] = 0.01f * float(elevation + 1); }
    for (size_t row = 0; row < table.c.size(); ++row)
    {
        const float r = float(row);
        table.c[row] = 0.02f * (r + 1.0f);
        table.t[row] = 0.03f * (r + 1.0f);
        table.normal[row] = { 0.1f + r, 0.2f + r, 0.3f + r };
        table.face[row] = { 0.4f + r, 0.5f + r, 0.6f + r };
    }
    table.wholeT = 0.77f;
    table.wholeNormal = { 7.1f, 7.2f, 7.3f };
    table.wholeFace = { 8.1f, 8.2f, 8.3f };
    table.layerHeight = 0.65f;
    table.cardArea = 0.09f;
    table.clumpsPerSquareMetre = 2.25f;

    const GrassCanopyBlock block = makeGrassCanopyBlock(packed, push, table, false, true);
    check(block.schedule == glm::vec4(12.0f, 42.0f, 0.15f, 0.08f), "schedule: densityStart, densityEnd, farDensity, fadeBand");
    check(block.reach == glm::vec4(42.0f, 4.0f, 2.25f, 0.09f), "reach: maxDistance, the card band, clumps per square metre, card area");
    check(block.control == glm::vec4(1.0f, 0.0f, 3.0f, 0.4f), "control: draws, the cover view off, the debug view, half the dryness");
    check(makeGrassCanopyBlock(packed, push, table, true, true).control.y == 1.0f, "the cover view is control.y");
    check(block.affinity == push.groundAffinity, "affinity is the push's groundAffinity");
    check(block.conditions == push.conditions, "conditions is the push's conditions");
    check(block.rootColor == glm::vec4(0.11f, 0.12f, 0.13f, 0.41f), "rootColor carries roughness in w");
    check(block.tipColor == glm::vec4(0.21f, 0.22f, 0.23f, 0.42f), "tipColor carries rootRoughness in w");
    check(block.dryColor == glm::vec4(0.31f, 0.32f, 0.33f, 0.43f), "dryColor carries specular in w");
    check(block.light == glm::vec4(0.51f, 0.52f, 2.0f, 0.54f), "light: translucency, rootOcclusion, highlightModel, gustBrightness");
    check(block.coverage[0] == glm::vec4(table.coverage[0], table.coverage[1], table.coverage[2], table.coverage[3]),
          "coverage[0] holds elevation rows 0 to 3");
    check(block.coverage[1] == glm::vec4(table.coverage[4], table.coverage[5], table.coverage[6], 0.0f),
          "coverage[1] holds elevation rows 4 to 6");
    bool rowsOk = true;
    for (size_t row = 0; row < table.c.size(); ++row)
    {
        rowsOk = rowsOk && block.rows[row] == glm::vec4(table.c[row], table.t[row], 0.0f, 0.0f)
                 && block.rowNormal[row] == glm::vec4(table.normal[row], 0.0f)
                 && block.rowFace[row] == glm::vec4(table.face[row], 0.0f);
    }
    check(rowsOk, "each image row's c, t, normal and face land in rows, rowNormal and rowFace");
    check(block.wholeNormal == glm::vec4(7.1f, 7.2f, 7.3f, 0.77f), "wholeNormal carries the whole clump's t in w");
    check(block.wholeFace == glm::vec4(8.1f, 8.2f, 8.3f, 0.65f), "wholeFace carries the table's layerHeight in w");

    // The two resolutions the kernel makes: densityEnd 0 is the reach, and the card band is at least a metre.
    packed.densityEnd = 0.0f;
    packed.morphBand = 0.25f;
    const GrassCanopyBlock resolved = makeGrassCanopyBlock(packed, push, table, false, true);
    check(resolved.schedule.y == 42.0f, "densityEnd 0 resolves to maxDistance");
    check(resolved.reach.y == 1.0f, "the card band is max(morphBand, 1)");

    // control.y is 1 only with both draws and coverView.
    const GrassCanopyBlock cover = makeGrassCanopyBlock(packed, push, table, true, true);
    check(cover.control.y == 1.0f, "coverView with draws sets control.y");
    const GrassCanopyBlock coverOff = makeGrassCanopyBlock(packed, push, table, true, false);
    check(coverOff.control.y == 0.0f, "coverView without draws leaves control.y zero");
    const GrassCanopyBlock noCover = makeGrassCanopyBlock(packed, push, table, false, true);
    check(noCover.control.y == 0.0f, "draws without coverView leaves control.y zero");

    // Nothing draws without the grass or without a table: every byte zero.
    const GrassCanopyBlock off = makeGrassCanopyBlock(packed, push, table, true, false);
    bool zero = true;
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&off);
    for (size_t i = 0; i < sizeof(off); ++i) { zero = zero && bytes[i] == 0; }
    check(zero, "draws false gives an all-zero block, the cover view or not");
}

#endif   // PF_TEST_STAGE >= 4

#if PF_TEST_STAGE >= 5

// ------------------------------------------------------------------------------------------------
// Stage 5 (section 7): the visible layer's weights
// ------------------------------------------------------------------------------------------------
// The weights of the canopy's 16 image rows for a total optical depth lambda spread over the rows by their coverage c, taken
// front to back from row 0 (the blade tips) as the terrain's shader takes them.
std::array<double, 16> layerWeights(const std::array<float, 16>& c, float lambda)
{
    float sum = 0.0f;
    for (float value : c) { sum += value; }
    std::array<double, 16> weights{};
    float above = 0.0f;
#if GRASS_CANOPY_TEST_CONTROL == 3   // breaks this test's loop, not the terrain shader's
    for (int row = 15; row >= 0; --row)   // the wrong order: the bottom row first
#else
    for (int row = 0; row < 16; ++row)
#endif
    {
        const float rowDepth = lambda * c[row] / sum;
        weights[row] = grassCanopyRowWeight(above, rowDepth);
        above += rowDepth;
    }
    return weights;
}

void stage5()
{
    const std::array<std::array<float, 16>, 5> profiles = { {
        { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
        { 0, 0, 0, 0, 0.4f, 0.3f, 0.2f, 0.1f, 0.05f, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 },
        { 2, 0, 1, 0, 0, 0.5f, 0, 0, 0, 0.25f, 0, 0, 0, 0, 0, 0 },
    } };
    const float lambdas[] = { 1e-3f, 0.01f, 0.1f, 0.5f, 1.0f, 2.0f, 5.0f, 10.0f, 20.0f, 50.0f };

    bool coverOk = true;
    for (const auto& c : profiles)
    {
        for (float lambda : lambdas)
        {
            const auto weights = layerWeights(c, lambda);
            double total = 0.0;
            for (double weight : weights) { total += weight; }
            coverOk = coverOk && closeTo(total, double(grassCanopyCover(lambda)), 1e-5);
        }
    }
    check(coverOk, "the layers' weights sum to the cover of the whole depth, for every profile and depth");

    // A deep canopy hides the ground at its first covered row: the view never reaches the rows below.
    int deepProfiles = 0;
    bool deepOk = true;
    for (const auto& c : profiles)
    {
        float sum = 0.0f;
        for (float value : c) { sum += value; }
        int first = 0;
        while (c[first] == 0.0f) { ++first; }
        if (50.0f * c[first] / sum < 2.5f) { continue; }   // a first row too thin to hold 90 % of the cover even at 50
        ++deepProfiles;
        const auto weights = layerWeights(c, 50.0f);
        deepOk = deepOk && weights[first] > 0.9 * double(grassCanopyCover(50.0f));
    }
    check(deepProfiles >= 3, "at least three profiles have a first row thick enough for the deep test");
    check(deepOk, "at lambda 50 the first covered row takes more than 90 % of the cover");

    // A thin canopy lets every row show in proportion to its coverage: little lies in front of any of them.
    bool thinOk = true;
    for (const auto& c : profiles)
    {
        float sum = 0.0f;
        for (float value : c) { sum += value; }
        const auto weights = layerWeights(c, 1e-3f);
        double total = 0.0;
        for (double weight : weights) { total += weight; }
        for (int row = 0; row < 16; ++row)
        {
            thinOk = thinOk && closeTo(weights[row] / total, double(c[row] / sum), 1e-3);
        }
    }
    check(thinOk, "at lambda 1e-3 each weight over the total is its row's share of the coverage");

    // Chapter 58 section 7: on flat, homogeneous ground a ray at elevation e spends H / sin e metres in the layer, and the
    // march's per-metre extinction summed over that path is section 2's law at that elevation.
    bool extinctionOk = true;
    int  elevations   = 0;
    for (float height : { 0.15f, 0.3f, 1.2f })
    {
        for (float sine : { 0.03f, 0.1f, 0.3f, 0.7f, 1.0f })
        {
            if (sine < GRASS_CANOPY_MIN_SINE) { continue; }
            ++elevations;
            const float n = 2.25f, area = 0.04f, missing = 0.6f;
            const int   pieces = 64;
            const float path   = height / sine;
            double      summed = 0.0;
            for (int piece = 0; piece < pieces; ++piece)
            {
                summed += double(grassCanopyExtinction(n, area, missing, height)) * double(path) / double(pieces);
            }
            extinctionOk = extinctionOk && closeTo(summed, double(grassCanopyOpticalDepth(n, area, missing, 1.0f, sine)), 1e-5);
        }
    }
    check(elevations >= 10 && extinctionOk, "the extinction summed over the path H / sin e is the per-pixel optical depth");

    check(grassCanopyRowWeight(0.0f, 0.0f) == 0.0f, "an empty layer takes no share");
    check(grassCanopyRowWeight(40.0f, 1.0f) < 1e-15f, "a layer behind a deep canopy takes none of the view");

    // Chapter 58 section 7: the march. The shader's loop that reads the terrain stays in the shader; every decision it makes is
    // GrassCanopy.h's (how far it looks, where each piece ends, how much of a piece is inside the layer), and this loop calls
    // those same functions. A cross-section: x is the horizontal distance from the hit point toward the eye, y the height
    // above the hit point's ground, the eye is at (eyeX, eyeY) and groundHeight(x) is the ground's height at x.
    // `slopeAtHit` is the ground's slope there, dh/dx. A piece count other than CANOPY_MARCH_STEPS is this loop's own
    // refinement, in equal pieces, for the reference the shader's 8 are compared with.
    const double marchLayer = 0.8, marchN = 2.25, marchArea = 0.124, marchMissing = 0.6;
    auto marchDepth = [&](double eyeX, double eyeY, double slopeAtHit, int steps, const auto& groundHeight,
                          const auto& missingAt, double* lengthOut = nullptr, double* farthestOut = nullptr)
    {
        const double eyeDistance = std::hypot(eyeX, eyeY);
        const double viewX = eyeX / eyeDistance, viewY = eyeY / eyeDistance;
        // The gap between ray and ground grows at V.y less the ground's rise per metre along the ray: at the hit point
        // viewY - slopeAtHit x viewX (the shader's dot(V, N) / N.y), and on average the eye's height above its ground over
        // the distance.
        const double slopeClimb = viewY - slopeAtHit * viewX, eyeAboveGround = eyeY - groundHeight(eyeX);
        const float length = grassCanopyMarchLength(float(marchLayer), float(viewY), float(slopeClimb), float(eyeAboveGround),
                                                    float(eyeDistance));
        if (lengthOut != nullptr) { *lengthOut = length; }
        // The first piece starts at the hit point, on the ground, where the gap is 0.
        double depth = 0.0, farthest = 0.0, start = 0.0, startGap = 0.0;
        for (int i = 0; i < steps; ++i)
        {
            const double end = steps == CANOPY_MARCH_STEPS
                             ? double(grassCanopyMarchEnd(length, float(marchLayer), float(slopeClimb), i))
                             : (double(i) + 1.0) * double(length) / steps;
            farthest = std::max(farthest, end);
            const double endGap = end * viewY - groundHeight(end * viewX);
            const double share = double(grassCanopyLayerShare(float(startGap), float(endGap), float(marchLayer)));
            const double track = length > 0.0f ? 0.5 * (start + end) / double(length) : 0.0;
            depth += double(grassCanopyExtinction(float(marchN), float(marchArea), float(missingAt(track)), float(marchLayer)))
                   * share * (end - start);
            start = end;
            startGap = endGap;
        }
        if (farthestOut != nullptr) { *farthestOut = farthest; }
        return depth;
    };
    const double kPi = 3.14159265358979323846;
    auto flat = [](double) { return 0.0; };
    auto constantMissing = [&](double) { return marchMissing; };

    // Flat ground, a far eye: the march is section 2's law, at every elevation.
    bool flatOk = true;
    int  flatCases = 0;
    for (double sine : { 0.03, 0.1, 0.3, 0.7, 1.0 })
    {
        const double angle = std::asin(sine);
        const double eye = 1e5;
        const double depth = marchDepth(eye * std::cos(angle), eye * std::sin(angle), 0.0, CANOPY_MARCH_STEPS, flat, constantMissing);
        const double law = double(grassCanopyOpticalDepth(float(marchN), float(marchArea), float(marchMissing), 1.0f, float(sine)));
        flatOk = flatOk && closeTo(depth, law, 1e-5 * law);
        ++flatCases;
    }
    check(flatCases == 5 && flatOk, "on flat ground the march of the header's functions equals section 2's law to 1e-5");

    // An eye 2 m above flat ground, the hit point 10, 50 and 200 m away: the march never goes past the eye.
    bool eyeOk = true, eyeLawOk = true;
    for (double distanceToHit : { 10.0, 50.0, 200.0 })
    {
        double length = 0.0, farthest = 0.0;
        const double depth = marchDepth(distanceToHit, 2.0, 0.0, CANOPY_MARCH_STEPS, flat, constantMissing, &length, &farthest);
        const double eyeDistance = std::hypot(distanceToHit, 2.0);
        eyeOk = eyeOk && length <= eyeDistance && farthest <= eyeDistance;
        const double expected = marchN * marchArea * marchMissing * eyeDistance / 2.0;   // n A m / sin e
        eyeLawOk = eyeLawOk && closeTo(depth, expected, 1e-5 * expected);
    }
    check(eyeOk, "an eye 2 m above flat ground, the hit point 10, 50 and 200 m away: no piece reaches past the eye");
    check(eyeLawOk, "those marches still equal n A m / sin e, since the layer's path is shorter than the way to the eye");

    // An eye inside the layer, 0.3 m above the ground and half a metre from the hit point: the layer's path is longer than
    // the way to the eye, so the eye bounds the march and the depth is less than the whole layer would give.
    {
        double length = 0.0;
        const double depth = marchDepth(0.5, 0.3, 0.0, CANOPY_MARCH_STEPS, flat, constantMissing, &length);
        const double eyeDistance = std::hypot(0.5, 0.3);
        check(closeTo(length, eyeDistance, 1e-6), "an eye lower than the layer's path: the march is the distance to the eye");
        const double wholeLayer = marchN * marchArea * marchMissing * eyeDistance / 0.3;
        check(depth > 0.0 && depth < 0.99 * wholeLayer, "the march that stops at the eye counts less than the whole layer would");
    }

    // A slope rising above the eye: the ground between is higher than the eye, so every piece lies under it and counts nothing.
    {
        const double slope = 0.2;
        auto rising = [&](double x) { return slope * x; };
        double length = 0.0;
        const double depth = marchDepth(50.0, 2.0, slope, CANOPY_MARCH_STEPS, rising, constantMissing, &length);
        check(length <= std::hypot(50.0, 2.0) * (1.0 + 1e-6), "a slope rising above the eye: the march is bounded by the eye");   // float rounding
        check(depth == 0.0, "a slope rising above the eye: pieces under the ground count nothing");
    }

    // A wall of ground across the ray: the pieces wholly beyond it are under the ground and are not counted; those wholly before
    // it are, and the piece the wall stands in counts the share its two ends give.
    {
        auto wall = [](double x) { return x < 5.0 ? 0.0 : 3.0; };
        const double angle = 5.0 * kPi / 180.0;
        double length = 0.0;
        const double depth = marchDepth(1e5 * std::cos(angle), 1e5 * std::sin(angle), 0.0, CANOPY_MARCH_STEPS, wall,
                                        constantMissing, &length);
        int before = 0;
        for (int i = 0; i < CANOPY_MARCH_STEPS; ++i)
        {
            if (double(grassCanopyMarchEnd(float(length), float(marchLayer), float(std::sin(angle)), i)) * std::cos(angle) < 5.0)
            {
                ++before;
            }
        }
        const double perPiece = marchN * marchArea * marchMissing / marchLayer * length / CANOPY_MARCH_STEPS;
        check(before >= 1 && before < CANOPY_MARCH_STEPS, "the wall is crossed inside the march");
        // The wall's own piece: its start is on the level ground in front of the wall, its end under the wall's top.
        const double sine = std::sin(angle);
        const double wallStart = before >= 1
                               ? double(grassCanopyMarchEnd(float(length), float(marchLayer), float(sine), before - 1)) : 0.0;
        const double wallEnd = double(grassCanopyMarchEnd(float(length), float(marchLayer), float(sine), before));
        const double wallShare = double(grassCanopyLayerShare(float(wallStart * sine), float(wallEnd * sine - 3.0),
                                                              float(marchLayer)));
        check(wallShare > 0.0 && wallShare < 1.0 && closeTo(depth, (before + wallShare) * perPiece, 1e-5 * (before + 1) * perPiece),
              "only the pieces in front of the wall count, and of the one it stands in the share its two ends give");
    }

    // A crest the ray crosses inside the layer's reach, and the slope facing the camera with 8, 32 and 1024 pieces.
    std::cout << "march error against 1024 pieces (the shader's " << CANOPY_MARCH_STEPS << " and 32):\n";
    bool crestOk = true, stepOk = true;
    for (double degrees : { 1.0, 2.0, 5.0 })
    {
        const double angle = degrees * kPi / 180.0;
        const double eyeX = 1e5 * std::cos(angle), eyeY = 1e5 * std::sin(angle);
        const double run = marchLayer / std::sin(angle) * std::cos(angle);
        // A raised cosine, 1.5 m high and a march piece (an eighth of the layer's reach) either side of its top, halfway along
        // the reach: the ray passes under it, so the pieces across it are partly under the ground.
        const double half = run / CANOPY_MARCH_STEPS;
        auto crest = [&](double x)
        {
            const double d = std::abs(x - 0.5 * run);
            return d < half ? 0.75 * (1.0 + std::cos(kPi * d / half)) : 0.0;
        };
        const double flatDepth = marchDepth(eyeX, eyeY, 0.0, CANOPY_MARCH_STEPS, flat, constantMissing);
        const double crestDepth = marchDepth(eyeX, eyeY, 0.0, CANOPY_MARCH_STEPS, crest, constantMissing);
        crestOk = crestOk && crestDepth < 0.95 * flatDepth;

        // A step in the habitat 40 % of the way along, on a slope of 5 degrees that faces the camera.
        auto stepMissing = [](double track) { return track < 0.4 ? 0.2 : 0.8; };
        const double slope = -std::tan(5.0 * kPi / 180.0);   // lower toward the eye
        auto facing = [&](double x) { return slope * x; };
        const double reference = marchDepth(eyeX, eyeY, slope, 1024, facing, stepMissing);
        const double with8 = marchDepth(eyeX, eyeY, slope, CANOPY_MARCH_STEPS, facing, stepMissing);
        const double with32 = marchDepth(eyeX, eyeY, slope, 32, facing, stepMissing);
        const double error8 = std::abs(with8 - reference) / reference, error32 = std::abs(with32 - reference) / reference;
        std::cout << "  e " << degrees << " deg, the slope facing the camera, a habitat step at 40 %: depth " << reference
                  << ", " << CANOPY_MARCH_STEPS << " pieces " << error8 * 100.0 << " %, 32 pieces " << error32 * 100.0
                  << " %\n";
        // The shader's 8 pieces are a discretisation, quoted above, not a claim: what must hold is that refining converges
        // (32 pieces within 10 % of 1024, and never worse than 8 by more than float rounding: at 1 and 2 degrees the habitat step
        // lies past the stretch inside the layer, and both are exact to about 1e-8).
        stepOk = stepOk && reference > 0.0 && std::isfinite(error8) && error32 < 0.1 && error32 <= error8 + 1e-6;
    }
    check(crestOk, "a crest the ray crosses inside the layer's reach puts pieces under the ground and lowers the depth");
    check(stepOk, "on a habitat step the march converges: 32 pieces within 10 % of 1024 and no worse than the shader's 8");

    // Ground that falls away from the eye, as Coast's and Wind edge's do: an eye 2 m above a uniform slope that rises toward
    // it, the hit point 60, 100, 150 and 200 m away down the slope. Going back toward the eye the ground climbs after the ray,
    // so the ray stays inside the layer longer than H / V.y. The march must take the whole of that path, and a sum over the
    // whole ray to the eye, in 200,000 pieces, is the measure; it needs no idea of how far to look.
    auto wholeRay = [&](double eyeX, double eyeY, const auto& groundHeight, const auto& missingAt)
    {
        const double eyeDistance = std::hypot(eyeX, eyeY);
        const double viewX = eyeX / eyeDistance, viewY = eyeY / eyeDistance;
        const int pieces = 200000;
        double depth = 0.0;
        for (int i = 0; i < pieces; ++i)
        {
            const double along = (double(i) + 0.5) * eyeDistance / pieces;
            const double x = along * viewX, y = along * viewY;
            if (y - groundHeight(x) < 0.0 || y - groundHeight(x) > marchLayer) { continue; }
            depth += double(grassCanopyExtinction(float(marchN), float(marchArea), float(missingAt(along / eyeDistance)),
                                                  float(marchLayer))) * eyeDistance / pieces;
        }
        return depth;
    };
    std::cout << "ground falling away from the eye (an eye 2 m above it): the march's share of the whole ray's depth\n";
    bool fallOk = true;
    int  fallCases = 0;
    for (double degrees : { 1.1, 2.9, 4.6 })
    {
        const double rise = std::tan(degrees * kPi / 180.0);
        auto climbing = [rise](double x) { return rise * x; };
        std::cout << "  " << degrees << " deg:";
        for (double away : { 60.0, 100.0, 150.0, 200.0 })
        {
            const double eyeX = away, eyeY = rise * away + 2.0;
            const double march = marchDepth(eyeX, eyeY, rise, CANOPY_MARCH_STEPS, climbing, constantMissing);
            const double whole = wholeRay(eyeX, eyeY, climbing, constantMissing);
            std::cout << " " << away << " m " << march / whole;
            fallOk = fallOk && whole > 0.0 && std::abs(march - whole) <= 0.01 * whole;
            ++fallCases;
        }
        std::cout << "\n";
    }
    check(fallCases == 12 && fallOk, "ground falling away from the eye: the march takes the ray's whole path in the layer (1 %)");

    // A face turned toward a low eye, as Wind edge's hills are: the eye 2.5 m above a meadow, the hit point 100 and 200 m away
    // on a face that rises away from the eye at 0.15, 0.3 or 0.5 a metre, its foot 5 or 20 m nearer the eye. From the hit point
    // the gap between ray and ground grows at the face's own climb, many times V.y, so the ray leaves the layer within a few
    // metres of it, far sooner than level ground's H / V.y. The march must still take that stretch.
    std::cout << "a face turned toward a low eye (2.5 m above a meadow): the march's share of the whole ray's depth, the face's "
                 "foot 5 m and 20 m before the hit point\n";
    bool faceOk = true;
    int  faceCases = 0;
    for (double rise : { 0.15, 0.3, 0.5 })
    {
        std::cout << "  slope " << rise << ":";
        for (double away : { 100.0, 200.0 })
        {
            std::cout << " " << away << " m";
            for (double foot : { 5.0, 20.0 })
            {
                auto face = [rise, foot](double x) { return x < foot ? -rise * x : -rise * foot; };
                const double eyeX = away, eyeY = -rise * foot + 2.5;
                const double march = marchDepth(eyeX, eyeY, -rise, CANOPY_MARCH_STEPS, face, constantMissing);
                const double whole = wholeRay(eyeX, eyeY, face, constantMissing);
                std::cout << " " << march / whole;
                faceOk = faceOk && whole > 0.0 && std::abs(march - whole) <= 0.01 * whole;
                ++faceCases;
            }
        }
        std::cout << "\n";
    }
    check(faceCases == 12 && faceOk, "a face turned toward a low eye: the march takes the ray's whole path in the layer (1 %)");

    // A high eye over a valley, as the Snow view's ridge is: the eye 2 m above the edge of a ridge that falls 100 m over 40 m to
    // a flat floor; the hit point on the floor 300, 500 and 800 m out. The eye is low over its own ground, so the average climb
    // is small and the march long, but from the hit point the gap grows at V.y and the ray leaves the layer within a few metres.
    std::cout << "a high eye over a valley (2 m above a ridge's edge, 100 m above the floor): the march's share of the whole "
                 "ray's depth:";
    bool valleyOk = true;
    int  valleyCases = 0;
    for (double away : { 300.0, 500.0, 800.0 })
    {
        auto valley = [=](double x)
        {
            if (x >= away) { return 100.0; }
            if (x <= away - 40.0) { return 0.0; }
            return 50.0 * (1.0 - std::cos(kPi * (x - (away - 40.0)) / 40.0));
        };
        const double march = marchDepth(away, 102.0, 0.0, CANOPY_MARCH_STEPS, valley, constantMissing);
        const double whole = wholeRay(away, 102.0, valley, constantMissing);
        std::cout << " " << away << " m " << march / whole;
        valleyOk = valleyOk && whole > 0.0 && std::abs(march - whole) <= 0.01 * whole;
        ++valleyCases;
    }
    std::cout << "\n";
    check(valleyCases == 3 && valleyOk, "a high eye over a valley: the march takes the ray's whole path in the layer (1 %)");

    // The march only ever lengthens against level ground's H / V.y: on ground falling away from the eye, on level ground and on
    // faces turned toward the camera (where it keeps H / V.y), always bounded by the eye.
    bool neverShorter = true;
    for (double degrees : { -5.0, -1.1, 0.0, 1.1, 4.6 })
    {
        const double rise = std::tan(degrees * kPi / 180.0);
        auto ground = [rise](double x) { return rise * x; };
        for (double away : { 30.0, 120.0 })
        {
            const double eyeX = away, eyeY = rise * away + 2.0, eyeDistance = std::hypot(eyeX, eyeY);
            double length = 0.0;
            marchDepth(eyeX, eyeY, rise, CANOPY_MARCH_STEPS, ground, constantMissing, &length);
            const double levelLength = std::min(marchLayer / std::max(eyeY / eyeDistance, 0.005), eyeDistance);
            neverShorter = neverShorter && length >= levelLength * (1.0 - 1e-5)
                        && (degrees >= 0.0 || closeTo(length, levelLength, 1e-5 * levelLength));
        }
    }
    check(neverShorter, "the march is never shorter than level ground's H / V.y, and keeps it on a face toward the camera");

    // A convex break, reported and not bounded: the eye 2 m above a ledge 5 m high, 40 m wide, that drops over 20 m to a flat
    // meadow; the hit point is on the meadow 150 m away. The ray passes back over the meadow, then grazes the ledge's edge
    // inside the layer, far from the hit point. The shader's 8 pieces over the march, and 8 and 32 equal pieces all the way to
    // the eye.
    {
        const double eyeX = 150.0, ledge = 5.0, eyeY = ledge + 2.0;
        auto stepped = [&](double x)
        {
            if (x >= eyeX - 40.0) { return ledge; }
            if (x <= eyeX - 60.0) { return 0.0; }
            return 0.5 * ledge * (1.0 - std::cos(kPi * (x - (eyeX - 60.0)) / 20.0));
        };
        const double whole = wholeRay(eyeX, eyeY, stepped, constantMissing);
        const double march = marchDepth(eyeX, eyeY, 0.0, CANOPY_MARCH_STEPS, stepped, constantMissing);
        auto toTheEye = [&](int steps)
        {
            const double eyeDistance = std::hypot(eyeX, eyeY);
            double depth = 0.0, startGap = 0.0;
            for (int i = 0; i < steps; ++i)
            {
                const double end = (double(i) + 1.0) * eyeDistance / steps;
                const double endGap = end * eyeY / eyeDistance - stepped(end * eyeX / eyeDistance);
                depth += double(grassCanopyExtinction(float(marchN), float(marchArea), float(marchMissing), float(marchLayer)))
                       * double(grassCanopyLayerShare(float(startGap), float(endGap), float(marchLayer))) * eyeDistance / steps;
                startGap = endGap;
            }
            return depth;
        };
        std::cout << "a convex break: the march takes " << march / whole << " of the whole ray's depth; run to the eye, 8 pieces "
                  << toTheEye(CANOPY_MARCH_STEPS) / whole << ", 32 pieces " << toTheEye(32) / whole << "\n";
        check(whole > 0.0 && march > 0.0, "a convex break: the ray's depth and the march's are both measured");
    }

    // Ground rippled finer than a piece, reported and not bounded: the faces above at 0.1 and 0.25 a metre, their foot 30 m
    // before the hit point, with ripples 0.3 m high and 6 m apart at three phases, the hit point 100 and 200 m away. A piece
    // takes the gap as straight between its two ends, so a ripple inside one is not seen.
    {
        double lowest = 1e30, highest = 0.0;
        bool   measured = true;
        for (double away : { 100.0, 200.0 })
        {
            for (double rise : { 0.1, 0.25 })
            {
                for (double phase : { 0.0, 1.5, 3.0 })
                {
                    auto rippled = [=](double x)
                    {
                        const double face = x < 30.0 ? -rise * x : -rise * 30.0;
                        return face + 0.3 * (std::sin(2.0 * kPi * x / 6.0 + phase) - std::sin(phase));
                    };
                    const double slopeAtHit = -rise + 0.3 * 2.0 * kPi / 6.0 * std::cos(phase);
                    const double eyeY = rippled(away) + 2.5;
                    const double march = marchDepth(away, eyeY, slopeAtHit, CANOPY_MARCH_STEPS, rippled, constantMissing);
                    const double whole = wholeRay(away, eyeY, rippled, constantMissing);
                    measured = measured && whole > 0.0 && std::isfinite(march);
                    lowest = std::min(lowest, march / whole);
                    highest = std::max(highest, march / whole);
                }
            }
        }
        std::cout << "ripples finer than a piece (0.3 m high, 6 m apart, on a face): the march takes " << lowest << " to "
                  << highest << " of the whole ray's depth\n";
        check(measured, "ripples finer than a piece: the ray's depth and the march's are both measured");
    }

    // The two guards. Where slopeClimb is 0 or less the gap does not grow from the hit point, and the march keeps its 8 equal
    // pieces; where it is above 0 the first piece ends at the ray's exit by that climb, if that is nearer.
    {
        const float length = 40.0f;
        bool levelOk = true, awayOk = true;
        for (int i = 0; i < CANOPY_MARCH_STEPS; ++i)
        {
            const double equal = (double(i) + 1.0) * length / CANOPY_MARCH_STEPS;
            levelOk = levelOk && closeTo(grassCanopyMarchEnd(length, float(marchLayer), 0.0f, i), equal, 1e-5 * equal);
            awayOk = awayOk && closeTo(grassCanopyMarchEnd(length, float(marchLayer), -0.3f, i), equal, 1e-5 * equal);
        }
        check(levelOk, "a climb of exactly 0 at the hit point: the march's 8 equal pieces");
        check(awayOk, "a climb below 0 at the hit point: the march's 8 equal pieces");
        check(closeTo(grassCanopyMarchEnd(length, float(marchLayer), 0.4f, 0), marchLayer / 0.4, 1e-6)
              && closeTo(grassCanopyMarchEnd(length, float(marchLayer), 0.4f, CANOPY_MARCH_STEPS - 1), length, 1e-5 * length),
              "a climb of 0.4 at the hit point: the first piece ends at H / 0.4, the last at the march's length");
    }

    // A gap that does not change along a piece: the whole piece is inside the layer or none of it is, with nothing divided.
    check(grassCanopyLayerShare(0.3f, 0.3f, float(marchLayer)) == 1.0f, "a constant gap inside the layer: the whole piece counts");
    check(grassCanopyLayerShare(1.2f, 1.2f, float(marchLayer)) == 0.0f && grassCanopyLayerShare(-0.2f, -0.2f, float(marchLayer)) == 0.0f,
          "a constant gap above the layer or under the ground: none of the piece counts");

    // No NaN and no infinity anywhere on the inputs' grids: gaps from far under the ground to far above the layer, equal and
    // a denormal apart; climbs of either sign, 0 and a denormal; lengths from 0 up. Shares stay in [0, 1], and the ends run
    // from the hit point to the march's length without going back.
    {
        const float tiny = std::nextafter(0.0f, 1.0f);
        bool finite = true;
        for (float layer : { 0.708f, 0.8f })
        {
            const float above = std::nextafter(layer, 2.0f);
            for (float a : { -1e3f, -1.0f, -tiny, 0.0f, tiny, 0.4f, layer, above, 1.0f, 1e3f })
            {
                for (float b : { -1e3f, -1.0f, -tiny, 0.0f, tiny, 0.4f, layer, above, 1.0f, 1e3f })
                {
                    const float share = grassCanopyLayerShare(a, b, layer);
                    finite = finite && std::isfinite(share) && share >= 0.0f && share <= 1.0f;
                }
            }
            for (float length : { 0.0f, 1e-3f, 1.0f, 141.6f, 1e3f })
            {
                for (float climb : { -10.0f, -1.0f, -tiny, 0.0f, tiny, 1e-6f, 0.005f, 0.4f, 10.0f })
                {
                    float last = 0.0f;
                    for (int i = 0; i < CANOPY_MARCH_STEPS; ++i)
                    {
                        const float end = grassCanopyMarchEnd(length, layer, climb, i);
                        finite = finite && std::isfinite(end) && end >= last && end <= length * (1.0f + 1e-6f);
                        last = end;
                    }
                }
            }
        }
        check(finite, "no input on stage 5's grids gives a NaN or an infinity");
    }
}

#endif   // PF_TEST_STAGE >= 5

#if PF_TEST_STAGE >= 6

// ------------------------------------------------------------------------------------------------
// Stage 6 (section 8): the cards' outer fade band
// ------------------------------------------------------------------------------------------------
void stage6()
{
    using pf::demos::horizon::makeGrassCanopyBlock;
    check(GrassSettings{}.reachFadeBand == 0.0f, "the band's setting is 0 by default, which keeps the morph band");
    check(GrassParameters{}.reachFadeBand == 0.0f, "an all-zero block has no band");

    // Band 0: the schedule is the one before the setting existed, to the last bit, at many distances.
    GrassParameters grass = horizonGrass();
    bool same = true;
    for (const float morphBand : { 0.25f, 1.0f, 4.0f, 9.0f })
    {
        grass.morphBand = morphBand;
        for (float distance = 0.0f; distance <= REACH + 5.0f; distance += 0.125f)
        {
            const float band = std::max(morphBand, 1.0f);
            const float old = 1.0f - smoothstep(std::max(0.0f, grass.maxDistance - band), grass.maxDistance, distance);
            same = same && grassPopulationReach(grass, distance) == old;
        }
    }
    check(same, "with reachFadeBand 0 the reach factor is exactly the old one over max(morphBand, 1)");

    // Reach 160 and band 40: full to 120 m, half at 140 m, empty at 160 m.
    grass = horizonGrass();
    grass.maxDistance = 160.0f;
    grass.densityEnd = 160.0f;
    grass.reachFadeBand = 40.0f;
    check(grassPopulationReach(grass, 120.0f) == 1.0f, "a 40 m band is still 1 at 120 m, where it begins");
    check(closeTo(grassPopulationReach(grass, 140.0f), 0.5, 1e-6), "a 40 m band is a half at its middle, 140 m");
    check(grassPopulationReach(grass, 160.0f) == 0.0f, "a 40 m band is 0 at the reach");

    // The block carries the band resolved as the kernel resolves it.
    GrassCanopyTable table;
    IslandGrassPush push{};
    GrassParameters packed = horizonGrass();
    packed.morphBand = 0.25f;
    check(makeGrassCanopyBlock(packed, push, table, false, true).reach.y == 1.0f, "band 0: the block's card band is max(morphBand, 1)");
    packed.morphBand = 4.0f;
    check(makeGrassCanopyBlock(packed, push, table, false, true).reach.y == 4.0f, "band 0: the block's card band follows a larger morphBand");
    packed.reachFadeBand = 40.0f;
    check(makeGrassCanopyBlock(packed, push, table, false, true).reach.y == 40.0f, "band 40: the block's card band is 40");
    packed.morphBand = 100.0f;
    check(makeGrassCanopyBlock(packed, push, table, false, true).reach.y == 40.0f, "band 40: the morph band no longer matters");

    // The canopy takes over the fading cards with no step: the cards' share and the missing share make up the habitat at every
    // step along the schedule, and the share never jumps between neighbouring quarter metres.
    const float habitat = 0.55f;
    bool partition = true, smooth = true;
    float previousShare = -1.0f;
    for (float distance = 0.0f; distance <= 165.0f; distance += 0.25f)
    {
        const float density = grassPopulationDensity(grass, distance) * grassPopulationReach(grass, distance);
        const float share = cardShare(density, grass.fadeBand);
        const float missing = grassCanopyMissingShare(habitat, density, grass.fadeBand);   // the reader's (control 1 breaks the share)
        partition = partition && closeTo(habitat * share + missing, habitat, 1e-6);
        if (previousShare >= 0.0f) { smooth = smooth && std::abs(share - previousShare) < 0.03f; }
        previousShare = share;
    }
    check(partition, "along the 160 m / 40 m schedule the cards and what is missing make up the habitat at every 0.25 m");
    check(smooth, "the cards' share never steps between neighbouring quarter metres of the band");

    // The pair the program ships, hand-copied from Main.cpp's settings (section 8; provisional until the laptop session): the
    // reach 120 m and the band 30 m, on Horizon's grass otherwise as the constructor has it (densityEnd stays 42 m). Full to
    // 90 m, a half at 105 m, 0 at 120 m, and the canopy takes over with no step.
    constexpr float SHIPPED_REACH = 120.0f, SHIPPED_BAND = 30.0f;
    GrassParameters shipped = horizonGrass();
    shipped.maxDistance = SHIPPED_REACH;
    shipped.reachFadeBand = SHIPPED_BAND;
    check(grassPopulationReach(shipped, 90.0f) == 1.0f, "the shipped 120 m / 30 m pair is full to 90 m");
    check(closeTo(grassPopulationReach(shipped, 105.0f), 0.5, 1e-6), "the shipped pair is a half at 105 m");
    check(grassPopulationReach(shipped, 120.0f) == 0.0f, "the shipped pair is 0 at 120 m");
    bool shippedPartition = true, shippedSmooth = true;
    previousShare = -1.0f;
    for (float distance = 0.0f; distance <= 125.0f; distance += 0.25f)
    {
        const float density = grassPopulationDensity(shipped, distance) * grassPopulationReach(shipped, distance);
        const float share = cardShare(density, shipped.fadeBand);
        const float missing = grassCanopyMissingShare(habitat, density, shipped.fadeBand);
        shippedPartition = shippedPartition && closeTo(habitat * share + missing, habitat, 1e-6);
        if (previousShare >= 0.0f) { shippedSmooth = shippedSmooth && std::abs(share - previousShare) < 0.03f; }
        previousShare = share;
    }
    check(shippedPartition && shippedSmooth, "along the shipped schedule the shares make up the habitat with no step");
}

#endif   // PF_TEST_STAGE >= 6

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
#if PF_TEST_STAGE >= 6
    stage6();
#endif
    if (g_failures != 0)
    {
        std::cout << g_failures << " of " << g_checks << " checks failed, stage " << PF_TEST_STAGE << ".\n";
        return 1;
    }
    std::cout << "PASS: grass canopy, stage " << PF_TEST_STAGE << " (" << g_checks << " checks)\n";
    return 0;
}
