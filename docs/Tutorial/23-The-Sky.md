# 23 — The Sky

**Goal:** a sky stands behind the scene in every 3D demo. It follows the sun, or it is a
picture that a USD file brings along. One setting chooses it for all of them. **Part 1**
(sections 1–8) makes it behind the cubes. **Part 2** (sections 9–11) takes it to the other
demos.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| [1, end of section 1](#sky-direction-checkpoint) | A triangle behind everything, and a direction for each pixel | Every direction in a color of its own, and then a first sky |
| 2, end of section 2 | From a place on a cube to its direction | A room with tiled walls that never come closer |
| 3, end of section 3 | A cube image, and a compute shader that fills it | The colors of checkpoint 1, out of the cube |
| 4, end of section 4 | A flat picture of everything around you | The same colors once more, by a third road |
| 5, end of section 5 | Names, painted onto the sky | Six labels, and what a mistake does to them |
| 6, in section 6 | A sky out of the direction of the sun | Daylight |
| 7, end of section 6 | The sun itself | A small white disk, once you know how to look at it |
| 8, end of section 7 | When the cube is filled, and what has to wait for it | A day in twenty seconds |
| [9, end of section 8](#sky-cubes-checkpoint) | One setting for the whole engine | Off, a sunny sky, or a picture |
| 10, end of section 9 | The sky in three more demos | A sunset that you drag |
| 11, in section 10 | The picture of a dome light | A color that you have predicted to the byte |
| 12, end of section 10 | The sky after the deferred path | The same sky on both paths |

**ROADMAP:** step 21+. The engine gets a sky, and five demos show it. It is no demo of its own.

**Module:** a class `Sky` in `Source/PillowFort/VulkanGraphics/` (`pf::vulkan_graphics`), of
which each 3D demo owns one, and beside it `SkySettings`, of which the engine has one. The
shaders are in `Shaders/Sky/`, with `CubeMap.glsl` and `SkyTypes.h` in `Shaders/Include/`.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter) lists what is taught here: from a pixel back to its
direction (section 1), the faces of a cube map (section 2), latitude and longitude (section
4), a flat label on a ball (section 5), and how bright a disk has to be to bring a given
amount of light (section 6).

**Prerequisites:** Chapter 22, built and running. Its deferred path matters in section 10
only. From earlier chapters:

- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer): the three questions behind a barrier, and that its first half
  reaches back into the frame before.
