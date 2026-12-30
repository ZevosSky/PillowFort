# 19 — Instancing and Indirect Draws

**Goal:** a forest of four thousand trees in four draw calls. **Part 1** (sections 1–8)
changes how the scene is drawn, step by step, and the picture stays the same after every
step. **Part 2** (sections 9–11) reads files in which one thing stands a thousand times.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, end of section 3 | Matrices in a buffer, and not in the draw | The same picture |
| 2, end of section 4 | All meshes in one pair of buffers | The same picture |
| 3, end of section 5 | Equal things in one draw | The same picture, and five numbers |
| 4, end of section 6 | Draws that the graphics card reads from a buffer | The same picture, in 106 calls or in 4 |
| [5, end of section 8](#instancing-batches-checkpoint) | The same for shadows | The same picture |
| 6, end of section 9 | Copies of a prim, in the importer | One rock too many is gone, and six appear |
| 7, end of section 11 | A list of places, in the importer | The forest |

**ROADMAP:** step 20.

**Module:** `SceneRenderer` in `Source/PillowFort/VulkanGraphics/` (`pf::vulkan_graphics`)
draws in batches from here on, and `VulkanBarriers` gets a barrier for buffers. In
`UsdImport.cpp` (`pf::usd_import`) the importer learns both ways in which USD repeats
things.

**Prerequisites:** Chapter 18, built and running. From earlier chapters:

- Chapter 2, sections [5](02-Instance-And-Device.md#5-choosing-a-physical-device) and
  [6](02-Instance-And-Device.md#6-creating-the-logical-device): how to ask for a feature. Section 6 needs two.
- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer):
  barriers.
- Chapter 8: [section 2](08-Resources-And-Descriptors.md#2-a-buffer-end-to-end) (buffers and
  `immediateSubmit`), [section 6](08-Resources-And-Descriptors.md#6-descriptor-sets) (one copy for each frame),
  [section 8](08-Resources-And-Descriptors.md#8-one-layout-two-languages) (`std430`).
- Chapter 11: `AddMesh`, `RecordDraws` and the vertex shader. All three change.
- Chapter 12: `DrawItem`, `CollectDraws`, and mirrored things.
- [Chapter 16, section 4](16-Lights.md#4-the-light-buffer): a list for the shader, written in every frame.
- [Chapter 17, section 7](17-Shadows.md#7-how-shadows-reach-the-shading): `RecordShadows`.
- For Part 2, Chapter 13, section [11](13-Adding-TinyUSDZ.md#11-composition-and-why-this-tutorial-does-none), and Chapter 14:
  `importPrim`.

---

## What you are actually writing

```text
 Scene::CollectDraws    makes the list of what is to be drawn, as before
 PrepareDraws           writes two buffers out of it: the matrices, and the commands
 RecordDraws            makes a few calls, and each of them draws many things
```

> **Jump:** so far one call drew one thing, and what the shader had to know about it came
> with the call. From here on a call draws **many** things. The shader gets only a *number*,
> which one it is just drawing, and looks up the rest in a buffer. That buffer is written
> separately from the draw. Later a compute shader will write it: particles in Chapter 21,
> grass in Chapter 26.

---

<a id="instancing-batches"></a>

# Part 1 — Batches and indirect draws (sections 1–8)

## 1. One call, many instances

Open `ShadowTest.usda`. **Work it out:** how many draw calls does one frame take? The scene
has 106 things to draw, and there are four shadow maps. And how many would it be for a
forest of 4,000 trees, each a trunk and a crown?

<details>
<summary>Check your answer</summary>

106 for the picture and 4 · 106 for the shadows, so 530. The forest: 8,000 and 32,000.

</details>

For each of them the CPU binds what is needed and writes a command. For 530 that is nothing.
For 40,000 it is not. And most of them are the *same* draw. Every trunk is the same mesh
with the same material. Only its place is another one.

**Instancing** says that once. `vkCmdDrawIndexed` has had an `instanceCount` since Chapter
11, and it was always 1. With 2,000 the graphics card runs the vertex shader for 2,000
copies, and tells it in `gl_InstanceIndex` which copy it is just drawing.

Three questions are left, and the next sections take them in turn. Where does each copy get
its matrix from? How do you find the equal ones in a list? And who says that the CPU has to
write the commands at all?

---

## 2. Two ways to feed per-instance data

**As vertex attributes.** A vertex buffer can be told to go on by one for each *instance*,
and not for each vertex (its *input rate*). A matrix is then four such instance-rate
attributes, of four numbers each. That is the old way, and it is fast.

**From a storage buffer.** The shader reads `instances[gl_InstanceIndex]`.

This guide takes the second. The entries can be any struct, and they can point to others.
And above all, a compute shader can write such a buffer, and the draw reads it as it is.

One detail makes it all work. **In Vulkan, `gl_InstanceIndex` begins at the draw's
`firstInstance`.** **Work it out:** a draw has `firstInstance = 100` and
`instanceCount = 3`. Which entries of the buffer do its copies read? What does that mean for
a frame with many draws?

<details>
<summary>Check your answer</summary>

100, 101 and 102. So *one* buffer holds the matrices of everything in the frame, and each
draw says where its own begin. Nothing has to be bound between two draws. (In OpenGL the
number always began at 0.)

</details>

---

## 3. The instance buffer

An entry is what Chapter 11 pushed for each draw, without the color. It goes to the end of
`SharedShaderTypes.h`, and the closing brace moves below it:

```c
/* Shaders/Include/SharedShaderTypes.h - Chapter 19. One drawn instance: set 0 binding 2,
   std430, indexed by gl_InstanceIndex. */
struct InstanceData
{
    mat4 model;          /*  0  local -> world */
    mat3 normalMatrix;   /* 64  transpose(inverse(mat3(model))); std430: three 16-byte columns */
};                       /* 112 */

#ifdef __cplusplus
    static_assert(sizeof(InstanceData) == 112, "InstanceData layout drifted.");
    static_assert(offsetof(InstanceData, normalMatrix) == 64, "InstanceData alignment drifted.");
    }
#endif
```

(The matrix for the normals is made on the CPU, once for each thing. The shader would have
to do it for each vertex.)

It is written in every frame, so it goes the way of the light buffer: one for each frame in
flight, always mapped, at binding 2 of set 0. That place has been free since Chapter 17.
What `SceneRenderer.h` gets for it:

```cpp
// public. Chapter 19: writes the matrices of a frame. The second list is for section 8.
[[nodiscard]] InitializationResult PrepareDraws(uint32_t frameIndex, std::span<const scene::DrawItem> sceneDraws,
                  std::span<const scene::DrawItem> shadowCasters = {});

// private
bool EnsureFrameCapacity(uint32_t frameIndex, uint32_t instances);

// One set of buffers for each frame in flight.
struct FrameDraws
{
    AllocatedBuffer instances;      // set 0 binding 2
    AllocatedBuffer indirect;       // for section 6
    uint32_t        capacity = 0;   // instances (and commands)
};
std::array<FrameDraws, FRAMES_IN_FLIGHT> m_frameDraws;
```

**The buffer has to grow**, because you do not know how much a scene draws. **Work it out:**
you may only replace a buffer that nobody uses, and only change a descriptor set that nobody
uses. When is that so for the buffer of *this* frame?

<details>
<summary>Check your answer</summary>

After the fence of this frame has been waited for, so in `Record`. The frame that used this
buffer last is finished then. And only this frame's set points to it. But no command of the
*new* frame may have bound that set yet. So this has to be the first thing in `Record` that
has to do with drawing.

</details>

<a id="ch19-instances"></a>

### Attempt CH19-instances: a matrix looked up, not handed over

Everything is still drawn one by one, in the order of the list. Only the matrices come another way.

- `EnsureFrameCapacity` makes room for so many instances, if there is not enough: at least
  1024, and at least twice what was there. It makes *both* buffers of `FrameDraws`, the
  second with `VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT` for as many
  `VkDrawIndexedIndirectCommand`s; section 6 needs it. If one of them fails, keep the old
  ones. Then write the new buffer into this frame's set.
- `CreateFrameResources` gets binding 2, for the vertex stage, a second storage buffer for
  each frame in the pool, and at its end one call of `EnsureFrameCapacity` for each frame.
  `DestroyFrameResources` gives both back and sets `capacity` to 0.
- `PrepareDraws` writes the matrices of each item into the buffer, item *i* into place *i*,
  and flushes.
- `RecordDraws` pushes nothing any more. Its draw for item *i* has `firstInstance = i`. So
  the pipeline layout needs no push constants.
- `Mesh.vert.glsl` reads `instances[gl_InstanceIndex]`. The buffer must be `readonly`: a
  vertex shader may write into one only with a feature that you have not asked for.
- All three demos call `PrepareDraws` in `Record`, after `WriteLights`. In the viewer that
  is before the shadows.

**Acceptance:** Checkpoint 1.

**Transfer:** you call `PrepareDraws` *after* `RecordShadows`. It works, for weeks. When
does it break?

<details>
<summary>Hint 1: which numbers for the size</summary>

`std::max` of three: what is needed, twice the old, and 1024. Growing by doubling means that
it happens rarely.

</details>

<details>
<summary>Hint 2: the normal matrix in this struct</summary>

`shared::mat3` is a `glm::mat3x4`: three columns of four numbers each (Chapter 11, section
9). `glm::mat3x4(...)` makes one out of a `glm::mat3`.

</details>

<details>
<summary>Hint 3: a loop with a number</summary>

`RecordDraws` runs over the items without counting. Now it has to count, also those that it
leaves out.

</details>

<details>
<summary>Worked solution: the instance buffer</summary>

`SceneRenderer.cpp` includes `<limits>` for it. At file scope:

```cpp
// SceneRenderer.cpp - file scope, above the namespace block (Chapter 19). Chapter 11's normal
// matrix, in the std430 shape InstanceData stores it in.
static glm::mat3x4 normalMatrix(const glm::mat4& model)
{
    return glm::mat3x4(glm::transpose(glm::inverse(glm::mat3(model))));
}
```

In the namespace:

```cpp
// SceneRenderer.cpp, inside namespace pf::vulkan_graphics (Chapter 19).
bool SceneRenderer::EnsureFrameCapacity(uint32_t frameIndex, uint32_t instances)
{
    FrameDraws& frame = m_frameDraws[frameIndex];
    if (instances <= frame.capacity) { return true; }

    // This slot's fence was waited. Keep its old buffers and descriptor until both replacements exist.
    const uint32_t capacity = static_cast<uint32_t>(std::min<uint64_t>(
        std::max({ uint64_t(instances), uint64_t(frame.capacity) * 2, uint64_t(1024) }),
        std::numeric_limits<uint32_t>::max()));
    AllocatedBuffer instanceBuffer = createBuffer(m_context, VkDeviceSize(capacity) * sizeof(shared::InstanceData),
                                                  VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true);
    AllocatedBuffer indirectBuffer = createBuffer(m_context, VkDeviceSize(capacity) * sizeof(VkDrawIndexedIndirectCommand),
                                                  VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, true);
    if (instanceBuffer.buffer == VK_NULL_HANDLE || instanceBuffer.mapped == nullptr ||
        indirectBuffer.buffer == VK_NULL_HANDLE || indirectBuffer.mapped == nullptr)
    {
        destroyBuffer(m_context, instanceBuffer);
        destroyBuffer(m_context, indirectBuffer);
        Log::error(std::format("Could not make room for {} instances.", instances).c_str());
        return false;
    }
    destroyBuffer(m_context, frame.instances);
    destroyBuffer(m_context, frame.indirect);
    frame.instances = instanceBuffer;
    frame.indirect = indirectBuffer;
    frame.capacity = capacity;

    // Only this slot's set points at the buffer, and nothing has bound it yet this frame.
    const VkDescriptorBufferInfo instanceInfo{
        .buffer = frame.instances.buffer,
        .offset = 0,
        .range  = VK_WHOLE_SIZE,
    };
    const VkWriteDescriptorSet write{
        .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet          = m_frameSets[frameIndex],
        .dstBinding      = 2,
        .descriptorCount = 1,
        .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        .pBufferInfo     = &instanceInfo,
    };
    vkUpdateDescriptorSets(m_context.device, 1, &write, 0, nullptr);
    return true;
}
```

```cpp
// For now: the matrices of every item, in the order of the list. Section 5 replaces this function.
InitializationResult SceneRenderer::PrepareDraws(uint32_t frameIndex, std::span<const scene::DrawItem> sceneDraws,
                                                 std::span<const scene::DrawItem>)
{
    if (frameIndex >= m_frameDraws.size() || !EnsureFrameCapacity(frameIndex, static_cast<uint32_t>(sceneDraws.size())))
    {
        return InitializationResult::failure("Growing the instance buffer failed.");
    }
    FrameDraws& frame = m_frameDraws[frameIndex];
    auto* instances = static_cast<shared::InstanceData*>(frame.instances.mapped);
    for (size_t i = 0; i < sceneDraws.size(); ++i)
    {
        const glm::mat4& world = sceneDraws[i].world;
        instances[i] = shared::InstanceData{ .model = world, .normalMatrix = normalMatrix(world) };
    }
    if (vmaFlushAllocation(m_context.allocator, frame.instances.allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        return InitializationResult::failure("Flushing the instance buffer failed.");
    }
    return InitializationResult::success();
}
```

In `CreateFrameResources`: the binding, and in the pool `2 * FRAMES_IN_FLIGHT` storage
buffers in place of `FRAMES_IN_FLIGHT`. And at its end:

```cpp
// SceneRenderer.cpp, CreateFrameResources (Chapter 19): binding 2 joins the set 0 layout's array.
{ .binding         = 2,
  .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
  .descriptorCount = 1,
  .stageFlags      = VK_SHADER_STAGE_VERTEX_BIT },
```

```cpp
// At the end of CreateFrameResources (Chapter 19): every slot starts with room for 1024 instances.
for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i)
{
    if (!EnsureFrameCapacity(i, 1))
    {
        return InitializationResult::failure("Creating the instance and indirect buffers failed.");
    }
}
```

In `DestroyFrameResources`, after the light buffers:

```cpp
    for (FrameDraws& frame : m_frameDraws)
    {
        destroyBuffer(m_context, frame.instances);
        destroyBuffer(m_context, frame.indirect);
        frame.capacity = 0;
    }
```

In `CreatePipelines` Chapter 11's `drawRange` goes, and the layout becomes

```cpp
    // CreatePipelines (Chapter 19): sets 0 and 1, and no push constants - the matrices are
    // per instance now.
    const VkDescriptorSetLayout setLayouts[] = { m_frameSetLayout, m_materialSetLayout };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 2,
        .pSetLayouts    = setLayouts,
    };
```

In `RecordDraws` the loop begins with

```cpp
    for (uint32_t i = 0; i < static_cast<uint32_t>(draws.size()); ++i)
    {
        const scene::DrawItem& item = draws[i];
```

`normalMatrix`, `data` and `vkCmdPushConstants` go, and the last two lines are

```cpp
        const scene::Submesh& submesh = mesh.submeshes[item.submesh];
        vkCmdDrawIndexed(commandBuffer, submesh.indexCount, 1, submesh.firstIndex, 0, i);   // firstInstance = i
```

`Mesh.vert.glsl`: in place of the block with the push constants, in place of the first three
lines of `main`, and in place of the first line for the tangent:

```glsl
// Shaders/Scene/Mesh.vert.glsl - Chapter 19: the matrices per instance, not per draw. Replaces the
// `layout(push_constant) uniform DrawBlock` block.
// Set 0 binding 2: every instance drawn this frame, in PrepareDraws' order.
layout(std430, set = 0, binding = 2) readonly buffer InstanceBuffer { InstanceData instances[]; };
```

```glsl
    // gl_InstanceIndex starts at the draw's firstInstance: it indexes the whole buffer directly.
    InstanceData instance = instances[gl_InstanceIndex];

    vec4 world    = instance.model * vec4(inPosition, 1.0);
    worldPosition = world.xyz;
    worldNormal   = instance.normalMatrix * inNormal;
```

```glsl
    // Chapter 15's tangent, unchanged but for where the matrix comes from.
    mat3  linear = mat3(instance.model);
```

And the call:

```cpp
// In Record, after WriteLights: in the Meshes demo, the Scene graph demo, and the viewer.
if (auto result = m_sceneRenderer.PrepareDraws(frame.frameIndex, m_draws); !result) { return result; }
```

**The transfer.** On the day when a scene has more than 1024 things. Then the buffer grows,
the set is changed, and the shadow pass has bound it already in the same command buffer.
That makes the whole command buffer invalid.

</details>

### Checkpoint 1: the same picture

Build, and look at all three demos and at a few files in the viewer. **Nothing may have
changed.** If everything stands in one place, each draw reads entry 0: `firstInstance` is
missing. If things jump about, the numbers in `PrepareDraws` and in `RecordDraws` do not
agree.

---

## 4. One vertex buffer for every mesh

Next you want to draw many things without binding anything between them. But each mesh has a
vertex buffer and an index buffer of its own.

So put all of them into **one** pair of buffers, one mesh behind the other. A draw can say
where its mesh begins:

- `firstIndex`: from which place in the index buffer it reads.
- `vertexOffset`: a number that is added to each index before the vertex is fetched.

**Work it out:** mesh A has 24 vertices and 36 indices, mesh B has 4 and 6. They lie one
behind the other. B's indices are 0, 1, 2, 2, 3, 0. What are `firstIndex` and `vertexOffset`
for B? Which vertices does it fetch? And do its indices have to be changed when it is
uploaded?

<details>
<summary>Check your answer</summary>

`firstIndex = 36`, `vertexOffset = 24`. It fetches the vertices 24, 25, 26, 26, 27, 24. The
indices stay as they are. That is what `vertexOffset` is for.

</details>

> **Jump:** a mesh is no longer a pair of buffers. It is a *range* in buffers that belong to
> the renderer. A mesh that is added may make it necessary to move all the others into a
> larger buffer. In exchange it costs nothing to go from one mesh to the next.

### A barrier for buffers

The buffers grow by doubling, as the instance buffer does. But the CPU cannot see into them.
So the graphics card copies the old content into the new buffer. For this, `transitionImage`
needs a sister. A buffer has no layout, so the third of Chapter 4's questions falls away:

```cpp
// Chapter 19 section 4. A global memory barrier: the same three questions as
// transitionImage minus the layout, and no particular image or buffer. Every
// buffer hazard from Chapter 19 on uses this.
void memoryBarrier(VkCommandBuffer commandBuffer,
                   VkPipelineStageFlags2 srcStage,
                   VkAccessFlags2 srcAccess,
                   VkPipelineStageFlags2 dstStage,
                   VkAccessFlags2 dstAccess);
```

```cpp
void memoryBarrier(VkCommandBuffer commandBuffer,
                   VkPipelineStageFlags2 srcStage,
                   VkAccessFlags2 srcAccess,
                   VkPipelineStageFlags2 dstStage,
                   VkAccessFlags2 dstAccess)
{
    const VkMemoryBarrier2 barrier{
        .sType         = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
        .srcStageMask  = srcStage,
        .srcAccessMask = srcAccess,
        .dstStageMask  = dstStage,
        .dstAccessMask = dstAccess,
    };
    const VkDependencyInfo dependency{
        .sType              = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .memoryBarrierCount = 1,
        .pMemoryBarriers    = &barrier,
    };
    vkCmdPipelineBarrier2(commandBuffer, &dependency);
}
```

They go into `VulkanBarriers`. It is called *global* because it names no buffer. It is about
everything that was written at that stage, and that is all that is ever needed here.

**Work it out:** growing copies from the old buffer into the new one. Which two barriers
does that need? What came before each, and what comes after it?

<details>
<summary>Check your answer</summary>

**Before the copy:** the uploads of earlier meshes have *written* the old buffer, with a
copy. This copy *reads* it. From `COPY`, `TRANSFER_WRITE` to `COPY`, `TRANSFER_READ`.

**After it:** the new buffer is written, and draws will read vertices and indices from it.
From `COPY`, `TRANSFER_WRITE` to `VERTEX_ATTRIBUTE_INPUT | INDEX_INPUT` with their reads, as
after every upload since Chapter 11.

</details>

`SceneRenderer.h` gets:

```cpp
// Before the class. Where one mesh sits in the shared geometry buffers.
struct MeshRange
{
    int32_t                     vertexOffset = 0;   // added to every index of the mesh
    uint32_t                    firstIndex   = 0;   // its first index in the shared index buffer
    std::vector<scene::Submesh> submeshes;          // index ranges relative to firstIndex
    bool                        doubleSided  = false;
};

// public
std::size_t MeshCount() const     { return m_meshRanges.size(); }   // replaces Chapter 11's

// private
InitializationResult GrowGeometry(uint32_t vertexCount, uint32_t indexCount);

// Section 4: every mesh in two buffers. Replaces Chapter 11's std::vector<GpuMesh> m_meshes.
AllocatedBuffer        m_vertices;
AllocatedBuffer        m_indices;
uint32_t               m_vertexCount    = 0;
uint32_t               m_vertexCapacity = 0;
uint32_t               m_indexCount     = 0;
uint32_t               m_indexCapacity  = 0;
std::vector<MeshRange> m_meshRanges;
```

<a id="ch19-one-buffer"></a>

### Attempt CH19-one-buffer: all in one

- `GrowGeometry` makes room for so many vertices and indices in all. A frame in flight may
  still draw from the old buffers, so wait for the device first. (This happens only when
  meshes are added.) If anything fails, the old buffers stay.
- `AddMesh` writes the new vertices and indices behind the last ones, through one staging
  buffer as Chapter 11 did, keeps the range, and moves the two counts on.
- `RecordDraws` binds the two buffers once, and takes the rest from the ranges. The shadow
  casters do the same.
- `Shutdown` gives the buffers back and sets all counts to 0.

**Acceptance:** Checkpoint 2.

**Transfer:** `vertexOffset` is an `int32_t`, and `firstIndex` a `uint32_t`. How many
vertices may there be in all?

<details>
<summary>Hint 1: the usage of the buffers</summary>

Besides vertex or index buffer each is the destination of an upload, and the source when it
grows: `TRANSFER_DST` and `TRANSFER_SRC`.

</details>

<details>
<summary>Hint 2: a range for each part</summary>

A part of a mesh has a `firstIndex` of its own, counted from the beginning of the mesh. In
the draw it is `mesh.firstIndex + submesh.firstIndex`.

</details>

<details>
<summary>Hint 3: publish at the end</summary>

The counts move on and the range is added only when the upload has worked. Until then nobody
knows about the new mesh.

</details>

<details>
<summary>Worked solution: <code>GrowGeometry</code> and <code>AddMesh</code></summary>

`SceneRenderer.cpp` includes `"PillowFort/VulkanGraphics/VulkanBarriers.h"`. At file scope:

```cpp
// File scope, above the namespace block. A shared geometry buffer: device-local, written by
// uploads, and read by the copy when it grows.
static pf::vulkan_graphics::AllocatedBuffer createGeometryBuffer(pf::vulkan_graphics::VulkanContext& context,
                                                                 VkDeviceSize size, VkBufferUsageFlags usage)
{
    return pf::vulkan_graphics::createBuffer(context, size,
                                             usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                                             false);
}
```

```cpp
// SceneRenderer.cpp, inside namespace pf::vulkan_graphics (Chapter 19).
InitializationResult SceneRenderer::GrowGeometry(uint32_t vertexCount, uint32_t indexCount)
{
    if (vertexCount <= m_vertexCapacity && indexCount <= m_indexCapacity) { return InitializationResult::success(); }

    // A frame in flight may be drawing from the old buffers: they cannot be replaced under it.
    const VkResult idle = vkDeviceWaitIdle(m_context.device);
    if (idle != VK_SUCCESS)
    {
        return InitializationResult::failure(std::format("vkDeviceWaitIdle before growing geometry failed: {}.", string_VkResult(idle)));
    }

    const uint32_t vertexCapacity = static_cast<uint32_t>(std::min<uint64_t>(INT32_MAX,
        std::max({ uint64_t(vertexCount), uint64_t(m_vertexCapacity) * 2, uint64_t(65536) })));
    const uint32_t indexCapacity = static_cast<uint32_t>(std::min<uint64_t>(UINT32_MAX,
        std::max({ uint64_t(indexCount), uint64_t(m_indexCapacity) * 2, uint64_t(196608) })));
    AllocatedBuffer vertices = createGeometryBuffer(m_context, vertexCapacity * sizeof(scene::Vertex),
                                                    VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    AllocatedBuffer indices  = createGeometryBuffer(m_context, indexCapacity * sizeof(uint32_t),
                                                    VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
    if (vertices.buffer == VK_NULL_HANDLE || indices.buffer == VK_NULL_HANDLE)
    {
        destroyBuffer(m_context, vertices);
        destroyBuffer(m_context, indices);
        return InitializationResult::failure("Could not grow the shared geometry buffers.");
    }

    if (m_vertexCount > 0)   // what was uploaded already moves into the new buffers
    {
        const InitializationResult copied = immediateSubmit(m_context, [&](VkCommandBuffer commandBuffer) {
            // Every earlier upload's writes, before this copy reads them.
            memoryBarrier(commandBuffer, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                          VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
            const VkBufferCopy vertexCopy{ .size = m_vertexCount * sizeof(scene::Vertex) };
            const VkBufferCopy indexCopy{ .size = m_indexCount * sizeof(uint32_t) };
            vkCmdCopyBuffer(commandBuffer, m_vertices.buffer, vertices.buffer, 1, &vertexCopy);
            vkCmdCopyBuffer(commandBuffer, m_indices.buffer, indices.buffer, 1, &indexCopy);
            // This copy's writes, before vertex input reads the new buffers: Chapter 11's upload row.
            memoryBarrier(commandBuffer, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                          VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT | VK_PIPELINE_STAGE_2_INDEX_INPUT_BIT,
                          VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_2_INDEX_READ_BIT);
        });
        if (!copied)
        {
            destroyBuffer(m_context, vertices);
            destroyBuffer(m_context, indices);
            return copied;
        }
    }
    destroyBuffer(m_context, m_vertices);
    destroyBuffer(m_context, m_indices);
    m_vertices       = vertices;
    m_indices        = indices;
    m_vertexCapacity = vertexCapacity;
    m_indexCapacity  = indexCapacity;
    return InitializationResult::success();
}
```

```cpp
// SceneRenderer.cpp, inside namespace pf::vulkan_graphics (Chapter 19). Replaces Chapter 11's
// AddMesh. Publishes the mesh's index only after a successful upload.
InitializationResult SceneRenderer::AddMesh(const scene::MeshData& mesh, uint32_t& index)
{
    index = UINT32_MAX;
    if (mesh.vertices.empty() || mesh.indices.empty() ||
        uint64_t(m_vertexCount) + mesh.vertices.size() > INT32_MAX ||
        uint64_t(m_indexCount) + mesh.indices.size() > UINT32_MAX)
    {
        return InitializationResult::failure("AddMesh: empty mesh or shared geometry exceeds the 32-bit draw limits.");
    }
    const uint32_t vertexCount = static_cast<uint32_t>(mesh.vertices.size());
    const uint32_t indexCount  = static_cast<uint32_t>(mesh.indices.size());
    MeshRange range{
        .vertexOffset = static_cast<int32_t>(m_vertexCount),
        .firstIndex   = m_indexCount,
        .submeshes    = mesh.submeshes,
        .doubleSided  = mesh.doubleSided,
    };

    const VkDeviceSize vertexBytes = vertexCount * sizeof(scene::Vertex);
    const VkDeviceSize indexBytes  = indexCount * sizeof(uint32_t);
    AllocatedBuffer staging = createBuffer(m_context, vertexBytes + indexBytes,
                                           VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
    if (staging.buffer == VK_NULL_HANDLE || staging.mapped == nullptr)
    {
        destroyBuffer(m_context, staging);
        return InitializationResult::failure("AddMesh: creating the staging buffer failed.");
    }
    {
        auto* bytes = static_cast<std::byte*>(staging.mapped);
        std::memcpy(bytes, mesh.vertices.data(), static_cast<size_t>(vertexBytes));
        std::memcpy(bytes + vertexBytes, mesh.indices.data(), static_cast<size_t>(indexBytes));
        const VkResult flushed = vmaFlushAllocation(m_context.allocator, staging.allocation, 0, VK_WHOLE_SIZE);
        if (flushed != VK_SUCCESS)
        {
            destroyBuffer(m_context, staging);
            return InitializationResult::failure(std::format("AddMesh: staging flush failed: {}.", string_VkResult(flushed)));
        }
        if (auto grown = GrowGeometry(m_vertexCount + vertexCount, m_indexCount + indexCount); !grown)
        {
            destroyBuffer(m_context, staging);
            return grown;
        }

        const InitializationResult copied = immediateSubmit(m_context, [&](VkCommandBuffer commandBuffer) {
            const VkBufferCopy vertexCopy{
                .srcOffset = 0,
                .dstOffset = m_vertexCount * sizeof(scene::Vertex),
                .size      = vertexBytes,
            };
            const VkBufferCopy indexCopy{
                .srcOffset = vertexBytes,
                .dstOffset = m_indexCount * sizeof(uint32_t),
                .size      = indexBytes,
            };
            vkCmdCopyBuffer(commandBuffer, staging.buffer, m_vertices.buffer, 1, &vertexCopy);
            vkCmdCopyBuffer(commandBuffer, staging.buffer, m_indices.buffer, 1, &indexCopy);
            memoryBarrier(commandBuffer, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                          VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT | VK_PIPELINE_STAGE_2_INDEX_INPUT_BIT,
                          VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_2_INDEX_READ_BIT);
        });
        destroyBuffer(m_context, staging);
        if (!copied) { return copied; }
        m_vertexCount += vertexCount;
        m_indexCount  += indexCount;
    }
    m_meshRanges.push_back(std::move(range));
    index = static_cast<uint32_t>(m_meshRanges.size() - 1);
    return InitializationResult::success();
}
```

```cpp
// For now: one call for each item, out of the shared buffers. Section 5 replaces this function.
void SceneRenderer::RecordDraws(VkCommandBuffer commandBuffer, uint32_t frameIndex,
                                std::span<const scene::DrawItem> draws) const
{
    if (m_meshRanges.empty()) { return; }
    BindFrameSet(commandBuffer, m_meshLayout, frameIndex);
    const VkDeviceSize zero = 0;
    vkCmdBindVertexBuffers(commandBuffer, 0, 1, &m_vertices.buffer, &zero);
    vkCmdBindIndexBuffer(commandBuffer, m_indices.buffer, 0, VK_INDEX_TYPE_UINT32);

    const uint32_t shading = static_cast<uint32_t>(m_shading);
    for (uint32_t i = 0; i < static_cast<uint32_t>(draws.size()); ++i)
    {
        const scene::DrawItem& item     = draws[i];
        const MeshRange&       mesh     = m_meshRanges[item.mesh];
        const scene::Submesh&  submesh  = mesh.submeshes[item.submesh];
        const GpuMaterial&     material = m_gpuMaterials[item.material];
        const bool             mirrored = glm::determinant(glm::mat3(item.world)) < 0.0f;
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_meshPipelines[shading][material.cutout ? 1 : 0]);
        vkCmdSetFrontFace(commandBuffer, mirrored != m_frontFaceFlipped ? VK_FRONT_FACE_CLOCKWISE
                                                                       : VK_FRONT_FACE_COUNTER_CLOCKWISE);
        vkCmdSetCullMode(commandBuffer, mesh.doubleSided ? VK_CULL_MODE_NONE : VK_CULL_MODE_BACK_BIT);
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_meshLayout, 1, 1, &material.set, 0, nullptr);
        vkCmdDrawIndexed(commandBuffer, submesh.indexCount, 1, mesh.firstIndex + submesh.firstIndex, mesh.vertexOffset, i);
    }
}
```

In `RecordShadows` the lambda binds once, before its loop:

```cpp
        if (casters.empty()) { return; }   // a file with nothing to draw may have no buffers at all
        const VkDeviceSize zero = 0;
        vkCmdBindVertexBuffers(cb, 0, 1, &m_vertices.buffer, &zero);
        vkCmdBindIndexBuffer(cb, m_indices.buffer, 0, VK_INDEX_TYPE_UINT32);
```

`boundMesh` and all that belongs to it goes, and the draw is

```cpp
            const MeshRange&      mesh    = m_meshRanges[item.mesh];
            const scene::Submesh& submesh = mesh.submeshes[item.submesh];
            vkCmdDrawIndexed(cb, submesh.indexCount, 1, mesh.firstIndex + submesh.firstIndex, mesh.vertexOffset, 0);
```

In `Shutdown`, in place of the loop over `m_meshes`:

```cpp
    // Shutdown (Chapter 19), replacing Chapter 11's loop over m_meshes and its clear().
    destroyBuffer(m_context, m_vertices);
    destroyBuffer(m_context, m_indices);
    m_meshRanges.clear();
    m_vertexCount = m_vertexCapacity = m_indexCount = m_indexCapacity = 0;
```

(`GpuMesh`, `uploadMesh` and `destroyMesh` stay in `GpuMesh.h` and `GpuMesh.cpp`, and
`DrawData` stays in `SharedShaderTypes.h`, although nothing uses them for now. In Chapter 31
the rock in the sea has buffers of its own.)

**The transfer.** 2,147,483,647, the largest `int32_t`. `AddMesh` checks that.

</details>

> **Memory:** an arena again, on the GPU this time. `m_vertexCount` is the mark:
> each mesh goes where the mark stands and moves it on, and no mesh is given back
> alone here. (Chapter 63, section 8 does it.) Section 5's instance buffer is one for a single frame: its mark,
> `instance`, starts at 0 every time.

**Have you typed Chapter 63?** Then your program does not compile yet: `PutMesh` and `RemoveMesh` still
use `m_meshes`. First take their new insides from Chapter 63, [section 8](ThingsThatEndOnTheCard.md#8-when-you-come-to-chapter-19). (With them a mesh that ends
gives its piece of the two buffers back.)

### Checkpoint 2: the same picture

Build, and look at the demos again. **Nothing may have changed.** Load a file in the viewer,
then another one and the first again. If a mesh looks like a crumpled piece of paper, its
`vertexOffset` or its `firstIndex` is wrong. Validation is silent.

**One thing has not run yet**: the copy into larger buffers, with its two barriers. There is
room for 65,536 vertices from the start, and none of these files needs more. So put 64 and
192 in the place of the two large numbers in `GrowGeometry`, for one run. `ShadowTest.usda`
then grows several times while it is loaded. It must look the same, and validation must stay
silent. Then put the numbers back.

---

## 5. Batching the draw list

Two items can go into one draw if they are the same in everything but the matrix. **Work it
out:** what has to be the same? Think of what is bound, and of what is set for each draw.

<details>
<summary>Check your answer</summary>

The mesh and its part, or they have other indices. The material, or they have other
pictures. And whether they are **mirrored**: the front face is set for the whole draw, and a
mirrored thing has the other one (Chapter 12, section 9).

</details>

**How do you find them?** Sort the list, so that equal ones stand side by side. Then go
through it once.

And sort in such a way that things which only need *the same state* stand together, too.
First whether the material has holes (another pipeline), then whether the mesh has two sides
(cull mode), then whether it is mirrored (front face), then the material (set 1). Then mesh
and part.

![The sort key, cutout?, doubleSided?, mirrored?, material, mesh, submesh: cutout picks the pipeline, doubleSided the cull mode, mirrored the front face, material set 1, and mesh with submesh the command. The first four are the same for a whole run of commands, which is bound once.](images/the-sort-key-and-what-it-picks.svg)

So there are two kinds of groups. A **command** is a draw of equal things. A **run** is a
row of commands between which nothing has to be bound.

**Work it out:** three items have the same material and the same state. Two of them are the
same part of mesh A, and one is a part of B. Which commands do they make, and how many runs?
Write down `firstInstance` and `instanceCount`.

<details>
<summary>Check your answer</summary>

Two commands: A with `firstInstance = 0` and `instanceCount = 2`, B with 2 and 1. Nothing
has to be bound between them, so they are one run.

![Section 5's trace in the shared buffers. The vertex buffer holds mesh A's vertices from A's vertexOffset and mesh B's from B's; the index buffer holds A's two submeshes from A's firstIndex and B's submesh from B's. Command A draws A's submesh 1: firstIndex is mesh.firstIndex plus submesh.firstIndex, vertexOffset is mesh.vertexOffset, and firstInstance 0 with instanceCount 2 reads instance slots 0 and 1. Command B draws B's submesh 0 with firstInstance 2 and instanceCount 1, slot 2. The two commands form one run.](images/two-commands-in-the-shared-buffers.svg)

</details>

`SceneRenderer.h` gets what is needed for that. It includes `<functional>`:

```cpp
// Before the class. The two lists PrepareDraws batches: the camera's, and Chapter 17's shadow casters.
enum class DrawList : uint32_t { Scene = 0, ShadowCasters = 1 };
inline constexpr uint32_t DRAW_LIST_COUNT = 2;

// Consecutive commands that share everything bound around them: one material (so one
// pipeline and one set 1), one cull mode and front face.
struct DrawRun
{
    uint32_t firstCommand = 0;
    uint32_t commandCount = 0;
    uint32_t material     = 0;
    bool     doubleSided  = false;
    bool     mirrored     = false;   // world determinant is negative
};

// What PrepareDraws did with the Scene list, for the panel.
struct DrawStatistics
{
    uint32_t items           = 0;   // DrawItems in
    uint32_t commands        = 0;   // batches out
    uint32_t runs            = 0;
    uint32_t drawCalls       = 0;   // vkCmdDraw* calls that RecordDraws makes
    uint32_t largestInstance = 0;   // the largest instanceCount
};

// public. RecordDraws takes no list any more: PrepareDraws has it.
void RecordDraws(VkCommandBuffer commandBuffer, uint32_t frameIndex) const;
// Binds the shared geometry, then for each run calls `bindRun` (which binds whatever the
// run needs) and issues its draws.
void RecordBatches(VkCommandBuffer commandBuffer, uint32_t frameIndex, DrawList list,
                   const std::function<void(VkCommandBuffer, const DrawRun&)>& bindRun) const;
VkFrontFace FrontFace(const DrawRun& run) const
{
    return run.mirrored != m_frontFaceFlipped ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;
}
const DrawStatistics& Statistics(uint32_t frameIndex) const { return m_statistics[frameIndex]; }

// private: into FrameDraws
std::vector<VkDrawIndexedIndirectCommand>         commands;   // the batches
std::array<std::vector<DrawRun>, DRAW_LIST_COUNT> runs;

// private: members
std::array<DrawStatistics, FRAMES_IN_FLIGHT> m_statistics{};
std::vector<uint32_t>                        m_order;        // PrepareDraws' scratch, reused
std::vector<uint8_t>                         m_handedness;   // determinant sign, once per item
```

`VkDrawIndexedIndirectCommand` is Vulkan's own struct with the five numbers of
`vkCmdDrawIndexed`. Section 6 says why it is just this one.

`PrepareDraws` is written anew. Its first half checks, makes room and sorts. It sorts
*numbers* of items and not the items themselves, because those are large. And it works out
once for each item whether it is mirrored, not in each comparison:

```cpp
InitializationResult SceneRenderer::PrepareDraws(uint32_t frameIndex, std::span<const scene::DrawItem> sceneDraws,
                                 std::span<const scene::DrawItem> shadowCasters)
{
    if (frameIndex >= m_frameDraws.size())
    {
        return InitializationResult::failure("Preparing draws with an invalid frame slot.");
    }
    FrameDraws& frame = m_frameDraws[frameIndex];
    frame.commands.clear();
    for (std::vector<DrawRun>& runs : frame.runs) { runs.clear(); }
    m_statistics[frameIndex] = {};

    if (sceneDraws.size() > std::numeric_limits<uint32_t>::max() ||
        shadowCasters.size() > std::numeric_limits<uint32_t>::max() - sceneDraws.size())
    {
        return InitializationResult::failure("The scene and shadow draw lists exceed the 32-bit instance limit.");
    }
    const uint32_t total = static_cast<uint32_t>(sceneDraws.size() + shadowCasters.size());
    if (total == 0) { return InitializationResult::success(); }
    if (!EnsureFrameCapacity(frameIndex, total))
    {
        return InitializationResult::failure("Growing the scene instance/command buffers failed.");
    }
    if (frame.instances.buffer == VK_NULL_HANDLE || frame.indirect.buffer == VK_NULL_HANDLE ||
        frame.instances.allocation == VK_NULL_HANDLE || frame.indirect.allocation == VK_NULL_HANDLE ||
        frame.instances.mapped == nullptr || frame.indirect.mapped == nullptr ||
        frame.instances.size < VkDeviceSize(total) * sizeof(shared::InstanceData) ||
        frame.indirect.size < VkDeviceSize(total) * sizeof(VkDrawIndexedIndirectCommand))
    {
        return InitializationResult::failure("Preparing draws requires mapped buffers with enough capacity.");
    }

    auto* instances = static_cast<shared::InstanceData*>(frame.instances.mapped);
    uint32_t instance = 0;   // the next free slot in the instance buffer, across both lists

    const std::span<const scene::DrawItem> lists[DRAW_LIST_COUNT] = { sceneDraws, shadowCasters };
    for (uint32_t list = 0; list < DRAW_LIST_COUNT; ++list)
    {
        const std::span<const scene::DrawItem> draws = lists[list];
        std::vector<DrawRun>& runs = frame.runs[list];

        // Validate indices, then sort compatible pipeline, material, and rasterization state together.
        m_order.clear();
        m_handedness.resize(draws.size());
        for (uint32_t i = 0; i < static_cast<uint32_t>(draws.size()); ++i)
        {
            const scene::DrawItem& item = draws[i];
            if (item.mesh < m_meshRanges.size() && item.submesh < m_meshRanges[item.mesh].submeshes.size() &&
                item.material < m_gpuMaterials.size() && m_gpuMaterials[item.material].set != VK_NULL_HANDLE)
            {
                m_handedness[i] = static_cast<uint8_t>(glm::determinant(glm::mat3(item.world)) < 0.0f);
                m_order.push_back(i);
            }
        }
        auto key = [&](uint32_t i) {
            const scene::DrawItem& item = draws[i];
            return std::tuple(m_gpuMaterials[item.material].cutout, m_meshRanges[item.mesh].doubleSided,
                              m_handedness[i], item.material, item.mesh, item.submesh);
        };
        std::sort(m_order.begin(), m_order.end(), [&](uint32_t a, uint32_t b) { return key(a) < key(b); });

        // Attempt CH19-batches goes here.
    }

    // The end of PrepareDraws, for now. Section 6 writes the commands into a buffer here, too.
    if (vmaFlushAllocation(m_context.allocator, frame.instances.allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        return InitializationResult::failure("Flushing the instance buffer failed.");
    }
    DrawStatistics& statistics = m_statistics[frameIndex];
    statistics.items = static_cast<uint32_t>(sceneDraws.size());
    for (const DrawRun& run : frame.runs[static_cast<uint32_t>(DrawList::Scene)])
    {
        statistics.runs     += 1;
        statistics.commands += run.commandCount;
        for (uint32_t c = run.firstCommand; c < run.firstCommand + run.commandCount; ++c)
        {
            statistics.largestInstance = std::max(statistics.largestInstance, frame.commands[c].instanceCount);
        }
    }
    statistics.drawCalls = statistics.commands;
    return InitializationResult::success();
}
```

It includes `<tuple>`: two tuples are compared place by place.

<a id="ch19-batches"></a>

### Attempt CH19-batches: from a sorted list to commands and runs

Write the walk over `m_order`, at the end of the loop over the two lists.

- Each item writes its matrices into the next free place of the instance buffer, `instance`.
  That goes on over both lists.
- Is the item equal to the one before it? Then the last command has one more instance.
- If not, a new command begins. Its `firstInstance` is this item's place.
- Can the new command go into the last run? If not, a new run begins.

**`RecordBatches`** binds the two buffers, and then for each run calls `bindRun` and issues
the run's commands, one `vkCmdDrawIndexed` for each. **`RecordDraws`** calls it for the
scene's list. Its `bindRun` binds the pipeline, sets the front face and the cull mode, and
binds set 1.

**Acceptance:** Checkpoint 3.

**Transfer:** a thousand stones lie in a field. They all use the same mesh, with one part and
one material. In the inspector you give one of them a scale of −1 along X. What happens to
commands and runs?

<details>
<summary>Hint 1: two questions, not one</summary>

"Equal" means mesh, part, material and mirrored. "Same run" means material, mirrored and
two-sided. The second is asked only when the first is answered with no.

</details>

<details>
<summary>Hint 2: the first one</summary>

For the first item of each list there is no item before it. A pointer that is `nullptr` at
first says so. It starts again for the second list, so no run ever goes over both.

</details>

<details>
<summary>Hint 3: the index of a command</summary>

A run remembers its first command by its number in `frame.commands`, which holds the
commands of both lists.

</details>

<details>
<summary>Worked solution: the walk, and the two functions</summary>

```cpp
        // PrepareDraws, inside the list loop (Chapter 19): instances, commands, runs.
        const scene::DrawItem* previous = nullptr;
        bool previousMirrored = false;
        for (const uint32_t index : m_order)
        {
            const scene::DrawItem& item = draws[index];
            const MeshRange& mesh = m_meshRanges[item.mesh];
            const bool mirrored = m_handedness[index] != 0;
            const bool sameHandedness = previous != nullptr && previousMirrored == mirrored;

            instances[instance] = shared::InstanceData{ .model = item.world, .normalMatrix = normalMatrix(item.world) };

            const bool sameCommand = sameHandedness && previous->mesh == item.mesh &&
                                     previous->submesh == item.submesh && previous->material == item.material;
            if (sameCommand)
            {
                frame.commands.back().instanceCount += 1;   // one more copy of the same thing
            }
            else
            {
                const scene::Submesh& submesh = mesh.submeshes[item.submesh];
                frame.commands.push_back(VkDrawIndexedIndirectCommand{
                    .indexCount    = submesh.indexCount,
                    .instanceCount = 1,
                    .firstIndex    = mesh.firstIndex + submesh.firstIndex,
                    .vertexOffset  = mesh.vertexOffset,
                    .firstInstance = instance,
                });

                const bool sameRun = sameHandedness && previous->material == item.material &&
                                     m_meshRanges[previous->mesh].doubleSided == mesh.doubleSided;
                if (sameRun)
                {
                    runs.back().commandCount += 1;
                }
                else
                {
                    runs.push_back(DrawRun{
                        .firstCommand = static_cast<uint32_t>(frame.commands.size() - 1),
                        .commandCount = 1,
                        .material     = item.material,
                        .doubleSided  = mesh.doubleSided,
                        .mirrored     = mirrored,
                    });
                }
            }
            previous = &item;
            previousMirrored = mirrored;
            ++instance;
        }
    }
```

(Its last brace is the one that closes the loop over the lists.)

```cpp
// For now: one call for each command. Section 6 replaces this function.
void SceneRenderer::RecordBatches(VkCommandBuffer commandBuffer, uint32_t frameIndex, DrawList list,
                                  const std::function<void(VkCommandBuffer, const DrawRun&)>& bindRun) const
{
    const FrameDraws& frame = m_frameDraws[frameIndex];
    const std::vector<DrawRun>& runs = frame.runs[static_cast<uint32_t>(list)];
    if (runs.empty()) { return; }

    const VkDeviceSize zero = 0;
    vkCmdBindVertexBuffers(commandBuffer, 0, 1, &m_vertices.buffer, &zero);
    vkCmdBindIndexBuffer(commandBuffer, m_indices.buffer, 0, VK_INDEX_TYPE_UINT32);
    for (const DrawRun& run : runs)
    {
        bindRun(commandBuffer, run);
        for (uint32_t c = run.firstCommand; c < run.firstCommand + run.commandCount; ++c)
        {
            const VkDrawIndexedIndirectCommand& command = frame.commands[c];
            vkCmdDrawIndexed(commandBuffer, command.indexCount, command.instanceCount, command.firstIndex,
                             command.vertexOffset, command.firstInstance);
        }
    }
}
```

```cpp
// SceneRenderer.cpp, inside namespace pf::vulkan_graphics (Chapter 19). Replaces Chapter 11's.
void SceneRenderer::RecordDraws(VkCommandBuffer commandBuffer, uint32_t frameIndex) const
{
    BindFrameSet(commandBuffer, m_meshLayout, frameIndex);
    const uint32_t shading = static_cast<uint32_t>(m_shading);

    RecordBatches(commandBuffer, frameIndex, DrawList::Scene, [&](VkCommandBuffer cb, const DrawRun& run) {
        const GpuMaterial& material = m_gpuMaterials[run.material];
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, m_meshPipelines[shading][material.cutout ? 1 : 0]);
        vkCmdSetFrontFace(cb, FrontFace(run));
        vkCmdSetCullMode(cb, run.doubleSided ? VK_CULL_MODE_NONE : VK_CULL_MODE_BACK_BIT);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, m_meshLayout, 1, 1, &material.set, 0, nullptr);
    });
}
```

**The transfer.** One stone leaves its command. It gets a command of its own, and with it a
run of its own, because its front face is the other one. The other 999 stay together.

</details>

The demos call `m_sceneRenderer.RecordDraws(commandBuffer, frame.frameIndex);` now, without
a list. And the viewer shows the numbers in a small window, for the frame that it has
recorded last:

```cpp
// File scope, above the namespace block. The "Instancing" panel, for now. Section 6 replaces it.
static void drawInstancingPanel(pf::vulkan_graphics::SceneRenderer& renderer, uint32_t frameIndex)
{
    ImGui::SetNextWindowPos(pf::debug_panels::uiPosition(360.0f, 200.0f), ImGuiCond_FirstUseEver);   // under "Shadows"
    ImGui::SetNextWindowCollapsed(true, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Instancing", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        const pf::vulkan_graphics::DrawStatistics& statistics = renderer.Statistics(frameIndex);
        ImGui::Text("Draw items:      %u", statistics.items);
        ImGui::Text("Commands:        %u", statistics.commands);
        ImGui::Text("Runs:            %u", statistics.runs);
        ImGui::Text("Draw calls:      %u", statistics.drawCalls);
        ImGui::Text("Largest batch:   %u instances", statistics.largestInstance);
    }
    ImGui::End();
}
```

```cpp
// Demos/UsdViewer/UsdViewerDemo.h, private (Chapter 19).
uint32_t m_lastFrameIndex = 0;   // the frame slot Record last prepared draws for
```

```cpp
// UsdViewerDemo::Update, after the scene panels (Chapter 19).
drawInstancingPanel(m_sceneRenderer, m_lastFrameIndex);
```

and in `Record`, after `PrepareDraws`:

```cpp
m_lastFrameIndex = frame.frameIndex;   // the slot the panel's statistics come from
```

### Checkpoint 3: the same picture, and five numbers

Build, and open `ShadowTest.usda`. The picture is the same. (Only the *order* of drawing is
new. Where two surfaces of your own scene lie in exactly the same place, another one may win
now.) Open the window "Instancing". It says 106 items, 106 commands and 4 runs, and the
largest batch is 1. **Why are there not fewer commands**, when there are 84 pillars?

<details>
<summary>Check your answer</summary>

In this file each pillar is a mesh of its own. They only look alike. Nothing says that they
are the same, and nobody can see it from the numbers. That is what Part 2 is about.

But they have the same material, so nothing has to be bound between them. Four materials,
four runs. Section 6 makes four calls out of that.

</details>

So no draw in this file has two instances. The Scene graph demo has one that does: its 16
boxes are one mesh with one material, and that makes a single draw now. Go and look. If
there is only one box, the last command does not count up. Then mirror one of the boxes. It
must still look right.

(After Chapter 65 this holds until a rock hits a box. A box that has lost a life shows another
mesh, with another material, and so it goes into another draw.)

(After Chapter 39 you can follow the plants of the island through this same function, ten
commands and plants of many sizes: [Foliage batches](FoliageBatches.md).)

---

## 6. Indirect draws

`vkCmdDrawIndexed` takes its five numbers from you. `vkCmdDrawIndexedIndirect` takes the
same five from **a buffer**. Vulkan says how they lie in it, and that is the struct that you
already use:

```cpp
// vulkan_core.h - Vulkan's own, shown for reference. 20 bytes, tightly packed.
typedef struct VkDrawIndexedIndirectCommand {
    uint32_t    indexCount;
    uint32_t    instanceCount;
    uint32_t    firstIndex;
    int32_t     vertexOffset;
    uint32_t    firstInstance;
} VkDrawIndexedIndirectCommand;

// The non-indexed draw's equivalent, read by vkCmdDrawIndirect. 16 bytes. Chapter 21's
// particles use it: no index buffer, vertices generated from gl_VertexIndex.
typedef struct VkDrawIndirectCommand {
    uint32_t    vertexCount;
    uint32_t    instanceCount;
    uint32_t    firstVertex;
    uint32_t    firstInstance;
} VkDrawIndirectCommand;
```

(The second is for draws without indices. Chapter 21 uses it.)

One such call can go through *several* commands, one behind the other, if nothing has to be
bound between them. That is a **multi-draw**, and a run is exactly what it can take. So
`ShadowTest.usda` gets by with four calls.

### Two device features

- **`multiDrawIndirect`**: more than one command in a call.
- **`drawIndirectFirstInstance`**: a `firstInstance` other than 0 in a buffer. Without it
  section 2's idea would fall apart.

The second is treacherous. **The validation layer does not notice when it is missing.** The
number is in a buffer, and the layer does not look into it. On your graphics card it may
work all the same. On another one every command begins at entry 0, and things stand in each
other's places. (There is a slow mode of the layer that does look, *GPU-assisted
validation*. The exit check uses it.)

You know the three places in `VulkanInstance.cpp`:

```cpp
// Chapter 02 section 5, hasRequiredFeatures - the return statement, grown again (Chapter 19):
return features13.dynamicRendering == VK_TRUE
    && features13.synchronization2 == VK_TRUE
    && features.features.samplerAnisotropy == VK_TRUE
    && features.features.multiDrawIndirect == VK_TRUE
    && features.features.drawIndirectFirstInstance == VK_TRUE;
```

```cpp
    if (!hasRequiredFeatures(device))                                 { return "no dynamicRendering, synchronization2, samplerAnisotropy, or the indirect-draw features"; }
```

```cpp
// Chapter 02 section 6, CreateDevice (Chapter 19): two more 1.0 features beside samplerAnisotropy.
VkPhysicalDeviceFeatures2 enabledFeatures{
    .sType    = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
    .pNext    = &enable13,
    .features = {
        .multiDrawIndirect         = VK_TRUE,
        .drawIndirectFirstInstance = VK_TRUE,
        .samplerAnisotropy         = VK_TRUE,
    },
};
```

### Four ways to issue the same commands

To see what each step brings, the renderer can do all four, and you switch between them:

- **One per item**: each instance its own `vkCmdDrawIndexed`, as in Chapter 11.
- **Instanced**: one `vkCmdDrawIndexed` for each command, as in section 5.
- **Indirect**: one `vkCmdDrawIndexedIndirect` for each command.
- **Multi-draw**: one `vkCmdDrawIndexedIndirect` for each run.

```cpp
// Before the class. How RecordBatches issues the same commands. Every mode draws the same image.
enum class DrawMode : uint32_t
{
    OnePerItem     = 0,   // a vkCmdDrawIndexed per DrawItem: Chapter 11's way, for comparison
    Instanced      = 1,   // a vkCmdDrawIndexed per command, instanceCount > 1
    Indirect       = 2,   // a vkCmdDrawIndexedIndirect per command
    MultiDraw      = 3,   // a vkCmdDrawIndexedIndirect per run: drawCount > 1 (multiDrawIndirect)
};

// public
void     SetDrawMode(DrawMode mode) { m_drawMode = mode; }
DrawMode GetDrawMode() const { return m_drawMode; }
// The Scene list's commands, read from the buffer the GPU reads them from.
std::span<const VkDrawIndexedIndirectCommand> IndirectCommands(uint32_t frameIndex) const;

// private
DrawMode m_drawMode = DrawMode::MultiDraw;
```

### The commands, into the buffer

The buffer is there since section 3. The end of `PrepareDraws` becomes

```cpp
    // The end of PrepareDraws (Chapter 19): the commands, into this frame slot's indirect buffer.
    if (!frame.commands.empty())
    {
        std::memcpy(frame.indirect.mapped, frame.commands.data(),
                    frame.commands.size() * sizeof(VkDrawIndexedIndirectCommand));
    }
    const VkResult instancesFlushed = vmaFlushAllocation(m_context.allocator, frame.instances.allocation, 0, VK_WHOLE_SIZE);
    const VkResult commandsFlushed = instancesFlushed == VK_SUCCESS
        ? vmaFlushAllocation(m_context.allocator, frame.indirect.allocation, 0, VK_WHOLE_SIZE) : instancesFlushed;
    if (commandsFlushed != VK_SUCCESS)
    {
        frame.commands.clear();
        for (std::vector<DrawRun>& runs : frame.runs) { runs.clear(); }
        return InitializationResult::failure("Flushing the scene instance/command buffers failed.");
    }

    // What the Scene list became, for the panel.
    DrawStatistics& statistics = m_statistics[frameIndex];
    const std::vector<DrawRun>& sceneRuns = frame.runs[static_cast<uint32_t>(DrawList::Scene)];
    statistics.items    = static_cast<uint32_t>(sceneDraws.size());
    statistics.runs     = static_cast<uint32_t>(sceneRuns.size());
    statistics.commands = 0;
    for (const DrawRun& run : sceneRuns)
    {
        statistics.commands += run.commandCount;
        for (uint32_t c = run.firstCommand; c < run.firstCommand + run.commandCount; ++c)
        {
            statistics.largestInstance = std::max(statistics.largestInstance, frame.commands[c].instanceCount);
        }
    }
    statistics.drawCalls = m_drawMode == DrawMode::OnePerItem ? statistics.items
                         : m_drawMode == DrawMode::MultiDraw  ? statistics.runs
                                                              : statistics.commands;
    return InitializationResult::success();
}
```

<a id="ch19-draw-modes"></a>

### Attempt CH19-draw-modes: four ways, one picture

Write `RecordBatches` for all four. An indirect call wants the buffer, the place of the
first command *in bytes*, how many commands, and how far apart they are, also in bytes. In
every mode `bindRun` is called once for each run.

**Acceptance:** Checkpoint 4.

**Transfer:** how many calls would the four shadow maps of `ShadowTest.usda` take in each of
the four modes? (Section 8 brings them here.)

<details>
<summary>Hint 1: the loop stays outside</summary>

Go through the runs, bind, and only then ask for the mode.

</details>

<details>
<summary>Hint 2: bytes</summary>

`sizeof(VkDrawIndexedIndirectCommand)`, 20, is the distance. The place is that times the
number of the command.

</details>

<details>
<summary>Hint 3: one per item</summary>

A command with 5 instances becomes 5 calls with one instance each. `firstInstance` goes on by one.

</details>

<details>
<summary>Worked solution: <code>RecordBatches</code></summary>

```cpp
// SceneRenderer.cpp, inside namespace pf::vulkan_graphics (Chapter 19).
void SceneRenderer::RecordBatches(VkCommandBuffer commandBuffer, uint32_t frameIndex, DrawList list,
                                  const std::function<void(VkCommandBuffer, const DrawRun&)>& bindRun) const
{
    const FrameDraws& frame = m_frameDraws[frameIndex];
    const std::vector<DrawRun>& runs = frame.runs[static_cast<uint32_t>(list)];
    if (runs.empty()) { return; }

    // Every mesh is in these two buffers (section 4): bound once, for every command.
    const VkDeviceSize zero = 0;
    vkCmdBindVertexBuffers(commandBuffer, 0, 1, &m_vertices.buffer, &zero);
    vkCmdBindIndexBuffer(commandBuffer, m_indices.buffer, 0, VK_INDEX_TYPE_UINT32);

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
                const VkDrawIndexedIndirectCommand& command = frame.commands[c];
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
                const VkDrawIndexedIndirectCommand& command = frame.commands[c];
                vkCmdDrawIndexed(commandBuffer, command.indexCount, command.instanceCount, command.firstIndex,
                                 command.vertexOffset, command.firstInstance);
            }
            break;
        case DrawMode::Indirect:
            for (uint32_t c = run.firstCommand; c < end; ++c)
            {
                vkCmdDrawIndexedIndirect(commandBuffer, frame.indirect.buffer, c * stride, 1, stride);
            }
            break;
        case DrawMode::MultiDraw:
            vkCmdDrawIndexedIndirect(commandBuffer, frame.indirect.buffer, run.firstCommand * stride,
                                     run.commandCount, stride);
            break;
        }
    }
}
```

**The transfer.** 4 · 106 = 424 in the first three, since no two things are equal in this
file. In the last one 4 maps with 4 runs each are 16.

</details>

For the panel, `IndirectCommands` reads the commands back from the very buffer that the
graphics card reads:

```cpp
// SceneRenderer.cpp, inside namespace pf::vulkan_graphics (Chapter 19).
std::span<const VkDrawIndexedIndirectCommand> SceneRenderer::IndirectCommands(uint32_t frameIndex) const
{
    const FrameDraws& frame = m_frameDraws[frameIndex];
    if (frame.indirect.mapped == nullptr) { return {}; }
    return { static_cast<const VkDrawIndexedIndirectCommand*>(frame.indirect.mapped),
             m_statistics[frameIndex].commands };
}
```

(The CPU reads this kind of memory slowly. For eight lines that does not matter.) The panel
gets the mode and a table:

```cpp
// Demos/UsdViewer/UsdViewerDemo.cpp - file scope, above the namespace block (Chapter 19). The
// "Instancing" panel.
static void drawInstancingPanel(pf::vulkan_graphics::SceneRenderer& renderer, uint32_t frameIndex)
{
    namespace vulkan_graphics = pf::vulkan_graphics;
    ImGui::SetNextWindowPos(pf::debug_panels::uiPosition(360.0f, 200.0f), ImGuiCond_FirstUseEver);   // under "Shadows"
    pf::debug_panels::stopNextWindowAtScreenBottom();
    ImGui::SetNextWindowCollapsed(true, ImGuiCond_FirstUseEver);              // a title bar until you open it
    if (ImGui::Begin("Instancing", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        int mode = static_cast<int>(renderer.GetDrawMode());
        if (ImGui::Combo("Draw mode", &mode,
                         "One per item\0Instanced\0Indirect\0Multi-draw indirect\0"))
        {
            renderer.SetDrawMode(static_cast<vulkan_graphics::DrawMode>(mode));
        }

        const vulkan_graphics::DrawStatistics& statistics = renderer.Statistics(frameIndex);
        ImGui::Text("Draw items:      %u", statistics.items);
        ImGui::Text("Commands:        %u", statistics.commands);
        ImGui::Text("Runs:            %u", statistics.runs);
        ImGui::Text("Draw calls:      %u", statistics.drawCalls);
        ImGui::Text("Largest batch:   %u instances", statistics.largestInstance);

        // Read back from the indirect buffer itself: what the GPU will read.
        const auto commands = renderer.IndirectCommands(frameIndex);
        if (ImGui::BeginTable("commands", 5, ImGuiTableFlags_Borders))
        {
            for (const char* heading : { "indexCount", "instanceCount", "firstIndex", "vertexOffset", "firstInstance" })
            {
                ImGui::TableSetupColumn(heading);
            }
            ImGui::TableHeadersRow();
            for (size_t c = 0; c < std::min<size_t>(commands.size(), 8); ++c)
            {
                ImGui::TableNextRow();
                ImGui::TableNextColumn(); ImGui::Text("%u", commands[c].indexCount);
                ImGui::TableNextColumn(); ImGui::Text("%u", commands[c].instanceCount);
                ImGui::TableNextColumn(); ImGui::Text("%u", commands[c].firstIndex);
                ImGui::TableNextColumn(); ImGui::Text("%d", commands[c].vertexOffset);
                ImGui::TableNextColumn(); ImGui::Text("%u", commands[c].firstInstance);
            }
            ImGui::EndTable();
        }
    }
    ImGui::End();
}
```

### Checkpoint 4: 106 calls, or 4

Build, and open `ShadowTest.usda`. Go through the four modes. The calls are 106, 106, 106
and 4, and the picture does not change by a single pixel. In the table, each `firstInstance`
is one more than the one above it, and each `vertexOffset` is where that mesh begins.

---

## 7. When the GPU writes the commands

Everything in this buffer was written by the CPU. It does not have to be. In Chapter 21 a
compute shader counts how many particles are alive, and writes that number straight into
`instanceCount`. The CPU records the same call in every frame, and does not have to know how
many there are. In Chapter 26 one throws out the blades of grass that nobody sees, and
writes both the instances and their number.

**Work it out:** two things change when a shader writes the buffer. What do you need between
its writing and the draw? And at which *stage* are the commands read?

<details>
<summary>Check your answer</summary>

A barrier, because now two pieces of work on the graphics card depend on each other. The
commands are read before anything else of the draw, at a stage of their own:
`DRAW_INDIRECT`, with `INDIRECT_COMMAND_READ`. If you name only the vertex shader, the
matrices are ready, but the number of instances was read too early.

Chapter 21 has this barrier. There the buffer is also a storage buffer, lies in the graphics
card's own memory, and is there only once for all frames.

</details>

(There is one more step, `vkCmdDrawIndexedIndirectCount`: even the *number of commands*
comes from a buffer. It needs another feature, and nothing here has a use for it yet.)

---

## 8. The shadow casters, batched too

The shadow pass still draws one by one, and four times over. `PrepareDraws` can take a
second list, and all the rest is there.

**Write it:**

1. The viewer hands both lists to `PrepareDraws`. It needs only one buffer for both.
2. `ShadowDepth.vert.glsl` reads the matrix from the instance buffer. So `ShadowDrawData`
   holds only the number of the map.
3. `RecordShadows` loses its list. Its lambda calls `RecordBatches` with `DrawList::ShadowCasters`.

```cpp
// Replaces Chapter 17's: PrepareDraws has taken the casters.
[[nodiscard]] InitializationResult RecordShadows(VkCommandBuffer commandBuffer, uint32_t frameIndex,
                   const scene::Camera& camera, const glm::mat4& view, float aspect,
                   std::optional<glm::vec3> sunDirection, const ShadowSettings& settings,
                   const ShadowCasterCallback& extraCasters = {});
```

<details>
<summary>The shader, the struct and <code>RecordShadows</code></summary>

`ShadowDepth.vert.glsl`, beside its other two declarations, and in `main`:

```glsl
// Shaders/Shadows/ShadowDepth.vert.glsl - Chapter 19: the model matrix per instance.
layout(std430, set = 0, binding = 2) readonly buffer InstanceBuffer { InstanceData instances[]; };
```

```glsl
    gl_Position = shadowData.cascadeViewProjection[draw.cascade]
                * instances[gl_InstanceIndex].model * vec4(position, 1.0);
```

In place of Chapter 17's struct and its assert:

```c
/* Shaders/Include/SharedShaderTypes.h - Chapter 19 replaces Chapter 17's ShadowDrawData: the
   model matrix moved to the instance buffer. GLSL: ShadowDrawBlock. */
struct ShadowDrawData
{
    uint cascade;                       /*  0  which cascadeViewProjection to draw with */
    uint padding0;
    uint padding1;
    uint padding2;
};

#ifdef __cplusplus
    static_assert(sizeof(ShadowDrawData) == 16, "ShadowDrawData layout drifted.");
#endif
```

```cpp
// SceneRenderer.cpp, inside namespace pf::vulkan_graphics (Chapter 19). Replaces Chapter 17's.
InitializationResult SceneRenderer::RecordShadows(VkCommandBuffer commandBuffer, uint32_t frameIndex,
                                  const scene::Camera& camera, const glm::mat4& view, float aspect,
                                  std::optional<glm::vec3> sunDirection, const ShadowSettings& settings,
                                  const ShadowCasterCallback& extraCasters)
{
    if (frameIndex >= m_frameSets.size())
    {
        return InitializationResult::failure("Recording shadows with an invalid frame slot.");
    }
    // Called once per cascade, inside its rendering scope, with set 0 already bound.
    const ShadowCasterCallback drawCasters = [&](VkCommandBuffer cb, uint32_t cascade) {
        const shared::ShadowDrawData push{ .cascade = cascade, .padding0 = 0, .padding1 = 0, .padding2 = 0 };
        RecordBatches(cb, frameIndex, DrawList::ShadowCasters, [&](VkCommandBuffer runCb, const DrawRun& run) {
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
        });
    };
    return m_shadows.Record(commandBuffer, frameIndex, m_frameSets[frameIndex], camera, view, aspect,
                     sunDirection, settings, drawCasters, extraCasters);
}
```

In the viewer's `Record`, in place of the lines for shadows and of the earlier `PrepareDraws`:

```cpp
// Demos/UsdViewer/UsdViewerDemo.cpp, Record (Chapter 19): Chapter 17's shadow lines, after
// WriteLights, become these. Both lists go to PrepareDraws; RecordShadows no longer takes one.
m_scene.CollectDraws(m_shadowCasters, nullptr);
if (auto result = m_sceneRenderer.PrepareDraws(frame.frameIndex, m_draws, m_shadowCasters); !result) { return result; }
if (auto result = m_sceneRenderer.RecordShadows(commandBuffer, frame.frameIndex, camera, frameData.view, aspect,
                                               m_sceneRenderer.SunDirection(frame.frameIndex), m_shadowSettings); !result) { return result; }
m_lastFrameIndex = frame.frameIndex;   // the slot the panel's statistics come from
```

</details>

<a id="instancing-batches-checkpoint"></a>

### Checkpoint 5: the same picture, and few calls everywhere

Build, and open `ShadowTest.usda` with validation on.

- [ ] The picture is the same as at the end of Chapter 18, with its shadows, in all four modes.
- [ ] The panel says 106 items, 106 commands, 4 runs. With "Multi-draw indirect" it is 4 calls.
- [ ] Look into `LightTest.usda`, `MaterialTest.usda` and your scene from Blender. They look
      as before.
- [ ] Give a pillar a scale of −1 along X. It looks right, and there is one run more.
- [ ] Validation is silent in every mode, also when you load another file.

This is what one frame does now:

![Scene::CollectDraws makes the list of DrawItems; PrepareDraws sorts it, writes every item's matrices to the instance buffer, and makes one indirect command per run of equal items and one DrawRun per run of commands with the same material, cull mode and front face. RecordBatches binds the shared vertex and index buffers once, then per DrawRun binds its pipeline and material and issues one vkCmdDrawIndexedIndirect, and Mesh.vert.glsl reads each instance's model matrix by gl_InstanceIndex.](images/from-draw-items-to-indirect-draws.svg)

If you came for the renderer and not for files, you can stop here and go on with [Chapter 20](20-Compute-Fundamentals.md).

---

<a id="instancing-usd"></a>

# Part 2 — USD instancing, and the forest (sections 9–11; optional on the renderer route)

Open `Assets/Scenes/Forest.usda`. It is supposed to be a forest with six rocks. You see an
empty field, and the log says that a `PointInstancer` was skipped. (There is one rock, far
away in the middle. In the tree of nodes, open the second `Forest` and the `Library` in it,
pick `Rock`, and press F.) The next two sections repair that.

## 9. USD instancing, part one: `instanceable` prims

This is how the file has its rocks, much shortened. Blender writes the same for its
collection instances when you tick *Instancing*, only that its class is called `prototypes`:

```usda
class Xform "Library"
{
    def Xform "Rock"
    {
        def Cube "Body" { ... }
        def Cube "Top" { ... }
    }
}

def Xform "Rock0" (
    instanceable = true
    prepend references = </Forest/Library/Rock>
)
{
    double3 xformOp:translate = (8, 0, 0)
    float3 xformOp:rotateXYZ = (0, 0, 0)
    uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:rotateXYZ"]
}
```

A **`class`** is a pattern for others. It is never drawn itself. And `references` points to
it: "what I contain stands over there". `instanceable = true` promises that nothing in it
was changed. So all of them can share one copy.

**Work it out:** Chapter 14's importer knows nothing about all this. What does it make of
these prims? Explain what you see.

<details>
<summary>Check your answer</summary>

The class is a prim with two boxes below it, so it is drawn: that is the rock in the middle.
And `Rock0` arrives without any children, because nobody follows a reference (Chapter 13,
section 11). It is an empty node.

</details>

> **Jump:** until now you took a file as it is. Here the importer *follows* something for
> the first time: a reference to a prim in the same file. That is a tiny piece of USD's
> composition, and only a piece. It takes the children of the other prim and nothing else,
> not even its transform. It does not go into other files, and it follows only what is
> `instanceable`.

(The library can compose a file itself, with `CompositeAllArcs`. But this version loses
every `PointInstancer` on the way, and section 10 needs those.)

**Three changes in `UsdImport.cpp`.**

**First, leave out classes**, with all that is below them. The library stores in the prim's
own struct whether it is a class. (`Prim::specifier()` would be the right place to ask. In
this version it does not know for a `.usda` file. And three types are asked for, because the
class that Blender writes has none. The library calls such a prim a `Model`.)

```cpp
// UsdImport.cpp - file scope, above the namespace block (Chapter 19). Whether the prim is a
// `class` - a template, drawn only through what references it.
static bool isClassPrim(const tinyusdz::Prim& prim)
{
    if (const auto* xform = prim.as<tinyusdz::Xform>()) { return xform->spec == tinyusdz::Specifier::Class; }
    if (const auto* model = prim.as<tinyusdz::Model>()) { return model->spec == tinyusdz::Specifier::Class; }
    if (const auto* scope = prim.as<tinyusdz::Scope>()) { return scope->spec == tinyusdz::Specifier::Class; }
    return false;
}
```

```cpp
// importPrim, right after Chapter 14's inactive / Material / Shader / GeomSubset test (Chapter 19).
if (isClassPrim(prim)) { return; }   // and everything under it
```

**Second, share the meshes.** Six rocks lead to the same prims, `Library/Rock/Body` and
`Library/Rock/Top`. If each made a mesh of its own, `PrepareDraws` could not see that they
are equal. So the context remembers which mesh a prim has become, as it does for materials.
**Write it:** a map from the path to the number of the mesh, in `ImportContext` and where
`ImportUsdFile` builds it. `importPrim` looks into it before it makes a mesh, and puts in
what it has made.

<details>
<summary>The cache</summary>

```cpp
// UsdImport.cpp - Chapter 15's ImportContext gains one more cache (Chapter 19):
std::map<std::string, uint32_t> meshes = {};   // mesh prim path -> canonical scene mesh
```

```cpp
    // ImportUsdFile, where Chapter 14 builds the context (Chapter 19): the new member is named too.
    ImportContext context{
        .scene         = scene,
        .stage         = stage,
        .directory     = file.parent_path(),
        .metersPerUnit = metersPerUnit,
        .skipped       = {},
        .materials     = {},   // Chapter 15
        .textures      = {},   // Chapter 15
        .meshes        = {},   // Chapter 19
    };
```

In `importPrim`, the first question about shapes becomes the second:

```cpp
    // importPrim, the start of Chapter 14's dispatch (Chapter 19): a mesh prim reached before -
    // through another instance of the same prototype - is shared, not rebuilt.
    if (const auto shared = context.meshes.find(path); shared != context.meshes.end())
    {
        context.scene.SetMesh(node, shared->second);
    }
    else if (const auto* mesh = prim.as<tinyusdz::GeomMesh>())
```

and after the last of them:

```cpp
    // importPrim, right after the dispatch's last branch (Chapter 19): remember what was built.
    if (context.scene.GetNode(node).mesh != pf::scene::NO_COMPONENT)
    {
        context.meshes.try_emplace(path, context.scene.GetNode(node).mesh);
    }
```

</details>

**Third, follow the reference.** Where does it lead? And then the children of that prim are
imported below *this* node:

```cpp
// UsdImport.cpp - file scope, above the namespace block (Chapter 19). The prim an instanceable
// prim's internal reference points at, or nullptr. External files are not followed.
static const tinyusdz::Prim* instancePrototype(const ImportContext& context, const tinyusdz::Prim& prim,
                                               const std::string& path)
{
    const tinyusdz::PrimMeta& metas = prim.metas();
    if (!metas.has_instanceable() || !metas.get_instanceable() || !metas.references) { return nullptr; }

    for (const auto& [qualifier, references] : metas.references.value())
    {
        for (const tinyusdz::Reference& reference : references)
        {
            if (!reference.asset_path.GetAssetPath().empty())
            {
                Log::warning(std::format("{}: references another file ({}); not followed.",
                                         path, reference.asset_path.GetAssetPath()).c_str());
                continue;
            }
            if (const auto target = context.stage.GetPrimAtPath(reference.prim_path)) { return target.value(); }
        }
    }
    return nullptr;
}
```

```cpp
    // importPrim, just before Chapter 14's loop over prim.children() (Chapter 19): an instance's
    // contents are its prototype's children, under the instance's own node.
    if (const tinyusdz::Prim* prototype = instancePrototype(context, prim, path))
    {
        for (const tinyusdz::Prim& child : prototype->children())
        {
            importPrim(context, child, node, usdWorld);
        }
    }
```

**Work it out:** suppose you mirror one of the six rocks, with a scale of −1. Can it still
share the mesh?

<details>
<summary>Check your answer</summary>

Yes. The mesh is the same. That it is mirrored is only in the matrix, and the renderer looks
at that for each thing (Chapter 14, section 4). Its two boxes each get a command of their
own.

</details>

### Checkpoint 6: six rocks

Build, and open `Forest.usda`. The rock in the middle is gone, and six stand in a ring. In
"Instancing" there are 13 items: the ground, and twelve boxes of rocks. **How many commands
are there, and what is the largest batch?**

<details>
<summary>Check your answer</summary>

3 commands: the ground, all the bodies, and all the tops. The largest batch is 6. That is
the viewer's first draw with more than one instance. (If all six are in the picture. What
you do not see is not in the list.)

</details>

---

## 10. USD instancing, part two: the `PointInstancer`

A prim for each rock is fine for six. For four thousand trees USD has something else, one
prim with **lists**:

| List | What it holds, for each tree |
| --- | --- |
| `prototypes` | the patterns, here `Pine` and `Oak`. This is not a list of trees but of kinds |
| `protoIndices` | which kind it is, 0 or 1 |
| `positions` | where it stands |
| `orientations` | how it is turned: a quaternion of *half* floats, with 16 bits each |
| `scales` | how large it is |
| `ids` | a number that belongs to it. If it is missing, its place in the lists |
| `invisibleIds`, `inactiveIds` | the numbers of those that are not shown, or not even there |

**Work it out:** which transform does such a tree have? USD says: first scale, then turn,
then move, and all that inside of the instancer. What do you already have that does exactly
this?

<details>
<summary>Check your answer</summary>

A node with a `Transform`, below the node of the instancer. So each tree gets a node, and
below it hangs what its kind contains. The meshes are shared by section 9's cache.

</details>

With its kind, its trunk and its crown each tree makes four nodes, 16,384 in all. That is no
problem: they do not move, so none of their matrices is computed again (Chapter 12). And you
can select a single tree and move it. For a million blades of grass it would be far too
much. Chapter 25 does that another way.

<a id="ch19-forest"></a>

### Attempt CH19-forest: four thousand nodes

```cpp
static void importPointInstancer(ImportContext& context, const tinyusdz::GeomPointInstancer& instancer,
                                 pf::scene::NodeIndex node, const glm::dmat4& usdWorld, const std::string& path);
```

- `instancer.prototypes` is a relationship with one path or several: `is_path()`,
  `targetPath`, `targetPathVector`. `context.stage.GetPrimAtPath` finds the prims.
- The lists are read like every attribute. A helper saves you from writing it six times:

  ```cpp
  auto read = [](const auto& attribute, auto& values) {
      if (const auto value = attribute.get_value()) { value.value().get_default(&values); }
  };
  ```

  `inactiveIds` is different. It cannot change over time, so its `get_value()` is the list
  itself, without a `get_default`.

- For each entry of `protoIndices` make a node, called `Instance` and its number, with its
  place, its turn and its size. A list may be missing or too short. Then that part stays as
  it is in a new `Transform`.
- `tinyusdz::value::half_to_float` turns a half float into a float. A quaternion of the
  library has `real` and `imag[3]`, and GLM's constructor wants the real part first.
- What is invisible gets a node that is hidden. What is inactive gets none.
- `importPrim` brings in the kind, below this node. A number that belongs to no kind is
  counted, and warned about once.
- In `importPrim` the instancer gets a branch that **returns**. Why must its children not be
  imported as usual?
- If the log still says that it was skipped: which function decides what has a transform at all?

**Acceptance:** Checkpoint 7.

**Transfer:** `importPrim` calls this function, and it calls `importPrim`. What does C++
want from you for that?

<details>
<summary>Hint 1: looking up in a list of numbers</summary>

For each of 4,000 trees you ask whether its number is in `invisibleIds`. Put those into a
`std::set` first.

</details>

<details>
<summary>Hint 2: the matrix that you hand on</summary>

`importPrim` wants the world matrix of the parent, in USD's own world. That is `usdWorld`
times the tree's own matrix.

</details>

<details>
<summary>Hint 3: its children</summary>

They are the kinds. If the walk went on into them, one pine and one oak would stand at the
instancer's own place.

</details>

<details>
<summary>Worked solution: <code>importPointInstancer</code></summary>

`UsdImport.cpp` includes `<set>`. Above `importPrim`:

```cpp
// UsdImport.cpp - file scope, above importPointInstancer (Chapter 19): Chapter 14's importPrim,
// declared, so the two functions that call each other can both be defined.
static void importPrim(ImportContext& context, const tinyusdz::Prim& prim, pf::scene::NodeIndex parent,
                       const glm::dmat4& parentUsdWorld);
```

```cpp
// UsdImport.cpp - file scope, above the namespace block (Chapter 19). A UsdGeomPointInstancer:
// one node per instance under `node`, holding its prototype's nodes - whose meshes the mesh
// cache shares between instances.
static void importPointInstancer(ImportContext& context, const tinyusdz::GeomPointInstancer& instancer,
                                 pf::scene::NodeIndex node, const glm::dmat4& usdWorld, const std::string& path)
{
    std::vector<const tinyusdz::Prim*> prototypes;
    if (instancer.prototypes)
    {
        const tinyusdz::Relationship& relationship = instancer.prototypes.value();
        const std::vector<tinyusdz::Path> targets = relationship.is_path()
            ? std::vector<tinyusdz::Path>{ relationship.targetPath } : relationship.targetPathVector;
        for (const tinyusdz::Path& target : targets)
        {
            const auto prim = context.stage.GetPrimAtPath(target);
            prototypes.push_back(prim ? prim.value() : nullptr);
        }
    }

    // Every per-instance array, at the default time; an unauthored one stays empty.
    std::vector<int32_t>                   protoIndices;
    std::vector<tinyusdz::value::point3f>  positions;
    std::vector<tinyusdz::value::quath>    orientations;
    std::vector<tinyusdz::value::float3>   scales;
    std::vector<int64_t>                   ids;
    std::vector<int64_t>                   invisibleIds;
    std::vector<int64_t>                   inactiveIds;
    auto read = [](const auto& attribute, auto& values) {
        if (const auto value = attribute.get_value()) { value.value().get_default(&values); }
    };
    read(instancer.protoIndices, protoIndices);
    read(instancer.positions, positions);
    read(instancer.orientations, orientations);
    read(instancer.scales, scales);
    read(instancer.ids, ids);
    read(instancer.invisibleIds, invisibleIds);
    if (const auto inactive = instancer.inactiveIds.get_value()) { inactiveIds = inactive.value(); }

    const std::set<int64_t> invisible(invisibleIds.begin(), invisibleIds.end());
    const std::set<int64_t> inactive(inactiveIds.begin(), inactiveIds.end());
    uint32_t badIndices = 0;
    for (size_t i = 0; i < protoIndices.size(); ++i)
    {
        const int64_t id = i < ids.size() ? ids[i] : static_cast<int64_t>(i);
        if (inactive.contains(id)) { continue; }

        const int32_t prototype = protoIndices[i];
        if (prototype < 0 || static_cast<size_t>(prototype) >= prototypes.size() || prototypes[prototype] == nullptr)
        {
            ++badIndices;
            continue;
        }

        pf::scene::Transform local;
        if (i < positions.size())
        {
            local.translation = glm::vec3(positions[i].x, positions[i].y, positions[i].z);
        }
        if (i < orientations.size())
        {
            const tinyusdz::value::quath& q = orientations[i];
            local.rotation = glm::normalize(glm::quat(tinyusdz::value::half_to_float(q.real),
                                                      tinyusdz::value::half_to_float(q.imag[0]),
                                                      tinyusdz::value::half_to_float(q.imag[1]),
                                                      tinyusdz::value::half_to_float(q.imag[2])));
        }
        if (i < scales.size())
        {
            local.scale = glm::vec3(scales[i][0], scales[i][1], scales[i][2]);
        }

        const pf::scene::NodeIndex instance =
            context.scene.AddNode(std::format("Instance{}", id), node, local);
        if (invisible.contains(id)) { context.scene.SetVisible(instance, false); }
        importPrim(context, *prototypes[prototype], instance, usdWorld * glm::dmat4(local.Matrix()));
    }
    if (badIndices > 0)
    {
        Log::warning(std::format("{}: {} instances name no usable prototype; skipped.", path, badIndices).c_str());
    }
}
```

The instancer has a transform of its own, so `asXformable` gets

```cpp
// UsdImport.cpp, in asXformable (Chapter 19):
if (const auto* instancer = prim.as<tinyusdz::GeomPointInstancer>()) { return instancer; }
```

and `importPrim`, beside camera and lights:

```cpp
    // importPrim's dispatch (Chapter 19), beside the camera and light branches.
    else if (const auto* instancer = prim.as<tinyusdz::GeomPointInstancer>())
    {
        importPointInstancer(context, *instancer, node, usdWorld, path);
        return;   // its children are its prototypes: imported only through its instances
    }
```

**The transfer.** One of them has to be declared before the other one is written. That is
what the first piece does.

</details>

<details>
<summary>What this importer does not read</summary>

Newer files may have `orientationsf`, turns in full floats. This version of the library does
not know them. And USD writes `inactiveIds` as metadata, while this library looks for an
attribute of that name. So in a file from another program they are not found. `Forest.usda`
has neither.

</details>

---

## 11. The forest

`Forest.usda` has 4,096 trees in two kinds, each turned and sized at random. Every 97th is
invisible. A tree is two boxes, so that there are few triangles and many draws.

**Work it out**, with the whole forest in the picture. 43 trees are hidden. How many items
are there? How many commands? How many runs? (Bark, leaves, stone and ground are the four
materials.)

<details>
<summary>Check your answer</summary>

4,053 trees with two boxes each are 8,106 items. With the ground and the twelve boxes of
rocks that is 8,119.

Commands: a trunk and a crown for each of two kinds, a body and a top of the rocks, the ground: 7.

Runs: one for each material, 4. So the forest is drawn in **four calls**.

</details>

### Checkpoint 7: the forest

Build, and open `Forest.usda`.

- [ ] There is the forest, with 7 commands and 4 runs. In a window of 1280 × 720 there are
      8,118 items and not 8,119: at the near left one trunk is just outside of the picture,
      and its crown is not. Chapter 12 looks at each box by itself. ("Prepared cull" says
      `1 / 8119`.)
- [ ] Turn away from most of it. Items and instances go down. The calls stay at four as long
      as something of each material is in the picture. Without a rock there are three.
- [ ] Select a tree in the tree of nodes. (There are a few of them.) Move it: only this one
      moves. Then make one of the invisible ones visible.
- [ ] Give one of the trees a scale of −1 along X. Now there are 9 commands and 6 calls: its
      trunk and its crown have the other front face, and they have two materials.
- [ ] The trees in front throw shadows. Those at the back do not, for shadows end at 120 m
      (Chapter 17), and the last trees are 181 m away. Set "Distance (m)" to 200.
- [ ] Go through the four modes. The picture stays, and the calls go from 8,118 to 7, 7 and 4.

**Does it get faster?** Build Release for this, and choose `VK_PRESENT_MODE_IMMEDIATE_KHR`
in "Frame", if it is there. Otherwise you only read how often your screen shows a picture
(Chapter 7). It may be less than you think. Fewer calls save time on the *CPU*. The graphics
card draws the same triangles as before, and if it is the slower of the two, nothing
changes. Chapter 21, section 8 measures its part.

---

## Exit check

Run the viewer under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses). If you stopped after section
8, [checkpoint 5](#instancing-batches-checkpoint) and the question about the feature are yours.

- [ ] Checkpoints 5 and 7 are still true.
- [ ] No rock stands at the origin, and every 97th tree is missing.
- [ ] **Is the feature really needed?** For one run, set `drawIndirectFirstInstance` to
      `VK_FALSE` in `CreateDevice`. Open `ShadowTest.usda`. Validation says nothing. Now
      switch on GPU-assisted validation, with `VK_LAYER_GPUAV_ENABLE=1` in the environment.
      It reports `VUID-VkDrawIndexedIndirectCommand-firstInstance-00554` with the first
      frame. (The first two modes hand `firstInstance` over in the call. They need no
      feature.) Put it back.
- [ ] The scenes of Chapters 15 to 18 look as they did.

Next on the graphics route: [20 — Compute Fundamentals](20-Compute-Fundamentals.md). If you want to save scenes and
edit their materials in the inspector, take [45 — Scene Documents And Typed Properties](45-Scene-Documents-And-Properties.md)
first. What little it needs from Chapter 23 it brings along.

---

## Appendix A — `make_forest.py`

`Assets/Scenes/make_forest.py` writes the forest, with plain Python 3. A number behind it is
the number of trees on each side, 64 if you give none.

| Prim | What it is | What it tests |
| --- | --- | --- |
| `Materials` | `Bark`, `Leaves`, `Stone` and `Ground`, all `UsdPreviewSurface`, opaque and single-sided | four materials, so four runs |
| `Library/Rock` | a `class Xform` holding two boxes, `Body` and `Top`, in `Stone` | a class is never drawn by itself (section 9) |
| `Rock0` to `Rock5` | `Xform`s with `instanceable = true`, each referencing `Library/Rock`, in a ring of radius 8 m, each turned about +Y by its place on the ring | scene-graph instancing and the mesh cache (section 9): twelve rock boxes, two meshes |
| `Ground` | a 160 m square quad, `Ground` | one more command |
| `Camera` | 24 mm on 24 mm of film, 60 m up and 110 m back, tipped down 30° | the whole forest in view |
| `Trees` | a `PointInstancer` of 4096 trees on a jittered grid 2 m apart (±0.6 m), each with a random turn about +Y (as half-float quaternions), a random scale of 0.7 to 1.3 (taller by a further 0.8 to 1.4), and a random prototype, `Pine` or `Oak` | the instancer (section 10), `orientations` as half floats, 4053 visible trees of two kinds |
| `Trees/Prototypes/Pine`, `Oak` | a box trunk under a box crown each, in `Bark` and `Leaves`, under the instancer | prototypes drawn only through their instances: four tree meshes |
| `invisibleIds` | every 97th tree, 43 of them | hidden instances (exit check) |
