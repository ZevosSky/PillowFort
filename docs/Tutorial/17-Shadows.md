# 17 — Shadows

**Goal:** the sun throws shadows across a scene. They hold still when you fly, they sit at the
feet of things, and they are sharp close to you and still there a hundred metres away.
**Part 1** (sections 1–10) makes one shadow map and repairs, one after the other, all that is
wrong with it. **Part 2** (sections 11–14) uses four.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, end of section 2 | A camera for the sun | The world as the sun sees it, while you hold a key |
| 2, end of section 4 | An image for depth, and pipelines that write nothing else | Nothing new, and no word from validation |
| 3, end of section 8 | The pass, and the question "can the sun see me?" | Shadows, and stripes on everything |
| 4, end of section 9 | A small nudge, in two places | No stripes |
| [5, end of section 10](#shadows-one-map-checkpoint) | A filter | Soft edges |
| 6, end of section 11 | Four maps in place of one | Sharp shadows close to you, and three new faults |
| 7, end of section 12 | A box that moves in steps | Edges that hold still |
| 8, end of section 13 | A soft change from map to map | No lines on the ground |

**ROADMAP:** step 18.

**Module:** `ShadowMaps` in `Source/PillowFort/VulkanGraphics/` (`pf::vulkan_graphics`) owns
everything about the technique. `SceneRenderer` owns one of them, as it owns its meshes, and
draws into it. New shaders are in `Shaders/Shadows/`, and `Shaders/Include/Shadows.glsl` is
for everyone who wants to know whether the sun gets there.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter)
lists what is taught here: a box around what you see, and a projection without perspective
(section 2); from a position to a place in a picture (section 6); how depth changes along a
slope (section 9); even and uneven steps (section 11); the smallest ball around a slice of
the view (section 12).

