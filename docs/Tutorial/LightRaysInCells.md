# 60 — Light Rays and Fog, page 2: the air in cells

**Chapter 60's pages:** [1. Sections 1 to 5 — Beams](60-Light-Rays-And-Fog.md) · **2. Sections 6 to 10 — The air in cells** ·
[3. Sections 11 to 14 — What last frame found](LightRaysLastFrame.md).

Page 1 asks the sun 25 million times a frame, and neighbouring pixels ask about nearly the same air. This page cuts the
air in front of the camera into cells and asks once for each of them. A second pass adds the cells up from the camera
outward. After that a pixel needs no loop: the answer for its whole line of sight is one lookup in a 3D picture. You see
each step on the screen before the next one is typed: first the slices, then which cells are lit, then the sum, and only
then the beams.

**Read after:** [page 1](60-Light-Rays-And-Fog.md). [Page 3](LightRaysLastFrame.md) follows directly.

**Prerequisites:**

- [Page 1](60-Light-Rays-And-Fog.md), all its code, with the test at stage 3.
- [Chapter 20, sections 2](20-Compute-Fundamentals.md#2-the-compute-pipeline) to
  [5](20-Compute-Fundamentals.md#5-barriers-between-dispatches) and
  [7](20-Compute-Fundamentals.md#7-compute-to-graphics): a compute pipeline, workgroups, storage images, the barriers
  between passes, and what sync validation can see.
- Chapter 28, [section 7](CloudsShape.md#7-noise-that-tiles-in-three-dimensions): a 3D image, and what one costs.
- [Chapter 19, section 4](19-Instancing-And-Indirect.md#4-one-vertex-buffer-for-every-mesh): `memoryBarrier`.
- [Chapter 22, section 6](22-Deferred-Shading.md#6-the-lighting-pass): a compute pass that borrows set 0's buffers under
  their own numbers.
- [Chapter 24, section 9](24-Image-Based-Lighting.md#9-both-paths-dome-lights-and-the-cost): `GpuTimestamps`.
- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer): a barrier's
  three questions.

## Where this page's code goes

| File | What sections 6 to 10 do there |
| --- | --- |
| `Shaders/Include/FogMath.h` | Section 6: how the block is cut |
| **New:** `Shaders/Fog/FogLight.comp.glsl` | Section 7: does the sun reach this cell? Section 10: ask more than once |
| **New:** `Shaders/Fog/FogSum.comp.glsl` | Section 8: the sum, from the camera outward |
| **New:** `Source/PillowFort/VulkanGraphics/FogCells.h`, `FogCells.cpp` | Section 7: the class that owns the block and its passes. Sections 8 and 10 add to it |
| `Shaders/Include/Fog.glsl` | Section 7: a view of one slice. Section 9: read the block, then read it smoothly. Section 10: a repair |
| `Source/PillowFort/VulkanGraphics/Fog.h`, `Fog.cpp` | Section 7: binding 17 and what stands there without a block. Sections 9 and 10: rows of the panel |
| `Source/PillowFort/VulkanGraphics/SceneRenderer.h`, `SceneRenderer.cpp`, `DeferredShading.h`, `DeferredShading.cpp` | Section 7: the block's place in the shared sets. Section 9: its size. Section 10: the way to its times |
| `Source/PillowFort/Demos/UsdViewer/UsdViewerDemo.cpp` | Sections 7 and 10: one call, one line of numbers |

Sections 7 and 8 add files, so each runs `GenerateProjects.bat --tutorial-tests` again.

## 6. A block of air in cells

Which air matters? Only what the camera sees, out to where the fog ends. So the block has the shape of the view: as wide
and as high as the picture, and as deep as the fog. It is cut into 160 cells across, 90 down and 64 away from the
camera. At 1920 x 1080 a cell covers 12 x 12 pixels.

> **Jump:** until now a 3D picture was a box in the world, or in a cloud. This one is the camera's own view. Its left
> face is the left edge of the screen, its front face lies at your eyes, and when you turn your head it turns with you.
> Keep in mind that a cell is therefore not a fixed piece of the world. On page 3 that becomes the whole problem.

How thick should a slice be? Sixty metres in 64 equal slices makes each one about a metre thick. That is far too coarse
at your feet, where you see every centimetre, and finer than needed at the far end. So let every slice be thicker than
the one before it by the same factor, 120 over the whole block. Then slice *s* begins at

$$
d(s) = \text{reach} \cdot \frac{120^{\thinspace s/64} - 1}{120 - 1}
$$

At *s* = 0 that is 0, and at *s* = 64 it is the reach. A shader also needs the way back, from a distance to a slice.

<a id="ch60-slices"></a>

### Attempt CH60-slices: there and back

With a reach of 60 metres:

1. How thick is the first slice, and how thick the last?
2. Slice 32 is the middle one. At what distance does it begin? Guess before you compute.
3. Turn the formula round: you have a distance *d* and want *s*, with its fraction. Write it down.

**Acceptance:** two thicknesses, one distance, and a formula for *s*. Then type the listing below, compare your formula
with its `fogSliceAt`, and set the supplied test to stage 4: it checks that the two functions undo each other.

**Transfer:** a wall stands 5 metres away. How many of the 64 slices lie in front of it? How many would it be with equal
slices?

<details>
<summary>Hint 1: one slice further</summary>

120<sup>1/64</sup> = 1.078. Each slice is 7.8 % thicker than the one before.

</details>

<details>
<summary>Hint 2: the middle</summary>

120<sup>1/2</sup> is almost 11, not 60.

</details>

<details>
<summary>Hint 3: undoing a power</summary>

Multiply by 119, divide by the reach, add 1. What is left is 120 to the power *s* / 64, and a logarithm takes a power
apart.

</details>

<details>
<summary>Worked solution: there and back</summary>

1. The first: 60 × 0.078 / 119 = 0.039, four centimetres. The last: 60 × (120 - 111.35) / 119 = 4.4 metres.
2. 60 × (10.95 - 1) / 119 = 5.0 metres. Half of all slices lie in the first five metres.
3. *s* = 64 · log(1 + 119 · *d* / reach) / log(120). Any logarithm will do, as long as both are the same.

**Answer to the transfer.** Half of them, 32. With equal slices it would be 5.

</details>

**`FogMath.h`, under `fogShare`:**

```c
/* Section 6: the block of air in front of the camera, cut into cells. As wide and as high as the picture; each slice is thicker
   than the one before by the same factor, and FOG_THICKENING is that factor over the whole block. */
#define FOG_CELLS_X    160
#define FOG_CELLS_Y    90
#define FOG_SLICES     64
#define FOG_THICKENING 120.0f

/* Where a slice begins, in metres in front of the camera: slice 0 at the camera, slice FOG_SLICES at the reach. */
PF_FOG_FUNCTION float fogSliceDistance(float slice, float reach)
{
    return reach * (exp(slice / float(FOG_SLICES) * log(FOG_THICKENING)) - 1.0f) / (FOG_THICKENING - 1.0f);
}

/* And back: which slice a distance lies in, with the fraction of the way through it. */
PF_FOG_FUNCTION float fogSliceAt(float viewDepth, float reach)
{
    return float(FOG_SLICES) * log(1.0f + viewDepth / reach * (FOG_THICKENING - 1.0f)) / log(FOG_THICKENING);
}
```

**Look at the slices before anything uses them.** Type this as the first line of `applyFog` in `Fog.glsl`. You will take
it out again:

```glsl
    if (mod(floor(fogSliceAt(-(frame.view * vec4(worldPosition, 1.0)).z, fog.reach)), 2.0) == 0.0) { color *= 0.6; }   // section 6 only
```

Predict first: do the stripes on the roof get narrower toward the far end? And would they with 64 equal slices?

Build, start the hall, and leave the fog off. Every other slice is darker. Follow the stripes along the roof and the
floor to the far end, and drag **Ends after (m)**.

![The hall with every other slice of the block darkened: stripes across the floor, up the walls and over the roof, getting narrower toward the far end.](images/60-slices.jpg)

They get narrower, as everything does with distance, but slowly: on the roof from 29 pixels to 12 in this picture. Equal
slices would go from 35 to 5. The first slice is four centimetres thick and the one at the far wall two metres. Past the
first few metres each slice is about 8 % as thick as it is far away, and each cell 1.3 % as wide, so a cell keeps its
shape: about six times as deep as it is wide, near and far. That is what the growing is for. Now take the line out.

## 7. Is this cell lit?

One compute pass goes through the cells. For each it takes the middle, works out where in the world that is, and asks
page 1's question, `fogSunlit`. The answer is one number, and it goes into a 3D picture.

**What the picture is made of.** `RGBA16F`, four half floats a cell. One number would do here, but section 8 needs four,
and this is the smallest float format that every device can both store to in a shader and filter when it reads. The
block takes 7 MB, and section 8 adds one more of the same kind.

**Its layout never changes.** It is moved to `GENERAL` once, when it is made. Compute may write there and every shader
may read there, so from then on a barrier is about memory alone, as with Chapter 20's storage images.

**Where the cells sit in the world.** `fogRay`, from section 4, turns a point of the screen into the step that takes you
one metre further away. The way back is `fogScreen`: it turns a point of the world into a place on the screen and a
distance. In `Fog.glsl`, under `fogRay`:

```glsl
// Section 7. And back: where on the screen a point lies (xy, 0 to 1), and how many metres in front of the camera (z).
vec3 fogScreen(vec3 worldPosition)
{
    vec3 view = (frame.view * vec4(worldPosition, 1.0)).xyz;
    vec2 ndc  = vec2(frame.projection[0][0] * view.x, frame.projection[1][1] * view.y) / -view.z;
    return vec3(ndc * 0.5 + 0.5, -view.z);
}
```

The block itself is read at binding 17. Under the include of `FogBlock.glsl`, after a blank line:

```glsl
layout(set = 0, binding = 17) uniform sampler3D fogCells;   // section 7: the block of cells
```

**A view of one slice.** A picture you cannot see is hard to trust, so the panel gets a slider that shows one slice of
the block over the whole screen, and nothing of the scene. It goes to the top of `fogTo`. Replace the function's first
two lines, its name and its brace, with this and a blank line:

```glsl
vec4 fogTo(vec3 worldPosition, vec2 pixel)
{
    if ((fog.flags & FOG_SHOW_SLICE) != 0u)   // section 7's view: one slice of the block, and nothing of the scene
    {
        float layer = (fog.slice + 0.5) / float(textureSize(fogCells, 0).z);
        return vec4(textureLod(fogCells, vec3(fogScreen(worldPosition).xy, layer), 0.0).rgb, 0.0);
    }
```

The share it returns is 0: nothing of what is behind gets through. That is why you see the slice alone, and why the
sky's place shows it too.

**This is `Shaders/Fog/FogLight.comp.glsl`:**

```glsl
// Shaders/Fog/FogLight.comp.glsl - Chapter 60 section 7: does the sun reach this cell? One number for each cell of the block.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"   // binding 0, as in set 0
#include "Lights.glsl"       // binding 1
#include "Shadows.glsl"      // bindings 3 and 4
#include "Fog.glsl"          // binding 16

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout(set = 0, binding = 18, rgba16f) uniform writeonly image3D litCells;

void main()
{
    ivec3 cell = ivec3(gl_GlobalInvocationID);
    ivec3 size = imageSize(litCells);
    if (any(greaterThanEqual(cell, size))) { return; }   // the dispatch rounds up

    vec3  place     = vec3(0.5);                         // where inside the cell to ask: its middle
    float viewDepth = fogSliceDistance(float(cell.z) + place.z, fog.reach);
    vec3  ray       = fogRay((vec2(cell.xy) + place.xy) / vec2(size.xy));
    float lit       = fogSunlit(frame.cameraPosition.xyz + ray * viewDepth, viewDepth);

    imageStore(litCells, cell, vec4(lit));
}
```

**What stands at binding 17 in a demo without a block?** `Mesh.frag.glsl` reads that binding now, so every set 0 must
hold a valid image there, fog or not. `Fog` makes one of a single cell, "no light, everything gets through". The
function that makes it also makes the big ones. In `Fog.h`, above the comment that starts `// SceneRenderer owns one`:

```cpp
// Section 7. A 3D image of half-float cells that compute writes and any shader reads. Its one move, from UNDEFINED to GENERAL,
// happens here; GENERAL serves both uses, so every later barrier is about memory alone. A null view, logged, if a step fails.
AllocatedImage createFogVolume(VulkanContext& context, VkExtent3D cells);
```

under `On`:

```cpp
    // Section 7: the block of cells the scene reads at binding 17. Without one, a neutral image of a single cell stands there.
    // The caller writes the sets again, with the device idle.
    void SetCells(VkImageView block) { m_cells = block; }
    bool UsesCells() const { return m_on && m_usesCells; }
    VkDescriptorBufferInfo BufferInfo(uint32_t frameIndex) const
    {
        return { .buffer = m_buffers[frameIndex].buffer, .offset = 0, .range = sizeof(shared::FogData) };
    }
```

and under `m_backgroundPipeline`:

```cpp
    bool             m_usesCells          = false;            // section 7
    AllocatedImage   m_neutral;                               // one cell, for the demos without a block
    VkImageView      m_cells              = VK_NULL_HANDLE;   // borrowed from FogCells; null: the neutral one
    VkSampler        m_sampler            = VK_NULL_HANDLE;   // linear between cells, clamped at the block's sides
```

In `Fog.cpp`, two includes. Under the one of `DemoPanel.h`:

```cpp
#include "PillowFort/ErrorReporting/Log.h"
```

and under the one of `GraphicsPipeline.h`:

```cpp
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"
```

Above `Fog::Initialize`:

```cpp
AllocatedImage createFogVolume(VulkanContext& context, VkExtent3D cells)
{
    AllocatedImage volume;
    const VkImageCreateInfo imageInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType     = VK_IMAGE_TYPE_3D,
        .format        = VK_FORMAT_R16G16B16A16_SFLOAT,   // the smallest float format every device can store to and filter
        .extent        = cells,
        .mipLevels     = 1,
        .arrayLayers   = 1,
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocationInfo{ .usage = VMA_MEMORY_USAGE_AUTO };
    if (vmaCreateImage(context.allocator, &imageInfo, &allocationInfo, &volume.image, &volume.allocation, nullptr) != VK_SUCCESS)
    {
        Log::error("vmaCreateImage failed for a fog volume.");
        return {};
    }
    const VkImageViewCreateInfo viewInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = volume.image,
        .viewType         = VK_IMAGE_VIEW_TYPE_3D,
        .format           = imageInfo.format,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
    };
    // Cleared to "no light, everything gets through", so nobody ever reads what the memory held before.
    const InitializationResult cleared = immediateSubmit(context, [&](VkCommandBuffer commandBuffer) {
        transitionImage(commandBuffer, volume.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        const VkClearColorValue clear{ { 0.0f, 0.0f, 0.0f, 1.0f } };
        vkCmdClearColorImage(commandBuffer, volume.image, VK_IMAGE_LAYOUT_GENERAL, &clear, 1, &viewInfo.subresourceRange);
        memoryBarrier(commandBuffer, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                      VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    });
    VkImageView view = VK_NULL_HANDLE;
    if (!cleared || vkCreateImageView(context.device, &viewInfo, nullptr, &view) != VK_SUCCESS)
    {
        Log::error("Clearing or viewing a fog volume failed.");
        destroyImage(context, volume);
        return {};
    }
    volume.view = view;   // only now: a call that fails may leave anything in its result
    return volume;
}
```

in `Initialize`, above the comment that starts `// No fog, in both slots`, with a blank line after it:

```cpp
    m_neutral = createFogVolume(m_context, { 1, 1, 1 });
    const VkSamplerCreateInfo samplerInfo{
        .sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter    = VK_FILTER_LINEAR,
        .minFilter    = VK_FILTER_LINEAR,
        .mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
    };
    VkSampler sampler = VK_NULL_HANDLE;
    if (m_neutral.view == VK_NULL_HANDLE || vkCreateSampler(m_context.device, &samplerInfo, nullptr, &sampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("Creating the fog's neutral cell or its sampler failed.");
    }
    m_sampler = sampler;
```

in `Write`, under the line that sets `m_on`:

```cpp
    m_usesCells = settings.showSlice;
```

in `WriteSet`, replace the line that declares `bufferInfo` with:

```cpp
    const VkDescriptorBufferInfo bufferInfo = BufferInfo(frameIndex);
    const VkDescriptorImageInfo  cellsInfo{ m_sampler, m_cells != VK_NULL_HANDLE ? m_cells : m_neutral.view, VK_IMAGE_LAYOUT_GENERAL };
```

and give `writes` a second entry:

```cpp
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = set, .dstBinding = 17, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &cellsInfo },
```

in `Shutdown`, under `m_on                 = false;`:

```cpp
    vkDestroySampler(m_context.device, m_sampler, nullptr);
    destroyImage(m_context, m_neutral);
    m_sampler   = VK_NULL_HANDLE;
    m_cells     = VK_NULL_HANDLE;
    m_usesCells = false;
```

and in the panel, under the slider "Ends after (m)":

```cpp
    ImGui::Checkbox("Show one slice", &settings.showSlice);
    pf::debug_panels::sliderFloat("Slice", &settings.slice, 0.0f, float(FOG_SLICES), "%.1f", ImGuiSliderFlags_AlwaysClamp);
```

**This is class `FogCells`.** It owns the block and, for now, one pipeline. It borrows the camera, the lights and the
shadow map under set 0's own numbers, so that the includes work in it unchanged, as they do in Chapter 22's lighting
pass.

```cpp
///========================================================
/// @author Gary Yang
/// @brief  A block of air in front of the camera, lit in compute once a frame (Chapter 60)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/FogCells.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/DeferredShading.h"   // LightingInputs
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>
#include <span>

namespace pf::vulkan_graphics {

class Fog;

// SceneRenderer owns one and creates it in EnableFog, so a demo without fog pays nothing for it.
class FogCells
{
public:
    FogCells() = default;
    FogCells(const FogCells&) = delete;
    FogCells& operator=(const FogCells&) = delete;

    // `inputs` and the shadow map are set 0's own, borrowed as Chapter 22's lighting pass borrows them.
    InitializationResult Initialize(const VulkanContext& context, VkPipelineCache pipelineCache, VkExtent3D cells,
                                    std::span<const LightingInputs, FRAMES_IN_FLIGHT> inputs,
                                    const VkDescriptorImageInfo& shadowMap, const Fog& fog);
    void Shutdown();   // device idle; safe after a partial Initialize
    bool IsReady() const { return m_lightPipeline != VK_NULL_HANDLE; }

    // In Record, after the shadows and before anything that reads the block, outside any rendering scope.
    void Record(VkCommandBuffer commandBuffer, uint32_t frameIndex);

    // What the scene's shaders read at binding 17.
    VkImageView Block() const { return m_lit.view; }

private:
    VulkanContext m_context;     // copies of borrowed handles
    VkExtent3D    m_cells{};     // across, down, and away from the camera

    AllocatedImage m_lit;        // section 7: how much of the sun reaches each cell

    VkDescriptorSetLayout                         m_setLayout     = VK_NULL_HANDLE;
    VkDescriptorPool                              m_pool          = VK_NULL_HANDLE;   // frees the sets with it
    std::array<VkDescriptorSet, FRAMES_IN_FLIGHT> m_sets{};
    VkPipelineLayout                              m_layout        = VK_NULL_HANDLE;
    VkPipeline                                    m_lightPipeline = VK_NULL_HANDLE;   // section 7
};

} // namespace pf::vulkan_graphics
```

**`FogCells.cpp`,** without its `Record`, which you write next. The first part:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  A block of air in front of the camera, lit in compute once a frame (Chapter 60)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/FogCells.cpp
#include "PillowFort/VulkanGraphics/FogCells.h"

#include "PillowFort/VulkanGraphics/Fog.h"
#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"   // createComputePipeline
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

namespace pf::vulkan_graphics {

InitializationResult FogCells::Initialize(const VulkanContext& context, VkPipelineCache pipelineCache, VkExtent3D cells,
                                          std::span<const LightingInputs, FRAMES_IN_FLIGHT> inputs,
                                          const VkDescriptorImageInfo& shadowMap, const Fog& fog)
{
    m_context = context;
    m_cells   = cells;

    m_lit = createFogVolume(m_context, m_cells);
    if (m_lit.view == VK_NULL_HANDLE) { return InitializationResult::failure("Creating the fog's cells failed."); }

    // Set 0's numbers for set 0's things, so that Chapters 10, 16 and 17's includes work here unchanged, as in Chapter 22's
    // lighting pass. The block's own images come after the numbers the two of them use.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding = 0,  .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         .descriptorCount = 1, .stageFlags = compute },
        { .binding = 1,  .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,         .descriptorCount = 1, .stageFlags = compute },
        { .binding = 3,  .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         .descriptorCount = 1, .stageFlags = compute },
        { .binding = 4,  .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1, .stageFlags = compute },
        { .binding = 16, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         .descriptorCount = 1, .stageFlags = compute },
        { .binding = 18, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,          .descriptorCount = 1, .stageFlags = compute },
    };
    if (!createDescriptorSets(m_context, bindings, m_setLayout, m_pool, m_sets))   // Chapter 20 section 4
    {
        return InitializationResult::failure("Creating the fog cells' sets failed.");
    }
    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        const VkDescriptorBufferInfo fogInfo = fog.BufferInfo(i);
        const VkDescriptorImageInfo  litInfo{ .imageView = m_lit.view, .imageLayout = VK_IMAGE_LAYOUT_GENERAL };
        const VkWriteDescriptorSet writes[] = {
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_sets[i], .dstBinding = 0, .descriptorCount = 1,
              .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .pBufferInfo = &inputs[i].frame },
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_sets[i], .dstBinding = 1, .descriptorCount = 1,
              .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &inputs[i].lights },
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_sets[i], .dstBinding = 3, .descriptorCount = 1,
              .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .pBufferInfo = &inputs[i].shadows },
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_sets[i], .dstBinding = 4, .descriptorCount = 1,
              .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &shadowMap },
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_sets[i], .dstBinding = 16, .descriptorCount = 1,
              .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .pBufferInfo = &fogInfo },
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_sets[i], .dstBinding = 18, .descriptorCount = 1,
              .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &litInfo },
        };
        vkUpdateDescriptorSets(m_context.device, static_cast<uint32_t>(std::size(writes)), writes, 0, nullptr);
    }

    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1,
        .pSetLayouts    = &m_setLayout,
    };
    VkPipelineLayout layout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.device, &layoutInfo, nullptr, &layout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the fog's cells.");
    }
    m_layout        = layout;
    m_lightPipeline = createComputePipeline(m_context.device, pipelineCache, "Fog/FogLight.comp.spv", m_layout);
    if (m_lightPipeline == VK_NULL_HANDLE) { return InitializationResult::failure("Creating the fog's light pipeline failed."); }
    return InitializationResult::success();
}
```

and, after a blank line, the end of the file:

```cpp
void FogCells::Shutdown()
{
    if (m_context.device == VK_NULL_HANDLE) { return; }
    vkDestroyPipeline(m_context.device, m_lightPipeline, nullptr);
    vkDestroyPipelineLayout(m_context.device, m_layout, nullptr);
    vkDestroyDescriptorPool(m_context.device, m_pool, nullptr);
    vkDestroyDescriptorSetLayout(m_context.device, m_setLayout, nullptr);
    destroyImage(m_context, m_lit);
    m_lightPipeline = VK_NULL_HANDLE;
    m_layout        = VK_NULL_HANDLE;
    m_pool          = VK_NULL_HANDLE;
    m_setLayout     = VK_NULL_HANDLE;
    m_context       = {};
}

} // namespace pf::vulkan_graphics
```

The compute shader includes `Fog.glsl` as well, and so declares binding 17, which this set does not have. That is
allowed: Vulkan asks only for what a shader can read, and this one never calls a function that reads the block.

<a id="ch60-around"></a>

### Attempt CH60-around: the barriers around one dispatch

`Record` binds the set and the pipeline and dispatches: 8 x 8 cells a workgroup, 64 slices deep, so 20 x 12 x 64 groups.
One barrier goes in front of the dispatch and one behind it.

Write both down before you open the solution. For each, answer Chapter 4's questions: what happened before, what comes
after, and what has to be finished or flushed in between? There is no layout to change, so `memoryBarrier` from Chapter
19 is enough.

**Acceptance:** two calls to `memoryBarrier`, each with four arguments after the command buffer that you can defend.
Then compare them with the listing and type it.

**Transfer:** the block is one image, not one for each frame in flight, although two frames may be under way at once.
Why is that safe here, when the uniform buffer needs one for each?

<details>
<summary>Hint 1: who read it last?</summary>

This frame's dispatch writes into the image that last frame's surfaces were still reading.

</details>

<details>
<summary>Hint 2: who reads it next?</summary>

On the forward route a fragment shader. On the deferred route a compute shader. One barrier can name both.

</details>

<details>
<summary>Hint 3: a read leaves nothing behind</summary>

In front, the only thing to wait for is reading, and a read has nothing to flush. Behind, there is a write, and it must
be made visible to a sampled read.

</details>

<details>
<summary>Worked solution: <code>Record</code></summary>

Between the two halves of `FogCells.cpp`, above `Shutdown`:

```cpp
void FogCells::Record(VkCommandBuffer commandBuffer, uint32_t frameIndex)
{
    // Last frame's shaders may still be reading the block: they finish before anything writes it again.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_layout, 0, 1, &m_sets[frameIndex], 0, nullptr);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_lightPipeline);
    vkCmdDispatch(commandBuffer, (m_cells.width + 7) / 8, (m_cells.height + 7) / 8, m_cells.depth);   // section 7

    // The scene reads the block next: the surfaces in a fragment shader, Chapter 22's lighting in a compute shader.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
}
```

The first one names stages and no access in its first half: it only has to wait, because a read leaves nothing to flush.

**Answer to the transfer.** The CPU writes the uniform buffer, and it does so while the GPU may still be reading the
last one. The block is written by the GPU itself, in the order of the queue, and the first barrier makes this frame's
write wait for last frame's reads. One is enough.

</details>

**`SceneRenderer` owns the cells.** In `SceneRenderer.h`, under the include of `Fog.h`:

```cpp
#include "PillowFort/VulkanGraphics/FogCells.h"
```

under `EnableFog`:

```cpp
    // Section 7. After RecordShadows, outside any rendering scope: lights the block of cells, if the fog uses it.
    void RecordFogCells(VkCommandBuffer commandBuffer, uint32_t frameIndex);
