# 25 — Grass I: Blades

**Goal:** a meadow. Forty thousand blades of grass stand on rolling ground, no two alike, in
the sun and in the shadow of two stones. None of them is a mesh. The vertex shader makes
each one out of a few numbers. You begin with a single blade, and repair one after the other
what is wrong with it. Making many of it is the last step.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, in section 1 | A demo with a camera | A light blue picture |
| 2, end of section 1 | Three corners | A blade of grass, cut out of green paper |
| 3, in section 2 | The numbers that a panel changes | The blade in the colors you choose |
| 4, in section 3 | A square of ground, made of vertex numbers | The ground, and a question about the blade |
| 5, end of section 3 | The slope of the ground, and the sun | Hills |
| 6, end of section 4 | Fifteen corners in place of three | A leaf |
| [7, end of section 5](#the-blade-turns) | A direction for the blade | It turns |
| 8, end of section 6 | A curve from four points | It leans and bows, under two sliders |
| [9, end of section 7](#grass-blades-field-checkpoint) | A normal from the curve | Light on both of its sides |
| 10, end of section 8 | Two stones, their shadows, a sky | What the shadow of a stone does with a blade |
| 11, in section 9 | One number | Forty thousand blades, and they are no meadow |
| 12, end of section 9 | A few numbers for each blade | A meadow |

**ROADMAP:** step 21+. It is a demo, in `Source/PillowFort/Demos/Grass/`
(`pf::demos::grass`), with shaders in `Shaders/Grass/`.

**Module:** the engine gets one new field, `topology` in `GraphicsPipelineDesc` (section 4).
Everything else belongs to the demo, and Chapters 26 and 27 go on with it.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter) lists what is taught here: a normal from two slopes
(section 3), a curve from four points (section 6) and its direction (section 7), and a grid
in which chance has a little to say (section 9).

**Prerequisites:** Chapter 24, built and running. Its sky and its light come in at section
8, and what stands before that needs nothing later than Chapter 20:

- [Chapter 4, appendix](04-Commands-And-Synchronization.md#appendix-barriers-the-later-chapters-add): the table that tells which barrier an upload needs.
- Chapter 8: colors are linear until the picture is finished ([section 4](08-Resources-And-Descriptors.md#4-getting-the-offscreen-image-to-the-screen)), and a buffer
  and a set for each frame in flight ([section 6](08-Resources-And-Descriptors.md#6-descriptor-sets)).
- Chapter 9: what a demo is ([section 2](09-Demo-Harness.md#2-the-demo-interface)), how `Record` gets the picture and how it hands
  it back ([section 4](09-Demo-Harness.md#4-the-scene-part-chapter-8s-contract-now-across-a-boundary)), and a header that C++ and GLSL share ([section 8](09-Demo-Harness.md#8-the-second-demo)).
- Chapter 10: a cube that the vertex shader makes ([section 4](10-Cameras-And-Depth.md#4-where-the-camera-is-the-view-matrix)), `FrameData` ([section
  7](10-Cameras-And-Depth.md#7-the-per-frame-buffer)), both controllers and their panel ([section 12](10-Cameras-And-Depth.md#12-both-controllers-and-their-panel)).
- Chapter 11: a mesh on its way to the graphics card ([section 6](11-Meshes.md#6-getting-a-mesh-onto-the-gpu)), which side is the
  front ([section 7](11-Meshes.md#7-which-side-is-the-front)), `SceneRenderer` ([section 11](11-Meshes.md#11-scenerenderer-draws-meshes)), light on a dull surface
  ([section 14](11-Meshes.md#14-one-light)).
- Chapter 12: the cross product ([section 5](12-Scene-Graph.md#5-the-camera-becomes-a-node)), and a small scene made by hand (sections
  [6](12-Scene-Graph.md#6-the-flat-draw-list) and [8](12-Scene-Graph.md#8-the-test-scene)).
- Chapter 16: a light is plain data ([section 2](16-Lights.md#2-light-units-and-lights-as-scene-data)); `WriteLights` and `lightIrradiance`
  (sections [4](16-Lights.md#4-the-light-buffer) and [5](16-Lights.md#5-forward-shading-one-loop-over-the-lights)).
- Chapter 17: `sunShadow` and `RecordShadows` (sections [6](17-Shadows.md#6-sampling-it-set-0-bindings-3-and-4-and-a-comparison-sampler) and [7](17-Shadows.md#7-how-shadows-reach-the-shading)), and the
  "Shadows" panel ([section 9](17-Shadows.md#9-shadow-acne-peter-panning-and-bias)).
- [Chapter 18, section 6](18-Anti-Aliasing.md#6-every-scene-pipeline-declares-the-sample-count): every pipeline of the scene pass has the pass's number of samples.
- Chapter 19: one call for many copies, and `gl_InstanceIndex` ([section 1](19-Instancing-And-Indirect.md#1-one-call-many-instances));
  `memoryBarrier` ([section 4](19-Instancing-And-Indirect.md#4-one-vertex-buffer-for-every-mesh)); `PrepareDraws` before `RecordDraws` ([section 5](19-Instancing-And-Indirect.md#5-batching-the-draw-list)).
- [Chapter 20, section 4](20-Compute-Fundamentals.md#4-storage-images): `createDescriptorSets`.
- [Chapter 23, section 9](23-The-Sky.md#9-the-other-demos), and Chapter 24, sections [4](24-Image-Based-Lighting.md#4-the-diffuse-cube-and-the-switch) and [9](24-Image-Based-Lighting.md#9-both-paths-dome-lights-and-the-cost): what a demo does
  to get a sky, and light from it.

Sections 1 to 3 add files, so rerun `GenerateProjects.bat` there.

---

## Where this is going

*Ghost of Tsushima* (Sucker Punch, 2020) is remembered for its meadows. Eric Wohllaib told
in 2021 how they were made. This chapter and the two after it build grass of that kind:

| Chapter | What it adds |
| --- | --- |
| **25, Blades** | One blade, and then a patch of forty thousand, placed once |
| **26, GPU generation** | The field is made anew in every frame, all around you, and only where you look |
| **27, The look** | Clumps, wind, light that shines through, grass in the distance |

Which of the methods are the game's and which are this guide's own is in a table [near the end](#where-each-technique-comes-from).

---

<a id="grass-blades-field"></a>

# Part 1 — One blade (sections 1–7)

## 1. An empty field: the demo's skeleton

You have set up five demos with a camera. This is the sixth, so its skeleton is yours to
write. Here is the header. It grows with the chapter, and the appendix has it whole.

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Grass toward Ghost of Tsushima: blades from the vertex shader (Chapter 25)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Grass/GrassDemo.h
#pragma once

#include "PillowFort/Demos/Demo.h"
#include "PillowFort/Scene/Camera.h"
#include "PillowFort/Scene/CameraControls.h"
#include "PillowFort/Scene/Transform.h"
#include "PillowFort/VulkanGraphics/SceneRenderer.h"

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <vector>

namespace pf::demos::grass {

class GrassDemo final : public Demo
{
public:
    GrassDemo();
    const char*          Name() const override { return "Grass"; }
    InitializationResult Setup(const DemoContext& context) override;
    InitializationResult Resize(const vulkan_graphics::SceneTargets& targets) override;
    void                 Update(const FrameInput& input) override;
    InitializationResult Record(const RecordContext& frame) override;
    void                 Teardown() override;
    bool                 WantsCursorCaptured() const override { return m_controls.WantsCursorCaptured(); }
    void                 Deactivate() override { m_controls.ReleaseAll(); }

private:
    InitializationResult CreatePipelines();     // sections 1 to 4

    DemoContext                    m_context;
    vulkan_graphics::SceneRenderer m_sceneRenderer;    // set 0: the camera; later the sun, the shadows, the stones

    // One layout for every pipeline of the grass.
    VkPipelineLayout m_pipelineLayout  = VK_NULL_HANDLE;
    VkPipeline       m_grassPipeline   = VK_NULL_HANDLE;

    // CPU state: it survives a Teardown.
    scene::Camera         m_camera;
    scene::Transform      m_cameraTransform;   // where the camera is
    scene::CameraControls m_controls;
    float                 m_time      = 0.0f;
    float                 m_deltaTime = 0.0f;
};

} // namespace pf::demos::grass
```

<a id="ch25-an-empty-field"></a>

### Attempt CH25-an-empty-field: a camera, and nothing to look at

Write `GrassDemo.cpp`, without `CreatePipelines` for now, and register the demo in
`Main.cpp`, after the particles. The Cubes demo of Chapter 10 is the nearest model.

- **The constructor** says where the camera starts. The blade will stand on the origin and
  be half a metre tall. For now the camera goes round it: the orbit controller, round the
  point (0, 0.6, 0), at a distance of 1 m, looking down by 20°.
- **`Setup`** keeps the context, and then sets up the scene renderer. Why in this order?
- **`Resize`:** which of the demo's own things are as large as the window?
- **`Update`** hands the events to the controls, lets them move the camera, keeps the two
  times, and draws the "Camera" panel.
- **`Record`** clears the picture to the blue of a summer sky, (0.35, 0.50, 0.75), linear,
  and hands it back.
- **`Teardown`** gives back what `Setup` made.

**Acceptance:** Checkpoint 1.

**Transfer:** let `Setup` return a failure right after the scene renderer, as if something
had gone wrong. What does the program do with your demo, and which of its functions has to
cope with that?

<details>
<summary>Hint 1: where the camera stands</summary>

`rotationFromYawPitch` gives you its rotation. It stands behind the target, seen in the
direction in which it looks: the target minus `Forward()` times the distance.

</details>

<details>
<summary>Hint 2: why the context comes first</summary>

`Teardown` runs even if the first step of `Setup` fails, and it needs the device.

</details>

<details>
<summary>Hint 3: <code>Resize</code></summary>

The demo owns nothing of that kind. The depth buffer is the renderer's, and `Record` finds
the size of the picture in `frame.targets`. So it only says that all is well.

</details>

<details>
<summary>Worked solution: the skeleton</summary>

`GrassDemo.cpp` begins with these. They are for the whole chapter:

```cpp
// Source/PillowFort/Demos/Grass/GrassDemo.cpp
#include "PillowFort/Demos/Grass/GrassDemo.h"

#include "PillowFort/DebugPanels/DemoPanel.h"
#include "PillowFort/Scene/ColorSpace.h"
#include "PillowFort/Scene/Light.h"
#include "PillowFort/Scene/MeshGenerators.h"
#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>
#include <vma/vk_mem_alloc.h>

#include <cmath>
#include <cstring>
#include <random>
#include <span>

namespace pf::demos::grass {

using namespace vulkan_graphics;
```

```cpp
// CPU state only, no GPU work (Chapter 09): where the camera starts.
GrassDemo::GrassDemo()
{
    // For now: round one blade, from a metre away. Section 9 puts the camera into a field.
    m_controls.active             = scene::ControllerKind::Orbit;
    m_controls.orbit.target       = glm::vec3(0.0f, 0.6f, 0.0f);
    m_controls.orbit.distance     = 1.0f;
    m_cameraTransform.rotation    = scene::rotationFromYawPitch({ .yaw = 0.0f, .pitch = glm::radians(-20.0f) });
    m_cameraTransform.translation = m_controls.orbit.target - m_cameraTransform.Forward() * m_controls.orbit.distance;
}
```

```cpp
InitializationResult GrassDemo::Setup(const DemoContext& context)
{
    m_context = context;   // first, so Teardown works however far this gets

    if (auto result = m_sceneRenderer.Initialize(m_context.vulkan, m_context.pipelineCache, m_context.formats);
        !result)
    {
        return result;
    }
    return InitializationResult::success();
}
```

```cpp
// Nothing here is sized to the window: Record takes the aspect ratio from the targets.
InitializationResult GrassDemo::Resize(const SceneTargets& /*targets*/)
{
    return InitializationResult::success();
}
```

```cpp
void GrassDemo::Update(const FrameInput& input)
{
    for (const window::Event& event : input.events)
    {
        m_controls.HandleEvent(event);
    }
    m_controls.Update(input.deltaSeconds, m_cameraTransform);
    m_time      = input.elapsedSeconds;
    m_deltaTime = input.deltaSeconds;

    scene::drawCameraPanel(m_camera, m_controls, m_cameraTransform);
}
```

```cpp
InitializationResult GrassDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;

    const VkClearColorValue clearColor{ { 0.35f, 0.50f, 0.75f, 1.0f } };   // linear
    beginScenePass(commandBuffer, frame.targets, &clearColor);
    endScenePass(commandBuffer);
    handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

```cpp
void GrassDemo::Teardown()
{
    m_sceneRenderer.Shutdown();
}

} // namespace pf::demos::grass
```

In `Main.cpp`, among the includes and in the list of demos:

```cpp
#include "PillowFort/Demos/Grass/GrassDemo.h"
```

```cpp
    demoList.push_back(std::make_unique<demos::grass::GrassDemo>());   // Chapter 25
```

**The transfer.** The renderer does not take the demo. It calls your `Teardown` at once and
shows its own clear color, and the list of demos tells the reason. So `Teardown` has to work
after half a `Setup`. That is why every handle in the header begins as null. Take the line
out again.

</details>

### Checkpoint 1: blue

Run `GenerateProjects.bat`, build, and start with `--demo Grass`. The picture is light blue.
The "Camera" panel says Orbit and a distance of 1.00 m. Drag with the left mouse button, and
the position in the panel changes, although nothing else does. Choose another demo and come
back: the camera is where you left it.

### A first blade: three corners

You could make a blade as a mesh and draw it many times. But the blades of a meadow are not
copies. Each has a height, a width and a bend of its own. So let the vertex shader make the
blade, as it made the cube in Chapter 10. It knows which vertex it is, and works out the
rest. The first blade is as poor as a blade can be:

```glsl
// Shaders/Grass/Grass.vert.glsl - for now: one blade out of three corners.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"

// Half a metre tall, 5 cm wide at the foot. It stands on the origin.
const vec3 corners[3] = vec3[](vec3(-0.025, 0.0, 0.0), vec3(0.025, 0.0, 0.0), vec3(0.0, 0.5, 0.0));

void main()
{
    gl_Position = frame.viewProjection * vec4(corners[gl_VertexIndex], 1.0);
}
```

```glsl
// Shaders/Grass/Grass.frag.glsl - for now: green paper.
#version 450

layout(location = 0) out vec4 outColor;

void main()
{
    outColor = vec4(0.25, 0.38, 0.06, 1.0);   // linear
}
```

**Write `CreatePipelines`** for these two shaders:

- The layout has one descriptor set, the scene renderer's (`FrameSetLayout()`). The camera is in it.
- The pipeline draws inside the scene pass, so it has the color format, the depth format and
  the number of samples that `m_context.formats` names. It tests and writes depth. Its front
  is counter-clockwise, and it culls nothing; section 5 tells why.

`Setup` calls it last, and `Teardown` destroys both. `Record` writes the camera into set 0,
binds the set and the pipeline, and draws three vertices.

<details>
<summary>The pipeline, and <code>Record</code></summary>

```cpp
InitializationResult GrassDemo::CreatePipelines()
{
    // Set 0 is the scene renderer's: camera, lights, shadows.
    const std::array<VkDescriptorSetLayout, 1> setLayouts{ m_sceneRenderer.FrameSetLayout() };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = static_cast<uint32_t>(setLayouts.size()),
        .pSetLayouts            = setLayouts.data(),
    };
    VkPipelineLayout createdPipelineLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &layoutInfo, nullptr, &createdPipelineLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the grass.");
    }
    m_pipelineLayout = createdPipelineLayout;

    const GraphicsPipelineDesc blades{
        .vertexShader   = "Grass/Grass.vert.spv",
        .fragmentShader = "Grass/Grass.frag.spv",
        .colorFormats   = { &m_context.formats.color, 1 },
        .depthFormat    = m_context.formats.depth,
        .depthTest      = true,
        .depthWrite     = true,
        .cullMode       = VK_CULL_MODE_NONE,                       // section 5: both sides
        .frontFace      = VK_FRONT_FACE_COUNTER_CLOCKWISE,
        .layout         = m_pipelineLayout,
        .samples        = m_context.formats.samples,
    };
    m_grassPipeline = createGraphicsPipeline(m_context.vulkan.device, m_context.pipelineCache, blades);
    if (m_grassPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the grass pipeline failed.");
    }
    return InitializationResult::success();
}
```

At the end of `Setup`:

```cpp
    if (auto result = CreatePipelines(); !result)   { return result; }   // sections 1 to 4
```

At the beginning of `Teardown`:

```cpp
    const VkDevice device = m_context.vulkan.device;
    vkDestroyPipeline(device, m_grassPipeline, nullptr);
    vkDestroyPipelineLayout(device, m_pipelineLayout, nullptr);
    m_grassPipeline   = VK_NULL_HANDLE;
    m_pipelineLayout  = VK_NULL_HANDLE;
```

```cpp
InitializationResult GrassDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    const uint32_t        frameIndex    = frame.frameIndex;

    const VkExtent2D extent    = frame.targets.extent;
    const float     aspect     = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    const glm::mat4 view       = scene::viewMatrix(m_cameraTransform.Matrix());
    const glm::mat4 projection = m_camera.Projection(aspect);

    // For now. Section 2 has a function for this.
    const shared::FrameData frameData = makeFrameData(view, projection, m_cameraTransform.translation, m_time, m_deltaTime);
    if (auto result = m_sceneRenderer.WriteFrameData(frameIndex, frameData); !result) { return result; }

    const VkClearColorValue clearColor{ { 0.35f, 0.50f, 0.75f, 1.0f } };   // linear
    beginScenePass(commandBuffer, frame.targets, &clearColor);

    m_sceneRenderer.BindFrameSet(commandBuffer, m_pipelineLayout, frameIndex);

    // For now: one blade with three corners.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_grassPipeline);
    vkCmdDraw(commandBuffer, 3, 1, 0, 0);

    endScenePass(commandBuffer);
    handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

</details>

**Work it out:** set 0 of the scene renderer has places for the light of a sky, too,
bindings 10 to 12. This demo has no sky, so nobody has filled them. Will validation complain
when you draw?

<details>
<summary>Check your answer</summary>

No. A place in a set has to be filled only if a shader of the pipeline uses it, and these
two use nothing but the camera, at binding 0. In section 8 you draw two stones with a shader
that wants the other three as well. There you fill them.

</details>

### Checkpoint 2: green paper

Run `GenerateProjects.bat`, because there are new shaders, build and start. Below the middle
of the picture stands a thin green spike. Go round it, and bring it closer with the wheel.

**What is wrong with this blade?** Make a list before you open this one.

<details>
<summary>Check your list</summary>

| What is wrong | Repaired in |
| --- | --- |
| It has the same green from the foot to the tip | section 2 |
| It hangs in the air | section 3 |
| It is a spike, and no leaf | section 4 |
| It always looks the same way | section 5 |
| It is as stiff as a ruler | section 6 |
| It is equally bright from every side. No light falls on it | section 7 |
| Nothing throws a shadow on it | section 8 |
| It is alone | section 9 |
| Seen from the side it is gone, because it has no thickness | Chapter 27 |

That is the plan of this chapter.

</details>

If there is no blade: is the draw between `beginScenePass` and `endScenePass`? Is the camera
written before it?

---

## 2. The grass's own data

To change the green you have to build the program again. So the numbers of the grass move
out of the shader. There are three kinds of them.

**Work it out:** where does each of these belong? Into a storage buffer that is filled once,
into a uniform buffer for each frame in flight, or into push constants?

1. The colors, which somebody changes in a panel.
2. The height, the width and the direction of each blade. Every blade has its own, and they
   stay as they are.
3. The corner at which the square of ground begins. Only the draw of the ground wants to know it.

<details>
<summary>Check your answers</summary>

1. The uniform buffer. All draws of a frame read the same colors, and the next frame may
   have others. There is one buffer for each frame in flight, so that you never write into
   what the graphics card is still reading.
2. The storage buffer. It holds thousands of entries, and nobody writes it again.
3. Push constants. They belong to one draw and need no buffer.

</details>

Each kind is a struct in a header for both languages:

```c
/* Shaders/Grass/GrassTypes.h - the grass demo's C++/GLSL twins. GLSL includes it as
   "GrassTypes.h", C++ as "Grass/GrassTypes.h". */
#ifndef PF_GRASS_TYPES_H
#define PF_GRASS_TYPES_H

#include "SharedShaderTypes.h"   /* the vec4 and uint aliases, on the C++ side */

#ifdef __cplusplus
    namespace pf::demos::grass {
    using shared::vec4;
    using shared::uint;
#endif

/* What the fragment shaders draw instead of the lit color (GrassParameters::debugView). */
#define GRASS_VIEW_SHADED   0u
#define GRASS_VIEW_STRIP    1u   /* segments as bands, left edge red, right edge green */
#define GRASS_VIEW_NORMALS  2u   /* the normal the light sees, as a color */

/* One blade. std430, set 1 binding 0, read by the vertex shader with gl_InstanceIndex. */
struct GrassBlade
{
    vec4 rootAndFacing;   /* xz: where it grows, world metres; y: unused, the vertex shader asks the
                             terrain; w: facing, radians about +Y */
    vec4 shape;           /* x height (m), y width at the root (m), z tilt 0..1, w bend 0..1 */
};

/* Everything the panel edits. std140, set 1 binding 1, one buffer per frame in flight. */
struct GrassParameters
{
    vec4 rootColor;       /* linear rgb: the panel's sRGB, converted on the CPU */
    vec4 tipColor;        /* linear rgb */
    vec4 groundColor;     /* linear rgb */
    vec4 terrainShape;    /* x amplitude (m), y wavelength (m), zw unused */
    uint debugView;       /* GRASS_VIEW_* */
    uint padding0;
    uint padding1;
    uint padding2;
};

/* Push constants, vertex stage, shared by both pipelines; each reads what it needs. */
struct GrassPush
{
    vec4 terrainGrid;     /* xy: world xz of the grid's corner, z: cell size (m), w: cells per side */
};

#ifdef __cplusplus
    static_assert(sizeof(GrassBlade) == 32, "GrassBlade layout drifted.");
    static_assert(sizeof(GrassParameters) == 80, "GrassParameters layout drifted.");
    static_assert(offsetof(GrassParameters, debugView) == 64, "GrassParameters alignment drifted.");
    static_assert(sizeof(GrassPush) == 16, "GrassPush layout drifted.");
    }
#endif

#endif
```

`GrassBlade` is the heart of this chapter. **A blade is five numbers,** and the place where
it grows:

- its **facing**, the direction in which it looks;
- its **height**, and its **width** at the foot;
- its **tilt**, how far it leans: at 0 it stands straight, at 1 it lies on the ground;
- its **bend**, how much it bows.

(The code calls the foot of a blade its `root`.) In sections 4 to 6 you give your one blade
these numbers, one after the other. They stand in the shader for now, or come from a slider.
In section 9 every blade gets its own out of a buffer.

What the panel changes is a C++ struct. Its colors are sRGB, because that is what a swatch
shows. In `GrassDemo.h`, `#include "Grass/GrassTypes.h"` joins the includes, and this goes
above the class:

```cpp
// What the panel edits (section 2). CPU state: it survives Teardown and Setup.
struct GrassSettings
{
    glm::vec3 rootColor   { 0.15f, 0.25f, 0.10f };   // sRGB, as the swatches show them
    glm::vec3 tipColor    { 0.54f, 0.65f, 0.27f };
    glm::vec3 groundColor { 0.27f, 0.25f, 0.17f };
    float     terrainAmplitude  = 1.2f;     // metres
    float     terrainWavelength = 40.0f;    // metres
    float     sunElevation      = 35.0f;    // degrees above the horizon
    float     sunAzimuth        = 230.0f;   // degrees, turning from -Z toward +X
    float     sunIntensity      = 3.0f;     // irradiance, in Chapter 16's units
    int       debugView         = 0;        // GRASS_VIEW_*
};
```

### The buffers, and set 1

Set 0 is the scene renderer's. The grass takes set 1, as a mesh's material does. Three
functions and six members join the class:

```cpp
    InitializationResult CreateBlades();        // sections 2 and 9
    InitializationResult CreateDescriptors();   // sections 2 and 9
    InitializationResult WriteFrameBuffers(uint32_t frameIndex, const glm::mat4& view, const glm::mat4& projection);   // section 2
```

```cpp
    // Section 2: the blades and the parameters, and the set that holds them.
    uint32_t                         m_bladeCount = 0;
    std::array<vulkan_graphics::AllocatedBuffer, vulkan_graphics::FRAMES_IN_FLIGHT> m_parameterBuffers;
    VkDescriptorSetLayout            m_grassSetLayout = VK_NULL_HANDLE;
    VkDescriptorPool                 m_descriptorPool = VK_NULL_HANDLE;
    std::array<VkDescriptorSet, vulkan_graphics::FRAMES_IN_FLIGHT> m_grassSets{};
```

```cpp
    GrassSettings         m_settings;
```

**Write the first two functions.**

- `CreateBlades` says how many blades there are, for now `m_bladeCount = 1`. And it makes
  the parameter buffers, one for each frame in flight, uniform and mapped. (Section 9 lets
  it make the blades, too. That is where its name comes from.)
- `CreateDescriptors` makes the sets with Chapter 20's `createDescriptorSets`. For now they
  have one binding, number 1: a uniform buffer for the vertex and the fragment shader.
  (Number 0 is kept for the blades.) Each frame's set points to that frame's buffer.
- `Setup` calls both before `CreatePipelines`, because the pipeline layout wants the layout
  of set 1. There, two sets take the place of one.
- What you made, `Teardown` gives back.

<details>
<summary>One way to write them</summary>

```cpp
InitializationResult GrassDemo::CreateBlades()
{
    m_bladeCount = 1;   // for now

    // Rewritten every frame from the panel: one per frame in flight (Chapter 8, section 6).
    for (AllocatedBuffer& parameters : m_parameterBuffers)
    {
        parameters = createBuffer(m_context.vulkan, sizeof(GrassParameters),
                                  VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
        if (parameters.buffer == VK_NULL_HANDLE || parameters.mapped == nullptr)
        {
            return InitializationResult::failure("Creating a grass parameter buffer failed.");
        }
    }
    return InitializationResult::success();
}
```

```cpp
InitializationResult GrassDemo::CreateDescriptors()
{
    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding         = 1,   // the parameters
          .descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT },
    };
    // One set per frame in flight: the layout, a pool counted from it, and both sets (Chapter 20 section 4).
    if (!createDescriptorSets(m_context.vulkan, bindings, m_grassSetLayout, m_descriptorPool, m_grassSets))
    {
        return InitializationResult::failure("Creating the grass's descriptor sets failed.");
    }

    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        const VkDescriptorBufferInfo parameterInfo{
            .buffer = m_parameterBuffers[i].buffer, .offset = 0, .range = sizeof(GrassParameters) };
        const VkWriteDescriptorSet write{
            .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet          = m_grassSets[i],
            .dstBinding      = 1,
            .descriptorCount = 1,
            .descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .pBufferInfo     = &parameterInfo };
        vkUpdateDescriptorSets(m_context.vulkan.device, 1, &write, 0, nullptr);
    }
    return InitializationResult::success();
}
```

In `Setup`, before `CreatePipelines`:

```cpp
    if (auto result = CreateBlades(); !result)      { return result; }   // section 2
    if (auto result = CreateDescriptors(); !result) { return result; }   // section 2
```

In `CreatePipelines`, in place of the list with one entry:

```cpp
    // Set 0 is the scene renderer's: camera, lights, shadows. Set 1 is the grass's.
    const std::array<VkDescriptorSetLayout, 2> setLayouts{ m_sceneRenderer.FrameSetLayout(), m_grassSetLayout };
```

In `Teardown`, before `m_sceneRenderer.Shutdown()`:

```cpp
    vkDestroyDescriptorPool(device, m_descriptorPool, nullptr);   // frees the sets
    vkDestroyDescriptorSetLayout(device, m_grassSetLayout, nullptr);
    m_descriptorPool  = VK_NULL_HANDLE;
    m_grassSetLayout  = VK_NULL_HANDLE;
    m_grassSets       = {};

    for (AllocatedBuffer& parameters : m_parameterBuffers)
    {
        destroyBuffer(m_context.vulkan, parameters);
    }
    m_bladeCount = 0;
```

</details>

### In every frame

**Write `WriteFrameBuffers`.** `Record` calls it in place of the lines "for now" about the
camera. It does what they did, and then fills a `GrassParameters` from the panel's settings
and copies it into this frame's buffer. Three things to keep in mind:

- The shaders want linear colors: `scene::srgbToLinear`.
- `terrainShape` holds the height of the hills and the distance between them, for section 3.
- Check first and write then, as `WriteFrameData` does: is `frameIndex` in range, and is the
  buffer mapped and large enough? At the end flush it.

<details>
<summary><code>WriteFrameBuffers</code></summary>

```cpp
// This frame's slot of every buffer the CPU writes: set 0's frame data and lights,
// set 1's parameters. Record calls it after the fence wait (Chapter 9, section 9).
InitializationResult GrassDemo::WriteFrameBuffers(uint32_t frameIndex, const glm::mat4& view, const glm::mat4& projection)
{
    if (frameIndex >= m_parameterBuffers.size())
    {
        return InitializationResult::failure("Grass parameter frame slot is out of range.");
    }
    AllocatedBuffer& buffer = m_parameterBuffers[frameIndex];
    if (buffer.buffer == VK_NULL_HANDLE || buffer.allocation == VK_NULL_HANDLE
        || buffer.mapped == nullptr || buffer.size < sizeof(GrassParameters))
    {
        return InitializationResult::failure("Grass parameter buffer is not mapped or is too small.");
    }

    shared::FrameData frameData = makeFrameData(view, projection, m_cameraTransform.translation, m_time, m_deltaTime);
    if (auto result = m_sceneRenderer.WriteFrameData(frameIndex, frameData); !result) { return result; }

    const GrassParameters parameters{
        .rootColor    = glm::vec4(scene::srgbToLinear(m_settings.rootColor), 1.0f),
        .tipColor     = glm::vec4(scene::srgbToLinear(m_settings.tipColor), 1.0f),
        .groundColor  = glm::vec4(scene::srgbToLinear(m_settings.groundColor), 1.0f),
        .terrainShape = { m_settings.terrainAmplitude, m_settings.terrainWavelength, 0.0f, 0.0f },
        .debugView    = static_cast<uint>(m_settings.debugView),
    };
    std::memcpy(buffer.mapped, &parameters, sizeof(parameters));
    if (vmaFlushAllocation(m_context.vulkan.allocator, buffer.allocation, 0, sizeof(parameters)) != VK_SUCCESS)
    {
        return InitializationResult::failure("Flushing grass parameters failed.");
    }
    return InitializationResult::success();
}
```

In `Record`, in place of the two lines with `frameData`:

```cpp
    if (auto result = WriteFrameBuffers(frameIndex, view, projection); !result) { return result; }
```

and after `BindFrameSet`:

```cpp
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipelineLayout,
                            1, 1, &m_grassSets[frameIndex], 0, nullptr);
```

</details>

The panel is a function of its own, inside the namespace, above the constructor. It changes
the settings directly. `WriteFrameBuffers` reads them in every frame, so nobody has to be
told:

```cpp
// The demo's panel (section 2), below Chapter 10's "Camera" window.
static void drawGrassPanel(GrassSettings& settings, uint32_t bladeCount)
{
    if (debug_panels::beginDemoPanel("Grass", debug_panels::DemoPanelSlot::BelowCamera))
    {
        ImGui::Text("Blades: %u", bladeCount);

        // Each group of controls folds away under its name (Chapter 09 section 6).
        if (ImGui::CollapsingHeader("Color"))
        {
            debug_panels::colorEdit3("Root", &settings.rootColor.x);
            debug_panels::colorEdit3("Tip", &settings.tipColor.x);
            debug_panels::colorEdit3("Ground", &settings.groundColor.x);
        }
    }
    ImGui::End();
}
```

It is the last line of `Update`:

```cpp
    drawGrassPanel(m_settings, m_bladeCount);
```

### Two colors

A blade is dark at its foot, where the others stand in its light, and lighter at the tip. To
mix the two colors a pixel has to know how high up on the blade it is. **Write it** in the
vertex shader. The output is called `bladeT`, it is 0 at the foot and 1 at the tip, and it
has location 2. (Section 7 puts two others before it.)

<details>
<summary>The two lines</summary>

Above `main`, and in it:

```glsl
layout(location = 2) out float bladeT;        // 0 at the root, 1 at the tip
```

```glsl
    bladeT      = float(gl_VertexIndex / 2);   // corners 0 and 1 are the foot, 2 is the tip
```

Between the corners the rasterizer mixes the 0 and the 1 for each pixel.

</details>

The fragment shader mixes the colors:

```glsl
// Shaders/Grass/Grass.frag.glsl - for now: two colors, and no light.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "GrassTypes.h"

layout(set = 1, binding = 1) uniform GrassBlock { GrassParameters grass; };

layout(location = 2) in  float bladeT;
layout(location = 0) out vec4  outColor;

void main()
{
    outColor = vec4(mix(grass.rootColor.rgb, grass.tipColor.rgb, bladeT), 1.0);
}
```

### Checkpoint 3: your colors

Run `GenerateProjects.bat`, because the shaders have a new header, and the build has to know
that it belongs to them. Build and start. The blade is dark green at the foot and light
green at the tip. The panel "Grass" says `Blades: 1`. Open **Color** and change both.

If validation complains about a descriptor at set 1, compare the number of the binding in
the layout, in the write, and in the shader.

### The sun, in two angles

The panel gets one more thing that belongs to the grass: where the sun stands. Its
**elevation** is the angle above the horizon. Its **azimuth** says to which side. It is 0
straight ahead, for a camera that looks along −Z, and turns to the right, so that 90° is +X.
The settings begin with 35° and 230°.

**Work it out:** you look along −Z. From where does this sun shine? And in which direction
does its light *travel*? That is how Chapter 16 describes a light.

<details>
<summary>Check your answer</summary>

180° is behind you and 270° is on your left. So 230° is behind you, over your left shoulder.
The light travels away from there: to the right, down, and forward. In numbers it is (0.63,
−0.57, −0.53).

</details>

**Write it,** at file scope, above the namespace. Make the direction *to* the sun first, and
turn it round at the end:

```cpp
static glm::vec3 sunTravelDirection(float elevationDegrees, float azimuthDegrees);
```

<details>
<summary><code>sunTravelDirection</code></summary>

```cpp
// File scope, above the namespace block. The direction sunlight travels, from the
// panel's two angles: Chapter 16's convention, the reverse of "toward the sun".
static glm::vec3 sunTravelDirection(float elevationDegrees, float azimuthDegrees)
{
    const float elevation = glm::radians(elevationDegrees);
    const float azimuth   = glm::radians(azimuthDegrees);
    const glm::vec3 towardSun{ std::cos(elevation) * std::sin(azimuth),
                               std::sin(elevation),
                               -std::cos(elevation) * std::cos(azimuth) };
    return -towardSun;
}
```

</details>

`WriteFrameBuffers` makes a light out of it. No file has to contain a light, because a
`LightItem` is plain data. In front of `frameData`:

```cpp
    const glm::vec3 sunTravel = sunTravelDirection(m_settings.sunElevation, m_settings.sunAzimuth);
    const glm::vec3 ambient{ 0.12f, 0.15f, 0.20f };   // a blue sky's fill light, linear
```

and after `WriteFrameData`:

```cpp
    // The sun as Chapter 16's light, built by hand: a LightItem is plain data.
    const scene::LightItem sun{
        .type      = scene::LightType::Distant,
        .direction = sunTravel,
        .emission  = glm::vec3(m_settings.sunIntensity),   // a distant light's emission is irradiance
    };
    if (auto result = m_sceneRenderer.WriteLights(frameIndex, std::span(&sun, 1), ambient); !result) { return result; }
```

The panel gets a group for it, after "Color":

```cpp
        if (ImGui::CollapsingHeader("Sun"))
        {
            debug_panels::sliderFloat("Elevation", &settings.sunElevation, 1.0f, 90.0f, "%.0f deg");
            debug_panels::sliderFloat("Azimuth", &settings.sunAzimuth, 0.0f, 360.0f, "%.0f deg");
            debug_panels::sliderFloat("Intensity", &settings.sunIntensity, 0.0f, 10.0f);
        }
```

A white surface that faces a sun of intensity 3 is 3/π = 0.95 bright, a little below the
brightest that the picture can show. Nobody reads this light yet. The ground will.

---

## 3. The ground

The grass grows on hills. One function says how high they are at every place, and whoever
stands on the ground asks it. So it gets a file of its own. (There is no `.vert` or `.frag`
in its name, so nobody tries to compile it alone.)

```glsl
// Shaders/Grass/Terrain.glsl - the ground's shape. Everything that stands on the
// ground includes this file.
#ifndef PF_GRASS_TERRAIN_GLSL
#define PF_GRASS_TERRAIN_GLSL

// Three sine ridges at unrelated angles: rolling hills with no repeat you can spot.
float terrainHeight(vec2 xz, vec4 shape)
{
    vec2  p = xz * (6.2831853 / shape.y);   // shape.y: wavelength, metres
    float h = sin(p.x) * cos(0.8 * p.y)
            + 0.50 * sin(1.7 * p.x + 1.3 * p.y + 1.0)
            + 0.25 * sin(-2.9 * p.x + 3.1 * p.y + 2.0);
    return shape.x * h / 1.75;               // shape.x: amplitude, metres
}

#endif
```

These are waves of three sizes that lie over one another, each at another angle. Together
they make hills in which you do not see a pattern. `shape.x` is how high the hills are, and
`shape.y` how far apart.

**Work it out:** why 1.75? And how high is the ground at the origin, if the hills are 1.2 m
high? (sin 1 is 0.84, and sin 2 is 0.91.)

<details>
<summary>Check your answers</summary>

If all three waves are at their top, `h` is 1 + 0.5 + 0.25 = 1.75. So the height never
leaves the range from −1.2 to 1.2 m. The stones of section 8 count on that.

At the origin the first wave is 0. What is left is (0.5 · 0.84 + 0.25 · 0.91) · 1.2 / 1.75 = 0.44 m.

</details>

### A square of ground, without a mesh

The ground is a square of 160 × 160 cells, each half a metre wide, with its middle on the
origin. Each cell is two triangles. These constants and the pipeline join the class:

```cpp
    // The ground: TERRAIN_CELLS x TERRAIN_CELLS quads of TERRAIN_CELL metres.
    static constexpr float    TERRAIN_CELL  = 0.5f;
    static constexpr uint32_t TERRAIN_CELLS = 160;     // 80 m square
```

```cpp
    VkPipeline       m_terrainPipeline = VK_NULL_HANDLE;
```

<a id="ch25-ground-grid"></a>

### Attempt CH25-ground-grid: a place for every vertex number

The draw has no vertex buffer. It only says how many vertices there are: six for each cell.
Write `Shaders/Grass/Terrain.vert.glsl`, which turns the number of a vertex into a place on
the ground.

- Where the grid begins, how large a cell is and how many there are on a side come as a push
  constant, `GrassPush` from `GrassTypes.h`. With it the same shader can put the grid
  anywhere. (Chapter 26 lets it follow you.)
- Vertex `i` belongs to one cell, and it is one of that cell's six corners:

  ```glsl
  // Two triangles per cell, counter-clockwise seen from above.
  const vec2 corners[6] = vec2[](
      vec2(0.0, 0.0), vec2(0.0, 1.0), vec2(1.0, 0.0),
      vec2(1.0, 0.0), vec2(0.0, 1.0), vec2(1.0, 1.0));
  ```

- The cells are numbered row by row, along X first.
- `terrainHeight` gives the height. The place in the world goes to the fragment shader at
  location 0, as `worldPosition`.

**Acceptance:** on paper, vertex 1000 lies at x = −37 and z = −39. Then Checkpoint 4.

**Transfer:** a corner in the middle of the grid belongs to several triangles. How often
does the shader work it out? What would an index buffer save, and would you make one?

<details>
<summary>Hint 1: two numbers out of one</summary>

Dividing `i` by 6 gives the cell, and what is left over gives the corner. The same step,
with the number of cells on a side, makes a row and a column out of the cell.

</details>

<details>
<summary>Hint 2: whole numbers</summary>

`gl_VertexIndex` is an `int`, and `terrainGrid.w` is a `float`. Turn both into `uint` before
you divide. Otherwise the cells become fractions.

</details>

<details>
<summary>Hint 3: vertex 1000</summary>

1000 = 166 · 6 + 4, so it is corner 4 of cell 166. That is column 6 in row 1. The grid
begins at −40.

</details>

<details>
<summary>Worked solution: a grid from <code>gl_VertexIndex</code></summary>

```glsl
// Shaders/Grass/Terrain.vert.glsl - a square of ground made from gl_VertexIndex.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"
#include "GrassTypes.h"
#include "Terrain.glsl"

layout(set = 1, binding = 1) uniform GrassBlock { GrassParameters grass; };
layout(push_constant) uniform GrassPushBlock { GrassPush push; };

layout(location = 0) out vec3 worldPosition;

// Two triangles per cell, counter-clockwise seen from above.
const vec2 corners[6] = vec2[](
    vec2(0.0, 0.0), vec2(0.0, 1.0), vec2(1.0, 0.0),
    vec2(1.0, 0.0), vec2(0.0, 1.0), vec2(1.0, 1.0));

void main()
{
    uint cellsPerSide = uint(push.terrainGrid.w);
    uint cell         = uint(gl_VertexIndex) / 6u;
    vec2 cellXZ       = vec2(cell % cellsPerSide, cell / cellsPerSide);
    vec2 xz           = push.terrainGrid.xy + (cellXZ + corners[gl_VertexIndex % 6]) * push.terrainGrid.z;

    worldPosition = vec3(xz.x, terrainHeight(xz, grass.terrainShape), xz.y);
    gl_Position   = frame.viewProjection * vec4(worldPosition, 1.0);
}
```

**The transfer.** Six triangles meet in it, so six times. With an index buffer it would be
fewer, at best 25,921 in place of 153,600. But each of them costs a few sines, and the
graphics card has thousands of units for that. It is not worth a buffer here.

</details>

### Drawing it

The fragment shader is quickly done, for now:

```glsl
// Shaders/Grass/Terrain.frag.glsl - for now: one color.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "GrassTypes.h"

layout(set = 1, binding = 1) uniform GrassBlock { GrassParameters grass; };

layout(location = 0) in  vec3 worldPosition;   // the light will want to know
layout(location = 0) out vec4 outColor;

void main()
{
    outColor = vec4(grass.groundColor.rgb, 1.0);
}
```

**Write the C++ side.** `CreatePipelines` makes a second pipeline. It is like the blade's,
but the ground has only one side to look at, so it culls the back. Both pipelines share one
layout, and that gets a push constant range for the vertex shader. `Record` draws the ground
before the blade.

<details>
<summary>The ground's pipeline, and its draw</summary>

In `CreatePipelines`, above `layoutInfo`, and as its last two lines:

```cpp
    const VkPushConstantRange pushRange{
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
        .offset     = 0,
        .size       = sizeof(GrassPush),
    };
```

```cpp
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
```

Above the blade's description comes the ground's, and at the end both are made:

```cpp
    const GraphicsPipelineDesc terrain{
        .vertexShader   = "Grass/Terrain.vert.spv",
        .fragmentShader = "Grass/Terrain.frag.spv",
        .colorFormats   = { &m_context.formats.color, 1 },
        .depthFormat    = m_context.formats.depth,
        .depthTest      = true,
        .depthWrite     = true,
        .cullMode       = VK_CULL_MODE_BACK_BIT,
        .frontFace      = VK_FRONT_FACE_COUNTER_CLOCKWISE,
        .layout         = m_pipelineLayout,
        .samples        = m_context.formats.samples,
    };
```

```cpp
    m_terrainPipeline = createGraphicsPipeline(m_context.vulkan.device, m_context.pipelineCache, terrain);
    m_grassPipeline   = createGraphicsPipeline(m_context.vulkan.device, m_context.pipelineCache, blades);
    if (m_terrainPipeline == VK_NULL_HANDLE || m_grassPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating a grass pipeline failed.");
    }
```

`Teardown` gets two lines:

```cpp
    vkDestroyPipeline(device, m_terrainPipeline, nullptr);
    m_terrainPipeline = VK_NULL_HANDLE;
```

In `Record`, before the blade:

```cpp
    // The ground: a square of TERRAIN_CELLS quads centred on the patch.
    const float     groundSide = TERRAIN_CELL * static_cast<float>(TERRAIN_CELLS);
    const GrassPush push{ .terrainGrid = { -0.5f * groundSide, -0.5f * groundSide,
                                           TERRAIN_CELL, static_cast<float>(TERRAIN_CELLS) } };
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), &push);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_terrainPipeline);
    vkCmdDraw(commandBuffer, 6 * TERRAIN_CELLS * TERRAIN_CELLS, 1, 0, 0);
```

</details>

The panel gets the hills, between "Color" and "Sun":

```cpp
        if (ImGui::CollapsingHeader("Ground"))
        {
            debug_panels::sliderFloat("Hill height (m)", &settings.terrainAmplitude, 0.0f, 2.0f);
            // Clamped even when typed (Ctrl+click): the ground's waves are 2 pi / spacing, so a typed 0 is an
            // infinity, and sin of it is a NaN in every vertex and blade root.
            debug_panels::sliderFloat("Hill spacing (m)", &settings.terrainWavelength, 5.0f, 100.0f, "%.3f",
                                      ImGuiSliderFlags_AlwaysClamp);
        }
```

`AlwaysClamp` stands there for a reason. The waves are 2π divided by the distance, and
someone may type a 0.

**Predict,** before you start the program: the blade still begins at height 0. What will you
see of it?

### Checkpoint 4: brown

Run `GenerateProjects.bat`, build and start.

<details>
<summary>What you see</summary>

A brown area, with a wavy edge against the sky. Only this edge tells you that there are
hills. The rest is one color.

The ground is 44 cm high where the blade stands. So most of the blade is in the ground, and
only its last 6 cm stick out, a green splinter a little below the middle of the picture. If
you see all of it, one of the two is not at the origin.

</details>

### The blade asks the ground

Two shaders want to know the height now, and both ask the same function. So this blade stays
on the ground, whatever you do with the sliders. **Write it** in `Grass.vert.glsl`.

<details>
<summary>The blade's foot</summary>

After `FrameBlock.glsl`:

```glsl
#include "GrassTypes.h"
#include "Terrain.glsl"

layout(set = 1, binding = 1) uniform GrassBlock { GrassParameters grass; };
```

and in `main`, in place of the line with `gl_Position`:

```glsl
    vec3 root   = vec3(0.0, terrainHeight(vec2(0.0), grass.terrainShape), 0.0);   // the ground at the origin
    gl_Position = frame.viewProjection * vec4(root + corners[gl_VertexIndex], 1.0);
```

</details>

### Which way is up, on a slope?

To see the hills you need light, and light needs a normal. No mesh brings one. But the
function knows how the ground rises. Look at a place from the side, so that X runs to the
right. You ask for the height 5 cm to the left of it and 5 cm to the right of it. Over these
10 cm the ground rises by 2 cm.

**Work it out:** the slope is an arrow, (0.10, 0.02): so far to the side, so far up. Which
arrow stands at a right angle to it, and points up?

<details>
<summary>Check your answer</summary>

(−0.02, 0.10). Exchange the two numbers, and give the first one a minus. The dot product of
both arrows, 0.10 · (−0.02) + 0.02 · 0.10, is 0. That is what "at a right angle" means.

With length 1 it is (−0.20, 0.98). It leans away from the side to which the ground rises.

![Side view, x to the right and y up: the ground's height a step e either side of x. Across a run of 2e it rises dx, so the slope is the arrow (2e, dx), and the normal (-dx, 2e) stands at right angles to it, pointing up and away from the rise.](images/central-difference-normal.svg)

</details>

<a id="ch25-ground-slope"></a>

### Attempt CH25-ground-slope: a normal out of four heights

Write the second function of `Terrain.glsl`:

```glsl
vec3 terrainNormal(vec2 xz, vec4 shape);   // unit length, straight away from the ground
```

- Ask for the height a small step `e` = 5 cm to each side, along x and along z.
- Each direction gives one part of the normal, as above. The part that points up is the same
  for both.
- This way to measure a slope is called **central differences**.

**Acceptance:** on paper, a rise of 2 cm along x and none along z gives (−0.20, 0.98, 0),
and flat ground gives (0, 1, 0). Then Checkpoint 5.

**Transfer:** along x and along z, the tops of the smallest waves are about 13 m apart. What
would the hills look like if `e` were 6.5 m?

<details>
<summary>Hint 1: four calls</summary>

`terrainHeight(xz + vec2(e, 0.0), shape)` is one of the four. Two differences come out of
them, `dx` and `dz`.

</details>

<details>
<summary>Hint 2: three numbers</summary>

Along x you found (−dx, 2e), seen from the side. Along z it is the same, with `dz`. A slope
along x changes nothing in z.

</details>

<details>
<summary>Hint 3: the order</summary>

x, y, z: the first slope, up, the second slope. Then `normalize`.

</details>

<details>
<summary>Worked solution: <code>terrainNormal</code></summary>

After `terrainHeight`, before `#endif`:

```glsl
// The slope from four nearby heights (central differences). Across 2e in x the
// ground rises dx, and the upward perpendicular to that slope is (-dx, 2e); the
// same in z gives -dz (Chapter 25 section 3).
vec3 terrainNormal(vec2 xz, vec4 shape)
{
    const float e = 0.05;   // metres; far smaller than any ridge
    float dx = terrainHeight(xz + vec2(e, 0.0), shape) - terrainHeight(xz - vec2(e, 0.0), shape);
    float dz = terrainHeight(xz + vec2(0.0, e), shape) - terrainHeight(xz - vec2(0.0, e), shape);
    return normalize(vec3(-dx, 2.0 * e, -dz));
}
```

**The transfer.** You would ask at two places that are 13 m apart, as far as from one top of
the small waves to the next. So they are equally high at both, and the difference knows
nothing of them. The light would show the large hills, and the small ones only by their edge
against the sky. Take a step that is much smaller than the smallest thing that you want to
see.

</details>

### Light on the ground

Now the fragment shader. A dull surface sends back its color divided by π, times the light
that arrives, times the cosine of the angle (Chapter 11, section 14, and Chapter 15).
**Write it:**

- The normal comes from `terrainNormal`, for each pixel.
- `Lights.glsl` has the light: `lightHeader.ambient` is what comes from everywhere.
  `lights[lightHeader.sunIndex]` is the sun, if that number is not −1, and `lightIrradiance`
  tells how much of it arrives, and from where.

<details>
<summary><code>Terrain.frag.glsl</code></summary>

```glsl
// Shaders/Grass/Terrain.frag.glsl
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"
#include "Lights.glsl"
#include "GrassTypes.h"
#include "Terrain.glsl"

layout(set = 1, binding = 1) uniform GrassBlock { GrassParameters grass; };

layout(location = 0) in  vec3 worldPosition;
layout(location = 0) out vec4 outColor;

const float PI = 3.14159265;

void main()
{
    // Per pixel, from the same function the vertices used: smoother than
    // interpolating a normal per vertex, and nothing to store.
    vec3 normal = terrainNormal(worldPosition.xz, grass.terrainShape);
    vec3 albedo = grass.groundColor.rgb;

    vec3 color = albedo * lightHeader.ambient.rgb;
    if (lightHeader.sunIndex >= 0)
    {
        vec3  L;
        vec3  irradiance = lightIrradiance(lights[lightHeader.sunIndex], worldPosition, L);
        color += albedo / PI * irradiance * max(dot(normal, L), 0.0);
    }
    outColor = vec4(color, 1.0);
}
```

</details>

### Checkpoint 5: hills

Build and start. The blade stands on the ground. Turn the wheel until you are 20 m away.

- The sun stands behind you, over your left shoulder, and the slopes that face it are the
  lighter ones. Open **Sun** and turn the azimuth: light and dark change sides.
- Set **Hill height** to 0, and all is flat. Move both sliders under **Ground**: the blade
  stays on the ground.
- The blade does not care about the sun. It has no normal yet.

If the ground is nearly black, either the normal points into it, or the sun shines from
below. If it is as even as before, both differences are 0: do the four calls ask at four
places?

---

## 4. One blade from fifteen vertices

Go close to the blade. Its edges are two straight lines. A real leaf keeps its width for
most of its length and runs into a point only at the end. And it bends, which three corners
cannot do: between the foot and the tip there is nothing that could move.

So the blade gets seven steps. At each height there is a left corner and a right one, and at
the tip a single one. That makes fifteen.

For a row of triangles like this the graphics card has a shorter way to be told, the
**triangle strip**. In a strip every corner makes a triangle with the two before it. Corners
0, 1 and 2 are the first triangle, 1, 2 and 3 the second, and so on.

**Work it out:** how many triangles does the blade have? How many corners would the shader
have to work out if each triangle brought its own three? And look at the direction in which
the corners of a triangle run, clockwise or not. What is different about every second one?

<details>
<summary>Check your answers</summary>

Every corner after the first two makes a triangle, so there are **13**. With three corners
for each it would be 39.

Every second triangle would run the other way round. Then half of the blade would show you
its front and half its back. Vulkan takes care of that. It exchanges the last two corners of
every second triangle and draws 1, 3, 2 in place of 1, 2, 3. So the whole strip runs the
same way as its first triangle.

</details>

> **Jump:** until now every pipeline read its corners three at a time, a triangle list. How
> the corners are put together is called the **topology**, and it is a part of the pipeline.
> The vertex shader does not know about it. It still gets a number and gives back a place.
> And when one draw makes many copies, each copy begins a strip of its own. So forty
> thousand blades will never grow together into one long ribbon.

`createGraphicsPipeline` has had "list" written into it since Chapter 6. Now the description
says which. The new field is the last one in `GraphicsPipelineDesc`, so that every
description that you have still compiles:

```cpp
    VkPrimitiveTopology         topology        = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;   // Chapter 25: strips for grass blades
```

and `GraphicsPipeline.cpp` uses it:

```cpp
    const VkPipelineInputAssemblyStateCreateInfo inputAssembly{
        .sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = desc.topology,
    };
```

<a id="ch25-decode-the-strip"></a>

### Attempt CH25-decode-the-strip: from a number to a corner of the blade

Write `main` in `Grass.vert.glsl` anew. The table of corners goes.

- Even numbers are on the left edge, odd ones on the right. From `gl_VertexIndex` make
  `segment` (0 to 7), `side` (−1 is left, +1 is right), and `t`, the height on the blade
  from 0 to 1. The number of steps is a constant, `SEGMENTS`.
- The blade is half a metre tall, 5 cm wide at the foot, and stands on the ground at the
  origin, as before.
- **How wide is it at the height `t`?** With `1 - t` you get the spike again. Take
  `1 - t * t`. How wide is each of them half way up?
- Beside `bladeT` there is a second output, `bladeSide`, at location 3. It carries `side` to
  the pixels.
- In `CreatePipelines` the blade's description gets a last line, and `Record` draws 15
  vertices, `m_bladeCount` times.

**Acceptance:** on paper, vertex 9 is on the right edge at 4/7 of the height. Then Checkpoint 6.

**Transfer:** a blade that is far away needs no seven steps. Give it three. How many
vertices is that, and what else has to change?

<details>
<summary>Hint 1: what a pair has in common</summary>

Corners 8 and 9 are at the same height. Divide by two, as whole numbers.

</details>

<details>
<summary>Hint 2: the tip</summary>

It is corner 14, so it is in step 7 on the left edge. Its width is 0 there. So left and
right are the same place, and it needs no case of its own.

</details>

<details>
<summary>Hint 3: half of the width</summary>

From the middle to an edge it is only half of the width. `side` says in which direction.

</details>

<details>
<summary>Worked solution: decode the strip</summary>

![The blade strip's fifteen vertices, numbered: even numbers up the left edge, odd up the right, from 0 and 1 at the root to 14 alone at the tip. Each triangle is a vertex and the two before it, so each quad between two pairs is two triangles.](images/blade-strip-vertex-order.svg)

```glsl
// Shaders/Grass/Grass.vert.glsl - one blade, built from gl_VertexIndex (section 4).
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"
#include "GrassTypes.h"
#include "Terrain.glsl"

layout(set = 1, binding = 1) uniform GrassBlock { GrassParameters grass; };

layout(location = 2) out float bladeT;        // 0 at the root, 1 at the tip
layout(location = 3) out float bladeSide;     // -1 on the left edge, +1 on the right

const uint SEGMENTS = 7u;   // 7 pairs of vertices and a tip: 15 vertices

void main()
{
    // Which vertex of the strip this is: a pair per segment, then the tip.
    uint  segment = uint(gl_VertexIndex) / 2u;                // 0 .. SEGMENTS
    float side    = (gl_VertexIndex & 1) == 0 ? -1.0 : 1.0;    // left, right
    float t       = float(segment) / float(SEGMENTS);

    // For now one blade, half a metre tall, standing on the ground at the origin.
    float height    = 0.5;
    float width     = 0.05;
    vec3  root      = vec3(0.0, terrainHeight(vec2(0.0), grass.terrainShape), 0.0);
    float halfWidth = 0.5 * width * (1.0 - t * t);             // full width low down, a point at the tip

    vec3 position = root + vec3(side * halfWidth, t * height, 0.0);
    bladeT        = t;
    bladeSide     = side;
    gl_Position   = frame.viewProjection * vec4(position, 1.0);
}
```

In `CreatePipelines`, at the end of `blades`:

```cpp
        .topology       = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP,    // section 4
```

In `Record`, in place of the blade's lines:

```cpp
    // The blades: 15 vertices each, one instance per blade.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_grassPipeline);
    vkCmdDraw(commandBuffer, 15, m_bladeCount, 0, 0);
```

Half way up, `1 - t` leaves 2.5 cm of the width, and `1 - t * t` leaves 3.75 cm.

**The transfer.** Three pairs and a tip are 7. `SEGMENTS` is 3 then, and the draw has 7
vertices. Nothing else changes, because the shader works out everything from these two.
Chapter 26 draws its far blades like that. (Only the view below does not know it. It divides
the blade by seven on its own and goes on painting seven bands.)

</details>

### A view that shows the steps

Does the shader do what you mean? A picture of the finished blade does not tell you. So the
panel gets a choice of views, and "Strip" is the first of them: every step is a band, one
bright, the next dark, and the left half is red, the right half green. The first `if` of the
fragment shader does it, and leaves again:

```glsl
// Shaders/Grass/Grass.frag.glsl - unlit for now (section 4); section 7 lights it.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "GrassTypes.h"

layout(set = 1, binding = 1) uniform GrassBlock { GrassParameters grass; };

layout(location = 2) in  float bladeT;
layout(location = 3) in  float bladeSide;
layout(location = 0) out vec4  outColor;

void main()
{
    if (grass.debugView == GRASS_VIEW_STRIP)
    {
        float band = mod(min(floor(clamp(bladeT, 0.0, 1.0) * 7.0), 6.0), 2.0) < 1.0 ? 1.0 : 0.6;
        outColor = vec4(band * (bladeSide < 0.0 ? vec3(0.9, 0.1, 0.1) : vec3(0.1, 0.9, 0.1)), 1.0);
        return;
    }
    outColor = vec4(mix(grass.rootColor.rgb, grass.tipColor.rgb, bladeT), 1.0);
}
```

`floor(bladeT * 7.0)` is the number of the step, and `mod` tells the even ones from the odd.
(`clamp` and `min` are for the edges. At the tip `bladeT` is 1, and that would be an eighth
step.) `bladeSide` runs from −1 to 1 across the blade, so it changes its sign in the middle.
Only the very tip is all red, because its one corner is a left one.

In the panel the choice is the first group:

```cpp
        if (ImGui::CollapsingHeader("Debug"))
        {
            ImGui::Combo("View", &settings.debugView, "Shaded\0Strip\0Normals\0");
        }
```

### Checkpoint 6: a leaf

Build and start. The blade is a leaf now. Under **Debug** set **View** to "Strip" and count:
seven bands, the lowest one bright, red on the left and green on the right. "Normals" shows
the same as "Shaded", until section 7.

**Predict,** then go half way round the blade with the mouse: where is the red now?

<details>
<summary>What you see</summary>

On the right. You look at the blade's back. `bladeSide` belongs to the blade and not to you.

</details>

If you see five loose triangles in place of a leaf, the pipeline still draws a list. If the
edges cross each other, look at `side`.

---

## 5. Which way a blade faces

In a meadow every blade looks another way. One number says which, **`facing`**, an angle
around the vertical. With it the blade gets directions of its own:

- **`front`** is where its face looks: (sin facing, 0, cos facing);
- **`up`** is up;
- **`right`** runs across the blade, at a right angle to both: `cross(up, front)`.

**Work it out** with the formula of Chapter 12, section 5: what are `front` and `right` for
a facing of 0, and for a quarter turn? And what does the camera, which stands at +Z, see of
the blade after a quarter turn?

<details>
<summary>Check your answers</summary>

For 0, `front` is (0, 0, 1), and (0, 1, 0) × (0, 0, 1) = (1, 0, 0). So `right` is +X, and
this is the blade that you have.

After a quarter turn `front` is (1, 0, 0), and `right` is (0, 0, −1), away from you. The
blade stands with its edge towards you, and it has no thickness. You see nothing.

</details>

**Write it** in `Grass.vert.glsl`. The height now runs along `up` and the width along
`right`. So that you see all sides, let the blade turn for now: `facing` is half of
`frame.time`, the seconds since the start.

<details>
<summary>The blade's own directions</summary>

In place of the lines from `// For now one blade` to `position`:

```glsl
    // The blade's own frame. front is where its face looks; right runs across it.
    float facing = 0.5 * frame.time;                           // for now: it turns round
    vec3  up     = vec3(0.0, 1.0, 0.0);
    vec3  front  = vec3(sin(facing), 0.0, cos(facing));
    vec3  right  = cross(up, front);                           // across the blade

    // For now one blade, half a metre tall, standing on the ground at the origin.
    float height    = 0.5;
    float width     = 0.05;
    vec3  root      = vec3(0.0, terrainHeight(vec2(0.0), grass.terrainShape), 0.0);
    float halfWidth = 0.5 * width * (1.0 - t * t);             // full width low down, a point at the tip

    vec3 position = root + up * t * height + right * side * halfWidth;
```

</details>

<a id="the-blade-turns"></a>

### Checkpoint 7: it turns

Build and start. The blade turns round once in about 13 seconds. Twice in each turn it gets
thin and is gone for a moment. In the "Strip" view red and green change places each time.

The pipeline says `VK_CULL_MODE_NONE`. **Predict:** what will you see with
`VK_CULL_MODE_BACK_BIT`? Try it.

<details>
<summary>What you see</summary>

For half of every turn the blade is missing. A closed mesh never shows you the back of its
surface, and so it does no harm to leave it out. A blade is a sheet, and you see both sides
of it. Put `NONE` back.

</details>

---

## 6. The curve

The blade is still as stiff as a ruler. Two numbers bend it. **`tilt`** says how far it
leans, and **`bend`** how much it bows. From them comes a smooth curve from the foot to the
tip, and the corners of the strip are put left and right of it.

> **Jump:** until now you knew the place of every corner. From here on you know four points,
> and a formula that makes a curve out of them. It is called a **cubic Bézier curve**:
>
> `B(t) = (1-t)³ P0 + 3(1-t)²t P1 + 3(1-t)t² P2 + t³ P3`, for `t` from 0 to 1.
>
> Read it as a mixture of four points. The four factors say how much of each there is. They
> change with `t`. None of them is ever negative, and together they are always 1. Two things
> follow. The curve begins at `P0` and ends at `P3`, and the two points between pull it to
> their side without lying on it. And it never leaves the box around the four points.
> Chapter 27 needs that, to know how far a blade can reach.

**Work it out:** what are the four factors for `t` = 0, for `t` = 1, and in the middle, for `t` = ½?

<details>
<summary>Check your answers</summary>

1, 0, 0, 0 at the foot, and 0, 0, 0, 1 at the tip. In the middle they are ⅛, ⅜, ⅜, ⅛. So
there the two points between count three times as much as the ends.

</details>

### Where the four points are

The curve lies in the plane of `up` and `back`, which is the opposite of `front`. A blade
leans backwards, so that its face turns to the sky. Two arrows in this plane describe it,
both of length 1:

- **`chord`** points from the foot to the tip. `tilt` turns it, from straight up at 0 to
  flat along `back` at 1. So a tilt of 1 is a quarter turn, π/2.
- **`arch`** stands at a right angle to it, on the side away from the ground. It is the
  direction in which the blade bows.

With the angle `lean` = `tilt` · π/2 these are

```text
 chord = cos(lean) · up + sin(lean) · back
 arch  = sin(lean) · up - cos(lean) · back
```

![A blade's four control points in the vertical plane of up and back. The chord runs from the root, P0, to the tip, P3, leaning back from upright by tilt times 90 degrees; arch is perpendicular to it, away from the ground. P1 and P2 sit a third and two thirds of the way along the chord, pushed out along arch by bend times height over 2, and the curve bows toward them.](images/blade-control-points.svg)

The foot is `P0`. The tip, `P3`, is as far along `chord` as the blade is high. `P1` and `P2`
stand at a third and at two thirds of the way, and are pushed along `arch`, by `bend` times
half of the height.

**Work it out:** which way does a blade bow that stands upright (`tilt` 0)? And one that
lies on the ground (`tilt` 1)?

<details>
<summary>Check your answers</summary>

For 0 the arch is −`back`, so an upright blade bows to its front. For 1 it is `up`: a blade
that lies flat bows to the sky, like a bridge.

</details>

### Two sliders, for now

A curve is best understood while you pull at it. So your one blade gets two sliders. They
will go again in section 9. The numbers travel in two places of `terrainShape` that nobody
uses. At the end of `GrassSettings`:

```cpp
    float     tilt              = 0.3f;     // for now (section 6): the one blade's
    float     bend              = 0.4f;     // for now
```

In the panel, after "Debug":

```cpp
        // For now (section 6): the one blade's own two numbers.
        if (ImGui::CollapsingHeader("Blade"))
        {
            debug_panels::sliderFloat("Tilt", &settings.tilt, 0.0f, 1.0f);
            debug_panels::sliderFloat("Bend", &settings.bend, 0.0f, 1.0f);
        }
```

In `WriteFrameBuffers`, in place of the line with `terrainShape`:

```cpp
        .terrainShape = { m_settings.terrainAmplitude, m_settings.terrainWavelength, m_settings.tilt, m_settings.bend },   // zw: for now
```

And in `Grass.vert.glsl`, after `width`:

```glsl
    float tilt   = grass.terrainShape.z;                       // for now: from the panel
    float bend   = grass.terrainShape.w;
```

<a id="ch25-bend-without-moving-the-root"></a>

### Attempt CH25-bend-without-moving-the-root: a curve for the blade to follow

Write the curve as a function above `main`:

```glsl
vec3 bezier(vec3 p0, vec3 p1, vec3 p2, vec3 p3, float t);
```

and use it. `main` makes the four points, as above, takes the point of the curve at its own
`t`, and puts the corner beside it: half of the width along `right`, as before. The old
straight line goes.

**Acceptance:** on paper, a blade of 0.5 m with a tilt of 0 and a bend of 0.4 has its middle
25 cm above the foot and 7.5 cm in front of it. Then Checkpoint 8.

**Transfer:** you pull "Bend" from 0 to 0.5, and the tip stays where it is. Measured along
the leaf, is the blade still half a metre long?

<details>
<summary>Hint 1: <code>back</code></summary>

It is `-front`. You need `chord` and `arch` before the points.

</details>

<details>
<summary>Hint 2: measured from the foot</summary>

All four points begin with `root`. To the second you add
`height * (chord / 3.0 + arch * bend * 0.5)`.

</details>

<details>
<summary>Hint 3: the middle of the blade on paper</summary>

`P1` and `P2` are 0.1 m in front of the foot. In the middle each of them counts ⅜, and the
other two are not in front of it at all.

</details>

<details>
<summary>Worked solution: <code>bezier</code>, and four points</summary>

```glsl
// The cubic Bezier curve: a weighted average of four points, the weights set by t.
vec3 bezier(vec3 p0, vec3 p1, vec3 p2, vec3 p3, float t)
{
    float s = 1.0 - t;
    return s * s * s * p0 + 3.0 * s * s * t * p1 + 3.0 * s * t * t * p2 + t * t * t * p3;
}
```

In `main`, after `front`:

```glsl
    vec3  back   = -front;
```

and in place of the lines with `halfWidth` and `position`:

```glsl
    // Four control points in the plane of up and back. chord runs root to tip;
    // arch is perpendicular to it, on the side away from the ground.
    float lean  = tilt * 1.5707963;                            // 0 upright, 1 lying flat
    vec3  chord = cos(lean) * up + sin(lean) * back;
    vec3  arch  = sin(lean) * up - cos(lean) * back;
    vec3  p0    = root;
    vec3  p1    = root + height * (chord / 3.0       + arch * bend * 0.5);
    vec3  p2    = root + height * (chord * 2.0 / 3.0 + arch * bend * 0.5);
    vec3  p3    = root + height * chord;

    vec3  center    = bezier(p0, p1, p2, p3, t);
    float halfWidth = 0.5 * width * (1.0 - t * t);             // full width low down, a point at the tip

    vec3 position = center + right * side * halfWidth;
```

**The transfer.** No, it gets longer, by 9 %. `height` is the way from the foot to the tip
in a straight line, and the blade takes the longer way round. In a meadow nobody notices,
and it saves the work of measuring a curve.

</details>

### Checkpoint 8: it bows

Build and start. Open **Blade** and look at the turning blade from the side:

- **Tilt** at 0 and **Bend** at 0: the stiff blade of before. Tilt at 1: it lies flat. The
  foot stays where it is, and the tip is always half a metre away from it. (From where you
  began, the hill rises to the right. So for half of each turn a blade that lies flat is
  inside it. That is right.)
- Tilt at 0 and Bend at 1: it bows to its front. Tilt at 1 and Bend at 1: a bridge.
- In "Strip" the bands follow the curve, and red and green keep to their sides.
- About 0.3 and 0.4 look like grass.

If the foot moves with a slider, one of the points does not begin at `root`. If the bridge
has its middle in the ground, `arch` has the wrong sign.

<details>
<summary>The same curve in one line. Chapter 26 uses it</summary>

Put the four points into the formula, and most of it cancels out:

```text
 B(t) = P0 + height · (chord · t + 1.5 · bend · arch · t · (1 - t))
```

A straight line along `chord`, and a parabola along `arch` that is highest in the middle.
For the blade of the attempt the middle is 1.5 · 0.4 · ¼ · 0.5 m = 7.5 cm in front, as
before.

</details>

---

## 7. Normals, two faces, and light

Look at the turning blade once more. It is the same green from every side, at noon and in
the evening. The sun does not know that it is there. For light you need a normal, and it has
to come from the curve.

### Along the blade

At the foot the blade looks to the side, and near a bowed tip it looks at the sky. So its
normal changes along the way. What you need is the direction in which the curve runs at `t`,
its **tangent**. For a formula like B(t) that is the **derivative**, and for a Bézier curve
it is a mixture again, this time of the three steps from point to point:

`B'(t) = 3(1-t)² (P1 - P0) + 6(1-t)t (P2 - P1) + 3t² (P3 - P2)`

**Work it out:** what is it at the foot, and what at the tip? Does that agree with how the
curve begins and ends?

<details>
<summary>Check your answer</summary>

3 (P1 − P0) at the foot, and 3 (P3 − P2) at the tip. The curve leaves the foot towards `P1`
and arrives at the tip from `P2`.

(You can test the formula with section 3's way, too: B(t + 0.01) − B(t − 0.01) points in the
same direction. The length does not matter here.)

</details>

### Away from the blade

The normal stands at a right angle to two directions: along the blade, and across it. That
is a cross product of the tangent and `right`. But it has two directions to choose from, and
the order of the two decides which.

**Work it out:** the blade stands upright with a facing of 0. `right` is (1, 0, 0) and the
tangent (0, 1, 0). Which order gives you `front`?

<details>
<summary>Check your answer</summary>

`cross(right, tangent)`: (0·0 − 0·1, 0·0 − 1·0, 1·1 − 0·0) = (0, 0, 1). The other order
gives (0, 0, −1), out of the back.

</details>

<a id="ch25-normals-from-the-curve"></a>

### Attempt CH25-normals-from-the-curve: light on the front

- Write the derivative, beside `bezier`:

  ```glsl
  vec3 bezierDerivative(vec3 p0, vec3 p1, vec3 p2, vec3 p3, float t);
  ```

- The vertex shader gets two more outputs, at the locations that section 4 left free:
  `worldPosition` at 0 and `worldNormal` at 1. The normal is the one of the blade's front.
- The fragment shader gets the light. It is the ground's, with the blade's normal and the
  blade's color.
- Another view: `GRASS_VIEW_NORMALS` shows the normal as a color, `normal * 0.5 + 0.5`. (The
  colors look paler than these numbers, because the picture is encoded at the end.)

**Acceptance:** in the "Normals" view the color runs evenly from the foot to the tip, with
no step and no line down the middle. Then look at the light, below.

**Transfer:** Tilt 1 and Bend 0, and a facing of 0. What is the normal, and what is its
color in the view?

<details>
<summary>Hint 1: which <code>t</code></summary>

The tangent belongs to the same `t` as the point beside which the corner stands.

</details>

<details>
<summary>Hint 2: normals between the corners</summary>

The rasterizer mixes the normals of the corners, and a mixture of two arrows of length 1 is
shorter. So `normalize` once more for each pixel.

</details>

<details>
<summary>Hint 3: what the light needs</summary>

`FrameBlock.glsl`, `Lights.glsl` and π, and four inputs: the place, the normal, `bladeT`,
`bladeSide`. Copy the block of `Terrain.frag.glsl`.

</details>

<details>
<summary>Worked solution: the tangent, the normal, and the light</summary>

`Grass.vert.glsl`, before `bladeT`:

```glsl
layout(location = 0) out vec3  worldPosition;
layout(location = 1) out vec3  worldNormal;   // of the front face
```

after `bezier`:

```glsl
vec3 bezierDerivative(vec3 p0, vec3 p1, vec3 p2, vec3 p3, float t)
{
    float s = 1.0 - t;
    return 3.0 * s * s * (p1 - p0) + 6.0 * s * t * (p2 - p1) + 3.0 * t * t * (p3 - p2);
}
```

in `main`, after `center`:

```glsl
    vec3  tangent   = bezierDerivative(p0, p1, p2, p3, t);
```

and in place of the lines from `position` to the end:

```glsl
    worldPosition = center + right * side * halfWidth;
    worldNormal   = normalize(cross(right, tangent));
    bladeT        = t;
    bladeSide     = side;
    gl_Position   = frame.viewProjection * vec4(worldPosition, 1.0);
```

`Grass.frag.glsl`, whole:

```glsl
// Shaders/Grass/Grass.frag.glsl
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"
#include "Lights.glsl"
#include "GrassTypes.h"

layout(set = 1, binding = 1) uniform GrassBlock { GrassParameters grass; };

layout(location = 0) in  vec3  worldPosition;
layout(location = 1) in  vec3  worldNormal;
layout(location = 2) in  float bladeT;
layout(location = 3) in  float bladeSide;
layout(location = 0) out vec4  outColor;

const float PI = 3.14159265;

void main()
{
    vec3 normal = normalize(worldNormal);   // for now: always the front's

    if (grass.debugView == GRASS_VIEW_STRIP)
    {
        float band = mod(min(floor(clamp(bladeT, 0.0, 1.0) * 7.0), 6.0), 2.0) < 1.0 ? 1.0 : 0.6;
        outColor = vec4(band * (bladeSide < 0.0 ? vec3(0.9, 0.1, 0.1) : vec3(0.1, 0.9, 0.1)), 1.0);
        return;
    }
    if (grass.debugView == GRASS_VIEW_NORMALS)
    {
        outColor = vec4(normal * 0.5 + 0.5, 1.0);
        return;
    }

    vec3 albedo = mix(grass.rootColor.rgb, grass.tipColor.rgb, bladeT);

    vec3 color = albedo * lightHeader.ambient.rgb;
    if (lightHeader.sunIndex >= 0)
    {
        vec3  L;
        vec3  irradiance = lightIrradiance(lights[lightHeader.sunIndex], worldPosition, L);
        color += albedo / PI * irradiance * max(dot(normal, L), 0.0);
    }
    outColor = vec4(color, 1.0);
}
```

**The transfer.** The tangent is `back`, (0, 0, −1), and `right` × `back` is (0, 1, 0). A
blade that lies flat looks at the sky. The view shows (0.5, 1, 0.5), a light green.

</details>

### Watch it turn

Build and start. Set **Tilt** and **Bend** to 0, so that the blade stands upright, and watch
it turn. The sun stands behind you.

**What is wrong with the light, and when?**

<details>
<summary>Check your answer</summary>

When the blade turns its face to you, it is light. When it turns its back to you, it is four
times darker, and yet the sun shines straight onto this side. The shader does not know that
you see the back. The normal still points out of the front, away from the sun.

</details>

A blade is one sheet with two faces, and there is one normal for both. But a pixel can ask
which face it belongs to. `gl_FrontFacing` is true if the corners of its triangle run
counter-clockwise on the screen, because that is what the pipeline calls the front.

**Work it out:** do they, when you look at the blade's front? Take the first triangle, for a
facing of 0: corners 0 and 1 at the foot, left and right, and corner 2 above 0.

<details>
<summary>Check your answer</summary>

Yes. Then "front" for the rasterizer and the side of your normal are the same, and Vulkan
keeps it so for the whole strip (section 4).

![The strip's first triangle seen from +Z, with +X to the right and +Y up: vertex 0 at the root's left edge, vertex 1 at the root's right edge, vertex 2 one step up on the left edge. Going 0, 1, 2 and back to 0 turns counter-clockwise, and the normal points out of the page, toward you.](images/first-blade-triangle-winding.svg)

</details>

**Write it:** one line of the fragment shader changes. A pixel of the back turns the normal round.

<details>
<summary>The line</summary>

```glsl
    // One triangle, two faces: light the face you are looking at.
    vec3 normal = normalize(worldNormal) * (gl_FrontFacing ? 1.0 : -1.0);
```

</details>

<a id="grass-blades-field-checkpoint"></a>

### Checkpoint 9: both sides

Build and start. The upright blade is light when it shows you its face and when it shows you
its back. It gets darker only while it turns away from the sun. Set Tilt to 0.3 and Bend to
0.4 again: now the light changes along the blade as well, because the tip looks up and the
foot looks to the side.

If it is the other way round now, light only when the sun is behind the blade, the pipeline
has the wrong `frontFace`, or the factor is turned round.

(Real leaves let some light through, so that a blade with the sun behind it glows. Chapter
27 does that.)

---

<a id="grass-blades-light"></a>

# Part 2 — A field (sections 8–9)

## 8. Stones, shadows, and teardown

The blade stands alone on bare hills. Two tall stones will give it company, and a shadow.

### First a sky

A stone is an ordinary mesh, and the scene renderer draws it. The shader for meshes reads
the light of a sky, at bindings 10 to 12 of set 0. So this demo needs a sky before it can
have a stone. The others have got theirs in Chapter 23, section 9, and the light from it in
Chapter 24, section 4. **Do the same here:**

- The demo owns a `Sky`. It is made in `Setup`, after the pipelines, and given back in `Teardown`.
- `SetImageBasedLighting` tells the scene renderer where the light of this sky is.
- `Record` updates it before the scene pass, with the panel's sun, and draws it as the last
  thing in the pass.

<details>
<summary>The sky's lines</summary>

`GrassDemo.h` includes these, for the whole section:

```cpp
#include "PillowFort/Scene/DrawItem.h"
#include "PillowFort/Scene/Scene.h"
```

```cpp
#include "PillowFort/VulkanGraphics/ShadowMaps.h"
#include "PillowFort/VulkanGraphics/Sky.h"
```

A member after `m_sceneRenderer`:

```cpp
    vulkan_graphics::Sky           m_sky;   // Chapter 23
```

At the end of `Setup`:

```cpp
    if (auto result = m_sky.Initialize(m_context.vulkan, m_context.pipelineCache, m_context.formats); !result)   // Chapter 23
    {
        return result;
    }
    m_sceneRenderer.SetImageBasedLighting(m_sky.Lighting());   // Chapter 24: the stones are drawn with the mesh pipelines
```

In `Record`, before `clearColor`, and before `endScenePass`:

```cpp
    // Chapter 23: the sky's sun is the panel's, the one WriteFrameBuffers gave the light buffer.
    m_sky.Update(commandBuffer, frameIndex, frame.sky,
                 { .sunDirection  = sunTravelDirection(m_settings.sunElevation, m_settings.sunAzimuth),
                   .sunIrradiance = glm::vec3(m_settings.sunIntensity) });
```

```cpp
    m_sky.Draw(commandBuffer, view, projection);   // Chapter 23: after the ground, the stones, and the blades
```

In `Teardown`, first after `device`:

```cpp
    m_sky.Shutdown();                                              // Chapter 23
```

</details>

### Two stones

**Work it out:** only the shaders know how high the ground is. The program itself does not.
If somebody pulls "Hill height" to its end, the ground goes down to −2 m in some places and
up to 2 m in others. From where to where do you make a stone, so that it stands in the
ground everywhere and still looks out of the highest hill?

<details>
<summary>Check your answer</summary>

From −2 m to 3 m. So it is a cube, stretched to 5 m, with its middle at 0.5 m. In most
places a good part of it is in the ground. Nobody sees that part, and it costs next to
nothing. (Now you know why the slider ends at 2 m.)

</details>

**Write `CreateStones`.** It is a small scene, like those of Chapter 12:

- one material, "Stone", with the linear color (0.25, 0.24, 0.22);
- one mesh, a cube of 1 m, that uses it;
- two nodes with this mesh, at (−3.5, 0.5, 3.5) and at (3, 0.5, −2.5). Both have the scale
  (0.8, 5, 0.6).

The scene renderer gets the material and the mesh. `Record` collects the draws and prepares
them before the scene pass. Give `PrepareDraws` the list twice, because the camera and the
sun see the same stones. In the pass it draws them. **Before the grass or after it?** Think
about what `RecordDraws` binds.

<details>
<summary>Check your answer, and <code>CreateStones</code></summary>

Before it. `RecordDraws` binds a pipeline of its own, set 0 with another layout, and a
material at set 1. If it came between the ground and the blade, the blade would find a
stone's material where it expects its own numbers. So the stones come first, and after them
the grass binds everything it needs.

```cpp
    InitializationResult CreateStones();        // section 8
```

```cpp
    // Section 8: something to cast a shadow on the grass.
    scene::Scene m_propScene;
    std::vector<scene::DrawItem> m_propDraws;
```

```cpp
InitializationResult GrassDemo::CreateStones()
{
    // Two standing stones: Chapter 11's cube through the scene renderer, there to
    // throw shadows across the blades. Each runs from 2 m below the origin, the
    // lowest the ground can be, to 3 m above it, so it stands in the ground wherever
    // the hills are - the CPU never needs to know the ground's height.
    m_propScene = scene::Scene{};
    const uint32_t material = m_propScene.AddMaterial(scene::Material{
        .name = "Stone", .baseColor = { 0.25f, 0.24f, 0.22f, 1.0f } });
    auto cube = scene::makeCube(1.0f);
    cube.submeshes[0].materialIndex = material;
    const uint32_t mesh = m_propScene.AddMesh("Standing stone", std::move(cube));
    uint32_t uploaded = scene::NO_COMPONENT;
    for (uint32_t i = 0; i < m_propScene.MaterialCount(); ++i)
    {
        if (auto result = m_sceneRenderer.AddMaterial(m_propScene.GetMaterial(i), uploaded); !result) { return result; }
    }
    if (auto result = m_sceneRenderer.AddMesh(m_propScene.GetMesh(mesh).data, uploaded); !result) { return result; }
    const glm::vec3 positions[] = { { -3.5f, 0.0f, 3.5f }, { 3.0f, 0.0f, -2.5f } };
    for (const glm::vec3& position : positions)
    {
        const auto node = m_propScene.AddNode("Standing stone", scene::ROOT_NODE,
            scene::Transform{ .translation = position + glm::vec3(0.0f, 0.5f, 0.0f), .scale = { 0.8f, 5.0f, 0.6f } });
        m_propScene.SetMesh(node, mesh);
    }
    return InitializationResult::success();
}
```

At the end of `Setup`, after the sky's lines:

```cpp
    if (auto result = CreateStones(); !result) { return result; }   // section 8
```

In `Record`, after `WriteFrameBuffers`:

```cpp
    // Before the scene pass: the stones' draws (Chapter 19), drawn and casting shadows.
    m_propScene.UpdateWorldTransforms();
    m_propScene.CollectDraws(m_propDraws, nullptr);
    if (auto result = m_sceneRenderer.PrepareDraws(frameIndex, m_propDraws, m_propDraws); !result) { return result; }
```

and right after `beginScenePass`:

```cpp
    // The stones first: RecordDraws binds its own pipeline and set 0, and ours follow.
    m_sceneRenderer.RecordDraws(commandBuffer, frameIndex);
```

</details>

Build and start, and turn the wheel back. Two grey stones stand on the hills, and they seem
to float. Nothing throws a shadow.

### Shadows

**Write what is missing:**

- The demo keeps a `ShadowSettings`, and `Update` draws Chapter 17's panel for it, between
  the camera's and the grass's.
- `Record` calls `RecordShadows` before the scene pass. It asks for the direction of the
  sun, and that is known only after `WriteFrameBuffers`.
- The two fragment shaders of the grass, `Terrain.frag.glsl` and `Grass.frag.glsl`, take the
  sun's light times `sunShadow`. That function wants to know how far in front of the camera
  the pixel is. And both multiply their last color by `cascadeDebugColor`, so that "Show
  cascades" works on them, too.

<details>
<summary>The shadows, in <code>Record</code> and in two shaders</summary>

```cpp
    vulkan_graphics::ShadowSettings m_shadowSettings;
```

In `Update`, before `drawGrassPanel`:

```cpp
    drawShadowPanel(m_shadowSettings);
```

In `Record`, after `PrepareDraws`:

```cpp
    // The sun's cascades (Chapter 17). WriteFrameBuffers has given the sun its direction.
    if (auto result = m_sceneRenderer.RecordShadows(commandBuffer, frameIndex, m_camera, view, aspect,
                                  m_sceneRenderer.SunDirection(frameIndex), m_shadowSettings); !result) { return result; }
```

In both shaders, after `Lights.glsl`:

```glsl
#include "Shadows.glsl"
```

in `main`, before the line with the ambient light:

```glsl
    float viewDepth = -(frame.view * vec4(worldPosition, 1.0)).z;   // Chapter 17's cascade choice
```

in the block of the sun, in place of its last line:

```glsl
        float shadow     = sunShadow(worldPosition, normal, viewDepth);
        color += albedo / PI * irradiance * max(dot(normal, L), 0.0) * shadow;
```

and at the end of `main`:

```glsl
    outColor = vec4(color * cascadeDebugColor(viewDepth), 1.0);   // white unless "Show cascades" is on
```

`sunShadow` gets the normal of the side that you look at, for the blade the one that has
been turned round already. It moves the question a little away from the surface (Chapter 17,
section 9), and it has to be the right side.

</details>

### Light from the sky

"Light the scene with the sky" is ticked in the "Tone mapping" window, and in this demo it
does nothing. The shader of the stones can take the light of a sky, but nobody has told it
to. The shaders of the ground and the blade are your own, and they know nothing of a sky.
All three add the same dim blue everywhere. **Repair it.** Chapter 24 has left everything
ready:

- `FrameData::ambientMode` says which of the two counts, `AMBIENT_SKY` or `AMBIENT_FLAT`.
  `skyLightsScene(frame.sky)` tells you what to write into it.
- Set 0, binding 10 is a cube map. For the direction of a normal it gives the light that a
  surface facing that way gets from the whole sky.

`WriteFrameBuffers` does not get `frame.sky`. So `Record` puts the answer into a member
before it calls.

<details>
<summary>The sky's light, for the ground and the blade</summary>

In both fragment shaders, after the block at set 1:

```glsl
layout(set = 0, binding = 10) uniform samplerCube skyDiffuse;   // Chapter 25 section 8: Chapter 24's sky light, E / pi
```

and in place of the line with the ambient light:

```glsl
    // Chapter 25 section 8: Chapter 24's switch - the sky's light around the normal, or Chapter 16's constant.
    vec3 ambient = frame.ambientMode == AMBIENT_SKY ? texture(skyDiffuse, normal).rgb : lightHeader.ambient.rgb;
    vec3 color   = albedo * ambient;
```

A member after `m_sky`:

```cpp
    bool                           m_skyLightsScene = false;   // Chapter 25, section 8: Chapter 24's switch, this frame
```

In `Record`, before `WriteFrameBuffers`:

```cpp
    m_skyLightsScene = vulkan_graphics::skyLightsScene(frame.sky);   // Chapter 25 section 8: for WriteFrameBuffers
```

In `WriteFrameBuffers`, after `makeFrameData`:

```cpp
    frameData.ambientMode    = m_skyLightsScene ? AMBIENT_SKY : AMBIENT_FLAT;   // Chapter 25 section 8: the sky's light
```

</details>

### Checkpoint 10: the sun goes down

Build and start. Under **Blade** set both sliders to 0, and turn the wheel back until the
distance is about 2 m.

1. Under **Sun** set the azimuth to 225°. Now the stone behind you on the left stands
   exactly between the sun and the blade. Its shadow ends 70 cm before it gets to the blade.
   **Predict** what happens when you lower the sun slowly, from 35° to 20°.
2. In the "Tone mapping" window open **Sky** and choose "Sun sky". Turn the azimuth.
3. Untick "Light the scene with the sky", and look at the side of a stone and of a hill that
   is turned away from the sun.
4. In the "Shadows" panel tick "Show cascades".

<details>
<summary>What you see</summary>

1. The shadow gets longer. At about 29° it reaches the foot of the blade, and then it
   climbs. At 26° two thirds of the blade are dark, and at 24° all of it. The edge of a
   shadow is a slope in the air, from the top of the stone down to the place where the
   shadow ends on the ground. When that place moves on behind the blade, the slope passes
   the blade higher and higher.
2. The sky takes the place of the blue. The bright spot of the sun, the light sides of the
   hills and both shadows move together.
3. The shade loses its color from the sky and gets the fixed dim blue back.
4. The ground and the blade are tinted like the stones: red close to you, then green, blue
   and yellow.

</details>

If the stones throw no shadow on the ground, `Terrain.frag.glsl` still has its old light. If
validation complains about binding 10, 11 or 12, `SetImageBasedLighting` is missing.

### Giving it back

`Teardown` has grown bit by bit. What was made last goes first, the scene renderer goes
last, and each handle is null afterwards.

**Work it out:** why null? The objects are gone, and nobody uses the handles any more.

<details>
<summary>Check your answer, and <code>Teardown</code></summary>

`Setup` may run again on the same object. That happens when you come back from another demo,
and when somebody changes the number of samples (Chapter 18, section 7). If this second
`Setup` fails half way, `Teardown` runs, and finds the old handles of things that are long
gone. It would destroy them twice. A null handle can be destroyed as often as you like.

```cpp
void GrassDemo::Teardown()
{
    const VkDevice device = m_context.vulkan.device;
    m_sky.Shutdown();                                              // Chapter 23
    vkDestroyPipeline(device, m_grassPipeline, nullptr);
    vkDestroyPipeline(device, m_terrainPipeline, nullptr);
    vkDestroyPipelineLayout(device, m_pipelineLayout, nullptr);
    vkDestroyDescriptorPool(device, m_descriptorPool, nullptr);   // frees the sets
    vkDestroyDescriptorSetLayout(device, m_grassSetLayout, nullptr);
    m_grassPipeline   = VK_NULL_HANDLE;
    m_terrainPipeline = VK_NULL_HANDLE;
    m_pipelineLayout  = VK_NULL_HANDLE;
    m_descriptorPool  = VK_NULL_HANDLE;
    m_grassSetLayout  = VK_NULL_HANDLE;
    m_grassSets       = {};

    for (AllocatedBuffer& parameters : m_parameterBuffers)
    {
        destroyBuffer(m_context.vulkan, parameters);
    }
    m_bladeCount = 0;

    m_propDraws.clear();
    m_propScene = scene::Scene{};
    m_sceneRenderer.Shutdown();
}
```

The list of draws and the scene are cleared, too. They name a mesh and a material in the
scene renderer, which goes last.

</details>

---

## 9. Forty thousand blades

One blade is done. Everything about it follows from a few numbers, so a meadow is no more
than a larger number in the draw. Try it at once.

### One number

In `CreateBlades`:

```cpp
    m_bladeCount = 40000;   // for now
```

Now all of them stand in the same place. The shader knows which copy it is working on,
`gl_InstanceIndex`. For now let that say where it stands. In `Grass.vert.glsl`, in place of
the line with `root`:

```glsl
    // For now: 200 rows of 200, 10 cm apart.
    vec3 root = vec3(float(gl_InstanceIndex % 200) * 0.1 - 10.0, 0.0, float(gl_InstanceIndex / 200) * 0.1 - 10.0);
    root.y    = terrainHeight(root.xz, grass.terrainShape);
```

And step back. You looked at one blade from all sides, but you walk through a field. So the
camera flies now, at the height of your eyes, 9 m from the middle. This is the constructor,
as it stays:

```cpp
// CPU state only, no GPU work (Chapter 09): where the camera starts. Walking
// height, 9 m from the middle of the patch, looking slightly down, flying.
GrassDemo::GrassDemo()
{
    m_controls.active              = scene::ControllerKind::Fly;
    m_cameraTransform.translation  = glm::vec3(0.0f, 1.6f, 9.0f);
    m_cameraTransform.rotation     = scene::rotationFromYawPitch({ .yaw = 0.0f, .pitch = glm::radians(-8.0f) });
}
```

**Predict:** what does it look like? And what will be wrong with it?

### Checkpoint 11: forty thousand at once

Build and start. (Set Tilt to 0.3 and Bend to 0.4, if they are not.)

<details>
<summary>What you see</summary>

The hill is green, and it is no meadow. The blades stand in rows, like corn that a machine
has sown, and the rows run together in the distance. All are equally high, lean the same way
and turn in step. Pull at "Tilt", and forty thousand blades obey.

The shadow of the stone lies across the rows as a dark band.

</details>

It took one number and two lines of a shader. There is no list of blades, and nothing but a
number tells one from the next.

### One in every square

Each blade needs numbers of its own, and they come out of a buffer now. A `GrassBlade` holds
the place, the direction, the height, the width, the tilt and the bend.

**Work it out:** where do you put them? The field is 20 × 20 m, so there are 40,000 squares
of 10 × 10 cm, one for each blade. You could let chance choose every place in the whole
field. Then a square gets one blade on average, and the share of squares that get none is
1/e. How much is that? What would you see?

<details>
<summary>Check your answer</summary>

37 % of the squares would stay empty, and 26 % would get two blades or more. You would see
bald spots and tufts. That is what chance looks like.

A meadow is even. So each square gets exactly one blade, and chance decides only *where in
its square* it stands. The rows are gone, and there are no holes. This is called a
**jittered grid**.

</details>

<a id="ch25-forty-thousand"></a>

### Attempt CH25-forty-thousand: no two alike

Write the first half of `CreateBlades`, and let the vertex shader read what it makes.

- These constants and a buffer join the class:

  ```cpp
      // The patch: PATCH_SIDE x PATCH_SIDE cells of BLADE_SPACING metres, one blade in each.
      static constexpr float    BLADE_SPACING = 0.1f;
      static constexpr uint32_t PATCH_SIDE    = 200;     // 20 m square, 40 000 blades
  ```

  ```cpp
      vulkan_graphics::AllocatedBuffer m_blades;
  ```

- Fill a `std::vector<GrassBlade>`, one blade for each cell, with the middle of the patch on
  the origin. Each blade faces anywhere. It is 35 to 70 cm high and 3.5 to 5.5 cm wide, with
  a tilt from 0.10 to 0.45 and a bend from 0.10 to 0.50. `m_bladeCount` is the size of the
  list.
- Chance comes from `std::mt19937` and `std::uniform_real_distribution<float>`. Start it
  with a fixed number, 1234. Why fixed?
- The blades are written once, and the graphics card reads them for ever. So they go into
  its own memory, through a staging buffer, as a mesh did in Chapter 11, section 6. Who
  reads them? That decides about the barrier.
- `CreateDescriptors` gets binding 0, a storage buffer for the vertex shader. Both sets
  point to the same one. Why is one enough for two frames in flight?
- In the vertex shader the buffer is `readonly`, `std430`, set 1, binding 0. The blade comes
  from the place `gl_InstanceIndex`. And then **everything "for now" goes**: the turning,
  the height and the width, the rows, both sliders.

**Acceptance:** Checkpoint 12. Then search for "for now" in `Demos/Grass` and
`Shaders/Grass`. Nothing may be left.

**Transfer:** how much memory do the blades need? And how often does the shader ask how high
the ground is under one blade?

<details>
<summary>Hint 1: a place in a cell</summary>

`start + (x + chance) * BLADE_SPACING`, with a chance from 0 to 1, and a `start` of −10 m.

</details>

<details>
<summary>Hint 2: the barrier</summary>

The copy has written, and the vertex shader reads a storage buffer. The tables at the end of
Chapter 4 have this row. As with the mesh, the layer will not tell you if the barrier is
missing.

</details>

<details>
<summary>Hint 3: what has to go</summary>

In the shader: `facing` from the time, `height`, `width`, `tilt`, `bend`, and the three
lines with the rows. In C++: two settings, the group "Blade", and the two numbers in
`terrainShape`.

</details>

<details>
<summary>Worked solution: a jittered grid, and its buffer</summary>

```cpp
InitializationResult GrassDemo::CreateBlades()
{
    // A fixed seed: the same field every run, so screenshots can be compared.
    std::mt19937                          random(1234u);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);

    std::vector<GrassBlade> blades;
    blades.reserve(PATCH_SIDE * PATCH_SIDE);
    const float start = -0.5f * BLADE_SPACING * static_cast<float>(PATCH_SIDE);
    for (uint32_t z = 0; z < PATCH_SIDE; ++z)
    {
        for (uint32_t x = 0; x < PATCH_SIDE; ++x)
        {
            // One blade somewhere in each cell: a jittered grid, never a clump or a gap.
            const float rootX = start + (static_cast<float>(x) + unit(random)) * BLADE_SPACING;
            const float rootZ = start + (static_cast<float>(z) + unit(random)) * BLADE_SPACING;
            blades.push_back(GrassBlade{
                .rootAndFacing = { rootX, 0.0f, rootZ, unit(random) * 6.2831853f },
                .shape         = { 0.35f + 0.35f * unit(random),     // height, metres
                                   0.035f + 0.02f * unit(random),    // width, metres
                                   0.10f + 0.35f * unit(random),     // tilt
                                   0.10f + 0.40f * unit(random) },   // bend
            });
        }
    }
    m_bladeCount = static_cast<uint32_t>(blades.size());

    // Written once and read by the GPU ever after: device-local, filled through a
    // staging buffer the way Chapter 11, section 6 fills a mesh.
    const VkDeviceSize size    = sizeof(GrassBlade) * blades.size();
    AllocatedBuffer    staging = createBuffer(m_context.vulkan, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
    m_blades = createBuffer(m_context.vulkan, size,
                            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
    if (staging.buffer == VK_NULL_HANDLE || staging.allocation == VK_NULL_HANDLE
        || staging.mapped == nullptr || staging.size < size || m_blades.buffer == VK_NULL_HANDLE)
    {
        destroyBuffer(m_context.vulkan, staging);
        return InitializationResult::failure("Creating the blade buffer failed.");
    }
    std::memcpy(staging.mapped, blades.data(), static_cast<size_t>(size));
    if (vmaFlushAllocation(m_context.vulkan.allocator, staging.allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        destroyBuffer(m_context.vulkan, staging);
        return InitializationResult::failure("Flushing the blade staging buffer failed.");
    }
    const InitializationResult uploaded = immediateSubmit(m_context.vulkan, [&](VkCommandBuffer commandBuffer) {
        const VkBufferCopy region{ .srcOffset = 0, .dstOffset = 0, .size = size };
        vkCmdCopyBuffer(commandBuffer, staging.buffer, m_blades.buffer, 1, &region);
        // The copy's writes, visible to the vertex shader in every later submission.
        memoryBarrier(commandBuffer,
                      VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
    });
    destroyBuffer(m_context.vulkan, staging);   // immediateSubmit established that this temporary is no longer in use
    if (!uploaded) { return uploaded; }

    // Rewritten every frame from the panel: one per frame in flight (Chapter 8, section 6).
    for (AllocatedBuffer& parameters : m_parameterBuffers)
    {
        parameters = createBuffer(m_context.vulkan, sizeof(GrassParameters),
                                  VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
        if (parameters.buffer == VK_NULL_HANDLE || parameters.mapped == nullptr)
        {
            return InitializationResult::failure("Creating a grass parameter buffer failed.");
        }
    }
    return InitializationResult::success();
}
```

```cpp
InitializationResult GrassDemo::CreateDescriptors()
{
    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding         = 0,   // the blades
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_VERTEX_BIT },
        { .binding         = 1,   // the parameters
          .descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT },
    };
    // One set per frame in flight: the layout, a pool counted from it, and both sets (Chapter 20 section 4).
    if (!createDescriptorSets(m_context.vulkan, bindings, m_grassSetLayout, m_descriptorPool, m_grassSets))
    {
        return InitializationResult::failure("Creating the grass's descriptor sets failed.");
    }

    // Both sets point at the one blade buffer; each at its own frame's parameters.
    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        const VkDescriptorBufferInfo bladeInfo{ .buffer = m_blades.buffer, .offset = 0, .range = VK_WHOLE_SIZE };
        const VkDescriptorBufferInfo parameterInfo{
            .buffer = m_parameterBuffers[i].buffer, .offset = 0, .range = sizeof(GrassParameters) };
        const VkWriteDescriptorSet writes[] = {
            { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
              .dstSet          = m_grassSets[i],
              .dstBinding      = 0,
              .descriptorCount = 1,
              .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
              .pBufferInfo     = &bladeInfo },
            { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
              .dstSet          = m_grassSets[i],
              .dstBinding      = 1,
              .descriptorCount = 1,
              .descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
              .pBufferInfo     = &parameterInfo },
        };
        vkUpdateDescriptorSets(m_context.vulkan.device, 2, writes, 0, nullptr);
    }
    return InitializationResult::success();
}
```

`Teardown` gets a line, after the loop over the parameter buffers:

```cpp
    destroyBuffer(m_context.vulkan, m_blades);
```

In `WriteFrameBuffers` the line with `terrainShape` ends with `0.0f, 0.0f` again:

```cpp
        .terrainShape = { m_settings.terrainAmplitude, m_settings.terrainWavelength, 0.0f, 0.0f },
```

`tilt`, `bend` and the group "Blade" leave `GrassSettings` and the panel. And this is
`Grass.vert.glsl`, as it stays:

```glsl
// Shaders/Grass/Grass.vert.glsl - one blade per instance, built from gl_VertexIndex.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"
#include "GrassTypes.h"
#include "Terrain.glsl"

layout(set = 1, binding = 0, std430) readonly buffer BladeBlock { GrassBlade blades[]; };
layout(set = 1, binding = 1) uniform GrassBlock { GrassParameters grass; };

layout(location = 0) out vec3  worldPosition;
layout(location = 1) out vec3  worldNormal;   // of the front face
layout(location = 2) out float bladeT;        // 0 at the root, 1 at the tip
layout(location = 3) out float bladeSide;     // -1 on the left edge, +1 on the right

const uint SEGMENTS = 7u;   // 7 pairs of vertices and a tip: 15 vertices

// The cubic Bezier curve, and its derivative: the direction the curve runs at t.
vec3 bezier(vec3 p0, vec3 p1, vec3 p2, vec3 p3, float t)
{
    float s = 1.0 - t;
    return s * s * s * p0 + 3.0 * s * s * t * p1 + 3.0 * s * t * t * p2 + t * t * t * p3;
}

vec3 bezierDerivative(vec3 p0, vec3 p1, vec3 p2, vec3 p3, float t)
{
    float s = 1.0 - t;
    return 3.0 * s * s * (p1 - p0) + 6.0 * s * t * (p2 - p1) + 3.0 * t * t * (p3 - p2);
}

void main()
{
    GrassBlade blade = blades[gl_InstanceIndex];

    // Which vertex of the strip this is: a pair per segment, then the tip.
    uint  segment = uint(gl_VertexIndex) / 2u;                // 0 .. SEGMENTS
    float side    = (gl_VertexIndex & 1) == 0 ? -1.0 : 1.0;    // left, right
    float t       = float(segment) / float(SEGMENTS);

    // The blade's own frame. front is where its face looks while it stands
    // upright; it leans the other way, toward back.
    float facing = blade.rootAndFacing.w;
    vec3  up     = vec3(0.0, 1.0, 0.0);
    vec3  front  = vec3(sin(facing), 0.0, cos(facing));
    vec3  back   = -front;
    vec3  right  = cross(up, front);                           // across the blade

    float height = blade.shape.x;
    float width  = blade.shape.y;
    float tilt   = blade.shape.z;
    float bend   = blade.shape.w;

    vec3 root = vec3(blade.rootAndFacing.x, 0.0, blade.rootAndFacing.z);
    root.y    = terrainHeight(root.xz, grass.terrainShape);

    // Four control points in the plane of up and back. chord runs root to tip;
    // arch is perpendicular to it, on the side away from the ground.
    float lean  = tilt * 1.5707963;                            // 0 upright, 1 lying flat
    vec3  chord = cos(lean) * up + sin(lean) * back;
    vec3  arch  = sin(lean) * up - cos(lean) * back;
    vec3  p0    = root;
    vec3  p1    = root + height * (chord / 3.0       + arch * bend * 0.5);
    vec3  p2    = root + height * (chord * 2.0 / 3.0 + arch * bend * 0.5);
    vec3  p3    = root + height * chord;

    vec3  center    = bezier(p0, p1, p2, p3, t);
    vec3  tangent   = bezierDerivative(p0, p1, p2, p3, t);
    float halfWidth = 0.5 * width * (1.0 - t * t);             // full width low down, a point at the tip

    worldPosition = center + right * side * halfWidth;
    worldNormal   = normalize(cross(right, tangent));
    bladeT        = t;
    bladeSide     = side;
    gl_Position   = frame.viewProjection * vec4(worldPosition, 1.0);
}
```

With a fixed start the same meadow grows every time. So you can compare a picture of today
with one of tomorrow. And one buffer is enough, because after `Setup` nobody writes it.

**The transfer.** 40,000 times 32 bytes are 1.28 MB. And each of the fifteen corners asks
anew, so there are 600,000 questions for 40,000 answers. Chapter 26 lets a compute shader
ask once for each blade.

</details>

### Checkpoint 12: a meadow

Build and start. **W**, **A**, **S** and **D** take you through it, and with the right mouse
button held down you look around.

- No blade is like the next. In the "Strip" view each has its seven bands.
- The stone's shadow is hard to find now. Rise with **E** and look down, and it lies across
  the grass.
- Set **Hill height** to 2 and **Hill spacing** to 5, and go to the feet of the blades.
  **What is wrong there, and why?**

<details>
<summary>Check your answer</summary>

Some blades hang above the ground, and others are sunk into it, by up to 46 cm. A blade asks
the function for the height at its own place. The ground asks it only at the corners of its
cells, half a metre apart, and is flat between them. On the gentle hills that you began with
the two differ by 6 mm at most, and nobody sees it. Chapter 48 makes the blades stand on the
triangles.

</details>

![The grass field in the Strip view, with the two grey stones and the ball. Every blade is a curved, tapering strip split down its length into a red half and a green half, each half banded bright and dark along the blade, and each blade ends in a point. Dark ground shows through between the clumps.](images/25-strip-view.jpg)

(The picture is from the finished engine. There the blades grow in clumps and throw
shadows of their own, and a ball pushes them aside.)

### What it still lacks

Start the program again, and look at the far end of the field while you move. Then set
**Samples per pixel** in the "MSAA" window to 4x and look again. Go to the edge of the
patch. **What would you change next?** Make a list.

<details>
<summary>Check your list</summary>

- **It flickers in the distance.** In a window of 720 lines a blade that is 20 m away is
  less than two pixels wide at its foot, and its tip is thinner than a pixel. So the tips
  fall apart into dots, and they are other dots in every frame. Four samples calm that down,
  but do not cure it. Chapter 26 draws far blades with fewer steps, and Chapter 27 draws
  none of them thinner than a set number of pixels.
- **It ends,** ten metres from the middle. And the blades behind you are worked out like all
  the others. Chapter 26 makes the field anew in each frame, around you and only where you
  look.
- **Nothing moves,** and the blades are mixed like sand. Real grass grows in clumps, and the
  wind goes through it. That is Chapter 27.
- **The blades throw no shadows.** Why not draw them into the shadow maps, as the stones
  are? They would have to be drawn four times more, once for each map. In the two far maps a
  texel is 4 cm and 14 cm wide, so that chance decides whether a blade is in them at all.
  And from close up a thin sheet throws a shadow on itself. Chapter 27, section 8 finds
  another way.

</details>

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| No blades, only the ground | `Blades:` in the panel says 0. Or the blade's draw stands before its pipeline is bound |
| Loose triangles in place of blades | The topology is still a list (section 4) |
| Half of the blades are missing, and other ones when you go round | The pipeline culls the back (section 5) |
| Every blade is light only while the sun is behind it | `frontFace` is not `COUNTER_CLOCKWISE`, or the normal is turned the wrong way round (section 7) |
| The ground is nearly black | The sun shines from below, because `sunTravelDirection` returns the way *to* the sun (section 2). Or its intensity is 0 |
| All blades have the same brightness | `worldNormal` does not arrive: compare the locations in both shaders |
| Blades in the ground, or above it | On steep, narrow hills that is the grid of the ground (checkpoint 12). On gentle ones the blade and the ground do not get the same `terrainShape` |
| Everything is pale | The panel's sRGB colors were written without `srgbToLinear` (section 2) |
| All blades stand on one spot | The shader reads `blades[0]`, and not `blades[gl_InstanceIndex]` |
| Validation names set 1 and binding 0 or 1 | The layout, the write and the shader do not agree: 0 is a storage buffer, 1 a uniform buffer |
| When you close the window, the log names an object that was not destroyed | It is missing in `Teardown` (section 8) |

---

## Exit check

Run `SandboxGame --demo Grass` with validation on, under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] In "Strip" every blade has seven bands, and in "Normals" its color runs evenly from
      the foot to the tip.
- [ ] **Predict,** and then try it for one run: in `CreateBlades` every tilt is 1 and every
      bend is 0. What does the field look like, and which color does it have in the
      "Normals" view?
- [ ] From above, both stones' shadows follow the sun when you turn its azimuth and lower it.
- [ ] With "Sun sky" the sky, the light and the shadows belong together. Without the sky
      everything is as before.
- [ ] Choose another demo and come back. The camera, the colors and the hills are as you left them.
- [ ] Change the number of samples, resize the window, close it: validation stays silent.

<details>
<summary>Check your prediction</summary>

The blades lie about like straw on a mown meadow. If the ground rises on the side to which
one lies, it disappears into the hill. Each looks straight up, so all of them have the same
color, (0.5, 1, 0.5), a light green. Put the lines back.

</details>

Next: [26 — Grass II: GPU Generation](26-Grass-GPU-Generation.md)

---

<a id="assembled-grass-owner"></a>

## Where this code goes later

<details>
<summary>Later stages change this chapter's code</summary>

You need nothing of this now. But if you look into the finished program, do not be surprised.

There the grass has a class of its own, `GrassField` (`Source/PillowFort/Demos/Grass/GrassField.h`), because [Chapter 41](41-Grass-On-The-Island.md) puts the
same grass on an island. It owns the buffers, the pipelines and the draws. `GrassDemo` keeps
the camera, the panel and the order of the frame. A `GrassField` cannot be copied or moved.
Whoever owns one calls its `Initialize` and `Shutdown`.

The two shaders of the blade are short there. They include `GrassVertexKernel.glsl` and
`GrassFragmentKernel.glsl`, which both scenes share. [Chapters 46 to 48](46-Capturing-Grass-Clumps.md) then draw whole
clumps where this chapter draws single blades, and give each blade more numbers.

</details>

---

## Sources

Per-lesson sources and their limits: [Concept sources](ConceptSources.md#compute-vegetation-and-water).

- Eric Wohllaib, "Procedural Grass in *Ghost of Tsushima*", GDC 2021: the [session](https://gdcvault.com/play/1027033/Advanced-Graphics-Summit-Procedural-Grass) and
  its [slides](https://media.gdcvault.com/GDC%2B2021/gdc_2021_procedural_grass_in_got.pdf).
- Accounts of the talk by others: Tiger Abrodi (tigerabrodi.blog), a summary on GitHub, and
  the notes on hexaquo.at.
- Cain Rademan, *Unity-Grass* (GitHub): a program whose description lists the methods it
  takes "mostly from the Tsushima talk": Bézier blades, clumps, thicker blades seen from the
  side, rounded normals, vertices towards the tip.
- 2Retr0, *GodotGrass* (GitHub): thicker blades "as suggested in the GoT GDC talk", clumps
  from cellular noise.
- WhiteWhale52, *GhostofTsushimaGrassRendering* (GitHub): tiles made by compute shaders,
  blades of 15 and of 7 vertices.
- Klemens Jahrmann and Michael Wimmer, "Responsive Real-Time Grass Rendering for General 3D
  Scenes", I3D 2017: an earlier method with *quadratic* Bézier blades. Chapter 26 compares
  its way of leaving blades out.
- The Khronos Group, *Vulkan Specification*, "Triangle Strips": the order of the corners in
  every second triangle (section 4).

### Where each technique comes from

What this guide says about the game rests on two kinds of sources. "Slides" are Wohllaib's
own; the number is the page of the PDF. "Accounts" means that at least two of the sources
above agree. Nobody has compared any of it with the game itself. "This guide" means that the
sources do not say how the game does it, or that the game does not do it.

| Technique | Source | Where |
| --- | --- | --- |
| Blades on a jittered grid, made in tiles by a compute shader, left out by view and distance | slides, p. 11 | Chapter 25, section 9; Chapter 26, sections 2–3 |
| A blade as a cubic Bézier curve with a tapering width, from height, width, tilt, bend and facing | slides, pp. 14, 24, 28–30; where exactly the four points are is this guide's | Chapter 25, section 6 |
| The normal from the curve's derivative | slides, pp. 28–30 | Chapter 25, section 7 |
| 15 vertices near, 7 far | slides, pp. 24, 27 | Chapter 25, section 4; Chapter 26, sections 5–6 |
| Vertices crowded towards the tip, and a morph before the switch | accounts | Chapter 26, sections 5–6 |
| The height of the foot read from the terrain | accounts (there from a texture, here from a function) | Chapter 25, section 3 |
| The 32 bytes of a blade, tiles of 4 m, how the density falls off, the capacities | this guide | Chapter 25, section 2; Chapter 26, sections 2 and 7 |
| Blades seen from the side are kept and made wider | accounts; slides, pp. 34–35, show the widening | Chapter 26, section 3; Chapter 27, section 3 |
| Leaving out what the last frame's depth hides | this guide | Chapter 26, section 9 |
| Clumps from Voronoi cells that share a direction and a color | slides, pp. 14, 16–21 | Chapter 27, section 1 |
| Clumps that share a height | accounts | Chapter 27, section 1 |
| Wind asked for at the place of each blade | slides, pp. 14, 31 | Chapter 27, section 2 |
| Wind from noise that moves, and a sway of each blade's own | accounts | Chapter 27, section 2 |
| A least width, carried as coverage | this guide | Chapter 27, section 4 |
| Normals tilted across the blade | slides, p. 33 | Chapter 27, section 5 |
| Far blades take the ground's normal | accounts; slides, pp. 36–37, do it with the clump's normal | Chapter 27, section 6 |
| Light through the blade, a highlight, darker roots | accounts; the formulas are this guide's | Chapter 27, section 7 |
| A raised sheet of ground that throws the grass's shadow, and shadows on the screen | slides, pp. 45–47, and one account; the details are this guide's | Chapter 27, section 8 |
| A ball that pushes blades aside | this guide | Chapter 27, section 9 |
| Short grass that folds one blade into two | accounts (not built) | Chapter 27, "Where to go from here" |

---

## Appendix: complete listings

What the chapter changed in more than one place, as it stands at the end. Use it to compare.

<details>
<summary><code>GrassDemo.h</code></summary>

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Grass toward Ghost of Tsushima: blades from the vertex shader (Chapter 25)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Grass/GrassDemo.h
#pragma once

#include "PillowFort/Demos/Demo.h"
#include "PillowFort/Scene/Camera.h"
#include "PillowFort/Scene/CameraControls.h"
#include "PillowFort/Scene/DrawItem.h"
#include "PillowFort/Scene/Scene.h"
#include "PillowFort/Scene/Transform.h"
#include "PillowFort/VulkanGraphics/SceneRenderer.h"
#include "PillowFort/VulkanGraphics/ShadowMaps.h"
#include "PillowFort/VulkanGraphics/Sky.h"
#include "Grass/GrassTypes.h"

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <vector>

namespace pf::demos::grass {

// What the panel edits (section 2). CPU state: it survives Teardown and Setup.
struct GrassSettings
{
    glm::vec3 rootColor   { 0.15f, 0.25f, 0.10f };   // sRGB, as the swatches show them
    glm::vec3 tipColor    { 0.54f, 0.65f, 0.27f };
    glm::vec3 groundColor { 0.27f, 0.25f, 0.17f };
    float     terrainAmplitude  = 1.2f;     // metres
    float     terrainWavelength = 40.0f;    // metres
    float     sunElevation      = 35.0f;    // degrees above the horizon
    float     sunAzimuth        = 230.0f;   // degrees, turning from -Z toward +X
    float     sunIntensity      = 3.0f;     // irradiance, in Chapter 16's units
    int       debugView         = 0;        // GRASS_VIEW_*
};

class GrassDemo final : public Demo
{
public:
    GrassDemo();                                                                         // sections 1 and 9
    const char*          Name() const override { return "Grass"; }
    InitializationResult Setup(const DemoContext& context) override;
    InitializationResult Resize(const vulkan_graphics::SceneTargets& targets) override;
    void                 Update(const FrameInput& input) override;
    InitializationResult Record(const RecordContext& frame) override;
    void                 Teardown() override;
    bool                 WantsCursorCaptured() const override { return m_controls.WantsCursorCaptured(); }
    void                 Deactivate() override { m_controls.ReleaseAll(); }

private:
    InitializationResult CreateBlades();        // sections 2 and 9
    InitializationResult CreateDescriptors();   // sections 2 and 9
    InitializationResult CreatePipelines();     // sections 1 to 4
    InitializationResult CreateStones();        // section 8
    InitializationResult WriteFrameBuffers(uint32_t frameIndex, const glm::mat4& view, const glm::mat4& projection);   // section 2

    // The patch: PATCH_SIDE x PATCH_SIDE cells of BLADE_SPACING metres, one blade in each.
    static constexpr float    BLADE_SPACING = 0.1f;
    static constexpr uint32_t PATCH_SIDE    = 200;     // 20 m square, 40 000 blades
    // The ground: TERRAIN_CELLS x TERRAIN_CELLS quads of TERRAIN_CELL metres.
    static constexpr float    TERRAIN_CELL  = 0.5f;
    static constexpr uint32_t TERRAIN_CELLS = 160;     // 80 m square

    DemoContext                    m_context;
    vulkan_graphics::SceneRenderer m_sceneRenderer;    // set 0: camera, sun, shadows; it also draws the stones
    vulkan_graphics::Sky           m_sky;   // Chapter 23
    bool                           m_skyLightsScene = false;   // Chapter 25, section 8: Chapter 24's switch, this frame

    // Section 2: the blades and the parameters, and the set that holds them.
    vulkan_graphics::AllocatedBuffer m_blades;
    uint32_t                         m_bladeCount = 0;
    std::array<vulkan_graphics::AllocatedBuffer, vulkan_graphics::FRAMES_IN_FLIGHT> m_parameterBuffers;
    VkDescriptorSetLayout            m_grassSetLayout = VK_NULL_HANDLE;
    VkDescriptorPool                 m_descriptorPool = VK_NULL_HANDLE;
    std::array<VkDescriptorSet, vulkan_graphics::FRAMES_IN_FLIGHT> m_grassSets{};

    // One layout for every pipeline of the grass.
    VkPipelineLayout m_pipelineLayout  = VK_NULL_HANDLE;
    VkPipeline       m_terrainPipeline = VK_NULL_HANDLE;
    VkPipeline       m_grassPipeline   = VK_NULL_HANDLE;

    // Section 8: something to cast a shadow on the grass.
    scene::Scene m_propScene;
    std::vector<scene::DrawItem> m_propDraws;

    // CPU state: it survives a Teardown.
    GrassSettings                   m_settings;
    vulkan_graphics::ShadowSettings m_shadowSettings;
    scene::Camera                   m_camera;
    scene::Transform                m_cameraTransform;   // where the camera is
    scene::CameraControls           m_controls;
    float                           m_time      = 0.0f;
    float                           m_deltaTime = 0.0f;
};

} // namespace pf::demos::grass
```

</details>

<details>
<summary><code>GrassDemo::Record</code></summary>

```cpp
InitializationResult GrassDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    const uint32_t        frameIndex    = frame.frameIndex;

    const VkExtent2D extent    = frame.targets.extent;
    const float     aspect     = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    const glm::mat4 view       = scene::viewMatrix(m_cameraTransform.Matrix());
    const glm::mat4 projection = m_camera.Projection(aspect);
    m_skyLightsScene = vulkan_graphics::skyLightsScene(frame.sky);   // Chapter 25 section 8: for WriteFrameBuffers
    if (auto result = WriteFrameBuffers(frameIndex, view, projection); !result) { return result; }

    // Before the scene pass: the stones' draws (Chapter 19), drawn and casting
    // shadows, then the sun's cascades (Chapter 17).
    m_propScene.UpdateWorldTransforms();
    m_propScene.CollectDraws(m_propDraws, nullptr);
    if (auto result = m_sceneRenderer.PrepareDraws(frameIndex, m_propDraws, m_propDraws); !result) { return result; }
    if (auto result = m_sceneRenderer.RecordShadows(commandBuffer, frameIndex, m_camera, view, aspect,
                                  m_sceneRenderer.SunDirection(frameIndex), m_shadowSettings); !result) { return result; }

    // Chapter 23: the sky's sun is the panel's, the one WriteFrameBuffers gave the light buffer.
    m_sky.Update(commandBuffer, frameIndex, frame.sky,
                 { .sunDirection  = sunTravelDirection(m_settings.sunElevation, m_settings.sunAzimuth),
                   .sunIrradiance = glm::vec3(m_settings.sunIntensity) });

    const VkClearColorValue clearColor{ { 0.35f, 0.50f, 0.75f, 1.0f } };   // linear
    beginScenePass(commandBuffer, frame.targets, &clearColor);

    // The stones first: RecordDraws binds its own pipeline and set 0, and ours follow.
    m_sceneRenderer.RecordDraws(commandBuffer, frameIndex);

    m_sceneRenderer.BindFrameSet(commandBuffer, m_pipelineLayout, frameIndex);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipelineLayout,
                            1, 1, &m_grassSets[frameIndex], 0, nullptr);

    // The ground: a square of TERRAIN_CELLS quads centred on the patch.
    const float     groundSide = TERRAIN_CELL * static_cast<float>(TERRAIN_CELLS);
    const GrassPush push{ .terrainGrid = { -0.5f * groundSide, -0.5f * groundSide,
                                           TERRAIN_CELL, static_cast<float>(TERRAIN_CELLS) } };
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), &push);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_terrainPipeline);
    vkCmdDraw(commandBuffer, 6 * TERRAIN_CELLS * TERRAIN_CELLS, 1, 0, 0);

    // The blades: 15 vertices each, one instance per blade.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_grassPipeline);
    vkCmdDraw(commandBuffer, 15, m_bladeCount, 0, 0);

    m_sky.Draw(commandBuffer, view, projection);   // Chapter 23: after the ground, the stones, and the blades
    endScenePass(commandBuffer);
    handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

</details>

<details>
<summary>Where everything stands in <code>GrassDemo.cpp</code></summary>

```text
GrassDemo.cpp
  includes                                            section 1
  static sunTravelDirection(elevation, azimuth)       section 2
  namespace pf::demos::grass {
      static drawGrassPanel(settings, bladeCount)     sections 2 to 4
      GrassDemo::GrassDemo                            sections 1 and 9
      GrassDemo::Setup                                section 1, a line in 2 and 8
      GrassDemo::CreatePipelines                      sections 1 to 4
      GrassDemo::CreateBlades                         sections 2 and 9
      GrassDemo::CreateDescriptors                    sections 2 and 9
      GrassDemo::CreateStones                         section 8
      GrassDemo::Resize                               section 1
      GrassDemo::Update                               section 1, a line in 2 and 8
      GrassDemo::WriteFrameBuffers                    section 2, a line in 8
      GrassDemo::Record                               section 1, grown in 2, 3, 4 and 8
      GrassDemo::Teardown                             section 1, grown in 2 and 3, whole in 8, a line in 9
  }
```

</details>
