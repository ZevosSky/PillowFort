# 31 — Spray, page 3: foam that stays

**Chapter 31's pages:** [1. Part 1 — A rock in the sea](31-Spray.md) · [2. Part 2 — Spray](SprayParticles.md) · **3.
Part 3 — Foam that stays**.

The waves break on the rock, and drops fly. But the water where they hit is as dark as
before. On this page it turns white, and stays so for a while (section 7). Then you go
through the whole frame once more (section 8).

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 13, in section 7 | A map that lies on the sea only once, and round patches in it | A white ring that stays for ever |
| 14, in section 7 | Fading | A ring that comes and goes |
| 15, end of section 7 | What happens when two write at once | A light spot whose brightness you know |
| [16, end of section 8](#spray-foam-checkpoint) | A check of the settings | All of it together |

What you need is in the [header of page 1](31-Spray.md).

<a id="spray-foam"></a>

# Part 3 — Foam that stays (sections 7–8)

## 7. Foam around the rock

**Work it out:** Chapter 30 has foam that lasts. Each cascade keeps a map of it, and in each
frame the map fades a little and is topped up. The largest one covers 250 m of sea. Somebody
writes the foam of the rock into that map. What do you see from high above?

<details>
<summary>Check your answer</summary>

White rings, 250 m apart, all over the sea, and only one of them has a rock in it. The map
is laid over the sea again and again. That is what it is for.

</details>

So the rock gets a map of its own, which lies on the sea only once: 256 m of water around
the rock, in 512 × 512 texels. Each is half a metre wide. Outside of it there is no foam. In
`SprayTypes.h`, above its `#ifdef __cplusplus`:

```c
/* Section 7. The local foam map: a square of sea, centred on the rock, that does not repeat. */
#define SPRAY_FOAM_SIZE      256.0f    /* metres along each side */
#define SPRAY_FOAM_TEXELS    512u      /* texels along each side: half a metre each */
```

`SeaObjects.h` gets:

```cpp
    // SeaObjects.h, public, after Shutdown: what the water's shader reads
    VkImageView LocalFoamView() const    { return m_localFoam.view; }
    VkSampler   LocalFoamSampler() const { return m_localFoamSampler; }

    // at the end of the class
    vulkan_graphics::AllocatedImage m_localFoam;                          // rgba16f, only r is used
    VkSampler                       m_localFoamSampler = VK_NULL_HANDLE;  // beyond the edge: no foam
    VkPipeline                      m_fadePipeline     = VK_NULL_HANDLE;
```

In `CreateBuffersAndImages`, after the readback buffers:

```cpp
    // Section 7: the foam around the rock, in the format of Chapter 30's foam. It stays in GENERAL.
    m_localFoam = createStorageImage(m_context.vulkan, VK_FORMAT_R16G16B16A16_SFLOAT,
                                     { SPRAY_FOAM_TEXELS, SPRAY_FOAM_TEXELS },
                                     VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
    if (m_localFoam.image == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the local foam map failed.");
    }
```

and after the sampler for the maps, a second one. Beyond the edge of the image it gives
transparent black, and that means no foam:

```cpp
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    samplerInfo.borderColor  = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
    VkSampler createdLocalFoamSampler = VK_NULL_HANDLE;
    if (vkCreateSampler(m_context.vulkan.device, &samplerInfo, nullptr, &createdLocalFoamSampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateSampler failed for the local foam.");
    }
    m_localFoamSampler = createdLocalFoamSampler;
```

**Write it:** the map is binding 6 of the probe set. Two new settings go to the end of
`SeaObjectSettings`, and `PackSpray` sends them, below `.sprayLaunch`. `Shutdown` gives
everything back.

<details>
<summary>All the pieces</summary>

```cpp
        // CreateProbeSet, in bindings: the foam around the rock
        { 6, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,          1, compute, nullptr },

    // above probes
    const VkDescriptorImageInfo foam{ VK_NULL_HANDLE, m_localFoam.view, VK_IMAGE_LAYOUT_GENERAL };

        // in writes
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_probeSet, .dstBinding = 6, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &foam },
```

```cpp
    float foamStamp      = 0.4f;     // section 7: foam left per m/s past the threshold
    float foamFade       = 8.0f;     // section 7: seconds for the local foam to fade to 37%
```

```cpp
        .foamStamp      = m_settings.foamStamp,
        .foamFade       = m_settings.foamFade,
```

```cpp
    // Shutdown: in the list of pipelines
    VkPipeline* pipelines[] = { &m_fadePipeline, &m_impactPipeline };

    // before m_repeatSampler
    vkDestroySampler(device, m_localFoamSampler, nullptr);

    // before the readback buffers
    destroyImage(m_context.vulkan, m_localFoam);   // null handles: no-op

    // the last line
    m_localFoamSampler = m_repeatSampler = VK_NULL_HANDLE;
```

</details>

### A patch of foam

<a id="ch31-round-patch"></a>

### Attempt CH31-round-patch: from a place on the sea to texels

```glsl
// A round patch of foam at `position` on the water: `amount` in its middle, nothing from 1.25 m on.
void stampFoam(vec2 position, float amount);
```

- `position` is a place on the sea, x and z, in metres. The middle of the map lies on the
  middle of the rock, and the map is `SPRAY_FOAM_SIZE` wide.
- The patch covers 5 × 5 texels, around the one that has `position` in it. The foam falls
  off in a straight line, to nothing at a distance of 2.5 texels from `position`.
- If a texel has more foam already, it keeps it. Nothing is ever more than 1.
- A texel outside of the map is left alone.

The map is `localFoam`, an image that you can read and write. The function goes into a file
of its own, `Shaders/Sea/FoamMax.glsl`.

**Acceptance:** Checkpoint 13. By hand: the middle of the rock falls on the corner between
four texels, (256, 256).

**Transfer:** the 96 points are 41 cm apart, and each patch is 2.5 m wide. How many patches
fall on one and the same texel?

<details>
<summary>Hint 1: from metres to texels</summary>

Take away the corner of the map, which is half its width from the rock on both axes. Divide
by the width, and multiply by the number of texels.

</details>

<details>
<summary>Hint 2: the middle of a texel</summary>

Texel 3 reaches from 3 to 4. For its distance, use its middle, 3.5.

</details>

<details>
<summary>Hint 3: one texel</summary>

Load what is there. Take the larger of it and your own foam. Store that.

</details>

<details>
<summary>Worked solution: <code>stampFoam</code></summary>

```glsl
// Shaders/Sea/FoamMax.glsl - for now: a patch of foam, written straight into the map.
#ifndef PF_FOAM_MAX_GLSL
#define PF_FOAM_MAX_GLSL

// A round patch of foam at `position` on the water: `amount` in its middle, nothing from 1.25 m on.
void stampFoam(vec2 position, float amount)
{
    vec2 origin = vec2(SPRAY_ROCK_X, SPRAY_ROCK_Z) - 0.5 * SPRAY_FOAM_SIZE;
    vec2 centre = (position - origin) / SPRAY_FOAM_SIZE * float(SPRAY_FOAM_TEXELS);
    ivec2 size = imageSize(localFoam);
    for (int y = -2; y <= 2; ++y)
    {
        for (int x = -2; x <= 2; ++x)
        {
            ivec2 texel = ivec2(floor(centre)) + ivec2(x, y);
            if (any(lessThan(texel, ivec2(0))) || any(greaterThanEqual(texel, size))) { continue; }
            float falloff = max(1.0 - length(vec2(texel) + 0.5 - centre) / 2.5, 0.0);
            float foam    = clamp(amount * falloff, 0.0, 1.0);
            imageStore(localFoam, texel, vec4(max(imageLoad(localFoam, texel).r, foam)));   // for now
        }
    }
}

#endif
```

**The transfer.** Up to seven: the point right beside the texel, and three more on each
side, because 3 · 41 cm is less than 1.25 m. Remember that number.

</details>

The points use it in `SprayImpact.comp.glsl`. Below the probes' buffer:

```glsl
layout(set = 0, binding = 6, rgba16f) uniform image2D localFoam;   // for now
#include "FoamMax.glsl"
```

and between its steps 3 and 5, step 4:

```glsl
    // 4. Section 7: foam where the water hits hard, more the harder it hits.
    float foam     = spray.foamStamp * strength;
    if (foam > 0.0)
    {
        stampFoam(point.xz, foam);
    }
```

### A pass for every texel

At the start the map holds whatever was in the memory. So one more pass goes over it, before
the points do. After a reset it writes 0. For now, that is all it does.
`Shaders/Sea/SeaLocalFoam.comp.glsl`:

```glsl
// Shaders/Sea/SeaLocalFoam.comp.glsl - the foam of the last frame, before this frame's is added.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "SprayTypes.h"

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 6, rgba16f) uniform image2D localFoam;

layout(push_constant) uniform PushConstants
{
    SprayParameters spray;
};

void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    if (any(greaterThanEqual(texel, imageSize(localFoam)))) { return; }

    // After a reset the image holds garbage: start from nothing.
    float foam = 0.0;
    if ((spray.flags & SPRAY_FLAG_RESET) == 0u)
    {
        foam = imageLoad(localFoam, texel).r;   // for now: it stays as it is
    }
    imageStore(localFoam, texel, vec4(foam));
}
```

In the table of passes in `CreatePipelines`:

```cpp
        { &m_fadePipeline,    "Sea/SeaLocalFoam.comp.spv" },    // section 7
```

Chapter 30's foam changes its layout twice in each frame. This map never does. It stays in
`GENERAL`, where a compute shader may write it and a fragment shader may sample it. (Some
graphics cards read such an image a little more slowly. For one map of 2 MB that does not
matter.) So its barriers say nothing about layouts, only who waits for whom.

**Work it out:** who uses the map in one frame, one after the other? Which barriers does it need?

<details>
<summary>Check your answer, and the three pieces for <code>RecordSimulation</code></summary>

First this pass, then the 96 points, and at last the shader of the water, which samples it.
In the next frame it begins again.

The way back is at the start, behind the barrier of step 1. The water has only read, so
there is no access to name:

```cpp
    transitionImage(commandBuffer, m_localFoam.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
```

The new pass is step 2, before step 4, with a barrier behind it:

```cpp
    // 2. Section 7: the foam of the last frame, one invocation per texel.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_fadePipeline);
    vkCmdDispatch(commandBuffer, groupCount(SPRAY_FOAM_TEXELS, 8), groupCount(SPRAY_FOAM_TEXELS, 8), 1);
    computeToComputeBarrier(commandBuffer);   // the stamps read it
```

And before step 7 the map goes to the water:

```cpp
    // 6. Hand-overs. The local foam to the surface's fragment shader, still in GENERAL (section 7).
    transitionImage(commandBuffer, m_localFoam.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
```

Both rows are in [Chapter 4's appendix](04-Commands-And-Synchronization.md#appendix-barriers-the-later-chapters-add).

</details>

### The water reads it

The set of the water gets one more image, number 11. In `SeaDemo::CreateSurface` the list of
bindings grows by one:

```cpp
    // Set 1: one binding per cascade and map. Displacement at 0-2 for the vertex shader; normals at
    // 3-5, foam at 6-8 (section 8), the sky's cube at 9 (section 9), its clouds' at 10 (section 10),
    // and Chapter 31's local foam at 11 for the fragment shader.
    std::array<VkDescriptorSetLayoutBinding, 3 * SEA_CASCADE_COUNT + 3> bindings{};
```

and after the cube of the clouds:

```cpp
    infos[3 * SEA_CASCADE_COUNT + 2] = { m_objects.LocalFoamSampler(), m_objects.LocalFoamView(),
                                         VK_IMAGE_LAYOUT_GENERAL };   // Chapter 31: always in GENERAL
```

This is why `m_objects` has to be made before the surface.

`SeaSurface.frag.glsl` includes the size of the map and declares it:

```glsl
#include "SprayTypes.h"   // Chapter 31: where the local foam map lies
```

```glsl
layout(set = 1, binding = 11) uniform sampler2D localFoamMap;   // Chapter 31 section 7: the rock's and the boat's
```

**Work it out:** at which place does the water ask this map, at `gridPosition` or at
`worldPosition`? And how do you add its foam to that of the cascades?

<details>
<summary>Check your answer</summary>

At `worldPosition`. The points have put the foam where the water *is*, and not where it has started.

And as in Chapter 30: water is clear only if every map leaves it clear. After
`float foam = 1.0 - clear;`:

```glsl
    // Chapter 31 section 7: the foam the rock and the boat leave, from a map of its own that covers
    // one square of sea and does not repeat. Outside the square, the sampler's border is no foam.
    vec2  localUv = (worldPosition.xz - vec2(SPRAY_ROCK_X, SPRAY_ROCK_Z)) / SPRAY_FOAM_SIZE + 0.5;
    float local   = texture(localFoamMap, localUv).r;
    foam = 1.0 - (1.0 - foam) * (1.0 - local);
```

</details>

### Checkpoint 13: white that stays

Run `GenerateProjects.bat`, build and run. Where a wave hits the rock, the water turns
white. With each wave the ring closes more. After half a minute it is whole, and it stays
white for ever.

- "Start again" takes all of it away.
- Fly up high. There is one ring and not many. If there is another one every 256 m, the
  water reads the map with the wrong sampler.
- If the foam is not where the waves hit, but next to it, the water asks at `gridPosition`.

### Fading

**Work it out:** 8 seconds after a hit, 37 % of the foam should be left, however many frames
that took. By what do you multiply it in each frame?

<details>
<summary>Check your answer, and the line</summary>

By exp(−Δt / 8 s), as in Chapter 30. At 60 frames a second that is 0.99792, and 0.99792⁴⁸⁰ = 0.37.

In `SeaLocalFoam.comp.glsl`:

```glsl
        foam = imageLoad(localFoam, texel).r * exp(-spray.deltaTime / spray.foamFade);
```

</details>

Both settings get a slider, at the end of the window:

```cpp
        ImGui::SeparatorText("Foam (section 7)");
        pf::debug_panels::sliderFloat("Foam per m/s", &m_settings.foamStamp, 0.0f, 2.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        pf::debug_panels::sliderFloat("Local foam fade (s)", &m_settings.foamFade, 0.5f, 30.0f, "%.1f", ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
```

### Checkpoint 14: a ring that comes and goes

Build and run. The ring lives now. Where a wave has just hit, it is bright, and then it
fades. It hardly ever goes away, because the next wave is there after some seconds. On
average it is about half white.

- **Foam per m/s** at 0: no new foam. After half a minute the ring is gone.
- **Local foam fade** at 1: only the last hit is white.

Put both back, to 0.4 and 8.

### Two at once

One thing in this code is wrong, and perhaps you have not seen it on the screen. Up to seven
patches fall on one texel. So up to seven invocations bring foam to it, all at the same
time.

**Work it out:** a texel holds 0. One invocation wants to put 0.9 there, and another one
0.2. Each loads, takes the larger, and stores. In which order does the texel end with 0.2?
And would a barrier behind the dispatch help?

<details>
<summary>Check your answers</summary>

Both load the 0. The first stores 0.9. Then the other one stores the larger of 0 and 0.2.
The 0.9 is lost.

The barrier does not help. It holds back what comes *after* the dispatch. These two are
inside of it.

</details>

Make a test of it, one whose answer you know. In `SprayImpact.comp.glsl`, right behind step
1, for now:

```glsl
    // For now: all 96 points stamp on one spot to the right of the rock. Point 0 brings the most, 1.0.
    stampFoam(vec2(12.25, -69.75), 1.0 - float(id) / 95.0);
```

The place is in the middle of a texel, 6 m to the right of the rock. 96 invocations bring 96
different amounts, and the largest is 1.0. So the middle of this spot must be full foam, in
every single frame, and from there it must get darker evenly, out to its edge. Full foam is
not white here: the sun stands low, and in its light it is a light grey, about (179, 175, 171).

Build, run, and take a screenshot of it. What you see depends on your graphics card and its
driver. The spot may be as it should be, or it may be a small light point in a dull patch.
Nobody has promised you anything. Two invocations that use the same texel, and at least one
writes: that is a **data race**, and Vulkan has no rule for who wins. (On a laptop with an RTX
4060 it is the second one. The middle is (157, 154, 151), and half a metre further only about
half of the foam is there. It does not flicker, for the map remembers: from one frame to the
next it forgets only 0.2 %.)

<a id="ch31-concurrent-stamps-need-an-exact-contract"></a>

### Attempt CH31-concurrent-stamps-need-an-exact-contract: the most that anybody brought

You need one instruction that loads, compares and stores in a single move. For images there
is `imageAtomicMax(image, texel, value)`. But it works on whole numbers only, in an image of
the format `r32ui`. The water, though, needs a map of fractions that it can sample.

So there will be a second image of the same size, `foamMax`, at binding 7. The frame goes like this:

1. The fading pass reads `localFoam` as before, but writes into `foamMax`.
2. The points stamp into `foamMax`.
3. A new pass brings every texel back into `localFoam`.

Your part: the last line of `SeaLocalFoam.comp.glsl`, everything in `stampFoam` that says
`localFoam`, and the new pass, `Shaders/Sea/SeaFoamResolve.comp.glsl`. How do you turn 0.9
into a whole number, so that the larger fraction is also the larger whole number?

**Acceptance:** Checkpoint 15.

**Transfer:** why does the water not read `foamMax` itself? Then the third pass would not be needed.

<details>
<summary>Hint 1: 0.9 and a whole number</summary>

You could multiply by a million and round. But there is a way without rounding. A fraction
in the memory *is* 32 bits, and you can look at them as a whole number: `floatBitsToUint`.
The way back is `uintBitsToFloat`.

</details>

<details>
<summary>Hint 2: is the larger one still the larger one?</summary>

The bits of 0.2, 0.5, 0.9 and 1.0 are 3E4CCCCD, 3F000000, 3F666666 and 3F800000. For all
numbers from 0 on it goes on like this. (For negative ones it is the other way round.)

</details>

<details>
<summary>Hint 3: the new pass</summary>

One invocation for each texel, as in the fading pass. It loads one whole number, turns it
into a fraction, and stores it. No two of them touch the same texel.

</details>

<details>
<summary>Worked solution: the three shaders</summary>

The fading pass, whole:

```glsl
// Shaders/Sea/SeaLocalFoam.comp.glsl - the local foam map's fade, before this frame's foam is added
// (section 7): Chapter 30's fade, with no Jacobian, because this map's foam comes from the rock and
// the boat.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "SprayTypes.h"

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 6, rgba16f) readonly uniform image2D localFoam;
layout(set = 0, binding = 7, r32ui) writeonly uniform uimage2D foamMax;

layout(push_constant) uniform PushConstants
{
    SprayParameters spray;
};

void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    if (any(greaterThanEqual(texel, imageSize(localFoam)))) { return; }

    // After a reset the image holds garbage: start from nothing.
    float foam = 0.0;
    if ((spray.flags & SPRAY_FLAG_RESET) == 0u)
    {
        foam = imageLoad(localFoam, texel).r * exp(-spray.deltaTime / spray.foamFade);
    }
    // Nonnegative finite float bits have the same ordering as their uint values.
    imageStore(foamMax, texel, uvec4(floatBitsToUint(clamp(foam, 0.0, 1.0))));
}
```

`FoamMax.glsl`, whole:

```glsl
#ifndef PF_FOAM_MAX_GLSL
#define PF_FOAM_MAX_GLSL

// foamMax is an r32ui storage image. Positive finite float bits preserve their order.
// The fade pass initializes it; concurrent impact stamps only increase it.
void stampFoam(vec2 position, float amount)
{
    vec2 origin = vec2(SPRAY_ROCK_X, SPRAY_ROCK_Z) - 0.5 * SPRAY_FOAM_SIZE;
    vec2 centre = (position - origin) / SPRAY_FOAM_SIZE * float(SPRAY_FOAM_TEXELS);
    ivec2 size = imageSize(foamMax);
    for (int y = -2; y <= 2; ++y)
    {
        for (int x = -2; x <= 2; ++x)
        {
            ivec2 texel = ivec2(floor(centre)) + ivec2(x, y);
            if (any(lessThan(texel, ivec2(0))) || any(greaterThanEqual(texel, size))) { continue; }
            float falloff = max(1.0 - length(vec2(texel) + 0.5 - centre) / 2.5, 0.0);
            imageAtomicMax(foamMax, texel, floatBitsToUint(clamp(amount * falloff, 0.0, 1.0)));
        }
    }
}

#endif
```

And the new pass:

```glsl
// Shaders/Sea/SeaFoamResolve.comp.glsl - one writer per texel converts the atomic
// coverage maximum to the filtered local foam map (Chapter 31 section 7).
#version 450
#extension GL_GOOGLE_include_directive : require
#include "SprayTypes.h"

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 6, rgba16f) writeonly uniform image2D localFoam;
layout(set = 0, binding = 7, r32ui) readonly uniform uimage2D foamMax;

void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    if (any(greaterThanEqual(texel, imageSize(localFoam)))) { return; }
    float foam = uintBitsToFloat(imageLoad(foamMax, texel).r);
    imageStore(localFoam, texel, vec4(foam));
}
```

**The transfer.** The water needs numbers *between* the texels, so its sampler blends four
of them. It cannot do that with whole numbers, and half of a pattern of bits is not half of
the foam.

</details>

In `SprayImpact.comp.glsl`, the image that the stamps write is another one now. The line
with `localFoam` becomes

```glsl
layout(set = 0, binding = 7, r32ui) uniform uimage2D foamMax;
```

and the `#include` stays below it.

**Write it:** the second image. It is made like the first, and it needs only one use, as a
storage image. Then binding 7, a row in the table of passes, and the new step 4b in
`RecordSimulation`. Which barriers are missing?

<details>
<summary>The pieces</summary>

```cpp
    // at the end of the class
    vulkan_graphics::AllocatedImage m_foamMax;   // r32ui: the most foam that anybody brought (section 7)
    VkPipeline m_resolvePipeline = VK_NULL_HANDLE;
```

In `CreateBuffersAndImages`, after `m_localFoam`:

```cpp
    // The stamps overlap. An atomic maximum needs whole numbers, r32ui.
    m_foamMax = createStorageImage(m_context.vulkan, VK_FORMAT_R32_UINT,
                                   { SPRAY_FOAM_TEXELS, SPRAY_FOAM_TEXELS }, VK_IMAGE_USAGE_STORAGE_BIT);
    if (m_foamMax.image == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the local foam's atomic image failed.");
    }
```

```cpp
        // CreateProbeSet, in bindings: whole numbers for the stamps
        { 7, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,          1, compute, nullptr },

    // above probes, too
    const VkDescriptorImageInfo maximum{ VK_NULL_HANDLE, m_foamMax.view, VK_IMAGE_LAYOUT_GENERAL };

        // in writes
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_probeSet, .dstBinding = 7, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &maximum },
```

```cpp
        { &m_resolvePipeline, "Sea/SeaFoamResolve.comp.spv" },   // section 7
```

```cpp
    // Shutdown: the list of pipelines
    VkPipeline* pipelines[] = { &m_resolvePipeline, &m_fadePipeline, &m_impactPipeline };

    // after m_localFoam
    destroyImage(m_context.vulkan, m_foamMax);
```

In `RecordSimulation`, behind the barrier of step 4:

```cpp
    // 4b. Section 7: the most foam of each texel goes back into the map. One invocation per texel.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_resolvePipeline);
    vkCmdDispatch(commandBuffer, groupCount(SPRAY_FOAM_TEXELS, 8), groupCount(SPRAY_FOAM_TEXELS, 8), 1);
```

None is missing. The barriers behind steps 2 and 4 are there already, and they hold for all
images and buffers. The way back in step 1 and the hand-over in step 6 are for `localFoam`,
as before.

</details>

### Checkpoint 15: a spot that you know

Run `GenerateProjects.bat`, build and run. The middle of the spot is full foam now, that light
grey, in every frame and on every graphics card, and it gets darker evenly, out to its edge.
Compare it with your screenshot. If your card has lost foam before, the spot is lighter now,
and wider.

Take the test out again, the two lines behind step 1 of `SprayImpact.comp.glsl`. The ring
around the rock looks as it did before. But now it is right, and not only lucky.

---

## 8. The frame

![One frame with spray: after Chapter 30's steps 1 to 9, the new SeaObjects::RecordSimulation fades the local foam into scratch, finds the water at the rock to write requests and atomic foam maxima, resolves the scratch to the sampled local foam, and runs Chapter 21's particle passes with emission sized by the requests. Step 10 then records the new rock into the sun's shadow cascades, each a rendering scope of its own, before its scene pass draws the sea, the new rock and the sky, and the new SeaObjects::RecordSpray draws the spray.](images/one-frame-with-spray.svg)

(The picture calls the image `foamMax` "scratch", and step 4b "resolve".)

`RecordSimulation` is the middle of it. Its steps, in order:

| Step | What happens | From section |
| --- | --- | --- |
| 1 | The way back: this frame waits for everybody who used the buffers and the foam map in the last one | 4, 6, 7 |
| 2 | The old foam fades, into whole numbers | 7 |
| 3 | The boat moves | Chapter 32 |
| 4 | 96 points ask the sea. They ask for drops, and leave foam | 4 to 7 |
| 4b | The most foam for each texel goes back into the map | 7 |
| 5 | Chapter 21: begin, emit, simulate, end | 6 |
| 6 | The foam map goes to the water's shader | 7 |
| 7 | The number of drops goes to the CPU | 6 |

**Work it out:** which of these steps has the most to do? Count the texels and the points.

<details>
<summary>Check your answer</summary>

Steps 2 and 4b. Each goes over 512 · 512 = 262,144 texels. The 96 points look into three
maps, four times each, and that makes 1,152 lookups in all. The particles are a few
thousand.

All of it is small beside Chapter 30's waves. The window "Sea" counts these passes under
"maps", and the picture of the drops under "surface".

</details>

### Nonsense in the settings

The sliders keep every number in its range. But a setting could come from somewhere else one
day, from a file for example. **Work it out:** `foamFade` is 0, and the sea is paused, so
`deltaTime` is 0 as well. What does the fading pass write? And what happens when the sea
goes on?

<details>
<summary>Check your answer</summary>

−0 / 0 is not a number, and nothing that you work out with it is one. `clamp` may turn it
into a 0, or it may not: the rules of the language leave that open. If not, it gets into the
map, and it never leaves it again. The next frame reads it, and multiplies it. And as a
whole number, its bits are larger than those of any real foam, so no stamp can beat it.

</details>

So `RecordSimulation` looks at the numbers before it records anything. If they are no good,
nothing has happened yet, and `SeaDemo::Record` hands the failure on. The check goes above
the members in `SeaObjects.cpp`:

<details>
<summary><code>validateSprayInputs</code>: copy it</summary>

It asks for numbers that are finite and not negative. The foam has to fade, if only in a
very short time: the smallest `float` with full precision is the limit. And no product of a
setting and the largest impact may run over.

```cpp
static InitializationResult validateSprayInputs(const SeaObjectSettings& settings, float deltaTime)
{
    if (!std::isfinite(deltaTime) || deltaTime < 0.0f)
    {
        return InitializationResult::failure("Spray delta time must be finite and nonnegative.");
    }
    for (float value : { settings.sprayThreshold, settings.sprayRate, settings.sprayLaunch,
                         settings.sprayDrag, settings.foamStamp })
    {
        if (!std::isfinite(value) || value < 0.0f)
        {
            return InitializationResult::failure("Spray threshold, rate, launch, drag and foam stamp must be finite and nonnegative.");
        }
    }
    if (!std::isfinite(settings.foamFade) || settings.foamFade < std::numeric_limits<float>::min())
    {
        return InitializationResult::failure("Local foam fade must be finite and at least the smallest normal float.");
    }
    // The largest numbers that the shader can come to have to fit into a float.
    const float rateAtCap = settings.sprayRate * SPRAY_MAX_IMPACT;
    const float wantedAtCap = rateAtCap * deltaTime;
    const float launchAtCap = settings.sprayLaunch * SPRAY_MAX_IMPACT;
    const float speedAtCap = launchAtCap * 1.4f;
    const float foamAtCap = settings.foamStamp * SPRAY_MAX_IMPACT;
    if (!std::isfinite(rateAtCap) || !std::isfinite(wantedAtCap) ||
        !std::isfinite(launchAtCap) || !std::isfinite(speedAtCap) || !std::isfinite(foamAtCap))
    {
        return InitializationResult::failure("Spray rate, step, launch and foam stamp must fit the capped-impact float domain.");
    }
    return InitializationResult::success();
}
```

</details>

It is the first line of `RecordSimulation`:

```cpp
    if (auto result = validateSprayInputs(m_settings, sea.deltaTime); !result) { return result; }
```

<a id="spray-foam-checkpoint"></a>

### Checkpoint 16: all of it

Build and run. The rock stands in the sun and throws its shadow. A wave climbs it, spray
flies, and the water behind it stays white for a while.

Then change the sea. In the window "Sea", under "Spectrum", pull **Wind speed** down to 5.

**Work it out:** the sea gets calmer, and just then a fountain shoots up all around the
rock. Where does it come from?

<details>
<summary>Check your answer</summary>

A new wind makes all waves anew, and the whole sea jumps in a single frame. The points
compare the new sea with the old one. The water has moved by a metre, in a sixtieth of a
second, and they take that for speed. So they ask for thousands of drops, and stamp all the
foam there can be. The program could start the points anew at such a moment, as after a
reset. It does not.

</details>

Press "Start again", and wait for the next waves. The hits are rare and weak now. A sixth of
the drops is left, and the ring is thin and pale.

Set the wind to 20, and press "Start again" once more. The waves are half as high again as
at 12. **Predict,** and then look: is there much more spray?

<details>
<summary>Check your prediction</summary>

Hardly: only about a fifth more. The points stay at the mean level of the water, and step 3
of the pass sends every point home that is more than a metre above or below the water. In
this sea that is so more than half of the time. The rock is hit higher up then, and lower
down, and there nobody asks.

</details>

Put it back to 12.

---

## When it does not work

| What you see | Where to look |
| --- | --- |
| The demo does not start, and the log names a file | `Rock.usda` is read from `Assets/Scenes/` beside the program. The build copies it there: build again |
| No spray at all | Look at the number of drops while a wave hits. If it is 0, set **Threshold** to 0.5. Is there spray now? Then the sea is too calm. If not, `RecordSimulation` may run before step 8 of `SeaDemo::Record`, and validation says so |
| Spray from the whole circle at once, right at the start | The points are compared with garbage. `m_reset` has to be true at the start, and the shader has to look at `SPRAY_FLAG_RESET` |
| Drops that start in the air or under water | The place is right, but the height is not: `seaDisplacementAbove`, or `water.y` |
| Another ring of foam every 256 m | The water reads the map with a sampler that repeats. It has to be `LocalFoamSampler()` |
| Foam beside the place where the waves hit | The water asks at `gridPosition` |
| Spray, but no foam | Step 4 of the impact pass is missing, or step 4b, or binding 11 |
| Foam that never fades | The fading pass does not run, or `deltaTime` is 0. That is right while the sea is paused |

## Exit check

Run `SandboxGame --demo Sea` with "Sun sky", under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] The rock is lit and has a shadow, on itself and on the water.
- [ ] **Threshold** at 0: thousands of drops, from all sides of the rock. At 5: next to none.
- [ ] "Start again": drops and foam are gone at once, and come back with the next waves.
- [ ] **Time scale** at 0: the drops hang in the air, and the foam does not fade.
- [ ] Resize the window, go to another demo and back, and start once with 4x MSAA. The log
      stays silent.
- [ ] Take one of these away at a time, and see what the layer says. Then put it back.

| What you take away | `SYNC-HAZARD-...` |
| --- | --- |
| the compute stage in step 8 of `SeaDemo::Record`, for the displacement maps | `READ-AFTER-WRITE` at `vkCmdDispatch`, bindings 0 to 2, as at checkpoint 6 |
| the barrier behind step 2 of `RecordSimulation` | `READ-AFTER-WRITE` at the dispatch of the points, binding 7 |
| the barrier behind step 4 | `WRITE-AFTER-WRITE` at the begin pass of the particles, binding 5 |
| in step 6, `FRAGMENT_SHADER` (write `COMPUTE_SHADER` in its place) | `READ-AFTER-WRITE` at `vkCmdDraw`, set 1, binding 11 |

In the third case step 4b is in danger as well, for it reads the stamps. But the layer does
not say so. It takes an atomic instruction for a read, and a read after a read is no hazard.
So a quiet log is not a proof here. Chapter 4's three questions are.

## Where to go from here

- **The water does not know that the rock is there.** Waves pass through it, and behind it
  the sea is as rough as in front. A real rock throws waves back and shelters the water
  behind it. For that you would simulate the water around it, on a small grid of heights and
  speeds, and add the result to the sea.
- **Drops that leave foam where they land.** The pass that moves the drops knows where each
  one meets the water, and it could stamp there.

---

## Sources

Per-lesson sources: [Concept sources](ConceptSources.md#compute-vegetation-and-water).

- Jerry Tessendorf, *Simulating Ocean Water*, 2001: the sideways movement of the waves,
  which is why section 3 has to search for the water above a place.
- The [Vulkan memory model](https://docs.vulkan.org/spec/latest/appendices/memorymodel.html): what a data race is, and that nothing is promised about it.
- Chapter 21 for the particles, and Chapter 20, section 9 for numbers that come back.

## Appendix A — `SeaObjects`, as it ends

The class as this chapter leaves it, and the functions that have grown in several places.
All others are whole where they were written: `LoadProp`, `RecordDraw` and
`RecordShadowCasters` in section 2, `ReadResults` in section 4 (section 6 changes one line
of it), `RecordSpray` and `Update` in section 6 (section 7 adds three lines to `Update`),
and the check in section 8.

<details>
<summary><code>SeaObjects.h</code></summary>

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapters 31 and 32: a rock and a boat in Chapter 30's sea, the spray they throw, the foam they leave
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Sea/SeaObjects.h
#pragma once

#include "PillowFort/Demos/Demo.h"
#include "PillowFort/Demos/Sea/SprayParticles.h"
#include "PillowFort/Scene/Scene.h"
#include "PillowFort/VulkanGraphics/GpuMesh.h"
#include "PillowFort/VulkanGraphics/SceneRenderer.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"
#include "Particles/ParticleTypes.h"
#include "Sea/SeaTypes.h"
#include "Sea/SprayTypes.h"

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

namespace pf::demos::sea {

// What the "Rock and boat" panel edits. CPU state: it survives Shutdown and Initialize.
// Colors are sRGB, as the swatches show them.
struct SeaObjectSettings
{
    float sprayThreshold = 1.0f;     // section 5: m/s the water must come at an object faster than
    float sprayRate      = 150.0f;   // section 6: particles a second, per point, per m/s past the threshold
    float sprayLaunch    = 10.0f;    // section 6: launch speed, m/s, per m/s past the threshold
    float sprayDrag      = 0.6f;     // section 6: per second
    float spraySize      = 0.25f;    // section 6: metres across at birth; three times that at the end
    float sprayOpacity   = 0.6f;     // section 6
    glm::vec3 sprayColor { 0.95f, 0.97f, 1.0f };
    float foamStamp      = 0.4f;     // section 7: foam left per m/s past the threshold
    float foamFade       = 8.0f;     // section 7: seconds for the local foam to fade to 37%
};

// One part of a prop, ready to draw: which uploaded mesh, which of its submeshes, where, and of
// what material (section 2).
struct PropPart
{
    uint32_t  mesh    = 0;            // index into SeaObjects::m_meshes
    uint32_t  submesh = 0;
    glm::mat4 model{ 1.0f };          // inside the prop: the rock's includes where the rock stands
    uint32_t material = 0;            // its number in the scene renderer
    bool cutout = false;
    bool doubleSided = false;
};

// Section 1. Everything Chapters 31 and 32 put in the sea, as one piece SeaDemo owns and calls at a few
// points of its frame. Its simulation reads the sea through one data input: the cascades' displacement maps,
// in SHADER_READ_ONLY_OPTIMAL whenever RecordSimulation and RecordDraw run.
class SeaObjects
{
public:
    SeaObjects() = default;
    SeaObjects(const SeaObjects&) = delete;
    SeaObjects& operator=(const SeaObjects&) = delete;

    InitializationResult Initialize(const DemoContext& context, vulkan_graphics::SceneRenderer& sceneRenderer,
                                    std::span<const VkImageView, SEA_CASCADE_COUNT> displacementMaps);   // section 1
    void Shutdown();   // device idle first; safe after a partial Initialize, or none. Keeps the settings.

    // Section 7: the foam map the surface's fragment shader reads, always in GENERAL, and the sampler
    // that reads it: clamped, with a border of no foam.
    VkImageView LocalFoamView() const    { return m_localFoam.view; }
    VkSampler   LocalFoamSampler() const { return m_localFoamSampler; }

    // In SeaDemo::Update: the panel.
    void Update();

    // In SeaDemo::Record, in this order. ReadResults first, after the frame's fence wait.
    void ReadResults(uint32_t frameIndex);                                   // section 4
    InitializationResult RecordSimulation(VkCommandBuffer commandBuffer, uint32_t frameIndex,
                                          const SeaParameters& sea);                         // sections 4-8: before the scene pass
    void RecordDraw(VkCommandBuffer commandBuffer, uint32_t frameIndex,
                    const SeaParameters& sea) const;                         // section 2: inside it
    void RecordShadowCasters(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t cascade) const;  // section 2
    void RecordSpray(VkCommandBuffer commandBuffer, const RecordContext& frame,
                     const SeaParameters& sea) const;                        // section 6: after it

private:
    InitializationResult LoadProp(const std::filesystem::path& file, const glm::mat4& placement);   // section 2
    InitializationResult CreateBuffersAndImages();                                                         // section 4
    InitializationResult CreateProbeSet(std::span<const VkImageView, SEA_CASCADE_COUNT> displacementMaps);   // section 4
    InitializationResult CreatePipelines();                                         // section 2, grown in 4 and 7
    SprayParameters      PackSpray(const SeaParameters& sea) const;                 // section 4

    DemoContext                           m_context;
    vulkan_graphics::SceneRenderer* m_sceneRenderer = nullptr;   // SeaDemo's: set 0, the camera

    // Section 2: the file's scene, and what of it is on the graphics card.
    scene::Scene m_propScene;
    std::vector<vulkan_graphics::GpuMesh> m_meshes;
    std::vector<PropPart>                 m_parts;

    // Section 4: what the passes that read the sea keep from frame to frame.
    vulkan_graphics::AllocatedBuffer m_probes;      // vec4 per sample point: last frame's water there (section 5)
    vulkan_graphics::AllocatedBuffer m_requests;    // the request count, then SprayRequest[SPRAY_REQUEST_CAPACITY] (section 6)
    vulkan_graphics::AllocatedImage  m_foamMax;     // r32ui: the most foam that anybody brought (section 7)
    vulkan_graphics::AllocatedImage  m_localFoam;                              // rgba16f, r used (section 7)
    VkSampler                        m_localFoamSampler    = VK_NULL_HANDLE;   // clamped, a border of no foam
    VkSampler                        m_repeatSampler       = VK_NULL_HANDLE;   // Chapter 30's, for the cascades' maps
    std::array<vulkan_graphics::AllocatedBuffer, vulkan_graphics::FRAMES_IN_FLIGHT> m_readback;   // section 4
    std::array<bool, vulkan_graphics::FRAMES_IN_FLIGHT>                       m_readbackPending{};

    VkDescriptorSetLayout m_probeSetLayout = VK_NULL_HANDLE;   // section 4
    VkDescriptorPool      m_probePool      = VK_NULL_HANDLE;
    VkDescriptorSet       m_probeSet       = VK_NULL_HANDLE;
    VkPipelineLayout      m_probeLayout    = VK_NULL_HANDLE;
    VkPipeline            m_impactPipeline = VK_NULL_HANDLE;   // sections 4-7
    VkPipeline            m_fadePipeline   = VK_NULL_HANDLE;   // section 7
    VkPipeline            m_resolvePipeline = VK_NULL_HANDLE;  // section 7
    VkPipelineLayout      m_propLayout     = VK_NULL_HANDLE;   // section 2
    std::array<VkPipeline, 2> m_propPipelines{};        // opaque, cutout
    std::array<VkPipeline, 2> m_propShadowPipelines{};  // the same material split in shadows

    SprayParticles m_spray;   // section 6: Chapter 21's system, fed by the impact pass

    // CPU state.
    SeaObjectSettings           m_settings;
    particles::ParticleCounters m_counters{};            // section 6: for the panel, a frame or two old
    bool                        m_reset       = true;    // forget the probes, clear the foam and the spray
    uint32_t                    m_frameNumber = 0;       // seeds the impact pass's random numbers
};

} // namespace pf::demos::sea
```

</details>

<details>
<summary><code>Initialize</code> (sections 1, 2, 4, 5 and 6)</summary>

```cpp
InitializationResult SeaObjects::Initialize(const DemoContext& context, SceneRenderer& sceneRenderer,
                                            std::span<const VkImageView, SEA_CASCADE_COUNT> displacementMaps)
{
    m_context       = context;   // first, so Shutdown works however far this gets
    m_sceneRenderer = &sceneRenderer;

    // Section 2: the rock where SprayTypes.h says it stands.
    const glm::mat4 rockPlacement = glm::translate(glm::mat4(1.0f), glm::vec3(SPRAY_ROCK_X, SPRAY_ROCK_Y, SPRAY_ROCK_Z));
    if (auto result = LoadProp(scenesDirectory() / "Rock.usda", rockPlacement); !result) { return result; }

    if (auto result = CreateBuffersAndImages(); !result)         { return result; }   // section 4
    if (auto result = CreateProbeSet(displacementMaps); !result) { return result; }   // section 4
    if (auto result = CreatePipelines(); !result)                { return result; }   // sections 2 and 4

    // Section 6: Chapter 21's particles, fed by the request list.
    if (auto result = m_spray.Initialize(m_context.vulkan, m_context.pipelineCache, m_context.formats,
                                         sceneRenderer.FrameSetLayout(), m_requests.buffer);
        !result)
    {
        return result;
    }

    m_reset = true;   // the probes hold garbage until the pass has run once
    m_readbackPending.fill(false);
    return InitializationResult::success();
}
```

</details>

<details>
<summary><code>CreateBuffersAndImages</code> (sections 4, 6 and 7)</summary>

```cpp
InitializationResult SeaObjects::CreateBuffersAndImages()
{
    // Two buffers the GPU keeps from frame to frame: what each sample point saw last frame
    // (section 5), and the list of particles asked for, with its count in front (section 6).
    m_probes   = createBuffer(m_context.vulkan, sizeof(glm::vec4) * SPRAY_SAMPLE_COUNT,
                              VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false);
    m_requests = createBuffer(m_context.vulkan, 4 * sizeof(uint32_t) + sizeof(SprayRequest) * SPRAY_REQUEST_CAPACITY,
                              VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
    if (m_probes.buffer == VK_NULL_HANDLE || m_requests.buffer == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the sea objects' buffers failed.");
    }

    // Chapter 20 section 9's readback, one per frame in flight.
    for (AllocatedBuffer& readback : m_readback)
    {
        readback = createReadbackBuffer(m_context.vulkan, sizeof(ObjectReadback));
        if (readback.buffer == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating a sea objects readback buffer failed.");
        }
    }

    // Section 7: the foam around the rock, in the format of Chapter 30's foam. It stays in GENERAL.
    m_localFoam = createStorageImage(m_context.vulkan, VK_FORMAT_R16G16B16A16_SFLOAT,
                                     { SPRAY_FOAM_TEXELS, SPRAY_FOAM_TEXELS },
                                     VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
    if (m_localFoam.image == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the local foam map failed.");
    }

    // The stamps overlap. An atomic maximum needs whole numbers, r32ui.
    m_foamMax = createStorageImage(m_context.vulkan, VK_FORMAT_R32_UINT,
                                   { SPRAY_FOAM_TEXELS, SPRAY_FOAM_TEXELS }, VK_IMAGE_USAGE_STORAGE_BIT);
    if (m_foamMax.image == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the local foam's atomic image failed.");
    }

    // The maps repeat, so their sampler does, as Chapter 30's.
    VkSamplerCreateInfo samplerInfo{
        .sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter    = VK_FILTER_LINEAR,
        .minFilter    = VK_FILTER_LINEAR,
        .mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
    };
    VkSampler createdRepeatSampler = VK_NULL_HANDLE;
    if (vkCreateSampler(m_context.vulkan.device, &samplerInfo, nullptr, &createdRepeatSampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateSampler failed for the sea objects.");
    }
    m_repeatSampler = createdRepeatSampler;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    samplerInfo.borderColor  = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
    VkSampler createdLocalFoamSampler = VK_NULL_HANDLE;
    if (vkCreateSampler(m_context.vulkan.device, &samplerInfo, nullptr, &createdLocalFoamSampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateSampler failed for the local foam.");
    }
    m_localFoamSampler = createdLocalFoamSampler;

    // One thing before the first frame: the request count starts at zero. After that, the spray's
    // begin pass zeroes it every frame (section 6).
    if (auto result = immediateSubmit(m_context.vulkan, [&](VkCommandBuffer commandBuffer) {
        vkCmdFillBuffer(commandBuffer, m_requests.buffer, 0, 4 * sizeof(uint32_t), 0);
        memoryBarrier(commandBuffer, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                      VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    }); !result) { return result; }
    return InitializationResult::success();
}
```

</details>

<details>
<summary><code>CreateProbeSet</code> (sections 4, 6 and 7)</summary>

```cpp
InitializationResult SeaObjects::CreateProbeSet(std::span<const VkImageView, SEA_CASCADE_COUNT> displacementMaps)
{
    // One set for every pass that reads the sea:
    //   0-2  the cascades' displacement maps     sampled, as the surface's vertex shader reads them
    //   3    the probes                          what each point saw
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    const VkDescriptorSetLayoutBinding bindings[] = {
        { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, compute, nullptr },
        { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, compute, nullptr },
        { 2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, compute, nullptr },
        { 3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,         1, compute, nullptr },
        { 5, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,         1, compute, nullptr },
        { 6, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,          1, compute, nullptr },
        { 7, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,          1, compute, nullptr },
    };
    // Chapter 20 section 4's helper: the layout, a pool for one set of it, and the set.
    if (!createDescriptorSets(m_context.vulkan, bindings, m_probeSetLayout, m_probePool, { &m_probeSet, 1 }))
    {
        return InitializationResult::failure("Creating the sea objects' probe set failed.");
    }

    // The maps in the layout in which SeaDemo's hand-over leaves them.
    std::array<VkDescriptorImageInfo, SEA_CASCADE_COUNT> maps{};
    for (uint32_t c = 0; c < SEA_CASCADE_COUNT; ++c)
    {
        maps[c] = { m_repeatSampler, displacementMaps[c], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    }
    const VkDescriptorImageInfo foam{ VK_NULL_HANDLE, m_localFoam.view, VK_IMAGE_LAYOUT_GENERAL };
    const VkDescriptorImageInfo maximum{ VK_NULL_HANDLE, m_foamMax.view, VK_IMAGE_LAYOUT_GENERAL };
    const VkDescriptorBufferInfo probes{ m_probes.buffer, 0, VK_WHOLE_SIZE };
    const VkDescriptorBufferInfo requests{ m_requests.buffer, 0, VK_WHOLE_SIZE };
    const VkWriteDescriptorSet writes[] = {
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_probeSet, .dstBinding = 0, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &maps[0] },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_probeSet, .dstBinding = 1, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &maps[1] },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_probeSet, .dstBinding = 2, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &maps[2] },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_probeSet, .dstBinding = 3, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &probes },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_probeSet, .dstBinding = 5, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &requests },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_probeSet, .dstBinding = 6, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &foam },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_probeSet, .dstBinding = 7, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &maximum },
    };
    vkUpdateDescriptorSets(m_context.vulkan.device, static_cast<uint32_t>(std::size(writes)), writes, 0, nullptr);
    return InitializationResult::success();
}
```

</details>

<details>
<summary><code>CreatePipelines</code> (sections 2, 4 and 7)</summary>

```cpp
InitializationResult SeaObjects::CreatePipelines()
{
    // Section 4: the passes that read the sea share a layout, the probe set and a SprayParameters.
    const VkPushConstantRange probeRange{ VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(SprayParameters) };
    const VkPipelineLayoutCreateInfo probeLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &m_probeSetLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &probeRange,
    };
    VkPipelineLayout createdProbeLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &probeLayoutInfo, nullptr, &createdProbeLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the sea objects.");
    }
    m_probeLayout = createdProbeLayout;

    const struct { VkPipeline* pipeline; const char* shader; } passes[] = {
        { &m_impactPipeline, "Sea/SprayImpact.comp.spv" },     // section 5
        { &m_fadePipeline,    "Sea/SeaLocalFoam.comp.spv" },    // section 7
        { &m_resolvePipeline, "Sea/SeaFoamResolve.comp.spv" },   // section 7
    };
    for (const auto& pass : passes)
    {
        *pass.pipeline = createComputePipeline(m_context.vulkan.device, m_context.pipelineCache, pass.shader, m_probeLayout);
        if (*pass.pipeline == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating a sea objects compute pipeline failed.");
        }
    }

    // Set 0 the camera, the lights and the shadows; set 1 the material.
    const VkDescriptorSetLayout setLayouts[] = {
        m_sceneRenderer->FrameSetLayout(), m_sceneRenderer->MaterialSetLayout() };
    const VkPushConstantRange   propRange{ VK_SHADER_STAGE_VERTEX_BIT, 0,
                                           sizeof(PropParameters) };
    const VkPipelineLayoutCreateInfo propLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 2,
        .pSetLayouts            = setLayouts,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &propRange,
    };
    VkPipelineLayout createdPropLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &propLayoutInfo, nullptr, &createdPropLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the sea's props.");
    }
    m_propLayout = createdPropLayout;
    // Chapter 11's mesh pipeline: its vertex, counter-clockwise front faces, backs culled, in the
    // scene pass at the scene's sample count.
    const VkDynamicState dynamicStates[] = { VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE };
    GraphicsPipelineDesc desc{
        .vertexShader     = "Sea/SeaProp.vert.spv",
        .fragmentShader   = "Scene/Mesh.frag.spv",
        .vertexBindings   = meshVertexBindings(),
        .vertexAttributes = meshVertexAttributes(),
        .colorFormats     = { &m_context.formats.color, 1 },
        .depthFormat      = m_context.formats.depth,
        .depthTest        = true,
        .depthWrite       = true,
        .depthCompare     = VK_COMPARE_OP_LESS,
        .cullMode         = VK_CULL_MODE_BACK_BIT,
        .frontFace        = VK_FRONT_FACE_COUNTER_CLOCKWISE,
        .dynamicStates    = dynamicStates,
        .layout           = m_propLayout,
        .samples          = m_context.formats.samples,
    };
    const VkSpecializationMapEntry entries[] = {
        { 1, 0, sizeof(VkBool32) }, { 2, sizeof(VkBool32), sizeof(VkBool32) } };
    const VkDynamicState shadowDynamic[] = { VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE,
        VK_DYNAMIC_STATE_DEPTH_BIAS_ENABLE, VK_DYNAMIC_STATE_DEPTH_BIAS };
    const auto attributes = meshVertexAttributes();
    const VkVertexInputAttributeDescription shadowAttributes[] = { attributes[0], attributes[2] };
    for (uint32_t cutout = 0; cutout < 2; ++cutout)
    {
        const VkBool32 values[] = { cutout ? VK_TRUE : VK_FALSE,
            cutout && m_context.formats.samples != VK_SAMPLE_COUNT_1_BIT ? VK_TRUE : VK_FALSE };
        const VkSpecializationInfo specialization{ 2, entries, sizeof(values), values };
        desc.fragmentSpecialization = &specialization;
        desc.alphaToCoverage = values[1] == VK_TRUE;
        m_propPipelines[cutout] = createGraphicsPipeline(m_context.vulkan.device, m_context.pipelineCache, desc);
        GraphicsPipelineDesc shadow = desc;
        shadow.vertexShader = "Sea/SeaPropShadow.vert.spv";
        shadow.vertexAttributes = shadowAttributes;   // position and UV; normals/tangents are not read
        shadow.fragmentShader = cutout ? "Shadows/ShadowCutout.frag.spv" : "";
        shadow.colorFormats = {};
        shadow.depthFormat = m_sceneRenderer->Shadows().DepthFormat();
        shadow.samples = VK_SAMPLE_COUNT_1_BIT;
        shadow.alphaToCoverage = false;
        shadow.fragmentSpecialization = nullptr;
        shadow.dynamicStates = shadowDynamic;
        m_propShadowPipelines[cutout] = createGraphicsPipeline(m_context.vulkan.device, m_context.pipelineCache, shadow);
        if (!m_propPipelines[cutout] || !m_propShadowPipelines[cutout])
        {
            return InitializationResult::failure("Creating the sea's material/shadow prop pipelines failed.");
        }
    }
    return InitializationResult::success();
}
```

</details>

<details>
<summary><code>PackSpray</code> (sections 4 to 7)</summary>

```cpp
SprayParameters SeaObjects::PackSpray(const SeaParameters& sea) const
{
    return SprayParameters{
        .patchSizes     = sea.patchSizes,
        .weights        = sea.weights,
        .deltaTime      = sea.deltaTime,
        .sprayThreshold = m_settings.sprayThreshold,
        .sprayRate      = m_settings.sprayRate,
        .sprayLaunch    = m_settings.sprayLaunch,
        .foamStamp      = m_settings.foamStamp,
        .foamFade       = m_settings.foamFade,
        .frameNumber    = m_frameNumber,
        .flags          = (m_reset ? SPRAY_FLAG_RESET : 0u),
    };
}
```

</details>

<details>
<summary><code>RecordSimulation</code> (sections 4 to 8)</summary>

```cpp
InitializationResult SeaObjects::RecordSimulation(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SeaParameters& sea)
{
    if (auto result = validateSprayInputs(m_settings, sea.deltaTime); !result) { return result; }
    const SprayParameters spray = PackSpray(sea);

    // 1. Return trips. Last frame's compute passes wrote every buffer here; its draw read the spray,
    //    and its copy read the counters out. Chapter 21's barrier, for all of them at once.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT
                      | VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    transitionImage(commandBuffer, m_localFoam.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_probeLayout, 0, 1, &m_probeSet, 0, nullptr);
    vkCmdPushConstants(commandBuffer, m_probeLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(spray), &spray);

    // 2. Section 7: the foam of the last frame, one invocation per texel.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_fadePipeline);
    vkCmdDispatch(commandBuffer, groupCount(SPRAY_FOAM_TEXELS, 8), groupCount(SPRAY_FOAM_TEXELS, 8), 1);
    computeToComputeBarrier(commandBuffer);   // the stamps read it

    // 4. Section 5: where the water comes at the rock fast, spray is asked for. The spray's begin
    //    pass reads the requests next.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_impactPipeline);
    vkCmdDispatch(commandBuffer, groupCount(SPRAY_SAMPLE_COUNT, SPRAY_GROUP_SIZE), 1, 1);
    computeToComputeBarrier(commandBuffer);

    // 4b. Section 7: the most foam of each texel goes back into the map. One invocation per texel.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_resolvePipeline);
    vkCmdDispatch(commandBuffer, groupCount(SPRAY_FOAM_TEXELS, 8), groupCount(SPRAY_FOAM_TEXELS, 8), 1);

    // 5. Section 6: Chapter 21's frame, its emission sized by the requests.
    m_spray.RecordSimulation(commandBuffer, sea.deltaTime, m_settings.sprayDrag, m_reset);

    // 6. Hand-overs. The local foam to the surface's fragment shader, still in GENERAL (section 7).
    transitionImage(commandBuffer, m_localFoam.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);

    // 7. Section 6: Chapter 20 section 9's readback, the spray's counters for the panel.
    const VkBufferCopy counterRegion{ .srcOffset = 0, .dstOffset = offsetof(ObjectReadback, counters),
                                      .size = sizeof(particles::ParticleCounters) };
    vkCmdCopyBuffer(commandBuffer, m_spray.CounterBuffer(), m_readback[frameIndex].buffer, 1, &counterRegion);
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    m_readbackPending[frameIndex] = true;

    m_reset = false;
    ++m_frameNumber;
    return InitializationResult::success();
}
```

</details>

<details>
<summary><code>Shutdown</code> (sections 1, 2, 4, 6 and 7)</summary>

```cpp
void SeaObjects::Shutdown()
{
    m_spray.Shutdown();
    // SeaDemo's Teardown waited for the device. Reverse order of Initialize; null handles are no-ops.
    const VkDevice device = m_context.vulkan.device;
    if (device == VK_NULL_HANDLE)
    {
        return;   // Initialize never ran
    }
    for (auto& pipeline : m_propPipelines) { vkDestroyPipeline(device, pipeline, nullptr); pipeline = VK_NULL_HANDLE; }
    for (auto& pipeline : m_propShadowPipelines) { vkDestroyPipeline(device, pipeline, nullptr); pipeline = VK_NULL_HANDLE; }
    VkPipeline* pipelines[] = { &m_resolvePipeline, &m_fadePipeline, &m_impactPipeline };
    for (VkPipeline* pipeline : pipelines)
    {
        vkDestroyPipeline(device, *pipeline, nullptr);
        *pipeline = VK_NULL_HANDLE;
    }
    vkDestroyPipelineLayout(device, m_propLayout, nullptr);
    vkDestroyPipelineLayout(device, m_probeLayout, nullptr);
    vkDestroyDescriptorPool(device, m_probePool, nullptr);
    vkDestroyDescriptorSetLayout(device, m_probeSetLayout, nullptr);

    vkDestroySampler(device, m_localFoamSampler, nullptr);
    vkDestroySampler(device, m_repeatSampler, nullptr);
    destroyImage(m_context.vulkan, m_localFoam);   // null handles: no-op
    destroyImage(m_context.vulkan, m_foamMax);
    for (AllocatedBuffer& readback : m_readback)
    {
        destroyBuffer(m_context.vulkan, readback);
    }
    destroyBuffer(m_context.vulkan, m_requests);
    destroyBuffer(m_context.vulkan, m_probes);
    for (GpuMesh& mesh : m_meshes)
    {
        destroyMesh(m_context.vulkan, mesh);
    }
    m_meshes.clear();
    m_parts.clear();
    m_propScene = scene::Scene{};

    m_propLayout       = m_probeLayout = VK_NULL_HANDLE;
    m_probePool        = VK_NULL_HANDLE;
    m_probeSetLayout   = VK_NULL_HANDLE;
    m_probeSet         = VK_NULL_HANDLE;
    m_localFoamSampler = m_repeatSampler = VK_NULL_HANDLE;
}
```

</details>

## Appendix B — the rock and the boat

Two Python scripts have made the rock, and Chapter 32's boat: `make_rock.py` and
`make_boat.py`, in `Assets/Scenes/`. You do not need to run them. Each writes its file, and the
pictures for it into `Textures/`, in less than two minutes. If you want to change a prop, change its
script, and run it in that folder: `python make_rock.py`. But nothing in the simulation looks
at the mesh. The 96 points stand on a circle of `SPRAY_ROCK_WATERLINE`, so with another rock
this number has to change as well. (The script prints how many of them lie in the stone.)

| File | What it is |
| --- | --- |
| `Rock.usda` | a ball with a radius of 7 m, in 24 rings of 48 facets, cut into ledges. It has one material with three pictures: the color, the normals, and the occlusion with the roughness |
| `Boat.usda` | a small working boat. Its hull is 6.2 m long and 2.4 m wide and has seven flat sides on a narrower bottom. With it come a deck and a cabin, and all that stands and hangs on them. It has three materials with three pictures each. Its bow points to −Z, and its origin is its centre of mass, 0.25 m above the bottom and 0.85 m below the deck |

Neither file has normals, so the importer gives every face its own. That suits a rock, and a
hull of flat plates. All that is finer than a face is in the pictures.

The rock is made of beds of stone, one on the other, that lean to one side. The rings of the
ball lean with them. There are two for each bed, one around its upper edge and one around its
foot, so the edges of the facets are the edges of the beds. Hard beds stand out, and soft ones
stand back.

And the hull is the outline of the deck, joined to a narrower and shorter bottom. Chapter 32
puts its points on it:

```python
deck = [(-1.2, 3.0), (1.2, 3.0), (1.2, 0.0), (1.0, -1.8), (0.0, -3.2), (-1.0, -1.8), (-1.2, 0.0)]
bottom = [(x * 0.7, z if z > -3.0 else -2.4) for x, z in deck]
hullPoints = [(x, 0.85, z) for x, z in deck] + [(x, -0.25, z) for x, z in bottom]
```

## Appendix C — `SprayImpact.comp.glsl`, whole

You have written this shader in five places. Here it is in one piece, as this chapter leaves it:

<details>
<summary>The shader</summary>

```glsl
// Shaders/Sea/SprayImpact.comp.glsl - one invocation per point where the sea meets the rock.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "SprayTypes.h"
#include "SeaWater.glsl"   // set 0, bindings 0-2: the sea's displacement maps
#include "SprayRequests.glsl"   // set 0, binding 5: the requests, section 6
#include "Random.glsl"

