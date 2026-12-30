# 55 — Sorted Smoke, page 2: smoke

**Chapter 55's pages:** [1. Parts 1 and 2 — Covering needs an order, and a sort on the
GPU](55-Sorted-Smoke.md) · **2. Part 3 — Smoke**.

Sorted, the cover test stands still, and from every side the right puff is in front. And it
still is a heap of round cards. On this page the cards become smoke.

Your program has sections 1 to 4 in it, and the supplied test with its line
`PF_TEST_FLIPBOOK` at 0. What you need to know before stands at the top of [page 1](55-Sorted-Smoke.md).

# Part 3 — Smoke (sections 5–7)

## 5. A flipbook baked in compute

A puff of smoke has billows. It is bright on top and dark below. And while it grows old it
gets thin and tears into wisps. So a card needs a picture, and the picture has to change
over its life.

That is a **flipbook**: 16 small pictures of one puff, from its birth to its end, shown one
after the other. Four different puffs have one each, so there are 64 pictures. A compute
shader draws them once, when the demo starts, into one large image, the **atlas**:

| | |
| --- | --- |
| The image | 1,024 × 1,024 texels, `R8G8B8A8_UNORM` |
| Its cells | 8 × 8, each with 128 × 128 texels |
| Which picture is where | cell = puff · 16 + picture, row by row |

**Work it out:** a cell has 128 texels, but the picture in it only has 120, with 4 empty
ones around it. What are they for? Think of what a sampler does at the very edge of a
picture.

<details>
<summary>Check your answer</summary>

It blends neighbors. At the edge of a picture it takes a half of the texel outside, and
without a border that would be the puff next door. One empty texel would be enough here.
(The rest is for smaller copies of the atlas, if somebody makes them. Section 7 says more.)

</details>

**Work it out:** a texel has a color and an alpha. Say that a puff is grey, 0.6, and ends
abruptly: one texel has the alpha 1, and the next one is empty, with all four numbers 0.
What does the sampler give you halfway between them? What does the blending of section 1
make of it, if the shader first multiplies the color by the alpha? And what, if the texture
holds a color that is multiplied *already*?

<details>
<summary>Check your answer</summary>

Halfway there is a color of 0.3 and an alpha of 0.5. Multiplied by the alpha, 0.3 becomes
0.15. That is a quarter of the light at a place where it should be half. All around the puff
there would be a dark rim.

If the texture holds products, halfway is 0.3, and that is right: half a puff gives half its light.

</details>

> **Jump:** so the atlas holds *premultiplied* colors: how bright the puff is there, times
> how much of it is there. An empty texel is (0, 0, 0, 0). From now on you never blend the
> color without its alpha, neither in the sampler, nor between two pictures, nor on the
> screen.

### Which picture belongs to which age?

A particle is as old as its share of its life says, from 0 to 1. **Predict:** what is wrong
with `floor(life * 16)`? Which picture do you get at the very end, at 1? And from which age
on is the last picture shown?

<details>
<summary>Check your prediction</summary>

At 1 it gives 16. But the pictures are called 0 to 15, so that is the first one of the
*next* puff: for a moment an old wisp turns into a dense young puff. And the last picture
appears at 15/16 already.

</details>

### No two alike

**Work it out:** each puff should have one of the four shapes, be turned a little, and
perhaps be mirrored, and it must keep all that as long as it lives. But the sort changes its
place in the list in every frame, and the struct of a particle has no room left. Where do
you take a number from that is always the same for this particle?

<details>
<summary>Check your answer</summary>

From its slot. It has the same one all its life. A hash of it gives a random number, and
with another *salt* another one for each purpose. (The next particle in this slot gets the
same numbers. Among dozens of puffs nobody will notice.)

</details>

**Work it out:** the light in the pictures will come from above. How far may you turn a card
before somebody notices? And what about mirroring it?

<details>
<summary>Check your answer</summary>

If you turn it by a half, the light comes from below. So a puff begins at most 20 degrees
away from upright, and turns by at most 29 more in its whole life. To mirror it left and
right does no harm at all: the light stays above. With that, four puffs look like eight.

</details>

### The numbers in a header

All this goes into another header for both languages,
`Shaders/Particles/ParticleFlipbook.h`. The names first:

```cpp
/* Chapter 55. The smoke flipbook's layout, a particle's frame in it, and the per-slot
   numbers that pick its shape and turn it. One header for C++ and GLSL, like
   EmitterShapes.h: the bake, both curves shaders and the CPU test use the same functions. */
#ifndef PF_PARTICLE_FLIPBOOK_H
#define PF_PARTICLE_FLIPBOOK_H
#include "ParticleTypes.h"

/* One atlas, PARTICLE_FLIPBOOK_SIZE texels square: GRID x GRID cells of CELL texels. A
   transparent BORDER runs round each cell's content, so a filtered read at the content's
   edge takes nothing from the next cell. SHAPES puffs, each FRAMES frames of its life in
   order: cell = shape * FRAMES + frame, row by row. */
#define PARTICLE_FLIPBOOK_SIZE    1024
#define PARTICLE_FLIPBOOK_GRID    8
#define PARTICLE_FLIPBOOK_CELL    128
#define PARTICLE_FLIPBOOK_BORDER  4
#define PARTICLE_FLIPBOOK_CONTENT (PARTICLE_FLIPBOOK_CELL - 2 * PARTICLE_FLIPBOOK_BORDER)
#define PARTICLE_FLIPBOOK_SHAPES  4
#define PARTICLE_FLIPBOOK_FRAMES  16

/* How far a puff is turned. The light is baked from a cell's top, so a puff starts within
   PARTICLE_FLIPBOOK_TURN_START of upright (radians, either way) and turns at most
   PARTICLE_FLIPBOOK_TURN_OVER_LIFE more over its whole life, however long that life is. */
#define PARTICLE_FLIPBOOK_TURN_START     0.34906585f  /* 20 degrees */
#define PARTICLE_FLIPBOOK_TURN_OVER_LIFE 0.5f         /* about 29 degrees */

/* The per-slot numbers' salts, one per use, so no two uses draw the same number. */
#define PARTICLE_SLOT_SALT_SHAPE    6u
#define PARTICLE_SLOT_SALT_ROTATION 2u
#define PARTICLE_SLOT_SALT_SPIN     3u
#define PARTICLE_SLOT_SALT_MIRROR   4u
```

and then what C++ and GLSL call by different names, as in Chapter 54's headers:

```cpp
#ifdef __cplusplus
#include <algorithm>
#include <cmath>
namespace pf::demos::particles {
using std::clamp;
using std::floor;
using std::min;
using glm::ivec2;
#define PF_FLIPBOOK_FUNCTION inline
#else
#define PF_FLIPBOOK_FUNCTION
#endif
```

<a id="ch55-flipbook-frames-at-the-ends"></a>

### Attempt CH55-flipbook-frames-at-the-ends: a frame for every life, and nothing past the last

A particle between two pictures shows both, blended. So it needs three things: a picture,
the next one, and how much of the next. Write them, each function with
`PF_FLIPBOOK_FUNCTION` in front:

- `float particleFlipbookPosition(float life)`: where between the pictures it is. 0 is the
  first, and the last one is reached at the end of its life, and not before. A life below 0
  or above 1 counts as 0 or 1.
- `int particleFlipbookFrame(float position)` and `int particleFlipbookNextFrame(float
  position)`: the picture at or before this place, and the one after it. Neither of them
  ever goes past the last.
- `float particleFlipbookBlend(float position)`: how much of the next one, from 0 to 1.
- `float particleFlipbookFrameLife(int frame)`: the way back. At which age has the picture
  to be *drawn*?
- `ivec2 particleFlipbookCellOrigin(int cell)`: the first texel of the picture in a cell,
  inside of the border.

**Acceptance:** Checkpoint 9.

**Transfer:** a flame may flicker through its pictures again and again, as long as it lives.
After the last one comes the first. What are the position, the next picture and the blend
then? And why is it 16 now, and not 15?

<details>
<summary>Hint 1: how many steps?</summary>

Sixteen pictures have fifteen gaps between them. Like the posts of a fence.

</details>

<details>
<summary>Hint 2: at the end</summary>

There the position is 15 exactly, so the blend is 0. But the *next* picture would be 16. It
does not show, because it counts for nothing. And still nobody should read it: for the last
puff that cell does not exist.

</details>

<details>
<summary>Hint 3: from a cell to a texel</summary>

`cell % 8` is the column and `cell / 8` the row. Times 128, plus the border.

</details>

<details>
<summary>Worked solution: fifteen gaps, and a last picture that stays</summary>

```cpp
/* How far through its frames a particle is: 0 at birth, FRAMES - 1 at the end of its life. */
PF_FLIPBOOK_FUNCTION float particleFlipbookPosition(float life)
{
    return clamp(life, 0.0f, 1.0f) * float(PARTICLE_FLIPBOOK_FRAMES - 1);
}

/* The frame at or before the position; at the end of a life, the last frame. */
PF_FLIPBOOK_FUNCTION int particleFlipbookFrame(float position)
{
    return min(int(floor(position)), PARTICLE_FLIPBOOK_FRAMES - 1);
}

/* The next frame, held at the last. */
PF_FLIPBOOK_FUNCTION int particleFlipbookNextFrame(float position)
{
    return min(particleFlipbookFrame(position) + 1, PARTICLE_FLIPBOOK_FRAMES - 1);
}

/* How much of the next frame to blend in: the fraction past the frame, 0 at the last. */
PF_FLIPBOOK_FUNCTION float particleFlipbookBlend(float position)
{
    return position - float(particleFlipbookFrame(position));
}

/* The life frame f shows, which the bake draws it at: 0 for the first, 1 for the last. Its position
   is f again, exactly in IEEE float (the CPU test checks it; no shader relies on it):
   particleFlipbookPosition(particleFlipbookFrameLife(f)) == f. */
PF_FLIPBOOK_FUNCTION float particleFlipbookFrameLife(int frame)
{
    return float(frame) / float(PARTICLE_FLIPBOOK_FRAMES - 1);
}

/* A cell's content: its top-left texel, past the border. */
PF_FLIPBOOK_FUNCTION ivec2 particleFlipbookCellOrigin(int cell)
{
    return ivec2(cell % PARTICLE_FLIPBOOK_GRID, cell / PARTICLE_FLIPBOOK_GRID) * PARTICLE_FLIPBOOK_CELL
         + PARTICLE_FLIPBOOK_BORDER;
}
```

**The transfer.** In a circle there are as many gaps as pictures, for the last one goes over
into the first. So: position = the fractional part of (age · how many rounds in a second),
times 16. The next picture is (picture + 1) % 16, and the blend is what is behind the point.

</details>

The last piece has the hash, and the two functions that come from it. It also closes the header:

```cpp
/* Chapter 21's PCG hash (Random.glsl's pcgHash), under its own name so a shader can include
   both. Every output bit depends on every input bit. */
PF_FLIPBOOK_FUNCTION uint particleSlotHash(uint value)
{
    uint state = value * 747796405u + 2891336453u;
    uint word  = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

/* A number in [0, 1) fixed for a slot and a use: the top 24 bits of a hash. A particle keeps
   its slot all its life, so the number does not change while it lives; a slot reused by a new
   particle gives it the same number, which the eye cannot tell from a new one. */
PF_FLIPBOOK_FUNCTION float particleSlotRandom(uint slot, uint salt)
{
    return float(particleSlotHash(slot ^ particleSlotHash(salt)) >> 8u) * (1.0f / 16777216.0f);
}

/* The slot's shape, one of SHAPES. */
PF_FLIPBOOK_FUNCTION int particleFlipbookShape(uint slot)
{
    return min(int(particleSlotRandom(slot, PARTICLE_SLOT_SALT_SHAPE) * float(PARTICLE_FLIPBOOK_SHAPES)),
               PARTICLE_FLIPBOOK_SHAPES - 1);
}

/* How far the slot's puff is turned, in radians, at a life from 0 to 1: within TURN_START of
   upright at birth, and at most TURN_OVER_LIFE more by its end, however long the life is. */
PF_FLIPBOOK_FUNCTION float particleFlipbookTurn(uint slot, float life)
{
    return (2.0f * particleSlotRandom(slot, PARTICLE_SLOT_SALT_ROTATION) - 1.0f) * PARTICLE_FLIPBOOK_TURN_START
         + (2.0f * particleSlotRandom(slot, PARTICLE_SLOT_SALT_SPIN) - 1.0f) * PARTICLE_FLIPBOOK_TURN_OVER_LIFE * life;
}

#undef PF_FLIPBOOK_FUNCTION
#ifdef __cplusplus
}
#endif
#endif
```

<a id="checkpoint-9"></a>

### Checkpoint 9: 30 checks

