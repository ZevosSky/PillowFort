# Renderer convergence

> **The finished program** has the prepared exercises and the tests that this page names. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).
> What you type goes into yours.

**Renderer convergence's pages:** **1. Steps 1 to 3** · [2. Step 4 (optional) — One
transform for both seas](RendererConvergenceOneFftOwner.md).

**Goal:** you tidy up three things in your engine before it grows further. The bushes lie on
the graphics card twice. Each of the four shadow maps draws all the trees around you. And a
failed frame could tell you more than it does. In between, the haze of your island moves
into the engine.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, step 1 | The bushes, drawn out of the renderer's own buffers | The same picture, with one copy less |
| 2, step 2 | One word, and it is the wrong one | A wood, and something is not right in it |
| 3, step 2 | Two functions that leave out what a map does not need | Five things in `main`, and which of them are left |
| 4, step 2 | A list for each shadow map | Four numbers in the panel, and less work |
| 5, step 2 | Near and far, said in one file | 30 km, stored and read back, in both ways |
| 6, step 2 | One word at each of its places, on the island and in the sky | Two pictures, and one of them is wrong on purpose |
| 7, the haze | Haze as a part of the engine | The USD viewer in fog |
| 8, step 3 | A reason for every failure | A frame that fails on purpose |

**Form:** typed problems with tests on the CPU; one prepared pair. You type it into your own
program, as it is after Chapter 39. Two of the checks are a few lines at the start of
`main`, and need no picture.

