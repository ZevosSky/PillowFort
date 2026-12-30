# 67 — Where the Water Runs

**Goal:** know where the rain goes that falls on your island. Today brown lines run down its
valleys, as if water had made them. Follow one, and it ends in a meadow. On this page you
write one function. It finds the way to the sea for every square of the land, and it says
how much water comes together there. Then every brook reaches the sea, and you walk beside
one until it does.

This is a piece of its west from above, 11.5 km wide:

![A piece of the island seen from above: green land that falls from mountain ridges at the top and on the right to the sea on the left. A dozen brown lines run down from the right. One of them has three arms and is much wider than the others. All of them stop on open green ground, far from the sea.](images/67-lines-that-end.jpg)

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, before section 1 | A project for a supplied program | Your island from above, and how a line ends |
| 2, end of section 2 | A function, all but its last step | Where the water would stand |
| 3, in section 3 | Its last step | Where the water runs |
| 4, end of section 4 | One constant | The brooks on the ground, and one of them from close by, down to the sea |

**Form:** typed into your own program, as it is at the end of Chapter 39. One program is
supplied. It checks what you write, and it draws the island from above.

**GPU idea:** which of the two processors should do a piece of work? This one goes to the
CPU. At the end of section 3 you work out what the graphics card would have to do for it.

**Read after:** [Chapter 39](39-Plants.md), all four pages. Then go on with [Renderer convergence](RendererConvergence.md),
before Chapter 40. Nothing after it needs this chapter.

**ROADMAP:** step 21+ — the `Horizon` demo grows.

**Module:** `pf::demos::horizon`, with one new function, `waterFlow`. It draws nothing, and
it knows nothing of Vulkan.

**Prerequisites:**