```

above `CreateGBufferPipelines`:

```cpp
    InitializationResult CreateFogCells(VkExtent3D cells);   // Chapter 60 section 7: device idle
```

and under the member `m_fog`:

```cpp
    FogCells   m_fogCells;  // Chapter 60 section 7: only after EnableFog
```

In `SceneRenderer.cpp`, the layout gains the binding. In `CreateFrameResources`, replace binding 16's entry with the
two:

```cpp
        { .binding = 16, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .descriptorCount = 1,
          .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT },
        { .binding = 17, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1,   // its cells (section 7)
          .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT },
```

and in the pool's sizes, as the last entry:

```cpp
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, FRAMES_IN_FLIGHT },       // Chapter 60: binding 17
```

`EnableFog` now also makes the block. Replace its body's one line, and its closing brace, with:

```cpp
    if (auto result = m_fog.CreateBackground(m_pipelineCache, m_formats, m_frameSetLayout); !result) { return result; }
    return CreateFogCells({ FOG_CELLS_X, FOG_CELLS_Y, FOG_SLICES });
}

// Section 7. The block borrows set 0's own buffers and shadow map, as EnableDeferred's inputs do; then every set that has
// binding 17 is pointed at it.
InitializationResult SceneRenderer::CreateFogCells(VkExtent3D cells)
{
    std::array<LightingInputs, FRAMES_IN_FLIGHT> inputs{};
    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        inputs[i] = LightingInputs{
            .frame   = { .buffer = m_frameBuffers[i].buffer, .offset = 0, .range = sizeof(shared::FrameData) },
            .lights  = { .buffer = m_lightBuffers[i].buffer, .offset = 0, .range = VK_WHOLE_SIZE },
            .shadows = m_shadows.DataBufferInfo(i),
        };
    }
    m_fogCells.Shutdown();
    if (auto result = m_fogCells.Initialize(m_context, m_pipelineCache, cells, inputs, m_shadows.MapImageInfo(), m_fog); !result)
    {
        return result;
    }
    m_fog.SetCells(m_fogCells.Block());
    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i) { m_fog.WriteSet(m_frameSets[i], i); }
    if (DeferredAvailable()) { m_deferred.SetFog(m_fog); }
    return InitializationResult::success();
}

