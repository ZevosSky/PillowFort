# 09 — The Demo Harness

**Goal:** the triangle runs as the first of several demos, picked from an ImGui
panel, and a new demo is one folder, one class, and one line in `main`.

**ROADMAP:** step 10.

**Module:** `Demos`, namespace `pf::demos`, with each demo in its own folder and
nested namespace (`Source/PillowFort/Demos/Triangle/`, `pf::demos::triangle`).
Smaller changes to `VulkanGraphics` (`pf::vulkan_graphics`), `DebugPanels`
(`pf::debug_panels`), `SandboxGame/Main.cpp`, and `premake5.lua`.

**Prerequisites:** Chapter 8, built and running. You will also move or call code
from:

- Chapter 5, sections [2](05-First-Frame.md#2-what-main-hands-the-renderer)
  (`FrameRequest`) and [3](05-First-Frame.md#3-where-the-loop-lives) (the frame
  loop and `parseSettings` in `main`).
- Chapter 6, sections [1](06-Shaders-And-Pipelines.md#1-the-shader-build) (the
  shader build), [2](06-Shaders-And-Pipelines.md#2-the-triangle-shaders) (the
  fullscreen vertex shader), and
  [8](06-Shaders-And-Pipelines.md#8-when-the-second-pipeline-arrives)
  (`createGraphicsPipeline`).
- Chapter 7, sections
  [4](07-ImGui.md#4-input-forwarding-and-why-the-roadmap-is-right) (the input
  filter), [7](07-ImGui.md#7-a-panel-worth-having-on-day-one) and
  [9](07-ImGui.md#9-toward-the-shader-parameter-workbench) (placing a window;
  `ShaderParameters` and its panel), and
  [10](07-ImGui.md#10-who-owns-the-panels) (the renderer owns the panels).

There is almost no new Vulkan in this chapter. It moves code you already have to
where it belongs, so that every later chapter can say "a demo" and mean one
folder. The code around the demos, which runs whichever one is picked, is the
**harness**: part of `VulkanRenderer`, and part of `main`.

You run the program at six checkpoints. At two of them it must look exactly like
the program you have now, so run that one first and keep a screenshot.

**Is your display scaled?** At 200 % and more, as on many laptops, the panels cover
most of a 1280 × 720 window, the triangle included. Maximize the window whenever you
want to see what a demo draws, here and in the chapters after this one. (Lowering
**UI scale** in the Frame panel works too.)

| Checkpoint | What you write | What you run |
| --- | --- | --- |
| 1, end of section 4 | The scene pass as three functions, in `SceneTargets.h` and `.cpp` | The same triangle |
| 2, end of section 5 | A renderer that holds a demo instead of the triangle | An empty window whose panels still work |
| 3, in section 6 | The triangle as a demo, in `Demos/Triangle/` | The same triangle |
| 4, end of section 6 | Where a panel opens, and sliders that refuse `nan`, in `DemoPanel.h` and `.cpp` | A panel that stops at the window's edge |
| 5, end of section 7 | The list of demos and `--demo`, in `Main.cpp`; the picker, in `ImGuiDebugPanels` | A picker with one entry |
| 6, in section 8 | A second demo, written by you | Two demos |

Checkpoints 1, 3, 4 and 6 add or move files, so rerun
`GenerateProjects.bat` before you build there. Every new file starts with the
banner from Chapter 2, section 0 (`@author`, `@brief`, `@copyright`); the
listings leave it out.

---

## 1. Why a harness, and where the line falls

ROADMAP's third goal is to *make a new demo cheap: one folder, one class, one
line to register it.*

**What would a second picture cost you today?** Say you want a gradient between
two colors that fills the window, and a panel for the two colors. Go through
your own program and write down every place that is about the triangle and
nothing else. Beside each, note whether the gradient would need one of its own.
Searching for `triangle`, `m_pipeline` and `clearColor` finds most of them.

<details>
<summary>Check your list</summary>

- `VulkanRenderer.h`: `createTrianglePipeline`, `m_pipelineLayout`,
  `m_pipeline`, `m_triangleParameters` and its accessor.
- `VulkanRenderer.cpp`: the body of `createTrianglePipeline` and its call in
  `initialize`; the bind, push and draw in `recordFrame`; two destroy calls in
  `shutdown`.
- `VulkanGraphics/ShaderParameters.h` and `.cpp`: the struct and its panel.
- `Main.cpp`: the animated clear color, the call that draws the panel, and the
  line that sets `time`.
- `Shaders/Triangle/`: its two shaders, the one part that has a place of its own
  already.

The gradient can do without a clear color and a `time`. It needs its own of
nearly everything else: a layout, a pipeline, a draw, two destroy calls,
parameters, a panel. All of it would go into the same C++ files, beside the
triangle, with an `if` in `recordFrame` to choose between the two; and the third
picture would go in beside those.

</details>

Everything that is not on your list, the gradient uses as it is. The harness
draws its line between the two. You marked that line in `recordFrame` already,
with Chapter 8's comments `The scene's part` and `The engine's part`.

**The engine** (`VulkanRenderer`, `ImGuiDebugPanels`) owns

- the instance, the device, the swapchain, frames in flight, submit and present;
- the window-sized targets: the scene color image now, the depth buffer from
  Chapter 10, the multisampled images from Chapter 18;
- the composite pass and ImGui, into the swapchain image;
- the pipeline cache, the immediate-submit pool and fence, the allocator;
- the panels every demo shares: frame statistics, present mode, the demo picker.

**A demo** (`Demos/<Name>/`) owns

- its pipelines and pipeline layouts;
- its own buffers, images, descriptor pools and samplers;
- everything recorded in the scene's part of the frame;
- its parameters, and the ImGui panel that edits them;
- what it does with input that ImGui did not take.

The window-sized targets sit on the engine's side although only the demo draws
into them: the engine creates and rebuilds them, and tells the demo when they
change.

**Before you read on, design the class.** The renderer will call code it was
compiled without knowing: the gradient in section 8, the ocean in Chapter 29. In
C++ that is a class with virtual functions, and every demo derives from it.
Follow one demo through a run. It is picked from the list and shown for a few
hundred frames. In the middle of them the user makes the window larger, which
rebuilds the swapchain and the scene image. Another demo is picked, and later
this one again. At the end the program closes.

Write the class down: one function for every moment at which the harness must
call the demo. For each, say what it makes, draws or destroys, and whether it can
fail. Think of Chapter 7's loop while you do: some work has to happen before
`drawFrame`, and some can only happen inside it, after the wait for the frame
slot's fence. The next section is one answer.

---

## 2. The `Demo` interface

Compare your class with this one:

| The moment | The function | What it does | Can it fail? |
| --- | --- | --- | --- |
| The demo is picked | `Setup` | Creates what does not depend on the window's size: layouts, pipelines, buffers | Yes |
| Right after `Setup`, and when the scene image was rebuilt | `Resize` | Creates or rebuilds what does depend on it | Yes |
| Every frame, before `drawFrame` | `Update` | Input, CPU state, the panel | No |
| Every frame, inside `drawFrame` | `Record` | Records the scene's part into the command buffer | Yes |
| Another demo is picked, this one's setup failed, or the program ends | `Teardown` | Destroys what the first two made | No |

And a `Name`, for the list.

- **You have one function for the whole frame?** ImGui calls must come before
  `drawFrame`, and the frame slot's own buffers are free only after the fence
  wait inside it. One function cannot be in both places.
- **You have no `Resize`?** Then the renderer has to tear the demo down and set
  it up again whenever the window changes. That works, and every resize rebuilds
  every pipeline.
- **You hand the size to `Setup`?** That works too, but then window-sized things
  are created in two places. Here the first size arrives like every later one.

What the table does not say:

- **The constructor touches no GPU object and does nothing that can fail.**
  `main` constructs every demo at startup, before anyone knows which will be
  shown.
- **`Resize` also runs when the size stayed the same**, after a present-mode
  switch for example: the handles are new either way. The GPU is idle when it
  runs, so it may destroy the demo's old images.
- **`Record` returns success only if it recorded all of its part.**
- **`Teardown` must be safe after a `Setup` that failed halfway.** The harness
  calls it then too, to free whatever was created. Vulkan's destroy functions
  accept a null handle, so destroying everything unconditionally is correct.
  (VMA's accept one as long as the allocator exists, and a demo is only set up
  while it does.) `Setup`'s first line copies the context it is handed, so
  `Teardown` always has a device.
- **`Teardown` must leave the demo ready for the next `Setup`.** Set each handle
  back to `VK_NULL_HANDLE` after destroying it. CPU state, such as slider values,
  is *not* reset, so switching away and back keeps what you had dialled in.
- **`Deactivate`** is one optional hook more, called just before every `Teardown`,
  for CPU state only. From Chapter 10, camera demos use it to forget held keys.
  Nothing in this chapter overrides it.

And three points of C++. The destructor is virtual, because `main` owns the demos
as `std::unique_ptr<Demo>` and deletes them through the base type; without it
that delete is undefined behaviour. Copying is deleted, because a copy would hold
the same Vulkan handles, and both would destroy them. Every function but
`Deactivate` is pure, so a demo cannot forget one by inheriting a default that
does nothing.

> **Jump:** Until now you could read a frame from top to bottom, in `main` and
> then in `recordFrame`. From here on the renderer calls into a demo at moments
> it chooses, and the order is a promise the *harness* makes, not something you
> see at a call site: Setup, Resize, then Update and Record once per frame,
> Resize again whenever the targets change, and Teardown last. Section 9 has
> that order as a table; keep it open while you write your first demo.

---

## 3. What a demo is handed

ROADMAP rules out singletons and service locators, so there is nothing global a
demo could reach for. Everything it uses arrives as an argument, in a small
struct handed over at the moment it becomes valid: `DemoContext` to `Setup`,
`SceneTargets` to `Resize`, `FrameInput` to `Update` (section 7), and
`RecordContext` to `Record`.

### `SceneFormats` and `SceneTargets`

The scene image has two kinds of facts about it. Its format is baked into every
pipeline that draws into it (Chapter 6, section 4), so a demo must know it in
`Setup`, and a resize does not change it. The image, its view and the extent are
new after every resize. So they are two structs. **This is the first half of
`Source/PillowFort/VulkanGraphics/SceneTargets.h`:**

```cpp
// Source/PillowFort/VulkanGraphics/SceneTargets.h
#pragma once

#include <vulkan/vulkan.h>

namespace pf::vulkan_graphics {

// What a pipeline drawing inside the standard scene pass must declare. Fixed
// between a demo's Setup and its Teardown: a Resize changes the extent and the
// handles, never these.
struct SceneFormats
{
    VkFormat              color   = VK_FORMAT_R16G16B16A16_SFLOAT;   // Chapter 08's scene target
    VkFormat              depth   = VK_FORMAT_UNDEFINED;             // Chapter 10's depth buffer
    VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;           // Chapter 18's MSAA
};

// Borrowed, not owned: VulkanRenderer creates these images and rebuilds them on
// every swapchain recreation. Valid until the demo's next Resize.
struct SceneTargets
{
    SceneFormats formats;
    VkExtent2D   extent{};
    VkImage      colorImage = VK_NULL_HANDLE;   // what the composite pass samples
    VkImageView  colorView  = VK_NULL_HANDLE;
};
```

**Formats go to `Setup`; handles go to `Resize` and `Record`.** A demo never
keeps a handle or an extent past the next `Resize`.

`depth` is there before anything uses it. Chapter 10 gives the scene pass a
depth attachment, and then every pipeline drawn in that pass must declare the
same depth format. This chapter's demos already pass `context.formats.depth`,
`UNDEFINED` for now, so they keep working when Chapter 10 sets it. `samples`
waits for Chapter 18's MSAA the same way.

The color format was a literal in `sceneTargetInfo`, the file-scope helper in
`VulkanRenderer.cpp`. It has a name now, written out in full because the helper
sits above the namespace block. `VulkanRenderer.h` includes the new header,
beside `ShaderParameters.h`:

```cpp
        .format      = pf::vulkan_graphics::SceneFormats{}.color,   // R16G16B16A16_SFLOAT; Chapter 09 named it
```

### `DemoContext`, for `Setup`

- **`vulkan`** is Chapter 8's `VulkanContext`, which is what `createBuffer`,
  `uploadToBuffer` and `immediateSubmit` take. It is passed by value: six
  handles that never change after `VulkanRenderer::initialize`, so a copy is
  still a borrow.
- **`pipelineCache`** is Chapter 6's. All demos share it, so the one file
  `shutdown` saves covers every demo you visited, and switching back to a demo
  finds its pipelines already compiled.
- **`formats`** is what a pipeline drawing in the scene pass must declare.

### `RecordContext`, for `Record`

The command buffer, the scene targets, and `frameIndex`, which says which of the
`FRAMES_IN_FLIGHT` slots this frame uses. `Record` runs after `drawFrame` has
waited on that slot's fence, so **it is the first point in the frame where the
slot's per-frame buffers are free to write**, and where a buffer the GPU filled
for that slot can be read back (Chapter 20, section 9). `Update` runs before the
wait and must not touch them.

A demo sizes those per-frame copies with `FRAMES_IN_FLIGHT`, and should not
include the renderer to get a constant. Move it from `VulkanRenderer.h` to
**`VulkanResources.h`**, beside `VulkanContext`; `VulkanRenderer.h` includes
that file already:

```cpp
namespace pf::vulkan_graphics {

// Chapter 04's constant, moved here from VulkanRenderer.h in Chapter 09 so that
// demos can size their per-frame copies without including the renderer.
static constexpr uint32_t FRAMES_IN_FLIGHT = 2;
```

### What a demo makes for itself

Everything that is not in those structs. Above all its **descriptor pools**: the
renderer's pool is sized for the composite set, and a shared one would have to be
sized for every demo at once. A demo makes a pool for its own sets in `Setup`,
and destroying it in `Teardown` frees them all. The same goes for its samplers,
and for ImGui textures (`ImGui_ImplVulkan_AddTexture`, Chapter 7, section 2),
which it removes in `Teardown`, or in `Resize` when one shows a target that was
just rebuilt.

> **Jump:** four lifetimes are in play now, and most bugs in a new demo are
> something used outside its own.
>
> | What | Valid |
> | --- | --- |
> | The demo object and its CPU state | The whole run |
> | What `Setup` makes, and `DemoContext` | Until `Teardown`, perhaps many times in one run |
> | `SceneTargets`: image, view, extent | Until the next `Resize` |
> | One slot's per-frame buffers | Free to write from `Record` on, not in `Update` |

### The file

**This is `Source/PillowFort/Demos/Demo.h`:** section 2's class, and above it the
three structs that belong to it. Nothing includes it until section 5.

```cpp
// Source/PillowFort/Demos/Demo.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/SceneTargets.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"
#include "PillowFort/Window/GlfwWindow.h"

#include <vulkan/vulkan.h>

#include <cstdint>
#include <span>

namespace pf::demos {

// Handed to Setup. Borrowed handles, valid until Teardown returns; a demo keeps
// a copy, because its other functions need them too.
struct DemoContext
{
    vulkan_graphics::VulkanContext vulkan;                          // Chapter 08: device, queue, allocator, ...
    VkPipelineCache                pipelineCache = VK_NULL_HANDLE;  // Chapter 06 section 6
    vulkan_graphics::SceneFormats  formats;                         // what scene pipelines declare
};

// Handed to Update once per frame, between ImGui::NewFrame and drawFrame.
struct FrameInput
{
    float                          deltaSeconds   = 0.0f;   // since the last frame, at most 0.1
    float                          elapsedSeconds = 0.0f;   // since startup
    std::span<const window::Event> events;                  // what ImGui did not capture
};

// Handed to Record once per frame, after this frame slot's fence wait.
struct RecordContext
{
    VkCommandBuffer               commandBuffer = VK_NULL_HANDLE;   // begun; record into it, nothing else
    uint32_t                      frameIndex    = 0;                // which per-frame copy is free
    vulkan_graphics::SceneTargets targets;
};

class Demo
{
public:
    Demo() = default;
    Demo(const Demo&) = delete;
    Demo& operator=(const Demo&) = delete;

    virtual ~Demo() = default;   // SandboxGame deletes demos through this type

    virtual const char*          Name() const = 0;                                          // section 2
    virtual InitializationResult Setup(const DemoContext& context) = 0;                     // section 2
    virtual InitializationResult Resize(const vulkan_graphics::SceneTargets& targets) = 0;  // section 2
    virtual void                 Update(const FrameInput& input) = 0;                       // section 7
    virtual InitializationResult Record(const RecordContext& frame) = 0;                    // section 4
    virtual void                 Teardown() = 0;                                            // section 2
    virtual void                 Deactivate() {} // CPU-only input release before detach or resource rebuild
};

} // namespace pf::demos
```

---

## 4. The scene part: Chapter 8's contract, now across a boundary

Whoever draws the scene receives the scene target in `SHADER_READ_ONLY_OPTIMAL`
(or `UNDEFINED`, just after it was created), writes every pixel, and hands it
back in `SHADER_READ_ONLY_OPTIMAL` with its writes visible to the composite
pass's fragment shader. That is Chapter 8, section 4's contract, and a demo's
`Record` signs it now. Everything in between is the demo's business: compute
dispatches, shadow passes, a rasterized pass, more drawing after that pass.

The demo gets the whole scene part, rather than a call inside a rendering scope
the renderer opened, because not every demo is one rasterized pass. Chapter 33's
path tracer writes the scene image from a compute shader and never rasterizes; a
scope opened for it would clear its work.

Most demos do rasterize, though, and each would repeat the same forty lines:
barrier, attachment, rendering info, viewport, scissor, end, barrier. Those
forty lines have two users already: the triangle, and the renderer itself, which
from section 5 on must fill the target when no demo is active. So they become
three functions. **This is the second half of `SceneTargets.h`:**

```cpp
// Opens the standard scene pass: the color target from UNDEFINED to
// COLOR_ATTACHMENT_OPTIMAL, a rendering scope over it, and a viewport and
// scissor covering it. clearColor null means LOAD_OP_DONT_CARE, for a demo that
// writes every pixel itself.
void beginScenePass(VkCommandBuffer commandBuffer, const SceneTargets& targets,
                    const VkClearColorValue* clearColor);

// Ends the scope. Leaves the color target in COLOR_ATTACHMENT_OPTIMAL, last
// written at COLOR_ATTACHMENT_OUTPUT with COLOR_ATTACHMENT_WRITE.
void endScenePass(VkCommandBuffer commandBuffer);

// Chapter 08's contract: hands the color target to the composite pass in
// SHADER_READ_ONLY_OPTIMAL. The defaults describe what endScenePass leaves; a
// demo that wrote the target some other way says how.
void handBackSceneTarget(VkCommandBuffer commandBuffer, const SceneTargets& targets,
                         VkImageLayout         currentLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                         VkPipelineStageFlags2 lastStage     = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                         VkAccessFlags2        lastAccess    = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);

} // namespace pf::vulkan_graphics
```

The end of the rendering scope and the end of the scene part are two functions
because a demo may draw more between them: Chapter 21's particles open a scope
of their own there. The barrier for that scope is the demo's to write, which is
why `endScenePass` documents the state it leaves. `clearColor` is a pointer so
that a demo which fills the screen can pass `nullptr` for "no clear", Chapter 5,
section 1's `LOAD_OP_DONT_CARE`.

<a id="ch09-scene-pass"></a>

### Attempt CH09-scene-pass: cut your own frame into three functions

The three bodies are in your program already: they are `recordFrame`, from the
first scene-target barrier to the second. Write `SceneTargets.cpp` from those
lines. Then call the three functions in `recordFrame`, around the triangle's
bind, push and draw, which stay where they are for now. The clear color still
comes from `request`, and the `SceneTargets` argument is a local filled from the
members you used until now.

`handBackSceneTarget` takes three parameters that say what was done to the image
last. `beginScenePass` starts with a barrier too, and takes none. Before you
write it: why can it do without?

**Acceptance:** The picture is the one on your screenshot, also after a resize,
and validation is silent. Between the comments `The scene's part` and
`The engine's part` there is no `transitionImage`, no `vkCmdBeginRendering`, and
no viewport or scissor left.

**Transfer:** A demo writes the scene image from a compute shader, as a storage
image in `VK_IMAGE_LAYOUT_GENERAL`, and never calls `beginScenePass`. Which
arguments does it pass to `handBackSceneTarget`? And what does the source half
of its own first barrier say?

<details>
<summary>Hint 1: every member has a field</summary>

Mark each member your forty lines use: `m_sceneImage`, `m_sceneView`, the
swapchain's extent. Each has a field in `SceneTargets`. What is left over is the
clear color, and whether there is one.

</details>

<details>
<summary>Hint 2: whose half of the barrier is it?</summary>

The scene image's previous user is always last frame's composite pass, whichever
demo drew that frame. So everything in the first barrier is fixed, and it needs
no parameter. In the hand-back, the destination half is the composite pass again
and fixed too; the source half describes the demo's last write, and is what the
last three parameters carry.

</details>

<details>
<summary>Hint 3: with and without a clear</summary>

Fill the `VkRenderingAttachmentInfo` with `VK_ATTACHMENT_LOAD_OP_DONT_CARE`, and
change its `loadOp` and `clearValue.color` only if `clearColor` is not null.
Default arguments go on the declaration, not on the definition.

</details>

<details>
<summary>Worked solution: <code>SceneTargets.cpp</code> and its first caller</summary>

```cpp
// Source/PillowFort/VulkanGraphics/SceneTargets.cpp
#include "PillowFort/VulkanGraphics/SceneTargets.h"

#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

namespace pf::vulkan_graphics {

void beginScenePass(VkCommandBuffer commandBuffer, const SceneTargets& targets,
                    const VkClearColorValue* clearColor)
{
    // Chapter 04's "Offscreen target, start of frame" row. The last reader was
    // the previous frame's composite pass, so this is a write after a read:
    // FRAGMENT_SHADER to wait for, nothing to flush.
    transitionImage(commandBuffer, targets.colorImage,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);

    VkRenderingAttachmentInfo colorAttachment{
        .sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView   = targets.colorView,
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .resolveMode = VK_RESOLVE_MODE_NONE,
        .loadOp      = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
        .storeOp     = VK_ATTACHMENT_STORE_OP_STORE,
    };
    if (clearColor != nullptr)
    {
        colorAttachment.loadOp           = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorAttachment.clearValue.color = *clearColor;
    }

    const VkRenderingInfo renderingInfo{
        .sType                = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .renderArea           = { { 0, 0 }, targets.extent },
        .layerCount           = 1,
        .viewMask             = 0,
        .colorAttachmentCount = 1,
        .pColorAttachments    = &colorAttachment,
        .pDepthAttachment     = nullptr,
        .pStencilAttachment   = nullptr,
    };
    vkCmdBeginRendering(commandBuffer, &renderingInfo);

    // Every pipeline so far declares viewport and scissor dynamic (Chapter 06
    // section 4), and every scene pass so far covers the whole target.
    const VkViewport viewport{ 0.0f, 0.0f,
                               static_cast<float>(targets.extent.width),
                               static_cast<float>(targets.extent.height),
                               0.0f, 1.0f };
    const VkRect2D scissor{ { 0, 0 }, targets.extent };
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
}

void endScenePass(VkCommandBuffer commandBuffer)
{
    vkCmdEndRendering(commandBuffer);
}

// The default arguments live on the declaration only.
void handBackSceneTarget(VkCommandBuffer commandBuffer, const SceneTargets& targets,
                         VkImageLayout currentLayout,
                         VkPipelineStageFlags2 lastStage, VkAccessFlags2 lastAccess)
{
    // The source half is whatever the demo did last; the destination half is
    // the composite pass, and never changes.
    transitionImage(commandBuffer, targets.colorImage,
                    currentLayout, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    lastStage, lastAccess,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
}

} // namespace pf::vulkan_graphics
```

And the scene's part of `recordFrame`:

```cpp
    // ---- The scene's part: the triangle today, a demo's Record from Chapter 09. ----
    const SceneTargets targets{
        .formats    = SceneFormats{},
        .extent     = m_swapchain.extent(),
        .colorImage = m_sceneImage,
        .colorView  = m_sceneView,
    };
    const VkClearColorValue clearColor{ { request.clearColor[0], request.clearColor[1],
                                          request.clearColor[2], request.clearColor[3] } };
    beginScenePass(commandBuffer, targets, &clearColor);

    // The triangle's vkCmdBindPipeline, vkCmdPushConstants and vkCmdDraw, unchanged.

    endScenePass(commandBuffer);
    handBackSceneTarget(commandBuffer, targets);
```

`recordFrame` keeps its own `viewport` and `scissor`: the composite pass still
sets them.

Both barriers are rows of Chapter 4's cookbook, "Offscreen target, start of
frame" and "Offscreen target, drawn and about to be composited".

The compute demo of the transfer passes `VK_IMAGE_LAYOUT_GENERAL`,
`VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and
`VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`, the row "Compute result sampled by a later
shader" in the appendix of Chapter 4. Its first barrier has the same source half
as `beginScenePass`'s, `FRAGMENT_SHADER` and `NONE`. The image's previous user is
still last frame's composite pass, whoever writes the image now.

</details>

### Checkpoint 1: the same triangle

Regenerate, build and run. Compare with your screenshot, and resize the window
once.

**Does the barrier still do its job?** A barrier that was broken in the move can
look the same as one that works, so break this one on purpose. In
`SceneTargets.h`, change `handBackSceneTarget`'s default `lastAccess` to
`VK_ACCESS_2_NONE`. Before you run it: what does the barrier no longer say? What
do you expect in the window, and what in the log?

<details>
<summary>Check your prediction</summary>

The barrier still waits for the color writes and still changes the layout, but
it no longer makes those writes available. A layout transition writes to the
image itself, so synchronization validation reports
`SYNC-HAZARD-WRITE-AFTER-WRITE` at the hand-back, from the first frame on. The
picture will probably look right, which is why this chapter trusts the layer and
not the picture. Put the flag back.

</details>

The rest of the contract holds whether or not a demo uses the three functions:

- Record into `frame.commandBuffer` only. Never begin, end or submit it, never
  touch the swapchain, and leave no rendering scope open.
- Rely on no state the engine set, and expect the engine to rely on none of
  yours: the composite pass sets its own viewport, scissor, pipeline and
  descriptor set.

> **Jump:** in Chapter 8 the two scene-target barriers sat a few lines from the
> composite pass that depends on them. From section 6 on they are in demo code,
> and nothing in C++ connects the two: a demo that forgets `handBackSceneTarget`
> compiles. Validation is what checks the contract. Run every new demo with it
> on before you believe the picture.

---

## 5. The renderer's side

`VulkanRenderer` gives up the triangle and gets a pointer to whichever demo is
active.

### Take the triangle out

From `VulkanRenderer.h` and `.cpp`, remove:

- `createTrianglePipeline` and its call in `initialize`,
- `m_pipelineLayout` and `m_pipeline`, with their two destroy calls in
  `shutdown`,
- `m_triangleParameters` and `triangleParameters()`, and the
  `ShaderParameters.h` include,
- the bind, push and draw in `recordFrame`.

`m_pipelineCache` stays; it was never the triangle's. In `main`'s loop, the line
that draws the parameter panel, the one that sets `time`, and the
`ShaderParameters.h` include go too. Section 6 puts all of this back in one
place, so keep the removed lines where you can copy them.

### The active demo

The renderer gains a pointer to the active demo, and the functions around it. A
demo that fails is **detached**: torn down, with no demo active and the reason
kept. In `VulkanRenderer.h`, above the `pf::vulkan_graphics` namespace block:

```cpp
namespace pf::demos { class Demo; }   // Chapter 09; the renderer only holds a pointer
```

among the public functions:

```cpp
    // Chapter 09 section 5. Waits for the GPU, tears the current demo down, and
    // sets `demo` up; nullptr leaves none. A demo that fails is detached, here or
    // in a later Resize, and demoError() says why.
    void               switchDemo(demos::Demo* demo);
    demos::Demo*       demo() const      { return m_demo; }
    const std::string& demoError() const { return m_demoError; }   // empty unless a demo failed
```

among the private ones:

```cpp
    SceneTargets         sceneTargets() const;          // Chapter 09 section 5: what a demo sees of them
    void                 detachDemo(demos::Demo* demo, const InitializationResult& failure);   // section 5
```

and after `m_debugPanels`:

```cpp
    demos::Demo* m_demo = nullptr;                        // Chapter 09: borrowed; SandboxGame owns every demo
    std::string  m_demoError;                             // Chapter 09: why the last demo was detached
```

`m_demo` is a raw pointer because it is a borrow: `main` owns every demo for the
whole run. `nullptr` means that no demo is active, which is so before the first
switch and after a demo has failed. The header needs only the name `Demo`, so
`VulkanRenderer.cpp` is the one file that includes `"PillowFort/Demos/Demo.h"`.

`recordFrame`, `switchDemo` and `recreateSwapchain` all need the four lines that
filled `targets` in section 4, so those become a function. It assembles the
struct on demand, so it can never be stale:

```cpp
SceneTargets VulkanRenderer::sceneTargets() const
{
    return SceneTargets{
        .formats    = SceneFormats{},
        .extent     = m_swapchain.extent(),   // createSceneTarget's extent
        .colorImage = m_sceneImage,
        .colorView  = m_sceneView,
    };
}
```

`switchDemo` takes the formats it hands to `Setup` from here too. Chapter 10 then
has one place to change.

### `recordFrame`

The scene's part is now the demo's, if there is one:

```cpp
    // ---- The scene's part: the active demo's, or a plain clear without one. ----
    // Either way the scene target ends in SHADER_READ_ONLY_OPTIMAL, written,
    // which is all the engine's part below relies on (Chapter 08 section 4).
    const SceneTargets targets = sceneTargets();
    if (m_demo != nullptr)
    {
        const auto recorded = m_demo->Record({
            .commandBuffer = commandBuffer,
            .frameIndex    = m_frameIndex,   // drawFrame waited on this slot's fence
            .targets       = targets,
        });
        if (!recorded) { return recorded; }
    }
    else
    {
        const VkClearColorValue clearColor{ { request.clearColor[0], request.clearColor[1],
                                              request.clearColor[2], request.clearColor[3] } };
        beginScenePass(commandBuffer, targets, &clearColor);
        endScenePass(commandBuffer);
        handBackSceneTarget(commandBuffer, targets);
    }
```

Without a demo the composite pass still samples the scene target, so something
must keep the contract: the renderer clears it, with the same functions a demo
uses.

A `Record` that fails ends the run. `recordFrame` returns before anything
samples the half-written target, and Chapter 4's `drawFrame` then returns
`Failed` without submitting.

<a id="ch09-demo-switch"></a>

### Attempt CH09-demo-switch: keep a failed demo from stopping the workbench

The user can pick a demo at any time, while the GPU is still working on the last
two frames. And it can go wrong: `Setup` may fail with half of its objects
created, and so may the first `Resize`. Write `switchDemo` and `detachDemo` so
that all of this holds:

- No GPU object is destroyed while a submitted frame may still use it.
- A demo records its first frame only after its `Setup` and its first `Resize`
  have both succeeded.
- After a failure nothing of the failed demo is left alive, no demo is active,
  and `demoError()` holds the demo's name and the reason. The log has it too.
- The next switch starts without the old message.
- `switchDemo(nullptr)` leaves no demo active.
- If Chapter 8's `requireSafeDeviceIdle` reports that the device is lost, the old
  demo is torn down, the new one is neither set up nor torn down, and
  `demoError()` says why.

Write the order down as a list first, then the code. Nothing calls it yet:
checkpoint 3 tests the start and a failed `Setup`, and checkpoint 6 real switches.

**Acceptance:** At checkpoint 3 the triangle appears. The transfer there breaks its
`Setup` on purpose: the log has the demo's name and the reason, and validation
names nothing left alive at exit. At checkpoint 6 two demos take turns, and an old
message goes away with the next switch. Nothing in this chapter runs
`switchDemo(nullptr)` or a lost device, so check those two lines against the
solution.

**Transfer:** `Setup` succeeds and the first `Resize` fails. What has become of
the demo that was running before, and what would it take to bring it back? Section
8 tries such a failure with the gradient.

<details>
<summary>Hint 1: the requested demo is not the active one</summary>

Set `m_demo` only when everything has succeeded. Until then the demo is the
function's parameter, which is enough to clean it up with, and `Record` cannot
reach it.

</details>

<details>
<summary>Hint 2: one way out for both failures</summary>

`Setup`, the first `Resize` and any later `Resize` can fail, and all three need
the same cleanup. Put it in `detachDemo`: tear the demo down, keep its name and
the message.

</details>

<details>
<summary>Hint 3: the calls you need</summary>

Chapter 8's `requireSafeDeviceIdle(m_device, "switching demos")` comes first; it
returns `VK_ERROR_DEVICE_LOST` for a lost device. `Deactivate` goes before every
`Teardown`. Build the `DemoContext` from `m_context`, `m_pipelineCache` and
`sceneTargets().formats`, and hand `sceneTargets()` to `Resize`.

</details>

<details>
<summary>Worked solution: switching and detaching demos</summary>

![Switching demos: request a demo, wait for previous GPU use, deactivate and tear down the old demo, set up the candidate, resize it, and only then publish the active pointer. A failure in Setup or Resize tears the candidate down, retains the error and leaves no active demo.](images/demo-switch-sequence.svg)

```cpp
void VulkanRenderer::switchDemo(demos::Demo* demo)
{
    // In-flight frames may still be using the old demo's pipelines and buffers.
    // A user-driven switch accepts a device-idle stall to keep teardown explicit.
    const VkResult idle = requireSafeDeviceIdle(m_device, "switching demos");

    if (m_demo != nullptr)
    {
        m_demo->Deactivate();
        m_demo->Teardown();
        m_demo = nullptr;
    }
    m_demoError.clear();
    if (idle == VK_ERROR_DEVICE_LOST)
    {
        m_demoError = "Device lost while switching demos; no new demo was initialized.";
        Log::error(m_demoError.c_str());
        return;
    }
    if (demo == nullptr) { return; }

    const demos::DemoContext context{
        .vulkan        = m_context,
        .pipelineCache = m_pipelineCache,
        .formats       = sceneTargets().formats,
    };

    // Resize right after Setup, so window-sized things are created in one place.
    if (auto result = demo->Setup(context); !result)
    {
        detachDemo(demo, result);
        return;
    }
    if (auto result = demo->Resize(sceneTargets()); !result)
    {
        detachDemo(demo, result);
        return;
    }
    m_demo = demo;
}

// A demo that failed in Setup or Resize. Teardown frees whatever it got as far
// as creating - it is safe after a partial Setup - and the reason is kept for
// the picker. The renderer carries on without a demo.
void VulkanRenderer::detachDemo(demos::Demo* demo, const InitializationResult& failure)
{
    demo->Deactivate();
    demo->Teardown();
    m_demoError = std::format("{}: {}", demo->Name(), failure.message());
    Log::error(m_demoError.c_str());
}
```

**Waiting for the whole device is fine here.** A frame in flight may still bind
the old demo's pipelines and read its buffers, so something has to wait. The
finer tools, waiting on both fences or a queue of objects to delete later, would
save little: a switch is rare, and the new demo's `Setup` compiles pipelines
anyway. `VulkanSwapchain::recreate` makes the same trade.

**`switchDemo` returns nothing** because it is not the only place a demo can
fail: a later `Resize` runs inside `drawFrame`, where no return value would
reach `main`. Both go through `detachDemo`, and `demoError()` is where the
picker finds out.

**The transfer: the previous demo does not come back.** It was torn down before
the new one's `Setup` began, and bringing it back would mean setting it up again,
which can fail as well. No demo is active, because `m_demo` was never set. The
renderer clears the target itself, and you pick something else.

</details>

### `recreateSwapchain`

The demo is told last, when every engine target it might refer to has been
rebuilt. Chapter 8's function ended with `writeCompositeSet()`; it ends like
this now:

```cpp
    writeCompositeSet();                                  // section 6, one binding

    // Chapter 09: the engine's targets are rebuilt; now the demo rebuilds what
    // it owns that depends on them. Still after vkDeviceWaitIdle. A demo that
    // cannot is detached, and the frame goes on without it.
    if (m_demo != nullptr)
    {
        if (const auto resized = m_demo->Resize(sceneTargets()); !resized)
        {
            detachDemo(m_demo, resized);
            m_demo = nullptr;
        }
    }
    return RecreateResult::Recreated;
}
```

If the engine's own `createSceneTarget` fails, the composite pass has nothing to
sample and the run ends. If a demo's `Resize` fails, the engine's targets are
fine, so only the demo goes. It goes here, before anything else is recorded,
because its next `Record` would use images that no longer exist.

### `shutdown`

The wait becomes Chapter 8's checked one, and the demo goes first, right after
it:

```cpp
void VulkanRenderer::shutdown()
{
    if (m_device != VK_NULL_HANDLE)
    {
        (void)requireSafeDeviceIdle(m_device, "shutting down the renderer");

        // Chapter 09: the demo first. It may hold ImGui textures, which need the
        // backend alive, and VMA allocations, which vmaDestroyAllocator checks for.
        if (m_demo != nullptr)
        {
            m_demo->Deactivate();
            m_demo->Teardown();
            m_demo = nullptr;
        }

        m_debugPanels.shutdown();   // Chapter 07 section 10: right after the demo
```

`ImGui_ImplVulkan_RemoveTexture` needs the backend that
`m_debugPanels.shutdown()` destroys. And because the demo is gone before
`vmaDestroyAllocator`, that call's assertion checks every demo for leaks: one
that forgets a `destroyBuffer` stops the Debug build at exit.

### Checkpoint 2: an empty workbench

Build and run. The triangle and its panel are gone, the background is still
animated by `main`, and the Frame panel works, also through a resize. This is
the state a failed demo will leave you in.

---

## 6. The triangle becomes a demo

**This is `Source/PillowFort/Demos/Triangle/`.** Move `ShaderParameters.h` and
`.cpp` there from `VulkanGraphics/`. Move, do not copy: the old pair would still
compile, as a second struct that nothing uses. Change the namespace in both
files, and the include in the `.cpp`:

```cpp
// Source/PillowFort/Demos/Triangle/ShaderParameters.h
// Moved here from VulkanGraphics/ by Chapter 09: the triangle's, not the engine's.
#pragma once

namespace pf::demos::triangle {
```

**Every demo has a nested namespace**, named after its folder in lower case. The
next demo will want a `ShaderParameters` and a `drawShaderParameters` too. Two
different structs of one name in `pf::demos` break the one-definition rule, and
of two functions with one name and signature the linker either complains
(`LNK2005`) or silently gives both demos the same one.

<a id="ch09-triangle-demo"></a>

### Attempt CH09-triangle-demo: put the triangle back

You have every line: `createTrianglePipeline`, the bind, push and draw, the
struct and its panel, and the animated clear color, which is still in `main`.
Write `TriangleDemo.h` and `TriangleDemo.cpp`, with a class
`pf::demos::triangle::TriangleDemo` that derives from `Demo`. Decide for each
line which of the five functions it belongs to, and for each value whether the
demo keeps it or is handed it. The animated clear color becomes the demo's own.
The pipeline takes both formats from the context, `color` and `depth`.

`main` runs it in the smallest way that works, which section 7 replaces. It
includes `"PillowFort/Demos/Triangle/TriangleDemo.h"`. Above the loop, after
`setInputForwarding`:

```cpp
    demos::triangle::TriangleDemo triangleDemo;   // section 7 makes this a list
    renderer.switchDemo(&triangleDemo);
```

and in the loop, after the `elapsedSeconds` lines:

```cpp
        if (renderer.demo() != nullptr) { triangleDemo.Update({ .elapsedSeconds = elapsedSeconds }); }
```

The two lines that filled `request` go, and `<cmath>` with them. What is left is
a default request, whose color now has another meaning:

```cpp
        // Its clear color is what the scene shows while no demo is active.
        const vulkan_graphics::FrameRequest request{};
```

`FrameRequest.h` says so:

```cpp
// Source/PillowFort/VulkanGraphics/FrameRequest.h
#pragma once

namespace pf::vulkan_graphics {

struct FrameRequest
{
    // From Chapter 09, what the scene target shows while no demo is active.
    // Each demo clears to its own color.
    float clearColor[4] = { 0.05f, 0.05f, 0.08f, 1.0f };
};

} // namespace pf::vulkan_graphics
```

**Acceptance:** The window looks like your screenshot again: the same bands, the
same animated background, the Shader panel under Frame with sliders that work.
Validation is silent through a resize and on closing, and `vmaDestroyAllocator`
does not assert.

**Transfer:** Return a failure from `Setup` right after the pipeline layout has
been created. What will the window show, what will the log say, and what must it
*not* say when you close the program? Try it, then take the line out. (While it
is in, the compiler warns about the code it can no longer reach.)

<details>
<summary>Hint 1: sort by how often</summary>

Made once: `Setup`. Every frame, on the CPU: `Update`. Every frame, into the
command buffer: `Record`. Nothing of the triangle depends on the window's size,
so `Resize` only returns success.

</details>

<details>
<summary>Hint 2: what the demo keeps</summary>

A copy of the context, the pipeline layout, the pipeline, the parameters and the
clear color. The first line of `Setup` copies the context. After that
`m_context.vulkan.device` stands where the renderer had `m_device`, and
`m_context.formats.color` where it named the scene format.

</details>

<details>
<summary>Hint 3: the shape of <code>Record</code> and <code>Teardown</code></summary>

`Record` is section 4's: `beginScenePass` with the clear color's address, bind,
push, draw, `endScenePass`, `handBackSceneTarget`, success. `Teardown` destroys
the pipeline and its layout and sets both handles to `VK_NULL_HANDLE`.

</details>

<details>
<summary>Worked solution: <code>TriangleDemo.h</code> and <code>.cpp</code></summary>

```cpp
// Source/PillowFort/Demos/Triangle/TriangleDemo.h
#pragma once

#include "PillowFort/Demos/Demo.h"
#include "PillowFort/Demos/Triangle/ShaderParameters.h"

namespace pf::demos::triangle {

class TriangleDemo final : public Demo
{
public:
    const char*          Name() const override { return "Triangle"; }
    InitializationResult Setup(const DemoContext& context) override;
    InitializationResult Resize(const vulkan_graphics::SceneTargets& targets) override;
    void                 Update(const FrameInput& input) override;
    InitializationResult Record(const RecordContext& frame) override;
    void                 Teardown() override;

private:
    DemoContext      m_context;                           // borrowed, from Setup
    VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;   // was VulkanRenderer's
    VkPipeline       m_pipeline       = VK_NULL_HANDLE;   // was VulkanRenderer's
    ShaderParameters m_parameters;                        // was m_triangleParameters
    VkClearColorValue m_clearColor{ { 0.05f, 0.05f, 0.08f, 1.0f } };   // was FrameRequest's
};

} // namespace pf::demos::triangle
```

```cpp
// Source/PillowFort/Demos/Triangle/TriangleDemo.cpp
#include "PillowFort/Demos/Triangle/TriangleDemo.h"

#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"

#include <cmath>
#include <cstddef>

namespace pf::demos::triangle {

// Chapter 06 sections 4, 5, and 8 with Chapter 08 section 5's push constant
// range - VulkanRenderer::createTrianglePipeline, moved.
InitializationResult TriangleDemo::Setup(const DemoContext& context)
{
    m_context = context;   // first, so Teardown works however far this gets

    const VkPushConstantRange pushRange{
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        .offset     = 0,
        .size       = sizeof(ShaderParameters),
    };
    static_assert(sizeof(ShaderParameters) <= 128, "Push constant budget exceeded.");

    // Chapter 08 section 8: GLSL starts the vec4 baseColor on a 16-byte boundary,
    // and padding0 is what puts the C++ member there too.
    static_assert(offsetof(ShaderParameters, baseColor) == 16, "ShaderParameters no longer matches its GLSL block.");

    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 0,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    VkPipelineLayout createdPipelineLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &layoutInfo, nullptr, &createdPipelineLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the triangle.");
    }
    m_pipelineLayout = createdPipelineLayout;

    const vulkan_graphics::GraphicsPipelineDesc triangle{
        .vertexShader   = "Triangle/Triangle.vert.spv",
        .fragmentShader = "Triangle/Triangle.frag.spv",
        .colorFormats   = { &m_context.formats.color, 1 },
        .depthFormat    = m_context.formats.depth,   // none yet; matches the pass when Chapter 10 adds one
        .layout         = m_pipelineLayout,
    };
    m_pipeline = vulkan_graphics::createGraphicsPipeline(m_context.vulkan.device, m_context.pipelineCache,
                                                         triangle);
    if (m_pipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the triangle pipeline failed.");
    }
    return InitializationResult::success();
}

// The triangle owns nothing sized to the window.
InitializationResult TriangleDemo::Resize(const vulkan_graphics::SceneTargets& /*targets*/)
{
    return InitializationResult::success();
}

void TriangleDemo::Update(const FrameInput& input)
{
    drawShaderParameters(m_parameters);   // the panel from Chapter 07 section 9
    m_parameters.time = input.elapsedSeconds;

    // Chapter 05's animated clear color, now the triangle's own background.
    m_clearColor.float32[0] = 0.5f + 0.5f * std::sin(input.elapsedSeconds);
}

InitializationResult TriangleDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;

    vulkan_graphics::beginScenePass(commandBuffer, frame.targets, &m_clearColor);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline);
    vkCmdPushConstants(commandBuffer, m_pipelineLayout,
                       VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(ShaderParameters), &m_parameters);
    vkCmdDraw(commandBuffer, 3, 1, 0, 0);   // 3 vertices, 1 instance

    vulkan_graphics::endScenePass(commandBuffer);
    vulkan_graphics::handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}

// Safe after a partial Setup: destroying a null handle is a no-op. Leaves the
// demo as Setup found it, so switching back to it sets it up again.
void TriangleDemo::Teardown()
{
    vkDestroyPipeline(m_context.vulkan.device, m_pipeline, nullptr);
    vkDestroyPipelineLayout(m_context.vulkan.device, m_pipelineLayout, nullptr);
    m_pipeline       = VK_NULL_HANDLE;
    m_pipelineLayout = VK_NULL_HANDLE;
}

} // namespace pf::demos::triangle
```

`GraphicsPipelineDesc::colorFormats` is a `std::span`, which does not own what
it points at. Here it points at a member, which outlives the call. The shaders
do not move: `Shaders/Triangle/` is already a demo's shader folder.

In the transfer, the window shows the default request's dark blue-grey, and the
log has `Triangle:` and your message. On closing, validation must not name a
`VkPipelineLayout` still alive: `detachDemo` called `Teardown`, which destroyed
the layout and passed a null pipeline.

</details>

### Checkpoint 3: the same triangle, as a demo

Regenerate, because files moved, then build and run. Compare with your
screenshot once more. Then do the transfer above: it tests section 5's
`detachDemo` too.

### Where a demo's panel goes: `beginDemoPanel`

The triangle is a demo now. Before there are several, their panels need one place
and one set of rules, which is the rest of this section; the list of demos and
the picker come in section 7.

A demo's panel opens in the left column, under Frame, at y = 260. (From Chapter 10
on a 3D demo has a Camera panel there, and its own panel opens below that, at
y = 510.) Both are distances at 100% UI scale. In a 1280 × 720 window the lower
place leaves 200 pixels to the bottom, and at the end of Chapter 27 the grass's panel has
more than sixty rows. A panel that sizes itself to its contents runs off the screen there.

So a demo's panel opens through one function, which places it, scales it, and
stops it at the bottom edge; what does not fit scrolls. It belongs in
`DebugPanels`, which depends on no demo. **This is
`Source/PillowFort/DebugPanels/DemoPanel.h`:**

```cpp
// Source/PillowFort/DebugPanels/DemoPanel.h
#pragma once

#include <imgui.h>

namespace pf::debug_panels {

// Where a demo's main panel opens: the left column, under the engine's windows.
enum class DemoPanelSlot
{
    BelowFrame,    // under Chapter 07's "Frame": a demo without a camera
    BelowCamera,   // under Chapter 10's "Camera": a demo with one
};

float uiPixels(float baselinePixels);
ImVec2 uiPosition(float baselineX, float baselineY);
ImVec2 clampUiPosition(ImVec2 position);

// ImGui::Begin for a demo's main panel. Opens it at its slot the first time, fits it to
// its contents, and stops it at the bottom of the screen; what does not fit scrolls.
// Returns what Begin returns. Call ImGui::End afterwards either way, as after Begin.
bool beginDemoPanel(const char* name, DemoPanelSlot slot);

// The height limit on its own, for a demo's other windows, which open elsewhere. Call it
// just before their ImGui::Begin.
void stopNextWindowAtScreenBottom();

} // namespace pf::debug_panels
```

`uiPixels` scales a distance, `clampUiPosition` keeps a window's top left corner
on screen, and `uiPosition` does both for a panel's first place. In a window too
narrow for the scale it also moves the panel left until 360 scaled pixels fit.

The height limit is a function, not a number. ImGui can call one while it sizes
a window, and hands it the window's position (`Pos`) and the size it is about to
take (`DesiredSize`), which the function may lower. A fixed height worked out
from y = 510 would stay 200 pixels wherever you dragged the panel; measured from
`Pos` every frame, the limit moves with it. (The width is capped the same way.)
**This is `DemoPanel.cpp`:**

```cpp
// Source/PillowFort/DebugPanels/DemoPanel.cpp
#include "PillowFort/DebugPanels/DemoPanel.h"

#include <imgui.h>

#include <algorithm>
#include <cfloat>

// File scope, above the namespace block. ImGui calls this while it sizes the window,
// once the window has its position: the window may be as tall as the room between its
// top edge and the bottom of the screen, less the 10-pixel margin, and no taller.
// (ImGui still keeps the title bar, however little room there is.)
static void stopAtScreenBottom(ImGuiSizeCallbackData* data)
{
    const float margin = pf::debug_panels::uiPixels(10.0f);
    const float room = std::max(ImGui::GetStyle().WindowMinSize.y,
        ImGui::GetIO().DisplaySize.y - margin - data->Pos.y);
    data->DesiredSize.x = std::min(data->DesiredSize.x,
        std::max(ImGui::GetStyle().WindowMinSize.x, ImGui::GetIO().DisplaySize.x - margin - data->Pos.x));
    data->DesiredSize.y = std::min(data->DesiredSize.y, room);
}

namespace pf::debug_panels {

float uiPixels(float baselinePixels)
{
    return baselinePixels * ImGui::GetStyle().FontScaleMain;
}

ImVec2 clampUiPosition(ImVec2 position)
{
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const float margin = uiPixels(10.0f);
    ImVec2 minimum = ImGui::GetStyle().WindowMinSize;
    minimum.y = std::max(minimum.y, ImGui::GetFrameHeight() * 2.0f + ImGui::GetStyle().WindowPadding.y * 2.0f);
    position.x = std::clamp(position.x, margin, std::max(margin, display.x - minimum.x - margin));
    position.y = std::clamp(position.y, margin, std::max(margin, display.y - minimum.y - margin));
    return position;
}

ImVec2 uiPosition(float baselineX, float baselineY)
{
    ImVec2 position = clampUiPosition(ImVec2(uiPixels(baselineX), uiPixels(baselineY)));
    const float margin = uiPixels(10.0f);
    // Leave room for a normal tool panel when a scaled column no longer fits.
    const float reserve = std::min(uiPixels(360.0f), ImGui::GetIO().DisplaySize.x - 2.0f * margin);
    position.x = std::min(position.x, std::max(margin, ImGui::GetIO().DisplaySize.x - reserve - margin));
    return position;
}

void stopNextWindowAtScreenBottom()
{
    // No fixed limits: the callback caps the height every frame from where the window is
    // now, so a window dragged higher has room to grow.
    ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), ImVec2(FLT_MAX, FLT_MAX), stopAtScreenBottom);
}

bool beginDemoPanel(const char* name, DemoPanelSlot slot)
{
    // The left column on first use, with room for Frame's global scale control.
    const float top = slot == DemoPanelSlot::BelowFrame ? 260.0f : 510.0f;
    ImGui::SetNextWindowPos(uiPosition(10.0f, top), ImGuiCond_FirstUseEver);
    stopNextWindowAtScreenBottom();
    return ImGui::Begin(name, nullptr, ImGuiWindowFlags_AlwaysAutoResize);   // fits its contents, up to the cap
}

} // namespace pf::debug_panels
```

Two callers change. In `ImGuiDebugPanels.cpp`, remove the file-local `uiPixels`
and include `"PillowFort/DebugPanels/DemoPanel.h"`. In its
`drawFrameStatistics`, these two lines replace the locals `margin`, `display`
and `minimum`, the `SetNextWindowPos` call and the
`SetNextWindowSizeConstraints` call:

```cpp
    ImGui::SetNextWindowPos(uiPosition(10.0f, 10.0f), ImGuiCond_FirstUseEver);
    stopNextWindowAtScreenBottom();
```

In the triangle's `ShaderParameters.cpp`, the same include takes the place of
`<algorithm>`. The statements from `scale` through `ImGui::Begin` go, and
`drawShaderParameters` begins:

```cpp
bool drawShaderParameters(ShaderParameters& parameters)
{
    bool changed = false;
    if (debug_panels::beginDemoPanel("Shader", debug_panels::DemoPanelSlot::BelowFrame))
    {
```

The `ImGui::End()` after the `if` stays. `beginDemoPanel` is a `Begin`: it needs
its `End` whether it returned true or not.

A long panel has one more habit, from Chapter 21 on: each group of controls goes
under `if (ImGui::CollapsingHeader("Name"))`, a bar that is closed until you
click it, while the measurements stay in view.

<a id="ui-stage-boundary"></a>

<details>
<summary>Later stages change this chapter's code</summary>

This chapter's panels are floating windows, and its `beginDemoPanel` opens a
native ImGui window that `ImGui::End` closes. The assembled reference later
turns those windows into sections of one shared workspace; the
[transfer at the end of this chapter](#control-workspace-transfer) is that
redesign. Its `beginPanel`, `beginDemoPanel` and `appendPanel` are always closed
with `debug_panels::endPanel`, even when their category is hidden and nothing
was opened: an `ImGui::End` there would close a window the call never began. Do
not mix the two versions.

</details>

<a id="guarded-float-widgets"></a>

### A guarded float slider

**Break it first.** Regenerate, because `DemoPanel` is new, then build and run.
Ctrl+click the Amplitude slider, type `nan` into the box that opens, and press
Enter. What happens to the triangle, and why?

And a second question. Chapter 7, section 9 said that
`ImGuiSliderFlags_AlwaysClamp` holds a typed number to the slider's range, but
not a typed "nan". How would you write a clamp, and why does a NaN get through
it?

<details>
<summary>Check your answer</summary>

ImGui reads the box with `sscanf("%f")`, which takes "nan" and "inf" as numbers.
A NaN, "not a number", is what 0/0 gives, and any arithmetic it enters gives a
NaN again. The shader multiplies the band by the amplitude, so every pixel of
the triangle becomes NaN. An RTX 4060 shows that as black; another GPU may show
something else.

A clamp asks whether the value is below the low end, then whether it is above
the high end. With a NaN, `<` and `>` are both false, so both answers are no and
the value stays.

</details>

In a later chapter such a value reaches a GPU buffer, or makes a demo's `Record`
refuse the frame, which ends the program. So every float slider in this guide is
a guarded one: after ImGui has run, it puts the old value back if the new one is
not finite. It takes ImGui's arguments and sits in `DemoPanel`, which every
demo's panel includes already. In `DemoPanel.h`, after the line
`void stopNextWindowAtScreenBottom();`:

```cpp
// A float slider that puts back a value an edit leaves not finite; true only if the value changed.
bool sliderFloat(const char*, float*, float, float, const char* = "%.3f", ImGuiSliderFlags = 0);
```

The repair is a function of its own, because the drags of later chapters need it
too. It gets the value from before the widget ran, and a fallback in case that
one was not finite either. It returns whether the value has changed, compared
bit for bit, so an edit that was put back does not count as one. In
`DemoPanel.cpp`, add `<cmath>` and `<cstring>` to the includes, and directly
under `stopAtScreenBottom`, at file scope:

```cpp
// File scope, above the namespace block.
static bool keepFinite(float* values, const float* before, int count, float fallback)
{
    for (int i = 0; i < count; ++i)
    {
        if (!std::isfinite(values[i])) { values[i] = std::isfinite(before[i]) ? before[i] : fallback; }
    }
    return std::memcmp(values, before, sizeof(float) * count) != 0;
}
```

The slider repairs only when ImGui reports an edit, so a slider nobody touched
never changes a value that code set. Its fallback is the low end of its range.
Inside the namespace block, after `beginDemoPanel`:

```cpp
bool sliderFloat(const char* label, float* value, float low, float high, const char* format,
                 ImGuiSliderFlags flags)
{
    const float before = *value;
    return ImGui::SliderFloat(label, value, low, high, format, flags)
        && keepFinite(value, &before, 1, std::min(low, high));
}
```

**The color editor has the same hole.** Right-click it and choose `0.00..1.00`:
each channel is a drag then, and takes typed text. Its repair needs one thing
more. In the HSV display ImGui works red, green and blue out from hue,
saturation and value, so one bad hue can spoil all three, and the whole color
has to go back. A channel that was not finite even before the edit falls back to
0, and alpha to 1, so the color stays visible. Under `keepFinite`:

```cpp
// File scope, above the namespace block.
static bool keepFiniteColor(float* values, const float* before, int count)
{
    for (int i = 0; i < count; ++i)
    {
        if (!std::isfinite(values[i]) && std::isfinite(before[i])) { std::memcpy(values, before, sizeof(float) * count); break; }
    }
    keepFinite(values, before, std::min(count, 3), 0.0f);
    if (count == 4) { keepFinite(values + 3, before + 3, 1, 1.0f); }
    return std::memcmp(values, before, sizeof(float) * count) != 0;
}
```

`colorEdit4` saves the color first. With `ImGuiColorEditFlags_NoAlpha` ImGui
reads and writes only three floats, and so does this. In `DemoPanel.h`, after
`sliderFloat`:

```cpp
// A colour editor that puts the whole colour back when an edit leaves a channel not finite.
bool colorEdit4(const char*, float*, ImGuiColorEditFlags = 0);
```

and in `DemoPanel.cpp`, after `sliderFloat`:

```cpp
bool colorEdit4(const char* label, float* value, ImGuiColorEditFlags flags)
{
    const int count = (flags & ImGuiColorEditFlags_NoAlpha) ? 3 : 4;
    float before[4];
    std::memcpy(before, value, sizeof(float) * count);
    return ImGui::ColorEdit4(label, value, flags) && keepFiniteColor(value, before, count);
}
```

The guard looks only for values that are not finite. A number outside the range,
typed into the box, is kept. Now the triangle's three controls, in
`ShaderParameters.cpp`:

```cpp
        changed |= debug_panels::sliderFloat("Amplitude", &parameters.amplitude, 0.0f, 4.0f);
        changed |= debug_panels::sliderFloat("Frequency", &parameters.frequency, 0.1f, 32.0f);
        changed |= debug_panels::colorEdit4("Base color", parameters.baseColor);
```

Later chapters guard their drags the same way, each with a function added where a
panel first calls it; `dragFloat3` in Chapter 12 is the first. Integer sliders
stay `ImGui::` calls: ImGui reads their text as an integer, and "nan" is not one.

### Checkpoint 4: a panel that behaves

Build and run.

- Type `nan` into Amplitude again. The slider keeps its value.
- Drag the Shader panel by its title bar to the bottom of the window. Once its
  rows reach the edge it gets shorter and shows a scrollbar. Drag it back up and
  it grows to fit its rows.

---

## 7. `SandboxGame`: the list, the picker, and the loop

`main` holds one demo by hand. Now it gets a list, a way to choose from it, and
a loop that knows only `Demo`.

### Registration is one line

`SandboxGame` constructs everything explicitly, so the list of demos is a
variable in `main`. These lines take the place of the two above the loop:

```cpp
    // Chapter 09: every demo, in the order the picker lists them. Adding a demo
    // is one line here, plus its #include. SandboxGame owns them all; the
    // renderer borrows the active one.
    std::vector<std::unique_ptr<demos::Demo>> demoList;
    demoList.push_back(std::make_unique<demos::triangle::TriangleDemo>());

    std::vector<const char*> demoNames;
    for (const std::unique_ptr<demos::Demo>& demo : demoList) { demoNames.push_back(demo->Name()); }

    // A demo that fails is reported, not fatal: the renderer detaches it, shows
    // its own clear color, and keeps the reason, which the picker displays.
    size_t selectedDemo = findDemo(demoNames, settings.demo);
    renderer.switchDemo(demoList[selectedDemo].get());
```

`main` includes each demo's header, plus `<memory>`, `<span>`, `<string>` and
`<vector>`. Every demo is constructed here; only the selected one is set up.

<details>
<summary>Why a demo does not register itself</summary>

A static object in the demo's file, whose constructor adds it to a global list,
would save the line in `main`. Here it would silently not happen. Demos live in
the `PillowFortEngine` static library, and a linker takes an object file out of a
static library only when something refers to a symbol in it. Nothing refers to a
file that only registers itself, so it is left out, and the demo is missing
without an error. The line in `main` is the reference that links it.

</details>

### Starting on a demo: `--demo`

A scripted run cannot click, and you will not want to after every launch. A demo
is not a renderer setting, so `parseSettings` now returns a struct with both:

```cpp
// Everything the command line chooses: Chapter 05's renderer settings, and
// from Chapter 09 the demo to start on.
struct LaunchSettings
{
    vulkan_graphics::RendererSettings renderer;
    std::string                       demo;   // part of a demo's Name(); empty = the first one
};
```

In `parseSettings`, the return type and the local become `LaunchSettings`, the
two branches write `settings.renderer.preferredGpu` and
`settings.renderer.presentMode`, and one branch joins them before the final
`else`:

```cpp
        else if (key == "--demo")
        {
            settings.demo = value;
        }
```

`main` parses first (`const LaunchSettings settings = parseSettings(argc, argv);`
is its first line) and passes `settings.renderer` to `renderer.initialize`. A
part of the name is enough, as for `--gpu`:

```cpp
// File scope. The first demo whose name contains `part`, so `--demo Grad` is
// enough; the first demo when `part` is empty or matches nothing.
static size_t findDemo(std::span<const char* const> names, std::string_view part)
{
    if (part.empty()) { return 0; }
    for (size_t i = 0; i < names.size(); ++i)
    {
        if (std::string_view(names[i]).find(part) != std::string_view::npos) { return i; }
    }
    Log::warning(std::format("No demo matches --demo \"{}\"; starting the first.", part).c_str());
    return 0;
}
```

### The picker

It joins the panels every demo shares. It takes names, not demos, so that
`DebugPanels` does not depend on `Demos`. In `ImGuiDebugPanels.h`, after
`drawPresentModePicker`:

```cpp
    bool drawDemoPicker(std::span<const char* const> names, size_t& current,
                        const std::string& status);                            // Chapter 09 section 7
```

and in `ImGuiDebugPanels.cpp`:

```cpp
// Chapter 09 section 7. Returns true when the user picked a different demo;
// `current` is updated. `status` is shown under the list when not empty.
bool ImGuiDebugPanels::drawDemoPicker(std::span<const char* const> names, size_t& current,
                                      const std::string& status)
{
    bool changed = false;

    // Pinned to the top-right corner, clear of "Frame" and of a demo's panel.
    // ImGuiCond_Always rather than FirstUseEver, so it follows the corner when
    // the window shrinks instead of being left outside it. Fixed width; the
    // height follows the list and the status line, with scrolling on smaller viewports.
    const ImGuiIO& io = ImGui::GetIO();
    const float margin = uiPixels(10.0f);
    const float width = std::min(uiPixels(240.0f), std::max(1.0f, io.DisplaySize.x - 2.0f * margin));
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - margin, margin), ImGuiCond_Always,
                            ImVec2(1.0f, 0.0f));
    ImGui::SetNextWindowSizeConstraints(ImVec2(width, 0.0f),
        ImVec2(width, std::max(ImGui::GetStyle().WindowMinSize.y, io.DisplaySize.y - 2.0f * margin)));
    if (ImGui::Begin("Demos", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        for (size_t i = 0; i < names.size(); ++i)
        {
            if (ImGui::Selectable(names[i], i == current) && i != current)
            {
                current = i;
                changed = true;
            }
        }
        if (!status.empty())
        {
            ImGui::Separator();
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.45f, 0.45f, 1.0f));
            ImGui::TextWrapped("%s", status.c_str());
            ImGui::PopStyleColor();
        }
    }
    ImGui::End();
    return changed;
}
```

`main` passes `renderer.demoError()` as the status. A demo that failed stays
selected in the list. To try it again, pick another and come back: a click on
the selected entry is not a change, and runs no `Setup`.

### The loop

The event filter keeps what it lets through, for the demo. Declare `demoEvents`
beside `io`:

```cpp
        const ImGuiIO&             io = ImGui::GetIO();
        std::vector<window::Event> demoEvents;
