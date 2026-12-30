# 29 — The FFT Ocean, page 2: the ocean's maps

**Chapter 29's pages:** [1. Part 1 — An FFT on the GPU](29-FFT-Ocean.md) · **2. Part 2 — The ocean's
maps** · [3. Part 3 — The surface](FFTOceanSurface.md).

Your FFT adds up whatever waves you give it. This page gives it a sea: which waves there
are, and how large (section 7), how they move (section 8), and what the water needs besides
its height (section 9). Everything it makes is an image. You look at each of them in the
panel, before there is any water.

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 9, in section 7 | How strong each wave is | The spectrum, as a picture |
| 10, end of section 7 | Chance | A sea, for the first time. It stands still |
| 11, in section 8 | How fast a wave turns | One wave that you know, and it runs |
| 12, in section 8 | What that wave lacked | The sea runs |
| 13, end of section 8 | Seven more fields, from the same waves | Two of them, in one image |
| 14, in section 9 | Two maps | Heights, and normals |
| [15, end of section 9](#ocean-maps-checkpoint) | One more number for each point | Foam |

What you need is in the [header of page 1](29-FFT-Ocean.md).

<a id="ocean-maps"></a>

# Part 2 — The ocean's maps (sections 7–9)

---

## 7. The starting waves

> **Jump:** nobody makes a sea wave by wave. What you write now is a recipe for *chance*.
> For every one of the 65,536 waves it says how strong this wave is **on average**, and then
> dice decide. The recipe is the character of the sea: how rough it is, where it runs, how
> long its waves are. The dice pick one sea out of all those that have this character.

### How strong is which wave?

Long waves carry most of a sea's strength, short ones little, and most of them run with the
wind. A simple formula with about the right shape is the **Phillips spectrum**. (Chapter 30
has one that was fitted to real seas.) For a wave with the wave vector **k** it gives

```text
P(k) = A · exp(−1 / (|k| Lw)²) / |k|⁴ · (k̂ · ŵ)²          Lw = V² / g
```

*V* is the speed of the wind, and *g* is 9.81 m/s². **k̂** and **ŵ** are the directions of
the wave and of the wind, both of length 1. Their dot product is the cosine of the angle
between them. `exp` is the button e^x of a calculator: far below 0 it gives nearly 0, and at
0 it gives 1. *A* makes the whole sea stronger or weaker. "Strong" is meant in *squares* of
heights: a wave that is four times as strong is twice as high.

**Work it out**, one factor after the other:

1. How long is *Lw* for a wind of 12 m/s, and for one of 20 m/s?
2. What does `exp(…)` come to for a wave that is much longer than *Lw*? And for a much shorter one?
3. A wave becomes half as long. What does `1 / |k|⁴` do to it?
4. What is `(k̂ · ŵ)²` for a wave that runs with the wind, for one that runs across it, and
   for one that runs against it?

<details>
<summary>Check your answers</summary>

1. 14.7 m, and 40.8 m. It is a measure for the longest waves that this wind can raise.
2. For the long wave |k| is small, so 1 / (|k| *Lw*)² is large, and `exp` of the negative is
   nearly 0. For the short one it is nearly 1. The wind cannot raise what is far too long
   for it.
3. |k| doubles, so the wave is sixteen times weaker.
4. 1, 0 and 1. The formula cannot tell *with* the wind from *against* it.

</details>

So very long waves are weak, and very short ones as well. In between is a peak, at a
wavelength of about 8.9 *Lw*. For 12 m/s that is 130 m:

![Wave energy against wavelength along the wind, relative to its peak: near zero at 1000 metres, rising to 1 at about 130 metres, then falling to near zero by 10 metres.](images/wave-energy-by-wavelength.svg)

Three repairs turn this into something that a picture can hold:

- **The shortest waves go.** A wave of two texels is noise. So the strength is also
  multiplied by `exp(−|k|² l²)`, with a length *l* of half a metre. A 10 m wave keeps nine
  tenths of its strength, one of 2.3 m a sixth.
- **Against the wind** only 5 % of the strength is left. That is still more than a fifth of
  the height.
- **Wave 0 gets nothing.** It is no wave at all.

**Work it out:** what does the formula come to for **k** = 0, if you let the shader compute
it? And what does the FFT make of that number?

<details>
<summary>Check your answer</summary>

`exp(−1/0)` is 0, and that divided by 0 is no number, NaN. Every value that comes out of the
FFT is a sum over *all* waves. So one NaN in the spectrum makes 65,536 NaNs. This is the
most common reason why an ocean stays black.

</details>

### From the formula to a texel

**Work it out:** the patch is *L* = 300 m wide, and texel (n, m) holds the wave that turns
*n* − *N*/2 times across it, and *m* − *N*/2 times down. What is **k** in radians per metre?
How long are the longest and the shortest wave from left to right?

<details>
<summary>Check your answer</summary>

One turn is 2π, and it takes 300 m: **k** = 2π (n − *N*/2, m − *N*/2) / *L*. The longest
wave turns once and is 300 m long, the shortest turns 128 times, and is 2.3 m long. (y in
the image is z on the water.)

</details>

**Write** that into `Ocean.glsl`. The constant `GRAVITY`, 9.81, goes there, too.

```glsl
vec2 waveVector(ivec2 texel, int n, float patchSize);   // k, in radians per metre
```

<details>
<summary><code>waveVector</code></summary>

```glsl
// Part 2, from section 7.
const float GRAVITY = 9.81;   // m/s^2

// The wave vector texel (n, m) stands for, in radians per metre: wave number
// (n - N/2, m - N/2) across a patch of patchSize metres.
vec2 waveVector(ivec2 texel, int n, float patchSize)
{
    return 2.0 * PI * vec2(texel - n / 2) / patchSize;
}
```

</details>

One factor is left. *P* is a density, like people per square kilometre. A texel stands for a
small square of wave vectors, Δk = 2π / *L* on each side. So the strength of one texel is
**P(k) · Δk²**.

<details>
<summary>What would happen without it?</summary>

Make the patch twice as wide, and the texels lie half as far apart. Where there was one
there are four. With the factor each of them has a quarter of the strength, and together
they are as strong as before: from 100 m to 2 km the height of the sea hardly changes.
Without it the sea would grow with the patch.

</details>

### All the numbers of the sea

The shaders of this page and the next one read many numbers from the panel: the wind, the
size of the patch, the time, colors. All of them fit into 128 bytes, and that is what every
device can take as push constants. So `OceanParameters` gets its last form now, in place of
the small one. Each section says which part of it is new:

```c
/* Everything else's push constants: every ocean compute pass and the surface's
   two shaders. Each reads the fields it needs. Exactly the 128 bytes Vulkan
   guarantees for push constants. */
struct OceanParameters
{
    vec4  wind;               /*   0  xy: unit direction the wind blows toward, in x and z; z: speed, m/s; w unused */
    vec4  sun;                /*  16  xyz: unit direction sunlight travels; w: its intensity */
    vec4  waterColor;         /*  32  rgb linear: the light the water sends back up; a unused */
    vec4  skyColor;           /*  48  rgb linear: the sky at the horizon; a unused */
    float amplitude;          /*  64  Phillips A, a plain number (section 7) */
    float patchSize;          /*  68  L: one patch's side, metres */
    float suppression;        /*  72  l, metres: waves shorter than this fade out */
    float choppiness;         /*  76  lambda: how far the surface moves sideways */
    float time;               /*  80  seconds: scaled, and wrapped at loopPeriod */
    float loopPeriod;         /*  84  seconds; 0 = never repeats */
    float foamThreshold;      /*  88  a Jacobian below this is foam */
    float hazeDistance;       /*  92  metres: how far you see before the sky's color takes over */
    float previewGain;        /*  96  brightness of the panel's preview */
    uint  seed;               /* 100  which random ocean */
    uint  view;               /* 104  OCEAN_VIEW_* */
    uint  flags;              /* 108  OCEAN_FLAG_* */
    int   testWaveX;          /* 112  section 6's test wave: waves across the patch in x */
    int   testWaveZ;          /* 116  ...and in z */
    uint  tiles;              /* 120  patches drawn along each side, an odd number */
    uint  padding0;           /* 124 */
};
```

The four `vec4` stand first. Then C++ and GLSL agree about every place, and nobody has to
think about gaps. Three more asserts watch over that. They stand below the first one, inside
the last `#ifdef __cplusplus`:

```c
    static_assert(sizeof(OceanParameters) == 128, "OceanParameters layout drifted.");
    static_assert(offsetof(OceanParameters, amplitude) == 64, "OceanParameters alignment drifted.");
    static_assert(offsetof(OceanParameters, testWaveX) == 112, "OceanParameters alignment drifted.");
```

<a id="ch29-phillips"></a>

### Attempt CH29-phillips: the recipe

`Shaders/Ocean/OceanSpectrum.comp.glsl` makes `m_h0`. This is its beginning, and its end for now:

```glsl
// Shaders/Ocean/OceanSpectrum.comp.glsl - the starting waves, h0(k): one random
// complex number per wave, sized by the Phillips spectrum (section 7). Runs
// when a spectrum setting changes, not every frame.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "OceanTypes.h"
#include "Ocean.glsl"
#include "Random.glsl"

layout(local_size_x = OCEAN_GROUP_SIZE, local_size_y = OCEAN_GROUP_SIZE) in;

layout(set = 0, binding = 0, rg32f) uniform writeonly image2D h0;

layout(push_constant) uniform PushConstants
{
    OceanParameters parameters;
};
```

```glsl
void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    int   n     = imageSize(h0).x;
    if (texel.x >= n || texel.y >= n) { return; }

    // For now: exactly the average, and no chance in it.
    vec2 k = waveVector(texel, n, parameters.patchSize);
    imageStore(h0, texel, vec4(sqrt(phillips(k)), 0.0, 0.0, 0.0));
}
```

`main` takes the root, because `phillips` is a square of heights. Write the function between them:

```glsl
// How strong the wave k is on average: the mean of |h0(k)|^2, for the whole texel.
float phillips(vec2 k);
```

- `parameters.wind.xy` is **ŵ**, `parameters.wind.z` is *V*. The other fields are
  `amplitude`, `suppression` (that is *l*) and `patchSize`.
- If |k| is smaller than 0.000001, it returns 0, before anything is divided.
- All the rest is on this page: the formula, the short waves, those against the wind, and Δk².

**Acceptance:** Checkpoint 9.

**Transfer:** you double the wind. Where in the picture does it get brighter, and where does
the peak go?

<details>
<summary>Hint 1: the direction of a wave</summary>

`k / kLength`. Its dot product with the wind is the cosine that the formula squares. Its
sign says whether the wave runs with the wind.

</details>

<details>
<summary>Hint 2: |k| to the fourth power</summary>

`k2 = kLength * kLength`, and `k2 * k2`. The formula needs `k2` in three places.

</details>

<details>
<summary>Hint 3: the last two lines</summary>

If the cosine is negative, multiply by 0.05. And return the strength times Δk².

</details>

<details>
<summary>Worked solution: <code>phillips</code></summary>

```glsl
// Phillips density integrated over one k-space cell: E[|h0(k)|^2]. The dk^2
// factor accounts for cell area; changing patch size still changes the finite
// frequency band represented by a fixed-size image.
float phillips(vec2 k)
{
    float kLength = length(k);
    if (kLength < 1e-6) { return 0.0; }    // k = 0 is no wave, and 1 / |k|^4 is infinite

    float windSpeed   = parameters.wind.z;
    float largestWave = windSpeed * windSpeed / GRAVITY;   // Lw = V^2 / g
    float k2          = kLength * kLength;
    float alignment   = dot(k / kLength, parameters.wind.xy);

    float spectrum = parameters.amplitude
                   * exp(-1.0 / (k2 * largestWave * largestWave)) / (k2 * k2)   // the shape
                   * alignment * alignment                                      // along the wind
                   * exp(-k2 * parameters.suppression * parameters.suppression); // no tiny ripples
    if (alignment < 0.0) { spectrum *= 0.05; }   // little runs against the wind

    float dk = 2.0 * PI / parameters.patchSize;
    return spectrum * dk * dk;
}
```

**The transfer.** Only close to the middle, for the long waves. *Lw* is four times as long,
and so is the wavelength of the peak: 522 m. That does not fit into the patch any more. The
strongest waves that you see are then those that turn once.

</details>

### The pass, and a panel for the wind

The spectrum changes only when somebody turns a slider. So the pass runs once, and then only
when `m_spectrumDirty` says so. **Put it in**, as you have put in the others:

- `OceanSettings` gets the numbers that the spectrum depends on, and the class a pipeline
  and the flag.
- In `CreateComputePipelines` one row, in `Setup` the last line, in `Teardown`'s list one
  more pipeline.
- `PackParameters` fills in the four fields. The wind's direction comes from an angle: 0 is
  up in the picture, and it turns clockwise. (Up is −Z on the water, and that is where the
  camera will look.)
- `Record` runs the pass before the FFT's input is made. The preview shows it. |h0| goes
  over many powers of ten, so the picture shows its logarithm.
- A second panel, "Ocean", has a slider for each number and returns whether one was moved.
  It grows until section 11.

<details>
<summary>The pieces</summary>

`OceanSettings`, at its end:

```cpp
    // The spectrum: changing any of these rebuilds h0 (section 7).
    float windSpeed   = 12.0f;              // m/s
    float windAzimuth = 0.0f;               // degrees the wind blows toward, turning from -Z toward +X
    float amplitude   = 0.002f;             // Phillips A
    float patchSize   = 300.0f;             // L, metres
    float suppression = 0.5f;               // l, metres
    int   seed        = 1;                  // which random ocean
```

The private part of the class:

```cpp
    VkPipeline       m_spectrumPipeline = VK_NULL_HANDLE;   // section 7
    bool                  m_spectrumDirty = true;   // h0 must be rebuilt before it is next read
```

The table of passes:

```cpp
        { &m_spectrumPipeline, "Ocean/OceanSpectrum.comp.spv", m_oceanLayout },   // section 7
```

`Setup`, after the preview's texture:

```cpp
    m_spectrumDirty  = true;   // h0 holds garbage until the spectrum pass has run
```

`Teardown`, at the front of `pipelines`: `&m_spectrumPipeline, `.

`PackParameters`, before the `return`, and in it before `.previewGain`:

```cpp
    const float     windAzimuth = glm::radians(m_settings.windAzimuth);
    const glm::vec2 windToward { std::sin(windAzimuth), -std::cos(windAzimuth) };   // x and z
```

```cpp
        .wind          = glm::vec4(windToward, m_settings.windSpeed, 0.0f),
        .amplitude     = m_settings.amplitude,
        .patchSize     = m_settings.patchSize,
        .suppression   = m_settings.suppression,
```

`Record`, before step 3:

```cpp
    // 2. Section 7: the starting waves, only after a spectrum setting changed.
    if (m_spectrumDirty)
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_spectrumPipeline);
        vkCmdDispatch(commandBuffer, groups, groups, 1);
        computeToComputeBarrier(commandBuffer);
        m_spectrumDirty = false;
    }
```

`OceanTypes.h`, `VIEW_NAMES`, and the preview's shader with one more binding and one more case:

```c
#define OCEAN_VIEW_SPECTRUM      2u   /* section 7: |h0|, the starting waves */
```

```cpp
    "Spectrum |h0|",            // section 7
```

```glsl
layout(set = 0, binding = 0, rg32f)   uniform readonly  image2D h0;
```

```glsl
    // Part 2, section 7.
    case OCEAN_VIEW_SPECTRUM:
    {
        // |h0| spans several powers of ten, so show its logarithm: 1 is white,
        // 0.0001 and below black. log10(x) = log2(x) / log2(10).
        float magnitude = max(length(imageLoad(h0, texel).xy) * parameters.previewGain, 1e-8);
        color = vec3(clamp(1.0 + 0.25 * log2(magnitude) / log2(10.0), 0.0, 1.0));
        break;
    }
```

The panel, after `drawPreviewPanel`, and its call in `Update`:

```cpp
// The ocean's settings. True when a spectrum setting changed, so h0 must be rebuilt.
static bool drawOceanPanel(OceanSettings& settings)
{
    bool spectrumChanged = false;
    if (debug_panels::beginDemoPanel("Ocean", debug_panels::DemoPanelSlot::BelowCamera))
    {
        ImGui::SeparatorText("Spectrum (rebuilds h0)");
        spectrumChanged |= debug_panels::sliderFloat("Wind speed (m/s)", &settings.windSpeed, 1.0f, 30.0f);
        spectrumChanged |= debug_panels::sliderFloat("Wind toward (deg)", &settings.windAzimuth, -180.0f, 180.0f);
        spectrumChanged |= debug_panels::sliderFloat("Amplitude", &settings.amplitude, 0.0001f, 0.01f, "%.4f",
                                                     ImGuiSliderFlags_Logarithmic);
        spectrumChanged |= debug_panels::sliderFloat("Patch size (m)", &settings.patchSize, 50.0f, 2000.0f, "%.0f",
                                                     ImGuiSliderFlags_Logarithmic);
        spectrumChanged |= debug_panels::sliderFloat("Suppression (m)", &settings.suppression, 0.0f, 5.0f);
    }
    ImGui::End();
    return spectrumChanged;
}
```

```cpp
    m_spectrumDirty |= drawOceanPanel(m_settings);
```

</details>

### Checkpoint 9: draw it before you look

Take a pencil. The square is black, the wind blows straight up, and in the middle is wave 0.
A number of 1 would be white, 0.1 three quarters as bright, 0.01 half as bright, and 0.0001
black.
**Where is it bright, where dim, and where black?** Then run `GenerateProjects.bat`, build,
and choose "Spectrum |h0|".

<details>
<summary>What you see</summary>

Two bright spots like an 8 whose upper half is the larger one. The upper half is the waves
that run with the wind. The lower one, weaker and smaller, is the 5 % against it. Between
the two lies a dark line from left to right: waves that run across the wind. The texel in
the middle is black. From the middle outwards it gets darker, because short waves are weak.

The brightest texels are the second and the third above the middle, waves of 150 m and of
100 m. The peak is at 130 m.

</details>

Set **Wind toward** to 90. **Which way does the large half lie now?** Then set **Wind
speed** to 24, and look at what you have said about the transfer.

---

### The first heights

The spectrum is a list of waves. You have the machine that makes heights of it. Only the way
from `m_h0` to the FFT's input is missing. That is the work of a pass of its own, which
section 8 writes. For now it only carries the numbers over.
`Shaders/Ocean/OceanAnimate.comp.glsl`:

```glsl
// Shaders/Ocean/OceanAnimate.comp.glsl - every frame: the waves at this moment.
// For now it only carries the starting waves to the FFT.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "OceanTypes.h"
#include "Ocean.glsl"

layout(local_size_x = OCEAN_GROUP_SIZE, local_size_y = OCEAN_GROUP_SIZE) in;

layout(set = 0, binding = 0, rg32f)   uniform readonly  image2D h0;
layout(set = 0, binding = 1, rgba32f) uniform writeonly image2D spectrumA;
layout(set = 0, binding = 2, rgba32f) uniform writeonly image2D spectrumB;

layout(push_constant) uniform PushConstants
{
    OceanParameters parameters;
};

void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    int   n     = imageSize(h0).x;
    if (texel.x >= n || texel.y >= n) { return; }

    vec2 h = imageLoad(h0, texel).xy;

    imageStore(spectrumA, texel, vec4(h, 0.0, 0.0));
    imageStore(spectrumB, texel, vec4(0.0));
}
```

It gets a pipeline, `m_animatePipeline`, as the others did. And in `Record` step 3 chooses
between it and the test wave, by the checkbox "Instead of the ocean".

<details>
<summary>The pieces</summary>

`OceanDemo.h`, among the pipelines, and as the first line in `OceanSettings`:

```cpp
    VkPipeline       m_animatePipeline  = VK_NULL_HANDLE;   // section 8
```

```cpp
    bool  testWave    = false;              // transform the test wave instead of the ocean
```

The table of passes:

```cpp
        { &m_animatePipeline,  "Ocean/OceanAnimate.comp.spv",  m_oceanLayout },   // section 8
```

`Teardown`, at the front of `pipelines`: `&m_animatePipeline, `.

`Record`, in place of step 3:

```cpp
    // 3. The FFT's input: this moment's ocean (section 8), or Part 1's test wave.
    if (m_settings.testWave)
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_testWavePipeline);
    }
    else
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_animatePipeline);
    }
    vkCmdDispatch(commandBuffer, groups, groups, 1);
    computeToComputeBarrier(commandBuffer);
```

`drawPreviewPanel`, below "Test wave":

```cpp
        ImGui::Checkbox("Instead of the ocean", &settings.testWave);   // the test wave of page 1
```

</details>

Run `GenerateProjects.bat`, build, and choose "FFT output, real part". **Predict** first:
every wave has the right strength. Is that a sea?

<details>
<summary>What you see</summary>

No. There is an orange spot in each of the four corners, with blue next to it, and nearly
nothing in between. The patch repeats, so the four corners are one place, and on that place
stands a tower of water, about 18 m high.

The strengths are right. But every number in `m_h0` is a positive real one, an arrow at the
angle 0. So *every* wave has its crest at the corner of the patch. There they all add up.
Everywhere else they cancel.

</details>

### Dice

So the angle has to be left to chance: a wave may begin anywhere. And its strength, too. *P*
is only the average, and in a real sea one 100 m wave is higher than the next one.

The right kind of chance is a **normal** random number, also called **Gaussian**. It is most
often close to 0, and the further away, the rarer. How far it is spread is called its
**standard deviation**, σ:

![A bell curve: how often a Gaussian random number of mean 0 and standard deviation 1 takes each value. Values cluster around 0; 68% fall within one standard deviation and 95% within two.](images/a-gaussian-bell-curve.svg)

Take two of them with σ = 1, ξ₁ and ξ₂, and make one complex number for each wave:

```text
h0(k) = (ξ₁ + i ξ₂) · sqrt(P(k) · Δk² / 2)
```

**Work it out:** the square of such a number is 1 on average. What is the average of |h0|²,
and what is the average of h0 itself?

<details>
<summary>Check your answer</summary>

For |h0|² you have (ξ₁² + ξ₂²) · PΔk² / 2. On average that is (1 + 1) · PΔk² / 2 = PΔk²,
just what the recipe asks for. The average of h0 is 0, because it points in every direction
equally often.

</details>

A shader has only `randomFloat`, which gives every number from 0 to 1 equally often. The
**Box-Muller transform** makes two Gaussian numbers out of two of those:

```text
r = sqrt(−2 ln u1)          θ = 2π u2          (ξ1, ξ2) = (r cos θ, r sin θ)
```

(`ln` is the button that undoes `exp`.) You know the last part: an arrow. Its direction can
be any, and its length is often about 1 and seldom 3.

**Work it out:**

1. What do you get for u1 = 0.5 and u2 = 0.25?
2. For one value of u1 there is no answer. `randomFloat` can return it. Which one, and what
   do you do?

<details>
<summary>Check your answers</summary>

1. *r* = 1.18 and θ = 90°, so (0, 1.18).
2. It is 0. Its logarithm is minus infinity. `randomFloat` returns numbers from 0 on that
   are always *below* 1. So take one minus that number, and it is never 0.

</details>

**Write `gaussianPair`**, above `phillips`:

```glsl
vec2 gaussianPair(inout uint state);   // state: Chapter 21's seedRandom and randomFloat
```

and then the real `main`. Every texel gets its own row of random numbers, from its index and
the panel's seed.

<details>
<summary><code>gaussianPair</code>, and <code>main</code> as it stays</summary>

```glsl
// Two independent Gaussian random numbers - average 0, spread 1 - from two
// uniform ones: the Box-Muller transform.
vec2 gaussianPair(inout uint state)
{
    float u1 = 1.0 - randomFloat(state);   // (0, 1]: log(0) would be minus infinity
    float u2 = randomFloat(state);         // [0, 1)
    // The max: -2 ln u1 is never negative in exact arithmetic, but Vulkan lets a GPU's
    // log be off by up to 2^-21 near 1, so for u1 at or just below 1 the product can be
    // a hair below 0. Its square root is a NaN, which the FFT spreads over every texel.
    float radius = sqrt(max(-2.0 * log(u1), 0.0));
    float angle  = 2.0 * PI * u2;
    return radius * vec2(cos(angle), sin(angle));
}
```

What is the `max` for? For u1 = 1 the logarithm is 0. There a graphics card's `log` may be
wrong by a hair, and then a tiny negative number stands under the root. That is a NaN, for
some seeds and on some cards only.

```glsl
void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    int   n     = imageSize(h0).x;
    if (texel.x >= n || texel.y >= n) { return; }

    // Row 0 and column 0 stay empty: section 8 says why.
    vec2 value = vec2(0.0);
    if (texel.x != 0 && texel.y != 0)
    {
        // A random stream per texel, chosen by the seed (Chapter 21's seedRandom).
        uint state = seedRandom(uint(texel.y * n + texel.x), parameters.seed);
        vec2 k     = waveVector(texel, n, parameters.patchSize);
        value      = gaussianPair(state) * sqrt(phillips(k) / 2.0);
    }
    imageStore(h0, texel, vec4(value, 0.0, 0.0));
}
```

Row 0 and column 0 stay empty. Section 8 says why.

</details>

`PackParameters` hands over the seed, after `.previewGain`, and the panel gets a field for
it, after "Suppression":

```cpp
        .seed          = static_cast<uint32_t>(m_settings.seed),
```

```cpp
        spectrumChanged |= ImGui::InputInt("Seed", &settings.seed);
```

### Checkpoint 10: a sea that stands still

Build, and look at "FFT output, real part", with a **Brightness** of 3. **That is a sea,
seen from above.** Orange crests and blue troughs, most of them wider than high, because
they lie across the wind. Nothing repeats, except at the edges: what leaves on the right
comes in on the left.

- Look at the spectrum. It has the same shape as before, but it is grainy now.
- Change the **Seed**. Another sea, of the same character. Then go back to 1.
- Turn the wind to 90, and then to 24 m/s.
- In `phillips` take out the line with `return 0.0`, for one run. **Predict** what is left
  of the sea. Then put it back.

Now choose "FFT output, imaginary part". You see another sea, just as good. **Work it out:**
which of the two is the real one? And which rule from section 2 is broken?

<details>
<summary>Check your answer</summary>

Neither. Heights are real numbers, so the imaginary part would have to be black. For that
every wave and its mirror wave have to hold conjugate numbers. But h0(**k**) and h0(−**k**)
come from different dice. Section 8 puts that right.

(And without the line in `phillips` nothing is left of the sea. One of the 65,536 numbers in
the spectrum is a NaN then, and after the FFT all of them are.)

</details>

---

## 8. Waves in motion

### One wave that you know

A sea can be wrong in many ways, and nobody notices. So send a single wave ahead of it,
through everything that this page builds. In `OceanSpectrum.comp.glsl`, before the last line
of `main`:

```glsl
    // For now: seed 0 is one wave that you know. It turns three times from left to right.
    if (parameters.seed == 0u) { value = texel == ivec2(n / 2 + 3, n / 2) ? vec2(1.0, 0.0) : vec2(0.0); }
```

Build, and set the **Seed** to 0. In a patch of 300 m this wave is 100 m long. Its number is
1, and it has a crest at the left edge. In section 9 these lines go again.

### How fast a wave turns

Waves on deep water have a law of their own. The longer they are, the faster they run. How
fast a wave turns *in time* is called ω (omega), in radians per second:

```text
ω(k) = sqrt(g · |k|)          radians per second
```

**Work it out** for a wave of 100 m and for one of 10 m: how long does one whole turn take?
And how fast does the crest run, if it goes one wavelength in that time?

<details>
<summary>Check your answer</summary>

For 100 m, |k| is 0.0628 and ω is 0.785. One turn takes 2π / ω = 8.0 s, and the crest runs
with 12.5 m/s. For 10 m it is 2.5 s, and 4 m/s. So of all the waves of a storm the longest
arrive first. (Near a beach it is different. There the ground slows them down.)

</details>

To let a wave run, turn its arrow while the time *t* goes on. **Work it out:** do you
multiply it with `e^(−iωt)` or with `e^(+iωt)`? The wave is `cos(k x − ω t)` in the first
case. Where is its crest at the time *t*?

<details>
<summary>Check your answer</summary>

Where k x − ω t is 0, so at x = ω t / k. That moves on, in the direction in which **k**
points. With the plus the wave would run backwards. So it is the minus.

</details>

In `OceanAnimate.comp.glsl` these lines take the place of the one with `vec2 h`:

```glsl
    vec2  k       = waveVector(texel, n, parameters.patchSize);
    float kLength = length(k);
    float omega   = sqrt(GRAVITY * kLength);                 // how fast this wave turns

    vec2 forward = complexExp(-omega * parameters.time);
    vec2 h0k     = imageLoad(h0, texel).xy;
    vec2 h       = complexMultiply(h0k, forward);
```

The time comes from C++. The settings get a **Time scale**, the class two numbers, and
`Update` counts:

```cpp
    float timeScale     = 1.0f;
```

```cpp
    float                 m_time          = 0.0f;   // ocean seconds: scaled by timeScale
    float                 m_deltaTime     = 0.0f;   // ocean seconds this frame
```

```cpp
void OceanDemo::Update(const FrameInput& input)
{
    drawPreviewPanel(m_settings, reinterpret_cast<ImTextureID>(m_previewTexture));
    m_spectrumDirty |= drawOceanPanel(m_settings);
    m_deltaTime = input.deltaSeconds * m_settings.timeScale;
    m_time += m_deltaTime;
}
```

**Work it out:** `input.elapsedSeconds * timeScale` would be shorter, and `m_time` would not
be needed. The program has run for a minute, and you drag the slider from 1 to 2. What would
the sea do?

<details>
<summary>Check your answer, and the last two pieces</summary>

It would jump from second 60 to second 120. If you add up small steps, it goes on from where
it is, only faster.

`PackParameters`, after `.suppression`, and the panel, after the seed:

```cpp
        .time          = m_time,
```

```cpp
        ImGui::SeparatorText("Every frame (no spectrum rebuild)");
        debug_panels::sliderFloat("Time scale", &settings.timeScale, 0.0f, 4.0f);
```

</details>

### Checkpoint 11: a wave that runs

Build. **Seed** is 0, the view "FFT output, real part". Three orange bands run to the right.
Take a watch: how long does a band take until it is where the next one was? It must be 8
seconds. With a **Time scale** of 0 it stands, and with 2 it takes 4.

**Two things are not right.** Look at the imaginary part. And remember what the test wave
and its mirror looked like at checkpoint 8. What does this wave lack?

<details>
<summary>Check your answer</summary>

The imaginary part is not black. And the real part is only half as bright as that of a wave
with its mirror. This wave *has* no mirror: the texel of the wave (−3, 0) is empty.

</details>

<a id="ch29-real-waves"></a>

### Attempt CH29-real-waves: real at every moment

It would not help to put a number into the mirror's texel of `m_h0` once. The wave turns,
and at every moment the mirror has to hold the conjugate of what the wave holds *now*. So
the animate pass has to do it.

- At the time *t*, texel **k** holds `h0(k) · e^(−iωt)`. What must its mirror hold? Write
  that with `conj(h0(k))` and another turn.
- In the sea every texel has a wave of its own *and* is the mirror of another one. So the
  pass adds up two things. What are they, seen from texel **k**?
- Write it: `h` is the sum of the two. `mirrorTexel` is in `Ocean.glsl`.

**Acceptance:** the first two items of checkpoint 12.

**Transfer:** the two texels **k** and −**k** now hold two waves between them. Which way
does each of them run?

<details>
<summary>Hint 1: the conjugate of a product</summary>

It is the product of the conjugates. And the conjugate of a turn by an angle is the turn back.

</details>

<details>
<summary>Hint 2: from the mirror's side</summary>

The texel −**k** has to hold `conj(h0(k)) · e^(+iωt)`. Now exchange **k** and −**k** in this
sentence.

</details>

<details>
<summary>Hint 3: in the shader</summary>

The conjugate of a `vec2` is `vec2(z.x, -z.y)`. For the turn you have `forward` already.

</details>

<details>
<summary>Worked solution: <code>h(k, t)</code></summary>

```text
h(k, t) = h0(k) · e^(−iωt)  +  conj(h0(−k)) · e^(+iωt)
```

```glsl
    // h(k, t) = h0(k) e^(-iwt) + conj(h0(-k)) e^(+iwt): this wave, carried
    // along k, plus its mirror's conjugate, which keeps the heights real.
    vec2 forward  = complexExp(-omega * parameters.time);
    vec2 h0k      = imageLoad(h0, texel).xy;
    vec2 h0Mirror = imageLoad(h0, mirrorTexel(texel, n)).xy;
    vec2 h        = complexMultiply(h0k, forward)
                  + complexMultiply(vec2(h0Mirror.x, -h0Mirror.y), vec2(forward.x, -forward.y));
```

These lines stand in place of the three that make `forward`, `h0k` and `h`. The two
`imageStore` below them stay.

**The transfer.** h0(**k**) runs along **k**, and h0(−**k**) along −**k**, the other way. So
the sea has waves in all directions, each with a strength of its own, and the 5 % of section
7 really are waves against the wind.

</details>

### A sea that repeats

A film, or a texture that is computed once, may have to run in a loop: after *T* seconds
everything must be as it was. The clock is easily turned back. `PackParameters` gets the
rest of a division, and hands that over as `.time`:

```cpp
    const float     shaderTime = m_settings.loopPeriod > 0.0f ? std::fmod(m_time, m_settings.loopPeriod) : m_time;
```

The setting is `loopPeriod`. 0 means "never", and it goes into `.loopPeriod`, right after
the time. The panel shows both:

```cpp
    float loopPeriod    = 0.0f;             // seconds; 0 never repeats
```

```cpp
        .loopPeriod    = m_settings.loopPeriod,
```

```cpp
        debug_panels::sliderFloat("Loop period (s)", &settings.loopPeriod, 0.0f, 120.0f, "%.1f");   // 0: never loops
        ImGui::Text("Clock %.1f s", shaderTime);
```

The panel gets the time as a second parameter, and `Update` hands it over:

```cpp
static bool drawOceanPanel(OceanSettings& settings, float shaderTime)
```

```cpp
    m_spectrumDirty |= drawOceanPanel(m_settings, PackParameters().time);
```

**Predict:** you set the **Loop period** to 10. What does your wave do when the clock goes
back to 0? (One turn takes it 8.0 s.) And what would have to be true of ω, so that nobody
notices?

<details>
<summary>Check your answer</summary>

In 10 s it has turned one and a quarter times. So it jumps back by a quarter of a wave.

Nobody notices if every wave turns a *whole* number of times in *T* seconds. So ω has to be
a multiple of 2π / *T*.

</details>

**Write** that into the shader, below `omega`: if `parameters.loopPeriod` is above 0, round
ω down to the next multiple.

<details>
<summary>The rounding, and what it costs</summary>

```glsl
    if (parameters.loopPeriod > 0.0)
    {
        float omega0 = 2.0 * PI / parameters.loopPeriod;
        omega = floor(omega / omega0) * omega0;
    }
```

Your wave turns once in 10 s now, and not 1.25 times. It is a fifth too slow. Waves of more
than 156 m do not turn even once in that time, and stand still. With a period of 60 s your
wave is too slow by only a fifteenth.

</details>

### Checkpoint 12: the sea runs

Build.

1. **Seed 0**, real part: as bright as orange can be. The wave goes from 2 to −2.
2. Imaginary part: black, at every moment.
3. **Loop period** 10: the clock goes back to 0, and the wave does not jump. Take the
   rounding out, and it does.
4. **Seed 1**, loop off: the sea runs, upwards in the picture, with the wind. The long waves
   overtake the short ones. The imaginary part stays black.

---

> **Jump:** so far there were only heights. A surface needs more: slopes, for the light, and
> a movement sideways that makes its crests sharp. All of that comes out of one sentence.
> **To find out how a wave changes from place to place, multiply its number by *i* and by
> *k*.** The rest of this section only uses it, again and again.

### Slopes

Where does the sentence come from? Walk a small step along the wave. Its arrow turns by *k*
times that step. When an arrow turns, its tip moves at a right angle to it, and a longer
arrow's tip moves further. So the change for each metre is the arrow itself, turned by a
quarter and *k* times as long. A quarter turn is *i*.

**Work it out** for a wave that you know: `cos(k x)` is `½ e^(ikx) + ½ e^(−ikx)`, a wave and
its mirror. Multiply each half with *i* and with its own wave number, *k* and −*k*. What
comes out? (Two mirror arrows *minus* each other leave only the part that points up:
`e^(iθ) − e^(−iθ) = 2i sin θ`.)

<details>
<summary>Check your answer</summary>

```text
i k · ½ e^(ikx) + i(−k) · ½ e^(−ikx) = (i k / 2)(e^(ikx) − e^(−ikx)) = (i k / 2)(2i sin kx) = −k sin(kx)
```

That is the slope of the cosine. It is flat at the crest, and steepest where the wave goes
through the middle.

</details>

So the slope of the sea along x is the transform of `i · kx · h`, and the slope along z that
of `i · kz · h`. Nobody has to compare neighboring texels.

### Sharp crests

Real crests are sharp, and the troughs between them are broad. A sum of cosines is round
everywhere. Tessendorf's trick is not to lift the points of the water only, but to move them
sideways as well, each towards the nearest crest:

![The same surface points before and after the sideways move. At choppiness 0 they are evenly spaced on a round cosine; at choppiness 1 each has moved toward the nearest crest, so they bunch at sharp crests and spread across broad troughs.](images/points-moved-toward-the-crests.svg)

The movement is the slope, without its factor |k|:

```text
D(k, t) = i (k / |k|) · h(k, t)          moved position = p + λ D(p)
```

λ is the **choppiness**. At 0 the crests stay round.

**Work it out:**

1. For the one wave `h = A cos(k x)`, what is *D*? What sign does it have a little to the
   right of the crest at x = 0? Does that fit the picture?
2. What is `k / |k|` for wave 0?

<details>
<summary>Check your answers</summary>

1. `D = −A sin(k x)`. A little to the right of the crest that is negative. So the point
   moves to the left, towards the crest, as in the picture.
2. 0 / 0. This texel bites a second time, and again one NaN would be enough. The slopes have
   no such problem: *i* · 0 · *h* is 0.

</details>

### Three more, for the foam

Foam comes where the sideways movement pushes the water together. To find that, section 9
needs to know how *D* changes from place to place: *Dx* along x, *Dz* along z, and *Dz*
along x. (*Dx* along z would be the same as the last one.)

**Work it out:** how does *Dx* change along x? Use the sentence once more, on `Dx = i (kx / |k|) h`.

<details>
<summary>Check your answer, and the other two</summary>

*i* times *i* is −1, so no *i* is left:

```text
∂Dx/∂x = i kx · i (kx/|k|) h = −(kx²/|k|) h
∂Dz/∂z = −(kz²/|k|) h
∂Dz/∂x = −(kx kz/|k|) h
```

</details>

### Eight fields, four transforms

**Count them:** the height, two sideways movements, two slopes, and three changes of the
movements. That makes eight fields, and so eight transforms. But every one of them is made
of real numbers, and so half of each result would be black. That is a waste. Use the empty
half for another field.

**Work it out** on paper. Two spectra, each with its mirror in order:

```text
X = [0, 1, 0, 1]     and its transform     a = [2, 0, −2, 0]
Y = [0, −i, 0, i]    and its transform     b = [0, 2, 0, −2]
```

What is `X + iY`? What is its transform, and where in it are *a* and *b*?

<details>
<summary>Check your answer</summary>

`iY = [0, 1, 0, −1]`, so `X + iY = [0, 2, 0, 0]`. Only wave 1 is left, with the number 2,
and its transform is `[2, 2i, −2, −2i]`. Its real part is *a*, its imaginary part is *b*.

</details>

So two real fields fit into one complex transform, the second one turned by *i*. Four
transforms are enough, and that is how many your FFT does at once:

| Image | `.xy` holds | `.zw` holds | After the FFT, `.xyzw` is |
| --- | --- | --- | --- |
| A | `Dx + i h` | `Dz + i ∂h/∂x` | `Dx, h, Dz, ∂h/∂x` |
| B | `∂h/∂z + i ∂Dx/∂x` | `∂Dz/∂z + i ∂Dz/∂x` | `∂h/∂z, ∂Dx/∂x, ∂Dz/∂z, ∂Dz/∂x` |

<a id="ch29-maps-with-mathematical-invariants"></a>

### Attempt CH29-maps-with-mathematical-invariants: seven more fields from one

Write the rest of `OceanAnimate.comp.glsl`. You have `h`. Make the other seven out of it,
and pack them as the table says.

- `timesI` belongs in `Ocean.glsl`: a quarter turn, with no multiplication at all.
- `kx` is `k.x`, and `kz` is `k.y`.
- **k** / |k| needs a guard for wave 0.

**Acceptance:** Checkpoint 13.

**Transfer:** suppose you had not repaired `h` at checkpoint 12, and all eight fields still
had an imaginary part. What would the picture of the height show now?

<details>
<summary>Hint 1: the unit arrow of a wave</summary>

`kLength > 1e-6 ? k / kLength : vec2(0.0)`. It is needed in five of the seven.

</details>

<details>
<summary>Hint 2: which ones have an <i>i</i></summary>

The two movements and the two slopes. All four are `timesI(h)` times a number. The other
three are `h` times a negative number.

</details>

<details>
<summary>Hint 3: packing</summary>

`first + timesI(second)`, twice for each `vec4`.

</details>

<details>
<summary>Worked solution: <code>timesI</code>, and <code>OceanAnimate.comp.glsl</code> whole</summary>

```glsl
// i * z: a quarter turn (section 8).
vec2 timesI(vec2 z)
{
    return vec2(-z.y, z.x);
}
```

```glsl
// Shaders/Ocean/OceanAnimate.comp.glsl - every frame: the waves at this
// moment, h(k, t), and the seven spectra derived from it, packed four complex
// numbers to a texel for the FFT (section 8).
#version 450
#extension GL_GOOGLE_include_directive : require
#include "OceanTypes.h"
#include "Ocean.glsl"

layout(local_size_x = OCEAN_GROUP_SIZE, local_size_y = OCEAN_GROUP_SIZE) in;

layout(set = 0, binding = 0, rg32f)   uniform readonly  image2D h0;
layout(set = 0, binding = 1, rgba32f) uniform writeonly image2D spectrumA;
layout(set = 0, binding = 2, rgba32f) uniform writeonly image2D spectrumB;

layout(push_constant) uniform PushConstants
{
    OceanParameters parameters;
};

void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    int   n     = imageSize(h0).x;
    if (texel.x >= n || texel.y >= n) { return; }

    vec2  k       = waveVector(texel, n, parameters.patchSize);
    float kLength = length(k);

    // How fast this wave turns: deep water's dispersion, w = sqrt(g |k|). To
    // loop, every w is rounded down to a whole number of turns per period.
    float omega = sqrt(GRAVITY * kLength);
    if (parameters.loopPeriod > 0.0)
    {
        float omega0 = 2.0 * PI / parameters.loopPeriod;
        omega = floor(omega / omega0) * omega0;
    }

    // h(k, t) = h0(k) e^(-iwt) + conj(h0(-k)) e^(+iwt): this wave, carried
    // along k, plus its mirror's conjugate, which keeps the heights real.
    vec2 forward  = complexExp(-omega * parameters.time);
    vec2 h0k      = imageLoad(h0, texel).xy;
    vec2 h0Mirror = imageLoad(h0, mirrorTexel(texel, n)).xy;
    vec2 h        = complexMultiply(h0k, forward)
                  + complexMultiply(vec2(h0Mirror.x, -h0Mirror.y), vec2(forward.x, -forward.y));

    // Everything else is h times something. A slope is a derivative, and a
    // derivative is a multiplication by i k (section 8). The sideways
    // displacement is the slope divided by |k|. k = 0 has no direction: guard it.
    vec2 unitK = kLength > 1e-6 ? k / kLength : vec2(0.0);
    vec2 ih    = timesI(h);
    vec2 dx    = ih * unitK.x;           // sideways displacement, x:  i (kx / |k|) h
    vec2 dz    = ih * unitK.y;           // ...and z
    vec2 sx    = ih * k.x;               // slope dh/dx:               i kx h
    vec2 sz    = ih * k.y;               // slope dh/dz
    vec2 dxx   = -h * k.x * unitK.x;     // d(dx)/dx = i kx (i kx / |k|) h
    vec2 dzz   = -h * k.y * unitK.y;     // d(dz)/dz
    vec2 dxz   = -h * k.x * unitK.y;     // d(dz)/dx, which equals d(dx)/dz

    // Two real fields per complex FFT: first + i * second (section 8).
    imageStore(spectrumA, texel, vec4(dx + timesI(h),   dz  + timesI(sx)));
    imageStore(spectrumB, texel, vec4(sz + timesI(dxx), dzz + timesI(dxz)));
}
```

**The transfer.** A mixture. In `Dx + i h` the height goes into the imaginary half. But then
the imaginary part of *Dx* would be in the same half, and the two would be added up. No
slider gets them apart again. If a sea looks *nearly* right and nobody can say what is
wrong, look at the mirror first.

</details>

<details>
<summary>Why are row 0 and column 0 empty?</summary>

Column 0 holds the wave number −*N*/2. The mirror of a texel in column 0 lies in column 0 as
well, so it has the same number, because +*N*/2 and −*N*/2 are the same wave. For the height
that does no harm. But multiply both by *i* · kx. For conjugate numbers the mirror would
need the *opposite* kx, and it has the same one. So the slope would get an imaginary part
there, and in the packing that would land in its neighbor. These waves are the shortest of
all, and nobody misses them.

</details>

### Checkpoint 13: two in one

Build, and set the seed to 0. **Predict:** what do the two parts of "FFT output" show now?
And how do the bands of the one lie to those of the other?

<details>
<summary>What you see</summary>

The *imaginary* part is the height now, bright orange and blue. The *real* part is *Dx*, the
movement to the side. Look at an orange band of the height, a crest: to the right of its
middle *Dx* is blue, to the left it is orange. So from both sides the water is pushed
towards the crest. With seed 1 you see the same for the sea.

If it is the other way round, a sign in `dx` is wrong, and later the foam will be in the troughs.

</details>

---

## 9. Assembling the maps

The FFT leaves eight numbers for each place, in two images, and with the checkerboard over
them. One more pass makes two maps out of them that the surface can use.

### Where to, and which way is up

The **displacement map** gets `(λ Dx, h, λ Dz)`: how far each point is moved. The choppiness
goes in here, so that nobody else has to think of it. The **normal map** gets the normal.

**Work it out:** at some place the water rises by 0.2 m for each metre along x, and is level
along z. In which direction does its normal lean? Which vector do you normalize?

<details>
<summary>Check your answer</summary>

Back, against the rise: (−0.2, 1, 0). In general it is `normalize(vec3(−∂h/∂x, 1, −∂h/∂z))`.

</details>

`Shaders/Ocean/OceanAssemble.comp.glsl` begins like this:

```glsl
// Shaders/Ocean/OceanAssemble.comp.glsl - after the FFT: undo the centring,
// unpack the eight fields, and write the two maps the surface samples (section 9).
#version 450
#extension GL_GOOGLE_include_directive : require
#include "OceanTypes.h"
#include "Ocean.glsl"

layout(local_size_x = OCEAN_GROUP_SIZE, local_size_y = OCEAN_GROUP_SIZE) in;

layout(set = 0, binding = 1, rgba32f) uniform readonly  image2D spectrumA;
layout(set = 0, binding = 2, rgba32f) uniform readonly  image2D spectrumB;
layout(set = 0, binding = 3, rgba16f) uniform writeonly image2D displacementMap;
layout(set = 0, binding = 4, rgba16f) uniform writeonly image2D normalMap;

layout(push_constant) uniform PushConstants
{
    OceanParameters parameters;
};
```

**Write `main`:** read both images, multiply with `centringSign`, and store the two maps.
The table in section 8 says which number is what. The fourth number of the normal map is 1.0
for now.

<details>
<summary><code>main</code>, for now</summary>

```glsl
void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    int   n     = imageSize(spectrumA).x;
    if (texel.x >= n || texel.y >= n) { return; }

    // Section 6's sign, then section 8's packing, read back out.
    float sign = centringSign(texel, parameters.flags);
    vec4  a    = sign * imageLoad(spectrumA, texel);   // dx, h, dz, slope x
    vec4  b    = sign * imageLoad(spectrumB, texel);   // slope z, d(dx)/dx, d(dz)/dz, d(dz)/dx

    float lambda = parameters.choppiness;
    vec3  displacement = vec3(lambda * a.x, a.y, lambda * a.z);

    // Up, tipped against each slope.
    vec3 normal = normalize(vec3(-a.w, 1.0, -b.x));

    imageStore(displacementMap, texel, vec4(displacement, 0.0));
    imageStore(normalMap, texel, vec4(normal, 1.0));   // for now: its fourth number comes next
}
```

</details>

**And the pass**, with its pipeline `m_assemblePipeline`, as step 5 of `Record`, before the
preview. The preview gets two more views, and `choppiness` a setting and a slider. Height is
the view to begin with, from now on.

<details>
<summary>The pieces</summary>

`OceanDemo.h`: the pipeline. In `OceanSettings` a new default for `view`, and `choppiness`
before `timeScale`:

```cpp
    VkPipeline       m_assemblePipeline = VK_NULL_HANDLE;   // section 9
```

```cpp
    int   view        = OCEAN_VIEW_HEIGHT;  // what the preview shows
```

```cpp
    float choppiness    = 1.0f;             // lambda
```

The table of passes:

```cpp
        { &m_assemblePipeline, "Ocean/OceanAssemble.comp.spv", m_oceanLayout },   // section 9
```

`Teardown`, at the front of `pipelines`: `&m_assemblePipeline, `.

`Record`, between the second binding of the ocean's set and step 6:

```cpp
    // 5. Section 9: unpack into the two maps the surface samples.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_assemblePipeline);
    vkCmdDispatch(commandBuffer, groups, groups, 1);
    computeToComputeBarrier(commandBuffer);
```

`PackParameters`, after `.suppression`, and the panel, before "Time scale":

```cpp
        .choppiness    = m_settings.choppiness,
```

```cpp
        debug_panels::sliderFloat("Choppiness", &settings.choppiness, 0.0f, 2.5f);
```

`OceanTypes.h` gets the last three views, and `VIEW_NAMES` three names. The third one is for
the end of this section:

```c
#define OCEAN_VIEW_HEIGHT        3u   /* section 9: the height field */
#define OCEAN_VIEW_NORMAL        4u   /* section 9: the normal, as a color */
#define OCEAN_VIEW_JACOBIAN      5u   /* section 9: the Jacobian; white where it is foam */
```

```cpp
    "Height",                   // section 9
    "Normal",
    "Jacobian (white: foam)",
```

The preview's shader, two more bindings and two more cases:

```glsl
layout(set = 0, binding = 3, rgba16f) uniform readonly  image2D displacementMap;
layout(set = 0, binding = 4, rgba16f) uniform readonly  image2D normalMap;
```

```glsl
    // Part 2, section 9.
    case OCEAN_VIEW_HEIGHT:
        color = signedColor(0.25 * imageLoad(displacementMap, texel).y);   // +-4 m at brightness 1
        break;
    case OCEAN_VIEW_NORMAL:
        color = 0.5 + 0.5 * imageLoad(normalMap, texel).xyz;
        break;
```

</details>

### Checkpoint 14: heights and normals

Run `GenerateProjects.bat`, and build. "Height" is fully orange at 4 m and fully blue at −4
m. **Predict**, for seed 0:

1. How bright is the wave in "Height"?
2. What color is "Normal" where the water is level? How much does it change, at the steepest
   place of this wave?

<details>
<summary>Check your answers</summary>

1. Half, since it goes from 2 to −2 m.
2. The normal (0, 1, 0) becomes (0.5, 1, 0.5), a light green. The steepest slope is *k* ·
   *A* = 0.0628 · 2 = 0.126, about 7°. So the red goes from 0.44 to 0.56. That makes upright
   stripes that you can just see. The sea of seed 1 is steeper in places, up to 26°. But
   most of it is so flat that its picture is nearly one even green, too, with fine streaks
   in it.

</details>

### How much is it squeezed?

Think of the flat water as small squares, and move every corner sideways by λ*D*. In some
places the squares get smaller, and in others larger. *J*, the **Jacobian**, says how large
such a square is after the move, compared with before. 1 is unchanged, 0.5 is half as large.
Below 0 the square is turned inside out: the water has been pushed so far that it lies over
itself, as in a wave that breaks.

<a id="ch29-foam"></a>

### Attempt CH29-foam: where the water is pushed together

You know how the movement changes from place to place. Find *J* from that.

- Take a square with the sides (1, 0) and (0, 1), in x and z, and let λ be 1. For each metre
  along x *Dx* grows by 0.1 and *Dz* by 0.05. What has become of the first side? And what is
  it in general?
- Two sides (a, b) and (c, d) make an area of `a d − b c`.
- Write `jacobian` in `OceanAssemble.comp.glsl`, and store it as the fourth number of the
  normal map.
- Foam is where *J* is smaller than a threshold. `foamThreshold` is a setting, 0.7. The
  preview's last view, "Jacobian (white: foam)", shows it.

**Acceptance:** for the wave of seed 0 work out *J* on paper: at its crest, and in its
trough. With a threshold of 0.7, at which **Choppiness** does its first foam appear, and
where? Checkpoint 15 must say the same.

**Transfer:** from which choppiness on would this wave fold over? And what must a wave be
like, to do that at a choppiness of 1?

<details>
<summary>Hint 1: the two sides</summary>

(1 + λ ∂Dx/∂x, λ ∂Dz/∂x), and (λ ∂Dx/∂z, 1 + λ ∂Dz/∂z). The two changes in the corners are
the same number.

</details>

<details>
<summary>Hint 2: the names in the shader</summary>

`b.y` is ∂Dx/∂x, `b.z` is ∂Dz/∂z, and `b.w` is ∂Dz/∂x. `lambda` stands above.

</details>

<details>
<summary>Hint 3: the one wave</summary>

It runs along x, so only ∂Dx/∂x is not zero. *Dx* is −*A* sin(k x), and its change is −*A k*
cos(k x).

</details>

<details>
<summary>Worked solution: <code>jacobian</code>, and foam</summary>

The first side becomes (1.1, 0.05). In general:

```text
J = (1 + λ ∂Dx/∂x) · (1 + λ ∂Dz/∂z) − (λ ∂Dz/∂x)²
```

![Seen from above, a flat grid of small squares across one wavelength, and the same grid after every corner moves sideways by λ D: near the crest in the middle the squares shrink, and in the troughs at either side they grow.](images/grid-squeezed-at-the-crest.svg)

`OceanAssemble.comp.glsl`, whole:

```glsl
// Shaders/Ocean/OceanAssemble.comp.glsl - after the FFT: undo the centring,
// unpack the eight fields, and write the two maps the surface samples (section 9).
#version 450
#extension GL_GOOGLE_include_directive : require
#include "OceanTypes.h"
#include "Ocean.glsl"

layout(local_size_x = OCEAN_GROUP_SIZE, local_size_y = OCEAN_GROUP_SIZE) in;

layout(set = 0, binding = 1, rgba32f) uniform readonly  image2D spectrumA;
layout(set = 0, binding = 2, rgba32f) uniform readonly  image2D spectrumB;
layout(set = 0, binding = 3, rgba16f) uniform writeonly image2D displacementMap;
layout(set = 0, binding = 4, rgba16f) uniform writeonly image2D normalMap;

layout(push_constant) uniform PushConstants
{
    OceanParameters parameters;
};

// The maps are half floats, whose largest value is 65504. Past it the conversion is a GPU's choice, 65504 or
// infinity, and infinity minus infinity is no number. So anything larger is stored as 65504; a NaN fails the
// test and is stored as it is.
vec4 halfRange(vec4 value)
{
    return mix(value, sign(value) * 65504.0, greaterThan(abs(value), vec4(65504.0)));
}

void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    int   n     = imageSize(spectrumA).x;
    if (texel.x >= n || texel.y >= n) { return; }

    // Section 6's sign, then section 8's packing, read back out.
    float sign = centringSign(texel, parameters.flags);
    vec4  a    = sign * imageLoad(spectrumA, texel);   // dx, h, dz, slope x
    vec4  b    = sign * imageLoad(spectrumB, texel);   // slope z, d(dx)/dx, d(dz)/dz, d(dz)/dx

    float lambda = parameters.choppiness;
    vec3  displacement = vec3(lambda * a.x, a.y, lambda * a.z);

    // Up, tipped against each slope.
    vec3 normal = normalize(vec3(-a.w, 1.0, -b.x));

    // How a small square of the grid is stretched by the sideways move:
    // 1 unchanged, below 1 squeezed, below 0 folded over itself.
    float jacobian = (1.0 + lambda * b.y) * (1.0 + lambda * b.z) - (lambda * b.w) * (lambda * b.w);

    imageStore(displacementMap, texel, halfRange(vec4(displacement, 0.0)));
    imageStore(normalMap, texel, halfRange(vec4(normal, jacobian)));   // a unit normal is never changed
}
```

`halfRange` is for numbers that no slider of this page reaches. The maps have 16-bit
numbers, and the largest of them is 65,504. What a graphics card makes of a larger one is
its own affair, and one makes "infinite" of it. So here everything larger is stored as
65,504.

In the preview, after the normal:

```glsl
    case OCEAN_VIEW_JACOBIAN:
    {
        // Stretched orange, squeezed blue, foam white.
        float jacobian = imageLoad(normalMap, texel).w;
        color = jacobian < parameters.foamThreshold ? vec3(1.0) : signedColor(2.0 * (jacobian - 1.0));
        break;
    }
```

The setting, after `loopPeriod`; `PackParameters`, after `.loopPeriod`; and the slider,
after the clock:

```cpp
    float foamThreshold = 0.7f;             // a Jacobian below this is foam
```

```cpp
        .foamThreshold = m_settings.foamThreshold,
```

```cpp
        debug_panels::sliderFloat("Foam threshold", &settings.foamThreshold, -1.0f, 1.0f);
```

**One wave:** `J = 1 − λ A k cos(k x)`, and *A k* is 0.126. At a choppiness of 1 that is
0.87 at the crest and 1.13 in the trough. It gets down to 0.7 when λ · 0.126 = 0.3, so at a
choppiness of 2.39, and first at the crest.

**The transfer.** When λ *A k* is more than 1, so from 8 on. At a choppiness of 1 the wave
itself would need *A k* > 1: 16 m high above the middle, if it is 100 m long. No such wave
exists. Real waves break long before, and the choppiness only helps to pretend.

</details>

<a id="ocean-maps-checkpoint"></a>

### Checkpoint 15: foam

Build, and choose "Jacobian (white: foam)". Blue is squeezed, orange is stretched, and black
is as it was.

1. **Seed 0.** Drag **Choppiness** slowly from 0 to 2.5. The bands get stronger. Just before
   the end, at 2.39, thin white lines appear in the middle of the *blue* bands. Look at
   "Height": that is where the crests are. If they are in the troughs, a sign is wrong.
2. **Turn the wave.** In the line for seed 0 write `ivec2(n / 2, n / 2 + 3)`, for one run.
   Everything must be as before, but lying down: the wave runs downwards, and its foam comes
   at 2.39. In "Normal" it is the blue that changes now, and no longer the red. This tests
   all that has a z in it.
3. **Seed 1**, choppiness 1. There are white specks, on about a hundredth of the water.
   Compare a few with "Height". Nearly all of them lie on crests. *J* goes from about 0.5 to
   1.6 here, and nothing folds.
4. Choppiness 2: an eighth of the sea is white. At 2.5 a crest folds over here and there.
5. "Instead of the ocean" still brings the test wave of page 1, and "Skip the sign fix" the
   checkerboard.

<a id="one-height-mode-through-the-maps"></a>

<details>
<summary>Optional: read the numbers themselves</summary>

Colors are good for patterns, not for the third digit. [RenderDoc](34-Debugging.md) shows what is in an
image, texel by texel. Write `0.0f` for `.time` in `PackParameters`, for this only, and set
the seed to 0 and the choppiness to 1. Then every number follows from *A* = 2 and *k* = 2π /
100. In the first row:

| Texel | Turn of the wave | Height | *Dx* | Slope along x | *J* |
| --- | --- | --- | --- | --- | --- |
| (0, 0) | 0° | 2 | 0 | 0 | 0.874 |
| (64, 0) | 270° | 0 | 2 | 0.126 | 1 |
| (128, 0) | 180° | −2 | 0 | 0 | 1.126 |

The displacement map holds (*Dx*, height, *Dz*), and all that has to do with z is 0. The
normal is (0, 1, 0) at the first and the third, and (−0.125, 0.992, 0) at the second.
`m_spectrumA[0]` and `m_spectrumB[0]` hold the same numbers before the checkerboard is taken
off. In these three texels x + y is even, so there is nothing to take off. Expect small
differences in the third digit: these are 16-bit numbers.

</details>

Then take the two lines for seed 0 out of `OceanSpectrum.comp.glsl`. Now seed 0 is a sea
like any other.

<a id="ocean-parametric-normal"></a>

<details>
<summary>Optional: the normal of the water after it has moved</summary>

The normal map holds the normal of the heights alone. It does not know that the points move
sideways as well. With a choppiness above 0 the crests that you will draw are steeper than
it says. The exact normal can be had, and you have all that it takes.

A point (x, z) of the flat water goes to **P** = (x + λ*Dx*, *h*, z + λ*Dz*). Walk one step
along x, and one along z. The two directions in which **P** moves lie in the surface:

```text
Px = (1 + λ ∂Dx/∂x,  ∂h/∂x,  λ ∂Dz/∂x)
Pz = (λ ∂Dz/∂x,  ∂h/∂z,  1 + λ ∂Dz/∂z)
```

The normal is `cross(Pz, Px)`, normalized. Its y before that is *J*. For λ = 0 it is the
normal that you have. **Work it out** for `h = cos(0.5 x + π/3)` and
`Dx = −sin(0.5 x + π/3)` at x = 0, with λ = 1: it is (0.5, 0.866, 0), and the normal map
says (0.397, 0.918, 0). Where *J* is below 0 this normal points down, and that is right:
there you see the water from its other side.

**But do not write it into this map.** Chapter 30 lays three seas over each other and adds
up their slopes. It gets the slopes back out of this normal, by dividing by its y, and that
works only as long as they are the slopes of the heights. The exact normal of three seas
needs the sums of all five numbers, the two slopes and the three changes of *D*, and only
then the cross product. They would have to be kept in a map of their own. [PBRT](https://www.pbr-book.org/4ed/Geometry_and_Transformations/Interactions) explains
normals from two directions in the surface.

</details>

---

Next in this chapter: [Part 3 — The surface](FFTOceanSurface.md).
