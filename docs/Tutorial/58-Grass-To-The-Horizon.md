# 58 — Grass to the Horizon

> **The finished program.** You type this chapter into it, as it was on the day before. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Chapter 58's pages:** **1. Sections 1 to 3 — How much ground a field hides** · [2.
Sections 4 and 5 — What the capture knows](GrassToTheHorizonBake.md) · [3. Sections 6 and 7 — The canopy](GrassToTheHorizonCanopy.md) · [4.
Sections 8 to 10 — How far the cards go](GrassToTheHorizonReach.md).

**Goal:** the grass of the coast reaches the horizon. Today it ends not far from you. You
close the field without drawing it: far away the *ground* is painted as if the grass stood
on it. This layer is called the **canopy**.

### Checkpoint route

| Checkpoint | What you do | What you find out |
| --- | --- | --- |
| 1, start of section 1 | Look along the ground, and pull the grass out to 200 m | Where the field ends, and why more of it does not help |
| 2, end of section 1 | A test that is supplied | What the engine itself says about its grass |
| 3, section 2 | Two functions: how much ground a field hides | A hundred thousand rays agree |
| 4, end of section 2 | Four lines, for now | The same law on the island, in grey |
| 5, section 3 | Which share of the clumps the cards draw | The engine's own clumps agree |
| 6, end of section 3 | Three lines, for now | What becomes of the grey near you |
| [7, section 4](GrassToTheHorizonBake.md#checkpoint-7-a-capture-made-by-hand) | The pictures of the clumps, read back and added up | What the test makes of pictures that it knows |
| [8, end of section 4](GrassToTheHorizonBake.md#checkpoint-8-one-line-in-the-log) | Two barriers, right and then wrong | The grass in numbers, and not a pixel that changes |
| [9, end of section 5](GrassToTheHorizonBake.md#checkpoint-9-sixty-one-times-four-numbers) | All that the ground must know, in one buffer | It is there, and nobody reads it yet |
| [10, end of section 6](GrassToTheHorizonCanopy.md#checkpoint-10-compare-the-shaders) | One light for the grass and the ground | What has become of the compiled shaders of the grass |
| [11, section 7](GrassToTheHorizonCanopy.md#checkpoint-11-eight-pieces-against-many) | A way back through the grass, along the ray | How well eight pieces do |
| [12, section 7](GrassToTheHorizonCanopy.md#checkpoint-12-grass-to-the-horizon) | The canopy | Grass to the horizon |
| [13, end of section 7](GrassToTheHorizonCanopy.md#checkpoint-13-and-without-it) | The canopy off | Everything as before, and two more barriers |
| [14, end of section 8](GrassToTheHorizonReach.md#checkpoint-14-where-is-the-edge) | Cards that go on to 120 m and fade | Where the edge has gone |
| [15, end of section 9](GrassToTheHorizonReach.md#checkpoint-15-four-numbers) | A walk with the clock running | What it costs |

**Form:** typed into your tree from its own text, over the assembled reference; one supplied
CPU test. Every line that changes is printed.

**Before you start.** The finished program has this chapter in it already. Go back to the
day before it. In your `reference-main` folder: `git switch -c my-58 00c5db7`, then
`.\GenerateProjects.bat --tutorial-tests`. Commit what you have typed, and
`git switch reference-main` brings you back afterwards. Read on here and not in that folder:
the guide in it is of that day, too.

**GPU idea:** what is smaller than a pixel is not drawn piece by piece. The surface behind
it is painted with the average. How much of that surface is hidden is a question of chance,
and it has a short answer (section 2).

**Vulkan idea:** one mip level of an image with 224 layers goes back to the CPU, right after
the levels are made and before anybody reads them. Three barriers stand around that copy
(section 4). And a uniform buffer gets new numbers in every frame, with one buffer for two
frames in flight (section 5).

**Read after:** [Chapter 56](56-Everything-Bends.md). When you are done, go back to the far-view route, to [43 —
Waves to the Shore](43-Waves-To-The-Shore.md), if you have not done it yet.

**ROADMAP:** step 21+ — the `Horizon` demo's grass reaches the horizon.

**Module:** the Grass and Horizon demos (`pf::demos::grass`, `pf::demos::horizon`). The
island's set gets a binding 10, a uniform block of 976 bytes. `GrassParameters` keeps its
720 bytes. There are three new flags, `--grass-canopy`, `--grass-canopy-view` and
`--grass-reach-fade`, and two new routes for the camera, `walk` and `turn`.

**Math:** the chance that a ray meets nothing in a random field, and an area divided by a
sine (section 2). A mean that is put together from three pieces (section 3). A sum along a
ray (section 7).

**Prerequisites:**

- [Chapter 46, sections 2](46-Capturing-Grass-Clumps.md#2-put-views-where-the-eye-goes) and [3](46-Capturing-Grass-Clumps.md#3-a-mip-is-not-a-new-material): the pictures of the clumps, and what their mip levels hold.
- [Chapter 47, sections 1](47-Grass-Representation-Handover.md#1-keep-the-plants) and [3](47-Grass-Representation-Handover.md#3-make-coverage-observable): every clump has a rank, and a card covers a share
  of a pixel's samples.
- [Chapter 48, section 3](48-Grass-In-The-Coastal-Pipeline.md#3-separate-population-from-reach): how many clumps grow at each distance, and how far they are drawn.
- [Chapter 41, section 3](41-Grass-On-The-Island.md#3-habitat-before-density), and [Chapter 38, section 2](38-Ground-Materials.md#2-the-map-on-the-gpu-and-the-islands-set): where grass grows, and the
  island's descriptor set.
- Chapter 53, [section 6](RollingWindSeen.md#6-a-gust-you-can-see-from-far-away): the light of the grass.
- Chapter 56, [section 2](EverythingBendsATree.md#2-a-tree-bends-from-its-foot): one shader that is compiled twice.
- [Chapter 28, sections 2](28-Clouds.md#2-fog-measured) and [3](28-Clouds.md#3-marching-a-ray): how much a fog hides, and light from front to back.
- [Chapter 20, section 9](20-Compute-Fundamentals.md#9-reading-results-back-without-stalling), and Chapter 39, [section 9](PlantsUnderstory.md#9-planted-by-the-gpu): reading a buffer back, and
  `vkCmdUpdateBuffer`.
- [Chapter 8, section 8](08-Resources-And-Descriptors.md#8-one-layout-two-languages): one struct for C++ and GLSL.

<details>
<summary>Where the code goes: every file that this chapter changes</summary>

| File | What happens there |
| --- | --- |
| `premake5.lua`, `Tests/TutorialHarness/GrassCanopyTests.cpp` | Section 1: the supplied test and its project. Section 5: two folders for it. Section 7: one shader is compiled twice |
| **New:** `Shaders/Grass/GrassCanopy.h` | Section 2: how much a field hides. Section 3: the share of the cards. Section 7: the way back along the ray |
| **New:** `Source/PillowFort/Demos/Grass/GrassCanopyTable.h`, `Source/PillowFort/Demos/Grass/GrassCanopyTable.cpp` | Section 4: the pictures of the clumps, added up |
| `Source/PillowFort/Demos/Grass/GrassClumpAtlas.h`, `Source/PillowFort/Demos/Grass/GrassClumpAtlas.cpp` | Section 4: the copy, its barriers, and taking it after the fence |
| `Source/PillowFort/Demos/Grass/GrassField.h`, `Source/PillowFort/Demos/Grass/GrassField.cpp` | Section 4: who asks for the copy, and who keeps the sums. Section 8: how the cards fade |
| **New:** `Shaders/Horizon/GrassCanopyBlock.h` | Section 5: the uniform block. Section 8: one comment |
| `Source/PillowFort/Demos/Horizon/Terrain.h`, `Source/PillowFort/Demos/Horizon/Terrain.cpp` | Section 5: binding 10, and `RecordCanopy`. Section 7: two more pipelines |
| `Source/PillowFort/Demos/Horizon/CoastalArea.h`, `Source/PillowFort/Demos/Horizon/CoastalArea.cpp` | Section 4: Horizon asks. Section 5: the block is filled. Section 7: the switches. Section 8: one slider |
| **New:** `Shaders/Grass/GrassLightBody.glsl`, `Shaders/Grass/GrassGust.glsl`; `Shaders/Grass/GrassFragmentKernel.glsl` | Section 6: the light of the grass, in a file of its own |
| `Shaders/Horizon/Terrain.frag.glsl`, **New:** `Shaders/Horizon/GrassCanopyLight.glsl`, `Shaders/Grass/GrassClumpSource.h` | Sections 2 and 3: a few lines, for now. Section 7: the canopy. Section 8: how the cards fade |
| `Shaders/Grass/GrassTypes.h` | Section 8: a number that nobody used gets a name |
| `Source/PillowFort/Demos/Horizon/HorizonDemo.h`, `Source/PillowFort/Demos/Horizon/HorizonDemo.cpp` | Section 7: whether the canopy is drawn. Section 8: a setter. Section 9: the routes |
| `Source/SandboxGame/Main.cpp` | Sections 7 and 8: the flags, and new defaults |

</details>

A new function or block gets one blank line above it and one below, like its neighbors. A
line that joins a row of others stands right against them.

---

## 1. Where the field ends

### Checkpoint 1: where the grass stops

In this chapter you build often. Three functions save you the long lines. Paste them into a
PowerShell window at the root of your folder, and leave that window open:

```powershell
function Build-Target($target, $configuration)
{
    .\GenerateProjects.bat --tutorial-tests
    if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
    & 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' `
        .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true `
        /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true `
        "/p:Configuration=$configuration" /p:Platform=x64 "/t:$target"
    if ($LASTEXITCODE -ne 0) { throw 'The build failed.' }
}
function Build-Program($configuration = 'Release') { Build-Target 'SandboxGame' $configuration }
function Start-Horizon
{
    & .\Build\Artifacts\Release\SandboxGame\SandboxGame.exe --demo Horizon --horizon-view 'Wind edge' `
        --msaa 4 --width 1920 --height 1080 @args
}
```

Now `Build-Program` builds, and `Start-Horizon` starts Horizon in the grass at the edge of a
wood. The window of PowerShell waits until you close the program. So close it before you
build or start again.

```powershell
Build-Program
Start-Horizon
```

**Look along the ground, away from you.** What stands there, and how far does it go?

<details>
<summary>What you see</summary>

Around you stand blades. From about 20 m on they are clumps on cards, and there are fewer
and fewer of them. At 42 m the last one stands. Behind it is only the ground of Chapter 38,
with a photograph of grass on it. Between 150 and 300 m that photograph fades into one flat
color.

![Horizon at Wind edge before this chapter, a strip across the middle of the frame: tall blades in the foreground, clump cards thinning out behind them, and past them, under and between the oaks, flat ground with no grass standing in it.](images/58-wind-edge-today.png)

(The middle of the picture, on an RTX 5090.)

</details>

The cure seems plain: more cards. In the group **Coastal area** pull **Grass reach** from 42
to 200 m. **Does the field look full now?**

<details>
<summary>What you see</summary>

No. The cards go on to 200 m, but they stand far apart, and between them lies the same flat ground.

How many clumps grow, and how far they are drawn, are two different things ([Chapter 48,
section 3](48-Grass-In-The-Coastal-Pipeline.md#3-separate-population-from-reach)). Up to 12 m all of them grow. Then they get fewer, and from 42 m on only 15 %
are left. A longer reach draws more of these 15 %. The other 85 % are never drawn.

</details>

Those 85 % are what this chapter draws, without a single card.

<a id="ch58-where-it-ends"></a>

### Attempt CH58-where-it-ends: how many cards are 200 m of them?

Choose **Stats** in the sidebar, and look at **Coastal systems**. **Grass camera clumps**
counts the cards in your picture. (Nearer than about 20 m the clumps are blades, and are not
in this number.) **Clump draw** is how long the graphics card needs for the cards.

At a reach of 42 m there are 628 of them, in a window of 1920 × 1080. **How many will it be
at 200 m?** Work it out before you look. You need the area, and how densely it is planted:

- from 20 to 42 m from you, the share of the clumps that grow falls evenly, from 0.77 to 0.15;
- from 42 m on it stays at 0.15.

Assume that the cards begin at 20 m, that grass grows equally well everywhere, and that you
see the same part of every ring around you.

**Acceptance:** your number, the panel's number, and the two times.

**Transfer:** most of the new cards stand far behind the old ones. Where on the screen are
they? And how many pixels wide is one of them at 150 m, if it is 1.3 m wide?

<details>
<summary>Hint 1: two rings</summary>

One goes from 20 to 42 m, the other from 42 to 200 m. A ring is a large disc without a small one.

</details>

<details>
<summary>Hint 2: the first ring</summary>

The share falls from 0.77 to 0.15. The middle of the two is 0.46. But there is more ground
in the outer part of the ring, so it is a little less.

</details>

<details>
<summary>Hint 3: a ratio</summary>

You do not have to know what part of a ring you see. It is the same for all of them. How
many times as much planted ground is there at 200 m?

</details>

<details>
<summary>Worked solution: two rings, and what the island makes of them</summary>

The first ring has 4,285 m². Worked out exactly, a share of 0.42 of it is planted, and that
is 1,820 m². The second ring has 120,120 m², and 15 % of it is 18,018 m². Together that is
19,838 m² in place of 1,820, eleven times as much. That would be 6,800 cards.

The panel says 5,697. Farther away from here there is more forest, and under trees grows
less grass. But the main thing is true: it is the *area* that counts, and it grows much
faster than the distance.

On an RTX 5090 the cards take 1.93 ms in place of 0.95, and the whole frame 4.78 in place of
3.38. And the field still does not look full.

**The transfer.** In a thin band right below the horizon. A window of 1080 lines has 540 /
tan 30° = 935 pixels for every radian. So at 150 m a card is 1.3 / 150 · 935 = 8 pixels
wide, and each of its blades is much thinner than a pixel. You pay for thousands of cards,
and get a few pixels for each.

</details>

### Checkpoint 2: a test that grows with the chapter

Close the program, and **keep this build** before you change anything. You compare with it
until the end of the chapter:

```powershell
Copy-Item -Recurse .\Build\Artifacts\Release\SandboxGame ..\SandboxGame-before-58
```

Much of this chapter is arithmetic, and a picture does not tell you whether that is right. A
test does. It is supplied, and has a stage for almost every section. Fetch it:

```powershell
git restore --source 349835b -- Tests/TutorialHarness/GrassCanopyTests.cpp
```

It comes at its last stage. Near its top, change the line that begins with `#define PF_TEST_STAGE`:

```cpp
#define PF_TEST_STAGE 0   // raised in each section of Chapter 58
```

Its project goes into `premake5.lua`, below the project `TutorialPlantWindTests`:

```lua
    project "TutorialGrassCanopyTests"   -- Chapter 58: the canopy's statistics, on the CPU, one stage per section
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/GrassCanopyTests.cpp" }
        includedirs { "Vendor/GLFW/include" }   -- GrassField.h reaches GlfwWindow.h through Demo.h
        links { "PillowFortEngine", "GLFW", "ImGui", "TinyUSDZ" }
```

And a fourth function for your PowerShell window builds and runs it:

```powershell
function Test-Canopy
{
    Build-Target 'TutorialGrassCanopyTests' 'Debug'
    & .\Build\Artifacts\Debug\TutorialGrassCanopyTests\TutorialGrassCanopyTests.exe
}
```

Now `Test-Canopy` prints this:

```text
reach 42 m: 360 tiles, 404 examined
reach 120 m: 559 tiles, 624 examined
reach 160 m: 708 tiles, 809 examined
reach 200 m: 896 tiles, 1044 examined
PASS: grass canopy, stage 0 (15 checks)
```

At stage 0 the test needs nothing of yours. It asks the engine: how densely does the grass
grow at 12, 30 and 42 m, and in how many tiles is it made? It also finds that there is one
clump for every 2/3 m, in both directions. That makes **2.25 clumps for each square metre**.
You need this number soon.

If the compiler misses `Grass/GrassCanopy.h`, the stage is not at 0 yet.

---

## 2. How much ground a field hides

### Discs on a floor

First something simpler. You throw round discs of paper on a floor, without looking. Each
has the area *a*, and there are *n* of them for each square metre.

**Work it out:** say that *n · a* is 1. So all the discs together are exactly as large as
the floor. How much of the floor do you still see: nothing, a little, or a lot?

<details>
<summary>Check your answer</summary>

37 %. Some discs lie on others, and so a part of the floor stays bare.

Take one point of the floor. It is bare if no disc has its middle near it, and "near" is an
area *a* around the point. On average *n · a* middles lie in such an area. If they fall by
chance, the chance that there is none is e to the power of −*n · a*:

$\displaystyle P_{\text{bare}} = e^{-n a}$

For 1 that is 0.37. You have met this number in [Chapter 25, section 9](25-Grass-Blades.md#9-forty-thousand-blades): that many
squares of the meadow would have got no blade.

</details>

> **Jump:** *n · a* is not a share of anything. It says how many discs lie over a point, on
> average. While there are few discs, nearly every new one finds bare floor. Later most of them
> fall on others. So the floor fills quickly at first, then slowly, and never quite.

### Lift your eyes

Now the floor is a meadow, and the discs are clumps of grass. And you do not look down on
them. You look across them, at a flat angle, and your ray passes over a lot of grass before
it lands.

Put a sheet of glass across the ray, at a right angle to it. Every clump shows on it as a
shape of some area A. And a square metre of ground gets narrow there. Only sin *e* of it is
left, if *e* is the angle between your ray and the ground. So on the glass the clumps stand
closer together, by 1 / sin *e*. Apart from that it is the floor with the discs:

$$ \tau = \frac{n\thinspace A\thinspace m}{\sin e}, \qquad \text{cover} = 1 - e^{-\tau} $$

- *n* is the 2.25 clumps for each square metre.
- *A* is the area of one clump, seen from the side: 0.123 m². (In section 4 you get this
  number out of a picture.)
- *m* is the share of the clumps that counts. For now all of them do, and *m* is 1.
- τ, "tau", is the **optical depth**: how many clumps your ray meets, on average. It is the
  same law as for the fog in [Chapter 28, section 2](28-Clouds.md#2-fog-measured).

You stand 2.5 m above a level meadow, and look at the ground 10 m away. Your ray is 10.3 m
long, so sin *e* is 2.5 / 10.3 = 0.243. Then τ is 2.25 · 0.123 / 0.243 = 1.14, and 68 % of
the ground is hidden.

> **Jump:** from a floor to a view. No clump gets larger when it is far away. But the farther you
> look, the flatter your ray comes in, and the smaller the sine. So the same field hides much more
> of its ground far away than near you.

**On a slope** two things change. A tilted square metre has less level ground under it, and
so fewer clumps: *n* times the *y* of its normal. And *e* is the angle between the ray and
the *slope*.

<a id="ch58-gap-law"></a>

### Attempt CH58-gap-law: two functions and four numbers

Write a new file, `Shaders/Grass/GrassCanopy.h`. The shader of the ground and the test both
include it, so both use the same law. It has two functions, all with `float`:

- `grassCanopyOpticalDepth(clumpsPerSquareMetre, projectedArea, missingShare, groundUp,
  sinGround)` gives τ. `groundUp` is the *y* of the ground's normal, and `missingShare` is
  *m*. Hold the sine at 0.02 or above. Otherwise you divide by 0 where the ground is seen
  from its edge. That number is a macro with the name `GRASS_CANOPY_MIN_SINE`, because the
  test asks for it.
- `grassCanopyCover(opticalDepth)` gives the cover.

C++ and GLSL have to read the file, as in [Chapter 8, section 8](08-Resources-And-Descriptors.md#8-one-layout-two-languages). In C++ the functions
are `inline` and stand in the namespace `pf::demos::grass`. And C++ must be told where `exp`
and `max` are. GLSL has them by itself.

Then work out the cover for an eye 2.5 m above level ground, **at 30 m and at 100 m**. First
for all clumps, *m* = 1. Then for *m* = 0.47, because later the cards draw some of them, and
some of the ground is forest.

**Acceptance:** your four numbers, and Checkpoint 3.

**Transfer:** the law does not ask how *high* the clumps are. But through high grass your
ray has a longer way. Why does that not matter here?

<details>
<summary>Hint 1: the sine</summary>

2.5 / √(d² + 2.5²), for ground at the distance d.

</details>

<details>
<summary>Hint 2: names for two languages</summary>

A macro is `inline` in C++ and nothing in GLSL. And `using std::exp;` inside the namespace
gives C++ the name that GLSL has anyway.

</details>

<details>
<summary>Hint 3: what to be surprised at</summary>

Compare the two numbers for 100 m. How large does τ have to be, to leave 1 % of the ground bare?

</details>

<details>
<summary>Worked solution: two functions, and a field that closes by itself</summary>

`Shaders/Grass/GrassCanopy.h`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief Chapter 58: the grass canopy's cover, shared by the terrain shader and the CPU tests
/// @copyright (C) Gary 2026
///========================================================
#ifndef PF_GRASS_CANOPY_H
#define PF_GRASS_CANOPY_H

// The smallest sine of the angle between the view and the ground that the cover is computed at: a guard for ground
// seen edge-on, where the optical depth would grow without bound.
#define GRASS_CANOPY_MIN_SINE 0.02f

#ifdef __cplusplus
#include <cmath>
#include <glm/common.hpp>
namespace pf::demos::grass
{
using std::exp;
using std::log;
using glm::max;
using glm::min;
#define PF_CANOPY_FUNCTION inline
#else
#define PF_CANOPY_FUNCTION
#endif

// Chapter 58 section 2: the gap law of a random field. A view ray crosses the clumps the cards do not draw like a ray
// through a Poisson field: the chance it meets none is exp(-tau), where tau is the expected number of clumps it meets.
// clumpsPerSquareMetre counts per square metre of horizontal ground, so groundUp (the ground normal's y) turns it into
// clumps per square metre of a slope; projectedArea is one clump seen at the view's elevation; missingShare is the part
// of the population the cards leave out; and the ray spends 1 / sinGround of a metre in the layer for every metre of
// its height.
PF_CANOPY_FUNCTION float grassCanopyOpticalDepth(float clumpsPerSquareMetre, float projectedArea, float missingShare,
                                                 float groundUp, float sinGround)
{
    return clumpsPerSquareMetre * groundUp * projectedArea * missingShare / max(sinGround, GRASS_CANOPY_MIN_SINE);
}

// The share of the ground the missing clumps hide: one minus the chance of meeting none.
PF_CANOPY_FUNCTION float grassCanopyCover(float opticalDepth)
{
    return 1.0f - exp(-opticalDepth);
}

#undef PF_CANOPY_FUNCTION
#ifdef __cplusplus
}
#endif
#endif
```

| | 30 m | 100 m |
| --- | --- | --- |
| sin *e* | 0.083 | 0.025 |
| *m* = 1 | τ = 3.3, cover 0.96 | τ = 11, cover 1.00 |
| *m* = 0.47 | τ = 1.6, cover 0.79 | τ = 5.2, cover 0.99 |

(From here on these pages speak of the file as it stands here. If yours looks different,
take this one.)

At 100 m, less than half of the clumps hide 99 % of the ground. A τ of 4.6 is enough for
that. The field is not closed because there are so many clumps. It is closed because your
ray is so flat that it passes so many of them.

**The transfer.** Grass that is twice as high makes the way twice as long. But the same
clumps are spread over twice the height, so there are half as many for each metre of the
way. The height cancels out. That is true as long as the ground does not bend, and section 7
comes back to it.

</details>

### Checkpoint 3: a hundred thousand rays

Raise the stage of the test, and call `Test-Canopy`:

```cpp
#define PF_TEST_STAGE 1   // raised in each section of Chapter 58
```

After the lines that you know come these:

```text
elevation 45 deg, n 12: tau 2.29183, gaps 0.1004 measured, 0.101081 from the law
elevation 25 deg, n 1.5: tau 0.614356, gaps 0.54035 measured, 0.540989 from the law
elevation 8 deg, n 1: tau 1.35894, gaps 0.25803 measured, 0.256934 from the law
elevation 2 deg, n 0.5: tau 2.73456, gaps 0.06594 measured, 0.0649225 from the law
PASS: grass canopy, stage 1 (28 checks)
```

It plants cards by chance, turns each of them somewhere, and sends 100,000 rays through
them, at four angles. Then it counts the rays that reach the ground, and compares them with
your law.

If only "ground seen edge-on" fails, the sine is not held at 0.02.

### Checkpoint 4: the law on the island

Now let the ground itself show how much of it would be hidden: black for nothing, white for
everything. This is for now, and section 3 takes it out again. In
`Shaders/Horizon/Terrain.frag.glsl`, below the `#include` of `ShorelineWetMaterial.glsl`:

```glsl
#include "../Grass/GrassCanopy.h"   // for now (sections 2 and 3)
```

and below the line `color = albedo * lightAt(shading, sunLit, worldPosition);`:

```glsl
            // For now: how much of this ground a field of clumps would hide, as grey.
            float missing = 1.0;
            float tau     = grassCanopyOpticalDepth(2.25, 0.123, missing, N.y, dot(V, N));
            color = vec3(grassCanopyCover(tau));
```

Build and start. Under **Coastal area** untick **Island grass**, so that no grass stands
before the ground. (Under **Plants** you can untick **Understory** as well. That takes the
bushes away.) **Predict,** before you look: where is it dark, and where is it light?

Then look for a place that does not fit your rule. There is a hill on the right, about 200 m
away. **Why is it greyer than the meadow in front of it?**

<details>
<summary>What you see</summary>

At your feet the ground is grey, and about 40 % of it would be hidden. At 10 m it is two
thirds, and from 35 m on the meadow is white.

The hill is farther away, but it faces you. So your ray meets it at a steeper angle, and the
law says that you see more of its ground, about a quarter. You find the same near you, in
the low waves of the ground: the sides that face you are darker.

</details>

Now look at the same field from above. Under **Objects** choose **Aerial** as the
**Viewpoint**. From 1,000 m up, at 55°, the whole island is grey. sin *e* is 0.82, and the
field hides only 29 % of its ground.

Keep the darker sides of those waves in mind. The law says that you see more ground there.
Section 7 asks whether that is true.

---

## 3. Two forms of one field

The cards are one form of the field, and the canopy is the other. In section 7 the ground
gets the color of grass, wherever it is white now. But near you every clump is drawn
already. The same grass would be there twice. So the ground may stand only for the clumps
that nobody draws, and you have to know how many these are.

How many clumps *grow* at each distance is the **density** D. It is 1 up to 12 m, and from
there it falls to 0.15 at 42 m. (And over the last 4 m before the reach it falls to 0, so
that the cards do not end all at once. Section 8 is about that.) How many are *drawn* is not
quite the same. Every clump has a **rank** *r*, a number between 0 and 1 that it keeps for
ever, and it is drawn while *r* is below D. As you walk away, D falls, and one clump after
the other has to go. So that none disappears from one frame to the next, its card gets
thinner first, over a band *b* of 0.08 ([Chapter 47, section 1](47-Grass-Representation-Handover.md#1-keep-the-plants); the band is from Chapter
26, section 7). This is how much of its card a clump shows:

$$ c(r) = \text{clamp}\left(\frac{D - r}{\min(b,\ 1 - r)},\ 0,\ 1\right) $$

The ranks are spread evenly from 0 to 1. So the share that the cards draw is the mean of *c*
over all ranks.

<a id="ch58-two-forms"></a>

### Attempt CH58-two-forms: what the cards draw

Draw *c* over *r* on paper, for D = 0.5. How much do the clumps give that show their whole
card? And how much do those give that are fading? Their sum is the share, *s*. Then do the
same for a D below *b*, where every clump is fading.

Then write two more functions for `GrassCanopy.h`:

- `grassCardShare(density, fadeBand)` gives *s*. It is 0 without any density, and 1 at full
  density. Hold the band between 0.001 and 0.5. Above D = 1 − *b* there is a third piece,
  because `1 − r` cuts the band short there. The mean is then 1 − *e* · (1 + *e* / (2*b*) +
  ln(*b* / *e*)), with *e* = 1 − D. Take this one as it is.
- `grassCanopyMissingShare(habitat, density,
  fadeBand)` gives the share that no card draws. `habitat` says how well grass grows at the
  place, from 0 to 1.

**Acceptance:** your *s* on paper, for D = 0.5 and for D = 0.04, and then Checkpoint 5.

**Transfer:** say that you had used the piece for the middle everywhere. How wrong is it
when D is a little below 1? At which distance from you is that, and what would you see on
the ground there?

<details>
<summary>Hint 1: two parts</summary>

*c* is 1 up to the rank D − *b*. From there it falls in a straight line to 0, at the rank D.

</details>

<details>
<summary>Hint 2: a triangle</summary>

The area below a line that falls from 1 to 0 over the width *b* is half of *b*.

</details>

<details>
<summary>Hint 3: when all of them fade</summary>

For D below *b* the line begins at the rank 0, at the height D / *b*. It is a triangle
again, D wide.

</details>

<details>
<summary>Worked solution: three pieces</summary>

In the middle the whole cards give D − *b*, and the fading ones *b* / 2. So *s* = D − *b* /
2, and for D = 0.5 that is 0.46. Below the band it is a triangle, D · (D / *b*) / 2, and for
D = 0.04 that is 0.01. Below `grassCanopyCover`:

```cpp
// Chapter 58 section 3: the share of the population the cards draw, on average, where the schedule's density is
// density (already multiplied by the reach factor). It is exactly the generator's coverage,
// grassPopulationCoverage in GrassClumpSource.h, averaged over the clumps' ranks: the integral over r in [0, density) of
// clamp((density - r) / min(b, 1 - r), 0, 1). Near full density the band narrows to 1 - rank, so the share reaches 1
// at density 1 with no step, and it stays exact in the reach's outer fade.
PF_CANOPY_FUNCTION float grassCardShare(float density, float fadeBand)
{
    float D = density;
    float b = min(max(fadeBand, 0.001f), 0.5f);
    if (D <= 0.0f) { return 0.0f; }
    if (D >= 1.0f) { return 1.0f; }
    if (D < b) { return D * D / (2.0f * b); }
    if (D <= 1.0f - b) { return D - 0.5f * b; }
    // Past 1 - b the band is cut short by 1 - rank: a full part, a ramp of width b, then the shrinking ramp. Summed and
    // written in what is left to full density, e = 1 - density, so nothing small is found as the difference of two
    // large numbers: at e = b it is D - b / 2 again, and it reaches 1 as e reaches 0.
    float e = 1.0f - D;
    return 1.0f - e * (1.0f + e / (2.0f * b) + log(b / e));
}

// The share of the habitat's clumps that no card stands for.
PF_CANOPY_FUNCTION float grassCanopyMissingShare(float habitat, float density, float fadeBand)
{
    return habitat * (1.0f - grassCardShare(density, fadeBand));
}
```

The third piece is written with `e`, which is what is left to full density. *s* is then 1
minus a small number, and nothing small has to be found as the difference of two large ones.

**The transfer.** At D = 0.99 the middle piece gives 0.95, and the right number is 0.969.
Close to 1 it gives 0.96 in place of 1. D leaves 1 at 12 m from you. So from there on the
ground would paint 4 % of the clumps that the cards draw as well. You would see a ring
around you, where the ground gets a little greener from one step to the next.

</details>

> **Jump:** shares add up, and gaps multiply. Where a card stands in front of the canopy, you see
> the ground only through a gap in both. The cards have one part of τ, and the canopy has the rest.
> e^(−τ₁) · e^(−τ₂) is e^(−(τ₁ + τ₂)), so both together hide as much as the whole field would. That
> holds as long as the gaps of one know nothing of the gaps of the other.

<details>
<summary>Where that is not quite true</summary>

Between two cards it is not. A card that is 40 % solid fills 40 % of a pixel's samples, and
always the same ones ([Chapter 47, section 3](47-Grass-Representation-Handover.md#3-make-coverage-observable)). So two of them, one behind the other,
hide no more than one. Far away, where many cards overlap, they hide less than their share.
The canopy does not make up for that.

</details>

### Checkpoint 5: the engine's own clumps

Raise the stage, and call `Test-Canopy`:

```cpp
#define PF_TEST_STAGE 2   // raised in each section of Chapter 58
```

The new lines:

```text
the share and the generator's mean coverage differ by at most 1.0122e-06
at 12 m the cards draw 1 of the clumps
at 20 m the cards draw 0.733333 of the clumps
at 30 m the cards draw 0.45 of the clumps
at 41 m the cards draw 0.00485272 of the clumps
PASS: grass canopy, stage 2 (32 checks)
```

It takes the function by which the engine fades its clumps, and averages it over 100,000
ranks, for 107 densities. Then it compares that with your `grassCardShare`.

**Would it notice a mistake?** Near the top of the test, set `GRASS_CANOPY_TEST_CONTROL`
to 1. Now it uses the middle piece everywhere, in a copy of its own. **Predict** what happens
to the 32 checks. Run it, and set the number back to 0.

<details>
<summary>What happens</summary>

Two of them fail: the comparison with the engine, and the sum of what is drawn and what is
missing. No other check uses the wrong piece.

</details>

### Checkpoint 6: only what is missing

In `Terrain.frag.glsl`, in place of `float missing = 1.0;`:

```glsl
            float away    = distance(worldPosition.xz, frame.cameraPosition.xz);
            float density = mix(1.0, 0.15, clamp((away - 12.0) / 30.0, 0.0, 1.0)) * (1.0 - smoothstep(38.0, 42.0, away));
            float missing = grassCanopyMissingShare(1.0, density, 0.08);
```

(These are Horizon's numbers for a reach of 42 m.) Build and start, and untick **Island
grass** again. **What has changed, and where?**

<details>
<summary>What you see</summary>

Up to 12 m the ground is black, because the cards draw everything there. Then it gets
lighter quickly. At 20 m a little less than half of it would be hidden, and at 35 m nearly
all, as before. Tick **Island grass**, and the grass stands exactly on the dark part. Where
it gets sparse, the ground gets light.

</details>

The ground knows now where it is needed. **Take all of these lines out again,** the
`#include` too. From here on the picture must stay as it was, until section 7 draws the
canopy.

You had to believe two things so far: that a clump has an area of 0.123 m², and that it has
the same area from every angle. The program has a picture of every clump, from 56
directions. It knows better.

Next in this chapter: [Sections 4 and 5 — What the capture knows](GrassToTheHorizonBake.md).