```

and `push_back` in place of the comment that ended the loop body ("Anything left
is the application's"):

```cpp
            if (io.WantCaptureKeyboard && event.isKeyboard()) { continue; }
            demoEvents.push_back(event);
```

**Where does the picker go?** It is an ImGui window, so it is drawn somewhere
between `beginUiFrame` and `drawFrame`, and a click calls `switchDemo` at once,
which tears the old demo down. Should that come before or after the active
demo's `Update`? Think of a demo whose panel shows one of its own textures.

<details>
<summary>Check your answer</summary>

Before. An ImGui call draws nothing yet; it adds to this frame's draw lists, and
`drawFrame` renders those. After the old demo's `Update`, the lists may name a
descriptor set that its `Teardown` has just destroyed. Before it, the old demo
has added nothing this frame. And the new demo gets its first `Update` before its
first `Record`, as section 2 promises.

</details>

So the picker goes right after the present-mode picker:

```cpp
        // Chapter 09: switch before Update, so a demo is never torn down after
        // it has drawn ImGui widgets that this frame will still render.
        if (renderer.debugPanels().drawDemoPicker(demoNames, selectedDemo, renderer.demoError()))
        {
            renderer.switchDemo(demoList[selectedDemo].get());
        }
```

and the active demo's `Update` stands where the triangle's was:

```cpp
        if (demos::Demo* demo = renderer.demo(); demo != nullptr)
        {
            demo->Update({
                .deltaSeconds   = std::min(frameMilliseconds / 1000.0f, 0.1f),   // no leap after a stall
                .elapsedSeconds = elapsedSeconds,
                .events         = demoEvents,
            });
        }