void SceneRenderer::RecordFogCells(VkCommandBuffer commandBuffer, uint32_t frameIndex)
{
    if (m_fogCells.IsReady() && m_fog.UsesCells()) { m_fogCells.Record(commandBuffer, frameIndex); }
}
```

In `Shutdown`, above `m_fog.Shutdown();`:

```cpp
    m_fogCells.Shutdown();
```

**The lighting pass** reads it too. In `DeferredShading.h` the line of `SetFog` becomes:

```cpp
    void SetFog(const Fog& fog);                         // Chapter 60: bindings 16 and 17 of both frames' lighting sets
```

and in `DeferredShading.cpp`, under binding 16's line:

```cpp
        { .binding = 17, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1, .stageFlags = compute },
```

**The viewer,** in `Record`, under the call to `RecordShadows`, because the cells ask the shadow map:

```cpp
    m_sceneRenderer.RecordFogCells(commandBuffer, frame.frameIndex);   // Chapter 60 section 7
```

Generate, build, start the hall, tick **Fog on** and **Show one slice**, and drag **Slice** from 0 to 63. White is lit.
You are looking at a cut through the air: near the camera nothing, then the sunlight from the first window, and further
out one window after another.

![Two cuts through the air, white where the sun is. Four metres away: the light of the first window, cut up by its bars. Thirteen metres away: the light of a later window, the hall in black, and the sunshine outside its walls.](images/60-slice-lit.jpg)

## 8. Add it up, front to back

The block knows which air is lit. A pixel wants to know something else: all the light between the eye and its surface.
That is page 1's loop, but it need not run for every pixel. All pixels that look through the same column of cells walk
the same way, only not equally far. So walk each column once, from the camera outward, and at every slice store what has
come together so far: the light in red, green and blue, and the share that still gets through in alpha.

> **Jump:** a running sum answers for every distance at once. Entry 20 is the light of the first 20 slices, entry 40
> that of the first 40, and both were found in one walk. Keep in mind that an entry no longer describes the air at one
> place. It describes everything in front of it.

<a id="ch60-column"></a>

### Attempt CH60-column: who does the walking?

Section 7's pass gives every cell to an invocation of its own, all of them at once. Before you read the shader: can this
pass do the same? Say what slice 40 needs before it can be worked out. Then choose:

- (a) one invocation for each cell, 64 dispatches, one a slice, with a barrier after each;
- (b) one invocation for each column, which walks its 64 slices alone.

How many barriers does each take? How many times does each read back from memory what it wrote a moment ago?

**Acceptance:** your choice, with the number of barriers for both.

**Transfer:** with 64 slices the sum has 65 entries. What is the first one, and what would go wrong without it for a
wall right at your nose?

<details>
<summary>Hint 1: what slice 40 needs</summary>

The sum up to slice 39, which needs the sum up to 38.

</details>

<details>
<summary>Hint 2: where the last value lives</summary>

An invocation that goes from one slice to the next still has the sum in a variable.

</details>

<details>
<summary>Hint 3: how much is parallel?</summary>

160 x 90 columns know nothing of each other. That is 14,400 invocations, plenty for a GPU.

</details>

<details>
<summary>Worked solution: one invocation a column</summary>

(b). With (a) every slice waits for the one before it: 63 barriers inside the pass, and each slice reads from memory
what the last one wrote. With (b) the running sum stays in two variables, nothing is read back, and the pass needs no
barrier inside it. The columns run side by side.

**Answer to the transfer.** The first entry is the sum in front of the first slice: no light, everything gets through.
Without it the nearest thing you could look up would already have a slice of fog in front of it, however close the wall.

</details>

**This is `Shaders/Fog/FogSum.comp.glsl`.** One step is page 1's step, with the lit share taken from the block:

```glsl
// Shaders/Fog/FogSum.comp.glsl - Chapter 60 section 8: walks each column of cells away from the camera and stores, at every
// slice, all the light the fog has sent so far (rgb) and the share it lets through (a). One invocation takes a whole column.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"   // binding 0, as in set 0
#include "Lights.glsl"       // binding 1
#include "Shadows.glsl"      // bindings 3 and 4
#include "Fog.glsl"          // binding 16

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout(set = 0, binding = 18, rgba16f) uniform readonly  image3D litCells;
layout(set = 0, binding = 19, rgba16f) uniform writeonly image3D sumCells;   // one layer more: the sum before the first slice

