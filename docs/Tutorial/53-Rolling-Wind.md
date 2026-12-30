# 53 — Rolling Wind

> **The finished program.** You type this chapter into it, as it was on the day before. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Chapter 53's pages:** **1. Part 1 — A lean that answers** · [2. Part 2 — Fronts that travel](RollingWindFronts.md) · [3. Part 3 — Seeing the wind](RollingWindSeen.md).

**Goal:** gusts that roll over the grass. A gust comes across the meadow as a line, and each
clump goes over, swings back past where it stood, and comes to rest. From far away you see
it as a band of light.

*Ghost of Tsushima* has a wind like this. Bill Rockenbeck's [GDC 2021 talk](https://www.gdcvault.com/play/1027350/Blowing-from-the-West-Simulating) describes it:
a field of wind moves over the world, and every blade reads it where it stands. The swing
back is not in the talk. It comes from real stalks: wheat in a gust goes over, swings back,
and rings a few times, about a second apart.

### Checkpoint route

| Checkpoint | What you do | What you find out |
| --- | --- | --- |
| 1, start of section 1 | Run the grass as Chapter 42 left it, and play with three sliders | What this lean can do, and what it never does |
| 2, section 2 | Two groups of settings, and one line for now | One slider moves the whole field, and three things are wrong |
| 3, section 2, after the first attempt | A lean that comes from the speed of the wind | Something odd happens close to you |
| 4, section 2, after the second attempt | Blades that turn about their roots | Grass that leans and stands still, and four tests |
| 5, end of section 2 | Two flags for the command line | Where the lean stops |
| 6, end of section 3 | A spring, in one function | The swing back, in numbers |
| [7, end of section 4](RollingWindFronts.md#checkpoint-7-first-a-machine-then-a-wind) | Gusts as lines that travel | First a machine, then a wind |
| [8, end of section 5](RollingWindFronts.md#checkpoint-8-what-each-of-them-is-for) | Small gusts, a slow swell, neighbors that differ | What each of them is for |
| [9, section 6](RollingWindSeen.md#checkpoint-9-what-is-wrong-far-away) | Light that follows the lean | The grass far away is wrong |
| [10, section 6](RollingWindSeen.md#checkpoint-10-a-band-of-light) | The three lines that were missing | A band of light crosses the field |
| [11, end of section 6](RollingWindSeen.md#checkpoint-11-a-test-for-what-you-cannot-see) | A test that is supplied | It finds what no picture shows |

**Form:** typed into your tree from its own text. Every line that changes is printed. One test is
supplied.

**Before you start.** The finished program has this chapter in it already. Go back to the
day before it. In your `reference-main` folder: `git switch -c my-53 359f34f`, then
`.\GenerateProjects.bat --tutorial-tests`. Commit what you have typed, and
`git switch reference-main` brings you back afterwards. Read on here and not in that folder:
the guide in it is of that day, too. (The sliders of that day let a typed `nan` through. The
finished program's do not.)

**GPU idea:** a compute pass that keeps nothing from one frame to the next can still show a
motion that has a past. How, is the question of section 1. And one header is compiled as C++
and as GLSL, so that a test on the CPU checks the same functions that the graphics card
runs.

**Read after:** [Chapter 42](42-One-Wind.md), and the clumps of Chapters 46 to 48. Chapter 43 does not
need this chapter.

**ROADMAP:** step 21+ — the `Grass` demo grows. The coast of `Horizon` draws the same grass,
so it gets this wind, too. The checkpoints look only at the Grass demo.

**Module:** `pf::demos::grass`. In `GrassSettings` 32 settings take the place of Chapter 27's three.
`GrassParameters` grows from 592 to 720 bytes, at its end.

**Math:** a curve that rises and then flattens, a soft limit, a turn about an axis (section 2). A
damped spring (section 3). Pushes that add up (sections 3 and 4).

**Prerequisites:**

- [Chapter 42](42-One-Wind.md): the one wind of the demo
  ([section 1](42-One-Wind.md#1-four-winds-in-one-frame)), and how far it has blown,
  `windDirection.zw` ([section 2](42-One-Wind.md#2-a-wind-that-turns-without-jumping)).
- [Chapter 27, section 2](27-Grass-Look.md#2-wind): the field of gusts, `gustStrength`, and the Wind
  view.
- [Chapter 26, section 3](26-Grass-GPU-Generation.md#3-the-generation-pass): the compute pass that
  makes the grass anew in every frame, and its block of numbers, `GrassParameters`.
- [Chapter 25, section 6](25-Grass-Blades.md#6-the-curve): a blade's curve, and its points `p0` to
  `p3`.
- [Chapter 47, section 4](47-Grass-Representation-Handover.md#4-animate-derived-data): how a clump
  leans today, and what a blade's `representation` and a clump's `windFade` hold.
- [Chapter 46](46-Capturing-Grass-Clumps.md) and
  [Chapter 48, section 7](48-Grass-In-The-Coastal-Pipeline.md#7-author-a-source-you-can-aggregate):
  clumps far away as pictures on cards, and the patches that they come in.
- [Chapter 39, section 1](39-Plants.md#1-a-tree-is-branches-on-branches): an arrow turned about an axis.
- For checkpoint 6: the *x64 Native Tools Command Prompt for VS 2022*, where `cl` is on the path.

<details>
<summary>Where the code goes: every file that this chapter changes</summary>

| File | What happens there |
| --- | --- |
| `Shaders/Grass/GrassTypes.h` | The new fields of `GrassParameters`, group by group. Section 2: two smallest values that three shaders share, and the comments of the records |
| **New:** `Shaders/Grass/GrassWindSource.h` | Section 2: the drag curve and the soft stop. Section 3: the spring. Section 4: the fronts. C++ and GLSL both compile it |
| `Shaders/Grass/GrassGenerateKernel.glsl` | Section 2: the steady lean, in place of the gust field. Section 4: the fronts. Section 5: ripples, swell, and what neighbors differ by |
| `Source/PillowFort/Demos/Grass/GrassField.h`, `Source/PillowFort/Demos/Grass/GrassField.cpp` | The settings, their ranges and their names, group by group. Section 2: the frame around them, and the two functions that read the names |
| `Source/PillowFort/Demos/Grass/GrassDemo.h`, `Source/PillowFort/Demos/Grass/GrassDemo.cpp` | The sliders, group by group. Section 2: a stronger wind, and what the two flags call |
| `Source/PillowFort/Demos/Horizon/CoastalArea.h`, `Source/PillowFort/Demos/Horizon/HorizonDemo.h`, `Source/SandboxGame/Main.cpp` | Section 2: the flags `--wind-speed` and `--grass-response`. Section 4: one warning |
| `Shaders/Grass/GrassVertexKernel.glsl` | Section 2: a blade turns about its root. Section 4: a delay of its own |
| `Shaders/Grass/GrassFragmentKernel.glsl` | Section 2: the normal takes the new angles. Section 6: the light |
| `Shaders/Grass/GrassClumpSource.h`, `Shaders/Grass/GrassClumpRuntime.glsl` | Section 2: the turn itself, and an upright blade. Section 6: the lean of a card |
| `Shaders/Grass/GrassLandscapeSource.h`, `Tests/TutorialHarness/GrassClumpTests.cpp` | Section 2: a function that nobody calls any more, and the line that tested it, go |
| `premake5.lua`, `Tests/TutorialHarness/GrassWindTests.cpp` | Section 6: the supplied test and its project |

</details>

Two files are new, one in section 2 and one in section 6. After each of them run
`.\GenerateProjects.bat --tutorial-tests` again. A new function or block gets one blank line
above it and one below, like its neighbors. A line that joins a row of others stands right
against them.

---

# Part 1 — A lean that answers (sections 1–3)

## 1. A lean with no history

### Checkpoint 1: what this lean never does

"Build" on these pages always means this line, in PowerShell, at the root of your folder. Close the
program before you do it:

```powershell
& "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Release /p:Platform=x64 /t:SandboxGame
```

Build, and run the Grass demo close to the ground:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --sky sun --msaa 4 --grass-view grazing
```

The wind blows away from you, and a little to the right. Open **Wind** in the panel, and set
**Blows toward** to 90. Now it blows from left to right, and you see the grass lean from the side.
(Do this whenever you look from here. The flags `--wind-turn-at 2 --wind-turn-to 90` do it, too.)

Three sliders at the end of that group say how a clump takes the wind. **Watch one clump while you
move two of them,** and then the speed of the wind:

1. Set **Sway amount** to 0. A gust comes, and goes. What does the clump do when it has gone?
2. Set **Sway amount** back to 0.06, and **Gust lean** to 0. What still moves?
3. Set **Gust lean** back to 0.35, and **Mean speed (m/s)** to 0. Does the grass come to rest?

<details>
<summary>Check your answers</summary>

1. It goes back to where it was, and stops there. It follows the gust up and down, but it
   never swings past.
2. Every clump rocks, on a clock of its own, and harder where the gusts are strong. But
   nothing pushes it.
3. No. The gusts stand still now, but the clock does not ask the wind.

</details>

Set the speed back to 3, and look at the same wind from above. In the Wind view blue is calm, and
pink is a gust:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --sky sun --msaa 4 --grass-view aerial --grass-debug-view wind
```

Soft spots drift over the field, at 3 m/s. **Work it out:** a spot is about 15 m across. How
long does it take to pass over a clump? Would you call that a push?

<details>
<summary>Check your answer</summary>

5 seconds. That is a slow swell and not a push. A push lets go at some point, and this never does.

</details>

**Keep this build,** because you will want to compare. A program finds its shaders beside
itself, so the copy runs where it is. The second line must print `True`:

```powershell
Copy-Item -Recurse .\Build\Artifacts\Release\SandboxGame ..\SandboxGame-before-53
```

```powershell
Test-Path ..\SandboxGame-before-53\SandboxGame.exe
```

Why can this grass not swing? Chapter 27 made the lean as it made a color: out of a value.
It takes the strength of the gust where the clump stands, times **Gust lean**, and adds a
sine of the time, times **Sway amount**. Both know where the clump is and what time it is.
But neither knows what happened a second ago, so neither can know that a push has ended.

> **Jump:** from here on, the lean is not the value of a field. It is an *answer*. The wind
> pushes, and the clump answers like a spring. What it does now depends on the pushes that
> came before, and not only on the one that is there now.

<a id="ch53-forcing"></a>

### Attempt CH53-forcing: what must push the grass

You only need paper. Let every clump be a spring. Pull it to one side and let go, and it
swings 0.8 times a second. What should push it?

- The first idea is the field that you have: its strength where the clump stands. Try it
  with the wind of this chapter, 5.5 m/s and gusts 10 m across. Chapter 27 adds a second
  noise to it, 2.03 times as fine. How long does a hump of the coarse one take to pass over
  a clump, and how long one of the fine one? To which of the two does the spring answer
  most?
- A second clump stands three metres farther downwind. What does it do at the same moment?
- When does a spring swing back past where it stood? So what must a push be like?
- Now let the gusts be lines across the wind, which travel with it. The compute pass
  remembers nothing from the last frame. What must a clump know, to find its lean in this
  one?

**Acceptance:** a time for each of the two noises, and the delay between the two clumps as a
share of one swing. For the other two questions a sentence each.

**Transfer:** the compute pass could keep the lean of every clump, and move it on a little in each
frame. What would that take, and what would it cost?

<details>
<summary>Hint 1: what a spring likes</summary>

A spring follows a slow push, and hardly notices a very fast one. But a push that comes in
its own rhythm makes it swing more and more. And a noise goes up *and* down: a hump and a
dip are one beat. So double your two times, and compare them with the time of one swing.

</details>

<details>
<summary>Hint 2: letting go</summary>

Push a child on a swing, and hold the swing there. It does not come back while you hold it. Is there
anything in a noise that lets go?

</details>

<details>
<summary>Hint 3: no memory</summary>

Nobody has to remember when something happened if it can be worked out. A line travels at a
speed that you know. What does its place tell you?

</details>

<details>
<summary>Worked solution: pushes that begin and end</summary>

**The field.** A hump of the coarse noise takes 10 / 5.5 = 1.8 s to pass. The fine one is 10
/ 2.03 = 4.9 m across, and takes 0.9 s. With the dip behind it that makes a beat of 3.6 s,
and one of 1.8 s. One swing of the spring takes 1 / 0.8 = 1.25 s, so it is the fine noise
that comes near it. The spring picks that out, and rings with it all the time, whether a
gust passes or not.

**The second clump** gets the same push 3 / 5.5 = 0.55 s later. That is 0.44 of a swing, so it does
nearly the opposite. The meadow does not roll. It trembles all over.

**The push** must begin, and it must end, because a spring swings back only when you let go of it.

**What a clump must know** is how long ago each line passed over it. A line travels at a
known speed, so the place of the clump is enough for that. And for a spring there is a
formula: if a push began so many seconds ago, how far does it lean? Section 3 has it. And
several pushes add up, so nothing has to be kept.

Such a line is called a **front** from here on. A clump farther downwind meets it later, and swings
later. So the swing travels with the front.

**The transfer.** The pass writes its clumps into a list, in the order in which the threads
come (Chapter 26, section 4). In the next frame a clump has another place in that list, or
none. So the lean needs a home of its own: a buffer with a place for every clump of the
whole field, seen or not, and all of it must be brought up to date in every frame.

</details>

So this is the plan. A steady wind leans the grass by some angle (section 2). Every front
that has passed adds a push that began and ended, and the clump answers it like a spring
(sections 3 and 4). After that come the small unrest between two fronts (section 5), and the
light (section 6).

---

## 2. A steady wind, and a blade that stays whole

First a wind without gusts. It leans the grass by some angle, and the grass stands still.
When that is right, there is something that a gust can push.

There are two questions. How far does a wind of a given speed lean the grass? And how does a
blade lean without getting longer or shorter? The settings come first, because both answers
need them.

### Six places for a setting, typed once

This chapter has 32 settings in six groups: **Gusts** 10, **Ripples** 5, **Spring** 4, **Lean** 5,
**Blades** 4, **Wind shading** 4. Each group comes whole, in the section that reads it first.
[A table on the last page](RollingWindSeen.md#the-32-wind-response-settings) has them all. And every
setting stands in six places:

1. **A field of `GrassParameters`**, in `GrassTypes.h`. This is what the shaders read. C++
   and GLSL include the same file, so the two cannot disagree about it.
2. **A member of `GrassSettings`**, in `GrassField.h`, with its default. This is what the
   panel changes.
3. **A `WindRange`**, in `GrassField.h`: from where to where its slider goes.
4. **A row of `WIND_RESPONSE_SETTINGS`**, in `GrassField.h`: its name, for the log and for
   the command line.
5. **A line of `PackParameters`**, in `GrassField.cpp`. It copies the member into the field,
   and keeps it inside its range.
6. **A slider**, in `GrassDemo.cpp`.

You type all six by hand, as for every setting so far. (A [later lesson](SettingsAsRows.md) makes one
row of them.)

**Work it out:** the slider does not leave its range. Why does `PackParameters` hold the
number inside it once more?

<details>
<summary>Check your answer</summary>

A setting can also come from the command line, at the end of this section. And the shaders divide by
some of these numbers. So everything that goes to the graphics card has to pass through one gate.

</details>

In all six places the groups stand in one order: Gusts, Ripples, Spring, Lean, Blades, Wind
shading. You begin with **Lean** and **Blades**, and later ones go above and below them. (In
`PackParameters` this is not a matter of taste. C++ takes the names in
`{ .a = ..., .b = ... }` only in the order of the struct.)

First the frame around all groups, file by file.

**`GrassTypes.h`.** Chapter 27's three settings go, and paddings keep their places, so that nothing
behind them moves. In place of the six lines from `windSpeed` to `swayAmount`:

```glsl
    float windSpeed;        /* m/s, the world wind's mean speed: the drag curve, and the fronts at frontSpeed times it */
    float windStrength;     /* 0..1, the world wind's gust strength: how much harder a gust blows than the mean
                               (sets the gust lean's span) and how much the steady lean breathes */
    float gustScale;        /* metres, the world wind's gust size; here it only sizes the swell (SWELL_CELLS_PER_GUST times it) */
    float padding3;         /* free: keeps clumpSize at 424 */
    float padding4;         /* free: keeps clumpSize at 424 */
    float padding5;         /* free: keeps clumpSize at 424 */
```

New fields go to the end of the struct, after the line with `sampleCount`:

```glsl
    /* Chapter 53: the grass's answer to the wind, appended so every offset above is unchanged. Gusts and ripples are fronts
       that travel downwind; each clump answers each front like a damped spring, in closed form. */
```

And in place of the eleven asserts about `GrassParameters`:

```cpp
    static_assert(sizeof(GrassParameters) == 628, "GrassParameters layout drifted.");
    static_assert(offsetof(GrassParameters, debugView) == 64, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, sourceLayout) == 68, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, frustumPlanes) == 80, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, tileSize) == 224, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, surfaceModel) == 268, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, occlusionViewProjection) == 272, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, dryColor) == 352, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, windDirection) == 368, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, windSpeed) == 400, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, gustScale) == 408, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, clumpSize) == 424, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, clumpLod) == 496, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, sampleCount) == 588, "GrassParameters alignment drifted.");
```

(628 bytes are the old 592 and nine floats. Sections 4, 5 and 6 raise that number.)

**`GrassField.h`.** In place of the comment above `struct GrassSettings`:

```cpp
// What the panel edits (Chapter 25 section 2, grown in Chapters 26, 27 and 53). CPU state: it survives Teardown and Setup.
```

In the struct, after `dryColor`, a comment of Chapter 27 and three members go: `gustLean`,
`swayFrequency` and `swayAmount`. In their place:

```cpp
    // Chapter 53: the grass's answer to the wind (the wind itself is the demo's WorldWind, Chapter 42 section 1). Gusts and
    // ripples are fronts that travel downwind; each clump answers each front like a damped spring, in closed form. The
    // panel's "Wind response" section edits these.
    // Chapter 27, continued
```

The settings of all groups will stand between the third and the fourth of these lines.
(`gustLean` comes back under the same name, but it will mean something else. So delete the
old one.)

After the struct, above the comment that begins `// What the GPU reported for a frame`:

```cpp
// A slider's range, and the clamp PackParameters applies to what the panel (or a typed value) gives it: one home for both.
struct WindRange { float min, max; };

// The wind-response settings' ranges, in the settings' order. Gust length min and max share one.
```

and below that, after a blank line:

```cpp
// The wind-response settings by name, in GrassSettings' six groups: the one place the names exist. `--grass-response
// <name>=<value>` looks a setting up here, and the panel's "Log values" line prints from here (same order, same decimals).
// A row is the member's own name (stringized, so it cannot drift), the member, its range and the decimals it prints with.
struct WindResponseSetting
{
    const char*          name;
    float GrassSettings::* member;
    WindRange            range;
    int                  decimals;
};

#define PF_WIND_RESPONSE_ROW(member, range, decimals) { #member, &GrassSettings::member, range, decimals }
inline constexpr auto WIND_RESPONSE_SETTINGS = std::to_array<WindResponseSetting>({
});
static_assert(WIND_RESPONSE_SETTINGS.size() == 9, "one row per wind-response setting");
#undef PF_WIND_RESPONSE_ROW
```

The ranges will go between the two, under the comment that ends `share one.` A row holds the
name of a member, a pointer to it, its range, and how many decimals the log shows. The macro
makes the name out of the member itself (`#member`), so nobody can misspell it. An array
without rows does not compile, so wait with the build until both groups are in.

**`GrassField.cpp`.** Above `PackParameters`, inside the namespace:

```cpp
// File scope, above PackParameters: the setting held inside its slider's range.
static float clampTo(float value, WindRange range)
{
    return std::clamp(value, range.min, range.max);
}
```

In `PackParameters`, delete the lines that begin with `.gustLean`, `.swayFrequency` and
`.swayAmount`. After its last line, `.sampleCount`, add:

```cpp
        // Chapter 53: the wind response
```

**`GrassDemo.h`.** This chapter wants a wind that moves the grass, 5.5 m/s with gusts of 10
m. In place of `m_windSettings` and its comment:

```cpp
    // Chapter 42 section 1: the demo's one wind. The panel edits the settings; Update hands them to the owner, which keeps
    // the last good ones. Chapter 53: 5.5 m/s and 10 m.
    vulkan_graphics::WorldWindSettings m_windSettings{ .towardDegrees = 20.0f, .speed = 5.5f,
                                                       .strength = 0.6f, .gustSize = 10.0f };
```

**`GrassDemo.cpp`.** After `using namespace vulkan_graphics;`:

```cpp
// One wind-response slider: its range is the one PackParameters clamps to, and a typed value stays inside it.
static void windSlider(const char* label, float* value, WindRange range, const char* format)
{
    pf::debug_panels::sliderFloat(label, value, range.min, range.max, format, ImGuiSliderFlags_AlwaysClamp);
}
```

and in `drawGrassPanel`, in place of the whole **Wind** block:

```cpp
        if (ImGui::CollapsingHeader("Wind"))
        {
            drawWorldWindPanel(wind);   // Chapter 42 section 1: the wind; the blades' response is in "Wind response"
        }

        // One node per group, in GrassSettings' order, each listing its settings in that order, as the log line does.
        if (ImGui::CollapsingHeader("Wind response", ImGuiTreeNodeFlags_DefaultOpen))
        {
            if (ImGui::Button("Log values"))
            {
                Log::info(windResponseLine(settings, wind).c_str());
            }
        }
```

Each group gets a node there, between the `{` and the button.

### The Lean group arrives

These five say how far the grass goes over. You will move `steadyLean` and `leanLimit` here,
`impostorLean` once, and `gustLean` from section 4 on. Until then its slider does nothing.

**1.** In `GrassTypes.h`, under the comment that ends `in closed form. */`:

```glsl
    /* Lean: how far the grass goes over */
    float steadyLean;      /* radians the mean wind leans a blade at the drag curve's full bend */
    float gustLean;        /* radians a full gust's answer adds, per unit of drag-curve rise from mean to gust speed */
    float dragKnee;        /* m/s: the wind speed at which the drag curve has bent a blade half way */
    float leanLimit;       /* radians where the lean's soft stop sits (1.15 at most, so tips stay above horizontal) */
    float impostorLean;    /* the clump impostors' lean as a multiple of the tip's */
```

**2.** In `GrassSettings`, under the comment that ends `edits these.`:

```cpp
    // Lean: how far the grass goes over
    float     steadyLean       = 0.35f;  // radians the mean wind leans a blade at the drag curve's full bend
    float     gustLean         = 1.5f;   // radians a full gust's answer adds, per unit of drag-curve rise from mean to gust speed
    float     dragKnee         = 9.0f;   // m/s: the wind speed at which the drag curve has bent a blade half way
    float     leanLimit        = 0.8f;   // radians where the lean's soft stop sits (1.15 at most, so tips stay above horizontal)
    float     impostorLean     = 1.2f;   // the clump impostors' lean as a multiple of the tip's
```

**3.** In `GrassField.h`, under the comment that ends `share one.`:

```cpp
inline constexpr WindRange STEADY_LEAN_RANGE         { 0.0f, 1.2f };
inline constexpr WindRange GUST_LEAN_RANGE           { 0.0f, 3.0f };
inline constexpr WindRange DRAG_KNEE_RANGE           { 3.0f, 20.0f };
inline constexpr WindRange LEAN_LIMIT_RANGE          { 0.3f, 1.15f };
inline constexpr WindRange IMPOSTOR_LEAN_RANGE       { 0.2f, 2.0f };
```

**4.** In `WIND_RESPONSE_SETTINGS`, under its first line:

```cpp
    // Lean: how far the grass goes over
    PF_WIND_RESPONSE_ROW(steadyLean,      STEADY_LEAN_RANGE,       3),
    PF_WIND_RESPONSE_ROW(gustLean,        GUST_LEAN_RANGE,         3),
    PF_WIND_RESPONSE_ROW(dragKnee,        DRAG_KNEE_RANGE,         1),
    PF_WIND_RESPONSE_ROW(leanLimit,       LEAN_LIMIT_RANGE,        2),
    PF_WIND_RESPONSE_ROW(impostorLean,    IMPOSTOR_LEAN_RANGE,     2),
```

**5.** In `PackParameters`, under `// Chapter 53: the wind response`:

```cpp
        // Lean
        .steadyLean      = clampTo(settings.steadyLean, STEADY_LEAN_RANGE),
        .gustLean        = clampTo(settings.gustLean, GUST_LEAN_RANGE),
        .dragKnee        = clampTo(settings.dragKnee, DRAG_KNEE_RANGE),
        .leanLimit       = clampTo(settings.leanLimit, LEAN_LIMIT_RANGE),
        .impostorLean    = clampTo(settings.impostorLean, IMPOSTOR_LEAN_RANGE),
```

**6.** In `drawGrassPanel`, under the `{` of **Wind response**, with a blank line after it:

```cpp
            if (ImGui::TreeNode("Lean"))
            {
                windSlider("Steady lean (rad)", &settings.steadyLean, STEADY_LEAN_RANGE, "%.3f");
                windSlider("Gust lean (rad)", &settings.gustLean, GUST_LEAN_RANGE, "%.3f");
                windSlider("Drag knee (m/s)", &settings.dragKnee, DRAG_KNEE_RANGE, "%.1f");
                windSlider("Lean limit (rad)", &settings.leanLimit, LEAN_LIMIT_RANGE, "%.2f");
                windSlider("Impostor lean (x tip lean)", &settings.impostorLean, IMPOSTOR_LEAN_RANGE, "%.2f");
                ImGui::TreePop();
            }
```

### The Blades group arrives

These four are about one blade against the next: how easily it gives way, how it flutters, how it
stands while it swings. The defaults are good. You will move them only to see what they do.
(`bladeLagSpread` does nothing before section 4.)

**1.** In `GrassTypes.h`, under the line with `impostorLean`:

```glsl
    /* Blades: one blade against the next */
    float bladeLagSpread;  /* seconds: how much later one blade of a clump answers than another (saturates at the tip lag) */
    float bladeFlutter;    /* a blade's own flutter, radians at full load */
    float crosswindShrink; /* share of a blade's crosswind tilt given up under full load */
    float swingStraighten; /* share of its authored tilt a blade gives up at the biggest swing, either way */
```

**2.** In `GrassSettings`, under the line with `impostorLean`:

```cpp
    // Blades: one blade against the next
    float     bladeLagSpread   = 0.10f;  // seconds: how much later one blade of a clump answers than another (saturates at the tip lag)
    float     bladeFlutter     = 0.01f;  // a blade's own flutter, radians at full load
    float     crosswindShrink  = 0.6f;   // share of a blade's crosswind tilt given up under full load
    float     swingStraighten  = 0.7f;   // share of its authored tilt a blade gives up at the biggest swing, either way
```

**3.** In `GrassField.h`, under the definition of `IMPOSTOR_LEAN_RANGE`:

```cpp
inline constexpr WindRange BLADE_LAG_SPREAD_RANGE    { 0.0f, 0.3f };
inline constexpr WindRange BLADE_FLUTTER_RANGE       { 0.0f, 0.2f };
inline constexpr WindRange CROSSWIND_SHRINK_RANGE    { 0.0f, 1.0f };
inline constexpr WindRange SWING_STRAIGHTEN_RANGE    { 0.0f, 1.0f };
```

**4.** In `WIND_RESPONSE_SETTINGS`, under the row with `impostorLean`:

```cpp
    // Blades: one blade against the next
    PF_WIND_RESPONSE_ROW(bladeLagSpread,  BLADE_LAG_SPREAD_RANGE,  2),
    PF_WIND_RESPONSE_ROW(bladeFlutter,    BLADE_FLUTTER_RANGE,     3),
    PF_WIND_RESPONSE_ROW(crosswindShrink, CROSSWIND_SHRINK_RANGE,  2),
    PF_WIND_RESPONSE_ROW(swingStraighten, SWING_STRAIGHTEN_RANGE,  2),
```

**5.** In `PackParameters`, under the line with `.impostorLean`:

```cpp
        // Blades
        .bladeLagSpread  = clampTo(settings.bladeLagSpread, BLADE_LAG_SPREAD_RANGE),
        .bladeFlutter    = clampTo(settings.bladeFlutter, BLADE_FLUTTER_RANGE),
        .crosswindShrink = clampTo(settings.crosswindShrink, CROSSWIND_SHRINK_RANGE),
        .swingStraighten = clampTo(settings.swingStraighten, SWING_STRAIGHTEN_RANGE),
```

**6.** In `drawGrassPanel`, after the **Lean** node and its blank line, again with a blank
line after it:

```cpp
            if (ImGui::TreeNode("Blades"))
            {
                windSlider("Blade lag spread (s)", &settings.bladeLagSpread, BLADE_LAG_SPREAD_RANGE, "%.2f");
                windSlider("Blade flutter (rad)", &settings.bladeFlutter, BLADE_FLUTTER_RANGE, "%.3f");
                windSlider("Crosswind shrink", &settings.crosswindShrink, CROSSWIND_SHRINK_RANGE, "%.2f");
                windSlider("Straighten in a swing", &settings.swingStraighten, SWING_STRAIGHTEN_RANGE, "%.2f");
                ImGui::TreePop();
            }
```

### A name for every setting

Two functions read the table. `applyWindResponse` takes `name=value`, and sets that setting.
`windResponseLine` makes the line that the button **Log values** prints. In `GrassField.h`, after
`#include <span>`:

```cpp
#include <string>
#include <string_view>
```

and under `#undef PF_WIND_RESPONSE_ROW`:

```cpp

// Applies "name=value" to `settings`, the value clamped to the row's range. Fails (and changes nothing) with a message that
// names the problem and lists the valid names when the name is unknown or the number malformed or not finite. `used`
// is the value stored; `clamped` is whether the range changed it.
InitializationResult applyWindResponse(GrassSettings& settings, std::string_view assignment, float& used, bool& clamped);

// The "Log values" line, without its log prefix: every wind-response setting from the table, then the world wind.
std::string windResponseLine(const GrassSettings& settings, const vulkan_graphics::WorldWindSettings& wind);
```

In `GrassField.cpp`, after `#include <bit>`:

```cpp
#include <charconv>
```

and between `clampTo` and `PackParameters`:

```cpp
static const WindResponseSetting* findWindResponseSetting(std::string_view name)
{
    const auto found = std::find_if(WIND_RESPONSE_SETTINGS.begin(), WIND_RESPONSE_SETTINGS.end(),
                                    [&](const WindResponseSetting& row) { return name == row.name; });
    return found != WIND_RESPONSE_SETTINGS.end() ? &*found : nullptr;
}

static std::string windResponseNames()
{
    std::string names;
    for (const WindResponseSetting& row : WIND_RESPONSE_SETTINGS)
    {
        if (!names.empty()) { names += ", "; }
        names += row.name;
    }
    return names;
}

InitializationResult applyWindResponse(GrassSettings& settings, std::string_view assignment, float& used, bool& clamped)
{
    const size_t equals = assignment.find('=');
    const std::string_view name  = assignment.substr(0, equals);
    const std::string_view value = equals == std::string_view::npos ? std::string_view{} : assignment.substr(equals + 1);
    const WindResponseSetting* row = findWindResponseSetting(name);
    if (!row)
    {
        return InitializationResult::failure(std::format("--grass-response: \"{}\" is not a wind-response setting. Valid names: {}.",
                                                         name, windResponseNames()));
    }
    float number = 0.0f;
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), number);
    if (equals != std::string_view::npos && error == std::errc::result_out_of_range)
    {
        return InitializationResult::failure(std::format("--grass-response: \"{}\" is out of range for a number; got \"{}\". Valid names: {}.",
                                                         row->name, assignment, windResponseNames()));
    }
    if (equals == std::string_view::npos || error != std::errc{} || end != value.data() + value.size() || !std::isfinite(number))
    {
        return InitializationResult::failure(std::format("--grass-response: \"{}\" needs a finite number as name=value; got \"{}\". Valid names: {}.",
                                                         row->name, assignment, windResponseNames()));
    }
    used    = std::clamp(number, row->range.min, row->range.max) + 0.0f;   // + 0.0f turns -0 into 0
    clamped = used != number;
    settings.*(row->member) = used;
    return InitializationResult::success();
}

std::string windResponseLine(const GrassSettings& settings, const WorldWindSettings& wind)
{
    std::string line = "Wind response:";
    for (const WindResponseSetting& row : WIND_RESPONSE_SETTINGS)
    {
        line += std::format(" {}={:.{}f}", row.name, settings.*(row.member), row.decimals);
    }
    line += std::format(" | world wind: speed={:.1f}m/s strength={:.2f} gustSize={:.1f}m", wind.speed, wind.strength, wind.gustSize);
    return line;
}
```

`std::from_chars` tells where it stopped reading. So `1.5x` is a mistake here, and not 1.5.

### Checkpoint 2: one slider for the whole field

One shader still asks for settings that are gone, so give it a line for now. In
`GrassGenerateKernel.glsl`, in `main`, a statement of two lines begins with
`float lean = clamp(`. Put `float lean = grass.steadyLean;` in its place.

Build, and look from close to the ground, as in checkpoint 1. Below **Wind** there is a new
header, **Wind response**. Open **Lean** in it, and move **Steady lean (rad)**: the whole
field goes with it. That is the first of the 32.

But three things are wrong with this grass. **Find them:**

1. Move **Mean speed (m/s)** from 0 to 30.
2. Set **Steady lean (rad)** to its end, 1.2. How many degrees is that? And what if a gust adds as
   much again?
3. Leave it there, and look at one tuft. How long are its blades?

<details>
<summary>Check your answers</summary>

1. The grass does not care. It leans as far in a calm as in a storm.
2. 1.2 rad are 69 degrees. Twice that is 138: the grass would grow into the ground. Nothing
   stops it.
3. Some are too long, and others are stumps. Chapter 47's lean moves every point downwind by
   the same rule, whichever way the blade stood before. So one that leaned with the wind
   grows, up to 1.4 times, and one that leaned against it shrinks to less than a third.

</details>

The next attempt repairs the first two, and the one after it the third. Set **Steady lean
(rad)** back to 0.35.

<a id="ch53-steady-lean"></a>

### Attempt CH53-steady-lean: from a wind speed to a lean

**Predict** first. The strongest storm bends this grass by 0.35 rad, and a wind of 9 m/s
half as far. How far does it lean at 5.5 m/s? And at 11 m/s: twice as far as that, four
times as far, or something else?

Then write two functions. Both get the whole block of numbers, because C++ has no global `grass`.

- `float dragBend(GrassParameters grass, float windSpeed)` says how far a wind bends the
  grass, from 0 to 1. The push of a wind grows with the square of its speed. But a bent
  blade offers it less, so the farther it is bent, the less it is pushed. In a calm the
  result is 0, at `grass.dragKnee` one half, and it never gets past 1.
- `float softLimit(GrassParameters grass, float lean)` is the stop. It lets a small lean
  through nearly unchanged. A large one comes close to `grass.leanLimit`, but never gets
  past it, on either side. There must be no corner, because a plain `min` would cut the top
  off every swing.
- One of the tests fills in only the fields that it knows, and leaves all of these at 0.
  What may not happen then?

**Acceptance:** on paper, `dragBend` gives 0 in a calm, 0.5 at the knee, and 0.8 at twice the knee.
After that, checkpoint 3.

**Transfer:** `L * tanh(x / L)` is a soft stop, too. Compare it with yours at half the limit, and at
the limit. Which one leaves a swing more to itself? And what do both give if limit and lean are 0?

<details>
<summary>Hint 1: a push that takes itself back</summary>

Call the push *p*: the speed over the knee, squared. At the knee *p* is 1, and the bend one half. At
twice the knee *p* is 4, and the bend 0.8. Which fraction does that?

</details>

<details>
<summary>Hint 2: a divisor that wakes up late</summary>

Divide the lean by something that is 1 as long as the lean is small, and that grows as the lean does
when it is large. A high power can do that, because it is tiny below 1, and takes over above it.

</details>

<details>
<summary>Hint 3: zeros</summary>

Whatever you divide by gets a smallest value, with `max(..., ...)`. Give each smallest value a name.

</details>

<details>
<summary>Worked solution: <code>dragBend</code> and <code>softLimit</code></summary>

**The bend** is *p* / (1 + *p*), with *p* = (speed / knee)². At 5.5 m/s *p* is 0.373, and
the bend is 0.373 / 1.373 = 0.272. So the grass leans by 0.35 × 0.272 = 0.095 rad, or 5.5
degrees. At 11 m/s the push is four times as large, 1.494. But the bend is only 0.599, and
the lean 0.21 rad, or 12 degrees. That is 2.2 times as far.

**The soft stop** divides the lean *x* by the fourth root of 1 + (*x* / *L*)⁴. At half the
limit it takes away 1.5 %, and at the limit it leaves 84 %. Far beyond, the result comes as
close to *L* as you like. And a fourth power has no sign, so it works the same on both
sides.

Both stand in a new file, `Shaders/Grass/GrassWindSource.h`. Take it over as it is, because
sections 3 and 4 put more into it:

```cpp
///========================================================
/// @author Gary Yang
/// @brief Chapter 53's wind response, shared by the grass generation kernel and its CPU tests
/// @copyright (C) Gary 2026
///========================================================
#ifndef PF_GRASS_WIND_SOURCE_H
#define PF_GRASS_WIND_SOURCE_H
#include "GrassClumpSource.h"

#ifdef __cplusplus
#include <cmath>
namespace pf::demos::grass
{
using std::cos;
using std::exp;
using std::floor;
using std::sin;
using std::sqrt;
// GLSL gets pcgHash from Random.glsl; the CPU has the same hash as grassClumpHash.
inline uint pcgHash(uint value)
{
    return grassClumpHash(value);
}
#define PF_WIND_FUNCTION inline
#else
#include "Random.glsl"
#define PF_WIND_FUNCTION
#endif

// Guards for a zero-filled parameter block (the generation probe)
const float MIN_FRONT_SPEED      = 0.05f;  // metres per second
const float MIN_DAMPING          = 0.02f;  // damping ratio, lowest and highest
const float MAX_DAMPING          = 0.95f;
const float MIN_FRONT_METRES     = 1.0f;   // spacing and crest length, metres
const float MIN_LEAN_LIMIT       = 0.05f;  // radians

// Chapter 53: how far a wind of speed windSpeed bends grass, 0..1. Drag grows as the speed squared and a bent blade
// slips out of the flow, so the bend saturates.
PF_WIND_FUNCTION float dragBend(GrassParameters grass, float windSpeed)
{
    float knee     = max(grass.dragKnee, GRASS_MIN_DRAG_KNEE);   // the knee is a knob, guarded like the others
    float pressure = (windSpeed / knee) * (windSpeed / knee);
    return pressure / (1.0f + pressure);
}

// The soft stop on the lean: nearly the lean itself below the limit, leaning no further past it.
PF_WIND_FUNCTION float softLimit(GrassParameters grass, float lean)
{
    float ratio = lean / max(grass.leanLimit, MIN_LEAN_LIMIT);   // guarded like the other knobs
    ratio *= ratio;
    return lean / sqrt(sqrt(1.0f + ratio * ratio));
}

#undef PF_WIND_FUNCTION
#ifdef __cplusplus
}
#endif
#endif
```

- `PF_WIND_FUNCTION` is `inline` in C++, and nothing in GLSL.
- The lines with `using` give C++ the names that GLSL knows without them. `pcgHash` is the hash of
  Chapter 46 under its GLSL name. Most of this waits for sections 3 and 4.
- Every number ends in `f`. Without it, C++ would work in `double`.
- The five guards are the outermost values that the formulas can still work with. This
  section needs only the last one, and the smallest knee, which comes below in
  `GrassTypes.h`.

**The transfer.** At half the limit, tanh takes away 7.6 %, and at the limit it leaves 76 %.
The fourth root takes 1.5 % and leaves 84 %, so it leaves a swing to itself nearly up to the
stop. With a limit of 0 both divide 0 by 0, and the guard is needed either way.

</details>

### The lean, in the shader that makes the grass

Now the grass has to use them. First two numbers that three shaders share. They go into
`GrassTypes.h`, above the comment `/* One blade.`:

```glsl
/* The rolling wind's shared guards (Chapter 53): the least drag knee, and the squared wind length below which the
   wind counts as calm. One home for the generation, vertex and fragment kernels. */
#define GRASS_MIN_DRAG_KNEE 0.5f  /* metres per second */
#define GRASS_CALM_WIND     1e-6
```

The rest is in `GrassGenerateKernel.glsl`. After `#include "GrassClumpSource.h"`:

```glsl
#include "GrassWindSource.h"
```

Chapter 27's field of gusts goes for good. In place of `gustStrength` and the two comment
lines above it:

```glsl
// Lean
const float STEADY_BREATH        = 0.15 / 0.35;   // the steady lean's breathing per unit of swell weight (0.15 at the default weight 0.35)
const float GUST_LEVEL_SWING     = 0.25;  // radians of lean above or below the steady lean that fill the gust level's 0..1
const float IMPOSTOR_LEAN_LIMIT  = 1.3;   // radians, below pi/2, where the impostors' unlean divides by cos
// Guard for a zero-filled parameter block (the generation probe); the others are in GrassWindSource.h
const float MIN_GUST_SCALE      = 0.5;   // metres: gustScale's floor, WorldWind::MIN_GUST_SIZE's value
```

From now on every clump takes the wind where it stands. There was one kind of source where a
whole large tile, 8 m wide, took the wind of its middle (Chapter 48, section 7). But such a
tile is about as wide as the pushes of section 4 are long, so it would jump as one block. In
`main`, `vec2 xz, windAnchor;` becomes

```glsl
    vec2 xz;
```

and the two lines that begin with `windAnchor =` go. Now nobody calls
`grassLandscapeWindAnchor`. Delete it, in `GrassLandscapeSource.h`. In `GrassClumpTests.cpp`
delete the line of `patchSource` that calls it, and give the `check` below it another text:

```cpp
    check(patchSource, "canonical grass world leaves equal the independently composed parent patch children");
```

Then the lean itself. In place of everything from the comment that begins
`// Test the residual` down to the second line of the `localEye` statement:

```glsl
    // Every clump takes the wind at its own position, also under --grass-source patches, so the fronts do not step at a
    // parent's border (the spring and the gusts vary over 3 to 8 m).
    // Chapter 53: the lean is the steady wind's lean plus the gust fronts' spring answer (and a small layer of
    // ripples), soft-stopped. gust is where the answer sits about the steady lean, 0..1 (0.5 at the steady lean): the
    // sheen, the brightness and the Wind view show it. The tip answers one tip lag later than the base.
    float steadyAngle = grass.steadyLean * dragBend(grass, grass.windSpeed);
    float baseLean = softLimit(grass, steadyAngle);
    float tipLean = softLimit(grass, steadyAngle);
    float gust          = clamp(0.5 + 0.5 * (baseLean - steadyAngle) / GUST_LEVEL_SWING, 0.0, 1.0);
    // The impostors lean by their own scaled angle (here the tip's, which they stand for), and the view-fit tests
    // below must use that same lean, so the flat stand-in is judged by the pose it is actually drawn in.
    float impostorAngle = clamp(tipLean * grass.impostorLean, -IMPOSTOR_LEAN_LIMIT, IMPOSTOR_LEAN_LIMIT);
    vec2 impostorSineCosine = vec2(sin(impostorAngle), cos(impostorAngle));
    vec3 localEye = grassClumpLocalVector(grass.cullPosition.xyz - root, terrainGradient,
        grass.windDirection.xy, impostorSineCosine, yaw) / scale;
```

(Its comments already speak of fronts and ripples. Sections 4 and 5 add them to these
lines.) Three things come out of it:

- `baseLean` and `tipLean` are the angles of the clump, at its foot and at its tip. Until section 4
  they are the same.
- `gust` is the **gust level**. It says where the clump is between a lull and a gust: 0.5 at
  the steady lean, 0 and 1 a quarter of a radian to either side. The Wind view shows it from
  now on.
- `impostorSineCosine` is the lean of the card that stands for the clump far away. What you
  see of a far clump are its tips, so the card takes the tip's angle, times `impostorLean`.

**Work it out:** for a card, Chapter 47 divides by the cosine of its lean.
`IMPOSTOR_LEAN_LIMIT` is 1.3 rad. Why not 1.5? And can the sliders get there at all?

<details>
<summary>Check your answers</summary>

At 1.3 rad it divides by 0.27, which makes a number 3.7 times larger. At 1.5 rad it would be
14 times, and everything on the card would be stretched that much. At a quarter turn, 1.57,
the cosine is 0.

With both sliders at their ends the angle would be 1.15 × 2 = 2.3. So yes, they can. The
defaults get to 0.8 × 1.2 = 0.96 at most.

</details>

Three more places in `main` used the old `wind`. The statement that begins with `vec3 localSun`
becomes

```glsl
    vec3 localSun = grassClumpLocalVector(-shadowData.sunDirection.xyz, terrainGradient,
        grass.windDirection.xy, impostorSineCosine, yaw);
```

the line that begins with `clump.windFade =`

```glsl
            clump.windFade = vec4(impostorSineCosine, fade, gust);
```

and the one that begins with `blade.representation =`

```glsl
        blade.representation = vec4(proxy, fade, baseLean, tipLean);
```

Last, the comments that say what these numbers mean. In `GrassTypes.h`, the line of the Wind
view, the fields `variation` and `representation` of `GrassBlade`, and `windFade` of
`GrassClump`:

```glsl
#define GRASS_VIEW_WIND     6u   /* Chapter 27, Chapter 53's gust level: blue lull, red gust, the middle at the steady lean */
```

```glsl
    vec4 variation;       /* Chapter 27. x: the blade's own random number, 0..1; y: the gust level where it
                             stands, 0..1 (0.5 at the steady lean); z: its clump's dryness, 0..1; w: its clump's
                             random number, 0..1 */
    vec4 representation;  /* x proxy weight, y shared coverage fade, z lean angle at the base, w lean angle one tip lag ago (radians) */
```

```glsl
    vec4 windFade;            /* x, y: impostor lean sine and cosine; z: coverage fade; w: gust level */
```

And in `GrassClumpSource.h`, in `grassClumpPrototype`, a blade begins upright. Upright used
to be the sine 0 and the cosine 1. Now it is two angles of 0:

```cpp
    blade.representation = vec4(0.0f, 1.0f, 0.0f, 0.0f);   // proxy weight, fade, then two lean angles; generation overwrites them
```

### Checkpoint 3: what happened to the grass close to you?

`GrassWindSource.h` is a new file, so generate again. Then build. (Leave the wind on in this
build. In a calm the old code would divide by 0.) But before you run it, **predict:**

A blade's `representation.zw` used to hold the sine and the cosine of its lean. Now it holds
two angles, and both are 0.095. But nobody has told the vertex shader of the blades. How
tall will it draw a blade of 70 cm? And what about the clumps far away, which are pictures
on cards?

<details>
<summary>What you see</summary>

About 7 cm. `grassClumpLean` multiplies the height by what it takes for the cosine, and that
is 0.095. How far a blade reaches to the side does not change. So the grass around you is
pressed flat, as if something heavy had rolled over it. From 12 m on the small clumps stand
upright again, then the taller ones, and at 36 m nearly all of them do. (That is for a
window with 720 lines.) Those are the cards. Their sine and cosine are made in the lines
above, and are right.

Two shaders have to agree about what a number means. No compiler looks after that.

</details>

### A blade that turns

So the blades have to take the two numbers as angles. And they should do it better than
before, because checkpoint 2 showed blades that grew and shrank.

> **Jump:** from here on, a lean *turns* a blade. The three upper points of its curve are
> three arrows from the root: `p1 - p0`, `p2 - p0` and `p3 - p0`. The wind turns all three
> about one axis, each by its own share of the lean.

You know the turn from [Chapter 39, section 1](39-Plants.md#1-a-tree-is-branches-on-branches), where
it bent branches. An arrow **v** turns by the angle θ about the axis **k**:

$$
\mathbf{v}' = \mathbf{v}\cos\theta + (\mathbf{k}\times\mathbf{v})\sin\theta + \mathbf{k}\thinspace(\mathbf{k}\cdot\mathbf{v})(1-\cos\theta)
$$

The axis lies across the wind: up × wind, which is (wind.y, 0, −wind.x). For a wind toward
+X that is (0, 0, −1), and then **k** × (0, 1, 0) is (1, 0, 0). So a positive angle takes
"up" over to where the wind blows.

**Work it out:** the wind blows toward +X, and leans the grass by 0.46 rad (sine 0.444,
cosine 0.896). One blade is the arrow (0.30, 0.954, 0). It is 1 m long, and leans with the
wind already. Another is (−0.30, 0.954, 0), and leans against it. Chapter 47 moves a tip
downwind by sine × height, and multiplies the height by the cosine. Where do the two tips
end, and how long are the blades then? How long are they after a turn?

<details>
<summary>Check your answers</summary>

The first ends at (0.724, 0.855, 0), and is 1.12 m long. The second ends at (0.124, 0.855,
0), and has 0.86 m. After a turn both are 1 m long, as before, because a turn changes no
length.

</details>

These two functions turn an arrow. They go into `GrassClumpSource.h`, near its end, after
the two `#undef` lines. (Section 6 needs them in the fragment shader as well, so they stand
in a file that both include.)

```glsl
#ifndef __cplusplus
// Chapter 53: the axis the wind's lean turns about, up x wind: turning about it lays up toward the wind. The vertex
// kernel's blades and the fragment kernel's far normal both use it, so they cannot drift apart. wind is the unit
// direction, in x and z.
vec3 grassLeanAxis(vec2 wind)
{
    return normalize(vec3(wind.y, 0.0, -wind.x));
}

// Rotate vector about the unit axis by the angle whose sine and cosine are given (Rodrigues): a rotation about the
// root keeps every length.
vec3 grassRotateAboutAxis(vec3 vector, vec3 axis, vec2 sineCosine)
{
    return vector * sineCosine.y + cross(axis, vector) * sineCosine.x + axis * (dot(axis, vector) * (1.0 - sineCosine.y));
}
#endif
```

The rest is in `GrassVertexKernel.glsl`. Above the comment that begins `// Section 2. The upper`:

```glsl
const float LOAD_LEAN        = 0.65;  // radians of clump lean at which an average blade is fully loaded
const float BLADE_YIELD_MIN  = 0.7;   // a blade gives way a little differently from the next (its own random number)
const float BLADE_YIELD_SPAN = 0.6;   // the yield runs from the minimum to the minimum plus the span
const float FLUTTER_HZ_MIN   = 1.8;   // each blade's own flutter frequency, hertz
const float FLUTTER_HZ_SPAN  = 0.9;
const float MIN_TIP_LAG      = 0.01;  // seconds: guards the division by the tip lag

// How readily this blade gives way to the wind, from its own random number, so a tuft ripples instead of turning
// as one block. Both the load and the straightening use it.
float bladeYield(GrassBlade blade)
{
    return BLADE_YIELD_MIN + BLADE_YIELD_SPAN * blade.variation.x;
}

// This blade's two lean angles (representation.zw: the base's now, the tip's one tip lag ago). The generation pass
// already gave the blade its own gain, 0.75 to 1.25, inside the soft stop, so the angles never pass the limit. Here the
// blade gets its own delay, up to bladeLagSpread seconds (from its random number), so a tuft does not move as one
// block. The delay is a blend toward the lagged angle; the tip keeps the lagged angle itself, because a blend of two
// past values can never lead the gust. Returns (base, tip).
vec2 bladeLeans(GrassBlade blade)
{
    return blade.representation.zw;
}

// Chapter 53: how hard the wind is pressing on this blade, 0..1, in proportion to its base lean
// (flutter-free: the blade's own flutter is added later and does not feed back).
float windLoad(GrassBlade blade)
{
    return clamp(max(blade.representation.z, 0.0) / LOAD_LEAN * bladeYield(blade), 0.0, 1.0);
}
```

- `bladeYield` makes one blade softer than the next, with the blade's random number.
- `windLoad` says how hard the wind presses on a blade, from 0 to 1. In this steady wind
  that is 0.1 to 0.2. A blade that swings back against the wind is not pressed.
- `bladeLeans` hands the two angles on as they are. Its comment tells of more, and sections 4 and 5
  bring it.

The comment of the output at location 8 changes:

```glsl
layout(location = 8) flat out vec4 representation; // proxy weight, fade, and the blade's lean angles at the base and one tip lag ago (radians)
```

And under `windLoad`:

```glsl
// A blade stands a little straighter while the wind is moving it, and goes back to its authored tilt as the
// swing dies. The size of the swing is how far the clump's gust (variation.y, 0.5 at the steady lean) is from the
// steady lean, in either direction: a rebound straightens the blade as much as a push does.
// The facing is left alone; applyWind gives up part of the crosswind share of what remains.
void straightenInSwing(inout GrassBlade blade)
{
    float swing = abs(2.0 * blade.variation.y - 1.0);
    blade.shape.z *= 1.0 - grass.swingStraighten * clamp(swing * bladeYield(blade), 0.0, 1.0);
}

// Rotate vector about the unit axis by angle: a rotation about the root keeps every length (GrassClumpSource.h has the
// rotation itself, shared with the fragment kernel's far normal).
vec3 rotateAboutAxis(vec3 vector, vec3 axis, float angle)
{
    return grassRotateAboutAxis(vector, axis, vec2(sin(angle), cos(angle)));
}
```

**Work it out:** `straightenInSwing` makes a blade stand straighter while it swings. Take a
blade with a tilt of 0.71 rad and a yield of 1. **Straighten in a swing** is at 0.7. How
much of its tilt is left at the gust levels 0.75, 0.25 and 0.5? And which of the three is a
steady wind?

<details>
<summary>Check your answers</summary>

At 0.75 the swing is |2 × 0.75 − 1| = 0.5. So the blade gives up 0.7 × 0.5 = 35 % of its
tilt, and 0.46 rad are left. At 0.25 it is the same, because a swing back straightens a
blade as much as a gust does. At 0.5 there is no swing, and it keeps all of its tilt. That
is the steady wind.

</details>

<a id="ch53-blade-bend"></a>

### Attempt CH53-blade-bend: bend the control points, keep the blade whole

**Predict** first. A gust has only now arrived. So the foot of a blade leans by 0.30 rad
already, and its tip by 0.20. By how much would you turn each of the three points, so that
the blade bends like a stalk and not like a stick?

Then write the body of `void applyWind(inout BladeCurve curve, GrassBlade blade)`:

- If the wind has no direction, do nothing. `GRASS_CALM_WIND` is the *square* of the
  shortest direction that counts.
- Turn each point about the root, by its share of an angle. For the first point that is the
  angle of the foot, for the last the angle of the tip, and for the middle one the mean of
  both. The three shares are the ones from your prediction.
- Add a small flutter to all three angles. It is a sine, and every blade has a frequency of
  its own: `FLUTTER_HZ_MIN`, and a share of `FLUTTER_HZ_SPAN`. Its size is
  `grass.bladeFlutter` times the load.
- But first, a blade under load gives up part of the tilt that lies *across* the wind: the share
  `grass.crosswindShrink` times the load. It must not get shorter by that. What has to grow?

**Acceptance:** Checkpoint 4. And on paper: without any lean, load or flutter the curve is
the one that `bladeCurve` made.

**Transfer:** a quarter turn is 1.57 rad. The slider **Lean limit (rad)** ends at 1.15. Why
there? And can a tip still get below the horizontal?

<details>
<summary>Hint 1: a stalk</summary>

Close to the ground a stalk hardly moves, and the farther up, the farther it goes over.
Shares like a fifth, a half, and a bit more than one do that.

</details>

<details>
<summary>Hint 2: what lies across the wind</summary>

The axis points across the wind. So the dot product of an arrow and the axis is the part of
the arrow that lies across.

</details>

<details>
<summary>Hint 3: the length comes back as height</summary>

You know the squared length of the arrow. Take away the squared length of what lies on the
ground now. What is left is the height, squared.

</details>

<details>
<summary>Worked solution: <code>applyWind</code></summary>

In place of Chapter 47's `applyWind` and the two comment lines above it:

```glsl
// Section 2: the blade bends by turning its control points about the root, in the plane of up and the wind, by
// 0.2, 0.55 and 1.15 of the lean: it curls toward the tip and never stretches. The three control points do not turn
// by one lean: the first by the blade's base lean, the last by its tip's (one tip lag behind), the middle by their
// mean, so the tip trails the base through a swing. First, under load, the blade gives up part of the tilt that
// leans across the wind.
void applyWind(inout BladeCurve curve, GrassBlade blade)
{
    vec2  windDirection2  = grass.windDirection.xy;
    if (dot(windDirection2, windDirection2) < GRASS_CALM_WIND) { return; }   // calm: the wind direction may be zero
    float load            = windLoad(blade);
    vec3  leanAxis        = grassLeanAxis(windDirection2);   // up x wind: turning about it lays up toward the wind
    float crossShrink     = grass.crosswindShrink * load;
    vec2  baseAndTip      = bladeLeans(blade);
    float leanPerPoint[3] = float[3](baseAndTip.x, 0.5 * (baseAndTip.x + baseAndTip.y), baseAndTip.y);
    // a small flutter of each blade's own, only under load: a shimmer inside a gust, never the main motion.
    float flutterHz = FLUTTER_HZ_MIN + FLUTTER_HZ_SPAN * fract(blade.variation.x * 13.7);
    float flutter   = grass.bladeFlutter * load * sin(6.2831853 * (flutterHz * grass.time + blade.variation.x * 3.1));
    vec3  offset1 = curve.p1 - curve.p0, offset2 = curve.p2 - curve.p0, offset3 = curve.p3 - curve.p0;
    vec3  offsets[3] = vec3[3](offset1, offset2, offset3);
    const float CONTROL_POINT_LEAN[3] = float[3](0.20, 0.55, 1.15);   // the share of the lean each control point turns by
    for (int i = 0; i < 3; ++i)
    {
        vec3 horizontal = vec3(offsets[i].x, 0.0, offsets[i].z);
        vec3 shrunk     = horizontal - leanAxis * (dot(horizontal, leanAxis) * crossShrink);
        float height    = sqrt(max(dot(offsets[i], offsets[i]) - dot(shrunk, shrunk), 0.0));   // same length as before
        offsets[i] = rotateAboutAxis(shrunk + vec3(0.0, height, 0.0), leanAxis, CONTROL_POINT_LEAN[i] * (leanPerPoint[i] + flutter));
    }
    curve.p1 = curve.p0 + offsets[0];
    curve.p2 = curve.p0 + offsets[1];
    curve.p3 = curve.p0 + offsets[2];
}
```

(The "Section 2" in its comment is Chapter 27's, like all numbers in this file.)

**The prediction.** The shares here are 0.20, 0.55 and 1.15. So the first point turns by
0.20 × 0.30 = 0.06 rad, the middle one by 0.55 × 0.25 = 0.14, and the tip by 1.15 × 0.20 =
0.23. The farther up, the farther it turns, and the blade curls. The tip takes the angle
that is a moment older. So in a gust the foot goes first, and the tip follows.

**Across the wind.** A blade that leans by 0.325 rad and has a yield of 1 has the load 0.325
/ 0.65 = 0.5. It gives up 0.6 × 0.5 = 30 % of its tilt to the side. So a gust combs the
grass, and does not throw it about.

**The length.** Every point keeps its distance from the root. But the points turn by
different angles, so the curve through them can get longer: within 2 % at the steady lean,
and up to a fifth at the limit.

**The transfer.** The tip turns by 1.15 times its angle and its flutter. With both sliders
at their ends that is 1.15 × (1.15 + 0.2) = 1.55 rad, just short of a quarter turn. So the
wind alone never gets a tip below the horizontal.

But the blade has a tilt of its own, up to 0.71 rad. If that points downwind, the two add
up. In a full swing `straightenInSwing` leaves at most 0.36 of it. At the default limit of
0.8, with a flutter of 0.01, that makes 1.15 × 0.81 + 0.36 = 1.29 rad, and the tip stays
above. At a limit of 1.15 it makes 1.69, and then some tips do get a little below.

</details>

### The blade before the wind, and its light

`straightenInSwing` changes the tilt that the curve is made from. So it comes before the
curve, and works on a copy, because the blade itself keeps its tilt. In `main`, in place of
`BladeCurve curve = bladeCurve(blade);`:

```glsl
    GrassBlade posed = blade;
    straightenInSwing(posed);         // Chapter 53: a blade stands straighter while it swings
    BladeCurve curve = bladeCurve(posed);
```

The lines below it stay as they are.

The fragment shader, too, took the two numbers for a sine and a cosine. For the light one
angle is enough, the mean of both. In `GrassFragmentKernel.glsl`, in `shadeGrass`, after the
first `#else`, the line with `faceNormal` and the statement with `normal` become:

```glsl
    vec3 faceNormal = normalize(worldNormal) * (gl_FrontFacing ? 1.0 : -1.0);
    float meanLean = 0.5 * (representation.z + representation.w);   // representation.zw are the base's and the tip's angles
    vec2 leanSineCosine = vec2(sin(meanLean), cos(meanLean));
    vec3 normal = grassClumpShadeNormal(faceNormal, roundOffset, grass.windDirection.xy,
        leanSineCosine, terrainGradient);
```

(A card still leans as Chapter 47 wrote it, by one angle for all of it. So a blade and its
card no longer move exactly alike.)

### Checkpoint 4: it leans, and it stands still

Build, and run the new grass and the one that you kept, one after the other:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --sky sun --msaa 4 --grass-view grazing
& ..\SandboxGame-before-53\SandboxGame.exe `
    --demo Grass --sky sun --msaa 4 --grass-view grazing
```

- The mown circle is gone. The old grass rocks and swells, and the new grass leans a little
  and stands still. (**Blows toward** at 90, in both.)
- Set **Mean speed (m/s)** to 2, 5.5 and 11. The grass leans by 1, 5.5 and 12 degrees. Is
  that what you predicted?
- Set it to 30, and **Steady lean (rad)** to 1.2. The grass lies low, but no blade is a
  stump any more.
- Set the speed to 0, and every blade stands as it grew.

Then look from above, in the Wind view:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --sky sun --msaa 4 --grass-view aerial --grass-debug-view wind
```

**Predict** what you will see. And what does **Mean speed (m/s)** do to it?

<details>
<summary>Check your answer</summary>

One pale violet, all over the field. It lies halfway between the blue of a lull and the
orange of a full gust, because every clump is at its steady lean, and the level there is
0.5. The speed changes nothing: when the wind gets stronger, the steady lean moves, and the
clump with it.

</details>

Last, the tests that know this code:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Release /p:Platform=x64 /t:SandboxGame
if ($LASTEXITCODE -ne 0) { throw 'The game build failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 /t:TutorialWorldWindTests,TutorialWorldWindTurnTests,TutorialGrassClumpTests,TutorialGrassImpostorGpuTests
if ($LASTEXITCODE -ne 0) { throw 'The acceptance test build failed.' }
foreach ($target in 'TutorialWorldWindTests', 'TutorialWorldWindTurnTests', 'TutorialGrassClumpTests', 'TutorialGrassImpostorGpuTests')
{
    & ".\Build\Artifacts\Debug\$target\$target.exe"
    if ($LASTEXITCODE -ne 0) { throw "$target failed." }
}
```

None of them may print `FAIL`. (The last one looks for a graphics card with `RTX` in its
name. For another card, start it by hand with a part of that name behind it, such as
`Radeon`. And if you ever run the program in Debug: two warnings about outputs at locations
2 and 3 are older than this chapter.)

### Two flags for the checkpoints

A slider is good for looking. But to compare two pictures you want the same numbers twice,
so there are two flags: `--wind-speed 12` sets the mean speed, and
`--grass-response steadyLean=0.5` any of the new settings, by its name. That is what the
table of names is for.

Each demo gets two functions for the flags to call. In `GrassDemo.h`, after the line with
`SetWindToward`:

```cpp
    void SetWindSpeed(float metresPerSecond) { m_windSettings.speed = metresPerSecond; }   // --wind-speed, already clamped by Main
    // --grass-response name=value, already checked by Main (a bad one changes nothing).
    void SetWindResponse(std::string_view assignment)
    {
        float used = 0.0f;
        bool clamped = false;
        (void)applyWindResponse(m_settings, assignment, used, clamped);
    }
```

The coast of `Horizon` has settings of its own. In `CoastalArea.h`, after the line with
`bool GrassEnabled() const`:

```cpp
    // --grass-response name=value, already checked by Main (a bad one changes nothing).
    void SetGrassWindResponse(std::string_view assignment)
    {
        float used = 0.0f;
        bool clamped = false;
        (void)grass::applyWindResponse(m_grassSettings, assignment, used, clamped);
    }
```

In `HorizonDemo.h`, after the line with `SetCoastalGrassEnabled`:

```cpp
    void SetGrassWindResponse(std::string_view assignment) { m_coastal.SetGrassWindResponse(assignment); }   // --grass-response
```

and after the one with `SetWindToward`:

```cpp
    void SetWindSpeed(float metresPerSecond) { m_windSettings.speed = metresPerSecond; }   // --wind-speed, already clamped by Main
```

`Main.cpp` reads the flags as it reads Chapter 42's `--wind-turn-at`. After the include of
`VulkanRenderer.h`:

```cpp
#include "PillowFort/VulkanGraphics/WorldWind.h"
```

In `LaunchSettings`, after the line with `windValuesValid`:

```cpp
    float                             windSpeed = 0.0f;      // --wind-speed, m/s: the World wind panel's Mean speed
    bool                              windSpeedSet = false;
    bool                              windSpeedValid = true;
    std::vector<std::string>          grassResponse;         // --grass-response name=value, repeatable (Chapter 53)
```

In `parseSettings`, above the branch for `--wind-guide`:

```cpp
        else if (key == "--wind-speed")
        {
            const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), settings.windSpeed);
            settings.windSpeedValid &= error == std::errc{} && end == value.data() + value.size() && std::isfinite(settings.windSpeed);
            settings.windSpeedSet = true;
        }
        else if (key == "--grass-response") { settings.grassResponse.emplace_back(value); }
```

In `main`, above the `if` that looks at `settings.windGuide`. (There is no demo yet at this
point. So the settings are tried on a copy, `scratch`.)

```cpp
    if (!settings.windSpeedValid)
    {
        Log::error("--wind-speed must be a finite number of m/s.");
        return 1;
    }
    // WorldWind::Configure accepts 0 to MAX_SPEED (the panel's slider stops at 30): a value outside it is held to it, and the value used is logged.
    constexpr float WIND_SPEED_MAX = vulkan_graphics::WorldWind::MAX_SPEED;
    const float windSpeed = std::clamp(settings.windSpeed, 0.0f, WIND_SPEED_MAX) + 0.0f;
    if (settings.windSpeedSet && windSpeed != settings.windSpeed)
    {
        Log::warning(std::format("--wind-speed {} is outside 0 to {} m/s; using {} m/s.", settings.windSpeed, WIND_SPEED_MAX, windSpeed).c_str());
    }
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
```

And where the demos are set up, after `grassDemo.SetWind(settings.grassWind);`:

```cpp
    if (settings.windSpeedSet) { grassDemo.SetWindSpeed(windSpeed); }
    for (const std::string& assignment : settings.grassResponse) { grassDemo.SetWindResponse(assignment); }
```

and after `horizonDemo.SetShadowRange(...)`:

```cpp
    if (settings.windSpeedSet) { horizonDemo.SetWindSpeed(windSpeed); }
    for (const std::string& assignment : settings.grassResponse) { horizonDemo.SetGrassWindResponse(assignment); }
```

(On the coast `--wind-speed` moves only the grass. The sea has a wind of its own.)

### Checkpoint 5: where the lean stops

Build. **Work it out** before you run it. In a wind of 12 m/s the drag curve gives 0.64, and
**Steady lean (rad)** is to be 1.2. How far would the grass lean without a stop? The soft
stop, at 0.8, lets 0.659 rad through. Which level does the Wind view show then, if a quarter
of a radian is half of its range? And which color is that?

Then look from above, in the Wind view, with `--wind-speed 12 --grass-response steadyLean=1.2`.

<details>
<summary>Check your answer</summary>

1.2 × 0.64 = 0.768 rad. The stop takes away 0.109. So the level is 0.5 − 0.5 × 0.109 / 0.25
= 0.28, and the field turns toward blue. Without a stop it would be violet, as at checkpoint
4.

</details>

**Predict** the color with `--grass-response leanLimit=1.15` behind it, and with
`leanLimit=0.3`. Then try both.

<details>
<summary>Check your answer</summary>

With 1.15 the stop takes less away, 0.034. The level is 0.43, and the field less blue. With 0.3 the
grass gets to 0.298 rad. The level is 0, and the field as blue as it gets.

</details>

Now close to the ground:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --sky sun --msaa 4 --grass-view grazing `
    --wind-speed 12 --grass-response steadyLean=1.2
```

- Add `--grass-response crosswindShrink=0`, and the blades keep their tilt to the side. At
  the default, 0.6, the wind has combed them.
- Add `--grass-response bladeFlutter=0.2`, and the tips buzz, by up to 0.23 rad. At the
  default, 0.01, you cannot see it.
- Add `--grass-response leanLimit=1.15 --grass-response impostorLean=2.0`. The cards lean as
  far as they may, 1.3 rad. Watch the place where blades turn into cards: nothing may smear
  there, or leave a hole.

Last, the flags themselves. **Predict** what each of these runs does:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Grass --frames 120 `
    --wind-speed 99 --grass-response steadyLean=5
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Grass --frames 120 `
    --grass-response nosuch=1
$LASTEXITCODE
```

<details>
<summary>Check your answer</summary>

The first one runs, and warns twice: `--wind-speed 99 is outside 0 to 60 m/s; using 60 m/s.` and
`--grass-response steadyLean=5: outside its range; using 1.2.` The second one does not run. It says
that `"nosuch" is not a wind-response setting`, lists the nine names, and ends with the exit code 1.

</details>

The button **Log values** prints all of these numbers in one line, as they are in this run.
So you can write a look down, and get it back later with the flags.

---

## 3. A push and its swing back

The grass leans, and stands still. Now it needs a spring.

Think of a clump as a weight on a spring, in honey. A push moves the weight. When the push
ends, the spring pulls it back. But it is moving when it gets to its old place, so it goes
past it. The honey takes away some of the motion each time, so the swings get smaller, and
at last it comes to rest. That is a **damped spring**.

This section is one function, and numbers that you can check with a calculator. The pushes
themselves come in section 4.

> **Jump:** from here on, the lean obeys an equation in time. Keep three things apart: how fast the
> spring swings, how fast the swing dies, and what pushes it.

### The equation, and what its two numbers mean

Let *x* be the lean, and *f(t)* how far the wind alone would lean the clump at the time *t*:

$$ x'' + 2\zeta\omega_0\thinspace x' + \omega_0^2\thinspace x = \omega_0^2\thinspace f(t) $$

Read it as forces. $\omega_0^2\thinspace(f - x)$ is the spring: the farther the clump is from where
the push wants it, the harder it pulls. $2\zeta\omega_0\thinspace x'$ is the honey: the faster the
clump moves, the more it holds it back. What is left over is the acceleration, $x''$. Two
numbers decide everything:

- $\omega_0$ says how fast it swings, in radians a second. That is 2π times the number of swings a
  second.
- $\zeta$ (zeta) is the **damping**. At 0 there is no honey, and the clump swings forever.
  At 1 there is so much that it never swings past.

The honey also makes the swing a little slower: $\omega_d = \omega_0\sqrt{1-\zeta^2}$.

For one kind of push you can write the answer down. The clump stands still, and at *t* = 0 a
push of 1 begins, which never ends. From then on

$$ s(t) = 1 - e^{-\zeta\omega_0 t}\left(\cos\omega_d t + \frac{\zeta}{\sqrt{1-\zeta^2}}\thinspace\sin\omega_d t\right) $$

This is the **step answer**. You need not solve anything to check it.

**Work it out:** where is the clump at *t* = 0? And where is it after a long time?

<details>
<summary>Check your answer</summary>

At 0 the cosine is 1 and the sine is 0, so *s* = 1 − 1 = 0. The clump is where it stood. (It is not
moving either.) Later the exponential dies, and *s* goes to 1, where the push wants it.

</details>

**Work it out** for the spring of this chapter, 0.8 swings a second and a damping of 0.2.
How long does one swing take? When does the clump get farthest, and how far past the push is
that? (There the sine is 0 and the cosine −1.) How much of that is left one swing later?

<details>
<summary>Check your answers</summary>

- √(1 − 0.2²) = 0.98. So it swings 0.784 times a second, and one swing takes 1.28 s.
- It gets farthest after half a swing, at 0.64 s. There *s* = 1 + e^(−0.641) = 1.527, so it
  goes 53 % too far.
- Every swing leaves 0.527² = 28 %, and two swings leave 8 %. So you see it ring two or three times.

</details>

### A push that stops

A gust passes, and its push ends after *T* seconds.

**Work it out:** you know the answer to a push that never ends. How do you get the answer to
one that stops? One thing helps. This spring is **linear**: two pushes together give the sum
of their two answers, and a push the other way gives the same answer the other way.

<details>
<summary>Check your answer</summary>

Take two pushes that never end. The first begins at 0, and the second at *T*, but it pushes
the other way. Together they are 1 from 0 to *T*, and 0 after that. So the answer is

$\displaystyle x(t) = s(t) - s(t - T)$

At *T* the second one takes the push away, and the clump swings back past where it stood.

</details>

That is all that the grass needs. For each front a clump asks how long ago it came and how
long ago it left, and then it adds up the answers. It keeps no position and no speed. A
spring that moves on by a small step in every frame, with `x += v * dt`, could not do
without them.

### Where the formula breaks

**Work it out:** what does the step answer do at a damping of 1? Above 1? And at 0?

<details>
<summary>Check your answers</summary>

At 1 it divides by √(1 − 1) = 0, and infinity times the sine of 0 is a NaN. Above 1 it takes
the root of a negative number. Such a lean ends up in the picture. At 0 nothing breaks, but
the grass would ring forever.

So the code keeps the damping between `MIN_DAMPING` and `MAX_DAMPING`, 0.02 and 0.95. The slider in
section 4 goes from 0.1 to 0.9.

</details>

<a id="ch53-step-response"></a>

### Attempt CH53-step-response: a push and its swing back

Write the step answer in `GrassWindSource.h`, between `dragBend` and `softLimit`:
`float stepResponse(float t, float w0, float zeta)`, with `PF_WIND_FUNCTION` in front.

- `t` is the time since the push began, in seconds. A front that has not arrived yet hands in a
  negative time. What is the answer then?
- `w0` is in radians a second. `zeta` is between 0.02 and 0.95. Whoever calls this has seen to it.
- You need √(1 − ζ²) twice.

**Predict** as well: a push lasts exactly one swing, 1.28 s. Does the clump stop when it
ends? Or does it still swing past where it stood?

**Acceptance:** with a calculator, 1.527 at 0.638 s and 0.723 at 1.276 s. After that, checkpoint 6.

**Transfer:** for a damping of 1 and more there is another formula, which does not swing. Would you
build it in, and change over at 1? What would the grass gain, and what would you have to test?

<details>
<summary>Hint 1: the order</summary>

First the push that has not begun. Then the root, then ω_d, and then the formula, term by term.

</details>

<details>
<summary>Hint 2: two languages</summary>

`exp`, `cos` and `sin` have the same names in both. Write `1.0f` and not `1.0`, or C++ works in
`double`.

</details>

<details>
<summary>Hint 3: for the prediction</summary>

Where is the clump after exactly one swing, and how fast does it move at that moment?
Whoever ends the push lets go of it there.

</details>

<details>
<summary>Worked solution: <code>stepResponse</code></summary>

```cpp
// The answer of a damped spring (natural frequency w0 in radians per second, damping ratio zeta) to a push that
// starts at t = 0 and never ends, 0 before it: it rises to 1, overshoots, and settles.
// It needs zeta below 1 (the root below is of 1 - zeta^2); callers clamp the damping ratio to MAX_DAMPING first.
PF_WIND_FUNCTION float stepResponse(float t, float w0, float zeta)
{
    if (t <= 0.0f) { return 0.0f; }
    float dampingRoot     = sqrt(1.0f - zeta * zeta);
    float dampedFrequency = w0 * dampingRoot;
    return 1.0f - exp(-zeta * w0 * t) * (cos(dampedFrequency * t) + (zeta / dampingRoot) * sin(dampedFrequency * t));
}
```

**The prediction.** After one swing the clump is at 0.723, the lowest point of its ring, and
stands still for an instant. If you let go there, it swings past where it stood, to −0.38 at
1.9 s. A push of half a swing ends at the farthest point, 1.527. That gives the strongest
swing back, −0.80.

**The transfer.** The grass would gain nothing. Above 1 a clump only creeps back, and the
swing back is what the spring is for. And you would have two formulas that must agree at 1.
Close to 1 the first one multiplies a huge number by a tiny one, and a float loses its last
digits there. Stopping at 0.95 is one line.

</details>

### Checkpoint 6: the swing back, in numbers

Build once. Nothing looks different, because nobody calls the function yet. But a slip of
the pen would stop the build, because `glslc` reads the file again for every shader that
includes it.

The numbers come from a small program that is not part of the project. Save it as `step.cpp`, in a
folder outside of the repository:

```cpp
#include <cmath>
#include <cstdio>
#include <cstdlib>

// The same formula as stepResponse in GrassWindSource.h, in double.
static double StepResponse(double t, double w0, double zeta)
{
    if (t <= 0.0) { return 0.0; }
    const double dampingRoot     = std::sqrt(1.0 - zeta * zeta);
    const double dampedFrequency = w0 * dampingRoot;
    return 1.0 - std::exp(-zeta * w0 * t) * (std::cos(dampedFrequency * t) + (zeta / dampingRoot) * std::sin(dampedFrequency * t));
}

int main(int argc, char** argv)
{
    const double w0       = 2.0 * 3.14159265358979 * 0.8;
    const double zeta     = argc > 1 ? std::atof(argv[1]) : 0.2;
    const double pushTime = 0.8;
    const double times[]  = { 0.4, 0.64, 0.8, 1.11, 1.39, 2.03, 2.67, 4.0 };
    std::printf("    t       s(t)  s(t)-s(t-0.8)\n");
    for (double t : times)
    {
        std::printf("%5.2f  %7.4f  %9.4f\n", t, StepResponse(t, w0, zeta), StepResponse(t, w0, zeta) - StepResponse(t - pushTime, w0, zeta));
    }
    return 0;
}
```

Open the *x64 Native Tools Command Prompt for VS 2022*, go to that folder, and type:

```text
cl /nologo /EHsc /O2 step.cpp
step.exe
```

The first column is the time, the second a push that never ends, and the third one that
lasts 0.8 s. **Read it:** when does the clump pass its old place? How far does it get on the
other side, and when? How much is left after 4 seconds?

<details>
<summary>What it prints</summary>

```text
    t       s(t)  s(t)-s(t-0.8)
 0.40   1.1342     1.1342
 0.64   1.5266     1.5266
 0.80   1.3777     1.3777
 1.11   0.8244     0.0059
 1.39   0.7639    -0.7470
 2.03   1.1236     0.3933
 2.67   0.9353    -0.2071
 4.00   0.9854    -0.0550
```

It passes its old place at about 1.11 s, 0.3 s after the push has ended. It gets 0.747 to the other
side, three quarters of the push, at 1.39 s. After 4 seconds 5 % are left.

</details>

Then run `step.exe 0.9`. **What is different?**

<details>
<summary>Check your answer</summary>

Nothing in the last column is below −0.001. In that much honey there is no swing back. (If
it swings all the same, the program does not read its argument.)

</details>

Now this spring needs something that pushes it.

Next in this chapter: [Part 2 — Fronts that travel](RollingWindFronts.md).