- Chapter 36: the rain that made the island ([section 7](TerrainAnIsland.md#7-a-heightmap-made-by-erosion)), and what the numbers in its
  file mean ([section 8](TerrainAnIsland.md#8-the-heightmap-on-the-gpu)).
- Chapter 38: how the drops became brown lines ([section 1](38-Ground-Materials.md#1-erosions-footprints)), then `LoadMap` and the
  buttons to look from ([section 2](38-Ground-Materials.md#2-the-map-on-the-gpu-and-the-islands-set)).
- [Chapter 1, section 3](01-Environment-And-Build.md#3-the-corrected-workspace): the block in `premake5.lua` for supplied programs.

## Where this page's code goes

| File | What happens there |
| --- | --- |
| `premake5.lua`, `Tests/TutorialHarness/IslandMakerTests.cpp` | The supplied program, which F5 starts up to section 4. Sections 2 and 3 raise its stage |
| **New:** `WaterFlow.h`, `WaterFlow.cpp` | Sections 2 and 3: the function |
| `GroundMaterials.h`, `GroundMaterials.cpp`, `Terrain.cpp` | Section 4: the folder from which your program takes its island |

The files of the last two rows are in `Source/PillowFort/Demos/Horizon/`.

---

## Where this is going

First look at your island from above. `Tests/TutorialHarness/IslandMakerTests.cpp` is on the
`start` branch. It reads the three pictures of the island, and draws one out of them. Later
it also checks what you have written. In your `premake5.lua`, directly under the line
`if _OPTIONS["tutorial-tests"] then`, add:

```lua
    project "TutorialIslandMakerTests"   -- Chapter 67: where the water runs, on the CPU, one stage per section. It also draws the island from above
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/IslandMakerTests.cpp" }
        links { "PillowFortEngine", "GLFW", "ImGui", "TinyUSDZ" }
```

(Other tests may stand there already. If you have no such line yet, take the option and the
block from the end of [Chapter 1, section 3](01-Environment-And-Build.md#3-the-corrected-workspace).)

<details>
<summary>If the file is not there</summary>

Then your branch is older than this chapter. Fetch the file from today's `start` (in the
public copy that branch is called `main`):

```powershell
git fetch origin
git checkout origin/start -- Tests/TutorialHarness/IslandMakerTests.cpp
```

And write this line into your `.gitignore`, because the program puts its pictures into that
folder, and they do not belong into Git:

```text
Assets/Terrain/Island/Mine/
```

</details>

On this page **F5** shall start this program, and not your own. So near the top of
`premake5.lua` write `startproject "TutorialIslandMakerTests"` in place of
`startproject "SandboxGame"`. (Section 4 changes it back.) Then run this once, in the
terminal of VS Code:

```powershell
.\GenerateProjects.bat --tutorial-tests
```

From now on F5 builds the supplied program and starts it. What it prints stands under
TERMINAL, and a breakpoint in a function of yours stops it.

<details>
<summary>Without VS Code</summary>

These lines generate, build and run it. You need them again at Checkpoints 2 and 3.

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Debug /p:Platform=x64 /t:TutorialIslandMakerTests
if ($LASTEXITCODE -ne 0) { throw 'The test build failed.' }
& .\Build\Artifacts\Debug\TutorialIslandMakerTests\TutorialIslandMakerTests.exe
```

</details>

### Checkpoint 1: a line on the map

Press F5. The program says:

```text
drawn: Assets/Terrain/Island/Mine/Seen.png
PASS: where the water runs, stage 0 (0 checks)
```

The program has made the folder `Mine/` for its pictures. Open this one in VS Code, with a
click in the list of files, and leave its tab open. Each run draws it anew, and the tab
shows the new one.

North is at the top, and the light comes from the north-west. The land is cut into squares,
32 m wide, as Chapter 38's map is. Each square has 2 × 2 pixels. Brown is the soil of that
map.

Take the widest line of the picture at the top of this page. In your own picture it lies a
little west of the middle. Follow it downhill to its end. **How far is the sea from there?**
(One pixel is 16 m, and the whole picture is 24 km wide.) Then follow a few of the others.

<details>
<summary>Check your answer</summary>

More than 6 km. On the whole the ground falls toward the coast, but nothing shows that water
goes on there. The other lines are no better. The one that comes closest to the sea is in
the south-east, and it ends almost 200 m before it.

</details>

---

## 1. A line that ends too early

The lines come from the script that made the island. A million drops of rain fell on its
map, each at a random place. Where many of them came through, the script put soil (Chapter
38, section 1).

**Work it out:** a drop goes 64 steps at most, and a step is as long as a square is wide.
How far does a drop get? Think of a stream that is 10 km long. Which drops come through its
mouth?

<details>
<summary>Check your answer</summary>

64 × 32 m = 2,048 m, about 2 km. So through the mouth come only the drops that fell on its
last 2 km. Such a stream gets no larger on its way, however long it is. Where its valley
gets wide, the drops spread out over many squares. Then too few come through one of them,
and the soil ends.

</details>

So let every drop run on until it is in the sea. What could stop it?

**Work it out:** here is a row of squares, from the sea inland: the sea, then ground of 6 m,
3 m, 8 m and 5 m, and then high rock. There is rock on both sides of the row, too. It rains
for a long time. Where does the rain go that falls on the square of 3 m? How deep is the
water in the end, there and on the square of 5 m?

<details>
<summary>Check your answer</summary>

Both neighbors of the 3 are higher. So the water stays, and it rises, until it stands at 6
m. That is the lowest way out. From then on it runs over the 6 into the sea. The water on
the 5 rises to 8 m, runs over the 8, and comes into the first hollow. It is 3 m deep in
both.

![The row of squares from the side: the sea, then ground of 6, 3, 8 and 5 metres, and then rock. Water stands on the square of 3 metres up to 6 metres, and on the square of 5 metres up to 8 metres, 3 metres deep in both. Arrows show it running over the 8 into the first hollow, and over the 6 into the sea.](images/two-hollows-in-a-row.svg)

</details>

A hollow may be a single square, and only a few centimetres deep. A drop stops there all the
same. On your island 4,209 squares of the land have no neighbor that is lower. That is about
one in eighty.

**Predict:** a hundred drops fall, each somewhere on the land. Each runs downhill until it
can go no lower. How many of them get to the sea?

<details>
<summary>Check your answer</summary>

Twelve. Every hollow keeps all the water that comes down to it from above. So few hollows
are enough to stop nearly everything.

</details>

---

## 2. A flood from the sea

For every hollow you need the lowest way out. From inside a hollow nobody can see where that
is. From the sea it is easy. **Let the sea rise.**

It rises slowly, centimetre by centimetre. It comes into each valley from below, and into
each hollow over the lowest place in its rim. In the end it has reached every square, and
each one by the lowest way there is. At the moment when the water comes, a square writes
down two things:

- how high the sea stands now,
- and from which neighbor the water has come.

Then the sea goes back, and the rain can go the same way in the other direction. It leads
down to the sea, out of every hollow.

> **Jump:** the question is turned round. No drop looks for the sea any more. The sea looks
> for the squares, and it finds the ways for all of them in one go.

### Do it once by hand

This is a small land from above. The numbers are heights in metres. Water can go to all
eight neighbors, so across the corners, too. It cannot leave the map at the sides.

![A land of ten squares seen from above, five in a row, and below them five squares of sea. The heights in metres are, from left to right, 5, 1, 2, 4 and 9 in the upper row, and 7, 8, 9, 6 and 3 in the row beside the sea.](images/a-small-land.svg)

**Work it out on paper, before you write any code.** Let the sea rise. Number the ten
squares in the order in which the water reaches them. Write beside each how high the sea
stands at that moment. From each square draw an arrow to the neighbor from which the water
has come. (If two squares are reached at the same height, begin with the one that the water
comes to first. If several neighbors of a square are wet already, the water has come from
the one that got wet first.)

Then look at the square of 1 m. Only one square lies between it and the sea. Over which
squares does the water come to it?

<details>
<summary>Check your paper</summary>

At 3 m the water comes over the 3. At 4 m it comes over the 4, and from there it runs down
into the 2 and into the 1. Both fill up to 4 m. After them come 5, 6, 7 and 8, and last the
two squares of 9 m. (Those two can also have their turns the other way round.)

So the 1 gets its water from behind, over the 3, the 4 and the 2. The 7 and the 8 lie
between it and the sea, but they are higher than this way round.

![The small land once more, with the order in which the sea reaches its squares, how high it stands then, and an arrow to the square that takes the rain. First comes the 3, at 3 metres. Then the 4, the 2 and the 1, all three at 4 metres, then 5, 6, 7 and 8, and last the two 9s. The arrows lead from the 5 through 1, 2 and 4 to the 3, and from there into the sea. The other squares beside the sea lead straight into it, and the upper 9 into the 3.](images/a-small-land-after-the-flood.svg)

Follow the arrows from the 5. Its rain runs through 1, 2, 4 and 3 into the sea.

</details>

### What the function gives back

On your paper there are three lists now, and each has an entry for every square. Here they
are in C++, with a fourth one that waits for section 3. Make `WaterFlow.h`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 67: where the rain on a land runs: from each square to one neighbor, and so down to the sea
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Horizon/WaterFlow.h
#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace pf::demos::horizon {

// Four lists. Each has one entry for every square of the land.
struct WaterFlow
{
    std::vector<uint32_t> order;   // the squares, in the order in which a flood from the sea reaches them
    std::vector<uint32_t> to;      // the neighbor that takes its water. A square of the sea keeps its own
    std::vector<float>    level;   // how high the water stands: on the ground, and in a hollow up to where it runs over (m)
    std::vector<float>    area;    // how much ground sends its water through here, the square itself included (m2)
};

// `heights`: side x side squares, row by row, each `width` metres wide. The sea stands at 0.
WaterFlow waterFlow(std::span<const float> heights, uint32_t side, float width);

} // namespace pf::demos::horizon
```

A square is a number here, as a texel is in a picture: its row times `side`, plus its
column. A square of the sea gives its water to nobody, so it has its own number in `to`.

### Who is next?

A program does not have to raise the sea by centimetres. It can go from one square to the
next. Squares that are dry, but have a wet neighbor, are waiting for the water. **Work it
out:** which of them gets it next?

<details>
<summary>Check your answer</summary>

The one for which the sea has to rise least. For a square on a slope that is its own height.
A hollow behind a rim has to wait until the water comes over the rim, so what counts for it
is the height of the rim.

</details>

So you need a list into which squares go in any order, and which always hands out that one.
The standard library has it: `std::priority_queue`, in `<queue>`. It hands out the *largest*
entry first, unless you tell it to compare with `std::greater<>`, which is in
`<functional>`:

```cpp
    using Entry = std::pair<float, uint32_t>;   // how high the water stands, and in which square
    std::priority_queue<Entry, std::vector<Entry>, std::greater<>> reached;
```

`push` puts an entry in, `top` shows the smallest one, and `pop` takes that one out. An
entry is a pair here, and pairs are compared by their first numbers. If those are equal, the
second numbers decide. So of two squares with the same height the one with the smaller
number comes first, and the order is the same on every computer.

**Work it out:** what would an ordinary queue do, first come, first served? Take the small
land once more. The five squares beside the sea have their turn from left to right, and
after them the squares that they have reached. How high does the water stand in the upper
row then?

<details>
<summary>Check your answer</summary>

At 7, 7, 8, 9 and 9 m. The 7 has its turn first, and hands its height to the 5 and the 1.
The 8 and the 9 do the same with the 2 and the 4. Only the last number is right. The water
has taken the nearest way, and not the lowest.

</details>

### Where the rain goes

The flood has found *a* way down for every square: back to the neighbor from which the water
came. That is always the neighbor where the water stands lowest. But is it also the way that
the rain takes?

**Work it out:** beside a square lies one that is 3 m lower. Across its corner lies one that
is 4 m lower. Which way is steeper?

<details>
<summary>Check your answer</summary>

Across the corner it is farther, √2 ≈ 1.41 times as far. There the ground falls by 4 / 1.41
= 2.8 m on the length of a square, and beside it by 3 m. So the rain goes to the one beside
it. On your island the lowest neighbor is not the steepest way for one square in three.

</details>

So the rain takes the steepest way down. In a hollow that has filled, the water is level,
and there is no way down. There it goes back to where the flood came from.

(Each square gives all its water to one neighbor. Real water would sometimes share itself
out between two. For brooks one is enough.)

<a id="ch67-flood"></a>

### Attempt CH67-flood: the sea rises

Write `waterFlow` in a new file, `WaterFlow.cpp`, for three of the four lists.

- `heights` has `side` × `side` squares, row by row. All that is 0 or lower is sea, and the
  sea stands at 0.
- `order` has every square once. First come all squares of the sea, by their numbers. After
  them it is always the one that the water reaches next. Of two at the same height the one
  with the smaller number comes first.
- `level` is how high the sea stands when it reaches the square. It is 0 in the sea.
- `to` is the neighbor to which the way down is steepest. Compare how high the *water*
  stands, not the ground. If two ways are equally steep, take either. Without a way down it
  is the neighbor from which the flood came. A square of the sea has its own number there.
- A square at the edge of the map has fewer than eight neighbors.
- A land without a sea gets no flood. Its `order` stays empty, and what the other lists hold
  does not matter.
- `area` comes in section 3. For now put `width * width` into every entry, the ground of the
  square itself.

**Acceptance:** near the top of the supplied program set `PF_TEST_STAGE` to 1, and press F5.
It asks your function about three small lands that you can follow by hand, and about twenty
out of dice. It finds each answer a second time, in a slow way of its own, and compares. The
three lands stand as numbers in `stage1()`. You need not be done before you run it: it says
what is missing or wrong. The table [at the end of this page](#if-something-goes-wrong) explains its messages.

**Transfer:** a dam has made a lake in the mountains, 400 m up. Nothing runs out of it, so
it shall count as an end, as the sea does. The dam is thinner than a square, so some squares
beside the lake lie lower. What do you change? And what would go wrong if the squares of the
lake stood in `order` from the beginning, beside those of the sea?

<details>
<summary>Hint 1: three kinds of squares</summary>

A square is dry, or it waits for its turn, or it has had its turn. You need no list for
that. If `level` begins at infinity, it tells you who is dry.

</details>

<details>
<summary>Hint 2: one turn</summary>

Take the next square, and look at its neighbors. A dry one gets its `level` and its `to`
now, and goes into the queue. So each square goes in once, and comes out once. How high does
the water stand there? As high as the ground, but never lower than in the square from which
it comes.

</details>

<details>
<summary>Hint 3: the steepest way</summary>

When a square has its turn, all neighbors in which the water stands lower have had theirs.
So all of them have their numbers already, and the same loop over the neighbors can look for
the steepest way.

</details>

<details>
<summary>Worked solution: <code>WaterFlow.cpp</code>, without its last step</summary>

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 67: where the rain on a land runs: from each square to one neighbor, and so down to the sea
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Horizon/WaterFlow.cpp
#include "PillowFort/Demos/Horizon/WaterFlow.h"

#include <algorithm>
#include <array>
#include <functional>
#include <limits>
#include <queue>
#include <utility>

namespace pf::demos::horizon {

// The eight neighbors of a square, and how far away each one is, in squares. Across a corner it is farther.
struct Neighbor
{
    int   x, z;
    float distance;
};
constexpr std::array<Neighbor, 8> NEIGHBORS{ {
    { -1, 0, 1.0f }, { 1, 0, 1.0f }, { 0, -1, 1.0f }, { 0, 1, 1.0f },
    { -1, -1, 1.41421356f }, { 1, -1, 1.41421356f }, { -1, 1, 1.41421356f }, { 1, 1, 1.41421356f },
} };

WaterFlow waterFlow(std::span<const float> heights, uint32_t side, float width)
{
    constexpr float DRY = std::numeric_limits<float>::infinity();   // the flood has not been here yet
    WaterFlow flow;
    flow.to.resize(heights.size());
    flow.level.assign(heights.size(), DRY);
    flow.area.assign(heights.size(), width * width);   // at first there is only the square itself

    // The sea is there first, at height 0.
    for (uint32_t square = 0; square < heights.size(); ++square)
    {
        if (heights[square] > 0.0f) { continue; }
        flow.level[square] = 0.0f;
        flow.to[square]    = square;
        flow.order.push_back(square);
    }
    if (flow.order.empty()) { return flow; }   // without a sea there is no flood

    // This queue hands out its smallest entry first: the lowest level, and of equal levels the square with the smallest number.
    using Entry = std::pair<float, uint32_t>;   // how high the water stands, and in which square
    std::priority_queue<Entry, std::vector<Entry>, std::greater<>> reached;

    // Every square has its turn. After the sea it is always the lowest one that the flood has reached.
    for (size_t turn = 0; turn < heights.size(); ++turn)
    {
        if (turn == flow.order.size())   // the list ends here: the queue says who is next
        {
            flow.order.push_back(reached.top().second);
            reached.pop();
        }
        const uint32_t here = flow.order[turn];
        float steepest = 0.0f;
        for (const Neighbor& neighbor : NEIGHBORS)
        {
            const int x = static_cast<int>(here % side) + neighbor.x;
            const int z = static_cast<int>(here / side) + neighbor.z;
            if (x < 0 || z < 0 || x >= static_cast<int>(side) || z >= static_cast<int>(side)) { continue; }   // past the edge of the map
            const uint32_t there = static_cast<uint32_t>(z) * side + static_cast<uint32_t>(x);

            // Into a dry neighbor. There it stands on the ground, but not lower than here: a hollow fills until it runs over.
            if (flow.level[there] == DRY)
            {
                flow.level[there] = std::max(heights[there], flow.level[here]);
                flow.to[there]    = here;
                reached.push({ flow.level[there], there });
            }

            // Rain takes the steepest way down. In a hollow there is none: there it goes back to where the flood came from.
            const float slope = (flow.level[here] - flow.level[there]) / neighbor.distance;
            if (slope > steepest)
            {
                steepest      = slope;
                flow.to[here] = there;
            }
        }
    }
    return flow;
}

} // namespace pf::demos::horizon
```

`std::max` fills every hollow of the island: what lies lower than the water beside it gets
the height of that water. And a number never has to be corrected later. The lowest square
always comes first, so the first water that reaches a square is also the lowest that can.

(Do you know Dijkstra's way to find the shortest path? This is the same walk. Only the
length of a path is its highest place here.)

The sea never goes through the queue. You could put it there, too, and all lists would be
the same. But two thirds of this map are sea. Without them in the queue the function needs
about half the time, and in Debug only a third.

**The transfer.** The squares of the lake go into the queue before the loop begins, each
with 400 m as its `level`, and with itself in `to`. In the loop they do not look for a way
down. If they stood in `order` from the beginning, their turn would come at once, long
before the sea has risen to 400 m. The squares below the dam would get their water from the
lake, and stand at 400 m. In truth the sea comes to them from below, much earlier.

</details>

### Checkpoint 2: where the water would stand

If a small land is wrong, the program says which square, what came, and what it should be.
Then it stops, and the picture stays as it was. Else it goes on to your island:

```text
the island, 1024 x 1024 squares of 32 m, took 2.01 s
  hollows: 272 hectares lie under more than half a metre of water. The deepest is 5.3 m deep
  the longest way to the sea: 481 squares
drawn: Assets/Terrain/Island/Mine/Seen.png
PASS: where the water runs, stage 1 (11383 checks)
```

Your time will be another one. Your longest way may also be one or two squares longer,
because some squares have two ways that are equally steep.

Look at the picture again. Squares that lie under more than half a metre of water are pink now.

- The land has 352 km². How much of it is pink?
- Where are most of the pink spots, and where are hardly any? Why there?
- For one run, make the queue's type `std::priority_queue<Entry>`. **Predict** for the first
  land in `stage1()`: which square has its turn first after the sea, and what does the
  program say? Then put the type back.

<details>
<summary>Check your answers</summary>

A square kilometre has 100 hectares. So 2.7 of 352 km² are pink, less than one hundredth. It
is spread over 1,596 hollows. Most of them are a single square, and the largest has eleven.

Most lie in the west and in the north, on the low ground behind the coast. There the land is
nearly flat. A bump of half a metre is enough to hold the water back. On a steep slope the
next square is several metres lower, and the bump holds nothing.

Without `std::greater<>` the largest pair comes out first. In the first land four squares
wait beside the sea, and all of them are 1 m high. So the one with the largest number has
its turn, and the program notices it:

```text
FAIL: a slope, column 1, row 3: in `order` it comes before column 1, row 0. But that one waits, too, and it lies lower, or as low and has the smaller number
```

</details>

---

## 3. How much water comes together

Every square knows now who takes its water. How much water runs through it? As much as falls
on all the ground from which water comes to it, and on its own. That ground, in square
metres, is `area`.

**Work it out** for the small land, with 1 m² for each square: what is `area` for the ten
squares? How much do the five beside the sea have together?

<details>
<summary>Check your answer</summary>

In the upper row 1, 2, 3, 4 and 1. In the row beside the sea 1, 1, 1, 1 and 6. The 3 has
six, because it gets four from the 4, one from the 9 above it, and has one itself. Together
the five have 10, and that is the whole land.

</details>

You could let the water of each square walk down to the sea alone, and let it add itself to
every square on its way. The land has 343,468 squares, and on average the way is 123 squares
long. That makes 42 million steps. But one step for each square is enough, if everybody
hands on in one go all that has come together.

<a id="ch67-one-walk"></a>

### Attempt CH67-one-walk: all of it at once

Fill `area` at the end of `waterFlow`, in a single walk over the squares. Each hands on its
water once, and a square of the sea keeps what comes to it. So the question is in which
order you go.

**Acceptance:** set `PF_TEST_STAGE` to 2, and press F5. On twenty lands out of dice the
program lets the water of each square walk alone, and compares. On your island it adds up
all mouths. (A mouth is a square of the land that gives its water to the sea.) **Predict**
before you run it: how many square kilometres should that be? And if one single square in
the middle of the land forgot to hand on its water, how much would be missing?

**Transfer:** how high does each place of the island lie above the brook that takes its
water? Where it is only a little, the ground is wet. The same lists can tell you in one
walk. In which direction do you go this time, and what does each square take over from whom?

<details>
<summary>Hint 1: when a square may hand on its water</summary>

When all the water from above has arrived. So every square has to have its turn before the
one that takes its water.

</details>

<details>
<summary>Hint 2: who knows such an order</summary>

The flood reached every square *after* the one that takes its water. And you have written
down the order of the flood.

</details>

<details>
<summary>Hint 3: counting down</summary>

An unsigned number never gets smaller than 0. `for (size_t turn = heights.size(); turn-- >
0;)` compares first and then takes one away, so the last turn is 0.

</details>

<details>
<summary>Worked solution: the walk</summary>

It stands above the last `return flow;`:

```cpp
    // One walk back, from the last square to the first: each hands on all that has come together in it.
    for (size_t turn = heights.size(); turn-- > 0;)
    {
        const uint32_t here = flow.order[turn];
        if (flow.to[here] != here) { flow.area[flow.to[here]] += flow.area[here]; }
    }
```

The `if` is there for the sea. A square of the sea has its own number in `to`, so it would
add its water to itself.

**The transfer.** This time from the front of `order` to its end, from the sea up. The water
of a brook's square has a height, and that is what the square passes on. Every other square
takes over the number that the one below it has, the one in `to`. That one had its turn
before, so the number is there. (The sea passes on 0. Some places have no brook between them
and the sea.) How high the place lies above its brook is its own height less this number.

</details>

### Checkpoint 3: where the water runs

```text
the island, 1024 x 1024 squares of 32 m, took 2.01 s
  hollows: 272 hectares lie under more than half a metre of water. The deepest is 5.3 m deep
  the longest way to the sea: 481 squares
  the land has 351.7 km2, and all mouths together have 351.7 behind them
  75 mouths have 1 km2 or more behind them, 5 have 10, and the largest has 41.1
drawn: Assets/Terrain/Island/Mine/Seen.png
written into the same folder: Island.png and the two pictures of its ground, with the brooks as soil
PASS: where the water runs, stage 2 (14285 checks)
```

Look at the picture once more. Where 0.7 km² or more lies behind a square, it is blue now.
The brown lines are gone.

- Were you right about the sum of all mouths, and about the square that forgets?
- Find the place where the wide line of Checkpoint 1 has ended. Where does its water reach the sea?
- How much ground should lie behind a square before you call it a brook? Near the top of the
  supplied program stands `BROOK_FROM`. Try 0.1 and 10. Then set it back to 0.7, and run it
  once more: section 4 uses what the last run has written.
- Look at all brooks together. Then think of a river on a real map. **What is different here?**

<details>
<summary>Check your answers</summary>

All mouths together have the whole land behind them, 351.7 km², because every drop gets to
the sea through one of them. A square that forgets takes away all that has come together in
it. That is at least its own rain, 0.001 km². Just above the largest mouth it is 41 km².
(The program compares more digits than it prints, so it notices the smallest one, too.)

The water of the wide line runs on to the west coast. It is the largest brook of the island:
41.1 km² lie behind its mouth. This is the same piece as at the top of the page:

![The same piece of the island without brown lines. Thin blue lines run down from the mountains on the right to the sea on the left, all of them without a gap. Most of them run side by side, and only a few join.](images/67-brooks-to-the-sea.jpg)

With 0.1 there are 1,070 km of brooks, a net over the whole island. With 0.7 there are 431
km, and with 10 only the last pieces of five.

The brooks run side by side, like the spokes of a wheel. 88 of them reach the sea, and 62 of
these have met no other one on their way. A real river looks like a tree: many small streams
join, again and again, until there is one.

</details>

### And the graphics card?

Suppose that the land changes while you play: somebody digs a ditch, or builds a dam. Then
you would want new lists within a frame, and the heights are on the graphics card already.

**Work it out:** a compute shader sees all squares at once, but each square knows only its
neighbors, as in the Game of Life (Chapter 20). So it works in passes. In each pass every
square asks its eight neighbors how high the water stands there. If one of them offers a
lower way than the square has so far, it takes that. How far does the flood get in one pass?
When is it done? And how would `area` be made?

<details>
<summary>Check your answer</summary>

It gets one square further in each pass. It is done when a whole pass changes nothing any
more. On your island the last change comes in pass 290. (Your longest way to the sea has
more squares than that. But for its height the water only needs some way that is low enough,
and that may be a shorter one.) Each pass asks all 1,048,576 squares, though most of them
have nothing to do. In your function every square has one turn.

For `area` each square hands on in every pass what has come in the pass before. That takes
as many passes as the longest way to the sea has squares, so about 480.

There is a trick for this second part. In each pass every square adds what it has so far to
its receiver. Then it asks the receiver: and whom do *you* give to? In the next pass it
gives to that square, two steps further down. After that it is four steps, then eight. The
sea gives to nobody, and whoever gets that answer is done. So nine passes are enough,
because 2⁹ is 512.

So the graphics card can do it. For a dam that would be worth the work. Here the CPU is the
better choice, for two reasons. The next square is always the lowest of all that wait, and
you know which one that is only when the one before is done. A thousand cores would wait for
one. And you need the lists only once, when the land is made, and not in every frame.

</details>

<details>
<summary>How long it takes</summary>

On a laptop with an AMD Ryzen AI 9 HX 370:

| | Debug | Release |
| --- | --- | --- |
| `waterFlow`, for the island | 2 s | 0.15 s |
| The whole supplied program | 12 s | 2 s |

In Debug every access to a `std::vector` checks its index first, and nothing is inlined.
That is slow. But a wrong index stops the program at once, at the line that has it. (The
other ten seconds are the supplied program's own work. At stage 0, where it does not call
your function, it takes nearly as long.) For Release choose "TutorialIslandMakerTests
(Release)" in VS Code's list under **Run and Debug**, and press F5.

</details>

---

## 4. On the ground

The supplied program has written the three pictures of the island a second time, into
`Assets/Terrain/Island/Mine/`. The heights are the old ones. But on the map of the ground
all old soil is grass now, and every brook is soil, from its spring to the sea.

Your program opens the folder `Island`, and that name stands in two of its files. Make one
constant out of it. In `GroundMaterials.h`, below `GROUND_NAMES`:

```cpp
// Chapter 67: the folder in Assets/Terrain/ with the three pictures of the island. "Island" is the supplied one.
inline constexpr const char* ISLAND_FOLDER = "Island/Mine";
```

In `GroundMaterials.cpp` the first line of `LoadMap` becomes:

```cpp
    const std::filesystem::path folder = executableDirectory() / "Assets" / "Terrain" / ISLAND_FOLDER;
```

and in `Terrain.cpp` the first line of `LoadHeightmap`:

```cpp
    const std::filesystem::path file = executableDirectory() / "Assets" / "Terrain" / ISLAND_FOLDER / HEIGHTMAP_FILE;
```

And F5 shall start your own program again. In `premake5.lua` write
`startproject "SandboxGame"`, as it was, and run `.\GenerateProjects.bat --tutorial-tests`
once more.

**Predict** before you start it: trees, ferns and flowers stand on this island. Which of
them move with the brooks, and which stay where they are? (Where trees grow is in Chapter
37, [section 6](ObjectsLevelsAndTrees.md#6-where-the-forest-grows), and the small plants are in Chapter 39, [section 8](PlantsUnderstory.md#8-three-small-plants-and-where-they-grow).)

### Checkpoint 4: to the sea

Press F5, and choose **Horizon**. Switch on the sky ([Chapter 35, section 7](35-Seeing-Far.md#7-the-sky-comes-back)). Then open
**Ground** in the panel, and tick **Show materials**. This is the view from the start, with
the old map above and with yours below:

![The island from 1,000 m up, twice, in false colors: green meadows, olive woods, grey and magenta mountains, and a strip of sea behind them. In the upper picture a wide brown line comes from the left and stops in the middle of a meadow. In the lower picture the brown lines are thin. The one at that place does not stop. It runs on through the meadow, and out of the picture at the lower right.](images/67-lines-and-brooks.jpg)

- Follow some of the lines with your eyes. Where the wide one ended, a thin one runs on.
- Press **Stream**, and untick **Show materials**. The brook comes toward you, passes you on
  the left, and runs on behind you. 2.6 km² of land lie behind this place. Click on the
  scene, so that the keys reach the camera. Then make half a turn, and follow the brook
  down. (Shift makes you four times as fast.) After 2.8 km you stand at the sea, at about
  (2556, 704). The panel shows where you are.
- Go up with E there, and look at the bed on the beach. It is a row of patches, and not a
  line. **Why?** Think of a step across a corner, and of the sampler that reads the map
  (Chapter 38, section 2).
- Were you right about the trees, the ferns and the flowers?

<details>
<summary>Check your answers</summary>

Half of this brook's steps go across a corner. There two squares of soil touch in a single
point. Half way between them the sampler takes a quarter of each of the four squares around,
and two of those are sand. So it finds only half as much soil there, and the sand shows. The
map knows where a brook runs. For the bed of a brook its squares are too large.

![A beach from 100 m up, with green land on the left and the sea on the right. Dark patches of soil lie in a row on the sand. The last one touches the water.](images/67-a-brook-at-the-sea.jpg)

The ferns have moved. They grow where the map says soil (and in the shade of the woods), so
now they stand along the brooks. Where the old soil was, there is grass, and flowers may
stand in it. The trees are where they were. They only ask how high and how steep the ground
is, and a noise that knows nothing of water. So some of them stand in the middle of a brook.

</details>

The bed of a brook is earth, as before. Nobody draws water in it yet.

When you have seen enough, write `"Island"` into `ISLAND_FOLDER` again. The pictures and the
numbers of the next chapters belong to that island.

---

## If something goes wrong

| What you see | Likely cause |
| --- | --- |
| F5 starts the other one of the two programs | You have changed `startproject`, and VS Code does not know it yet. Run `.\GenerateProjects.bat --tutorial-tests` once, and press F5 again |
| `LNK2019` for `waterFlow` | The projects do not know the new file yet. F5 in VS Code generates them anew by itself. Elsewhere run `.\GenerateProjects.bat --tutorial-tests` |
| "`level` is 1 m, and the water must stand at 5" | The square got the height of its ground. It gets the larger one: its ground, or the water beside it (section 2) |
| "in `order` it comes before ..." | The queue hands out the largest entry first, or the entry has the height of the ground in it and not that of the water (section 2) |
| "its water goes down 9.90 m for each square. On the steepest way it is 12.00" | The way across a corner counts as one square. It is 1.41 squares long (section 2) |
| "That is no neighbor, or it is higher, or the flood reaches it later" | A square at the edge of the map takes one on the other side for its neighbor. Or you compare the ground and not the water (section 2) |
| "`order` has 0 entries" | You ask for squares lower than 0. The sea is all that is 0 *or* lower (section 2) |
| A window that says `vector subscript out of range` | A neighbor outside of the map. Ask for the edge first, and work out its number after that |
| "the rain of ... comes through here, and `area` is ..." | If it is too little, the walk begins at the sea. It has to end there. If it is twice as much, a square of the sea has added its water to itself (section 3) |
| "the page's numbers are others" | Your island is not the supplied one. If you have made it yourself, set `WATER_TEST_PAGE_NUMBERS` to 0 |
| "`Island.png` is three lines of text" | A pointer of Git LFS lies there in place of the picture (Chapter 36, section 7) |
| `Horizon` shows the old ground | `"Island"` still stands in one of the two files, or `Assets/` has not been copied. In Visual Studio a new picture alone starts no build ([Chapter 13, section 6](13-Adding-TinyUSDZ.md#6-where-the-programs-files-live-assets)) |
| Hills of noise, and "No heightmap" in the log | There is no `Island.png` in `Mine/` yet. The supplied program writes it at stage 2 |

---

## Exit check

- [ ] The supplied program passes at stage 2.
- [ ] With your own map, in `Horizon` and with **Show materials**, every brown line that you
      followed downhill ended in another one or in the sea.
- [ ] You can say for each of the four lists in which walk it is made, the one from the sea
      or the one back.
- [ ] You can say why the flood never has to correct a number that it has written into `level`.
- [ ] F5 starts your own program again, and `ISLAND_FOLDER` is `"Island"`.

Now you know where the rain runs on this land. Its brooks run side by side, and few of them
ever meet. This chapter will go on with a land that its own rivers have cut. That part is
not written yet.

Back on the main route: [Renderer convergence](RendererConvergence.md), before Chapter 40.

---

## Sources

- Richard Barnes, Clarence Lehman and David Mulla, *Priority-Flood: An Optimal
  Depression-Filling and Watershed-Labeling Algorithm for Digital Elevation Models*, 2014,
  <https://arxiv.org/abs/1511.04463>: the flood with a queue that always hands out the
  lowest square.
- David G. Tarboton, *A new method for the determination of flow directions and upslope
  areas in grid digital elevation models*, 1997,
  <https://hydrology.usu.edu/dtarb/96wr03137.pdf>: the steepest of eight neighbors, there
  called D8, and a better way for water that wants to go between two of them.
- [`std::priority_queue`](https://en.cppreference.com/w/cpp/container/priority_queue): what it hands out first.