void main()
{
    ivec2 column = ivec2(gl_GlobalInvocationID.xy);
    ivec3 size   = imageSize(litCells);
    if (any(greaterThanEqual(column, size.xy))) { return; }

    vec3  ray    = fogRay((vec2(column) + 0.5) / vec2(size.xy));
    float slant  = length(ray);   // metres of air for each metre further away
    vec3  toSun;
    vec3  sun    = fogSun(toSun) * fogPhase(dot(ray / slant, toSun), fog.lean);

    vec3  light  = vec3(0.0);
    float left   = 1.0;
    float near   = 0.0;
    imageStore(sumCells, ivec3(column, 0), vec4(light, left));
    for (int slice = 0; slice < size.z; ++slice)
    {
        float far  = fogSliceDistance(float(slice + 1), fog.reach);
        float keep = fogTransmittance(fog.density, (far - near) * slant);
        float lit  = imageLoad(litCells, ivec3(column, slice)).r;
        light += left * (1.0 - keep) * (sun * lit + lightHeader.ambient.rgb);   // section 3's step, once for the whole cell
        left  *= keep;
        near   = far;
        imageStore(sumCells, ivec3(column, slice + 1), vec4(min(light, vec3(65504.0)), left));   // the most a half float holds
    }
}
```

**`FogCells.h`.** The scene reads the sum from now on, so the line of `Block` becomes:

```cpp
    VkImageView Block() const { return m_sum.view; }
