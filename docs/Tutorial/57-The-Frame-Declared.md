# 57 — The Frame, Declared

> **The finished program.** You type this chapter into it, as it was on the day before. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Chapter 57's pages:** **1. Part 1 — A barrier from two uses** · [2. Parts 2 to 4 — Life
and Particles, declared, and the whole frame](FrameDeclaredLifeAndParticles.md).

**Goal:** you stop writing barriers. Each pass says what it reads and what it writes, and a small
layer works out the barrier that has to stand between two of them. Your own barriers stay where
they are, one click away, so that you can compare. **Part 1** (this page) builds the layer. On
the next page Life uses it (**Part 2**), then the particles (**Part 3**), until no barrier of
yours records in either of them (**Part 4**).

### Checkpoint route

| Checkpoint | What you do | What you find out |
| --- | --- | --- |
| 1, start of section 1 | Take a barrier out of Life | Who notices |
| 2, end of section 2 | Put a use and a rule into code | What the compiler says to one wrong word |
| 3, end of section 3 | Build a memory for every buffer and image, and add a supplied test | Nine barriers that nobody has typed |

Checkpoints 4 to 10 are on the next page.

**Form:** typed into your tree from its own text, over the assembled reference; one supplied CPU
test. Your tree holds Chapter 55 complete, and every line that changes is printed here.

**Before you start.** The finished program has this chapter in it already. Go back to the
day before it. In your `reference-main` folder: `git switch -c my-57 d4412a7`, then
`.\GenerateProjects.bat --tutorial-tests`. When you are done, commit your work, and
`git switch reference-main` brings you back. Read on here and not in that folder: the guide
in it is of that day, too.

**GPU idea:** a barrier stands between two uses of the same buffer or image, and it follows from
them. So if a program remembers what was done last to each of them, in the frame before as well,
it can work out the barrier that the next use needs.

**Read after:** [Chapter 55](55-Sorted-Smoke.md). This is a side branch, too: when you are done,
go back to [Chapter 22](22-Deferred-Shading.md). [The settings lesson](SettingsAsRows.md) comes
after this chapter and [Chapter 53](53-Rolling-Wind.md).

**ROADMAP:** step 21+ — the `Life` and `Particles` demos record their barriers a second way.

**Module:** `DeclaredFrame` in `Source/PillowFort/VulkanGraphics/` (`pf::vulkan_graphics`), beside
`VulkanBarriers`. It records barriers at the place where you stand, and nothing else. It does not
sort your passes or move them, as a *render graph* would.

**Math:** none. A stage mask and an access mask are sets of bits, and `|` joins two sets.

**Prerequisites:** Chapters 20, 21, 54 and 55, typed and running. These sections matter most:

- Chapter 4: frames in flight ([section 2](04-Commands-And-Synchronization.md#2-frames-in-flight)),
  the three questions behind a barrier
  ([section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer)), and
  its [tables of barriers](04-Commands-And-Synchronization.md#appendix-barriers-the-later-chapters-add).
- [Chapter 8, section 4](08-Resources-And-Descriptors.md#4-getting-the-offscreen-image-to-the-screen):
  who uses the scene's image after you.
- [Chapter 10, section 9](10-Cameras-And-Depth.md#9-the-depth-buffer) and
  [Chapter 18, section 5](18-Anti-Aliasing.md#5-resolving-under-dynamic-rendering): who writes the
  scene's depth, without MSAA and with it.
- [Chapter 19, section 4](19-Instancing-And-Indirect.md#4-one-vertex-buffer-for-every-mesh):
  `memoryBarrier`, one call for every buffer.
- Chapter 20: storage images and `GENERAL` ([section 4](20-Compute-Fundamentals.md#4-storage-images)),
  barriers between dispatches ([section 5](20-Compute-Fundamentals.md#5-barriers-between-dispatches)),
  atomics ([section 8](20-Compute-Fundamentals.md#8-counting-storage-buffers-atomics-and-subgroups)), and
  numbers for the CPU ([section 9](20-Compute-Fundamentals.md#9-reading-results-back-without-stalling)).
- Chapter 21: the passes ([section 3](21-GPU-Particles.md#3-the-passes)), their barriers
  ([section 4](21-GPU-Particles.md#4-recording-the-compute)), the draw in
  [a scope of its own](21-GPU-Particles.md#a-second-rendering-scope-after-the-scene-pass), and the soft
  particles ([section 9](21-GPU-Particles.md#9-exercise-soft-particles)).
- Chapter 54, [section 6](ShapingAParticleEffectLook.md#6-one-image-rewritten-inside-the-frame): the
  ramp, and its copy inside the frame.
- Chapter 55, sections [3](55-Sorted-Smoke.md#3-the-sort-on-the-gpu) and
  [4](55-Sorted-Smoke.md#4-checking-the-sort): the passes of the sort, and Check order.

<details>
<summary>Where the code goes: every file that this chapter changes</summary>

| File | What is done there |
| --- | --- |
| **New:** `Source/PillowFort/VulkanGraphics/DeclaredFrame.h`, `Source/PillowFort/VulkanGraphics/DeclaredFrame.cpp` | Section 2: a use, its names, the rule, and the rows that the compiler checks. Section 3: the layer. Section 8: a better rule for reads |
| `premake5.lua`, `Tests/TutorialHarness/UploadFailureTests.cpp`, `Tests/TutorialHarness/DeclaredFrameTests.cpp` | Section 3: the supplied test. Sections 4, 6, 9 and 10 raise its stage |
| `Source/PillowFort/Demos/Life/LifeDemo.h`, `Source/PillowFort/Demos/Life/LifeDemo.cpp` | Section 4: what Life tracks, and the switch between the two routes. Section 5: its passes, and its nine barriers step aside |
| `Source/SandboxGame/Main.cpp` | Sections 4 and 6: `--frame-route` and `--frame-explain` |
| `Source/PillowFort/Demos/Particles/ParticlesDemo.h`, `Source/PillowFort/Demos/Particles/ParticlesDemo.cpp` | Section 6: as section 4. Section 7: the compute passes. Section 9: Check order. Section 10: the draw and the engine's images |
| `Source/PillowFort/Demos/Particles/ParticleSort.h`, `Source/PillowFort/Demos/Particles/ParticleSort.cpp` | Section 9: every dispatch of the sort is a pass |
| `Source/PillowFort/Demos/Particles/ParticleRamp.h`, `Source/PillowFort/Demos/Particles/ParticleRamp.cpp` | Section 6: a name for its image. Section 10: the copy inside the frame is a pass |

</details>

**How an edit is printed.** The text names a line of your file. The listing goes directly *under*
it, directly *above* it, or *in its place*. An empty line around a new function or a new group of
members is up to you. Only sections 2 and 3 add files, and there `GenerateProjects.bat` has to run
again, with `--tutorial-tests`.

---

# Part 1 — A barrier from two uses (sections 1–3)

## 1. Your barriers, as pairs of uses

For twenty chapters every pass has brought its own barriers along. Each time you asked Chapter 4's
three questions, and typed four masks and often two layouts. What happens if one of these barriers
is missing?

### Checkpoint 1: one barrier less

In `LifeDemo.cpp`, `RecordReadback` copies the counted cells for the CPU. Behind the copy stands a
barrier with `HOST` in its second half. Put `//` in front of its three lines. **Predict:** what will
the panel say, and what will validation say? Then build in Debug, start with `--demo Life`, and
choose "Glider".

<details>
<summary>Check your answer</summary>

Nothing at all. The log is silent, and the population is most likely 5, as it has always been.

And yet the program is wrong. That barrier shows the copied numbers to the CPU, and the fence does
not do that. A fence only says that the copy is over (Chapter 20, section 9). On most machines the
right numbers arrive all the same, so nobody ever looks for the mistake. Validation cannot help. It
does not look across the wait for a fence.

</details>

Put the barrier back. Now take out the one at the end of `RecordStep`, behind the dispatch, and
run it again.

<details>
<summary>What it says</summary>

`SYNC-HAZARD-READ-AFTER-WRITE`, at a `vkCmdDispatch`: somebody reads the cells that this step has
written.

</details>

Put that one back as well.

So one missing barrier is reported, and the other one is not. With a single wrong word it is the
same. (Chapter 20, section 5 has a table of what validation does not see.) And by now there are many
of them: nine in Life, and sixteen in the particles.

They all have one thing in common. You write down **who waits for whom**. But that is
already a conclusion. What you know for certain about a pass is simpler: what it reads, and
what it writes. Life's copy would only say: "I read the counters, and I write this frame's
readback buffer." If every pass did that, a program could draw the conclusions.

### One barrier, two uses

A barrier stands between two **uses** of the same thing: what was done to it before, and what is
done to it next. Take the barrier *before* that copy. The last step has counted the cells with
atomics, and now the copy is about to read the counters.

**Work it out:** which stage and which access does each of these two uses have? And how do the four masks
of the barrier come out of them?

<details>
<summary>Check your answer</summary>

```text
resource      m_statistics
earlier use   the last step's atomics       COMPUTE_SHADER   SHADER_STORAGE_READ | SHADER_STORAGE_WRITE
later use     the copy reads the counters   COPY             TRANSFER_READ
barrier C     COMPUTE_SHADER / SHADER_STORAGE_WRITE  ->  COPY / TRANSFER_READ
```

An atomic reads and writes, so it has both accesses. But a read leaves nothing behind that anybody
would have to see. So only the write is in the barrier.

</details>

Chapter 4's three questions ask about nothing but these two uses:

| Question | From the earlier use | From the later use |
| --- | --- | --- |
| Who waits for whom? | its stages | its stages |
| What is made visible, and to whom? | what it *wrote*, and only that | all that it does. Its reads want to see what was written, and its writes must come after it |
| Which layout? (images only) | the one that it had | the one that it needs |

That is the whole idea of this chapter. And one call can do it for several pairs at once.
Then it has the masks of all of them, joined by `|`. One of Life's nine barriers is such a
call.

From here on Life's nine barriers have letters:

| Letter | Where it stands |
| --- | --- |
| **B0** | at the top of `Record`: Chapter 20's return trip |
| **A**, **B** | in `RecordClearStatistics`, before and after the fill |
| **S** | in `RecordSeed`, after the dispatch |
| **T** | in `RecordStep`, after the dispatch |
| **C**, **D** | in `RecordReadback`, before and after the copy. **D** is the one that nobody missed |
| **I**, **H** | in `RecordDisplay`, before and after the dispatch. **H** is `handBackSceneTarget` |

<a id="ch57-pairs"></a>

### Attempt CH57-pairs: nine barriers, and the uses around them

For each of the nine write down the buffer or image, the use before it and the use after it. A use
is a stage and an access, and for the scene's image a layout as well. Then go back: does the table
of the three questions make the masks that you once typed?

- Walk through two frames in a row. Some of the earlier uses are in the frame before.
- **B0** and **T** are the same call, `computeToComputeBarrier`. Do they stand between the
  same two uses?
- **A** names the stage `COPY`, and no access that belongs to a copy. Why?
- Two of the nine say something else than the table does. Which ones, and why are they right all the
  same?

**Acceptance:** nine rows, and seven of them give the masks and layouts in your code. If a
call serves two pairs, both are there. You can name the three barriers whose earlier use is
in the last frame, and the one whose later use is the CPU's.

**Transfer:** the particles have sixteen barriers, in `ParticlesDemo.cpp`, `ParticleSort.cpp` and
`ParticleRamp.cpp`. In which of them does one of the two uses belong to somebody else, to the scene
pass or the composite? And which ones reach back into the last frame?

<details>
<summary>Hint 1: the comments</summary>

The comment above a call names its uses: "The atomics' writes, before the copy reads the counters"
is **C**. If there are two readers or two writers in it, the call serves two pairs.

</details>

<details>
<summary>Hint 2: a read that comes first</summary>

If the first half has a stage and the access `NONE`, the earlier use has only read. Begin
with these: **I**, and the `COPY` in **A**. Then look at **B0**. Who reads a cell image last
in a frame, and who writes it first in the next one?

</details>

<details>
<summary>Hint 3: first and last</summary>

Go through the frame once for each buffer and image. What does a frame do to it first, and what
last? For the readback buffers ask also who looks into them two frames later.

</details>

<details>
<summary>Worked solution: Life's nine, then the particles' sixteen</summary>

A *compute read* is `COMPUTE_SHADER` / `SHADER_STORAGE_READ`, and a *compute write* is the same with
`SHADER_STORAGE_WRITE`. A *copy* reads or writes at `COPY`, with `TRANSFER_READ` or
`TRANSFER_WRITE`. To fill a buffer is a *clear*, `CLEAR` / `TRANSFER_WRITE`.

| | Of what | The use before | The use after |
| --- | --- | --- | --- |
| **B0** | the cells | the last frame's steps and display: compute read | this frame's seed or first step: compute write |
| **A** | `m_statistics` | the last frame's atomics: compute read and write; its copy: copy read | the fill: clear |
| **B** | `m_statistics` | the fill: clear | the atomics: compute read and write |
| **S** | the image that the seed wrote | the seed: compute write | the first step reads it, and the second one writes it: compute read and write. In a pause the display reads it |
| **T** | the image that a step wrote | the step: compute write | the next step reads it, and the one after that writes it: compute read and write. After the last step the display reads it |
| **C** | `m_statistics` | the last step's atomics: compute read and write | the copy: copy read |
| **D** | `m_readback[f]` | the copy: copy write | `ReadStatistics`, two frames later, after the fence: `HOST` / `HOST_READ` |
| **I** | the scene's image | the last frame's composite: `FRAGMENT_SHADER` / `SHADER_SAMPLED_READ`, in `SHADER_READ_ONLY_OPTIMAL` | the display, every pixel: compute write, in `GENERAL` |
| **H** | the scene's image | the display: compute write, in `GENERAL` | the composite, as in **I** |

**B0 and T are one call and two pairs.** The one stands behind reads, and the other behind a write.

**A serves two pairs.** The copy has only read. So it adds a stage, and no access.

**Two do not fit the table.** **B0** says more than it needs. After a read the order is
enough, and no access has to be named in the first half. The rest comes with the helper. And
the barrier **I** has another layout. The composite had the image in
`SHADER_READ_ONLY_OPTIMAL`, and the call says `UNDEFINED`. The display writes every pixel,
so the old picture can be thrown away (Chapter 20, section 7).

**Three reach into the last frame**: **A**, **B0** and **I**. They can, because a barrier
waits for everything that was put on the queue before it, also in other command buffers
(Chapter 4, section 5). **And one is there for the CPU**: **D**.

**The transfer.** *Indirect read* is `DRAW_INDIRECT` / `INDIRECT_COMMAND_READ`. List *c* is
the alive list that a step begins with, and list 1 − *c* the one that simulate fills.
Section 7 needs the letters, too. They are the particles' own: this **A** is not Life's.

| | Where | Of what | The use before | The use after |
| --- | --- | --- | --- | --- |
| **A** | top of `RecordStep` | `m_indirect`, `m_particles`, the lists, `m_counters` | the last frame's draw: indirect read, storage read at `VERTEX_SHADER`; its copy: copy read; its compute passes: compute write | this step's passes: compute read and write |
| **R** | after reset | `m_counters`, `m_deadList` | reset: compute write | begin and emit: compute read and write |
| **B** | after begin | `m_counters`, `m_indirect` | begin: compute write | emit's dispatch: indirect read; its shader: compute read and write |
| — | after emit | `m_particles`, list *c*, `m_counters`, `m_deadList` | emit: compute write; for the dead list: compute read | simulate: compute read and write |
| — | after simulate | `m_particles`, list 1 − *c*, `m_deadList`, `m_counters` | simulate: compute write | end, and the sort: compute read; for the dead list, the next step's emit: compute read |
| **K1** | before Check order's first copy | list 1 − *c* | simulate: compute write | the copy: copy read |
| **K2** | after it | list 1 − *c* | the copy: copy read | the sort's last pass: compute write |
| **S** | after each dispatch of the sort | its items, and the list | this pass: compute write | the next: compute read and write |
| **E** | end of `RecordStep` | `m_indirect`, `m_particles`, the list, `m_counters`, and with a check the sort's items | end, simulate and the sort: compute write | the draw: indirect read, storage read at `VERTEX_SHADER`; the copies: copy read |
| **H** | end of `RecordCompute` | `m_readback[slot]`, Check order's buffer | the copies: copy write | the CPU, two frames later: `HOST` / `HOST_READ` |
| **R1** | before the ramp's copy | the ramp | the last frame's vertex shader: sampled read, in `SHADER_READ_ONLY_OPTIMAL` | the copy, every texel: copy write, in `TRANSFER_DST_OPTIMAL` |
| **R2** | after it | the ramp | the copy | the vertex shader: sampled read |
| **P1** | before the particles' draw | the scene's color | the scene pass: color attachment write | the blending: color attachment read and write, same layout |
| **P2** | the same | the scene's depth | the scene pass: the depth tests' write, or with MSAA the resolve's | the depth test and the soft particles only read it: `DEPTH_READ_ONLY_OPTIMAL` |
| **P3** | after the draw | the scene's depth | these two reads | the next frame's scene pass: test and write, `DEPTH_ATTACHMENT_OPTIMAL` |
| hand-back | end of `Record` | the scene's color | the blending | the composite: sampled read at `FRAGMENT_SHADER` |

**P1**, **P2**, **P3** and the hand-back have a use that is somebody else's. Into the last
frame reach **A**, in the first step of a frame, and **R1**. **P3** looks ahead into the
next one.

</details>

---

## 2. A use, and the row two uses make

Now the same in code: a type for a use, names for the uses of your tables, and the rule as a
function. No frame calls it yet. But the compiler can, and it will check the rule against the
barriers that you have typed.

> **Jump:** until now you asked before each command what it has to wait for. From here on you say
> only what a pass *does*. When you catch yourself thinking about a barrier, ask instead: which two
> uses are these?

`DeclaredFrame.h` is a new file in `Source/PillowFort/VulkanGraphics/`. It has three parts, one
under the other.

**A use.** Stage, access and layout stand in your tables. A use must say one thing more:
whether it writes *every* texel. Then the old picture can go, and the old layout is
`UNDEFINED`, as before Life's display. In the struct this is `overwrite`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 57: passes declare what they read and write, and the barriers are derived from it
/// @copyright (C) Gary 2026
///========================================================
#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>

// Source/PillowFort/VulkanGraphics/DeclaredFrame.h, inside namespace pf::vulkan_graphics
namespace pf::vulkan_graphics {

// Chapter 57 section 2. One side of a Chapter 04 row: the stages a use runs in, what it does to memory
// there, and, for an image, the layout it needs. A use with a write bit in its access is a write.
struct ResourceUse
{
    VkPipelineStageFlags2 stage     = VK_PIPELINE_STAGE_2_NONE;
    VkAccessFlags2        access    = VK_ACCESS_2_NONE;
    VkImageLayout         layout    = VK_IMAGE_LAYOUT_UNDEFINED;   // images only
    bool                  overwrite = false;                       // every texel rewritten: the old contents can go
};

// The eight write bits a frame can name; every other access bit is a read.
inline constexpr VkAccessFlags2 WRITE_ACCESS =
    VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT
    | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_HOST_WRITE_BIT
    | VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;

constexpr VkAccessFlags2 writeAccess(VkAccessFlags2 access) { return access & WRITE_ACCESS; }
constexpr VkAccessFlags2 readAccess(VkAccessFlags2 access) { return access & ~WRITE_ACCESS; }
```

Vulkan has no mask for all of its write bits. So the file makes one, and every bit that is
not in it is a read.

**Names.** A pass will say `uses::CopyRead`, and stage, access and layout come with it.
These are the words of your tables:

```cpp
// The uses the two frames make, each named after the Chapter 04 row it is half of.
namespace uses {
inline constexpr ResourceUse ComputeRead{ VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
                                          VK_IMAGE_LAYOUT_GENERAL };
inline constexpr ResourceUse ComputeWrite{ VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                           VK_IMAGE_LAYOUT_GENERAL };
// A dispatch that reads and writes the same resource, atomics included: an atomic is a read and a write.
inline constexpr ResourceUse ComputeReadWrite{ VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                               VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                               VK_IMAGE_LAYOUT_GENERAL };
inline constexpr ResourceUse ComputeOverwrite{ VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                               VK_IMAGE_LAYOUT_GENERAL, true };
inline constexpr ResourceUse IndirectRead{ VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT, VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT };
inline constexpr ResourceUse VertexStorageRead{ VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT };
inline constexpr ResourceUse VertexSampled{ VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                                            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
inline constexpr ResourceUse CopyRead{ VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT };
inline constexpr ResourceUse CopyWrite{ VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT };
inline constexpr ResourceUse CopyOverwrite{ VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, true };
inline constexpr ResourceUse ClearWrite{ VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT };   // vkCmdFillBuffer
inline constexpr ResourceUse HostRead{ VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT };
inline constexpr ResourceUse SceneColorWrite{ VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                                              VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                                              VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
// Written by the depth tests at 1x, by the resolve at Nx (Chapter 18): both.
inline constexpr ResourceUse SceneDepthWrite{ VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT
                                                  | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                                              VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                                              VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL };
inline constexpr ResourceUse ColorBlend{ VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                                         VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                                         VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
inline constexpr ResourceUse DepthTestAndSample{ VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT
                                                     | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                                                 VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                                                 VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL };
inline constexpr ResourceUse DepthAttachment{ VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                                              VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                                              VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL };
inline constexpr ResourceUse SampledByComposite{ VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                                                 VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
// Chapter 04's "not sure" source: what a resource's first use waits for when its history is unknown.
inline constexpr ResourceUse Unknown{ VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT };
} // namespace uses
```

Look twice at three of them:

- The compute uses name the layout `GENERAL`. Life's cell images never leave it, and for a buffer
  nobody looks at the layout. So one name does for both.
- An atomic is a `ComputeReadWrite`. If you call it a read, the layer believes you, and then nobody
  waits for what it writes.
- `SceneDepthWrite` names everybody who may have written the scene's depth: the depth tests,
  and with MSAA the resolve.

**The rule.** `BarrierHalves` is a struct with the six answers of a barrier: `srcStage`,
`srcAccess`, `dstStage`, `dstAccess`, `oldLayout` and `newLayout`. At first they are all
`NONE` or `UNDEFINED`, and two such structs can be compared with `==`. **Write it**, and
below it two small `constexpr` functions:

- `barrierBetween(ResourceUse earlier, ResourceUse later)` does what the table of the three
  questions says. If the later use overwrites everything, the old layout is `UNDEFINED`.
  `writeAccess`, from above, will help you.
- `operator|` joins two answers, for a call that serves two pairs. An image barrier can have
  only one pair of layouts, so it keeps those of the first.

<details>
<summary>The third part of <code>DeclaredFrame.h</code>, which also ends the file</summary>

```cpp
// A barrier's six answers (Chapter 04 section 5). All NONE and UNDEFINED by default.
struct BarrierHalves
{
    VkPipelineStageFlags2 srcStage  = VK_PIPELINE_STAGE_2_NONE;
    VkAccessFlags2        srcAccess = VK_ACCESS_2_NONE;
    VkPipelineStageFlags2 dstStage  = VK_PIPELINE_STAGE_2_NONE;
    VkAccessFlags2        dstAccess = VK_ACCESS_2_NONE;
    VkImageLayout         oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VkImageLayout         newLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    bool operator==(const BarrierHalves&) const = default;
};

// Chapter 04's three questions, asked of two uses: what finished first and whose writes to flush (the earlier
// use), what waits and whose caches to invalidate (the later one), and the layout each needs.
constexpr BarrierHalves barrierBetween(ResourceUse earlier, ResourceUse later)
{
    return { earlier.stage, writeAccess(earlier.access), later.stage, later.access,
             later.overwrite ? VK_IMAGE_LAYOUT_UNDEFINED : earlier.layout, later.layout };
}

// Two rows in one call: the stages and accesses joined, the layouts of the first.
constexpr BarrierHalves operator|(BarrierHalves a, BarrierHalves b)
{
    return { a.srcStage | b.srcStage, a.srcAccess | b.srcAccess, a.dstStage | b.dstStage, a.dstAccess | b.dstAccess,
             a.oldLayout, a.newLayout };
}

} // namespace pf::vulkan_graphics
```

</details>

### The compiler looks at your barriers

`DeclaredFrame.cpp` is new, too, and nothing in it runs yet. It takes the barriers that you
typed by hand, as Chapter 4's tables have them, and lets the compiler compare. First come
short names, so that a row fits into two lines. `masks` takes the layouts away, because a
buffer has none:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 57: the per-resource history, and the rule that turns two uses into a barrier
/// @copyright (C) Gary 2026
///========================================================
#include "PillowFort/VulkanGraphics/DeclaredFrame.h"

// Source/PillowFort/VulkanGraphics/DeclaredFrame.cpp, inside namespace pf::vulkan_graphics
namespace pf::vulkan_graphics {

// Chapter 57 section 2: the rows the two frames type, each derived from the two uses it stands between.
// Short names for this check only. A buffer has no layout, so a buffer's row compares the four masks.
namespace rows {
constexpr VkPipelineStageFlags2 COMPUTE = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, COPY = VK_PIPELINE_STAGE_2_COPY_BIT,
    CLEAR = VK_PIPELINE_STAGE_2_CLEAR_BIT, HOST = VK_PIPELINE_STAGE_2_HOST_BIT,
    INDIRECT = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT, VERTEX = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
    FRAGMENT = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
    TESTS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
    OUTPUT = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
constexpr VkAccessFlags2 NONE = VK_ACCESS_2_NONE, SR = VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
    SW = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, SAMPLED = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
    TR = VK_ACCESS_2_TRANSFER_READ_BIT, TW = VK_ACCESS_2_TRANSFER_WRITE_BIT, HOST_READ = VK_ACCESS_2_HOST_READ_BIT,
    ICR = VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT, CR = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT,
    CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, DR = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
    DW = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
constexpr VkImageLayout GENERAL = VK_IMAGE_LAYOUT_GENERAL, UNDEFINED = VK_IMAGE_LAYOUT_UNDEFINED,
    READ_ONLY = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, TRANSFER_DST = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
    ATTACHMENT = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DEPTH = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
    DEPTH_READ = VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL;
constexpr BarrierHalves masks(BarrierHalves halves)
{
    halves.oldLayout = halves.newLayout = UNDEFINED;
    return halves;
}
using namespace uses;
```

Directly under it stand Life's barriers. The text behind each is the name of its row in
Chapter 4. **A** joins two pairs, and **S** and **T** are one and the same row:

```cpp
// Chapter 20: Life.
static_assert(masks(barrierBetween(ComputeReadWrite, ClearWrite) | barrierBetween(CopyRead, ClearWrite))
              == BarrierHalves{ COMPUTE | COPY, SW, CLEAR, TW },
              "Counters: last frame's atomics and readback copy, before vkCmdFillBuffer");
static_assert(masks(barrierBetween(ClearWrite, ComputeReadWrite)) == BarrierHalves{ CLEAR, TW, COMPUTE, SR | SW },
              "Counters zeroed by vkCmdFillBuffer, then used by compute");
static_assert(masks(barrierBetween(ComputeReadWrite, CopyRead)) == BarrierHalves{ COMPUTE, SW, COPY, TR },
              "Compute-written counters copied for readback");
static_assert(masks(barrierBetween(CopyWrite, HostRead)) == BarrierHalves{ COPY, TW, HOST, HOST_READ },
              "Readback copy visible to the CPU, before the fence");
static_assert(barrierBetween(ComputeWrite, ComputeReadWrite)
              == BarrierHalves{ COMPUTE, SW, COMPUTE, SR | SW, GENERAL, GENERAL },
              "Storage image ping-pong between dispatches");
static_assert(barrierBetween(SampledByComposite, ComputeOverwrite)
              == BarrierHalves{ FRAGMENT, NONE, COMPUTE, SW, UNDEFINED, GENERAL },
              "Sampled result handed back to compute, next frame");
static_assert(barrierBetween(ComputeWrite, SampledByComposite)
              == BarrierHalves{ COMPUTE, SW, FRAGMENT, SAMPLED, GENERAL, READ_ONLY },
              "Compute result sampled by a later shader");
```

And the particles'. Look at the last one. Two rows of Chapter 4 have the same two layouts
and wait for different stages, because something else came before. So nobody can guess a
barrier from its layouts. You have to know the earlier use:

```cpp
// Chapters 21, 54 and 55: Particles.
static_assert(masks(barrierBetween(IndirectRead, ComputeReadWrite) | barrierBetween(VertexStorageRead, ComputeReadWrite)
                    | barrierBetween(CopyRead, ComputeReadWrite) | barrierBetween(ComputeWrite, ComputeReadWrite))
              == BarrierHalves{ INDIRECT | VERTEX | COPY | COMPUTE, SW, COMPUTE, SR | SW },
              "...its return trip, at the top of next frame's compute");
static_assert(masks(barrierBetween(ComputeWrite, IndirectRead) | barrierBetween(ComputeWrite, ComputeReadWrite))
              == BarrierHalves{ COMPUTE, SW, INDIRECT | COMPUTE, ICR | SR | SW },
              "Compute wrote arguments for later dispatches");
static_assert(masks(barrierBetween(ComputeWrite, IndirectRead) | barrierBetween(ComputeWrite, VertexStorageRead)
                    | barrierBetween(ComputeWrite, CopyRead))
              == BarrierHalves{ COMPUTE, SW, INDIRECT | VERTEX | COPY, ICR | SR | TR },
              "Compute wrote draw arguments and what the vertex shader reads");
static_assert(masks(barrierBetween(CopyRead, ComputeWrite)) == BarrierHalves{ COPY, NONE, COMPUTE, SW },
              "A copy's read of a buffer, then a compute write to it");
static_assert(barrierBetween(VertexSampled, CopyOverwrite)
              == BarrierHalves{ VERTEX, NONE, COPY, TW, UNDEFINED, TRANSFER_DST },
              "A table image rewritten each time the CPU changes it, before its copy");
static_assert(barrierBetween(CopyOverwrite, VertexSampled)
              == BarrierHalves{ COPY, TW, VERTEX, SAMPLED, TRANSFER_DST, READ_ONLY },
              "...and after its copy: a read after write into this frame's vertex stage");
static_assert(barrierBetween(SceneColorWrite, ColorBlend)
              == BarrierHalves{ OUTPUT, CW, OUTPUT, CR | CW, ATTACHMENT, ATTACHMENT },
              "Scene color from the scene pass into a second, blended scope");
static_assert(barrierBetween(SceneDepthWrite, DepthTestAndSample)
              == BarrierHalves{ TESTS | OUTPUT, DW | CW, TESTS | FRAGMENT, DR | SAMPLED, DEPTH, DEPTH_READ },
              "Scene depth after the scene pass, to a read-only depth test, with the soft particles' read");
static_assert(barrierBetween(ColorBlend, SampledByComposite)
              == BarrierHalves{ OUTPUT, CW, FRAGMENT, SAMPLED, ATTACHMENT, READ_ONLY },
              "Offscreen target, drawn and about to be composited");
// Chapter 04 section 5: two rows with the same layouts and different earlier uses. A layout cannot tell them apart.
static_assert(barrierBetween(SampledByComposite, { OUTPUT, CW, ATTACHMENT, true }).srcStage == FRAGMENT,
              "Offscreen target, start of frame: last frame's composite read it");
} // namespace rows

} // namespace pf::vulkan_graphics
```

### Checkpoint 2: one wrong word

In PowerShell, at the root of your tree:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 /t:SandboxGame
if ($LASTEXITCODE -ne 0) { throw 'The game build failed.' }
```

It must end with `0 Warning(s)` and `0 Error(s)`. The program does what it did before.

Now the wrong word. In `uses::CopyRead` write `VK_PIPELINE_STAGE_2_TRANSFER_BIT` in place of
`VK_PIPELINE_STAGE_2_COPY_BIT`. This name stands for copies, blits, resolves and clears
together. So a barrier with it would not even be wrong, only wider than it has to be.
**Predict:** how many of the seventeen comparisons fail?

<details>
<summary>Check your answer</summary>

Five, and these are all that have the read of a copy on one side: Life's **A** and **C**,
and the particles' **A**, **E** and **K2**. Each error names its row:

```text
error C2338: static_assert failed: 'Compute-written counters copied for readback'
```

</details>

In section 1 a whole barrier was missing, and nobody said a word. Here one word stops the build. Put
`COPY` back, and build once more.

(The compiler does not see everything. Two pairs are not among the rows: the one of **B0**,
whose call is the same as **T**'s, and the one of **P3**, the scene's depth on its way back.
Neither are the names `ComputeRead`, `DepthAttachment` and `Unknown`.)

---

## 3. State that outlives the command buffer

`barrierBetween` wants both uses side by side. In a frame they almost never stand there. When Life
clears its counters, what came before were the atomics and the copy of the *last* frame, in another
command buffer. So somebody has to remember what was done to each buffer and each image, and for
longer than one frame.

**Work it out:** here are four uses of one buffer. What does each of them wait for? And what must be
remembered after it, so that you can answer for the next one?

1. A dispatch writes it.
2. A dispatch reads it.
3. Another dispatch reads it.
4. A dispatch writes it again.

<details>
<summary>Check your answer</summary>

| | It waits for | To be remembered afterwards |
| --- | --- | --- |
| 1 | what was there before | this write, and that nobody has waited for it yet |
| 2 | the write | that somebody has waited for it; one reader |
| 3 | nothing: the barrier before 2 stands before 3 as well | two readers |
| 4 | the write, and both readers | the new write; no readers |

</details>

So the **history** of a buffer or an image is its last write, whether somebody has waited
for that, and who has read it since. The layer keeps one for each of them. It follows eight
rules, and the text beside the code names them by their numbers:

1. **A write** waits for the last write and for all reads since then. A change of layout counts as a
   write.
2. **A read** waits for the last write, unless some reader has already waited for it. (For now.)
3. Buffers, and images that stay in `GENERAL`, can share one `memoryBarrier`. Every other
   image gets a `transitionImage` of its own.
4. A pass records the shared barrier first, and then the images, in the order in which it
   names them.
5. A barrier counts only for those that it was made for. It may cover others, too, but
   nobody relies on that.
6. What goes to the CPU is settled when the same slot has its turn again, two frames later.
   By then its fence has been waited for.
7. A frame that you recorded by hand leaves no history. After it every buffer and image
   begins with a write that nobody knows.
8. An image that belongs to somebody else, such as the scene's, is announced in each frame
   and forgotten at its end.

> **Jump:** until now a barrier's earlier use stood a few lines above it. The layer's is
> often in another frame, and two frames are in flight. Keep three things apart. A *barrier*
> waits for all that was put on the queue before it, so also for the last frame. `drawFrame`
> waits for the *fence* of the frame before that, the one that used this slot. And a fence
> only says that something is over. It makes nothing visible, neither to the CPU nor to a
> shader that comes later.

### Be the layer, on paper

The supplied test has a toy for this. It has three buffers, `counters`, `readback` and
`results`, an image `cells` that stays in `GENERAL`, and an image `table` in the layout for
reading. Nobody has done anything to them yet. In frame 0 these ten things happen, one after
the other. **Before which of them do you record a barrier, and which one?**

| | Who | What it does |
| --- | --- | --- |
| 1 | "write" | `counters`: `ComputeWrite` |
| 2 | "read" | `counters`: `ComputeRead` |
| 3 | "write again" | `counters`: `ComputeWrite` |
| 4 | "copy out" | `counters`: `CopyRead` |
| 5 | "fill cells" | `cells`: `ComputeWrite` |
| 6 | "read cells" | `cells`: `ComputeRead` |
| 7 | "copy" | `readback` and `results`: `CopyWrite` |
| 8 | "upload" | `table`: `CopyOverwrite` |
| 9 | the CPU, later | `readback` and `results`: `HostRead` |
| 10 | the fragment shaders, later | `table`: `SampledByComposite` |

<details>
<summary>Check your answer</summary>

Before seven of them. 1, 5 and 7 are the first use of what they name, and wait for nothing.

| Before | First half | Second half |
| --- | --- | --- |
| 2 | `COMPUTE_SHADER` / `SHADER_STORAGE_WRITE` | `COMPUTE_SHADER` / `SHADER_STORAGE_READ` |
| 3 | the same: the write, and the reader without an access | `COMPUTE_SHADER` / `SHADER_STORAGE_WRITE` |
| 4 | the same | `COPY` / `TRANSFER_READ` |
| 6 | as for 2 | as for 2 |
| 8 | `NONE` / `NONE`, from `UNDEFINED` | `COPY` / `TRANSFER_WRITE`, to `TRANSFER_DST_OPTIMAL` |
| 9 | `COPY` / `TRANSFER_WRITE`, one call for both buffers | `HOST` / `HOST_READ` |
| 10 | `COPY` / `TRANSFER_WRITE`, from `TRANSFER_DST_OPTIMAL` | `FRAGMENT_SHADER` / `SHADER_SAMPLED_READ`, to `SHADER_READ_ONLY_OPTIMAL` |

8 is the first use of its image as well. But the layout changes, and so it gets a barrier (rule 3).

</details>

### The class

A demo owns one `DeclaredFrame`. These are all the calls that it makes:

| Call | Where | What it says |
| --- | --- | --- |
| `Track(what, name)` | at the end of `Setup` | my passes will name this |
| `Begin(...)`, `End()` | around the commands of a frame | from here to there the layer may record |
| `Pass(name, uses)` | above the first command of a pass | this is what it does; its barriers are recorded here |
| `Leave(to, uses)` | below the last command that uses it | the next one is somebody else |
| `Arrive(from, image, ..., use)` | once in a frame | somebody else had this image, and did this to it |
| `Declared()` | at each of your own barriers | is it the layer's turn? |
| `Forget(buffer)`, `Clear()` | before a buffer is destroyed; in `Teardown` | this is gone |

All of it goes into the two files of section 2. The header needs four more includes, under
`#include <cstdint>`:

```cpp
#include <initializer_list>
#include <span>
#include <string>
#include <vector>
```

The rest goes to its end, above the line that closes the namespace, in five parts.

**What a pass says** is a list of pairs, a buffer or an image with a use. In a demo such a
pair is written as `{ m_statistics.buffer, uses::ClearWrite }`. The handle is kept as a
number, with a flag, because a buffer and an image can have the same number:

```cpp
// Chapter 57 section 3. One use of one buffer or image by a pass.
struct PassUse
{
    PassUse(VkBuffer buffer, ResourceUse use) : handle(reinterpret_cast<uint64_t>(buffer)), image(false), use(use) {}
    PassUse(VkImage image, ResourceUse use) : handle(reinterpret_cast<uint64_t>(image)), image(true), use(use) {}
    uint64_t    handle;
    bool        image;   // a VkBuffer and a VkImage may share a handle value: the pair names a resource
    ResourceUse use;
};
```

**What the layer did** is kept for whoever wants to look. The print and the supplied test read this:

```cpp
// What the layer recorded, and what each pass declared: Explain and the supplied test read them.
struct RecordedBarrier
{
    BarrierHalves      halves;
    VkImage            image  = VK_NULL_HANDLE;   // null: a memoryBarrier
    VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT;
};
struct DeclaredPass
{
    const char*          name;
    bool                 leaving;   // a Leave: a use made ready here, for whoever makes it
    std::vector<PassUse> uses;
};
```

**Around a demo's life.** `Track` is a promise: the last barrier in `Setup` has made this
ready for whoever reads it first. Nobody checks that. (Life keeps it. `createStorageImage`
has left the cells in `GENERAL`, ready for compute, and each of its buffers is written first
in every frame.) As a name take the words that stand for the thing in your code. Then a
printed barrier can be pasted. (Two comments in this section name Chapter 36. It comes
later, and you do not need it here.)

```cpp
class DeclaredFrame
{
public:
    // The end of Setup: the reader's promise that Setup's last barriers made each resource ready for its first
    // reader in a frame (Chapter 36 section 8). Its history starts empty. The layer keeps every name it is given
    // across frames, so names are string literals.
    void Track(VkBuffer buffer, const char* name);
    void Track(VkImage image, const char* name, VkImageLayout layout, VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT);
    void Forget(VkBuffer buffer);   // before destroying it: a later buffer may get the same handle
    void Clear();                   // Teardown
```

**In a frame.** `Pass` and `Leave` also take a `std::span`, for a list whose length depends
on something:

```cpp
    // Frames are counted by Begin, and a buffer left to the host settles FRAMES_IN_FLIGHT Begins later, so the count
    // must move with the renderer's slot. It does: a submitted frame ran one Record and one Begin, and the slot moves
    // after the submit; any frame that fails before its submit, in Record or after it, is not submitted, and Main
    // shuts down; and Teardown's Clear starts every history again.
    void Begin(VkCommandBuffer commandBuffer, bool declared, bool explain, const char* demo);
    bool Declared() const { return m_declared; }
    // Another owner's image, for this frame only, with the use it was last put to.
    void Arrive(const char* from, VkImage image, const char* name, ResourceUse lastUse,
                VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT);
    void Pass(const char* name, std::initializer_list<PassUse> passUses);
    void Pass(const char* name, std::span<const PassUse> passUses);
    // A hand-over: a use made ready here, at this point of the frame, for whoever makes it: the host, the composite,
    // the next frame's scene pass, or the ramp's vertex shaders (the curves draw reads it later in the same frame).
    void Leave(const char* to, std::initializer_list<PassUse> passUses);
    void Leave(const char* to, std::span<const PassUse> passUses);
    std::vector<std::string> End();   // the explanation when one was asked for, else empty

    const std::vector<RecordedBarrier>& Recorded() const { return m_recorded; }       // this frame's calls
    const std::vector<DeclaredPass>&    Declarations() const { return m_declarations; }   // this frame's passes
```

**The history.** `waited` is rule 2, in one bool. (The comment calls it the first rule,
because section 8 writes a better one.) The last three members of `Resource` are for rule 6:

```cpp
private:
    struct Resource
    {
        uint64_t           handle  = 0;
        bool               image   = false;
        const char*        name    = "";
        VkImageAspectFlags aspect  = VK_IMAGE_ASPECT_COLOR_BIT;
        VkImageLayout      layout  = VK_IMAGE_LAYOUT_UNDEFINED;
        bool               arrived = false;   // another owner's, this frame only
        // The last write, and whether any reader has waited for it (section 3's first rule; section 8 replaces it).
        bool                     written    = false;
        ResourceUse              write{};
        const char*              writer     = "";
        uint64_t                 writeFrame = 0;
        bool                     waited     = false;
        // The reads since it: their stages, and the passes that made them.
        VkPipelineStageFlags2    readStages = VK_PIPELINE_STAGE_2_NONE;
        std::vector<const char*> readers;
        uint64_t                 lastFrame  = 0;       // the frame of its last use
        bool                     leftToHost = false;   // its last use was a Leave to the host, in lastFrame
        bool                     fenced     = false;   // a slot's fence has ordered its last write and the reads
    };

    Resource* Find(uint64_t handle, bool image);
    void Record(const char* what, std::span<const PassUse> passUses, bool leaving);

    std::vector<Resource>        m_resources;
    std::vector<RecordedBarrier> m_recorded;
    std::vector<DeclaredPass>    m_declarations;
    std::vector<std::string>     m_explanation;
    VkCommandBuffer              m_commandBuffer = VK_NULL_HANDLE;
    const char*                  m_demo = "";
    uint64_t                     m_frame = 0, m_frames = 0;   // this frame, counted from 0; frames begun
    unsigned                     m_passes = 0, m_leaves = 0, m_calls = 0;
    bool                         m_declared = false, m_historyKnown = true, m_explain = false;
};
```

**Build once**, with the MSBuild line of checkpoint 2. The header compiles. Nobody calls the
class yet, so nobody misses its functions. The next thing that runs is the test at
checkpoint 3, about 380 lines from here.

### Everything but the rules

`DeclaredFrame.cpp` records with two functions that you have: `memoryBarrier` and
`transitionImage`. Under its first include, after an empty line:

```cpp
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"   // FRAMES_IN_FLIGHT

#include <vulkan/vk_enum_string_helper.h>

#include <algorithm>
#include <cassert>
#include <format>
#include <string_view>
#include <utility>
```

Then, after another empty line, what the print needs. A mask becomes the words that you
would have typed:

```cpp
// File scope, above the namespace block: the names Explain prints.
namespace {

std::string flagNames(uint64_t bits, const char* (*name)(uint64_t), const char* none)
{
    if (bits == 0) { return none; }
    std::string joined;
    for (int bit = 0; bit < 64; ++bit)
    {
        const uint64_t flag = uint64_t{ 1 } << bit;
        if ((bits & flag) == 0) { continue; }
        if (!joined.empty()) { joined += " | "; }
        joined += name(flag);
    }
    return joined;
}

std::string stages(VkPipelineStageFlags2 bits)
{
    return flagNames(bits, string_VkPipelineStageFlagBits2, "VK_PIPELINE_STAGE_2_NONE");
}
std::string accesses(VkAccessFlags2 bits)
{
    return flagNames(bits, string_VkAccessFlagBits2, "VK_ACCESS_2_NONE");
}

// The short form for a because: line: COMPUTE_SHADER/SHADER_STORAGE_WRITE.
std::string shortName(std::string name, std::string_view prefix)
{
    for (size_t at = name.find(prefix); at != std::string::npos; at = name.find(prefix)) { name.erase(at, prefix.size()); }
    for (size_t at = name.find("_BIT"); at != std::string::npos; at = name.find("_BIT")) { name.erase(at, 4); }
    return name;
}
std::string halfName(VkPipelineStageFlags2 stage, VkAccessFlags2 access)
{
    return shortName(stages(stage), "VK_PIPELINE_STAGE_2_") + "/" + shortName(accesses(access), "VK_ACCESS_2_");
}

} // namespace
```

All that follows goes under the line `} // namespace rows`, one part after the other. First
the list of what is tracked:

```cpp
// Chapter 57 section 3.
void DeclaredFrame::Track(VkBuffer buffer, const char* name)
{
    assert(Find(reinterpret_cast<uint64_t>(buffer), false) == nullptr && "a buffer tracked twice");
    m_resources.push_back({ .handle = reinterpret_cast<uint64_t>(buffer), .name = name });
}

void DeclaredFrame::Track(VkImage image, const char* name, VkImageLayout layout, VkImageAspectFlags aspect)
{
    assert(Find(reinterpret_cast<uint64_t>(image), true) == nullptr && "an image tracked twice");
    m_resources.push_back({ .handle = reinterpret_cast<uint64_t>(image), .image = true, .name = name,
                            .aspect = aspect, .layout = layout });
}

void DeclaredFrame::Forget(VkBuffer buffer)
{
    const uint64_t handle = reinterpret_cast<uint64_t>(buffer);
    std::erase_if(m_resources, [&](const Resource& resource) { return !resource.image && resource.handle == handle; });
}

void DeclaredFrame::Clear()
{
    m_resources.clear();
    m_historyKnown = true;
    m_declared     = false;
}
```

**`Begin`** looks at every history before the first pass. Two things can have happened. The
last frames were recorded by hand, so the layer knows nothing about them (rule 7). Or a
buffer went to the CPU, and by now the CPU has read it (rule 6). Then the readers are
forgotten, and the write is marked as `fenced`. An attempt in section 5 asks why the write
is not forgotten, too.

```cpp
void DeclaredFrame::Begin(VkCommandBuffer commandBuffer, bool declared, bool explain, const char* demo)
{
    m_commandBuffer = commandBuffer;
    m_declared      = declared;
    m_explain       = declared && explain;
    m_demo          = demo;
    m_frame         = m_frames++;
    m_recorded.clear();
    m_declarations.clear();
    m_explanation.clear();
    m_passes = m_leaves = m_calls = 0;
    // An image that arrived in a frame that never reached End.
    std::erase_if(m_resources, [](const Resource& resource) { return resource.arrived; });

    for (Resource& resource : m_resources)
    {
        const Resource empty{ .handle = resource.handle, .image = resource.image, .name = resource.name,
                              .aspect = resource.aspect, .layout = resource.layout };
        // Frames recorded by hand left no history: Chapter 04's "not sure" source, once per resource.
        if (declared && !m_historyKnown)
        {
            resource            = empty;
            resource.written    = true;
            resource.write      = uses::Unknown;
            resource.writer     = "the hand route";
            resource.writeFrame = m_frame;
        }
        // Left to the host and not used since: the host read it after this slot's fence, FRAMES_IN_FLIGHT frames
        // later. That fence ordered the last write and every read before this frame, so a write now waits for
        // nothing. It made nothing visible, though (Chapter 36 section 8), so the write stays in the history and a
        // read now waits for it as the rule says: an earlier submission on this queue, inside that barrier's first
        // scope.
        else if (resource.leftToHost && resource.lastFrame + FRAMES_IN_FLIGHT <= m_frame)
        {
            resource.leftToHost = false;
            resource.fenced     = true;
            resource.readStages = VK_PIPELINE_STAGE_2_NONE;
            resource.readers.clear();
        }
    }
    m_historyKnown = declared;
    if (m_explain) { m_explanation.push_back(std::format("explain: {}, frame {}, declared route", demo, m_frame)); }
}
```

**`Arrive`** gives somebody else's image a history for this one frame. It begins with what
the other one did (rule 8):

```cpp
void DeclaredFrame::Arrive(const char* from, VkImage image, const char* name, ResourceUse lastUse,
                           VkImageAspectFlags aspect)
{
    if (!m_declared) { return; }
    assert(lastUse.layout != VK_IMAGE_LAYOUT_UNDEFINED && "an image arrives in a layout");
    assert(Find(reinterpret_cast<uint64_t>(image), true) == nullptr && "an image both tracked and arrived");
    Resource arrived{ .handle = reinterpret_cast<uint64_t>(image), .image = true, .name = name, .aspect = aspect,
                      .layout = lastUse.layout, .arrived = true, .lastFrame = m_frame };
    if (writeAccess(lastUse.access) != 0)
    {
        arrived.written    = true;
        arrived.write      = lastUse;
        arrived.writer     = from;
        arrived.writeFrame = m_frame;
    }
    else
    {
        // Whatever wrote it last was made visible to this read.
        arrived.readStages = lastUse.stage;
        arrived.readers    = { from };
    }
    m_resources.push_back(std::move(arrived));
}
```

**`End`** forgets these images. It returns the print, if somebody has asked for one:

```cpp
std::vector<std::string> DeclaredFrame::End()
{
    std::erase_if(m_resources, [](const Resource& resource) { return resource.arrived; });
    m_commandBuffer = VK_NULL_HANDLE;
    m_declared      = false;   // a guarded call outside Begin and End is the hand route's
    if (!m_explain) { return {}; }
    m_explanation.push_back(std::format("explain: {}, frame {}: {} passes, {} hand-overs, {} calls",
                                        m_demo, m_frame, m_passes, m_leaves, m_calls));
    return std::exchange(m_explanation, {});
}
```

**`Pass`** and **`Leave`** only hand their list on to `Record`. (They stand here and not in
the header because of the supplied test. It reads the header with everything made public,
and the linker would not find a private `Record` any more.)

```cpp
// Out of line: the tests include the header with private made public, which changes a private member's name.
void DeclaredFrame::Pass(const char* name, std::initializer_list<PassUse> passUses)
{
    Record(name, { passUses.begin(), passUses.size() }, false);
}
void DeclaredFrame::Pass(const char* name, std::span<const PassUse> passUses)
{
    Record(name, passUses, false);
}
void DeclaredFrame::Leave(const char* to, std::initializer_list<PassUse> passUses)
{
    Record(to, { passUses.begin(), passUses.size() }, true);
}
void DeclaredFrame::Leave(const char* to, std::span<const PassUse> passUses)
{
    Record(to, passUses, true);
}
```

And **`Find`** looks up a history:

```cpp
DeclaredFrame::Resource* DeclaredFrame::Find(uint64_t handle, bool image)
{
    for (Resource& resource : m_resources)
    {
        if (resource.handle == handle && resource.image == image) { return &resource; }
    }
    return nullptr;
}
```

Now everything is there but `Record`. If you want a rest, build once more, as above. (The
compiler may warn that some helpers are not used yet.)

### `Record`: the rules

Everything so far was bookkeeping. `Record` is the layer. About each use in the list it asks
four questions. What is it? What does it wait for? Into which barrier does that go? And what
is to be remembered? At the end it records the calls. It is one function, in six parts.

**What is it?** The three asserts are for your mistakes: something that nobody has tracked,
an image with a use that is meant for buffers, and a buffer that the CPU has not finished
with.

```cpp
void DeclaredFrame::Record(const char* what, std::span<const PassUse> passUses, bool leaving)
{
    if (!m_declared) { return; }   // the hand route: every barrier is the reader's own call
    if (leaving) { ++m_leaves; } else { ++m_passes; }
    m_declarations.push_back({ what, leaving, { passUses.begin(), passUses.end() } });

    BarrierHalves                memory{};
    std::vector<RecordedBarrier> images;
    std::vector<std::string>     because;
    for (const PassUse& passUse : passUses)
    {
        Resource* found = Find(passUse.handle, passUse.image);
        assert(found != nullptr && "a pass declared a resource nobody tracked");
        if (found == nullptr) { continue; }
        Resource&          resource = *found;
        const ResourceUse& use      = passUse.use;
        assert(!(resource.image && use.layout == VK_IMAGE_LAYOUT_UNDEFINED) && "an image declared with a buffer's use");
        // The host reads after this slot's fence, frames from now: a GPU use before then would race it, and no
        // barrier can order the host. A resource the host reads needs one per frame in flight.
        assert(!(resource.leftToHost && resource.lastFrame + FRAMES_IN_FLIGHT > m_frame)
               && "a resource left to the host is used again before its slot's fence");
        const bool reads         = readAccess(use.access) != 0;
        const bool writes        = writeAccess(use.access) != 0;
        // A storage image in GENERAL is treated as a buffer; any other image gets a barrier of its own.
        const bool ownBarrier    = resource.image
                                && !(resource.layout == VK_IMAGE_LAYOUT_GENERAL && use.layout == VK_IMAGE_LAYOUT_GENERAL);
        const bool changesLayout = ownBarrier && (use.overwrite || use.layout != resource.layout);
```

**A place for the answer.** `term` collects what this use has to wait for. `add` joins one
more thing to it, and writes down the reason if somebody wants to see it. The other two make
the names for that:

```cpp
        BarrierHalves term{};
        bool          any = false;
        const auto add = [&](BarrierHalves halves, const char* kind, const std::string& who) {
            term = any ? term | halves : halves;
            any  = true;
            if (m_explain)
            {
                because.push_back(std::format("  because: {}: {}, {} {} -> {}", resource.name, kind, who,
                                              halfName(halves.srcStage, halves.srcAccess),
                                              halfName(halves.dstStage, halves.dstAccess)));
            }
        };
        // Who made the last write, for a because: line. A shader's write is the binding's: the layer knows what a
        // pass declared, not what its shader stored. A layout change wrote nothing of its own.
        const auto writer = [&]() {
            if (!m_explain) { return std::string(); }
            std::string who;
            if (resource.write.access == VK_ACCESS_2_NONE)
            {
                who = std::format("the layout change before \"{}\"", resource.writer);
            }
            else
            {
                const bool binding = (resource.write.access & VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT) != 0;
                who = std::format("\"{}\"{}", resource.writer, binding ? " (declared writable)" : "");
            }
            return resource.writeFrame == m_frame ? who : std::format("{} (frame {})", who, resource.writeFrame);
        };
        const auto readersNamed = [&]() {
            std::string names;
            if (!m_explain) { return names; }
            for (const char* reader : resource.readers)
            {
                names += std::format("{}\"{}\"", names.empty() ? "" : ", ", reader);
            }
            return names;
        };
```

**What does it wait for?** Here are rules 1 and 2. After a read there is nothing to make
visible, so that half has a stage and no access. (`waitWrite` leaves out two cases: a write
that a fence has already waited for, and a change of layout whose readers are waited for
anyway.)

```cpp
        // A write, or a layout change, waits for the last write and for every read since it.
        // A read waits for the last write unless some reader has already waited for it.
        if (writes || changesLayout)
        {
            // Nothing to wait for after a fence; and a layout change's own stages are its readers', waited below.
            const bool waitWrite = resource.written && !resource.fenced
                                && !(resource.write.access == VK_ACCESS_2_NONE
                                     && (resource.readStages & resource.write.stage) == resource.write.stage);
            if (waitWrite)
            {
                add(barrierBetween(resource.write, use),
                    writes ? (reads ? "read and write after write" : "write after write") : "layout change after write",
                    writer());
            }
            if (resource.readStages != VK_PIPELINE_STAGE_2_NONE)
            {
                add({ resource.readStages, VK_ACCESS_2_NONE, use.stage, use.access },
                    writes ? "write after read" : "layout change after read", readersNamed());
            }
        }
        else if (reads && resource.written && !resource.waited)
        {
            add(barrierBetween(resource.write, use), "read after write", writer());
        }
```

**Into which barrier?** Rules 3 and 4. An image that changes its layout needs a barrier even
if there is nothing to wait for. The change itself must be over before the use begins.

```cpp
        if (ownBarrier)
        {
            if (any || changesLayout)
            {
                if (!any)
                {
                    // Nothing to wait for, but the change itself must come before the use: Chapter 04's
                    // "Staging upload into a new texture" row, NONE before, the use after.
                    term = { VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, use.stage, use.access };
                    if (m_explain)
                    {
                        because.push_back(std::format("  because: {}: a layout change, nothing to wait for", resource.name));
                    }
                }
                term.oldLayout = use.overwrite ? VK_IMAGE_LAYOUT_UNDEFINED : resource.layout;
                term.newLayout = use.layout;
                images.push_back({ term, reinterpret_cast<VkImage>(resource.handle), resource.aspect });
            }
            resource.layout = use.layout;
        }
        else if (any)
        {
            memory = memory | term;
        }
```

**What is to be remembered?** `waited` is set only if this very buffer had something to wait
for (rule 5). And the CPU is never written down as a reader, because no later barrier could
wait for it:

```cpp
        // The history, after this use. The host is no stage a later barrier could wait for (its read is ordered by
        // the slot's fence), and what was made visible to it is visible to no use on the device: a read by the
        // host leaves only leftToHost behind.
        const VkPipelineStageFlags2 readerStages = use.stage & ~VK_PIPELINE_STAGE_2_HOST_BIT;
        resource.lastFrame  = m_frame;
        resource.leftToHost = leaving && use.stage == VK_PIPELINE_STAGE_2_HOST_BIT;
        if (writes)
        {
            resource.written    = true;
            resource.write      = use;
            resource.writer     = what;
            resource.writeFrame = m_frame;
            resource.waited     = false;
            resource.readStages = VK_PIPELINE_STAGE_2_NONE;
            resource.readers.clear();
            resource.fenced     = false;
        }
        else if (changesLayout)
        {
            // The layout change is a write, made visible to this use by its own barrier.
            resource.written    = true;
            resource.write      = { use.stage, VK_ACCESS_2_NONE, use.layout };
            resource.writer     = what;
            resource.writeFrame = m_frame;
            resource.waited     = true;
            resource.readStages = reads ? readerStages : VK_PIPELINE_STAGE_2_NONE;
            resource.readers.assign(reads ? 1 : 0, what);
            resource.fenced     = false;
        }
        else if (reads && readerStages != VK_PIPELINE_STAGE_2_NONE)
        {
            if (any) { resource.waited = true; }
            resource.readStages |= readerStages;
            if (std::ranges::find(resource.readers, what) == resource.readers.end()) { resource.readers.push_back(what); }
        }
    }
```

**The calls**, the shared one first:

```cpp
    const unsigned calls = (memory.dstStage != VK_PIPELINE_STAGE_2_NONE ? 1u : 0u) + static_cast<unsigned>(images.size());
    if (calls == 0) { return; }
    m_calls += calls;
    if (m_explain)
    {
        m_explanation.push_back(std::format("#{} {} \"{}\": {} call{}", leaving ? m_leaves : m_passes,
                                            leaving ? "leaving to" : "before", what, calls, calls == 1 ? "" : "s"));
        m_explanation.insert(m_explanation.end(), because.begin(), because.end());
    }
    if (memory.dstStage != VK_PIPELINE_STAGE_2_NONE)
    {
        memoryBarrier(m_commandBuffer, memory.srcStage, memory.srcAccess, memory.dstStage, memory.dstAccess);
        m_recorded.push_back({ memory });
        if (m_explain)
        {
            m_explanation.push_back(std::format("  memoryBarrier(commandBuffer,\n"
                                                "                {}, {},\n"
                                                "                {}, {});",
                                                stages(memory.srcStage), accesses(memory.srcAccess),
                                                stages(memory.dstStage), accesses(memory.dstAccess)));
        }
    }
    for (const RecordedBarrier& image : images)
    {
        const BarrierHalves& h = image.halves;
        transitionImage(m_commandBuffer, image.image, h.oldLayout, h.newLayout, h.srcStage, h.srcAccess, h.dstStage,
                        h.dstAccess, image.aspect);
        m_recorded.push_back(image);
        if (m_explain)
        {
            const Resource* named = Find(reinterpret_cast<uint64_t>(image.image), true);
            m_explanation.push_back(std::format("  transitionImage(commandBuffer, {}, {}, {},\n"
                                                "                  {}, {},\n"
                                                "                  {}, {}{});",
                                                named ? named->name : "?", string_VkImageLayout(h.oldLayout),
                                                string_VkImageLayout(h.newLayout), stages(h.srcStage), accesses(h.srcAccess),
                                                stages(h.dstStage), accesses(h.dstAccess),
                                                image.aspect == VK_IMAGE_ASPECT_COLOR_BIT ? ""
                                                    : ", VK_IMAGE_ASPECT_DEPTH_BIT"));
        }
    }
}
```

**Work it out:** take number 3 of the toy, "write again", through the six parts. Its history
holds "write" as the last write and "read" as a reader. Which branches does it take? What is
in `term`? And what stands in the history afterwards?

<details>
<summary>Check your answer</summary>

It writes, so it takes the first branch of the rules. `waitWrite` is true as well: there is
a write, no fence has waited for it, and it was more than a change of layout. So the first
`add` puts the old write and the new one into `term`. `readStages` is not empty, so the
second `add` joins the reader's stage, without an access. A buffer needs no barrier of its
own. So `term` goes into `memory`. Then the new write takes the place of the old one, and
the reader is gone. At the end one `memoryBarrier` is recorded.

</details>

### What it prints

If you ask for it, `End` returns every barrier with its reasons. This is number 3 of the
toy, "write again":

```text
   | #3 before "write again": 1 call
   |   because: toy counters: write after write, "write" (declared writable) COMPUTE_SHADER/SHADER_STORAGE_WRITE -> COMPUTE_SHADER/SHADER_STORAGE_WRITE
   |   because: toy counters: write after read, "read" COMPUTE_SHADER/NONE -> COMPUTE_SHADER/SHADER_STORAGE_WRITE
   |   memoryBarrier(commandBuffer,
                VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
```

There are two reasons and one call, printed as you would have typed it. And this is number
8, "upload":

```text
   | #8 before "upload": 1 call
   |   because: toy table: a layout change, nothing to wait for
   |   transitionImage(commandBuffer, toy table, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                  VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
```

### The supplied test

`DeclaredFrameTests.cpp` needs no window and no graphics card. It puts functions of its own
in place of Vulkan's. Then it lets both demos record real frames, once on each route, and
reads what came:

- Did both routes do the same work, apart from the barriers?
- Does each use wait for the one before it, and can it see what was written? For this the
  test has a small model of the queue.
- Has each pass named everything that its command touches? For this it has tables of its
  own, written by hand from the shaders.

One line in it, `PF_TEST_STAGE`, says how far your program has come. At 0 only the toy runs.

<details>
<summary>What its lines mean, and what it does not compare</summary>

- **A count line** for each frame: `frame n: hand w calls; declared x calls: y from the
  layer, z typed`. The hand route has recorded *w* barriers, and the declared route *x*. Of
  these *y* are the layer's, and *z* are calls of yours that still record. From section 6 on
  the engine's own are counted apart.
- **A gap view** for one frame of some cases. For each place where a route has a barrier it
  shows the command that follows, and the barriers of both. `[layer]`, `[typed]` and
  `[engine]` say whose they are.
- **`FAIL:`** with the number of a command, barriers included, and the pass that it belongs
  to. Then the program ends with an error code. **`SKIP:`** stands for a group that waits
  for a later section.
- After every frame it also checks two lists. What the layer tracks must be what the demo
  owns. And every barrier that the layer has in its list must really have been recorded.

Between the two routes it does not compare the sizes of dispatches, push constants, or the
regions of copies. And it judges by its own tables. If your passes and those tables have the
same mistake in them, it sees nothing. Section 11 says more.

A second test uses the same functions, `TutorialMirrorBatchTests`. (A tree made from `start`
does not have it.) After this section build it with `/t:TutorialMirrorBatchTests`, and run
it like the other one, at the root of your tree. Its last line must still begin with
`PASS: camera admission`.

</details>

Three things have to be done for it. **`UploadFailureTests.cpp`**, in
`Tests/TutorialHarness/`, has the functions that stand in for Vulkan's. The two for copies
must say what was copied. Put these in place of its `vkCmdCopyBuffer` and its
`vkCmdCopyBufferToImage`:

```cpp
VKAPI_ATTR void VKAPI_CALL vkCmdCopyBuffer(VkCommandBuffer, VkBuffer source, VkBuffer destination, uint32_t, const VkBufferCopy* regions)
{
    ++calls.copies;
    // Chapter 57: what was copied where, for the test that checks the barriers around it.
    const uint64_t detail[5] = { reinterpret_cast<uint64_t>(source), reinterpret_cast<uint64_t>(destination),
                                 regions[0].srcOffset, regions[0].dstOffset, regions[0].size };
    if (commandSpy) { commandSpy("copyBuffer", detail); }
}
VKAPI_ATTR void VKAPI_CALL vkCmdCopyBufferToImage(VkCommandBuffer, VkBuffer source, VkImage destination, VkImageLayout, uint32_t,
                                                 const VkBufferImageCopy*)
{
    ++calls.copies;
    const uint64_t detail[2] = { reinterpret_cast<uint64_t>(source), reinterpret_cast<uint64_t>(destination) };   // Chapter 57
    if (commandSpy) { commandSpy("copyBufferToImage", detail); }
}
```

**`premake5.lua`**, directly under the line `if _OPTIONS["tutorial-tests"] then`:

```lua
    -- Chapter 57: the frames' barriers on both routes, checked by a small model of the queue.
    project "TutorialDeclaredFrameTests"
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/DeclaredFrameTests.cpp" }
        includedirs { "Vendor/GLFW/include", "Vendor/ImGui", "Vendor/ImGui/backends" }
        links { "PillowFortEngine", "GLFW", "ImGui", "TinyUSDZ" }
```

**`DeclaredFrameTests.cpp`** is not in your tree yet. (A branch made from `start` has it
already.) Take it from the finished program:

```powershell
git checkout reference-main -- Tests/TutorialHarness/DeclaredFrameTests.cpp
```

Its line with `PF_TEST_STAGE` must say 0:

```cpp
#define PF_TEST_STAGE 0
```

### Checkpoint 3: the toy, by program

Now the layer does what you did on paper. In PowerShell:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 /t:TutorialDeclaredFrameTests
if ($LASTEXITCODE -ne 0) { throw 'The acceptance test build failed.' }
& .\Build\Artifacts\Debug\TutorialDeclaredFrameTests\TutorialDeclaredFrameTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialDeclaredFrameTests failed.' }
```

It prints what each pass got, in the frames 0, 1 and 2. Compare frame 0 with your table.
(Numbers 9 and 10 are *hand-overs*. They are printed as `leaving to`, and counted by
themselves.) It ends like this:

```text
PASS: stage 0: 9 barriers derived as Chapter 04's rows

SKIP: Life: PF_TEST_STAGE is below 1 (Chapter 57, section 4 raises it)
SKIP: Particles: PF_TEST_STAGE is below 2 (Chapter 57, section 6 raises it)
SKIP: sort: PF_TEST_STAGE is below 3 (Chapter 57, section 9 raises it)
SKIP: curves: PF_TEST_STAGE is below 4 (Chapter 57, section 10 raises it)

PASS: toy
```

Nine barriers: seven in frame 0, and one in each of the other two. These are the two:

```text
-- toy frame 1: 1 calls
   | explain: toy, frame 1, declared route
   | #1 before "clear": 1 call
   |   because: toy counters: write after write, "write again" (declared writable) (frame 0) COMPUTE_SHADER/SHADER_STORAGE_WRITE -> CLEAR/TRANSFER_WRITE
   |   because: toy counters: write after read, "copy out" COPY/NONE -> CLEAR/TRANSFER_WRITE
   |   memoryBarrier(commandBuffer,
                VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
   | explain: toy, frame 1: 1 passes, 0 hand-overs, 1 calls
-- toy frame 2: 1 calls
   | explain: toy, frame 2, declared route
   | #2 before "read results": 1 call
   |   because: toy results: read after write, "copy" (frame 0) COPY/TRANSFER_WRITE -> COMPUTE_SHADER/SHADER_STORAGE_READ
   |   memoryBarrier(commandBuffer,
                VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
   | explain: toy, frame 2: 2 passes, 0 hand-overs, 1 calls
```

**Work it out:** frame 1 has only one pass, "clear". Its barrier waits for two things that
happened in frame 0. Which of Life's nine barriers is this?

<details>
<summary>Check your answer</summary>

**A**, the one before the counters are cleared. The last frame's atomics wrote them, and its
copy read them. The command buffer knows nothing of that. The history does.

</details>

In frame 2 "copy again" writes a buffer that went to the CPU two frames ago. It waits for
nothing, so it is not in the print. But "read results", on the graphics card, waits for a
copy that is just as old. An attempt in section 5 is about the difference.

On the screen nothing has changed, because no demo knows the layer yet. On the next page
Life gets to know it.

Next in this chapter: [Parts 2 to 4 — Life and Particles, declared, and the whole frame](FrameDeclaredLifeAndParticles.md).