layout(local_size_x = SPRAY_GROUP_SIZE) in;

// Per point, the water that it saw: x how deep under the water the point is, yz the water's
// horizontal displacement there.
layout(set = 0, binding = 3, std430) buffer ProbeBuffer { vec4 probes[]; };
layout(set = 0, binding = 7, r32ui) uniform uimage2D foamMax;
#include "FoamMax.glsl"

layout(push_constant) uniform PushConstants
{
    SprayParameters spray;
};

void main()
{
    uint id = gl_GlobalInvocationID.x;
    if (id >= SPRAY_SAMPLE_COUNT) { return; }

    // 1. Where the point is, and which way is out from the rock.
    vec3 point;
    vec3 outward;
    vec3 objectVelocity = vec3(0.0);
    if (id < SPRAY_ROCK_SAMPLES)
    {
        // Round the rock's waterline, at the mean sea level.
        float angle = 2.0 * 3.14159265 * float(id) / float(SPRAY_ROCK_SAMPLES);
        outward = vec3(cos(angle), 0.0, sin(angle));
        point   = vec3(SPRAY_ROCK_X, 0.0, SPRAY_ROCK_Z) + SPRAY_ROCK_WATERLINE * outward;
    }

    // 2. Section 5: how fast the water comes at the object. It climbs it: the point's depth under the
    //    water grows, whether the water rises or a bow drives down into a wave. And it runs into it:
    //    the water's own horizontal speed toward the object. Both are this frame against last frame's,
    //    which is this point's slot.
    vec3  water      = seaDisplacementAbove(point.xz, spray.patchSizes, spray.weights);
    float submersion = water.y - point.y;
    bool  reset      = (spray.flags & SPRAY_FLAG_RESET) != 0u || spray.deltaTime <= 0.0;
    vec4  previous   = reset ? vec4(submersion, water.xz, 0.0) : probes[id];
    probes[id]       = vec4(submersion, water.xz, 0.0);
    float time       = max(spray.deltaTime, 1e-4);
    float rise       = (submersion - previous.x) / time;
    vec2  flow       = (water.xz - previous.yz) / time;
    float inward     = -dot(flow, outward.xz);
    float impact     = min(max(rise, 0.0) + max(inward, 0.0), SPRAY_MAX_IMPACT);   // m/s; a fold can spike it

    // 3. Only near the waterline does anything happen, and only the part of the impact past the
    //    threshold counts: the strength, which throws spray (section 6) and leaves foam (section 7).
    if (abs(submersion) > 1.0) { return; }
    float strength = impact - spray.sprayThreshold;

    // 4. Section 7: foam where the water hits hard, more the harder it hits.
    float foam     = spray.foamStamp * strength;
    if (foam > 0.0)
    {
        stampFoam(point.xz, foam);
    }

    // 5. Section 6: only past the threshold does the water throw spray. How many particles: the rate
    //    times the strength times the step. The fraction left over becomes one more particle as often
    //    as it is large, so the average comes out right.
    if (!(strength > 0.0)) { return; }   // this way round, NaN goes home as well
    uint  random = seedRandom(id, spray.frameNumber);
    float wanted = spray.sprayRate * strength * spray.deltaTime;
    if (isnan(wanted) || isinf(wanted) || wanted < 0.0) { return; }
    float rounding = randomFloat(random);
    uint count = wanted >= float(SPRAY_REQUEST_CAPACITY) ? SPRAY_REQUEST_CAPACITY
               : uint(wanted) + (rounding < fract(wanted) ? 1u : 0u);

    // 6. A place in the list for each of them. What does not fit in is left out.
    uint first = atomicAdd(requestCount, count);
    for (uint i = 0u; i < count && first + i < SPRAY_REQUEST_CAPACITY; ++i)
    {
        // Up and out from the object, fanned by a random nudge, faster the harder the water hits.
        vec3  nudge     = vec3(randomFloat(random), randomFloat(random), randomFloat(random)) * 2.0 - 1.0;
        vec3  direction = normalize(outward * 0.4 + vec3(0.0, 1.0, 0.0) + 0.4 * nudge);
        float speed     = spray.sprayLaunch * strength * (0.6 + 0.8 * randomFloat(random));
        vec3  start     = vec3(point.x, water.y, point.z) + outward * (0.3 * randomFloat(random));
        float lifetime  = 1.0 + randomFloat(random);
        requests[first + i] = SprayRequest(vec4(start, lifetime), vec4(direction * speed + 0.5 * objectVelocity, 0.0));
    }
}
```

</details>

Next: [32 — A Boat](32-A-Boat.md)