```

under `m_lit`:

```cpp
    AllocatedImage m_sum;        // section 8: the light and the transmittance from the camera to each slice
```

and under the member `m_lightPipeline`:

```cpp
    VkPipeline                                    m_sumPipeline   = VK_NULL_HANDLE;   // section 8
```

**`FogCells.cpp`.** In `Initialize`, replace the line that checks `m_lit.view` with:

```cpp
    m_sum = createFogVolume(m_context, { m_cells.width, m_cells.height, m_cells.depth + 1 });
    if (m_lit.view == VK_NULL_HANDLE || m_sum.view == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the fog's cells failed.");
    }
```

a binding under binding 18's:

```cpp
        { .binding = 19, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,          .descriptorCount = 1, .stageFlags = compute },
```

an image under `litInfo`:

```cpp
        const VkDescriptorImageInfo  sumInfo{ .imageView = m_sum.view, .imageLayout = VK_IMAGE_LAYOUT_GENERAL };
```

and a write under `litInfo`'s:

```cpp
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_sets[i], .dstBinding = 19, .descriptorCount = 1,
              .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &sumInfo },
```

Replace the line that checks `m_lightPipeline` with:

```cpp
    m_sumPipeline   = createComputePipeline(m_context.device, pipelineCache, "Fog/FogSum.comp.spv", m_layout);
    if (m_lightPipeline == VK_NULL_HANDLE || m_sumPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the fog's compute pipelines failed.");
    }
