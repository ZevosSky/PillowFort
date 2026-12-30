# 21 — GPU Particles

**Goal:** a fountain of thousands of particles. They are born, fly, bounce off the floor and
die, and the graphics card does all of it alone. It even finds out by itself how many there
are, how much work that is, and how much there is to draw. The CPU hears of it afterwards.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, before section 1 | A demo with a camera and a floor | A floor |
| 2, in section 2 | Four buffers, and a pass that gets them ready | The first number |
| 3, end of section 2 | Births | A count that is right, for 16 seconds |
| 4, in section 3 | The remedy | A count that stops where it should |
| 5, in section 3 | Where a particle begins, and something to see it by | One dot |
| 6, in section 3 | How it moves | They fly |
| 7, end of section 3 | How it ends | A fountain that goes on |
| [8, end of section 4](#particles-pool-stopping-point) | Commands that the graphics card writes for itself | The same numbers, for less work |
| [9, in section 5](#particles-fountain-checkpoint) | A soft disc that faces you, and two ways to blend | The fountain |
| 10, end of section 5 | A pass of its own, behind the scene's | The same picture |
| 11, in section 7 | The panel | Every setting, while it runs |
| 12, end of section 8 | The graphics card's own clock | What each pass takes |
| 13, end of section 9, if you like | A look at what stands behind | Dots that melt into the floor |

**ROADMAP:** step 21+. It is a demo, in `Source/PillowFort/Demos/Particles/`
(`pf::demos::particles`), with shaders in `Shaders/Particles/`.

**Module:** three small things join the engine, and later chapters use them: random numbers
in `Shaders/Include/Random.glsl` (section 3), the structs of Vulkan's indirect commands for
shaders in `SharedShaderTypes.h` (section 4), and `BlendMode::PremultipliedAlpha` in
`GraphicsPipeline` (section 5).

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter) lists what is taught here: directions spread evenly over a
cone, motion in small steps, and a share that is lost in every second (section 3); a square
that always faces you, and color times opacity (section 5); how many are alive at once
(section 7); from a depth back to a distance (section 9).

**Prerequisites:** Chapter 20, built and running, above all its sections [5](20-Compute-Fundamentals.md#5-barriers-between-dispatches) (barriers
between dispatches), [8](20-Compute-Fundamentals.md#8-counting-storage-buffers-atomics-and-subgroups) (storage buffers and atomics) and [9](20-Compute-Fundamentals.md#9-reading-results-back-without-stalling) (numbers that come
back). From earlier chapters:

- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer): the three questions behind a barrier.
- [Chapter 6, section 8](06-Shaders-And-Pipelines.md#8-when-the-second-pipeline-arrives): `GraphicsPipelineDesc` and `BlendMode`.
- [Chapter 8, section 4](08-Resources-And-Descriptors.md#linear-and-srgb): the colors that a panel shows are sRGB.
- Chapter 10: the projection ([section 2](10-Cameras-And-Depth.md#2-the-projection-built-by-hand), for section 9 only), turning a camera
  ([section 6](10-Cameras-And-Depth.md#6-turning-a-camera-yaw-pitch-and-the-orbit-controller)), `FrameBindings` ([section 7](10-Cameras-And-Depth.md#7-the-per-frame-buffer)), the depth image ([section 9](10-Cameras-And-Depth.md#9-the-depth-buffer)).
- [Chapter 16, section 6](16-Lights.md#6-exposure-and-the-tone-curve): the tone curve.
- [Chapter 18, section 5](18-Anti-Aliasing.md#5-resolving-under-dynamic-rendering): what is left of the scene's images after the resolve.
- Chapter 19: `memoryBarrier` ([section 4](19-Instancing-And-Indirect.md#4-one-vertex-buffer-for-every-mesh)), and indirect draws ([section 6](19-Instancing-And-Indirect.md#6-indirect-draws) and [section 7](19-Instancing-And-Indirect.md#7-when-the-gpu-writes-the-commands)).

New files come in nearly every section. Run `GenerateProjects.bat` each time you have added one.

---

## The problem with particles

A particle system is many small things. Each is born somewhere, flies, fades and dies. A
program can keep them in an array, move them in a loop on the CPU, and hand them to the
graphics card in every frame. For 100,000 particles of 32 bytes that is 3.2 MB each time.

Here they never leave the graphics card. Moving many things at the same moment is what it
does best (Chapter 20). What is hard is the bookkeeping. Thousands of invocations run at
once. Some find out that their particle has died. Others need room for a new one. And nobody
is in charge. Keep two questions in mind through the whole chapter:

- **Where is room** for a new particle?
- **How many are there** at this moment, and who has to know?

---

## First, a floor and a camera

Nothing in this part is new. `CubesDemo` has the camera, and `LifeDemo` grew from section to
section, as this one will. So do it alone, and compare when it runs. Everything that comes
later stands on this floor.

What both languages share goes into `Shaders/Particles/ParticleTypes.h`. It begins small:

```c
/* Shaders/Particles/ParticleTypes.h - Chapter 21's C++/GLSL twins. GLSL includes
   it as "ParticleTypes.h", C++ as "Particles/ParticleTypes.h". */
#ifndef PF_PARTICLE_TYPES_H
#define PF_PARTICLE_TYPES_H

#include "SharedShaderTypes.h"   /* vec4, uint, and the indirect command structs */

#ifdef __cplusplus
    namespace pf::demos::particles {
    using shared::vec4;
    using shared::uint;
#endif

/* Push constants for the ground the particles bounce on. */
struct GroundParameters
{
    float height;               /* 0: metres, the same as ParticleSimulation::groundHeight */
    float halfSize;             /* 4: metres from the centre to each edge */
    float padding0;
    float padding1;
};

#ifdef __cplusplus
    static_assert(sizeof(GroundParameters) == 16, "GroundParameters layout drifted.");
    }
#endif

#endif
```

The floor needs no vertex buffer. The vertex shader makes its six corners out of
`gl_VertexIndex`, and the fragment shader draws a line for every metre:

```glsl
// Shaders/Particles/Ground.vert.glsl - the plane the particles bounce on: one quad
// from gl_VertexIndex.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "FrameBlock.glsl"      // set 0: frame.viewProjection
#include "ParticleTypes.h"

layout(push_constant) uniform PushConstants
{
    GroundParameters ground;
};

layout(location = 0) out vec2 groundPosition;   // world x and z, metres

const vec2 corners[6] = vec2[](vec2(-1.0, -1.0), vec2( 1.0, -1.0), vec2( 1.0,  1.0),
                               vec2(-1.0, -1.0), vec2( 1.0,  1.0), vec2(-1.0,  1.0));

void main()
{
    groundPosition = corners[gl_VertexIndex] * ground.halfSize;
    gl_Position    = frame.viewProjection * vec4(groundPosition.x, ground.height, groundPosition.y, 1.0);
}
```

```glsl
// Shaders/Particles/Ground.frag.glsl - a dark floor with a line every metre.
#version 450

layout(location = 0) in  vec2 groundPosition;
layout(location = 0) out vec4 outColor;

void main()
{
    // Distance to the nearest grid line, in pixels: fwidth turns metres into
    // screen pixels, so the lines stay one pixel wide at any distance.
    vec2  toLine = abs(fract(groundPosition - 0.5) - 0.5) / fwidth(groundPosition);
    float line   = 1.0 - clamp(min(toLine.x, toLine.y), 0.0, 1.0);
    outColor = vec4(mix(vec3(0.03), vec3(0.15), line), 1.0);   // linear
}
```

And this is the class for now:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 21: GPU particles - emitted, simulated, and counted in compute, drawn indirectly
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Particles/ParticlesDemo.h
#pragma once

#include "PillowFort/Demos/Demo.h"
#include "PillowFort/Scene/Camera.h"
#include "PillowFort/Scene/CameraControls.h"
#include "PillowFort/Scene/Transform.h"
#include "PillowFort/VulkanGraphics/FrameBindings.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"
#include "Particles/ParticleTypes.h"

#include <array>
#include <cstdint>

namespace pf::demos::particles {

class ParticlesDemo : public Demo
{
public:
    ParticlesDemo();   // CPU only: puts the camera somewhere useful

    const char*          Name() const override { return "Particles"; }
    InitializationResult Setup(const DemoContext& context) override;
    InitializationResult Resize(const vulkan_graphics::SceneTargets& targets) override; // nothing to do
    void                 Update(const FrameInput& input) override;
    InitializationResult Record(const RecordContext& frame) override;
    void                 Teardown() override;
    bool                 WantsCursorCaptured() const override { return m_controls.WantsCursorCaptured(); }
    void                 Deactivate() override { m_controls.ReleaseAll(); }

private:
    InitializationResult CreateDrawPipelines();

    vulkan_graphics::VulkanContext m_vulkan;            // Chapter 09's DemoContext, copied
    VkPipelineCache                m_pipelineCache = VK_NULL_HANDLE;
    vulkan_graphics::SceneFormats  m_formats;
    vulkan_graphics::FrameBindings m_frameBindings;     // Chapter 10: set 0, the camera

    VkPipelineLayout          m_groundLayout   = VK_NULL_HANDLE;
    VkPipeline                m_groundPipeline = VK_NULL_HANDLE;

    // CPU state: survives Teardown, so switching back finds everything as it was.
    scene::Camera         m_camera;
    scene::Transform      m_cameraTransform;
    scene::CameraControls m_controls;
    float                 m_time            = 0.0f;
    float                 m_deltaTime       = 0.0f;
};

} // namespace pf::demos::particles
```

**Write `ParticlesDemo.cpp`:**

- The constructor sets the camera up as Chapter 10's cubes do: it orbits the point (0, 1.5,
  0) at a distance of 14 m, turned by 20° and looking down by 15°.
- `Setup` keeps what it is handed, initializes `m_frameBindings`, and calls `CreateDrawPipelines`.
- `CreateDrawPipelines` makes the floor's layout, with set 0 and `GroundParameters` as push
  constants for the vertex stage, and its pipeline, with depth test and depth write. The
  floor is drawn inside the scene pass. So the pipeline has to know the scene's formats
  *and* its number of samples.
- `Update` is `CubesDemo`'s without the cubes' panel.
- `Record` writes the camera, opens the scene pass over a nearly black background, (0.01,
  0.012, 0.02), draws the six corners with `height` 0 and `halfSize` 20, closes the pass,
  and hands the image back.
- `Resize` has nothing to do. `Teardown` goes through a list of pipelines, so that each new
  one is only one more name in it.

In `Source/SandboxGame/Main.cpp` the demo comes behind Life, with its include.

<details>
<summary>One way to write it</summary>

The includes are the ones of the finished file. Some of them wait for later sections. The
comments are the finished ones, too: they count steps that are not there yet, and now and
then they speak of something that comes later.

```cpp
#include "PillowFort/Demos/Particles/ParticlesDemo.h"

#include "PillowFort/DebugPanels/DemoPanel.h"
#include "PillowFort/ErrorReporting/Log.h"
#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace pf::demos::particles {

using namespace vulkan_graphics;
```

```cpp
ParticlesDemo::ParticlesDemo()
{
    // Orbiting the fountain from a little above, far enough to see it land.
    m_controls.active         = scene::ControllerKind::Orbit;
    m_controls.orbit.target   = glm::vec3(0.0f, 1.5f, 0.0f);
    m_controls.orbit.distance = 14.0f;
    m_cameraTransform.rotation    = scene::rotationFromYawPitch({ .yaw   = glm::radians(20.0f),
                                                                  .pitch = glm::radians(-15.0f) });
    m_cameraTransform.translation = m_controls.orbit.target
                                  - m_cameraTransform.Forward() * m_controls.orbit.distance;
}
```

```cpp
InitializationResult ParticlesDemo::Setup(const DemoContext& context)
{
    m_vulkan        = context.vulkan;
    m_pipelineCache = context.pipelineCache;
    m_formats       = context.formats;

    if (auto result = m_frameBindings.Initialize(m_vulkan); !result)
    {
        return result;
    }
    if (auto result = CreateDrawPipelines(); !result)    { return result; }
    return InitializationResult::success();
}
```

```cpp
InitializationResult ParticlesDemo::CreateDrawPipelines()
{
    // The ground: set 0 for the camera, and its height and size as push constants.
    // It draws inside the scene pass, so it takes the scene's formats and sample count.
    const VkDescriptorSetLayout frameSetLayout = m_frameBindings.FrameSetLayout();
    const VkPushConstantRange groundRange{
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
        .offset     = 0,
        .size       = sizeof(GroundParameters),
    };
    const VkPipelineLayoutCreateInfo groundLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &frameSetLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &groundRange,
    };
    VkPipelineLayout createdGroundLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_vulkan.device, &groundLayoutInfo, nullptr, &createdGroundLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the ground.");
    }
    m_groundLayout = createdGroundLayout;
    const GraphicsPipelineDesc ground{
        .vertexShader   = "Particles/Ground.vert.spv",
        .fragmentShader = "Particles/Ground.frag.spv",
        .colorFormats   = { &m_formats.color, 1 },
        .depthFormat    = m_formats.depth,
        .depthTest      = true,
        .depthWrite     = true,
        .depthCompare   = VK_COMPARE_OP_LESS,
        .layout         = m_groundLayout,
        .samples        = m_formats.samples,
    };
    m_groundPipeline = createGraphicsPipeline(m_vulkan.device, m_pipelineCache, ground);
    if (m_groundPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the ground pipeline failed.");
    }
    return InitializationResult::success();
}
```

```cpp
InitializationResult ParticlesDemo::Resize(const SceneTargets& /*targets*/)
{
    return InitializationResult::success();
}
```

```cpp
void ParticlesDemo::Update(const FrameInput& input)
{
    for (const window::Event& event : input.events)
    {
        m_controls.HandleEvent(event);
    }
    m_controls.Update(input.deltaSeconds, m_cameraTransform);
    scene::drawCameraPanel(m_camera, m_controls, m_cameraTransform);

    m_time      = input.elapsedSeconds;
    m_deltaTime = input.deltaSeconds;
}
```

```cpp
InitializationResult ParticlesDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    const uint32_t        frameIndex    = frame.frameIndex;

    // 2. The camera, into this slot's frame buffer (Chapter 10 section 7).
    const VkExtent2D extent = frame.targets.extent;
    const float      aspect = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    const shared::FrameData frameData = makeFrameData(
        scene::viewMatrix(m_cameraTransform.Matrix()), m_camera.Projection(aspect),
        m_cameraTransform.translation, m_time, m_deltaTime);
    if (auto result = m_frameBindings.WriteFrameData(frameIndex, frameData); !result) { return result; }

    // 4. The opaque scene: the ground, in the standard scene pass.
    const VkClearColorValue clearColor{ { 0.01f, 0.012f, 0.02f, 1.0f } };
    beginScenePass(commandBuffer, frame.targets, &clearColor);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_groundPipeline);
    m_frameBindings.BindFrameSet(commandBuffer, m_groundLayout, frameIndex);
    const GroundParameters ground{ .height = 0.0f, .halfSize = 20.0f };
    vkCmdPushConstants(commandBuffer, m_groundLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(ground), &ground);
    vkCmdDraw(commandBuffer, 6, 1, 0, 0);
    endScenePass(commandBuffer);

    handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

```cpp
void ParticlesDemo::Teardown()
{
    // Chapter 09 waited for the device. Null handles are no-ops, so a partial
    // Setup is safe; the CPU state - settings and camera - is kept.
    VkPipeline* pipelines[] = { &m_groundPipeline };
    for (VkPipeline* pipeline : pipelines)
    {
        vkDestroyPipeline(m_vulkan.device, *pipeline, nullptr);
        *pipeline = VK_NULL_HANDLE;
    }
    vkDestroyPipelineLayout(m_vulkan.device, m_groundLayout, nullptr);
    m_frameBindings.Shutdown();

    m_groundLayout = VK_NULL_HANDLE;
}

} // namespace pf::demos::particles
```

In `Main.cpp`:

```cpp
    demoList.push_back(std::make_unique<demos::particles::ParticlesDemo>());
```

</details>

### Checkpoint 1: a floor

Run `GenerateProjects.bat`, build, and start with `--demo Particles`. There is a dark floor
with a grid of lines, a metre apart, and behind it nothing. Drag with the left mouse button,
and you go round its middle. Choose another demo and come back, change the number of
samples, close the program. Validation is silent.

If the floor is missing, look at the constructor first: the camera has to stand above the
floor and look down at it.

---

<a id="particles-pool"></a>

# Part 1 — The pool and its passes (sections 1–4)

This part is about numbers. A small panel says how many particles there are. It will be
wrong twice, and each time it shows you what is missing.

## 1. The pool

A shader cannot ask for memory. So there is room for all particles from the beginning, in
one large buffer, and each new particle gets a place in it. A supply of equal places is
called a **pool**, and a place in it a **slot**.

What does a particle have to know? Where it is, how fast it flies, how old it is, and how
old it will get:

```c
/* One particle (std430, 32 bytes). Two vec4s, with the scalars packed in w. */
struct Particle
{
    vec4 positionAndAge;        /*  0: xyz metres, w seconds since it was emitted */
    vec4 velocityAndLifetime;   /* 16: xyz metres per second, w seconds it lives */
};
```

Two `vec4`s, with a single number in each fourth place. So C++ and GLSL agree about the
struct, and in an array no byte is wasted (Chapter 20, section 8).

**Work it out:** a particle also has a color and a size, and both change while it lives. Why
are they not in the struct?

<details>
<summary>Check your answer</summary>

They follow from its age. A particle that is through a third of its life has gone a third of
the way from its first color to its last. What can be worked out from the rest need not be
stored, nor read and written for every particle in every frame.

</details>

### Four buffers, once each

`PARTICLE_CAPACITY` is 2²⁰, a good million slots. A setting says how many of them are in
use, 65,536 at first. The pool takes four buffers:

| Binding | Member | What is in it | Who uses it |
| --- | --- | --- | --- |
| 0 | `m_particles` | a `Particle` for each slot | the compute passes, later the vertex shader |
| 1 | `m_deadList` | one number for each slot: who is free | the compute passes |
| 2 | `m_aliveLists` | two numbers for each slot: who is alive | the compute passes, later the vertex shader |
| 3 | `m_counters` | how long these lists are | the compute passes, and a copy for your panel |

Section 2 explains the lists, and section 4 adds a fifth buffer. The counters are four numbers:

```c
/* The bookkeeping (std430). Changed by atomics, read back for the panel. */
struct ParticleCounters
{
    uint aliveCount[2];         /*  0: particles in alive list 0 and alive list 1 */
    uint deadCount;             /*  8: free slots on the dead list */
    uint emitCount;             /* 12: this frame's births */
};
```

**Work it out:**

1. How much memory is all of this?
2. Chapter 10 keeps its camera in *two* buffers, one for each frame in flight, because the
   CPU writes the one while the graphics card may still read the other. Suppose that there
   were two copies of the particles as well, and each frame took its own. What would you
   see?

<details>
<summary>Check your answers</summary>

1. 2²⁰ is 1,048,576. So it is 33.5 + 4.2 + 8.4 MB, 46 MB in all. The counters are 16 bytes.
2. Two fountains that take turns. A frame moves the particles on *from where the last frame
   left them*. Frame 3 would go on from the copy of frame 1, and frame 4 from the copy of
   frame 2, and neither would know anything of the other.

</details>

> **Jump:** until now, whatever changes in every frame was there once for each frame in
> flight. These buffers are there **once**. What the *CPU* writes in every frame needs a
> copy for each frame in flight. What the *graphics card* writes and carries on from frame
> to frame needs one copy, and a barrier at the beginning of each frame, because the last
> frame may still be reading it. Ask this about every buffer that you make from here on. Of
> the buffers that you make here only the readback buffers are there twice, because the CPU
> reads them.

### One set, bound twice

All four buffers go into one descriptor set. Its layout says for each binding which stages
may use it. The compute pipelines bind it as set 0. The pipeline that draws binds *the same*
set as set 1, behind the camera's. A set does not care at which number it is bound, as long
as the pipeline's layout expects a set of that kind there.

The class gets:

```cpp
// Above the class. For now: two numbers. Section 3 needs the rest.
struct ParticleSettings
{
    float emitRate     = 4000.0f;   // particles per second
    int   maxParticles = 65536;     // how much of the pool is in use
};

// private: functions
InitializationResult CreateBuffers();
InitializationResult CreateDescriptors();
InitializationResult CreateComputePipelines();
void RecordCompute(VkCommandBuffer commandBuffer, uint32_t frameIndex);
void ReadResults(uint32_t frameIndex);

// The pool's size. A setting says how much of it is in use, so changing
// that needs no new buffers - only a reset (section 2).
static constexpr uint32_t PARTICLE_CAPACITY = 1u << 20;

// private: one of each, shared by both frames in flight.
vulkan_graphics::AllocatedBuffer m_particles;       // Particle[PARTICLE_CAPACITY]
vulkan_graphics::AllocatedBuffer m_deadList;        // uint[PARTICLE_CAPACITY]
vulkan_graphics::AllocatedBuffer m_aliveLists;      // uint[2 * PARTICLE_CAPACITY]
vulkan_graphics::AllocatedBuffer m_counters;        // ParticleCounters
std::array<vulkan_graphics::AllocatedBuffer, vulkan_graphics::FRAMES_IN_FLIGHT> m_readback;
std::array<bool, vulkan_graphics::FRAMES_IN_FLIGHT>                              m_readbackPending{};

VkDescriptorSetLayout m_setLayout      = VK_NULL_HANDLE;   // set 0 for compute, set 1 for drawing
VkDescriptorPool      m_descriptorPool = VK_NULL_HANDLE;
VkDescriptorSet       m_set            = VK_NULL_HANDLE;

VkPipelineLayout m_computeLayout    = VK_NULL_HANDLE;
VkPipeline       m_resetPipeline    = VK_NULL_HANDLE;

// private: CPU state, beside the camera
ParticleSettings      m_settings;
bool                  m_resetRequested  = true;
ParticleCounters      m_latest{};                 // read back, FRAMES_IN_FLIGHT frames old
uint32_t              m_latestList      = 0;      // which of its alive counts was drawn
```

**Write `CreateBuffers` and `CreateDescriptors`:**

- The four buffers lie in the graphics card's own memory. Which usage does each of them
  need? The last column of the table says it.
- Behind them come the readback buffers, one for each frame in flight, as large as
  `ParticleCounters`.
- `createDescriptorSets` makes layout, pool and set (Chapter 20, section 4). For a single
  set its last argument is `{ &m_set, 1 }`. After it, binding *i* is buffer *i*, all of it
  (`VK_WHOLE_SIZE`). One loop writes them all.
- **Vulkan promises only four storage buffers for one shader stage.** With section 4's
  buffer it will be five. So `CreateDescriptors` begins with a look at
  `maxPerStageDescriptorStorageBuffers` in the device's limits, and fails with a message if
  it is less than five.

<details>
<summary><code>CreateBuffers</code></summary>

```cpp
InitializationResult ParticlesDemo::CreateBuffers()
{
    // Device-local, one of each: only the GPU touches them, and particles live
    // from frame to frame, so one copy carries the state forward.
    const struct
    {
        AllocatedBuffer*   buffer;
        VkDeviceSize       size;
        VkBufferUsageFlags usage;
    } buffers[] = {
        { &m_particles,  sizeof(Particle) * PARTICLE_CAPACITY, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT },
        { &m_deadList,   sizeof(uint32_t) * PARTICLE_CAPACITY, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT },
        { &m_aliveLists, sizeof(uint32_t) * PARTICLE_CAPACITY * 2, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT },
        { &m_counters,   sizeof(ParticleCounters),
          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT },    // copied out for the panel
    };
    for (const auto& entry : buffers)
    {
        *entry.buffer = createBuffer(m_vulkan, entry.size, entry.usage, false);
        if (entry.buffer->buffer == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating a particle buffer failed.");
        }
    }

    // Chapter 20 section 9's readback, one per frame in flight.
    for (AllocatedBuffer& readback : m_readback)
    {
        readback = createReadbackBuffer(m_vulkan, sizeof(ParticleCounters));
        if (readback.buffer == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating a particle readback buffer failed.");
        }
    }
    return InitializationResult::success();
}
```

</details>

<details>
<summary><code>CreateDescriptors</code></summary>

```cpp
InitializationResult ParticlesDemo::CreateDescriptors()
{
    // With section 4's buffer the compute passes see five, and Vulkan 1.3 promises only four
    // storage buffers per shader stage. Check this demo's additional requirement.
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(m_vulkan.physicalDevice, &properties);
    if (properties.limits.maxPerStageDescriptorStorageBuffers < 5)
    {
        return InitializationResult::failure("The particles need five storage buffers per shader stage.");
    }

    // One set, bound twice: at set 0 for the compute passes, and at set 1 for the
    // vertex shader, which reads the particles and the alive lists.
    const VkShaderStageFlags computeAndVertex = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT;
    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,   // particles
          .descriptorCount = 1, .stageFlags = computeAndVertex },
        { .binding = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,   // dead list
          .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
        { .binding = 2, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,   // alive lists
          .descriptorCount = 1, .stageFlags = computeAndVertex },
        { .binding = 3, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,   // counters
          .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
    };
    // Chapter 20 section 4's helper: the layout, a pool for one set of it, and the set.
    if (!createDescriptorSets(m_vulkan, bindings, m_setLayout, m_descriptorPool, { &m_set, 1 }))
    {
        return InitializationResult::failure("Creating the particles' descriptor set failed.");
    }

    // Binding i is buffers[i], whole. Written once: the buffers never change.
    const AllocatedBuffer* buffers[] = { &m_particles, &m_deadList, &m_aliveLists, &m_counters };
    std::array<VkDescriptorBufferInfo, std::size(buffers)> infos{};
    std::array<VkWriteDescriptorSet, std::size(buffers)>   writes{};
    for (uint32_t i = 0; i < std::size(buffers); ++i)
    {
        infos[i] = VkDescriptorBufferInfo{ .buffer = buffers[i]->buffer, .offset = 0, .range = VK_WHOLE_SIZE };
        writes[i] = VkWriteDescriptorSet{
            .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet          = m_set,
            .dstBinding      = i,
            .descriptorCount = 1,
            .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .pBufferInfo     = &infos[i],
        };
    }
    vkUpdateDescriptorSets(m_vulkan.device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
    return InitializationResult::success();
}
```

</details>

**Build once.** This section's two structs, `Particle` and `ParticleCounters`, go into
`ParticleTypes.h`, in front of `GroundParameters`. `Setup` calls `CreateBuffers` and
`CreateDescriptors`, in this order, before `CreateDrawPipelines`. `Teardown` destroys the
descriptor pool, the set's layout and all six buffers. You see the floor and nothing new.
Choose another demo and come back, and close the program. Validation is silent. (The other
new functions are only declared so far. That is all right as long as nobody calls them.)

---

## 2. Lists, counters, and the GPU deciding the count

> **Jump:** until now the CPU always knew how much it was asking for: so many vertices, so
> many instances, a grid of that size. From here on it does not. Particles are born and die
> on the graphics card, and how many live at this moment is written in a buffer over there.
> The CPU gets to see the number two frames later. So every number on your panel is a report
> about the past. Section 4 shows what happens when you work with it all the same.

### The dead list: a stack of free slots

A new particle needs a free slot. To search for one would take long, and two invocations
might find the same. So the numbers of all free slots stand in a list. Whoever needs a slot
takes the last number off the list. Whoever is done puts the number of the slot back at the
end. That is a **stack**, and `deadCount` says how high it is.

**Work it out:** take a pool of four slots. At first all are free: the list holds 0, 1, 2,
3, and the count is 4. Two particles are born. Then the one in slot 3 dies. What do list and
count look like after each step? And which slot does the next particle get?

<details>
<summary>Check your answer</summary>

```text
 at first             0 1 2 3    count 4
 two are born         0 1        count 2    they have slots 3 and 2
 slot 3 comes back    0 1 3      count 3
```

The next one gets slot 3 again. (Nobody wipes out what stands behind the count. The numbers
are still there, but they no longer mean anything.)

</details>

> **Memory:** this is a *pool*: pieces of one size, and a list of the free ones. Any
> piece can end at any time, and its place fits whoever comes next. An arena cannot
> do that. On the CPU a pool looks the same, without the atomics.

Thousands do this at the same moment. That is what Chapter 20's atomics are for.
`atomicAdd(counters.deadCount, uint(-1))` takes one off the count and returns how many there
were *before*. So each invocation gets a different number, and with it a different slot. (An
unsigned number knows no minus. To add the largest one there is does the same.)

### All slots free

First of all somebody has to fill the list and set the counters.

**Work it out:** Life cleared its counters with `vkCmdFillBuffer`. Would that do here?

<details>
<summary>Check your answer</summary>

Not for the list. A fill writes one number everywhere, and the list needs 0, 1, 2, 3 and so
on. A shader can write anything.

</details>

All compute shaders of this demo see the buffers through one include, so that the bindings
stand in one place:

```glsl
// Shaders/Particles/ParticleBuffers.glsl - the particle set, as every compute pass
// sees it. An include, not a stage: Chapter 06's glob skips it.
#include "ParticleTypes.h"

layout(set = 0, binding = 0, std430) buffer ParticleBuffer   { Particle particles[]; };
layout(set = 0, binding = 1, std430) buffer DeadListBuffer   { uint deadList[]; };
layout(set = 0, binding = 2, std430) buffer AliveListBuffer  { uint aliveLists[]; };   // two lists, maxParticles apart
layout(set = 0, binding = 3, std430) buffer CounterBuffer    { ParticleCounters counters; };

layout(push_constant) uniform PushConstants
{
    ParticleSimulation simulation;
};
```

`ParticleTypes.h` has to know what is named there. The size of a workgroup comes in front of
the namespace, for both languages at once:

```c
/* The 64-wide passes' local_size_x, and the C++ side's groupCount divisor: one
   number for both languages. */
#define PARTICLE_GROUP_SIZE 64
```

and between section 1's two structs and `GroundParameters` comes this one:

```c
/* For now: what every compute pass is told. Later in this section it grows. */
struct ParticleSimulation
{
    uint maxParticles;          /* the slots in use; also each alive list's length */
};
```

Section 1's two structs get their asserts beside the floor's:

```c
    static_assert(sizeof(Particle) == 32, "Particle layout drifted.");
    static_assert(sizeof(ParticleCounters) == 16, "ParticleCounters layout drifted.");
```

<a id="ch21-free-slots"></a>

### Attempt CH21-free-slots: a pass that makes everything ready

Write `Shaders/Particles/ParticleReset.comp.glsl`. It includes `ParticleBuffers.glsl`, its
`local_size_x` is `PARTICLE_GROUP_SIZE`, and it runs with one invocation for each slot in
use.

- `simulation.maxParticles` says how many these are. The number of invocations is rounded up
  to whole workgroups, so some have no slot.
- Afterwards the dead list holds each of the numbers once, the counters agree with it, and
  nobody is alive.

**Acceptance:** Checkpoint 2.

**Transfer:** somebody turns `maxParticles` down from 65,536 to 1,024 while the fountain
runs, and this pass does not run again. What is wrong then? Look at how the two alive lists
lie in their buffer.

<details>
<summary>Hint 1: who sets the counters</summary>

They are the same four numbers for everybody. One invocation is enough. Take one that is
always there.

</details>

<details>
<summary>Hint 2: in which order</summary>

The order of the numbers in the list does not matter. Each has to be there once.

</details>

<details>
<summary>Hint 3: those without a slot</summary>

They would write past the end of the list that is in use. So ask before you write.

</details>

<details>
<summary>Worked solution: <code>ParticleReset.comp.glsl</code></summary>

```glsl
// Shaders/Particles/ParticleReset.comp.glsl - every slot free, nothing alive.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "ParticleBuffers.glsl"

layout(local_size_x = PARTICLE_GROUP_SIZE) in;

void main()
{
    uint id = gl_GlobalInvocationID.x;
    if (id == 0u)
    {
        counters.aliveCount[0] = 0u;
        counters.aliveCount[1] = 0u;
        counters.deadCount     = simulation.maxParticles;
        counters.emitCount     = 0u;
    }
    if (id >= simulation.maxParticles) { return; }

    // The dead list is a stack of free slot numbers. Its order does not matter.
    deadList[id] = id;
}
```

**The transfer.** Slots above 1,023 are still on the lists, and the passes go on using them.
And the second alive list begins `maxParticles` entries into the buffer. From one frame to
the next it begins somewhere else, and nobody finds what was in the old one. So whenever
this number changes, everything has to begin anew.

</details>

### The first number

**A new pass always takes the same three lines in C++:** a member for its pipeline, a row in
the table of `CreateComputePipelines`, and a name in the list of `Teardown`.

**Write these functions.** You know all of them from Life:

- `CreateComputePipelines`: one layout for all passes, with the set and `ParticleSimulation`
  as push constants. Then a table with a row for each pass, and a loop over it.
- `RecordCompute`: push constants and set, once for all. If a reset has been asked for, the
  pass, and `computeToComputeBarrier` behind it for whoever comes next. Then copy the
  counters into this frame's readback buffer, with a barrier before it and one after it.
- `ReadResults`: if something is on its way in this frame's buffer, take it over into `m_latest`.

`Setup` calls the three `Create` functions, and at its end asks for a reset, because in new
buffers there may be anything. `Record` begins with `ReadResults`, and calls `RecordCompute`
after the camera. `Teardown` takes everything back. The panel is this. It stands in the
namespace, above the other functions, and `Update` calls it behind the camera's:

```cpp
// For now: three numbers. Section 7 replaces this function.
static void drawParticlePanel(ParticleSettings& settings, const ParticleCounters& counters, uint32_t drawnList)
{
    if (debug_panels::beginDemoPanel("Particles", debug_panels::DemoPanelSlot::BelowCamera))
    {
        const uint32_t alive = counters.aliveCount[drawnList];
        ImGui::Text("Alive     %u", alive);
        ImGui::Text("Free      %u", counters.deadCount);
        ImGui::Text("Together  %u  of %d", alive + counters.deadCount, settings.maxParticles);
    }
    ImGui::End();
}
```

<details>
<summary>The functions, and what changes in the others</summary>

```cpp
InitializationResult ParticlesDemo::CreateComputePipelines()
{
    // Chapter 20's shape: one layout for every compute pass, one push-constant block.
    const VkPushConstantRange pushRange{
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        .offset     = 0,
        .size       = sizeof(ParticleSimulation),
    };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &m_setLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    VkPipelineLayout createdComputeLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_vulkan.device, &layoutInfo, nullptr, &createdComputeLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the particle passes.");
    }
    m_computeLayout = createdComputeLayout;

    const struct { VkPipeline* pipeline; const char* shader; } passes[] = {
        { &m_resetPipeline,    "Particles/ParticleReset.comp.spv" },
    };
    for (const auto& pass : passes)
    {
        *pass.pipeline = createComputePipeline(m_vulkan.device, m_pipelineCache, pass.shader, m_computeLayout);
        if (*pass.pipeline == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating a particle compute pipeline failed.");
        }
    }
    return InitializationResult::success();
}
```

```cpp
void ParticlesDemo::RecordCompute(VkCommandBuffer commandBuffer, uint32_t frameIndex)
{
    const ParticleSimulation simulation{
        .maxParticles = static_cast<uint32_t>(m_settings.maxParticles),
    };
    vkCmdPushConstants(commandBuffer, m_computeLayout, VK_SHADER_STAGE_COMPUTE_BIT,
                       0, sizeof(simulation), &simulation);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_computeLayout,
                            0, 1, &m_set, 0, nullptr);

    // 2. Reset, when asked: every slot free, both alive lists empty.
    if (m_resetRequested)
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_resetPipeline);
        vkCmdDispatch(commandBuffer, groupCount(simulation.maxParticles, PARTICLE_GROUP_SIZE), 1, 1);
        computeToComputeBarrier(commandBuffer);
        m_resetRequested = false;
    }

    // What the passes have written, for those who read it. Every new reader joins here.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);

    // 7. Chapter 20 section 9: the counters, out to this slot's readback buffer.
    const VkBufferCopy region{ .size = sizeof(ParticleCounters) };
    vkCmdCopyBuffer(commandBuffer, m_counters.buffer, m_readback[frameIndex].buffer, 1, &region);
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    m_readbackPending[frameIndex] = true;
}
```

```cpp
void ParticlesDemo::ReadResults(uint32_t frameIndex)
{
    // Chapter 20 section 9: this slot's fence has been waited on, so what it
    // copied and timed the last time it ran is complete. Neither call waits.
    if (m_readbackPending[frameIndex])
    {
        ParticleCounters latest{};
        if (auto result = readBuffer(m_vulkan, m_readback[frameIndex], &latest, sizeof(latest)); !result)
        {
            Log::error(result.message());
            return;
        }
        m_latest = latest;
        m_readbackPending[frameIndex] = false;
    }
}
```

The end of `Setup`, in place of the line with `CreateBuffers` and all that follows it:

```cpp
    if (auto result = CreateBuffers(); !result)          { return result; }
    if (auto result = CreateDescriptors(); !result)      { return result; }
    if (auto result = CreateComputePipelines(); !result) { return result; }
    if (auto result = CreateDrawPipelines(); !result)    { return result; }

    // The buffers hold garbage: the first Record resets the pool before anything
    // reads it. Nothing has been read back yet.
    m_resetRequested = true;
    m_readbackPending.fill(false);
    return InitializationResult::success();
}
```

In `Record`, before the camera:

```cpp
    // 1. What this slot copied and timed last time.
    ReadResults(frameIndex);
```

and after it:

```cpp
    // 3. Sections 3 and 4: emit, simulate, and the draw's arguments, all on the GPU.
    RecordCompute(commandBuffer, frameIndex);
```

In `Update`:

```cpp
    drawParticlePanel(m_settings, m_latest, m_latestList);
```

`Teardown`, whole. After this it only gets more names:

```cpp
void ParticlesDemo::Teardown()
{
    // Chapter 09 waited for the device. Null handles are no-ops, so a partial
    // Setup is safe; the CPU state - settings and camera - is kept.
    VkPipeline* pipelines[] = { &m_groundPipeline, &m_resetPipeline };
    for (VkPipeline* pipeline : pipelines)
    {
        vkDestroyPipeline(m_vulkan.device, *pipeline, nullptr);
        *pipeline = VK_NULL_HANDLE;
    }
    vkDestroyPipelineLayout(m_vulkan.device, m_groundLayout, nullptr);
    vkDestroyPipelineLayout(m_vulkan.device, m_computeLayout, nullptr);
    vkDestroyDescriptorPool(m_vulkan.device, m_descriptorPool, nullptr);   // frees the set
    vkDestroyDescriptorSetLayout(m_vulkan.device, m_setLayout, nullptr);

    for (AllocatedBuffer& readback : m_readback)
    {
        destroyBuffer(m_vulkan, readback);
    }
    AllocatedBuffer* buffers[] = { &m_counters, &m_aliveLists, &m_deadList, &m_particles };
    for (AllocatedBuffer* buffer : buffers)
    {
        destroyBuffer(m_vulkan, *buffer);
    }
    m_frameBindings.Shutdown();

    m_groundLayout   = m_computeLayout = VK_NULL_HANDLE;
    m_descriptorPool = VK_NULL_HANDLE;
    m_setLayout      = VK_NULL_HANDLE;
    m_set            = VK_NULL_HANDLE;
}
```

</details>

### Checkpoint 2: 65,536

Run `GenerateProjects.bat`, and build. The panel says that 65,536 slots are free, and nobody
is alive. 1,024 workgroups have written the numbers from 0 to 65,535, once, in the first
frame, and the CPU has seen none of them. It has only been told how many there are.

If all three numbers are 0, either the pass did not run, or its result never came back. If
they are large and senseless, nobody has set the counters.

### The alive lists

<a id="the-alive-lists-compaction-by-appending"></a>

The draw will want the living ones in a row: instance 0, instance 1, instance 2. In the pool
they lie scattered, with free slots between them. So there is a list for them as well, with
the numbers of their slots and without gaps.

**Work it out:** a particle dies that stands somewhere in the middle of that list. A
thousand others die at the same moment, and only one invocation knows of each. Nobody may
wait for anybody, so nobody can close the gaps. But your buffer has room for *two* such
lists. What is the second one for? (Life could not write into the image that it was
reading.)

<details>
<summary>Check your answer</summary>

You write a *new* list in every frame. Whoever is still alive puts its number at the end of
the other list: `atomicAdd` on that list's count gives it a place. The dead do nothing. So
the new list has no gaps, and in the next frame the two lists change places, as Life's two
images did.

This is called **compaction**, here by **appending**. In which order the numbers stand in
the new list nobody can say. It depends on who came first, and it can be another order in
every frame. Section 5 has to live with that.

</details>

So after every frame each slot stands on exactly one list, free or alive, and **Alive and
Free together are always the size of the pool**. That is the third line of your panel. When
it is wrong, something is wrong. But is everything right when it is right?

**Work it out:** how can the sum be right and the lists be wrong?

<details>
<summary>Check your answer</summary>

When one slot stands in a list twice, and another one in none. Then two particles share a
place, a third place is lost, and the counts agree all the same. A sum like this is a test
that has to come out right. It is no proof.

</details>

### Births

Each frame makes new particles. `emitRate` says 4,000 in a second.

**Work it out:** how many is that in one frame, at 60 frames a second? And at a rate of
only 30 a second? What must not get lost?

<details>
<summary>Check your answer</summary>

66.67, and a half. You cannot make two thirds of a particle. But if you round down every
time, 4,000 in a second become 3,960, and 30 become none at all. So what is left over is
kept for the next frame, in `m_emitCarry`. Then there are 66, 67 and 67 in turn, and at a
rate of 30 one in every second frame.

</details>

`RecordCompute` begins with that:

```cpp
    // This frame's emission: the rate times the time step, carrying the fraction
    // over so that 4000 per second at 60 Hz averages 66.67, not 66.
    // Any product of two finite floats fits in double. Keep the fractional carry
    // there too, and cap the nonnegative whole count before converting to uint.
    const double wanted  = static_cast<double>(m_settings.emitRate) * static_cast<double>(m_deltaTime) + m_emitCarry;
    const double whole   = std::floor(wanted);
    const double request = std::min(whole, static_cast<double>(m_settings.maxParticles));
    m_emitCarry         = wanted - whole;
```

The new member is `double m_emitCarry = 0.0;`, and a reset sets it to 0 as well. (`double`,
because then no product of two `float`s is too large for it. No more are asked for than the
pool has slots, so the number always fits into a `uint32_t`.)

`ParticleSimulation` gets its full size now, in place of the small one. It holds everything
that the CPU tells the passes, in 96 bytes of push constants. Most of it is for section 3:

```c
/* Push constants for every compute pass; each reads what it needs. */
struct ParticleSimulation
{
    vec4  emitterPosition;      /*  0: xyz metres; w unused */
    vec4  gravity;              /* 16: xyz metres per second squared; w = drag, per second */
    float deltaTime;            /* 32: seconds this step covers */
    float speed;                /* 36: metres per second at emission */
    float speedVariation;       /* 40: +- this fraction of speed */
    float spreadAngle;          /* 44: radians, the cone's half-angle around +Y */
    float lifetime;             /* 48: seconds, the average */
    float lifetimeVariation;    /* 52: +- this fraction of lifetime */
    float groundHeight;         /* 56: metres; the plane particles bounce on */
    float restitution;          /* 60: fraction of the vertical speed kept in a bounce */
    float friction;             /* 64: fraction of the horizontal speed lost in a bounce */
    uint  emitRequest;          /* 68: particles the CPU asks for this frame */
    uint  frameNumber;          /* 72: seeds this frame's random numbers */
    uint  currentList;          /* 76: 0 or 1, the alive list emit appends to and simulate reads */
    uint  maxParticles;         /* 80: the pool size in use; also each alive list's length */
    uint  padding0;
    uint  padding1;
    uint  padding2;
};
```

```c
    static_assert(sizeof(ParticleSimulation) == 96, "ParticleSimulation layout drifted.");
    static_assert(offsetof(ParticleSimulation, deltaTime) == 32, "ParticleSimulation layout drifted.");
```

<a id="ch21-births"></a>

### Attempt CH21-births: take a slot, and join the living

Write `Shaders/Particles/ParticleEmit.comp.glsl`, with one invocation for each new particle.
For now a particle is no more than a slot and an entry on a list.

- `simulation.emitRequest` says how many the CPU asks for.
- Take a slot from the dead list.
- **Never read a place that the list does not have.** If the place you get is not smaller
  than `maxParticles`, return. (This line is for now.)
- Put the slot's number at the end of the current alive list. Both lists are in one buffer,
  and the second begins `maxParticles` entries after the first. `simulation.currentList`
  says which one is the current one. It stays 0 for a while.

**Acceptance:** the first half of checkpoint 3.

**Transfer:** invocation 5 gets slot 65,530. Does invocation 6 get slot 65,529?

<details>
<summary>Hint 1: before and after</summary>

`atomicAdd` returns the count as it was *before*. If there were 8 free slots, the last
number stands at place 7.

</details>

<details>
<summary>Hint 2: the same thing upwards</summary>

For the alive list add 1. What comes back is the first place that nobody has.

</details>

<details>
<summary>Hint 3: one comparison</summary>

A place that the list has is smaller than `maxParticles`. No other is, whatever may have
happened to the count.

</details>

<details>
<summary>Worked solution: the first <code>ParticleEmit.comp.glsl</code></summary>

```glsl
// Shaders/Particles/ParticleEmit.comp.glsl - one invocation per new particle.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "ParticleBuffers.glsl"

layout(local_size_x = PARTICLE_GROUP_SIZE) in;

void main()
{
    uint id = gl_GlobalInvocationID.x;
    if (id >= simulation.emitRequest) { return; }   // the dispatch rounds up

    // Pop a free slot. atomicAdd returns the value before the add: subtracting 1
    // makes this invocation's slot the old top of the stack.
    uint deadSlot = atomicAdd(counters.deadCount, uint(-1)) - 1u;
    if (deadSlot >= simulation.maxParticles) { return; }   // for now: never read past the end of the list
    uint index    = deadList[deadSlot];

    // Append to the current alive list: the same atomic trick, upwards.
    uint aliveSlot = atomicAdd(counters.aliveCount[simulation.currentList], 1u);
    aliveLists[simulation.currentList * simulation.maxParticles + aliveSlot] = index;
}
```

**The transfer.** Not necessarily. Who gets which number depends on whose `atomicAdd` comes
first, and the invocations of a workgroup keep no order. All that is certain is that no two
get the same.

</details>

### Every frame goes on from the last one

The reset ran once. This pass runs in *every* frame, and changes what the last frame has
left behind.

**Work it out:** which commands of the *last* frame have used these buffers? What will this
frame do with them? Which barrier has to stand before the first pass?

<details>
<summary>Check your answer</summary>

Its passes have read and written them, and its copy has read the counters. This frame's
passes read and write them again. So the barrier waits for `COMPUTE_SHADER` and `COPY`,
makes `SHADER_STORAGE_WRITE` visible (a read leaves nothing behind), and is meant for
`COMPUTE_SHADER`, with storage read *and* write. It is Chapter 20's return trip once more:

```cpp
    // 1. The return trip. Last frame's passes wrote all of this, and its copy read the counters.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
```

</details>

**Now record it.** The pass is `m_emitPipeline`, with its three lines. In `RecordCompute`
the return trip comes first, right behind the set, then the reset, and then the births, with
`groupCount(simulation.emitRequest, PARTICLE_GROUP_SIZE)` workgroups and a barrier behind
them.

<details>
<summary>What changes in <code>RecordCompute</code></summary>

The struct:

```cpp
    const ParticleSimulation simulation{
        .emitRequest  = static_cast<uint32_t>(request),
        .maxParticles = static_cast<uint32_t>(m_settings.maxParticles),
    };
```

In the `if` for the reset, as its last line:

```cpp
        m_emitCarry      = 0.0f;
```

After it:

```cpp
    // 4. Emit: for now the CPU says how many workgroups.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_emitPipeline);
    vkCmdDispatch(commandBuffer, groupCount(simulation.emitRequest, PARTICLE_GROUP_SIZE), 1, 1);
    computeToComputeBarrier(commandBuffer);
```

</details>

### Checkpoint 3: births

Run `GenerateProjects.bat`, and build. `Alive` grows by 4,000 in every second, `Free` gets
smaller by as many, and together they stay at 65,536.

**Predict:** after a little more than 16 seconds the pool is empty. What will the panel say
then? Wait for it.

<details>
<summary>What it says</summary>

`Alive` stops at 65,536. But `Free` is something like 4294967230, it goes on getting
smaller, and the sum is wrong as well. Each invocation takes one off the count *before* it
can know whether there was one. And 0 minus 1 is 4,294,967,295, the largest number that an
unsigned number can be. The line "for now" has kept the shader from reading past the list.
The count is ruined all the same.

</details>

**Work it out:** then look first, and take only when there is something:
`if (counters.deadCount > 0u)`, and the `atomicAdd` inside. Three slots are free, and 66
invocations come at the same moment. What happens?

<details>
<summary>Check your answer</summary>

All 66 look, all see a 3, and all take. Between looking and taking there is time for
everybody else. It is the lost cell of Chapter 20, section 8 again. No check inside of this
pass can help. The decision has to be made *before* it begins, by somebody who is alone.

</details>

---

## 3. The passes

### Begin: one who decides

So there is a pass with a single invocation, and it decides. There is nothing in it to do in
parallel. It runs on the graphics card only because the number that it needs is there.

**Write `Shaders/Particles/ParticleBegin.comp.glsl`**, with a `local_size_x` of 1. It sets
`counters.emitCount`: as many births as are asked for, but no more than there are free
slots. The emit shader then asks `counters.emitCount`, and no longer
`simulation.emitRequest`. `RecordCompute` runs one workgroup of it before the births, with a
barrier behind it. After that the line "for now" in the emit shader can go. Why?

<details>
<summary>The pass, and what changes</summary>

```glsl
// Shaders/Particles/ParticleBegin.comp.glsl - one invocation: this frame's counts.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "ParticleBuffers.glsl"

layout(local_size_x = 1) in;

void main()
{
    // Emit only what the dead list can supply, so every pop in the emit pass succeeds.
    uint emitCount = min(simulation.emitRequest, counters.deadCount);
    counters.emitCount = emitCount;
}
```

Exactly `emitCount` invocations take a slot now, and at least that many slots are free.
Nobody comes too late any more. In the emit shader:

```glsl
    if (id >= counters.emitCount) { return; }   // the dispatch rounds up

    // Pop a free slot. The begin pass made emitCount <= deadCount, so one exists.
    // atomicAdd returns the value before the add: subtracting 1 makes this
    // invocation's slot the old top of the stack.
    uint deadSlot = atomicAdd(counters.deadCount, uint(-1)) - 1u;
    uint index    = deadList[deadSlot];
```

In `RecordCompute`, before the births, with `m_beginPipeline` and its three lines:

```cpp
    // 3. Begin: one invocation decides this frame's counts, before anybody acts on them.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_beginPipeline);
    vkCmdDispatch(commandBuffer, 1, 1, 1);
    computeToComputeBarrier(commandBuffer);
```

</details>

### Checkpoint 4: it stops where it should

Run `GenerateProjects.bat`, build, and wait 17 seconds once more. `Free` goes down to 0 and
stays there. `Alive` is 65,536, and so is the sum. The CPU goes on asking for 66 or 67 in
every frame, and nobody is born, because there is no room.

### Random numbers, and seeding them

Now the particles get something to do. Each flies in another direction, with another speed,
and lives for another time. Chapter 20's `pcgHash` makes one random number out of another.
So a particle starts with some number, its **seed**, and hashes on from there as often as it
needs one.

**Predict:** what should the seed be made of? What would the fountain look like

1. if the seed was the number of the frame?
2. if it was the number of the invocation, from 0 to 66?

<details>
<summary>Check your prediction</summary>

1. All that are born in one frame fly the same way and look like one. You see 60 dots in a
   second, not 4,000.
2. The first of each frame always flies the same way, and so does the second. The fountain
   is 67 thin jets, each always in the same place.

It takes both numbers. At checkpoint 6 you can look at the two mistakes.

</details>

This joins `Random.glsl`, before its last `#endif`:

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

A shader keeps the state in a variable of its own and hands it to every call, and each call
hashes it on. (`seedRandom` hashes the frame before it puts the two numbers together.
Otherwise item 7 of frame 2 and item 2 of frame 7 would have the same seed.)

### Emit: a direction in a cone

The particles should fly upwards, no more than 15° away from the vertical, and **evenly
spread**: as many in this small piece of the cone's opening as in any other of the same
size. A direction takes two angles, how far it is tilted and to which side. For the side
every angle is as good as another.

For the tilt it is not. This helps to see why. If you cut a sphere with the radius 1 into
slices of the same thickness *h*, each slice has the same area, 2π*h*, whether it lies at
the top or in the middle:

![One quarter of a unit sphere, side on, cut into three slices of equal thickness h along +Y. Slice 1, near the axis, is a short ring with a long arc; slice 3, far from the axis, is a long ring with a short arc.](images/equal-slices-of-a-sphere.svg)

A direction is a point on this sphere. If it is tilted by θ, its height is cos θ.

**Work it out:** take a cone of 30°, and cut what it covers on the sphere into three rings,
each 10° wide. If you choose the *tilt* evenly between 0° and 30°, each ring gets a third of
all particles. How large is each ring? What does the fountain look like?

<details>
<summary>Check your answer</summary>

| Ring | Its height, from cos to cos | Its area | A third of the particles, for each unit of area |
| --- | --- | --- | --- |
| 0° to 10° | 1 − 0.985 | 0.095 | 3.5 |
| 10° to 20° | 0.985 − 0.940 | 0.283 | 1.2 |
| 20° to 30° | 0.940 − 0.866 | 0.463 | 0.7 |

Near the axis they are nearly five times as dense as at the rim. The fountain has a bright
core and a thin edge.

</details>

<a id="ch21-cone"></a>

### Attempt CH21-cone: an even spray

```glsl
// A direction within halfAngle of +Y, each as likely as any other. Its length is 1.
vec3 randomInCone(inout uint state, float halfAngle);
```

It takes two random numbers from 0 to 1, `randomFloat(state)`. It stands in
`ParticleEmit.comp.glsl`, above `main`.

**Acceptance:** on paper, for a `halfAngle` of 15°: a random number of 0.5 gives a tilt of
10.6°, not of 7.5°. In the program: checkpoint 6.

**Transfer:** what does the function return for a `halfAngle` of 180°?

<details>
<summary>Hint 1: what to choose evenly</summary>

Slices of the same thickness have the same area. So choose the *height* evenly. Between
which two heights does the cone lie?

</details>

<details>
<summary>Hint 2: how far from the axis</summary>

At the height *c* the point is √(1 − *c*²) away from the axis, because its length is 1. With
rounding this can be the root of something a little below 0.

</details>

<details>
<summary>Hint 3: to which side</summary>

An angle from 0 to 2π. Its cosine and its sine give x and z.

</details>

<details>
<summary>Worked solution: <code>randomInCone</code></summary>

```glsl
// Uniform over the cap of the unit sphere within halfAngle of +Y (section 3): the
// cap's height, which is the cosine of the angle from +Y, is uniform between
// cos(halfAngle) and 1, and the angle around +Y is uniform.
vec3 randomInCone(inout uint state, float halfAngle)
{
    float cosTheta = mix(1.0, cos(halfAngle), randomFloat(state));
    float sinTheta = sqrt(max(0.0, 1.0 - cosTheta * cosTheta));
    float phi      = randomFloat(state) * 6.28318530718;
    return vec3(sinTheta * cos(phi), cosTheta, sinTheta * sin(phi));
}
```

**The transfer.** Every direction there is, each as likely as any other. The height goes
from −1 to 1. That is the burst of a firework (Chapter 54), and later chapters use it for
clouds and for light.

</details>

### The particle itself

In `main`, between the slot and the alive list, the particle gets what it needs for its life:

```glsl
    // A different stream per new particle and per frame. A fountain: every particle
    // starts at the emitter and leaves upwards, within the spread angle of +Y.
    uint random    = seedRandom(id, simulation.frameNumber);
    vec3 position  = simulation.emitterPosition.xyz;
    vec3 direction = randomInCone(random, simulation.spreadAngle);

    float speed    = simulation.speed    * (1.0 + simulation.speedVariation    * (randomFloat(random) * 2.0 - 1.0));
    float lifetime = simulation.lifetime * (1.0 + simulation.lifetimeVariation * (randomFloat(random) * 2.0 - 1.0));
    particles[index] = Particle(vec4(position, 0.0), vec4(direction * speed, lifetime));
```

`#include "Random.glsl"` joins the other include. Speed and lifetime vary by the same share
up and down, so on average they are what the setting says.

`ParticleSettings` gets its full size for this. Section 5 needs the colors and sizes, and
section 7 puts all of it on the panel:

```cpp
// What the panel edits (section 7). CPU state: it survives Teardown and Setup.
// Colors are sRGB here, as the swatches show them; Record converts them.
struct ParticleSettings
{
    float emitRate          = 4000.0f;  // particles per second
    float speed             = 7.0f;     // metres per second
    float speedVariation    = 0.2f;     // +- fraction
    float spreadDegrees     = 15.0f;    // the cone's half-angle
    float lifetime          = 3.0f;     // seconds, the average
    float lifetimeVariation = 0.3f;     // +- fraction
    float gravity           = 9.81f;    // metres per second squared, downwards
    float drag              = 0.3f;     // per second
    float restitution       = 0.4f;     // vertical speed kept in a bounce
    float friction          = 0.3f;     // horizontal speed lost in a bounce
    float startColor[4]     = { 1.0f, 0.75f, 0.35f, 1.0f };
    float endColor[4]       = { 0.9f, 0.2f, 0.05f, 0.0f };
    float startSize         = 0.12f;    // metres
    float endSize           = 0.04f;
    int   blend             = 0;        // 0 additive, 1 premultiplied alpha
    int   maxParticles      = 65536;    // how much of the pool is in use
    bool  paused            = false;
};
```

and `RecordCompute` hands it over. In place of the small struct, with two new members of the class:

```cpp
    const uint32_t current = m_currentList;
    const float    spread  = glm::radians(m_settings.spreadDegrees);
    const ParticleSimulation simulation{
        .emitterPosition   = glm::vec4(0.0f, 0.05f, 0.0f, 0.0f),
        .gravity           = glm::vec4(0.0f, -m_settings.gravity, 0.0f, m_settings.drag),
        .deltaTime         = m_deltaTime,
        .speed             = m_settings.speed,
        .speedVariation    = m_settings.speedVariation,
        .spreadAngle       = spread,
        .lifetime          = m_settings.lifetime,
        .lifetimeVariation = m_settings.lifetimeVariation,
        .groundHeight      = 0.0f,
        .restitution       = m_settings.restitution,
        .friction          = m_settings.friction,
        .emitRequest       = static_cast<uint32_t>(request),
        .frameNumber       = m_frameNumber++,
        .currentList       = current,
        .maxParticles      = static_cast<uint32_t>(m_settings.maxParticles),
    };
```

```cpp
uint32_t              m_frameNumber     = 0;      // seeds the GPU's random numbers
uint32_t              m_currentList     = 0;      // the alive list holding the live particles
```

### A first look: a dot for each

You could write the movement now and believe that it is right. It is better to see it. So
draw the particles as plainly as you can: a small dot for each, and always of the same size.
Section 5 makes something better of it.

`ParticleTypes.h` gets what the draw needs to know. For now it uses only the last two:

```c
/* Push constants for drawing the particles. Colors are LINEAR. */
struct ParticleAppearance
{
    vec4  startColor;           /*  0: rgb at birth, a = opacity */
    vec4  endColor;             /* 16: rgb and opacity at the end of its life */
    float startSize;            /* 32: metres across, at birth */
    float endSize;              /* 36: metres across, at the end */
    uint  aliveList;            /* 40: which alive list to draw */
    uint  maxParticles;         /* 44: where alive list 1 starts */
};
```

```c
    static_assert(sizeof(ParticleAppearance) == 48, "ParticleAppearance layout drifted.");
```

Here is where the set is bound a second time, as set 1. Instance *i* is the *i*-th number on
the alive list, and that number is a slot in the pool:

```glsl
// Shaders/Particles/Particle.vert.glsl - for now: a dot for each particle, of the same
// size wherever it is. Section 5 replaces this file.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "FrameBlock.glsl"      // set 0: frame.viewProjection
#include "ParticleTypes.h"

// Set 1: the compute passes' set, bound a second time.
layout(set = 1, binding = 0, std430) readonly buffer ParticleBuffer  { Particle particles[]; };
layout(set = 1, binding = 2, std430) readonly buffer AliveListBuffer { uint aliveLists[]; };

layout(push_constant) uniform PushConstants
{
    ParticleAppearance appearance;
};

const vec2 corners[6] = vec2[](vec2(-1.0, -1.0), vec2( 1.0, -1.0), vec2( 1.0,  1.0),
                               vec2(-1.0, -1.0), vec2( 1.0,  1.0), vec2(-1.0,  1.0));

void main()
{
    // Instance i draws the i-th live particle: the alive list maps it to its slot.
    uint     index    = aliveLists[appearance.aliveList * appearance.maxParticles + uint(gl_InstanceIndex)];
    Particle particle = particles[index];

    gl_Position     = frame.viewProjection * vec4(particle.positionAndAge.xyz, 1.0);
    gl_Position.xy += corners[gl_VertexIndex] * 0.003 * gl_Position.w;
}
```

```glsl
// Shaders/Particles/Particle.frag.glsl - for now: orange. Section 5 replaces this file.
#version 450

layout(location = 0) out vec4 outColor;

void main()
{
    outColor = vec4(1.0, 0.35, 0.05, 1.0);   // linear
}
```

(`readonly` has to be there: without a special feature a vertex shader must not be able to write.)

The class gets:

```cpp
// private: a function
void RecordParticles(VkCommandBuffer commandBuffer, const RecordContext& frame);

// private: beside the ground's
VkPipelineLayout          m_drawLayout     = VK_NULL_HANDLE;
std::array<VkPipeline, 2> m_drawPipelines{};            // section 5 needs two
```

**Write it:**

- `CreateDrawPipelines` goes on with a second layout, set 0 and the particles' set, and with
  `ParticleAppearance` as push constants. Then a pipeline like the floor's.
- `RecordParticles` binds the pipeline and both sets, pushes the current list and the size
  of the pool, and draws six corners for each instance. How many instances? For now as many
  as the panel says. `Record` calls it right after the floor, inside the scene pass.
- **Who reads the pool now**, besides the copy? The barrier behind the last pass has to know
  it, and so does the return trip.

<details>
<summary>The second pipeline, the draw, and the two barriers</summary>

In `CreateDrawPipelines`, before the last `return`:

```cpp
    // The particles: set 0 the camera, set 1 the particle set, and the look as
    // push constants.
    const VkDescriptorSetLayout drawSetLayouts[] = { frameSetLayout, m_setLayout };
    const VkPushConstantRange drawRange{
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
        .offset     = 0,
        .size       = sizeof(ParticleAppearance),
    };
    const VkPipelineLayoutCreateInfo drawLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 2,
        .pSetLayouts            = drawSetLayouts,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &drawRange,
    };
    VkPipelineLayout createdDrawLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_vulkan.device, &drawLayoutInfo, nullptr, &createdDrawLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the particles.");
    }
    m_drawLayout = createdDrawLayout;

    // For now: opaque dots, inside the scene pass. Section 5 makes two pipelines of this one.
    const GraphicsPipelineDesc particles{
        .vertexShader   = "Particles/Particle.vert.spv",
        .fragmentShader = "Particles/Particle.frag.spv",
        .colorFormats   = { &m_formats.color, 1 },
        .depthFormat    = m_formats.depth,
        .depthTest      = true,
        .depthWrite     = true,
        .depthCompare   = VK_COMPARE_OP_LESS,
        .layout         = m_drawLayout,
        .samples        = m_formats.samples,
    };
    m_drawPipelines[0] = createGraphicsPipeline(m_vulkan.device, m_pipelineCache, particles);
    if (m_drawPipelines[0] == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the particle pipeline failed.");
    }
```

```cpp
void ParticlesDemo::RecordParticles(VkCommandBuffer commandBuffer, const RecordContext& frame)
{
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_drawPipelines[0]);
    m_frameBindings.BindFrameSet(commandBuffer, m_drawLayout, frame.frameIndex);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_drawLayout,
                            1, 1, &m_set, 0, nullptr);

    const ParticleAppearance appearance{
        .aliveList    = m_currentList,
        .maxParticles = static_cast<uint32_t>(m_settings.maxParticles),
    };
    vkCmdPushConstants(commandBuffer, m_drawLayout, VK_SHADER_STAGE_VERTEX_BIT,
                       0, sizeof(appearance), &appearance);

    // For now: as many as the panel says.
    vkCmdDraw(commandBuffer, 6, m_latest.aliveCount[m_latestList], 0, 0);
}
```

The vertex shader reads the particles and the alive list. In place of the barrier before the copy:

```cpp
    // What the passes have written, for those who read it. Every new reader joins here.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_COPY_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_TRANSFER_READ_BIT);
```

and in the return trip the first two stages become three:

```cpp
                  VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT
                      | VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
```

In `Teardown` the new layout goes before the others, and the pipelines before everything else:

```cpp
    for (VkPipeline& pipeline : m_drawPipelines)
    {
        vkDestroyPipeline(m_vulkan.device, pipeline, nullptr);
        pipeline = VK_NULL_HANDLE;
    }
```

```cpp
    vkDestroyPipelineLayout(m_vulkan.device, m_drawLayout, nullptr);
```

```cpp
    m_drawLayout     = m_groundLayout = m_computeLayout = VK_NULL_HANDLE;
```

In `Setup`, at the end, one line for now:

```cpp
    m_latest = {};   // for now: the draw works with this number, and in new buffers it is wrong
```

</details>

### Checkpoint 5: one dot

Run `GenerateProjects.bat`, and build. In the middle of the floor is one small orange dot.
After a second it is four thousand dots, all in the same place. They have a direction and a
speed, but nobody moves them.

If there is no dot, look at the panel. When `Alive` grows, the passes are all right, and the
mistake is in the draw. If validation reports `SYNC-HAZARD-READ-AFTER-WRITE` at the draw,
the barrier does not know the vertex shader yet.

### Simulate: how it moves

In each frame gravity changes the velocity, and the velocity changes the place. Those are
two lines. Which comes first?

**Work it out:** you throw a ball up with 2 m/s. Gravity is 10 m/s², and a step is 0.1 s
long. Do a few steps on paper, once with `position += velocity * dt` as the first line, and
once with `velocity += gravity * dt` as the first. With what speed does the ball come back
to the height 0?

<details>
<summary>Check your answer</summary>

| Step | Place first | Velocity first |
| --- | --- | --- |
| 1 | height 0.2, speed 1 | height 0.1, speed 1 |
| 2 | height 0.3, speed 0 | height 0.1, speed 0 |
| 3 | height 0.3, speed −1 | **height 0, speed −1** |
| 4 | height 0.2, speed −2 | |
| 5 | **height 0, speed −3** | |

It should be 2 again, downwards. Neither is right, because the steps are far too long. But
the first way has *gained* speed out of nothing. A ball that loses nothing when it bounces
would jump higher every time. The second way loses a little, and comes to rest. So the
velocity goes first. This is called **semi-implicit Euler**.

</details>

Then there is the air. In every short moment it takes a certain *share* of the speed. The
**drag** says how large that share is, for one second: with a drag of 0.3 a hundredth of a
second takes 0.3 %.

**Work it out:** let the drag be 5, and a frame 0.1 s long. `velocity *= 1.0 - 5.0 * 0.1`
leaves half of the speed. How much is left if the same tenth of a second is two frames of
0.05 s? What does that mean for a fountain that runs at 60 frames a second here, and at 144
there?

<details>
<summary>Check your answer</summary>

0.75 · 0.75 = 0.56. With more frames there is less drag, so the fountain is higher on the
faster computer. `exp(-k * dt)` does not have this fault. exp(−0.25), twice, is exp(−0.5),
once: 0.61, however you cut the time. (It also never gets below 0. `1 - k * dt` does, when a
frame is long enough, and then everything flies backwards.)

</details>

<a id="ch21-motion"></a>

### Attempt CH21-motion: one step

This is `Shaders/Particles/ParticleSimulate.comp.glsl`, with a gap:

```glsl
// Shaders/Particles/ParticleSimulate.comp.glsl - one invocation per live particle:
// age it, and move it.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "ParticleBuffers.glsl"

layout(local_size_x = PARTICLE_GROUP_SIZE) in;

void main()
{
    uint id      = gl_GlobalInvocationID.x;
    uint current = simulation.currentList;
    if (id >= counters.aliveCount[current]) { return; }

    uint     index    = aliveLists[current * simulation.maxParticles + id];
    Particle particle = particles[index];
    float    dt       = simulation.deltaTime;

    float age      = particle.positionAndAge.w + dt;
    float lifetime = particle.velocityAndLifetime.w;

    // Attempt CH21-motion goes here. It makes `position` and `velocity`.

    particles[index] = Particle(vec4(position, age), vec4(velocity, lifetime));
}
```

- `simulation.gravity` holds the gravity in `xyz`, and the drag, for each second, in `w`.
- Gravity, then drag, then the place.
- The floor is at `simulation.groundHeight`. Whoever is below it *and still falling* is put
  on it. Its fall becomes a flight upwards with the share `restitution` of its speed, and to
  the sides it loses the share `friction`.

**Acceptance:** checkpoint 6.

**Transfer:** a particle has come to rest on the floor. What do these lines do with it in
every frame? And what does `friction` = 0.3 mean then, at 60 and at 144 frames a second?

<details>
<summary>Hint 1: two variables</summary>

Take `velocity` and `position` out of the particle first, change them, and let the last line
write them back.

</details>

<details>
<summary>Hint 2: the air</summary>

One factor for all three numbers of the velocity: `exp` of something negative.

</details>

<details>
<summary>Hint 3: the bounce</summary>

`velocity.y` changes its sign and gets smaller. `velocity.xz` keeps its sign and gets smaller.

</details>

<details>
<summary>Worked solution: gravity, drag, place, floor</summary>

```glsl
    // 2. Move: gravity, then drag, then position (semi-implicit Euler).
    vec3 velocity = particle.velocityAndLifetime.xyz;
    vec3 position = particle.positionAndAge.xyz;
    velocity += simulation.gravity.xyz * dt;
    velocity *= exp(-simulation.gravity.w * dt);   // exact decay for linear drag, stable at any dt
    position += velocity * dt;

    // 3. The ground: put it back on the plane, and bounce what was moving into it.
    if (position.y < simulation.groundHeight && velocity.y < 0.0)
    {
        position.y   = simulation.groundHeight;
        velocity.y   = -velocity.y * simulation.restitution;
        velocity.xz *= 1.0 - simulation.friction;
    }
```

**The transfer.** Gravity pulls it a hair's breadth into the floor, and the floor puts it
back. That counts as a bounce, in every frame. So it loses 30 % of its speed to the sides
*in every frame*, and with more frames it stops sooner. A share for each second, like the
drag, would be better.

</details>

How many invocations does this pass need? One for each that is alive, and the CPU does not
know how many these are. So for now it asks for one for each *slot*. Those without a
particle return at once. **Record it** behind the births, with `m_simulatePipeline`:

```cpp
    // 5. Simulate: for now one invocation for each slot of the pool.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_simulatePipeline);
    vkCmdDispatch(commandBuffer, groupCount(simulation.maxParticles, PARTICLE_GROUP_SIZE), 1, 1);
    computeToComputeBarrier(commandBuffer);
```

### Checkpoint 6: they fly

Run `GenerateProjects.bat`, and build. The dots shoot up, about three metres high, fall in a
wide circle, bounce, slide a little and lie still. Look at this first: does anything fall
through the floor? Does a dot fly up again higher than it came?

Then three questions.

1. After some 16 seconds nothing more comes out. Why?
2. Choose another demo and come back, so that the pool is new. Turn the mouse wheel until
   you are close to where the jet begins. At 60 frames a second it begins about 30 cm above
   the floor, although every particle is born at 5 cm. (With more frames a second it begins
   lower.) Who is missing there?
3. In `ParticleEmit.comp.glsl`, try the two wrong seeds:
   `seedRandom(0u, simulation.frameNumber)`, and then `seedRandom(id, 0u)`. Is it what you
   predicted? Put it right again.

<details>
<summary>Check your answers</summary>

1. The pool is empty. All 65,536 lie on the floor, or soon will. They get older and older,
   but nobody dies.
2. The newest. The draw takes the number from the panel, and that is two frames old. The 133
   that have been born since stand at the end of the list, and nobody draws them. Section 4
   repairs it.

</details>

<a id="ch21-life"></a>

### Attempt CH21-life: give the slot back, or go on the other list

Each particle has a `lifetime`. When its age has reached it, the slot has to be free again.

- In the simulate shader, right behind `lifetime`: whoever has reached it puts its slot back
  on the dead list, and is done.
- At the end of `main`: whoever is still there puts its number on the *other* alive list,
  `1u - current`.
- That other list has to be empty before the first one comes. Which pass can take care of it?
- At the end of `RecordCompute` the two lists change places: `m_currentList`. The panel has
  to know which of the two counts is meant. So each readback buffer gets a note,
  `m_readbackList`, of the list that was filled, and `ReadResults` takes it over into
  `m_latestList`:

  ```cpp
  // private, beside m_readbackPending
  std::array<uint32_t, vulkan_graphics::FRAMES_IN_FLIGHT>                          m_readbackList{};
  ```

**Acceptance:** checkpoint 7.

**Transfer:** births take slots, deaths give them back. Why are these two passes, with a
barrier between them, and not one?

<details>
<summary>Hint 1: a place on the stack</summary>

To give back is what the alive list does already: `atomicAdd` with 1 returns the place, and
the number goes there.

</details>

<details>
<summary>Hint 2: who empties the other list</summary>

Somebody who is alone, and who runs before. You have such a pass.

</details>

<details>
<summary>Hint 3: which list is drawn</summary>

The one that has just been filled. After the change of places that is `m_currentList`, so
`RecordParticles` is right as it is. `Record` calls it after `RecordCompute`.

</details>

<details>
<summary>Worked solution: death, survival, and two lists that take turns</summary>

In `ParticleSimulate.comp.glsl`, in place of the two lines with `age` and `lifetime`:

```glsl
    // 1. Dead: give the slot back, and do not carry it to the next list.
    float age      = particle.positionAndAge.w + dt;
    float lifetime = particle.velocityAndLifetime.w;
    if (age >= lifetime)
    {
        uint deadSlot = atomicAdd(counters.deadCount, 1u);   // push
        deadList[deadSlot] = index;
        return;
    }
```

and as the end of `main`:

```glsl
    // 4. Survived: append to the other list. This is the compaction - the next
    //    list holds only live particles, packed from 0, in no particular order.
    uint next      = 1u - current;
    uint aliveSlot = atomicAdd(counters.aliveCount[next], 1u);
    aliveLists[next * simulation.maxParticles + aliveSlot] = index;
```

In `ParticleBegin.comp.glsl`, at the beginning and at the end of `main`:

```glsl
    uint current = simulation.currentList;
    uint next    = 1u - current;
```

```glsl
    // The list simulate fills this frame starts empty. Resetting it here, in a pass
    // that runs anyway, costs no extra command and no extra barrier.
    counters.aliveCount[next] = 0u;
```

At the end of `RecordCompute`:

```cpp
    m_readbackList[frameIndex]    = 1 - current;   // the list simulate filled

    // The survivors are in the other list now; next frame starts from it.
    m_currentList = 1 - current;
```

and in `ReadResults`, behind `m_latest = latest;`:

```cpp
        m_latestList                  = m_readbackList[frameIndex];
```

**The transfer.** A death moves the count first, and writes its number after that. In
between, a birth could take a place that counts already, but in which still the old number
stands. It would get a slot that somebody else has.

</details>

### Checkpoint 7: a fountain that goes on

**Predict:** 4,000 are born in each second, and each lives three seconds on average. At
which number does `Alive` stop?

Build, and watch it.

<details>
<summary>What you see</summary>

It climbs for about four seconds and then stays near 12,000. From then on as many die in
each frame as are born. It goes up and down by a hundred or so, because the lifetimes are
random. `Together` is 65,536 all the time, and the fountain never runs dry.

</details>

If `Together` is too small, somebody disappears without a word: a particle that neither died
nor went on the other list. If it is too large, somebody is on two lists.

---

## 4. Recording the compute

### The number on your panel

**Work it out:** how many workgroups does the simulate pass get in each frame? How many
would do for 12,000 particles? And how many does it get if all 2²⁰ slots are in use?

<details>
<summary>Check your answer</summary>

65,536 / 64 = 1,024. And 12,000 / 64, rounded up, is 188. With the whole pool it would be
16,384. Most invocations do nothing but find out that they are not needed.

</details>

The CPU has a number, the one on your panel. Add this frame's births to it, and it should
come out right. **Try it.** In place of the dispatch for simulate:

```cpp
    // A trial: the number on the panel, and this frame's births.
    const uint32_t guess = m_latest.aliveCount[m_latestList] + simulation.emitRequest;
    vkCmdDispatch(commandBuffer, groupCount(guess, PARTICLE_GROUP_SIZE), 1, 1);
```

**Predict** what happens to `Together`. Then build, and watch it for ten seconds.

<details>
<summary>What you see</summary>

It sinks. After ten seconds more than a thousand slots are missing, and every second there
are some more.

The number is two frames old, and you have added only the births of this frame. Those of the
frame between are missing, up to 67 at 60 frames a second. So for the last ones on the list
there is often no invocation. Nobody moves them, nobody lets them die, and nobody puts them
on the other list. When the lists change places they are on no list at all, and nobody will
ever find their slots again.

</details>

The number that you have is from the past, and the right one is on the graphics card. So the
graphics card has to say itself how many workgroups it needs.

Put the dispatch back as it was.

### Commands a shader can write

`vkCmdDispatchIndirect` takes its three numbers out of a buffer, as `vkCmdDrawIndirect`
takes its four (Chapter 19, section 6). If a shader is to write them, it needs structs of
the same shape. They go into `SharedShaderTypes.h`, behind the last struct, because the
grass needs them later. The last closing brace of the namespace moves below them once more:

```c
/* Chapter 21: Vulkan's indirect command structs, field for field, so a compute
   shader can write them. A demo's .cpp checks them against Vulkan's own with
   static_assert; this header does not include vulkan.h. */
struct DispatchIndirectCommand      /* VkDispatchIndirectCommand */
{
    uint x;
    uint y;
    uint z;
};

struct DrawIndirectCommand          /* VkDrawIndirectCommand */
{
    uint vertexCount;
    uint instanceCount;
    uint firstVertex;
    uint firstInstance;
};

struct DrawIndexedIndirectCommand   /* VkDrawIndexedIndirectCommand */
{
    uint indexCount;
    uint instanceCount;
    uint firstIndex;
    int  vertexOffset;
    uint firstInstance;
};

#ifdef __cplusplus
    static_assert(sizeof(DispatchIndirectCommand) == 12, "DispatchIndirectCommand layout drifted.");
    static_assert(sizeof(DrawIndirectCommand) == 16, "DrawIndirectCommand layout drifted.");
    static_assert(sizeof(DrawIndexedIndirectCommand) == 20, "DrawIndexedIndirectCommand layout drifted.");
    }
#endif
```

They have to be exactly what Vulkan expects. Otherwise the graphics card takes some other
number for a number of workgroups, and that can hang it. The compiler can compare them, at
the top of `ParticlesDemo.cpp`, above the namespace:

```cpp
// File scope, above the namespace block. Section 4: the GLSL mirrors in
// SharedShaderTypes.h must match Vulkan's own structs, field for field.
static_assert(sizeof(pf::shared::DispatchIndirectCommand) == sizeof(VkDispatchIndirectCommand));
static_assert(sizeof(pf::shared::DrawIndirectCommand) == sizeof(VkDrawIndirectCommand));
static_assert(offsetof(pf::shared::DrawIndirectCommand, instanceCount) == offsetof(VkDrawIndirectCommand, instanceCount));
static_assert(sizeof(pf::shared::DrawIndexedIndirectCommand) == sizeof(VkDrawIndexedIndirectCommand));
```

This demo needs three commands, one behind the other in one buffer. In `ParticleTypes.h`,
behind `ParticleCounters`:

```c
/* The indirect arguments (std430), written only by the begin and end passes. */
struct ParticleIndirect
{
    DispatchIndirectCommand emit;       /*  0: vkCmdDispatchIndirect, the emit pass */
    DispatchIndirectCommand simulate;   /* 12: vkCmdDispatchIndirect, the simulate pass */
    DrawIndirectCommand     draw;       /* 24: vkCmdDrawIndirect, the particles */
};
```

```c
    static_assert(offsetof(ParticleIndirect, simulate) == 12, "ParticleIndirect layout drifted.");
    static_assert(offsetof(ParticleIndirect, draw) == 24, "ParticleIndirect layout drifted.");
    static_assert(sizeof(ParticleIndirect) == 40, "ParticleIndirect layout drifted.");
```

and among the `using` lines:

```c
    using shared::DispatchIndirectCommand;
    using shared::DrawIndirectCommand;
```

It is the fifth buffer, `m_indirect`, at binding 4:

```cpp
// private, beside the others of their kind
vulkan_graphics::AllocatedBuffer m_indirect;        // ParticleIndirect
VkPipeline                       m_endPipeline      = VK_NULL_HANDLE;
```

```glsl
layout(set = 0, binding = 4, std430) buffer IndirectBuffer   { ParticleIndirect indirect; };
```

**Add it** to `CreateBuffers`, `CreateDescriptors` and `Teardown`. Which usage does it need?
Two very different things use it.

<details>
<summary>The fifth buffer</summary>

A shader writes it, and Vulkan itself reads its commands from it. In `CreateBuffers`, as the
last row:

```cpp
        { &m_indirect,   sizeof(ParticleIndirect),
          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT }, // compute writes, commands read
```

In `CreateDescriptors`, as the last binding, and as the last name in `buffers`:

```cpp
        { .binding = 4, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,   // indirect arguments
          .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
```

```cpp
    const AllocatedBuffer* buffers[] = { &m_particles, &m_deadList, &m_aliveLists, &m_counters, &m_indirect };
```

In `Teardown`:

```cpp
    AllocatedBuffer* buffers[] = { &m_indirect, &m_counters, &m_aliveLists, &m_deadList, &m_particles };
```

</details>

<a id="ch21-gpu-counts"></a>

### Attempt CH21-gpu-counts: size work without asking the CPU

Begin knows how many will be born. So it can also say how many workgroups the next two passes need.

- At its end it writes `indirect.emit` and `indirect.simulate`. Each is a
  `DispatchIndirectCommand(x, y, z)`. The numbers are workgroups, not particles, and `y` and
  `z` are 1.
- Simulate runs after the births. How many are alive then?
- In `RecordCompute` two dispatches become `vkCmdDispatchIndirect`. It takes the command
  buffer, the buffer, and the place of the command in it, `offsetof(ParticleIndirect, emit)`
  for the first.
- **The barrier behind begin has to change.** Until now what begin wrote was read by
  shaders. Who reads it now as well, at which stage, and with which access?

**Acceptance:** on paper: 100 are alive, 20 slots are free, and 30 births are asked for.
Then 20 are born, with one workgroup, and 120 are simulated, with two. With no free slot the
births get 0 workgroups, which is allowed. In the program: checkpoint 8.

**Transfer:** the same pool, and nobody asks for a birth. What do the two commands say?

<details>
<summary>Hint 1: known in advance</summary>

Every birth that begin allows succeeds. So the number after the births is known before the
first of them.

</details>

<details>
<summary>Hint 2: rounding up</summary>

`(count + PARTICLE_GROUP_SIZE - 1) / PARTICLE_GROUP_SIZE`, as `groupCount` does it on the CPU.

</details>

<details>
<summary>Hint 3: the stage of a command</summary>

Not a shader reads the three numbers but the command itself, before anything of it runs:
Chapter 19, section 7. It is the same stage for a dispatch as for a draw. The shaders still
read the counters.

</details>

<details>
<summary>Worked solution: begin, whole, and two dispatches that the graphics card sizes</summary>

```glsl
// Shaders/Particles/ParticleBegin.comp.glsl - one invocation: this frame's counts
// and the indirect arguments for emit and simulate.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "ParticleBuffers.glsl"

layout(local_size_x = 1) in;

void main()
{
    uint current = simulation.currentList;
    uint next    = 1u - current;

    // Emit only what the dead list can supply, so every pop in the emit pass succeeds.
    uint emitCount = min(simulation.emitRequest, counters.deadCount);
    counters.emitCount = emitCount;

    // The list simulate fills this frame starts empty. Resetting it here, in a pass
    // that runs anyway, costs no extra command and no extra barrier.
    counters.aliveCount[next] = 0u;

    // Emit runs once per new particle; simulate once per particle alive after emit.
    uint simulateCount = counters.aliveCount[current] + emitCount;
    indirect.emit     = DispatchIndirectCommand((emitCount     + PARTICLE_GROUP_SIZE - 1) / PARTICLE_GROUP_SIZE, 1u, 1u);
    indirect.simulate = DispatchIndirectCommand((simulateCount + PARTICLE_GROUP_SIZE - 1) / PARTICLE_GROUP_SIZE, 1u, 1u);
}
```

In `RecordCompute`, begin with its new barrier:

```cpp
    // 3. Begin: one invocation writes this frame's counts and dispatch sizes.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_beginPipeline);
    vkCmdDispatch(commandBuffer, 1, 1, 1);

    // Its writes are read two ways: as indirect arguments by the dispatches, and
    // as storage by their shaders.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT
                      | VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
```

and the two dispatches:

```cpp
    // 4. Emit, sized by the GPU.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_emitPipeline);
    vkCmdDispatchIndirect(commandBuffer, m_indirect.buffer, offsetof(ParticleIndirect, emit));
```

```cpp
    // 5. Simulate, sized by the GPU: everything alive, new particles included.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_simulatePipeline);
    vkCmdDispatchIndirect(commandBuffer, m_indirect.buffer, offsetof(ParticleIndirect, simulate));
```

One barrier is enough for both. It counts for everything that comes after it, not only for
the next command.

**The transfer.** 0 workgroups for the births. And 2 for simulate, because 100 are still
alive. They go on flying, and no slot is taken.

</details>

### End, and the counters out

The draw still believes the CPU, and that number is two frames old. As long as `Alive`
climbs, it is too small, and some of the particles are not drawn. (Later as many die as are
born. Then the old number is nearly right, and the mistake hides.)

**Write the last pass,** `Shaders/Particles/ParticleEnd.comp.glsl`, with one invocation. It
writes `indirect.draw`: six vertices, as many instances as simulate has left alive, and 0
for the other two. In `RecordParticles` the draw becomes `vkCmdDrawIndirect`, and in `Setup`
the line with `m_latest` goes.

**Work it out:** three readers wait for what the passes have written. Who are they, and at
which stage does each read, with which access? That is the barrier behind end.

<details>
<summary>The last pass, its barrier, and the draw</summary>

```glsl
// Shaders/Particles/ParticleEnd.comp.glsl - one invocation: the draw's arguments.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "ParticleBuffers.glsl"

layout(local_size_x = 1) in;

void main()
{
    // Six vertices make one camera-facing quad; one instance per live particle.
    uint next = 1u - simulation.currentList;
    indirect.draw = DrawIndirectCommand(6u, counters.aliveCount[next], 0u, 0u);
}
```

| Reader | Stage | Access |
| --- | --- | --- |
| the draw, for its command | `DRAW_INDIRECT` | `INDIRECT_COMMAND_READ` |
| the vertex shader, for the particles and the list | `VERTEX_SHADER` | `SHADER_STORAGE_READ` |
| the copy, for the counters | `COPY` | `TRANSFER_READ` |

In `RecordCompute`, behind simulate, in place of the barrier before the copy:

```cpp
    // 6. End: one invocation turns the survivors' count into the draw's instance count.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_endPipeline);
    vkCmdDispatch(commandBuffer, 1, 1, 1);

    // Read three ways: the draw's arguments, the vertex shader's particles and
    // alive list, and the copy of the counters below.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT
                      | VK_PIPELINE_STAGE_2_COPY_BIT,
                  VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT
                      | VK_ACCESS_2_TRANSFER_READ_BIT);
```

In `RecordParticles`:

```cpp
    // One draw; the GPU wrote how many instances it has.
    vkCmdDrawIndirect(commandBuffer, m_indirect.buffer, offsetof(ParticleIndirect, draw), 1,
                      sizeof(VkDrawIndirectCommand));
```

</details>

### The return trip

One barrier is left, the first one in `RecordCompute`. It waits for what the *last* frame
did with these buffers.

**Work it out:** go through the last frame once more, with all that has been added. Which
stages have read or written the pool, its lists, its counters and its commands?

<details>
<summary>Check your answer</summary>

Four. The compute passes wrote everything. The dispatches and the draw read their commands
at `DRAW_INDIRECT`. The vertex shader read particles and list. The copy read the counters.
Only the first has left something that must be made visible:

```cpp
    // 1. The return trip. Last frame's draw read the indirect arguments and the
    //    particles, its readback copy read the counters, and its compute passes
    //    wrote all of it. This frame's compute writes them again.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT
                      | VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
```

</details>

This is what it costs to have one copy of everything. The passes of this frame cannot begin
before the vertex shader of the last one is through with all its particles.

### What validation can check here

Not everything. The counts are written with `atomicAdd`, and the layer takes that for a read
(Chapter 20, section 5). So it never tells you that end reads the *count* of simulate too
early. For that you have only the three questions. (Without the barrier between the two it does
report something, but it means something else: `SYNC-HAZARD-WRITE-AFTER-READ` at
`vkCmdDispatch`. End writes the command of the draw into the same buffer from which the size of
simulate has just been read.)

Other mistakes it does see. **Try two.** In both of them the graphics card may read the size of a
dispatch, or the number of the dots, before anybody has written it. From the second frame on that
does no harm, for the numbers of the last frame still stand there. In the very first one it is
whatever lies in the memory. In fresh memory that is mostly zero. But if your program ends at
once, or the screen goes black for a moment, you know why.

1. In the barrier behind begin, leave out `DRAW_INDIRECT` and `INDIRECT_COMMAND_READ`. It is
   the most common mistake here.
2. Take out the barrier behind end.

<details>
<summary>What the layer says</summary>

Both times `SYNC-HAZARD-READ-AFTER-WRITE`: the first time at `vkCmdDispatchIndirect`. The
second time first at `vkCmdCopyBuffer` and then at `vkCmdDrawIndirect`, because one barrier
stood for all three readers.

If it says nothing, the setting for shader accesses is off (Chapter 20, section 5), and
silence means nothing either. Put both back.

</details>

<a id="particles-pool-stopping-point"></a>

### Checkpoint 8: the same numbers, for less work

Run `GenerateProjects.bat`, and build. `Together` is 65,536 and stays there. `Alive` goes to
about 12,000. And nobody is missing at the beginning of the jet, from the first moment on:
at 60 frames a second it begins at about 15 cm. (The youngest have made one step already.)

If `Alive` is 0, the dispatches found no number: look at the barrier behind begin, and at
the usage of `m_indirect`.

This is the first part, in one table:

| Pass | Invocations | What it does |
| --- | --- | --- |
| reset | one for each slot, only when asked | every slot is free |
| begin | one | decides how many are born, empties the other list, says how large the next two passes are |
| emit | one for each birth | takes a slot, fills it, puts it on the current list |
| simulate | one for each that is alive | dead list, or one step and the other list |
| end | one | says how many the draw has |

The CPU records the same commands in every frame, and it does not know what they come to.

<details>
<summary><code>RecordCompute</code>, whole, to compare</summary>

```cpp
void ParticlesDemo::RecordCompute(VkCommandBuffer commandBuffer, uint32_t frameIndex)
{
    // This frame's emission: the rate times the time step, carrying the fraction
    // over so that 4000 per second at 60 Hz averages 66.67, not 66.
    // Any product of two finite floats fits in double. Keep the fractional carry
    // there too, and cap the nonnegative whole count before converting to uint.
    const double wanted  = static_cast<double>(m_settings.emitRate) * static_cast<double>(m_deltaTime) + m_emitCarry;
    const double whole   = std::floor(wanted);
    const double request = std::min(whole, static_cast<double>(m_settings.maxParticles));
    m_emitCarry         = wanted - whole;

    const uint32_t current = m_currentList;
    const float    spread  = glm::radians(m_settings.spreadDegrees);
    const ParticleSimulation simulation{
        .emitterPosition   = glm::vec4(0.0f, 0.05f, 0.0f, 0.0f),
        .gravity           = glm::vec4(0.0f, -m_settings.gravity, 0.0f, m_settings.drag),
        .deltaTime         = m_deltaTime,
        .speed             = m_settings.speed,
        .speedVariation    = m_settings.speedVariation,
        .spreadAngle       = spread,
        .lifetime          = m_settings.lifetime,
        .lifetimeVariation = m_settings.lifetimeVariation,
        .groundHeight      = 0.0f,
        .restitution       = m_settings.restitution,
        .friction          = m_settings.friction,
        .emitRequest       = static_cast<uint32_t>(request),
        .frameNumber       = m_frameNumber++,
        .currentList       = current,
        .maxParticles      = static_cast<uint32_t>(m_settings.maxParticles),
    };
    vkCmdPushConstants(commandBuffer, m_computeLayout, VK_SHADER_STAGE_COMPUTE_BIT,
                       0, sizeof(simulation), &simulation);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_computeLayout,
                            0, 1, &m_set, 0, nullptr);

    // 1. The return trip. Last frame's draw read the indirect arguments and the
    //    particles, its readback copy read the counters, and its compute passes
    //    wrote all of it. This frame's compute writes them again.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT
                      | VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // 2. Reset, when asked: every slot free, both alive lists empty.
    if (m_resetRequested)
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_resetPipeline);
        vkCmdDispatch(commandBuffer, groupCount(simulation.maxParticles, PARTICLE_GROUP_SIZE), 1, 1);
        computeToComputeBarrier(commandBuffer);
        m_resetRequested = false;
        m_emitCarry      = 0.0f;
    }

    // 3. Begin: one invocation writes this frame's counts and dispatch sizes.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_beginPipeline);
    vkCmdDispatch(commandBuffer, 1, 1, 1);

    // Its writes are read two ways: as indirect arguments by the dispatches, and
    // as storage by their shaders.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT
                      | VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // 4. Emit, sized by the GPU.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_emitPipeline);
    vkCmdDispatchIndirect(commandBuffer, m_indirect.buffer, offsetof(ParticleIndirect, emit));
    computeToComputeBarrier(commandBuffer);

    // 5. Simulate, sized by the GPU: everything alive, new particles included.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_simulatePipeline);
    vkCmdDispatchIndirect(commandBuffer, m_indirect.buffer, offsetof(ParticleIndirect, simulate));
    computeToComputeBarrier(commandBuffer);

    // 6. End: one invocation turns the survivors' count into the draw's instance count.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_endPipeline);
    vkCmdDispatch(commandBuffer, 1, 1, 1);

    // Read three ways: the draw's arguments, the vertex shader's particles and
    // alive list, and the copy of the counters below.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT
                      | VK_PIPELINE_STAGE_2_COPY_BIT,
                  VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT
                      | VK_ACCESS_2_TRANSFER_READ_BIT);

    // 7. Chapter 20 section 9: the counters, out to this slot's readback buffer.
    const VkBufferCopy region{ .size = sizeof(ParticleCounters) };
    vkCmdCopyBuffer(commandBuffer, m_counters.buffer, m_readback[frameIndex].buffer, 1, &region);
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    m_readbackPending[frameIndex] = true;
    m_readbackList[frameIndex]    = 1 - current;   // the list simulate filled

    // The survivors are in the other list now; next frame starts from it.
    m_currentList = 1 - current;
}
```

</details>

---

<a id="particles-drawing"></a>

# Part 2 — Drawing (sections 5–6)

The numbers are right, and the picture is poor. This part makes the picture.

## 5. Drawing the particles

Look closely at the dots. One at the back is as large as one in front. They have corners.
They are all of one color, and each is gone from one frame to the next. All of that gets
better now.

Before you go on, choose a curve under "Tone mapping", "ACES" for example (Chapter 16). Many
bright discs on top of each other are far brighter than 1, and without a curve they are only
white.

### A quad per particle, with no vertex buffer

A square that always faces you is called a **billboard**. Its size is in metres now, so that
it gets smaller with the distance.

**Work it out:** the vertex shader has the middle of the square, and has to add the corner.
The dot does that after the projection. Where would you do it here: in the world, in view
space, or after the projection?

<details>
<summary>Check your answer</summary>

In view space. There the camera looks along −Z, its right is +X and its up is +Y, however it
is turned (Chapter 10, section 1). So you can add `x` and `y` of the corner as they are, and
the square faces the screen. In the world you would first have to find out where the
camera's right and up are. And after the projection a metre is no longer a metre.

</details>

<a id="ch21-billboard"></a>

### Attempt CH21-billboard: a square that faces you

Write `Particle.vert.glsl` anew. It finds slot and particle as before, and hands two things
to the fragment shader:

```glsl
layout(location = 0) out vec2 corner;   // -1..1 across the quad
layout(location = 1) out vec4 color;    // linear rgb, a = opacity
```

- `life` says how much of its life a particle has behind it, from 0 to 1. Color and size go
  with it in a straight line from their start to their end.
- Nothing may pop up or vanish at once. So the opacity rises over the first 5 % of the life,
  and over the last 40 % it goes back to 0.
- No two are quite alike: each size is multiplied by a number between 0.75 and 1.25. It is
  made from the slot's number, with `pcgHash`.
- Then the square, in view space. `size` is its whole width.

**Acceptance:** checkpoint 9.

**Transfer:** the number for the size comes from the *slot*. What would you see if it came
from `gl_InstanceIndex`?

<details>
<summary>Hint 1: two matrices</summary>

`frame.viewProjection` does two things in one step. Between the two you want to add
something. `frame.view` and `frame.projection` are there one by one.

</details>

<details>
<summary>Hint 2: half a width</summary>

The corner goes from −1 to 1. That is 2 wide.

</details>

<details>
<summary>Hint 3: up quickly, down slowly</summary>

`smoothstep(0.0, 0.05, life)` rises from 0 to 1 at the beginning. For the end you need one
minus such a curve.

</details>

<details>
<summary>Worked solution: <code>Particle.vert.glsl</code></summary>

```glsl
// Shaders/Particles/Particle.vert.glsl - a camera-facing quad per particle, from
// gl_VertexIndex and gl_InstanceIndex alone: no vertex buffer.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "FrameBlock.glsl"      // set 0: frame.view, frame.projection
#include "ParticleTypes.h"
#include "Random.glsl"

// Set 1: the compute passes' set, bound a second time. readonly is required: the
// vertex stage may not write storage buffers without vertexPipelineStoresAndAtomics.
layout(set = 1, binding = 0, std430) readonly buffer ParticleBuffer  { Particle particles[]; };
layout(set = 1, binding = 2, std430) readonly buffer AliveListBuffer { uint aliveLists[]; };

layout(push_constant) uniform PushConstants
{
    ParticleAppearance appearance;
};

layout(location = 0) out vec2 corner;   // -1..1 across the quad
layout(location = 1) out vec4 color;    // linear rgb, a = opacity

// Two triangles: (0, 1, 2) and (0, 2, 3) of the corners -x-y, +x-y, +x+y, -x+y.
const vec2 corners[6] = vec2[](vec2(-1.0, -1.0), vec2( 1.0, -1.0), vec2( 1.0,  1.0),
                               vec2(-1.0, -1.0), vec2( 1.0,  1.0), vec2(-1.0,  1.0));

void main()
{
    // Instance i draws the i-th live particle: the alive list maps it to its slot.
    uint     index    = aliveLists[appearance.aliveList * appearance.maxParticles + uint(gl_InstanceIndex)];
    Particle particle = particles[index];

    // How far through its life, 0 to 1. Size and color follow straight lines in
    // it; opacity fades in quickly and out slowly, so nothing pops.
    float life = clamp(particle.positionAndAge.w / particle.velocityAndLifetime.w, 0.0, 1.0);
    float fade = smoothstep(0.0, 0.05, life) * (1.0 - smoothstep(0.6, 1.0, life));

    // A fixed per-slot variation in size, so a cloud does not look stamped out.
    uint  random = pcgHash(index);
    float size   = mix(appearance.startSize, appearance.endSize, life)
                 * (0.75 + 0.5 * float(random >> 8u) * (1.0 / 16777216.0));

    // The centre into view space, where the camera's right is always +X and its up
    // +Y. Offsetting there makes a square that faces the screen; then project it.
    corner = corners[gl_VertexIndex];
    vec4 centre = frame.view * vec4(particle.positionAndAge.xyz, 1.0);
    centre.xy  += corner * (0.5 * size);
    gl_Position = frame.projection * centre;

    color   = mix(appearance.startColor, appearance.endColor, life);
    color.a *= fade;
}
```

**The transfer.** The order on the alive list can be another one in every frame (section 2).
So the same particle would have another size in every frame, and the fountain would flicker.

</details>

### A soft disc

The fragment shader makes a disc out of the square. In the middle it is as opaque as
`color.a` says, and at the rim it is 0, so nobody sees the corners:

```glsl
// Shaders/Particles/Particle.frag.glsl - a soft round dot, premultiplied.
#version 450

layout(location = 0) in  vec2 corner;
layout(location = 1) in  vec4 color;
layout(location = 0) out vec4 outColor;

void main()
{
    // 1 at the centre, 0 at the circle's edge and beyond: the quad's corners are
    // fully transparent, so no discard is needed.
    float falloff = max(1.0 - dot(corner, corner), 0.0);
    float alpha   = color.a * falloff * falloff;

    // Premultiplied: color already multiplied by its own alpha. The additive
    // pipeline (ONE, ONE) and the premultiplied one (ONE, ONE_MINUS_SRC_ALPHA)
    // both want exactly this.
    outColor = vec4(color.rgb * alpha, alpha);
}
```

It hands over the color *times* the opacity. That is the subject of the next part.

### Blending: additive or premultiplied, and why not plain alpha

When a disc is drawn over something that is there already, the graphics card mixes the two:

```text
result = source × srcFactor + destination × dstFactor
```

Let `c` be the disc's color, `a` its opacity, and `d` what is there.

**Work it out:** two discs lie on top of each other, a red one and a blue one. Does it
matter which of them is drawn first,

1. if they are sparks, which only *add* light: `c * a + d`?
2. if they are smoke, which covers what is behind it: `c * a + d * (1 - a)`?

<details>
<summary>Check your answers</summary>

1. No. A sum does not care about the order.
2. Yes. The one that is drawn last covers the other. With `a` = 1 you see only that one.

</details>

These are the modes that matter for particles:

| Mode | Factors (color) | Result | Order matters? |
| --- | --- | --- | --- |
| Alpha ("over") | `SRC_ALPHA`, `ONE_MINUS_SRC_ALPHA` | `c * a + d * (1 - a)` | Yes |
| Additive | `ONE`, `ONE` | `c * a + d` (the shader multiplied by `a`) | No |
| Premultiplied alpha | `ONE`, `ONE_MINUS_SRC_ALPHA` | `c * a + d * (1 - a)` | Yes |

**Work it out:** this fragment shader has multiplied by `a` already. Suppose that you draw
with "alpha" all the same. What comes out at the rim of a white disc (`c` = 1, `a` = 0.3) in
front of a white wall (`d` = 1)? What should come out?

<details>
<summary>Check your answer</summary>

0.3 · 0.3 + 1 · 0.7 = 0.79, and it should be 1. The disc gets a grey rim, because it was
multiplied by `a` twice. With `ONE` as the first factor it is 0.3 + 0.7 = 1.

</details>

So the third mode wants a color that is **premultiplied**. And one and the same shader
serves both modes of this demo. (It can do more. A pixel with a color and an opacity of 0
only adds light. So this mode can draw smoke and sparks in one go, and Chapter 55 does.)

`GraphicsPipeline.h` gets it:

```cpp
// Chapter 21 adds PremultipliedAlpha: the shader has already multiplied its color
// by its alpha, so the source factor is ONE.
enum class BlendMode { Opaque, Alpha, Additive, PremultipliedAlpha };
```

In `createGraphicsPipeline` two modes fitted into two lines with `?:`. Three do not. The
whole block becomes:

```cpp
    // result = source * srcFactor + destination * dstFactor, for color and alpha.
    if (desc.blend != BlendMode::Opaque)
    {
        blendAttachment.blendEnable         = VK_TRUE;
        blendAttachment.colorBlendOp        = VK_BLEND_OP_ADD;
        blendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        blendAttachment.alphaBlendOp        = VK_BLEND_OP_ADD;
        switch (desc.blend)
        {
        case BlendMode::Alpha:                // color * a + destination * (1 - a)
            blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
            blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
            break;
        case BlendMode::Additive:             // color + destination
            blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
            blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
            break;
        case BlendMode::PremultipliedAlpha:   // (color * a) + destination * (1 - a)
            blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
            blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
            blendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
            break;
        case BlendMode::Opaque:
            break;
        }
    }
```

**And the order?** For the second mode it would have to be from back to front. But the alive
list stands in the order in which the `atomicAdd`s came. The list `[old, young]` can be
`[young, old]` in the next frame. So discs that cover each other keep changing places, and
you see them pop. At checkpoint 11 you can make it happen. Only sorting helps, in every
frame and on the graphics card: [Chapter 55](55-Sorted-Smoke.md#1-glow-then-cover) builds that. Until then the fountain *adds*,
because there the order does not matter.

<details>
<summary>Without sorting</summary>

There is another way: change the blending so that no order is needed. [Weighted blended
transparency](https://jcgt.org/published/0002/02/09/paper-lowres.pdf#page=6) (McGuire and Bavoil, 2013) adds everything up in two more images and
divides at the end. It is only near the right result, and it is not built in this guide.

</details>

### Depth

**Work it out:** should the floor hide a particle that is behind it? Should a particle hide
another one that is drawn after it? So what do you give to `depthTest` and `depthWrite`? And
what would you see if the second one was wrong?

<details>
<summary>Check your answer</summary>

The floor should. So the test is on. A particle should not hide anything, for you can see
through it. If it wrote its depth, it would hide what comes later behind its *whole square*,
invisible corners and all. You would see square holes, and they would flicker, because the
order changes.

</details>

**Put it together:**

- Each mode gets a pipeline of its own. `m_drawPipelines[0]` adds, `[1]` is premultiplied. A
  loop makes both. For now they have the scene's number of samples.
- `RecordParticles` takes the one that `m_settings.blend` names, and hands over all of
  `ParticleAppearance`.
- **The colors in the settings are sRGB**, because a panel shows them that way. The shader
  wants light (Chapter 8, section 4). The opacity is a plain number.
- The small panel gets one more line, for the mode.

<details>
<summary>The two pipelines, the colors, and the line</summary>

In `CreateDrawPipelines`, in place of the pipeline "for now":

```cpp
    const BlendMode blends[] = { BlendMode::Additive, BlendMode::PremultipliedAlpha };
    for (size_t i = 0; i < m_drawPipelines.size(); ++i)
    {
        // Depth test on, depth write off: hidden by the ground, never hiding each other.
        const GraphicsPipelineDesc particles{
            .vertexShader   = "Particles/Particle.vert.spv",
            .fragmentShader = "Particles/Particle.frag.spv",
            .colorFormats   = { &m_formats.color, 1 },
            .depthFormat    = m_formats.depth,
            .depthTest      = true,
            .depthWrite     = false,
            .depthCompare   = VK_COMPARE_OP_LESS,
            .blend          = blends[i],
            .layout         = m_drawLayout,
            .samples        = m_formats.samples,   // for now
        };
        m_drawPipelines[i] = createGraphicsPipeline(m_vulkan.device, m_pipelineCache, particles);
        if (m_drawPipelines[i] == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating a particle pipeline failed.");
        }
    }
```

At file scope. (It is the function from `ColorSpace.h`, Chapter 11. If you would rather
include that, leave this one out and call `scene::srgbToLinear`.)

```cpp
// File scope, above the namespace block. Section 5: the swatches are sRGB, the
// shaders want linear (Chapter 08 section 4). Alpha is not encoded.
static float srgbToLinear(float value)
{
    return value <= 0.04045f ? value / 12.92f : std::pow((value + 0.055f) / 1.055f, 2.4f);
}
```

In `RecordParticles`, the pipeline:

```cpp
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_drawPipelines[m_settings.blend == 0 ? 0 : 1]);
```

and in place of the small `appearance`:

```cpp
    // ImGui's swatches are sRGB; the shader wants linear. Alpha is linear already.
    const float* start = m_settings.startColor;
    const float* end   = m_settings.endColor;
    const ParticleAppearance appearance{
        .startColor   = glm::vec4(srgbToLinear(start[0]), srgbToLinear(start[1]), srgbToLinear(start[2]), start[3]),
        .endColor     = glm::vec4(srgbToLinear(end[0]), srgbToLinear(end[1]), srgbToLinear(end[2]), end[3]),
        .startSize    = m_settings.startSize,
        .endSize      = m_settings.endSize,
        .aliveList    = m_currentList,   // RecordCompute flipped it to the list simulate filled
        .maxParticles = static_cast<uint32_t>(m_settings.maxParticles),
    };
```

In `drawParticlePanel`, after the three numbers:

```cpp
            ImGui::Combo("Blending", &settings.blend, "Additive\0Premultiplied alpha\0");
```

</details>

<a id="particles-fountain-checkpoint"></a>

### Checkpoint 9: the fountain

Build, and give it a few seconds.

![The Particles demo five seconds after start, from its starting camera: over a grey grid that runs back to a dark horizon, a narrow bright jet rises from one point at the centre and opens into a cone of pale yellow dots, and a wider skirt of orange dots lies on the floor around its base.](images/21-fountain-steady.jpg)

(Four samples and the ACES curve.) In the jet many young discs lie on top of each other.
Their light adds up, so it is nearly white. Further out each is alone, and orange. On the
floor lie the old ones, smaller, and fading.

- Choose "Premultiplied alpha". Each disc covers now what is behind it, and the jet is no
  brighter than a single disc. Go back to "Additive".
- Drag the camera below the floor. The fountain is hidden. Only the discs that lie on the
  floor still show a little: their lower halves really are below it.
- Go closer and farther away. The discs grow and shrink with everything else.

If you see nothing, although the numbers are right: does `RecordParticles` hand over the
colors and the sizes? Light with the color 0 adds nothing, and a disc of 0 m covers nothing.
If they are squares and not discs, `corner` does not reach the fragment shader.

<details>
<summary>The same fountain, one second after the start, without a tone curve</summary>

![The assembled reference's orange particle fountain rises from the grid and spreads into a wider plume.](images/reference-particles.png)

</details>

### A second rendering scope, after the scene pass

**Work it out:** choose 4 samples under "MSAA". The discs are drawn inside the scene pass,
so they are drawn with four samples, too. What does this cost? What is it good for?

<details>
<summary>Check your answer</summary>

Every disc is blended into four values for each pixel, and thousands of discs lie on top of
each other. That is four times the blending. And it is good for nothing. A soft disc has no
edge that could have steps.

</details>

So the particles get a pass of their own, behind the scene's. It draws into the image that
is left after the resolve, with one value for each pixel. (There is another reason: in
section 9 the discs look at the scene's depth, and for that it has to be finished.)

> **Jump:** until now a demo that draws has drawn everything between `beginScenePass` and
> `endScenePass`, and then handed the image back. Now a second rendering scope follows the
> first, and it loads what the first one has drawn. The scene's color and depth go from one
> scope to the next *inside of your `Record`*. So the barriers between them are yours, and
> so is the depth's way back.

<a id="ch21-second-scope"></a>

### Attempt CH21-second-scope: two barriers in, one out

`RecordParticles` becomes a whole pass, and `Record` calls it after `endScenePass` and
before `handBackSceneTarget`.

- It loads the scene's color, blends over it, and stores the result. It loads the depth,
  only tests against it, and leaves it as it is. For that there are the layout
  `VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL` and the store operation
  `VK_ATTACHMENT_STORE_OP_NONE`.
- Viewport and scissor have to be set again.
- The two pipelines have one sample now, whatever the scene has.
- **Two barriers come before it, and one after it.** Nothing orders two rendering scopes.
  Write these three answers down before you write the code:
  1. The color image. Who wrote it last? What does blending do with it?
  2. The depth image. Who wrote it last, at one sample, and who at four? (It stands at the
     declaration of `endScenePass`.) Who reads it now?
  3. The depth image once more, afterwards. In which layout does the next frame's scene pass
     want it? What must that pass wait for?

**Acceptance:** checkpoint 10.

**Transfer:** the third barrier ends in this frame, and the next frame's `beginScenePass`
begins with a barrier of its own on the same image. Neither knows of the other. Why are they
in the right order all the same?

<details>
<summary>Hint 1: blending is two things</summary>

It reads what is there, and it writes the result. Both happen at `COLOR_ATTACHMENT_OUTPUT`.

</details>

<details>
<summary>Hint 2: a resolve is a write, too</summary>

At one sample the depth tests have written the image. At four, the resolve has, and a
resolve writes at `COLOR_ATTACHMENT_OUTPUT` with `COLOR_ATTACHMENT_WRITE`, even a depth. The
barrier has to be right for both.

</details>

<details>
<summary>Hint 3: after a read</summary>

Whoever writes after somebody has read only has to wait. There is nothing to make visible,
so the first access is `NONE`.

</details>

<details>
<summary>Worked solution: <code>RecordParticles</code>, whole</summary>

| Barrier | What came before | What comes after | Layout |
| --- | --- | --- | --- |
| Color, before | `COLOR_ATTACHMENT_OUTPUT`, `COLOR_ATTACHMENT_WRITE` | `COLOR_ATTACHMENT_OUTPUT`, attachment read and write | `COLOR_ATTACHMENT_OPTIMAL`, as it is |
| Depth, before | both fragment tests and `COLOR_ATTACHMENT_OUTPUT`, depth and color attachment write | both fragment tests, depth attachment read | `DEPTH_ATTACHMENT_OPTIMAL` to `DEPTH_READ_ONLY_OPTIMAL` |
| Depth, after | both fragment tests, `NONE` | both fragment tests, depth attachment read and write | back again |

The first one changes no layout, and is needed all the same. (The layer does not notice when
it is missing: Chapter 20, section 5.)

```cpp
void ParticlesDemo::RecordParticles(VkCommandBuffer commandBuffer, const RecordContext& frame)
{
    const SceneTargets& targets = frame.targets;

    // The scene pass left color in COLOR_ATTACHMENT_OPTIMAL and depth in
    // DEPTH_ATTACHMENT_OPTIMAL (Chapter 10). Blending reads and writes the color;
    // the depth test only reads the depth, so it moves to the read-only layout.
    transitionImage(commandBuffer, targets.colorImage,
                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                    VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    // Last written by the depth test at 1x, by the resolve at Nx (Chapter 18):
    // the source names both.
    transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT
                        | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);

    // Load what the scene drew and blend over it. The depth is loaded and never
    // stored: STORE_OP_NONE says this pass leaves it exactly as it found it.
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
        .imageLayout = VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL,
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

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_drawPipelines[m_settings.blend == 0 ? 0 : 1]);
    m_frameBindings.BindFrameSet(commandBuffer, m_drawLayout, frame.frameIndex);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_drawLayout,
                            1, 1, &m_set, 0, nullptr);

    // ImGui's swatches are sRGB; the shader wants linear. Alpha is linear already.
    const float* start = m_settings.startColor;
    const float* end   = m_settings.endColor;
    const ParticleAppearance appearance{
        .startColor   = glm::vec4(srgbToLinear(start[0]), srgbToLinear(start[1]), srgbToLinear(start[2]), start[3]),
        .endColor     = glm::vec4(srgbToLinear(end[0]), srgbToLinear(end[1]), srgbToLinear(end[2]), end[3]),
        .startSize    = m_settings.startSize,
        .endSize      = m_settings.endSize,
        .aliveList    = m_currentList,   // RecordCompute flipped it to the list simulate filled
        .maxParticles = static_cast<uint32_t>(m_settings.maxParticles),
    };
    vkCmdPushConstants(commandBuffer, m_drawLayout, VK_SHADER_STAGE_VERTEX_BIT,
                       0, sizeof(appearance), &appearance);

    // One draw; the GPU wrote how many instances it has.
    vkCmdDrawIndirect(commandBuffer, m_indirect.buffer, offsetof(ParticleIndirect, draw), 1,
                      sizeof(VkDrawIndirectCommand));

    vkCmdEndRendering(commandBuffer);

    // The depth's return trip (Chapter 10 section 9): back to the layout the next
    // frame's scene pass expects, after this pass's depth tests have read it.
    transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);
}
```

In `CreateDrawPipelines` the line with `.samples` goes, the one for the particles, and in
`Record` the call moves:

```cpp
    // 5. Section 5: the particles, blended over it, then the scene goes back to the engine.
    RecordParticles(commandBuffer, frame);
```

**The transfer.** Because one begins where the other ends. The third barrier makes the
fragment tests wait. The one in `beginScenePass` waits for the fragment tests, among others.
So its change of layout comes after yours. Two barriers that fit together like this form a
**chain**:

![The single-sample depth image from frame N to frame N+1 at 4x: the scene pass's resolve writes it, RecordParticles' depth tests read it, and its hand-back barrier's destination is the early and late fragment tests. That chains into frame N+1's beginScenePass barrier, whose source names the same fragment-test stages and COLOR_ATTACHMENT_OUTPUT.](images/depth-hand-back-chain.svg)

</details>

### Checkpoint 10: the same picture

Build. The fountain is the same, at one sample and at four, and it is still hidden from
below. Resize the window, change the number of samples, choose another demo and come back.
Validation stays silent.

If the floor is gone and only the fountain is left, the pass clears its color and does not
load it. If the discs shine through the floor, the pass has no depth attachment.

---

## 6. The frame

This is what one frame does now:

![One frame of the particles: begin, emit, simulate and end run in compute with a barrier after each, begin sizing the emit and simulate dispatches and end writing the draw's arguments. Then the counters are copied out, the scene pass draws the ground, and the particle pass draws with one indirect draw.](images/one-frame-of-the-particles.svg)

And this is `Record`, from top to bottom:

```cpp
InitializationResult ParticlesDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    const uint32_t        frameIndex    = frame.frameIndex;

    // 1. What this slot copied and timed last time.
    ReadResults(frameIndex);

    // 2. The camera, into this slot's frame buffer (Chapter 10 section 7).
    const VkExtent2D extent = frame.targets.extent;
    const float      aspect = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    const shared::FrameData frameData = makeFrameData(
        scene::viewMatrix(m_cameraTransform.Matrix()), m_camera.Projection(aspect),
        m_cameraTransform.translation, m_time, m_deltaTime);
    if (auto result = m_frameBindings.WriteFrameData(frameIndex, frameData); !result) { return result; }

    // 3. Sections 3 and 4: emit, simulate, and the draw's arguments, all on the GPU.
    RecordCompute(commandBuffer, frameIndex);

    // 4. The opaque scene: the ground, in the standard scene pass.
    const VkClearColorValue clearColor{ { 0.01f, 0.012f, 0.02f, 1.0f } };
    beginScenePass(commandBuffer, frame.targets, &clearColor);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_groundPipeline);
    m_frameBindings.BindFrameSet(commandBuffer, m_groundLayout, frameIndex);
    const GroundParameters ground{ .height = 0.0f, .halfSize = 20.0f };
    vkCmdPushConstants(commandBuffer, m_groundLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(ground), &ground);
    vkCmdDraw(commandBuffer, 6, 1, 0, 0);
    endScenePass(commandBuffer);

    // 5. Section 5: the particles, blended over it, then the scene goes back to the engine.
    RecordParticles(commandBuffer, frame);

    handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

**Work it out:**

1. Could `RecordCompute` stand between `beginScenePass` and `endScenePass`? Could it stand
   after the particles?
2. The submit waits for an image of the swapchain only at the stage
   `COLOR_ATTACHMENT_OUTPUT` (Chapter 4, section 4). How much of this frame can be done
   while the last picture is still on the screen?

<details>
<summary>Check your answers</summary>

1. Not in between: a dispatch inside of a rendering scope is an error (Chapter 20, section
   1). After the particles it could, if the barriers were changed to fit. Then you would
   always see the particles of the last frame.
2. All that is computed, both vertex shaders, and of the floor everything up to its color.
   The whole simulation can be over before the new picture has a place to go to.

</details>

### Four checks

In the next section a panel changes the settings. Most wrong numbers only make an ugly
fountain. **Work it out:** which one can do real harm?

<details>
<summary>Check your answer</summary>

`maxParticles`. With a number above 2²⁰ the reset writes past the end of the lists. With 0
it gets no workgroups at all, and nobody ever sets the counters. (A rate that is no number
at all does harm, too: nobody can say what `static_cast<uint32_t>` makes of it.)

</details>

**Write it:** at its very top, before it reads or records anything, `Record` returns a
failure with a message

- if the rate or the time step is not a finite number, or is below 0,
- if `m_emitCarry` is not a finite number from 0 up to 1, without the 1,
- if the pool has fewer than 1 or more than `PARTICLE_CAPACITY` slots.

<details>
<summary>The four checks</summary>

```cpp
    if (!std::isfinite(m_settings.emitRate) || m_settings.emitRate < 0.0f)
    {
        return InitializationResult::failure("Particle emission rate must be finite and nonnegative.");
    }
    if (!std::isfinite(m_deltaTime) || m_deltaTime < 0.0f)
    {
        return InitializationResult::failure("Particle time step must be finite and nonnegative.");
    }
    if (!std::isfinite(m_emitCarry) || m_emitCarry < 0.0 || m_emitCarry >= 1.0)
    {
        return InitializationResult::failure("Particle emission carry must be finite and in [0,1).");
    }
    if (m_settings.maxParticles < 1 || m_settings.maxParticles > static_cast<int>(PARTICLE_CAPACITY))
    {
        return InitializationResult::failure("Particle pool size must be in [1,PARTICLE_CAPACITY].");
    }
```

</details>

---

<a id="particles-numbers"></a>

# Part 3 — Settings, time, and an exercise (sections 7–9)

## 7. The panel, and the numbers that come back

The settings are there since section 3. Now you can turn them while the fountain runs. There
are too many to show all at once. So the numbers stay in view, and each group of settings
folds away under a bar (`ImGui::CollapsingHeader`), which is closed until you click it.

This is `drawParticlePanel`, in place of the small one. It returns true when the pool has to
begin anew:

```cpp
// Section 7. Edits the settings and shows what came back from the GPU. True when
// the pool must be reset.
static bool drawParticlePanel(ParticleSettings& settings, const ParticleCounters& counters, uint32_t drawnList)
{
    bool reset = false;
    if (debug_panels::beginDemoPanel("Particles", debug_panels::DemoPanelSlot::BelowCamera))
    {
        // Little's law: at equilibrium, alive = rate x average lifetime.
        const float expected = std::min(settings.emitRate * settings.lifetime,
                                        static_cast<float>(settings.maxParticles));
        ImGui::Text("Alive     %u  (expected about %.0f)", counters.aliveCount[drawnList], expected);
        ImGui::Text("Free      %u", counters.deadCount);
        ImGui::Text("Emitted   %u this frame", counters.emitCount);
        ImGui::TextDisabled("Read back %u frames late, without waiting.", FRAMES_IN_FLIGHT);

        // The counts stay in view; each group of controls folds away under its name (Chapter 09 section 6).
        if (ImGui::CollapsingHeader("Emitter"))
        {
            debug_panels::sliderFloat("Rate (per s)", &settings.emitRate, 0.0f, 100000.0f, "%.0f",
                                      ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
            debug_panels::sliderFloat("Speed (m/s)", &settings.speed, 0.0f, 30.0f);
            debug_panels::sliderFloat("Speed variation", &settings.speedVariation, 0.0f, 1.0f);
            debug_panels::sliderFloat("Spread (deg)", &settings.spreadDegrees, 0.0f, 90.0f);
            debug_panels::sliderFloat("Lifetime (s)", &settings.lifetime, 0.1f, 10.0f);
            debug_panels::sliderFloat("Lifetime variation", &settings.lifetimeVariation, 0.0f, 1.0f);
        }

        if (ImGui::CollapsingHeader("Forces"))
        {
            debug_panels::sliderFloat("Gravity (m/s2)", &settings.gravity, -5.0f, 20.0f);
            debug_panels::sliderFloat("Drag (per s)", &settings.drag, 0.0f, 5.0f);
            debug_panels::sliderFloat("Restitution", &settings.restitution, 0.0f, 1.0f);
            debug_panels::sliderFloat("Friction", &settings.friction, 0.0f, 1.0f);
        }

        if (ImGui::CollapsingHeader("Look"))
        {
            debug_panels::colorEdit4("Start color", settings.startColor);
            debug_panels::colorEdit4("End color", settings.endColor);
            debug_panels::sliderFloat("Start size (m)", &settings.startSize, 0.005f, 1.0f, "%.3f", ImGuiSliderFlags_Logarithmic);
            debug_panels::sliderFloat("End size (m)", &settings.endSize, 0.005f, 1.0f, "%.3f", ImGuiSliderFlags_Logarithmic);
            ImGui::Combo("Blending", &settings.blend, "Additive\0Premultiplied alpha\0");
        }

        if (ImGui::CollapsingHeader("Pool"))
        {
            // AlwaysClamp: the shaders index every pool buffer with this, so even a value typed with
            // Ctrl+click must stay within PARTICLE_CAPACITY, and at least 1 for the reset (section 2).
            reset |= ImGui::SliderInt("Max particles", &settings.maxParticles, 1024, 1 << 20, "%d",
                                      ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
            ImGui::Checkbox("Paused", &settings.paused);
            reset |= ImGui::Button("Reset");
        }
    }
    ImGui::End();
    return reset;
}
```

**Work it out:** there is a box "Paused". Should `Record` leave out the passes then, or
should the time step be 0?

<details>
<summary>Check your answer</summary>

With a time step of 0 nobody is born, nobody gets older and nobody moves, and all the rest
goes on as always: the draw, and the numbers. Without the passes there would be a second way
through `Record`, which could be wrong in ways of its own.

</details>

So `Update` ends like this, in place of the call and of the two lines for the time:

```cpp
    m_resetRequested |= drawParticlePanel(m_settings, m_latest, m_latestList);

    m_time      = input.elapsedSeconds;
    m_deltaTime = m_settings.paused ? 0.0f : input.deltaSeconds;   // paused: time stands still
```

### What the numbers should say

At checkpoint 7 you knew that `Alive` would stop at 12,000. There is a rule behind it, and
the panel shows now what it says: *how many are there* is *how many come in each second*,
times *how long each stays*. It is called **Little's law**. It holds for particles, and for
the people in a shop.

**Work it out:**

1. A rate of 20,000 and a lifetime of 5 seconds. How many are alive? And what does the panel
   say when the pool has 65,536 slots?
2. With the first settings `Alive` is not 12,000 on average but about 30 less, at 60 frames
   a second. Where are they? A particle has the age of one frame when it is counted for the
   first time, and it dies in the first frame in which its age has reached its lifetime.

<details>
<summary>Check your answers</summary>

1. 100,000. But the pool is full before that. `Alive` stays a little below 65,536. `Free` is
   what has died in this frame, and `Emitted` is what died in the frame before.
2. It is counted at the age of one frame, two frames and so on, as long as that is less than
   its lifetime. On average that is half a frame less than it lives: 4,000 · (3 − 1/120) =
   11,967. With fewer frames in a second there are more missing.

</details>

### Checkpoint 11: everything can be turned

Build. **Predict** each of these before you do it:

1. "Max particles" at 4,096.
2. A rate of 30. (Ctrl and a click let you type it.)
3. A gravity below 0.
4. "Paused".
5. "Premultiplied alpha", both sizes at 0.6 m, and for the end a blue that is not
   transparent. Turn the camera slowly. Then the same with "Additive".

<details>
<summary>What you see</summary>

1. The pool begins anew. After a few seconds `Alive` stays a little below 4,096, and `Free`
   and `Emitted` are a few dozen at most. The fountain is thin, because only as many are
   born as have died.
2. One particle after the other, 30 in a second. Without what `m_emitCarry` keeps there
   would be none.
3. They fly up, and never come down again. After three seconds they are gone.
4. Everything stands still, and you can walk round it. `Emitted` is 0.
5. Where orange and blue discs overlap, now the one covers the other and now the other way
   round, whichever is nearer. They pop from frame to frame, even with "Paused", when
   nothing moves. It is the order on the list. With "Additive" nothing pops.

</details>

---

<a id="8-what-each-pass-costs"></a>

## 8. GPU timing with timestamps

What takes longer, to move a million particles or to draw them? The CPU's clock cannot say.
The CPU only records, and the graphics card works later. So the graphics card has to look at
its own clock.

### What a timestamp measures

`vkCmdWriteTimestamp2` writes down the time when everything that came before it on the queue
is done, the last frame included. It writes into a **query pool**, a row of places for such
results. With one stamp before a pass and one behind it, the difference is what the pass
took. Nearly.

**Work it out:** pass A is done at 100. A barrier lets pass B begin then, and it runs until
110. The stamp between A and B waits until A is done. But nobody waits for the *stamp*. It
is written at 109, and the one behind B at 111. What does the difference say, and how long
did B take?

<details>
<summary>Check your answer</summary>

It says 2, and B took 10. A stamp waits for what is before it, and nothing that comes after
it waits for the stamp. So passes may overlap with the stamps, and with each other.

</details>

So such a time is **no exact cost of one pass**, and the times do not have to add up. They
are good for comparing. If one of them grows when you change something, look there.
(`ALL_COMMANDS` is the stage that makes a stamp wait for everything. [Its exact rules](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdWriteTimestamp2.html))

### From ticks to milliseconds

The clock counts **ticks**. How long one is differs from one graphics card to the next:
`timestampPeriod`, in the device's limits, is its length in nanoseconds. And not all 64 bits
of a stamp have to count. `timestampValidBits` says how many do: 36 to 64, or 0 if there is
no clock. When the clock has reached its end, it begins again at 0.

**Work it out:** take a clock with 8 bits. A pass begins at 250 and ends at 4. How many
ticks did it take? What does `4 - 250` give in C++, in `uint64_t`? And what do you have to
do with that?

<details>
<summary>Check your answer</summary>

10 ticks: 5 up to 255, one more to 0, and 4. `4 - 250` is 2⁶⁴ − 246, a huge number. But its
lowest 8 bits are 10. So subtract, and then keep only the bits that count: `& 0xFF`. With 36
bits it is the same, as long as the pass takes less than one whole round. If a tick is a
nanosecond, that is 69 seconds.

</details>

### Six places for each frame

Each frame in flight gets six places in the query pool, as it has a readback buffer of its
own. Two rules:

- **Before a place is written again, it has to be reset**, by `vkCmdResetQueryPool`, outside
  of a rendering scope.
- **The results are read when the frame's turn comes again.** Then the fence has been waited
  for, and the results are there. (`VK_QUERY_RESULT_WAIT_BIT` would make the CPU wait for
  the graphics card, and that would spoil what you want to measure.)

The class gets the times, above it, and what is needed to take them:

```cpp
// GPU timestamp intervals, named for the commands between markers; not exclusive pass costs (section 8).
struct ParticleTimings
{
    float emit     = 0.0f;   // optional reset + begin + emit
    float simulate = 0.0f;
    float end      = 0.0f;   // end + the counter readback copy
    float ground   = 0.0f;   // the scene pass
    float draw     = 0.0f;   // the particles
};
```

```cpp
// private: functions
InitializationResult CreateTimestamps();
void WriteTimestamp(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t which);

// private: a constant
static constexpr uint32_t TIMESTAMP_COUNT   = 6;   // per frame in flight

// private: a GPU object, and what it takes to read it
VkQueryPool                                          m_queryPool       = VK_NULL_HANDLE;
double                                               m_timestampPeriod = 0.0;   // nanoseconds per tick
uint64_t                                             m_timestampMask   = 0;
std::array<bool, vulkan_graphics::FRAMES_IN_FLIGHT>  m_timestampsPending{};

// private: CPU state
ParticleTimings       m_timings;
```

How many bits count depends on the *family* of queues (Chapter 2). The demo does not know
which one the renderer took, only that it can draw. So it takes the smallest number among
all that can. At file scope:

```cpp
// File scope, above the namespace block. Section 8: the fewest valid timestamp bits of any
// queue family that can draw - one of them is the family recording the frame.
static uint32_t timestampValidBits(VkPhysicalDevice physicalDevice)
{
    uint32_t familyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &familyCount, nullptr);
    std::vector<VkQueueFamilyProperties> families(familyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &familyCount, families.data());

    uint32_t bits = 64;
    for (const VkQueueFamilyProperties& family : families)
    {
        if ((family.queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0)
        {
            bits = std::min(bits, family.timestampValidBits);
        }
    }
    return bits;
}
```

**Write two functions:**

- `CreateTimestamps`, which `Setup` calls last: the period, the mask with a 1 for each bit
  that counts, and a query pool of the type `VK_QUERY_TYPE_TIMESTAMP` with `TIMESTAMP_COUNT`
  places for each frame in flight. If no bit counts, it makes no pool and still succeeds,
  and the demo runs without times.
- `WriteTimestamp` writes stamp number `which` into this frame's part of the pool, at
  `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT`. Without a pool it does nothing.

<details>
<summary><code>CreateTimestamps</code> and <code>WriteTimestamp</code></summary>

```cpp
InitializationResult ParticlesDemo::CreateTimestamps()
{
    // The period turns ticks into nanoseconds, and the valid bits give the mask.
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(m_vulkan.physicalDevice, &properties);
    m_timestampPeriod = static_cast<double>(properties.limits.timestampPeriod);

    const uint32_t validBits = timestampValidBits(m_vulkan.physicalDevice);
    if (validBits == 0)
    {
        return InitializationResult::success();   // no timestamps here: the panel just omits the timings
    }
    m_timestampMask = validBits >= 64 ? ~0ull : (1ull << validBits) - 1ull;

    const VkQueryPoolCreateInfo queryPoolInfo{
        .sType      = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
        .queryType  = VK_QUERY_TYPE_TIMESTAMP,
        .queryCount = TIMESTAMP_COUNT * FRAMES_IN_FLIGHT,
    };
    VkQueryPool createdQueryPool = VK_NULL_HANDLE;
    if (vkCreateQueryPool(m_vulkan.device, &queryPoolInfo, nullptr, &createdQueryPool) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateQueryPool failed for the particle timings.");
    }
    m_queryPool = createdQueryPool;
    return InitializationResult::success();
}
```

```cpp
void ParticlesDemo::WriteTimestamp(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t which)
{
    if (m_queryPool == VK_NULL_HANDLE) { return; }
    // ALL_COMMANDS: written once everything recorded before it has finished.
    vkCmdWriteTimestamp2(commandBuffer, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, m_queryPool,
                         frameIndex * TIMESTAMP_COUNT + which);
}
```

In `Setup`, before the comment on the garbage, and beside `m_readbackPending`:

```cpp
    if (auto result = CreateTimestamps(); !result)       { return result; }   // section 8
```

```cpp
    m_timestampsPending.fill(false);
```

In `Teardown`, as its first call, and among the handles at its end:

```cpp
    vkDestroyQueryPool(m_vulkan.device, m_queryPool, nullptr);
```

```cpp
    m_queryPool      = VK_NULL_HANDLE;
```

</details>

**Now put the six stamps where they belong:** number 0 before all passes, 1 behind the
births, 2 behind simulate, 3 behind the copy of the counters, 4 behind the scene pass, and 5
behind the particles. Before number 0 the six places of this frame are reset. Behind number
5 a note in `m_timestampsPending` says that something is on its way.

<details>
<summary>Where they stand</summary>

In `Record`, after the camera and before `RecordCompute`:

```cpp
    if (m_queryPool != VK_NULL_HANDLE)
    {
        vkCmdResetQueryPool(commandBuffer, m_queryPool, frameIndex * TIMESTAMP_COUNT, TIMESTAMP_COUNT);
    }
    WriteTimestamp(commandBuffer, frameIndex, 0);
```

behind `RecordCompute`:

```cpp
    WriteTimestamp(commandBuffer, frameIndex, 3);
```

behind `endScenePass`:

```cpp
    WriteTimestamp(commandBuffer, frameIndex, 4);
```

and behind `RecordParticles`:

```cpp
    WriteTimestamp(commandBuffer, frameIndex, 5);
    m_timestampsPending[frameIndex] = m_queryPool != VK_NULL_HANDLE;
```

In `RecordCompute`, behind the barrier after the births, and behind the one after simulate:

```cpp
    WriteTimestamp(commandBuffer, frameIndex, 1);
```

```cpp
    WriteTimestamp(commandBuffer, frameIndex, 2);
```

</details>

<a id="ch21-ticks"></a>

### Attempt CH21-ticks: a clock that begins again at 0

`ReadResults` gets a second half, with a gap:

```cpp
    if (m_timestampsPending[frameIndex])
    {
        uint64_t ticks[TIMESTAMP_COUNT]{};
        if (vkGetQueryPoolResults(m_vulkan.device, m_queryPool, frameIndex * TIMESTAMP_COUNT, TIMESTAMP_COUNT,
                                  sizeof(ticks), ticks, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT) == VK_SUCCESS)
        {
            // Attempt CH21-ticks goes here: `milliseconds(from, to)`.
            m_timings = ParticleTimings{
                .emit     = milliseconds(0, 1),
                .simulate = milliseconds(1, 2),
                .end      = milliseconds(2, 3),
                .ground   = milliseconds(3, 4),
                .draw     = milliseconds(4, 5),
            };
        }
        m_timestampsPending[frameIndex] = false;
    }
```

Write `milliseconds(from, to)`, a lambda that gives the time from stamp `from` to stamp `to`
as a `float`. `m_timestampMask` has a 1 for every bit that counts, and `m_timestampPeriod`
is nanoseconds for each tick.

**Acceptance:** on paper: with a period of 10 a difference of 120,000 ticks is 1.2 ms. With
a mask of `0xFF` the stamps 250 and 4 are 10 ticks apart. In the program: checkpoint 12.

**Transfer:** `CreateTimestamps` makes the mask with `(1ull << validBits) - 1`, but not for
64 bits. Why not?

<details>
<summary>Hint 1: the order</summary>

First subtract, then mask. The other way round it goes wrong when the clock has begun anew
in between.

</details>

<details>
<summary>Hint 2: numbers with a fraction</summary>

A period may be something like 52.08. So multiply in `double`, and only the result becomes a
`float`.

</details>

<details>
<summary>Hint 3: from nano to milli</summary>

A million nanoseconds are one millisecond.

</details>

<details>
<summary>Worked solution: <code>milliseconds</code></summary>

```cpp
            // Unsigned subtraction, then the mask: correct across one wrap-around.
            const auto milliseconds = [&](uint32_t from, uint32_t to) {
                return static_cast<float>(static_cast<double>((ticks[to] - ticks[from]) & m_timestampMask)
                                          * m_timestampPeriod * 1e-6);
            };
```

**The transfer.** To shift a 64-bit number by 64 places is not defined in C++. What comes
out may be anything, 0 for example. So all ones are written down at once: `~0ull`.

</details>

### Five times on the panel

`drawParticlePanel` gets two more parameters, `const ParticleTimings& timings, bool timed`,
and these lines behind the counts. `Update` hands over `m_timings`, and whether there is a
query pool:

```cpp
        if (timed)
        {
            ImGui::Text("GPU ms intervals: begin/emit %.3f  simulate %.3f", timings.emit, timings.simulate);
            ImGui::Text("  end/copy %.3f  scene %.3f  particles %.3f", timings.end, timings.ground, timings.draw);
        }
```

```cpp
    m_resetRequested |= drawParticlePanel(m_settings, m_latest, m_latestList, m_timings,
                                          m_queryPool != VK_NULL_HANDLE);
```

### What the numbers show

| On the panel | Between the stamps | What was recorded there |
| --- | --- | --- |
| begin/emit | 0 and 1 | the return trip, a reset if there was one, begin, the births |
| simulate | 1 and 2 | simulate, and the barrier behind it |
| end/copy | 2 and 3 | end, and the copy of the counters |
| scene | 3 and 4 | the scene pass: here the floor, and from Chapter 23 on the sky as well |
| particles | 4 and 5 | the particles' pass with its barriers |

The first one can come out too small. Stamp 0 waits until the last frame is over, and begin
waits only for that frame's vertex shaders and its copy. So begin may be done before the
stamp is written.

### Checkpoint 12: which takes longer?

**Predict:** a million particles. What takes longer, simulate or particles? And what happens
to these two when each disc gets twice as large?

Build. Then set "Max particles" and "Rate" to their ends and "Lifetime" to 10 s, and wait
fifteen seconds.

<details>
<summary>What you see</summary>

Particles. A particle is moved once, but it is drawn into many pixels, and most of them lie
on top of others. With an RTX 4060 Laptop at 1280 × 720 it was 3.5 ms for drawing and 1.0 ms
for simulate, with a Radeon 890M 7.2 and 4.0. (In a Release build, with about 975,000
alive.)

With larger discs it is the drawing that takes longer. Simulate does not know how large they are.

</details>

A time that you want to rely on needs a Release build, and the same window and the same
settings before and after. It also needs a present mode that does not wait for the screen. In
the window "Frame" choose `VK_PRESENT_MODE_IMMEDIATE_KHR`, or else
`VK_PRESENT_MODE_MAILBOX_KHR`. A graphics card that waits most of the time slows itself down,
and then all times are too long.

---

## 9. Exercise: soft particles

This section is for you if you want more, or if you want to go on to Chapter 54, which builds on it.

Set both sizes to 0.5 m, and go down to the floor. Each disc that touches it ends in a hard,
straight line. The depth test knows only yes and no. **Soft particles** fade out when they
come close to what stands behind them. So the fragment shader has to know how far that is
away.

**Work it out:** the scene's depth is in an image, and the fragment's own depth is in
`gl_FragCoord.z`. Would it do to subtract one from the other? With a near plane at 0.1 m
Chapter 10's projection makes a depth of about 1 − 0.1 / *distance*. How much is a gap of 25
cm, in depth, one metre in front of you? And ten metres?

<details>
<summary>Check your answer</summary>

1 / 1 − 1 / 1.25 is 0.2, so 0.02 in depth. And 1 / 10 − 1 / 10.25 is 0.0024, so 0.00024. The
same gap is eighty times smaller. The disc would fade in another way from every distance. So
both depths have to become metres again before you subtract them.

</details>

Chapter 10's projection gives the depth `(P[2][2] * z + P[3][2]) / -z`. If you solve this
for the distance, which is `-z`, you get

$$
\text{distance} = \frac{P_{32}}{\text{depth} + P_{22}}
$$

<a id="ch21-soft-particles"></a>

### Attempt CH21-soft-particles: no line at the floor

Give the draw one more setting, `softDistance`, in metres. 0 means off, and then the picture
must be exactly the old one.

- The fade multiplies the opacity. It is 0 where particle and scene are equally far away,
  one half where the gap is half of `softDistance`, and 1 from `softDistance` on. Where
  nothing stands behind the particle, the depth is 1, and it stays as it is.
- The shader is a copy, `Shaders/Particles/ParticleSoft.frag.glsl`. Chapter 31's spray goes
  on using the old one.
- It needs three things: the projection (set 0 has it), the depth image as a `sampler2D` at
  binding 5 of the particles' set, and `softDistance`. That comes as a push constant for the
  fragment stage. It lies behind the 48 bytes that the vertex stage reads:
  `layout(offset = 48)`.
- `texelFetch(sceneDepth, ivec2(gl_FragCoord.xy), 0).r` is what the scene has at this very pixel.
- Before you write any code, answer two questions. The depth image is a new one after every
  change of the window's size: where is the descriptor written? And which two barriers get a
  new reader?

**Acceptance:** checkpoint 13.

**Transfer:** you double `softDistance`, and the gap stays the same. What happens to the
opacity, and what to the color that the shader hands over?

<details>
<summary>Hint 1: through the whole demo</summary>

A setting, a slider, a binding with a sampler, a second range in the layout, a second
`vkCmdPushConstants`, another shader in the pipelines. Follow the number from the panel to
the shader, and the image from the engine to the shader.

</details>

<details>
<summary>Hint 2: a place where the device is idle</summary>

`Resize` is called after each `Setup` and after each new swapchain, and it gets the images.
Chapter 20's display wrote its descriptor there.

</details>

<details>
<summary>Hint 3: the same image, read by two</summary>

In the particles' pass the depth test reads the depth, and now the fragment shader reads it,
too. `DEPTH_READ_ONLY_OPTIMAL` allows both at once. The barrier before the pass has to name
the second reader, and the one behind the pass has to wait for it.

</details>

<details>
<summary>Worked solution: a fade at the end of the shader, and the way to it</summary>

```glsl
// Shaders/Particles/ParticleSoft.frag.glsl - Particle.frag, and it fades where the particle
// comes close to what stands behind it.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "FrameBlock.glsl"      // set 0: frame.projection

layout(set = 1, binding = 5) uniform sampler2D sceneDepth;
layout(push_constant) uniform SoftAppearance
{
    layout(offset = 48) float softDistance;   // behind ParticleAppearance, which the vertex shader reads
};

layout(location = 0) in  vec2 corner;
layout(location = 1) in  vec4 color;
layout(location = 0) out vec4 outColor;

// Metres in front of the camera, from a depth of 0 to 1: the projection's depth row run backwards.
float viewDistance(float depth)
{
    return frame.projection[3][2] / (depth + frame.projection[2][2]);
}

void main()
{
    float falloff = max(1.0 - dot(corner, corner), 0.0);
    float alpha   = color.a * falloff * falloff;
    if (softDistance > 0.0)
    {
        float depth = texelFetch(sceneDepth, ivec2(gl_FragCoord.xy), 0).r;
        if (depth < 1.0)   // 1 is what the pass cleared to: nothing stands there
        {
            float gap = viewDistance(depth) - viewDistance(gl_FragCoord.z);
            alpha *= clamp(gap / softDistance, 0.0, 1.0);
        }
    }
    outColor = vec4(color.rgb * alpha, alpha);
}
```

`ParticleSettings` gets `float softDistance = 0.0f;` behind `endSize`, and "Look" a slider:

```cpp
            debug_panels::sliderFloat("Soft intersection (m)", &settings.softDistance, 0.0f, 1.0f, "%.2f",
                                      ImGuiSliderFlags_AlwaysClamp);
```

`CreateDescriptors` gets a sixth binding, and at its end a sampler. The new member is
`VkSampler m_depthSampler = VK_NULL_HANDLE;`:

```cpp
        { .binding = 5, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,   // the scene's depth
          .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT },
```

```cpp
    // texelFetch takes no notice of the filter, but a combined image sampler needs a sampler.
    const VkSamplerCreateInfo samplerInfo{
        .sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter    = VK_FILTER_NEAREST,
        .minFilter    = VK_FILTER_NEAREST,
        .mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
    };
    VkSampler createdDepthSampler = VK_NULL_HANDLE;
    if (vkCreateSampler(m_vulkan.device, &samplerInfo, nullptr, &createdDepthSampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("Creating the particles' depth sampler failed.");
    }
    m_depthSampler = createdDepthSampler;
```

`Resize` has something to do at last:

```cpp
// The depth image is the engine's, and new after every change of the window's size.
InitializationResult ParticlesDemo::Resize(const SceneTargets& targets)
{
    const VkDescriptorImageInfo depthInfo{
        .sampler     = m_depthSampler,
        .imageView   = targets.depthView,
        .imageLayout = VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL,
    };
    const VkWriteDescriptorSet write{
        .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet          = m_set,
        .dstBinding      = 5,
        .descriptorCount = 1,
        .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .pImageInfo      = &depthInfo,
    };
    vkUpdateDescriptorSets(m_vulkan.device, 1, &write, 0, nullptr);
    return InitializationResult::success();
}
```

In `CreateDrawPipelines` the one range becomes two, and both pipelines take
`"Particles/ParticleSoft.frag.spv"`:

```cpp
    const VkPushConstantRange drawRanges[] = {
        { VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(ParticleAppearance) },
        { VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(ParticleAppearance), sizeof(float) },
    };
    const VkPipelineLayoutCreateInfo drawLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 2,
        .pSetLayouts            = drawSetLayouts,
        .pushConstantRangeCount = 2,
        .pPushConstantRanges    = drawRanges,
    };
```

In `RecordParticles`, behind the first `vkCmdPushConstants`:

```cpp
    vkCmdPushConstants(commandBuffer, m_drawLayout, VK_SHADER_STAGE_FRAGMENT_BIT,
                       sizeof(appearance), sizeof(float), &m_settings.softDistance);
```

In the depth's barrier before the pass, the second half:

```cpp
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT
                        | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
```

and in the one behind the pass, the first half:

```cpp
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT
                        | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                    VK_ACCESS_2_NONE,
```

`Teardown` destroys the sampler behind the descriptor pool, with `vkDestroySampler`, and
sets it to `VK_NULL_HANDLE` with the others.

**The transfer.** Both become half of what they were, as long as the gap is smaller than the
old `softDistance`. The color is multiplied by the opacity, so it goes with it.

</details>

### Checkpoint 13: they melt into the floor

Run `GenerateProjects.bat`, and build. With "Soft intersection" at 0 everything is as
before, and the hard lines are there. At 0.25 m they are gone, and the discs melt into the
floor. Try it with one sample and with four, resize the window, choose another demo and come
back. Validation is silent.

(The finished engine of this guide has this shader. There
`--demo Particles --soft-distance 0.25` starts with it, if you only want to look.)

---

## When it does not work

| What you see | Where to look |
| --- | --- |
| `Alive` is 0, and the whole pool is free | The dispatches find no number: begin's barrier has to name `DRAW_INDIRECT` with `INDIRECT_COMMAND_READ`, and the buffer needs the usage `INDIRECT_BUFFER` |
| `Free` is above four billion | Somebody takes a slot that begin has not allowed. The emit shader has to ask `counters.emitCount` |
| `Alive` and `Free` are not the whole pool together | A particle that neither died nor went on the other list, a missing barrier between two passes, or another `maxParticles` without a reset |
| Thick single dots, or thin jets that never move | The seed (section 3) |
| The fountain shines through the floor from below | The test is off, or the particles' pass has no depth attachment |
| Square holes that flicker | `depthWrite` is on |
| After the program was stuck for a moment there is one thick puff | A frame counts as no more than a tenth of a second (Chapter 9), and that brings 400 births at once. This is right |

---

## Exit check

Run the finished demo under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] With the first settings `Alive` climbs for about four seconds and then stays near
      12,000. `Alive` and `Free` are "Max particles" together, all the time, also after you
      have changed it.
- [ ] Every setting does what its name says. "Paused" stops everything: `Alive` and
      `Free` stay, and `Emitted` is 0.
- [ ] From below the floor the fountain is hidden.
- [ ] Choose **Premultiplied alpha**, set both sizes to 0.6 m and the end color to a blue
      that is not transparent, and turn the camera. Orange and blue discs cover each other
      in the wrong order and pop. You can say why. With **Additive** they do not. Go back.
- [ ] The panel shows five times. With a million particles you know which one is the
      largest, and what you may not conclude from it.
- [ ] Without the barrier behind the end pass validation reports
      `SYNC-HAZARD-READ-AFTER-WRITE` in the first frame, at `vkCmdCopyBuffer` and at
      `vkCmdDrawIndirect`. Put it back.

---

## Where to go from here

The fountain has one source, a point, and its colors go in a straight line. Three chapters
build on it, and you can read them now or later:

- [54 — Shaping a Particle Effect](54-Shaping-A-Particle-Effect.md): births on a disc, a ball or a box, bursts, a fountain
  that is full from the first frame, and colors and sizes that follow a curve. After it
  [55](55-Sorted-Smoke.md) sorts the particles, and makes smoke.
- [52 — Wind Fields and Vorticles](52-Wind-Fields-And-Vorticles.md): gusts and whirls that blow through this pool.
- [Particle extension labs](ParticleExtensions.md#choose-by-mechanism) lists more effects, and what each of them needs.

All of them come back to Chapter 22. The rest of this section is for those who want to build
further on their own.

<details>
<summary>Many sources in one pool</summary>

Only two things change: who decides how many are born, and where each of them begins.
Simulate, end, the draw and every barrier stay.

What describes a source goes into a storage buffer, one struct for each: its place and
shape, its rate, what is left over from the last frame (`m_emitCarry`, on the graphics card
now), a burst that is used up once, its speeds and lifetimes, and which colors it has.

- **Begin** gets one invocation for each source, and each works out how many it wants. A
  running total makes a table of it: source *k* begins where the sources before it end. The
  whole is cut off at the number of free slots, as it is now.
- **Emit** still has one invocation for each birth. It looks up in the table which source it
  belongs to (the entries only grow, so a binary search finds it), and asks that source
  where to begin.

If simulate or the draw have to know the source later on, a particle has to carry its
number. Both fourth places are taken, so that is a third `vec4`.

**Or requests.** Chapter 31 goes another way. Any pass may put a request on a list with
`atomicAdd`: where, how fast, for how long. Begin counts the requests in place of one number
from the CPU, and emit turns each into a particle. A wave that hits a rock can ask for spray
like this, and a particle that dies can ask for smoke. It costs the memory for the requests,
and one more write and read for each birth.

</details>

<details>
<summary>The surface of a mesh as a source</summary>

Choose a triangle first, larger ones more often: a running total of the areas, made once on
the CPU, and a binary search with a random number. Then a point inside of it, with two
random numbers *u* and *v*: its corners count with 1 − √*u*, √*u* · (1 − *v*) and √*u* ·
*v*.

</details>

<details>
<summary>Two things that this fountain does not do well</summary>

**All births of a frame begin at the same moment**, at the same place. At 7 m/s and 60
frames a second the jet is made of layers, 12 cm apart. Let each begin somewhere *within*
the frame: with a random share *u* of the time step as its age, and moved on by its velocity
times that.

**Every particle that lives does an `atomicAdd` on the same number**, a million of them in a
frame if there are a million. Chapter 20 has the remedy: let a subgroup count its own first,
take that many places with one `atomicAdd`, and share them out
(`subgroupBallotExclusiveBitCount`). The order on the list changes. Nobody depends on it.

</details>

<details>
<summary>Colors that follow more than a straight line, without Chapter 54</summary>

Put them into an image with one row, and let the vertex shader read it at the place `life`.
When somebody edits the colors, the image must not change while the last frame still reads
it. The two plain ways are to wait until the device is idle, or to have one image for each
frame in flight.

</details>

Next on the renderer route: [22 — Deferred Shading](22-Deferred-Shading.md)

---

## Sources

Per-lesson sources and their limits: [Concept sources](ConceptSources.md#compute-vegetation-and-water).

- G. Thomas, ["Compute-Based GPU Particle Systems"](https://media.gdcvault.com/GDC2014/Presentations/Gareth_Thomas_Compute-based_GPU_Particle.pdf#page=5), GDC 2014: the pool, its lists, and
  commands that the graphics card writes for itself.
- M. McGuire and L. Bavoil, ["Weighted Blended Order-Independent Transparency"](https://jcgt.org/published/0002/02/09/paper-lowres.pdf#page=6), JCGT
  2013, sections 3.3 and 3.4 (section 5).
- The Khronos Group, [`vkCmdWriteTimestamp2`](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdWriteTimestamp2.html): what a stamp waits for, and what does not
  wait for it (section 8).
- C++, [conversion of floating-point numbers to integers](https://eel.is/c++draft/conv.fpint): why the number of births is
  cut off before it becomes a `uint32_t` (section 2).
