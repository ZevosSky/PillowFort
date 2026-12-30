# 59 — Exposure That Adapts, page 2: the meter

**Chapter 59's pages:** [1. Sections 1 to 3 — A gentler curve](59-Exposure-That-Adapts.md) · **2. Sections 4 to 8 — The meter**.

Page 1 changed how a bright picture is shown. How bright it is shown is still a slider: Chapter 16's test room wants -1
stop, another scene wants +1, and someone has to drag it. A camera measures the scene and sets itself. This page builds
that: a compute pass counts how bright the finished picture is, a second one turns the count into one exposure value, and
the composite multiplies by it. You see each stage on screen before the next one is typed: first live bars, then the
number the bars ask for, and only then a picture that follows it.

**Read after:** [Chapter 20](20-Compute-Fundamentals.md), with its exit check passed, and
[page 1](59-Exposure-That-Adapts.md). When you finish, go on to [21 — GPU Particles](21-GPU-Particles.md).

**Prerequisites:**

- [Page 1](59-Exposure-That-Adapts.md), both its sections of code: `mode` carries switches, and the composite includes
  `SharedShaderTypes.h`.
- [Chapter 20](20-Compute-Fundamentals.md): `createComputePipeline` and `groupCount`
  ([sections 2](20-Compute-Fundamentals.md#2-the-compute-pipeline) and
  [3](20-Compute-Fundamentals.md#3-the-execution-model-and-the-first-shader)), `createDescriptorSets`
  ([4](20-Compute-Fundamentals.md#4-storage-images)), `computeToComputeBarrier` and what sync validation can see
  ([5](20-Compute-Fundamentals.md#5-barriers-between-dispatches)), shared memory and `barrier()`
  ([6](20-Compute-Fundamentals.md#6-shared-memory-and-barrier)), storage buffers and atomics
  ([8](20-Compute-Fundamentals.md#8-counting-storage-buffers-atomics-and-subgroups)), and the readback
  ([9](20-Compute-Fundamentals.md#9-reading-results-back-without-stalling)).
- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer) and its
  [appendix](04-Commands-And-Synchronization.md#appendix-barriers-the-later-chapters-add): a barrier's three questions.
- [Chapter 19, section 4](19-Instancing-And-Indirect.md#4-one-vertex-buffer-for-every-mesh): `memoryBarrier`. Its arguments are the source's
  stage and access, then the destination's.
- [Chapter 9, section 4](09-Demo-Harness.md#4-the-scene-part-chapter-8s-contract-now-across-a-boundary):
  `handBackSceneTarget`, the last barrier of every demo's frame.
- [Chapter 8, sections 6](08-Resources-And-Descriptors.md#6-descriptor-sets) and
  [8](08-Resources-And-Descriptors.md#8-one-layout-two-languages): the composite's descriptor set, and one header for two
  languages.
- [Chapter 5, section 2](05-First-Frame.md#2-what-main-hands-the-renderer): `FrameRequest`.
- [Chapter 9, sections 7](09-Demo-Harness.md#7-sandboxgame-the-list-the-picker-and-the-loop) and
  [8](09-Demo-Harness.md#8-the-second-demo): the frame's time step, and the Gradient demo.
- [Chapter 16](16-Lights.md): the test room, and a light's **Visible** box in the Scene panel.

## Where this page's code goes

| File | What sections 4 to 7 do there |
| --- | --- |
| **New:** `Shaders/Include/ExposureMath.h` | Section 4: stops and bars. Section 5: the meter's buffer. Section 6: the average. Section 7: the settling |
| **New:** `Shaders/Exposure/LuminanceHistogram.comp.glsl` | Section 5: the count |
| **New:** `Shaders/Exposure/ExposureMeter.comp.glsl` | Section 6: from bars to one number. Section 7: from the last value to the next |
| **New:** `Source/PillowFort/VulkanGraphics/ExposureMeter.h`, `ExposureMeter.cpp` | Section 5: the class that owns the buffer, the passes and their barriers. Sections 6 and 7 add to it |
| `Source/PillowFort/VulkanGraphics/ToneMapping.h`, `ToneMapping.cpp` | Sections 5 to 7: the meter's switches and its part of the panel |
| `Source/PillowFort/VulkanGraphics/VulkanRenderer.h`, `VulkanRenderer.cpp` | Section 5: owning the meter and recording it. Section 7: the composite reads its value |
| `Shaders/Composite/Composite.frag.glsl`, `Shaders/Include/SharedShaderTypes.h` | Section 7: a switch, the meter's buffer, and the line that uses it |
| `Source/PillowFort/VulkanGraphics/FrameRequest.h`, `Source/SandboxGame/Main.cpp` | Section 5: the panel gets the meter's numbers. Section 7: the renderer gets the frame's time |
| `premake5.lua`, `Tests/TutorialHarness/ExposureMeterTests.cpp` | Section 4: the supplied test. Sections 6 and 7 raise its stage |

Sections 4, 5 and 6 add files, so each runs `GenerateProjects.bat --tutorial-tests` again.

## 4. What "bright" means to a meter

A meter answers one question: how far is this picture from middle grey? That is the 18 % grey photographers set their
light meters by, and 0.18 comes out near the middle of what a screen can show: 118 of 255 under Raw. The distance is
counted in stops, because that is what an exposure is made of: a picture two stops under grey needs two stops more.

$$ \text{stops} = \log_2 \frac{L}{0.18} $$

L is the pixel's luminance, how bright the eye finds it, as one number: 0.2126 of its red, 0.7152 of its green and
0.0722 of its blue. Green counts most because the eye sees it best. Grey is 0 stops, twice as bright is +1, half as
bright is -1.

Predict first. A picture is half grey, at 0.18, and half lamp, a hundred times brighter, at 18. How many stops above
grey is it on average? There are two ways to work it out, and they disagree. You can average the light and then take
stops, or take stops and then average those.

<details>
<summary>Check your answer</summary>

The average light is 9.09, which is 5.7 stops above grey. The average of the stops is half of 6.6, or 3.3. The first
way, the lamp decides everything and the grey half goes black. The second way both halves have a say.

</details>

A meter averages stops.

**Bars.** For an average alone, a sum would do. But section 6 leaves out the darkest and the brightest pixels before it
averages, and for that the meter has to know how many pixels there are at each brightness. Sorting two million pixels
every frame would tell it, at far too high a price. Counting them into bars, each holding the pixels of about one
brightness, tells it nearly as well. This meter has 128 bars, each an eighth of a stop wide, with grey in the middle of
bar 64. That covers 8 stops below grey to 8 above, and what falls outside goes to the bar at the end.

> **Jump:** from pixels to a count of pixels. After this section nothing in the meter knows where on the screen a pixel
> was. Keep in mind what that costs: a lamp in the middle and a lamp in the corner count the same.

**This is `Shaders/Include/ExposureMath.h`.** The arithmetic is needed in three places, two shaders and the panel, and a
CPU test should be able to check it. So it is one text that both languages compile, as Chapter 8, section 8 did for
structs, only now with functions in it. In C++ they are `inline` and borrow `clamp`, `max` and `log2` from GLM and the
standard library; in GLSL those are built in.

```c
/* Shaders/Include/ExposureMath.h - Chapter 59: what "bright" means to the exposure meter, one text for GLSL and C++.
   Brightness in stops from grey, the bar a pixel is counted in, the average of a range of bars, and one frame's step
   toward a new exposure. */
#ifndef PF_EXPOSURE_MATH_H
#define PF_EXPOSURE_MATH_H

#include "SharedShaderTypes.h"   /* uint */

#define EXPOSURE_GREY          0.18f   /* middle grey: 0 stops, the centre of bar 64 */
#define EXPOSURE_BAR_COUNT     128     /* section 5 says why 128 */
#define EXPOSURE_BARS_PER_STOP 8.0f    /* a bar is an eighth of a stop wide */

#ifdef __cplusplus
    #include <cmath>
    #include <glm/common.hpp>
    #define PF_EXPOSURE_FUNCTION inline
    namespace pf::shared {
    using glm::clamp;
    using glm::max;
    using glm::min;
    using std::exp;
    using std::log2;
#else
    #define PF_EXPOSURE_FUNCTION
#endif

PF_EXPOSURE_FUNCTION float stopsFromLuminance(float luminance)
{
    return log2(max(luminance, 1.0e-6f) / EXPOSURE_GREY);   /* black has no logarithm: it goes to the darkest bar */
}

/* The bar whose centre is nearest. The last min keeps the index inside the array whatever a broken pixel, a NaN, gave. */
PF_EXPOSURE_FUNCTION uint barFromStops(float stops)
{
    const float bar = stops * EXPOSURE_BARS_PER_STOP + 64.5f;
    return min(uint(clamp(bar, 0.0f, 127.0f)), 127u);
}

PF_EXPOSURE_FUNCTION float stopsFromBar(uint bar)
{
    return (float(bar) - 64.0f) / EXPOSURE_BARS_PER_STOP;
}

#ifdef __cplusplus
    } // namespace pf::shared
#endif

#endif
```

Three details:

- **`max(luminance, 1.0e-6f)`.** Black has no logarithm. It goes to the darkest bar, which is where it belongs.
- **`+ 64.5f`.** 64 puts grey in bar 64, and the half rounds to the nearest bar instead of the one below. So between -8
  and +7.9 stops no pixel is more than half a bar, a sixteenth of a stop, from the centre of its own.
- **The last `min`.** A shader somewhere else can write a NaN into the scene. A NaN goes through `max` and `clamp`
  however it likes, and turned into an integer it can be anything. The bar is about to be an index into memory, so the
  final `min` works on the integer.

**The supplied test.** `TutorialExposureMeterTests` calls these functions on the CPU and makes no device. In
`premake5.lua`, directly under the line `if _OPTIONS["tutorial-tests"] then`, add:

```lua
    project "TutorialExposureMeterTests"   -- Chapter 59: the exposure meter's arithmetic, on the CPU, one stage per section
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/ExposureMeterTests.cpp" }
```

The file is `Tests/TutorialHarness/ExposureMeterTests.cpp`. It is on the `start` branch at stage 0, where it needs none
of this page's code. Near its top, set the stage to 1:

```cpp
#define PF_TEST_STAGE 1   // raised in sections 4, 6 and 7 of Chapter 59
```

Generate, build the test and run it. `--tutorial-tests` puts the test projects into the solution; a plain
`GenerateProjects.bat` leaves them out. A check that fails prints a line that starts with `FAIL:`.

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Debug /p:Platform=x64 /t:TutorialExposureMeterTests
if ($LASTEXITCODE -ne 0) { throw 'The test build failed.' }
& .\Build\Artifacts\Debug\TutorialExposureMeterTests\TutorialExposureMeterTests.exe
```

```text
PASS: exposure meter, stage 1 (13 checks)
```

## 5. Count the picture

The count runs once the demo has finished the scene and before the composite shows it. Four things happen, in this
order: last frame's bars are cleared, a compute shader counts every pixel, the result is copied somewhere the CPU can
read, and a few frames later the panel draws it. Nothing is applied to the picture yet.

**The buffer.** One buffer holds everything the meter knows: the 128 bars, and three numbers that sections 6 and 7 fill.
They share a buffer because they travel together, to the composite and to the panel. There is one buffer and not one per
frame in flight, because in section 7 a frame has to start from the value the last frame left. In `ExposureMath.h`,
directly above `stopsFromLuminance`:

```c
/* The meter's buffer. Every frame clears the bars; the three numbers after them stay. */
struct ExposureMeterData
{
    uint  bars[EXPOSURE_BAR_COUNT];   /*   0  pixels counted at each brightness */
    float sceneStops;                 /* 512  the average of the counted range, in stops from grey (section 6) */
    float targetStops;                /* 516  the exposure that would bring it to grey, held to the limits (section 6) */
    float stops;                      /* 520  the exposure in use, on its way to targetStops (section 7) */
};

#ifdef __cplusplus
    static_assert(offsetof(ExposureMeterData, sceneStops) == 512 && sizeof(ExposureMeterData) == 524,
                  "ExposureMeterData layout drifted.");
#endif
```

**The shader, the plain way first.** One invocation for each pixel, and each adds one to its bar. The scene is read as a
texture, so it can stay in the layout the composite wants; a storage image would have to be in `GENERAL`.
`texelFetch(sceneImage, pixel, 0)` reads exactly one texel, by its whole-number position and with no filtering; the 0 is
the mip level. A group is 16 × 8 pixels, and the last groups in each direction reach past the edge, hence the test. This
is `Shaders/Exposure/LuminanceHistogram.comp.glsl`:

```glsl
// Shaders/Exposure/LuminanceHistogram.comp.glsl, Chapter 59 section 5: count every pixel of the scene by its brightness.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "ExposureMath.h"

layout(local_size_x = 16, local_size_y = 8) in;

layout(set = 0, binding = 0) uniform sampler2D sceneImage;
layout(set = 0, binding = 1, std430) buffer MeterBlock { ExposureMeterData meter; };

void main()
{
    ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    if (all(lessThan(pixel, textureSize(sceneImage, 0))))
    {
        float luminance = dot(texelFetch(sceneImage, pixel, 0).rgb, vec3(0.2126, 0.7152, 0.0722));
        atomicAdd(meter.bars[barFromStops(stopsFromLuminance(luminance))], 1u);
    }
}
```

**The class.** `ExposureMeter` belongs to the renderer, like the composite, because every demo's picture goes through
it. It owns what Life's demo owned in Chapter 20: a set, a pipeline, a buffer, and one readback buffer per frame in
flight. This is `ExposureMeter.h`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Measures how bright the finished scene is, on the GPU, and keeps one exposure value there (Chapter 59)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/ExposureMeter.h
#pragma once

#include "PillowFort/VulkanGraphics/SceneTargets.h"
#include "PillowFort/VulkanGraphics/ToneMapping.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"
#include "ExposureMath.h"

#include <array>

namespace pf::vulkan_graphics {

// VulkanRenderer owns one. Record runs after the demo's part of the frame and before the composite.
class ExposureMeter
{
public:
    ExposureMeter() = default;
    ExposureMeter(const ExposureMeter&) = delete;
    ExposureMeter& operator=(const ExposureMeter&) = delete;

    InitializationResult Initialize(const VulkanContext& context, VkPipelineCache cache);
    void Resize(const SceneTargets& targets, VkSampler sampler);   // after every (re)creation, with the device idle
    void Record(VkCommandBuffer commandBuffer, uint32_t frameIndex, const ToneMappingSettings& settings);
    void Shutdown();

    const shared::ExposureMeterData& Latest() const { return m_latest; }   // for the panel: a few frames old

private:
    InitializationResult CreateBuffers();
    InitializationResult CreatePipelines(VkPipelineCache cache);
    void                 ReadLatest(uint32_t frameIndex);

    VulkanContext         m_context{};
    VkDescriptorSetLayout m_setLayout      = VK_NULL_HANDLE;
    VkDescriptorPool      m_descriptorPool = VK_NULL_HANDLE;
    VkDescriptorSet       m_set            = VK_NULL_HANDLE;
    VkPipelineLayout      m_pipelineLayout = VK_NULL_HANDLE;
    VkPipeline            m_countPipeline  = VK_NULL_HANDLE;

    AllocatedBuffer                               m_meter;   // one, not one per frame: its numbers live on
    std::array<AllocatedBuffer, FRAMES_IN_FLIGHT> m_readback;
    std::array<bool, FRAMES_IN_FLIGHT>            m_readbackPending{};
    shared::ExposureMeterData                     m_latest{};
    VkExtent2D                                    m_extent{};
};

} // namespace pf::vulkan_graphics
```

Then `ExposureMeter.cpp`, up to the function that records the frame. It is long, and little in it is new: `Initialize`,
`CreateBuffers` and `CreatePipelines` do what Life's `CreateDescriptors`, `CreateBuffers` and `CreatePipelines` did, and
`ReadLatest` is Life's `ReadStatistics`. `Resize` writes binding 0 again, because the scene image is a new one after
every resize.

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Measures how bright the finished scene is, on the GPU, and keeps one exposure value there (Chapter 59)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/ExposureMeter.cpp
#include "PillowFort/VulkanGraphics/ExposureMeter.h"

#include "PillowFort/ErrorReporting/Log.h"
#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

namespace pf::vulkan_graphics {

InitializationResult ExposureMeter::Initialize(const VulkanContext& context, VkPipelineCache cache)
{
    m_context = context;

    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding         = 0,   // sceneImage
          .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT },
        { .binding         = 1,   // meter
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT },
    };
    if (!createDescriptorSets(m_context, bindings, m_setLayout, m_descriptorPool, { &m_set, 1 }))
    {
        return InitializationResult::failure("Creating the exposure meter's descriptor set failed.");
    }
    if (auto result = CreateBuffers(); !result) { return result; }
    return CreatePipelines(cache);
}

InitializationResult ExposureMeter::CreateBuffers()
{
    // STORAGE for the shaders, TRANSFER_DST for the clear, TRANSFER_SRC for the copy the panel reads.
    m_meter = createBuffer(m_context, sizeof(shared::ExposureMeterData),
                           VK_BUFFER_USAGE_STORAGE_BUFFER_BIT
                               | VK_BUFFER_USAGE_TRANSFER_DST_BIT
                               | VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                           false);
    if (m_meter.buffer == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the exposure meter's buffer failed.");
    }
    for (AllocatedBuffer& readback : m_readback)
    {
        readback = createReadbackBuffer(m_context, sizeof(shared::ExposureMeterData));
        if (readback.buffer == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating an exposure meter readback buffer failed.");
        }
    }

    const VkDescriptorBufferInfo meterInfo{
        .buffer = m_meter.buffer,
        .offset = 0,
        .range  = sizeof(shared::ExposureMeterData),
    };
    const VkWriteDescriptorSet write{
        .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet          = m_set,
        .dstBinding      = 1,
        .descriptorCount = 1,
        .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        .pBufferInfo     = &meterInfo,
    };
    vkUpdateDescriptorSets(m_context.device, 1, &write, 0, nullptr);
    return InitializationResult::success();
}

InitializationResult ExposureMeter::CreatePipelines(VkPipelineCache cache)
{
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1,
        .pSetLayouts    = &m_setLayout,
    };
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.device, &layoutInfo, nullptr, &pipelineLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the exposure meter.");
    }
    m_pipelineLayout = pipelineLayout;

    m_countPipeline = createComputePipeline(m_context.device, cache, "Exposure/LuminanceHistogram.comp.spv",
                                            m_pipelineLayout);
    if (m_countPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the exposure meter's counting pipeline failed.");
    }
    return InitializationResult::success();
}

void ExposureMeter::Resize(const SceneTargets& targets, VkSampler sampler)
{
    m_extent = targets.extent;
    const VkDescriptorImageInfo sceneInfo{
        .sampler     = sampler,   // texelFetch ignores it, but this descriptor type carries one
        .imageView   = targets.colorView,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };
    const VkWriteDescriptorSet write{
        .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet          = m_set,
        .dstBinding      = 0,
        .descriptorCount = 1,
        .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .pImageInfo      = &sceneInfo,
    };
    vkUpdateDescriptorSets(m_context.device, 1, &write, 0, nullptr);
}

void ExposureMeter::ReadLatest(uint32_t frameIndex)
{
    // Chapter 20 section 9: drawFrame waited on this slot's fence, so its last copy has landed.
    if (!m_readbackPending[frameIndex]) { return; }
    m_readbackPending[frameIndex] = false;
    if (auto result = readBuffer(m_context, m_readback[frameIndex], &m_latest, sizeof(m_latest)); !result)
    {
        Log::error(result.message());
    }
}
```

**`Record`, without its barriers.** The commands are these. The `// ?` marks are yours:

```cpp
void ExposureMeter::Record(VkCommandBuffer commandBuffer, uint32_t frameIndex, const ToneMappingSettings& settings)
{
    if (!settings.showMeter) { return; }
    ReadLatest(frameIndex);

    // ? one barrier
    vkCmdFillBuffer(commandBuffer, m_meter.buffer, 0, sizeof(m_latest.bars), 0);   // the bars, not the numbers after them

    // ? one barrier
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipelineLayout,
                            0, 1, &m_set, 0, nullptr);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_countPipeline);
    vkCmdDispatch(commandBuffer, groupCount(m_extent.width, 16), groupCount(m_extent.height, 8), 1);

    // ? one barrier
    const VkBufferCopy region{ .size = sizeof(shared::ExposureMeterData) };
    vkCmdCopyBuffer(commandBuffer, m_meter.buffer, m_readback[frameIndex].buffer, 1, &region);

    // ? one barrier
    m_readbackPending[frameIndex] = true;
}
```

<a id="ch59-barriers"></a>

### Attempt CH59-barriers: four barriers, and one that is easy to miss

Fill in the four, all with `memoryBarrier`: every image here keeps its layout, so nothing needs `transitionImage`.

Start with a list, not with code. The scene image, the meter's buffer and the readback buffer are each used by several
commands, or by the CPU, in this frame and in the frames before and after it. For every use of one of them, write down
the last write before it, and every read since that write. Then ask Chapter 4's three questions for each pair.

Predict as well: the validation layer checks some of these and cannot check others. Chapter 20, section 5 has the table,
and one thing it does not list: the layer does not follow what the CPU reads. Which of your four would it miss if you
left it out?

**Acceptance,** for later: nothing calls `Record` yet, so write your four barriers now, type on to this section's
Checkpoint, and then come back here. A Debug run with **Show the meter** ticked is quiet. Then take the barriers out one
at a time and run again: for each, the layer reports it or stays silent, as you predicted.

**Transfer:** the demo's first barrier of the next frame moves the scene image back to a colour attachment, and waits
for `FRAGMENT_SHADER`, because until now only the composite read that image. Now the count reads it too, in another
stage, and a write has to wait for every read before it. Which of your barriers keeps it right, without a change in any
demo?

<details>
<summary>Hint 1: the three lists</summary>

The scene image: the demo writes it and hands it to the composite's fragment shader; the count reads it; the composite
reads it; the next frame's demo writes it.

The meter's buffer: last frame's count wrote it and last frame's copy read it; the fill writes it; the count reads and
writes it; the copy reads it.

The readback buffer: the copy writes it; the CPU reads it, two frames later.

</details>

<details>
<summary>Hint 2: a hand-over to someone else</summary>

The demo's own last barrier (Chapter 9, section 4) made the scene visible to `FRAGMENT_SHADER`. The count is a
`COMPUTE_SHADER`. You do not need to know which stage drew the picture: wait for `FRAGMENT_SHADER`, which already waits
for the drawing, and hand on from there. Two barriers that meet in a stage make a chain.

</details>

<details>
<summary>Hint 3: the reader that comes after you</summary>

The next frame waits for `FRAGMENT_SHADER` and for nothing else. If your barrier after the count makes `FRAGMENT_SHADER`
wait for `COMPUTE_SHADER`, then whoever waits for `FRAGMENT_SHADER` waits for the count too.

</details>

<details>
<summary>Worked solution: the whole of Record</summary>

```cpp
void ExposureMeter::Record(VkCommandBuffer commandBuffer, uint32_t frameIndex, const ToneMappingSettings& settings)
{
    if (!settings.showMeter) { return; }
    ReadLatest(frameIndex);

    // The scene, which its demo handed to FRAGMENT_SHADER, before the count reads it; and last frame's uses of
    // the meter's buffer, before this frame writes it again.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT
                      | VK_PIPELINE_STAGE_2_COPY_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_CLEAR_BIT,
                  VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT);
    vkCmdFillBuffer(commandBuffer, m_meter.buffer, 0, sizeof(m_latest.bars), 0);   // the bars, not the numbers after them

    // The zeros, before the count adds to them.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipelineLayout,
                            0, 1, &m_set, 0, nullptr);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_countPipeline);
    vkCmdDispatch(commandBuffer, groupCount(m_extent.width, 16), groupCount(m_extent.height, 8), 1);

    // The buffer, before the copy reads it. FRAGMENT_SHADER is here for the scene: the next frame's first barrier
    // on that image waits for FRAGMENT_SHADER alone, so this one makes FRAGMENT_SHADER wait for the count.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COPY_BIT,
                  VK_ACCESS_2_TRANSFER_READ_BIT);
    const VkBufferCopy region{ .size = sizeof(shared::ExposureMeterData) };
    vkCmdCopyBuffer(commandBuffer, m_meter.buffer, m_readback[frameIndex].buffer, 1, &region);

    // The copy, before the CPU reads it.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    m_readbackPending[frameIndex] = true;
}
```

The first barrier does two jobs. The scene was made available by the demo's own barrier and only has to be made visible
to a new reader, so it needs a stage on the source side and no access. The buffer was written by last frame's count, so
that write is named; last frame's copy only read it, so its stage is enough. Chapter 4's
[appendix](04-Commands-And-Synchronization.md#appendix-barriers-the-later-chapters-add) has a row for each of the two
hand-overs on the scene image. If you put the scene's half into the second barrier, that is right too: both stand before
the count.

With one barrier at a time left out of this very program, the layer of SDK 1.4.357 said:

| Left out | What the layer says |
| --- | --- |
| the first | `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDispatch`: the count reads the scene after its layout transition. `SYNC-HAZARD-WRITE-AFTER-READ` at `vkQueueSubmit2`: the fill writes the bars after last frame's count |
| the second | `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDispatch`: the count after the fill |
| the third | `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdCopyBuffer`. One frame later, `SYNC-HAZARD-WRITE-AFTER-READ` at `vkQueueSubmit2`: the next frame's first barrier writes the scene image after the count read it |
| only `FRAGMENT_SHADER` from the third | the second of those two |
| the fourth | nothing |

Read such a message to its end. For the scene image it even says which stage may read now, `FRAGMENT_SHADER`, and which
one has to be added, `COMPUTE_SHADER`. And see what it says about the third: that the copy reads what the *fill* wrote.
It does not say that the copy reads what the count wrote, because an atomic is no write to it (Chapter 20, section 5).
It complains for the wrong reason, and you still have to know the right one. The fourth is yours alone to get right.

**Answer to the transfer.** The third, the one that is easy to miss. Its destination names `FRAGMENT_SHADER`, though in
this section no fragment shader reads the buffer. It is there for the scene image: the count's read, then
`FRAGMENT_SHADER`, then the next frame's first barrier, which waits for `FRAGMENT_SHADER`. It is a chain again.

</details>

**`Shutdown`** ends the file:

```cpp
void ExposureMeter::Shutdown()
{
    if (m_context.device == VK_NULL_HANDLE) { return; }   // never initialized
    vkDestroyPipeline(m_context.device, m_countPipeline, nullptr);
    vkDestroyPipelineLayout(m_context.device, m_pipelineLayout, nullptr);
    for (AllocatedBuffer& readback : m_readback) { destroyBuffer(m_context, readback); }
    destroyBuffer(m_context, m_meter);
    vkDestroyDescriptorPool(m_context.device, m_descriptorPool, nullptr);   // frees the set
    vkDestroyDescriptorSetLayout(m_context.device, m_setLayout, nullptr);
    m_countPipeline  = VK_NULL_HANDLE;
    m_pipelineLayout = VK_NULL_HANDLE;
    m_descriptorPool = VK_NULL_HANDLE;
    m_setLayout      = VK_NULL_HANDLE;
    m_context        = {};
}

} // namespace pf::vulkan_graphics
```

**The renderer owns one.** In `VulkanRenderer.h`, the include, above `ToneMapping.h`'s:

```cpp
#include "PillowFort/VulkanGraphics/ExposureMeter.h"
```

below `toneMapping()`, what the panel will read:

```cpp
    const shared::ExposureMeterData& exposureMeter() const { return m_exposureMeter.Latest(); }   // Chapter 59
```

and below `m_toneMapping`, the member:

```cpp
    ExposureMeter         m_exposureMeter;                // Chapter 59
```

In `VulkanRenderer.cpp`, four places. In `initialize`, directly above the call of `createCompositeObjects`:

```cpp
    if (auto result = m_exposureMeter.Initialize(m_context, m_pipelineCache); !result) { return result; }   // Chapter 59
    m_exposureMeter.Resize(sceneTargets(), m_linearClampSampler);
```

In `recreateSwapchain`, directly below `writeCompositeSet();`:

```cpp
    m_exposureMeter.Resize(sceneTargets(), m_linearClampSampler);   // Chapter 59: the scene has a new view
```

In `recordFrame`, directly above the comment that starts "The engine's part":

```cpp
    m_exposureMeter.Record(commandBuffer, m_frameIndex, m_toneMapping);   // Chapter 59
```

In `shutdown`, directly below `m_debugPanels.shutdown();`:

```cpp
        m_exposureMeter.Shutdown();   // Chapter 59
```

**The panel.** The switch goes with the other settings a person edits. In `ToneMapping.h`, above `<cstdint>`:

```cpp
#include "ExposureMath.h"   // Chapter 59: shared::ExposureMeterData
```

below `dither`:

```cpp
    bool      showMeter     = false;          // Chapter 59 section 5: count the picture and draw its bars
```

**Build here once:** generate, build, and run any demo. `showMeter` is off, so `Record` returns at once and every picture
is the one you had. The meter's set, buffers and pipeline are made, though, and validation must be silent about them,
also when you close the program.

Then the panel's declaration becomes this, so a caller without a meter still works:

```cpp
// `meter` is what the exposure meter counted last (Chapter 59); without one its rows are left out.
bool drawToneMappingPanel(ToneMappingSettings& settings, const shared::ExposureMeterData* meter = nullptr);
```

In `ToneMapping.cpp`, below the include of `imgui.h`:

```cpp
#include <array>
#include <cfloat>
#include <cmath>
```

Then the first line of `drawToneMappingPanel` becomes the following. A bar's height is the square root of its count,
because in the test room one bar holds the whole empty background:

```cpp
// Chapter 59 section 5: the meter's switch and its bars, dark on the left and grey in the middle.
static bool drawExposureMeter(ToneMappingSettings& settings, const shared::ExposureMeterData& meter)
{
    bool changed = ImGui::Checkbox("Show the meter", &settings.showMeter);
    if (!settings.showMeter) { return changed; }

    // Square roots, or the one bar that holds a flat background would flatten all the others.
    std::array<float, EXPOSURE_BAR_COUNT> heights{};
    uint32_t pixels = 0;
    for (size_t i = 0; i < heights.size(); ++i)
    {
        heights[i] = std::sqrt(static_cast<float>(meter.bars[i]));
        pixels += meter.bars[i];
    }
    const float unit = ImGui::GetFontSize();
    ImGui::PlotHistogram("##meter", heights.data(), EXPOSURE_BAR_COUNT, 0, nullptr, 0.0f, FLT_MAX,
                         ImVec2(20.0f * unit, 5.0f * unit));
    ImGui::Text("%u pixels counted", pixels);
    return changed;
}

bool drawToneMappingPanel(ToneMappingSettings& settings, const shared::ExposureMeterData* meter)
```

and in the panel, directly below the Exposure slider:

```cpp
        if (meter != nullptr) { changed |= drawExposureMeter(settings, *meter); }   // Chapter 59
```

In `Main.cpp`, the call hands the numbers over:

```cpp
        vulkan_graphics::drawToneMappingPanel(renderer.toneMapping(), &renderer.exposureMeter());
```

### Checkpoint

Generate, build, and run the test room. Tick **Show the meter**. In a small window Chapter 19's Instancing panel opens on
top of it; drag that aside.

- [ ] The bars are there and move as you turn the camera. The tall one, left of the middle, is the empty background;
      grey is in the middle.
- [ ] **pixels counted** is exactly the window's width times its height.
- [ ] Drag the Exposure slider: the bars do not move. The meter reads the scene, before any exposure.
- [ ] The Gradient demo, with 118 typed for red, green and blue in both of its colours, has one single bar, in the
      middle.
- [ ] The log is quiet in Debug. Now go back to CH59-barriers and take your barriers out one at a time.

### Counting in shared memory

It works, and it queues. Every pixel does an atomic on the same 128 numbers, and atomics on one address wait in line
(Chapter 20, section 8). At 1920 × 1080 that is 2,073,600 of them. Chapter 20's answer was to add up inside a subgroup
first. Here the pixels of a subgroup fall in different bars, so there is no single sum to take. But a whole workgroup
can add up in memory it shares.

<a id="ch59-count"></a>

### Attempt CH59-count: one total for each bar and group

Change the shader so that a group of 16 × 8 pixels counts into 128 bars of its own, in `shared` memory, and then hands
its totals to the buffer. Each bar's total should be added once, by one invocation.

Predict first: how many atomics reach the buffer now, at most, for each group? How many groups are there at 1920 × 1080?
And why is 128 a good number of bars for a group of 128?

**Acceptance:** the bars look the same as before, and **pixels counted** is still exactly width times height, every
frame. A count that is off, or that flickers, is a missing `barrier()` or bars that were never cleared.

**Transfer:** Vulkan 1.3 guarantees 128 invocations in a workgroup, and most GPUs offer 1,024. What would a group of
32 × 32 gain here, and what would it cost?

<details>
<summary>Hint 1: three steps</summary>

Clear the group's bars; count this group's pixels into them; hand them in. Every invocation must finish one step before
any starts the next.

</details>

<details>
<summary>Hint 2: who clears, and who hands in</summary>

`gl_LocalInvocationIndex` runs from 0 to 127, and so do the bars.

</details>

<details>
<summary>Hint 3: shared atomics</summary>

`atomicAdd` works on a `shared` variable as it does on a buffer. In the last step each invocation reads a bar nobody is
writing any more, so a plain read is enough there.

</details>

<details>
<summary>Worked solution: LuminanceHistogram.comp.glsl</summary>

Replace the file with:

```glsl
// Shaders/Exposure/LuminanceHistogram.comp.glsl, Chapter 59 section 5: count every pixel of the scene by its brightness.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "ExposureMath.h"

layout(local_size_x = 16, local_size_y = 8) in;   // 128 invocations: one for each pixel, and one for each bar

layout(set = 0, binding = 0) uniform sampler2D sceneImage;
layout(set = 0, binding = 1, std430) buffer MeterBlock { ExposureMeterData meter; };

shared uint groupBars[EXPOSURE_BAR_COUNT];

void main()
{
    // 1. Shared memory starts undefined, so each invocation clears one bar.
    groupBars[gl_LocalInvocationIndex] = 0u;
    barrier();

    // 2. Each invocation counts its own pixel, in this group's bars. The last groups reach past the edge.
    ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    if (all(lessThan(pixel, textureSize(sceneImage, 0))))
    {
        float luminance = dot(texelFetch(sceneImage, pixel, 0).rgb, vec3(0.2126, 0.7152, 0.0722));
        atomicAdd(groupBars[barFromStops(stopsFromLuminance(luminance))], 1u);
    }
    barrier();

    // 3. Each invocation hands in one bar's total.
    uint count = groupBars[gl_LocalInvocationIndex];
    if (count > 0u) { atomicAdd(meter.bars[gl_LocalInvocationIndex], count); }
}
```

A group hands in at most 128 totals, one for each bar that holds a pixel, and all of them go to different addresses. In
practice it is far fewer: 128 neighbouring pixels are much alike and fill a handful of bars. At 1920 × 1080 there are
120 × 135 = 16,200 groups.

With 128 of each, every invocation owns one bar: it clears that bar first and hands it in last, and no invocation has
two or none. That is why the meter has 128.

**Answer to the transfer.** An eighth as many groups, 2,040 instead of 16,200, so fewer totals. But 1,024 invocations
for 128 bars means seven of eight have nothing to do in the first and last steps, and the shader no longer runs on a
device that offers only the guaranteed 128 (Chapter 20, section 3).

</details>

Run the checkpoint again: nothing on the panel may change.

## 6. From bars to one number

The bars say how bright every part of the picture is. The exposure is one number, so something has to choose.

Averaging every pixel sounds fair and is not. In the test room, about two fifths of the picture is empty background,
nearly black, and nobody is looking at it. An average of everything raises the exposure for its sake, and the lit floor
gets too bright. At the other end a lamp fills a few pixels and can be a hundred times brighter than the rest. So the
meter leaves out both ends: sort the pixels from dark to bright, skip the darkest 40 %, stop at 90 %, and average what
is between.

> **Jump:** sorting two million pixels sounds expensive, and it is already done. The bars are in order of brightness, so
> walking them from the left visits the pixels in sorted order, a bar at a time.

<a id="ch59-average"></a>

### Attempt CH59-average: a hundred pixels on paper, then the function

A tiny picture has 100 pixels, in eight bars a whole stop apart:

| stops from grey | -4 | -3 | -2 | -1 | 0 | +1 | +2 | +3 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| pixels | 30 | 5 | 10 | 20 | 15 | 10 | 6 | 4 |

Work out the average of all of them, and the average from 40 % to 90 %. What exposure does each ask for? One of the bars
lies across the 40 % mark; decide what it counts for.

Then write it: a function in `ExposureMath.h`, below `stopsFromBar`, that takes the 128 bars and the two shares and
returns the average in stops. It must give 0, not a NaN, when there is nothing to count. And it must compile as GLSL too,
which the test cannot tell you: write `float(x)` and no `static_cast`, call `min` and `max` without `std::`, and use no
references.

```cpp
PF_EXPOSURE_FUNCTION float averageStops(uint bars[EXPOSURE_BAR_COUNT], float lowShare, float highShare)
```

**Acceptance:** set the test to stage 2, as below, and run it. It checks your function against this very picture, against
every plain picture, and against 200 random pictures averaged by writing all their pixels down in order.

**Transfer:** the four brightest pixels turn into lamps, four stops brighter. What happens to each of the two averages?

```cpp
#define PF_TEST_STAGE 2   // raised in sections 4, 6 and 7 of Chapter 59
```

<details>
<summary>Hint 1: count your way in</summary>

Add the bars up from the left: 30, 35, 45, 65, 80, 90, 96, 100. The range is from the 40th pixel to the 90th.

</details>

<details>
<summary>Hint 2: the bar on the edge</summary>

The bar at -2 runs from 35 to 45 on the count. Half of it is past the 40 % mark, so it counts for 5.

</details>

<details>
<summary>Hint 3: one line for every case</summary>

A bar covers `before` to `after` on the count. The part of it inside the range is
`min(after, high) - max(before, low)`, or 0 where that is negative. It is right for a bar outside, inside or across an
end.

</details>

<details>
<summary>Worked solution: both averages, and the function</summary>

All of them: -141 / 100 = **-1.41**, which asks for +1.4 stops. From 40 to 90 %: 5 at -2, 20 at -1, 15 at 0 and 10 at
+1, together -20 / 50 = **-0.4**, which asks for +0.4. The thirty black pixels are worth a whole stop.

```c
/* The average of the bars between two shares of the picture, in stops. A bar that lies across an end counts in part. */
PF_EXPOSURE_FUNCTION float averageStops(uint bars[EXPOSURE_BAR_COUNT], float lowShare, float highShare)
{
    uint total = 0u;
    for (uint i = 0u; i < EXPOSURE_BAR_COUNT; ++i) { total += bars[i]; }

    const float low  = lowShare * float(total);
    const float high = highShare * float(total);
    float before  = 0.0f;   /* pixels in the bars already passed, all of them darker */
    float counted = 0.0f;
    float sum     = 0.0f;
    for (uint i = 0u; i < EXPOSURE_BAR_COUNT; ++i)
    {
        const float after  = before + float(bars[i]);
        const float inside = max(min(after, high) - max(before, low), 0.0f);
        counted += inside;
        sum     += inside * stopsFromBar(i);
        before   = after;
    }
    return counted > 0.0f ? sum / counted : 0.0f;
}
```

GLSL copies an array when it is passed to a function, so the shader works on its own copy; C++ passes a pointer. For 128
numbers and one invocation the copy does not matter.

**Answer to the transfer.** The average of everything moves by 0.16 stops, because 4 pixels of 100 moved by 4. The other
does not move at all: those four were past the 90 % mark already.

</details>

**The limits.** An empty black screen would ask for eight stops, and its noise would fill the picture. So the answer is
held between -3 and +2 stops. In `ExposureMath.h`, below `EXPOSURE_BARS_PER_STOP`:

```c
#define EXPOSURE_MIN_STOPS     (-3.0f) /* the meter never darkens the picture by more than this (section 6) */
#define EXPOSURE_MAX_STOPS     2.0f    /* nor brightens it by more */
```

and above `stopsFromLuminance`, what the second pass is told each frame. Its last two members wait for section 7:

```c
/* The second pass's push constants. */
struct ExposureMeterParameters
{
    float lowShare;    /*  0  pixels darker than this share of the picture are left out */
    float highShare;   /*  4  and those brighter than this one */
    float seconds;     /*  8  since the last frame (section 7) */
    uint  restart;     /* 12  1: there is no last value to move from (section 7) */
};
```

**The second pass** is one invocation. It is `Shaders/Exposure/ExposureMeter.comp.glsl`:

```glsl
// Shaders/Exposure/ExposureMeter.comp.glsl, Chapter 59 sections 6 and 7: from the bars to one exposure value.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "ExposureMath.h"

layout(local_size_x = 1) in;   // one invocation in all: it makes one number

layout(set = 0, binding = 1, std430) buffer MeterBlock { ExposureMeterData meter; };
layout(push_constant) uniform ParametersBlock { ExposureMeterParameters parameters; };

void main()
{
    // A picture two stops under grey asks for two stops more.
    meter.sceneStops  = averageStops(meter.bars, parameters.lowShare, parameters.highShare);
    meter.targetStops = clamp(-meter.sceneStops, EXPOSURE_MIN_STOPS, EXPOSURE_MAX_STOPS);
}
```

Why a GPU pass for one number, when the bars are already copied to the CPU for the panel? Because the CPU has them two
frames late (Chapter 20, section 9). Its answer would come two frames after a change, and the first two frames would
have none. Here the answer is ready before the composite draws the frame it was measured from.

**`ExposureMeter.h`,** below `m_countPipeline`:

```cpp
    VkPipeline            m_decidePipeline = VK_NULL_HANDLE;   // section 6
```

**`ExposureMeter.cpp`.** In `CreatePipelines`, the layout gains a push constant range. Replace `layoutInfo`:

```cpp
    const VkPushConstantRange pushRange{
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        .offset     = 0,
        .size       = sizeof(shared::ExposureMeterParameters),
    };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &m_setLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
```

and below the check of the counting pipeline, the second one:

```cpp
    m_decidePipeline = createComputePipeline(m_context.device, cache, "Exposure/ExposureMeter.comp.spv",
                                             m_pipelineLayout);
    if (m_decidePipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the exposure meter's deciding pipeline failed.");
    }
```

In `Record`, directly below the count's dispatch. The barrier is Chapter 20's, from one dispatch's writes to the next
one's reads:

```cpp
    // The counts, before the second pass reads them.
    computeToComputeBarrier(commandBuffer);
    const shared::ExposureMeterParameters parameters{
        .lowShare  = settings.meterLowPercent / 100.0f,
        .highShare = settings.meterHighPercent / 100.0f,
    };
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_decidePipeline);
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT,
                       0, sizeof(parameters), &parameters);
    vkCmdDispatch(commandBuffer, 1, 1, 1);
```

In `Shutdown`, above the counting pipeline's destruction:

```cpp
    vkDestroyPipeline(m_context.device, m_decidePipeline, nullptr);
```

and below `m_countPipeline = VK_NULL_HANDLE;`:

```cpp
    m_decidePipeline = VK_NULL_HANDLE;
```

**The panel.** In `ToneMapping.h`, below `showMeter`:

```cpp
    float     meterLowPercent  = 40.0f;       // section 6: of the pixels, dark to bright, those before this are left out
    float     meterHighPercent = 90.0f;       // and those past this
```

In `ToneMapping.cpp`, the last two lines of `drawExposureMeter` become:

```cpp
    // Section 6: a line where the average of the counted range lies. The plot keeps its padding free at each side.
    const ImVec2 low   = ImGui::GetItemRectMin();
    const ImVec2 high  = ImGui::GetItemRectMax();
    const float  side  = ImGui::GetStyle().FramePadding.x;
    const float  share = (meter.sceneStops * EXPOSURE_BARS_PER_STOP + 64.5f) / EXPOSURE_BAR_COUNT;
    const float  x     = low.x + side + (high.x - low.x - 2.0f * side) * share;
    ImGui::GetWindowDrawList()->AddLine(ImVec2(x, low.y), ImVec2(x, high.y), IM_COL32_WHITE, 2.0f);
    ImGui::Text("%u pixels counted", pixels);
    ImGui::Text("Asks for %+.1f stops", meter.targetStops + 0.0f);   // + 0: plain grey asks for 0, not for -0
    changed |= pf::debug_panels::sliderFloat("Count from (%)", &settings.meterLowPercent, 0.0f, 80.0f, "%.0f");
    changed |= pf::debug_panels::sliderFloat("Count to (%)", &settings.meterHighPercent, 81.0f, 100.0f, "%.0f");
    return changed;
```

### Checkpoint

Generate, build, run the test room and show the meter.

- [ ] The panel says **Asks for -0.7 stops**, and a white line stands at the average, on the other side of grey
      from that number. The picture has not changed: nothing uses the number yet.
- [ ] Set the Exposure slider to that number by hand. That is the picture the meter wants.
- [ ] Before you drag **Count from** down to 10 %: which way will the line move, and will the panel ask for more or for
      less? Then drag it.
- [ ] The Gradient demo at 118 asks for exactly +0.0.
- [ ] The test prints `PASS: exposure meter, stage 2 (22 checks)`.

<details>
<summary>Check your answer: <b>Count from</b> at 10 %</summary>

The line moves left and the panel asks for +0.7: a good part of the empty background counts now, and a room that was
already bright gets brighter still.

</details>

## 7. Let the picture use it

The value is in a buffer on the GPU, and the composite's fragment shader can read a buffer. So the exposure never has to
visit the CPU.

But it must not jump. Walk from a dark room into the sun and your eyes take a moment, and a game that cuts from one
exposure to the next in a single frame looks broken. So the value the picture uses moves toward the one the meter asks
for, a part of the way each frame. How big a part?

<a id="ch59-settle"></a>

### Attempt CH59-settle: the same second at 30 and at 144 frames

The obvious rule is a fixed share: every frame, go 5 % of the way that is left.

Predict first. The exposure is 2 stops from its target. After half a second, how much of the way is left at 30 frames a
second, and how much at 144? Then find a rule that gives the same answer at any frame rate. It may use `seconds`, the
time since the last frame, and a speed.

```cpp
PF_EXPOSURE_FUNCTION float settleStops(float stops, float target, float seconds)
```

Eyes adapt faster to light than to dark, so use two speeds, both per second:

```c
#define EXPOSURE_SPEED_DOWN    3.0f    /* per second, while the exposure falls: the scene got brighter (section 7) */
#define EXPOSURE_SPEED_UP      1.5f    /* per second, while it rises: the scene got darker */
```

Those two lines go in `ExposureMath.h`, below `EXPOSURE_MAX_STOPS`, and the function below `averageStops`.

**Acceptance:** set the test to stage 3 and run it. It settles half a second in 15 steps, in 30 and in 72, and the three
must agree. It also checks that no step, however long, goes past the target.

**Transfer:** the program stalls for ten seconds while Windows does something else. What does your rule do with
`seconds = 10`, and what would `speed * seconds` alone have done?

```cpp
#define PF_TEST_STAGE 3   // raised in sections 4, 6 and 7 of Chapter 59
```

<details>
<summary>Hint 1: what is left, not what is done</summary>

After one frame 0.95 of the way is left, after two 0.95 × 0.95. After n frames it is 0.95 to the power n.

</details>

<details>
<summary>Hint 2: the same in every split</summary>

You need a "share left after t seconds", f(t), that does not care how the time is cut up: f(a + b) = f(a) × f(b). One
family of functions turns a sum into a product.

</details>

<details>
<summary>Hint 3: that family</summary>

f(t) = e^(-speed × t). The share to go this frame is one minus that.

</details>

<details>
<summary>Worked solution: the rule, and its numbers</summary>

At 30 frames a second half a second is 15 frames, and 0.95^15 = 46 % is left. At 144 it is 72 frames, and 2.5 % is left.
The faster machine has all but finished while the slower one is half way.

```c
/* One frame's step from the exposure in use toward the one the picture asks for. */
PF_EXPOSURE_FUNCTION float settleStops(float stops, float target, float seconds)
{
    const float speed = target < stops ? EXPOSURE_SPEED_DOWN : EXPOSURE_SPEED_UP;
    return stops + (target - stops) * (1.0f - exp(-speed * seconds));
}
```

With a speed of 1.5, half a second leaves e^-0.75 = 47 %, however many frames it was cut into. After two seconds 5 % is
left.

**Answer to the transfer.** `exp(-15)` is nearly 0, so the step is the whole way and no more. `speed * seconds` would be
15 times the whole way: far past the target, and then some seconds of a picture much too bright or much too dark while
it creeps back.

</details>

**The first value.** The rule needs a value to start from, and the first time there is none: the buffer holds whatever
was in that memory. The same is true after the meter was off for a while, and after a switch to another demo, which is a
cut and not a change in the light. So the CPU says when to start over, and then the shader takes the target at once and
does not read the old value. In `ExposureMeter.comp.glsl`, at the end of `main`:

```glsl
    // Section 7: the last value is read only when there is one.
    if (parameters.restart != 0u) { meter.stops = meter.targetStops; }
    else                          { meter.stops = settleStops(meter.stops, meter.targetStops, parameters.seconds); }
```

**`ExposureMeter.h`.** `Record` learns how long the frame took, and `Restart` is new. Replace `Record`'s declaration:

```cpp
    void Record(VkCommandBuffer commandBuffer, uint32_t frameIndex, const ToneMappingSettings& settings,
                float deltaSeconds);
    void Restart() { m_restart = true; }                           // section 7: the next value has no past
```

below `Latest`, what the composite needs to bind:

```cpp
    VkDescriptorSetLayout SetLayout() const { return m_setLayout; }        // section 7: the composite reads the value
    VkDescriptorSet       Set() const       { return m_set; }
```

and at the end of the members:

```cpp
    bool                                          m_restart = true;   // section 7
```

**`ExposureMeter.cpp`.** Binding 1 is now read by a fragment shader too. In `Initialize`, replace it:

```cpp
        { .binding         = 1,   // meter, which the composite reads too (section 7)
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT },
```

The top of `Record`, down to its first return, becomes:

```cpp
void ExposureMeter::Record(VkCommandBuffer commandBuffer, uint32_t frameIndex, const ToneMappingSettings& settings,
                           float deltaSeconds)
{
    if (!settings.showMeter && !settings.metered)
    {
        m_restart = true;   // when it runs again, its last value will be an old one
        return;
    }
```

The push constants gain their last two members. Replace the end of `parameters`:

```cpp
        .highShare = settings.meterHighPercent / 100.0f,
        .seconds   = deltaSeconds,
        .restart   = m_restart ? 1u : 0u,
    };
    m_restart = false;
```

And the barrier in front of the copy has a new reader. Before you look: which access does the composite's read of a
storage buffer need? Replace the barrier and its comment:

```cpp
    // The buffer, before the composite and the copy read it. FRAGMENT_SHADER is here for the scene too: the next
    // frame's first barrier on that image waits for FRAGMENT_SHADER alone, so this one makes it wait for the count.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COPY_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_TRANSFER_READ_BIT);
```

The way back needs nothing new. The next frame's fill and second pass write what the composite has just read, and your
first barrier already waits for `FRAGMENT_SHADER`.

**The composite reads it.** One more switch in `SharedShaderTypes.h`, below `TONE_DITHER`:

```c
#define TONE_METERED    512   /* section 7: multiply by the exposure meter's value */
```

In `Composite.frag.glsl`, below the include of `SharedShaderTypes.h`:

```glsl
#include "ExposureMath.h"        // ExposureMeterData (Chapter 59 section 7)
```

below `sceneImage`, the meter's buffer. The composite's own set is set 0, so the meter's set is bound as set 1, and inside
it the buffer is still binding 1. It is `readonly`, because writing from a fragment shader would need a device feature:

```glsl
layout(set = 1, binding = 1, std430) readonly buffer MeterBlock { ExposureMeterData meter; };   // Chapter 59
```

and in `main`, directly above `int curve`:

```glsl
    if ((settings.mode & TONE_METERED) != 0) { color *= exp2(meter.stops); }   // Chapter 59 section 7
```

**`VulkanRenderer.cpp`,** six edits in three functions. In `createCompositeObjects`, directly above `layoutInfo`:

```cpp
    const VkDescriptorSetLayout pipelineSets[] = { m_compositeSetLayout, m_exposureMeter.SetLayout() };   // Chapter 59
```

and in `layoutInfo`, the two lines that name the sets become:

```cpp
        .setLayoutCount         = 2,
        .pSetLayouts            = pipelineSets,
```

In `switchDemo`, below `m_demoError.clear();`:

```cpp
    m_exposureMeter.Restart();   // Chapter 59: a new picture, not a change in the old one
```

In `recordFrame`, the meter's line becomes:

```cpp
    m_exposureMeter.Record(commandBuffer, m_frameIndex, m_toneMapping, request.deltaSeconds);   // Chapter 59
```

directly above `const shared::ToneMapping toneMapping{`:

```cpp
        const VkDescriptorSet meterSet = m_exposureMeter.Set();   // Chapter 59 section 7
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_compositeLayout,
                                1, 1, &meterSet, 0, nullptr);
```

and the `.mode` line becomes:

```cpp
            .mode     = static_cast<int32_t>(m_toneMapping.curve) | (m_toneMapping.dither ? TONE_DITHER : 0)
                      | (m_toneMapping.metered ? TONE_METERED : 0),
```

The set is bound whether or not the picture is metered. The shader names set 1, so Vulkan wants one there, even on a
frame where the branch that reads it is not taken.

**The time.** The renderer never needed to know how long a frame took. In `FrameRequest.h`, below `clearColor`:

```cpp
    // Chapter 59 section 7: the time since the last frame, for the exposure that settles over it.
    float deltaSeconds = 0.0f;
```

and in `Main.cpp`, where the request is made, these two lines replace the one:

```cpp
        vulkan_graphics::FrameRequest request{};
        request.deltaSeconds = std::min(frameMilliseconds / 1000.0f, 0.1f);   // Chapter 59: no leap after a stall
```

The limit of a tenth of a second is Chapter 9's, for the demos' own steps. So your rule never meets the ten seconds of
the attempt. It would survive them, but the picture would jump to its target instead of gliding there.

**The panel.** In `ToneMapping.h`, below `meterHighPercent`:

```cpp
    bool      metered          = false;       // section 7: the meter's exposure too, not only the slider's
```

In `ToneMapping.cpp`, the first line of `drawExposureMeter` becomes:

```cpp
    bool changed = ImGui::Checkbox("Metered exposure", &settings.metered);   // section 7
    changed |= ImGui::Checkbox("Show the meter", &settings.showMeter);
```

and the line that says what the meter asks for:

```cpp
    ImGui::Text("Asks for %+.1f stops, has settled to %+.1f", meter.targetStops + 0.0f, meter.stops + 0.0f);
```

### Checkpoint

Build, and run the test room. Pick AgX, set the Exposure slider to 0, and tick **Metered exposure** and **Show the
meter**.

![The Tone mapping panel over the test room: Metered exposure and Show the meter are ticked, one tall bar left of the middle is the empty background, a heap of bars just right of the middle is the floor and the spheres, and a white line stands in that heap.](images/59-metered-room.png)

- [ ] The picture is at the exposure the meter asks for, from the first frame.
- [ ] In the Scene panel open the second **LightTest** row by its arrow, and select **Sun**. Predict: the sun gives most
      of the floor's light. If it goes out, how many stops does the exposure have to rise, and how long will it take?
      Untick **Visible**. Only the lamps are left, and the picture is dark at first.
- [ ] Tick it again. The room flashes bright and is back in about one second: down goes twice as fast.
- [ ] The Exposure slider still works. It is a correction now: at +1 the picture stays one stop brighter than the meter
      wants.
- [ ] The Gradient demo, both colours at 118: ticking **Metered exposure** changes nothing at all.
- [ ] Switch demos: the new picture is right at once, without a fade.
- [ ] Untick **Metered exposure** and **Show the meter**: every picture is the one from page 1, and the meter records
      nothing.

<details>
<summary>Check your answer: the sun goes out</summary>

The panel asks for +1.5 stops, 2.2 more than before. The picture is half way there after half a second, and all but
there after two.

</details>

## 8. What it costs, and what it gets wrong

**What it costs.** On the reference's RTX 4060 Laptop, in Release, with the test room at 1920 × 1080, 4x MSAA and vsync
off, the meter takes **0.056 ms** of GPU time a frame: the clear, both passes, the copy, and the barriers between them.
With the plain count that section 5 started from, it takes 0.114 ms: counting in shared memory halves it. Take the
direction from these numbers, not the milliseconds. To measure yours you need timestamps, which
[Chapter 21, section 8](21-GPU-Particles.md#8-gpu-timing-with-timestamps) teaches; one pair around `Record` is enough.

With both boxes unticked it costs nothing. `Record` returns before its first command, and the composite skips one
branch.

**What it gets wrong.** The meter counts pixels and knows nothing about what they show.

- **A dark backdrop.** An object in front of an empty black background fills little of the picture. The background is
  most of what is counted, so the meter raises the exposure and the object burns out. The limit of +2 stops is what
  stops it.
- **When a light goes out,** the picture stays dark for a moment, as it should, and a player may not like it. The speeds
  are two numbers in `ExposureMath.h`.
- **It weighs every place alike.** Cameras give the centre more weight, and games often leave out the sky. Both need a
  weight per pixel in the count, which is the first thing to try next.
- **Bloom does not follow it.** [Chapter 61](61-Bloom.md)'s threshold compares the light in the scene,
  before any exposure. The meter cannot make a new thing glow; it only changes how bright an existing glow is shown.

### What catches a mistake

| Mistake | Caught by |
| --- | --- |
| Grey not in the middle of bar 64; a bar index outside the array | the test, stage 1 |
| The average over every pixel, or a bar across an end counted whole | the test, stage 2 (set `EXPOSURE_TEST_CONTROL` to 2 to see it fail) |
| A fixed share each frame | the test, stage 3 (`EXPOSURE_TEST_CONTROL` 1) |
| Shared bars never cleared, or a missing `barrier()` | **pixels counted** is wrong or flickers |
| A barrier of the meter left out, any but the last | sync validation in Debug: section 5's table. The one between the two passes shows up as `SYNC-HAZARD-WRITE-AFTER-READ` at `vkCmdDispatch`, for the read the layer records of an atomic |
| The last one, from the copy to the CPU | nothing. Chapter 4's three questions are its only proof |

## Exit check

- [ ] The test prints `PASS: exposure meter, stage 3 (30 checks)`.
- [ ] The test room follows its sun, down and up, and settles within about two seconds.
- [ ] The Gradient demo at 118 asks for exactly +0.0, metered or not.
- [ ] A Debug run through every demo with the meter on, with a resize and a change of MSAA on the way, logs no
      validation message.
- [ ] With both boxes unticked the pictures are the ones you had.

Back on the renderer route: [21 — GPU Particles](21-GPU-Particles.md)
