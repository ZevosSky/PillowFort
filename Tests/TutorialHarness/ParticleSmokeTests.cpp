///========================================================
/// @author Gary Yang
/// @brief Chapter 55's sorted smoke on the CPU: the sort's key and network, the cover term, the flipbook's frames
/// @copyright (C) Gary 2026
///========================================================
// The key and the pairing are ParticleSortNetwork.h's, the same text the sort shader compiles. The checks are the
// contract the chapter states, one group at a time:
//   key      a float's ordered bits are monotone across -inf, the largest finite values, the denormals and both zeros;
//            the chapter's table reads exactly; back to front is the complement
//   cover    row 1 of the ramp holds the linear colour and the coverage, every texel within half precision and the
//            ends exactly; row 0 is bit for bit the same whatever the coverage; a look that only glows has coverage 0
//            everywhere; Validate takes coverage from 0 to 1 and refuses anything outside, NaN included
//   flipbook the frame index at life 0, 0.5, just below 1 and 1, and past the ends; every cell it names exists; the
//            life the bake draws each frame at reads that frame back; each cell's content maps back to its own cell;
//            the per-slot numbers are Chapter 21's PCG hash, uniform in [0, 1) for every salt, and pick the four
//            shapes equally; a puff's turn stays within its two bounds
//   network  the shader's passes, run over arrays with the header's pairing, equal std::sort of (key, slot) pairs, for
//            lists of 1 to 200,000 items padded with sentinels, with random, equal and reversed keys; the dispatch
//            counts are 1, 3, 6, 10, 28 and 66 at 1,024 to 2^20 items
// The network here is the pass structure ParticleSort::Record dispatches, written out again over arrays: it checks
// the header's pairing and the plan of passes, not the GPU's run of them. The demo's Check order checks that, from
// the keys the GPU sorted. No device is created.
// The flipbook group needs ParticleFlipbook.h, which section 5 adds. Until then PF_TEST_FLIPBOOK is 0: the group is
// left out and the run says so. Section 5 sets it to 1. The other three groups run from section 2 on.
#include <glm/glm.hpp>

#include "Particles/ParticleSortNetwork.h"
#include "PillowFort/Demos/Particles/ParticleCurves.h"
#define PF_TEST_FLIPBOOK 0   // 0 before section 5, 1 once it adds ParticleFlipbook.h
#if PF_TEST_FLIPBOOK
#include "Particles/ParticleFlipbook.h"
#endif

#include <glm/gtc/packing.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numbers>
#include <random>
#include <utility>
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

// ------------------------------------------------------------------------------------------------
// Key
// ------------------------------------------------------------------------------------------------
void checkKey()
{
    check(particleOrderedBits(-2.0f) == 0x3FFFFFFFu, "key: -2.0 orders as 0x3FFFFFFF");
    check(particleOrderedBits(3.5f) == 0xC0600000u, "key: 3.5 orders as 0xC0600000");
    check(particleOrderedBits(-0.0f) + 1u == particleOrderedBits(0.0f), "key: -0 orders one below +0");

    // Monotone over a ladder of floats from -inf to +inf: the largest finite, ordinary values, the smallest
    // normals and the denormals on both sides, and both zeros. Each step up in value is a step up in the key.
    const float inf      = std::numeric_limits<float>::infinity();
    const float maxValue = std::numeric_limits<float>::max();
    const float minNorm  = std::numeric_limits<float>::min();
    const float denorm   = std::numeric_limits<float>::denorm_min();
    const float ladder[] = { -inf, -maxValue, -1.0e38f, -3.5f, -2.0f, -1.0f, -minNorm, -denorm * 3.0f, -denorm,
                             -0.0f, 0.0f, denorm, denorm * 3.0f, minNorm, 1.0f, 2.0f, 3.5f, 1.0e38f, maxValue, inf };
    bool monotone = true;
    for (size_t i = 1; i < std::size(ladder); ++i)
    {
        if (!(particleOrderedBits(ladder[i - 1]) < particleOrderedBits(ladder[i]))) { monotone = false; }
    }
    check(monotone, "key: ordered bits rise with the value from -inf through the denormals and both zeros to +inf");

    // And over a million random finite floats, against the floats' own order.
    std::mt19937 engine(55);
    std::vector<float> values;
    for (int i = 0; i < 1000000; ++i)
    {
        float value;
        do { value = std::bit_cast<float>(static_cast<uint32_t>(engine())); } while (!std::isfinite(value));
        values.push_back(value);
    }
    std::sort(values.begin(), values.end());
    bool sorted = true;
    for (size_t i = 1; i < values.size(); ++i)
    {
        // Equal floats are skipped: -0 == +0, and std::sort may put either first. The ladder above orders them.
        if (values[i - 1] < values[i] && !(particleOrderedBits(values[i - 1]) < particleOrderedBits(values[i]))) { sorted = false; }
    }
    check(sorted, "key: a million random finite floats, sorted as floats, have rising ordered bits");

    check(particleBackToFrontKey(10.0f) < particleBackToFrontKey(2.0f) && particleBackToFrontKey(2.0f) < particleBackToFrontKey(-1.0f),
          "key: back to front, a farther particle has a smaller key");
    check(particleBackToFrontKey(-0.5f) == 0xBF000000u && particleBackToFrontKey(3.5f) == 0x3F9FFFFFu,
          "key: back to front reads -0.5 as 0xBF000000 and 3.5 as 0x3F9FFFFF (the complements)");
}

