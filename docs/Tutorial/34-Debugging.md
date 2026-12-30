# 34 — Debugging and Profiling

**Goal:** when something is wrong, ask the tools. Do not guess in front of a black screen.

**ROADMAP:** for every step.

**When to read it:** this is a toolbox and not a step. Nothing here adds code to the engine.

| When | Read |
| --- | --- |
| At Chapter 6's exit check | Sections 1 and 2, and the table below |
| After Chapter 24, with the USD viewer | Section 3 and its attempt |
| When you want to know what a pass costs | Section 4 |
| When a message of the validation layer makes no sense to you | Section 5 |
| When the graphics card has given up | Section 6 |
| When you are tired of looking for `Buffer 143` | Section 7 |
| Before you call a demo done | Section 8 |

Try the tools once before you need them. When something is broken, you do not want to learn
a new program as well.

---

<a id="early-capture-route"></a>

**What you should find in a capture** depends on how far you are:

| You are at | Look at | It is right if |
| --- | --- | --- |
| Chapter 6 | The triangle's `vkCmdDraw`: its pages VS and FS, and the image that it writes | It has your two shaders and three vertices, and it writes an image of the swapchain. There is no camera, no scene image and no composite yet |
| Chapter 8 | The triangle's draw, then the composite's | The image that the composite reads is the one that the triangle wrote |
| Chapter 10 | A cube's draw, page VS, set 0, binding 0 | `FrameData` has 224 bytes, and `cameraPosition` stands at byte 192. Move the camera and capture again: it is another one |
| Chapters 19 to 24 | A mesh in the USD viewer, then the composite | Section 3 goes through it |

(At Chapter 6 your `main` does not know `--demo` and `--scene` yet. Leave them out.)

## 1. RenderDoc: getting a capture

RenderDoc records one frame: every command, and every buffer and image as it was at that
moment. Afterwards you go through it and look what each draw has read and written. (All this
is about RenderDoc 1.46. The words on its buttons are in bold.)

**Install it** with the Windows installer (`.msi`) from renderdoc.org. It adds a Vulkan
layer to your computer, which only wakes up in programs that RenderDoc has started.

**Your first capture:**

1. Build Debug. Its shaders carry their GLSL with them (Chapter 6, section 1), so RenderDoc
   can show it to you.
2. Choose **File → Launch Application**.
3. **Executable Path** is `Build\Artifacts\Debug\SandboxGame\SandboxGame.exe` in your
   repository. Leave **Working Directory** empty: the program finds its files beside itself.
4. **Command-line Arguments** is what you would type after `SandboxGame.exe`, for example
   `--demo USD --scene MaterialTest.usda --gpu RTX`. (`debugargs` in `premake5.lua` only
   reaches the debugger. And if the name of a scene has a folder in it, give its whole path
   here.)
5. Press **Launch**. Your program starts, with a line of RenderDoc's at the top left.
6. Press **F12** in its window. That captures the next frame.
7. The capture appears under **Captures collected**. Double-click it. It is only there for
   the moment. **File → Save Capture** keeps it.

**A capture is not a test run.** While RenderDoc is at work, the validation layer is silent,
whatever is wrong. (Tick **Enable API Validation** among the options, and its messages go
into the capture. You find them under **Window → Errors and Warnings**.) And everything is
slower, so a mistake that depends on time may be gone. So look for *messages* in an ordinary
run, and in a capture for the reason why a *picture* is wrong.

<details>
<summary>When it does not work, and when you want something special</summary>

- **It warns that Vulkan capture is not configured.** Click the warning, and RenderDoc repairs it.
- **It warns about `vkconfig`.** You have a configuration from Chapter 1, section 5, which
  overrides the layers. While you capture, choose none there.
- **You want one certain frame.** Before you launch, tick **Queue Capture** under
  **Actions** and write its number. Frame 0 begins when the device is made and ends with the
  first picture. So it has everything in it that a demo does only once, in its `Setup`: with
  a sky, for example, the table of Chapter 24, section 7, and the noise of the clouds
  (Chapter 28, section 7). Start with `--demo` for that.
