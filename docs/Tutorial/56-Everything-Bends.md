# 56 — Everything Bends

> **The finished program.** You type this chapter into it, as it was on the day before. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Chapter 56's pages:** **1. Section 1 — One front for the whole island** · [2. Section 2 —
A tree bends from its foot](EverythingBendsATree.md) · [3. Part 2 — Every part attached, every view the same](EverythingBendsAttached.md) ·
[4. Parts 3 and 4 — Once a frame, and the clouds aloft](EverythingBendsOnceAFrame.md).

**Goal:** one gust for the whole island. It comes over the grass at the coast and goes on:
the oaks behind the grass lean one after the other, their branches and leaves with them.
Ferns and flowers sway, every shadow follows its tree, and the clouds drift with the same
wind.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, start of section 1 | A place to stand | Gusts that end where the trees begin |
| 2, in section 1 | Thirteen numbers, once more | Sliders that nobody listens to |
| 3, in section 1 | The grass gives its own thirteen away | One meadow rolls, and the other stands still |
| 4, in section 1 | One line, and four tests | The same picture as before, byte for byte |
| 5, end of section 1 | A point for the wind to turn about | Bands that turn where they stand |
| [6, start of section 2](EverythingBendsATree.md#checkpoint-6) | A few lines for now, three times | Three ways to move a tree, and two are wrong |
| [7, in section 2](EverythingBendsATree.md#checkpoint-7) | A tree's answer to a gust, and its bend | 47 checks, on the CPU |
| [8, in section 2](EverythingBendsATree.md#checkpoint-8) | Seven settings, and a few lines for now | The gust reaches the trees, and too much bends |
| [9, end of section 2](EverythingBendsATree.md#checkpoint-9) | A height for each tree, and a second pipeline | Only what should bend does |
| [10, end of section 3](EverythingBendsAttached.md#checkpoint-10) | Branches that sway, leaves that flutter | A crown that is alive, and still in one piece |
| [11, end of section 4](EverythingBendsAttached.md#checkpoint-11) | The same for what the graphics card plants | Ferns that sway, and none that jumps |
| [12, end of section 5](EverythingBendsAttached.md#checkpoint-12) | The same bend in the shadow pass | A shadow that swings with its tree |
| [13, start of section 6](EverythingBendsOnceAFrame.md#checkpoint-13) | Nothing | What all this costs |
| [14, end of section 6](EverythingBendsOnceAFrame.md#checkpoint-14) | The lean of each trunk, worked out once | The same picture for a third of the price |
| [15, in section 7](EverythingBendsOnceAFrame.md#checkpoint-15) | A few lines for now | Clouds full of grain, but only while the wind turns |
| [16, end of section 7](EverythingBendsOnceAFrame.md#checkpoint-16) | One number handed to the sky | Clouds that turn with the wind |

**Form:** typed into your tree from its own text, over the assembled reference; one supplied
CPU test. The pages print every line that changes, also in four tests that are in your
folder already. (Four files of the reference's own checks have to follow as well:
`Checkpoints/Manifest.psd1` and `Checkpoints/PanelStub.cpp`, and one case each in
`MirrorBatchTests.cpp` and `CloudHistoryTests.cpp`. You do not need them, and they are not
printed.)

**Before you start.** The finished program has this chapter in it already. Go back to the
day before it. In your `reference-main` folder: `git switch -c my-56 951c010`, then
`.\GenerateProjects.bat --tutorial-tests`. When you are done, commit your work, and
`git switch reference-main` brings you back. Read on here and not in that folder: the guide
in it is of that day, too.

**GPU idea:** a plant bends in its vertex shader, and every pass that draws it calls the
same function: the camera's, and each of the shadows'. So one sum is done many thousand
times in a frame, and always comes out the same. The last part gets rid of that.

**Read after:** [the settings lesson](SettingsAsRows.md) and [Chapter 53](53-Rolling-Wind.md). Like 53 it is a detour. When
you are done, go on with [43 — Waves to the Shore](43-Waves-To-The-Shore.md), if you have not done it yet. (The settings lesson
asks for [Chapter 57](57-The-Frame-Declared.md). The plants themselves use nothing of it.)

**ROADMAP:** step 21+ — the `Horizon` demo's plants, their shadows and its clouds take the
world wind.

**Module:** `WorldWind`, `SceneRenderer`, `ShadowMaps`, `Clouds` and `Sky` in
`pf::vulkan_graphics`, `SettingRows.h` in `pf::debug_panels`, and the Horizon demo.
`FrameData` grows from 448 to 544 bytes, at its end.

**Math:** a turn about a point (section 1). A bend that keeps every point at its distance
from the foot, and what becomes of a normal (section 2). A largest value that holds whatever
the wind does (section 4). Chapter 53's spring, Chapter 37's size on the screen, and Chapter
42's sum of all travels come back.

**Prerequisites:**

- [Chapter 53, sections 3](53-Rolling-Wind.md#3-a-push-and-its-swing-back) to [5](RollingWindFronts.md#5-nothing-is-ever-still): the spring, `frontResponse`, and where the fronts
  are; and [section 7](RollingWindSeen.md#7-what-this-wind-does-not-do-yet), what that wind cannot do.
- Chapter 42: one wind for a demo ([section 1](42-One-Wind.md#1-four-winds-in-one-frame)), and how far it has blown ([section 2](42-One-Wind.md#2-a-wind-that-turns-without-jumping)).
- The settings lesson, sections [3](SettingsAsRows.md#3-one-row-per-setting-and-packing-from-the-rows) to [6](SettingsAsRowsParticles.md#6-what-a-preset-leaves-alone-and-where-the-line-is): a row for each setting, and its test with
  `SettingsByHand.h`.
- [Chapter 47, section 4](47-Grass-Representation-Handover.md#4-animate-derived-data): a shear that leaves the root where it is; and [Chapter 11,
  section 13](11-Meshes.md#13-how-normals-move-the-normal-matrix): how a normal moves.
- Chapter 39: leaves as cards ([section 2](39-Plants.md#2-leaves-are-cards)), their pipelines ([section 3](39-Plants.md#3-cutting-them-out)), coarse
  casters far away ([section 4](39-Plants.md#4-far-trees-cast-their-stand-ins)), the leaf plates ([section 6](PlantsLeavesAtADistance.md#6-leaves-that-thin-out)), and the plants on the
  forest's floor (sections [9](PlantsUnderstory.md#9-planted-by-the-gpu) and [10](PlantsUnderstory.md#10-drawn-from-the-counts)).
- [Chapter 40, section 2](40-Forests-To-The-Horizon.md#2-exactly-one-owner): from 490 m on a tree is a picture.
- Chapter 37: how large a thing is on the screen ([section 5](ObjectsLevelsAndTrees.md#5-height-on-screen)), and the timers ([section 9](ObjectsShadowsAndTimers.md#9-what-each-pass-costs)).
- Chapter 19: the buffer with one record for each instance ([section 3](19-Instancing-And-Indirect.md#3-the-instance-buffer)), and casters
  that keep it ([section 8](19-Instancing-And-Indirect.md#8-the-shadow-casters-batched-too)).
- [Chapter 12, section 10](12-Scene-Graph.md#10-culling-on-the-cpu): the planes of a frustum, and their fourth number in metres.
- Chapter 28: the clouds' wind ([section 10](CloudsShape.md#10-wind)), and what makes their average begin again
  ([section 13](CloudsTheLightAndTheCost.md#13-time-slicing-and-the-running-average)).

Page 4 has [a few more for its own part](EverythingBendsOnceAFrame.md#part-3--once-a-frame-section-6).

## Where the code goes

Page 4 has [a table with every file](EverythingBendsOnceAFrame.md#every-file-and-what-the-sections-do-there), and what each section does in it. Look there when
you search for something, and not before: it gives a few answers away.

Sections 1, 2, 4, 5 and 6 add files, and section 1 deletes one. So
`GenerateProjects.bat --tutorial-tests` has to run there again.

**How an edit is printed.** The words before a listing name a line of your file. The listing
goes below it, above it, or in its place. An empty line around a new function or a new group
of members is up to you.

# Part 1 — One front for the whole island (section 1; section 2 is on page 2)

## 1. A front is a fact of the island

### Checkpoint 1: where the gust ends

First you need a place to stand. In `HorizonDemo.cpp`, below `PLANT_VIEWS`:

```cpp
// Chapter 56: places to watch the wind from. "Wind edge" stands in the grass with oaks 25 to 80 m behind it, the wind
// running left to right across the frame: a front that crosses the grass is seen reaching the trees (section 1 shows it
// stopping short of them).
constexpr std::array<View, 1> WIND_VIEWS{ {
    { "Wind edge", { 808.0f, -60.0f }, 2.5f, 180.0f, -2.0f },
} };
```

`SelectView` and `DrawPropControls` both walk through a list of such arrays. In both, write
`std::span<const View>(WIND_VIEWS), ` in front of `std::span<const View>(FAR_FOREST_VIEWS)`.
Build, and go there:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Release /p:Platform=x64 /t:SandboxGame
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Horizon --horizon-view "Wind edge" --msaa 4
```

You stand in the grass of the coast. The wind blows from left to right. Behind the grass
there are oaks. A gust comes, the grass goes over and swings back, and the gust runs on to
the trees. And there it ends. No tree moves, and none of the ferns below them.

**Keep this program before you change anything.** You will compare with it, as in [Chapter
42, section 1](42-One-Wind.md#1-four-winds-in-one-frame):

```powershell
Copy-Item -Recurse .\Build\Artifacts\Release\SandboxGame ..\SandboxGame-before-56
```

**Work it out:** why does no tree move? Where does your program say where a gust is, and who
can read it?

<details>
<summary>Check your answer</summary>

In the settings of the grass. `PackParameters` puts them into `GrassParameters`, and only
the compute pass of the grass reads that. A tree could not even ask.

</details>

So a gust has to become a fact of the *island*. The world wind has to publish it, beside its
direction and its speed. Then everybody can read it in `FrameData`.

<a id="ch56-one-front"></a>

### Attempt CH56-one-front: which settings say where a front is

The grass has 32 settings for the wind ([the table is in Chapter 53](RollingWindSeen.md#the-32-wind-response-settings)). Some of them say
*where* a front is. The others say how *this grass* takes it. A tree must agree with the
grass on the first kind, or it would answer other gusts than the grass at its foot. Its
answer is its own business.

- Go through the 32, one by one, and make two lists.
- The first list moves to the world wind. Which parts of the program does such a setting go
  through, from the slider to the shader? Name all the places that have to change.
- `FrameData` has 448 bytes. What does it grow to? (A block for GLSL has a multiple of 16 bytes.)

**Acceptance:** your first list has thirteen names. And at Checkpoint 4 the picture is the old one.

**Transfer:** a tree answers the ripples, too. How much, the grass says with
`rippleStrength`. Should the share for the trees become a fourteenth setting of the wind?

<details>
<summary>Hint 1: Chapter 42 has a rule for it</summary>

It stands in `WorldWind.h`: how somebody answers the wind belongs to the one who answers. So
ask of each setting: if I change it, is the gust somewhere else then? Or does the grass only
take it in another way?

</details>

<details>
<summary>Hint 2: two that look as if</summary>

Two of them stand among the gusts and the ripples and do not belong there. One says how much
the slow swell lifts the gusts of this grass. The other says how much of a ripple this grass
adds.

</details>

<details>
<summary>Hint 3: the way of a setting</summary>

A member with its default. A range. A row in a table: that gives the slider, the flag and
the line in the log. A place in a block that the shader reads. Somebody who holds it inside
of its range. And for the grass's compute pass, which cannot read `FrameData`, a copy in
`GrassParameters`, as it has now.

</details>

<details>
<summary>Worked solution: thirteen, and where they go</summary>

**The first list.** Nine of the gusts: `frontSpeed`, `gustSpacing`, `gustJitter`,
`gustCrestLength`, `gustCrestBend`, `gustOccupancy`, `gustLengthMin`, `gustLengthMax`,
`frontSizeFloor`. And four of the ripples: `rippleSpacing`, `rippleJitter`,
`rippleOccupancy`, `rippleBaseline`.

The other nineteen stay with the grass: its spring, its lean, its blades, its shading, and
also `swellWeight` and `rippleStrength`.

**The size.** Thirteen floats are 52 bytes, so 64 with the three that fill them up. 448 + 64 = 512.

**The transfer.** No. How much of a ripple somebody takes is an answer. As a setting of the
wind it would be the same for all. The trees get a share of their own in section 2.

</details>

### The wind's side

Seven steps, all of them things that you know from the settings lesson. **The block** goes
into `SharedShaderTypes.h`, above the comment that begins with `/* Chapter 10: everything
that is the same for every draw in a frame.`:

```cpp
/* Chapter 56 section 1: where the wind's gust and ripple fronts are. Chapter 53 kept these thirteen numbers in the
   grass's own settings; the world wind publishes them now, so a tree reads the same fronts a blade does. FrameData
   holds one. std140: sixteen floats are 64 bytes in a block and in C++ alike. All zero is calm. */
struct WindFronts
{
    /* Gusts: where the big fronts are */
    float frontSpeed;        /*   0  how fast fronts travel, as a multiple of the wind speed */
    float gustSpacing;       /*   4  metres between gust fronts along the wind, before jitter */
    float gustJitter;        /*   8  how far a gust front moves off its slot, in spacings */
    float gustCrestLength;   /*  12  metres per cell of the noise that shapes a front along its crest */
    float gustCrestBend;     /*  16  how far a gust crest bends, in spacings */
    float gustOccupancy;     /*  20  share of a gust crest that carries a gust */
    float gustLengthMin;     /*  24  metres: the shortest push along the wind */
    float gustLengthMax;     /*  28  metres: the longest push, never shorter than the shortest */
    float frontSizeFloor;    /*  32  smallest size the size noise leaves an occupied front, both layers */
    /* Ripples: the small layer, so nothing is still */
    float rippleSpacing;     /*  36  metres between ripple fronts */
    float rippleJitter;      /*  40  how far a ripple front moves off its slot, in spacings */
    float rippleOccupancy;   /*  44  share of a ripple crest that carries a ripple */
    float rippleBaseline;    /*  48  share of its full size every ripple front keeps, even off its occupied stretch */
    float travelCorrectionX; /*  52  correction to the fronts' travel, in metres of travel: their frame moves by frontSpeed times it (Chapter 56 section 1); only the fronts read it, the wind's offset is untouched */
    float travelCorrectionY; /*  56 */
    float padding2;          /*  60  keeps the size a multiple of 16 */
};
```

(Two of the three spare numbers have a name already, `travelCorrectionX` and `Y`. They stay
0 until the end of this section.)

`FrameData` holds one at its end. This takes the place of the lines from below `windGust`
down to the `static_assert` with `sizeof(FrameData) == 448`. And below the assert for the
offset of `windGust` stands one more: `static_assert(offsetof(FrameData, windFronts) == 448,
"FrameData alignment drifted.");`

```cpp
    /* Chapter 56 section 1: where the wind's fronts are, published by the same owner. All zero is calm. */
    WindFronts windFronts;  /* 448  64 bytes */
};

#ifdef __cplusplus
    static_assert(sizeof(WindFronts) == 64, "WindFronts layout drifted.");
    static_assert(offsetof(WindFronts, gustSpacing) == 4 && offsetof(WindFronts, gustLengthMax) == 28 &&
                  offsetof(WindFronts, frontSizeFloor) == 32 && offsetof(WindFronts, rippleSpacing) == 36 &&
                  offsetof(WindFronts, rippleBaseline) == 48 && offsetof(WindFronts, padding2) == 60,
                  "WindFronts alignment drifted.");
    static_assert(sizeof(FrameData) == 512, "FrameData layout drifted.");
```

**The settings.** In `WorldWind.h` the first listing takes the place of the three lines from
`#include "PillowFort/ErrorReporting/InitializationResult.h"` to `#include <glm/glm.hpp>`.
The second one takes the place of everything from the line below `paused` down to the end of
`WorldWindState`:

```cpp
#include "PillowFort/DebugPanels/SettingRows.h"
#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "SharedShaderTypes.h"

#include <array>
#include <cmath>
#include <glm/glm.hpp>
#include <string>
#include <string_view>
```

```cpp
    // Chapter 56 section 1: where the fronts are. Chapter 53 kept these thirteen in the grass's settings, with these
    // defaults; every reader answers the same fronts now, each in its own way. Their names are shared::WindFronts'.
    // Gusts: where the big fronts are
    float frontSpeed      = 1.0f;    // how fast gust and ripple fronts travel, as a multiple of the wind speed
    float gustSpacing     = 17.0f;   // metres between gust fronts along the wind, before jitter
    float gustJitter      = 0.45f;   // how far a gust front moves off its slot, in spacings; 0 is a metronome
    float gustCrestLength = 16.0f;   // metres per cell of the noise that shapes a front along its crest
    float gustCrestBend   = 0.4f;    // how far a gust crest bends, in spacings
    float gustOccupancy   = 0.95f;   // share of a gust crest that carries a gust
    float gustLengthMin   = 3.0f;    // metres: the shortest push along the wind
    float gustLengthMax   = 6.0f;    // metres: the longest push (published as at least the minimum)
    float frontSizeFloor  = 0.15f;   // smallest size the size noise leaves an occupied front, both layers
    // Ripples: the small layer, so nothing is still
    float rippleSpacing   = 3.75f;   // metres between ripple fronts
    float rippleJitter    = 0.45f;   // how far a ripple front moves off its slot, in spacings
    float rippleOccupancy = 0.55f;   // share of a ripple crest that carries a ripple
    float rippleBaseline  = 0.2f;    // share of its full size every ripple front keeps, even off its occupied stretch
};

// What one frame publishes: FrameData's windDirection, windGust and windFronts, field for field. All zero is calm,
// and a reader treats a gust size below WorldWind::MIN_GUST_SIZE as calm instead of dividing by it.
struct WorldWindState
{
    glm::vec4 direction{ 0.0f };   // xy: the unit vector it blows along, world xz; zw: the gust offset, metres
    glm::vec4 gust{ 0.0f };        // x strength, y gust size in metres, z mean speed in m/s; w unused
    shared::WindFronts fronts{};   // Chapter 56 section 1: where the fronts are, held inside their ranges
};
```

**The rows.** Below `WorldWindState`, above the comment that begins with
`// One per demo, constructed by the demo`:

```cpp
// A slider's range, and the clamp Publish applies to what the panel (or a typed value) gives it: one home for both.
using WindRange = debug_panels::SettingRange;

// Chapter 56 section 1: the fronts' ranges, in the settings' order. Gust length min and max share one. Chapter 53 named
// them in the grass's header; they are the wind's now.
inline constexpr WindRange FRONT_SPEED_RANGE       { 0.3f, 2.0f };
inline constexpr WindRange GUST_SPACING_RANGE      { 6.0f, 60.0f };
inline constexpr WindRange GUST_JITTER_RANGE       { 0.0f, 0.45f };
inline constexpr WindRange GUST_CREST_LENGTH_RANGE { 4.0f, 80.0f };
inline constexpr WindRange GUST_CREST_BEND_RANGE   { 0.0f, 0.6f };
inline constexpr WindRange GUST_OCCUPANCY_RANGE    { 0.0f, 1.0f };
inline constexpr WindRange GUST_LENGTH_RANGE       { 0.5f, 30.0f };
inline constexpr WindRange FRONT_SIZE_FLOOR_RANGE  { 0.0f, 1.0f };
inline constexpr WindRange RIPPLE_SPACING_RANGE    { 2.0f, 12.0f };
inline constexpr WindRange RIPPLE_JITTER_RANGE     { 0.0f, 0.45f };
inline constexpr WindRange RIPPLE_OCCUPANCY_RANGE  { 0.0f, 1.0f };
inline constexpr WindRange RIPPLE_BASELINE_RANGE   { 0.0f, 1.0f };

// The run of rows one call draws: one per tree node under the wind panel's "Fronts".
enum WindFrontGroup : int
{
    WIND_FRONT_GUSTS, WIND_FRONT_RIPPLES
};

// The thirteen fronts by name, as Chapter 53's grass table held them: a row is the member's own name (stringized), the
// member, the field of shared::WindFronts it publishes into (named by the same token), its range, the decimals it prints
// with, its label and its group. Publish copies from it, the panel draws from it, `--wind-fronts <name>=<value>` looks a
// setting up in it, and the "Log values" line prints from it. Every row holds a typed value inside its range.
using WindFrontSetting = debug_panels::SettingRow<WorldWindSettings, shared::WindFronts, WindFrontGroup>;

// Designated, so a member added to the row later cannot shift the fields after it.
#define PF_WIND_FRONT_ROW(M, RANGE, DECIMALS, LABEL, GROUP) \
    { .name = #M, .member = &WorldWindSettings::M, .field = &shared::WindFronts::M, .range = RANGE, .decimals = DECIMALS, \
      .label = LABEL, .group = GROUP, .flags = debug_panels::SETTING_HOLDS }
inline constexpr auto WIND_FRONT_ROWS = std::to_array<WindFrontSetting>({
    // Gusts: where the big fronts are
    PF_WIND_FRONT_ROW(frontSpeed, FRONT_SPEED_RANGE, 2, "Front speed (x wind)", WIND_FRONT_GUSTS),
    PF_WIND_FRONT_ROW(gustSpacing, GUST_SPACING_RANGE, 1, "Gust spacing (m)", WIND_FRONT_GUSTS),
    PF_WIND_FRONT_ROW(gustJitter, GUST_JITTER_RANGE, 2, "Gust jitter (spacings)", WIND_FRONT_GUSTS),
    PF_WIND_FRONT_ROW(gustCrestLength, GUST_CREST_LENGTH_RANGE, 1, "Gust crest length (m)", WIND_FRONT_GUSTS),
    PF_WIND_FRONT_ROW(gustCrestBend, GUST_CREST_BEND_RANGE, 2, "Gust crest bend (spacings)", WIND_FRONT_GUSTS),
    PF_WIND_FRONT_ROW(gustOccupancy, GUST_OCCUPANCY_RANGE, 2, "Gust occupancy", WIND_FRONT_GUSTS),
    PF_WIND_FRONT_ROW(gustLengthMin, GUST_LENGTH_RANGE, 1, "Gust length min (m)", WIND_FRONT_GUSTS),
    PF_WIND_FRONT_ROW(gustLengthMax, GUST_LENGTH_RANGE, 1, "Gust length max (m)", WIND_FRONT_GUSTS),
    PF_WIND_FRONT_ROW(frontSizeFloor, FRONT_SIZE_FLOOR_RANGE, 2, "Front size floor", WIND_FRONT_GUSTS),
    // Ripples: the small layer
    PF_WIND_FRONT_ROW(rippleSpacing, RIPPLE_SPACING_RANGE, 2, "Ripple spacing (m)", WIND_FRONT_RIPPLES),
    PF_WIND_FRONT_ROW(rippleJitter, RIPPLE_JITTER_RANGE, 2, "Ripple jitter (spacings)", WIND_FRONT_RIPPLES),
    PF_WIND_FRONT_ROW(rippleOccupancy, RIPPLE_OCCUPANCY_RANGE, 2, "Ripple occupancy", WIND_FRONT_RIPPLES),
    PF_WIND_FRONT_ROW(rippleBaseline, RIPPLE_BASELINE_RANGE, 2, "Ripple baseline", WIND_FRONT_RIPPLES),
});
static_assert(WIND_FRONT_ROWS.size() == 13, "one row per front setting");
static_assert(debug_panels::settingRowsValid(WIND_FRONT_ROWS));
#undef PF_WIND_FRONT_ROW

// Applies "name=value" (`--wind-fronts`) to `settings`, the value clamped to the row's range. Fails and changes nothing, with
// a message that lists the valid names, when the name is unknown or the number malformed or not finite.
InitializationResult applyWindFronts(WorldWindSettings& settings, std::string_view assignment, float& used, bool& clamped);

// The "Log values" line for the fronts, without its log prefix: every front from the table, in order.
std::string windFrontsLine(const WorldWindSettings& settings);
```

**One clamp for all.** Until now the grass held a typed value inside of its range when it
filled its own block. A tree does not read that block. So the wind does it now, once, in
`Publish`, and everybody gets the same numbers. In `WorldWind.cpp`, with
`#include <algorithm>` above `#include <cmath>`, this goes below the line that sets
`m_state.gust`:

```cpp
    // Chapter 56 section 1: the fronts, each held inside its range here, once, so every reader gets the same values (the
    // grass held them at packing, the trees would otherwise read a typed value as it stands). The longest push is never
    // shorter than the shortest: it is held to its own range first, then to no less than the minimum as published.
    debug_panels::packSettingRows(WIND_FRONT_ROWS, m_settings, m_state.fronts, true);
    m_state.fronts.gustLengthMax = std::clamp(m_settings.gustLengthMax, m_state.fronts.gustLengthMin, GUST_LENGTH_RANGE.max);
```

**Work it out:** what does `std::clamp` make of a NaN? So what has to happen before?

<details>
<summary>Check your answer, and the code</summary>

A NaN. It is neither below the smallest nor above the largest, so nothing holds it.
`Configure` has to turn it away. In place of the statement that begins with
`const bool finite =`:

```cpp
    bool finite = std::isfinite(settings.towardDegrees) && std::isfinite(settings.speed) &&
                  std::isfinite(settings.strength) && std::isfinite(settings.gustSize) &&
                  std::isfinite(settings.turnRate);
    // Chapter 56 section 1: the thirteen fronts too. Publish holds each inside its range, but a NaN has no side to be held on.
    for (const WindFrontSetting& row : WIND_FRONT_ROWS) { finite = finite && std::isfinite(settings.*(row.member)); }
```

</details>

**The functions that walk over a table.** Chapter 53 wrote four of them for the grass: find
a row by its name, list all names, take `name=value`, and print them all. Now there is a
second table. So they become templates, in `SettingRows.h`. The first listing takes the
place of the four includes below `#pragma once`, and the second goes below
`packSettingRows`:

<details>
<summary>Both listings</summary>

```cpp
#include "PillowFort/ErrorReporting/InitializationResult.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
```

```cpp
// Chapter 56 section 1: the four walkers over any table of rows. Applying and printing need a float, so they fail on, or
// skip, a row that has none. Chapter 53 wrote them for the grass's one table,
// and the world wind's fronts are the second, so they take the table, the command-line option that names it ("--grass-response")
// and what a row is called in a message ("wind-response setting").

// The row of this name, or null.
template <class Settings, class Block, class Group, std::size_t Count>
const SettingRow<Settings, Block, Group>* findSettingRow(const std::array<SettingRow<Settings, Block, Group>, Count>& rows,
                                                         std::string_view name)
{
    const auto found = std::find_if(rows.begin(), rows.end(), [&](const SettingRow<Settings, Block, Group>& row) { return name == row.name; });
    return found != rows.end() ? &*found : nullptr;
}

// Every row's name, in table order, separated by ", ".
template <class Settings, class Block, class Group, std::size_t Count>
std::string settingRowNames(const std::array<SettingRow<Settings, Block, Group>, Count>& rows)
{
    std::string names;
    for (const SettingRow<Settings, Block, Group>& row : rows)
    {
        if (!names.empty()) { names += ", "; }
        names += row.name;
    }
    return names;
}

// Applies "name=value" to `settings`, the value clamped to the row's range. Fails, and changes nothing, with a message that
// names the problem and lists the valid names when the name is unknown or the number malformed or not finite. `used` is the
// value stored, and `clamped` is whether the range changed it.
template <class Settings, class Block, class Group, std::size_t Count>
InitializationResult applySettingAssignment(const std::array<SettingRow<Settings, Block, Group>, Count>& rows, Settings& settings,
                                            std::string_view option, std::string_view what, std::string_view assignment,
                                            float& used, bool& clamped)
{
    const std::size_t equals = assignment.find('=');
    const std::string_view name  = assignment.substr(0, equals);
    const std::string_view value = equals == std::string_view::npos ? std::string_view{} : assignment.substr(equals + 1);
    const SettingRow<Settings, Block, Group>* row = findSettingRow(rows, name);
    if (!row)
    {
        return InitializationResult::failure(std::format("{}: \"{}\" is not a {}. Valid names: {}.", option, name, what, settingRowNames(rows)));
    }
    if (row->member == nullptr)
    {
        return InitializationResult::failure(std::format("{}: \"{}\" is not a float setting, so it cannot be typed. Valid names: {}.",
                                                         option, row->name, settingRowNames(rows)));
    }
    float number = 0.0f;
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), number);
    if (equals != std::string_view::npos && error == std::errc::result_out_of_range)
    {
        return InitializationResult::failure(std::format("{}: \"{}\" is out of range for a number; got \"{}\". Valid names: {}.",
                                                         option, row->name, assignment, settingRowNames(rows)));
    }
    if (equals == std::string_view::npos || error != std::errc{} || end != value.data() + value.size() || !std::isfinite(number))
    {
        return InitializationResult::failure(std::format("{}: \"{}\" needs a finite number as name=value; got \"{}\". Valid names: {}.",
                                                         option, row->name, assignment, settingRowNames(rows)));
    }
    used    = std::clamp(number, row->range.min, row->range.max) + 0.0f;   // + 0.0f turns -0 into 0
    clamped = used != number;
    settings.*(row->member) = used;
    return InitializationResult::success();
}

// "<title> name=value name=value ...": every row from the table, in order, each with its own decimals.
template <class Settings, class Block, class Group, std::size_t Count>
std::string settingRowsLine(const std::array<SettingRow<Settings, Block, Group>, Count>& rows, std::string_view title,
                            const Settings& settings)
{
    std::string line(title);
    for (const SettingRow<Settings, Block, Group>& row : rows)
    {
        if (row.member == nullptr) { continue; }   // only a float row has a value to print
        line += std::format(" {}={:.{}f}", row.name, settings.*(row.member), row.decimals);
    }
    return line;
}
```

</details>

The wind has two short ones of its own, which hand its table on. In `WorldWind.cpp`, in
place of the comment line `// No slider clamps a typed value: Configure turns a bad one
away, and the demo puts the old one back.`:

```cpp
InitializationResult applyWindFronts(WorldWindSettings& settings, std::string_view assignment, float& used, bool& clamped)
{
    return debug_panels::applySettingAssignment(WIND_FRONT_ROWS, settings, "--wind-fronts", "wind-front setting", assignment, used, clamped);
}

std::string windFrontsLine(const WorldWindSettings& settings)
{
    return debug_panels::settingRowsLine(WIND_FRONT_ROWS, "Wind fronts:", settings);
}

// No slider clamps a typed value: Configure turns a bad one away, and the demo puts the old one back. Chapter 56 section 1:
// the fronts' rows hold a typed value inside their ranges, under a collapsed "Fronts" node.
```

**The panel.** In `drawWorldWindPanel`, below **Wind paused**:

```cpp
    if (ImGui::CollapsingHeader("Fronts"))
    {
        if (ImGui::TreeNode("Gusts"))
        {
            changed |= debug_panels::drawSettingRows(WIND_FRONT_ROWS, WIND_FRONT_GUSTS, settings);
            ImGui::TreePop();
        }
        if (ImGui::TreeNode("Ripples"))
        {
            changed |= debug_panels::drawSettingRows(WIND_FRONT_ROWS, WIND_FRONT_RIPPLES, settings);
            ImGui::TreePop();
        }
    }
```

And in `FrameData.h`, `applyWorldWind` copies the block with the rest, below the line for
`frame.windGust`:

```cpp
    frame.windFronts    = wind.fronts;   // Chapter 56 section 1: the fronts, with the wind that owns them
```

### Checkpoint 2: sliders that nobody listens to

Build, and start with `--demo Grass`. **Wind response** is open. Fold it up first, with a click
on its name. Then open **Wind**, **Fronts** and **Gusts**, and drag **Gust spacing (m)**.
Nothing happens. **Which slider moves the gusts apart, and why is it still there?** (Fold
**Fronts** up again before you try another one.)

<details>
<summary>Check your answer</summary>

The old one, in **Wind response**. There are two of each now. The wind publishes its
thirteen numbers, and nobody reads them. The grass still fills its block from its own.

(ImGui knows a slider by its name, and these two have the same name in the same window. With
both groups open it takes the two for one: you drag one, and both move. It puts a red frame
around both, too, with a message about a "conflicting ID". That is why one group had to be
folded up.)

</details>

### The grass gives them away

Now the grass loses its thirteen, and reads those of the wind. The arithmetic of its shader
does not change. The floats stay in `GrassParameters`, at the same places. Only somebody
else fills them.

<details>
<summary>In <code>GrassTypes.h</code> and <code>GrassField.h</code>: six edits</summary>

In `GrassTypes.h` two free numbers get a use, in place of `padding3` and `padding4`:

```cpp
    float travelCorrectionX; /* Chapter 56 section 1: the world wind's correction to the fronts' frame, metres of travel (the swell ignores it) */
    float travelCorrectionY;
```

In `GrassField.h`, from top to bottom. In `GrassSettings`, in place of the lines from `
// panel's "Wind response" section edits these.` down to `rippleBaseline`:

```cpp
    // panel's "Wind response" section edits these. Chapter 56 section 1: where the fronts are (thirteen of Chapter 53's
    // settings) is a fact of the island and lives in WorldWindSettings; what is left is how this grass answers them.
    // Answer: how this grass takes the fronts
    float     swellWeight      = 0.35f;  // how much the slow swell lifts and lowers the gusts and breathes the steady lean
    float     rippleStrength   = 0.2f;   // the ripples' answer as a share of a gust's
```

In place of the lines from `using WindRange =
debug_panels::SettingRange;` down to `RIPPLE_BASELINE_RANGE`:

```cpp
// Chapter 56 section 1: the fronts' ranges went with them, into WorldWind.h.
using vulkan_graphics::WindRange;

// The wind-response settings' ranges, in the settings' order.
inline constexpr WindRange SWELL_WEIGHT_RANGE        { 0.0f, 1.0f };
inline constexpr WindRange RIPPLE_STRENGTH_RANGE     { 0.0f, 0.6f };
```

In place of the one line in the enum, and of the comment line that begins with `// The
wind-response settings by name, in the panel's six tree nodes`. (The `};` and the empty line
between them stay.)

```cpp
    WIND_ANSWER, WIND_SPRING, WIND_LEAN, WIND_BLADES, WIND_SHADING, WIND_SHADING_LEGACY
};

// The wind-response settings by name, in the panel's tree nodes: the one place the names exist. A row is the
```

In `WIND_RESPONSE_SETTINGS`, in place of the rows from
`    // Gusts: where the big fronts are` down to the one for `rippleBaseline`. The count
below the table becomes 19: `static_assert(WIND_RESPONSE_SETTINGS.size() == 19, "one row per
wind-response setting");`

```cpp
    // Answer: how this grass takes the fronts (where they are is the world wind's, Chapter 56 section 1)
    PF_WIND_RESPONSE_ROW(swellWeight, SWELL_WEIGHT_RANGE, 2, "Swell weight", WIND_ANSWER),
    PF_WIND_RESPONSE_ROW(rippleStrength, RIPPLE_STRENGTH_RANGE, 2, "Ripple strength (x gust lean)", WIND_ANSWER),
```

And in place of the lines from
``// Applies "name=value" to `settings` `` down to the comment above `windResponseLine`:

```cpp
// Applies "name=value" (`--grass-response`) to `settings`, the value clamped to the row's range. Fails (and changes nothing) with a
// message that names the problem and lists the valid names when the name is unknown or the number malformed or not finite.
// `used` is the value stored; `clamped` is whether the range changed it. Chapter 56 section 1: the walker is
// debug_panels::applySettingAssignment, which the world wind's fronts use too.
InitializationResult applyWindResponse(GrassSettings& settings, std::string_view assignment, float& used, bool& clamped);

// The "Log values" line, without its log prefix: every wind-response setting from the table, then the world wind (the fronts
// have their own line, vulkan_graphics::windFrontsLine).
```

</details>

<details>
<summary>In <code>GrassField.cpp</code>: the templates, and a plain copy</summary>

This takes the place of everything from `// File scope, above PackParameters: the setting
held inside its slider's
range.` down to the empty line below the end of `packWindResponse`. (`PackParameters`
follows right behind.) The three helpers of Chapter 53 are gone. And who types the name of a
front behind `--grass-response` is told where it went:

```cpp
InitializationResult applyWindResponse(GrassSettings& settings, std::string_view assignment, float& used, bool& clamped)
{
    // Chapter 53's command line named the fronts here; they are the world wind's rows now (Chapter 56 section 1).
    const std::size_t equals = assignment.find('=');
    const std::string_view name = assignment.substr(0, equals);
    if (debug_panels::findSettingRow(WIND_FRONT_ROWS, name) != nullptr)
    {
        return InitializationResult::failure(std::format("--grass-response: '{}' is the world wind's now: use --wind-fronts {}=<value>", name, name));
    }
    return debug_panels::applySettingAssignment(WIND_RESPONSE_SETTINGS, settings, "--grass-response", "wind-response setting", assignment, used, clamped);
}

std::string windResponseLine(const GrassSettings& settings, const WorldWindSettings& wind)
{
    std::string line = debug_panels::settingRowsLine(WIND_RESPONSE_SETTINGS, "Wind response:", settings);
    line += std::format(" | world wind: speed={:.1f}m/s strength={:.2f} gustSize={:.1f}m", wind.speed, wind.strength, wind.gustSize);
    return line;
}

// File scope, above PackParameters: the 19 wind settings into their fields, each held inside its slider's range. The
// thirteen fronts are not among them (Chapter 56 section 1): the world wind publishes them already held inside their ranges,
// and PackParameters copies them from its state.
static void packWindResponse(const GrassSettings& settings, GrassParameters& parameters)
{
    debug_panels::packSettingRows(WIND_RESPONSE_SETTINGS, settings, parameters, true);
}

// File scope, above PackParameters: the world wind's fronts into the grass's block, a plain copy. The grass's compute pass
// cannot read FrameData (Chapter 42 section 1), so it keeps its own thirteen floats, at the same places as ever.
static void packWindFronts(const shared::WindFronts& fronts, GrassParameters& parameters)
{
    parameters.frontSpeed       = fronts.frontSpeed;
    parameters.gustSpacing      = fronts.gustSpacing;
    parameters.gustJitter       = fronts.gustJitter;
    parameters.gustCrestLength  = fronts.gustCrestLength;
    parameters.gustCrestBend    = fronts.gustCrestBend;
    parameters.gustOccupancy    = fronts.gustOccupancy;
    parameters.gustLengthMin    = fronts.gustLengthMin;
    parameters.gustLengthMax    = fronts.gustLengthMax;
    parameters.frontSizeFloor   = fronts.frontSizeFloor;
    parameters.rippleSpacing    = fronts.rippleSpacing;
    parameters.rippleJitter     = fronts.rippleJitter;
    parameters.rippleOccupancy  = fronts.rippleOccupancy;
    parameters.rippleBaseline   = fronts.rippleBaseline;
    parameters.travelCorrectionX = fronts.travelCorrectionX;   // Chapter 56 section 1: the fronts' frame pivots about the viewer
    parameters.travelCorrectionY = fronts.travelCorrectionY;
}
```

In `PackParameters`, below the line with `packWindResponse(settings, parameters);`:

```cpp
    packWindFronts(frame.wind.fronts, parameters);   // Chapter 56 section 1: where the fronts are
```

</details>

<details>
<summary>The panel, two setters, and the flag <code>--wind-fronts</code></summary>

In `GrassDemo.cpp`, in `drawWindResponse`, in place of the nodes **Gusts** and **Ripples**;
and below `Log::info(windResponseLine(settings, wind).c_str());`:

```cpp
    if (ImGui::TreeNode("Answer"))   // Chapter 56 section 1: the fronts themselves are the wind's, under Wind > Fronts
    {
        pf::debug_panels::drawSettingRows(WIND_RESPONSE_SETTINGS, WIND_ANSWER, settings);
        ImGui::TreePop();
    }
```

```cpp
                Log::info(windFrontsLine(wind).c_str());   // Chapter 56 section 1: where the fronts are, the wind's own
```

The Grass demo and Horizon each own a wind, so each gets a setter. The first goes below
`SetWindResponse` in `GrassDemo.h`, the second below `SetWindSpeed` in `HorizonDemo.h`:

```cpp
    // --wind-fronts name=value, already checked by Main (a bad one changes nothing): where this demo's world wind has its fronts.
    void SetWindFront(std::string_view assignment)
    {
        float used = 0.0f;
        bool clamped = false;
        (void)vulkan_graphics::applyWindFronts(m_windSettings, assignment, used, clamped);
    }
```

```cpp
    // --wind-fronts name=value, already checked by Main (a bad one changes nothing): where Horizon's world wind has its fronts.
    void SetWindFront(std::string_view assignment)
    {
        float used = 0.0f;
        bool clamped = false;
        (void)vulkan_graphics::applyWindFronts(m_windSettings, assignment, used, clamped);
    }
```

In `Main.cpp`, the first line of each pair is there already, and the second one is new. The
list, and where it is read:

```cpp
    std::vector<std::string>          grassResponse;         // --grass-response name=value, repeatable (Chapter 53)
    std::vector<std::string>          windFronts;            // --wind-fronts name=value, repeatable (Chapter 56): the Grass and Horizon demos' world wind
```

```cpp
        else if (key == "--grass-response") { settings.grassResponse.emplace_back(value); }
        else if (key == "--wind-fronts") { settings.windFronts.emplace_back(value); }
```

These two blocks take the place of the block that checks `settings.grassResponse`:

```cpp
    {
        // Checked against a scratch copy here; the Grass demo and Horizon's coast apply the same assignments to their own settings.
        demos::grass::GrassSettings scratch;
        for (const std::string& assignment : settings.grassResponse)
        {
            float used = 0.0f;
            bool clamped = false;
            if (auto result = demos::grass::applyWindResponse(scratch, assignment, used, clamped); !result)
            {
                Log::error(result.message());
                return 1;
            }
            if (clamped)
            {
                Log::warning(std::format("--grass-response {}: outside its range; using {}.", assignment, used).c_str());
            }
        }
    }
    {
        // Chapter 56 section 1: the thirteen fronts left the grass. They are the world wind's, and every demo that owns one takes
        // them; checked here against a scratch copy, as --grass-response is.
        vulkan_graphics::WorldWindSettings scratch;
        for (const std::string& assignment : settings.windFronts)
        {
            float used = 0.0f;
            bool clamped = false;
            if (auto result = vulkan_graphics::applyWindFronts(scratch, assignment, used, clamped); !result)
            {
                Log::error(result.message());
                return 1;
            }
            if (clamped)
            {
                Log::warning(std::format("--wind-fronts {}: outside its range; using {}.", assignment, used).c_str());
            }
        }
        if (scratch.gustLengthMax < scratch.gustLengthMin)
        {
            Log::warning(std::format("--wind-fronts: gustLengthMax {} is below gustLengthMin {}; the wind publishes {}.",
                                     scratch.gustLengthMax, scratch.gustLengthMin, scratch.gustLengthMin).c_str());
        }
    }
```

And both demos get the list:

```cpp
    for (const std::string& assignment : settings.grassResponse) { grassDemo.SetWindResponse(assignment); }
    for (const std::string& assignment : settings.windFronts) { grassDemo.SetWindFront(assignment); }
```

```cpp
    for (const std::string& assignment : settings.grassResponse) { horizonDemo.SetGrassWindResponse(assignment); }
    for (const std::string& assignment : settings.windFronts) { horizonDemo.SetWindFront(assignment); }
```

</details>

### Checkpoint 3: one meadow rolls, the other stands still

Build. Start `--demo Grass`: the sliders under **Fronts** move the gusts now.

Then start `--demo Horizon --horizon-view Coast --sky sun --msaa 4`. It is the same grass,
with the same code. But no gust comes. The blades lean a little and hardly stir, and that is
all. The compiler has said nothing, and validation says nothing.

**Work it out:** what is different at the coast? Look at how `CoastalArea::Prepare` makes
the wind that it hands to the grass.

<details>
<summary>Check your answer</summary>

It says `.wind = { data.windDirection, data.windGust
}`. That was the whole `WorldWindState`, as long as it had two members. Now it has three. In
C++ you may leave the last ones out, and then they are zero. Fronts with a size of zero are
no fronts.

</details>

`FrameData` has no `WorldWindState` to copy. So `Prepare` takes the state itself, and
whatever the wind gets later comes along by itself. In `CoastalArea.h`, in place of the
first line of its declaration:

```cpp
    // Chapter 56 section 1: `wind` is the demo's whole world wind as it publishes it, so the grass answers the same fronts as
    // everything else, and a field the wind gains later reaches it without another line here.
    InitializationResult Prepare(const RecordContext& frame, const shared::FrameData& data, const vulkan_graphics::WorldWindState& wind,
```

In `CoastalArea.cpp` the first line of its definition ends with `const shared::FrameData&
data, const vulkan_graphics::WorldWindState& wind,` now, and this takes the place of the
line with `.wind`:

```cpp
            .wind = wind,   // Chapter 42 section 1: Horizon's wind, as published; Chapter 56 section 1: the whole state, fronts too
```

In `HorizonDemo.cpp` the call of `m_coastal.Prepare` hands over `m_wind.State()`, behind
`frameData`.

### Your tests follow

Four of your tests hold numbers that are not true any more. And one of them compares with
code that no longer exists.

> **Jump:** the settings lesson kept a copy of your old code, `SettingsByHand.h`, and
> compared the rows with it. This chapter changes these very settings, so there is nothing
> left to compare with. The copy goes. From now on the test looks at the tables themselves:
> each row has the name of its member, a range and a group, and the fronts stand in the
> order of the block.

<details>
<summary><code>SettingRowsTests.cpp</code>, <code>premake5.lua</code>, and the copy that goes</summary>

If the comment above `#define PF_TEST_STAGE` in your `SettingRowsTests.cpp` does not name
Chapter 56, your file is an older one. Fetch the new one: `git checkout reference-main --
Tests/TutorialHarness/SettingRowsTests.cpp`. Then set its stage:

```cpp
#define PF_TEST_STAGE 4   // raised in sections 3, 5 and 6 of the lesson, and in section 1 of Chapter 56
```

In `premake5.lua`, in place of the first five lines of its project, from the comment to `files`:

```lua
    -- The settings lesson's supplied test: what the rows pack, draw, type into and keep, then Chapter 56's row tables.
    project "TutorialSettingRowsTests"
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/SettingRowsTests.cpp" }
```

And delete `Tests/TutorialHarness/SettingsByHand.h`.

</details>

<details>
<summary><code>GrassWindTests.cpp</code>: thirteen rows fewer</summary>

Below `using pf::vulkan_graphics::WorldWindSettings;`:

```cpp
using pf::vulkan_graphics::applyWindFronts;
using pf::vulkan_graphics::windFrontsLine;
```

In place of the last three lines of the comment above `size_t offsetOf(float
GrassSettings::* member)`:

```cpp
// cannot disagree; what a hand-kept list would add is the order. GrassSettings keeps the 19 floats contiguous in group
// order (2 answer, 4 spring, 5 lean, 4 blades, 4 shading), so the check is that consecutive rows' offsets rise by exactly 4
// bytes. The other 13 of Chapter 53's 32 are the world wind's since Chapter 56 section 1; their rows are SettingRowsTests'.
```

In place of everything from `// The "Log values" output (after its "[INFO] "
prefix)` down to the empty line above `void checkNameTable()`:

```cpp
// The "Log values" output (after its "[INFO] " prefix) for default GrassSettings under the Grass demo's default world wind
// (GrassDemo.h: 5.5 m/s, strength 0.6, gust size 10 m), recorded when Chapter 56 section 1 moved the fronts out of the table.
const char* const EXPECTED_DEFAULT_LINE =
    "Wind response: swellWeight=0.35 rippleStrength=0.20 springFrequency=0.80 springDamping=0.20 springSpread=0.15 "
    "tipLag=0.25 steadyLean=0.350 gustLean=1.500 dragKnee=9.0 leanLimit=0.80 impostorLean=1.20 bladeLagSpread=0.10 "
    "bladeFlutter=0.010 crosswindShrink=0.60 swingStraighten=0.70 gustBrightness=0.40 layLight=2.00 rootRoughness=1.50 "
    "farHighlight=0.50 | world wind: speed=5.5m/s strength=0.60 gustSize=10.0m";

// The second line "Log values" prints, from the world wind's own table: the 13 fronts at Chapter 53's defaults.
const char* const EXPECTED_FRONTS_LINE =
    "Wind fronts: frontSpeed=1.00 gustSpacing=17.0 gustJitter=0.45 gustCrestLength=16.0 gustCrestBend=0.40 gustOccupancy=0.95 "
    "gustLengthMin=3.0 gustLengthMax=6.0 frontSizeFloor=0.15 rippleSpacing=3.75 rippleJitter=0.45 rippleOccupancy=0.55 "
    "rippleBaseline=0.20";
```

In `checkNameTable`, in place of everything from `    GrassSettings edited;` down to the
line in `EXPECTED_BOUNDS` that begins with `        { "rippleBaseline",`. (The empty line
above `// Each row's range` goes, too.)

```cpp
    // Chapter 56 section 1: the fronts are the world wind's, so the gustJitter checks run through its table and `--wind-fronts`.
    const std::string frontsLine = windFrontsLine(WorldWindSettings{});
    if (frontsLine != EXPECTED_FRONTS_LINE) { std::cout << "      got: " << frontsLine << '\n'; }
    check(frontsLine == EXPECTED_FRONTS_LINE, "the \"Log values\" fronts line for the default world wind is byte-identical to the recorded output");

    WorldWindSettings edited;
    float used = -1.0f;
    bool clamped = true;
    const auto applied = applyWindFronts(edited, "gustJitter=0", used, clamped);
    const std::string editedLine = windFrontsLine(edited);
    check(static_cast<bool>(applied) && used == 0.0f && !clamped && editedLine.find(" gustJitter=0.00 ") != std::string::npos,
          "gustJitter=0 through the fronts' lookup shows gustJitter=0.00 in the line");

    WorldWindSettings over;
    check(static_cast<bool>(applyWindFronts(over, "gustJitter=5", used, clamped)) && clamped && used == 0.45f && over.gustJitter == 0.45f,
          "a front value past the range is clamped to it and reported");
    GrassSettings grassOver;
    check(static_cast<bool>(applyWindResponse(grassOver, "swellWeight=5", used, clamped)) && clamped && used == 1.0f && grassOver.swellWeight == 1.0f,
          "a grass value past the range is clamped to it and reported");
    GrassSettings bad;
    WorldWindSettings badFronts;
    const auto unknown = applyWindResponse(bad, "nosuch=1", used, clamped);
    const auto unknownFront = applyWindFronts(badFronts, "nosuch=1", used, clamped);
    const auto malformed = applyWindFronts(badFronts, "gustJitter=abc", used, clamped);
    const auto missing = applyWindFronts(badFronts, "gustJitter", used, clamped);
    check(!unknown && std::string(unknown.message()).find("swellWeight") != std::string::npos && std::string(unknown.message()).find("--grass-response") != std::string::npos &&
          !unknownFront && std::string(unknownFront.message()).find("frontSpeed") != std::string::npos && std::string(unknownFront.message()).find("--wind-fronts") != std::string::npos &&
          !malformed && !missing && badFronts.gustJitter == WorldWindSettings{}.gustJitter,
          "an unknown name or malformed number fails, lists that table's names, and changes nothing");
    // Chapter 53's printed control names a front; it is the world wind's row now, and the message says where it went.
    const auto movedFront = applyWindResponse(bad, "gustJitter=0", used, clamped);
    check(!movedFront && std::string(movedFront.message()).find("world wind's now: use --wind-fronts gustJitter=") != std::string::npos,
          "--grass-response gustJitter=0 fails and says to use --wind-fronts");

    // Edge cases: each must fail with a message and leave the settings alone.
    const char* const BAD_ASSIGNMENTS[] = { "gustJitter=nan", "gustJitter=inf", "gustJitter=", "=1", "gustJitter=1x", " gustJitter=1", "gustJitter= 1" };
    bool edgeFailuresHold = true;
    for (const char* assignment : BAD_ASSIGNMENTS)
    {
        WorldWindSettings untouched;
        const auto result = applyWindFronts(untouched, assignment, used, clamped);
        const bool held = !result && !std::string(result.message()).empty() && untouched.gustJitter == WorldWindSettings{}.gustJitter;
        if (!held) { std::cout << "      bad assignment not refused cleanly: " << assignment << '\n'; }
        edgeFailuresHold = edgeFailuresHold && held;
    }
    check(edgeFailuresHold, "nan, inf, an empty value, an empty name, trailing text and stray spaces all fail and change nothing");
    // Each row's range: a huge value stores its max, a hugely negative one its min, against a hand-written list.
    struct Bounds { const char* name; float min; float max; };
    const Bounds EXPECTED_BOUNDS[] = {
        { "swellWeight", SWELL_WEIGHT_RANGE.min, SWELL_WEIGHT_RANGE.max }, { "rippleStrength", RIPPLE_STRENGTH_RANGE.min, RIPPLE_STRENGTH_RANGE.max },
        { "springFrequency", SPRING_FREQUENCY_RANGE.min, SPRING_FREQUENCY_RANGE.max },
```

</details>

<details>
<summary><code>WorldWindTests.cpp</code> and <code>RendererConvergenceTests.cpp</code>: 512 bytes</summary>

In `WorldWindTests.cpp`, in place of the six lines from
`// The state is FrameData's two wind vectors` down to the `static_assert` on
`WorldWindState`, and in place of the line that sets `grassFrame.wind`:

```cpp
// The state is FrameData's two wind vectors and its thirteen fronts, field for field, so applyWorldWind is three copies.
static_assert(sizeof(shared::FrameData) == 512, "FrameData must be 512 bytes from Chapter 56 section 1.");
static_assert(offsetof(shared::FrameData, windDirection) == 416 && offsetof(shared::FrameData, windGust) == 432,
              "The wind must be appended after Chapter 51's atmosphere.");
static_assert(sizeof(WorldWindState) == 96 && offsetof(WorldWindState, gust) == 16 && offsetof(WorldWindState, fronts) == 32,
              "WorldWindState must mirror FrameData's windDirection, windGust and windFronts.");
```

```cpp
        grassFrame.wind = wind.State();   // as CoastalArea::Prepare takes it: the whole state, fronts too
```

In `RendererConvergenceTests.cpp`, in place of the two lines that begin with
`check(sizeof(frame) == 448`:

```cpp
            check(sizeof(frame) == 512 && frame.haze == glm::vec4(0.0f) && frame.hazeSky == 0,
                  "FAIL: FrameData is 512 bytes (haze, wind and fronts) and its haze is off by default");
```

</details>

### Checkpoint 4: the same picture

A file is gone, so generate again. Build the game in Release, and look at the coast: the
gusts are back. But are they the *same* ones? Let both programs save one frame, the one that
you kept and the new one, and compare the files:

```powershell
& ..\SandboxGame-before-56\SandboxGame.exe `
    --demo Horizon --horizon-view Coast --sky off --msaa 4 `
    --width 1600 --height 900 --fixed-dt 0.016666667 --frames 120 --capture-output coast-before-56.bmp
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view Coast --sky off --msaa 4 `
    --width 1600 --height 900 --fixed-dt 0.016666667 --frames 120 --capture-output coast-56-1.bmp
Get-FileHash coast-before-56.bmp, coast-56-1.bmp
```

Both have the same hash (on an RTX 5090). If yours differ in a few pixels, that is the
grass. It is drawn in the order in which the atomics of your graphics card hand out the
places, and Chapter 42, section 1 says how to judge that.

**Try it:** `--demo Grass --wind-fronts gustJitter=0` makes a metronome of the wind. And
with the old flag, `--grass-response gustJitter=0`, the program stops and tells you where
that setting is now.

(Your four tests have their turn at the next checkpoint, together with a new one.)

### When the wind turns

Chapter 53 named something that its wind cannot do ([section 7](RollingWindSeen.md#7-what-this-wind-does-not-do-yet)). Look at it now, because
with trees it would be much worse. Take the program that you kept, at the coast. At frame 180
the wind turns by a half, at 30 degrees a second. (At 60 frames a second that is after three
seconds.)

```powershell
& ..\SandboxGame-before-56\SandboxGame.exe --demo Horizon --horizon-view Coast --sky sun --msaa 4 `
    --wind-turn-at 180 --wind-turn-to 90
```

For six seconds the whole meadow shivers. The blades no longer swing. They jump from frame
to frame. Then the wind has turned, and the gusts roll again.

The fronts stand still on a map of their own, and that map rides with the wind. The shader
works out where on the map a clump stands, and calls it `frontFrame`:
`xz - frontSpeed * windTravel`. How far it has come, `windTravel`, is a point on the island,
and at the start of the program this point is where the world has its origin. The coast is
2.6 km from there.

**Work it out:** the wind turns by a small angle *dθ*. Then the whole map turns, about that
point. How far does the pattern move at a place that is *D* metres away from it? Put the
numbers in: 2,574 m and 30 degrees a second, which is 0.524 radians. The gusts are 17 m
apart.

<details>
<summary>Check your answer</summary>

By *D · dθ*. That is 2,574 · 0.524 = 1,350 m in a second, or 79 gusts a second. No blade can
follow that.

To turn more slowly is no cure. The point travels with the wind, for as long as the program
runs, and gets farther and farther away.

</details>

<a id="ch56-turn-about-you"></a>

### Attempt CH56-turn-about-you: let the pattern turn where you stand

If the map has to turn, it should turn about *you*. Then the pattern stands still at your
feet, and moves the less the nearer it is.

Let *F* be the point where the map begins, *p* the place where the camera stands, and *dθ*
the angle by which the wind turns from one picture to the next.

- Where must *F* go, so that the grass at *p* does not notice?
- *F* is `frontSpeed` · (the way that the wind has come). That way is also what the slow
  swell goes by, and from section 7 on the clouds. So nobody may touch it. What can you add
  to it instead, for the fronts alone? Work out this **correction** *C*.
- When does *C* change, and when does it not? Is there a moment when it goes back to 0?

**Acceptance:** Checkpoint 5. The supplied test asks two members of `WorldWind`:
`SetPivot(glm::vec2)`, which a demo calls in every frame, and `TravelCorrection()`.

**Transfer:** a tree stands 300 m away from you. How far does the pattern still move there
in one frame, at 60 frames a second?

<details>
<summary>Hint 1: a turn about a point</summary>

To turn a point *F* about *p*: take the arrow from *F* to *p*, turn it, and go back along it
from *p*. So *F'* = *p* − R(*dθ*) · (*p* − *F*).

</details>

<details>
<summary>Hint 2: from the point to the correction</summary>

The map begins at `frontSpeed` · (travel + *C*). You know where that has to be. Solve for *C*.

</details>

<details>
<summary>Hint 3: whose angle?</summary>

The shaders read the direction as two floats, and those are what the pattern really turns
by. So take *dθ* from the old and the new published direction, and not from the setting in
degrees.

</details>

<details>
<summary>Worked solution: a correction that only a turn changes</summary>

*F'* = *p* − R(*dθ*)(*p* − *F*), and *C* = *F'* / `frontSpeed` − travel.

It changes only in a frame in which the wind turns, and nobody ever sets it back to 0. So
from now on the fronts have a past: where they are depends on the turns that there have
been. Chapter 53 had said that a cure would need this.

One function makes the two floats of a direction, for `Advance` and for `Publish`. In
`WorldWind.cpp`, below `shortestTurnDegrees`:

```cpp
// File scope, above the namespace block. The floats Publish writes for a blows-toward angle.
static glm::vec2 publishedAlong(float towardDegrees)
{
    const float toward = glm::radians(towardDegrees);
    return glm::vec2{ std::sin(toward), -std::cos(toward) };
}
```

In `Advance`, between the line that sets `m_towardDegrees` and `Publish();`:

```cpp
    // Chapter 56 section 1: when the published direction turned this frame and a pivot is set, turn the fronts' frame about the
    // pivot by the same angle, so a foot at the pivot does not move through the pattern and one D away sweeps D x dtheta. The
    // angle is read from the old and the new published vectors in double (a front's reader sees exactly those floats). With
    // no turn, or no pivot, the correction is left as it was: 0 unless a turn has moved it.
    const glm::vec2 oldAlong{ m_state.direction.x, m_state.direction.y };
    const glm::vec2 newAlong = publishedAlong(m_towardDegrees);
    if (m_hasPivot && newAlong != oldAlong && m_state.fronts.frontSpeed > 0.0f)
    {
        const double cross  = static_cast<double>(oldAlong.x) * newAlong.y - static_cast<double>(oldAlong.y) * newAlong.x;
        const double dot    = static_cast<double>(oldAlong.x) * newAlong.x + static_cast<double>(oldAlong.y) * newAlong.y;
        const double dtheta = std::atan2(cross, dot);
        const double c      = std::cos(dtheta);
        const double s      = std::sin(dtheta);
        const double speed  = static_cast<double>(m_state.fronts.frontSpeed);
        const glm::dvec2 origin = speed * (m_offset + m_travelCorrection);   // F, with this frame's travel already in the offset
        const glm::dvec2 arm    = m_pivot - origin;
        const glm::dvec2 turned{ c * arm.x - s * arm.y, s * arm.x + c * arm.y };
        const glm::dvec2 moved  = m_pivot - turned;                          // F'
        m_travelCorrection      = moved / speed - m_offset;
    }
    if (m_hasPendingPivot) { m_pivot = m_pendingPivot; m_hasPivot = true; }   // the pivot of the next turn step
```

In `Publish`, `const glm::vec2 along = publishedAlong(m_towardDegrees);` takes the place of
the two lines that work out `toward` and `along`. And below the line for `gustLengthMax`:

```cpp
    m_state.fronts.travelCorrectionX = static_cast<float>(m_travelCorrection.x);   // Chapter 56 section 1: only the fronts read it
    m_state.fronts.travelCorrectionY = static_cast<float>(m_travelCorrection.y);
```

In `WorldWind.h`, below `State()`, and below `m_offset`:

```cpp
    // Chapter 56 section 1: where the viewer stands (world x and z). A demo calls it each frame before Advance; never called,
    // there is no pivot. It takes effect from the next Advance on (this frame's turn step uses the pivot of the frame before),
    // so moving it changes no published value on the frame it moves. When the published direction turns, the fronts' frame
    // turns about it, so the pattern does not sweep past the viewer. A non-finite xz is ignored: nothing resets the
    // correction, so one NaN would stay in every reader's fronts for the rest of the run.
    void                     SetPivot(glm::vec2 xz)
    {
        if (!std::isfinite(xz.x) || !std::isfinite(xz.y)) { return; }
        m_pendingPivot    = glm::dvec2(xz);
        m_hasPendingPivot = true;
    }
    // The correction to the fronts' origin, in metres of travel: the fronts sit at frontSpeed * (travel + correction).
    // 0 at construction; Configure leaves it as it is (it never resets the offset either); nothing else resets it.
    glm::dvec2               TravelCorrection() const { return m_travelCorrection; }
```

```cpp
    glm::dvec2        m_travelCorrection{ 0.0 };   // Chapter 56 section 1: read only by the fronts, published as fronts.travelCorrection
    glm::dvec2        m_pivot{ 0.0 };
    glm::dvec2        m_pendingPivot{ 0.0 };
    bool              m_hasPivot        = false;
    bool              m_hasPendingPivot = false;
```

(A place that you hand over counts only from the next frame on. So when you only walk,
nothing changes. And a NaN is turned away here, because it would never go away again.)

Both demos hand over their camera, in `Update`, above `m_wind.Advance(input.deltaSeconds);`:

```cpp
    m_wind.SetPivot({ m_cameraTransform.translation.x, m_cameraTransform.translation.z });   // Chapter 56 section 1: the fronts pivot about the viewer
```

And in `GrassGenerateKernel.glsl` the line that begins with `vec2  frontFrame =` becomes:

```glsl
    vec2  frontFrame = xz - grass.frontSpeed * (windTravel + vec2(grass.travelCorrectionX, grass.travelCorrectionY));   // the frame the fronts keep still in (Chapter 56 section 1: the swell keeps windTravel)
```

**The transfer.** Half a degree in a frame is 0.0087 radians, times 300 m: 2.6 m. The gusts
are 3 to 6 m long. So out there the pattern jumps by about half a gust, sixty times a
second, and a tree still trembles a little. Section 8 comes back to it.

</details>

### The supplied test

`Tests/TutorialHarness/PlantWindTests.cpp` goes with you through the whole chapter. It needs
no graphics card and opens no window. It is compiled in stages, one for each section. Fetch
it, and set it to the first:

```powershell
git checkout reference-main -- Tests/TutorialHarness/PlantWindTests.cpp
```

```cpp
#define PF_TEST_STAGE 1   // raised in each section of Chapter 56
```

Stage 1 looks at three things: whether the wind itself holds each of the thirteen numbers in
its range, whether the 720 bytes of the grass are the old ones, and whether a turn leaves
the place where you stand alone.

Its project goes into `premake5.lua`, below the one for `TutorialGrassWindTests`:

```lua
    project "TutorialPlantWindTests"   -- Chapter 56: the plants' wind, on the CPU, one stage per section
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/PlantWindTests.cpp" }
        includedirs { "Vendor/GLFW/include" }   -- GrassField.h reaches GlfwWindow.h through Demo.h
        links { "PillowFortEngine", "GLFW", "ImGui", "TinyUSDZ" }
```

### Checkpoint 5: bands that turn where they stand

Generate, build the game, build the five tests in Debug, and run them:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Release /p:Platform=x64 /t:SandboxGame
if ($LASTEXITCODE -ne 0) { throw 'The game build failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 '/t:TutorialPlantWindTests;TutorialSettingRowsTests;TutorialGrassWindTests;TutorialWorldWindTests;TutorialRendererConvergenceTests'
if ($LASTEXITCODE -ne 0) { throw 'The test build failed.' }
foreach ($test in 'PlantWind', 'SettingRows', 'GrassWind', 'WorldWind', 'RendererConvergence')
{
    & ".\Build\Artifacts\Debug\Tutorial${test}Tests\Tutorial${test}Tests.exe"
    if ($LASTEXITCODE -ne 0) { throw "Tutorial${test}Tests failed." }
}
```

The new one ends with `PASS: plant wind, stage 1 (26 checks)`, the one of the settings
lesson with `PASS: settings rows, stage 4 (138 checks)`, and the other three with a line
that begins with `PASS:`.

Then turn the wind once more, with the command from "When the wind turns" and your new
program. The bands turn where they stand, and the blades go on swinging. (Measured in a
window of 1280 × 720: before, the grass jumped by up to 9 pixels from picture to picture,
and now by at most 2.)

**Break it, to see that the test looks:** in `Advance`, write `-s` for the two `s` in the
line with `turned`. Now the map turns the wrong way round. Several checks fail. **Which one
says most plainly what is wrong?** Then put it back.

<details>
<summary>Check your answer</summary>

Five of the 26 fail. The plainest comes twice, once for a calm and once for a wind:

```text
FAIL: across a turn the pivot's along and across coordinates do not move
```

The place where you stand has moved on the map. That is just what must not happen.

</details>

---

The gusts belong to the island now. And still only the grass answers them.

Next in this chapter: [Section 2 — A tree bends from its foot](EverythingBendsATree.md).