Before anything is drawn, ask the test. In `ParticleSmokeTests.cpp` the line near the top
says 1 now:

```cpp
#define PF_TEST_FLIPBOOK 1   // 0 before section 5, 1 once it adds ParticleFlipbook.h
```

Generate, build and run `TutorialParticleSmokeTests` as at checkpoint 4. It says
`30 checks.`, and the line with `SKIP` is gone. It tries 10,001 ages for each puff, and
looks whether every picture that you name is one of that puff.

### 64 pictures, drawn by a compute shader

The shader borrows from Chapter 28's clouds. If you have not read that one, this is all that
you need:

- **Worley noise** is the distance to the nearest of many scattered points. One minus that
  looks like round billows.
- **Perlin noise** is smooth hills and valleys. It fills the gaps between the billows.
- To **erode** a shape means to take away most where it is thin. Then its edge tears, and
  its middle stays.
- **Light in fog:** each layer takes the same share of what reaches it. So the light falls
  like `exp(-something · how much is above)`.

The beginning of `Shaders/Particles/ParticleAtlasBake.comp.glsl`, and how a puff is made:
billows, eroded by smaller billows, and less and less towards the edge.

```glsl
// Shaders/Particles/ParticleAtlasBake.comp.glsl - Chapter 55: the smoke flipbook, baked once at setup
// with Chapter 28's tiling noise. Each cell is a puff of Perlin-Worley billows, eroded by Worley
// billows and cut off by a radius. A shape's 16 frames raise the cut with age, so the puff thins and
// breaks into wisps over its life, once, with no loop. The light is baked from the cell's top.
// Two passes: pass 0 writes each texel's density to a scratch image; pass 1 walks each column of a
// cell from the top, adding up the density above, and writes the lit, premultiplied atlas.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "Random.glsl"
#include "../Clouds/CloudNoise.glsl"
#include "ParticleFlipbook.h"

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D atlas;   // rgb = shade x a, a = density
layout(set = 0, binding = 1, rgba8) uniform image2D density;            // pass 0 writes it, pass 1 reads it

layout(push_constant) uniform BakeParameters
{
    uint pass;   // 0 density, 1 light
};
```

```glsl
// Chapter 28's CloudShapeNoise R channel, at a period of our choosing: Worley billows, filled
// in with gradient noise.
float perlinWorley(vec3 p, int period)
{
    float perlin = clamp(gradientFbm(p, period, 4, 0u) * 2.0 + 0.5, 0.0, 1.0);
    float worley = 1.0 - worleyNoise(p, period, 10u);
    return worley + perlin * (1.0 - worley);
}

// Its G, B and A channels as one sum: three Worley octaves, weighted 0.625, 0.25 and 0.125 as in Chapter 28.
float worleyBillows(vec3 p, int period)
{
    return 0.625 * (1.0 - worleyNoise(p, period, 11u))
         + 0.25  * (1.0 - worleyNoise(p, period * 2, 12u))
         + 0.125 * (1.0 - worleyNoise(p, period * 4, 13u));
}

// Positive inside a puff: the base shape eroded by the billows. Chapter 28 section 9 erodes the
// other way round, most where its billows are weak; here the strongest billows lose most. Minus a
// radial term that pulls the edge in. Its zero contour is the puff's wavy outline.
float puffField(vec2 uv, float z)
{
    vec3  p       = vec3((uv + 1.0) * 0.5, z);
    float base    = perlinWorley(p, 4);
    float billows = worleyBillows(p, 8);
    float eroded  = clamp((base - 0.35 * billows) / (1.0 - 0.35 * billows), 0.0, 1.0);
    return eroded - 1.15 * dot(uv, uv);
}
```

**Work it out:** the light at a texel depends on everything *above* it in its puff, and a
little on its neighbors to the left and right, so that there are no stripes. There are two
images, `density` and `atlas`, and the shader runs twice. Why is one image not enough?

<details>
<summary>Check your answer</summary>

It would write the lit result over the density, while another invocation still needs that
density. Who comes first, nobody knows. So the first pass writes how dense every texel is.
Then comes a barrier. The second one reads only that, and writes only the atlas.

</details>

The first pass: which picture is this texel in, and how old is the puff there? `cut` rises
with the age, and what is below it is empty. So an old puff only keeps its thickest billows.

```glsl
void main()
{
    if (pass == 0u)
    {
        // One texel per invocation. The border stays empty.
        ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
        if (any(greaterThanEqual(texel, ivec2(PARTICLE_FLIPBOOK_SIZE)))) { return; }
        ivec2 cell  = texel / PARTICLE_FLIPBOOK_CELL;
        int   index = cell.y * PARTICLE_FLIPBOOK_GRID + cell.x;
        ivec2 local = texel - particleFlipbookCellOrigin(index);
        float a     = 0.0;
        if (all(greaterThanEqual(local, ivec2(0))) && all(lessThan(local, ivec2(PARTICLE_FLIPBOOK_CONTENT))))
        {
            vec2  uv    = (vec2(local) + 0.5) / float(PARTICLE_FLIPBOOK_CONTENT) * 2.0 - 1.0;   // v = -1 at the top
            int   shape = index / PARTICLE_FLIPBOOK_FRAMES;
            float life  = particleFlipbookFrameLife(index % PARTICLE_FLIPBOOK_FRAMES);
            // Each shape its own slice of the noise, drifting a little with age; the cut rises with age.
            float z   = fract(float(shape) * 0.25 + 0.12 * life);
            float cut = 0.02 + 0.42 * pow(life, 1.4);
            a = smoothstep(cut, cut + 0.65, puffField(uv, z)) * 0.92;
        }
        imageStore(density, texel, vec4(a));
        return;
    }
```

The second pass takes one column of a picture in each invocation. It goes down from the top,
and adds up what lies above:

```glsl
    // Pass 1: x is the atlas's column, y the cell's row. Light enters at the cell's top and is dimmed
    // by the density above each texel (Beer-Lambert). The density is blurred across, a Gaussian of
    // 3 texels, so neighbouring columns do not band; outside the cell the blur repeats its edge.
    int column  = int(gl_GlobalInvocationID.x);
    int cellRow = int(gl_GlobalInvocationID.y);
    if (column >= PARTICLE_FLIPBOOK_SIZE || cellRow >= PARTICLE_FLIPBOOK_GRID) { return; }
    ivec2 origin = particleFlipbookCellOrigin(cellRow * PARTICLE_FLIPBOOK_GRID + column / PARTICLE_FLIPBOOK_CELL);
    int   left   = origin.x;
    int   right  = left + PARTICLE_FLIPBOOK_CONTENT - 1;
    int   top    = origin.y - PARTICLE_FLIPBOOK_BORDER;   // the cell's own top row

    const float OPTICAL_DEPTH = 9.0;    // through a whole cell of full density
    const float AMBIENT       = 0.30;   // the light that reaches the darkest texel
    float weights[10];
    float total = 0.0;
    for (int d = 0; d <= 9; ++d)
    {
        weights[d] = exp(-float(d * d) / 18.0);
        total += d == 0 ? weights[d] : 2.0 * weights[d];
    }

    float above = 0.0;   // density summed down the column so far
    for (int y = 0; y < PARTICLE_FLIPBOOK_CELL; ++y)
    {
        ivec2 texel = ivec2(column, top + y);
        bool  inside = column >= left && column <= right
                    && y >= PARTICLE_FLIPBOOK_BORDER && y < PARTICLE_FLIPBOOK_BORDER + PARTICLE_FLIPBOOK_CONTENT;
        if (!inside)
        {
            imageStore(atlas, texel, vec4(0.0));
            continue;
        }
        float soft = 0.0;
        for (int d = -9; d <= 9; ++d)
        {
            soft += weights[abs(d)] * imageLoad(density, ivec2(clamp(column + d, left, right), texel.y)).r;
        }
        soft /= total;
        float depth = above + 0.5 * soft;   // to the texel's middle
        above += soft;
        float shade = AMBIENT + (1.0 - AMBIENT) * exp(-OPTICAL_DEPTH * depth / float(PARTICLE_FLIPBOOK_CONTENT));
        float a     = imageLoad(density, texel).r;
        imageStore(atlas, texel, vec4(vec3(shade * a), a));   // premultiplied
    }
}
```

**`ParticleAtlas`** owns the image and its sampler. **Write it.** You have seen every part
of it: `createStorageImage` for both images, a sampler that blends and does not repeat, a
set with two storage images, a pipeline, and one `immediateSubmit` with both passes. Three
things to think of: the barrier between the passes; the layout in which the fragment shader
wants the atlas afterwards; and what can be thrown away once it is done.

<details>
<summary><code>ParticleAtlas.h</code> and <code>ParticleAtlas.cpp</code></summary>

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 55: the smoke flipbook's atlas, baked in compute once at setup
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Particles/ParticleAtlas.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

namespace pf::demos::particles {

// Owns the atlas image the curves look's fragment shader samples, and its sampler. Create bakes it
// with a scratch image and a pipeline it makes and destroys itself. Constructing it touches no GPU.
class ParticleAtlas
{
public:
    InitializationResult Create(const vulkan_graphics::VulkanContext& context, VkPipelineCache pipelineCache);
    void                 Destroy();

    VkImageView View() const { return m_atlas.view; }
    VkSampler   Sampler() const { return m_sampler; }

private:
    vulkan_graphics::VulkanContext  m_vulkan;
    vulkan_graphics::AllocatedImage m_atlas;      // RGBA8, premultiplied: rgb = shade x a
    VkSampler                       m_sampler = VK_NULL_HANDLE;
};

} // namespace pf::demos::particles
```

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 55: the smoke flipbook's atlas, baked in compute once at setup
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Particles/ParticleAtlas.cpp
#include "PillowFort/Demos/Particles/ParticleAtlas.h"

#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"
#include "Particles/ParticleFlipbook.h"

#include <array>

namespace pf::demos::particles {

using namespace vulkan_graphics;

// Eight bits a channel is plenty for a shade and a density, and RGBA8 is a storage format every
// device supports; R8 would need an optional feature.
static constexpr VkFormat ATLAS_FORMAT = VK_FORMAT_R8G8B8A8_UNORM;
```

```cpp
InitializationResult ParticleAtlas::Create(const VulkanContext& context, VkPipelineCache pipelineCache)
{
    m_vulkan = context;
    const VkExtent2D extent{ PARTICLE_FLIPBOOK_SIZE, PARTICLE_FLIPBOOK_SIZE };

    // Chapter 20 section 4's helper: the image, its view, and its move to GENERAL for compute.
    m_atlas = createStorageImage(m_vulkan, ATLAS_FORMAT, extent, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
    AllocatedImage density = createStorageImage(m_vulkan, ATLAS_FORMAT, extent, VK_IMAGE_USAGE_STORAGE_BIT);
    if (m_atlas.image == VK_NULL_HANDLE || density.image == VK_NULL_HANDLE)
    {
        destroyImage(m_vulkan, density);
        return InitializationResult::failure("Creating the smoke flipbook's images failed.");
    }

    // Linear between texels, clamped, one level: the border keeps the cells apart.
    const VkSamplerCreateInfo samplerInfo{
        .sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter    = VK_FILTER_LINEAR,
        .minFilter    = VK_FILTER_LINEAR,
        .mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .minLod       = 0.0f,
        .maxLod       = 0.0f,
    };
    VkSampler createdSampler = VK_NULL_HANDLE;
    if (vkCreateSampler(m_vulkan.device, &samplerInfo, nullptr, &createdSampler) != VK_SUCCESS)
    {
        destroyImage(m_vulkan, density);
        return InitializationResult::failure("Creating the smoke flipbook's sampler failed.");
    }
    m_sampler = createdSampler;
```

