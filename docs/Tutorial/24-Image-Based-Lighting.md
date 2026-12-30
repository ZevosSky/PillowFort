# 24 — Image-Based Lighting

**Goal:** the scene is lit by the sky that it shows, on every side with the light that comes
from there. Polished gold shows you the sky, and rough gold shows it blurred. **Part 1**
(sections 1–4) lights matt surfaces. **Part 2** (sections 5–9) adds the reflections, for
each of Chapter 15's three models and on both of Chapter 22's paths.

### Checkpoint route

You begin with the right answer, worked out the slow way. Everything after that makes the
same picture fast.

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, in section 1 | One expression in a shader | Shapes, where there was one grey patch |
| 2, end of section 2 | The light of a whole sky, added up for every pixel | Exact numbers, and two faults |
| 3, in section 3 | A class, and a cube in four sizes | Nothing new, and no word from validation |
| 4, end of section 3 | Small copies of the sky | What is left of a sky in 16 texels a side, and in 4 |
| 5, in section 4 | The way from the sky to every surface, and a switch | That the way is right |
| [6, end of section 4](#ibl-matte-checkpoint) | The sum again, in a better place | The right light, in every scene |
| 7, in section 6 | What a mirror sees | Mirrors everywhere |
| 8, end of section 6 | What a rough surface sees | Mirrors only where it is smooth |
| 9, end of section 7 | A table: how much a surface sends back | The table itself, on the side of a box |
| 10, end of section 8 | The last line of the third model | Three models, one click apart |
| 11, in section 9 | A clock, as a class | What it costs, and when |

**ROADMAP:** step 21+. There is no new demo. The engine's sky gets a light, and Meshes, the
Scene graph and the USD viewer are lit by it.

**Module:** `ImageBasedLighting` in `Source/PillowFort/VulkanGraphics/`
(`pf::vulkan_graphics`), which Chapter 23's `Sky` owns, and `GpuTimestamps` beside it. The
shaders that add up are in `Shaders/Sky/`. `Shaders/Include/ImageBasedLighting.glsl` is for
the shaders of the meshes.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter) lists what is taught here: the light on a surface as a sum
over the whole sky (section 1), how much of the sky one texel covers (section 2), an average
with weights and one sum split into two (sections 5–6), points placed by equal shares
(section 7).

**Prerequisites:** Chapter 23, built and running: the sky's cube, its table of faces, and
the two barriers around the bake. From earlier chapters:

- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer): the three questions behind a barrier, and that a barrier
  reaches back into the last frame.
