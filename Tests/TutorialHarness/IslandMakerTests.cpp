///========================================================
/// @author Gary Yang
/// @brief  The supplied program of Chapter 67: it checks what you write, on the CPU, one stage per section, and draws the island from above
/// @copyright (C) Gary 2026
///========================================================
// The reader raises this as the chapter grows the code: 1 with the flood, 2 with the walk back, 3 with one step of time, 4 with the place
// that has to stay, 5 with the shore and the grounds. At 0 it checks nothing. Up to stage 2 it draws today's island into
// Assets/Terrain/Island/Mine/Seen.png, with all that is known about it by then. Stage 2 also writes the island once more into that folder: the
// same heights, but on its ground lies the new water in place of the old soil.
// Stages 3 to 5 belong to pages that are not written yet.
// From stage 3 on it makes a land with your code: a small one each time, and with `--write` the real one, in half a minute. (Do that in Release:
// Debug takes seventeen times as long.) That one is checked, drawn and written into Mine/ as three pictures, which the island's demo can open.
// `--write <folder>` writes these three into another folder beside Mine/.
// Start it somewhere inside the repository. It makes no device. .gitignore names Mine/.
#define PF_TEST_STAGE 0   // raised in Chapter 67

// A brook is drawn where so much ground or more lies behind a square, in square kilometres. Try three numbers.
#define BROOK_FROM 0.7f

// 0 if your island is not the supplied one: then its numbers are printed, and not checked.
#define WATER_TEST_PAGE_NUMBERS 1

// 1 to 5 spoils what your functions have answered, in this program and not in your code. The stage with that number must then fail (4 and 5
// only with --write). If it did not, it could not tell right from wrong. Set it back to 0.
#define WATER_TEST_CONTROL 0

#include "PillowFort/UsdImport/UsdImport.h"
#if PF_TEST_STAGE >= 1
#include "PillowFort/Demos/Horizon/WaterFlow.h"
#endif
#if PF_TEST_STAGE >= 3
#include "PillowFort/Demos/Horizon/IslandMaker.h"
#include "PillowFort/Demos/Horizon/ValueNoise.h"
#endif

#include <glm/glm.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <random>
#include <span>
#include <string>
#include <utility>
#include <vector>

// They are in the library TinyUSDZ, which you have since Chapter 13: stb makes the bytes of a PNG file out of a picture, and packs bytes.
extern "C" unsigned char* stbi_write_png_to_mem(const unsigned char* pixels, int bytesPerRow, int width, int height, int channels, int* size);
extern "C" unsigned char* stbi_zlib_compress(unsigned char* bytes, int count, int* size, int quality);

