# 63 — Things That End, page 2: what the graphics card still reads

**Chapter 63's pages:** [1. Sections 1 to 4 — Nodes that end](63-Things-That-End.md) · **2. Sections 5 to 8 —
What the graphics card still reads**.

On page 1 everybody who kept a node was told, or could ask. The graphics card can do
neither. It has never heard of a node. It reads buffers, and nobody tells it that a rock has
hit. On this page every rock gets a mesh of its own, and gives it back.

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 5, end of section 5 | A shape for each rock, and its end | All numbers come back. And the log? |
| 6, end of section 6 | One line, and then something better | The log, once more |
| 7, section 7 | Nothing | Every number, explained |

**Prerequisites:**

- [Page 1](63-Things-That-End.md), with its test at stage 4.
- Chapter 4: [two frames in flight](04-Commands-And-Synchronization.md#2-frames-in-flight) (section 2) and [the frame, in order](04-Commands-And-Synchronization.md#4-the-frame-in-order) (section 4).
  Have `drawFrame` open.
- Chapter 8: a buffer's way to the card and `immediateSubmit` ([section 2](08-Resources-And-Descriptors.md#2-a-buffer-end-to-end)), and the
  allocator, VMA ([section 7](08-Resources-And-Descriptors.md#7-switch-to-vma-now)).
- [Chapter 11, section 11](11-Meshes.md#11-scenerenderer-draws-meshes): `SceneRenderer` and its meshes.
- [Chapter 6, section 8](06-Shaders-And-Pipelines.md#8-when-the-second-pipeline-arrives): its last paragraph describes the queue that section 6 builds.

## Where this page's code goes

| File | What sections 5 and 6 do there |
| --- | --- |
| `VulkanGraphics/VulkanResources.h`, `.cpp` | Section 5: how much memory is in use. Section 6: a pointer |
| `VulkanGraphics/SceneRenderer.h`, `.cpp` | A mesh comes, and a mesh goes |
| `Scene/Scene.h`, `Scene.cpp` | Section 5: the same for the scene's own copy |
| `Demos/SceneGraph/SceneGraphDemo.h`, `.cpp` | Section 5: a rock owns its mesh |
| **New:** `VulkanGraphics/DeletionQueue.h`, `.cpp` | Section 6 |
| `VulkanGraphics/VulkanRenderer.h`, `.cpp` | Section 6: five lines |

---

## 5. A shape of its own

All rocks look alike, because all their nodes show one mesh. `makeRock` can do more: another
number gives another rock.

First you need numbers that you can trust. VMA knows what it has given out. In
`VulkanResources.h`, at the end of the namespace, and in `VulkanResources.cpp`, with
`<array>`:

```cpp
// Chapter 63. What VMA has given out and not got back, over all of the GPU's heaps.
struct MemoryNumbers
{
    uint32_t     allocations = 0;
    VkDeviceSize bytes       = 0;
};
MemoryNumbers memoryInUse(const VulkanContext& context);
```

```cpp
MemoryNumbers memoryInUse(const VulkanContext& context)
{
    std::array<VmaBudget, VK_MAX_MEMORY_HEAPS> heaps{};   // the GPU has fewer: the others stay at 0
    vmaGetHeapBudgets(context.allocator, heaps.data());

    MemoryNumbers all;
    for (const VmaBudget& heap : heaps)
    {
        all.allocations += heap.statistics.allocationCount;
        all.bytes       += heap.statistics.allocationBytes;
    }
    return all;
}
```

In `DrawPanel`, below "Nodes":

```cpp
        ImGui::Text("Meshes: %zu", m_scene.MeshCount());
```

```cpp
        const vulkan_graphics::MemoryNumbers memory = vulkan_graphics::memoryInUse(m_context.vulkan);
        ImGui::Text("GPU: %u allocations, %.2f MB", memory.allocations, static_cast<double>(memory.bytes) / 1.0e6);
```

### The scene says which place

A mesh lives twice. The scene keeps its vertices on the CPU, and `SceneRenderer` keeps its
buffers on the card. A `DrawItem` has one number, and it has to mean the same mesh in both.
So far that came by itself: `Setup` added them all, in the same order. Now they come one at
a time, and later in any order.

So the scene chooses the place, and the renderer's copy follows. In `SceneRenderer.h`, below
`AddMaterial`:

```cpp
    // Chapter 63: meshes that come and go while the program runs. The scene says which place.
    [[nodiscard]] InitializationResult PutMesh(uint32_t index, const scene::MeshData& mesh);   // uploads and waits
```

**Write it:** `PutMesh`. It uploads first. If that fails, nothing has changed. The place may
lie far behind the last one, and `RecordDraws` passes over places without buffers.

<details>
<summary>One way to write it</summary>

```cpp
InitializationResult SceneRenderer::PutMesh(uint32_t index, const scene::MeshData& mesh)
{
    GpuMesh uploaded;
    if (auto result = uploadMesh(m_context, mesh, uploaded); !result) { return result; }
    if (index >= m_meshes.size()) { m_meshes.resize(index + 1); }   // places in between stay empty; RecordDraws skips them
    m_meshes[index] = std::move(uploaded);
    return InitializationResult::success();
}
```

</details>

In the demo's `Setup` the loop over the meshes becomes:

```cpp
    // Under the scene's own numbers, so that a DrawItem's mesh and material
    // indices mean the same thing to the scene renderer as they do to the scene.
    for (uint32_t mesh = 0; mesh < m_scene.MeshCount(); ++mesh)
    {
        if (auto result = m_sceneRenderer.PutMesh(mesh, m_scene.GetMesh(mesh).data); !result) { return result; }
    }
```

A rock now remembers its mesh, and the demo remembers the rocks' color. `m_rockMesh` goes,
and its line in `BuildScene`, too:

```cpp
    // Chapter 63: a rock on its way. It owns its mesh.
    struct Rock
    {
        scene::NodeHandle node;
        scene::NodeHandle target;
        uint32_t          mesh = scene::NO_COMPONENT;
    };
```

```cpp
    uint32_t                      m_rockColor   = 0;
```

```cpp
    m_rockColor                = m_scene.AddMaterial({ .name = "Rock",   .baseColor = { 0.30f, 0.24f, 0.18f, 1.0f } });
```

And `ThrowRock` makes the mesh before it makes the node:

```cpp
void SceneGraphDemo::ThrowRock(const scene::Transform& from, scene::NodeIndex target)
{
    // No two rocks are alike, so each has a mesh of its own. The scene says which place, and the renderer's copy follows.
    ++m_thrown;
    const uint32_t mesh = m_scene.AddMesh("Rock", withMaterial(makeRock(m_thrown), m_rockColor));
    if (auto uploaded = m_sceneRenderer.PutMesh(mesh, m_scene.GetMesh(mesh).data); !uploaded)
    {
        m_storm  = false;           // or it would fail again in every frame
        m_notice = uploaded.message();
        return;
    }

    const scene::NodeIndex parent = groupNode(m_scene, m_rocksNode, "Rocks");
    const glm::vec3        start  = from.translation + from.Forward() - 0.4f * from.Up();   // below the camera, a little ahead
    const scene::NodeIndex node   = m_scene.AddNode("Rock " + std::to_string(m_thrown), parent,
        { .translation = seenFrom(m_scene, parent, start) });
    m_scene.SetMesh(node, mesh);
    m_rocks.push_back({ .node = m_scene.HandleOf(node), .target = m_scene.HandleOf(target), .mesh = mesh });
}
```

Build and run. **Before you throw:** the panel says "Meshes: 5" and "GPU: 14 allocations".
Which 14 are they? By how much will one rock change the two numbers? A rock has 100
triangles, and no two of them share a corner. How many bytes is that?

<details>
<summary>Check your answers</summary>

Two buffers for each of the five meshes. The two images that the scene is drawn into, one
for the color and one for the depth. And the `FrameData` buffer, once for each frame in
flight. (ImGui gets its memory without VMA.)

A rock adds one mesh and two allocations: 300 vertices of 48 bytes and 300 indices of 4
bytes, together 15,600 bytes. The card may round that up. The staging buffer is gone again
before you can see it.

</details>

Now tick **Storm** for a while, and untick it. No two rocks are alike. The nodes come back,
and the other two numbers do not.

### When does a mesh end?

**Work it out.** There are two rules that you could take:

- A mesh ends by itself, as soon as no node shows it any more.
- A mesh ends when its owner says so.

Try both on the boxes. They share one mesh, and `m_boxMesh` keeps its number for the next
box. What happens under each rule when the last box has been hit, and then somebody presses
"Add a box"?

<details>
<summary>Check your answer</summary>

Under the first rule the box's mesh ends with the last box. The next rock takes the place,
and a box that comes after it looks like that rock. You have met this fault before: a number
was kept, and the place was used again. Mesh numbers have no generation.

They need none, if each mesh has **one owner**. A rock owns its mesh, and lets go of it when
it ends. The boxes' mesh belongs to the demo, and stays. So the second rule.

</details>

**Write it,** the scene's half. It is the same as for the nodes: a list of free places,
`AddMesh` takes from it, and `RemoveMesh` puts a place there. In `Scene.h`, below
`RemoveRequested`, and below `m_freeNodes`:

```cpp
    void        RemoveMesh(uint32_t mesh);           // its owner says so; no node may show it any more
    std::size_t LiveMeshCount() const { return m_meshes.size() - m_freeMeshes.size(); }
```

```cpp
    std::vector<uint32_t>   m_freeMeshes;
```

A mesh that ends twice would be on the list twice, and two new meshes would share a place.
And a node that still shows it is a mistake, too. Two asserts can find both. How do you see
that a place is empty? And think of what each of them costs, if a thousand meshes end at
once: this project's asserts run in Release, too.

<details>
<summary>One way to write it</summary>

```cpp
uint32_t Scene::AddMesh(std::string name, MeshData data)
{
    const Aabb bounds = computeBounds(data);
    Mesh       mesh{ .name = std::move(name), .data = std::move(data), .bounds = bounds };
    if (m_freeMeshes.empty())
    {
        m_meshes.push_back(std::move(mesh));
        return static_cast<uint32_t>(m_meshes.size() - 1);
    }
    const uint32_t index = m_freeMeshes.back();
    m_freeMeshes.pop_back();
    m_meshes[index] = std::move(mesh);
    return index;
}
```

```cpp
void Scene::RemoveMesh(uint32_t mesh)
{
    assert(!m_meshes.at(mesh).data.indices.empty() && "RemoveMesh: it has ended already");   // an empty place has none
#ifdef PF_DEBUG
    // Only in Debug: this walks over all nodes, and an assert runs in Release, too.
    assert(std::none_of(m_nodes.begin(), m_nodes.end(), [&](const Node& node) { return node.mesh == mesh; })
        && "RemoveMesh: a node still shows it");
#endif
    m_meshes[mesh] = {};
    m_freeMeshes.push_back(mesh);
}
```

An empty place has a mesh without indices, so the first assert needs only one look. The
second goes through all nodes. So it is for Debug only.

</details>

The renderer's half destroys the buffers. In `SceneRenderer.h`, below `PutMesh`, and in the `.cpp`:

```cpp
    void RemoveMesh(uint32_t index);   // the place is empty now
```

```cpp
void SceneRenderer::RemoveMesh(uint32_t index)
{
    if (index >= m_meshes.size() || m_meshes[index].vertexBuffer.buffer == VK_NULL_HANDLE) { return; }
    destroyMesh(m_context, m_meshes[index]);   // for now at once. It leaves an empty place
}
```

In `PutMesh`, above the last assignment. A place may be full, and then its buffers would be lost:

```cpp
    RemoveMesh(index);                                              // what was there before, if anything
```

**Work it out:** choose another demo, and come back, after some rocks have hit. `Setup`
uploads every mesh of the scene again. What does it find in an empty place, and what does
`uploadMesh` say to that?

<details>
<summary>Check your answer</summary>

It finds a mesh without vertices. `uploadMesh` refuses that, `Setup` fails, and the renderer
takes the demo off the screen. So the loop passes over empty places. As its first line:

```cpp
        if (m_scene.GetMesh(mesh).data.indices.empty()) { continue; }   // Chapter 63: an empty place
```

</details>

Now the rock lets go of what it owns. If its upload has failed, no node will ever show the
mesh. So in `ThrowRock`, above `m_storm = false`:

```cpp
        m_scene.RemoveMesh(mesh);   // no node shows it yet
```

**And under Storm?** What has been made there for this rock, before `ThrowRock` was called?
Who ends it, if the rock never comes?

<details>
<summary>Check your answer</summary>

Its box. `AddBox` has made it for this rock alone, and now nobody flies to it. `ThrowRock`
cannot end it: it does not know whether its target is such a box, or something that you have
picked. The storm knows. So in `Update` it looks whether the upload has switched it off:

```cpp
    if (m_storm && m_rocks.size() < 64)
    {
        const scene::NodeIndex box = AddBox();
        ThrowRock(pose, box);
        if (!m_storm) { m_scene.RemoveLater(m_scene.HandleOf(box)); }   // the upload has failed: no rock comes for this box
    }
```

</details>

**And where does a rock's mesh end?** Not at the hit: somebody may have hung the rock on a
box, and the box was hit by another one. Which of your functions sees *every* rock whose
node is gone?

<details>
<summary>Check your answer</summary>

`EndThings`, in its `erase_if`:

```cpp
void SceneGraphDemo::EndThings()
{
    const std::size_t stayed = m_scene.RemoveRequested();
    if (stayed > 0) { m_notice = "A node stays: it is the root, the camera you look through, or something that this camera hangs on."; }

    // A rock may also have ended with something it hung on. No other node shows its mesh, so that ends here, too.
    std::erase_if(m_rocks, [&](const Rock& rock) {
        if (m_scene.Find(rock.node) != scene::INVALID_NODE) { return false; }
        m_sceneRenderer.RemoveMesh(rock.mesh);
        m_scene.RemoveMesh(rock.mesh);
        return true;
    });

    // Whoever keeps an index asks now, while the places are still empty.
    scene::forgetRemoved(m_scene, m_editor);
    if (!m_scene.IsAlive(m_controlledCamera)) { m_controlledCamera = scene::INVALID_NODE; }
}
```

The order counts: first the nodes, then the meshes. The other way round `RemoveMesh` would
find a node that still shows its mesh.

</details>

In the panel, the line about meshes says more now:

```cpp
        ImGui::Text("Meshes: %zu in %zu places", m_scene.LiveMeshCount(), m_scene.MeshCount());
```

### Checkpoint 5: one rock at a time

Raise the test's stage to 5, build all in Debug, and run both. The test says `PASS: things
that end, stage 5 (347424 checks)`.

**Predict** before you throw: on page 1 the validation layer was silent when nodes ended.
Now buffers end, too. Will it stay silent? If not, which of your calls will it name?

Click on Box 3, which is in view, and throw **one** rock. Wait until it has hit. Look at the
numbers, and then at the log. (If you have started with F5, the debugger stops at the
message. Go on with F5.)

<details>
<summary>What you see</summary>

There are 5 meshes and 14 allocations again. (Of the 28 nodes 27 are left, because Box 3 is
gone.) And the log has an error:

```text
VUID-vkDestroyBuffer-buffer-00922
```

You have destroyed a buffer that a submitted command still uses, in `destroyMesh`. The
message comes for the rock's vertices, and for its indices. The picture shows nothing wrong.
It may go well a thousand times on your card, and crash on another one.

The nodes were no trouble, because the card has never seen one. It gets commands, and in
those stand buffers.

Is there no message? Then the rock was out of the picture just before it hit. Throw at
something that stays in view.

</details>

---

## 6. Who still reads it?

No node shows the mesh, and no list of draws names it. In this frame nobody will draw it.
And still it is in use.

**Work it out on paper.** There are two frames in flight. Frame 8 uses slot 0, frame 9 slot
1, frame 10 slot 0 again, and so on. The rock hits in `Update` of frame 10. `drawFrame` of
frame 10 comes after that, and begins with the wait for its slot's fence.

1. Which frames have drawn the rock, at last?
2. At the moment when `Update` of frame 10 runs, which fence was the last one that you
   waited for? Which frames are surely done then?
3. After which wait can you be sure that nobody reads the rock's buffers any more?

<details>
<summary>Check your answers</summary>

1. All up to frame 9. Frame 10 will not.
2. That of frame 7, at the beginning of frame 9's `drawFrame`. So 7 and all before it are
   done. Frames 8 and 9 may both be running.
3. After the wait for frame 9's fence. That is the one at the beginning of frame 11. A fence
   covers its own frame, and also everything that was submitted before it on the same queue.
   So then frame 8 is done, too.

</details>

**And one more:** start again, without F5, and tick **Storm**. The message comes ten times,
and then the layer says that it will not repeat it. Take that as "and so on". But it does
not come in every frame in which something ends. Look at what `PutMesh` does, and find out
in which.

<details>
<summary>Check your answer</summary>

`PutMesh` uploads, and `immediateSubmit` waits for a fence. That fence covers all older
frames, too. So in a frame in which a rock is thrown, frames 8 and 9 are done by the time
`EndThings` runs. The mistake is still there. It is only hidden by a wait that somebody else
does. With 64 rocks in the air nobody throws, and the message comes.

</details>

### The simple way

You have waited for the card before, when the window changes its size and when another file
comes. In `RemoveMesh`, above `destroyMesh`:

```cpp
    (void)requireSafeDeviceIdle(m_context.device, "removing a mesh");   // for now
```

Build, and throw. The log is silent.

**Work it out:** then why not leave it like that? What does the card do in that moment, and
what does the CPU do?

<details>
<summary>Check your answer</summary>

`vkDeviceWaitIdle` comes back when the card has nothing left to do. Until then your program
stands still. And when it goes on, the card has nothing to do either, until the next frame
has been recorded. So for a moment the two work one after the other, as in the first drawing
of Chapter 4, section 2. The frames in flight are there to avoid that.

For another file or another size that is fine: it is rare, and it is one line. For every hit
in a storm it is not. In this small scene you may not feel it. In a large one each hit could
be a hitch, because the wait lasts as long as the card still has work.

</details>

Take the line out again.

### A queue

You do not need to wait *more* than you do already. Every frame waits for a fence anyway.
You only have to keep the buffers until the right one has been waited for. What is kept is a
function that destroys them. `Destroy` is a short name for the type of such a function:

```cpp
class DeletionQueue
{
public:
    using Destroy = std::function<void()>;

    void Later(Destroy destroy);
    void Collect(uint32_t frameIndex);
    void Flush();
    std::size_t Waiting() const;
};
```

<a id="ch63-queue"></a>

### Attempt CH63-queue: when may a buffer go?

Write the class, in `VulkanGraphics/DeletionQueue.h` and `.cpp`, in `pf::vulkan_graphics`.
Then find its place in `drawFrame`. There is no Vulkan call in it.

- `Later` takes a function that destroys something. It does not call it.
- `Collect` is called by the renderer, once for each frame, with that frame's slot. It calls
  the functions for which it is *proven* that no frame reads their things any more.
- A thing may be handed in during `Update`. It may also be handed in while the frame is
  being recorded, and then this very frame may still read it.
- `Flush` is for the end of the program. The device is idle, and everything goes now. A
  function may hand in another one while it runs, and that has to go, too.
- `Waiting` says how many are still there.
- Sometimes `drawFrame` gives up after its wait, because there is no picture to draw into.
  It submits nothing, and comes again with the same slot. From which line on is it certain
  that this frame will be submitted, if nothing fails?

**Acceptance:** Checkpoint 6, without the line that waits. And the supplied test at stage 6:
it plays the graphics card, with 20,000 frames, some of them skipped.

**Transfer:** the rock of frame 10 could go in frame 11. In which frame does it go in your
version? What would you have to give up to have it one frame earlier?

<details>
<summary>Hint 1: a list for each slot</summary>

A slot's fence is waited for each time the slot comes round. So keep a list for each slot:
what was handed in before that slot's frame was submitted. When the slot comes round again,
its fence has been waited for.

</details>

<details>
<summary>Hint 2: one more list</summary>

In `Update` nobody has told the queue which slot is next. So what is handed in goes on a
list of its own, until `Collect` comes with a number.

</details>

<details>
<summary>Hint 3: two things, in which order?</summary>

`Collect` has to empty the slot's list, and to put the new ones there. Play both orders with
frame 10 on paper. In one of them the rock goes in frame 10, after the wait for frame 8.

</details>

<details>
<summary>Worked solution: <code>DeletionQueue</code>, and its line in <code>drawFrame</code></summary>

```cpp
// Source/PillowFort/VulkanGraphics/DeletionQueue.h
#pragma once

#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

namespace pf::vulkan_graphics {

// What frames in flight may still read. It is destroyed when the last of them is done. Functions, not buffers, so that
// anything can wait here, a pipeline too. A function brings copies of the handles it destroys.
class DeletionQueue
{
public:
    using Destroy = std::function<void()>;

    void Later(Destroy destroy);
    void Collect(uint32_t frameIndex);   // once for every frame that will be submitted, after its slot's fence wait
    void Flush();                        // the device is idle: everything goes now
    std::size_t Waiting() const;

private:
    std::vector<Destroy>                               m_new;       // since the last Collect
    std::array<std::vector<Destroy>, FRAMES_IN_FLIGHT> m_waiting;   // until this slot's turn comes again
};

} // namespace pf::vulkan_graphics
```

```cpp
// Source/PillowFort/VulkanGraphics/DeletionQueue.cpp
#include "PillowFort/VulkanGraphics/DeletionQueue.h"

#include <utility>

namespace pf::vulkan_graphics {

void DeletionQueue::Later(Destroy destroy)
{
    m_new.push_back(std::move(destroy));
}

void DeletionQueue::Collect(uint32_t frameIndex)
{
    // These were put here when this slot last began a frame. That frame's fence has signaled, and a fence covers all
    // that was submitted before it, too: no frame that could read them is left.
    std::vector<Destroy>& done = m_waiting[frameIndex];
    for (const Destroy& destroy : done) { destroy(); }
    done.clear();

    // The new ones may still be read by the other slots' frames, and by this one. They wait for its fence.
    std::swap(done, m_new);
}

void DeletionQueue::Flush()
{
    // Slot after slot until nothing waits: a function may put something new into the queue while it runs.
    for (uint32_t slot = 0; Waiting() > 0; slot = (slot + 1) % FRAMES_IN_FLIGHT) { Collect(slot); }
}

std::size_t DeletionQueue::Waiting() const
{
    std::size_t count = m_new.size();
    for (const std::vector<Destroy>& slot : m_waiting) { count += slot.size(); }
    return count;
}

} // namespace pf::vulkan_graphics
```

In `VulkanRenderer.cpp`, in `drawFrame`, above "3. Recycle and record":

```cpp
    // Chapter 63: there is an image, so this frame will be submitted. Step 1 has waited for this slot's last one.
    m_deletionQueue.Collect(m_frameIndex);
```

Why not directly after the wait for the fence? Because a skipped frame goes through there,
too. Then `Collect(0)` runs twice on *one* old fence. The first run puts the rock on the
list, and the second destroys it, while frame 9 still reads. Below the acquire each call
belongs to one submit, and so every line from there down to the submit would do. (Today
`recreateSwapchain` waits for the device in that case, and so it would go well. By luck.)

**The transfer.** Frame 10 puts it on the list of slot 0, and frame 12 destroys it, after
the wait for frame 10. To have it in frame 11 it must go on the list of the slot that was
recorded *last*: that of frame 9. That is right for everything handed in during `Update`. It
is wrong for what is handed in while frame 10 is recorded, because frame 10 may read it. One
frame more is a small price for one rule without an exception.

Here is the rock of frame 10 once more, from the hit to its end. The graphics card is busy
all the time here:

![Time line of frames 10 to 12 with two frames in flight. In Update of frame 10 the rock hits, and its buffers are handed to Later, while the graphics card runs frame 8. Frames 8 and 9 may read them. After the wait for the fence of frame 8, Collect moves them to the list of slot 0. After the wait for the fence of frame 9, in frame 11, no frame reads them any more, but Collect looks only at the list of slot 1. After the wait for the fence of frame 10, in frame 12, Collect empties the list of slot 0 and destroys them.](images/a-buffer-between-its-two-ends.svg)

</details>

> **Memory:** a place in a list of nodes is free as soon as the node has ended. A place that
> the graphics card reads is free only when the last frame that reads it is done. So a
> buffer has two ends: the one when you let go, and the one when its memory comes back. The
> queue is what lies between them.

### Hand it round

The queue belongs to the renderer, and everybody who makes things on the card gets a pointer
to it, in the context that they have already. In `VulkanResources.h`, above `VulkanContext`,
and as its last member:

```cpp
class DeletionQueue;   // Chapter 63
```

```cpp
    DeletionQueue*   deletionQueue  = nullptr;          // Chapter 63: for what frames in flight may still read
```

`VulkanRenderer.h` includes `"PillowFort/VulkanGraphics/DeletionQueue.h"`, and gets a member
below `m_context`. In `initialize` the context learns where it is, below `graphicsQueue`:

```cpp
    DeletionQueue         m_deletionQueue;                // Chapter 63: m_context points at it
```

```cpp
    m_context.deletionQueue  = &m_deletionQueue;   // Chapter 63
```

In `shutdown`, right below the `if` that takes down the demo:

```cpp
        m_deletionQueue.Flush();    // Chapter 63: the device is idle, and the allocator still exists
```

Chapter 8's allocator checks at the end that everything has come back. So whatever still
waits has to go before it does.

`SceneRenderer.cpp` includes the queue, too, and `RemoveMesh` hands the mesh in:

```cpp
void SceneRenderer::RemoveMesh(uint32_t index)
{
    if (index >= m_meshes.size() || m_meshes[index].vertexBuffer.buffer == VK_NULL_HANDLE) { return; }

    // A frame in flight may still read the two buffers. The function takes copies of the handles with it: when it runs,
    // this place may hold another mesh.
    m_context.deletionQueue->Later([context = m_context, mesh = m_meshes[index]]() mutable { destroyMesh(context, mesh); });
    m_meshes[index] = {};
}
```

Its comment in the header changes with it:

```cpp
    void RemoveMesh(uint32_t index);   // the place is empty now; its memory goes when no frame reads it any more
```

**Work it out:** the lambda captures copies, `context = m_context` and
`mesh = m_meshes[index]`. What would go wrong with `[&]`? And why are the captured copies
enough, if you choose another demo while a mesh waits?

<details>
<summary>Check your answer</summary>

`index` is gone when the function returns. `m_meshes[index]` is empty in the next line, and
two frames later another rock may be there. By then `[&]` would destroy the wrong thing, or
nothing.

A handle is a number, and the copy is as good as the first. The new demo's frames call
`Collect`, and the old mesh goes. The old `SceneRenderer` is not asked. The device and the
allocator live as long as the renderer.

</details>

And a line in the panel, below "GPU". The demo's `.cpp` includes the queue for it:

```cpp
        ImGui::Text("Ended, but maybe still read: %zu", m_context.vulkan.deletionQueue->Waiting());
```

### Checkpoint 6: silence

There are two new files, so generate again, with `--tutorial-tests`. Raise the stage to 6,
build all, and run both.

- The test: `PASS: things that end, stage 6 (403803 checks)`.
- One rock at a box. The log is silent, and the numbers come back.
- Storm for a minute. Still silent. What does the new line in the panel say, and when?

**Try it:** swap the two halves of `Collect`, so that it takes the new ones first:

```cpp
    std::swap(done, m_new);   // first take the new ones ...
    for (const Destroy& destroy : done) { destroy(); }   // ... and then destroy
    done.clear();
```

**Predict:** what does the test say, and what does the log say after a single throw?

<details>
<summary>Check your answers</summary>

"Ended, but maybe still read" is 1 for two frames after a single hit. That is too short to
read. In the storm you see it flicker.

With the halves swapped the lists do nothing: what comes in is destroyed in the same call.
00922 is back. The test says it in numbers:

```text
FAIL: thing 0 is destroyed. Frame 1 reads it, so the last frame that is surely done: expected 1 or later, came 0
```

Put the halves back.

</details>

A throw still waits, inside `immediateSubmit`. **Which buffer would have to go into the
queue, so that this wait could go, too?**

<details>
<summary>Check your answer</summary>

The staging buffer. The copy reads it, and so it has to live until the copy is done. The
command buffer that holds the copy would have to wait with it. Then the upload could be
submitted and left alone. This guide does not do it.

</details>

---

## 7. All of it at once

### Checkpoint 7: every number

Nothing to type. First a wild round. Tick Storm. Without the panels it looks like this:

![The Scene graph demo in a storm, seen through MainCamera, without panels: dozens of angular brown rocks, no two of them alike, fly from the camera toward red boxes that stand above one another. At both sides boxes of the ring stand free.](images/63-storm.png)

Then do everything that a program has to bear:

- Choose another demo in the middle of the storm, wait a little, and come back.
- Change the size of the window, and minimize it for some seconds.
- Throw at something else while it storms, drag rows about, remove "New boxes" with Del, and
  later "Rocks".
- Close the window in the middle of it. VMA would stop with an assertion if one buffer were left.

The validation layer should stay silent all the time. Then start again, and count. Read the
numbers, tick Storm and touch nothing else for half a minute. Untick it, wait, and read them
again.

**Work it out:** what is each number while it storms, at most, and after it? Why does the
number of places never fall? And after a wild round there may be more nodes than at the
start, or fewer. How can that be, though nothing is wrong?

<details>
<summary>Check your numbers</summary>

| | At the start | In the storm, at most | After it |
| --- | --- | --- | --- |
| Nodes | 28 in 28 places | 156 in 156 | 28 in as many places as there were |
| Meshes | 5 in 5 places | 69 in 69 | 5 in as many as there were |
| GPU allocations | 14 | 142, and two for each mesh that waits | 14 |
| Ended, but maybe still read | 0 | a few | 0 |

A place that is empty is not given back. It waits for the next one who needs it. That is a
**pool**: it grows to the most that was ever needed at once, and stays there.

**After a wild round** what you have hit yourself is missing, with all that hung on it. If
you have removed "Rocks", the boxes that its rocks were flying to are still there: nobody
hits them now. (The next throw makes a new "Rocks", and the next box a new "New boxes".) A
rock that you throw yourself comes on top of the 64. But the meshes and the allocations come
back every time.

</details>

If a number does not come back, and you cannot say why, somebody has forgotten to let go.
That is the use of this panel. Keep it in every demo in which things end.

### What to take along

For any engine, and for any thing in it, ask three questions:

1. **Who keeps its name, and for how long?** Tell them, let them ask, or wait for them.
2. **Who owns it?** One owner lets go. All others only have a name.
3. **Where does it end?** In one place, where nobody holds it. For the graphics card that is
   a point in time: after a fence.

<details>
<summary>What engines do</summary>

You find the two halves of this chapter again: an end that waits for its moment, and a name
that can be checked.

- **Unity:** `Destroy` ends an object after the current round of updates, and before the
  picture is drawn. What hangs below it goes along. A variable that still names it then
  compares equal to `null`.
- **Godot:** `queue_free` ends a node and its children at the end of the frame.
  `is_instance_valid` asks whether it is still there.
- **Unreal:** a `TWeakObjectPtr` is an index and a serial number. That is a handle.
- **EnTT:** an entity is one number, with the index in some of its bits and a version in the
  others. `valid` compares.
- **Bevy:** an `Entity` is an index and a generation. A system usually ends nothing itself.
  It writes into `Commands`, and those are carried out later, at fixed points between the
  systems.

</details>

<details>
<summary>What is left out here, and why</summary>

- **Counting users.** `std::shared_ptr` ends a thing with its last user. Then the picked row
  would keep a dead box alive.
- **Events.** "Tell everybody" can be a list of functions that are called at each end. Those
  functions are names that somebody keeps, too, and have to be taken off the list in time.
  With one demo a call is enough.
- **Closing the gaps.** You could move the last node into each empty place. Then every
  number of a moved node has to be rewritten, wherever it stands. That is the problem you
  started with.
- **Cameras and materials.** They still stay until the scene ends. A camera is a few bytes.

</details>

[Chapter 64](64-A-Script-Moves-A-Node.md) begins here: a script moves a node. A script keeps names for a long time,
and nobody can look into its variables. So it gets handles. And it can ask for an end from
anywhere, with `RemoveLater`.

---

## 8. When you come to Chapter 19

Nothing to do now. In [Chapter 19, section 4](19-Instancing-And-Indirect.md#4-one-vertex-buffer-for-every-mesh) all meshes move into two large buffers, and
`m_meshes` goes. Then the insides of `PutMesh` and `RemoveMesh` have to change. Come back
here when you have typed that section, before you build: without the new insides the program
does not compile.

**Have you come from further on,** with that section behind you? Then write section 6's
queue first, and hand it round. After that take what is folded below in the place of the
`PutMesh` and `RemoveMesh` of sections 5 and 6. You will see less there: a rock does not
change the number of allocations, and no buffer is destroyed, so 00922 cannot come.

<details>
<summary>The new insides, for one pair of buffers</summary>

No mesh has a buffer of its own any more, so nothing is destroyed. A mesh has a **piece** of
both buffers. When it ends, the piece becomes free, and another mesh may be written over it.
But not before the last frame that reads it is done. So the piece goes into the same queue,
and the function in it does something else: it puts the piece on a list.

In `SceneRenderer.h`, above the class, and below `m_meshRanges`:

```cpp
// Chapter 63: the part of the two buffers that one mesh of PutMesh has. It is used again when the mesh has ended.
struct GeometryPiece
{
    uint32_t firstVertex = 0;
    uint32_t vertexCount = 0;
    uint32_t firstIndex  = 0;
    uint32_t indexCount  = 0;
};
```

```cpp
    std::vector<GeometryPiece> m_pieces;       // Chapter 63: by mesh; empty for what AddMesh alone put there
    std::vector<GeometryPiece> m_freePieces;   // no frame reads them any more
```

`PutMesh` looks for a free piece that is large enough. Then it lets Chapter 19's `AddMesh`
do the work, which stays as it is. `AddMesh` writes where the two counts stand, so they go
to the piece's beginning for that call:

```cpp
InitializationResult SceneRenderer::PutMesh(uint32_t index, const scene::MeshData& mesh)
{
    GeometryPiece piece{ .firstVertex = m_vertexCount, .vertexCount = static_cast<uint32_t>(mesh.vertices.size()),
                         .firstIndex  = m_indexCount,  .indexCount  = static_cast<uint32_t>(mesh.indices.size()) };

    // AddMesh writes where the two counts stand. For a free piece they go back to its beginning, and return afterwards. The
    // buffers cannot grow in that call, because the piece lies inside them. That matters: growing copies only up to the counts.
    // The first piece that is large enough is taken, and it keeps its size, so that the next mesh has all of it again.
    const uint32_t vertexCount = m_vertexCount;
    const uint32_t indexCount  = m_indexCount;
    const auto     fitting     = std::find_if(m_freePieces.begin(), m_freePieces.end(), [&](const GeometryPiece& candidate) {
        return candidate.vertexCount >= piece.vertexCount && candidate.indexCount >= piece.indexCount;
    });
    const bool reused = fitting != m_freePieces.end();
    if (reused)
    {
        piece         = *fitting;
        m_vertexCount = piece.firstVertex;
        m_indexCount  = piece.firstIndex;
    }
    if (index > m_meshRanges.size()) { m_meshRanges.resize(index); }   // places in between stay empty; PrepareDraws skips them
    uint32_t   added    = 0;
    const auto uploaded = AddMesh(mesh, added);
    if (reused) { m_vertexCount = vertexCount; m_indexCount = indexCount; }
    if (!uploaded) { return uploaded; }
    if (reused) { m_freePieces.erase(fitting); }

    if (added != index)   // the place was there already, and AddMesh has made one at the end
    {
        RemoveMesh(index);
        m_meshRanges[index] = std::move(m_meshRanges.back());
        m_meshRanges.pop_back();
    }
    if (index >= m_pieces.size()) { m_pieces.resize(index + 1); }
    m_pieces[index] = piece;
    return InitializationResult::success();
}
```

```cpp
void SceneRenderer::RemoveMesh(uint32_t index)
{
    if (index >= m_meshRanges.size()) { return; }
    m_meshRanges[index] = {};
    if (index >= m_pieces.size() || m_pieces[index].indexCount == 0) { return; }   // from AddMesh alone: its part stays taken

    // A frame in flight may still read this piece, so nothing may be written over it yet. Shutdown empties the queue, so
    // `this` is still there when the function runs.
    m_context.deletionQueue->Later([this, piece = m_pieces[index]] { m_freePieces.push_back(piece); });
    m_pieces[index] = {};
}
```

The function in the queue names `this`. So `Shutdown` has to empty the queue before it takes
anything down. This is its first line after the `if` that asks for the device:

```cpp
    if (m_context.deletionQueue != nullptr) { m_context.deletionQueue->Flush(); }   // Chapter 63: what waits there may name this object
```

And beside `m_meshRanges.clear()`:

```cpp
    m_pieces.clear();       // Chapter 63
    m_freePieces.clear();
```

`RecordDraws` and Chapter 19's `PrepareDraws` need no change: no draw names a mesh that has ended.

What you see afterwards is a little different. There are eight fewer "GPU allocations" from
the start: two buffers for all five meshes, in the place of ten. And a rock no longer
changes the number. The two buffers grow when they are full. The furthest place that was
ever written stops climbing in a storm, but it does not come back. What is really in use is
less: the free pieces lie in between. A piece keeps its size, too, and two free neighbours
are not joined.

</details>

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| New rocks look like the last ones, or like boxes | The mesh was put into another place than the scene's (section 5) |
| After another demo the Scene graph demo does not come back | `Setup` uploads an empty place (section 5) |
| An assert in `Scene::RemoveMesh` | The meshes end before the nodes do, or a rock is let go of twice (section 5) |
| 5 meshes, but the allocations do not come back | The renderer's `RemoveMesh` is not called, or `PutMesh` has written over a full place (section 5) |
| No 00922 at Checkpoint 5 | More than one rock, a rock out of view, or a Release build (section 5) |
| 00922 at Checkpoint 6 | The halves of `Collect` are swapped, or `RemoveMesh` still calls `destroyMesh` at once (section 6) |
| The allocations climb slowly, and "still read" with them | `Collect` is not called (section 6) |
| An assertion in VMA when you close the window | `Flush` is missing, or stands below `vmaDestroyAllocator` (section 6) |
| `LNK2019` for `DeletionQueue` | The projects were not generated again (section 6) |

---

## Exit check

- [ ] The test passes at stage 6.
- [ ] A minute of Storm, another demo and back, and a new size bring no message from the
      validation layer.
- [ ] After a storm that you have left alone, there are as many nodes, meshes and
      allocations as at the start.
- [ ] Closing the window during a storm raises no assertion.
- [ ] You can say in which frame a buffer goes that was handed in during frame 20, and which
      wait proves it.

## Sources

- Vulkan: [when a buffer may be destroyed](https://docs.vulkan.org/refpages/latest/refpages/source/vkDestroyBuffer.html), and [what a fence covers](https://docs.vulkan.org/spec/latest/chapters/synchronization.html#synchronization-fences).
- Vulkan Memory Allocator: [its statistics](https://gpuopen-librariesandsdks.github.io/VulkanMemoryAllocator/html/statistics.html), and what `vmaGetHeapBudgets` returns.
- Andre Weissflog: [Handles are the better pointers](https://floooh.github.io/2018/06/17/handles-vs-pointers.html). The same idea, for a whole engine.
- What engines do: Unity's [`Object.Destroy`](https://docs.unity3d.com/ScriptReference/Object.Destroy.html), Godot's [`Node.queue_free`](https://docs.godotengine.org/en/stable/classes/class_node.html), [EnTT](https://github.com/skypjack/entt),
  Bevy's [`Entity`](https://docs.rs/bevy/latest/bevy/ecs/entity/struct.Entity.html).

Next on the side route: [64 — A Script Moves A Node](64-A-Script-Moves-A-Node.md).

Back on the main route: return to [15 — Materials and Textures](15-Materials-And-Textures.md).