```

In `Record`, under the dispatch, after a blank line:

```cpp
    computeToComputeBarrier(commandBuffer);   // every cell must be lit before a column adds it up
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_sumPipeline);
    vkCmdDispatch(commandBuffer, (m_cells.width + 7) / 8, (m_cells.height + 7) / 8, 1);   // section 8: one invocation a column
```

The barrier in the middle is Chapter 20's, between two dispatches. In `Shutdown`, above the line that destroys
`m_lightPipeline`:

```cpp
    vkDestroyPipeline(m_context.device, m_sumPipeline, nullptr);
```

and under `m_lightPipeline = VK_NULL_HANDLE;`:

```cpp
    destroyImage(m_context, m_sum);
    m_sumPipeline   = VK_NULL_HANDLE;
```

Generate, build, and move **Slice** again. The same slider, another picture: the beams fill in from near to far, and at
the last slice you have the light of the whole hall without the hall.

![The same slider, now showing the sum. Up to four metres away only the first beam stands in the dark. Up to 28 metres away the whole hall's light has come together, and the daylight around it.](images/60-slice-sum.jpg)

## 9. One read per pixel

Everything is ready. A pixel knows where on the screen it is and how far away its surface lies. That is a place in the
block, and the sum stored there is what `fogTo` has been working out with its loop.

**`Fog.glsl`, above `fogTo` and its comment:**

```glsl
// Section 9. The block already holds the sum at every slice, so one filtered read answers for the whole way to a point.
vec4 fogFromCells(vec3 screen)
{
    float layers = float(textureSize(fogCells, 0).z);   // one more than there are slices
    float layer  = min(fogSliceAt(screen.z, fog.reach), layers - 1.0);
    return textureLod(fogCells, vec3(screen.xy, (layer + 0.5) / layers), 0.0);
}
```

The half is there because an entry sits in the middle of its layer. Entry 0, "nothing yet", is at half a layer, so
distance 0 must land there. Between two entries the filter mixes them, and between two columns as well.

In `fogTo`, under the block that shows a slice, one more way out. Replace that block's last two lines, its `return` and
its brace, with:

```glsl
        return vec4(textureLod(fogCells, vec3(fogScreen(worldPosition).xy, layer), 0.0).rgb, 0.0);
    }
    if ((fog.flags & FOG_CELLS) != 0u) { return fogFromCells(fogScreen(worldPosition)); }   // section 9
```

**`Fog.cpp`.** In `Write`, replace the line that sets `m_usesCells`:

```cpp
    m_usesCells = settings.cells || settings.showSlice;
```

and in the panel, above "Show one slice":

```cpp
    ImGui::Checkbox("Read the cells", &settings.cells);
```

Build, turn the slice view off, and flip **Read the cells** on and off. The beams are the same ones, softer, without
strips, and the noise is not needed any more. Watch **Total** in the Rendering panel's table while you do it. (The two
passes count under "Shadows" there, because they are recorded before that row's second timestamp.)

![The hall read from the cells, one question each. The beams are whole and without plates, but their edges climb in steps and the light inside them is blotchy.](images/60-cells.jpg)

<a id="ch60-three-barriers"></a>

### Attempt CH60-three-barriers: take them out, one at a time

Three barriers hold this together: before the light, between light and sum, behind the sum. Chapter 20, section 5 has a
table of what sync validation can see.

Predict for each of the three: if you comment it out, does the layer report it? Under which name? Do you expect to see
it in the picture? Then try all three, one after the other, with the layer on.

**Acceptance:** three predictions and three results, and all three barriers back in place at the end.

**Transfer:** the picture may look perfect with a barrier missing. Give two reasons why that is no proof.

<details>
<summary>Hint 1: read or write?</summary>

Name the last access and the next one for each barrier. The hazard is named after those two.

</details>

<details>
<summary>Hint 2: where the other side is</summary>

For the first barrier the other side is in the frame before. The layer follows a queue from one submit to the next.

</details>

<details>
<summary>Hint 3: the last one leaves the pass</summary>

Behind the sum come a fragment shader or a compute shader that samples the block.

</details>

<details>
<summary>Worked solution: what the layer said</summary>

| Left out | The layer says |
| --- | --- |
| the one before the light | nothing |
| the one between light and sum | `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDispatch`: the second pass reads the lit cells that the first one wrote |
| the one behind the sum | `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDrawIndexedIndirect`, for the surfaces, and at `vkCmdDraw`, for the background; on the deferred route at `vkCmdDispatch`, for the lighting pass |

The first is not a blind spot, and the layer is right. A write after a read only has to wait, and in this program
something else already makes it wait: the shadow maps and the clouds stand before the block in the frame, and their own
barriers hold this frame's compute back until last frame's fragment shaders are done. Take them away: turn the sky and
the shadows off, and leave the same barrier out again. Now it is a `SYNC-HAZARD-WRITE-AFTER-READ` at `vkQueueSubmit2`,
in every frame. So without its own barrier the block is safe only as long as others stand in front of it, and the next
change to the frame can end that. The barrier stays.

In the picture you will most likely see nothing at all.

**Answer to the transfer.** The GPU may happen to run the passes in order today, and another GPU, another driver or
another window size may not. And a cell that is a frame old looks almost like a new one while nothing moves.

</details>

### Smooth edges, and smaller cells

Look closely at the edge of a beam, where it crosses the dark wall. It goes in steps, 12 pixels wide, like a staircase
that has been blurred.

The filter is the reason. Between two cells it draws a straight line from one value to the next. The value has no jump,
but its slope does, at the middle of every cell, and the eye is very good at finding places where a slope breaks.

> **Jump:** a filter so far meant the straight line between two neighbours that the hardware draws for free. A curve
> drawn from four neighbours has no kinks. Keep in mind that such a curve does not pass through the values themselves;
> it runs smoothly between them, so it is also a small blur.

Across and down, four neighbours each way are 16 reads. But the hardware mixes two of them in one read if you ask at the
right place between them. So four reads stand for 16. Which place is right follows from the two weights: if one cell
counts twice as much as the next, ask at a third of the way.

The weights are those of a cubic B-spline, a curve whose slope and bend never jump. On a cell's middle (*f* = 0) they
are 1/6, 4/6, 1/6 and 0; halfway to the next (*f* = 1/2) 1/48, 23/48, 23/48 and 1/48. Each row adds up to 1, and no cell
ever counts alone: that is the blur.

**`Fog.glsl`, in `fogFromCells`.** Replace everything from the line that sets `layer` to the closing brace with:

```glsl
    float layer  = min(fogSliceAt(screen.z, fog.reach), layers - 1.0);
    float depth  = (layer + 0.5) / layers;
    if ((fog.flags & FOG_SMOOTH) == 0u) { return textureLod(fogCells, vec3(screen.xy, depth), 0.0); }

    // A cubic curve through four cells across and four down. The filter already mixes two neighbours in one read, so a read
    // placed between two cells at the right spot counts for both: four reads stand for sixteen.
    vec2 cells  = vec2(textureSize(fogCells, 0).xy);
    vec2 place  = screen.xy * cells - 0.5;
    vec2 first  = floor(place);
    vec2 f      = place - first;
    vec2 g      = 1.0 - f;
    vec2 w0     = g * g * g / 6.0;                                  // the four weights of a cubic B-spline; they add up to 1
    vec2 w1     = (4.0 - 6.0 * f * f + 3.0 * f * f * f) / 6.0;
    vec2 w3     = f * f * f / 6.0;
    vec2 w2     = 1.0 - w0 - w1 - w3;
    vec2 before = (first - 0.5 + w1 / (w0 + w1)) / cells;           // between cells 0 and 1
    vec2 after  = (first + 1.5 + w3 / (w2 + w3)) / cells;           // between cells 2 and 3
    vec2 share  = w2 + w3;
    vec4 upper  = mix(textureLod(fogCells, vec3(before.x, before.y, depth), 0.0),
                      textureLod(fogCells, vec3(after.x,  before.y, depth), 0.0), share.x);
    vec4 lower  = mix(textureLod(fogCells, vec3(before.x, after.y,  depth), 0.0),
                      textureLod(fogCells, vec3(after.x,  after.y,  depth), 0.0), share.x);
    return mix(upper, lower, share.y);
}
```

The other way to a sharper edge is more cells. **Smaller cells** makes them 8 pixels wide instead of 12. A block of
another size is another image, so it is made anew, and a frame in flight may still be reading the old one: `WriteFog`
waits for the device first. That is fine for a tick box and would not be fine every frame.

**`Fog.cpp`, in the panel, under "Read the cells":**

```cpp
    ImGui::Checkbox("Smooth edges", &settings.smooth);
    ImGui::Checkbox("Smaller cells", &settings.fineCells);
