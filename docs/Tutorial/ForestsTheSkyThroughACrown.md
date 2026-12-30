# 40 — Forests to the Horizon, page 4: the sky through a crown

> **The finished program.** You type this chapter into it, as it was on the day before. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Chapter 40's pages:** [1. Forests to the horizon](40-Forests-To-The-Horizon.md) · [2. Five kinds of trees](ForestsFiveKindsOfTrees.md) · [3.
Leaves that glow](ForestsLeavesThatGlow.md) · **4. The sky through a crown**.

Stand under a tree and look up. You see the sky in a hundred places. On this island you do,
too, as long as the tree is near. But look at a wood from the air, and something is wrong with
its farther half.

On this page you find out what it is, and which line of which shader does it. In the end the
far wood looks like the near one.

(The finished program is mended already. You see the old far trees in it only with
`--crown-gaps 0`. Page 1 starts it like that, because its pictures and its answers are older than
this page.)

### Checkpoint route

| Checkpoint | What you write | What you look at |
| --- | --- | --- |
| 21, in section 17 | Nothing yet | A line in a wood |
| 22, end of section 17 | Two changes to the far trees | The same wood |
| 23, end of section 18 | A function: which samples a tree takes | A deep wood |
| 24, end of section 19 | Which picture, and how sharp | A flight round a wood |
| 25, end of section 20 | Dice for one sample, a second pipeline, and a box | The wood with one sample, and the time |

**Form:** typed into the finished program, as pages 2 and 3 are. Every line that changes is
printed. One CPU test is supplied.

**Before you start.** Where are you?

1. *You have typed page 3.* Go on in that folder, on the branch with your work (`my-trees` or
   `my-leaves`).
2. *You have not.* The finished program has this page in it already, so go back to the day
   before it. In your `reference-main` folder, commit what you have changed, and then
   `git switch -c my-crowns 17606b4`. This program has page 3 in it.

In both cases run `.\GenerateProjects.bat --tutorial-tests`, build in Release, and take a
picture for the exit check:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view Treeline --sky off --msaa 4 --width 1600 --height 900 `
    --fixed-dt 0.016666667 --frames 120 --coast-grass 0 --capture-output balls.bmp
```

When you are done, commit your work, and `git switch reference-main` brings you back. Read on
here and not in that folder: the guide in it is older than this page.

**GPU idea:** a fragment shader can say itself which samples of its pixel are covered. It
writes them into `gl_SampleMask`, one bit for each.

**Math:** how much two things cover together, if neither knows of the other (section 18).

**ROADMAP:** step 21+ — the `Horizon` demo's far woods look like the near ones.

**Prerequisites:**