- Chapter 8, sections [4](08-Resources-And-Descriptors.md#4-getting-the-offscreen-image-to-the-screen), [5](08-Resources-And-Descriptors.md#5-push-constants-the-imgui-slider-path) and [6](08-Resources-And-Descriptors.md#6-descriptor-sets): the sRGB curve, push constants and descriptor sets.
- Chapter 10, sections [1](10-Cameras-And-Depth.md#1-four-spaces-and-the-one-you-already-know), [2](10-Cameras-And-Depth.md#2-the-projection-built-by-hand), [4](10-Cameras-And-Depth.md#4-where-the-camera-is-the-view-matrix) and [9](10-Cameras-And-Depth.md#9-the-depth-buffer): points and directions, the
  projection and its divide by `w`, the view matrix, and the depth buffer.
- [Chapter 12, section 5](12-Scene-Graph.md#5-the-camera-becomes-a-node): the columns of a matrix are its axes, and the cross product.
- [Chapter 15, section 5](15-Materials-And-Textures.md#5-textures-on-the-gpu): `fwidth`, how much a value changes from pixel to pixel.
- Chapter 16, sections [2](16-Lights.md#2-light-units-and-lights-as-scene-data), [3](16-Lights.md#3-importing-usdlux), [5](16-Lights.md#5-forward-shading-one-loop-over-the-lights) and [6](16-Lights.md#6-exposure-and-the-tone-curve): radiance, irradiance and solid
  angles, the picture of a dome light, `smoothstep`, and the exposure.
- [Chapter 17, section 3](17-Shadows.md#3-the-shadow-image): an image with layers.
- Chapter 18, sections [2](18-Anti-Aliasing.md#2-how-msaa-works) and [5](18-Anti-Aliasing.md#5-resolving-under-dynamic-rendering): what MSAA stores, and what a resolve does.
- Chapter 20, sections [2](20-Compute-Fundamentals.md#2-the-compute-pipeline) to [5](20-Compute-Fundamentals.md#5-barriers-between-dispatches): `createComputePipeline`, `groupCount`, storage
  images, `createDescriptorSets`, and barriers around a dispatch.
- For sections 9 and 10 only: Chapter 21, sections [5](21-GPU-Particles.md#5-drawing-the-particles) and [8](21-GPU-Particles.md#8-gpu-timing-with-timestamps): a second rendering
  scope after the scene pass, and the timestamps of the particles.

Sections 1, 2, 3 and 8 add files, so rerun `GenerateProjects.bat` there.

---

## What you are actually writing

```text
 the demo's Record
   Sky::Update          fills the sky's cube: compute, so outside of any rendering scope
   beginScenePass
     the scene's own draws
     Sky::Draw          the sky, behind all of them
   endScenePass
```

> **Jump:** every image so far was looked up by a place on it, a pixel or a texture
> coordinate. A sky is looked up by a **direction**. This whole chapter turns one into the
> other: a pixel into the direction in which it looks (section 1), a place on a cube into
> its direction (section 2), a direction into a place on a flat picture (section 4). When
> something is wrong with a sky, ask first which of these three it is.

<details>
<summary>The files of this chapter, and where each is written</summary>

| File | What is in it | Section |
| --- | --- | --- |
| `Shaders/Include/SkyTypes.h` | what the shaders get as push constants | 1, 3 |
| `Shaders/Include/CubeMap.glsl` | from a place on a cube to its direction, and from a direction to a place on a flat picture | 2, 4 |
| `Shaders/Sky/Sky.vert.glsl`, `Sky.frag.glsl` | the sky behind everything, and the sun | 1, 6, 7 |
| `Shaders/Sky/SkyBake.comp.glsl` | fills the cube | 3, 4, 6, 8 |
| `VulkanGraphics/Sky.h`, `Sky.cpp` | the class; the header stands whole in appendix B | 1, 3–8, 10 |
| `VulkanGraphics/SkySettings.h`, `SkySettings.cpp` | which sky, and its panel | 8 |
| `VulkanGraphics/VulkanRenderer`, `Demos/Demo.h`, `SandboxGame/Main.cpp` | the way of the setting to the demo | 8 |
| `Demos/Cubes`, `Meshes`, `SceneGraph`, `Particles` | one `Sky` each | 1, 7–9 |
| `Scene/Light.h`, `Scene/Scene`, `UsdImport/UsdImport.cpp` | the picture of a dome light, kept | 4, 10 |
| `Demos/UsdViewer` | that picture in the sky, and the deferred path | 10 |
| `Assets/Scenes/SkyTest.usda` | a sky of which you know every color; it is there already | 10, appendix A |

</details>

---

<a id="sky-behind-the-cubes"></a>

# Part 1 — A sky behind the cubes (sections 1–8)

## 1. What a sky is: light that arrives from a direction

Walk ten metres across a field. The tree beside you moves past you, and the clouds do not.

**Work it out:** a mountain is 10 km away, and you walk 10 m to the side. Your picture is
100° wide and has 1280 pixels. By how many of them does the mountain move?

<details>
<summary>Check your answer</summary>

By atan(10 / 10,000) = 0.057°. A degree has 12.8 pixels, so that is 0.7 of a pixel. And the
sky is farther away than any mountain.

</details>

So in a picture the sky is infinitely far away. What you see of it depends on the
*direction* in which you look, and never on the place where you stand. In Chapter 16's words
it is radiance, and there is one for each direction. A sky is nothing more than that.

### A direction for each pixel

So every pixel has to know the direction in which it looks. Chapter 10's two matrices took a
point of the world to a pixel. You need the way back, and that is the inverse of both
together: `clipToWorld`. It takes a pixel to a point of the world. And if your eye is at the
origin, a point *is* a direction.

**Work it out:**

1. Behind one pixel lie many points, one after the other on a line that starts in your eye.
   Does it matter which of them you get?
2. The view matrix turns the world, and it moves it. Which of the two must the sky not know about?
3. A square picture has a field of view of 90°. In which direction does its upper right
   corner look, in the space of the camera?

<details>
<summary>Check your answers</summary>

1. No. They all lie in the same direction. This chapter takes the one at depth 0, on the
   near plane. (The far plane may be a million metres away. Its point comes out of the
   difference of two numbers that are nearly the same, and 32 bits are too few for that.)
2. The move. If it stays in, the sky slides when you walk. Without it your eye is at the origin.
3. As far to the right as forward, and as far up as forward: (1, 1, −1), because you look
   along −Z. With a length of 1 that is (0.58, 0.58, −0.58).

</details>

### Behind everything

The cubes are drawn first and the sky after them, with one triangle that covers the whole
screen. It may only be seen where there is no cube.

**Work it out:** how can the graphics card know where nothing was drawn? At which depth do
you put the triangle, and with which comparison? And should it write its depth?

<details>
<summary>Check your answer</summary>

Where nothing was drawn, the depth buffer still holds 1.0, the value to which it was cleared
(Chapter 10, section 9). So the triangle lies at a depth of exactly 1.0. `LESS`, which the
cubes use, would fail there: 1 is not less than 1. `LESS_OR_EQUAL` passes, and fails
wherever a cube has written something smaller.

It writes nothing. It could only write the 1.0 that stands there already.

</details>

### What the shaders get

The matrix reaches the vertex shader as a push constant. The struct for both languages goes
into a header of its own, `Shaders/Include/SkyTypes.h`. Its two other fields are for the sun
and stay at zero until section 6:

```c
/* Shaders/Include/SkyTypes.h - Chapter 23: the sky's push constants, in both languages. GLSL and C++
   both include it as "SkyTypes.h": Shaders/Include is on both include paths. */
#ifndef PF_SKY_TYPES_H
#define PF_SKY_TYPES_H

#include "SharedShaderTypes.h"   /* vec4, mat3, mat4, uint */

#ifdef __cplusplus
    namespace pf::shared {
#endif

/* The draw's push constants (std430). */
struct SkyDrawParameters
{
    mat4 clipToWorld;            /*  0  from a pixel back to a point of the world, seen from the eye */
    vec4 toSun;                  /* 64  xyz: toward the sun; w: cos of the disk's angular radius, 2 = no disk */
    vec4 sunRadiance;            /* 80  rgb: the disk's radiance, exposure included; w unused */
};                               /* 96 */

#ifdef __cplusplus
    static_assert(sizeof(SkyDrawParameters) == 96, "SkyDrawParameters layout drifted.");
    }
#endif

#endif
```

### The class, for a start

It begins small and grows with each section. `Sky.h`:

```cpp
// Source/PillowFort/VulkanGraphics/Sky.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/SceneTargets.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include "SkyTypes.h"   // what the shaders get, in both languages

#include <glm/glm.hpp>
#include <vulkan/vulkan.h>
#include <vma/vk_mem_alloc.h>

namespace pf::vulkan_graphics {

// The sky behind a 3D scene. A demo owns one: Initialize in Setup, Shutdown in Teardown, and Draw at the
// end of the scene pass.
class Sky
{
public:
    Sky() = default;
    Sky(const Sky&) = delete;
    Sky& operator=(const Sky&) = delete;

    // `formats` are those of the scene pass, so the pipeline fits into it at any sample count.
    InitializationResult Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                    const SceneFormats& formats);
    void Shutdown();   // device idle first; safe after a partial Initialize

    // Inside the scene pass, after everything solid: the sky, wherever nothing was drawn.
    void Draw(VkCommandBuffer commandBuffer, const glm::mat4& view, const glm::mat4& projection) const;

private:
    InitializationResult CreatePipelines();

    VulkanContext   m_context;                          // copies of borrowed handles
    VkPipelineCache m_pipelineCache = VK_NULL_HANDLE;   // borrowed
    SceneFormats    m_formats;

    VkPipelineLayout m_drawLayout   = VK_NULL_HANDLE;
    VkPipeline       m_drawPipeline = VK_NULL_HANDLE;
};

} // namespace pf::vulkan_graphics
```

and the beginning of `Sky.cpp`, with everything that the later sections need as well. After
it comes `namespace pf::vulkan_graphics`, as in the header.

```cpp
// Source/PillowFort/VulkanGraphics/Sky.cpp
#include "PillowFort/VulkanGraphics/Sky.h"

#include "PillowFort/ErrorReporting/Log.h"
#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

#include <glm/gtc/constants.hpp>
#include <glm/gtc/packing.hpp>   // packHalf1x16

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
```

<a id="ch23-sky-direction"></a>

### Attempt CH23-sky-direction: the direction in which a pixel looks

Two pieces that belong together.

**`Shaders/Sky/Sky.vert.glsl`.** Three vertices without a vertex buffer, Chapter 8's
triangle that covers the screen. `SkyDrawParameters` are its push constants. For each corner
it gives out

- `viewDirection`, at location 0: the direction in the world in which this corner looks,
- and the position, at the depth that you have found above.

**`Sky::Draw`.** It gets the view and the projection matrix of the demo. It makes
`clipToWorld` out of them, binds the pipeline, pushes the constants for both stages and
draws the three vertices.

**Acceptance:** Checkpoint 1.

**Transfer:** you work out three directions, and the rasterizer blends them over the
triangle. Why is the result right for every pixel in between? And what goes wrong if you
normalize already in the vertex shader?

<details>
<summary>Hint 1: a view matrix that does not move</summary>

`glm::mat3(view)` is its upper left 3 × 3, and that only turns. `glm::mat4` of it is a
matrix again, with no move in it.

</details>

<details>
<summary>Hint 2: the order</summary>

To the screen it is `projection * view * point`. So the way back is
`glm::inverse(projection * view)`.

</details>

<details>
<summary>Hint 3: a point has a w</summary>

Multiply `(x, y, 0, 1)` by the matrix, and divide the result by its `w`. The position that
you give out has nothing to do with this point. Its depth comes out of `z / w`.

</details>

<details>
<summary>Worked solution: <code>Sky.vert.glsl</code> and <code>Sky::Draw</code></summary>

```glsl
// Shaders/Sky/Sky.vert.glsl - Chapter 23: Chapter 08's full-screen triangle, pushed to the far plane, with
// each corner's view direction for the fragment shader.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "SkyTypes.h"   // SkyDrawParameters

layout(push_constant) uniform DrawBlock
{
    SkyDrawParameters draw;
};

layout(location = 0) out vec3 viewDirection;   // world space, not unit length: the fragment shader normalizes

void main()
{
    // vertexIndex 0 -> (-1,-1), 1 -> (3,-1), 2 -> (-1,3): one triangle that covers the screen.
    vec2 uv   = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    vec2 clip = uv * 2.0 - 1.0;

    // Section 1: un-project the corner. Every depth along its ray lands on the same pixel; depth 0, the
    // near plane, keeps the numbers well-behaved however far away the far plane is.
    vec4 point    = draw.clipToWorld * vec4(clip, 0.0, 1.0);
    viewDirection = point.xyz / point.w;   // the camera sits at the origin of this space

    // z = w = 1: depth 1.0, exactly what the depth buffer was cleared to. LESS_OR_EQUAL passes only
    // where nothing nearer was drawn (section 1).
    gl_Position = vec4(clip, 1.0, 1.0);
}
```

```cpp
void Sky::Draw(VkCommandBuffer commandBuffer, const glm::mat4& view, const glm::mat4& projection) const
{
    // Section 1: only which way the camera faces matters, so the view loses its translation -
    // mat3(view) keeps the rotation, and mat4 of that puts back a zero translation.
    shared::SkyDrawParameters draw{};
    draw.clipToWorld = glm::inverse(projection * glm::mat4(glm::mat3(view)));

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_drawPipeline);
    vkCmdPushConstants(commandBuffer, m_drawLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(draw), &draw);
    vkCmdDraw(commandBuffer, 3, 1, 0, 0);   // the full-screen triangle
}
```

**The transfer.** The three points lie on the near plane, and that is parallel to the
picture. So half way on the screen is half way on the plane, and the blended point is the
one behind the pixel. If you normalize too early, the three no longer lie on a plane. In the
square picture of 90° the middle pixel would look 24° past what is in front of you.

</details>

### The rest of the class

The pipeline has the depth settings that you have found, and the formats and the number of
samples of the scene pass:

```cpp
InitializationResult Sky::CreatePipelines()
{
    // For now, the draw alone: no descriptor set yet, and SkyDrawParameters as push constants. The vertex
    // shader reads the matrix; from section 6 the fragment shader reads the sun.
    const VkPushConstantRange drawRange{
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        .offset     = 0,
        .size       = sizeof(shared::SkyDrawParameters),
    };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &drawRange,
    };
    VkPipelineLayout drawLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.device, &layoutInfo, nullptr, &drawLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the sky's draw.");
    }
    m_drawLayout = drawLayout;

    // Section 1: tested against the depth the scene drew, never written; LESS_OR_EQUAL, because the sky
    // sits exactly at the depth buffer's clear value, 1.0. The scene pass's formats and sample count.
    const GraphicsPipelineDesc desc{
        .vertexShader   = "Sky/Sky.vert.spv",
        .fragmentShader = "Sky/Sky.frag.spv",
        .colorFormats   = { &m_formats.color, 1 },
        .depthFormat    = m_formats.depth,
        .depthTest      = true,
        .depthWrite     = false,
        .depthCompare   = VK_COMPARE_OP_LESS_OR_EQUAL,
        .layout         = m_drawLayout,
        .samples        = m_formats.samples,
    };
    m_drawPipeline = createGraphicsPipeline(m_context.device, m_pipelineCache, desc);
    if (m_drawPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the sky's draw pipeline failed.");
    }
    return InitializationResult::success();
}
```

**Write `Initialize` and `Shutdown`.** The first keeps what it gets and makes the pipeline.
The second takes everything back, and does no harm if `Initialize` never ran.

<details>
<summary>Both functions</summary>

```cpp
InitializationResult Sky::Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                     const SceneFormats& formats)
{
    m_context       = context;
    m_pipelineCache = pipelineCache;
    m_formats       = formats;
    return CreatePipelines();   // for now, the draw pipeline alone
}
```

```cpp
void Sky::Shutdown()
{
    if (m_context.device == VK_NULL_HANDLE) { return; }   // Initialize never ran
    vkDestroyPipeline(m_context.device, m_drawPipeline, nullptr);
    vkDestroyPipelineLayout(m_context.device, m_drawLayout, nullptr);
    m_drawPipeline = VK_NULL_HANDLE;
    m_drawLayout   = VK_NULL_HANDLE;
    m_context      = {};
}
```

</details>

The fragment shader is short. It turns the direction into a color, 0.5 + 0.5 · **d**, as
Chapter 11 did with normals:

```glsl
// Shaders/Sky/Sky.frag.glsl - for now: the view direction as a color.
#version 450

layout(location = 0) in  vec3 viewDirection;
layout(location = 0) out vec4 outColor;

void main()
{
    outColor = vec4(0.5 + 0.5 * normalize(viewDirection), 1.0);   // each axis its own color
}
```

### Behind the cubes

Part 1 works in the Cubes demo, because there is nothing in it that could get in the way.
**Write it:** the demo owns a `Sky`, `m_sky`, as it owns its `m_frameBindings`. It is made
at the end of `Setup`, drawn after the last cube, and given back at the start of `Teardown`.

<details>
<summary>The four lines</summary>

`CubesDemo.h` includes `"PillowFort/VulkanGraphics/Sky.h"`, and has a new member:

```cpp
    vulkan_graphics::Sky           m_sky;                           // Chapter 23
```

In `Setup`, before the last `return`:

```cpp
    if (auto result = m_sky.Initialize(m_context.vulkan, m_context.pipelineCache, m_context.formats); !result)
    {
        return result;   // Chapter 23
    }
```

In `Record`, after the two loops and before `endScenePass`:

```cpp
    m_sky.Draw(commandBuffer, frameData.view, frameData.projection);   // Chapter 23: after everything opaque
```

And first in `Teardown`:

```cpp
    m_sky.Shutdown();   // Chapter 23
```

</details>

<a id="sky-direction-checkpoint"></a>

### Checkpoint 1: every direction has its color

Red says how far a direction points to +X, green how far to +Y, and blue how far to +Z.
**Predict:** which color is straight above you? Which one lies along −Z, and which along −X?

<details>
<summary>Check your prediction</summary>

(0.5, 1, 0.5), a pale green. (0.5, 0.5, 0), an olive. (0, 0.5, 0.5), a teal.

</details>

Run `GenerateProjects.bat`, build, and open **Cubes**. The starting camera looks down,
towards −Z and a little to −X. So the picture is green at the top and a dark pink at the
bottom, teal at the left edge and ochre at the right one. The cubes stand in front of it.

- Turn round the field. The colors stay with the *world*, and not with the screen.
- Choose **Fly** in the Camera panel, and move without turning. **What do the colors do?**
- Untick **Depth test** in the panel of the demo. **What do you see, and why?**

<details>
<summary>What you see</summary>

Nothing moves in the sky when you only move.

Without the depth test there is not one cube left. The cubes have written no depth, so the
buffer holds 1.0 everywhere, and the sky passes everywhere. It relies on the scene to write
its depth.

</details>

If the colors stick to the screen when you turn, the rotation is missing from `clipToWorld`.
If they slide when you fly, the move is still in it.

### A first sky, and why it is not enough

Now make a sky of it. **Write it**, in place of the shader's last line: straight up (0.05,
0.15, 0.4), at the horizon (0.45, 0.55, 0.65), and below it a ground of (0.12, 0.10, 0.08).
Which number of a direction says how high it points?

<details>
<summary>Two colors and a ground</summary>

`direction.y`: 1 is straight up, 0 the horizon, and below that it is negative.

```glsl
    // For now: a sky of two colors, and a ground.
    vec3 direction = normalize(viewDirection);
    vec3 sky       = mix(vec3(0.45, 0.55, 0.65), vec3(0.05, 0.15, 0.40), max(direction.y, 0.0));
    outColor       = vec4(direction.y < 0.0 ? vec3(0.12, 0.10, 0.08) : sky, 1.0);
```

</details>

Build it, and turn the camera up. That is a sky, by three lines.

**Work it out:** then why is the chapter not over? Think of a photograph of a sky, of a
formula with a hundred lines, and of a floor that wants to know how much light comes to it
from all sides.

<details>
<summary>Check your answer</summary>

A photograph has no formula. A long formula would run for every pixel in every frame,
although the sky hardly ever changes. And the floor would have to ask for the sky in
hundreds of directions, for each pixel of it (Chapter 24).

So the sky has to be worked out *once* and then stored: one color for each direction.

</details>

---

## 2. Cube maps: six faces, one direction

How do you store something for each direction? A picture has rows and columns, and a
direction has neither. So put a cube around you, with a picture on each of its six faces. A
direction starts in the middle and hits one face in one place. That is a **cube map**.

When a shader *reads* it, it gives a direction, and the graphics card finds the face and the
texel. But when you *write* it, you stand at a texel and have to know its direction. For
that you need to know which face is which, and how the picture lies on it.

**Which face?** The largest of the three numbers decides, whatever its sign. (3, 1, 2)
points mostly to +X.

**Where on it?** Divide the other two by the largest: 1/3 and 2/3. Each is now between −1
and 1, from one edge of the face to the other. Which of them counts across and which one
down, and in which direction, is laid down by Vulkan. The six faces are the six layers of
the image, in this order:

| Layer | Face | Centre | Right (column grows) | Down (row grows) |
| --- | --- | --- | --- | --- |
| 0 | +X | (1, 0, 0) | −Z | −Y |
| 1 | −X | (−1, 0, 0) | +Z | −Y |
| 2 | +Y | (0, 1, 0) | +X | +Z |
| 3 | −Y | (0, −1, 0) | +X | −Z |
| 4 | +Z | (0, 0, 1) | +X | −Y |
| 5 | −Z | (0, 0, −1) | −X | −Y |

![The cube map unfolded flat, each face as its image is stored: +Y (layer 2) above +Z, the row -X (1), +Z (4), +X (0), -Z (5), and -Y (3) below +Z. Arrows on each face give its right and down: +Y right +X and down +Z, -Y right +X and down -Z, and the four in the row all down -Y, with right +Z, +X, -Z and -X in turn.](images/cube-map-faces-unfolded.svg)

**Work it out:** where does (0.2, 0.5, −0.8) land? Which layer is it, and where on it, from
0 to 1 across and down? Which texel is that, if a face has 512 × 512?

<details>
<summary>Check your answer</summary>

−0.8 is the largest, so it is layer 5, −Z. Its right is −X and its down is −Y. Across that
makes −0.2 / 0.8 = −0.25, and down −0.5 / 0.8 = −0.625. From −1 … 1 to 0 … 1 it is (0.375,
0.1875), and the texel is (192, 96).

</details>

**Work it out:** you stand in the cube, upright, and look along −Z. On which side of you is
+X? And on which side of the stored picture is it?

<details>
<summary>Check your answer</summary>

On your right. (Forward × up is right, and −Z × +Y = +X.) But the columns of this face grow
towards −X. So in the picture +X is on the *left*: it is a mirror image.

It is the same for all six. They are stored as somebody sees them who stands *outside* of
the cube. As long as you write and read by direction, nobody notices. It matters when you
fill a face with a photograph, or with a normal camera. Then this face comes out mirrored.

</details>

### From a texel to its direction

The table, as data for the shaders, in `Shaders/Include/CubeMap.glsl`:

```glsl
// Shaders/Include/CubeMap.glsl - Chapter 23: where a cube face's texel, or a place on a flat picture of
// everything around you, points. Any shader that writes or reads the sky's cube by direction includes it.
#ifndef PF_CUBE_MAP_GLSL
#define PF_CUBE_MAP_GLSL

// Vulkan's cube faces, in layer order +X, -X, +Y, -Y, +Z, -Z (section 2's table). For each face: the
// direction through its centre, and the directions its columns (right) and rows (down) run in.
const vec3 CUBE_FACE_CENTRE[6] = vec3[](vec3( 1, 0, 0), vec3(-1, 0, 0), vec3(0, 1, 0),
                                        vec3( 0,-1, 0), vec3( 0, 0, 1), vec3(0, 0,-1));
const vec3 CUBE_FACE_RIGHT[6]  = vec3[](vec3( 0, 0,-1), vec3( 0, 0, 1), vec3(1, 0, 0),
                                        vec3( 1, 0, 0), vec3( 1, 0, 0), vec3(-1, 0, 0));
const vec3 CUBE_FACE_DOWN[6]   = vec3[](vec3( 0,-1, 0), vec3( 0,-1, 0), vec3(0, 0, 1),
                                        vec3( 0, 0,-1), vec3( 0,-1, 0), vec3(0,-1, 0));

#endif
```

<a id="ch23-cube-texel"></a>

### Attempt CH23-cube-texel: a place on a cube, as a direction

Write this function, below the table and above `#endif`:

```glsl
// The unit world direction through point uv of a face: uv runs 0 to 1, x to the right, y down the rows.
vec3 cubeTexelDirection(uint face, vec2 uv);
```

- In the middle of a face, at (0.5, 0.5), the direction is the face's centre.
- At (1, 0.5) you are at its right edge, and there the direction is centre plus right.
- What comes back is 1 long.

**Acceptance:** Checkpoint 2. And by hand: face 5 with (0.375, 0.1875) has to give (0.2,
0.5, −0.8) again, at a length of 1.

**Transfer:** all texels of a face are equally large in the picture. Seen from the middle of
the cube, does one in a corner cover as much of your surroundings as one in the middle of
the face?

<details>
<summary>Hint 1: from 0 … 1 to −1 … 1</summary>

The cube reaches from −1 to 1, and its middle is at 0. uv runs from 0 to 1.

</details>

<details>
<summary>Hint 2: three steps</summary>

Start at the centre of the face. Go so far along its right, and so far along its down. The
table has all three as vectors.

</details>

<details>
<summary>Hint 3: the numbers of the example</summary>

(0.375, 0.1875) becomes (−0.25, −0.625). And (0, 0, −1) − 0.25 · (−1, 0, 0) − 0.625 · (0,
−1, 0) = (0.25, 0.625, −1).

</details>

<details>
<summary>Worked solution: <code>cubeTexelDirection</code></summary>

```glsl
// The unit world direction through point uv of a face: uv runs 0 to 1, x to the right, y down the rows.
vec3 cubeTexelDirection(uint face, vec2 uv)
{
    vec2 p = 2.0 * uv - 1.0;   // -1 to 1 across the face
    return normalize(CUBE_FACE_CENTRE[face] + p.x * CUBE_FACE_RIGHT[face] + p.y * CUBE_FACE_DOWN[face]);
}
```

(0.25, 0.625, −1) is (0.2, 0.5, −0.8) times 1.25. Normalizing takes that away.

**The transfer.** No. The corner is √3 times as far away, and you look at it aslant. It
covers only about a fifth as much. Chapter 24 has to know that when it adds up all the light
of a sky.

</details>

### Checkpoint 2: a room

Nothing is stored yet. But you can look at the six faces all the same. This fragment shader
finds the face for each pixel, as the graphics card will do it from the next section on, and
paints tiles onto it. It is for this checkpoint only:

```glsl
// Shaders/Sky/Sky.frag.glsl - for now: a room with six tiled walls.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "CubeMap.glsl"

layout(location = 0) in  vec3 viewDirection;
layout(location = 0) out vec4 outColor;

void main()
{
    vec3 direction = normalize(viewDirection);

    // The face that this direction hits, and the place on it.
    uint face = 0u;
    for (uint i = 1u; i < 6u; ++i)
    {
        if (dot(direction, CUBE_FACE_CENTRE[i]) > dot(direction, CUBE_FACE_CENTRE[face])) { face = i; }
    }
    vec2 place = vec2(dot(direction, CUBE_FACE_RIGHT[face]), dot(direction, CUBE_FACE_DOWN[face]));
    vec2 uv    = 0.5 + 0.5 * place / dot(direction, CUBE_FACE_CENTRE[face]);

    // 8 x 8 tiles. Red grows along the face's right, green along its down.
    float tile = mod(floor(8.0 * uv.x) + floor(8.0 * uv.y), 2.0);
    outColor   = vec4(uv * (0.4 + 0.6 * tile), 0.1 * float(face), 1.0);

    // Your function goes the way back. Where it comes out somewhere else, the wall is white.
    if (distance(cubeTexelDirection(face, uv), direction) > 0.001) { outColor = vec4(1.0); }
}
```

**Work it out** before you run it: the shader takes the face whose *centre* has the largest
dot product with the direction. Why is that the same as "the largest of the three numbers"?

<details>
<summary>Check your answer</summary>

The dot product with (0, 0, −1) is −z. So the six products are x, −x, y, −y, z and −z. The
largest of them belongs to the number that is largest without its sign.

</details>

Run `GenerateProjects.bat`, build, and open **Cubes**.

- You stand in a room with tiled walls. Fly towards one of them. It never comes closer.
- **If the walls are white**, your function does not find the direction again in which the
  pixel looks. Look at the step from 0 … 1 to −1 … 1, and at the length.
- The wall in front of the starting camera is −Z. Red grows along its right. **On which side
  of you is it red, and why?**
- **What can this test not find?**

<details>
<summary>Check your answers</summary>

On your left. The right of this picture is −X, and −X is on your left. That is the mirror
image from above.

It cannot find a wrong number in the table. The shader uses the table for the way there
*and* for the way back, so the mistake is made and undone. The next checkpoint compares with
the colors of checkpoint 1, and those know nothing of a table.

</details>

---

## 3. The cube on the GPU

To work something out once and to store it is called **baking**. So the shader that fills
the cube is the *bake*.

The cube is one image with six square layers, in the order of the table. Three things about
it are new or worth a thought:

- **`VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT`.** Without this flag six layers are only a list.
  With it, the image can have a view of the type `CUBE`.
- **One view for both sides.** To the shader that reads, it is a `samplerCube`, which takes
  a direction. To the shader that writes, it is an `imageCube`, which takes a texel, with
  the face as the third number.
- **Half floats**, `R16G16B16A16_SFLOAT`, as for the scene. A sky is light, and light may be
  brighter than 1.

**Work it out:** a face covers 90°, and here it is 512 texels wide. Your window is 720
pixels high and shows 60°. How many texels has the cube for a degree, and how many pixels
has the window? What will that look like? And how much memory is it, with 8 bytes for a
texel?

<details>
<summary>Check your answers</summary>

About 5.7 texels, and 12 pixels. (In the middle of a face, where the texels are widest, it
is 4.5.) So a texel is stretched over two or three pixels. A smooth sky does not mind. A
photograph full of detail would like 1024.

6 · 512 · 512 · 8 bytes = 12 MB, and with 1024 it is 48 MB.

</details>

### The image

**Write `CreateCube`.** You have made an image with layers in Chapter 17, by hand and with
VMA. This one has to be made by hand, too: Chapter 20's `createStorageImage` knows only one
layer, and leaves it in `GENERAL`.

- The compute shader writes it, and the fragment shader samples it.
- The view is of the type `CUBE` and has all six layers.
- Put the image into `SHADER_READ_ONLY_OPTIMAL` right away, with one `immediateSubmit`, for
  fragment and compute shaders. For now that looks useless, because the cube is filled at
  once. But soon the sky can be off, and then nobody fills it. A later chapter's shader may
  still have the cube in its descriptor set and only not look at it, and the validation
  layer checks the layout of *every* image that a shader could read, even behind an `if`.
  **So an image that a set names is readable from the start.** What is in it before the
  first filling means nothing.
- A linear sampler that clamps. At the edge of a face it filters into the next one by itself.

Its size stands in `SkyTypes.h`, where both languages see it. The other names are for the
shader that you write soon. Below `#include "SharedShaderTypes.h"`:

```c
#define SKY_FACE_SIZE       512  /* texels along each side of each of the cube's six faces */
#define SKY_BAKE_GROUP_SIZE 8    /* the bake's local_size_x and _y, and the C++ side's groupCount divisor */

/* SkyBakeParameters::mode. The values are SkyMode's (SkySettings.h); Off never bakes. */
#define SKY_MODE_SUN_SKY     1u
#define SKY_MODE_ENVIRONMENT 2u
```

In `Sky.h`, right below `private:`, stand the functions of this section, and further down
the members of the cube:

```cpp
    InitializationResult CreateCube();                  // section 3
    InitializationResult CreateDescriptors();           // section 3
```

```cpp
    // Section 3: the cube.
    VkImage       m_cube           = VK_NULL_HANDLE;
    VmaAllocation m_cubeAllocation = VK_NULL_HANDLE;
    VkImageView   m_cubeView       = VK_NULL_HANDLE;   // CUBE: the bake writes it, the draw samples it
    VkSampler     m_cubeSampler    = VK_NULL_HANDLE;
```

<details>
<summary><code>CreateCube</code></summary>

```cpp
InitializationResult Sky::CreateCube()
{
    // Six square layers, and permission to view them as a cube. STORAGE: the bake writes it.
    // SAMPLED: the draw, and later chapters, read it by direction.
    const VkImageCreateInfo imageInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .flags         = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = VK_FORMAT_R16G16B16A16_SFLOAT,   // HDR, like the scene target
        .extent        = { SKY_FACE_SIZE, SKY_FACE_SIZE, 1 },
        .mipLevels     = 1,
        .arrayLayers   = 6,                               // one per face, in Vulkan's order
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocationInfo{ .usage = VMA_MEMORY_USAGE_AUTO };
    if (vmaCreateImage(m_context.allocator, &imageInfo, &allocationInfo, &m_cube, &m_cubeAllocation, nullptr) !=
        VK_SUCCESS)
    {
        return InitializationResult::failure("vmaCreateImage failed for the sky's cube.");
    }

    // A CUBE view of all six layers. Sampled, it is a samplerCube: the sampler picks the face from the
    // direction. As a storage image it is an imageCube, written texel by texel with the face as the
    // third coordinate - the same view serves the bake and the draw.
    const VkImageViewCreateInfo viewInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = m_cube,
        .viewType         = VK_IMAGE_VIEW_TYPE_CUBE,
        .format           = imageInfo.format,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 6 },
    };
    VkImageView cubeView = VK_NULL_HANDLE;
    if (vkCreateImageView(m_context.device, &viewInfo, nullptr, &cubeView) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateImageView failed for the sky's cube.");
    }
    m_cubeView = cubeView;

    // Readable from the start. A later chapter's set may name the cube while the sky is off and nothing
    // has been baked, and validation checks the layout of every image a pipeline's sets name, even on a
    // branch the shader never takes. Until the first bake the contents mean nothing - a reader samples
    // the cube only while the sky is on - but the layout must already be the one its descriptor names.
    const InitializationResult transitioned = immediateSubmit(m_context, [&](VkCommandBuffer commandBuffer) {
        transitionImage(commandBuffer, m_cube,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                        VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    });
    if (!transitioned) { return transitioned; }

    // Linear filtering, one level. A cube's faces are filtered across their edges automatically, so Vulkan
    // ignores the address modes of a cube's sampler.
    VkSamplerCreateInfo samplerInfo{
        .sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter    = VK_FILTER_LINEAR,
        .minFilter    = VK_FILTER_LINEAR,
        .mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .maxLod       = 0.0f,
    };
    VkSampler cubeSampler = VK_NULL_HANDLE;
    if (vkCreateSampler(m_context.device, &samplerInfo, nullptr, &cubeSampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateSampler failed for the sky's cube.");
    }
    m_cubeSampler = cubeSampler;
    return InitializationResult::success();
}
```

</details>

**Run it here once.** In `Initialize`, put this above the `return`:

```cpp
    if (auto result = CreateCube(); !result) { return result; }   // section 3
```

And in `Shutdown`, below its first line, give back the sampler, the view and the image. Then
build, and open **Cubes**. You still stand in the tiled room, because nobody looks into the
cube yet. Choose another demo and come back. Validation has nothing to say.

### Two sets and two pipelines

The bake has a descriptor set of its own, and so has the draw:

| Set | Binding | Type | Stage | Holds |
| --- | --- | --- | --- | --- |
| bake | 0 | storage image | compute | the cube, to write |
| bake | 1 | combined image sampler | compute | the environment image (section 4) |
| draw | 0 | combined image sampler | fragment | the cube, sampled by direction |

Binding 1 of the bake waits for the next section. A binding that no shader uses may stay empty.

**Work it out:** both sets name the cube, and each says in which layout it will be when the
shader runs. Which two layouts are those?

<details>
<summary>Check your answer</summary>

`GENERAL` for the bake, because a storage image has to be in it, and
`SHADER_READ_ONLY_OPTIMAL` for the draw. So between the two the image must change its
layout, every time.

</details>

Their names in `Sky.h`, in place of `m_drawLayout` and `m_drawPipeline`:

```cpp
    VkDescriptorSetLayout m_bakeSetLayout = VK_NULL_HANDLE;   // binding 0 the cube to write, 1 the environment
    VkDescriptorSetLayout m_drawSetLayout = VK_NULL_HANDLE;   // binding 0 the cube
    VkDescriptorPool      m_bakePool      = VK_NULL_HANDLE;   // frees the bake's set with it
    VkDescriptorPool      m_drawPool      = VK_NULL_HANDLE;   // frees the draw's set with it
    VkDescriptorSet       m_bakeSet       = VK_NULL_HANDLE;
    VkDescriptorSet       m_drawSet       = VK_NULL_HANDLE;
    VkPipelineLayout      m_bakeLayout    = VK_NULL_HANDLE;
    VkPipeline            m_bakePipeline  = VK_NULL_HANDLE;
    VkPipelineLayout      m_drawLayout    = VK_NULL_HANDLE;
    VkPipeline            m_drawPipeline  = VK_NULL_HANDLE;
```

**Write `CreateDescriptors`**, with one call of `createDescriptorSets` for each set, and
then the two writes for the cube.

<details>
<summary><code>CreateDescriptors</code></summary>

```cpp
InitializationResult Sky::CreateDescriptors()
{
    // The bake's set: the cube's faces to write, and the environment image to read.
    const std::array<VkDescriptorSetLayoutBinding, 2> bakeBindings{ {
        { .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .descriptorCount = 1,
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
        { .binding = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1,
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
    } };
    // The draw's set: the cube, sampled by direction.
    const VkDescriptorSetLayoutBinding drawBinding{
        .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
    };
    // A pool each, counted from its layout, and one set each: Chapter 20 section 4's helper.
    if (!createDescriptorSets(m_context, bakeBindings, m_bakeSetLayout, m_bakePool, { &m_bakeSet, 1 }))
    {
        return InitializationResult::failure("Creating the sky's bake set failed.");
    }
    if (!createDescriptorSets(m_context, { &drawBinding, 1 }, m_drawSetLayout, m_drawPool, { &m_drawSet, 1 }))
    {
        return InitializationResult::failure("Creating the sky's draw set failed.");
    }

    // The two that never change. The environment image (bake binding 1) is written by SetEnvironment.
    // Each names the layout the image will be in when the shader runs (section 7).
    const VkDescriptorImageInfo storageInfo{
        .imageView   = m_cubeView,
        .imageLayout = VK_IMAGE_LAYOUT_GENERAL,
    };
    const VkDescriptorImageInfo cubeInfo{
        .sampler     = m_cubeSampler,
        .imageView   = m_cubeView,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };
    const std::array<VkWriteDescriptorSet, 2> writes{ {
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_bakeSet, .dstBinding = 0,
          .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &storageInfo },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_drawSet, .dstBinding = 0,
          .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &cubeInfo },
    } };
    vkUpdateDescriptorSets(m_context.device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
    return InitializationResult::success();
}
```

</details>

The bake has to know a few things: how a picture of the sky is turned and how bright it is
(section 4), where the sun stands (section 6), and which of the two you want (section 8).
They fit into push constants, so the struct comes here at once, whole. In `SkyTypes.h`,
above the struct for the draw:

```c
/* The bake's push constants (std430). Everything that decides what the cube holds. */
struct SkyBakeParameters
{
    mat3  worldToEnvironment;    /*   0  world direction -> the environment image's own frame */
    vec4  environmentRadiance;   /*  48  rgb: multiplies the image (a dome light's color x intensity) */
    vec4  toSun;                 /*  64  xyz: unit direction from the scene TOWARD the sun; w unused */
    vec4  sunIrradiance;         /*  80  rgb: what the sun delivers, in the scene's light units */
    uint  mode;                  /*  96  SKY_MODE_* */
    float exposure;              /* 100  2^stops, from the Sky panel */
    uint  padding0;              /* 104 */
    uint  padding1;              /* 108 */
};                               /* 112 */
```

and with the other assert:

```c
    static_assert(sizeof(SkyBakeParameters) == 112, "SkyBakeParameters layout drifted.");
    static_assert(offsetof(SkyBakeParameters, toSun) == 64, "SkyBakeParameters alignment drifted.");
    static_assert(offsetof(SkyBakeParameters, mode) == 96, "SkyBakeParameters alignment drifted.");
```

(In GLSL the three columns of a `mat3` lie 16 bytes apart. That is `glm::mat3x4`, and
`shared::mat3` is its name since Chapter 11.)

**`CreatePipelines`** gets the bake's layout and pipeline, and the draw's layout gets its
set. This takes the place of everything above the comment that begins with
`// Section 1: tested`:

```cpp
InitializationResult Sky::CreatePipelines()
{
    // The bake: its set, and SkyBakeParameters as push constants.
    const VkPushConstantRange bakeRange{
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        .offset     = 0,
        .size       = sizeof(shared::SkyBakeParameters),
    };
    VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &m_bakeSetLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &bakeRange,
    };
    VkPipelineLayout bakeLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.device, &layoutInfo, nullptr, &bakeLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the sky's bake.");
    }
    m_bakeLayout = bakeLayout;
    m_bakePipeline = createComputePipeline(m_context.device, m_pipelineCache, "Sky/SkyBake.comp.spv", m_bakeLayout);
    if (m_bakePipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the sky's bake pipeline failed.");
    }

    // The draw: its set, and SkyDrawParameters, which the vertex shader reads (the matrix) as well as
    // the fragment shader (the sun).
    const VkPushConstantRange drawRange{
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        .offset     = 0,
        .size       = sizeof(shared::SkyDrawParameters),
    };
    layoutInfo.pSetLayouts         = &m_drawSetLayout;
    layoutInfo.pPushConstantRanges = &drawRange;
    VkPipelineLayout drawLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.device, &layoutInfo, nullptr, &drawLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the sky's draw.");
    }
    m_drawLayout = drawLayout;
```

<a id="ch23-bake"></a>

### Attempt CH23-bake: a color for every texel of the cube

`Shaders/Sky/SkyBake.comp.glsl` begins like this:

```glsl
// Shaders/Sky/SkyBake.comp.glsl - Chapter 23: fills the sky's cube. One invocation per texel.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "CubeMap.glsl"   // cubeTexelDirection
#include "SkyTypes.h"     // SKY_FACE_SIZE, SKY_BAKE_GROUP_SIZE

layout(local_size_x = SKY_BAKE_GROUP_SIZE, local_size_y = SKY_BAKE_GROUP_SIZE, local_size_z = 1) in;

layout(set = 0, binding = 0, rgba16f) uniform writeonly imageCube cube;   // texel (x, y) of face z
```

Write its `main`. One dispatch fills all six faces, with one invocation for each texel. For
now every texel gets the color of its own direction, as at checkpoint 1.

- The first two numbers of the invocation say where on the face it is, and the third says
  which face.
- `cubeTexelDirection` wants the *middle* of the texel.
- Never write outside of the image, even if 512 happens to fit.

**Acceptance:** Checkpoint 3.

**Transfer:** you forget to take the middle, and use the upper left corner of each texel.
How far is the sky off then, in degrees and in pixels of your window?

<details>
<summary>Hint 1: who am I?</summary>

`gl_GlobalInvocationID`. The groups are 8 × 8 × 1, so its third number is the one from the dispatch.

</details>

<details>
<summary>Hint 2: from a texel to 0 … 1</summary>

Texel 0 reaches from 0 to 1/512. Its middle is at 0.5/512.

</details>

<details>
<summary>Hint 3: writing into a cube</summary>

`imageStore(cube, texel, value)`, where `texel` is an `ivec3`: across, down, face. The value
has four numbers.

</details>

<details>
<summary>Worked solution: the first bake</summary>

```glsl
void main()
{
    ivec3 texel = ivec3(gl_GlobalInvocationID);   // x and y across one face; z which face
    if (texel.x >= SKY_FACE_SIZE || texel.y >= SKY_FACE_SIZE) { return; }

    vec2 uv        = (vec2(texel.xy) + 0.5) / float(SKY_FACE_SIZE);   // the texel's centre, 0 to 1
    vec3 direction = cubeTexelDirection(uint(texel.z), uv);
    imageStore(cube, texel, vec4(0.5 + 0.5 * direction, 1.0));        // for now
}
```

**The transfer.** Half a texel, about 0.1°, and that is one pixel. In a smooth sky nobody
sees it. But every face is off in its own direction, so where two of them meet, a fine line
could show.

</details>

### Filling it once

`Sky::Update` runs the bake. In the end it will do so whenever the sky changes, and section
7 is about that. For now it is called once, by `Initialize`, like an upload.

**Work it out:** which three numbers does the dispatch need? How many invocations is that?

<details>
<summary>Check your answer, and the function</summary>

512 / 8 = 64 groups across, 64 down, and 6 for the faces. 64 · 64 · 6 · 64 = 1,572,864
invocations, one for each texel.

```cpp
// Fills the cube. Sections 4 and 6 add what goes into it, section 7 when that has to happen.
void Sky::Update(VkCommandBuffer commandBuffer)
{
    // Before: nobody has used the cube yet, and every texel of it is written.
    transitionImage(commandBuffer, m_cube,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_bakePipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_bakeLayout, 0, 1, &m_bakeSet, 0, nullptr);
    const uint32_t groups = groupCount(SKY_FACE_SIZE, SKY_BAKE_GROUP_SIZE);
    vkCmdDispatch(commandBuffer, groups, groups, 6);   // z: one slice of workgroups per face

    // After: the draw reads it, in its fragment shader.
    transitionImage(commandBuffer, m_cube,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
}
```

</details>

Its declaration goes above `Draw`:

```cpp
    // Fills the cube, outside of any rendering scope.
    void Update(VkCommandBuffer commandBuffer);
```

`Initialize` makes everything in order, and then calls it. Below its first three lines it now says:

```cpp
    if (auto result = CreateCube(); !result)        { return result; }   // section 3
    if (auto result = CreateDescriptors(); !result) { return result; }   // section 3
    if (auto result = CreatePipelines(); !result)   { return result; }   // sections 1 and 3

    // For now: the cube is filled once, here. Section 7 moves this call into the demo.
    return immediateSubmit(m_context, [&](VkCommandBuffer commandBuffer) { Update(commandBuffer); });
}
```

`Draw` binds the set, right after the pipeline:

```cpp
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_drawLayout, 0, 1, &m_drawSet, 0, nullptr);
```

and the fragment shader looks into the cube:

```glsl
// Shaders/Sky/Sky.frag.glsl - for now: what the cube holds in this direction, and nothing else.
#version 450

layout(location = 0) in  vec3 viewDirection;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform samplerCube sky;

void main()
{
    outColor = vec4(texture(sky, normalize(viewDirection)).rgb, 1.0);
}
```

**Work it out:** you could leave out `normalize` in this line, and the picture would stay
the same. Why?

<details>
<summary>Check your answer</summary>

The graphics card divides by the largest of the three numbers. A direction that is twice as
long has numbers twice as large, and the division takes that away.

</details>

**`Shutdown`** has more to give back now. **Write it**, in the opposite order of `Initialize`.

<details>
<summary><code>Shutdown</code>, so far</summary>

```cpp
void Sky::Shutdown()
{
    // Initialize never ran: there is no device to destroy anything with. Otherwise null handles are
    // no-ops, so a partial Initialize is safe. Each pool frees its set.
    if (m_context.device == VK_NULL_HANDLE) { return; }
    vkDestroyPipeline(m_context.device, m_drawPipeline, nullptr);
    vkDestroyPipelineLayout(m_context.device, m_drawLayout, nullptr);
    vkDestroyPipeline(m_context.device, m_bakePipeline, nullptr);
    vkDestroyPipelineLayout(m_context.device, m_bakeLayout, nullptr);
    vkDestroyDescriptorPool(m_context.device, m_drawPool, nullptr);
    vkDestroyDescriptorPool(m_context.device, m_bakePool, nullptr);
    vkDestroyDescriptorSetLayout(m_context.device, m_drawSetLayout, nullptr);
    vkDestroyDescriptorSetLayout(m_context.device, m_bakeSetLayout, nullptr);
    vkDestroySampler(m_context.device, m_cubeSampler, nullptr);
    vkDestroyImageView(m_context.device, m_cubeView, nullptr);
    if (m_context.allocator != VK_NULL_HANDLE)
    {
        vmaDestroyImage(m_context.allocator, m_cube, m_cubeAllocation);
    }

    m_drawPipeline = m_bakePipeline = VK_NULL_HANDLE;
    m_drawLayout   = m_bakeLayout   = VK_NULL_HANDLE;
    m_drawPool     = m_bakePool     = VK_NULL_HANDLE;
    m_bakeSet      = m_drawSet      = VK_NULL_HANDLE;
    m_drawSetLayout = m_bakeSetLayout = VK_NULL_HANDLE;
    m_cubeSampler    = VK_NULL_HANDLE;
    m_cubeView           = VK_NULL_HANDLE;
    m_cube           = VK_NULL_HANDLE;
    m_cubeAllocation = VK_NULL_HANDLE;
    m_context        = {};
}
```

</details>

### Checkpoint 3: the same colors, by another road

Run `GenerateProjects.bat`, build, and open **Cubes**. The picture has to be the one of
checkpoint 1, color for color. Then your shader worked out a color for each pixel. Now it
looks one up that was worked out once, when the demo was opened.

If one face has wrong colors, with hard edges around it, its row in the table is wrong. If
the whole sky is black, `Update` was not called. If it is garbage, look whether the dispatch
has a 6 as its third number.

---

## 4. From an environment image

A camera can photograph everything around it: a sky, or a whole room. Such a picture is
called an **environment image**, and a USD `DomeLight` can bring one along. (Chapter 16 took
only its average.) It is stored flat, like a map of the world. The rows are latitudes and
the columns are longitudes. This is called **lat-long**.

Which column is which direction? USD follows the convention of the file format OpenEXR:

![A latitude-longitude image twice as wide as tall: u runs 0 to 1 across, where the horizon faces -Z, +X, +Z, -X and -Z again at longitudes +180, +90, 0, -90 and -180 degrees, and v runs from 0 straight up (+Y) through 0.5 at the horizon to 1 straight down (-Y). The direction (1, 1, 0) / sqrt 2 lands at u = v = 0.25.](images/lat-long-image-layout.svg)

The longitude is 0 towards +Z and +90° towards +X. It falls from left to right, from +180°
to −180°. Both of these are −Z, so the picture goes on over its left and right edge. The
latitude is +90° in the topmost row and −90° in the lowest. Each of these two rows is one
single point of the sky, stretched to the full width.

**Work it out:** where does the direction (−0.5, 0.707, −0.5) land? In which pixel is that,
in a picture of 2048 × 1024?

<details>
<summary>Check your answer</summary>

It points up by 45°, because asin(0.707) = 45°, so *v* = 0.25. Seen from above it lies half
way between −X and −Z. Its longitude is −135°, and *u* = 0.875. That is pixel (1792, 256).

</details>

<a id="ch23-lat-long"></a>

### Attempt CH23-lat-long: there and back

You need both ways. The bake stands in a direction and looks for its place on the picture.
And the test picture, further down, is painted pixel by pixel, and each has to know its
direction.

```cpp
vec2 latLongUv(vec3 direction);                       // GLSL, in CubeMap.glsl: where a unit direction lands
static glm::vec3 latLongDirection(float u, float v);  // C++, in Sky.cpp: the unit direction through that place
```

- `atan(a, b)` in GLSL and `std::atan2(a, b)` in C++ give the angle whose tangent is a / b,
  from −π to π. Which two of the three numbers go in, and in which order, so that +Z gives 0
  and +X gives +90°?
- *u* and *v* run from 0 to 1. The picture has them for four directions.
- `asin` of 1.0000001 is not a number. Rounding can make such a value.
- `glm::pi` and `glm::two_pi` are in `<glm/gtc/constants.hpp>`.

**Acceptance:** Checkpoint 4. And by hand: (−0.5, 0.707, −0.5) goes to (0.875, 0.25) and comes back.

**Transfer:** you make the same mistake in both functions: *u* runs the wrong way. What do
you see at checkpoint 4? What would show the mistake?

<details>
<summary>Hint 1: two angles</summary>

The latitude is the angle above the horizon, and only `y` counts for it. For the longitude
only `x` and `z` count.

</details>

<details>
<summary>Hint 2: from an angle to 0 … 1</summary>

*u* is 0.5 at a longitude of 0, and it gets *smaller* as the longitude grows: 0.25 at +90°.
A whole turn is 1.

</details>

<details>
<summary>Hint 3: from two angles to a direction</summary>

The height is the sine of the latitude. What is left, its cosine, is shared by `x` and `z`:
the sine and the cosine of the longitude.

</details>

<details>
<summary>Worked solution: <code>latLongUv</code> and <code>latLongDirection</code></summary>

In `CubeMap.glsl`, above `#endif`:

```glsl
// Where a unit direction lands in a lat-long image (section 4): OpenEXR's convention, which UsdLux's
// DomeLight uses. u is 0.5 toward +Z and 0.25 toward +X; v is 0 straight up and 1 straight down.
vec2 latLongUv(vec3 direction)
{
    float longitude = atan(direction.x, direction.z);              // 0 toward +Z, +pi/2 toward +X
    float latitude  = asin(clamp(direction.y, -1.0, 1.0));         // +pi/2 straight up
    return vec2(0.5 - longitude / 6.28318530718, 0.5 - latitude / 3.14159265359);
}
```

In `Sky.cpp`, above the namespace:

```cpp
// File scope, above the namespace block. Section 4's mapping run backwards: the unit direction through
// point (u, v) of a lat-long image. The bake shader's latLongUv is its inverse.
static glm::vec3 latLongDirection(float u, float v)
{
    const float longitude = (0.5f - u) * glm::two_pi<float>();   // +pi at the left edge, 0 in the middle
    const float latitude  = (0.5f - v) * glm::pi<float>();       // +pi/2 at the top
    return { std::cos(latitude) * std::sin(longitude), std::sin(latitude), std::cos(latitude) * std::cos(longitude) };
}
```

**The transfer.** Nothing at all is wrong with the picture. What the one function exchanges,
the other puts back. A test that goes there and back with your own two functions cannot see
a mistake that both of them share. Only a picture can that somebody else has made. Section
10 has one.

</details>

### A picture in memory

What the sky gets is a list of floats. The struct is for the scene, too (section 10), so it
goes into `Scene/Light.h`, above `Light`. The header includes `<string>` and `<vector>` for
it. (If you have been in Chapter 45, you have it already.)

```cpp
// Chapter 23: a dome light's lat-long HDR image, kept for the sky. Linear RGBA floats, rows top to
// bottom, tightly packed - what TinyUSDZ decodes an .hdr into.
struct EnvironmentImage
{
    std::string        name;          // the asset path it came from - for log messages
    uint32_t           width  = 0;
    uint32_t           height = 0;
    std::vector<float> pixels;        // width * height * 4
};
inline constexpr uint32_t NO_ENVIRONMENT = UINT32_MAX;   // a dome light without a usable image
```

On the graphics card half floats are enough for a sky. They take half the memory, and every
device can filter them.

**Work it out:** the sun in a photograph may have a value of 100,000. The largest half float
is 65,504. What stands in the image then? And what becomes of it in the last pass of the
frame, with a curve like *x* / (*x* + 1)?

<details>
<summary>Check your answer</summary>

Infinity. And infinity divided by infinity is not a number. The sun would be a black hole on
one graphics card and garbage on the next. So the values are cut off at 65,504 before they
are converted. The sun loses some of its light. (Chapter 24 makes light out of such a
picture, and there it is missing.)

</details>

```cpp
// File scope, above the namespace block. Section 4: 32-bit floats to the 16-bit ones the image stores.
// Anything brighter than the largest half float (65504) would become infinity; it is clamped instead.
static std::vector<uint16_t> toHalfFloats(const std::vector<float>& values)
{
    std::vector<uint16_t> halves(values.size());
    for (size_t i = 0; i < values.size(); ++i)
    {
        halves[i] = glm::packHalf1x16(std::clamp(values[i], 0.0f, 65504.0f));
    }
    return halves;
}
```

### On the graphics card

`SetEnvironment` takes such a picture and makes an image of it. You did that once, for the
first picture of Chapter 15: an image that can be copied to and sampled, a view,
`uploadToImage`. Only one thing is different. **Work it out:** `uploadToImage` ends with a
barrier that hands the image to the *fragment* shader. Who reads this one? What do you add?

<details>
<summary>Check your answer</summary>

The bake, in a *compute* shader, and the barrier does not cover that. So a second one
follows: from the copy (`COPY`, `TRANSFER_WRITE`) to `COMPUTE_SHADER`,
`SHADER_SAMPLED_READ`. The layout is right already and stays.

It is in a submission of its own, and works all the same. The first half of a barrier covers
everything that came before it on the queue (Chapter 4, section 5).

</details>

**Write it**, with two helpers. `WriteEnvironmentDescriptor` puts the image into binding 1
of the bake's set. `DestroyEnvironment` gives the old one back, and does no harm if there is
none. In `Sky.h`, public:

```cpp
    // Section 4. Optional, after Initialize: the image Environment mode shows, replacing the test image.
    InitializationResult SetEnvironment(const scene::EnvironmentImage& image);
```

and private:

```cpp
    void                 DestroyEnvironment();
    void                 WriteEnvironmentDescriptor();  // the bake set's binding 1
```

```cpp
    // Section 4: the lat-long image Environment mode reads.
    VkImage       m_environment           = VK_NULL_HANDLE;
    VmaAllocation m_environmentAllocation = VK_NULL_HANDLE;
    VkImageView   m_environmentView       = VK_NULL_HANDLE;
    VkSampler     m_environmentSampler    = VK_NULL_HANDLE;   // a flat picture needs other edges than the cube
```

It is called only from a demo's `Setup`. No frame is on its way then, so the old image can
go at once.

<details>
<summary><code>SetEnvironment</code> and its helpers</summary>

```cpp
InitializationResult Sky::SetEnvironment(const scene::EnvironmentImage& image)
{
    // From Setup only: nothing in flight is reading the old image yet.
    DestroyEnvironment();

    // Half floats, as the cube: enough range for a sky, half the memory of 32-bit floats, and every
    // GPU can filter them linearly - which 32-bit float images do not promise.
    const VkImageCreateInfo imageInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = VK_FORMAT_R16G16B16A16_SFLOAT,
        .extent        = { image.width, image.height, 1 },
        .mipLevels     = 1,
        .arrayLayers   = 1,
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocationInfo{ .usage = VMA_MEMORY_USAGE_AUTO };
    if (vmaCreateImage(m_context.allocator, &imageInfo, &allocationInfo,
                       &m_environment, &m_environmentAllocation, nullptr) != VK_SUCCESS)
    {
        return InitializationResult::failure("vmaCreateImage failed for the sky's environment image.");
    }
    const VkImageViewCreateInfo viewInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = m_environment,
        .viewType         = VK_IMAGE_VIEW_TYPE_2D,
        .format           = imageInfo.format,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
    };
    VkImageView environmentView = VK_NULL_HANDLE;
    if (vkCreateImageView(m_context.device, &viewInfo, nullptr, &environmentView) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateImageView failed for the sky's environment image.");
    }
    m_environmentView = environmentView;

    const std::vector<uint16_t> halves = toHalfFloats(image.pixels);
    if (auto result = uploadToImage(m_context, m_environment, { image.width, image.height }, halves.data(),
                                    halves.size() * sizeof(uint16_t)); !result)
    {
        DestroyEnvironment();
        return result;
    }

    // Chapter 08's uploadToImage made the copy visible to FRAGMENT shaders. The bake samples this image
    // in a COMPUTE shader, which that barrier does not cover. A second barrier, submitted later on the
    // same queue, covers that earlier COPY/TRANSFER_WRITE with a new compute-read destination.
    const InitializationResult transitioned = immediateSubmit(m_context, [&](VkCommandBuffer commandBuffer) {
        transitionImage(commandBuffer, m_environment,
                        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    });
    if (!transitioned)
    {
        DestroyEnvironment();
        return transitioned;
    }

    WriteEnvironmentDescriptor();
    return InitializationResult::success();
}
```

```cpp
void Sky::WriteEnvironmentDescriptor()
{
    const VkDescriptorImageInfo imageInfo{
        .sampler     = m_environmentSampler,
        .imageView   = m_environmentView,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };
    const VkWriteDescriptorSet write{
        .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet          = m_bakeSet,
        .dstBinding      = 1,
        .descriptorCount = 1,
        .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .pImageInfo      = &imageInfo,
    };
    vkUpdateDescriptorSets(m_context.device, 1, &write, 0, nullptr);
}
```

```cpp
void Sky::DestroyEnvironment()
{
    vkDestroyImageView(m_context.device, m_environmentView, nullptr);   // null is a no-op
    if (m_context.allocator != VK_NULL_HANDLE)                          // VMA asserts on a null allocator
    {
        vmaDestroyImage(m_context.allocator, m_environment, m_environmentAllocation);
    }
    m_environmentView       = VK_NULL_HANDLE;
    m_environment           = VK_NULL_HANDLE;
    m_environmentAllocation = VK_NULL_HANDLE;
}
```

</details>

**Its sampler.** **Work it out:** what should a sampler do that is asked for a place just
left of the picture's left edge? And above its upper edge?

<details>
<summary>Check your answer, and the sampler</summary>

Left of the left edge the picture goes on at the right one, because both are −Z. So it
repeats in *u*. If it did not, you would see a line there, from the top of the sky to the
bottom.

Above the upper edge there is nothing, for the edge is the pole. On the far side of the
picture is the *other* pole, and the two must not be mixed. So it clamps in *v*.

At the end of `CreateCube`, above its last `return`:

```cpp
    // Section 4: a lat-long image wraps around left to right - longitude -pi is +pi - but not top to
    // bottom, where the rows end at the poles.
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    VkSampler environmentSampler = VK_NULL_HANDLE;
    if (vkCreateSampler(m_context.device, &samplerInfo, nullptr, &environmentSampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateSampler failed for the sky's environment image.");
    }
    m_environmentSampler = environmentSampler;
```

</details>

`Shutdown` gives back the picture and its sampler before the sampler of the cube:

```cpp
    DestroyEnvironment();
    vkDestroySampler(m_context.device, m_environmentSampler, nullptr);
```

and `m_cubeSampler = VK_NULL_HANDLE;` becomes

```cpp
    m_environmentSampler = m_cubeSampler = VK_NULL_HANDLE;
```

### The bake looks into it

What a demo tells its sky is a struct, too. It stands in `Sky.h` above the class, and the
header includes `"PillowFort/Scene/Light.h"`. The first two fields wait for section 6, and
the last two for a dome light:

```cpp
// What a demo tells its sky each frame. Most demos fill in only the sun.
struct SkyInputs
{
    glm::vec3 sunDirection{ 0.0f, -1.0f, 0.0f };   // the way sunlight travels (Chapter 16), world, unit
    glm::vec3 sunIrradiance{ 0.0f };               // how much light it brings; zero: no sun, no daylight
    glm::mat3 worldToEnvironment{ 1.0f };          // Environment: world direction -> the image's own frame
    glm::vec3 environmentRadiance{ 1.0f };         // Environment: multiplies the image
};
```

```cpp
    // Fills the cube, outside of any rendering scope.
    void Update(VkCommandBuffer commandBuffer, const SkyInputs& inputs);
```

`Update` gets it, and begins by packing everything that the bake has to know:

```cpp
void Sky::Update(VkCommandBuffer commandBuffer, const SkyInputs& inputs)
{
    const glm::vec3 toSun = -glm::normalize(inputs.sunDirection);   // the shaders look TOWARD it

    const shared::SkyBakeParameters bake{
        .worldToEnvironment  = shared::mat3(inputs.worldToEnvironment),
        .environmentRadiance = glm::vec4(inputs.environmentRadiance, 0.0f),
        .toSun               = glm::vec4(toSun, 0.0f),
        .sunIrradiance       = glm::vec4(inputs.sunIrradiance, 0.0f),
        .mode                = SKY_MODE_ENVIRONMENT,   // for now
        .exposure            = 1.0f,                   // for now
        .padding0            = 0,
        .padding1            = 0,
    };
```

After `vkCmdBindDescriptorSets` it pushes that:

```cpp
    vkCmdPushConstants(commandBuffer, m_bakeLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(bake), &bake);
```

In the shader, below binding 0:

```glsl
layout(set = 0, binding = 1) uniform sampler2D environment;                   // lat-long, linear radiance

layout(push_constant) uniform BakeBlock
{
    SkyBakeParameters bake;
};
```

above `main`:

```glsl
// Section 4: the environment image, turned into the world by the dome's rotation.
vec3 environmentSky(vec3 direction)
{
    vec2 uv = latLongUv(bake.worldToEnvironment * direction);
    return textureLod(environment, uv, 0.0).rgb * bake.environmentRadiance.rgb;   // compute has no implicit LOD
}
```

and the last line of `main` becomes

```glsl
    vec3 radiance  = environmentSky(direction);
    imageStore(cube, texel, vec4(radiance, 1.0));
```

(`textureLod` names the level of the picture. A compute shader has no neighboring pixels
from which it could find one by itself.)

<details>
<summary>A picture with more pixels than the cube has texels</summary>

A photograph of 8192 × 4096 has 23 pixels for each degree, and the cube has 5.7 texels. So a
texel covers 4 × 4 pixels of the picture, and looks at only four of them. Of a smooth sky
nothing is lost. But something small and very bright, like a sun of a few pixels, is caught
or missed by chance. A program for photographs makes mip levels for the picture, as Chapter
15 did for textures, and takes the level that fits.

</details>

### A picture to look at

You need a picture of which you know every color. The simplest is the one that you have had
twice: 0.5 + 0.5 · **d**. In `Sky.cpp`, after `latLongDirection`:

```cpp
// File scope, above the namespace block. Section 5: the whole test environment, as a lat-long image -
// the same shape as a dome light's file, so it reaches the cube by the same road.
static pf::scene::EnvironmentImage makeTestEnvironment(uint32_t width, uint32_t height)
{
    pf::scene::EnvironmentImage image{
        .name   = "built-in test environment",
        .width  = width,
        .height = height,
        .pixels = std::vector<float>(static_cast<size_t>(width) * height * 4),
    };
    for (uint32_t y = 0; y < height; ++y)
    {
        for (uint32_t x = 0; x < width; ++x)
        {
            const glm::vec3 direction = latLongDirection((static_cast<float>(x) + 0.5f) / static_cast<float>(width),
                                                         (static_cast<float>(y) + 0.5f) / static_cast<float>(height));
            const glm::vec3 radiance  = 0.5f + 0.5f * direction;   // for now: section 5 paints more than that
            float* texel = &image.pixels[(static_cast<size_t>(y) * width + x) * 4];
            texel[0] = radiance.r;
            texel[1] = radiance.g;
            texel[2] = radiance.b;
            texel[3] = 1.0f;
        }
    }
    return image;
}
```

`Initialize` uses it, and its end becomes

```cpp
    // Until a demo brings a picture of its own, the sky shows this one.
    if (auto result = SetEnvironment(makeTestEnvironment(1024, 512)); !result) { return result; }

    // For now: the cube is filled once, here. Section 7 moves this call into the demo.
    return immediateSubmit(m_context, [&](VkCommandBuffer commandBuffer) { Update(commandBuffer, {}); });
}
```

### Checkpoint 4: the same colors, by a third road

Build, and open **Cubes**. Again the picture is the one of checkpoint 1, and it has come a
long way: from a direction to a pixel of a flat picture, through your upload, back through
`latLongUv` into the cube, and from there onto the screen.

If it is not the same, its colors say what has happened:

| What you see | What it means |
| --- | --- |
| Red and teal have changed places, and nothing else | One of the two functions has *u* the wrong way round |
| Red and blue have changed places | `x` and `z` are exchanged in one `atan` |
| Green is below you | One of them has *v* the wrong way round |
| Black | The push constants do not arrive in the shader |

---

## 5. A test environment you can read

Three times you knew what the picture had to look like: as before. Soon there will be a real
sky in the cube, and then you do not know it any more. A sky that is mirrored or turned is
still a sky.

So make a picture that nobody can misread. Around each of the six axes it has a disc in the
color of the axis, with its name on it: **+X** in red, **+Y** in green, **+Z** in blue, and
the three negative ones in the opposite colors. Text shows a mirror at once. And there is a
line for every 30° of latitude and longitude.

### A flat label on a ball

A label is flat, and the sky is a ball around you. Imagine a sheet of paper that touches the
ball at the axis **a**, like a sticker. It has a right **r** and an up **w**. A direction
**d** goes through the sheet somewhere. How far to the right of its middle, and how far up?

$$ x = \frac{d \cdot r}{d \cdot a}, \qquad y = \frac{d \cdot w}{d \cdot a} $$

That is how far **d** leans to the right, divided by how far it goes forward, and the same with up.

**Work it out:** you look at the label of +X, whose up is +Y. Its cells are 0.035 wide and
high. How many cells above the middle does (1, 0.07, 0) go through? And what is its right?

<details>
<summary>Check your answer</summary>

*y* = 0.07 / 1 = 0.07, so two cells up. Its right is +Z: forward × up = +X × +Y. A label
whose right is −Z is mirrored.

</details>

The data are pictures of five letters, 5 × 7 cells each with a bit for each cell, and a
table of the axes. Both go into `Sky.cpp` above `makeTestEnvironment`:

```cpp
// File scope, above the namespace block. Section 5's five glyphs, 5 x 7 cells each: one byte per row,
// top row first, the leftmost cell in bit 4.
static constexpr std::array<std::array<uint8_t, 7>, 5> TEST_GLYPHS{ {
    { 0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00 },   // +
    { 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00 },   // -
    { 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 },   // X
    { 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 },   // Y
    { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F },   // Z
} };
```

```cpp
// File scope, above the namespace block. One axis of the test environment: where it points, which way
// is up on its label, its disc's color, and its label as two glyph indices.
struct TestAxis
{
    glm::vec3 axis;
    glm::vec3 up;
    glm::vec3 color;
    int       sign;     // 0 '+', 1 '-'
    int       letter;   // 2 'X', 3 'Y', 4 'Z'
};

// The six axes. Positive axes red, green, blue; negative ones the opposite colors. A label's up is +Y
// for the four around the horizon; for +Y and -Y it is what a camera facing -Z sees as up after
// tilting to look at them.
static const std::array<TestAxis, 6> TEST_AXES{ {
    { {  1, 0, 0 }, { 0, 1, 0 }, { 1, 0, 0 }, 0, 2 },
    { { -1, 0, 0 }, { 0, 1, 0 }, { 0, 1, 1 }, 1, 2 },
    { { 0,  1, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 0, 3 },
    { { 0, -1, 0 }, { 0, 0,-1 }, { 1, 0, 1 }, 1, 3 },
    { { 0, 0,  1 }, { 0, 1, 0 }, { 0, 0, 1 }, 0, 4 },
    { { 0, 0, -1 }, { 0, 1, 0 }, { 1, 1, 0 }, 1, 4 },
} };
```

<a id="ch23-label"></a>

### Attempt CH23-label: names on the sky

The function that paints ends like this, with the background that you know and the lines:

```cpp
    glm::vec3 radiance = 0.5f + 0.5f * direction;

    // The grid: latitude and longitude in degrees, darkened within a quarter degree of each 30.
    const float latitude  = glm::degrees(std::asin(std::clamp(direction.y, -1.0f, 1.0f)));
    const float longitude = glm::degrees(std::atan2(direction.x, direction.z));
    const float toLatitudeLine  = std::abs(latitude - 30.0f * std::round(latitude / 30.0f));
    const float toLongitudeLine = std::abs(longitude - 30.0f * std::round(longitude / 30.0f));
    if (toLatitudeLine < 0.25f || toLongitudeLine * std::cos(glm::radians(latitude)) < 0.25f)
    {
        radiance *= latitude > -0.5f && latitude < 0.5f ? 0.2f : 0.6f;   // the horizon darker than the rest
    }
    return radiance;
}
```

Write its beginning: a loop over `TEST_AXES` that returns a color if the direction hits a disc.

```cpp
// File scope, above makeTestEnvironment: the light that comes from this direction.
static glm::vec3 testEnvironmentRadiance(const glm::vec3& direction);
```

- A disc reaches 25° around its axis.
- The label is two letters with a gap of one cell between them: 11 × 7 cells, each 0.035
  wide, and the middle of the label is the axis.
- It stands on a dark plate that is one cell larger on every side. Letters are 1.0, the
  plate is 0.02, and the rest of the disc has the axis's color.
- The first row of a letter is the topmost, and its leftmost cell is bit 4.

**Acceptance:** Checkpoint 5.

**Transfer:** you paint a flat sheet onto a ball, the ball onto a flat map, and the map onto
a cube. Then you look straight at the label, and it is flat, with straight edges. Why?

<details>
<summary>Hint 1: is it in the disc?</summary>

The dot product of two directions of length 1 is the cosine of the angle between them. 25°
or less means a cosine of cos 25° or *more*. You need this number again right away: it is
the forward part.

</details>

<details>
<summary>Hint 2: from the sheet to a cell</summary>

The middle of the label is in the middle of cell 5, counted from 0. So the column is
`floor(x / cell + 5.5)`. Rows count downwards, so there it is −*y*, and + 3.5.

</details>

<details>
<summary>Hint 3: which letter, and which bit</summary>

Columns 0 to 4 are the sign, 5 is the gap, and 6 to 10 the letter. In a letter's row,
`>> (4 - column)` brings the bit to the right place.

</details>

<details>
<summary>Worked solution: the discs and their names</summary>

```cpp
// File scope, above the namespace block. Section 5: the test environment's radiance in one direction.
// The background is the direction itself as a color, 0.5 + 0.5 d; around each axis, a disc in the axis's
// color with its name on a dark plate; and a line every 30 degrees of latitude and longitude.
static glm::vec3 testEnvironmentRadiance(const glm::vec3& direction)
{
    for (const TestAxis& axis : TEST_AXES)
    {
        const float facing = glm::dot(direction, axis.axis);   // cos of the angle to the axis
        if (facing < std::cos(glm::radians(25.0f))) { continue; }

        // Where the direction meets the plane that touches the unit sphere at the axis: x to the
        // label's right, y up it. This is how a flat label is laid onto the sphere.
        const glm::vec3 right = glm::cross(axis.axis, axis.up);
        const float     x     = glm::dot(direction, right) / facing;
        const float     y     = glm::dot(direction, axis.up) / facing;

        // The label: two glyphs and a one-cell gap, 11 x 7 cells, on a plate one cell larger all round.
        const float cell   = 0.035f;                              // one glyph cell, in plane units
        const int   column = static_cast<int>(std::floor(x / cell + 5.5f));
        const int   row    = static_cast<int>(std::floor(-y / cell + 3.5f));   // rows count downward
        if (column < -1 || column > 11 || row < -1 || row > 7) { return axis.color; }   // the disc
        if (column < 0 || column > 10 || row < 0 || row > 6 || column == 5) { return glm::vec3(0.02f); }

        const int glyph = column < 5 ? axis.sign : axis.letter;
        const int bit   = 4 - (column < 5 ? column : column - 6);
        const bool lit  = (TEST_GLYPHS[glyph][row] >> bit) & 1u;
        return lit ? glm::vec3(1.0f) : glm::vec3(0.02f);
    }
```

In `makeTestEnvironment` the line for now becomes

```cpp
            const glm::vec3 radiance  = testEnvironmentRadiance(direction);
```

**The transfer.** Ball, map and cube only remember which color belongs to which *direction*.
None of them changes a direction. And the camera ends with the same division by the forward
part with which the sheet began, so what was flat is flat again.

</details>

### Checkpoint 5: six names

Build, and open **Cubes**. Turn, and look at all six. **Predict** first: you look along +X,
upright. Which disc is to your left, and which to your right?

<details>
<summary>Check your prediction</summary>

−Z to the left, in yellow, and +Z to the right, in blue.

</details>

Each name has to be readable, also the one above you and the one below you. (Their up is the
one that you have when you come from −Z and tip your head.)

Now break it on purpose. **Predict** what each of these does, and then try it:

1. In `CubeMap.glsl`, in `CUBE_FACE_RIGHT`, the entry for +Z becomes `vec3(-1, 0, 0)`.
2. In `latLongUv`, `0.5 - longitude` becomes `0.5 + longitude`.

<details>
<summary>What you see</summary>

1. The name on +Z is mirrored, "Z+" with the Z the wrong way round, and the other five are
   right. Along the edges of this face the colors jump. (The lines still meet. They lie the
   same on both sides of +Z.) A mistake on **one face** is a mistake in the table.
2. **All** names are mirrored, no color jumps, and +X and −X have changed places. That is a
   mistake on the way from the direction to the picture.

</details>

Put both back.

---

## 6. A sky computed from the sun

A demo with a sun needs no photograph. Four things about a clear day are enough to make a
sky that one believes:

- **It is blue overhead.** Air scatters blue light far more than red light. What reaches you
  out of an empty piece of sky is this scattered light.
- **It is paler near the horizon,** and brightest in a narrow band right at it. There you
  look through much more air, and the blue is washed out to white.
- **It glows around the sun.** Haze and dust turn the light only a little off its way. So
  there is a wide, soft glow, and a narrow, bright one.
- **It follows the sun.** The light of a low sun has lost its blue on its long way through
  the air. The glow turns orange, and when the sun goes down, all of it goes dark.

That is not a simulation. It is a formula that was made to look right. These are its colors,
for the top of `SkyBake.comp.glsl`, below the function for the picture:

```glsl
// Section 6: a daylight sky from the sun alone. Every color is a fraction of the sun's irradiance,
// so the sky is as bright as the scene's own sun says, in the scene's own units.
const vec3 ZENITH_COLOR  = vec3(0.012, 0.040, 0.150);   // straight up: a deep blue
const vec3 HORIZON_COLOR = vec3(0.090, 0.120, 0.160);   // low down: paler, more air in the way
const vec3 GROUND_COLOR  = vec3(0.060, 0.050, 0.040);   // below the horizon: lit earth, albedo 0.2 over pi
const vec3 DAY_GLOW      = vec3(0.250, 0.230, 0.190);   // around a high sun: nearly white
const vec3 SUNSET_GLOW   = vec3(0.400, 0.170, 0.050);   // around a low sun: orange
```

and this is the light **L** that comes out of a direction **d**:

```text
 h = d.y         how high the direction points          s = toSun.y    how high the sun stands
 c = d · toSun   the cosine of the angle to the sun, and 0 where it is negative

 gradient   from ZENITH to HORIZON, with e^(-5 · max(h, 0)) parts of HORIZON
 band       0.5 · HORIZON · e^(-30 · |h|)
 glow       G · (0.12 · c^5 + 2 · c^300)               G = from SUNSET to DAY, by smoothstep(0, 0.5, s)
 ground     GROUND · (max(s, 0) + 0.2)                 takes over between h = 0 and h = -0.02
 daylight   smoothstep(-0.1, 0.3, s)

 L = strength · daylight · (gradient + band + glow, and below the horizon the ground)
```

`strength` is the luminance of the sun's irradiance. So every color is a part of the
sunlight: a sun twice as strong has a sky twice as bright, and the sky fits the scene that
the same sun lights.

**Work it out:**

1. `e^(-5h)` is 1 at the horizon. How much of the horizon's color is left at 30° above it,
   and how much straight up?
2. *c*⁵ and *c*³⁰⁰ are both 1 if you look into the sun. How far from the sun is each of them
   down to one half?
3. At which height of the sun does the glow begin to turn orange? At which does the sky
   begin to go dark, and when is it black?

<details>
<summary>Check your answers</summary>

1. *h* is a sine. At 30° it is 0.5, and 8 % are left. Straight up it is 0.7 %.
2. cos α = 0.5^(1/5) gives 29°, and 0.5^(1/300) gives 3.9°. One is the wide glow, the other
   the narrow one.
3. sin⁻¹ of 0.5, 0.3 and −0.1: at 30°, at 17°, and at 6° below the horizon.

</details>

<a id="ch23-daylight"></a>

### Attempt CH23-daylight: a sky out of one direction

Write `vec3 sunSky(vec3 direction)`, below the colors. It knows the sun from the push
constants: `bake.toSun` points towards it, and `bake.sunIrradiance` is its light.

- The luminance is 0.2126 of the red, 0.7152 of the green and 0.0722 of the blue.
- Begin with the gradient alone, build, and look. Then add one line after the other. Each of
  them is there for something that you can see.
- `smoothstep(a, b, x)` wants *a* below *b*. The ground takes over from the horizon
  downwards, so there you need 1 minus it.

In `main` the bake has two skies to choose from now:

```glsl
    vec3 radiance  = bake.mode == SKY_MODE_ENVIRONMENT ? environmentSky(direction) : sunSky(direction);
```

In `Update` the mode is `SKY_MODE_SUN_SKY`, for now, and `Initialize` hands over a sun. It
is Chapter 11's, because the cubes have none of their own:

```cpp
    // For now: the cube is filled once, here, with Chapter 11's sun. Section 7 moves this call into the demo.
    return immediateSubmit(m_context, [&](VkCommandBuffer commandBuffer) {
        Update(commandBuffer, { .sunDirection  = -glm::normalize(glm::vec3(0.4f, 1.0f, 0.3f)),
                                .sunIrradiance = glm::pi<float>() * glm::vec3(0.90f, 0.85f, 0.80f) });
    });
}
```

**Acceptance:** Checkpoint 6.

**Transfer:** work out by hand what you will see straight above you, down to the three bytes
on the screen. This sun has a strength of 2.69 and stands at a height of *s* = 0.894. (And
light *x* becomes 255 · (1.055 · *x*^(1/2.4) − 0.055) on the screen: Chapter 8, section 4.)

<details>
<summary>Hint 1: a mixture</summary>

`mix(a, b, t)` is *a* at 0 and *b* at 1. At the horizon it has to be all horizon.

</details>

<details>
<summary>Hint 2: one color for the glow</summary>

Its color depends on the height of the *sun*, and not on the direction in which you look.
How strong it is depends on the angle between the two.

</details>

<details>
<summary>Hint 3: straight up</summary>

*h* is 1 there, and *c* is the cosine of the angle between "up" and the sun. That is the
sun's height *s* once more.

</details>

<details>
<summary>Worked solution: <code>sunSky</code></summary>

```glsl
vec3 sunSky(vec3 direction)
{
    vec3  toSun     = bake.toSun.xyz;
    float strength  = dot(bake.sunIrradiance.rgb, vec3(0.2126, 0.7152, 0.0722));   // the sun's luminance
    float height    = direction.y;   // sine of how far this direction is above the horizon
    float sunHeight = toSun.y;       // the same for the sun

    // 1. The gradient: blue overhead, fading to the paler horizon color in the lowest part of the sky.
    vec3 sky = mix(ZENITH_COLOR, HORIZON_COLOR, exp(-5.0 * max(height, 0.0)));

    // 2. The horizon: a bright band right at it, where a line of sight crosses the most air.
    sky += 0.5 * HORIZON_COLOR * exp(-30.0 * abs(height));

    // 3. The glow: light scattered only a little on its way, so it still arrives from near the sun.
    //    A wide soft part and a tight bright part. Orange when the sun is low, nearly white when high.
    float towardSun = max(dot(direction, toSun), 0.0);   // cos of the angle to the sun
    vec3  glowColor = mix(SUNSET_GLOW, DAY_GLOW, smoothstep(0.0, 0.5, sunHeight));
    sky += glowColor * (0.12 * pow(towardSun, 5.0) + 2.0 * pow(towardSun, 300.0));

    // Below the horizon: the ground, lit by the sun when it is up, blended over a degree or so.
    vec3 ground = GROUND_COLOR * (max(sunHeight, 0.0) + 0.2);
    sky = mix(sky, ground, 1.0 - smoothstep(-0.02, 0.0, height));   // smoothstep needs edge0 < edge1

    // The sun going down takes the daylight with it: full above about 17 degrees, none 6 below.
    float daylight = smoothstep(-0.1, 0.3, sunHeight);
    return strength * daylight * sky;
}
```

**The transfer.** The gradient is nearly all zenith: (0.0125, 0.0405, 0.1501). The band is
nothing. The wide glow brings 0.12 · 0.894⁵ = 0.069 of (0.25, 0.23, 0.19). Together, and
times 2.69, that is (0.080, 0.152, 0.439). On the screen it is **(80, 109, 177)**.

</details>

### Checkpoint 6: daylight

Build, and open **Cubes**. Along the top of the picture is a blue sky that gets pale towards
the horizon, and everything below it is a brown ground. The sun is behind you.

- Choose **Fly**, rise above the cubes, and look straight up. In the middle of the picture,
  a screenshot in a paint program says (80, 109, 177), give or take 1.
- Turn round, towards the sun. There is the glow, and it is white in the middle.
- In `Initialize`, put the sun low: `glm::vec3(0.4f, 0.05f, 0.3f)`. Build, and look towards it.

Put the sun back. Each time you want to see another sun you have to build again. Section 7
changes that.

<details>
<summary>Better skies</summary>

A. J. Preetham and others (1999) and later L. Hosek and A. Wilkie (2012) fitted formulas to
simulations of real skies, with one number for the haze. Such a formula can take the place
of `sunSky`, and nothing else has to change. S. Hillaire (2020) simulates the air itself, in
small tables that are quick to compute. [Chapter 51](51-Atmosphere-And-Aerial-Perspective.md) goes that way.

</details>

### The sun itself

The sky glows where the sun should be, but there is no sun.

**Work it out:** the sun is 0.53° wide. How many texels of the cube is that, and how many
pixels of your window? What would it look like if the bake painted it?

<details>
<summary>Check your answer</summary>

About 3 texels, and 6 pixels. It would be a blurred spot with corners.

</details>

So the *draw* adds the sun, in the fragment shader, where every pixel knows its own
direction. Then it is sharp, however coarse the cube is. There is another reason, too. Later
chapters let water and metal reflect the cube, and they add the reflection of the sun by
themselves. With a sun in the cube they would show two.

**How bright is it?** Chapter 16 said how much light a small thing brings that covers the
solid angle Ω: *E* = *L* · Ω. Here you know *E*, and look for *L*. A disk whose edge is the
angle *r* away from its middle covers

$$ \Omega = 2\pi\thinspace(1 - \cos r) \approx \pi r^2 $$

**Work it out:** for the sun *r* = 0.265° = 0.00463, and in this scene *E* = (2.83, 2.67,
2.51). How bright is the disk?

<details>
<summary>Check your answer</summary>

Ω = 0.0000672, so *L* is about (42,000, 39,700, 37,400).

</details>

A sun twice as strong would have a disk above 65,504, the largest half float. That becomes
infinity, and the curves "Reinhard" and "ACES" make nonsense of it. So the disk is kept
below 60,000.

`Draw` needs the direction of the sun and this light, and `Update` knows both. So the class
gets a member that carries them over, and `Draw` begins with it in place of the empty
`draw{}`:

```cpp
    shared::SkyDrawParameters m_draw{};              // the sun's disk, for Draw
```

```cpp
    shared::SkyDrawParameters draw = m_draw;
```

The size of the sun stands in `Sky.cpp`, first in the namespace:

```cpp
static constexpr float SUN_ANGULAR_RADIUS = glm::radians(0.265f);   // the real sun is 0.53 degrees across
```

<a id="ch23-sun-disk"></a>

### Attempt CH23-sun-disk: a sun of the right strength

**In `Update`**, below `toSun`, fill `m_draw`:

- `toSun` gets the direction to the sun in its first three numbers, and in `w` the *cosine*
  of the disk's radius.
- `sunRadiance` gets *E* / Ω, for each color, and not more than 60,000.

**In `Sky.frag.glsl`**, which now also reads the push constants, add the disk to what the cube says:

- A pixel is in the disk if the angle between its direction and the sun is smaller than *r*.
  You need no angle for that, only cosines. Which way round is the comparison?
- Make the edge soft, over about two pixels. `fwidth` says how much a value changes from one
  pixel to the next.
- The sky behind the disk is bright, too. The *sum* must not get above 65,504.

**Acceptance:** Checkpoint 7.

**Transfer:** another star brings the same amount of light, but it is 5° wide. How bright is
its disk?

<details>
<summary>Hint 1: cosines run backwards</summary>

The cosine is 1 in the middle of the sun, and it gets smaller as you go away from it. So
inside means *larger* than the cosine of the radius.

</details>

<details>
<summary>Hint 2: a soft edge</summary>

`smoothstep(edge - w, edge + w, x)` goes from 0 to 1 around the edge. Take for *w* what the
cosine changes within one pixel.

</details>

<details>
<summary>Hint 3: <code>fwidth</code> may be 0</summary>

Where the cosine hardly changes from pixel to pixel, 32 bits can give the same number twice.
`smoothstep` needs two different edges. So take at least 1e-7.

</details>

<details>
<summary>Worked solution: the disk in <code>Update</code> and in the shader</summary>

```cpp
    // Section 6: the sun's disk, for Draw. L = E / solid angle, kept below the largest half float.
    const float solidAngle = glm::two_pi<float>() * (1.0f - std::cos(SUN_ANGULAR_RADIUS));
    m_draw.toSun       = glm::vec4(toSun, std::cos(SUN_ANGULAR_RADIUS));
    m_draw.sunRadiance = glm::vec4(glm::min(inputs.sunIrradiance / solidAngle, glm::vec3(60000.0f)), 0.0f);
```

`Sky.frag.glsl`, whole:

```glsl
// Shaders/Sky/Sky.frag.glsl - Chapter 23: the sky behind everything. Each pixel looks up its own view
// direction in the cube, and the sun's disk is added on top.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "SkyTypes.h"   // SkyDrawParameters

layout(location = 0) in  vec3 viewDirection;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform samplerCube sky;

layout(push_constant) uniform DrawBlock
{
    SkyDrawParameters draw;
};

void main()
{
    vec3 direction = normalize(viewDirection);
    vec3 radiance  = texture(sky, direction).rgb;

    // Section 6: the sun's disk, drawn here rather than baked, so it is sharp at any cube size. Its edge
    // is softened over two or three pixels: fwidth says how much the cosine changes from pixel to pixel.
    float cosAngle = dot(direction, draw.toSun.xyz);
    float edge     = max(fwidth(cosAngle), 1e-7);   // never zero: smoothstep needs two different edges
    float disk     = smoothstep(draw.toSun.w - edge, draw.toSun.w + edge, cosAngle);
    radiance += disk * draw.sunRadiance.rgb;

    // Each term is a half float, but their sum need not be: the disk's 60000 over a sky brighter than 5504
    // passes the largest half, 65504, and past it a GPU stores either 65504 or infinity, which a tone curve
    // turns into NaN. 65504 is what both store up to 65520, so nothing that fits changes.
    outColor = vec4(min(radiance, vec3(65504.0)), 1.0);
}
```

**The transfer.** Its solid angle is 89 times as large. So each piece of it needs only 1/89
of the light: about (470, 450, 420).

This sky draws every sun 0.53° wide, whatever a file says about its `angle`. It does not
hear of it, because Chapter 16's `LightItem` does not carry it.

</details>

### Checkpoint 7: a sun

Build, choose **Fly**, turn round and look up. The glow is white in the middle, as before.
No disk is to be seen.

**Work it out:** right beside the disk the sky has about 1.46 in each color, and the disk
has about 40,000. Which bytes do the two get on the screen? Which slider in the "Tone
mapping" window can tell them apart, and what are the bytes when you set it to −3?

<details>
<summary>Check your answer</summary>

Both are above 1, so both are 255: white in front of white. It is the exposure that you
need. At −3 stops the screen shows an eighth of the light. The sky beside the disk falls to
0.18, and that is the byte 118. The disk still has 5,000, so it stays white.

</details>

Set **Exposure (stops)** to −3. Now a small white disk with a clean edge stands in the
middle of a grey glow, 6 pixels wide. Make the field of view smaller, and it gets larger and
stays round and sharp. Then set the exposure back to 0.

A black dot in its place, with the curve "Reinhard" or "ACES" and perhaps on one graphics
card only, means that a number got above the largest half float. ("Raw" shows such a number
as white.)

---

## 7. Behind everything: `Update` and `Draw`

The sky is worked out once, when the demo is opened. But a sun moves.

### A day in twenty seconds

So the demo has to call `Update`, in every frame. Take the call out of `Initialize`, which
ends now with

```cpp
    // Until a demo brings a picture of its own, the sky shows this one.
    return SetEnvironment(makeTestEnvironment(1024, 512));
}
```

and put it into the `Record` of the cubes, before the scene pass, because a dispatch is not
allowed inside of one. This sun goes round in twenty seconds. (`CubesDemo.cpp` includes
`<glm/gtc/constants.hpp>`.)

```cpp
    // For now: a day in twenty seconds. The sun rises behind the starting camera and sets in front of it.
    const float     hour  = glm::two_pi<float>() * m_time / 20.0f;
    const glm::vec3 toSun = glm::normalize(glm::vec3(0.5f * std::cos(hour), std::sin(hour), 0.87f * std::cos(hour)));
    m_sky.Update(commandBuffer, { .sunDirection  = -toSun,
                                  .sunIrradiance = glm::pi<float>() * glm::vec3(0.90f, 0.85f, 0.80f) });
```

Build with validation on, and run it. The day passes. **And the validation layer
complains:** `SYNC-HAZARD-WRITE-AFTER-READ`, at `vkQueueSubmit2`. (If it says nothing, its
setting for what shaders read is off: Chapter 20, section 5. Turn it on first.)

**Work it out:** the first barrier in `Update` says `NONE` for what came before. Who was it
that read the cube, and may still be reading it? Which stage does the barrier have to name,
and which access?

<details>
<summary>Check your answer</summary>

The draw of the *last* frame. Two frames are on their way at once. While this one begins to
fill the cube, the graphics card may still be drawing the sky of the one before, out of the
same cube.

So the bake has to wait for the `FRAGMENT_SHADER`. The access stays `NONE`: a read leaves
nothing behind that would have to be made visible.

</details>

Section 3 said "nobody has used the cube yet", and that was true, once.

Name one more stage while you are at it: `COMPUTE_SHADER`, in the source of the first
barrier and in the destination of the second. Nothing in this chapter reads the cube in a
compute shader. But the next one does, and so do the clouds in Chapter 28. They will find
the cube ready.

### Only if something has changed

Now stop the sun: write `const float hour = 1.0f;`. The picture stands still, and still 1.6
million invocations fill the same cube with the same colors in every frame.

<a id="ch23-refill"></a>

### Attempt CH23-refill: fill it only when that changes something

`Update` should record its dispatch and both barriers only if the cube would come out
different from what is in it.

- What does the content of the cube depend on? You have collected it all in one place already.
- Keep a copy of it from the last time, `m_baked`, and a `bool m_cubeValid`, which is false
  as long as nothing is in the cube.
- `SetEnvironment` brings a new picture. Would your comparison notice that? What do you have
  to do there, and what in `Shutdown`?
- `m_draw` is not in the cube. It belongs to every frame.

For the check, put this line where the filling happens:

```cpp
        Log::info("Sky: the cube is filled.");   // for checkpoint 8 only
```

**Acceptance:** Checkpoint 8.

**Transfer:** in Environment mode, which is coming in the next section, somebody moves the
sun. Is the cube filled again? Does it have to be? What would you change?

<details>
<summary>Hint 1: everything that goes into the shader</summary>

It is `bake`, the push constants. If they are the same as last time, and so is the picture,
the result is the same.

</details>

<details>
<summary>Hint 2: comparing two structs</summary>

`std::memcmp(&bake, &m_baked, sizeof(bake))` compares all the bytes. That is allowed here
because every byte has been written. This is what the two fields called `padding` are for.
In a gap that the compiler makes by itself stands anything at all.

</details>

<details>
<summary>Hint 3: the picture is not in the struct</summary>

A new picture changes no push constant. So `SetEnvironment` has to say it another way: what
is in the cube does not count any more.

</details>

<details>
<summary>Worked solution: <code>Update</code> with a memory</summary>

In `Sky.h`:

```cpp
    // What the cube holds now, so Update can tell whether anything changed (section 7).
    shared::SkyBakeParameters m_baked{};
    bool                      m_cubeValid = false;   // false until the first bake, and after SetEnvironment
```

In `Update`, everything after `bake`:

```cpp
    const bool changed = !m_cubeValid || std::memcmp(&bake, &m_baked, sizeof(bake)) != 0;
    if (changed)
    {
        // Section 7, before: a write after a read. The last reader was a draw's fragment shader - last
        // frame's, perhaps still running - or a later chapter's compute shader. Every texel is rewritten,
        // so the old contents can go: UNDEFINED.
        transitionImage(commandBuffer, m_cube,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_bakePipeline);
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_bakeLayout, 0, 1, &m_bakeSet, 0, nullptr);
        vkCmdPushConstants(commandBuffer, m_bakeLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(bake), &bake);
        const uint32_t groups = groupCount(SKY_FACE_SIZE, SKY_BAKE_GROUP_SIZE);
        vkCmdDispatch(commandBuffer, groups, groups, 6);   // z: one slice of workgroups per face

        // Section 7, after: a read after a write. The draw samples the cube in its fragment shader; a later
        // chapter may sample it in a compute shader. Both wait, and both see the bake's writes.
        transitionImage(commandBuffer, m_cube,
                        VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                        VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);

        m_baked     = bake;
        m_cubeValid = true;
    }
}
```

In `SetEnvironment`, before its last `return`, and in `Shutdown` as well:

```cpp
    m_cubeValid = false;   // whatever else Update sees, the next one fills the cube
```

**The transfer.** Yes, it is filled again, and for nothing: `toSun` is in the struct, but
the picture does not care. It costs a little, and the result is right. If it bothers you,
put zeros into those fields that the mode does not read, before you compare.

</details>

### Checkpoint 8: day and night

Build, and open **Cubes**, first with the moving sun and then with the one that stands still
(`hour = 1.0f`). **Predict** how often "the cube is filled" stands in the log, each time.

<details>
<summary>What you see</summary>

Once in every frame, and once in all.

</details>

With the moving sun the sky gets bright, the horizon in front of you turns orange when the
sun goes down there, and then it is night, all within twenty seconds. The validation layer
is silent.

**And something is not right after sunset. What is it, and which line does it?**

<details>
<summary>Check your answer</summary>

You still see the sun, a white dot that wanders down over the dark ground. The shader adds
the disk wherever a pixel looks towards the sun, and does not ask whether the ground is in
between.

</details>

**Repair it.** One more line in that shader is enough. What does every pixel know that can
help here?

<details>
<summary>The line</summary>

How high it looks. `direction.y` is 0 at the horizon, and negative below it (section 1). The
painted ground comes in a little below 0, so the disk may end there, too. This goes below
`disk` in `Sky.frag.glsl`:

```glsl
    disk *= smoothstep(-0.005, 0.0, direction.y);   // no sun below the horizon
```

</details>

Build, and watch one more evening with the moving sun. The dot ends at the horizon.

Take the line with the log out again. The sun of the cubes gets its place in the next section.

### `Draw`: last, and behind everything

The sky is the last thing in the scene pass, at a depth of 1.0, with `LESS_OR_EQUAL` (section 1).

**Work it out:**

1. You could draw it *first*, and the cubes over it. The picture would be the same. What
   would it cost?
2. With 4x MSAA a pixel at the edge of a cube has four samples, two on the cube and two
   beside it. What do the four hold when they are resolved? And what would the pixel look
   like if the sky came only *after* the resolve?

<details>
<summary>Check your answers</summary>

1. The sky's shader would run for every pixel of the screen, and wherever a cube comes to
   lie over it, that work is lost. The graphics card tests the depth *before* it runs a
   fragment shader. So where a cube is already, the shader of the sky does not run at all.
2. Two samples have the color of the cube, two that of the sky, and their mean is a smooth
   edge. After the resolve a pixel has only one color and one depth. The color is a mixture
   of the cube and the dark color of the clear. The depth is the farthest of the four, so
   1.0 (Chapter 18). So the sky passes there and covers the whole pixel, and the edge is as
   hard as without MSAA. (A graphics card that cannot take the farthest one keeps the first
   of the four. Then some of these pixels keep the dark mixture.)

</details>

`Draw` binds its own pipeline and its own set 0, and that is not the scene's. Whoever draws
something after it in the same pass has to bind their own again. The demos of this chapter
have the sky last, so the question does not come up.

### The cube for others

Later shaders want to look into the cube as well: water that reflects the sky, or the
clouds. For them the class gives out the view and the sampler, in `Sky.h` below `Draw`:

```cpp
    // For a later chapter's shader that samples the sky, such as water reflecting it. From Initialize on
    // the cube is in SHADER_READ_ONLY_OPTIMAL (section 3); once the sky is on and Update has run, it holds
    // world-space radiance, exposure included, without the sun's disk (section 6).
    VkImageView CubeView() const    { return m_cubeView; }      // VK_IMAGE_VIEW_TYPE_CUBE
    VkSampler   CubeSampler() const { return m_cubeSampler; }
```

---

## 8. One setting, and the first demo

Which sky you see is not for a demo to decide. It is a look that the engine offers to all of
them, like the exposure from Chapter 16. So it is one setting with one panel, and each demo
gets it with its frame.

`Source/PillowFort/VulkanGraphics/SkySettings.h`:

```cpp
// Source/PillowFort/VulkanGraphics/SkySettings.h
#pragma once

#include <cstdint>

namespace pf::vulkan_graphics {

// The values match SKY_MODE_* in SkyTypes.h, which the bake shader reads.
enum class SkyMode : int32_t
{
    Off         = 0,   // no sky: each demo's clear color, as before this chapter
    SunSky      = 1,   // section 6: computed from the demo's sun
    Environment = 2,   // section 4: an HDR image - a USD dome light's, or the built-in test image
};

// One for the whole engine: VulkanRenderer keeps it, Main draws its panel, and every demo's Record
// receives a copy in RecordContext::sky.
struct SkySettings
{
    SkyMode mode          = SkyMode::Off;
    float   exposureStops = 0.0f;   // brightens or darkens the sky alone, by 2^stops
};

// The sky's controls: a "Sky" section of Chapter 16's "Tone mapping" window. Defined in SkySettings.cpp;
// true if anything changed.
bool drawSkyPanel(SkySettings& settings);

} // namespace pf::vulkan_graphics
```

The sky has an exposure of its own, in stops. It makes the sky brighter or darker, and not
the scene. (From Chapter 24 on the sky lights the scene, and then it changes that light,
too.)

### The panel

Its rows go into the window "Tone mapping" that Chapter 16 made, under a heading that is
closed at first. ImGui has a way for that: another `Begin` with the same name adds to the
same window.

**Write `drawSkyPanel`**, in `SkySettings.cpp`: a list with the three modes, and a slider
from −10 to 10 stops. A number that somebody types can lie outside of the range. 2²⁰⁰ is
infinity, and infinity times a black piece of the sky is not a number. So this slider gets
`ImGuiSliderFlags_AlwaysClamp`, which holds typed numbers in the range as well.

**Work it out:** in `main`, does this panel have to come before `drawToneMappingPanel` or after it?

<details>
<summary>Check your answer, and the panel</summary>

After it. The first `Begin` of a window decides about its place and its flags.

```cpp
bool drawSkyPanel(SkySettings& settings)
{
    bool changed = false;
    // A second Begin with the same name adds to the window the first one made: the sky's controls go in
    // Chapter 16's "Tone mapping" window, under a header that starts closed. Both are how the engine
    // turns the scene's light into the picture; neither belongs to a demo.
    if (ImGui::Begin("Tone mapping") && ImGui::CollapsingHeader("Sky"))
    {
        int mode = static_cast<int>(settings.mode);
        changed |= ImGui::Combo("Mode", &mode, "Off\0Sun sky\0Environment\0");
        settings.mode = static_cast<SkyMode>(mode);
        // AlwaysClamp: a number typed with Ctrl+click stays in range, too. 2^200 is infinity, and infinity
        // times a black sky is not a number.
        changed |= pf::debug_panels::sliderFloat("Sky exposure", &settings.exposureStops, -10.0f, 10.0f, "%.1f stops",
                                                 ImGuiSliderFlags_AlwaysClamp);
    }
    ImGui::End();
    return changed;
}
```

`SkySettings.cpp` includes `SkySettings.h`, `"PillowFort/DebugPanels/DemoPanel.h"` and
`<imgui.h>`. The function is in `namespace pf::vulkan_graphics`.

</details>

### The way to the demo

**Write it** after the pattern of the tone mapping. `VulkanRenderer` keeps the settings and
gives them out with `skySettings()`. `RecordContext` gets a copy, `sky`, and `recordFrame`
fills it in. `main` shows the panel.

<details>
<summary>Four small changes</summary>

```cpp
// VulkanRenderer.h: the include, a public function beside toneMapping(), and a member beside m_toneMapping.
#include "PillowFort/VulkanGraphics/SkySettings.h"
SkySettings& skySettings() { return m_skySettings; }   // what every demo's sky shows
SkySettings m_skySettings;
```

```cpp
// Demo.h: the include, and in RecordContext after `targets`.
#include "PillowFort/VulkanGraphics/SkySettings.h"
vulkan_graphics::SkySettings  sky;   // what the sky shows, from its panel
```

```cpp
// VulkanRenderer.cpp, recordFrame, in the call of m_demo->Record after `.targets`.
.sky           = m_skySettings,
```

```cpp
// Main.cpp, right after drawToneMappingPanel.
vulkan_graphics::drawSkyPanel(renderer.skySettings());
```

</details>

### What the sky does with it

`Sky.h` includes `"PillowFort/VulkanGraphics/SkySettings.h"`. The mode is a member, because
`Draw` has to know it, too:

```cpp
    SkyMode                   m_mode      = SkyMode::Off;
```

```cpp
    // In Record, before the scene pass. Fills the cube again only when the settings or the inputs changed,
    // and leaves it ready to be read by fragment and compute shaders.
    void Update(VkCommandBuffer commandBuffer, const SkySettings& settings, const SkyInputs& inputs);
```

**`Update`** begins with this now, in place of everything above the `bake` struct. There is
a disk only in the sky with a sun, and a `w` of 2 means "none": no cosine is that large.

```cpp
void Sky::Update(VkCommandBuffer commandBuffer, const SkySettings& settings, const SkyInputs& inputs)
{
    m_mode = settings.mode;
    if (m_mode == SkyMode::Off) { return; }

    const float     exposure = std::exp2(settings.exposureStops);
    const glm::vec3 toSun    = -glm::normalize(inputs.sunDirection);   // the shaders look TOWARD it

    // Section 6: the sun's disk, for Draw. L = E / solid angle, kept below the largest half float.
    m_draw.toSun       = glm::vec4(toSun, 2.0f);   // w = 2: no disk (no cosine is that large)
    m_draw.sunRadiance = glm::vec4(0.0f);
    if (m_mode == SkyMode::SunSky)
    {
        const float solidAngle = glm::two_pi<float>() * (1.0f - std::cos(SUN_ANGULAR_RADIUS));
        m_draw.toSun.w         = std::cos(SUN_ANGULAR_RADIUS);
        m_draw.sunRadiance     = glm::vec4(glm::min(inputs.sunIrradiance / solidAngle * exposure,
                                                    glm::vec3(60000.0f)), 0.0f);
    }
```

In `bake` two values are no longer fixed:

```cpp
        .mode                = static_cast<uint32_t>(m_mode),
        .exposure            = exposure,
```

**`Draw`** does nothing when the sky is off. This is its first line, and `Shutdown` sets the
mode back to `Off`:

```cpp
    if (m_mode == SkyMode::Off) { return; }
```

**The bake** multiplies by the exposure, in place of its last line. The upload has cut off
the picture at the largest half float, but the brightness of the dome and the exposure come
after that. So the result is cut off once more:

```glsl
    // Half float holds 65504 at most; past it is infinity. The upload clamped the image, but the dome's
    // brightness and the exposure (up to 2^10) multiply in after that, so the result is clamped again.
    imageStore(cube, texel, vec4(min(radiance * bake.exposure, vec3(65504.0)), 1.0));
```

### The cubes, at last

The cubes keep a sun that stands still. In `Record`, in place of the lines for now:

```cpp
    // Chapter 23: the cubes are not lit, so the sky gets a sun of its own - Chapter 11's, as the scene
    // graph has it. Before the scene pass: a bake is a compute dispatch.
    const glm::vec3 toSun = glm::normalize(glm::vec3(0.4f, 1.0f, 0.3f));
    m_sky.Update(commandBuffer, frame.sky,
                 { .sunDirection   = -toSun,
                   .sunIrradiance  = glm::pi<float>() * glm::vec3(0.90f, 0.85f, 0.80f) });
```

<a id="sky-cubes-checkpoint"></a>

### Checkpoint 9: three skies

Run `GenerateProjects.bat`, build, and open **Cubes**. Open **Sky** in the "Tone mapping" window.

- **Off**: the cubes on their dark color, as before this chapter.
- **Sun sky**: daylight. This is it, from the starting camera, with 4x MSAA:

![The Cubes demo under Sun sky from its starting camera: a field of boxes, seen from above, whose colors run around the field: blue at the left, violet and pink in front, orange at the right, and teal, green and olive at the back. Along the top of the picture a band of blue sky brightens to a pale line at the horizon, and below it the sky's flat brown ground fills the rest of the background.](images/23-cubes-sun-sky.png)

- **Environment**: the six names.
- **Sky exposure** changes the sky, and the cubes stay as they are. "Exposure (stops)" above
  it changes both.
- Go from one sky to the next, open another demo, come back, and close the program. The
  validation layer stays silent.

<details>
<summary>If you want it: a sky from the command line</summary>

The finished program of this guide reads `--sky off`, `--sky sun` and `--sky environment` at
the start, and later chapters use that in their commands. If you want it now, it goes the
way of `--demo` in `Main.cpp`. `LaunchSettings` gets `std::string sky;`, and `parseSettings`
a branch:

```cpp
        else if (key == "--sky") { settings.sky = value; }
```

In `main`, after the renderer is initialized:

```cpp
    if (settings.sky == "sun")         { renderer.skySettings().mode = vulkan_graphics::SkyMode::SunSky; }
    if (settings.sky == "environment") { renderer.skySettings().mode = vulkan_graphics::SkyMode::Environment; }
```

</details>

The sky is complete, and this is a good place to stop for a day. Part 2 is about the other demos.

---

<a id="sky-every-scene"></a>

# Part 2 — Every scene (sections 9–11)

## 9. The other demos

Meshes, Scene graph and Particles get their sky by the same few lines. **Write them** as you
did in Cubes: the include, the member, `Initialize`, `Shutdown`, and the two calls in
`Record`. Only two things are different from demo to demo:

- **Which sun?** Meshes and Scene graph have one already. It is the `LightItem` that they
  hand to `WriteLights`. Which of its fields are what `SkyInputs` wants?
- **Where in `Record`?** `Update` comes before the scene pass, and `Draw` after everything
  solid. The particles are not solid: they blend over what is behind them. And their demo
  measures its time (Chapter 21, section 8). The sky should count as a part of the scene
  there, and not of the simulation. Between which two timestamps does `Update` go?

<details>
<summary>Check your answers, and the lines</summary>

`direction` is the way in which the light travels, and `emission` of a sun is its
irradiance. So the sky gets the same sun that lights the scene. In Meshes and in Scene
graph, after `PrepareDraws`:

```cpp
    m_sky.Update(commandBuffer, frame.sky,
                 { .sunDirection   = sun.direction,                          // Chapter 23
                   .sunIrradiance  = sun.emission });
```

and after `RecordDraws`:

```cpp
    m_sky.Draw(commandBuffer, frameData.view, frameData.projection);   // Chapter 23: after the opaque draws
```

In Particles the members have other names: `m_vulkan`, `m_pipelineCache` and `m_formats`.
`Initialize` goes behind the last of the functions that `Setup` calls. Nothing is lit there,
so the sky gets Chapter 11's sun, like that of the cubes, and `ParticlesDemo.cpp` includes
`<glm/gtc/constants.hpp>`. In `Record`, right after the timestamp 3, so that it falls
between 3 and 4, the row `scene`:

```cpp
    // Chapter 23: nothing here is lit, so the sky gets a sun of its own - Chapter 11's.
    const glm::vec3 toSun = glm::normalize(glm::vec3(0.4f, 1.0f, 0.3f));
    m_sky.Update(commandBuffer, frame.sky,
                 { .sunDirection   = -toSun,
                   .sunIrradiance  = glm::pi<float>() * glm::vec3(0.90f, 0.85f, 0.80f) });
```

The sky is solid, so it is drawn in the scene pass, after the ground. The particles come
later, in a pass of their own, and blend over the sky as well:

```cpp
    m_sky.Draw(commandBuffer, frameData.view, frameData.projection);   // Chapter 23: after the ground, before the particles
```

</details>

Not every demo needs one. The triangle, the gradient and Life are flat. The grass gets its
sky in Chapter 25, and the ocean in Chapter 30.

### Checkpoint 10: a sunset that you drag

Build. Whichever sky you choose, it stays when you go from demo to demo, because there is
only one setting. Open **Meshes** with **Sun sky**. Its camera has the sun at its back at
the start. So choose **Fly**, set **Azimuth** to 200, and look up: there is the glow. Then
drag **Elevation** slowly down from 60° to −10°, and follow it. **Predict** what you see at
30°, at 17° and at −6°.

<details>
<summary>What you see</summary>

At 30° the glow begins to turn from white to orange. At 17° the whole sky begins to get
darker. At −6° it is black. (These are the numbers from section 6. The sun itself is gone at
−1°, behind the horizon.)

The spheres and the sky have the same sun, so their lit sides point to the glow.

</details>

Then open **Particles**. By night, with the sky off, the fountain glows. In front of a
bright sky you hardly see it: its light is *added* to what is there already.

---

## 10. The USD viewer: a dome's image, and the deferred path

### Keeping the picture

Chapter 16 read the picture of a `DomeLight`, took its average for the ambient light, and
threw it away. Now it stays. It goes the way of Chapter 15's textures: the scene has a list
of them, and the light has a number.

In `Light.h`, after `domeTextureAverage`:

```cpp
    uint32_t  environment = NO_ENVIRONMENT;  // Dome (Chapter 23): the image itself, in the Scene's list
```

In `Scene.h`, before `AddLight`, and after `m_lights`:

```cpp
    // Chapter 23: dome lights' images. A Light refers to one by index (Light::environment).
    uint32_t                AddEnvironment(EnvironmentImage image);   // returns its index
    const EnvironmentImage& GetEnvironment(uint32_t environment) const;
```

```cpp
    std::vector<EnvironmentImage> m_environments;   // Chapter 23: decoded, CPU-side, like m_textures
```

(If you have been in Chapter 45, you have all of this already. Keep it once, and go on with
the importer.)

**Write the two functions**, after the pattern of `AddTexture`, and then
**`importDomeEnvironment`** in `UsdImport.cpp`, above `importLight`:

```cpp
static uint32_t importDomeEnvironment(ImportContext& context, const tinyusdz::DomeLight& dome);
```

- It begins like Chapter 16's `domeTextureAverage`: find the name of the file, read it,
  decode it. If something is missing it returns `NO_ENVIRONMENT` and says nothing, because
  the other function has said it already.
- Then it copies the floats into an `EnvironmentImage` and gives that to the scene.
- Your sky understands only lat-long. `inputs:texture:format` says what the picture is, and
  TinyUSDZ leaves it unread in `dome.props` (Chapter 16, section 3). It is a *token* there,
  USD's type for a word out of a fixed list. Read it like the numbers of Chapter 16, into a
  `tinyusdz::value::token`; `.str()` is its text. (A `std::string` compiles as well, and
  never gets a value.) `latlong` is good, and so is `automatic`, which means that the file
  decides, and an `.hdr` is lat-long. Anything else gets a warning and no sky.

The branch for the dome in `importLight` gets one line, after the average:

```cpp
        light.environment        = importDomeEnvironment(context, *dome);   // Chapter 23: for the sky
```

<details>
<summary>The two functions, and <code>importDomeEnvironment</code></summary>

```cpp
uint32_t Scene::AddEnvironment(EnvironmentImage image)
{
    m_environments.push_back(std::move(image));   // tens of megabytes of floats: moved, not copied
    return static_cast<uint32_t>(m_environments.size() - 1);
}

const EnvironmentImage& Scene::GetEnvironment(uint32_t environment) const { return m_environments.at(environment); }
```

`UsdImport.cpp` includes `<cstring>` for `std::memcpy`:

```cpp
// UsdImport.cpp - file scope, above the namespace block (Chapter 23). A dome light's lat-long image,
// decoded into the scene for the sky to show; NO_ENVIRONMENT when it has none that can be used. It
// reads the same file domeTextureAverage does, once more: that average stays Chapter 16's ambient.
static uint32_t importDomeEnvironment(ImportContext& context, const tinyusdz::DomeLight& dome)
{
    tinyusdz::value::AssetPath asset;
    const auto file = dome.file.get_value();
    if (!file || !file.value().get_default(&asset) || asset.GetAssetPath().empty()) { return pf::scene::NO_ENVIRONMENT; }

    // inputs:texture:format stays in the prim's props in TinyUSDZ v0.9.4 (Chapter 16 section 3). The
    // sky reads lat-long images only; "automatic" means the file decides, and an .hdr is lat-long.
    const auto format = dome.props.find("inputs:texture:format");
    tinyusdz::value::token formatName;
    if (format != dome.props.end() && format->second.is_attribute() &&
        format->second.get_attribute().get_value(&formatName) &&
        formatName.str() != "latlong" && formatName.str() != "automatic")
    {
        Log::warning(std::format("Dome light image {} is {}, not lat-long; the sky will not show it.",
                                 asset.GetAssetPath(), formatName.str()).c_str());
        return pf::scene::NO_ENVIRONMENT;
    }

    const std::vector<uint8_t> bytes = readAssetBytes(context, asset.GetAssetPath());
    auto decoded = tinyusdz::image::LoadImageFromMemory(bytes.data(), bytes.size(), asset.GetAssetPath());
    if (bytes.empty() || !decoded || decoded.value().image.format != tinyusdz::Image::PixelFormat::Float ||
        decoded.value().image.channels != 4)
    {
        return pf::scene::NO_ENVIRONMENT;   // domeTextureAverage has already said why
    }
    const tinyusdz::Image& image = decoded.value().image;
    pf::scene::EnvironmentImage environment{
        .name   = asset.GetAssetPath(),
        .width  = static_cast<uint32_t>(image.width),
        .height = static_cast<uint32_t>(image.height),
        .pixels = std::vector<float>(static_cast<size_t>(image.width) * image.height * 4),
    };
    std::memcpy(environment.pixels.data(), image.data.data(), environment.pixels.size() * sizeof(float));
    return context.scene.AddEnvironment(std::move(environment));
}
```

</details>

### In the viewer

The viewer gets a sky like every other demo, and remembers the node of the dome.
`UsdViewerDemo.h` includes `"PillowFort/VulkanGraphics/Sky.h"`, and has beside `m_ready`
(after Chapter 45 the second of them is there already):

```cpp
    vulkan_graphics::Sky m_sky;                              // Chapter 23
    scene::NodeIndex     m_domeNode = scene::INVALID_NODE;   // whose picture the sky shows
```

Two small functions at file scope answer two questions about the scene. Which is the first
dome that has a picture? And is a node visible, with everything above it?

```cpp
// Demos/UsdViewer/UsdViewerDemo.cpp - file scope, above the namespace block (Chapter 23). The first dome
// light that kept an image: the one the sky's Environment mode shows. INVALID_NODE when there is none.
static pf::scene::NodeIndex findDomeNode(const pf::scene::Scene& scene)
{
    for (pf::scene::NodeIndex node = 0; node < scene.NodeCount(); ++node)
    {
        const uint32_t light = scene.GetNode(node).light;
        if (light != pf::scene::NO_COMPONENT && scene.GetLight(light).type == pf::scene::LightType::Dome &&
            scene.GetLight(light).environment != pf::scene::NO_ENVIRONMENT)
        {
            return node;
        }
    }
    return pf::scene::INVALID_NODE;
}
```

```cpp
// File scope, above the namespace block (Chapter 23). Whether a node is shown: it and every node above
// it visible, the rule Chapter 12's CollectDraws and Chapter 16's CollectLights apply by skipping subtrees.
static bool isShown(const pf::scene::Scene& scene, pf::scene::NodeIndex node)
{
    for (; node != pf::scene::INVALID_NODE; node = scene.GetNode(node).parent)
    {
        if (!scene.GetNode(node).visible) { return false; }
    }
    return true;
}
```

At the end of `Setup`, before `m_ready = true`, the sky is made, and it gets the picture, if
there is one:

```cpp
    // Chapter 23: the sky, and the file's dome image for its Environment mode, when there is one.
    if (auto result = m_sky.Initialize(m_context.vulkan, m_context.pipelineCache, m_context.formats); !result)
    {
        return result;
    }
    m_domeNode = findDomeNode(m_scene);
    if (m_domeNode != scene::INVALID_NODE)
    {
        const scene::Light& dome = m_scene.GetLight(m_scene.GetNode(m_domeNode).light);
        if (auto result = m_sky.SetEnvironment(m_scene.GetEnvironment(dome.environment)); !result)
        {
            return result;
        }
    }
```

`Teardown` gives it back, before the scene renderer, and forgets the node. The next file has
other nodes, and if its `Setup` fails, the panel must not ask for the old one:

```cpp
    m_domeNode = scene::INVALID_NODE;
    m_sky.Shutdown();   // Chapter 23
```

The panel says which picture it is, below the row with the light gizmos:

```cpp
        ImGui::Text("Sky image: %s", m_domeNode != scene::INVALID_NODE    // Chapter 23
                        ? m_scene.GetEnvironment(m_scene.GetLight(m_scene.GetNode(m_domeNode).light).environment).name.c_str()
                        : "none in this file (the test image)");
```

<a id="ch23-dome"></a>

### Attempt CH23-dome: a sky that turns with its node

A dome light is a node. Somebody can turn it, and the sky has to turn with it. Write what
`Record` hands to `m_sky.Update`, right after `WriteLights`:

- **The sun** is the first `Distant` light in `m_lights`, the one that throws the shadows. A
  file may have no sun. Then leave the two fields of `SkyInputs` as they are: their default
  is no light, and so there is no daylight.
- **`worldToEnvironment`** takes a direction in the world to the same direction in the
  *picture*. You have the world matrix of the node, `dome.world`. It may have a scale in it:
  the node of a file in centimetres has 0.01.
- **`environmentRadiance`** is how bright the dome is. `resolveLight` works that out, but it
  also multiplies by the average of the picture, and the sky shows the picture itself.
- A hidden dome gives no light.

**Acceptance:** Checkpoint 11.

**Transfer:** you forget to normalize the columns, in a file in centimetres. So the matrix
still has the 0.01 in it. What does the sky look like then? Look at `latLongUv` for the
answer.

<details>
<summary>Hint 1: which way round?</summary>

The node's matrix takes a direction of the dome to the world. The bake stands in the world
and asks for the dome. That is the way back.

</details>

<details>
<summary>Hint 2: only the rotation</summary>

The first three columns are the axes of the dome, as long as its scale. Normalize each, and
you have a rotation.

</details>

<details>
<summary>Hint 3: two short cuts</summary>

The inverse of a rotation is its transpose. And a copy of the light whose
`domeTextureAverage` is (1, 1, 1) has an `emission` without the average in it.

</details>

<details>
<summary>Worked solution: the sky's inputs</summary>

```cpp
    // Chapter 23: the sky's sun is the scene's - the first distant light, the one Chapter 16 made the sun.
    vulkan_graphics::SkyInputs skyInputs{};
    const auto sun = std::find_if(m_lights.begin(), m_lights.end(), [](const scene::LightItem& light) {
        return light.type == scene::LightType::Distant;
    });
    if (sun != m_lights.end())
    {
        skyInputs.sunDirection  = sun->direction;
        skyInputs.sunIrradiance = sun->emission;
    }
    // Its environment is the dome's image, turned as the dome's node is turned and as bright as the dome:
    // resolveLight's dome radiance, with Chapter 16's image average left out. A hidden dome gives no light.
    if (m_domeNode != scene::INVALID_NODE)
    {
        const scene::Node& dome = m_scene.GetNode(m_domeNode);
        scene::Light unaveraged = m_scene.GetLight(dome.light);
        unaveraged.domeTextureAverage = glm::vec3(1.0f);
        const glm::mat3 domeToWorld(glm::normalize(glm::vec3(dome.world[0])), glm::normalize(glm::vec3(dome.world[1])),
                                    glm::normalize(glm::vec3(dome.world[2])));   // the columns are its axes (Chapter 12)
        skyInputs.worldToEnvironment  = glm::transpose(domeToWorld);              // a rotation's inverse
        skyInputs.environmentRadiance = isShown(m_scene, m_domeNode) ? scene::resolveLight(unaveraged, dome.world).emission
                                                                     : glm::vec3(0.0f);
    }
    m_sky.Update(commandBuffer, frame.sky, skyInputs);
```

**The transfer.** Every direction comes out a hundred times too short. `atan` does not mind,
because it only looks at the ratio of *x* and *z*. But `asin` gets a *y* that is a hundred
times too small, and takes it for a place close to the horizon. So the colors of the horizon
are drawn out from the zenith down to the ground, as stripes.

</details>

In the branch for the forward path, `Draw` comes after `RecordDraws`:

```cpp
        m_sky.Draw(commandBuffer, frameData.view, frameData.projection);   // Chapter 23: after the opaque draws
```

### Checkpoint 11: a color to the byte

`Assets/Scenes/SkyTest.usda` is a small scene below a dome. Its picture has the colors that
you know, 0.5 + 0.5 · **d**. But this one was not painted by your `latLongDirection`. A
script wrote it, with a mapping of its own (appendix A). So it shows what checkpoint 4 could
not: whether both of your functions make the same mistake.

Its camera looks exactly along −Z, and in the middle of the screen is nothing but sky. (The
last pass of the frame makes the byte 188 out of 0.5.) **Predict**, for **Environment**:

1. the three bytes in the middle of the screen,
2. whether the sky gets redder towards the left edge or towards the right,
3. the three bytes in the middle after you have selected the node `Sky` and turned it by 90°
   about Y.

<details>
<summary>Check your predictions</summary>

1. (188, 188, 0), an olive.
2. Towards the right. There is +X.
3. (255, 188, 188), a pink: the color of +X. A turn of 90° about Y takes +X to −Z, and that
   is where the camera looks.

A screenshot says 187 in place of 188. The file stores its numbers with 8 bits and rounds
them down, so 0.5 comes out a little smaller. Give or take 1 is right.

</details>

Build, open the file in the USD viewer, and look. The panel says "Sky image:
Textures/SkyDirections.hdr".

- If it gets redder to the *left*, both of your functions have *u* the wrong way round. That
  is what checkpoint 4 could not show.
- If the third is (0, 188, 188), the sky turns against its node. Look at Hint 1.

Now choose **Deferred** in the panel "Rendering". The sky is gone.

### The deferred path

Chapter 22's deferred path has no scene pass any more when the sky's turn comes. The
G-buffer pass is over, and the lighting ran in a compute shader. What is left are two
images: the finished color, with the dark clear color where nothing was drawn, and the
depth.

So the sky needs a rendering scope of its own. You have made one for the particles.

<a id="ch23-deferred-sky"></a>

### Attempt CH23-deferred-sky: a pass for the sky alone

Write `Sky::DrawInOwnPass`. In `Sky.h`:

```cpp
    // Draw in a rendering scope of its own, for a demo whose scene pass is already over: Chapter 22's
    // deferred path. One sample only. Leaves the scene's color and depth as endScenePass does.
    void DrawInOwnPass(VkCommandBuffer commandBuffer, const SceneTargets& targets,
                       const glm::mat4& view, const glm::mat4& projection) const;
```

- It draws into the picture that is there. So what has to happen to the color and to the
  depth when the scope begins, and what when it ends?
- Here it comes after `RecordLighting`, whose last two barriers already let a draw follow.
  But it shall work right after a real scene pass, too, and that has no barriers at its end.
  Which two does it need for that? The layouts stay as they are, `COLOR_ATTACHMENT_OPTIMAL`
  and `DEPTH_ATTACHMENT_OPTIMAL`, and the sky only *tests* the depth.
- The scope needs a viewport and a scissor of its own. Inside of it, `Draw` does the rest.
- With more than one sample it would not fit, and the deferred path does not exist there. An
  `assert` says so.

**Acceptance:** Checkpoint 12.

**Transfer:** the lighting pass runs for every pixel anyway. It could look into the cube
itself wherever the depth is still 1.0. What would be better about that, and what worse?

<details>
<summary>Hint 1: loading is reading</summary>

`LOAD` reads what an earlier pass has written, and the blend or the overwrite comes after
that. So the color's barrier goes from a write to a read *and* a write.

</details>

<details>
<summary>Hint 2: a depth that stays as it is</summary>

Load it, and end with `STORE_OP_NONE`: this pass has written nothing. It can stay in its
layout, so there is no way back as with the particles. The barrier names only the reading of
the tests.

</details>

<details>
<summary>Hint 3: who wrote the depth last?</summary>

Without MSAA the depth tests, and with it the resolve, which counts as
`COLOR_ATTACHMENT_OUTPUT` (Chapter 18, section 5). The source of the particles' barrier
names both.

</details>

<details>
<summary>Worked solution: <code>DrawInOwnPass</code></summary>

```cpp
void Sky::DrawInOwnPass(VkCommandBuffer commandBuffer, const SceneTargets& targets,
                        const glm::mat4& view, const glm::mat4& projection) const
{
    if (m_mode == SkyMode::Off) { return; }
    assert(targets.formats.samples == VK_SAMPLE_COUNT_1_BIT);   // a programmer's mistake: section 10

    // Chapter 21's second scope: whatever drew the color last - an earlier scope, or Chapter 22's
    // lighting pass, which leaves it as if one had - must finish before this one loads and writes it.
    transitionImage(commandBuffer, targets.colorImage,
                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                    VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    // The depth is only tested, never written, so it keeps its layout and needs no return trip; the
    // source is Chapter 04's three-part depth source, as in Chapter 21.
    transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT
                        | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);

    // Load both, store the color; the depth is left exactly as it was (STORE_OP_NONE).
    const VkRenderingAttachmentInfo colorAttachment{
        .sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView   = targets.colorView,
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .resolveMode = VK_RESOLVE_MODE_NONE,
        .loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD,
        .storeOp     = VK_ATTACHMENT_STORE_OP_STORE,
    };
    const VkRenderingAttachmentInfo depthAttachment{
        .sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView   = targets.depthView,
        .imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
        .resolveMode = VK_RESOLVE_MODE_NONE,
        .loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD,
        .storeOp     = VK_ATTACHMENT_STORE_OP_NONE,
    };
    const VkRenderingInfo renderingInfo{
        .sType                = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .renderArea           = { { 0, 0 }, targets.extent },
        .layerCount           = 1,
        .colorAttachmentCount = 1,
        .pColorAttachments    = &colorAttachment,
        .pDepthAttachment     = &depthAttachment,
    };
    vkCmdBeginRendering(commandBuffer, &renderingInfo);

    const VkViewport viewport{ 0.0f, 0.0f,
                               static_cast<float>(targets.extent.width),
                               static_cast<float>(targets.extent.height),
                               0.0f, 1.0f };
    const VkRect2D scissor{ { 0, 0 }, targets.extent };
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

    Draw(commandBuffer, view, projection);
    vkCmdEndRendering(commandBuffer);
}
```

In the viewer's `Record`, in the branch for the deferred path, after `RecordLighting`:

```cpp
        m_sky.DrawInOwnPass(commandBuffer, frame.targets, frameData.view, frameData.projection);   // Chapter 23
```

In Chapter 22's table of times the sky has no row of its own. Drawn forward it counts as
"Scene / G-buffer", and on the deferred path as "Lighting". The filling of the cube is in no
row.

**The transfer.** It would save a pass that loads and stores the whole picture. But the
shader of the sky would be there twice, once for each path, and a compute shader has no
`fwidth` for the edge of the sun. And the clouds of Chapter 28 would have to go into it,
too. This way whatever `Draw` learns works on both paths.

</details>

### Checkpoint 12: the same sky twice

Build, open `LightTest.usda` with **Sun sky**, and go from **Forward** to **Deferred** and
back. The sky does not change, and the glows of the lamps still lie over it.

- Make the window larger and smaller on the deferred path.
- Turn on MSAA. The viewer draws forward then, and the sky is still there.

---

## 11. The sky as light, and what comes next

There is no code in this section, only a question that leads on. A sky that you see should
also be the light of the scene.

**Work it out:** open `SkyTest.usda` with **Environment**, and then **Meshes** with **Sun
sky** at sunset. In which of the two does the ambient light fit the sky? And what is wrong
with it even there?

<details>
<summary>Check your answer</summary>

In the first. The ambient light of a dome is the average of its picture (Chapter 16), and
the sky shows this same picture, at the same brightness. In Meshes it is a fixed color from
the panel, and it does not get dark with the sky.

But one color is too little, even if it is the right one. In a real sky the light from above
is blue, and the light from below is that of the ground. A floor and the underside of a ball
should not get the same.

</details>

So each surface has to ask in *its* direction, and everything that it needs for that is in
the cube. The next chapter does it.

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| The sky covers everything | The scene writes no depth ("Depth test" is off in Cubes), or the sky's pipeline does not test it |
| No sky, only the dark clear color | It is off; `Update` is not called; or the triangle lies beyond a depth of 1.0 (`gl_Position.z` has to be `gl_Position.w`) |
| **Sun sky** is black | The demo handed over no sun. A USD file that has lights, but no `DistantLight`, has no daylight: use **Environment** |
| The sky slides when you move | The move of the view matrix is still in `clipToWorld` (section 1) |
| The sky bends when you turn | The direction is normalized in the vertex shader already (section 1) |
| One name is mirrored, and the colors jump at the edges of this face | A row of the face table (section 2) |
| All names are mirrored, or the whole sky is turned | `latLongUv` (section 4) |
| A line from the top of the sky to the bottom, at −Z | The picture's sampler clamps in *u* (section 4) |
| The sky is right until the sun moves | The cube is not filled again, or the second barrier is missing (section 7) |
| The sun is a black hole, or a bright spot flickers | A number above 65,504: the disk, the picture, the result of the bake, or the sum in `Sky.frag.glsl`. One graphics card cuts it off by itself, and another makes infinity of it |
| Hard edges in front of the sky, with MSAA, and perhaps a dark rim here and there | The sky is drawn after the resolve (section 7) |
| Validation speaks of an image layout at `vkCmdDraw` or `vkCmdDispatch` | The bake's set has to say `GENERAL`, and the draw's `SHADER_READ_ONLY_OPTIMAL` (section 3) |

---

## Exit check

Run it under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] In every 3D demo, go through **Off**, **Sun sky** and **Environment**. The choice
      stays when you change the demo.
- [ ] Six names can be read in Cubes. In `SkyTest.usda` the middle of the screen is (187,
      187, 0), give or take 1.
- [ ] Set MSAA to 4x, in Cubes and in Meshes, with **Sun sky**. The edges in front of the
      sky are smooth.
- [ ] Hide the node `Sky` in `SkyTest.usda`, and **Environment** is black. The dome of
      `LightTest.usda` has no picture. There the panel says so, and you see the six names.
- [ ] **Is the second barrier needed?** In `Update`, take
      `VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT` out of its destination, and choose **Sun
      sky**. The layer reports `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDraw`. Put it back.
      (Try it now. After Chapter 24 the layer is silent about this one, because other work
      comes between the two.)

Next: [24 — Image-Based Lighting](24-Image-Based-Lighting.md)

---

## Sources

Per-lesson sources and their limits: [Concept sources](ConceptSources.md#compute-vegetation-and-water).

- The Khronos Group, *Vulkan Specification*, "Cube Map Face Selection" (the table of section
  2) and "Image Views".
- OpenEXR, "Latitude-Longitude Map" in its environment-map documentation, and Pixar, *UsdLux
  DomeLight* schema documentation, which adopts it (section 4).
- A. J. Preetham, P. Shirley, B. Smits, "A Practical Analytic Model for Daylight", SIGGRAPH 1999.
- L. Hosek, A. Wilkie, "An Analytic Model for Full Spectral Sky-Dome Radiance", SIGGRAPH 2012.
- S. Hillaire, "A Scalable and Production Ready Sky and Atmosphere Rendering Technique",
  Eurographics Symposium on Rendering 2020.

---

## Appendix A — `make_sky_test.py`

The script lies at `Assets/Scenes/make_sky_test.py`, with the files that it writes beside
it: `Textures/SkyDirections.hdr`, 512 × 256 pixels, and `SkyTest.usda`. You need it only to
change them. It is plain Python 3, and run again in `Assets/Scenes/` it writes the same
bytes.

| Object | What it is | What it is for |
| --- | --- | --- |
| `Camera` | 1.6 m up and 4 m back, looking along −Z | the middle of the screen is −Z |
| `Floor` | a slab, 6 m square | a surface that faces up |
| `Ball` | a sphere of radius 0.6 at *x* = −1 | all directions at once |
| `Box` | a 1 m cube at *x* = +1 | faces along +Z and −X |
| `Sky` | a `DomeLight` with the picture, not turned, intensity 1 | the way from a file to the cube |

The three solid things wait for Chapter 24. The mapping, in Python:

```python
# Chapter 23 section 4: the direction through the centre of texel (x, y) of a lat-long image, in
# OpenEXR's convention, which UsdLux's DomeLight uses: longitude +pi at the left edge, 0 in the middle;
# latitude +pi/2 at the top.
def direction(x, y):
    longitude = (0.5 - (x + 0.5) / WIDTH) * 2.0 * math.pi
    latitude = (0.5 - (y + 0.5) / HEIGHT) * math.pi
    return (math.cos(latitude) * math.sin(longitude), math.sin(latitude), math.cos(latitude) * math.cos(longitude))
```

and the dome light:

```usda
    # The sky: the image above, unturned, at intensity 1 - so the background shows its values as they are.
    def DomeLight "Sky"
    {
        asset inputs:texture:file = @Textures/SkyDirections.hdr@
        token inputs:texture:format = "latlong"
        float inputs:intensity = 1
    }
```

## Appendix B — `Sky.h`, whole

It has grown in seven sections. To compare:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  The sky: a cube of radiance, filled by compute and drawn behind a scene (Chapter 23)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/Sky.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/Scene/Light.h"
#include "PillowFort/VulkanGraphics/SceneTargets.h"
#include "PillowFort/VulkanGraphics/SkySettings.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include "SkyTypes.h"   // SkyBakeParameters, SKY_FACE_SIZE

#include <glm/glm.hpp>
#include <vulkan/vulkan.h>
#include <vma/vk_mem_alloc.h>

namespace pf::vulkan_graphics {

// What a demo tells its sky each frame. Most demos fill in only the sun.
struct SkyInputs
{
    glm::vec3 sunDirection{ 0.0f, -1.0f, 0.0f };   // the way sunlight travels (Chapter 16), world, unit
    glm::vec3 sunIrradiance{ 0.0f };               // a Distant LightItem's emission; zero: no sun, no daylight
    glm::mat3 worldToEnvironment{ 1.0f };          // Environment: world direction -> the image's own frame
    glm::vec3 environmentRadiance{ 1.0f };         // Environment: multiplies the image
};

// The sky behind a 3D scene. A demo owns one, as it owns a SceneRenderer: Initialize in Setup, Shutdown
// in Teardown, Update before the scene pass and Draw inside it.
class Sky
{
public:
    Sky() = default;
    Sky(const Sky&) = delete;
    Sky& operator=(const Sky&) = delete;

    // The cube, its view and samplers, the bake and draw pipelines, and the built-in test environment
    // (section 5). The draw pipeline is built for `formats`, so it fits the scene pass at any sample count.
    InitializationResult Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                    const SceneFormats& formats);
    void Shutdown();   // device idle first; safe after a partial Initialize

    // Section 4. Optional, after Initialize: the image Environment mode shows, replacing the test image.
    InitializationResult SetEnvironment(const scene::EnvironmentImage& image);

    // In Record, before the scene pass. Fills the cube again only when the settings or the inputs changed,
    // and leaves it ready to be sampled by fragment and compute shaders (section 7).
    void Update(VkCommandBuffer commandBuffer, const SkySettings& settings, const SkyInputs& inputs);

    // Inside the scene pass, after the opaque draws: the sky wherever nothing was drawn (section 7).
    // Nothing at all when the sky is off.
    void Draw(VkCommandBuffer commandBuffer, const glm::mat4& view, const glm::mat4& projection) const;

    // Section 10: Draw in a rendering scope of its own, for a demo whose scene pass is already over -
    // Chapter 22's deferred path, after its lighting pass. One sample only. Leaves the scene color and
    // depth as endScenePass does.
    void DrawInOwnPass(VkCommandBuffer commandBuffer, const SceneTargets& targets,
                       const glm::mat4& view, const glm::mat4& projection) const;

    // For a later chapter's shader that samples the sky, such as water reflecting it. From Initialize on
    // the cube is in SHADER_READ_ONLY_OPTIMAL (section 3); once the sky is on and Update has run, it holds
    // world-space radiance, exposure included, without the sun's disk (section 6).
    VkImageView CubeView() const    { return m_cubeView; }      // VK_IMAGE_VIEW_TYPE_CUBE
    VkSampler   CubeSampler() const { return m_cubeSampler; }

private:
    InitializationResult CreateCube();                  // section 3
    InitializationResult CreateDescriptors();           // section 3
    InitializationResult CreatePipelines();             // sections 1 and 3
    void                 DestroyEnvironment();
    void                 WriteEnvironmentDescriptor();  // the bake set's binding 1

    VulkanContext   m_context;                          // copies of borrowed handles
    VkPipelineCache m_pipelineCache = VK_NULL_HANDLE;   // borrowed
    SceneFormats    m_formats;

    // Section 3: the cube.
    VkImage       m_cube           = VK_NULL_HANDLE;
    VmaAllocation m_cubeAllocation = VK_NULL_HANDLE;
    VkImageView   m_cubeView       = VK_NULL_HANDLE;   // CUBE: the bake writes it, the draw samples it
    VkSampler     m_cubeSampler    = VK_NULL_HANDLE;

    // Section 4: the lat-long image Environment mode reads.
    VkImage       m_environment           = VK_NULL_HANDLE;
    VmaAllocation m_environmentAllocation = VK_NULL_HANDLE;
    VkImageView   m_environmentView       = VK_NULL_HANDLE;
    VkSampler     m_environmentSampler    = VK_NULL_HANDLE;   // repeats across the seam, clamps at the poles

    VkDescriptorSetLayout m_bakeSetLayout = VK_NULL_HANDLE;   // binding 0 the cube to write, 1 the environment
    VkDescriptorSetLayout m_drawSetLayout = VK_NULL_HANDLE;   // binding 0 the cube
    VkDescriptorPool      m_bakePool      = VK_NULL_HANDLE;   // frees the bake's set with it
    VkDescriptorPool      m_drawPool      = VK_NULL_HANDLE;   // frees the draw's set with it
    VkDescriptorSet       m_bakeSet       = VK_NULL_HANDLE;
    VkDescriptorSet       m_drawSet       = VK_NULL_HANDLE;
    VkPipelineLayout      m_bakeLayout    = VK_NULL_HANDLE;
    VkPipeline            m_bakePipeline  = VK_NULL_HANDLE;
    VkPipelineLayout      m_drawLayout    = VK_NULL_HANDLE;
    VkPipeline            m_drawPipeline  = VK_NULL_HANDLE;

    // What the cube holds now, so Update can tell whether anything changed (section 7).
    shared::SkyBakeParameters m_baked{};
    bool                      m_cubeValid = false;   // false until the first bake, and after SetEnvironment
    SkyMode                   m_mode      = SkyMode::Off;
    shared::SkyDrawParameters m_draw{};              // the sun's disk, for Draw
};

} // namespace pf::vulkan_graphics
```