- **You have two graphics cards.** `--gpu` says which one draws. Look at the capture on the
  same one. Another one may refuse it. ([RenderDoc's notes on that](https://github.com/baldurk/renderdoc/blob/v1.46/docs/getting_started/features.rst#vulkan))
- **You want to see rays.** In Chapter 33's route B the graphics card follows them by
  itself. You see what comes out, but neither the rays nor what is in the acceleration
  structure. Nsight Graphics shows those on a card from NVIDIA. (If your card has no
  `accelerationStructureCaptureReplay`, RenderDoc hides ray tracing from the program. The
  log then says `Ray queries: not on this GPU.`)

</details>

---

## 2. RenderDoc: reading the frame

Four windows do most of the work, all under **Window**. They show the frame as it is *after*
the event that you have selected.

**The Event Browser** is the frame as a list. At first it only has what does work: draws,
dispatches, copies and clears. **Ctrl+Right** and **Ctrl+Left** go from one to the next, and
**Ctrl+F** looks for one.

The passes have no names. You recognize them by their pairs of `vkCmdBeginRendering` and
`vkCmdEndRendering`, and by the dispatches between those. From Chapter 9 on, a frame has two
parts:

1. **The demo's part** is what its `Record` does. For the triangle that is one pair with one
   draw in it. A 3D demo has more: first compute, as the grass does, then a pair for each
   shadow map, then the scene, and then what comes on top of it, such as the glows of the
   lamps.
2. **The engine's part** is one pair that writes the window's image. In it are the
   composite, a `vkCmdDraw` with three vertices, and then the panels.

([One 3D frame, in order](../VulkanTutorial.md#one-3d-frame-in-order) lists every pass of the later chapters. The sky, and all that
depends on it, only appears when **Sky** is not Off. It is filled only when it has changed.)

**The API Inspector** shows what was called *before* the selected draw: what was bound, what
was pushed, and which barriers there were. A barrier has no line of its own in the Event
Browser. Select the first thing after it that does work, and open its `VkDependencyInfo`
here. There are the answers to Chapter 4's three questions: stages, accesses and layouts.

**Try it:** select the `vkCmdBeginRendering` that writes the window's image. Two barriers
stand before it. What do they do? Think of Chapter 8 before you open them.

<details>
<summary>Check your answer</summary>

One takes the scene's image to `SHADER_READ_ONLY_OPTIMAL`, so that the composite can read
it. The other takes the window's image from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL`.

</details>

**The Timeline Bar** has all events from left to right. It is an order, not a time. If an
image is open in the Texture Viewer, the bar marks everybody who reads or writes it.

**Pipeline State** shows what the selected draw had, stage by stage: **VTX**, **VS**,
**FS**, **FB**, and **CS** for a dispatch. The page of a stage also opens its shader. (To
step through it line by line, RenderDoc wants more than `glslc -g` writes. Try whether it
works before you count on it.)

**How long did it take?** The button with the clock in the Event Browser measures every
draw, while RenderDoc plays the frame again. Compare those numbers only with each other.
What a pass costs in your own program, section 4 says.

---

## 3. RenderDoc: finding our buffers

Nothing in this engine has a name for RenderDoc. It says `Buffer 143`, and that is its own
number. Three things tell you which one it is:

- **its set and binding**, which stand in the shader: `layout(set = S, binding = B)`;
- **its size**, a `sizeof` times a number;
- **how it was made**: the **Resource Inspector** shows the call and its flags.

And the shaders do have names. A binding is called like its block there, for example `FrameBlock`.

(The sizes on this page are those after Chapter 24, unless a table says something else. Later
chapters make some of the structs longer. So look into the headers of the program that you have
captured.)

<a id="ch34-capture"></a>

### Attempt CH34-capture: from a mesh to the screen

Capture the USD viewer with `MaterialTest.usda`. Then find, without reading on:

- a draw of a mesh,
- the constants of the frame that it reads (the camera),
- the buffer with the instances,
- the picture that gives it its color,
- the composite's draw, and the image that goes from the mesh's draw to it.

Write down for each: the event, the stage of the shader, set and binding, and the size or
the format.

**Acceptance:** you can point at every step of the way from the mesh to the window. A name
that sounds right is not enough: say which draw writes the image, and which one reads it.

**Transfer:** switch the viewer to **Deferred** (at 1x) and capture again. Before you look:
which images and which dispatch are new, and what does the composite read now?

<details>
<summary>Hint 1: start at the end</summary>

Select a draw and look at what its shaders really read. Go backward from there: which size
does it have, and how was it made? Names help, but what is bound there counts.

</details>

<details>
<summary>Hint 2: follow the scene's image</summary>

It is as large as the window, and its format has 16 bits for a color. Find who writes it,
and then the draw of three vertices that reads it and writes the window's image.

</details>

<details>
<summary>Hint 3: two windows together</summary>

Pipeline State shows what the VS and the FS of a `vkCmdDrawIndexedIndirect` have bound. The
Resource Inspector shows how a buffer was made and who uses it. The sizes tell you which is
which: compare them with the structs in the code.

</details>

<details>
<summary>Worked solution: what a mesh reads</summary>

Start with `--demo USD --scene MaterialTest.usda`. The scene pass is the pair whose color
image is as large as the window and has the format `R16G16B16A16_SFLOAT`, with `D32_SFLOAT`
for its depth. It comes after the shadow maps. Select one of its
`vkCmdDrawIndexedIndirect`s, and open **Pipeline State**, first **VS** and then **FS**.
Uniform buffers stand under **Uniform Buffers**, all others under **Resources**:

| Binding | What | Size | Stage | From |
| --- | --- | --- | --- | --- |
| set 0, 0 | `FrameData`, a uniform buffer | 368 bytes | VS, FS | Chapter 10, section 7 |
| set 0, 1 | the lights: a 32-byte header and 256 × 80-byte `LightData` | 20,512 bytes | FS | Chapter 16, section 4 |
| set 0, 2 | the instances, 112 bytes each | 114,688 bytes, until it first doubles | VS | Chapter 19, section 3 |
| set 0, 3 | `ShadowData`, a uniform buffer | 336 bytes | FS | Chapter 17, section 4 |
| set 0, 4 | the shadow maps: 2048 × 2048 `D16_UNORM`, 4 layers | | FS | Chapter 17, section 6 |
| set 0, 10-12 | the sky's light: a 32² cube, a 128² cube with 5 mips, a 64² table | | FS | Chapter 24, sections 4, 6 and 7 |
| set 1, 0 | `MaterialParameters`, a uniform buffer | 400 bytes | FS | Chapter 15, section 6 |
| set 1, 1-7 | the material's textures, or the 1 × 1 white one in each slot it leaves empty | | FS | Chapter 15, section 7 |

- The picture for the color is set 1, binding 1, `baseColorTexture`.
- 5 to 9 are missing on purpose. Chapter 22's light pass uses these numbers for its own images.
- Later chapters add more: 13 to 15 for the air (Chapter 51), 16 and 17 for the fog (60), and 21
  for the clouds' shade (62).
- There are two of each buffer that changes with the frame, one for each frame in flight
  (Chapter 4, section 2). A capture has one of them.
- RenderDoc also compares how many bytes the shader wants with how many are there, and marks
  a binding that is too short. So it checks Chapter 8, section 8 for you.

**The way to the screen.** The mesh writes the scene's image. The barrier after the pass
makes it readable. The composite's draw reads it and writes the window's image.

**The transfer.** The same meshes now write *four* images: the scene's, and three more,
`R8G8B8A8_SRGB` for the base color, `R16G16_SFLOAT` for the normal and `R8G8B8A8_UNORM` for
the surface (Chapter 22, section 2). After them comes one new dispatch, the light pass, with
a layout of its own: it reads those three and the depth at 5 to 8, and reads and writes the
scene's image at 9. The composite reads the scene's image as before.

</details>

<details>
<summary>How large is <code>FrameData</code> at which chapter?</summary>

224 bytes at Chapter 10. It grows in 11, 15 and 22, and has 368 from Chapter 24 on.
[Renderer convergence](RendererConvergence.md#shared-distance-haze) makes it 400, Chapter 51 416, Chapter 42 448, and Chapter 56 544.
The finished program has 608, because one more block stands behind these, for the air near the
eye. (While it has 400, `MaterialParameters` is just as long. The set
and the name tell them apart.)

In the grass, later chapters have changed more: `GrassParameters` has 720 bytes in the end,
`GrassBlade` 80 and `GrassCounters` 32, and there are three draw commands in place of two.

The headers: `Shaders/Include/SharedShaderTypes.h` and `Shaders/Grass/GrassTypes.h`.

</details>

### What each window is good for

You do not need all of this now. Open what you are looking for.

<details>
<summary>Numbers in a buffer</summary>

Click the arrow in the row of a binding. A uniform buffer opens with the names from the
shader. For any other view of the same bytes write the struct yourself in the **Buffer
Viewer**, and press **Apply**. `FrameData`'s first fields, by the rule `std140` that its
block has:

```text
#pack(std140)
struct FrameData
{
    mat4  view;
    mat4  projection;
    mat4  viewProjection;
    vec4  cameraPosition;
    float time;
    float deltaTime;
};
FrameData frame;
```

Two things tell you that you read it right: the last number of `cameraPosition` is 1, and
`time` is larger in the next capture.

</details>

<details>
<summary>A dispatch: how the grass is made</summary>

Start with `--demo Grass`, and select the second of the three dispatches at the beginning of
the frame, Generate (Chapter 26, section 3). Its page **CS** has no set 0. These shaders
only use set 1, and they share it with the draws of the grass. (A set's number is a place in
the layout, not a count.) The sizes in this table are those after Chapter 27. After Chapter 26
a blade has 32 bytes, and `GrassParameters` has 352.

| Binding | What | Size |
| --- | --- | --- |
| set 1, 0 | the blades: 48-byte `GrassBlade` × (200,000 + 600,000) | 38,400,000 bytes |
| set 1, 1 | `GrassParameters`, a uniform buffer | 496 bytes |
| set 1, 2 | the tiles: 16 bytes × 4096 | 65,536 bytes |
| set 1, 3 | the counters | 16 bytes |
| set 1, 4 | the two draw commands | 32 bytes |
| set 1, 5 | the depth pyramid: `R32_SFLOAT`, half the window, with mips (Chapter 26, section 9) | |

Open the blades: one row for each. Then select the third dispatch, End, and open binding 4.
There are the two commands that it has written for the draws: 15 and 7 vertices, the number
of blades that are left, and 200,000 as the first instance of the second one, where its part
of the buffer begins.

</details>

<details>
<summary>Images, and a single pixel</summary>

The **Texture Viewer** has small pictures of what the draw writes (**Outputs**) and what it
reads (**Inputs**). Click one.

- **Too dark, too bright, all white?** **Range** sets what is black and what is white, and
  **Autofit** does it for you. The scene's image goes beyond 1. Depth is close to 1 nearly
  everywhere, so at first it looks white. (In Horizon depth is turned round, so there it
  looks black.)
- **One pixel:** right-click it. Its value stands below the image. For a format with bytes
  that is a fraction of 1 and not a byte. **History**, beside it, lists everybody who has
  written this pixel, and **Debug** opens the shader for it.
- **NaN:** choose the overlay **NaN/INF/-ve Display**. A NaN is red, infinity green, and
  what is below 0 is blue. That is the fastest way to find one.
- **Before and after the encoding:** look at the same pixel in the image that the composite
  reads and in the one that it writes.
- **A chain of dispatches:** go from one to the next, and look at the image that each has
  written. That works for Chapter 20's generations and for the steps of Chapter 29's Fourier
  transform.
- **Two captures:** save the last image of each with **Save selected Texture**, and compare
  the files. Chapter 26 does that with and without occlusion culling.

</details>

<details>
<summary>Vertices</summary>

The **Mesh Viewer** has what goes into the vertex shader and what comes out, as tables, and
a picture of both. A mesh has 48 bytes for each vertex: position, normal, uv and tangent
(Chapter 11, section 2). The triangle, the composite and the grass make their vertices out
of `gl_VertexIndex`. For them look at what comes *out*. **Debug this Vertex** is behind a
right click.

</details>

<details>
<summary>Everything else: the Resource Inspector</summary>

It lists all objects. For each it shows the call that made it, and who uses it in this frame
(**Usage in Frame**). With **Rename Resource** you give one a name, which is saved with the
capture. That is section 7 without a line of code.

</details>

---

## 4. GPU timing with timestamp queries

The time of a frame on the CPU does not say what the graphics card did. It can write its own
clock into a list, wherever you ask for it, and you read that later. That is a
**timestamp**. **Chapter 21, section 8** teaches it: from ticks to milliseconds, one block
for each frame in flight, and reading without waiting. **Chapter 24, section 9** makes a
class of it, `GpuTimestamps`. If you want to time something new, use that.

Three warnings:

- Look which commands really stand between two timestamps. Often a copy or a barrier is in
  there as well.
- Two passes can overlap. So the difference between two timestamps is not always the cost of
  one pass (Chapter 21 shows an example).
- Compare only runs with the same scene, the same window and the same graphics card, several times.

---

## 5. Reading validation messages

They look frightening, and they are all built in the same way. Here is one. (It is from a
program that gives names to its objects, section 7. Yours says only the handle.)

```text
Validation Error: [ VUID-vkCmdDraw-None-08114 ]
Object 0: handle = 0x1f2a3b4c, type = VK_OBJECT_TYPE_DESCRIPTOR_SET, name = "Scene.FrameSet"
vkCmdDraw(): the descriptor (VkDescriptorSet 0x1f2a3b4c, set 0, binding 1, index 0)
is being used in draw but has never been updated via vkUpdateDescriptorSets().
```

<a id="ch34-validation"></a>

### Attempt CH34-validation: what does it want?

Before you read on, answer from this message alone:

- Which call was wrong, and which set and which binding does it mean?
- What should have happened to that binding, and has not?
- Name two different mistakes in a program that both give this message. How would you find
  out which of them it is?
- You have found it. When is it safe to write into that set?

**Acceptance:** you name the call that is missing or wrong, and the moment at which it has
to happen.

**Transfer:** somebody has written the right buffer, but into another set than the one that
is bound. What do you see in the log, and what in the code?

<details>
<summary>Hint 1: who has only noticed it?</summary>

The draw only *noticed* it. The mistake is older: ask what has happened to this set since it
was made.

</details>

<details>
<summary>Hint 2: two sets</summary>

Nobody has written this set, or somebody has written another one. Compare three things: the
set that was made, the `dstSet` and `dstBinding` of the write, and the set that was bound.

</details>

<details>
<summary>Hint 3: not while somebody reads it</summary>

A frame in flight may be using the set. And if you change a set that a command buffer has
bound already, that whole command buffer becomes invalid (Chapter 8, section 6).

</details>

<details>
<summary>Worked solution: a message in three parts</summary>

1. **The number**, `VUID-vkCmdDraw-None-08114`. It stands for one sentence of the
   specification. Search for it, and you read the rule that you have broken. (Now and then
   such a number changes; this one was `02699` before. If you do not find it, search for the
   words.) Its middle part is the command.
2. **The objects**, with their names if they have any.
3. **The words.** They mostly say what to do.

So: a `vkCmdDraw` reads set 0, binding 1, and nobody has ever written it. In this engine
that is Chapter 16's buffer with the lights, and the `vkCmdDraw` that reads it draws the
glows of the lamps in the USD viewer. (The meshes read it as well. For them the message
would say `vkCmdDrawIndexedIndirect`.)

**Two mistakes** give it: the write for binding 1 is missing in the setup. Or it is there,
but its `dstSet` is another set than the one that is bound. Compare the handles in the two
places.

**When to write it:** before the first draw that uses it. In a program that runs already,
wait until no frame in flight uses the set, and do it before this frame binds it. To make a
new set does not help by itself: that one is empty, too.

**The transfer.** The same message: the set that is bound is as empty as before. In the code
the write looks right, and only its `dstSet` is wrong.

</details>

### Common messages, and mistakes with none

| The message says | What it is |
| --- | --- |
| "has never been updated via vkUpdateDescriptorSets" | You have bound a set that nobody has written |
| "is being used ... but has not been ... transitioned" | The image is in the wrong layout for this |
| "SYNC-HAZARD-WRITE-AFTER-READ" | A write does not wait for an earlier read. The barrier is missing, or its first half does not name the reader's stage |
| "SYNC-HAZARD-READ-AFTER-WRITE" | A read does not wait for an earlier write, or does not get to see it. The barrier is missing, or its first half does not name the writer's stage or access |
| "SYNC-HAZARD-WRITE-AFTER-WRITE" | Two writes without an order. A change of layout is a write, too: that was Chapter 5's deliberate mistake |
| "cannot be destroyed ... still in use" | You destroy it while a frame may still use it. Wait for that frame's fence, or keep the thing a little longer (Chapter 6, section 8; Chapter 63, section 6 builds the queue for it). At the end of the program use `vkDeviceWaitIdle` |
| "attachment format ... does not match" | The pipeline was made for another format than the one that you draw into |
| "must be a multiple of ... alignment" | A place in a buffer that is not allowed for this use |
| "Number of currently valid ... objects is not smaller than the maximum" | You make something in every frame and never give it back |

**Warnings are worth reading, too.** The layer can also tell you what is allowed but slow.
The engine does not ask for that. Once in a while switch on **Best Practices** in vkconfig
(Chapter 1, section 5), or add
`VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT` to Chapter 2's `enables`, and read what
comes. (One warning is not yours: the line with `VALIDATION-SETTINGS` at every start.
Chapter 2, section 2 says why it is there.)

**Some mistakes have no message at all.** The layer knows the rules of Vulkan. It does not
know what you wanted to compute. A pool of descriptors that is one too small ran on one
maker's cards and failed on another's (Chapter 24, section 3). `pow` and `sqrt` of a number
that should be 0 and is a tiny bit below it give something else on every card (Chapter 30,
section 6). That is why section 8 asks for more than one graphics card.

And about barriers the layer does not see everything. Chapter 20, section 5 has a
table of what it misses. The table is for layer 1.4.363; [its makers keep a list](https://github.com/KhronosGroup/Vulkan-ValidationLayers/blob/main/docs/syncval_usage.md) that
changes. So work a barrier out with Chapter 4's three questions, and take a silent log only
as a hint that you may be right.

---

## 6. When the device is lost

`VK_ERROR_DEVICE_LOST` says that the graphics card has stopped working for you. It does not
say why. Often one piece of work took too long, and Windows ended it: that is called
[TDR](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/timeout-detection-and-recovery), and it begins to worry after two seconds. But it can also be a write into the
wrong place, a driver's mistake, or broken hardware. ([What Vulkan says about it](https://docs.vulkan.org/spec/latest/chapters/devsandqueues.html#devsandqueues-lost-device))

**Look at these first:**

1. **A loop in a shader that never ends,** or takes very long: too many bounces in the path
   tracer, or a `while (rayQueryProceedEXT(...))` without an end. Try it with a tiny window
   and one bounce.
2. **A write outside of a buffer.** Turn on GPU-assisted validation
   (`VK_LAYER_GPUAV_ENABLE=1` for one run, as Chapter 19's exit check does). If it reports
   something, you have it. If not, that proves little.
3. **An acceleration structure that was built wrongly.** Often its scratch buffer begins at
   a place that is not allowed (Chapter 33, section 6).
4. **Simply too much work.** A path tracer in 4K with many samples in one frame. That is why
   Chapter 33's **Samples per frame** ends at 16. Take fewer, and add up more frames.

**Then make it smaller:**

- Switch passes off, one after the other, until it works. That is crude, and it finds most things.
- Take fewer pixels, samples and bounces, as long as it still fails.
- **How far did it get?** A line in the log before each pass does not help: that is when the
  CPU *records* it. And what the graphics card wrote into memory before it died need not be
  there any more.

<details>
<summary>Tools that this engine does not use</summary>

- `VK_EXT_device_fault` can tell you an address and more, after the loss. The driver must
  have it, and the device must have been made with it.
- [`VK_NV_device_diagnostic_checkpoints`](https://docs.vulkan.org/spec/latest/chapters/debugging.html#debugging-device-loss) says how far a card from NVIDIA got.
- Microsoft's [switches for TDR](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/tdr-registry-keys) are for people who write drivers. They do
  not repair a program.

</details>

After that nothing works any more with this `VkDevice`. A program that wants to go on has to
destroy everything and make a new one. This one says what happened and ends.

---

## 7. Names and labels, if you want them

Chapter 2 has switched on `VK_EXT_debug_utils`, for its messages. It can do two more things.
The guide leaves them out, so that its listings stay short.

- **A name for an object:** `vkSetDebugUtilsObjectNameEXT` gives a handle a text. Validation
  then says `name = "Scene.FrameSet"` beside the handle, and RenderDoc uses the name
  everywhere.
- **A label around a stretch of commands:** `vkCmdBeginDebugUtilsLabelEXT` and
  `vkCmdEndDebugUtilsLabelEXT`, with a name and a color. In the Event Browser it becomes a
  group that you can open and close. The 48 dispatches of the sea become a handful of names.

**If you want to add them:**

1. They belong to an extension, so `vulkan-1.dll` does not have them: a direct call ends
   with `LNK2019`. Get them with `vkGetInstanceProcAddr`, as Chapter 2, section 3 does for
   the messages.
2. The extension is only there when validation is. So do it under the same condition, and
   leave the pointers null otherwise. Every call asks first whether its pointer is null.
   Then a Release build has none of this, without an `#ifdef`.
3. Hand the pointers to whoever makes or records something, as `VulkanContext` hands out the device.
4. Name an object right after it was made, where you know what it is for: `"FrameData[0]"`,
   `"Grass.Blades"`, `"Scene.Color"`.
5. Put labels around each demo's `Record`, with its `Name()`, around the composite and
   around the panels. Later put some around the passes inside of the demos.
6. A label that has begun must end, also when a function returns early. A small class does
   that for you: it begins the label in its constructor and ends it in its destructor.

---

## 8. Checklist before calling a milestone done

- [ ] Do the chapter's exit check in Debug, with validation and synchronization validation
      on. Make it complain once on purpose, as in Chapter 5: a silent layer says something
      only if you know that it can speak.
- [ ] Do it on every graphics card that you have (`--gpu`, Chapter 5), best on cards of two makers.
- [ ] Make the window larger and smaller, minimize it, bring it back, move it to another
      monitor, close it.
- [ ] Let it fail: take a `.spv` file away, or ask for a feature that your card does not
      have. Both must end with a message, not with a crash. If `glslc` is missing, the
      *build* must fail, and say so.
- [ ] Clone the repository into a new folder, generate the projects there, and build Debug
      and Release. It is easy to forget to commit a file.
- [ ] Build Release from the command line. There must be no warning:

```powershell
& "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Release /p:Platform=x64
```

---

## Where to go next

[The engine you built](../VulkanTutorial.md#appendix-the-engine-you-built), at the end of the index, draws the whole engine and lists what
the chapters name and do not build. Two things from that list are worth doing first: shaders
that are loaded again while the program runs, and temporal anti-aliasing (Chapter 18,
section 9).

Next: [35 — Seeing Far](35-Seeing-Far.md), the first of the chapters on wide landscapes. Or go back to the [routes](../VulkanTutorial.md#routes).