**Read after** [Chapter 39's plant exit check](PlantsWhatTheyCost.md#exit-check). Steps 1 to 3 come before Chapter 40. Step
4 has a page of its own, and needs Chapters 29 and 30.

**ROADMAP:** step 21+: the engine below the `Horizon` demo is put in order.

**Module:**

- `pf::vulkan_graphics`: `SceneRenderer`, `ShadowMaps`, `SceneTargets`, `Sky`,
  `Clouds` and `VulkanRenderer` change. `Visibility.h` and `DepthConvention.h` are new.
- `pf::demos`: `Horizon`, and in it `Understory`. No new plant grows here.

**Math:** a box and a plane, and a distance out of a depth (step 2); how haze fades (after step 2).

**Prerequisites:** Chapter 39, up and running. And from the chapters before:

- Step 1: one vertex buffer for all meshes, and indirect draws (Chapter 19, sections [4](19-Instancing-And-Indirect.md#4-one-vertex-buffer-for-every-mesh)
  and [6](19-Instancing-And-Indirect.md#6-indirect-draws)); the understory, planted and drawn by the graphics card (Chapter 39, sections
  [9](PlantsUnderstory.md#9-planted-by-the-gpu) and [10](PlantsUnderstory.md#10-drawn-from-the-counts)).
- Step 2: a box against the planes of a view ([Chapter 12, section 10](12-Scene-Graph.md#10-culling-on-the-cpu)); shadow maps for
  near and far ([Chapter 17, section 11](17-Shadows.md#11-cascaded-shadow-maps)); depth that runs backwards ([Chapter 35,
  section 6](35-Seeing-Far.md#6-reversed-depth-in-the-frame)); which of four depths is kept ([Chapter 18, section 3](18-Anti-Aliasing.md#3-what-the-gpu-offers)); a sky behind
  everything ([Chapter 23, section 7](23-The-Sky.md#7-behind-everything-update-and-draw)).
- The haze: [Chapter 36's section 11](TerrainAnIsland.md#11-haze-and-the-skirt), [Chapter 37, section 2](37-Objects-At-A-Distance.md#2-a-scene-of-the-demos-own), and the index's
  [`FrameData`, whole](../VulkanTutorial.md#framedata-whole).
- Step 3: a frame in order ([Chapter 4, section 4](04-Commands-And-Synchronization.md#4-the-frame-in-order)).

> **Jump:** since Chapter 35 you have changed one demo, and now and then a small thing
> around it. Here you change what *all* demos stand on. So ask two things at every step: who
> relies on what I am changing? And is their picture still the same?

<details>
<summary>Which files change</summary>

```text
Source/PillowFort/VulkanGraphics/
  SceneRenderer.h, .cpp       lends its meshes; a list for each map; the depth   steps 1, 2, 3
  Visibility.h                what a map does not need, new                      step 2
  ShadowMaps.h, .cpp          a check box, and its matrices to look at           step 2
  DepthConvention.h           near and far, new                                  step 2
  SceneTargets.h, .cpp        clears to the far end, wherever it is              step 2
  Sky.h, .cpp, Clouds.cpp     stand at the far end, wherever it is               step 2
  VulkanRenderer.h, .cpp      how depth is resolved; why a frame failed          steps 2, 3
Source/PillowFort/Demos/Horizon/
  Understory.h, .cpp          borrows the renderer's meshes                      step 1
  HorizonDemo.cpp             says in four calls which way its depth runs        all of them
Shaders/
  Sky/Sky.vert.glsl                                                              step 2
  Include/DistanceHaze.glsl   the haze, new                                      the haze
  Include/SharedShaderTypes.h, Horizon/HorizonShading.glsl, Scene/Mesh.frag.glsl the haze
```

</details>

---

<a id="convergence-geometry"></a>

### Step 1 — One owner for the meshes

Start Horizon, and click on **Wood**. Flowers and bushes stand below you, and ferns farther
away. **Work it out:** where on the graphics card are their meshes? Search your program for
the two places.

<details>
<summary>Check your answer</summary>

`HorizonDemo::RegisterProps` hands *every* mesh of the props' scene to
`SceneRenderer::AddMesh`, and the plants are among them. And `Understory::CopyMeshes` puts
the same three plants into two small buffers of its own. That was all right for Chapter 39,
whose section 9 was about something else.

</details>

How much is it? Put this at the end of `CopyMeshes`, above its last `return`:

```cpp
    // For now: how much of this is on the graphics card a second time?
    Log::info(std::format("Understory: {} vertices and {} indices of its own, {} KB.", m_vertexData.size(), m_indexData.size(),
                          (m_vertexData.size() * sizeof(scene::Vertex) + m_indexData.size() * sizeof(uint32_t)) / 1024).c_str());
```

**Predict** the size before you run it. A vertex has 48 bytes, an index 4. The largest of
the three is the bush, with 1,674 triangles from close by and 780 from further away.

<details>
<summary>What it prints</summary>

```text
[INFO] Understory: 4296 vertices and 7824 indices of its own, 231 KB.
```

That is little. But the copy brings its own code along: some twenty lines that make two
buffers, fill them, and clear them away. `SceneRenderer` has such lines already, and they
can do more. They wait for the graphics card, and they can grow. What is there only once has
to be right only once.

</details>

So the meshes get *one* owner, the scene renderer. Whoever wants to draw them borrows them.

**Work it out:** to draw a bush you need the vertex buffer, the index buffer, and out of the
bush's `MeshRange` its `firstIndex` and its `vertexOffset`. When a mesh no longer fits, the
renderer makes larger buffers (`GrowGeometry`, Chapter 19, section 4). Look at what it does.
Which of the four may you keep for good, and which must you ask for again?

<details>
<summary>Check your answer</summary>

The two numbers may be kept. `GrowGeometry` copies the old buffers to the beginning of the
new ones, so every mesh is at the same place as before.

The two buffers may not. They are others afterwards, and the old ones are destroyed. Whoever
has kept them draws from memory that is gone.

</details>

<a id="ch39-convergence-geometry-owner"></a>

### Attempt CH39-convergence-geometry-owner: draw out of somebody else's buffers

`SceneRenderer` gets two public functions:

```cpp
const MeshRange* GeometryRange(uint32_t mesh) const;      // nullptr if there is no such mesh
void BindGeometry(VkCommandBuffer commandBuffer) const;   // both buffers, as they are at this moment
```

- `RecordBatches` binds these two buffers already. Let it call `BindGeometry`.
- `Understory` gets the renderer in `Initialize`, keeps a pointer to it, and gives up its
  copy: two vectors, two buffers, and all that fills them or clears them away.
- `CopyMeshes` becomes `BuildMeshCommands`. It copies nothing. It only writes the commands
  to start from, with the numbers out of the ranges. A mesh that the renderer does not know
  is a failure, with a sentence.
- `Draw` binds the meshes through the renderer, and its own instances as before.
- Which of the two has to live longer? Look whether `HorizonDemo::Teardown` does it right.

**Acceptance:** Checkpoint 1.

**Transfer:** you could keep the pointer that `GeometryRange` returns, and read the two
numbers in `Draw`. What is wrong with that?

<details>
<summary>Hint 1: the numbers go in once, the buffers are bound every time</summary>

A command has room for `firstIndex` and `vertexOffset`. Write them there once, in
`BuildMeshCommands`. The buffers are nowhere in a command. They are bound in `Draw`, in
every frame anew.

</details>

<details>
<summary>Hint 2: where a part of a mesh begins</summary>

A submesh counts from the beginning of its mesh, and the mesh from the beginning of the
buffer: `range->firstIndex + submesh.firstIndex`. The indices themselves count from the
first vertex of the mesh, so `vertexOffset` is the one of the range.

</details>

<details>
<summary>Hint 3: let the compiler find it</summary>

Take `m_vertexData`, `m_indexData`, `m_vertices` and `m_indices` out of the header. Every
line that needed them is an error now, and each of them has to go.

</details>

<details>
<summary>Worked solution: two functions, and what is left of <code>Understory</code></summary>

In `SceneRenderer.h`, public:

```cpp
const MeshRange* GeometryRange(uint32_t mesh) const
{
    return mesh < m_meshRanges.size() ? &m_meshRanges[mesh] : nullptr;
}
void BindGeometry(VkCommandBuffer commandBuffer) const;
```

In `SceneRenderer.cpp`, above `RecordBatches`:

```cpp
void SceneRenderer::BindGeometry(VkCommandBuffer commandBuffer) const
{
    const VkDeviceSize zero = 0;
    vkCmdBindVertexBuffers(commandBuffer, 0, 1, &m_vertices.buffer, &zero);
    vkCmdBindIndexBuffer(commandBuffer, m_indices.buffer, 0, VK_INDEX_TYPE_UINT32);
}
```

In `RecordBatches` the line with `zero` and the two that bind become `BindGeometry(commandBuffer);`.

In `Understory.h`:

```cpp
// Above the first namespace of the file:
namespace pf::vulkan_graphics { class SceneRenderer; }

// Initialize gets one parameter more:
    InitializationResult Initialize(const vulkan_graphics::VulkanContext& context, VkPipelineCache pipelineCache,
                                    const Props& props, const vulkan_graphics::SceneRenderer& renderer,
                                    VkDescriptorSetLayout frameSetLayout,
                                    VkDescriptorSetLayout islandSetLayout);

// In place of CopyMeshes:
    InitializationResult BuildMeshCommands(const Props& props);

// In place of m_vertexData, m_indexData, m_vertices and m_indices:
    const vulkan_graphics::SceneRenderer* m_renderer = nullptr;   // not ours: the demo owns it
```

`Understory.cpp` includes `"PillowFort/VulkanGraphics/SceneRenderer.h"`:

```cpp
InitializationResult Understory::Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                            const Props& props, const SceneRenderer& renderer,
                                            VkDescriptorSetLayout frameSetLayout,
                                            VkDescriptorSetLayout islandSetLayout)
{
    m_context       = context;
    m_pipelineCache = pipelineCache;
    m_renderer      = &renderer;
    if (auto result = BuildMeshCommands(props); !result) { return result; }
    if (auto result = CreateBuffers(); !result)   { return result; }
    return CreatePass(frameSetLayout, islandSetLayout);
}
```

`CopyMeshes` is called `BuildMeshCommands`, and its loop over the two levels is this one:

```cpp
        for (uint32_t level = 0; level < 2; ++level)
        {
            const scene::MeshData& data        = world.GetMesh(meshes[level]).data;
            const MeshRange* range = m_renderer->GeometryRange(meshes[level]);
            if (range == nullptr || range->submeshes.size() != data.submeshes.size())
            {
                return InitializationResult::failure("The understory's geometry was not registered with the renderer.");
            }
            for (const scene::Submesh& submesh : range->submeshes)
            {
                m_template.commands[command] = {
                    .indexCount    = submesh.indexCount,
                    .instanceCount = 0,
                    .firstIndex    = range->firstIndex + submesh.firstIndex,
                    .vertexOffset  = range->vertexOffset,
                    .firstInstance = (2 * kind + level) * UNDERSTORY_MAX_CELLS * UNDERSTORY_MAX_CELLS,
                };
                m_materials[command] = submesh.materialIndex;   // the scene's, which RegisterProps kept
                ++command;
            }
        }
```

```cpp
InitializationResult Understory::CreateBuffers()
{
    const VkDeviceSize instanceBytes = 2 * UNDERSTORY_KINDS * UNDERSTORY_MAX_CELLS * UNDERSTORY_MAX_CELLS * sizeof(PlantInstance);
    m_instances = createBuffer(m_context, instanceBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, false);
    m_commands  = createBuffer(m_context, sizeof(UnderstoryCommands),
                               VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT
                               | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, false);
    bool ok = m_instances.buffer != VK_NULL_HANDLE && m_commands.buffer != VK_NULL_HANDLE;
    for (uint32_t frame = 0; frame < FRAMES_IN_FLIGHT; ++frame)
    {
        m_params[frame]   = createBuffer(m_context, sizeof(UnderstoryParams), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
        m_readback[frame] = createReadbackBuffer(m_context, sizeof(UnderstoryCommands));
        ok = ok && m_params[frame].buffer != VK_NULL_HANDLE && m_params[frame].mapped != nullptr
             && m_readback[frame].buffer != VK_NULL_HANDLE && m_readback[frame].mapped != nullptr;
    }
    if (!ok)
    {
        return InitializationResult::failure("Creating the understory's buffers failed.");
    }
    return InitializationResult::success();
}
```

```cpp
void Understory::Draw(VkCommandBuffer commandBuffer, const std::function<void(VkCommandBuffer, uint32_t)>& bindRun) const
{
    m_renderer->BindGeometry(commandBuffer);
    const VkDeviceSize zero = 0;
    vkCmdBindVertexBuffers(commandBuffer, 1, 1, &m_instances.buffer, &zero);
    for (uint32_t command = 0; command < UNDERSTORY_COMMANDS; ++command)
    {
        bindRun(commandBuffer, m_materials[command]);
        vkCmdDrawIndexedIndirect(commandBuffer, m_commands.buffer, command * sizeof(DrawIndexedIndirectCommand), 1,
                                 sizeof(DrawIndexedIndirectCommand));
    }
}
```

In `Shutdown` six lines go: the two `destroyBuffer` and the two `= {}` of `m_indices` and
`m_vertices`, and the two vectors. One comes, above `m_pipelineCache = VK_NULL_HANDLE;`:
`m_renderer = nullptr;`

And in `HorizonDemo::Setup`:

```cpp
        if (auto result = m_understory.Initialize(m_context.vulkan, m_context.pipelineCache, m_props, m_sceneRenderer,
                                                  m_sceneRenderer.FrameSetLayout(), m_terrain.IslandSetLayout());
            !result)
```

The renderer has to live longer, and it does: `Teardown` shuts the understory down first.

Put the comments right as well. Four of them still speak of a copy: in `Understory.h` above
`Initialize` and above the members, in `Understory.cpp` above `BuildMeshCommands`, and in
`HorizonDemo::Setup` above the call.

**The transfer.** The ranges stand in a `std::vector`. When somebody adds a mesh, the vector
may move them all to a larger place, and your pointer leads to the old one. So ask, copy the
numbers, and forget the pointer. `BuildMeshCommands` does that with `range`.

</details>

### Checkpoint 1: the same bushes

Build, start Horizon, and click on **Wood**. Then open **Plants**, and click on **Forest
floor**, where the ferns are near. Both look as before, and the line about the copy is gone,
because there is none. If a fern looks like a bush, or like a heap of splinters, one of the
two numbers is wrong.

**Work it out:** take `BindGeometry` out of `Understory::Draw` for one run. What do you see?
Do you need the line at all?

<details>
<summary>Check your answer</summary>

You see the same picture. `RecordBatches` has bound the same two buffers shortly before, for
the trees and for their shadows. What is bound stays bound, until somebody binds something
else.

But that is luck. Switch the shadows off, and look to where no tree and no house stands.
Then `RecordBatches` has nothing to draw, and binds nothing. The bushes are drawn without an
index buffer, and the validation layer says so. Each draw has to bring along what it needs.

</details>

Put the line back.

If you want to know what a field of plants costs, and what it does not, read [Foliage
batches](FoliageBatches.md) now. It follows two plants through the commands that `BuildMeshCommands` makes.
Chapter 40 does not need it.

---

<a id="convergence-visibility-depth"></a>

### Step 2 — A list for each shadow map, and one word for the depth

Look at **Plants**, under **Shadows**. It says how many casters there are, how many
triangles they have, and then `x 4`. Each of the four shadow maps draws *all* of them.

**Work it out:** the four maps of this demo end 13, 29, 66 and 250 m in front of you.
Casters are collected within 450 m around you. Which part of them can throw a shadow into
the first map: a tenth, a hundredth, or less?

<details>
<summary>Check your answer</summary>

Less: about one in 200, if the ground is level and the trees stand evenly. The first map
covers a ball with a radius of 15 m, and everything between it and the sun. But the sun
stands 35° high, so this way soon leads over the tops of the trees.

The second map needs 2 of 100, the third 7, the fourth 70. Together that is four fifths of
the list. Today you draw four times the list.

</details>

**The first idea:** the camera has already thrown out what it does not see. Its list is
there, `m_draws`. Why not take that one? Try it. In `HorizonDemo::Record`, for now:

```cpp
    if (auto result = m_sceneRenderer.PrepareDraws(frame.frameIndex, m_draws, m_draws); !result) { return result; }   // for now
```

### Checkpoint 2: the camera's list

Click on **Forest floor**. The sun stands behind you there. **Predict** what is wrong with
the picture. Then turn slowly to one side.

<details>
<summary>What you see</summary>

Shadows are missing on the ground in front of you. The trees *behind* you throw them,
forward into the picture: with the sun at 35° a tree of 12 m throws one of 17 m. But the
camera does not see these trees, so they are not in its list. And while you turn, shadows
jump in and out. Some of them have no tree that you see: the list keeps every tree whose box
*may* be in the picture (Chapter 12, section 10).

</details>

Write `m_casters` again. What the camera sees is one question. What throws a shadow into its
picture is another one, and each map has to ask it for itself.

### What a map does not need

A map is drawn with a matrix, and out of that you get its six planes, as you did with the
camera's (Chapter 12, section 10). The box between them already reaches 200 m further
towards the sun than what the map covers. So what is outside of this box throws no shadow
into the map.

**Work it out:** `scene::intersects` compares a box with six planes. What should come out if
there is no box, or a `NaN` in it?

<details>
<summary>Check your answer</summary>

"Yes, it may be needed." If you keep one too many, the map takes a little longer. If you
throw one out by mistake, a shadow is missing, and nobody finds out why.

</details>

Next: how do you leave somebody out? One indirect command says "draw this mesh 5 times, from
instance 2 on". The matrices of all instances stand in one buffer, side by side, and all
four maps read them there.

**Work it out:** instances 3 and 6 are not needed. How do you say that? And why not push the
others together in the buffer, so that one command is enough?

<details>
<summary>Check your answer</summary>

With two commands: one draws instance 2, the other one 4 and 5.

The next map needs others. If you move the matrices for one map, the numbers of all the
others lead to the wrong trees.

</details>

<a id="ch39-convergence-cascade-visibility"></a>

### Attempt CH39-convergence-cascade-visibility: leave out, and renumber nobody

Write the two functions of a new file:

```cpp
// Source/PillowFort/VulkanGraphics/Visibility.h
#pragma once

#include "PillowFort/Scene/Bounds.h"

#include <vulkan/vulkan.h>

#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

namespace pf::vulkan_graphics {

// Can a thing with this box throw a shadow into this map? If the box or the map makes no sense: yes.
inline bool conservativeCasterVisible(const scene::Frustum& lightFrustum, const scene::Aabb& worldBounds);

// Appends to `output` what is left of `source` when the instances that the map does not need are gone.
// instanceBounds[i] is the box of instance i. Returns how many instances are left.
inline uint32_t appendVisibleCasterCommands(const VkDrawIndexedIndirectCommand& source,
                                            std::span<const scene::Aabb> instanceBounds,
                                            const scene::Frustum& lightFrustum,
                                            std::vector<VkDrawIndexedIndirectCommand>& output);

} // namespace pf::vulkan_graphics
```

- The first one asks whether box and planes make sense, and then `scene::intersects`. A box
  whose `min` is larger than its `max` makes none. That is how an empty one looks.
- The second one walks through the instances of `source`. Those that stay and stand side by
  side become one command. It is `source` itself, with another `firstInstance` and another
  `instanceCount`.
- An instance that has no box in the list stays.

**Acceptance:** Checkpoint 3.

**Transfer:** a tree of 18 m stands 5 m behind the camera. Its shadow ends 21 m in front of
you. In which of the five lists is it: the camera's, and those of the four maps?

<details>
<summary>Hint 1: first everything that means "yes"</summary>

`std::isfinite` for the six numbers of the box, and for the four of each plane. As soon as
one is not, `return true`. What is left is an honest question for `scene::intersects`.

</details>

<details>
<summary>Hint 2: an open command</summary>

Keep a copy of `source` with `instanceCount = 0`. Zero means: nothing is open. An instance
stays: if nothing is open, the command begins here. Then count one more. An instance goes:
if something is open, append it, and set its count to 0.

</details>

<details>
<summary>Hint 3: the last one</summary>

When the loop ends, a command may still be open.

</details>

<details>
<summary>Worked solution: <code>Visibility.h</code></summary>

In place of the two declarations:

```cpp
// If the box or the planes make no sense: yes. The planes already leave room towards the sun.
inline bool conservativeCasterVisible(const scene::Frustum& lightFrustum, const scene::Aabb& worldBounds)
{
    for (int axis = 0; axis < 3; ++axis)
    {
        if (!std::isfinite(worldBounds.min[axis]) || !std::isfinite(worldBounds.max[axis]) ||
            worldBounds.min[axis] > worldBounds.max[axis])
        {
            return true;
        }
    }
    for (const glm::vec4& plane : lightFrustum.planes)
    {
        for (int axis = 0; axis < 4; ++axis)
        {
            if (!std::isfinite(plane[axis])) { return true; }
        }
    }
    return scene::intersects(lightFrustum, worldBounds);
}

// What stays, and stands side by side, becomes one command. No matrix moves.
inline uint32_t appendVisibleCasterCommands(const VkDrawIndexedIndirectCommand& source,
                                            std::span<const scene::Aabb> instanceBounds,
                                            const scene::Frustum& lightFrustum,
                                            std::vector<VkDrawIndexedIndirectCommand>& output)
{
    uint32_t visible = 0;
    VkDrawIndexedIndirectCommand span = source;
    span.instanceCount = 0;
    for (uint32_t i = 0; i < source.instanceCount; ++i)
    {
        const uint32_t instance = source.firstInstance + i;
        const bool keep = instance >= instanceBounds.size() ||
                          conservativeCasterVisible(lightFrustum, instanceBounds[instance]);
        if (keep)
        {
            if (span.instanceCount == 0) { span.firstInstance = instance; }
            ++span.instanceCount;
            ++visible;
        }
        else if (span.instanceCount != 0)
        {
            output.push_back(span);
            span.instanceCount = 0;
        }
    }
    if (span.instanceCount != 0) { output.push_back(span); }
    return visible;
}
```

**The transfer.** Not in the camera's, but in all four of the maps'. The shadow runs from
behind you through the first map and the second. And the two large maps are so wide that
you, and all that stands around you, are inside of them. So a tree near you is drawn four
times, as before. What you save is the many far away.

</details>

### Checkpoint 3: five things, and a map

Run `GenerateProjects.bat`. Put this at the start of `main`, for this check only. The map
sees 6 m to each side, and the things are 40 cm wide. **Predict** the four lines:

```cpp
    // Checkpoint 3 only. Needs "PillowFort/VulkanGraphics/Visibility.h" and <glm/ext/matrix_clip_space.hpp>.
    {
        // A map that sees 6 m to each side, and five things: their middles, from left to right, in instances 2 to 6.
        const scene::Frustum map = scene::frustumFromViewProjection(glm::orthoRH_ZO(-6.0f, 6.0f, -6.0f, 6.0f, 0.1f, 10.0f));
        const std::array     middles{ 0.0f, 100.0f, 1.0f, 6.1f, 100.0f };
        std::vector<scene::Aabb> boxes(7);   // 0 and 1 belong to another draw
        for (std::size_t i = 0; i < middles.size(); ++i) { boxes[i + 2] = { .min = { middles[i] - 0.2f, -0.2f, -5.2f }, .max = { middles[i] + 0.2f, 0.2f, -4.8f } }; }

        const VkDrawIndexedIndirectCommand        source{ .indexCount = 9, .instanceCount = 5, .firstIndex = 17, .vertexOffset = 23, .firstInstance = 2 };
        std::vector<VkDrawIndexedIndirectCommand> kept;
        const uint32_t                            count = vulkan_graphics::appendVisibleCasterCommands(source, boxes, map, kept);
        Log::info(std::format("{} of {} instances are left, in {} commands.", count, source.instanceCount, kept.size()).c_str());
        for (const auto& command : kept) { Log::info(std::format("{} from instance {}, {} indices from {}", command.instanceCount, command.firstInstance, command.indexCount, command.firstIndex).c_str()); }

        kept.clear();
        Log::info(std::format("Without any boxes: {}.", vulkan_graphics::appendVisibleCasterCommands(source, {}, map, kept)).c_str());
    }
```

<details>
<summary>What it prints</summary>

```text
[INFO] 3 of 5 instances are left, in 2 commands.
[INFO] 1 from instance 2, 9 indices from 17
[INFO] 2 from instance 4, 9 indices from 17
[INFO] Without any boxes: 5.
```

The thing at 6.1 m stays, because its edge reaches into the map. And without boxes nobody
may be thrown out.

</details>

### The four lists

Now the renderer has to make them. **Work it out** first:

1. The box of an instance: where does it come from, and where must it stand, so that
   `appendVisibleCasterCommands` finds it?
2. The processor writes the four lists one after the other, while it records the frame. The
   graphics card reads them later, all four. What happens if each list is written to the
   beginning of the same buffer?
3. How many commands can such a list have at most? So much room it needs.
4. The buffer for the lists has to grow, and there is no memory left. Must the frame fail?

<details>
<summary>Check your answers</summary>

1. `AddMesh` makes one box around the vertices, once. `transformBounds` turns it into one in
   the world, with the matrix of the instance (Chapter 12, section 10). It has to have the
   same number as this matrix.
2. When the graphics card begins, all four have been written, and only the last one is still
   there. So all maps draw what the fourth one needs. Each list gets a region of its own.
3. As many as there are *instances*. A command breaks into several when somebody in its
   middle is left out, but each of them still draws at least one. The number of commands
   that you begin with is not enough.
4. No. The whole list is there, it is complete, and it belongs to this frame. Draw that. The
   picture is right, and only takes longer.

</details>

<details>
<summary>What <code>SceneRenderer</code> gets for it: type it, or copy it</summary>

`SceneRenderer.h` includes `"PillowFort/Scene/Bounds.h"`. `MeshRange` gets a last member,
`scene::Aabb bounds;`, and `AddMesh` fills it, below `.doubleSided`:
`.bounds = scene::computeBounds(mesh),`.

Above the class:

```cpp
struct ShadowDrawStatistics
{
    uint32_t candidates = 0;
    std::array<uint32_t, SHADOW_CASCADE_COUNT> visible{};
    std::array<uint32_t, SHADOW_CASCADE_COUNT> commands{};
};
```

In place of `struct FrameDraws` and the two arrays below it:

```cpp
    struct FrameDraws
    {
        AllocatedBuffer                                     instances;   // set 0 binding 2
        AllocatedBuffer                                     indirect;    // VkDrawIndexedIndirectCommand[capacity]
        uint32_t                                            capacity = 0;   // instances (and commands)
        std::vector<VkDrawIndexedIndirectCommand>           commands;    // the CPU's copy
        std::array<std::vector<DrawRun>, DRAW_LIST_COUNT>   runs;
        std::vector<scene::Aabb>                            bounds;
        AllocatedBuffer                                     shadowIndirect;
        uint32_t                                            shadowCapacity = 0;
        uint32_t                                            uploadedInstances = 0;   // two counts for later chapters
        uint64_t                                            uploadedShadowCommands = 0;
        std::vector<VkDrawIndexedIndirectCommand>           shadowCommands;
        std::vector<DrawRun>                                 shadowRuns;
    };
    std::array<FrameDraws, FRAMES_IN_FLIGHT>     m_frameDraws;
    std::array<DrawStatistics, FRAMES_IN_FLIGHT> m_statistics{};
    std::array<ShadowDrawStatistics, FRAMES_IN_FLIGHT> m_shadowStatistics{};
```

```cpp
// Public, below Statistics:
    const ShadowDrawStatistics& ShadowStatistics(uint32_t frameIndex) const { return m_shadowStatistics[frameIndex]; }

// Private, below EnsureFrameCapacity:
    bool EnsureShadowCapacity(uint32_t frameIndex, uint32_t commands);
    void RecordPreparedBatches(VkCommandBuffer commandBuffer,
                               std::span<const VkDrawIndexedIndirectCommand> commands,
                               std::span<const DrawRun> runs, VkBuffer indirect, VkDeviceSize offset,
                               const std::function<void(VkCommandBuffer, const DrawRun&)>& bindRun) const;
```

`SceneRenderer.cpp` includes `"PillowFort/VulkanGraphics/Visibility.h"`. In `PrepareDraws`:

```cpp
    // At the beginning, below frame.commands.clear():
    frame.bounds.clear();
    frame.uploadedInstances = 0;
    frame.uploadedShadowCommands = 0;
    m_shadowStatistics[frameIndex] = {};

    // Above `auto* instances = ...`:
    frame.bounds.resize(total);

            // In the loop, below `instances[instance] = ...`:
            if (list == static_cast<uint32_t>(DrawList::ShadowCasters))
            {
                frame.bounds[instance] = scene::transformBounds(mesh.bounds, item.world);
            }
```

In `DestroyFrameResources`, below the line that destroys `frame.indirect`:

```cpp
        destroyBuffer(m_context, frame.shadowIndirect);
        frame.shadowCapacity = 0;
        frame.bounds.clear();
        frame.shadowCommands.clear();
        frame.shadowRuns.clear();
```

And above `RecordBatches`, the room for four lists:

```cpp
bool SceneRenderer::EnsureShadowCapacity(uint32_t frameIndex, uint32_t commands)
{
    FrameDraws& frame = m_frameDraws[frameIndex];
    if (commands <= frame.shadowCapacity) { return true; }
    const uint32_t capacity = static_cast<uint32_t>(std::min<uint64_t>(
        std::max({ uint64_t(commands), uint64_t(frame.shadowCapacity) * 2, uint64_t(1024) }), UINT32_MAX));
    AllocatedBuffer buffer = createBuffer(m_context,
        VkDeviceSize(capacity) * SHADOW_CASCADE_COUNT * sizeof(VkDrawIndexedIndirectCommand),
        VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, true);
    if (buffer.buffer == VK_NULL_HANDLE || buffer.mapped == nullptr)
    {
        destroyBuffer(m_context, buffer);
        Log::warning("Could not grow cascade commands; drawing the complete caster list this frame.");
        return false;
    }
    destroyBuffer(m_context, frame.shadowIndirect);
    frame.shadowIndirect = buffer;
    frame.shadowCapacity = capacity;
    return true;
}
```

</details>

`RecordBatches` draws the list of the frame. Now it should be able to draw any list. So its
body moves into a function that is told which commands, which runs, and where in which
buffer:

<details>
<summary><code>RecordPreparedBatches</code>, and what is left of <code>RecordBatches</code></summary>

```cpp
void SceneRenderer::RecordPreparedBatches(VkCommandBuffer commandBuffer,
                                          std::span<const VkDrawIndexedIndirectCommand> commands,
                                          std::span<const DrawRun> runs, VkBuffer indirect, VkDeviceSize offset,
                                          const std::function<void(VkCommandBuffer, const DrawRun&)>& bindRun) const
{
    if (runs.empty()) { return; }

    // Every mesh is in these two buffers (section 4): bound once, for every command.
    BindGeometry(commandBuffer);

    constexpr uint32_t stride = sizeof(VkDrawIndexedIndirectCommand);
    for (const DrawRun& run : runs)
    {
        bindRun(commandBuffer, run);
        const uint32_t end = run.firstCommand + run.commandCount;
        switch (m_drawMode)
        {
        case DrawMode::OnePerItem:
            for (uint32_t c = run.firstCommand; c < end; ++c)
            {
                const VkDrawIndexedIndirectCommand& command = commands[c];
                for (uint32_t i = 0; i < command.instanceCount; ++i)
                {
                    vkCmdDrawIndexed(commandBuffer, command.indexCount, 1, command.firstIndex,
                                     command.vertexOffset, command.firstInstance + i);
                }
            }
            break;
        case DrawMode::Instanced:
            for (uint32_t c = run.firstCommand; c < end; ++c)
            {
                const VkDrawIndexedIndirectCommand& command = commands[c];
                vkCmdDrawIndexed(commandBuffer, command.indexCount, command.instanceCount, command.firstIndex,
                                 command.vertexOffset, command.firstInstance);
            }
            break;
        case DrawMode::Indirect:
            for (uint32_t c = run.firstCommand; c < end; ++c)
            {
                vkCmdDrawIndexedIndirect(commandBuffer, indirect, offset + VkDeviceSize(c) * stride, 1, stride);
            }
            break;
        case DrawMode::MultiDraw:
            vkCmdDrawIndexedIndirect(commandBuffer, indirect, offset + VkDeviceSize(run.firstCommand) * stride,
                                     run.commandCount, stride);
            break;
        }
    }
}

void SceneRenderer::RecordBatches(VkCommandBuffer commandBuffer, uint32_t frameIndex, DrawList list,
                                  const std::function<void(VkCommandBuffer, const DrawRun&)>& bindRun) const
{
    const FrameDraws& frame = m_frameDraws[frameIndex];
    RecordPreparedBatches(commandBuffer, frame.commands, frame.runs[static_cast<uint32_t>(list)],
                          frame.indirect.buffer, 0, bindRun);
}
```

</details>

`ShadowMaps` lets you look at its matrices, and gets a switch:

```cpp
// ShadowMaps.h. In ShadowSettings, the last member:
    bool  cullCasters   = true;     // each map draws only what can throw a shadow into it

// In the class, public, below CasterLayout:
    // While Record draws a map: the matrix it draws it with.
    const glm::mat4& CascadeViewProjection(uint32_t cascade) const { return m_data.cascadeViewProjection[cascade]; }
```

In `drawShadowPanel`, below **Show cascades**:

```cpp
        changed |= ImGui::Checkbox("Cull per cascade", &settings.cullCasters);
```

**Write it:** in `SceneRenderer::RecordShadows` the function `drawCasters` is called once
for each map. There, in place of `RecordBatches`:

- make the six planes out of `m_shadows.CascadeViewProjection(cascade)`;
- walk through the runs of the casters, and in each run through its commands, with
  `appendVisibleCasterCommands`;
- leave out a run of which nothing is left;
- copy the commands into the region of this map, flush them, and draw them with
  `RecordPreparedBatches`.

If **Cull per cascade** is off, or if there is no room, draw the whole list as before. And
count for each map how many instances are left.

<details>
<summary><code>RecordShadows</code>, whole</summary>

```cpp
InitializationResult SceneRenderer::RecordShadows(VkCommandBuffer commandBuffer, uint32_t frameIndex,
                                  const scene::Camera& camera, const glm::mat4& view, float aspect,
                                  std::optional<glm::vec3> sunDirection, const ShadowSettings& settings,
                                  const ShadowCasterCallback& extraCasters)
{
    if (frameIndex >= FRAMES_IN_FLIGHT) { return InitializationResult::failure("Recording shadows with an invalid frame slot."); }
    FrameDraws& frame = m_frameDraws[frameIndex];
    ShadowDrawStatistics& statistics = m_shadowStatistics[frameIndex];
    statistics = {};
    frame.uploadedShadowCommands = 0;
    const std::vector<DrawRun>& sourceRuns = frame.runs[static_cast<uint32_t>(DrawList::ShadowCasters)];
    for (const DrawRun& run : sourceRuns)
    {
        for (uint32_t c = run.firstCommand; c < run.firstCommand + run.commandCount; ++c)
        {
            statistics.candidates += frame.commands[c].instanceCount;
        }
    }
    // This slot's fence has been waited for, so nobody reads its buffer any more.
    const bool compact = settings.cullCasters && settings.enabled && sunDirection.has_value() &&
                         EnsureShadowCapacity(frameIndex, statistics.candidates);
    // Called once per cascade, inside its rendering scope, with set 0 already bound.
    const ShadowCasterCallback drawCasters = [&](VkCommandBuffer cb, uint32_t cascade) {
        const shared::ShadowDrawData push{ .cascade = cascade, .padding0 = 0, .padding1 = 0, .padding2 = 0 };
        const auto bindRun = [&](VkCommandBuffer runCb, const DrawRun& run) {
            const GpuMaterial&     material = m_gpuMaterials[run.material];
            const VkPipelineLayout layout   = m_shadows.CasterLayout(material.cutout);
            vkCmdBindPipeline(runCb, VK_PIPELINE_BIND_POINT_GRAPHICS, m_shadows.CasterPipeline(material.cutout));
            vkCmdSetFrontFace(runCb, FrontFace(run));
            vkCmdSetCullMode(runCb, VK_CULL_MODE_NONE);   // Chapter 17's two-sided shadow policy
            if (material.cutout)   // its fragment shader reads the material: set 1
            {
                vkCmdBindDescriptorSets(runCb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 1, 1, &material.set, 0, nullptr);
            }
            vkCmdPushConstants(runCb, layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), &push);
        };
        const auto drawCompleteList = [&] {
            statistics.commands[cascade] = 0;
            statistics.visible[cascade] = statistics.candidates;
            for (const DrawRun& run : sourceRuns) { statistics.commands[cascade] += run.commandCount; }
            RecordBatches(cb, frameIndex, DrawList::ShadowCasters, bindRun);
        };
        if (!compact)
        {
            drawCompleteList();
            return;
        }

        const scene::Frustum lightFrustum = scene::frustumFromViewProjection(m_shadows.CascadeViewProjection(cascade));
        frame.shadowCommands.clear();
        frame.shadowRuns.clear();
        for (const DrawRun& sourceRun : sourceRuns)
        {
            DrawRun selected = sourceRun;
            selected.firstCommand = static_cast<uint32_t>(frame.shadowCommands.size());
            for (uint32_t c = sourceRun.firstCommand; c < sourceRun.firstCommand + sourceRun.commandCount; ++c)
            {
                statistics.visible[cascade] += appendVisibleCasterCommands(frame.commands[c], frame.bounds,
                                                                            lightFrustum, frame.shadowCommands);
            }
            selected.commandCount = static_cast<uint32_t>(frame.shadowCommands.size()) - selected.firstCommand;
            if (selected.commandCount != 0) { frame.shadowRuns.push_back(selected); }
        }
        statistics.commands[cascade] = static_cast<uint32_t>(frame.shadowCommands.size());
        if (frame.shadowCommands.empty()) { return; }
        const VkDeviceSize offset = VkDeviceSize(cascade) * frame.shadowCapacity * sizeof(VkDrawIndexedIndirectCommand);
        std::memcpy(static_cast<std::byte*>(frame.shadowIndirect.mapped) + offset, frame.shadowCommands.data(),
                    frame.shadowCommands.size() * sizeof(VkDrawIndexedIndirectCommand));
        const VkResult flushed = vmaFlushAllocation(m_context.allocator, frame.shadowIndirect.allocation, offset,
                                                    frame.shadowCommands.size() * sizeof(VkDrawIndexedIndirectCommand));
        if (flushed != VK_SUCCESS)
        {
            Log::warning(std::format("Flushing cascade commands failed ({}); drawing the complete caster list.",
                                     string_VkResult(flushed)).c_str());
            drawCompleteList();
            return;
        }
        frame.uploadedShadowCommands += statistics.commands[cascade];
        RecordPreparedBatches(cb, frame.shadowCommands, frame.shadowRuns, frame.shadowIndirect.buffer, offset, bindRun);
    };
    return m_shadows.Record(commandBuffer, frameIndex, m_frameSets[frameIndex], camera, view, aspect,
                     sunDirection, settings, drawCasters, extraCasters);
}
```

</details>

### Checkpoint 4: four numbers

In `HorizonDemo::DrawPropControls`, below the line with `Triangles`, for this check only:

```cpp
        // Checkpoint 4 only: what is left of the casters in each map, in every second frame.
        const auto& kept = m_sceneRenderer.ShadowStatistics(0).visible;
        ImGui::Text("Kept %u, %u, %u, %u", kept[0], kept[1], kept[2], kept[3]);
```

Click on **Forest floor**, and open **Times** in the panel. **Predict** the four numbers.
**Plants** says how many casters there are, and the shares stand at the beginning of this
step. Then open the window **Shadows**, and take the tick out of **Cull per cascade**. What
happens to the numbers, to the picture, and to the time of the shadows?

<details>
<summary>What you see</summary>

About 30, 90, 350 and 2,800, out of some 4,000. (Every tree counts twice, once for its wood
and once for its leaves.) Together that is a fifth of what you drew before. Without the tick
all four are the number of casters.

The picture stays the same, to the last leaf. If a shadow comes or goes with the tick,
somebody was thrown out who was needed. And `shadows` under **Times** gets larger.

</details>

Take the lines out again, or keep them if you like them.

**Plants** still says `x 4`. With the tick that is wrong now: each map draws only its
share. So let the panel say it only without the tick. In `HorizonDemo::DrawPlantControls`,
in place of the line with `Casters` and the one below it:

```cpp
    ImGui::Text("Casters %zu: %.2f M triangles", m_casters.size(), 1e-6 * static_cast<double>(m_casterTriangles));
    if (!m_shadowSettings.cullCasters)   // off: each map draws all of them
    {
        ImGui::SameLine();
        ImGui::Text("x %d", m_shadowSettings.cascadeCount);
    }
```

<details>
<summary>For Chapter 40: the planes before the frame. You can leave it out</summary>

There are so many trees in Chapter 40 that you have to know what the maps need *before* you
collect them. The finished program has a function for that. Nobody calls it yet.

A map begins a little before the one in front of it ends, because the two are blended there
(Chapter 17, section 13). `FitCascades` works that out already. In `Visibility.h` the
formula gets a name:

```cpp
inline float cascadeReceiverNear(uint32_t cascade, float cameraNear,
                                  std::span<const float> splits, float blendFraction)
{
    if (cascade == 0 || cascade > splits.size()) { return cameraNear; }
    const float previousNear = cascade == 1 ? 0.0f : splits[cascade - 2];
    const float previousFar = splits[cascade - 1];
    return std::max(cameraNear, previousFar - (previousFar - previousNear) *
                    std::clamp(blendFraction, 0.0f, 1.0f));
}
```

With maps that end at 10 and 40 m, and a tenth to blend, the second one begins at 9 m. In
`FitCascades` one line takes the place of `previousNear` and `sliceNear`, and
`ShadowMaps.cpp` includes `"PillowFort/VulkanGraphics/Visibility.h"`:

```cpp
        const float sliceNear = cascadeReceiverNear(i, camera.nearPlane, splits, settings.blendFraction);
```

In `ShadowMaps.h`, with `"PillowFort/Scene/Bounds.h"`, below `ShadowCasterCallback`:

```cpp
struct ShadowCasterVolumes
{
    std::array<scene::Frustum, SHADOW_CASCADE_COUNT> frusta{};
    uint32_t count = 0;
};
```

and in the class, public:

```cpp
ShadowCasterVolumes FitCasterVolumes(const scene::Camera& camera, const glm::mat4& view,
                                     float aspect, std::optional<glm::vec3> sunDirection,
                                     const ShadowSettings& settings);
```

In `ShadowMaps.cpp`, below `FitCascades`:

```cpp
ShadowCasterVolumes ShadowMaps::FitCasterVolumes(const scene::Camera& camera, const glm::mat4& view, float aspect,
                                                  std::optional<glm::vec3> sunDirection, const ShadowSettings& settings)
{
    ShadowCasterVolumes volumes;
    if (!settings.enabled || !sunDirection.has_value()) { return volumes; }
    FitCascades(camera, view, aspect, glm::normalize(*sunDirection), settings);
    volumes.count = m_data.cascadeCount;
    for (uint32_t cascade = 0; cascade < volumes.count; ++cascade)
    {
        volumes.frusta[cascade] = scene::frustumFromViewProjection(m_data.cascadeViewProjection[cascade]);
    }
    return volumes;
}
```

In `SceneRenderer.h`, public:

```cpp
ShadowCasterVolumes PrepareShadowVolumes(const scene::Camera& camera, const glm::mat4& view,
                                         float aspect, std::optional<glm::vec3> sunDirection,
                                         const ShadowSettings& settings)
{
    return m_shadows.FitCasterVolumes(camera, view, aspect, sunDirection, settings);
}
```

It calls the same `FitCascades` as `Record`. If there were two ways to work out the same
box, there would be two different boxes one day.

</details>

### One word for the depth

The depth of this island runs backwards since Chapter 35: 1 is near, and 0 is far. **Work it
out:** which places in your program *know* that? Search for them.

<details>
<summary>Check your answer</summary>

Seven. The two planes that have changed places in `Projection`. `clearDepth`, and its 0.
`GREATER` in the flat pipeline, in the leaf pipelines, and in the terrain's. The formula in
`storedDepth`, for the numbers under **Depth**. And the sky, the other way round: it takes
for granted that 1 is far, so it has to be drawn *before* `clearDepth`.

If one of them does not agree with the others, a part of the picture is missing, or all of
it. And the validation layer stays silent, because each of these settings is allowed.

</details>

There is an eighth, and it is wrong today. With 4x MSAA every pixel has four depths, and at
the end of the pass one of them is kept. The engine takes the largest (Chapter 18). **Work
it out:** is that the nearest of the four, or the farthest? And on the island?

<details>
<summary>Check your answer</summary>

The farthest, if 1 is far. That was the idea: whoever asks later "is this thing hidden
behind what is there?" must not get a depth that is too near.

On the island it is the nearest. It has done no harm yet, because nobody reads the depth
there. Later chapters do.

</details>

So one file says what near and far are, and whoever has to know asks it. Its five functions:

```cpp
enum class DepthConvention { Conventional, Reversed };

constexpr float depthClearValue(DepthConvention convention);        // the far end
constexpr VkCompareOp depthCompareOp(DepthConvention convention);   // "nearer than what is there"
constexpr VkResolveModeFlagBits conservativeDepthResolve(VkResolveModeFlags supported, DepthConvention convention);   // the farthest, or else SAMPLE_ZERO
inline glm::mat4 depthProjection(float verticalFov, float aspect, float nearPlane, float farPlane, DepthConvention convention);   // turns Y round, too, as `Projection` does now
inline float viewDistanceFromDepth(float depth, float nearPlane, float farPlane, DepthConvention convention);   // metres
```

**Write them.** The first four choose one of two things. The last one is a little algebra. A
thing that is d metres away is stored as z = f(d − n) / (d(f − n)), with the near plane n
and the far plane f. Solve that for d. And what do you have to do for depth that runs
backwards?

<details>
<summary><code>DepthConvention.h</code>: compare, or copy it</summary>

```cpp
// Source/PillowFort/VulkanGraphics/DepthConvention.h
#pragma once

#include <vulkan/vulkan.h>

#include <glm/glm.hpp>
#include <glm/ext/matrix_clip_space.hpp>

namespace pf::vulkan_graphics {

enum class DepthConvention { Conventional, Reversed };

constexpr float depthClearValue(DepthConvention convention)
{
    return convention == DepthConvention::Reversed ? 0.0f : 1.0f;
}

constexpr VkCompareOp depthCompareOp(DepthConvention convention)
{
    return convention == DepthConvention::Reversed ? VK_COMPARE_OP_GREATER : VK_COMPARE_OP_LESS;
}

constexpr VkResolveModeFlagBits conservativeDepthResolve(VkResolveModeFlags supported, DepthConvention convention)
{
    const auto farthest = convention == DepthConvention::Reversed ? VK_RESOLVE_MODE_MIN_BIT : VK_RESOLVE_MODE_MAX_BIT;
    return (supported & farthest) != 0 ? farthest : VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;
}

inline glm::mat4 depthProjection(float verticalFov, float aspect, float nearPlane, float farPlane,
                                 DepthConvention convention)
{
    glm::mat4 projection = convention == DepthConvention::Reversed
        ? glm::perspectiveRH_ZO(verticalFov, aspect, farPlane, nearPlane)
        : glm::perspectiveRH_ZO(verticalFov, aspect, nearPlane, farPlane);
    projection[1][1] *= -1.0f;
    return projection;
}

// In metres: the formula of the projection, solved for the distance.
inline float viewDistanceFromDepth(float depth, float nearPlane, float farPlane, DepthConvention convention)
{
    const float denominator = convention == DepthConvention::Reversed
        ? nearPlane + depth * (farPlane - nearPlane)
        : farPlane - depth * (farPlane - nearPlane);
    return nearPlane * farPlane / denominator;
}

} // namespace pf::vulkan_graphics
```

z · d · (f − n) = f · d − f · n, so d = n · f / (f − z(f − n)). For depth that runs
backwards n and f change places, here as in the projection: d = n · f / (n + z(f − n)).

</details>

### Checkpoint 5: 30 km, there and back

Run `GenerateProjects.bat`. At the start of `main`, for this check only, with the lens of
the island, from 10 cm to 200 km:

```cpp
    // Checkpoint 5 only. Needs "PillowFort/VulkanGraphics/DepthConvention.h".
    for (const auto convention : { vulkan_graphics::DepthConvention::Conventional, vulkan_graphics::DepthConvention::Reversed })
    {
        const glm::mat4 projection = vulkan_graphics::depthProjection(glm::radians(60.0f), 1.0f, 0.1f, 200000.0f, convention);
        for (const float distance : { 0.1f, 1000.0f, 30000.0f, 30010.0f })
        {
            const glm::vec4 clip  = projection * glm::vec4(0.0f, 0.0f, -distance, 1.0f);
            const float     depth = clip.z / clip.w;
            Log::info(std::format("{:7.1f} m is stored as {:.9f}, and that is {:7.1f} m", distance, depth, vulkan_graphics::viewDistanceFromDepth(depth, 0.1f, 200000.0f, convention)).c_str());
        }
    }
```

**Predict:** can ordinary depth tell 30,000 m from 30,010 m? And how exact is the distance
that comes back?

<details>
<summary>What it prints</summary>

```text
[INFO]     0.1 m is stored as 0.000000000, and that is     0.1 m
[INFO]  1000.0 m is stored as 0.999900520, and that is  1000.8 m
[INFO] 30000.0 m is stored as 0.999997139, and that is 29767.4 m
[INFO] 30010.0 m is stored as 0.999997139, and that is 29767.4 m
[INFO]     0.1 m is stored as 0.999999940, and that is     0.1 m
[INFO]  1000.0 m is stored as 0.000099500, and that is  1000.0 m
[INFO] 30000.0 m is stored as 0.000002833, and that is 30000.0 m
[INFO] 30010.0 m is stored as 0.000002832, and that is 30010.0 m
```

With ordinary depth both are the same number, and it comes back as 29,767 m. The next number
that a `float` can hold lies more than 500 m further. So two hills half a kilometre apart
can have the same depth. Backwards, both come back to the metre.

</details>

### The word at its places

<details>
<summary>The scene pass: type it, or copy it</summary>

```cpp
// SceneTargets.h includes "PillowFort/VulkanGraphics/DepthConvention.h". The last member of SceneTargets:
    VkResolveModeFlags supportedDepthResolveModes = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;

// And one parameter more, with a default, so that nobody else has to change anything:
void beginScenePass(VkCommandBuffer commandBuffer, const SceneTargets& targets,
                    const VkClearColorValue* clearColor, DepthConvention depth = DepthConvention::Conventional);
```

```cpp
// SceneTargets.cpp: the parameter in the definition, without the default. The clear value of depthAttachment:
        .clearValue  = { .depthStencil = { depthClearValue(depth), 0 } },

// And below, where the multisampled depth is resolved:
        depthAttachment.resolveMode        = depth == DepthConvention::Reversed
                                                 ? conservativeDepthResolve(targets.supportedDepthResolveModes, depth)
                                                 : targets.depthResolveMode;
```

What the graphics card can do, `VulkanRenderer` knows. In `VulkanRenderer.h`, below
`m_depthResolveMode`:

```cpp
VkResolveModeFlags m_supportedDepthResolveModes = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;
```

In `VulkanRenderer.cpp`, which includes
`"PillowFort/VulkanGraphics/DepthConvention.h"`, in place of the three lines
that set `m_depthResolveMode`:

```cpp
m_supportedDepthResolveModes = resolveProperties.supportedDepthResolveModes;
m_depthResolveMode = conservativeDepthResolve(m_supportedDepthResolveModes, DepthConvention::Conventional);
```

and in `sceneTargets()`, below `.depthResolveMode`:

```cpp
        .supportedDepthResolveModes = m_supportedDepthResolveModes,
```

</details>

<details>
<summary>The scene renderer, and the shadow maps: type it, or copy it</summary>

`SceneRenderer.h` includes `"PillowFort/VulkanGraphics/DepthConvention.h"`:

```cpp
// Public. With the default all other demos stay as they are:
InitializationResult Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                const SceneFormats& formats,
                                DepthConvention depth = DepthConvention::Conventional);
DepthConvention Depth() const { return m_depth; }

// Private field:
DepthConvention m_depth = DepthConvention::Conventional;
```

In `SceneRenderer.cpp`, `Initialize` gets the parameter, too, without the default. It keeps
it below the line that sets `m_formats`, and all else in it stays:

```cpp
    m_depth = depth;
```

In `CreatePipelines` the comparison becomes `.depthCompare = depthCompareOp(m_depth),`.

If you have been in Chapter 22: the deferred path works out positions from ordinary depth.
So `EnableDeferred` begins with this:

```cpp
    if (m_depth != DepthConvention::Conventional)
    {
        Log::info("Deferred reconstruction currently requires conventional depth; this scene draws forward.");
        return InitializationResult::success();
    }
```

The shadow maps keep their ordinary depth. `ShadowMaps.cpp` includes
`"PillowFort/VulkanGraphics/DepthConvention.h"`, and says so in the pipeline and in `Record`:

```cpp
        .depthCompare     = depthCompareOp(DepthConvention::Conventional),

            .clearValue  = { .depthStencil = { depthClearValue(DepthConvention::Conventional), 0 } },
```

</details>

**And the sky?** It is easy to forget. **Work it out:** `Sky.vert.glsl` puts it at depth 1,
and its pipeline lets it through where that is `LESS_OR_EQUAL`. The pass clears to 0 now.
What do you see?

<details>
<summary>Check your answer</summary>

No sky. Nowhere is 1 less than 0, or equal to it. What stays is the color that the pass was
cleared to, and there is no message.

</details>

<details>
<summary>A sky that asks: type it, or copy it</summary>

```cpp
// Sky.h includes "PillowFort/VulkanGraphics/DepthConvention.h":
    void Draw(VkCommandBuffer commandBuffer, const glm::mat4& view, const glm::mat4& projection,
              DepthConvention depth = DepthConvention::Conventional) const;

// Sky.cpp, where the pipeline of the draw is made: above `const GraphicsPipelineDesc desc`, and in it below .depthCompare
    const VkDynamicState drawStates[] = { VK_DYNAMIC_STATE_DEPTH_COMPARE_OP };
        .dynamicStates  = drawStates,
```

```cpp
void Sky::Draw(VkCommandBuffer commandBuffer, const glm::mat4& view, const glm::mat4& projection,
                DepthConvention depth) const
{
    if (m_mode == SkyMode::Off) { return; }

    // Section 1: only which way the camera faces matters, so the view loses its translation -
    // mat3(view) keeps the rotation, and mat4 of that puts back a zero translation.
    shared::SkyDrawParameters draw = m_draw;
    draw.sunRadiance.w = depthClearValue(depth);
    draw.clipToWorld = glm::inverse(projection * glm::mat4(glm::mat3(view)));

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_drawPipeline);
    vkCmdSetDepthCompareOp(commandBuffer, depth == DepthConvention::Reversed ? VK_COMPARE_OP_GREATER_OR_EQUAL : VK_COMPARE_OP_LESS_OR_EQUAL);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_drawLayout, 0, 1, &m_drawSet, 0, nullptr);
    vkCmdPushConstants(commandBuffer, m_drawLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(draw), &draw);
    vkCmdDraw(commandBuffer, 3, 1, 0, 0);   // the full-screen triangle

    m_clouds.Draw(commandBuffer, draw);   // Chapter 28: blended over the sky, with the same push constants
}
```

In `Sky.vert.glsl`, from the line with `point` to the end:

```glsl
    float farDepth = draw.sunRadiance.w;
    vec4 point    = draw.clipToWorld * vec4(clip, 1.0 - farDepth, 1.0);
    viewDirection = point.xyz / point.w;   // the camera sits at the origin of this space

    // At the far end, wherever that is.
    gl_Position = vec4(clip, farDepth, 1.0);
```

The far end travels in `sunRadiance.w`, which was free. (A comment in `SkyTypes.h` still
says so.) And the comparison is set while the frame is recorded, so one pipeline is enough
for both directions.

The clouds of Chapter 28 use the sky's vertex shader and its numbers, so they go to the far
end with it. But they have a pipeline of their own, and it has to ask, too. In `Clouds.cpp`,
`CreateDrawPipeline` gets the same two lines as `Sky.cpp`: `drawStates` above
`const GraphicsPipelineDesc desc`, and in it `.dynamicStates` below `.depthCompare`. And in
`Clouds::Draw`, below `vkCmdBindPipeline`:

```cpp
    vkCmdSetDepthCompareOp(commandBuffer, draw.sunRadiance.w == 0.0f ? VK_COMPARE_OP_GREATER_OR_EQUAL : VK_COMPARE_OP_LESS_OR_EQUAL);
```

</details>

Now the island says the word, in four calls. In `HorizonDemo.cpp`:

```cpp
if (auto result = m_sceneRenderer.Initialize(m_context.vulkan, m_context.pipelineCache,
                                             m_context.formats, DepthConvention::Reversed); !result)
{
    return result;
}
```

```cpp
glm::mat4 HorizonDemo::Projection(float aspect) const
{
    return depthProjection(m_camera.verticalFov, aspect, m_camera.nearPlane, m_camera.farPlane,
                            DepthConvention::Reversed);
}
```

In `Record`, from `beginScenePass` to `clearDepth`:

```cpp
    beginScenePass(commandBuffer, frame.targets, &clearColor, DepthConvention::Reversed);

    // The sky first. It asks the same word where the far end is.
    m_sky.Draw(commandBuffer, frameData.view, frameData.projection, DepthConvention::Reversed);
```

The function `clearDepth` can go. Nobody calls it any more. The three pipelines of the demo
could ask `depthCompareOp`, too. But nobody else draws with them, so they keep their
`GREATER`.

### Checkpoint 6: the right word, and a wrong one

Build, and start Horizon. In the window **Tone mapping** open **Sky**, and set **Mode** to
`Sun sky`. **Predict** what is different from before. Look at the sky, and at the plates
(**Show the plates**, under **Terrain**).

Then write `DepthConvention::Conventional` in the *call* of `beginScenePass`, in
`HorizonDemo::Record`, and only there, for one run. What is left of the picture?

<details>
<summary>What you see</summary>

First, nothing is different: the sky is there, and the plates are clean out to 30 km.

Then nothing but pale blue. The pass clears to 1, and everybody else asks "is it greater?".
Nothing is greater than 1, not even the sky. One wrong word, and no message.

</details>

Write `Reversed` again.

---

<a id="shared-distance-haze"></a>

### The haze moves into the engine

On your island a far hill fades into the sky (Chapter 36, section 11). Only Horizon's own
shaders can do that. From Chapter 41 on the engine's shaders draw out there as well, the
grass and the sea. They would stand in front of the pale hills as if somebody had cut them
out. So the haze becomes a function of the engine, with two settings in the frame block.

**Work it out:** all your other demos know nothing of haze, so their settings are 0. What
does the formula of today, `1.0 - exp(-range / sky.w)`, make of a `sky.w` of 0? And what
must the new function do?

<details>
<summary>Check your answer</summary>

−range / 0 is minus infinity, and `exp` of that is 0. So the share of the haze is 1. And its
color is 0, too, like all the rest. Every surface in every demo would be black. The new
function has to take 0 for "no haze", and give the color back as it is.

</details>

The frame block grows at its end, so that everything before keeps its place. In
`SharedShaderTypes.h`, below `padding7`:

```cpp
    /* Renderer convergence: the haze between a surface and the eye. All zero, and there is none. */
    vec4  haze;             /* 368  rgb linear: what a far surface fades into without a sky; w: metres */
    uint  hazeSky;          /* 384  not 0: into the sky behind it */
    uint  padding8;         /* 388 */
    uint  padding9;         /* 392 */
    uint  padding10;        /* 396 */
```

The check of its size says 400 now, and two more look at the new places:

```cpp
    static_assert(offsetof(FrameData, haze) == 368, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, hazeSky) == 384, "FrameData alignment drifted.");
```

**This is `Shaders/Include/DistanceHaze.glsl`:**

```glsl
#ifndef PF_DISTANCE_HAZE_GLSL
#define PF_DISTANCE_HAZE_GLSL

vec3 distanceHazeSky(samplerCube environment, vec3 direction, bool skyOn, vec3 fallback)
{
    if (!skyOn) { return fallback; }
    vec3 horizon = vec3(direction.x, max(direction.y, 0.0), direction.z);
    float lengthSquared = dot(horizon, horizon);
    horizon = lengthSquared > 1e-8 ? horizon * inversesqrt(lengthSquared) : vec3(0.0, 0.0, -1.0);
    return textureLod(environment, horizon, 0.0).rgb;
}

vec3 distanceHaze(vec3 color, vec3 directionAway, float range, vec4 haze, bool skyOn, samplerCube environment)
{
    if (haze.w <= 0.0) { return color; }
    vec3 background = distanceHazeSky(environment, directionAway, skyOn, haze.rgb);
    return mix(color, background, 1.0 - exp(-range / haze.w));
}

#endif
```

These are Chapter 37's `skyColor` and `hazed`, with two changes. One is the 0. The other is
for a direction that points straight down: lifted to the horizon, nothing is left of it, and
`normalize` of nothing is not a number.

<details>
<summary>Who calls it: type it, or copy it</summary>

`HorizonShading.glsl` includes it below `Shadows.glsl`. Its two functions keep their names,
so no other shader of the island changes:

```glsl
// Chapter 36 section 10: the sky in a direction, lifted to the horizon if it points below it (on the open
// sea, that is more sea, about as bright as the horizon). With the engine's sky off, `fallback`: the demo's
// clear color.
vec3 skyColor(vec3 direction, bool skyOn, vec3 fallback)
{
    return distanceHazeSky(skySpecular, direction, skyOn, fallback);
}

// Chapter 36 section 11: haze. A surface `range` metres away along -V (V is unit, toward the eye) fades into
// the sky behind it: the fraction left is exp(-range / hazeDistance). `sky` is TerrainDraw::sky: rgb the
// fallback, w the haze distance.
vec3 hazed(vec3 color, vec3 V, float range, bool skyOn, vec4 sky)
{
    return distanceHaze(color, -V, range, sky, skyOn, skySpecular);
}
```

The engine's mesh shader, `Mesh.frag.glsl`, includes it, too:

```glsl
#include "ImageBasedLighting.glsl"   // Chapter 24: set 0 bindings 10-12, evaluateAmbientLight
#include "DistanceHaze.glsl"
```

and lets the color fade last, when all light is in it:

```glsl
    color *= cascadeDebugColor(viewDepth);   // Chapter 17: white unless "Show cascades" is on
    color = distanceHaze(color, -V, length(frame.cameraPosition.xyz - worldPosition),
                         frame.haze, frame.hazeSky != 0u, skySpecular);
```

And the island writes its haze into the block, in `HorizonDemo::Record`, above `WriteFrameData`:

```cpp
    frameData.haze           = glm::vec4(FALLBACK_SKY, m_terrainSettings.hazeDistance);
    frameData.hazeSky        = frame.sky.mode != SkyMode::Off ? 1u : 0u;
```

</details>

### Checkpoint 7: fog

Run `GenerateProjects.bat`, because there is a new file. (Without it, a later change in that
file alone would compile nothing.) Horizon looks as before. To see the engine's shader do
it, put this into `UsdViewerDemo::Record`, above `WriteFrameData`, for this check only:

```cpp
    frameData.haze           = glm::vec4(0.45f, 0.60f, 0.80f, 10.0f);   // checkpoint 7 only
```

Open `LightTest.usda`. The balls are about 10 m away from the camera, and the far edge of
the floor 20 m. **Predict** how much of its own color is left of each.

<details>
<summary>What you see</summary>

Of the balls 37 %, because exp(−1) is 0.37. Of the edge of the floor 14 %, exp(−2). It is
nearly the pale blue of the fog.

The background stays as it was. Nothing is drawn there, so nothing can fade. Haze needs a
sky of its own color behind it, and your island has one.

</details>

Take the line out again.

<details>
<summary>What later chapters add</summary>

The block goes on growing at its end: `atmosphere` from Chapter 51 (416 bytes), the wind
from Chapter 42 (448), and the wind's fronts and how the plants answer, from Chapter 56
(544). That is the order in the finished program, not the one in which you read.
The finished program has one more block behind these, for the air near the eye (608).
`DistanceHaze.glsl` has two lines more in the finished program, for the air of Chapter 51.
And there the deferred lighting, the blades of grass and the surface of the sea call it as
well.

</details>

---

<a id="convergence-fallible-frames"></a>

### Step 3 — A failed frame says why

A frame may fail. `Record` returns a result with a sentence in it, and so does what it
calls, wherever that can fail. Let one fail on purpose. This is the first line of
`HorizonDemo::Record`, for now:

```cpp
    if (m_time > 5.0f) { return InitializationResult::failure("Horizon stops here on purpose."); }   // for now
```

Start Horizon. **Predict** what the console says after five seconds.

<details>
<summary>What it says</summary>

```text
[ERROR] Rendering failed. Shutting down.
```

And that is all. Your sentence is nowhere.

</details>

**Work it out:** follow the result upwards. Who gets it, and who drops it?

<details>
<summary>Check your answer</summary>

`VulkanRenderer::recordFrame` hands it on. `drawFrame` only asks *whether* it failed, and
returns `FrameStatus::Failed`. That is one of three words, and there is no room for a
sentence in it. So `main` cannot know more.

</details>

<a id="ch39-convergence-fallible-frame"></a>

### Attempt CH39-convergence-fallible-frame: nine ways out, and each says something

`drawFrame` can fail at nine places. Everywhere it calls `failFrame()`, which puts the
unfinished ImGui frame away. Let `failFrame` take a sentence, and log it.

- The result of `recordFrame` brings its own sentence, `message()`. The other eight need
  one. Which call was it?
- A frame that failed on the way has left half a command buffer. Reset its pool once more,
  so that nobody can send it off.
- Change nothing in the order. The fence is reset only *after* the recording, right before
  the submit. Why there?
- Look at the end of `PrepareDraws`, too. Its message says that a flush has failed, but not
  how. `string_VkResult` can say it.

**Acceptance:** Checkpoint 8.

**Transfer:** two uploads can fail in the shadows: the list of commands for one map, and the
four matrices. With the first the frame goes on, with the second it fails. Why are they not
treated alike?

<details>
<summary>Hint 1: a lambda with a parameter</summary>

`const auto failFrame = [&](const char* message)`. It logs first, and then does what it did before.

</details>

<details>
<summary>Hint 2: say what you were doing</summary>

"Acquiring a swapchain image failed." is enough. Whoever reads it finds the line.

</details>

<details>
<summary>Hint 3: who waits for the fence</summary>

A fence that has been reset is signaled by a submit, and by nothing else. The next frame in
this slot begins with waiting for it.

</details>

<details>
<summary>Worked solution: <code>failFrame</code>, and what stands around the recording</summary>

```cpp
    const auto failFrame = [&](const char* message)
    {
        Log::error(message);
        m_debugPanels.discardFrame();
        return FrameStatus::Failed;
    };
```

From the reset of the command pool to the reset of the fence:

```cpp
if (vkResetCommandPool(m_device, frame.commandPool, 0) != VK_SUCCESS)
{
    return failFrame("Resetting the frame command pool failed.");
}
const auto recorded = recordFrame(frame.commandBuffer, imageIndex, request);
if (!recorded)
{
    (void)vkResetCommandPool(m_device, frame.commandPool, 0);
    return failFrame(recorded.message());
}
if (vkResetFences(m_device, 1, &frame.inFlightFence) != VK_SUCCESS)
{
    return failFrame("Resetting the frame fence failed.");
}
```

The others, from top to bottom:

| Where | The sentence |
| --- | --- |
| `vkWaitForFences` | `"Waiting for the frame fence failed."` |
| the swapchain, after acquire | `"Recreating the swapchain after acquire failed."` |
| `vkAcquireNextImageKHR` | `"Acquiring a swapchain image failed."` |
| `vkQueueSubmit2` | `"Submitting the frame failed."` |
| the swapchain, after present | `"Recreating the swapchain after present failed."` |
| `vkQueuePresentKHR` | `"Presenting the swapchain image failed."` |

At the end of `PrepareDraws` this takes the place of the two flushes and of the `if` below them:

```cpp
if (instance != 0)
{
    const VkResult instancesFlushed = vmaFlushAllocation(m_context.allocator, frame.instances.allocation, 0, VK_WHOLE_SIZE);
    const VkResult commandsFlushed = instancesFlushed == VK_SUCCESS
        ? vmaFlushAllocation(m_context.allocator, frame.indirect.allocation, 0, VK_WHOLE_SIZE) : instancesFlushed;
    if (commandsFlushed != VK_SUCCESS)
    {
        frame.commands.clear();
        for (auto& runs : frame.runs) { runs.clear(); }
        return InitializationResult::failure(std::format("Flushing scene instance/command records failed: {}.", string_VkResult(commandsFlushed)));
    }
}
frame.uploadedInstances = instance;
```

If the fence were reset before the recording, and the recording failed, nothing would be
submitted, and nothing would ever signal it. Whoever waits for it then waits for ever. Today
`main` stops, so nobody does. But it costs nothing to have it right.

**The transfer.** For a list of commands there is something to take in its place: the whole
list. It is complete, and it belongs to *this* frame. For the matrices there are only those
of an earlier frame, and with them the shadows would lie beside their trees. So always ask:
is there something else, is it complete, and is it from now?

</details>

### Checkpoint 8: the reason

Start Horizon once more, and wait.

<details>
<summary>What it says</summary>

```text
[ERROR] Horizon stops here on purpose.
[ERROR] Rendering failed. Shutting down.
```

</details>

Take the line out of `Record`.

---

## What you have now

Go through [Chapter 39's exit check](PlantsWhatTheyCost.md#exit-check) once more. Everything has to look as it did, and the
validation layer has nothing to say. Then look at another demo, because you have changed
what it stands on, too: open `ShadowTest.usda` in the USD viewer, with `Sun sky`, once at 1x
and once at 4x.

The meshes have one owner, and anybody may borrow them. Each shadow map has a list of its
own, over the same instances. And when something goes wrong, you hear what it was. Chapter
40 needs the last two: its far trees throw shadows as well, and there is more that can fail.

<details>
<summary>If you have the finished program: its own tests for these steps</summary>

The branch `reference-main` has four small programs that check these things without a
window. Two of them put a wrong answer in the place of a Vulkan call, and look at what the
engine makes of it. The other two only calculate. All four test the finished engine, not
yours.

| Program | What it checks |
| --- | --- |
| `TutorialMirrorBatchTests` | Step 1: when larger buffers cannot be made, the old meshes stay as they are. Steps 2 and 3: uploads that fail |
| `TutorialRendererConvergenceTests` | Step 2 and the haze: the two functions of `Visibility.h`, depth in both directions, the size of the frame block, and the air near the eye, which only the finished program has |
| `TutorialFrameRecordingTests` | Step 3: ten ways to fail, and the order of the calls in a frame that does not |
| `TutorialOceanFftTests` | Step 4, on the next page |

From the root of that branch, in PowerShell:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 /t:TutorialMirrorBatchTests,TutorialRendererConvergenceTests,TutorialFrameRecordingTests,TutorialOceanFftTests
if ($LASTEXITCODE -ne 0) { throw 'The CPU contract build failed.' }
foreach ($target in 'TutorialMirrorBatchTests', 'TutorialRendererConvergenceTests', 'TutorialFrameRecordingTests', 'TutorialOceanFftTests')
{
    & ".\Build\Artifacts\Debug\$target\$target.exe"
    if ($LASTEXITCODE -ne 0) { throw "$target failed." }
}
```

One exercise is prepared as well, for step 2: the function that throws out nobody is given,
and the check tells you when yours does better. It is `renderer-convergence`. And
`ch39-visibility-depth` puts the finished step 2 into a small project of its own (there is
only a Solution of it). [Working a prepared exercise](ReferenceSolutions.md#working-a-prepared-exercise) says what you need for both, and
how to start them.

</details>

Next in this chapter: [Step 4 (optional) — One transform for both seas](RendererConvergenceOneFftOwner.md).

Next without step 4: [40 - Forests to the Horizon](40-Forests-To-The-Horizon.md)