**Prerequisites:** Chapter 16, built and running: the light list with its sun
([section 4](16-Lights.md#4-the-light-buffer)) and the loop over the lights
([section 5](16-Lights.md#5-forward-shading-one-loop-over-the-lights)). From earlier chapters:

- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer):
  the three questions behind a barrier, and that something written and read in *every* frame
  needs one in each direction.
- Chapter 6, sections [4](06-Shaders-And-Pipelines.md#4-the-graphics-pipeline) and
  [8](06-Shaders-And-Pipelines.md#8-when-the-second-pipeline-arrives): `GraphicsPipelineDesc`
  and `createGraphicsPipeline`.
- Chapter 8: images and samplers
  ([section 3](08-Resources-And-Descriptors.md#3-images-and-the-offscreen-hdr-target)),
  descriptor sets ([section 6](08-Resources-And-Descriptors.md#6-descriptor-sets)), structs
  for two languages ([section 8](08-Resources-And-Descriptors.md#8-one-layout-two-languages)).
- Chapter 10: [section 1](10-Cameras-And-Depth.md#1-four-spaces-and-the-one-you-already-know)'s
  spaces, `glm::lookAt`, the camera's projection, and
  [section 7](10-Cameras-And-Depth.md#7-the-per-frame-buffer)'s buffers.
- Chapter 12: `DrawItem`, `CollectDraws`, and culling.
- Chapter 15: materials with holes, `materialOpacity`, and `discard`
  ([section 11](MaterialsShadingAndTangents.md#11-the-mesh-shaders-rewritten)).

Sections 2, 4 and 6 add files, so rerun `GenerateProjects.bat` there.

---

## What you are actually writing

![The demo's Record with shadows: after the host writes, ShadowMaps::Record fits each cascade into ShadowData and, between two barriers, draws a depth-only pass from the sun into one layer of the shadow map per cascade. In the scene pass, Mesh.frag.glsl samples the map at set 0 binding 4 and dims only the sun's light.](images/a-frame-with-a-shadow-pass.svg)

A frame goes over the scene twice now. First from the sun: only depth is written, into an image
that nobody ever sees. Then from the camera, as before, and each pixel looks into that image.

> **Jump:** until now there was one camera, yours. Here comes a second one, the sun's, and it is
> there only to answer questions. Keep two spaces apart: **view space**, where "near" means near
> *you*, and **light space**, where it means near *the sun*. The sun's camera follows yours in
> every frame, and most of what goes wrong in this chapter comes from that.

---

<a id="shadows-one-map"></a>

# Part 1 — Shadow maps (sections 1–10)

## 1. The idea, and where it goes wrong

A point is in the shadow if something stands between it and the sun. Seen from the sun, that
means: something *hides* it. And who hides whom is what a depth buffer knows. So draw the
scene from the sun and keep only the depth. That image is the **shadow map**. Each of its
texels holds how far the light got.

Then draw the picture. For each pixel, work out where its point lies in that image, and how
far from the sun it is:

```text
farther from the sun than what the shadow map holds   ->   something is in front of it: shadow
not farther                                           ->   this is what the sun hit: light
```

**Work it out:** this image has only so many texels, and each covers a patch of the ground,
say 10 cm wide. What will the edge of a shadow look like? And one texel holds *one* depth.
What may happen on ground that lies aslant to the sun?

<details>
<summary>Check your answers</summary>

The edge has steps of 10 cm. Sections 10 to 12 are about that.

On slanting ground the points of one patch are at different depths, and the texel knows only
one of them. Half of the patch is farther from the sun than that, and takes itself for
hidden. The ground throws a shadow on itself. That is section 9.

</details>

---

## 2. The light's camera: fitted to what you can see

The sun is so far away that its rays are parallel. So its camera has no perspective. It does
not see a pyramid but a **box**, and a thing far from it looks as large as a near one. Such
a projection is called **orthographic**.

Where should the box be? The map has 2048 × 2048 texels, however much it covers. So it
should cover as little as possible: only what *you* see, and that not farther than
`maxDistance`, 120 m.

**Work it out:** a tower stands *behind* you, and the sun is low behind the tower. Does the
box around what you see have the tower in it? What happens to its shadow, and what do you do
about it?

<details>
<summary>Check your answer</summary>

It does not, and its shadow is missing from the ground in front of you. A thing that throws
a shadow need not be in the box *sideways*, for then its shadow would not be in it, either.
But it may be nearer to the sun. So the front of the box is pulled back towards the sun, by
`casterReach`, 200 m.

At the other end nothing has to be added. What is behind everything that you see cannot
throw a shadow on it.

![Light space seen from the side, the sunlight running left to right: the light's box is tight around the slice of the view across the light, and its near plane is pulled back towards the sun by casterReach. So a tower outside the slice, nearer the sun, still shades the ground inside it.](images/light-box-around-the-view-slice.svg)

</details>

### What the fit produces: `ShadowData`

The shaders need the result, so it is a struct for both languages. It is made for the four
maps of Part 2 at once. Part 1 uses only the first place of each array. In
`SharedShaderTypes.h` it goes after `ToneMapping`'s asserts, and the closing brace moves
below it once more:

```c
/* Chapter 17: the sun's cascaded shadow maps. */
#define SHADOW_CASCADE_COUNT 4          /* layers in the shadow map; ShadowData::cascadeCount uses 1 to 4 of them */

#define SHADOW_FLAG_ENABLED       1u    /* off: sunShadow() returns 1 and nothing reads the map */
#define SHADOW_FLAG_SHOW_CASCADES 2u    /* cascadeDebugColor() tints each cascade */

struct ShadowData                       /* GLSL: ShadowBlock, std140, set 0 binding 3 */
{
    mat4  cascadeViewProjection[SHADOW_CASCADE_COUNT];   /*   0  world -> the cascade's light clip space */
    vec4  cascadeSplits;                /* 256  view depth where each cascade ends, metres */
    vec4  cascadeTexelSize;             /* 272  world-space width of one texel of each cascade, metres */
    vec4  sunDirection;                 /* 288  xyz the direction sunlight travels (unit); w unused */
    float normalOffset;                 /* 304  receiver offset along its normal, in texels */
    float blendFraction;                /* 308  fraction of each cascade blended into the next */
    float maxDistance;                  /* 312  view depth where shadows end */
    uint  flags;                        /* 316  SHADOW_FLAG_* */
    int   filterRadius;                 /* 320  PCF taps either side: 0 is one tap, 1 is 3 x 3 */
    uint  cascadeCount;                 /* 324  cascades in use, 1 to SHADOW_CASCADE_COUNT */
    uint  padding0;
    uint  padding1;
};
```

```c
#ifdef __cplusplus
    static_assert(sizeof(ShadowData) == 336, "ShadowData layout drifted.");
    static_assert(offsetof(ShadowData, cascadeSplits) == 256, "ShadowData alignment drifted.");
    static_assert(offsetof(ShadowData, normalOffset) == 304, "ShadowData alignment drifted.");
    static_assert(offsetof(ShadowData, filterRadius) == 320, "ShadowData alignment drifted.");
    static_assert(offsetof(ShadowData, cascadeCount) == 324, "ShadowData alignment drifted.");
    }
#endif
```

(Four numbers in one `vec4`, and not a `float[4]`: in a uniform block each place of an array
takes 16 bytes, so C++ and GLSL would not agree.)

### The class

`ShadowMaps` owns the image, the buffers and the pipelines. It does *not* own what it draws.
For that it is given a function to call, so that it never has to know what a mesh is. Its
settings are plain numbers that a demo keeps.
`Source/PillowFort/VulkanGraphics/ShadowMaps.h`, whole:

```cpp
// Source/PillowFort/VulkanGraphics/ShadowMaps.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/Scene/Camera.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include "SharedShaderTypes.h"

#include <glm/glm.hpp>
#include <vma/vk_mem_alloc.h>

#include <array>
#include <functional>
#include <optional>

namespace pf::vulkan_graphics {

// Everything an ImGui panel tunes live. CPU state: the demo owns it, so it survives a re-Setup.
struct ShadowSettings
{
    bool  enabled       = true;
    float maxDistance   = 120.0f;   // metres of view depth that receive shadows (section 2)
    float casterReach   = 200.0f;   // metres towards the sun, past each cascade, that still cast (section 2)
    float biasConstant  = 2.0f;     // rasterizer depth bias, in units of the format's smallest step (section 9)
    float biasSlope     = 2.0f;     // rasterizer depth bias, times the polygon's depth slope (section 9)
    float normalOffset  = 1.0f;     // receiver offset along its normal, in shadow texels (section 9)
    int   filterRadius  = 1;        // PCF: 0 = one sampler lookup, 1 = 3x3 lookups (section 10)
};

// The "Shadows" window. True if anything changed.
bool drawShadowPanel(ShadowSettings& settings);

// Draws casters into one cascade. Record calls it inside that cascade's rendering scope, with the
// viewport, scissor, and depth bias set and set 0 bound with CasterLayout(false). Two are passed:
// the scene's casters (SceneRenderer's loop, section 7) and optional extra ones - Chapter 27 draws a
// terrain impostor through that one. A callback binds CasterPipeline(cutout) or a depth-only pipeline
// of its own (DepthFormat(), one sample, no color attachments, VK_DYNAMIC_STATE_DEPTH_BIAS_ENABLE and
// VK_DYNAMIC_STATE_DEPTH_BIAS); one whose layout differs from CasterLayout's rebinds set 0 itself.
using ShadowCasterCallback = std::function<void(VkCommandBuffer commandBuffer, uint32_t cascade)>;

class ShadowMaps
{
public:
    ShadowMaps() = default;
    ShadowMaps(const ShadowMaps&) = delete;
    ShadowMaps& operator=(const ShadowMaps&) = delete;

    // Image, views, sampler, and the per-frame ShadowData buffers. Leaves the map in
    // SHADER_READ_ONLY_OPTIMAL with shadows off, so a demo that never records shadows still draws.
    InitializationResult Initialize(const VulkanContext& context, uint32_t resolution = 2048);   // sections 3, 4 and 6
    InitializationResult CreatePipelines(VkPipelineCache cache, VkDescriptorSetLayout frameSetLayout,
                                         VkDescriptorSetLayout materialSetLayout);              // section 4
    void DestroyPipelines();
    void Shutdown();                                     // device idle; safe after a partial Initialize

    // In the demo's Record, after the fence wait and before the scene pass: fit the cascades, write this
    // frame's ShadowData, draw every cascade, and leave the map ready for the fragment shader.
    [[nodiscard]] InitializationResult Record(VkCommandBuffer commandBuffer, uint32_t frameIndex, VkDescriptorSet frameSet,
                const scene::Camera& camera, const glm::mat4& view, float aspect,
                std::optional<glm::vec3> sunDirection,             // the direction sunlight travels
                const ShadowSettings& settings,
                const ShadowCasterCallback& drawCasters,           // the scene's casters (section 7)
                const ShadowCasterCallback& extraCasters);         // anything else; empty for none (section 5)

    VkDescriptorBufferInfo DataBufferInfo(uint32_t frameIndex) const;   // for set 0 binding 3
    VkDescriptorImageInfo  MapImageInfo() const;                         // for set 0 binding 4
    VkFormat               DepthFormat() const { return SHADOW_FORMAT; }
    VkPipeline             CasterPipeline(bool cutout) const { return cutout ? m_cutoutPipeline : m_opaquePipeline; }
    VkPipelineLayout       CasterLayout(bool cutout) const   { return cutout ? m_cutoutLayout : m_opaqueLayout; }

private:
    // Section 3 says why 16 bits.
    static constexpr VkFormat SHADOW_FORMAT = VK_FORMAT_D16_UNORM;

    void FitCascades(const scene::Camera& camera, const glm::mat4& view, float aspect,
                     const glm::vec3& sunDirection, const ShadowSettings& settings);            // sections 2, 11, 12

    VulkanContext   m_context;                                  // a copy of borrowed handles
    uint32_t        m_resolution      = 0;
    bool            m_linearFiltering = false;                  // section 6: hardware 2x2 PCF available

    VkImage                                       m_image      = VK_NULL_HANDLE;
    VmaAllocation                                 m_allocation = VK_NULL_HANDLE;
    VkImageView                                   m_arrayView  = VK_NULL_HANDLE;   // all layers: sampled
    std::array<VkImageView, SHADOW_CASCADE_COUNT> m_layerViews{};                  // one layer: rendered
    VkSampler                                     m_sampler    = VK_NULL_HANDLE;
    std::array<AllocatedBuffer, FRAMES_IN_FLIGHT> m_dataBuffers;

    VkPipelineLayout m_opaqueLayout   = VK_NULL_HANDLE;   // set 0 + ShadowDrawData
    VkPipelineLayout m_cutoutLayout   = VK_NULL_HANDLE;   // set 0 + set 1 (material) + ShadowDrawData
    VkPipeline       m_opaquePipeline = VK_NULL_HANDLE;   // vertex stage only
    VkPipeline       m_cutoutPipeline = VK_NULL_HANDLE;   // plus a fragment shader that discards

    shared::ShadowData m_data{};                          // what the last Record fitted and wrote
};

} // namespace pf::vulkan_graphics
```

You write its functions one after the other in the next sections. A function that is
declared and not written does no harm as long as nobody calls it.

`ShadowMaps.cpp` begins with two helpers, at file scope:

```cpp
// File scope, above the namespace block. One cascade's light camera, and the world-space width of one
// of its texels.
struct CascadeFit
{
    glm::mat4 viewProjection{ 1.0f };
    float     texelSize = 0.0f;
};

// File scope. Any up vector not parallel to the light works, as long as it is the same every frame.
static glm::vec3 lightUp(const glm::vec3& sunDirection)
{
    return std::abs(sunDirection.y) > 0.99f ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
}
```

`texelSize` is how many metres one texel covers. If the box is not square, take the larger
side. (And `glm::lookAt` needs an "up". Any will do that is not the direction of the light,
but it has to be the same one in every frame.)

<a id="ch17-sun-camera"></a>

### Attempt CH17-sun-camera: a box around what you see

```cpp
static CascadeFit fitTight(const glm::mat4& cameraToWorld, float tanHalfFovY, float aspect,
                           float sliceNear, float sliceFar, const glm::vec3& sunDirection,
                           uint32_t resolution, float casterReach);
```

- What you see between two distances is a slice of a pyramid, with eight corners. In your
  camera's space, at the distance *d*, it reaches *d* · `tanHalfFovY` up and down, and
  `aspect` times that to the sides. Bring the corners into the world.
- Look at their middle along the sunlight, with `glm::lookAt`.
- In that space, find the smallest box around the eight corners. Its sides are what
  `glm::ortho` wants.
- Pull its front back by `casterReach`.
- Turn y round. In Chapter 10 it was enough to negate one number of the matrix. This box
  does not lie evenly around the point that the camera looks at, so that would shift the
  picture as well. Let `glm::ortho` do it: hand it top and bottom the other way round.

**Acceptance:** Checkpoint 1.

**Transfer:** you look at the ground at your feet, and then along the street. Does the box
change its size? What does that mean for a texel?

<details>
<summary>Hint 1: the eight corners in one loop</summary>

The three lowest bits of a counter from 0 to 7 say left or right, down or up, near or far.
In view space you look along −Z.

</details>

<details>
<summary>Hint 2: near and far have the opposite sign</summary>

`glm::ortho` wants *distances* in front of the camera. In its space the things in front have
a negative z. So the corner nearest to the sun has the *largest* z, and the front of the box
is at the distance `-high.z`.

</details>

<details>
<summary>Hint 3: a distance below zero</summary>

If the corners lie 5 m to 95 m before the sun's camera and the reach is 200 m, the front is
at −195 m, behind it. For a box that is fine. It has no eye that it must be in front of.

</details>

<details>
<summary>Worked solution: <code>fitTight</code></summary>

```cpp
// File scope. Section 2: the tightest box around the slice of the view between sliceNear and
// sliceFar, seen from the sun. Wastes nothing, and shimmers as the camera moves (section 12).
static CascadeFit fitTight(const glm::mat4& cameraToWorld, float tanHalfFovY, float aspect,
                           float sliceNear, float sliceFar, const glm::vec3& sunDirection,
                           uint32_t resolution, float casterReach)
{
    // The slice's eight corners: view space, where the camera looks down -Z, then world space.
    const float tanHalfFovX = tanHalfFovY * aspect;
    std::array<glm::vec3, 8> corners;
    glm::vec3 centre(0.0f);
    for (uint32_t i = 0; i < 8; ++i)
    {
        const float     depth = (i & 4) ? sliceFar : sliceNear;
        const glm::vec4 corner((i & 1 ? 1.0f : -1.0f) * depth * tanHalfFovX,
                               (i & 2 ? 1.0f : -1.0f) * depth * tanHalfFovY, -depth, 1.0f);
        corners[i] = glm::vec3(cameraToWorld * corner);
        centre    += corners[i] / 8.0f;
    }

    // Look at the slice along the sunlight, and box the corners in that light's view space.
    const glm::mat4 lightView = glm::lookAt(centre - sunDirection, centre, lightUp(sunDirection));
    glm::vec3 low(std::numeric_limits<float>::max());
    glm::vec3 high(std::numeric_limits<float>::lowest());
    for (const glm::vec3& corner : corners)
    {
        const glm::vec3 p = glm::vec3(lightView * glm::vec4(corner, 1.0f));
        low  = glm::min(low, p);
        high = glm::max(high, p);
    }

    // View space looks down -Z, so the corner nearest the sun has the largest z, and the near plane
    // sits at distance -high.z. Pull it casterReach further towards the sun: a tree outside the
    // slice can still shade the ground inside it.
    // Top and bottom change places here: the tutorial's one Y flip. Chapter 10's way, one negated
    // number, would also shift this box, which does not lie evenly around the point looked at.
    const glm::mat4 projection = glm::ortho(low.x, high.x, high.y, low.y, -high.z - casterReach, -low.z);

    const float width = std::max(high.x - low.x, high.y - low.y);
    return { projection * lightView, width / static_cast<float>(resolution) };
}
```

`ShadowMaps.cpp` includes `ShadowMaps.h`, `<glm/gtc/matrix_transform.hpp>`, `<algorithm>`,
`<cmath>` and `<limits>` for it.

**The transfer.** Yes, all the time. A texel covers more of the world in one frame than in
the next. Section 12 comes back to that.

</details>

`FitCascades` puts it to use. For now it makes one box, from the near plane to `maxDistance`:

```cpp
// ShadowMaps.cpp, inside namespace pf::vulkan_graphics. Part 1: one cascade, from the near plane
// to maxDistance. Section 11 splits the range; section 12 adds the stable fit.
void ShadowMaps::FitCascades(const scene::Camera& camera, const glm::mat4& view, float aspect,
                             const glm::vec3& sunDirection, const ShadowSettings& settings)
{
    const glm::mat4 cameraToWorld = glm::inverse(view);
    const float     tanHalfFovY   = std::tan(camera.verticalFov * 0.5f);
    const float     farDistance   = std::min(settings.maxDistance, camera.farPlane);

    const CascadeFit fit = fitTight(cameraToWorld, tanHalfFovY, aspect, camera.nearPlane, farDistance,
                                    sunDirection, m_resolution, settings.casterReach);
    m_data.cascadeViewProjection[0] = fit.viewProjection;
    m_data.cascadeSplits[0]         = farDistance;
    m_data.cascadeTexelSize[0]      = fit.texelSize;
    m_data.cascadeCount = 1;
    m_data.sunDirection = glm::vec4(sunDirection, 0.0f);
    m_data.maxDistance  = farDistance;
}
```

### Checkpoint 1: through the eyes of the sun

Nobody would normally look through this camera. Do it once. Put this into the public part of
`ShadowMaps`, for this checkpoint only:

```cpp
    // Checkpoint 1 only: the camera that nobody looks through.
    glm::mat4 SunCamera(const scene::Camera& camera, const glm::mat4& view, float aspect, const glm::vec3& sunDirection)
    {
        m_resolution = 2048;
        FitCascades(camera, view, aspect, sunDirection, ShadowSettings{});
        return m_data.cascadeViewProjection[0];
    }
```

and this into the viewer's `Record`, after `WriteLights`. (`ShadowMaps.h` and `<imgui.h>`
have to be included.)

```cpp
    // Checkpoint 1 only: hold down L to look through the sun's camera.
    if (const auto sun = m_sceneRenderer.SunDirection(frame.frameIndex); sun && ImGui::IsKeyDown(ImGuiKey_L))
    {
        static vulkan_graphics::ShadowMaps shadows;
        frameData.viewProjection = shadows.SunCamera(camera, frameData.view, aspect, *sun);
        if (auto result = m_sceneRenderer.WriteFrameData(frame.frameIndex, frameData); !result) { return result; }
    }
```

Run `GenerateProjects.bat`, build, and open `ShadowTest.usda`. Rows of pillars, a ball, a
fence. **Hold down L.**

- That is your scene, seen from the sun. It is stretched, because the box is not as wide as
  your window. **What you see now is lit. What is hidden now is in the shadow.** There is
  nothing more to the idea.
- Hold L and turn round with the mouse. The sun's camera follows what you see.
- Turn by about 60°, so that most of the pillars leave your picture. Hold L, and untick
  "Frustum culling". Things appear. **Which ones, and why do they matter?**

<details>
<summary>Check your answer</summary>

Those that your own camera does not see. They are not in your picture, but their shadows may
be. So the sun must not draw the list that was culled for *your* camera. In section 7 it
gets one of its own.

</details>

Take both pieces out again.

---

## 3. The shadow image

It is one depth image, 2048 × 2048, with four **layers**, one for each map of Part 2. Part 1
uses the first.

**Work it out:** Chapter 10 took 32 bits for the scene's depth, because perspective puts
nearly all of the precision close to the camera. Here 16 bits are enough. Why?

<details>
<summary>Check your answer</summary>

Without perspective, depth is simply distance, and all steps are equal. The box is about 420
m deep here, and 420 m in 65,536 steps are 6.4 mm each, everywhere.

</details>

`D16_UNORM` has another good side: every device can draw into it and read it. It takes half
the memory, 32 MiB for the four. (A third reason comes in section 9.)

**This is the first part of `ShadowMaps::Initialize`.** Most of it you know from Chapter 8:

```cpp
InitializationResult ShadowMaps::Initialize(const VulkanContext& context, uint32_t resolution)
{
    m_context    = context;
    m_resolution = resolution;

    // Section 3. D16_UNORM is mandatory as a sampled depth attachment; linear filtering of it is not.
    VkFormatProperties formatProperties{};
    vkGetPhysicalDeviceFormatProperties(m_context.physicalDevice, SHADOW_FORMAT, &formatProperties);
    m_linearFiltering = (formatProperties.optimalTilingFeatures
                         & VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT) != 0;
    if (!m_linearFiltering)
    {
        Log::warning("D16_UNORM cannot be filtered linearly here; shadow taps fall back to NEAREST.");
    }

    const VkImageCreateInfo imageInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = SHADOW_FORMAT,
        .extent        = { resolution, resolution, 1 },
        .mipLevels     = 1,
        .arrayLayers   = SHADOW_CASCADE_COUNT,               // one layer per cascade
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT   // the shadow pass draws into it
                       | VK_IMAGE_USAGE_SAMPLED_BIT,                   // the scene pass compares against it
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocationInfo{
        .flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO,
    };
    if (vmaCreateImage(m_context.allocator, &imageInfo, &allocationInfo, &m_image, &m_allocation, nullptr)
        != VK_SUCCESS)
    {
        return InitializationResult::failure("vmaCreateImage failed for the shadow map.");
    }
```

What not every device can do is filter this format linearly. Section 6 would like to have
that, so the function asks.

The image needs two kinds of views. What you draw into must be a single layer. A shader that
reads wants all of them at once, as an *array*:

```cpp
    // One view of every layer for sampling, and one view per layer to render each cascade into.
    VkImageViewCreateInfo viewInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = m_image,
        .viewType         = VK_IMAGE_VIEW_TYPE_2D_ARRAY,
        .format           = SHADOW_FORMAT,
        .subresourceRange = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, SHADOW_CASCADE_COUNT },
    };
    VkImageView arrayView = VK_NULL_HANDLE;
    if (vkCreateImageView(m_context.device, &viewInfo, nullptr, &arrayView) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateImageView failed for the shadow map array.");
    }
    m_arrayView = arrayView;
    for (uint32_t layer = 0; layer < SHADOW_CASCADE_COUNT; ++layer)
    {
        viewInfo.viewType         = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.subresourceRange = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, layer, 1 };
        VkImageView layerView = VK_NULL_HANDLE;
        if (vkCreateImageView(m_context.device, &viewInfo, nullptr, &layerView) != VK_SUCCESS)
        {
            return InitializationResult::failure("vkCreateImageView failed for a shadow cascade.");
        }
        m_layerViews[layer] = layerView;
    }
```

And everything goes back in the opposite order. A `Shutdown` before any `Initialize` must do
no harm:

```cpp
void ShadowMaps::Shutdown()
{
    if (m_context.device == VK_NULL_HANDLE) { return; }   // never initialized

    DestroyPipelines();
    for (AllocatedBuffer& buffer : m_dataBuffers)
    {
        if (buffer.buffer != VK_NULL_HANDLE) { destroyBuffer(m_context, buffer); }
    }
    vkDestroySampler(m_context.device, m_sampler, nullptr);
    for (VkImageView& view : m_layerViews)
    {
        vkDestroyImageView(m_context.device, view, nullptr);
        view = VK_NULL_HANDLE;
    }
    vkDestroyImageView(m_context.device, m_arrayView, nullptr);
    vmaDestroyImage(m_context.allocator, m_image, m_allocation);   // a null image is a no-op
    m_sampler    = VK_NULL_HANDLE;
    m_arrayView  = VK_NULL_HANDLE;
    m_image      = VK_NULL_HANDLE;
    m_allocation = VK_NULL_HANDLE;
    m_context    = {};
}
```

There is one image, although two frames may be in flight. Section 5's barrier makes the
second wait for the first.

---

## 4. A pipeline that only writes depth

From each triangle this pass wants one thing, its depth. So there is no color attachment,
and for a solid thing there is no fragment shader at all. The graphics card makes the depth
without one, and that is the fastest it can draw.

Chapter 6's `createGraphicsPipeline` expects both. Its description need not change: an empty
path and an empty list already say "none". Change its comment:

```cpp
    std::filesystem::path       fragmentShader;   // Chapter 17: empty for a depth-only pipeline
```

In the function, the beginning becomes

```cpp
    // Chapter 17: a depth-only pipeline has no fragment stage at all.
    const bool hasFragmentStage = !desc.fragmentShader.empty();

    const std::vector<uint32_t> vertexSpirv   = readSpirv(desc.vertexShader);     // logs if missing
    const std::vector<uint32_t> fragmentSpirv = hasFragmentStage ? readSpirv(desc.fragmentShader)
                                                                 : std::vector<uint32_t>{};
    if (vertexSpirv.empty() || (hasFragmentStage && fragmentSpirv.empty())) { return VK_NULL_HANDLE; }

    const VkShaderModule vertexModule   = createShaderModule(device, vertexSpirv);
    if (vertexModule == VK_NULL_HANDLE) { return VK_NULL_HANDLE; }
    const VkShaderModule fragmentModule = hasFragmentStage ? createShaderModule(device, fragmentSpirv)
                                                           : VK_NULL_HANDLE;
    if (hasFragmentStage && fragmentModule == VK_NULL_HANDLE)
    {
        vkDestroyShaderModule(device, vertexModule, nullptr);
        return VK_NULL_HANDLE;
    }
```

the number of stages is `hasFragmentStage ? 2u : 1u`, and there is one blend state for each
color attachment, so none here:

```cpp
    // One blend state per color attachment; a depth-only pipeline has none (Chapter 17).
    const std::vector<VkPipelineColorBlendAttachmentState> blendAttachments(desc.colorFormats.size(),
                                                                            blendAttachment);
    const VkPipelineColorBlendStateCreateInfo colorBlend{
        .sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .attachmentCount = static_cast<uint32_t>(blendAttachments.size()),
        .pAttachments    = blendAttachments.data(),
    };
```

### The shaders of the pass

The vertex shader is the mesh's, with all but the position left out. Its matrix comes from
`ShadowData`, and the draw says which of the four:

```glsl
// Shaders/Shadows/ShadowDepth.vert.glsl - Chapter 17. Every shadow caster goes through this; opaque
// casters have no fragment shader at all.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "SharedShaderTypes.h"

layout(location = 0) in  vec3 position;   // scene::Vertex, Chapter 11's vertex input
layout(location = 2) in  vec2 uv;
layout(location = 0) out vec2 outUv;      // read only by ShadowCutout.frag

layout(std140, set = 0, binding = 3) uniform ShadowBlock { ShadowData shadowData; };
layout(push_constant) uniform ShadowDrawBlock { ShadowDrawData draw; };

void main()
{
    gl_Position = shadowData.cascadeViewProjection[draw.cascade] * draw.model * vec4(position, 1.0);
    outUv       = uv;
}
```

What a draw pushes, in `SharedShaderTypes.h` between `ToneMapping`'s asserts and `ShadowData`:

```c
/* Shaders/Include/SharedShaderTypes.h - Chapter 17. GLSL: ShadowDrawBlock, the shadow pass's push constants. */
struct ShadowDrawData
{
    mat4 model;                         /*  0  local -> world */
    uint cascade;                       /* 64  which cascadeViewProjection to draw with */
    uint padding0;
    uint padding1;
    uint padding2;
};

#ifdef __cplusplus
    static_assert(sizeof(ShadowDrawData) == 80, "ShadowDrawData layout drifted.");
#endif
```

**Work it out:** Chapter 15's leaf is a rectangle with a picture on it. What would its
shadow look like with this pipeline?

<details>
<summary>Check your answer</summary>

A rectangle. Without a fragment shader nobody looks at the picture.

</details>

So there is a second pipeline for materials with holes. Its fragment shader does nothing but
throw pixels away, with the same test as the mesh's shader, so that shadow and leaf have the
same shape:

```glsl
// Shaders/Shadows/ShadowCutout.frag.glsl - Chapter 17. Cutout materials cast cutout shadows: the same
// test as Mesh.frag.glsl's, against the same set 1. No color output; depth comes from the rasterizer.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "MaterialSet.glsl"

layout(location = 0) in vec2 uv;

void main()
{
    if (materialOpacity(uv) < material.opacityThreshold) { discard; }
}
```

### Set 0 gets binding 3

The vertex shader reads `ShadowData` at binding 3 of set 0. (Binding 2 stays free for
Chapter 19. A gap is allowed.) It changes in every frame, so there is a buffer for each
frame, as for the camera. You have done this twice. The buffers belong to the shadow maps,
and those to `SceneRenderer`: it includes `ShadowMaps.h` and gets a private member,
`ShadowMaps m_shadows;`.

**Write it:** at the end of `Initialize` create the buffers, `m_dataBuffers`, stay mapped,
and fill them with zeros. With `flags` at 0 no shader will look for a shadow. In
`CreateFrameResources` add the binding for the vertex and the fragment stage, a place in the
pool, and in the loop over the frames the write.

<details>
<summary>Buffers and binding 3</summary>

```cpp
    // One ShadowData per frame in flight, like FrameData. Zeroed: flags 0 means "no shadows".
    for (AllocatedBuffer& buffer : m_dataBuffers)
    {
        buffer = createBuffer(m_context, sizeof(shared::ShadowData), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
        if (buffer.buffer == VK_NULL_HANDLE || buffer.allocation == VK_NULL_HANDLE ||
            buffer.mapped == nullptr || buffer.size < sizeof(shared::ShadowData))
        {
            return InitializationResult::failure("Creating a ShadowData buffer failed.");
        }
        std::memset(buffer.mapped, 0, sizeof(shared::ShadowData));
        if (vmaFlushAllocation(m_context.allocator, buffer.allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
        {
            return InitializationResult::failure("Flushing the initial shadow data failed.");
        }
    }
    return InitializationResult::success();
}
```

```cpp
VkDescriptorBufferInfo ShadowMaps::DataBufferInfo(uint32_t frameIndex) const
{
    return { m_dataBuffers[frameIndex].buffer, 0, sizeof(shared::ShadowData) };
}
```

In `CreateFrameResources`:

```cpp
{ .binding         = 3,
  .descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
  .descriptorCount = 1,
  .stageFlags      = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT },
```

```cpp
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, FRAMES_IN_FLIGHT },   // ShadowData (Chapter 17)
```

```cpp
        // In the per-frame loop after binding 1's write. Section 6 adds the map to it.
        const VkDescriptorBufferInfo shadowDataInfo = m_shadows.DataBufferInfo(i);
        const VkWriteDescriptorSet shadowWrite{
            .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet          = m_frameSets[i],
            .dstBinding      = 3,
            .descriptorCount = 1,
            .descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .pBufferInfo     = &shadowDataInfo,
        };
        vkUpdateDescriptorSets(m_context.device, 1, &shadowWrite, 0, nullptr);
```

</details>

### The two pipelines

Four decisions:

- **Only what is read.** The shader reads position and texture coordinate, locations 0 and
  2. The validation layer warns about attributes that nobody reads.
- **No culling.** Many programs cull the *front* sides here, because then a lit surface
  cannot shade itself. But a ground plane, a leaf and a sign have only one side.
- **The same push constants in both layouts**, and the same set 0. Then a set 0 that was
  bound for one stays bound for the other. Vulkan calls such layouts *compatible*.
- **One sample**, whatever Chapter 18 does to the scene. This image has nothing to do with
  the screen.

```cpp
InitializationResult ShadowMaps::CreatePipelines(VkPipelineCache cache, VkDescriptorSetLayout frameSetLayout,
                                                 VkDescriptorSetLayout materialSetLayout)
{
    // Section 4. Both layouts start with the scene's set 0 and the same push range, so set 0 bound with
    // one stays valid for a pipeline built with the other.
    const VkPushConstantRange pushRange{
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
        .offset     = 0,
        .size       = sizeof(shared::ShadowDrawData),
    };
    const VkDescriptorSetLayout cutoutSets[] = { frameSetLayout, materialSetLayout };
    const VkPipelineLayoutCreateInfo opaqueLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &frameSetLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    const VkPipelineLayoutCreateInfo cutoutLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 2,
        .pSetLayouts            = cutoutSets,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    VkPipelineLayout opaqueLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.device, &opaqueLayoutInfo, nullptr, &opaqueLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the shadow pass.");
    }
    m_opaqueLayout = opaqueLayout;
    VkPipelineLayout cutoutLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.device, &cutoutLayoutInfo, nullptr, &cutoutLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the shadow pass.");
    }
    m_cutoutLayout = cutoutLayout;

    // Depth only: no color attachments, no fragment shader for opaque casters, one sample whatever the
    // scene uses. Culling is off (section 4). Section 9 adds two states to the list.
    const VkDynamicState biasStates[] = { VK_DYNAMIC_STATE_FRONT_FACE, VK_DYNAMIC_STATE_CULL_MODE };

    // The shadow vertex shader reads only position (location 0) and uv (location 2) of scene::Vertex.
    // Describing the other two would work, with a warning per pipeline that nothing consumes them.
    const std::array<VkVertexInputAttributeDescription, 2> attributes = {
        meshVertexAttributes()[0], meshVertexAttributes()[2],
    };
    GraphicsPipelineDesc desc{
        .vertexShader     = "Shadows/ShadowDepth.vert.spv",
        .vertexBindings   = meshVertexBindings(),
        .vertexAttributes = attributes,
        .depthFormat      = SHADOW_FORMAT,
        .depthTest        = true,
        .depthWrite       = true,
        .depthCompare     = VK_COMPARE_OP_LESS,
        .cullMode         = VK_CULL_MODE_NONE,
        .dynamicStates    = biasStates,
        .layout           = m_opaqueLayout,
    };
    m_opaquePipeline = createGraphicsPipeline(m_context.device, cache, desc);

    desc.fragmentShader = "Shadows/ShadowCutout.frag.spv";
    desc.layout         = m_cutoutLayout;
    m_cutoutPipeline    = createGraphicsPipeline(m_context.device, cache, desc);

    if (m_opaquePipeline == VK_NULL_HANDLE || m_cutoutPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the shadow caster pipelines failed.");
    }
    return InitializationResult::success();
}

void ShadowMaps::DestroyPipelines()
{
    vkDestroyPipeline(m_context.device, m_cutoutPipeline, nullptr);
    vkDestroyPipeline(m_context.device, m_opaquePipeline, nullptr);
    vkDestroyPipelineLayout(m_context.device, m_cutoutLayout, nullptr);
    vkDestroyPipelineLayout(m_context.device, m_opaqueLayout, nullptr);
    m_cutoutPipeline = m_opaquePipeline = VK_NULL_HANDLE;
    m_cutoutLayout   = m_opaqueLayout   = VK_NULL_HANDLE;
}
```

`SceneRenderer` calls all of it. The order matters: the image and the buffers must be there
before set 0 is written, and the pipelines need the layouts of set 0 and set 1. **Write the
four calls** to `m_shadows`.

<details>
<summary>The four calls</summary>

```cpp
    // SceneRenderer::Initialize (Chapter 17): after the members are stored, before CreateFrameResources.
    if (auto result = m_shadows.Initialize(m_context); !result) { return result; }
```

```cpp
    // SceneRenderer::CreatePipelines (Chapter 17): its last line, in place of `return InitializationResult::success();`.
    return m_shadows.CreatePipelines(m_pipelineCache, m_frameSetLayout, m_materialSetLayout);
```

```cpp
    // SceneRenderer::DestroyPipelines (Chapter 17): its last line.
    m_shadows.DestroyPipelines();
```

```cpp
    // SceneRenderer::Shutdown (Chapter 17): its last line, after DestroyFrameResources.
    m_shadows.Shutdown();
```

`SceneRenderer.h` includes `"PillowFort/VulkanGraphics/ShadowMaps.h"` and has
`ShadowMaps m_shadows;   // Chapter 17`. `ShadowMaps.cpp` includes, besides those of section
2, `Log.h`, `GpuMesh.h`, `GraphicsPipeline.h`, `VulkanBarriers.h` and `<cstring>`.

</details>

### Checkpoint 2: nothing to see

Run `GenerateProjects.bat`, build and run. Every picture is as it was. Choose another demo
and come back, then close the program. **Validation must be silent** all the way: the image,
five views, two buffers and two pipelines are made, never used, and given back.

---

## 5. Recording the shadow pass, and its two barriers

The map is written by one pass and read by another, in every frame. So it needs two
barriers, one in each direction. **Work it out** with Chapter 4's three questions, before
you open the table. (The first picture of this chapter names both. Here it is about their
stages, accesses and layouts.)

1. Before the pass. What used this image last, and what will write it now? Does its old
   content matter?
2. After the pass. Who wrote it, and who reads it?

<details>
<summary>Check your answers</summary>

| Barrier | What came before | What comes after | Layout |
| --- | --- | --- | --- |
| Before the pass | `FRAGMENT_SHADER`, `NONE`: the last frame's picture has *read* it, and a read leaves nothing to make visible | `EARLY_FRAGMENT_TESTS \| LATE_FRAGMENT_TESTS`, depth attachment read and write | `UNDEFINED` (every layer is cleared) to `DEPTH_ATTACHMENT_OPTIMAL` |
| After the pass | `EARLY_FRAGMENT_TESTS \| LATE_FRAGMENT_TESTS`, depth attachment write | `FRAGMENT_SHADER`, `SHADER_SAMPLED_READ` | `DEPTH_ATTACHMENT_OPTIMAL` to `SHADER_READ_ONLY_OPTIMAL` |

The first one reaches back into the *last* frame. That is why one image is enough for both
frames in flight.

</details>

<a id="ch17-shadow-pass"></a>

### Attempt CH17-shadow-pass: a picture from the sun

Write `ShadowMaps::Record`. It returns a result, because writing a buffer can fail.

- **On the CPU:** if shadows are on and there is a sun, fit the box. Copy what the shader
  needs from the settings, `normalOffset` and `filterRadius` (no more than 3), set
  `SHADOW_FLAG_ENABLED` or 0, write `m_data` into this frame's buffer, and flush.
- Without a sun that is all. No barrier, no pass. The image stays in the layout for reading.
- **On the graphics card:** the first barrier, for the depth aspect. Then for each map in
  use a rendering scope over *its* layer: no color, depth cleared to 1 and stored, viewport
  and scissor as large as the map. Set 0 is bound with the layout of the solid pipeline.
- In each scope call `drawCasters` and, if there is one, `extraCasters`, with the number of
  the map. (Chapter 27 uses the second for its grass.)
- Then the second barrier.

**Acceptance:** Checkpoint 3.

**Transfer:** why does each map get a rendering scope of its own, when one barrier is enough
for all of them?

<details>
<summary>Hint 1: what "cleared to 1" means</summary>

1 is the far end of the box. Where nothing is drawn, nothing stands in the light.

</details>

<details>
<summary>Hint 2: the size of the area</summary>

`m_resolution` in both directions. The window has nothing to do with it.

</details>

<details>
<summary>Hint 3: checks first</summary>

Is `frameIndex` in range, and is the buffer mapped? Check before you write, as
`WriteFrameData` and `WriteLights` do.

</details>

<details>
<summary>Worked solution: <code>ShadowMaps::Record</code></summary>

```cpp
InitializationResult ShadowMaps::Record(VkCommandBuffer commandBuffer, uint32_t frameIndex, VkDescriptorSet frameSet,
                        const scene::Camera& camera, const glm::mat4& view, float aspect,
                        std::optional<glm::vec3> sunDirection, const ShadowSettings& settings,
                        const ShadowCasterCallback& drawCasters, const ShadowCasterCallback& extraCasters)
{
    if (frameIndex >= m_dataBuffers.size())
    {
        return InitializationResult::failure("Shadow frame slot is out of range.");
    }
    const AllocatedBuffer& buffer = m_dataBuffers[frameIndex];
    if (buffer.buffer == VK_NULL_HANDLE || buffer.allocation == VK_NULL_HANDLE ||
        buffer.mapped == nullptr || buffer.size < sizeof(m_data))
    {
        return InitializationResult::failure("Shadow frame buffer is not mapped or is too small.");
    }
    // ---- CPU: this frame's ShadowData. The fence for frameIndex has been waited on. ----
    const bool active = settings.enabled && sunDirection.has_value();
    if (active)
    {
        FitCascades(camera, view, aspect, glm::normalize(*sunDirection), settings);
    }
    m_data.normalOffset  = settings.normalOffset;
    m_data.filterRadius  = std::clamp(settings.filterRadius, 0, 3);
    m_data.flags         = active ? SHADOW_FLAG_ENABLED : 0u;   // section 13 adds the debug view's flag
    std::memcpy(m_dataBuffers[frameIndex].mapped, &m_data, sizeof(m_data));
    if (vmaFlushAllocation(m_context.allocator, buffer.allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        return InitializationResult::failure("Flushing the shadow frame data failed.");
    }

    // No sun: the map stays in SHADER_READ_ONLY_OPTIMAL from the last frame, and flags tell the shader not
    // to read it.
    if (!active) { return InitializationResult::success(); }

    // ---- GPU. Section 5's first barrier: last frame's scene pass sampled every layer in its fragment
    // shader. Overwriting needs only an execution dependency on that read; UNDEFINED discards. ----
    transitionImage(commandBuffer, m_image,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);

    const float      size = static_cast<float>(m_resolution);
    const VkViewport viewport{ 0.0f, 0.0f, size, size, 0.0f, 1.0f };
    const VkRect2D   scissor{ { 0, 0 }, { m_resolution, m_resolution } };

    for (uint32_t cascade = 0; cascade < m_data.cascadeCount; ++cascade)
    {
        const VkRenderingAttachmentInfo depthAttachment{
            .sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView   = m_layerViews[cascade],
            .imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
            .resolveMode = VK_RESOLVE_MODE_NONE,
            .loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp     = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue  = { .depthStencil = { 1.0f, 0 } },
        };
        const VkRenderingInfo renderingInfo{
            .sType                = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea           = scissor,
            .layerCount           = 1,
            .colorAttachmentCount = 0,                       // depth only
            .pDepthAttachment     = &depthAttachment,
        };
        vkCmdBeginRendering(commandBuffer, &renderingInfo);

        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_opaqueLayout,
                                0, 1, &frameSet, 0, nullptr);

        drawCasters(commandBuffer, cascade);
        if (extraCasters) { extraCasters(commandBuffer, cascade); }

        vkCmdEndRendering(commandBuffer);
    }

    // Section 5's second barrier: every layer's depth writes, visible to the scene pass's fragment shader.
    transitionImage(commandBuffer, m_image,
                    VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);
    return InitializationResult::success();
}
```

**The transfer.** You draw into an attachment, and here the attachment is one layer. A
barrier is about the whole image, and `transitionImage` always names all of its layers.

</details>

Every map draws *every* thing. With four of them that is a lot, and most things are far
outside of the first one. [Step 2 of Renderer convergence](RendererConvergence.md#convergence-visibility-depth), after Chapter 39, leaves out
what a map does not see.

---

## 6. Sampling it: set 0 bindings 3 and 4, and a comparison sampler

Set 0 has two bindings for shadows:

| Binding | What it is | Who reads it |
| --- | --- | --- |
| 3 | `ShadowData`, one buffer for each frame | the shadow pass's vertex shader, and every fragment shader (it is there since section 4) |
| 4 | the map, all its layers, with a sampler that **compares** | fragment shaders |

**Work it out:** a normal sampler blends four texels. Suppose it blended four *depths*, two
of a pole at 10 m and two of the ground at 20 m. What would you compare with, and what is
there?

<details>
<summary>Check your answer</summary>

With 15 m, where there is nothing at all. Blending depths makes no sense. What does make
sense is to compare four times, and to blend the four *answers*.

</details>

A **comparison sampler** does just that. The shader gives it a depth along with the
coordinates, and gets back how much of the four texels says yes: 0, 1, or something between.
(If the device cannot filter this format, it asks one texel, and says 0 or 1.) Its settings:

- `compareOp` is `LESS_OR_EQUAL`: yes, if your depth is not farther than the map's. Yes means light.
- Outside of the map every texel is 1.0, the far end. So what the map does not cover is in
  the light.

It goes into `Initialize`, after the views:

```cpp
    // Section 6. A comparison sampler: texture() returns how much of the footprint passes
    // "reference <= stored", not the stored depth. Outside the map counts as lit.
    const VkFilter filter = m_linearFiltering ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    const VkSamplerCreateInfo samplerInfo{
        .sType         = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter     = filter,
        .minFilter     = filter,
        .mipmapMode    = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU  = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
        .addressModeV  = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
        .addressModeW  = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
        .compareEnable = VK_TRUE,
        .compareOp     = VK_COMPARE_OP_LESS_OR_EQUAL,
        .maxLod        = 0.0f,
        .borderColor   = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE,   // depth 1.0: nothing in front, lit
    };
    VkSampler sampler = VK_NULL_HANDLE;
    if (vkCreateSampler(m_context.device, &samplerInfo, nullptr, &sampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateSampler failed for the shadow map.");
    }
    m_sampler = sampler;
```

And `Initialize` no longer ends with `success()`. It puts the image into the layout for
reading, once, so that a frame without a sun has a valid image as well. In `Shutdown` you
have the sampler already.

```cpp
    // Give the map the layout the scene pass samples it in, once, so that it is valid to bind even in a
    // frame that records no shadow pass. Its contents are undefined, and flags 0 means no shader reads them.
    return immediateSubmit(m_context, [&](VkCommandBuffer commandBuffer) {
        transitionImage(commandBuffer, m_image,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                        VK_IMAGE_ASPECT_DEPTH_BIT);
    });
}
```

```cpp
VkDescriptorImageInfo ShadowMaps::MapImageInfo() const
{
    return { m_sampler, m_arrayView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
}
```

**Add binding 4** as you added 3: in the layout, for the fragment stage; in the pool, one
`COMBINED_IMAGE_SAMPLER` for each frame; and in the loop, where the one write becomes two:

```cpp
{ .binding         = 4,
  .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
  .descriptorCount = 1,
  .stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT },
```

```cpp
// CreateFrameResources, in the per-frame loop after binding 1's write (Chapter 17).
const VkDescriptorBufferInfo shadowDataInfo = m_shadows.DataBufferInfo(i);
const VkDescriptorImageInfo  shadowMapInfo  = m_shadows.MapImageInfo();
const VkWriteDescriptorSet shadowWrites[] = {
    { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
      .dstSet          = m_frameSets[i],
      .dstBinding      = 3,
      .descriptorCount = 1,
      .descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
      .pBufferInfo     = &shadowDataInfo },
    { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
      .dstSet          = m_frameSets[i],
      .dstBinding      = 4,
      .descriptorCount = 1,
      .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
      .pImageInfo      = &shadowMapInfo },
};
vkUpdateDescriptorSets(m_context.device, 2, shadowWrites, 0, nullptr);
```

Build and run once here. Every picture is as it was, and validation is silent: the sampler and
binding 4 are there, and no shader reads them yet.

### Looking a point up

<a id="ch17-shadow-lookup"></a>

### Attempt CH17-shadow-lookup: can the sun see me?

Write `Shaders/Include/Shadows.glsl`: the two bindings (`sampler2DArrayShadow` is the type
of the map), and two functions.

```glsl
// How lit one point is by one map: 1 lit, 0 in shadow, in between at an edge.
float sampleCascade(vec3 worldPosition, vec3 worldNormal, int cascade);

// How much of the sun reaches this point. viewDepth is its distance in front of your camera.
float sunShadow(vec3 worldPosition, vec3 worldNormal, float viewDepth);
```

- `sampleCascade` goes the same way as the shadow pass: the same matrix, for the same point.
  Without perspective w is 1, so you have **normalized device coordinates** at once: x and y
  from −1 to 1 across the image, and the depth from 0 to 1.
- From −1 … 1 to texture coordinates 0 … 1. **Do you have to turn y round?** Think about
  which row of the image the shadow pass drew y = −1 into, and which row v = 0 is.
- `texture(shadowMap, vec4(u, v, layer, depth))` asks the question.
- `sunShadow` is what everyone calls. If shadows are off, or the point is farther away than
  `maxDistance`, it returns 1 and does not look. Otherwise it asks map 0.
- `worldNormal` is not used yet. Section 9 needs it.

**Acceptance:** Checkpoint 3.

**Transfer:** a point just beyond `maxDistance` stands behind a house. What does it get from
the sun, and what from the ambient light?

<details>
<summary>Hint 1: rows</summary>

−1 is the first row for the rasterizer, and 0 is the first row for a sampler.

</details>

<details>
<summary>Hint 2: what to compare with</summary>

The z that the shadow pass would have written here. It is in the same `vec4` as x and y.

</details>

<details>
<summary>Hint 3: the order</summary>

First the two cases that return 1. A shader should not read a map that nobody has drawn.

</details>

<details>
<summary>Worked solution: the first <code>Shadows.glsl</code></summary>

```glsl
// Shaders/Include/Shadows.glsl - Chapter 17. The sun's shadows, for any fragment shader that
// draws into the scene. Included, never compiled on its own. Declares set 0 bindings 3 and 4.
#ifndef PF_SHADOWS_GLSL
#define PF_SHADOWS_GLSL

#include "SharedShaderTypes.h"

layout(std140, set = 0, binding = 3) uniform ShadowBlock { ShadowData shadowData; };
layout(set = 0, binding = 4) uniform sampler2DArrayShadow shadowMap;

// How lit one point is by one cascade: 1.0 lit, 0.0 in shadow, in between at a filtered edge.
float sampleCascade(vec3 worldPosition, vec3 worldNormal, int cascade)
{
    // Orthographic: w is 1, so clip space is already normalized device coordinates.
    vec4  lightClip = shadowData.cascadeViewProjection[cascade] * vec4(worldPosition, 1.0);   // section 9 offsets it
    vec2  uv        = lightClip.xy * 0.5 + 0.5;    // NDC -1..1 to texture 0..1, no flip (section 6)
    float depth     = lightClip.z;                 // what the shadow pass would have written here
    return texture(shadowMap, vec4(uv, float(cascade), depth));   // section 10 filters it
}

// 1.0 where the sun reaches this point, 0.0 where something blocks it. Multiply the SUN's
// direct light by it and nothing else - not other lights, not ambient.
//   worldNormal: unit length, facing the side being shaded (already flipped for back faces)
//   viewDepth:   distance in front of the camera, -(frame.view * vec4(worldPosition, 1.0)).z
float sunShadow(vec3 worldPosition, vec3 worldNormal, float viewDepth)
{
    if ((shadowData.flags & SHADOW_FLAG_ENABLED) == 0u || viewDepth >= shadowData.maxDistance)
    {
        return 1.0;
    }
    return sampleCascade(worldPosition, worldNormal, 0);   // Part 1: one cascade; section 13 chooses
}

#endif
```

No, y stays as it is. Drawing and reading use the same picture, whichever way up it is.

**The transfer.** All of the sun, as if the house were not there, and the ambient light as
everywhere.

</details>

---

## 7. How shadows reach the shading

### Which light the shadow takes away

**Work it out:** the shader adds up the sun, the lamps and the ambient light. Only the sun's
part is multiplied by `sunShadow`. Why not the other two? What would a picture look like in
which all of it is multiplied?

<details>
<summary>Check your answer</summary>

The map knows nothing about the lamps. And the ambient light comes from the
whole sky, which a tower does not hide. If you darken that as well, shadows are pitch black.
It is the most common mistake here.

</details>

In `Mesh.frag.glsl`, after `Lights.glsl`:

```glsl
#include "Shadows.glsl"
```

before the loop:

```glsl
    // Mesh.frag.glsl, main(), before Chapter 16's light loop (Chapter 17): the view depth that picks a
    // cascade, and the geometric normal the lookup is offset along.
    float viewDepth       = -(frame.view * vec4(worldPosition, 1.0)).z;
    vec3  geometricNormal = normalize(worldNormal) * (gl_FrontFacing ? 1.0 : -1.0);
```

and in it, right after `lightIrradiance`:

```glsl
        if (int(i) == lightHeader.sunIndex)
        {
            irradiance *= sunShadow(worldPosition, geometricNormal, viewDepth);   // Chapter 17
        }
```

(`geometricNormal` is the normal of the mesh, without Chapter 15's bumps. Section 9 says why.)

### `RecordShadows`

`ShadowMaps` needs someone who draws. `SceneRenderer` has the meshes, so it gets the
function, and hands over a lambda:

```cpp
    // In Record, after WriteFrameData and WriteLights, before beginScenePass. `casters` should NOT be
    // culled against the camera: something outside the view can still shade what is inside it.
    [[nodiscard]] InitializationResult RecordShadows(VkCommandBuffer commandBuffer, uint32_t frameIndex,
                       const scene::Camera& camera, const glm::mat4& view, float aspect,
                       std::optional<glm::vec3> sunDirection,       // direction the light travels; nullopt = no sun
                       std::span<const scene::DrawItem> casters,
                       const ShadowSettings& settings,
                       const ShadowCasterCallback& extraCasters = {});
    const ShadowMaps& Shadows() const { return m_shadows; }
```

**Write it.** The lambda is `RecordDraws` with much left out: the caster pipeline that fits
the material, set 1 only for materials with holes, the mesh's buffers, the matrix and the
number of the map as push constants, and the draw. Front face and cull mode are dynamic, so
they have to be set for each draw, too, although nothing is culled.

<details>
<summary><code>SceneRenderer::RecordShadows</code></summary>

```cpp
// SceneRenderer.cpp, inside namespace pf::vulkan_graphics (Chapter 17).
InitializationResult SceneRenderer::RecordShadows(VkCommandBuffer commandBuffer, uint32_t frameIndex,
                                  const scene::Camera& camera, const glm::mat4& view, float aspect,
                                  std::optional<glm::vec3> sunDirection,
                                  std::span<const scene::DrawItem> casters,
                                  const ShadowSettings& settings,
                                  const ShadowCasterCallback& extraCasters)
{
    // Validate before evaluating m_frameSets[frameIndex] below: ShadowMaps'
    // own check cannot protect an argument that was already indexed here.
    if (frameIndex >= m_frameSets.size())
    {
        return InitializationResult::failure("Recording shadows with an invalid frame slot.");
    }
    // Called once per cascade, inside its rendering scope, with set 0 already bound.
    const ShadowCasterCallback drawCasters = [&](VkCommandBuffer cb, uint32_t cascade) {
        VkPipeline     boundPipeline = VK_NULL_HANDLE;
        const GpuMesh* boundMesh     = nullptr;
        for (const scene::DrawItem& item : casters)
        {
            const GpuMaterial&     material = m_gpuMaterials[item.material];
            const VkPipeline       pipeline = m_shadows.CasterPipeline(material.cutout);
            const VkPipelineLayout layout   = m_shadows.CasterLayout(material.cutout);
            if (pipeline != boundPipeline)
            {
                vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
                boundPipeline = pipeline;
            }
            const bool mirrored = glm::determinant(glm::mat3(item.world)) < 0.0f;
            vkCmdSetFrontFace(cb, mirrored != m_frontFaceFlipped ? VK_FRONT_FACE_CLOCKWISE
                                                                : VK_FRONT_FACE_COUNTER_CLOCKWISE);
            vkCmdSetCullMode(cb, VK_CULL_MODE_NONE);
            if (material.cutout)   // its fragment shader reads the material: set 1
            {
                vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout,
                                        1, 1, &material.set, 0, nullptr);
            }
            const GpuMesh& mesh = m_meshes[item.mesh];
            if (&mesh != boundMesh)
            {
                const VkDeviceSize offset = 0;
                vkCmdBindVertexBuffers(cb, 0, 1, &mesh.vertexBuffer.buffer, &offset);
                vkCmdBindIndexBuffer(cb, mesh.indexBuffer.buffer, 0, VK_INDEX_TYPE_UINT32);
                boundMesh = &mesh;
            }

            const shared::ShadowDrawData push{
                .model    = item.world,
                .cascade  = cascade,
                .padding0 = 0,
                .padding1 = 0,
                .padding2 = 0,
            };
            vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), &push);
            const scene::Submesh& submesh = mesh.submeshes[item.submesh];
            vkCmdDrawIndexed(cb, submesh.indexCount, 1, submesh.firstIndex, 0, 0);
        }
    };
    return m_shadows.Record(commandBuffer, frameIndex, m_frameSets[frameIndex], camera, view, aspect,
                     sunDirection, settings, drawCasters, extraCasters);
}
```

</details>

### The demo's part

The viewer keeps the settings, and a second list, of everything visible, culled by nobody
(checkpoint 1):

```cpp
// Demos/UsdViewer/UsdViewerDemo.h, private members (Chapter 17).
vulkan_graphics::ShadowSettings m_shadowSettings;
std::vector<scene::DrawItem>    m_shadowCasters;   // every visible submesh, not culled to the view
```

In `Record`, after `WriteLights`, because only then the direction of the sun is known, and
before `beginScenePass`:

```cpp
// UsdViewerDemo::Record (Chapter 17): after WriteLights, before beginScenePass.
m_scene.CollectDraws(m_shadowCasters, nullptr);
if (auto result = m_sceneRenderer.RecordShadows(commandBuffer, frame.frameIndex, camera, frameData.view, aspect,
                                               m_sceneRenderer.SunDirection(frame.frameIndex), m_shadowCasters,
                                               m_shadowSettings); !result) { return result; }
```

---

## 8. The test scene

`Assets/Scenes/ShadowTest.usda` is outdoors, 400 m wide:

| Object | What it tests |
| --- | --- |
| 84 pillars, from 30 m to 173 m in front of the camera | shadows near and far |
| `Ball` | a round surface, which slants to the sun in every way (section 9) |
| Poles of 3 cm and wires of 2 cm | things thinner than a texel |
| `LeafRoof`, leaves lying flat at 3.5 m | shadows with holes |
| `LeafFence`, the same leaves standing up | Chapter 18 |
| `Sun` | shines from behind you, on the right, 35° high: long shadows to the left and away from you |

### Checkpoint 3: shadows

Run `GenerateProjects.bat`, build, and open it.

- Every pillar has a shadow, and it points away from the sun. (Those in the last rows have
  none: `maxDistance` ends the shadows at 120 m.)
- `LeafRoof` throws spots on the ground and not a rectangle.
- In the shadow it is dark but not black.
- The other two demos have no shadows. They never call `RecordShadows`.
- **And everything that is lit is covered with stripes.** So this is what section 1 warned of.

If there is no shadow at all: is there a sun in the file, does the viewer call
`RecordShadows`, and does the box have the scene in it (checkpoint 1)? If *everything* is in
the shadow: is the map cleared to 1, and is the comparison the right way round?

---

## 9. Shadow acne, peter-panning, and bias

The stripes are called **shadow acne**. Each texel knows the depth in its middle. On a
surface that slants to the sun, the points on one side of the texel are nearer to the sun
than that, and those on the other side are farther. The farther ones take themselves for
hidden. That happens in every texel, and gives a pattern.

![A surface tilted away from the sun, drawn with the sunlight running straight down the page and one column per shadow-map texel, and the one flat depth the map stores per texel, the surface's depth at the texel's centre. In every texel the surface's far half tests behind the stored value and shadows itself.](images/shadow-acne-from-flat-steps.svg)

There are two remedies. Together they do it with less than each would need alone.

### At the caster: push the depth away

When the map is drawn, write each depth a little farther from the sun than it is. How much?
The more a surface slants, the more its depth changes within a texel. The rasterizer can
compute that:

```text
 bias = depthBiasConstantFactor × r  +  depthBiasSlopeFactor × m
```

*r* is the smallest step of the format, or a little more. *m* is how much the depth changes
from one texel to the next, on this triangle.

**Work it out:** a floor lies at 45° to the sun, and a texel is 11 cm wide. How much does
the depth change from texel to texel? How far does a slope factor of 2 push it? And for a
floor that faces the sun?

<details>
<summary>Check your answers</summary>

By 11 cm, and so it is pushed by 22 cm. For a floor that faces the sun *m* is 0, and only
the constant part is left. That is enough there, because all that can be wrong is the
rounding to 16 bits.

</details>

(This is the other reason for `D16_UNORM`: its steps are all equal. With floating-point
depth *r* would depend on the depth itself, and a setting that is right at the sun's end of
the box would be wrong at the other.)

Both factors can be set while recording. The pipelines have to allow it. In
`CreatePipelines` the list of dynamic states becomes

```cpp
    const VkDynamicState biasStates[] = { VK_DYNAMIC_STATE_DEPTH_BIAS_ENABLE, VK_DYNAMIC_STATE_DEPTH_BIAS,
                                          VK_DYNAMIC_STATE_FRONT_FACE, VK_DYNAMIC_STATE_CULL_MODE };
```

and in `Record`, after the scissor:

```cpp
        vkCmdSetDepthBiasEnable(commandBuffer, VK_TRUE);
        vkCmdSetDepthBias(commandBuffer, settings.biasConstant, 0.0f, settings.biasSlope);   // clamp 0: no feature needed
```

### At the receiver: ask from a little higher up

The second remedy moves the *question*. Do not look up the point itself but one slightly
above the surface, along its normal. (The mesh's own one. With Chapter 15's bumps each pixel
would ask somewhere else, and the shadow would get a pattern of its own.) How far? About one
texel, and only where the surface slants. If the sun is straight above it, not at all. The
sine of the angle between normal and sunlight does that.

**Write it** in `sampleCascade`, in place of the line with `lightClip`: the offset is
`normalOffset` texels of *this* map (`cascadeTexelSize`), times that sine.

<details>
<summary>The offset</summary>

```glsl
    // Normal offset (section 9): look the point up from slightly off its surface, by a fixed
    // number of this cascade's texels, most at grazing light, none facing it.
    float cosine         = clamp(dot(worldNormal, -shadowData.sunDirection.xyz), 0.0, 1.0);
    float sine           = sqrt(1.0 - cosine * cosine);
    float offset         = shadowData.normalOffset * shadowData.cascadeTexelSize[cascade] * sine;
    vec3  offsetPosition = worldPosition + worldNormal * offset;

    // Orthographic: w is 1, so clip space is already normalized device coordinates.
    vec4  lightClip = shadowData.cascadeViewProjection[cascade] * vec4(offsetPosition, 1.0);
```

There is no need for an angle. The dot product is its cosine, and the sine is √(1 − cos²).

</details>

### The panel

Now there is something to turn. `drawShadowPanel` is the last function of `ShadowMaps.cpp`.
**Write it:** a checkbox, and a row for each of the other settings. The window stands to the
right of "Frame" (`uiPosition`), and is folded up at first. The viewer calls it in `Update`,
with the other panels.

<details>
<summary><code>drawShadowPanel</code></summary>

```cpp
bool drawShadowPanel(ShadowSettings& settings)
{
    bool changed = false;
    ImGui::SetNextWindowPos(pf::debug_panels::uiPosition(360.0f, 175.0f), ImGuiCond_FirstUseEver);   // right of Frame, below where Chapter 18's MSAA window will sit
    ImGui::SetNextWindowCollapsed(true, ImGuiCond_FirstUseEver);              // a title bar until you open it
    if (ImGui::Begin("Shadows", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        changed |= ImGui::Checkbox("Enabled", &settings.enabled);
        changed |= pf::debug_panels::sliderFloat("Distance (m)", &settings.maxDistance, 10.0f, 500.0f);
        changed |= pf::debug_panels::sliderFloat("Caster reach (m)", &settings.casterReach, 0.0f, 500.0f);
        changed |= pf::debug_panels::sliderFloat("Bias constant", &settings.biasConstant, 0.0f, 16.0f);
        changed |= pf::debug_panels::sliderFloat("Bias slope", &settings.biasSlope, 0.0f, 8.0f);
        changed |= pf::debug_panels::sliderFloat("Normal offset", &settings.normalOffset, 0.0f, 4.0f);
        changed |= ImGui::SliderInt("Filter radius", &settings.filterRadius, 0, 3, "%d", ImGuiSliderFlags_AlwaysClamp);
    }
    ImGui::End();
    return changed;
}
```

```cpp
// UsdViewerDemo::Update (Chapter 17), beside the scene panels.
vulkan_graphics::drawShadowPanel(m_shadowSettings);
```

`ShadowMaps.cpp` includes `"PillowFort/DebugPanels/DemoPanel.h"` and `<imgui.h>`.

</details>

### Checkpoint 4: no stripes, and too much of a good thing

Build, and open `ShadowTest.usda`. The stripes are gone.

- Open "Shadows" and set **Bias constant**, **Bias slope** and **Normal offset** to 0. They
  are back. Then bring back each of the three alone. (The defaults are 2, 2 and 1.) Which
  one helps?
- Now the other way. The pillars are 2 m thick. Make one of them a thin wall: give it a
  scale of 0.05 along Z, so 5 cm, and look at its foot. Then set **Bias constant** to its
  end and **Normal offset** to 4. **What do you see, and why?**

<details>
<summary>Check your answer</summary>

The constant alone does next to nothing here, because everything slants to this sun. The
slope alone, or the offset alone, is enough for this scene.

At the foot of the wall is a gap of light, a hand wide, between it and its shadow. With the
large values it gets wider. Everything was pushed so far that the ground close to the wall
no longer finds it. The wall seems to float. This is called **peter-panning**, after the boy
who lost his shadow.

A thick pillar hides this: the side of it that the sun sees is 2 m nearer to the sun. So
take as little as you can. The defaults are small, because both remedies grow only where
they are needed.

</details>

![The shadow test scene from its start camera at the default bias settings. The grey ground and the white ball show no stripes, and the ball's terminator is clean. Each box's shadow begins at its foot and falls to its left. The pole fence's thin wires leave faint lines on the ground, and the flat leaf roof, seen almost edge-on as dark lines at the top right, casts a grid of oval leaf shadows on the ground in front of the fence.](images/17-shadow-default.png)

(The picture is from the end of the chapter, with sharper shadows.)

---

## 10. Hard edges, and filtering them

The edge of a shadow has steps, as large as a texel. In nature it is a little soft, because
the sun is a disc.

You cannot blur the map: blending depths makes no sense (section 6). But you can ask several
times, for the texels all around, and take the mean of the answers. At an edge some say yes
and some say no. This is called **percentage-closer filtering**, PCF.

**Write it** in `sampleCascade`, in place of the `return`: a square of lookups,
`filterRadius` texels to each side. `textureSize(shadowMap, 0)` tells how large the map is.

**Work it out** first: how many lookups is that, for a radius of 1, and of 3? And that for
every pixel.

<details>
<summary>The filter</summary>

9, and 49. That is why `Record` allows no more than 3.

```glsl
    // Percentage-closer filtering (section 10): the same comparison at a square of neighbouring
    // texels, averaged. LINEAR taps blend comparisons; NEAREST taps compare one texel.
    vec2  texel = 1.0 / vec2(textureSize(shadowMap, 0).xy);
    int   r     = shadowData.filterRadius;
    float lit   = 0.0;
    for (int y = -r; y <= r; ++y)
    {
        for (int x = -r; x <= r; ++x)
        {
            lit += texture(shadowMap, vec4(uv + vec2(x, y) * texel, float(cascade), depth));
        }
    }
    return lit / float((2 * r + 1) * (2 * r + 1));
```

</details>

The soft edge is always so many *texels* wide. In nature its width depends on how far the
thing is from its shadow: the shadow of a treetop is soft, and at the foot of the trunk it
is sharp. A method called PCSS looks for the thing first and then chooses the radius. It is
not built here.

<a id="shadows-one-map-checkpoint"></a>

### Checkpoint 5: one good map

- [ ] The edges are soft. With **Filter radius** at 0 they have steps, and at 3 they are very soft.
- [ ] In `LightTest.usda` only the sun throws shadows. The lamps shine through everything.
- [ ] **Is validation awake?** In the second barrier of `Record`, change
      `VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT` to `VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT`.
      The layer must report `SYNC-HAZARD-READ-AFTER-WRITE` in the first frame. Put it back.
- [ ] After that it is silent, while you fly, change every slider and resize the window.

---

<a id="shadows-cascades"></a>

# Part 2 — Cascaded shadow maps (sections 11–14)

## 11. Cascaded shadow maps

Fly close to the foot of a pillar. The edge of its shadow is a soft smear, although the
filter is small. One map covers 120 m, and a texel is about 11 cm wide. For a pillar a
hundred metres away that is more than enough. Here it is far too coarse.

**Work it out:** something twice as far away looks half as large. You have four maps instead
of one, and all have 2048 texels. How would you divide the 120 m among them?

<details>
<summary>Check your answer</summary>

Not into four equal parts. Every *doubling* of the distance deserves the same number of
texels. So the first map covers a few metres, and each next one a multiple of the one
before.

</details>

These are **cascades**. Each covers one stretch of what you see, and a pixel uses the one
that its distance falls into.

> **Jump:** until now all pixels of a draw did the same with the same things. Now each pixel
> *chooses*: which matrix, and which layer. It chooses in view space, by its distance from
> *you*. And then it looks up in light space. When something is wrong with cascades, ask
> first which of the two it is.

### Where to split

Two ways to divide the stretch from *n* to *f* into *N* parts:

```text
 uniform:      split_i = n + (f - n) · i / N         equal lengths: the near cascade wastes texels on
                                                     the distance, the far ones are fine
 logarithmic:  split_i = n · (f / n)^(i / N)         each cascade a fixed multiple of the last: texel
                                                     density follows perspective exactly
```

**Work it out** for *n* = 0.1 m, *f* = 120 m and four maps: where does the first one end, with each?

<details>
<summary>Check your answer</summary>

Uniform: at 30 m. Logarithmic: at 0.1 · 1200^(1/4) = 0.6 m. The second would be right in
theory. In practice it wastes a whole map on the tip of your nose.

</details>

So take a mixture, with a weight λ. At 0.8 the four maps end at about 6.5, 15, 34 and 120 m.

```text
 split_i = λ · logarithmic_i + (1 - λ) · uniform_i
```

<a id="ch17-splits"></a>

### Attempt CH17-splits: four boxes in place of one

- `ShadowSettings` gets the five settings of Part 2, and the panel five rows, after "Filter radius":

  ```cpp
      // Part 2: cascades.
      int   cascadeCount  = SHADOW_CASCADE_COUNT;   // 1 to 4 (section 11); 1 is Part 1's single map
      float splitLambda   = 0.8f;     // 0 = uniform splits, 1 = logarithmic (section 11)
      bool  stabilize     = true;     // bounding spheres and texel snapping (section 12); off shows the shimmer
      float blendFraction = 0.1f;     // fraction of each cascade blended into the next (section 13)
      bool  showCascades  = false;    // tint by cascade (section 13)
  ```

  ```cpp
          // Part 2: cascades.
          changed |= ImGui::SliderInt("Cascades", &settings.cascadeCount, 1, SHADOW_CASCADE_COUNT);
          changed |= pf::debug_panels::sliderFloat("Split lambda", &settings.splitLambda, 0.0f, 1.0f);
          changed |= ImGui::Checkbox("Stabilize", &settings.stabilize);
          changed |= pf::debug_panels::sliderFloat("Cascade blend", &settings.blendFraction, 0.0f, 0.5f);
          changed |= ImGui::Checkbox("Show cascades", &settings.showCascades);
  ```

- Write `cascadeSplits`, at file scope. It returns where each map ends.

  ```cpp
  static std::array<float, SHADOW_CASCADE_COUNT> cascadeSplits(uint32_t count, float nearPlane,
                                                               float farDistance, float lambda);
  ```

- `FitCascades` fits a box for each of `cascadeCount` maps, and stores its matrix, its end
  and the size of its texel. The last one ends exactly at `farDistance`.
- **One detail that section 13 needs:** there the end of each map is blended with the next
  one, over the last `blendFraction` of its stretch. So the next box must begin where that
  blending begins, not where the map before it ends.
- `Record` need not change. It has a loop over the maps already.
- In `Shadows.glsl`, `sunShadow` has to choose. For now, at its end in place of the last line:

  ```glsl
      // For now: the first map that reaches this far. Section 13 makes the change from one to the next soft.
      int cascade = 0;
      while (cascade + 1 < int(shadowData.cascadeCount) && viewDepth > shadowData.cascadeSplits[cascade]) { ++cascade; }
      return sampleCascade(worldPosition, worldNormal, cascade);
  ```

**Acceptance:** Checkpoint 6.

**Transfer:** what does it cost to have four maps? Count what is drawn, and the memory.

<details>
<summary>Hint 1: the two formulas in code</summary>

For map *i* the fraction is (*i* + 1) / *N*, because map 0 ends after the first part.
`std::pow(farDistance / nearPlane, fraction)`.

</details>

<details>
<summary>Hint 2: where a map begins</summary>

Map 0 at the near plane. Every other at its predecessor's end, minus `blendFraction` of the
predecessor's length. In the shader the first map begins at 0, not at the near plane, so its
length is counted from 0.

</details>

<details>
<summary>Hint 3: how many there are</summary>

The shader reads the number from `ShadowData`, and so does `Record`. If
`m_data.cascadeCount` stays at 1, only the first map is drawn, and that one ends at 6.5 m
now. Behind it there are no shadows.

</details>

<details>
<summary>Worked solution: <code>cascadeSplits</code> and <code>FitCascades</code></summary>

```cpp
// File scope, above the namespace block. Section 11: where each cascade ends, as a view depth in
// metres, for `count` cascades covering [nearPlane, farDistance]. lambda blends a logarithmic split
// (each cascade the same multiple of the last, as perspective needs) with a uniform one.
static std::array<float, SHADOW_CASCADE_COUNT> cascadeSplits(uint32_t count, float nearPlane,
                                                             float farDistance, float lambda)
{
    std::array<float, SHADOW_CASCADE_COUNT> splits{};
    for (uint32_t i = 0; i < count; ++i)
    {
        const float fraction    = static_cast<float>(i + 1) / static_cast<float>(count);
        const float logarithmic = nearPlane * std::pow(farDistance / nearPlane, fraction);
        const float uniform     = nearPlane + (farDistance - nearPlane) * fraction;
        splits[i] = lambda * logarithmic + (1.0f - lambda) * uniform;
    }
    return splits;
}
```

`FitCascades` begins with

```cpp
    const uint32_t count = static_cast<uint32_t>(std::clamp(settings.cascadeCount, 1, SHADOW_CASCADE_COUNT));
```

has this after the line with `farDistance`:

```cpp
    const std::array<float, SHADOW_CASCADE_COUNT> splits = cascadeSplits(count, camera.nearPlane, farDistance, settings.splitLambda);
```

and in place of the single fit, up to and with `m_data.cascadeCount = 1;`:

```cpp
    // ShadowMaps::FitCascades, Part 2: in place of the single fit.
    for (uint32_t i = 0; i < count; ++i)
    {
        // Section 13 blends into this map before the previous cascade ends.
        // Its first cascade's shader range starts at depth 0, not camera.nearPlane.
        const float previousNear = i > 1 ? splits[i - 2] : 0.0f;
        const float sliceNear = i == 0 ? camera.nearPlane
            : std::max(camera.nearPlane, splits[i - 1] - (splits[i - 1] - previousNear)
                       * std::clamp(settings.blendFraction, 0.0f, 1.0f));
        const CascadeFit fit       = fitTight(cameraToWorld, tanHalfFovY, aspect, sliceNear, splits[i],
                                              sunDirection, m_resolution, settings.casterReach);
        m_data.cascadeViewProjection[i] = fit.viewProjection;
        m_data.cascadeSplits[i]         = splits[i];
        m_data.cascadeTexelSize[i]      = fit.texelSize;
    }
    m_data.cascadeCount = count;
```

**The transfer.** Everything is drawn four times more, and that is what hurts first. The
memory was there from the beginning: 4 · 2048² · 2 bytes = 32 MiB.

</details>

### Checkpoint 6: sharp, and three new faults

Build, and open `ShadowTest.usda`. Go close to `LeafRoof`. Its shadows are leaves now, and
no longer spots. Set **Cascades** to 1 and back to 4, to see the difference. Then look for
what is wrong:

1. Stand still, and only turn round. What do the edges of the shadows do?
2. Look along the ground. At certain distances there is a line across it, and the shadows
   change there.
3. What happens at 120 m?

<details>
<summary>Check your answers</summary>

They crawl and flicker, although nothing has moved. Section 12 is about that. At each line
one map ends and the next, coarser one begins. And at 120 m the shadows end as if cut off.
Both are section 13.

</details>

---

## 12. Shimmering, and holding the shadow still

A shadow's edge is drawn on a grid of texels. When you move or turn, the steps of the edge
are somewhere else in every frame.

**Work it out:** what would have to stay the same, so that each point of the world always
lies at the same place in its texel? There are two things.

<details>
<summary>Check your answer</summary>

**The size of a texel**, so the size of the box. And **the place of the grid** in the world:
the box may move only by whole texels.

So far neither stays the same. The box moves with you, and the grid slides over the world.
And when you turn, the box even changes its size.

</details>

**The size.** Put a **ball** around the slice of what you see, and not a box. A ball looks
the same from all sides, so it does not matter how you turn. Its size depends only on the
lens and on the two distances. The box around the ball is a square, always of the same
width.

![Two frustum slices cut lengthwise through the view axis and one corner, each inside the smallest circle around its corners, centred on the view axis. With a narrow 30 degree lens in 16:9, 57 degrees from corner to corner, and a long 4 to 20 m slice, the centre lies inside the slice and every corner is on the circle. With the test scene's 60 degree lens in 16:9, 99 degrees from corner to corner, and a 14 to 34 m slice, the centre stops on the far plane and the radius is about 40.04 m.](images/smallest-sphere-around-a-slice.svg)

Its middle lies on the axis of your view, and equally far from the near and the far corners.
(On the left, a narrow lens. On the right a wide one. There the middle would be beyond the
far end, so it stops at the end.) For the corners of a slice from *n* to *f*, at a distance
of *d* · *k* from the axis, that is

```text
 (f - z)² + f²k²  =  (z - n)² + n²k²      ⇒      z = (n + f)(1 + k²) / 2
```

with *k*² = tan²(half the angle of view from side to side) + tan²(half the one from top to
bottom). If *z* is larger than *f*, take *f*.

**The grid.** See where the origin of the world lands in the map, in texels. It will be
something like 1032.4. Round that, and shift the projection by the difference. **Work it
out:** why is it enough to do this for one single point?

<details>
<summary>Check your answer</summary>

The sun does not move, so the light's camera does not turn. It only shifts. Then every point
of the world is always the same number of texels away from the origin. If the origin sits on
a whole number, each point keeps its place in its texel.

</details>

<a id="ch17-stable-grid"></a>

### Attempt CH17-stable-grid: a box that moves in steps

Write `fitStable`. It takes and returns the same as `fitTight`. In `FitCascades` the setting
`stabilize` chooses between the two, so that you can compare them while you fly.

- The ball: its middle on the axis, its radius to the farthest corner.
- The light's camera looks at the middle from outside of the ball, `casterReach` farther
  back. The projection is a square, as wide as the ball, with y turned round.
- Project the origin of the world. In texels that is its place times half the resolution,
  because −1 to 1 are two units. Round, and take the difference back into those units. Add
  it to the translation of the projection, `projection[3][0]` and `[3][1]`.

**Acceptance:** Checkpoint 7. On paper: a lens of 60° in a 16:9 window and a slice from 14
to 34 m give a radius of 40.04 m and texels of 3.9 cm, however you turn.

**Transfer:** you halve the resolution of the map. What happens to the size of a texel, and
by how much does the box jump now?

<details>
<summary>Hint 1: both are needed</summary>

If you round only the place, and the box still changes its size, the edges crawl as before.

</details>

<details>
<summary>Hint 2: first the ball, then the camera, then the origin</summary>

You need the finished matrix, projection times view, to see where the origin lands.

</details>

<details>
<summary>Hint 3: the radius</summary>

The corners at the far end are *f* · *k* away from the axis and *f* − *z* along it. Do the
same for the near end, and take the larger.

</details>

<details>
<summary>Worked solution: <code>fitStable</code></summary>

```cpp
// File scope. Section 12: the same slice inside a sphere, whose size never changes as the camera
// turns, with the light camera moved in whole texels so the shadow map's grid stays put in the world.
static CascadeFit fitStable(const glm::mat4& cameraToWorld, float tanHalfFovY, float aspect,
                            float sliceNear, float sliceFar, const glm::vec3& sunDirection,
                            uint32_t resolution, float casterReach)
{
    // The smallest sphere around the slice. Its centre is on the view axis, at the depth equally
    // far from the near corners and the far ones; k2 is a corner's squared distance from the axis
    // per unit of depth. Past the far plane it would leave the slice, so it stops there.
    const float tanHalfFovX = tanHalfFovY * aspect;
    const float k2     = tanHalfFovX * tanHalfFovX + tanHalfFovY * tanHalfFovY;
    const float centre = std::min(0.5f * (sliceNear + sliceFar) * (1.0f + k2), sliceFar);
    const float farSq  = (sliceFar - centre) * (sliceFar - centre) + sliceFar * sliceFar * k2;
    const float nearSq = (centre - sliceNear) * (centre - sliceNear) + sliceNear * sliceNear * k2;
    const float radius = std::sqrt(std::max(farSq, nearSq));
    const glm::vec3 centreWorld = glm::vec3(cameraToWorld * glm::vec4(0.0f, 0.0f, -centre, 1.0f));

    // A square exactly the sphere's width; depth from the sun side of the sphere, plus the reach.
    const glm::mat4 lightView = glm::lookAt(centreWorld - sunDirection * (radius + casterReach),
                                            centreWorld, lightUp(sunDirection));
    glm::mat4 projection = glm::ortho(-radius, radius, -radius, radius, 0.0f, 2.0f * radius + casterReach);
    projection[1][1] *= -1.0f;

    // Snap. Find where the world origin lands, in texels, and shift the projection by the fraction
    // that puts it exactly on a texel corner. Every world point then sits at the same place inside
    // its texel, frame after frame.
    const float     texelsPerUnit = static_cast<float>(resolution) * 0.5f;   // NDC is 2 units wide
    const glm::vec4 origin        = projection * lightView * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    const glm::vec2 originTexels  = glm::vec2(origin) * texelsPerUnit;
    const glm::vec2 snap          = (glm::round(originTexels) - originTexels) / texelsPerUnit;
    projection[3][0] += snap.x;
    projection[3][1] += snap.y;

    return { projection * lightView, 2.0f * radius / static_cast<float>(resolution) };
}
```

In `FitCascades`:

```cpp
        const CascadeFit fit       = settings.stabilize
            ? fitStable(cameraToWorld, tanHalfFovY, aspect, sliceNear, splits[i], sunDirection,
                        m_resolution, settings.casterReach)
            : fitTight(cameraToWorld, tanHalfFovY, aspect, sliceNear, splits[i], sunDirection,
                       m_resolution, settings.casterReach);
```

(The shift can be half a texel, and the filter reaches a little further. So at the very edge
of a map a lookup may fall outside of it, where all is light. With the blending of section
13 it is not seen.)

**The transfer.** Both double.

</details>

### Checkpoint 7: they hold still

Build, and turn round in `ShadowTest.usda`. The edges stay where they are. Switch
**Stabilize** off, and they crawl.

It has a price. The ball is larger than the box was, so each map covers more, and its texels
are larger. And if the *sun* moves, the grid turns with it, and no rounding helps.

---

## 13. Choosing a cascade per pixel, and hiding the seams

Two things are left: the lines between the maps, and the end at 120 m. The same idea helps
with both. In the last tenth of each map's stretch, ask *both* maps, and blend from one to
the other. The last map has no other. It is blended with "light".

<a id="ch17-seams"></a>

### Attempt CH17-seams: from one map to the next

In `Shadows.glsl`:

```glsl
int selectCascade(float viewDepth, out float blend);
```

- `selectCascade` returns the map as before, and in `blend` how far the pixel is into the
  last `blendFraction` of its stretch: 0 before it, 1 at the end.
- `sunShadow` asks a second map only if `blend` is above 0, and mixes.
- `Record` has to copy `blendFraction` into `m_data`.

And make the choice visible. With "Show cascades" on, everything is tinted by its map: red,
green, blue and yellow, blended in the same way. That is a function of its own, and the
mesh's shader multiplies its color by it.

```glsl
vec3 cascadeDebugColor(float viewDepth);   // white, unless "Show cascades" is on
```

**Acceptance:** Checkpoint 8.

**Transfer:** the blending makes some pixels ask two maps. Which share of the picture is
that, roughly, and what does it cost with a filter radius of 1?

<details>
<summary>Hint 1: where the blending begins</summary>

The stretch of a map goes from the end of the one before it, or from 0, to its own end. The
blending begins `blendFraction` of that length before the end.

</details>

<details>
<summary>Hint 2: the last map</summary>

There is no map after it, so mix with 1.0. The shadows fade out, and do not end at a line.

</details>

<details>
<summary>Hint 3: the flag</summary>

`SHADOW_FLAG_SHOW_CASCADES` goes into `m_data.flags` beside the other one, if the setting is
on and there is a sun.

</details>

<details>
<summary>Worked solution: <code>selectCascade</code>, the blend, and the tint</summary>

Above `sunShadow`:

```glsl
// Which cascade a view depth falls in (section 13), and how far it is into the band at that
// cascade's far end where it fades into the next one: 0 before the band, 1 at the split.
int selectCascade(float viewDepth, out float blend)
{
    int last    = int(shadowData.cascadeCount) - 1;
    int cascade = 0;
    while (cascade < last && viewDepth > shadowData.cascadeSplits[cascade]) { ++cascade; }

    float near  = (cascade == 0) ? 0.0 : shadowData.cascadeSplits[cascade - 1];
    float far   = shadowData.cascadeSplits[cascade];
    float start = far - (far - near) * shadowData.blendFraction;
    blend = clamp((viewDepth - start) / max(far - start, 1e-4), 0.0, 1.0);
    return cascade;
}
```

In `sunShadow`, in place of section 11's lines:

```glsl
    float blend;
    int   cascade = selectCascade(viewDepth, blend);
    float lit     = sampleCascade(worldPosition, worldNormal, cascade);

    // Across a seam, fade into the next cascade. Past the last one, fade to lit, so shadows end
    // gradually at maxDistance instead of at a line.
    if (blend > 0.0)
    {
        float next = (cascade + 1 < int(shadowData.cascadeCount))
                   ? sampleCascade(worldPosition, worldNormal, cascade + 1)
                   : 1.0;
        lit = mix(lit, next, blend);
    }
    return lit;
```

After `sunShadow`:

```glsl
// White, unless the debug view is on: then a tint per cascade - red, green, blue, yellow -
// mixed across the same blend bands sunShadow uses. Multiply the final color by it.
vec3 cascadeDebugColor(float viewDepth)
{
    if ((shadowData.flags & SHADOW_FLAG_SHOW_CASCADES) == 0u || viewDepth >= shadowData.maxDistance)
    {
        return vec3(1.0);
    }
    const vec3 tints[SHADOW_CASCADE_COUNT] = vec3[](vec3(1.0, 0.25, 0.25), vec3(0.25, 1.0, 0.25),
                                                    vec3(0.3, 0.45, 1.0),  vec3(1.0, 1.0, 0.25));
    float blend;
    int   cascade = selectCascade(viewDepth, blend);
    vec3  next    = (cascade + 1 < int(shadowData.cascadeCount)) ? tints[cascade + 1] : vec3(1.0);
    return mix(tints[cascade], next, blend);
}
```

In `Record`, in place of the line with `flags`:

```cpp
    m_data.blendFraction = settings.blendFraction;
    m_data.flags         = (active ? SHADOW_FLAG_ENABLED : 0u)
                         | (active && settings.showCascades ? SHADOW_FLAG_SHOW_CASCADES : 0u);
```

And in `Mesh.frag.glsl`, after the loop over the lights:

```glsl
    color *= cascadeDebugColor(viewDepth);   // Chapter 17: white unless "Show cascades" is on
```

(Both lookups stand behind an early `return`. With an ordinary picture that would be a
mistake: `texture` chooses a size by comparing this pixel with its neighbors, and some of
those have returned already. A shadow map has only one size, so there is nothing to choose.)

**The transfer.** About a tenth of what is within `maxDistance`. There it is 18 lookups in
place of 9.

</details>

### Checkpoint 8: four maps, and nobody notices

Turn on **Show cascades**. There are four bands, and between them the colors run into each
other. Drag **Split lambda**, and they move. Turn round on the spot: the bands turn with
you. They are straight lines across the ground, always at the same depth in front of you.
Then turn it off. There is no line on the ground, and far away the shadows fade.

---

## 14. Other lights: further work

Only the sun throws shadows here. For the others it is the same idea with other cameras:

- **A spot** sees a cone. It needs one map, with perspective.
- **A lamp** sees everything around it. It needs six maps, the sides of a cube.
- **A panel** makes soft shadows, whose width depends on its size. Rays do that right (Chapter 33).
- **Many lamps** share one large image, and only the most important ones get a part of it.

---

## Exit check

Run the viewer on `ShadowTest.usda` under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] What was true at [checkpoint 5](#shadows-one-map-checkpoint) is still true.
- [ ] The edges hold still while you fly and turn, and crawl with **Stabilize** off.
- [ ] With four maps the leaves under `LeafRoof` are sharp, and there are shadows up to 120
      m. With one they are spots.
- [ ] Every pillar that has a shadow touches it.
- [ ] Change every slider, switch demos, resize, close: validation stays silent.

Next: [18 — Anti-Aliasing](18-Anti-Aliasing.md)

---

## Sources

Per-lesson sources and their limits: [Concept sources](ConceptSources.md#foundation-and-scene-renderer).

- L. Williams, "Casting Curved Shadows on Curved Surfaces", SIGGRAPH 1978: the
  shadow map.
- W. T. Reeves, D. H. Salesin, and R. L. Cook, "Rendering Antialiased Shadows
  with Depth Maps", SIGGRAPH 1987: percentage-closer filtering (section 10).
- F. Zhang, H. Sun and O. Nyman,
  ["Parallel-Split Shadow Maps on Programmable GPUs", GPU Gems 3, chapter 10 (2007)](https://developer.nvidia.com/gpugems/gpugems3/part-ii-light-and-shadows/chapter-10-parallel-split-shadow-maps-programmable-gpus):
  the tunable logarithmic/uniform split formula used in section 11, building
  on the authors' earlier PSSM work.
- R. Fernando, "Percentage-Closer Soft Shadows", SIGGRAPH 2005 sketch: PCSS
  (section 10).
- Microsoft,
  ["Common Techniques to Improve Shadow Depth Maps"](https://learn.microsoft.com/en-us/windows/win32/dxtecharts/common-techniques-to-improve-shadow-depth-maps):
  slope-scaled bias, fixed projection extent and texel-sized translation.
- The Khronos Group, *Vulkan Specification*, "Depth Bias": the bias formula of
  section 9, and why r differs between UNORM and floating-point formats.

---

## Appendix A — `make_shadow_test.py`

`Assets/Scenes/make_shadow_test.py` writes the scene, with plain Python 3. You need it only
to change the scene.

| Prim | How many | Shape and place |
| --- | --- | --- |
| `Ground` | 1 | a 400 m square at y = 0, so that the last cascade has something to fall on |
| `Pillar_<row>_<column>` | 84 | 12 rows, 13 m apart, running away from the camera along −Z, by 7 columns, 9 m apart; each 2 m square, `Clay`, and `1 + (7 × x + 13 × row) mod 5` m tall, x running −3 to 3 across the columns |
| `Pole_<i>` | 12 | 3 cm square and 5 m tall, 1.1 m apart, at z = 12 |
| `Wire_<i>` | 6 | 14 m long and 2 cm square, 0.7 m apart in height at z = 12, tilted 4° about Z so that their edges cross pixel rows |
| `Ball` | 1 | a sphere of radius 2 at (8, 2, 6) |
| `LeafFence` | 1 | a 6 × 4 m double-sided quad at z = 8, facing the camera, the leaf texture repeated 4 × 4 |
| `LeafRoof` | 1 | a 6 × 6 m double-sided quad lying flat at 3.5 m, the same leaves, so that their shadows land on open ground ahead of the starting camera |
| `Sun` | 1 | a `DistantLight` of intensity 3, rotated (−35, 50, 0): the light travels towards (−0.63, −0.57, −0.53) |
| `Camera` | 1 | a 60° vertical field of view (20 mm on 23 mm of film), 3 m up and 30 m back, tipped down 8° |