```cpp
    // The bake's set, layout and pipeline, used once here and destroyed below.
    VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
    VkDescriptorPool      pool      = VK_NULL_HANDLE;
    VkDescriptorSet       set       = VK_NULL_HANDLE;
    VkPipelineLayout      layout    = VK_NULL_HANDLE;
    VkPipeline            pipeline  = VK_NULL_HANDLE;
    const auto release = [&]() {
        vkDestroyPipeline(m_vulkan.device, pipeline, nullptr);
        vkDestroyPipelineLayout(m_vulkan.device, layout, nullptr);
        vkDestroyDescriptorPool(m_vulkan.device, pool, nullptr);   // frees the set
        vkDestroyDescriptorSetLayout(m_vulkan.device, setLayout, nullptr);
        destroyImage(m_vulkan, density);
    };

    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .descriptorCount = 1,
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },   // the atlas
        { .binding = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .descriptorCount = 1,
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },   // the density
    };
    if (!createDescriptorSets(m_vulkan, bindings, setLayout, pool, { &set, 1 }))
    {
        release();
        return InitializationResult::failure("Creating the smoke flipbook bake's descriptor set failed.");
    }
    const std::array<VkDescriptorImageInfo, 2> images{ {
        { .imageView = m_atlas.view, .imageLayout = VK_IMAGE_LAYOUT_GENERAL },
        { .imageView = density.view, .imageLayout = VK_IMAGE_LAYOUT_GENERAL },
    } };
    std::array<VkWriteDescriptorSet, 2> writes{};
    for (uint32_t i = 0; i < 2; ++i)
    {
        writes[i] = VkWriteDescriptorSet{
            .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet          = set,
            .dstBinding      = i,
            .descriptorCount = 1,
            .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
            .pImageInfo      = &images[i],
        };
    }
    vkUpdateDescriptorSets(m_vulkan.device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);

    const VkPushConstantRange pushRange{ VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(uint32_t) };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &setLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    if (vkCreatePipelineLayout(m_vulkan.device, &layoutInfo, nullptr, &layout) != VK_SUCCESS)
    {
        release();
        return InitializationResult::failure("vkCreatePipelineLayout failed for the smoke flipbook's bake.");
    }
    pipeline = createComputePipeline(m_vulkan.device, pipelineCache, "Particles/ParticleAtlasBake.comp.spv", layout);
    if (pipeline == VK_NULL_HANDLE)
    {
        release();
        return InitializationResult::failure("Creating the smoke flipbook bake's pipeline failed.");
    }
```

```cpp
    // One submission, waited for: Chapter 28 section 7's bake at setup.
    const InitializationResult baked = immediateSubmit(m_vulkan, [&](VkCommandBuffer commandBuffer) {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0, 1, &set, 0, nullptr);

        // Pass 0: the density, a texel an invocation.
        const uint32_t densityPass = 0;
        vkCmdPushConstants(commandBuffer, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(densityPass), &densityPass);
        vkCmdDispatch(commandBuffer, groupCount(PARTICLE_FLIPBOOK_SIZE, 8), groupCount(PARTICLE_FLIPBOOK_SIZE, 8), 1);

        // Pass 1 reads what pass 0 wrote.
        computeToComputeBarrier(commandBuffer);

        // Pass 1: the light, a column of one cell row an invocation.
        const uint32_t lightPass = 1;
        vkCmdPushConstants(commandBuffer, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(lightPass), &lightPass);
        vkCmdDispatch(commandBuffer, groupCount(PARTICLE_FLIPBOOK_SIZE, 8), groupCount(PARTICLE_FLIPBOOK_GRID, 8), 1);

        // Chapter 04's row "Compute result sampled by a later shader": the atlas, out of GENERAL for
        // the fragment shader that samples it from now on.
        transitionImage(commandBuffer, m_atlas.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    });
    release();   // immediateSubmit waited: the scratch image and the bake's pipeline are done with
    return baked;
}

void ParticleAtlas::Destroy()
{
    if (m_vulkan.device == VK_NULL_HANDLE) { return; }   // Create never ran: nothing to free
    vkDestroySampler(m_vulkan.device, m_sampler, nullptr);
    destroyImage(m_vulkan, m_atlas);
    m_sampler = VK_NULL_HANDLE;
}

} // namespace pf::demos::particles
```

`release` takes back all that only the bake needed: its pipeline, its set, and the image
with the densities.

</details>

**Build here once.** The demo has to own the atlas for that. Look ahead to the four listings
for `ParticlesDemo.h`, `Setup` and `Teardown`, near the end of the next section, and type
them now. Leave out only the line with `m_ramp.Create`, and keep the old one. Run
`GenerateProjects.bat --tutorial-tests`, build **Debug**, and start. The compute shader
draws its 64 pictures, but nobody shows them yet, so you see what you saw before. Validation
must be silent, also when you close the program.

### The atlas in set 2

Set 2 has the ramp, for the vertex shader. Now it gets a second binding, for the fragment
shader. The ramp's class makes that set, so it is handed the atlas. In `ParticleRamp.h`, in
place of the first two lines of the comment above the class, and of the line with `Create`:

```cpp
// Owns the ramp's image, which the curves look's vertex shader samples, and set 2, which binds it and,
// from Chapter 55, the flipbook's atlas (ParticleAtlas owns that). It holds no opinion about which
// table is in the image: the caller says when to copy a new one.
```

```cpp
    // Chapter 55: set 2's binding 1 is the smoke flipbook's atlas, which the caller owns and has baked.
    InitializationResult Create(const vulkan_graphics::VulkanContext& context,   // section 5
                                VkImageView atlasView, VkSampler atlasSampler);
```

In `ParticleRamp.cpp`, in place of the first line of `Create`, and of its part from the
comment `// Set 2, read by the vertex shader only.` to `vkUpdateDescriptorSets`:

```cpp
InitializationResult ParticleRamp::Create(const VulkanContext& context, VkImageView atlasView, VkSampler atlasSampler)
```

```cpp
    // Set 2. Binding 0, the ramp, is read by the vertex shader; Chapter 55's binding 1, the flipbook's atlas,
    // by the fragment shader. Chapter 20 section 4's helper makes the layout, the pool and the set.
    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
          .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_VERTEX_BIT },
        { .binding = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
          .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT },
    };
    if (!createDescriptorSets(m_vulkan, bindings, m_setLayout, m_descriptorPool, { &m_set, 1 }))
    {
        return InitializationResult::failure("Creating the particle look descriptor set failed.");
    }
    const VkDescriptorImageInfo imageDescriptors[] = {
        { .sampler = m_sampler, .imageView = m_ramp.view, .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
        { .sampler = atlasSampler, .imageView = atlasView, .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
    };
    VkWriteDescriptorSet writes[2]{};
    for (uint32_t i = 0; i < 2; ++i)
    {
        writes[i] = VkWriteDescriptorSet{
            .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet          = m_set,
            .dstBinding      = i,
            .descriptorCount = 1,
            .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .pImageInfo      = &imageDescriptors[i],
        };
    }
    vkUpdateDescriptorSets(m_vulkan.device, 2, writes, 0, nullptr);
```

`ParticlesDemo.h` includes the atlas after `EmissionSchedule.h`, and has it after `m_sort`:

```cpp
#include "PillowFort/Demos/Particles/ParticleAtlas.h"
```

```cpp
    ParticleAtlas             m_atlas;                      // Chapter 55: the smoke flipbook, set 2's binding 1
```

`Setup` makes it before the ramp, in place of the line that made the ramp, and `Teardown`
gives it back after the ramp:

```cpp
    if (auto result = m_atlas.Create(m_vulkan, m_pipelineCache); !result) { return result; }   // Chapter 55
    if (auto result = m_ramp.Create(m_vulkan, m_atlas.View(), m_atlas.Sampler()); !result)  { return result; }   // Chapter 54
```

```cpp
    m_atlas.Destroy();  // Chapter 55
```

And in `ParticleCurves.frag.glsl` the atlas stands below `sceneDepth`:

```glsl
layout(set = 2, binding = 1) uniform sampler2D flipbookAtlas;   // Chapter 55, section 5: premultiplied
```

<a id="checkpoint-10"></a>

### Checkpoint 10: all 64 on every card

You want to see the pictures before you choose one. So let every card show the whole atlas.
The last line of the fragment shader becomes, for now:

```glsl
    outColor = texture(flipbookAtlas, corner * vec2(0.5, -0.5) + 0.5);   // for now: all 64 pictures
```

Run `GenerateProjects.bat --tutorial-tests`, build **Debug**, and start with the cover test.
There are far too many cards to see one. So Ctrl+click **Rate (per s)**, in the group
**Emitter**, and type 2. After five seconds only a few are left. Go near one, and tick
**Paused**.

There are 8 rows of 8 pictures. Two rows belong together: the first 16 are one puff, from its
birth to its end. **Look at them:** where does the light come from? What becomes of a puff
in its old age? And is every picture alone in its cell, with a little air around it?

**Take something out:** in `ParticleAtlas.cpp`, in the `transitionImage` at the end of the
bake, put `VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE` in place of its first stage and
access. **Predict** what validation says at the next start. Then put them back.

<details>
<summary>What it says</summary>

`SYNC-HAZARD-WRITE-AFTER-WRITE` at `vkCmdPipelineBarrier2`. To change the layout of an image
is to write it. The second pass has written it, too, and now nothing says that this comes
first.

</details>

### The right one on each card

What is the same all over a card, the vertex shader decides: which two pictures, how much of
the second, and how the card is turned. In `ParticleCurves.vert.glsl` the header goes below
`ParticleRampMath.h`, and three outputs below `cover`:

```glsl
#include "ParticleFlipbook.h"
```

```glsl
layout(location = 3) out vec2 atlasUv;          // Chapter 55: -1..1 across a cell's content, turned; v = -1 at its top
layout(location = 4) flat out ivec2 frames;     // Chapter 55: the two flipbook cells blended
layout(location = 5) out float frameBlend;      // Chapter 55: how much of the second
```

(`flat`, because there is nothing between picture 3 and picture 4 that the rasterizer could blend.)

**Write** the end of its `main`. The slot gives you the shape, the turn, and whether the
card is mirrored. The age gives you both pictures and the blend.

<details>
<summary>The end of <code>main</code></summary>

```glsl
    // Chapter 55, section 5: the flipbook. The slot picks one of the shapes and how the puff is turned.
    // The light is baked from a cell's top, so a puff starts near upright and turns only a little over its
    // life (particleFlipbookTurn); half the slots are mirrored. Nothing new is stored: the slot and the
    // life decide it all.
    int   shape = particleFlipbookShape(index);
    float turn  = particleFlipbookTurn(index, life);
    float flip  = particleSlotRandom(index, PARTICLE_SLOT_SALT_MIRROR) < 0.5 ? -1.0 : 1.0;
    // The quad's corner, right and up on screen, turned into the cell, whose v runs down from its top.
    vec2  screen = vec2(corner.x, -corner.y);
    float c = cos(turn), s = sin(turn);
    atlasUv = vec2((c * screen.x + s * screen.y) * flip, -s * screen.x + c * screen.y);

    float position = particleFlipbookPosition(life);
    frames     = shape * PARTICLE_FLIPBOOK_FRAMES + ivec2(particleFlipbookFrame(position), particleFlipbookNextFrame(position));
    frameBlend = particleFlipbookBlend(position);
```

</details>

The fragment shader gets the header below `FrameBlock.glsl`, one more push constant below
`softDistance`, the three inputs below `cover`, and a function above `main` that reads one
picture:

```glsl
    uint  flipbook;   // Chapter 55, section 5: 1 draws the atlas's puffs, 0 Chapter 54's round card
```

```glsl
layout(location = 3) in vec2 atlasUv;
layout(location = 4) flat in ivec2 frames;
layout(location = 5) in float frameBlend;
```

```glsl
// Chapter 55, section 5. One cell of the atlas at a point -1..1 across its content.
vec4 flipbookCell(int cell, vec2 uv)
{
    vec2 texel = vec2(particleFlipbookCellOrigin(cell)) + (uv + 1.0) * 0.5 * float(PARTICLE_FLIPBOOK_CONTENT);
    return texture(flipbookAtlas, texel / float(PARTICLE_FLIPBOOK_SIZE));
}
```

**Write its new `main`.** `shape` was one number until now, how much of the card is there.
From here on it is a `vec4`, premultiplied as in the atlas: how bright the puff is there,
times how much of it is there, and then how much of it is there.

- With the flipbook, `shape` is the two pictures, blended. A card that is turned has corners
  which lie outside of the picture. There it is empty.
- Without it, `shape` is the round card, four times the same number.
- The soft edge is a factor of its own, `fade`.
- Then section 1's output again. The smoke's own color is lit by the picture. Is the glow?

<details>
<summary>The new <code>main</code></summary>

```glsl
void main()
{
    // The shape, premultiplied: rgb is the light the puff lets through, a how much of it there is. The
    // round card is lit evenly. Then, as ParticleSoft.frag does, the fade where the particle meets a surface.
    vec4 shape;
    if (flipbook != 0u)
    {
        // A turned corner can leave the cell's content, toward the next cell: there the quad is empty.
        float inside = all(lessThanEqual(abs(atlasUv), vec2(1.0))) ? 1.0 : 0.0;
        shape = mix(flipbookCell(frames.x, atlasUv), flipbookCell(frames.y, atlasUv), frameBlend) * inside;
    }
    else
    {
        float falloff = max(1.0 - dot(corner, corner), 0.0);
        shape = vec4(falloff * falloff);
    }
    float fade = 1.0;
    if (softDistance > 0.0)
    {
        ivec2 pixel = ivec2(gl_FragCoord.xy);
        float depth = texelFetch(sceneDepth, pixel, 0).r;
        // A clear pixel has no surface. Leave it alone rather than subtracting
        // two large distances at the far plane.
        if (depth < 1.0)
        {
            float gap = viewDistance(depth) - viewDistance(gl_FragCoord.z);
            fade = clamp(gap / softDistance, 0.0, 1.0);
        }
    }
    // Coverage covers with the shape's own light and density; glow adds through its density.
    outColor = vec4((cover.rgb * cover.a * shape.rgb + color.rgb * shape.a) * fade, cover.a * shape.a * fade);
}
```

