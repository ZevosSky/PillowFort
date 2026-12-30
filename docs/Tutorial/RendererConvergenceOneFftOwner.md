# Renderer convergence, page 2: step 4 (optional), one transform for both seas

**Renderer convergence's pages:** [1. Steps 1 to 3](RendererConvergence.md) · **2. Step 4 (optional) — One
transform for both seas**.

This page is for you if you have built both seas, in Chapters 29 and 30. If not, go on with
[Chapter 40](40-Forests-To-The-Horizon.md). It does not need this step, and neither does anything after it.

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 9 | The order of the passes | The whole plan for 8 waves, in `main` |
| 10 | Both seas, without a transform of their own | Both, and whether something is different |

<a id="convergence-shared-fft"></a>

### Step 4 (optional) — One transform for both seas

Open `OceanDemo.cpp` and `SeaDemo.cpp` side by side, and search both for `fft`. **Work it
out:** what is there twice? And where do the two differ?

<details>
<summary>Check your answer</summary>

Twice there are the layout of the sets, their pool, two sets for each field of waves, the
pipeline with its layout, the loop over the stages, and all the lines that clean up.

They differ in one number. The ocean has one field of waves, the sea has three. The
transform does not care whose waves they are.

</details>

It is step 1 once more: one owner for what both need. **Work it out:** what belongs to the
transform, and what stays with the sea? The images with the waves; the sets that name these
images; the pipeline; the strength of the wind; the foam.

<details>
<summary>Check your answer</summary>

The sets and the pipeline go to the transform. The rest stays.

The images are the interesting ones. The sea writes the waves into them before the
transform, and reads the heights out of them afterwards. So they are the sea's, and the
transform borrows them, as the bushes borrow their meshes.

</details>

### The order of the passes

The transform runs over the rows, and then over the columns. Each direction takes log2(N)
stages. Every stage reads one of the two copies, and writes the other one (Chapter 29,
section 5).

**Predict** the list for 8 waves: direction, stage, and which copy is read. In which copy is
the result? And is that so for every N?

<details>
<summary>Check your answer</summary>

| Direction | Stage | Reads | Writes |
| --- | --- | --- | --- |
| rows | 0 | 0 | 1 |
| rows | 1 | 1 | 0 |
| rows | 2 | 0 | 1 |
| columns | 0 | **1** | 0 |
| columns | 1 | 0 | 1 |
| columns | 2 | 1 | 0 |

In copy 0, where it began. There are 2 · log2(N) passes, and that is always even.

Look at the fourth line. The columns do *not* begin with copy 0 again. Whoever lets every
direction begin there gets the wrong rows with 8 waves, and the right ones with 256, because
8 stages are even and 3 are not. So with your sea you would never notice.

</details>

<a id="ch39-convergence-shared-fft"></a>

### Attempt CH39-convergence-shared-fft: a plan, and somebody who follows it

**This is `Source/PillowFort/VulkanGraphics/OceanFft.h`.** One function in it is only announced:

```cpp
// Source/PillowFort/VulkanGraphics/OceanFft.h
#pragma once

#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include <array>
#include <bit>
#include <cstdint>
#include <span>
#include <vector>

namespace pf::vulkan_graphics {

inline bool validOceanFftSize(uint32_t side)
{
    return side >= 2 && side <= 16384 && std::has_single_bit(side);
}

struct OceanFftStage
{
    uint32_t stage;
    uint32_t direction;
    uint32_t source;
};

inline std::vector<OceanFftStage> oceanFftPlan(uint32_t side);   // yours

struct OceanFftField
{
    // Four different images of the caller: rgba32f, `side` x `side`, in GENERAL. They have to
    // live until Shutdown.
    const std::array<AllocatedImage, 2>* a = nullptr;
    const std::array<AllocatedImage, 2>* b = nullptr;
};

class OceanFft
{
public:
    OceanFft() = default;
    OceanFft(const OceanFft&) = delete;
    OceanFft& operator=(const OceanFft&) = delete;

    InitializationResult Initialize(const VulkanContext& context, VkPipelineCache cache, uint32_t side,
                                    std::span<const OceanFftField> fields);
    // The waves lie in copy 0, before and after. The barrier before the first pass is yours.
    // Behind every pass stands one of its own, so the next compute shader can read them.
    void Record(VkCommandBuffer commandBuffer) const;
    void Shutdown();
    bool Ready() const { return m_pipeline != VK_NULL_HANDLE; }

private:
    VulkanContext m_context;
    VkDescriptorSetLayout m_setLayout = VK_NULL_HANDLE;
    VkDescriptorPool m_pool = VK_NULL_HANDLE;
    VkPipelineLayout m_layout = VK_NULL_HANDLE;
    VkPipeline m_pipeline = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> m_sets;
    std::vector<OceanFftStage> m_plan;
    uint32_t m_groups = 0;
};

} // namespace pf::vulkan_graphics
```