```

- **`events`** is a span over this frame's `demoEvents`, valid only during the
  call. A window resize never appears in it; a demo hears about that through
  `Resize`, when the new targets exist.
- **`deltaSeconds`** is capped at a tenth of a second. The first frame after the
  window was minimized, or after Windows' resize loop held the program (Chapter
  2, section 4), measures the whole pause, and a camera or a particle would
  leap by all of it at once. The Frame panel still shows the true frame time.
- **`elapsedSeconds`** is the time since startup, not capped.

After the loop, `renderer.shutdown()` tears the active demo down first (section
5). The demo objects go when `demoList` does, at the end of `main`, after Vulkan
is gone; their destructors have nothing left to do.

### Checkpoint 5: a picker with one entry

Build and run. A Demos panel in the top right corner lists Triangle, selected.
Start once with `--demo Tri` and once with `--demo Nothing`, and read the log.

---

## 8. The second demo

ROADMAP's exit check for this step: *adding a second demo touches only its own
folder plus one registration line.* You will write that demo, and check the
claim with `git status`.

### Two changes to the engine first

They are made once, for every demo to come.

**A demo's own shared header.** A push-constant block has a C++ side and a GLSL
side, and one header serves both (Chapter 8, section 8). A demo's header goes in
its own shader folder, as `Shaders/<Name>/<Name>Types.h`;
`Shaders/Include/SharedShaderTypes.h` is for what more than one demo uses. GLSL
finds it beside the shader, where a quoted include looks first. (An include that
is not there, such as `"Color.glsl"`, is found through the `-I` for
`Shaders/Include` that Chapter 6's build passes to `glslc`.) C++ needs
`Shaders/` on its include path, to say `"Gradient/GradientTypes.h"`. **This is
the common `includedirs` in `premake5.lua`:**

```lua
        "Source",
        "Shaders",                       -- a demo's own <Name>/<Name>Types.h (Chapter 09 section 8)
        "Shaders/Include",               -- SharedShaderTypes.h, shared with GLSL (Chapter 08 section 8)
