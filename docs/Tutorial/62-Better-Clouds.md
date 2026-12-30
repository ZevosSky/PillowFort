# 62 — Better Clouds

**Chapter 62's pages:** **1. Sections 1 to 5 — Finer and firmer** · [2. Sections 6 to 9 —
Their shade](BetterCloudsTheirShade.md).

**Goal:** Chapter 28's clouds are soft, and they do not darken the ground. On this page they
get firm, torn edges, and you find out what that costs. On page 2 a cloud in front of the
sun takes the light away from the land. All of it is off until you switch it on, so every
picture that you had stays as it was.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, end of section 1 | One number, for one run | Two places in the sky, and a time |
| 2, in section 2 | A second noise, and two small functions | The clouds right above you |
| 3, end of section 2 | Three numbers in 32 bits, and two sliders | The old clouds. Then you move a slider |
| 4, in section 3 | A cube that is replaced while the program runs | The same clouds twice, and the time again |
| 5, end of section 3 | A list of places, as a function | The same picture. Then you change the weather |
| 6 to 11, [page 2](BetterCloudsTheirShade.md) | A map of the sunlight, and everybody who has to ask it | The sky from above, and then the ground |

**Form:** typed into your own program from its own text, as that program is at the end of
Chapter 28. One CPU test is supplied, with the stages 1 to 4.

**Vulkan idea:** an image that others read is changed piece by piece, and one day replaced
by another. (Page 2: one pass writes an image, and every surface reads it.)