The glow is not: it is light that the particle gives, not light that falls on it. So it goes
with `shape.a`, and the color with `shape.rgb`.

</details>

### On the demo's side

In `ParticlesDemo.h` a setting goes below `lookKind`:

```cpp
    bool  flipbook          = false;    // Chapter 55: the curves look draws the baked smoke puffs, not round cards
```

In `ParticlesDemo.cpp` its box stands on the panel in **Look**, above **Soft intersection**:

```cpp
            if (settings.lookKind == LOOK_CURVES)   // Chapter 55, section 5
            {
                pf::debug_panels::checkbox("Flipbook", &settings.flipbook);
                ImGui::TextDisabled("Smoke puffs from an atlas baked at setup; off, Chapter 54's round card.");
            }
```

The fragment shader now reads 8 bytes of push constants and not 4, so its range grows, in
`CreateDrawPipelines`. (Both looks share this line. Chapter 21's shader simply does not look
at the second number.) And `RecordParticles` pushes both, in place of the push that is
there:

```cpp
        { VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(ParticleAppearance), 2 * sizeof(uint32_t) },   // Chapter 55: + the flipbook
```

```cpp
    // The soft distance, and Chapter 55's flipbook switch, which only ParticleCurves.frag reads.
    const struct { float softDistance; uint32_t flipbook; } fragmentWords{
        m_settings.softDistance, m_settings.lookKind == LOOK_CURVES && m_settings.flipbook ? 1u : 0u };
    vkCmdPushConstants(commandBuffer, m_drawLayout, VK_SHADER_STAGE_FRAGMENT_BIT,
                       sizeof(appearance), sizeof(fragmentWords), &fragmentWords);
```

And the preset. It is the cover test at half its rate, and in grey. **Work it out:** smoke
gets lighter as it gets old, so it needs two greys. May they be as far apart as you like?
Section 1 has the formula.

<details>
<summary>Check your answer, and the preset</summary>

When one puff passes another, they change places in the list. That is right, and still the
picture jumps, by *a · b · (B − A)*. The closer the two colors are, the smaller is the jump.
So the two greys lie close together.

At the end of the table:

```cpp
    // Chapter 55, section 5. Smoke: the flipbook's lit, eroding puffs, rising and widening. The grey is narrow,
    // linear 0.45 to 0.63 (the baked shade averages below 1, so it is lighter than flat smoke would be), so two
    // puffs that swap places step by little; the coverage fades in at birth and out at the end.
    { "Smoke", "smoke", ParticleSettings{
        .shapeKind = EMITTER_SHAPE_BALL, .shapeSize = 0.3f,
        .emitRate = 40.0f, .emitterHeight = 0.1f, .speed = 1.1f, .speedVariation = 0.5f, .spreadDegrees = 16.0f,
        .lifetime = 5.0f, .lifetimeVariation = 0.25f,
        .prewarmSeconds = 4.0f,
        .gravity = -0.6f, .drag = 0.6f,
        .lookKind = LOOK_CURVES, .flipbook = true,
        .curves = {
            .color    = { { 0.0f, { 0.701f, 0.701f, 0.701f } }, { 1.0f, { 0.815f, 0.815f, 0.815f } } },
            .size     = { { 0.0f, 0.4f }, { 0.25f, 0.9f }, { 0.6f, 1.4f }, { 1.0f, 1.9f } },
            .glow     = { { 0.0f, 0.0f }, { 1.0f, 0.0f } },
            .coverage = { { 0.0f, 0.0f }, { 0.08f, 0.6f }, { 0.7f, 0.51f }, { 1.0f, 0.0f } } } },
      { 2.8f, 11.0f, -8.0f } },
```

</details>

<details>
<summary>If you use the test <code>TutorialMirrorBatchTests</code></summary>

It checks that 4 bytes are pushed, and now there are 8. In `MirrorBatchTests.cpp`, in its
`vkCmdPushConstants`, in place of the two lines that begin with `check(layout ==
handle<VkPipelineLayout>(1503)`:

```cpp
            // The soft distance, and Chapter 55's flipbook switch beside it.
            check(layout == handle<VkPipelineLayout>(1503) && stages == VK_SHADER_STAGE_FRAGMENT_BIT &&
                  offset == sizeof(ParticleAppearance) && size == 2 * sizeof(uint32_t), "unexpected particle soft-intersection push");
```

</details>

<a id="checkpoint-11"></a>

### Checkpoint 11: smoke

