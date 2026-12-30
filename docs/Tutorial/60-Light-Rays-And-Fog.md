# 60 — Light Rays and Fog

**Chapter 60's pages:** **1. Sections 1 to 5 — Beams** · [2. Sections 6 to 10 — The air in cells](LightRaysInCells.md) ·
[3. Sections 11 to 14 — What last frame found](LightRaysLastFrame.md).

**Goal:** the air stops being empty. Far walls fade, and the sunlight that comes through a window stands in the room as
a beam. This page gets there the direct way: for every pixel, walk from the eye to the surface and ask at twelve points
whether the sun reaches them. Page 2 asks once for each small cell of air instead and lets every pixel read the answer,
for a fraction of the price. Page 3 keeps the beams still while you walk. The fog is off until you tick a box, so every
picture you had stays as it was.

**Form:** typed into your own program from its own text; one supplied scene, the hall, and one supplied CPU test. Every
name a page tells you to look for stands in your program after Chapter 28 and in the finished reference alike.

**GPU idea:** a 3D picture shaped like what the camera sees. One compute pass lights its cells, a second adds them up
from the camera outward, and a pixel then gets its whole line of sight from one lookup. After that: where was this piece
of air last frame, and what was found there? (Pages 2 and 3. This page needs neither.)

**Read after:** [Chapter 28](28-Clouds.md), with its exit check passed. After page 3, go back to
[Chapter 28's list of where to go next](CloudsTheLightAndTheCost.md#where-to-go-next).

**ROADMAP:** step 21+ — the USD viewer's scenes gain fog, and the sun's light in it.

**Module:** `pf::vulkan_graphics`: a new class `Fog`, and on page 2 `FogCells`; the two shaders that light a surface;
the USD viewer.

**Math:** light that fades by the same share every metre, a share for each direction, and a step that is a fair part of
the whole (this page); distances that grow by a constant factor, and a smooth curve drawn from four neighbours (page 2);
a point seen by two cameras (page 3).

**Prerequisites,** for this page (pages 2 and 3 list their own):

- [Chapter 28, sections 2](28-Clouds.md#2-fog-measured) and [3](28-Clouds.md#3-marching-a-ray): the law of fog, what one
  step of a march sends, and why each ray starts somewhere else; [section 6](28-Clouds.md#6-sunlight): the phase
  function.
- [Chapter 17, sections 6](17-Shadows.md#6-sampling-it-set-0-bindings-3-and-4-and-a-comparison-sampler),
  [11](17-Shadows.md#11-cascaded-shadow-maps) and
  [13](17-Shadows.md#13-choosing-a-cascade-per-pixel-and-hiding-the-seams): the shadow map, its cascades, and
  `selectCascade`.
- [Chapter 16, sections 4](16-Lights.md#4-the-light-buffer) and
  [5](16-Lights.md#5-forward-shading-one-loop-over-the-lights): `lights`, `lightHeader` and `lightIrradiance`; and its
  test room.
- [Chapter 21, section 5](21-GPU-Particles.md#5-drawing-the-particles): the premultiplied blend, and a scope over a
  finished scene.
- [Chapter 22, sections 6](22-Deferred-Shading.md#6-the-lighting-pass),
  [7](22-Deferred-Shading.md#7-the-switch-and-seeing-the-g-buffer) and
  [10](DeferredShadingTiles.md#10-what-stays-forward): the lighting pass, the switch, and the lamps' glow.
- [Chapter 23, sections 7](23-The-Sky.md#7-behind-everything-update-and-draw) and
  [10](23-The-Sky.md#10-the-usd-viewer-a-domes-image-and-the-deferred-path): the sky behind everything, on both routes.
- [Chapter 18, section 5](18-Anti-Aliasing.md#5-resolving-under-dynamic-rendering): a pixel with four samples.
- [Chapter 10, sections 4](10-Cameras-And-Depth.md#4-where-the-camera-is-the-view-matrix) and
  [7](10-Cameras-And-Depth.md#7-the-per-frame-buffer): the view matrix and `FrameData`.

This is where the three pages end:

![The hall at the end of this chapter. Sunlight slants in through tall windows on the right and stands in the room as a wedge of beams; the shade is blue-grey, and the far columns fade into it.](images/60-hall.jpg)

## Where this page's code goes

| File | What sections 2 to 5 do there |
| --- | --- |
| **New:** `Shaders/Include/FogMath.h` | Section 2: the fog's settings, and the law. Section 3: the phase function. Section 4: one function more |
| **New:** `Shaders/Include/FogBlock.glsl`, `Shaders/Include/Fog.glsl` | Section 2: the settings as a shader sees them, and what the air does to a colour. Sections 3 to 5 grow the second one |
| **New:** `Source/PillowFort/VulkanGraphics/Fog.h`, `Fog.cpp` | Section 2: the class that hands the settings to the shaders, and its panel. Section 4: a draw of its own |
| **New:** `Shaders/Fog/FogBackground.vert.glsl`, `FogBackground.frag.glsl` | Section 4: the fog where no surface is |
| `Shaders/Scene/Mesh.frag.glsl`, `Shaders/Scene/DeferredLighting.comp.glsl` | Section 2: two lines in each |
| `Shaders/UsdViewer/LightGlow.vert.glsl` | Section 4: a lamp's glow fades too |
| `Source/PillowFort/VulkanGraphics/SceneRenderer.h`, `SceneRenderer.cpp` | Section 2: the shared set gains a buffer. Section 4: two ways to draw the background |
| `Source/PillowFort/VulkanGraphics/DeferredShading.h`, `DeferredShading.cpp` | Section 2: the lighting pass gets the same buffer |
| `Source/PillowFort/VulkanGraphics/SceneTargets.h`, `SceneTargets.cpp` | Section 4: a scope over a finished scene |
| `Source/PillowFort/Demos/UsdViewer/UsdViewerDemo.h`, `UsdViewerDemo.cpp` | Sections 2 and 4: one member, four calls, the panel |
| `premake5.lua`, `Tests/TutorialHarness/FogTests.cpp` | Section 2: the supplied test. Sections 3 and 4 raise its stage |

Sections 2 and 4 add files, so each runs `GenerateProjects.bat --tutorial-tests` again.

A new function of more than one line, and a declaration with a comment above it, stands between blank lines. The pages
do not say so each time.

## 1. What is left of the wall, and of the sky?

Chapter 28 gave one law for every fog: a metre of it takes the same share of whatever light still arrives. After *d*
metres the share that is left is

$$
T = e^{-\sigma d}
$$

where σ is how much a metre takes. In that chapter σ was the product of a density and an extinction. Here one slider
sets it, and it is called **density, per metre**. This chapter starts at 0.03, close to the 0.04 that Chapter 28 calls
thick fog. Across a hall you can still see through it.

This chapter comes with a hall: `LightHall.usda`, in `Assets/Scenes` on the `start` branch, with its pictures in
`Textures/`, and beside it `make_light_hall.py`, the script that made them all (plain Python 3; its first lines say how to
run it). Build once from the command line, so that the new files are copied to your program (Visual Studio may skip the
copy: Chapter 13, section 6), and open it:

```powershell
& .\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe --demo USD --scene LightHall.usda
```

Under **Sky**, in the Tone mapping window, set **Mode** to "Sun sky" and untick **Light the scene with the sky**: that
light goes through walls, and this hall should be dark. The pictures here have an exposure of +1 and the AgX curve of
[Chapter 59](59-Exposure-That-Adapts.md)'s first page; if you skipped it, set the exposure to +1 and leave the curve.

It is a stone hall 26 metres long with columns, benches and five tall windows on the sunny side. You stand at one end;
the last two columns are 20 metres away. The sun lies on the floor in five bright patches, and between the windows and
the patches there is nothing. The viewer opens in **Orbit**; pick **Fly** in the Camera panel, because this chapter has
you walk and turn. Then press the right button in the picture once, so that the keys go there (Chapter 12,
[section 12](SceneGraphPicking.md#12-the-node-you-click-on)). A left click would pick the wall behind it and outline it. If that
happens, click through a window: there is nothing outside, and the outline goes.

<a id="ch60-sky"></a>

### Attempt CH60-sky: what is left of the sky?

Fill the hall with fog of 0.03 per metre, and the world outside as well. Predict on paper before you read on:

1. How much of its own light do the last columns keep, 20 metres away?
2. Outside a window there is a blue sky. The sky has no distance. How much of its blue is left?
3. What would you see in the window, then? And on a foggy morning in the hills, what does your own eye see when you look
   straight up?

**Acceptance:** a percentage for the columns, a number for the sky, and one sentence about what the two of them say the
fog in a program needs that the law does not give it.

**Transfer:** you want exactly half of the columns' light to arrive. What density is that?

<details>
<summary>Hint 1: one multiplication first</summary>

0.03 × 20 = 0.6. Then *e* to the minus that.

</details>

<details>
<summary>Hint 2: the sky's distance</summary>

Nothing you could type in for the sky is large enough. Try 1 km, then 10 km, and see where it goes.

</details>

<details>
<summary>Hint 3: real fog</summary>

Real air is thick near the ground and thin above it. Look straight up on a foggy morning and you often see blue. The fog
ended.

</details>

<details>
<summary>Worked solution: the columns, the sky, and an end</summary>

1. *e*<sup>-0.6</sup> = 0.549. The columns keep 55 % of their light.
2. After 1 km *e*<sup>-30</sup> is left, a ten-million-millionth. After 10 km there is nothing a float could hold. So
   the sky is gone, sun and clouds with it.
3. In the window you would see the fog's own colour and nothing else, a flat pane. On a real foggy morning you often see
   blue when you look straight up, because real fog is a layer and you look out of the top of it.

So the fog in a program needs an **end**. Section 4 puts one 60 metres in front of the camera: past that the air is
clear. Of the sky, *e*<sup>-1.8</sup> = 17 % is then left, and the sun still shows.

**Answer to the transfer.** *e*<sup>-20σ</sup> = 0.5, so σ = 0.693 / 20 = 0.035 per metre.

</details>

## 2. Even fog

Before the sun comes into it, the plainest fog there is: every metre takes its share of the light, and sends the eye a
little light of its own in return, the same everywhere.

What a metre stops is not gone. Water droplets hardly absorb, so the light goes off in another direction (Chapter 28,
section 2). By the same measure, light from all around is turned into your line of sight. If the light from all around
is the scene's ambient light, then a stretch of fog that lets through the share *T* of what is behind it sends (1 - *T*)
× ambient itself. So a surface arrives at the eye as

$$
\text{seen} = \text{surface} \times T + \text{ambient} \times (1 - T)
$$

Check the ends. No fog, *T* = 1: the surface, untouched. Endless fog, *T* = 0: only the fog's own colour, and it is
never brighter than the light that feeds it.

**Where to do it.** There are two places. One pass over the finished picture could read the depth of every pixel and mix
the fog in. Or each surface can fog itself, at the end of its own shader. With 4x MSAA an edge pixel holds a near
surface and a far one, and one pass over the picture has one distance for both; a surface that fogs itself knows its
own. So the surfaces do it, and the function they call lives in one shared file.

**What the shaders need.** The fog's settings go into a small uniform buffer, and every shader that draws a scene must
be able to read it. That is what set 0 is for. Bindings 5 to 9 are taken by Chapter 22's lighting pass, 10 to 12 by
Chapter 24's sky light, and later chapters use the numbers up to 15. The fog takes **16**, and page 2 takes 17.

**This is `Shaders/Include/FogMath.h`,** the settings and the arithmetic, one text for both languages as in Chapter 8,
section 8. It has functions in it as well as a struct: in C++ they are `inline` and borrow `exp`, `log` and `sqrt` from
the standard library, in GLSL those are built in. The struct already holds every number this chapter will need, so that
you type it once; the comments say which section reads what.

```c
/* Shaders/Include/FogMath.h - Chapter 60: the fog's settings and its arithmetic, one text for GLSL and C++. */
#ifndef PF_FOG_MATH_H
#define PF_FOG_MATH_H

#include "SharedShaderTypes.h"   /* mat4, vec4, uint */

/* FogData::flags. */
#define FOG_NOISE      1u   /* start each pixel's steps somewhere else (section 5) */
#define FOG_CELLS      2u   /* read the block of cells instead of asking along every ray (section 9) */
#define FOG_SMOOTH     4u   /* read it along a cubic curve (section 9) */
#define FOG_SHOW_SLICE 8u   /* show one slice of the block instead of the scene (section 7) */

#ifdef __cplusplus
    #include <cmath>
    #define PF_FOG_FUNCTION inline
    namespace pf::shared {
    using vec3 = glm::vec3;   /* for the functions only: a vec3 in a struct would not lie as std140 lays it */
    using std::exp;
    using std::log;
    using std::sqrt;
#else
    #define PF_FOG_FUNCTION
#endif

/* Everything the shaders ask about the fog. GLSL: FogBlock, std140, set 0 binding 16. A density of 0 is no fog, and so it
   stays in every demo that never calls SceneRenderer::WriteFog. Each comment names the section that first reads the field. */
struct FogData
{
    float density;    /*   0  how much of the light a metre takes, per metre; 0 is no fog (section 2) */
    float lean;       /*   4  how far forward a droplet throws the light: 0 every way alike, toward 1 straight on (section 3) */
    uint  steps;      /*   8  questions to the sun along one ray (section 3) */
    float reach;      /*  12  metres in front of the camera where the fog ends (section 4) */
    uint  flags;      /*  16  FOG_* above */
    float slice;      /*  20  which slice FOG_SHOW_SLICE shows (section 7) */
    uint  samples;    /*  24  points asked in every cell (section 10) */
    float newShare;   /*  28  how much of a cell this frame decides; the rest is last frame's (section 11) */
    uint  frame;      /*  32  counts frames, so that the points move (section 11) */
    uint  padding0;
    uint  padding1;
    uint  padding2;
    mat4  lastView;   /*  48  world to view, last frame (section 12) */
    vec4  lastLens;   /* 112  last frame's projection[0][0] and [1][1], and its reach (section 12) */
};                    /* 128 */

#ifdef __cplusplus
    static_assert(sizeof(FogData) == 128 && offsetof(FogData, lastView) == 48, "FogData layout drifted.");
#endif

/* Chapter 28 section 2's law: the share of the light that gets through `metres` of fog. */
PF_FOG_FUNCTION float fogTransmittance(float density, float metres)
{
    return exp(-density * metres);
}

#ifdef __cplusplus
    }
#endif

#endif
```

**You can test this file right away.** The supplied test, at the end of this section, needs nothing else. Do what it
says there, and then come back. When you reach it again, generate and run it once more, because new files have come in
by then.

**This is `Shaders/Include/FogBlock.glsl`,** the same struct as a shader sees it:

```glsl
// Shaders/Include/FogBlock.glsl - Chapter 60: set 0, binding 16, as SceneRenderer lays it out. Chapter 22's lighting set
// has the same number free, so one include serves both.
#ifndef PF_FOG_BLOCK_GLSL
#define PF_FOG_BLOCK_GLSL

#include "FogMath.h"

layout(std140, set = 0, binding = 16) uniform FogBlock { FogData fog; };

#endif
```

**This is `Shaders/Include/Fog.glsl`,** what the air does to a colour. `fogTo` answers for the way to one point: the
light the air sends, and the share it lets through. `applyFog` uses the answer. For now it wants to know nothing about
where on the screen the pixel is; section 5 does.

```glsl
// Shaders/Include/Fog.glsl - Chapter 60: the fog between the eye and a point. Include it after FrameBlock.glsl, Lights.glsl
// and Shadows.glsl, whose names it uses.
#ifndef PF_FOG_GLSL
#define PF_FOG_GLSL

#include "FogBlock.glsl"

// The air on the way to a point: rgb, the light it sends to the eye; a, the share of the point's own light it lets through.
vec4 fogTo(vec3 worldPosition, vec2 pixel)
{
    float metres = distance(worldPosition, frame.cameraPosition.xyz);
    float left   = fogTransmittance(fog.density, metres);
    return vec4((1.0 - left) * lightHeader.ambient.rgb, left);
}

// A surface's color as it arrives at the eye. `pixel` is where on the screen, for section 5.
vec3 applyFog(vec3 color, vec3 worldPosition, vec2 pixel)
{
    if (fog.density <= 0.0) { return color; }
    vec4 air = fogTo(worldPosition, pixel);
    return color * air.a + air.rgb;
}

#endif
```

**The two shaders that light a surface.** In `Mesh.frag.glsl`, below the last `#include`:

```glsl
#include "Fog.glsl"          // Chapter 60: applyFog
```

and in `main`, directly above the line that starts `if (shadingMode == SHADING_NORMALS)`, so that Chapter 15's normals
view stays free of fog:

```glsl
    color = applyFog(color, worldPosition, gl_FragCoord.xy);   // Chapter 60
```

In `DeferredLighting.comp.glsl`, below the last `#include`:

```glsl
#include "Fog.glsl"             // Chapter 60: applyFog
```

and in `main`, above the comment that starts `// Section 7's views: what the G-buffer holds`, with a blank line after
it:

```glsl
    color = applyFog(color, worldPosition, vec2(pixel) + 0.5);   // Chapter 60
```

**This is class `Fog`,** in `Source/PillowFort/VulkanGraphics/Fog.h`. It owns one buffer for each frame in flight and
knows how to point a descriptor set at them. `FogSettings` is what the panel moves; the demo keeps it.

```cpp
///========================================================
/// @author Gary Yang
/// @brief  The fog's settings, and the buffer every shader reads them from (Chapter 60)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/Fog.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include "FogMath.h"   // FogData, shared with GLSL

#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>

namespace pf::vulkan_graphics {

// What the panel sets. The demo keeps it, so it outlives a Teardown. Each comment names the section that reads the field first.
struct FogSettings
{
    bool  enabled   = false;
    float density   = 0.03f;    // per metre: 33 m until 37 % of the light is left (section 2)
    float lean      = 0.55f;    // 0 every way alike .. 0.9 almost straight on (section 3)
    int   steps     = 12;       // questions to the sun along one ray (section 3)
    float reach     = 60.0f;    // metres in front of the camera where the fog ends (section 4)
    bool  noise     = false;    // section 5
    bool  showSlice = false;    // section 7
    float slice     = 32.0f;    // section 7
    bool  cells     = false;    // read the block of cells instead of asking along every ray (section 9)
    bool  smooth    = true;     // section 9
    bool  fineCells = false;    // cells of 8 pixels instead of 12, at 1920 x 1080 (section 9)
    int   samples   = 1;        // points asked in every cell (section 10)
    bool  remember  = false;    // blend each cell with last frame's (section 11)
};

// The fog's rows. Call it between a panel's Begin and End.
void drawFogPanel(FogSettings& settings);

// SceneRenderer owns one, as it owns ShadowMaps, so every demo that draws meshes has the binding their shader names.
class Fog
{
public:
    Fog() = default;
    Fog(const Fog&) = delete;
    Fog& operator=(const Fog&) = delete;

    InitializationResult Initialize(const VulkanContext& context);
    void Shutdown();   // device idle; safe after a partial Initialize

    // In Record only, after the frame's fence wait, as SceneRenderer::WriteFrameData.
    InitializationResult Write(uint32_t frameIndex, const FogSettings& settings);

    // Points the fog's bindings of a set at this frame slot's buffer: set 0's, or Chapter 22's lighting set's.
    void WriteSet(VkDescriptorSet set, uint32_t frameIndex) const;

private:
    VulkanContext                                 m_context;     // copies of borrowed handles
    std::array<AllocatedBuffer, FRAMES_IN_FLIGHT> m_buffers{};   // one FogData each, host-visible
};

} // namespace pf::vulkan_graphics
```

**`Fog.cpp`.** `Initialize` writes "no fog" into both buffers, so a demo that never heard of fog gets none. Density 0 is
that "no fog": the shaders test for it and return early.

```cpp
///========================================================
/// @author Gary Yang
/// @brief  The fog's settings, and the buffer every shader reads them from (Chapter 60)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/Fog.cpp
#include "PillowFort/VulkanGraphics/Fog.h"

#include "PillowFort/DebugPanels/DemoPanel.h"

#include <imgui.h>

#include <cstring>

namespace pf::vulkan_graphics {

InitializationResult Fog::Initialize(const VulkanContext& context)
{
    m_context = context;
    for (AllocatedBuffer& buffer : m_buffers)
    {
        buffer = createBuffer(m_context, sizeof(shared::FogData), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
        if (buffer.buffer == VK_NULL_HANDLE || buffer.mapped == nullptr)
        {
            return InitializationResult::failure("Creating a FogData buffer failed.");
        }
    }
    // No fog, in both slots, until a demo asks for some.
    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        if (auto result = Write(i, FogSettings{}); !result) { return result; }
    }
    return InitializationResult::success();
}

InitializationResult Fog::Write(uint32_t frameIndex, const FogSettings& settings)
{
    const shared::FogData data{
        .density = settings.enabled ? settings.density : 0.0f,   // 0 is "no fog" to every shader
        .lean    = settings.lean,
        .steps   = static_cast<uint32_t>(settings.steps),
        .reach   = settings.reach,
        .flags   = (settings.noise ? FOG_NOISE : 0u) | (settings.showSlice ? FOG_SHOW_SLICE : 0u)
                 | (settings.cells ? FOG_CELLS : 0u) | (settings.smooth ? FOG_SMOOTH : 0u),
        .slice   = settings.slice,
        .samples = static_cast<uint32_t>(settings.samples),
        .newShare = 1.0f,
    };
    std::memcpy(m_buffers[frameIndex].mapped, &data, sizeof(data));
    if (vmaFlushAllocation(m_context.allocator, m_buffers[frameIndex].allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        return InitializationResult::failure("Flushing a FogData buffer failed.");
    }
    return InitializationResult::success();
}

void Fog::WriteSet(VkDescriptorSet set, uint32_t frameIndex) const
{
    const VkDescriptorBufferInfo bufferInfo{ .buffer = m_buffers[frameIndex].buffer, .offset = 0, .range = sizeof(shared::FogData) };
    const VkWriteDescriptorSet writes[] = {
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = set, .dstBinding = 16, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .pBufferInfo = &bufferInfo },
    };
    vkUpdateDescriptorSets(m_context.device, static_cast<uint32_t>(std::size(writes)), writes, 0, nullptr);
}

void Fog::Shutdown()
{
    if (m_context.device == VK_NULL_HANDLE) { return; }
    for (AllocatedBuffer& buffer : m_buffers) { destroyBuffer(m_context, buffer); }
    m_context = {};
}

void drawFogPanel(FogSettings& settings)
{
    if (!ImGui::CollapsingHeader("Fog")) { return; }
    ImGui::Checkbox("Fog on", &settings.enabled);
    pf::debug_panels::sliderFloat("Density (per metre)", &settings.density, 0.0f, 0.2f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
}

} // namespace pf::vulkan_graphics
```

**`SceneRenderer` owns one,** as it owns `ShadowMaps`: every demo that draws meshes then has the binding their shader
names. In `SceneRenderer.h`, under the include of `DeferredShading.h`:

```cpp
#include "PillowFort/VulkanGraphics/Fog.h"
```

above the comment that starts `// The direction the sun's light travels`:

```cpp
    // Chapter 60. In Record only, next to WriteLights: this frame's fog. A demo that never calls it has none.
    InitializationResult WriteFog(uint32_t frameIndex, const FogSettings& settings) { return m_fog.Write(frameIndex, settings); }
```

and under the member `m_shadows`:

```cpp
    Fog        m_fog;       // Chapter 60
```

In `SceneRenderer.cpp` there are six small places. In `Initialize`, under the line that initialises `m_shadows`:

```cpp
    if (auto result = m_fog.Initialize(m_context); !result)     { return result; }   // Chapter 60: before the sets that name it
```

In `CreateFrameResources`, as the last entry of `bindings`:

```cpp
        // Chapter 60: the fog's settings. The vertex stage reads them for the glow of a lamp (section 4).
        { .binding = 16, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .descriptorCount = 1,
          .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT },
```

and as the last entry of the pool's sizes, because a pool must hold every descriptor its sets ask for:

```cpp
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         FRAMES_IN_FLIGHT },       // Chapter 60: binding 16
```

Further down, where both slots' sets are written, under the call that writes the shadows' two bindings:

```cpp
        m_fog.WriteSet(m_frameSets[i], i);   // Chapter 60
```

In `EnableDeferred`, above `return CreateGBufferPipelines();`:

```cpp
    m_deferred.SetFog(m_fog);   // Chapter 60
```

In `Shutdown`, above `m_shadows.Shutdown();`:

```cpp
    m_fog.Shutdown();   // Chapter 60
```

**The lighting pass** has a set of its own with the same numbers in it, so it takes the same binding. In
`DeferredShading.h`, under the line that opens the namespace, between blank lines:

```cpp
class Fog;   // Chapter 60
```

and under `IsReady`:

```cpp
    void SetFog(const Fog& fog);                         // Chapter 60: binding 16 of both frames' lighting sets
```

In `DeferredShading.cpp`, above the include of `GraphicsPipeline.h`:

```cpp
#include "PillowFort/VulkanGraphics/Fog.h"
```

at the end of `bindings` in `Initialize` (Chapter 20's helper counts the pool from that list, so nothing else changes):

```cpp
        { .binding = 16, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,        .descriptorCount = 1, .stageFlags = compute },   // Chapter 60
```

and above the definition of `Resize`:

```cpp
// Chapter 60. In Setup, or with the device idle: no frame may be using the sets.
void DeferredShading::SetFog(const Fog& fog)
{
    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i) { fog.WriteSet(m_sets[i], i); }
}
```

**The USD viewer.** In `UsdViewerDemo.h`, under `m_lightGlows`:

```cpp
    vulkan_graphics::FogSettings m_fog;   // Chapter 60
```

In `UsdViewerDemo.cpp`, in `Record`, under the line that calls `WriteLights`:

```cpp
    if (auto result = m_sceneRenderer.WriteFog(frame.frameIndex, m_fog); !result) { return result; }   // Chapter 60
```

and in the Rendering panel, under the checkbox "Light glows":

```cpp
        vulkan_graphics::drawFogPanel(m_fog);   // Chapter 60
```

**The supplied test.** `TutorialFogTests` calls the functions of `FogMath.h` on the CPU, one stage per section, and
makes no device. In `premake5.lua`, directly under the line `if _OPTIONS["tutorial-tests"] then`, add:

```lua
    project "TutorialFogTests"   -- Chapter 60: the fog's arithmetic, on the CPU, one stage per section
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/FogTests.cpp" }
```

The file is `Tests/TutorialHarness/FogTests.cpp`. It is on the `start` branch at stage 0, where it needs none of this
chapter's code. Near its top, set the stage to 1:

```cpp
#define PF_TEST_STAGE 1   // raised in sections 2, 3, 4, 6 and 12 of Chapter 60
```

Generate, build the test and run it, as in Chapter 59, section 4:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Debug /p:Platform=x64 /t:TutorialFogTests
if ($LASTEXITCODE -ne 0) { throw 'The test build failed.' }
& .\Build\Artifacts\Debug\TutorialFogTests\TutorialFogTests.exe
```

```text
PASS: fog, stage 1 (8 checks)
```

A check that fails prints a line that starts with `FAIL:`.

**Look.** That built the test alone. Build the whole solution now. (Every new start of the program puts this chapter's
boxes back to off.) Chapter 17's shadow test has pillars at every distance:

```powershell
& .\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe --demo USD --scene ShadowTest.usda
```

Turn the sky on as before. Predict first: at 0.03 per metre, what is left of a pillar 30 metres away, and of one at 170?
Then tick **Fog on**, in the Rendering panel under **Fog**, and compare the nearest with the farthest. Drag the density
down until the farthest pillar can just be told from the ground.

![Chapter 17's rows of pillars in even fog. The nearest have lost more than half of their own colour, the farthest are the same blue-grey as the ground around them, and the sky behind them is as blue as before.](images/60-pillars.jpg)

<details>
<summary>Check your answer</summary>

At 30 metres 41 % is left, at 170 metres 0.6 %.

</details>

The sky behind them has not changed at all, and that looks wrong.
Nothing draws a surface there, so nothing asked `applyFog`. Section 4 sees to it.

## 3. Ask the sun

Even fog has no beams, because every metre of it gets the same light. In the hall most of the air is in shadow. Only the
air in front of a window has the sun in it, and the shadow map already knows which air that is: it answers "does the sun
reach this point?" for any point, not only for points on a surface.

So walk from the eye to the surface in steps, as Chapter 28 walked through its clouds, and ask at each one. A step sends
the light Chapter 28, section 3 worked out: its own share of whatever is still getting through, times the light that
reaches it.

> **Jump:** until now the shadow map was asked once for a pixel, at the surface the pixel shows. Now it is asked at
> points in the air that nobody sees, a dozen for each pixel. Keep in mind that a point in the air has no normal and no
> material: the only question is lit or not.

**One question, not nine.** On a surface `sunShadow` takes nine taps and averages them for a soft edge. In the air a
dozen answers are added up anyway, so one tap for each will do. The GPU is glad of it: twelve steps with nine taps would
be 224 million lookups in a picture of 1920 x 1080, and with one tap it is 25 million.

**Which way the light turns.** Droplets throw most of the light onward, near the direction it was going (Chapter 28,
section 6). That is why a beam is bright when you look toward the window it comes from, and pale when you look the
way the light goes.
The slider **Forward lean** is that chapter's *g*: 0 sends the light every way alike, 0.9 almost straight on.

**`FogMath.h`, under `fogTransmittance`:**

```c
/* Chapter 28 section 6's phase function, Henyey and Greenstein's: of the light a droplet turns aside, the share per
   steradian that goes on at an angle whose cosine is cosAngle. */
PF_FOG_FUNCTION float fogPhase(float cosAngle, float lean)
{
    float d = 1.0f + lean * lean - 2.0f * lean * cosAngle;
    return (1.0f - lean * lean) / (12.5663706f * d * sqrt(d));   /* 4 pi */
}
```

**`Fog.glsl`.** The function `fogTo` changes whole, and two helpers go above it. Replace `fogTo` and its comment with:

```glsl
// The sun as the air sees it: its irradiance, and the direction toward it. Black when the scene has no sun.
vec3 fogSun(out vec3 toSun)
{
    toSun = vec3(0.0, 1.0, 0.0);
    if (lightHeader.sunIndex < 0) { return vec3(0.0); }
    return lightIrradiance(lights[lightHeader.sunIndex], frame.cameraPosition.xyz, toSun);
}

// Does the sun reach this point of the air? sunShadow's question with one tap instead of nine, and no normal: a point in the
// air has no surface to be lifted off.
float fogSunlit(vec3 point, float viewDepth)
{
    if ((shadowData.flags & SHADOW_FLAG_ENABLED) == 0u || viewDepth >= shadowData.maxDistance) { return 1.0; }
    float blend;
    int   cascade   = selectCascade(viewDepth, blend);
    vec4  lightClip = shadowData.cascadeViewProjection[cascade] * vec4(point, 1.0);
    return textureGrad(shadowMap, vec4(lightClip.xy * 0.5 + 0.5, float(cascade), lightClip.z), vec2(0.0), vec2(0.0));
}

// The air on the way to a point: rgb, the light it sends to the eye; a, the share of the point's own light it lets through.
vec4 fogTo(vec3 worldPosition, vec2 pixel)
{
    vec3  eye       = frame.cameraPosition.xyz;
    vec3  ray       = worldPosition - eye;
    float viewDepth = -(frame.view * vec4(worldPosition, 1.0)).z;

    vec3  toSun;
    vec3  sun   = fogSun(toSun) * fogPhase(dot(normalize(ray), toSun), fog.lean);
    float keep  = fogTransmittance(fog.density, length(ray) / float(fog.steps));   // what one step lets through
    vec3  light = vec3(0.0);
    float left  = 1.0;
    for (uint i = 0u; i < fog.steps; ++i)
    {
        float along = (float(i) + 0.5) / float(fog.steps);   // the middle of step i, 0 at the eye and 1 at the point
        float lit   = fogSunlit(eye + ray * along, viewDepth * along);
        light += left * (1.0 - keep) * (sun * lit + lightHeader.ambient.rgb);
        left  *= keep;
    }
    return vec4(light, left);
}
```

`textureGrad` stands where Chapter 17 has `texture`. `texture` chooses among smaller copies of a picture by how far
apart neighbouring pixels ask, which only works while the neighbours ask together, and here one of them may have left
the function already. Chapter 17's lookup leaves early too, and its section 13 says why that does no harm: a shadow map
has one size only. The two zeros say so outright.

`viewDepth` is how far in front of the camera a point lies, which is not the length of the way to it. The cascades are
cut by the first, and the fog takes light by the second.

**`Fog.cpp`, in `drawFogPanel`, under the density's slider:**

```cpp
    pf::debug_panels::sliderFloat("Forward lean", &settings.lean, 0.0f, 0.9f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SliderInt("Steps along a ray", &settings.steps, 1, 64, "%d", ImGuiSliderFlags_AlwaysClamp);
```

Set the test's stage to 2 and build it. Do not run it yet.

<a id="ch60-steps"></a>

### Attempt CH60-steps: one step or twelve

The test's stage 2 fills a stretch of 20 metres with fog that is lit everywhere, and adds it up in 1 step, in 2, and in
12.

Predict before you run it: which of the three sends the most light to the eye? Then say what would come out if a step
sent "density times its length" instead of its own share.

**Acceptance:** the test ends with `PASS: fog, stage 2 (17 checks)`. Set its `FOG_TEST_CONTROL` to 1, which makes the
test's own copy of the loop use density times length, and read which three lines fail. Set it back to 0.

**Transfer:** if one step and twelve steps send the same light through even fog, what are the other eleven for?

<details>
<summary>Hint 1: what the exact step promises</summary>

Chapter 28, section 3: a step sends 1 minus what it lets through. Two steps in a row: the second sends its share of what
the first let through.

</details>

<details>
<summary>Hint 2: write out two steps</summary>

Let one step let through *k*. Two of them send (1 - *k*) + *k* (1 - *k*).

</details>

<details>
<summary>Hint 3: multiply it out</summary>

That is 1 - *k*², and *k*² is what one step of twice the length lets through.

</details>

<details>
<summary>Worked solution: the same, whatever the number</summary>

All three send 1 - *e*<sup>-0.6</sup> = 45 % of the light that feeds the fog. With density times length one step would
send 60 %, twelve would send 46 %, and only very many come near the truth. The control shows exactly that: three lines
fail.

**Answer to the transfer.** The other eleven are for the shadow. The amount of fog is the same with any number of steps,
but one step asks the sun only once for the whole 20 metres. Twelve can find the beam in between.

</details>

Now look at the hall again, tick **Fog on**, and move the lean from 0 to 0.9 while you look at a beam. Then turn
your back to the windows and look the way the light goes.

![The hall with twelve questions along every line of sight. A wedge of sunlight stands behind the windows, cut into plates with hard edges.](images/60-steps.jpg)

## 4. The windows, and where the fog ends

Two things are left over. The window panes show a sky with no fog in front of it, although the wall beside them is
foggy. And a point very far away gets almost all of its twelve questions beyond the hall.

Both have one cause: nothing says where the fog stops. **Ends after (m)** does. It starts at 60 metres, more than twice
as far as the hall is long. Beyond it the air is clear, and the twelve steps are spread over the part that counts.

**`FogMath.h`, under `fogPhase`:**

```c
/* The fog ends `reach` metres in front of the camera. The share of the way to a point that lies before that. */
PF_FOG_FUNCTION float fogShare(float reach, float viewDepth)
{
    return viewDepth > reach ? reach / viewDepth : 1.0f;
}
```

**`Fog.glsl`, in `fogTo`, under the line that computes `viewDepth`:**

```glsl
    float share     = fogShare(fog.reach, viewDepth);   // section 4: past its end there is no more fog to cross
    ray       *= share;
    viewDepth *= share;
```

**Pixels without a surface.** The sky is a draw of its own, and so are the clouds. Rather than change both, the fog gets
one more draw in front of them: a triangle over the whole screen, at the far end of the depth range. The depth test then
keeps it off every surface, exactly as it does for the sky (Chapter 23, section 7), so each pixel is fogged once: by its
surface, or by this.

This draw has no surface to tell it where to look, so it needs the way through a pixel. `fogRay` works it out from the
lens and from the camera's turn: the step that takes a ray one metre further away from you. Page 2 will use it for every
cell. **`Fog.glsl`, above `fogTo` and its comment:**

```glsl
// The way through a point of the screen (uv, 0 to 1): the step in world space that takes the ray one metre further away from the
// camera. Longer than a metre toward the corners. The view matrix's turn is undone by its transpose.
vec3 fogRay(vec2 uv)
{
    vec2 ndc = uv * 2.0 - 1.0;
    return transpose(mat3(frame.view)) * vec3(ndc.x / frame.projection[0][0], ndc.y / frame.projection[1][1], -1.0);
}
```

**This is `Shaders/Fog/FogBackground.vert.glsl`:**

```glsl
// Shaders/Fog/FogBackground.vert.glsl - Chapter 60 section 4: one triangle over the whole screen, at the far end of the
// depth range, so that the depth test keeps it off every surface.
#version 450

layout(location = 0) out vec2 uv;   // 0..1 across the screen, y down like Vulkan's

void main()
{
    uv          = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(uv * 2.0 - 1.0, 1.0, 1.0);
}
```

**This is `Shaders/Fog/FogBackground.frag.glsl`.** It asks for the way to the point behind the pixel where the fog ends.
What comes back is a colour and a share, and blending by a share is Chapter 21's premultiplied blend: the light is
added, and what is behind is multiplied by what gets through.

```glsl
// Shaders/Fog/FogBackground.frag.glsl - Chapter 60 section 4: the fog in front of whatever no surface covers: the sky, the
// sun's disk, the clouds, or the clear color.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"
#include "Lights.glsl"
#include "Shadows.glsl"
#include "Fog.glsl"

layout(location = 0) in  vec2 uv;
layout(location = 0) out vec4 outColor;

void main()
{
    // To the point behind this pixel where the fog ends. No surface is in the way, or the depth test had kept this draw off.
    vec4 air = fogTo(frame.cameraPosition.xyz + fogRay(uv) * fog.reach, gl_FragCoord.xy);
    // Premultiplied (Chapter 21 section 5): the blend keeps air.a of what is behind. With this limit the two together stay
    // below 65504, the most a half float holds.
    outColor = vec4(min(air.rgb, vec3(65504.0 * (1.0 - air.a))), 1.0 - air.a);
}
```

**The glow of a lamp** is drawn after the fog, and knows nothing of it. It is light from one point, so one
factor will do. In `LightGlow.vert.glsl`, below the last `#include`:

```glsl
#include "FogBlock.glsl"     // Chapter 60: fog
```

and in `main`, above the line that moves `centre` by `corner`:

```glsl
    // Chapter 60: a glow crosses the fog too, and loses the same share of its light on the way.
    color *= fogTransmittance(fog.density, length(centre.xyz) * fogShare(fog.reach, -centre.z));
```

**A scope over a finished scene.** On the forward route the sky is drawn inside the scene's own pass, and the fog
follows it there. On the deferred route the scene is finished by then, and the draw needs a pass of its own that keeps
the picture and only tests the depth. Chapter 22 wrote such a scope for the glows and Chapter 23 for the sky. This is
the third time, so it becomes a function. In `SceneTargets.h`, above the comment that starts
`// Chapter 08's contract: hands the color target`:

```cpp
// Chapter 60 section 4. A scope over a finished scene at one sample: loads its color and its depth, tests the depth and leaves
// it as it was. Chapters 22 and 23 each wrote this scope out; the third time it is a function. End it with vkCmdEndRendering.
void beginOverlayPass(VkCommandBuffer commandBuffer, const SceneTargets& targets);
```

and in `SceneTargets.cpp`, above the comment that starts `// The default arguments live`:

```cpp
void beginOverlayPass(VkCommandBuffer commandBuffer, const SceneTargets& targets)
{
    // Whatever drew last must finish before this scope loads and writes the color. The depth is only tested; its source is
    // Chapter 04's three-part depth source.
    transitionImage(commandBuffer, targets.colorImage,
                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                    VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT
                        | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);

    const VkRenderingAttachmentInfo colorAttachment{
        .sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView   = targets.colorView,
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD,
        .storeOp     = VK_ATTACHMENT_STORE_OP_STORE,
    };
    const VkRenderingAttachmentInfo depthAttachment{
        .sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView   = targets.depthView,
        .imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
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

    const VkViewport viewport{ 0.0f, 0.0f, static_cast<float>(targets.extent.width), static_cast<float>(targets.extent.height), 0.0f, 1.0f };
    const VkRect2D   scissor{ { 0, 0 }, targets.extent };
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
}
```

**`Fog.h`** gains the pipeline. Under the include of `InitializationResult.h`:

```cpp
#include "PillowFort/VulkanGraphics/SceneTargets.h"
```

under `WriteSet`:

```cpp
    // Section 4: the draw for the pixels no surface covers. Created in Setup, drawn inside a scope over the scene, after the sky.
    InitializationResult CreateBackground(VkPipelineCache pipelineCache, const SceneFormats& formats, VkDescriptorSetLayout frameSetLayout);
    void DrawBackground(VkCommandBuffer commandBuffer, VkDescriptorSet frameSet) const;
    bool On() const { return m_on; }   // whether the last Write asked for any fog
```

and under `m_buffers`:

```cpp
    bool             m_on                 = false;            // section 4
    VkPipelineLayout m_backgroundLayout   = VK_NULL_HANDLE;   // set 0 only
    VkPipeline       m_backgroundPipeline = VK_NULL_HANDLE;
```

**`Fog.cpp`.** Under the include of `DemoPanel.h`:

```cpp
#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"
```

in `Write`, above the `memcpy`:

```cpp
    m_on = data.density > 0.0f;
```

above `Shutdown`, the two functions:

```cpp
InitializationResult Fog::CreateBackground(VkPipelineCache pipelineCache, const SceneFormats& formats,
                                           VkDescriptorSetLayout frameSetLayout)
{
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1,
        .pSetLayouts    = &frameSetLayout,
    };
    VkPipelineLayout layout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.device, &layoutInfo, nullptr, &layout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the fog's background.");
    }
    m_backgroundLayout = layout;

    // The clouds' pipeline (Chapter 28 section 4) with other shaders: tested against the depth, which it never writes, and
    // blended over what is there. The triangle lies at depth 1.0, the clear value, so only untouched pixels pass.
    const VkFormat colorFormats[] = { formats.color };
    const GraphicsPipelineDesc desc{
        .vertexShader   = "Fog/FogBackground.vert.spv",
        .fragmentShader = "Fog/FogBackground.frag.spv",
        .colorFormats   = colorFormats,
        .depthFormat    = formats.depth,
        .depthTest      = true,
        .depthWrite     = false,
        .depthCompare   = VK_COMPARE_OP_LESS_OR_EQUAL,
        .blend          = BlendMode::PremultipliedAlpha,
        .layout         = m_backgroundLayout,
        .samples        = formats.samples,
    };
    m_backgroundPipeline = createGraphicsPipeline(m_context.device, pipelineCache, desc);
    return m_backgroundPipeline != VK_NULL_HANDLE ? InitializationResult::success()
                                                  : InitializationResult::failure("Creating the fog's background pipeline failed.");
}

void Fog::DrawBackground(VkCommandBuffer commandBuffer, VkDescriptorSet frameSet) const
{
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_backgroundPipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_backgroundLayout, 0, 1, &frameSet, 0, nullptr);
    vkCmdDraw(commandBuffer, 3, 1, 0, 0);
}
```

in `Shutdown`, under its first line:

```cpp
    vkDestroyPipeline(m_context.device, m_backgroundPipeline, nullptr);
    vkDestroyPipelineLayout(m_context.device, m_backgroundLayout, nullptr);
    m_backgroundPipeline = VK_NULL_HANDLE;
    m_backgroundLayout   = VK_NULL_HANDLE;
    m_on                 = false;
```

and in the panel, under the slider for the steps:

```cpp
    pf::debug_panels::sliderFloat("Ends after (m)", &settings.reach, 5.0f, 400.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp);
```

**`SceneRenderer.h`, under `WriteFog`:**

```cpp
    // In Setup, by a demo that shows fog: what it needs beyond its settings.
    InitializationResult EnableFog();

    // The fog in front of everything no surface covers. The first inside the scene pass, after the sky; the second after Chapter
    // 22's lighting, in a scope of its own.
    void DrawFogBackground(VkCommandBuffer commandBuffer, uint32_t frameIndex) const;
    void DrawFogBackgroundInOwnPass(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SceneTargets& targets) const;
```

**`SceneRenderer.cpp`, above the definition of `BindFrameSet`:**

```cpp
// Chapter 60 section 4.
InitializationResult SceneRenderer::EnableFog()
{
    return m_fog.CreateBackground(m_pipelineCache, m_formats, m_frameSetLayout);
}

void SceneRenderer::DrawFogBackground(VkCommandBuffer commandBuffer, uint32_t frameIndex) const
{
    if (m_fog.On()) { m_fog.DrawBackground(commandBuffer, m_frameSets[frameIndex]); }
}

void SceneRenderer::DrawFogBackgroundInOwnPass(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SceneTargets& targets) const
{
    if (!m_fog.On()) { return; }
    beginOverlayPass(commandBuffer, targets);
    m_fog.DrawBackground(commandBuffer, m_frameSets[frameIndex]);
    vkCmdEndRendering(commandBuffer);
}
```

**The viewer.** In `Setup`, under the line that calls `CreateTimestamps`:

```cpp
    if (auto result = m_sceneRenderer.EnableFog(); !result)     { return result; }   // Chapter 60
```

in `Record`, on the deferred route, under the line that calls `m_sky.DrawInOwnPass`:

```cpp
        m_sceneRenderer.DrawFogBackgroundInOwnPass(commandBuffer, frame.frameIndex, frame.targets);   // Chapter 60
```

and on the forward route, under the line that calls `m_sky.Draw`:

```cpp
        m_sceneRenderer.DrawFogBackground(commandBuffer, frame.frameIndex);   // Chapter 60
```

Run `GenerateProjects.bat --tutorial-tests` for the two new shaders, set the test's stage to 3, build, and look at the
windows. Then go into one of the beams and look back up along it: there is the sun, in its window.

The panes lose most of their blue. Straight ahead 17 % of the sky's own light is left, as section 1 worked out, and less
toward the edges of the picture, where the way through the fog is longer. The lit air in front of it adds its own, and
the sun still shows.

## 5. Strips, then grain

Move close to a beam's edge, or look along the row of beams. The light is not smooth: it goes in strips, like a fan held
up against the window.

<a id="ch60-strips"></a>

### Attempt CH60-strips: how many questions land in a beam?

A pixel looks at one of the last columns, 20 metres away, straight through a beam that is 2 metres thick. The twelve
steps are spread evenly over the 20 metres.

Predict on paper: how far apart are the questions? How many of them land in the beam? Now move the beam half a metre
toward you. Is the number the same? What does that do to the brightness of the beam?

**Acceptance:** a distance in metres, the smallest and the largest count, and one sentence that explains the strips.

**Transfer:** how many steps would it take until the count can only be off by a tenth? What does that cost, next to
twelve?

<details>
<summary>Hint 1: the spacing</summary>

20 metres, twelve steps, one question in the middle of each.

</details>

<details>
<summary>Hint 2: draw it</summary>

Make twelve marks 1.67 apart on a line, and slide a piece of paper 2 wide along them. Count the marks under it.

</details>

<details>
<summary>Hint 3: from a count to a brightness</summary>

Each question that finds the sun adds one step's worth of light. A count that jumps from 1 to 2 doubles the beam.

</details>

<details>
<summary>Worked solution: one or two</summary>

The questions are 1.67 metres apart, so one or two of them land in the beam, depending on where it lies. One pixel gets
one, its neighbour two, and the beam is twice as bright there. Neighbouring pixels change over at the same distance, so
the change runs along the beam as an edge. That is a strip.

**Answer to the transfer.** To be off by a tenth, about ten questions must land in the 2 metres: one every 20
centimetres, so 100 steps. That is more than eight times the price.

</details>

The cure is Chapter 28, section 3's: start each pixel's steps somewhere else. Neighbours then disagree by chance and not
along a line, and strips turn into grain. That chapter used a random number for each texel. Here a formula by Jorge
Jimenez will do. It turns a pixel's position into a number between 0 and 1 that is far from its neighbours'.

**`Fog.glsl`, above `fogTo` and its comment:**

```glsl
// A number from 0 to 1 for every pixel, far from its neighbours' (Jorge Jimenez's interleaved gradient noise).
float fogNoise(vec2 pixel)
{
    return fract(52.9829189 * fract(dot(pixel, vec2(0.06711056, 0.00583715))));
}
```

**In `fogTo`,** the loop begins at `where` and not at the middle. Replace the lines from `vec3  light = vec3(0.0);` to
the one that sets `along` with:

```glsl
    vec3  light = vec3(0.0);
    float left  = 1.0;
    float where = (fog.flags & FOG_NOISE) != 0u ? fogNoise(pixel) : 0.5;   // section 5: the middle of a step, or anywhere in it
    for (uint i = 0u; i < fog.steps; ++i)
    {
        float along = (float(i) + where) / float(fog.steps);   // inside step i, 0 at the eye and 1 at the point
```

**`Fog.cpp`, in the panel, under the slider for the steps:**

```cpp
    ImGui::Checkbox("Noise", &settings.noise);
```

Build, tick **Fog on**, and flip **Noise**.

![The same stretch of the window wall twice. On the left the light in the air lies in plates with hard edges, on the right the same light is a fine grain.](images/60-strips-and-grain.png)

Now set **Steps along a ray** to 64 with **Noise** off, and watch the GPU time in the Rendering panel. The strips fade.
On an RTX 4060 Laptop at 1920 x 1080 the fog adds 1.05 ms to a frame of this hall with twelve steps, and 4.92 with 64.
You pay for every pixel, and neighbouring pixels ask nearly the same questions of nearly the same air.

## Checkpoint

- [ ] **Fog on** off: every scene looks as it did before this chapter.
- [ ] The hall: a beam from each of the five windows, bright when you look toward the windows, pale from the side.
- [ ] The sky in the windows has fog in front of it, and the sun still shows through.
- [ ] Both routes, **Forward** and **Deferred**, show the same picture.
- [ ] A lamp's glow in Chapter 16's test room fades as you back away from it.
- [ ] The supplied test: `PASS: fog, stage 3 (21 checks)`.

Page 2 asks each piece of air once, however many pixels look through it.

Next in this chapter: [Sections 6 to 10 — The air in cells](LightRaysInCells.md).
