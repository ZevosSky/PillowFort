# 31 — Spray

**Chapter 31's pages:** **1. Part 1 — A rock in the sea** · [2. Part 2 — Spray](SprayParticles.md) · [3.
Part 3 — Foam that stays](SprayTheFoamThatStays.md).

**Goal:** the waves hit something. A rock stands in Chapter 30's sea. Where the water runs
into it fast, white drops fly up, and the graphics card decides where and how many. Foam
stays on the water around the rock, and fades. **Part 1** (sections 1–2, this page) puts the
rock there. **Part 2** (sections 3–6) makes the drops. **Part 3** (sections 7–8) makes the
foam.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, in section 2 | A class for what is in the sea, and a file loaded into it | One line in the log |
| 2, in section 2 | The rock's shader, its pipelines and its draw | A lump |
| 3, in section 2 | The sun, as a light for the rock | A rock |
| [4, end of section 2](#spray-rock-checkpoint) | The rock as the sun sees it | Its shadow, on itself and on the water |

Checkpoints 5 to 12 are on the second page, 13 to 16 on the third.

**ROADMAP:** step 21+. Chapter 30's demo grows.

**Module:** `pf::demos::sea`, in `Source/PillowFort/Demos/Sea/`. `SeaDemo` gets a class
`SeaObjects` for everything that is in the sea, and that one owns `SprayParticles`, Chapter
21's particles a second time. The shaders are in `Shaders/Sea/`. The engine gets two short
functions (section 2).

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter) lists what is taught here: how to read a map backwards by
guessing and correcting (section 3), a speed out of two frames (section 5), and what to do
with a quarter of a drop (section 6).

**Prerequisites:** Chapter 30, built and running. From earlier chapters:

- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer): the three questions behind a barrier, and that something used
  in every frame needs one in each direction.
