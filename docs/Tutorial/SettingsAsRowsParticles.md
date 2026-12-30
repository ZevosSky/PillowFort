# Settings as Rows, and What a Shader Declares, page 2: every kind of setting, and a SPIR-V module

**The settings lesson's pages:** [1. Sections 1 to 4 — Settings as rows](SettingsAsRows.md) · **2. Sections 5
to 7 — Every kind of setting, and a SPIR-V module**.

On page 1 the grass's 32 wind settings became rows. One loop packs them, and one function
draws them. On this page the particles follow. Their settings are not all of one kind. At
the end you read a compiled shader, and look at your bytes from its side.

| Checkpoint | What you do | What you find out |
| --- | --- | --- |
| 7, in section 5 | Write two tables for the particles, and let the loop pack what it can | Whether the bytes are the same |
| 8, end of section 5 | Draw their panel out of the rows | Who notices a slider with the wrong scale |
| 9, end of section 6 | Mark what a preset has to leave alone | From where one can see that a mark is missing |
| 10, end of section 7 | Turn a compiled shader into text | What it knows about your settings |

What you need is in the [header of page 1](SettingsAsRows.md), and so is [the form of a move](SettingsAsRows.md#where-the-code-goes). Your tree is as
section 4 has left it, and the supplied test is at stage 1.

---

## 5. Every kind of setting: the particles

The grass was easy: 32 numbers, each copied into the place with its own name. The particles
have checkboxes, lists to choose from, colors, and tables of keys.

<a id="ch57-kinds"></a>

### Attempt CH57-kinds: what kind of setting is each

Sort the 34 members of `ParticleSettings`. Look at `drawParticleSettings`,
`drawParticlePanel` and `packSimulation`, as section 2 has left them. For each member:

- Which control draws it: a slider, a checkbox, a list, a color, or something else?
- Does `packSimulation` copy it **straight**? That means unchanged, and into the member with
  the same name.
- Does it not fit at all, because it is more than one value, or because no control sets it
  alone?

**Acceptance:** each member is there once, and together they are 34. For each straight one,
the line in `packSimulation` is `settings.` and its name, and nothing else. For each one
that does not fit you can say why, from its type or from the code that draws it.

**Transfer:** on paper, add a number that only the CPU reads and that a preset has to leave
alone. Which places does it have today? Which will it have when everything is a row? And
which of the row's two pointers stays empty?

<details>
<summary>Hint 1: along the panel</summary>

Go through `drawParticleSettings`, one control after the other, and write down the member
that it changes. If a member never comes, something else draws it: look into
`drawParticlePanel`, and at what stands under **Emission** and **Curves**.

</details>

<details>
<summary>Hint 2: what is not straight</summary>

These are not: one part of a `vec4`, a number that is converted, a line with a condition in
it, a word made out of two members, and a number that goes into another block.

</details>

<details>
<summary>Hint 3: one value, one control</summary>

Look at the types. A struct has more than one value in it. Does one control draw all of it?
`startColor` has four numbers, but one color editor changes them. And `preset`: what else
changes when you choose one?

</details>

<details>
<summary>Worked solution: the 34 members</summary>

| Control | Members | Packing |
| --- | --- | --- |
| slider | `speed`, `speedVariation`, `lifetime`, `lifetimeVariation`, `restitution`, `friction`, `windResponseRate` | straight |
| slider | `shapeSize`, `emitterHeight`, `spreadDegrees`, `gravity`, `drag` | converted: a part of a `vec4`, or radians |
| slider | `startSize`, `endSize`, `softDistance` | copied, but into other blocks |
| slider | `emitRate`, `prewarmSeconds`, `windRadius`, `windLifetime`, `windDrift` | none. The CPU reads them |
| slider for whole numbers | `maxParticles` | converted to `uint32_t` |
| list | `shapeKind`, `lookKind`, `blend` | a part of a word; or it chooses the pipeline |
| checkbox | `sortBackToFront`, `launchOutward`, `windEnabled`, `flipbook`, `paused` | a part of a word, or a condition; or only the CPU |
| color | `startColor`, `endColor` | converted from sRGB |
| does not fit | `curves`, `emission`, `preset` | none |

20 sliders, 7 of them straight, and 34 members in all.

- **`curves`** holds four tables of keys, and `drawKeys` draws them.
- **`emission`** is a struct of three: a duration, a checkbox for looping, and four bursts.
  Each burst is a time and a count.
- **`preset`** is one number. But if you choose one, most of the others change with it.

**The transfer.** Today it has four places: the member, the slider, its use, and a line in
`applyPreset`. With rows it has three: the member, the row, and its use. The row's `field`
stays empty, because nobody packs it. The line in `applyPreset` goes in section 6.

</details>

### A row of any kind

So the row gets a pointer for each kind of member: an `int`, a `bool`, four `float`s. And
for what no single control can draw it gets a pointer to a *function* that draws it, an
**editor**. Exactly one of the five is set, and that one is the row's kind. A list is an
`int` with labels, `items`. And a `note` is the gray text that stands under some controls.

> **Jump:** two of these declarations look strange. `float (Settings::* color)[4]` is read
> from the name outward: `color` points to a member of `Settings`, and that is an array of
> four `float`s. `void (*editor)(Settings&)` points to a function that takes the settings.
> The address of a function is a constant. So `&editCurves` may stand in a table that the
> compiler checks, although the function itself is in another file.

**`SettingRows.h`**, from top to bottom. First its description. In place of the line
`/// @brief  A setting as a row: its name, the member that holds it, where packing copies it and how the panel draws it`:

```cpp
/// @brief  A setting as a row: its name, the member that holds it, where packing copies it, how the panel draws it, and
///         whether a preset keeps it
```

The range serves whole numbers as well. In place of
`struct SettingRange { float min, max; };`:

```cpp
struct SettingRange { float min, max; };   // an int row's ends too: whole numbers below 2^24 are exact in a float
```

Some of the particles' sliders are logarithmic. In place of the comment line
`// finite value may leave (the guarded slider still puts back a NaN or an infinity).`:

```cpp
// finite value may leave (the guarded slider still puts back a NaN or an infinity). SETTING_LOGARITHMIC is
// ImGuiSliderFlags_Logarithmic.
```

and in place of `    SETTING_HOLDS = 1 << 0,`:

```cpp
    SETTING_HOLDS       = 1 << 0,
    SETTING_LOGARITHMIC = 1 << 1,
```

The settings of the clock go into no block at all. So their table names an empty one,
`NoBlock`. In place of the two comment lines that begin with
`// One setting: the float member that holds it` and
`// own enum of the calls that draw it`:

```cpp
struct NoBlock {};   // the Block of a table nothing packs straight into a GPU block

// One setting: the one member that holds it (which one says how the panel draws it), where packing copies it, and how
// the panel shows it. Exactly one of member, integer, toggle, color and editor is set. Group is the table's own enum of
// the calls that draw it, so a group from another table's enum does not compile.
```

In the next two only the comment changes. In place of the line
`    const char*       name;`:

```cpp
    const char*       name;                  // the member's own name: the key of --grass-response and the log line for the grass,
                                             // and the tests' for every table
```

and in place of the line `    int               decimals = -1;`:

```cpp
    int               decimals = -1;         // a float slider's "%.<decimals>f" and the log line's: 0 to 3; -1, unset, on every other kind
```

The new kinds go to the end of the struct, under
`    int               flags    = 0;          // SettingFlags`. So the grass's rows stay as
they are:

```cpp
    int  Settings::*  integer    = nullptr;  // an int: a slider over range, or a combo over items
    const char* const* items     = nullptr;  // a combo's labels
    int               itemCount  = 0;
    bool Settings::*  toggle     = nullptr;  // a checkbox
    float (Settings::* color)[4] = nullptr;  // a colour editor, rgba
    void (*editor)(Settings&)    = nullptr;  // several values with one editor (bursts, curves): this function draws them
    const char*       note       = nullptr;  // grey text under the control
```

**The check.** Decimals on a checkbox, a range on a list, two kinds in one row: without a
rule nobody would notice. The value would be ignored. So each of these gets a rule. In place
of the four comment lines from
`//  - a member, because the member is what the panel draws and packing copies;` through
`//  - a label, which is the widget's id and its text.`:

```cpp
//  - exactly one kind, because the kind is how the panel draws the row;
//  - items only with an integer (they are its labels), and then at least one, or the combo is empty; a count only with items,
//    or it would be dropped silently;
//  - a float row's decimals are 0 to 3 (the panel indexes a four-entry format table, and a negative precision throws in the
//    log line); every other kind leaves them at -1, or they would be dropped silently;
//  - a range only on a slider (a float row, or an int row without items), or it would be dropped silently;
//  - a field only with a member (packing copies floats);
//  - HOLDS and LOGARITHMIC only on a slider (a checkbox, colour, combo or editor has no range to hold or to scale);
//  - a label on every kind but an editor, and none on an editor (the label is the widget's id, and an editor draws its own
//    labels);
//  - an int slider's ends are whole numbers (they are cut to ints);
//  - a range whose min is above its max breaks std::clamp.
```

And in place of the four lines from `        if (row.member == nullptr) { return false; }`
through `        if (row.label == nullptr) { return false; }`:

```cpp
        const int kinds = (row.member != nullptr ? 1 : 0) + (row.integer != nullptr ? 1 : 0) + (row.toggle != nullptr ? 1 : 0)
                        + (row.color != nullptr ? 1 : 0) + (row.editor != nullptr ? 1 : 0);
        if (kinds != 1) { return false; }
        if (row.items != nullptr ? (row.integer == nullptr || row.itemCount <= 0) : row.itemCount != 0) { return false; }
        if (row.member != nullptr ? (row.decimals < 0 || row.decimals > 3) : row.decimals != -1) { return false; }
        const bool slider = row.member != nullptr || (row.integer != nullptr && row.items == nullptr);
        if (!slider && (row.range.min != 0.0f || row.range.max != 0.0f)) { return false; }
        if (row.field != nullptr && row.member == nullptr) { return false; }
        if ((row.flags & (SETTING_HOLDS | SETTING_LOGARITHMIC)) != 0 && !slider) { return false; }
        if ((row.editor == nullptr) == (row.label == nullptr)) { return false; }
        if (row.integer != nullptr && row.items == nullptr
            && (row.range.min != static_cast<float>(static_cast<int>(row.range.min))
                || row.range.max != static_cast<float>(static_cast<int>(row.range.max)))) { return false; }
        if (row.range.min > row.range.max) { return false; }
```

`packSettingRows` does not change. **Work it out:** what does it do with a row for a
checkbox?

<details>
<summary>Check your answer</summary>

Nothing. It only copies when a row has a `member` *and* a `field`, and a checkbox has
neither.

</details>

### The particles' tables

**`ParticlesDemo.h`**, from top to bottom. Above `#include "PillowFort/Demos/Demo.h"`:

```cpp
#include "PillowFort/DebugPanels/SettingRows.h"
```

Under `#include <cstdint>`, for `std::size`, which counts the labels of a list:

```cpp
#include <iterator>
```

In place of the two comment lines from
`// The shape and look combos' labels, indexed by EMITTER_SHAPE_* and LOOK_*. ParticlesDemo.cpp asserts that each has an`
on:

```cpp
// The shape, look and blending combos' labels, indexed by EMITTER_SHAPE_*, LOOK_* and the blend setting (0 additive,
// 1 premultiplied alpha). ParticlesDemo.cpp asserts that the first two have an entry for every shape and look: the header
// stays free of EmitterShapes.h, whose macros and using-declarations are the shaders' own.
```

A list wants its labels as an array, and **Blending** had them in one string. Under
`inline constexpr const char* LOOK_LABELS[] = { "Chapter 21", "Curves" };`:

```cpp
inline constexpr const char* BLEND_LABELS[] = { "Additive", "Premultiplied alpha" };
static_assert(std::size(BLEND_LABELS) == 2);
```

Under that, the two editors, which come later in this section, and the groups:

```cpp
// The panel's editors for what one row cannot hold: the bursts, and the curves' keys.
void editBursts(EmissionSettings& emission);
void editCurves(ParticleSettings& settings);

// Which call of drawParticleSettings draws a row.
enum ParticleGroup : int
{
    PARTICLE_SORT, PARTICLE_SHAPE, PARTICLE_EMITTER, PARTICLE_PREWARM, PARTICLE_FORCES, PARTICLE_WIND_ON, PARTICLE_WIND,
    PARTICLE_LOOK, PARTICLE_LOOK_21, PARTICLE_LOOK_CURVES, PARTICLE_SOFT, PARTICLE_CURVES, PARTICLE_POOL_SIZE, PARTICLE_POOL,
};
enum EmissionGroup : int { EMISSION_CLOCK, EMISSION_BURSTS };
```

A group ends where something comes between two controls that is not a row: a button, a line
of text, an `if`. **Work it out:** **Max particles** and **Paused** stand directly under
each other. Why are they two groups?

<details>
<summary>Check your answer</summary>

If you change **Max particles**, the pool has to be reset. If you change **Paused**, it must
not. And `drawSettingRows` only says that *something* in its group has changed.

</details>

Under the groups, a macro for each kind of row. (The range is two numbers here, because the
preprocessor would cut `{ 0.0f, 5.0f }` in two at its comma.)

```cpp
// One row of each kind. The name always comes from the member (#M), so a row cannot name one member and hold another. A
// straight row's field is the GPU block's member of the same name (S: the settings, B: the block).
#define PF_STRAIGHT_ROW(S, B, M, LOW, HIGH, DECIMALS, LABEL, GROUP, FLAGS, NOTE) \
    { .name = #M, .member = &S::M, .field = &B::M, .range = { LOW, HIGH }, .decimals = DECIMALS, .label = LABEL, \
      .group = GROUP, .flags = FLAGS, .note = NOTE }
#define PF_FLOAT_ROW(S, M, LOW, HIGH, DECIMALS, LABEL, GROUP, FLAGS, NOTE) \
    { .name = #M, .member = &S::M, .range = { LOW, HIGH }, .decimals = DECIMALS, .label = LABEL, .group = GROUP, \
      .flags = FLAGS, .note = NOTE }
#define PF_INT_ROW(S, M, LOW, HIGH, LABEL, GROUP, FLAGS) \
    { .name = #M, .range = { LOW, HIGH }, .label = LABEL, .group = GROUP, .flags = FLAGS, .integer = &S::M }
#define PF_COMBO_ROW(S, M, ITEMS, LABEL, GROUP) \
    { .name = #M, .label = LABEL, .group = GROUP, .integer = &S::M, .items = ITEMS, .itemCount = static_cast<int>(std::size(ITEMS)) }
#define PF_TOGGLE_ROW(S, M, LABEL, GROUP, NOTE) \
    { .name = #M, .label = LABEL, .group = GROUP, .toggle = &S::M, .note = NOTE }
#define PF_COLOR_ROW(S, M, LABEL, GROUP) { .name = #M, .label = LABEL, .group = GROUP, .color = &S::M }
#define PF_EDITOR_ROW(S, M, EDITOR, GROUP) { .name = (static_cast<void>(&S::M), #M), .group = GROUP, .editor = EDITOR }
```

And under those, the two tables. Each row has the range, the label and the gray text of the
line that it will replace. (Two labels end in `##kind`, even if your old lines do not:
[Chapter 54, section 2](54-Shaping-A-Particle-Effect.md#2-births-on-a-shape), says why.) The decimals come out of the old format, and a
slider without one had `"%.3f"`:

```cpp
// ParticleSettings by row, in the panel's order: the member, the field of ParticleSimulation that packing copies it to
// (where the block holds it straight), its range, the control's label, the group that draws it and its flags.
inline constexpr auto PARTICLE_ROWS = std::to_array<pf::debug_panels::SettingRow<ParticleSettings, ParticleSimulation, ParticleGroup>>({
    PF_TOGGLE_ROW(ParticleSettings, sortBackToFront, "Sort back to front", PARTICLE_SORT, nullptr),
    PF_COMBO_ROW(ParticleSettings, shapeKind, SHAPE_LABELS, "Shape##kind", PARTICLE_SHAPE),   // named like its group, it would never open
    PF_FLOAT_ROW(ParticleSettings, shapeSize, 0.0f, 5.0f, 2, "Shape size (m)", PARTICLE_SHAPE, pf::debug_panels::SETTING_HOLDS,
                 "Radius, or a box's half-extent. A disc lies flat, across the cone's +Y axis."),
    PF_TOGGLE_ROW(ParticleSettings, launchOutward, "Launch outward", PARTICLE_SHAPE, nullptr),
    PF_FLOAT_ROW(ParticleSettings, emitRate, 0.0f, 100000.0f, 0, "Rate (per s)", PARTICLE_EMITTER,
                 pf::debug_panels::SETTING_HOLDS | pf::debug_panels::SETTING_LOGARITHMIC, nullptr),
    PF_FLOAT_ROW(ParticleSettings, emitterHeight, 0.0f, 10.0f, 2, "Height (m)", PARTICLE_EMITTER, pf::debug_panels::SETTING_HOLDS, nullptr),
    PF_STRAIGHT_ROW(ParticleSettings, ParticleSimulation, speed, 0.0f, 30.0f, 3, "Speed (m/s)", PARTICLE_EMITTER, 0, nullptr),
    PF_STRAIGHT_ROW(ParticleSettings, ParticleSimulation, speedVariation, 0.0f, 1.0f, 3, "Speed variation", PARTICLE_EMITTER, 0, nullptr),
    PF_FLOAT_ROW(ParticleSettings, spreadDegrees, 0.0f, 180.0f, 3, "Spread (deg)", PARTICLE_EMITTER, 0, nullptr),
    PF_STRAIGHT_ROW(ParticleSettings, ParticleSimulation, lifetime, 0.1f, 10.0f, 3, "Lifetime (s)", PARTICLE_EMITTER, 0, nullptr),
    PF_STRAIGHT_ROW(ParticleSettings, ParticleSimulation, lifetimeVariation, 0.0f, 1.0f, 3, "Lifetime variation", PARTICLE_EMITTER, 0, nullptr),
    PF_FLOAT_ROW(ParticleSettings, prewarmSeconds, 0.0f, MAX_PREWARM_SECONDS, 1, "Prewarm (s)", PARTICLE_PREWARM,
                 pf::debug_panels::SETTING_HOLDS, "After a reset, simulate this long before the first frame is drawn."),
    PF_FLOAT_ROW(ParticleSettings, gravity, -5.0f, 20.0f, 3, "Gravity (m/s2)", PARTICLE_FORCES, 0, nullptr),
    PF_FLOAT_ROW(ParticleSettings, drag, 0.0f, 5.0f, 3, "Drag (per s)", PARTICLE_FORCES, 0, nullptr),
    PF_STRAIGHT_ROW(ParticleSettings, ParticleSimulation, restitution, 0.0f, 1.0f, 3, "Restitution", PARTICLE_FORCES, 0, nullptr),
    PF_STRAIGHT_ROW(ParticleSettings, ParticleSimulation, friction, 0.0f, 1.0f, 3, "Friction", PARTICLE_FORCES, 0, nullptr),
    PF_TOGGLE_ROW(ParticleSettings, windEnabled, "Enable local wind", PARTICLE_WIND_ON, nullptr),
    PF_STRAIGHT_ROW(ParticleSettings, ParticleSimulation, windResponseRate, 0.0f, 10.0f, 2, "Wind response (per s)", PARTICLE_WIND,
                    pf::debug_panels::SETTING_HOLDS,
                    "Next source: radius, lifetime and drift apply when emitted."),
    PF_FLOAT_ROW(ParticleSettings, windRadius, 0.5f, 12.0f, 2, "Source radius (m)", PARTICLE_WIND,
                 pf::debug_panels::SETTING_HOLDS, nullptr),
    PF_FLOAT_ROW(ParticleSettings, windLifetime, 0.5f, 20.0f, 2, "Source lifetime (s)", PARTICLE_WIND,
                 pf::debug_panels::SETTING_HOLDS, nullptr),
    PF_FLOAT_ROW(ParticleSettings, windDrift, -2.0f, 2.0f, 2, "Source drift +X (m/s)", PARTICLE_WIND,
                 pf::debug_panels::SETTING_HOLDS, nullptr),
    PF_COMBO_ROW(ParticleSettings, lookKind, LOOK_LABELS, "Look##kind", PARTICLE_LOOK),   // likewise
    PF_COLOR_ROW(ParticleSettings, startColor, "Start color", PARTICLE_LOOK_21),
    PF_COLOR_ROW(ParticleSettings, endColor, "End color", PARTICLE_LOOK_21),
    PF_FLOAT_ROW(ParticleSettings, startSize, 0.005f, 1.0f, 3, "Start size (m)", PARTICLE_LOOK_21, pf::debug_panels::SETTING_LOGARITHMIC, nullptr),
    PF_FLOAT_ROW(ParticleSettings, endSize, 0.005f, 1.0f, 3, "End size (m)", PARTICLE_LOOK_21, pf::debug_panels::SETTING_LOGARITHMIC, nullptr),
    // Chapter 21's look only: Curves blends premultiplied (Chapter 55), its glow adding.
    PF_COMBO_ROW(ParticleSettings, blend, BLEND_LABELS, "Blending", PARTICLE_LOOK_21),
    PF_TOGGLE_ROW(ParticleSettings, flipbook, "Flipbook", PARTICLE_LOOK_CURVES,
                  "Smoke puffs from an atlas baked at setup; off, Chapter 54's round card."),
    PF_FLOAT_ROW(ParticleSettings, softDistance, 0.0f, 1.0f, 2, "Soft intersection (m)", PARTICLE_SOFT,
                 pf::debug_panels::SETTING_HOLDS, nullptr),
    PF_EDITOR_ROW(ParticleSettings, curves, &editCurves, PARTICLE_CURVES),
    // SETTING_HOLDS: the shaders index every pool buffer with this, so even a value typed with Ctrl+click must stay within
    // PARTICLE_CAPACITY, and at least 1 for the reset.
    PF_INT_ROW(ParticleSettings, maxParticles, 1024.0f, 1048576.0f, "Max particles", PARTICLE_POOL_SIZE,
               pf::debug_panels::SETTING_HOLDS | pf::debug_panels::SETTING_LOGARITHMIC),
    PF_TOGGLE_ROW(ParticleSettings, paused, "Paused", PARTICLE_POOL, nullptr),
});
static_assert(pf::debug_panels::settingRowsValid(PARTICLE_ROWS));

// EmissionSettings by row: the clock, and the bursts' editor.
inline constexpr auto EMISSION_ROWS = std::to_array<pf::debug_panels::SettingRow<EmissionSettings, pf::debug_panels::NoBlock, EmissionGroup>>({
    PF_FLOAT_ROW(EmissionSettings, duration, 0.1f, 30.0f, 2, "Duration (s)", EMISSION_CLOCK, pf::debug_panels::SETTING_HOLDS, nullptr),
    PF_TOGGLE_ROW(EmissionSettings, looping, "Looping", EMISSION_CLOCK, nullptr),
    PF_EDITOR_ROW(EmissionSettings, bursts, &editBursts, EMISSION_BURSTS),
});
static_assert(pf::debug_panels::settingRowsValid(EMISSION_ROWS));
#undef PF_STRAIGHT_ROW
#undef PF_FLOAT_ROW
#undef PF_INT_ROW
#undef PF_COMBO_ROW
#undef PF_TOGGLE_ROW
#undef PF_COLOR_ROW
#undef PF_EDITOR_ROW
```

**Build once.** Nobody reads the tables yet. But both checks have to hold:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 /t:SandboxGame
if ($LASTEXITCODE -ne 0) { throw 'The build failed.' }
```

### Packing walks the rows

**`ParticlesDemo.cpp`.** The seven rows with `PF_STRAIGHT_ROW` are the seven numbers that
`packSimulation` only copied. So these lines go, and the loop comes. In place of the whole
function `packSimulation`:

```cpp
ParticleSimulation packSimulation(const ParticleSettings& settings, const ParticleStep& step)
{
    const float spread = glm::radians(settings.spreadDegrees);
    ParticleSimulation simulation{
        .emitterPosition   = glm::vec4(0.0f, settings.emitterHeight, 0.0f,
                                                  (static_cast<uint32_t>(settings.shapeKind) & EMITTER_SHAPE_KIND_MASK) == EMITTER_SHAPE_POINT ? 0.0f : settings.shapeSize),
        .gravity           = glm::vec4(0.0f, -settings.gravity, 0.0f, settings.drag),
        .deltaTime         = step.deltaTime,
        .spreadAngle       = spread,
        .groundHeight      = 0.0f,
        .emitRequest       = step.emitRequest,
        .frameNumber       = step.frameNumber,
        .currentList       = step.currentList,
        .maxParticles      = static_cast<uint32_t>(settings.maxParticles),
        .windSourceCount   = settings.windEnabled ? step.windSources : 0u,
        .emitterShape      = (static_cast<uint32_t>(settings.shapeKind) & EMITTER_SHAPE_KIND_MASK)
                           | (settings.launchOutward ? EMITTER_SHAPE_LAUNCH_OUTWARD : 0u),
    };
    // The seven straight fields come from the rows. `false`: no clamp, because the particles never clamped at packing; their
    // sliders and Record's guards decide what is held.
    debug_panels::packSettingRows(PARTICLE_ROWS, settings, simulation, false);
    return simulation;
}
```

The loop gets `false`. The particles were never clamped when they were packed: type 1e30
into **Speed**, and 1e30 is what the shader gets. The rows keep that as it was. (With the
clock's **Duration** there are 21 such sliders. Ten of them hold a typed value, and eleven
do not. `Record` refuses what would do harm.)

Do not build yet. The loop reads the table now, so the linker looks for the two editors that
stand in it, and they do not exist.

### The two editors move out of the panel

Each is a function of its own now, with the same lines. Above the line
`// The panel's settings from "Sort back to front" to the end of "Pool", a function so a test can draw them. True when`:

```cpp
// The bursts' editor: each slot's time and count. Chapter 54.
void editBursts(EmissionSettings& emission)
{
}
```

**Move.** In `ParticlesDemo.cpp`, cut 13 lines, from
`        for (int i = 0; i < EmissionSettings::MAX_BURSTS; ++i)` through `        }`. (Below
them: `    }`, an empty line, then `    if (ImGui::CollapsingHeader("Forces"))`.) Paste them
between the braces of the new function, 4 spaces further to the left. In their place:

```cpp
        editBursts(settings.emission);
```

Under `editBursts`:

```cpp
// The Curves look's keys (Chapter 54): life 0 is birth and 1 the end of a particle's life.
void editCurves(ParticleSettings& settings)
{
}
```

**Move.** In `ParticlesDemo.cpp`, cut 13 lines, from
`        drawKeys("Color", settings.curves.color, [](GradientKey& key) {` through
`        drawCurve("Coverage", "Coverage", settings.curves.coverage, MAX_PARTICLE_COVERAGE);   // Chapter 55`.
(Below them: `    }`.) Paste them between the braces of the new function, 4 spaces further
to the left. In their place:

```cpp
        editCurves(settings);
```

And in place of the line
`    // Chapter 54: the Curves look's keys. Life 0 is birth and 1 the end of a particle's life.`:

```cpp
    // Chapter 54: the Curves look's keys.
```

### Checkpoint 7: seven numbers out of the table

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 '/t:SandboxGame;TutorialSettingRowsTests'
if ($LASTEXITCODE -ne 0) { throw 'The build failed.' }
& .\Build\Artifacts\Debug\TutorialSettingRowsTests\TutorialSettingRowsTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialSettingRowsTests failed.' }
```

There must be 0 warnings, and the test, still at stage 1, ends as before:

```text
PASS: settings rows, stage 1 (2080 checks)
```

It holds your loop against the old `packSimulation`, and a panel with two editors against
the old panel. Nobody draws the particles' rows yet.

### Drawing every kind

**`DemoPanel.h`.** `drawSettingRows` knows only sliders so far. It gets a branch for each
kind. In place of the three comment lines above it:

```cpp
// Draws each row of `group`, in table order, with the guarded call its kind needs, then its note. Returns whether a slider,
// combo, checkbox or colour changed; an editor's own changes are not counted. A group that draws no row is a mistake in
// the caller.
```

**Write it:** the branches, in place of the line that begins with
`        changed |= sliderFloat(row.label`. These are the calls that the panel used before.
They stand in `DemoPanel.h`, too: `combo(label, value, items, itemCount)`,
`sliderInt(label, value, min, max, "%d", flags)`, `checkbox(label, value)` and
`colorEdit4(label, values)`. An editor is called with the settings. Then comes the gray
text, if the row has one. And `SETTING_LOGARITHMIC`, which nobody reads yet, becomes
`ImGuiSliderFlags_Logarithmic`. **Be careful with the order:** a list is a row with an
`int`, too.

<details>
<summary>Check your answer</summary>

```cpp
        if ((row.flags & SETTING_LOGARITHMIC) != 0) { flags |= ImGuiSliderFlags_Logarithmic; }
        if (row.member)       { changed |= sliderFloat(row.label, &(settings.*row.member), row.range.min, row.range.max, FORMAT[row.decimals], flags); }
        else if (row.items)   { changed |= combo(row.label, &(settings.*row.integer), row.items, row.itemCount); }
        else if (row.integer) { changed |= sliderInt(row.label, &(settings.*row.integer), static_cast<int>(row.range.min), static_cast<int>(row.range.max), "%d", flags); }
        else if (row.toggle)  { changed |= checkbox(row.label, &(settings.*row.toggle)); }
        else if (row.color)   { changed |= colorEdit4(row.label, settings.*row.color); }
        else if (row.editor)  { row.editor(settings); }
        if (row.note)         { ImGui::TextDisabled("%s", row.note); }
```

`items` is asked before `integer`. Otherwise each list would be a slider. An editor does not
say whether it changed something, and the panel never asked.

</details>

### The particles' panel from the rows

In place of the whole function `drawParticleSettings` (the comment above it stays):

```cpp
bool drawParticleSettings(ParticleSettings& settings, EmissionSchedule& schedule, WindSources& wind,
                          bool& checkOrder, const std::string& orderVerdict)
{
    using pf::debug_panels::drawSettingRows;
    bool reset = false;
    // Chapter 55, section 3. Unsorted covering particles are shown only as the problem, and say so.
    drawSettingRows(PARTICLE_ROWS, PARTICLE_SORT, settings);
    if (!settings.sortBackToFront && coversAnything(settings))
    {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.75f, 0.2f, 1.0f));
        ImGui::TextWrapped("Sort is off: these particles cover, so they flicker where they overlap. This is the order problem, not the look.");
        ImGui::PopStyleColor();
    }
    // Chapter 55, section 4: checks the next sorted frame's order from the GPU's own keys.
    if (settings.sortBackToFront && ImGui::Button("Check order")) { checkOrder = true; }
    if (!orderVerdict.empty()) { ImGui::TextWrapped("%s", orderVerdict.c_str()); }

    // The counts stay in view; each group of controls folds away under its name (Chapter 09 section 6).
    if (ImGui::CollapsingHeader("Shape"))
    {
        drawSettingRows(PARTICLE_ROWS, PARTICLE_SHAPE, settings);
    }

    if (ImGui::CollapsingHeader("Emitter"))
    {
        drawSettingRows(PARTICLE_ROWS, PARTICLE_EMITTER, settings);
    }

    if (ImGui::CollapsingHeader("Emission"))
    {
        EmissionSettings& emission = settings.emission;
        drawSettingRows(EMISSION_ROWS, EMISSION_CLOCK, emission);
        drawSettingRows(PARTICLE_ROWS, PARTICLE_PREWARM, settings);
        if (ImGui::Button("Play")) { schedule.Play(); }
        ImGui::SameLine();
        if (ImGui::Button("Stop")) { schedule.Stop(); }
        ImGui::Text("Effect time %.2f s  (%s)", schedule.Time(emission),
                    schedule.IsFinished() ? "finished" : schedule.IsPlaying() ? "playing" : "stopped");
        ImGui::Text("Bursts fired %llu", static_cast<unsigned long long>(schedule.BurstsFired()));
        ImGui::TextDisabled("A burst is a time on the clock and a count; zero is unused.");
        drawSettingRows(EMISSION_ROWS, EMISSION_BURSTS, emission);
    }

    if (ImGui::CollapsingHeader("Forces"))
    {
        drawSettingRows(PARTICLE_ROWS, PARTICLE_FORCES, settings);
    }

    if (ImGui::CollapsingHeader("Local wind (Chapter 52)"))
    {
        drawSettingRows(PARTICLE_ROWS, PARTICLE_WIND_ON, settings);
        ImGui::Text("Invisible sources: %u / %u", wind.Count(), uint32_t(PARTICLE_WIND_CAPACITY));
        drawSettingRows(PARTICLE_ROWS, PARTICLE_WIND, settings);
        const auto emit = [&](int shape) {
            WindSourceDescription source;
            source.radius = settings.windRadius;
            source.lifetime = settings.windLifetime;
            source.driftVelocity.x = settings.windDrift;
            if (shape == 0) { source.angularSpeed = 3.0f; source.linearVelocity.y = 1.0f; }
            if (shape == 1) { source.linearVelocity = {7.0f, 1.0f, 0.0f}; }
            if (shape == 2) { source.radialSpeed = 10.0f; }
            if (wind.Emit(source)) { settings.windEnabled = true; }
        };
        if (ImGui::Button("Emit swirl")) { emit(0); }
        ImGui::SameLine();
        if (ImGui::Button("Emit gust")) { emit(1); }
        ImGui::SameLine();
        if (ImGui::Button("Emit blast")) { emit(2); }
        if (ImGui::Button("Clear wind sources")) { wind.Clear(); }
        ImGui::TextDisabled("Emit near the fountain at (0, 2, 0). Sources drift and fade.");
        ImGui::TextDisabled("At 16 sources, wait for one to fade or clear them before emitting.");
    }

    if (ImGui::CollapsingHeader("Look"))
    {
        drawSettingRows(PARTICLE_ROWS, PARTICLE_LOOK, settings);
        if (settings.lookKind == LOOK_CHAPTER_21)
        {
            // Chapter 21's look: two colours, two sizes and its blending.
            drawSettingRows(PARTICLE_ROWS, PARTICLE_LOOK_21, settings);
        }
        if (settings.lookKind == LOOK_CURVES)   // Chapter 55, section 5
        {
            drawSettingRows(PARTICLE_ROWS, PARTICLE_LOOK_CURVES, settings);
        }
        drawSettingRows(PARTICLE_ROWS, PARTICLE_SOFT, settings);
    }

    // Chapter 54: the Curves look's keys.
    if (settings.lookKind == LOOK_CURVES && ImGui::CollapsingHeader("Curves"))
    {
        drawSettingRows(PARTICLE_ROWS, PARTICLE_CURVES, settings);
    }

    if (ImGui::CollapsingHeader("Pool"))
    {
        // The size's reset; its row holds a typed value (the reason is on the row).
        reset |= drawSettingRows(PARTICLE_ROWS, PARTICLE_POOL_SIZE, settings);
        drawSettingRows(PARTICLE_ROWS, PARTICLE_POOL, settings);
        reset |= ImGui::Button("Reset");
    }

    return reset;
}
```

What is left between the calls are the buttons, the counters, the conditions and the
warnings.

### Checkpoint 8: the particles' panel out of a table

In `SettingRowsTests.cpp`, in place of the line with the stage:

```cpp
#define PF_TEST_STAGE 2   // raised in sections 3, 5 and 6 of the lesson, and in section 1 of Chapter 56
```

Build the game and six tests, and run them:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 '/t:SandboxGame;TutorialSettingRowsTests;TutorialMirrorBatchTests;TutorialDeclaredFrameTests;TutorialParticleEffectTests;TutorialParticleSmokeTests;TutorialUiScaleTests'
if ($LASTEXITCODE -ne 0) { throw 'The build failed.' }
foreach ($test in 'TutorialSettingRowsTests', 'TutorialMirrorBatchTests', 'TutorialDeclaredFrameTests', 'TutorialParticleEffectTests', 'TutorialParticleSmokeTests', 'TutorialUiScaleTests')
{
    & ".\Build\Artifacts\Debug\$test\$test.exe"
    if ($LASTEXITCODE -ne 0) { throw "$test failed." }
}
```

There must be 0 warnings, and all of them pass. Two lines of the new one are these. The
second is its last:

```text
PASS: the lesson's 34 settings members
PASS: settings rows, stage 2 (2141 checks)
```

Now look for yourself:

```powershell
& ./Build/Artifacts/Debug/SandboxGame/SandboxGame.exe --demo Particles
```

Open each group: the same controls in the same order. Choose "Firework" under **Preset**,
and then "Smoke". Both look and move as before.

(Click the lists **Shape** and **Look**, too. If they did not open before, they do now. The
test does not notice: it compares what is shown, and what stands behind `##` is not shown.)

If something fails, [page 1 says](SettingsAsRows.md#when-stage-0-fails) whose mistake it is. A range of the particles stands as
two numbers in your row. So here a range can be wrong, too.

**Predict:** **Max particles** has a logarithmic slider. Take the flag away. In
`ParticlesDemo.h`, the second line of its row becomes:

```cpp
               pf::debug_panels::SETTING_HOLDS),
```

Does it still build? And what does the test notice: the packing, what is typed in, or the
picture of the panel?

<details>
<summary>Check your answer</summary>

It builds. A slider without that flag is a good row. And only the picture is different. The
same numbers are packed, and a typed number is the same as before. But the handle of the
slider stands at another place. The test names the first point that differs, and the control
that it belongs to:

```text
FAIL: particle panel: drawParticleSettings against the copy (text, then draw list): case 'particles-default-look0': vertex 4832 differs (copy 371.400024,1306.000000, live 65.041061,1306.000000), in the widget 'Max particles'
FAIL: 33 of 2141 checks, stage 2
```

</details>

Put the flag back.

---

## 6. What a preset leaves alone, and where the line is

A preset is a look, so it replaces the settings of the particles. But not all of them.
`applyPreset`, from Chapter 54, knows which ones stay yours. This is the last list of
settings that you have written by hand.

**Work it out:** read `applyPreset` in `ParticlesDemo.cpp`. Which settings survive when
somebody chooses a preset? One of them is neither kept nor replaced: which one, and what
decides about it? And if you add a setting tomorrow and write nothing here, whose is it?

<details>
<summary>Check your answer</summary>

The function begins with the values of the preset. Then eight lines give something back to
you: the soft distance, the size of the pool, **Paused**, and the five settings of the local
wind. **Sort back to front** has a rule of its own: a preset that covers turns it on, and
any other leaves it as it was. (And `preset` becomes the number that you have chosen.) A new
setting is the preset's, until somebody writes a ninth line here, far away from its row.

</details>

So the row itself will say it, with a flag, `SETTING_KEPT`. And one loop copies the settings
whose rows have it.

**`SettingRows.h`.** In place of the comment line `// ImGuiSliderFlags_Logarithmic.`:

```cpp
// ImGuiSliderFlags_Logarithmic. SETTING_KEPT is no widget flag: keepSettingRows copies the row's value, so a preset leaves
// it as the person set it.
```

Under `    SETTING_LOGARITHMIC = 1 << 1,`:

```cpp
    SETTING_KEPT        = 1 << 2,
```

**Work it out:** for one kind of row this flag would be a promise that nobody can keep.
Which kind?

<details>
<summary>Check your answer</summary>

An editor. Its row has a function, but no pointer to the values that this function changes.
So there is nothing that the loop could copy.

</details>

That becomes a rule, too. In place of the comment line
`//  - a range whose min is above its max breaks std::clamp.`:

```cpp
//  - a range whose min is above its max breaks std::clamp;
//  - an editor is never kept, because an editor row holds no pointer to its values, so there is nothing for
//    keepSettingRows to copy.
```

and under the line `        if (row.range.min > row.range.max) { return false; }`:

```cpp
        if ((row.flags & SETTING_KEPT) != 0 && row.editor != nullptr) { return false; }
```

**Write it:** `keepSettingRows(rows, from, to)`, at the end of the file, above the line that
closes the namespace. `from` and `to` are both `Settings`. For each row with the flag it
copies the setting from the one to the other, whatever kind it is. (An array cannot be
assigned as a whole. So a color goes number by number.)

<details>
<summary>Check your answer</summary>

```cpp
// Copies each SETTING_KEPT row from `from` to `to`: what a preset leaves as the person set it. The colour is copied
// channel by channel, because an array member cannot be assigned whole. An editor row is never kept (the validator refuses
// it), so this never meets one.
template <class Settings, class Block, class Group, std::size_t Count>
void keepSettingRows(const std::array<SettingRow<Settings, Block, Group>, Count>& rows, const Settings& from, Settings& to)
{
    for (const SettingRow<Settings, Block, Group>& row : rows)
    {
        if ((row.flags & SETTING_KEPT) == 0) { continue; }
        if (row.member != nullptr) { to.*(row.member) = from.*(row.member); }
        else if (row.integer != nullptr) { to.*(row.integer) = from.*(row.integer); }
        else if (row.toggle != nullptr) { to.*(row.toggle) = from.*(row.toggle); }
        else if (row.color != nullptr)
        {
            for (int channel = 0; channel < 4; ++channel) { (to.*(row.color))[channel] = (from.*(row.color))[channel]; }
        }
    }
}
```

</details>

**`ParticlesDemo.h`.** The macro for checkboxes has no place for a flag yet. In place of its
two lines:

```cpp
#define PF_TOGGLE_ROW(S, M, LABEL, GROUP, FLAGS, NOTE) \
    { .name = #M, .label = LABEL, .group = GROUP, .flags = FLAGS, .toggle = &S::M, .note = NOTE }
```

In place of the last comment line above the table,
`// (where the block holds it straight), its range, the control's label, the group that draws it and its flags.`:

```cpp
// (where the block holds it straight), its range, the control's label, the group that draws it and its flags
// (SETTING_KEPT: a preset leaves it as you set it).
```

Now the rows, from top to bottom. Each checkbox says `SETTING_KEPT` or 0 now. **Sort back to
front** says 0, because its own rule comes after the loop and would overwrite it. In place
of its row:

```cpp
    // Not kept: applyPreset's own line decides Sort.
    PF_TOGGLE_ROW(ParticleSettings, sortBackToFront, "Sort back to front", PARTICLE_SORT, 0, nullptr),
```

**Launch outward** belongs to the preset. In place of its row:

```cpp
    PF_TOGGLE_ROW(ParticleSettings, launchOutward, "Launch outward", PARTICLE_SHAPE, 0, nullptr),
```

The local wind is yours. In place of the ten lines from the row of `windEnabled` through the
row of `windDrift`:

```cpp
    PF_TOGGLE_ROW(ParticleSettings, windEnabled, "Enable local wind", PARTICLE_WIND_ON, pf::debug_panels::SETTING_KEPT,
                  nullptr),
    PF_STRAIGHT_ROW(ParticleSettings, ParticleSimulation, windResponseRate, 0.0f, 10.0f, 2, "Wind response (per s)", PARTICLE_WIND,
                    pf::debug_panels::SETTING_HOLDS | pf::debug_panels::SETTING_KEPT,
                    "Next source: radius, lifetime and drift apply when emitted."),
    PF_FLOAT_ROW(ParticleSettings, windRadius, 0.5f, 12.0f, 2, "Source radius (m)", PARTICLE_WIND,
                 pf::debug_panels::SETTING_HOLDS | pf::debug_panels::SETTING_KEPT, nullptr),
    PF_FLOAT_ROW(ParticleSettings, windLifetime, 0.5f, 20.0f, 2, "Source lifetime (s)", PARTICLE_WIND,
                 pf::debug_panels::SETTING_HOLDS | pf::debug_panels::SETTING_KEPT, nullptr),
    PF_FLOAT_ROW(ParticleSettings, windDrift, -2.0f, 2.0f, 2, "Source drift +X (m/s)", PARTICLE_WIND,
                 pf::debug_panels::SETTING_HOLDS | pf::debug_panels::SETTING_KEPT, nullptr),
```

**Flipbook** belongs to the preset. In place of the first line of its row:

```cpp
    PF_TOGGLE_ROW(ParticleSettings, flipbook, "Flipbook", PARTICLE_LOOK_CURVES, 0,
```

The soft distance is yours. In place of its row:

```cpp
    PF_FLOAT_ROW(ParticleSettings, softDistance, 0.0f, 1.0f, 2, "Soft intersection (m)", PARTICLE_SOFT,
                 pf::debug_panels::SETTING_HOLDS | pf::debug_panels::SETTING_KEPT, nullptr),
```

So is the size of the pool. In place of the last line of its row:

```cpp
               pf::debug_panels::SETTING_HOLDS | pf::debug_panels::SETTING_LOGARITHMIC |
               pf::debug_panels::SETTING_KEPT),
```

And **Paused**. In place of its row:

```cpp
    PF_TOGGLE_ROW(ParticleSettings, paused, "Paused", PARTICLE_POOL, pf::debug_panels::SETTING_KEPT, nullptr),
```

In the second table nothing is kept. In place of the row of `looping`:

```cpp
    PF_TOGGLE_ROW(EmissionSettings, looping, "Looping", EMISSION_CLOCK, 0, nullptr),
```

**`ParticlesDemo.cpp`.** The eight lines become one call. In place of the 18 lines from
`// Replaces the settings a preset names, its prewarm included. Paused, the pool, the soft distance`
through the `}` that ends `applyPreset`:

```cpp
// Replaces the settings a preset names, its prewarm included. The rows marked SETTING_KEPT name what belongs to the
// person at the panel, not to a look. Chapter 55: a preset that covers arrives sorted; one that only glows leaves Sort as
// it was.
static void applyPreset(ParticleSettings& settings, int index)
{
    ParticleSettings applied = PRESETS[index].values;
    applied.preset = index;
    debug_panels::keepSettingRows(PARTICLE_ROWS, settings, applied);
    // Sort's own line, after the walk: a covering preset turns the sort on whatever the person had, so Sort is not a kept
    // row (a flag on it would be overwritten here).
    applied.sortBackToFront = coversAnything(applied) || settings.sortBackToFront;
    settings = applied;
}
```

**`SettingRowsTests.cpp`**, in place of the line with the stage, for the last time in this
lesson:

```cpp
#define PF_TEST_STAGE 3   // raised in sections 3, 5 and 6 of the lesson, and in section 1 of Chapter 56
```

### Checkpoint 9: a preset walks the rows

Build the game and nine tests, and run them:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 '/t:SandboxGame;TutorialSettingRowsTests;TutorialMirrorBatchTests;TutorialGrassWindTests;TutorialDeclaredFrameTests;TutorialUiScaleTests;TutorialWorldWindTests;TutorialWorldWindTurnTests;TutorialParticleEffectTests;TutorialParticleSmokeTests'
if ($LASTEXITCODE -ne 0) { throw 'The build failed.' }
foreach ($test in 'TutorialSettingRowsTests', 'TutorialMirrorBatchTests', 'TutorialGrassWindTests', 'TutorialDeclaredFrameTests', 'TutorialUiScaleTests', 'TutorialWorldWindTests', 'TutorialWorldWindTurnTests', 'TutorialParticleEffectTests', 'TutorialParticleSmokeTests')
{
    & ".\Build\Artifacts\Debug\$test\$test.exe"
    if ($LASTEXITCODE -ne 0) { throw "$test failed." }
}
```

There must be 0 warnings, and all of them pass. The new test ends like this:

```text
PASS: no EMISSION_ROWS row is flagged SETTING_KEPT (nothing keeps emission rows)
PASS: kept rows: exactly the eight a preset leaves alone (17 cases)
PASS: keepSettingRows copies a kept float, int, toggle and colour
PASS: keepSettingRows leaves an unkept float alone
PASS: settings rows, stage 3 (2161 checks)
```

And one of its older lines,
`presets: SetPreset against the copy's keepWhatAPresetLeaves (72 cases)`, now holds your
loop against your eight old lines. It puts the settings into eight different states, one
after the other: the defaults, then twice with all eight of your own settings changed, once
with the sort and once without it, and then five times at random. From each of them it
chooses each of the eight presets, and one that does not exist, and compares.

**Predict:** take the flag away from the row of `windRadius`. Its second line becomes:

```cpp
                 pf::debug_panels::SETTING_HOLDS, nullptr),
```

Does it build? And from one of the eight states you cannot see the mistake. Which one is
that?

<details>
<summary>Check your answer</summary>

It builds. The test fails from seven of the eight states, and with every preset. This is its
first complaint. *Copy* is your old code, which has kept the 7 m, and *live* is the program:

```text
FAIL: presets: SetPreset against the copy's keepWhatAPresetLeaves: preset 'fountain' from start 'kept-sort-on': member windRadius: copy 0x40e00000 (7), live 0x40a00000 (5)
```

The eighth state is the default one. There the radius is 5 m, and in the preset it is 5 m as
well. So it makes no difference who wins. It is the same luck as in the first attempt of
this lesson. Two more lines name the row itself:

```text
FAIL: kept rows: exactly the eight a preset leaves alone: eight rows are kept: 7 rows are kept
FAIL: kept rows: exactly the eight a preset leaves alone: row windRadius is kept: windRadius is not marked SETTING_KEPT
```

</details>

Put the flag back.

### Places, counted honestly

| You want to | Before this lesson | Now |
| --- | --- | --- |
| add a wind setting for the grass | 7 places: two members, a range, a row, a packing line, a slider, and the size of the table | 5: two members, a range, a row, and the size |
| add a number for the particles that is copied straight | 4: two members, a slider, a packing line | 3: two members and a row |
| have a preset leave it alone | one line more, in `applyPreset` | a flag in its row (the macros for lists and colors have no place for one yet) |
| change a label, or a range of the particles | 1, the slider | 1, the row |
| change a range of the grass | 1, its constant | the same |
| put a button between two controls | the button | the button, a new group, and a second call |

In both columns a new number also makes its block longer, and an assert beside the block
wants the new size. And a new setting of the grass wants a place in two lists of Chapter
53's test.

As long as the copy is there, every such change also wants a line in the copy, and one in
the lists of the supplied test. So the first chapter that changes these settings, 56,
deletes the copy. And the rows save places, not lines: this lesson adds 628 lines and takes
358 away.

### Where the line is

Not everything is a row now. These have stayed lines of their own:

- **What is converted when it is packed:** a part of a `vec4`, radians, a color, a word made
  out of two settings. A row copies one `float` into one `float`.
- **What an editor does inside,** and the conditions around a group.
- **`preset`.** To choose one is not to change a number. It replaces the settings, turns the
  camera and resets the pool.
- **Buttons, counters and warnings.**
- **The other demos,** and the other sliders of the grass. Together that is more than eighty
  sliders, and fewer than half of them are copied straight. For the rest the row would have
  no `field`. But the `field` was the part that closed the hole of section 1.

<details>
<summary>If you have read Chapter 45: the same idea, with another job</summary>

[Chapter 45, section 2](45-Scene-Documents-And-Properties.md#2-bind-a-name-to-a-real-member) binds a name to a member in the same way, with a pointer to it. But
it serves an editor: its commands and its panel. That panel ([section 4](45-Scene-Documents-And-Properties.md#4-generate-controls-from-the-described-values)) finds the control
from the type alone. It knows no range, no format, no group, and no place in a block.

The greatest difference is the name. Chapter 45 writes its names out. So you can rename a
member in C++, and a command that uses the old name goes on working. Here the name *is* the
member's. If you rename a member of the grass, its `--grass-response` changes, too, and so
does the line of **Log values**.

</details>

<details>
<summary>What Chapter 56 will change</summary>

[Chapter 56](56-Everything-Bends.md) moves thirteen of the grass's settings into the wind of the whole world:
another struct and another block. Four functions that go through the grass's table become
templates because of that. It deletes `SettingsByHand.h`, and the test goes on without it.
If you want to see later how all of this looked by hand: the tag
`checkpoints/settings-by-hand` marks the last commit that has the file.

</details>

<details>
<summary>What nothing catches</summary>

- The same mistake in your old code and in the row. Only the tests of the older chapters can
  find that.
- A shader that reads the wrong member, or none.
- A packing line that somebody has left beside the loop. Today it writes the same number.
  Later it will not.
- A row of the grass with the range of another setting, if the numbers are the same.
- What the copy and the rows have in common: the ranges of the grass, the entries of the
  lists, the presets, the defaults, and the sliders themselves.
- Tooltips, and a list while it is open.
- In Release: a group without a row. It draws nothing, and nobody stops you.
- Most of what `Record` really pushes, if the settings are not the defaults.

</details>

---

# Part 2 — Read a SPIR-V module (section 7)

Until now you stood on the side of the program, which writes the bytes. The compiled shader
is the other side. It states what it expects, and the SDK has a tool that turns it into
text. In this part you type no code.

## 7. What the end pass declares

`ParticleEnd.comp.glsl` is the smallest shader of the particles. In Chapter 57, [section 7](FrameDeclaredLifeAndParticles.md#7-particles-declared-and-the-first-rule-breaks),
you said what its pass does: it reads `m_counters` and writes `m_indirect`. This is its
`main`:

```text
void main()
{
    // Six vertices make one camera-facing quad; one instance per live particle.
    uint next = 1u - simulation.currentList;
    indirect.draw = DrawIndirectCommand(6u, counters.aliveCount[next], 0u, 0u);
}
```

It includes `ParticleBuffers.glsl`, as all of Chapter 21's compute passes do. That declares
five buffers at set 0, bindings 0 to 4, and a push constant block with a
`ParticleSimulation` in it.

**Predict**, and write it down:

1. Which of the five bindings does `main` use? Will the others be in the compiled module?
   And what does the optimizer do with them?
2. At which byte of the block does `speed` stand, the number that one of your rows writes?
3. And at which byte `gravity.w`?
4. How long is the whole block?
5. Why can no row write into `gravity.w`?

### Compile it yourself

The build has compiled this shader already. But Debug puts the whole source text into the
module, with the paths of your PC. So compile it once more without that (`-g` is missing
here), into your folder for temporary files, and turn it into text. In PowerShell, at the
root of your tree:

```powershell
& "$env:VULKAN_SDK\Bin\glslc.exe" -fshader-stage=compute --target-env=vulkan1.3 -O0 -I Shaders\Include Shaders\Particles\ParticleEnd.comp.glsl -o "$env:TEMP\ParticleEnd.spv"
& "$env:VULKAN_SDK\Bin\spirv-dis.exe" "$env:TEMP\ParticleEnd.spv" -o "$env:TEMP\ParticleEnd.spvasm"
```

And once more with `-O`, as Release does it:

```powershell
& "$env:VULKAN_SDK\Bin\glslc.exe" -fshader-stage=compute --target-env=vulkan1.3 -O -I Shaders\Include Shaders\Particles\ParticleEnd.comp.glsl -o "$env:TEMP\ParticleEnd.O.spv"
& "$env:VULKAN_SDK\Bin\spirv-dis.exe" "$env:TEMP\ParticleEnd.O.spv" -o "$env:TEMP\ParticleEnd.O.spvasm"
```

Open `ParticleEnd.spvasm` in your editor. With SDK 1.4.357, the guide's, it has 200 lines:

| Lines | What |
| --- | --- |
| 1-13 | the header, and where the shader begins |
| 14-77 | names, for people |
| 78-136 | decorations |
| 137-184 | types, constants, and the global variables |
| 185-200 | `main` |

> **Jump:** everything in a module has a number, its **id**: each type, each variable, each
> result. `spirv-dis` prints the name beside it if there is one, such as `%main`, and
> otherwise the number, `%20`. A **decoration** says something about an id, in a line of its
> own: `OpDecorate %__1 Binding 3` says that this variable is binding 3. The set and the
> binding from your `layout(...)`, and the places that the rules of `std430` give to the
> members, arrive here as decorations. The driver reads the same lines.

### The numbers: where does speed stand?

Look for `"speed"` among the names. The line has the number of the member. Then look among
the decorations for the same member of `%ParticleSimulation`. **Work it out:** answer
questions 2, 3 and 4 from the file. (`gravity` is a `vec4`. And for the length of the block
you need its last member, and that one's type.)

<details>
<summary>Check your answer</summary>

`speed` is member 3. These are the lines for `gravity`, for `speed`, and for the last
member, `emitterShape`:

```text
               OpMemberDecorate %ParticleSimulation 1 Offset 16
               OpMemberDecorate %ParticleSimulation 3 Offset 36
               OpMemberDecorate %ParticleSimulation 17 Offset 92
```

2. `speed` stands at byte 36.
3. `gravity` begins at 16. `x` is at 16, `y` at 20, `z` at 24, and `w` at 28.
4. The last member begins at 92. It is a `uint`, 4 bytes. So the block has 96 bytes. That is
   what `ParticleTypes.h` asserts, and it is the size of your push constants. No byte in it
   is free: the next number that you add makes it longer.

</details>

**Question 5** is about C++, not about the shader. Look once more at the type of a row's
`field`.

<details>
<summary>Check your answer</summary>

It is a `float ParticleSimulation::*`, so it names *one* `float` of the block. `gravity` is
a member, but it is no `float`. And `w` is a member of a member. For that you would need two
pointers, one after the other. (Chapter 45 has such a second pointer.) So the drag goes to
byte 28 in a line of its own, in `packSimulation`.

</details>

### The buffers: what is declared?

Look for ` Binding `, with a space on each side. **Work it out:** are all five there, or
only those that "end" needs? Which variable is binding 4? And why does the push constant
block have none?

<details>
<summary>Check your answer</summary>

All five, 0 to 4, and all in set 0. Binding 4 is `%__0`:

```text
               OpDecorate %__0 Binding 4
               OpDecorate %__0 DescriptorSet 0
```

A push constant block is no descriptor, so it needs no binding. What a variable is stands in
its type. The block's says `PushConstant` (lines 146 and 147). A buffer's says
`StorageBuffer`:

```text
%_ptr_StorageBuffer_IndirectBuffer = OpTypePointer StorageBuffer %IndirectBuffer
        %__0 = OpVariable %_ptr_StorageBuffer_IndirectBuffer StorageBuffer
```

(The names look odd because your blocks have none: behind the closing brace of a `buffer`
block there is only a semicolon. `spirv-dis` has to print something, so it numbers them in
the order in which they appear.)

</details>

### main: what is used?

At `-O0` nothing is taken out, so a declaration alone says little. What a shader *uses* you
can only see in `main`. **Work it out:** which of the six global variables do lines 188 to
198 name, `%_` and `%__0` to `%__4`? Which of them are read, and which is written? And where
do you find `1u - currentList`?

```text
         %20 = OpAccessChain %_ptr_PushConstant_uint %_ %int_0 %int_13
         %21 = OpLoad %uint %20
         %22 = OpISub %uint %uint_1 %21
               OpStore %next %22
         %37 = OpLoad %uint %next
         %39 = OpAccessChain %_ptr_StorageBuffer_uint %__1 %int_0 %int_0 %37
         %40 = OpLoad %uint %39
         %43 = OpCompositeConstruct %DrawIndirectCommand_0 %uint_6 %40 %uint_0 %uint_0
         %45 = OpAccessChain %_ptr_StorageBuffer_DrawIndirectCommand %__0 %int_0 %int_2
         %46 = OpCopyLogical %DrawIndirectCommand %43
               OpStore %45 %46
```

<details>
<summary>Check your answer</summary>

`OpAccessChain` goes into a variable, one member after the other. `%_ %int_0 %int_13` is the
push constant block, its member `simulation`, and in that number 13, `currentList`. `OpISub`
is the subtraction.

`%__1` is binding 3, the counters. `OpLoad` reads one of them. `%__0` is binding 4, the
arguments, and `OpStore` writes its member 2, `draw`. These are the two uses of Chapter 57,
`ComputeRead` and `ComputeWrite`.

</details>

<details>
<summary>Why are there two structs with the name DrawIndirectCommand?</summary>

One is the struct as it lies in the buffer, with an `Offset` for each member. The other is
the same struct as a plain value, without them:

```text
%DrawIndirectCommand_0 = OpTypeStruct %uint %uint %uint %uint
```

`main` puts the plain one together. `OpCopyLogical` copies it, member by member, into the
one with the offsets, and that is stored.

</details>

### With -O: what is left?

Now open `ParticleEnd.O.spvasm`. It has 97 lines, and all the names are gone. Compare line 9
in the two files. It names the stage, the function, and the global variables. In the first
file (the line below it is your `local_size_x`):

```text
               OpEntryPoint GLCompute %main "main" %_ %__0 %__1 %__2 %__3 %__4
               OpExecutionMode %main LocalSize 1 1 1
```

and in the second one:

```text
               OpEntryPoint GLCompute %4 "main" %15 %28 %36
```

**Work it out:** three of the six variables are left. Which ones? And is the push constant
block shorter now, because "end" reads only 4 of its 96 bytes?

<details>
<summary>Check your answer</summary>

The block, binding 4 and binding 3. Nobody used the others, so they are gone. That answers
question 1. But a block that is used stays whole: all 18 offsets are still there, in lines
11 to 28.

So a module says at `-O0` what the source has declared, and at `-O` what the shader uses.

A newer SDK can take out more. With 1.4.363 the plain struct is gone as well, and `main`
builds the one with the offsets directly:

```text
         %46 = OpCompositeConstruct %_struct_24 %uint_6 %40 %uint_0 %uint_0
```

</details>

### Checkpoint 10: the two sides

You do not have to look for the bindings. In PowerShell:

```powershell
Select-String -Path "$env:TEMP\ParticleEnd.O.spvasm" -Pattern ' Binding ' | ForEach-Object { $_.Line }
```

It prints two lines. (With another SDK the numbers behind `%` may be different.)

```text
               OpDecorate %28 Binding 4
               OpDecorate %36 Binding 3
```

Now put the module beside your code. In `ParticlesDemo.cpp` open `CreateDescriptors`, and
the push constants in `CreateComputePipelines`. **Work it out:** which bindings do you
create that this module does not have, and why does that do no harm? And how many bytes do
you push?

<details>
<summary>Check your answer</summary>

Your set has six bindings. 0 to 4 are the storage buffers. 5 is the scene's depth, for the
fragment shader, and no compute shader declares it. The pipelines also have a second set
with the wind sources, and "end" reads no wind. A layout may offer more than a shader uses.
It must not offer less.

You push `sizeof(ParticleSimulation)`, from byte 0 on, for the compute stage: the 96 bytes
from above. In [Chapter 8, section 8](08-Resources-And-Descriptors.md#8-one-layout-two-languages) C++ checked its side with `static_assert`. Here you
have seen the other side.

</details>

### Going further: a walker, as an exercise

[Chapter 6, section 8](06-Shaders-And-Pipelines.md#8-when-the-second-pipeline-arrives) left you with layouts that you write by hand. A small program of your
own could compare them with the shader: it goes through the words of a module, collects each
binding with its kind and the offsets of the block, and holds them against the layout that
you create.

It stays an exercise, and there is no code for it here: it finds nothing that validation
does not find as well. And it cannot see what you put into a descriptor, or which stages you
name when you push.

## Exit check

In Debug, under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses):

- [ ] The supplied test ends with `PASS: settings rows, stage 3 (2161 checks)`. It still
      compares the rows with your copy.
- [ ] All other tests of checkpoint 9 pass.
- [ ] `--demo Grass`: **Wind response** has its six groups, and **Log values** prints the
      same line as before.
- [ ] `--demo Particles`: turn the local wind on, and change **Max particles**. **Sort back to
      front** has no tick. Then choose "Smoke". The wind and the pool stay as you set them.
      But **Sort back to front** is on now, because smoke covers.
- [ ] Take the row of `speed` out of `PARTICLE_ROWS`, and build. There is no warning, as in
      checkpoint 1. But now the supplied test names `speed`. Put the row back.
- [ ] The module compiled with `-O` has two bindings, and the push constant block ends at
      byte 96.
- [ ] `SettingsByHand.h` is still there. [Chapter 56, section 1](56-Everything-Bends.md#1-a-front-is-a-fact-of-the-island) deletes it.

[Chapter 56, Everything Bends](56-Everything-Bends.md), is read after this lesson.

Back to the island, if you leave 56 out: [43 — Waves to the Shore](43-Waves-To-The-Shore.md),
if you have not done it yet.