```

**`colorEdit3`**, section 6's `colorEdit4` with three channels. In
`DemoPanel.h`, after `colorEdit4`:

```cpp
bool colorEdit3(const char*, float*, ImGuiColorEditFlags = 0);
```

and in `DemoPanel.cpp`, after `colorEdit4`:

```cpp
bool colorEdit3(const char* label, float* value, ImGuiColorEditFlags flags)
{
    float before[3];
    std::memcpy(before, value, sizeof before);
    return ImGui::ColorEdit3(label, value, flags) && keepFiniteColor(value, before, 3);
}
```

Regenerate, build, and commit, so that `git status` starts out empty.

<a id="ch09-second-demo"></a>

### Attempt CH09-second-demo: a gradient, by yourself

Write a demo named Gradient, with the class
`pf::demos::gradient::GradientDemo`. It fills the window with a blend from one
color at the top to another at the bottom, and its panel edits both.

- The files are `GradientDemo.h` and `.cpp` in
  `Source/PillowFort/Demos/Gradient/`, and `GradientTypes.h` and
  `Gradient.frag.glsl` in `Shaders/Gradient/`. The shader build picks up any
  `Shaders/<Name>/*.frag.glsl` when you regenerate.
- The vertex shader exists: `Fullscreen/Fullscreen.vert.spv`, from Chapter 6,
  section 2. It hands the fragment shader `uv` at location 0, a `vec2` whose `y`
  is 0 at the top.
- `GradientTypes.h` holds one struct for both languages, `GradientParameters`,
  with two `vec4` colors. It has the shape of `SharedShaderTypes.h`, which it
  includes for its `vec4`, but stands in the demo's own namespace: two demos may
  want the same name.
- The colors come from `colorEdit3`, so they are sRGB. Blend them in linear
  light.
- The pass writes every pixel, so it needs no clear.
- The panel opens below Frame. Under the two colors it shows how often `Resize`
  has been called, and the last extent.
- `main` gets one `#include` and one `push_back`.

Before you run it, predict: you start on the triangle, switch to the gradient,
change the present mode once, switch away and come back. Which number does the
panel show?

**Acceptance:** Both demos are in the picker, each with its own panel, and
switching back and forth twenty times is validation-clean. The panel's count
matches your prediction. `git status` lists the two Gradient folders and
`Main.cpp`, and nothing else.

**Transfer:** Make the gradient fail, first in `Setup`, by naming a shader that does
not exist. Then repair that, and let `Resize` return a failure when the window is
narrower than 1000 pixels:

- Narrow the window while the gradient runs.
- In the narrow window, pick the triangle and then the gradient again. Now its
  first `Resize` fails, which is section 5's transfer.
- Widen the window. Does the gradient come back?

Each time, predict first: what does the window show, what does the picker say, and
can you still pick the triangle?

<details>
<summary>Hint 1: start from the triangle</summary>

Copy the triangle's two class files. In `Setup`, three things differ: the push
constants are read by the fragment stage only, the two shader names, and the
struct whose size you push. The two `static_assert`s go, because `GradientTypes.h`
checks its own size. Say the same stage in `vkCmdPushConstants`. The panel can be a
file-scope function in the `.cpp`, since nothing else needs it.

</details>

<details>
<summary>Hint 2: one header, two languages</summary>

An include guard, then `#include "SharedShaderTypes.h"`. Under
`#ifdef __cplusplus`, open `namespace pf::demos::gradient` and add
`using shared::vec4;`. Then the struct, seen by both. Then, for C++ again, a
`static_assert` that its size is 32, and the closing brace.

</details>

<details>
<summary>Hint 3: the fragment shader</summary>

It needs `#extension GL_GOOGLE_include_directive : require`, then `"Color.glsl"`
for `srgbToLinear` and `"GradientTypes.h"`. Decode both colors, then
`mix(top, bottom, uv.y)`.

</details>

<details>
<summary>Worked solution: the gradient's four files</summary>

```c
/* Shaders/Gradient/GradientTypes.h - the gradient's push constants, in both languages. */
#ifndef PF_GRADIENT_TYPES_H
#define PF_GRADIENT_TYPES_H