```

**`SceneRenderer.h`.** `WriteFog` gets its body elsewhere. Its line becomes:

```cpp
    InitializationResult WriteFog(uint32_t frameIndex, const FogSettings& settings);
```

and under the member `m_fogCells`:

```cpp
    bool       m_fineFogCells = false;   // which size m_fogCells has
```

**`SceneRenderer.cpp`, above the definition of `RecordFogCells`:**

```cpp
InitializationResult SceneRenderer::WriteFog(uint32_t frameIndex, const FogSettings& settings)
{
    // Section 9: another size of cell is another image, and a frame in flight may still be reading the old one.
    if (m_fogCells.IsReady() && settings.fineCells != m_fineFogCells)
    {
        if (vkDeviceWaitIdle(m_context.device) != VK_SUCCESS)
        {
            return InitializationResult::failure("vkDeviceWaitIdle before changing the fog's cells failed.");
        }
        m_fineFogCells = settings.fineCells;
        const VkExtent3D cells = m_fineFogCells ? VkExtent3D{ FOG_CELLS_X * 3 / 2, FOG_CELLS_Y * 3 / 2, FOG_SLICES }
                                                : VkExtent3D{ FOG_CELLS_X, FOG_CELLS_Y, FOG_SLICES };
        if (auto result = CreateFogCells(cells); !result) { return result; }
    }
    return m_fog.Write(frameIndex, settings);
}
```

and as the first line of `EnableFog`, because a demo that comes back makes the block anew:

```cpp
    m_fineFogCells = false;   // what is created below
```

Build, tick the same two, and flip **Smooth edges** while you look at the edge of a beam.

![The edge of a beam, enlarged, three times. On the left it climbs in steps. In the middle, read along the curve, the steps are gone and only slow waves are left. On the right, with smaller cells and the eight samples of section 10, it is straight, and thin stripes show inside the beam.](images/60-edges.png)

## 10. Walk

Hold still, and the beams look finished. Now walk down the hall, slowly, and watch the edge of a beam. It crawls and
flickers.

Each cell asks at one point, its middle. When you walk, the block moves with you, and the middle of a cell slides in and
out of a beam: lit, dark, lit. A cell is 12 pixels wide on the screen and, at the far end, metres deep, and one yes or
no speaks for all of it.

The plain cure is to ask more often and take the average. The points must be spread evenly through the cell, whether
there are two of them or sixteen, and next to each other they should not line up. A short formula does that, after
Martin Roberts: step by three fixed fractions, one for each side of the cell, and keep what is behind the decimal point.

**`FogLight.comp.glsl`, above `main`:**

```glsl
// Section 10. The n-th place inside a cell, 0 to 1 along each side: spread evenly, however many are taken.
vec3 fogPlace(uint n)
{
    return fract(0.5 + float(n % 4096u) * vec3(0.8191725134, 0.6710436067, 0.5497004779));
}
```

and in `main`, replace the four lines from `vec3  place` to `float lit` with:

```glsl
    float lit = 0.0;
    for (uint i = 0u; i < fog.samples; ++i)
    {
        vec3  place     = fogPlace(i);                   // the first one is the middle
        float viewDepth = fogSliceDistance(float(cell.z) + place.z, fog.reach);
        vec3  ray       = fogRay((vec2(cell.xy) + place.xy) / vec2(size.xy));
        lit += fogSunlit(frame.cameraPosition.xyz + ray * viewDepth, viewDepth);
    }
    lit /= float(fog.samples);
```

**Its price, measured.** More samples cost more, so the panel should say how much. In `FogCells.h`, an include under the
one of `DeferredShading.h`:

```cpp
#include "PillowFort/VulkanGraphics/GpuTimestamps.h"
```

above `private:`:

```cpp
    // Section 10: what the two passes took the last time this frame slot ran them, in GPU milliseconds.
    double LightMilliseconds() const { return m_lightMilliseconds; }
    double SumMilliseconds() const   { return m_sumMilliseconds; }
```

and under the member `m_sumPipeline`, after a blank line:

```cpp
    GpuTimestamps m_timestamps;                  // section 10: before the light, between, after the sum
    double        m_lightMilliseconds = 0.0;
    double        m_sumMilliseconds   = 0.0;