namespace {

int g_failures = 0;
int g_checks   = 0;

[[maybe_unused]] void check(bool condition, const std::string& message)   // unused at stage 0
{
    ++g_checks;
    if (condition) { return; }
    ++g_failures;
    if (g_failures <= 8) { std::cout << "FAIL: " << message << "\n"; }   // the first ones say enough
}

[[noreturn]] void giveUp(const std::string& why)
{
    std::cout << "FAIL: " << why << "\n";
    std::exit(1);
}

// The island on squares of 32 m. That is what the two pictures of its ground have, too.
constexpr uint32_t SIDE  = 1024;
constexpr float    WIDTH = 32768.0f / SIDE;

struct Island
{
    std::filesystem::path      folder;
    std::vector<uint16_t>      texels;          // Island.png as it is
    std::vector<float>         heights;         // metres: the mean of the texels in each square
    pf::usd_import::RgbaImage8 sandGrassSoil;   // IslandMaterials0.png, and the other one
    pf::usd_import::RgbaImage8 screeRockSnow;
};

Island readIsland()
{
    std::filesystem::path top = std::filesystem::current_path();
    while (!std::filesystem::exists(top / "premake5.lua") && top.has_relative_path()) { top = top.parent_path(); }
    Island island{ .folder = top / "Assets" / "Terrain" / "Island" };

    pf::usd_import::GrayImage16 map;
    if (const auto result = pf::usd_import::ImportGrayImage16(island.folder / "Island.png", map); !result)
    {
        giveUp(std::format("{}\n      Start the program inside the repository. If Island.png is three lines of text, `git lfs checkout` brings the picture.",
                           result.message()));
    }
    if (map.width != map.height || map.width < SIDE || map.width % SIDE != 0)
    {
        giveUp(std::format("Island.png is {} x {}. This program needs 1024, 2048 or 4096 on a side.", map.width, map.height));
    }
    const uint32_t texels = map.width / SIDE;   // along one side of a square
    island.heights.resize(size_t(SIDE) * SIDE);
    for (uint32_t z = 0; z < map.height; ++z)
    {
        for (uint32_t x = 0; x < map.width; ++x) { island.heights[size_t(z / texels) * SIDE + x / texels] += float(map.texels[size_t(z) * map.width + x]); }
    }
    for (float& height : island.heights) { height = height / float(texels * texels) / 65535.0f * 1200.0f - 200.0f; }   // Terrain.cpp's numbers
    island.texels = std::move(map.texels);

    for (const auto& [file, picture] : { std::pair{ "IslandMaterials0.png", &island.sandGrassSoil }, std::pair{ "IslandMaterials1.png", &island.screeRockSnow } })
    {
        if (const auto result = pf::usd_import::ImportRgbaImage8(island.folder / file, *picture); !result) { giveUp(result.message()); }
        if (picture->width != SIDE || picture->height != SIDE) { giveUp(std::format("{} is {} x {}, and not 1024 x 1024.", file, picture->width, picture->height)); }
    }
    return island;
}

// A picture, row by row from the top, each texel red, green and blue, and with four channels one number more.
void save(const std::filesystem::path& file, const std::vector<unsigned char>& pixels, uint32_t width, int channels = 3)
{
    std::filesystem::create_directories(file.parent_path());
    int            size = 0;
    unsigned char* png  = stbi_write_png_to_mem(pixels.data(), channels * int(width), int(width), int(pixels.size() / size_t(channels) / width), channels, &size);
    std::ofstream  out(file, std::ios::binary);
    if (png != nullptr) { out.write(reinterpret_cast<const char*>(png), size); }
    std::free(png);
    if (png == nullptr || !out) { giveUp("a picture could not be written into the folder"); }
}

// What is painted over the land, and how much of it one sees.
struct Paint
{
    glm::vec3 color{ 0.0f };
    float     share = 0.0f;
};

[[maybe_unused]] Paint soil(const Island& island, size_t square)   // unused at stage 2
{
    return { { 92.0f, 52.0f, 22.0f }, float(island.sandGrassSoil.texels[4 * square + 2]) / 255.0f };
}

// The island from above, with a little sea round it. North is at the top, the sun stands in the north-west, and each square has 2 x 2
// texels, so that a brook can be seen.
template <class PaintOf>
void draw(const Island& island, PaintOf paintOf)
{
    glm::ivec2 first(SIDE);   // the part of the map that is land, and 24 squares more on every side
    glm::ivec2 last(0);
    for (size_t square = 0; square < island.heights.size(); ++square)
    {
        if (island.heights[square] <= 0.0f) { continue; }
        first = glm::min(first, glm::ivec2(square % SIDE, square / SIDE));
        last  = glm::max(last, glm::ivec2(square % SIDE, square / SIDE));
    }
    first = glm::max(first - 24, glm::ivec2(0));
    last  = glm::min(last + 24, glm::ivec2(SIDE - 1));

    const auto height = [&](int x, int z) {
        return std::max(island.heights[size_t(std::clamp(z, 0, int(SIDE) - 1)) * SIDE + size_t(std::clamp(x, 0, int(SIDE) - 1))], 0.0f);
    };
    const int                  width = 2 * (last.x - first.x + 1);
    std::vector<unsigned char> pixels(3 * size_t(width) * size_t(2 * (last.y - first.y + 1)));
    for (int z = first.y; z <= last.y; ++z)
    {
        for (int x = first.x; x <= last.x; ++x)
        {
            const size_t square = size_t(z) * SIDE + size_t(x);
            glm::vec3    color  = glm::mix(glm::vec3(105, 150, 180), glm::vec3(38, 66, 106), std::clamp(island.heights[square] / -40.0f, 0.0f, 1.0f));   // the sea
            if (island.heights[square] > 0.0f)
            {
                const float dx    = 3.0f * (height(x + 1, z) - height(x - 1, z)) / (2.0f * WIDTH);   // three times as steep as it is
                const float dz    = 3.0f * (height(x, z + 1) - height(x, z - 1)) / (2.0f * WIDTH);
                const float light = std::max((0.7f + 0.5f * (dx + dz)) / std::sqrt(1.0f + dx * dx + dz * dz), 0.0f);
                const Paint paint = paintOf(square);
                color = glm::mix(glm::vec3(96, 140, 70), glm::vec3(205, 196, 185), std::min(height(x, z) / 900.0f, 1.0f)) * (0.4f + 0.85f * light);
                color = glm::mix(color, paint.color, paint.share);
            }
            for (int texel = 0; texel < 4; ++texel)
            {
                const size_t place = size_t(2 * (z - first.y) + texel / 2) * size_t(width) + size_t(2 * (x - first.x) + texel % 2);
                for (int channel = 0; channel < 3; ++channel) { pixels[3 * place + size_t(channel)] = static_cast<unsigned char>(std::clamp(color[channel], 0.0f, 255.0f)); }
            }
        }
    }
    save(island.folder / "Mine" / "Seen.png", pixels, uint32_t(width));
    std::cout << "drawn: Assets/Terrain/Island/Mine/Seen.png\n";
}

#if PF_TEST_STAGE >= 1

using pf::demos::horizon::WaterFlow;

// Calls `visit` with each neighbor of a square, and with how many squares away it is.
template <class Visit>
void forNeighbors(uint32_t square, uint32_t side, Visit visit)
{
    const int x = int(square % side);
    const int z = int(square / side);
    for (int j = std::max(z - 1, 0); j <= std::min(z + 1, int(side) - 1); ++j)
    {
        for (int i = std::max(x - 1, 0); i <= std::min(x + 1, int(side) - 1); ++i)
        {
            if (i != x || j != z) { visit(uint32_t(j) * side + uint32_t(i), i != x && j != z ? std::sqrt(2.0f) : 1.0f); }
        }
    }
}

// Asks your function. A control spoils the answer.
WaterFlow ask(std::span<const float> heights, uint32_t side, float width)
{
    WaterFlow flow = pf::demos::horizon::waterFlow(heights, side, width);
#if WATER_TEST_CONTROL == 1
    for (const uint32_t square : flow.order)   // everybody gives the water to the lowest neighbor, also across a corner
    {
        forNeighbors(square, side, [&](uint32_t other, float) { if (flow.level[other] < flow.level[flow.to[square]]) { flow.to[square] = other; } });
    }
#elif WATER_TEST_CONTROL == 2
    std::fill(flow.area.begin(), flow.area.end(), width * width);   // the walk goes from the sea inland, and not back
    for (const uint32_t square : flow.order) { if (flow.to[square] != square) { flow.area[flow.to[square]] += flow.area[square]; } }
#endif
    return flow;
}

std::string placeOf(uint32_t square, uint32_t side) { return std::format("column {}, row {}", square % side, square / side); }

// What must be true of every land. All of it is asked the slow way, so that no mistake can be in both.
void checkFlood(const std::string& land, const std::vector<float>& heights, uint32_t side)
{
    const WaterFlow flow    = ask(heights, side, 1.0f);
    const uint32_t  squares = side * side;
    if (flow.order.size() != squares || flow.to.size() != squares || flow.level.size() != squares)
    {
        check(false, std::format("{}: it has {} squares. `order` has {} entries, `to` {} and `level` {}", land, squares, flow.order.size(), flow.to.size(), flow.level.size()));
        return;
    }
    constexpr uint32_t    NEVER = UINT32_MAX;
    std::vector<uint32_t> turn(squares, NEVER);   // the place of each square in `order`
    for (uint32_t i = 0; i < squares; ++i) { if (flow.order[i] < squares) { turn[flow.order[i]] = i; } }
    if (std::find(turn.begin(), turn.end(), NEVER) != turn.end())
    {
        check(false, std::format("{}: in `order` a square is missing, and another one is there twice", land));
        return;
    }

    // How high must the water stand? As high as the highest place on the way to the sea, on the best of all ways. Here every square asks
    // its neighbors, again and again, until no number changes any more.
    std::vector<float> right(squares, 1.0e9f);
    for (uint32_t square = 0; square < squares; ++square) { if (heights[square] <= 0.0f) { right[square] = 0.0f; } }
    for (bool changed = true; changed;)
    {
        changed = false;
        for (uint32_t square = 0; square < squares; ++square)
        {
            forNeighbors(square, side, [&](uint32_t other, float) {
                const float over = std::max(right[other], heights[square]);
                if (over < right[square]) { right[square] = over; changed = true; }
            });
        }
    }

    for (uint32_t i = 0; i < squares && g_failures == 0; ++i)
    {
        const uint32_t    square = flow.order[i];
        const std::string here   = std::format("{}, {}", land, placeOf(square, side));
        check(flow.level[square] == right[square], std::format("{}: `level` is {} m, and the water must stand at {}", here, flow.level[square], right[square]));

        // The next one is always the lowest of all that wait. Of equally low ones it is the one with the smallest number.
        uint32_t next = square;
        for (uint32_t other = 0; other < squares; ++other)
        {
            if (turn[other] <= i || right[other] > right[next] || (right[other] == right[next] && other >= next)) { continue; }
            bool waits = heights[other] <= 0.0f;   // the sea waits from the beginning
            forNeighbors(other, side, [&](uint32_t from, float) { waits = waits || turn[from] < i; });
            if (waits) { next = other; }
        }
        check(next == square, std::format("{}: in `order` it comes before {}. But that one waits, too, and it lies lower, or as low and has the smaller number", here, placeOf(next, side)));

        const uint32_t to = flow.to[square];
        if (heights[square] <= 0.0f)
        {
            check(to == square, std::format("{}: this is sea, and it gives its water away", here));
            continue;
        }
        float down     = -1.0f;   // how steep the way is that its water takes
        float steepest = 0.0f;
        forNeighbors(square, side, [&](uint32_t other, float distance) {
            const float slope = (right[square] - right[other]) / distance;
            if (other == to) { down = slope; }
            steepest = std::max(steepest, slope);
        });
        check(down >= 0.0f && turn[to] < i, std::format("{}: its water goes to {}. That is no neighbor, or it is higher, or the flood reaches it later", here, placeOf(to, side)));
        check(down >= 0.9999f * steepest, std::format("{}: its water goes down {:.2f} m for each square. On the steepest way it is {:.2f}", here, down, steepest));
    }
}

// 12 x 12 squares out of dice, with a little sea. `few`: only seven heights, so that many squares are equally high.
std::vector<float> landOfDice(std::mt19937& dice, bool few)
{
    std::vector<float> heights(12 * 12);
    for (float& height : heights) { height = few ? float(dice() % 8) - 1.0f : float(dice() % 1000) / 10.0f - 10.0f; }
    heights[dice() % heights.size()] = 0.0f;
    return heights;
}

void stage1()
{
    checkFlood("a slope", { 0, 1, 2, 3,
                            0, 1, 2, 3,
                            0, 1, 2, 3,
                            0, 1, 2, 3 }, 4);
    checkFlood("a bowl with a notch", { 0, 0, 0, 0, 0, 0, 0,
                                        0, 9, 9, 9, 9, 9, 0,
                                        0, 9, 2, 1, 2, 9, 0,
                                        0, 9, 1, 1, 1, 5, 0,
                                        0, 9, 2, 1, 2, 9, 0,
                                        0, 9, 9, 9, 9, 9, 0,
                                        0, 0, 0, 0, 0, 0, 0 }, 7);
    checkFlood("two hollows, one behind the other", { 20, 20, 20, 20, 20, 20,
                                                      20, 20, 20, 20, 20, 20,
                                                       0,  6,  3,  8,  5, 20,
                                                      20, 20, 20, 20, 20, 20,
                                                      20, 20, 20, 20, 20, 20,
                                                      20, 20, 20, 20, 20, 20 }, 6);
    std::mt19937 dice(67);
    for (int land = 1; land <= 20; ++land) { checkFlood(std::format("land {} out of dice", land), landOfDice(dice, land % 2 == 0), 12); }
    if (g_failures == 0) { check(ask(std::vector<float>(16, 5.0f), 4, 1.0f).order.empty(), "a land without a sea: no flood comes, and `order` must stay empty"); }
}

#endif
#if PF_TEST_STAGE >= 2

void stage2()
{
    std::mt19937 dice(68);
    for (int land = 1; land <= 20; ++land)
    {
        const std::vector<float> heights = landOfDice(dice, land % 2 == 0);
        const WaterFlow          flow    = ask(heights, 12, 2.0f);   // each square has 4 m2
        std::vector<float>       right(heights.size(), 0.0f);
        for (uint32_t square = 0; square < heights.size(); ++square)   // the rain of each square, alone, all the way to the sea
        {
            right[square] += 4.0f;
            for (uint32_t here = square; flow.to[here] != here; here = flow.to[here]) { right[flow.to[here]] += 4.0f; }
        }
        check(flow.area.size() == heights.size(), std::format("land {} out of dice: it has {} squares, and `area` {} entries", land, heights.size(), flow.area.size()));
        for (uint32_t square = 0; square < heights.size() && g_failures == 0; ++square)
        {
            check(flow.area[square] == right[square], std::format("land {} out of dice, {}: the rain of {} m2 comes through here, and `area` is {}",
                                                                  land, placeOf(square, 12), right[square], flow.area[square]));
        }
    }
}

bool isBrook(const WaterFlow& flow, size_t square) { return flow.area[square] >= BROOK_FROM * 1.0e6f; }

#endif
#if PF_TEST_STAGE == 2

// The island once more. Its heights are the first one's. What was soil is grass, and every brook is soil, from its spring to the sea.
void writeMine(const Island& island, const WaterFlow& flow)
{
    std::vector<unsigned char> sandGrassSoil(3 * island.heights.size());
    std::vector<unsigned char> screeRockSnow(3 * island.heights.size());
    for (size_t square = 0; square < island.heights.size(); ++square)
    {
        const uint8_t* old   = &island.sandGrassSoil.texels[4 * square];
        const uint8_t* other = &island.screeRockSnow.texels[4 * square];
        const bool     brook = island.heights[square] > 0.0f && isBrook(flow, square);
        const std::array<int, 3> first  = brook ? std::array{ 0, 0, 255 } : std::array{ int(old[0]), std::min(old[1] + old[2], 255), 0 };
        const std::array<int, 3> second = brook ? std::array{ 0, 0, 0 } : std::array{ int(other[0]), int(other[1]), int(other[2]) };
        for (size_t channel = 0; channel < 3; ++channel)
        {
            sandGrassSoil[3 * square + channel] = static_cast<unsigned char>(first[channel]);
            screeRockSnow[3 * square + channel] = static_cast<unsigned char>(second[channel]);
        }
    }
    const std::filesystem::path mine = island.folder / "Mine";
    save(mine / "IslandMaterials0.png", sandGrassSoil, SIDE);
    save(mine / "IslandMaterials1.png", screeRockSnow, SIDE);
    std::filesystem::copy_file(island.folder / "Island.png", mine / "Island.png", std::filesystem::copy_options::overwrite_existing);
    std::cout << "written into the same folder: Island.png and the two pictures of its ground, with the brooks as soil\n";
}

#endif
#if PF_TEST_STAGE >= 2

// Where today's island gives its water to the sea. The page prints these numbers, and from stage 3 on they are only checked, without a word.
void countMouths(const Island& island, const WaterFlow& flow)
{
    double land = 0.0;   // km2: the whole land, what lies behind all mouths together, and behind the largest one
    double together = 0.0;
    double largest = 0.0;
    int    withOne = 0;   // mouths with 1 km2 or more behind them, and with 10
    int    withTen = 0;
    for (size_t square = 0; square < island.heights.size(); ++square)
    {
        if (island.heights[square] <= 0.0f) { continue; }
        land += double(WIDTH) * WIDTH / 1.0e6;
        if (island.heights[flow.to[square]] > 0.0f) { continue; }   // no mouth: from here the water goes on over land
        const double behind = double(flow.area[square]) / 1.0e6;
        together += behind;
        largest = std::max(largest, behind);
        withOne += behind >= 1.0;
        withTen += behind >= 10.0;
    }
    const std::string numbers = std::format("{} mouths have 1 km2 or more behind them, {} have 10, and the largest has {:.1f}", withOne, withTen, largest);
#if PF_TEST_STAGE == 2
    std::cout << std::format("  the land has {:.1f} km2, and all mouths together have {:.1f} behind them\n  {}\n", land, together, numbers);
#endif
    check(std::abs(together - land) < 1.0e-6, std::format("the land has {:.3f} km2, and all mouths together have {:.3f} behind them", land, together));
#if WATER_TEST_PAGE_NUMBERS == 1
    const std::string page = "75 mouths have 1 km2 or more behind them, 5 have 10, and the largest has 41.1";
    check(numbers == page, std::format("the page's numbers are others: {}. (Is this another island, on purpose? Then set WATER_TEST_PAGE_NUMBERS to 0.)", page));
#endif
}

#endif
#if PF_TEST_STAGE == 1 || PF_TEST_STAGE == 2

// Your function on the real island.
void onTheIsland(const Island& island)
{
    const auto      begin = std::chrono::steady_clock::now();
    const WaterFlow flow  = ask(island.heights, SIDE, WIDTH);
    const std::chrono::duration<double> seconds = std::chrono::steady_clock::now() - begin;
    std::cout << std::format("the island, {} x {} squares of {} m, took {:.2f} s\n", SIDE, SIDE, WIDTH, seconds.count());

    const auto            depth = [&](size_t square) { return island.heights[square] > 0.0f ? flow.level[square] - island.heights[square] : 0.0f; };
    size_t                deep  = 0;   // squares under more than half a metre of water
    float                 deepest = 0.0f;
    uint32_t              longest = 0;
    std::vector<uint32_t> steps(island.heights.size(), 0);   // how many squares the water passes on its way to the sea
    for (const uint32_t square : flow.order)
    {
        deep += depth(square) > 0.5f;
        deepest = std::max(deepest, depth(square));
        if (flow.to[square] != square) { steps[square] = steps[flow.to[square]] + 1; }
        longest = std::max(longest, steps[square]);
    }
    std::cout << std::format("  hollows: {:.0f} hectares lie under more than half a metre of water. The deepest is {:.1f} m deep\n", double(deep) * WIDTH * WIDTH / 1.0e4, deepest);
    std::cout << std::format("  the longest way to the sea: {} squares\n", longest);
#if PF_TEST_STAGE == 1
    draw(island, [&](size_t square) { return depth(square) > 0.5f ? Paint{ { 240.0f, 70.0f, 160.0f }, 1.0f } : soil(island, square); });
#else
    countMouths(island, flow);
    draw(island, [&](size_t square) { return isBrook(flow, square) ? Paint{ { 60.0f, 130.0f, 230.0f }, 1.0f } : Paint{}; });
    writeMine(island, flow);
#endif
}

#endif
#if PF_TEST_STAGE >= 3

using pf::demos::horizon::Land;

// One step of time on a row of squares, each 100 m wide: the sea, and then soil that is 10, 20, 30 and 40 m high. It does not rise, so only the water
// works. The right numbers are worked out here once more, from the coast inland.
void stage3()
{
    std::vector<float> before(5 * 5);
    for (size_t square = 0; square < before.size(); ++square) { before[square] = 10.0f * float(square % 5); }
    Land            land{ .side = 5, .width = 100.0f, .heights = before, .speeds = std::vector<float>(before.size(), 0.0f) };
    const WaterFlow flow = pf::demos::horizon::waterFlow(land.heights, land.side, land.width);
    pf::demos::horizon::wear(land, flow, 0.2f);
#if WATER_TEST_CONTROL == 3
    for (size_t square = 10; square < 15; ++square) { if (square > 11) { land.heights[square] = 0.5f * (before[square] + before[square - 1]); } }   // everybody asks how high the one below was before
#endif
    float below = 0.0f;   // how high the square before it is now
    for (size_t square = 11; square < 15; ++square)   // the row in the middle, from the coast inland
    {
        const float cut = 0.2f * (3.3f * std::max(std::pow(flow.area[square], 0.45f) - 63.0f, 0.0f) + 285.0f) / land.width;
        below = (before[square] + cut * below) / (1.0f + cut);
        check(std::abs(land.heights[square] - below) < 0.001f, std::format("one step of time, the square of {} m: it is {:.2f} m high now, and {:.2f} would be right", before[square], land.heights[square], below));
    }
}

// A number for all heights together. A change in the last digit of one of them makes another number.
uint64_t numberOf(const std::vector<float>& heights)
{
    uint64_t number = 14695981039346656037ull;
    for (const float height : heights) { number = (number ^ std::bit_cast<uint32_t>(height)) * 1099511628211ull; }
    return number;
}

// A land as `draw` wants it, on squares of 32 m, and how much ground sends its water through each of them. The real land has smaller squares: of 4 x 4
// it takes the mean height and the largest river. A small land has larger ones: it is read between them.
std::pair<Island, WaterFlow> fromAbove(const Land& land, const WaterFlow& flow, const std::filesystem::path& folder)
{
    std::pair<Island, WaterFlow> seen;
    seen.first.folder = folder;
    seen.first.heights.resize(size_t(SIDE) * SIDE);
    seen.second.area.resize(size_t(SIDE) * SIDE);
    const uint32_t texels = land.side / SIDE;   // along one side of a square of 32 m; 0 for a small land
    const float    scale  = float(land.side) / float(SIDE);
    for (size_t square = 0; square < seen.first.heights.size(); ++square)
    {
        const size_t column = square % SIDE;
        const size_t row    = square / SIDE;
        for (uint32_t texel = 0; texel < texels * texels; ++texel)
        {
            const size_t there = (row * texels + texel / texels) * land.side + column * texels + texel % texels;
            seen.first.heights[square] += land.heights[there] / float(texels * texels);
            seen.second.area[square] = std::max(seen.second.area[square], flow.area[there]);
        }
        if (texels > 0) { continue; }
        const glm::vec2  p = glm::clamp((glm::vec2(column, row) + 0.5f) * scale - 0.5f, glm::vec2(0.0f), glm::vec2(float(land.side) - 1.001f));
        const glm::uvec2 corner(p);
        const glm::vec2  f = p - glm::vec2(corner);
        const float*     h = &land.heights[size_t(corner.y) * land.side + corner.x];
        seen.first.heights[square] = glm::mix(glm::mix(h[0], h[1], f.x), glm::mix(h[land.side], h[land.side + 1], f.x), f.y);
        seen.second.area[square]   = flow.area[size_t(float(row) * scale) * land.side + size_t(float(column) * scale)];
    }
    return seen;
}

void drawLand(const Island& today, const Land& land, const WaterFlow& flow, float brookFrom = BROOK_FROM)
{
    const auto seen = fromAbove(land, flow, today.folder);
    draw(seen.first, [&](size_t square) { return seen.second.area[square] >= brookFrom * 1.0e6f ? Paint{ { 60.0f, 130.0f, 230.0f }, 1.0f } : Paint{}; });
}

#endif
#if PF_TEST_STAGE == 3

// A round piece of land in the sea, 6 km across, on squares of 32 m. At first it is low and bumpy. It rises, and in the middle the fastest. This is how it
// looks after thirty steps of time.
void makeLand(const Island& today, const std::string&)
{
    Land piece{ .side = 256, .width = 32.0f, .heights = std::vector<float>(256 * 256, 0.0f), .speeds = std::vector<float>(256 * 256, 0.0f) };
    for (size_t square = 0; square < piece.heights.size(); ++square)
    {
        const glm::vec2 place = (glm::vec2(square % 256, square / 256) - 127.5f) * piece.width;   // metres from the middle
        const float     away  = glm::length(place) / 3000.0f;                                     // 1 at the shore
        if (away >= 1.0f) { continue; }
        piece.speeds[square]  = 0.1f + 1.2f * (1.0f - away * away);
        piece.heights[square] = 1.0f + 40.0f * pf::demos::horizon::valueNoise(place / 700.0f);
    }
    for (int step = 0; step < 30; ++step) { pf::demos::horizon::wear(piece, pf::demos::horizon::waterFlow(piece.heights, piece.side, piece.width), 1.0f); }
    std::cout << std::format("a round land after thirty steps of time: its summit is {:.0f} m high. Its number is {:016x}\n",
                             *std::max_element(piece.heights.begin(), piece.heights.end()), numberOf(piece.heights));
    drawLand(today, piece, pf::demos::horizon::waterFlow(piece.heights, piece.side, piece.width), 0.1f);
}

#endif
#if PF_TEST_STAGE >= 4

// Island.png: one number of 16 bits for each texel. stb writes no such file, so it is put together here: a signature, and three chunks with their length,
// their name, what is in them, and a check sum. In each row stands how much its texels differ from those above: small numbers, which pack well.
void saveHeights(const std::filesystem::path& file, const std::vector<uint16_t>& texels, uint32_t side)
{
    std::vector<unsigned char> rows;
    for (uint32_t z = 0; z < side; ++z)
    {
        rows.push_back(2);   // PNG's name for "less the row above", byte by byte
        for (uint32_t x = 0; x < side; ++x)
        {
            const uint16_t here  = texels[size_t(z) * side + x];
            const uint16_t above = z > 0 ? texels[size_t(z - 1) * side + x] : uint16_t(0);
            rows.push_back(static_cast<unsigned char>((here >> 8) - (above >> 8)));
            rows.push_back(static_cast<unsigned char>((here & 255) - (above & 255)));
        }
    }
    int            size   = 0;
    unsigned char* packed = stbi_zlib_compress(rows.data(), int(rows.size()), &size, 8);
    if (packed == nullptr) { giveUp("the heights could not be packed"); }

    const auto number = [](uint32_t value) { return std::string{ char(value >> 24), char(value >> 16), char(value >> 8), char(value) }; };
    const auto chunk  = [&](const std::string& data) {   // the first four letters are its name
        uint32_t sum = 0xffffffffu;
        for (const char letter : data)
        {
            sum ^= static_cast<unsigned char>(letter);
            for (int bit = 0; bit < 8; ++bit) { sum = (sum >> 1) ^ ((sum & 1u) != 0 ? 0xedb88320u : 0u); }
        }
        return number(uint32_t(data.size() - 4)) + data + number(~sum);
    };
    std::ofstream out(file, std::ios::binary);
    out << "\x89PNG\r\n\x1a\n" << chunk("IHDR" + number(side) + number(side) + std::string{ 16, 0, 0, 0, 0 })   // 16 bits, grey
        << chunk("IDAT" + std::string(reinterpret_cast<const char*>(packed), size_t(size))) << chunk("IEND");
    std::free(packed);
    if (!out) { giveUp("the heights could not be written into the folder"); }
}

// The middle of the tested beach, metres from the start; the start, from the north-western corner of the map; and how far it is from there to a texel of 8 m.
constexpr glm::vec2 BEACH{ 2240.0f, 1408.0f };
constexpr glm::vec2 START{ 16384.0f + 7300.0f, 16384.0f + 400.0f };
glm::vec2 placeOfTexel(size_t texel, uint32_t side) { return (glm::vec2(texel % side, texel / side) + 0.5f) * (32768.0f / float(side)) - START; }

// The heights as the program will read them, in 65,536 steps from -200 to 1,000 m. Within 240 m of the middle of the tested beach they are today's, step for step.
std::vector<uint16_t> texelsOf(const Land& land, const Island& today)
{
    std::vector<uint16_t> texels(land.heights.size());
    for (size_t texel = 0; texel < texels.size(); ++texel)
    {
        const bool tested = glm::distance(placeOfTexel(texel, land.side), BEACH) < 240.0f;
        texels[texel] = tested ? today.texels[texel] : uint16_t(std::lround(std::clamp((land.heights[texel] + 200.0f) / 1200.0f, 0.0f, 1.0f) * 65535.0f));
    }
    return texels;
}

// What must be true of a finished land.
void checkLand(const Land& land, const WaterFlow& flow, const std::vector<uint16_t>& texels, const Island& today)
{
    const auto  metres  = [&](size_t texel) { return float(texels[texel]) / 65535.0f * 1200.0f - 200.0f; };
    const float highest = metres(size_t(std::max_element(texels.begin(), texels.end()) - texels.begin()));
    std::cout << std::format("  the summit is {:.0f} m high, and the start {:.0f} m\n", highest, metres(size_t(START.y / 8.0f) * land.side + size_t(START.x / 8.0f)));
    check(highest < 995.0f, "the summit is higher than the 1,000 m that a picture of heights can hold. Give its stroke a lower speed");

    // The tested beach with its rim of 18 m, and what stands behind it: a lake, if it was laid in at the end.
    size_t other = 0;
    double lake  = 0.0;   // hectares under more than half a metre of water, within 2 km
    for (size_t texel = 0; texel < texels.size(); ++texel)
    {
        const glm::vec2 from = glm::abs(placeOfTexel(texel, land.side) - BEACH);
        other += from.x < 154.0f && from.y < 154.0f && texels[texel] != today.texels[texel];
        if (glm::length(from) < 2000.0f && land.heights[texel] > 0.0f && flow.level[texel] - land.heights[texel] > 0.5f) { lake += 64.0e-4; }
    }
    check(other == 0, std::format("at the tested beach {} heights are not today's", other));
    std::cout << std::format("  behind the tested beach {:.1f} hectares lie under more than half a metre of water\n", lake);
    check(lake < 4.0, "a lake stands behind the tested beach. Is the old ground laid in again after every step?");
#if PF_TEST_STAGE >= 5
    // The sea is what one can reach from the edge of the map without stepping on land.
    std::vector<uint8_t>  sea(texels.size(), 0);
    std::vector<uint32_t> open{ 0 };
    sea[0] = 1;
    while (!open.empty())
    {
        const uint32_t here = open.back();
        open.pop_back();
        forNeighbors(here, land.side, [&](uint32_t there, float) { if (sea[there] == 0 && metres(there) <= 0.0f) { sea[there] = 1; open.push_back(there); } });
    }
    size_t dry = 0, ponds = 0, climbs = 0, steep = 0, beds = 0, dug = 0;
    for (uint32_t texel = 0; texel < texels.size(); ++texel)
    {
        const uint32_t column = texel % land.side;
        const uint32_t row    = texel / land.side;
        const bool     edge   = column == 0 || row == 0 || column == land.side - 1 || row == land.side - 1;
        if (edge) { dry += sea[texel] == 0; continue; }
        if (sea[texel] == 1 || glm::distance(placeOfTexel(texel, land.side), BEACH) < 300.0f) { continue; }
        ponds  += metres(texel) <= 0.0f;
        climbs += flow.to[texel] == texel || texels[flow.to[texel]] > texels[texel];
        forNeighbors(texel, land.side, [&](uint32_t there, float distance) { steep += distance == 1.0f && sea[there] == 1 && metres(texel) > 40.0f; });
        if (flow.area[texel] < 0.5e6f || column < 3 || row < 3 || column + 3 >= land.side || row + 3 >= land.side) { continue; }
        // A river: 24 m away the ground stands higher, at least on two of the four sides, and one of these lies across the river.
        int higher = 0;
        for (const int way : { -3, 3, -3 * int(land.side), 3 * int(land.side) }) { higher += metres(texel + size_t(ptrdiff_t(way))) > metres(texel) + 0.7f; }
        ++beds;
        dug += higher >= 2;
    }
    std::cout << std::format("  {:.0f} km of rivers, and {:.0f} of 100 squares of them lie in a bed\n", double(beds) * 8.0 * 1.2 / 1000.0, 100.0 * double(dug) / double(std::max<size_t>(beds, 1)));
    check(dry == 0, std::format("at the edge of the map {} squares do not lie in the sea", dry));
    check(ponds == 0, std::format("{} squares inland lie at the height of the sea or below it", ponds));
    check(climbs == 0, std::format("{} squares lie lower than the one that takes their water", climbs));
    check(steep == 0, std::format("at {} places the shore falls by more than 40 m at once", steep));
    check(dug * 10 >= beds * 9, "the rivers have no beds");
#endif
}

#endif
#if PF_TEST_STAGE == 4

// Before the grounds are written: sand beside the sea, rock on steep ground, grass on all the rest.
std::vector<std::array<float, 6>> groundsFor(const Land& land, const WaterFlow&)
{
    std::vector<std::array<float, 6>> grounds(size_t(SIDE) * SIDE);
    const uint32_t texels = land.side / SIDE;
    for (size_t square = 0; square < grounds.size(); ++square)
    {
        const size_t texel = std::clamp<size_t>((square / SIDE * texels + texels / 2) * land.side + square % SIDE * texels + texels / 2, 2 * size_t(land.side), land.heights.size() - 2 * size_t(land.side) - 1);
        const float  dx    = (land.heights[texel + 2] - land.heights[texel - 2]) / (4.0f * land.width);
        const float  dz    = (land.heights[texel + 2 * land.side] - land.heights[texel - 2 * land.side]) / (4.0f * land.width);
        const float  rock  = glm::smoothstep(0.65f, 1.05f, std::sqrt(dx * dx + dz * dz));
        const float  sand  = (1.0f - rock) * (1.0f - glm::smoothstep(2.0f, 4.5f, land.heights[texel]));
        grounds[square]    = { sand, 1.0f - rock - sand, 0.0f, 0.0f, rock, 0.0f };
    }
    return grounds;
}

#endif
#if PF_TEST_STAGE >= 5

// More sand has to lie in the bays than at the headlands. Here this is asked the slow way: how much of a circle of 600 m round each shore is sea?
std::vector<std::array<float, 6>> groundsFor(const Land& land, const WaterFlow& flow)
{
    std::vector<std::array<float, 6>> grounds = pf::demos::horizon::groundsOf(land, flow);
    if (grounds.size() != size_t(SIDE) * SIDE) { giveUp(std::format("the grounds have {} squares, and not 1024 x 1024", grounds.size())); }
#if WATER_TEST_CONTROL == 5
    for (std::array<float, 6>& ground : grounds) { ground[0] += 0.05f; }   // the sum begins at the wrong number
#endif
    const Island seen = fromAbove(land, flow, {}).first;
    std::array<double, 2> sand{}, shores{};   // in bays, at headlands
    size_t                wrong = 0;
    for (size_t square = 0; square < grounds.size(); ++square)
    {
        float sum = 0.0f;
        for (const float share : grounds[square]) { sum += share; }
        wrong += std::abs(sum - 1.0f) > 0.01f;
        const int column = int(square % SIDE);
        const int row    = int(square / SIDE);
        if (seen.heights[square] <= 0.0f || seen.heights[square] > 4.0f || column < 20 || row < 20 || column >= int(SIDE) - 20 || row >= int(SIDE) - 20) { continue; }
        int sea = 0, all = 0;
        for (int z = -18; z <= 18; ++z)
        {
            for (int x = -18; x <= 18; ++x)
            {
                if (x * x + z * z > 18 * 18) { continue; }
                ++all;
                sea += seen.heights[size_t(row + z) * SIDE + size_t(column + x)] <= 0.0f;
            }
        }
        const double share = double(sea) / all;
        if (share < 0.25 || (share > 0.45 && share < 0.55)) { continue; }   // deep inside a bay, or neither
        sand[share > 0.5]   += grounds[square][0];
        shores[share > 0.5] += 1.0;
    }
    std::cout << std::format("  sand on {:.0f} of 100 low squares in the bays, and on {:.0f} at the headlands\n", 100.0 * sand[0] / std::max(shores[0], 1.0), 100.0 * sand[1] / std::max(shores[1], 1.0));
    check(wrong == 0, std::format("on {} squares the six weights do not add up to 1", wrong));
    check(sand[0] * shores[1] > 1.5 * sand[1] * shores[0], "the bays have not more sand than the headlands");
    return grounds;
}

#endif
#if PF_TEST_STAGE >= 4

// How far it is from the middle of each square of 32 m to the nearest river, in quarters of a metre, at most 255. The trees of the finished program ask this
// number: none of them stands in the bed of a river.
std::vector<unsigned char> toTheRiver(const Land& land, const WaterFlow& flow)
{
    std::vector<unsigned char> quarters(size_t(SIDE) * SIDE, 255);
    for (size_t square = 0; square < land.heights.size(); ++square)
    {
        if (land.heights[square] <= 0.0f || flow.area[square] < 0.5e6f) { continue; }
        const glm::vec2  river = (glm::vec2(square % land.side, square / land.side) + 0.5f) * land.width;
        const glm::ivec2 first = glm::max(glm::ivec2(river / WIDTH) - 2, glm::ivec2(0));
        const glm::ivec2 last  = glm::min(glm::ivec2(river / WIDTH) + 2, glm::ivec2(SIDE - 1));
        for (int z = first.y; z <= last.y; ++z)
        {
            for (int x = first.x; x <= last.x; ++x)
            {
                unsigned char& nearest = quarters[size_t(z) * SIDE + size_t(x)];
                nearest = static_cast<unsigned char>(std::min(float(nearest), 4.0f * glm::distance(river, (glm::vec2(x, z) + 0.5f) * WIDTH)));
            }
        }
    }
    return quarters;
}

// Your land: a small one each time, however far your `makeIsland` has come, and with a folder the real one, which is checked, drawn and written.
void makeLand(const Island& today, const std::string& folder)
{
    std::vector<float> old(today.texels.size());
    for (size_t texel = 0; texel < old.size(); ++texel) { old[texel] = float(today.texels[texel]) / 65535.0f * 1200.0f - 200.0f; }

    const bool real   = !folder.empty();
    uint32_t   side   = real ? 4096 : 512;
    const auto begin  = std::chrono::steady_clock::now();
    const auto finest = [&](uint32_t squares) { return pf::demos::horizon::makeIsland(pf::demos::horizon::SECOND_ISLAND, old, squares); };
    Land       land   = finest(side);
    while (!real && land.side < 512 && side < 4096) { land = finest(side *= 2); }   // a `makeIsland` that is not finished stops on wider squares
    const std::chrono::duration<double> seconds = std::chrono::steady_clock::now() - begin;
    std::cout << std::format("your land on {} x {} squares took {:.1f} s. Its number is {:016x}\n", land.side, land.side, seconds.count(), numberOf(land.heights));
    if (land.side < 2 || land.heights.size() != size_t(land.side) * land.side) { giveUp(std::format("it has {} heights for {} x {} squares", land.heights.size(), land.side, land.side)); }
    if (real && land.side != side) { giveUp(std::format("it has {} squares on a side, and not {}. The three pictures need them all", land.side, side)); }
    const WaterFlow flow = pf::demos::horizon::waterFlow(land.heights, land.side, land.width);
    if (!real)
    {
        drawLand(today, land, flow);
        std::cout << "(This one is small, for a quick look. With --write you get the real one, and the three pictures for the island's demo.)\n";
        return;
    }

    std::vector<uint16_t> texels = texelsOf(land, today);
#if WATER_TEST_CONTROL == 4
    for (size_t texel = 0; texel < texels.size(); ++texel) { if (glm::distance(placeOfTexel(texel, side), BEACH) < 100.0f) { ++texels[texel]; } }   // the beach is 2 cm higher
#endif
    checkLand(land, flow, texels, today);
    const std::vector<std::array<float, 6>> grounds  = groundsFor(land, flow);
    const std::vector<unsigned char>        quarters = toTheRiver(land, flow);
    std::vector<unsigned char> first(4 * grounds.size()), second(3 * grounds.size());   // sand, grass, soil and the river; scree, rock and snow
    for (size_t square = 0; square < grounds.size(); ++square)
    {
        const float held = 1.0f - glm::smoothstep(340.0f, 760.0f, glm::distance(placeOfTexel(square, SIDE), BEACH));   // round the tested beach the old grounds stay, too
        for (size_t kind = 0; kind < 6; ++kind)
        {
            const float then = float(kind < 3 ? today.sandGrassSoil.texels[4 * square + kind] : today.screeRockSnow.texels[4 * square + kind - 3]);
            (kind < 3 ? first[4 * square + kind] : second[3 * square + kind - 3]) = static_cast<unsigned char>(glm::mix(255.0f * grounds[square][kind], then, held) + 0.5f);
        }
        first[4 * square + 3] = quarters[square];
    }
    drawLand(today, land, flow);
    save(today.folder / folder / "IslandMaterials0.png", first, SIDE, 4);
    save(today.folder / folder / "IslandMaterials1.png", second, SIDE);
    saveHeights(today.folder / folder / "Island.png", texels, side);
    std::cout << "written: Island.png and the two pictures of its ground, in Assets/Terrain/Island/" << folder << "\n";
}

#endif

} // namespace