#include "SharedShaderTypes.h"   /* the vec4 alias on the C++ side */

#ifdef __cplusplus
    namespace pf::demos::gradient {
    using shared::vec4;
#endif

struct GradientParameters
{
    vec4 topColor;      /* sRGB, as ImGui's swatch shows it; the shader decodes */
    vec4 bottomColor;
};

#ifdef __cplusplus
    static_assert(sizeof(GradientParameters) == 32, "GradientParameters layout drifted.");
    }
#endif

#endif
```

```glsl
// Shaders/Gradient/Gradient.frag.glsl - drawn with Fullscreen/Fullscreen.vert.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "Color.glsl"           // Shaders/Include: srgbToLinear (Chapter 08 section 5)
#include "GradientTypes.h"      // beside this file

layout(location = 0) in  vec2 uv;
layout(location = 0) out vec4 outColor;

layout(push_constant) uniform GradientBlock
{
    GradientParameters parameters;
};

void main()
{
    // Both colors came from ImGui swatches: decode, then blend in linear light.
    vec3 top    = srgbToLinear(parameters.topColor.rgb);
    vec3 bottom = srgbToLinear(parameters.bottomColor.rgb);
    outColor    = vec4(mix(top, bottom, uv.y), 1.0);   // uv.y is 0 at the top: Vulkan's Y points down
}
```

```cpp
// Source/PillowFort/Demos/Gradient/GradientDemo.h
#pragma once