// ------------------------------------------------------------------------------------------------
// Cover
// ------------------------------------------------------------------------------------------------
float unhalf(uint16_t bits) { return glm::unpackHalf1x16(bits); }

void checkCover()
{
    ParticleLook glowing;
    glowing.color = { { 0.0f, { 1.0f, 0.5f, 0.25f } }, { 1.0f, { 0.2f, 0.4f, 0.6f } } };
    glowing.size  = { { 0.0f, 0.3f }, { 1.0f, 1.2f } };
    glowing.glow  = { { 0.0f, 2.0f }, { 1.0f, 0.5f } };
    ParticleLook covering = glowing;
    covering.coverage = { { 0.0f, 0.0f }, { 0.5f, 0.8f }, { 1.0f, 0.3f } };

    const ParticleRampTable glowTable  = Bake(glowing);
    const ParticleRampTable coverTable = Bake(covering);
    const auto texel = [](const ParticleRampTable& table, int row, int i, int channel) {
        return table[static_cast<size_t>((row * PARTICLE_RAMP_WIDTH + i) * 4 + channel)];
    };

    bool rowZeroSame = true;
    for (int i = 0; i < PARTICLE_RAMP_WIDTH; ++i)
    {
        for (int channel = 0; channel < 4; ++channel)
        {
            if (texel(glowTable, PARTICLE_RAMP_ROW_GLOW, i, channel) != texel(coverTable, PARTICLE_RAMP_ROW_GLOW, i, channel)) { rowZeroSame = false; }
        }
    }
    check(rowZeroSame, "cover: row 0 (colour x glow, size) is the same bit for bit with or without coverage");

    bool glowOnlyUncovered = true;
    for (int i = 0; i < PARTICLE_RAMP_WIDTH; ++i)
    {
        if (unhalf(texel(glowTable, PARTICLE_RAMP_ROW_COVER, i, 3)) != 0.0f) { glowOnlyUncovered = false; }
    }
    check(glowOnlyUncovered, "cover: a look that only glows has coverage 0 in every texel of row 1");

    double worst = 0.0;
    for (int i = 0; i < PARTICLE_RAMP_WIDTH; ++i)
    {
        const float     life    = particleRampLife(i);
        const glm::vec3 colour  = Evaluate(covering.color, life);
        const float     want[4] = { colour.r, colour.g, colour.b, Evaluate(covering.coverage, life) };
        for (int channel = 0; channel < 4; ++channel)
        {
            const double got = unhalf(texel(coverTable, PARTICLE_RAMP_ROW_COVER, i, channel));
            worst = std::max(worst, std::abs(got - want[channel]) / std::max(static_cast<double>(want[channel]), 1.0e-3));
        }
    }
    std::cout << "      row 1 against the linear colour and the coverage: worst relative error " << worst << '\n';
    check(worst < 1.0e-3, "cover: row 1 holds the linear colour (no glow) and the coverage at all 256 texels, within half precision");
    check(unhalf(texel(coverTable, PARTICLE_RAMP_ROW_COVER, 0, 3)) == 0.0f
              && unhalf(texel(coverTable, PARTICLE_RAMP_ROW_COVER, PARTICLE_RAMP_WIDTH - 1, 3)) == glm::unpackHalf1x16(glm::packHalf1x16(0.3f)),
          "cover: the coverage's end keys land exactly in row 1's first and last texels");
    check(particleRampV(PARTICLE_RAMP_ROW_GLOW) == 0.25f && particleRampV(PARTICLE_RAMP_ROW_COVER) == 0.75f,
          "cover: the vertex shader reads row 0 at v = 0.25 and row 1 at v = 0.75, the rows' centres");

    bool bounds = Validate(covering).empty();
    for (float bad : { -0.01f, 1.01f, std::numeric_limits<float>::quiet_NaN() })
    {
        ParticleLook wrong = covering;
        wrong.coverage.keys[1].value = bad;
        bounds = bounds && !Validate(wrong).empty();
    }
    ParticleLook edges = covering;
    edges.coverage = { { 0.0f, 0.0f }, { 1.0f, 1.0f } };
    bounds = bounds && Validate(edges).empty();
    check(bounds, "cover: Validate takes coverage 0 and 1 and refuses -0.01, 1.01 and NaN");
}

