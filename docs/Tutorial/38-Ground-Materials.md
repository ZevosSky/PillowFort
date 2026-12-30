# 38 — Ground Materials

**Chapter 38's pages:** **1. Part 1 — What the ground is made of** · [2. Part 2 — Up
close](GroundMaterialsCloseUp.md) · [3. Part 3 — Cliffs and distance](GroundMaterialsSteepAndFar.md) ·
[4. Part 4 — Optional: one tile further on](GroundMaterialsWithoutRows.md).

**Goal:** an island that is made of something. A map says where it is sand, grass, soil,
scree, rock or snow, and from the air the ground has their colours. Up close you stand on
six pictures of ground, with light on every stone. And you can see what each pixel of it
costs.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| **Page 1:** 1, in section 2 | One picture file, laid on the ground | Where the water runs, and where nothing is known |
| 2, in section 2 | An upload for images with layers | The other half |
| 3, end of section 2 | Six weights, two switches, five places to go to | What the ground is made of, in false colours |
| 4, in section 3 | Six colours | An island made of something, and a slope that is not |
| 5, in section 3 | A second look at the slope | The slope again |
| 6, end of section 3 | A little variety | A meadow that is not one green any more |
| 7, end of section 4 | The map on the processor | Two answers to one question |
| **[Page 2](GroundMaterialsCloseUp.md):** 8, end of section 5 | Six photographs on the graphics card | One of them, everywhere: a list of faults |
| 9, in section 6 | Each at its place | Grain under your feet |
| 10, end of section 6 | A tint | The island's own colours again |
| 11, in section 7 | Bumps of a known shape | Domes |
| 12, end of section 7 | The bumps of the photographs | Ripples, clods and stones |
| 13, in section 8 | A contest | Borders that look like borders, and an unfair winner |
| 14, end of section 8 | A fair contest | The stream back in its bed |
| **[Page 3](GroundMaterialsSteepAndFar.md):** 15, in section 9 | Three numbers for every slope | A cliff in three colours |
| 16, end of section 9 | Rock that stands upright | A cliff of rock |
| 17, end of section 10 | An end for the photographs | Where they end, if you can find it |
| 18, end of section 11 | A count | What each pixel costs |
| **[Page 4](GroundMaterialsWithoutRows.md), optional:** 19 to 27 | Copies of the photographs | The same ground, without rows |

**ROADMAP:** step 21+ — the `Horizon` demo grows.

**Module:** `GroundMaterials` (`pf::demos::horizon`) in `Source/PillowFort/Demos/Horizon/`,
which the terrain owns, with its shader functions in `Shaders/Horizon/GroundMaterials.glsl`.
One function goes outside the demo: `usd_import::ImportRgbaImage8`, beside Chapter 36's
`ImportGrayImage16`.

**Supplied, on the `start` branch:** the map's two files in `Assets/Terrain/Island/`,
eighteen pictures of ground in `Assets/Terrain/Ground/`, and two scripts in `Assets/Terrain/`:
`make_island.py` made the map, and `make_ground.py` some of the pictures.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter) lists what is taught here: weights that add up to 1
(section 1); a slope as the height of a normal, and the ground that a pixel covers (section
3); moving an average without touching the contrast (section 6); a tangent made from a
direction in the world (section 7); a contest of heights (section 8); three projections,
shared out by the normal (section 9).

**Prerequisites:** Chapters 36 and 37, built and running. From them and from earlier chapters:

- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer): the three questions behind a barrier.
- Chapter 15, sections [4](15-Materials-And-Textures.md#4-reading-a-shader-network-in-the-importer), [5](15-Materials-And-Textures.md#5-textures-on-the-gpu) and [10](MaterialsShadingAndTangents.md#10-tangents): pictures of colours and pictures of
  numbers; mip levels, and how the sampler picks one; tangents.
- [Chapter 16, section 5](16-Lights.md#5-forward-shading-one-loop-over-the-lights): `smoothstep`.
- [Chapter 17, section 3](17-Shadows.md#3-the-shadow-image): one image with several layers.
- Chapter 36: a wave is drawn while it spans four cells, and gone by two ([section 3](36-Terrain-To-The-Horizon.md#3-height-and-the-rule-for-detail));
  the heightmap's upload and its three barriers ([section 8](TerrainAnIsland.md#8-the-heightmap-on-the-gpu)); set 1 and `MAP_ORIGIN`
  ([section 9](TerrainAnIsland.md#9-sampling-it)).
- Chapter 37: `lightAt` ([section 2](37-Objects-At-A-Distance.md#2-a-scene-of-the-demos-own)), `valueNoise` ([section 6](ObjectsLevelsAndTrees.md#6-where-the-forest-grows)), and `sunShadow` on
  the ground ([section 8](ObjectsShadowsAndTimers.md#8-shadows-near-the-camera)).

Section 2 adds files in two places, and says when to rerun `GenerateProjects.bat`.

---

## Where this is going

Start `Horizon` with **Sun sky**, and look down at the island. The lowlands are green. The
mountains are green. Where a stream should run, it is green, too. Chapter 36 had four
colours for the ground, and two numbers to choose by: how high a place is, and how steep.

**Work it out:** which of these can a shader find with the height and the slope alone: a
beach, the bed of a stream, a heap of stones under a cliff, snow on a top?

<details>
<summary>Check your answer</summary>

The beach and the snow, more or less. One is low and flat, the other high and not too steep.
But the bed of a stream is as flat as the meadow beside it. And the stones lie where
something has left them. For both you have to know where the water went.

</details>

Something does know that: the script that made the island (Chapter 36, section 7). So let
the script say what each piece of ground is made of, once, in a file. The shader only has to
look it up.

### What you are actually writing

`main` in `Terrain.frag.glsl` has been short. By the end of this chapter it asks these
questions for every pixel:

```text
 what is the ground made of here?                     sections 1, 2
 how much ground does this pixel cover?               section 3
 what does it look like from the air?                 section 3
 and up close: which photographs, and which bumps?    sections 5 to 10
 light, shadow and haze                               as before
 two views for you: false colours, and the cost       sections 2, 11
```

> **Jump:** that is a few hundred lines of shader code. But they stand in one include, and
> each function does one thing. Keep the order in mind: first what the ground *is*, then
> what it *looks like*. When a picture is wrong, ask first which of the two it is.

---

<a id="ground-made-of"></a>

# Part 1 — What the ground is made of (sections 1–4)

## 1. Erosion's footprints

`make_island.py` lets a million raindrops run down the land, from cell to cell. They pick up
soil where they get faster, and leave it where they get slower. While they run, the script
counts two more things for each cell: how many drops came through, and how much soil they
left. With these two numbers, and with the height and the slope, it decides what the cell is
made of. The result is the **material map**. One of its cells is 32 m wide.

You do not have to run the script. The map's files lie beside the heightmap.

### One number, or six?

The shortest map would have one number for each cell: 0 for sand, 1 for grass, 2 for soil, 3
for scree, 4 for rock, 5 for snow.

**Work it out:** a pixel lies half way between a cell of sand and a cell of rock. What does
a linear sampler return, and what would the ground be made of there?

<details>
<summary>Check your answer</summary>

(0 + 4) / 2 = 2, and that is soil. There is no soil anywhere near. A number that is a *name*
cannot be averaged. And a mip level is nothing but averages.

</details>

So each cell has six numbers, one **weight** for each material: how much of this cell is
made of it. Together they make 1.

**Work it out:** cell A is half sand and half grass. Cell B is all rock. A pixel lies three
quarters of the way from A to B. What are its six weights, and what do they add up to?

<details>
<summary>Check your answer</summary>

It takes a quarter of A and three quarters of B: 0.125 sand, 0.125 grass, 0.75 rock, and
nothing of the rest. They add up to 1 again. That is no luck. The sampler's own shares, a
quarter and three quarters, add up to 1, so an average of ones is one.

A mip level is an average, too. So the map can be read from any distance. A pixel far away
that covers a beach and a meadow gets "so much of each", and that is true.

</details>

### What a cell is made of

The script puts the materials on like coats of paint. The first coat is grass, and it covers
everything. Every other coat has a strength between 0 and 1. It takes this share away from
all that is under it.

| Coat | Where | Strength 0 | Strength 1 |
| --- | --- | --- | --- |
| Grass | everywhere | | |
| Soil | where many drops came through | fewer than 150 drops | more than 420 |
| Scree | near cliffs, and most of all where the water left soil | | |
| Rock | on steep ground, and on half of all ground high up | a slope below 0.65 | above 1.05 |
| Snow | high up, where it is not too steep | below 700 m | above 820 m |
| Sand | on low, flat ground, and under the whole sea | above 9 m | below 2.5 m |

(A slope of 1 climbs one metre for each metre that you go forward. That is 45 degrees.)

**Work it out:** a cell of grass gets a coat of soil with the strength 0.5, and after it a
coat of sand with 0.2. What are its weights in the end, and what do they add up to? And why
is sand the *last* coat?

<details>
<summary>Check your answers</summary>

After the soil the cell is half grass and half soil. The sand covers a fifth of both. That
leaves 0.4 grass, 0.4 soil and 0.2 sand, and together they are 1. They have to be, whatever
the numbers: a coat takes away exactly as much as it adds.

Where two coats meet, the later one wins. So the beach lies over the end of the stream. The
other way round, the stream would run on over the beach.

</details>

### Two pictures

A picture file has three colours, and you have six numbers. So the script writes two
pictures, 1,024 texels wide, with one byte for each weight:

| File | Red | Green | Blue |
| --- | --- | --- | --- |
| `IslandMaterials0.png` | sand | grass | soil |
| `IslandMaterials1.png` | scree | rock | snow |

**Open the first one.** It is in `Assets/Terrain/Island/`, and any image viewer will show
it. You see the island from above. What are the red, the green and the blue parts? And what
are the black ones?

<details>
<summary>Check your answers</summary>

Red is the sea, because its whole floor is sand, and the rim of the island, the beaches.
Green is grass, four fifths of the land. The blue threads are the beds of the streams. And
the black parts are made of none of these three. They are the mountains: scree, rock and
snow, and those are in the other file.

</details>

<details>
<summary>A map from another tool</summary>

Terrain tools such as Gaea and World Machine can export masks for flow, deposits, slope and
altitude. Write them into two square pictures in the order of the table, so that the six
numbers of each texel add up to 255. The size is up to you, but it has to be the same for
both, and both have to cover the same square as the heightmap.

</details>

## 2. The map on the GPU, and the island's set

You take three steps: one of the two files with what you have already, then both, then the
six weights.

### A picture with four channels

`ImportGrayImage16` reads a PNG and keeps one channel, with 16 bits. Now you need all of
them, with 8. In `UsdImport.h`, after `ImportGrayImage16`:

```cpp
// Chapter 38: an image of four 8-bit channels, such as a material map or a photograph to prepare on the CPU.
struct RgbaImage8
{
    uint32_t             width  = 0;
    uint32_t             height = 0;
    std::vector<uint8_t> texels;   // row by row from the top: red, green, blue, alpha for each of width * height
};

// Chapter 38: decodes an 8- or 16-bit gray, RGB or RGBA PNG to four 8-bit channels, as ImportGrayImage16
// does. Gray comes back in red, green and blue; a missing alpha is 255; 16 bits are rounded to 8. Fails,
// leaving `image` empty, when the file is missing or does not decode.
InitializationResult ImportRgbaImage8(const std::filesystem::path& file, RgbaImage8& image);
```

**Write it,** in `UsdImport.cpp`, after `ImportGrayImage16`. The file is read, decoded and
checked just as there, so copy that function and change what has to change. TinyUSDZ always
hands you four channels, whatever is in the file. But they can have 8 bits or 16. With 16,
65,535 has to become 255: what do you divide by, and how do you round?

<details>
<summary>The four places that change</summary>

The name:

```cpp
// Chapter 38. The same door as ImportGrayImage16; TinyUSDZ's four channels are kept, at 8 bits each.
InitializationResult ImportRgbaImage8(const std::filesystem::path& file, RgbaImage8& image)
```

The check of the format:

```cpp
    if (source.format != tinyusdz::Image::PixelFormat::UInt || (source.bpp != 8 && source.bpp != 16) ||
        source.channels != 4)
    {
        return InitializationResult::failure(std::format("{} is not an 8- or 16-bit image.", toUtf8(file.filename())));
    }
```

The size, because each texel has four bytes now:

```cpp
    image.texels.resize(size_t(image.width) * image.height * 4);
```

And the copy, from the line with `const uint16_t* wide` to the end of the loop. 65,535 / 255
= 257, and half of that is added first, so that it rounds:

```cpp
    if (source.bpp == 8)
    {
        std::copy_n(source.data.begin(), image.texels.size(), image.texels.begin());
    }
    else
    {
        // 16 bits per channel, native byte order: the nearest 8-bit value, as Chapter 15's textures round.
        const uint16_t* wide = reinterpret_cast<const uint16_t*>(source.data.data());
        for (size_t i = 0; i < image.texels.size(); ++i)
        {
            image.texels[i] = static_cast<uint8_t>((wide[i] + 128u) / 257u);
        }
    }
```

</details>

### One file, for now

Chapter 15's `uploadTexture` turns four channels into an image with all its mip levels. That
will do for the first file. Include `"PillowFort/VulkanGraphics/GpuTexture.h"` in
`Terrain.h`, and give the class one more member, for now:

```cpp
    vulkan_graphics::GpuTexture m_firstFile;   // for now (section 2)
```

In `Terrain::Initialize`, right after `UploadHeightmap()`:

```cpp
    // For now (section 2): the first of the material map's two files, as an ordinary texture.
    usd_import::RgbaImage8 image;
    if (auto result = usd_import::ImportRgbaImage8(executableDirectory() / "Assets" / "Terrain" / "Island" / "IslandMaterials0.png", image); !result)
    {
        return result;
    }
    const scene::TextureImage picture{
        .name   = "IslandMaterials0.png",
        .width  = image.width,
        .height = image.height,
        .srgb   = false,
        .pixels = std::move(image.texels),
    };
    if (auto result = uploadTexture(m_context, picture, m_firstFile); !result) { return result; }
```

And in `Shutdown`, after the set's layout:

```cpp
    destroyTexture(m_context, m_firstFile);   // for now (section 2)
```

**Work it out:** it is a picture file, and yet `srgb` is false. Suppose it were true. Then
the sampler would take each byte for a stored colour and decode it: 0.5 becomes 0.21, and
0.25 becomes 0.05 (Chapter 8, section 4). What would become of a cell that is half sand, a
quarter grass and a quarter soil?

<details>
<summary>Check your answer</summary>

0.21 of 0.21 + 0.05 + 0.05 is about two thirds. The cell would be two thirds sand. The curve
makes small numbers much smaller, and large ones less so. So the largest weight would always
win. Weights are numbers. They are no colours, even in a picture file.

</details>

### The island's set

> **Jump:** in Chapter 36, set 1 held the heightmap, for the vertex shader. From here on it
> holds everything that the island is made of, for everyone who draws or computes something
> on it. Keep this plan in mind, because all later chapters follow it: **set 0 is the frame,
> set 1 is the island, and set 2 is whatever a pass needs for itself.**

The vertex shader reads the heightmap, and the fragment shader will read the map. In Chapter
39 a compute shader reads both, to plant ferns. So every binding of this set is for all
three. Two constants say that, one in the words of a descriptor set and one in those of a
barrier. They are the beginning of a new file:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 38: what the ground is made of: the island's material map, and six photographs of it
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Horizon/GroundMaterials.h
#pragma once

#include <vulkan/vulkan.h>

namespace pf::demos::horizon {

// Section 2: who reads the island's images (set 1, Terrain): whatever draws or computes over the island, so
// every binding is visible to these stages, and every upload's last barrier makes them wait for it.
inline constexpr VkShaderStageFlags ISLAND_STAGES =
    VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_COMPUTE_BIT;
inline constexpr VkPipelineStageFlags2 ISLAND_READERS =
    VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;

} // namespace pf::demos::horizon
```

`Terrain.h` includes it, before all others:

```cpp
#include "PillowFort/Demos/Horizon/GroundMaterials.h"
```

**Write it:** `CreateHeightmapSet` becomes `CreateIslandSet`, also in `Terrain.h` and in
`Initialize`. The set has two bindings now: 0 is the heightmap, 1 is the new picture. Both
go through the heightmap's sampler. Why does that one suit the map? Write the function so
that a third and a fourth binding cost hardly more than one line each.

<details>
<summary><code>CreateIslandSet</code></summary>

The heightmap's sampler is linear, within a level and between levels, and it clamps at the
edges. That is what the map needs: it lies over the same square, and beyond its edge there
is only sea.

```cpp
// Chapter 36 section 9: set 1, written once: nothing in it changes after Setup. Chapter 38 section 2: the
// island's set, every image of the island a pass may sample: binding 0 the heightmap; 1 the material map,
// through the heightmap's sampler, since it lies over the same square and its edge is sea too. Every binding
// is visible to every stage that may read it (ISLAND_STAGES); the next ones are free.
InitializationResult Terrain::CreateIslandSet()
{
    std::array<VkDescriptorSetLayoutBinding, 2> bindings{};
    for (uint32_t binding = 0; binding < bindings.size(); ++binding)
    {
        bindings[binding] = {
            .binding         = binding,
            .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .descriptorCount = 1,
            .stageFlags      = ISLAND_STAGES,
        };
    }
    if (!createDescriptorSets(m_context, bindings, m_setLayout, m_pool, { &m_set, 1 }))
    {
        return InitializationResult::failure("Creating the terrain's descriptor set failed.");
    }

    // One image for each binding, in binding order.
    const std::array<VkDescriptorImageInfo, 2> images{ {
        { m_heightmapSampler, m_heightmapView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
        { m_heightmapSampler, m_firstFile.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },   // for now
    } };
    std::array<VkWriteDescriptorSet, 2> writes{};
    for (uint32_t binding = 0; binding < writes.size(); ++binding)
    {
        writes[binding] = {
            .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet          = m_set,
            .dstBinding      = binding,
            .descriptorCount = 1,
            .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .pImageInfo      = &images[binding],
        };
    }
    vkUpdateDescriptorSets(m_context.device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
    return InitializationResult::success();
}
```

In `Terrain.h`:

```cpp
    InitializationResult CreateIslandSet();                                      // Chapter 36 section 9; Chapter 38 section 2
```

and in `Initialize`:

```cpp
    if (auto result = CreateIslandSet(); !result)    { return result; }         // Chapter 36 section 9; Chapter 38 section 2
```

</details>

**And one more place.** From now on the heightmap has other readers, too. Which line of
`UploadHeightmap` says who reads it next?

<details>
<summary>Check your answer</summary>

The last barrier, number (3), in both of its halves. Where they name
`VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT`, they now name `ISLAND_READERS`. If you forget this,
no validation layer will tell you: the upload and the drawing are two submissions with a
fence between them, and the layer does not look across it (Chapter 36, section 8). You have
to know it.

</details>

### In the shader

Binding 0 is declared in `TerrainHeight.glsl`, and so far only the vertex shader includes
that file. From now on it declares the whole island. Its first lines say so:

```glsl
// Shaders/Horizon/TerrainHeight.glsl - Chapter 36: the ground's height at any point, as the rings draw it.
// An include: Terrain.vert.glsl includes it after its TerrainDraw block, named `terrain`, which it reads.
// Terrain.cpp keeps a copy on the CPU (Terrain::HeightAt); change one and you must change the other.
// Chapter 38: it declares the whole of set 1, the island, so any pass that reads the island includes it, and
// declares `TerrainDraw terrain;` first in its push block.
#ifndef PF_HORIZON_TERRAIN_HEIGHT_GLSL
#define PF_HORIZON_TERRAIN_HEIGHT_GLSL
```

Under binding 0 comes the new one, for now as an ordinary texture:

```glsl
layout(set = 1, binding = 1) uniform sampler2D firstFile;   // for now (section 2)
```

In `Terrain.frag.glsl`, after `HorizonShading.glsl`:

```glsl
#include "TerrainHeight.glsl"     // Chapter 38 section 2: set 1, the island
```

and in `main`, after the haze:

```glsl
    // For now (section 2): the first file as it is, on the land.
    vec3 stored = texture(firstFile, /* your uv */).rgb;
    if (groundHeight >= 0.0) { color = stored; }
```

**Which `uv`?** The map covers the same square as the heightmap, 32,768 m wide, and it does
not have its middle under the world's origin. You have done this once already, in
`mapHeight`.

<details>
<summary>The <code>uv</code></summary>

```glsl
    vec3 stored = texture(firstFile, (worldPosition.xz + MAP_ORIGIN) / terrain.heightmap.x + 0.5).rgb;
```

`MAP_ORIGIN` is the point of the map that lies under the world's origin. Divided by the
map's side it is a part of the map, and 0.5 moves the middle to the middle.

</details>

### Checkpoint 1: where the water runs

Build, and look down from the viewpoint.

- [ ] A green island with a thin red rim along the coast.
- [ ] Blue streams run down the valleys. Two of them come straight towards you.
- [ ] The mountains are black.

If the streams run over the hills and not down the valleys, `MAP_ORIGIN` is missing, or its
sign is wrong. If the demo does not start, and the log says that `IslandMaterials0.png`
could not be decoded, then the file is a small text file and not a picture. In the private
repository it is kept in Git LFS: run `git lfs pull`, and build again.

Black means: none of the three. The other three weights are in the second file.

### An image with layers

You could give the second file a binding of its own, and for two files that would be fine.
But in Part 2 there will be twelve more pictures, and a loop that wants to read "picture
number *i*". A device has to allow only 16 of them in one shader stage, too, and set 0 has
used some. So put them into **one image with several layers**, as Chapter 17 did with its
shadow maps. All layers have the same size and format. In the shader the layer is one more
coordinate.

The image gets an owner, `GroundMaterials`. Above the two constants, `GroundMaterials.h`
gets more includes and the six names. The order of the names is the order of the weights:

```cpp
#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include <vulkan/vulkan.h>
#include <vma/vk_mem_alloc.h>

#include <array>
#include <cstdint>
#include <vector>

namespace pf::demos::horizon {

// Section 1: the six materials, in the order the map stores their weights: weight i is in layer i / 3 of the
// map, channel i % 3. Section 5: the photographs' layers use the same order.
inline constexpr uint32_t GROUND_LAYERS = 6;
inline constexpr std::array<const char*, GROUND_LAYERS> GROUND_NAMES{ "Sand", "Grass", "Soil", "Scree", "Rock", "Snow" };
```

and under the constants the image and the class:

```cpp
// Section 2: an image of one or more layers with every mip level, and the view the shaders read it through.
struct LayeredImage
{
    VkImage       image      = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    VkImageView   view       = VK_NULL_HANDLE;
};

// The island's materials. The terrain owns one, and puts its images in the island's set.
class GroundMaterials
{
public:
    GroundMaterials() = default;
    GroundMaterials(const GroundMaterials&) = delete;
    GroundMaterials& operator=(const GroundMaterials&) = delete;

    // Section 2: the material map, from its two files to a two-layer image. Missing files are reported, not
    // fatal: a one-texel stand-in keeps the set valid. `mapMetres` is the side of the square the map covers,
    // the heightmap's.
    InitializationResult Initialize(const vulkan_graphics::VulkanContext& context, float mapMetres);
    void                 Shutdown();   // the host has idled the device; safe after a partial Initialize

    // Section 2: the map's side in texels, 0 when it could not be loaded; and what the island's set points at.
    uint32_t    MapSize() const { return m_hasMap ? m_mapSize : 0; }
    VkImageView MapView() const { return m_map.view; }

private:
    void LoadMap();   // section 2

    vulkan_graphics::VulkanContext m_context;   // copies of borrowed handles
    float                          m_mapMetres = 0.0f;

    // Section 2: the map. Level 0 of both layers stays on the CPU (section 4), four bytes a texel.
    std::vector<uint8_t> m_mapTexels;
    uint32_t             m_mapSize = 0;       // texels per side
    bool                 m_hasMap  = false;   // false: a one-texel stand-in, and Chapter 37's ground
    LayeredImage         m_map;
};
```

`GroundMaterials.cpp` begins like this:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 38: what the ground is made of: the island's material map, and six photographs of it
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Horizon/GroundMaterials.cpp
#include "PillowFort/Demos/Horizon/GroundMaterials.h"

#include "PillowFort/ErrorReporting/Log.h"
#include "PillowFort/UsdImport/UsdImport.h"
#include "PillowFort/VulkanGraphics/ExecutableFiles.h"

#include <algorithm>
#include <bit>
#include <cstring>
#include <filesystem>
#include <format>
#include <utility>
```

<a id="ch38-layers"></a>

### Attempt CH38-layers: one upload, any number of layers

`UploadHeightmap` knows what it uploads, and it makes one layer. Write it once more, as a
function that knows neither. It stands in `GroundMaterials.cpp`, under the includes, at file
scope:

```cpp
static InitializationResult uploadLayers(pf::vulkan_graphics::VulkanContext& context, VkFormat format,
                                         uint32_t side, uint32_t layers, const uint8_t* pixels,
                                         VkPipelineStageFlags2 readers, pf::demos::horizon::LayeredImage& out);
```

- `pixels` holds `layers` square pictures, one after the other, `side` texels wide, with
  four bytes for each texel.
- `out` gets the image, its memory and its view.
- `readers` are the stages that will sample it. The last barrier makes them wait until the
  image is there.
- `transitionLevels` comes along, as `transitionLayers`, with one parameter more.
- You need not ask whether the device can sample, filter and blit the format. For
  `R8G8B8A8_UNORM` and `_SRGB` every device can.

**Acceptance:** Checkpoint 2, with no word from validation.

**Transfer:** suppose the barrier before each blit names one layer, and everything else
names all of them. What is wrong with the second layer when the blit reads it? Try it: which
message do you expect?

<details>
<summary>Hint 1: where layers count</summary>

In six places: the size of the staging buffer, the image, the barriers, the copy, the blit,
and the view.

</details>

<details>
<summary>Hint 2: how many copies?</summary>

One. The layers lie one after the other in the buffer, and `layerCount` in the copy's
`imageSubresource` takes them all. One blit makes a mip level of *every* layer in the same
way, each from the same layer one level above.

</details>

<details>
<summary>Hint 3: what kind of view?</summary>

`VK_IMAGE_VIEW_TYPE_2D_ARRAY`. That is what `sampler2DArray` in the shader asks for, also
when there is only one layer.

</details>

<details>
<summary>Worked solution: <code>transitionLayers</code> and <code>uploadLayers</code></summary>

`transitionLayers` is `transitionLevels` with a new name and one more parameter. Its first lines:

```cpp
// File scope, above the namespace block. Section 2: Chapter 36's transitionLevels, for every layer of an
// image at once.
static void transitionLayers(VkCommandBuffer commandBuffer, VkImage image, uint32_t firstLevel, uint32_t levels,
                             uint32_t layers, VkImageLayout oldLayout, VkImageLayout newLayout,
```

and at the end of its barrier:

```cpp
        .subresourceRange    = { VK_IMAGE_ASPECT_COLOR_BIT, firstLevel, levels, 0, layers },
```

The upload:

```cpp
// File scope, above the namespace block. Section 2: the upload with a mip chain a third time, after Chapter 15's
// uploadTexture and Chapter 36's UploadHeightmap, now with a layer count. `pixels` holds `layers` square images
// of `side` x `side` texels of four bytes, one after the other; `out` becomes an image of that many layers with
// every mip level, made on the GPU, and its 2D_ARRAY view. `readers` are the stages that sample it once made.
static InitializationResult uploadLayers(pf::vulkan_graphics::VulkanContext& context, VkFormat format,
                                         uint32_t side, uint32_t layers, const uint8_t* pixels,
                                         VkPipelineStageFlags2 readers, pf::demos::horizon::LayeredImage& out)
{
    using namespace pf::vulkan_graphics;
    const uint32_t levels = std::bit_width(side);   // 1,024 down to 1: 11 levels
    const VkImageCreateInfo imageInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = format,
        .extent        = { side, side, 1 },
        .mipLevels     = levels,
        .arrayLayers   = layers,
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocationInfo{ .usage = VMA_MEMORY_USAGE_AUTO };
    if (vmaCreateImage(context.allocator, &imageInfo, &allocationInfo, &out.image, &out.allocation, nullptr) != VK_SUCCESS)
    {
        return InitializationResult::failure("vmaCreateImage failed for a ground image.");
    }

    // The layers back to back, as `pixels` holds them: one copy region covers them all.
    const VkDeviceSize size    = VkDeviceSize(side) * side * 4 * layers;
    AllocatedBuffer    staging = createBuffer(context, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
    if (staging.buffer == VK_NULL_HANDLE || staging.mapped == nullptr)
    {
        destroyBuffer(context, staging);
        return InitializationResult::failure("Creating a ground image's staging buffer failed.");
    }
    std::memcpy(staging.mapped, pixels, static_cast<size_t>(size));
    if (vmaFlushAllocation(context.allocator, staging.allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        destroyBuffer(context, staging);
        return InitializationResult::failure("Flushing a ground image's staging buffer failed.");
    }

    const InitializationResult uploaded = immediateSubmit(context, [&](VkCommandBuffer commandBuffer) {
        // (1) What is written: every level of every layer, by the copy or a blit. Who reads it next: nothing
        //     yet. The layout: from nothing to TRANSFER_DST.
        transitionLayers(commandBuffer, out.image, 0, levels, layers,
                         VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                         VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                         VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);

        const VkBufferImageCopy region{
            .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, layers },
            .imageExtent      = { side, side, 1 },
        };
        vkCmdCopyBufferToImage(commandBuffer, staging.buffer, out.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1,
                               &region);

        int32_t above = static_cast<int32_t>(side);
        for (uint32_t level = 1; level < levels; ++level)
        {
            // (2) What was written: the level above, in every layer, by the copy or the blit before. Who reads
            //     it next: this blit. The layout: TRANSFER_DST to TRANSFER_SRC.
            transitionLayers(commandBuffer, out.image, level - 1, 1, layers,
                             VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                             VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                             VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);

            // One blit makes this level in every layer: each layer from the same layer above it.
            const int32_t half = std::max(above / 2, 1);
            const VkImageBlit blit{
                .srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, level - 1, 0, layers },
                .srcOffsets     = { { 0, 0, 0 }, { above, above, 1 } },
                .dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, level, 0, layers },
                .dstOffsets     = { { 0, 0, 0 }, { half, half, 1 } },
            };
            vkCmdBlitImage(commandBuffer, out.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                           out.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);
            above = half;
        }

        // (3) What was written: the last level, by the last blit (or, for a one-texel image, by the copy); the
        //     levels above it were only read since. Who reads it next: whatever samples the island, in a later
        //     submission, `readers`. The layouts: every level of every layer to SHADER_READ_ONLY.
        if (levels > 1)
        {
            transitionLayers(commandBuffer, out.image, 0, levels - 1, layers,
                             VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                             VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_NONE,
                             readers, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        }
        transitionLayers(commandBuffer, out.image, levels - 1, 1, layers,
                         VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                         VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                         readers, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    });
    destroyBuffer(context, staging);
    if (!uploaded) { return uploaded; }

    const VkImageViewCreateInfo viewInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = out.image,
        .viewType         = VK_IMAGE_VIEW_TYPE_2D_ARRAY,
        .format           = format,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, levels, 0, layers },
    };
    VkImageView createdImageView = VK_NULL_HANDLE;
    if (vkCreateImageView(context.device, &viewInfo, nullptr, &createdImageView) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateImageView failed for a ground image.");
    }
    out.view = createdImageView;
    return InitializationResult::success();
}
```

**The transfer.** The second layer is still in the layout of the copy,
`TRANSFER_DST_OPTIMAL`, and the blit says that it is in `TRANSFER_SRC_OPTIMAL`. Validation
reports `VUID-vkCmdBlitImage-srcImageLayout-00221` at the first blit, with the number of the
layer and of the mip level. Beside it stands `SYNC-HAZARD-READ-AFTER-WRITE`, because nothing
makes that blit wait for the copy. And the last barrier gets
`VUID-VkImageMemoryBarrier2-oldLayout-01197`: it takes the second layer out of a layout in
which it never was.

</details>

**Build here once.** There is a new `.cpp` file, so run `GenerateProjects.bat` first. The
picture stays as it was, because nobody calls `uploadLayers` yet. The compiler warns about
that (C4505). If it says anything else, look at what you typed since Checkpoint 1.

### Two files, one image

Under your two functions the namespace opens:

```cpp
namespace pf::demos::horizon {

using namespace vulkan_graphics;

// Section 2: the material map Assets/Terrain/make_island.py writes beside the heightmap: two RGB files, three
// weights each, in Assets/Terrain/Island/ beside the executable.
constexpr std::array<const char*, 2> MAP_FILES{ "IslandMaterials0.png", "IslandMaterials1.png" };
```

**Write three functions:**

- `LoadMap` reads both files into `m_mapTexels`, one after the other. A file that is
  missing, or not square, or not as large as the other, is a warning in the log and no
  failure. Then the map is one texel of grass, in two layers, and `m_hasMap` is false. The
  set always gets an image, and the ground stays as it was.
- `Initialize` keeps what it is given, loads the map and uploads it. Which format, and which
  readers?
- `Shutdown` gives back what `Initialize` made. It must also be safe when `Initialize`
  stopped half way, or never ran.

<details>
<summary>The three functions</summary>

```cpp
// Section 2: the two files, decoded by the importer, one after the other in m_mapTexels: layer 0 (sand, grass,
// soil), then layer 1 (scree, rock, snow). Anything wrong is reported, not fatal: a one-texel stand-in of two
// layers keeps the set valid, and the terrain draws Chapter 37's ground.
void GroundMaterials::LoadMap()
{
    const std::filesystem::path folder = executableDirectory() / "Assets" / "Terrain" / "Island";
    m_mapTexels.clear();
    for (const char* name : MAP_FILES)
    {
        usd_import::RgbaImage8 image;
        if (auto result = usd_import::ImportRgbaImage8(folder / name, image); !result)
        {
            Log::warning(std::format("No material map: {} The ground keeps Chapter 37's colours.", result.message()).c_str());
            break;
        }
        if (image.width != image.height || (!m_mapTexels.empty() && image.width != m_mapSize))
        {
            Log::warning(std::format("No material map: {} is {} x {}, not square or not the other's size.", name,
                                     image.width, image.height).c_str());
            break;
        }
        m_mapSize = image.width;
        m_mapTexels.insert(m_mapTexels.end(), image.texels.begin(), image.texels.end());
    }
    m_hasMap = m_mapTexels.size() == size_t(m_mapSize) * m_mapSize * 4 * 2 && m_mapSize > 0;
    if (m_hasMap)
    {
        Log::info(std::format("Material map: {} x {} texels of {} m, 6 weights.", m_mapSize, m_mapSize,
                              m_mapMetres / static_cast<float>(m_mapSize)).c_str());
        return;
    }
    m_mapSize   = 1;
    m_mapTexels = { 0, 255, 0, 255, 0, 0, 0, 255 };   // grass, in both layers' order
}
```

```cpp
InitializationResult GroundMaterials::Initialize(const VulkanContext& context, float mapMetres)
{
    m_context   = context;
    m_mapMetres = mapMetres;

    // Section 2: the map, two layers. The GPU must read the weights as they are stored: UNORM, never SRGB.
    LoadMap();
    if (auto result = uploadLayers(m_context, VK_FORMAT_R8G8B8A8_UNORM, m_mapSize, 2, m_mapTexels.data(),
                                   ISLAND_READERS, m_map);
        !result)
    {
        return result;
    }
    return InitializationResult::success();
}
```

```cpp
void GroundMaterials::Shutdown()
{
    const VkDevice device = m_context.device;
    if (device == VK_NULL_HANDLE)
    {
        return;   // Initialize never ran
    }
    vkDestroyImageView(device, m_map.view, nullptr);
    vmaDestroyImage(m_context.allocator, m_map.image, m_map.allocation);
    std::vector<uint8_t>{}.swap(m_mapTexels);   // gives the memory back, not only the elements
    m_mapMetres = 0.0f;
    m_mapSize   = 0;
    m_hasMap    = false;
    m_map       = {};
    m_context   = {};
}
```

A handle that was never made is null, and to destroy a null handle does nothing.

</details>

The terrain owns the class. In `Terrain.h` the member goes after the heightmap's members,
and above the three handles of the set:

```cpp
    // Chapter 38 section 2: what the ground is made of, whose images join set 1.
    GroundMaterials m_materials;
```

```cpp
    // Chapter 38 section 2: what the ground is made of, for the panel.
    const GroundMaterials& Materials() const { return m_materials; }
```

(The second one is public, after `TreeInCell`.) And now take the first file out again:
`m_firstFile`, its include, the block in `Initialize` and the line in `Shutdown`. In their
places:

```cpp
    if (auto result = m_materials.Initialize(m_context, MAP_SIZE); !result) { return result; }   // Chapter 38 section 2
```

```cpp
    m_materials.Shutdown();                                        // Chapter 38 section 2
```

In `CreateIslandSet` the second image is `m_materials.MapView()`. In `TerrainHeight.glsl`
binding 1 becomes

```glsl
// Chapter 38 section 2: the material map, two layers of three weights, through the heightmap's sampler.
layout(set = 1, binding = 1) uniform sampler2DArray groundMap;
```

And the line in `main` reads layer 1, for now:

```glsl
    vec3 stored = texture(groundMap, vec3((worldPosition.xz + MAP_ORIGIN) / terrain.heightmap.x + 0.5, 1.0)).rgb;
```

### Checkpoint 2: the other half

**Predict** what you will see. Then build, and look down from the viewpoint.

- [ ] The log says `Material map: 1024 x 1024 texels of 32 m, 6 weights.`

<details>
<summary>What you see</summary>

Now the lowlands are black, and the mountains have a colour: green on the ridges, which is
rock, and red below them, which is scree. Snow would be blue. There is almost none, 0.15 km²
on the whole island, because the high ground is nearly everywhere too steep for it.

</details>

If validation complains about a layout, look at the number of layers in your barriers.

### Six weights

Everything about materials goes into one include, `Shaders/Horizon/GroundMaterials.glsl`. It
declares no bindings. The images come in as arguments, so that a compute shader can use the
same functions later. It begins with the six names and a colour for each of them, one that
you cannot mistake for another:

```glsl
// Shaders/Horizon/GroundMaterials.glsl - Chapter 38: what the ground is made of, from afar and up close. An
// include with no bindings of its own, as ForestDensity.glsl: the caller passes the island's images (set 1,
// declared in TerrainHeight.glsl). GroundMaterials::WeightsAt is the CPU's copy of groundWeights; change one
// and you must change the other.
#ifndef PF_HORIZON_GROUND_MATERIALS_GLSL
#define PF_HORIZON_GROUND_MATERIALS_GLSL

#include "HorizonTypes.h"       // MAP_ORIGIN, GROUND_*_FALSE

// Section 1: the six materials, in the order the map stores their weights and the photographs their layers.
const uint SAND  = 0u;
const uint GRASS = 1u;
const uint SOIL  = 2u;
const uint SCREE = 3u;
const uint ROCK  = 4u;
const uint SNOW  = 5u;

// Section 2: each material's false color, for the panel's "Show materials" (HorizonTypes.h).
const vec3 FALSE_COLORS[6] = vec3[](GROUND_SAND_FALSE.rgb, GROUND_GRASS_FALSE.rgb, GROUND_SOIL_FALSE.rgb,
                                    GROUND_SCREE_FALSE.rgb, GROUND_ROCK_FALSE.rgb, GROUND_SNOW_FALSE.rgb);
```

and ends with `#endif`. The colours are in `HorizonTypes.h`, because the panel will need
them, too. After `TERRAIN_SHOW_FOREST`:

```c
/* Chapter 38 section 2: each material's false colour, linear, for Show materials and the panel's readout. */
#define GROUND_SAND_FALSE   vec4(0.90f, 0.70f, 0.20f, 1.0f)
#define GROUND_GRASS_FALSE  vec4(0.10f, 0.60f, 0.10f, 1.0f)
#define GROUND_SOIL_FALSE   vec4(0.35f, 0.15f, 0.05f, 1.0f)
#define GROUND_SCREE_FALSE  vec4(0.80f, 0.10f, 0.80f, 1.0f)
#define GROUND_ROCK_FALSE   vec4(0.50f, 0.50f, 0.50f, 1.0f)
#define GROUND_SNOW_FALSE   vec4(1.00f, 1.00f, 1.00f, 1.0f)
```

Your `uv` from checkpoint 1 becomes a function:

```glsl
// Section 2: where xz lies on the material map: mapHeight's uv (Chapter 36 section 9), since the map covers
// the heightmap's square.
vec2 groundMapUv(vec2 xz, float mapSide)
{
    return (xz + MAP_ORIGIN) / mapSide + 0.5;
}
```

<a id="ch38-weights-with-a-conservation-rule"></a>

### Attempt CH38-weights-with-a-conservation-rule: six weights out of two layers

```glsl
void groundWeights(sampler2DArray map, vec2 uv, out float w[6]);
```

- Layer 0 has sand, grass and soil in red, green and blue. Layer 1 has scree, rock and snow.
- The six have to add up to 1, or the ground gets darker or brighter where they do not. As
  they are stored they do not quite: each was rounded for itself. Take a cell of 0.5, 0.25
  and 0.25. Which three bytes are stored, and what is their sum?
- `w[SAND]`, `w[GRASS]` and so on: the names are the indices.

**Acceptance:** Checkpoint 3. Its last test is made for this function.

**Transfer:** somebody brings a map from another tool, and in the sea all six numbers are 0.
What does your function return there, and what would you do about it?

<details>
<summary>Hint 1: two reads</summary>

`texture(map, vec3(uv, 0.0)).rgb` is layer 0. The third coordinate is the layer.

</details>

<details>
<summary>Hint 2: the sum</summary>

128, 64 and 64 make 256, and not 255. Other cells come to 254. It does not matter what the
sum is, if you divide by it.

</details>

<details>
<summary>Hint 3: where to divide</summary>

*After* the reads. The sampler has averaged four texels by then, and each of them may have
had another sum.

</details>

<details>
<summary>Worked solution: <code>groundWeights</code></summary>

```glsl
// Section 2: the six weights at uv, from the map's two layers. Each stored weight was rounded on its own, so
// a texel's six add up to a little more or less than 1: dividing by their sum puts that right.
void groundWeights(sampler2DArray map, vec2 uv, out float w[6])
{
    vec3 first  = texture(map, vec3(uv, 0.0)).rgb;   // sand, grass, soil
    vec3 second = texture(map, vec3(uv, 1.0)).rgb;   // scree, rock, snow
    float sum = first.r + first.g + first.b + second.r + second.g + second.b;
    w[SAND]  = first.r / sum;
    w[GRASS] = first.g / sum;
    w[SOIL]  = first.b / sum;
    w[SCREE] = second.r / sum;
    w[ROCK]  = second.g / sum;
    w[SNOW]  = second.b / sum;
}
```

**The transfer.** 0 / 0 is not a number, and such a pixel becomes black or garbage, on every
graphics card in its own way. You could divide by `max(sum, 0.001)`, and call it sand when
the sum is smaller. This island's map needs no such care: the script gives every cell its
six weights, also in the sea.

</details>

**Write it:** `groundFalseColor`, which makes one colour of the six: each material's, by its weight.

```glsl
vec3 groundFalseColor(float w[6]);
```

<details>
<summary><code>groundFalseColor</code></summary>

```glsl
// Section 2: the weights as false colors.
vec3 groundFalseColor(float w[6])
{
    vec3 color = vec3(0.0);
    for (uint i = 0u; i < 6u; ++i)
    {
        color += w[i] * FALSE_COLORS[i];
    }
    return color;
}
```

</details>

### Two switches, and five places to go to

You will want to compare with the old ground, and to see the false colours when you need
them. In `HorizonTypes.h`, right after `TERRAIN_SHOW_FOREST`:

```c
#define TERRAIN_GROUND          32u    /* Chapter 38 section 2: the material map is loaded and switched on */
#define TERRAIN_SHOW_MATERIALS  64u    /* Chapter 38 section 2: the map's weights, in false colours */
```

In `TerrainSettings`, after `showForest`:

```cpp
    // Chapter 38 section 2: the ground's switches, each named with the section from which it does something.
    bool groundMaterials = true;    // sections 2, 3: off, Chapter 37's ground
    bool showMaterials   = false;   // section 2: the map's weights, in false colours
```

In `Terrain::Record`, after the line with `TERRAIN_SKY`:

```cpp
    // Chapter 38 section 2: the map is read while it was loaded and the panel says so.
    const bool ground = m_materials.MapSize() > 0 && settings.groundMaterials;
    if (ground)                  { flags |= TERRAIN_GROUND; }
    if (settings.showMaterials)  { flags |= TERRAIN_SHOW_MATERIALS; }
```

In `Terrain.frag.glsl`, include `GroundMaterials.glsl` after `TerrainHeight.glsl`. In
`main`, take the two lines from checkpoint 1 out again. After `V` comes the first question
of all:

```glsl
    // Chapter 38 section 2: what the ground is made of here. The push constant's flag is the same for every
    // pixel, so the map's implicit derivatives are fine inside the test.
    bool  ground = (terrain.flags & TERRAIN_GROUND) != 0u;
    float w[6];
    if (ground)
    {
        groundWeights(groundMap, groundMapUv(worldPosition.xz, terrain.heightmap.x), w);
    }
```

and after the haze:

```glsl
    // Chapter 38 section 2: the map's weights on the land, as false colors.
    if ((terrain.flags & TERRAIN_SHOW_MATERIALS) != 0u && ground && groundHeight >= 0.0)
    {
        color = groundFalseColor(w);
    }
```

On the panel the ground gets a group of its own. `HorizonDemo.h` declares it after `GoTo`:

```cpp
    void                 DrawGroundControls();                                 // Chapter 38: sections 2, 4, 5, 11
```

`DrawPanel` calls it after the objects' group:

```cpp
        DrawGroundControls();    // Chapter 38 section 2
```

And you need places to look at. Each of these five has one material that is plain to see.
They go into `HorizonDemo.cpp`, above `LEVEL_COLORS`:

```cpp
// Chapter 38 section 2: places to look at the ground from, each where one material is plain to see.
constexpr std::array<View, 5> GROUND_VIEWS{ {
    { "Shore", { 2265.0f, 1400.0f }, 2.0f, -15.0f, -6.0f },      // a beach, looking along it
    { "Meadow", { -80.0f, -208.0f }, 25.0f, 150.0f, -12.0f },  // grass, and no forest
    { "Stream", { 524.0f, -532.0f }, 2.0f, 45.0f, -5.0f },     // beside a line of soil
    { "Cliff", { -3495.0f, 820.0f }, 2.0f, 36.0f, 35.0f },     // a rock face, 50 m off
    { "Snow", { -4344.0f, 1312.0f }, 2.0f, -102.0f, 0.0f },    // on the snow of a high ridge
} };
```

The group itself is the last function of the file:

```cpp
// Chapter 38: the ground's group, a header of its own below Times, closed at first, so that nothing above it
// moves.
void HorizonDemo::DrawGroundControls()
{
    if (!ImGui::CollapsingHeader("Ground"))
    {
        return;
    }
    // Section 2: what was loaded, at the top, in view as soon as the header opens.
    const GroundMaterials& materials = m_terrain.Materials();
    const uint32_t         mapSize   = materials.MapSize();
    if (mapSize > 0) { ImGui::Text("Map  %u x %u, 6 weights", mapSize, mapSize); }
    else             { ImGui::TextUnformatted("Map  none"); }

    // Section 2: the switches.
    ImGui::Checkbox("Ground materials", &m_terrainSettings.groundMaterials);
    ImGui::SameLine();
    ImGui::Checkbox("Show materials", &m_terrainSettings.showMaterials);

    // Section 2: places to look from.
    for (const View& view : GROUND_VIEWS)
    {
        if (ImGui::Button(view.label)) { GoTo(view.xz, view.height, view.yaw, view.pitch); }
        ImGui::SameLine();
    }
    ImGui::NewLine();
}
```

### Checkpoint 3: what the ground is made of

There is a new shader file, so run `GenerateProjects.bat` again. (The build watches only
those include files that it knew when the projects were made. Without this, a later change
in `GroundMaterials.glsl` alone would not be compiled, and nothing would tell you.) Build,
open **Ground** in the panel, and tick **Show materials**. From the viewpoint, brown streams
run through green lowlands. The mountains are grey, with magenta scree below their cliffs,
and along the far coast runs a yellow rim. Then go to the five places. In a window of 1280 ×
720 you can test three pixels with a screenshot:

- [ ] **Shore**, at (800, 600): the beach. It is sand and nothing else. **Which bytes must
      it have?** Its false colour is (0.9, 0.7, 0.2), and the screen stores the encoded
      values.
- [ ] **Cliff**, at (640, 300): the face. It is all rock, (0.5, 0.5, 0.5).
- [ ] **Stream**, at (400, 294): soil with a little grass.

<details>
<summary>Check your answers</summary>

(243, 218, 124) on the beach and (188, 188, 188) on the cliff, both exactly. At the stream
it is (157, 116, 65), give or take 1: soil alone would be (160, 108, 63), and one twentieth
of grass moves it a little towards green.

</details>

- [ ] Without the tick at **Ground materials**, "Show materials" does nothing: the map is
      not read at all.
- [ ] **Do your six add up to 1?** The three pixels cannot tell you, because the cells
      around them have a sum of 255 anyway. So put this in front of the last line of `main`,
      for one build, and go to **Snow**:

  ```glsl
      color = vec3(200.0 * abs(w[SAND] + w[GRASS] + w[SOIL] + w[SCREE] + w[ROCK] + w[SNOW] - 1.0));   // for one build
  ```

  The ground has to be black everywhere. Without the division nearly a third of it would be
  grey here, wherever six rounded numbers do not make 255. Take the line out again.

## 3. Painting by the map

### Six colours

The false colours say what is there. Now the ground gets colours that look like it. Sand,
grass and snow keep those of Chapter 36. Rock is a little greyer than there: under a blue sky
the brown of that chapter looks mauve. Soil is a dark brown. Scree is a grey, lighter than the
rock above it, because stone that has just broken off is paler. In `HorizonTypes.h`, after the
false colours:

```c
/* Chapter 38 section 3: what each material looks like from afar, linear: Chapter 36's sand, grass and snow
   (the numbers its groundAlbedo keeps, for when there is no map), a greyer rock, and soil and scree. vec4,
   since the C++ side has no vec3 here; alpha unused. */
#define GROUND_SAND_COLOR   vec4(0.45f, 0.40f, 0.28f, 1.0f)
#define GROUND_GRASS_COLOR  vec4(0.08f, 0.15f, 0.04f, 1.0f)
#define GROUND_SOIL_COLOR   vec4(0.10f, 0.07f, 0.04f, 1.0f)
#define GROUND_SCREE_COLOR  vec4(0.23f, 0.22f, 0.20f, 1.0f)
#define GROUND_ROCK_COLOR   vec4(0.21f, 0.195f, 0.17f, 1.0f)
#define GROUND_SNOW_COLOR   vec4(0.80f, 0.82f, 0.85f, 1.0f)
```

and in `GroundMaterials.glsl`, after `FALSE_COLORS`:

```glsl
// Section 3: each material's color from afar (HorizonTypes.h).
const vec3  GROUND_COLORS[6] = vec3[](GROUND_SAND_COLOR.rgb, GROUND_GRASS_COLOR.rgb, GROUND_SOIL_COLOR.rgb,
                                      GROUND_SCREE_COLOR.rgb, GROUND_ROCK_COLOR.rgb, GROUND_SNOW_COLOR.rgb);
```

**Write it:** `groundFarColor(w)`, after `groundFalseColor`. It is the colour of the ground
from the air.

<details>
<summary><code>groundFarColor</code></summary>

```glsl
// Section 3: the ground's color from afar: each material's color, by its weight.
vec3 groundFarColor(float w[6])
{
    vec3 color = vec3(0.0);
    for (uint i = 0u; i < 6u; ++i)
    {
        color += w[i] * GROUND_COLORS[i];
    }
    return color;
}
```

</details>

In `main` the land has two ways from here on: Chapter 36's, for when the switch is off or
there is no map, and yours. Both need the sun's shadow. The `else` after the water becomes

```glsl
    else
    {
        vec3  N      = normalize(vertexNormal);
        float sunLit = sunShadow(worldPosition, N, viewDepth);   // Chapter 37 section 8, for either branch
        if (!ground)
        {
            color = groundAlbedo(groundHeight, N.y) * lightAt(N, sunLit);
        }
        else
        {
            // Chapter 38 section 3: the color from afar, by the map's weights.
            vec3 albedo = groundFarColor(w);
            color = albedo * lightAt(N, sunLit);
        }
    }
```

### Checkpoint 4: an island made of something

- [ ] From the viewpoint, thin brown streams run down the valleys. The mountains are grey,
      with paler scree below their cliffs, and a pale line of beach runs along the far
      coast.
- [ ] Untick **Ground materials** and tick it again. That is Chapter 37's ground, and yours.
- [ ] Press **Village**. **Why is the ground brown there,** and why is that no mistake?
- [ ] Press **Meadow**. On your right rises a slope as steep as a roof, and it is as green
      as the meadow. **What does the map say about it, and why?** Tick **Show materials**.

<details>
<summary>Check your answers</summary>

The village stands on the bed of a stream. Chapter 37 put it there by hand, on flat ground,
before there was a map that says where the water runs.

For the slope the map says grass, 94 to 98 %. The script measured each cell's slope between
its two neighbours, over 64 m. What is steep for 20 or 30 m only, it did not see. More than
a fifth of all the steep ground on the island is like this.

</details>

### What the shader knows

The shader can see it, because it has a normal for each pixel. But the script speaks of
slopes: the coat of rock begins at 0.65, and at 1.05 it covers everything. The shader has
`up`, the *y* of the normal. It is 1 on flat ground and 0 on a wall.

**Work it out:** ground with the slope *s* has the normal (−*s*, 1, 0), before you normalize
it. What is its *y* after that? And what is it for 0.65 and for 1.05?

<details>
<summary>Check your answer</summary>

The vector is √(1 + *s*²) long, so *y* = 1 / √(1 + *s*²). For 0.65 that is 0.84, and for
1.05 it is 0.69. The steeper the ground, the smaller the number.

</details>

<a id="ch38-steep-rock"></a>

### Attempt CH38-steep-rock: rock, and room for it

```glsl
void addSteepRock(inout float w[6], float up);
```

- `up` is the normal's *y*. From 0.84 down to 0.69 the pixel turns to rock, with a `smoothstep`.
- Where the map has more rock than that, everything stays as it is.
- Otherwise rock gets the new share. The other five share what is left, each in proportion
  to what it had. The six add up to 1 again.
- It goes after `groundFalseColor`. In `main` it comes before `albedo`: `addSteepRock(w, N.y);`

**Acceptance:** Checkpoint 5. And on paper: 0.6 grass, 0.2 soil and 0.2 rock, on a pixel
that is steep enough for half rock. What do your three weights add up to?

**Transfer:** fly away from the slope, and look back at it from 2 km. What will it look
like, and why? (Think of what Chapter 36 measures a normal over.)

<details>
<summary>Hint 1: how steep?</summary>

`1.0 - smoothstep(0.69, 0.84, up)` is 0 on gentle ground and 1 on steep. Compare it with `w[ROCK]`.

</details>

<details>
<summary>Hint 2: who gives way?</summary>

Before, the other five had 1 − *rock* together. Now they may have 1 − *steep*. By which
factor does each of them have to shrink?

</details>

<details>
<summary>Hint 3: the order</summary>

Multiply all six by that factor, also the rock. Then write the new share over the rock.
Think of what you need before you overwrite it.

</details>

<details>
<summary>Worked solution: <code>addSteepRock</code></summary>

```glsl
// Section 3: rock wherever this pixel is steep, which the map's 32 m cells cannot see: ledges and gullies.
// `up` is the normal's y. The script's slope band, 0.65 to 1.05 metres up per metre across, is `up` from
// 0.84 down to 0.69. Where that says more rock than the map, the other five make room in proportion.
void addSteepRock(inout float w[6], float up)
{
    float steep = 1.0 - smoothstep(0.69, 0.84, up);
    if (steep > w[ROCK])
    {
        float rest = (1.0 - steep) / (1.0 - w[ROCK]);
        for (uint i = 0u; i < 6u; ++i)
        {
            w[i] *= rest;
        }
        w[ROCK] = steep;
    }
}
```

On paper: the factor is 0.5 / 0.8 = 0.625. Grass gets 0.375, soil 0.125 and rock 0.5, which is 1.

**The transfer.** It is green again. Chapter 36 measures a normal over the cells of the
ring, and these grow with the distance: 8 m wide at 250 m, 32 m wide at 1 km. From there on
the shader sees no more than the script did. That is as it should be. A slope that is a few
pixels high would only flicker.

</details>

### Checkpoint 5: the slope again

- [ ] **Meadow**: bare rock comes down on your right, and passes softly into the grass.
- [ ] Tick **Show materials**: the slope is grey there, too. Why, when the map says grass?
- [ ] From the viewpoint hardly a pixel has changed.

<details>
<summary>Check your answer</summary>

`main` changes `w` itself, and the false colours are painted at its end. So this view shows
what the shader made of the map, and not only what is in the file.

</details>

### One green

Look at the grass of **Meadow** once more. It is one green, from your feet to the hills.

So multiply the colour by a number around 1 that is another one at every place. Chapter 37
has smooth noise for that, `valueNoise`, between 0 and 1. Take two waves of it, 160 m and 40
m long, six parts of the first to four of the second. The second is turned by 37 degrees, so
that the two grids do not lie on each other.

**Work it out:** `a` and `b` are the two noises. How do you make a factor of them that goes
from 1 − *V* to 1 + *V*, and is 1 on average?

<details>
<summary>Check your answer</summary>

1 + 2 · *V* · (0.6 · (*a* − 0.5) + 0.4 · (*b* − 0.5)). A noise less a half goes from −0.5 to
0.5, and so does the mix of two. Twice that is −1 to 1.

</details>

*V* will be 0.7. That sounds like a lot. But this noise hardly ever comes near its ends: on
nine tenths of the ground the colour changes by less than 36 %. And your screen shows less
than that, because 36 % more light is only about 15 % more in the byte that is stored.

And far away? You know the rule: a wave is drawn while it spans four cells, and by two it is
gone (Chapter 36, section 3). Here the cells are the pixels. So how much ground does a pixel
cover? `dFdx(worldPosition)` says how far the ground moves from this pixel to the next one
across, and `dFdy` to the next one down. The longer of the two is the pixel's **footprint**.

**Work it out:** from the viewpoint you look at ground that is 3 km away. In a window of 720
lines a pixel is 4.8 m wide there. But you see the ground aslant, so from front to back it
covers 17 m of it. What happens to the short wave, and what to the long one?

<details>
<summary>Check your answer</summary>

The wave of 40 m spans a little more than two pixels, so it is nearly gone. That of 160 m
spans more than nine, and is whole. Without the rule the short wave would be a pattern finer
than your pixels, and the far ground would flicker whenever you turn.

(In a larger window a pixel covers less, and the short wave stays for longer.)

</details>

`GroundMaterials.glsl` needs the noise, so include its file after `HorizonTypes.h`:

```glsl
#include "ForestDensity.glsl"   // valueNoise (Chapter 37 section 6)
```

After `GROUND_COLORS`:

```glsl
const float VARIATION = 0.7;   // at most 70 % lighter or darker; within 36 % over nine tenths of the ground
```

**Write it,** after `groundFarColor`:

```glsl
float groundVariation(vec2 xz, float footprint);
```

<details>
<summary><code>groundVariation</code></summary>

```glsl
// Section 3: a gain around 1 that makes the far color vary: two octaves of value noise, 160 m and 40 m across,
// the second turned 37 degrees. Each fades by Chapter 36 section 3's rule, against the ground a pixel covers
// (`footprint`, metres): whole while its wavelength spans four pixels, gone by two.
float groundVariation(vec2 xz, float footprint)
{
    vec2  turned = vec2(0.8 * xz.x - 0.6 * xz.y, 0.6 * xz.x + 0.8 * xz.y);
    float coarse = smoothstep(2.0 * footprint, 4.0 * footprint, 160.0) * (valueNoise(xz / 160.0) - 0.5);
    float fine   = smoothstep(2.0 * footprint, 4.0 * footprint, 40.0) * (valueNoise(turned / 40.0) - 0.5);
    return 1.0 + 2.0 * VARIATION * (0.6 * coarse + 0.4 * fine);
}
```

</details>

In `main`, after the weights and outside of every `if` (section 6 says why):

```glsl
    // Chapter 38 section 3: how far the ground moves from this pixel to the next across and down, and so how
    // much ground one pixel covers, in metres.
    vec3  dpx       = dFdx(worldPosition);
    vec3  dpy       = dFdy(worldPosition);
    float footprint = max(length(dpx), length(dpy));
```

On land, after `addSteepRock`, two lines take the place of the one with `albedo`:

```glsl
            float variation = groundVariation(worldPosition.xz, footprint);
            vec3  albedo    = groundFarColor(w) * variation;
```

### Under the water

Build, press **Shore**, and fly to the water's edge, 11 m to your right. Look straight down
at it, because from the side the water mirrors the sky. The beach has lighter and darker
patches now, and at the edge they stop. The floor below the shallow water is still Chapter
36's, one flat sand. Let it be what the map says, with the same patches.

You see the floor only where the water is shallow. After *d* metres of water exp(−*d* / 3)
of it is left. **Work it out:** how much is left at 17 m?

<details>
<summary>Check your answer</summary>

exp(−5.7) is about 1/290. Nobody can see that. So below 17 m the old sand will do, and those
pixels save the noise.

</details>

In `Terrain.frag.glsl`, after `GLINT_POWER`:

```glsl
// Chapter 38 section 3: how deep the sea floor still shows; below it, exp(-17 / 3) leaves 1/290 of it.
const float FLOOR_DEPTH = 17.0;   // metres
```

`waterColor` is given the floor's colour from now on. Its new first line, with a comment above it:

```glsl
// Chapter 38 section 3: `seaFloor`, the albedo of what lies below.
vec3 waterColor(float depth, vec3 V, float sunLit, vec3 seaFloor)
```

Inside, the line with `vec3 sand` goes, and `body` becomes

```glsl
    vec3 body  = mix(DEEP, seaFloor, exp(-depth / 3.0)) * light;   // the floor fades out over a few metres
```

And the water's part of `main`:

```glsl
    if (groundHeight < 0.0)
    {
        // Chapter 38 section 3: under shallow water, what the map says is there. Deeper, Chapter 36's sand,
        // which no one can see by then.
        vec3 seaFloor = groundAlbedo(0.0, 1.0);
        if (ground && -groundHeight < FLOOR_DEPTH)
        {
            float variation = groundVariation(worldPosition.xz, footprint);
            seaFloor = groundFarColor(w) * variation;
        }
        color = waterColor(-groundHeight, V, sunShadow(worldPosition, vec3(0.0, 1.0, 0.0), viewDepth), seaFloor);
    }
```

### Checkpoint 6: not one green any more

- [ ] From the viewpoint the green lies in lighter and darker patches, like thicker and
      drier grass. They stay on the ground while you turn.
- [ ] **Shore**, straight above the water's edge: the patches run on under the water, and
      the ground has the same colour on both sides.
- [ ] Hand `groundVariation` the number 0.01 in place of `footprint`, on land. Turn slowly
      at the viewpoint, and watch the far ground. Then put it back.

## 4. Seeing it

What are you standing on? The panel could tell you, if the processor could read the map,
too. And then there are two that answer the same question, and each checks the other.

<a id="ch38-weights-at"></a>

### Attempt CH38-weights-at: the same six numbers on the processor

`GroundMaterials.h`, public, with `<glm/glm.hpp>` included:

```cpp
    // Section 4: groundWeights on the CPU: the six weights at xz, as the GPU filters level 0, adding up to 1.
    std::array<float, GROUND_LAYERS> WeightsAt(glm::vec2 xz) const;
```

- For one number you have this already: `Terrain::MapHeight` (Chapter 36, section 9). It
  takes four texels and mixes them as the sampler does.
- `m_mapTexels` holds layer 0, row by row, and then layer 1. A texel has four bytes, and the
  fourth is not used.
- Beyond the edge of the map it takes the texel at the edge.
- `MAP_ORIGIN` comes with `"Horizon/HorizonTypes.h"`.
- It is the last function in `GroundMaterials.cpp`.

**Acceptance:** Checkpoint 7.

**Transfer:** you stand on the bare rock at **Meadow**, and the panel says "Grass 96 %". Who
is wrong?

<details>
<summary>Hint 1: which four texels?</summary>

The middle of the first texel is at 0.5, and not at 0. So take half a texel away, and then
`floor` gives you the first of the four, and what is left over are the two shares.

</details>

<details>
<summary>Hint 2: where in the memory?</summary>

Weight *i* is in layer *i* / 3, in channel *i* % 3. The texel (*x*, *z*) of this layer is
number (layer · size + *z*) · size + *x*, and each is four bytes long.

</details>

<details>
<summary>Hint 3: when to divide</summary>

As in the shader: first mix the four texels, for all six weights, and add up what comes out.
Then divide.

</details>

<details>
<summary>Worked solution: <code>WeightsAt</code></summary>

```cpp
#include "Horizon/HorizonTypes.h"   // MAP_ORIGIN; section 3's GROUND_*_COLOR
```

```cpp
// Section 4: groundWeights on the CPU, for the panel: Chapter 36 section 9's MapHeight, a bilinear sample with
// the texel centres where the GPU puts them, for each of the six weights, then divided by their sum.
std::array<float, GROUND_LAYERS> GroundMaterials::WeightsAt(glm::vec2 xz) const
{
    const int       last  = static_cast<int>(m_mapSize) - 1;
    const glm::vec2 texel = ((xz + MAP_ORIGIN) / m_mapMetres + 0.5f) * static_cast<float>(m_mapSize) - 0.5f;
    const glm::vec2 base  = glm::floor(texel);
    const glm::vec2 f     = texel - base;
    auto value = [&](int x, int z, uint32_t weight) {
        x = std::clamp(x, 0, last);   // CLAMP_TO_EDGE
        z = std::clamp(z, 0, last);
        const size_t layer = weight / 3;
        const size_t index = ((layer * m_mapSize + static_cast<size_t>(z)) * m_mapSize + static_cast<size_t>(x)) * 4 + weight % 3;
        return static_cast<float>(m_mapTexels[index]) / 255.0f;
    };
    const int x = static_cast<int>(base.x);
    const int z = static_cast<int>(base.y);

    std::array<float, GROUND_LAYERS> weights{};
    float sum = 0.0f;
    for (uint32_t weight = 0; weight < GROUND_LAYERS; ++weight)
    {
        weights[weight] = glm::mix(glm::mix(value(x, z, weight), value(x + 1, z, weight), f.x),
                                   glm::mix(value(x, z + 1, weight), value(x + 1, z + 1, weight), f.x), f.y);
        sum += weights[weight];
    }
    for (float& weight : weights)
    {
        weight /= sum;
    }
    return weights;
}
```

**The transfer.** Nobody. The panel says what is in the map. The rock comes from
`addSteepRock`, and that is in the shader alone. If you ever plant something by `WeightsAt`,
look at the slope yourself.

</details>

The readout writes each material's name in its false colour. So it is also the key to **Show
materials**. In `HorizonDemo.cpp`, above `GROUND_VIEWS`:

```cpp
// Chapter 38 section 4: each material's false colour, for the readout's labels (HorizonTypes.h).
constexpr std::array<glm::vec4, GROUND_LAYERS> GROUND_FALSE{ GROUND_SAND_FALSE, GROUND_GRASS_FALSE, GROUND_SOIL_FALSE,
                                                             GROUND_SCREE_FALSE, GROUND_ROCK_FALSE, GROUND_SNOW_FALSE };
```

and at the end of `DrawGroundControls`:

```cpp
    // Section 4: what the map says the ground under the camera is made of, each material in its false colour,
    // so that the readout is Show materials' key as well.
    if (mapSize > 0)
    {
        const glm::vec3&                       position = m_cameraTransform.translation;
        const std::array<float, GROUND_LAYERS> weights  = materials.WeightsAt({ position.x, position.z });
        ImGui::TextUnformatted("Made of here, by the map:");
        for (uint32_t layer = 0; layer < GROUND_LAYERS; ++layer)
        {
            const glm::vec3 shown = scene::linearToSrgb(glm::vec3(GROUND_FALSE[layer]));
            if (layer % 3 != 0) { ImGui::SameLine(); }
            ImGui::TextColored(ImVec4(shown.r, shown.g, shown.b, 1.0f), "%s %.0f %%", GROUND_NAMES[layer],
                               100.0f * weights[layer]);
        }
    }
```

`linearToSrgb` is there because ImGui's colours are encoded already.

<a id="ground-made-of-checkpoint"></a>

### Checkpoint 7: two answers to one question

- [ ] **Stream**: the panel says Grass 62 % and Soil 38 %. (If the panel is longer than your
      window, the mouse wheel moves it.)
- [ ] Hold the right mouse button and drag down until you look straight at the ground.
      **Work out** which colour the pixel in the middle of the window must have with **Show
      materials**: the false colours are (0.1, 0.6, 0.1) for grass and (0.35, 0.15, 0.05)
      for soil. Then look at it.
- [ ] **Snow**: 99 %. **Cliff**: Scree 54 %, Rock 46 %. These two are the harder test.
- [ ] **Back to the viewpoint**, still with **Show materials**. Tick **Show forest**, in the
      group above: the forest stands on green and on brown, and stops at the grey.

<details>
<summary>Check your answer</summary>

0.62 of the first and 0.38 of the second is (0.195, 0.429, 0.081). Encoded that is (122,
175, 80), and the graphics card finds the same.

If **Snow** says 78 % and **Cliff** 98 % scree, look at the half texel in `WeightsAt`: you
read the map 16 m beside your feet. (At **Stream** you would not notice. The ground is much
the same there, 16 m further on.)

</details>

You have an island that is made of something. From close by it is still a painting.

---

Next in this chapter: [Part 2 — Up close](GroundMaterialsCloseUp.md).