#include "PillowFort/Demos/Demo.h"

#include "Gradient/GradientTypes.h"   // Shaders/Gradient/, shared with the shader

#include <cstdint>

namespace pf::demos::gradient {

class GradientDemo final : public Demo
{
public:
    const char*          Name() const override { return "Gradient"; }
    InitializationResult Setup(const DemoContext& context) override;
    InitializationResult Resize(const vulkan_graphics::SceneTargets& targets) override;
    void                 Update(const FrameInput& input) override;
    InitializationResult Record(const RecordContext& frame) override;
    void                 Teardown() override;

private:
    DemoContext        m_context;
    VkPipelineLayout   m_pipelineLayout = VK_NULL_HANDLE;
    VkPipeline         m_pipeline       = VK_NULL_HANDLE;
    GradientParameters m_parameters{
        .topColor    = { 0.10f, 0.20f, 0.45f, 1.0f },
        .bottomColor = { 0.95f, 0.60f, 0.30f, 1.0f },
    };
    VkExtent2D         m_extent{};          // from the last Resize, shown on the panel
    uint32_t           m_resizeCount = 0;
};

} // namespace pf::demos::gradient
```

```cpp
// Source/PillowFort/Demos/Gradient/GradientDemo.cpp
#include "PillowFort/Demos/Gradient/GradientDemo.h"