#if PF_TEST_FLIPBOOK
// ------------------------------------------------------------------------------------------------
// Flipbook (from section 5)
// ------------------------------------------------------------------------------------------------
void checkFlipbook()
{
    const auto at = [](float life, int frame, int next, float blend) {
        const float position = particleFlipbookPosition(life);
        return particleFlipbookFrame(position) == frame && particleFlipbookNextFrame(position) == next
            && std::abs(particleFlipbookBlend(position) - blend) < 1.0e-5f;
    };
    check(at(0.0f, 0, 1, 0.0f), "flipbook: life 0 is frame 0, blending nothing of frame 1");
    check(at(0.5f, 7, 8, 0.5f), "flipbook: life 0.5 is halfway from frame 7 to frame 8");
    check(at(std::nextafter(1.0f, 0.0f), 14, 15, 1.0f), "flipbook: just below life 1 is all but frame 15");
    check(at(1.0f, 15, 15, 0.0f), "flipbook: life 1 is the last frame, frame 15, with nothing blended past it");
    check(at(-0.5f, 0, 1, 0.0f) && at(2.0f, 15, 15, 0.0f), "flipbook: lives outside 0 to 1 hold the first and last frames");

    bool cellsExist = true;
    for (int step = 0; step <= 10000; ++step)
    {
        const float position = particleFlipbookPosition(static_cast<float>(step) / 10000.0f);
        for (int shape = 0; shape < PARTICLE_FLIPBOOK_SHAPES; ++shape)
        {
            const int first = shape * PARTICLE_FLIPBOOK_FRAMES + particleFlipbookFrame(position);
            const int next  = shape * PARTICLE_FLIPBOOK_FRAMES + particleFlipbookNextFrame(position);
            const float blend = particleFlipbookBlend(position);
            if (first < shape * PARTICLE_FLIPBOOK_FRAMES || next >= (shape + 1) * PARTICLE_FLIPBOOK_FRAMES
                || next < first || blend < 0.0f || blend >= 1.0f) { cellsExist = false; }
        }
    }
    check(cellsExist && PARTICLE_FLIPBOOK_SHAPES * PARTICLE_FLIPBOOK_FRAMES == PARTICLE_FLIPBOOK_GRID * PARTICLE_FLIPBOOK_GRID
              && PARTICLE_FLIPBOOK_GRID * PARTICLE_FLIPBOOK_CELL == PARTICLE_FLIPBOOK_SIZE,
          "flipbook: every frame a life can name is a cell of its own shape, and the cells fill the atlas");

    bool frameLives = true;
    for (int frame = 0; frame < PARTICLE_FLIPBOOK_FRAMES; ++frame)
    {
        const float position = particleFlipbookPosition(particleFlipbookFrameLife(frame));
        frameLives = frameLives && particleFlipbookFrame(position) == frame && particleFlipbookBlend(position) == 0.0f;
    }
    check(frameLives && particleFlipbookFrameLife(0) == 0.0f && particleFlipbookFrameLife(PARTICLE_FLIPBOOK_FRAMES - 1) == 1.0f,
          "flipbook: the life the bake draws frame f at reads frame f back, exactly, from 0 to 1");

    // Every cell's content lies inside its own cell: the bake's inverse (a texel over CELL, then row by row) gives
    // the cell back from the content's first texel and from its last, a border in from each side.
    bool origins = true;
    for (int cell = 0; cell < PARTICLE_FLIPBOOK_GRID * PARTICLE_FLIPBOOK_GRID; ++cell)
    {
        const glm::ivec2 first = particleFlipbookCellOrigin(cell);
        const glm::ivec2 last  = first + (PARTICLE_FLIPBOOK_CONTENT - 1);
        const glm::ivec2 home  = first / PARTICLE_FLIPBOOK_CELL;
        origins = origins && last / PARTICLE_FLIPBOOK_CELL == home && home.y * PARTICLE_FLIPBOOK_GRID + home.x == cell
               && first - home * PARTICLE_FLIPBOOK_CELL == glm::ivec2(PARTICLE_FLIPBOOK_BORDER)
               && (home + 1) * PARTICLE_FLIPBOOK_CELL - 1 - last == glm::ivec2(PARTICLE_FLIPBOOK_BORDER);
    }
    check(origins, "flipbook: each cell's content maps back to its own cell, a border in from each side");

    check(particleSlotHash(0u) == 129708002u, "flipbook: particleSlotHash is Chapter 21's PCG hash (0 hashes to 129,708,002)");

    bool uniform = true;
    double worstBin = 0.0;
    const int slots = 200000;
    for (uint salt : { PARTICLE_SLOT_SALT_SHAPE, PARTICLE_SLOT_SALT_ROTATION, PARTICLE_SLOT_SALT_SPIN, PARTICLE_SLOT_SALT_MIRROR })
    {
        int    bins[10]{};
        double sum = 0.0;
        for (int slot = 0; slot < slots; ++slot)
        {
            const float value = particleSlotRandom(static_cast<uint>(slot), salt);
            if (!(value >= 0.0f && value < 1.0f)) { uniform = false; continue; }
            ++bins[static_cast<int>(value * 10.0f)];
            sum += value;
        }
        if (std::abs(sum / slots - 0.5) > 0.005) { uniform = false; }
        for (int bin : bins) { worstBin = std::max(worstBin, std::abs(bin / static_cast<double>(slots) - 0.1)); }
    }
    std::cout << "      slot numbers, 200,000 slots x 4 salts: worst tenth off by " << worstBin << '\n';
    check(uniform && worstBin < 0.005, "flipbook: the slot numbers lie in [0, 1), mean 0.5 and every tenth within half a percent, for each salt");

    int  shapes[PARTICLE_FLIPBOOK_SHAPES]{};
    bool turns = true;
    for (int slot = 0; slot < slots; ++slot)
    {
        ++shapes[particleFlipbookShape(static_cast<uint>(slot))];
        // The start is exact (2r - 1 is); end - start rounds once more, so only it gets a hair of slack.
        const float start = particleFlipbookTurn(static_cast<uint>(slot), 0.0f);
        const float end   = particleFlipbookTurn(static_cast<uint>(slot), 1.0f);
        turns = turns && std::abs(start) <= PARTICLE_FLIPBOOK_TURN_START
                      && std::abs(end - start) <= PARTICLE_FLIPBOOK_TURN_OVER_LIFE * 1.000001f;
    }
    bool even = true;
    for (int count : shapes) { even = even && std::abs(count / static_cast<double>(slots) - 0.25) < 0.005; }
    check(even, "flipbook: the four shapes are picked equally, each within half a percent of a quarter");
    check(PARTICLE_FLIPBOOK_TURN_START == static_cast<float>(20.0 * std::numbers::pi / 180.0)
          && PARTICLE_FLIPBOOK_TURN_OVER_LIFE == 0.5f,
          "flipbook: the turn's bounds are 20 degrees, in radians, and 0.5 rad");
    check(turns, "flipbook: every puff starts within 20 degrees of upright and turns at most 0.5 rad more over its life");
}
#endif

