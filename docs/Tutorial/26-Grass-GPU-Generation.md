# 26 — Grass II: GPU Generation

**Chapter 26's pages:** **1. Part 1 — A field generated on the GPU** · [2. Part 2 —
Optional: occlusion culling](GrassOcclusionCulling.md).

**Goal:** grass up to 50 m away from you in every direction, wherever you go, and no list of
its blades anywhere. In every frame the graphics card finds out anew which blades stand
around you, and draws only those that you can see. The far ones get by with fewer vertices,
and nobody notices where that begins. Part 2 (section 9) also leaves out what is hidden
behind a hill. You can skip it.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, in section 1 | A compute shader that makes one square of blades | A small square of grass |
| 2, end of section 1 | A blade for every place in the world | A meadow that comes along, and that you find again |
| 3, in section 2 | Everything within 50 m | A round meadow, with two faults |
| 4, in section 2 | Only what lies in the view | The meadow from outside, in many colors |
| 5, in section 2 | Ground that comes along, too | Grass that stands on something |
| 6, end of section 2 | The numbers, on the panel | Grass as tall and as dense as you like, up to a point |
| 7, end of section 3 | A question for each single blade | A clean cut |
| 8, end of section 4 | A list without gaps, and a draw that the graphics card sizes | How many there are, and what happens when there are too many |
| 9, in section 5 | Two lists in place of one | Green near you, blue far away |
| 10, end of section 5 | A blade out of seven vertices | Half the work, and a new fault |
| 11, end of section 6 | The switch between the two, hidden | The fault is gone |
| 12, end of section 7 | Fewer blades far away, but always the same | A field that gets thinner |
| [13, end of section 8](#grass-generation-field-checkpoint) | Five looks at the clock | What it all costs |

**ROADMAP:** step 21+. It is the demo of Chapter 25, in `Source/PillowFort/Demos/Grass/` and
`Shaders/Grass/`.

**Module:** `pf::demos::grass`. The patch that the CPU has made goes, and three compute
shaders take its place. Outside of the demo only one small function is new, a slider with
two ends in `DemoPanel` (section 2).

**Prerequisites:** Chapter 25, built and running. From earlier chapters:

- Chapter 21: a stream of random numbers from one hash ([section 3](21-GPU-Particles.md#3-the-passes)); places in a list,
  handed out by `atomicAdd` ([section 2](21-GPU-Particles.md#2-lists-counters-and-the-gpu-deciding-the-count)); one pass that begins and one that ends, and a
  draw that a shader sizes (sections [3](21-GPU-Particles.md#3-the-passes) and [4](21-GPU-Particles.md#4-recording-the-compute)).
- Chapter 20: workgroups ([section 3](20-Compute-Fundamentals.md#3-the-execution-model-and-the-first-shader)), `createDescriptorSets` ([section 4](20-Compute-Fundamentals.md#4-storage-images)), barriers
  between dispatches and what validation can see of them ([section 5](20-Compute-Fundamentals.md#5-barriers-between-dispatches)), and numbers that
  come back two frames late ([section 9](20-Compute-Fundamentals.md#9-reading-results-back-without-stalling)).
- [Chapter 12, section 10](12-Scene-Graph.md#10-culling-on-the-cpu): six planes out of one matrix, a box against them, and a view
  that is frozen to look at it from outside.
- Chapter 19: `memoryBarrier` ([section 4](19-Instancing-And-Indirect.md#4-one-vertex-buffer-for-every-mesh)), and several commands in one indirect call
  ([section 6](19-Instancing-And-Indirect.md#6-indirect-draws)).
- [Chapter 16, section 5](16-Lights.md#5-forward-shading-one-loop-over-the-lights): `smoothstep`.
- [Chapter 24, section 9](24-Image-Based-Lighting.md#9-both-paths-dome-lights-and-the-cost): `GpuTimestamps`, for section 8.
- For Part 2 only: [Chapter 10, section 9](10-Cameras-And-Depth.md#9-the-depth-buffer), the depth buffer; [Chapter 15, section 5](15-Materials-And-Textures.md#5-textures-on-the-gpu),
  mip levels; and [Chapter 18, section 5](18-Anti-Aliasing.md#5-resolving-under-dynamic-rendering), how depth is resolved.

Sections 1, 4 and 5 add shaders, so rerun `GenerateProjects.bat` there.

---

<a id="grass-generation-field"></a>

# Part 1 — A field generated on the GPU (sections 1–8)

## 1. A field is a function of position

Open **Grass**, and fly forward. After 19 m the meadow ends. It is 20 m wide, and has 40,000
blades. The CPU has made them once, one in every square of 10 cm.

**Work it out:** you want grass up to 50 m away from you in every direction, as dense as now.

1. How many blades is that, and how much memory, with 32 bytes for each?
2. How many vertices does the graphics card have to work out in every frame, at 15 for each blade?
3. You walk 100 m. What is the list worth then?

<details>
<summary>Check your answers</summary>

1. A circle with a radius of 50 m has 7,854 m², and each of them has 100 blades. That makes
   785,000. They take 25 MB, and that is no problem.
2. Nearly 12 million, twenty times as many as now. And most of these blades are behind you.
3. Nothing. You would need another one there, and another one behind the next hill. A list
   with every blade that you might ever come to has no end.

</details>

So there will be no such list. In every frame a compute shader looks at the ground around
you, and makes the blades that grow there. They are drawn, and then nobody remembers them.
*Ghost of Tsushima* does it in this way.

> **Jump:** until now a blade was *data*. It was made once, and read in every frame. From
> here on it is the answer of a *function*. You name a place on the ground, and the function
> says which blade grows there. It is asked again in every frame, so it must give the same
> answer every time. Keep this in mind through the whole chapter: when grass flickers, or is
> suddenly another one, then something has got into the function that is not the place.

### One square, made by a shader

`CreateBlades` goes through 200 × 200 cells and puts one blade into each. A compute shader
needs no loop for that. Every cell gets an invocation of its own.

Begin with one square of 40 × 40 cells. That is 4 m × 4 m.
`Shaders/Grass/GrassGenerate.comp.glsl` begins like this:

```glsl
// Shaders/Grass/GrassGenerate.comp.glsl - for now: one square of grass, made anew in every frame.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "Random.glsl"
#include "GrassTypes.h"

layout(local_size_x = 64) in;

layout(set = 1, binding = 0, std430) writeonly buffer BladeBlock { GrassBlade blades[]; };

const uint  PER_SIDE = 40u;    // blades along each side of the square
const float SPACING  = 0.1;    // metres: the side of the cell that each blade has for itself
```

It writes the buffer from which the vertex shader reads, at the same binding.

<a id="ch26-one-square"></a>

### Attempt CH26-one-square: a loop without a loop

Write `main`. One invocation makes one blade. One corner of the square lies at the origin,
and the square reaches from there to +X and +Z.

- `gl_GlobalInvocationID.x` is the number of the invocation, and so of the cell. The code
  calls it the **candidate**, because later not every cell will get a blade. Which column is
  it, and which row?
- Where in its cell the blade stands, which shape it has and which way it faces: take random
  numbers, in the ranges that `CreateBlades` has. A stream of them is Chapter 21's: a
  `state` that begins with a hash of the invocation's number, and `randomFloat(state)` for
  each new one.
- `y` stays 0. The vertex shader asks the ground by itself.
- 1,600 invocations fill 25 workgroups exactly. Later it will not always come out even. So
  let an invocation return that has no cell.

**Acceptance:** Checkpoint 1.

**Transfer:** the loop on the CPU ran once, when the demo was opened. This shader runs in
every frame, and gets its random numbers anew each time. Why do the blades stand still all
the same?

<details>
<summary>Hint 1: a column and a row out of one number</summary>

`%` and `/`, as for the cells of the ground (Chapter 25, section 3).

</details>

<details>
<summary>Hint 2: where the blade stands</summary>

Its cell, plus a random number from 0 to 1 in each direction, times the side of a cell.

</details>

<details>
<summary>Hint 3: four ranges at once</summary>

`mix(low, high, r)` takes a `vec4` for each of the three. Then `low` holds the smallest
height, width, tilt and bend, `high` the largest ones, and `r` has four random numbers.

</details>

<details>
<summary>Worked solution: <code>main</code>, for one square</summary>

```glsl
void main()
{
    uint candidate = gl_GlobalInvocationID.x;
    if (candidate >= PER_SIDE * PER_SIDE) { return; }   // the last workgroup may not be full

    uint state = pcgHash(candidate);
    vec2 cell  = vec2(candidate % PER_SIDE, candidate / PER_SIDE);
    vec2 xz    = (cell + vec2(randomFloat(state), randomFloat(state))) * SPACING;

    // Height, width, tilt, and bend, in Chapter 25's ranges.
    vec4 shape = mix(vec4(0.35, 0.035, 0.10, 0.10), vec4(0.70, 0.055, 0.45, 0.50),
                     vec4(randomFloat(state), randomFloat(state), randomFloat(state), randomFloat(state)));

    GrassBlade blade;
    blade.rootAndFacing = vec4(xz.x, 0.0, xz.y, randomFloat(state) * 6.2831853);
    blade.shape         = shape;
    blades[candidate]   = blade;
}
```

**The transfer.** A hash does not throw dice. It makes the same number out of the same
number, every time. Each stream begins with the number of its invocation, and that is the
same in every frame. Chapter 21's particles put the frame's number in as well, because no two of them
should fly alike. Do that here, and you get another meadow in every frame.

</details>

### The dispatch

**Work it out:** this buffer exists only once, and two frames are on their way at the same
time. The dispatch needs a barrier before it and one after it. For each: who used the blades
before, who uses them next, and what has to be made visible?

<details>
<summary>Check your answer</summary>

| Barrier | What came before | What comes after |
| --- | --- | --- |
| before the dispatch, the return trip | the *last* frame: its `VERTEX_SHADER` has read the blades, and its `COMPUTE_SHADER` has written them. Only a write leaves something that must be made visible: `SHADER_STORAGE_WRITE` | `COMPUTE_SHADER`, which writes them again |
| after the dispatch | `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE` | `VERTEX_SHADER`, `SHADER_STORAGE_READ` |

</details>

**Write the C++ side:**

- a pipeline, `m_generatePipeline`. It takes the layout of the draws. Their set 1 is the one
  with the blades, and it does no harm that a compute shader has no use for the rest of it.
- Binding 0 is there for the compute stage as well.
- `RecordGeneration(commandBuffer, frameIndex)`: the two barriers, and between them set 1,
  the pipeline and the dispatch. `Record` calls it after `WriteFrameBuffers`, because a
  dispatch has to stand outside of the scene pass.
- The draw gets 40 × 40 instances.

<details>
<summary>The pieces</summary>

```cpp
// GrassDemo.h, private: a function, below WriteFrameBuffers, and a member, below m_grassPipeline.
void RecordGeneration(VkCommandBuffer commandBuffer, uint32_t frameIndex);
VkPipeline       m_generatePipeline   = VK_NULL_HANDLE;
```

In `CreateDescriptors`, the last line of binding 0:

```cpp
          .stageFlags      = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT },
```

In `CreatePipelines`, below the two others, and in place of the line with the `if`:

```cpp
    m_generatePipeline = createComputePipeline(m_context.vulkan.device, m_context.pipelineCache,
                                               "Grass/GrassGenerate.comp.spv", m_pipelineLayout);
    if (m_terrainPipeline == VK_NULL_HANDLE || m_grassPipeline == VK_NULL_HANDLE || m_generatePipeline == VK_NULL_HANDLE)
```

Above `Record`:

```cpp
void GrassDemo::RecordGeneration(VkCommandBuffer commandBuffer, uint32_t frameIndex)
{
    // The return trip: last frame's draw has read the blades, and its dispatch has written them.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipelineLayout,
                            1, 1, &m_grassSets[frameIndex], 0, nullptr);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_generatePipeline);
    vkCmdDispatch(commandBuffer, groupCount(40 * 40, 64), 1, 1);

    // Forward: this frame's vertex shader reads them.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
}
```

In `Record`, below the line with `WriteFrameBuffers`:

```cpp
    // Compute first, outside any rendering scope (Chapter 20 section 1).
    RecordGeneration(commandBuffer, frameIndex);
```

and in place of the call that draws the blades:

```cpp
    vkCmdDraw(commandBuffer, 15, 40 * 40, 0, 0);   // for now: one square
```

In `Teardown`, one line beside the other pipelines, and one beside their handles:

```cpp
    vkDestroyPipeline(device, m_generatePipeline, nullptr);
    m_generatePipeline = VK_NULL_HANDLE;
```

</details>

### Checkpoint 1: one square

Run `GenerateProjects.bat`, build, and open **Grass**. The meadow is gone. One square of it
stands in front of you, from the middle of the picture to the right, with a stone to the
left of it and one behind it.

It stands still, although every blade in it is made anew in every frame. The panel goes on
saying 40,000, because the CPU's list is still in the buffer. The shader has written over
the first 1,600.

If there is no grass at all, look whether `Record` calls the function. If the square is one
single blade, all invocations have taken the same cell.

### Many squares

Now more of them. The whole ground is cut into **tiles** of 4 m × 4 m, and each has two
numbers: its column, counted from the origin to +X, and its row, counted to +Z. The CPU says
which tiles it wants in this frame, and the shader fills them.

A tile is no more than its two numbers. In `GrassTypes.h`, below `GrassParameters`:

```c
/* Chapter 26: one visible tile, written by the CPU each frame. std430, set 1 binding 2. */
struct GrassTile
{
    int  x;               /* the tile covers [x, x + 1) * tileSize in world x */
    int  z;               /* and [z, z + 1) * tileSize in world z */
    uint padding0;
    uint padding1;
};
```

and further down, above the check for `GrassPush`:

```c
    static_assert(sizeof(GrassTile) == 16, "GrassTile layout drifted.");
```

(The two padding words make it 16 bytes. Structs that C++ and GLSL share are kept at
multiples of 16, so that no rule about gaps can come in between.)

**Work it out:** in which column do you stand at x = 9 m, and in which one at x = −0.5 m?
What does `static_cast<int>(x / 4.0f)` say each time, and what `std::floor(x / 4.0f)`?

<details>
<summary>Check your answer</summary>

In column 2, and in column −1. For the second one the cast says 0, because it throws away
what stands behind the point, and −0.125 becomes 0. Then column 0 would reach from −4 to 4,
and be twice as wide as all others. `std::floor` always goes down, and says −1.

</details>

For a start the CPU asks for 25 tiles: the one on which you stand, and two more to each
side. That is as much grass as Chapter 25's patch had, but it comes along with you.

**Write the CPU's side.** What the CPU has made in Chapter 25 goes now. `CreateBlades`
becomes `CreateBuffers`:

- The large buffer gets room for 800,000 blades and no upload. Shaders write it.
- For each frame in flight there is a buffer for the parameters, as before, and one for up
  to 4,096 tiles, `m_tileBuffers`. The CPU writes both.
- The tiles go to binding 2 of set 1, for the compute stage. (They need no barrier. The CPU
  has written them before it hands over the frame: Chapter 10, section 7.) The parameters
  will be read by the compute stage, too, so change their stages in the same go. If you put
  the buffers into an array in the order of their bindings, a loop can write all
  descriptors.
- `CollectTiles(frameIndex, position, tileCount)` writes the 25 tiles into this frame's
  buffer, flushes it, and says how many there are. It checks slot and buffer first, as
  `WriteFrameBuffers` does.
- In the dispatch `y` counts the tiles now. The draw has as many instances as there are
  cells in all tiles together.
- The panel shows the number of tiles and the number of candidates, in place of the line
  with 40,000.

<details>
<summary>The tiles, on the CPU's side</summary>

```cpp
// GrassDemo.h. In GrassSettings, at its end:
    // Chapter 26
    int       bladesPerSide     = 40;       // per tile side: 40 in 4 m is a blade every 10 cm

// Below GrassSettings:
// The numbers at the top of the panel. For now they are the CPU's own.
struct GrassStatistics
{
    uint32_t tiles        = 0;
    uint32_t candidates   = 0;
};

// Private functions: the first in place of CreateBlades, the last in place of the one from before.
    InitializationResult CreateBuffers();       // in place of Chapter 25's CreateBlades
    InitializationResult CollectTiles(uint32_t frameIndex, glm::vec3 cullPosition, uint32_t& tileCount);
    void RecordGeneration(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t tileCount);

// In place of BLADE_SPACING, PATCH_SIDE and their comment:
    // A blade every few centimetres, in square tiles; every candidate one invocation.
    static constexpr float    TILE_SIZE      = 4.0f;      // metres
    static constexpr uint32_t MAX_TILES      = 4096;      // a 256 m square; far more than maxDistance reaches
    static constexpr uint32_t BLADE_CAPACITY = 800000;    // for now: one list, and it has room for so many

// Members: the first in place of m_bladeCount.
    std::array<vulkan_graphics::AllocatedBuffer, vulkan_graphics::FRAMES_IN_FLIGHT> m_tileBuffers;
    GrassStatistics                  m_statistics;
```

In place of `CreateBlades`, and `Setup` calls it by its new name:

```cpp
InitializationResult GrassDemo::CreateBuffers()
{
    VulkanContext& vulkan = m_context.vulkan;

    // Written by compute and read by the draws: the GPU's alone, so device-local.
    m_blades   = createBuffer(vulkan, sizeof(GrassBlade) * BLADE_CAPACITY,
                              VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false);
    if (m_blades.buffer == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the grass buffers failed.");
    }

    // Written by the CPU every frame, or read by it: one of each per frame in flight.
    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        m_parameterBuffers[i] = createBuffer(vulkan, sizeof(GrassParameters), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
        m_tileBuffers[i]      = createBuffer(vulkan, sizeof(GrassTile) * MAX_TILES, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true);
        if (m_parameterBuffers[i].buffer == VK_NULL_HANDLE || m_tileBuffers[i].buffer == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating a per-frame grass buffer failed.");
        }
    }
    return InitializationResult::success();
}
```

```cpp
InitializationResult GrassDemo::CreateDescriptors()
{
    const VkShaderStageFlags drawAndCompute = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT;
    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 1,   // blades
          .stageFlags = drawAndCompute },
        { .binding = 1, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .descriptorCount = 1,   // parameters
          .stageFlags = drawAndCompute | VK_SHADER_STAGE_FRAGMENT_BIT },
        { .binding = 2, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 1,   // tiles
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
    };
    // One set per frame in flight: the layout, a pool counted from it, and both sets (Chapter 20 section 4).
    if (!createDescriptorSets(m_context.vulkan, bindings, m_grassSetLayout, m_descriptorPool, m_grassSets))
    {
        return InitializationResult::failure("Creating the grass's descriptor sets failed.");
    }

    // Bindings 1 and 2 are per frame in flight; the others are shared by both sets.
    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        const VkDescriptorBufferInfo infos[] = {
            { .buffer = m_blades.buffer,              .offset = 0, .range = VK_WHOLE_SIZE },
            { .buffer = m_parameterBuffers[i].buffer, .offset = 0, .range = sizeof(GrassParameters) },
            { .buffer = m_tileBuffers[i].buffer,      .offset = 0, .range = VK_WHOLE_SIZE },
        };
        std::array<VkWriteDescriptorSet, 3> writes{};
        for (uint32_t binding = 0; binding < 3; ++binding)
        {
            writes[binding] = VkWriteDescriptorSet{
                .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstSet          = m_grassSets[i],
                .dstBinding      = binding,
                .descriptorCount = 1,
                .descriptorType  = bindings[binding].descriptorType,
                .pBufferInfo     = &infos[binding],
            };
        }
        vkUpdateDescriptorSets(m_context.vulkan.device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
    }
    return InitializationResult::success();
}
```

Above `WriteFrameBuffers`:

```cpp
// The tiles that the shader fills in this frame. Publishes tileCount only after a successful flush.
InitializationResult GrassDemo::CollectTiles(uint32_t frameIndex, glm::vec3 cullPosition, uint32_t& tileCount)
{
    tileCount = 0;
    if (frameIndex >= m_tileBuffers.size())
    {
        return InitializationResult::failure("Grass tile frame slot is out of range.");
    }
    AllocatedBuffer& buffer = m_tileBuffers[frameIndex];
    if (buffer.buffer == VK_NULL_HANDLE || buffer.allocation == VK_NULL_HANDLE
        || buffer.mapped == nullptr || buffer.size < VkDeviceSize(MAX_TILES) * sizeof(GrassTile))
    {
        return InitializationResult::failure("Grass tile buffer is not mapped or is too small.");
    }

    // For now: the tile under the camera, and two more to each side.
    const int firstX = static_cast<int>(std::floor(cullPosition.x / TILE_SIZE)) - 2;
    const int firstZ = static_cast<int>(std::floor(cullPosition.z / TILE_SIZE)) - 2;

    GrassTile* tiles = static_cast<GrassTile*>(buffer.mapped);
    uint32_t   count = 0;
    for (int z = firstZ; z < firstZ + 5; ++z)
    {
        for (int x = firstX; x < firstX + 5; ++x)
        {
            tiles[count++] = GrassTile{ .x = x, .z = z };
        }
    }

    if (vmaFlushAllocation(m_context.vulkan.allocator, buffer.allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        return InitializationResult::failure("Flushing grass tiles failed.");
    }
    tileCount = count;
    return InitializationResult::success();
}
```

In `RecordGeneration`, which has a third parameter now, `uint32_t tileCount`, in place of
the pipeline and the dispatch:

```cpp
    // Generate: one invocation per candidate, one row of workgroups per tile.
    const uint32_t candidates = static_cast<uint32_t>(m_settings.bladesPerSide * m_settings.bladesPerSide);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_generatePipeline);
    vkCmdDispatch(commandBuffer, groupCount(candidates, 64), tileCount, 1);
```

In `Record`, before the line with `m_skyLightsScene`:

```cpp
    uint32_t tileCount = 0;
    if (auto result = CollectTiles(frameIndex, m_cameraTransform.translation, tileCount); !result) { return result; }
    const uint32_t perTile = static_cast<uint32_t>(m_settings.bladesPerSide * m_settings.bladesPerSide);
    m_statistics = { .tiles = tileCount, .candidates = tileCount * perTile };   // for now: what the CPU asks for
```

further down the call:

```cpp
    RecordGeneration(commandBuffer, frameIndex, tileCount);
```

and the draw:

```cpp
    vkCmdDraw(commandBuffer, 15, tileCount * perTile, 0, 0);   // for now: every candidate
```

The panel begins like this, and `Update` calls it with other numbers:

```cpp
static void drawGrassPanel(GrassSettings& settings, const GrassStatistics& statistics)
{
    if (debug_panels::beginDemoPanel("Grass", debug_panels::DemoPanelSlot::BelowCamera))
    {
        ImGui::SeparatorText("Budget");
        ImGui::Text("Tiles %u, candidates %u", statistics.tiles, statistics.candidates);
```

```cpp
    drawGrassPanel(m_settings, m_statistics);
```

In `Teardown`, in place of the loop over the parameters:

```cpp
    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        destroyBuffer(m_context.vulkan, m_tileBuffers[i]);
        destroyBuffer(m_context.vulkan, m_parameterBuffers[i]);
    }
```

The line with `m_bladeCount` below it goes.

`GrassDemo.cpp` no longer needs `<random>`.

</details>

**The shader** gets the list:

```glsl
layout(set = 1, binding = 2, std430) readonly  buffer TileBlock  { GrassTile tiles[]; };
```

one constant more:

```glsl
const float TILE_SIZE = 4.0;   // metres
```

and this, in place of everything above the comment about height and width:

```glsl
    // x: which candidate in the tile; y: which tile.
    uint candidate = gl_GlobalInvocationID.x;
    if (candidate >= PER_SIDE * PER_SIDE) { return; }   // the last workgroup of a row may not be full
    GrassTile tile = tiles[gl_WorkGroupID.y];
    uint      slot = gl_WorkGroupID.y * PER_SIDE * PER_SIDE + candidate;   // for now: every candidate has its place

    uint state = pcgHash(slot);
    vec2 cell  = vec2(candidate % PER_SIDE, candidate / PER_SIDE);
    vec2 xz    = vec2(tile.x, tile.z) * TILE_SIZE + (cell + vec2(randomFloat(state), randomFloat(state))) * SPACING;
```

A row of workgroups is one tile, so `gl_WorkGroupID.y` says which one. All blades stand one
behind the other in the large buffer, tile after tile. So the last line of `main` changes,
too:

```glsl
    blades[slot]        = blade;
```

Build, and fly forward, slowly. The grass reaches from 9 m in front of you
to behind your back. **What happens after the first metre, and then after every four? And
why?**

<details>
<summary>What you see</summary>

All 40,000 blades are exchanged at once. Another meadow stands there.

You have stepped onto the next tile. So the list of tiles is another one, and what was the
first tile in it is the sixth now. The random numbers begin with the place in the *buffer*.
So each piece of ground gets the blades that another one had a moment ago.

</details>

<a id="ch26-generate-a-stable-field"></a>

### Attempt CH26-generate-a-stable-field: the same blade in the same place

Change the three lines from `uint state` to `vec2 xz`, so that a blade depends on its place
in the world and on nothing else.

- The cells of the whole world can be numbered, as the tiles are: a column and a row, from
  the origin. Which cell of the world is column 3, row 0 of tile (−1, 2)?
- `state` has to begin with *both* numbers of the cell.
- From the cell you get to the place by itself. The tile is not needed for that any more.

**Acceptance:** Checkpoint 2.

**Transfer:** let the outer loop in `CollectTiles` run backwards, from the last row to the
first. What changes in the picture?

<details>
<summary>Hint 1: what may not get in</summary>

Nothing whose name begins with `gl_`, and not `slot`. They only say who does the work, and
in which order.

</details>

<details>
<summary>Hint 2: the cell of the world</summary>

Tile times 40, plus column and row in the tile. That is (−37, 80) in the example. The type
is `ivec2`, because there are cells to the left of the origin.

</details>

<details>
<summary>Hint 3: one hash for two numbers</summary>

`pcgHash(cell.x + cell.y)` would give the same blade to (1, 2) and (2, 1), and to all others
on that diagonal. Chapter 21 hashed one number first, mixed the other one in with `^`, and
hashed again. And `uint(-37)` is allowed. It is some large number, always the same one.

</details>

<details>
<summary>Worked solution: a name from the world</summary>

```glsl
    // The cell's WORLD coordinates name the blade, so the same blade grows in the
    // same place whichever tile list, frame, or invocation produced it.
    ivec2 cell  = ivec2(tile.x, tile.z) * int(PER_SIDE) + ivec2(candidate % PER_SIDE, candidate / PER_SIDE);
    uint  state = pcgHash(uint(cell.x) ^ pcgHash(uint(cell.y)));
    vec2  xz    = (vec2(cell) + vec2(randomFloat(state), randomFloat(state))) * SPACING;
```

**The transfer.** Nothing at all. The same 25 tiles are filled with the same blades. Only
the order in which they stand in the buffer is another one.

</details>

### Checkpoint 2: you find it again

Build, and move forward again. Nothing around you changes. At the far end of the grass, 8 to
12 m away, a new row of tiles appears each time.

- Go close to the stone on the left, and choose a blade in front of it that you would know
  again. Fly 30 m away, and come back. It is there.
- Close the program, and open it again. It is still there.

Nobody has stored it. While you were away there was no such blade.

If the meadow still changes under you, `slot` or a number that begins with `gl_` is still in
the seed. If the grass stands in stripes, look at the hash.

---

## 2. Tiles around the camera

The grass ends 8 to 12 m away from you. It should end at 50.

**Work it out:**

1. A tile is wanted as soon as a single point of it is within 50 m of you. Which point of a
   square is nearest to you, if you stand beside it? And if it lies aslant in front of you?
   And if you stand in it?
2. About how many tiles is that, and how many blades?

<details>
<summary>Check your answers</summary>

1. Take the place where you stand, and push each of its two coordinates into the square: to
   the left edge if it is smaller, to the right edge if it is larger, and not at all if it
   is in between. That is `glm::clamp`, and it is right in all three cases. In the last one
   the distance is 0.
2. The circle has room for 7,854 / 16 = 491. And all around there are tiles of which only a
   corner is inside. In this place there are 544, with 870,400 cells.

</details>

**Write it.** The distance becomes a setting with a slider, "Grass ends (m)", in a new group
of the panel. In `CollectTiles` two loops go over all tiles that can be near enough, and
leave out those that are not. The distance is measured on the ground. How high you fly does
not count.

One more line, for now: the shader puts blade *n* of tile *t* at the place *t* · 1,600 +
*n*, and does not ask whether the buffer goes that far. So the CPU must not ask for more
tiles than there is room for.

<details>
<summary>All tiles within reach</summary>

In `GrassSettings`, at its end:

```cpp
    float     maxDistance       = 50.0f;    // metres
```

In `CollectTiles`, from the comment "For now" to the end of the loops:

```cpp
    const float reach  = m_settings.maxDistance;
    const int   firstX = static_cast<int>(std::floor((cullPosition.x - reach) / TILE_SIZE));
    const int   lastX  = static_cast<int>(std::floor((cullPosition.x + reach) / TILE_SIZE));
    const int   firstZ = static_cast<int>(std::floor((cullPosition.z - reach) / TILE_SIZE));
    const int   lastZ  = static_cast<int>(std::floor((cullPosition.z + reach) / TILE_SIZE));
    // For now: no more tiles than there is room for their candidates.
    const uint32_t room = BLADE_CAPACITY / static_cast<uint32_t>(m_settings.bladesPerSide * m_settings.bladesPerSide);

    GrassTile* tiles = static_cast<GrassTile*>(buffer.mapped);
    uint32_t   count = 0;
    for (int z = firstZ; z <= lastZ && count < room; ++z)
    {
        for (int x = firstX; x <= lastX && count < room; ++x)
        {
            const glm::vec2 squareMin{ static_cast<float>(x) * TILE_SIZE, static_cast<float>(z) * TILE_SIZE };
            const glm::vec2 squareMax = squareMin + TILE_SIZE;
            // The square's nearest point to the camera, on the ground plane: no root
            // in this tile is nearer than that.
            const glm::vec2 camera{ cullPosition.x, cullPosition.z };
            const glm::vec2 nearest = glm::clamp(camera, squareMin, squareMax);
            if (glm::distance(nearest, camera) > reach)
            {
                continue;
            }
            tiles[count++] = GrassTile{ .x = x, .z = z };
        }
    }
```

In the panel, below the group "Debug":

```cpp
        if (ImGui::CollapsingHeader("Generation"))
        {
            debug_panels::sliderFloat("Grass ends (m)", &settings.maxDistance, 5.0f, 120.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        }
```

</details>

### Checkpoint 3: too much, and not enough

Build. There is grass up to the horizon, or nearly so. The panel says 500 tiles and 800,000
candidates.

- 500 is a suspiciously round number. **Where does it come from, and what does it do to the
  meadow?** Rise to about 100 m and look straight down.
- You see a second fault from up there. **What is it?**
- Look at the time in the window "Frame".

<details>
<summary>What you see</summary>

The large buffer has room for 800,000 blades, and that is 500 tiles. 544 are wanted. The
loops go from −Z to +Z, so the last 44 are those farthest behind your starting place. From
above, the meadow is a circle with a piece cut off.

And it is larger than the ground. The brown square is 80 m wide. Outside of it the blades
stand on nothing.

The graphics card works out 12 million vertices for this, in every frame. How much longer
that takes than before depends on yours.

</details>

### Only what you can see

A larger buffer would help against the first fault. But there is a better way.

**Work it out:** your picture is 60° high, and 16 to 9. How many degrees is it wide? How
many of the 544 tiles do you see, about?

<details>
<summary>Check your answer</summary>

91.5°, which is a quarter of the full circle. (Half of the width is the arctangent of tan
30° · 16/9.) So it is about 136 tiles, and some more that are cut by the edge of the
picture.

</details>

Chapter 12 has the test for this: `intersects(frustum, box)` says whether any part of a box
can be in the picture.

<a id="ch26-tile-box"></a>

### Attempt CH26-tile-box: a box that no blade leaves

The CPU must not leave out a tile as long as you could see a single one of its blades. So
its box has to hold everything that can grow there.

- The blades stand on the ground of the tile, up to its very edge. How low and how high can
  the ground be? Chapter 25, section 3 has a number for that, and it is on the panel.
- How far does a blade reach from its root, at most? That is a function of its own,
  `BladeReach()`, because the ground will need the number as well. The settings get the two
  ends of the shader's ranges, `shapeMin` and `shapeMax`.
- `CollectTiles` gets the frustum of the camera from `Record`:
  `scene::frustumFromViewProjection(projection * view)`. A tile stays only if it passes both
  tests.

```cpp
// GrassDemo.h. An include, after Demo.h:
#include "PillowFort/Scene/Bounds.h"

// In GrassSettings, at its end:
    glm::vec4 shapeMin { 0.35f, 0.035f, 0.10f, 0.10f };   // height (m), width (m), tilt, bend:
    glm::vec4 shapeMax { 0.70f, 0.055f, 0.45f, 0.50f };   // Chapter 25's ranges
    bool      freezeCulling     = false;    // keep culling from where the camera was

// Private functions: a new one, and CollectTiles with one parameter more.
    float BladeReach() const;   // shared by tile bounds and ground coverage
    InitializationResult CollectTiles(uint32_t frameIndex, const scene::Frustum& cullFrustum,
                                      glm::vec3 cullPosition, uint32_t& tileCount);
```

(The checkbox behind `freezeCulling` comes right after this.)

**Acceptance:** Checkpoint 4.

**Transfer:** you forget the reach of the blades. The box is as wide as the tile and as high
as the ground can be. What do you see, and at which place in the picture do you have to look
for it?

<details>
<summary>Hint 1: how far a blade reaches</summary>

Take the short form of the curve from Chapter 25, section 6. `chord` and `arch` stand at a
right angle, so the distance from the root is height · √(t² + (1.5 · bend · t · (1 − t))²).
It is largest at the tip, and there it is the height. The edges lie half a width beside the
curve. Height plus width is safely enough.

</details>

<details>
<summary>Hint 2: in every direction</summary>

A blade may lean to any side. So the box is larger than the square on all four sides, and
higher than the highest ground. Let it go below the lowest ground by as much. No blade needs
that yet, but it costs nothing, and in Chapter 27 the wind bends them much farther.

</details>

<details>
<summary>Hint 3: the <code>y</code> of a place on the ground</summary>

`squareMin` and `squareMax` are places on the ground. Their `y` is the `z` of the world.

</details>

<details>
<summary>Worked solution: the box, and the second test</summary>

In `GrassDemo.cpp`, above `CollectTiles`:

```cpp
float GrassDemo::BladeReach() const
{
    return m_settings.shapeMax.x + m_settings.shapeMax.y;
}
```

`CollectTiles` gets its new parameter here, too:

```cpp
InitializationResult GrassDemo::CollectTiles(uint32_t frameIndex, const scene::Frustum& cullFrustum,
                                             glm::vec3 cullPosition, uint32_t& tileCount)
```

In it, above `reach`:

```cpp
    // Every blade of a tile fits in this box: its roots are inside the square, and
    // nothing of a blade is further from its root than its height plus its width -
    // the radius the generation pass culls each blade's sphere with (section 3). So:
    // the square grown by that much, from the lowest the ground can be to the highest.
    const float bladeReach = BladeReach();
    const float low        = -m_settings.terrainAmplitude - bladeReach;
    const float high       =  m_settings.terrainAmplitude + bladeReach;
```

in the loops, below `squareMax`:

```cpp
            const scene::Aabb box{
                .min = { squareMin.x - bladeReach, low,  squareMin.y - bladeReach },
                .max = { squareMax.x + bladeReach, high, squareMax.y + bladeReach },
            };
```

and the test:

```cpp
            if (glm::distance(nearest, camera) > reach || !scene::intersects(cullFrustum, box))
            {
                continue;
            }
```

**The transfer.** Very little. Now and then a single blade is missing at the left or right
edge of the picture. Its tile lies just outside, so it is left out, but the blade leans in.
At the lower edge you lose hardly any, because the box still goes up to 1.2 m, and most tips
are lower than that. You could look for this mistake for a long time. So think such a box
through, and do not rely on seeing what is wrong with it.

</details>

### A camera that stays behind

When culling works, there is nothing to see. The panel says 162, and the picture is the same
as before. So do what you did in Chapter 12: let the view stay where it is, and go away from
it.

From now on there are two cameras. The **culling camera** decides which grass there is.
Yours only looks at it. The two are the same until you tick a box. In `GrassDemo.h`, below
`m_controls`:

```cpp
    glm::mat4                       m_frozenViewProjection{ 1.0f };   // section 2: the culling camera,
    glm::vec3                       m_frozenPosition{ 0.0f };         // while freezeCulling is on
```

In `Record`, in place of `uint32_t tileCount` and the line below it:

```cpp
    // The culling camera is the real one, unless the panel froze it where it was.
    if (!m_settings.freezeCulling)
    {
        m_frozenViewProjection = projection * view;
        m_frozenPosition       = m_cameraTransform.translation;
    }
    const scene::Frustum cullFrustum = scene::frustumFromViewProjection(m_frozenViewProjection);

    uint32_t tileCount = 0;
    if (auto result = CollectTiles(frameIndex, cullFrustum, m_frozenPosition, tileCount); !result) { return result; }
```

and in the group "Generation", as its last line:

```cpp
            ImGui::Checkbox("Freeze culling", &settings.freezeCulling);
```

It would also be good to see each tile by itself. The list "View" gets two more entries, and
this one is for `Tiles`. (`LOD` waits for section 5.) In `GrassTypes.h`, below
`GRASS_VIEW_NORMALS`:

```c
#define GRASS_VIEW_LOD      3u   /* Chapter 26: a color for each of two lists (section 5) */
#define GRASS_VIEW_TILES    4u   /* Chapter 26: a color per tile */
```

```cpp
            ImGui::Combo("View", &settings.debugView, "Shaded\0Strip\0Normals\0LOD\0Tiles\0");
```

A tile's color is a hash of its two numbers, so neighbors look different. The vertex shader
works it out. In `Grass.vert.glsl`, which includes `Random.glsl` for it, a new output and,
at the end of `main`:

```glsl
layout(location = 4) out vec3  debugColor;    // what the LOD and tile views show
```

```glsl
    // For the Tiles view: a color out of the tile's two numbers.
    ivec2 tile = ivec2(floor(blade.rootAndFacing.xz / 4.0));   // for now: 4 m
    uint  hash = pcgHash(uint(tile.x) ^ pcgHash(uint(tile.y)));
    debugColor = vec3(hash & 255u, (hash >> 8) & 255u, (hash >> 16) & 255u) / 255.0;
```

In `Grass.frag.glsl` the same as an input, and in `main`, below the line that makes `albedo`:

```glsl
layout(location = 4) in  vec3  debugColor;
```

```glsl
    if (grass.debugView == GRASS_VIEW_LOD || grass.debugView == GRASS_VIEW_TILES)
    {
        albedo = debugColor * (0.35 + 0.65 * bladeT);   // still lit, so the shapes stay readable
    }
```

### Checkpoint 4: from outside

Build, and do not move yet. In a window of 1280 × 720 the panel says 162 tiles and 259,200
candidates. If you see grass missing anywhere, the box is too small.

Tick **Freeze culling**, and set **View** to `Tiles`. Then click once into the picture, so
that the keys move the camera again (Chapter 10, section 10). You need that click each time
after you have used the panel. Now fly backwards and up, and look down at the place where
you were.

There lies a wedge of colored squares, with its tip where you stood, and around it is bare
ground. Untick the box, and wherever you look there is grass again.

**Its two long sides are stairs. Why?** And how many vertices are left, of the 13 million
that 544 tiles would have?

<details>
<summary>Check your answers</summary>

A tile is there as a whole or not at all, and the edge of the picture goes right through
some of them. Section 3 will ask each blade.

3.9 million.

</details>

### The ground follows

Now the second fault. Fly 60 m in any direction. The meadow comes along, and the ground does not.

The ground is a grid of cells of half a metre, made out of vertex numbers. It can lie
anywhere. So put its middle under the culling camera.

**Work it out:** what goes wrong if the grid moves by a centimetre whenever you do? Think of
where the height of the hills is looked up, and of what is drawn in between.

<details>
<summary>Check your answer</summary>

The height is looked up only at the corners of the grid. Between them the ground is flat. If
the corners move, they stand on other places of the hills in every frame, and the flat
pieces between them lie a little higher or lower each time. The whole ground swims.

So it moves in steps of one whole cell. Then every corner always stands on a multiple of
half a metre, whichever cell it belongs to. You are never quite in the middle, and nobody
sees that.

</details>

How large must it be? As far as the last blade can reach, and one cell more, because of the
steps. In `Record`, in place of everything that draws the ground:

```cpp
    // The ground follows the culling camera, snapped to whole cells so it does not swim. Half the
    // count is held in float, before the cast, so a typed number sizes the draw only up to the bound.
    constexpr float MAX_HALF_CELLS = 512.0f;   // 1024 cells a side: at most 6.3e6 vertices
    const float halfCells = std::ceil((m_settings.maxDistance + BladeReach() + TERRAIN_CELL) / TERRAIN_CELL);
    const uint32_t terrainCells = std::max(TERRAIN_MIN_CELLS,
        2u * static_cast<uint32_t>(halfCells > 0.0f ? std::min(halfCells, MAX_HALF_CELLS) : 0.0f));
    const float groundSide = TERRAIN_CELL * static_cast<float>(terrainCells);
    const float cornerX    = std::floor(m_frozenPosition.x / TERRAIN_CELL) * TERRAIN_CELL - 0.5f * groundSide;
    const float cornerZ    = std::floor(m_frozenPosition.z / TERRAIN_CELL) * TERRAIN_CELL - 0.5f * groundSide;
    GrassPush push{ .terrainGrid = { cornerX, cornerZ, TERRAIN_CELL, static_cast<float>(terrainCells) } };
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), &push);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_terrainPipeline);
    vkCmdDraw(commandBuffer, 6 * terrainCells * terrainCells, 1, 0, 0);
```

and in the header, in place of `TERRAIN_CELL`, `TERRAIN_CELLS` and their comment:

```cpp
    // The ground follows the camera at fixed cell size; its extent grows with grass reach.
    static constexpr float    TERRAIN_CELL  = 0.5f;
    static constexpr uint32_t TERRAIN_MIN_CELLS = 260;    // at least a 130 m square
```

`GrassDemo.cpp` includes `<algorithm>` for `std::max` and `std::min`.

<details>
<summary>What the smallest and the largest number are for</summary>

With 50 m of grass 206 cells would do. It is never fewer than 260, so that you see ground
around the grass when you look at it from outside.

The 512 are a safety catch. From Chapter 27 on, `BladeReach()` also depends on how far you
have flown away from a frozen culling camera, and on numbers that somebody types. A number
of cells that is too large would not only be slow. `6 * terrainCells * terrainCells` has to
fit into 32 bits, and a `float` that is too large, or no number at all, must never be cast
into a `uint32_t`.

</details>

### Checkpoint 5: grass on the ground

Build, and fly away in all directions. The ground goes where you go. Tick **Freeze
culling**: it stays with the wedge. Look at a hill while you move slowly. It holds still.

### The numbers, on the panel

How dense the grass is and how tall: the shader has these numbers written into it. They
belong on the panel. The way there is `GrassParameters`. The compute shader can read it as
well, at binding 1.

The struct gets one block for the whole chapter, in `GrassTypes.h` below `padding2`. Each
section fills in its own numbers, and what nobody has filled in yet is 0:

```c
    /* Chapter 26: generation, culling, and LOD. */
    vec4  frustumPlanes[6]; /* the culling camera's planes: xyz inward unit normal, w distance */
    vec4  cullPosition;     /* xyz: the culling camera's position; w unused */
    vec4  shapeMin;         /* the smallest height, width, tilt, and bend a blade is given */
    vec4  shapeMax;         /* and the largest */
    float tileSize;         /* metres */
    uint  bladesPerSide;    /* candidates per tile: bladesPerSide * bladesPerSide */
    uint  capacity0;        /* blades LOD 0's region holds; LOD 1's region starts here */
    uint  capacity1;        /* blades LOD 1's region holds */
    float lodDistance;      /* metres: LOD 0 nearer than this, LOD 1 beyond */
    float morphBand;        /* metres: the last stretch before lodDistance (section 6) */
    float densityStart;     /* metres: every candidate grows nearer than this */
    float maxDistance;      /* metres: none grows beyond this */
    float farDensity;       /* the fraction of candidates still growing at maxDistance */
    float fadeBand;         /* a stretch of the density, 0..1 (section 7) */
    uint  padding3;
    uint  padding4;
```

```c
    static_assert(sizeof(GrassParameters) == 272, "GrassParameters layout drifted.");
    static_assert(offsetof(GrassParameters, debugView) == 64, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, frustumPlanes) == 80, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, tileSize) == 224, "GrassParameters alignment drifted.");
```

(These four take the place of the two old ones for `GrassParameters`.) `GrassSettings` gets
the same at once, in place of what you have added so far:

```cpp
    // Chapter 26
    int       bladesPerSide     = 40;       // per tile side: 40 in 4 m is a blade every 10 cm
    float     lodDistance       = 12.0f;    // metres
    float     morphBand         = 4.0f;     // metres
    float     densityStart      = 10.0f;    // metres
    float     maxDistance       = 50.0f;    // metres
    float     farDensity        = 0.15f;    // the fraction of candidates that grow at maxDistance
    float     fadeBand          = 0.08f;    // a stretch of the density (section 7)
    glm::vec4 shapeMin { 0.35f, 0.035f, 0.10f, 0.10f };   // height (m), width (m), tilt, bend:
    glm::vec4 shapeMax { 0.70f, 0.055f, 0.45f, 0.50f };   // Chapter 25's ranges
    bool      freezeCulling     = false;    // keep culling from where the camera was
```

In `WriteFrameBuffers`, at the end of `parameters`, the four that this section needs:

```cpp
        .shapeMin      = m_settings.shapeMin,
        .shapeMax      = m_settings.shapeMax,
        .tileSize      = TILE_SIZE,
        .bladesPerSide = static_cast<uint>(m_settings.bladesPerSide),
```

<a id="guarded-dragfloatrange2"></a>

The height has two ends, the smallest and the largest. ImGui has a slider for that, which
never lets the one get past the other: `DragFloatRange2`. Like the others it lets a typed
"nan" through. So it gets a function in `DemoPanel`, as they have (Chapter 9, section 6),
and `keepFinite` puts back each end by itself. In `DemoPanel.h`, below `dragFloat`:

```cpp
bool dragFloatRange2(const char*, float*, float*, float = 1, float = 0, float = 0, const char* = "%.3f", const char* = nullptr, ImGuiSliderFlags = 0);
```

and in `DemoPanel.cpp`:

```cpp
bool dragFloatRange2(const char* label, float* lowValue, float* highValue, float speed, float low, float high,
                     const char* format, const char* highFormat, ImGuiSliderFlags flags)
{
    const float before[2] = { *lowValue, *highValue };
    if (!ImGui::DragFloatRange2(label, lowValue, highValue, speed, low, high, format, highFormat, flags))
    {
        return false;
    }
    const bool lowChanged = keepFinite(lowValue, &before[0], 1, low < high ? low : 0.0f);
    const bool highChanged = keepFinite(highValue, &before[1], 1, low < high ? high : 0.0f);
    return lowChanged || highChanged;
}
```

The group "Generation" begins with two sliders now:

```cpp
        if (ImGui::CollapsingHeader("Generation"))
        {
            // Clamped even when typed: Generate is bladesPerSide * bladesPerSide / 64 workgroups wide, and
            // Vulkan guarantees 65535.
            ImGui::SliderInt("Blades per tile side", &settings.bladesPerSide, 4, 256, "%d", ImGuiSliderFlags_AlwaysClamp);
            debug_panels::dragFloatRange2("Height (m)", &settings.shapeMin.x, &settings.shapeMax.x, 0.01f, 0.05f, 2.0f, "%.3f", nullptr, ImGuiSliderFlags_AlwaysClamp);
```

**Write it:** in the shader the three constants go, and so do the eight numbers in `mix`.
All of them come from `grass` now.

<details>
<summary>The shader, without a number of its own</summary>

`GrassGenerate.comp.glsl`, whole:

```glsl
// Shaders/Grass/GrassGenerate.comp.glsl - a blade for every candidate of every tile (Chapter 26).
#version 450
#extension GL_GOOGLE_include_directive : require

#include "Random.glsl"
#include "GrassTypes.h"

layout(local_size_x = 64) in;

layout(set = 1, binding = 0, std430) writeonly buffer BladeBlock { GrassBlade blades[]; };
layout(set = 1, binding = 1)                   uniform GrassBlock  { GrassParameters grass; };
layout(set = 1, binding = 2, std430) readonly  buffer TileBlock  { GrassTile tiles[]; };

void main()
{
    // x: which candidate in the tile; y: which tile.
    uint perSide   = grass.bladesPerSide;
    uint candidate = gl_GlobalInvocationID.x;
    if (candidate >= perSide * perSide) { return; }   // the last workgroup of a row may not be full
    GrassTile tile = tiles[gl_WorkGroupID.y];
    uint      slot = gl_WorkGroupID.y * perSide * perSide + candidate;   // for now: every candidate has its place

    // The cell's WORLD coordinates name the blade, so the same blade grows in the
    // same place whichever tile list, frame, or invocation produced it.
    ivec2 cell  = ivec2(tile.x, tile.z) * int(perSide) + ivec2(candidate % perSide, candidate / perSide);
    uint  state = pcgHash(uint(cell.x) ^ pcgHash(uint(cell.y)));

    float spacing = grass.tileSize / float(perSide);
    vec2  xz      = (vec2(cell) + vec2(randomFloat(state), randomFloat(state))) * spacing;

    vec4 shape = mix(grass.shapeMin, grass.shapeMax,
                     vec4(randomFloat(state), randomFloat(state), randomFloat(state), randomFloat(state)));

    GrassBlade blade;
    blade.rootAndFacing = vec4(xz.x, 0.0, xz.y, randomFloat(state) * 6.2831853);
    blade.shape         = shape;
    blades[slot]        = blade;
}
```

</details>

### Checkpoint 6: as dense as you like, up to a point

Build. Drag both ends of **Height**, from a lawn of 5 cm to reeds of 2 m. With the largest
at 2 m the panel says 180 tiles in place of 162. **Why more?**

Set the heights back to 0.35 and 0.70. **Predict:** you set **Blades per tile side** to 80.
How many times as dense is the grass then, and what will the picture look like? Then do it.

<details>
<summary>Check your answers</summary>

The box around a tile is higher and wider, because its blades reach farther. So more tiles
touch the picture.

Four times as dense. It is also another meadow. The cells are smaller, so they have other
numbers, and every blade gets another name.

And the grass right in front of you is gone. It begins about 20 m away. Each tile has 6,400
candidates now, so there is room for 125 tiles, and 162 are in view. You look along −Z, and
the list goes from −Z to +Z. So it begins with the tiles that are farthest from you, and the
nearest ones find no room.

</details>

The wrong ones are missing. That cannot stay so. Sections 3, 4 and 7 make sure that only
those get a place that need one. Set the slider back to 40.

---

## 3. The generation pass

A compute shader that makes something for a draw later in the frame is called a **generation
pass**. Yours runs once for each blade. What the panel says it reads out of
`GrassParameters`, and everything that is a matter of chance comes out of `pcgHash`. It is
the right place for every question that concerns a whole blade. Two of them come now: how
high is the ground here, and can anybody see this blade?

### The ground, asked once

**Work it out:** the vertex shader asks `terrainHeight` for the ground. How often does it do
that in one frame, with 259,200 blades? And how many different answers does it get?

<details>
<summary>Check your answer</summary>

Once for each vertex: 3.9 million times. And 259,200 different answers. All 15 vertices of a
blade have the same root.

</details>

In `GrassBlade` a `y` has been waiting for this answer since Chapter 25. Its comment in
`GrassTypes.h` says that nobody uses it. That changes now:

```c
    vec4 rootAndFacing;   /* xyz: the root on the ground, world metres (Chapter 26: the generation
                             pass fills y); w: facing, radians about +Y */
```

`GrassGenerate.comp.glsl` includes `Terrain.glsl`, and below the line with `xz` it asks:

```glsl
    vec3  root    = vec3(xz.x, terrainHeight(xz, grass.terrainShape), xz.y);
```

Further down the root goes into the blade:

```glsl
    blade.rootAndFacing = vec4(root, randomFloat(state) * 6.2831853);
```

In `Grass.vert.glsl` one line takes the place of the two that made the root:

```glsl
    vec3 root = blade.rootAndFacing.xyz;   // on the ground: the generation pass has asked
```

It does not need `Terrain.glsl` any more.

### A blade in a ball

The CPU has tested a box for each tile. Which shape do you test for one blade? It leans,
bows and turns. To test the curve itself would take many steps. But there is a ball around
the root that the blade never leaves, whatever it does. You know its radius from section 2:
the blade's height plus its width.

<a id="ch26-ball"></a>

### Attempt CH26-ball: a ball against six planes

The planes are Chapter 12's: `xyz` is an arrow of length 1 that points *into* the picture,
and `w` is a number. Write two things.

In the shader, above `main`:

```glsl
bool sphereInFrustum(vec3 center, float radius);
```

It says `false` only if the ball certainly lies outside of the picture. A blade whose ball
is outside must not be seen. For now its place in the buffer still has to be filled, because
the draw takes all of them. So give it no height and no width.

On the CPU, `WriteFrameBuffers` gets two more parameters, the frustum and the place of the
culling camera. It writes them into `frustumPlanes` and `cullPosition`. (The place is for
section 5.)

**Acceptance:** Checkpoint 7.

**Transfer:** a test like this can be wrong in two ways. It can keep a blade that nobody
sees, or drop one that somebody sees. Which of the two happens here, and where? Which one
would be bad?

<details>
<summary>Hint 1: a point and a plane</summary>

`dot(plane.xyz, point) + plane.w` says how far the point is from the plane, in metres. With
a minus in front it is outside.

</details>

<details>
<summary>Hint 2: a ball and a plane</summary>

The ball is outside only if its middle is farther outside than the radius is long.

</details>

<details>
<summary>Hint 3: six planes, and the CPU's side</summary>

One plane is enough to be outside. To be inside, all six have to agree.

`scene::Frustum::planes` is an array of six `glm::vec4`. `std::copy` puts them into the
struct's own array. `parameters` can no longer be `const` then.

</details>

<details>
<summary>Worked solution: <code>sphereInFrustum</code>, and the planes</summary>

```glsl
// A sphere is outside when it is wholly behind any one of the six planes.
bool sphereInFrustum(vec3 center, float radius)
{
    for (int i = 0; i < 6; ++i)
    {
        vec4 plane = grass.frustumPlanes[i];
        if (dot(plane.xyz, center) + plane.w < -radius) { return false; }
    }
    return true;
}
```

In `main`, below `shape`:

```glsl
    // For now: nobody sees this blade, so it has no height and no width.
    if (!sphereInFrustum(root, shape.x + shape.y)) { shape.xy = vec2(0.0); }
```

In `GrassDemo.h` and `GrassDemo.cpp` the function gets its new parameters:

```cpp
    InitializationResult WriteFrameBuffers(uint32_t frameIndex, const glm::mat4& view, const glm::mat4& projection,
                           const scene::Frustum& cullFrustum, glm::vec3 cullPosition);
```

```cpp
InitializationResult GrassDemo::WriteFrameBuffers(uint32_t frameIndex, const glm::mat4& view, const glm::mat4& projection,
                                  const scene::Frustum& cullFrustum, glm::vec3 cullPosition)
```

In it, `parameters` loses its `const`, and gets a line above the one with `shapeMin`:

```cpp
        .cullPosition  = glm::vec4(cullPosition, 0.0f),
```

Below the closing brace of `parameters`:

```cpp
    std::copy(cullFrustum.planes.begin(), cullFrustum.planes.end(), parameters.frustumPlanes);
```

And in `Record`:

```cpp
    if (auto result = WriteFrameBuffers(frameIndex, view, projection, cullFrustum, m_frozenPosition); !result) { return result; }
```

**The transfer.** Only the first happens. The ball is larger than the blade in it, and
beside a corner of the picture a ball can be outside without being behind any single plane.
That costs a little work, and nobody sees it. The other way round there would be a hole in
the meadow. Whenever you leave something out because it cannot be seen, be wrong on this
side only. Part 2 needs that again.

</details>

### Checkpoint 7: a clean cut

Build. From where you stand nothing has changed. Tick **Freeze culling**, fly up, and look
at the wedge from above. Its long sides are straight lines now. The far end still has its
steps, because the 50 m are asked for the whole tile. Section 7 takes care of that.

If blades are missing before you freeze anything, a sign in `sphereInFrustum` is wrong, or
the radius is too small.

**Work it out:** a blade has no thickness. If it turns its edge towards you, it hardly
covers a pixel. Should the pass leave it out, too?

<details>
<summary>Check your answer</summary>

There are programs that do (Jahrmann and Wimmer describe one). But every blade turns another
way, so at every place in the meadow some of them stand like this, and the grass gets
visibly thinner without them. *Ghost of Tsushima* keeps them and makes them a little wider.
That is Chapter 27, section 3.

</details>

---

## 4. Appending survivors, and the barriers around it

29,304 of the 259,200 blades have no height now. The vertex shader works out 15 corners for
each of them all the same, and all 15 are the same point. That is 440,000 corners for
nothing. In section 7 more than half of all places would be holes like this.

So there should be a list without holes: the first blade that you can see at place 0, the
next one at place 1. And the draw must know how many there are, which only the graphics card
can say. Both are known from Chapter 21. `atomicAdd` hands out the places, and a last pass
writes the number into the command of an indirect draw.

**Work it out:** one thing is new. In Chapter 21 the list of the living could never be too
short. Why not? And this one, with its 800,000 places?

<details>
<summary>Check your answer</summary>

It had as many places as the pool had particles. More than all of them could never be alive.

Here the number depends on where you look and what the panel says. With 80 blades per tile
side there are more than a million candidates in view, and some 920,000 of them can be seen.
So the shader has to look whether the place that it has been given exists. And the draw must
not take more than there are.

</details>

> **Memory:** an arena for one frame, filled by the GPU. The counter is the mark,
> `atomicAdd` moves it on, and Begin, below, puts it back to 0.

### Three passes

The count gets a buffer of its own, and the command another one. In `GrassTypes.h`, below
`GrassTile`:

```c
/* Chapter 26: what the generation pass counts. std430, set 1 binding 3. */
struct GrassCounters
{
    uint lodCount[2];     /* blades appended to each LOD's region; may run past its capacity */
    uint padding0;
    uint padding1;
};
```

```c
    static_assert(sizeof(GrassCounters) == 16, "GrassCounters layout drifted.");
```

`DrawIndirectCommand` is there since Chapter 21. Three compute shaders use these buffers, so
they see them through one include:

```glsl
// Shaders/Grass/GrassCompute.glsl - set 1 as the three compute passes see it (Chapter 26).
// The graphics shaders declare the same bindings, with the access they need.
#ifndef PF_GRASS_COMPUTE_GLSL
#define PF_GRASS_COMPUTE_GLSL

layout(set = 1, binding = 0, std430) writeonly buffer BladeBlock   { GrassBlade blades[]; };
layout(set = 1, binding = 1)                   uniform GrassBlock   { GrassParameters grass; };
layout(set = 1, binding = 2, std430) readonly  buffer TileBlock    { GrassTile tiles[]; };
layout(set = 1, binding = 3, std430)           buffer CounterBlock { GrassCounters counters; };
layout(set = 1, binding = 4, std430) writeonly buffer CommandBlock { DrawIndirectCommand commands[2]; };

#endif
```

Both have two entries. Section 5 needs the second one.

<a id="ch26-append"></a>

### Attempt CH26-append: a place in the list, if there is one

Write three shaders. They include `GrassTypes.h` and `GrassCompute.glsl`.

- `GrassBegin.comp.glsl`, with one invocation, sets both counters to 0.
- `GrassGenerate.comp.glsl` loses its three bindings and `slot`. A blade that nobody sees
  returns. Every other one asks `counters.lodCount[0]` for a place, and is written there, if
  the list goes that far. It has `grass.capacity0` places.
- `GrassEnd.comp.glsl`, with one invocation, writes `commands[0]`: 15 vertices, and as many
  instances as there are blades in the list.

The counter shall say how many blades *wanted* a place. Then the panel can tell you when
there are too few.

**Acceptance:** on paper: the list has 4 places, and 6 blades want one. What does the
counter say at the end, which places are written, and how many instances does the draw have?
Then build, below.

**Transfer:** two of the six get no place. Which two? Are they the same in the next frame?

<details>
<summary>Hint 1: a place</summary>

`atomicAdd` returns what the counter was *before*. So the first one gets 0.

</details>

<details>
<summary>Hint 2: take, then look</summary>

First take a number, then look whether it is small enough. If you looked at the counter
first, another invocation could come in between the look and the addition.

</details>

<details>
<summary>Hint 3: the end</summary>

6 blades wanted a place, and only 4 are there. `min` of the counter and the number of places.

</details>

<details>
<summary>Worked solution: begin, the end of generate, and end</summary>

```glsl
// Shaders/Grass/GrassBegin.comp.glsl - one invocation: this frame's counts start at zero.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "GrassTypes.h"
#include "GrassCompute.glsl"

layout(local_size_x = 1) in;

void main()
{
    counters.lodCount[0] = 0u;
    counters.lodCount[1] = 0u;
}
```

In `GrassGenerate.comp.glsl`, `#include "GrassCompute.glsl"` takes the place of the three
`layout` lines with the bindings. The line with `slot` goes. This stands in place of
everything below `shape`:

```glsl
    // Every point of the blade is within its height of the root, and its edges
    // within half its width more.
    if (!sphereInFrustum(root, shape.x + shape.y)) { return; }

    GrassBlade blade;
    blade.rootAndFacing = vec4(root, randomFloat(state) * 6.2831853);
    blade.shape         = shape;

    // Append. Check-and-skip: the count may run past the capacity, the write may not.
    uint slot = atomicAdd(counters.lodCount[0], 1u);
    if (slot < grass.capacity0)
    {
        blades[slot] = blade;
    }
}
```

```glsl
// Shaders/Grass/GrassEnd.comp.glsl - one invocation: the count becomes this frame's draw.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "GrassTypes.h"
#include "GrassCompute.glsl"

layout(local_size_x = 1) in;

void main()
{
    // The counter may have run past the capacity (the panel shows it); the draw may not.
    commands[0] = DrawIndirectCommand(15u, min(counters.lodCount[0], grass.capacity0), 0u, 0u);
}
```

On paper the counter says 6, places 0 to 3 are written, and the draw has 4 instances.

**The transfer.** The two that came last. In which order the invocations come is up to the
graphics card, and it can be another one in every frame. So a list that is too short makes
the grass flicker. It is no way to save work, only a guard against writing where nothing is
allowed to be written.

</details>

### Five barriers

The CPU's side is Chapter 21's once more: two buffers, two more pipelines, and
`RecordGeneration` with three dispatches in place of one.

**Work it out:** which barriers does it need? For each one say who has written what, and who
comes next.

1. Before begin: the return trip. What did the *last* frame do with blades, counters and command?
2. Between begin and generate.
3. Between generate and end.
4. Behind end. Three want to read something: which, and at which stage?
5. Behind a copy of the counters, which the CPU wants to read later.

<details>
<summary>Check your answers</summary>

| | What came before | What comes next |
| --- | --- | --- |
| 1 | `DRAW_INDIRECT` has read the command, `VERTEX_SHADER` the blades, `COPY` the counters. `COMPUTE_SHADER` has written all three: `SHADER_STORAGE_WRITE` | `COMPUTE_SHADER`, which reads and writes storage |
| 2 | begin has written the counters | generate adds to them |
| 3 | generate has added to them | end reads them |
| 4 | `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE` | the draw reads its command (`DRAW_INDIRECT`, `INDIRECT_COMMAND_READ`), the vertex shader the blades (`VERTEX_SHADER`, `SHADER_STORAGE_READ`), the copy the counters (`COPY`, `TRANSFER_READ`) |
| 5 | `COPY`, `TRANSFER_WRITE` | `HOST`, `HOST_READ` |

2 and 3 are `computeToComputeBarrier` from Chapter 20, section 5.

</details>

**Write it.** The fifth comes with the copy, a little later.

- `m_counters` is a storage buffer, and a copy reads from it. `m_commands` is a storage
  buffer, and a draw reads its command there. Both belong to the graphics card alone.
- They go to bindings 3 and 4, for the compute stage.
- With no tile in view there is nothing to generate. Then leave the dispatch of `generate`
  out. The other two always run.
- `CollectTiles` no longer needs `room`. The only limit is the size of its own buffer, `MAX_TILES`.
- The shader has to know how many places there are: `capacity0` in the parameters.

<details>
<summary>The CPU's side</summary>

```cpp
// GrassDemo.h, private: two buffers below m_blades, and two pipelines beside m_generatePipeline.
vulkan_graphics::AllocatedBuffer m_counters;   // GrassCounters
vulkan_graphics::AllocatedBuffer m_commands;   // two DrawIndirectCommands
VkPipeline       m_beginPipeline      = VK_NULL_HANDLE;
VkPipeline       m_endPipeline        = VK_NULL_HANDLE;
```

In `CreateBuffers`, below `m_blades`, and in place of the first `if`:

```cpp
    m_counters = createBuffer(vulkan, sizeof(GrassCounters),
                              VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, false);
    m_commands = createBuffer(vulkan, 2 * sizeof(shared::DrawIndirectCommand),
                              VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, false);
    if (m_blades.buffer == VK_NULL_HANDLE || m_counters.buffer == VK_NULL_HANDLE || m_commands.buffer == VK_NULL_HANDLE)
```

In `CreateDescriptors`, two rows below the tiles:

```cpp
        { .binding = 3, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 1,   // counters
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
        { .binding = 4, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 1,   // draw commands
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
```

two below the tiles' buffer:

```cpp
            { .buffer = m_counters.buffer,            .offset = 0, .range = VK_WHOLE_SIZE },
            { .buffer = m_commands.buffer,            .offset = 0, .range = VK_WHOLE_SIZE },
```

and five descriptors in place of three:

```cpp
        std::array<VkWriteDescriptorSet, 5> writes{};
        for (uint32_t binding = 0; binding < 5; ++binding)
```

In `CreatePipelines`, in place of everything from `m_terrainPipeline =` to the `if`:

```cpp
    const VkDevice        device = m_context.vulkan.device;
    const VkPipelineCache cache  = m_context.pipelineCache;
    m_terrainPipeline  = createGraphicsPipeline(device, cache, terrain);
    m_grassPipeline    = createGraphicsPipeline(device, cache, blades);
    m_beginPipeline    = createComputePipeline(device, cache, "Grass/GrassBegin.comp.spv", m_pipelineLayout);
    m_generatePipeline = createComputePipeline(device, cache, "Grass/GrassGenerate.comp.spv", m_pipelineLayout);
    m_endPipeline      = createComputePipeline(device, cache, "Grass/GrassEnd.comp.spv", m_pipelineLayout);
    if (m_terrainPipeline == VK_NULL_HANDLE || m_grassPipeline == VK_NULL_HANDLE ||
        m_beginPipeline == VK_NULL_HANDLE || m_generatePipeline == VK_NULL_HANDLE || m_endPipeline == VK_NULL_HANDLE)
```

In `CollectTiles` the line with `room` goes, and its comment. In both loops
`count < MAX_TILES` takes the place of `count < room`.

In `WriteFrameBuffers`, below `bladesPerSide`:

```cpp
        .capacity0     = BLADE_CAPACITY,
```

`RecordGeneration`, whole:

```cpp
void GrassDemo::RecordGeneration(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t tileCount)
{
    // The return trip: last frame's draws, copy, and compute passes are done with
    // these buffers before this frame's compute passes write them again.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT |
                  VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipelineLayout,
                            1, 1, &m_grassSets[frameIndex], 0, nullptr);

    // Begin: the counters start at zero.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_beginPipeline);
    vkCmdDispatch(commandBuffer, 1, 1, 1);
    computeToComputeBarrier(commandBuffer);

    // Generate: one invocation per candidate, one row of workgroups per tile.
    if (tileCount > 0)
    {
        const uint32_t candidates = static_cast<uint32_t>(m_settings.bladesPerSide * m_settings.bladesPerSide);
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_generatePipeline);
        vkCmdDispatch(commandBuffer, groupCount(candidates, 64), tileCount, 1);
    }
    computeToComputeBarrier(commandBuffer);

    // End: the count becomes the draw.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_endPipeline);
    vkCmdDispatch(commandBuffer, 1, 1, 1);

    // Forward: the draw reads the command and the blades, the copy reads the counters.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_COPY_BIT,
                  VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_TRANSFER_READ_BIT);
}
```

In `Record`, in place of the call that draws the blades, with its comment:

```cpp
    // The blades: the end pass has written how many there are.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_grassPipeline);
    vkCmdDrawIndirect(commandBuffer, m_commands.buffer, 0, 1, sizeof(shared::DrawIndirectCommand));
```

In `Teardown`:

```cpp
    vkDestroyPipeline(device, m_endPipeline, nullptr);
    vkDestroyPipeline(device, m_beginPipeline, nullptr);
    m_endPipeline      = VK_NULL_HANDLE;
    m_beginPipeline    = VK_NULL_HANDLE;
    destroyBuffer(m_context.vulkan, m_commands);
    destroyBuffer(m_context.vulkan, m_counters);
```

</details>

Run `GenerateProjects.bat`, build, and start. **The meadow should look as it did before,**
although every blade in it has come through the list now. If there is no grass at all, the
draw found the number 0. Look at `end`, at the fourth barrier, and at the usage of
`m_commands`.

### How many are there?

You would like to see the number. It is on the graphics card, so it has to be copied, and
the CPU can read the copy two frames later (Chapter 20, section 9).

**Work it out:** the CPU knows the number of tiles at once. If the panel shows it beside the
number of blades, what is wrong with that?

<details>
<summary>Check your answer</summary>

They come from different frames. While you turn, the panel could show more blades than
candidates. So the CPU keeps its two numbers for each frame in flight, and shows them
together with the third.

</details>

**Write it:**

- a readback buffer for each frame in flight, and in `RecordGeneration` the copy and the
  fifth barrier at the very end.
- `ReadStatistics(frameIndex)`. `Record` calls it before anything else. It takes the numbers
  that this slot has left behind two frames ago, if there are any: before its first frame a
  slot has none.
- the number on the panel, with a red line when it is larger than the list.

<details>
<summary>The numbers on their way back</summary>

```cpp
// GrassDemo.h. In GrassStatistics, at the end; and the comment above the struct is another one now:
// What the GPU reported for a frame FRAMES_IN_FLIGHT frames ago.
    uint32_t lodCount[2]  = {};   // what the counters reached, which may exceed the capacity

// Private: a function, and what is kept for each frame in flight.
    void ReadStatistics(uint32_t frameIndex);
    std::array<vulkan_graphics::AllocatedBuffer, vulkan_graphics::FRAMES_IN_FLIGHT> m_readback;
    std::array<uint32_t, vulkan_graphics::FRAMES_IN_FLIGHT> m_tileCounts{};
    std::array<uint32_t, vulkan_graphics::FRAMES_IN_FLIGHT> m_candidateCounts{};
    std::array<bool, vulkan_graphics::FRAMES_IN_FLIGHT>     m_readbackPending{};
```

In `CreateBuffers`, in the loop, below the tiles and in place of its `if`:

```cpp
        m_readback[i]         = createReadbackBuffer(vulkan, sizeof(GrassCounters));
        if (m_parameterBuffers[i].buffer == VK_NULL_HANDLE || m_tileBuffers[i].buffer == VK_NULL_HANDLE ||
            m_readback[i].buffer == VK_NULL_HANDLE)
```

At the end of `RecordGeneration`:

```cpp
    // Chapter 20 section 9: the counts, copied for the CPU to read FRAMES_IN_FLIGHT frames from now.
    const VkBufferCopy region{ .srcOffset = 0, .dstOffset = 0, .size = sizeof(GrassCounters) };
    vkCmdCopyBuffer(commandBuffer, m_counters.buffer, m_readback[frameIndex].buffer, 1, &region);
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
```

Below it:

```cpp
// What this slot's previous frame produced. Record calls it first: the
// fence for this slot has been waited, so the numbers are final, and nothing stalls.
void GrassDemo::ReadStatistics(uint32_t frameIndex)
{
    if (!m_readbackPending[frameIndex]) { return; }
    GrassCounters counters{};
    if (auto result = readBuffer(m_context.vulkan, m_readback[frameIndex], &counters, sizeof(counters)); !result)
    {
        Log::error(result.message());
        return;   // keep the last valid numbers
    }
    m_readbackPending[frameIndex] = false;

    m_statistics.tiles       = m_tileCounts[frameIndex];
    m_statistics.candidates  = m_candidateCounts[frameIndex];
    m_statistics.lodCount[0] = counters.lodCount[0];
    m_statistics.lodCount[1] = counters.lodCount[1];
}
```

As the first line of `Record`, below `frameIndex`:

```cpp
    ReadStatistics(frameIndex);
```

Below the call of `RecordGeneration`:

```cpp
    m_tileCounts[frameIndex]      = tileCount;
    m_candidateCounts[frameIndex] = tileCount * static_cast<uint32_t>(m_settings.bladesPerSide * m_settings.bladesPerSide);
    m_readbackPending[frameIndex] = true;
```

Further up in `Record`, the two lines with `perTile` and `m_statistics` go.

At the end of `Setup`:

```cpp
    // Nothing has been copied into a readback buffer yet.
    m_readbackPending.fill(false);
```

The panel, down to its first group, and its call in `Update`:

```cpp
static void drawGrassPanel(GrassSettings& settings, const GrassStatistics& statistics, uint32_t capacity)
{
    if (debug_panels::beginDemoPanel("Grass", debug_panels::DemoPanelSlot::BelowCamera))
    {
        ImGui::SeparatorText("Budget");
        ImGui::Text("Tiles %u, candidates %u", statistics.tiles, statistics.candidates);
        ImGui::Text("Blades %u / %u", statistics.lodCount[0], capacity);
        if (statistics.lodCount[0] > capacity)
        {
            ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.3f, 1.0f), "Over capacity: blades are being dropped");
        }
```

```cpp
    drawGrassPanel(m_settings, m_statistics, BLADE_CAPACITY);
```

In `Teardown`, as the first line in the loop:

```cpp
        destroyBuffer(m_context.vulkan, m_readback[i]);
```

`GrassDemo.cpp` includes `PillowFort/ErrorReporting/Log.h` and `<cstddef>`.

</details>

### Checkpoint 8: how many there are

Build. In a window of 1280 × 720 the panel says "Blades 229896 / 800000", or a few more or less.

- Look up into the sky. The number goes to 0. The CPU still records the same draw, and knows
  nothing about it.
- **Predict** what happens at 80 blades per tile side, to the number and to the picture.
  Then set the slider.

<details>
<summary>What you see</summary>

The number goes up to about 920,000, and below it stands in red that blades are being
dropped. Somewhere in the meadow grass is missing, in patches. They may flicker. Which
blades came too late is another question in every frame.

At 40 all is well again.

</details>

**What does validation see of your barriers?** You have two settings on for this, Chapter
20, section 5. Take out one of the five at a time. **Predict:** for which ones will the
layer say nothing? (Be careful with the fourth. Without it the very first frame may draw with
a command that nobody has written yet. In fresh memory that is mostly zero, and nothing
happens. But if the program ends at once, or the screen goes black for a moment, that was it.)

<details>
<summary>What it says</summary>

| Without barrier | The layer says |
| --- | --- |
| 1 | `SYNC-HAZARD-WRITE-AFTER-READ`, when the frame is submitted: this frame's passes write what the last frame's draw and copy have read |
| 2 | `SYNC-HAZARD-READ-AFTER-WRITE` at the dispatch of generate |
| 3 | nothing |
| 4 | `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDrawIndirect`, and at the copy of the counters |
| 5 | nothing |

The third stands behind `atomicAdd`, and the layer takes that for a read. Without this
barrier the end pass can read a number that is still growing. And behind the fifth it is the
CPU that reads, and the layer only watches the graphics card. For these two you have nothing
but your three questions. Put all of them back.

</details>

---

## 5. Two levels of detail

**Work it out:** your picture has 720 rows and shows 60° from top to bottom. A metre that is
one metre away from you takes up 624 rows. How many rows does a blade of half a metre take
up at 12 m? And at 50 m? How many vertices does it have for them?

<details>
<summary>Check your answer</summary>

0.5 · 624 / 12 = 26 rows, and 0.5 · 624 / 50 = 6. In both cases it has 15 vertices. At 50 m
that is more than two for every row, and the blade is only half a pixel wide.

</details>

So the far blades get a simpler shape. In Chapter 25 you have worked out that three steps
make 7 vertices. Two shapes of the same thing, one for near and one for far, are called
**levels of detail**. LOD 0 is the finest one.

### Two lists in one buffer

One command draws all of its instances with the same number of vertices. So the blades have
to be in two lists. Both lie in the large buffer, one behind the other: 200,000 places for
LOD 0, and behind them 600,000 for LOD 1. The distance from the culling camera decides, with
a slider for the border, "LOD distance (m)".

**Work it out:**

1. `atomicAdd` gives a far blade the place 5 in its list. Where in the buffer does it go?
2. The vertex shader reads `blades[gl_InstanceIndex]`. It does not know that there are two
   lists. Which number in the second command makes sure that it reads the right blade all
   the same? (Chapter 19, section 6)

<details>
<summary>Check your answers</summary>

To place 200,005.

`firstInstance`, with 200,000. `gl_InstanceIndex` begins to count there:

![The blade buffer holds both levels: LOD 0, 15 vertices each, in slots 0 up to capacity0, and LOD 1, 7 vertices each, in slots capacity0 up to capacity0 + capacity1. Draw 0 starts at firstInstance 0 and draw 1 at firstInstance capacity0.](images/lod-regions-in-one-blade-buffer.svg)

This needs the feature `drawIndirectFirstInstance`, which is on since Chapter 19. And you
remember that validation does not notice when it is missing.

</details>

**Write it.** Both levels keep their 15 vertices for now, so that you can see whether the
lists are right.

- `LOD0_CAPACITY` and `LOD1_CAPACITY` take the place of `BLADE_CAPACITY`. Both go into the
  parameters, together with `lodDistance`.
- The generation pass chooses a counter, a number of places, and where in the buffer they begin.
- The end pass writes two commands. One `vkCmdDrawIndirect` draws both.
- The view `LOD` paints the near list green and the far one blue. For now the vertex shader
  sees from `gl_InstanceIndex` which list it is in.
- The panel shows both numbers.

<details>
<summary>Two lists, and a call with two commands</summary>

In `GrassDemo.h`, in place of `BLADE_CAPACITY`:

```cpp
    static constexpr uint32_t LOD0_CAPACITY = 200000;     // the first part of the one buffer
    static constexpr uint32_t LOD1_CAPACITY = 600000;     // and the part behind it
```

In `CreateBuffers`:

```cpp
    m_blades   = createBuffer(vulkan, sizeof(GrassBlade) * (LOD0_CAPACITY + LOD1_CAPACITY),
```

In `WriteFrameBuffers`, in place of `capacity0`:

```cpp
        .capacity0     = LOD0_CAPACITY,
        .capacity1     = LOD1_CAPACITY,
        .lodDistance   = m_settings.lodDistance,
```

In `GrassGenerate.comp.glsl`, in place of everything below the line with `blade.shape`:

```glsl
    // Append to the LOD's region. Check-and-skip: the count may run past the
    // capacity, the write may not.
    float distanceToCamera = distance(root, grass.cullPosition.xyz);
    uint  lod      = distanceToCamera < grass.lodDistance ? 0u : 1u;
    uint  capacity = lod == 0u ? grass.capacity0 : grass.capacity1;
    uint  slot     = atomicAdd(counters.lodCount[lod], 1u);
    if (slot < capacity)
    {
        blades[(lod == 0u ? 0u : grass.capacity0) + slot] = blade;
    }
}
```

In `GrassEnd.comp.glsl`:

```glsl
    // The counters may have run past capacity (the panel shows it); the draws may not.
    commands[0] = DrawIndirectCommand(15u, min(counters.lodCount[0], grass.capacity0), 0u, 0u);
    commands[1] = DrawIndirectCommand(15u, min(counters.lodCount[1], grass.capacity1), 0u, grass.capacity0);
```

In `Record`, in place of the blades' draw:

```cpp
    // The two lists: two commands that the end pass has written, in one call.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_grassPipeline);
    vkCmdDrawIndirect(commandBuffer, m_commands.buffer, 0, 2, sizeof(shared::DrawIndirectCommand));
```

In `Grass.vert.glsl`, in place of the lines for the tiles' color:

```glsl
    bool lowLod = uint(gl_InstanceIndex) >= grass.capacity0;   // for now: in which of the two lists it stands
    if (grass.debugView == GRASS_VIEW_TILES)
    {
        ivec2 tile = ivec2(floor(blade.rootAndFacing.xz / grass.tileSize));
        uint  hash = pcgHash(uint(tile.x) ^ pcgHash(uint(tile.y)));
        debugColor = vec3(hash & 255u, (hash >> 8) & 255u, (hash >> 16) & 255u) / 255.0;
    }
    else
    {
        debugColor = lowLod ? vec3(0.1, 0.3, 0.9) : vec3(0.1, 0.8, 0.1);
    }
```

The panel, down to its first group, and its call:

```cpp
static void drawGrassPanel(GrassSettings& settings, const GrassStatistics& statistics,
                           uint32_t capacity0, uint32_t capacity1)
{
    if (debug_panels::beginDemoPanel("Grass", debug_panels::DemoPanelSlot::BelowCamera))
    {
        ImGui::SeparatorText("Budget");
        ImGui::Text("Tiles %u, candidates %u", statistics.tiles, statistics.candidates);
        ImGui::Text("LOD 0 %u / %u, LOD 1 %u / %u",
```

```cpp
                    statistics.lodCount[0], capacity0, statistics.lodCount[1], capacity1);
        if (statistics.lodCount[0] > capacity0 || statistics.lodCount[1] > capacity1)
        {
            ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.3f, 1.0f), "Over capacity: blades are being dropped");
        }
```

```cpp
    drawGrassPanel(m_settings, m_statistics, LOD0_CAPACITY, LOD1_CAPACITY);
```

A slider in "Generation", below the height:

```cpp
            debug_panels::sliderFloat("LOD distance (m)", &settings.lodDistance, 2.0f, 60.0f);
```

</details>

### Checkpoint 9: green and blue

Build, and set **View** to `LOD`. The grass around you is green, and blue from 12 m on. The
panel says about 12,500 for LOD 0 and 217,000 for LOD 1. So of twenty blades nineteen are
blue. That is where most of the work can be saved.

If there is no blue grass, look at the second command. If there is only a little of it, its
`firstInstance` is 0.

### Seven vertices

Now the far blade gets its three steps. At which heights do its pairs stand? There is one
rule: **every vertex of the far blade is also one of the near blade.** Then the two outlines
meet at these places. (Section 6 says what that is good for.) Here the far blade takes pairs
0, 2, 4 and 7 of the near one.

Both levels ask for points of the curve at a height that is not simply `segment / 7`. So the
curve moves into a file of its own, as functions that take any `t`.

<a id="ch26-seven-vertices"></a>

### Attempt CH26-seven-vertices: a far blade out of the near one

`Shaders/Grass/BladeShape.glsl` gets what stands in `Grass.vert.glsl` since Chapter 25, in
five functions. Two of them you have already:

```glsl
struct BladeCurve { vec3 p0, p1, p2, p3; vec3 right; float width; };
BladeCurve bladeCurve(GrassBlade blade);                    // the four points, from root, facing and shape
vec3 bezier(BladeCurve curve, float t);                     // as before, but with the points in a struct
vec3 bezierDerivative(BladeCurve curve, float t);
vec3 bladeEdge(BladeCurve curve, float t, float side);      // a point of the left or the right edge
vec3 bladeNormal(BladeCurve curve, float t);
```

At its end come the levels:

```glsl
// LOD 0 has 7 segments (15 vertices), LOD 1 has 3 (7 vertices). LOD 1's
// pairs of vertices are LOD 0's pairs number 0, 2, 4, and 7.
const uint HIGH_SEGMENTS  = 7u;
const uint LOW_SEGMENTS   = 3u;
const uint LOW_TO_HIGH[4] = uint[](0u, 2u, 4u, 7u);

// Where along the curve a pair of LOD 0 stands. The steps get shorter towards the tip.
float segmentT(uint highSegment)
{
    float s = float(highSegment) / float(HIGH_SEGMENTS);
    return 1.0 - (1.0 - s) * (1.0 - s);
}
```

`segmentT` says at which `t` pair number `highSegment` of the near blade stands.

- The vertex shader has to know which level it draws. A push constant says so,
  `segmentCount`, 7 or 3. It replaces the question for `gl_InstanceIndex`.
- From `gl_VertexIndex` you get the pair, as before. For a far blade, look up in the table
  which pair of the near blade that is.
- A push constant cannot change in the middle of a call. So the two commands need a call each.

**Acceptance:** on paper: vertex 5 of a far blade. Which pair is it, on which side, which
pair of the near blade is that, and what is its `t`? Then Checkpoint 10.

**Transfer:** you want a third level for everything beyond 40 m: a triangle, with 3
vertices. What does it need, and in which places?

<details>
<summary>Hint 1: moving the curve</summary>

Take `main` apart. The lines from `facing` to `p3` make `bladeCurve`. The one with
`halfWidth` and the one with the place make `bladeEdge`. The normal is one line.

</details>

<details>
<summary>Hint 2: the push constant</summary>

`GrassPush` holds 16 bytes for the ground. The new number comes behind them, with three
words of padding. The blades' draw has to push the struct again, before each call.

</details>

<details>
<summary>Hint 3: the second command</summary>

The third-last number of `vkCmdDrawIndirect` is where in the buffer the command begins, in
bytes. The second one begins behind the first, at `sizeof(shared::DrawIndirectCommand)`.

</details>

<details>
<summary>Worked solution: one curve, two levels</summary>

```glsl
// Shaders/Grass/BladeShape.glsl - Chapter 25's curve, moved out of Grass.vert.glsl by
// Chapter 26 so that the vertex shader can evaluate it at any t, for either LOD.
#ifndef PF_GRASS_BLADE_SHAPE_GLSL
#define PF_GRASS_BLADE_SHAPE_GLSL

struct BladeCurve
{
    vec3  p0, p1, p2, p3;   // the four control points
    vec3  right;            // across the blade
    float width;            // at the root, metres
};

// Chapter 25's control points, unchanged. The root's height now comes with the
// blade: the generation pass asked the terrain once, instead of every vertex.
BladeCurve bladeCurve(GrassBlade blade)
{
    float facing = blade.rootAndFacing.w;
    vec3  up     = vec3(0.0, 1.0, 0.0);
    vec3  front  = vec3(sin(facing), 0.0, cos(facing));
    vec3  back   = -front;

    float height = blade.shape.x;
    float tilt   = blade.shape.z;
    float bend   = blade.shape.w;

    float lean  = tilt * 1.5707963;
    vec3  chord = cos(lean) * up + sin(lean) * back;
    vec3  arch  = sin(lean) * up - cos(lean) * back;

    BladeCurve curve;
    curve.p0    = blade.rootAndFacing.xyz;
    curve.p1    = curve.p0 + height * (chord / 3.0       + arch * bend * 0.5);
    curve.p2    = curve.p0 + height * (chord * 2.0 / 3.0 + arch * bend * 0.5);
    curve.p3    = curve.p0 + height * chord;
    curve.right = cross(up, front);
    curve.width = blade.shape.y;
    return curve;
}

vec3 bezier(BladeCurve curve, float t)
{
    float s = 1.0 - t;
    return s * s * s * curve.p0 + 3.0 * s * s * t * curve.p1 + 3.0 * s * t * t * curve.p2 + t * t * t * curve.p3;
}

vec3 bezierDerivative(BladeCurve curve, float t)
{
    float s = 1.0 - t;
    return 3.0 * s * s * (curve.p1 - curve.p0) + 6.0 * s * t * (curve.p2 - curve.p1) + 3.0 * t * t * (curve.p3 - curve.p2);
}

// One edge of the blade at t: side -1 is the left edge, +1 the right.
vec3 bladeEdge(BladeCurve curve, float t, float side)
{
    float halfWidth = 0.5 * curve.width * (1.0 - t * t);
    return bezier(curve, t) + curve.right * side * halfWidth;
}

vec3 bladeNormal(BladeCurve curve, float t)
{
    return normalize(cross(curve.right, bezierDerivative(curve, t)));
}

// LOD 0 has 7 segments (15 vertices), LOD 1 has 3 (7 vertices). LOD 1's
// pairs of vertices are LOD 0's pairs number 0, 2, 4, and 7.
const uint HIGH_SEGMENTS  = 7u;
const uint LOW_SEGMENTS   = 3u;
const uint LOW_TO_HIGH[4] = uint[](0u, 2u, 4u, 7u);

// Where along the curve a pair of LOD 0 stands. The steps get shorter towards the tip.
float segmentT(uint highSegment)
{
    float s = float(highSegment) / float(HIGH_SEGMENTS);
    return 1.0 - (1.0 - s) * (1.0 - s);
}

#endif
```

```glsl
// Shaders/Grass/Grass.vert.glsl - Chapter 26's version: either LOD (section 5).
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"
#include "Random.glsl"
#include "GrassTypes.h"
#include "BladeShape.glsl"

layout(set = 1, binding = 0, std430) readonly buffer BladeBlock { GrassBlade blades[]; };
layout(set = 1, binding = 1) uniform GrassBlock { GrassParameters grass; };
layout(push_constant) uniform GrassPushBlock { GrassPush push; };

layout(location = 0) out vec3  worldPosition;
layout(location = 1) out vec3  worldNormal;
layout(location = 2) out float bladeT;
layout(location = 3) out float bladeSide;
layout(location = 4) out vec3  debugColor;   // what the LOD and tile views show

void main()
{
    // gl_InstanceIndex includes the draw's firstInstance: LOD 1's draw starts at
    // capacity0, so it reads LOD 1's region without knowing it has one.
    GrassBlade blade = blades[gl_InstanceIndex];
    BladeCurve curve = bladeCurve(blade);

    uint  segment     = uint(gl_VertexIndex) / 2u;           // 0 .. push.segmentCount
    float side        = (gl_VertexIndex & 1) == 0 ? -1.0 : 1.0;
    bool  lowLod      = push.segmentCount == LOW_SEGMENTS;
    uint  highSegment = lowLod ? LOW_TO_HIGH[segment] : segment;
    float t           = segmentT(highSegment);

    vec3 position = bladeEdge(curve, t, side);
    vec3 normal   = bladeNormal(curve, t);

    if (grass.debugView == GRASS_VIEW_TILES)
    {
        ivec2 tile = ivec2(floor(blade.rootAndFacing.xz / grass.tileSize));
        uint  hash = pcgHash(uint(tile.x) ^ pcgHash(uint(tile.y)));
        debugColor = vec3(hash & 255u, (hash >> 8) & 255u, (hash >> 16) & 255u) / 255.0;
    }
    else
    {
        debugColor = lowLod ? vec3(0.1, 0.3, 0.9) : vec3(0.1, 0.8, 0.1);
    }

    worldPosition = position;
    worldNormal   = normal;
    bladeT        = t;
    bladeSide     = side;
    gl_Position   = frame.viewProjection * vec4(position, 1.0);
}
```

In `GrassTypes.h`, at the end of `GrassPush`, and in place of its assert:

```c
    uint segmentCount;    /* Chapter 26: 7 for LOD 0, 3 for LOD 1 */
    uint padding0;
    uint padding1;
    uint padding2;
```

```c
    static_assert(sizeof(GrassPush) == 32, "GrassPush layout drifted.");
```

In `GrassEnd.comp.glsl` the second command has `7u` in place of `15u`. In `Record`, in place
of the blades' draw:

```cpp
    // The two LODs: the same pipeline, two commands the End pass wrote.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_grassPipeline);
    push.segmentCount = 7;
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), &push);
    vkCmdDrawIndirect(commandBuffer, m_commands.buffer, 0, 1, sizeof(shared::DrawIndirectCommand));

    push.segmentCount = 3;
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), &push);
    vkCmdDrawIndirect(commandBuffer, m_commands.buffer, sizeof(shared::DrawIndirectCommand), 1,
                      sizeof(shared::DrawIndirectCommand));
```

On paper vertex 5 is in pair 2, on the right. That is pair 4 of the near blade, at `t` = 1 −
(1 − 4/7)² = 0.82.

**The transfer.** A third counter and a third command, so three entries in both arrays. A
third part of the buffer, whose command has `firstInstance` = `capacity0 + capacity1`. One
question more in the generation pass. A table with the pairs 0 and 7. And a third call, with
`segmentCount` = 1.

</details>

<details>
<summary>Why the steps get shorter towards the tip</summary>

In Chapter 25 the pairs stood at even steps, `i / 7`. `segmentT` puts them at 0, 0.27, 0.49,
0.67, 0.82, 0.92, 0.98 and 1. People who heard the talk about *Ghost of Tsushima* report
that its vertices crowd towards the tip, and the guide follows them.

For the curve of this guide it is not the better choice. It bends equally all along, so the
long first step cuts off the most, and a blade of half a metre with a middling bow misses
its curve by up to 4 mm there. With even steps it would be 1 mm. You will not see these 3
mm. What matters is only that the far blade's pairs are among the near one's. If you want to
try it, let `segmentT` return `s`. The rest stays as it is.

</details>

### Checkpoint 10: half the vertices

Run `GenerateProjects.bat`, because there is a new file to include, and build. The picture
is nearly the same, for half as much work: 1.7 million vertices in place of 3.4. (The view
`Strip` still paints seven equal bands on every blade. From here on they no longer show
where its steps are.)

Now fly forward slowly, at the height of your eyes, and look at the grass 12 m in front of
you. Set **LOD distance** to 4 m to see it better. **What do the blades do as you come
nearer? And why only at this distance?**

<details>
<summary>What you see</summary>

They twitch. A blade that has been three straight pieces is a curve from one frame to the
next. For one with a strong bow the outline jumps by 3 cm. At 4 m that is five pixels. Each
blade jumps for itself, but they all do it at the same distance, so a ring of unrest goes
along with you.

</details>

---

## 6. Hiding the switch

**Predict:** at 12 m the near shape has to become the far one. What could the near blade do
*before* that, so that nothing changes at the switch?

<details>
<summary>Check your answer</summary>

It could turn into the far blade's shape by itself, little by little, on the way there.

</details>

> **Jump:** until now a vertex had one place. From here on it has two: one on the curve, and
> one on the far blade's straight pieces. The distance decides where between the two it is.
> This is called a **geomorph**. Keep in mind where the second place is. The far blade is
> not a coarser curve. It is three straight lines, between points that lie on the curve.
> Every vertex of the near blade belongs to one of these lines, because its `t` lies between
> those of the line's two ends.

![One edge of a blade along t, from the root at 0 to the tip at 1. The high level has eight vertex pairs, 0 to 7, whose steps shrink toward the tip; the low level has four, at the high level's pairs 0, 2, 4 and 7, the pairs both levels share.](images/nested-blade-levels-along-t.svg)

![Side-on, one edge of the blade between the shared pairs 2 and 4. At morph = 0, pair 3 sits on the curve, which bulges away from the straight segment. At morph = 1 it sits on the straight segment from 2 to 4, at the same fraction of the way from 2 to 4.](images/pair-three-slides-onto-the-low-level.svg)

**Work it out:** now the rule of section 5 is good for something. What would happen if the
far blade had its pairs at 0, ⅓, ⅔ and 1?

<details>
<summary>Check your answer</summary>

The far blade has a kink at each of its pairs. The near one can only have a kink where it
has a vertex, and at ⅓ it has none. So however far you move its vertices, it would never
look like the far one, and you would still see the switch.

</details>

How far a blade is on its way, `morph`, is 0 up to 8 m, and 1 at 12 m. In between it should
begin and end gently. That is `smoothstep` from Chapter 16, section 5: with s as the part of
the way, 3s² − 2s³.

<a id="ch26-slide"></a>

### Attempt CH26-slide: from the curve to the straight line

In `main` of `Grass.vert.glsl`, below `normal`, and only for near blades:

- `morph`, from the distance between the blade's root and the *culling* camera, from
  `grass.lodDistance` and `grass.morphBand`. (Why from this camera?)
- the piece of the far blade to which this vertex belongs: `ta` and `tb`, the `t` of its two ends;
- the point on this piece, as far along as `t` is between `ta` and `tb`;
- `position` moves there, by as much as `morph` says, and `normal` likewise.
- In the view `LOD` a green blade turns yellow as far as it has moved.

On the CPU the parameters get `morphBand`, and the panel a slider, "Morph band (m)", from 0
to 10. The number in the parameters never goes below a millimetre.

**Acceptance:** on paper: how far along its piece is pair 3? And what is `morph` at 9 m, 10
m and 11 m? Then Checkpoint 11.

**Transfer:** why the millimetre?

<details>
<summary>Hint 1: which piece</summary>

The pieces go from pair 0 to 2, from 2 to 4, and from 4 to 7. `LOW_TO_HIGH` has these
numbers. Two comparisons with `highSegment` are enough.

</details>

<details>
<summary>Hint 2: how far along</summary>

`(t - ta) / (tb - ta)`.

</details>

<details>
<summary>Hint 3: the point on the piece</summary>

Its two ends are points of the same edge: `bladeEdge(curve, ta, side)` and
`bladeEdge(curve, tb, side)`. `mix` goes from one to the other in a straight line.

</details>

<details>
<summary>Worked solution: the slide</summary>

```glsl
    // LOD 0 near the switch distance slides its vertices onto LOD 1's straight
    // segments. At morph = 1 the two outlines are the same.
    float morph = 0.0;
    if (!lowLod)
    {
        float distanceToCamera = distance(blade.rootAndFacing.xyz, grass.cullPosition.xyz);
        morph = smoothstep(grass.lodDistance - grass.morphBand, grass.lodDistance, distanceToCamera);

        uint  low = highSegment < LOW_TO_HIGH[1] ? 0u : (highSegment < LOW_TO_HIGH[2] ? 1u : 2u);
        float ta  = segmentT(LOW_TO_HIGH[low]);
        float tb  = segmentT(LOW_TO_HIGH[low + 1u]);
        float f   = (t - ta) / (tb - ta);
        vec3  onLowLod   = mix(bladeEdge(curve, ta, side), bladeEdge(curve, tb, side), f);
        vec3  lowLodNormal = normalize(mix(bladeNormal(curve, ta), bladeNormal(curve, tb), f));
        position = mix(position, onLowLod, morph);
        normal   = normalize(mix(normal, lowLodNormal, morph));
    }
```

and further down:

```glsl
        debugColor = lowLod ? vec3(0.1, 0.3, 0.9) : mix(vec3(0.1, 0.8, 0.1), vec3(0.9, 0.8, 0.1), morph);
```

In `WriteFrameBuffers`, below `lodDistance`:

```cpp
        .morphBand     = std::max(m_settings.morphBand, 0.001f),
```

In the panel, below the LOD distance:

```cpp
            debug_panels::sliderFloat("Morph band (m)", &settings.morphBand, 0.0f, 10.0f);
```

The generation pass has chosen the level with the distance from the culling camera. The
slide has to end exactly there. With your own camera the two would no longer fit together as
soon as you freeze culling.

On paper pair 3 is at 0.673, between 0.490 and 0.816. That is 0.56 of the way. `morph` is
0.16 at 9 m, 0.5 at 10 m, and 0.84 at 11 m.

**The transfer.** `smoothstep(a, b, x)` divides by `b - a`. GLSL says nothing about what
comes out if the two are the same.

</details>

### Checkpoint 11: they hold still

Build, and fly forward as before. The blades no longer twitch. In the view `LOD` the green
ones turn yellow on their way out, and then the blue ones begin:

![The grass field in the LOD view, with the two grey stones and the ball. The blades near the camera are green, a band of yellow blades runs across the field where the morph ends, and every blade beyond it is blue.](images/26-lod-view.jpg)

(The picture is from the finished engine. There the blades stand in clumps and throw
shadows of their own, and there is a ball.)

Set **Morph band** to 0. The twitching is back.

---

## 7. Thinning with distance

217,000 of your 230,000 blades are farther away than 12 m.

**Work it out:** on one square metre of ground grow 100 blades. From the height of your eyes
such a square covers 620 pixels when it is 10 m away, and only 5 when it is 50 m away. How
many blades is that for one pixel, in each case?

<details>
<summary>Check your answer</summary>

One blade for six pixels at 10 m. And 20 blades for *one* pixel at 50 m. A pixel shows one
color. A few of these 20 would do for that.

</details>

So the grass can get thinner with the distance. How dense it is gets a number, the
**density**. Up to 10 m it is 1: a blade grows in every cell. From there it falls in a
straight line, to 0.15 at 50 m. Beyond that it is 0.

But *which* blades go? If the shader threw dice for that in every frame, the far grass would
flicker.

<a id="ch26-thinning"></a>

### Attempt CH26-thinning: fewer, but always the same ones

Every blade gets one more number for life, its **cut**, between 0 and 1. It grows as long as
the density at its place is larger than its cut.

- Write it in `GrassGenerate.comp.glsl`, below `root` and above `shape`. The numbers are
  `grass.densityStart`, `grass.maxDistance` and `grass.farDensity`. A blade that does not
  grow returns.
- `distanceToCamera` is needed up here now. Further down its line goes.
- The three sliders are in the fold below.

**Acceptance:** on paper: how dense is the grass at 30 m? And up to which distance does a
blade with a cut of 0.7 grow? On the panel LOD 0 and LOD 1 together have about 104,000
blades.

**Transfer:** within 10 m nothing is thinned out. All the same, the blades at your feet look
different than before. Why?

<details>
<summary>The parameters, and three sliders</summary>

In `WriteFrameBuffers`, below `morphBand`:

```cpp
        .densityStart  = std::min(m_settings.densityStart, m_settings.maxDistance - 0.01f),
        .maxDistance   = m_settings.maxDistance,
        .farDensity    = m_settings.farDensity,
```

(The shader divides by the difference of the two distances. So the first one always stays a
centimetre below the second.)

In the panel, in place of "Grass ends (m)":

```cpp
            debug_panels::sliderFloat("Thinning starts (m)", &settings.densityStart, 0.0f, 60.0f);
            debug_panels::sliderFloat("Grass ends (m)", &settings.maxDistance, 5.0f, 120.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
            debug_panels::sliderFloat("Density at the end", &settings.farDensity, 0.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
```

</details>

<details>
<summary>Hint 1: how far out</summary>

First a number from 0 at `densityStart` to 1 at `maxDistance`, which `clamp` keeps between
the two. Then `mix` makes the density of it.

</details>

<details>
<summary>Hint 2: a number for life</summary>

`randomFloat(state)`. The stream begins with the cell, so it is the same in every frame.

</details>

<details>
<summary>Hint 3: beyond the end</summary>

There `clamp` would keep the density at 0.15 for ever. It needs a case of its own.

</details>

<details>
<summary>Worked solution: a cut for each blade</summary>

```glsl
    // Thinning: each blade draws its own cut once, and grows while the density
    // where it stands is above it.
    float distanceToCamera = distance(root, grass.cullPosition.xyz);
    float along   = clamp((distanceToCamera - grass.densityStart) / (grass.maxDistance - grass.densityStart), 0.0, 1.0);
    float density = distanceToCamera > grass.maxDistance ? 0.0 : mix(1.0, grass.farDensity, along);
    float cut     = randomFloat(state);
    if (cut >= density) { return; }
```

On paper it is half way from 10 to 50 m, so the density is half way from 1 to 0.15: 0.575.
It falls by 0.85 on 40 m. For the first 0.3 it needs 14 m, so the blade with the cut 0.7
grows up to 24 m.

**The transfer.** The cut is one more number out of the same stream, and it is taken
*before* the shape. So everything behind it gets the next number: what has been the height
is the cut now. It is another meadow, but again always the same one.

</details>

### They still pop

Build, and fly forward with your eyes on the grass 20 to 30 m away. Every blade is there
from one frame to the next, at its full height, as soon as you are near enough.

**Work it out:** the shader knows by how much the density is above the cut. How can a blade
come gently with that?

<details>
<summary>Let it grow</summary>

Just above its cut it is still small. Over the next 0.08 of density it grows to its full
size. Below the line that compares `cut` with `density`:

```glsl
    float grow    = clamp((density - cut) / grass.fadeBand, 0.0, 1.0);
```

and below `shape`:

```glsl
    shape.xy *= grow;
```

The 0.08 come from the panel, too. In `WriteFrameBuffers`, below `farDensity`, and as the
slider below "Density at the end":

```cpp
        .fadeBand      = m_settings.fadeBand,
```

```cpp
            debug_panels::sliderFloat("Fade band", &settings.fadeBand, 0.001f, 0.5f);
```

On the way out the blade with the cut 0.7 begins to shrink at 20.4 m, and is gone at 24.1 m.

The density never gets above 1. So a blade with a cut above 0.92 never gets to its full
size, not even at your feet. These are 8 of 100. A real meadow has small blades, too.

</details>

### Checkpoint 12: a field that gets thinner

Build. The panel says about 12,400 for LOD 0 and 91,600 for LOD 1. That is 0.8 million
vertices, a quarter of what it was in section 4. The meadow still goes on to its end.

- Fly forward. No blade pops, except at the very end. Freeze culling and rise: the wedge is
  round at its far end now, and gets thinner on the way there.
- Pull "Density at the end" up to 1. Then you see what has been saved, and where the grass ends.
- Set "Grass ends" to 15 m, and fly slowly. **At the end blades still come out of nothing,
  at full height. Which ones, and what would help?**

<details>
<summary>Check your answer</summary>

At the end the density falls from 0.15 to 0 at one blow. A blade with a cut below 0.07 is
more than 0.08 above it until then, so it has not begun to shrink. These are 7 of 100.

With "Density at the end" at 0 every blade is gone before the end. You can also make the
fade band as large as the density at the end, 0.15. But then 15 of 100 blades stay too small
near you, as well. At 50 m such a blade is 6 pixels high and half a pixel wide, so the guide
leaves it as it is. Chapter 27, section 6 gives the ground behind it the grass's color.

</details>

Set the panel back: density 0.15, grass ends at 50.

---

## 8. Budgets you can see

How much grass there is, you can read off. What it costs, you cannot. `GpuTimestamps` can
tell you (Chapter 24, section 9).

**Work it out:** you want three times: for the three compute passes, for the near blades,
and for the far ones. Five looks at the clock are enough. Where do they stand? And where
does the class get its reset?

<details>
<summary>Check your answer</summary>

| Number | Where |
| --- | --- |
| 0 | as the first line of `RecordGeneration` |
| 1 | behind the dispatch of end, before the fourth barrier |
| 2 | behind the ground's draw |
| 3 | behind the near blades' draw |
| 4 | behind the far blades' draw |

The reset must stand outside of a scene pass, and before the first look: right above the
call of `RecordGeneration`.

</details>

**Write it.** A member `m_timestamps`, `TIMESTAMP_COUNT` of 5, `Initialize` after
`CreatePipelines`, `Shutdown` in `Teardown`, and three times in `GrassStatistics`, in
milliseconds. `ReadStatistics` reads them together with the counters.

<details>
<summary>Five looks at the clock</summary>

In `GrassDemo.h`, which includes `PillowFort/VulkanGraphics/GpuTimestamps.h`: in `GrassStatistics`

```cpp
    double   generateMs   = 0.0;
    double   lod0Ms       = 0.0;
    double   lod1Ms       = 0.0;
```

and in the class

```cpp
    static constexpr uint32_t TIMESTAMP_COUNT      = 5;   // per frame in flight (section 8)
```

```cpp
    vulkan_graphics::GpuTimestamps   m_timestamps;   // Chapter 24's class, TIMESTAMP_COUNT a frame
```

In `Setup`, below `CreatePipelines`:

```cpp
    if (auto result = m_timestamps.Initialize(m_context.vulkan, TIMESTAMP_COUNT); !result)
    {
        return result;   // Chapter 26 section 8: Chapter 24's GpuTimestamps
    }
```

In `RecordGeneration`, as the first line, and behind the dispatch of end:

```cpp
    m_timestamps.Write(commandBuffer, frameIndex, 0);
```

```cpp
    m_timestamps.Write(commandBuffer, frameIndex, 1);
```

In `Record`, above the call of `RecordGeneration`:

```cpp
    m_timestamps.Reset(commandBuffer, frameIndex);
```

and behind the three draws:

```cpp
    m_timestamps.Write(commandBuffer, frameIndex, 2);   // behind the ground's vkCmdDraw
    m_timestamps.Write(commandBuffer, frameIndex, 3);   // behind the first vkCmdDrawIndirect
    m_timestamps.Write(commandBuffer, frameIndex, 4);   // behind the second one
```

`ReadStatistics`, whole:

```cpp
// What this slot's previous frame produced and cost. Record calls it first: the
// fence for this slot has been waited, so both are final, and nothing stalls.
void GrassDemo::ReadStatistics(uint32_t frameIndex)
{
    if (!m_readbackPending[frameIndex]) { return; }
    GrassCounters counters{};
    if (auto result = readBuffer(m_context.vulkan, m_readback[frameIndex], &counters, sizeof(counters)); !result)
    {
        Log::error(result.message());
        return;   // keep the last valid statistics; do not publish a failed read
    }
    m_readbackPending[frameIndex] = false;

    m_statistics.tiles       = m_tileCounts[frameIndex];
    m_statistics.candidates  = m_candidateCounts[frameIndex];
    m_statistics.lodCount[0] = counters.lodCount[0];
    m_statistics.lodCount[1] = counters.lodCount[1];
    if (m_timestamps.Read(frameIndex))   // false on a device without timestamps: the last numbers stand
    {
        m_statistics.generateMs = m_timestamps.Milliseconds(0, 1);
        m_statistics.lod0Ms     = m_timestamps.Milliseconds(2, 3);
        m_statistics.lod1Ms     = m_timestamps.Milliseconds(3, 4);
    }
}
```

In the panel, below the red line:

```cpp
        ImGui::Text("Generate %.3f ms, LOD 0 %.3f ms, LOD 1 %.3f ms",
                    statistics.generateMs, statistics.lod0Ms, statistics.lod1Ms);
```

In `Teardown`, below `m_sky.Shutdown()`:

```cpp
    m_timestamps.Shutdown();
```

</details>

All of these numbers, the counts and the times, come from the past. When the CPU draws the
panel, the graphics card has not even begun with this frame. The numbers that a slot brings
back are those of the last frame that used it, two frames ago. They are ready, because
`drawFrame` has waited for that frame before it let this one begin. So the CPU never waits
for them. `Update` draws the panel before `Record` reads them, so there they are three
frames old. On a panel nobody notices that.

<a id="grass-generation-field-checkpoint"></a>

### Checkpoint 13: what it costs

Build in Release, and look at the three times. What they are depends on your graphics card.
How they change does not. **Predict** each of these before you try it:

1. At which number of blades per tile side does the red line come? Both counts grow with the
   square of the slider. Take the two counts that you see at 40, and the two capacities.
2. You freeze culling and turn round, so that no grass is in the picture. Which of the three
   times go to 0?
3. You pull "LOD distance" from 12 to 40 m. Which time goes up, and which down?

<details>
<summary>Check your answers</summary>

1. LOD 1 has 91,600 of 600,000. That is 6.6 times as much, and the root of it is 2.56. So it
   comes at about 103, long before LOD 0, which has room for 16 times as many and gets there
   at about 160.
2. None. The culling camera has not moved, so the same blades are made. And their vertices
   are worked out as before, and then thrown away, because they lie outside of the picture.
   Only the pixels are saved. This is what culling is good for: the difference between these
   times and those with nothing in view at all. (Look into the sky without the frozen
   camera.)
3. LOD 0 goes up and LOD 1 down. The same blades are only in the other list, but there each
   has 15 vertices in place of 7.

</details>

Part 1 is complete here, and Chapter 27 goes on from it. Part 2 is an addition to this
meadow. Do it now, or not at all: Chapter 27 changes `Resize`, the ball around a blade and
the line with the facing, and after that Part 2 no longer fits.

---

## If something goes wrong

- **No grass, and no message.** Look at the panel. If there are no tiles, the frustum is
  wrong: it is `projection * view`, in this order. If there are tiles and no blades, look at
  begin and generate. If there are blades and none are drawn, look at end, at the fourth
  barrier, and at the usage of `m_commands`.
- **Only near grass, or the far grass is a copy of the near one.** The second command needs
  `firstInstance` = `capacity0`.
- **The meadow changes when you move.** Something is in the seed that does not belong to the
  place: a number that begins with `gl_`, or the tile's place in the list.
- **It flickers in patches.** The panel is red, or the fourth barrier is missing.
- **The blades twitch at the LOD distance.** The slide goes to the wrong place. The far
  blade's pairs are 0, 2, 4 and 7 of the near one.
- **Blades are missing at the edge of the picture while you turn.** The box or the ball is
  too small.

---

## Exit check

Run `SandboxGame --demo Grass` in Debug, with validation on. [What every exit check takes
for granted](../VulkanTutorial.md#conventions-every-chapter-uses) is in the index.

- [ ] Fly 100 m away and come back. The same blades stand in the same places.
- [ ] With culling frozen the wedge has straight sides and a round end.
- [ ] The outer loop in `CollectTiles` runs backwards, and the meadow is the same.
- [ ] At 110 blades per tile side LOD 1 is over its capacity, and LOD 0 is not. The program
      goes on. Back at 40 the red line is gone.
- [ ] In the view `LOD` the yellow band lies just inside of the blue. No blade twitches there.
- [ ] Without the fourth barrier the layer reports `SYNC-HAZARD-READ-AFTER-WRITE` at
      `vkCmdDrawIndirect`. With it there is no message.

---

## Sources

What each idea comes from: [Concept sources](ConceptSources.md#compute-vegetation-and-water).

- Eric Wohllaib, "Procedural Grass in *Ghost of Tsushima*", GDC 2021, with the written
  accounts of it that Chapter 25 lists. Its table, "Where each technique comes from", says
  what is the game's and what is this guide's.
- Klemens Jahrmann and Michael Wimmer, "Responsive Real-Time Grass Rendering for General 3D
  Scenes", I3D 2017: blades left out in compute because of the view, the distance and the
  direction they face. Section 3 says why the last is not done here.
- Ulrich Haar and Sebastian Aaltonen, "GPU-Driven Rendering Pipelines", SIGGRAPH 2015:
  compute shaders that leave things out, lists without gaps, and indirect draws. It is also
  the source of Part 2, with last frame's depth.
- Graham Wihlidal, "Optimizing the Graphics Pipeline with Compute", GDC 2016: the same
  subject, with the depth pyramid.
- Mithzzx, *Project-GrassFlow* (GitHub): an open program with a list for each level of detail.

---

## Appendix: complete listings

What has grown in many places, whole, as Part 1 leaves it.

<details>
<summary><code>GrassGenerate.comp.glsl</code></summary>

```glsl
// Shaders/Grass/GrassGenerate.comp.glsl - place, cull, and append every candidate blade (Chapter 26).
#version 450
#extension GL_GOOGLE_include_directive : require

#include "Random.glsl"
#include "GrassTypes.h"
#include "GrassCompute.glsl"
#include "Terrain.glsl"

layout(local_size_x = 64) in;

// A sphere is outside when it is wholly behind any one of the six planes.
bool sphereInFrustum(vec3 center, float radius)
{
    for (int i = 0; i < 6; ++i)
    {
        vec4 plane = grass.frustumPlanes[i];
        if (dot(plane.xyz, center) + plane.w < -radius) { return false; }
    }
    return true;
}

void main()
{
    // x: which candidate in the tile; y: which tile.
    uint perSide   = grass.bladesPerSide;
    uint candidate = gl_GlobalInvocationID.x;
    if (candidate >= perSide * perSide) { return; }
    GrassTile tile = tiles[gl_WorkGroupID.y];

    // The cell's WORLD coordinates name the blade, so the same blade grows in the
    // same place whichever tile list, frame, or invocation produced it.
    ivec2 cell  = ivec2(tile.x, tile.z) * int(perSide) + ivec2(candidate % perSide, candidate / perSide);
    uint  state = pcgHash(uint(cell.x) ^ pcgHash(uint(cell.y)));

    float spacing = grass.tileSize / float(perSide);
    vec2  xz      = (vec2(cell) + vec2(randomFloat(state), randomFloat(state))) * spacing;
    vec3  root    = vec3(xz.x, terrainHeight(xz, grass.terrainShape), xz.y);

    // Thinning: each blade draws its own cut once, and grows while the density
    // where it stands is above it. Just above the cut it shrinks instead of popping.
    float distanceToCamera = distance(root, grass.cullPosition.xyz);
    float along   = clamp((distanceToCamera - grass.densityStart) / (grass.maxDistance - grass.densityStart), 0.0, 1.0);
    float density = distanceToCamera > grass.maxDistance ? 0.0 : mix(1.0, grass.farDensity, along);
    float cut     = randomFloat(state);
    if (cut >= density) { return; }
    float grow    = clamp((density - cut) / grass.fadeBand, 0.0, 1.0);

    vec4 shape = mix(grass.shapeMin, grass.shapeMax,
                     vec4(randomFloat(state), randomFloat(state), randomFloat(state), randomFloat(state)));
    shape.xy *= grow;

    // Every point of the blade is within its height of the root, and its edges
    // within half its width more.
    if (!sphereInFrustum(root, shape.x + shape.y)) { return; }

    GrassBlade blade;
    blade.rootAndFacing = vec4(root, randomFloat(state) * 6.2831853);
    blade.shape         = shape;

    // Append to the LOD's region. Check-and-skip: the count may run past the
    // capacity, the write may not (Chapter 21).
    uint lod      = distanceToCamera < grass.lodDistance ? 0u : 1u;
    uint capacity = lod == 0u ? grass.capacity0 : grass.capacity1;
    uint slot     = atomicAdd(counters.lodCount[lod], 1u);
    if (slot < capacity)
    {
        blades[(lod == 0u ? 0u : grass.capacity0) + slot] = blade;
    }
}
```

</details>

<details>
<summary><code>GrassDemo::Record</code></summary>

```cpp
InitializationResult GrassDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    const uint32_t        frameIndex    = frame.frameIndex;

    ReadStatistics(frameIndex);

    const VkExtent2D extent    = frame.targets.extent;
    const float     aspect     = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    const glm::mat4 view       = scene::viewMatrix(m_cameraTransform.Matrix());
    const glm::mat4 projection = m_camera.Projection(aspect);

    // The culling camera is the real one, unless the panel froze it where it was.
    if (!m_settings.freezeCulling)
    {
        m_frozenViewProjection = projection * view;
        m_frozenPosition       = m_cameraTransform.translation;
    }
    const scene::Frustum cullFrustum = scene::frustumFromViewProjection(m_frozenViewProjection);

    uint32_t tileCount = 0;
    if (auto result = CollectTiles(frameIndex, cullFrustum, m_frozenPosition, tileCount); !result) { return result; }
    m_skyLightsScene = vulkan_graphics::skyLightsScene(frame.sky);   // Chapter 25 section 8: for WriteFrameBuffers
    if (auto result = WriteFrameBuffers(frameIndex, view, projection, cullFrustum, m_frozenPosition); !result) { return result; }

    // Compute first, outside any rendering scope (Chapter 20 section 1).
    m_timestamps.Reset(commandBuffer, frameIndex);
    RecordGeneration(commandBuffer, frameIndex, tileCount);
    m_tileCounts[frameIndex]      = tileCount;
    m_candidateCounts[frameIndex] = tileCount * static_cast<uint32_t>(m_settings.bladesPerSide * m_settings.bladesPerSide);
    m_readbackPending[frameIndex] = true;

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

    m_sceneRenderer.RecordDraws(commandBuffer, frameIndex);

    m_sceneRenderer.BindFrameSet(commandBuffer, m_pipelineLayout, frameIndex);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipelineLayout,
                            1, 1, &m_grassSets[frameIndex], 0, nullptr);

    // The ground follows the culling camera, snapped to whole cells so it does not swim. Half the
    // count is held in float, before the cast, so a typed number sizes the draw only up to the bound.
    constexpr float MAX_HALF_CELLS = 512.0f;   // 1024 cells a side: at most 6.3e6 vertices
    const float halfCells = std::ceil((m_settings.maxDistance + BladeReach() + TERRAIN_CELL) / TERRAIN_CELL);
    const uint32_t terrainCells = std::max(TERRAIN_MIN_CELLS,
        2u * static_cast<uint32_t>(halfCells > 0.0f ? std::min(halfCells, MAX_HALF_CELLS) : 0.0f));
    const float groundSide = TERRAIN_CELL * static_cast<float>(terrainCells);
    const float cornerX    = std::floor(m_frozenPosition.x / TERRAIN_CELL) * TERRAIN_CELL - 0.5f * groundSide;
    const float cornerZ    = std::floor(m_frozenPosition.z / TERRAIN_CELL) * TERRAIN_CELL - 0.5f * groundSide;
    GrassPush push{ .terrainGrid = { cornerX, cornerZ, TERRAIN_CELL, static_cast<float>(terrainCells) } };
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), &push);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_terrainPipeline);
    vkCmdDraw(commandBuffer, 6 * terrainCells * terrainCells, 1, 0, 0);
    m_timestamps.Write(commandBuffer, frameIndex, 2);

    // The two LODs: the same pipeline, two commands the End pass wrote.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_grassPipeline);
    push.segmentCount = 7;
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), &push);
    vkCmdDrawIndirect(commandBuffer, m_commands.buffer, 0, 1, sizeof(shared::DrawIndirectCommand));
    m_timestamps.Write(commandBuffer, frameIndex, 3);

    push.segmentCount = 3;
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), &push);
    vkCmdDrawIndirect(commandBuffer, m_commands.buffer, sizeof(shared::DrawIndirectCommand), 1,
                      sizeof(shared::DrawIndirectCommand));
    m_timestamps.Write(commandBuffer, frameIndex, 4);

    m_sky.Draw(commandBuffer, view, projection);   // Chapter 23: after the ground, the stones, and the blades
    endScenePass(commandBuffer);
    handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

</details>

<details>
<summary><code>GrassDemo::Teardown</code></summary>

```cpp
void GrassDemo::Teardown()
{
    const VkDevice device = m_context.vulkan.device;
    m_sky.Shutdown();                                              // Chapter 23
    m_timestamps.Shutdown();
    vkDestroyPipeline(device, m_endPipeline, nullptr);
    vkDestroyPipeline(device, m_generatePipeline, nullptr);
    vkDestroyPipeline(device, m_beginPipeline, nullptr);
    vkDestroyPipeline(device, m_grassPipeline, nullptr);
    vkDestroyPipeline(device, m_terrainPipeline, nullptr);
    vkDestroyPipelineLayout(device, m_pipelineLayout, nullptr);
    vkDestroyDescriptorPool(device, m_descriptorPool, nullptr);   // frees the sets
    vkDestroyDescriptorSetLayout(device, m_grassSetLayout, nullptr);
    m_endPipeline      = VK_NULL_HANDLE;
    m_generatePipeline = VK_NULL_HANDLE;
    m_beginPipeline    = VK_NULL_HANDLE;
    m_grassPipeline    = VK_NULL_HANDLE;
    m_terrainPipeline  = VK_NULL_HANDLE;
    m_pipelineLayout   = VK_NULL_HANDLE;
    m_descriptorPool   = VK_NULL_HANDLE;
    m_grassSetLayout   = VK_NULL_HANDLE;
    m_grassSets        = {};

    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        destroyBuffer(m_context.vulkan, m_readback[i]);
        destroyBuffer(m_context.vulkan, m_tileBuffers[i]);
        destroyBuffer(m_context.vulkan, m_parameterBuffers[i]);
    }
    destroyBuffer(m_context.vulkan, m_commands);
    destroyBuffer(m_context.vulkan, m_counters);
    destroyBuffer(m_context.vulkan, m_blades);

    m_propDraws.clear();
    m_propScene = scene::Scene{};
    m_sceneRenderer.Shutdown();
}
```

</details>

Next in this chapter: [Part 2 — Optional: occlusion culling](GrassOcclusionCulling.md)

Next without Part 2: [27 — Grass III: The Look](27-Grass-Look.md)
