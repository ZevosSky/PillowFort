# 30 — A Rougher Sea

**Chapter 30's pages:** **1. Part 1 — Cascades** · [2. Parts 2 and 3 — A measured sea, and
foam that lingers](RougherSeaMeasured.md) · [3. Part 4 — The sky in the water](RougherSeaSky.md).

**Goal:** a sea that is right from two metres above the water, and from sixty. Chapter 29's
ocean is either smooth when you come close, or it repeats itself like wallpaper when you go
up. **Part 1** (sections 1–4, this page) makes one sea out of three oceans of different
sizes. **Part 2** (sections 5–7) gives its waves the heights that buoys have measured in the
North Sea. **Part 3** (section 8) lets the foam stay where a wave broke, and **Part 4**
(sections 9–11) puts the sky of Chapters 23 and 28 into the water.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, below | A copy of Chapter 29's demo | The same ocean, under a new name |
| 2, in section 1 | One number | Two faults of a single patch |
| 3, end of section 2 | Who holds which waves, and a new panel | Three patches, and their waves as numbers |
| 4, in section 3 | The images and the sets of three cascades | Nothing new, and a riddle in the preview |
| 5, in section 3 | Every pass, three times | Three oceans, and two things wrong with them |
| [6, end of section 3](#sea-bands-checkpoint) | A spectrum for a part of the waves | Which waves are where |
| 7, in section 4 | A surface that three maps move | Less than you think |
| 8, in section 4 | One function | Ripples, everywhere |
| [9, end of section 4](#sea-cascades-checkpoint) | A few timestamps | What it costs |

Checkpoints 10 to 16 are on the [second page](RougherSeaMeasured.md), 17 to 22 on the [third](RougherSeaSky.md).

**ROADMAP:** step 21+. It is a demo, in `Source/PillowFort/Demos/Sea/` (`pf::demos::sea`),
with shaders in `Shaders/Sea/`.

**Module:** `SeaDemo`. It begins as a copy of `OceanDemo`, and it uses four of Chapter 29's
shaders as they are. Chapters 31 and 32 put a rock and a boat into it.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter) lists what is taught here: when two patterns repeat
together (section 1), which waves a grid can hold (section 2), an area as a sum of thin
strips, and how to change what a number is counted "per" (section 5), a function of
directions that adds up to 1 (section 6), decay and half-life (section 8), and a highlight
of the right strength (section 10). From Chapter 29 you need the spectrum, Δ*k*, and how
fast a wave runs.

**Prerequisites:** Chapter 29, all three pages, built and running. This chapter begins with
a copy of its code. From other chapters:

- Chapter 20, sections [4](20-Compute-Fundamentals.md#4-storage-images) (storage images) and [5](20-Compute-Fundamentals.md#5-barriers-between-dispatches) (`computeToComputeBarrier`).
- Chapter 21, sections [1](21-GPU-Particles.md#1-the-pool) (data that stays on the graphics card from frame to frame) and
  [3](21-GPU-Particles.md#3-the-passes) (drag as an exponential). Both are for section 8.
- [Chapter 24, section 9](24-Image-Based-Lighting.md#9-both-paths-dome-lights-and-the-cost): `GpuTimestamps`, for section 4.
- [Chapter 8, section 4](08-Resources-And-Descriptors.md#4-getting-the-offscreen-image-to-the-screen) (a color that is picked in a panel is sRGB), and [Chapter 11,
  section 14](11-Meshes.md#14-one-light) (the sun's strength, and what a white surface sends back of it).
- For page 3: the engine's `Sky` of Chapter 23, sections [3](23-The-Sky.md#3-the-cube-on-the-gpu), [6](23-The-Sky.md#6-a-sky-computed-from-the-sun), [7](23-The-Sky.md#7-behind-everything-update-and-draw) and [8](23-The-Sky.md#8-one-setting-and-the-first-demo);
  its clouds, Chapter 28, sections [4](28-Clouds.md#4-the-cloud-cube-and-drawing-it) and [5](28-Clouds.md#5-the-march); and [Chapter 15's section 9](MaterialsShadingAndTangents.md#9-shading-three-brdfs-side-by-side), a
  highlight that is divided by its own total.

---

## What you are actually writing

A sea that is three seas at once: a big one with the long waves, a smaller one with the
short waves, and a very small one with the ripples. Each is Chapter 29's ocean, and the
water is their sum. (What comes out of it in the end, you can see on [page 3](RougherSeaSky.md#sea-sky-checkpoint).)

So do not begin with an empty file. Begin with a sea that runs, and change it.

**Make the copy.** In `Source/PillowFort/Demos/` make a folder `Sea`. Copy `OceanDemo.h` and
`OceanDemo.cpp` into it, and call them `SeaDemo.h` and `SeaDemo.cpp`. Then replace these, in
the two new files only. Most editors can do that for a whole folder at once. "Match case"
must be on:

```text
demos::ocean       ->   demos::sea
Demos/Ocean        ->   Demos/Sea
OceanDemo          ->   SeaDemo
OceanSettings      ->   SeaSettings
OceanPanel         ->   SeaPanel
"Ocean"            ->   "Sea"
"Ocean preview"    ->   "Sea preview"
OceanParameters    ->   ocean::OceanParameters
FftParameters      ->   ocean::FftParameters
the ocean          ->   the sea
an ocean           ->   a sea
```

The shaders keep their names. Paths such as `"Ocean/FftStage.comp.spv"` stay as they are,
for the new demo runs the same shaders. Its types have to say where they come from, because
they live in another namespace now: `ocean::OceanParameters`. (And change the `@brief` line
at the top. It is Chapter 30 now.)

In `Source/SandboxGame/Main.cpp` goes, after the ocean's two lines:

```cpp
#include "PillowFort/Demos/Sea/SeaDemo.h"
```

```cpp
    demoList.push_back(std::make_unique<demos::sea::SeaDemo>());                 // Chapter 30
```

### Checkpoint 1: a second ocean

Run `GenerateProjects.bat`, build, and start with `--demo Sea`. It is the ocean of Chapter
29, with the same waves, for it has the same seed. In the list of demos are now two of them.
From here on "Ocean" stays as it is, and every step of this chapter changes "Sea".

If the compiler complains, look at the first message only. Most likely one of the eleven
replacements is missing.

<a id="assembled-sea-owner"></a>

<details>
<summary>Where everything lands, and what later chapters make of it</summary>

```text
Shaders/Sea/
  SeaTypes.h                what C++ hands to the shaders                    sections 2 to 10
  SeaSpectrum.comp.glsl     one cascade's waves at the beginning             sections 3 and 5 to 7
  SeaFoam.comp.glsl         foam that stays for a while                      section 8
  SeaSurface.vert.glsl      Chapter 29's sheet, moved by three maps          sections 4 and 9
  SeaSurface.frag.glsl      water                                            sections 4, 8 and 10
Shaders/Ocean/              Chapter 29's, used as they are:
  FftStage.comp.glsl, OceanAnimate.comp.glsl, OceanAssemble.comp.glsl,
  OceanPreview.comp.glsl, Ocean.glsl, OceanTypes.h
Source/PillowFort/Demos/Sea/
  SeaDemo.h/.cpp            the demo                                         sections 1 to 11
Source/SandboxGame/Main.cpp two lines                                        above
```

In the finished reference the sea is divided into two classes. `SeaSurface` (`Source/PillowFort/Demos/Sea/SeaSurface.h`) has the
cascades, the foam and the water. `SeaDemo` keeps the camera, the frame and the scene pass.
In this way [Chapter 41](41-Grass-On-The-Island.md#ch41-one-coastal-frame) can lay the same sea around an island, without a second camera
or a second sky. The three FFTs run in a class that both oceans share ([Renderer
convergence](RendererConvergenceOneFftOwner.md#convergence-shared-fft), an optional step after this chapter). In this chapter everything is one
class, `SeaDemo`.

</details>

---

<a id="sea-cascades"></a>

# Part 1 — Cascades (sections 1–4)

## 1. Why one patch is not enough

A patch of *N* texels across *L* metres holds the waves that fit into it a whole number of
times (Chapter 29, section 2). The longest one is as long as the patch. The shortest one is
two texels long, for a wave needs a crest and a trough.

**Work it out**, for *N* = 256: from where to where do the waves of a patch go that is 300 m
wide? And with 37 m, and with 7 m?

<details>
<summary>Check your answer</summary>

| Patch *L* | Longest wave | Shortest wave, 2*L* / *N* | Repeats every |
| --- | --- | --- | --- |
| 300 m, as in Chapter 29 | 300 m | 2.3 m | 300 m |
| 37 m | 37 m | 29 cm | 37 m |
| 7 m | 7 m | 5.5 cm | 7 m |

</details>

You have a sea of your own now, so look at both ends of this. The slider for the patch stops
at 50 m. In `drawSeaPanel` let it go down to 2:

```cpp
        spectrumChanged |= debug_panels::sliderFloat("Patch size (m)", &settings.patchSize, 2.0f, 2000.0f, "%.0f",
```

### Checkpoint 2: two faults

Build, and start with `--demo Sea`.

1. Leave the patch at 300 m. Sink (Q) until you are 2 m above the water ("Camera" says how
   high you are), and look ahead.
2. Set **Patch size** to 37, **Suppression** to 0.02, and **Patches each side** to 4. What
   do you see now, from the same place?
3. Set **Foam threshold** to 0.8, so that there is more to see. Rise (E) to about 60 m, and
   look down at a slant. **Predict** first: what has to be visible from here?
4. Look at "Height" in the preview, with both patches. How many crests fit into the picture?

<details>
<summary>What you see</summary>

1. The water is as smooth as oil. Everything shorter than 2.3 m is missing, and from here
   you would have to see it.
2. There are ripples, down to 29 cm.
3. A wallpaper. The same white streaks lie next to each other in rows and columns, every 37 m.
4. With 300 m there are many. With 37 m there are one or two, and they go from one edge to
   the other. **This** is what your eye finds again and again from above: the waves that are
   about as long as the patch itself.

</details>

So a large patch lacks the small waves, and a small one shows its repeats. Could one patch
hold both? **Work it out:** how many texels would it need, for waves from 250 m down to 5.5
cm? (The FFT wants a power of two.)

<details>
<summary>Check your answer</summary>

*N* = 2 · 250 / 0.055, that is 9,091. The next power of two is 16,384, and its square is 268
million texels.

Three patches of 256 × 256, one of 250 m, one of 37 m and one of 7 m, hold the same waves in
196,608.

</details>

That is the way out: several patches of different sizes, **added up**. Each is a whole ocean
of Chapter 29, and a point of the water moves by the sum of what they say. Such patches are
called **cascades**.

### When does the sum repeat?

Each of them still repeats, one every 250 m, another every 37 m. Their sum repeats only
where both begin anew at the same place.

**Work it out:** how far is that for 250 m and 40 m? And for 250 m and 37 m? Which would you take?

<details>
<summary>Check your answer</summary>

It is the shortest distance that is a whole number of both, their **least common multiple**.
For 250 and 40 that is 1000 m: 4 times 250, and 25 times 40. For 250 and 37 it is 37 · 250 =
9250 m, because 37 is a prime number and does not divide 250. So 37 m is better than 40 m,
although it is nearly the same size.

This does not make the big patch's own waves any rarer. They are there again after 250 m.
But now a different piece of the small waves lies on each of them, and your eye no longer
finds two places that are alike.

</details>

## 2. Bands: each wave in exactly one cascade

A wave of 10 m fits into the 250 m patch, and into the one of 37 m as well. **Work it out:**
both hold it, with the same strength but different dice. What is then twice as large as it
should be? And how much too high are the 10 m waves?

<details>
<summary>Check your answer</summary>

Their strength, which is counted in *squares* of heights (Chapter 29, section 7). So the
heights are √2 times as large, 41 % too high.

</details>

So each wave has to be in exactly one cascade. Each cascade gets a **band** of wavelengths,
and where one band ends, the next begins. But where should that be? Two things have a say.

- **A wave must not be nearly as long as its patch.** You have seen why. Let a cascade keep
  only the waves that fit into it at least 6 times.
- **A wave must not have too few texels.** With two of them it is a zigzag, and no sampler
  makes it round again. From about 6 texels on a wave looks like a wave.

**Work it out**, with patches of 250, 37 and 7 m and 256 texels:

1. What is the longest wave of the 37 m cascade? And of the 7 m one?
2. All that is longer goes to the next larger cascade. How many of *its* texels does the
   shortest wave have there? Is that enough?
3. How many times smaller may the next patch be at most, so that both rules hold?

<details>
<summary>Check your answers</summary>

1. 37 / 6 = 6.17 m, and 7 / 6 = 1.17 m.
2. A texel of the 250 m patch is 0.98 m wide, so 6.17 m are 6.3 texels. A texel of the 37 m
   patch is 14.5 cm, and 1.17 m are 8.1 texels. Enough, both times.
3. *L*₁ / 6 must be at least 6 texels of the larger patch, 6 *L*₀ / *N*. So *L*₀ / *L*₁ may
   be at most *N* / 36, and for 256 that is **7.1**. Here it is 6.8 and 5.3.

| Cascade | Patch | Texel | Its waves |
| --- | --- | --- | --- |
| 0 | 250 m | 98 cm | 250 m to 6.17 m |
| 1 | 37 m | 14.5 cm | 6.17 m to 1.17 m |
| 2 | 7 m | 2.7 cm | 1.17 m to 5.5 cm. The last ones are as fine as its texels can hold |

![Three cascades added up: cascade 0, 250 m, holds waves from 250 m to 6.2 m, the swell and the sea; cascade 1, 37 m, holds 6.2 m to 1.2 m, the chop on it; cascade 2, 7 m, holds 1.2 m and shorter, the ripples on that. Their sum is the sea.](images/three-cascades-added-up.svg)

The number 6 is no law. With 4 you see more of the repeats. With 8 each cascade holds fewer
waves, and you need more cascades.

</details>

<a id="ch30-bands-that-neither-duplicate-nor-lose-waves"></a>

### Attempt CH30-bands-that-neither-duplicate-nor-lose-waves: from where to where

The shaders do not count in metres but in wave numbers, |*k*| = 2π / wavelength. Write the
function that says from where to where a cascade goes:

```cpp
glm::vec2 Band(uint32_t cascade) const;   // SeaDemo.h, private. x: the smallest |k| that it holds, y: the largest
```

- The sizes are in `m_settings.patchSizes`, an array of three, the largest first.
  `SEA_CASCADE_COUNT` is 3. You will add both right after this.
- Cascade 0 has no larger one above it, and takes everything that is too long for the
  others. Cascade 2 has no smaller one below it, and takes everything that its texels can
  hold.
- With `m_settings.solo` you will look at one cascade alone. If it is 0 or more, a cascade
  holds every wave that it can.
- These two constants go to the top of the namespace in `SeaDemo.cpp`:

```cpp
constexpr float PI      = 3.14159265358979f;

// Section 2. Each cascade starts where its own patch holds BAND_WAVES waves across.
constexpr float BAND_WAVES = 6.0f;
```

**Acceptance:** Checkpoint 3 shows your numbers. Work them out on paper first, in radians per metre.

**Transfer:** one wave may have exactly the wave number at which cascade 0 ends and cascade
1 begins. The shader will ask for each wave whether it is in the band. How must it ask, so
that this wave is in one of them, and not in both, or in none?

<details>
<summary>Hint 1: six waves across</summary>

A wave that fits six times into *L* is *L* / 6 long. Its wave number is 2π / (*L* / 6).

</details>

<details>
<summary>Hint 2: only one formula</summary>

Where a cascade ends, the next one begins. So its largest wave number is the *smallest* one
of the next cascade, and you need the formula only for the smallest.

</details>

<details>
<summary>Hint 3: no end</summary>

"No limit" can be a number that no wave reaches, such as `1.0e9f`.

</details>

<details>
<summary>Worked solution: <code>Band</code></summary>

```cpp
glm::vec2 SeaDemo::Band(uint32_t cascade) const
{
    constexpr float NO_LIMIT = 1.0e9f;
    if (m_settings.solo >= 0)
    {
        return { 0.0f, NO_LIMIT };
    }
    const auto& sizes   = m_settings.patchSizes;
    const float lowest  = cascade == 0 ? 0.0f : BAND_WAVES * 2.0f * PI / sizes[cascade];
    const float highest = cascade + 1 == SEA_CASCADE_COUNT ? NO_LIMIT : BAND_WAVES * 2.0f * PI / sizes[cascade + 1];
    return { lowest, highest };
}
```

The numbers are 0 to 1.02, 1.02 to 5.39, and 5.39 to no end.

**The transfer.** With "at least" at one end and "less than" at the other:
`k >= lowest && k < highest`. The wave at the border is then in cascade 1 and not in cascade
0. It only works because both get the *same* number, to the last bit. Here they do, for both
come from the same formula with the same size.

</details>

### A panel for three patches

Now the settings. `Shaders/Sea/SeaTypes.h` is a new file. For the moment it holds one
number, and it will grow:

```c
/* Shaders/Sea/SeaTypes.h - Chapter 30's C++/GLSL twins. GLSL includes it as
   "SeaTypes.h", C++ as "Sea/SeaTypes.h". The FFT's own types are Chapter 29's
   OceanTypes.h, used as they are. */
#ifndef PF_SEA_TYPES_H
#define PF_SEA_TYPES_H

#include "SharedShaderTypes.h"   /* the vec4 and uint aliases, on the C++ side */

/* Patches of different sizes, each holding its own band of waves (section 2). */
#define SEA_CASCADE_COUNT 3

#endif
```

Include it in `SeaDemo.h`, as `"Sea/SeaTypes.h"`, below `"Ocean/OceanTypes.h"`. This struct
takes the place of the one that you have copied:

```cpp
// What the panels edit. CPU state: it survives Teardown and Setup.
// Colors are sRGB, as the swatches show them.
struct SeaSettings
{
    // The cascades (sections 2-4). Changing any of these rebuilds the spectra.
    std::array<float, SEA_CASCADE_COUNT> patchSizes{ 250.0f, 37.0f, 7.0f };   // metres, largest first
    int solo = -1;                          // -1: every cascade, each its own band; c: cascade c alone, every wave it holds

    // The spectrum (sections 5-7). Changing any of these rebuilds the spectra too.
    float windSpeed         = 12.0f;        // m/s
    float windAzimuth       = 0.0f;         // degrees the wind blows toward, turning from -Z toward +X
    float phillipsAmplitude = 0.002f;       // Chapter 29's A
    float suppression       = 0.02f;        // metres: waves shorter than this fade out
    int   seed              = 1;

    // Every frame, without a new spectrum (sections 4 and 8).
    float choppiness    = 1.0f;             // lambda, the same for every cascade
    float timeScale     = 1.0f;
    float foamThreshold = 0.75f;            // a cascade's Jacobian below this foams
    glm::vec3 waterColor { 0.03f, 0.16f, 0.20f };   // sRGB
    glm::vec3 skyColor   { 0.70f, 0.80f, 0.90f };   // sRGB, at the horizon
    float sunElevation  = 15.0f;            // degrees above the horizon
    float sunAzimuth    = 0.0f;             // degrees, turning from -Z toward +X
    float sunIntensity  = 20.0f;            // for now, as in Chapter 29
    float hazeDistance  = 900.0f;           // metres
    int   tileRadius    = 1;                // largest-cascade patches drawn on each side of the camera's

    // Chapter 29's preview.
    int   view           = static_cast<int>(OCEAN_VIEW_SPECTRUM);
    float previewGain    = 1.0f;
};
```

A sea needs no test wave and no loop, so they are gone. There are three patches now in place
of one, and the suppression is 2 cm, or it would swallow the ripples.

`PackParameters` becomes `PackCascade`. It fills the same struct, for one cascade:

```cpp
    ocean::OceanParameters PackCascade(uint32_t cascade) const;   // SeaDemo.h, in place of PackParameters
```

```cpp
// What Chapter 29's passes and its surface read, for one cascade.
ocean::OceanParameters SeaDemo::PackCascade(uint32_t cascade) const
{
    const uint32_t tileRadius = static_cast<uint32_t>(std::clamp(m_settings.tileRadius, 0, 4));
    return ocean::OceanParameters{
        .wind          = glm::vec4(azimuthDirection(m_settings.windAzimuth), m_settings.windSpeed, 0.0f),
        .sun           = glm::vec4(sunTravelDirection(m_settings.sunElevation, m_settings.sunAzimuth), m_settings.sunIntensity),
        .waterColor    = glm::vec4(scene::srgbToLinear(m_settings.waterColor), 0.0f),
        .skyColor      = glm::vec4(scene::srgbToLinear(m_settings.skyColor), 0.0f),
        .amplitude     = m_settings.phillipsAmplitude,
        .patchSize     = m_settings.patchSizes[cascade],
        .suppression   = m_settings.suppression,
        .choppiness    = m_settings.choppiness,
        .time          = m_time,
        .foamThreshold = m_settings.foamThreshold,
        .hazeDistance  = m_settings.hazeDistance,
        .previewGain   = m_settings.previewGain,
        .seed          = static_cast<uint32_t>(m_settings.seed),
        .view          = static_cast<uint32_t>(m_settings.view),
        .tiles         = 2u * tileRadius + 1u,
    };
}
```

The direction of the wind, which Chapter 29 worked out in the same place, is a function of
its own now, above the namespace. A second direction will need it in section 7:

```cpp
// File scope. A direction on the water from an azimuth: 0 is toward -Z, positive turns toward +X.
static glm::vec2 azimuthDirection(float azimuthDegrees)
{
    const float azimuth = glm::radians(azimuthDegrees);
    return { std::sin(azimuth), -std::cos(azimuth) };
}
```

Both panels are new, too. They hold nothing that you do not know. Take these in place of the
copied `VIEW_NAMES`, `drawPreviewPanel` and `drawSeaPanel`, and include `<string>`:

<details>
<summary>The two panels</summary>

```cpp
// Chapter 29's preview, with the views that make sense for a sea.
static const char* const VIEW_NAMES[] = {
    "Spectrum |h0|",
    "Height",
    "Normal",
    "Jacobian (white: foam)",
};

static void drawPreviewPanel(SeaSettings& settings, ImTextureID preview)
{
    ImGui::SetNextWindowPos(debug_panels::uiPosition(360.0f, 250.0f), ImGuiCond_FirstUseEver);   // under the engine's title bars
    ImGui::SetNextWindowCollapsed(true, ImGuiCond_FirstUseEver);              // a title bar until clicked
    if (ImGui::Begin("Sea preview"))
    {
        int view = settings.view - static_cast<int>(OCEAN_VIEW_SPECTRUM);
        ImGui::Combo("Show", &view, VIEW_NAMES, IM_ARRAYSIZE(VIEW_NAMES));
        settings.view = view + static_cast<int>(OCEAN_VIEW_SPECTRUM);
        pf::debug_panels::sliderFloat("Brightness", &settings.previewGain, 0.01f, 100.0f, "%.2f", ImGuiSliderFlags_Logarithmic);
        const float side = debug_panels::uiPixels(256.0f);
        ImGui::Image(preview, ImVec2(side, side));
    }
    ImGui::End();
}
```

```cpp
// The sea's settings. True when the spectra have to be made anew.
static bool drawSeaPanel(SeaSettings& settings)
{
    bool changed = false;
    if (debug_panels::beginDemoPanel("Sea", debug_panels::DemoPanelSlot::BelowCamera))
    {
        // Each group of controls folds away under its name (Chapter 09 section 6).
        if (ImGui::CollapsingHeader("Cascades (rebuild the spectra)"))
        {
            for (int c = 0; c < SEA_CASCADE_COUNT; ++c)
            {
                const std::string label = "Cascade " + std::to_string(c) + " patch (m)";
                changed |= debug_panels::sliderFloat(label.c_str(), &settings.patchSizes[c], 2.0f, 2000.0f, "%.1f",
                                                     ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
                // Section 2: the band it holds, as wavelengths.
                const bool  first   = c == 0 || settings.solo == c;
                const bool  last    = c + 1 == SEA_CASCADE_COUNT || settings.solo == c;
                const float longest = first ? settings.patchSizes[c] : settings.patchSizes[c] / BAND_WAVES;
                if (last)
                {
                    ImGui::TextDisabled("    waves %.1f m and shorter", longest);
                }
                else
                {
                    ImGui::TextDisabled("    waves %.1f m to %.2f m", longest, settings.patchSizes[c + 1] / BAND_WAVES);
                }
            }
            // The combo counts from 0; solo counts from -1, "off".
            int solo = settings.solo + 1;
            changed |= ImGui::Combo("Solo", &solo, "Off: every cascade, each its band\0"
                                                   "Cascade 0 alone, every wave it holds\0"
                                                   "Cascade 1 alone, every wave it holds\0"
                                                   "Cascade 2 alone, every wave it holds\0");
            settings.solo = solo - 1;
        }

        if (ImGui::CollapsingHeader("Spectrum (rebuilds)"))
        {
            // Clamped even when typed: Phillips's largest wave is V^2 / g, and a typed 0 divides by it in
            // the spectrum's shader, an infinity that only IEEE rules keep out of h0.
            changed |= pf::debug_panels::sliderFloat("Wind speed (m/s)", &settings.windSpeed, 1.0f, 30.0f, "%.3f",
                                                     ImGuiSliderFlags_AlwaysClamp);
            changed |= pf::debug_panels::sliderFloat("Wind toward (deg)", &settings.windAzimuth, -180.0f, 180.0f);
            changed |= pf::debug_panels::sliderFloat("Suppression (m)", &settings.suppression, 0.0f, 1.0f, "%.3f");
            changed |= ImGui::InputInt("Seed", &settings.seed);
        }

        if (ImGui::CollapsingHeader("Every frame (no spectrum rebuild)"))
        {
            // Clamped even when typed: a huge choppiness overflows the Jacobian to inf - inf (Chapter 29 section 11).
            debug_panels::sliderFloat("Choppiness", &settings.choppiness, 0.0f, 2.5f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
            debug_panels::sliderFloat("Time scale", &settings.timeScale, 0.0f, 4.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
            debug_panels::colorEdit3("Water", &settings.waterColor.x);
            debug_panels::colorEdit3("Sky", &settings.skyColor.x);
            debug_panels::sliderFloat("Sun elevation", &settings.sunElevation, 0.0f, 90.0f);
            debug_panels::sliderFloat("Sun azimuth", &settings.sunAzimuth, -180.0f, 180.0f);
            // Clamped even when typed: a typed negative haze overflows exp(-range / haze), and a 0 divides by zero.
            debug_panels::sliderFloat("Haze (m)", &settings.hazeDistance, 50.0f, 5000.0f, "%.0f",
                                      ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
            ImGui::SliderInt("Patches each side", &settings.tileRadius, 1, 4, "%d", ImGuiSliderFlags_AlwaysClamp);   // section 9's skirt needs a ring of patches
        }
    }
    ImGui::End();
    return changed;
}
```

</details>

Under each patch the panel writes from where to where its waves go. **Patches each side**
begins at 1 from here on. Section 9 says why.

**Now build, and let the compiler lead you.** It names each place that still asks for
something that is gone. Put them right one after the other:

- `Update` calls `drawSeaPanel(m_settings)`.
- `Record` gets its `parameters` from `PackCascade(0)`: the sea is the largest cascade, for now.
- `Record` no longer asks for a test wave. Of the whole `if` only this is left:

```cpp
    // 3. This moment's waves.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_animatePipeline);
```

Nobody uses `m_testWavePipeline` any more, and that the compiler does not tell you. Take it
out in three places: in `SeaDemo.h`, in the table of `CreateComputePipelines`, and in
`Teardown`.

And **for now** a window with the numbers of your `Band`, in `Update` below the panels:

```cpp
    // For now: what Band says.
    if (ImGui::Begin("Bands"))
    {
        for (uint32_t c = 0; c < SEA_CASCADE_COUNT; ++c) { ImGui::Text("%u: %.2f to %.2f rad/m", c, Band(c).x, Band(c).y); }
    }
    ImGui::End();
```

### Checkpoint 3: who holds what

Run `GenerateProjects.bat`, build, and start with `--demo Sea`. The sea is a single patch
still, of 250 m. Open **Cascades** in the "Sea" panel, and compare its three lines and the
three of the window "Bands" with your paper.

- The panel says "250.0 m to 6.17 m", "6.2 m to 1.17 m", and "1.2 m and shorter". The window
  says 0.00 to 1.02, 1.02 to 5.39, and 5.39 to 1000000000.00.
- Set cascade 1 to 30 m. What does the first line say now? **Work it out:** which of the two
  rules is broken, and by how much?
- Set **Solo** to a cascade. In "Bands" every line goes from 0 to no end.

<details>
<summary>Check your answer</summary>

Cascade 0 goes down to 5.00 m now, and that is 5.1 of its texels. The rule wants 6. And 250
/ 30 = 8.3 is more than 7.1.

</details>

Set cascade 1 back to 37 m.

## 3. A cascade is Chapter 29's ocean

> **Jump:** until now an ocean was a set of images and passes, and you had one of it. From
> here on it is a *value*, and you have three. Every one of Chapter 29's passes runs three
> times, each time with another cascade's images and with that cascade's patch size. None of
> the shaders knows that there are three.

### Three of everything

**Work it out** before you write it. Chapter 29 has eight images: `h0`, two copies each of
the spectra A and B, the displacement, the normals, and the preview. It has three descriptor
sets, two for the FFT and one for all other passes.

1. Which images does each cascade need for itself? How many are there in the end?
2. Could the three share the four images of the FFT, if one cascade is worked out after the other?
3. How many sets does it take?

<details>
<summary>Check your answers</summary>

1. All but the preview, which shows one cascade at a time: 3 · 7 + 1 = 22.
2. Yes. The spectra are needed only until a cascade's two maps are finished. It would save 4
   MB for each of the other two. But then the graphics card has to finish one cascade before
   it begins the next. With images of their own it can work on all three side by side.
3. Three for each cascade, nine in all.

</details>

So one cascade is one struct. In `SeaDemo.h`, above the class:

```cpp
// Section 3. One cascade is Chapter 29's ocean: the same images and the same sets.
struct Cascade
{
    vulkan_graphics::AllocatedImage                h0;             // rg32f
    std::array<vulkan_graphics::AllocatedImage, 2> spectrumA;      // rgba32f, the FFT's ping-pong
    std::array<vulkan_graphics::AllocatedImage, 2> spectrumB;      // rgba32f
    vulkan_graphics::AllocatedImage                displacement;   // rgba16f
    vulkan_graphics::AllocatedImage                normals;        // rgba16f: normal xyz, Jacobian w
    std::array<VkDescriptorSet, 2>                 fftSets{};
    VkDescriptorSet                                set = VK_NULL_HANDLE;   // Chapter 29's ocean set
};
```

In the class, `m_cascades` takes the place of `m_h0`, `m_spectrumA`, `m_spectrumB`,
`m_displacement`, `m_normals`, `m_fftSets` and `m_oceanSet`:

```cpp
    std::array<Cascade, SEA_CASCADE_COUNT> m_cascades;
```

What there is only once keeps its place, but gets a better name. Replace in both files, as before:

```text
m_ocean                ->   m_cascade
oceanRange             ->   cascadeRange
oceanLayoutInfo        ->   cascadeLayoutInfo
createdOceanLayout     ->   createdCascadeLayout
failed for the sea."   ->   failed for the cascades."
```

**Write it:** `CreateImages` has a fixed list of eight. It becomes a `std::vector` that a
loop over the cascades fills (include `<vector>`). In `CreateDescriptors` three things
change: the two calls of `createDescriptorSets` make the sets of all cascades at once, there
are more infos and writes, and the writes stand in a loop.

<details>
<summary><code>CreateImages</code>, and the three pieces of <code>CreateDescriptors</code></summary>

```cpp
InitializationResult SeaDemo::CreateImages()
{
    // Chapter 29's images for every cascade, all but the preview. One preview serves them all.
    const VkImageUsageFlags storage           = VK_IMAGE_USAGE_STORAGE_BIT;
    const VkImageUsageFlags storageAndSampled = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    struct Entry
    {
        AllocatedImage*   image;
        VkFormat          format;
        VkImageUsageFlags usage;
    };
    std::vector<Entry> images;
    for (Cascade& cascade : m_cascades)
    {
        images.insert(images.end(), {
            { &cascade.h0,           VK_FORMAT_R32G32_SFLOAT,       storage },
            { &cascade.spectrumA[0], VK_FORMAT_R32G32B32A32_SFLOAT, storage },
            { &cascade.spectrumA[1], VK_FORMAT_R32G32B32A32_SFLOAT, storage },
            { &cascade.spectrumB[0], VK_FORMAT_R32G32B32A32_SFLOAT, storage },
            { &cascade.spectrumB[1], VK_FORMAT_R32G32B32A32_SFLOAT, storage },
            { &cascade.displacement, VK_FORMAT_R16G16B16A16_SFLOAT, storageAndSampled },
            { &cascade.normals,      VK_FORMAT_R16G16B16A16_SFLOAT, storageAndSampled },
        });
    }
    images.push_back({ &m_preview, VK_FORMAT_R8G8B8A8_UNORM, storageAndSampled });

    // Every image is first touched by a compute shader, in GENERAL (Chapter 29 section 4).
    for (const Entry& entry : images)
    {
        *entry.image = createStorageImage(m_context.vulkan, entry.format, { FFT_SIZE, FFT_SIZE }, entry.usage);
        if (entry.image->image == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating a sea image failed.");
        }
    }
    return InitializationResult::success();
}
```

In place of the two calls. The pool that the helper makes is as large as the sets need, so
nothing else has to be counted:

```cpp
    std::array<VkDescriptorSet, 2 * SEA_CASCADE_COUNT> fftSets{};
    std::array<VkDescriptorSet, SEA_CASCADE_COUNT>     cascadeSets{};
    if (!createDescriptorSets(m_context.vulkan, { bindings.data(), 4 }, m_fftSetLayout, m_fftPool, fftSets))
    {
        return InitializationResult::failure("Creating the sea's FFT descriptor sets failed.");
    }
    if (!createDescriptorSets(m_context.vulkan, bindings, m_cascadeSetLayout, m_cascadePool, cascadeSets))
    {
        return InitializationResult::failure("Creating the cascades' descriptor sets failed.");
    }
```

In place of the arrays with 14 places. A cascade has eight writes for its two FFT sets, and
six for its own:

```cpp
    std::array<VkDescriptorImageInfo, 14 * SEA_CASCADE_COUNT> infos{};
    std::array<VkWriteDescriptorSet, 14 * SEA_CASCADE_COUNT>  writes{};
```

In place of the loop over the FFT's two sets, and of the six lines below it. The binding 5
of *every* cascade is the one preview:

```cpp
    for (uint32_t c = 0; c < SEA_CASCADE_COUNT; ++c)
    {
        Cascade& cascade = m_cascades[c];
        cascade.fftSets  = { fftSets[2 * c], fftSets[2 * c + 1] };
        cascade.set      = cascadeSets[c];

        // Chapter 29's table, for this cascade's images.
        for (uint32_t s = 0; s < 2; ++s)
        {
            add(cascade.fftSets[s], 0, cascade.spectrumA[s]);
            add(cascade.fftSets[s], 1, cascade.spectrumB[s]);
            add(cascade.fftSets[s], 2, cascade.spectrumA[1 - s]);
            add(cascade.fftSets[s], 3, cascade.spectrumB[1 - s]);
        }
        add(cascade.set, 0, cascade.h0);
        add(cascade.set, 1, cascade.spectrumA[0]);
        add(cascade.set, 2, cascade.spectrumB[0]);
        add(cascade.set, 3, cascade.displacement);
        add(cascade.set, 4, cascade.normals);
        add(cascade.set, 5, m_preview);        // every cascade's set names the one preview
    }
```

</details>

The images go in `Teardown`, cascade by cascade. This takes the place of the list of eight
and of the loop below it:

```cpp
    for (Cascade& cascade : m_cascades)
    {
        AllocatedImage* images[] = { &cascade.normals, &cascade.displacement, &cascade.spectrumB[1],
                                     &cascade.spectrumB[0], &cascade.spectrumA[1], &cascade.spectrumA[0], &cascade.h0 };
        for (AllocatedImage* image : images)
        {
            destroyImage(m_context.vulkan, *image);   // null handles: no-op
        }
        cascade.fftSets = {};
        cascade.set     = VK_NULL_HANDLE;
    }
    destroyImage(m_context.vulkan, m_preview);
```

Take out the last line, `m_fftSets = {};`, and `m_cascadeSet` in the line above it.

**One step at a time.** Before all passes run three times, let them run for one cascade.
`CreateSurface`, `RecordFft` and `Record` each begin with this line:

```cpp
    const Cascade& cascade = m_cascades[0];   // for now: only the largest
```

and where they had members, they now have `cascade.displacement`, `cascade.normals`,
`cascade.set` and `cascade.fftSets`. The compiler names every place.

Only the preview looks further already. It gets a setting in front of `view`, a choice as
the first line in its window, and the set of the cascade that you pick, between the last
`vkCmdBindPipeline` and its `vkCmdDispatch`:

```cpp
    int   previewCascade = 0;
```

```cpp
        ImGui::Combo("Cascade", &settings.previewCascade, "0 (largest)\0" "1\0" "2 (smallest)\0");
```

```cpp
    // The preview shows the cascade that the panel picked: its set, for this one dispatch.
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_cascadeLayout,
                            0, 1, &m_cascades[m_settings.previewCascade].set, 0, nullptr);
```

### Checkpoint 4: a riddle in the preview

Build, and start with `--demo Sea`. The sea must look as before, and the log must stay
silent. That is the test for 22 images and nine sets.

Click on the small arrow in the title bar "Sea preview", if the window is closed. Show
"Height" for cascade 0, and then for 1 and 2. **Predict** first what you will see there.

<details>
<summary>What you see</summary>

For cascade 0 the waves, as always. For the other two: black, or a pattern of dots, or
whatever lay in that memory before. Nobody has ever written into those images. That is
allowed, and validation says nothing. It only means that nothing in the picture has a
meaning.

</details>

### The same passes, three times

<a id="ch30-one-barrier-for-three"></a>

### Attempt CH30-one-barrier-for-three: sixteen stages for three oceans

`RecordFft` has 16 stages for one cascade, and after each stage a barrier. Now it has to do
that for three. Write it so that it still has **16 barriers** and not 48.

- Which dispatches must wait for which? And which have nothing to do with each other?
- The push constants say which stage and which direction. Are they different for the three
  cascades? How often do you have to push them?
- `cascade.fftSets[source]` is the pair of images that a stage reads.

**Acceptance:** Checkpoint 5: all three cascades move, and validation is silent, also with
its look into the shaders (Chapter 20, section 5).

**Transfer:** what would you see if the loop over the cascades stood *outside*, around
everything, so that each cascade runs through its 16 stages alone? Would anything be wrong?

<details>
<summary>Hint 1: who waits for whom</summary>

Stage 3 of cascade 1 needs stage 2 of cascade 1. It needs nothing from cascade 0, for the
two have no image in common.

</details>

<details>
<summary>Hint 2: what a barrier covers</summary>

`computeToComputeBarrier` names stages and accesses, no image. Everything that was recorded
before it is finished for everything that comes after it.

</details>

<details>
<summary>Hint 3: the innermost loop</summary>

The loop over the cascades is the innermost one: bind, dispatch, bind, dispatch, bind,
dispatch, and then one barrier.

</details>

<details>
<summary>Worked solution: <code>RecordFft</code></summary>

```cpp
void SeaDemo::RecordFft(VkCommandBuffer commandBuffer)
{
    const uint32_t groups = groupCount(FFT_SIZE, OCEAN_GROUP_SIZE);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_fftPipeline);

    uint32_t source = 0;
    for (uint32_t direction = 0; direction < 2; ++direction)
    {
        for (uint32_t stage = 0; stage < FFT_STAGES; ++stage)
        {
            const ocean::FftParameters fft{ .stage = stage, .direction = direction };
            vkCmdPushConstants(commandBuffer, m_fftLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(fft), &fft);

            // The same stage for every cascade, each through its own pair of sets.
            for (const Cascade& cascade : m_cascades)
            {
                vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_fftLayout,
                                        0, 1, &cascade.fftSets[source], 0, nullptr);
                vkCmdDispatch(commandBuffer, groups, groups, 1);
            }

            // One barrier for all of them: the cascades touch different images, so
            // they need no order among themselves, only before the next stage.
            computeToComputeBarrier(commandBuffer);
            source = 1 - source;
        }
    }
}
```

The three dispatches of a stage may run in any order, or all at once. The push constants are
the same for the three. They stay when another set of the same layout is bound, so one push
for each stage is enough.

**The transfer.** Nothing would be wrong. You would see the same sea. But there would be 48
barriers, and at each of them the next dispatch waits until the one before it is finished.
With the loop inside, there is three times as much to do between two such pauses, and that
keeps more of the graphics card busy.

</details>

All other passes go the same way: bind the pipeline once, then for each cascade its set, its
constants and a dispatch, and then one barrier. So steps 2 to 6 of `Record` move into a
function of their own. **Write `RecordWaves`.** A small lambda does the two lines that every
dispatch needs, for one cascade:

```cpp
void RecordWaves(VkCommandBuffer commandBuffer);   // SeaDemo.h, private
```

```cpp
    const auto bindCascade = [&](uint32_t c, const void* constants, uint32_t size) {
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_cascadeLayout,
                                0, 1, &m_cascades[c].set, 0, nullptr);
        vkCmdPushConstants(commandBuffer, m_cascadeLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, size, constants);
    };
```

<details>
<summary><code>RecordWaves</code></summary>

```cpp
void SeaDemo::RecordWaves(VkCommandBuffer commandBuffer)
{
    const uint32_t groups = groupCount(FFT_SIZE, OCEAN_GROUP_SIZE);

    // Binds cascade c's set and pushes its constants for the next dispatch.
    const auto bindCascade = [&](uint32_t c, const void* constants, uint32_t size) {
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_cascadeLayout,
                                0, 1, &m_cascades[c].set, 0, nullptr);
        vkCmdPushConstants(commandBuffer, m_cascadeLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, size, constants);
    };

    // 2. The starting waves, after a spectrum setting changed.
    if (m_spectrumDirty)
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_spectrumPipeline);
        for (uint32_t c = 0; c < SEA_CASCADE_COUNT; ++c)
        {
            const ocean::OceanParameters spectrum = PackCascade(c);   // for now: Chapter 29's pass
            bindCascade(c, &spectrum, sizeof(spectrum));
            vkCmdDispatch(commandBuffer, groups, groups, 1);
        }
        computeToComputeBarrier(commandBuffer);
        m_spectrumDirty = false;
    }

    // 3. This moment's waves: Chapter 29's animate pass, once per cascade.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_animatePipeline);
    for (uint32_t c = 0; c < SEA_CASCADE_COUNT; ++c)
    {
        const ocean::OceanParameters parameters = PackCascade(c);
        bindCascade(c, &parameters, sizeof(parameters));
        vkCmdDispatch(commandBuffer, groups, groups, 1);
    }
    computeToComputeBarrier(commandBuffer);

    // 4. Chapter 29's FFT, for every cascade.
    RecordFft(commandBuffer);

    // 5. Chapter 29's maps, once per cascade.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_assemblePipeline);
    for (uint32_t c = 0; c < SEA_CASCADE_COUNT; ++c)
    {
        const ocean::OceanParameters parameters = PackCascade(c);
        bindCascade(c, &parameters, sizeof(parameters));
        vkCmdDispatch(commandBuffer, groups, groups, 1);
    }
    computeToComputeBarrier(commandBuffer);

    // 7. Chapter 29's preview, of the cascade the panel picked.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_previewPipeline);
    const uint32_t               shown   = static_cast<uint32_t>(m_settings.previewCascade);
    const ocean::OceanParameters preview = PackCascade(shown);
    bindCascade(shown, &preview, sizeof(preview));
    vkCmdDispatch(commandBuffer, groups, groups, 1);
}
```

(There is no step 6. Section 8 puts one in.)

</details>

What is left of `Record` is short: the ways back at the beginning, the call, the hand-overs,
and the sea. The four transitions of the two maps get a loop over the cascades. The line
"for now" goes.

<details>
<summary><code>Record</code></summary>

```cpp
InitializationResult SeaDemo::Record(const RecordContext& frame)
{
    // Refuse a setting that would draw too much, before anything is packed or recorded.
    if (m_settings.tileRadius < 0 || m_settings.tileRadius > 4)
    {
        return InitializationResult::failure("Ocean tile radius must be in [0,4].");
    }

    const VkCommandBuffer commandBuffer = frame.commandBuffer;

    // 1. Return trips, as in Chapter 29, for every cascade.
    computeToComputeBarrier(commandBuffer);
    for (const Cascade& cascade : m_cascades)
    {
        transitionImage(commandBuffer, cascade.displacement.image,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
        transitionImage(commandBuffer, cascade.normals.image,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    }
    transitionImage(commandBuffer, m_preview.image,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // 2-7. Every cascade's waves and maps, and the preview.
    RecordWaves(commandBuffer);

    // 8. Hand-overs, as in Chapter 29, for every cascade.
    for (const Cascade& cascade : m_cascades)
    {
        transitionImage(commandBuffer, cascade.displacement.image,
                        VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        transitionImage(commandBuffer, cascade.normals.image,
                        VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }
    transitionImage(commandBuffer, m_preview.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);

    // 10. The sea, then the scene target goes back to the engine.
    if (auto result = RecordSurface(commandBuffer, frame, PackCascade(0)); !result) { return result; }   // for now
    handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

</details>

### Checkpoint 5: three oceans, and two faults

Build and start. Go through the three cascades in the preview, first with "Height" and then
with "Spectrum |h0|". The small ones are dark, for their waves are low. Turn **Brightness**
up to 10 for cascade 1, and to 100 for cascade 2.

They all move. But two things are wrong with these three seas, and you can see both. **Find
them.** Look at the *longest* waves in "Height". And in "Spectrum", compare the light and
dark dots around the middle.

<details>
<summary>What is wrong</summary>

- In cascades 1 and 2 one or two huge waves go from edge to edge. These are the wallpaper of
  checkpoint 2. They belong to cascade 0. Your `Band` knows it, but nobody asks it yet.
- The dots are the same in all three. Where cascade 0 has a very bright texel, the others
  have one, too. All three throw the same dice, for a texel's random numbers come from its
  place and the seed, and both are the same.

</details>

### The starting waves, one band at a time

Chapter 29's spectrum pass fills every texel, and it cannot know which cascade it works for.
So this one shader the sea has to have for itself.

**Work it out:**

1. A texel stands for a small square of wave vectors, Δ*k* wide, with Δ*k* = 2π / *L*
   (Chapter 29, section 7). How many times larger is that square for the 37 m patch than for
   the 250 m one? What would happen to the small waves, if the shader took cascade 0's Δ*k*
   for all?
2. A texel's dice begin with `seedRandom(texel.y * N + texel.x, seed)`. There is one seed in
   the panel. How do three cascades get different dice out of it?

<details>
<summary>Check your answers</summary>

1. (250 / 37)² = 46 times. A texel of cascade 1 stands for 46 times as many different waves.
   With the wrong Δ*k* the waves of cascade 1 would be √46, nearly 7 times too low.
2. Count on: cascade 0 has the numbers 0 to *N*² − 1, cascade 1 the next *N*², and so on.
   That is `cascade * N * N` more, and no number comes twice.

</details>

`SeaTypes.h` gets the struct for it, before the last `#endif`:

```c
#ifdef __cplusplus
    namespace pf::demos::sea {
    using shared::vec4;
    using shared::uint;
#endif

/* The spectrum pass's push constants, one cascade at a time. Sections 5 to 7 add to them. */
struct SeaSpectrumParameters
{
    vec4  wind;               /* xy: unit direction the wind blows toward, in x and z; z: speed, m/s */
    vec4  band;               /* x, y: the lowest and highest |k| this cascade holds, rad/m; z: patch size, m; w: suppression, m */
    float phillipsAmplitude;  /* Chapter 29's A */
    uint  seed;               /* which random sea */
    uint  cascade;            /* which cascade: each draws its own random numbers */
};

#ifdef __cplusplus
    }
#endif
```

`Shaders/Sea/SeaSpectrum.comp.glsl` begins like this. The two paths with `..` lead to
Chapter 29's folder. An `#include` with quotes is looked for beside the file that has it:

```glsl
// Shaders/Sea/SeaSpectrum.comp.glsl - one cascade's starting waves, h0(k): Chapter 29's
// random amplitudes, sized by Phillips or by JONSWAP with a swell, for the waves in this
// cascade's band only (sections 3-7). Runs when a spectrum setting changes.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "SeaTypes.h"
#include "../Ocean/OceanTypes.h"   // OCEAN_GROUP_SIZE. The path is relative to this file.
#include "../Ocean/Ocean.glsl"     // PI, GRAVITY, waveVector
#include "Random.glsl"

layout(local_size_x = OCEAN_GROUP_SIZE, local_size_y = OCEAN_GROUP_SIZE) in;

layout(set = 0, binding = 0, rg32f) uniform writeonly image2D h0;

layout(push_constant) uniform PushConstants
{
    SeaSpectrumParameters spectrum;
};
```

Below it goes `gaussianPair`, copied from `OceanSpectrum.comp.glsl` without a change. Then
the Phillips spectrum. It is the same recipe, but it only gives the strength *per* square of
wave vectors now. Δ*k*² and the suppression are `main`'s, because in section 5 there will be
a second recipe:

```glsl
// Chapter 29 section 7's Phillips spectrum: energy per unit of wave-vector area, m^4.
// The caller has already kept k = 0 out.
float phillips(vec2 k, float kLength)
{
    float windSpeed   = spectrum.wind.z;
    float largestWave = windSpeed * windSpeed / GRAVITY;   // L = V^2 / g
    float k2          = kLength * kLength;
    float alignment   = dot(k / kLength, spectrum.wind.xy);

    float density = spectrum.phillipsAmplitude
                  * exp(-1.0 / (k2 * largestWave * largestWave)) / (k2 * k2)   // the shape
                  * alignment * alignment;                                     // along the wind
    if (alignment < 0.0) { density *= 0.05; }   // little runs against the wind
    return density;
}
```

**Write `main`.** It begins as in Chapter 29. The patch size is `spectrum.band.z`. A texel
gets a number only if it is a wave (|*k*| > 1e-6), if it is not in row 0 or column 0, and if
its wave number is in the band. The strength is `phillips(k, kLength)`, times exp(−|*k*|² ·
`band.w`²) for the suppression, times this cascade's Δ*k*². From there it goes on as in
Chapter 29: the dice, times the root of half the strength.

<details>
<summary><code>main</code></summary>

```glsl
void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    int   n     = imageSize(h0).x;
    if (texel.x >= n || texel.y >= n) { return; }

    vec2  k       = waveVector(texel, n, spectrum.band.z);
    float kLength = length(k);

    // Section 3: only the waves in this cascade's band. Chapter 29's empty row and
    // column, and k = 0, which is no wave, stay empty too.
    bool inBand = kLength > 1e-6 && kLength >= spectrum.band.x && kLength < spectrum.band.y;
    vec2 value  = vec2(0.0);
    if (inBand && texel.x != 0 && texel.y != 0)
    {
        float density = phillips(k, kLength)
                      * exp(-kLength * kLength * spectrum.band.w * spectrum.band.w);   // no tiny ripples

        // One texel stands for dk^2 of wave-vector area, and this cascade's dk is its own.
        float dk = 2.0 * PI / spectrum.band.z;

        // Each cascade draws its own random numbers: the same seed must not give
        // three cascades the same waves.
        uint state = seedRandom(uint(texel.y * n + texel.x) + spectrum.cascade * uint(n * n), spectrum.seed);
        value      = gaussianPair(state) * sqrt(density * dk * dk / 2.0);
    }
    imageStore(h0, texel, vec4(value, 0.0, 0.0));
}
```

</details>

In C++, `PackSpectrum` fills the struct for one cascade, and here somebody asks your `Band` at last:

```cpp
    SeaSpectrumParameters  PackSpectrum(uint32_t cascade) const;       // SeaDemo.h, private
```

```cpp
SeaSpectrumParameters SeaDemo::PackSpectrum(uint32_t cascade) const
{
    const SeaSettings& s = m_settings;
    return SeaSpectrumParameters{
        .wind              = glm::vec4(azimuthDirection(s.windAzimuth), s.windSpeed, 0.0f),
        .band              = glm::vec4(Band(cascade), s.patchSizes[cascade], s.suppression),
        .phillipsAmplitude = s.phillipsAmplitude,
        .seed              = static_cast<uint32_t>(s.seed),
        .cascade           = cascade,
    };
}
```

In `RecordWaves`, step 2, this takes the place of the line "for now":

```cpp
            const SeaSpectrumParameters spectrum = PackSpectrum(c);
```

And the table of the pipelines gets its five rows. Four of them are Chapter 29's:

```cpp
    // Four of these five are Chapter 29's shaders, loaded as they are; section 8 adds a sixth.
    const struct
    {
        VkPipeline*      pipeline;
        const char*      shader;
        VkPipelineLayout layout;
    } passes[] = {
        { &m_fftPipeline,      "Ocean/FftStage.comp.spv",      m_fftLayout },       // Chapter 29 section 5
        { &m_spectrumPipeline, "Sea/SeaSpectrum.comp.spv",     m_cascadeLayout },   // section 3
        { &m_animatePipeline,  "Ocean/OceanAnimate.comp.spv",  m_cascadeLayout },   // Chapter 29 section 8
        { &m_assemblePipeline, "Ocean/OceanAssemble.comp.spv", m_cascadeLayout },   // Chapter 29 section 9
        { &m_previewPipeline,  "Ocean/OceanPreview.comp.spv",  m_cascadeLayout },   // Chapter 29 section 6
    };
```

One pipeline layout serves them all, though they push different structs. Push constants are
only bytes. Each shader reads its own struct from the beginning, so it is enough that the
range is as large as the largest of them.

`PackCascade` now fills in four things that nobody reads any more: `.wind`, `.amplitude`,
`.suppression` and `.seed`. Take them out. Take out the window "Bands", too.

<a id="sea-bands-checkpoint"></a>

### Checkpoint 6: the bands, as a picture

Run `GenerateProjects.bat`, build, and start with `--demo Sea`. **Predict** first, for
"Spectrum |h0|" (with a **Brightness** of 10 and 100 for the small ones, as before), from
the wave numbers of your bands and from Δ*k*: what does each cascade show, and how many
texels is it from the middle to its edge?

<details>
<summary>What you see</summary>

- **Cascade 0** is a round disc. Its edge is 1.02 / 0.025 = 40 texels from the middle. The
  dark line across the wind is still there.
- **Cascade 1** is a ring. The hole in the middle has a radius of 6 texels, for Δ*k* is the
  first wave of a patch, and this one begins with the sixth. The ring ends at 5.39 / 0.17 =
  32 texels.
- **Cascade 2** is a ring with a hole of 6 texels, too, but without an outer edge. It fades out.

And no two of them have the same dots.

</details>

- **Solo** on cascade 1, and its hole fills up. Alone it holds every wave that it can.
- "Height": the huge waves are gone from cascades 1 and 2. You see their own waves now, six
  or more across the picture.

If a ring has no hole, look at `Band`, and at the test in `main`. The water itself has not
changed much. It is still cascade 0 alone. It is a little smoother than before, for the
waves below 6.17 m are no longer in it.

## 4. Adding the cascades up

### The vertex shader: displacements add

Three maps say how far a point of the flat sea moves, and the point moves by all three: the
displacements **add**. Each map has to be read at its own scale. The sampler repeats it, as
in Chapter 29.

**Work it out:** a point lies at x = 100 m. At which texture coordinate does it read the
maps of the three cascades? And after the sampler has wrapped it round?

<details>
<summary>Check your answer</summary>

100 / 250 = 0.40, 100 / 37 = 2.70, and 100 / 7 = 14.29. Wrapped round that is 0.40, 0.70 and
0.29. So the small patch lies 14 times between the point and x = 0, and the point is in its
fifteenth copy.

</details>

The sheet of triangles stays as it was, 128 squares on a side. A tile of it was one patch
wide, because there was one patch. Now it is only a piece of sheet, and it is as wide as the
largest patch, 250 m.

This is `Shaders/Sea/SeaSurface.vert.glsl`. `sea.weights` is the panel's **Solo**, 1 for a
cascade that is drawn and 0 for one that is not:

```glsl
// Shaders/Sea/SeaSurface.vert.glsl - Chapter 29's grid, moved by every cascade at once (section 4).
#version 450
#extension GL_GOOGLE_include_directive : require
#include "FrameBlock.glsl"             // set 0: frame.viewProjection, frame.cameraPosition
#include "SeaTypes.h"
#include "../Ocean/OceanTypes.h"       // OCEAN_GRID_CELLS

// One binding per cascade, not an array of three: synchronization validation does not follow
// a shader's reads through an array of descriptors, and the barriers on these maps are worth checking.
layout(set = 1, binding = 0) uniform sampler2D displacementMap0;
layout(set = 1, binding = 1) uniform sampler2D displacementMap1;
layout(set = 1, binding = 2) uniform sampler2D displacementMap2;

layout(push_constant) uniform PushConstants
{
    SeaParameters sea;
};

layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec2 gridPosition;   // where on the flat sea this point started, metres

// One cascade's displacement at a point of the flat sea. Texel t of its maps
// belongs to the point t * L / N, and the sampler repeats them (Chapter 29 section 10).
vec3 cascadeDisplacement(sampler2D map, vec2 position, float patchSize)
{
    vec2 uv = position / patchSize + 0.5 / vec2(textureSize(map, 0));
    return textureLod(map, uv, 0.0).xyz;
}

void main()
{
    // Chapter 29's grid: which quad, and which of its six corners.
    const uvec2 corners[6] = uvec2[](uvec2(0, 0), uvec2(0, 1), uvec2(1, 1),
                                     uvec2(0, 0), uvec2(1, 1), uvec2(1, 0));
    uint  quad   = uint(gl_VertexIndex) / 6u;
    uvec2 corner = uvec2(quad % OCEAN_GRID_CELLS, quad / OCEAN_GRID_CELLS) + corners[gl_VertexIndex % 6];

    // The tiles are the largest cascade's patch. Each smaller cascade repeats inside
    // them on its own, because its sampler repeats.
    float tileSize    = sea.patchSizes.x;
    int   tiles       = int(sea.tiles);
    ivec2 tile        = ivec2(gl_InstanceIndex % tiles, gl_InstanceIndex / tiles) - tiles / 2;
    vec2  cameraPatch = floor(frame.cameraPosition.xz / tileSize);
    gridPosition      = (cameraPatch + vec2(tile)) * tileSize + vec2(corner) / float(OCEAN_GRID_CELLS) * tileSize;

    // Every cascade moves the point by its own map, read at its own scale; the sum is the sea.
    vec3 displacement = sea.weights.x * cascadeDisplacement(displacementMap0, gridPosition, sea.patchSizes.x)
                      + sea.weights.y * cascadeDisplacement(displacementMap1, gridPosition, sea.patchSizes.y)
                      + sea.weights.z * cascadeDisplacement(displacementMap2, gridPosition, sea.patchSizes.z);

    worldPosition = vec3(gridPosition.x, 0.0, gridPosition.y) + displacement;
    gl_Position   = frame.viewProjection * vec4(worldPosition, 1.0);
}
```

Why three bindings, and not `sampler2D displacementMaps[3]`, one binding with an array? An
array would be shorter, and most engines have one. But synchronization validation does not
follow a shader into an array of textures. If a barrier for one of these maps were wrong, it
would stay silent. With three bindings it speaks, and these barriers are worth it.

### The fragment shader, for now

It is Chapter 29's water, with two differences. The sun has a strength in the units of
Chapter 11 now, π · (0.90, 0.85, 0.80), because in section 10 it will stand beside a real
sky. And the foam is missing. It comes back in section 8. **For now** it takes the normal
from the largest cascade alone:

```glsl
// Shaders/Sea/SeaSurface.frag.glsl - water lit from every cascade's slopes and foam, reflecting
// the sky (sections 4, 8, and 10). Linear values.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "FrameBlock.glsl"
#include "SeaTypes.h"

// One binding per cascade, as in the vertex shader.
layout(set = 1, binding = 3) uniform sampler2D normalMap0;
layout(set = 1, binding = 4) uniform sampler2D normalMap1;
layout(set = 1, binding = 5) uniform sampler2D normalMap2;

layout(push_constant) uniform PushConstants
{
    SeaParameters sea;
};

layout(location = 0) in vec3 worldPosition;
layout(location = 1) in vec2 gridPosition;

layout(location = 0) out vec4 outColor;

// Where a point of the flat sea reads a cascade's maps (as the vertex shader does).
vec2 cascadeUv(sampler2D map, vec2 position, float patchSize)
{
    return position / patchSize + 0.5 / vec2(textureSize(map, 0));
}

// Chapter 29's sky: the horizon color, darker and bluer toward the top.
vec3 skyGradient(vec3 direction)
{
    float up = clamp(direction.y, 0.0, 1.0);
    return sea.skyColor.rgb * mix(vec3(1.0), vec3(0.45, 0.6, 0.85), up);
}

const float PI          = 3.14159265358979;
const float GLINT_POWER = 800.0;   // how tight the sun's glint is: Chapter 29's

void main()
{
    // For now: the normal of the largest cascade alone.
    vec3 normal = normalize(texture(normalMap0, cascadeUv(normalMap0, gridPosition, sea.patchSizes.x)).xyz);

    vec3 toEye = normalize(frame.cameraPosition.xyz - worldPosition);
    vec3 toSun = -sea.sunDirection.xyz;
    vec3 sun   = sea.sunIrradiance.rgb;

    // 1. Reflection, with Schlick's Fresnel (Chapter 29 section 10): the sky, and the sun's glint.
    vec3  reflected = reflect(-toEye, normal);
    float facing    = clamp(dot(normal, toEye), 0.0, 1.0);
    float fresnel   = 0.02 + 0.98 * pow(1.0 - facing, 5.0);
    float lobe      = pow(max(dot(reflected, toSun), 0.0), GLINT_POWER);   // for now: Chapter 29's glint
    vec3  mirror    = skyGradient(reflected) + sun * lobe;

    // 2. The water's own color: the light that went in and came back out, in the sun's units. At
    //    the default sun, E / pi is (0.90, 0.85, 0.80), so this is Chapter 29's.
    float lit   = max(dot(normal, toSun), 0.0);
    vec3  body  = sea.waterColor.rgb * sun / PI * (0.4 + 0.6 * lit);
    vec3  color = mix(body, mirror, fresnel);

    // 3. Haze: far water fades into the horizon's color.
    float range = length(frame.cameraPosition.xyz - worldPosition);
    color = mix(color, sea.skyColor.rgb, 1.0 - exp(-range / sea.hazeDistance));

    outColor = vec4(color, 1.0);
}
```

Both shaders read a new struct. In `SeaTypes.h`, below the other one:

```c
/* The surface's push constants. Section 8 adds the foam's. */
struct SeaParameters
{
    vec4  patchSizes;         /* xyz: each cascade's patch side, metres; w unused */
    vec4  weights;            /* xyz: 1 where a cascade is drawn, 0 where it is not (the panel's "Solo"); w unused */
    vec4  sunDirection;       /* xyz: unit direction sunlight travels; w unused */
    vec4  sunIrradiance;      /* rgb: the sun's irradiance, in the scene's units (Chapter 16); w unused */
    vec4  waterColor;         /* rgb linear: the fraction of light the water sends back up; a unused */
    vec4  skyColor;           /* rgb linear: Chapter 29's horizon, when the engine's sky is off; a unused */
    float hazeDistance;       /* metres */
    uint  tiles;              /* patches drawn along each side, an odd number */
};
```

### The C++ side

**The set.** Set 1 has six maps now in place of two, all through the one sampler. In
`CreateSurface` this takes the place of everything between the sampler and set 0, and of the
line "for now":

```cpp
    // Set 1: one binding per cascade and map. Displacement at 0-2 for the vertex shader.
    // Everything from 3 on is for the fragment shader, the normals first.
    std::array<VkDescriptorSetLayoutBinding, 2 * SEA_CASCADE_COUNT> bindings{};
    for (uint32_t i = 0; i < bindings.size(); ++i)
    {
        bindings[i] = VkDescriptorSetLayoutBinding{
            .binding         = i,
            .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .descriptorCount = 1,
            // The cast: ?: has the enum's type, which MSVC makes int, and braces refuse to
            // narrow an int that is not a constant (C2397).
            .stageFlags      = static_cast<VkShaderStageFlags>(i < SEA_CASCADE_COUNT ? VK_SHADER_STAGE_VERTEX_BIT
                                                                                     : VK_SHADER_STAGE_FRAGMENT_BIT),
        };
    }
    if (!createDescriptorSets(m_context.vulkan, bindings, m_surfaceSetLayout, m_surfacePool, { &m_surfaceSet, 1 }))
    {
        return InitializationResult::failure("Creating the sea surface's descriptor set failed.");
    }

    // Each map in the layout Record moves it to before the surface draws.
    const VkImageLayout readOnly = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    std::array<VkDescriptorImageInfo, bindings.size()> infos{};
    for (uint32_t c = 0; c < SEA_CASCADE_COUNT; ++c)
    {
        infos[c]                         = { m_sampler, m_cascades[c].displacement.view, readOnly };
        infos[SEA_CASCADE_COUNT + c]     = { m_sampler, m_cascades[c].normals.view,      readOnly };
    }

    std::array<VkWriteDescriptorSet, bindings.size()> writes{};
    for (uint32_t i = 0; i < writes.size(); ++i)
    {
        writes[i] = VkWriteDescriptorSet{
            .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet          = m_surfaceSet,
            .dstBinding      = i,
            .descriptorCount = 1,
            .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .pImageInfo      = &infos[i],
        };
    }
    vkUpdateDescriptorSets(m_context.vulkan.device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
```

Below that, both shaders have new names (`Sea/SeaSurface.vert.spv`,
`Sea/SeaSurface.frag.spv`), and the push constants are `sizeof(SeaParameters)`. (Two
comments still say `ocean::OceanParameters`, one here and one in `CreateComputePipelines`.
The surface reads `SeaParameters` now, and every pass pushes its own struct.)

**The camera's set.** So far set 0 comes from `FrameBindings`, which has the camera and
nothing else. Chapter 31 puts a rock into this sea, and that needs lights, shadows and
materials, all that `SceneRenderer` keeps in its set 0 (Chapter 11). The water does not need
it, but one demo should have one set 0. So replace once more, in both files:

```text
m_frameBindings     ->   m_sceneRenderer
FrameBindings       ->   SceneRenderer
```

Only `Initialize` wants more than before. In `Setup`:

```cpp
    if (auto result = m_sceneRenderer.Initialize(m_context.vulkan, m_context.pipelineCache, m_context.formats);
        !result)
    {
        return result;
    }
```

**The numbers.** In the settings `sunIntensity` goes, and this comes in its place. The
slider for it goes below "Sun azimuth":

```cpp
    float sunStrength   = 1.0f;             // times Chapter 11's sun, pi (0.90, 0.85, 0.80)
```

```cpp
            debug_panels::sliderFloat("Sun strength", &settings.sunStrength, 0.0f, 4.0f);
```

`PackSurface` fills the struct. The sun has a function of its own above it, because section
9 asks for it, too:

```cpp
    SeaParameters          PackSurface() const;                        // SeaDemo.h, private
```

```cpp
// Sections 4 and 10. The sun's irradiance, in the units the sky and the lit demos use: Chapter 11's
// sun, pi (0.90, 0.85, 0.80), so that a white surface facing it reflects (0.90, 0.85, 0.80).
static glm::vec3 sunIrradiance(const SeaSettings& settings)
{
    return settings.sunStrength * PI * glm::vec3(0.90f, 0.85f, 0.80f);
}
```

```cpp
SeaParameters SeaDemo::PackSurface() const
{
    const uint32_t tileRadius = static_cast<uint32_t>(std::clamp(m_settings.tileRadius, 1, 4));
    const auto& sizes = m_settings.patchSizes;
    glm::vec4 weights(1.0f, 1.0f, 1.0f, 0.0f);
    if (m_settings.solo >= 0 && m_settings.solo < static_cast<int>(SEA_CASCADE_COUNT))
    {
        weights = glm::vec4(0.0f);
        weights[m_settings.solo] = 1.0f;
    }
    return SeaParameters{
        .patchSizes    = glm::vec4(sizes[0], sizes[1], sizes[2], 0.0f),
        .weights       = weights,
        .sunDirection  = glm::vec4(sunTravelDirection(m_settings.sunElevation, m_settings.sunAzimuth), 0.0f),
        .sunIrradiance = glm::vec4(sunIrradiance(m_settings), 0.0f),
        .waterColor    = glm::vec4(scene::srgbToLinear(m_settings.waterColor), 0.0f),
        .skyColor      = glm::vec4(scene::srgbToLinear(m_settings.skyColor), 0.0f),
        .hazeDistance  = m_settings.hazeDistance,
        .tiles         = 2u * tileRadius + 1u,
    };
}
```

`RecordSurface` takes a `const SeaParameters&` now, here and in `SeaDemo.h`, and `Record`
calls it with `PackSurface()`. In `PackCascade` five more lines have lost their reader:
`.sun`, `.waterColor`, `.skyColor`, `.hazeDistance` and `.tiles`, and with them
`tileRadius`. Take them out.

### Checkpoint 7: three seas in one

Run `GenerateProjects.bat`, build, and start with `--demo Sea`. **Predict:** three cascades
move the water now. What will you see of the two small ones?

<details>
<summary>What you see</summary>

Hardly anything. The sea looks as before, and near the water it is still as smooth as oil.

</details>

**Work out why.** The waves of a cascade with a spectrum like this one are about as steep in
every cascade. In cascade 0 most of the strength is in waves about 80 m long, and the
heights spread by 84 cm. In cascade 1 the waves are about 4 m long, and in cascade 2 about
80 cm. How high would you guess that they are?

<details>
<summary>Check your answer</summary>

Equally steep means that the height shrinks as the length does. A wave that is 20 times
shorter is about 20 times lower: some 4 cm, and in cascade 2 a hundredth of 84 cm, less than
one. The real numbers are 5.6 cm and 1.1 cm. A sheet with a point every two metres shows
nothing of that.

But *equally steep* also means that they tilt the water as much as the large ones do. And
you see water by what it mirrors, so by its tilt. That is what is still missing.

</details>

(The sun's path has become dull. It was brighter in Chapter 29. Section 10 comes back to that.)

### The fragment shader: one normal for three seas

Each cascade has a normal map of its own. What is the normal of a sea that is the sum of three?

**Work it out** on paper, for one direction. One wave rises by 0.1 m for each metre, another
by 0.05 at the same place.

1. How steep is the sum?
2. The normals are (−0.1, 1) and (−0.05, 1), each divided by its length. Add the two and
   make the length 1 again. Which slope does that normal belong to?

<details>
<summary>Check your answers</summary>

1. The heights add, and so do their changes: 0.15 for each metre.
2. About (−0.15, 2), and that is a slope of 0.075. The sum of two normals is the *average*
   of two tilts and not their sum. With three cascades the water would be three times too
   flat.

</details>

<a id="ch30-slopes-add"></a>

### Attempt CH30-slopes-add: one normal out of three maps

Take the line that makes `normal` out of `main`, with its comment. (`lobe` is "for now" as
well, but it stays until section 10.) Then write

```glsl
vec2 cascadeSlope(sampler2D map, vec2 position, float patchSize);   // yours: dh/dx and dh/dz
```

and then the normal of the sum. A cascade that is not drawn must not tilt the water either:
`sea.weights`.

- A map holds `normalize(vec3(-slopeX, 1.0, -slopeZ))` (Chapter 29, section 9). How do you
  get the two slopes out of that again?
- `cascadeUv` says where a point reads a map.

**Acceptance:** Checkpoint 8.

**Transfer:** between two texels the sampler mixes. Take two neighbours, one flat and one
with a slope of 2, and the point in the middle between them. The sampler mixes the
*normals*, and your function gets the slope out of the mixture. What comes out? And what
would be right?

<details>
<summary>Hint 1: what <code>normalize</code> does</summary>

It divides all three numbers by the same length. The *ratios* between them stay.

</details>

<details>
<summary>Hint 2: out of the ratio</summary>

The middle number was 1 before. So divide by it, and the length is gone.

</details>

<details>
<summary>Hint 3: and back</summary>

Add the three pairs of slopes, each times its weight. Then
`normalize(vec3(-slope.x, 1.0, -slope.y))`.

</details>

<details>
<summary>Worked solution: <code>cascadeSlope</code>, and the sum</summary>

Below `cascadeUv`:

```glsl
// A cascade's slopes, dh/dx and dh/dz. Its normal map holds normalize(-dh/dx, 1, -dh/dz)
// (Chapter 29 section 9), so dividing by y gives the slopes back.
vec2 cascadeSlope(sampler2D map, vec2 position, float patchSize)
{
    vec3 normal = texture(map, cascadeUv(map, position, patchSize)).xyz;
    return -normal.xz / normal.y;
}
```

At the beginning of `main`:

```glsl
    vec3 weights = sea.weights.xyz;   // the panel's "Solo"

    // Slopes add, where normals do not: the sea's slope is the sum of the cascades'.
    vec2 slope = weights.x * cascadeSlope(normalMap0, gridPosition, sea.patchSizes.x)
               + weights.y * cascadeSlope(normalMap1, gridPosition, sea.patchSizes.y)
               + weights.z * cascadeSlope(normalMap2, gridPosition, sea.patchSizes.z);
    vec3 normal = normalize(vec3(-slope.x, 1.0, -slope.y));
```

**The transfer.** The normals are (0, 1) and (−2, 1) / √5 = (−0.894, 0.447). Halfway between
them lies (−0.447, 0.724), and that gives a slope of 0.62. Right would be 1. So steep places
come out a little too flat between texels. The slopes of this sea are around 0.1, and there
the difference is 1 % at most. A map of slopes would have no such fault, but Chapter 29's
shaders make this one, and they are used as they are.

(There is another difference, the same as in Chapter 29: these slopes belong to the sea
*before* its points move sideways. [The end of Chapter 29's second page](FFTOceanMaps.md#ocean-parametric-normal) has the exact
normal. With cascades you would have to add up five numbers of each cascade before you make
one normal of them.)

</details>

### Checkpoint 8: ripples

Build and start. The change is the largest in this chapter.

- Sink to 2 m above the water. There are ripples on the small waves, and small waves on the
  large ones. Nothing is smooth any more.
- **Solo** gives you a single patch with all the waves that it can hold, as at checkpoint 2.
  Cascade 0 alone is as smooth as oil from here.
- Rise to 60 m and look down at a slant. With Solo on cascade 1 there are rows of the same
  crests, every 37 m. With Solo off no two places are alike.

<a id="sea-timing-intervals"></a>

### What three cascades cost

Chapter 24's `GpuTimestamps` can say it. Five marks in a frame make four times:

| From | To | What lies between them |
| --- | --- | --- |
| 0 | 1 | The ways back, a new spectrum if there is one, and this moment's waves: "waves" |
| 1 | 2 | The FFT of all three cascades |
| 2 | 3 | The maps, the preview, and the hand-overs: "maps" |
| 3 | 4 | The scene pass with the sea: "surface" |

In `SeaDemo.h`, above the class and in it (include `GpuTimestamps.h`):

```cpp
// GPU milliseconds per stage of the frame (section 4).
struct SeaTimings
{
    double waves    = 0.0;   // the spectra, if rebuilt, and animate
    double fft      = 0.0;
    double maps     = 0.0;   // assemble, foam, the preview, and the hand-overs
    double surface  = 0.0;
};
```

```cpp
    // Section 4: what each stage costs.
    vulkan_graphics::GpuTimestamps m_timestamps;
    SeaTimings                     m_timings;
```

In `Setup`, after `CreateSurface`, and in `Teardown`, after ImGui has got its set back:

```cpp
    if (auto result = m_timestamps.Initialize(m_context.vulkan, 5); !result) { return result; }   // section 4
```

```cpp
    m_timestamps.Shutdown();
```

**Put the marks in.** `Record` first reads what this slot measured last time, and then
begins anew. That goes before step 1:

```cpp
    // Section 4: what this slot measured last time, then this frame's first timestamp.
    if (m_timestamps.Read(frame.frameIndex))
    {
        m_timings = SeaTimings{
            .waves   = m_timestamps.Milliseconds(0, 1),
            .fft     = m_timestamps.Milliseconds(1, 2),
            .maps    = m_timestamps.Milliseconds(2, 3),
            .surface = m_timestamps.Milliseconds(3, 4),
        };
    }
    m_timestamps.Reset(commandBuffer, frame.frameIndex);
    m_timestamps.Write(commandBuffer, frame.frameIndex, 0);
```

Mark 3 stands before step 10, and mark 4 after it. Marks 1 and 2 stand in `RecordWaves`,
after step 3 and after step 4. So `RecordWaves` has to know the slot, too: it gets a second
parameter, `uint32_t frameIndex`. Every mark has to be set in every frame, also when no new
spectrum is made. One that is missing makes the whole reading fail.

The panel gets the times, and says whether there are any (some graphics cards cannot
measure). Its first line, the call in `Update`, and a last group in the panel:

```cpp
static bool drawSeaPanel(SeaSettings& settings, const SeaTimings& timings, bool timed)
```

```cpp
    m_spectrumDirty |= drawSeaPanel(m_settings, m_timings, m_timestamps.Available());
```

```cpp
        if (timed)
        {
            ImGui::SeparatorText("GPU milliseconds (section 4)");
            ImGui::Text("waves %.2f  FFT %.2f", timings.waves, timings.fft);
            ImGui::Text("maps %.2f  surface %.2f", timings.maps, timings.surface);
        }
```

<a id="sea-cascades-checkpoint"></a>

### Checkpoint 9: four numbers

Build and start. **Predict** first:

1. Which of the four times is the largest? Count the dispatches between the marks.
2. Does **Solo** make the sea cheaper?

<details>
<summary>Check your answers</summary>

1. The FFT has 48 dispatches, and all the others together have at most ten. So it is a good
   guess that it takes longest. What it really is, only your graphics card can say, for a
   pass over the screen in front of you may cost more than 48 small ones. The times are also
   not quite clean. Two passes may overlap, and then a mark in the middle belongs to both.
2. No. All three cascades are worked out as before. Solo only sets two weights to 0 in the end.

</details>

You have a sea now that is right from close by and from above. But its waves are only as
high as somebody liked them, for the number *A* of the Phillips spectrum was found by eye.
The next page replaces it with a measured one.

---

Next in this chapter: [Parts 2 and 3 — A measured sea, and foam that lingers](RougherSeaMeasured.md).