- For the rock: [Chapter 12, section 6](12-Scene-Graph.md#6-the-flat-draw-list) (the draw list), [Chapter 14, section 7](14-Importing-USD-Scenes.md#7-the-walk-and-the-public-function)
  (`ImportUsdFile`), Chapter 15, sections [7](15-Materials-And-Textures.md#7-set-1-one-descriptor-set-per-material) and [11](MaterialsShadingAndTangents.md#11-the-mesh-shaders-rewritten) (a set for each material, and
  the shader that reads it), [Chapter 16, section 4](16-Lights.md#4-the-light-buffer) (`WriteLights`), Chapter 17,
  sections [5](17-Shadows.md#5-recording-the-shadow-pass-and-its-two-barriers) to [7](17-Shadows.md#7-how-shadows-reach-the-shading) (the sun's maps and `sunShadow`) and [Chapter 24, section 4](24-Image-Based-Lighting.md#4-the-diffuse-cube-and-the-switch)
  (light from the sky).
- For Parts 2 and 3: Chapter 20, sections [4](20-Compute-Fundamentals.md#4-storage-images), [5](20-Compute-Fundamentals.md#5-barriers-between-dispatches), [8](20-Compute-Fundamentals.md#8-counting-storage-buffers-atomics-and-subgroups) and [9](20-Compute-Fundamentals.md#9-reading-results-back-without-stalling): storage images,
  barriers between dispatches, `atomicAdd`, and numbers that come back to the CPU.
- Chapter 21, sections [1](21-GPU-Particles.md#1-the-pool) to [5](21-GPU-Particles.md#5-drawing-the-particles): the whole particle system. Section 6 copies it.
- Chapter 29, sections [8](FFTOceanMaps.md#8-waves-in-motion) and [9](FFTOceanMaps.md#9-assembling-the-maps): waves move the water sideways, too, and the
  displacement map holds where each point goes.

Sections 1 to 4, 6 and 7 add files, so rerun `GenerateProjects.bat` there.

---

## What you are actually writing

![Side view of the goal: a rock stands in the sea, a wave runs into it and the water flies up from it as spray, and foam lies on the water round the rock.](images/spray-and-foam-at-the-rock.svg)

> **Jump:** in most demos so far the CPU knew where things are, and the graphics card drew
> them. The sea is different. Its waves are images that the graphics card makes anew in each
> frame, and the CPU never sees them. So whoever wants to know where the water is has to ask
> on the graphics card, too. In this chapter that is a rock, in the next one a boat.

<details>
<summary>The files of this chapter, and where each is written</summary>

| File | What is in it | Section |
| --- | --- | --- |
| `Demos/Sea/SeaObjects.h`, `.cpp` | the class for what is in the sea; appendix A has it as it ends | 1 to 8 |
| `Demos/Sea/SprayParticles.h`, `.cpp` | Chapter 21's particles, copied | 6 |
| `Demos/Sea/SeaDemo.h`, `.cpp` | the calls into `SeaObjects` | 1 to 7 |
| `VulkanGraphics/SceneRenderer.h` | two short functions for the set of a material | 2 |
| `Shaders/Sea/SprayTypes.h` | structs and numbers for both languages; it grows | 2, 4 to 7 |
| `Shaders/Sea/SeaProp.vert.glsl`, `SeaPropShadow.vert.glsl` | the rock, for you and for the sun | 2 |
| `Shaders/Sea/SeaWater.glsl` | where the water is | 3 |
| `Shaders/Sea/SprayImpact.comp.glsl` | the water against the rock; whole in appendix C | 4 to 7 |
| `Shaders/Sea/SprayRequests.glsl`, `SprayBegin.comp.glsl`, `SprayEmit.comp.glsl` | the list of drops that are asked for, and Chapter 21's two passes that read it | 6 |
| `Shaders/Sea/FoamMax.glsl`, `SeaLocalFoam.comp.glsl`, `SeaFoamResolve.comp.glsl` | the foam around the rock | 7 |
| `Shaders/Sea/SeaSurface.frag.glsl` | the shadow and the foam on the water | 2, 7 |
| `Assets/Scenes/Rock.usda` | the rock; it is there already | 2, appendix B |

</details>

---

<a id="spray-rock"></a>

# Part 1 — A rock in the sea (sections 1–2)

## 1. A class for what is in the sea

`SeaDemo.cpp` has more than a thousand lines, and all of them are about water. A rock, drops
and foam will ask the sea many questions, but the sea hardly asks them anything. So they get
a class of their own, `SeaObjects`. `SeaDemo` owns one, as it owns its sky, and calls it at
a few points of its frame.

It begins small and grows with each section. `Source/PillowFort/Demos/Sea/SeaObjects.h`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapters 31 and 32: a rock and a boat in Chapter 30's sea, the spray they throw, the foam they leave
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Sea/SeaObjects.h
#pragma once

#include "PillowFort/Demos/Demo.h"
#include "PillowFort/Scene/Scene.h"
#include "PillowFort/VulkanGraphics/GpuMesh.h"
#include "PillowFort/VulkanGraphics/SceneRenderer.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"
#include "Sea/SeaTypes.h"
#include "Sea/SprayTypes.h"

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace pf::demos::sea {

// One part of a prop, ready to draw: which uploaded mesh, which of its submeshes, where, and of what
// material (section 2).
struct PropPart
{
    uint32_t  mesh    = 0;            // index into SeaObjects::m_meshes
    uint32_t  submesh = 0;
    glm::mat4 model{ 1.0f };          // inside the prop: the rock's includes where the rock stands
    uint32_t material = 0;            // its number in the scene renderer
    bool cutout = false;
    bool doubleSided = false;
};

// Everything that is in the sea. SeaDemo owns one and calls it at a few points of its frame.
class SeaObjects
{
public:
    SeaObjects() = default;
    SeaObjects(const SeaObjects&) = delete;
    SeaObjects& operator=(const SeaObjects&) = delete;

    InitializationResult Initialize(const DemoContext& context, vulkan_graphics::SceneRenderer& sceneRenderer);
    void Shutdown();   // device idle first; safe after a partial Initialize, or none. Keeps the settings.

private:
    InitializationResult LoadProp(const std::filesystem::path& file, const glm::mat4& placement);   // section 2

    DemoContext                     m_context;
    vulkan_graphics::SceneRenderer* m_sceneRenderer = nullptr;   // SeaDemo's: set 0, the camera

    // Section 2: the file's scene, and what of it is on the graphics card.
    scene::Scene                          m_propScene;
    std::vector<vulkan_graphics::GpuMesh> m_meshes;
    std::vector<PropPart>                 m_parts;
};

} // namespace pf::demos::sea
```

A `PropPart` is one draw. The rock has only one. (Chapter 32's boat has three: a hull, a
deck and a cabin.) `mesh` and `material` are numbers, because the meshes are kept here and
the materials in the scene renderer.

And the beginning of `SeaObjects.cpp`, with everything that the later sections need as well.
At the end of the file goes `} // namespace pf::demos::sea`.

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapters 31 and 32: a rock and a boat in Chapter 30's sea, the spray they throw, the foam they leave
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Sea/SeaObjects.cpp
#include "PillowFort/Demos/Sea/SeaObjects.h"

#include "PillowFort/DebugPanels/DemoPanel.h"
#include "PillowFort/ErrorReporting/Log.h"
#include "PillowFort/Scene/ColorSpace.h"
#include "PillowFort/Scene/Scene.h"
#include "PillowFort/UsdImport/UsdImport.h"
#include "PillowFort/VulkanGraphics/ExecutableFiles.h"
#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>

// File scope, above the namespace block. Chapter 14's place for scenes: beside the executable.
static std::filesystem::path scenesDirectory()
{
    return pf::vulkan_graphics::executableDirectory() / "Assets" / "Scenes";
}

namespace pf::demos::sea {

using namespace vulkan_graphics;
```

`Initialize` keeps what it gets, and loads the rock:

```cpp
InitializationResult SeaObjects::Initialize(const DemoContext& context, SceneRenderer& sceneRenderer)
{
    m_context       = context;   // first, so Shutdown works however far this gets
    m_sceneRenderer = &sceneRenderer;

    // Section 2: the rock where SprayTypes.h says it stands.
    const glm::mat4 rockPlacement = glm::translate(glm::mat4(1.0f), glm::vec3(SPRAY_ROCK_X, SPRAY_ROCK_Y, SPRAY_ROCK_Z));
    if (auto result = LoadProp(scenesDirectory() / "Rock.usda", rockPlacement); !result) { return result; }

    return InitializationResult::success();
}
```

`LoadProp` and the three numbers of the rock come in section 2.

**Write `Shutdown`.** It gives back the meshes that `LoadProp` has uploaded, and empties the
lists. It has to be harmless when `Initialize` stopped half way, or never ran.

<details>
<summary>The function</summary>

```cpp
void SeaObjects::Shutdown()
{
    // SeaDemo's Teardown waited for the device. Reverse order of Initialize; null handles are no-ops.
    const VkDevice device = m_context.vulkan.device;
    if (device == VK_NULL_HANDLE)
    {
        return;   // Initialize never ran
    }
    for (GpuMesh& mesh : m_meshes)
    {
        destroyMesh(m_context.vulkan, mesh);
    }
    m_meshes.clear();
    m_parts.clear();
    m_propScene = scene::Scene{};
}
```

</details>

### The demo calls it

**Write it:** `SeaDemo` owns a `SeaObjects`, `m_objects`. It is made after the sky and
before `CreateSurface`, for in section 7 the water will want something from it. It is given
back before the sky.

<details>
<summary>The four lines</summary>

`SeaDemo.h` includes `"PillowFort/Demos/Sea/SeaObjects.h"`, and has a new member after `m_sky`:

```cpp
    // Chapters 31 and 32: a rock and a boat, the spray they throw, and the foam they leave.
    SeaObjects m_objects;
```

In `SeaDemo::Setup`, between the sky's `Initialize` and `CreateSurface`:

```cpp
    if (auto result = m_objects.Initialize(m_context, m_sceneRenderer); !result) { return result; }   // Chapter 31
```

In `SeaDemo::Teardown`, before `m_sky.Shutdown()`:

```cpp
    m_objects.Shutdown();   // Chapter 31
```

</details>

---

## 2. A rock

The rock is a file, `Assets/Scenes/Rock.usda`: a ball with a radius of 7 m, cut into ledges,
and made of 2,208 triangles. (Appendix B says how it was made.) Its middle goes to (0, −3, −70).
That is 70 m in front of you when the demo starts, and 3 m below the mean level of the
water.

**Work it out:** how far from the middle does a smooth ball of that size meet the water? And
what if the water stands 2 m higher?

<details>
<summary>Check your answers</summary>

The water cuts the ball 3 m above its middle: √(7² − 3²) = 6.32 m. With 2 m more it is √(7²
− 5²) = 4.9 m. The higher the water, the smaller the circle.

The real rock has ledges and corners. At the mean level its edge is between 5.9 and 7.0 m from
the middle.

</details>

The shaders will need these numbers as well as the CPU. So they go into a header for both
languages, `Shaders/Sea/SprayTypes.h`. It grows with each section, too:

```c
/* Shaders/Sea/SprayTypes.h - the C++/GLSL twins of Chapters 31 and 32: the rock, the boat, and the
   spray they throw. GLSL includes it as "SprayTypes.h", C++ as "Sea/SprayTypes.h". */
#ifndef PF_SPRAY_TYPES_H
#define PF_SPRAY_TYPES_H

#include "SharedShaderTypes.h"   /* the vec4, mat4, and uint aliases, on the C++ side */

/* Section 2. The rock: where its middle is, and the radius of the circle where it meets the mean
   sea level. Rock.usda is a sphere of radius 7 m with its middle 3 m under the water. */
#define SPRAY_ROCK_X            0.0f
#define SPRAY_ROCK_Y           -3.0f
#define SPRAY_ROCK_Z          -70.0f
#define SPRAY_ROCK_WATERLINE    6.3f

#ifdef __cplusplus
    namespace pf::demos::sea {
    using shared::vec4;
    using shared::mat4;
    using shared::uint;
#endif

/* Push constants for drawing the rock and the boat (section 2). */
struct PropParameters
{
    mat4 model;                 /*  0: the part's own placement, inside its prop */
    uint boat;                  /* 64: Chapter 32's; stays 0 */
    uint cascade;               /* 68: which of the sun's four maps is drawn into; the picture ignores it */
    uint padding0;
    uint padding1;
};

#ifdef __cplusplus
    static_assert(sizeof(PropParameters) == 80, "PropParameters layout drifted.");
    }
#endif

#endif
```

### Loading it

<a id="ch31-a-prop-remains-a-project-asset"></a>

### Attempt CH31-a-prop-remains-a-project-asset: from a file to something you can draw

```cpp
InitializationResult SeaObjects::LoadProp(const std::filesystem::path& file, const glm::mat4& placement)
```

You have done all of it before, for the USD viewer. This time the pieces go to three places:

- The file's scene is kept in `m_propScene`. `usd_import::ImportUsdFile` *adds* a file to a
  scene. It does not replace what is there.
- Each new mesh goes into `m_meshes`, with Chapter 11's `uploadMesh`. The textures and the
  materials go to `m_sceneRenderer`, with `AddTexture` and `AddMaterial`, because its
  fragment shader will draw the rock. A material has to get the same number there that it
  has in the scene.
- Each new entry of the draw list (`CollectDraws`) becomes a `PropPart`. `placement` says
  where the whole prop stands. A part has holes if the `opacityThreshold` of its material is
  above 0.

In Chapter 32 the function is called once more, for a boat. The scene is not empty then.

**Acceptance:** Checkpoint 1.

**Transfer:** somebody forgets that, and lets the loop over the meshes begin at 0. The rock
is loaded, and then the boat with its hull, deck and cabin. What stands in the sea?

<details>
<summary>Hint 1: what is new?</summary>

Ask the scene *before* the import how many meshes and textures it has. Everything from there
on is new.

The materials are different. The scene has one from the start, Chapter 12's standard
material, and the scene renderer has none. So ask the *renderer* how many it has,
`MaterialCount()`, and add all that it lacks. Then the standard material goes along as
number 0, and the numbers are the same on both sides.

</details>

<details>
<summary>Hint 2: the order</summary>

Import, `UpdateWorldTransforms`, `CollectDraws(draws, nullptr)`. With `nullptr` for the
camera nothing is left out. Then the uploads, and the parts last.

</details>

<details>
<summary>Hint 3: two matrices</summary>

`draw.world` places the part inside its file, and `placement` places the file in the sea.
What happens last stands on the left.

</details>

<details>
<summary>Worked solution: <code>LoadProp</code></summary>

```cpp
InitializationResult SeaObjects::LoadProp(const std::filesystem::path& file, const glm::mat4& placement)
{
    const uint32_t firstMesh = static_cast<uint32_t>(m_propScene.MeshCount());
    const uint32_t firstTexture = static_cast<uint32_t>(m_propScene.TextureCount());
    if (auto result = usd_import::ImportUsdFile(file, m_propScene); !result) { return result; }
    m_propScene.UpdateWorldTransforms();
    std::vector<scene::DrawItem> draws;
    m_propScene.CollectDraws(draws, nullptr);

    for (uint32_t mesh = firstMesh; mesh < m_propScene.MeshCount(); ++mesh)
    {
        m_meshes.emplace_back();
        if (auto result = uploadMesh(m_context.vulkan, m_propScene.GetMesh(mesh).data, m_meshes.back()); !result) { return result; }
    }
    uint32_t uploaded = scene::NO_COMPONENT;
    for (uint32_t texture = firstTexture; texture < m_propScene.TextureCount(); ++texture)
    {
        if (auto result = m_sceneRenderer->AddTexture(m_propScene.GetTexture(texture), uploaded); !result) { return result; }
    }
    for (uint32_t material = static_cast<uint32_t>(m_sceneRenderer->MaterialCount()); material < m_propScene.MaterialCount(); ++material)
    {
        if (auto result = m_sceneRenderer->AddMaterial(m_propScene.GetMaterial(material), uploaded); !result) { return result; }
    }
    for (const scene::DrawItem& draw : draws)
    {
        if (draw.mesh < firstMesh) { continue; }
        m_parts.push_back(PropPart{
            .mesh    = draw.mesh,
            .submesh = draw.submesh,
            .model   = placement * draw.world,
            .material = draw.material,
            .cutout = m_propScene.GetMaterial(draw.material).opacityThreshold > 0.0f,
            .doubleSided = m_propScene.GetMesh(draw.mesh).data.doubleSided,
        });
    }
    return InitializationResult::success();
}
```

**The transfer.** A second rock, and no boat. The second call uploads the rock's mesh again,
as number 1, and all meshes of the boat move up by one. But its parts still ask for 1, 2 and
3. So the hull is drawn as a rock. The deck is drawn as the hull and the cabin as the deck,
and both are hidden inside of that rock.

</details>

### Checkpoint 1: one line

There is nothing to see yet. So let `Initialize` say what has arrived, for this checkpoint
only, before its last `return`:

```cpp
    // Checkpoint 1 only: what has arrived. (With <format>.)
    for (const PropPart& part : m_parts)
    {
        const uint32_t indices = m_meshes[part.mesh].submeshes[part.submesh].indexCount;
        const glm::vec4 place  = part.model[3];
        Log::info(std::format("Rock: {} triangles, material {} of {}, at ({:.0f}, {:.0f}, {:.0f})", indices / 3,
                              part.material, m_sceneRenderer->MaterialCount(), place.x, place.y, place.z).c_str());
    }
```

Run `GenerateProjects.bat`, build, and start with `--demo Sea`. The picture is Chapter 30's.
The log has a new line:

```text
Rock: 2208 triangles, material 1 of 2, at (0, -3, -70)
```

If the place is (0, 0, 0), `placement` is missing. If it says "of 1", the scene renderer did
not get the standard material. Then its number 1 does not exist, and the next step reads
past the end of the list.

**Work it out:** the file has a single material. Why is its number 1?

<details>
<summary>Check your answer</summary>

Number 0 is the scene's standard material (Chapter 12), and your loop has taken it along
into the scene renderer. The two lists stay in step only because nobody else adds materials
to this renderer. If somebody did, `LoadProp` would have to keep the number that
`AddMaterial` gives back.

</details>

Take the lines out again.

### A shader of its own

The scene renderer can draw meshes. You could give it the rock as one more entry of its
list, and be done.

**Work it out:** in Chapter 32 a boat floats on this sea, and its place and its tilt are
worked out on the graphics card. Why can the scene renderer's list not hold the boat?

<details>
<summary>Check your answer</summary>

The list has a matrix for each thing, and the CPU writes it. The CPU does not know the
boat's matrix. It is in a buffer on the graphics card, and has never been anywhere else.

</details>

So the things in the sea get a vertex shader of their own, which can fetch its matrix
wherever it is. The rock will use it as well. The *fragment* shader stays the engine's,
`Scene/Mesh.frag.glsl`. So the rock has materials, lights and shadows like every other mesh,
and you write none of that again.

**Write it:** `Shaders/Sea/SeaProp.vert.glsl`. Take `Scene/Mesh.vert.glsl` as your model,
with its four inputs and its four outputs. Two things are different. The matrix comes out of
the push constants, a `PropParameters`. And nobody has worked out a matrix for the normals,
so you do it here.

<details>
<summary>The shader</summary>

```glsl
// Shaders/Sea/SeaProp.vert.glsl - the rock and the boat (section 2; Chapter 32 section 1). The rock
// is placed by the CPU; the boat by the GPU, whose boat pass wrote its matrix this frame.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "FrameBlock.glsl"      // set 0: frame.viewProjection
#include "SprayTypes.h"

layout(location = 0) in vec3 inPosition;   // Chapter 11's vertex: all four attributes retained
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;
layout(location = 3) in vec4 inTangent;

layout(push_constant) uniform PushConstants
{
    PropParameters prop;
};

layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec3 worldNormal;
layout(location = 2) out vec2 uv;
layout(location = 3) out vec4 worldTangent;

void main()
{
    mat4 model = prop.model;
    mat3 linear = mat3(model);
    vec4 world = model * vec4(inPosition, 1.0);
    worldPosition = world.xyz;
    worldNormal = transpose(inverse(linear)) * inNormal;
    uv = inUv;
    worldTangent = vec4(linear * inTangent.xyz, inTangent.w * (determinant(linear) < 0.0 ? -1.0 : 1.0));
    gl_Position = frame.viewProjection * world;
}
```

The transposed inverse is Chapter 11's matrix for normals. If the matrix mirrors, the
tangent's fourth number changes its sign (Chapter 15).

</details>

### Two pipelines

`Mesh.frag.glsl` decides by two constants whether a surface has holes, and a constant is
fixed when the pipeline is made. So there are two, one for solid parts and one for parts
with holes. The rock is solid. The next prop might be a palm.

`SeaObjects.h` gets:

```cpp
    // SeaObjects.h, public: in SeaDemo::Record, inside the scene pass (section 2)
    void RecordDraw(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SeaParameters& sea) const;

    // private, after LoadProp
    InitializationResult CreatePipelines();

    // at the end of the class
    VkPipelineLayout          m_propLayout = VK_NULL_HANDLE;
    std::array<VkPipeline, 2> m_propPipelines{};   // solid, with holes
```

`CreatePipelines` is Chapter 11's pipeline for meshes, made twice in a loop:

```cpp
InitializationResult SeaObjects::CreatePipelines()
{
    // Set 0 the camera, the lights and the shadows; set 1 the material.
    const VkDescriptorSetLayout setLayouts[] = {
        m_sceneRenderer->FrameSetLayout(), m_sceneRenderer->MaterialSetLayout() };
    const VkPushConstantRange   propRange{ VK_SHADER_STAGE_VERTEX_BIT, 0,
                                           sizeof(PropParameters) };
    const VkPipelineLayoutCreateInfo propLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 2,
        .pSetLayouts            = setLayouts,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &propRange,
    };
    VkPipelineLayout createdPropLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &propLayoutInfo, nullptr, &createdPropLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the sea's props.");
    }
    m_propLayout = createdPropLayout;
    // Chapter 11's mesh pipeline: its vertex, counter-clockwise front faces, backs culled, in the
    // scene pass at the scene's sample count.
    const VkDynamicState dynamicStates[] = { VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE };
    GraphicsPipelineDesc desc{
        .vertexShader     = "Sea/SeaProp.vert.spv",
        .fragmentShader   = "Scene/Mesh.frag.spv",
        .vertexBindings   = meshVertexBindings(),
        .vertexAttributes = meshVertexAttributes(),
        .colorFormats     = { &m_context.formats.color, 1 },
        .depthFormat      = m_context.formats.depth,
        .depthTest        = true,
        .depthWrite       = true,
        .depthCompare     = VK_COMPARE_OP_LESS,
        .cullMode         = VK_CULL_MODE_BACK_BIT,
        .frontFace        = VK_FRONT_FACE_COUNTER_CLOCKWISE,
        .dynamicStates    = dynamicStates,
        .layout           = m_propLayout,
        .samples          = m_context.formats.samples,
    };
    const VkSpecializationMapEntry entries[] = {
        { 1, 0, sizeof(VkBool32) }, { 2, sizeof(VkBool32), sizeof(VkBool32) } };
    for (uint32_t cutout = 0; cutout < 2; ++cutout)
    {
        const VkBool32 values[] = { cutout ? VK_TRUE : VK_FALSE,
            cutout && m_context.formats.samples != VK_SAMPLE_COUNT_1_BIT ? VK_TRUE : VK_FALSE };
        const VkSpecializationInfo specialization{ 2, entries, sizeof(values), values };
        desc.fragmentSpecialization = &specialization;
        desc.alphaToCoverage = values[1] == VK_TRUE;
        m_propPipelines[cutout] = createGraphicsPipeline(m_context.vulkan.device, m_context.pipelineCache, desc);
        if (!m_propPipelines[cutout])
        {
            return InitializationResult::failure("Creating the sea's prop pipelines failed.");
        }
    }
    return InitializationResult::success();
}
```

It does not compile yet. The material's set is the business of the scene renderer, which has
kept it to itself so far. It gets two short functions at the end of the `public` part of
`SceneRenderer.h`:

```cpp
    // Chapter 31: a demo's own pipeline can bind a material's set (Chapter 15 section 7) itself.
    VkDescriptorSetLayout MaterialSetLayout() const { return m_materialSetLayout; }
    VkDescriptorSet       MaterialSet(uint32_t material) const { return m_gpuMaterials[material].set; }
```

**Write it:** `Initialize` makes the pipelines after the rock, and `Shutdown` gives them back.

<details>
<summary>The lines</summary>

In `Initialize`, before the last `return`:

```cpp
    if (auto result = CreatePipelines(); !result) { return result; }   // section 2
```

In `Shutdown`, before the meshes:

```cpp
    for (auto& pipeline : m_propPipelines) { vkDestroyPipeline(device, pipeline, nullptr); pipeline = VK_NULL_HANDLE; }
    vkDestroyPipelineLayout(device, m_propLayout, nullptr);
```

and at its end:

```cpp
    m_propLayout = VK_NULL_HANDLE;
```

</details>

### The draw

**Write `RecordDraw`.** Bind set 0 once, with `m_sceneRenderer->BindFrameSet`. Then for each part:

- the pipeline, solid or with holes,
- the cull mode (none, if the part is double-sided) and the front face (clockwise, if its
  matrix mirrors),
- the set of its material, as set 1,
- its `PropParameters`, and then the vertex buffer, the index buffer and the draw.

The function also gets the settings of the sea, like its neighbours to come. It has no use
for them, so their name stays in a comment.

<details>
<summary>The function</summary>

```cpp
void SeaObjects::RecordDraw(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SeaParameters& /*sea*/) const
{
    // Section 2: complete materials through the ordinary scene fragment shader.
    m_sceneRenderer->BindFrameSet(commandBuffer, m_propLayout, frameIndex);

    for (const PropPart& part : m_parts)
    {
        const GpuMesh&        mesh    = m_meshes[part.mesh];
        const scene::Submesh& submesh = mesh.submeshes[part.submesh];
        const PropParameters  prop{
            .model         = part.model,
        };
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_propPipelines[part.cutout ? 1 : 0]);
        vkCmdSetCullMode(commandBuffer, part.doubleSided ? VK_CULL_MODE_NONE : VK_CULL_MODE_BACK_BIT);
        vkCmdSetFrontFace(commandBuffer, glm::determinant(glm::mat3(part.model)) < 0.0f
            ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE);
        const VkDescriptorSet material = m_sceneRenderer->MaterialSet(part.material);
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_propLayout, 1, 1, &material, 0, nullptr);
        vkCmdPushConstants(commandBuffer, m_propLayout, VK_SHADER_STAGE_VERTEX_BIT,
                           0, sizeof(prop), &prop);
        const VkDeviceSize offset = 0;
        vkCmdBindVertexBuffers(commandBuffer, 0, 1, &mesh.vertexBuffer.buffer, &offset);
        vkCmdBindIndexBuffer(commandBuffer, mesh.indexBuffer.buffer, 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(commandBuffer, submesh.indexCount, 1, submesh.firstIndex, 0, 0);
    }
}
```

</details>

Two lines in `SeaDemo.cpp`. In `RecordSurface`, after the water's draw and before the sky:

```cpp
    m_objects.RecordDraw(commandBuffer, frame.frameIndex, parameters);
```

And in `Setup`, right after the sky's `Initialize`:

```cpp
    m_sceneRenderer.SetImageBasedLighting(m_sky.Lighting());
```

`Mesh.frag.glsl` reads the light of the sky at set 0, bindings 10 to 12 (Chapter 24). The
sea has never drawn a mesh, so nobody has filled them.

### Checkpoint 2: a lump

Run `GenerateProjects.bat` and build. **Predict:** the file has a picture of grey-brown stone
for the rock. What color will it be?

<details>
<summary>What you see</summary>

A lump, 70 m ahead, and the water climbs and sinks on it. But it is black. `Mesh.frag.glsl`
adds up the lights of a list (Chapter 16), and nobody has ever written one in this demo. The
list is empty, and there is no light from all sides, either.

</details>

If you can look into the lump, front and back have changed places. If there is none at all,
look whether `RecordDraw` stands between `beginScenePass` and `endScenePass`.

### Light

The water has its own sun, in its push constants. The rock's shader wants a list of lights.

**Write it,** in `RecordSurface`:

- The sun is a list with one `scene::LightItem`. The sea's `parameters` have its direction
  and its light. `parameters.skyColor` is the light from all sides. It goes to
  `WriteLights`, after `WriteFrameData`.
- If the engine's sky is on, its light takes the place of that constant. This is
  `ambientMode` in the frame data, as in the other demos since Chapter 24.

<details>
<summary>The lines</summary>

Before `WriteFrameData`:

```cpp
    frameData.ambientMode = skyLightsScene(frame.sky) ? AMBIENT_SKY : AMBIENT_FLAT;
```

After it:

```cpp
    // The sun is the rock's one light, and the sky lights it from all sides.
    const scene::LightItem sun{ .type = scene::LightType::Distant,
        .direction = glm::vec3(parameters.sunDirection), .emission = glm::vec3(parameters.sunIrradiance) };
    if (auto result = m_sceneRenderer.WriteLights(frame.frameIndex, { &sun, 1 }, glm::vec3(parameters.skyColor)); !result) { return result; }
```

</details>

### Checkpoint 3: a rock

Build and run. You look towards the sun, so the side of the rock that you see is the dark
one. In the window "Sea", under "Every frame", set **Sun azimuth** to 180. Now the sun is
behind you.

- Every facet has its own brightness. The importer has given each one a normal of its own,
  because the file has none. (The cracks in them are from a normal map.)
- Set the azimuth back to 0. In the window "Tone mapping", under "Sky", change **Mode**
  between "Off" and "Sun sky". **What changes on the dark side, and why?**

<details>
<summary>Check your answer</summary>

With "Off", the light from all sides is one number, the same for each facet. On the dark side
you see the colors of the stone and no shape. With "Sun sky", each facet gets the light of the
part of the sky that it looks at. So you can tell them apart in the shade, too.

</details>

Use "Sun sky" for the rest of the chapter. You have to choose it again after each start, for
nobody keeps this setting.

Then look at the water between you and the rock. The sun stands *behind* the rock, and still
it glitters on the water, right up to the stone. The rock throws no shadow.

### The rock as the sun sees it

The water in front of the rock should be in its shadow. For that the rock has to be in the
sun's four maps (Chapter 17), and the water has to ask them.

`RecordShadows` draws the scene renderer's own list into the maps. That list is empty here.
But it also takes a function of yours, and calls it once for each map, inside of that map's
pass. So the rock needs one more set of pipelines. They write only depth, without MSAA, into
the format of the maps. `SeaObjects.h` gets:

```cpp
    // SeaObjects.h, public, after RecordDraw
    void RecordShadowCasters(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t cascade) const;

    // after m_propPipelines
    std::array<VkPipeline, 2> m_propShadowPipelines{};   // the same two, as the sun sees them
```

In `CreatePipelines`, before the loop:

```cpp
    const VkDynamicState shadowDynamic[] = { VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE,
        VK_DYNAMIC_STATE_DEPTH_BIAS_ENABLE, VK_DYNAMIC_STATE_DEPTH_BIAS };
    const auto attributes = meshVertexAttributes();
    const VkVertexInputAttributeDescription shadowAttributes[] = { attributes[0], attributes[2] };
```

and in the loop, in place of its last `if`:

```cpp
        GraphicsPipelineDesc shadow = desc;
        shadow.vertexShader = "Sea/SeaPropShadow.vert.spv";
        shadow.vertexAttributes = shadowAttributes;   // position and UV; normals/tangents are not read
        shadow.fragmentShader = cutout ? "Shadows/ShadowCutout.frag.spv" : "";
        shadow.colorFormats = {};
        shadow.depthFormat = m_sceneRenderer->Shadows().DepthFormat();
        shadow.samples = VK_SAMPLE_COUNT_1_BIT;
        shadow.alphaToCoverage = false;
        shadow.fragmentSpecialization = nullptr;
        shadow.dynamicStates = shadowDynamic;
        m_propShadowPipelines[cutout] = createGraphicsPipeline(m_context.vulkan.device, m_context.pipelineCache, shadow);
        if (!m_propPipelines[cutout] || !m_propShadowPipelines[cutout])
        {
            return InitializationResult::failure("Creating the sea's material/shadow prop pipelines failed.");
        }
```

A solid part needs no fragment shader. One with holes takes Chapter 17's, so that light
falls through them.

**Write it:** `Shaders/Sea/SeaPropShadow.vert.glsl` and `RecordShadowCasters`. In the
shader, the matrix of the map takes the place of the camera's:
`cascadeViewProjection[prop.cascade]` of Chapter 17's `ShadowData`, at set 0, binding 3. It
gives out the texture coordinate at location 0, for the holes. The function is `RecordDraw`
with three changes.

<details>
<summary>The shader and the function</summary>

```glsl
#version 450
#extension GL_GOOGLE_include_directive : require
#include "SprayTypes.h"

layout(location = 0) in vec3 position;
layout(location = 2) in vec2 uv;
layout(location = 0) out vec2 outUv;
layout(std140, set = 0, binding = 3) uniform ShadowBlock { ShadowData shadowData; };
layout(push_constant) uniform PushConstants { PropParameters prop; };

void main()
{
    mat4 model = prop.model;
    gl_Position = shadowData.cascadeViewProjection[prop.cascade] * model * vec4(position, 1.0);
    outUv = uv;
}
```

```cpp
void SeaObjects::RecordShadowCasters(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t cascade) const
{
    m_sceneRenderer->BindFrameSet(commandBuffer, m_propLayout, frameIndex);
    for (const PropPart& part : m_parts)
    {
        const auto& mesh = m_meshes[part.mesh];
        const auto& submesh = mesh.submeshes[part.submesh];
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_propShadowPipelines[part.cutout ? 1 : 0]);
        vkCmdSetCullMode(commandBuffer, part.doubleSided ? VK_CULL_MODE_NONE : VK_CULL_MODE_BACK_BIT);
        vkCmdSetFrontFace(commandBuffer, glm::determinant(glm::mat3(part.model)) < 0.0f
            ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE);
        const VkDescriptorSet material = m_sceneRenderer->MaterialSet(part.material);
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_propLayout, 1, 1, &material, 0, nullptr);
        const PropParameters prop{ .model = part.model, .cascade = cascade };
        vkCmdPushConstants(commandBuffer, m_propLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(prop), &prop);
        const VkDeviceSize zero = 0;
        vkCmdBindVertexBuffers(commandBuffer, 0, 1, &mesh.vertexBuffer.buffer, &zero);
        vkCmdBindIndexBuffer(commandBuffer, mesh.indexBuffer.buffer, 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(commandBuffer, submesh.indexCount, 1, submesh.firstIndex, 0, 0);
    }
}
```

The three changes: the other pipelines, `.cascade` in the push constants, and no parameter
for the sea.

And in `Shutdown`, with the others:

```cpp
    for (auto& pipeline : m_propShadowPipelines) { vkDestroyPipeline(device, pipeline, nullptr); pipeline = VK_NULL_HANDLE; }
```

</details>

<a id="ch31-rock-shadow"></a>

### Attempt CH31-rock-shadow: the rock takes the sun away

Two short pieces are missing.

- **In `SeaDemo::RecordSurface`**, the call of `RecordShadows`. It takes the camera, the
  view matrix and the aspect, the direction of the sun, a `ShadowSettings` as it comes, and
  at the end your function. Where in `RecordSurface` can it stand?
- **In `SeaSurface.frag.glsl`**, the question. Chapter 17's `Shadows.glsl` has
  `sunShadow(position, normal, viewDepth)`. It gives 1 in the sun and 0 in the shadow. Set 0
  is the same for all shaders of the demo, so its bindings are there already.

**Acceptance:** Checkpoint 4.

**Transfer:** water in the shadow is not black. Which of the lights in this shader does the
rock not take away, and why is that right?

<details>
<summary>Hint 1: a pass inside of a pass</summary>

Each of the four maps is a pass of its own. A pass cannot begin inside of another one. So
everything has to be over before `beginScenePass`.

</details>

<details>
<summary>Hint 2: one place in the shader</summary>

The water's shader has a line `vec3 sun = sea.sunIrradiance.rgb;`, and everything that comes
from the sun uses that `sun`. Multiply it there.

</details>

<details>
<summary>Hint 3: how far is this pixel?</summary>

`viewDepth` picks the map. It is the distance *along* your view: bring the point into the
camera's space with `frame.view`. You look along −Z there, so turn the sign round.

</details>

<details>
<summary>Worked solution: the call and three lines of the shader</summary>

In `RecordSurface`, after `WriteLights` and before `beginScenePass`:

```cpp
    // The sun's four maps, before the scene pass. The scene renderer's own list is empty; the rock comes in here.
    const ShadowSettings shadows{};
    if (auto result = m_sceneRenderer.RecordShadows(commandBuffer, frame.frameIndex, m_camera, frameData.view, aspect,
        glm::vec3(parameters.sunDirection), shadows, [&](VkCommandBuffer cb, uint32_t cascade)
        { m_objects.RecordShadowCasters(cb, frame.frameIndex, cascade); }); !result) { return result; }
```

In `SeaSurface.frag.glsl`, below the include of `FrameBlock.glsl`:

```glsl
#include "Shadows.glsl"        // Chapter 17: sunShadow
```

and in place of the line with `vec3 sun`:

```glsl
    float viewDepth = -(frame.view * vec4(worldPosition, 1.0)).z;
    float visibility = sunShadow(worldPosition, normal, viewDepth);
    vec3 sun = sea.sunIrradiance.rgb * visibility;
```

**The transfer.** The reflection of the sky stays. The rock stands between the water and the
*sun*, not between the water and the sky. What goes is the glitter, the light in the water's
own color, and that on the foam.

</details>

<a id="spray-rock-checkpoint"></a>

### Checkpoint 4: a shadow

**Work it out:** the top of the rock is 4.5 m above the mean level of the water, and the sun
stands 15° high. How long is the shadow? And in which direction does it fall?

<details>
<summary>Check your answer</summary>

4.5 / tan 15° = 16.8 m, counted from below the top. The sun is straight ahead of you, so it
falls towards you. The top stands 2.4 m behind the middle of the rock, so about half of the
shadow lies on the rock, and the other half on the water.

</details>

Run `GenerateProjects.bat`, build and run. The glitter of the sun has a dark gap in front of
the rock, and the waves run through it.

- Set **Sun elevation** to 60. The shadow leaves the water. Almost all of it lies on the rock.
- Set the elevation back to 15 and the azimuth to 90. The sun is on your right, and the
  shadow on the left. The left side of the rock is dark: it lies in its own shadow.

Set the azimuth back to 0.

Have you typed [Chapter 62](62-Better-Clouds.md)? Its [section 9](BetterCloudsTheirShade.md#9-when-you-reach-the-sea-and-if-you-have-the-fog) has the lines with which the clouds
shade this sea. The water already dims its glitter under a cloud, and it must not do so twice.

If the rock has a shadow on itself but the water has none, the water does not ask, or `sun`
is still the old one. If there is no shadow at all, look whether your function is the last
argument of `RecordShadows`.

One thing is still wrong. A wave runs into the stone, and nothing happens. It comes out
behind the rock as if nothing had been there. Making the waves go *around* a rock is more
than this chapter does ([Where to go from here](SprayTheFoamThatStays.md#where-to-go-from-here)). But the water can splash.

---

Next in this chapter: [Part 2 — Spray](SprayParticles.md).
