# 42 — One Wind

> **The finished program.** You work in it on this page. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Goal:** one wind for the whole island. One object knows where it blows, how fast, and how
hard its gusts are. A blade of grass asks that object, and so does an oak. Then the wind
learns to turn. That is harder than it looks: the gusts must not jump when it does, and that
is only the first half.

*Ghost of Tsushima* works this way: a gust that flattens the grass in front of you reaches the tree
behind it a moment later. Bill Rockenbeck's
[GDC 2021 talk](https://www.gdcvault.com/play/1027350/Blowing-from-the-West-Simulating) describes it.

### Checkpoint route

| Checkpoint | What you do | What you find out |
| --- | --- | --- |
| 1, start of section 1 | Run the finished island and turn its wind | Who listens to it, and who does not |
| 2, end of section 1 | Take one line out, and type impossible winds | How the wind gets to each of them, and what it refuses |
| 3, start of section 2 | Turn the wind of the clouds | Something is wrong with that sky |
| 4, after the second attempt | Repair one line | `FAIL`, then `PASS` |
| 5, after the third attempt | Turn the wind across 180 degrees | What a plain subtraction makes of that |
| 6, end of section 2 | Ask the wind the way to the lighthouse | It shows you |

**Form:** typed problems over the assembled reference, with one prepared CPU pair. You work in your
`reference-main` checkout, and the finished program there has this chapter in it already. So you run
it first. Then you take a piece out or put an old fault back, repair it, and compare with the worked
solution and with the finished file. For the second problem there is a prepared copy with one wrong
line in it.

**The code on this page** stands in three places, and you do something different with each:

- *In the open* are a few short pieces. Read them. The question after them needs them.
- *In a worked solution* is what you have written yourself, as this chapter wrote it.
  Compare it with yours, and then with the same names in your checkout. There is more there
  by now, because Chapters 53 and 56 have added to it.
- *In the folds "All other lines"* is the rest of the change, file by file. That is only for looking
  something up. There is nothing to type in them.

**Before you start,** build the program and the one test that this chapter uses. In
PowerShell, at the root of the checkout:

```powershell
.\GenerateProjects.bat --tutorial-tests
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Release /p:Platform=x64 /t:SandboxGame,TutorialWorldWindTurnTests
```

"Build" on this page always means the second of these lines. Close the program before you do it.

**Read after:** [Chapter 41](41-Grass-On-The-Island.md). Chapter 43 does not need this chapter.

**ROADMAP:** step 21+ — the `Horizon` demo grows.

**Module:** `WorldWind` in `Source/PillowFort/VulkanGraphics/` (`pf::vulkan_graphics`), beside
`CloudSettings`. `FrameData` grows by two `vec4`s.

**Math:** an angle becomes a direction on the ground (section 1). How far apart the tips of
two arrows are, and the short way from one angle to another (section 2).

**Prerequisites:**

- [Chapter 27, section 2](27-Grass-Look.md#2-wind): gusts as a pattern that travels, and the direction
  (sin a, −cos a).
- [Chapter 26, section 3](26-Grass-GPU-Generation.md#3-the-generation-pass): the grass is made by a
  compute pass, which has a block of numbers of its own, `GrassParameters`.
- [Chapter 10, section 7](10-Cameras-And-Depth.md#7-the-per-frame-buffer): `FrameData`, written once in
  each frame, and [Chapter 9, section 9](09-Demo-Harness.md#9-what-runs-when): first `Update`, then
  `Record`.
- Chapter 28, [section 10](CloudsShape.md#10-wind) and
  [section 13](CloudsTheLightAndTheCost.md#13-time-slicing-and-the-running-average): the wind of the
  clouds, and the average over many frames that starts anew when one of their settings changes.
- Chapter 30, [section 5](RougherSeaMeasured.md#5-jonswap-a-spectrum-fitted-to-real-seas): the wind of
  the sea, measured ten metres above the water.
- PowerShell 7 for checkpoint 4, if you have it
  ([Working a prepared exercise](ReferenceSolutions.md#working-a-prepared-exercise)). There is a way
  without it, too.

<details>
<summary>Where the code goes: every file that this chapter changes</summary>

| File | What this chapter does there |
| --- | --- |
| `Source/PillowFort/VulkanGraphics/WorldWind.h`, `Source/PillowFort/VulkanGraphics/WorldWind.cpp` | New: the wind, its settings, its state and its controls. Section 2: how far it has carried the gusts, the turn, the pause, and `blowsTowardDegrees` |
| `Shaders/Include/SharedShaderTypes.h` | `FrameData` gets `windDirection` and `windGust` |
| `Source/PillowFort/VulkanGraphics/FrameData.h` | `applyWorldWind`, its last function |
| `Source/PillowFort/Demos/Grass/GrassField.h`, `Source/PillowFort/Demos/Grass/GrassField.cpp` | `GrassSettings` gives its wind away, `GrassFrame` gets one, `PackParameters` copies it |
| `Shaders/Grass/GrassGenerateKernel.glsl`, `Shaders/Grass/GrassTypes.h` | Section 2: the gusts take their place from `windDirection.zw` |
| `Source/PillowFort/Demos/Grass/GrassDemo.h`, `Source/PillowFort/Demos/Grass/GrassDemo.cpp` | The Grass demo's own wind, and its controls |
| `Source/PillowFort/Demos/Horizon/HorizonDemo.h`, `Source/PillowFort/Demos/Horizon/HorizonDemo.cpp` | Horizon's own wind, its controls, and who reads it. Section 2: **Guide toward** |
| `Source/PillowFort/Demos/Horizon/CoastalArea.h`, `Source/PillowFort/Demos/Horizon/CoastalArea.cpp` | The coast takes Horizon's wind. Its own copy goes |
| `Source/SandboxGame/Main.cpp` | `--wind-turn-at`, `--wind-turn-to` and `--wind-guide`, which turn the wind at a chosen frame |
| `Tests/TutorialHarness/RendererConvergenceTests.cpp` | Looks at the size of the frame block, and that a frame without a wind is calm |
| `Tests/TutorialHarness/WorldWindTests.cpp`, `Tests/TutorialHarness/WorldWindTurnTests.cpp`, `premake5.lua` | Two supplied tests that run without a window, and their projects |

</details>

---

## 1. Four winds in one frame

### Checkpoint 1: turn the wind

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view "Wind edge" --sky sun --clouds 1 --msaa 4
```

You stand in the grass, with oaks behind it, and the wind blows from left to right. A gust
is a line that runs over the meadow. It lays the grass down, and the oaks that it passes
lean as well. The clouds drift to the right and a little towards you. (High up, this program
lets the wind blow 25 degrees to the side.)

In the sidebar, under **Scene**, open **Wind** in Horizon's panel. **Blows toward** says
−90. Drag it to about 90. The wind turns by 30 degrees a second, so it takes six seconds.
Watch the grass, the oaks, their shadows and the sky.

Then choose **Coast** in the list **Viewpoint**, under **Objects**. The sea is on your right
now. Drag the wind back to −90, and to 90 once more. **One thing does not care. Which one,
and what looks wrong about it?**

<details>
<summary>Check your answer</summary>

The waves. They go on running up the beach, while the gusts in the grass beside them run out to the
sea.

Everything else has turned with the wind: the grass, the oaks and their shadows, and the
clouds, though with them it takes a while until you notice. The panel says the same, under
**Who reads it**. (Trees more than about 450 m away stand still in any wind. Chapter 56 says
why.)

</details>

This is what is left of a greater disorder. The grass, the clouds and the sea came to this
island from chapters of their own, and each of them brought its own wind along:

| Who | What it brought along | Since |
| --- | --- | --- |
| The grass | a direction, a speed, and five more numbers | Chapter 27, section 2 |
| The clouds | a direction and a speed | Chapter 28, section 10 |
| The sea | a direction and a speed | Chapter 29, section 7 |

And the fourth? When the work on the shore began (Chapter 43), two lines in a constructor
were to make the two agree. (They are gone from your checkout.)

```cpp
// CoastalArea::CoastalArea, before this chapter
    m_grassSettings.windAngle = DefaultSeaSettings().windAzimuth;
    m_grassSettings.windSpeed = DefaultSeaSettings().windSpeed;
```

**Work it out:** two things are wrong with these lines. For the first, ask how often a
constructor runs. For the second, look up what the sea's speed measures (Chapter 30, section
5), and what the grass did with its own.

<details>
<summary>Check your answers</summary>

It runs once. If someone changes the wind of the sea later, the grass never hears of it. So
the two do not share a wind. A fourth one has been made.

And the two speeds are different things. The sea's is the wind itself, ten metres above the
water. The grass's was the speed at which its gusts travel. All they have in common is the
unit.

This second one can be settled: from now on **the gusts travel as fast as the wind blows**.
Real gusts nearly do.

</details>

You need two words for what follows. A **reader** takes a wind and does something with it,
such as a shader that bends a blade. An **owner** keeps one: a struct with a direction in
it, or code that copies one. You can have as many readers as you like. But with each
further owner there is one more wind, and it can come to differ from the others.

> **Jump:** until now, the wind was a setting of each thing that moves in it. From here on it is one
> thing that many others ask. So for every number about the wind, ask first whose it is.

### What belongs to the wind

**Work it out:** the grass kept seven numbers: the direction and the speed of the wind; the strength
and the size of its gusts; how far a full gust leans a blade; how fast and how far a blade sways by
itself. A tree is to stand in the same wind. Which of the seven does it want?

<details>
<summary>Check your answer</summary>

The first four (`windAngle`, `windSpeed`, `windStrength` and `gustScale`). The last three
say how *grass* answers the wind, and they stay with the grass. An oak leans less than a
blade and swings more slowly, so it needs numbers of its own for that.

</details>

So the wind is four numbers:

| What | Unit | Meaning |
| --- | --- | --- |
| Direction | degrees | where the wind blows *to*. 0 is −Z, and it turns towards +X. On the ground, in x and z, that is (sin a, −cos a) |
| Speed | metres a second | the mean wind, ten metres above the ground, as at sea |
| Strength of the gusts | 0 to 1 | how much of a full gust the strongest place gets |
| Size of a gust | metres | across one of them |

The coast has −90 degrees. That is (sin −90°, −cos −90°) = (−1, 0), so the wind blows towards −X.

### One place that everybody reads

Every shader that draws the island already reads `FrameData`, at set 0, binding 0. Two more
`vec4`s have room for the wind: its direction and how far it has carried the gusts, then
their strength, their size and its speed. They go to the end of the block, so that nothing
before them moves.

**Work it out:** most demos have no wind. Their `FrameData` starts with zeros everywhere
(`makeFrameData`). What sort of weather is that? And the pattern of the gusts divides a
position by the size of a gust. What happens then?

<details>
<summary>Check your answers</summary>

No direction, no speed, no gusts: calm. That is right for a demo without a wind.

But a position divided by zero is infinite, and the noise in the pattern makes a NaN of it.
So all readers keep one rule: **a gust smaller than half a metre means that there are no
gusts. Do not divide by it.**

</details>

```c
/* Shaders/Include/SharedShaderTypes.h, struct FrameData */
    /* Chapter 42: the world wind, written once a frame by the demo's one owner. All zero is calm. */
    vec4  windDirection;    /* 416  xy: unit vector the wind blows along, world xz; zw: gust offset, metres */
    vec4  windGust;         /* 432  x strength 0..1, y gust size metres, z mean speed m/s; w unused */
```

(In your checkout three more blocks follow. Two came with Chapter 56, and the last one holds
the air near the eye.)

<a id="ch42-one-owner"></a>

### Attempt CH42-one-owner: one wind, written once a frame

Now the owner. On paper or in an empty file, write its declaration: no bodies, but every
member that it needs.

- `WorldWindSettings` is what a panel edits. A wind that nobody has set is calm.
- `WorldWindState` is what one frame hands out: the two `vec4`s of `FrameData`.
- `WorldWind` is the class. A demo gives it the settings of the panel with `Configure`,
  tells it with `Advance` that a frame has passed, and asks for `Settings()` and `State()`.
  What goes into each of them, and what comes back?
- A panel lets people type anything. Which numbers must `Configure` refuse? Say for each
  what would go wrong.
- When in a frame does a demo call which of them?
- Which of the four winds can follow this one at once? For two of them it is not so easy, if
  the wind may change in every frame. Look up what the clouds and the sea do when their wind
  changes.

**Acceptance:** play three cases through with your declaration, step by step. None of them
may need a member that you do not have. (1) Someone types 0 for the size of a gust. What do
the shaders get in this frame, and which number stands in the panel in the next? (2) The
time since the last frame comes out as something that cannot be: below 0, or a NaN. (3) The
Grass demo and Horizon have a wind each. You turn one of them. Then do checkpoint 2.

**Transfer:** two shaders have set 0 bound: the vertex shader of the shadow pass,
`ShadowDepth.vert.glsl`, and the compute shader that makes the grass,
`GrassGenerate.comp.glsl`. One of them may read the wind from `FrameData` as things are.
Which? What would you change for the other, and what do you have to make sure of before you
do?

<details>
<summary>Hint 1: who has the good number</summary>

There are two copies of the settings: the panel's, into which people type, and the owner's,
which are the last good ones. So the demo can always get the good ones back. But then the
owner must look at *every* number before it keeps *any* of them.

</details>

<details>
<summary>Hint 2: what can be wrong with a number</summary>

It can be out of range. It can be infinite. And it can be a NaN, which is not below 0 and
not above 60: every comparison with it is false, so a test like `speed > 60` lets it
through. And one of the four numbers is a divisor.

</details>

<details>
<summary>Hint 3: when in a frame</summary>

The panel is drawn in `Update`. That is where the demo hands its settings over and moves the
wind on by a frame. `FrameData` is written in `Record`, after the wait for the fence. The
grass's compute pass takes its numbers from a block of its own, so it gets a copy there,
made from the same state.

</details>

<details>
<summary>Worked solution: the owner, and what it refuses</summary>

**The declaration.** All code in this fold is to compare. In your checkout there is more by now.

```cpp
///========================================================
/// @author Gary Yang
/// @brief  One wind for a whole demo: its settings, its owner and its panel (Chapter 42)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/WorldWind.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"

#include <glm/glm.hpp>

namespace pf::vulkan_graphics {

// Chapter 42 section 1: the wind, in the units every reader shares. How a reader responds to it (a
// blade's lean, its sway) belongs to the reader, not to the wind. Zero speed and strength are calm.
struct WorldWindSettings
{
    float towardDegrees = 0.0f;    // where it blows to, turning from -Z toward +X (Chapter 27 section 2)
    float speed         = 0.0f;    // mean speed, metres per second
    float strength      = 0.0f;    // 0..1: how hard the gusts are
    float gustSize      = 15.0f;   // metres across one gust
};

// What one frame publishes: FrameData's windDirection and windGust, field for field. All zero is calm,
// and a reader treats a gust size below WorldWind::MIN_GUST_SIZE as calm instead of dividing by it.
struct WorldWindState
{
    glm::vec4 direction{ 0.0f };   // xy: the unit vector it blows along, world xz; zw: the gust offset, metres
    glm::vec4 gust{ 0.0f };        // x strength, y gust size in metres, z mean speed in m/s; w unused
};

// One per demo, constructed by the demo like everything else it owns. CPU only: it holds no GPU object.
class WorldWind
{
public:
    static constexpr float MAX_SPEED     = 60.0f;   // metres per second, past any storm the demos draw
    static constexpr float MIN_GUST_SIZE = 0.5f;    // metres; the slider starts at 2, and a size near 0 overflows the noise

    InitializationResult     Configure(const WorldWindSettings& settings);   // a bad value keeps the old wind
    void                     Advance(float deltaSeconds);                     // once a frame, from Update
    const WorldWindSettings& Settings() const { return m_settings; }
    const WorldWindState&    State() const { return m_state; }

private:
    void Publish();

    WorldWindSettings m_settings;
    WorldWindState    m_state;
    double            m_seconds = 0.0;   // how long the wind has blown
};

// The wind's four sliders, the same in every demo that owns a WorldWind. True if one changed.
bool drawWorldWindPanel(WorldWindSettings& settings);

} // namespace pf::vulkan_graphics
```

`Configure` returns a result, because it can refuse. The class has nothing on the graphics
card, so it needs no `Initialize` and no `Shutdown`. A demo has one as a member, like its
camera, and there is no global one: two demos, two winds.

**What it refuses,** as it was at the end of this section:

```cpp
InitializationResult WorldWind::Configure(const WorldWindSettings& settings)
{
    // Every value finite, and each in the range its readers can use: the gust size is a divisor.
    const bool finite = std::isfinite(settings.towardDegrees) && std::isfinite(settings.speed) &&
                        std::isfinite(settings.strength) && std::isfinite(settings.gustSize);
    if (!finite || settings.speed < 0.0f || settings.speed > MAX_SPEED || settings.strength < 0.0f ||
        settings.strength > 1.0f || settings.gustSize < MIN_GUST_SIZE)
    {
        return InitializationResult::failure(std::format("World wind unchanged: values must be finite, speed 0-{} m/s, strength 0-1, gust size at least {} m.", MAX_SPEED, MIN_GUST_SIZE));
    }
    m_settings = settings;
    Publish();
    return InitializationResult::success();
}
```

A speed below 0 would blow against its own direction, and beyond 60 m/s there is no storm in
these demos. Dividing by a gust of 1e-38 m is as bad as dividing by 0. A NaN is caught by
`std::isfinite`, and by none of the comparisons below it. And nothing is kept before
everything has been looked at.

**In a frame.** Both demos end their `Update` like this:

```cpp
    // Chapter 42 section 1: the owner takes the panel's wind only if it is valid, then moves on a frame.
    if (auto result = m_wind.Configure(m_windSettings); !result)
    {
        Log::warning(result.message());
        m_windSettings = m_wind.Settings();
    }
    m_wind.Advance(input.deltaSeconds);
```

If the owner refuses, the panel gets the last good numbers back, and the log says why. `Record` then
copies the state into `FrameData`, before that is written, with the last function of `FrameData.h`:

```cpp
// Chapter 42 section 1: the demo's one wind, the same for every reader of set 0, binding 0.
inline void applyWorldWind(shared::FrameData& frame, const WorldWindState& wind)
{
    frame.windDirection = wind.direction;
    frame.windGust      = wind.gust;
}
```

**The three cases.** (1) `Configure` refuses, so nothing has changed: the shaders get the
old wind, and in the next frame the old number is back in the panel. (2) `Advance` looks at
the time first and does nothing with such a one. (3) Nothing happens to the other.

**Who can follow.** The grass, at once. The clouds are an average over many frames, and a
change of any of their settings starts it anew: with a wind that changes in every frame they
would never get further than the start. And the sea's wind sits in its spectrum. Each change
makes all its waves anew. So at the end of this section only the grass followed, and
Horizon's panel said so:

![Horizon's panel at the Coast viewpoint with the Wind group open: Blows toward -90 deg, Mean speed 5.500, Gust strength 0.600 and Gust size 15.000, and under Who reads it four lines: Coastal grass: this wind; Sea: its spectrum's own, toward -90 deg at 5.5 m/s; Clouds: their own, toward 30 deg at 10.0 m/s; Trees, understory, far forest: nothing yet.](images/42-wind-group.png)

Chapter 56 then put the trees, the bushes and Horizon's clouds on this wind. (The clouds are
not told the wind. They are told how far it has blown.) The sea still waits.

**The transfer.** The vertex shader of the shadow pass may. A layout says for each binding
which stages can read it, and for binding 0 it names the vertex and the fragment stage. A
compute shader cannot, although it has the same set bound. You would add
`VK_SHADER_STAGE_COMPUTE_BIT` to binding 0 in `SceneRenderer::CreateFrameResources`. Two
things to make sure of. All demos that draw with `SceneRenderer` share that layout; but one
more stage only *allows* something, so nothing breaks. And the block must be written before
the pass reads it. It is: the CPU writes it before the frame is submitted, and what was
written before a submit is there for everything in it.

</details>

### Checkpoint 2: how it reaches them, and what it refuses

You are about to change the program, so keep a healthy one:

```powershell
Copy-Item -Recurse .\Build\Artifacts\Release\SandboxGame ..\SandboxGame-kept
```

A program finds its shaders and scenes beside itself, so the copy runs where it is.

**Take a line out.** Open `Source/PillowFort/Demos/Horizon/HorizonDemo.cpp`. In `Record` you
find this:

```cpp
    vulkan_graphics::applyWorldWind(frameData, m_wind.State());   // Chapter 42 section 1: once, for every reader
```

Put `//` in front of it. **Predict** before you build: the grass, the oaks, the ferns, the
clouds. Which of them stand still now?

Then build, and run it as in checkpoint 1.

<details>
<summary>Check your answer</summary>

The oaks with their shadows, the bushes and the ferns. Their shaders read the wind from
`FrameData`, and there are zeros in it now: calm.

The grass goes on. Its compute pass cannot read `FrameData`, so it has a copy of the wind in
a block of its own, and the demo fills that straight from the owner. The clouds go on, too.
The CPU tells them how far the wind has blown. And the sea has never asked.

</details>

**Type impossible winds.** Leave it running. These sliders take any number if you click them
with Ctrl held down, type, and press Enter. (Many others in this program stop at their
ends.) **Predict** which of these the wind will take:

| Slider under **Wind** | Type |
| --- | --- |
| **Gust size (m)** | 0 |
| **Gust strength** | 1.5 |
| **Mean speed (m/s)**, whose slider ends at 30 | 45 |
| **Mean speed (m/s)** | 90 |

<details>
<summary>Check your answer</summary>

Only the 45. The slider ends at 30, but the wind at 60. After each of the others the old
number comes back, and the console says `World wind unchanged:`, and what the limits are.

</details>

Close the program, take the `//` out again, and build.

### Comparing the pictures of two builds

Is everything as it was? Ask both programs for the same picture. `--fixed-dt` makes every
frame equally long, `--frames` ends the run, and `--capture-output` saves the last frame
without the panels:

```powershell
& ..\SandboxGame-kept\SandboxGame.exe `
    --demo Horizon --horizon-view Coast --sky sun --clouds 1 --msaa 4 `
    --width 1600 --height 900 --fixed-dt 0.016666667 --frames 120 --capture-output coast-kept.bmp
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view Coast --sky sun --clouds 1 --msaa 4 `
    --width 1600 --height 900 --fixed-dt 0.016666667 --frames 120 --capture-output coast-now.bmp
Get-FileHash coast-kept.bmp, coast-now.bmp
```

If the two hashes are the same, the pictures are the same to the last bit.

**Work it out:** if they differ, that need not be your fault. Even one and the same program
can give two different pictures. The grass, the particles and the spray of the Sea demo are
lists, and thousands of threads on the graphics card fill them at once (Chapter 21, section
5). What in the picture depends on who comes first?

<details>
<summary>Check your answer</summary>

The threads take their places in the list as they come, and that changes from run to run.
The list is drawn from its beginning to its end. So where two blades have the same depth, or
where drops are blended over each other, the order decides which color you see.

</details>

So with grass in the picture, take three pictures with each build, and compare each new one
with the *nearest* old one. It should be no farther from it than the old ones are from each
other. This counts the pixels that differ. (The 1 at the end says: look at every pixel, and
not only at every second or third.)

```powershell
. .\Tests\TutorialHarness\ImageArtifacts.ps1
[TutorialImageDiff]::Compare("$PWD\coast-kept.bmp", "$PWD\coast-now.bmp", 1).ChangedPixels
```

To give you an idea: on an RTX 5090, eight runs of this chapter's Grass demo were 0 to 2
pixels apart, out of 1.44 million. For the particles it was hundreds, or tens of thousands.
A real mistake in the wind changes a large part of the picture.

You can check every change in this way that should not be seen. This section was one of
them: the grass got the same four numbers as before, only from somewhere else.

<details>
<summary>All other lines of section 1: the frame block, the owner, and the grass</summary>

There is nothing to type here. Your checkout has all of this, and later chapters have
changed a line here and there. (Only if you type a later chapter into an older program of
your own must that program have these lines. [Chapter 53](53-Rolling-Wind.md) is such a chapter.)

**`SharedShaderTypes.h`.** The end of `FrameData`, and three asserts:

```cpp
    vec4  atmosphere;       /* 400: enabled, solar exposure, aerial max metres, observer altitude metres */
    /* Chapter 42: the world wind, written once a frame by the demo's one owner. All zero is calm. */
    vec4  windDirection;    /* 416  xy: unit vector the wind blows along, world xz; zw: gust offset, metres */
    vec4  windGust;         /* 432  x strength 0..1, y gust size metres, z mean speed m/s; w unused */
};

#ifdef __cplusplus
    static_assert(sizeof(FrameData) == 448, "FrameData layout drifted.");
```

```cpp
    static_assert(offsetof(FrameData, atmosphere) == 400, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, windDirection) == 416, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, windGust) == 432, "FrameData alignment drifted.");
#endif
```

*A program without Chapter 51* ends its block at `padding10`, at 400 bytes, and has no
`applyAtmosphereSettings`. It needs the line with `atmosphere` and its assert all the same.
Nothing reads it there, but then the offsets are the ones that later chapters count on. The
line with `applyAtmosphereSettings`, in the listings below, stays out.

**`FrameData.h`** includes `"PillowFort/VulkanGraphics/WorldWind.h"` and ends with
`applyWorldWind`. That one and **`WorldWind.h`** stand in the worked solution.
**`WorldWind.cpp`**, whole, before section 2 changes parts of it:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  One wind for a whole demo: its settings, its owner and its panel (Chapter 42)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/WorldWind.cpp
#include "PillowFort/VulkanGraphics/WorldWind.h"

#include "PillowFort/DebugPanels/DemoPanel.h"

#include <cmath>
#include <format>

namespace pf::vulkan_graphics {

InitializationResult WorldWind::Configure(const WorldWindSettings& settings)
{
    // Every value finite, and each in the range its readers can use: the gust size is a divisor.
    const bool finite = std::isfinite(settings.towardDegrees) && std::isfinite(settings.speed) &&
                        std::isfinite(settings.strength) && std::isfinite(settings.gustSize);
    if (!finite || settings.speed < 0.0f || settings.speed > MAX_SPEED || settings.strength < 0.0f ||
        settings.strength > 1.0f || settings.gustSize < MIN_GUST_SIZE)
    {
        return InitializationResult::failure(std::format("World wind unchanged: values must be finite, speed 0-{} m/s, strength 0-1, gust size at least {} m.", MAX_SPEED, MIN_GUST_SIZE));
    }
    m_settings = settings;
    Publish();
    return InitializationResult::success();
}

void WorldWind::Advance(float deltaSeconds)
{
    if (!std::isfinite(deltaSeconds) || deltaSeconds < 0.0f) { return; }   // a bad frame time changes nothing
    m_seconds += deltaSeconds;
    Publish();
}

// The gusts move as Chapter 27's grass already moves them: the offset is the wind's velocity times
// how long it has blown.
void WorldWind::Publish()
{
    const float     toward = glm::radians(m_settings.towardDegrees);
    const glm::vec2 along{ std::sin(toward), -std::cos(toward) };
    const glm::vec2 offset = glm::vec2(glm::dvec2(along) * (static_cast<double>(m_settings.speed) * m_seconds));
    m_state.direction = glm::vec4(along, offset);
    m_state.gust      = glm::vec4(m_settings.strength, m_settings.gustSize, m_settings.speed, 0.0f);
}

// No slider clamps a typed value: Configure turns a bad one away, and the demo puts the old one back.
bool drawWorldWindPanel(WorldWindSettings& settings)
{
    bool changed = false;
    changed |= debug_panels::sliderFloat("Blows toward", &settings.towardDegrees, -180.0f, 180.0f, "%.0f deg");
    changed |= debug_panels::sliderFloat("Mean speed (m/s)", &settings.speed, 0.0f, 30.0f);
    changed |= debug_panels::sliderFloat("Gust strength", &settings.strength, 0.0f, 1.0f);
    changed |= debug_panels::sliderFloat("Gust size (m)", &settings.gustSize, 2.0f, 60.0f);
    return changed;
}

} // namespace pf::vulkan_graphics
```

(The two files are new, so `GenerateProjects.bat` has to run once more.)

**`GrassField.h`** includes `"PillowFort/VulkanGraphics/WorldWind.h"`. `GrassSettings` loses
`windAngle`, `windSpeed`, `windStrength` and `gustScale`. In their place there is a comment,
and the three lines after it stay. `GrassFrame` ends with the wind of whoever draws the
grass:

```cpp
    // Chapter 27 section 2: how a blade responds to the wind. The wind itself is the demo's WorldWind (Chapter 42 section 1).
    float     gustLean          = 0.35f;    // how far a full gust leans a blade, in blade heights
```

```cpp
    float time = 0.0f;
    bool occlusionEnabled = false;
    vulkan_graphics::WorldWindState wind;   // Chapter 42 section 1: the host's one wind, as it publishes it
};
```

**`GrassField.cpp`.** In `PackParameters` the line with `windAngle` goes, and the function
begins with the rule for calm. The old lines for `windDirection`, `windSpeed`,
`windStrength` and `gustScale` become these. (`interactor` between them stays.)

```cpp
GrassParameters GrassField::PackParameters(const GrassSettings& settings, const GrassFrame& frame) const
{
    // Chapter 42 section 1: gustStrength divides by the gust size, and calm (all zero) has none.
    const bool gusts = frame.wind.gust.y >= WorldWind::MIN_GUST_SIZE;
```

```cpp
        // Chapter 42 section 1: the compute pass cannot read FrameData, so the wind comes in a copy.
        .windDirection   = { frame.wind.direction.x, frame.wind.direction.y, 0.0f, 0.0f },
        .interactor      = settings.interactor ? glm::vec4(frame.interactorPosition, settings.interactorRadius) : glm::vec4(0.0f),
        .windSpeed       = frame.wind.gust.z,
        .windStrength    = gusts ? frame.wind.gust.x : 0.0f,
        .gustScale       = gusts ? frame.wind.gust.y : WorldWind::MIN_GUST_SIZE,   // calm: no gusts, and nothing divides by 0
```

**`GrassDemo.h`.** Below `m_settings` the wind, with the numbers of Chapter 27. Among the setters,
`SetWind` changes, and one is new:

```cpp
    // Chapter 42 section 1: the demo's one wind, at Chapter 27's defaults. The panel edits the settings;
    // Update hands them to the owner, which keeps the last good ones.
    vulkan_graphics::WorldWindSettings m_windSettings{ .towardDegrees = 20.0f, .speed = 3.0f,
                                                       .strength = 0.6f, .gustSize = 15.0f };
    vulkan_graphics::WorldWind         m_wind;
```

```cpp
    void SetWind(float strength) { m_windSettings.strength = strength; }   // Chapter 42 section 1: the world wind's gust strength
    void SetWindToward(float degrees) { m_windSettings.towardDegrees = degrees; }   // Chapter 42 section 1: --wind-turn-at
```

**`GrassDemo.cpp`.** The panel takes the wind as well, and shows its sliders above those of
the blades:

```cpp
static void drawGrassPanel(GrassSettings& settings, WorldWindSettings& wind, const GrassStatistics& statistics,
                           uint32_t capacity0, uint32_t capacity1)
```

```cpp
        if (ImGui::CollapsingHeader("Wind"))
        {
            drawWorldWindPanel(wind);   // Chapter 42 section 1: the wind; below it, how the blades respond
            pf::debug_panels::sliderFloat("Gust lean", &settings.gustLean, 0.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
            pf::debug_panels::sliderFloat("Sway (Hz)", &settings.swayFrequency, 0.0f, 3.0f);
            pf::debug_panels::sliderFloat("Sway amount", &settings.swayAmount, 0.0f, 0.3f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        }
```

`Update` ends with these lines. In `WriteFrameBuffers` the wind goes into `FrameData`, and
into the last field of `GrassFrame`:

```cpp
    drawGrassPanel(m_settings, m_windSettings, m_field.Statistics(), LOD0_CAPACITY, LOD1_CAPACITY);

    // Chapter 42 section 1: the owner takes the panel's wind only if it is valid, then moves on a frame.
    if (auto result = m_wind.Configure(m_windSettings); !result)
    {
        Log::warning(result.message());
        m_windSettings = m_wind.Settings();
    }
    m_wind.Advance(input.deltaSeconds);
}
```

```cpp
    vulkan_graphics::applyAtmosphereSettings(frameData, sky);
    vulkan_graphics::applyWorldWind(frameData, m_wind.State());   // Chapter 42 section 1
    if (auto result = m_sceneRenderer.WriteFrameData(frameIndex, frameData); !result) { return result; }
```

```cpp
        .time = m_time,
        .occlusionEnabled = m_settings.occlusionCulling && !m_settings.freezeCulling,
        .wind = m_wind.State(),
    };
```

</details>

<details>
<summary>All other lines of section 1: Horizon, a turn from the command line, and the tests</summary>

There is nothing to type here, either.

**`HorizonDemo.h`** includes `"PillowFort/VulkanGraphics/WorldWind.h"`. The first piece goes
below `m_deltaTime`, the second after the declaration of `DrawPlantControls`.
`SetWindToward`, from above, goes after `RequestImpostorRebake`.

```cpp
    // Chapter 42 section 1: the demo's one wind, seeded with the coast's sea wind (toward -90 degrees at
    // 5.5 m/s) so that the coast looks as it did. The panel edits the settings; Update hands them to the
    // owner. The clouds' own wind is kept as Record last saw it, for the panel.
    vulkan_graphics::WorldWindSettings m_windSettings{ .towardDegrees = CoastalArea::DefaultSeaSettings().windAzimuth,
                                                       .speed = CoastalArea::DefaultSeaSettings().windSpeed,
                                                       .strength = 0.6f, .gustSize = 15.0f };
    vulkan_graphics::WorldWind         m_wind;
    glm::vec2                          m_cloudWind{ 0.0f };   // degrees toward, m/s
```

```cpp
    void                 DrawWindControls();                                   // Chapter 42: section 1
```

**`HorizonDemo.cpp`.** `Update` ends with the same seven lines as that of the Grass demo. In
`Record` two lines go after `applyAtmosphereSettings`. `DrawPanel` calls
`DrawWindControls();` below `DrawPlantControls();`.

```cpp
    vulkan_graphics::applyAtmosphereSettings(frameData, frame.sky);
    vulkan_graphics::applyWorldWind(frameData, m_wind.State());   // Chapter 42 section 1: once, for every reader
    m_cloudWind = { frame.sky.clouds.windAngle, frame.sky.clouds.windSpeed };
```

```cpp
// Chapter 42 section 1: the demo's one wind, and who reads it. So far only the coast's grass does.
void HorizonDemo::DrawWindControls()
{
    if (!ImGui::CollapsingHeader("Wind")) { return; }
    vulkan_graphics::drawWorldWindPanel(m_windSettings);
    const glm::vec2 sea = m_coastal.SeaWind();
    ImGui::SeparatorText("Who reads it");
    ImGui::TextWrapped("Coastal grass: this wind");
    ImGui::TextWrapped("Sea: its spectrum's own, toward %.0f deg at %.1f m/s", sea.x, sea.y);
    ImGui::TextWrapped("Clouds: their own, toward %.0f deg at %.1f m/s", m_cloudWind.x, m_cloudWind.y);
    ImGui::TextWrapped("Trees, understory, far forest: nothing yet");
}
```

**`CoastalArea`.** The two lines of the constructor go, and the slider **Wind strength** in
`DrawControls`. In `Prepare` the frame of the coast's grass ends with the wind out of
`FrameData`. (Since Chapter 56 it gets `m_wind.State()` itself, as you saw at checkpoint 2.
With this older line, the grass would have stood still there as well.) The header gets one
function, after `SetSeaEnabled`:

```cpp
            .time = data.time,
            .occlusionEnabled = false,
            .wind = { data.windDirection, data.windGust },   // Chapter 42 section 1: Horizon's wind, as published
        };
```

```cpp
    // Chapter 42 section 1: the sea keeps its spectrum's wind, degrees toward and m/s, for Horizon's panel.
    glm::vec2 SeaWind() const { return { m_sea.Settings().windAzimuth, m_sea.Settings().windSpeed }; }
```

**`Main.cpp`.** `--wind-turn-at` and `--wind-turn-to` turn the wind at a chosen frame, which
no hand can do. Three fields at the end of `LaunchSettings`:

```cpp
    int                               windTurnAt = 0;        // Chapter 42: a frame number, 0 is never
    float                             windTurnTo = 0.0f;     // degrees the wind blows toward from that frame
    bool                              windValuesValid = true;
```

In `parseSettings`, before the branch for `--far-forest`:

```cpp
        else if (key == "--wind-turn-at" || key == "--wind-turn-to")
        {
            const auto [end, error] = key == "--wind-turn-at"
                ? std::from_chars(value.data(), value.data() + value.size(), settings.windTurnAt)
                : std::from_chars(value.data(), value.data() + value.size(), settings.windTurnTo);
            settings.windValuesValid &= error == std::errc{} && end == value.data() + value.size();
        }
```

In `main`, after the check of the grass options:

```cpp
    if (!settings.windValuesValid || settings.windTurnAt < 0 || !std::isfinite(settings.windTurnTo)
        || settings.windTurnTo < -360.0f || settings.windTurnTo > 360.0f)
    {
        Log::error("--wind-turn-at must be a frame number (0: never); --wind-turn-to is degrees, -360 to 360.");
        return 1;
    }
```

And in the loop, after the lines for `--resize-at`:

```cpp
        if (settings.windTurnAt > 0 && frameCount == static_cast<uint64_t>(settings.windTurnAt))
        {
            grassDemo.SetWindToward(settings.windTurnTo);     // Chapter 42: a scripted turn of the world wind,
            horizonDemo.SetWindToward(settings.windTurnTo);   // to compare the frames across it
        }
```

**The tests.** `RendererConvergenceTests.cpp` checks the size of the block, and that a frame
without a wind is calm. (The reference's `Tests/TutorialHarness/RendererConvergenceTests.cpp` says 608 today. That is the size in the
finished program.)

```cpp
            check(sizeof(frame) == 448 && frame.haze == glm::vec4(0.0f) && frame.hazeSky == 0,
                  "FAIL: shared haze ABI or disabled defaults");
            // Chapter 42 section 1: only applyWorldWind writes a wind; a frame nobody gives one is calm.
            check(frame.windDirection == glm::vec4(0.0f) && frame.windGust == glm::vec4(0.0f),
                  "FAIL: shared wind calm defaults");
```

`WorldWindTests.cpp` is supplied, and it belongs to the finished program, too. For a program
that ends with this chapter, two pieces of it have to be as they were: the six lines that
begin with `// The state is FrameData's two wind vectors`, and the one that sets
`grassFrame.wind`:

```cpp
// The state is FrameData's two wind vectors, field for field, so applyWorldWind is two copies.
static_assert(sizeof(shared::FrameData) == 448, "FrameData must be 448 bytes from Chapter 42.");
static_assert(offsetof(shared::FrameData, windDirection) == 416 && offsetof(shared::FrameData, windGust) == 432,
              "The wind must be appended after Chapter 51's atmosphere.");
static_assert(sizeof(WorldWindState) == 32 && offsetof(WorldWindState, gust) == 16,
              "WorldWindState must mirror FrameData's windDirection and windGust.");
```

```cpp
        grassFrame.wind = { frame.windDirection, frame.windGust };   // as CoastalArea::Prepare takes it
```

Its project goes into `premake5.lua`, inside `if _OPTIONS["tutorial-tests"] then`:

```lua
    project "TutorialWorldWindTests"
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/WorldWindTests.cpp" }
        includedirs { "Vendor/GLFW/include" }   -- GrassField.h reaches GlfwWindow.h through Demo.h
        links { "PillowFortEngine", "GLFW", "ImGui", "TinyUSDZ" }
```

An older program may also lack the script that compares pictures. Take the
reference's `Tests/TutorialHarness/ImageArtifacts.ps1`.

</details>

---

## 2. A wind that turns without jumping

### Checkpoint 3: a sky that should not do this

On the island the clouds follow the wind by now. In every other demo they still have the wind of
Chapter 28, and there they move as the gusts in the grass moved before this chapter. Look at them:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --sky sun --clouds 1 --msaa 4
```

Hold the right mouse button and look up a little. In the sidebar choose **Render**, open
**Sky**, and in it **Shape and wind**. **Blows toward** says 30. Ctrl+click it, type, and
press Enter:

1. About ten seconds after the start, type 120. What do the clouds do?
2. Type 30 again. And now?
3. Let it run for two minutes. Then type 120 once more.

**Work it out:** in each frame the program works out how far the wind has carried the clouds. Which
formula explains all three?

<details>
<summary>Check your answer</summary>

First they jump, but not far. Then they jump back, to where they would have been without
you. After two minutes they jump so far that you have another sky.

The formula is *the wind × the time since the start* (Chapter 28, section 10). It takes the
wind of this moment, and acts as if it had blown like this from the beginning. So when the
wind turns, all of the past turns with it, and the longer that past is, the farther
everything jumps.

</details>

**Work it out:** how far is that? In *t* seconds a wind of the speed *v* carries the clouds
*v* · *t* metres. Think of an arrow of that length, which points where the wind blows. Now
the wind turns by an angle Δθ. How far is it from the tip of the old arrow to the tip of the
new one? Put in the clouds' 10 m/s and a quarter turn, after 10 seconds and after 2 minutes.

<details>
<summary>Check your answer</summary>

The two arrows and the line between their tips are a triangle with two equal sides. Cut it
into halves, and half of that line is *v* · *t* · sin(Δθ / 2). So the jump is

  2 · v · t · sin(Δθ / 2).

After 10 seconds that is 2 · 100 m · sin 45° = 141 m, and after 2 minutes 1,697 m.

</details>

The gusts in the grass had the same fault. With their 3 m/s, a quarter turn after two
minutes moved them 509 m, and a gust was 15 m wide. To turn slowly did not help: each single
degree moved them 6 m.

Here are the last frame before such a turn and the first one after it. The upper two have
the fault, the lower two do not. Blue is calm, and pink is a gust:

![Four frames of the Grass demo's Wind view after two minutes, the wind turned from 20 to 110 degrees at frame 7200. Top, section 1's build: frames 7199 and 7200 show two different patterns of blue lulls and pink gusts. Bottom, this section's build: frames 7199 and 7200 show the same pattern.](images/42-turn-without-jump.jpg)

(The picture is older than Chapter 53. Today the gusts are bands.)

> **Jump:** speed × time is a place only as long as the wind never changes. From here on, keep two
> things apart: *where the gusts are*, and *where they are going now*.

<a id="ch42-a-turn-is-not-a-jump"></a>

### Attempt CH42-a-turn-is-not-a-jump: a turn is not a jump

At first the owner did it like the clouds. (This is only to read. Your checkout has the better one.)

```cpp
void WorldWind::Advance(float deltaSeconds)
{
    if (!std::isfinite(deltaSeconds) || deltaSeconds < 0.0f) { return; }   // a bad frame time changes nothing
    m_seconds += deltaSeconds;
    Publish();
}

// The gusts move as Chapter 27's grass already moves them: the offset is the wind's velocity times
// how long it has blown.
void WorldWind::Publish()
{
    const float     toward = glm::radians(m_settings.towardDegrees);
    const glm::vec2 along{ std::sin(toward), -std::cos(toward) };
    const glm::vec2 offset = glm::vec2(glm::dvec2(along) * (static_cast<double>(m_settings.speed) * m_seconds));
    m_state.direction = glm::vec4(along, offset);
    m_state.gust      = glm::vec4(m_settings.strength, m_settings.gustSize, m_settings.speed, 0.0f);
}
```

Write a new `Advance`, on paper:

- However the wind turns, rises or falls: in one frame the gusts move no farther than the
  wind blows in that frame, its speed × the time of the frame.
- What must the owner keep in place of `m_seconds`? And in which type? At 5.5 m/s the gusts
  are 20 km away after an hour.
- `WorldWindSettings` gets a `bool paused`. As long as it is set, every frame hands out the
  same bits.
- The shader of the grass worked out `windDirection.xy * windSpeed * time` by itself. What
  does it do now?

**Predict,** before you go on: the gusts no longer jump. What will the *blades* do in the
frame in which the wind turns?

**Acceptance:** checkpoint 4.

**Transfer:** the wind of checkpoint 3's clouds makes a quarter turn after ten minutes. How
far do they jump? You could repair them in the same way. But `CloudSettings` is no place for
their sum: with its `operator==` the clouds find out whether someone has moved a slider
(Chapter 28, section 13). What would happen?

<details>
<summary>Hint 1: two frames</summary>

Write down where the gusts are after two frames in which the wind blew in two directions:
d₁ · v · dt + d₂ · v · dt. Where in this sum is the time since the start?

</details>

<details>
<summary>Hint 2: who adds up</summary>

The owner is called once in every frame. And it has a place to hand the sum out: the last
two numbers of `WorldWindState::direction`. So it keeps a running total, `Advance` adds the
way of this frame, and `Publish` writes it there.

</details>

<details>
<summary>Hint 3: the pause and the shader</summary>

In a pause no time passes. And the shader has nothing left to multiply. It takes the two
numbers as they are.

</details>

<details>
<summary>Worked solution: a sum in place of a product</summary>

All code in this fold is to compare. In `WorldWind.h`, in place of `m_seconds`, and among
the settings:

```cpp
    glm::dvec2        m_offset{ 0.0 };
```

```cpp
    bool  paused        = false;   // section 2: the wind's clock stands still: no drift, no turn
```

`Advance`, and the line of `Publish` that takes the place of two:

```cpp
void WorldWind::Advance(float deltaSeconds)
{
    if (!std::isfinite(deltaSeconds) || deltaSeconds < 0.0f) { return; }   // a bad frame time changes nothing
    const float seconds = m_settings.paused ? 0.0f : deltaSeconds;          // paused: the wind's clock stands still

    // Section 2: carry the gusts by this frame's travel, along the direction that blew during it. The offset
    // is the sum of every frame's travel, so a turn bends the gusts' path instead of swinging all of it.
    const glm::dvec2 along{ m_state.direction.x, m_state.direction.y };
    m_offset += along * (static_cast<double>(m_settings.speed) * seconds);
    Publish();
}
```

```cpp
    m_state.direction = glm::vec4(along, glm::vec2(m_offset));
```

`PackParameters` gives the grass the whole vector, and `gustStrength` in
`GrassGenerateKernel.glsl` uses it:

```cpp
        // Chapter 42 section 1: the compute pass cannot read FrameData, so the wind comes in a copy; from
        // section 2 its zw carries the owner's gust offset.
        .windDirection   = frame.wind.direction,
```

```glsl
// Chapter 27 section 2: gust strength where a blade stands, 0 calm to 1 a full gust. Two
// octaves of noise, the whole field carried downwind by the world wind's offset (Chapter 42 section 2).
float gustStrength(vec2 xz)
{
    vec2  drift = grass.windDirection.zw;   // Chapter 42 section 2: every frame's travel, summed by the owner
```

(Chapter 53 has replaced `gustStrength`. In your checkout, look for `windTravel` in that
file. It is the same two numbers.)

**Why a `double`?** Near 20 km, two neighbouring floats are 2 mm apart. A frame adds 9 cm,
and each time the sum is rounded by up to a millimetre, for long stretches in the same
direction. After an hour at 5.5 m/s such a sum is 20 m wrong. That is more than a gust. The
`double` keeps the way exactly enough, and it is rounded only when it is handed out.

**The prediction.** You will see it after the next checkpoint.

**The transfer.** 2 · 10 · 600 · sin 45° = 8,485 m, most of the sky. The sum changes in
every frame. In `CloudSettings` it would look like a slider that never rests, and the clouds
would start their average anew in every frame. It has to stand beside the settings, as
`m_offset` stands beside `m_settings`.

</details>

### Checkpoint 4: one line

For this attempt there is a prepared copy: `WorldWind.cpp`, and a small program that lets a
wind blow for two minutes and then turns it. It needs no window and no graphics card. In
PowerShell 7, at the root of the checkout (without PowerShell 7, use the fold at the end of
this checkpoint):

```powershell
$runner = '.\Tests\TutorialHarness\Checkpoints\Invoke-SourceCheckpoint.ps1'
& $runner -Action Prepare  -Checkpoint ch42-integrated-drift -Variant Starter
& $runner -Action Generate -Checkpoint ch42-integrated-drift -Variant Starter
& $runner -Action Build    -Checkpoint ch42-integrated-drift -Variant Starter
& $runner -Action Check    -Checkpoint ch42-integrated-drift -Variant Starter -ExpectIncomplete
```

The last one prints `FAIL: a turn moves the gust offset by at most speed x dt in one
frame`, and then `Acceptance passed`. Both are right: in this copy the old formula is back,
and with `-ExpectIncomplete` you said that you know. Open this file, search for `TODO`, and
go straight there:

```text
Build/SourceCheckpoints/ch42-integrated-drift/Starter/Source/PillowFort/VulkanGraphics/WorldWind.cpp
```

It is one line of `Advance`. Put yours in its place. The sum is called `m_offset` here,
`seconds` is the time of the frame, which is 0 in a pause, and `along` is the direction.
That is a `glm::dvec2`, so you can multiply it only by a `double`. (The first function of
the file and the lines below the `TODO` are answers to the next attempt. Do not read them
yet.) Then:

```powershell
& $runner -Action Build -Checkpoint ch42-integrated-drift -Variant Starter
& $runner -Action Check -Checkpoint ch42-integrated-drift -Variant Starter
```

**It must say `PASS`.** The program turns the wind by a quarter after two minutes, and looks
at every frame of it. It also makes sure that a steady wind still gets speed × time far, and
that nothing moves in a pause, or when the time of a frame is not a number. Then compare
your whole `Advance` with the worked solution.

If a command refuses: `SandboxGame` has to be closed, and about 4 GB of memory have to be
free. `Prepare` does not overwrite a copy. To begin again, delete the folder
`Build/SourceCheckpoints/ch42-integrated-drift` first.

<details>
<summary>Without PowerShell 7</summary>

Do it in your checkout, in `Source/PillowFort/VulkanGraphics/WorldWind.cpp`. Search for the
line of `Advance` that begins with `m_offset +=`. Without reading on, put the old formula in
its place:

```cpp
m_offset = glm::normalize(along) * (glm::length(m_offset) + static_cast<double>(m_settings.speed) * seconds);
```

Build, and run the test that you have built at the start:

```powershell
.\Build\Artifacts\Release\TutorialWorldWindTurnTests\TutorialWorldWindTurnTests.exe
```

It says `FAIL: however the wind turns, a frame moves the gust offset by at most speed x dt`,
and more of the kind. Now write your own line there, build, and run it again, until it says
`PASS`. All that is said above about the line holds here, too. This brings the program's own
file back:

```powershell
git restore Source/PillowFort/VulkanGraphics/WorldWind.cpp
```

</details>

### And the blades?

Start the Grass demo as in checkpoint 3. Under **Scene**, open **Wind** in its panel. Set
**Mean speed (m/s)** to 15, so that the grass lies lower and you see more. Now type 100000
for **Turn rate (deg/s)**, and 110 for **Blows toward**. **What do the blades do? And who
else in this demo reads the direction?**

<details>
<summary>Check your answer</summary>

From one frame to the next, the whole meadow lies another way.

How far the wind has carried the gusts is a sum now, and it goes on without a jump. But the
direction itself jumps. Every blade leans along `windDirection.xy`, the tufts far away lean
along it, and the lines of the gusts lie across it.

</details>

Type 30 for the turn rate, and then 20 for the direction. Now it takes three seconds. That
is what you build next.

<a id="ch42-a-lean-that-turns-smoothly"></a>

### Attempt CH42-a-lean-that-turns-smoothly: a lean that turns smoothly

You could teach every reader to turn slowly. But there are many of them, and one owner. So
let the wind itself turn, and they all turn with it.

- The settings get a `turnRate`, in degrees a second. What must the owner keep now, besides
  what it has?
- *On paper,* the lines at the end of `Advance`. In each frame they turn the wind towards
  where it should blow, by no more than the turn rate × the time of the frame. In the end it
  has to blow *exactly* there, not nearly.
- *In your checkout,* the function that says how far it still has to turn. It is the first one in
  `Source/PillowFort/VulkanGraphics/WorldWind.cpp`:

  ```cpp
  // File scope, above the namespace block. Chapter 42 section 2: the short way round from one blows-toward
  // angle to another, in (-180, 180]. Half a turn is a tie, and it goes the positive way, from -Z toward +X.
  static float shortestTurnDegrees(float fromDegrees, float toDegrees)
  ```

  How far is it from 170 to −170? Delete what stands between its braces, without reading it.
  Begin with what everybody tries first, `return toDegrees - fromDegrees;`, and do the first half of
  checkpoint 5 with that. Then write the right one.
- When a demo starts, the wind should blow where it is set, and not first turn there from 0.
  How does the owner tell the first wind from the others?

**Acceptance:** checkpoint 5.

**Transfer:** a blade is 0.7 m tall, and a full gust pushes its tip aside by 0.35 of that.
How fast may the wind turn, if the tip is to move by less than 1 cm in a frame, at 60 frames
a second?

<details>
<summary>Hint 1: two angles</summary>

Where the wind *should* blow stands in the settings. Where it blows *now* is another number.
That one is handed out.

</details>

<details>
<summary>Hint 2: whole turns</summary>

The difference of two angles can be a whole turn too large, or too small.
`std::fmod(x, 360.0f)` takes whole turns away and leaves the sign, so something between −360
and 360 is left. If that is more than 180, which way is shorter?

</details>

<details>
<summary>Hint 3: landing</summary>

If no more than one step is left, do not add a step. Take the wanted angle itself.

</details>

<details>
<summary>Worked solution: the wind turns</summary>

All code in this fold is to compare. The function:

```cpp
// File scope, above the namespace block. Chapter 42 section 2: the short way round from one blows-toward
// angle to another, in (-180, 180]. Half a turn is a tie, and it goes the positive way, from -Z toward +X.
static float shortestTurnDegrees(float fromDegrees, float toDegrees)
{
    float turn = std::fmod(toDegrees - fromDegrees, 360.0f);   // (-360, 360)
    if (turn > 180.0f) { turn -= 360.0f; }
    else if (turn <= -180.0f) { turn += 360.0f; }
    return turn;
}
```

The settings get the rate, and the private part of the class becomes this:

```cpp
    float turnRate      = 30.0f;   // section 2: degrees a second the wind turns toward towardDegrees
```

```cpp
private:
    void Publish();

    WorldWindSettings m_settings;
    WorldWindState    m_state;
    // Section 2: where the wind blows now, turning toward m_settings.towardDegrees, and how far it has
    // carried the gusts: the sum of every frame's travel, in double, published as a float.
    float             m_towardDegrees = 0.0f;
    glm::dvec2        m_offset{ 0.0 };
    bool              m_configured = false;   // the first Configure sets the direction without a turn
};
```

In `Advance`, between the sum and `Publish();`. First the gusts travel along the direction that was
handed out in the last frame. Then the wind turns, and `Publish` hands out where it blows now:

```cpp
    // Then turn toward the wanted direction, the short way round, by at most turnRate degrees a second.
    const float turn = shortestTurnDegrees(m_towardDegrees, m_settings.towardDegrees);
    const float step = m_settings.turnRate * seconds;
    m_towardDegrees  = std::abs(turn) <= step ? m_settings.towardDegrees : m_towardDegrees + std::copysign(step, turn);
```

```cpp
// Where the wind blows now, the same float operations as Chapter 27's PackParameters, and how far it has
// carried the gusts.
void WorldWind::Publish()
{
    const float     toward = glm::radians(m_towardDegrees);
    const glm::vec2 along{ std::sin(toward), -std::cos(toward) };
    m_state.direction = glm::vec4(along, glm::vec2(m_offset));
    m_state.gust      = glm::vec4(m_settings.strength, m_settings.gustSize, m_settings.speed, 0.0f);
}
```

(In your checkout `Advance` goes on after that. When the wind turns, the lines of the gusts
have to turn about *you*, and not about the middle of the world. Chapter 56 does that.)

`m_configured` tells the first wind from the others. `Configure` ends like this:

```cpp
    m_settings = settings;
    if (!m_configured)   // section 2: the first wind blows where it is set; a later one is turned toward
    {
        m_towardDegrees = settings.towardDegrees;
        m_configured    = true;
    }
    Publish();
    return InitializationResult::success();
}
```

**The transfer.** The tip is 0.35 · 0.7 = 0.245 m from where it would be without wind. If
the wind turns by Δθ, in radians, the tip moves 0.245 · Δθ. So 1 cm allows 0.041, which is
2.3 degrees in a frame, or 140 degrees a second. At 30 degrees a second it moves 2 mm.

</details>

### Checkpoint 5: across 180 degrees

**With the plain subtraction.** Build, and start the Grass demo. Set the speed to 15 again.
Type 170 for **Blows toward**, and wait until the grass has turned. Now type −170.
**Predict** which way it goes, and how long that takes.

<details>
<summary>Check your answer</summary>

All the way round, past 90, 0 and −90. The difference is −340 degrees, and at 30 degrees a
second that takes eleven seconds. With 20 and 110 nobody would ever notice.

</details>

**With your own.** Build again. The same turn takes less than a second. Then run the test:

```powershell
.\Build\Artifacts\Release\TutorialWorldWindTurnTests\TutorialWorldWindTurnTests.exe
```

**It must say `PASS`.** First someone plays with the sliders for 10,000 frames. Then the
test turns a wind eight times, among others from 350 to −350 and by half a turn either way.
Each time it looks at the first step, at every step after it, and whether the wind ends
exactly where it should. A line that begins with `FAIL:` says which of your promises was
broken.

If yours passes, you may keep it. This brings the program's own file back:

```powershell
git restore Source/PillowFort/VulkanGraphics/WorldWind.cpp
```

### One more wind to refuse

**Work it out:** in every frame the wind now adds a small step to an angle, half a degree at
60 frames a second. Somebody types 10,000,000 for **Blows toward**. That is a number, and it
is a direction, too. Why must `Configure` refuse it? (So far from zero, two neighbouring
floats are 1 apart.)

<details>
<summary>Check your answer</summary>

10,000,000 and a half is rounded back to 10,000,000. At 60 frames a second or more, the wind
would blow there and never turn again, whatever you typed after that.

So `Configure` takes no angle beyond 360 degrees, either way. And for the same reason it
takes no turn rate below one degree a second. At a high frame rate, so small a step could be
rounded away even near 360:

```cpp
    static constexpr float MIN_TURN_RATE = 1.0f;    // section 2: degrees a second, the slider's low end; a slower step can round away
```

</details>

### Guide toward

*Ghost of Tsushima* puts no arrow on the screen. Its wind turns until it blows to where you
want to go. With a wind that turns by itself, that is one more control. While a landmark is
chosen under **Guide toward**, Horizon sets **Blows toward** in every frame to the direction
from the camera to the landmark. The owner does the rest.

So here is a direction on the ground, and you need its angle. In section 1 it was the other
way round.

```cpp
// Section 2: the blows-toward angle of a direction on the ground, in (-180, 180]: the inverse of
// (sin a, -cos a). The direction need not be a unit vector, but it must not be zero.
float blowsTowardDegrees(glm::vec2 along);
```

**Write it.** `<cmath>` has a function that makes an angle out of two numbers and gets all
four quarters right. What goes in, and in which order? Try yours on −Z, +X, −X and +Z. It
has to say 0, 90, −90 and 180. Then: at **Coast** you stand at x = 2160 and z = 1400, and
the lighthouse stands at x = 2339 and z = 1041. Where will the wind blow?

<details>
<summary>Check your answer</summary>

```cpp
// Section 2: atan2 answers in [-180, 180], and -180 is the same direction as 180.
float blowsTowardDegrees(glm::vec2 along)
{
    const float degrees = glm::degrees(std::atan2(along.x, -along.y));
    return degrees <= -180.0f ? 180.0f : degrees;
}
```

`std::atan2` wants the sine first and the cosine second. Here these are x and −z. How long
the arrow is does not matter. For +Z it may answer −180 as well as 180. That is the same
direction, so one of the two is enough.

From you to the lighthouse it is (179, −359). atan2(179, 359) is 26.5 degrees.

</details>

It is the last function of `WorldWind.cpp`. If you put yours there, the test of checkpoint 5
looks at it, too.

### Checkpoint 6: follow the wind

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view Coast --sky sun --clouds 1 --msaa 4
```

Open **Wind**, and choose **Lighthouse** under **Guide toward**.

- **Blows toward** says 27 at once. The wind itself needs four seconds to get there.
- Now the gusts run away from you, along the shore and straight to the lighthouse.
- Click into the scene and fly off to one side. The wind turns with you and keeps pointing at it.
- Drag **Blows toward**. It does not stay there, because the next frame sets it again.
  **Nothing** gives you the wind back.
- And the waves? They still come in as they did. On this island, the sea is the one other
  owner that is left.

**Predict:** what stands still if you tick **Wind paused** now, and what goes on? Then tick it.

<details>
<summary>Check your answer</summary>

Everything stands that asks how far the wind has blown: the gusts, the oaks that lean under
them, and the clouds. And the wind no longer turns.

The tips of the blades and the leaves go on trembling. That swing is their own, and it only
asks what time it is. The waves go on, too. They have never heard of this wind.

</details>

<details>
<summary>Measuring a jump, for those who like numbers</summary>

A jump is a frame that differs from the one before it far more than its neighbours do. That
can be counted. This lets the program run for two minutes, turns the wind at frame 7200, and
saves every frame around that. The second run has no turn, for comparison:

```powershell
$run = '--demo', 'Grass', '--grass-debug-view', 'wind', '--msaa', '4', '--width', '1600', '--height', '900',
       '--fixed-dt', '0.016666667', '--frames', '7215', '--sequence-first', '7190', '--sequence-last', '7215'
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe @run --wind-turn-at 7200 --wind-turn-to 110 --sequence turn
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe @run --sequence still
```

This prints for each frame how much a color channel has changed since the frame before, on
average, out of 255:

```powershell
. .\Tests\TutorialHarness\ImageArtifacts.ps1
function Show-Changes($folder, $first, $last)
{
    foreach ($frame in ($first + 1)..$last)
    {
        $before = Join-Path $PWD ('{0}\frame-{1:D6}.bmp' -f $folder, ($frame - 1))
        $after  = Join-Path $PWD ('{0}\frame-{1:D6}.bmp' -f $folder, $frame)
        '{0}: {1:N3}' -f $frame, [TutorialImageDiff]::Compare($before, $after, 1).MeanAbsoluteChannelDelta
    }
}
Show-Changes turn 7190 7215
Show-Changes still 7190 7215
```

In a good build frame 7200 does not stand out. With this chapter's own builds and the grass of that
time, an RTX 5090 gave for frame 7200:

| View | Speed × time | The sum, and a wind that turns slowly | No turn |
| --- | --- | --- | --- |
| Wind | 12.1 | 0.45 | 0.32 |
| Shaded | 17.0 | 1.48 | 0.96 |

</details>

<details>
<summary>All other lines of section 2</summary>

There is nothing to type here, as in section 1.

**`WorldWind.cpp`.** Besides what stands in the two worked solutions, `Configure` looks at
two more numbers (`MIN_TURN_RATE`, from above, goes below `MIN_GUST_SIZE`), and the panel
gets two more controls after the four sliders. (It is not called **Paused**, because the
coast's panel has a **Paused** already, and ImGui takes two controls with one name in one
window for the same one.)

```cpp
InitializationResult WorldWind::Configure(const WorldWindSettings& settings)
{
    // Every value finite, and each in the range its readers can use: the gust size is a divisor, and section
    // 2's turn steps the angle, so the angle stays within a full turn either way and the rate is not so slow
    // that a frame's step rounds away.
    const bool finite = std::isfinite(settings.towardDegrees) && std::isfinite(settings.speed) &&
                        std::isfinite(settings.strength) && std::isfinite(settings.gustSize) &&
                        std::isfinite(settings.turnRate);
    if (!finite || std::abs(settings.towardDegrees) > 360.0f || settings.speed < 0.0f || settings.speed > MAX_SPEED ||
        settings.strength < 0.0f || settings.strength > 1.0f || settings.gustSize < MIN_GUST_SIZE ||
        settings.turnRate < MIN_TURN_RATE)
    {
        return InitializationResult::failure(std::format("World wind unchanged: values must be finite, direction -360 to 360 degrees, speed 0-{} m/s, strength 0-1, gust size at least {} m, turn rate at least {} deg/s.", MAX_SPEED, MIN_GUST_SIZE, MIN_TURN_RATE));
    }
    m_settings = settings;
    if (!m_configured)   // section 2: the first wind blows where it is set; a later one is turned toward
    {
        m_towardDegrees = settings.towardDegrees;
        m_configured    = true;
    }
    Publish();
    return InitializationResult::success();
}
```

```cpp
    changed |= debug_panels::sliderFloat("Turn rate (deg/s)", &settings.turnRate, 1.0f, 180.0f, "%.0f");   // section 2
    changed |= debug_panels::checkbox("Wind paused", &settings.paused);                                   // section 2
```

**`WorldWind.h`.** The comment above `drawWorldWindPanel` no longer counts sliders:

```cpp
// The wind's controls, the same in every demo that owns a WorldWind. True if one changed.
```

**`GrassTypes.h`** says what the vector holds now:

```cpp
    vec4  windDirection;    /* xy: unit vector the wind blows along, in world xz; zw: gust offset, metres (Chapter 42) */
```

**`HorizonDemo.h`.** The first line goes below `m_cloudWind`, the second after `SetWindToward`:

```cpp
    int                                m_windGuide = 0;       // section 2: 0 nothing, else 1 + a LANDMARKS index
```

```cpp
    void SetWindGuide(int guide) { m_windGuide = guide; }   // Chapter 42 section 2: --wind-guide; 0 nothing, else 1 + a LANDMARKS index
```

**`HorizonDemo.cpp`.** In `DrawWindControls`, after `drawWorldWindPanel`:

```cpp
    // Section 2: Ghost of Tsushima's Guiding Wind. While a landmark is chosen, Update sets Blows toward.
    debug_panels::combo("Guide toward", &m_windGuide, "Nothing\0Lighthouse\0Tower\0Keep\0");   // LANDMARKS' order
```

And in `Update`, before the wind is handed over. Closer than a metre there is no direction:

```cpp
    // Chapter 42 section 2: a guided wind wants to blow from the camera toward the landmark, wherever the
    // camera goes; the owner turns it there at its turn rate. Closer than a metre there is no direction.
    if (m_windGuide > 0)
    {
        const glm::vec2 toLandmark = LANDMARKS[m_windGuide - 1].position -
                                     glm::vec2(m_cameraTransform.translation.x, m_cameraTransform.translation.z);
        if (glm::length(toLandmark) > 1.0f) { m_windSettings.towardDegrees = vulkan_graphics::blowsTowardDegrees(toLandmark); }
    }
```

**`Main.cpp`.** `--wind-guide` chooses a landmark at the frame of `--wind-turn-at`. A field
at the end of `LaunchSettings`, a branch after that of the turn, a check after its check,
and a line in the loop after the two calls of `SetWindToward`:

```cpp
    int                               windGuide = 0;         // Chapter 42 section 2: Horizon's guide from that frame; -1 an unknown name
```

```cpp
        else if (key == "--wind-guide")
        {
            constexpr std::array<std::string_view, 4> guides{ "none", "lighthouse", "tower", "keep" };   // LANDMARKS' order
            const auto found = std::find(guides.begin(), guides.end(), value);
            settings.windGuide = found != guides.end() ? static_cast<int>(found - guides.begin()) : -1;   // -1: refused below
        }
```

```cpp
    if (settings.windGuide < 0 || (settings.windGuide > 0 && settings.windTurnAt == 0))
    {
        Log::error("--wind-guide is none, lighthouse, tower or keep, and needs --wind-turn-at.");
        return 1;
    }
```

```cpp
            horizonDemo.SetWindGuide(settings.windGuide);     // section 2: or toward a landmark (0: no guide)
```

**The test.** `WorldWindTurnTests.cpp` is supplied, and fits as it is. Its project goes
after the one of section 1:

```lua
    project "TutorialWorldWindTurnTests"   -- Chapter 42 section 2, apart so section 1's checks build without it
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/WorldWindTurnTests.cpp" }
        includedirs { "Vendor/GLFW/include" }
        links { "PillowFortEngine", "GLFW", "ImGui", "TinyUSDZ" }
```

</details>

---

[Chapter 53](53-Rolling-Wind.md) makes the gusts roll across the island as bands.
[Chapter 56](56-Everything-Bends.md) bends the trees and the bushes in the same wind, with their shadows,
and puts the clouds on it.

Next: [43 — Waves to the Shore](43-Waves-To-The-Shore.md)
