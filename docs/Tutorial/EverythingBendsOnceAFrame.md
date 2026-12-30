# 56 — Everything Bends, page 4: once a frame, and the clouds aloft

**Chapter 56's pages:** [1. Section 1 — One front for the whole island](56-Everything-Bends.md) · [2. Section 2 —
A tree bends from its foot](EverythingBendsATree.md) · [3. Part 2 — Every part attached, every view the same](EverythingBendsAttached.md) ·
**4. Parts 3 and 4 — Once a frame, and the clouds aloft**.

Everything on the ground follows the gusts now. This page makes it cheaper, and then it
looks up: the clouds still go their own way.

# Part 3 — Once a frame (section 6)

Your program has section 5 in it, and the supplied test stands at stage 5. Two kept programs
are run here: `..\SandboxGame-before-56`, and one that you are about to keep.

**You also need, for this part:**

- Chapter 19: the buffer that the CPU writes in every frame ([section 3](19-Instancing-And-Indirect.md#3-the-instance-buffer)), and
  `memoryBarrier` ([section 4](19-Instancing-And-Indirect.md#4-one-vertex-buffer-for-every-mesh)).
- Chapter 20: a compute pipeline ([section 2](20-Compute-Fundamentals.md#2-the-compute-pipeline)), `createDescriptorSets` ([section 4](20-Compute-Fundamentals.md#4-storage-images)),
  and a result that graphics reads ([section 7](20-Compute-Fundamentals.md#7-compute-to-graphics)).
- [Chapter 22, section 6](22-Deferred-Shading.md#6-the-lighting-pass): a set that uses the numbers of set 0.
- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer): the three questions, and [its tables](04-Commands-And-Synchronization.md#appendix-barriers-the-later-chapters-add).
- [Chapter 8, section 8](08-Resources-And-Descriptors.md#8-one-layout-two-languages): where the bytes of a struct go.
- [Chapter 20, section 9](20-Compute-Fundamentals.md#9-reading-results-back-without-stalling): reading back what the graphics card wrote. And Chapter 36,
  [section 8](TerrainAnIsland.md#8-the-heightmap-on-the-gpu): the half of a barrier that validation does not miss.

## 6. The trunk once a frame

<a id="checkpoint-13"></a>

### Checkpoint 13: what does it cost?

Keep the program of section 5, and let it measure: three places, each without the plants'
wind and with it. (`--present immediate` keeps the display's own rate out of it.)

```powershell
Copy-Item -Recurse .\Build\Artifacts\Release\SandboxGame ..\SandboxGame-56-section5
```

```powershell
foreach ($view in 'Forest floor', 'Wind wood', 'Wind edge')
{
    foreach ($plants in 0, 1)
    {
        $csv = "before-$view-$plants.csv"
        & ..\SandboxGame-56-section5\SandboxGame.exe --demo Horizon --horizon-view $view --plant-wind $plants `
            --msaa 4 --width 1920 --height 1080 --present immediate --fixed-dt 0.016666667 `
            --frames 600 --warmup 120 --benchmark $csv
        '{0}, plants {1}: {2:N3} ms' -f $view, $plants, (Import-Csv $csv | Measure-Object gpu_render_ms -Average).Average
    }
}
```

Then run one of them without the flags, and open **Horizon timings**, in the group
**Stats**. **Which line grows most, and why that one?**

<details>
<summary>Check your answer</summary>

**Shadows**. A tree near you is drawn once for the camera, and once more in each cascade
that it stands in. Each time all of its vertices work out where they go.

On an RTX 5090, at 1920 × 1080 with four samples and measured in another way than here, the
wind costs 0.594 ms on the forest's floor, 0.559 ms in the wood, and 0.207 ms at its edge.

</details>

**Work it out:** look at what goes into `plantTrunkLean`: the foot, the height, the camera,
the wind, the plants' block. Which of these is different for two vertices of the same oak?
Then say how often this function runs in one frame for an oak with *N* vertices that stands
in all four cascades. And how many different results are there?

<details>
<summary>Check your answer</summary>

None is. So all vertices of an oak get the same number, in every pass. The function runs at
least 5 · *N* times, for one result.

(The branch and the flutter are another matter. They ask where the vertex is.)

</details>

> **Jump:** so the lean belongs to the *plant*. Work it out once in a frame, and put it
> where everybody who draws the plant can read it. Until now each of your buffers was
> written either by the CPU or by the graphics card. This one will be written by both, one
> after the other, in every frame. So look at each pair of accesses, also at the last one of
> this frame and the first one of the frame after next.

<a id="ch56-lean-pass"></a>

### Attempt CH56-lean-pass: the trunk once a frame

Plan it, before you read how it is done.

- **Where does the number live?** Every draw reads one `InstanceData` for each instance: a
  `mat4` and a `mat3`, 112 bytes. Count: how many floats are in it, and how many bytes do
  they need? Where is there room, without a single byte more?
- **Who writes it, and who reads it?** The CPU writes these records in `PrepareDraws`. A
  compute pass writes the lean. The vertex shaders of the camera's pass and of all cascades
  read it. Two frames later the CPU writes the same record again. Three orders have to hold.
  Which are they, and what makes each of them hold?
- **What else does the pass need?** It sees records and no draws. So it does not know the
  material. What has to stand in the record for that?
- **And if it comes too late?** Say that somebody records the shadow pass first. What do the
  cascades read? And which barrier could prevent it?

**Acceptance:** Checkpoint 14.

**Transfer:** the plants on the ground still work out their lean for each vertex. What would
you need, to do it once for each plant there, too? Is it worth it?

<details>
<summary>Hint 1: a column has four places</summary>

In a buffer each column of a `mat3` takes 16 bytes, and has three numbers.

</details>

<details>
<summary>Hint 2: three pairs</summary>

CPU then pass. Pass then vertex shaders. Pass then CPU, two frames later. For the first and
the last one think of the submission and of the fence.

</details>

<details>
<summary>Hint 3: a wrong order</summary>

A barrier makes the second one wait for the first. If the shadow pass is recorded first, it
does not wait for anybody. It simply reads what is there. What is there?

</details>

<details>
<summary>Worked solution: two free places, one barrier</summary>

**Where.** 16 + 9 = 25 floats are 100 bytes, and the record has 112. The three columns of
the `mat3` each have a free fourth place, at the bytes 76, 92 and 108. The first one gets
the lean.

**What else.** The height of the plant, times its size. The CPU writes it into the second
free place together with the record. A 0 means: this is no plant, or it is rigid. The third
place stays free.

**The three orders.** What the CPU has written before the submission, the graphics card
sees; that is a rule of Vulkan, and needs no barrier. Between the pass and the vertex
shaders stands one barrier. And the CPU writes the record again only when it has waited for
this frame's fence.

**Too late.** The cascades read the 0 that the CPU has written. The shadows of all trees
stand upright. No barrier can prevent that: it only makes the second one wait, and here the
wrong one comes first. So the program itself has to notice. You will write that check.

**The transfer.** The compute shader that plants them would have to write the lean beside
each plant, and the draws would have to read it. Their whole wind costs about 0.03 ms on
that graphics card. So no.

</details>

### Two free places

In `SharedShaderTypes.h` the places get names, for both languages. This goes below the two
asserts of `InstanceData` and their `#endif`:

```c
/* Chapter 56 section 6: the two spare lanes of the normal matrix's padded columns, the w of column 0 and of column 1, which a
   plant's wind reads (BentInstances.glsl names them). Byte 76: the trunk's lean, written by the lean pass once a frame. Byte 92:
   the plant's wind height in metres, written with the slot by the host (0 means rigid). Byte 108 stays free. */
#define INSTANCE_LEAN_OFFSET        76
#define INSTANCE_WIND_HEIGHT_OFFSET 92

#ifdef __cplusplus
    static_assert(offsetof(InstanceData, normalMatrix) + sizeof(vec4) * 0 + 3 * sizeof(float) == INSTANCE_LEAN_OFFSET,
                  "the lean's lane drifted.");
    static_assert(offsetof(InstanceData, normalMatrix) + sizeof(vec4) * 1 + 3 * sizeof(float) == INSTANCE_WIND_HEIGHT_OFFSET,
                  "the wind height's lane drifted.");
#endif
```

One function makes a record, so that `PrepareDraws` and the test make it in the same way.

<details>
<summary>In <code>SceneRenderer.h</code> and <code>SceneRenderer.cpp</code></summary>

In `SceneRenderer.h`, between the end of `RendererResourceStatistics` and the comment that
begins with `// The reusable half of every demo`; in `SceneRenderer.cpp`, right below the
line that opens the namespace:

```cpp
// Chapter 56 section 6: one instance slot, built from an item's world matrix and its material's wind height (the x of
// SceneRenderer::MaterialWind, 0 for a material that registers none). Every lane is defined: normalMatrix[0].w, the trunk's lean,
// is 0 (the lean pass writes it); normalMatrix[1].w is the plant's wind height in metres, the material's height times the
// length of the model's y axis, and 0 means rigid. PrepareDraws and the supplied test call it, so a record depends on its two
// inputs alone: not on the item's place in a list, not on what the slot held before.
shared::InstanceData makeInstanceRecord(const glm::mat4& world, float materialWindHeight);
```

```cpp
// Chapter 56 section 6. Built in a local and stored once by the caller, so no slot is ever half-written.
shared::InstanceData makeInstanceRecord(const glm::mat4& world, float materialWindHeight)
{
    shared::InstanceData record{ .model = world, .normalMatrix = normalMatrix(world) };
    record.normalMatrix[0].w = 0.0f;   // the trunk's lean, byte 76: the lean pass writes it each frame
    record.normalMatrix[1].w = materialWindHeight > 0.0f ? materialWindHeight * glm::length(glm::vec3(world[1])) : 0.0f;   // byte 92
    return record;
}
```

In `PrepareDraws`, in place of the line that begins with
`instances[instance] = shared::InstanceData{`:

```cpp
            const glm::vec3 wind = MaterialWind(item.material);
            const shared::InstanceData record = makeInstanceRecord(item.world, wind.x);   // section 6: the lanes, built once
            instances[instance] = record;
```

A few lines below, inside the block for the casters, the line `const glm::vec3 wind =
MaterialWind(item.material);` goes. It stands above now. And the margin takes the height
from the record, in place of the line that begins with `const float margin =
plant_wind::plantWindBound(wind.x`:

```cpp
                    const float margin = plant_wind::plantWindBound(record.normalMatrix[1].w, wind.y,
```

</details>

GLSL gives you no way to the fourth place of a `mat3`'s column. So a shader that bends
plants looks at the same 112 bytes in another way: a `mat4` and three `vec4`. In
`Shaders/Include/`, create `BentInstances.glsl`:

```glsl
// Shaders/Include/BentInstances.glsl - Chapter 56 section 6: the instance buffer (set 0 binding 2) as the plant stages see it.
// An include, not a stage. The block is declared here and nowhere else in a shader that bends a plant. A stage that writes the
// buffer (TrunkLean.comp.glsl) defines PF_BENT_INSTANCES_WRITE before including this file; every other includer reads it.
#ifndef PF_BENT_INSTANCES_GLSL
#define PF_BENT_INSTANCES_GLSL

#ifdef PF_BENT_INSTANCES_WRITE
    #define PF_BENT_ACCESS
#else
    #define PF_BENT_ACCESS readonly
#endif

// InstanceData's 112 bytes with the normal matrix's three columns as vec4s. The scalars live in the columns' w, Chapter 08's
// "use vec4 or pack a scalar into it": w of column 0 is the plant's trunk lean (byte 76, written by the lean pass once a frame),
// w of column 1 the plant's wind height in metres (byte 92, written by the host with the slot; 0 means rigid), and w of column 2
// is free (byte 108). SharedShaderTypes.h asserts the two offsets on the C++ side.
struct BentInstance
{
    mat4 model;
    vec4 normal0;
    vec4 normal1;
    vec4 normal2;
};

layout(std430, set = 0, binding = 2) PF_BENT_ACCESS buffer InstanceBuffer { BentInstance instances[]; };

mat3  bentNormalMatrix(BentInstance i) { return mat3(i.normal0.xyz, i.normal1.xyz, i.normal2.xyz); }
float bentTrunkLean(BentInstance i)    { return i.normal0.w; }
float bentWindHeight(BentInstance i)   { return i.normal1.w; }

#endif
```

### The pass

**Write `Shaders/Horizon/TrunkLean.comp.glsl`:** one invocation for each record, `count` of
them, 64 in a workgroup. It reads the height and the foot, and writes the lean, or 0 for
whatever is rigid.

<details>
<summary><code>TrunkLean.comp.glsl</code></summary>

```glsl
// Shaders/Horizon/TrunkLean.comp.glsl - Chapter 56 section 6: the trunk's lean, once per instance slot, by a compute pass.
// One invocation a slot PrepareDraws wrote. The host stored each bending plant's wind height in its slot (column 1's w; 0 means
// rigid); this pass works the lean out by plantTrunkLean from the slot's foot and writes only column 0's w, byte 76. The camera
// pass and every shadow cascade read that one number.
#version 460
#extension GL_GOOGLE_include_directive : require

layout(local_size_x = 64) in;

#include "FrameBlock.glsl"         // set 0 binding 0: the frame block, as the vertex stages declare it
#define PF_BENT_INSTANCES_WRITE   // this pass writes set 0 binding 2
#include "BentInstances.glsl"
#include "PlantWind.glsl"         // plantTrunkLean, through PlantWindSource.h; it holds nothing a vertex stage alone could run

layout(push_constant) uniform LeanPush
{
    uint count;   // the slots PrepareDraws wrote this frame
};

void main()
{
    const uint slot = gl_GlobalInvocationID.x;
    if (slot >= count) { return; }
    const float height = bentWindHeight(instances[slot]);
    float lean = 0.0;
    if (height > 0.0)
    {
        lean = plantTrunkLean(instances[slot].model[3].xyz, height, frame.cameraPosition.xyz, frame.windDirection, frame.windGust,
                              frame.windFronts, frame.plantWind);
    }
    instances[slot].normal0.w = lean;
}
```

</details>

**Work it out:** it uses the binding numbers of set 0. Why does it not simply bind set 0?
Look at which stages set 0 allows.

<details>
<summary>Check your answer</summary>

Set 0 lets only vertex and fragment shaders read the frame's block, and only vertex shaders
the instances. One could allow compute as well. But the layout is shared by every pipeline
of every demo, and this is one pass of one demo. So it gets a small set of its own, with the
same numbers, as the lighting pass of Chapter 22 did.

</details>

**`TrunkLeans`** owns the set, the pipeline and the barrier. **Write it.** You have seen
each piece before. It has `Initialize(context, pipelineCache)`, `Shutdown()`, and
`Record(commandBuffer, frameIndex, frameBuffer, instanceBuffer, count)`, which binds the two
buffers, dispatches, and ends with the barrier. Two things are worth a thought. The instance
buffer can be replaced by a larger one while the program runs. So when do you write the
descriptors? And what do the two halves of the barrier say?

<details>
<summary><code>TrunkLeans.h</code> and <code>TrunkLeans.cpp</code></summary>

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 56 section 6: the trunk's lean, worked out once per instance slot by a compute pass
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Horizon/TrunkLeans.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>

namespace pf::demos::horizon {

// One dispatch a frame over the instance slots PrepareDraws wrote, before the first shadow cascade. It reads each slot's wind
// height (the host's) and writes the slot's trunk lean in place; the camera pass and every cascade read that one number. Its
// set reuses set 0's binding numbers (0 the frame block, 2 the instance buffer), as the deferred lighting pass's does
// (Chapter 22 section 6), one set per frame in flight.
class TrunkLeans
{
public:
    TrunkLeans() = default;
    TrunkLeans(const TrunkLeans&) = delete;
    TrunkLeans& operator=(const TrunkLeans&) = delete;

    [[nodiscard]] InitializationResult Initialize(const vulkan_graphics::VulkanContext& context, VkPipelineCache pipelineCache);
    void Shutdown();

    // In Record, after PrepareDraws and after this slot's fence wait, outside any rendering scope. Records nothing when
    // `count` is 0. Both descriptors are written every time: PrepareDraws can replace the instance buffer, and a destroyed
    // buffer's handle value can come back, so no comparison of handles is trusted.
    void Record(VkCommandBuffer commandBuffer, uint32_t frameIndex, VkBuffer frameBuffer, VkBuffer instanceBuffer, uint32_t count);

private:
    vulkan_graphics::VulkanContext                                 m_context;
    VkDescriptorSetLayout                                          m_setLayout = VK_NULL_HANDLE;
    VkDescriptorPool                                               m_pool      = VK_NULL_HANDLE;
    std::array<VkDescriptorSet, vulkan_graphics::FRAMES_IN_FLIGHT> m_sets{};
    VkPipelineLayout                                               m_layout   = VK_NULL_HANDLE;
    VkPipeline                                                     m_pipeline = VK_NULL_HANDLE;
};

} // namespace pf::demos::horizon
```

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 56 section 6: the trunk's lean, worked out once per instance slot by a compute pass
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Horizon/TrunkLeans.cpp
#include "PillowFort/Demos/Horizon/TrunkLeans.h"

#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

namespace pf::demos::horizon {

using namespace pf::vulkan_graphics;

namespace {

// TrunkLean.comp.glsl's push block.
struct LeanPush
{
    uint32_t count;
};

} // namespace

InitializationResult TrunkLeans::Initialize(const VulkanContext& context, VkPipelineCache pipelineCache)
{
    m_context = context;

    // Set 0's numbers: 0 the frame block, 2 the instance buffer, both for compute.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .descriptorCount = 1, .stageFlags = compute },
        { .binding = 2, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 1, .stageFlags = compute },
    };
    if (!createDescriptorSets(m_context, bindings, m_setLayout, m_pool, m_sets))
    {
        return InitializationResult::failure("Creating the trunk lean set failed.");
    }

    const VkPushConstantRange pushRange{ .stageFlags = compute, .offset = 0, .size = sizeof(LeanPush) };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &m_setLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    if (vkCreatePipelineLayout(m_context.device, &layoutInfo, nullptr, &m_layout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the trunk lean pass.");
    }
    m_pipeline = createComputePipeline(m_context.device, pipelineCache, "Horizon/TrunkLean.comp.spv", m_layout);
    if (m_pipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the trunk lean pipeline failed.");
    }
    return InitializationResult::success();
}

void TrunkLeans::Shutdown()
{
    if (m_context.device == VK_NULL_HANDLE) { return; }   // Initialize never ran
    vkDestroyPipeline(m_context.device, m_pipeline, nullptr);
    vkDestroyPipelineLayout(m_context.device, m_layout, nullptr);
    vkDestroyDescriptorPool(m_context.device, m_pool, nullptr);   // frees the sets with it
    vkDestroyDescriptorSetLayout(m_context.device, m_setLayout, nullptr);
    m_pipeline  = VK_NULL_HANDLE;
    m_layout    = VK_NULL_HANDLE;
    m_pool      = VK_NULL_HANDLE;
    m_setLayout = VK_NULL_HANDLE;
    m_sets      = {};
    m_context   = {};
}

void TrunkLeans::Record(VkCommandBuffer commandBuffer, uint32_t frameIndex, VkBuffer frameBuffer, VkBuffer instanceBuffer,
                        uint32_t count)
{
    if (count == 0 || m_pipeline == VK_NULL_HANDLE || frameIndex >= FRAMES_IN_FLIGHT) { return; }

    // This slot's fence was waited (Record runs after it), so no submitted work uses its set: rewriting it is allowed.
    const VkDescriptorBufferInfo frameInfo{ .buffer = frameBuffer, .offset = 0, .range = VK_WHOLE_SIZE };
    const VkDescriptorBufferInfo instanceInfo{ .buffer = instanceBuffer, .offset = 0, .range = VK_WHOLE_SIZE };
    const VkWriteDescriptorSet writes[] = {
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_sets[frameIndex], .dstBinding = 0,
          .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .pBufferInfo = &frameInfo },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_sets[frameIndex], .dstBinding = 2,
          .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &instanceInfo },
    };
    vkUpdateDescriptorSets(m_context.device, 2, writes, 0, nullptr);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_layout, 0, 1, &m_sets[frameIndex], 0, nullptr);
    const LeanPush push{ .count = count };
    vkCmdPushConstants(commandBuffer, m_layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(push), &push);
    vkCmdDispatch(commandBuffer, groupCount(count, 64), 1, 1);

    // The pass's storage writes before the camera pass's and every cascade's vertex read (Chapter 04's appendix row for Chapter
    // 32's boat, with the host in place of the copy): the host half is a write after a write, and the slot's fence wait is what
    // orders the host's next write to this slot, two frames on. The barrier's HOST_WRITE destination only adds the
    // device-to-host domain operation; HOST_READ is not named because the host never reads the lanes.
    vulkan_graphics::memoryBarrier(commandBuffer, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                   VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
                                   VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_HOST_WRITE_BIT);
}

} // namespace pf::demos::horizon
```

It writes the descriptors in every frame, after the fence. It would not do to compare the
handle of the buffer with the last one. When a buffer is destroyed, a new one may get the
same number.

</details>

<details>
<summary>Why the barrier also names the CPU</summary>

In its second half stands `HOST` with `HOST_WRITE`, beside the vertex shader. It is for the
CPU's *next* write to the same record, two frames later. The fence sees to it that this
comes after the pass. But a fence only knows what the graphics card does. Whether a write of
the graphics card has arrived where the CPU writes, it does not say. Only a barrier that
names the host does that. The CPU never reads the lean, so `HOST_READ` is not needed.

Validation cannot check this half. It does not look at what the CPU does.

</details>

### A check for the order

Nobody notices when the pass comes too late. So `SceneRenderer` keeps a mark for each frame:
`PrepareDraws` clears it, and Horizon sets it when the pass has been recorded. Whoever binds
a twin for a tree asks for the mark. If it is not set, the program says so, once. In Debug
it stops there, because that is a mistake of the programmer.

<details>
<summary>In <code>SceneRenderer.h</code> and <code>SceneRenderer.cpp</code>: the mark, and the shadow's push</summary>

In `SceneRenderer.h`, below `SetMaterialWindFrame`; below `m_windFrame;`; and in
`FrameDraws`, below `shadowRuns;`:

```cpp
    // Chapter 56 section 6: what the lean pass needs, and the order it keeps. After PrepareDraws, the slot's instance buffer and its
    // frame block, and how many instances were written; the demo records the pass, then calls MarkLeaned. PrepareDraws clears the
    // mark. A wind twin bound while the mark is clear would read lanes the pass has not written: RequireLeaned says so, once.
    VkBuffer InstanceBuffer(uint32_t frameIndex) const { return m_frameDraws[frameIndex].instances.buffer; }
    VkBuffer FrameBuffer(uint32_t frameIndex) const    { return m_frameBuffers[frameIndex].buffer; }
    uint32_t InstanceCount(uint32_t frameIndex) const  { return m_frameDraws[frameIndex].uploadedInstances; }
    void     MarkLeaned(uint32_t frameIndex)           { m_frameDraws[frameIndex].leaned = true; }
    void     RequireLeaned(uint32_t frameIndex, const char* where) const;
```

```cpp
    mutable bool                   m_leanOrderReported = false;  // section 6: RequireLeaned says it once
```

```cpp
        bool                                                leaned = false;   // section 6: the lean pass was recorded for this slot
```

In `SceneRenderer.cpp`, below `#include <algorithm>`; and below `makeInstanceRecord`:

```cpp
#include <cassert>
```

```cpp
void SceneRenderer::RequireLeaned(uint32_t frameIndex, const char* where) const
{
    if (m_frameDraws[frameIndex].leaned || m_leanOrderReported) { return; }
    m_leanOrderReported = true;
    Log::error(std::format("Chapter 56 section 6: {} binds a wind twin before the lean pass wrote this frame's instance lanes; every tree would stand upright. Record TrunkLeans after PrepareDraws and before the shadow pass.", where).c_str());
#ifdef PF_DEBUG
    assert(false && "the lean pass must be recorded before a wind twin is bound");   // a programmer's mistake, so Debug asserts; Release logs and goes on
#endif
}
```

In `PrepareDraws`, below `frame.uploadedShadowCommands = 0;`; and in `Shutdown`, below
`m_windFrame = {};`:

```cpp
    frame.leaned = false;   // section 6: this frame's lanes are the host's until the lean pass writes them
```

```cpp
    m_leanOrderReported = false;  // Chapter 56 section 6: the order check may report again after a new Initialize
```

**The last two listings have to wait** for the short run below. Until then the shadow's shader
still takes the height from its push. In `RecordShadows`, in place of the five lines of
`const shared::ShadowDrawData push{ ... };`. The height comes from the record now:

```cpp
            const shared::ShadowDrawData push{
                .cascade         = cascade,
                .padding0        = 0,   // the height is the instance's lane (section 6)
                .windBendBits    = std::bit_cast<uint32_t>(bends && !m_windFrame.stillShadows ? wind.y : 0.0f),
                .windFlutterBits = std::bit_cast<uint32_t>(bends ? wind.z : 0.0f) };
            if (bends) { RequireLeaned(frameIndex, "the shadow pass"); }   // section 6: the twin reads the lean pass's lane
```

So its word in `SharedShaderTypes.h` is free again. In place of the four lines from
`uint windHeightBits;` in `ShadowDrawData`:

```c
    uint padding0;                      /*  4  free: Chapter 56 section 5 carried the run's plant height here as a float's bits; section 6
                                              reads it from the instance's lane instead, and the host writes 0. A word of the type the base
                                              had (uint), so no base shader's code changes (Release byte for byte; Debug once its
                                              names are stripped) */
```

</details>

### Horizon records it

**Work it out:** where does it go? It has to come after one call and before another.

<details>
<summary>Check your answer, and the edits</summary>

After `PrepareDraws`, which writes the records, and before `RecordShadows`, whose cascades
are the first to read the lean. In `Record`, between `m_timestamps.Write(commandBuffer,
frame.frameIndex, 0);` and the comment that begins with `// Chapter 37 section 8: the props'
shadows`:

```cpp
    // Chapter 56 section 6: every tree's trunk once, into the lanes PrepareDraws left: after it, and before the first cascade,
    // which reads them. Recorded only while the plants are in the wind; the shadow pass's and BindLeafRun's check names the order.
    if (m_plantWindOn)
    {
        m_trunkLeans.Record(commandBuffer, frame.frameIndex, m_sceneRenderer.FrameBuffer(frame.frameIndex),
                            m_sceneRenderer.InstanceBuffer(frame.frameIndex), m_sceneRenderer.InstanceCount(frame.frameIndex));
        m_sceneRenderer.MarkLeaned(frame.frameIndex);
    }
```

In `HorizonDemo.h`, below the include of `Terrain.h`, and below `Understory m_understory;`:

```cpp
#include "PillowFort/Demos/Horizon/TrunkLeans.h"
```

```cpp
    TrunkLeans m_trunkLeans;   // Chapter 56 section 6: the trees' lean, once a frame
```

In `Setup`, above the comment that begins with
`// Chapter 37 section 9: timestamps a frame`; and in `Teardown`, below `m_targets={};`:

```cpp
    // Chapter 56 section 6: the lean pass: one dispatch a frame while "Plants in the wind" is on.
    if (auto result = m_trunkLeans.Initialize(m_context.vulkan, m_context.pipelineCache); !result) { return result; }
```

```cpp
    m_trunkLeans.Shutdown();                                                     // Chapter 56 section 6
```

The pass stands between the first two time stamps now. So in `DrawStatsControls` their line
gets another name, in place of `ImGui::TextWrapped("Shadows %.3f ms", m_rawTimings[0]);`:

```cpp
        ImGui::TextWrapped("Shadows and lean pass %.3f ms", m_rawTimings[0]);
```

And in `BindLeafRun`, below the line that sets `wind`. Only a tree's twin is asked. The
plants on the ground work out their lean themselves:

```cpp
    // Section 6: a tree's twin reads the lean pass's lane; the understory's works its trunk out itself.
    if (wind && !understory) { m_sceneRenderer.RequireLeaned(frameIndex, "the leaf pass"); }
```

</details>

**Build here once.** Run `GenerateProjects.bat --tutorial-tests`, build **Debug**, and start
with `--demo Horizon --horizon-view "Wind edge" --msaa 4`. The pass writes a lean into every
record, but nobody reads it yet. So the trees move as before, and validation must be silent.
Then type the two listings for the shadow that had to wait.

### The twins read it

`plantWindPoint` can now go two ways. A `bool` says which one. (No number could say it. A
lean can be anything, also negative.)

<details>
<summary>In <code>PlantWindSource.h</code> and <code>PlantWind.glsl</code></summary>

In `PlantWindSource.h`, in place of the line with `@brief`:

```cpp
/// @brief  Chapter 56 sections 2-4 and 6: a plant's trunk answer to the world wind's fronts, the root-pinned bend it drives, and
```

In place of the three lines from `PF_PLANT_FUNCTION vec3 plantWindPoint(` to
`PF_PLANT_OUT tipMetres)`; and in its body, in place of the line that begins with
`tipMetres = height * bend * plantTrunkLean(`:

```cpp
// Section 6: the trunk's lean is either worked out here, from the fronts (`leanStored` false: the understory's way, per vertex),
// or read, `storedLean` being what plantTrunkLean gave for this plant's foot and height, which the lean pass wrote into its
// instance slot once for the camera pass and every cascade (`leanStored` true: the trees').
PF_PLANT_FUNCTION vec3 plantWindPointLean(vec3 world, vec3 foot, float height, float bend, float flutter, float uvY,
                                          float cardPhase, float time, vec3 camera, vec4 windDirection, vec4 windGust,
                                          WindFronts fronts, PlantWind plant, bool leanStored, float storedLean,
                                          PF_PLANT_OUT s, PF_PLANT_OUT tipMetres)
```

```cpp
    const float lean           = leanStored ? storedLean : plantTrunkLean(foot, height, camera, windDirection, windGust, fronts, plant);
    tipMetres = height * bend * lean;
```

Below that function, above `// Section 4: the cull margin.`, the old name comes back:

```cpp
// The lean worked out here, per vertex: plantWindPointLean with `leanStored` false.
PF_PLANT_FUNCTION vec3 plantWindPoint(vec3 world, vec3 foot, float height, float bend, float flutter, float uvY, float cardPhase,
                                      float time, vec3 camera, vec4 windDirection, vec4 windGust, WindFronts fronts,
                                      PlantWind plant, PF_PLANT_OUT s, PF_PLANT_OUT tipMetres)
{
    return plantWindPointLean(world, foot, height, bend, flutter, uvY, cardPhase, time, camera, windDirection, windGust, fronts,
                              plant, false, 0.0f, s, tipMetres);
}
```

In `PlantWind.glsl`, below `plantWind`:

```glsl
// Section 6: plantWind for a plant whose trunk's lean was worked out once for it (TrunkLean.comp.glsl wrote it into the plant's
// instance slot) and is read here as `lean`; every other number is plantWind's. A rigid plant has height 0 and gives `world`.
vec3 plantWindLean(vec3 world, inout vec3 normal, vec3 foot, float height, float bend, float flutter, float uvY, float cardPhase,
                   float lean)
{
    if (!plantWindActive(foot, height, bend, frame.cameraPosition.xyz, frame.windGust, frame.plantWind))
    {
        return world;
    }
    float s;
    float tipMetres;
    vec3  moved = plantWindPointLean(world, foot, height, bend, flutter, uvY, cardPhase, frame.time, frame.cameraPosition.xyz,
                                     frame.windDirection, frame.windGust, frame.windFronts, frame.plantWind, true, lean, s, tipMetres);
    normal      = bendNormal(normal, frame.windDirection.xy, height, tipMetres, s);
    return moved;
}
```

</details>

<details>
<summary>In <code>LeafBody.glsl</code>, <code>ShadowDepthBody.glsl</code> and <code>HorizonTypes.h</code></summary>

In `LeafBody.glsl`, in place of everything from the line that begins with `// Set 0 binding
2: every instance PrepareDraws wrote` to the end of the file:

```glsl
// Set 0 binding 2: every instance PrepareDraws wrote this frame (Chapter 19 section 3).
#ifdef PF_PLANT_WIND
// Chapter 56 section 6: the same buffer as BentInstance, whose two w lanes carry the plant's wind height (the host's) and its
// trunk's lean (the lean pass's, once a frame).
#include "BentInstances.glsl"
#else
layout(std430, set = 0, binding = 2) readonly buffer InstanceBuffer { InstanceData instances[]; };
#endif

void main()
{
#ifdef PF_PLANT_WIND
    BentInstance instance = instances[gl_InstanceIndex];
    vec4 world    = instance.model * vec4(inPosition, 1.0);
    vec3 normal   = bentNormalMatrix(instance) * inNormal;
    // The plant's height in the world (its plant-space height times its own scale) and its trunk's lean, both from its slot:
    // one value for the camera pass and every cascade, and a rigid plant's lane is 0.
    world.xyz = plantWindLean(world.xyz, normal, instance.model[3].xyz, bentWindHeight(instance),
                              uintBitsToFloat(draw.windBendBits), uintBitsToFloat(draw.windFlutterBits), inUv.y, plantCardPhase(uint(gl_VertexIndex), inUv.x, instance.model[3].xyz), bentTrunkLean(instance));
#else
    InstanceData instance = instances[gl_InstanceIndex];
    vec4 world    = instance.model * vec4(inPosition, 1.0);
#endif
    worldPosition = world.xyz;
#ifdef PF_PLANT_WIND
    worldNormal   = normal;
#else
    worldNormal   = instance.normalMatrix * inNormal;
#endif
    uv            = inUv;
    plantBase     = instance.model[3].xz;
    coverageVertex = uint(gl_VertexIndex);
    gl_Position   = frame.viewProjection * world;
}
```

In `ShadowDepthBody.glsl`, in place of the line that begins with `layout(std430, set = 0,
binding = 2) readonly buffer`; and in place of its `main`:

```glsl
#ifdef PF_PLANT_WIND
#include "BentInstances.glsl"   // Chapter 56 section 6: set 0 binding 2 as BentInstance: the plant's height and lean are its lanes
#else
layout(std430, set = 0, binding = 2) readonly buffer InstanceBuffer { InstanceData instances[]; };
#endif
```

```glsl
void main()
{
#ifdef PF_PLANT_WIND
    // The camera pass's own function, from the same frame, the same foot and the same slot lanes: a caster keeps its tree's matrix
    // (Chapter 19 section 8), so its wind height and its trunk's lean, which the lean pass wrote once, are its tree's and the
    // shadow bends as the tree does. The flutter needs no normal (section 3), so the unused one below is only the function's argument.
    BentInstance instance = instances[gl_InstanceIndex];
    vec4 world  = instance.model * vec4(position, 1.0);
    vec3 unused = vec3(0.0, 1.0, 0.0);
    world.xyz = plantWindLean(world.xyz, unused, instance.model[3].xyz, bentWindHeight(instance),
                              uintBitsToFloat(draw.windBendBits), uintBitsToFloat(draw.windFlutterBits), uv.y,
                              plantCardPhase(uint(gl_VertexIndex), uv.x, instance.model[3].xyz), bentTrunkLean(instance));
    gl_Position = shadowData.cascadeViewProjection[draw.cascade] * world;
#else
    gl_Position = shadowData.cascadeViewProjection[draw.cascade]
                * instances[gl_InstanceIndex].model * vec4(position, 1.0);
#endif
    outUv       = uv;
}
```

In `HorizonTypes.h`, in place of the four lines from `uint windHeightBits;` in `FlatDraw`.
Only the plants on the ground read it now:

```c
    uint windHeightBits;    /* 36  Chapter 56 section 2: the run's plant height in plant space, metres, as float bits (read with
                                  uintBitsToFloat); 0 is rigid. Section 6: only UnderstoryWind.vert reads it; the trees'
                                  twins read the height from the instance lane. These three words stay uint, as ShadowDrawData's
                                  do, so no base shader's code changes (Release byte for byte; Debug once its names are
                                  stripped) */
```

</details>

<a id="checkpoint-14"></a>

### Checkpoint 14: the same picture, for less

Set the supplied test to stage 6:

```cpp
#define PF_TEST_STAGE 6   // raised in each section of Chapter 56
```

Four files are new. Generate, build the game in Release and two tests in Debug, and run
them. (`TutorialMirrorBatchTests` has `SceneRenderer.cpp` in it.)

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Release /p:Platform=x64 /t:SandboxGame
if ($LASTEXITCODE -ne 0) { throw 'The game build failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 /t:TutorialPlantWindTests,TutorialMirrorBatchTests
if ($LASTEXITCODE -ne 0) { throw 'The acceptance test build failed.' }
foreach ($target in 'TutorialPlantWindTests', 'TutorialMirrorBatchTests')
{
    & ".\Build\Artifacts\Debug\$target\$target.exe"
    if ($LASTEXITCODE -ne 0) { throw "$target failed." }
}
```

The supplied one ends with `PASS: plant wind, stage 6 (85 checks)`, the other one with a
line that begins with `PASS: camera admission`.

**Is it the same motion?** Take pictures at the edge of the wood with both programs, and
count the pixels that differ. **Predict:** are they equal to the byte?

```powershell
foreach ($run in @(@('..\SandboxGame-56-section5\SandboxGame.exe', 'lean-before'),
                   @('.\Build\Artifacts\Release\SandboxGame\SandboxGame.exe', 'lean-after')))
{
    & $run[0] --demo Horizon --horizon-view "Wind edge" --msaa 4 --width 1280 --height 720 --fixed-dt 0.016666667 `
        --frames 120 --sequence $run[1] --sequence-first 30 --sequence-last 120 --sequence-every 30
}
. .\Tests\TutorialHarness\ImageArtifacts.ps1
foreach ($n in 30, 60, 90, 120)
{
    $name = 'frame-{0:D6}.bmp' -f $n
    [TutorialImageDiff]::Compare("$PWD\lean-before\$name", "$PWD\lean-after\$name", 1).ChangedPixels
}
```

<details>
<summary>What you get</summary>

A handful of pixels: 6, 6, 5 and 10 of 921,600, each one alone. The function is the same.
But the height is worked out on the CPU now and the lean in a compute shader, and these may
round in the last digit another way.

If a shader reads the wrong place, you see that at once: the trunks stand still.

</details>

**And the price?** Run the loop of checkpoint 13 again, with your new program. These are the
RTX 5090's times, in milliseconds. They were not taken with this loop, so compare how they
lie to each other, and not the numbers:

| View | Wind off | Per vertex (end of section 5) | The lean pass |
| --- | --- | --- | --- |
| Forest floor | 2.776 | 3.370 | 2.973 |
| Wind wood | 2.665 | 3.224 | 2.833 |
| Wind edge | 3.447 | 3.654 | 3.555 |

So the wind costs a third of what it did, in the wood. (These times jump about: two runs
without wind differed by 0.13 ms.)

**Break it, twice.**

- In `Record`, move the block with the lean pass below the call of `RecordShadows`.
  **Predict** what you see, and what the program says. (Try Release.)
- In the barrier, write `VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT` in place of
  `VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT`, and run Debug at "Wind edge".

<details>
<summary>What happens</summary>

The trees sway, and their shadows stand upright. The log says so, once:

```text
[ERROR] Chapter 56 section 6: the shadow pass binds a wind twin before the lean pass wrote this frame's instance lanes; every tree would stand upright. Record TrunkLeans after PrepareDraws and before the shadow pass.
```

(Debug says it as well, and stops: with `--frames` it ends with the code 3, and without it a
window with the assertion comes up.)

The second one validation finds:

```text
[ERROR] Vulkan [SYNC-HAZARD-READ-AFTER-WRITE]: vkCmdDrawIndexedIndirect(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_VERTEX_BIT reads VkBuffer 0x5f800000005f8, which was previously written by vkCmdDispatch.
The buffer is referenced by descriptor binding 2 (VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) from descriptor set 0 (VkDescriptorSet 0x770000000077), VkPipeline 0x1400000000140.
```

Put both back.

</details>

<details>
<summary>Would it not be simpler on the CPU?</summary>

`PrepareDraws` could work out the lean as well, and store it in the same place. It was
tried. It saved about as much on the graphics card, and cost more than that on the CPU.

</details>

# Part 4 — The clouds aloft (sections 7–8)

## 7. Horizon's clouds on the wind aloft

Turn the wind, and everything on the island turns with it. Only the clouds go on in their
old direction. They have settings of their own for the wind, since Chapter 28.

<a id="checkpoint-15"></a>

### Checkpoint 15: the obvious way

Then give them the right ones, in every frame. It is quickly tried. In `HorizonDemo.cpp`, in
`Record`, above the call of `m_sky.Update`, for now; and in the call itself write `turning`
in place of `frame.sky`:

```cpp
    // For now: the wind's direction and speed, copied into the clouds' own settings in every frame.
    vulkan_graphics::SkySettings turning = frame.sky;
    turning.clouds.windAngle = vulkan_graphics::blowsTowardDegrees({ m_wind.State().direction.x, m_wind.State().direction.y });
    turning.clouds.windSpeed = 1.5f * m_windSettings.speed;
```

Build, and look at the sky of the coast. The wind blows at 12 m/s, and at frame 180 it turns:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view Coast --sky sun --clouds 1 --msaa 4 `
    --wind-speed 12 --wind-turn-at 180 --wind-turn-to 90
```

As long as it blows straight, all is well. While it turns, something is wrong with the clouds,
but with 64 steps you hardly see it. So make their grain coarse: in the sidebar choose
**Render**, open **Sky**, and in it **Cost**, and pull **Steps** down to 8. Now a soft grain
stays in the clouds, even when the wind blows straight. Then choose **Scene**, open **Wind**,
and drag **Blows toward** back to −90. The turn takes six seconds. As long as it lasts, the
clouds fall into little pieces, and they are other pieces all the time.

**Work it out:** why? Chapter 28 says what makes their average begin again. And there is a
second fault, which grows with the time since the start: say that the wind has blown for a
minute, and then turns by ten degrees. Where do the clouds go? (They stand at speed · time.)

<details>
<summary>Check your answer</summary>

What you see of the clouds is an average over many frames. When one of their settings
changes, the old frames do not fit any more, and it starts anew ([When the average
restarts](CloudsTheLightAndTheCost.md#when-the-average-restarts)). While the wind turns, a setting changes in *every* frame.

And after a minute at 18 m/s they stand 1,080 m from where they began. If the direction
turns by ten degrees, this whole way turns, and every cloud jumps by 190 m. That is the
fault that Chapter 42 has cured for the grass.

</details>

Take the lines out again.

<a id="ch56-clouds"></a>

### Attempt CH56-clouds: the clouds on the world wind

- `WorldWind` keeps the sum of all travels, in `double`. What do the clouds want of it? High
  up the wind is faster, 1.5 times, and blows in another direction, turned by 25 degrees.
- What kind of thing do you hand to the clouds, so that their average does *not* begin
  again? (`CloudSettings` is compared from frame to frame. Of `CloudInputs` only the light
  is, and not the time or the camera.)
- The march computes `wind` · seconds, and subtracts it. Its push constants have 128 bytes
  already, and that is the limit. So where does an offset in *metres* go?
- All other demos keep the clouds that they have.

**Acceptance:** Checkpoint 16. The test calls `cloudOffsetAloft(glm::dvec2 windOffset)`,
which returns a `glm::vec2`.

**Transfer:** the fine detail of the clouds moves 1.5 times as fast as their shape (Chapter
28, [section 10](CloudsShape.md#10-wind)). What does it do now when the wind is paused, and when it turns?

<details>
<summary>Hint 1: a sum, scaled and turned</summary>

If you turn and stretch the whole way that the wind has come, each piece of it is turned and
stretched. So nothing jumps when the wind turns, and you need no sum of your own.

</details>

<details>
<summary>Hint 2: metres in place of metres per second</summary>

`wind` · seconds. If `wind` holds metres already, what must the seconds be?

</details>

<details>
<summary>Hint 3: the way to the clouds</summary>

Horizon talks to its `Sky`, and the sky to its clouds. So `SkyInputs` and `CloudInputs` each
get one member. Make it a `std::optional`: a demo that has no world wind hands over nothing.

</details>

<details>
<summary>Worked solution: one offset, handed through</summary>

In `WorldWind.h`, below `TravelCorrection()`; and below the class, above the comment that
begins with `// The wind's controls, the same in every demo`:

```cpp
    // Chapter 56 section 7: how far the wind has carried the gusts, in metres along world x and z, as the wind holds it
    // (double: the sum of every frame's travel, so a turn bends its path). State().direction.zw is this, as floats.
    glm::dvec2               Offset() const { return m_offset; }
```

```cpp
// Chapter 56 section 7: the wind aloft, which carries the clouds. Two stated simplifications: it blows 1.5 times as fast as
// the wind at the ground, and turned 25 degrees. The turn is positive in the wind's own sense (blows-toward degrees, from
// -Z toward +X).
inline constexpr double CLOUD_WIND_SPEED_FACTOR = 1.5;
inline constexpr double CLOUD_WIND_VEER_DEGREES = 25.0;

// Chapter 56 section 7: the clouds' offset from the world wind's own offset (WorldWind::Offset), world x and z in metres.
// It scales and turns the offset, in double, and returns the float the clouds' push carries; it integrates nothing, so the
// clouds pause with the wind and turn with it, with no jump. It lives beside the wind, not in Clouds.h: Clouds knows no
// wind, only an offset to subtract.
glm::vec2 cloudOffsetAloft(glm::dvec2 windOffset);
```

In `WorldWind.cpp`, below `drawWorldWindPanel`:

```cpp
glm::vec2 cloudOffsetAloft(glm::dvec2 windOffset)
{
    // Turning the vector (sin a, -cos a) to angle a + t is x' = x cos t - y sin t, y' = x sin t + y cos t.
    const double turn = glm::radians(CLOUD_WIND_VEER_DEGREES);
    const double c    = std::cos(turn);
    const double s    = std::sin(turn);
    const glm::dvec2 aloft{ windOffset.x * c - windOffset.y * s, windOffset.x * s + windOffset.y * c };
    return glm::vec2(aloft * CLOUD_WIND_SPEED_FACTOR);
}
```

In `Clouds.h`, below `#include <cstdint>`; and in `CloudInputs`, below `skyContentRevision`:

```cpp
#include <optional>
```

```cpp
    // Chapter 56 section 7: metres the wind has carried the clouds (world x, z), summed by whoever owns that wind. With
    // one, the clouds' own wind settings are not read; without, Chapter 28's wind times the time. An input, not a setting:
    // it never restarts the running average.
    std::optional<glm::vec2> windOffset;
```

In `Clouds.cpp`, in `MarchParameters`, in place of the four lines that set `.toSun`,
`.sunIrradiance`, `.origin` and `.wind`. With an offset the seconds are 1:

```cpp
        // Chapter 56 section 7: the march subtracts wind times the seconds in .w, so an offset goes in as the wind with 1 second.
        .toSun         = glm::vec4(-inputs.sunDirection, inputs.windOffset ? 1.0f : inputs.time),
        .sunIrradiance = glm::vec4(inputs.sunIrradiance * inputs.exposure, settings.octaveEnergy),
        .origin        = glm::vec4(origin, weight),
        .wind          = inputs.windOffset ? *inputs.windOffset
                                           : glm::vec2(std::sin(windAngle), -std::cos(windAngle)) * settings.windSpeed,
```

In `CloudTypes.h` two comments say so, too, in place of the four lines from `vec4  toSun;`
to `vec2  wind;`:

```c
    vec4  toSun;           /*   0  xyz: unit direction TOWARD the sun; w: seconds, which moves the wind or, with CloudInputs::windOffset, 1 */
    vec4  sunIrradiance;   /*  16  rgb: the sun's irradiance times the sky's exposure; w: each octave's energy, 0..1 */
    vec4  origin;          /*  32  xyz: where the cube is seen from, below the cloud base; w: this update's blend weight */
    vec2  wind;            /*  48  wind velocity along world x and z, m/s or, with CloudInputs::windOffset, an offset in metres and 1 */
```

In `Sky.h`, below `#include <glm/glm.hpp>`; and in `SkyInputs`, below `float     time = 0.0f;`:

```cpp
#include <optional>
```

```cpp
    std::optional<glm::vec2> cloudWindOffset;      // Chapter 56 section 7: the clouds' offset from a world wind, if the demo has one
```

In `Sky.cpp`, in `Sky::Update`, in place of the line `.skyContentRevision =
m_recordedCubeRevision });`:

```cpp
                                                      .skyContentRevision = m_recordedCubeRevision,
                                                      .windOffset     = inputs.cloudWindOffset });
```

In `HorizonDemo.h`, in place of `m_cloudWind`:

```cpp
    float                              m_cloudDisplacement = 0.0f;   // net metres from where the clouds started
```

In `HorizonDemo.cpp`: in `DrawWindControls`, in place of the line that begins with
`ImGui::TextWrapped("Clouds: their own,`; in `Record`, in place of the line that sets
`m_cloudWind`; and in place of the call of `m_sky.Update`:

```cpp
    ImGui::TextWrapped("Clouds: on the wind aloft (1.5 x, turned 25 deg), net displacement %.0f m", m_cloudDisplacement);
    ImGui::TextDisabled("The clouds' wind sliders no longer move them; a drag restarts their history.");
```

```cpp
    m_cloudDisplacement = glm::length(vulkan_graphics::cloudOffsetAloft(m_wind.Offset()));
```

```cpp
    // Chapter 56 section 7: the clouds ride the wind aloft: an offset from the world wind's own, an input, not a setting.
    const glm::vec2 cloudOffset = vulkan_graphics::cloudOffsetAloft(m_wind.Offset());
    m_sky.Update(commandBuffer, frame.frameIndex, frame.sky,
                 { .sunDirection   = SUN_TRAVEL,
                   .sunIrradiance  = glm::pi<float>() * glm::vec3(0.90f, 0.85f, 0.80f),
                   .cameraPosition = m_cameraTransform.translation,
                   .time           = m_time,
                   .cloudWindOffset = cloudOffset });
```

**The transfer.** It moves by 1.5 times the same offset. So it stands still in a pause, and
bends its way in a turn, without a jump.

</details>

<a id="checkpoint-16"></a>

### Checkpoint 16: clouds that turn with the wind

Set the supplied test to its last stage:

```cpp
#define PF_TEST_STAGE 7   // raised in each section of Chapter 56
```

Build it with the command of checkpoint 14. It ends with

```text
stage 7: largest frame step 0.250004 m of a limit 0.25025 m
PASS: plant wind, stage 7 (98 checks)
```

Then run the command of checkpoint 15 once more, set **Steps** to 8 again, and turn the wind
back by hand. The clouds keep their soft grain, but they do not fall to pieces, and nothing
jumps. (The clouds are slow. In ten seconds you hardly see them move.) In **Wind**, **Who
reads it** says how far they have come. **Predict** what this number does when you tick
**Wind paused**. And after a turn there and back: is it as long as the way that they have
gone?

<details>
<summary>Check your answer</summary>

It stands still. And it is shorter: it is the distance from where they began, as the crow flies.

(The clouds' own two sliders for the wind do not move them any more. But they are still
settings. So when you drag one, the average begins again, and with 8 steps the clouds fall to
pieces for a moment. The grey line below says so.)

</details>

<details>
<summary>One line of that sky, for ten seconds</summary>

![A tall strip of soft blue-grey vertical bands, unbroken from top to bottom, with a short red tick at each side a quarter of the way down.](images/56-cloud-strip.png)

One row of the sky at the coast, every second frame from 30 to 600, from top to bottom. At
the red ticks the wind begins to turn. Nothing steps there, and nothing flashes.

</details>

**And the other demos?** They hand over no offset, so their clouds have not changed:

```powershell
foreach ($run in @(@('..\SandboxGame-before-56\SandboxGame.exe', 'meshes-before-56.bmp'),
                   @('.\Build\Artifacts\Release\SandboxGame\SandboxGame.exe', 'meshes-56-7.bmp')))
{
    & $run[0] --demo Meshes --sky sun --clouds 1 --msaa 4 --width 1600 --height 900 --fixed-dt 0.016666667 `
        --frames 120 --capture-output $run[1]
}
Get-FileHash meshes-before-56.bmp, meshes-56-7.bmp
```

Both files have one hash.

## 8. What the wind still does not do, and the exit check

One gust crosses the grass, and then the ferns and the oaks, each as it reaches them. Every
shadow goes with its tree, and the clouds go the same way, high above.

### What it does not do

- **Far trees run ahead in a turn.** The pattern turns about you (section 1). 300 m away it
  still moves by 2.6 m in a frame. By calculation the top of a tree there trembles by one to
  three pixels.
- **One size of gust for all.** It was made for grass. A crown is up to 12 m wide. A gust
  needs two seconds to cross it, and three ripples are in it at once.
- **Branches have no joints.** They sway by their distance from the trunk, and not about the
  place where they grow.
- **The far forest stands still,** from about 450 m on. Its trees are pictures from 490 m
  on. (A glint that runs over the pictures was tried three times. It never looked like
  wind.)
- **Light and shade are not quite right.** A leaf that looks straight up keeps its normal
  when the tree leans (section 2).
- **In a pause the crowns stand still, and the leaves go on.** They flutter by the clock of
  the frame, and not by that of the wind.
- **The sea has a wind of its own.** A new one would mean a new spectrum ([Chapter 42, section 1](42-One-Wind.md#1-four-winds-in-one-frame)).

### Exit check

Under [the hygiene that every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses):

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view "Wind wood" --msaa 4 --wind-turn-at 150 --wind-turn-to 90 --wind-guide lighthouse
```

- [ ] A gust crosses the grass, the ferns and the trees, and each answers when it is there.
- [ ] From frame 150 on the wind turns towards the lighthouse, and everything turns with it,
      without a jump. Choose another one in **Guide toward**.
- [ ] **Wind paused**: the crowns stand still, and the leaves and the blades of grass go on.
- [ ] Without **Plants in the wind** every plant stands as in Chapter 39.
- [ ] At "Lone tree" the shadow swings with its tree.
- [ ] With 8 **Steps** the clouds do not fall to pieces while the wind turns (the command of
  checkpoint 15).

A Debug run of both demos says nothing new. (Three lines were there before this chapter: the
notice about the settings of the layer, and two `WARNING-Shader-OutputNotConsumed`, for the
locations 2 and 3.)

```powershell
& ./Build/Artifacts/Debug/SandboxGame/SandboxGame.exe --demo Horizon --horizon-view "Wind edge" --msaa 4 --frames 120
& ./Build/Artifacts/Debug/SandboxGame/SandboxGame.exe --demo Grass --msaa 4 --frames 120
```

And all tests pass, in Debug and in Release. This builds everything twice, so take your
time. (`TutorialFrameFailureGpuTests` and `TutorialSyncValidationControl` print an error on
purpose.)

```powershell
foreach ($config in 'Debug', 'Release')
{
    & 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true "/p:Configuration=$config" /p:Platform=x64
    if ($LASTEXITCODE -ne 0) { throw "The $config build failed." }
    foreach ($test in Get-ChildItem ".\Build\Artifacts\$config\Tutorial*\Tutorial*.exe")
    {
        & $test.FullName
        if ($LASTEXITCODE -ne 0) { throw "$($test.Name) failed in $config." }
    }
}
```

<details>
<summary>What no test sees</summary>

Some mistakes only your eyes can find: a crown that is too stiff or too soft; ferns that
take their moment from a place in a buffer; shadows that stand while the tree sways; leaf
plates that bend.

And some nobody finds, neither test nor eye. The lines that look for a gust stand twice, in
the header of the plants and in the shader of the grass, copied by hand. If somebody changes
the one and not the other, the trees answer other gusts than the grass. Nothing checks that
Horizon really adds its margins. And nothing checks that GLSL sees the record of an instance
as C++ does.

</details>

### Where to go from here

**A field instead of an answer for each plant.** In *Horizon Zero Dawn* one compute pass in
each frame works out the answers of a few kinds of springs on a grid around the camera, and
every plant looks up its own ("Between Tech and Art: The Vegetation of Horizon Zero Dawn",
Gilbert Sanders, GDC 2018). However many plants there are, it costs the same. But then all
plants of a kind swing at one pace. Here each has its own.

**One text for the gusts.** Put the lines that stand twice into a small file that both
include. Then the test can check what the grass really does.

## Every file, and what the sections do there

<details>
<summary>All files of the chapter</summary>

| File | What sections 1 to 7 do there |
| --- | --- |
| `Shaders/Include/SharedShaderTypes.h`, `Source/PillowFort/VulkanGraphics/FrameData.h` | Section 1: `WindFronts`, `FrameData` from 448 to 512 bytes, and `applyWorldWind` copies it. Section 2: `PlantWind`, 512 to 544. Section 5: `ShadowDrawData`'s three free words. Section 6: the instance record's two lanes, bytes 76 and 92 of 112 |
| `Source/PillowFort/VulkanGraphics/WorldWind.h`, `Source/PillowFort/VulkanGraphics/WorldWind.cpp` | Section 1: the thirteen fronts as rows, the clamp in `Publish`, `--wind-fronts`, the panel's **Fronts**, and the pivot: `SetPivot` and a correction only the fronts read. Section 7: `Offset()` and `cloudOffsetAloft` |
| `Source/PillowFort/DebugPanels/SettingRows.h` | Section 1: the four walkers, templates over any table |
| `Shaders/Grass/GrassTypes.h`, `Shaders/Grass/GrassGenerateKernel.glsl` | Section 1: two free floats take the travel correction, and the kernel's front-frame line adds it |
| `Source/PillowFort/Demos/Grass/GrassField.h`, `Source/PillowFort/Demos/Grass/GrassField.cpp`, `Source/PillowFort/Demos/Grass/GrassDemo.h`, `Source/PillowFort/Demos/Grass/GrassDemo.cpp` | Section 1: the fronts leave the grass's settings, `PackParameters` copies them from the world wind, the **Answer** node, `SetWindFront`, the pivot |
| `Source/PillowFort/Demos/Horizon/CoastalArea.h`, `Source/PillowFort/Demos/Horizon/CoastalArea.cpp` | Section 1: `Prepare` takes the whole `WorldWindState` |
| `Source/PillowFort/Demos/Horizon/HorizonDemo.h`, `Source/PillowFort/Demos/Horizon/HorizonDemo.cpp` | Section 1: `WIND_VIEWS` with "Wind edge", `SetWindFront`, the pivot, the state to the coast. Section 2: "Wind wood", the plants' rows and **Plants in the wind**, `RegisterPlantWind`, the leaf twins and their push range, the plates' wind-free copies. Section 3: "Oak at 10 m", the flutter in the table. Section 4: the understory's twins and its frustum margin. Section 5: "Lone tree", "Frustum edge", "Cascade edge", the trees' frustum margin, **Still shadows**. Section 6: the lean pass in the frame. Section 7: the clouds' offset |
| **New:** `Shaders/Include/PlantWindSource.h`, `Shaders/Include/PlantWind.glsl` | Section 2: the trunk's answer, the bend from the foot, its normal, the fades. Section 3: the branch and the flutter. Section 4: the bound, `plantWindBound`. Section 6: the twins read the stored lean |
| **New:** `Source/PillowFort/Demos/Horizon/PlantWindTable.h` | Section 2: `speciesWindHeight` and `PLANT_BEND_GAIN`. Section 3: `plantMaterialWind` |
| `Shaders/Horizon/HorizonTypes.h`, `Shaders/Horizon/Leaf.vert.glsl`, **New:** `Shaders/Horizon/LeafBody.glsl`, `Shaders/Horizon/LeafWind.vert.glsl` | Section 2: `FlatDraw`'s three words, the leaf body and its wind twin. Section 3: the branch and flutter terms. Section 6: the stored lean |
| `Shaders/Horizon/Understory.vert.glsl`, **New:** `Shaders/Horizon/UnderstoryBody.glsl`, `Shaders/Horizon/UnderstoryWind.vert.glsl` | Section 4: the understory's body and its twin |
| `Shaders/Shadows/ShadowDepth.vert.glsl`, **New:** `Shaders/Shadows/ShadowDepthBody.glsl`, `Shaders/Shadows/ShadowDepthWind.vert.glsl`, `Source/PillowFort/VulkanGraphics/ShadowMaps.h`, `Source/PillowFort/VulkanGraphics/ShadowMaps.cpp` | Section 5: the shadow body and its twin, created only for a demo with material wind. Section 6: the stored lean |
| `Source/PillowFort/VulkanGraphics/SceneRenderer.h`, `Source/PillowFort/VulkanGraphics/SceneRenderer.cpp` | Section 2: the per-material wind table. Section 5: the shadow twin per run, and a bending caster's bounds grown. Section 6: the record as a free function, the "leaned" mark and its check |
| **New:** `Shaders/Horizon/TrunkLean.comp.glsl`, `Shaders/Include/BentInstances.glsl`, `Source/PillowFort/Demos/Horizon/TrunkLeans.h`, `Source/PillowFort/Demos/Horizon/TrunkLeans.cpp` | Section 6: the lean pass, its set and its one barrier |
| `Shaders/Include/CloudTypes.h`, `Source/PillowFort/VulkanGraphics/Clouds.h`, `Source/PillowFort/VulkanGraphics/Clouds.cpp`, `Source/PillowFort/VulkanGraphics/Sky.h`, `Source/PillowFort/VulkanGraphics/Sky.cpp` | Section 7: an offset handed in, passed through the sky |
| `Source/SandboxGame/Main.cpp` | Section 1: `--wind-fronts`. Section 2: `--plant-wind 0\|1` |
| `premake5.lua`, `Tests/TutorialHarness/PlantWindTests.cpp`, `Tests/TutorialHarness/SettingRowsTests.cpp`, **Deleted:** `SettingsByHand.h` | Section 1: the supplied test's project, at stage 1; the reflection lesson's test at stage 4, and your copy retired. Sections 2 to 7: the supplied test's stage raised |
| `Tests/TutorialHarness/GrassWindTests.cpp`, `Tests/TutorialHarness/WorldWindTests.cpp`, `Tests/TutorialHarness/RendererConvergenceTests.cpp` | Section 1: your tests follow the fronts and `FrameData`'s size. Section 2: the size again |
| `Tests/TutorialHarness/MirrorBatchTests.cpp`, `Tests/TutorialHarness/CloudHistoryTests.cpp` | Sections 6 and 7: one case each. They are the reference's own tests. You do not need them, and they are not printed |

</details>

## The twenty rows: thirteen moved, seven new

<details>
<summary>All twenty settings, with their ranges</summary>

The thirteen stand in the **Wind** panel under **Fronts**, in each demo that has a world
wind, and `--wind-fronts <name>=<value>` sets one. The seven of the plants stand in Horizon,
under **Wind**, **Plants in the wind**. They have no name for the command line.
`--plant-wind 0` turns them all off.

| Group | Setting | Panel label | Range | Default | What it does | Section |
| --- | --- | --- | --- | --- | --- | --- |
| Gusts | `frontSpeed` | Front speed (x wind) | 0.3 to 2 | 1.0 | how fast gust and ripple fronts travel, as a multiple of the wind speed | 1 |
| Gusts | `gustSpacing` | Gust spacing (m) | 6 to 60 | 17.0 | metres between gust fronts along the wind, before jitter | 1 |
| Gusts | `gustJitter` | Gust jitter (spacings) | 0 to 0.45 | 0.45 | how far a gust front moves off its slot; 0 is a metronome | 1 |
| Gusts | `gustCrestLength` | Gust crest length (m) | 4 to 80 | 16.0 | metres per cell of the noise that shapes a front along its crest | 1 |
| Gusts | `gustCrestBend` | Gust crest bend (spacings) | 0 to 0.6 | 0.4 | how far a gust crest bends | 1 |
| Gusts | `gustOccupancy` | Gust occupancy | 0 to 1 | 0.95 | the share of a gust crest that carries a gust | 1 |
| Gusts | `gustLengthMin` | Gust length min (m) | 0.5 to 30 | 3.0 | the shortest push along the wind | 1 |
| Gusts | `gustLengthMax` | Gust length max (m) | 0.5 to 30 | 6.0 | the longest push, published as at least the minimum | 1 |
| Gusts | `frontSizeFloor` | Front size floor | 0 to 1 | 0.15 | the smallest size the size noise leaves an occupied front, both layers | 1 |
| Ripples | `rippleSpacing` | Ripple spacing (m) | 2 to 12 | 3.75 | metres between ripple fronts | 1 |
| Ripples | `rippleJitter` | Ripple jitter (spacings) | 0 to 0.45 | 0.45 | how far a ripple front moves off its slot | 1 |
| Ripples | `rippleOccupancy` | Ripple occupancy | 0 to 1 | 0.55 | the share of a ripple crest that carries a ripple | 1 |
| Ripples | `rippleBaseline` | Ripple baseline | 0 to 1 | 0.2 | the share of its full size every ripple front keeps | 1 |
| Plants | `trunkFrequency` | Tree frequency (Hz) | 0.05 to 3 | 0.5 | the trunk's own spring, before each plant's spread | 2 |
| Plants | `trunkDamping` | Damping | 0.02 to 0.95 | 0.3 | the trunk's damping ratio; underdamped, so a front is a push and a release | 2 |
| Plants | `steadyLean` | Steady lean | 0 to 0.5 | 0.04 | the lean at full drag, as a fraction of the height (half of it at the 9 m/s knee) | 2 |
| Plants | `gustLean` | Gust lean | 0 to 1 | 0.30 | the lean per unit of drag rise, before the plant's gain; the soft stop caps the lean at 0.3 | 2 |
| Plants | `rippleWeight` | Ripple weight | 0 to 2 | 0.3 | how much of the ripple layer the trunk answers, against the gusts' 1 | 2 |
| Plants | `branchMetres` | Branch sway (m) | 0 to 1 | 0.15 | how far a crown's outer branches sway | 3 |
| Plants | `flutterMetres` | Flutter (m) | 0 to 0.2 | 0.03 | how far a leaf card's tip flutters | 3 |

</details>

Read next, if you like, in the same program: [Chapter 58, Grass to the Horizon](58-Grass-To-The-Horizon.md).

If you have not done [43 — Waves to the Shore](43-Waves-To-The-Shore.md) yet, go back to it. If you have,
return to the [routes](../VulkanTutorial.md#routes), and choose a branch.