```

In `FogCells.cpp`, `Initialize` ends with the timestamps. Replace its last lines, from the text "Creating the fog's
compute pipelines failed." on, with:

```cpp
        return InitializationResult::failure("Creating the fog's compute pipelines failed.");
    }
    return m_timestamps.Initialize(m_context, 3);   // Chapter 24 section 9's class
}
```

In `Record`, at the top, with a blank line after it:

```cpp
    if (m_timestamps.Read(frameIndex))
    {
        m_lightMilliseconds = m_timestamps.Milliseconds(0, 1);
        m_sumMilliseconds   = m_timestamps.Milliseconds(1, 2);
    }
    m_timestamps.Reset(commandBuffer, frameIndex);
    m_timestamps.Write(commandBuffer, frameIndex, 0);
```

under the first dispatch:

```cpp
    m_timestamps.Write(commandBuffer, frameIndex, 1);
```

under the second:

```cpp
    m_timestamps.Write(commandBuffer, frameIndex, 2);
```

and in `Shutdown`, under its first line:

```cpp
    m_timestamps.Shutdown();
```

**The panel.** In `Fog.cpp`, under "Smaller cells":

```cpp
    ImGui::SliderInt("Samples a cell", &settings.samples, 1, 16, "%d", ImGuiSliderFlags_AlwaysClamp);
```

in `SceneRenderer.h`, under `RecordFogCells`:

```cpp
    const FogCells& GetFogCells() const { return m_fogCells; }
```

and in `UsdViewerDemo.cpp`, under `drawFogPanel`:

```cpp
        ImGui::Text("Fog cells: %.3f ms to light, %.3f ms to add up", m_sceneRenderer.GetFogCells().LightMilliseconds(),
                    m_sceneRenderer.GetFogCells().SumMilliseconds());
```

Build, start the hall, tick **Fog on** and **Read the cells**, and walk again with 1, then 4, then 8 samples a cell.
Read the numbers.

On an RTX 4060 Laptop at 1920 x 1080 the first pass takes 0.05 ms with one sample, 0.13 with four and 0.24 with eight.
The second takes 0.03 every time. The whole fog, with the reading, adds 0.19, 0.27 and 0.39 ms to a frame. Page 1's loop
adds 1.05.

### A wall that glows

Eight samples are calm. Leave them on, walk to the shady side of the hall, turn round, and look at the dark stone beside
the windows. There are faint bands of light on it, and they crawl when you walk. The far wall glows a little too. Go
back to one sample, or to the twelve steps, and the stone beside the windows is dark.

![The dark wall beside the windows with eight samples a cell, the contrast raised. On the left, before the repair, pale bands slant across the stone; on the right, after it, the stone is even.](images/60-glow.png)

<a id="ch60-glow"></a>

### Attempt CH60-glow: light through a wall

The wall is half a metre thick, and the sun shines on its other side. Ten metres away, a slice of the block is 0.8
metres thick.

Predict first. The surface of the wall stands somewhere in the middle of a slice. Where may the eight points lie at
which this cell asks the sun? What does the pixel get from them? Why does that make bands, why do they move when you do,
and why did one sample not show them?

Then repair it. You may still call `fogFromCells` only once, and you may not ask the shadow map anything new. What do
you know for certain about the slice *before* the one the surface stands in?

**Acceptance:** the bands beside the windows are gone, the far wall is as dark as with the twelve steps, and a beam
still reaches the wall it falls on.

**Transfer:** your repair has to guess something about the last piece of air. Where is the guess wrong, and how wrong
can it be, ten metres away at 0.03 per metre?

<details>
<summary>Hint 1: a cell knows no walls</summary>

The cell is as deep as its slice. Part of it may lie in the hall and part of it outside, and its one answer goes for all
of it.

</details>

<details>
<summary>Hint 2: what is certain</summary>

All of the slice before it lies in front of the surface.

</details>

<details>
<summary>Hint 3: the missing piece</summary>

If you stop reading one slice nearer, a piece of fog is missing. How much light the fog takes up to the surface you know
without asking anybody: that is section 1's law. So you know how much fog the light you found belongs to, and how much
there should be.

</details>

<details>
<summary>Worked solution: one slice nearer, and a ratio</summary>

Some of the eight points land outside, in the sun, so the cell is partly lit, although all you can see of it is dark
air. How many land there depends on where the wall cuts through the slice: none when it cuts near the end, two or three
when it cuts near the beginning. So the glow comes and goes along the wall, one band for each slice. The slices move
with you, and the bands with them. One sample asks in the middle of the cell, here at most 0.4 metres behind the
surface: that is still inside the stone. At the far wall, where a slice is two metres thick, even one sample can reach
outside.

**`Fog.glsl`, in `fogFromCells`.** The read stops one slice nearer. The line that sets `layer` becomes:

```glsl
    float layer  = max(min(fogSliceAt(screen.z, fog.reach), layers - 1.0) - 1.0, 0.0);   // one slice nearer: fogTo says why
```

**In `fogTo`,** the one line that reads the cells becomes:

```glsl
    if ((fog.flags & FOG_CELLS) != 0u)   // section 9
    {
        // The slice a surface stands in reaches behind it, where the sun may shine. So the read stops one slice nearer, and the
        // fog in between counts as bright as the fog in front of it.
        vec3  screen = fogScreen(worldPosition);
        vec4  air    = fogFromCells(screen);
        float metres = distance(worldPosition, frame.cameraPosition.xyz) * fogShare(fog.reach, screen.z);
        float left   = fogTransmittance(fog.density, metres);
        return vec4(air.rgb * (1.0 - left) / max(1.0 - air.a, 1.0e-5), left);
    }
```

The light that was found belongs to the share 1 - `air.a` of fog. Up to the surface it should be 1 - `left`. So the
light grows by the ratio of the two, which means: the missing fog is as bright as the fog in front of it was on average.

**Answer to the transfer.** Wrong where the light changes just at the surface: a beam that crosses only the last slice
is missed, and one that ended just before goes on a little too long. 0.8 metres of this fog take 2.4 % of the light, so
the guess can never be off by more than 2.4 % of the light in the beam.

</details>

## Checkpoint

- [ ] **Show one slice** shows cells filling with light from near to far.
- [ ] **Read the cells** on and off: the same beams. With it on, **Noise** and **Steps along a ray** change nothing any
      more.
- [ ] **Smooth edges** removes the steps along a beam's edge.
- [ ] Both routes, **Forward** and **Deferred**, show the same picture, and so does 4x MSAA.
- [ ] Walking with eight samples a cell, the beams hold still, and the stone beside the windows stays dark.
- [ ] The supplied test: `PASS: fog, stage 4 (423 checks)`.
- [ ] No message from the validation layer, also after ticking **Smaller cells** on and off a few times.

Eight samples are steady, and the pass that lights the cells pays for each of them. Page 3 gets the same steadiness from
one.

Next in this chapter: [Sections 11 to 14 — What last frame found](LightRaysLastFrame.md).
