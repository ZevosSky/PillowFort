# 33 — Path Tracing

**Chapter 33's pages:** **1. Part 1 — Route A: compute, by formula** · [2. Parts 2 and 3 —
Route B, then speed and debugging](PathTracingRayQuery.md).

**Goal:** a picture that is made by following light. A compute shader sends a ray through every
pixel, lets it go from surface to surface at random, and shows you the mean of thousands of such
paths while they come in. So the picture has what none of yours had before: light that goes from
one thing to the next.

**Part 1** (sections 1–5, this page) works out by formula what a ray hits, and runs on every
graphics card. **Part 2** (section 6, [the next page](PathTracingRayQuery.md)) lets the graphics
card find it among triangles. Some cards have hardware for that and some have not. If yours has
none, you still have all of this page and the last three sections.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, in section 1 | A demo, and a shader that fills its picture | Every pixel knows its place |
| 2, end of section 1 | A ray for every pixel | Every pixel knows where it looks |
| 3, end of section 2 | One question about one ball | A disc |
| [4, end of section 3](#path-tracing-hits-checkpoint) | Where a ray hits, and a whole scene | Four balls and a floor, in false colors |
| 5, in section 4 | One random direction for each pixel | The light of a lamp, and a lot of noise |
| 6, in section 4 | A better way to choose this direction | Less noise, for the same work |
| 7, in section 4 | Something that lasts from frame to frame | A calm picture with four faults |
| 8, in section 4 | The whole path | Only one fault is left |
| [9, end of section 5](#path-tracing-route-a-checkpoint) | A panel, and a rule for when to begin again | The finished picture |

Checkpoints 10 to 14 are on the next page.

**ROADMAP:** step 21+. It is a demo, in `Source/PillowFort/Demos/PathTracer/`
(`pf::demos::path_tracer`), with shaders in `Shaders/PathTrace/`.

**Module:** all of this page is in these two folders. The next page adds a second class,
`MeshScene`, and three small things to `VulkanGraphics`.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter)
lists what is taught here: adding up by chance, probability density and Russian roulette
(sections 0 and 4), and a ray that meets a ball (sections 2 and 3).

**Prerequisites:** Chapter 20, built and running: sections
[2](20-Compute-Fundamentals.md#2-the-compute-pipeline) (`createComputePipeline`),
[3](20-Compute-Fundamentals.md#3-the-execution-model-and-the-first-shader) (workgroups,
`groupCount`), [4](20-Compute-Fundamentals.md#4-storage-images) (`createStorageImage`,
`createDescriptorSets`), [5](20-Compute-Fundamentals.md#5-barriers-between-dispatches)
(`computeToComputeBarrier`) and [7](20-Compute-Fundamentals.md#7-compute-to-graphics) (a compute
shader that writes the scene's image). You can come straight from it. Of Chapters 21 to 32 this
page uses only two small functions, and section 4 gives them to you. From earlier chapters:

- Chapter 10, sections [1](10-Cameras-And-Depth.md#1-four-spaces-and-the-one-you-already-know)
  (the spaces, and y that points down), [2](10-Cameras-And-Depth.md#2-the-projection-built-by-hand)
  (the projection, and the division by w), [4](10-Cameras-And-Depth.md#4-where-the-camera-is-the-view-matrix)
  (`viewMatrix`, and the inverse of a matrix) and
  [12](10-Cameras-And-Depth.md#12-both-controllers-and-their-panel) (`CameraControls` and its panel).
- [Chapter 11, section 14](11-Meshes.md#14-one-light): the dot product as the cosine of an angle.
- Chapter 15, [section 9](MaterialsShadingAndTangents.md#9-shading-three-brdfs-side-by-side), to
  read: "Two words for light", and "(a) Lambert".
- [Chapter 16, section 6](16-Lights.md#6-exposure-and-the-tone-curve): the tone curve. If you have
  left out Chapters 11 to 19, do that section before section 5 of this one. It needs nothing else
  from its chapter.

---

## 0. Path tracing in one page

In a room with one window you can read in every corner. The sun shines on a spot of the floor, the
floor lights the walls, and the walls light your book. So far you have asked each lamp what it
sends to a point, and added a little for everything else. A path tracer follows the light itself.
It goes backwards: from your eye to a surface, from there to the next one, until it comes to a
place where light is made.

### What a pixel shows

A pixel shows the light that comes in along one line. Follow this line back to the first surface,
to a point P. What leaves P towards your eye has two parts: what the surface gives off by itself,
as a lamp does, and what it reflects. And it reflects light from *every* direction above it.

![A point P on the floor. Light arrives at it from every direction above it, from the sky, the light and the red sphere among them, and some of each is reflected toward the eye.](images/light-arriving-at-a-point.svg)

In one sentence, this is the **rendering equation** (Kajiya, 1986), and all the physics that you
need here:

> light that leaves P = what P gives off + the sum, over all directions above P, of the light from
> there × BRDF × cos θ

The BRDF and the cosine are those of Chapter 15, section 9. Here every surface is as dull as chalk.
So its BRDF is the simplest one, color / π, the same for all directions. In this chapter this
color is called the **albedo**: the share of the light that a surface sends back.

**Work it out:** there are two reasons why you cannot add this sum up. Which?

<details>
<summary>Check your answer</summary>

There are infinitely many directions. And the light that comes from one of them has left some
other point, so it is a sum of the same kind, with more such sums in it, and so on without end.

</details>

### Adding up by chance

So you do not add it up. You take samples. This is how it works with something that you know: draw
a square of 2 m by 2 m, and in it a circle with a radius of 1 m. Throw darts, so that they hit
every place in the square equally often. Take the share of the darts that are in the circle, times
the 4 m² of the square. That is the area of the circle, and so it is π. All you did was count.

**Work it out:** with 100 darts you are typically off by 0.16. The error goes with 1 / √n for n
darts. How far off are you with 10,000? And how many do you need to be off by only 0.0016?

<details>
<summary>Check your answer</summary>

By 0.016, and 1,000,000. One more digit costs a hundred times as many darts.

| Darts | Three results | Typically off by |
| --- | --- | --- |
| 100 | 2.80, 3.44, 3.08 | 0.16 |
| 10,000 | 3.140, 3.152, 3.146 | 0.016 |
| 1,000,000 | 3.1414, 3.1433, 3.1436 | 0.0016 |

Some results are too large and some are too small. They do not lean to one side, and so the mean
gets there if you go on for long enough.

</details>

This is called **Monte Carlo integration**. Keep two things from it:

- **The mean of the samples, times the size of what they were taken from, is the sum.**
- **Four times as many samples make half as much noise.**

Now a pixel. One dart is one direction above P, chosen at random. Whatever is there gets its light
from all directions as well, so again you choose one. In this way one sample of a pixel is one
random **path**, from surface to surface, until it finds a lamp, or leaves the scene and sees the
sky. The pixel shows the mean of many paths.

---

## Pick a route

Vulkan has three ways to find out what a ray hits:

| Route | The scene | What it needs | Where |
| --- | --- | --- | --- |
| [**A. Compute, by formula**](#path-tracing-route-a) | a floor and four balls | nothing | this page |
| [**B. Compute with ray queries**](PathTracingRayQuery.md#path-tracing-route-b) | triangles | a graphics card with `VK_KHR_ray_query` | the next page |
| [**C. Ray tracing pipelines**](PathTracingRayQuery.md#path-tracing-route-c) | triangles | one more extension | section 7 describes it; it is not built |

Begin with A. The random numbers, the weights and the mean are all in it. B changes only one
function of the shader, and then you can switch between the two and compare.

## What you are actually writing

| File | What is in it |
| --- | --- |
| `Source/PillowFort/Demos/PathTracer/PathTracerDemo.h`, `.cpp` | the demo: a pipeline, two images, a camera, a panel |
| `Shaders/PathTrace/PathTraceTypes.h` | what the CPU tells the shader |
| `Shaders/PathTrace/PathTrace.glsl` | the tracer: everything but the scene |
| `Shaders/PathTrace/Spheres.comp.glsl` | the scene |

---

<a id="path-tracing-route-a"></a>

# Part 1 — Route A: compute, by formula (sections 1–5)

## 1. A ray for every pixel

Nothing is drawn here. The shader runs once for every pixel, and each run works out the color of
its own pixel without asking the others. So the demo around it is small: a pipeline, a descriptor
set with the scene's image in it, and a dispatch. All that was in Life, too.

`PathTracerDemo.h`, for now:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  A progressive path tracer in a compute shader (Chapter 33)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/PathTracer/PathTracerDemo.h
#pragma once

#include "PillowFort/Demos/Demo.h"

#include <cstdint>

namespace pf::demos::path_tracer {

class PathTracerDemo final : public Demo
{
public:
    const char*          Name() const override { return "Path Tracer"; }
    InitializationResult Setup(const DemoContext& context) override;
    InitializationResult Resize(const vulkan_graphics::SceneTargets& targets) override;
    void                 Update(const FrameInput& input) override;
    InitializationResult Record(const RecordContext& frame) override;
    void                 Teardown() override;

private:
    InitializationResult CreateDescriptors();
    InitializationResult CreatePipelines();

    static constexpr uint32_t GROUP_SIZE = 8;   // local_size_x and local_size_y in PathTrace.glsl

    // GPU objects: created in Setup and Resize, released in Teardown.
    vulkan_graphics::VulkanContext m_vulkan;                       // Chapter 09's DemoContext, copied
    VkPipelineCache                m_pipelineCache = VK_NULL_HANDLE;

    // Set 0: the images that the shader writes.
    VkDescriptorSetLayout m_setLayout      = VK_NULL_HANDLE;
    VkDescriptorPool      m_descriptorPool = VK_NULL_HANDLE;
    VkDescriptorSet       m_set            = VK_NULL_HANDLE;

    VkPipelineLayout m_pipelineLayout  = VK_NULL_HANDLE;
    VkPipeline       m_spheresPipeline = VK_NULL_HANDLE;   // route A
};

} // namespace pf::demos::path_tracer
```

**Write `PathTracerDemo.cpp`** from this header, or open the fold and type it.

- The set has one binding, number 1: the scene's image. (0 is for section 4.) One set is enough for
  both frames in flight, because its image changes only in `Resize`, and nobody is using it then.
- `Record` is like Life's `RecordDisplay`: the image to `GENERAL`, one invocation for every pixel,
  and the image handed back.
- `Update` has nothing to do yet.

<details>
<summary><code>PathTracerDemo.cpp</code>, for now</summary>

```cpp
#include "PillowFort/Demos/PathTracer/PathTracerDemo.h"

#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

namespace pf::demos::path_tracer {

using namespace vulkan_graphics;

InitializationResult PathTracerDemo::Setup(const DemoContext& context)
{
    m_vulkan        = context.vulkan;
    m_pipelineCache = context.pipelineCache;

    if (auto result = CreateDescriptors(); !result) { return result; }
    if (auto result = CreatePipelines(); !result) { return result; }
    return InitializationResult::success();
}

InitializationResult PathTracerDemo::CreateDescriptors()
{
    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding         = 1,   // outputImage: the engine's scene target
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT },
    };
    // One set: its image changes only in Resize, behind a vkDeviceWaitIdle, so the
    // frames in flight can share it.
    if (!createDescriptorSets(m_vulkan, bindings, m_setLayout, m_descriptorPool, { &m_set, 1 }))
    {
        return InitializationResult::failure("Creating the path tracer's descriptor set failed.");
    }
    return InitializationResult::success();   // Resize writes the binding
}

InitializationResult PathTracerDemo::Resize(const SceneTargets& targets)
{
    const VkDescriptorImageInfo output{
        .imageView   = targets.colorView,
        .imageLayout = VK_IMAGE_LAYOUT_GENERAL,
    };
    const VkWriteDescriptorSet writes[] = {
        { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
          .dstSet          = m_set,
          .dstBinding      = 1,
          .descriptorCount = 1,
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
          .pImageInfo      = &output },
    };
    vkUpdateDescriptorSets(m_vulkan.device, 1, writes, 0, nullptr);
    return InitializationResult::success();
}

InitializationResult PathTracerDemo::CreatePipelines()
{
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1,
        .pSetLayouts    = &m_setLayout,
    };
    VkPipelineLayout createdPipelineLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_vulkan.device, &layoutInfo, nullptr, &createdPipelineLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the path tracer.");
    }
    m_pipelineLayout = createdPipelineLayout;

    m_spheresPipeline = createComputePipeline(m_vulkan.device, m_pipelineCache,
                                              "PathTrace/Spheres.comp.spv", m_pipelineLayout);
    if (m_spheresPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the path tracer's route A pipeline failed.");
    }
    return InitializationResult::success();
}

void PathTracerDemo::Update(const FrameInput& /*input*/)
{
}

InitializationResult PathTracerDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    const VkExtent2D      extent        = frame.targets.extent;

    // The scene target, from last frame's composite read to this frame's writes.
    transitionImage(commandBuffer, frame.targets.colorImage,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // One invocation per pixel.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_spheresPipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipelineLayout,
                            0, 1, &m_set, 0, nullptr);
    vkCmdDispatch(commandBuffer, groupCount(extent.width, GROUP_SIZE), groupCount(extent.height, GROUP_SIZE), 1);

    // Hand the scene target to the composite pass, which tone-maps it.
    handBackSceneTarget(commandBuffer, frame.targets, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    return InitializationResult::success();
}

void PathTracerDemo::Teardown()
{
    // Chapter 09 waited for the device. Reverse order of Setup; Vulkan's
    // destroy calls accept null handles, so a partial Setup is safe too.
    vkDestroyPipeline(m_vulkan.device, m_spheresPipeline, nullptr);
    vkDestroyPipelineLayout(m_vulkan.device, m_pipelineLayout, nullptr);
    vkDestroyDescriptorPool(m_vulkan.device, m_descriptorPool, nullptr);   // frees the set
    vkDestroyDescriptorSetLayout(m_vulkan.device, m_setLayout, nullptr);

    m_spheresPipeline = VK_NULL_HANDLE;
    m_pipelineLayout  = VK_NULL_HANDLE;
    m_descriptorPool  = VK_NULL_HANDLE;
    m_setLayout       = VK_NULL_HANDLE;
    m_set             = VK_NULL_HANDLE;
}

} // namespace pf::demos::path_tracer
```

</details>

The shader comes in two files. `PathTrace.glsl` is the tracer, with everything in it but the scene.
It is an include, so nobody compiles it alone:

```glsl
// Shaders/PathTrace/PathTrace.glsl - the path tracer, shared by both routes (Chapter 33).
// An include, not a stage: Spheres.comp.glsl (route A) and Meshes.comp.glsl (route B)
// include it, then define intersectScene, the one function that differs between them.

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout(set = 0, binding = 1, rgba16f) uniform writeonly image2D outputImage;   // the engine's scene target

void main()
{
    ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size  = imageSize(outputImage);
    if (pixel.x >= size.x || pixel.y >= size.y) { return; }   // the dispatch rounds up

    vec2 ndc   = (vec2(pixel) + 0.5) / vec2(size) * 2.0 - 1.0;   // the middle of the pixel, from -1 to 1
    vec3 color = vec3(ndc * 0.5 + 0.5, 0.0);                     // and from 0 to 1, to see it
    imageStore(outputImage, pixel, vec4(color, 1.0));
}
```

`Spheres.comp.glsl` is the scene. It includes the tracer, and has nothing of its own yet:

```glsl
// Shaders/PathTrace/Spheres.comp.glsl - route A: a floor and four spheres, hit by formula.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "PathTrace.glsl"   // the tracer: everything except the scene
```

And in `Main.cpp` one line with the other includes, and one at the end of the list:

```cpp
#include "PillowFort/Demos/PathTracer/PathTracerDemo.h"
```

```cpp
    demoList.push_back(std::make_unique<demos::path_tracer::PathTracerDemo>());   // Chapter 33
```

### Checkpoint 1: every pixel knows its place

There are new files, so run `GenerateProjects.bat`. Build, and start with `--demo Path`.
**Predict** first: `ndc` goes from −1 to 1 in both directions. Which color does each corner
of the window have?

<details>
<summary>Check your prediction</summary>

Black at the top left, red at the top right, green at the bottom left, yellow at the bottom right.
So x grows to the right, and y grows *downwards*. That is Vulkan's clip space (Chapter 10,
section 1), and you need it in a moment.

</details>

The log must be silent. If it complains about a layout, look at the two barriers in `Record`.

### The camera

Drawing takes a point in the world to a place on the screen. Now you need the way back: a place on
the screen is given, and you want to know which way it looks. For that the shader has to know the
camera. Here is everything that the CPU will ever tell the tracer, in `PathTraceTypes.h`. The first
two fields are for now, the others wait for section 4:

```c
/* Shaders/PathTrace/PathTraceTypes.h - Chapter 33's C++/GLSL twins. GLSL includes it as
   "PathTraceTypes.h", C++ as "PathTrace/PathTraceTypes.h". */
#ifndef PF_PATH_TRACE_TYPES_H
#define PF_PATH_TRACE_TYPES_H

#include "SharedShaderTypes.h"   /* the mat4, vec4, and uint aliases, on the C++ side */

#ifdef __cplusplus
    namespace pf::demos::path_tracer {
    using shared::mat4;
    using shared::vec4;
    using shared::uint;
#endif

/* The push constants: everything the tracer needs that can change from frame to frame. */
struct PathTraceParameters
{
    mat4 inverseViewProjection;   /*  0  clip space back to world space (section 1) */
    vec4 cameraPosition;          /* 64  xyz world-space eye; w unused */
    uint accumulatedFrames;       /* 80  frames already summed; 0 = start the sum again (section 4) */
    uint frameSeed;               /* 84  counts all frames: for the random numbers (section 4) */
    uint samplesPerFrame;         /* 88  paths per pixel in this frame */
    uint maxBounces;              /* 92  surfaces one path may hit */
};

#ifdef __cplusplus
    static_assert(sizeof(PathTraceParameters) == 96, "PathTraceParameters layout drifted.");
    static_assert(offsetof(PathTraceParameters, accumulatedFrames) == 80, "PathTraceParameters alignment drifted.");
    }
#endif

#endif
```

`PathTracerDemo.h` gets a camera:

```cpp
// Beside the other includes:
#include "PillowFort/Scene/Camera.h"
#include "PillowFort/Scene/CameraControls.h"
#include "PillowFort/Scene/Transform.h"
#include "PathTrace/PathTraceTypes.h"

// Public:
    PathTracerDemo();   // CPU only: puts the camera where it frames the scene
    bool                 WantsCursorCaptured() const override { return m_controls.WantsCursorCaptured(); }
    void                 Deactivate() override { m_controls.ReleaseAll(); }

// Private:
    // CPU state: survives Teardown, so switching back finds everything as it was.
    scene::Camera         m_camera;
    scene::Transform      m_cameraTransform;
    scene::CameraControls m_controls;
```

It stands 8 m away from the ball that will be in the middle, looks down at it a little, and is
turned by 180°. So it looks along **+Z**:

```cpp
PathTracerDemo::PathTracerDemo()
{
    // Orbiting the white sphere from in front and a little above. Placing the camera
    // exactly where the orbit controller would put it means the first drag continues
    // smoothly from here (Chapter 10's Cubes demo does the same).
    m_controls.active         = scene::ControllerKind::Orbit;
    m_controls.orbit.target   = glm::vec3(0.0f, 1.0f, 0.0f);
    m_controls.orbit.distance = 8.0f;
    m_cameraTransform.rotation    = scene::rotationFromYawPitch({ .yaw   = glm::radians(180.0f),
                                                                  .pitch = glm::radians(-8.0f) });
    m_cameraTransform.translation = m_controls.orbit.target
                                  - m_cameraTransform.Forward() * m_controls.orbit.distance;
}
```

**Work it out:** you look along +Z, and +Y is up. Is +X on your right or on your left?

<details>
<summary>Check your answer</summary>

On your left. A camera that is not turned looks along −Z, and has +X on its right. After half a
turn it is on the other side.

</details>

`Update` moves the camera and shows its panel, as in every demo since Chapter 10:

```cpp
void PathTracerDemo::Update(const FrameInput& input)
{
    // For now: only the camera. Section 5 adds the rest.
    for (const window::Event& event : input.events)
    {
        m_controls.HandleEvent(event);
    }
    m_controls.Update(input.deltaSeconds, m_cameraTransform);
    scene::drawCameraPanel(m_camera, m_controls, m_cameraTransform);
}
```

`CreatePipelines` makes room for the push constants. In place of `layoutInfo`:

```cpp
    const VkPushConstantRange pushRange{
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        .offset     = 0,
        .size       = sizeof(PathTraceParameters),
    };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &m_setLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
```

`Record` fills them. After the line with `extent`:

```cpp
    // The camera, as the matrix that takes a pixel back into the world.
    const float     aspect = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    const glm::mat4 view   = scene::viewMatrix(m_cameraTransform.Matrix());
    const PathTraceParameters parameters{
        .inverseViewProjection = glm::inverse(m_camera.Projection(aspect) * view),
        .cameraPosition        = glm::vec4(m_cameraTransform.translation, 1.0f),
    };
```

and before the dispatch:

```cpp
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT,
                       0, sizeof(parameters), &parameters);
```

In `PathTrace.glsl` the header is included above the first `layout`, and the block stands below the
image:

```glsl
#include "PathTraceTypes.h"  // PathTraceParameters, shared with C++
```

```glsl
layout(push_constant) uniform PathTraceBlock
{
    PathTraceParameters parameters;
};
```

<a id="ch33-pixel-ray"></a>

### Attempt CH33-pixel-ray: which way does this pixel look?

It goes above `main`:

```glsl
// The direction in which a place of the picture looks. ndc is (-1, -1) at the top left and (1, 1) at the bottom right.
vec3 cameraRayDirection(vec2 ndc);
```

- `parameters.inverseViewProjection` is the inverse of projection × view. It takes a point of clip
  space back into the world. `parameters.cameraPosition` is where you stand.
- Under a pixel lies not one point but a whole line of them. Each of them will do. Take the one on
  the far plane, where the depth is 1.
- From the world to the screen it was three steps, and the matrix takes back only two of them. The
  third, the division by w, was the graphics card's own. So what comes out of the matrix is not a
  place yet.
- The result has length 1.

**Acceptance:** Checkpoint 2. And on paper: at 1280 × 720, for the middle of the window, the matrix
gives (0, −0.135, 0.974, 0.002). The camera is at (0, 2.11, −7.92). Which point is meant, how far
away is it, and what is the direction?

**Transfer:** you take the near plane in place of the far one, so a depth of 0. Does the picture
change? And what if the camera stood 10 km away from the origin?

<details>
<summary>Hint 1: a point of clip space</summary>

It has four numbers: x and y from `ndc`, the depth, and a w. As nobody has divided yet, w is 1.

</details>

<details>
<summary>Hint 2: what w tells you</summary>

After the matrix, w says by which factor the other three numbers are too small or too large.

</details>

<details>
<summary>Hint 3: from two points to a direction</summary>

To, minus from, and then `normalize`.

</details>

<details>
<summary>Worked solution: <code>cameraRayDirection</code></summary>

![From a pixel to a ray: the pixel becomes NDC from -1 to 1, with y = -1 at the top. With depth 1 and w = 1, inverse(projection × view) takes it back to the far point scaled by 1/w; dividing by w gives a world point on the far plane, and the ray runs from the camera towards it.](images/from-a-pixel-to-a-ray.svg)

```glsl
// Section 1: the direction of the ray through a point of the image. ndc is (-1, -1) at the
// top-left corner and (1, 1) at the bottom-right: Vulkan's clip space (Chapter 10 section 1).
vec3 cameraRayDirection(vec2 ndc)
{
    // The point on the far plane (depth 1) under ndc, taken back into the world. The inverse
    // undoes the projection and the view but not the divide by w, so divide here.
    vec4 farPoint = parameters.inverseViewProjection * vec4(ndc, 1.0, 1.0);
    return normalize(farPoint.xyz / farPoint.w - parameters.cameraPosition.xyz);
}
```

For the middle of the window: 0.002 is 1/500, so the point is (0, −67.5, 487). That is 500 m
away, on the far plane. From the camera it is the direction (0, −0.139, 0.990), 8° below level, as
the constructor wanted it.

**The transfer.** The picture stays. Both points are on the same line through your eye. But the
near plane is only 10 cm away. At 10 km from the origin a `float` moves in steps of 1 mm, so you
would know these 10 cm to one part in a hundred, and the directions would jump from pixel to pixel.
On the far plane the same millimetre does no harm.

</details>

### Checkpoint 2: every pixel knows where it looks

In `main`, in place of the line with `color`:

```glsl
    vec3 direction = cameraRayDirection(ndc);
    vec3 color     = direction * 0.5 + 0.5;   // -1 to 1 becomes 0 to 1
```

There is a new header, so run `GenerateProjects.bat`. Build. **Predict** the middle of the
window: which of its three colors is the strongest? And how does the left edge differ from
the right one?

<details>
<summary>Check your prediction</summary>

The middle looks along +Z. (0, −0.14, 0.99) shows as (0.5, 0.43, 1.0), a light blue. On the left x
is positive, so there is more red in it, and on the right less. Further up there is more green.

</details>

Now drag. The colors move with the world, as if they were painted on the inside of a large ball
around you. Then turn the wheel. **What changes?**

<details>
<summary>Check your answer</summary>

Nothing. This is a direction, and a direction does not know where you stand.

</details>

If the whole window has nearly one color, the division by w is missing. If the upper half is not
greener than the lower one, somebody has turned y round once too often.

---

## 2. One ball

A ball is the easiest thing to hit. It has a middle and a radius, and there is one question: **does
the ray pass the middle at less than the radius?**

Draw a triangle on paper. Its longest side goes from you to the middle of the ball. The second side
lies on the ray, and ends where the ray is nearest to the middle. The third side goes from there to
the middle. Between the second and the third is a right angle.

**Work it out:** you stand at (0, 1, −8), and a ball with a radius of 1 has its middle at (0, 1, 0).
A ray goes along (0.1, 0, 0.995). How long is the side that lies on the ray? How far does the ray
pass from the middle? Does it hit? (A dot product with a vector of length 1 says how far something
goes in that direction.)

<details>
<summary>Check your answer</summary>

The way to the middle is (0, 0, 8). Along the ray that is 8 · 0.995 = 7.96. Then Pythagoras:
64 − 7.96² = 0.64, so the ray passes the middle at 0.8 m. That is less than 1, and it hits.

</details>

**Write it** as a function above `main`. It is needed only for this section:

```glsl
// For now: does the ray pass the middle of the ball at less than its radius?
bool hitsBall(vec3 center, float radius, vec3 origin, vec3 direction);
```

In `main` the ball becomes white. In place of the line with `color`:

```glsl
    bool hit   = hitsBall(vec3(0.0, 1.0, 0.0), 1.0, parameters.cameraPosition.xyz, direction);
    vec3 color = hit ? vec3(1.0) : direction * 0.5 + 0.5;
```

<details>
<summary><code>hitsBall</code></summary>

```glsl
// For now: does the ray pass the middle of the ball at less than its radius?
bool hitsBall(vec3 center, float radius, vec3 origin, vec3 direction)
{
    vec3  toCenter      = center - origin;
    float along         = dot(toCenter, direction);                  // how far it is along the ray to its nearest point
    float missedSquared = dot(toCenter, toCenter) - along * along;   // how far that is from the middle, squared
    return along > 0.0 && missedSquared < radius * radius;
}
```

Both lengths are compared as squares, so there is no square root in it.

</details>

### Checkpoint 3: a disc

Build. There is a white disc in the middle of the window, and nobody has drawn a triangle for it.

**Work it out:** how large must it be? The middle of the ball is 8 m away, the radius is 1 m, and
from its upper to its lower edge the window shows 60°.

<details>
<summary>Check your answer</summary>

The last ray that still hits leaves you at an angle whose sine is 1/8, so 7.2°. Half of the window
is 30°. On the screen, lengths go with the tangent, and tan 7.2° / tan 30° is 0.22. So the disc is
as high as 22 % of the window: 157 of 720 pixels.

</details>

Choose **Fly** in the Camera panel, and turn round with the right mouse button until the ball is
behind you. There must be no disc. **Which part of your function sees to that?**

<details>
<summary>Check your answer</summary>

`along > 0.0`. The ray begins at your eye, but the *line* on which it lies goes on behind you, and
passes through the ball there.

</details>

The disc is flat. Nobody knows yet *where* on the ball the ray has hit.

---

## 3. What each ray hits

### Where on the ball

Inside the ball the ray runs along a chord, and the point nearest to the middle is the middle of
this chord. **Work it out** for the ray of section 2, which passed the middle at 0.8 m: how long is
half of the chord? How far is it to the point where the ray goes in, and to the one where it comes
out?

<details>
<summary>Check your answer</summary>

Pythagoras again, and this time the radius is the longest side: √(1² − 0.8²) = 0.6. The middle of
the chord is at 7.96. So the ray goes in at 7.36 m and comes out at 8.56 m.

</details>

In books the same thing is a quadratic equation. A point of the ray is `origin + t · direction`. A
point of the ball is as far from its middle as the radius. Put the first into the second, square
it, and write `offset` for `origin − center`:

$$
t^2 + 2bt + c = 0, \qquad b = \text{offset} \cdot \text{direction}, \qquad c = \text{offset} \cdot \text{offset} - \text{radius}^2
$$

The two solutions are −b ± √(b² − c), and you know both parts of them. −b is the way to the middle
of the chord, and b² − c is half of the chord, squared. If b² − c is negative, there is no chord.

### The scene

`PathTrace.glsl` says what a surface is and what a hit is. It also says that there will be a
function `intersectScene`, and every scene has to bring one along. This goes below the push
constants:

```glsl
struct Material
{
    vec3 albedo;     // the fraction of arriving light the surface reflects, per channel
    vec3 emission;   // light the surface gives off itself (linear, like every color here)
};

struct Hit
{
    bool     valid;      // false: the ray left the scene
    float    distance;   // along the ray from its origin
    vec3     position;
    vec3     normal;     // unit length, pointing out of the surface
    Material material;
};

// Each route defines this after including this file: the nearest surface along a ray
// whose direction is unit length.
Hit intersectScene(vec3 origin, vec3 direction);
```

The scene itself goes into `Spheres.comp.glsl`, below the include. `emission` is light that a
surface gives off by itself:

```glsl
struct Sphere
{
    vec3     center;
    float    radius;
    Material material;
};

// The scene: a grey floor, a red, a white and a green sphere, and a lamp.
const Material floorMaterial = Material(vec3(0.75), vec3(0.0));

const Sphere spheres[4] = Sphere[](
    Sphere(vec3(-2.1, 1.0, 0.0), 1.0, Material(vec3(0.75, 0.15, 0.15), vec3(0.0))),
    Sphere(vec3( 0.0, 1.0, 0.0), 1.0, Material(vec3(0.75), vec3(0.0))),
    Sphere(vec3( 2.1, 1.0, 0.0), 1.0, Material(vec3(0.15, 0.75, 0.15), vec3(0.0))),
    Sphere(vec3( 0.0, 5.0, 2.0), 1.0, Material(vec3(0.0), vec3(12.0)))
);
```

<a id="ch33-sphere"></a>

### Attempt CH33-sphere: how far is it to the ball?

Below the scene:

```glsl
// The distance along the ray to the nearest point of the ball in front of the origin, or -1.0 if there is none.
float intersectSphere(Sphere sphere, vec3 origin, vec3 direction);
```

`direction` has length 1. "Hit" and "miss" are not all the cases there are. You may stand *in* the
ball. And the ball may be behind you.

**Acceptance:** on paper, for the white ball and the direction (0, 0, 1): from (0, 1, −8) you get
7, from (0, 1, 0) you get 1, and from (0, 1, 8) you get −1. Then Checkpoint 4.

**Transfer:** a ray starts exactly on the ball and goes away from it. What are b and c? What does
your function return, and which comparison decides that?

<details>
<summary>Hint 1: the miss first</summary>

Compute b, c and b² − c. If the last one is negative, you are done.

</details>

<details>
<summary>Hint 2: two distances</summary>

−b − root is always the smaller one. If it is in front of you, it is the answer.

</details>

<details>
<summary>Hint 3: when the smaller one is not in front</summary>

Then you stand in the ball, or it is behind you. The larger one, −b + root, tells you which.

</details>

<details>
<summary>Worked solution: <code>intersectSphere</code></summary>

```glsl
// Distance along a unit-length direction to the nearest hit in front of the
// origin, or -1.0 for a miss. Points at distance t are origin + t * direction;
// putting that into |p - center|^2 = radius^2 gives t^2 + 2bt + c = 0, with b and c below.
float intersectSphere(Sphere sphere, vec3 origin, vec3 direction)
{
    vec3  offset       = origin - sphere.center;
    float b            = dot(offset, direction);
    float c            = dot(offset, offset) - sphere.radius * sphere.radius;
    float discriminant = b * b - c;
    if (discriminant < 0.0) { return -1.0; }   // the line misses the sphere

    float root = sqrt(discriminant);
    float t    = -b - root;             // the near side
    if (t <= 0.0) { t = -b + root; }    // origin inside the sphere: take the far side
    return t > 0.0 ? t : -1.0;          // both behind the origin: a miss
}
```

**The transfer.** c is 0, because the start is as far from the middle as the radius. b is positive,
because the ray goes away. So the root is b, and the two distances are −2b and 0. Neither of them is
*greater* than 0, and the function returns −1. With `>=` a ray would hit the ball that it is
leaving.

</details>

### Keep the nearest

**Write `intersectScene`** below it. It asks the floor and all the balls, and keeps the nearest hit.

- The floor is the plane y = 0. Which rays can hit it? At which t is y = 0?
- The normal of the floor points up. The normal of a ball points from its middle to the hit.
- If nothing is hit, `valid` is false.

<details>
<summary><code>intersectScene</code></summary>

Only a ray that goes down hits the floor, and it does so at t = −origin.y / direction.y.

```glsl
Hit intersectScene(vec3 origin, vec3 direction)
{
    Hit hit;
    hit.valid    = false;
    hit.distance = 1e30;

    // The floor: the plane y = 0, hit only by rays heading down onto it.
    if (direction.y < 0.0)
    {
        float t = -origin.y / direction.y;
        if (t > 0.0)
        {
            hit.valid    = true;
            hit.distance = t;
            hit.position = origin + direction * t;
            hit.normal   = vec3(0.0, 1.0, 0.0);
            hit.material = floorMaterial;
        }
    }

    // The spheres: keep whichever hit is nearest.
    for (int i = 0; i < spheres.length(); ++i)
    {
        float t = intersectSphere(spheres[i], origin, direction);
        if (t > 0.0 && t < hit.distance)
        {
            hit.valid    = true;
            hit.distance = t;
            hit.position = origin + direction * t;
            hit.normal   = normalize(hit.position - spheres[i].center);
            hit.material = spheres[i].material;
        }
    }
    return hit;
}
```

</details>

A ray that hits nothing sees the sky. Every scene has the same one, so it is part of the tracer,
below `cameraRayDirection`. It is dim, so that the lamp is left with something to do. (If you have
Chapter 23: its sky does not reach this demo. This function is the sky here.)

```glsl
// Section 3: the sky, dim and a little bluer overhead, so the light sphere is what
// lights the scene.
vec3 environmentRadiance(vec3 direction)
{
    float up = 0.5 * (direction.y + 1.0);   // 0 straight down, 1 straight up
    return mix(vec3(0.05), vec3(0.10, 0.14, 0.20), up);
}
```

And in `main`, in place of the two lines with `hit` and `color`. `hitsBall` can go:

```glsl
    Hit  hit   = intersectScene(parameters.cameraPosition.xyz, direction);
    vec3 color = hit.valid ? hit.normal * 0.5 + 0.5 : environmentRadiance(direction);
```

<a id="path-tracing-hits-checkpoint"></a>

### Checkpoint 4: four balls and a floor

This picture shows which way each surface faces, a direction as a color once more. **Predict:**
what color is the floor? And the side of a ball that faces you?

<details>
<summary>Check your prediction</summary>

The floor faces up, (0, 1, 0). That is (0.5, 1, 0.5), a light green. You look along +Z, so what
faces you has the normal (0, 0, −1). That is (0.5, 0.5, 0), a dark yellow.

</details>

Build. There are three balls on the floor, and a fourth one above and behind them. Each is green at
the top and purple at the bottom, pink on its left side and teal on its right.

- Drag. The colors stay with the world. The side that faces +X is pink from wherever you look.
- **Which of the balls will be the red one?** In the list it stands at x = −2.1.

<details>
<summary>Check your answer</summary>

The one on the right. You look along +Z, and so −X is on your right.

</details>

If one color fills a whole ball, its normal is wrong. If a ball shines through another one that
stands before it, the function keeps the last hit and not the nearest.

---

## 4. The tracer

### One direction, at random

Now there is light. The ball above the others is the lamp, and gives off 12 in each color. The sky
gives between 0.05 and 0.2. Everything else only reflects.

For a point P you need a sum over all directions above it. Take one of these directions, each as
likely as any other. What is such a sample worth? Section 0 has the rule: the mean of the samples,
times the size of what they were taken from. The directions above P are the surface of half a ball
with a radius of 1, and that is 2π.

**Work it out:** L is the light that comes from the direction. Multiply it by the BRDF, albedo / π,
by cos θ, and by the size, 2π. What is left?

<details>
<summary>Check your answer</summary>

2 · albedo · cos θ · L.

</details>

And L? A second ray finds out. If it meets the lamp, L is 12. If it meets nothing, L is the sky. If
it meets the floor or another ball, you would have to know everything that arrives *there*. **For
now that counts as 0.**

### Random numbers

A shader has no `rand()`. Every pixel needs numbers of its own, several in a row, and other ones in
every frame. Two functions make them. `seedRandom(index, frame)` turns two numbers into a start,
and `randomFloat(state)` returns the next number between 0 and 1. They come from
[Chapter 21, section 3](21-GPU-Particles.md#3-the-passes).

<details>
<summary>You come straight from Chapter 20: type them here</summary>

They need nothing but `pcgHash`, which you have. At the end of `Shaders/Include/Random.glsl`, above
the `#endif`:

```glsl
// Chapter 21: a stream of random numbers, one per invocation. The caller keeps
// the state in a local uint and passes it to every call, which advances it.

// A state that differs per item AND per frame.
uint seedRandom(uint index, uint frame)
{
    return pcgHash(index ^ pcgHash(frame));
}

// Uniform in [0, 1). The top 24 bits, because a float holds 24: dividing all 32
// would round the largest values up to exactly 1.0.
float randomFloat(inout uint state)
{
    state = pcgHash(state);
    return float(state >> 8u) * (1.0 / 16777216.0);
}
```

Every number is the hash of the one before. That is why `state` is `inout`: each call moves it on.

</details>

`PathTrace.glsl` includes the file, above the other include:

```glsl
#include "Random.glsl"       // pcgHash (Chapter 20); seedRandom and randomFloat (Chapter 21)
```

In `main`, below the line that returns, each pixel gets its start:

```glsl
    // Section 4: a different stream for every pixel in every frame.
    uint rng = seedRandom(uint(pixel.y * size.x + pixel.x), parameters.frameSeed);
```

On the CPU a new member of the demo counts all frames, `uint32_t m_frameSeed = 0;`. In `Record` the
shader gets it, as the last field of `parameters`:

```cpp
        .frameSeed             = m_frameSeed++,
```

**Work it out:** what would you see if only the pixel went into the seed? And if only the frame did?

<details>
<summary>Check your answers</summary>

Only the pixel: the same numbers in every frame. The noise would stand still. And later the mean of
a thousand frames would be as noisy as the first one, because they are all the same.

Only the frame: all pixels get the same numbers, and choose the same direction. There is no noise.
There are sharp black shadows, as from a sun, and in every frame this sun stands somewhere else.
And where that one direction meets the lamp, there is a white spot on the floor, just as sharp.
Try it at the next checkpoint, with `seedRandom(0u, parameters.frameSeed)`.

</details>

### A direction above a surface

Cut a ball into slices of the same height. All of them have the same share of its surface, those at
the poles, too. (Archimedes found that.) So a random point on a ball is easy to make: a random
height from −1 to 1, and a random angle around the axis.

**Write two functions**, below `environmentRadiance`:

```glsl
vec3 randomPointOnSphere(inout uint rng);          // on a ball with radius 1: every place is as likely as any other
vec3 evenDirection(vec3 normal, inout uint rng);   // for now: every direction above a surface is as likely as any other
```

How far from the axis is a point at the height z? And what do you do with a direction that points
into the surface?

<details>
<summary>The two functions</summary>

√(1 − z²) from the axis. A direction that points into the surface is turned round. Its opposite is
above the surface, and it was as likely.

```glsl
// Section 4: uniform on the unit sphere: the height z is uniform in [-1, 1], and so is the
// angle around it.
vec3 randomPointOnSphere(inout uint rng)
{
    float z   = randomFloat(rng) * 2.0 - 1.0;
    float phi = randomFloat(rng) * 6.28318530718;
    float r   = sqrt(max(0.0, 1.0 - z * z));
    return vec3(r * cos(phi), r * sin(phi), z);
}

// For now: every direction above the surface is as likely as any other.
vec3 evenDirection(vec3 normal, inout uint rng)
{
    vec3 direction = randomPointOnSphere(rng);
    return dot(direction, normal) < 0.0 ? -direction : direction;
}
```

</details>

<a id="ch33-one-bounce"></a>

### Attempt CH33-one-bounce: what one direction brings back

Above `main`:

```glsl
// For now: the light of the first surface on a ray, from one random direction.
vec3 oneBounce(vec3 origin, vec3 direction, inout uint rng);
```

- If the ray hits nothing, it returns the sky.
- If it hits something, it returns what that surface gives off, and one sample of what it reflects.
  For the sample, choose a direction, send a second ray that way from the hit, and look what is
  there.

`main` shows the result, in place of the lines with `direction`, `hit` and `color`:

```glsl
    vec3 color = oneBounce(parameters.cameraPosition.xyz, cameraRayDirection(ndc), rng);
```

**Acceptance:** Checkpoint 5.

**Transfer:** a white floor right below the lamp. The middle of the lamp is 5 m up, and its radius
is 1 m, so about one direction in 50 finds it. What is such a sample worth? How much does the lamp
bring in the mean? And what do you see there in most frames? (The albedo is 0.75.)

<details>
<summary>Hint 1: the lamp in the picture</summary>

You need no special case for it. It reflects nothing (its albedo is 0), and it gives off 12.

</details>

<details>
<summary>Hint 2: the second ray</summary>

`intersectScene(hit.position, next)`. If it is valid, only its `emission` counts.

</details>

<details>
<summary>Hint 3: the cosine</summary>

Both directions have length 1, so it is `dot(hit.normal, next)`.

</details>

<details>
<summary>Worked solution: <code>oneBounce</code></summary>

```glsl
// For now: the light of the first surface on a ray, from one random direction.
vec3 oneBounce(vec3 origin, vec3 direction, inout uint rng)
{
    Hit hit = intersectScene(origin, direction);
    if (!hit.valid) { return environmentRadiance(direction); }

    // One direction, and what is there: the lamp, the sky, or a surface whose light nobody knows yet.
    vec3 next  = evenDirection(hit.normal, rng);
    Hit  there = intersectScene(hit.position, next);
    vec3 found = there.valid ? there.material.emission : environmentRadiance(next);

    // (albedo / pi) * found * cos(theta) * (2 pi, the size of all directions above the surface)
    return hit.material.emission + 2.0 * hit.material.albedo * dot(hit.normal, next) * found;
}
```

**The transfer.** A direction that finds the lamp goes nearly straight up. It brings 2 ·
0.75 · 1 · 12 = 18. In the mean the lamp brings 18 / 50 = 0.36. In 49 of 50 frames the pixel
is a dim grey-blue, from the sky, and in one of them it is far too bright. That is noise.

</details>

### Checkpoint 5: a lamp, and noise

Build. There is the scene again, in the light of its lamp, and with so much noise that you have to
guess the rest.

- The picture flickers, because every frame chooses anew.
- The few white dots on the floor have found the lamp. It is not even one pixel in a hundred.
- **Look at the floor far away from the balls.** It sees hardly anything but the sky, and the sky is
  nearly the same everywhere. Why are its pixels so different from each other?

<details>
<summary>Check your answer</summary>

Because of the cosine. A direction that goes straight up counts 2, and one near the horizon counts
nearly nothing. So a pixel can have anything between black and twice its mean.

</details>

### Choose better

So part of the noise comes from the cosine, and not from the light. Could you do without it? Choose
directions close to the normal more often, in proportion to cos θ. Then the cosine is in *how often*
a direction is chosen, and you need not multiply by it any more.

But now some directions are chosen more often than others, and the plain mean is wrong.

**Work it out:** a sum has two parts of the same size, with the values 2 and 6. So it is 8. You
choose the first part three times out of four, and the second part once. The plain mean of what you
get is 0.75 · 2 + 0.25 · 6 = 3. By what do you have to divide each value, so that the mean is 8?

<details>
<summary>Check your answer</summary>

By how often it is chosen: 2 / 0.75 and 6 / 0.25. Then the mean is 0.75 · (2 / 0.75) +
0.25 · (6 / 0.25) = 2 + 6 = 8. What comes seldom counts more.

</details>

With directions it is the same. How densely they are chosen at a place is called the
**probability density**, or **pdf**. And the rule is: **divide each sample by the pdf of what you
have chosen.**

| How you choose | pdf | straight up | at 60° | at the horizon |
| --- | --- | --- | --- | --- |
| all alike | 1 / (2π) | 0.16 | 0.16 | 0.16 |
| by the cosine | cos θ / π | 0.32 | 0.16 | 0 |

(To divide by 1 / (2π) is to multiply by the size 2π, as you did before.)

**Work it out:** take the second row, and compute BRDF · L · cos θ / pdf. What is left?

<details>
<summary>Check your answer</summary>

$\displaystyle \frac{\text{BRDF} \times L \times \cos\theta}{\text{pdf}} = \frac{(\text{albedo} / \pi) \times L \times \cos\theta}{\cos\theta / \pi} = \text{albedo} \times L$

The cosine is gone, and so are both π. Remember that when you read the code later: nobody has
forgotten the cosine. It is in the choice.

</details>

This is called **importance sampling**: choose more often where more comes from, and divide by how
much more often.

How do you choose by the cosine? Put a ball with a radius of 1 on the surface, so that it touches P
from above. Choose a point on this ball, every place as likely as any other. The way from P to this
point is your direction.

**Work it out**, for one angle. If you choose by the cosine, half of all directions are within 45°
of the normal. (If all are alike, it is 29 %.) Is that so here? Half of the ball's surface is above
its middle.

<details>
<summary>Check your answer</summary>

The middle of the ball is 1 m above P, and at this height the ball reaches 1 m to the side. Seen
from P that is an angle of 45°. So the upper half of the ball, with half of the points, is what P
sees within 45°.

</details>

**Write `vec3 sampleCosineHemisphere(vec3 normal, inout uint rng)`** in place of `evenDirection`,
and change `oneBounce`. There is one point on the ball that is dangerous. Which?

<details>
<summary><code>sampleCosineHemisphere</code>, and what changes in <code>oneBounce</code></summary>

The middle of the ball is at P + normal. So the way from P to a point on it is the normal plus that
point. The dangerous one is P itself: the way there has the length 0, and `normalize` divides by
it. What comes out is not a number (NaN), and later a single one would spoil the sum of its pixel
for ever.

```glsl
// Section 4: a direction around `normal` with pdf cos(theta) / pi - more often near the
// normal, never below the surface. A point on a unit sphere resting on the surface, seen
// from where the sphere touches it, lies in exactly that distribution.
vec3 sampleCosineHemisphere(vec3 normal, inout uint rng)
{
    vec3 direction = normal + randomPointOnSphere(rng);
    // Vanishingly rare, but a zero vector normalizes to NaN, and one NaN
    // sample poisons that pixel's accumulation for good.
    return dot(direction, direction) > 1e-8 ? normalize(direction) : normal;
}
```

In `oneBounce`, in place of the line with `evenDirection`, and in place of the second `return`
with the comment above it:

```glsl
    vec3 next  = sampleCosineHemisphere(hit.normal, rng);
```

```glsl
    // The cosine and both pi are gone: they are in how often a direction is picked.
    return hit.material.emission + hit.material.albedo * found;
```

</details>

### Checkpoint 6: less noise for the same work

Build. The far floor is nearly calm. The white dots are left, for the lamp is small, and few
directions find it. (Section 8 has a remedy.) There are black dots in the balls, too, which do not
flicker. Leave them for now. Checkpoint 7 comes to them.

**Work it out:** right below the lamp it was one direction in 50, and it brought 18. Chosen by the
cosine it is one in 25. What does it bring now, and how much is that in the mean?

<details>
<summary>Check your answer</summary>

0.75 · 12 = 9, and 9 / 25 = 0.36, as before. Twice as many dots, and each half as bright: the same
light, with less noise.

</details>

### From frame to frame

> **Jump:** until now every picture was made from nothing, shown, and thrown away. From here on the
> picture is the mean of all frames since a certain start. Nothing that you see on the screen is
> "this frame" any more.

You cannot keep all those frames. **Work it out:** which two things are enough, for each pixel?

<details>
<summary>Check your answer</summary>

The sum of all its samples, and how many there were. The one divided by the other is the mean.

</details>

Four numbers have to stay from one frame to the next, so the demo gets an image of its own: the sum
in `rgb`, and the number of samples in `a`. The scene's image has 16 bits for each number, and such
a number keeps only 11 binary digits.

**Work it out:** a pixel has the mean 0.5, and 4,096 samples are in. So its sum is 2048. From 2048
on, a 16-bit float knows only the even numbers. What happens to the next sample?

<details>
<summary>Check your answer</summary>

2048.5 is rounded to 2048. The sample is lost, and so are all that come after it. Only the very
bright ones still count, so from then on the mean is wrong. With 32 bits the steps at 2048 are
0.00024.

</details>

So it is `R32G32B32A32_SFLOAT`. Among the members of the demo:

```cpp
    // Section 4: the running sum, the window's size, rebuilt by every Resize.
    vulkan_graphics::AllocatedImage m_accumulation;

    bool                  m_resetAccumulation  = true;   // set by Resize and Update, acted on by Record
    uint32_t              m_accumulatedFrames  = 0;      // frames in the sum since it last started
```

In `CreateDescriptors` it is binding 0, in front of the other one:

```cpp
        { .binding         = 0,   // accumulationImage
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT },
```

It is as large as the window, so `Resize` makes it. This is the whole of `Resize` now:

```cpp
InitializationResult PathTracerDemo::Resize(const SceneTargets& targets)
{
    // Chapter 09 calls this after Setup and after every swapchain recreation, behind a
    // vkDeviceWaitIdle: nothing still uses the old image, and its samples belong to
    // pixels that no longer exist.
    destroyImage(m_vulkan, m_accumulation);

    // Four 32-bit floats per pixel: rgb is the sum of every sample's light, a is how
    // many samples that is. STORAGE only: the shader loads and stores it, nothing samples it.
    // Chapter 20 section 4's helper moves it to GENERAL, where it stays, so every barrier on
    // it from now on is a memory barrier.
    m_accumulation = createStorageImage(m_vulkan, VK_FORMAT_R32G32B32A32_SFLOAT, targets.extent,
                                        VK_IMAGE_USAGE_STORAGE_BIT);
    if (m_accumulation.image == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the accumulation image failed.");
    }

    // Point set 0 at this size's two images, both in GENERAL while the shader runs.
    const VkDescriptorImageInfo accumulation{
        .imageView   = m_accumulation.view,
        .imageLayout = VK_IMAGE_LAYOUT_GENERAL,
    };
    const VkDescriptorImageInfo output{
        .imageView   = targets.colorView,
        .imageLayout = VK_IMAGE_LAYOUT_GENERAL,
    };
    const VkWriteDescriptorSet writes[] = {
        { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
          .dstSet          = m_set,
          .dstBinding      = 0,
          .descriptorCount = 1,
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
          .pImageInfo      = &accumulation },
        { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
          .dstSet          = m_set,
          .dstBinding      = 1,
          .descriptorCount = 1,
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
          .pImageInfo      = &output },
    };
    vkUpdateDescriptorSets(m_vulkan.device, 2, writes, 0, nullptr);

    m_resetAccumulation = true;
    return InitializationResult::success();
}
```

`Teardown` gives it back, below the set layout: `destroyImage(m_vulkan, m_accumulation);`. And the
shader gets it, above `outputImage`:

```glsl
layout(set = 0, binding = 0, rgba32f) uniform image2D accumulationImage;       // the demo's: sum and count
```

<a id="ch33-sum"></a>

### Attempt CH33-sum: a picture that remembers

In `main`, in place of the last `imageStore`:

- Take what the image holds for this pixel, add `color` and one sample, and store it again.
- If `parameters.accumulatedFrames` is 0, what is in the image does not count. It is garbage, or it
  belongs to another picture.
- The screen gets the mean.

In `Record`:

- If `m_resetAccumulation` is set, the count goes back to 0. Then the shader gets the count, and
  after the dispatch it goes up by one.
- The last frame's dispatch has written the image, and this one reads it and writes it again. That
  takes a barrier. Which one, and where?

**Acceptance:** Checkpoint 7.

**Transfer:** the shader could divide by `accumulatedFrames + 1`, and `a` would be free for
something else. When would that be wrong?

<details>
<summary>Hint 1: the four steps in the shader</summary>

What was there before, or zero. That plus the new sample. Store it. Divide.

</details>

<details>
<summary>Hint 2: the fourth number</summary>

It is a sum like the others: each sample adds 1. So one `vec4` does it all.

</details>

<details>
<summary>Hint 3: the barrier</summary>

Two dispatches, storage writes before storage reads and writes, and no change of layout. That it is
two *frames* makes no difference: a barrier reaches back over everything on the same queue. Chapter
20, section 5 has a function for it.

</details>

<details>
<summary>Worked solution: the sum</summary>

In `main`:

```glsl
    // Section 4: add to what earlier frames left, unless the sum is starting again.
    vec4 previous    = parameters.accumulatedFrames == 0u ? vec4(0.0) : imageLoad(accumulationImage, pixel);
    vec4 accumulated = previous + vec4(color, 1.0);
    imageStore(accumulationImage, pixel, accumulated);

    // The mean. It is still light: the composite pass makes a picture of it.
    imageStore(outputImage, pixel, vec4(accumulated.rgb / accumulated.a, 1.0));
```

In `Record`, above the camera:

```cpp
    // Start the sum again if anything made it wrong.
    if (m_resetAccumulation)
    {
        m_accumulatedFrames = 0;
        m_resetAccumulation = false;
    }
```

in `parameters`, above `.frameSeed`:

```cpp
        .accumulatedFrames     = m_accumulatedFrames,
```

above `transitionImage`:

```cpp
    // Last frame's dispatch wrote the accumulation image; this one reads it
    // and writes it again.
    computeToComputeBarrier(commandBuffer);
```

and below `vkCmdDispatch`: `++m_accumulatedFrames;`.

**The transfer.** As soon as a frame brings more than one sample for each pixel. The last form of
`main` will do that.

</details>

### Checkpoint 7: calm, and four faults

Build, and leave the mouse alone for ten seconds. At 60 frames in a second that is a mean of 600
samples. The noise fades, and there are shadows, with soft edges. **Where in your shader are
they made?**

<details>
<summary>Check your answer</summary>

Nowhere. If a direction meets a ball before it gets to the lamp, it brings nothing. That is the
shadow. At its edge some directions meet the ball and some meet the lamp, so there it is half dark.

</details>

**Then look for what is wrong:**

1. There is something in the balls that does not go away, however long you wait. What?
2. Drag the picture a little. What happens?
3. How much light is there at the bottom of the balls?
4. Look at the outlines.

<details>
<summary>Check your answers</summary>

1. The balls are full of black dots, more than half of their pixels, and they are always the same
   ones. On some graphics cards they gather in stripes and rings. The next paragraph is about
   them. (If you started the second ray a little above the surface, you know the reason already, and
   there are none.)
2. The old picture stays, and goes away only slowly. With 600 frames in the sum, a new one counts
   for 1/601. That is section 5. (Change the size of the window, and it starts again.)
3. Nearly none, and yet the floor around them is lit.
4. They are stairs. All 600 samples went through the middle of their pixel.

</details>

### Off the surface

Noise gets less while you wait. **What does not get less is not noise. It is a mistake.**

**Work it out:** the second ray starts at `hit.position`. That is a result with a rounding error. Is
it on the ball, outside of it or inside? What does `intersectSphere` return in each case? And why
has the floor no black dots?

<details>
<summary>Check your answers</summary>

Now it is a little outside and now a little inside, by a few thousandths of a millimetre.
Outside, the function returns −1, as it should. Inside, it finds the way out of the ball, right in
front of the start, and returns that. So the ray hits the ball that it wanted to leave, and a ball
gives no light. The first ray is the same in every frame, so it is always the same pixels.

The floor can be hit only by a ray that goes down, and these go up.

</details>

This is called **shadow acne**. The remedy: start a little above the surface, a tenth of a
millimetre along the normal. In `oneBounce` the second ray starts at

```glsl
hit.position + hit.normal * 1e-4
```

Build. The dots are gone. (In a scene that is kilometres wide it would have to be more, because the
error grows with the numbers.)

### The whole path

The bottom of a ball sees only the floor. The floor is not a lamp, but it is lit, and it sends some
of this light on. So far you count that as 0. Now you follow the path further. At the second surface
you again choose one direction, and at the third, until the path leaves the scene, or has met enough
surfaces.

**Work it out:** a path goes from your eye to the floor (its albedo is 0.75 in each color), from
there to the red ball (0.75, 0.15, 0.15), and from there to the lamp (12). What does it bring back?

<details>
<summary>Check your answer</summary>

0.75 · (0.75, 0.15, 0.15) · 12 = (6.75, 1.35, 1.35). Every surface on the way keeps a part of it.

</details>

This product of all the albedos is called the **throughput** of the path. It says how much of the
light that the path finds next will get to your eye.

`main` gets its last form. It can take several paths in one frame, and each of them goes through
another place in its pixel:

```glsl
void main()
{
    ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size  = imageSize(accumulationImage);
    if (pixel.x >= size.x || pixel.y >= size.y) { return; }

    // Section 4: a different stream for every pixel in every frame.
    uint rng = seedRandom(uint(pixel.y * size.x + pixel.x), parameters.frameSeed);

    vec3 sum = vec3(0.0);
    // Not `sample`: that is a reserved word in GLSL.
    for (uint sampleIndex = 0u; sampleIndex < parameters.samplesPerFrame; ++sampleIndex)
    {
        // A random point inside the pixel, not its centre.
        vec2 jitter = vec2(randomFloat(rng), randomFloat(rng));
        vec2 ndc    = (vec2(pixel) + jitter) / vec2(size) * 2.0 - 1.0;
        sum += tracePath(parameters.cameraPosition.xyz, cameraRayDirection(ndc), rng);
    }

    // Section 4: add to what earlier frames left, unless the sum is starting again.
    vec4 previous    = parameters.accumulatedFrames == 0u ? vec4(0.0) : imageLoad(accumulationImage, pixel);
    vec4 accumulated = previous + vec4(sum, float(parameters.samplesPerFrame));
    imageStore(accumulationImage, pixel, accumulated);

    // The average, still linear: the composite pass tone-maps and encodes it (section 5).
    imageStore(outputImage, pixel, vec4(accumulated.rgb / accumulated.a, 1.0));
}
```

**Work it out:** what does `jitter` do to the stairs?

<details>
<summary>Check your answer</summary>

At an outline, some paths of a pixel meet the ball and some pass it. Their mean lies between the two
colors. That is antialiasing, and there is no other in this demo.

</details>

How many paths, and how long they may get, are settings. A panel will change them in section 5.
Above the class:

```cpp
// What the panel edits (section 5). CPU state: it survives Teardown and Setup.
struct PathTracerSettings
{
    int samplesPerFrame = 1;   // paths per pixel per frame
    int maxBounces      = 8;   // surfaces one path may hit
};
```

and `PathTracerSettings m_settings;` among the members. In `Record` they are the last two fields of
`parameters`:

```cpp
        .samplesPerFrame       = static_cast<uint32_t>(m_settings.samplesPerFrame),
        .maxBounces            = static_cast<uint32_t>(m_settings.maxBounces),
```

<a id="ch33-throughput"></a>

### Attempt CH33-throughput: follow a path, and count its cosine only once

In place of `oneBounce`:

```glsl
// One path from the camera. Returns the light that it carries back to the eye.
vec3 tracePath(vec3 origin, vec3 direction, inout uint rng);
```

- Two variables go along with the path: `radiance`, the light that it has found so far, and
  `throughput`.
- A path meets at most `parameters.maxBounces` surfaces.
- If it hits nothing, it finds the sky, and ends.
- If it hits something, it finds what that gives off. Then it goes on: a new direction, a new
  throughput, a new origin.

**Acceptance:** Checkpoint 8. With `maxBounces = 2` in `PathTracerSettings` you get the picture from
before, with smooth outlines. With 1 there are only the lamp and the sky, and everything else is
black.

**Transfer:** the equation in section 0 has a cosine in it, and your loop has none. You add one:
`throughput` times cos θ. What does the picture look like? (With your choice of directions, the mean
of cos θ is 2/3.)

<details>
<summary>Hint 1: first take, then lose</summary>

What a surface gives off comes back with the throughput from *before* this surface. Only what is
found after it is made smaller by its albedo.

</details>

<details>
<summary>Hint 2: two ways to end</summary>

The sky, and the limit. The lamp is a surface like the others. Its albedo is 0, so nothing counts
after it, all by itself.

</details>

<details>
<summary>Hint 3: the new origin</summary>

A little above the hit, along its normal. You know why.

</details>

<details>
<summary>Worked solution: <code>tracePath</code></summary>

```glsl
// Section 4: one path from the camera. Returns the light it carries back to the eye.
vec3 tracePath(vec3 origin, vec3 direction, inout uint rng)
{
    vec3 radiance   = vec3(0.0);   // light gathered so far, as it arrives at the eye
    vec3 throughput = vec3(1.0);   // how much of what the path finds next reaches the eye

    for (uint bounce = 0u; bounce < parameters.maxBounces; ++bounce)
    {
        Hit hit = intersectScene(origin, direction);
        if (!hit.valid)
        {
            radiance += throughput * environmentRadiance(direction);
            break;
        }

        radiance += throughput * hit.material.emission;

        // The next direction, picked with pdf cos/pi: the cosine and the 1/pi of the
        // Lambertian BRDF cancel against it, and the albedo is all that is left.
        direction   = sampleCosineHemisphere(hit.normal, rng);
        throughput *= hit.material.albedo;

        // Off the surface, or the next ray can hit the point it starts from.
        origin = hit.position + hit.normal * 1e-4;
    }
    return radiance;
}
```

**The transfer.** The cosine is in the choice already, and now it counts twice. The picture
looks quite right, and it is too dark: the floor has about two thirds of its light, and the
balls have half. The lamp shines at a slant on most of what you see of them, and more of
their light comes over several surfaces. Nothing in the picture tells you that it is wrong.
That is what makes this mistake so common.

</details>

### Checkpoint 8: light from below

Build, and wait. The outlines are smooth, and there is light at the bottom of the balls. It comes
from the floor.

- **Look at the white ball from its left edge to its right one.** Something is there that nobody has
  written down. What, and where does it come from?
- **One outline still has stairs: that of the lamp.** Why? Take a pixel that is a quarter lamp.

<details>
<summary>Check your answers</summary>

Its left edge is green and its right edge is red. The green ball stands on the left, and the red one
on the right. Light has met one of them first, and has kept its color.

The mean of this pixel is 3, and on the screen that is as white as 12. Only a pixel with less than a
twelfth of lamp in it looks any different. MSAA has the same trouble with very bright things
(Chapter 18, section 2).

</details>

The last fault is the picture that stays when you drag. Section 5 repairs it.

### Stopping early

The limit cuts paths off. What they would have found is missing in *every* picture, however long you
wait. So the limit should be high. But a long path costs much and brings little: after four surfaces
with 0.75, less than a third of the light is left.

There is a fair way to stop. Let chance decide which paths go on.

**Work it out:** a path has a throughput of 0.1. You let it go on with a chance of 1 in 10. What has
to happen to a path that goes on, so that the mean stays the same?

<details>
<summary>Check your answer</summary>

It counts ten times as much: 0.1 · 10 · 0.1 = 0.1. Nine paths cost nothing more, and the
tenth stands for all ten.

</details>

This is called **Russian roulette**. A method that is right in the mean is called **unbiased**. The
limit is not, and the roulette is. **Write it** into `tracePath`, between the throughput and the
new origin:

- It begins at the fourth surface. The first ones matter most, and chance always brings noise.
- The chance to go on is the largest of the three numbers in `throughput`. (Write `maxComponent` for
  that.) It is at most 1, and at least 0.05, so that no path counts more than twenty times.

<details>
<summary>The roulette</summary>

Above `tracePath`:

```glsl
float maxComponent(vec3 v) { return max(v.x, max(v.y, v.z)); }
```

and in the loop:

```glsl
        // Russian roulette, from the fourth surface on: stop dim paths at random, and
        // make the survivors brighter by exactly what the stopped ones would have added.
        if (bounce >= 3u)
        {
            float survival = clamp(maxComponent(throughput), 0.05, 1.0);
            if (randomFloat(rng) >= survival) { break; }
            throughput /= survival;
        }
```

</details>

Build once more. **The picture must stay the same.** What you save depends on the scene. In this one
only one or two paths in a hundred ever meet a fourth surface, because the others have left for the
sky by then. In a closed room no path can leave.

---

## 5. Displaying it, and what restarts the sum

### From light to the screen

The demo leaves light in the scene's image, as every demo does, and the composite pass makes a
picture of it. In the "Tone mapping" window set **Curve** to **ACES**. Without a curve everything
above 1 is cut off (Chapter 16, section 6).

### What restarts the sum

At checkpoint 7 the old picture stayed when you dragged.

**Work it out:** you have waited for ten seconds, so 600 frames are in the sum. Then you move. After
how many more frames is the old picture only a tenth of what you see?

<details>
<summary>Check your answer</summary>

With n new frames the old ones are 600 of 600 + n. That is a tenth at n = 5,400, a minute and a half
later.

</details>

So the sum has to start again, but not after every change. **Work it out:** which of these make the
samples in it wrong?

- The camera moves.
- The lens gets another angle.
- The window gets another size.
- You change **Max bounces**.
- You change how many samples a frame brings.
- You change the exposure, or the tone curve.
- You go to another demo and come back.

<details>
<summary>Check your answers</summary>

| Change | Start again? | Why |
| --- | --- | --- |
| The camera, or its lens | Yes | Every pixel looks somewhere else |
| The size of the window | Yes, `Resize` does it | They are other pixels |
| Max bounces | Yes | Another limit gives another picture |
| Samples in a frame | No | The image counts samples, not frames |
| Exposure, tone curve | No | They work on the mean, after it is taken |
| Another demo and back | Yes, `Resize` comes after `Setup` | The image was given back |

</details>

**And why are there two counts of frames?** `m_accumulatedFrames` goes back to 0, and `m_frameSeed`
never does. What would you see while you drag, if the seed used the first one?

<details>
<summary>Check your answer</summary>

While you drag, every frame starts the sum again. So the count would be 0 in each of them, and all
of them would have the same noise. It would stick to the window like dirt.

</details>

`Record` acts on `m_resetAccumulation` already. But so far only `Resize` sets it. Two new
members help the panel to say how far the sum is:

```cpp
    uint32_t              m_accumulatedSamples = 0;      // samples per pixel in it, for the panel
    float                 m_restartSeconds     = 0.0f;   // when the sum last started, for the panel
```

**Write the rest:**

- The panel is a function above the constructor. It shows how many samples each pixel has, for how
  many seconds the sum has been going on, and how many samples that makes in a second. It has a
  slider from 1 to 16 for each of the two settings, and a button, "Restart". It returns true if the
  sum has to start again. The seconds have to begin again after `Resize`, too, and `Resize` does not
  know what time it is.

  ```cpp
  static bool drawPathTracerPanel(PathTracerSettings& settings, uint32_t samplesPerPixel, float seconds);
  ```

- `Update` calls it. `m_controls.Update` and `drawCameraPanel` also return true if something has
  changed (Chapter 10, section 12).
- `Record` counts the samples as it counts the frames.

And before you make the sliders, **work it out:** what happens with 0 samples in a frame, right
after a restart? And with a million of them?

<details>
<summary>Check your answer</summary>

0 is divided by 0 in every pixel, and that is not a number. With a million, the graphics card is
busy with one frame for minutes. Windows takes it for dead, and resets the driver.

So the sliders keep a typed number between their ends, too (`ImGuiSliderFlags_AlwaysClamp`).
And `Record` refuses a number outside them.

</details>

<details>
<summary>The panel, <code>Update</code> and <code>Record</code></summary>

`PathTracerDemo.cpp` includes `"PillowFort/DebugPanels/DemoPanel.h"` and `<imgui.h>`.

```cpp
// Section 5. Edits the settings and shows the progress. Inside the namespace because it
// names the demo's types; static because only this file calls it. True when a change
// makes the samples summed so far wrong.
static bool drawPathTracerPanel(PathTracerSettings& settings, uint32_t samplesPerPixel, float seconds)
{
    bool restart = false;
    if (debug_panels::beginDemoPanel("Path tracer", debug_panels::DemoPanelSlot::BelowCamera))
    {
        ImGui::Text("Samples per pixel  %u", samplesPerPixel);
        ImGui::Text("Seconds            %.1f", seconds);
        ImGui::Text("Samples per second %.1f", seconds > 0.0f ? static_cast<float>(samplesPerPixel) / seconds : 0.0f);

        // Not a restart: the image counts samples, not frames. Clamped even when typed (Ctrl+click): 0 right
        // after a restart divides 0 by 0, and a large or negative count (the shader's is unsigned) takes so
        // long that Windows resets the graphics driver (Chapter 34 section 6).
        ImGui::SliderInt("Samples per frame", &settings.samplesPerFrame, 1, 16, "%d", ImGuiSliderFlags_AlwaysClamp);

        // Another limit is another picture.
        restart |= ImGui::SliderInt("Max bounces", &settings.maxBounces, 1, 16, "%d", ImGuiSliderFlags_AlwaysClamp);
        restart |= ImGui::Button("Restart");
    }
    ImGui::End();
    return restart;
}
```

```cpp
void PathTracerDemo::Update(const FrameInput& input)
{
    // Input first, then the panels. Anything that moves the camera or changes what a
    // sample means starts the sum again.
    for (const window::Event& event : input.events)
    {
        m_controls.HandleEvent(event);
    }
    bool restart = m_controls.Update(input.deltaSeconds, m_cameraTransform);
    restart |= scene::drawCameraPanel(m_camera, m_controls, m_cameraTransform);
    restart |= drawPathTracerPanel(m_settings, m_accumulatedSamples, input.elapsedSeconds - m_restartSeconds);

    if (restart)
    {
        m_resetAccumulation = true;
    }
    if (m_resetAccumulation)   // from here or from Resize
    {
        m_restartSeconds = input.elapsedSeconds;
    }
}
```

At the top of `Record`:

```cpp
    // Before anything is recorded: whoever has set these numbers, they stay within bounds.
    if (m_settings.samplesPerFrame < 1 || m_settings.samplesPerFrame > 16)
    {
        return InitializationResult::failure("Path tracer samples per frame must be between 1 and 16.");
    }
    if (m_settings.maxBounces < 1 || m_settings.maxBounces > 16)
    {
        return InitializationResult::failure("Path tracer max bounces must be between 1 and 16.");
    }
```

`Record` has come together in many small pieces. This is all of it now. New in it are
`m_accumulatedSamples = 0;` and the line that adds to it:

```cpp
InitializationResult PathTracerDemo::Record(const RecordContext& frame)
{
    // Before anything is recorded: whoever has set these numbers, they stay within bounds.
    if (m_settings.samplesPerFrame < 1 || m_settings.samplesPerFrame > 16)
    {
        return InitializationResult::failure("Path tracer samples per frame must be between 1 and 16.");
    }
    if (m_settings.maxBounces < 1 || m_settings.maxBounces > 16)
    {
        return InitializationResult::failure("Path tracer max bounces must be between 1 and 16.");
    }

    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    const VkExtent2D      extent        = frame.targets.extent;

    // Start the sum again if anything made it wrong.
    if (m_resetAccumulation)
    {
        m_accumulatedFrames  = 0;
        m_accumulatedSamples = 0;
        m_resetAccumulation  = false;
    }

    // The camera, as the matrix that takes a pixel back into the world.
    const float     aspect = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    const glm::mat4 view   = scene::viewMatrix(m_cameraTransform.Matrix());
    const PathTraceParameters parameters{
        .inverseViewProjection = glm::inverse(m_camera.Projection(aspect) * view),
        .cameraPosition        = glm::vec4(m_cameraTransform.translation, 1.0f),
        .accumulatedFrames     = m_accumulatedFrames,
        .frameSeed             = m_frameSeed++,
        .samplesPerFrame       = static_cast<uint32_t>(m_settings.samplesPerFrame),
        .maxBounces            = static_cast<uint32_t>(m_settings.maxBounces),
    };

    // Last frame's dispatch wrote the accumulation image; this one reads it
    // and writes it again.
    computeToComputeBarrier(commandBuffer);

    // The scene target, from last frame's composite read to this frame's writes.
    transitionImage(commandBuffer, frame.targets.colorImage,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // One invocation per pixel.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_spheresPipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipelineLayout,
                            0, 1, &m_set, 0, nullptr);
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT,
                       0, sizeof(parameters), &parameters);
    vkCmdDispatch(commandBuffer, groupCount(extent.width, GROUP_SIZE), groupCount(extent.height, GROUP_SIZE), 1);

    ++m_accumulatedFrames;
    m_accumulatedSamples += parameters.samplesPerFrame;

    // Hand the scene target to the composite pass, which tone-maps it.
    handBackSceneTarget(commandBuffer, frame.targets, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    return InitializationResult::success();
}
```

</details>

<a id="path-tracing-route-a-checkpoint"></a>

### Checkpoint 9: the finished picture

Build, set the curve to **ACES**, and leave the mouse alone.

**Predict:** after 16 samples, are there more white dots on the floor than after one, or fewer?

<details>
<summary>Check your prediction</summary>

More, about fifteen times as many. Every pixel that has found the lamp at least once shows a
dot. But the mean divides this dot by 16, so it is less bright. In the end every pixel has
found the lamp many times, and they all look alike.

| Samples for each pixel | What you see |
| --- | --- |
| 1 to 2 | The balls, and white dots scattered over a dim floor |
| 16 | Many dots; the shadows begin to show, because there are none in them |
| 64 | Dots everywhere but in the shadows, and less bright |
| 256 | Soft shadows, and grain in place of dots; color at the edges of the white ball |
| 1,000 | A little grain is left |

</details>

These two pictures are 1600 × 900 pixels large, after 2 samples and after 1,000:

![The path tracer after two samples per pixel: green, white and red spheres under the white light sphere, all three speckled, the grey-blue floor a dense scatter of bright specks, and the shadows only a darker haze of specks.](images/33-path-2spp.jpg)

![The same view after 1,000 samples per pixel: a soft-edged shadow under each sphere, the floor pale under the light, the white sphere greener on its side toward the green sphere and redder toward the red one, and a fine grain left everywhere.](images/33-path-1000spp.jpg)

Drag: the picture falls back into noise, and gets calm again when you let go. Move the exposure: the
count goes on.

Then try two things, and **predict** each of them:

1. Set **Samples per frame** to 16. How much less noise is in the picture while you drag?
2. Set **Max bounces** to 1, 2, 3, 4, 6 and 16, one after the other, and wait each time. What comes
   in with each step? From where on do you see no difference?

<details>
<summary>What you see</summary>

1. A quarter of what it was. Four times as many samples make half as much noise, and this is 4 · 4.
2. With 1 there are the lamp and the sky, and nothing else: a path ends at its first surface. With 2
   there is what comes straight from the lamp and from the sky. The bottoms of the balls are nearly
   black. With 3 they have five times as much light, and the white ball gets its colors: light that
   has met one other surface. With 4 and 6 there is a little more of both. From there on you see no
   difference. The few paths that are left bring hardly anything.

</details>

That is route A, complete. The next page makes the same picture out of triangles, and compares it
with this one.

---

Next in this chapter: [Parts 2 and 3 — Route B, then speed and debugging](PathTracingRayQuery.md).
