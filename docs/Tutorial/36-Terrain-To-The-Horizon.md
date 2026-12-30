# 36 — Terrain to the Horizon

**Chapter 36's pages:** **1. Part 1 — Rings** · [2. Parts 2 and 3 — An island, to the horizon](TerrainAnIsland.md).

**Goal:** ground all the way to the horizon, and you stand on it. One grid is drawn twelve
times around you, each time twice as large. First it lies over hills of noise. On the second
page it becomes an island in its sea, out of a file, and the last ring reaches to where the
sky begins.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, in section 1 | A grid without a vertex buffer | A green field, and its end |
| 2, end of section 1 | Lines on it, and a better place for its corner | You fly, and the field lies still |
| 3, in section 2 | The same grid eleven times more | Green to the horizon, and something wrong with it |
| 4, end of section 2 | What each of the twelve still lacks | Rings |
| 5, end of section 3 | Noise, and a rule for how much of it | Hills |
| 6, end of section 4 | A normal, and light | A landscape |
| 7, in section 5 | A magenta sky, and a repair | Specks, and fewer of them |
| 8, end of section 5 | A repair for the last few | None |
| 9, end of section 6 | The height once more, in C++ | You stand on the ground |
| 10, in [section 8](TerrainAnIsland.md#8-the-heightmap-on-the-gpu) | A reader for the island's file | Its size on the panel |
| 11, end of section 8 | The way to the graphics card | Nothing new, and a check of validation |
| 12, in section 9 | A height for each point of the world | The island, from an odd place |
| 13, in section 9 | The same on the CPU, and a better place | The island from above |
| 14, end of section 9 | The right level for each distance | Mountains that no longer jump |
| 15, end of section 10 | Water | A sea |
| 16, in section 11 | Haze | How far away everything is |
| 17, end of section 11 | A skirt | A horizon |

**ROADMAP:** step 21+ — the `Horizon` demo grows.

**Module:** a class of its own, `Terrain`, in `Source/PillowFort/Demos/Horizon/`.
`HorizonDemo` owns it. Its shaders are in `Shaders/Horizon/`. One function goes elsewhere,
`usd_import::ImportGrayImage16`, because only the importer may include TinyUSDZ.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter) lists what is taught here: rings that double, and why
twelve of them cost twelve times one (section 2); how many squares a wave needs, and how
wide a square can be at a distance (section 3); a normal out of two slopes (section 4);
where a point of the world lies on a map, and a value between four texels (section 9).

**Prerequisites:** [Chapter 35](35-Seeing-Far.md), built and running: its lens, its reversed depth, its
limits. From earlier chapters:

- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer) (the three questions behind a barrier), and Chapter 8, [section
  5](08-Resources-And-Descriptors.md#5-push-constants-the-imgui-slider-path) (push constants).
- Chapter 11, [section 14](11-Meshes.md#14-one-light): the sun in `FrameData`.
- Chapter 15: a picture through TinyUSDZ ([section 4](15-Materials-And-Textures.md#4-reading-a-shader-network-in-the-importer)), its mip levels by blits ([section
  5](15-Materials-And-Textures.md#5-textures-on-the-gpu)), and Fresnel ([section 9](MaterialsShadingAndTangents.md#9-shading-three-brdfs-side-by-side)).
- Chapter 19, [section 1](19-Instancing-And-Indirect.md#1-one-call-many-instances): one draw, many instances.
- Chapter 20, [section 4](20-Compute-Fundamentals.md#4-storage-images): `pcgHash`, and `createDescriptorSets`.
- Chapter 24, sections [4](24-Image-Based-Lighting.md#4-the-diffuse-cube-and-the-switch) and [6](24-Image-Based-Lighting.md#6-the-specular-cube-a-level-per-roughness): the light of the sky at bindings 10 and 11 of set 0.
- Chapter 27, [section 2](27-Grass-Look.md#2-wind): gradient noise. Chapter 28, [section 2](28-Clouds.md#2-fog-measured): how much light is
  left after so many metres of fog.

Sections 1 and 3 add files, so rerun `GenerateProjects.bat` there.

---

## Where this is going

Chapter 35 left you with a camera that sees 200 km, and with nothing to look at. Here comes
the ground, the largest thing in the whole view. **Part 1** makes it out of rings and noise,
and needs no file. **Part 2** lays the rings over a map 33 km wide, with an island on it
that rain has carved. **Part 3** hides the end of the world.

Every run of this chapter is with the sky on: **Sun sky**, and the header closed again
(Chapter 35, section 7). Where a run wants it off, the text says so.

---

<a id="terrain-rings"></a>

# Part 1 — Rings (sections 1–6)

## 1. One grid, from the vertex shader

### A field without a vertex buffer

The ground is a grid of 128 × 128 squares, each made of two triangles, and it comes along
with you. It needs no vertex buffer. You draw 6 · 128 · 128 vertices, and all that the
vertex shader gets is their number, `gl_VertexIndex`. It works out the rest.

**Work it out:** vertices 0 to 5 are the first square, 6 to 11 the second, and so on, row
after row. In which square is vertex 1,000, and which of its six vertices is it?

<details>
<summary>Check your answer</summary>

1,000 / 6 is 166, and 4 is left over. So it is vertex 4 of square 166. A row has 128
squares, so this is square 38 of row 1. (Everything counts from 0.)

</details>

### The class

The ground is a class of its own, as the sky is. Later chapters will ask it how high it is
at some place. It begins small, and grows with the sections. This is `Terrain.h`. (Two of
its includes are for section 8. And where a comment says *ring*, read *grid* for now.)

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 36: the ground to the horizon, as rings of one grid over a 16-bit heightmap
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Horizon/Terrain.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/SceneRenderer.h"
#include "PillowFort/VulkanGraphics/SceneTargets.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include <glm/glm.hpp>
#include <vulkan/vulkan.h>
#include <vma/vk_mem_alloc.h>

#include <array>
#include <cstdint>
#include <vector>

namespace pf::demos::horizon {

// Section 2: every ring is a grid of `cells` x `cells`, and ring 0's cells are `finestCell` metres across. Two
// presets, both reaching 65 km: the full one, and a lighter one for lavapipe, which is a CPU.
struct TerrainPreset
{
    const char* name;
    uint32_t    cells;
    float       finestCell;   // metres
};
inline constexpr std::array<TerrainPreset, 2> TERRAIN_PRESETS{ {
    { "Full", 128, 0.5f },
    { "Low (lavapipe)", 64, 1.0f },
} };

// What the panel changes. The demo keeps it, so it survives Teardown.
struct TerrainSettings
{
    uint32_t preset       = 0;          // section 2: an index into TERRAIN_PRESETS
    bool     showCells    = false;      // section 1: the cell edges as lines
};

// The ground. A demo owns one, as it owns a Sky: Initialize in Setup, Shutdown in Teardown, Record inside
// the scene pass.
class Terrain
{
public:
    Terrain() = default;
    Terrain(const Terrain&) = delete;
    Terrain& operator=(const Terrain&) = delete;

    // Section 1: the pipeline. Section 8: the heightmap, from the file to an image with every mip level, and
    // section 9: the set that points the shaders at it.
    InitializationResult Initialize(const vulkan_graphics::VulkanContext& context, VkPipelineCache pipelineCache,
                                    const vulkan_graphics::SceneFormats& formats,
                                    VkDescriptorSetLayout frameSetLayout);
    void Shutdown();   // the host has idled the device (Chapter 09 section 9); safe after a partial Initialize

    // Inside the scene pass, after the clear to depth 0: every ring in one draw, centred on `ringCenter`.
    void Record(VkCommandBuffer commandBuffer, const vulkan_graphics::SceneRenderer& sceneRenderer,
                uint32_t frameIndex, const TerrainSettings& settings, glm::vec2 ringCenter, bool skyOn) const;

private:
    InitializationResult CreatePipeline(VkDescriptorSetLayout frameSetLayout);   // sections 1, 5, 9

    vulkan_graphics::VulkanContext m_context;                          // copies of borrowed handles
    VkPipelineCache                m_pipelineCache = VK_NULL_HANDLE;   // borrowed
    vulkan_graphics::SceneFormats  m_formats;

    // Section 1: the rings' pipeline. Section 9: its layout gains set 1, the heightmap.
    VkPipelineLayout m_layout   = VK_NULL_HANDLE;
    VkPipeline       m_pipeline = VK_NULL_HANDLE;
};

} // namespace pf::demos::horizon
```

What its shaders have to know fits into push constants. This is the struct for the whole
chapter, so that its layout never changes under a shader. In `HorizonTypes.h` the lines at
the top become

```c
#include "SharedShaderTypes.h"   /* the vec4 and uint aliases, on the C++ side */

#ifdef __cplusplus
    namespace pf::demos::horizon {
    using shared::vec4;
    using shared::uint;
```

under `FlatDraw` comes

```c
/* Chapter 36: what the terrain's shaders draw besides the ground itself, bits of TerrainDraw::flags. */
#define TERRAIN_SHOW_CELLS 1u   /* section 1: every cell's edges, as dark lines */
#define TERRAIN_SHOW_RINGS 2u   /* section 2: a color per ring */
#define TERRAIN_HEIGHTMAP  4u   /* section 9: the heightmap is loaded; without it, section 3's noise alone */
#define TERRAIN_SKY        8u   /* section 10: the engine's sky is on, so the water and the haze can read it */

/* Chapter 36: the terrain's push constants, read by both of its shaders. */
struct TerrainDraw
{
    vec4 rings;       /*  0  x, z: the point the rings are centred on (m); y: ring 0's cell (m); w: cells per side */
    uint ringCount;   /* 16  section 2 */
    uint flags;       /* 20  TERRAIN_* */
    uint padding0;    /* 24  keeps the next vec4 on 16 bytes */
    uint padding1;    /* 28 */
    vec4 heightmap;   /* 32  section 9. x: the map's side (m); y: the height stored as 0 (m); z: the range (m) */
    vec4 sky;         /* 48  section 10. rgb: the sky's color when it is off, linear; w: section 11's haze distance (m) */
};
```

and beside `FlatDraw`'s assert

```c
    static_assert(sizeof(TerrainDraw) == 64, "TerrainDraw layout drifted.");
    static_assert(offsetof(TerrainDraw, heightmap) == 32, "TerrainDraw alignment drifted.");
```

`Terrain.cpp` begins like this, and ends with `} // namespace pf::demos::horizon`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 36: the ground to the horizon, as rings of one grid over a 16-bit heightmap
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Horizon/Terrain.cpp
#include "PillowFort/Demos/Horizon/Terrain.h"

#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"

#include "Horizon/HorizonTypes.h"   // TerrainDraw, shared with the terrain's shaders

namespace pf::demos::horizon {

using namespace vulkan_graphics;
```

**Write it:** `Initialize`, `CreatePipeline` and `Shutdown`. You have done nearly the same
for Chapter 35's flat pipeline. What is different:

- There are no vertex buffers and no attributes. The shaders are `Horizon/Terrain.vert.spv`
  and `Horizon/Terrain.frag.spv`.
- Set 0 comes from the caller. The push constants, a `TerrainDraw`, are for both shaders.
- `GREATER` again. Back faces are culled, because nobody sees the ground from below. The
  front is counter-clockwise.
- `Initialize` keeps copies of what it is given. `Shutdown` sets every member back, so that
  `Initialize` may come again, and does nothing if it never came.

<details>
<summary>The three functions</summary>

```cpp
InitializationResult Terrain::Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                         const SceneFormats& formats, VkDescriptorSetLayout frameSetLayout)
{
    m_context       = context;
    m_pipelineCache = pipelineCache;
    m_formats       = formats;

    return CreatePipeline(frameSetLayout);                                      // section 1
}
```

```cpp
// Section 1: no vertex buffer, as Chapter 25's ground: the vertex shader makes every position from its
// indices. Set 0 is the scene renderer's; section 9 adds set 1, the heightmap. Both shaders read the push
// constants.
InitializationResult Terrain::CreatePipeline(VkDescriptorSetLayout frameSetLayout)
{
    const VkPushConstantRange pushRange{
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        .offset     = 0,
        .size       = sizeof(TerrainDraw),
    };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &frameSetLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    VkPipelineLayout createdPipelineLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.device, &layoutInfo, nullptr, &createdPipelineLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the terrain.");
    }
    m_layout = createdPipelineLayout;

    const GraphicsPipelineDesc desc{
        .vertexShader   = "Horizon/Terrain.vert.spv",
        .fragmentShader = "Horizon/Terrain.frag.spv",
        .colorFormats   = { &m_formats.color, 1 },
        .depthFormat    = m_formats.depth,
        .depthTest      = true,
        .depthWrite     = true,
        .depthCompare   = VK_COMPARE_OP_GREATER,   // Chapter 35 section 6: this demo's depth is reversed
        .cullMode       = VK_CULL_MODE_BACK_BIT,   // the ground is seen from above
        .frontFace      = VK_FRONT_FACE_COUNTER_CLOCKWISE,
        .layout         = m_layout,
        .samples        = m_formats.samples,
    };
    m_pipeline = createGraphicsPipeline(m_context.device, m_pipelineCache, desc);
    if (m_pipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the terrain pipeline failed.");
    }
    return InitializationResult::success();
}
```

```cpp
void Terrain::Shutdown()
{
    const VkDevice device = m_context.device;
    if (device == VK_NULL_HANDLE)
    {
        return;   // Initialize never ran
    }
    vkDestroyPipeline(device, m_pipeline, nullptr);                // section 1
    vkDestroyPipelineLayout(device, m_layout, nullptr);
    m_layout              = VK_NULL_HANDLE;
    m_pipeline            = VK_NULL_HANDLE;
    m_pipelineCache       = VK_NULL_HANDLE;
    m_formats             = {};
    m_context             = {};
}
```

</details>

`Record` runs inside the scene pass:

```cpp
void Terrain::Record(VkCommandBuffer commandBuffer, const SceneRenderer& sceneRenderer, uint32_t frameIndex,
                     const TerrainSettings& settings, glm::vec2 ringCenter, bool skyOn) const
{
    const TerrainPreset& preset = TERRAIN_PRESETS[settings.preset];
    uint32_t flags = 0;
    if (settings.showCells) { flags |= TERRAIN_SHOW_CELLS; }    // section 1
    if (skyOn)              { flags |= TERRAIN_SKY; }           // section 10 reads it

    const TerrainDraw draw{
        .rings     = { ringCenter.x, 32.0f * preset.finestCell, ringCenter.y, static_cast<float>(preset.cells) },   // for now: squares of 16 m
        .ringCount = 1,                                                                 // section 2: 12
        .flags     = flags,
    };
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline);
    sceneRenderer.BindFrameSet(commandBuffer, m_layout, frameIndex);
    vkCmdPushConstants(commandBuffer, m_layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                       sizeof(draw), &draw);

    // Six vertices per cell, one instance: section 2 makes it twelve.
    vkCmdDraw(commandBuffer, 6 * preset.cells * preset.cells, 1, 0, 0);
}
```

For now the squares are 16 m wide, so that you can see the grid from where you start. Their
right width is half a metre, and comes in section 2.

### In the demo

`HorizonDemo.h` gets four pieces:

```cpp
// With the includes:
#include "PillowFort/Demos/Horizon/Terrain.h"

// With the private functions, after DrawDepthReadout:
    void                 DrawTerrainControls();                                // Chapter 36: sections 1, 2, 6, 8, 11

// Under m_sky:
    Terrain                        m_terrain;         // Chapter 36: the ground, to the horizon

// At the end of the class, after m_deltaTime:
    // Chapter 36: the terrain's settings, where its rings are centred, and whether the plates show.
    TerrainSettings m_terrainSettings;
    bool            m_showPlates = false;     // section 1: they stand in the ground now, so off at first
```

In `Setup`, after the flat pipeline and before the sky:

```cpp
    // Chapter 36 section 1: the ground.
    if (auto result = m_terrain.Initialize(m_context.vulkan, m_context.pipelineCache, m_context.formats,
                                           m_sceneRenderer.FrameSetLayout());
        !result)
    {
        return result;
    }
```

In `Teardown`, after the sky:

```cpp
    m_terrain.Shutdown();                                                        // Chapter 36 section 1
```

And in `Record`, right under `clearDepth`, so that it is tested against the far plane like
everything else:

```cpp
    // Chapter 36 section 1: the ground, after the clear to 0, and before the plates.
    m_terrain.Record(commandBuffer, m_sceneRenderer, frame.frameIndex, m_terrainSettings,
                     { m_cameraTransform.translation.x, m_cameraTransform.translation.z },
                     frame.sky.mode != SkyMode::Off);
```

### The shaders

The fragment shader has one green for now:

```glsl
// Shaders/Horizon/Terrain.frag.glsl - Chapter 36: the ground lit by the sun and the sky, the sea wherever the
// ground is below 0, and haze toward the horizon. Linear values.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"   // frame.cameraPosition, and section 4's sun and ambient light
#include "HorizonTypes.h"    // TerrainDraw

layout(push_constant) uniform TerrainBlock
{
    TerrainDraw terrain;
};

layout(location = 0) in vec3  worldPosition;
layout(location = 3) in vec2  cellPosition;

layout(location = 0) out vec4 outColor;

void main()
{
    vec3 color = vec3(0.10, 0.18, 0.06);   // section 4 lights it; for now, one green

    outColor = vec4(color, 1.0);
}
```

<a id="ch36-grid"></a>

### Attempt CH36-grid: a field out of a number

`Shaders/Horizon/Terrain.vert.glsl` begins like this:

```glsl
// Shaders/Horizon/Terrain.vert.glsl - Chapter 36: the ground, as rings of one grid around the camera. Every
// position comes from gl_VertexIndex alone; from section 2, gl_InstanceIndex says which ring.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"   // set 0 binding 0: frame.viewProjection, frame.cameraPosition
#include "HorizonTypes.h"    // TerrainDraw

layout(push_constant) uniform TerrainBlock
{
    TerrainDraw terrain;
};

layout(location = 0) out vec3  worldPosition;   // as drawn: section 10 flattens the sea to 0
layout(location = 3) out vec2  cellPosition;    // in the ring's own cells: whole numbers at the vertices

// Two triangles per cell, counter-clockwise seen from above (Chapter 25's grass ground).
const ivec2 CORNERS[6] = ivec2[](ivec2(0, 0), ivec2(0, 1), ivec2(1, 0), ivec2(1, 0), ivec2(0, 1), ivec2(1, 1));
```

Write its `main`.

- `terrain.rings` has the point around which the grid lies in *x* and *z*. In *y* it has the
  width of a square in metres, and in *w* how many squares there are in a row.
- Find the square and the vertex. `CORNERS` says for each of the six where it stands in its square.
- `cellPosition` is the vertex counted in squares, from the corner of the grid. So it is a
  whole number at each vertex.
- The *middle* of the grid lies at `terrain.rings.xz`. The ground is flat, at the height 0.

**Acceptance:** Checkpoint 1.

**Transfer:** how large would a vertex buffer for this grid be, with one position for each
of the six vertices? How often would you have to fill it?

<details>
<summary>Hint 1: two divisions</summary>

`/ 6` and `% 6` give the square and the vertex. `/ cells` and `% cells` give its row and its
place in the row.

</details>

<details>
<summary>Hint 2: along which axis</summary>

A row runs along *x*, and the rows follow each other along *z*. An `ivec2` has no *z*. So in
all that counts squares, the second number is the one for *z*.

</details>

<details>
<summary>Hint 3: where the grid begins</summary>

Half of its width before the middle, in both directions. Its width is the number of squares
in a row, times the width of one.

</details>

<details>
<summary>Worked solution: the first <code>main</code></summary>

```glsl
void main()
{
    // Section 1: which cell of the grid, and which of its corners.
    int   cells  = int(terrain.rings.w);
    int   quad   = gl_VertexIndex / 6;
    ivec2 square = ivec2(quad % cells, quad / cells);      // the cell, counted from the corner
    ivec2 vertex = square + CORNERS[gl_VertexIndex % 6];   // the vertex, counted from the corner

    // For now: the grid's corner, half a grid short of the camera.
    float cell   = terrain.rings.y;
    vec2  corner = terrain.rings.xz - 0.5 * cell * float(cells);
    vec2  xz     = corner + cell * vec2(vertex);

    worldPosition = vec3(xz.x, 0.0, xz.y);   // flat, for now: section 3 raises it
    cellPosition  = vec2(vertex);
    gl_Position   = frame.viewProjection * vec4(worldPosition, 1.0);
}
```

**The transfer.** 98,304 vertices of 12 bytes are 1.2 million bytes. And you would fill it
again in each frame in which you move.

</details>

### Checkpoint 1: a field, and its end

Run `GenerateProjects.bat`, build, and start with `--demo Horizon`. Below you lies a green
field. A little below the horizon it ends, 1 km away. Between it and the sky is a strip of
brown. That is what the sky's picture has below its horizon.

**Predict:** you fly at that end with W. What does it do?

<details>
<summary>Check your answer</summary>

It stays where it is on your screen. The grid lies around you, wherever you are, so its end
is always 1 km away.

</details>

If you see no green: look straight down. If there is nothing either, the triangles may run
the wrong way round, and all of them are culled. Check `CORNERS`, and *x* against *z*.

### Lines on the field

One green does not tell you how you move. So draw the edges of the squares. `cellPosition`
is a whole number at each vertex, so its fraction says how far away the next edge is, in
squares. `fwidth` says how much `cellPosition` changes from one pixel to the next. Divide
the one by the other, and you have the distance in pixels. So a line is about one pixel
wide, however large the square looks. In `Terrain.frag.glsl`, above the last line of `main`:

```glsl
    // Section 1: dark lines along every cell edge, about a pixel wide whatever the cell's size on screen:
    // fwidth is how far cellPosition changes across one pixel.
    if ((terrain.flags & TERRAIN_SHOW_CELLS) != 0u)
    {
        vec2  toEdge = abs(fract(cellPosition + 0.5) - 0.5) / max(fwidth(cellPosition), vec2(1e-6));
        float line   = 1.0 - clamp(min(toEdge.x, toEdge.y), 0.0, 1.0);
        color *= 1.0 - 0.75 * line;
    }
```

The panel gets a group for the ground, with a switch for the lines and one for Chapter 35's
plates. They hang in the air now, and in section 3 some of them will stand in a hill. So
they are only drawn when you ask for them. In `Record`:

```cpp
    // Chapter 35 section 3: the plates, through Chapter 19's batches, with this demo's pipeline. Chapter 36
    // section 1: only while the panel shows them, since they would stand in the ground.
    if (m_showPlates)
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_flatPipeline);
        m_sceneRenderer.BindFrameSet(commandBuffer, m_flatLayout, frame.frameIndex);
        m_sceneRenderer.RecordBatches(commandBuffer, frame.frameIndex, DrawList::Scene,
                                      [&](VkCommandBuffer cb, const DrawRun& run) {
            vkCmdSetCullMode(cb, run.doubleSided ? VK_CULL_MODE_NONE : VK_CULL_MODE_BACK_BIT);
            vkCmdSetFrontFace(cb, m_sceneRenderer.FrontFace(run));
            const FlatDraw draw{ .baseColor = m_materialColors[run.material] };
            vkCmdPushConstants(cb, m_flatLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(draw), &draw);
        });
    }
```

`DrawPanel` becomes

```cpp
void HorizonDemo::DrawPanel()
{
    // Horizon draws no Camera window (section 1), so its panel takes that window's place, under Frame.
    if (debug_panels::beginDemoPanel("Horizon", debug_panels::DemoPanelSlot::BelowFrame))
    {
        DrawTerrainControls();   // Chapter 36 section 1
        DrawCameraControls();    // Chapter 35 sections 1, 4
        if (m_showPlates)        // Chapter 36 section 1: the plates' readout, while they show
        {
            DrawDepthReadout();  // Chapter 35 section 6
        }
    }
    ImGui::End();
}
```

and the group is

```cpp
// Chapter 36 section 1: the terrain's group, at the top of the panel.
void HorizonDemo::DrawTerrainControls()
{
    ImGui::SeparatorText("Terrain");
    ImGui::Checkbox("Show cell edges", &m_terrainSettings.showCells);
    ImGui::SameLine();
    ImGui::Checkbox("Show the plates", &m_showPlates);
}
```

**Predict:** build, run, switch on **Show cell edges**, and fly with W. Which way do the lines move?

<details>
<summary>What you see</summary>

They do not move at all. You fly at 50 m/s, and the lines stand on your screen as if you
hung in the air. The grid comes along with you, and so does every line of it.

</details>

### Where the corner may be

**Work it out:** the grid has to come along. Its lines have to stay where they are on the
ground. How do you get both?

<details>
<summary>Check your answer</summary>

Let it move by whole squares only. Then each vertex jumps to where its neighbour was, and
nobody sees a difference. In `main`, in place of the four lines from "For now" on:

```glsl
    // Section 1: the grid's corner, half a grid short of the camera, snapped down to a whole number of
    // cells as Chapter 26's ground is, so the grid stays put under the camera until it has moved a cell.
    float cell   = terrain.rings.y;
    ivec2 corner = ivec2(floor(terrain.rings.xz / cell)) - cells / 2;

    ivec2 lattice = corner + vertex;   // the vertex, in this ring's cells from the origin
    vec2  xz      = vec2(lattice) * cell;
```

`lattice` counts the squares from the origin of the world. So a vertex always stands on one
of the same points, wherever you are.

</details>

### Checkpoint 2: the field lies still

Build and run, and switch the lines on again. Now they come towards you and pass below you.
Climb to about 500 m with E, and watch the far end of the field while you fly: it moves on
in steps of 16 m.

---

## 2. Twelve rings

### Each ring twice the size

**Work it out:**

1. You want ground out to 65 km on every side, in squares of half a metre. How many squares
   does one grid need in a row, and how many in all?
2. Or you keep the 128 in a row, and make them wider. How wide? What is wrong with that?

<details>
<summary>Check your answers</summary>

1. 262,144 in a row, and 69 thousand million in all.
2. 1,024 m. That reaches the horizon. But near you the ground has no shape at all: one
   single square, from here to the next village.

</details>

Near squares have to be small. Far ones may be large, because they look small. So take the
same grid twelve times. Each time the squares are twice as wide, and so the grid reaches
twice as far:

![The ground's rings seen from above: ring 0 around the camera, ring 1 around it, ring 2 around that. Each is the same grid, twice the size of the ring inside it.](images/rings-around-the-camera.svg)

These are the **rings**. Ring *L* has squares of the width

$$
s_L = s_0 \cdot 2^L
$$

and reaches 64 of them from its middle.

**Work it out:** *s*₀ is half a metre. How far does ring 0 reach, and how far does ring 11?

<details>
<summary>Check your answer</summary>

32 m. Ring 11 has squares of 1,024 m, and reaches 64 of them: 65,536 m.

</details>

All rings use the same vertex numbers. So they are one draw with twelve instances, and
`gl_InstanceIndex` says which ring it is. That makes 1.2 million vertices, twelve times one
grid, for a view that is 2,048 times as wide.

### Each ring on its neighbour's vertices

Where ring *L* ends, ring *L* + 1 goes on, and the two have to meet. In section 1 the corner
moved by whole squares. **Work it out:** is that still enough? You are at *x* = 1,235.2.
Ring *L* has squares of 1 m, ring *L* + 1 has squares of 2 m, and both have 128 in a row.
Where does ring *L* begin? And where does its neighbour have vertices?

<details>
<summary>Check your answer</summary>

It begins at 1,235 − 64 = 1,171. Its neighbour has vertices at the even metres. So the edge
of ring *L* runs through the middle of its neighbour's squares.

Snap it to an *even* number of its own squares, 1,234 − 64 = 1,170. Then every second vertex
on its edge is a vertex of its neighbour as well, and those between lie halfway along one of
its neighbour's edges.

![From above, the edge where ring L, with fine cells, meets ring L + 1, whose cells are twice as big: every other vertex of ring L is a vertex of ring L + 1, and the ones between lie halfway along one of its cell edges.](images/where-two-rings-meet.svg)

(64 has to be even for that, too. So a ring needs a multiple of four squares in a row.)

</details>

These two functions of `Terrain.vert.glsl` say that, above `main`:

```glsl
// Section 2: ring L's cell, in metres: ring 0's, doubled L times. A power of two times 0.5 or 1, so every
// position below, a whole number of cells, is exact in a float, and a vertex two rings share is the same
// float in both. The doubling is a shift: exp2 is allowed to be a little off, and would break that.
float ringCell(uint level)
{
    return terrain.rings.y * float(1u << level);
}

// Section 2: ring L's corner (its smallest x and z), in its own cells from the origin. Half a ring short of
// the centre, snapped down to an even number of cells: a vertex of ring L + 1, whose cells are twice as big.
ivec2 ringCorner(uint level)
{
    vec2 snapped = floor(terrain.rings.xz / (2.0 * ringCell(level)));
    return 2 * ivec2(snapped) - int(terrain.rings.w) / 2;
}
```

In `main`, in place of the lines with `cell` and `corner` and the comment above them:

```glsl
    // Section 2: the instance is the ring.
    ring         = uint(gl_InstanceIndex);
    float cell   = ringCell(ring);
    ivec2 corner = ringCorner(ring);
```

The fragment shader gets the number of the ring, for a view in which each ring has a colour.
It is `flat`, because there is nothing to blend. Under `cellPosition` in the one shader, and
in the other:

```glsl
layout(location = 4) flat out uint ring;        // section 2: which ring, for the ring colors
```

```glsl
layout(location = 4) flat in uint ring;
```

In `Terrain.frag.glsl`, above `main`, and in it above the lines of section 1:

```glsl
// Section 2: one color per ring, repeating every six.
const vec3 RING_COLORS[6] = vec3[](vec3(1.0, 0.25, 0.25), vec3(1.0, 0.8, 0.2), vec3(0.3, 1.0, 0.3),
                                   vec3(0.2, 0.9, 1.0), vec3(0.35, 0.4, 1.0), vec3(1.0, 0.35, 1.0));
```

```glsl
    // Section 2: the debug view, a color per ring.
    if ((terrain.flags & TERRAIN_SHOW_RINGS) != 0u)
    {
        color = mix(color, RING_COLORS[ring % 6u] * 0.5, 0.6);
    }
```

In `Terrain.h`:

```cpp
// Under TERRAIN_PRESETS:
inline constexpr uint32_t TERRAIN_RINGS = 12;   // section 2

// In TerrainSettings, under showCells:
    bool     showRings    = false;      // section 2: a color per ring
    bool     freezeRings  = false;      // section 2: the rings stay put while the camera flies on
```

In `Terrain::Record`:

```cpp
// Under the cells flag:
    if (settings.showRings) { flags |= TERRAIN_SHOW_RINGS; }    // section 2

// In the push constants, in place of the line `for now`, and of 1:
        .rings     = { ringCenter.x, preset.finestCell, ringCenter.y, static_cast<float>(preset.cells) },
        .ringCount = TERRAIN_RINGS,                                                     // section 2

// The draw, in place of section 1's:
    // Section 2: six vertices per cell, a ring per instance, every ring in one draw.
    vkCmdDraw(commandBuffer, 6 * preset.cells * preset.cells, TERRAIN_RINGS, 0, 0);
```

And at the end of `DrawTerrainControls`:

```cpp
    // Section 2: the rings, and the two presets.
    ImGui::Checkbox("Show rings", &m_terrainSettings.showRings);
```

### Checkpoint 3: to the horizon

Build and run. The green reaches the horizon. **Predict** what it looks like with **Show
rings** on. There are twelve rings, in six colours that repeat.

<details>
<summary>What you see, and why</summary>

No rings, but a mixture. All around you, two or more colours are mixed up, and they flicker
when you move.

Each "ring" is still a whole grid. Twelve of them lie under your feet, one on the other, all
at the height 0. So they tie in the depth buffer, as Chapter 35's plates did.

</details>

### The middle of each ring

Every ring but the innermost needs a hole, where the next smaller one lies. A vertex shader
cannot leave a triangle out. But it can put all three of its vertices on one point. A
triangle without an area draws nothing.

<a id="ch36-hole"></a>

### Attempt CH36-hole: the squares under the next ring

Put this into `main`, below the line with `corner`: if the square of this vertex lies under
the next smaller ring, all six of its vertices go to one point, `vertex = square`.

- `square` counts in this ring's squares, from this ring's corner.
- `ringCorner(ring - 1u)` counts in the *other* ring's squares, which are half as wide, and
  from the origin of the world.
- Ring 0 has no smaller one.
- Try it on paper first. You are at *x* = 1,234.5. Ring 0 begins at 2,404 of its half
  metres, and ring 1 at 1,170 of its metres. Which of ring 1's squares 0 to 127 are covered?

**Acceptance:** Checkpoint 4.

**Transfer:** how much of a ring is covered? Which work does the hole save the graphics
card, and which not?

<details>
<summary>Hint 1: one way of counting</summary>

Bring the other corner into this ring's squares, and count it from this ring's corner. Then
you can compare it with `square`.

</details>

<details>
<summary>Hint 2: how wide the covered part is</summary>

The smaller ring is `cells` of its own squares wide. In this ring's squares that is half as many.

</details>

<details>
<summary>Hint 3: comparing two numbers at once</summary>

`all(greaterThanEqual(a, b))` is true if both numbers of *a* are at least as large as those
of *b*. `lessThan` is the other one.

</details>

<details>
<summary>Worked solution: the hole</summary>

```glsl
    // Section 2: the cells the ring inside covers, a block cells/2 across, are collapsed: all six of their
    // vertices go to one point, and a triangle with no area draws nothing.
    if (ring > 0u)
    {
        ivec2 inner = ringCorner(ring - 1u) / 2 - corner;   // the inner ring's corner, in this ring's cells
        if (all(greaterThanEqual(square, inner)) && all(lessThan(square, inner + cells / 2)))
        {
            vertex = square;
        }
    }
```

On paper: 2,404 half metres are 1,202 m. Less 1,170 that is 32. The smaller ring is 64 m
wide, so squares 32 to 95 are covered, the middle half. No square is covered by half,
because ring 0's corner is always at an even number.

**The transfer.** A quarter: half of it in each direction. The rasterizer has that much less
to do. The vertex shader does not notice. It works out the vertices in the hole as well, and
nearly a quarter of its work is for nothing.

</details>

### Holding the rings still

From where you are, the rings always look the same. To see them as they are, hold them still
and fly away. In `HorizonDemo.h`, between the two members of section 1:

```cpp
    bool            m_presetChosen = false;   // section 2: Setup picks the preset once, by the device
    glm::vec2       m_ringCenter{ 0.0f };     // section 2: the camera's x and z, unless the rings are frozen
```

In `Update`, right after `KeepCameraInBounds`:

```cpp
    if (!m_terrainSettings.freezeRings)   // Chapter 36 section 2: the rings follow the camera, unless frozen
    {
        m_ringCenter = { m_cameraTransform.translation.x, m_cameraTransform.translation.z };
    }
```

In `Record`, in place of section 1's call:

```cpp
    m_terrain.Record(commandBuffer, m_sceneRenderer, frame.frameIndex, m_terrainSettings, m_ringCenter,
                     frame.sky.mode != SkyMode::Off);
```

And in the panel, under "Show rings":

```cpp
    ImGui::SameLine();
    ImGui::Checkbox("Freeze rings", &m_terrainSettings.freezeRings);
```

### A lighter preset

`TERRAIN_PRESETS` has a second row, with a quarter of the vertices. It is for a driver such
as lavapipe, which does the work of a graphics card on the processor. `Setup` takes it if it
finds one, before the terrain's `Initialize`:

```cpp
    // Chapter 36 section 2: lavapipe, which is a CPU, starts on the light preset, a GPU on the full one;
    // only the first time, so the panel's choice survives switching demos.
    if (!m_presetChosen)
    {
        VkPhysicalDeviceProperties device{};
        vkGetPhysicalDeviceProperties(m_context.vulkan.physicalDevice, &device);
        m_terrainSettings.preset = device.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU ? 1u : 0u;
        m_presetChosen           = true;
    }
```

and the panel lets you choose:

```cpp
    if (ImGui::BeginCombo("Preset", TERRAIN_PRESETS[m_terrainSettings.preset].name))
    {
        for (uint32_t preset = 0; preset < TERRAIN_PRESETS.size(); ++preset)
        {
            if (ImGui::Selectable(TERRAIN_PRESETS[preset].name, preset == m_terrainSettings.preset))
            {
                m_terrainSettings.preset = preset;
            }
        }
        ImGui::EndCombo();
    }
```

### Checkpoint 4: rings

Build, run, and switch on **Show rings**. There are bands of colour now, one behind the
other. **Predict** before you look closely: on flat ground, the far edge of each ring is
twice as far away as that of the one before it. How tall is each band on the screen,
compared with the one before it?

<details>
<summary>Check your answer</summary>

Half as tall. In a window of 720 lines you are 100 m up, and what is *r* metres away stands
100 / *r* · 623 pixels below the horizon. The far edges are 256 m, 512 m, 1,024 m, 2,048 m
away, so they stand 244, 122, 61 and 30 pixels below it. The bands between them are 122, 61
and 30 pixels tall. (The nearest band is cut off by the lower edge of the window.)

</details>

Now look at them from outside:

1. Switch on **Freeze rings**, and click on the scene.
2. Hold Shift and D until *x* is about 500. That takes two and a half seconds.
3. Hold Shift and E until you stop at 1,400 m.
4. Look straight down.

You see squares inside squares, each twice as large as the one in it. Their middle is half a
kilometre to your left, where you were. Switch **Freeze rings** off, and they jump back
under you.

---

## 3. Height, and the rule for detail

### Octaves of noise

Chapter 27's gradient noise is a smooth wave that goes up and down by about 0.7. One of them
is a gentle bump. For hills you need several, each half as long and half as tall as the one
before. These are called **octaves**. Here the first is 8,192 m long, and each one is the
noise times 0.05 of its length.

**Work it out:** how tall is the first octave at most? How tall can all thirteen be
together? And how long is the last?

<details>
<summary>Check your answers</summary>

0.05 · 0.7 · 8,192 m = 287 m, up and down. Each next one is half of that, so all together
are less than twice the first, 573 m. The last is 8,192 / 2¹² = 2 m long.

</details>

The height is an include, `Shaders/Horizon/TerrainHeight.glsl`, because other shaders will
ask for it, too. It begins with the noise:

```glsl
// Shaders/Horizon/TerrainHeight.glsl - Chapter 36: the ground's height at any point, as the rings draw it.
// An include: Terrain.vert.glsl includes it after its TerrainDraw block, named `terrain`, which it reads.
// Terrain.cpp keeps a copy on the CPU (Terrain::HeightAt); change one and you must change the other.
#ifndef PF_HORIZON_TERRAIN_HEIGHT_GLSL
#define PF_HORIZON_TERRAIN_HEIGHT_GLSL

#include "Random.glsl"   // pcgHash

// Section 3: the gradient at each lattice point, one of eight: the four axes and the four diagonals. A table,
// where Chapter 27's noise took the cosine and sine of a hashed angle, so that the CPU's copy finds exactly
// the same numbers.
const vec2 GRADIENTS[8] = vec2[](
    vec2(1.0, 0.0), vec2(-1.0, 0.0), vec2(0.0, 1.0), vec2(0.0, -1.0),
    vec2(0.70710678, 0.70710678), vec2(-0.70710678, 0.70710678),
    vec2(0.70710678, -0.70710678), vec2(-0.70710678, -0.70710678));

vec2 latticeGradient(ivec2 point)
{
    return GRADIENTS[pcgHash(uint(point.x) ^ pcgHash(uint(point.y))) & 7u];
}

// Section 3: Chapter 27's gradient noise, in about [-0.7, 0.7], with the table's gradients.
float gradientNoise(vec2 p)
{
    ivec2 cell = ivec2(floor(p));
    vec2  f    = fract(p);
    vec2  u    = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);

    float a = dot(latticeGradient(cell + ivec2(0, 0)), f - vec2(0.0, 0.0));
    float b = dot(latticeGradient(cell + ivec2(1, 0)), f - vec2(1.0, 0.0));
    float c = dot(latticeGradient(cell + ivec2(0, 1)), f - vec2(0.0, 1.0));
    float d = dot(latticeGradient(cell + ivec2(1, 1)), f - vec2(1.0, 1.0));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}
```

There is one change against Chapter 27. The direction at each point of the lattice comes out
of a table with eight entries, and not from a sine and a cosine. In section 6 the CPU has to
find the same heights, and its sine is not the same down to the last bit.

### How many cells a wave needs

(A **cell** is a square of the grid. The code calls them so.) The rings know the height only
at their vertices, and draw straight lines between them. **Work it out:** a wave is 8 m
long. What becomes of it if the cells are 8 m wide? 6 m? 4 m?

<details>
<summary>Check your answers</summary>

- 8 m: each vertex meets the wave at the same point. All have the same height, and there is no wave.
- 6 m: the vertices draw a wave that is 24 m long. It is not in the ground at all. This is
  called **aliasing**.
- 4 m: two vertices for each wave. If they meet its crests, you see it whole. If they meet
  it halfway between, you see nothing.

</details>

So a wave has to go before it comes to that. This is the rule: an octave is whole as long as
four cells or more fit into its length. When only two fit, it is gone. In between it fades.

For that you need to know how wide the cells are. Do not ask the ring for it. Where two
rings meet they share vertices, and have to agree how high these are. So ask for the
*distance* from the middle, and take the widest cell that there can be.

**Work it out:** ring *L* begins where ring *L* − 1 ends. How many of ring *L*'s cells is
that away from the middle? (The snap can take one of them away.) So how wide can a cell be
at most, 1 km away from you?

<details>
<summary>Check your answer</summary>

Ring *L* − 1 reaches 64 of its own cells, and that is 32 of ring *L*'s. Less one that makes
31. So at the distance *d* a cell is at most *d* / 31 wide: 32 m at 1 km. And it is never
narrower than those of ring 0. With *N* cells in a row:

$\displaystyle c(d) = \max\left(s_0,\ \frac{d}{N/4 - 1}\right)$

</details>

<a id="ch36-detail-rule"></a>

### Attempt CH36-detail-rule: no more detail than the cells can hold

Write the rest of `TerrainHeight.glsl`:

```glsl
float cellSizeAt(vec2 xz);                                    // how wide a square can be at xz, at most, in metres
float noiseOctaves(vec2 xz, float wavelength, int octaves);   // so many octaves, the first of them so long
float terrainHeight(vec2 xz);                                 // the ground: 13 octaves, from 8,192 m on
```

- The distance is the larger one of the two along *x* and along *z*, because rings are
  square. (Do not call it `distance`. GLSL has a function of that name.)
- `terrain.rings` has all that you need: the middle, ring 0's cell in *y*, and *N* in *w*.
- An octave adds `0.05 * wavelength * gradientNoise(xz / wavelength)`, times its strength.
  The strength is 0 when two cells fit into the wave, 1 when four fit, and goes up with
  `smoothstep` in between. The next octave is half as long.
- Once one octave has gone, all the later ones have gone, too.

**Acceptance:** Checkpoint 5. And on paper: what is left of the octaves of 128 m and of 64
m, 1 km away from you?

**Transfer:** can a hill in the distance change its shape while you stand still? And while you fly?

<details>
<summary>Hint 1: from two cells to four</summary>

`smoothstep(a, b, x)` is 0 below *a* and 1 above *b*. All three are in metres here: two
cells, four cells, and the length of the wave.

</details>

<details>
<summary>Hint 2: the middle</summary>

`abs(xz - terrain.rings.xz)` has both distances.

</details>

<details>
<summary>Hint 3: when to stop</summary>

`break` as soon as the strength is 0.

</details>

<details>
<summary>Worked solution: <code>cellSizeAt</code>, <code>noiseOctaves</code>, <code>terrainHeight</code></summary>

```glsl
// Section 3: the size of the largest cell the rings draw at xz. A point at distance d from the rings' centre,
// along x or z, whichever is further, lies in a ring whose cells are at most d / (N/4 - 1) across, and never
// finer than ring 0's.
float cellSizeAt(vec2 xz)
{
    vec2  offset = abs(xz - terrain.rings.xz);
    float reach  = max(offset.x, offset.y);   // not `distance`, which would shadow GLSL's built-in distance()
    return max(terrain.rings.y, reach / (terrain.rings.w / 4.0 - 1.0));
}

// Section 3: octaves of noise, from `wavelength` down, each half as long and half as tall as the one before;
// an octave stands about a thirtieth of its wavelength above or below. An octave is drawn at full strength
// while it spans four or more cells, and fades out by the time it spans two, the fewest that can draw a
// wave at all. The octaves get shorter, so once one has gone, every later one has too.
float noiseOctaves(vec2 xz, float wavelength, int octaves)
{
    float cell   = cellSizeAt(xz);
    float height = 0.0;
    for (int octave = 0; octave < octaves; ++octave)
    {
        float strength = smoothstep(2.0 * cell, 4.0 * cell, wavelength);
        if (strength <= 0.0)
        {
            break;
        }
        height    += strength * 0.05 * wavelength * gradientNoise(xz / wavelength);
        wavelength *= 0.5;
    }
    return height;
}

// The ground's height at xz: thirteen octaves, 8,192 m down to 2 m.
float terrainHeight(vec2 xz)
{
    return noiseOctaves(xz, 8192.0, 13);
}

#endif
```

At 1 km the cells are 32.3 m wide, so an octave is gone below 64.5 m and whole from 129 m
on. The one of 128 m has 0.999 of its strength, and the one of 64 m is gone.

**The transfer.** Not while you stand still. The vertices stay at their places, and the
strength depends on the distance alone. When you fly, the distances change. So a hill gets a
little more detail as you come closer.

</details>

`Terrain.vert.glsl` includes the file under its push constants:

```glsl
#include "TerrainHeight.glsl"   // section 3: terrainHeight, which reads `terrain`
```

In `main`, below the line with `xz`:

```glsl
    float height  = terrainHeight(xz);
```

and in place of the line that sets `worldPosition`:

```glsl
    worldPosition = vec3(xz.x, height, xz.y);
```

Remember where these two stand. In the next sections, all that changes the height comes
**between** them. What stands below the second one changes a number that nobody draws, and
nothing tells you.

### Checkpoint 5: hills

Run `GenerateProjects.bat`, build and run. The green goes up and down, but without light it
is hard to see. Switch on **Show cell edges** and **Show rings**: the grid lies over hills
now, and in each ring it is twice as coarse as in the one before.

You can fly through a hill. Section 6 will stop that. And if you left the rule out, you
would hardly notice it here: these waves are so flat that a hill jumps by about a pixel at
most when it goes from one ring to the next. The island of Part 2 is not so kind.

---

## 4. Normals and light

### The slope

**Work it out:** you take the height one step to the right of a vertex, less the height one
step to the left. Call that `dx`. The same along *z* is `dz`. A step is `apart` metres long.
What is the normal? Check it with flat ground, and with ground that rises to the right.

<details>
<summary>Check your answer</summary>

`normalize(vec3(-dx, 2.0 * apart, -dz))`. The two points are two steps away from each other.
Flat ground gives (0, 1, 0). Where the ground rises to the right, `dx` is positive, and the
normal leans to the left.

</details>

A step is one cell. But which cell? Where two rings meet, they share vertices, and each ring
works out a normal for them. **Work it out:** what would you see if each ring took its own
cell as the step? What do you take instead?

<details>
<summary>Check your answer</summary>

A step of one ring is twice as long as one of the other. So a shared vertex would get two
normals, and the border would be a faint line in the light. `cellSizeAt` depends on the
place alone, and gives both rings the same step.

</details>

In `main`, between the two lines of section 3, and with its output under `worldPosition`:

```glsl
    // Section 4: the slope from four heights a cell apart (Chapter 25 section 3's central differences),
    // with the cell section 3's rule gives here, so neighbouring rings agree along their border.
    float apart = cellSizeAt(xz);
    float dx    = terrainHeight(xz + vec2(apart, 0.0)) - terrainHeight(xz - vec2(apart, 0.0));
    float dz    = terrainHeight(xz + vec2(0.0, apart)) - terrainHeight(xz - vec2(0.0, apart));
    vertexNormal = normalize(vec3(-dx, 2.0 * apart, -dz));
```

```glsl
layout(location = 1) out vec3  vertexNormal;    // section 4
```

### The light

The ground gets the sun that the sky is made with, and the light of that sky from everywhere
else. The flat pipeline never needed a sun, so `Record` does not write one yet. Two
constants go under `SUN_TRAVEL`:

```cpp
// Chapter 36 section 4: the same sun's color, as FrameData wants it: E / pi, so a white surface facing it
// reflects this (Chapter 11). And the ambient light with the sky off, a pale blue.
constexpr glm::vec3 SUN_COLOR{ 0.90f, 0.85f, 0.80f };
constexpr glm::vec3 FLAT_AMBIENT{ 0.20f, 0.25f, 0.32f };
```

and in `Record`, under the call of `makeFrameData` and above `WriteFrameData`:

```cpp
    // Chapter 36 section 4: the light the terrain is shaded with: the sky's sun, and the sky as ambient light
    // when it is on and lights the scene (Chapter 24), else a constant.
    frameData.sunDirection   = glm::vec4(SUN_TRAVEL, 0.0f);
    frameData.sunColor       = glm::vec4(SUN_COLOR, 0.0f);
    frameData.ambientColor   = glm::vec4(FLAT_AMBIENT, 0.0f);
    frameData.ambientMode    = skyLightsScene(frame.sky) ? AMBIENT_SKY : AMBIENT_FLAT;
```

In `Terrain.frag.glsl` there is a new binding under the push constants, and a new input
under `worldPosition`:

```glsl
layout(set = 0, binding = 10) uniform samplerCube skyDiffuse;    // section 4: Chapter 24's light, E / pi
layout(location = 1) in vec3  vertexNormal;
```

What is the ground made of? This function goes above `main`, under `RING_COLORS`. For now
the height and the slope decide: sand near the water, grass, bare rock where it is steep,
and snow on the highest tops. `up` is the *y* of the normal, 1 where it is flat and 0.7 on a
slope of 45°.

```glsl
// Section 4: what the ground is made of, from its height and how steep it is (`up` is the normal's y: 1 on
// the flat, 0 on a cliff). Linear albedos: sand by the sea, grass, rock on the steep, snow on the tops.
vec3 groundAlbedo(float height, float up)
{
    const vec3 SAND  = vec3(0.45, 0.40, 0.28);
    const vec3 GRASS = vec3(0.08, 0.15, 0.04);
    const vec3 ROCK  = vec3(0.22, 0.19, 0.15);
    const vec3 SNOW  = vec3(0.80, 0.82, 0.85);
    vec3 albedo = mix(SAND, GRASS, smoothstep(2.0, 6.0, height));
    albedo      = mix(albedo, ROCK, (1.0 - smoothstep(0.6, 0.75, up)) * smoothstep(1.0, 4.0, height));
    return mix(albedo, SNOW, smoothstep(820.0, 900.0, height) * smoothstep(0.75, 0.85, up));
}
```

(Rock comes in as `up` goes *down* from 0.75 to 0.6. In a `smoothstep` the smaller number
has to stand first, so it is `1.0 - smoothstep(0.6, 0.75, up)`.)

**Write it,** right below: `vec3 lightAt(vec3 N)`, Chapter 11's light for a dull surface.
`frame.sunDirection` is the way that the sunlight *travels*. `frame.sunColor` is what a
white surface that faces the sun sends back. The rest comes from the sky's cube, if
`frame.ambientMode` is `AMBIENT_SKY`, and is `frame.ambientColor` otherwise.

<details>
<summary><code>lightAt</code></summary>

```glsl
// Section 4: Chapter 11's light, for a matte surface facing N: the sun, whose sunColor is already E / pi, and
// the light from everywhere else, which is Chapter 24's sky when it lights the scene.
vec3 lightAt(vec3 N)
{
    vec3 ambient = frame.ambientMode == AMBIENT_SKY ? texture(skyDiffuse, N).rgb : frame.ambientColor.rgb;
    return frame.sunColor.rgb * max(dot(N, -frame.sunDirection.xyz), 0.0) + ambient;
}
```

</details>

In `main`, in place of the line with the one green:

```glsl
    // Section 4: the ground, lit.
    vec3 N     = normalize(vertexNormal);
    vec3 color = groundAlbedo(worldPosition.y, N.y) * lightAt(N);
```

### Checkpoint 6: a landscape

Build and run. The sun stands behind you on the right. The hills are a little brighter where
they face it. All that lies below 2 m is pale: that is the sand, and the light of the blue
sky makes it nearly grey. There is no rock and no snow. No slope here is steep enough, and
no top is high enough.

Climb to 1,400 m with Shift and E, and look a little down. About a third of the ground
before you is pale. To your left and behind you, most of it is. Nearly all of this lies
below 0, and from section 10 on such ground is under water.

If everything is black, `Record` does not write the four lines into `FrameData`.

---

## 5. Cracks between rings

### The vertices in between

Every second vertex on the edge of a ring has no partner in the next ring. It lies halfway
along one of its neighbour's edges (section 2). As long as the ground was flat, that did no
harm. Now the ground has hills, and the rings come apart there. **Predict:** why? And when can
you look through the gap, from the middle of the rings?

<details>
<summary>Check your answer</summary>

The larger ring draws a straight line from one of its vertices to the next. The vertex in
between belongs to the smaller ring, and has its own height, above that line or below it. So
there is a gap between the two rings, a **crack**:

![The border between two rings seen from the side: the coarse ring's edge runs straight from one shared vertex to the next, the fine ring's vertex between them is at the true height above it, and the gap between the two is a crack.](images/a-crack-between-rings.svg)

You stand on the side of the smaller ring. If its vertex is higher, as in the picture, its
own ground hides the gap from you. If it is lower, you look through, under the larger ring,
at what is behind.

</details>

### Seeing them

These cracks are thin. In a window of 720 lines each is about a quarter of a pixel high at
most, in every ring alike. So only here and there does the middle of a pixel fall into one.
To find them, give them a colour that nothing else has. In `HorizonDemo::Record`, in place
of the pale blue:

```cpp
    const VkClearColorValue clearColor{ { 1.0f, 0.0f, 1.0f, 1.0f } };   // for the test only
```

Build, run, and switch the sky **Off**. Look at the ground below the horizon, best in a
screenshot that you enlarge. There are magenta specks along the borders of the rings,
crowded towards the horizon. In a picture of 1280 × 720 there are about a hundred.

<details>
<summary>A script that counts them, if you want the number</summary>

It needs Python with the Pillow package. Give it a screenshot in full size, and the row in
which the horizon is, 360 in a window of 1280 × 720.

```python
# count_magenta.py: python count_magenta.py screenshot.png <the horizon's row>
import sys
from PIL import Image   # pip install pillow

image = Image.open(sys.argv[1]).convert("RGB")
first_row = int(sys.argv[2]) + 3   # three rows below the horizon, so its own line is not counted
found = []
for y in range(first_row, image.height):
    for x in range(image.width):
        r, g, b = image.getpixel((x, y))
        if r > 200 and g < 60 and b > 200:   # magenta: a lot of red and blue, little green
            found.append((x, y))
print(len(found), "magenta pixels below row", first_row, found[:10])
```

</details>

<a id="ch36-rings-with-a-seam-oracle"></a>

### Attempt CH36-rings-with-a-seam-oracle: where the odd vertex belongs

Put this into `main`, below `float height`: a vertex on the outer edge of its ring that has
no partner in the next ring gets a height that closes the crack.

- An edge along *z* is where `vertex.x` is 0 or `cells`. An edge along *x* is where `vertex.y` is.
- `lattice` counts from the origin of the world. Which numbers do the vertices have that the
  next ring has as well?
- Which height closes the gap?

**Acceptance:** Checkpoint 7.

**Transfer:** the corner of a ring lies on two edges at once. Does it move?

<details>
<summary>Hint 1: who has a partner</summary>

The next ring's cells are two of this ring's. So it has a vertex at each *even* number.

</details>

<details>
<summary>Hint 2: the height on a straight line</summary>

Halfway between two points it is the mean of their heights. The two points are this vertex's
neighbours along the edge, one `cell` away on either side.

</details>

<details>
<summary>Hint 3: odd or even</summary>

`(lattice.x & 1) != 0` is true for odd numbers, also for those below 0.

</details>

<details>
<summary>Worked solution: the odd vertices</summary>

```glsl
    // Section 5: on the outer edge, every other vertex has no partner in the ring outside, whose edge runs
    // straight from one of its vertices to the next. Moved onto that straight line, it closes the crack.
    bool onZEdge = vertex.x == 0 || vertex.x == cells;   // on an edge that runs along z: x is first or last
    bool onXEdge = vertex.y == 0 || vertex.y == cells;   // on an edge that runs along x: z is first or last
    if (onXEdge && (lattice.x & 1) != 0)
    {
        height = 0.5 * (terrainHeight(xz - vec2(cell, 0.0)) + terrainHeight(xz + vec2(cell, 0.0)));
    }
    else if (onZEdge && (lattice.y & 1) != 0)
    {
        height = 0.5 * (terrainHeight(xz - vec2(0.0, cell)) + terrainHeight(xz + vec2(0.0, cell)));
    }
```

**The transfer.** No. Both of its numbers are even.

</details>

### Checkpoint 7: hardly any

Build and count again. On a driver that draws on the processor, 155 specks became one. With
your card it may be none or a few. While you fly, a single pixel flashes now and then, each
time somewhere else.

### Pinholes

How can there be a gap, if both rings now have the same line there? Before the graphics card
fills triangles, it rounds every vertex to a fine grid on the screen. The odd vertex lies
*on* the long edge of a triangle of the next ring, but is none of its corners. This is
called a **T-junction**. Once it is rounded, it can be a hair beside that edge.

Two triangles that share an edge, with *both* its ends, are safe from that. Vulkan promises
that a pixel exactly on such an edge is drawn by one of the two. **Work it out:** how could
the gap get such edges?

<details>
<summary>Check your answer</summary>

By a triangle of its own: from one shared vertex through the odd one to the next shared one.
Its two short edges belong to the small ring as well, and its long one to the large ring. On
paper it has no area. But whatever the rounding does, this triangle fills it.

</details>

These triangles are called **seals**. They come after the grid's vertices, in the same draw.
**Work it out:**

1. How many seals does a ring of 128 cells in a row need, and how many vertices do they have?
2. Your pipeline culls back faces. Which side of a seal is its front?

<details>
<summary>Check your answers</summary>

1. One for each two cells on the edge: 64 on each side, 256 in all. That makes 768 vertices,
   6 · *N*. The ring itself has 98,304.
2. It has none. A triangle without an area faces whichever way the rounding turns it. So the
   pipeline would throw some of them away, and with them the pixels that they are there for.

</details>

The simplest way out is not to cull at all. In `CreatePipeline`:

```cpp
        .cullMode       = VK_CULL_MODE_NONE,       // section 5: a seal has no front or back
```

The picture stays the same. A side of a hill that faces away from you has ground in front of
it, and loses the depth test. What you give up is a little of the rasterizer's time.

The draw in `Record` becomes

```cpp
    // Section 2: six vertices per cell, a ring per instance, every ring in one draw. Section 5: and three more
    // for each pair of cells along the outer edge, the seals.
    vkCmdDraw(commandBuffer, 6 * preset.cells * preset.cells + 6 * preset.cells, TERRAIN_RINGS, 0, 0);
```

and in `main`, right below the line with `vertex`:

```glsl
    // Section 5: after the grid's vertices, the seals along the outer edge: for each pair of edge cells, the
    // triangle from one shared vertex through the odd one to the next, which has no area. It is drawn once,
    // and the pipeline does not cull, so which way round it ends up facing does not matter.
    int seal = gl_VertexIndex - 6 * cells * cells;
    if (seal >= 0)
    {
        int pair  = seal / 3;                              // 0 to 2 * cells - 1: cells / 2 pairs on each side
        int side  = pair / (cells / 2);                    // 0: z = 0, 1: x = cells, 2: z = cells, 3: x = 0
        int along = 2 * (pair % (cells / 2)) + seal % 3;   // the pair's shared vertex, the odd one, the next shared
        vertex = side == 0 ? ivec2(along, 0) : side == 1 ? ivec2(cells, along)
               : side == 2 ? ivec2(along, cells) : ivec2(0, along);
    }
```

**Work it out,** to see how this counts: `cells` is 128, and `seal` is 200. Which side is it
on, and which vertex of the ring is it?

<details>
<summary>Check your answer</summary>

`pair` is 66, `side` is 1, and `along` is 2 · 2 + 2 = 6. So it is the vertex (128, 6), on
the side where *x* is largest. It is even, so it is a shared one, the last of its three.

</details>

All that follows in `main` treats it like any other vertex on the edge.

### Checkpoint 8: none

Build and count: none at all. Fly over the hills. No pixel flashes any more. Then put the
pale blue back, `{ 0.45f, 0.60f, 0.80f, 1.0f }`, and switch the sky on.

---

## 6. Standing on it: the CPU's copy

Fly into a hill once more. You are inside it, and look at the ground from below. The camera
should stop above the ground. But the heights are on the graphics card, and the camera is on
the CPU.

**Work it out:** you could copy a height back from the graphics card. What speaks against it?

<details>
<summary>Check your answer</summary>

It would come two frames late, or the CPU would have to wait for it. At 200 m/s you are 7 m
farther after two frames.

</details>

So the CPU works it out itself, with the same function.

**Write it:** `TerrainHeight.glsl` once more, in C++, at file scope in `Terrain.cpp`. Each
line has its partner. GLM has `floor`, `dot`, `mix`, `max` and `smoothstep`, and they mean
the same. `pcgHash` is in `Shaders/Include/Random.glsl`, and a `uint32_t` starts again at 0
when it gets too large, as GLSL's `uint` does. What the shader finds in its push constants,
these functions get as parameters:

```cpp
static uint32_t  pcgHash(uint32_t value);
static glm::vec2 latticeGradient(glm::ivec2 point);
static float     gradientNoise(glm::vec2 p);
static float     cellSizeAt(glm::vec2 xz, glm::vec2 ringCenter, float finestCell, float cells);
static float     noiseOctaves(glm::vec2 xz, float cell, float wavelength, int octaves);   // `cell` is cellSizeAt's, at xz
```

<details>
<summary>The noise in C++</summary>

```cpp
// File scope, above the namespace block. Section 6: TerrainHeight.glsl's noise, on the CPU, line for line.
// Change one and you must change the other.
static uint32_t pcgHash(uint32_t value)   // Random.glsl's
{
    const uint32_t state = value * 747796405u + 2891336453u;
    const uint32_t word  = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

static glm::vec2 latticeGradient(glm::ivec2 point)
{
    static constexpr glm::vec2 GRADIENTS[8] = {
        { 1.0f, 0.0f }, { -1.0f, 0.0f }, { 0.0f, 1.0f }, { 0.0f, -1.0f },
        { 0.70710678f, 0.70710678f }, { -0.70710678f, 0.70710678f },
        { 0.70710678f, -0.70710678f }, { -0.70710678f, -0.70710678f },
    };
    return GRADIENTS[pcgHash(static_cast<uint32_t>(point.x) ^ pcgHash(static_cast<uint32_t>(point.y))) & 7u];
}

static float gradientNoise(glm::vec2 p)
{
    const glm::ivec2 cell = glm::ivec2(glm::floor(p));
    const glm::vec2  f    = p - glm::floor(p);
    const glm::vec2  u    = f * f * f * (f * (f * 6.0f - 15.0f) + 10.0f);

    const float a = glm::dot(latticeGradient(cell + glm::ivec2(0, 0)), f - glm::vec2(0.0f, 0.0f));
    const float b = glm::dot(latticeGradient(cell + glm::ivec2(1, 0)), f - glm::vec2(1.0f, 0.0f));
    const float c = glm::dot(latticeGradient(cell + glm::ivec2(0, 1)), f - glm::vec2(0.0f, 1.0f));
    const float d = glm::dot(latticeGradient(cell + glm::ivec2(1, 1)), f - glm::vec2(1.0f, 1.0f));
    return glm::mix(glm::mix(a, b, u.x), glm::mix(c, d, u.x), u.y);
}

// The shader's cellSizeAt, with what it reads from the push constants passed in: the largest cell the rings
// draw at xz, when they are centred on ringCenter.
static float cellSizeAt(glm::vec2 xz, glm::vec2 ringCenter, float finestCell, float cells)
{
    const glm::vec2 offset = glm::abs(xz - ringCenter);
    const float     reach  = glm::max(offset.x, offset.y);
    return glm::max(finestCell, reach / (cells / 4.0f - 1.0f));
}

// The shader's noiseOctaves, with the cell passed in: cellSizeAt's, at xz.
static float noiseOctaves(glm::vec2 xz, float cell, float wavelength, int octaves)
{
    float height = 0.0f;
    for (int octave = 0; octave < octaves; ++octave)
    {
        const float strength = glm::smoothstep(2.0f * cell, 4.0f * cell, wavelength);
        if (strength <= 0.0f)
        {
            break;
        }
        height     += strength * 0.05f * wavelength * gradientNoise(xz / wavelength);
        wavelength *= 0.5f;
    }
    return height;
}
```

If you change the one, change the other, too.

</details>

`HeightAt` puts it together. It is public in `Terrain.h`:

```cpp
    // Section 6: the ground's height at xz, for rings centred on `ringCenter`: the shaders' noise, copied to
    // the CPU, and from section 9 the CPU's copy of the heightmap's top level. The camera stands on it.
    float HeightAt(glm::vec2 xz, glm::vec2 ringCenter, const TerrainSettings& settings) const;
```

**Write it** at the end of `Terrain.cpp`: the cell at this point, and from that thirteen octaves.

<details>
<summary><code>HeightAt</code>, for now</summary>

```cpp
// Section 6: terrainHeight on the CPU, for rings centred on ringCenter: the octaves fade by the same cell as
// in the shader. Section 9 adds the heightmap.
float Terrain::HeightAt(glm::vec2 xz, glm::vec2 ringCenter, const TerrainSettings& settings) const
{
    const TerrainPreset& preset = TERRAIN_PRESETS[settings.preset];
    const float          cell   = cellSizeAt(xz, ringCenter, preset.finestCell, static_cast<float>(preset.cells));
    return noiseOctaves(xz, cell, 8192.0f, 13);
}
```

</details>

**Write it:** the camera stays 1.5 m above the ground (`GROUND_CLEARANCE`, under
`FLAT_AMBIENT`). This goes to the end of `KeepCameraInBounds`.

- The ground never counts as lower than 0, because in section 10 there will be water.
- The rings lie around the camera, and its new place is `position`. But if they are frozen,
  they lie around `m_ringCenter`. (If they are not frozen, `m_ringCenter` still has its
  value from the last frame at this point.)

<details>
<summary>The two pieces</summary>

```cpp
// Chapter 36 section 6: how far above the ground the camera stays.
constexpr float GROUND_CLEARANCE = 1.5f;   // metres
```

```cpp
    // Chapter 36 section 6: and above the ground, or the sea, by GROUND_CLEARANCE: the ground as the rings
    // draw it, centred on the camera, or where they were frozen.
    const glm::vec2 here   = { position.x, position.z };
    const glm::vec2 center = m_terrainSettings.freezeRings ? m_ringCenter : here;
    const float     ground = std::max(m_terrain.HeightAt(here, center, m_terrainSettings), 0.0f);
    position.y = std::max(position.y, ground + GROUND_CLEARANCE);
```

</details>

And the panel says how high the ground is below you, at the end of `DrawTerrainControls`:

```cpp
    // Section 6: the ground under the camera, from the CPU's copy of its height.
    const glm::vec3& position = m_cameraTransform.translation;
    const float      ground   = m_terrain.HeightAt({ position.x, position.z }, m_ringCenter, m_terrainSettings);
    ImGui::Text("Ground  %.1f m, camera %.1f m above", ground, position.y - std::max(ground, 0.0f));
```

<a id="terrain-rings-checkpoint"></a>

### Checkpoint 9: you stand on it

Build and run. The panel says **Ground 0.0 m, camera 100.0 m above**. (At the origin every
octave is 0.)

- Dive with Shift and Q. You stop, and the panel says 1.5 m.
- Fly on with Shift and W. You ride up over the hills, and never into them. Where the ground
  falls away, you fly on level.
- Switch on **Freeze rings**, click on the scene, fly on for a kilometre, and dive again.
  You stop on the coarse ground that the frozen rings draw there.

---

Next in this chapter: [Parts 2 and 3 — An island, to the horizon](TerrainAnIsland.md).