int main([[maybe_unused]] int count, [[maybe_unused]] char** words)
{
    const Island island = readIsland();
#if PF_TEST_STAGE >= 3
    const std::string folder = count > 2 ? words[2] : count > 1 && std::string(words[1]) == "--write" ? "Mine" : "";
    if (count > 1 && (std::string(words[1]) != "--write" || folder.empty() || folder.find_first_of("./\\:") != std::string::npos))
    {
        giveUp("the only option is --write <folder>: the name of a folder in Assets/Terrain/Island/. Without a name it is Mine");
    }
#endif
#if PF_TEST_STAGE == 0
    draw(island, [&](size_t square) { return soil(island, square); });
#else
    stage1();
#if PF_TEST_STAGE >= 2
    if (g_failures == 0) { stage2(); }
#endif
#if PF_TEST_STAGE <= 2
    if (g_failures == 0) { onTheIsland(island); }   // a function that is wrong might not come back from a million squares
#else
    if (g_failures == 0) { countMouths(island, ask(island.heights, SIDE, WIDTH)); }
    if (g_failures == 0) { stage3(); }
    if (g_failures == 0) { makeLand(island, folder); }
#endif
#endif
    if (g_failures == 0)
    {
        std::cout << "PASS: where the water runs, stage " << PF_TEST_STAGE << " (" << g_checks << " checks)\n";
        return 0;
    }
    std::cout << g_failures << " of " << g_checks << " checks failed, stage " << PF_TEST_STAGE << ".\n";
    return 1;
}