#include "PillowFort/DebugPanels/DemoPanel.h"
#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"

#include <imgui.h>

// File scope, above the namespace block. The gradient's panel; nothing else
// needs it, so it is not even in the header.
static void drawGradientPanel(pf::demos::gradient::GradientParameters& parameters,
                              VkExtent2D extent, uint32_t resizeCount)
{
    if (pf::debug_panels::beginDemoPanel("Gradient", pf::debug_panels::DemoPanelSlot::BelowFrame))
    {
        pf::debug_panels::colorEdit3("Top", &parameters.topColor.x);
        pf::debug_panels::colorEdit3("Bottom", &parameters.bottomColor.x);
        ImGui::Text("Resize calls: %u (last %u x %u)", resizeCount, extent.width, extent.height);
    }
    ImGui::End();
}

namespace pf::demos::gradient {

InitializationResult GradientDemo::Setup(const DemoContext& context)
{
    m_context = context;   // first, so Teardown works however far this gets

    const VkPushConstantRange pushRange{
        .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,   // only the fragment shader reads it
        .offset     = 0,
        .size       = sizeof(GradientParameters),
    };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 0,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    VkPipelineLayout createdPipelineLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &layoutInfo, nullptr, &createdPipelineLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the gradient.");
    }
    m_pipelineLayout = createdPipelineLayout;

    const vulkan_graphics::GraphicsPipelineDesc gradient{
        .vertexShader   = "Fullscreen/Fullscreen.vert.spv",   // Chapter 06 section 2's, shared
        .fragmentShader = "Gradient/Gradient.frag.spv",
        .colorFormats   = { &m_context.formats.color, 1 },
        .depthFormat    = m_context.formats.depth,
        .layout         = m_pipelineLayout,
    };
    m_pipeline = vulkan_graphics::createGraphicsPipeline(m_context.vulkan.device, m_context.pipelineCache,
                                                         gradient);
    if (m_pipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the gradient pipeline failed.");
    }
    return InitializationResult::success();
}