- Chapter 15, sections [5](15-Materials-And-Textures.md#5-textures-on-the-gpu) and [9](MaterialsShadingAndTangents.md#9-shading-three-brdfs-side-by-side): mip levels; the three models, *F0*, *F90* and Schlick's formula.
- [Chapter 16, section 2](16-Lights.md#2-light-units-and-lights-as-scene-data): radiance, solid angle, *E* = *L* · Ω, and what an even sky brings.
- Chapter 20, sections [2](20-Compute-Fundamentals.md#2-the-compute-pipeline) to [5](20-Compute-Fundamentals.md#5-barriers-between-dispatches): compute pipelines, dispatches, storage images,
  `createDescriptorSets`, barriers between dispatches.
- [Chapter 22, section 4](22-Deferred-Shading.md#4-the-g-buffer-pass): on the deferred path the G-buffer pass adds the ambient light.
- Chapter 21, sections [5](21-GPU-Particles.md#5-drawing-the-particles) and [8](21-GPU-Particles.md#8-gpu-timing-with-timestamps): two barriers that chain; timestamps, for section 9.

Sections 3, 4, 7 and 9 add files, so rerun `GenerateProjects.bat` there.

---

## What you are actually writing

Light from everywhere was one color until now. Here it becomes a whole sky. To add that up
for every pixel in every frame is far too much. So the graphics card adds it up ahead of
time, and only when the sky has changed:

```text
 Sky::Update
   bake the sky's cube            only when the sky has changed (Chapter 23)
   ImageBasedLighting::Update     and then add up its light, too          sections 3, 4, 6

 the scene pass, or the G-buffer pass
   evaluateAmbientLight           looks up what was added up              sections 4, 6, 8
```

> **Jump:** until now light came from a list of lamps, and from one color for all the rest.
> From here on "all the rest" has another color in every direction. There are two kinds of
> work in this chapter, and every piece of code does one of them: **adding up** ahead of
> time, and **looking up**, by a direction. When a picture is wrong, ask first which of the
> two it is.

---

<a id="ibl-whole-sky"></a>

# Part 1 — Light from the whole sky (sections 1–4)

## 1. Why one ambient color is wrong

Open `SkyTest.usda` in the USD viewer. (You will come here often, and
`--demo USD --scene SkyTest.usda` starts there.) Set the sky to **Environment** and the BRDF
to **Lambert**. The rest stays as it starts: Forward, one sample, the Raw curve, 0 stops.
All numbers in this chapter are for that, unless it says otherwise.

There is a floor in the picture, a ball and a box, and you see one grey patch. All three are
(169, 169, 169) on every side. Where one ends and the next begins you can only guess. The
file has no lamp, only a sky, and Chapter 16 gave the average of its picture to everything.
But this sky has another color in every direction, and that is what would make a ball look
round.

**Predict** what a real sky does. Take a simple one:

![A simple sky seen from the side: blue sky above the horizon, (0.10, 0.20, 0.40); dark ground below, (0.04, 0.03, 0.02); and a sunset, a patch of 0.2 steradians just above the horizon toward +X, (3.0, 1.2, 0.3).](images/sky-with-a-sunset-patch.svg)

How do these four look under it: a floor, the underside of a ball, a wall that faces the
sunset, and a wall that faces away from it? Which is the bluest, which is the darkest, and
which is the warmest?

<details>
<summary>Check your prediction</summary>

Ask of each what it sees. The floor sees the upper half: blue, and the sunset only aslant.
The underside of the ball sees nothing but ground. The first wall sees half of the sky, half
of the ground, and the sunset straight in front. In numbers, as the ambient color that each
of them should get:

| Surface | Its own ambient color |
| --- | --- |
| Floor | (0.12, 0.21, 0.40), blue |
| Underside of a ball | (0.04, 0.03, 0.02), almost nothing |
| Wall that faces the sunset | (0.25, 0.18, 0.20), warm |
| Wall that faces away | (0.07, 0.12, 0.21), cool |

The average of the whole sky is (0.12, 0.13, 0.21), for all four. It gets every one of them wrong.

</details>

### The shortest repair

Give each surface the color of the sky in the direction that it *faces*. For this one scene
that takes no picture at all. The script that painted its sky gave each direction **d** the
color 0.5 + 0.5 **d**. In `Mesh.frag.glsl`, in `main()`, the line with the ambient light
becomes

```glsl
    vec3 color = evaluateAmbient(s, 0.5 + 0.5 * N, occlusion) + emissive;   // for now: this scene's sky, where the surface faces
```

### Checkpoint 1: shapes

Build, and look at `SkyTest.usda` again. The box has edges, the ball is round, and the floor
is green.

**Work it out:** the floor's normal is (0, 1, 0), and its own color is 0.8. What does it get
now? Then think of what a floor *sees*. Is that the right answer?

<details>
<summary>Check your answers</summary>

0.8 · (0.5, 1, 0.5) = (0.4, 0.8, 0.4), which is (170, 231, 170) on the screen. That is the
light from straight above, and only that. But a floor sees half of the sky, down to the
horizon on all sides, and near the horizon the sky has quite other colors.

</details>

### The light from everywhere

So the light on a surface is the light from *all* directions in front of it, added up. How
much does one direction count? You know the two things that decide:

- how much of the sky it covers, its solid angle (Chapter 16, section 2);
- how aslant it arrives, the cosine of the angle to the normal (Chapter 11, section 14).

**Work it out** with the sunset. It covers 0.2 steradians, has a radiance of (3.0, 1.2,
0.3), and stands 5° above the horizon. How much red light does it bring to the floor, and
how much to the wall that faces it? Divide both by π, as for an even sky. (sin 5° = 0.087,
cos 5° = 0.996.)

<details>
<summary>Check your answers</summary>

The floor gets 3.0 · 0.2 · 0.087 / π = 0.017. The wall gets 3.0 · 0.2 · 0.996 / π = 0.19,
more red than from all the rest that it sees, 0.07. The same patch of sky counts eleven
times as much for the wall. That is why the wall is warm, and the floor hardly notices the
sunset.

</details>

Written as a formula, for a surface with the normal **n** and with **l** for a direction:

$$
E(\mathbf{n}) = \int_{\text{sky}} L(\mathbf{l})\thinspace\max(\mathbf{n} \cdot \mathbf{l},\ 0)\thinspace d\omega
$$

Two signs are new here. **Σ** means "add up what follows, once for every piece": Σ over the
six faces of a cube is six terms. **∫** means the same when the pieces are infinitely many
and infinitely small, and d*ω* is the solid angle of one such piece. So: for every direction
in the sky, take its radiance times the cosine times its solid angle, and add all of that
up. The `max` leaves out what is behind the surface.

A matt surface sends color / π of *E* back to you (Chapter 15, section 9). So ***E* / π**
stands in the place of the ambient color. Under an even sky it is the sky's own radiance, as
before. Under any other it depends on where the surface faces. This chapter always keeps *E*
/ π.

---

## 2. Adding up a sky, texel by texel

Nobody can add up infinitely many directions. But Chapter 23's sky is in a cube, and a cube
has a finite number of texels. Each of them is a small patch of the sky with one color. So
**take each texel for a lamp**: small, far away, in one direction. A small thing with the
radiance *L* brings *E* = *L* · Ω to a surface that faces it, and Chapter 15 has a function
for one lamp and one surface. Only Ω is missing. How much of the sky does one texel cover?

You stand in the middle of the cube. Its faces run from −1 to 1, so each is 2 wide, and 1
away from you. With *M* × *M* texels on a face, one texel has the area (2 / *M*)².

**Work it out:** the middle of a texel is at (*u*, *v*) on its face. How far away from you
is it? How aslant do you look at the face there? What is left of the area, as seen by you?
(In Chapter 16 something with the area *A* at the distance *d* covered *A* / *d*².)

<details>
<summary>Check your answers</summary>

The texel is at (*u*, *v*, 1), so *d*² = 1 + *u*² + *v*². The way straight to the face is 1
long and the way to the texel is *d*, so the cosine between them is 1 / *d*. Aslant, the
texel looks smaller by just that. In all:

$\displaystyle \Delta\omega = \frac{(2/M)^2}{d^{\thinspace3}}, \qquad d^2 = 1 + u^2 + v^2$

![A cube face seen edge-on, 1 unit from the centre. The line of sight to a texel on it is d long and meets the face at the angle a from straight on, so seen from the centre the texel looks its area times cos a big; d is the square root of 1 + u squared + v squared, and cos a is 1 / d.](images/solid-angle-of-a-cube-texel.svg)

(For very small texels. A texel as large as a whole face does not cover 4, as this would
say, but a sixth of 4π, which is 2.1.)

</details>

**And once with numbers:** take a cube with only 2 × 2 texels on each face, so all of them
sit at *u*, *v* = ±½. The sky is 1 everywhere. A white floor must come out as 1. What do
these 24 lamps give it?

<details>
<summary>Check your answer</summary>

All 24 are alike: *d*² = 1.5, and each covers 1 / 1.5^1.5 = 0.544. The four above the floor
have the cosine 1 / 1.225 = 0.816. On each of the four sides, two are above the horizon,
with 0.5 / 1.225 = 0.408. The other twelve are below the floor.

*E* = 0.544 · (4 · 0.816 + 8 · 0.408) = 3.56, and *E* / π = 1.13. For twelve lamps that is
not bad. With 4 × 4 texels it is 1.04, with 8 × 8 it is 1.009, and with 16 × 16 it is 1.002.

</details>

So 16 × 16 will do. That makes 6 · 16 · 16 = 1536 lamps:

$$
E(\mathbf{n}) \approx \sum_{\text{texels } i} L_i\thinspace\max(\mathbf{n} \cdot \mathbf{l}_i,\ 0)\thinspace\Delta\omega_i
$$

<a id="ch24-diffuse"></a>

### Attempt CH24-diffuse: a sky of 1536 lamps

For now this function goes into `Mesh.frag.glsl`, above `main()`. It is slow. Section 4
moves the sum to a better place.

```glsl
// For now (section 2): the light of this scene's sky, added up for one pixel.
vec3 skySum(SurfaceSample s, vec3 N, vec3 V);
```

- Go over the six faces, and over 16 × 16 texels on each. `CubeMap.glsl` from Chapter 23 has
  the table of the faces. Include it after `Shadows.glsl`.
- A face and a place on it give you one point of the cube. From this point you get both the
  direction and Ω.
- The radiance is this scene's formula again, 0.5 + 0.5 **l**.
- `evaluatePreviewSurface(s, N, V, L, irradiance)` does the rest, for all three models. Look
  at what it multiplies by itself, so that you do not do it a second time.
- In `main()`, `skySum(s, N, V) * occlusion` takes the place of `evaluateAmbient(...)`.

**Acceptance:** Checkpoint 2.

**Transfer:** somebody finds Ω too much trouble and gives each of the 1536 texels the same
share of the sky, 4π / 1536 = 0.0082. How far is that from the truth for a texel in the
middle of a face, and for one in its corner, at *u* = *v* = 0.94? Under what kind of sky
would you see it?

<details>
<summary>Hint 1: one point for both</summary>

`CUBE_FACE_CENTRE[face] + p.x * CUBE_FACE_RIGHT[face] + p.y *
CUBE_FACE_DOWN[face]`, with `p` from −1 to 1. The length of this vector is *d*. Divided by
its length, it is the direction.

</details>

<details>
<summary>Hint 2: the middle of a texel</summary>

Texel `x` of 16 has its middle at `(x + 0.5) / 16`. That runs from 0 to 1, and `p` runs from
−1 to 1.

</details>

<details>
<summary>Hint 3: the cosine and π</summary>

Both are inside `evaluatePreviewSurface`: it multiplies by **n** · **l**, it returns 0 for a
lamp behind the surface, and its Lambert part has the 1/π. You give it
`radiance * solidAngle`, and nothing else.

</details>

<details>
<summary>Worked solution: <code>skySum</code></summary>

```glsl
// For now (section 2): the light of this scene's sky, added up for one pixel. The sky is a cube with
// 16 x 16 texels on each face, and every texel is a small lamp. Section 4 moves the sum elsewhere.
vec3 skySum(SurfaceSample s, vec3 N, vec3 V)
{
    const int SIZE      = 16;
    float     texelArea = (2.0 / float(SIZE)) * (2.0 / float(SIZE));   // a face runs from -1 to 1
    vec3      sum       = vec3(0.0);
    for (int face = 0; face < 6; ++face)
    {
        for (int y = 0; y < SIZE; ++y)
        {
            for (int x = 0; x < SIZE; ++x)
            {
                vec2  p          = (vec2(x, y) + 0.5) / float(SIZE) * 2.0 - 1.0;   // the texel's middle, -1 to 1
                vec3  onFace     = CUBE_FACE_CENTRE[face] + p.x * CUBE_FACE_RIGHT[face] + p.y * CUBE_FACE_DOWN[face];
                float d2         = dot(onFace, onFace);                             // its distance, squared
                vec3  L          = onFace * inversesqrt(d2);
                float solidAngle = texelArea / (d2 * sqrt(d2));
                vec3  radiance   = 0.5 + 0.5 * L;                                   // this scene's sky
                sum += evaluatePreviewSurface(s, N, V, L, radiance * solidAngle);
            }
        }
    }
    return sum;
}
```

In `main()`:

```glsl
    vec3 color = skySum(s, N, V) * occlusion + emissive;   // for now
```

**The transfer.** In the middle of a face a texel covers 0.0154, nearly twice as much. In
the corner it covers 0.0034, less than half. A sky that changes slowly hides this, because
the errors cancel: the floor of `SkyTest.usda` would read (172, 215, 172). A small sun would
show it. It would get brighter and darker on its way over the sky, 4.5 times as bright in a
corner of the cube as in the middle of a face.

</details>

### Checkpoint 2: right, and two faults

Leave the window as small as it starts. Every pixel adds up 1536 lamps now, and in a large
window a small graphics card may need a second or more for each picture. (After two seconds
Windows resets the driver, and the screen goes black for a moment.) Build, and look at
`SkyTest.usda` with **Lambert**. A screenshot in any paint program tells you the numbers:

- [ ] The floor is (170, 213, 170), the front of the box (170, 170, 213), its left side
      (102, 170, 170). Give or take 1.

That is the exact answer. For this one sky the ∫ can be worked out on paper: *E* / π = 0.5 +
**n** / 3. For a floor it is (0.5, 0.833, 0.5), times 0.8.

| If the floor is | then |
| --- | --- |
| (187, 234, 187) | `d2` stands where *d*³ belongs |
| (172, 215, 172) | all texels have the same Ω |
| (141, 182, 141) | the cosine is in there twice |

Now switch to **GGX**, and **take a picture**. The front of the box is (171, 169, 214) in
its middle. Then open `MaterialSweep.usda` and make the sun black (**Sun color** in the
viewer's panel), so that only the sky shines. (The sky behind the balls has discs and
letters that your formula does not know. That does no harm here.)

- [ ] In Chapter 15 all that gold had from its surroundings was one flat color. Now the
      three balls of gold on the right show the sky in soft colors, and they are darker the
      rougher they are. **Take a picture of this one, too.** Both are the truth, as far as
      Chapter 15's model knows it, and you will want to compare.
- [ ] Go close to the leftmost ball of gold, the smoothest one. **What is wrong with it, and why?**
- [ ] Open the panel "Rendering", and look at the row "Scene / G-buffer". Put checkpoint 1's
      line back for a moment, and compare.

<details>
<summary>Check your answers</summary>

The smooth ball is black, with rows of bright dots. Each dot is the highlight of one lamp.
The lobe of so smooth a surface is much narrower than the gap between two of the 1536, and
in the gap there is nothing. The second ball has soft bumps. From the third on the lobe
covers several lamps at once, and the picture is right.

And the scene takes many times longer, because every pixel adds up a whole sky.

</details>

So there are two faults. It is slow: sections 3 and 4 repair that. And 1536 lamps are not a
sky for a smooth surface: that is Part 2.

---

## 3. The class, its images, and a smaller sky

**Work it out:** your window has 1280 × 720 pixels, and surfaces fill all of it. How many
lamps are added up in every frame? And what does the sum depend on, for a matt surface? How
many different results do you really need?

<details>
<summary>Check your answers</summary>

1280 · 720 · 1536 is 1.4 thousand million, in every frame.

But for a matt surface only the direction matters that it faces. All pixels of a floor do
the same sum. So do it once for each *direction*, and keep the results in a cube, as a sky
is kept. Light from half of the world changes slowly when you turn a little, so 32 × 32
directions on each face are plenty. That is 6144 sums, 9.4 million terms: a 150th part of
one frame, and only when the sky changes.

</details>

And your sum knows the sky only as a formula. A real one is in Chapter 23's cube, with 512 ×
512 texels on each face. That would be 1.6 million lamps for each direction. **Work it
out:** you want 1536 of them. Why not take every 32nd texel of every 32nd row?

<details>
<summary>Check your answer</summary>

A small lamp in the sky may lie between the texels that you take, and then it does not
exist. Turn the sky a little, and it flashes up. Take the *average* of each block of 32 × 32
instead. Then everything counts that is in the sky, wherever it is.

</details>

So the first things to make are small copies of the sky. In all, the chapter makes four images:

| Image | Texels on a side | What is in it | Made in |
| --- | --- | --- | --- |
| The small copies, `source` (in Chapter 4 and in comments the *source chain*) | 32, 16, 8 and 4 | The sky, each texel the average of those it covers | Section 3 |
| The diffuse cube | 32 | *E* / π for each direction that a surface can face | Section 4 |
| The specular cube | 128, 64, 32, 16 and 8 | The sky, blurred for five roughnesses | Section 6 |
| A table | 64, and no cube | How much a surface sends back | Section 7 |

They hold half floats, as the sky does, and take 1.1 MB together. The sky's own cube takes 12.

<details>
<summary>Nine numbers in place of the diffuse cube</summary>

Many engines keep this light as nine numbers for each color, called *spherical harmonics*.
That is far smaller than a cube. It takes a page of formulas to build, and a very bright sun
gets faint rings of too much and too little light around it. The paper by Ramamoorthi and
Hanrahan, in the sources, is the place to begin.

</details>

The sizes go into a header for both languages, together with one block of push constants.
All three shaders of this chapter share it, and each reads what it needs:

```c
/* Shaders/Include/ImageBasedLightingTypes.h - Chapter 24: the sizes of the sky's light, and the filter's push
   constants, in both languages. GLSL and C++ both include it as "ImageBasedLightingTypes.h". */
#ifndef PF_IMAGE_BASED_LIGHTING_TYPES_H
#define PF_IMAGE_BASED_LIGHTING_TYPES_H

#include "SharedShaderTypes.h"   /* uint, on the C++ side */

#define IBL_DIFFUSE_SIZE    32u   /* the diffuse cube's faces: light from a whole hemisphere changes slowly */
#define IBL_SPECULAR_SIZE   128u  /* the specular cube's level 0, the mirror; each level after it is half */
#define IBL_SPECULAR_LEVELS 5u    /* 128, 64, 32, 16, 8: roughness 0, 0.25, 0.5, 0.75, 1 */
#define IBL_SOURCE_SIZE     32u   /* the box-filtered copies of the sky the sums read: 32, 16, 8, 4 */
#define IBL_SOURCE_LEVELS   4u
#define IBL_LUT_SIZE        64u   /* the lookup table: N.V across, roughness down */
#define IBL_GROUP_SIZE      8u    /* every filter shader's local_size_x and _y */

/* IblFilterParameters::kind: what SkyConvolve's sum weighs each texel by (sections 4 and 6). */
#define IBL_KIND_DIFFUSE  0u
#define IBL_KIND_SPECULAR 1u

#ifdef __cplusplus
    namespace pf::shared {
#endif

/* The filter's push constants (std430), one block for all three shaders; each reads what it needs. */
struct IblFilterParameters
{
    uint  size;          /*  0  the face size being written, in texels */
    uint  taps;          /*  4  SkyDownsample: lookups along each side of one texel */
    uint  sourceSize;    /*  8  SkyConvolve: the face size of the source level it sums */
    uint  sourceLevel;   /* 12  SkyConvolve: which level of the source chain that is */
    uint  kind;          /* 16  SkyConvolve: IBL_KIND_* */
    float roughness;     /* 20  SkyConvolve, specular: the level's roughness, as authored */
    uint  padding0;      /* 24 */
    uint  padding1;      /* 28 */
};                       /* 32 */

#ifdef __cplusplus
    static_assert(sizeof(IblFilterParameters) == 32, "IblFilterParameters layout drifted.");
    }
#endif

#endif
```

### The class

`Sky` will own it, as `SceneRenderer` owns the shadow maps. This is
`Source/PillowFort/VulkanGraphics/ImageBasedLighting.h`, as far as Part 1 needs it. Part 2
adds members.

```cpp
///========================================================
/// @author Gary Yang
/// @brief  The sky's light: its cube filtered for diffuse and specular shading (Chapter 24)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/ImageBasedLighting.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include "ImageBasedLightingTypes.h"   // IBL_SPECULAR_LEVELS, IBL_SOURCE_LEVELS

#include <vulkan/vulkan.h>
#include <vma/vk_mem_alloc.h>

#include <array>
#include <cstdint>

namespace pf::vulkan_graphics {

// One cube image and the views the filter and the shaders need of it.
struct IblCube
{
    VkImage       image      = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    VkImageView   sampled    = VK_NULL_HANDLE;   // every level: a samplerCube, or the source's sampler2DArray
    std::array<VkImageView, IBL_SPECULAR_LEVELS> levels{};   // one CUBE view per level, for imageStore
};

// The light the sky gives a scene, for the mesh shaders' ambient term. The Sky owns one: Initialize from
// Sky::Initialize, Update from Sky::Update every frame the sky is on, Shutdown from Sky::Shutdown.
class ImageBasedLighting
{
public:
    ImageBasedLighting() = default;
    ImageBasedLighting(const ImageBasedLighting&) = delete;
    ImageBasedLighting& operator=(const ImageBasedLighting&) = delete;

    // The images and the filter's pipelines. `sky` and `skySampler` are the Sky's cube, which Filter reads.
    // From here on what set 0 names is in SHADER_READ_ONLY_OPTIMAL; it holds something after the first Filter.
    InitializationResult Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                    VkImageView sky, VkSampler skySampler);
    void Shutdown();   // device idle first; safe after a partial Initialize

    // Every frame the sky is on, from Sky::Update, after its bake, outside any rendering scope. When the sky
    // was just baked, its light is made again.
    void Update(VkCommandBuffer commandBuffer, bool skyBaked);

    VkDescriptorImageInfo DiffuseInfo() const;   // set 0's binding 10 (section 4)

private:
    InitializationResult CreateCube(IblCube& cube, uint32_t size, uint32_t levels, VkImageViewType sampledType,
                                    const char* name);                                                // section 3
    InitializationResult CreatePipelines();                                                           // section 3
    InitializationResult CreateSets();                                                                // section 3
    void                 Filter(VkCommandBuffer commandBuffer);                                       // sections 3, 4, 6
    void                 WriteSet(VkDescriptorSet set, VkImageView read, VkImageLayout readLayout, VkSampler sampler,
                                  VkImageView write);
    void Dispatch(VkCommandBuffer commandBuffer, VkPipeline pipeline, VkDescriptorSet set,
                  const shared::IblFilterParameters& parameters, uint32_t layers = 6);
    void DestroyCube(IblCube& cube);

    VulkanContext   m_context;                          // copies of borrowed handles
    VkPipelineCache m_pipelineCache = VK_NULL_HANDLE;   // borrowed
    VkImageView     m_sky           = VK_NULL_HANDLE;   // borrowed: the Sky's cube
    VkSampler       m_skySampler    = VK_NULL_HANDLE;   // borrowed

    IblCube       m_diffuse;                            // IBL_DIFFUSE_SIZE, one level: E / pi
    IblCube       m_source;                             // IBL_SOURCE_SIZE, IBL_SOURCE_LEVELS levels: the small copies
    VkSampler     m_sampler       = VK_NULL_HANDLE;     // linear, between levels too; clamped

    // One set layout and one pipeline layout for all of the filter's shaders: binding 0 what is read,
    // binding 1 the image written, and IblFilterParameters as push constants.
    VkDescriptorSetLayout m_setLayout          = VK_NULL_HANDLE;
    VkDescriptorPool      m_pool               = VK_NULL_HANDLE;   // frees every set with it
    VkPipelineLayout      m_layout             = VK_NULL_HANDLE;
    VkPipeline            m_downsamplePipeline = VK_NULL_HANDLE;
    VkPipeline            m_convolvePipeline   = VK_NULL_HANDLE;

    std::array<VkDescriptorSet, IBL_SOURCE_LEVELS> m_sourceSets{};                       // sky -> each small copy
    VkDescriptorSet                                m_diffuseSet = VK_NULL_HANDLE;        // small copies -> diffuse
};

} // namespace pf::vulkan_graphics
```

`ImageBasedLighting.cpp` begins with this, and everything else goes inside
`namespace pf::vulkan_graphics`:

```cpp
// Source/PillowFort/VulkanGraphics/ImageBasedLighting.cpp
#include "PillowFort/VulkanGraphics/ImageBasedLighting.h"

#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"   // createComputePipeline, groupCount
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

#include "SkyTypes.h"   // SKY_FACE_SIZE

#include <algorithm>
#include <array>
#include <format>
#include <string>
```

### A cube with levels

**Write `CreateCube`.** The image is Chapter 23's cube, six square layers of half floats for
`STORAGE` and `SAMPLED`, only with `levels` mip levels. New are the views:

- **For writing**, one view for each level, `levels[k]`. A storage image is always exactly
  one level. As in Chapter 23, the view is a `CUBE`.
- **For reading**, one view of all levels, `sampled`. The caller says what kind. The mesh
  shaders will look into their cubes by direction. But section 4's sum goes through the
  small copies one texel after the other, by whole numbers. For that GLSL wants an array of
  six pictures, `2D_ARRAY`.

At the end the image goes into `SHADER_READ_ONLY_OPTIMAL`, before there is anything in it.
**Why is that needed?**

<details>
<summary><code>CreateCube</code></summary>

```cpp
InitializationResult ImageBasedLighting::CreateCube(IblCube& cube, uint32_t size, uint32_t levels,
                                                    VkImageViewType sampledType, const char* name)
{
    // Six square layers, `levels` mip levels, half-float HDR like the sky. STORAGE: the filter writes it.
    // SAMPLED: the mesh shaders, or the filter's own sums, read it.
    const VkImageCreateInfo imageInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .flags         = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = VK_FORMAT_R16G16B16A16_SFLOAT,
        .extent        = { size, size, 1 },
        .mipLevels     = levels,
        .arrayLayers   = 6,
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocationInfo{ .usage = VMA_MEMORY_USAGE_AUTO };
    if (vmaCreateImage(m_context.allocator, &imageInfo, &allocationInfo, &cube.image, &cube.allocation, nullptr) !=
        VK_SUCCESS)
    {
        return InitializationResult::failure(std::format("vmaCreateImage failed for the sky's {} cube.", name));
    }

    // The view its readers sample, every level.
    VkImageViewCreateInfo viewInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = cube.image,
        .viewType         = sampledType,
        .format           = imageInfo.format,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, levels, 0, 6 },
    };
    VkImageView sampledView = VK_NULL_HANDLE;
    if (vkCreateImageView(m_context.device, &viewInfo, nullptr, &sampledView) != VK_SUCCESS)
    {
        return InitializationResult::failure(std::format("vkCreateImageView failed for the sky's {} cube.", name));
    }
    cube.sampled = sampledView;

    // One view per level for the filter to write: a storage image names exactly one mip level.
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_CUBE;
    for (uint32_t level = 0; level < levels; ++level)
    {
        viewInfo.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, level, 1, 0, 6 };
        VkImageView levelView = VK_NULL_HANDLE;
        if (vkCreateImageView(m_context.device, &viewInfo, nullptr, &levelView) != VK_SUCCESS)
        {
            return InitializationResult::failure(std::format("vkCreateImageView failed for a level of the sky's {} cube.", name));
        }
        cube.levels[level] = levelView;
    }

    // Readable from the start, like the sky's own cube (Chapter 23 section 3): set 0 names these images in
    // every demo that draws meshes, while the sky is off and nothing has been filtered, and validation
    // checks the layout of every image a pipeline's sets name. The contents mean something after a Filter.
    return immediateSubmit(m_context, [&](VkCommandBuffer commandBuffer) {
        transitionImage(commandBuffer, cube.image,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                        VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    });
}
```

A descriptor set promises a layout. Set 0 will name these cubes in every demo that draws
meshes, also while the sky is off and nothing was ever added up, and the promise has to hold
then, too.

</details>

Giving back goes the other way round. What does not exist is null, and destroying null does
nothing. So `Shutdown` may already name what you make in the next steps:

```cpp
void ImageBasedLighting::DestroyCube(IblCube& cube)
{
    for (VkImageView& view : cube.levels)
    {
        vkDestroyImageView(m_context.device, view, nullptr);   // null is a no-op
        view = VK_NULL_HANDLE;
    }
    vkDestroyImageView(m_context.device, cube.sampled, nullptr);
    if (m_context.allocator != VK_NULL_HANDLE)                  // VMA asserts on a null allocator
    {
        vmaDestroyImage(m_context.allocator, cube.image, cube.allocation);
    }
    cube = {};
}

void ImageBasedLighting::Shutdown()
{
    // Initialize never ran: nothing to destroy. Otherwise null handles are no-ops, so a partial Initialize
    // is safe. The pool frees every set.
    if (m_context.device == VK_NULL_HANDLE) { return; }
    vkDestroyPipeline(m_context.device, m_convolvePipeline, nullptr);
    vkDestroyPipeline(m_context.device, m_downsamplePipeline, nullptr);
    vkDestroyPipelineLayout(m_context.device, m_layout, nullptr);
    vkDestroyDescriptorPool(m_context.device, m_pool, nullptr);
    vkDestroyDescriptorSetLayout(m_context.device, m_setLayout, nullptr);
    vkDestroySampler(m_context.device, m_sampler, nullptr);
    DestroyCube(m_source);
    DestroyCube(m_diffuse);

    // Back to the start, so that Initialize can run again.
    m_context = {};
    m_pipelineCache = VK_NULL_HANDLE;
    m_sky = VK_NULL_HANDLE;
    m_skySampler = VK_NULL_HANDLE;
    m_sampler = VK_NULL_HANDLE;
    m_setLayout = VK_NULL_HANDLE;
    m_pool = VK_NULL_HANDLE;
    m_layout = VK_NULL_HANDLE;
    m_downsamplePipeline = VK_NULL_HANDLE;
    m_convolvePipeline = VK_NULL_HANDLE;
    m_sourceSets.fill(VK_NULL_HANDLE);
    m_diffuseSet = VK_NULL_HANDLE;
}
```

`Initialize` makes one cube for now, the small copies:

```cpp
InitializationResult ImageBasedLighting::Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                                    VkImageView sky, VkSampler skySampler)
{
    m_context       = context;
    m_pipelineCache = pipelineCache;
    m_sky           = sky;
    m_skySampler    = skySampler;

    if (auto result = CreateCube(m_source, IBL_SOURCE_SIZE, IBL_SOURCE_LEVELS, VK_IMAGE_VIEW_TYPE_2D_ARRAY, "source");
        !result)
    {
        return result;
    }
    return InitializationResult::success();
}
```

And `Sky` gets its light: a member beside its cube, a call in `Sky::Initialize`, and one in
`Sky::Shutdown`. **Where do the two calls go**, and why does it matter?

```cpp
    ImageBasedLighting m_lighting;                     // Chapter 24: the cube, filtered for the mesh shaders
```

```cpp
    if (auto result = m_lighting.Initialize(m_context, m_pipelineCache, m_cubeView, m_cubeSampler); !result)
    {
        return result;
    }
```

```cpp
    m_lighting.Shutdown();
```

<details>
<summary>Check your answer</summary>

It reads the sky's cube. So it is made right after `CreateCube()`, when the cube has its
view and its sampler. What is made after the cube goes before the cube: in `Sky::Shutdown`,
right above `vkDestroyImageView` for it. `Sky.h` includes
`"PillowFort/VulkanGraphics/ImageBasedLighting.h"`.

</details>

### Checkpoint 3: nothing to see

Run `GenerateProjects.bat`, build and run. Every picture is as it was at checkpoint 2.
(Meshes and the Scene graph use the same shader. Until section 4 they have the light of
`SkyTest.usda`, too.) Choose another demo and come back, then close the program.
**Validation must be silent** all the way, while an image and five views are made for each
demo with a sky and given back again. If the program stops in `vmaDestroyAllocator` when you
close it, an image was not given back.

### The average of all that a texel covers

In a small copy with 32 texels a side, one texel stands for 16 × 16 texels of the sky. To
read 256 for one is a lot. But a linear sampler reads four at once and returns their
average, if you ask at the right place. **Work it out:** where is that? How many lookups are
left for a block of 16 × 16?

<details>
<summary>Check your answers</summary>

Exactly on the corner where four texels meet. There each of them counts a quarter. One
lookup does a group of 2 × 2, so 8 × 8 lookups are left. In general, a copy with *S* texels
a side needs `taps` = 512 / (2*S*) lookups in each direction.

</details>

**And one with numbers:** Part 2 needs a copy with 128 texels a side, so `taps` is 2. Spread
two lookups evenly over the first of its texels. Where on the big face do they land, counted
in the sky's texels?

<details>
<summary>Check your answer</summary>

One small texel is 4 of the sky's wide. Two lookups, each in the middle of its half, land at
1.0 and at 3.0. The sky's first texel goes from 0 to 1, so 1.0 is a border between two, and
that is where you want to be:

![One texel of the small copy covers 4 by 4 sky texels; with taps = 2 it makes four lookups, each on the corner four sky texels share. Linear filtering returns those four texels' average, and the four lookups together average all sixteen.](images/downsample-lookups-on-shared-corners.svg)

</details>

<a id="ch24-small-sky"></a>

### Attempt CH24-small-sky: a small copy that forgets nothing

`Shaders/Sky/SkyDownsample.comp.glsl` begins so:

```glsl
// Shaders/Sky/SkyDownsample.comp.glsl
#version 450
#extension GL_GOOGLE_include_directive : require

#include "CubeMap.glsl"                  // cubeTexelDirection
#include "ImageBasedLightingTypes.h"     // IblFilterParameters, IBL_GROUP_SIZE

layout(local_size_x = IBL_GROUP_SIZE, local_size_y = IBL_GROUP_SIZE, local_size_z = 1) in;

layout(set = 0, binding = 0) uniform samplerCube sky;                           // Chapter 23's cube
layout(set = 0, binding = 1, rgba16f) uniform writeonly imageCube destination;   // one level of a smaller cube

layout(push_constant) uniform FilterBlock
{
    IblFilterParameters ibl;
};
```

Write its `main()`. One invocation makes one texel, and `gl_GlobalInvocationID.z` is the face.

- Leave at once when x or y is not below `ibl.size`.
- Spread `ibl.taps` × `ibl.taps` lookups evenly over the texel.
- `cubeTexelDirection(face, uv)` from Chapter 23 makes a direction out of a place on a face,
  from 0 to 1. `textureLod(sky, direction, 0.0)` looks it up.
- Store the average, with 1.0 in the fourth place.

**Acceptance:** Checkpoint 4.

**Transfer:** a lamp in the sky covers 2 × 2 of its texels and has a radiance of 1000. What
is left of it in the copy with 16 texels a side? What is kept, and what is lost?

<details>
<summary>Hint 1: when is a texel outside?</summary>

The copy with 4 texels a side is made by groups of 8 × 8.

</details>

<details>
<summary>Hint 2: the place of one lookup</summary>

Texel `t` goes from `t` to `t + 1`, and lookup `i` is in the middle of the `i`-th part of
it: `t + (i + 0.5) / taps`. Divided by `size`, this is the place on the face.

</details>

<details>
<summary>Hint 3: the average</summary>

Add up all `taps * taps` results and divide once, at the end.

</details>

<details>
<summary>Worked solution: <code>SkyDownsample.comp.glsl</code></summary>

```glsl
// Shaders/Sky/SkyDownsample.comp.glsl - Chapter 24: a smaller copy of the sky, each texel the average of every
// sky texel it covers. One invocation per texel written; the dispatch's z is the face.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "CubeMap.glsl"                  // cubeTexelDirection
#include "ImageBasedLightingTypes.h"     // IblFilterParameters, IBL_GROUP_SIZE

layout(local_size_x = IBL_GROUP_SIZE, local_size_y = IBL_GROUP_SIZE, local_size_z = 1) in;

layout(set = 0, binding = 0) uniform samplerCube sky;                           // Chapter 23's cube
layout(set = 0, binding = 1, rgba16f) uniform writeonly imageCube destination;   // one level of a smaller cube

layout(push_constant) uniform FilterBlock
{
    IblFilterParameters ibl;
};

void main()
{
    ivec3 texel = ivec3(gl_GlobalInvocationID);   // x and y across one face; z which face
    if (texel.x >= int(ibl.size) || texel.y >= int(ibl.size)) { return; }

    // Section 3: taps x taps lookups spread evenly over the texel. Each lands on the corner four sky texels
    // share, where linear filtering averages those four, so together they average every sky texel inside.
    vec3 sum = vec3(0.0);
    for (uint j = 0u; j < ibl.taps; ++j)
    {
        for (uint i = 0u; i < ibl.taps; ++i)
        {
            vec2 uv = (vec2(texel.xy) + (vec2(i, j) + 0.5) / float(ibl.taps)) / float(ibl.size);
            sum += textureLod(sky, cubeTexelDirection(uint(texel.z), uv), 0.0).rgb;
        }
    }
    imageStore(destination, texel, vec4(sum / float(ibl.taps * ibl.taps), 1.0));
}
```

**The transfer.** A texel of the copy covers 32 × 32 = 1024 of the sky's, so 1000 · 4 / 1024
= 3.9 is left. It is 256 times weaker and covers 256 times as much of the sky, so it brings
the same light as before. What is lost is where exactly the lamp was. (Not quite the same:
within one block the sky's texels do not all have the same Ω. In the corner of a face the
outermost covers about a fifth less than the innermost.)

</details>

### One set for each dispatch

Each of this chapter's shaders reads one thing, at binding 0, and writes one image, at
binding 1. So they can share one set layout, one pipeline layout and the push constants.
**Work it out:** four small copies are made in one command buffer. Could they also share one
descriptor *set*, that you write anew before each dispatch?

<details>
<summary>Check your answer</summary>

No. The dispatches run later, when the whole command buffer runs, and a set must not change
between recording and running. Each dispatch gets a set of its own.

</details>

`CreatePipelines` makes them. The array of sets is as long as there are dispatches, and it
grows with every step of this chapter:

```cpp
InitializationResult ImageBasedLighting::CreatePipelines()
{
    // Every filter shader reads one thing at binding 0 and writes one image at binding 1.
    const std::array<VkDescriptorSetLayoutBinding, 2> bindings{ {
        { .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1,
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
        { .binding = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .descriptorCount = 1,
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
    } };
    // One set per dispatch, because each reads and writes its own pair of images. For now: the small copies.
    std::array<VkDescriptorSet, IBL_SOURCE_LEVELS> sets{};
    if (!createDescriptorSets(m_context, bindings, m_setLayout, m_pool, sets))
    {
        return InitializationResult::failure("Creating the sky's light's descriptor sets failed.");
    }
    // Handed out in the order Filter dispatches them.
    std::copy_n(&sets[0], IBL_SOURCE_LEVELS, &m_sourceSets[0]);

    const VkPushConstantRange range{
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        .offset     = 0,
        .size       = sizeof(shared::IblFilterParameters),
    };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &m_setLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &range,
    };
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.device, &layoutInfo, nullptr, &pipelineLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the sky's light.");
    }
    m_layout = pipelineLayout;

    m_downsamplePipeline = createComputePipeline(m_context.device, m_pipelineCache, "Sky/SkyDownsample.comp.spv", m_layout);
    if (m_downsamplePipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the sky's light pipelines failed.");
    }
    return InitializationResult::success();
}
```

<details>
<summary>A pool that was one set too small</summary>

`createDescriptorSets` counts its pool by the *layout*. This program once had one that was
counted by hand. At the end of Part 2 there are eleven sets, and ten of them read something,
so the pool had ten samplers. But the layout of the eleventh has a sampler as well, whether
its shader reads it or not, and the set takes it out of the pool. Two drivers let that pass.
The third said `VK_ERROR_OUT_OF_POOL_MEMORY`, and every demo with a sky was gone. The
validation layer said nothing on any of them.

</details>

`WriteSet` fills one set, and `CreateSets` calls it for each. A shader reads in
`SHADER_READ_ONLY_OPTIMAL` and writes in `GENERAL`. (The table in section 7 reads nothing.
Then there is only binding 1 to write.)

```cpp
// One of CreatePipelines' sets: binding 0 `read` (none for the lookup table), binding 1 `write` in GENERAL,
// the layout a storage image is written in.
void ImageBasedLighting::WriteSet(VkDescriptorSet set, VkImageView read, VkImageLayout readLayout, VkSampler sampler,
                                  VkImageView write)
{
    const VkDescriptorImageInfo readInfo{ .sampler = sampler, .imageView = read, .imageLayout = readLayout };
    const VkDescriptorImageInfo writeInfo{ .imageView = write, .imageLayout = VK_IMAGE_LAYOUT_GENERAL };
    const std::array<VkWriteDescriptorSet, 2> writes{ {
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = set, .dstBinding = 1, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &writeInfo },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = set, .dstBinding = 0, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &readInfo },
    } };
    vkUpdateDescriptorSets(m_context.device, read != VK_NULL_HANDLE ? 2 : 1, writes.data(), 0, nullptr);
}

InitializationResult ImageBasedLighting::CreateSets()
{
    // The small copies are made from the sky.
    constexpr VkImageLayout readOnly = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    for (uint32_t level = 0; level < IBL_SOURCE_LEVELS; ++level)
    {
        WriteSet(m_sourceSets[level], m_sky, readOnly, m_skySampler, m_source.levels[level]);
    }
    return InitializationResult::success();
}
```

`Dispatch` runs one invocation for each texel that is written, on six faces:

```cpp
// One dispatch: an invocation per texel written, over `layers` faces (6 for a cube, 1 for the table).
void ImageBasedLighting::Dispatch(VkCommandBuffer commandBuffer, VkPipeline pipeline, VkDescriptorSet set,
                                  const shared::IblFilterParameters& parameters, uint32_t layers)
{
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_layout, 0, 1, &set, 0, nullptr);
    vkCmdPushConstants(commandBuffer, m_layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(parameters), &parameters);
    const uint32_t groups = groupCount(parameters.size, IBL_GROUP_SIZE);
    vkCmdDispatch(commandBuffer, groups, groups, layers);
}
```

**Write `Filter`**, the function that all of this is for. For now it is a barrier, a loop
over the four small copies, and another barrier. Work out both barriers with Chapter 4's
three questions. (For the next checkpoint it is the *background* that reads a small copy, in
its fragment shader.) And do the four dispatches need barriers between them?

<details>
<summary><code>Filter</code>, for now</summary>

```cpp
void ImageBasedLighting::Filter(VkCommandBuffer commandBuffer)
{
    // Before: a write after a read. The last frame's draws, or the last Filter, may still be reading. Every
    // texel is written again, so UNDEFINED.
    transitionImage(commandBuffer, m_source.image,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // The four small copies, each straight from the sky.
    for (uint32_t level = 0; level < IBL_SOURCE_LEVELS; ++level)
    {
        const uint32_t size = IBL_SOURCE_SIZE >> level;   // 32, 16, 8, 4
        Dispatch(commandBuffer, m_downsamplePipeline, m_sourceSets[level], { .size = size, .taps = SKY_FACE_SIZE / (2 * size) });
    }

    // After: a read after a write. For now it is the background's fragment shader that reads them.
    transitionImage(commandBuffer, m_source.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
}
```

Between the four there is none. Each writes a level of its own, and all of them only read
the sky. And the sky is ready: Chapter 23's second barrier already names `COMPUTE_SHADER`.

</details>

`Update` decides whether there is anything to do:

```cpp
void ImageBasedLighting::Update(VkCommandBuffer commandBuffer, bool skyBaked)
{
    if (!skyBaked) { return; }   // what was added up for this sky still holds
    Filter(commandBuffer);
}
```

In `Initialize`, before its last line:

```cpp
    if (auto result = CreatePipelines(); !result)  { return result; }   // section 3
    if (auto result = CreateSets(); !result)       { return result; }   // sections 3 and 6
```

And in `Sky::Update`, right after the block `if (changed)`:

```cpp
    // Chapter 24: the sky's light, made again from the sky just baked - and only then.
    m_lighting.Update(commandBuffer, changed);
```

To see a small copy, show it as the background, for this checkpoint only. In the public part
of `ImageBasedLighting`:

```cpp
    // Checkpoint 4 only: one of the small copies, as a cube.
    VkImageView SmallSky(uint32_t level) const { return m_source.levels[level]; }
```

and in `Sky::Initialize`, before its last line:

```cpp
    // Checkpoint 4 only: the background shows a small copy of the sky.
    const VkDescriptorImageInfo smallSky{ m_cubeSampler, m_lighting.SmallSky(1), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    const VkWriteDescriptorSet  write{
        .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet          = m_drawSet,
        .dstBinding      = 0,
        .descriptorCount = 1,
        .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .pImageInfo      = &smallSky,
    };
    vkUpdateDescriptorSets(m_context.device, 1, &write, 0, nullptr);
```

### Checkpoint 4: what is left of a sky

Run `GenerateProjects.bat`, build, and open `MaterialSweep.usda` with the sky on
**Environment**. This is the copy that your sum will read, 16 texels a side. The disc with
"−Z" on it is a soft yellow patch, and where the letters stood is a grey smudge. Now take
`SmallSky(3)`, which has 4 texels a side. **Predict** what is left.

<details>
<summary>What you see</summary>

Neither disc nor letters, only a yellow that fades into the colors around it. It is still
the average of all of them, and it is still in the right place. Look around: green above,
red towards +X.

</details>

If the background is black, nothing was written: is `Update` called, and is it told
`changed`? If the layer reports `SYNC-HAZARD-READ-AFTER-WRITE` at the draw, look at the
second barrier's destination.

Take both pieces out again.

---

## 4. The diffuse cube, and the switch

The sum will write into a cube, and the mesh shaders will read it. Build the way from the
cube to the pixels first, and let it start, for now, at a cube that you know: the sky's own.
Then you can see whether the way is right before you trust it with your sum.

### Set 0, binding 10

**Work it out:** set 0 has the bindings 0 to 4. Why should the next one not be 5? Think of
Chapter 22's lighting pass, which includes `FrameBlock.glsl` and `Lights.glsl`.

<details>
<summary>Check your answer</summary>

That pass has a set of its own, but it uses set 0's numbers for what the two share, so that
the same includes work in it. Its own images are at 5 to 9. If the numbers from 10 on are
new in both, a number means one thing everywhere. A layout may leave out numbers.

</details>

In `SceneRenderer::CreateFrameResources`, after binding 4, and in the pool. (Part 2 adds two
more, so make room for three.)

```cpp
        // Chapter 24: the sky's light - the diffuse cube, the specular cube, the lookup table. Numbered from
        // 10 so that no number means one thing here and another in Chapter 22's lighting set (5 to 9).
        { .binding = 10, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1,
          .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT },
```

```cpp
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 3 * FRAMES_IN_FLIGHT },   // Chapter 24: bindings 10-12
```

The renderer knows nothing of the sky. So a demo brings the two together, once, with a new
function. In `SceneRenderer.h`, after `WriteLights`, with
`"PillowFort/VulkanGraphics/ImageBasedLighting.h"` included:

```cpp
    // Chapter 24. In Setup, after this and the demo's Sky are initialized: points set 0's bindings 10-12 at
    // the sky's light. Required in any demo that draws with the mesh pipelines, whose shader names them.
    void SetImageBasedLighting(const ImageBasedLighting& lighting);
```

```cpp
// Chapter 24: set 0's bindings 10, 11, and 12, in every frame in flight's set. In Setup, after Initialize
// and after the sky's: they never change afterwards, because Filter rewrites the images, not the views.
void SceneRenderer::SetImageBasedLighting(const ImageBasedLighting& lighting)
{
    const VkDescriptorImageInfo diffuse  = lighting.DiffuseInfo();
    for (const VkDescriptorSet set : m_frameSets)
    {
        const VkWriteDescriptorSet writes[] = {
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = set, .dstBinding = 10, .descriptorCount = 1,
              .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &diffuse },
        };
        vkUpdateDescriptorSets(m_context.device, static_cast<uint32_t>(std::size(writes)), writes, 0, nullptr);
    }
}
```

What it writes comes from the light. For now that is the sky:

```cpp
VkDescriptorImageInfo ImageBasedLighting::DiffuseInfo() const
{
    // For now: the sky's own cube.
    return { .sampler = m_skySampler, .imageView = m_sky, .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
}
```

Meshes, the Scene graph and the USD viewer call it in `Setup`, right after their sky's `Initialize`:

```cpp
    m_sceneRenderer.SetImageBasedLighting(m_sky.Lighting());   // Chapter 24: set 0's bindings 10-12
```

and `Sky` hands its light out. In `Sky.h`, after `DrawInOwnPass`:

```cpp
    // Chapter 24: the sky's light, filtered from the cube every time it is baked, for set 0's bindings
    // 10-12. From Initialize on its images are readable; once the sky is on and Update has run, they hold
    // the light of the sky as it is now.
    const ImageBasedLighting& Lighting() const { return m_lighting; }
```

**Every demo that draws meshes has to call it**, also when its sky is off. The mesh shader
names binding 10, and what a shader names must have been written, whether the shader gets to
that line or not.

### The switch

Whether a scene takes its light from the sky is the same for every pixel of a frame. So it
goes where Chapter 15's choice of a model went. In `SharedShaderTypes.h`, beside `BRDF_*`:

```c
/* Chapter 24: FrameData::ambientMode, where the light from everywhere at once comes from. 0 is Chapter 16's
   constant, so a demo that never mentions it draws exactly as before. */
#define AMBIENT_FLAT 0u
#define AMBIENT_SKY  1u
```

at the end of `FrameData`, after `inverseViewProjection`:

```c
    /* Chapter 24: the ambient light's source, the same for every pixel. */
    uint  ambientMode;      /* 352  AMBIENT_*; 0 is Chapter 16's constant */
    uint  padding5;         /* 356  keeps the size a multiple of 16 */
    uint  padding6;         /* 360 */
    uint  padding7;         /* 364 */
```

and the asserts. The first replaces the old one, the second is new:

```c
    static_assert(sizeof(FrameData) == 368, "FrameData layout drifted.");
    static_assert(offsetof(FrameData, ambientMode) == 352, "FrameData alignment drifted.");
```

The checkbox for it belongs to the sky. In `SkySettings`, after `mode`:

```cpp
    bool    lightsScene   = true;   // Chapter 24: the sky, not one constant, is the scene's ambient light
```

in `drawSkyPanel`, after the mode's combo:

```cpp
        changed |= ImGui::Checkbox("Light the scene with the sky", &settings.lightsScene);   // Chapter 24
```

and after `drawSkyPanel`'s declaration, the rule that every demo follows. A sky that is off
lights nothing:

```cpp
// Chapter 24: whether the scene's ambient light comes from the sky - asked for, and a sky to give it.
// A demo turns the answer into FrameData::ambientMode.
inline bool skyLightsScene(const SkySettings& settings)
{
    return settings.lightsScene && settings.mode != SkyMode::Off;
}
```

Each of the three demos puts the answer into its frame's data. In Meshes and the Scene graph
that is after `frameData.ambientColor`, in the viewer after `frameData.brdf`:

```cpp
    frameData.ambientMode    = vulkan_graphics::skyLightsScene(frame.sky) ? AMBIENT_SKY : AMBIENT_FLAT;   // Chapter 24
```

### The shaders' side

The lookup gets an include of its own, `Shaders/Include/ImageBasedLighting.glsl`. It cannot
go into `PreviewSurface.glsl`, because other shaders include that one, and they have no
binding 10:

```glsl
// Shaders/Include/ImageBasedLighting.glsl - Chapter 24. Set 0's bindings 10-12, the sky's light, and the
// ambient term that reads them. Included by the two shaders that shade a material: Mesh.frag.glsl and
// GBuffer.frag.glsl. Never compiled on its own.
#ifndef PF_IMAGE_BASED_LIGHTING_GLSL
#define PF_IMAGE_BASED_LIGHTING_GLSL

#include "ImageBasedLightingTypes.h"   // IBL_SPECULAR_LEVELS
#include "PreviewSurface.glsl"         // SurfaceSample, fresnelEndpoints, schlickFresnel, evaluateAmbient

layout(set = 0, binding = 10) uniform samplerCube skyDiffuse;    // E / pi, for each way a surface can face

vec3 evaluateSkyAmbient(SurfaceSample s, vec3 N, vec3 V, float occlusion)
{
    vec3 diffuseLight = texture(skyDiffuse, N).rgb;   // E / pi from the hemisphere around N (section 1)

    // (a) Lambert: what a white matte surface would show, tinted by the albedo. No reflection at its surface.
    if (s.brdf == BRDF_LAMBERT) { return diffuseLight * occlusion * s.baseColor; }

    // For now: Chapter 15's formula for one ambient color, with the sky's light in its place.
    return evaluateAmbient(s, diffuseLight, occlusion);
}
```

Lambert's line is all there is to a matt surface: the color, times what the sky brings. `V`
waits for Part 2. The file ends with the switch:

```glsl
// Section 4: the ambient term, by the frame's choice. AMBIENT_FLAT is Chapter 16's constant, through Chapter
// 15's evaluateAmbient, unchanged; AMBIENT_SKY is the sky. `mode` is FrameData's, the same for every pixel.
vec3 evaluateAmbientLight(SurfaceSample s, vec3 N, vec3 V, vec3 flatAmbient, float occlusion, uint mode)
{
    if (mode == AMBIENT_SKY) { return evaluateSkyAmbient(s, N, V, occlusion); }
    return evaluateAmbient(s, flatAmbient, occlusion);
}

#endif
```

Two shaders add ambient light. In `Mesh.frag.glsl` everything is there:

```glsl
#include "ImageBasedLighting.glsl"   // Chapter 24: set 0 bindings 10-12, evaluateAmbientLight
```

```glsl
    vec3 color = evaluateAmbientLight(s, N, V, lightHeader.ambient.rgb, occlusion, frame.ambientMode) + emissive;   // Chapter 24
```

Take `skySum` and the include of `CubeMap.glsl` out again, but keep the function somewhere:
you will want it in a moment. The other shader is the G-buffer pass, for the deferred path.
`GBuffer.frag.glsl` gets the same include, and it has no `V` yet:

```glsl
    vec3 V     = normalize(frame.cameraPosition.xyz - worldPosition);   // Chapter 24: the sky's light needs the eye
    vec3 color = evaluateAmbientLight(s, N, V, lightHeader.ambient.rgb, occlusion, frame.ambientMode) + emissive;
```

### Checkpoint 5: is the way right?

Run `GenerateProjects.bat` and build. Open `MaterialSweep.usda`, sky on **Environment**,
**Lambert**, and make the sun black. **Predict** before you look: every ball is chalk, and
`DiffuseInfo` still returns the sky itself. What will you see on the balls?

<details>
<summary>What you see, and what it tells you</summary>

The sky is printed on them. On the side towards you is a blue disc with "+Z" in it, on top a
green one, at the right edge of the left balls a red one. That is section 1's mistake once
more, in a sky where you can see it: each point asks for the one direction that it faces.

But it tells you that the way is right. +Z is on the side towards you, +Y is on top. (The
letters are mirrored. The sky is made to be read from the inside, and you look at a ball
from the outside.)

</details>

- [ ] **Deferred** shows the same as **Forward**.
- [ ] Without the tick at "Light the scene with the sky" each ball has one flat color again.
- [ ] Meshes and the Scene graph run, with the sky on and off, and validation is silent. If
      it says that a descriptor at binding 10 was never written, one of the demos does not
      call `SetImageBasedLighting`.

### The sum, in a better place

Now `skySum` moves to where it belongs. **Work it out:** a compute shader fills the diffuse
cube, one invocation for each texel. `skySum` was given a material, a normal and the way to
your eye. Which of these does the new shader have?

<details>
<summary>Check your answers</summary>

Only the normal. It has a texel, and a texel of a cube is a direction. Here it stands for
the way that a surface faces.

For a matt surface that is enough. In Lambert's model the color stands in front of the sum,
and everything behind it depends on **n** alone. The mesh shader multiplies by the color
later.

</details>

<a id="ch24-sky-sum"></a>

### Attempt CH24-sky-sum: 6144 sums

`Shaders/Sky/SkyConvolve.comp.glsl` begins so:

```glsl
// Shaders/Sky/SkyConvolve.comp.glsl
#version 450
#extension GL_GOOGLE_include_directive : require

#include "CubeMap.glsl"                  // CUBE_FACE_CENTRE, _RIGHT, _DOWN; cubeTexelDirection
#include "ImageBasedLightingTypes.h"     // IblFilterParameters, IBL_KIND_*
#include "PreviewSurface.glsl"           // PI; from section 6 on ggxDistribution

layout(local_size_x = IBL_GROUP_SIZE, local_size_y = IBL_GROUP_SIZE, local_size_z = 1) in;

layout(set = 0, binding = 0) uniform sampler2DArray source;                     // the small copies: x, y, face
layout(set = 0, binding = 1, rgba16f) uniform writeonly imageCube destination;   // the diffuse cube, or a level (section 6)

layout(push_constant) uniform FilterBlock
{
    IblFilterParameters ibl;
};
```

Write its `main()`.

- **n** is the direction through the middle of the texel that you write.
- The loops are those of `skySum`, over `ibl.sourceSize` texels a side.
- The radiance now comes from the small copy: `texelFetch(source, ivec3(x, y, face),
  int(ibl.sourceLevel))`. It reads one texel, without any filter.
- There is no `evaluatePreviewSurface` any more. What did it do for you?
- Store *E* / π.

**Acceptance:** Checkpoint 6.

**Transfer:** `skySum` gave you all three models at once. Could this cube also hold the
highlights that GGX had there?

<details>
<summary>Hint 1: two directions, two cubes</summary>

The texel that you *write* gives **n**. The texels that you *read*, in the loops, give
**l**. They belong to two cubes of different size.

</details>

<details>
<summary>Hint 2: what the function did</summary>

It left out lamps behind the surface, it multiplied by **n** · **l**, and it had the 1/π.

</details>

<details>
<summary>Hint 3: which copy</summary>

The shader does not decide that. It gets `sourceSize` 16 and `sourceLevel` 1, because level
0 has 32 texels a side.

</details>

<details>
<summary>Worked solution: <code>SkyConvolve.comp.glsl</code>, for matt surfaces</summary>

```glsl
void main()
{
    ivec3 texel = ivec3(gl_GlobalInvocationID);
    if (texel.x >= int(ibl.size) || texel.y >= int(ibl.size)) { return; }

    // The direction this texel stands for: the way a surface faces. From section 6 on it may also be the
    // direction in which a mirror looks.
    vec3  N     = cubeTexelDirection(uint(texel.z), (vec2(texel.xy) + 0.5) / float(ibl.size));

    // Section 2: one source texel's area on its face, which runs -1 to 1. Seen from the centre it covers that
    // area, shrunk by its distance squared and by the cosine of its slant: area / d^3 in all.
    float texelArea = (2.0 / float(ibl.sourceSize)) * (2.0 / float(ibl.sourceSize));

    vec3  sum         = vec3(0.0);
    for (uint face = 0u; face < 6u; ++face)
    {
        for (uint y = 0u; y < ibl.sourceSize; ++y)
        {
            for (uint x = 0u; x < ibl.sourceSize; ++x)
            {
                vec2  p           = (vec2(x, y) + 0.5) / float(ibl.sourceSize) * 2.0 - 1.0;   // -1 to 1 across the face
                vec3  onFace      = CUBE_FACE_CENTRE[face] + p.x * CUBE_FACE_RIGHT[face] + p.y * CUBE_FACE_DOWN[face];
                float d2          = dot(onFace, onFace);                                       // distance squared
                vec3  L           = onFace * inversesqrt(d2);
                float NdotL       = dot(N, L);
                if (NdotL <= 0.0) { continue; }                                                // behind the surface

                float solidAngle = texelArea / (d2 * sqrt(d2));
                float weight     = solidAngle * NdotL;
                sum         += weight * texelFetch(source, ivec3(x, y, face), int(ibl.sourceLevel)).rgb;
            }
        }
    }

    // The sum is the irradiance E. The cube keeps E / pi, which is what Chapter 16's ambient color meant.
    vec3 result = sum / PI;
    imageStore(destination, texel, vec4(result, 1.0));
}
```

**The transfer.** No. A highlight depends on where your eye is, and on how rough the surface
is. This cube has one place for each **n**, and no room for more. That is what Part 2 is
about.

</details>

Then the diffuse cube itself. `Initialize` makes it, before the small copies:

```cpp
    if (auto result = CreateCube(m_diffuse, IBL_DIFFUSE_SIZE, 1, VK_IMAGE_VIEW_TYPE_CUBE, "diffuse"); !result)
    {
        return result;
    }
```

`CreatePipelines` needs one more set, and hands it out after the small copies' sets:

```cpp
    // One set per dispatch, because each reads and writes its own pair of images. For now: the small copies,
    // and the diffuse sum.
    std::array<VkDescriptorSet, IBL_SOURCE_LEVELS + 1> sets{};
```

```cpp
    m_diffuseSet      = sets[IBL_SOURCE_LEVELS];
```

and a second pipeline, with the check for both:

```cpp
    m_convolvePipeline   = createComputePipeline(m_context.device, m_pipelineCache, "Sky/SkyConvolve.comp.spv", m_layout);
    if (m_downsamplePipeline == VK_NULL_HANDLE || m_convolvePipeline == VK_NULL_HANDLE)
```

`CreateSets` begins with the sampler that the mesh shaders will use, and ends with the new set:

```cpp
    // One sampler for everything the mesh shaders read here: linear within a level and between levels,
    // which is what blends two roughness steps of the specular cube (section 6). Clamped at the edges.
    const VkSamplerCreateInfo samplerInfo{
        .sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter    = VK_FILTER_LINEAR,
        .minFilter    = VK_FILTER_LINEAR,
        .mipmapMode   = VK_SAMPLER_MIPMAP_MODE_LINEAR,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .maxLod       = static_cast<float>(IBL_SPECULAR_LEVELS - 1),
    };
    VkSampler sampler = VK_NULL_HANDLE;
    if (vkCreateSampler(m_context.device, &samplerInfo, nullptr, &sampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateSampler failed for the sky's light.");
    }
    m_sampler = sampler;
```

```cpp
    WriteSet(m_diffuseSet, m_source.sampled, readOnly, m_sampler, m_diffuse.levels[0]);
```

And `DiffuseInfo` returns the right cube at last:

```cpp
VkDescriptorImageInfo ImageBasedLighting::DiffuseInfo() const
{
    return { .sampler = m_sampler, .imageView = m_diffuse.sampled, .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
}
```

**Now `Filter`.** After the four small copies comes a fifth dispatch, the sum. **Work out
its barriers**, for both images. What has to wait for what, and who reads the small copies
now?

<details>
<summary>Check your answers</summary>

| Barrier | What came before | What comes after | Layout |
| --- | --- | --- | --- |
| Before everything, for both images | `FRAGMENT_SHADER \| COMPUTE_SHADER`, `NONE`: the last frame's draws may still read the diffuse cube, and the last sum the small copies | `COMPUTE_SHADER`, storage write | `UNDEFINED` to `GENERAL` |
| Between, for the small copies | `COMPUTE_SHADER`, storage write | **`COMPUTE_SHADER`**, sampled read: it is the sum that reads them, and no longer the background | `GENERAL` to `SHADER_READ_ONLY_OPTIMAL` |
| After the sum, for the diffuse cube | `COMPUTE_SHADER`, storage write | `FRAGMENT_SHADER`, sampled read. Name `COMPUTE_SHADER` as well: Chapter 50 will read it there | `GENERAL` to `SHADER_READ_ONLY_OPTIMAL` |

```cpp
void ImageBasedLighting::Filter(VkCommandBuffer commandBuffer)
{
    // Before: a write after a read. Last frame's draws sampled the diffuse cube, perhaps still running; the
    // last Filter's sums sampled the source chain. Every texel is written again, so UNDEFINED.
    for (const VkImage image : { m_source.image, m_diffuse.image })
    {
        transitionImage(commandBuffer, image,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    }

    // Section 3: the four small copies the sums read, each straight from the sky. Each dispatch writes its
    // own level and reads only the sky, so none waits for another: no barrier between them.
    for (uint32_t level = 0; level < IBL_SOURCE_LEVELS; ++level)
    {
        const uint32_t size = IBL_SOURCE_SIZE >> level;   // 32, 16, 8, 4
        Dispatch(commandBuffer, m_downsamplePipeline, m_sourceSets[level], { .size = size, .taps = SKY_FACE_SIZE / (2 * size) });
    }

    // Between: a read after a write. The sums below sample what the downsamples just wrote.
    transitionImage(commandBuffer, m_source.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);

    // Section 4: the diffuse cube, summed over the 16 x 16 source level.
    Dispatch(commandBuffer, m_convolvePipeline, m_diffuseSet,
             { .size = IBL_DIFFUSE_SIZE, .sourceSize = IBL_SOURCE_SIZE >> 1, .sourceLevel = 1, .kind = IBL_KIND_DIFFUSE });

    // After: a read after a write. The mesh shaders sample the diffuse cube in their fragment stage; a later
    // chapter's compute shader may too.
    for (const VkImage image : { m_diffuse.image })
    {
        transitionImage(commandBuffer, image,
                        VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                        VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }
}
```

(The two lists have loops because Part 2 adds a cube to each.)

</details>

<details>
<summary>The first barrier, and why the layer does not miss half of it</summary>

Take `FRAGMENT_SHADER` out of the first barrier's source, and the layer stays silent.
Chapter 23's barrier before the bake has already made the compute stage wait for every
earlier fragment shader, and this one goes on from there: the two *chain* (Chapter 21,
section 5). Leave it in all the same. A function should be right without knowing what was
recorded before it. If you take it out of both barriers, the layer reports
`SYNC-HAZARD-WRITE-AFTER-READ`.

</details>

<a id="ibl-matte-checkpoint"></a>

### Checkpoint 6: the right light, in every scene

Run `GenerateProjects.bat` and build. The sky is on **Environment**, the model is **Lambert**.

- [ ] `SkyTest.usda` reads what it did at checkpoint 2: the floor (169, 213, 169), the front
      of the box (169, 169, 213), its left side (102, 169, 169). (Here and there it is 1
      less now, because the script rounded the numbers in its picture down. Give or take 1.)
- [ ] The row "Scene / G-buffer" is back near what it was before you added anything up.
- [ ] In `MaterialSweep.usda` the letters are gone. Each point of a ball has the soft color
      of the half of the sky in front of it.
- [ ] **Forward** and **Deferred** show the same.
- [ ] In Meshes, with **Sun sky**, set the sun's elevation to 25°. (Meshes has no choice of
      model, and draws with **GGX**.) Along the lower edge of the picture the floor is
      (109, 116, 142), the blue of the sky above it. Without the tick it is (111, 110, 111).
      At 10° the two are (75, 84, 113) and (81, 82, 86): the sky gets darker with the sun,
      the ambient color knows nothing of that.
- [ ] **Is validation awake?** In the barrier *between*, change the destination from
      `COMPUTE_SHADER` to `FRAGMENT_SHADER`. The layer must report
      `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDispatch`. (If it says nothing, it does not
      look at what shaders read: Chapter 20, section 5.) Put it back.

---

<a id="ibl-reflections"></a>

# Part 2 — Reflections (sections 5–9)

## 5. What a rough surface reflects: the split sum

**This section has no code.** It turns the rest of checkpoint 2's sum, the highlights, into
two things that can be made ahead of time.

Look at the gold in `MaterialSweep.usda` under **GGX**. It is as soft as the chalk. A metal
has no chalk part, so all it does now is to send back *F0* of the light from half of the
sky. But smooth gold is a mirror.

### A mirror, and a lobe

**Work it out:** a mirror lies on the floor, and the way from it to your eye is **v** = (0,
0.6, 0.8). From which direction did the light come that you see in it?

<details>
<summary>Check your answer</summary>

From (0, 0.6, −0.8), as high as your eye and on the other side. In general it is **r** = 2
(**n** · **v**) **n** − **v**. GLSL has that as `reflect(-V, N)`. It wants the direction
*towards* the surface, hence the minus.

</details>

A rough surface is made of little mirrors that face a little to all sides of **n** (Chapter
15, section 9). Each of them shows you its own direction. So you do not see the one point of
the sky at **r** but a patch around it, blurred: the lobe.

**Work it out:** suppose you wanted to keep these answers ahead of time, as for the matt
light. They depend on **v** as well now, and **v** has as many directions as **n**. How many
sums is that? And on what else do they depend?

<details>
<summary>Check your answer</summary>

6144 · 6144 is 38 million. And that is for one roughness and one *F0*.

</details>

### Two averages in place of one sum

In the sum there are two numbers for each direction of the lobe: how bright the sky is
there, and how much of it the surface sends to you. They are multiplied, and then everything
is added up. **The trick is to average each of the two by itself, and to multiply the
averages:**

what you see ≈ (the sky, averaged over the lobe) × (how much of an even sky would come back)

That is called the **split sum**. The first factor knows nothing of the material but its
roughness. The second knows nothing of the sky. That is what you gain. **Work it out:** what
do you lose? Take three little mirrors. The first has half of the lobe, the two others have
a quarter each. They send back 0.8, 0.8 and 0.4 of what they see, because the third is half
hidden behind others. First they see an even sky: 2, 2 and 2. Then a lamp stands in front of
the third: 2, 2 and 10. What is the true sum each time, and what is the product of the two
averages?

<details>
<summary>Check your answers</summary>

| | The true sum | Average of the sky | times the average of what comes back |
| --- | --- | --- | --- |
| Even sky | ½ · 2 · 0.8 + ¼ · 2 · 0.8 + ¼ · 2 · 0.4 = 1.4 | 2 | 2 · 0.7 = 1.4 |
| With the lamp | ½ · 2 · 0.8 + ¼ · 2 · 0.8 + ¼ · 10 · 0.4 = 2.2 | 4 | 4 · 0.7 = 2.8 |

Under an even sky nothing is lost. The lamp stands just where the surface hides it, and the
averages do not know of each other. So the product is a quarter too bright.

</details>

As a formula, with Chapter 15's *D*, *G* and *F*:

$$
L_{\text{reflected}} \approx
\underbrace{\frac{\int L(\mathbf{l})\thinspace D\thinspace(\mathbf{n} \cdot \mathbf{l})\thinspace d\omega}{\int D\thinspace(\mathbf{n} \cdot \mathbf{l})\thinspace d\omega}}_{\text{the sky, averaged over the lobe}}
\times
\underbrace{\int \frac{D\thinspace G\thinspace F}{4\thinspace(\mathbf{n} \cdot \mathbf{l})(\mathbf{n} \cdot \mathbf{v})}\thinspace(\mathbf{n} \cdot \mathbf{l})\thinspace d\omega}_{\text{how much of an even sky comes back}}
$$

### And one more simplification

The shape of the lobe depends on how flat you look at the surface. The first factor would
have to know that as well. So it pretends that you always look straight at it: **n** = **v**
= **r**. Then the lobe is round and lies around **r**, and for each roughness one cube is
enough, asked by **r**.

When you look along a rough floor, that is wrong, and you can see it:

![A light reflected in a rough floor, seen at a low angle. The real reflection is a tall streak, long toward the viewer and narrow across; the split sum's reflection is a round blob around r.](images/rough-reflection-streak-and-blob.svg)

The real thing is a tall streak, like the lights of a town on a wet street. Yours will be a
round blob. (Some engines bend the lookup from **r** towards **n** when the surface is
rough. That puts the blob into the right place, and it is still round.)

---

## 6. The specular cube: a level per roughness

The first factor is a blurred sky for each roughness. The rougher, the more it is blurred,
and the more it is blurred, the fewer texels it needs. A mip chain has just that shape. So
it is one cube with five levels: level 0 for a roughness of 0, level 4 for a roughness of 1.

### First only the mirror

Level 0 blurs nothing. It is the sky itself, only smaller, with 128 texels a side, and you
have the shader for that. **Write it.** All of it goes as it did for the diffuse cube:

- the cube, its set and its `SpecularInfo()`. While you are at the sets, make them for all
  five levels: level 0 reads the sky, and the other four will read the small copies;
- in `Filter`, the new cube is in both lists of barriers, and level 0 is made right after
  the small copies;
- in `Shutdown`, what you made goes;
- in the renderer, binding 11 stands beside binding 10: in the layout, and in
  `SetImageBasedLighting`. The pool has room already.

<details>
<summary>The specular cube, and binding 11</summary>

```cpp
// ImageBasedLighting.h, for section 6. Public, after DiffuseInfo:
    VkDescriptorImageInfo SpecularInfo() const;   // set 0's binding 11

// Private, after m_diffuse:
    IblCube       m_specular;                           // IBL_SPECULAR_SIZE, IBL_SPECULAR_LEVELS levels

// Private, after m_diffuseSet:
    VkDescriptorSet                                m_specularBaseSet = VK_NULL_HANDLE;   // sky -> level 0
    std::array<VkDescriptorSet, IBL_SPECULAR_LEVELS> m_specularSets{};                   // small copies -> levels 1 to 4; [0] unused
```

`Initialize`, after the small copies:

```cpp
    // Section 6: the specular cube, a level per roughness.
    if (auto result = CreateCube(m_specular, IBL_SPECULAR_SIZE, IBL_SPECULAR_LEVELS, VK_IMAGE_VIEW_TYPE_CUBE, "specular");
        !result)
    {
        return result;
    }
```

`CreatePipelines`, in place of the array of sets, and after `m_diffuseSet`:

```cpp
    // One set per dispatch: the small copies, the diffuse sum, and the specular cube's level 0 and its four sums.
    std::array<VkDescriptorSet, IBL_SOURCE_LEVELS + 1 + IBL_SPECULAR_LEVELS> sets{};
```

```cpp
    m_specularBaseSet = sets[IBL_SOURCE_LEVELS + 1];                                         // section 6
    std::copy_n(&sets[IBL_SOURCE_LEVELS + 2], IBL_SPECULAR_LEVELS - 1, &m_specularSets[1]);   // section 6
```

`CreateSets`, before its last line:

```cpp
    // Section 6: level 0 of the specular cube, straight from the sky.
    WriteSet(m_specularBaseSet, m_sky, readOnly, m_skySampler, m_specular.levels[0]);
```

`Filter`: the lists become `{ m_source.image, m_diffuse.image, m_specular.image
}` before, and `{ m_diffuse.image, m_specular.image }` after. After the loop over the small
copies:

```cpp
    // Section 6: the specular cube's level 0, the mirror, is a copy too.
    Dispatch(commandBuffer, m_downsamplePipeline, m_specularBaseSet,
             { .size = IBL_SPECULAR_SIZE, .taps = SKY_FACE_SIZE / (2 * IBL_SPECULAR_SIZE) });
```

`Shutdown`: `DestroyCube(m_specular);` between the two others. And with the sets at its end,
`m_specularBaseSet = VK_NULL_HANDLE;` before `m_sourceSets`, and
`m_specularSets.fill(VK_NULL_HANDLE);` after `m_diffuseSet`.

```cpp
VkDescriptorImageInfo ImageBasedLighting::SpecularInfo() const
{
    return { .sampler = m_sampler, .imageView = m_specular.sampled, .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
}
```

`SceneRenderer::CreateFrameResources`, after binding 10:

```cpp
        { .binding = 11, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1,
          .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT },
```

`SetImageBasedLighting`, after `diffuse`, and after the write of binding 10:

```cpp
    const VkDescriptorImageInfo specular = lighting.SpecularInfo();
```

```cpp
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = set, .dstBinding = 11, .descriptorCount = 1,
              .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &specular },
```

</details>

In `ImageBasedLighting.glsl`, after binding 10:

```glsl
layout(set = 0, binding = 11) uniform samplerCube skySpecular;   // the sky blurred for each roughness, a level each
```

<a id="ch24-mirror"></a>

### Attempt CH24-mirror: what a mirror sees

In `evaluateSkyAmbient`, the last line, "for now", goes. In its place:

- Look up the sky at **r**, with `textureLod` and level 0, whatever the roughness. The
  levels come next.
- How much does the surface send back? That is Schlick's *F* between *F0* and *F90*, and it
  wants **v** · **h**. Here only one little mirror counts, the one that sends **r** to
  **v**. Which way does it face?
- What is reflected at the surface cannot go in as well, so the chalk part gets the rest.
  Metals have no chalk part.
- `occlusion` darkens both.

**Acceptance:** Checkpoint 7.

**Transfer:** you walk half way round a ball. Where on it was the green disc of +Y at
checkpoint 5, before and after your walk? And where is it now?

<details>
<summary>Hint 1: which little mirror</summary>

**r** is **v** mirrored at **n**. So the one that does it faces **n**. Then **h** = **n**,
and **v** · **h** is **n** · **v**.

</details>

<details>
<summary>Hint 2: what there is already</summary>

`fresnelEndpoints(s, f0, f90)` and `schlickFresnel(f0, f90, x)` from Chapter 15.

</details>

<details>
<summary>Hint 3: when you look along the surface</summary>

**n** · **v** may come out as 0 or a little below. Keep it at 0.0001 or above, as Chapter 15 does.

</details>

<details>
<summary>Worked solution: the end of <code>evaluateSkyAmbient</code>, for now</summary>

```glsl
    float NdotV = max(dot(N, V), 1e-4);
    vec3  R     = reflect(-V, N);                    // the mirror direction: where the reflection gathers
    vec3  f0;
    vec3  f90;
    fresnelEndpoints(s, f0, f90);

    vec3 reflectance   = schlickFresnel(f0, f90, NdotV);
    vec3 specularLight = textureLod(skySpecular, R, 0.0).rgb;   // for now: a mirror, whatever the roughness

    // What the top of the surface reflects does not reach the diffuse part below it; metals have none.
    vec3 diffuse = (1.0 - reflectance) * (1.0 - s.metallic) * s.baseColor * diffuseLight;
    return occlusion * (diffuse + reflectance * specularLight);
}
```

**The transfer.** At checkpoint 5 it stayed on top, because it belonged to the ball: there
the surface faces up. Now it is where **r** points up, halfway between the top of the ball
and the side that faces *you*. So it has walked round the ball with you.

</details>

### Checkpoint 7: mirrors everywhere

Build, and open `MaterialSweep.usda`: **Environment**, a black sun, **GGX**.

- [ ] Go close to the balls of gold. Each has the green disc near its top, and you can read
      what is in it. All five are alike, also the one on the right, whose roughness is 1.
- [ ] The plastic has the same picture over its color, but faintly. It sends back 4 % where
      you look straight at it, and much more at its edge.
- [ ] **Blinn-Phong** shows the same as **GGX** for now. **Lambert** is as before.

### Then a blur for each roughness

How much must each level blur? **Work it out:** half of GGX's little mirrors are tilted
against **n** by less than *t*, with tan *t* = α. (Section 7 comes back to that.) A mirror
that is tilted by *t* turns the light by 2*t*. How far from **r** is that, for a roughness
of 0.25, of 0.5 and of 1? And how many degrees does one texel cover in the middle of a face,
in the small copy with 32 texels a side?

<details>
<summary>Check your answers</summary>

α is the square of the roughness: 0.0625, 0.25 and 1. That makes *t* = 3.6°, 14° and 45°, so
7°, 28° and 90° from **r**.

The texel is 2/32 wide and 1 away, so it covers 3.6°.

</details>

For a roughness of 0.25 the lobe covers a few texels of the finest small copy. For 0.5 it is
four times as wide, and a copy with half as many texels a side does as well. So it goes on,
and each level gets half as many texels itself:

| Level | Texels a side | Roughness | Half of the little mirrors look within | It adds up |
| --- | --- | --- | --- | --- |
| 0 | 128 | 0 | a mirror | nothing: a copy of the sky |
| 1 | 64 | 0.25 | 7° of **r** | the copy with 32 texels a side |
| 2 | 32 | 0.5 | 28° | the one with 16 |
| 3 | 16 | 0.75 | 59° | the one with 8 |
| 4 | 8 | 1 | 90° | the one with 4 |

**Work it out:** level 1 has 6 · 64 · 64 texels, and each adds up all 6 · 32 · 32 texels of
its copy. How many terms is that? And level 2?

<details>
<summary>Check your answers</summary>

151 million, and 9.4 million. Each level is a sixteenth of the one before. So nine tenths of
the whole work is level 1.

</details>

<a id="ch24-lobe"></a>

### Attempt CH24-lobe: the sky through a rough mirror

`SkyConvolve` adds up a sky around a direction already. Give it its second kind,
`ibl.kind == IBL_KIND_SPECULAR`.

- The direction of the texel that you write is **r**, and since section 5 it is **n** and
  **v** as well. So for a direction **l**, the half vector is halfway between **n** and
  **l**.
- Each direction counts by Ω and by its cosine, as before. Now it also counts by how many of
  the little mirrors face its half vector: `ggxDistribution(NdotH, alpha)`, with α the
  square of `ibl.roughness`.
- The result is an *average* of the sky this time. What do you divide by, in place of π?
  Think of what has to come out under an even sky.
- `CreateSets` fills the sets of levels 1 to 4: they read the small copies, and each writes
  one level.
- `Filter` runs them after the diffuse sum. The roughness of level *k* is *k* / 4. Its copy
  has half as many texels a side, and is level *k* − 1 of the small copies.
- In the include, `float specularLevel(float roughness)` goes the other way, from a
  roughness to a level. `evaluateSkyAmbient` asks for that level. As in Chapter 15, no
  roughness is below `MIN_ROUGHNESS`.

**Acceptance:** Checkpoint 8.

**Transfer:** at a roughness of 0.25, 95 % of the little mirrors look within 30° of **r**.
What part of the whole sky is that? What does it say about level 1's 151 million terms? (A
round patch that reaches *t* from its middle covers (1 − cos *t*) / 2 of all directions.)

<details>
<summary>Hint 1: the half vector</summary>

`normalize(N + L)`. It is not needed for matt surfaces, so it goes inside an `if`.

</details>

<details>
<summary>Hint 2: an average with weights</summary>

Add up the weights as well, and divide by their sum at the end. Then an even sky comes out
as it went in.

</details>

<details>
<summary>Hint 3: a level that does not exist</summary>

`specularLevel` returns a `float`. For a roughness of 0.375 it is 1.5, and the sampler
blends level 1 with level 2. (`VK_SAMPLER_MIPMAP_MODE_LINEAR`; that is why.)

</details>

<details>
<summary>Worked solution: five skies</summary>

In `SkyConvolve.comp.glsl`, after the line with `N`, and after the one with `sum`:

```glsl
    float alpha = ibl.roughness * ibl.roughness;
```

```glsl
    float totalWeight = 0.0;
```

and from the solid angle to the end:

```glsl
                float solidAngle = texelArea / (d2 * sqrt(d2));
                float weight     = solidAngle * NdotL;
                if (ibl.kind == IBL_KIND_SPECULAR)
                {
                    weight *= ggxDistribution(dot(N, normalize(N + L)), alpha);   // how much of the lobe points here
                }
                sum         += weight * texelFetch(source, ivec3(x, y, face), int(ibl.sourceLevel)).rgb;
                totalWeight += weight;
            }
        }
    }

    // Diffuse: the sum is the irradiance E; the cube keeps E / pi, the radiance of an even sky that would
    // deliver it, which is what Chapter 16's ambient color meant. Specular: an average, weighted by the lobe.
    vec3 result = ibl.kind == IBL_KIND_DIFFUSE ? sum / PI : sum / max(totalWeight, 1e-20);
    imageStore(destination, texel, vec4(result, 1.0));
}
```

`CreateSets`, before its last line:

```cpp
    for (uint32_t level = 1; level < IBL_SPECULAR_LEVELS; ++level)
    {
        WriteSet(m_specularSets[level], m_source.sampled, readOnly, m_sampler, m_specular.levels[level]);
    }
```

`Filter`, after the diffuse sum:

```cpp
    // Section 6: each specular level, summed over the source level half its size, for its own roughness.
    for (uint32_t level = 1; level < IBL_SPECULAR_LEVELS; ++level)
    {
        const uint32_t size = IBL_SPECULAR_SIZE >> level;   // 64, 32, 16, 8
        Dispatch(commandBuffer, m_convolvePipeline, m_specularSets[level],
                 { .size        = size,
                   .sourceSize  = size / 2,
                   .sourceLevel = level - 1,
                   .kind        = IBL_KIND_SPECULAR,
                   .roughness   = static_cast<float>(level) / static_cast<float>(IBL_SPECULAR_LEVELS - 1) });
    }
```

`ImageBasedLighting.glsl`, after binding 11:

```glsl
// Section 6: the specular cube's level for a roughness. Level k was filtered for roughness k / 4; between two
// levels the sampler blends them.
float specularLevel(float roughness)
{
    return roughness * float(IBL_SPECULAR_LEVELS - 1u);
}
```

`evaluateSkyAmbient`, after `R`, and in place of the lookup "for now":

```glsl
    float roughness = max(s.roughness, MIN_ROUGHNESS);
```

```glsl
    vec3 specularLight = textureLod(skySpecular, R, specularLevel(roughness)).rgb;
```

**The transfer.** (1 − cos 30°) / 2 = 0.067. So more than nine in ten of these terms add
next to nothing. A loop that visits only the texels near **r** would get the same picture
for a tenth of the work. Here it stays as it is: it is short, and it runs only when the sky
changes.

</details>

### Checkpoint 8: mirrors only where it is smooth

Build, and look at the gold of `MaterialSweep.usda` again, with the same settings.

- [ ] From left to right it goes from a mirror to soft colors. The second ball still has the
      discs, blurred.
- [ ] There are no sparks on the smooth balls, unlike at checkpoint 2.
- [ ] **Which level does the leftmost ball read?** Its roughness is 0. Look at the edges of
      its discs.
- [ ] Now compare with your picture of checkpoint 2. **What is still wrong** on the right,
      and what does the new code not know?

<details>
<summary>Check your answers</summary>

No roughness goes below 0.05, so it reads level 0.05 · 4 = 0.2. That is four parts mirror
and one part of level 1, a faint haze around everything sharp. It is not quite a mirror.

The rough balls are far too bright, the last one two to three times. At checkpoint 2 they
got darker the rougher they were. On a rough surface the little mirrors stand in each
other's way. That is *G*. It belongs to the second factor, and there is only Schlick's *F*
in its place now.

</details>

<details>
<summary>Between two levels</summary>

A roughness of 0.375 gets a mix of two blurs, and not the blur that belongs to it. It shows
most between levels 0 and 1. A surface that is a little rough shows a sharp picture laid
over a blurred one, where it should show one picture with a slight blur. More levels would
help, or a curve in place of `roughness * 4`.

</details>

---

## 7. The lookup table: equal shares of a lobe

The second factor: the sky is 1 everywhere, and how much of it does the surface send to you?
There is no sky in this question. So it can be answered once, when everything is set up,
whatever the sky does later.

**Work it out:** what does the answer depend on? *F0* and *F90* are colors, and there is one
more for every new material. Write Schlick's formula with *w* = (1 − **v** · **h**)⁵, and
get the two out of the sum.

<details>
<summary>Check your answer</summary>

*F* = *F0* + (*F90* − *F0*) · *w* = *F0* · (1 − *w*) + *F90* · *w*. So the whole is ***F0* ·
A + *F90* · B**. A adds up the lobe with (1 − *w*) and B adds it up with *w*:

$\displaystyle A = \int \frac{D\thinspace G\thinspace(1 - w)}{4\thinspace(\mathbf{n} \cdot \mathbf{v})}\thinspace d\omega, \qquad B = \int \frac{D\thinspace G\thinspace w}{4\thinspace(\mathbf{n} \cdot \mathbf{v})}\thinspace d\omega$

Both are plain numbers, and they depend only on **n** · **v** and on the roughness. That is
a table with two numbers in each place, here 64 × 64.

</details>

**And for a perfect mirror:** only one little mirror counts, the one that faces **n**, and
nothing hides it. You look at it with **n** · **v** = 0.5. What are A and B?

<details>
<summary>Check your answer</summary>

**v** · **h** is 0.5 as well, so *w* = 0.5⁵ = 0.031. A = 0.969 and B = 0.031. For a mirror
*F0* · A + *F90* · B is Schlick's formula at **n** · **v**, which is what your shader has
now. The table is for all the others.

</details>

### Where to put the points

**Work it out:** you know a way to add up over all directions, 1536 lamps. In the middle of
a face they are 7° apart. In the smoothest row, at a roughness of 0.05, half of the little
mirrors are tilted by less than 0.14°. What will happen?

<details>
<summary>Check your answer</summary>

What you saw on the smooth ball at checkpoint 2. The lobe falls between the points, or one
of them happens to hit it. To have a hundred points in it, you would need more than ten
million all around.

</details>

So put the points where the lobe is. For GGX there is a formula for how much of it lies
within an angle *t* of **n**:

$$
\text{share}(t) = \frac{\tan^2 t}{\alpha^2 + \tan^2 t}
$$

Take it as given, and try it out. At *t* = 0 it is 0, towards 90° it comes close to 1, and
it is one half where tan *t* = α. That was section 6's rule.

Now cut the lobe into 64 rings around **n** that hold the same share each, 1/64. In the
middle of ring *i* the share is *s* = (*i* + ½) / 64, and so tan² *t* = α² *s* / (1 − *s*).
**Work it out** for only four rings, *s* = 1/8, 3/8, 5/8 and 7/8, and a roughness of 0.5. At
which angles are they?

<details>
<summary>Check your answer</summary>

α = 0.25, and tan *t* = 0.25 · √(*s* / (1 − *s*)) = 0.094, 0.19, 0.32, 0.66. That is 5°,
11°, 18° and 33°. They are close together near **n**, where most of the little mirrors are,
and far apart outside.

</details>

Spread 64 points around each ring. That makes 4096, and **each of them stands for the same
share of the lobe**. So *D* need not be in the sum any more. Where there are many little
mirrors, there are many points. To put the points where what you add up is large, and then
to count them all alike, is called **importance sampling**. (Chapter 33 does it with random
points.)

A point is a little mirror with the normal **h**. It turns **v** into **l** = 2 (**v** ·
**h**) **h** − **v**. If **l** points below the surface, it adds nothing. If not, what is
left of the BRDF for it is

$$
g = \frac{G\thinspace(\mathbf{v} \cdot \mathbf{h})}{(\mathbf{n} \cdot \mathbf{v})(\mathbf{n} \cdot \mathbf{h})}
$$

A gets (1 − *w*) · *g*, and B gets *w* · *g*.

<details>
<summary>Where this comes from</summary>

Chapter 15's highlight, times the light's cosine, is *D* *G* *F* / (4 **n** · **v**). What
`share` measures, and what the points stand for, is *D* times the cosine of the little
mirror, **n** · **h**. Only *D* was in the formula. So it goes, and the cosine has to be
divided out again.

And the sum goes over directions of the *light*, while the points are directions of
*normals*. A small patch of normals throws its light into a patch of directions that is 4
(**v** · **h**) times as large. That brings in **v** · **h**, and takes the 4 away. (It is
why Chapter 15's formula has a 4.)

</details>

<a id="ch24-specular-lut"></a>

### Attempt CH24-specular-lut: how much of an even sky comes back

`Shaders/Sky/SpecularLut.comp.glsl` begins so:

```glsl
// Shaders/Sky/SpecularLut.comp.glsl
#version 450
#extension GL_GOOGLE_include_directive : require

#include "ImageBasedLightingTypes.h"     // IBL_LUT_SIZE, IBL_GROUP_SIZE
#include "PreviewSurface.glsl"           // PI, MIN_ROUGHNESS, smithGeometry (Chapter 15 section 9)

layout(local_size_x = IBL_GROUP_SIZE, local_size_y = IBL_GROUP_SIZE, local_size_z = 1) in;

layout(set = 0, binding = 1, rgba16f) uniform writeonly image2D lut;   // r: A, the scale on f0; g: B, the one on f90

const uint RINGS  = 64u;   // rings around the normal, each holding an equal share of D
const uint SLICES = 64u;   // directions around each ring
```

Write its `main()`.

- From left to right **n** · **v** grows, and from top to bottom the roughness, each taken
  in the middle of the texel. The roughness is not below `MIN_ROUGHNESS`.
- **n** is +Z. Any **v** with the right **n** · **v** will do. Let it lean towards +X.
- Go over the rings and around each of them. The point on ring *i* has the angle *t* to
  **n**. You need its cosine and its sine, and not the angle itself.
- Add up (1 − *w*) · *g* and *w* · *g*, and divide by the number of *all* points, also of
  those that added nothing.
- A goes into red and B into green.

**Acceptance:** Checkpoint 9.

**Transfer:** you take another sky, and then you give a material another *F0*. What of all
this chapter's images has to be made again, each time?

<details>
<summary>Hint 1: from the share to the cosine</summary>

cos² *t* = 1 / (1 + tan² *t*). With tan² *t* = α² *s* / (1 − *s*) that is (1 − *s*) / (1 +
(α² − 1) *s*).

</details>

<details>
<summary>Hint 2: a sine that is no number</summary>

In the smoothest row the first cosine is so close to 1 that the graphics card may get a hair
more than 1. Then 1 − cos² is negative, and its root is not a number. Keep it at 0 or above.

</details>

<details>
<summary>Hint 3: with <b>n</b> = +Z much gets short</summary>

**n** · **h** is `H.z` and **n** · **l** is `L.z`. `smithGeometry(NdotV, L.z, alpha)` is
Chapter 15's *G*.

</details>

<details>
<summary>Worked solution: <code>SpecularLut.comp.glsl</code></summary>

```glsl
// Shaders/Sky/SpecularLut.comp.glsl - Chapter 24: GGX's specular, added up over every direction light can arrive
// from, for each N.V and roughness: the second half of the split sum (section 7). Run once, in Initialize.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "ImageBasedLightingTypes.h"     // IBL_LUT_SIZE, IBL_GROUP_SIZE
#include "PreviewSurface.glsl"           // PI, MIN_ROUGHNESS, smithGeometry (Chapter 15 section 9)

layout(local_size_x = IBL_GROUP_SIZE, local_size_y = IBL_GROUP_SIZE, local_size_z = 1) in;

layout(set = 0, binding = 1, rgba16f) uniform writeonly image2D lut;   // r: the scale on f0; g: on f90; b, a unused

const uint RINGS  = 64u;   // rings around the normal, each holding an equal share of D
const uint SLICES = 64u;   // directions around each ring

void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    if (texel.x >= int(IBL_LUT_SIZE) || texel.y >= int(IBL_LUT_SIZE)) { return; }

    // Across: N.V, at the texel's centre, so never exactly 0. Down: roughness, floored as the shaders floor it.
    float NdotV     = (float(texel.x) + 0.5) / float(IBL_LUT_SIZE);
    float roughness = max((float(texel.y) + 0.5) / float(IBL_LUT_SIZE), MIN_ROUGHNESS);
    float alpha     = roughness * roughness;

    // Any V with that N.V will do: the answer depends only on the angle. N is +Z, V leans toward +X.
    vec3 V = vec3(sqrt(1.0 - NdotV * NdotV), 0.0, NdotV);

    vec2 sum = vec2(0.0);
    for (uint ring = 0u; ring < RINGS; ++ring)
    {
        // Section 7: the angle from the normal inside which a share s of D lies is tan^2 = alpha^2 s / (1 - s).
        // Taking s at the middle of each of RINGS equal shares puts every ring where the lobe is.
        float share    = (float(ring) + 0.5) / float(RINGS);
        float cosTheta = sqrt((1.0 - share) / (1.0 + (alpha * alpha - 1.0) * share));
        // The max: at the lowest roughness the first ring's cosTheta is within an ulp of 1 even in exact
        // arithmetic. A GPU's approximate divide and square root can land it a hair above 1, and the square
        // root of a negative number is NaN, which every texel in the table's smoothest rows would hold.
        float sinTheta = sqrt(max(1.0 - cosTheta * cosTheta, 0.0));
        for (uint slice = 0u; slice < SLICES; ++slice)
        {
            float phi   = 2.0 * PI * (float(slice) + 0.5) / float(SLICES);
            vec3  H     = vec3(sinTheta * cos(phi), sinTheta * sin(phi), cosTheta);   // a facet's normal
            float VdotH = dot(V, H);
            vec3  L     = 2.0 * VdotH * H - V;                                         // V reflected in it
            if (L.z <= 0.0 || VdotH <= 0.0) { continue; }                              // below the surface

            // What is left of the BRDF x cos once D is accounted for by where the rings are (section 7).
            float g       = smithGeometry(NdotV, L.z, alpha) * VdotH / (NdotV * H.z);
            float fresnel = pow(1.0 - VdotH, 5.0);                                     // Schlick's weight on f90
            sum += vec2((1.0 - fresnel) * g, fresnel * g);
        }
    }
    imageStore(lut, texel, vec4(sum / float(RINGS * SLICES), 0.0, 0.0));
}
```

**The transfer.** For another sky, everything but the table. For another *F0*, nothing at
all: *F0* · A + *F90* · B is worked out for each pixel.

</details>

### Making it

The table is one image without layers, and it gets its own two functions. Its format is
`R16G16B16A16_SFLOAT`, although it holds only two numbers. Every graphics card must be able
to write this format from a shader and to filter it. With two channels it need not.

```cpp
// ImageBasedLighting.h, for section 7. Public, after SpecularInfo:
    VkDescriptorImageInfo LutInfo() const;   // set 0's binding 12

// Private, after CreateSets:
    InitializationResult CreateLut();                                                                 // section 7
    InitializationResult ComputeLut();                                                                // section 7

// Private, after m_source:
    VkImage       m_lut           = VK_NULL_HANDLE;     // IBL_LUT_SIZE squared, two numbers a texel
    VmaAllocation m_lutAllocation = VK_NULL_HANDLE;
    VkImageView   m_lutView       = VK_NULL_HANDLE;

// Private, after m_convolvePipeline:
    VkPipeline            m_lutPipeline        = VK_NULL_HANDLE;

// Private, after m_specularSets:
    VkDescriptorSet                                m_lutSet = VK_NULL_HANDLE;            // writes the table
```

```cpp
InitializationResult ImageBasedLighting::CreateLut()
{
    // Section 7: two numbers per texel, but R16G16B16A16_SFLOAT: the four-channel half-float format is one
    // every GPU must both write as a storage image and filter linearly. 32 KB, with two channels unused.
    const VkImageCreateInfo imageInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = VK_FORMAT_R16G16B16A16_SFLOAT,
        .extent        = { IBL_LUT_SIZE, IBL_LUT_SIZE, 1 },
        .mipLevels     = 1,
        .arrayLayers   = 1,
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocationInfo{ .usage = VMA_MEMORY_USAGE_AUTO };
    if (vmaCreateImage(m_context.allocator, &imageInfo, &allocationInfo, &m_lut, &m_lutAllocation, nullptr) !=
        VK_SUCCESS)
    {
        return InitializationResult::failure("vmaCreateImage failed for the specular lookup table.");
    }
    const VkImageViewCreateInfo viewInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = m_lut,
        .viewType         = VK_IMAGE_VIEW_TYPE_2D,
        .format           = imageInfo.format,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
    };
    VkImageView lutView = VK_NULL_HANDLE;
    if (vkCreateImageView(m_context.device, &viewInfo, nullptr, &lutView) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateImageView failed for the specular lookup table.");
    }
    m_lutView = lutView;


    // Its shader, in the layout the other two share: it writes binding 1 and reads nothing.
    m_lutPipeline = createComputePipeline(m_context.device, m_pipelineCache, "Sky/SpecularLut.comp.spv", m_layout);
    if (m_lutPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the specular lookup table's pipeline failed.");
    }
    return InitializationResult::success();
}
```

**Write `ComputeLut`.** It fills the set, with nothing to read, and then runs one dispatch
through `immediateSubmit`, on one layer. **Work out the two barriers** around it. Nothing
has touched the image before. Who reads it afterwards? And `immediateSubmit` waits until the
graphics card is done. Why is the second barrier needed all the same?

<details>
<summary><code>ComputeLut</code></summary>

```cpp
InitializationResult ImageBasedLighting::ComputeLut()
{
    WriteSet(m_lutSet, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED, VK_NULL_HANDLE, m_lutView);

    // Section 7: written once by compute, then sampled forever after: by the mesh shaders' fragment stage, and,
    // from Chapter 50, by the deferred lighting pass's compute shader, as the two cubes are. The fence that
    // immediateSubmit waits on keeps the CPU from racing ahead; the second barrier is what makes the writes
    // visible to every fragment and compute shader submitted later.
    return immediateSubmit(m_context, [&](VkCommandBuffer commandBuffer) {
        transitionImage(commandBuffer, m_lut,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
        Dispatch(commandBuffer, m_lutPipeline, m_lutSet, { .size = IBL_LUT_SIZE }, 1);
        transitionImage(commandBuffer, m_lut,
                        VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                        VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    });
}
```

Before, there is nothing to wait for. After, the readers are the mesh shaders' fragment
stage. (Name `COMPUTE_SHADER` as well, for Chapter 50.) The waiting tells the *CPU* that the
work is done. It does not make what was written visible to shaders that run later, and it
does not change the layout. The validation layer cannot check this one for you: it does not
look past such a wait.

</details>

The rest is one line here and one line there: a set, a call, binding 12, and what `Shutdown`
gives back. **Write it** as you did for the specular cube.

<details>
<summary>The set, the calls, and binding 12</summary>

`CreatePipelines`, in place of the array of sets, and after the last `copy_n`:

```cpp
    // One set per dispatch, because each reads and writes its own pair of images: four small copies, the
    // diffuse sum, the specular cube's level 0 and its four sums, and the table. Eleven in all.
    std::array<VkDescriptorSet, IBL_SOURCE_LEVELS + 1 + IBL_SPECULAR_LEVELS + 1> sets{};
```

```cpp
    m_lutSet          = sets.back();                                                        // section 7
```

`Initialize`, after `CreateSets`:

```cpp
    if (auto result = CreateLut(); !result)        { return result; }   // section 7
    if (auto result = ComputeLut(); !result)       { return result; }   // section 7: once, and never again
```

`Shutdown`:

```cpp
    vkDestroyPipeline(m_context.device, m_lutPipeline, nullptr);      // before the other pipelines

    vkDestroyImageView(m_context.device, m_lutView, nullptr);         // after the sampler
    if (m_context.allocator != VK_NULL_HANDLE)
    {
        vmaDestroyImage(m_context.allocator, m_lut, m_lutAllocation);
    }

    m_lut = VK_NULL_HANDLE;                                           // after m_skySampler
    m_lutAllocation = VK_NULL_HANDLE;
    m_lutView = VK_NULL_HANDLE;

    m_lutPipeline = VK_NULL_HANDLE;                                   // after m_convolvePipeline

    m_lutSet = VK_NULL_HANDLE;                                        // at the end
```

```cpp
VkDescriptorImageInfo ImageBasedLighting::LutInfo() const
{
    return { .sampler = m_sampler, .imageView = m_lutView, .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
}
```

`SceneRenderer::CreateFrameResources`, after binding 11:

```cpp
        { .binding = 12, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1,
          .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT },
```

`SetImageBasedLighting`, after `specular`, and after the write of binding 11:

```cpp
    const VkDescriptorImageInfo lut      = lighting.LutInfo();
```

```cpp
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = set, .dstBinding = 12, .descriptorCount = 1,
              .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &lut },
```

</details>

In `ImageBasedLighting.glsl`, after binding 11:

```glsl
layout(set = 0, binding = 12) uniform sampler2D   specularLut;   // GGX's scale on f0 and on f90, by N.V and roughness
```

### Checkpoint 9: the table on a box

Nobody uses the table yet. To see it, add one line at the very end of `main()` in
`Mesh.frag.glsl`, for this checkpoint only:

```glsl
    outColor = vec4(texture(specularLut, uv).rg, 0.0, 1.0);   // checkpoint 9 only: the table itself
```

`uv` is the place on the mesh, and a box has the whole of it on every side. So each side
shows the whole table: **n** · **v** from left to right, the roughness from top to bottom. A
is red, B is green.

**Predict** three corners. In the upper right corner is a smooth surface that you look at
straight on. In the upper left one you look along it. What about the lower right one, a
rough surface seen straight on?

Then run `GenerateProjects.bat`, build, and look at the front of the box in `SkyTest.usda`.

<details>
<summary>What you see</summary>

The upper right corner is pure red. A mirror that you look at straight on sends back *F0*
and nothing else: A = 1, B = 0. In the upper left corner it is green, because there
everything is *F90*. The lower right corner is a dark red, (152, 0, 0). That is A = 0.31:
seen straight on, the roughest surface sends back less than a third. And in the lower half
there is hardly any green. A rough surface does not turn into a mirror at its edge.

</details>

- [ ] In its middle, at **n** · **v** = 0.5 and a roughness of 0.5, the box is (222, 37, 0),
      give or take 1. That is A = 0.73 and B = 0.019. In the middle of the lower edge it is
      (172, 8, 0).
- [ ] No row has black or white specks. (If the uppermost ones have, it is hint 2.)

Take the line out again.

---

## 8. Three BRDFs, side by side

Everything is there now. This is what each of Chapter 15's three models makes of it, with
Diff for the diffuse cube, Spec for the specular one, *m* for `metallic`, and all of it
times `occlusion`:

| Model | What it sends to you |
| --- | --- |
| Lambert | color · Diff(**n**) |
| Blinn-Phong | (1 − *F*)(1 − *m*) · color · Diff(**n**) + *F* · Spec(**r**, roughness), with *F* from Schlick's formula at **n** · **v** |
| GGX | the same, with *F0* · A + *F90* · B in the place of *F* |

Blinn-Phong gets no table, because it has no *G* that could hide anything. It reads the same
levels as GGX. They were blurred with GGX's lobe, but Chapter 15 chose its exponent so that
the two lobes are about as wide.

**Write it.** In `evaluateSkyAmbient` only `reflectance` depends on the model. The table is
asked at `vec2(NdotV, roughness)`.

<details>
<summary><code>evaluateSkyAmbient</code>, finished</summary>

```glsl
// Section 8: the light from the whole sky, reflected toward V, by whichever BRDF s.brdf names. N and V are
// unit world vectors, V toward the eye. `occlusion` darkens it all, as in Chapter 15.
vec3 evaluateSkyAmbient(SurfaceSample s, vec3 N, vec3 V, float occlusion)
{
    vec3 diffuseLight = texture(skyDiffuse, N).rgb;   // E / pi from the hemisphere around N (section 1)

    // (a) Lambert: what a white matte surface would show, tinted by the albedo. No reflection at its surface.
    if (s.brdf == BRDF_LAMBERT) { return diffuseLight * occlusion * s.baseColor; }

    float NdotV     = max(dot(N, V), 1e-4);
    vec3  R         = reflect(-V, N);                    // the mirror direction: where the reflection gathers
    float roughness = max(s.roughness, MIN_ROUGHNESS);
    vec3  f0;
    vec3  f90;
    fresnelEndpoints(s, f0, f90);

    vec3 reflectance;     // how much of the sky the surface reflects at its top
    vec3 specularLight;   // the sky as that reflection sees it: blurred for the surface's roughness
    if (s.brdf == BRDF_BLINN_PHONG)
    {
        // (b) Blinn-Phong: the level for its roughness, as GGX, and Schlick's Fresnel at N.V (section 8).
        specularLight = textureLod(skySpecular, R, specularLevel(roughness)).rgb;
        reflectance   = schlickFresnel(f0, f90, NdotV);
    }
    else
    {
        // (c) GGX: the split sum (section 5). The level for its roughness, times the table's scale and bias.
        specularLight   = textureLod(skySpecular, R, specularLevel(roughness)).rgb;
        vec2 scaleBias  = texture(specularLut, vec2(NdotV, roughness)).rg;
        reflectance     = f0 * scaleBias.x + f90 * scaleBias.y;
    }

    // What the top of the surface reflects does not reach the diffuse part below it; metals have none.
    vec3 diffuse = (1.0 - reflectance) * (1.0 - s.metallic) * s.baseColor * diffuseLight;
    return occlusion * (diffuse + reflectance * specularLight);
}
```

</details>

### Checkpoint 10: three models, one click apart

Build, and open `MaterialSweep.usda`: **Environment**, a black sun. **Predict**, and then
click through the three. On which of the ten balls do **GGX** and **Blinn-Phong** differ,
and how? And where do they not?

<details>
<summary>Check your prediction</summary>

On the left there is no difference. For a smooth surface the table is Schlick's formula. On
the right the gold differs most. With **Blinn-Phong** the last ball is two to three times as
bright, because nothing is hidden there. With **GGX** it is as dark as the sum had it at
checkpoint 2. The rough plastic has a thin bright edge with **Blinn-Phong** and none with
**GGX**.

With **Lambert** there is no reflection anywhere, and gold is yellow paint.

</details>

![MaterialSweep.usda in Environment mode under GGX, looking toward -Z: the test environment's yellow -Z disc, its "-Z" label white on a dark plate and reading normally, fills the middle of the background, over a green-to-orange sky crossed by grid lines. In front of it two rows of five spheres: pale plastic spheres in front, and gold ones behind. The leftmost gold sphere mirrors a green disc above it and a red disc to its right, labels and all; the gold spheres further right blur them into a smooth, darker wash.](images/24-material-sweep-ibl.png)

(This is **GGX**, with 4 samples and with the sun, so every ball has the sun's highlight as
well. The gold is the row behind.)

- [ ] Compare with your picture of checkpoint 2. The three balls of gold on the right are as
      bright as they were there. (Their colors differ a little. The sky here has discs, and
      the formula had none.)
- [ ] In `SkyTest.usda` with **GGX**, the front of the box is (171, 169, 214) in its middle,
      as checkpoint 2's sum had it, give or take 1. That was 1536 lamps for this pixel. Now
      it is three lookups.
- [ ] Compare the floor of `SkyTest.usda` with your other picture. In front it is the same.
      In the distance the two differ by up to 5. **Why there?**

<details>
<summary>Check your answer</summary>

There you look along the floor, and section 5 pretends that you always look straight at it.

</details>

<details>
<summary>What is still wrong</summary>

- **Real gold is not so dark when it is rough.** Light that one little mirror hides is
  thrown on by another, and comes out in the end. A model with a single bounce loses it. The
  table says how much is lost, 1 − A − B, and it can be put back in a few lines (Kulla and
  Conty; Fdez-Agüera, in the sources). The guide does not build it.
- **`occlusion` darkens the reflection just as much as the chalk part.** For a mirror that
  is wrong: what counts there is whether something stands in the direction of **r**.
  (Lagarde and de Rousiers have a remedy.)
- **A bump can turn r below the surface**, and then it shows the sky from under the floor.
  Engines let the reflection fade there.

</details>

---

## 9. Both paths, dome lights, and the cost

### Both paths

Chapter 22's lighting pass is as it was, and the deferred path is right all the same. The
G-buffer pass puts the ambient light into the picture, with the function that the forward
shader calls, and the lighting pass adds the lamps to it. It could not be done later,
because the G-buffer does not keep `occlusion`.

### Dome lights

In **Environment** mode the sky's cube holds the picture of the file's dome light, turned
and as bright as the dome is. The light is added up from this cube. So a USD scene under an
HDR picture gets that picture's light now, with its directions.

**Predict:** in `SkyTest.usda` with **Lambert**, select the node **Sky** in the tree, type
90 for its turn about Y, and press Enter. The front of the box was (169, 169, 213) and its
left side (102, 169, 169). What are they now?

<details>
<summary>Check your prediction</summary>

The sky turns, and with it the light. A quarter turn about Y brings the picture's −X side
round to +Z. So the front now gets what the left side had, (102, 169, 169). The left side
gets what comes from the picture's −Z, (169, 169, 102).

</details>

Two rules decide what lights a scene. With the tick on, the sky's light *replaces* the
average of Chapter 16, so a dome never counts twice. And with **Sun sky** the file's dome is
left out: the sky that you see is the sky that lights. The sun's disk is not in the cube
(Chapter 23, section 6), so no reflection shows it a second time, beside the highlight that
the sun has as a lamp. (A sun that somebody photographed is a part of its picture, and
lights the scene with it.)

### What it costs

**Work it out:** which frames pay for all that adding up? And what does the sky's light cost
in all the others?

<details>
<summary>Check your answer</summary>

Only those in which the sky is baked, because something about it has changed. While you drag
the sun, that is every frame. All others pay for three lookups in each pixel, and nothing
more.

</details>

How much is it in milliseconds? The graphics card can tell you.

You have written timestamps twice, for the particles and for the viewer. The third time is
the time for a class. It has nothing to do with light, and the next chapters use it.
`Source/PillowFort/VulkanGraphics/GpuTimestamps.h`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  GPU timings: Chapter 21 section 8's timestamp queries, written a third time and made a class (Chapter 24)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/GpuTimestamps.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"   // VulkanContext, FRAMES_IN_FLIGHT

#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>
#include <vector>

namespace pf::vulkan_graphics {

// `count` timestamps a frame, in one query pool per frame in flight. A frame reads what its slot measured
// last time, resets the pool, and writes it again; by then that slot's fence has been waited, so the
// numbers are final and reading them never stalls.
class GpuTimestamps
{
public:
    GpuTimestamps() = default;
    GpuTimestamps(const GpuTimestamps&) = delete;
    GpuTimestamps& operator=(const GpuTimestamps&) = delete;

    // Success with Available() false on a device whose graphics queue cannot time anything.
    InitializationResult Initialize(const VulkanContext& context, uint32_t count);
    void Shutdown();
    bool Available() const { return m_pools[0] != VK_NULL_HANDLE; }

    // After the slot's fence, before its Reset: fetches what that slot measured last time. False when it
    // measured nothing yet, or when any of its `count` timestamps is not ready - one never written never is.
    bool   Read(uint32_t frameIndex);
    double Milliseconds(uint32_t from, uint32_t to) const;   // between two timestamps of the last Read

    // In Record, outside any rendering scope, before the frame's first Write.
    void Reset(VkCommandBuffer commandBuffer, uint32_t frameIndex);
    // The time at which everything recorded before this point has finished.
    void Write(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t timestamp) const;

private:
    VkDevice                                  m_device = VK_NULL_HANDLE;
    std::array<VkQueryPool, FRAMES_IN_FLIGHT> m_pools{};
    std::array<bool, FRAMES_IN_FLIGHT>        m_reset{};           // reset since the last Read: something to read
    uint32_t                                  m_count  = 0;
    double                                    m_period = 1.0;      // nanoseconds per tick
    uint64_t                                  m_mask   = ~0ull;    // the bits a timestamp actually has
    std::vector<uint64_t>                     m_stamps;            // the last Read
};

} // namespace pf::vulkan_graphics
```

<a id="ch24-gpu-timestamps"></a>

### Attempt CH24-gpu-timestamps: a clock for everyone

Write the functions in `GpuTimestamps.cpp`. What they do is in Chapter 21, section 8. This
is what is different:

- There is **a pool for each frame slot**, and not one pool with a place for each slot. The
  frame's index picks the pool, and nobody has to work out where its part begins.
- A graphics card that cannot time anything is no error. `Initialize` succeeds then, and
  leaves the pools null, and every other function does nothing. `timestampValidBits` tells
  you. Copy it from Chapter 21, unchanged, to the top of the file.
- `Read` returns each result only once. It asks only when this slot was reset since the last
  `Read`. It never waits, and it says `false` when something is missing.
- After `Shutdown` the object is as new, so that `Initialize` can run again.

**Acceptance:** Checkpoint 11.

**Transfer:** a pass has three marks. In some frames there is nothing between the second and
the third, and it leaves the third out. What does `Read` say about these frames, and what
should the pass do?

<details>
<summary>Hint 1: once for each reset</summary>

`Reset` sets `m_reset[frameIndex]`, and `Read` clears it before it asks for anything.

</details>

<details>
<summary>Hint 2: 64 bits of which not all count</summary>

With 36 valid bits the mask is `(1 << 36) - 1`. With 64 this shift would overflow, so take
all ones. The mask goes on the *difference* of two marks.

</details>

<details>
<summary>Hint 3: without waiting</summary>

`vkGetQueryPoolResults` without a flag for waiting returns `VK_NOT_READY` when one of the
results that you ask for is not there. Only `VK_SUCCESS` counts.

</details>

<details>
<summary>Worked solution: <code>GpuTimestamps.cpp</code></summary>

```cpp
///========================================================
/// @author Gary Yang
/// @brief  GPU timings: Chapter 21 section 8's timestamp queries, written a third time and made a class (Chapter 24)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/GpuTimestamps.cpp
#include "PillowFort/VulkanGraphics/GpuTimestamps.h"

#include <algorithm>

// File scope, above the namespace block: Chapter 21 section 8's timestampValidBits, copied unchanged.

namespace pf::vulkan_graphics {

InitializationResult GpuTimestamps::Initialize(const VulkanContext& context, uint32_t count)
{
    m_device = context.device;
    m_count  = count;
    m_stamps.assign(count, 0);
    m_reset.fill(false);

    // Chapter 21 section 8: the period turns ticks into nanoseconds, and the valid bits give the mask.
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(context.physicalDevice, &properties);
    m_period = static_cast<double>(properties.limits.timestampPeriod);

    const uint32_t validBits = timestampValidBits(context.physicalDevice);
    if (validBits == 0) { return InitializationResult::success(); }   // nothing to time with
    m_mask = validBits >= 64 ? ~0ull : (1ull << validBits) - 1ull;

    const VkQueryPoolCreateInfo poolInfo{
        .sType      = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
        .queryType  = VK_QUERY_TYPE_TIMESTAMP,
        .queryCount = count,
    };
    for (VkQueryPool& pool : m_pools)
    {
        VkQueryPool createdPool = VK_NULL_HANDLE;
        if (vkCreateQueryPool(m_device, &poolInfo, nullptr, &createdPool) != VK_SUCCESS)
        {
            return InitializationResult::failure("vkCreateQueryPool failed for GPU timestamps.");
        }
        pool = createdPool;
    }
    return InitializationResult::success();
}

void GpuTimestamps::Shutdown()
{
    if (m_device != VK_NULL_HANDLE)
    {
        for (VkQueryPool pool : m_pools)
        {
            vkDestroyQueryPool(m_device, pool, nullptr);   // null is a no-op
        }
    }
    m_device = VK_NULL_HANDLE;
    m_pools.fill(VK_NULL_HANDLE);
    m_reset.fill(false);
    m_count = 0;
    m_period = 1.0;
    m_mask = ~0ull;
    std::vector<uint64_t>{}.swap(m_stamps);   // release storage, as well as the old results
}

bool GpuTimestamps::Read(uint32_t frameIndex)
{
    if (!Available() || !m_reset[frameIndex]) { return false; }
    m_reset[frameIndex] = false;   // one Read per Reset: the same numbers are never returned twice

    // No WAIT flag: a result that is not ready is skipped rather than waited for.
    return vkGetQueryPoolResults(m_device, m_pools[frameIndex], 0, m_count, m_count * sizeof(uint64_t),
                                 m_stamps.data(), sizeof(uint64_t), VK_QUERY_RESULT_64_BIT) == VK_SUCCESS;
}

double GpuTimestamps::Milliseconds(uint32_t from, uint32_t to) const
{
    // Masked, so a counter that wrapped between the two still gives the right difference.
    return static_cast<double>((m_stamps[to] - m_stamps[from]) & m_mask) * m_period * 1e-6;
}

void GpuTimestamps::Reset(VkCommandBuffer commandBuffer, uint32_t frameIndex)
{
    if (!Available()) { return; }
    vkCmdResetQueryPool(commandBuffer, m_pools[frameIndex], 0, m_count);
    m_reset[frameIndex] = true;
}

void GpuTimestamps::Write(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t timestamp) const
{
    if (!Available()) { return; }
    vkCmdWriteTimestamp2(commandBuffer, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, m_pools[frameIndex], timestamp);
}

} // namespace pf::vulkan_graphics
```

**The transfer.** It says `false`, and the first two are lost as well. A mark that was reset
and never written is never ready. So write all of them in every frame that resets the pool.
If there is nothing between two marks, write them one after the other.

</details>

### The light times itself

Two marks go around `Filter`. **Work it out:** the filter runs in one frame, now and then.
Its marks can be read when that frame is done, and two frames are under way at any time.
Which later frame can read them without waiting? What does `Update` need for that?

<details>
<summary>Check your answer</summary>

The next frame in the same slot, two frames later, because its fence has been waited for. So
`Update` has to look in *every* frame, also when there is nothing to filter. And it has to
know the slot.

</details>

So the frame's index has to come down to it. `Sky::Update` gets it as its second parameter,
in `Sky.h` and in `Sky.cpp`, and hands it on:

```cpp
    void Update(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SkySettings& settings,
                const SkyInputs& inputs);
```

```cpp
    m_lighting.Update(commandBuffer, frameIndex, changed);
```

Each of the five demos with a sky passes its `frame.frameIndex`. Then the light itself:

```cpp
// ImageBasedLighting.h, for section 9. With the other includes:
#include "PillowFort/VulkanGraphics/GpuTimestamps.h"

// Public, in place of Update:
    // Every frame the sky is on, from Sky::Update, after its bake, outside any rendering scope. When the sky
    // was just baked, filters it again (sections 4 and 6), timed in frameIndex's slot (section 9); either
    // way, both cubes are left readable by fragment and compute shaders.
    void Update(VkCommandBuffer commandBuffer, uint32_t frameIndex, bool skyBaked);

    // Section 9: the GPU time the last filter took, once the GPU has finished it; 0 until then.
    float LastFilterMilliseconds() const { return m_lastMilliseconds; }

// Private, at the end:
    GpuTimestamps m_timestamps;                // two marks around each filter
    float         m_lastMilliseconds = 0.0f;   // and what the last one measured
```

```cpp
void ImageBasedLighting::Update(VkCommandBuffer commandBuffer, uint32_t frameIndex, bool skyBaked)
{
    // This frame slot's fence has been waited, so what the slot timed last time is final. A slot that
    // timed nothing since its last Read reads false, and the last number stands.
    if (m_timestamps.Read(frameIndex))
    {
        m_lastMilliseconds = static_cast<float>(m_timestamps.Milliseconds(0, 1));
    }
    if (!skyBaked) { return; }   // the cubes still hold this sky's light

    m_timestamps.Reset(commandBuffer, frameIndex);
    m_timestamps.Write(commandBuffer, frameIndex, 0);
    Filter(commandBuffer);
    m_timestamps.Write(commandBuffer, frameIndex, 1);
}
```

`Initialize` ends with

```cpp
    return m_timestamps.Initialize(m_context, 2);                      // section 9: before and after a filter
```

and `Shutdown` gets `m_timestamps.Shutdown();` right after its first check, and
`m_lastMilliseconds = 0.0f;` at the end. The viewer shows the number in "Rendering", as the
last thing in the panel:

```cpp
        // Chapter 24 section 9: the sky's light is filtered only when the sky is baked again. Its last cost:
        ImGui::Text("Sky light filter: %.2f GPU ms", m_sky.Lighting().LastFilterMilliseconds());
```

### Checkpoint 11: what it costs, and when

Run `GenerateProjects.bat`, build, and open `MaterialSweep.usda`.

- [ ] It is 0.00 until the sky is on for the first time. Switch the sky's mode, and there is
      another number. Fly around, change the model, wait: it stays.
- [ ] Give the sun its color back, take **Sun sky**, and drag the sun's elevation in the
      viewer's panel. Now the number changes all the time, because every frame bakes and
      adds up.

(In a Release build it is about 2 ms on a laptop's RTX 4060, and 2.3 to 2.9 ms on a Radeon
890M. That is for 170 million terms, and nine tenths of them are level 1.)

**Work it out:** 2 ms once are nothing. But a game has a sun that moves all day. What would you do?

<details>
<summary>What engines do</summary>

- Add up again only when the sun has moved far enough to see it.
- Do a part in each frame, one face or one level, and switch to the new cubes when all is
  done. Then the light is a few frames behind the sky, and nobody sees that.
- Add up less. Place a few hundred points by equal shares of the lobe, as in section 7, and
  read each of them from a small copy that fits its distance to the next (Colbert and
  Křivánek, in the sources). Most engines do it so.

There is one more cost that no clock shows here. All frames share the same cubes. While the
sky changes in every frame, each frame has to wait with its filter until the frame before it
has drawn.

</details>

The clouds of Chapter 28 will not be in this light. They are drawn into a cube of their own,
and to add that up as well would mean to do it in every frame.

---

## When it does not work

| What you see | What to look at |
| --- | --- |
| The layer: a descriptor in set 0 at binding 10, 11 or 12 was never written | A demo does not call `SetImageBasedLighting` in its `Setup` (section 4) |
| The layer: an image has the wrong layout at a draw | `CreateCube` does not leave its cube readable, or `Filter`'s last barrier does not |
| All that is not lit by a lamp is black | **Sun sky** in a scene without a sun: such a sky is black. Or `Update` is called before the bake, or is not told `changed` |
| Matt surfaces are a fifth to a quarter too bright | `d2` in the place of *d*³ (section 2) |
| They are three times too bright | *E* is in the cube, and not *E* / π |
| Reflections are mirrored or turned | A direction made by hand. Take the table in `CubeMap.glsl` for both, writing and reading |
| Rough reflections show blocks | A level adds up a copy that is too coarse for its lobe (section 6) |

---

## Exit check

Run the viewer under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] What was true at [checkpoint 6](#ibl-matte-checkpoint) and at checkpoint 10 is still true, with 1 sample and with 4.
- [ ] `SkyTest.usda` with **Lambert** reads the same with **Forward** and **Deferred**,
      before you turn the **Sky** node and after.
- [ ] In `MaterialSweep.usda` with **GGX** the two paths differ by a few steps at most, at
      the edges of the balls.
- [ ] **Is validation awake?** In `Filter`, take `FRAGMENT_SHADER` out of the *last*
      barrier's destination, and turn on the sky. The layer must report
      `SYNC-HAZARD-READ-AFTER-WRITE` at the first draw of a mesh, for binding 10 or 11. (If
      not: Chapter 20, section 5.) Put it back.
- [ ] Change every slider of the sky, switch demos, resize, close: validation stays silent.

On the renderer route, continue at [28 — Clouds](28-Clouds.md), reading Chapter 27, section 2
first; the grass (25–27) is optional. Optional here, each independent, each coming back to
this point: [49 — Bloom and Color Grading](49-Bloom-And-Color-Grading.md), [50 — Screen-Space Ambient Occlusion](50-Screen-Space-Ambient-Occlusion.md) (it
uses Chapter 22's deferred path), and [51 — Atmosphere and Aerial Perspective](51-Atmosphere-And-Aerial-Perspective.md).

Next: [25 — Grass I: Blades](25-Grass-Blades.md)

---

## Sources

Per-lesson sources and their limits: [Concept sources](ConceptSources.md#compute-vegetation-and-water).

- B. Karis, "Real Shading in Unreal Engine 4", SIGGRAPH 2013 course notes:
  the split sum, the prefiltered levels per roughness, and the lookup table
  (sections 5–7).
- R. Ramamoorthi, P. Hanrahan, "An Efficient Representation for Irradiance
  Environment Maps", SIGGRAPH 2001: the nine spherical harmonics named in
  section 3.
- S. Lagarde, C. de Rousiers, "Moving Frostbite to Physically Based
  Rendering", SIGGRAPH 2014 course notes: the dominant direction for rough
  reflections (section 5), and a careful treatment of filtering cubes.
- B. Walter, S. Marschner, H. Li, K. Torrance, "Microfacet Models for
  Refraction through Rough Surfaces", EGSR 2007: the GGX distribution, its
  share within an angle, and the 4 (**v**·**h**) between half vectors and light
  directions (section 7).
- C. Kulla, A. Conty, "Revisiting Physically Based Shading at Imageworks",
  SIGGRAPH 2017 course notes; C. Fdez-Agüera, "A Multiple-Scattering
  Microfacet Model for Real-Time Image-based Lighting", JCGT 2019: the energy
  GGX loses at high roughness (section 8).
- J. Kautz, M. McCool, "Approximation of Glossy Reflection with Prefiltered
  Environment Maps", Graphics Interface 2000: prefiltered cubes for Phong-style
  lobes, the older idea behind section 6's level per lobe width.
- M. Colbert, J. Křivánek, "GPU-Based Importance Sampling", GPU Gems 3, chapter 20, 2007:
  importance sampling with each sample read from a mip level sized to its share of the lobe,
  the cheaper way that section 9 names.