**Read after:** [Chapter 28](28-Clouds.md), with its exit check passed. Afterwards go back to [its list
of where to go next](CloudsTheLightAndTheCost.md#where-to-go-next). You do not need [Chapter 60](60-Light-Rays-And-Fog.md). If you have typed it, its fog gets
a few lines at the end of page 2.

**ROADMAP:** step 21+ — a refinement of the sky that every demo shares.

**Module:** `pf::vulkan_graphics`: Chapter 28's `Clouds` and `CloudSettings`, and one new
header for C++ and GLSL.

**Prerequisites** for this page (page 2 has its own):

- Chapter 28, [section 9](CloudsShape.md#9-the-density): the density, the edges, and the footprint that chooses a mip
  level. [Section 11](CloudsTheLightAndTheCost.md#11-light-that-scattered-more-than-once): the octaves. [Section 13](CloudsTheLightAndTheCost.md#13-time-slicing-and-the-running-average): one face in each frame, and when the
  average starts anew.
- [Chapter 23, section 2](23-The-Sky.md#2-cube-maps-six-faces-one-direction): the table of the six faces.
- [Chapter 20, section 4](20-Compute-Fundamentals.md#4-storage-images): `AllocatedImage` and `destroyImage`.
- [Chapter 8, section 6](08-Resources-And-Descriptors.md#6-descriptor-sets): when a descriptor set may be changed.
- [Chapter 1, section 3](01-Environment-And-Build.md#3-the-corrected-workspace): the block in `premake5.lua` for supplied tests.

## Where this page's code goes

| File | What happens there |
| --- | --- |
| **New:** `Shaders/Include/CloudMath.h` | Sections 2 and 3: arithmetic for both languages |
| `Shaders/Clouds/CloudMarch.comp.glsl` | Sections 2 and 3: the density, and where a texel looks |
| `Shaders/Include/CloudTypes.h` | Sections 1 to 3: sizes and comments |
| `CloudSettings.h`, `CloudSettings.cpp` | Sections 2 and 3: three settings, three rows |
| `Clouds.h`, `Clouds.cpp` | Section 2: one line. Section 3: the cube |
| `premake5.lua`, `Tests/TutorialHarness/CloudShadeTests.cpp` | Section 2: the supplied test. Section 3 raises its stage |

`premake5.lua` is in the top folder, beside `GenerateProjects.bat`. The other files without
a folder are in `Source/PillowFort/VulkanGraphics/`. Sections 4 and 5 are without typing.

<a id="every-start"></a>

### After each start on this page

The scene is Chapter 17's:

```powershell
& .\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe --demo USD --scene ShadowTest.usda
```

The program forgets its settings when it ends. So do these three things after **each**
start:

1. In the window "Tone mapping" open **Sky**, and set **Mode** to "Sun sky".
2. Under **Shape and wind**, Ctrl+click **Wind (m/s)** and type 0. Without wind each start
   shows the same clouds at the same place, and you can compare two builds.
3. In the window "Camera" choose **Fly**. Hold the right mouse button to look around.

Leave **Coverage** at 0.5. The sun of this scene is a light of its own, 35° up, behind you
and to the right. The viewer's sliders **Azimuth** and **Elevation** do not move it.

---

## 1. Who blurs the clouds?

Start, and look straight up: hold the right button, and push the mouse away from you until
the view stops. Then look straight ahead, so that the horizon is in the middle of the
picture. A third of the way from there to the upper edge is about 10°. Look at the clouds
there. They are soft in both places. Take a screenshot of each.

Two things can blur a cloud. The cube around you has texels, 2/256 of the distance wide. And
the noise that eats the edges has texels, too: it repeats every 700 m, and one repeat is 32
texels long. The coarser of the two hides what the other one could show.

**Work it out:** how wide are the two for a cloud straight up, 1,500 m away? And 10° above
the horizon, where your line of sight meets the layer after 8,600 m? At which distance are
they equal?

<details>
<summary>Check your answer</summary>

The texels of the noise are 700 / 32 = 21.9 m wide, everywhere.

| Where | Distance | A texel of the cube | The coarser one |
| --- | --- | --- | --- |
| Straight up | 1,500 m | 11.7 m | the noise |
| About 32° up | 2,800 m | 21.9 m | both |
| 10° up | 8,600 m | 67 m | the cube |

They are equal at 21.9 × 128 = 2,800 m, for 2/256 is 1/128. So right above you the clouds
blur themselves, and far away the cube blurs them.

</details>

Now try it. In `CloudTypes.h`, for this one run:

```c
#define CLOUD_FACE_SIZE    512   /* each face of the cloud cube, 512 x 512 */
```

Everything takes the size from this one line, so nothing else has to change.

### Checkpoint 1: one line, two places

**Predict** before you build: at which of the two places will the clouds be sharper? And how
much longer will the march take?

<a id="read-the-time"></a>

You need a time to compare with, so first take it from the program that is still running.

- Under **Cost** set **Faces per frame** to 6. With one face in each frame the number jumps,
  because the six do not have the same work.
- In the window "Frame" set **Present mode** to `VK_PRESENT_MODE_IMMEDIATE_KHR`. A card that
  waits for the screen slows down, and then its times say little.
- Close the header **Sky**. The line with `march ... ms` stays, at the end of the window.
  Watch it for some seconds, and write down the smallest number. (In a Debug build the card
  often waits for the processor. Then it slows down, too, and the same work takes longer.)

The whole chapter reads a time in this way. Then close the program, build, and look at both
places and at the time again.

<details>
<summary>Check your answer</summary>

Far away the clouds are clearly sharper. A texel there is 34 m wide now, and it was 67.
Straight up you find hardly a difference: the cube could show 6 m now, but the clouds have
nothing to show that is finer than 22 m.

![Four pieces of sky, enlarged. Above, straight up, with faces of 256 on the left and of 512 on the right: the same soft cloud twice. Below, low over the ground: on the right the edge has more shapes, and there are small clouds that the left one does not show.](images/62-who-blurs.png)

There are four times as many texels, so there is four times the work. The smallest numbers
show nearly that. On a laptop with an RTX 4060 they were 0.8 ms before, and 2.9 ms now.

</details>

**Take the line back to 256.** First the clouds need finer edges. Then a finer cube can show them.

---

## 2. Finer and firmer

### Finer

The cheapest finer noise is the one that you have. Read the same image a second time, and
let it repeat every 163 m in place of 700. Then its texels are 163 / 32 = 5.1 m wide.

(It is not 175, a quarter of 700: then a large blob would always have the same small ones on
it.)

Near the end of `cloudDensity`, in `CloudMarch.comp.glsl`, three lines read this noise, from
`detailLod` to `wisps`. You need them twice now.

**Write it:** this function gives back `wisps`, for noise that repeats every `scale` metres.
What else in the three lines depends on that width?

```glsl
float wispsAt(vec3 p, float scale, float footprint)
```

It goes above `cloudDensity`, and above the comment of that function.

<details>
<summary>Check your function</summary>

```glsl
// Chapter 62 section 2: the small Worley noise that eats the edges, 0 to 1. One repeat of it is `scale` metres wide. A
// smaller repeat has smaller texels, so each scale has a mip level of its own (Chapter 28 section 9).
float wispsAt(vec3 p, float scale, float footprint)
{
    float texel = scale / float(CLOUD_DETAIL_SIZE);
    float lod   = log2(max(footprint / texel, 1.0));
    vec3  noise = textureLod(detailVolume, (p - 1.5 * windOffset()) / scale, lod).rgb;
    return noise.r * 0.625 + noise.g * 0.25 + noise.b * 0.125;
}
```

</details>

### Firmer

At the rim of a cloud the density climbs from 0 to 1. That takes many metres, all of them
thin fog. That looks soft, too.

**Work it out:** say the density climbs from 0 to 1 within 90 m. You want it to take 30 m.
Where there is no cloud now, there shall be none afterwards. What do you do with the
density? And which density is a full cloud then?

<details>
<summary>Check your answer</summary>

Multiply it by 3, and cut it off at 1. What was 0 stays 0, so the cloud gets no larger. A
density of 1/3 is full now, and it was reached after 30 m.

</details>

**In `CloudMarch.comp.glsl`** these take the place of the line of `DETAIL_TEXEL`:

```glsl
// Chapter 62 section 2: the detail volume once more, smaller. 163 and 700 have no common factor: the two repeat together only after 114 km.
const float FINE_SCALE = 163.0;
const float FINE_SHARE = 0.3;   // for now
const float FIRMNESS   = 3.0;   // for now
```

Below `wispsAt`:

```glsl
// Chapter 62 section 2: a firmer cloud is full sooner, so its rim is thinner.
float firm(float density)
{
    return min(density * FIRMNESS, 1.0);
}
```

`cloudDensity` has four `return`s. The first two answer 0 and 1, before any noise is read,
and they stay. The third and the fourth get `firm`. The third is the line that returns
early:

```glsl
    if (!withDetail || density <= 0.0) { return firm(density); }
```

At the very end, these take the place of the three lines and of the last `return`. Some of
the wisps come from the smaller noise now:

```glsl
    float wisps = wispsAt(p, DETAIL_SCALE, footprint);
    // Chapter 62 section 2: a share of them from the same noise at a quarter of the size.
    wisps = mix(wisps, wispsAt(p, FINE_SCALE, footprint), FINE_SHARE);
    return firm(remap01(density, (1.0 - wisps) * clouds.erosion, 1.0));
```

**Predict:** the early `return` has `firm` now, too. Which walk ends there, the one from your
eye or the one toward the sun? And what will the larger density do to the undersides of the
clouds?

### Checkpoint 2: look up

Build, start, and look straight up. Compare it with your first screenshot. (The grain is
another one after each start. The clouds are the same.) **Look first:** what has happened to
the edges, and what to the grey below?

<details>
<summary>What you see, and why</summary>

The edges are torn, and they are firmer. There is less of the thin fog around each cloud.

![The same cloud twice, seen from below. On the left, as in Chapter 28, it is round and soft. On the right it has a firm, torn edge, and its body is darker.](images/62-edges.png)

And the undersides are darker. The walk toward the sun ends at the early `return`. It meets
three times as much cloud in every thin place, so less sunlight gets down to the base.

</details>

**Work it out:** which level of the small noise does the march read, straight up? What does
that tell you about section 1's question?

<details>
<summary>Check your answer</summary>

log2(11.7 / 5.1) = 1.2. So it reads the noise a little blurred, on purpose: a texel of the cube is
more than twice as wide as one of the noise. From now on the cube blurs the clouds right
above you as well.

</details>

Before you go back to the cube, two things are missing. You cannot try another number
without a build, and Chapter 28's clouds are gone.

### Two more numbers, and no room

So the two numbers have to come from the panel, through the push constants. But that block
has 128 bytes, and Chapter 28 has filled them all.

**Work it out:** look through `CloudMarchParameters`. Which of its numbers need only a few
of their 32 bits? The two new ones can move in with one of those. The share runs from 0 to 1,
and the firmness from 1 to 8. How many bits does each of them need, if steps of 1/255 and of
1/16 are fine enough? And what should these 32 bits be, read as one number, when both of them
are switched off? (Such a piece of 32 bits is called a **word**.)

<details>
<summary>Check your answer</summary>

All the whole numbers at the end are small: `face`, `steps`, `lightSteps`, `octaves` and
`debugView`. (`frame` is not: it counts on.) So is `uniformLayer`, and it is the best one: a
switch, 0 or 1, and one bit is enough for that.

255 steps are 8 bits. From 1 to 8 there are 7 × 16 = 112 steps. They need 7 bits, if a
firmness of 1 is step 0. (In the listing they get 8, like the share.)

Switched off, the word should be the old one, 0 or 1. Then the shader gets exactly what it
got before.

</details>

C++ packs the word, and the shader takes it apart. If they disagree about a single bit,
nobody tells you. So both sides stand in one file, for both languages. **This is
`Shaders/Include/CloudMath.h`:**

```c
/* Shaders/Include/CloudMath.h - Chapter 62: the clouds' arithmetic that both languages need, one text for GLSL and C++. */
#ifndef PF_CLOUD_MATH_H
#define PF_CLOUD_MATH_H

#include "CloudTypes.h"   /* CLOUD_* sizes; vec2, uint */

#ifdef __cplusplus
    #define PF_CLOUD_FUNCTION inline
    namespace pf::shared {
#else
    #define PF_CLOUD_FUNCTION
#endif

/* Section 2: three numbers in one word: the old switch of the uniform layer, the share of the finer wisps (bits 8 to 15, in
   255ths) and the firmness less 1 (bits 16 to 23, in 16ths). A share of 0 and a firmness of 1 add nothing to it. */
PF_CLOUD_FUNCTION uint cloudLayerWord(uint uniformLayer, float fineShare, float firmness)
{
    return uniformLayer | (uint(fineShare * 255.0f + 0.5f) << 8) | (uint((firmness - 1.0f) * 16.0f + 0.5f) << 16);
}

PF_CLOUD_FUNCTION float cloudFineShare(uint word)
{
    return float((word >> 8) & 255u) / 255.0f;
}

PF_CLOUD_FUNCTION float cloudFirmness(uint word)
{
    return 1.0f + float((word >> 16) & 255u) / 16.0f;
}

#ifdef __cplusplus
    }
#endif

#endif
```

**Work it out** by hand: **Uniform layer** is ticked, the share is 0.25, and the firmness is
3. Which number is the word? And what do the two functions give back?

<details>
<summary>Check your answer</summary>

0.25 × 255 = 63.75, and the 0.5 rounds that to 64. (3 − 1) × 16 = 32. So the word is 1 + 64
× 256 + 32 × 65,536 = 2,113,537. Back come 64/255 = 0.251, and exactly 3.

</details>

<a id="the-supplied-test"></a>

**You can test this file right away.** `Tests/TutorialHarness/CloudShadeTests.cpp` is on the
`start` branch, at stage 0. It tries every pair of numbers that the word can hold. In
`premake5.lua`, directly under the line `if _OPTIONS["tutorial-tests"] then`, add:

```lua
    project "TutorialCloudShadeTests"   -- Chapter 62: the clouds' arithmetic, on the CPU
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/CloudShadeTests.cpp" }
```

Near the top of the test set its stage:

```cpp
#define PF_TEST_STAGE 1   // raised in sections 2, 3, 6 and 7 of Chapter 62
```

Then generate, build the test, and run it:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Debug /p:Platform=x64 /t:TutorialCloudShadeTests
if ($LASTEXITCODE -ne 0) { throw 'The test build failed.' }
& .\Build\Artifacts\Debug\TutorialCloudShadeTests\TutorialCloudShadeTests.exe
```

The last line should begin with `PASS: better clouds, stage 1`. A line with `FAIL:` says
what was expected, and what came.

Do not skip `GenerateProjects.bat`, even if you leave the test out. It writes down which
headers the shaders include, and `CloudMath.h` is new. If you skip it, the build does not
notice when you change that file later, and the shaders stay as they were.

### From the panel to the shader

In `CloudSettings.h`, below `erosion`:

```cpp
    // Chapter 62 section 2: finer, firmer edges. As they stand here, the clouds are Chapter 28's.
    float fineShare       = 0.0f;      // 0..1: how much of the edges' noise is the finer one
    float firmness        = 1.0f;      // 1..8: how much sooner a cloud is full, so how much thinner its rim
```

and their rows in `CloudSettings.cpp`, below the one for **Erosion**:

```cpp
        changed |= pf::debug_panels::sliderFloat("Fine wisps", &settings.fineShare, 0.0f, 1.0f, "%.2f", clampInput);   // Chapter 62
        changed |= pf::debug_panels::sliderFloat("Firmness", &settings.firmness, 1.0f, 8.0f, "%.1f", clampInput);
```

In `Clouds.h` this include takes the place of the one of `CloudTypes.h`:

```cpp
#include "CloudMath.h"    // Chapter 62; with it CloudTypes.h: CLOUD_* sizes, CloudMarchParameters
```

In `MarchParameters` in `Clouds.cpp`, the word takes the place of the line of
`.uniformLayer`:

```cpp
        // Chapter 62 section 2: the block is full, so two more numbers ride in this word.
        .uniformLayer  = shared::cloudLayerWord(settings.uniformLayer ? 1u : 0u, std::clamp(settings.fineShare, 0.0f, 1.0f),
                                                std::clamp(settings.firmness, 1.0f, 8.0f)),
```

and in `CloudTypes.h` the comment follows:

```c
    uint  uniformLayer;    /*  60  density 1 everywhere in the layer, the test of section 5; and two numbers of Chapter 62 (cloudLayerWord) */
```

**The shader.** Its include changes in the same way:

```glsl
#include "CloudMath.h"    // Chapter 62; with it CloudTypes.h: CloudMarchParameters, CLOUD_*
```

Take out the two lines that say "for now". `firm` asks the word:

```glsl
// Chapter 62 section 2: a firmer cloud is full sooner, so its rim is thinner. At 1 the density goes through untouched.
float firm(float density)
{
    float firmness = cloudFirmness(clouds.uniformLayer);
    return firmness > 1.0 ? min(density * firmness, 1.0) : density;
}
```

and so does the end of `cloudDensity`. This takes the place of the line with `mix`, and of
the comment above it:

```glsl
    // Chapter 62 section 2: a share of them from the same noise at a quarter of the size.
    float share = cloudFineShare(clouds.uniformLayer);
    if (share > 0.0) { wisps = mix(wisps, wispsAt(p, FINE_SCALE, footprint), share); }
```

### Checkpoint 3: move a slider

Build everything, and start. **Look first** before you touch the new sliders: these should
be Chapter 28's clouds, as in your first screenshot. Then open **Shape and wind**, and drag
**Firmness** slowly to the right. Stop as soon as something happens.

<details>
<summary>What you see</summary>

With the first step of the slider a grey lid closes, from one side of the sky to the other.
Only right above the horizon does it get thin.

![The pillars and the ball on sunny ground. Above them is one even, dark grey ceiling, from side to side. Only over the horizon a narrow strip of sky is left.](images/62-lid.png)

</details>

**Work it out:** where have you seen such a lid before? Which line of the shader reads the
word as if nothing had happened to it? Repair that one line.

<details>
<summary>Check your answer</summary>

It is Chapter 28's slab, the one of **Uniform layer**. The line in `cloudDensity` asks
whether the word is anything but 0, and with a firmness of 1.1 it is already 131,072. So there is
full cloud at every point between 1,500 and 4,000 m. It should ask for its own bit:

```glsl
    if ((clouds.uniformLayer & 1u) != 0u) { return 1.0; }   // section 5: a slab with a known answer
```

No compiler could tell you. For it, the word is a number like any other.

</details>

Build once more. Now both sliders work, and **Uniform layer** still makes its slab. Look
straight up, and try:

- **Fine wisps** at 0.3 and **Firmness** at 3. These are the numbers of checkpoint 2, and
  the chapter goes on with them.
- **Fine wisps** at 0.6. What is wrong with these edges?

<details>
<summary>Check your answer</summary>

They look like a fringe, and thin clouds have fallen into many small dots. The small noise
eats so much that it no longer frays a cloud. It cuts it up.

![The edge of the same cloud twice. On the left, with 0.3, it is torn. On the right, with 0.6, it is a fringe, and a crowd of small dots floats beside it.](images/62-fringe.png)

</details>

---

## 3. A size to choose

Now the clouds have something finer to show, and the cube blurs it. With faces of 512 a
texel straight up is 5.9 m wide, and that fits the new noise. But it costs four times as
much, and not every graphics card can pay that. So the size becomes a box on the panel.

**Work it out:** until now the compiler put the size in everywhere. So search `Clouds.cpp`
and the shader for `CLOUD_FACE_SIZE`. Who needs to know the size? And how does the shader
get to know it, when the 128 bytes are full?

<details>
<summary>Check your answer</summary>

The image, when it is made. The dispatch, for its number of groups. In the shader the
footprint, the direction of a texel, and its random number. And the first `return` in
`main`, for texels outside of the face. That one can go: 256 and 512 are both multiples of
8, so no group reaches over the edge.

The shader can ask the image: `imageSize(cloudCube)`, as the shaders of the noise do. (One more
bit in the word would do, too. But a bit can be wrong, and the image always knows its size.)

</details>

### The shader

In `CloudTypes.h`, below `CLOUD_FACE_SIZE`:

```c
#define CLOUD_FACE_FINE    512   /* Chapter 62 section 3: the same, finer */
```

In `CloudMarch.comp.glsl` the constant `TEXEL_ANGLE` goes. A function takes its place, above
the comment that begins with `// Section 6: how far toward the sun`:

```glsl
// Section 9: the angle one texel spans at a face's centre, in radians: a face is 2 units wide seen from 1 unit away. Chapter 62
// section 3: not 2.0 / size, for a division by a number known only at run time may be off in its last bits. The compiler works
// these two out exactly, so the coarse cube's pictures stay what they were.
float texelAngle()
{
    return imageSize(cloudCube).x == CLOUD_FACE_SIZE ? 2.0 / float(CLOUD_FACE_SIZE) : 2.0 / float(CLOUD_FACE_FINE);
}
```

`marchClouds` asks it once, above the line of `cosAngle`, and uses it in the loop:

```glsl
    float angle    = texelAngle();
```

```glsl
        float footprint = t * angle;   // section 9: how wide this texel is, out here
```

The last line of `debugView`:

```glsl
    return vec4(vec3(cloudDensity(p, true, t * texelAngle())), 1.0);
```

And the beginning of `main`, down to the end of the statement with `seedRandom`.
(`cubeTexelDirection` wants a place on the face from 0 to 1. There a texel is only half as
wide as `texelAngle` says.)

```glsl
    uint  size      = uint(imageSize(cloudCube).x);   // Chapter 62 section 3: a multiple of the group's 8, so no texel is outside
    float width     = 0.5 * texelAngle();             // 1 / size: one texel, on a face that is 1 wide
    ivec2 texel     = ivec2(gl_GlobalInvocationID.xy);
    uint  face      = (clouds.face + gl_GlobalInvocationID.z) % 6u;   // z counts this frame's faces
    vec3  direction = cubeTexelDirection(face, (vec2(texel) + 0.5) * width);

    // Section 3: a different jitter for every texel and every update.
    uint random = seedRandom(uint(texel.y) * size + uint(texel.x) + face * size * size, clouds.frame);
```

### The cube

In `CloudSettings.h`, above `facesPerFrame`, and in `CloudSettings.cpp`, below **Light
steps**:

```cpp
    bool  fineCube        = false;     // Chapter 62 section 3: faces of 512 x 512 texels instead of 256 x 256
```

```cpp
        changed |= ImGui::Checkbox("Fine cube", &settings.fineCube);   // Chapter 62
```

`Clouds` needs three functions for it. In `Clouds.h` they stand in place of `CreateCube`:

```cpp
    InitializationResult CreateCube(uint32_t size, AllocatedImage& cube);   // section 4; Chapter 62 section 3
    void                 UseCube(const AllocatedImage& cube, uint32_t size);   // Chapter 62 section 3
    void                 ChangeCube(bool fine);                                // Chapter 62 section 3
```

and below `m_cubeView`:

```cpp
    uint32_t      m_faceSize       = CLOUD_FACE_SIZE;  // Chapter 62 section 3: or CLOUD_FACE_FINE
    bool          m_fineCube       = false;            // what the settings last asked for
```

<a id="ch62-change-cube"></a>

### Attempt CH62-change-cube: another cube, while the old one is in use

Write `ChangeCube`, below `CreateCube` in `Clouds.cpp`. `Update` will call it when the box
and `m_fineCube` do not agree, before anything in this frame has named the cube. This is
what you have:

- `CreateCube(size, cube)` makes an image with its view, clears it, and leaves it readable.
  When it fails, `cube` may hold a part of it, and that is yours to destroy.
- `UseCube(cube, size)` puts the three handles into `m_cube`, `m_cubeAllocation` and
  `m_cubeView`, and writes both descriptor sets that name the cube. You type it below.
- `destroyImage(m_context, image)`, and `vkDeviceWaitIdle`.
- The fine size is `CLOUD_FACE_FINE`, the other one `CLOUD_FACE_SIZE`.

`ChangeCube` returns nothing: a failure goes to the log, with
`Log::error(result.message())`.

First put the steps in order, on paper. Then think of a card that has no memory left, so
that `CreateCube` fails. What is in the sky after that? And how often is it tried again?

**Acceptance:** checkpoint 4. Tick **Fine cube** and untick it, five times, while the
program runs. The clouds come back each time, and the log is silent, also when you close the
window. On paper: after a failure the sky still has its clouds.

**Transfer:** `CubeView()` is there for the sea of Chapter 30, which mirrors the clouds. The
sea will write that view into a descriptor set of its own, once. What goes wrong when
somebody ticks the box? What would the clouds have to tell the sea?

<details>
<summary>Hint 1: who uses the old cube?</summary>

The frame before may still be on its way. It draws the old cube, through a descriptor set.
Neither of the two may be touched until it is done. (Do you have Chapter 63's queue? It can
keep the old cube until then. But it does not help with the set.)

</details>

<details>
<summary>Hint 2: who names it?</summary>

The two descriptor sets name the view of the old cube until `UseCube` has written them. A set
may name a view that is gone, but then nobody may use it. So what has to be done before the
next dispatch and the next draw?

</details>

<details>
<summary>Hint 3: when it fails</summary>

If the old cube is gone before the new one is there, a failure leaves you with none. For a
moment there have to be two. And if `m_fineCube` keeps its old value after a failure,
`Update` sees the same difference in the next frame.

</details>

<details>
<summary>Worked solution: wait, make, use, destroy</summary>

```cpp
// Chapter 62 section 3: a cube of the other size. The new one is made before the old one goes, so a failure leaves the
// clouds as they were.
void Clouds::ChangeCube(bool fine)
{
    m_fineCube = fine;   // also if it fails below, or it would be tried again in every frame
    if (vkDeviceWaitIdle(m_context.device) != VK_SUCCESS)   // the last frame may still use the old cube, and both sets that UseCube writes
    {
        Log::error("vkDeviceWaitIdle before changing the cloud cube failed.");
        return;
    }

    const uint32_t size = fine ? CLOUD_FACE_FINE : CLOUD_FACE_SIZE;
    AllocatedImage cube;
    if (auto result = CreateCube(size, cube); !result)
    {
        destroyImage(m_context, cube);   // whatever was made of it
        Log::error(result.message());
        return;
    }
    AllocatedImage old{ m_cube, m_cubeAllocation, m_cubeView };
    UseCube(cube, size);
    destroyImage(m_context, old);   // last: until UseCube, the sets named it
}
```

After a failure the old cube is still there, with its clouds, and the log has one line.
Nothing is tried again until somebody touches the box, because `m_fineCube` holds what was
asked for.

| Another order | What happens |
| --- | --- |
| Without the wait | You notice nothing, and the validation layer is silent. But that is luck: `CreateCube` clears the new cube with `immediateSubmit`, and that waits until the card has done all its work. If it did not, `UseCube` would write into a set that the frame before still reads |
| The old cube goes first | You notice nothing, until `CreateCube` fails for the first time. Then the march writes into an image that is gone |
| Without `UseCube` | The members and both sets still name the old cube, and it is gone. The validation layer complains at the first barrier in `Update`, at the dispatch and at the draw. (Do not try this one. The card would work with memory that is no longer the cube's, and the next tick destroys the old cube a second time.) |

The barrier then has an `Invalid VkImage Object`, and the other two use an image view "that is
invalid or has been destroyed".

**The transfer.** The sea's set would name a view that is destroyed. The sea has to learn
that there is another cube. It cannot compare the views: a new view may get the same number
as one that is gone. A counter of the cubes that were made is safe. Page 2 has the lines for
it, for when you get to the sea.

</details>

**`CreateCube`** gets a new head:

```cpp
// Chapter 62 section 3: of either size. What was made of a cube that fails is the caller's to destroy.
InitializationResult Clouds::CreateCube(uint32_t size, AllocatedImage& cube)
```

In its body four names change, everywhere:

| Was | Is now |
| --- | --- |
| `CLOUD_FACE_SIZE` | `size` |
| `m_cube` | `cube.image` |
| `m_cubeAllocation` | `cube.allocation` |
| `m_cubeView` | `cube.view` |

The compiler does not help you here: `m_cube` is still a member, and a line that you have
missed builds without a word.

**`UseCube`** goes below it. The two writes are those of `CreateDescriptors`:

```cpp
// Chapter 62 section 3: this cube is the clouds' from now on: the one that the march writes and the draw reads.
void Clouds::UseCube(const AllocatedImage& cube, uint32_t size)
{
    m_cube           = cube.image;
    m_cubeAllocation = cube.allocation;
    m_cubeView       = cube.view;
    m_faceSize       = size;
    m_nextFace       = 0;
    m_freshFaces     = 6;   // nothing in it yet

    // The march writes the faces in GENERAL; the draw reads in SHADER_READ_ONLY_OPTIMAL, the layouts the
    // barriers in Update put the cube in.
    const VkDescriptorImageInfo faces{ .imageView = m_cubeView, .imageLayout = VK_IMAGE_LAYOUT_GENERAL };
    const VkDescriptorImageInfo drawn{ .sampler = m_skySampler, .imageView = m_cubeView,
                                       .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    const VkWriteDescriptorSet writes[] = {
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_marchSet, .dstBinding = 0,
          .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &faces },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_drawSet, .dstBinding = 0,
          .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &drawn },
    };
    vkUpdateDescriptorSets(m_context.device, 2, writes, 0, nullptr);
}
```

So `CreateDescriptors` keeps only the one for the sky. This takes the place of everything
from the comment `// The march writes the faces in GENERAL` down to
`vkUpdateDescriptorSets`, both included:

```cpp
    // The sky never changes. The cube comes with UseCube, the noise with CreateNoise.
    const VkDescriptorImageInfo sky{ .sampler = m_skySampler, .imageView = m_skyCube,
                                     .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    const VkWriteDescriptorSet write{ .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_marchSet, .dstBinding = 4,
                                      .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &sky };
    vkUpdateDescriptorSets(m_context.device, 1, &write, 0, nullptr);
```

In `Initialize` the sets now come before the cube, because `UseCube` writes into them. In
place of the lines of `CreateCube` and `CreateDescriptors`:

```cpp
    if (auto result = CreateDescriptors(); !result)   { return result; }   // section 4
    AllocatedImage cube;
    if (auto result = CreateCube(CLOUD_FACE_SIZE, cube); !result)          // section 4
    {
        destroyImage(m_context, cube);   // whatever was made of it
        return result;
    }
    UseCube(cube, CLOUD_FACE_SIZE);                                        // Chapter 62 section 3
```

and further up, below `m_freshFaces = 6;`:

```cpp
    m_fineCube = false;
```

In `Update`, add the call below `m_on = true;`. Further down, the dispatch takes its size from
`m_faceSize` now:

```cpp
    if (settings.fineCube != m_fineCube) { ChangeCube(settings.fineCube); }   // Chapter 62 section 3: before anything below names the cube
```

```cpp
    vkCmdDispatch(commandBuffer, groupCount(m_faceSize, GROUP), groupCount(m_faceSize, GROUP), faces);
```

> **Memory:** a texel takes 8 bytes. The coarse cube has 3 MiB, and the fine one 12. While
> `ChangeCube` runs, both are there.

### Checkpoint 4: tick, and look at the time

Build, start, and set **Fine wisps** to 0.3 and **Firmness** to 3. Do what the attempt asks
for.

**Predict:** where will you see the fine cube best, straight up or closer to the horizon?
(Section 1 has a table for that.) Then look at both, with the box ticked and without it:
straight up, and about 20° above the horizon. For that, turn the view of the start up until
the horizon stands in the lower half of the picture.

Then read the time as at checkpoint 1, without the box and with it.

<details>
<summary>Check your answer</summary>

Closer to the horizon. At 20° the clouds are 4.4 km away. There a texel of the coarse cube is
34 m wide, and that hides a part even of the large noise, whose texels have 22 m. The fine
cube has 17 m there. So the edges have more shape, and there are small clouds that you could
not see before.

![A cloud about 20° above the horizon, twice. On the left, without Fine cube, its edges are soft. On the right, with it, they have small bulges and corners, and beside the cloud floats a tiny one that is only a pale spot on the left.](images/62-cube-low.png)

Straight up the edges are a little finer, too, but you have to look for it. The march reads
the small noise nearly as sharp as it is now: log2(5.9 / 5.1) = 0.2, and it was 1.2. But only
0.3 of the wisps come from that noise.

With one face in each frame, parts of the sky are empty for a moment after each tick: the
new cube is filled face by face.

The march takes more than twice as long: 0.8 ms without the box, and 1.9 ms with it. (At
checkpoint 1 a cube of this size took 2.9 ms. In a Debug build the card is often not at full
speed, so no two runs are alike. In a Release build it is 0.6 and 2.1 ms, nearly four times.)

Without the box it is as fast as at checkpoint 1. So the finer noise and the firm edges cost
next to nothing. What costs is the cube.

</details>

### In pieces

One line of sight goes through each texel. So the frame that marches the upper face now has
262,144 lines of sight at once. On your card you may not notice it. On a slower one, this
frame can take so long that the picture stops for a moment. So take smaller pieces, as large
as a face of the coarse cube: 256 × 256 texels. Such a piece is called a **tile**.

**Work it out:** the six fine faces have 1,572,864 texels. How many of them look up? How
many tiles do you need for the clouds, then, and on which faces do they lie?

<details>
<summary>Check your answer</summary>

Half of them, 786,432. The face that looks up counts whole, the one that looks down not at
all, and the four sides by half. A tile has 65,536 texels, so it takes 12: four on the top
face, and two on each side.

</details>

`CloudMath.h` needs a type for a place on a face. Below the line with
`namespace pf::shared`:

```c
    using ivec3 = glm::ivec3;
```

and below `cloudFirmness`:

```c
/* Section 3: how many tiles of CLOUD_FACE_SIZE texels a cube of this size is marched in. The coarse one: its six faces. */
PF_CLOUD_FUNCTION uint cloudTileCount(uint faceSize)
{
    return faceSize == CLOUD_FACE_SIZE ? 6u : 12u;
}
```

<a id="ch62-cloud-tile"></a>

### Attempt CH62-cloud-tile: where does a tile begin?

Write this function, below `cloudTileCount`:

```c
PF_CLOUD_FUNCTION ivec3 cloudTile(uint tile, uint faceSize)
```

It returns the first texel of a tile, the one with the smallest `x` and the smallest `y`. In
`z` it returns the layer of the face. The order of the tiles is fixed, because the test asks
for it:

- **The coarse cube** (`faceSize` is `CLOUD_FACE_SIZE`): tile 0 to 5 are the faces 0 to 5,
  whole.
- **The fine cube:** tile 0 to 3 are the quarters of the face that looks up. The row with
  the smaller `y` comes first, and in each row the smaller `x`.
- Tile 4 to 11 are the sides +X, −X, +Z and −Z, in this order. Each has two, and the smaller
  `x` comes first.

**Which half of a side looks up?** That you find out. The table of the faces is in [Chapter
23, section 2](23-The-Sky.md#2-cube-maps-six-faces-one-direction).

**Acceptance:** set the test's stage to 2, build it, and run it. It counts for every texel
that looks up how many tiles cover it. The answer has to be one. And at checkpoint 5
there are clouds above you and on all four sides.

**Transfer:** somebody wants faces of 1,024. How many tiles of the same size would that
take? How long is a round, with one tile in each frame, at 60 frames a second?

<details>
<summary>Hint 1: up and down on a side</summary>

On all four sides the rows grow toward −Y. So where is row 0?

</details>

<details>
<summary>Hint 2: left and right, from a number</summary>

`tile & 1` is 0, 1, 0, 1. `tile >> 1` is 0, 0, 1, 1. Both are counted in tiles, and you need
texels.

</details>

<details>
<summary>Hint 3: the sides are not in a row</summary>

For the tiles from 4 on, `(tile - 4) >> 1` counts the sides: 0, 1, 2, 3. Their layers are 0,
1, 4 and 5.

</details>

<details>
<summary>Worked solution: four on top, two on each side</summary>

```c
/* Where a tile begins: x and y in texels, z the face. In the fine cube tiles 0 to 3 are the four quarters of the top face, and
   4 to 11 the upper two of each side face. Row 0 is the top of a side face, and no cloud is ever seen below the horizon. */
PF_CLOUD_FUNCTION ivec3 cloudTile(uint tile, uint faceSize)
{
    int t = int(tile);
    if (faceSize == CLOUD_FACE_SIZE) { return ivec3(0, 0, t); }
    if (t < 4) { return ivec3((t & 1) * CLOUD_FACE_SIZE, (t >> 1) * CLOUD_FACE_SIZE, 2); }   /* 2 is +Y */
    int side = (t - 4) >> 1;
    return ivec3((t & 1) * CLOUD_FACE_SIZE, 0, side < 2 ? side : side + 2);                  /* +X, -X, +Z, -Z are 0, 1, 4, 5 */
}
```

Row 0 is the upper edge of a side, so the tiles of the sides begin at `y` = 0. Tile 8 is (0,
0, 4), the left one of +Z.

**The transfer.** Three faces' worth of texels look up: 3 × 1,048,576. That is 48 tiles, and
a round takes 0.8 seconds.

</details>

**The shader** goes on from the tile, and no longer from the face. In place of the same
lines at the beginning of `main`:

```glsl
    // Chapter 62 section 3: z counts this frame's tiles, on from clouds.face. A tile of the coarse cube is a whole face.
    uint  size      = uint(imageSize(cloudCube).x);
    float width     = 0.5 * texelAngle();   // 1 / size: one texel, on a face that is 1 wide
    uint  tile      = (clouds.face + gl_GlobalInvocationID.z) % cloudTileCount(size);
    ivec3 address   = cloudTile(tile, size) + ivec3(gl_GlobalInvocationID.xy, 0);   // the texel, and in z its face
    vec3  direction = cubeTexelDirection(uint(address.z), (vec2(address.xy) + 0.5) * width);

    // Section 3: a different jitter for every texel and every update.
    uint random = seedRandom(uint(address.y) * size + uint(address.x) + uint(address.z) * size * size, clouds.frame);
```

Take out the old line of `address` further down.

**Work it out:** a round of the march has 12 pieces now, with the fine cube. In four lines
of `Clouds.cpp` a 6 still means "one whole round". Find them. (The others stay. A cube has
six layers, whatever its size, so nothing changes in `CreateCube`. `Initialize` begins with
the coarse cube, and **Faces per frame** ends at 6.) What would you see if you forgot the
one with `m_nextFace`? And one with `m_freshFaces`?

<details>
<summary>Check your answer</summary>

`m_nextFace` would run from 0 to 5 and begin again. The tiles 6 to 11 would never have their
turn, and three sides of the sky would stay empty: −X, +Z and −Z.

`m_freshFaces` says how many pieces are to be written with a weight of 1. With 6, half of
the sky would be new at once after a change. The other half would mix with the old weather.
After one second a quarter of that is still there, and after two it is nearly gone.

</details>

In `UseCube`:

```cpp
    m_freshFaces     = shared::cloudTileCount(size);   // nothing in it yet
```

In `Update`, below the call of `ChangeCube`, and where something has changed:

```cpp
    const uint32_t tiles = shared::cloudTileCount(m_faceSize);
```

```cpp
        m_freshFaces       = tiles;
```

further down the dispatch, which is as large as a tile again, and the line that moves on:

```cpp
    vkCmdDispatch(commandBuffer, groupCount(CLOUD_FACE_SIZE, GROUP), groupCount(CLOUD_FACE_SIZE, GROUP), faces);
```

```cpp
    m_nextFace   = (m_nextFace + faces) % tiles;
```

and in `Suspend`:

```cpp
    m_freshFaces = shared::cloudTileCount(m_faceSize);
```

And in `CloudSettings.cpp` the slider **Faces per frame** says what it counts:

```cpp
        changed |= ImGui::SliderInt(settings.fineCube ? "Tiles per frame" : "Faces per frame", &settings.facesPerFrame, 1, 6, "%d", clampInput);
```

<details>
<summary>Six comments that have to follow</summary>

They change nothing in the program. In `CloudTypes.h` two:

```c
#define CLOUD_FACE_FINE    512   /* Chapter 62 section 3: the same, finer, marched in tiles of CLOUD_FACE_SIZE */
```

```c
    uint  face;            /* 104  the first tile this dispatch marches; in the coarse cube a tile is a face, 0..5 */
```

In `CloudSettings.h` and in `Clouds.h`:

```cpp
    int   facesPerFrame   = 1;         // of the cube's six, or of the fine cube's twelve tiles
```

```cpp
    uint32_t      m_freshFaces = 6;       // faces, or tiles (Chapter 62), still to be written at weight 1
```

The first line of `CloudMarch.comp.glsl`. And in `Update` one above the line of `GROUP`:

```glsl
// Shaders/Clouds/CloudMarch.comp.glsl - Chapter 28. This frame's tiles of the cloud cube: each texel
```

```cpp
    // One dispatch for all of this frame's faces: z counts them, on from parameters.face. In the fine cube they are tiles, of
    // the coarse cube's size (Chapter 62 section 3).
```

</details>

In the fine cube nobody writes the texels that look down any more. They keep the zeros with which
`CreateCube` has cleared them: no light, and nothing hidden. The march wrote the same there
before.

### Checkpoint 5: change the weather

Run the test at stage 2. Then build everything, start, set 0.3 and 3 again, and tick **Fine
cube**. Turn around once: it should be the same picture as at checkpoint 4. Then look straight
up, and take a screenshot. Page 2 begins with it.

**Predict,** and then read the time as before: six tiles in each frame, where there were six
faces. How long does the march take now?

Then for the weather. Set **Present mode** back to `VK_PRESENT_MODE_FIFO_KHR`, open **Sky**
again, and set **Tiles per frame** to 1. **Predict:** you press
**Overcast**. In how many pieces will the sky change, and how long will it take? Try it, and
look closely. **Scattered** brings the old weather back.

<details>
<summary>Check your answers</summary>

A little more than half of checkpoint 4's time: 1.2 ms in place of 1.9. (In Release it is 0.9
in place of 2.1.) Six faces had 786,432
lines that look up, and six tiles have 393,216.

The sky changes in twelve pieces, one in each frame, and about four of them are in front of
you. At 60 frames a second all twelve take 0.2 seconds, a quick sweep over the sky.

</details>

---

## 4. Two sliders that you know

Nothing to type here. The view of the start shows the clouds with the sun behind you. Could
their tops be whiter?

Two sliders under **Light** can do that, **Octaves** and **Octave energy** (Chapter 28,
section 11). They stand at 6 and 0.8. Say you set them to 8 and 0.85.

**Work it out** first, with that section's sum and without the phase function. Octave *i*
brings 0.85 to the power of *i*, times the share of the sunlight that gets to this depth. At
the edge of a cloud this share is 1, for every octave. Deep inside, at an optical depth of 8,
it is this:

| Octave | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| The share that gets there | 0.00 | 0.02 | 0.14 | 0.37 | 0.61 | 0.78 | 0.88 | 0.94 |

How much light is there at the edge, and how much deep inside? Before, with 6 and 0.8, it
was 3.7 and 0.79. Which of the two gains more? So will the clouds look rounder, or flatter?

<details>
<summary>Check your answer</summary>

| | 6 and 0.8 | 8 and 0.85 | Gain |
| --- | --- | --- | --- |
| At the edge | 3.69 | 4.85 | 1.3 times |
| At a depth of 8 | 0.79 | 1.64 | 2.1 times |

Everything gets lighter, but the dark places gain more than the bright ones. A heap looks
round because its underside is darker than its top. So the clouds get lighter, and flatter.

</details>

Now try it, in the program of checkpoint 5. Go back and forth between the two pairs, and
look at the tops and at the undersides.

![The same row of clouds twice, one above the other. Above, with 6 and 0.8, they have light tops and dark grey undersides. Below, with 8 and 0.85, all of it is lighter, and the undersides are nearly as light as the tops.](images/62-octaves.png)

Take what you like better. This chapter goes on with 6 and 0.8.

---

## 5. What it costs

Nothing to type here, either. You have measured with six pieces in each frame. In daily
use it is one.

**Work it out:** count the lines of sight that look up, with one piece in each frame. How many are
there in the busiest frame, and how many on average? Do it for the coarse cube, for the fine
one in whole faces, and for the fine one in tiles.

<details>
<summary>Check your answer</summary>

| Cube | Look up in one round | Frames in a round | Busiest frame | On average |
| --- | --- | --- | --- | --- |
| Coarse | 196,608 | 6 | 65,536 | 32,768 |
| Fine, whole faces | 786,432 | 6 | 262,144 | 131,072 |
| Fine, tiles | 786,432 | 12 | 65,536 | 65,536 |

So the sky has four times the texels for twice the work. And no frame has more to do than
the busiest one had before.

That is what the card says, too. On a laptop with an RTX 4060, in a Release build, the
busiest frames took 0.22 ms, 0.60 ms and 0.24 ms. (A Debug build compiles the shaders without
optimizing them, so your numbers may be higher.)

</details>

**Work it out:** there is a second price. A round takes twelve frames now, and it was six.
Chapter 28's average is three updates old. How old is that in seconds, at 60 frames a
second, with each cube? How far does a cloud get in that time, at 10 m/s?

<details>
<summary>Check your answer</summary>

3 × 6 / 60 = 0.3 seconds, and 3 × 12 / 60 = 0.6 seconds. At 10 m/s the cloud gets 3 m, or 6
m. That is one fine texel, straight up, so you do not see it. But when you fly fast, close
under the clouds, they blur more than with the coarse cube.

</details>

Everything new is off when the program starts, so a slower card pays nothing.

The clouds have firm, torn edges now. But the ground lies in full sun, even under the
thickest of them.
That is page 2.

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| The new sliders move, and the clouds do not change | `.uniformLayer` in `MarchParameters` still has its old line (section 2) |
| A change in `CloudMath.h` reaches C++, but not the shader | You have not run `GenerateProjects.bat` since you made that file (section 2) |
| With **Fine cube** at checkpoint 4 each side of the sky has clouds only in one corner | The dispatch still has `CLOUD_FACE_SIZE` in place of `m_faceSize` (section 3) |
| The validation layer speaks of an image or an image view that was destroyed | `UseCube` is not called, or it does not write both sets (section 3) |
| An assert of VMA when you close the program, after you have ticked the box | Nobody has destroyed the old cube (section 3) |
| With **Fine cube** three sides of the sky are empty | `m_nextFace` still counts to 6 (section 3) |

Next in this chapter: [Their shade](BetterCloudsTheirShade.md).