- Page 1, [section 1](40-Forests-To-The-Horizon.md#1-a-picture-that-is-still-a-surface): four pictures for one eye, their mip levels, and what the
  alpha says.
- [Chapter 18, section 8](18-Anti-Aliasing.md#8-alpha-to-coverage-for-cutouts) and Chapter 39, [section 5](PlantsLeavesAtADistance.md#5-alpha-to-coverage): samples, and alpha to
  coverage. Chapter 39, [section 6](PlantsLeavesAtADistance.md#6-leaves-that-thin-out): why leaves are cut at all.
- [Chapter 38's section 13](GroundMaterialsWithoutRows.md#13-the-first-cures): what a sampler does when the pixel beside it reads
  somewhere else.
- [Chapter 21](21-GPU-Particles.md): random numbers in a shader.

<details>
<summary>Where the code goes: every file that this page changes</summary>

| File | What happens there |
| --- | --- |
| `Shaders/Horizon/Impostor.frag.glsl` | Sections 17 to 20: a pixel of a far tree |
| **New:** `Shaders/Horizon/CrownGaps.h` | Section 18: which samples. Section 19: which picture, which mip level |
| `Shaders/Horizon/Impostor.vert.glsl` | Section 19: where in the square a pixel lies |
| `Impostors.h`, `Impostors.cpp` | Section 18: the shader learns how many samples there are. Section 20: a second pipeline |
| `HorizonDemo.h`, `HorizonDemo.cpp` | Section 20: the two boxes |
| `Shaders/Horizon/LeafFragment.glsl` | Section 20: the leaves of the meshes, with one sample |
| `premake5.lua`, `Tests/TutorialHarness/CrownGapTests.cpp` | Section 18: the supplied test. Section 19 raises its stage |

The C++ files are in `Source/PillowFort/Demos/Horizon/`.

</details>

---

## 17. What is wrong behind the line?

Start the program in PowerShell, in its folder:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view "Pine coast" --sky sun --msaa 4
```

You are in the air above a wood by the sea.

### Checkpoint 21: a line in the wood

Look at the wood, from its near edge to the hills. **Somewhere in it runs a line. What is
different behind it?** Then fly toward one tree behind the line, one that stands by itself,
until it changes. Fly back until it changes again (that takes about 70 m), and forward once
more. **What does the picture lack that the mesh has?**

<details>
<summary>What you see</summary>

- Before the line the trees have branches and leaves, and you see the ground through them.
  Behind it each tree is a ball. (**Show levels**, under **Scene**, **Objects**, paints the
  meshes. The balls keep their color, so they are pictures.)
- The picture lacks the gaps, and its rim is round. The green is the same.

</details>

**Are the pictures bad?** We have taken a telescope, and looked at the same trees three times as
large. **What do you find in it, and what is still missing?**

![The same piece of the far wood, twice. Above as you see it, enlarged: behind the front trees every crown is a closed green ball. Below through a telescope: the same crowns have ragged rims with twigs and gaps, but their middles are soft and closed.](images/40-balls-in-a-telescope.jpg)

<details>
<summary>What we find</summary>

The rims have twigs again, and gaps between them. So these *are* in the pictures, and get lost
where one pixel has to show many texels. But the middle of the crowns is closed and soft even
here, like cotton. So there may be more than one culprit.

</details>

Page 1 has named three things that happen to a leaf on its way from the picture to your eye.
Each of them could have a hand in it:

1. The sampler makes one number out of many texels.
2. The shader mixes four pictures.
3. It cuts the mixture: at one half and above there is tree, and below there is none.

**Work it out:** 490 m away, in a window with 720 lines, a pixel is about five texels wide. Take
a little less, so that there is less to count: a piece of the crown that is 4 × 4 texels large.
In 11 of them there is a leaf, and through the other 5 you see the sky.

1. Which alpha does the sampler make out of the 16?
2. What does the cut make of this number? How much of the sky is left?
3. At the rim of the crown lies a piece with leaf in 5 of its texels, and sky in 11. What is
   left of its leaves?

<details>
<summary>Check your answers</summary>

1. 11/16 = 0.69. That is right: 69 % of this pixel is tree.
2. It lies above one half. So the whole pixel is tree, and all five gaps are closed.
3. 0.31 lies below. The twig is gone, and the crown has a smooth rim.

The cut does not take a little from everybody. What is mostly leaf becomes all leaf, and what
is mostly sky becomes all sky. And in a crown nearly everything is mostly leaf. (The scale for
each mip level, on page 1, keeps the *sum* right: as many pixels of tree as there should be.
But it cannot put them back in their places.)

</details>

So the third suspect is guilty. What about the second? **Work it out:** your eye is right in the
middle between four pictures. In each of them a quarter of the crown is gap, and every one has
its gaps where chance has put them. In how much of the crown do you look through all four?

<details>
<summary>Check your answer</summary>

(1/4)⁴ = 0.4 %. Everywhere else at least one of them has a leaf, so even before the cut there
is hardly a gap left. What the mixture has instead is a crown that is about three quarters
there, everywhere.

(This is the worst place. Closer to one of the pictures that one counts for most, and more of
its gaps are left.)

</details>

**And the first?** It only counts, and it counts nearly right. (What is wrong with "nearly"
comes in section 19.)

**Take one suspect away, and see what is left.** In `Impostor.frag.glsl`, in `main`, a single
line switches off the cut. It comes in place of the line that begins with `float antialiased =`:

```glsl
    float antialiased = coverage;   // for now (section 17)
```

Build, and look at the same wood. **Predict** first: gaps, or fog?

<details>
<summary>What you see</summary>

Fog. The hard rims are gone, and each ball has become a small cloud. You can see through it
a little, and equally much everywhere.

</details>

### One picture, and no cut

Why does the shader cut at all? Chapter 39 needed it, because with one sample a pixel is leaf
or it is not. But you have four samples. A pixel can be a quarter tree, or a half. The alpha
says how much, and alpha to coverage turns it into samples. (Chapter 18 said that the alpha as
it is will not do. There the leaf was near, one texel was many pixels wide, and its rim would
have been a broad band of fog. Here one pixel is many texels wide, and the alpha is their mean.)

In place of the mixture take one picture only: the one that was taken from nearest to your
eye. (Page 1 had a reason to mix four. We come back to it in section 19.)

The old way stays in the program, so that you can compare. A constant decides. It goes to
file scope, below the last `#include`:

```glsl

layout(constant_id = 1) const bool GAPS    = true;   // section 17: gaps in far crowns; off, four pictures are mixed and cut, as in section 1
```

(It is a specialization constant, as in [Chapter 39](39-Plants.md#3-cutting-them-out). Nobody sets it yet, so it is `true`.)

**Write it.** In `main`, `fraction` says how far your eye has come from one picture to the
next, from 0 to 1, across in `x` and up in `y`. `column` and `row` are the numbers of the
first picture. Which of the four is the nearest?

<details>
<summary>The new way, and the old one below it</summary>

In `main`, in place of all lines from the first one with `viewSample(` to the one that ends with
`maskCoverage < 0.5) { discard; }`:

```glsl
    const bool parts = (draw.flags & FLAT_COVERAGE) != 0u;   // a tree may cover a part of a pixel
    float antialiased = 1.0;
    if (GAPS)
    {
        // Section 17: the nearest of the four pictures, and no cut. The alpha is the share of the pixel.
        column += fraction.x > 0.5 ? 1u : 0u;
        row += fraction.y > 0.5 ? 1u : 0u;
        viewSample(column, row, kind, point, eyeDirection, 1.0, albedo, normal, surface, coverage, maskCoverage, coarseCoverage);
        if (coverage <= PF_IMPOSTOR_MIN_COVERAGE) { discard; }
        antialiased = coverage;
    }
    else
    {
        viewSample(column, row, kind, point, eyeDirection, (1.0 - fraction.x) * (1.0 - fraction.y), albedo, normal, surface, coverage, maskCoverage, coarseCoverage);
        viewSample(column + 1u, row, kind, point, eyeDirection, fraction.x * (1.0 - fraction.y), albedo, normal, surface, coverage, maskCoverage, coarseCoverage);
        viewSample(column, row + 1u, kind, point, eyeDirection, (1.0 - fraction.x) * fraction.y, albedo, normal, surface, coverage, maskCoverage, coarseCoverage);
        viewSample(column + 1u, row + 1u, kind, point, eyeDirection, fraction.x * fraction.y, albedo, normal, surface, coverage, maskCoverage, coarseCoverage);
        float coverageWidth = fwidth(maskCoverage);
        if (coverage <= PF_IMPOSTOR_MIN_COVERAGE) { discard; }
        // Tiny views retain their filtered area through MSAA sample coverage. A one-sample
        // binary mask cannot represent fractional area and remains a diagnostic limitation.
        antialiased = filteredCoverage(coverage, maskCoverage, 0.5, coverageWidth, coarseCoverage / coverage);
        if (parts ? antialiased <= 0.0 : maskCoverage < 0.5) { discard; }
        if (!parts) { antialiased = 1.0; }
    }
```

and further down, in place of the line that begins with `outColor =`:

```glsl
    outColor = vec4(color, antialiased);
```

The third line of the file says what it does, and that has changed:

```glsl
/// @brief Relight and depth-reconstruct captured plant views: the nearest one, or four neighbors mixed
```

</details>

### Checkpoint 22: a wood behind the line

Build, and look for the line once more.

<details>
<summary>What you see</summary>

You have to search for it. The trees behind it have gaps now, and twigs at their rims.

Something else is new, and not good. Far behind the line, where many trees stand behind one
another, the wood has become thin and pale. That is the next section. (On some graphics cards,
ours among them, the crowns also have a fine checkered pattern now. It belongs there, too.)

How much of the middle of a crown is gap? A script of ours has counted it, for trees 525 m
away in a window with 1,080 lines:

| | In the picture itself | Mixed and cut, halfway between two pictures | One picture, no cut |
| --- | --- | --- | --- |
| Oak | 12 % | 6 % | 13 % |
| Pine | 40 % | 28 % | 40 % |
| Birch | 26 % | 10 % | 27 % |
| Beech | 6 % | 0 % | 6 % |
| Scots pine | 21 % | 4 % | 23 % |

Of a beech's gaps not one was left. (At **Pine coast** all trees are oaks, as long as **More
kinds of trees** in **Plants** is empty.)

</details>

---

## 18. Whose samples?

Choose **Mountain wood** in the list **Viewpoint**, under **Scene**, **Objects**. On the far slopes
many crowns stand behind one another. To compare, make the constant `GAPS` `false` for once: then
these slopes are dark. With `true` they are pale, and the ground shines through. **Why?**

**Work it out:** a pixel has four samples. Two trees stand behind each other in it, and each of
them covers half of it. How much of the ground behind them do you see?

<details>
<summary>Check your answer</summary>

A quarter, if the second tree covers half of what the first has left free. That is what
happens in a real wood. If the first covers a part *a* of the pixel and the second a part *b*,
they leave free (1 − *a*)(1 − *b*) together, and so they cover 1 − (1 − *a*)(1 − *b*).

But alpha to coverage knows nothing of a second tree. To the same alpha it gives the same two
samples, every time. The second tree lies exactly behind the first, and you see half of the
ground. (Which samples it gives is up to the graphics card. Page 1 has this under "What is
still not right".)

![A pixel with four samples, twice. On the left two trees take the same two samples, and two are left for the ground behind them. On the right each tree has begun at another sample. Together they cover three, and one is left.](images/whose-samples.svg)

</details>

**And ten trees behind each other?**

<details>
<summary>Check your answer</summary>

Still half. A wood that is a kilometer deep would be as thin as a single tree.

</details>

So every tree needs samples of its own. The graphics card does not give them, but a shader can
say itself which ones it covers. `gl_SampleMask` is an array of whole numbers, and in the
first one each sample of the pixel has a bit. What you write there comes together with alpha
to coverage: a sample counts if both allow it. With an alpha of 1 the mask alone decides.

<a id="ch40-whose-samples"></a>

### Attempt CH40-whose-samples: a mask for each tree

A test will ask your function, too. So it goes into a file for both languages,
`Shaders/Horizon/CrownGaps.h`:

```c
///========================================================
/// @author Gary Yang
/// @brief  The gaps in the crowns of far trees (Chapter 40, page 4): one text for GLSL and C++
/// @copyright (C) Gary 2026
///========================================================
#ifndef PF_CROWN_GAPS_H
#define PF_CROWN_GAPS_H

#include "FilteredCoverage.h"
#include "ImpostorTypes.h"

#ifdef __cplusplus
    #include <algorithm>
    #include <cmath>
    #include <cstdint>
    namespace pf::demos::horizon {
    using uint = std::uint32_t;
    using std::clamp;
    using std::log2;
    using std::max;
    #define PF_GAPS_FUNCTION inline
#else
    #define PF_GAPS_FUNCTION
#endif

/* Your function goes here. */

#undef PF_GAPS_FUNCTION
#ifdef __cplusplus
    }
#endif

#endif
```

(`ImpostorTypes.h`, `clamp`, `log2` and `max` wait for section 19.) In the middle of it write
this:

```c
PF_GAPS_FUNCTION uint crownSamples(float share, uint samples, uint treeX, uint treeZ);
```

- `share` says how much of the pixel is tree, from 0 to 1. `samples` is 2, 4 or 8.
- `treeX` and `treeZ` are the place where the tree stands, as bits.
- You give back one bit for each sample that the tree covers, beginning with the lowest.
- A share of 0.3 is 1.2 of four samples. One tree can only cover one or two. But over many
  trees it has to come out right.

Most of it is there already. The near leaves of Chapter 39 have a mask, too. In
`FilteredCoverage.h`, which this file includes, stands `filteredStratifiedMaskWord`. **Read it
first.** What are `rotation` and `phase` for? Both come out of its last number, the seed. What
makes up this seed for a near leaf (`pixelSeed` in `LeafFragment.glsl`), **and why would it be of
no use to you?**

**Acceptance:** on paper first. Four trees cover half of a pixel each, and they begin at the
samples 0, 1, 2 and 3. Which bits does each of them give back? Now a tree that begins at 0
stands in front, and behind it a tree that may begin at any of the four. How many samples do
the two cover together, in each of the four cases and on average? After that, the test below.

**Transfer:** put the number of the frame into the seed as well. What do you see then? And
what would you need so that it became better, and not worse?

<details>
<summary>Hint 1: round in a circle</summary>

Think of the four samples as places at a round table. A tree with a share of one half takes
two places that are next to each other. All it has to choose is where it begins.

</details>

<details>
<summary>Hint 2: what is left over</summary>

0.2 of a sample cannot be covered. But two trees out of ten can cover a whole one more. So
each tree throws dice once.

</details>

<details>
<summary>Hint 3: what stays the same for a tree</summary>

Two trees in one pixel have the same pixel. What do they not have in common? And what of it
is still the same in the next frame? `filteredCoverageSeed` makes one number out of five. Two
of them are for just that, and the others may be 0.

</details>

<details>
<summary>Worked solution: <code>crownSamples</code></summary>

In place of the line in the middle:

```c
/* Section 18: which of a pixel's samples a far tree covers, one bit for each, if `share` of the pixel is tree. The tree's place
   says where it begins to count, and whether a part of a sample becomes a whole one. So it keeps its samples from one frame to
   the next, and the tree behind it takes others. */
PF_GAPS_FUNCTION uint crownSamples(float share, uint samples, uint treeX, uint treeZ)
{
    return filteredStratifiedMaskWord(share, samples, 0u, filteredCoverageSeed(0u, treeX, treeZ, 0u, 0u));
}
```

`rotation` moves the place where the tree begins, and `phase` are the dice for what is left
over. (The 0 in the middle is the number of the word. One word has room for 32 samples.) A near
leaf makes its seed out of the pixel, because the edges of two leaves beside each other have
to fit together. All trees in one pixel would get the same number then, and the same samples.

On paper: 0011, 0110, 1100 and 1001. Together with the tree in front that makes 2, 3, 4 and 3
samples. The average is 3 of 4, so three quarters, as it should be.

(For leaves that are far away the same file has a second function, `filteredSampleMaskWord`. It
throws dice for each sample by itself. Many small leaves share a pixel there, and it comes out
right. A far tree is often alone in its pixel. With a share of 0.3 it would be gone in every
fourth case, and in others it would cover three samples.)

**The transfer.** Each tree takes other samples in each frame, and the wood flickers. But if you
took the average over many frames, you would see a hundred samples in place of four. This is
what *temporal anti-aliasing* does. It needs to know where each pixel was in the frame
before, and this program does not write that down yet.

</details>

### The test

It has a stage for each of the sections 18 and 19. Fetch it. (If git does not find the file, your
`reference-main` is older than this page. Bring it up to date first.)

```powershell
git restore --source reference-main -- Tests/TutorialHarness/CrownGapTests.cpp
```

It comes at its last stage. Near its top, change this line:

```cpp
#define PF_TEST_STAGE 1   // raised in sections 18 and 19 of Chapter 40
```

Its project goes into `premake5.lua`, below `TutorialLeafLightTests`:

```lua
    project "TutorialCrownGapTests"   -- Chapter 40, page 4: gaps in far crowns, on the CPU, one stage per section
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/CrownGapTests.cpp" }
```

This builds and runs it. You will need it again:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Release /p:Platform=x64 /t:TutorialCrownGapTests
if ($LASTEXITCODE -ne 0) { throw 'The test build failed.' }
& .\Build\Artifacts\Release\TutorialCrownGapTests\TutorialCrownGapTests.exe
```

```text
PASS: gaps in far crowns, stage 1 (25 checks)
```

### The mask gets into the shader

In `Impostor.frag.glsl`, below the `#include` with `LeafLight.h`:

```glsl
#include "CrownGaps.h"   // Chapter 40 section 18
```

A shader cannot ask how many samples a pixel has. You have to tell it, once, when the pipeline
is made. So it needs one more constant, above `GAPS`:

```glsl
layout(constant_id = 0) const uint SAMPLES = 1u;     // Chapter 40 section 18: how many each pixel has
```

In `Impostors.cpp`, in `CreatePass`, above the line that begins with `m_pipeline =`:

```cpp
    // Chapter 40 section 18: a shader cannot ask how many samples a pixel has, so it is told.
    const uint32_t samples = static_cast<uint32_t>(formats.samples);
    const VkSpecializationMapEntry entry{ .constantID = 0, .offset = 0, .size = sizeof(samples) };
    const VkSpecializationInfo specialization{ .mapEntryCount = 1, .pMapEntries = &entry, .dataSize = sizeof(samples), .pData = &samples };
```

and in the list of this pipeline, below `.depthCompare`:

```cpp
        .fragmentSpecialization = &specialization,
```

Now `main` in the shader. A variable for the mask comes below `float antialiased = 1.0;`. At
first all bits are set, so the old way loses nothing:

```glsl
    uint samples = 0xffffffffu;   // section 18: a bit for each of the pixel's samples, 1 if the tree covers it
```

In the block of `GAPS`, in place of its last two lines:

```glsl
        // Section 18: each tree has samples of its own.
        uint treeX = floatBitsToUint(plantBase.x), treeZ = floatBitsToUint(plantBase.y);
        samples = crownSamples(coverage, SAMPLES, treeX, treeZ);
        if (samples == 0u) { discard; }
```

And at the end of `main`, below `outColor`:

```glsl
    gl_SampleMask[0] = int(samples);
```

### Checkpoint 23: a deep wood

Build, and look from **Mountain wood** and from **Pine coast**, far behind the line.

The test can take away what your function does. Set `GAPS_TEST_CONTROL` in it to 1, and all
trees stand in one and the same place. Build it, and start it again. **Which checks fail?** Set
it back to 0.

<details>
<summary>What you see</summary>

The far slopes are as dark as they were with the balls, although every single tree has its gaps.

(If your card made the checkered pattern: it is gone, too. That was its own way with a part of a
sample. Ours gives it to one pixel, and not to the one beside it.)

With the control all trees take the same samples, as they did in section 17. Then two trees
cover no more together than the larger one alone, and the test says so four times. And eight
times it says that a share does not come out right over many trees. For now they all throw the
same dice, and 1.6 samples are always one, or always two.

</details>

---

## 19. One picture, and then the next

Four pictures were mixed for a reason. Start the program once with a flight, and watch the
trees below you:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-route aerial-orbit --sky sun --msaa 4
```

**What do they do?**

<details>
<summary>What you see</summary>

They twitch. In one round your eye passes eight pictures of each tree, and halfway between two
of them it goes over to the next, all at once. The trees are turned differently, so in every
moment some of them jump.

</details>

Mixing makes fog, and jumping makes a wood that twitches. **Is there a third way?** Think of
what you did with the 0.2 of a sample.

<details>
<summary>Check your answer</summary>

Dice. Halfway between two pictures, half of the pixels look at the first and half of them at
the next. A little farther on it is three quarters. So each pixel shows one sharp picture,
and the tree changes little by little.

</details>

You do not need the dice all the way. Far from the middle the nearer picture is simply
better. So let them decide only in a quarter of the way, around the middle.

**Two questions before you write it:**

1. The dice must not belong to a pixel of the *window*. Why not? What do they have to belong
   to instead?
2. The sampler finds its mip level by looking at the pixel beside it: how far apart do the
   two read? (Chapter 38 met this, too.) What does it find where one of the two looks at the
   first picture and the other one at the next?

<details>
<summary>Check your answers</summary>

1. The tree moves in the window when you fly, and the dice would stay. Then the tree would
   move behind them as behind a dirty pane. They have to come along with the tree: one throw for
   each texel of its square.
2. The same leaf lies at another place in the next picture. So the two read far apart, and
   the sampler thinks that the tree is tiny. It takes a mip level that is much too small.
   Where the dice fall, the tree is blurred.

So the shader has to find the level itself, once for all of the tree. The pixel beside it may
say where in the square it lies, but not which picture it reads.

</details>

**How wide is a pixel, in texels?** The square knows it. It is one picture wide, so 128
texels. If you know where in the square a pixel lies, you know how far it is to the next one.
The vertex shader can hand that on. In `Impostor.vert.glsl`, below the last `out`:

```glsl
layout(location = 5) out vec2 square;             // Chapter 40 section 19: where in the square, from -0.5 to 0.5
```

and in its `main`, above `gl_Position`:

```glsl
    square = corner;
```

In `CrownGaps.h`, below `crownSamples`, come two small functions. The first one lets the dice decide:

```c
/* Section 19: between two of its pictures, does a pixel look at the next one? `way` says how far the eye has come from the first
   to the next, from 0 to 1. Only near the middle dice decide, from 0 to 1, so that a tree does not change all at once. */
PF_GAPS_FUNCTION bool nextPicture(float way, float dice)
{
    return way > 0.375f + 0.25f * dice;
}
```

**Write the second one,** below it:

```c
PF_GAPS_FUNCTION float crownLevel(float pixel);
```

- `pixel` is how wide a pixel is there, as a part of the square. A square that is 32 pixels wide
  gives you 1/32. The picture on it has `PF_IMPOSTOR_TILE` texels, 128.
- You give back the mip level in which one texel is as wide as this pixel. Then take half a
  level away, so that it becomes a little sharper. (Why, you will see at the checkpoint.)
- The levels go from 0 to 7, and there may be parts of them: 1.5 lies between 1 and 2.

<details>
<summary><code>crownLevel</code></summary>

```c
/* Section 19: the mip level for all of a tree. `pixel` is how wide a pixel is there, as a part of the square. Half a level
   sharper than a sampler would take it. */
PF_GAPS_FUNCTION float crownLevel(float pixel)
{
    float texels = max(pixel * float(PF_IMPOSTOR_TILE), 1.0f);
    return clamp(log2(texels) - 0.5f, 0.0f, float(PF_IMPOSTOR_MIPS - 1u));
}
```

Each level halves the number of texels. So it is the logarithm to the base 2. For 1/32 that is
log₂ 4 = 2, and half a level less is 1.5.

</details>

In `Impostor.frag.glsl` the place in the square comes in, below `treeSunlit`:

```glsl
layout(location = 5) in vec2 square;   // Chapter 40 section 19: where in the square, from -0.5 to 0.5
```

Above `viewSample` goes the function that reads the pictures from now on:

```glsl
// Chapter 40 section 19: one mip level for all of a tree, because the pixel beside this one may look at another picture.
float treeLevel = 0.0;
vec4 readPicture(sampler2DArray pictures, vec3 at)
{
    return GAPS ? textureLod(pictures, at, treeLevel) : texture(pictures, at);
}
```

In `viewSample`, three lines read a picture. They ask this function now. The first one is in
the loop:

```glsl
        float depth = (readPicture(normalsDepth, vec3(uv, layer)).a - 0.5) * diameter;
```

```glsl
    vec4 color = readPicture(colors, vec3(uv, layer));
    vec3 bakedNormal = readPicture(normalsDepth, vec3(uv, layer)).xyz * 2.0 - 1.0;
```

And in `main`, the block of `GAPS` becomes this:

```glsl
    if (GAPS)
    {
        treeLevel = crownLevel(max(length(dFdx(square)), length(dFdy(square))));   // section 19
        // Section 19: the nearest of the four pictures. Near the middle between two, dice decide. They belong to a texel of the
        // square and not to a pixel of the window, so they come along when the tree moves.
        uvec2 texel = uvec2(max(square + 0.5, 0.0) * float(PF_IMPOSTOR_TILE >> uint(treeLevel)));
        uint treeX = floatBitsToUint(plantBase.x), treeZ = floatBitsToUint(plantBase.y);
        uint dice = filteredCoverageSeed(1u, treeX, treeZ, texel.x, texel.y);
        column += nextPicture(fraction.x, randomFloat(dice)) ? 1u : 0u;
        row += nextPicture(fraction.y, randomFloat(dice)) ? 1u : 0u;
        viewSample(column, row, kind, point, eyeDirection, 1.0, albedo, normal, surface, coverage, maskCoverage, coarseCoverage);
        // Section 18: each tree has samples of its own.
        samples = crownSamples(coverage, SAMPLES, treeX, treeZ);
        if (samples == 0u) { discard; }
    }
```

`dFdx(square)` is the step from this pixel to the one beside it (page 3 has used it for the
plane of a leaf). The texels are those of the level that is read, so the farther away a tree
is, the larger are the pieces for which the dice are thrown.

### Checkpoint 24: how sharp?

In the test, raise the stage:

```cpp
#define PF_TEST_STAGE 2   // raised in sections 18 and 19 of Chapter 40
```

It has to say `PASS: gaps in far crowns, stage 2 (35 checks)`. Then build the program, and fly
the round once more. **Do the trees still jump?**

Then go to **Pine coast** and look at the line. In `crownLevel` write 0 in place of the 0.5,
and then 2, and build each time. **Which of the three looks most like the meshes beside it? And
what goes wrong with 2 when you fly?** Then put the 0.5 back.

<details>
<summary>What you see</summary>

They do not jump. Each tree changes on the way, piece by piece, and you hardly see it.

With 0 the pictures are softer than the meshes. A sampler takes the level at which a texel is
about as wide as a pixel. But it also mixes the four texels around the place, and so each
pixel sees more than its own piece of the tree. Half a level sharper brings that back. In our
count the difference to the picture itself is smallest there.

With 2 a pixel sees only a few of the texels that lie in it. A step to the side, and it sees
others. The wood glitters while you fly.

</details>

---

## 20. The box, on and off

### With one sample

Until now you have started the program with `--msaa 4`. Start it without, at **Pine coast**.
**What is wrong with the far trees now?**

<details>
<summary>What you see</summary>

They have hard rims and no gaps again. And they differ: one is thicker than before, its neighbor
is thinner, and here and there one is nearly gone. With one sample `crownSamples` can only say
yes or no, and `phase` decides where a tree draws the line. One tree says yes from a share of
0.1 on, and grows thick. Another one says no up to 0.9, and only its thickest twigs are left.

</details>

**You have one sample, and a share of 0.7. What can a pixel do so that the gaps still come out
right?**

<details>
<summary>Check your answer</summary>

Dice once more. Seven of ten pixels are tree, and three are sky. But now each texel has to
throw for itself, and not each tree. And as in section 19 the dice lie on the tree, so the
gaps stay where they are when you fly.

</details>

Two lines in the block of `GAPS` change, the comment with section 18 and the one below it:

```glsl
        // Section 18: each tree has samples of its own. Section 20: where a pixel is all or nothing, dice say for each texel: leaf or sky.
        samples = parts ? crownSamples(coverage, SAMPLES, treeX, treeZ) : randomFloat(dice) < coverage ? 0xffffffffu : 0u;
```

`parts` is false with one sample, and also if somebody unticks **Alpha to coverage**.

### And the pines before the line?

Build, and go to **Mountain wood**, still with one sample. The far trees have their gaps again.
Look at the pines *before* the line now. **What do they lack? And who has taken it from them?**

<details>
<summary>What you see</summary>

Their needles. For the last 200 or 300 m before the line they are bare trunks. (The oaks keep more
of theirs, because their cards are larger.)

And you know who it was. `LeafFragment.glsl` cuts at one half, as page 1 cut the pictures. A
whole card, with a bunch of needles on it, is as small as a pixel there. Less than a quarter of
its picture is needle. The sampler makes one number out of that, and the cut makes nothing out
of the number. (Chapter 39, [section 6](PlantsLeavesAtADistance.md#6-leaves-that-thin-out), saw it at its last wall: either
the whole card passes, or nothing. With four samples the program has a remedy. With one it had
none.)

</details>

Dice, once more. But a far tree is one square with many texels, and a card of needles is as small
as a pixel. **For what do you throw this time? And from which distance on?**

<details>
<summary>The lines, and why</summary>

One throw for each card. If a fifth of the picture is needle, then a fifth of the bunches is
there, and the others are not. A card keeps its throw while you fly, so the dice add no glitter of
their own. (A little is there with one sample in any case: whatever is as small as a pixel comes
and goes when you move.)

Near you this would be wrong: whole branches would be missing. So the dice take over only where a
card is two pixels wide or less. There the sampler reads the last two mip levels, and
`FilteredCoverage.h` has a function that knows them, `filteredAreaWeight`. It gives 0 as long as a
card is four pixels wide or more. From there to two pixels it climbs to 1. (If your window has
1,080 lines, that is from about 120 to 250 m for a pine.) In `LeafFragment.glsl`, below the line
`coverage = step(cutoff, alpha);`:

```glsl
            // Chapter 40 section 20: a card as small as a pixel, and a pixel that is all or nothing. One throw for the card: leaf or gap.
            const uint seed = filteredCoverageSeed(coverageVertex, floatBitsToUint(plantBase.x), floatBitsToUint(plantBase.y), 0u, 0u);
            const float tiny = (draw.flags & FLAT_MIP_FIX) != 0u ? filteredAreaWeight(level, textureQueryLevels(baseColorTexture)) : 0.0;
            if ((draw.flags & FLAT_DECORRELATE) != 0u && useDecorrelatedCoverage(tiny, seed)) { coverage = float(filteredSampleMaskWord(rawAlpha, 1u, 0u, seed)); }
```

The seed is made of the number of the card's first corner, `coverageVertex`, at which both of its
triangles begin, and of the place of its tree. The last line asks two things.
`useDecorrelatedCoverage`: does this card throw already? While `tiny` climbs from 0 to 1, more and
more of them do. And `filteredSampleMaskWord`: leaf or gap, for one sample? Its chance is
`rawAlpha`, the share of needle in the picture. (`alpha` is the same after **Mip fix** has scaled it
for the cut. And each of the two functions mixes a number of its own into the seed. So they do not
throw the same.)

So that you can compare, the box **Decorrelate coarse samples** has to work with one sample, too.
It was gray there, and also without **Alpha to coverage**. In both cases a pixel is all or
nothing, and in both your lines run. Only without **Mip fix** they do nothing. In
`HorizonDemo.cpp`, in `DrawPlantControls`, the box has an `ImGui::BeginDisabled(` of its own right
above it, two lines long. In its place:

```cpp
    ImGui::BeginDisabled(!m_plantSettings.mipFix);
```

</details>

Build once more, and look. **Where is the line now?**

<details>
<summary>What you see</summary>

You have to search for it. The pines in front of it have needles, about as many as with four
samples. This is **Pines**, without your lines and with them:

![A valley with pines, twice, with one sample for each pixel. Above, without the dice: the pines close by are green, those in the middle are bare reddish trunks, and the wood far behind them is green again. Below, with the dice: all of them have needles.](images/40-pines-and-needles.jpg)

</details>

### One shader, two pipelines

Now a box for the far trees. `GAPS` could become a bit in `draw.flags`, and the shader would ask it
in every pixel. **What would that cost, although each pixel goes only one of the two ways?** ([Chapter 38's
section 18](GroundMaterialsWithoutRows.md#18-one-race) has the answer.)

<details>
<summary>Check your answer</summary>

Room for numbers. The old way holds four pictures at once and needs many registers. A pixel
gets as many as the fullest place of the *whole* shader needs, whether it comes past it or
not. The more it gets, the fewer pixels the graphics card works on at the same time.

</details>

A constant is set when the pipeline is made. The compiler of the driver then throws away
whatever can never happen, and each pipeline gets only what it needs. In `Impostors.h`, below
`m_pipeline`:

```cpp
    VkPipeline m_gapsPipeline = VK_NULL_HANDLE;   // Chapter 40 section 20: the same with "Gaps in far crowns"
```

and below `m_moreKinds`:

```cpp
    bool m_gaps = false;        // section 20: the same for "Gaps in far crowns"
```

`Impostors::Update` gets one more parameter at its end. In `Impostors.h`, in place of the line
that ends with `bool glow = false);`:

```cpp
                                bool enabled, bool skyOn, bool coverage, bool moreKinds = false, bool glow = false, bool gaps = false);
```

and in `Impostors.cpp`, in place of its head's last line and the brace below it:

```cpp
                                        bool enabled, bool skyOn, bool coverage, bool moreKinds, bool glow, bool gaps)
{
    m_gaps = gaps;
```

In `CreatePass`, everything from the comment with section 18 to the end of the function becomes
this:

```cpp
    // Chapter 40 section 20: one shader and two pipelines. The first mixes and cuts four pictures, the second keeps the gaps in the
    // crowns. Section 18: a shader cannot ask how many samples a pixel has, so it is told.
    struct Constants
    {
        uint32_t samples;
        VkBool32 gaps;
    };
    const std::array<VkSpecializationMapEntry, 2> entries{ {
        { .constantID = 0, .offset = offsetof(Constants, samples), .size = sizeof(uint32_t) },
        { .constantID = 1, .offset = offsetof(Constants, gaps), .size = sizeof(VkBool32) },
    } };
    for (VkPipeline* pipeline : { &m_pipeline, &m_gapsPipeline })
    {
        const Constants constants{ static_cast<uint32_t>(formats.samples), pipeline == &m_gapsPipeline ? VK_TRUE : VK_FALSE };
        const VkSpecializationInfo specialization{
            .mapEntryCount = static_cast<uint32_t>(entries.size()),
            .pMapEntries = entries.data(),
            .dataSize = sizeof(constants),
            .pData = &constants,
        };
        *pipeline = createGraphicsPipeline(m_context.device, m_cache, {
            .vertexShader = "Horizon/Impostor.vert.spv",
            .fragmentShader = "Horizon/Impostor.frag.spv",
            .vertexBindings = std::span(&instanceBinding, 1),
            .vertexAttributes = attributes,
            .colorFormats = colors,
            .depthFormat = formats.depth,
            .depthTest = true,
            .depthWrite = true,
            .depthCompare = VK_COMPARE_OP_GREATER,
            .fragmentSpecialization = &specialization,
            .layout = m_layout,
            .samples = formats.samples,
            .alphaToCoverage = formats.samples != VK_SAMPLE_COUNT_1_BIT,
        });
        if (*pipeline == VK_NULL_HANDLE) { return InitializationResult::failure("Creating the impostor graphics pipelines failed."); }
    }
    return InitializationResult::success();
}
```

`Draw` takes one of the two:

```cpp
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_gaps ? m_gapsPipeline : m_pipeline);
```

and `Shutdown` lets go of both. Below each of the two lines with `m_pipeline`:

```cpp
    vkDestroyPipeline(m_context.device, m_gapsPipeline, nullptr);
```

```cpp
    m_gapsPipeline = VK_NULL_HANDLE;
```

In `HorizonDemo.h`, below `glow` in `PlantSettings`:

```cpp
    bool         crownGaps       = true;    // Chapter 40 section 20: gaps in far crowns; off, the pictures are mixed and cut
```

In `HorizonDemo.cpp`, `Record` hands it on, in place of the line that begins with
`farForest, skyOn`:

```cpp
            farForest, skyOn, m_plantSettings.alphaToCoverage, m_plantSettings.moreKinds, m_plantSettings.glow,
            m_plantSettings.crownGaps); !result)
```

and in `DrawPlantControls`, below **Light through leaves**:

```cpp
    pf::debug_panels::checkbox("Gaps in far crowns", &m_plantSettings.crownGaps);   // Chapter 40 section 20
```

### Checkpoint 25: what it costs

**Predict:** will the far forest take more time with **Gaps in far crowns**, or less? And the pines
before the line, now that they have needles?

- [ ] At **Pine coast** and at **Mountain wood**, with one sample and with four: untick **Gaps in
      far crowns** in **Plants**, and tick it again. Compare the far trees with the meshes
      before them.
- [ ] With four samples, at **Pine coast**, read **Far forest** in **Stats**, with **Gaps in far
      crowns** and without. Do the same at **Mountain wood** and at **Far forest**.
- [ ] With one sample, at **Pines**, read **Objects**, with **Decorrelate coarse samples** and
      without.

(The finished program has a flag for each of the two boxes, `--crown-gaps` and
`--leaf-decorrelation`.)

<details>
<summary>What we measured</summary>

The far forest takes less, and by nearly half. A pixel reads one picture now and not four, and
nothing was put in their place but a few sums. On our RTX 4060 Laptop (Release, 1920 x 1080),
**Far forest** takes:

| | without the gaps | with them |
| --- | --- | --- |
| **Pine coast**, four samples | 2.69 ms | 1.40 ms |
| **Mountain wood**, four samples | 2.13 ms | 1.10 ms |
| **Far forest**, four samples | 1.03 ms | 0.54 ms |
| **Pine coast**, one sample | 1.56 ms | 0.95 ms |

![The same piece of the wood by the sea, twice. Above, without Gaps in far crowns: the trees in front have branches and gaps, and right behind them begin rows of closed green balls. Below, with it: the trees behind have ragged crowns with gaps, too, and the line between them is gone.](images/40-balls-and-crowns.jpg)

And the pines take hardly more. With one sample, **Objects** goes from 0.96 to 0.99 ms at **Pines**,
and from 0.63 to 0.64 ms at **Mountain wood**. The cards were always drawn, and the shader read the
picture in each of their pixels. It only threw all of them away afterwards.

</details>

## If something goes wrong

| What you see | Why |
| --- | --- |
| Nothing has changed behind the line | The shaders beside the program are old: you have built Debug and started Release. Or, in section 20, `Record` does not hand on `crownGaps`: then `gaps` is `false`, and nobody complains |
| Some far trees are thick balls, and others are nearly gone | You have one sample, and `crownSamples` decides for a whole tree (section 20) |
| All far trees have the same checkered pattern | The alpha still goes out. With a mask, `antialiased` has to stay 1 |
| All far trees are thin as smoke | `SAMPLES` is still 1, because the pipeline does not get `specialization`. So a tree takes one sample at most |
| Some trees are blurred for a moment while you fly round them | `texture` in place of `readPicture` in one of the three lines (section 19) |
| The crowns glitter while you fly | The dice belong to `gl_FragCoord`, and not to the texel. Or the 2 is still in `crownLevel` |
| `error C3861: 'nextPicture': identifier not found` in `CrownGapTests.cpp` | The stage of the test is higher than what you have written |

## Exit check

- [ ] **The test** ends with `PASS` at stage 2. With `GAPS_TEST_CONTROL` at 1 it says
      `12 of 35 checks failed, stage 2.` Set it back to 0.
- [ ] **No jump.** `--horizon-route aerial-orbit` flies round a wood, once in 24 seconds. No tree
      jumps.
- [ ] **No line.** At **Pine coast**, at **Pines** and at **Mountain wood** you have to search for
      the place where meshes become pictures, with one sample and with four. Tick **More kinds of
      trees**, and look again.
- [ ] **Off is off.** Set `crownGaps` to `false` in `PlantSettings`, build, and take the picture
      from "Before you start" once more, as `off.bmp`. `Get-FileHash balls.bmp, off.bmp` gives the
      same hash twice. Set it back to `true`.
- [ ] In the Debug build the validation layer stays silent, with `--msaa 1` and with
      `--msaa 4`, when you tick the boxes, when you resize the window, and when you choose
      another demo and come back.

---

## Where to go from here

- **The balls of Chapter 39.** Untick **Far forest**, and they are back: LOD2, the coarsest
  mesh, *is* a ball on a stick. It still throws the shadows of far trees. Three smaller balls
  in place of one would already look more like a crown.
- **One leaf deep.** A picture knows the first leaf on each ray. Two pictures, one of the
  front half of the crown and one of its back half, would show leaves through the gaps.
- **More samples for nothing.** With temporal anti-aliasing a tree could take other samples in
  each frame (section 18). It needs motion vectors, and no chapter has them yet.

## Sources

- [Enderton, Sintorn, Shirley, Luebke: *Stochastic Transparency*](https://www.cse.chalmers.se/~d00sint/StochasticTransparency_I3D2010.pdf) (2010). Whoever is a part of a
  pixel gets some of its samples by lot, and on average it comes out right, in any order.
- [Wyman, McGuire: *Hashed Alpha Testing*](https://research.nvidia.com/labs/rtr/publication/wyman2017hashed) (2017). Dice that lie on the thing and not on the
  window. Section 20 does this for one sample.
- [Golus: *Anti-aliased Alpha Test: The Esoteric Alpha To Coverage*](https://bgolus.medium.com/anti-aliased-alpha-test-the-esoteric-alpha-to-coverage-8b177335ae4f) (2017). What a graphics card makes
  of an alpha, and why only one layer of it shows.

Next: [41 - Grass on the Island](41-Grass-On-The-Island.md).
