# 20 — Compute Fundamentals

**Goal:** let the graphics card do work that is not drawing. You write Conway's Game of
Life. Shaders make its first generation, compute every following one, count the living cells
and paint the picture. The demo itself does not draw a single triangle.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, end of section 2 | A compute pipeline, and a demo around it | A plain color, and a silent log |
| 2, in section 4 | A shader that writes into the scene's image | How a dispatch is cut into workgroups |
| 3, end of section 4 | Two images of cells, and a first generation | A soup that stands still |
| 4, end of section 5 | A step from one generation to the next, and barriers | It lives |
| 5, end of section 6 | The same step with fewer reads | The same picture |
| [6, end of section 7](#compute-life-checkpoint) | A display for every window | Square cells |
| 7, end of section 8 | Counting, on the graphics card | Nothing new, and a silent log |
| 8, end of section 9 | Bringing the numbers back | A glider that is five cells large, for ever |

**ROADMAP:** step 21+. It is a demo, in `Source/PillowFort/Demos/Life/` (`pf::demos::life`),
with shaders in `Shaders/Life/`.

**Module:** eight small functions join `VulkanGraphics` (`pf::vulkan_graphics`), and every
compute chapter after this one uses them: `createComputePipeline` and `groupCount` in
`GraphicsPipeline`, `computeToComputeBarrier` in `VulkanBarriers`, and
`createDescriptorSets`, `createStorageImage` with `destroyImage`, `createReadbackBuffer`
with `readBuffer` in `VulkanResources`. `Shaders/Include/Random.glsl` is new, too.

**Prerequisites:** Chapter 9, built and running, and one function of [Chapter 19, section
4](19-Instancing-And-Indirect.md#4-one-vertex-buffer-for-every-mesh), `memoryBarrier`. If you come straight from Chapter 9 or 10, write that one first. It
is twenty lines and needs nothing else. From earlier chapters:

- [Chapter 2, section 2](02-Instance-And-Device.md#2-catching-errors-during-instance-creation): the two settings of the validation
  layer. This chapter shows that the second one works.
- Chapter 4: frames in flight ([section 2](04-Commands-And-Synchronization.md#2-frames-in-flight)), what a submit waits for
  ([section 4](04-Commands-And-Synchronization.md#4-the-frame-in-order)) and the three questions of a barrier
  ([section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer)).
- Chapter 6, sections [3](06-Shaders-And-Pipelines.md#3-shader-modules) and
  [8](06-Shaders-And-Pipelines.md#8-when-the-second-pipeline-arrives): `readSpirv`, `createShaderModule`, `createGraphicsPipeline`.
- Chapter 8, sections [2](08-Resources-And-Descriptors.md#2-a-buffer-end-to-end),
  [3](08-Resources-And-Descriptors.md#3-images-and-the-offscreen-hdr-target), [6](08-Resources-And-Descriptors.md#6-descriptor-sets) and
  [8](08-Resources-And-Descriptors.md#8-one-layout-two-languages): buffers, the scene's image, descriptor sets, structs in two languages.
- [Chapter 9](09-Demo-Harness.md): the `Demo` interface, `handBackSceneTarget`, and a panel with
  `beginDemoPanel` and `sliderFloat`.

---

## Why compute, and why Life

So far everything ran in a graphics pipeline. You drew vertices, and the hardware decided
which pixels they cover. A compute shader has none of that. You say how many times it runs,
and each run finds out *which* one it is and reads and writes memory. That fits everything
of the kind "do this for every element": a simulation, a filter, a list that has to be
sorted out, particles, rays.

The Game of Life is a grid of cells, and each is alive or dead. The next generation follows
from this one:

- A living cell with two or three living neighbors stays alive. (It has eight.)
- A dead cell with exactly three comes alive.
- All others are dead.

It is small, and it needs every idea of this chapter: many cells at once, a generation that
reads the one before, neighbors, and a count. And it is exact. Five cells make a **glider**,
which flies across the grid for ever. If your program counts six, it is wrong.

---

<a id="compute-life"></a>

# Part 1 — Life on the GPU (sections 1–7)

## 1. Where compute runs

- **On the queue you have.** Chapter 2 asked for a queue that can do graphics *and* compute.
  So a dispatch, the "draw" of a compute shader, goes into the same command buffer as
  everything else.
- **Outside of a rendering scope.** Between `vkCmdBeginRendering` and `vkCmdEndRendering` a
  dispatch is an error.
- **With a bind point of its own.** Pipelines and descriptor sets are bound for
  `VK_PIPELINE_BIND_POINT_COMPUTE`. What is bound for graphics stays as it is. (Push
  constants know no bind point. After compute work with another layout, push those for a
  draw again.)

**Work it out:** a demo computes something and draws with it. Then it wants to compute once
more, with the picture that it has drawn. Where in its `Record` do the two dispatches stand?

<details>
<summary>Check your answer</summary>

The first before `beginScenePass`, the second after `endScenePass`. Nothing that computes
can stand in between.

</details>

---

## 2. The compute pipeline

A compute pipeline has one shader and a layout. Everything else that Chapter 6 filled in is
gone: vertices, rasterizer, blending, formats.

```cpp
// Chapter 20 section 2. VK_NULL_HANDLE, logged, if the shader is missing or creation fails.
VkPipeline createComputePipeline(VkDevice device, VkPipelineCache cache,
                                 const std::filesystem::path& shader,
                                 VkPipelineLayout layout,
                                 const VkSpecializationInfo* specialization = nullptr);
```

It goes into `GraphicsPipeline.h` and `.cpp`, because the helpers that it needs are there.
The last parameter is for constants that are set when the pipeline is made, as Chapter 8 did
for the composite pass.

<a id="ch20-compute-pipeline"></a>

### Attempt CH20-compute-pipeline: a pipeline with one shader

Write it after the model of `createGraphicsPipeline`. The struct is
`VkComputePipelineCreateInfo`, and the function `vkCreateComputePipelines`. If something
fails, log it with the name of the shader, and return `VK_NULL_HANDLE`.

**Acceptance:** Checkpoint 1 makes its pipeline with it.

**Transfer:** `createGraphicsPipeline` takes a struct, this one five parameters. Why is that
all right here?

<details>
<summary>Hint 1: the steps</summary>

Read the SPIR-V, make a module, make the pipeline, destroy the module. Two of the steps can
fail before you get to the pipeline.

</details>

<details>
<summary>Hint 2: the stage</summary>

`.stage` is one `VkPipelineShaderStageCreateInfo`, by value, not a pointer to several.

</details>

<details>
<summary>Hint 3: the module</summary>

The pipeline keeps nothing of it. It can go right after the create call, also when that failed.

</details>

<details>
<summary>Worked solution: <code>createComputePipeline</code></summary>

```cpp
// Chapter 20 section 2: the compute pipeline is the graphics one with everything
// but the shader stage removed.
VkPipeline createComputePipeline(VkDevice device, VkPipelineCache cache,
                                 const std::filesystem::path& shader,
                                 VkPipelineLayout layout,
                                 const VkSpecializationInfo* specialization)
{
    const std::vector<uint32_t> spirv = readSpirv(shader);   // logs if missing
    if (spirv.empty()) { return VK_NULL_HANDLE; }

    const VkShaderModule module = createShaderModule(device, spirv);
    if (module == VK_NULL_HANDLE) { return VK_NULL_HANDLE; }

    const VkComputePipelineCreateInfo pipelineInfo{
        .sType  = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
        .stage  = {
            .sType               = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage               = VK_SHADER_STAGE_COMPUTE_BIT,
            .module              = module,
            .pName               = "main",
            .pSpecializationInfo = specialization,
        },
        .layout = layout,
    };

    VkPipeline pipeline = VK_NULL_HANDLE;
    const VkResult result = vkCreateComputePipelines(device, cache, 1, &pipelineInfo, nullptr, &pipeline);

    vkDestroyShaderModule(device, module, nullptr);   // consumed, as in createGraphicsPipeline

    if (result != VK_SUCCESS)
    {
        Log::error(std::format("vkCreateComputePipelines failed for {}: {}",
                               shader.string(), string_VkResult(result)).c_str());
        return VK_NULL_HANDLE;
    }
    return pipeline;
}
```

**The transfer.** Here a shader and a layout are all that there is to say, and now and then
the constants. A graphics pipeline has a dozen things, and most calls leave most of them
alone.

</details>

### A demo around it

`LifeDemo` is a demo like the others. It starts small and grows with each section:

```cpp
// Source/PillowFort/Demos/Life/LifeDemo.h
#pragma once

#include "PillowFort/Demos/Demo.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include <array>
#include <cstdint>

namespace pf::demos::life {

class LifeDemo : public Demo
{
public:
    const char*          Name() const override { return "Life (compute)"; }
    InitializationResult Setup(const DemoContext& context) override;
    InitializationResult Resize(const vulkan_graphics::SceneTargets& targets) override;
    void                 Update(const FrameInput& input) override;
    InitializationResult Record(const RecordContext& frame) override;
    void                 Teardown() override;

private:
    InitializationResult CreatePipelines();

    vulkan_graphics::VulkanContext m_vulkan;                       // Chapter 09's DemoContext, copied
    VkPipelineCache                m_pipelineCache = VK_NULL_HANDLE;

    VkPipelineLayout               m_pipelineLayout  = VK_NULL_HANDLE;
    VkPipeline                     m_displayPipeline = VK_NULL_HANDLE;
};

} // namespace pf::demos::life
```

Its shader does nothing yet:

```glsl
// Shaders/Life/LifeDisplay.comp.glsl
#version 450

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

void main()
{
}
```

**Write `LifeDemo.cpp`.** `Setup` keeps what it gets and calls `CreatePipelines`. The layout
is empty: no sets, no push constants. `Record` binds the pipeline and calls
`vkCmdDispatch(commandBuffer, 1, 1, 1)`. Then it clears the scene to a color, as any demo
without a picture does. `Teardown` takes everything back.

<details>
<summary>One way to write it</summary>

```cpp
// Source/PillowFort/Demos/Life/LifeDemo.cpp
#include "PillowFort/Demos/Life/LifeDemo.h"

#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"

namespace pf::demos::life {

using namespace vulkan_graphics;

InitializationResult LifeDemo::Setup(const DemoContext& context)
{
    m_vulkan        = context.vulkan;
    m_pipelineCache = context.pipelineCache;
    if (auto result = CreatePipelines(); !result) { return result; }
    return InitializationResult::success();
}

InitializationResult LifeDemo::CreatePipelines()
{
    const VkPipelineLayoutCreateInfo layoutInfo{   // nothing to bind yet
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
    };
    VkPipelineLayout createdPipelineLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_vulkan.device, &layoutInfo, nullptr, &createdPipelineLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for Life.");
    }
    m_pipelineLayout = createdPipelineLayout;

    m_displayPipeline = createComputePipeline(m_vulkan.device, m_pipelineCache, "Life/LifeDisplay.comp.spv", m_pipelineLayout);
    if (m_displayPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating a Life compute pipeline failed.");
    }
    return InitializationResult::success();
}

InitializationResult LifeDemo::Resize(const SceneTargets&) { return InitializationResult::success(); }

void LifeDemo::Update(const FrameInput&) {}

InitializationResult LifeDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_displayPipeline);
    vkCmdDispatch(commandBuffer, 1, 1, 1);

    const VkClearColorValue clearColor{ { 0.02f, 0.10f, 0.05f, 1.0f } };   // so that there is a picture at all
    beginScenePass(commandBuffer, frame.targets, &clearColor);
    endScenePass(commandBuffer);
    handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}

void LifeDemo::Teardown()
{
    vkDestroyPipeline(m_vulkan.device, m_displayPipeline, nullptr);
    vkDestroyPipelineLayout(m_vulkan.device, m_pipelineLayout, nullptr);
    m_displayPipeline = VK_NULL_HANDLE;
    m_pipelineLayout  = VK_NULL_HANDLE;
}

} // namespace pf::demos::life
```

</details>

In `Source/SandboxGame/Main.cpp` it goes behind the last demo, with its include:

```cpp
demoList.push_back(std::make_unique<demos::life::LifeDemo>());
```

Run `GenerateProjects.bat`: there are new files.

### Checkpoint 1: a pipeline, and nothing to see

Build, and choose **Life (compute)**. The window is dark green, and the log has no error.
Something ran on the graphics card that was not a draw.

**Try it:** move the two lines of the dispatch between `beginScenePass` and `endScenePass`.
What does the log say?

<details>
<summary>What it says</summary>

An error at `vkCmdDispatch`: the call is not allowed *inside an active render pass
instance*, and that is Vulkan's name for what `beginScenePass` has begun. Put the lines
back.

</details>

---

## 3. The execution model, and the first shader

> **Jump:** in a graphics pipeline the hardware decided how often your shader runs. Here you
> decide, and nobody but you knows what one run means. You lay a grid over your data. It
> almost never fits exactly, because it comes in whole blocks. So every compute shader
> begins with a question: is there anything for me to do?

One run of the shader is an **invocation**. They come in blocks, the **workgroups**. The
shader says how large a block is:

```glsl
layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;
```

And `vkCmdDispatch(x, y, z)` says how many blocks. The 64 invocations of such a workgroup
run together. They can share a small, fast memory and wait for each other (section 6).
Between two workgroups there is nothing: no order, and no waiting.

An invocation finds out who it is:

| Variable | What it says |
| --- | --- |
| `gl_WorkGroupID` | which workgroup |
| `gl_LocalInvocationID` | the place in the workgroup, here (0..7, 0..7, 0) |
| `gl_LocalInvocationIndex` | the same as one number, 0..63 |
| `gl_GlobalInvocationID` | the place in the whole grid |
| `gl_NumWorkGroups`, `gl_WorkGroupSize` | the numbers of the dispatch and of the shader |

**Work it out:**

1. You call `vkCmdDispatch(commandBuffer, 2, 1, 1)`. How many invocations run?
2. One of them has the workgroup (1, 0, 0) and the local place (3, 5, 0). What is its
   `gl_GlobalInvocationID`?
3. The grid of Life has 300 × 170 cells, and every cell should get one invocation. How many
   workgroups do you need? How many invocations have no cell?

<details>
<summary>Check your answers</summary>

1. 2 · 64 = 128.
2. (1 · 8 + 3, 0 · 8 + 5, 0) = (11, 5, 0).
3. 300 / 8 is 37.5, so 38, and 170 / 8 is 21.25, so 22. That makes 304 × 176 = 53,504
   invocations for 51,000 cells. 2,504 have none.

</details>

You will divide and round up in every compute chapter. So it gets a function, in
`GraphicsPipeline.h` (with `<cstdint>`):

```cpp
// Chapter 20 section 3. Workgroups needed to cover `count` items: rounds up, so
// the last group runs past the end and the shader must check its index.
constexpr uint32_t groupCount(uint32_t count, uint32_t groupSize)
{
    return (count + groupSize - 1) / groupSize;
}
```

**And the invocations without a cell?** They have to find out by themselves, and return. If
one *writes* outside of an image, Vulkan throws the value away. But it must not *read*
there. In a buffer, `y * width + x` would hit a cell of the next row. And where you count,
it must not count (section 8). So each shader here asks first.

<details>
<summary>How large should a workgroup be?</summary>

64 is a good start: `8 x 8` for images, `64` for lists. Inside, the hardware works in packs
of 8 to 64 invocations (section 8), and 64 is a multiple of all of them. More than 128 needs
a look at the limits, all in `VkPhysicalDeviceLimits`:

| Limit | Vulkan 1.3 promises | Typical |
| --- | --- | --- |
| `maxComputeWorkGroupInvocations` | 128 | 1024 |
| `maxComputeWorkGroupSize` | (128, 128, 64) | 1024 in x and y |
| `maxComputeWorkGroupCount` | 65535 in each direction | the same, or more in x |
| `maxComputeSharedMemorySize` | 16 KB | 32 to 64 KB |

The third one matters for lists: with 64 in a group, a dispatch in one direction ends at 4.2
million elements. Whether another size is faster, only a measurement says. ([The table in
the specification](https://docs.vulkan.org/spec/latest/chapters/limits.html#limits-minmax))

</details>

### A picture of the workgroups

The first shader that does something writes into the scene's image. There is one invocation
for each *pixel*:

```glsl
// Shaders/Life/LifeDisplay.comp.glsl - for now, a picture of the workgroups.
#version 450

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout(set = 0, binding = 3, rgba16f) uniform writeonly image2D sceneImage;

void main()
{
    ivec2 pixel  = ivec2(gl_GlobalInvocationID.xy);
    ivec2 target = imageSize(sceneImage);
    if (pixel.x >= target.x || pixel.y >= target.y) { return; }   // the dispatch rounds up

    vec2  inGroup = vec2(gl_LocalInvocationID.xy) / 8.0;
    float across  = float(gl_WorkGroupID.x) / float(gl_NumWorkGroups.x);
    imageStore(sceneImage, pixel, vec4(inGroup, across, 1.0));
}
```

**Predict:** what will the picture look like? What do the first two parts of the color do,
and what the third?

<details>
<summary>Check your prediction</summary>

Small squares of 8 × 8 pixels. Each is dark in its upper left corner, gets redder to the
right and greener downwards, and is yellow in the lower right corner. That is
`gl_LocalInvocationID`. Over the whole window, from left to right, all of them get bluer.
That is `gl_WorkGroupID`.

</details>

---

## 4. Storage images

To run it, the shader needs an image that it can write into. That is a **storage image**: no
sampler and no filter, only `imageLoad(image, place)` and `imageStore(image, place, value)`
with whole numbers.

### The one that you have already

Chapter 8 made the scene's image with `VK_IMAGE_USAGE_STORAGE_BIT`, for this day. Two things
are new about using it so:

- **Its layout must be `VK_IMAGE_LAYOUT_GENERAL`** when the shader runs. For reading and
  writing at once there is no better one.
- **The shader names its format**: `rgba16f` for `R16G16B16A16_SFLOAT`. It must be right.
  Otherwise the values are garbage.

`writeonly` says what you do with it. The compiler then refuses an `imageLoad`.

<details>
<summary>Which name belongs to which format, and which formats you can count on</summary>

`r32ui` is `R32_UINT`, `rgba16f` is `R16G16B16A16_SFLOAT`, `rg32f` is `R32G32_SFLOAT`,
`rgba8` is `R8G8B8A8_UNORM`. The type of the image follows: `uimage2D` for `UINT`,
`iimage2D` for `SINT`, `image2D` for the rest. If the kind is wrong, validation calls it an
error. If only the format is wrong, as `rgba16f` for an image with 32-bit floats, you get a
warning at best, so look twice.

Every device can use these as storage images: `R32_UINT`, `R32_SINT`, `R32_SFLOAT`,
`R32G32_SFLOAT`, `R32G32B32A32_SFLOAT`, `R16G16B16A16_SFLOAT`, `R8G8B8A8_UNORM`, and the
`UINT` and `SINT` forms of the last ones. Smaller ones such as `R8_UINT` are certain where
the device has [`shaderStorageImageExtendedFormats`](https://docs.vulkan.org/spec/latest/chapters/features.html#features-shaderStorageImageExtendedFormats). `_SRGB` formats almost never are.
For everything else ask `vkGetPhysicalDeviceFormatProperties` for `STORAGE_IMAGE_BIT`
(Chapter 8, section 3).

</details>

### Descriptor sets, once and for all

The image reaches the shader through a descriptor set. You have made such sets by hand in
Chapter 8, and again since then. It is always the same: a layout, a pool, the sets, and then
the writes. The first three depend only on the bindings and on the number of sets. From here
on every chapter needs them, so they become a function in `VulkanResources`:

```cpp
// Chapter 20 section 4. A set layout of `bindings`, a pool for sets.size() sets of it, counted
// from the layout (Chapter 08 section 6), and those sets. False, logged, if a step fails; what
// was made stays in the handles, for the caller's teardown to destroy.
bool createDescriptorSets(VulkanContext& context, std::span<const VkDescriptorSetLayoutBinding> bindings,
                          VkDescriptorSetLayout& layout, VkDescriptorPool& pool,
                          std::span<VkDescriptorSet> sets);
```

<a id="ch20-descriptor-sets"></a>

### Attempt CH20-descriptor-sets: layout, pool and sets in one call

- It makes a layout of `bindings`, a pool that is just large enough for `sets.size()` sets
  of it, and the sets.
- Count the pool from the bindings, and never by hand. **A pool that is too small is not
  reported.** It works on one graphics card and fails on the next (Chapter 24, section 3 has
  such a case).
- If a step fails, log it and return false. What is made already stays in the caller's
  handles, and the caller's `Teardown` destroys it.
- `VulkanResources.h` includes `<span>`, the other file `<vector>`.

**Acceptance:** Checkpoint 2.

**Transfer:** two of the bindings have the same type. Does your pool then need one entry for
it or two?

<details>
<summary>Hint 1: what a set takes out of the pool</summary>

Every binding of the layout, `descriptorCount` times, whether you ever write it or not.

</details>

<details>
<summary>Hint 2: one layout for each set</summary>

`vkAllocateDescriptorSets` wants as many layouts as sets. Here they are all the same one.

</details>

<details>
<summary>Hint 3: when the caller learns about a handle</summary>

Create into a local variable, and store it in the parameter only when the call has succeeded.

</details>

<details>
<summary>Worked solution: <code>createDescriptorSets</code></summary>

```cpp
bool createDescriptorSets(VulkanContext& context, std::span<const VkDescriptorSetLayoutBinding> bindings,
                          VkDescriptorSetLayout& layout, VkDescriptorPool& pool,
                          std::span<VkDescriptorSet> sets)
{
    const VkDescriptorSetLayoutCreateInfo layoutInfo{
        .sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = static_cast<uint32_t>(bindings.size()),
        .pBindings    = bindings.data(),
    };
    VkDescriptorSetLayout createdLayout = VK_NULL_HANDLE;
    if (vkCreateDescriptorSetLayout(context.device, &layoutInfo, nullptr, &createdLayout) != VK_SUCCESS)
    {
        Log::error("vkCreateDescriptorSetLayout failed.");
        return false;
    }

    layout = createdLayout;

    // Counted from the layout: every set takes every binding's descriptors, whether it ever
    // writes them or not. One pool size per binding; Vulkan adds up those of the same type.
    const uint32_t setCount = static_cast<uint32_t>(sets.size());
    std::vector<VkDescriptorPoolSize> poolSizes;
    for (const VkDescriptorSetLayoutBinding& binding : bindings)
    {
        poolSizes.push_back({ binding.descriptorType, binding.descriptorCount * setCount });
    }
    const VkDescriptorPoolCreateInfo poolInfo{
        .sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets       = setCount,
        .poolSizeCount = static_cast<uint32_t>(poolSizes.size()),
        .pPoolSizes    = poolSizes.data(),
    };
    VkDescriptorPool createdPool = VK_NULL_HANDLE;
    if (vkCreateDescriptorPool(context.device, &poolInfo, nullptr, &createdPool) != VK_SUCCESS)
    {
        Log::error("vkCreateDescriptorPool failed.");
        return false;
    }

    pool = createdPool;

    // One layout per set allocated: here the same one, sets.size() times.
    const std::vector<VkDescriptorSetLayout> layouts(sets.size(), layout);
    const VkDescriptorSetAllocateInfo allocateInfo{
        .sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool     = pool,
        .descriptorSetCount = setCount,
        .pSetLayouts        = layouts.data(),
    };
    if (vkAllocateDescriptorSets(context.device, &allocateInfo, sets.data()) != VK_SUCCESS)
    {
        Log::error("vkAllocateDescriptorSets failed.");
        return false;
    }
    return true;
}
```

**The transfer.** Either. Vulkan adds up the entries of one type, so one entry for each
binding is the least work.

</details>

### Into the picture

The demo gets a layout, a pool and two sets. For now both sets say the same. The cells will
need two. ("Two of your own", below, explains the word "ping-pong" in the comment.)

```cpp
// private, beside CreatePipelines
InitializationResult CreateDescriptors();
void RecordDisplay(VkCommandBuffer commandBuffer, const vulkan_graphics::SceneTargets& targets);

static constexpr uint32_t GROUP_SIZE  = 8;   // local_size_x and local_size_y in every shader

// One layout, and two sets of it: one for each direction of the ping-pong.
VkDescriptorSetLayout          m_setLayout      = VK_NULL_HANDLE;
VkDescriptorPool               m_descriptorPool = VK_NULL_HANDLE;
std::array<VkDescriptorSet, 2> m_sets{};
uint32_t                       m_current = 0;   // which of the two
```

**`CreateDescriptors`** declares one binding for now, number 3. (0 to 2 are for the cells
and the count.) `Setup` calls it before `CreatePipelines`, whose layout gets
`.setLayoutCount = 1` and `.pSetLayouts = &m_setLayout`. `Teardown` destroys pool and
layout.

**`Resize`** writes the scene's image into both sets. **Work it out:** why there, and not in
`CreateDescriptors`?

<details>
<summary>Check your answer, and the code</summary>

The image belongs to the engine, which makes a new one for every new size of the window.
Chapter 9 calls `Resize` after each `Setup` and after each new swapchain, and it has waited
for the device before. So nobody is using the set just then.

```cpp
InitializationResult LifeDemo::CreateDescriptors()
{
    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding         = 3,   // sceneImage
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT },
    };
    if (!createDescriptorSets(m_vulkan, bindings, m_setLayout, m_descriptorPool, m_sets))
    {
        return InitializationResult::failure("Creating Life's descriptor sets failed.");
    }
    return InitializationResult::success();
}
```

```cpp
InitializationResult LifeDemo::Resize(const SceneTargets& targets)
{
    // Chapter 09 calls this after every Setup and after every swapchain
    // recreation, behind a vkDeviceWaitIdle, so rewriting the sets is safe.
    const VkDescriptorImageInfo sceneImage{
        .imageView   = targets.colorView,
        .imageLayout = VK_IMAGE_LAYOUT_GENERAL,   // the layout the display pass writes it in
    };
    for (VkDescriptorSet set : m_sets)
    {
        const VkWriteDescriptorSet write{
            .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet          = set,
            .dstBinding      = 3,
            .descriptorCount = 1,
            .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
            .pImageInfo      = &sceneImage,
        };
        vkUpdateDescriptorSets(m_vulkan.device, 1, &write, 0, nullptr);
    }
    return InitializationResult::success();
}
```

At the end of `Teardown`:

```cpp
    vkDestroyDescriptorPool(m_vulkan.device, m_descriptorPool, nullptr);   // frees both sets
    vkDestroyDescriptorSetLayout(m_vulkan.device, m_setLayout, nullptr);
    m_descriptorPool = VK_NULL_HANDLE;
    m_setLayout      = VK_NULL_HANDLE;
    m_sets           = {};
```

</details>

**`RecordDisplay`** runs the shader. Chapter 9 has asked you for its two barriers already: a
demo writes the scene's image from a compute shader. Which one does it need before, and what
does it tell `handBackSceneTarget` after? Write the function, with `groupCount` for both
directions of `targets.extent`. `Record` then only calls it.

<details>
<summary><code>RecordDisplay</code></summary>

```cpp
void LifeDemo::RecordDisplay(VkCommandBuffer commandBuffer, const SceneTargets& targets)
{
    // Chapter 08's contract: the image arrives last read by the composite pass,
    // and the display pass overwrites every pixel.
    transitionImage(commandBuffer, targets.colorImage,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_displayPipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipelineLayout,
                            0, 1, &m_sets[m_current], 0, nullptr);
    vkCmdDispatch(commandBuffer,
                  groupCount(targets.extent.width, GROUP_SIZE),
                  groupCount(targets.extent.height, GROUP_SIZE), 1);

    // ...and hand it back: GENERAL to SHADER_READ_ONLY_OPTIMAL, visible to the
    // composite's fragment shader.
    handBackSceneTarget(commandBuffer, targets, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
}
```

```cpp
InitializationResult LifeDemo::Record(const RecordContext& frame)
{
    RecordDisplay(frame.commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

`LifeDemo.cpp` includes `VulkanBarriers.h`. Section 7 looks at the two barriers again.

</details>

### Checkpoint 2: workgroups

Build. There are the squares. Make the window larger and smaller: they keep their size, and
there are more or fewer.

**Predict:** you write `local_size_x = 4` into the shader, and leave `GROUP_SIZE` alone.
What do you see? Try it.

<details>
<summary>What you see</summary>

Only the left half of the window is drawn, in tiles that are half as wide. The dispatch
still counts in eights. What is in the right half nobody has written: the first barrier said
`UNDEFINED`, so it may be anything.

`GROUP_SIZE` in C++ and `local_size` in GLSL must agree, and nobody checks it. Put it back.

</details>

### Two of your own

Now the cells. **Work it out:** a step reads a cell's eight neighbors and writes the cell.
What goes wrong if it writes into the same image that it reads?

<details>
<summary>Check your answer</summary>

Some neighbors would be new already and others still old, depending on which workgroup ran
first. The rule speaks of the *old* ones. So a generation needs two images: read one, write
the other. Then they change places. That is called **ping-pong**.

</details>

What does an image store for each cell? Its *age*, the number of generations that it has
been alive, and 0 if it is dead. The display can then give young and old cells different
colors. The format is `R32_UINT`, which every device can use. For 51,000 cells that is 200
KB.

Every compute chapter makes storage images. So this, too, becomes a function in
`VulkanResources`, and `AllocatedImage` is for images what `AllocatedBuffer` is for buffers:

```cpp
// Chapter 20 section 4. An image, its memory, and its view, as AllocatedBuffer is a buffer and its memory.
struct AllocatedImage
{
    VkImage       image      = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    VkImageView   view       = VK_NULL_HANDLE;
};

// Chapter 20 section 4. A 2D image of one level and one layer that shaders use as a storage image:
// `usage` names STORAGE and whatever else it needs. Its view, and its one move from UNDEFINED to
// GENERAL; compute shaders may read and write it after this, and an owner that samples it moves it
// out and back itself (Chapter 29 section 10). Null handles, logged, if a step fails.
AllocatedImage createStorageImage(VulkanContext& context, VkFormat format, VkExtent2D extent,
                                  VkImageUsageFlags usage);
void           destroyImage(VulkanContext& context, AllocatedImage& image);
```

<a id="ch20-storage-image"></a>

### Attempt CH20-storage-image: an image, its memory and its view

- An image with one level and one layer, in device-local memory (VMA's `AUTO`), with exactly
  the usage that the caller names. Then a view of it.
- It comes back in `GENERAL`, ready for compute shaders. You have `immediateSubmit` and
  `transitionImage` for that.
- If a step fails, it logs which one, leaves nothing half made, and returns null handles.
- `destroyImage` takes back view, image and memory, and does nothing if there is nothing.

**Acceptance:** Checkpoint 3.

**Transfer:** in the barrier, which stage and which access does the destination name, and
why is it enough for all later frames?

<details>
<summary>Hint 1: the first barrier of an image</summary>

Nothing came before it: `NONE`, `NONE`, `UNDEFINED`.

</details>

<details>
<summary>Hint 2: what the first shader may do</summary>

You do not know whether it reads or writes. So name both.

</details>

<details>
<summary>Hint 3: cleaning up on the way</summary>

`destroyImage` works for an image without a view, too. A failed view and a failed barrier
can both use it.

</details>

<details>
<summary>Worked solution: <code>createStorageImage</code></summary>

After `uploadToImage`, in both files:

```cpp
AllocatedImage createStorageImage(VulkanContext& context, VkFormat format, VkExtent2D extent,
                                  VkImageUsageFlags usage)
{
    const VkImageCreateInfo imageInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = format,
        .extent        = { extent.width, extent.height, 1 },
        .mipLevels     = 1,
        .arrayLayers   = 1,
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = usage,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocationInfo{ .usage = VMA_MEMORY_USAGE_AUTO };

    AllocatedImage result;
    if (vmaCreateImage(context.allocator, &imageInfo, &allocationInfo,
                       &result.image, &result.allocation, nullptr) != VK_SUCCESS)
    {
        Log::error("vmaCreateImage failed for a storage image.");
        return {};
    }

    const VkImageViewCreateInfo viewInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = result.image,
        .viewType         = VK_IMAGE_VIEW_TYPE_2D,
        .format           = format,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
    };
    VkImageView view = VK_NULL_HANDLE;
    if (vkCreateImageView(context.device, &viewInfo, nullptr, &view) != VK_SUCCESS)
    {
        Log::error("vkCreateImageView failed for a storage image.");
        destroyImage(context, result);
        return {};
    }

    result.view = view;

    // Storage images are used in GENERAL, and this is their move there from UNDEFINED. One that
    // stays there needs only memory barriers after this; one that is also sampled is moved out and
    // back by its owner (Chapter 29 section 10).
    const InitializationResult transitioned = immediateSubmit(context, [&](VkCommandBuffer commandBuffer) {
        transitionImage(commandBuffer, result.image,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                        VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    });
    if (!transitioned)
    {
        Log::error(transitioned.message());
        destroyImage(context, result);
        return {};
    }
    return result;
}

void destroyImage(VulkanContext& context, AllocatedImage& image)
{
    vkDestroyImageView(context.device, image.view, nullptr);             // null-safe
    vmaDestroyImage(context.allocator, image.image, image.allocation);   // null-safe
    image = {};
}
```

**The transfer.** `COMPUTE_SHADER`, with storage read and write. A barrier's second half
covers everything that comes after it on the same queue, also in other command buffers. From
then on the image never leaves `GENERAL`, so what is needed is a barrier between one use and
the next, without a change of layout. An image that is sampled as well has to be moved out
and back by whoever owns it.

</details>

The demo gets them:

```cpp
// private, beside CreateDescriptors
InitializationResult CreateCellImages();
void RecordSeed(VkCommandBuffer commandBuffer);

// Not multiples of 8, so that the edges are put to the test.
static constexpr uint32_t GRID_WIDTH  = 300;
static constexpr uint32_t GRID_HEIGHT = 170;

// m_cells[m_current] is the latest generation. m_sets[i] reads image i and writes image 1 - i.
std::array<vulkan_graphics::AllocatedImage, 2> m_cells{};
VkPipeline                                     m_seedPipeline = VK_NULL_HANDLE;

LifeSettings m_settings;
uint64_t     m_generation = 0;  // steps recorded since the last seed
uint32_t     m_seed       = 1;  // feeds the random soup; a new one per reseed
```

and above the class what a panel will change later. It is not a GPU object, so it survives
`Teardown`:

```cpp
// What the panel edits (section 5). CPU state: it survives Teardown and Setup.
struct LifeSettings
{
    int   stepsPerFrame = 1;       // generations per frame
    bool  paused        = false;
    int   pattern       = 0;       // 0 = random soup, 1 = a single glider
    float density       = 0.3f;    // random soup: the chance that a cell starts alive
    bool  reseed        = true;    // set by the panel, consumed by Record
};
```

```cpp
InitializationResult LifeDemo::CreateCellImages()
{
    // One 32-bit unsigned integer per cell: how many generations it has been alive.
    // STORAGE is the only usage: imageLoad and imageStore, never sampled or copied.
    for (AllocatedImage& cells : m_cells)
    {
        cells = createStorageImage(m_vulkan, VK_FORMAT_R32_UINT, { GRID_WIDTH, GRID_HEIGHT },
                                   VK_IMAGE_USAGE_STORAGE_BIT);
        if (cells.image == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating a Life cell image failed.");
        }
    }
    return InitializationResult::success();
}
```

### Descriptors, and ping-pong without updates

You must not change a set while a frame in flight uses it (Chapter 8, section 6). So there
is one set for each direction, made once: **set 0 reads image 0 and writes image 1. Set 1
reads image 1 and writes image 0.** Binding 0 is what a shader reads, binding 1 what it
writes. `m_current` says which image holds the latest generation.

(A shader declares only the bindings that it uses. The layout may offer more, but never
less. The same is true for push constants.)

**Work it out:** which set has to be bound for

1. a step, which reads the latest generation and writes the next one?
2. the display, which reads the latest generation?
3. the seed, which *writes* the latest generation?

<details>
<summary>Check your answers</summary>

1. `m_sets[m_current]`. Afterwards `m_current` changes.
2. The same one.
3. `m_sets[1 - m_current]`, the one whose output is the current image.

</details>

In `CreateDescriptors` two bindings join `bindings`, in front of number 3:

```cpp
        { .binding         = 0,   // cellsIn
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT },
        { .binding         = 1,   // cellsOut
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT },
```

and after the call the two sets are written:

```cpp
    // Set i reads image i and writes image 1 - i: the ping-pong is two prebuilt
    // sets, never a descriptor update per dispatch.
    for (uint32_t i = 0; i < 2; ++i)
    {
        const VkDescriptorImageInfo cellsIn{
            .imageView   = m_cells[i].view,
            .imageLayout = VK_IMAGE_LAYOUT_GENERAL,
        };
        const VkDescriptorImageInfo cellsOut{
            .imageView   = m_cells[1 - i].view,
            .imageLayout = VK_IMAGE_LAYOUT_GENERAL,
        };
        const VkWriteDescriptorSet writes[] = {
            { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
              .dstSet          = m_sets[i],
              .dstBinding      = 0,
              .descriptorCount = 1,
              .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
              .pImageInfo      = &cellsIn },
            { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
              .dstSet          = m_sets[i],
              .dstBinding      = 1,
              .descriptorCount = 1,
              .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
              .pImageInfo      = &cellsOut },
        };
        vkUpdateDescriptorSets(m_vulkan.device, 2, writes, 0, nullptr);
    }
```

**Build once.** `Setup` calls `CreateCellImages` before `CreateDescriptors`. `Teardown` ends
with a loop that gives both images to `destroyImage`. You still see the squares of checkpoint
2, because no shader reads the cells yet. Choose another demo and come back, and close the
program. Validation is silent. (`RecordSeed` is only declared so far. That is all right as
long as nobody calls it.)

### Random numbers without `rand()`

The first generation is a soup: each cell is alive with a chance of 30 %. A shader has no
`rand()`. It has no memory of what it gave out last. But it can take a number that it knows,
such as the index of the cell, and stir it so thoroughly that the result looks random. That
is a **hash**. This one is a well-known recipe, and there is nothing in its constants that
you have to understand:

```glsl
// Shaders/Include/Random.glsl - hashing and random numbers for any shader.
// An include, not a stage: Chapter 06's glob compiles only .vert, .frag, and
// .comp files, so this is compiled through the shaders that include it.
#ifndef PF_RANDOM_GLSL
#define PF_RANDOM_GLSL

// PCG: a well-mixed 32-bit hash. Every output bit depends on every input bit, so
// neighbouring inputs (cell 7, cell 8) give unrelated outputs.
uint pcgHash(uint value)
{
    uint state = value * 747796405u + 2891336453u;
    uint word  = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

#endif
```

(Particles, grass and the path tracer include it later. That is why it is not in Life's folder.)

### The seed

The numbers for the shaders go in as push constants. As in Chapter 9, both languages read
one header:

```c
/* Shaders/Life/LifeTypes.h - Chapter 20's C++/GLSL twins. GLSL includes it as
   "LifeTypes.h", C++ as "Life/LifeTypes.h". */
#ifndef PF_LIFE_TYPES_H
#define PF_LIFE_TYPES_H

#include "SharedShaderTypes.h"   /* the vec4 and uint aliases, on the C++ side */

#ifdef __cplusplus
    namespace pf::demos::life {
    using shared::uint;
#endif

/* Push constants, shared by all three passes; each reads the fields it needs. */
struct LifeParameters
{
    uint  seed;              /* a new value reseeds the random soup */
    uint  pattern;           /* 0 = random soup, 1 = a single glider */
    float density;           /* random soup: the chance that a cell starts alive */
    uint  countStatistics;   /* 1 on the last step of a frame, 0 on the others (section 8) */
};

#ifdef __cplusplus
    static_assert(sizeof(LifeParameters) == 16, "LifeParameters layout drifted.");
    }
#endif

#endif
```

`LifeDemo.h` includes it as `"Life/LifeTypes.h"`. In `CreatePipelines` the layout gets a
range for it, for the compute stage, and there is a second pipeline now, `m_seedPipeline`,
from `"Life/LifeSeed.comp.spv"`.

<a id="ch20-seed"></a>

### Attempt CH20-seed: a soup, or a glider

```glsl
// Shaders/Life/LifeSeed.comp.glsl
#version 450
#extension GL_GOOGLE_include_directive : require
#include "LifeTypes.h"
#include "Random.glsl"

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout(set = 0, binding = 1, r32ui) uniform writeonly uimage2D cellsOut;

layout(push_constant) uniform PushConstants
{
    LifeParameters parameters;
};
```

Write `main`. One invocation for each cell, and nothing for those without one.

- Pattern 0: alive if a random number between 0 and 1 is smaller than `density`. Take the
  hash of the cell's index and of the seed. A hash becomes a number between 0 and 1 when you
  divide it by 2³², 4294967296.0.
- Pattern 1: only the five cells of a glider: (1, 0), (2, 1), (0, 2), (1, 2) and (2, 2),
  counted from the middle of the grid.
- `imageStore` always takes a vector of four: `uvec4(1u)` for alive, `uvec4(0u)` for dead.

**Acceptance:** Checkpoint 3.

**Transfer:** `pcgHash(index ^ seed)` would be shorter than what the solution does. What do
the soups of the seeds 0 and 1 have in common then?

<details>
<summary>Hint 1: how large the grid is</summary>

The image knows it: `imageSize(cellsOut)`. So nobody has to tell the shader.

</details>

<details>
<summary>Hint 2: one number for each cell</summary>

`y * width + x`, as in every image that lies in memory row by row.

</details>

<details>
<summary>Hint 3: two numbers in one hash</summary>

Hash the seed, combine it with the index by `^`, and hash the result.

</details>

<details>
<summary>Worked solution: <code>LifeSeed.comp.glsl</code></summary>

```glsl
// Shaders/Life/LifeSeed.comp.glsl
#version 450
#extension GL_GOOGLE_include_directive : require
#include "LifeTypes.h"
#include "Random.glsl"

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout(set = 0, binding = 1, r32ui) uniform writeonly uimage2D cellsOut;

layout(push_constant) uniform PushConstants
{
    LifeParameters parameters;
};

void main()
{
    ivec2 cell = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size = imageSize(cellsOut);
    if (cell.x >= size.x || cell.y >= size.y) { return; }   // the dispatch rounds up

    bool alive = false;
    if (parameters.pattern == 0u)
    {
        // One hash per cell from its index and the seed: independent cells, and a
        // different soup for every seed.
        uint index = uint(cell.y) * uint(size.x) + uint(cell.x);
        // Divided by 2^32, the 32-bit hash becomes a float between 0 and 1.
        float chance = float(pcgHash(index ^ pcgHash(parameters.seed))) * (1.0 / 4294967296.0);
        alive = chance < parameters.density;
    }
    else
    {
        // A glider just below and right of the centre (its top-left is the centre). It
        // travels down and to the right forever, so on an otherwise empty grid the
        // population stays 5.
        ivec2 offset = cell - size / 2;
        alive = offset == ivec2(1, 0) || offset == ivec2(2, 1)
             || offset == ivec2(0, 2) || offset == ivec2(1, 2) || offset == ivec2(2, 2);
    }
    imageStore(cellsOut, cell, uvec4(alive ? 1u : 0u));
}
```

**The transfer.** 6 ^ 1 is 7, and 7 ^ 1 is 6. So with seed 1 cell 6 gets what cell 7 had
with seed 0, and the other way round. It is the same soup, with neighbors swapped.

(A hash close to 2³² is rounded up to exactly 1. Here that does not matter. Chapter 21 does
it better.)

</details>

`RecordSeed` has the shape that every dispatch has: pipeline, push constants, set, dispatch.

```cpp
void LifeDemo::RecordSeed(VkCommandBuffer commandBuffer)
{
    const LifeParameters parameters{
        .seed    = m_seed++,
        .pattern = static_cast<uint32_t>(m_settings.pattern),
        .density = m_settings.density,
    };
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_seedPipeline);
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT,
                       0, sizeof(parameters), &parameters);

    // The seed shader writes binding 1, so bind the set whose output is the
    // current image: the one that reads the other.
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipelineLayout,
                            0, 1, &m_sets[1 - m_current], 0, nullptr);
    vkCmdDispatch(commandBuffer, groupCount(GRID_WIDTH, GROUP_SIZE), groupCount(GRID_HEIGHT, GROUP_SIZE), 1);
    m_generation = 0;
}
```

And the display reads the cells now. For a start it stretches the grid over the whole window:

```glsl
// Shaders/Life/LifeDisplay.comp.glsl - for now: the whole grid over the whole window.
#version 450

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout(set = 0, binding = 0, r32ui)   uniform readonly  uimage2D cellsIn;
layout(set = 0, binding = 3, rgba16f) uniform writeonly image2D  sceneImage;

void main()
{
    ivec2 pixel  = ivec2(gl_GlobalInvocationID.xy);
    ivec2 target = imageSize(sceneImage);
    if (pixel.x >= target.x || pixel.y >= target.y) { return; }

    ivec2 cell  = pixel * imageSize(cellsIn) / target;
    uint  age   = imageLoad(cellsIn, cell).r;
    float older = clamp(float(age) / 32.0, 0.0, 1.0);
    vec3  color = (age == 0u) ? vec3(0.01) : mix(vec3(1.0, 0.6, 0.1), vec3(0.1, 0.3, 1.0), older);
    imageStore(sceneImage, pixel, vec4(color, 1.0));
}
```

**Put it together:** `Setup` makes the images first, then the sets and the pipelines, and at
its end asks for a seed. `Record` seeds when it is asked to, and then displays. (If you think
that something is missing here, leave it out for now.) `Teardown` takes back what is new.

<details>
<summary>The pieces</summary>

In `Setup`, in place of the calls:

```cpp
    if (auto result = CreateCellImages(); !result)  { return result; }
    if (auto result = CreateDescriptors(); !result) { return result; }
    if (auto result = CreatePipelines(); !result)   { return result; }

    m_current         = 0;
    m_settings.reseed = true;   // the images hold nothing yet
```

In `CreatePipelines`, before the layout, and as two more members in `layoutInfo`:

```cpp
    const VkPushConstantRange pushRange{
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        .offset     = 0,
        .size       = sizeof(LifeParameters),
    };
```

```cpp
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
```

and the new pipeline, which the check behind it asks for as well:

```cpp
    m_seedPipeline    = createComputePipeline(m_vulkan.device, m_pipelineCache, "Life/LifeSeed.comp.spv", m_pipelineLayout);
```

`Record`:

```cpp
InitializationResult LifeDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    if (m_settings.reseed)
    {
        RecordSeed(commandBuffer);
        m_settings.reseed = false;
    }
    RecordDisplay(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

In `Teardown`, the pipeline with the other one. The loop at its end is there already:

```cpp
    for (AllocatedImage& cells : m_cells)
    {
        destroyImage(m_vulkan, cells);   // null handles: no-op
    }
```

</details>

### Checkpoint 3: a soup, and a complaint

Run `GenerateProjects.bat` (there are new shaders), and build.

- The window is full of orange dots, about 30 % of the grid. They stand still: nobody
  computes a next generation. (With the solution's hash they are 15,168. If you have mixed
  index and seed in another way, you have another soup, and that is all right.)
- **And validation complains**, in the first frame: `SYNC-HAZARD-READ-AFTER-WRITE`, at a
  `vkCmdDispatch`. The picture is right all the same.

**Work it out** before you go on: which of the two dispatches is meant, and what is missing
between them?

---

## 5. Barriers between dispatches

The seed's dispatch writes the image, and the display's reads it. Both stand in one command
buffer, one after the other, and that says nothing: **two dispatches have no order between
them**, unless you make one. The second may begin before the first is done. Even if it
begins later, what the first wrote may still lie in a cache that the second does not look
into. On your graphics card it went well. On another one, or tomorrow, the soup has holes.

It is the most common mistake in compute code. Validation finds it, if it can see it.

### What sync validation can see

> **Jump:** up to now the layer watched attachments and copies. Here everything goes through
> descriptors, and it follows those only because of the second setting in Chapter 2, section
> 2. It looks into the shader to find out what it reads and writes. That has limits. Keep in
> mind that a silent log says something only about the first two rows of this table.

| | What sync validation checks |
| --- | --- |
| **Always** | Attachments (draws, clears, resolves, loads and stores), copies, `vkCmdFillBuffer`, and layout transitions |
| **With the shader-access setting** | Storage buffers, storage images, and sampled images that a dispatch or draw uses, each as a whole resource |
| **Not at all** (layer 1.4.363) | An atomic as a *write*: `atomicAdd` reads and writes, and the layer records only the read. One rendering scope's attachment writes before the next scope loads the same image (Chapter 21). A ping-pong's write-after-write when a read of the same image sits between the writes (Chapter 29, section 5). A read through an array of descriptors (one binding, `descriptorCount` above 1), even at a constant index (Chapter 30, section 4). You will meet the last two in Chapters 29 and 30; they need not make sense yet |

What stands in the last row you have to work out with the three questions. (An atomic is an
addition that nobody can interrupt; section 8 has it. The rest comes in later chapters.)

<details>
<summary>When the layer sees too much, or nothing at all</summary>

It takes each buffer and image as a whole. If two dispatches write two halves of one buffer,
it sees a conflict where there is none.

If it stays silent where it should not, look whether `vkconfig` overrides the program's
settings. For one run, `VK_LAYER_VALIDATE_SYNC=1` and
`VK_LAYER_SYNCVAL_SHADER_ACCESSES_HEURISTIC=1` in the environment switch both settings on.

</details>

### The helper

There is no layout to change here, and often there is more than one resource. So it is
Chapter 19's `memoryBarrier`, for everything at once. Between two dispatches it is always
the same one, and gets a name, in `VulkanBarriers`:

```cpp
// Chapter 20 section 5. One dispatch's storage writes, before the next dispatch uses them.
void computeToComputeBarrier(VkCommandBuffer commandBuffer);
```

**Work it out:** Life goes back and forth between two images. Step 1 writes image B. Step 2
*reads* B and writes A. Step 3 reads A and *writes* B again. The barrier after step 1 stands
between it and both of the others. Which accesses must its second half name?

<details>
<summary>Check your answer</summary>

Storage read *and* storage write. The read is for step 2. The write is for step 3: before
something is written over, the first write has to be visible to the second, too. A barrier's
first half does not do that, only a second half does. To leave out the `WRITE` is the
classic mistake with ping-pong.

```cpp
void computeToComputeBarrier(VkCommandBuffer commandBuffer)
{
    // READ and WRITE on the destination: the next dispatch may read what this one
    // wrote, and ping-pong means the one after that overwrites it.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
}
```

</details>

It goes to the end of `RecordSeed`, after the dispatch:

```cpp
    computeToComputeBarrier(commandBuffer);   // the first step reads what this wrote
```

Build again. The complaint is gone, and the picture is the same.

<a id="ch20-direct-step"></a>

### Attempt CH20-direct-step: one generation

`Shaders/Life/LifeStep.comp.glsl` reads `cellsIn` at binding 0 and writes `cellsOut` at
binding 1, both `r32ui`. It needs no push constants.

- One invocation for each cell. It counts the living neighbors, those with an age above 0,
  and applies the rule.
- The grid has no edge: to the right of the last column comes the first one, and below the
  last row the first.
- A living cell gets one generation older, a new one gets age 1, a dead one 0. At 65,535 the
  age stops.
- `RecordStep` binds the third pipeline, `m_stepPipeline`, and the right set, dispatches,
  and puts the barrier behind it. Then `m_current` changes, and `m_generation` goes up by
  one.
- `Record` calls it once in every frame, before the display.

```cpp
// private
void RecordStep(VkCommandBuffer commandBuffer);

VkPipeline m_stepPipeline = VK_NULL_HANDLE;
```

**Acceptance:** the soup boils. (Checkpoint 4 asks for more.)

**Transfer:** `m_current` changes while you record, long before the graphics card has
computed anything. Why is that right?

<details>
<summary>Hint 1: around the edge</summary>

`%` does that. But with a negative number its result is undefined in GLSL. So add the size
of the grid first.

</details>

<details>
<summary>Hint 2: eight neighbors</summary>

Two loops from −1 to 1, and `continue` for the cell itself.

</details>

<details>
<summary>Hint 3: the rule in one line</summary>

Alive is a cell with exactly three neighbors, whatever it was, and one with two if it was alive.

</details>

<details>
<summary>Worked solution: <code>LifeStep.comp.glsl</code> and <code>RecordStep</code></summary>

```glsl
#version 450
layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;
layout(set = 0, binding = 0, r32ui) uniform readonly uimage2D cellsIn;
layout(set = 0, binding = 1, r32ui) uniform writeonly uimage2D cellsOut;

void main()
{
    ivec2 cell = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size = imageSize(cellsIn);
    bool inside = all(lessThan(cell, size));
    if (!inside) { return; }

    uint age = imageLoad(cellsIn, cell).r;
    uint neighbours = 0u;
    for (int dy = -1; dy <= 1; ++dy)
    {
        for (int dx = -1; dx <= 1; ++dx)
        {
            if (dx == 0 && dy == 0) { continue; }
            ivec2 neighbour = (cell + ivec2(dx, dy) + size) % size;
            neighbours += imageLoad(cellsIn, neighbour).r > 0u ? 1u : 0u;
        }
    }
    bool alive = neighbours == 3u || (age > 0u && neighbours == 2u);
    uint next = alive ? min(age + 1u, 65535u) : 0u;
    imageStore(cellsOut, cell, uvec4(next));
}
```

```cpp
void LifeDemo::RecordStep(VkCommandBuffer commandBuffer)
{
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_stepPipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipelineLayout,
                            0, 1, &m_sets[m_current], 0, nullptr);
    vkCmdDispatch(commandBuffer, groupCount(GRID_WIDTH, GROUP_SIZE), groupCount(GRID_HEIGHT, GROUP_SIZE), 1);
    computeToComputeBarrier(commandBuffer);

    m_current = 1 - m_current;
    ++m_generation;
}
```

`CreatePipelines` is complete now:

```cpp
InitializationResult LifeDemo::CreatePipelines()
{
    // One layout for all three passes: the one set layout, and 16 bytes of push
    // constants that each shader reads part of.
    const VkPushConstantRange pushRange{
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        .offset     = 0,
        .size       = sizeof(LifeParameters),
    };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &m_setLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    VkPipelineLayout createdPipelineLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_vulkan.device, &layoutInfo, nullptr, &createdPipelineLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for Life.");
    }
    m_pipelineLayout = createdPipelineLayout;

    m_seedPipeline    = createComputePipeline(m_vulkan.device, m_pipelineCache, "Life/LifeSeed.comp.spv", m_pipelineLayout);
    m_stepPipeline    = createComputePipeline(m_vulkan.device, m_pipelineCache, "Life/LifeStep.comp.spv", m_pipelineLayout);
    m_displayPipeline = createComputePipeline(m_vulkan.device, m_pipelineCache, "Life/LifeDisplay.comp.spv", m_pipelineLayout);
    if (m_seedPipeline == VK_NULL_HANDLE || m_stepPipeline == VK_NULL_HANDLE || m_displayPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating a Life compute pipeline failed.");
    }
    return InitializationResult::success();
}
```

`Teardown` gets one line more for it.

**The transfer.** The barriers make the graphics card take the steps in the order in which
you have recorded them. So "the latest image", at this place in the command buffer, is all
that `m_current` has to mean.

</details>

### The panel

You want to stop it, speed it up and start again. A panel is a function beside its data, as
in Chapter 7. It changes `m_settings`, and `Record` acts on them. "Paused" and "Steps per
frame", 1 to 16, say how many times `RecordStep` runs. "Pattern", "Density" and the button
"Reseed" ask for a new first generation. **Write it**, with `beginDemoPanel` from Chapter 9
and its `sliderFloat` for the density.

<details>
<summary>The panel, and <code>Record</code></summary>

`LifeDemo.cpp` includes `"PillowFort/DebugPanels/DemoPanel.h"` and `<imgui.h>`.

```cpp
// In the namespace: it names the demo's types. Record acts on what it changes.
static void drawLifePanel(LifeSettings& settings, uint64_t generation)
{
    if (debug_panels::beginDemoPanel("Life", debug_panels::DemoPanelSlot::BelowFrame))
    {
        ImGui::Text("Generation  %llu", static_cast<unsigned long long>(generation));

        ImGui::SeparatorText("Simulation");
        ImGui::Checkbox("Paused", &settings.paused);
        ImGui::SliderInt("Steps per frame", &settings.stepsPerFrame, 1, 16, "%d", ImGuiSliderFlags_AlwaysClamp);

        ImGui::SeparatorText("Seed");
        settings.reseed |= ImGui::Combo("Pattern", &settings.pattern, "Random soup\0Glider\0");
        settings.reseed |= debug_panels::sliderFloat("Density", &settings.density, 0.05f, 0.95f);
        settings.reseed |= ImGui::Button("Reseed");
    }
    ImGui::End();
}
```

```cpp
void LifeDemo::Update(const FrameInput& /*input*/)
{
    drawLifePanel(m_settings, m_generation);
}
```

```cpp
InitializationResult LifeDemo::Record(const RecordContext& frame)
{
    if (m_settings.stepsPerFrame < 1 || m_settings.stepsPerFrame > 16)
    {
        return InitializationResult::failure("Life steps per frame must be in [1,16].");
    }
    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    const int steps = m_settings.paused ? 0 : m_settings.stepsPerFrame;

    computeToComputeBarrier(commandBuffer);   // the return trip
    if (m_settings.reseed)
    {
        RecordSeed(commandBuffer);
        m_settings.reseed = false;
    }
    for (int step = 0; step < steps; ++step)
    {
        RecordStep(commandBuffer);
    }
    RecordDisplay(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

(The slider can never give a wrong number of steps. `Record` checks it all the same: other
code may set it, and ten thousand steps in one frame look like a graphics card that hangs.)

</details>

### The return trip

The last version of `Record` has a barrier at its beginning, before anything is written.
**Work it out:** you press "Reseed". Which image does the seed write? Who has read it last?
And what would stand between the two without that line?

<details>
<summary>Check your answer</summary>

The current one. The display of the *last frame* has read it, and that frame may still be
running: there are two in flight. Nothing would stand between them. The steps of the last
frame came before its display, and the steps of this one come after the seed. So the seed
could write over the picture that is just being shown.

A write after a read only has to wait. There is nothing to flush, because a read leaves
nothing behind. Every resource that is used in each frame needs this way back.

</details>

**Try it:** take that line out, pause, and press "Reseed". Validation says
`SYNC-HAZARD-WRITE-AFTER-READ`, when the frame is submitted. Put it back.

### Checkpoint 4: it lives

Build, and run `GenerateProjects.bat` before, for the new shader.

- The soup boils at first and then calms down. Orange cells are young, blue ones old. What
  is left are still shapes, short lines that blink, and now and then a glider.
- Choose "Glider", with 16 steps in a frame. It flies down and to the right, leaves the
  window at one edge and comes in at the opposite one.
- **Now take the barrier out of `RecordStep`. Predict** what validation says, and where.
  Then put it back.

<details>
<summary>What it says</summary>

`SYNC-HAZARD-READ-AFTER-WRITE` at a `vkCmdDispatch`: the next step, or the display, reads
what this step has written.

If it says nothing, the second setting is off, and all your silent logs in this chapter
prove nothing.

</details>

---

## 6. Shared memory and `barrier()`

> **Jump:** until now every run of a shader was alone. (Only `fwidth`, if you know it from
> Chapter 15, compares a pixel with its neighbors.) In a workgroup they can work together.
> They have a small, fast memory that is theirs, and they can wait for each other. For that
> GLSL has a word of its own,
> `barrier()`. It is not a pipeline barrier. That one stands between two commands. This one
> stands inside of a shader, and is for one workgroup.

**Work it out:** how many times does the step read the image for one workgroup of 8 × 8
cells? How many *different* cells is that?

<details>
<summary>Check your answer</summary>

64 · 9 = 576 reads. The cells are the 64 and a border around them, so 10 × 10 = 100. The 36
in the middle are read nine times each.

</details>

<a id="ch20-life-step"></a>

### Attempt CH20-life-step: evolve the same grid with fewer image reads

Read each of those 100 cells once. The workgroup loads them together into its shared memory,
and then everybody counts there.

```glsl
const int GROUP = 8;            // the workgroup is GROUP x GROUP cells
const int TILE  = GROUP + 2;    // plus a one-cell border all round

shared uint tile[TILE * TILE];
```

- 64 invocations have 100 cells to load. Who loads which? It should also work for other sizes.
- The tile of a workgroup at the edge of the grid reaches over it. It goes round, as before.
- Nobody may count before all 100 are there. `barrier()` waits until every invocation of the
  workgroup has arrived, and shows each of them what the others have written into shared
  memory.
- **"Every" means every.** Also those without a cell have to arrive. If one of them has
  returned before, the others wait for it. The specification calls that undefined. In
  practice the graphics card hangs, or the last columns and rows of the grid are garbage.

Before you begin, make a picture of what the direct version ends with: start the program and
let the first soup run, with 16 steps in a frame, until nothing moves any more. That takes a
few seconds. Write down whether the number of the generation is even or odd. For what is
left blinks between two pictures, and with 16 steps you only see one of them.

**Acceptance:** Checkpoint 5.

**Transfer:** a blur reads 5 × 5 pixels for each one. How many reads does a workgroup of 8 ×
8 save with a tile?

<details>
<summary>Hint 1: sharing out the work</summary>

Invocation number 5 takes the entries 5, 69, 133, … as long as there are any. The step is
the size of the workgroup.

</details>

<details>
<summary>Hint 2: from the number of an entry to a cell</summary>

The tile begins at `gl_WorkGroupID.xy * GROUP - 1`. Entry `i` is `i % TILE` to the right of
it and `i / TILE` below.

</details>

<details>
<summary>Hint 3: where the question "is there a cell?" goes</summary>

Behind the barrier, and it decides only about the `imageStore`.

</details>

<details>
<summary>Worked solution: the cooperative Life step</summary>

```glsl
// Shaders/Life/LifeStep.comp.glsl
#version 450

const int GROUP = 8;            // the workgroup is GROUP x GROUP cells
const int TILE  = GROUP + 2;    // plus a one-cell border all round

layout(local_size_x = GROUP, local_size_y = GROUP, local_size_z = 1) in;

layout(set = 0, binding = 0, r32ui) uniform readonly  uimage2D cellsIn;
layout(set = 0, binding = 1, r32ui) uniform writeonly uimage2D cellsOut;

// One entry per cell of the tile: the workgroup's 8 x 8 cells and their neighbours.
shared uint tile[TILE * TILE];

void main()
{
    ivec2 size   = imageSize(cellsIn);
    ivec2 corner = ivec2(gl_WorkGroupID.xy) * GROUP - 1;   // the tile's top-left cell

    // 1. Load the tile together: 64 invocations, 100 entries, so some load twice.
    for (int i = int(gl_LocalInvocationIndex); i < TILE * TILE; i += GROUP * GROUP)
    {
        ivec2 cell = corner + ivec2(i % TILE, i / TILE);
        tile[i] = imageLoad(cellsIn, (cell + size) % size).r;   // the grid wraps around
    }

    // Nobody reads the tile until everybody has finished writing it.
    barrier();

    // 2. Count the eight neighbours from shared memory instead of the image.
    ivec2 local      = ivec2(gl_LocalInvocationID.xy) + 1;   // this cell, inside the tile
    uint  age        = tile[local.y * TILE + local.x];
    uint  neighbours = 0u;
    for (int dy = -1; dy <= 1; ++dy)
    {
        for (int dx = -1; dx <= 1; ++dx)
        {
            if (dx == 0 && dy == 0) { continue; }
            neighbours += tile[(local.y + dy) * TILE + (local.x + dx)] > 0u ? 1u : 0u;
        }
    }

    // Conway's rules: born with exactly 3 neighbours, survives with 2 or 3. The
    // value is how many generations the cell has been alive, for the display.
    bool alive = neighbours == 3u || (age > 0u && neighbours == 2u);
    uint next  = alive ? min(age + 1u, 65535u) : 0u;

    // 3. The bounds check comes only now. Invocations past the edge of the grid
    //    still had to help load the tile and reach barrier(); they just do not store.
    ivec2 cell   = ivec2(gl_GlobalInvocationID.xy);
    bool  inside = cell.x < size.x && cell.y < size.y;
    if (inside)
    {
        imageStore(cellsOut, cell, uvec4(next));
    }
}
```

![The 10 by 10 tile of the workgroup in the dispatch's bottom-right corner, workgroup (37, 21), whose tile starts at cell (295, 167). Its 8 by 8 cells run from x 296 to 303 and y 168 to 175, but the grid ends at x 299 and y 169, so only 8 of its 64 invocations store; the rest load and reach barrier() without storing. The one-cell border is the halo, read only as neighbours. Each entry is numbered by its index in tile[]: invocations 0 to 63 load entries 0 to 63, then invocations 0 to 35 load entries 64 to 99. Coordinates past the edge read the wrapped cell: x 300 to 304 read columns 0 to 4, and y 170 to 176 read rows 0 to 6.](images/a-tile-at-the-grids-corner.svg)

This is the last workgroup, where everything comes together: a load in two rounds,
invocations without a cell, and a border that goes round on both sides.

**The transfer.** 64 · 25 = 1,600 reads become 12 · 12 = 144. So 1,456 are saved.

</details>

<details>
<summary>What <code>barrier()</code> does not do, and how much shared memory there is</summary>

It orders shared memory only. If invocations hand something to each other through an image
or a buffer, they need `memoryBarrierImage()` or `memoryBarrierBuffer()` before it, and the
image or buffer has to be declared `coherent`.

It must stand where all invocations of a workgroup pass, in the same order. A `barrier()`
behind an `if` that is true for some of them is a mistake.

100 numbers are 400 bytes. Every device has at least 16 KB.

</details>

### Checkpoint 5: the same picture

Build. The first soup after a start is always the same one, because it always has the
seed 1. So let it run, with 16 steps in a frame, until it is at rest. The picture must be the
same as before, down to the last cell. And the glider still comes round.

(If the generation was even before and is odd now, or the other way round, you see the other
half of the blinking. Set the steps to 1 and back to 16, until it fits.)

If there is a grid of 8 × 8 squares in the picture, a tile is loaded from the wrong place.
If the last four columns and the last two rows are garbage, the picture freezes, or the
program ends with `VK_ERROR_DEVICE_LOST`, somebody did not reach `barrier()`.

**Is it faster?** For so few neighbors, perhaps not. Your graphics card has caches, too.
Chapter 21, section 8 shows how to measure it.

---

## 7. Compute to graphics

Make the window narrow and high. The cells become narrow and high, too. It would be nicer if
they stayed square.

<a id="ch20-fit"></a>

### Attempt CH20-fit: the whole grid in any window

Change `LifeDisplay.comp.glsl`: every cell is a square, the whole grid is visible, as large
as it can be, and in the middle. What is left of the window is black.

**Acceptance:** Checkpoint 6.

**Transfer:** the window is 1500 × 850. How large is a cell, and how wide are the black
margins? And at 1280 × 720?

<details>
<summary>Hint 1: one scale for both directions</summary>

How many pixels can a cell have if the grid must fit across? And if it must fit from top to
bottom? Both must be true.

</details>

<details>
<summary>Hint 2: from a pixel to a cell</summary>

Take away the margin, then divide by the size of a cell. A pixel's middle is at + 0.5.

</details>

<details>
<summary>Hint 3: outside</summary>

Look whether the place is inside of the grid *before* you make whole numbers of it. −0.3
would become 0.

</details>

<details>
<summary>Worked solution: <code>LifeDisplay.comp.glsl</code></summary>

```glsl
// Shaders/Life/LifeDisplay.comp.glsl
#version 450

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout(set = 0, binding = 0, r32ui)   uniform readonly  uimage2D cellsIn;
layout(set = 0, binding = 3, rgba16f) uniform writeonly image2D  sceneImage;

void main()
{
    ivec2 pixel  = ivec2(gl_GlobalInvocationID.xy);
    ivec2 target = imageSize(sceneImage);
    if (pixel.x >= target.x || pixel.y >= target.y) { return; }   // no barrier() here: returning is fine

    // Fit the whole grid in the window with square cells, centred. The window's
    // size changes how big a cell is, never how many there are.
    ivec2 grid   = imageSize(cellsIn);
    float scale  = min(float(target.x) / float(grid.x), float(target.y) / float(grid.y));   // pixels per cell
    vec2  margin = 0.5 * (vec2(target) - vec2(grid) * scale);
    vec2  cell   = (vec2(pixel) + 0.5 - margin) / scale;

    // Linear values: the composite pass is the only sRGB encoder.
    vec3 color = vec3(0.0);                                          // outside the grid
    if (all(greaterThanEqual(cell, vec2(0.0))) && all(lessThan(cell, vec2(grid))))
    {
        uint age = imageLoad(cellsIn, ivec2(cell)).r;
        float older = clamp(float(age) / 32.0, 0.0, 1.0);
        color = (age == 0u) ? vec3(0.01)                                       // dead
                            : mix(vec3(1.0, 0.6, 0.1), vec3(0.1, 0.3, 1.0), older);   // newborn to old
    }
    imageStore(sceneImage, pixel, vec4(color, 1.0));
}
```

**The transfer.** 1500 / 300 = 5 and 850 / 170 = 5: five pixels, and no margin. 1280 / 300 =
4.267 and 720 / 170 = 4.235. The smaller one counts, so the grid is 1270.6 pixels wide, and
there are almost 5 pixels of margin on the left and on the right.

</details>

The colors are linear. The composite pass encodes them, as it does for every demo (Chapter
8, section 4).

### The barriers on the scene image, both directions

`RecordDisplay` has two barriers since checkpoint 2. These are Chapter 4's three questions for both:

| | Before the dispatch | After it (`handBackSceneTarget`) |
| --- | --- | --- |
| Before the barrier | the composite pass of the last frame *read* it: `FRAGMENT_SHADER`, and `NONE`, because a read leaves nothing to flush | the display *wrote* it: `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE` |
| After it | the display writes it: `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE` | the composite pass samples it: `FRAGMENT_SHADER`, `SHADER_SAMPLED_READ` |
| Layout | `UNDEFINED` to `GENERAL` | `GENERAL` to `SHADER_READ_ONLY_OPTIMAL` |

**Work it out:** why may the first one say `UNDEFINED`? And under which name do you know it
since section 5?

<details>
<summary>Check your answers</summary>

`UNDEFINED` throws the old picture away. That is right because the display writes *every*
pixel, also the black ones.

And it is the return trip, this time from graphics to compute.

</details>

Binding 3 is empty until `Resize` has run for the first time, although the sets are there
since `Setup`. That is allowed. A descriptor has to be valid only when a shader runs that
*uses* it.

### When compute feeds the vertex stage

Life hands a picture to a fragment shader. Often it is something else: Chapter 21 computes
where its particles are, and the *vertex* shader reads that.

**Work it out:** a dispatch writes a storage buffer, and a vertex shader reads it. What does
the barrier's second half say? (And if you have done Chapter 19: what if the dispatch writes
the number of instances for an indirect draw?)

<details>
<summary>Check your answers, for all the later chapters</summary>

| Compute wrote... | ...and the draw reads it as | dstStage / dstAccess | Usage it needs |
| --- | --- | --- | --- |
| A storage buffer the vertex shader indexes (`gl_InstanceIndex`) — particles (21), grass (25–27) | a `readonly` storage buffer | `VERTEX_SHADER` / `SHADER_STORAGE_READ` | `STORAGE_BUFFER` |
| Indirect draw or dispatch arguments (21, 26) | the command's parameters | `DRAW_INDIRECT` / `INDIRECT_COMMAND_READ` | `STORAGE_BUFFER \| INDIRECT_BUFFER` |
| An image the vertex shader samples (the ocean's displacement, 29) | a sampled image | `VERTEX_SHADER` / `SHADER_SAMPLED_READ`, layout to `SHADER_READ_ONLY_OPTIMAL` | (image) `STORAGE \| SAMPLED` |

The first half is always `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE`. And each needs its return
trip in the next frame, unless there is one buffer for each frame in flight.

A trap: *vertex buffers* are not read by the vertex shader but before it. If a dispatch
writes one, the stage is `VERTEX_ATTRIBUTE_INPUT`. And a storage buffer in a vertex shader
must be declared `readonly` (Chapter 19, section 3).

</details>

<a id="compute-life-checkpoint"></a>

### Checkpoint 6: square cells

Build, and drag the window into all shapes. The cells stay square, the grid stays in the
middle, and nothing is left over at its edges.

In a window of 1500 × 850 the soup looks like this after 240 generations. The orange
clusters still boil. The small blue blocks have come to rest.

![Life's 300 by 170 grid in a 1500 by 850 window, five pixels a cell, 240 generations after a random seed. Clusters of orange young cells are still changing, and small blue blocks and beehives, whose cells have lived for many generations, sit still between them.](images/20-life.png)

This is Life. If you came only for barriers and shared memory, you could stop here. But most
compute chapters have to *count* something, and tell the CPU.

---

<a id="compute-counting"></a>

# Part 2 — Counting, reading back, and the frame (sections 8–10)

How many cells are alive? How many were born in the last step, and how many died? 51,000
invocations each know a part of the answer.

## 8. Counting: storage buffers, atomics, and subgroups

### A buffer that shaders write

A **storage buffer** is to a uniform buffer what a storage image is to a texture: a shader
can write it, too. This is what it holds here. It joins `LifeTypes.h`, after
`LifeParameters`:

```c
/* The statistics buffer (std430). Zeroed by vkCmdFillBuffer every frame. */
struct LifeStatistics
{
    uint population;         /* cells alive after the frame's last step */
    uint births;             /* cells that came alive in that step */
    uint deaths;             /* cells that died in it */
    uint padding0;
};
```

with an assert beside the other one:

```cpp
    static_assert(sizeof(LifeStatistics) == 16, "LifeStatistics layout drifted.");
```

<details>
<summary>Uniform buffers and storage buffers, side by side</summary>

| | Uniform buffer | Storage buffer |
| --- | --- | --- |
| Shader access | Read only | Read, write, atomics |
| Minimum capacity per binding, Vulkan 1.3 | 16 KiB (`maxUniformBufferRange`) | 128 MiB (`maxStorageBufferRange`) |
| Last member may be an unsized array (`Particle particles[];`) | No | Yes; `particles.length()` is computed from the bound range |
| Default layout | `std140` | `std430` |
| Buffer usage | `UNIFORM_BUFFER_BIT` | `STORAGE_BUFFER_BIT` |
| Typical use | Small per-frame constants every invocation reads | Large arrays, results, counters |

</details>

**Work it out:** a storage buffer has the layout `std430` (Chapter 8, section 8). Four
`uint`s are the same in every layout. But take Chapter 11's vertex, 48 bytes without a gap:
`vec3 position, vec3 normal, vec2 uv, vec4 tangent`, at 0, 12, 24 and 32. If you declare the
same struct in a storage buffer, where does GLSL look for each of them, and how long is the
struct?

<details>
<summary>Check your answer</summary>

A `vec3` begins at a multiple of 16. So `normal` is at 16, `uv` at 32, `tangent` at 48, and
the struct has 64 bytes. A shader that reads Chapter 11's vertices like this gets garbage
for everything but the very first position. Two ways out: declare the buffer as
`float data[]`, and take 12 for each vertex, as Chapter 33 does. Or `layout(scalar)`, which
counts like C++ and needs the feature `scalarBlockLayout`.

</details>

### Atomics

**Work it out:** 51,000 invocations do `population = population + 1`, many at the same
moment. What comes out?

<details>
<summary>Check your answer</summary>

Too little. Two of them read 7, both write 8, and one cell is lost.

</details>

`atomicAdd(statistics.population, 1u)` reads, adds and writes in one piece, so that nobody
gets in between. It also gives back what was there *before*. That is more useful than it
looks: if a thousand invocations call `atomicAdd(count, 1)`, each of them gets another
number, and has a place of its own in a list. Chapter 21 is built on that.

There are also `atomicMin`, `atomicMax`, `atomicAnd`, `atomicOr`, `atomicXor`,
`atomicExchange` and `atomicCompSwap`, for `int` and `uint` in storage buffers and in shared
memory. An image needs the format `R32_UINT` or `R32_SINT` for it.

### Subgroups, a first look

An atomic is right, but not free. Everybody who writes to the same address has to queue.
51,000 invocations at one address is a long queue.

The hardware helps. It does not run the 64 invocations of a workgroup one by one, but in
packs, 32 at a time for example. Such a pack is a **subgroup**. Its members, the *lanes*,
can talk to each other without any memory. `subgroupAdd(x)` gives each of them the sum of
all their `x`. `subgroupElect()` is true for exactly one of them.

**Work it out:** how many atomics does a counter need if first each subgroup of 32 adds up
its own cells, and only one member of it goes to the buffer?

<details>
<summary>Check your answer</summary>

53,504 invocations in packs of 32 are 1,672 instead of 51,000.

</details>

<details>
<summary>How large is a subgroup?</summary>

| | Invocations in a subgroup |
| --- | --- |
| NVIDIA | 32 |
| AMD | 32 or 64 |
| Intel | 8, 16 or 32 |
| lavapipe, on the CPU | 8 |

The driver chooses it for each shader. So never write a number into your code.
`gl_SubgroupSize` knows it.

Every device with Vulkan 1.1 has subgroups in compute shaders, but only with the simplest
functions, `subgroupElect` among them. Sums are the group *arithmetic*, and a device may
lack it. So the demo asks first ([subgroup properties](https://docs.vulkan.org/refpages/latest/refpages/source/VkPhysicalDeviceSubgroupProperties.html#_description)). An algorithm that needs a
certain size can ask for one, with the features `subgroupSizeControl` and
`computeFullSubgroups` ([the rules](https://docs.vulkan.org/spec/latest/chapters/shaders.html#shaders-varying-subgroup-size)). Life does not.

</details>

<a id="ch20-count"></a>

### Attempt CH20-count: alive, born, died

`LifeStep.comp.glsl` gets three extensions, its includes and two declarations. In place of
the empty line after `#version`:

```glsl
#extension GL_GOOGLE_include_directive       : require
#extension GL_KHR_shader_subgroup_basic      : require
#extension GL_KHR_shader_subgroup_arithmetic : require
#include "LifeTypes.h"
```

after the images:

```glsl
layout(set = 0, binding = 2, std430) buffer StatisticsBuffer
{
    LifeStatistics statistics;
};

layout(push_constant) uniform PushConstants
{
    LifeParameters parameters;
};
```

At the end of `main`, count.

- Only if `parameters.countStatistics` is not 0. With 16 steps in a frame only the last one
  has to count.
- Each invocation has three numbers, 0 or 1: is my cell alive now, was it born, did it die?
- Those without a cell have three zeros. They take part all the same.
- Add up within the subgroup, and let one member add the three sums to the buffer.

**Acceptance:** Checkpoint 8.

**Transfer:** the sum stands inside of `if (inside)`, and `subgroupElect()` outside. What
can go wrong at the edge of the grid?

<details>
<summary>Hint 1: three sums at once</summary>

`subgroupAdd` takes vectors. One `uvec3` is enough.

</details>

<details>
<summary>Hint 2: born and died</summary>

`age` is what the cell was before, and `next` what it is now.

</details>

<details>
<summary>Hint 3: who takes part</summary>

A subgroup function works for those who reach it together. A push constant is the same for
all, so an `if` with it separates nobody.

</details>

<details>
<summary>Worked solution: the count</summary>

```glsl
    // 4. Statistics, on the frame's last step only. A push constant is the same for
    //    every invocation, so this branch is uniform and every lane reaches subgroupAdd.
    if (parameters.countStatistics != 0u)
    {
        uvec3 mine = uvec3(0u);
        if (inside)
        {
            mine.x = next > 0u ? 1u : 0u;                  // alive
            mine.y = (age == 0u && next > 0u) ? 1u : 0u;   // born
            mine.z = (age > 0u && next == 0u) ? 1u : 0u;   // died
        }
        uvec3 total = subgroupAdd(mine);   // every lane gets the subgroup's sum
        if (subgroupElect())               // and exactly one lane writes it
        {
            atomicAdd(statistics.population, total.x);
            atomicAdd(statistics.births,     total.y);
            atomicAdd(statistics.deaths,     total.z);
        }
    }
}
```

**The transfer.** The one who is chosen may be one without a cell. It has not taken part in
the sum, so it has none to write. A subgroup function sees only those that are there when it
is called. Keep everybody together, and give zeros to those who have nothing to say.

</details>

### The buffer, and its zeros

```cpp
// private: RecordStep gets a second parameter
void RecordStep(VkCommandBuffer commandBuffer, bool countStatistics);
InitializationResult CreateBuffers();
void RecordClearStatistics(VkCommandBuffer commandBuffer);

vulkan_graphics::AllocatedBuffer m_statistics;
```

Only the graphics card touches this buffer, so it is device-local. It is used in three ways:
by the atomics, by a command that fills it with zeros, and by a copy in section 9:

```cpp
InitializationResult LifeDemo::CreateBuffers()
{
    // Section 8. Device-local: only the GPU touches it. STORAGE for the atomics,
    // TRANSFER_DST for vkCmdFillBuffer, TRANSFER_SRC for the readback copy.
    m_statistics = createBuffer(m_vulkan, sizeof(LifeStatistics),
                                VK_BUFFER_USAGE_STORAGE_BUFFER_BIT
                                    | VK_BUFFER_USAGE_TRANSFER_DST_BIT
                                    | VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                                false);
    if (m_statistics.buffer == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the Life statistics buffer failed.");
    }

    // section 9 goes on here
    return InitializationResult::success();
}
```

It gets binding 2. In `CreateDescriptors`, between 1 and 3:

```cpp
        { .binding         = 2,   // statistics
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT },
```

in the loop over the sets, before `writes`:

```cpp
        const VkDescriptorBufferInfo statistics{
            .buffer = m_statistics.buffer,
            .offset = 0,
            .range  = sizeof(LifeStatistics),
        };
```

and as a third entry of `writes`, so that `vkUpdateDescriptorSets` writes 3:

```cpp
            { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
              .dstSet          = m_sets[i],
              .dstBinding      = 2,
              .descriptorCount = 1,
              .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
              .pBufferInfo     = &statistics },
```

A counter only ever grows. So each frame that counts has to begin with zeros.
`vkCmdFillBuffer` writes one number into a whole buffer. For barriers it counts as a
**clear**: stage `CLEAR`, access `TRANSFER_WRITE`.

**Work it out:** what came before the fill, in the last frame, and what comes after it, in
this one? Which two barriers does it need?

<details>
<summary>Check your answer</summary>

Before it, the atomics of the last frame wrote the buffer, and section 9's copy read it.
After it, this frame's atomics read *and* write it, because an atomic is both.

```cpp
void LifeDemo::RecordClearStatistics(VkCommandBuffer commandBuffer)
{
    // The return trip for the buffer: last frame's atomics wrote it and its readback copy read it.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_COPY_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    vkCmdFillBuffer(commandBuffer, m_statistics.buffer, 0, sizeof(LifeStatistics), 0);
    // The zeros, before this frame's atomics read and write them.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
}
```

</details>

`RecordStep` gets its second parameter and hands it to the shader:

```cpp
void LifeDemo::RecordStep(VkCommandBuffer commandBuffer, bool countStatistics)
{
    const LifeParameters parameters{
        .countStatistics = countStatistics ? 1u : 0u,
    };
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_stepPipeline);
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT,
                       0, sizeof(parameters), &parameters);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipelineLayout,
                            0, 1, &m_sets[m_current], 0, nullptr);
    vkCmdDispatch(commandBuffer, groupCount(GRID_WIDTH, GROUP_SIZE), groupCount(GRID_HEIGHT, GROUP_SIZE), 1);

    // Section 5: the next step reads what this one wrote, and overwrites what it read.
    computeToComputeBarrier(commandBuffer);

    m_current = 1 - m_current;
    ++m_generation;
}
```

And `Setup` asks whether the device can add up in a subgroup. At file scope:

```cpp
// File scope, above the namespace block. Section 8: subgroupAdd needs the
// arithmetic subgroup operations in the compute stage. Vulkan's baseline
// guarantees only the basic operations, so ask for this additional capability.
static VkPhysicalDeviceSubgroupProperties querySubgroupProperties(VkPhysicalDevice physicalDevice)
{
    VkPhysicalDeviceSubgroupProperties subgroup{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES,
    };
    VkPhysicalDeviceProperties2 properties{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
        .pNext = &subgroup,
    };
    vkGetPhysicalDeviceProperties2(physicalDevice, &properties);
    subgroup.pNext = nullptr;
    return subgroup;
}
```

In `Setup`, before anything is made (it includes `Log.h` and `<format>`):

```cpp
    const VkPhysicalDeviceSubgroupProperties subgroup = querySubgroupProperties(m_vulkan.physicalDevice);
    if ((subgroup.supportedStages & VK_SHADER_STAGE_COMPUTE_BIT) == 0 ||
        (subgroup.supportedOperations & VK_SUBGROUP_FEATURE_ARITHMETIC_BIT) == 0)
    {
        return InitializationResult::failure("Life needs subgroup arithmetic in compute shaders.");
    }
    Log::info(std::format("Life: subgroup size {}", subgroup.subgroupSize).c_str());
```

and between the images and the descriptors:

```cpp
    if (auto result = CreateBuffers(); !result)     { return result; }   // sections 8 and 9
```

`Record` clears the counts before the seed, and lets the last step count:

```cpp
// LifeDemo::Record: before the question whether to seed (section 8).
    if (steps > 0) { RecordClearStatistics(commandBuffer); }

// and in the loop
        RecordStep(commandBuffer, step == steps - 1);   // only the last one counts
```

And in `Teardown`, before the cell images: `destroyBuffer(m_vulkan, m_statistics);`

<details>
<summary>One number in two languages</summary>

`GROUP_SIZE` in C++ and `local_size` in GLSL are the same 8, written twice. Chapter 21
writes it once, as a `#define` in the header that both languages read. Or the shader takes
the size from constants that the pipeline sets, with `layout(local_size_x_id = 0,
local_size_y_id = 1) in;`. That is what the last parameter of `createComputePipeline` is
for.

</details>

### Checkpoint 7: nothing to see

Build. The picture is the same, and validation is silent. It watches the two barriers around
the fill now. The numbers are there, but only on the graphics card.

---

## 9. Reading results back without stalling

> **Jump:** until now all data went one way, from the CPU to the graphics card. Now the CPU
> wants to know something. But the graphics card is a frame or two behind. The number of
> *this* frame does not exist yet when you record the next one. A number that comes back is
> always one from the past. The only question is how old it is.

**Work it out:** the simplest way is to copy the numbers into memory that the CPU can read,
submit, wait for the fence, and read. What is wrong with that?

<details>
<summary>Check your answer</summary>

The CPU waits until the graphics card is done with the frame. Then the graphics card waits
until the CPU has recorded the next one. They take turns, and two frames in flight are gone.

</details>

**What to do instead** you have already. Make one buffer for each frame in flight. Each
frame copies into its own. When its turn comes again, `drawFrame` has waited for its fence
anyway, before it calls `Record`. So the numbers are there, and nobody waited for them. They
are two frames old. For a panel that does not matter.

### Memory that the CPU reads

`createBuffer` gives you memory for *writing*. Reading from it works and is terribly slow,
because the CPU keeps nothing of it in its cache: every single read goes all the way to the
memory. Memory for reading is of another type, and may have to be told that something has
changed. Every chapter that reads back needs it, so there are two more functions in
`VulkanResources`:

```cpp
// Chapter 20 section 9. The CPU reads it: a copy destination in memory chosen for
// reading, mapped for its whole life. One per frame in flight.
AllocatedBuffer createReadbackBuffer(VulkanContext& context, VkDeviceSize size);

// Chapter 20 section 9. Only after the fence of the frame that wrote it: makes the
// GPU's writes visible to the CPU's caches, then copies `size` bytes out.
// Failure leaves the destination unchanged; a zero-size read is a no-op success.
[[nodiscard]] InitializationResult readBuffer(VulkanContext& context, const AllocatedBuffer& buffer,
                                               void* destination, VkDeviceSize size);
```

<details>
<summary><code>createReadbackBuffer</code> and <code>readBuffer</code></summary>

After `destroyBuffer`:

```cpp
AllocatedBuffer createReadbackBuffer(VulkanContext& context, VkDeviceSize size)
{
    const VkBufferCreateInfo bufferInfo{
        .sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size        = size,
        .usage       = VK_BUFFER_USAGE_TRANSFER_DST_BIT,   // filled by vkCmdCopyBuffer
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };

    // RANDOM, not createBuffer's SEQUENTIAL_WRITE: the CPU reads this, and VMA then
    // prefers HOST_CACHED memory. Write-combined memory is fine to write and very
    // slow to read.
    const VmaAllocationCreateInfo allocationInfo{
        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO,
    };

    AllocatedBuffer result{ .size = size };
    VmaAllocationInfo detail{};
    if (vmaCreateBuffer(context.allocator, &bufferInfo, &allocationInfo,
                        &result.buffer, &result.allocation, &detail) != VK_SUCCESS)
    {
        Log::error("vmaCreateBuffer failed for a readback buffer.");
        return {};
    }
    result.mapped = detail.pMappedData;
    return result;
}

InitializationResult readBuffer(VulkanContext& context, const AllocatedBuffer& buffer,
                                 void* destination, VkDeviceSize size)
{
    if (size == 0) { return InitializationResult::success(); }
    if (context.allocator == VK_NULL_HANDLE || buffer.buffer == VK_NULL_HANDLE
        || buffer.allocation == VK_NULL_HANDLE || buffer.mapped == nullptr
        || destination == nullptr || size > buffer.size)
    {
        return InitializationResult::failure("readBuffer: invalid readback buffer, destination, or range.");
    }
    // HOST_CACHED memory need not be HOST_COHERENT. Invalidating is what makes the
    // GPU's writes visible to the CPU there, and it is a no-op where it is coherent.
    const VkResult invalidated = vmaInvalidateAllocation(context.allocator, buffer.allocation, 0, size);
    if (invalidated != VK_SUCCESS) { return vulkanFailure("vmaInvalidateAllocation for readBuffer", invalidated); }
    std::memcpy(destination, buffer.mapped, static_cast<size_t>(size));
    return InitializationResult::success();
}
```

`HOST_ACCESS_RANDOM` asks for memory that the CPU caches. Then its cache can hold old
values. `vmaInvalidateAllocation` throws them away. Where that is not needed, it does
nothing.

</details>

### The copy

```cpp
// private
void RecordReadback(VkCommandBuffer commandBuffer, uint32_t frameIndex);
void ReadStatistics(uint32_t frameIndex);

std::array<vulkan_graphics::AllocatedBuffer, vulkan_graphics::FRAMES_IN_FLIGHT> m_readback;
std::array<bool, vulkan_graphics::FRAMES_IN_FLIGHT>                              m_readbackPending{};
LifeStatistics                                                                   m_latest{};   // the newest numbers that came back
```

`CreateBuffers` makes the readback buffers, one for each frame in flight:

```cpp
    // Section 9. One per frame in flight, so a copy never lands in a buffer the
    // CPU may be reading.
    for (AllocatedBuffer& readback : m_readback)
    {
        readback = createReadbackBuffer(m_vulkan, sizeof(LifeStatistics));
        if (readback.buffer == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating a Life readback buffer failed.");
        }
    }
    return InitializationResult::success();
}
```

and at the end of `Setup` nothing is on its way yet: `m_readbackPending.fill(false);`

**Write two functions:**

- `RecordReadback`, after the last step: copy the counts into this frame's buffer, with a
  barrier on either side, and note in `m_readbackPending` that something is on its way.
- `ReadStatistics`, at the very beginning of `Record`: if something is on its way in this
  frame's buffer, take it over into `m_latest`.

**Work it out** before you write the barriers: what comes after the copy? The CPU, and it
has waited for the fence. Is that enough?

<details>
<summary>Check your answer, and the two functions</summary>

No. The fence says that the copy is *done*. It does not say that the CPU can see it. That
takes a barrier whose second half is `HOST`, `HOST_READ`. Most programs work without it, and
that is why it is forgotten so often.

```cpp
void LifeDemo::RecordReadback(VkCommandBuffer commandBuffer, uint32_t frameIndex)
{
    // The atomics' writes, before the copy reads the counters.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
    const VkBufferCopy region{ .size = sizeof(LifeStatistics) };
    vkCmdCopyBuffer(commandBuffer, m_statistics.buffer, m_readback[frameIndex].buffer, 1, &region);
    // The copy's writes, visible to the CPU once this frame's fence has signalled.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    m_readbackPending[frameIndex] = true;
}
```

```cpp
void LifeDemo::ReadStatistics(uint32_t frameIndex)
{
    // This slot's fence has been waited on, so the copy recorded the last time
    // this slot was used has landed. Read it once, then forget it.
    if (m_readbackPending[frameIndex])
    {
        LifeStatistics latest{};
        if (auto result = readBuffer(m_vulkan, m_readback[frameIndex], &latest, sizeof(latest)); !result)
        {
            Log::error(result.message());
            return;
        }
        m_latest = latest;
        m_readbackPending[frameIndex] = false;
    }
}
```

</details>

**Two more questions:**

1. Why does `ReadStatistics` stand in `Record`, and not in `Update`, where the panel is drawn?
2. What is `m_readbackPending` for? Think of a program that is paused.

<details>
<summary>Check your answers</summary>

1. `Update` runs *before* `drawFrame` waits for the fence. The copy could still be writing.
2. A paused frame does not count and does not copy. Without the note you would read the
   buffer of two frames ago again, and then the other one, and the numbers on the panel
   would jump back and forth between two generations.

</details>

### The numbers on the panel

`drawLifePanel` gets `const LifeStatistics& statistics` as a second parameter, and four
lines below the generation. `Update` hands `m_latest` over. (The generation on the panel is
the newest one. The counts belong to one that is two frames older, and the last line says
so.)

<details>
<summary>Both, whole</summary>

```cpp
// Edits the settings and shows the statistics; Record acts on both.
// Inside the namespace because it names the demo's types; static because only
// this file calls it.
static void drawLifePanel(LifeSettings& settings, const LifeStatistics& statistics, uint64_t generation)
{
    if (debug_panels::beginDemoPanel("Life", debug_panels::DemoPanelSlot::BelowFrame))
    {
        ImGui::Text("Generation  %llu", static_cast<unsigned long long>(generation));
        ImGui::Text("Population  %u", statistics.population);
        ImGui::Text("Births      %u", statistics.births);
        ImGui::Text("Deaths      %u", statistics.deaths);
        ImGui::TextDisabled("Counted on the GPU, read back %u frames later.", FRAMES_IN_FLIGHT);

        ImGui::SeparatorText("Simulation");
        ImGui::Checkbox("Paused", &settings.paused);
        ImGui::SliderInt("Steps per frame", &settings.stepsPerFrame, 1, 16, "%d", ImGuiSliderFlags_AlwaysClamp);

        ImGui::SeparatorText("Seed");
        settings.reseed |= ImGui::Combo("Pattern", &settings.pattern, "Random soup\0Glider\0");
        settings.reseed |= debug_panels::sliderFloat("Density", &settings.density, 0.05f, 0.95f);
        settings.reseed |= ImGui::Button("Reseed");
    }
    ImGui::End();
}
```

```cpp
void LifeDemo::Update(const FrameInput& /*input*/)
{
    drawLifePanel(m_settings, m_latest, m_generation);
}
```

</details>

`Record` reads at its beginning, and copies after the last step. This is all of it now:

```cpp
InitializationResult LifeDemo::Record(const RecordContext& frame)
{
    if (m_settings.stepsPerFrame < 1 || m_settings.stepsPerFrame > 16)
    {
        return InitializationResult::failure("Life steps per frame must be in [1,16].");
    }
    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    ReadStatistics(frame.frameIndex);                     // section 9: what this slot copied last time

    const int  steps = m_settings.paused ? 0 : m_settings.stepsPerFrame;
    const bool count = steps > 0;

    // Section 5: the return trip. Last frame's display may still be reading the
    // cells; this frame's first dispatch must not write them before it finishes.
    computeToComputeBarrier(commandBuffer);

    if (count) { RecordClearStatistics(commandBuffer); }  // section 8
    if (m_settings.reseed)                                 // section 4
    {
        RecordSeed(commandBuffer);
        m_settings.reseed = false;
    }
    for (int step = 0; step < steps; ++step)
    {
        RecordStep(commandBuffer, step == steps - 1);      // sections 5, 6 and 8; only the last one counts
    }
    if (count) { RecordReadback(commandBuffer, frame.frameIndex); }   // section 9
    RecordDisplay(commandBuffer, frame.targets);                       // section 7
    return InitializationResult::success();
}
```

and `Teardown` takes back the new buffers.

<details>
<summary><code>Setup</code> and <code>Teardown</code>, whole</summary>

```cpp
InitializationResult LifeDemo::Setup(const DemoContext& context)
{
    m_vulkan        = context.vulkan;
    m_pipelineCache = context.pipelineCache;

    const VkPhysicalDeviceSubgroupProperties subgroup = querySubgroupProperties(m_vulkan.physicalDevice);
    if ((subgroup.supportedStages & VK_SHADER_STAGE_COMPUTE_BIT) == 0 ||
        (subgroup.supportedOperations & VK_SUBGROUP_FEATURE_ARITHMETIC_BIT) == 0)
    {
        return InitializationResult::failure("Life needs subgroup arithmetic in compute shaders.");
    }
    Log::info(std::format("Life: subgroup size {}", subgroup.subgroupSize).c_str());

    if (auto result = CreateCellImages(); !result)  { return result; }   // section 4
    if (auto result = CreateBuffers(); !result)     { return result; }   // sections 8 and 9
    if (auto result = CreateDescriptors(); !result) { return result; }   // section 4
    if (auto result = CreatePipelines(); !result)   { return result; }   // section 2

    // The cell images hold nothing yet, so the first Record must seed them, whatever
    // the settings say. Nothing has been copied into a readback buffer either.
    m_current         = 0;
    m_settings.reseed = true;
    m_readbackPending.fill(false);
    return InitializationResult::success();
}
```

```cpp
void LifeDemo::Teardown()
{
    // Vulkan's destroy calls accept null handles, so a partial Setup is safe too.
    vkDestroyPipeline(m_vulkan.device, m_displayPipeline, nullptr);
    vkDestroyPipeline(m_vulkan.device, m_stepPipeline, nullptr);
    vkDestroyPipeline(m_vulkan.device, m_seedPipeline, nullptr);
    vkDestroyPipelineLayout(m_vulkan.device, m_pipelineLayout, nullptr);
    vkDestroyDescriptorPool(m_vulkan.device, m_descriptorPool, nullptr);   // frees both sets
    vkDestroyDescriptorSetLayout(m_vulkan.device, m_setLayout, nullptr);

    for (AllocatedBuffer& readback : m_readback)
    {
        destroyBuffer(m_vulkan, readback);
    }
    destroyBuffer(m_vulkan, m_statistics);

    for (AllocatedImage& cells : m_cells)
    {
        destroyImage(m_vulkan, cells);   // null handles: no-op
    }

    m_displayPipeline = m_stepPipeline = m_seedPipeline = VK_NULL_HANDLE;
    m_pipelineLayout  = VK_NULL_HANDLE;
    m_descriptorPool  = VK_NULL_HANDLE;
    m_setLayout       = VK_NULL_HANDLE;
    m_sets            = {};
}
```

</details>

### Checkpoint 8: five cells

Build, and choose "Glider", with 16 steps in a frame. The population is **5**, and it stays
5, across every edge. In each generation two cells are born and two die.

Then start the program again and leave the first soup alone. These numbers have been
computed on the CPU, with the same rule and the hash of CH20-seed's solution. If your shader
mixes index and seed like that one, yours must be the same:

| | Seed 1, the first soup after a start | Seed 2, after one "Reseed" |
| --- | --- | --- |
| At rest after | 1,421 generations | 2,548 generations |
| Then alive | 1,369 and 1,371 in turn | 1,395 |

(With a density of 0.3. Nothing may have reseeded it before.)

**Work it out:** with one step in a frame, the first soup's number flickers between 1,369
and 1,371 when it is at rest. With 16 steps it stands still. Why?

<details>
<summary>Check your answer</summary>

What is left blinks with a period of two generations. With 16 steps you see every sixteenth
generation, and 16 is even: always the same one of the two.

</details>

---

## 10. The frame, in order

Read `Record` once more from top to bottom. It is the whole chapter:

1. take the numbers that this frame's buffer has brought back,
2. wait for the last frame's display (the return trip),
3. put the counters to zero,
4. seed, if somebody asked for it,
5. step, and let the last one count,
6. copy the counts,
7. display, and hand the picture back.

**Work it out:** each write in this list has a barrier before the next one who reads or
overwrites it. Find them all. How many stand in `Record` itself, and how many in the
functions that it calls?

<details>
<summary>Check your answer</summary>

In `Record` itself stands one, the return trip. `RecordClearStatistics` has two, around the
fill. `RecordSeed` and `RecordStep` end with one each. `RecordReadback` has two, around the
copy. `RecordDisplay` has two, on the scene's image. Every function leaves its results ready
for the next one. That is a habit worth keeping.

</details>

One thing is *not* in the list: nobody waits for the swapchain. The frame's submit waits for
`imageAvailable` only at the stage `COLOR_ATTACHMENT_OUTPUT` (Chapter 4, section 4), and
none of this runs there. So the graphics card can compute the whole generation while the
last picture is still on the screen.

---

## When it does not work

| What you see | Where to look |
| --- | --- |
| The last columns or rows never change | `count / groupSize` instead of `groupCount` |
| Holes in the soup, or another soup for the same seed | A barrier is missing: between two steps, or before the display |
| The picture is black, with or without a message about a format | The name of the format in the shader: `r32ui`, `rgba16f` |
| A pattern of 8 × 8 squares | Section 6: the tile begins at the wrong cell |
| Garbage in the last four columns and the last two rows, or a frozen picture | Section 6: an invocation without a cell returned before the `barrier()` |
| The population is too large, or grows and grows | The counters are not cleared, or every step counts, or invocations without a cell count as well |
| The population is 0, and the grid is alive | The numbers are read too early, in `Update`, or `m_readbackPending` is never set |
| `Setup` says that subgroup arithmetic is missing | Then use one `atomicAdd` for each invocation, without `subgroupAdd` |

---

## Exit check

- [ ] Build, and choose **Life (compute)**, under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses).
      The log names the size of a subgroup.
- [ ] The glider has a population of exactly 5, with as many births as deaths, across all edges.
- [ ] The first soup comes to rest at the numbers of checkpoint 8.
- [ ] Pause, and press "Reseed" several times with "Random soup": there is a new soup each
      time, and between them everything stands still.
- [ ] Change the size of the window, change to another demo and back, close the program:
      validation stays silent.
- [ ] Without the barrier in `RecordStep` validation says `SYNC-HAZARD-READ-AFTER-WRITE`.
      Put it back.

Optional, before 21: [Chapter 59](59-Exposure-That-Adapts.md) turns this chapter's tools on the finished picture. Its
[second page](ExposureThatAdaptsTheMeter.md) counts every pixel by its brightness, in shared memory, and lets the result
set the exposure without a visit to the CPU. Read its first page before it, if you have not
yet.

Optional, too, and in any order with it: in [Chapter 61](61-Bloom.md) a lamp begins to shine, with a chain of small
render passes. It comes back to 21.

Next: [21 — GPU Particles](21-GPU-Particles.md)