- `oceanFftPlan` makes the list from above, for any N. If `side` is not allowed, the list is empty.
- `OceanFft::Record`, in `OceanFft.cpp`, follows it. For each pass: the push constants, then
  one dispatch for each field, `m_groups` by `m_groups`, and one barrier. `m_sets` has two
  sets for each field. Number `2 * field + source` is the one that reads copy `source`.
- One barrier for all fields, and not one behind each. Why is that enough?

**Acceptance:** Checkpoint 9 for the plan, Checkpoint 10 for the recording.

**Transfer:** the sea gets a fourth field of waves, with the same N. What grows in
`OceanFft`? And what about the new waves does it never learn?

<details>
<summary>Hint 1: count over the whole list</summary>

Which copy a pass reads depends on how many passes have run before it. That is the length of
the list so far.

</details>

<details>
<summary>Hint 2: which loop is outside</summary>

The passes outside, the fields inside. A field may not run ahead, because the barrier behind
a pass is for all of them.

</details>

<details>
<summary>Hint 3: who waits for whom</summary>

A barrier is needed where somebody reads what somebody else has written. Within one pass no
field reads the images of another.

</details>

<details>
<summary>Worked solution: <code>oceanFftPlan</code> and <code>Record</code></summary>

In the header, in place of the announcement:

```cpp
inline std::vector<OceanFftStage> oceanFftPlan(uint32_t side)
{
    std::vector<OceanFftStage> plan;
    if (!validOceanFftSize(side)) { return plan; }
    const uint32_t stages = std::bit_width(side) - 1;
    for (uint32_t direction = 0; direction < 2; ++direction)
    {
        for (uint32_t stage = 0; stage < stages; ++stage)
        {
            plan.push_back({ stage, direction, static_cast<uint32_t>(plan.size()) & 1u });
        }
    }
    return plan;
}
```

In `OceanFft.cpp`:

```cpp
void OceanFft::Record(VkCommandBuffer commandBuffer) const
{
    assert(Ready() && commandBuffer != VK_NULL_HANDLE);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipeline);
    for (const OceanFftStage& stage : m_plan)
    {
        const demos::ocean::FftParameters constants{ stage.stage, stage.direction };
        vkCmdPushConstants(commandBuffer, m_layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(constants), &constants);
        for (size_t field = 0; field < m_sets.size() / 2; ++field)
        {
            const VkDescriptorSet set = m_sets[2 * field + stage.source];
            vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_layout, 0, 1, &set, 0, nullptr);
            vkCmdDispatch(commandBuffer, m_groups, m_groups, 1);
        }
        computeToComputeBarrier(commandBuffer);
    }
}
```

**The transfer.** Two more sets, and one more dispatch in each pass. No barrier more. It
never learns how long the waves are, how strong the wind is, or that they are waves at all.

</details>

<details>
<summary>The rest of <code>OceanFft.cpp</code>: type it, or copy it</summary>

Above `Record`:

```cpp
// Source/PillowFort/VulkanGraphics/OceanFft.cpp
#include "PillowFort/VulkanGraphics/OceanFft.h"

#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"
#include "Ocean/OceanTypes.h"

#include <algorithm>
#include <cassert>

namespace pf::vulkan_graphics {
```

