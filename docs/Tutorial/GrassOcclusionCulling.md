# 26 — Grass II: GPU Generation, page 2: occlusion culling (optional)

**Chapter 26's pages:** [1. Part 1 — A field generated on the GPU](26-Grass-GPU-Generation.md) · **2. Part 2 —
Optional: occlusion culling**.

**Goal:** blades that stand behind a stone, a hill or other blades are no longer drawn. A
compute shader finds them before they are.

This is an addition to the finished meadow of [Part 1](26-Grass-GPU-Generation.md), so type it before
Chapter 27, or not at all. Nothing later needs it, and Chapter 27 says what to leave out where
it meets this code. It is mostly images, views and barriers, with one new idea in the middle.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 14, in section 9 | A pyramid of depths, made anew in every frame | Nothing new, and no message |
| 15, in section 9 | A question for each blade: is it hidden? | How many are, and whether the answers are right |
| [16, end of section 9](#grass-generation-occlusion-checkpoint) | The answer, used | A number, and what it saves |

**Prerequisites:** Part 1, built and running. And from earlier chapters: [Chapter 10,
section 9](10-Cameras-And-Depth.md#9-the-depth-buffer), the depth buffer; [Chapter 15, section 5](15-Materials-And-Textures.md#5-textures-on-the-gpu), mip levels; [Chapter 18,
section 5](18-Anti-Aliasing.md#5-resolving-under-dynamic-rendering), how depth is resolved; and Chapter 24, a view for each mip level of an image.

---

<a id="grass-generation-occlusion"></a>

# Part 2 — Optional: occlusion culling (section 9)

## 9. Occlusion culling against last frame's depth

Fly down until your eye is 30 or 40 cm above the ground, and look into the meadow. You see
the blades in front of you, and hardly any of those behind them. They are all made and drawn
all the same. Then the depth test throws them away, pixel by pixel.

To leave something out because it is hidden is called **occlusion culling**. The generation
pass can do it if it knows how far away the nearest thing is at every pixel. That is what
the depth image holds.

**Work it out:**

1. Why can it not be the depth image of *this* frame?
2. So you take the last one. You want to look up a blade in it. What do you need for that
   besides the image?

<details>
<summary>Check your answers</summary>

1. When the pass runs, nothing of this frame has been drawn yet. The blades that it is to
   judge would have to be in the image first.
2. The camera that has seen it. A place in the world is at another place in the old picture
   than in the new one. The matrices of the last frame say where.

</details>

### One number for many pixels

The ball around a blade that stands 10 m away is about 70 pixels wide. For each blade the
shader would have to read thousands of depths. So it needs one number for a whole block of
pixels.

**Work it out:** four pixels have the depths 0.2, 0.3, 0.6 and 0.4. A blade would cover all
four, and its nearest point is at 0.55. (0 is near, 1 is far.) Is it hidden? Which *one*
number of the four gives you the right answer: the nearest, the average, or the farthest?

<details>
<summary>Check your answer</summary>

It can be seen. In the third pixel the nearest thing so far is at 0.6, and the blade is in
front of it. With the nearest, 0.2, you would call it hidden, and with the average, 0.375,
too. Only the farthest is safe. What is farther away than the farthest is behind all four.

</details>

And blades have all sizes. A near one covers a large piece of the picture, a far one a few
pixels. So make blocks of all sizes: two pixels wide, four, eight, and so on, until a single
number stands for the whole picture. That is a mip chain, in which every texel keeps the
*farthest* of the four below it. It is called a depth pyramid, or Hi-Z.

**Work it out:** make both levels for this picture of 4 × 4 depths:

```text
 0.2 0.3 | 0.9 0.9
 0.6 0.4 | 0.8 0.7
 --------+--------
 0.5 0.5 | 0.3 0.8
 0.5 0.4 | 0.2 0.1
```

One blade covers the upper left quarter, and its nearest point is at 0.7. Another one, just
as near, covers the whole picture. At which level do you look for each of them, and is it
hidden?

<details>
<summary>Check your answers</summary>

![A 4 by 4 depth image reduced to level 0, 2 by 2, and level 1, 1 by 1. Each texel keeps the largest, farthest, of the four below it: level 0 holds 0.6, 0.9, 0.5 and 0.8, and level 1 holds 0.9.](images/depth-pyramid-by-hand.svg)

For the first one a texel of level 0 is enough, and it says 0.6. Everything there is nearer
than 0.7, so the blade is hidden. For the second one it takes level 1, which says 0.9.
Somewhere in the picture the blade may be in front. It stays.

</details>

<a id="ch26-farthest-of-four"></a>

### Attempt CH26-farthest-of-four: one level out of the one below

Write `Shaders/Grass/GrassDepthReduce.comp.glsl`. It makes one level. Level 0 is half as
large as the depth image, and is made from it. Every other level is half as large as the one
below, and is made from that one.

- Workgroups of 8 × 8, one invocation for each texel of the *new* level.
- Set 0 has two bindings: 0 is `source`, a `sampler2D`, and 1 is `target`, a
  `writeonly image2D` with the format `r32f`.
- `texelFetch(source, texel, 0)` reads one texel, without a filter.
- **The trap:** Vulkan rounds the size of a level down. From 45 texels come 22. No block of
  two reaches the last column then.

**Acceptance:** on paper: the level below has 45 × 23 texels. How large is the new one, and
which columns does its last texel look at? Then Checkpoint 14.

**Transfer:** what happens to a blade if the last column is simply forgotten?

<details>
<summary>Hint 1: a block</summary>

Texel (x, y) looks at the columns 2x and 2x + 1, and at the rows 2y and 2y + 1.

</details>

<details>
<summary>Hint 2: what is left over</summary>

The last texel of a row takes everything up to the last column of the source. The last one
of a column does the same.

</details>

<details>
<summary>Hint 3: where to begin</summary>

Begin with 0, the nearest depth there is, and take the larger one each time.

</details>

<details>
<summary>Worked solution: <code>GrassDepthReduce.comp.glsl</code></summary>

```glsl
// Shaders/Grass/GrassDepthReduce.comp.glsl - one level of the depth pyramid (Chapter 26 section 9).
// Each texel keeps the FARTHEST depth of the 2x2 block below it: anything behind
// that is behind everything the block saw.
#version 450

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0) uniform sampler2D source;                 // the level below, or the depth image
layout(set = 0, binding = 1, r32f) uniform writeonly image2D target;   // this level

void main()
{
    ivec2 texel      = ivec2(gl_GlobalInvocationID.xy);
    ivec2 targetSize = imageSize(target);
    if (any(greaterThanEqual(texel, targetSize))) { return; }

    // A mip level is half the one below, rounded DOWN, so an odd source has a
    // column or row no 2x2 block reaches. The last texel of each row and column
    // takes whatever is left, and nothing is skipped.
    ivec2 sourceSize = textureSize(source, 0);
    ivec2 first      = texel * 2;
    ivec2 last       = min(mix(first + 1, sourceSize - 1, equal(texel, targetSize - 1)), sourceSize - 1);

    float farthest = 0.0;
    for (int y = first.y; y <= last.y; ++y)
    {
        for (int x = first.x; x <= last.x; ++x)
        {
            farthest = max(farthest, texelFetch(source, ivec2(x, y), 0).r);
        }
    }
    imageStore(target, texel, vec4(farthest));
}
```

From 45 × 23 come 22 × 11. The last texel of a row is number 21, and it looks at the columns
42, 43 and 44.

**The transfer.** If the only thing far away is in that column, nobody knows about it. A
blade that you see there, at the right edge, would count as hidden. Grass would be missing.

</details>

### The image

The pyramid has the format `R32_SFLOAT` and half the size of the window. It is written as a
storage image and read as a texture, in turn, so it stays in the layout `GENERAL` from
beginning to end.

**Work it out:** the window has 1280 × 720 pixels. How large are the levels, and how many are there?

<details>
<summary>Check your answer</summary>

640 × 360, 320 × 180, 160 × 90, 80 × 45, 40 × 22, 20 × 11, 10 × 5, 5 × 2, 2 × 1, 1 × 1. That
makes 10. The rule is ⌊log2 of the longer side⌋ + 1, and log2 of 640 is 9.3.

</details>

It depends on the size of the window. So for the first time `Resize` of this demo has
something to do. It also runs once right after `Setup`, before the first frame (Chapter 9,
section 2). So there is always a pyramid when somebody wants to read it.

**Write it.** You know all the pieces from Chapter 24:

- `CreateOcclusionObjects`, for `Setup`: what does not depend on the window. A sampler
  without a filter, a set layout with the two bindings, 16 sets, a pipeline layout and the
  pipeline.
- `CreatePyramid`: the image with all its levels; one view of all of them, for the
  generation pass; one view for each, for the reduction; the layout; and the descriptors.
  The first reduction reads the depth image, and every other one the level below.
- `DestroyPyramid`, and `Resize`, which calls both.
- Binding 5 of set 1: the whole pyramid, for the compute stage.

<details>
<summary>The pyramid's image, and what belongs to it</summary>

In `GrassDemo.h`, below `CreateStones`:

```cpp
    InitializationResult CreateOcclusionObjects();                                     // section 9 (optional)
    InitializationResult CreatePyramid(const vulkan_graphics::SceneTargets& targets);  // section 9, from Resize
    void                 DestroyPyramid();                                             // section 9
```

beside the other constants:

```cpp
    static constexpr uint32_t MAX_PYRAMID_LEVELS   = 16;  // section 9: enough for a 65536-pixel-wide window
```

and below `m_statistics`:

```cpp
    // Section 9 (optional): last frame's depth as a pyramid of farthest depths.
    VkImage                      m_pyramid           = VK_NULL_HANDLE;
    VmaAllocation                m_pyramidAllocation = VK_NULL_HANDLE;
    VkImageView                  m_pyramidView       = VK_NULL_HANDLE;   // every level: what the generation pass samples
    std::vector<VkImageView>     m_pyramidLevelViews;                    // one per level: what the reduce pass writes
    VkExtent2D                   m_pyramidExtent{};
    uint32_t                     m_pyramidLevels     = 0;
    bool                         m_pyramidValid      = false;            // holds a finished frame's depth
    glm::mat4                    m_previousViewProjection{ 1.0f };       // the camera that depth was drawn from
    VkSampler                    m_nearestSampler    = VK_NULL_HANDLE;
    VkDescriptorSetLayout        m_reduceSetLayout   = VK_NULL_HANDLE;
    VkDescriptorPool             m_reducePool        = VK_NULL_HANDLE;
    std::array<VkDescriptorSet, MAX_PYRAMID_LEVELS> m_reduceSets{};      // one per level; the first m_pyramidLevels written
    VkPipelineLayout             m_reduceLayout      = VK_NULL_HANDLE;
    VkPipeline                   m_reducePipeline    = VK_NULL_HANDLE;
```

In `GrassDemo.cpp`, below `CreateStones`:

```cpp
// Section 9: what the depth pyramid needs whatever the window's size - a sampler,
// and the reduce pass's set layout, pool, pipeline layout, and pipeline.
InitializationResult GrassDemo::CreateOcclusionObjects()
{
    const VkDevice device = m_context.vulkan.device;

    // texelFetch ignores filtering, but a combined image sampler needs one.
    const VkSamplerCreateInfo samplerInfo{
        .sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter    = VK_FILTER_NEAREST,
        .minFilter    = VK_FILTER_NEAREST,
        .mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .maxLod       = VK_LOD_CLAMP_NONE,
    };
    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1,   // source
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
        { .binding = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .descriptorCount = 1,           // target
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
    };
    VkSampler createdNearestSampler = VK_NULL_HANDLE;
    if (vkCreateSampler(device, &samplerInfo, nullptr, &createdNearestSampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateSampler failed for the depth pyramid.");
    }
    m_nearestSampler = createdNearestSampler;
    // A set for every level the largest window could have, made once: CreatePyramid writes as many as
    // this window's pyramid has levels, and the rest wait unused.
    if (!createDescriptorSets(m_context.vulkan, bindings, m_reduceSetLayout, m_reducePool, m_reduceSets))
    {
        return InitializationResult::failure("Creating the depth pyramid's descriptor sets failed.");
    }

    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1,
        .pSetLayouts    = &m_reduceSetLayout,
    };
    VkPipelineLayout createdReduceLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(device, &layoutInfo, nullptr, &createdReduceLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the depth pyramid.");
    }
    m_reduceLayout = createdReduceLayout;
    m_reducePipeline = createComputePipeline(device, m_context.pipelineCache, "Grass/GrassDepthReduce.comp.spv",
                                             m_reduceLayout);
    if (m_reducePipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the depth pyramid pipeline failed.");
    }
    return InitializationResult::success();
}
```

In `Setup`, below the timestamps:

```cpp
    if (auto result = CreateOcclusionObjects(); !result) { return result; }   // section 9 (optional)
```

In `GrassDemo.cpp`, below `CreateOcclusionObjects`:

```cpp
// Section 9: the pyramid, sized from the window - level 0 is half the depth image,
// rounded up, and every level after is Vulkan's usual half, rounded down.
InitializationResult GrassDemo::CreatePyramid(const SceneTargets& targets)
{
    VulkanContext& vulkan = m_context.vulkan;
    m_pyramidExtent = { std::max(1u, (targets.extent.width + 1) / 2), std::max(1u, (targets.extent.height + 1) / 2) };
    m_pyramidLevels = static_cast<uint32_t>(std::floor(std::log2(static_cast<float>(
                          std::max(m_pyramidExtent.width, m_pyramidExtent.height))))) + 1;
    m_pyramidLevels = std::min(m_pyramidLevels, MAX_PYRAMID_LEVELS);

    const VkImageCreateInfo imageInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = VK_FORMAT_R32_SFLOAT,
        .extent        = { m_pyramidExtent.width, m_pyramidExtent.height, 1 },
        .mipLevels     = m_pyramidLevels,
        .arrayLayers   = 1,
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocationInfo{ .usage = VMA_MEMORY_USAGE_AUTO };
    if (vmaCreateImage(vulkan.allocator, &imageInfo, &allocationInfo, &m_pyramid, &m_pyramidAllocation, nullptr) != VK_SUCCESS)
    {
        return InitializationResult::failure("vmaCreateImage failed for the depth pyramid.");
    }

    // One view of every level for the generation pass, and one per level for the reduce pass.
    VkImageViewCreateInfo viewInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = m_pyramid,
        .viewType         = VK_IMAGE_VIEW_TYPE_2D,
        .format           = VK_FORMAT_R32_SFLOAT,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, m_pyramidLevels, 0, 1 },
    };
    VkImageView createdPyramidView = VK_NULL_HANDLE;
    if (vkCreateImageView(vulkan.device, &viewInfo, nullptr, &createdPyramidView) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateImageView failed for the depth pyramid.");
    }
    m_pyramidView = createdPyramidView;
    m_pyramidLevelViews.assign(m_pyramidLevels, VK_NULL_HANDLE);
    for (uint32_t level = 0; level < m_pyramidLevels; ++level)
    {
        viewInfo.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, level, 1, 0, 1 };
        VkImageView createdPyramidLevelView = VK_NULL_HANDLE;
        if (vkCreateImageView(vulkan.device, &viewInfo, nullptr, &createdPyramidLevelView) != VK_SUCCESS)
        {
            return InitializationResult::failure("vkCreateImageView failed for a depth pyramid level.");
        }
        m_pyramidLevelViews[level] = createdPyramidLevelView;
    }

    // GENERAL from the start and for good: storage writes and sampled reads both
    // work in it, and the generation pass's descriptor names it.
    if (auto result = immediateSubmit(vulkan, [&](VkCommandBuffer commandBuffer) {
        transitionImage(commandBuffer, m_pyramid, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    }); !result) { return result; }

    // The reduce pass's sets, one per level: level 0 reads the depth image, every other level the one below.
    for (uint32_t level = 0; level < m_pyramidLevels; ++level)
    {
        const VkDescriptorImageInfo source{
            .sampler     = m_nearestSampler,
            .imageView   = level == 0 ? targets.depthView : m_pyramidLevelViews[level - 1],
            .imageLayout = level == 0 ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_GENERAL,
        };
        const VkDescriptorImageInfo target{ .imageView = m_pyramidLevelViews[level], .imageLayout = VK_IMAGE_LAYOUT_GENERAL };
        const VkWriteDescriptorSet writes[] = {
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_reduceSets[level], .dstBinding = 0,
              .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &source },
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_reduceSets[level], .dstBinding = 1,
              .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &target },
        };
        vkUpdateDescriptorSets(vulkan.device, 2, writes, 0, nullptr);
    }

    // And the generation pass's binding 5, in both frames' sets.
    const VkDescriptorImageInfo pyramidInfo{
        .sampler = m_nearestSampler, .imageView = m_pyramidView, .imageLayout = VK_IMAGE_LAYOUT_GENERAL };
    for (VkDescriptorSet set : m_grassSets)
    {
        const VkWriteDescriptorSet write{
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = set, .dstBinding = 5,
            .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &pyramidInfo };
        vkUpdateDescriptorSets(vulkan.device, 1, &write, 0, nullptr);
    }

    m_pyramidValid = false;   // nothing reduced into it yet
    return InitializationResult::success();
}
```

```cpp
void GrassDemo::DestroyPyramid()
{
    for (VkImageView view : m_pyramidLevelViews)
    {
        vkDestroyImageView(m_context.vulkan.device, view, nullptr);
    }
    m_pyramidLevelViews.clear();
    vkDestroyImageView(m_context.vulkan.device, m_pyramidView, nullptr);
    if (m_pyramid != VK_NULL_HANDLE)
    {
        vmaDestroyImage(m_context.vulkan.allocator, m_pyramid, m_pyramidAllocation);
    }
    m_pyramidView       = VK_NULL_HANDLE;
    m_pyramid           = VK_NULL_HANDLE;
    m_pyramidAllocation = VK_NULL_HANDLE;
    m_pyramidValid      = false;
}
```

In place of `Resize`:

```cpp
// The depth pyramid is the one window-sized thing the grass owns (section 9).
// Resize runs after a vkDeviceWaitIdle, so the old one can go at once.
InitializationResult GrassDemo::Resize(const SceneTargets& targets)
{
    DestroyPyramid();
    return CreatePyramid(targets);
}
```

In `CreateDescriptors`, below binding 4. (The pool counts it by itself. `CreatePyramid`
fills it in, so it is not among the `writes` here.)

```cpp
        { .binding = 5, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1,   // section 9
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
```

In `Teardown`, as its first lines, below `device`:

```cpp
    DestroyPyramid();                                              // section 9
    vkDestroyPipeline(device, m_reducePipeline, nullptr);
    vkDestroyPipelineLayout(device, m_reduceLayout, nullptr);
    vkDestroyDescriptorPool(device, m_reducePool, nullptr);
    vkDestroyDescriptorSetLayout(device, m_reduceSetLayout, nullptr);
    vkDestroySampler(device, m_nearestSampler, nullptr);
    m_reducePipeline  = VK_NULL_HANDLE;
    m_reduceLayout    = VK_NULL_HANDLE;
    m_reducePool      = VK_NULL_HANDLE;
    m_reduceSetLayout = VK_NULL_HANDLE;
    m_nearestSampler  = VK_NULL_HANDLE;
```

</details>

Run `GenerateProjects.bat`, build, and pull the window larger and smaller. The meadow is the
same, and validation says nothing. If it says `VUID-VkImageCreateInfo-mipLevels-00958`,
there is one level too many.

### Made anew in every frame

The depth image belongs to the scene pass. A compute shader reads it after the pass, as
Chapter 22's light does. Whoever borrows it hands it back as it was, before the next frame's
pass begins.

**Work it out:** `RecordDepthPyramid` runs behind the scene pass, with one dispatch for each
level. It needs four barriers. For each, say what came before and what comes after:

1. The depth image becomes something that a shader reads. Who has written it last, with one
   sample for each pixel? And who with four? (Chapter 18, section 5)
2. The pyramid is about to be written. From the next step on somebody will have read it
   before that, in the same frame. Who?
3. Behind each level.
4. The depth image goes back.

<details>
<summary>Check your answers</summary>

| | What came before | What comes after |
| --- | --- | --- |
| 1 | with one sample the depth test, in `EARLY_` and `LATE_FRAGMENT_TESTS`. With more it is the resolve, and that runs in `COLOR_ATTACHMENT_OUTPUT`, for depth, too. So both | `COMPUTE_SHADER`, `SHADER_SAMPLED_READ`; layout `DEPTH_ATTACHMENT_OPTIMAL` → `SHADER_READ_ONLY_OPTIMAL` |
| 2 | the generation pass will have read it, `COMPUTE_SHADER`. A read leaves nothing behind | `COMPUTE_SHADER` writes it |
| 3 | `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE` | the next level reads it. Behind the last level it is the next frame's generation pass |
| 4 | `COMPUTE_SHADER` has read it | the depth test of the next frame; layout back |

</details>

<details>
<summary><code>RecordDepthPyramid</code>, and its call</summary>

In `GrassDemo.h`, below `DestroyPyramid`:

```cpp
    void RecordDepthPyramid(VkCommandBuffer commandBuffer, const vulkan_graphics::SceneTargets& targets);   // section 9
```

In `GrassDemo.cpp`, above `Record`:

```cpp
// Section 9: after the scene pass, the depth it left reduced level by level.
void GrassDemo::RecordDepthPyramid(VkCommandBuffer commandBuffer, const SceneTargets& targets)
{
    // Depth: attachment to sampled. Its last writer is the depth test at 1x and the
    // resolve at 2x and up (Chapter 18), so the source is both stages.
    transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT |
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);

    // The pyramid: this frame's generation pass sampled it, and now it is rewritten.
    // A write after a read: wait for the reads, nothing to flush.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_reducePipeline);
    for (uint32_t level = 0; level < m_pyramidLevels; ++level)
    {
        const uint32_t width  = std::max(1u, m_pyramidExtent.width >> level);
        const uint32_t height = std::max(1u, m_pyramidExtent.height >> level);
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_reduceLayout,
                                0, 1, &m_reduceSets[level], 0, nullptr);
        vkCmdDispatch(commandBuffer, groupCount(width, 8), groupCount(height, 8), 1);

        // This level's writes, before the next level samples them - and, after the
        // last, before next frame's generation pass does.
        memoryBarrier(commandBuffer,
                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }

    // The return trip: depth back to an attachment once the reads are done. It
    // chains into beginScenePass's own depth barrier next frame (Chapter 21 section 5).
    transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);
}
```

In `Record`, below `handBackSceneTarget`:

```cpp
    // Section 9: this frame's depth, reduced for the next frame's generation pass.
    RecordDepthPyramid(commandBuffer, frame.targets);
    m_previousViewProjection = projection * view;
    m_pyramidValid           = true;
```

A depth is worth nothing without the camera that has seen it. So its matrix is kept with it.

</details>

### Checkpoint 14: nothing to see

Build. The picture has not changed, at 1× and at 4× MSAA, and there is no message, also when
you pull the window larger and smaller. (With RenderDoc you can look at each level: Chapter
34, section 3.)

Whether the levels are right, nothing shows you here. Checkpoint 15 will. The barriers you
can test now. **Predict** what the layer says in these two cases, then try them:

- barrier 3 is missing;
- at 4× MSAA, barrier 1 has no `COLOR_ATTACHMENT_OUTPUT` and no `COLOR_ATTACHMENT_WRITE`.

<details>
<summary>What it says</summary>

The first time `SYNC-HAZARD-READ-AFTER-WRITE` at the next level's dispatch. The second time
`SYNC-HAZARD-WRITE-AFTER-WRITE` at the barrier itself: it changes the layout while the
resolve may still be writing. At 1× the same mistake is silent, because the depth test has
written there.

Barriers 2 and 4 are silent whenever you take them out. Other barriers of the frame happen
to do their work, too: the fourth one of section 4, and the first one here. That can change
with the next thing that you add to the frame, so they stay. (With Part 2 the layer also
says less about section 4's return trip. It names only the copy of the counters.)

Put everything back.

</details>

### Is it hidden?

> **Jump:** the pyramid shows the *last* frame. So you do not ask "is this blade hidden?"
> but "was the place where it stands hidden a moment ago?" As long as the camera moves
> slowly, both questions have the same answer.

<a id="ch26-reject-only-proven-occlusion"></a>

### Attempt CH26-reject-only-proven-occlusion: reject only proven occlusion

In `GrassGenerate.comp.glsl`, below `sphereInFrustum`:

```glsl
bool occluded(vec3 center, float radius);
```

It says `true` only if the ball was certainly hidden. The parameters get two new members for it:

```c
    /* Chapter 26 section 9 (optional): occlusion against last frame's depth. Zero without it. */
    mat4  occlusionViewProjection;  /* last frame's viewProjection: the one its depth was drawn with */
    vec4  occlusionPyramid;         /* xy: level 0's size in texels, z: its level count, w: 1 to test */
```

- Take the ball's box, and its eight corners through `occlusionViewProjection` into the
  picture. They give you a rectangle, from 0 to 1 in each direction, and the smallest depth
  of the eight.
- Choose the level at which this rectangle is no more than one texel wide and high. It can
  still lie across a border. So it touches at most two texels in each direction, and four
  reads are enough.
- The ball was hidden if its nearest depth is larger than all four.
- **In three cases you know nothing, and the blade has to stay.** Which are they?

**Acceptance:** on paper: at level 0 the rectangle is 13 texels wide. Which level do you
take? Then Checkpoint 15.

**Transfer:** you fly sideways past a stone. For which blades is the answer wrong, and for how long?

<details>
<summary>Hint 1: the rectangle</summary>

Begin with `low` = 1 and `high` = 0, and let each corner pull them apart with `min` and
`max`. Behind the division by `w` a place in the picture lies between −1 and 1. Times 0.5,
plus 0.5, it lies between 0 and 1.

</details>

<details>
<summary>Hint 2: the level</summary>

A texel of level L is 2^L texels of level 0 wide. You are looking for the smallest L for
which that is at least the width of the rectangle: `log2`, rounded up. `>> level` divides by
2^L.

</details>

<details>
<summary>Hint 3: the three cases</summary>

A corner that lies behind the last camera (`w` ≤ 0) has no place in the picture. A rectangle
that goes beyond the edge covers something that nobody has seen. And in the very first frame
there is no pyramid. The panel can also switch the test off. For both of these there is
`occlusionPyramid.w`.

</details>

<details>
<summary>Worked solution: <code>occluded</code></summary>

```glsl
// Section 9 (optional): is a sphere hidden behind last frame's depth? Project its
// bounding box with last frame's camera, find the pyramid level where that
// rectangle spans at most 2x2 texels, and compare its nearest depth with the
// farthest those texels saw.
bool occluded(vec3 center, float radius)
{
    if (grass.occlusionPyramid.w == 0.0) { return false; }

    vec2  low     = vec2(1.0);
    vec2  high    = vec2(0.0);
    float nearest = 1.0;
    for (int corner = 0; corner < 8; ++corner)
    {
        vec3 offset = vec3((corner & 1) != 0 ? radius : -radius,
                           (corner & 2) != 0 ? radius : -radius,
                           (corner & 4) != 0 ? radius : -radius);
        vec4 clip = grass.occlusionViewProjection * vec4(center + offset, 1.0);
        if (clip.w <= 0.0) { return false; }   // reaches behind last frame's camera: keep it
        vec3 ndc = clip.xyz / clip.w;
        low      = min(low, ndc.xy * 0.5 + 0.5);
        high     = max(high, ndc.xy * 0.5 + 0.5);
        nearest  = min(nearest, ndc.z);
    }
    // Partly off last frame's screen: no depth there to hide behind.
    if (any(lessThan(low, vec2(0.0))) || any(greaterThan(high, vec2(1.0)))) { return false; }

    // In level 0's texels, then shifted down to the level where the rectangle is
    // at most one texel wide. A level's last texel holds the remainder, so clamp.
    // (The level's size is Vulkan's mip rule, computed rather than asked with
    // textureSize: cheaper, and a level that differs between invocations is a corner
    // some drivers get wrong.)
    vec2  span  = (high - low) * grass.occlusionPyramid.xy;
    int   level = int(min(ceil(log2(max(max(span.x, span.y), 1.0))), grass.occlusionPyramid.z - 1.0));
    ivec2 size  = max(ivec2(grass.occlusionPyramid.xy) >> level, ivec2(1));
    ivec2 a     = min(ivec2(low * grass.occlusionPyramid.xy) >> level, size - 1);
    ivec2 b     = min(ivec2(high * grass.occlusionPyramid.xy) >> level, size - 1);

    float farthest = max(max(texelFetch(depthPyramid, a, level).r, texelFetch(depthPyramid, ivec2(b.x, a.y), level).r),
                         max(texelFetch(depthPyramid, ivec2(a.x, b.y), level).r, texelFetch(depthPyramid, b, level).r));
    return nearest > farthest;
}
```

log2 of 13 is 3.7. So it is level 4, where a texel is 16 texels of level 0 wide.

**The transfer.** It is wrong for those that were behind the stone in the last frame and are
beside it now. They are missing for one frame. In the next one the pyramid shows the stone
in its new place, and they are there.

</details>

### Marked, not left out

If `occluded` is wrong, grass is missing somewhere, and missing grass is hard to notice. So
do not leave anything out yet. Mark the hidden blades and paint them red, in the view `LOD`.

**Predict:** you stand still, and everything is right. How much red do you see?

<details>
<summary>Check your answer</summary>

None. What is hidden you do not see, and so you do not see that it is red. The number on the
panel says how many there are.

</details>

A blade has no room for a mark. But its facing is an angle, and ten full turns more change
nothing about it.

<details>
<summary>The mark, the count, and what the shader has to know</summary>

In `GrassTypes.h`, below `using shared::vec4;`:

```c
    using shared::mat4;
```

The two members above go to the end of `GrassParameters`. In `GrassCounters` two lines take
the place of the padding:

```c
    uint occluded;        /* section 9: candidates the depth pyramid hid */
    uint padding0;
```

and the first of these two takes the place of the old check. The second one is new:

```c
    static_assert(sizeof(GrassParameters) == 352, "GrassParameters layout drifted.");
    static_assert(offsetof(GrassParameters, occlusionViewProjection) == 272, "GrassParameters alignment drifted.");
```

In `GrassCompute.glsl`:

```glsl
layout(set = 1, binding = 5)                   uniform sampler2D    depthPyramid;   // section 9
```

In `GrassBegin.comp.glsl`:

```glsl
    counters.occluded    = 0u;
```

In `GrassGenerate.comp.glsl`, in `main`, below the test with the ball:

```glsl
    // For now: a hidden blade is only marked, with ten full turns too many.
    bool hidden = occluded(root, shape.x + shape.y);
    if (hidden) { atomicAdd(counters.occluded, 1u); }
```

and in place of the line with the facing:

```glsl
    blade.rootAndFacing = vec4(root, randomFloat(state) * 6.2831853 + (hidden ? 62.831853 : 0.0));
```

In `Grass.vert.glsl`, below the `if` and `else` for `debugColor`:

```glsl
    if (blade.rootAndFacing.w > 62.0) { debugColor = vec3(0.9, 0.0, 0.0); }   // for now: this one would be missing
```

In `GrassDemo.h`, at the end of `GrassSettings`, and below `lodCount`:

```cpp
    bool      occlusionCulling  = true;     // section 9 (optional)
```

```cpp
    uint32_t occluded     = 0;    // section 9
```

In `WriteFrameBuffers`, at the end of `parameters`:

```cpp
        // Section 9: last frame's camera, and whether its pyramid may be trusted.
        .occlusionViewProjection = m_previousViewProjection,
        .occlusionPyramid        = { static_cast<float>(m_pyramidExtent.width), static_cast<float>(m_pyramidExtent.height),
                                     static_cast<float>(m_pyramidLevels),
                                     m_pyramidValid && m_settings.occlusionCulling && !m_settings.freezeCulling ? 1.0f : 0.0f },
```

In `ReadStatistics`:

```cpp
    m_statistics.occluded    = counters.occluded;
```

In the panel, below the times, and below "Freeze culling":

```cpp
        ImGui::Text("Occluded %u", statistics.occluded);   // section 9
```

```cpp
            ImGui::Checkbox("Occlusion culling", &settings.occlusionCulling);   // section 9
```

</details>

**Work it out:** the last member switches the test off while culling is frozen. Why must it?

<details>
<summary>Check your answer</summary>

Then the grass belongs to the frozen camera, but the depth image shows what *you* see from
somewhere else. A blade that is hidden from you is not hidden from the other camera.

</details>

### Checkpoint 15: how much red?

Build, and set **View** to `LOD`.

- From where you start, about 9,000 of the 104,000 blades are hidden, and there is no red.
- Click into the picture, and go down to 30 or 40 cm above the ground. Now it is about three
  quarters of them, because the blades in front hide those behind. In which direction you
  look makes a large difference. Look level, and it is a little more than half of them. Look
  level and to the right, and it is a little more than a third.
- Now fly sideways, as fast as you can (Shift), past a stone. **What do you see beside it?**
- **What would a wrong test look like?** In the reduction, keep the *nearest* depth for once:

```glsl
    float farthest = 1.0;                                  // a trial: the nearest
    // ... and in the loop:
            farthest = min(farthest, texelFetch(source, ivec2(x, y), 0).r);
```

<details>
<summary>What you see</summary>

Beside the stone there may be a flash of red: blades that come out from behind it. That is
the frame in which they would be missing.

With the nearest depth most of the meadow is red, although you stand still. Wherever a block
of pixels has something near in it, everything behind counts as hidden. That is so for nine
of ten blades. Put the farthest back.

</details>

### Now leave them out

In `main` of `GrassGenerate.comp.glsl`, in place of the mark:

```glsl
    if (occluded(root, shape.x + shape.y))
    {
        atomicAdd(counters.occluded, 1u);
        return;
    }
```

The line with the facing is the old one again, and in `Grass.vert.glsl` the red line goes:

```glsl
    blade.rootAndFacing = vec4(root, randomFloat(state) * 6.2831853);
```

<a id="grass-generation-occlusion-checkpoint"></a>

### Checkpoint 16: what it saves

Build in Release. Stand still, and tick **Occlusion culling** on and off. The counts of LOD
0 and LOD 1 change, and the picture does not.

**Work it out:** what does the test cost, and what does it save? For which of the two does
it matter how many blades are hidden?

<details>
<summary>Check your answer</summary>

It costs the pyramid once in every frame, and eight corners and four reads for *every* blade
that is still there after the ball. It saves 7 or 15 vertices for each *hidden* one. So it
depends on how many are hidden. With 9 of 100 it hardly pays. With half of them, near the
ground, it may. In a forest, or behind a wall, it is another matter.

Compare the times on your panel, in both places. (The pyramid is made also when the box is
not ticked, and it is in none of the three times.)

</details>

<details>
<summary>Is it really the same picture?</summary>

If you compare two pictures pixel by pixel, a few single pixels are different, with the box
ticked or not. Two blades can cross at exactly the same depth. Then the one that is drawn
first stays. Which one that is depends on their places in the list, and these depend on the
order in which the invocations come to `atomicAdd`. That can be another one in every frame.
There are drivers that keep the same order every time, such as lavapipe, which runs on the
CPU. There you find no such pixel. (RenderDoc can save the two pictures: Chapter 34, section
3. Save two with nothing changed first. Then you know how many pixels differ anyway.)

With more than one sample, a pixel at the edge of a stone can also get the depth of the
stone, although part of it shows the meadow. Chapter 18, section 3 takes the farthest sample
where the graphics card can do that. Where it cannot, a blade that you would have seen only
in such a pixel can be missing.

</details>

**What is left** is the one frame in which a blade is missing when it comes out from behind
something. Large programs do the work in two steps. They draw what was visible in the last
frame, make a pyramid of *this* frame's depth from it, test once more what has been left
out, and draw what is visible after all. That is the next step, if you want to go on here.

---

## If something goes wrong

- **Holes in the grass that stay while you stand still.** Mark the blades again, and look
  where the red is. Then check the size of the level, the last column and row, and that the
  test stays off until there is a pyramid.
- **Everything is hidden, or nothing.** Look at `<` and `>` in the last line of `occluded`:
  a larger depth is farther away.
- **A message about the layout of the depth image.** Barrier 1 or 4 has the wrong old layout.

## Exit check

- [ ] While you stand still, ticking the box changes the counts and not the picture.
- [ ] In the program with the red mark no red is seen while you stand still. With the
      nearest depth in the reduction there is some.
- [ ] Pulling the window larger and smaller gives no message, at 1× and at 4×.
- [ ] At 4×, barrier 1 without its two color flags reports `SYNC-HAZARD-WRITE-AFTER-WRITE`.

Next: [27 — Grass III: The Look](27-Grass-Look.md)