Take the line of checkpoint 10 out, if it is still there, and build:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Debug /p:Platform=x64 /t:SandboxGame
if ($LASTEXITCODE -ne 0) { throw 'The game build failed.' }
& ./Build/Artifacts/Debug/SandboxGame/SandboxGame.exe --demo Particles --particle-preset smoke --sky sun --clouds 0
```

- Billows rise, bright above and dark below. They grow, get thin, tear, and fade. Nothing
  flickers, however you go round them. Tick **Paused**: it stands perfectly still.

  ![The Smoke preset: a column of grey puffs rising from the ground, billowy and dense near the base, with bright tops and shadowed undersides, widening as they rise and thinning into torn, wispy fragments near the top.](images/55-smoke.png)

- Untick **Flipbook** in **Look**: the same puffs as round cards. Tick it again.
- Untick **Sort back to front**. In grey you have to look closely, but it flickers where
  they overlap.
- **fire** and **firework** have not changed.

---

## 6. Fire to smoke

A fire is two things: a flame that gives light, and the smoke that it turns into, which
covers. Your particles can do both, and one of them can be the first while it is young and
the second when it is old.

**Work it out:** why not make it simple, and draw all flames first and all smoke after them,
or the other way round? Then nobody would have to sort the two together.

<details>
<summary>Check your answer</summary>

Some smoke is behind the flame and some in front of it. If all smoke comes last, it also
covers the flames that stand in front of it. If it comes first, it covers none. Only in
*one* list, from back to front, is everything drawn after all that is behind it, whatever it
is.

</details>

**Work it out:** you write the curves of such a particle, over its life from 0 to 1. It
begins white-hot and ends as grey smoke. When does the glow go, when does the coverage come,
and which color does it have at that moment? Remember what makes a change of places visible.

<details>
<summary>The preset</summary>

The glow is gone at 0.35. The coverage begins at 0.3, is at 0.5 by 0.45, and goes back to 0
at the end. By 0.4 the color has turned grey. So whatever covers much is grey, and when two
of them change places it hardly shows.

At the end of the table, after the smoke:

```cpp
    // Chapter 55, section 6. Fire under its own smoke, one pool and one sort: white-hot, then orange and deep red
    // while it glows, then a narrow grey that covers. The flame's glow fades out as the coverage fades in, so
    // what crosses is grey over grey; a young flame behind an old puff is covered, in order.
    { "Fire to smoke", "fire-to-smoke", ParticleSettings{
        .shapeKind = EMITTER_SHAPE_DISC, .shapeSize = 0.3f,
        .emitRate = 150.0f, .emitterHeight = 0.1f, .speed = 1.8f, .speedVariation = 0.3f, .spreadDegrees = 10.0f,
        .lifetime = 3.0f, .lifetimeVariation = 0.25f,
        .prewarmSeconds = 4.0f,
        .gravity = -1.8f, .drag = 0.8f,
        .lookKind = LOOK_CURVES, .flipbook = true,
        .curves = {
            .color    = { { 0.00f, { 1.00f, 0.95f, 0.70f } }, { 0.12f, { 1.00f, 0.60f, 0.12f } },
                          { 0.30f, { 0.60f, 0.10f, 0.03f } }, { 0.40f, { 0.70f, 0.70f, 0.70f } },
                          { 1.00f, { 0.77f, 0.77f, 0.77f } } },
            .size     = { { 0.00f, 0.25f }, { 0.20f, 0.55f }, { 0.40f, 0.60f }, { 1.00f, 1.40f } },
            .glow     = { { 0.00f, 0.45f }, { 0.20f, 0.35f }, { 0.35f, 0.0f } },
            .coverage = { { 0.00f, 0.0f }, { 0.30f, 0.0f }, { 0.45f, 0.5f }, { 0.70f, 0.45f }, { 1.00f, 0.0f } } } },
      { 2.5f, 11.0f, -8.0f } },   // the flame near the ground, the smoke above it
```

</details>

<a id="checkpoint-12"></a>

### Checkpoint 12: a flame under its own smoke

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Debug /p:Platform=x64 /t:SandboxGame
if ($LASTEXITCODE -ne 0) { throw 'The game build failed.' }
& ./Build/Artifacts/Debug/SandboxGame/SandboxGame.exe --demo Particles --particle-preset fire-to-smoke --sky sun --clouds 0
```

A small flame burns at the bottom, from white to deep red, and its smoke rises over it and
gets wider. Go round it. Where a puff passes in front of the flame it covers it, and where
it passes behind, the flame shines over it.

  ![The Fire to smoke preset: a small bright flame at the base, white-yellow turning orange and deep red, under a rising column of its own grey, billowy smoke that widens toward the top.](images/55-fire-to-smoke.png)

(The foot of the flame flickers a little even now. Those are new particles, which begin at
once with their full glow. It is not the order.)

### Exit check

Under [the hygiene that every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses):

- [ ] All eight presets run without a word from validation, with one sample and with
      `--msaa 4`: `fountain`, `disc`, `puff`, `firework`, `fire`, `cover-test`, `smoke` and
      `fire-to-smoke`.
- [ ] The last three come with **Sort back to front** ticked, from the command line and from
      the panel. The others leave the box as it was.
- [ ] Paused and sorted, each of the three stands perfectly still.
- [ ] **Check order** is content with each of them.
- [ ] While the smoke runs, change the size of the window, then go to **Life (compute)** and
      come back. Validation says nothing, and the smoke is as it was.
- [ ] The test says `30 checks.` and `PASS`.

<details>
<summary>What was measured</summary>

In Debug on an RTX 5090, at 1280 × 720, while the camera went round at 30 degrees a second.
A script looked for sudden small changes in the picture. The first number counts those that
were gone in the next frame, as when two puffs swap for a moment. The second counts those
that stayed, as when one puff passes another. The column "Floor, order-free" is the same
picture with every coverage turned into glow. Then no order can matter, and about as many
changes are left all the same. (Each number is from one run. In another one it is a few more
or fewer.)

| Preset | Sorted | Floor, order-free | Sort off | Paused, sorted |
| --- | --- | --- | --- | --- |
| Smoke | 0 / 1 | 0 / 0 | 497 / 1,652 | 0 px |
| Fire to smoke | 90 / 184 | 77 / 191 | 163 / 746 | 0 px |
| Cover test | 0 / 35 | 0 / 0 | 497 / 881 | 0 px |

So with the sort the smoke is as calm as it can be. The numbers of the fire come from the
foot of the flame. The 35 of the cover test are orange and blue puffs that really pass each
other.

</details>

---

## 7. What this effect does not do yet

- **Cards that face another way.** A spark wants to be a streak along its flight, a ring on
  the ground wants to lie flat. As soon as the cards are not parallel to the picture, the
  depth of their middles is no longer an exact key, and for some there is none. [Lab 5](ParticleExtensions.md#lab-5--face-another-way-or-order-by-age)
  takes them one by one.
- **Light from the sun.** The light in the pictures comes from the top of the card, wherever
  the sun stands.
- **Several emitters.** A camp fire is a flame and its embers. [Lab 2](ParticleExtensions.md#lab-2--several-emitters-share-one-bounded-pool) puts two into one
  pool. One sort would still order them all.
- **Small copies of the atlas.** It has no mip levels, so puffs that are very small on the
  screen may begin to glitter. (At 35 m, with puffs of 10 pixels, none was seen.) **Work it
  out:** each level is half as large as the one before, and so is the border of 4 texels.
  Down to which level can you go?

<details>
<summary>Check your answer</summary>

To level 3, where the border is half a texel wide. A read at the very edge of a picture then
falls on the middle of the cell's last texel, and takes nothing from the neighbor. At level
4 it would take a quarter from there.

</details>

- **Covering without an order.** There is a way to blend that does not need one, and is only
  nearly right. [Chapter 21, section 5](21-GPU-Particles.md#blending-additive-or-premultiplied-and-why-not-plain-alpha) names it. Nobody has built it here.

Read next: [57 — The Frame, Declared](57-The-Frame-Declared.md).

Back on the renderer route: [22 — Deferred Shading](22-Deferred-Shading.md).