```cpp
InitializationResult OceanFft::Initialize(const VulkanContext& context, VkPipelineCache cache, uint32_t side,
                                          std::span<const OceanFftField> fields)
{
    if (m_context.device != VK_NULL_HANDLE || !validOceanFftSize(side) || fields.empty() || fields.size() > 32
        || context.device == VK_NULL_HANDLE || context.physicalDevice == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Invalid FFT configuration: use 1-32 fields, a power-of-two side from 2 to 16384, and a live device.");
    }
    std::vector<VkImage> images;
    for (const OceanFftField& field : fields)
    {
        if (field.a == nullptr || field.b == nullptr)
        {
            return InitializationResult::failure("An FFT field must borrow two ping-pong image pairs.");
        }
        for (const auto* pair : { field.a, field.b })
        {
            for (const AllocatedImage& image : *pair)
            {
                if (image.image == VK_NULL_HANDLE || image.view == VK_NULL_HANDLE
                    || std::find(images.begin(), images.end(), image.image) != images.end())
                {
                    return InitializationResult::failure("FFT fields must borrow distinct non-null storage images, including across cascades.");
                }
                images.push_back(image.image);
            }
        }
    }
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(context.physicalDevice, &properties);
    if (side > properties.limits.maxImageDimension2D || properties.limits.maxPerStageDescriptorStorageImages < 4)
    {
        return InitializationResult::failure("The device does not support the FFT's storage-image size or bindings.");
    }
    m_context = context;
    m_plan = oceanFftPlan(side);
    m_groups = groupCount(side, OCEAN_GROUP_SIZE);
    const std::array<VkDescriptorSetLayoutBinding, 4> bindings{ {
        { 0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr },
        { 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr },
        { 2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr },
        { 3, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr },
    } };
    m_sets.resize(fields.size() * 2);
    if (!createDescriptorSets(m_context, bindings, m_setLayout, m_pool, m_sets))
    {
        return InitializationResult::failure("Creating shared FFT descriptor resources failed.");
    }
    for (uint32_t field = 0; field < fields.size(); ++field)
    {
        for (uint32_t source = 0; source < 2; ++source)
        {
            const std::array<VkDescriptorImageInfo, 4> dispatchImages{ {
                { VK_NULL_HANDLE, (*fields[field].a)[source].view, VK_IMAGE_LAYOUT_GENERAL },
                { VK_NULL_HANDLE, (*fields[field].b)[source].view, VK_IMAGE_LAYOUT_GENERAL },
                { VK_NULL_HANDLE, (*fields[field].a)[1 - source].view, VK_IMAGE_LAYOUT_GENERAL },
                { VK_NULL_HANDLE, (*fields[field].b)[1 - source].view, VK_IMAGE_LAYOUT_GENERAL },
            } };
            std::array<VkWriteDescriptorSet, 4> writes{};
            for (uint32_t binding = 0; binding < 4; ++binding)
            {
                writes[binding] = {
                    .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                    .dstSet = m_sets[2 * field + source],
                    .dstBinding = binding,
                    .descriptorCount = 1,
                    .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
                    .pImageInfo = &dispatchImages[binding],
                };
            }
            vkUpdateDescriptorSets(m_context.device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
        }
    }
    const VkPushConstantRange push{ VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(demos::ocean::FftParameters) };
    const VkPipelineLayoutCreateInfo layout{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1,
        .pSetLayouts = &m_setLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges = &push,
    };
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.device, &layout, nullptr, &pipelineLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("Creating the shared FFT pipeline layout failed.");
    }
    m_layout = pipelineLayout;
    m_pipeline = createComputePipeline(m_context.device, cache, "Ocean/FftStage.comp.spv", m_layout);
    return Ready() ? InitializationResult::success() : InitializationResult::failure("Creating the shared FFT pipeline failed.");
}
```

Below it:

```cpp
void OceanFft::Shutdown()
{
    if (m_context.device == VK_NULL_HANDLE) { return; }
    vkDestroyPipeline(m_context.device, m_pipeline, nullptr);
    vkDestroyPipelineLayout(m_context.device, m_layout, nullptr);
    vkDestroyDescriptorPool(m_context.device, m_pool, nullptr);
    vkDestroyDescriptorSetLayout(m_context.device, m_setLayout, nullptr);
    m_context = {};
    m_setLayout = VK_NULL_HANDLE;
    m_pool = VK_NULL_HANDLE;
    m_layout = VK_NULL_HANDLE;
    m_pipeline = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet>{}.swap(m_sets);   // release the old allocation, not only its elements
    std::vector<OceanFftStage>{}.swap(m_plan);
    m_groups = 0;
}

} // namespace pf::vulkan_graphics
```

`Initialize` looks at what it is given before it makes anything. All images have to be
different, also those of different fields: two fields in the same image would write over
each other.

</details>

### Checkpoint 9: the plan for 8 waves

Run `GenerateProjects.bat`. At the start of `main`, for this check only:

```cpp
    // Checkpoint 9 only. Needs "PillowFort/VulkanGraphics/OceanFft.h".
    for (const auto& pass : vulkan_graphics::oceanFftPlan(8))
    {
        Log::info(std::format("{} {}: reads {}, writes {}", pass.direction == 0 ? "rows" : "columns", pass.stage, pass.source, 1 - pass.source).c_str());
    }
    Log::info(std::format("256 waves: {} passes. 100 waves: {}.", vulkan_graphics::oceanFftPlan(256).size(), vulkan_graphics::oceanFftPlan(100).size()).c_str());
```