// ------------------------------------------------------------------------------------------------
// Network
// ------------------------------------------------------------------------------------------------
struct Item
{
    uint key;
    uint slot;
};

bool less(const Item& a, const Item& b) { return particleSortLess(a.key, a.slot, b.key, b.slot); }

// One compare-exchange: item i is the pair's lower item, its partner i + j.
void exchange(std::vector<Item>& items, uint i, uint j, uint k)
{
    Item& a = items[i];
    Item& b = items[i + j];
    if (less(b, a) == particleSortAscending(i, k)) { std::swap(a, b); }
}

// The block passes as the shader runs them: every block on its own, j from min(k/2, a block's half) down to 1.
void blockPass(std::vector<Item>& items, uint kFirst, uint kLast)
{
    for (uint base = 0; base < items.size(); base += PARTICLE_SORT_BLOCK)
    {
        for (uint k = kFirst; k <= kLast; k <<= 1u)
        {
            for (uint j = std::min(k >> 1u, PARTICLE_SORT_BLOCK >> 1u); j > 0u; j >>= 1u)
            {
                for (uint t = 0; t < PARTICLE_SORT_BLOCK / 2u; ++t)
                {
                    exchange(items, base + particleSortLower(t, j), j, k);
                }
            }
        }
    }
}

// The whole network, pass by pass, in the order ParticleSort::Record dispatches it. Returns the dispatches.
uint runNetwork(std::vector<Item>& items)
{
    const uint n = static_cast<uint>(items.size());
    uint dispatches = 1;
    blockPass(items, 2u, PARTICLE_SORT_BLOCK);
    for (uint k = 2u * PARTICLE_SORT_BLOCK; k <= n; k <<= 1u)
    {
        for (uint j = k >> 1u; j >= PARTICLE_SORT_BLOCK; j >>= 1u)
        {
            for (uint t = 0; t < n / 2u; ++t) { exchange(items, particleSortLower(t, j), j, k); }
            ++dispatches;
        }
        blockPass(items, k, k);
        ++dispatches;
    }
    return dispatches;
}