// Nothing here is sized to the window either; the gradient only remembers what
// it was told, so the panel can show that the hook ran.
InitializationResult GradientDemo::Resize(const vulkan_graphics::SceneTargets& targets)
{
    m_extent = targets.extent;
    ++m_resizeCount;
    return InitializationResult::success();
}

void GradientDemo::Update(const FrameInput& /*input*/)
{
    drawGradientPanel(m_parameters, m_extent, m_resizeCount);
}

InitializationResult GradientDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;

    // nullptr: no clear. The fullscreen triangle writes every pixel (Chapter 05's
    // LOAD_OP_DONT_CARE case).
    vulkan_graphics::beginScenePass(commandBuffer, frame.targets, nullptr);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline);
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(GradientParameters), &m_parameters);
    vkCmdDraw(commandBuffer, 3, 1, 0, 0);

    vulkan_graphics::endScenePass(commandBuffer);
    vulkan_graphics::handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}

void GradientDemo::Teardown()
{
    vkDestroyPipeline(m_context.vulkan.device, m_pipeline, nullptr);
    vkDestroyPipelineLayout(m_context.vulkan.device, m_pipelineLayout, nullptr);
    m_pipeline       = VK_NULL_HANDLE;
    m_pipelineLayout = VK_NULL_HANDLE;
}

} // namespace pf::demos::gradient
```

`&parameters.topColor.x` hands `colorEdit3` the address of three floats in a
row: `glm::vec4` stores `x`, `y`, `z`, `w` in that order.

In `main`, one line after the triangle's:

```cpp
    demoList.push_back(std::make_unique<demos::gradient::GradientDemo>());
```

and `#include "PillowFort/Demos/Gradient/GradientDemo.h"` beside the triangle's
include.

**The prediction.** 3. The switch to the gradient calls `Resize` once, right after
`Setup`. A new present mode means a new swapchain, so it is called again, with the
same extent. Coming back is a new `Setup`, with a `Resize` after it. The count is
CPU state, so switching away does not reset it.

**The transfer.** Each time the window goes on with the dark blue-grey clear color,
the picker shows `Gradient:` and the reason, and the triangle can be picked. Picked
again in the narrow window, the gradient fails in `switchDemo` instead of
`recreateSwapchain`, with the same result. Widening the window does not bring it
back: it is detached, and nothing calls it any more. With the window wide again,
pick the triangle and then the gradient.

</details>

### Checkpoint 6: two demos

Regenerate, because files were added, then build and run, and go through the
acceptance and the transfer above. This is also how every later demo starts:
copy the gradient's two folders and rename.

---

## 9. What runs when

The whole harness on one page. Keep it open while you write a demo.

| When | Order |
| --- | --- |
| Startup | `renderer.initialize` (no demo) → `main` constructs every demo → `switchDemo(first or --demo)` |
| `switchDemo(demo)` | `requireSafeDeviceIdle` → old `Deactivate` and `Teardown` → new `Setup(context)` → new `Resize(targets)` → active (a failure at either step: `detachDemo`, section 5) |
| Every frame, in `main` | `pollEvents` → skip if now minimized → `beginUiFrame` → drain and filter events → frame statistics and present-mode picker → demo picker (a switch happens here) → active `Update(input)` → `drawFrame` |
| Inside `drawFrame` | fence wait for this slot → acquire → active `Record(frame)`, or the engine's clear → composite and ImGui → submit → present → `recreateSwapchain` if needed |
| `recreateSwapchain` | `VulkanSwapchain::recreate` (`requireSafeDeviceIdle`) → engine rebuilds its targets → composite set rewritten → active `Resize(targets)` (a failure detaches the demo, section 5) |
| Shutdown | `requireSafeDeviceIdle` → active `Deactivate` and `Teardown` → ImGui shutdown → engine objects → `vmaDestroyAllocator` (asserts on a demo's leak) |

One rule does not show in the table. **Destroying something in the middle of a
run that a frame in flight may still use**, for example when a panel button
replaces a mesh, needs a checked `requireSafeDeviceIdle` first. `switchDemo` has
one, and so does the swapchain recreation before every later `Resize`. Anywhere
else the demo calls it itself.

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| `ShaderParameters`: undeclared identifier, in `VulkanRenderer.cpp` | A line of the triangle's left behind in `initialize`, `recordFrame`, or `shutdown` (section 5) |
| `VUID-vkCmdDraw-imageLayout-00344` at the composite's draw: the scene image is `COLOR_ATTACHMENT_OPTIMAL`, the descriptor says `SHADER_READ_ONLY_OPTIMAL` | The demo's `Record` skipped `handBackSceneTarget` |
| A layout error or `SYNC-HAZARD-WRITE-AFTER-WRITE` at the hand-back barrier | Its source half does not describe what the demo did last — a compute demo passing the defaults, which say `COLOR_ATTACHMENT_OPTIMAL` |
| Validation: depth attachment format mismatch, after Chapter 10 | A demo's pipeline does not pass `context.formats.depth` |
| Validation about destroyed pipelines or buffers in use, when switching | Something destroyed outside `Teardown`, or a switch path that skipped `requireSafeDeviceIdle` |
| Validation reports an invalid `VkPipeline` in `vkDestroyPipeline` when a demo you visited before fails its next `Setup` | `Teardown` destroyed a handle without resetting it to `VK_NULL_HANDLE`; when the next `Setup` failed before replacing it, `Teardown` destroyed it again |

---

## Exit check

- [ ] `SandboxGame --demo Grad` starts on the gradient, and resizing the window
      raises its panel's count and shows the new extent.
- [ ] A color takes no `nan` either: in the Gradient panel, right-click a color,
      choose `0.00..1.00`, and type it into a channel.
- [ ] All failures of the transfer in section 8 leave validation clean, and
      closing the program right after one does too.
- [ ] Closing with either demo active is validation-clean, and
      `vmaDestroyAllocator` does not assert.

---

<a id="control-workspace-transfer"></a>

## Optional transfer: grow the tools, not the tab bar

**Return here after several more demos.** This chapter's panels are
intentionally small: Frame, the Demos picker and one floating panel per demo.
By Horizon, frame timing, rendering options, scene settings and
camera controls all need a home. Before reading the reference implementation,
sketch how you would find those controls at 4K with Chapter 7's UI scale at
300%, and after shrinking the window to 1100 x 650 at 200%. Then cycle
through thirteen demos. Should that action leave thirteen more tabs behind?

**Problem:** Keep demo selection and global scale reachable while a long scene
panel scrolls. Give rendering settings and measurements predictable locations.
Keep a useful scene viewport; do not solve crowding by silently reducing the
user's chosen scale or hiding controls behind an ever-growing overflow strip.

**Acceptance:** The same three navigation choices remain after every demo
switch. Each category keeps its own vertical scroll position. The final scene
control is reachable, and scrolling it does not move the demo selector. At a
very small viewport and 300%, the controls may be a drawer rather than a
simultaneous view of everything, but its close action and the scale popup must
remain reachable. A user who explicitly chooses floating windows may still
move and dock them; resizing must not create automatic dock tabs.

<details>
<summary>Hint 1: separate navigation from panel count</summary>

The number of rendering modules is not a useful number of top-level navigation
choices. Classify controls by the task: change the scene, change rendering,
inspect measurements. Registering a new module need not add a navigation item.

</details>

<details>
<summary>Hint 2: own the scroll boundary centrally</summary>

One fixed header and one scrolling child per category are enough. A scene
module should submit a section to that child, not choose another screen-space
window position. Decide what to do with old `SetNextWindowPos` metadata when
the next `Begin` is now a shared sidebar rather than that module's window.

</details>

<details>
<summary>Complete solution: the reference control workspace</summary>

The grown reference uses a top toolbar containing the demo combo, the 75-300%
scale control and the controls toggle. Below it, one bounded sidebar has fixed
**Scene / Render / Stats** navigation. Scene contains only the current demo's
sections; Render contains presentation, antialiasing, tone mapping and shadows;
Stats contains timings, resource counters and debug previews. Sections are
collapsible headings inside the selected category, not individual dock tabs.

The reference's `Source/PillowFort/DebugPanels/DemoPanel.h` declares the
shared boundary. A module submits a section and always balances it, including
when its category is inactive:

```cpp
if (pf::debug_panels::beginPanel("Simulation", 0,
    pf::debug_panels::PanelGroup::Scene))
{
    pf::debug_panels::sliderFloat("Speed", &speed, 0.0f, 4.0f);
}
pf::debug_panels::endPanel();
```

In this assembled-reference API, `beginPanel`, `beginDemoPanel` and
`appendPanel` are paired with `endPanel`, not `ImGui::End`. The wrapper may
have begun a scrolling child or no native window at all. Section 6's
`beginDemoPanel` is the original native-window helper, and every listing that
calls it, in this chapter and the later ones, closes it with `ImGui::End`; do
not combine one version's beginning with the other's ending.

The workspace's `sliderFloat`, float drags and colour editors take the same
arguments as the guarded functions (section 6, section 8's `colorEdit3`, and the
chapters that add each drag). When you take its layout, keep each of those
functions' guard as you typed it, and one definition of each name, not two.

The complete
reference `Source/PillowFort/DebugPanels/DemoPanel.cpp` implements
the fixed sidebar, independent scrolling children, wrapped labels and
deliberate floating mode. It clears stale next-window metadata before beginning
the shared sidebar. The toolbar is submitted before sections; its demo and
scale popups remain above it. The sidebar is at most 360 logical pixels wide
and, where there is enough room, at most 45% of the physical viewport. At tiny
sizes the header condenses to two rows and offers a scale popup; chosen scale
is never silently changed.

**Layout > Floating windows** is an explicit customization choice, not a
resize fallback. **Sidebar** returns to fixed navigation; returning to floating
mode restores the saved native layout. **Reset layout** restores the visible
Scene sidebar and clears that saved arrangement. This keeps user docking
available without making automatic docking the default experience.
The tiny header uses shorter **Floating** and **Reset** menu labels. Recompute
its current height before clamping floating windows: a one-row header becoming
two rows must not cover an existing title bar. A failed demo is also a toolbar
state, not merely text inside Scene: **Failed: demo name**, or the tiny
**Error** button, exposes the full error even while Stats is selected or tools
are hidden. Reporting a persistent error must not repeatedly change the user's
selected category.

`Tests/TutorialHarness/UiScaleTests.cpp` exercises the
production ImGui core with mocked platform/GPU backends. Its queued mouse and
keyboard events test category selection, demo selection, drawer access, precise
scale changes, tiny popup access, wrapped checkbox labels and disabled controls,
each category's retained scroll, floating-layout roundtrips and pinned error
details. Its layout oracle rejects an
injected automatic dock node, so "everything is contained in one tab strip"
cannot accidentally count as success. Native screenshots remain necessary for
font readability, backend behavior and scene/UI balance.

</details>

---

Next: [10 — Cameras and Depth](10-Cameras-And-Depth.md)