<details>
<summary>What it prints</summary>

```text
[INFO] rows 0: reads 0, writes 1
[INFO] rows 1: reads 1, writes 0
[INFO] rows 2: reads 0, writes 1
[INFO] columns 0: reads 1, writes 0
[INFO] columns 1: reads 0, writes 1
[INFO] columns 2: reads 1, writes 0
[INFO] 256 waves: 16 passes. 100 waves: 0.
```

100 is no power of two, so there is no plan for it.

</details>

### Both seas give theirs up

Take the members out of the header first. Then every line that has to go is an error, as in step 1.

<details>
<summary><code>OceanDemo</code>: what goes, and what comes</summary>

| Where | What goes |
| --- | --- |
| the header | `RecordFft`, `FFT_STAGES`, `m_fftSetLayout`, `m_fftPool`, `m_fftSets`, `m_fftLayout`, `m_fftPipeline` |
| `CreateDescriptors` | the `if` that makes the FFT's sets, and the loop that fills them. The two arrays below it have 6 places, not 14 |
| `CreateComputePipelines` | everything from `fftRange` to `m_fftLayout = createdFftLayout;`, and the line with `m_fftPipeline` |
| the file | the function `RecordFft` |
| `Teardown` | `m_fftPipeline` in the list, the three `vkDestroy...` with `fft`, and the names with `fft` at the end |

The header includes `"PillowFort/VulkanGraphics/OceanFft.h"`, and has one new member,
`vulkan_graphics::OceanFft m_fft;`. In `Setup`, below `CreateImages`:

```cpp
const OceanFftField field{ &m_spectrumA, &m_spectrumB };
if (auto result = m_fft.Initialize(m_context.vulkan, m_context.pipelineCache,
                                  FFT_SIZE, { &field, 1 }); !result)
{
    return result;
}
```

Where the waves are recorded, `RecordFft(commandBuffer);` becomes
`m_fft.Record(commandBuffer);`. And in `Teardown`, above the list of the images:
`m_fft.Shutdown();`

</details>

<details>
<summary><code>SeaDemo</code>: the same, for three fields</summary>

The same names go, only that the sets are in `Cascade::fftSets`, and in the array `fftSets`
in `CreateDescriptors`. The two arrays there have 7 places for each cascade, not 15.

In `Setup`, below `CreateImages`:

```cpp
    std::array<OceanFftField, SEA_CASCADE_COUNT> fields{};
    for (uint32_t cascade = 0; cascade < SEA_CASCADE_COUNT; ++cascade)
    {
        fields[cascade] = { &m_cascades[cascade].spectrumA, &m_cascades[cascade].spectrumB };
    }
    if (auto result = m_fft.Initialize(m_context.vulkan, m_context.pipelineCache, FFT_SIZE, fields); !result)
    {
        return result;
    }
```

`Record` and `Shutdown` as in the ocean.

</details>

**Work it out:** below `m_fft.Record` the ocean binds its own set and its own push constants
again. They were bound before. Why once more? And why does `m_fft.Shutdown()` stand *above*
the images?

<details>
<summary>Check your answer</summary>

The transform has a pipeline layout of its own, and has bound its own sets with it. What the
ocean had bound does not fit that layout, so it is gone.

The sets of the transform name the sea's images. Whoever borrows lets go first, and then the
owner clears away.

</details>

### Checkpoint 10: both seas

Start the ocean. In the window **Ocean preview** tick **Instead of the ocean**: one clean
wave, as in Chapter 29. Take the tick out, and then start the sea of Chapter 30. **Predict**
what has changed.

<details>
<summary>What you see</summary>

Nothing, in either of them. If a sea is torn into noise, look at the copies first: which one
does each pass read, and which one is left at the end?

The two demos have lost 120 lines, and `OceanFft` has 214. So it is not shorter. But the
next sea needs ten lines, and there is one place for a mistake.

</details>

---

`TutorialOceanFftTests` looks at the plan of every power of two from 2 to 16,384, and at
what `Initialize` refuses. It is one of the four tests of the finished program, [at the end
of the first page](RendererConvergence.md#what-you-have-now).

Next: [40 - Forests to the Horizon](40-Forests-To-The-Horizon.md)
