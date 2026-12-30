# Settings as Rows, and What a Shader Declares

> **The finished program.** You type this chapter into it, as it was on the day before. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**The settings lesson's pages:** **1. Sections 1 to 4 — Settings as rows** · [2. Sections 5
to 7 — Every kind of setting, and a SPIR-V module](SettingsAsRowsParticles.md).

**Goal:** every setting is written down once. In Chapters 21, 52, 53 and 54 you added many
settings by hand. Each time the same name went into five or six places: a member, a range, a
slider, the line that packs it for the shader. What happens if you forget one of them? You
will try it. Then each setting becomes one row of a table, and the panel, the packing and
the presets all read that table. Nothing may change on the screen. So before that you build
something that can prove it.

**Part 1** (sections 1 to 6) does this for the grass's wind on this page, and for the
particles on the next. **Part 2** (section 7) looks at the same bytes from the other side:
what does a compiled shader say about them?

### Checkpoint route

| Checkpoint | What you do | What you find out |
| --- | --- | --- |
| 1, start of section 1 | Take one line out of the grass's packing | Who notices |
| 2, in section 2 | Make functions of the panels and of the packing | Whether both demos are as before |
| 3, end of section 2 | Add a supplied test, and what it compares with | Who notices now |
| 4, in section 3 | Write a row for each of the 32 wind settings | What the compiler checks in a table |
| 5, end of section 3 | Let one loop pack them all | Which test reads which part of a row |
| 6, end of section 4 | Draw the panel out of the rows | What a wrong label looks like |

Checkpoints 7 to 10 are on the next page.

**Form:** typed into your tree from its own text, over the assembled reference; one supplied
CPU test, and a header for it. (Section 2 says where you get that one.) Your tree holds Chapter 57 complete, and every line that changes is
printed here.

**Before you start.** The finished program has this lesson in it already. Go back to the day
before it. In your `reference-main` folder: `git switch -c my-settings 92b8a4a`, then
`.\GenerateProjects.bat --tutorial-tests`. When you are done, commit your work, and
`git switch reference-main` brings you back. (Have you typed Chapter 57 on a branch of its
own? Then stay there. The program is the same.) Read on here and not in that folder: the
guide in it is of that day, too.

**GPU idea:** a push constant block or a uniform block is a row of bytes, and each number
has its place in it. Your program writes them, and the shader reads them. The compiled
shader states where it expects which number. You can read that yourself.

**Read after:** [Chapter 57](57-The-Frame-Declared.md) and [Chapter 53](53-Rolling-Wind.md).
This is a side branch, too: when you are done, go on with
[Chapter 56](56-Everything-Bends.md), or go back to [Chapter 43](43-Waves-To-The-Shore.md). This lesson is also called the reflection lesson.

**ROADMAP:** step 21+ — the `Grass` and `Particles` demos' settings become rows.

**Module:** `pf::debug_panels` gets a new file, `SettingRows.h`, and one function in
`DemoPanel.h`. The tables stand in the two demos, beside their settings.

**Math:** none.

**Prerequisites:** Chapters 21, 52 to 55 and 57, typed and running. These sections matter
most:

- [Chapter 53, section 2](53-Rolling-Wind.md#2-a-steady-wind-and-a-blade-that-stays-whole): the [six places for a setting](53-Rolling-Wind.md#six-places-for-a-setting-typed-once), and the table of [the 32 wind
  settings](RollingWindSeen.md#the-32-wind-response-settings).
- [Chapter 9, section 6](09-Demo-Harness.md#6-the-triangle-becomes-a-demo): the sliders that all panels use, such as the [guarded float
  slider](09-Demo-Harness.md#a-guarded-float-slider).
- Chapter 8: push constants ([section 5](08-Resources-And-Descriptors.md#5-push-constants-the-imgui-slider-path)), descriptor sets ([section 6](08-Resources-And-Descriptors.md#6-descriptor-sets)), and one layout for
  two languages ([section 8](08-Resources-And-Descriptors.md#8-one-layout-two-languages)).
- Chapter 21: the numbers for the draw ([section 5](21-GPU-Particles.md#5-drawing-the-particles)), and the panel ([section 7](21-GPU-Particles.md#7-the-panel-and-the-numbers-that-come-back)).
- [Chapter 52, section 3](52-Wind-Fields-And-Vorticles.md#3-velocity-is-not-acceleration): the settings of the local wind.
- Chapter 54: presets ([section 2](54-Shaping-A-Particle-Effect.md#2-births-on-a-shape)), the clock and its bursts ([section 3](54-Shaping-A-Particle-Effect.md#3-a-clock-for-the-effect)), a full start
  ([section 4](54-Shaping-A-Particle-Effect.md#4-starting-full)), and curves ([section 5](ShapingAParticleEffectLook.md#5-curves-baked-into-an-image)).
- Chapter 55: smoke that covers ([section 1](55-Sorted-Smoke.md#1-glow-then-cover)), the sort ([section 3](55-Sorted-Smoke.md#3-the-sort-on-the-gpu)), and the flipbook
  ([section 5](SortedSmokeFlipbook.md#5-a-flipbook-baked-in-compute)).
- For Part 2: what "end" reads and writes (Chapter 57, [section 7](FrameDeclaredLifeAndParticles.md#7-particles-declared-and-the-first-rule-breaks)), how a shader is
  compiled ([Chapter 6, section 1](06-Shaders-And-Pipelines.md#1-the-shader-build)), and the tools of the SDK ([Chapter 1, section 1](01-Environment-And-Build.md#1-what-is-actually-in-your-sdk)).

## Where the code goes

<details>
<summary>Every file that this lesson changes</summary>

| File | What is done there |
| --- | --- |
| **New:** `Tests/TutorialHarness/SettingsByHand.h` | Section 2: what the supplied test compares with. [Chapter 56](56-Everything-Bends.md) deletes it |
| `premake5.lua`, `Tests/TutorialHarness/SettingRowsTests.cpp` | Section 2: the supplied test. Sections 3, 5 and 6 raise its stage |
| `Source/PillowFort/Demos/Grass/GrassDemo.h`, `Source/PillowFort/Demos/Grass/GrassDemo.cpp` | Section 2: the wind's sliders become a function, `drawWindResponse`. Section 4: it draws them out of the rows |
| `Source/PillowFort/Demos/Particles/ParticlesDemo.h`, `Source/PillowFort/Demos/Particles/ParticlesDemo.cpp` | Section 2: the panel's settings and the three packings become functions. Section 5: the particles' rows. Section 6: what a preset leaves alone |
| **New:** `Source/PillowFort/DebugPanels/SettingRows.h` | Section 3: the row, its checks, and the loop that packs. Section 5: more kinds of rows. Section 6: a flag for the presets |
| `Source/PillowFort/Demos/Grass/GrassField.h`, `Source/PillowFort/Demos/Grass/GrassField.cpp` | Section 3: a row for each wind setting, and the packing out of them |
| `Source/PillowFort/DebugPanels/DemoPanel.h` | Section 4: `drawSettingRows`. Section 5: it draws every kind |
| `Tests/TutorialHarness/Checkpoints/Manifest.psd1` | Section 4: one line, for a prepared pair of Chapter 42 |

</details>

**How an edit is printed.** The text names a line of your file. The listing goes directly
*under* it, directly *above* it, or *in its place*. An empty line around a new function or
struct is up to you. Where you write a function yourself, take the printed one in the end,
with its comments: later edits name its lines.

**How a move is printed.** Much of this lesson is cut and paste: code that only gets another
place. It is not printed again. Every move has the same form:

> **Move.** In `File`, cut N lines, from `FIRST` through `LAST`. (Below them: `NEXT`.) Paste
> them (somewhere), K spaces further to the left. In their place:

Count before you cut. If line N is not `LAST`, your file is different there: stop, and look.
The line in brackets stays where it is. (To push lines 8 spaces to the left, mark them and
press Shift+Tab twice.) A **copy** has the same form, but the lines also stay where they
were.

**The projects.** Sections 2 and 3 add files. So there `GenerateProjects.bat` runs again,
always with `--tutorial-tests`. Without it the tests are gone from the solution.

(The supplied test has lists in it that answer the attempts of sections 3 and 5. Read it
after those, if you like.)

---

# Part 1 — Settings as rows (sections 1–4; sections 5 and 6 are on page 2)

## 1. Who would notice?

### Checkpoint 1: one line less

`PackParameters`, in `GrassField.cpp`, writes the grass's settings into the block for the
shaders. Each of Chapter 53's 32 wind settings has a line there. Take this one out:

```cpp
        .gustJitter      = clampTo(settings.gustJitter, GUST_JITTER_RANGE),
```

**Predict:** what will the compiler say? What will the slider **Gust jitter (spacings)** do?
And will Chapter 53's test notice? It has 38 checks for just this wind. Write your answers
down. Then build the test and run it, in PowerShell at the root of your tree:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 /t:TutorialGrassWindTests
if ($LASTEXITCODE -ne 0) { throw 'The build failed.' }
& .\Build\Artifacts\Debug\TutorialGrassWindTests\TutorialGrassWindTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialGrassWindTests failed.' }
```

Now build the game as well, with `/t:SandboxGame` at the end of the same line, and start it
with `--demo Grass`. In **Wind response**, under **Gusts**, drag the slider from one end to
the other.

<details>
<summary>Check your answer</summary>

Nobody says a word. There is no warning, because an initializer with names may leave a
member out. All 38 checks pass, and the test ends as it always does:

```text
PASS: grass wind contract: the name table, the hash, dragBend, the spring, the fronts, the soft stop and the guards.
```

The slider moves, and **Log values** prints its new number. But the gusts do not care. A
member that is left out is zero, so the shader reads 0, whatever you do.

</details>

**Work it out:** six of the 38 checks have to do with `gustJitter`. One of them sets it to 5
and finds 0.45, the end of its range. Why have these six not noticed? And others compare the
packed block with a model of the shader. Look into
`Tests/TutorialHarness/GrassWindTests.cpp`: the block comes from `defaultParameters`, and
`gustAnswer` is a part of the model. Where does the model get its `gustJitter` from?

<details>
<summary>Check your answer</summary>

The six look at the settings, and the packing comes after those.

The model gets it from the block, and the block comes from `PackParameters`. So the model
has the same 0 in it as the block. What is missing in one is missing in the other, and they
agree.

</details>

### The places of one setting

Leave the line out for now. **Work it out:** look for `gustJitter` in `Source` and
`Shaders`, with your editor or with `git grep -n gustJitter -- Source Shaders`. In how many
places does one setting have to be written? And how do you notice that one of them is
missing?

<details>
<summary>Check your answer</summary>

The search finds five lines: four places, and the shader that reads the number,
`GrassGenerateKernel.glsl`. Two places are missing: the range, because its name is in
capitals, and the line that you have taken out.

| Place | File | What it holds | How you notice that it is missing |
| --- | --- | --- | --- |
| a member of `GrassSettings` | `GrassField.h` | the value on the CPU, 0.45 at first | it does not build |
| a member of `GrassParameters` | `Shaders/Grass/GrassTypes.h` | its place in the block, for C++ and for the shaders | it does not build |
| `GUST_JITTER_RANGE` | `GrassField.h` | 0 to 0.45, for the slider and for the packing | it does not build |
| a row of `WIND_RESPONSE_SETTINGS` | `GrassField.h` | its name and its decimals, for `--grass-response` and **Log values** | it does not build: the table must have 32 rows |
| a `windSlider` | `GrassDemo.cpp` | the slider and its label | there is no slider on the panel |
| a line of `PackParameters` | `GrassField.cpp` | the way from the first place to the second | **not at all** |

</details>

It is the same with the particles: a member, a slider, a line that packs it. And if a preset
has to leave the setting alone, there is one more line, in `applyPreset`.

**Two are not like the others.** Go through the 32 lines of `PackParameters`, and through
the sliders in the six groups of **Wind response**. **Work it out:** one of the lines does
more than hold a setting inside its own range. Which one? And one of the sliders is more
than a slider. Which one?

<details>
<summary>Check your answer</summary>

`gustLengthMax`: the longest gust must not be shorter than the shortest one, so its lower
end is another setting. And **Far highlight**: it is gray unless **Shading** is "Legacy
fade", and then a tooltip says why. Whatever takes the place of these lines has to be able
to do both.

</details>

<a id="ch57-missed-line"></a>

### Attempt CH57-missed-line: a test, or a structure?

Design a test that fails without this line. Use only what your tree has now. You do not have
to write it: section 2 builds one like it.

- What does it compare the block with? Only `PackParameters` packs one, and that is the
  function you do not trust.
- With which settings? Are the defaults enough?
- Tomorrow you add a 33rd setting, and forget its line. Does your test notice?

**Acceptance:** go through your test by hand for one case, with the line and without it. Say
what you set `gustJitter` to, which two numbers you compare, and what they are. With the
line your test passes. Without the line it fails, and its message names the setting. And you
can name one mistake that it does not see.

**Transfer:** `RecordStep` packs the particles' numbers in the same way. Take one of those
lines out, in your head. Can a test call this code at all? What would you have to change
before it can?

<details>
<summary>Hint 1: what a test can call</summary>

`PackParameters` needs no graphics card. Chapter 53's test calls it with a `GrassField` that
nobody has set up. So a test can fill in the settings, call it, and read each number of the
block. The question is what to compare them with.

</details>

<details>
<summary>Hint 2: a second answer</summary>

You need an answer that does not come from `PackParameters`. Your tree has one: the 32 lines
as they were before you took one out. What if they stood in a function of their own, and
nobody ever changed them?

</details>

<details>
<summary>Hint 3: a case that passes by luck</summary>

Set `gustJitter` to 0. The line would write 0, and a member that nobody writes is 0, too. So
one case is not enough. Move each setting to both ends of its range and beyond them, one at
a time, and then all together.

</details>

<details>
<summary>Worked solution: a frozen copy, compared number by number</summary>

**With what.** A copy of the 32 lines, made before anything changes, in a function of its
own: `packWindResponse(settings)`. It uses the same `clampTo` and the same ranges. The test
calls both functions with the same settings, and compares all 32 numbers, bit by bit.

**With which settings.** The defaults. Then each setting alone: at both ends of its range,
one below and one above it, at 1e30 and -1e30, NaN, and -0. Then all at their lower ends,
all at their upper ends, 20 times at random, and five pairs for the two gust lengths.
Section 2's test does exactly this, in 284 cases.

**By hand.** The default is 0.45. With the line both blocks hold 0.45. Without it the copy
holds 0.45, and the other block 0. So the very first case fails, and names `gustJitter`.

**What it does not see:**

- a mistake that was there when you made the copy;
- a wrong range with the same numbers: `RIPPLE_JITTER_RANGE` is 0 to 0.45, too;
- a shader that reads the wrong member;
- the 33rd setting. The test only knows the 32 that it lists.

**The transfer.** No. The lines stand in the middle of `RecordStep`, and that wants a
command buffer. First they have to become a function that takes the settings and returns the
block. With this section 2 begins.

</details>

A test can find a line that you have lost. It cannot ask for one that you never wrote. So
one half of the question is still open: which *structure* makes it impossible to forget the
line? Section 3 comes back to that.

Now put the line back, between `.gustSpacing` and `.gustCrestLength`.

---

## 2. Before you change anything, keep what your code does

Sections 3 to 6 replace code from five chapters, and all of it must go on doing exactly the
same. That is hard to see with your eyes. So now you build the test from the attempt, for
the grass and for the particles. It needs three things: a **copy** of your code as it is
today, **functions** that a test can call, and the test itself, which is supplied.

### The copy

`SettingsByHand.h` holds the old code: the lines that pack, the sliders of both panels, and
what `applyPreset` leaves alone. Each piece is a function there. So the test can call it
with the same settings as the new code, and compare. The program never includes this file.

Your code is the finished program's code of that day. So its copy is yours as well:

```powershell
git checkout b7fe6fd -- Tests/TutorialHarness/SettingsByHand.h
```

Open it, and find your own lines from Chapters 21, 52, 53, 54 and 55 in it. Only small
things are different: what was `static` is `inline`, because it stands in a header, and
`m_settings` has become a parameter.

<details>
<summary>Is your code your own, and not the finished program's? Then make the copy yourself, in 13 pieces</summary>

The copy has to hold what *you* typed, with all its mistakes. So copy, and do not type.
Create `Tests/TutorialHarness/SettingsByHand.h` with this text:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Your settings as you wrote them by hand, before the rows: the settings lesson's oracle
/// @copyright (C) Gary 2026
///========================================================
#pragma once

#include "PillowFort/DebugPanels/DemoPanel.h"
#include "PillowFort/Demos/Grass/GrassDemo.h"
#include "PillowFort/Demos/Grass/GrassField.h"
#include "PillowFort/Demos/Particles/ParticlesDemo.h"
#include "Particles/EmitterShapes.h"   // the packing below names EMITTER_SHAPE_*, which ParticlesDemo.h does not include

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <string>

// The engine's code at the start of the settings lesson, copied from the base tree before anything moved. The supplied
// test compares what the rows do with what these do, so a row that drifts from the hand-written line it replaces is a
// failure.
namespace by_hand {

using namespace pf::demos::grass;
using namespace pf::demos::particles;

} // namespace by_hand
```

Each of the 13 pieces goes above its last line. A piece begins with a comment that says
where the lines come from. Then come your lines.

**1. `clampTo`:**

```cpp
// Copied from Source/PillowFort/Demos/Grass/GrassField.cpp.
//   first line: // File scope, above PackParameters: the setting held inside its slider's range.
//   last line:  }
//   last printed: Chapter 53, section 2 ("A steady wind, and a blade that stays whole", "Six places for a
//                 setting, typed once"); `static` became `inline`.
```

**Copy.** In `GrassField.cpp`, 5 lines, from
`// File scope, above PackParameters: the setting held inside its slider's range.` through
`}`. (Below them: an empty line, then
`static const WindResponseSetting* findWindResponseSetting(std::string_view name)`.) Paste
them under this comment. `static` becomes `inline`.

**2. `packWindResponse`,** your 32 lines:

```cpp
// Copied from Source/PillowFort/Demos/Grass/GrassField.cpp (inside GrassField::PackParameters's initializer,
//             after "// Chapter 53: the wind response").
//   first line: // Gusts
//   last line:  .farHighlight    = clampTo(settings.farHighlight, FAR_HIGHLIGHT_RANGE),
//   last printed: Chapter 53: Lean and Blades in section 2, Gusts and Spring in section 4, Ripples in section
//                 5, Wind shading in section 6.
inline GrassParameters packWindResponse(const GrassSettings& settings)
{
    return GrassParameters{
    };
}
```

**Copy.** In `GrassField.cpp`, 38 lines, from `        // Gusts` through
`        .farHighlight    = clampTo(settings.farHighlight, FAR_HIGHLIGHT_RANGE),`. (Below
them: `    };`.) Paste them under `    return GrassParameters{`.

**3. `windSlider`:**

```cpp
// Copied from Source/PillowFort/Demos/Grass/GrassDemo.cpp.
//   first line: // One wind-response slider: its range is the one PackParameters clamps to, and a typed value
//               stays inside it.
//   last line:  }
//   last printed: Chapter 53, section 2 ("Six places for a setting, typed once"); `static` became `inline`.
```

**Copy.** In `GrassDemo.cpp`, 5 lines, from
`// One wind-response slider: its range is the one PackParameters clamps to, and a typed value stays inside it.`
through `}`. (Below them: an empty line, then
`// The demo's panel (Chapter 25 section 2, grown in Chapters 26 and 27), below "Camera".`)
Paste them under this comment. `static` becomes `inline`.

**4. `drawWindResponse`,** the six groups of sliders:

```cpp
// Copied from Source/PillowFort/Demos/Grass/GrassDemo.cpp (drawGrassPanel's six tree nodes, lines 165-232).
//   first line: if (ImGui::TreeNode("Gusts"))
//   last line:  }  (the Wind shading node's closing brace)
//   last printed: Chapter 53, section 6 (the Wind shading node; its other five nodes in sections 2 to 5).
inline void drawWindResponse(GrassSettings& settings)
{
}
```

**Copy.** In `GrassDemo.cpp`, 68 lines, from `            if (ImGui::TreeNode("Gusts"))`
through `            }`. (Below them: an empty line, then
`            if (ImGui::Button("Log values"))`.) Paste them between the braces, 8 spaces
further to the left.

**5. `srgbToLinear`:**

```cpp
// Copied from Source/PillowFort/Demos/Particles/ParticlesDemo.cpp.
//   first line: // File scope, above the namespace block. Section 5: the swatches are sRGB, the
//   last line:  }
//   last printed: Chapter 21, section 5 ("Drawing the particles"); `static` became `inline`.
```

**Copy.** In `ParticlesDemo.cpp`, 6 lines, from
`// File scope, above the namespace block. Section 5: the swatches are sRGB, the` through
`}`. (Below them: an empty line, then
`// File scope, above the namespace block. Section 8: the fewest valid timestamp bits of any`.)
Paste them under this comment. `static` becomes `inline`.

**6. `keepInRange`:**

```cpp
// Copied from Source/PillowFort/Demos/Particles/ParticlesDemo.cpp.
//   first line: // File scope. For what a clamped, guarded slider cannot hold: a range that moves, past which
//               the
//   last line:  }
//   last printed: Chapter 54, section 3 ("A clock for the effect"); `static` became `inline`.
```

**Copy.** In `ParticlesDemo.cpp`, 7 lines, from
`// File scope. For what a clamped, guarded slider cannot hold: a range that moves, past which the`
through `}`. (Below them: an empty line, then a line that begins with
`// File scope. One table's keys`.) Paste them under this comment. `static` becomes
`inline`.

**7. `coversAnything`:**

```cpp
// Copied from Source/PillowFort/Demos/Particles/ParticlesDemo.cpp.
//   first line: // Chapter 55, section 3. True when these settings draw particles that cover: the curves look
//               with a
//   last line:  }
//   last printed: Chapter 55, section 3 ("The sort on the GPU"); `static` became `inline`.
```

**Copy.** In `ParticlesDemo.cpp`, 10 lines, from
`// Chapter 55, section 3. True when these settings draw particles that cover: the curves look with a`
through `}`. (Below them: an empty line, then
`// Replaces the settings a preset names, its prewarm included. Paused, the pool, the soft distance`.)
Paste them under this comment. `static` becomes `inline`.

**8. `drawKeys`:**

```cpp
// Copied from Source/PillowFort/Demos/Particles/ParticlesDemo.cpp.
//   first line: // File scope. One table's keys: a life and whatever `drawValue` shows for a key.
//   last line:  }
//   last printed: Chapter 54, section 5 ("Curves baked into an image"); `static` became `inline`.
```

**Copy.** In `ParticlesDemo.cpp`, 20 lines, from the line that begins with
`// File scope. One table's keys` through `}`. (Below them: an empty line, then
`// Section 7. Edits the settings and shows what came back from the GPU. True when`.) Paste
them under this comment. `static` becomes `inline`.

**9. `drawParticleSettings`,** the panel from **Sort back to front** to **Pool**. (Chapter
52 prints the local wind by now, in section 3.)

```cpp
// Copied from Source/PillowFort/Demos/Particles/ParticlesDemo.cpp (drawParticlePanel's body, lines 326-477).
//   first line: // Chapter 55, section 3. Unsorted covering particles are shown only as the problem, and say
//               so.
//   last line:  }  (the Pool group's closing brace)
//   last printed: Chapter 55, section 3 (Sort), section 4 (Check order), section 5 (Flipbook), section 1 (the
//                 Coverage curve); Chapter 54, sections 3 and 4 (Emission), section 2 (Shape, Emitter), section
//                 5 (Look, Curves); Chapter 21, section 7 (Forces and the sliders). Pool: Chapter 21, section
//                 7, printed there as ImGui::SliderInt/ImGui::Checkbox; the reference's guarded calls are
//                 printed nowhere. Local wind: not found (Chapter 52 links the source).
inline bool drawParticleSettings(ParticleSettings& settings, EmissionSchedule& schedule, WindSources& wind,
                                bool& checkOrder, const std::string& orderVerdict)
{
    bool reset = false;
    return reset;
}
```

**Copy.** In `ParticlesDemo.cpp`, 152 lines, from
`        // Chapter 55, section 3. Unsorted covering particles are shown only as the problem, and say so.`
through `        }`. (Below them: an empty line, then
`        ImGui::SeparatorText("Barriers (Chapter 57)");`.) Paste them under
`    bool reset = false;`, 4 spaces further to the left.

**10. `packSimulation`:**

```cpp
// Copied from Source/PillowFort/Demos/Particles/ParticlesDemo.cpp (ParticlesDemo::RecordStep, lines 1171-1193).
//   first line: const float    spread  = glm::radians(m_settings.spreadDegrees);
//   last line:  };
//   last printed: Chapter 54, section 4 ("Starting full"); the reader's edits: the settings and the step's
//                 values come in as parameters.
inline ParticleSimulation packSimulation(const ParticleSettings& settings, const ParticleStep& step)
{
}
```

**Copy.** In `ParticlesDemo.cpp`, 23 lines, from
`    const float    spread  = glm::radians(m_settings.spreadDegrees);` through `    };`.
(Below them:
`    vkCmdPushConstants(commandBuffer, m_computeLayout, VK_SHADER_STAGE_COMPUTE_BIT,`.)
Paste them between the braces. Then, in the pasted lines:

- `m_settings.` becomes `settings.`, 17 times;
- `    const ParticleSimulation simulation{` becomes `    return ParticleSimulation{`;
- behind `.deltaTime`, `deltaSeconds` becomes `step.deltaTime`;
- behind `.emitRequest`, `static_cast<uint32_t>(request)` becomes `step.emitRequest`;
- behind `.frameNumber`, `m_frameNumber++` becomes `step.frameNumber`;
- behind `.currentList`, `current` becomes `step.currentList`;
- behind `.windSourceCount`, `m_windSources.Count()` becomes `step.windSources`.

**11. `packAppearance`:**

```cpp
// Copied from Source/PillowFort/Demos/Particles/ParticlesDemo.cpp (ParticlesDemo::RecordParticles, lines
//             1444-1453).
//   first line: const float* start = m_settings.startColor;
//   last line:  };
//   last printed: Chapter 21, section 5 ("Drawing the particles"; the curves look's reading of it in Chapter
//                 54, section 5); `m_currentList` became the parameter `aliveList`.
inline ParticleAppearance packAppearance(const ParticleSettings& settings, uint32_t aliveList)
{
}
```

**Copy.** In `ParticlesDemo.cpp`, 10 lines, from
`    const float* start = m_settings.startColor;` through `    };`. (Below them:
`    vkCmdPushConstants(commandBuffer, m_drawLayout, VK_SHADER_STAGE_VERTEX_BIT,`.) Paste
them between the braces. Then `m_settings.` becomes `settings.`, 5 times;
`    const ParticleAppearance appearance{` becomes `    return ParticleAppearance{`; and
behind `.aliveList`, `m_currentList` becomes `aliveList`.

**12. `packFragmentWords`:**

```cpp
// Copied from Source/PillowFort/Demos/Particles/ParticlesDemo.cpp (ParticlesDemo::RecordParticles, lines
//             1457-1458).
//   first line: const struct { float softDistance; uint32_t flipbook; } fragmentWords{
//   last line:  m_settings.softDistance, m_settings.lookKind == LOOK_CURVES && m_settings.flipbook ? 1u : 0u };
//   last printed: Chapter 55, section 5 ("A flipbook baked in compute").
inline ParticleFragmentWords packFragmentWords(const ParticleSettings& settings)
{
}
```

**Copy.** In `ParticlesDemo.cpp`, 2 lines, from
`    const struct { float softDistance; uint32_t flipbook; } fragmentWords{` through
`        m_settings.softDistance, m_settings.lookKind == LOOK_CURVES && m_settings.flipbook ? 1u : 0u };`.
(Below them:
`    vkCmdPushConstants(commandBuffer, m_drawLayout, VK_SHADER_STAGE_FRAGMENT_BIT,`.) Paste
them between the braces. Then the first one becomes `    return ParticleFragmentWords{`, and
in the second one `m_settings.` becomes `settings.`, 3 times.

**13. `keepWhatAPresetLeaves`,** nine lines of `applyPreset`:

```cpp
// Copied from Source/PillowFort/Demos/Particles/ParticlesDemo.cpp (applyPreset's nine lines,
//             applied.softDistance to applied.windDrift; not `applied.preset = index;`).
//   first line: applied.softDistance     = settings.softDistance;
//   last line:  applied.windDrift        = settings.windDrift;
//   last printed: Chapter 55, section 3 (Sort's rule; the other eight in Chapter 54, section 2, where the rest
//                 of applyPreset is printed).
inline void keepWhatAPresetLeaves(const ParticleSettings& settings, ParticleSettings& applied)
{
}
```

**Copy.** In `ParticlesDemo.cpp`, 9 lines, from
`    applied.softDistance     = settings.softDistance;` through
`    applied.windDrift        = settings.windDrift;`. (Below them:
`    settings = applied;`.) Paste them between the braces.

The file has 493 lines now, if your code is the finished program's. (It names two structs
that do not exist yet. They come in the next step.)

</details>

### Functions that a test can call

> **Jump:** a test has to ask the same question twice, once the old code and once the new.
> But your packing stands in the middle of `RecordStep`, and your panel is drawn in the
> middle of `Update`. Both need a running demo. So they become functions. They get the
> settings and return the block, or they draw into the window that is open. The demo calls
> them at the old place, and the test calls them with settings of its own. A place where one
> can get at code from outside is called a **seam**.

The grass's packing is such a function already. Its sliders are not.

**`GrassDemo.h`.** Above the line `} // namespace pf::demos::grass`:

```cpp
// The body of the "Wind response" header, a function so a test can draw it.
void drawWindResponse(GrassSettings& settings);
```

**`GrassDemo.cpp`.** Under `windSlider`, above the line
`// The demo's panel (Chapter 25 section 2, grown in Chapters 26 and 27), below "Camera".`,
an empty function:

```cpp
// The body of the "Wind response" header, a function so a test can draw it.
void drawWindResponse(GrassSettings& settings)
{
}
```

**Move.** In `GrassDemo.cpp`, cut 68 lines, from `            if (ImGui::TreeNode("Gusts"))`
through `            }`. (Below them: an empty line, then
`            if (ImGui::Button("Log values"))`.) Paste them between the braces of the new
function, 8 spaces further to the left. In their place:

```cpp
            drawWindResponse(settings);
```

Now the particles. Their packing needs more than the settings. **Work it out:** in
`RecordStep`, look at the initializer of `ParticleSimulation`. Which of its numbers do not
come from `m_settings`, and are not constant?

<details>
<summary>Check your answer</summary>

Five: the length of the step, the births that it asks for, the number of the step, the alive
list that is current, and how many wind sources there are. They get a struct of their own,
`ParticleStep`.

</details>

**`ParticlesDemo.h`.** The two numbers for the fragment shader get a struct with a name,
`ParticleFragmentWords`. (Theirs had none until now. A function that a header declares needs
one.) And three constants come over from the `.cpp`, because the copy uses them, too. Above
the line
`// GPU timestamp intervals, named for the commands between markers; not exclusive pass costs (section 8).`:

```cpp
// Chapter 54, section 4. Prewarm runs a reset's first frame as many short steps: at most 60 a
// second of effect time, and the panel's slider stops here.
inline constexpr float MAX_PREWARM_SECONDS = 4.0f;

// The shape and look combos' labels, indexed by EMITTER_SHAPE_* and LOOK_*. ParticlesDemo.cpp asserts that each has an
// entry for every shape and look: this header stays free of EmitterShapes.h, whose macros are the shaders' own.
inline constexpr const char* SHAPE_LABELS[] = { "Point", "Disc", "Ball", "Sphere", "Box" };
inline constexpr const char* LOOK_LABELS[] = { "Chapter 21", "Curves" };

// What one simulation step adds to the settings when they are packed for the GPU.
struct ParticleStep
{
    float    deltaTime;
    uint32_t emitRequest;
    uint32_t frameNumber;
    uint32_t currentList;
    uint32_t windSources;
};

// The fragment stage's push constants (Chapter 55): the soft distance and the flipbook switch.
struct ParticleFragmentWords
{
    float    softDistance;
    uint32_t flipbook;
};

// The settings as the GPU's blocks, a function each so a test can compare them.
ParticleSimulation packSimulation(const ParticleSettings& settings, const ParticleStep& step);
ParticleAppearance packAppearance(const ParticleSettings& settings, uint32_t aliveList);
ParticleFragmentWords packFragmentWords(const ParticleSettings& settings);

// The panel's settings, from "Sort back to front" to the end of "Pool": a function so a test can draw them.
// True when the pool must be reset.
bool drawParticleSettings(ParticleSettings& settings, EmissionSchedule& schedule, WindSources& wind,
                          bool& checkOrder, const std::string& orderVerdict);
```

**`ParticlesDemo.cpp`,** from top to bottom. The constants leave. In place of the two lines
`// second of effect time, and the panel's slider stops at MAX_PREWARM_SECONDS.` and
`static constexpr float MAX_PREWARM_SECONDS      = 4.0f;`:

```cpp
// second of effect time.
```

In place of the line
`// The shape and look combos' labels, indexed by EMITTER_SHAPE_* and LOOK_*.` and of the
one below it,
`static constexpr const char* SHAPE_LABELS[] = { "Point", "Disc", "Ball", "Sphere", "Box" };`:

```cpp
// A label for every shape and every look. The arrays are in ParticlesDemo.h, which does not include EmitterShapes.h.
```

Delete `static constexpr const char* LOOK_LABELS[] = { "Chapter 21", "Curves" };`. The two
`static_assert`s stay here: one of them needs a macro from `EmitterShapes.h`, and the header
does not include that.

The panel's settings: above the line
`// Section 7. Edits the settings and shows what came back from the GPU. True when`:

```cpp
// The panel's settings from "Sort back to front" to the end of "Pool", a function so a test can draw them. True when
// the pool must be reset.
bool drawParticleSettings(ParticleSettings& settings, EmissionSchedule& schedule, WindSources& wind,
                          bool& checkOrder, const std::string& orderVerdict)
{
    bool reset = false;

    return reset;
}
```

**Move.** In `ParticlesDemo.cpp`, cut 152 lines, from
`        // Chapter 55, section 3. Unsorted covering particles are shown only as the problem, and say so.`
through `        }`. (Below them: an empty line, then
`        ImGui::SeparatorText("Barriers (Chapter 57)");`.) Paste them in the new function,
under `    bool reset = false;`, 4 spaces further to the left. In their place:

```cpp
        reset |= drawParticleSettings(settings, schedule, wind, checkOrder, orderVerdict);
```

**The three packings.** They are your initializers, with the settings and the step as
parameters. Above the line
`void ParticlesDemo::RecordCompute(VkCommandBuffer commandBuffer, uint32_t frameIndex)`:

```cpp
// Packing: the settings as the GPU's blocks, a function each so a test can compare them. Chapter 54: the step's
// values come in as `step`; the rest is read from the settings.
ParticleSimulation packSimulation(const ParticleSettings& settings, const ParticleStep& step)
{
    const float spread = glm::radians(settings.spreadDegrees);
    return ParticleSimulation{
        .emitterPosition   = glm::vec4(0.0f, settings.emitterHeight, 0.0f,
                                                  (static_cast<uint32_t>(settings.shapeKind) & EMITTER_SHAPE_KIND_MASK) == EMITTER_SHAPE_POINT ? 0.0f : settings.shapeSize),
        .gravity           = glm::vec4(0.0f, -settings.gravity, 0.0f, settings.drag),
        .deltaTime         = step.deltaTime,
        .speed             = settings.speed,
        .speedVariation    = settings.speedVariation,
        .spreadAngle       = spread,
        .lifetime          = settings.lifetime,
        .lifetimeVariation = settings.lifetimeVariation,
        .groundHeight      = 0.0f,
        .restitution       = settings.restitution,
        .friction          = settings.friction,
        .emitRequest       = step.emitRequest,
        .frameNumber       = step.frameNumber,
        .currentList       = step.currentList,
        .maxParticles      = static_cast<uint32_t>(settings.maxParticles),
        .windSourceCount   = settings.windEnabled ? step.windSources : 0u,
        .windResponseRate  = settings.windResponseRate,
        .emitterShape      = (static_cast<uint32_t>(settings.shapeKind) & EMITTER_SHAPE_KIND_MASK)
                           | (settings.launchOutward ? EMITTER_SHAPE_LAUNCH_OUTWARD : 0u),
    };
}

ParticleAppearance packAppearance(const ParticleSettings& settings, uint32_t aliveList)
{
    const float* start = settings.startColor;
    const float* end   = settings.endColor;
    return ParticleAppearance{
        .startColor   = glm::vec4(srgbToLinear(start[0]), srgbToLinear(start[1]), srgbToLinear(start[2]), start[3]),
        .endColor     = glm::vec4(srgbToLinear(end[0]), srgbToLinear(end[1]), srgbToLinear(end[2]), end[3]),
        .startSize    = settings.startSize,
        .endSize      = settings.endSize,
        .aliveList    = aliveList,
        .maxParticles = static_cast<uint32_t>(settings.maxParticles),
    };
}

ParticleFragmentWords packFragmentWords(const ParticleSettings& settings)
{
    return ParticleFragmentWords{
        settings.softDistance, settings.lookKind == LOOK_CURVES && settings.flipbook ? 1u : 0u };
}
```

Then the places where they stood. In `RecordStep`, in place of the 23 lines from
`    const float    spread  = glm::radians(m_settings.spreadDegrees);` through `    };`. Do
not type the first and the last line of this listing: they are there already.

```cpp
    const uint32_t current = m_currentList;
    const ParticleSimulation simulation = packSimulation(
        m_settings, { deltaSeconds, static_cast<uint32_t>(request), m_frameNumber++, current, m_windSources.Count() });   // once per step: m_frameNumber seeds the births
    vkCmdPushConstants(commandBuffer, m_computeLayout, VK_SHADER_STAGE_COMPUTE_BIT,
```

In `RecordParticles`, in place of the 10 lines from
`    const float* start = m_settings.startColor;` through `    };`. The first and the last
line are there already.

```cpp
    // is linear already.
    const ParticleAppearance appearance = packAppearance(m_settings, m_currentList);   // RecordCompute flipped it to the list simulate filled
    vkCmdPushConstants(commandBuffer, m_drawLayout, VK_SHADER_STAGE_VERTEX_BIT,
```

And in place of the two lines from
`    const struct { float softDistance; uint32_t flipbook; } fragmentWords{`. The first and
the last line are there already.

```cpp
    // The soft distance, and Chapter 55's flipbook switch, which only ParticleCurves.frag reads.
    const ParticleFragmentWords fragmentWords = packFragmentWords(m_settings);
    vkCmdPushConstants(commandBuffer, m_drawLayout, VK_SHADER_STAGE_FRAGMENT_BIT,
```

### Checkpoint 2: nothing has changed

Build the game:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 /t:SandboxGame
if ($LASTEXITCODE -ne 0) { throw 'The build failed.' }
```

There must be 0 warnings. Then run each demo for a few seconds:

```powershell
& ./Build/Artifacts/Debug/SandboxGame/SandboxGame.exe --demo Particles
& ./Build/Artifacts/Debug/SandboxGame/SandboxGame.exe --demo Grass
```

Open the groups of both panels. They look as they did, and so does the picture.

### The supplied test

**`premake5.lua`,** directly under the line `if _OPTIONS["tutorial-tests"] then`:

```lua
    -- The settings lesson: what the rows pack, draw, type into and keep, against your own hand-written code.
    project "TutorialSettingRowsTests"
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/SettingRowsTests.cpp", "Tests/TutorialHarness/SettingsByHand.h" }
        includedirs { "Vendor/GLFW/include", "Vendor/ImGui", "Vendor/ImGui/backends" }
        links { "PillowFortEngine", "GLFW", "ImGui", "TinyUSDZ" }
```

**`SettingRowsTests.cpp`** is not in your tree yet. (A branch made from `start` has it
already. On such a branch leave out the other tests that you do not have.) Take it from the
finished program:

```powershell
git checkout reference-main -- Tests/TutorialHarness/SettingRowsTests.cpp
```

It needs no window and no graphics card. It draws both panels into a window of ImGui that
nobody sees, presses their buttons, and types into their sliders. One line says how far your
program has come, and it must say 0 now. In place of the line that begins with
`#define PF_TEST_STAGE`:

```cpp
#define PF_TEST_STAGE 0   // raised in sections 3, 5 and 6 of the lesson, and in section 1 of Chapter 56
```

### Checkpoint 3: who notices now?

Generate again, because there are new files. Then build this test and two others, and run
them:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 '/t:TutorialSettingRowsTests;TutorialMirrorBatchTests;TutorialGrassWindTests'
if ($LASTEXITCODE -ne 0) { throw 'The build failed.' }
& .\Build\Artifacts\Debug\TutorialSettingRowsTests\TutorialSettingRowsTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialSettingRowsTests failed.' }
& .\Build\Artifacts\Debug\TutorialMirrorBatchTests\TutorialMirrorBatchTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialMirrorBatchTests failed.' }
& .\Build\Artifacts\Debug\TutorialGrassWindTests\TutorialGrassWindTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialGrassWindTests failed.' }
```

The new test begins with

```text
PASS: the lesson's eight presets
PASS: the lesson's 32 wind sliders
```

and ends with

```text
PASS: settings rows, stage 0 (2013 checks)
```

So at stage 0 your functions do what the copy does, in 2013 comparisons.

**And now checkpoint 1 once more.** Take the `.gustJitter` line out of `PackParameters`
again. **Predict:** the new test has 284 cases for the grass's packing. In how many of them
does it notice? And what is special about the others? Then build it and run it.

<details>
<summary>Check your answer</summary>

In 280 of them. It fails in the very first one, the default settings, and names what is
missing: `gustJitter: copy 0x3ee66666 (0.449999988), live 0x00000000 (0)`. *Copy* is your
old code, and *live* is the program. (It adds that "your rows do not write this field". The
rows come in section 3.) The other four cases put `gustJitter` at its lower end, 0. There
the missing line makes no difference.

</details>

Put the line back.

**Work it out:** suppose this page had a mistake in it, in a line that stands in the copy
*and* in the new functions. Would stage 0 find it? And does it notice if `RecordStep` calls
`packSimulation` with the wrong step?

<details>
<summary>Check your answer</summary>

Neither. It holds the copy against the functions. If both have the same mistake, they agree.
And it calls the functions itself, with steps of its own. What `RecordStep` really pushes is
seen only by the other test, `TutorialMirrorBatchTests`, and it looks at most of the numbers
only with the default settings.

</details>

### When stage 0 fails

A line that begins with `FAIL` says what was compared, in which case, and what both sides
have. Then the question is which side is right.

<details>
<summary>Whose mistake is it?</summary>

- **A number differs, or a line of the panel.** Compare the function with the copy. Most
  likely a move went wrong: a line too few, or an edit that is missing. Mend the function.
- **The copy differs from the chapter that printed the line.** (The comment above each piece
  names it.) Then you mistyped it then, and your program changes now, by this one value.
  Mend the copy *and* the function.
- **From section 3 on, a row differs from this page.** Mend the row. If the copy's slider
  prints other decimals than the row, the row is right: the line of **Log values** is what
  Chapter 53's test holds on to.

Two groups look a little different in the chapters that print them: **Pool** (Chapter 21,
section 7) and **Local wind** (Chapter 52, section 3). There they still have ImGui's own
checkboxes, and **Pool** ImGui's own slider. In the program they are the guarded ones.

And two lists have other labels in Chapter 54: `"Shape##kind"` and `"Look##kind"`. In the
program of that day, and so in the copy that you fetch, they are `"Shape"` and `"Look"`.
Leave your lines and the copy as they are: the test does not notice, because what stands
behind `##` is not shown. Section 5, on the next page, brings the new labels.

</details>

---

## 3. One row per setting, and packing from the rows

The test finds a line that you lose. Now for the structure in which there is no line to
lose.

<a id="ch57-one-row"></a>

### Attempt CH57-one-row: one description for six places

Take `gustSpacing` and its six places: the two members, the range, the row of Chapter 53's
table, the packing line, and the slider. Some of them hold something that stands nowhere
else. The others only repeat it.

Write down *one* description of `gustSpacing` that has all of it. For each of the six places
say which part of the description takes its place, or why it has to stay. Then do the same
for the two that are not like the others, `gustLengthMax` and **Far highlight**. Can a row
that is made of constants say what they do?

**Acceptance:** look only at your description, and write down four things: the packing line
of `gustSpacing`, its call of `windSlider`, what it adds to the line of **Log values**, and
its name for `--grass-response`. Then compare them with your code, character by character.
What is different is missing in your description. Last, give each part its C++ type.

**Transfer:** the checkbox **Grass casts shadows** belongs to `grassShadows`, a `bool`, and
it is packed as `settings.grassShadows ? 1u : 0u`. What would your description need for a
checkbox? Which parts would stay empty?

<details>
<summary>Hint 1: what each place holds</summary>

Chapter 53's row has a name, a pointer to a member, a range, and decimals. Two readers use
it already. Now put the packing line and the slider next to it. Is there a word in them that
neither the row nor another place has?

</details>

<details>
<summary>Hint 2: word by word</summary>

Write the packing line above the slider's call, and mark each word: `gustSpacing` (how
often, and in which structs?), `GUST_SPACING_RANGE`, `"Gust spacing (m)"`, `"%.1f"`. The
slider has one more property that is not in its line: the group where it stands. And
`windSlider` holds a typed value inside the range, for all of them.

</details>

<details>
<summary>Hint 3: what a constant cannot say</summary>

A row is the same whatever the settings are. But the lower end of `gustLengthMax` is the
value of `gustLengthMin`, and **Far highlight** depends on **Shading**. What depends on the
settings cannot be in a row. What can the row still do for these two?

</details>

<details>
<summary>Worked solution: the row, part by part</summary>

| Place | What only it holds | In the row |
| --- | --- | --- |
| the member of `GrassParameters` | where the number stands in the block | it stays. The row points at it: `field`, a `float GrassParameters::*` |
| the member of `GrassSettings` | the value | it stays. The row points at it: `member`, a `float GrassSettings::*` |
| `GUST_SPACING_RANGE` | the two ends | it stays. The row names it: `range` |
| Chapter 53's row | the name and the decimals | it grows into the description: `name`, `decimals` |
| the packing line | nothing | it goes. One loop copies each row's member into its field, held inside its range |
| the slider's call | the label, and the group | it goes: `label`, `group`, and a flag that says "hold a typed value". The format comes out of the decimals |

So the row points twice: into the settings and into the block. Both types name their struct.
A member of `GrassSettings` does not fit where a member of `GrassParameters` is wanted, and
the compiler says so.

**`gustLengthMax`** gets a row like all others. After the loop one statement writes it
again, with Chapter 53's expression.

**Far highlight** gets a row, too, but in a group of its own. The code that draws the panel
makes it gray, and draws that group inside.

**The transfer.** A checkbox needs a pointer of another type, `bool GrassSettings::*`.
Range, decimals and the flag stay empty. And `? 1u : 0u` is no copy of a `float`, so its
packing line stays. Section 5 has rows like this.

</details>

### The row

> **Jump:** `float GrassSettings::*` is not an address. It names *one member*, for any
> `GrassSettings` that comes along. `settings.*member` is that member of `settings`, and you
> can read it and write it. Chapter 53's row had one such pointer. The new row has two, and
> that is the whole idea: `block.*field = settings.*member` packs any setting there is.

`SettingRows.h` is a new file in `Source/PillowFort/DebugPanels/`. It includes nothing of
ImGui, so the packing can use it, too. Its `SettingRow` is a template, because the particles
have other settings and another block. And `settingRowsValid` looks at a whole table while
the program is being compiled:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  A setting as a row: its name, the member that holds it, where packing copies it and how the panel draws it
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/DebugPanels/SettingRows.h
#pragma once

#include <array>
#include <cstddef>
#include <type_traits>

namespace pf::debug_panels {

struct SettingRange { float min, max; };

// A row's flags. SETTING_HOLDS is ImGuiSliderFlags_AlwaysClamp: a typed value stays inside the range. Without it a typed
// finite value may leave (the guarded slider still puts back a NaN or an infinity).
enum SettingFlags : int
{
    SETTING_HOLDS = 1 << 0,
};

// One setting: the float member that holds it, where packing copies it, and how the panel shows it. Group is the table's
// own enum of the calls that draw it, so a group from another table's enum does not compile.
template <class Settings, class Block, class Group>
struct SettingRow
{
    static_assert(std::is_enum_v<Group>, "a table's groups are its own enum");
    const char*       name;                  // the member's own name: the key of --grass-response and the log line, and the tests'
    float Settings::* member   = nullptr;    // a float: a slider
    float Block::*    field    = nullptr;    // where packing copies member; null: converted by hand, or CPU only
    SettingRange      range    = {};         // the slider's ends, and packing's clamp when the caller asks for one
    int               decimals = -1;         // a float slider's "%.<decimals>f" and the log line's: 0 to 3
    const char*       label    = nullptr;    // the control's label
    Group             group    = {};         // which call draws it: a table's own enum
    int               flags    = 0;          // SettingFlags
};

// Each rule has its reason:
//  - a row needs its name (lookups and logs print it);
//  - a member, because the member is what the panel draws and packing copies;
//  - decimals 0 to 3 (the panel indexes a four-entry format table, and a negative precision throws in the log line);
//  - a range whose min is above its max breaks std::clamp;
//  - a label, which is the widget's id and its text.
template <class Settings, class Block, class Group, std::size_t Count>
constexpr bool settingRowsValid(const std::array<SettingRow<Settings, Block, Group>, Count>& rows)
{
    for (const SettingRow<Settings, Block, Group>& row : rows)
    {
        if (row.name == nullptr) { return false; }
        if (row.member == nullptr) { return false; }
        if (row.decimals < 0 || row.decimals > 3) { return false; }
        if (row.range.min > row.range.max) { return false; }
        if (row.label == nullptr) { return false; }
    }
    return true;
}

} // namespace pf::debug_panels
```

### The grass's table

Five edits in **`GrassField.h`**, from top to bottom. Above the line
`#include "PillowFort/Demos/Demo.h"`:

```cpp
#include "PillowFort/DebugPanels/SettingRows.h"
```

`WindRange` becomes another name for the new range. In place of
`struct WindRange { float min, max; };`:

```cpp
using WindRange = debug_panels::SettingRange;
```

Now the row. A **group** is what one call draws. There is one for each of the six groups in
the panel, and a seventh for **Far highlight** alone. The macro writes the name and both
pointers out of one word, `M`. **Work it out:** which mistake can you no longer make because
of that?

<details>
<summary>Check your answer</summary>

A row cannot copy `gustSpacing` into the place of `gustJitter`. There is one word, and it is
the name of both members.

</details>

In place of the 12 lines from the one that begins with
`// The wind-response settings by name, in GrassSettings' six groups` through
`#define PF_WIND_RESPONSE_ROW(member, range, decimals) { #member, &GrassSettings::member, range, decimals }`:

```cpp
// The run of rows one call draws: one per tree node of the "Wind response" header, except Far highlight, which Wind
// shading's node draws on its own between BeginDisabled and EndDisabled (only Legacy fade reads it).
enum WindResponseGroup : int
{
    WIND_GUSTS, WIND_RIPPLES, WIND_SPRING, WIND_LEAN, WIND_BLADES, WIND_SHADING, WIND_SHADING_LEGACY
};

// The wind-response settings by name, in the panel's six tree nodes: the one place the names exist. A row is the
// member's own name (stringized, so it cannot drift), the member, the GPU block's field it packs into (named by the same
// token, so a row cannot pack into another field), its range, the decimals it prints with, its slider's label and the
// group that draws it, and every row holds a typed value inside its range (SETTING_HOLDS). The table's jobs: the panel
// draws from it, packing copies from it, `--grass-response <name>=<value>` looks a setting up in it, and the "Log values"
// line prints from it (same order, same decimals).
using WindResponseSetting = debug_panels::SettingRow<GrassSettings, GrassParameters, WindResponseGroup>;

// Designated, so a member added to the row later cannot shift the fields after it.
#define PF_WIND_RESPONSE_ROW(M, RANGE, DECIMALS, LABEL, GROUP) \
    { .name = #M, .member = &GrassSettings::M, .field = &GrassParameters::M, .range = RANGE, .decimals = DECIMALS, \
      .label = LABEL, .group = GROUP, .flags = debug_panels::SETTING_HOLDS }
```

Each row gets a label and a group now. In place of all that stands between
`inline constexpr auto WIND_RESPONSE_SETTINGS = std::to_array<WindResponseSetting>({` and
the `});` that ends the table:

```cpp
    // Gusts: where the big fronts are
    PF_WIND_RESPONSE_ROW(frontSpeed, FRONT_SPEED_RANGE, 2, "Front speed (x wind)", WIND_GUSTS),
    PF_WIND_RESPONSE_ROW(gustSpacing, GUST_SPACING_RANGE, 1, "Gust spacing (m)", WIND_GUSTS),
    PF_WIND_RESPONSE_ROW(gustJitter, GUST_JITTER_RANGE, 2, "Gust jitter (spacings)", WIND_GUSTS),
    PF_WIND_RESPONSE_ROW(gustCrestLength, GUST_CREST_LENGTH_RANGE, 1, "Gust crest length (m)", WIND_GUSTS),
    PF_WIND_RESPONSE_ROW(gustCrestBend, GUST_CREST_BEND_RANGE, 2, "Gust crest bend (spacings)", WIND_GUSTS),
    PF_WIND_RESPONSE_ROW(gustOccupancy, GUST_OCCUPANCY_RANGE, 2, "Gust occupancy", WIND_GUSTS),
    PF_WIND_RESPONSE_ROW(gustLengthMin, GUST_LENGTH_RANGE, 1, "Gust length min (m)", WIND_GUSTS),
    PF_WIND_RESPONSE_ROW(gustLengthMax, GUST_LENGTH_RANGE, 1, "Gust length max (m)", WIND_GUSTS),
    PF_WIND_RESPONSE_ROW(frontSizeFloor, FRONT_SIZE_FLOOR_RANGE, 2, "Front size floor", WIND_GUSTS),
    PF_WIND_RESPONSE_ROW(swellWeight, SWELL_WEIGHT_RANGE, 2, "Swell weight", WIND_GUSTS),
    // Ripples: the small layer
    PF_WIND_RESPONSE_ROW(rippleStrength, RIPPLE_STRENGTH_RANGE, 2, "Ripple strength (x gust lean)", WIND_RIPPLES),
    PF_WIND_RESPONSE_ROW(rippleSpacing, RIPPLE_SPACING_RANGE, 2, "Ripple spacing (m)", WIND_RIPPLES),
    PF_WIND_RESPONSE_ROW(rippleJitter, RIPPLE_JITTER_RANGE, 2, "Ripple jitter (spacings)", WIND_RIPPLES),
    PF_WIND_RESPONSE_ROW(rippleOccupancy, RIPPLE_OCCUPANCY_RANGE, 2, "Ripple occupancy", WIND_RIPPLES),
    PF_WIND_RESPONSE_ROW(rippleBaseline, RIPPLE_BASELINE_RANGE, 2, "Ripple baseline", WIND_RIPPLES),
    // Spring: how a clump answers a front
    PF_WIND_RESPONSE_ROW(springFrequency, SPRING_FREQUENCY_RANGE, 2, "Spring frequency (Hz)", WIND_SPRING),
    PF_WIND_RESPONSE_ROW(springDamping, SPRING_DAMPING_RANGE, 2, "Spring damping (ratio)", WIND_SPRING),
    PF_WIND_RESPONSE_ROW(springSpread, SPRING_SPREAD_RANGE, 2, "Spring spread", WIND_SPRING),
    PF_WIND_RESPONSE_ROW(tipLag, TIP_LAG_RANGE, 2, "Tip lag (s)", WIND_SPRING),
    // Lean: how far the grass goes over
    PF_WIND_RESPONSE_ROW(steadyLean, STEADY_LEAN_RANGE, 3, "Steady lean (rad)", WIND_LEAN),
    PF_WIND_RESPONSE_ROW(gustLean, GUST_LEAN_RANGE, 3, "Gust lean (rad)", WIND_LEAN),
    PF_WIND_RESPONSE_ROW(dragKnee, DRAG_KNEE_RANGE, 1, "Drag knee (m/s)", WIND_LEAN),
    PF_WIND_RESPONSE_ROW(leanLimit, LEAN_LIMIT_RANGE, 2, "Lean limit (rad)", WIND_LEAN),
    PF_WIND_RESPONSE_ROW(impostorLean, IMPOSTOR_LEAN_RANGE, 2, "Impostor lean (x tip lean)", WIND_LEAN),
    // Blades: one blade against the next
    PF_WIND_RESPONSE_ROW(bladeLagSpread, BLADE_LAG_SPREAD_RANGE, 2, "Blade lag spread (s)", WIND_BLADES),
    PF_WIND_RESPONSE_ROW(bladeFlutter, BLADE_FLUTTER_RANGE, 3, "Blade flutter (rad)", WIND_BLADES),
    PF_WIND_RESPONSE_ROW(crosswindShrink, CROSSWIND_SHRINK_RANGE, 2, "Crosswind shrink", WIND_BLADES),
    PF_WIND_RESPONSE_ROW(swingStraighten, SWING_STRAIGHTEN_RANGE, 2, "Straighten in a swing", WIND_BLADES),
    // Wind shading
    PF_WIND_RESPONSE_ROW(gustBrightness, GUST_BRIGHTNESS_RANGE, 2, "Gust brightness", WIND_SHADING),
    PF_WIND_RESPONSE_ROW(layLight, LAY_LIGHT_RANGE, 2, "Lay light", WIND_SHADING),
    PF_WIND_RESPONSE_ROW(rootRoughness, ROOT_ROUGHNESS_RANGE, 2, "Root roughness (x tip)", WIND_SHADING),
    PF_WIND_RESPONSE_ROW(farHighlight, FAR_HIGHLIGHT_RANGE, 2, "Far highlight (Legacy fade)", WIND_SHADING_LEGACY),
```

And the check. Under the line
`static_assert(WIND_RESPONSE_SETTINGS.size() == 32, "one row per wind-response setting");`:

```cpp
static_assert(debug_panels::settingRowsValid(WIND_RESPONSE_SETTINGS));
```

### Checkpoint 4: the compiler reads the table

There is a new file, so generate again. Then build the game and two tests, and run these:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 '/t:SandboxGame;TutorialSettingRowsTests;TutorialGrassWindTests'
if ($LASTEXITCODE -ne 0) { throw 'The build failed.' }
& .\Build\Artifacts\Debug\TutorialSettingRowsTests\TutorialSettingRowsTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialSettingRowsTests failed.' }
& .\Build\Artifacts\Debug\TutorialGrassWindTests\TutorialGrassWindTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialGrassWindTests failed.' }
```

There must be 0 warnings. The program does what it did, because the packing and the panel
still have their own lines. The new test ends as in checkpoint 3. And Chapter 53's test
looks at the new rows already. Three of its lines are about them:

```text
PASS: the table's rows are GrassSettings' floats in declaration order: each member 4 bytes after the one before
PASS: the "Log values" line for default GrassSettings under the Grass demo's default world wind is byte-identical to the recorded output
PASS: every row stores its own range's max for a huge value and its min for a hugely negative one
```

**Predict:** in the row of `gustSpacing`, write 4 in place of 1, and build. Then put it
back, and take the label's text out, so that `nullptr` stands there. What stops you, and
when?

<details>
<summary>Check your answer</summary>

Each time the build stops at the `static_assert` below the table. A row may have 0 to 3
decimals, and it needs a label. So a bad row never gets into a program.

</details>

Put the row back.

### Packing from the rows

Now the loop. It gets a table, the settings, the block, and a switch. With `clamp` it holds
each value inside its row's range. That is for the whole table and not for one row: the
grass has always been packed like that, and the particles never were.

**Write it:** `packSettingRows(rows, settings, block, clamp)`, a function template like
`settingRowsValid`. For each row that has a member *and* a field it copies one into the
other. It goes at the end of `SettingRows.h`, above the line that closes the namespace. It
needs one include more, above `#include <array>`:

```cpp
#include <algorithm>
```

<details>
<summary>Check your answer</summary>

```cpp
// Copies each float row that has a field into that field of the GPU block, held inside the row's range when `clamp` is
// set.
template <class Settings, class Block, class Group, std::size_t Count>
void packSettingRows(const std::array<SettingRow<Settings, Block, Group>, Count>& rows, const Settings& settings,
                     Block& block, bool clamp)
{
    for (const SettingRow<Settings, Block, Group>& row : rows)
    {
        if (row.member != nullptr && row.field != nullptr)
        {
            const float value = settings.*(row.member);
            block.*(row.field) = clamp ? std::clamp(value, row.range.min, row.range.max) : value;
        }
    }
}
```

</details>

**And write this one:** `packWindResponse(settings, parameters)`, a `static` function in
**`GrassField.cpp`**, above the line
`GrassParameters GrassField::PackParameters(const GrassSettings& settings, const GrassFrame& frame) const`.
It calls the loop for the 32 rows. Then it takes care of the one line that was not like the
others. For that take the expression of your old line, exactly as it stands: the test also
tries a NaN.

<details>
<summary>Check your answer</summary>

```cpp
// File scope, above PackParameters: the 32 wind settings into their fields, each held inside its slider's range. The walk
// writes gustLengthMax first, held only to its own range; the statement below then replaces it, so the longest gust is
// never shorter than the shortest (Chapter 53's expression, as a statement).
static void packWindResponse(const GrassSettings& settings, GrassParameters& parameters)
{
    debug_panels::packSettingRows(WIND_RESPONSE_SETTINGS, settings, parameters, true);
    parameters.gustLengthMax = std::clamp(settings.gustLengthMax, clampTo(settings.gustLengthMin, GUST_LENGTH_RANGE),
                                          GUST_LENGTH_RANGE.max);
}
```

The loop has written `gustLengthMax` already, held inside its own range. The statement
writes it once more, and now it cannot be shorter than the shortest gust.

</details>

Now the 32 lines go. In `PackParameters` delete 39 lines, from
`        // Chapter 53: the wind response` through
`        .farHighlight    = clampTo(settings.farHighlight, FAR_HIGHLIGHT_RANGE),`. (Below
them: `    };`.) And under the line
`    std::copy(frame.frustum.planes.begin(), frame.frustum.planes.end(), parameters.frustumPlanes);`
call the new function. This is how the end of `PackParameters` looks then:

```cpp
        .shadowCandidates = settings.grassShadows ? 1u : 0u,
        .sampleCount = static_cast<uint>(m_context.formats.samples),
    };
    std::copy(frame.frustum.planes.begin(), frame.frustum.planes.end(), parameters.frustumPlanes);
    packWindResponse(settings, parameters);   // Chapter 53: the wind response
    return parameters;
```

There is no line left for `gustJitter`. **Work it out:** which places does a new setting of
the grass still have? And which of them can you forget without noticing?

<details>
<summary>Check your answer</summary>

Two members, a range and a row, and for now a slider. (The range needs a name, or
parentheses around it: the macro would cut `{ 0.0f, 1.0f }` in two at its comma.) If a
member is missing, the row does not compile. If the row is missing, the setting has no
number in the log, and after the next section it has no slider either. If its member stands
among the other 32, Chapter 53's test notices that as well: it wants the members of the rows
one behind the other. And if the row is there, the size check under the table wants the new
number. The one place that was silent is gone.

</details>

### Checkpoint 5: one loop packs 32 settings

The test can look at the table as well now. In `SettingRowsTests.cpp`, in place of the line
with the stage:

```cpp
#define PF_TEST_STAGE 1   // raised in sections 3, 5 and 6 of the lesson, and in section 1 of Chapter 56
```

Build the game and four tests, and run them. (Two of them are Chapter 42's. They pack grass
as well.)

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 '/t:SandboxGame;TutorialSettingRowsTests;TutorialGrassWindTests;TutorialWorldWindTests;TutorialWorldWindTurnTests'
if ($LASTEXITCODE -ne 0) { throw 'The build failed.' }
& .\Build\Artifacts\Debug\TutorialSettingRowsTests\TutorialSettingRowsTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialSettingRowsTests failed.' }
& .\Build\Artifacts\Debug\TutorialGrassWindTests\TutorialGrassWindTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialGrassWindTests failed.' }
& .\Build\Artifacts\Debug\TutorialWorldWindTests\TutorialWorldWindTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialWorldWindTests failed.' }
& .\Build\Artifacts\Debug\TutorialWorldWindTurnTests\TutorialWorldWindTurnTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialWorldWindTurnTests failed.' }
```

There must be 0 warnings, and all of them pass. The new test has five lines more before its
last one:

```text
PASS: the grass table is valid
PASS: no member between farHighlight and thicken
PASS: the grass table has a row for each of GRASS_WIND's 32
PASS: grass rows: each name of GRASS_WIND once, in order (32 cases)
PASS: grass rows: each row's member and field (32 cases)
PASS: settings rows, stage 1 (2080 checks)
```

The line `grass packing: PackParameters against the copy's packWindResponse (284 cases)` now
holds your loop against your 32 old lines. So the loop does the same.

**Predict:** give the row of `gustSpacing` 2 decimals in place of 1. Which of the tests
fails, and at what?

```cpp
    PF_WIND_RESPONSE_ROW(gustSpacing, GUST_SPACING_RANGE, 2, "Gust spacing (m)", WIND_GUSTS),
```

<details>
<summary>Check your answer</summary>

Not the new one. The packing has no decimals, and the panel still has its own `"%.1f"`. But
Chapter 53's test compares the line of **Log values** with one that was written down once:

```text
FAIL: the "Log values" line for default GrassSettings under the Grass demo's default world wind is byte-identical to the recorded output
1 checks failed.
```

It reads `gustSpacing=17.00` now, and there it is `gustSpacing=17.0`.

</details>

Put the 1 back.

<details>
<summary>And if you forget the statement for gustLengthMax?</summary>

Then nobody calls `clampTo` any more, and the compiler warns about that (C4505). The new
test fails as well, because the copy still has the old expression. But Chapter 53's test
passes. One day the copy will be gone, and then the warning is all that is left. That is one
more reason why a build has to end with 0 warnings.

</details>

---

## 4. The panel from the rows

The rows have a label, a range, decimals and a group. That is all a slider needs.

### One function draws a group

`DemoPanel.h` gets a function that draws all rows of one group. For that it needs the row,
`std::array` and `assert`. In place of the line `#include <imgui.h>`:

```cpp
#include "PillowFort/DebugPanels/SettingRows.h"

#include <imgui.h>

#include <array>
#include <cassert>
#include <cstddef>
```

**Write it:** `drawSettingRows(rows, group, settings)`, a function template, under the last
declaration in the file, `bool checkbox(const char*, bool*);`.

- It draws each row of the group with `sliderFloat`, Chapter 9's guarded slider:
  `sliderFloat(label, value, min, max, format, flags)`.
- The format comes out of a table with four entries, `"%.0f"` to `"%.3f"`.
- `SETTING_HOLDS` becomes `ImGuiSliderFlags_AlwaysClamp`.
- It returns whether a slider has changed.
- A group without any row is a mistake, and on the screen nobody would see it: something
  would be missing, and that is all. So in Debug an `assert` stops there.

<details>
<summary>Check your answer</summary>

```cpp
// Draws each row of `group`, in table order, as a guarded float slider: "%.<decimals>f", and a typed value held inside the
// range when the row says SETTING_HOLDS. This draws float rows only. Returns whether a slider changed. A group that draws
// no row is a mistake in the caller.
template <class Settings, class Block, class Group, std::size_t Count>
bool drawSettingRows(const std::array<SettingRow<Settings, Block, Group>, Count>& rows, Group group, Settings& settings)
{
    static constexpr const char* FORMAT[4] = { "%.0f", "%.1f", "%.2f", "%.3f" };
    bool changed = false;
    bool drew = false;
    for (const SettingRow<Settings, Block, Group>& row : rows)
    {
        if (row.group != group) { continue; }
        drew = true;
        ImGuiSliderFlags flags = 0;
        if ((row.flags & SETTING_HOLDS) != 0) { flags |= ImGuiSliderFlags_AlwaysClamp; }
        changed |= sliderFloat(row.label, &(settings.*row.member), row.range.min, row.range.max, FORMAT[row.decimals], flags);
    }
    assert(drew && "no row of this group");
    (void)drew;
    return changed;
}
```

In Release the `assert` is not there, and then nobody reads `drew`. `(void)drew;` keeps the
compiler quiet about that. The group has the table's own `enum` as its type. So a group from
another table does not compile.

</details>

### Wind response, from the rows

In **`GrassDemo.cpp`** each group is one call now. **Far highlight** stays inside
`BeginDisabled` and `EndDisabled`, as a group of its own. In place of the whole function
`drawWindResponse`, 71 lines (the comment above it stays):

```cpp
void drawWindResponse(GrassSettings& settings)
{
    if (ImGui::TreeNode("Gusts"))
    {
        pf::debug_panels::drawSettingRows(WIND_RESPONSE_SETTINGS, WIND_GUSTS, settings);
        ImGui::TreePop();
    }

    if (ImGui::TreeNode("Ripples"))
    {
        pf::debug_panels::drawSettingRows(WIND_RESPONSE_SETTINGS, WIND_RIPPLES, settings);
        ImGui::TreePop();
    }

    if (ImGui::TreeNode("Spring"))
    {
        pf::debug_panels::drawSettingRows(WIND_RESPONSE_SETTINGS, WIND_SPRING, settings);
        ImGui::TreePop();
    }

    if (ImGui::TreeNode("Lean"))
    {
        pf::debug_panels::drawSettingRows(WIND_RESPONSE_SETTINGS, WIND_LEAN, settings);
        ImGui::TreePop();
    }

    if (ImGui::TreeNode("Blades"))
    {
        pf::debug_panels::drawSettingRows(WIND_RESPONSE_SETTINGS, WIND_BLADES, settings);
        ImGui::TreePop();
    }

    if (ImGui::TreeNode("Wind shading"))
    {
        pf::debug_panels::drawSettingRows(WIND_RESPONSE_SETTINGS, WIND_SHADING, settings);
        // Only Legacy fade blends far normals toward the ground, so only it reads Far highlight. It is a group of its own so
        // it can be drawn disabled otherwise, and the tooltip asks about the group's one row, the last item drawn.
        ImGui::BeginDisabled(settings.surfaceModel != GRASS_SURFACE_LEGACY);
        pf::debug_panels::drawSettingRows(WIND_RESPONSE_SETTINGS, WIND_SHADING_LEGACY, settings);
        if (settings.surfaceModel != GRASS_SURFACE_LEGACY && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        {
            ImGui::SetTooltip("Only Legacy fade blends far normals toward the ground.");
        }
        ImGui::EndDisabled();
        ImGui::TreePop();
    }
}
```

Nobody calls `windSlider` any more. Delete it, with its comment: 5 lines, from
`// One wind-response slider: its range is the one PackParameters clamps to, and a typed value stays inside it.`
through `}`. And in `drawGrassPanel` a comment gets new words. In place of the line
`        // One node per group, in GrassSettings' order, each listing its settings in that order, as the log line does.`:

```cpp
        // One tree node per group of GrassSettings, in its order; each node draws its rows in table order, which is the log
        // line's order (Far highlight is a group of its own, inside Wind shading).
```

**One line more, for a tool.** Chapter 42 has a prepared pair of small programs, and
`Manifest.psd1` lists the files that they are made of. `DemoPanel.h` is one of them, and it
includes `SettingRows.h` now. So in `Tests/TutorialHarness/Checkpoints/Manifest.psd1`, under
the line `                'Source/PillowFort/DebugPanels/DemoPanel.h'`, add
`                'Source/PillowFort/DebugPanels/SettingRows.h'`, with the same 16 spaces
before it.

### Checkpoint 6: the same panel, out of a table

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 '/t:SandboxGame;TutorialSettingRowsTests;TutorialGrassWindTests;TutorialUiScaleTests'
if ($LASTEXITCODE -ne 0) { throw 'The build failed.' }
& .\Build\Artifacts\Debug\TutorialSettingRowsTests\TutorialSettingRowsTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialSettingRowsTests failed.' }
& .\Build\Artifacts\Debug\TutorialGrassWindTests\TutorialGrassWindTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialGrassWindTests failed.' }
& .\Build\Artifacts\Debug\TutorialUiScaleTests\TutorialUiScaleTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialUiScaleTests failed.' }
```

There must be 0 warnings, and the tests pass. Two lines of the new one compare the panel out
of your rows with your old sliders. One looks at what is drawn. The other types into all 32
sliders, a NaN among other things:

```text
PASS: grass panel: drawWindResponse against the copy (text, then draw list) (17 cases)
PASS: grass typed input: each wind slider, the copy against the engine (192 cases)
```

Now start the game with `--demo Grass`. **Wind response** has its six groups, with the same
sliders and the same values as before. Move the mouse over **Far highlight**, which is gray.
The tooltip is the one part of this panel that the test never sees.

**Predict:** in the row of `gustSpacing` take "(m)" out of the label:

```cpp
    PF_WIND_RESPONSE_ROW(gustSpacing, GUST_SPACING_RANGE, 1, "Gust spacing", WIND_GUSTS),
```

Which test notices, and what does it say? Which one does not?

<details>
<summary>Check your answer</summary>

Chapter 53's test never reads a label. The new one fails,
`FAIL: 22 of 2079 checks, stage 1`, and shows both texts:

```text
FAIL: grass panel: drawWindResponse against the copy (text, then draw list): case 'default-legacy': text differs at line 3: copy [    { 17.0 } Gust spacing (m)], live [    { 17.0 } Gust spacing]
```

When it wants to type into this slider, it does not find it. Then it says what kind of
mistake that is:

- `no row has this label: its label differs from the guide's, or its row is missing: compare your row's label with the chapter`
- `a row has this label, but the row's group is wrong: it is not a group drawn under this header or node: compare the row's group with the chapter`
- `a row has this label and the right group, but nothing draws it there: no call draws its group under this header or node (the fourth case: a slip outside the rows)`

Here it is the first. As long as the copy is there, a label that you *want* to change has to
change in three places: in the row, in the copy, and in the list `GRASS_WIND` of the test.

</details>

Put the label back.

Next in this chapter: [Sections 5 to 7 — Every kind of setting, and a SPIR-V module](SettingsAsRowsParticles.md).