void checkNetwork()
{
    std::mt19937 engine(5);
    const uint capacity = 1u << 20;
    bool allEqual = true;
    bool countsAgree = true;
    int  lists = 0;
    // Every padded size from 1,024 to 2^18 once at least: random, equal and reversed keys, and 200,000 random.
    for (uint alive : { 1u, 2u, 3u, 1000u, 1024u, 1025u, 2047u, 3000u, 4096u, 5000u, 9000u, 20000u, 33000u, 70000u, 200000u })
    {
        for (int pattern = 0; pattern < (alive > 100000u ? 1 : 3); ++pattern)   // random, equal and reversed keys
        {
            const uint n = particleSortSize(alive, capacity);
            std::vector<Item> items(n, Item{ PARTICLE_SORT_SENTINEL, PARTICLE_SORT_SENTINEL });
            std::vector<uint> slots(alive);
            for (uint i = 0; i < alive; ++i) { slots[i] = i * 7u + 3u; }   // distinct, not in order
            std::shuffle(slots.begin(), slots.end(), engine);
            for (uint i = 0; i < alive; ++i)
            {
                const uint key = pattern == 0 ? static_cast<uint>(engine()) : pattern == 1 ? 77u : alive - i;
                items[i] = Item{ key, slots[i] };
            }
            std::vector<Item> expected = items;
            std::sort(expected.begin(), expected.end(), less);
            const uint dispatches = runNetwork(items);
            bool equal = true;
            for (uint i = 0; i < n; ++i)
            {
                if (items[i].key != expected[i].key || items[i].slot != expected[i].slot) { equal = false; }
            }
            allEqual    = allEqual && equal;
            countsAgree = countsAgree && dispatches == particleSortDispatches(n);
            ++lists;
        }
    }
    std::cout << "      " << lists << " lists sorted by the network\n";
    check(allEqual, "network: the passes equal std::sort for 1 to 200,000 items (every padded size to 2^18), random, equal and reversed keys, sentinels last");
    check(countsAgree, "network: the passes run make as many dispatches as particleSortDispatches says");

    check(particleSortDispatches(1024u) == 1u && particleSortDispatches(2048u) == 3u && particleSortDispatches(4096u) == 6u
              && particleSortDispatches(8192u) == 10u && particleSortDispatches(65536u) == 28u
              && particleSortDispatches(1u << 20) == 66u,
          "network: 1, 3, 6, 10, 28 and 66 dispatches at 1,024, 2,048, 4,096, 8,192, 65,536 and 2^20 items");
    check(particleSortSize(1u, capacity) == 1024u && particleSortSize(1024u, capacity) == 1024u
              && particleSortSize(1025u, capacity) == 2048u && particleSortSize(70000u, capacity) == 131072u
              && particleSortSize(5000000u, capacity) == capacity,
          "network: the padded size is a power of two, at least one block, at most the capacity");
}

} // namespace

int main()
{
    checkCover();
#if PF_TEST_FLIPBOOK
    checkFlipbook();
    const char* groups = "the cover row, the flipbook, the sort's key and network";
#else
    std::cout << "SKIP: flipbook: ParticleFlipbook.h does not exist yet (Chapter 55, section 5 adds it).\n";
    const char* groups = "the cover row, the sort's key and network (the flipbook from section 5)";
#endif
    checkKey();
    checkNetwork();
    std::cout << g_checks << " checks.\n";
    if (g_failures != 0)
    {
        std::cout << g_failures << " checks failed.\n";
        return 1;
    }
    std::cout << "PASS: sorted smoke: " << groups << ".\n";
    return 0;
}
