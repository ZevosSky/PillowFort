# 61 — Bloom

**Goal:** a lamp that shines. In your pictures it is a white patch, no brighter than a sheet
of paper. You let its light spill over its edge. A first glow takes fifteen lines, and you
will not be happy with it. The rest of the page repairs it, fault by fault, until you have
the finished program's own bloom.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, end of section 1 | A loop in the composite's shader | The lamp glows. What is wrong? |
| 2, end of section 2 | A picture of a single pixel, and its way into the composite | That pixel |
| 3, in section 3 | A pass of your own, with two barriers | Colors over the room |
| 4, end of section 3 | Descriptor sets | The room, from a smaller picture |
| 5, end of section 4 | Which light may glow | The lamp alone, and a line that has to go |
| 6, in section 5 | Six sizes | The smallest of them |
| 7, end of section 5 | The way back | A wide glow, and a grey that finds a mistake |
| 8, end of section 6 | Which picture the composite reads | One level, none, and a new window size |
| 9, end of section 7 | Two color controls | Warm, cold and grey |

**Form:** typed into your own program from its own text. Nothing is supplied.

**GPU idea:** a chain of small passes. Each one reads the picture that the one before it has
drawn, and small pictures make a wide blur cheap.

**Read after:** [Chapter 20](20-Compute-Fundamentals.md). Then go on to [21 — GPU Particles](21-GPU-Particles.md). You do not need
[Chapter 59](59-Exposure-That-Adapts.md). If you have typed it, its lines stay where they are.

**ROADMAP:** step 21+ — a renderer refinement.

**Module:** `pf::vulkan_graphics`: a new class, `Bloom`, which `VulkanRenderer` owns.

**Prerequisites:**

- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer): the three questions behind a barrier.
- Chapter 8: the composite ([section 4](08-Resources-And-Descriptors.md#4-getting-the-offscreen-image-to-the-screen)), its descriptor set and when you may change one
  ([section 6](08-Resources-And-Descriptors.md#6-descriptor-sets)).
- [Chapter 9, section 8](09-Demo-Harness.md#8-the-second-demo): the Gradient demo. Here it is the plain grey that you measure with.
- [Chapter 16, section 6](16-Lights.md#6-exposure-and-the-tone-curve): stops, the curves, and the Tone mapping panel.
- [Chapter 20, section 4](20-Compute-Fundamentals.md#4-storage-images): `AllocatedImage` and `destroyImage`.

## Where this page's code goes

| File | What happens there |
| --- | --- |
| **New:** `Source/PillowFort/VulkanGraphics/Bloom.h`, `Bloom.cpp` | Sections 2 to 7: the class |
| **New:** `Shaders/Bloom/Bloom.frag.glsl` | Sections 3 to 5: one shader for all of its passes |
| `VulkanRenderer.h`, `VulkanRenderer.cpp` beside the class | Sections 2, 3 and 6: it owns a `Bloom` |
| `Shaders/Composite/Composite.frag.glsl`, `Shaders/Include/SharedShaderTypes.h` | Sections 1, 2 and 7: what the composite adds |
| `Source/SandboxGame/Main.cpp` | The rows of the panel |

Section 7 also touches `ToneMapping` and `DemoPanel`.

---

## 1. A glow in fifteen lines

Open the Cornell box:

```powershell
& .\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe --demo USD --scene CornellBox.usda
```

Make the window large, and move the panels aside. In the panel **USD viewer** untick **Light
gizmos**, after each start: the yellow circle and its line are only marks. Under the black
ceiling hangs a lamp.

**Work it out:** the file gives the lamp the light (17, 12, 4), and that stands in the
scene's image. The curve is "Raw (clamp)", which cuts off at 1. What color is the lamp on
the screen? What color would a sheet of paper have that sends out (1, 1, 1)? And both of
them at −3 stops? Then drag the exposure, and look at the lamp.

<details>
<summary>Check your answer</summary>

At 0 stops both are plain white. At −3 stops every number is divided by 8. The lamp is at
(2.1, 1.5, 0.5) then, and comes out as (255, 255, 188), a light yellow. The paper is a dark
grey, 99.

So the picture at 0 stops hides which one is the lamp.

</details>

In a lens, and in your eye, a little of the light goes astray and lands beside the place
where it belongs. Beside paper you never notice it, but around a lamp it is a glow, and that
is how you know the lamp. A program has to add it. This is called **bloom**.

The straight way is a loop: each pixel also gets a small share of all the light around it.
In `Composite.frag.glsl`, above `main`:

```glsl
// For now (Chapter 61): the mean of all pixels that are at most REACH away.
vec3 spread(vec2 center)
{
    const int REACH = 16;
    vec2 pixel = 1.0 / vec2(textureSize(sceneImage, 0));
    vec3 sum   = vec3(0.0);
    for (int y = -REACH; y <= REACH; ++y)
    {
        for (int x = -REACH; x <= REACH; ++x) { sum += texture(sceneImage, center + vec2(x, y) * pixel).rgb; }
    }
    return sum / float((2 * REACH + 1) * (2 * REACH + 1));
}
```

In `main`, the line that reads the scene becomes three. The glow is light, so it comes in
before the exposure, and long before the curve:

```glsl
    vec3 color = texture(sceneImage, uv).rgb;
    color += 0.08 * spread(uv);   // for now
    color *= settings.exposure;
```

### Checkpoint 1: it glows

Set the exposure back to 0, build, and look.

The ceiling around the lamp is lit, and the lamp shines. Now look closer:

1. What shape does the glow have, and where does it end?
2. In the panel **Frame**, choose `VK_PRESENT_MODE_IMMEDIATE_KHR`, so that the program does
   not wait for the screen. How long does a frame take? Take out the line with `spread`, and
   look again.
3. **Predict:** you want a glow that is twice as wide. How long will the frame take with a
   `REACH` of 32? Try it, in a small window. (A large one on a 4K screen has nine times as
   many pixels as 1280 × 720. And not more than 32: when one frame takes about two seconds,
   Windows resets the driver of the graphics card.)

<details>
<summary>Check your answers</summary>

1. It is a rectangle. It ends in straight lines, 16 pixels from the lamp. The loop reads a
   square. A pixel that is further away sees nothing of the lamp.

   ![The lamp of the Cornell box, enlarged: a white slab under a black ceiling, and around it a band of yellow light that gets darker outwards. The band ends in straight lines above and below.](images/61-loop.png)
2. Each pixel reads 33 · 33 = 1,089 others. In a window of 1280 × 720 that makes a billion
   reads for one frame. On an RTX 4060 Laptop a frame takes 4.4 ms, and 3.1 ms without the
   line. (The number jumps about, so look for a while. The 3.1 ms are the processor's, in a
   Debug build. The card works at the same time.)
3. Nearly four times as long, not twice: 65 · 65 = 4,225 reads. It takes 15.9 ms there.

</details>

A good glow reaches 60 pixels and more, and has no edge. This loop cannot pay for that. But
in a *small* picture of the scene one pixel covers many of yours, and there are few of them.
So bloom needs pictures of its own, and passes that draw them. And first of all it needs a
way into the composite.

---

## 2. A picture of one pixel

Take `spread` out again, and its line, too. The composite gets a second picture instead.
Under the line with `sceneImage`:

```glsl
layout(set = 0, binding = 1) uniform sampler2D bloomImage;
```

How much of it is added is a number from outside. It becomes the last member of the block
`settings`:

```glsl
    float bloomStrength;
```

and in `main`, between the two lines that stay, this one adds it. With a strength of 0 the
picture is not even read:

```glsl
    if (settings.bloomStrength > 0.0) { color += settings.bloomStrength * texture(bloomImage, uv).rgb; }
```

C++ fills the same block. In `SharedShaderTypes.h` the same line is the last member of
`ToneMapping`, and the check behind it says 12 now:

```c
    static_assert(sizeof(ToneMapping) == 12, "ToneMapping layout drifted.");   /* for now */
```

### The class

The pictures belong to a class. It starts with one, of a single pixel:

```cpp
// Source/PillowFort/VulkanGraphics/Bloom.h (Chapter 61)
#pragma once

#include "PillowFort/VulkanGraphics/VulkanResources.h"

namespace pf::vulkan_graphics {

struct BloomSettings
{
    bool enabled = false;
    float strength = 0.08f;
};

// The renderer owns one. Its commands go between the demo's and the composite's.
class Bloom
{
public:
    Bloom() = default;
    Bloom(const Bloom&) = delete;
    Bloom& operator=(const Bloom&) = delete;

    InitializationResult Initialize(const VulkanContext& context, VkPipelineCache cache);
    void Shutdown();
    VkDescriptorImageInfo BlackImage() const;

private:
    InitializationResult CreateImage(VkExtent2D extent, AllocatedImage& image);
    VulkanContext m_context{};
    VkSampler m_sampler = VK_NULL_HANDLE;
    AllocatedImage m_black;
};

} // namespace pf::vulkan_graphics
```

`CreateImage` will make all of them. You know each step from Chapter 8. `.usage` says what
will happen to such a picture: a pass draws into it, a shader reads it, and it is cleared.
The clear at the end is needed. A new image holds what was in that memory before, and the
composite may read it before anybody has drawn into it.

```cpp
// Source/PillowFort/VulkanGraphics/Bloom.cpp (Chapter 61)
#include "PillowFort/VulkanGraphics/Bloom.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

namespace pf::vulkan_graphics {

InitializationResult Bloom::CreateImage(VkExtent2D extent, AllocatedImage& image)
{
    const VkImageCreateInfo info{
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = VK_FORMAT_R16G16B16A16_SFLOAT,
        .extent = { extent.width, extent.height, 1 },
        .mipLevels = 1, .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    const VmaAllocationCreateInfo allocation{ .usage = VMA_MEMORY_USAGE_AUTO };
    if (vmaCreateImage(m_context.allocator, &info, &allocation, &image.image, &image.allocation, nullptr) != VK_SUCCESS)
    {
        return InitializationResult::failure("Creating a bloom image failed.");
    }
    const VkImageViewCreateInfo view{
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = image.image,
        .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = info.format,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
    };
    VkImageView createdView = VK_NULL_HANDLE;
    if (vkCreateImageView(m_context.device, &view, nullptr, &createdView) != VK_SUCCESS)
    {
        return InitializationResult::failure("Creating a bloom image view failed.");
    }
    image.view = createdView;
    // No image is ever read before somebody has written it: each one is cleared here.
    return immediateSubmit(m_context, [&](VkCommandBuffer commandBuffer) {
        transitionImage(commandBuffer, image.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        const VkClearColorValue black{ { 0.5f, 0.2f, 0.05f, 1.0f } };   // for now: orange
        const VkImageSubresourceRange range{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        vkCmdClearColorImage(commandBuffer, image.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &black, 1, &range);
        transitionImage(commandBuffer, image.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    });
}

} // namespace pf::vulkan_graphics
```

`Initialize` makes the sampler and the one pixel, and stands below:

```cpp
InitializationResult Bloom::Initialize(const VulkanContext& context, VkPipelineCache /*cache*/)   // for now without a name
{
    m_context = context;
    const VkSamplerCreateInfo sampler{
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = VK_FILTER_LINEAR, .minFilter = VK_FILTER_LINEAR,
        .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
    };
    VkSampler createdSampler = VK_NULL_HANDLE;
    if (vkCreateSampler(context.device, &sampler, nullptr, &createdSampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("Creating the bloom sampler failed.");
    }
    m_sampler = createdSampler;
    return CreateImage({ 1, 1 }, m_black);
}
```

Below that, what the composite needs to read the pixel, and the end:

```cpp
VkDescriptorImageInfo Bloom::BlackImage() const { return { m_sampler, m_black.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; }

void Bloom::Shutdown()
{
    if (m_context.device == VK_NULL_HANDLE) { return; }
    destroyImage(m_context, m_black);
    vkDestroySampler(m_context.device, m_sampler, nullptr);
    m_sampler = VK_NULL_HANDLE;
    m_context = {};
}
```

### The renderer

In `VulkanRenderer.h`, include `"PillowFort/VulkanGraphics/Bloom.h"`. In the public half:

```cpp
    BloomSettings& bloomSettings() { return m_bloomSettings; }
```

and below `m_toneMapping`:

```cpp
    Bloom m_bloom;
    BloomSettings m_bloomSettings;
```

In `VulkanRenderer.cpp`, first in `initialize`, right below `m_pipelineCache = cache;`:

```cpp
    if (auto result = m_bloom.Initialize(m_context, m_pipelineCache); !result) { return result; }
```

In `createCompositeObjects` the set gets two places. This stands where `binding` stood:

```cpp
    const std::array<VkDescriptorSetLayoutBinding, 2> bindings{{
        { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr },
        { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr },
    }};
```

and in `setLayoutInfo` the two lines about bindings become these. The pool holds two
descriptors now, so the 1 in `poolSize` becomes a 2:

```cpp
        .bindingCount = uint32_t(bindings.size()),
        .pBindings    = bindings.data(),
```

`writeCompositeSet` writes both places, in a loop, because only the picture differs:

```cpp
void VulkanRenderer::writeCompositeSet()
{
    const VkDescriptorImageInfo sceneInfo{
        .sampler     = m_linearClampSampler,
        .imageView   = m_sceneView,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };
    const VkDescriptorImageInfo bloomInfo = m_bloom.BlackImage();   // for now
    std::array<VkWriteDescriptorSet, 2> writes{};
    for (uint32_t binding = 0; binding < 2; ++binding)
    {
        writes[binding] = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, m_compositeSet, binding, 0, 1,
            VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, binding == 0 ? &sceneInfo : &bloomInfo, nullptr, nullptr };
    }
    vkUpdateDescriptorSets(m_device, uint32_t(writes.size()), writes.data(), 0, nullptr);
}
```

In `recordFrame`, above the call that binds the composite's set:

```cpp
    const bool bloomActive = m_bloomSettings.enabled && m_bloomSettings.strength > 0.0f;
```

and as the last entry of `toneMapping`:

```cpp
        .bloomStrength = bloomActive ? m_bloomSettings.strength : 0.0f,
```

In `shutdown`, right below `requireSafeDeviceIdle`:

```cpp
        m_bloom.Shutdown();
```

And the panel. In `Main.cpp`, include `"PillowFort/DebugPanels/DemoPanel.h"`. The rows stand
right below the call of `drawToneMappingPanel`. A second `Begin` with the same name adds to
the window that is there:

```cpp
        if (ImGui::Begin("Tone mapping") && ImGui::CollapsingHeader("Bloom"))
        {
            auto& bloom = renderer.bloomSettings();
            ImGui::Checkbox("Enable bloom", &bloom.enabled);
            debug_panels::sliderFloat("Bloom strength", &bloom.strength, 0.0f, 2.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        }
        ImGui::End();
```

### Checkpoint 2: that pixel

**Predict:** `bloomImage` has one pixel, and it is orange. The composite reads it at `uv`,
which goes from 0 to 1 across the window. What will you see when you tick **Enable bloom**,
and drag **Bloom strength** to 1?

Run `GenerateProjects.bat` (there are new files), build, and try it.

<details>
<summary>What you see</summary>

Orange, everywhere. Wherever `uv` points, there is only that one pixel to read. The black
ceiling comes out as (188, 124, 63). It follows the exposure, because it was added before
it.

</details>

Now the pixel becomes what it will be from here on, black. In `CreateImage`:

```cpp
        const VkClearColorValue black{};
```

Black is the picture that adds nothing.

---

## 3. A pass of your own

Now `Bloom` draws. It gets a list of sizes, and each one is a **level**. So far there is
one: half as wide and half as high as the window.

In `Bloom.h`, include `<vector>`. In the public half, below `Initialize`:

```cpp
    InitializationResult Resize(VkExtent2D extent, VkImageView source);
    void Record(VkCommandBuffer commandBuffer, const BloomSettings& settings) const;
```

below `BlackImage`:

```cpp
    VkDescriptorImageInfo SingleLevelImage() const;
```

at the top of the private half:

```cpp
    struct Level
    {
        VkExtent2D extent{};
        AllocatedImage down;
    };
```

below `CreateImage`:

```cpp
    void DestroyLevels();
    void Draw(VkCommandBuffer commandBuffer, const AllocatedImage& target,
              VkExtent2D extent) const;
```

below the sampler, and as the last member:

```cpp
    VkPipelineLayout m_layout = VK_NULL_HANDLE;
    VkPipeline m_pipeline = VK_NULL_HANDLE;
```

```cpp
    std::vector<Level> m_levels;
```

In `Bloom.cpp`, include
`"PillowFort/VulkanGraphics/GraphicsPipeline.h"`, `<algorithm>` and `<array>`. `Initialize` takes back the name `cache`
and loses the comment. It makes the pipeline above its last line. The triangle that covers
everything is Chapter 6's:

```cpp
    const VkPipelineLayoutCreateInfo layout{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,   // for now it says nothing more
    };
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(context.device, &layout, nullptr, &pipelineLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("Creating the bloom pipeline layout failed.");
    }
    m_layout = pipelineLayout;
    const VkFormat format = VK_FORMAT_R16G16B16A16_SFLOAT;
    const GraphicsPipelineDesc pipeline{
        .vertexShader = "Fullscreen/Fullscreen.vert.spv",
        .fragmentShader = "Bloom/Bloom.frag.spv", .colorFormats = { &format, 1 }, .layout = m_layout,
    };
    m_pipeline = createGraphicsPipeline(context.device, cache, pipeline);
    if (m_pipeline == VK_NULL_HANDLE) { return InitializationResult::failure("Creating the bloom pipeline failed."); }
```

The pictures come and go with the size of the window. The half is rounded up, so an odd size
loses no row. And the level stands in the list *before* its image is made. If that fails,
`DestroyLevels` still finds what is there. Both functions go below `Initialize`:

```cpp
void Bloom::DestroyLevels()
{
    for (Level& level : m_levels)
    {
        destroyImage(m_context, level.down);
    }
    m_levels.clear();
}

InitializationResult Bloom::Resize(VkExtent2D extent, VkImageView /*source*/)   // for now without a name
{
    DestroyLevels();
    {   // for now one level
        extent = { std::max((extent.width + 1) / 2, 1u), std::max((extent.height + 1) / 2, 1u) };
        m_levels.emplace_back();
        Level& level = m_levels.back();
        level.extent = extent;
        if (auto result = CreateImage(extent, level.down); !result) { return result; }
    }
    return InitializationResult::success();
}
```

Below them comes `Draw`, one whole pass. Two things are missing in it:

```cpp
void Bloom::Draw(VkCommandBuffer commandBuffer, const AllocatedImage& target,
                 VkExtent2D extent) const
{
    // Your first barrier.
    const VkRenderingAttachmentInfo attachment{
        .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = target.view,
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
    };
    const VkRenderingInfo rendering{
        .sType = VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = { { 0, 0 }, extent },
        .layerCount = 1, .colorAttachmentCount = 1, .pColorAttachments = &attachment,
    };
    vkCmdBeginRendering(commandBuffer, &rendering);
    const VkViewport viewport{ 0, 0, float(extent.width), float(extent.height), 0, 1 };
    const VkRect2D scissor{ { 0, 0 }, extent };
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline);
    vkCmdDraw(commandBuffer, 3, 1, 0, 0);
    vkCmdEndRendering(commandBuffer);
    // Your second barrier.
}
```

<a id="ch61-hand-over"></a>

### Attempt CH61-hand-over: before the pass, and after it

Write the two barriers of `Draw`, with `transitionImage`. Between two frames `target` is in
the layout `SHADER_READ_ONLY_OPTIMAL`. `CreateImage` has left it like that, and `Draw`
leaves it like that. After the pass a fragment shader samples it.

**Acceptance:** Checkpoint 3, with a silent log.

**Transfer:** two frames are on their way at once, and both draw into the *same* picture.
The camera's buffer has one copy for each of them. Why does this picture need none?

<details>
<summary>Hint 1: a question in time</summary>

Who used this picture last, before your pass? Go back past the beginning of the frame.

</details>

<details>
<summary>Hint 2: the names</summary>

The composite of the frame before has read it: `FRAGMENT_SHADER`, `SHADER_SAMPLED_READ`.
Your pass writes it: `COLOR_ATTACHMENT_OUTPUT`, `COLOR_ATTACHMENT_WRITE`.

</details>

<details>
<summary>Hint 3: a table that you have</summary>

Chapter 4's table has both of them, in the two rows that begin with "Offscreen target".

</details>

<details>
<summary>Worked solution: there and back</summary>

The first one:

```cpp
    transitionImage(commandBuffer, target.image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
```

The second one:

```cpp
    transitionImage(commandBuffer, target.image, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
```

In place of the first access Chapter 4 has `NONE`, and in place of the first layout
`UNDEFINED`. That is as good: a read leaves nothing that must be written back, and the pass
overwrites every pixel. But the stage must stay. Without it nobody waits for the read.

**The transfer.** Only the graphics card writes this picture. And a barrier looks back at
everything that was submitted to the queue before it. So the first one also waits for the
read in the frame before. The camera's buffer is written by the CPU, and no barrier holds
the CPU back.

</details>

Below `Draw` goes the function that the renderer calls, and below `BlackImage` what the
composite reads:

```cpp
void Bloom::Record(VkCommandBuffer commandBuffer, const BloomSettings& settings) const
{
    if (!settings.enabled || settings.strength <= 0.0f || m_levels.empty()) { return; }
    Draw(commandBuffer, m_levels[0].down, m_levels[0].extent);   // for now a single pass
}
```

```cpp
VkDescriptorImageInfo Bloom::SingleLevelImage() const { return m_levels.empty() ? BlackImage() : VkDescriptorImageInfo{ m_sampler, m_levels[0].down.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; }
```

`Shutdown` gets a line above `destroyImage`:

```cpp
    DestroyLevels();
```

two below it:

```cpp
    vkDestroyPipeline(m_context.device, m_pipeline, nullptr);
    vkDestroyPipelineLayout(m_context.device, m_layout, nullptr);
```

and the line that sets the sampler to null grows:

```cpp
    m_sampler = VK_NULL_HANDLE; m_pipeline = VK_NULL_HANDLE; m_layout = VK_NULL_HANDLE;
```

The shader paints its own `uv`, for now:

```glsl
// Shaders/Bloom/Bloom.frag.glsl (Chapter 61)
#version 450
layout(location=0) in vec2 uv;
layout(location=0) out vec4 outColor;

void main()
{
    outColor = vec4(uv, 0, 1);   // for now
}
```

In `VulkanRenderer.cpp`, below `m_bloom.Initialize`:

```cpp
    if (auto result = m_bloom.Resize(m_swapchain.extent(), m_sceneView); !result) { return result; }
```

in `recreateSwapchain`, above `writeCompositeSet();`:

```cpp
    if (const auto resized = m_bloom.Resize(m_swapchain.extent(), m_sceneView); !resized)
    {
        Log::error(resized.message());
        return RecreateResult::Failed;
    }
```

in `recordFrame`, when the scene is finished, above the comment about the engine's part:

```cpp
    m_bloom.Record(commandBuffer, m_bloomSettings);
```

and in `writeCompositeSet` the second picture is the new one:

```cpp
    const VkDescriptorImageInfo bloomInfo = m_bloom.SingleLevelImage();   // for now
```

### Checkpoint 3: colors over the room

Run `GenerateProjects.bat`, for the new shader, and build. With bloom on and a strength of 1
the room gets redder to the right and greener downwards.

**Then break it. Predict** what the log says: in your second barrier, put
`VK_PIPELINE_STAGE_2_NONE` and `VK_ACCESS_2_NONE` in place of the last two arguments. Build,
tick the box, and read. Then put them back.

<details>
<summary>What it says</summary>

In each frame, for the draw of the composite:

```text
[ERROR] Vulkan [SYNC-HAZARD-READ-AFTER-WRITE]: vkCmdDraw(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_FRAGMENT_BIT reads VkImageView 0x260000000026, which was previously written during an image layout transition initiated by vkCmdPipelineBarrier2.
```

The change of the layout counts as a write. Your barrier makes it after the pass, and now
nothing says that the composite has to wait for it. The picture may even look right. (The
number of the view is another one for you.)

</details>

### It reads

A pass that reads needs a descriptor set. In section 5 one will read two pictures at once,
so the layout has two places from the start. Until then the black pixel stands in the
second.

**Work it out:** there will be a layout, a pool, and sets that point at pictures. Which of
the three must be made again when the window gets a new size?

<details>
<summary>Check your answer</summary>

The sets, because they point at the old pictures. They come out of the pool and go with it,
so the pool, too. The layout only says how many places there are. It stays. (Chapter 20's
`createDescriptorSets` makes all three in one call. So it does not fit here.)

</details>

In `Bloom.h`, `Level` gets its set, and the class a layout and a pool:

```cpp
        VkDescriptorSet downSet = VK_NULL_HANDLE;
```

```cpp
    VkDescriptorSetLayout m_setLayout = VK_NULL_HANDLE;
    VkDescriptorPool m_pool = VK_NULL_HANDLE;
```

`Draw` gets one more parameter, here and in `Bloom.cpp`:

```cpp
    void Draw(VkCommandBuffer commandBuffer, const AllocatedImage& target,
              VkExtent2D extent, VkDescriptorSet set) const;
```

and binds it, below the pipeline:

```cpp
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_layout, 0, 1, &set, 0, nullptr);
```

In `Initialize`, below the sampler, comes the layout of the set:

```cpp
    const std::array<VkDescriptorSetLayoutBinding, 2> bindings{{
        { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr },
        { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr },
    }};
    const VkDescriptorSetLayoutCreateInfo setInfo{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = uint32_t(bindings.size()), .pBindings = bindings.data(),
    };
    VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
    if (vkCreateDescriptorSetLayout(context.device, &setInfo, nullptr, &setLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("Creating the bloom descriptor layout failed.");
    }
    m_setLayout = setLayout;
```

and the pipeline's layout names it, below its `.sType`, whose comment goes:

```cpp
        .setLayoutCount = 1, .pSetLayouts = &m_setLayout,
```

At the top of `DestroyLevels` the pool goes, and takes its sets along:

```cpp
    vkDestroyDescriptorPool(m_context.device, m_pool, nullptr);
    m_pool = VK_NULL_HANDLE;
```

`Resize` takes back the name `source`, loses the comment, and gets this above its last line:

```cpp
    const uint32_t count = uint32_t(m_levels.size());
    const uint32_t setCount = count;   // for now one for each level
    const VkDescriptorPoolSize poolSize{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2 * setCount };
    const VkDescriptorPoolCreateInfo poolInfo{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = setCount,
        .poolSizeCount = 1, .pPoolSizes = &poolSize,
    };
    VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
    if (vkCreateDescriptorPool(m_context.device, &poolInfo, nullptr, &descriptorPool) != VK_SUCCESS)
    {
        return InitializationResult::failure("Creating the bloom descriptor pool failed.");
    }
    m_pool = descriptorPool;
    std::vector<VkDescriptorSetLayout> layouts(setCount, m_setLayout);
    std::vector<VkDescriptorSet> sets(setCount);
    const VkDescriptorSetAllocateInfo allocate{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = m_pool,
        .descriptorSetCount = setCount, .pSetLayouts = layouts.data(),
    };
    if (vkAllocateDescriptorSets(m_context.device, &allocate, sets.data()) != VK_SUCCESS)
    {
        return InitializationResult::failure("Allocating bloom descriptor sets failed.");
    }
    const auto writeSet = [&](VkDescriptorSet set, VkImageView high, VkImageView low) {
        const std::array<VkDescriptorImageInfo, 2> images{{
            { m_sampler, high, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
            { m_sampler, low, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
        }};
        std::array<VkWriteDescriptorSet, 2> writes{};
        for (uint32_t binding = 0; binding < 2; ++binding)
        {
            writes[binding] = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, set, binding, 0, 1,
                VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &images[binding], nullptr, nullptr };
        }
        vkUpdateDescriptorSets(m_context.device, uint32_t(writes.size()), writes.data(), 0, nullptr);
    };
    uint32_t cursor = 0;
    for (uint32_t i = 0; i < count; ++i)
    {
        Level& level = m_levels[i];
        level.downSet = sets[cursor++];
        writeSet(level.downSet, source, m_black.view);   // for now
    }
```

In `Record` the call becomes:

```cpp
    Draw(commandBuffer, m_levels[0].down, m_levels[0].extent, m_levels[0].downSet);   // for now a single pass
```

In `Shutdown`, below the pipeline's layout, and in place of the line that sets the sampler to
null:

```cpp
    vkDestroyDescriptorSetLayout(m_context.device, m_setLayout, nullptr);
```

```cpp
    m_sampler = VK_NULL_HANDLE; m_pipeline = VK_NULL_HANDLE; m_layout = VK_NULL_HANDLE; m_setLayout = VK_NULL_HANDLE;
```

Now the shader. Above `main`, and `main` itself:

```glsl
layout(set=0,binding=0) uniform sampler2D highImage;
```

**Work it out:** the target has half the size. So when the source has an even size, the
middle of each new pixel is a corner where four old ones meet. Which places does this read?
(`texel` is *half* a pixel.)

```glsl
void main()
{
    vec3 color = vec3(0);
    vec2 texel = 0.5/vec2(textureSize(highImage, 0));
    for (int y=-1; y<=1; y+=2)
    {
        for (int x=-1; x<=1; x+=2)
        {
            vec3 sampleColor = texture(highImage, uv+vec2(x,y)*texel).rgb;
            color += sampleColor;
        }
    }
    color *= 0.25;
    outColor = vec4(clamp(color, vec3(0), vec3(64000)), 1);
}
```

<details>
<summary>Check your answer</summary>

Half a pixel from the corner, in each direction, are the middles of the four pixels. So each
read gets exactly one of them, and the mean of the four becomes one new pixel. (With an odd
size the reads fall a little beside the middles, and the sampler mixes neighbors. That does
no harm.) The `clamp` at the end stays below the largest number that a 16-bit float can
hold.

</details>

To see this picture alone, put this into the composite, below the line that adds it. It
stays until section 5:

```glsl
    if (settings.bloomStrength > 0.0) { color = texture(bloomImage, uv).rgb; }   // for now: the glow alone
```

### Checkpoint 4: the room, once more

Build, and tick the box. You see the same room, a little softer, and all of it, not only the lamp.

---

## 4. Which light may glow

If you added that, the whole room would get brighter. In nature everything glows a little,
but you notice it only around what is much brighter than white. So keep only that.

How bright is a color? Your eye takes most of it from green, and very little from blue. The
sum 0.2126 · red + 0.7152 · green + 0.0722 · blue is called **luminance**. What has more of
it than a **threshold** may glow.

The shader needs numbers for that. In `BloomSettings`, above `strength`:

```cpp
    float threshold = 1.0f;
    float knee = 0.5f;
```

`Draw` hands them on, and with them `mode`, which says what kind of pass this is. So far
there is only 0. The declaration grows, and so does the head of the function in `Bloom.cpp`:

```cpp
    void Draw(VkCommandBuffer commandBuffer, const AllocatedImage& target,
              VkExtent2D extent, VkDescriptorSet set, float threshold, float knee, uint32_t mode) const;
```

Below the call that binds the set:

```cpp
    const std::array<float, 4> push{ threshold, knee, float(mode), 0.0f };
    vkCmdPushConstants(commandBuffer, m_layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), push.data());
```

In `Initialize`, above the pipeline's layout, and as its last entry:

```cpp
    const VkPushConstantRange push{ VK_SHADER_STAGE_FRAGMENT_BIT, 0, 16 };
```

```cpp
        .pushConstantRangeCount = 1, .pPushConstantRanges = &push,
```

In `Record` the call becomes:

```cpp
    Draw(commandBuffer, m_levels[0].down, m_levels[0].extent, m_levels[0].downSet,
         settings.threshold, settings.knee, 0u);   // for now a single pass
```

The panel gets two rows, above the strength:

```cpp
            debug_panels::sliderFloat("Bloom threshold", &bloom.threshold, 0.0f, 16.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
            debug_panels::sliderFloat("Bloom soft knee", &bloom.knee, 0.0f, 4.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
```

And the shader. Above `main` stand the block and the simplest rule there is:

```glsl
layout(push_constant) uniform Settings { vec4 parameters; } settings;

vec3 bright(vec3 color)
{
    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    return luminance > settings.parameters.x ? color : vec3(0);   // for now a switch
}
```

and the last line in the loop becomes:

```glsl
            color += bright(sampleColor);
```

**Work it out:** the shader asks `bright` four times, once for each pixel. It could take the
mean first, and ask once. Say one pixel is at 3, and three are black. What passes each way?

<details>
<summary>Check your answer</summary>

Asked one by one: 3 passes, and the mean is 0.75. The mean first: 0.75, which is below 1,
and nothing passes. A small bright point would lose its glow.

</details>

Build, and tick the box. In the Cornell box only the lamp is left.

Now choose the demo **Gradient**. With Ctrl+click you can type into a number: 255 for all
three of **Top**, and 0 for those of **Bottom**. Set the threshold to 0.5. The picture gets
darker from top to bottom, and in the middle it breaks off: from a light grey to black, in
one step. On a wall that would be an edge that is not there. And a highlight that trembles
around the threshold would have a glow that flashes.

<a id="ch61-knee"></a>

### Attempt CH61-knee: a threshold that does not click

Change `bright`. With the luminance *L*, the threshold *t* and the **knee** *k*,
`settings.parameters.y`, this much of *L* shall pass:

- up to *t* − *k*: nothing,
- from *t* + *k* on: what is above the threshold, *L* − *t*,
- in between: a curve *a* · *s*², with *s* = *L* − *t* + *k*. It begins flat. Find the *a*
  that lets it arrive at *t* + *k* where the straight line is.

All three channels of the color are multiplied by the same number, so that it stays the same
color. Take care of a knee of 0, and of a black pixel.

**Acceptance:** with **Bloom soft knee** at 0.5 the gradient has no line, wherever the
threshold is. Then an exact test. Type 137 into both colors, everywhere. (That is a light of
0.25.) With threshold and knee at 0.25, the grey with the box ticked is the grey without it
at −2 stops.

**Transfer:** with *t* = 1 and *k* = 0.5 a wall at 0.75 glows. It is not even white. How
much passes, and why is that all right?

<details>
<summary>Hint 1: the end of the curve</summary>

At *L* = *t* + *k*, *s* is 2*k*, and the straight line is at *k*.

</details>

<details>
<summary>Hint 2: without an <code>if</code></summary>

Hold *s* between 0 and 2*k* with `clamp`. Beyond *t* + *k* the straight line is the larger
of the two, and below it the curve is.

</details>

<details>
<summary>Hint 3: from a number to a color</summary>

What passes, divided by the luminance, is the factor. Two divisions can go wrong. `max` with
a very small number helps in both.

</details>

<details>
<summary>Worked solution: a quarter of 1/<i>k</i></summary>

*a* · (2*k*)² = *k*, so *a* = 1 / (4*k*). The curve arrives with the slope 2 · 2*k* / (4*k*)
= 1, and that is the slope of the line. So there is no corner either. (Keep the knee no
larger than the threshold. With a threshold of 0 and a knee of 0.5 even something almost
black passes 0.125, more than it has, and the dark end of the gradient turns grey.)

```glsl
vec3 bright(vec3 color)
{
    color = max(color, vec3(0));
    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    float knee = max(settings.parameters.y, 1e-5);
    float soft = clamp(luminance - settings.parameters.x + knee, 0.0, 2.0*knee);
    soft = soft*soft/(4.0*knee);
    return color*(max(luminance-settings.parameters.x, soft)/max(luminance, 1e-5));
}
```

In the test *s* is 0.25, and 0.25² / 1 = 0.0625 passes. That is a quarter of 0.25, or two
stops down.

**The transfer.** *s* is 0.25, and 0.0625 / 2 = 0.03 passes. In a glow nobody sees that. In
return nothing ever switches on.

</details>

### Checkpoint 5: the lamp alone

Do the two tests of the attempt. Then go back to the Cornell box, with a threshold of 1 and
a knee of 0.5. Drag the threshold up to 13, and the lamp goes out: its luminance is 12.5.

Now this light has to spread.

---

## 5. Small pictures are blurred pictures

Halve the small picture again, and again. In the sixth, one pixel is the mean of about 64 ×
64 pixels of the window. And no pass has made more than four reads for each pixel of its
own.

> **Jump:** until now a pass read what somebody else had finished. Here each pass reads what
> the one before it has drawn, a moment ago and in the same frame.

In `Resize` the block of the one level becomes a loop:

```cpp
    for (uint32_t i = 0; i < 6; ++i)
    {
        extent = { std::max((extent.width + 1) / 2, 1u), std::max((extent.height + 1) / 2, 1u) };
        m_levels.emplace_back();
        Level& level = m_levels.back();
        level.extent = extent;
        if (auto result = CreateImage(extent, level.down); !result) { return result; }
        if (extent.width == 1 && extent.height == 1) { break; }
    }
```

Each level reads the one before it. So in the loop at the end the last line becomes:

```cpp
        writeSet(level.downSet, i == 0 ? source : m_levels[i - 1].down.view, m_black.view);
```

`Record` draws them all, instead of the one. Only the first pass asks what may glow:

```cpp
    const uint32_t count = uint32_t(m_levels.size());   // for now all of them
    for (uint32_t i = 0; i < count; ++i)
    {
        Draw(commandBuffer, m_levels[i].down, m_levels[i].extent, m_levels[i].downSet,
             settings.threshold, settings.knee, i == 0 ? 0u : 1u);
    }
```

In the shader, this goes to the top of `main`, and the last line in the loop becomes the second one:

```glsl
    int mode = int(settings.parameters.z);
```

```glsl
            color += mode == 0 ? bright(sampleColor) : sampleColor;
```

For this checkpoint `SingleLevelImage` hands out the last level:

```cpp
VkDescriptorImageInfo Bloom::SingleLevelImage() const { return m_levels.empty() ? BlackImage() : VkDescriptorImageInfo{ m_sampler, m_levels.back().down.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; }   // for now the smallest
```

### Checkpoint 6: the smallest

**Predict:** for a window of 1280 × 720, how large are the six pictures? And how will the
lamp look in the last one? Then build, and look at the Cornell box. In the panel **Camera**
choose **Fly**, hold the right mouse button, and turn slowly. (**Orbit** goes around a point
right below the lamp. If you drag to the side there, the lamp stays at its place in the
picture, and you see nothing of what comes now.)

<details>
<summary>What you see</summary>

640 × 360, 320 × 180, 160 × 90, 80 × 45, 40 × 23 and 20 × 12. The lamp is a large block with
soft edges, much larger than the lamp itself. The light goes far now, for little work. But
you see the pixels of the small picture. When you turn the camera, the block does not follow
the lamp smoothly. It changes its shape, from pixel to pixel.

![Black, and on it one large block of light: white in the middle, then yellow, then brown. Its edges are straight, and inside it one can see the few large pixels that it is made of.](images/61-smallest.png)

</details>

### The way back

So do not stretch the smallest one over the window in one go. Stretch it to the next size,
smooth it a little, and mix it with the picture that is there already, because that one
knows better where the lamp is. Then go on to the next size.

**Work it out:** can the step back draw into the picture of the way down, `down`?

<details>
<summary>Check your answer</summary>

Not in this way. The shader reads `down` to mix it, and a pass must not draw into a picture
that it reads. So each level needs a second picture, `up`. (Blending, as in Chapter 6, would
mix in the target itself and save that picture. The finished program mixes in the shader.)

</details>

`Bloom.h` gets the number of levels, in `BloomSettings`:

```cpp
    uint32_t levels = 5;
```

two functions, below `SingleLevelImage`:

```cpp
    VkDescriptorImageInfo PyramidImage() const;
    uint32_t ActiveLevels(const BloomSettings& settings) const;
```

and in `Level` a second picture, and two more sets:

```cpp
        AllocatedImage down, up;
```

```cpp
        VkDescriptorSet upFromDownSet = VK_NULL_HANDLE;
        VkDescriptorSet upFromUpSet = VK_NULL_HANDLE;
```

In `Bloom.cpp`, `DestroyLevels` and `Resize` do for `up` what they do for `down`:

```cpp
        destroyImage(m_context, level.up);
```

```cpp
        if (auto result = CreateImage(extent, level.up); !result) { return result; }
```

All levels but the last have three sets now. The count changes, and the loop at the end
writes the two new ones:

```cpp
    const uint32_t setCount = count + 2 * (count - 1);
```

```cpp
        if (i + 1 < count)
        {
            level.upFromDownSet = sets[cursor++];
            level.upFromUpSet = sets[cursor++];
            writeSet(level.upFromDownSet, level.down.view, m_levels[i + 1].down.view);
            writeSet(level.upFromUpSet, level.down.view, m_levels[i + 1].up.view);
        }
```

Above `Record`:

```cpp
uint32_t Bloom::ActiveLevels(const BloomSettings& settings) const
{
    return std::min(std::max(settings.levels, 1u), uint32_t(m_levels.size()));
}
```

and in `Record` the count is the one that somebody has chosen:

```cpp
    const uint32_t count = ActiveLevels(settings);
```

`SingleLevelImage` hands out `m_levels[0]` again, as in section 3. Below it stands a second one:

```cpp
VkDescriptorImageInfo Bloom::PyramidImage() const { return m_levels.size() < 2 ? SingleLevelImage() : VkDescriptorImageInfo{ m_sampler, m_levels[0].up.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; }
```

The composite takes that:

```cpp
    const VkDescriptorImageInfo bloomInfo = m_bloom.PyramidImage();   // for now
```

and the panel gets its last rows:

```cpp
            int levels = int(bloom.levels);
            if (ImGui::SliderInt("Bloom levels", &levels, 1, 6)) { bloom.levels = uint32_t(levels); }
```

In the shader, below `highImage`:

```glsl
layout(set=0,binding=1) uniform sampler2D lowImage;
```

In `main`, everything between `vec3 color` and `outColor` goes into an `if (mode < 2)` with
braces. Behind it comes the step back. It reads the smaller picture nine times, with the
weights 1, 2, 1 in each direction. They are 16 together:

```glsl
    else
    {
        vec2 texel = 1.0/vec2(textureSize(lowImage, 0));
        for (int y=-1; y<=1; ++y)
        {
            for (int x=-1; x<=1; ++x)
            {
                float weight = (x == 0 ? 2.0 : 1.0)*(y == 0 ? 2.0 : 1.0);
                color += texture(lowImage, uv+vec2(x,y)*texel).rgb*weight;
            }
        }
        color = texture(highImage, uv).rgb + color/16.0;   // for now
    }
```

Take the line for the glow alone out of the composite.

<a id="ch61-way-back"></a>

### Attempt CH61-way-back: who waits for whom

`Record` goes down with five levels: `down` 0, 1, 2, 3 and 4. Write on paper what comes
then: which pictures are drawn, in which order, and which two each of them reads.
`upFromDownSet` holds the `down` of its own level and the `down` of the next smaller one.
`upFromUpSet` holds the `down` of its own level and the `up` of the next smaller one.

Then write the second loop of `Record`. Each step is one `Draw` with the mode 2. The
threshold and the knee do not matter there.

**Acceptance:** with five levels and a strength of 0.08 a wide, soft glow lies around the
lamp, without corners. With **Fly**, it stays around the lamp also while you turn quickly.
The log is silent.

**Transfer:** you wrote no barrier in this loop. What makes one step wait for the one before
it? And what would you see, and read in the log, if the loop ran the other way round?

<details>
<summary>Hint 1: how many</summary>

The smallest level is not drawn again. It is the first thing to be read. So there are four
steps, and the last one draws `up` 0.

</details>

<details>
<summary>Hint 2: the first step is different</summary>

There is no `up` 4. So `up` 3 is made from two `down` pictures, and every later one from a
`down` and an `up`.

</details>

<details>
<summary>Hint 3: the loop</summary>

Let *i* go from `count - 1` down to 1, and draw into level *i* − 1. With one level it does nothing.

</details>

<details>
<summary>Worked solution: from the smallest to the largest</summary>

| Draws | Reads |
| --- | --- |
| `up` 3 | `down` 3 and `down` 4 |
| `up` 2 | `down` 2 and `up` 3 |
| `up` 1 | `down` 1 and `up` 2 |
| `up` 0 | `down` 0 and `up` 1 |

```cpp
    for (uint32_t i = count - 1; i > 0; --i)
    {
        const Level& destination = m_levels[i - 1];
        Draw(commandBuffer, destination.up, destination.extent,
             i == count - 1 ? destination.upFromDownSet : destination.upFromUpSet, 0.0f, 0.0f, 2u);
    }
```

**The transfer.** The second barrier in `Draw`. It hands each picture to the fragment
shaders that come after it, and the next step is one of them.

The other way round, `up` 0 would read the `up` 1 of the *last* frame. The log stays silent,
because that picture was handed over properly. But the glow is late. When you turn quickly,
with **Fly**, there is none in front of the lamp, and behind it comes a tail: one part is
one frame old, the next one two, and the widest part three. A barrier says that something is
finished. It does not say that it is the right one.

</details>

It looks good. But is it right? A plain picture tells you. The blur of one grey is the same
grey, however wide it is. So if everything may glow, and all of it is added once, you get
exactly twice the light.

Choose **Gradient**, and type 90 for all six numbers. Set the threshold and the knee to 0,
and the strength to 1. **Predict:** which exposure gives the same picture with the box
unticked? Look at that grey. Then tick the box at 0 stops, and go from two levels to four
and to six.

<details>
<summary>Check your answer</summary>

Twice the light is one stop. At +1 the grey is 125. With bloom it is much lighter: about 150
with two levels, 189 with four, and 220 with six. (Does it stay at 150? Then every step back
reads two `down` pictures.)

</details>

<a id="ch61-add-up"></a>

### Attempt CH61-add-up: wider, not brighter

The number of levels should say how *wide* a glow is, and the strength how *bright*. Say the
grey is *x*. Follow it: what is in each `down`, and what is in `up` 0 after each step? Then
repair the one line in the shader that says "for now".

**Acceptance:** the grey is the same as at +1 stop, with two, four and six levels.

**Transfer:** how large is the share of each of five levels in `up` 0?

<details>
<summary>Hint 1: the way down is right</summary>

The mean of four times *x* is *x*. All five `down` pictures hold *x*.

</details>

<details>
<summary>Hint 2: count</summary>

`up` 3 is made of two pictures that both hold *x*. What does it hold? And `up` 2?

</details>

<details>
<summary>Hint 3: a mixture</summary>

You mix two pictures, and both are *x*. What must their shares add up to, if the mixture
shall be *x*?

</details>

<details>
<summary>Worked solution: one half of each</summary>

`up` 3 holds 2*x*, `up` 2 holds 3*x*, and `up` 0 holds 5*x*. Each level adds one more *x*.
In a mixture the shares add up to 1:

```glsl
        color = 0.5*(texture(highImage, uv).rgb + color/16.0);
```

**The transfer.** One half for the largest, then a quarter, an eighth, a sixteenth, and a
sixteenth for the smallest, too, because nothing halves it a second time. More levels take
light from the middle and carry it further out.

</details>

### Checkpoint 7: a halo

Go back to the Cornell box. Threshold 1, knee 0.5, strength 0.08, five levels. The button
"Reset" does not know these rows, so set them by hand.

![The upper half of the Cornell box twice. Left without bloom: the lamp is a white slab with sharp edges under a black ceiling. Right with bloom: the same lamp, and around it a warm glow that fades without an edge.](images/61-halo.png)

The glow has no edge. It fades over about 60 pixels, whatever size the window has. (So in a
large window it looks narrower than in this picture.) Drag the strength, until you like it.
Then look at the time again, as at checkpoint 1.

<details>
<summary>What it costs</summary>

Nine passes. But most of them draw very small pictures. All together they read fewer than
five pixels for each pixel of the window, and not 1,089. On an RTX 4060 Laptop that takes
0.055 ms at 1280 × 720, and on a Radeon 890M 0.12 ms. The panel **Frame** may go up by
nearly 1 ms all the same. That is the processor. It has nine more passes to record, in a
Debug build and with the validation layer.

</details>

---

## 6. One level, none, and another window

Set **Bloom levels** to 5, and then to 1. Now turn the camera a little, with **Fly** and the
right mouse button. **Look first:** where is the glow, and where is the lamp? Why?

<details>
<summary>Check your answer</summary>

The glow hangs in the air where the lamp was. With one level there is no way back, so nobody
draws `up` 0 any more. The composite still reads it, as it was drawn last.

</details>

With one level the composite has to read `down` 0. **Work it out:** you could write the
other picture into its set when somebody drags the slider. What is wrong with that?

<details>
<summary>Check your answer</summary>

The frame before may still be on its way, and it reads that set. Chapter 8 has the rule:
never change a set that the graphics card may be using. You would have to wait for the card
each time.

</details>

So there are three sets from the beginning: one with the black pixel, for no bloom, one with
`down` 0, and one with `up` 0. Each frame takes the right one, and none of them changes
while a frame is on its way.

In `VulkanRenderer.h`, below `m_compositeSet`:

```cpp
    std::array<VkDescriptorSet, 2> m_bloomCompositeSets{};
```

In `createCompositeObjects` the pool gets larger, in `poolSize` and in `.maxSets`:

```cpp
    const VkDescriptorPoolSize poolSize{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 6 };
```

```cpp
        .maxSets       = 3,
```

and these lines take the place of everything from `allocateInfo` to the call of
`writeCompositeSet`, which stays:

```cpp
    const std::array<VkDescriptorSetLayout, 3> layouts{ m_compositeSetLayout, m_compositeSetLayout, m_compositeSetLayout };
    std::array<VkDescriptorSet, 3> sets{};
    const VkDescriptorSetAllocateInfo allocateInfo{
        .sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool     = m_descriptorPool,
        .descriptorSetCount = uint32_t(layouts.size()),
        .pSetLayouts        = layouts.data(),
    };
    if (vkAllocateDescriptorSets(m_device, &allocateInfo, sets.data()) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkAllocateDescriptorSets failed for the composite set.");
    }
    m_compositeSet = sets[0];
    m_bloomCompositeSets = { sets[1], sets[2] };
```

`writeCompositeSet` fills all three. (Comments from Chapter 8 still speak of one set with
one binding. Correct them.)

```cpp
void VulkanRenderer::writeCompositeSet()
{
    const VkDescriptorImageInfo sceneInfo{
        .sampler     = m_linearClampSampler,
        .imageView   = m_sceneView,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };
    const std::array<VkDescriptorSet, 3> sets{ m_compositeSet, m_bloomCompositeSets[0], m_bloomCompositeSets[1] };
    const std::array<VkDescriptorImageInfo, 3> bloomImages{ m_bloom.BlackImage(), m_bloom.SingleLevelImage(), m_bloom.PyramidImage() };
    for (size_t i = 0; i < sets.size(); ++i)
    {
        std::array<VkWriteDescriptorSet, 2> writes{};
        for (uint32_t binding = 0; binding < 2; ++binding)
        {
            writes[binding] = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, sets[i], binding, 0, 1,
                VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, binding == 0 ? &sceneInfo : &bloomImages[i], nullptr, nullptr };
        }
        vkUpdateDescriptorSets(m_device, uint32_t(writes.size()), writes.data(), 0, nullptr);
    }
}
```

And in `recordFrame` each frame takes one. These lines stand in place of the call that bound
`m_compositeSet`:

```cpp
    const VkDescriptorSet compositeSet = bloomActive
        ? m_bloomCompositeSets[m_bloom.ActiveLevels(m_bloomSettings) > 1 ? 1 : 0] : m_compositeSet;
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_compositeLayout,
                            0, 1, &compositeSet, 0, nullptr);
```

**Work it out:** in `recreateSwapchain`, `m_bloom.Resize` stands below `createSceneTarget`
and above `writeCompositeSet`. What goes wrong if it stands one place higher, or one place
lower?

<details>
<summary>Check your answer</summary>

`Resize` writes the scene's view into its first set, and `writeCompositeSet` writes
`Bloom`'s pictures into the others. Higher up there is no new scene yet. Its view is null,
and validation says so. Further down, the composite's sets would name pictures that are
gone. A set holds names. It does not keep alive what they name.

</details>

### Checkpoint 8: everything that can change

Build. In the Cornell box, with bloom on:

- [ ] One level: a thin edge of light, and it stays at the lamp when you turn with **Fly**.
- [ ] Two to six levels: the glow gets wider. (From five to six you hardly see it.)
- [ ] Drag the edge of the window, make it very narrow, minimize it, and bring it back. (In
      a narrow window the panels slide on top of each other, and they stay like that. Pull
      them apart afterwards, or start again.)
- [ ] Set **Samples per pixel** to 4x, and choose another demo and come back.
- [ ] The grey 90 is right with one level, too.

The glow is there each time, and the log is silent.

---

## 7. Its memory, and two controls for color

**Work it out:** there are always six levels, and each has two pictures. A pixel takes 8
bytes. How much memory is that at 1280 × 720? And how much with the box unticked?

`Bloom` can count it, because VMA knows what each picture really takes. In `Bloom.h`, in the
public half and as the last member:

```cpp
    uint64_t AllocatedBytes() const { return m_allocatedBytes; }
```

```cpp
    uint64_t m_allocatedBytes = 0;
```

In `Bloom.cpp`, at the end of `DestroyLevels`:

```cpp
    m_allocatedBytes = 0;
```

below the call of `DestroyLevels` in `Resize`:

```cpp
    VmaAllocationInfo blackInfo{};
    vmaGetAllocationInfo(m_context.allocator, m_black.allocation, &blackInfo);
    m_allocatedBytes = blackInfo.size;
```

and in the loop, below the two images:

```cpp
        VmaAllocationInfo downInfo{}, upInfo{};
        vmaGetAllocationInfo(m_context.allocator, level.down.allocation, &downInfo);
        vmaGetAllocationInfo(m_context.allocator, level.up.allocation, &upInfo);
        m_allocatedBytes += downInfo.size + upInfo.size;
```

For one look, log it in `initialize`, below `m_bloom.Resize`. Take the line out again afterwards:

```cpp
    Log::info(std::format("Bloom holds {} bytes.", m_bloom.AllocatedBytes()).c_str());   // for now
```

<details>
<summary>Check your answer</summary>

The six sizes have 307,160 pixels. Times 2 and times 8 that is 4.9 million bytes. The log
says a little more, because the card hands out memory in larger pieces: about 5.7 MB on an
RTX 4060 Laptop, and 5.5 MB on a Radeon 890M.

With the box unticked it is the same. Only the passes are left out.

</details>

### Two controls for color

The finished program has two more numbers in the composite's block. **Gain** is a factor for
each channel: (1.2, 1, 0.8) is warmer. **Saturation** goes from grey at 0 to the color
itself at 1, and beyond.

`ToneMapping` gets them as its last members, and its check the final two lines:

```c
    float saturation;
    vec4  gain;       /* RGB scene-linear gain; w reserved */
```

```c
    static_assert(sizeof(ToneMapping) == 32, "ToneMapping layout drifted.");
    static_assert(offsetof(ToneMapping, gain) == 16, "ToneMapping alignment drifted.");
```

In `Composite.frag.glsl` they are the last members of the block:

```glsl
    float saturation;
    vec4 gain;
```

and in `main` they work below the exposure. They, too, need light, so they come before the curve:

```glsl
    color *= settings.gain.rgb;
    if (settings.saturation != 1.0)
    {
        float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
        color = max(mix(vec3(luminance), color, settings.saturation), vec3(0));
    }
```

In `ToneMapping.h`, include `<glm/vec3.hpp>`. `ToneMappingSettings` gets two members:

```cpp
    glm::vec3 gain{ 1.0f };
    float saturation = 1.0f;
```

`recordFrame` hands them on, below `.bloomStrength`:

```cpp
        .saturation = m_toneMapping.saturation,
        .gain = glm::vec4(m_toneMapping.gain, 1.0f),
```

Three numbers in one slider need the guard of [Chapter 9, section 6](09-Demo-Harness.md#guarded-float-widgets). In `DemoPanel.h`
and `DemoPanel.cpp`, below `sliderFloat`:

```cpp
bool sliderFloat3(const char*, float*, float, float, const char* = "%.3f", ImGuiSliderFlags = 0);
```

```cpp
bool sliderFloat3(const char* label, float* value, float low, float high, const char* format,
                  ImGuiSliderFlags flags)
{
    const float before[3] = { value[0], value[1], value[2] };
    return ImGui::SliderFloat3(label, value, low, high, format, flags)
        && keepFinite(value, before, 3, std::min(low, high));
}
```

And in `ToneMapping.cpp`, below the line that sets `settings.curve`:

```cpp
        changed |= pf::debug_panels::sliderFloat("Saturation", &settings.saturation, 0.0f, 2.0f, "%.2f");
        changed |= pf::debug_panels::sliderFloat3("Linear RGB gain", &settings.gain.x, 0.0f, 4.0f, "%.2f");
```

### Checkpoint 9: warm, cold and grey

**Predict:** set the saturation to 0, and the exposure to −3 stops. At −3 the lamp was
yellow. What color is it now?

<details>
<summary>What you see</summary>

White. Its luminance is 12.5, and an eighth of that is 1.6. All three channels are above 1,
so all three are cut off. The yellow came only from blue, which was the first to fall
below 1.

</details>

Build, and try it. Then make the room warm and cold with the gain. The glow goes along,
because it is part of the light by then. "Reset" sets both controls back.

### What it does not do

- **It looks at the scene, not at the screen.** The threshold is compared with the light
  before the exposure. If you brighten a dark room by three stops, its white walls still do
  not glow.
- **One bright pixel is enough.** A tiny highlight that comes and goes takes its glow with it.

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| The log speaks of a layout, at the composite or at a pass | A barrier in `Draw` is missing, or its two layouts are swapped (section 3) |
| The glow is white and not yellow | `bright` returns the number and not the color times the factor (section 4) |
| Holes or black blocks near something black, or with the knee at 0 | A division by 0 in `bright` (section 4) |
| The grey 90 is right with one level, and too dark with more | The first step back reads an `up` that nobody has drawn (section 5) |
| After a new size validation speaks of an image view that is null or destroyed. The program may end there, or shreds of light lie across the picture | The order in `recreateSwapchain` (section 6) |
| No glow at all since section 6, and a silent log | The old call that binds `m_compositeSet` still stands below the new one |

## Exit check

- [ ] With the box unticked every demo looks as it did before this chapter.
- [ ] The grey 90 with strength 1 is the grey at +1 stop, with one level, with three and with six.
- [ ] No line that you typed says "for now" any more.
- [ ] You can say which picture `up` 2 waits for, and which barrier makes it wait.

## Sources

- Jorge Jimenez, [Next Generation Post Processing in Call of Duty: Advanced Warfare](https://www.iryoku.com/next-generation-post-processing-in-call-of-duty-advanced-warfare/),
  SIGGRAPH 2014: bloom with a row of smaller and smaller pictures, and a small filter on the
  way back.

[Chapter 49](49-Bloom-And-Color-Grading.md) comes back to this class later, in the finished program. There you save
exactly the picture that is on the screen, and measure the glow in numbers. Its header says
what is new for you.

Back where you branched: [21 — GPU Particles](21-GPU-Particles.md)
