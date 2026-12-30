# 18 — Anti-Aliasing

**Goal:** the edges of things are smooth, leaves as well, and you choose while the program runs how
smooth. Everything that reads the finished picture notices nothing of it.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, end of section 3 | What can this graphics card do? | A line in the log |
| 2, end of section 4 | Two images with several samples for each pixel | Nothing new, and no word from validation |
| 3, end of section 6 | A pass that draws into one image and leaves another behind | Smooth poles, and leaves as rough as before |
| 4, end of section 7 | A list to choose from, while it runs | Another number of samples, without a restart |
| 5, end of section 8 | An edge inside of a triangle | Smooth leaves |

**ROADMAP:** step 19.

**Module:** `Source/PillowFort/VulkanGraphics/` (`pf::vulkan_graphics`): `VulkanRenderer`
owns the new images and the setting, `beginScenePass` uses them, and every pipeline that
draws into the scene has to know the number of samples. The list to choose from is in
`ImGuiDebugPanels`.

**Prerequisites:** Chapter 17, built and running, with its test scene. From earlier chapters:

- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer):
  the three questions behind a barrier.
- Chapter 6, [section 8](06-Shaders-And-Pipelines.md#8-when-the-second-pipeline-arrives):
  `GraphicsPipelineDesc`, and what is fixed when a pipeline is made.
- [Chapter 8, section 4](08-Resources-And-Descriptors.md#4-getting-the-offscreen-image-to-the-screen): the
  scene's image, and who reads it.
- Chapter 9, sections [3](09-Demo-Harness.md#3-what-a-demo-is-handed) to
  [5](09-Demo-Harness.md#5-the-renderers-side): `SceneFormats`, `SceneTargets`, `beginScenePass` and
  `switchDemo`.
- [Chapter 10, section 9](10-Cameras-And-Depth.md#9-the-depth-buffer): the depth image and its barrier.
- Chapter 15: blocks of two by two pixels ([section 5](15-Materials-And-Textures.md#5-textures-on-the-gpu)), and
  the pipelines for materials with holes ([section 11](MaterialsShadingAndTangents.md#11-the-mesh-shaders-rewritten)).

---

## What you are actually writing

![With one sample the scene pass draws straight into the scene target and scene depth; with N samples it draws into a transient multisampled color and depth, which the hardware resolves at the end of the pass, color by AVERAGE and depth by MAX or SAMPLE_ZERO, into the same scene target and scene depth. After the pass everyone reads those two images, unchanged.](images/what-the-scene-pass-draws-into.svg)

> **Jump:** until now a pixel of an image held *one* value, and the image that you drew into
> was the one that others read. From here on there are two images for the color, and two for
> the depth. The pass draws into one that holds **several values for each pixel**. At its
> end these are brought together into the other, ordinary one, and only that is read later.
> At every barrier, ask which of the two it is about.

---

## 1. What aliasing is, and which kind MSAA fixes

Open `ShadowTest.usda` and look closely, without moving: at the edges of the pillars, at the
poles and wires, at the leaves of the fence. Then move the camera slowly.

A pixel is a small square, but the graphics card asks only one question about it: is its
*middle* inside the triangle? The answer counts for the whole square. So everything that
changes within a pixel goes wrong. That is called **aliasing**.

**Work it out:** here are four things that go wrong. For which of them would it help to ask
the question at four places in each pixel and not only at one?

1. The edge of a pillar has steps.
2. A wire of 2 cm is far away, and thinner than a pixel. It breaks into dashes.
3. A tiny highlight on a bumpy surface flashes up and is gone.
4. A checkerboard in the distance has waves in it.

<details>
<summary>Check your answers</summary>

1. Yes. A pixel that is half inside gets half of the color.
2. It helps, because four places are easier to hit than one. If the wire gets even thinner,
   it goes on.
3. No. The question "inside or outside?" has nothing to do with it. The *color* changes too
   fast, and that is computed once.
4. No. That is a picture that is looked at too rarely, and Chapter 15 has cured it with mip levels.

</details>

This chapter does the first, and helps with the second. The method is **MSAA**, *multisample
anti-aliasing*. (Steps in the edge of a *shadow* are of the third kind. Chapter 17's filter
is for them.)

---

## 2. How MSAA works

Each pixel gets several **samples**, usually four, at fixed places. For each triangle the
graphics card asks at every one of them: inside? And in front? But it runs the fragment
shader only **once** for the pixel, and gives its color to all samples that said yes. The
share of the samples that say yes is called the **coverage**.

![One pixel with 4 samples on a square: a red triangle's edge covers the 2 left samples, the shader runs once and its red is written to those 2 while the other 2 keep their blue, and the resolve averages 2 red and 2 blue into one purple pixel.](images/four-samples-in-one-pixel.svg)

At the end the four are averaged into one. That is the **resolve**.

(In reality the four do not stand in a square but a little turned, so that no two are in the
same row or column. Then edges that are nearly upright or nearly level come out better.)

**Work it out:** a window has 1920 × 1080 pixels, 8 bytes for the color and 4 for the depth.
How much memory do four samples take? And how much more does the *shader* have to do?

<details>
<summary>Check your answer</summary>

1920 · 1080 · 4 · 12 bytes are about 100 MB. The shader does hardly more than before: once
for each pixel of each triangle, and at an edge, where two triangles share a pixel, once for
each of the two. That is why MSAA is cheap for what it does.

</details>

**Work it out:** one of the four samples sees a lamp with a brightness of 12, and the others
see black. How bright is the pixel after the resolve? And on the screen?

<details>
<summary>Check your answer</summary>

12 / 4 = 3, and on the screen that is as white as if all four had seen the lamp. The resolve
averages *light*, before the tone curve. So the edges of very bright things keep their
steps.

</details>

---

## 3. What the GPU offers

Not every device can do every number of samples, and it may be another number for color than
for depth. Only 1 and 4 are promised. So ask, and take what works for both.

**Write two helpers** at file scope in `VulkanRenderer.cpp`. `VkPhysicalDeviceLimits` has
`framebufferColorSampleCounts` and `framebufferDepthSampleCounts`, two sets of bits. The bit
for four samples has the value 4, and so on.

```cpp
static std::vector<VkSampleCountFlagBits> querySampleCounts(const VkPhysicalDeviceLimits& limits);
static VkSampleCountFlagBits chooseSampleCount(std::span<const VkSampleCountFlagBits> supported, uint32_t requested);
```

The first returns all numbers that both allow, the smallest first. The second returns the
largest that is not more than what was asked for, and warns if it is another one.

<details>
<summary>The two helpers</summary>

```cpp
// File scope, above the namespace block in VulkanRenderer.cpp. Chapter 18 section 3: the sample counts
// a scene pass can use - its color AND its depth attachment must support them - ascending, from 1.
static std::vector<VkSampleCountFlagBits> querySampleCounts(const VkPhysicalDeviceLimits& limits)
{
    const VkSampleCountFlags both = limits.framebufferColorSampleCounts & limits.framebufferDepthSampleCounts;
    std::vector<VkSampleCountFlagBits> counts;
    for (uint32_t bit = VK_SAMPLE_COUNT_1_BIT; bit <= VK_SAMPLE_COUNT_64_BIT; bit <<= 1)
    {
        if ((both & bit) != 0) { counts.push_back(static_cast<VkSampleCountFlagBits>(bit)); }
    }
    return counts;
}

// File scope. The largest supported count that is not more than the one asked for. 1 is always there.
static VkSampleCountFlagBits chooseSampleCount(std::span<const VkSampleCountFlagBits> supported, uint32_t requested)
{
    VkSampleCountFlagBits chosen = VK_SAMPLE_COUNT_1_BIT;
    for (const VkSampleCountFlagBits count : supported)
    {
        if (static_cast<uint32_t>(count) <= requested) { chosen = count; }
    }
    if (static_cast<uint32_t>(chosen) != requested)
    {
        Log::warning(std::format("MSAA {}x is not available here; using {}x.",
                                 requested, static_cast<uint32_t>(chosen)).c_str());
    }
    return chosen;
}
```

</details>

**How do you bring four depths together?** Not by averaging. Halfway between a pole at 10 m
and the ground at 50 m there is nothing. So one of the four is taken. The device says which
ways it can choose:

- `SAMPLE_ZERO`: simply the first. Every device can do that. Then something thin may be
  missing at an edge, and that has to be accepted.
- `MAX`: the largest, which is the farthest. Take it where you can.

**Work it out:** why the farthest? Later chapters use the depth to leave out what is
*hidden* (Chapter 26). At the edge of a pole two samples see the pole, and two see the
meadow behind it. What goes wrong if the nearest is taken?

<details>
<summary>Check your answer</summary>

Then the pixel says "10 m, and nothing behind it can be seen". But half of the pixel shows
the meadow. A blade of grass that is seen there would be left out. With the farthest depth
that cannot happen: at worst something is drawn that nobody sees.

</details>

In `VulkanRenderer.h` a setting and these members:

```cpp
// Source/PillowFort/VulkanGraphics/VulkanRenderer.h - Chapter 18's additions.
struct RendererSettings
{
    // Chapter 05's preferredGpu and presentMode come first, unchanged.
    uint32_t         sampleCount = 1;   // Chapter 18: MSAA samples per pixel, from --msaa; lowered to what the GPU offers
};

class VulkanRenderer
{
public:
    // Chapter 18 section 7.
    VkSampleCountFlagBits                  sampleCount() const { return m_sampleCount; }
    std::span<const VkSampleCountFlagBits> supportedSampleCounts() const { return m_supportedSampleCounts; }
    void                                   setSampleCount(VkSampleCountFlagBits samples);

private:
    InitializationResult createMultisampleTargets(VkExtent2D extent);   // Chapter 18 section 4
    void                 destroyMultisampleTargets();

    // Chapter 18, beside the scene targets.
    std::vector<VkSampleCountFlagBits> m_supportedSampleCounts;                     // section 3
    VkSampleCountFlagBits              m_sampleCount      = VK_SAMPLE_COUNT_1_BIT;
    VkResolveModeFlagBits              m_depthResolveMode = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;
    VkImage                            m_multisampleColorImage      = VK_NULL_HANDLE;   // section 4; null at 1x
    VmaAllocation                      m_multisampleColorAllocation = VK_NULL_HANDLE;
    VkImageView                        m_multisampleColorView       = VK_NULL_HANDLE;
    VkImage                            m_multisampleDepthImage      = VK_NULL_HANDLE;
    VmaAllocation                      m_multisampleDepthAllocation = VK_NULL_HANDLE;
    VkImageView                        m_multisampleDepthView       = VK_NULL_HANDLE;
};
```

It includes `<span>` and `<vector>`. The question to the device goes into `initialize`,
after the format of the depth is known and before `createSceneTarget`:

```cpp
    // Chapter 18 section 3: which sample counts this GPU's scene pass can use, and how it resolves depth.
    VkPhysicalDeviceDepthStencilResolveProperties resolveProperties{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_STENCIL_RESOLVE_PROPERTIES,
    };
    VkPhysicalDeviceProperties2 deviceProperties{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
        .pNext = &resolveProperties,
    };
    vkGetPhysicalDeviceProperties2(m_vulkan.PhysicalDevice(), &deviceProperties);
    m_supportedSampleCounts = querySampleCounts(deviceProperties.properties.limits);
    m_sampleCount           = chooseSampleCount(m_supportedSampleCounts, settings.sampleCount);
    m_depthResolveMode      = (resolveProperties.supportedDepthResolveModes & VK_RESOLVE_MODE_MAX_BIT) != 0
                            ? VK_RESOLVE_MODE_MAX_BIT
                            : VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;
    Log::info(std::format("MSAA: {}x; depth resolves by {}.",
                          static_cast<uint32_t>(m_sampleCount),
                          string_VkResolveModeFlagBits(m_depthResolveMode)).c_str());
```

And `parseSettings` in `Main.cpp` learns `--msaa`. (`std::atoi` is in `<cstdlib>`.)

```cpp
        else if (key == "--msaa")
        {
            settings.renderer.sampleCount = static_cast<uint32_t>(std::atoi(argv[i + 1]));   // 1, 2, 4, 8: the renderer checks
        }
```

### Checkpoint 1: what it can do

Build, and start with `--msaa 4`. The log says

```text
[INFO] MSAA: 4x; depth resolves by VK_RESOLVE_MODE_MAX_BIT.
```

or `SAMPLE_ZERO` in place of `MAX`. Then try `--msaa 3`. **Predict** what it says. The
picture is the same as ever, because nobody uses the number yet.

<details>
<summary>What it says</summary>

A warning, `MSAA 3x is not available here; using 2x.`, or 1x if your device cannot do 2.

</details>

---

## 4. The multisampled targets

Two images are needed, one for the color and one for the depth, as large as the window. They
have the formats that the scene has already, and `samples` is the number. With one sample
none is needed: the pass draws into the ordinary images, as before.

One flag is new. `VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT` promises that these images are
only ever drawn into, and never sampled or copied.

<details>
<summary>What the promise is good for</summary>

A graphics card in a phone draws the picture in small tiles, in fast memory of its own. If
the samples are not needed after the pass, they never have to leave that memory. For this
the image asks for memory that is only taken when it is really used, `LAZILY_ALLOCATED`.
Cards in a PC have no such memory. So it goes into the `preferredFlags` of the allocation,
"take it if it is there", and VMA takes ordinary memory for them. So here it changes
nothing, and it is right everywhere.

</details>

```cpp
// File scope, above the namespace block. Chapter 18 section 4: a multisampled attachment that lives
// only for the length of the scene pass.
static VkImageCreateInfo multisampleTargetInfo(VkExtent2D extent, VkFormat format,
                                               VkSampleCountFlagBits samples, VkImageUsageFlags usage)
{
    return VkImageCreateInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = format,
        .extent        = { extent.width, extent.height, 1 },
        .mipLevels     = 1,
        .arrayLayers   = 1,
        .samples       = samples,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = usage | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT,   // resolved, never read back
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
}
```

**Write `createMultisampleTargets` and `destroyMultisampleTargets`:** two images and two
views, as in Chapters 8 and 10. If something fails, say so. Destroying must work on what was
made only half.

<details>
<summary>The two functions</summary>

```cpp
// VulkanRenderer.cpp, inside namespace pf::vulkan_graphics (Chapter 18).
InitializationResult VulkanRenderer::createMultisampleTargets(VkExtent2D extent)
{
    // At one sample the scene pass draws straight into the scene target and depth: nothing to make.
    if (m_sampleCount == VK_SAMPLE_COUNT_1_BIT) { return InitializationResult::success(); }

    // Lazily allocated memory where the GPU has it (tile-based GPUs keep transient attachments on chip
    // and never back them); "preferred", so desktop GPUs, which have none, get device memory instead.
    const VmaAllocationCreateInfo allocationInfo{
        .flags          = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
        .usage          = VMA_MEMORY_USAGE_AUTO,
        .preferredFlags = VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT,
    };
    const VkImageCreateInfo colorInfo = multisampleTargetInfo(extent, VK_FORMAT_R16G16B16A16_SFLOAT,
                                                              m_sampleCount, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
    const VkImageCreateInfo depthInfo = multisampleTargetInfo(extent, m_sceneDepthFormat, m_sampleCount,
                                                              VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
    if (vmaCreateImage(m_context.allocator, &colorInfo, &allocationInfo,
                       &m_multisampleColorImage, &m_multisampleColorAllocation, nullptr) != VK_SUCCESS ||
        vmaCreateImage(m_context.allocator, &depthInfo, &allocationInfo,
                       &m_multisampleDepthImage, &m_multisampleDepthAllocation, nullptr) != VK_SUCCESS)
    {
        return InitializationResult::failure("vmaCreateImage failed for a multisampled scene target.");
    }

    VkImageViewCreateInfo viewInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = m_multisampleColorImage,
        .viewType         = VK_IMAGE_VIEW_TYPE_2D,
        .format           = colorInfo.format,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
    };
    VkImageView multisampleColorView = VK_NULL_HANDLE;
    if (vkCreateImageView(m_device, &viewInfo, nullptr, &multisampleColorView) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateImageView failed for the multisampled color target.");
    }
    m_multisampleColorView = multisampleColorView;
    viewInfo.image            = m_multisampleDepthImage;
    viewInfo.format           = depthInfo.format;
    viewInfo.subresourceRange = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1 };
    VkImageView multisampleDepthView = VK_NULL_HANDLE;
    if (vkCreateImageView(m_device, &viewInfo, nullptr, &multisampleDepthView) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateImageView failed for the multisampled depth target.");
    }
    m_multisampleDepthView = multisampleDepthView;
    return InitializationResult::success();
}

void VulkanRenderer::destroyMultisampleTargets()
{
    vkDestroyImageView(m_device, m_multisampleColorView, nullptr);   // null is a no-op
    vkDestroyImageView(m_device, m_multisampleDepthView, nullptr);
    if (m_context.allocator != VK_NULL_HANDLE)                        // VMA asserts on a null allocator
    {
        vmaDestroyImage(m_context.allocator, m_multisampleColorImage, m_multisampleColorAllocation);
        vmaDestroyImage(m_context.allocator, m_multisampleDepthImage, m_multisampleDepthAllocation);
    }
    m_multisampleColorView       = VK_NULL_HANDLE;
    m_multisampleDepthView       = VK_NULL_HANDLE;
    m_multisampleColorImage      = VK_NULL_HANDLE;
    m_multisampleDepthImage      = VK_NULL_HANDLE;
    m_multisampleColorAllocation = VK_NULL_HANDLE;
    m_multisampleDepthAllocation = VK_NULL_HANDLE;
}
```

</details>

**Work it out:** where do you call them, so that they follow the size of the window without
a single line for that?

<details>
<summary>Check your answer</summary>

Where the scene's own images are made and destroyed. `createSceneTarget` ends with

```cpp
    return createMultisampleTargets(extent);   // Chapter 18: the multisampled pair, at more than one sample
```

and `destroySceneTarget` begins with `destroyMultisampleTargets();`. A resize calls both already.

</details>

The pass has to know them. `SceneTargets` gets five fields at its end. They have default
values, so nothing that fills in a `SceneTargets` has to change:

```cpp
    // Chapter 18: what the scene pass draws into at more than one sample; null at one. beginScenePass
    // resolves them into colorView and depthView, which are what everything after the pass reads.
    VkImage               multisampleColorImage = VK_NULL_HANDLE;
    VkImageView           multisampleColorView  = VK_NULL_HANDLE;
    VkImage               multisampleDepthImage = VK_NULL_HANDLE;
    VkImageView           multisampleDepthView  = VK_NULL_HANDLE;
    VkResolveModeFlagBits depthResolveMode      = VK_RESOLVE_MODE_NONE;   // MAX where supported, else SAMPLE_ZERO
```

`VulkanRenderer::sceneTargets` fills them, after `.depthView`, and `.formats` tells the
number of samples, which Chapter 9 has kept a place for: `SceneFormats{ .depth =
m_sceneDepthFormat, .samples = m_sampleCount }`.

```cpp
        .multisampleColorImage = m_multisampleColorImage,   // Chapter 18
        .multisampleColorView  = m_multisampleColorView,
        .multisampleDepthImage = m_multisampleDepthImage,
        .multisampleDepthView  = m_multisampleDepthView,
        .depthResolveMode      = m_depthResolveMode,
```

### Checkpoint 2: there, and not used

Build, and run with `--msaa 4`. Everything is as it was: the two images are made, and the
pass and the pipelines do not know about them yet. Change the size of the window, and close
it. Validation must stay silent.

---

## 5. Resolving under dynamic rendering

An attachment has three fields that were empty since Chapter 5:

- `resolveMode`: how the samples are brought together. `AVERAGE` for the color, and section
  3's choice for the depth.
- `resolveImageView`: where the result goes. That is the scene's ordinary image.
- `resolveImageLayout`: the layout of that image during the pass.

The graphics card does it when the pass ends. No shader is needed. And the samples
themselves are not needed any more after that, so `storeOp` is `DONT_CARE`.

**Why resolve here, and not later?** The scene's image stays what it has been since Chapter
8: one value for each pixel. The composite pass, a compute shader, the path tracer, none of
them has to know that there were ever four.

### Four images, four barriers

Now four images take part. Each needs its barrier at the start of the pass. One thing you
cannot guess: **a resolve writes at the stage `COLOR_ATTACHMENT_OUTPUT`, with
`COLOR_ATTACHMENT_WRITE`, also when it resolves depth.** That is how Vulkan defines it.

**Work it out** for a frame with four samples. Who wrote each image last, in the frame
before, and who writes it now?

1. the scene's color, one sample
2. the color with four samples
3. the depth with four samples
4. the scene's depth, one sample

<details>
<summary>Check your answers</summary>

1. The resolve, then and now. The composite pass has read it in between. A resolve writes at
   the same stage as a draw, so Chapter 9's barrier fits as it is.
2. The draws of the last frame. The same again now: `COLOR_ATTACHMENT_OUTPUT` with
   `COLOR_ATTACHMENT_WRITE` on both sides, and from `UNDEFINED`, because it is cleared. (The
   resolve has read it since. The store of the draw comes after that read, so waiting for
   the store is enough.)
3. The depth test, then and now. That is exactly Chapter 10's barrier, only for another image.
4. Only the resolve. So a *depth* image needs a barrier with the stage and the access of a
   *color* attachment.

(2 and 4 are rows of Chapter 4's appendix: "Multisampled color", and "Single-sample depth as
the resolve target".)

</details>

<a id="ch18-resolve"></a>

### Attempt CH18-resolve: draw into one, leave the other behind

Change `beginScenePass`. With one sample it must do exactly what it did before.

- Is `targets.formats.samples` more than 1? Keep that in a `bool`.
- Add barrier 2 after the one for the scene's color, and barrier 4 after Chapter 10's.
  Chapter 10's own barrier is for the image that the depth *test* uses, and that may be
  another one now.
- For more than one sample, change both attachments: draw into the image with the samples,
  resolve into the ordinary one, and do not store the samples.
- Barrier 4 also waits for the stages of the depth test. Nothing in this chapter needs that.
  Chapter 21 reads this image after the pass, and gives it back that way.

**Acceptance:** Checkpoint 3.

**Transfer:** what does the scene's depth image hold after the pass, at the edge of a pole,
with `MAX` and with `SAMPLE_ZERO`?

<details>
<summary>Hint 1: change, do not duplicate</summary>

Chapter 9's and Chapter 10's attachments stay as they are for one sample. An `if` after each
of them sets five fields.

</details>

<details>
<summary>Hint 2: <code>const</code></summary>

The depth attachment is `const` so far. It cannot be any more.

</details>

<details>
<summary>Hint 3: the aspect</summary>

Barrier 4 is about a depth image, so `transitionImage` gets `VK_IMAGE_ASPECT_DEPTH_BIT`,
although its stages belong to colors.

</details>

<details>
<summary>Worked solution: <code>beginScenePass</code>, six places</summary>

Its first line:

```cpp
    // beginScenePass, its first line (Chapter 18).
    const bool multisampled = targets.formats.samples != VK_SAMPLE_COUNT_1_BIT;   // Chapter 18
```

After the barrier for `targets.colorImage`:

```cpp
    // Chapter 18: the multisampled color, cleared every frame. Last frame's draws and its DONT_CARE store
    // wrote it; the store comes after the resolve's read, so waiting for writes covers that read too.
    if (multisampled)
    {
        transitionImage(commandBuffer, targets.multisampleColorImage,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    }
```

In Chapter 10's `if`, before its barrier, which then takes `testedDepth` in place of
`targets.depthImage`:

```cpp
        // Chapter 18: the image the depth TESTS use - the single-sample one at one sample, the multisampled
        // one above that. Either way its last writers were last frame's tests and store, and this is
        // Chapter 04's depth row.
        const VkImage testedDepth = multisampled ? targets.multisampleDepthImage : targets.depthImage;
```

and after it:

```cpp
        // Chapter 18: at more than one sample the single-sample depth is only the resolve's destination,
        // and a resolve - of depth too - writes at COLOR_ATTACHMENT_OUTPUT with COLOR_ATTACHMENT_WRITE.
        // The source also names the fragment tests, for a pass that reads this image after the scene pass
        // and hands it back (Chapter 21 section 5).
        if (multisampled)
        {
            transitionImage(commandBuffer, targets.depthImage,
                            VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                            VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT
                                | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                            VK_IMAGE_ASPECT_DEPTH_BIT);
        }
```

After the block with `clearColor`:

```cpp
    // Chapter 18: at more than one sample, draw into the multisampled image and resolve into the scene
    // target. Only the resolved pixels are kept.
    if (multisampled)
    {
        colorAttachment.imageView          = targets.multisampleColorView;
        colorAttachment.resolveMode        = VK_RESOLVE_MODE_AVERAGE_BIT;
        colorAttachment.resolveImageView   = targets.colorView;
        colorAttachment.resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorAttachment.storeOp            = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    }
```

After `depthAttachment`, which is no longer `const`:

```cpp
    // Chapter 18: the depth tests run on the multisampled depth; the resolve writes the single-sample one,
    // which is what Chapters 21 and 26 read after the pass.
    if (multisampled)
    {
        depthAttachment.imageView          = targets.multisampleDepthView;
        depthAttachment.resolveMode        = targets.depthResolveMode;
        depthAttachment.resolveImageView   = targets.depthView;
        depthAttachment.resolveImageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        depthAttachment.storeOp            = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    }
```

**The transfer.** With `MAX` the depth of what is behind the pole. With `SAMPLE_ZERO`
whatever the first of the four samples has seen, one or the other.

</details>

`endScenePass` does not change. But others rely on what its comment in `SceneTargets.h` says
about who wrote last. So it has to be right:

```cpp
// Ends the scope. Leaves the color target in COLOR_ATTACHMENT_OPTIMAL, last written at
// COLOR_ATTACHMENT_OUTPUT with COLOR_ATTACHMENT_WRITE - by draws at one sample, by the resolve at more
// (Chapter 18), which are the same stage and access. Leaves the depth target in DEPTH_ATTACHMENT_OPTIMAL,
// last written at EARLY_ and LATE_FRAGMENT_TESTS with DEPTH_STENCIL_ATTACHMENT_WRITE at one sample
// (Chapter 10), and at COLOR_ATTACHMENT_OUTPUT with COLOR_ATTACHMENT_WRITE by the resolve at more
// (Chapter 18): a reader's barrier names both.
```

---

## 6. Every scene pipeline declares the sample count

A pipeline must have the same number of samples as the images that it draws into, and the
number is fixed when it is made. A pipeline for one sample must never draw into a pass with
four. So everything that draws between `beginScenePass` and `endScenePass` has to know it.

`GraphicsPipelineDesc` gets two fields, at its end. The second one is for section 8:

```cpp
    VkSampleCountFlagBits       samples         = VK_SAMPLE_COUNT_1_BIT;   // Chapter 18: the pass's sample count
    bool                        alphaToCoverage = false;                   // Chapter 18 section 8
```

and in `createGraphicsPipeline` the state that has said "one sample" since the triangle becomes

```cpp
    const VkPipelineMultisampleStateCreateInfo multisample{
        .sType                 = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .rasterizationSamples  = desc.samples,
        .alphaToCoverageEnable = desc.alphaToCoverage ? VK_TRUE : VK_FALSE,
    };
```

**Work it out:** which of these pipelines get the scene's number, and which stay at one? The
triangle, the cubes, the meshes, the shadows, the composite pass, ImGui.

<details>
<summary>Check your answer</summary>

The first three draw into the scene. The shadows draw into the shadow map, and the last two
into the window. These have one sample.

</details>

In each demo that makes pipelines of its own, Triangle, Gradient and Cubes, it is one line,
after `.layout`:

```cpp
        .samples        = m_context.formats.samples,   // Chapter 18: the scene pass's sample count
```

and in `SceneRenderer::CreatePipelines`, in the same place, `.samples = m_formats.samples,`.

### Checkpoint 3: smooth poles

Build, and start `ShadowTest.usda` with `--msaa 4`. Compare with `--msaa 1`.

- [ ] The pillars have smooth edges. The poles are straight, and the wires are lines and no
      longer dashes.
- [ ] The leaves of the fence are as rough as before. **Why?** (Section 8 has the answer.)
- [ ] All other demos run with four samples, too, and validation is silent. Resize the window.
- [ ] **Is validation awake?** Give barrier 4 the stages and accesses of Chapter 10's depth
      barrier, on both sides. The layer must report `SYNC-HAZARD-WRITE-AFTER-WRITE` at
      `vkCmdEndRendering`, for that is where the resolve happens. Put it back.

---

## 7. Changing the sample count while running

A new number means new images, and those belong to the renderer. And it means new pipelines,
and those belong to the demos. The renderer does not even know them.

**Work it out:** which way have you already, that makes a demo build all its pipelines anew?
What does it cost? And what does the USD viewer lose on that way?

<details>
<summary>Check your answer</summary>

Choosing another demo: `switchDemo` calls `Teardown`, `Setup` and `Resize`. Nobody says that
the new demo has to be *another* one. It costs a moment, because meshes and pictures are
uploaded again. And the viewer loses nothing: the scene, your changes and the camera are in
the demo itself, and `Setup` imports only into an empty scene (Chapter 14, section 1).

</details>

> **Jump:** a *setting* is applied by taking a demo down and setting it up again. So
> `Teardown` and `Setup` are no longer only for coming and going. They are how every change
> of the formats reaches a demo. What must survive such a change belongs in the demo's own
> members, and not in anything that `Teardown` gives back.

<a id="ch18-live"></a>

### Attempt CH18-live: one click

Write `VulkanRenderer::setSampleCount`.

- If the number is the same, do nothing.
- A frame in flight may still use the old images and pipelines. So wait first, with Chapter
  8's `requireSafeDeviceIdle`. If it says that the device is lost, nothing new can be made:
  take the demo down, remember the error for `demoError()`, and return.
- Replace the two images. If that fails, go back to one sample, which needs none, and say so
  in the log. The program goes on.
- Set the active demo up again.

**Acceptance:** Checkpoint 4.

**Transfer:** why does the composite pass's descriptor set not have to be written again?

<details>
<summary>Hint 1: the order</summary>

Wait, destroy, set the new number, create, and then the demo. Its `Setup` reads the new
number from its context.

</details>

<details>
<summary>Hint 2: the active demo</summary>

`switchDemo(m_demo)`. It takes the pointer by value before it forgets the old one, so the
same demo may come back.

</details>

<details>
<summary>Hint 3: when making the images fails</summary>

One of the two may be there. `destroyMultisampleTargets` can deal with that.

</details>

<details>
<summary>Worked solution: <code>setSampleCount</code></summary>

```cpp
// VulkanRenderer.cpp, inside namespace pf::vulkan_graphics (Chapter 18).
void VulkanRenderer::setSampleCount(VkSampleCountFlagBits samples)
{
    if (samples == m_sampleCount) { return; }

    // The multisampled images and every scene pipeline are about to be replaced, and a frame in flight
    // may still be using them. A click in a panel, like a resize: one stall is fine.
    if (requireSafeDeviceIdle(m_device, "changing MSAA") == VK_ERROR_DEVICE_LOST)
    {
        if (m_demo != nullptr)
        {
            m_demo->Deactivate();
            m_demo->Teardown();
            m_demo = nullptr;
        }
        m_demoError = "Device lost while changing MSAA; no replacement resources were created.";
        Log::error(m_demoError.c_str());
        return;
    }
    destroyMultisampleTargets();
    m_sampleCount = samples;
    if (const auto created = createMultisampleTargets(m_swapchain.extent()); !created)
    {
        // Back to one sample, which needs no images of its own, so frames can still be drawn. The
        // picker then shows 1x, and the log says why.
        Log::error(std::format("MSAA {}x: {}", static_cast<uint32_t>(samples), created.message()).c_str());
        destroyMultisampleTargets();
        m_sampleCount = VK_SAMPLE_COUNT_1_BIT;
    }

    // Pipelines are built only in a demo's Setup, from DemoContext::formats (Chapter 09). Setting the
    // active demo up again is the one route that rebuilds all of them, whoever owns them.
    switchDemo(m_demo);
}
```

**The transfer.** It points to the scene's ordinary image, and that is still the same.

</details>

(Waiting stops the whole program for a moment. For a click that is fine. If pipelines
changed all the time, you would keep the old ones until no frame uses them any more. That is
a *deletion queue*: Chapter 6, section 8 describes it, and Chapter 63, section 6 builds one.)

**The list to choose from** has only the numbers that this device can do, in a small window
of its own. **Write it**, after the pattern of `drawPresentModePicker`:

```cpp
// Source/PillowFort/DebugPanels/ImGuiDebugPanels.h, beside drawPresentModePicker (Chapter 18).
    bool drawSampleCountPicker(std::span<const VkSampleCountFlagBits> supported,
                               VkSampleCountFlagBits& current);
```

<details>
<summary><code>drawSampleCountPicker</code></summary>

```cpp
// ImGuiDebugPanels.cpp, beside drawPresentModePicker (Chapter 18). True when the user picked another count.
bool ImGuiDebugPanels::drawSampleCountPicker(std::span<const VkSampleCountFlagBits> supported,
                                             VkSampleCountFlagBits& current)
{
    bool changed = false;

    // A small window of its own, right of "Frame": a row added to "Frame" would push its bottom edge
    // under the panels that Chapters 09, 10, and 20 open at y = 260.
    ImGui::SetNextWindowPos(uiPosition(360.0f, 10.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("MSAA", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        const std::string label = std::format("{}x", static_cast<uint32_t>(current));
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 5.0f);   // "64x" and the arrow
        if (ImGui::BeginCombo("Samples per pixel", label.c_str()))
        {
            for (const VkSampleCountFlagBits count : supported)
            {
                const std::string name = std::format("{}x", static_cast<uint32_t>(count));
                if (ImGui::Selectable(name.c_str(), count == current))
                {
                    changed = count != current;
                    current = count;
                }
            }
            ImGui::EndCombo();
        }
    }
    ImGui::End();
    return changed;
}
```

</details>

In `main` it goes right after the list of demos, before `Update`, for the same reason: a
demo must not be taken down after it has drawn its panels for this frame.

```cpp
        // Chapter 18: the scene's sample count. Applying it sets the demo up again, so it happens here, with
        // the demo switch, before Update draws the demo's panels.
        VkSampleCountFlagBits sampleCount = renderer.sampleCount();
        if (renderer.debugPanels().drawSampleCountPicker(renderer.supportedSampleCounts(), sampleCount))
        {
            renderer.setSampleCount(sampleCount);
        }
```

### Checkpoint 4: while it runs

Build, and open `ShadowTest.usda`. Fly somewhere, move a pillar, and choose 4x in the window
"MSAA". The edges are smooth, the camera is where you left it, and so is the pillar. Go up
and down through all the numbers. Validation is silent.

---

## 8. Alpha-to-coverage for cutouts

With four samples the edges of the pillars are smooth, and the leaves have steps as before.

**Work it out:** the graphics card asks for each sample whether it is inside of the
triangle. A leaf is a rectangle with a picture. What is the answer inside of it? And who
makes the edge of the leaf?

<details>
<summary>Check your answer</summary>

Inside of the rectangle all four say yes. The edge of the leaf is made by the shader, with
`discard`. It runs once for the pixel, so it throws away all four samples or none.

</details>

**Alpha-to-coverage** lets the shader decide for *some* of the samples. It writes an alpha
of 0.5, and about half of the samples are kept. (Which ones, and how exactly, is up to the
graphics card.) The others stay as they were, in color and in depth.

But the opacity of the picture as it is will not do. It goes from 0 to 1 within one texel,
and close up a texel is many pixels wide. That would be a broad, half transparent rim. You
want a rim that is about one *pixel* wide, wherever the leaf is.

How much does the opacity change from this pixel to the next? `fwidth(opacity)` knows
(Chapter 15, section 5). Divide by it, and the opacity changes by 1 from pixel to pixel:

```text
 coverage = (opacity - threshold) / fwidth(opacity) + 0.5        then clamped to [0, 1]
```

**Work it out:** the threshold is 0.5, and here the opacity changes by 0.2 from one pixel to
the next. How many of four samples are kept where the opacity is 0.40, 0.45, 0.50, 0.55 and
0.60?

<details>
<summary>Check your answer</summary>

```text
 opacity                       0.40     0.45     0.50     0.55     0.60
 (opacity - 0.5) / 0.2         -0.5    -0.25      0.0     0.25      0.5
 + 0.5, clamped: coverage       0.0     0.25      0.5     0.75      1.0
 intended count, at 4x       0 of 4   1 of 4   2 of 4   3 of 4   4 of 4
```

From none to all within 0.2, which is one pixel.

</details>

<a id="ch18-alpha-coverage"></a>

### Attempt CH18-alpha-coverage: the edge of a leaf

- **The shader** gets a third specialization constant, `constant_id = 2`. If a material has
  holes and the constant is true, it computes the coverage and writes it as the alpha of its
  color. If the constant is false, it throws away as before. For ordinary materials the
  alpha is 1.
- **`CreatePipelines`** sets the constant, and the field `alphaToCoverage` of the pipeline,
  from one and the same condition: the material has holes, and there is more than one
  sample.
- The opacity may be the same everywhere. Then `fwidth` is 0. Do not divide by it.

**Acceptance:** Checkpoint 5.

**Transfer:** only one of the two is set. What happens with the constant alone, and what
with the field alone?

<details>
<summary>Hint 1: the alpha is not a transparency</summary>

Nobody blends here. The composite pass does not even look at the alpha of the scene. It is
only a message to the graphics card about the samples.

</details>

<details>
<summary>Hint 2: with one sample</summary>

There it could only keep all or nothing. So one sample keeps its `discard`.

</details>

<details>
<summary>Hint 3: in numbers</summary>

`clamp((opacity - threshold) / max(fwidth(opacity), 1e-4) + 0.5, 0.0, 1.0)`.

</details>

<details>
<summary>Worked solution: the shader and the pipelines</summary>

In `Mesh.frag.glsl`, beside the other two constants:

```glsl
layout(constant_id = 2) const bool alphaToCoverage = false;   // Chapter 18: cutout edges as coverage
```

At the top of `main`, in place of the three lines with `discard`:

```glsl
    // Cut out first: nothing below matters for a discarded pixel. Chapter 18: with alpha-to-coverage the
    // edge becomes sample coverage instead, sharpened so it is one pixel wide at any distance.
    float opacity  = materialOpacity(uv);
    float coverage = 1.0;
    if (alphaCutout)
    {
        if (alphaToCoverage)
        {
            coverage = clamp((opacity - material.opacityThreshold) / max(fwidth(opacity), 1e-4) + 0.5, 0.0, 1.0);
        }
        else if (opacity < material.opacityThreshold)
        {
            discard;
        }
    }
```

and its last line:

```glsl
    outColor = vec4(min(color, vec3(64000.0)), coverage);
```

In `CreatePipelines` the struct and its entries grow by one:

```cpp
// In CreatePipelines (Chapter 15, grown in Chapter 18): the three constants the mesh fragment shader declares.
struct MeshSpecialization
{
    uint32_t shadingMode     = 0;          // constant_id 0
    VkBool32 alphaCutout     = VK_FALSE;   // constant_id 1 - a GLSL bool is a 4-byte VkBool32
    VkBool32 alphaToCoverage = VK_FALSE;   // constant_id 2 - Chapter 18
};
const VkSpecializationMapEntry meshEntries[] = {
    { .constantID = 0, .offset = offsetof(MeshSpecialization, shadingMode), .size = sizeof(uint32_t) },
    { .constantID = 1, .offset = offsetof(MeshSpecialization, alphaCutout), .size = sizeof(VkBool32) },
    { .constantID = 2, .offset = offsetof(MeshSpecialization, alphaToCoverage), .size = sizeof(VkBool32) },
};

// Chapter 18: alpha-to-coverage needs samples to cover. At one sample a cutout keeps its discard.
const bool multisampled = m_formats.samples != VK_SAMPLE_COUNT_1_BIT;
```

in the inner loop:

```cpp
        const bool               toCoverage = cutout && multisampled;
        const MeshSpecialization values{
            .shadingMode     = mode,
            .alphaCutout     = cutout ? VK_TRUE : VK_FALSE,
            .alphaToCoverage = toCoverage ? VK_TRUE : VK_FALSE,
        };
        const VkSpecializationInfo specialization{
            .mapEntryCount = 3,
            .pMapEntries   = meshEntries,
            .dataSize      = sizeof(values),
            .pData         = &values,
        };
```

and in the description, in place of the line with `.samples`:

```cpp
            .samples                = m_formats.samples,   // Chapter 18
            .alphaToCoverage        = toCoverage,
```

**The transfer.** With the constant alone the shader writes a coverage and throws nothing
away, and nobody turns it into samples: the leaves are full rectangles. With the field alone
the shader throws away as before, and the alpha of 1 keeps all samples: nothing has changed.

</details>

### Checkpoint 5: soft leaves

Build, and look at the fence with 1x and with 4x. This is the same piece of the picture in
both, three times as large:

  ![A crop of the shadow test scene's start view at one sample per pixel, magnified three times: the leaf fence on the left, boxes behind it, and the pole fence on the right. The thin wires break into dashes, the poles have steps, and the edges of the boxes and the oval leaves are pixel staircases.](images/18-msaa-1x-crop.png)

  ![The same crop at 4x MSAA, with alpha-to-coverage on the leaves: the poles and wires are unbroken lines, and the edges of the boxes and the leaves are smooth.](images/18-msaa-4x-crop.png)

- [ ] At 4x the leaves have soft edges, and are not transparent otherwise.
- [ ] At 1x they are cut as before.
- [ ] The *shadows* of the leaves have not changed. The shadow map has one sample.

It has its limits. Four samples can show five steps, from nothing to all. That is enough for
an edge, and far too little for glass. And two leaves one behind the other usually lose the
*same* samples, so together they do not cover more than one alone.

<details>
<summary>Running the shader for each sample</summary>

A tiny highlight still flashes, because the shader runs once for each pixel. It can be told
to run for each sample (`sampleShadingEnable`, and a feature of the device). Then the whole
shader costs four times as much. It is not built here.

</details>

---

## 9. What MSAA cannot fix

Go back from the fence, about 60 m. The wires are thinner than a quarter of a pixel there.
They break into dashes again, and flicker when you move. Farther away the poles follow. Four
samples are a finer grid, but still a grid.

**Work it out:** you could take 8. What else could you do, if you may use the *last* frames as well?

<details>
<summary>Check your answer</summary>

Look at slightly different places in each frame, and average over the last few. This is
called **temporal anti-aliasing**, TAA. Every pixel then sees many places, and it helps with
highlights, too.

It has a price. When something moves, you have to know where its pixel was in the last
frame, and to notice when something else was there. Otherwise everything leaves a trail. The
guide [names it and does not build it](../VulkanTutorial.md#named-not-built).

</details>

---

## Exit check

Run the viewer on `ShadowTest.usda` under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses). From
now on that means with 4x as well as with 1x.

- [ ] Checkpoints 4 and 5 are still true, and what checkpoint 3 says about pillars, poles and wires.
- [ ] Minimize and restore at 4x, and resize. The picture is never stretched.
- [ ] Shadows look the same with every number of samples, their edges included.
- [ ] In `CreatePipelines`, set `toCoverage` to `false` for one run. The leaves have steps,
      and the pillars have none. Put it back.

Next: [19 — Instancing and Indirect Draws](19-Instancing-And-Indirect.md)
