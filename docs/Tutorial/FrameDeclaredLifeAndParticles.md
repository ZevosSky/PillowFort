# 57 — The Frame, Declared, page 2: Life and Particles, declared, and the whole frame

**Chapter 57's pages:** [1. Part 1 — A barrier from two uses](57-The-Frame-Declared.md) · **2. Parts 2 to 4 — Life
and Particles, declared, and the whole frame**.

The layer can work out a barrier, but so far only a toy has asked it to. On this page the
passes of Life and then those of the particles say what they do. Your own barriers step
aside, a few at a time, and after each step the supplied test counts both kinds.

| Checkpoint | What you do | What you find out |
| --- | --- | --- |
| 4, end of section 4 | Give Life a layer, and tell it nothing yet | Two routes with the same barriers, and who sees the mistake of checkpoint 1 |
| 5, in section 5 | Let every pass speak, and your barriers step aside | What the layer makes of your eight barriers |
| 6, end of section 6 | Give the particles a layer | Which barriers were never yours |
| 7, end of section 7 | Let their compute passes speak | Whether a rule that is good for Life is good enough |
| 8, end of section 8 | Repair the rule | What that costs |
| 9, end of section 9 | The sort, and Check order | Where the sort's barriers have gone |
| 10, end of section 10 | The draw, the engine's images, the ramp | Two demos without a barrier of yours |

What you need is in the [header of page 1](57-The-Frame-Declared.md), and the letters of Life's barriers
are in its [section 1](57-The-Frame-Declared.md#1-your-barriers-as-pairs-of-uses).

---

# Part 2 — Life, declared (sections 4–5)

## 4. Life, ready to declare

Before a pass can say anything, Life needs four things: a `DeclaredFrame` of its own, a list
of what it tracks, `Begin` and `End` around each frame, and a switch between the two routes.
**The hand route** is your own barriers, and it stays the default. **The declared route** is
the layer's. In this section no pass says a word yet. So both routes record your barriers.

**Work it out:** what does Life have to track? It has two cell images, the counters, and two
readback buffers. And it paints into the scene's image.

<details>
<summary>Check your answer</summary>

The first five. They are Life's own, and commands of a frame write to them. The scene's
image belongs to the engine, which makes a new one when the window changes its size. So it
is announced in each frame, in section 5.

</details>

**`LifeDemo.h`.** Under `#include "PillowFort/Demos/Demo.h"`:

```cpp
#include "PillowFort/VulkanGraphics/DeclaredFrame.h"   // Chapter 57
```

Under the declaration of `Teardown`. (`TrackResources` is public only because the test calls it.)

```cpp
    // Chapter 57: record the barriers from what each pass declares, instead of the calls typed by hand,
    // and log the derived barriers of one frame (the explainFrame-th Record, counted from 0; -1 for none).
    void SetFrameRoute(bool declared, int explainFrame) { m_declaredBarriers = declared; m_explainFrame = explainFrame; }
    // Called at the end of Setup. Public because the supplied test calls it on its own fake handles, and MSVC gives a
    // private member another link name in a file that includes this header with private made public.
    void TrackResources();
```

At the end of the class, under `m_seed`. (`Update` draws the panel, and `Record` acts on it. So both
controls need a member.)

```cpp
    // Chapter 57: the frame, declared.
    vulkan_graphics::DeclaredFrame m_passes;
    bool                           m_declaredBarriers = false;   // the panel's checkbox; hand by default
    bool                           m_explainNext      = false;   // the panel's button
    int                            m_explainFrame     = -1;      // --frame-explain
    int                            m_recordedFrames   = 0;
```

**`LifeDemo.cpp`**, from top to bottom. The panel gets two controls. In place of the first line of
`drawLifePanel`:

```cpp
static void drawLifePanel(LifeSettings& settings, const LifeStatistics& statistics, uint64_t generation,
                          bool& declaredBarriers, bool& explainNext)
```

Under the line with `ImGui::Button("Reseed")`. (The hand route has nothing to explain. So there the
button is gray.)

```cpp
        ImGui::SeparatorText("Barriers (Chapter 57)");
        pf::debug_panels::checkbox("Declared barriers", &declaredBarriers);
        ImGui::BeginDisabled(!declaredBarriers);   // only the declared route has barriers to explain
        explainNext |= ImGui::Button("Explain one frame");
        ImGui::EndDisabled();
```

At the end of `Setup`, under `m_readbackPending.fill(false);`, when everything is there:

```cpp
    TrackResources();   // Chapter 57
```

The list, above `LifeDemo::CreatePipelines`. An image is tracked with the layout that
`Setup` has left it in:

```cpp
// Chapter 57 section 4. Every buffer and image of Life's own that a command of the frame writes. Setup's own barriers
// made each ready for its first reader; tracking promises that, and starts each history empty.
void LifeDemo::TrackResources()
{
    m_passes.Track(m_cells[0].image, "m_cells[0]", VK_IMAGE_LAYOUT_GENERAL);
    m_passes.Track(m_cells[1].image, "m_cells[1]", VK_IMAGE_LAYOUT_GENERAL);
    m_passes.Track(m_statistics.buffer, "m_statistics");
    static_assert(vulkan_graphics::FRAMES_IN_FLIGHT == 2, "one readback per slot");
    m_passes.Track(m_readback[0].buffer, "m_readback[0]");
    m_passes.Track(m_readback[1].buffer, "m_readback[1]");
}
```

In `Update`, in place of the panel's call:

```cpp
    drawLifePanel(m_settings, m_latest, m_generation, m_declaredBarriers, m_explainNext);
```

In `Record`, under `const bool count = steps > 0;`, before the first command.
(`--frame-explain N` names a frame, counted from 0. The button asks for the next one.)

```cpp
    // Chapter 57: on the declared route the layer records each pass's barriers, and the typed calls step aside.
    const bool explain = m_recordedFrames++ == m_explainFrame || m_explainNext;
    m_explainNext = false;
    m_passes.Begin(commandBuffer, m_declaredBarriers, explain, "Life");
```

Under the call of `RecordDisplay`:

```cpp
    for (const std::string& line : m_passes.End()) { Log::info(line.c_str()); }   // Chapter 57
```

And in `Teardown`, under `m_sets            = {};`. What the next `Setup` makes can have the
same handles, and it must not get an old history:

```cpp
    m_passes.Clear();   // Chapter 57
```

**`Main.cpp`** gets the two flags. Under the field `particlePreset` of the settings:

```cpp
    std::string                       frameRoute = "hand";   // Chapter 57: hand or declared
    int                               frameExplain = -1;     // Chapter 57: the Record to explain, counted from 0
```

under the branch for `--particle-preset`:

```cpp
        else if (key == "--frame-route") { settings.frameRoute = value; }                       // Chapter 57
        else if (key == "--frame-explain") { settings.frameExplain = std::atoi(argv[i + 1]); }   // Chapter 57
```

above the check that begins with `if (!settings.uiWorkspaceValuesValid`:

```cpp
    if ((settings.frameRoute != "hand" && settings.frameRoute != "declared") || settings.frameExplain < -1)   // Chapter 57
    {
        Log::error(std::format("--frame-route must be hand or declared, not \"{}\"; --frame-explain is a frame or -1.",
                               settings.frameRoute).c_str());
        return 1;
    }
    if (settings.frameExplain >= 0 && settings.frameRoute != "declared")
    {
        Log::warning("--frame-explain explains the declared route only: add --frame-route declared.");
    }
```

and in place of the line that makes the `LifeDemo`. The middle line is the old one:

```cpp
    const bool declaredBarriers = settings.frameRoute == "declared";   // Chapter 57
    demoList.push_back(std::make_unique<demos::life::LifeDemo>());               // Chapter 20
    static_cast<demos::life::LifeDemo&>(*demoList.back()).SetFrameRoute(declaredBarriers, settings.frameExplain);
```

**`DeclaredFrameTests.cpp`**, in place of the line with the stage:

```cpp
#define PF_TEST_STAGE 1
```

### Checkpoint 4: two routes, the same barriers

These lines build the game and the test, and run the test. You need them after every step of
this page:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 '/t:SandboxGame;TutorialDeclaredFrameTests'
if ($LASTEXITCODE -ne 0) { throw 'The build failed.' }
& .\Build\Artifacts\Debug\TutorialDeclaredFrameTests\TutorialDeclaredFrameTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialDeclaredFrameTests failed.' }
```

Look for the case "Life, 1 step", and there for frame 2. (The test counts from 0.)

```text
frame 2: no pass declared, so no declared use is checked
frame 2: hand 8 calls; declared 8 calls: 0 from the layer, 8 typed
```

There are eight barriers by hand, the same eight on the other route, and none from the layer.

**And now checkpoint 1 once more.** Take **D** out again, the barrier with `HOST` in
`RecordReadback`. **Predict** what the test says, and run it.

<details>
<summary>Check your answer</summary>

It fails, on both routes. "the host reads `m_readback[0]`", it says, and what "copy
statistics" wrote there "was never made visible to the host". Its model of the queue has the
CPU in it. Nobody noticed this mistake at the beginning of the chapter. Now a program
notices it, and without a graphics card.

</details>

Put it back.

---

## 5. Life, declared

First every pass says what it does, and your barriers go on recording. Those are too many,
and that does no harm. Then your barriers step aside, a pair at a time. So if something goes
wrong, you know which step it was.

Build and run the test after each step. **Predict** its line for frame 2 of "Life, 1 step"
before you look: how many calls are from the layer, and how many are still typed?

<details>
<summary>The lines of all six steps</summary>

By hand it is always 8 calls in frame 2, and 9 in frame 0, which also seeds. On the declared route:

| After step | Frame 2 | Frame 0 |
| --- | --- | --- |
| 5a | 13 calls: 5 from the layer, 8 typed | 13: 4 and 9 |
| 5b | 12: 5 and 7 | 11: 4 and 7 |
| 5c | 10: 5 and 5 | 9: 4 and 5 |
| 5d | 8: 5 and 3 | 7: 4 and 3 |
| 5e | 8: 7 and 1 | 7: 6 and 1 |
| 5f | 7: 7 and 0 | 6: 6 and 0 |

After 5a the layer's five stand before the fill, before the step, before the copy, behind
the copy for the CPU, and before the display.

</details>

### 5a. Every pass says what it does

A pass speaks right above its first command, because there the layer records its barrier.
All of this is in `LifeDemo.cpp`. The seed writes the current image. In `RecordSeed`, above
the line that binds `m_seedPipeline`:

```cpp
    m_passes.Pass("seed", { { m_cells[m_current].image, uses::ComputeWrite } });   // Chapter 57
```

A step reads one image, writes the other, and counts with atomics. **Work it out:** with
four steps in a frame only the last one counts. A push constant tells the shader so. Do the
first three have to name the counters?

<details>
<summary>Check your answer</summary>

Yes, although nothing would go wrong on the graphics card without it. The first three never
touch the counters. But their shader *could*, and validation looks only at the shader. The
test does the same. If a pass says less than that, both report a mistake where there is
none. And a log that is never empty helps nobody.

</details>

> **Jump:** a pass names what its shader *can* touch, and not what one dispatch of it really
> does. Every buffer and image that the shader's code mentions counts, whatever an `if` or a
> push constant decides. This is its **static use**. Validation goes by it as well (Chapter
> 20, section 5).

In `RecordStep`, above the line that binds `m_stepPipeline`:

```cpp
    // Chapter 57: the step shader binds the statistics on every step; the push constant decides only whether
    // it counts, so every step declares them.
    m_passes.Pass("step", { { m_cells[m_current].image, uses::ComputeRead },
                            { m_cells[1 - m_current].image, uses::ComputeWrite },
                            { m_statistics.buffer, uses::ComputeReadWrite } });
```

To fill a buffer is to clear it. In `RecordClearStatistics`, at the top:

```cpp
    m_passes.Pass("clear statistics", { { m_statistics.buffer, uses::ClearWrite } });   // Chapter 57
```

The copy reads the counters, and writes this frame's readback buffer. In `RecordReadback`,
at the top:

```cpp
    m_passes.Pass("copy statistics", { { m_statistics.buffer, uses::CopyRead },   // Chapter 57
                                       { m_readback[frameIndex].buffer, uses::CopyWrite } });
```

Who reads that buffer next? The CPU, and no command will ever show that. So the buffer
*leaves*. Under `vkCmdCopyBuffer`:

```cpp
    m_passes.Leave("the host", { { m_readback[frameIndex].buffer, uses::HostRead } });   // Chapter 57
```

The display reads the cells. (That it also writes the scene's image comes in step 5e.) In
`RecordDisplay`, under the comment `// and the display pass overwrites every pixel.`:

```cpp
    m_passes.Pass("display", { { m_cells[m_current].image, uses::ComputeRead } });   // Chapter 57
```

### 5b. S and T

These two stand behind the seed and behind each step, for whoever comes next. Now the next
one asks for itself: the next step, or the display. So your calls record only when it is not
the layer's turn. In `RecordSeed`, in place of its barrier:

```cpp
    if (!m_passes.Declared()) { computeToComputeBarrier(commandBuffer); }   // the first step reads what this wrote
```

and in `RecordStep`:

```cpp
    if (!m_passes.Declared()) { computeToComputeBarrier(commandBuffer); }
```

### 5c. A and B, around the fill

In `RecordClearStatistics`, put the same `if` around the first call and around the second:

```cpp
    if (!m_passes.Declared())
    {
        memoryBarrier(commandBuffer,
                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_COPY_BIT,
                      VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    }
```

```cpp
    if (!m_passes.Declared())
    {
        memoryBarrier(commandBuffer,
                      VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                      VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    }
```

### 5d. C and D, around the copy

And in `RecordReadback`:

```cpp
    if (!m_passes.Declared())
    {
        memoryBarrier(commandBuffer,
                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
    }
```

```cpp
    if (!m_passes.Declared())
    {
        memoryBarrier(commandBuffer,
                      VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    }
```

### 5e. I and H, the scene's image

This image is the engine's. So in each frame you tell the layer what was done to it last:
the composite has read it (Chapter 8, section 4). In `Record`, under the line with
`m_passes.Begin`:

```cpp
    // Chapter 08's contract, stated: the scene image arrives last sampled by the composite.
    m_passes.Arrive("the composite", frame.targets.colorImage, "targets.colorImage",
                    uses::SampledByComposite);
```

**Work it out:** in the very first frame this is not true. The image is new, and its layout
is `UNDEFINED`. Why does the wrong announcement do no harm?

<details>
<summary>Check your answer</summary>

The display writes every pixel. Its use will say so, and then the barrier's old layout is
`UNDEFINED`, whatever the history says. A display that keeps a part of the old picture could
not do this.

</details>

That use joins the display's pass, and **I** steps aside. In `RecordDisplay`, in place of
the line from step 5a and of the call below it:

```cpp
    m_passes.Pass("display", { { m_cells[m_current].image, uses::ComputeRead },   // Chapter 57
                               { targets.colorImage, uses::ComputeOverwrite } });
```

```cpp
    if (!m_passes.Declared())
    {
        transitionImage(commandBuffer, targets.colorImage,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    }
```

Behind the dispatch the image leaves, to the composite. In place of `handBackSceneTarget`:

```cpp
    m_passes.Leave("the composite", { { targets.colorImage, uses::SampledByComposite } });   // Chapter 57
    if (!m_passes.Declared())
    {
        handBackSceneTarget(commandBuffer, targets, VK_IMAGE_LAYOUT_GENERAL,
                            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    }
```

### 5f. B0, the first of the frame

One is left. **B0** stands at the top of `Record`, where no pass of yours stands. **Work it
out:** between which uses does it stand, and which pass asks for them now?

<details>
<summary>Check your answer</summary>

The last frame's steps and display have read the cells, and this frame writes one of the two
images anew. So the first pass that writes a cell image asks: the first step, or the seed if
there is one. The layer has recorded that since step 5a, together with **B**.

</details>

In `Record`, in place of the call:

```cpp
    if (!m_passes.Declared()) { computeToComputeBarrier(commandBuffer); }
```

### Checkpoint 5: Life without a barrier of yours

The test ends with `PASS: toy, Life`, and on the declared route nothing is typed any more.

**Work it out:** by hand it is 8 calls in a frame, and the layer makes 7. In frame 0 it is 9
and 6. Which ones have gone?

<details>
<summary>Check your answer</summary>

**B0** is gone. Its work is done before the first step, in the same call as **B**'s.

In frame 0 nothing has been done to anything yet. So the fill waits for nothing, and the
seed does not either: no **A** and no **B0**. And the step waits for the seed and for the
fill together, so **S** and **B** have become one.

</details>

Now on the graphics card. Take Debug, because validation has to watch:

```powershell
& ./Build/Artifacts/Debug/SandboxGame/SandboxGame.exe --demo Life --frame-route declared --frame-explain 60
```

It must be silent. The log explains frame 60. This is the barrier before the step:

```text
[INFO] #2 before "step": 1 call
[INFO]   because: m_cells[1]: write after write, "step" (declared writable) (frame 58) COMPUTE_SHADER/SHADER_STORAGE_WRITE -> COMPUTE_SHADER/SHADER_STORAGE_WRITE
[INFO]   because: m_cells[1]: write after read, "display", "step" COMPUTE_SHADER/NONE -> COMPUTE_SHADER/SHADER_STORAGE_WRITE
[INFO]   because: m_statistics: read and write after write, "clear statistics" CLEAR/TRANSFER_WRITE -> COMPUTE_SHADER/SHADER_STORAGE_READ | SHADER_STORAGE_WRITE
[INFO]   memoryBarrier(commandBuffer,
                VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
```

**Work it out:** there are three reasons for this one call. Which two of your nine barriers
are in it?

<details>
<summary>Check your answer</summary>

**B** is the last reason: the fill, before the atomics. The other two are **B0**. A step
wrote this image two frames ago, and since then the display and the next step have read it.

</details>

The last line of the print says `4 passes, 2 hand-overs, 7 calls`. (In the panel **Declared
barriers** changes the route while the program runs, and **Explain one frame** prints the
next frame.)

**Is it the same picture?** Let both routes run for 300 frames, and compare the last one:

```powershell
& ./Build/Artifacts/Debug/SandboxGame/SandboxGame.exe --demo Life --frame-route hand --frames 300 --capture life-hand.bmp
& ./Build/Artifacts/Debug/SandboxGame/SandboxGame.exe --demo Life --frame-route declared --frames 300 --capture life-declared.bmp
(Get-FileHash life-hand.bmp).Hash -eq (Get-FileHash life-declared.bmp).Hash
```

`True` means that the two pictures are the same to the last bit.

<a id="ch57-host-reader"></a>

### Attempt CH57-host-reader: what the CPU leaves behind

Follow `m_readback[0]`. Frame 2 copies the counters into it, and leaves it to the CPU. The
CPU reads it at the beginning of frame 4, after this slot's fence. Then frame 4 copies into
it again.

1. Which barrier does the layer record in frame 2? The fence comes before the CPU reads, so
   why is it needed? And why must it stand in frame 2?
2. What does the copy of frame 4 wait for?
3. Suppose that in frame 4 a compute shader *reads* the buffer, in place of that copy. What
   does it wait for?

For each of them say what stands in the history at that moment, and which of the eight rules
answers. Then find the lines in `DeclaredFrame.cpp`.

**Acceptance:** your first barrier has the masks of **D**, which you typed in Chapter 20.
The other two answers fit frame 2 of the toy in checkpoint 3, "copy again" and "read
results". And each time you can say two things: what has put the older uses in order, and to
whom they were made visible.

**Transfer:** somebody saves memory and takes one readback buffer for both slots. What does
frame 3 do to the numbers of frame 2? Which barrier could prevent that? And what does the
layer do?

<details>
<summary>Hint 1: the last place for it</summary>

The CPU's read stands in no command buffer. So no later barrier can speak of it. Which
command buffer is the last one where a barrier for it can stand?

</details>

<details>
<summary>Hint 2: what the fence has done</summary>

It has waited until everything was over. It has made nothing visible. Now ask rule 1 for the
copy, which writes, and rule 2 for the shader, which reads. In the code follow `leftToHost`
and `fenced`.

</details>

<details>
<summary>Hint 3: the reason, in print</summary>

In frame 2 of the toy "read results" has one line with `because:`. Whose write does it wait
for, and from which frame?

</details>

<details>
<summary>Worked solution: one barrier for the CPU, none for the next copy, one for a shader</summary>

**1.** Rule 2: a read waits for the last write, and that is frame 2's own copy. So it is
`COPY` / `TRANSFER_WRITE` to `HOST` / `HOST_READ`. That is **D**. The fence sees to it that
the copy comes first. But it makes nothing visible. And after frame 2 no command buffer can
name this read, because it is not on the queue.

**2.** For nothing: rule 6. `Begin` has seen that the buffer went to the CPU two frames ago,
and that nobody has used it since. It forgets the readers and sets `fenced`. The copy is a
write. What it would have to wait for, the old copy and the CPU, was over before frame 4 was
submitted.

**3.** For the copy of frame 2. **D** has made that visible to the CPU, and to nobody else.
The layer never writes the CPU down as a reader, so on the graphics card nobody has waited
yet, and rule 2 says: wait. The barrier goes from `COPY` / `TRANSFER_WRITE` to the shader's
stage and read. It reaches back over two frames, because everything on the queue before it
counts.

**The transfer.** Frame 3 waits for the fence of the other slot. So its copy can land before
the CPU has read frame 2's numbers. No barrier prevents that, because the CPU does not wait
on the queue. In Debug the layer stops you with an assert. That is why there is one readback
buffer for each frame in flight.

</details>

### Two mistakes to try

Make each of them, predict, build, run the test, and put the line back. (The letters are
those of the table in section 11.)

**C6: nobody tells the CPU.** In `RecordReadback` delete the line with
`m_passes.Leave("the host"`. What does the test say, and what does validation say on the
declared route?

<details>
<summary>Check your answer</summary>

The test fails with the words of checkpoint 4. Validation says nothing. It is the mistake
from the beginning of the chapter, made in the new way.

</details>

**C2: only the last step names the counters.** In `RecordStep` put the three uses into an array,
`const PassUse stepUses[]`, and hand only a part of it to `Pass`:
`std::span(stepUses, countStatistics ? 3u : 2u)`. Look at four steps in a frame.

<details>
<summary>Check your answer</summary>

"Life, 4 steps" fails: the pass `declares no use of m_statistics`. Validation complains as
well, if you set **Steps per frame** to 4: a read after the clear, at a `vkCmdDispatch`. And
yet nothing goes wrong on the graphics card, because the first three steps never get to the
atomics. Both go by what the shader *can* touch.

</details>

---

# Part 3 — Particles, and the first rule breaks (sections 6–8)

In Life there is one kind of reader for each thing that is written. What the particles'
compute passes write is read by an indirect draw, by a vertex shader, and by a copy.

## 6. Particles, ready to declare

The demo needs the same four things as Life in section 4. **Work it out:** what has to be
tracked? The rule is still: what a command of the frame writes, and what is not somebody
else's. Go through this list: the particles, the dead list, the alive lists (one buffer),
the counters, the indirect arguments, two readback buffers, the sort's items, the ramp, the
flipbook's atlas, the uniform buffers for the camera and the wind, the scene's color and
depth, the sky.

<details>
<summary>Check your answer</summary>

Everything from the particles to the ramp. The ramp belongs to them because a frame copies a
new table into it when a curve has changed.

Not the atlas: only `Setup` writes it. Not the uniform buffers: the CPU writes them before
the submit, and the submit itself makes that visible. The scene's images are the engine's,
and section 10 will announce them. The sky does write in this frame, but it brings its own
barriers along.

</details>

**`ParticlesDemo.h`.** Under `#include "PillowFort/Scene/Transform.h"`:

```cpp
#include "PillowFort/VulkanGraphics/DeclaredFrame.h"   // Chapter 57
```

under the declaration of `Frame`:

```cpp
    // Chapter 57: record the barriers from what each pass declares, instead of the calls typed by hand,
    // and log the derived barriers of one frame (the explainFrame-th Record, counted from 0; -1 for none).
    void SetFrameRoute(bool declared, int explainFrame) { m_declaredBarriers = declared; m_explainFrame = explainFrame; }
    // Called at the end of Setup. Public because the supplied test calls it on its own fake handles, and MSVC gives a
    // private member another link name in a file that includes this header with private made public.
    void TrackResources();
```

and at the end of the class, under `OrderCheck m_orderCheck;`:

```cpp
    // Chapter 57: the frame, declared.
    vulkan_graphics::DeclaredFrame m_passes;
    bool                           m_declaredBarriers = false;   // the panel's checkbox; hand by default
    bool                           m_explainNext      = false;   // the panel's button
    int                            m_explainFrame     = -1;      // --frame-explain
    int                            m_recordedFrames   = 0;
```

**`ParticleRamp.h`.** Others have to be able to name its image. Under the line with `Set() const`:

```cpp
    VkImage               Image() const { return m_ramp.image; }   // Chapter 57: named to the passes
```

**`ParticlesDemo.cpp`.** First the panel. In place of the last line of `drawParticlePanel`'s
parameters:

```cpp
                              bool& checkOrder, const std::string& orderVerdict,
                              bool& declaredBarriers, bool& explainNext)
```

behind the group **Pool**, whose last two lines are the first two here:

```cpp
            reset |= ImGui::Button("Reset");
        }

        ImGui::SeparatorText("Barriers (Chapter 57)");
        pf::debug_panels::checkbox("Declared barriers", &declaredBarriers);
        ImGui::BeginDisabled(!declaredBarriers);
        explainNext |= ImGui::Button("Explain one frame");
        ImGui::EndDisabled();
```

and in `Update`, in place of the last line of the panel's call:

```cpp
                                          m_sortCount, m_orderCheck.requested, m_orderCheck.verdict,
                                          m_declaredBarriers, m_explainNext);
```

At the end of `Setup`, under `m_timestampsPending.fill(false);`:

```cpp
    TrackResources();   // Chapter 57
```

The list, above `ParticlesDemo::CreateBuffers`:

```cpp
// Chapter 57 section 6. Every buffer and image a command of the frame writes, but the sky's, whose barriers the Sky
// types itself. Setup's own barriers made each ready for its first reader; tracking promises that, and starts each
// history empty.
void ParticlesDemo::TrackResources()
{
    m_passes.Track(m_particles.buffer, "m_particles");
    m_passes.Track(m_deadList.buffer, "m_deadList");
    m_passes.Track(m_aliveLists.buffer, "m_aliveLists");   // both lists: one buffer
    m_passes.Track(m_counters.buffer, "m_counters");
    m_passes.Track(m_indirect.buffer, "m_indirect");
    static_assert(vulkan_graphics::FRAMES_IN_FLIGHT == 2, "one readback per slot");
    m_passes.Track(m_readback[0].buffer, "m_readback[0]");
    m_passes.Track(m_readback[1].buffer, "m_readback[1]");
    m_passes.Track(m_sort.Items(), "the sort's items");
    // Named as ParticleRamp's own code names it: its copy's barriers are the ones Explain prints.
    m_passes.Track(m_ramp.Image(), "m_ramp.image", VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}
```

In `Record`, under the line with `WriteWindSources`. There the CPU has done its work, and no
command has been recorded yet:

```cpp
    // Chapter 57: on the declared route the layer records each pass's barriers, and the typed calls step aside.
    const bool explain = m_recordedFrames++ == m_explainFrame || m_explainNext;
    m_explainNext = false;
    m_passes.Begin(commandBuffer, m_declaredBarriers, explain, "Particles");
```

One thing is new. If the ramp's table cannot be written, `Record` returns in the middle of
the frame. Then `End` has to be called as well, or the layer would believe that the frame
goes on. In place of the line with `m_ramp.Stage`:

```cpp
        if (auto result = m_ramp.Stage(frameIndex, m_bake.table); !result)
        {
            m_passes.End();   // Chapter 57: the layer must not stay on the declared route outside a frame
            return result;
        }
```

Under `handBackSceneTarget(commandBuffer, frame.targets);`, the last command of the frame:

```cpp
    for (const std::string& line : m_passes.End()) { Log::info(line.c_str()); }   // Chapter 57
```

And in `Teardown`, under `m_sky.Shutdown();`:

```cpp
    m_passes.Clear();   // Chapter 57
```

**`Main.cpp`**, above the line with `SetSoftDistance`:

```cpp
    static_cast<demos::particles::ParticlesDemo&>(*demoList.back()).SetFrameRoute(declaredBarriers, settings.frameExplain);
```

**`DeclaredFrameTests.cpp`**, in place of the line with the stage:

```cpp
#define PF_TEST_STAGE 2
```

### Checkpoint 6: twelve and twelve

Build, and run the test as in checkpoint 4. In frame 2 of "Particles, default fountain" it says:

```text
frame 2: no pass declared, so no declared use is checked
frame 2: hand 12 calls; declared 12 calls: 0 from the layer, 10 typed, 2 the engine's
```

Two of the twelve are the engine's. They stand in `beginScenePass`, for the scene's color
and depth, and they stay there on both routes. (With 4x MSAA there are four.)

---

## 7. Particles, declared, and the first rule breaks

It goes as in section 5: first every pass says what it does, and then your barriers step
aside. This section does the compute passes, the copy for the CPU, and the buffers of the
draw. The rest waits for sections 9 and 10. And with the last step the test will fail.
Again, **predict** the line for frame 2 before each run.

<details>
<summary>The lines of all three steps</summary>

By hand it is always 12, with the engine's two. On the declared route, the engine's two included:

| After step | Frame 2 | Frame 0 |
| --- | --- | --- |
| 7a | 18 calls: 6 from the layer, 10 typed | 17: 5 and 10 |
| 7b | 13: 6 and 5 | 12: 5 and 5 |
| 7c | 12: 6 and 4 | 11: 5 and 4 |

After 7a the layer's six stand before begin, emit, simulate, end and the draw, and behind
the copy for the CPU. Before the copy there is none.

</details>

### 7a. Every pass says what it does

**Write** the first five yourself, "reset", "begin", "emit", "simulate" and "end". (The test
knows them by these names.) Each stands in `RecordStep`, right above the line that binds its
pipeline. What does its shader read, and what does it write? You wrote these shaders in
Chapter 21. And what does a `vkCmdDispatchIndirect` read besides?

<details>
<summary>The five passes</summary>

```cpp
        m_passes.Pass("reset", { { m_counters.buffer, uses::ComputeWrite },   // Chapter 57
                                 { m_deadList.buffer, uses::ComputeWrite } });
```

```cpp
    m_passes.Pass("begin", { { m_counters.buffer, uses::ComputeReadWrite },   // Chapter 57
                             { m_indirect.buffer, uses::ComputeWrite } });
```

```cpp
    m_passes.Pass("emit", { { m_indirect.buffer, uses::IndirectRead },   // Chapter 57
                            { m_counters.buffer, uses::ComputeReadWrite },
                            { m_deadList.buffer, uses::ComputeRead },
                            { m_particles.buffer, uses::ComputeWrite },
                            { m_aliveLists.buffer, uses::ComputeWrite } });
```

```cpp
    m_passes.Pass("simulate", { { m_indirect.buffer, uses::IndirectRead },   // Chapter 57
                                { m_counters.buffer, uses::ComputeReadWrite },
                                { m_deadList.buffer, uses::ComputeWrite },
                                { m_particles.buffer, uses::ComputeReadWrite },
                                { m_aliveLists.buffer, uses::ComputeReadWrite } });
```

```cpp
    m_passes.Pass("end", { { m_counters.buffer, uses::ComputeRead },   // Chapter 57
                           { m_indirect.buffer, uses::ComputeWrite } });
```

An indirect dispatch reads its size from `m_indirect`, before the shader starts. That is a
use of its own, `IndirectRead`. The counters are changed with atomics, so they are read and
written. "end" only looks at them.

</details>

The rest is as in Life. The counters are copied out, and leave to the CPU. In
`RecordCompute`, under the comment that begins with `// 7. Chapter 20 section 9`:

```cpp
    m_passes.Pass("copies out", { { m_counters.buffer, uses::CopyRead },   // Chapter 57
                                 { m_readback[frameIndex].buffer, uses::CopyWrite } });
```

and above the last barrier, the one with `HOST`:

```cpp
    m_passes.Leave("the host", { { m_readback[frameIndex].buffer, uses::HostRead } });   // Chapter 57
```

The draw reads three buffers. In `RecordParticles`, above the comment
`// The scene pass left color in`:

```cpp
    // Chapter 57: what the draw reads; the images join them in section 10.
    m_passes.Pass("particles", { { m_indirect.buffer, uses::IndirectRead },
                                { m_particles.buffer, uses::VertexStorageRead },
                                { m_aliveLists.buffer, uses::VertexStorageRead } });
```

### 7b. Six barriers step aside

They all get the same `if`. Five stand in `RecordStep`. From top to bottom: **A**,

```cpp
    if (!m_passes.Declared())
    {
        memoryBarrier(commandBuffer,
                      VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT
                          | VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                      VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                      VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    }
```

**R**, behind reset,

```cpp
        if (!m_passes.Declared()) { computeToComputeBarrier(commandBuffer); }
```

**B**, behind begin,

```cpp
    if (!m_passes.Declared())
    {
        memoryBarrier(commandBuffer,
                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                      VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT
                          | VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    }
```

the one behind emit,

```cpp
    if (!m_passes.Declared()) { computeToComputeBarrier(commandBuffer); }
```

and the one behind simulate:

```cpp
    if (!m_passes.Declared()) { computeToComputeBarrier(commandBuffer); }
```

The sixth is **H**, for the CPU, at the end of `RecordCompute`:

```cpp
    if (!m_passes.Declared())
    {
        memoryBarrier(commandBuffer,
                      VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    }
```

### 7c. E, the end of a step

**E** hands on what the compute passes have made: the arguments and the particles to the
draw, and the counters to the copy. The draw asks for its part now, and so does the copy. So
**E** can go as well. It is the last barrier in `RecordStep`:

```cpp
    if (!m_passes.Declared())
    {
        memoryBarrier(commandBuffer,
                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT
                          | VK_PIPELINE_STAGE_2_COPY_BIT,
                      VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT
                          | VK_ACCESS_2_TRANSFER_READ_BIT);
    }
```

### Checkpoint 7: it fails

Build, and run the test. It fails, and so the script throws at its last line. This is the
first complaint:

```text
FAIL: Particles, default fountain (declared): frame 0, command 7: READ-AFTER-WRITE: "copies out" (command 7) reads m_counters at COPY/TRANSFER_READ; "simulate" (command 4) wrote it
```

There are ten of them, and all ten are this one, once for each frame of the particles on the
declared route. For frame 2 of the fountain the test also shows what stands before "end" and
before the copy:

```text
   gap before vkCmdDispatch
      hand:     memoryBarrier(COMPUTE_SHADER/SHADER_STORAGE_WRITE -> COMPUTE_SHADER/SHADER_STORAGE_READ|SHADER_STORAGE_WRITE)
      declared: memoryBarrier(DRAW_INDIRECT|COMPUTE_SHADER/SHADER_STORAGE_WRITE -> COMPUTE_SHADER/SHADER_STORAGE_READ|SHADER_STORAGE_WRITE) [layer]
   gap before vkCmdCopyBuffer(m_counters -> m_readback[0])
      hand:     memoryBarrier(COMPUTE_SHADER/SHADER_STORAGE_WRITE -> DRAW_INDIRECT|VERTEX_SHADER|COPY/INDIRECT_COMMAND_READ|TRANSFER_READ|SHADER_STORAGE_READ)
```

**Work it out:** who has written the counters last, and who has read them since? What has
the layer remembered about that? And why does the copy get nothing?

<details>
<summary>Check your answer</summary>

Simulate has written them, with its atomics. Then "end" has read them, in a compute shader.
So before "end" the layer recorded a barrier from compute to compute, and remembered:
somebody has waited. Then the copy comes. Somebody has waited, says rule 2, so there is
nothing to do. (The title of this section calls it the first rule. It is rule 2, as you wrote it
in section 3.)

But that barrier made the write visible to *compute shaders*, and to nobody else. It did not
even make the copy wait, because `COPY` does not stand in its second half. The copy is
another **kind** of reader. By hand **E** took care of it.

</details>

This is a real race. The copy can read counts that are not finished. Validation reports it
as well, `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdCopyBuffer`. (It means what "begin" has
written into the counters. Simulate's atomics are reads to it.) If you want to see it, start
the fountain with `--frame-route declared`, and leave the sort off. The sort has not said
anything yet. So until section 9 the layer does not know that it writes the alive lists.

---

## 8. Made visible to whom

A barrier makes a write visible to the stages and accesses in its second half, and to nobody
else. One bool cannot say to *whom*. **Work it out:** what would you remember in its place?
And when may a read go ahead without waiting?

<details>
<summary>Check your answer</summary>

A list of uses: all those that the write has been made visible to. This is its **visible
set**. A read may go ahead if *one* of them has all of its stages and all of its accesses.
Otherwise it waits, and then joins the list. After a new write the list is empty.

</details>

One member changes in **`DeclaredFrame.h`**. In `Resource`, in place of the six lines from
the comment `// The last write, and whether` to `waited`:

```cpp
        // The last write, and the uses it has been made visible to.
        bool                     written    = false;
        ResourceUse              write{};
        const char*              writer     = "";
        uint64_t                 writeFrame = 0;
        std::vector<ResourceUse> visibleTo;
```

All the rest is in **`DeclaredFrame.cpp`**. When an image arrives after a read, its owner
has made it ready for that read. The layer knows no more than that. In `Arrive`, in place of
the comment line in the `else`:

```cpp
        // Whatever wrote it last was made visible to this read, and to nothing else we know of.
        arrived.visibleTo  = { lastUse };
```

In `Record`, in place of the second line of the comment above rules 1 and 2:

```cpp
        // A read waits for the last write unless that write was already made visible to its kind of reader.
```

Now rule 2 itself, in place of the branch that begins with
`else if (reads && resource.written && !resource.waited)`. (The last part is for an image that
arrived after a read, and is now read in another way. No write is known, so it waits for that read.)

```cpp
        else if (reads && (resource.written || !resource.visibleTo.empty()))
        {
            const bool covered = std::ranges::any_of(resource.visibleTo, [&](const ResourceUse& seen) {
                return (use.stage & ~seen.stage) == 0 && (readAccess(use.access) & ~seen.access) == 0;
            });
            if (!covered && resource.written) { add(barrierBetween(resource.write, use), "read after write", writer()); }
            // An image that arrived after a read: its write was made visible to that read only.
            else if (!covered)
            {
                add({ resource.readStages, VK_ACCESS_2_NONE, use.stage, use.access }, "read after an arrived read",
                    readersNamed());
            }
        }
```

And what is remembered. After a write nobody has seen it yet. In place of
`resource.waited     = false;`:

```cpp
            resource.visibleTo.clear();
```

A change of layout has been seen by the use that asked for it. In place of
`resource.waited     = true;`:

```cpp
            resource.visibleTo  = { use };
```

And a read that has waited joins the set. In place of `if (any) { resource.waited = true; }`:

```cpp
            if (any) { resource.visibleTo.push_back(use); }
```

`covered` looks at one use after the other, and never adds two of them together. So now and
then there is a barrier too many. There is never one too few.

### Checkpoint 8: it passes

Build, and run the test. It ends with `PASS: toy, Life, Particles`. In frame 2 of the
fountain there are 13 calls on the declared route, 7 of them from the layer. By hand it is
twelve. **Work it out**, with the list of all gaps that the test prints for this frame:

1. Which of your barriers has become two?
2. **A** waits for four stages. The layer's barrier before "begin" names only three of them.
   Which one is missing, and where is it now?
3. The barrier before "end" waits for `DRAW_INDIRECT` as well. Yours never did. Who has read
   what there?

<details>
<summary>Check your answer</summary>

1. **E**. One half of it stands before the copies now, and the other half before the draw,
   after the scene pass. Each reader has asked for its own.
2. `VERTEX_SHADER`. The last frame's draw read the particles and the alive list there.
   "begin" touches neither. The first pass that writes them is "emit", and so it is "emit"
   that waits.
3. The dispatches of emit and simulate have read their sizes from `m_indirect`, and "end"
   writes into the same buffer. It writes other numbers there, the draw's. But the layer
   sees only whole buffers.

</details>

<a id="ch57-new-reader"></a>

### Attempt CH57-new-reader: who has seen this write?

Follow one write: simulate's atomics on `m_counters`, in the last step of a frame. Three
uses come after it. "end" reads the counters in a compute shader. "copies out" reads them
with a copy. And the next frame's "begin" reads and writes them.

For each of the three, write down the visible set before it and after it, and what the layer
records for it. What would section 3's bool have answered? Then say in one sentence why the
copy needs a barrier for a write that a compute shader has already waited for.

**Acceptance:** your barriers for the first two are those that the test shows before "end"
and before the copy, in frame 2 of the fountain. (Before "end" there is a second reason in
the same call.) And you can name the one of the three for which the bool gave another
answer.

**Transfer:** when the draw has had its barrier, the visible set of the particles holds
`VertexStorageRead`. Now a second draw in the same frame reads the particles in its vertex
shader, and a third one in a fragment shader. Which of them needs a barrier? What would the
bool have said?

<details>
<summary>Hint 1: the second half of a barrier</summary>

It names the stages that wait, and the accesses to which the write is made visible. For
"end" these are `COMPUTE_SHADER` and `SHADER_STORAGE_READ`. At which stage does a copy run,
and with which access does it read?

</details>

<details>
<summary>Hint 2: a write does not ask</summary>

Rule 1 waits for the last write and for all reads since, whoever has seen what. And
afterwards nobody has seen the new write.

</details>

<details>
<summary>Hint 3: what the bool knew</summary>

The barrier before "end" sets it. Then the copy asks "has somebody waited?", and gets the
answer yes. Checkpoint 7 showed what came of it.

</details>

<details>
<summary>Worked solution: "end", the copy, and the next frame</summary>

**"end".** The set is empty, so it waits: `COMPUTE_SHADER` / `SHADER_STORAGE_WRITE` to
`COMPUTE_SHADER` / `SHADER_STORAGE_READ`. In the same call it also waits for `m_indirect`,
which it is about to write. Then the set is `{ ComputeRead }`. The bool said the same.

**The copy.** The only use in the set has neither `COPY` nor `TRANSFER_READ`. So the copy
waits as well, and the set becomes `{ ComputeRead, CopyRead }`. The bool gave it nothing.
The sentence: *a barrier makes a write visible to its own second half, and a copy is not in
the second half of a barrier for compute shaders.*

**The next frame's "begin".** It writes. So it waits for the atomics, and for the two reads,
of "end" and of the copy. Then the set is empty again. A write asks neither the bool nor the
set.

**The transfer.** The second draw needs nothing: its stage and its access are in the set.
The third one waits, because `FRAGMENT_SHADER` stands in no use of the set. The bool would
have given it nothing.

</details>

### One more mistake to try

**C1: an atomic called a read.** In Life's `RecordStep` change the use of the counters from
`uses::ComputeReadWrite` to `uses::ComputeRead`. Who notices, the test or validation?

<details>
<summary>Check your answer</summary>

Only the test: `m_statistics is written as SHADER_STORAGE_WRITE, declared as NONE`. And its
model finds a copy that reads what the step has written, and does not wait for it. For the
layer the last one to write is the fill now. So the copy waits for the fill, and on the
graphics card there is a race.

Validation takes an atomic for a read itself (Chapter 20, section 5). So it agrees with the mistake.

</details>

Put it back.

---

# Part 4 — The whole frame (sections 9–11)

Some of your barriers still record on the declared route: those of the sort and of Check
order, those of the draw, and the two of the ramp when a curve has changed.

## 9. The sort and Check order

Chapter 55's sort is one shader with four buffers: the particles, the alive lists, the
counters and the items. A number in the push constants says which of five things a dispatch
does. The first, KEYS, writes only the items. The last, WRITE_BACK, writes the alive list.
**Work it out:** what does each of its dispatches have to say?

<details>
<summary>Check your answer</summary>

They all say the same: they read the particles and the counters, and they read and write the
lists and the items. What counts is what the shader *can* touch, whatever the number says
(the box in step 5a).

</details>

So one declaration does for every dispatch. It goes into the lambda through which all of them go.

**`ParticleSort.h`.** Under the include of `InitializationResult.h`:

```cpp
#include "PillowFort/VulkanGraphics/DeclaredFrame.h"   // Chapter 57
```

`Record` gets the layer as its last parameter. In place of the last line of its declaration:

```cpp
                                  const glm::vec3& cameraPosition, const glm::vec3& cameraForward,
                                  vulkan_graphics::DeclaredFrame& passes);   // Chapter 57
```

Until now `Initialize` wrote three borrowed buffers into the set, and forgot them. But a
pass has to name them. Under `m_items`:

```cpp
    // Chapter 57: the three borrowed buffers, kept so the passes can name them.
    VkBuffer              m_particles  = VK_NULL_HANDLE;
    VkBuffer              m_aliveLists = VK_NULL_HANDLE;
    VkBuffer              m_counters   = VK_NULL_HANDLE;
```

**`ParticleSort.cpp`.** Under `#include <bit>`:

```cpp
#include <iterator>
```

In `Initialize`, in place of the two lines that store `context` and `capacity`:

```cpp
    m_vulkan     = context;
    m_capacity   = capacity;
    m_particles  = particles;    // Chapter 57
    m_aliveLists = aliveLists;
    m_counters   = counters;
```

In `Record`, in place of the last line of its parameters:

```cpp
                              const glm::vec3& cameraPosition, const glm::vec3& cameraForward,
                              DeclaredFrame& passes)
```

At the top of the lambda `dispatch`. The test knows these five names, so type them as they are:

```cpp
        // Chapter 57: the one shader binds all four buffers in every pass, whatever the pass word says,
        // so every dispatch declares all four.
        static constexpr const char* names[] = { "sort: keys", "sort: block sort", "sort: global step",
                                                 "sort: block merge", "sort: write back" };
        passes.Pass(pass < std::size(names) ? names[pass] : "sort",
                    { { m_particles, uses::ComputeRead }, { m_aliveLists, uses::ComputeReadWrite },
                      { m_counters, uses::ComputeRead }, { m_items.buffer, uses::ComputeReadWrite } });
```

and in place of the barrier at its end, which is **S**:

```cpp
        if (!passes.Declared()) { computeToComputeBarrier(commandBuffer); }
```

**Check order** makes its buffer when you press the button, and destroys it when it has read
it. So the buffer is tracked only as long as it is there. The next one may get the same
number.

**`ParticlesDemo.cpp`.** Under `#include <format>`:

```cpp
#include <iterator>
#include <span>
```

In `RecordStep`, in place of the second line of the call of `m_sort.Record`:

```cpp
                                        m_cameraTransform.translation, m_cameraTransform.Forward(), m_passes);
```

In `Record`, under the line that sets `m_orderCheck.armed`:

```cpp
        if (m_orderCheck.armed) { m_passes.Track(m_orderCheck.buffer.buffer, "Check order's buffer"); }   // Chapter 57
```

In `ReadOrderCheck` the buffer is destroyed at two places. Above the first, in the branch
for a failed readback:

```cpp
        m_passes.Forget(check.buffer.buffer);   // Chapter 57: a later buffer may get this handle
```

and above the second:

```cpp
    m_passes.Forget(check.buffer.buffer);   // Chapter 57
```

The copy of the list before the sort is a pass, and **K1** and **K2** around it step aside.
In `RecordStep`, inside of `if (m_orderCheck.armed)`, in place of the first barrier:

```cpp
                m_passes.Pass("list before the sort", { { m_aliveLists.buffer, uses::CopyRead },   // Chapter 57
                                                        { m_orderCheck.buffer.buffer, uses::CopyWrite } });
                if (!m_passes.Declared())
                {
                    memoryBarrier(commandBuffer,
                                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
                }
```

and in place of the second:

```cpp
                if (!m_passes.Declared())
                {
                    memoryBarrier(commandBuffer,
                                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_NONE,
                                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
                }
```

The other three copies join "copies out", but only in a frame with a check. So the uses
stand in an array now, and the pass gets as many of them as it needs. In `RecordCompute`, in
place of the pass from step 7a:

```cpp
    // Chapter 57: Check order's three copies join the counters' when this frame records them.
    const bool armed = m_orderCheck.armed;
    const PassUse copyUses[] = {
        { m_counters.buffer, uses::CopyRead }, { m_readback[frameIndex].buffer, uses::CopyWrite },
        { m_sort.Items(), uses::CopyRead }, { m_aliveLists.buffer, uses::CopyRead },
        { m_orderCheck.buffer.buffer, uses::CopyWrite } };
    m_passes.Pass("copies out", std::span(copyUses, armed ? std::size(copyUses) : size_t{ 2 }));
```

(`armed` is a copy, because the block below clears the flag.) That block begins with it now.
The first line here is there already, and the last one takes the place of its `if`:

```cpp
    // to copies, and the barrier below makes these copies visible to the host, as the counters' copy.
    // (By hand; on the declared route the layer derives those barriers from the passes.)
    if (armed)
```

And in place of the `Leave` from step 7a:

```cpp
    const PassUse hostUses[] = { { m_readback[frameIndex].buffer, uses::HostRead },   // Chapter 57
                                 { m_orderCheck.buffer.buffer, uses::HostRead } };
    m_passes.Leave("the host", std::span(hostUses, armed ? std::size(hostUses) : size_t{ 1 }));
```

**Three comments** speak of barriers that you record only by hand now. In `ParticleSort.h`,
the last line above `Record`:

```cpp
    // more and held to the capacity here. By hand, a barrier follows every dispatch; on the declared route the layer
    // derives them from the passes. Returns that padded size.
```

in `ParticleSort.cpp`, the line above the lambda:

```cpp
    // Each dispatch reads what the one before it wrote, so by hand a barrier follows every one; on the declared
    // route the layer derives them from the passes.
```

and in `ParticlesDemo.cpp`, in `RecordStep`, the last comment line above the sort:

```cpp
    // so nothing stands between them, and the end barrier below covers the sort's write-back for the draw (by
    // hand; on the declared route the layer derives these barriers from the passes).
```

**`DeclaredFrameTests.cpp`**, in place of the line with the stage:

```cpp
#define PF_TEST_STAGE 3
```

### Checkpoint 9: where the sort's barriers have gone

Build, and run the test. The first case with the sort has a list that is padded to 1,024
places (*n* in Chapter 55). It says:

```text
==== Particles, sort on, n 1,024
frame 0: hand 15 calls; declared 15 calls: 9 from the layer, 4 typed, 2 the engine's
frame 1: hand 15 calls; declared 16 calls: 10 from the layer, 4 typed, 2 the engine's
frame 2: hand 15 calls; declared 16 calls: 10 from the layer, 4 typed, 2 the engine's
```

The four that are still typed belong to the draw. None is the sort's. From KEYS to the copy
of the counters frame 2 looks like this:

```text
   gap before vkCmdDispatch
      declared: memoryBarrier(COMPUTE_SHADER/SHADER_STORAGE_WRITE -> COMPUTE_SHADER/SHADER_STORAGE_READ|SHADER_STORAGE_WRITE) [layer]
   gap before vkCmdDispatch
      hand:     memoryBarrier(COMPUTE_SHADER/SHADER_STORAGE_WRITE -> COMPUTE_SHADER/SHADER_STORAGE_READ|SHADER_STORAGE_WRITE)
      declared: memoryBarrier(COMPUTE_SHADER/SHADER_STORAGE_WRITE -> COMPUTE_SHADER/SHADER_STORAGE_READ|SHADER_STORAGE_WRITE) [layer]
   gap before vkCmdDispatch
      hand:     memoryBarrier(COMPUTE_SHADER/SHADER_STORAGE_WRITE -> COMPUTE_SHADER/SHADER_STORAGE_READ|SHADER_STORAGE_WRITE)
      declared: memoryBarrier(COMPUTE_SHADER/SHADER_STORAGE_WRITE -> COMPUTE_SHADER/SHADER_STORAGE_READ|SHADER_STORAGE_WRITE) [layer]
   gap before vkCmdCopyBuffer(m_counters -> m_readback[0])
      hand:     memoryBarrier(COMPUTE_SHADER/SHADER_STORAGE_WRITE -> COMPUTE_SHADER/SHADER_STORAGE_READ|SHADER_STORAGE_WRITE)
      hand:     memoryBarrier(COMPUTE_SHADER/SHADER_STORAGE_WRITE -> DRAW_INDIRECT|VERTEX_SHADER|COPY/INDIRECT_COMMAND_READ|TRANSFER_READ|SHADER_STORAGE_READ)
      declared: memoryBarrier(COMPUTE_SHADER/SHADER_STORAGE_WRITE -> COPY/TRANSFER_READ) [layer]
```

**Work it out:** before KEYS the layer has a barrier, and by hand there is none. Before the
copy there are two by hand, and only one from the layer. Why?

<details>
<summary>Check your answer</summary>

By hand the barrier behind simulate covers every buffer, and so it did for KEYS as well. The
layer made that one for "end", and it counts only for what "end" uses (rule 5). So KEYS asks
for its own.

Behind the last dispatch you typed **S**, as behind all of them, and then **E**. The layer
waits until somebody asks. What the sort has written is read by the draw, much later. The
copy asks only for the counters.

</details>

The test ends with `PASS: toy, Life, Particles, sort`.

<details>
<summary>A frame with a check, and a reason that you never typed</summary>

In the frame of a check it is 17 calls on both routes. One of the layer's reasons is new.
The copy before the sort and the copies behind it write into the same buffer, at different
places. The layer sees only whole buffers. So the later copies wait for the first one,
although they need not.

</details>

### And another mistake

**C4: each dispatch of the sort says only what its number does.** That looks more exact. In
`ParticleSort.cpp`, in place of the two lines with the four uses:

```cpp
                    pass == PARTICLE_SORT_PASS_KEYS
                        ? std::initializer_list<vulkan_graphics::PassUse>{ { m_particles, uses::ComputeRead }, { m_aliveLists, uses::ComputeRead },
                                                                          { m_counters, uses::ComputeRead }, { m_items.buffer, uses::ComputeWrite } }
                        : pass == PARTICLE_SORT_PASS_WRITE_BACK
                        ? std::initializer_list<vulkan_graphics::PassUse>{ { m_aliveLists, uses::ComputeWrite }, { m_counters, uses::ComputeRead },
                                                                          { m_items.buffer, uses::ComputeRead } }
                        : std::initializer_list<vulkan_graphics::PassUse>{ { m_items.buffer, uses::ComputeReadWrite } });   // CONTROL C4
```

What does the test say? And what does validation say on the declared route? Start with
`--demo Particles --particle-preset smoke --frame-route declared`, and look before you press
**Check order**, and after it.

<details>
<summary>Check your answer</summary>

The test fails at every pass of the sort. At KEYS: `m_aliveLists is written as
SHADER_STORAGE_WRITE, declared as NONE`. At the others: `declares no use of m_particles`.

Validation is silent at first. After **Check order** it reports a write after a read, at the
`vkCmdDispatch` of KEYS. Its shader could write the lists, and the copy before the sort has
just read them. But KEYS writes only the items, so nothing goes wrong.

</details>

Put the two lines back.

---

## 10. The draw, the engine's images, the ramp

The draw blends into the scene's color and tests against its depth. Both images are the
engine's. So they are announced, as in Life, but at another place: behind the scene pass,
with what that pass has done to them. In `Record`, under `endScenePass(commandBuffer);`:

```cpp
    // Chapter 57: the scene pass is another owner's; the images arrive as it left them.
    m_passes.Arrive("the scene pass", frame.targets.colorImage, "targets.colorImage", uses::SceneColorWrite);
    m_passes.Arrive("the scene pass", frame.targets.depthImage, "targets.depthImage", uses::SceneDepthWrite,
                    VK_IMAGE_ASPECT_DEPTH_BIT);
```

**Work it out:** which uses does the draw have, at most? You have declared three buffers.
Which images does it read or write, and which of them only with one look? (Chapter 21,
sections 5 and 9, and Chapter 54.)

<details>
<summary>Check your answer</summary>

It reads and writes the color, because it blends. It reads the depth twice: for the depth
test, and in the fragment shader for the soft particles. And with the look "Curves" its
vertex shader reads the ramp. (Its fragment shader reads the flipbook's atlas as well. But no
command of a frame writes that.)

</details>

In `RecordParticles`, in place of the pass from step 7a. The ramp comes last, so that the
count can leave it out:

```cpp
    // Chapter 57: the draw's uses of the resources a command of the frame writes. The ramp is read only by the curves
    // look; the flipbook atlas it also samples is written only by Setup's bake, so it is not tracked.
    const bool curvesLook = m_settings.lookKind == LOOK_CURVES;
    const PassUse drawUses[] = {
        { m_indirect.buffer, uses::IndirectRead }, { m_particles.buffer, uses::VertexStorageRead },
        { m_aliveLists.buffer, uses::VertexStorageRead }, { targets.colorImage, uses::ColorBlend },
        { targets.depthImage, uses::DepthTestAndSample }, { m_ramp.Image(), uses::VertexSampled } };
    m_passes.Pass("particles", std::span(drawUses, curvesLook ? std::size(drawUses) : std::size(drawUses) - 1));
```

`curvesLook` stands there twice now. Delete the old line, further down, above the
`vkCmdBindPipeline` of the draw. Then **P1** and **P2** step aside:

```cpp
    if (!m_passes.Declared())
    {
        transitionImage(commandBuffer, targets.colorImage,
                        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                        VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    }
```

```cpp
    if (!m_passes.Declared())
    {
        transitionImage(commandBuffer, targets.depthImage,
                        VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT
                            | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT
                            | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                        VK_IMAGE_ASPECT_DEPTH_BIT);
    }
```

After the draw the depth goes back to the next frame's scene pass, and **P3** steps aside.
Under the comment that ends with `after this pass's depth tests have read it.`:

```cpp
    // Chapter 57: DepthAttachment is the 1x use. At 4x the next scene pass writes this image only by its depth resolve,
    // at COLOR_ATTACHMENT_OUTPUT, after the engine's own barrier, whose source names the fragment tests and so chains.
    m_passes.Leave("the next scene pass", { { targets.depthImage, uses::DepthAttachment } });   // Chapter 57
```

```cpp
    if (!m_passes.Declared())
    {
        transitionImage(commandBuffer, targets.depthImage,
                        VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                        VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT
                            | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                        VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                        VK_IMAGE_ASPECT_DEPTH_BIT);
    }
```

And the color goes to the composite. In `Record`, in place of
`handBackSceneTarget(commandBuffer, frame.targets);`:

```cpp
    m_passes.Leave("the composite", { { frame.targets.colorImage, uses::SampledByComposite } });   // Chapter 57
    if (!m_passes.Declared())
    {
        handBackSceneTarget(commandBuffer, frame.targets);
    }
```

**The ramp.** After a change of a curve one frame copies the new table into it, between
**R1** and **R2**. That is a pass. Then the image leaves, to the vertex shaders. But `Setup`
calls the same function, and there is no frame around it. So the function gets a *pointer*
to the layer. If there is none, your barriers record.

**`ParticleRamp.h`.** Under the include of `InitializationResult.h`, and in place of the two
declarations:

```cpp
#include "PillowFort/VulkanGraphics/DeclaredFrame.h"   // Chapter 57
```

```cpp
    void                 RecordCopy(VkCommandBuffer commandBuffer, uint32_t frameIndex,
                                    vulkan_graphics::DeclaredFrame& passes);   // Chapter 57: only Setup's Upload has no frame
```

```cpp
    void RecordCopyCommands(VkCommandBuffer commandBuffer, VkBuffer source,
                            vulkan_graphics::DeclaredFrame* passes);   // the two barriers and the copy
```

**`ParticleRamp.cpp`.** In place of the first two lines of `RecordCopyCommands`:

```cpp
void ParticleRamp::RecordCopyCommands(VkCommandBuffer commandBuffer, VkBuffer source, DeclaredFrame* passes)
{
    // Chapter 57: the frame's copy declares what it writes; Setup's upload has no frame and keeps the typed calls.
    if (passes) { passes->Pass("ramp copy", { { m_ramp.image, uses::CopyOverwrite } }); }
    const bool hand = passes == nullptr || !passes->Declared();
```

**R1** and **R2** step aside:

```cpp
    if (hand)
    {
        transitionImage(commandBuffer, m_ramp.image,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                        VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    }
```

```cpp
    if (passes) { passes->Leave("the vertex shaders", { { m_ramp.image, uses::VertexSampled } }); }
    if (hand)
    {
        transitionImage(commandBuffer, m_ramp.image,
                        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }
```

In `Upload`, in place of the call:

```cpp
        RecordCopyCommands(commandBuffer, staging.buffer, nullptr);
```

and in place of the first three lines of `RecordCopy`:

```cpp
void ParticleRamp::RecordCopy(VkCommandBuffer commandBuffer, uint32_t frameIndex, DeclaredFrame& passes)
{
    RecordCopyCommands(commandBuffer, m_staging[frameIndex].buffer, &passes);
```

**`ParticlesDemo.cpp`**, in `Record`, in place of the line with `m_ramp.RecordCopy`:

```cpp
        m_ramp.RecordCopy(commandBuffer, frameIndex, m_passes);
```

**`DeclaredFrameTests.cpp`**, for the last time:

```cpp
#define PF_TEST_STAGE 4
```

### Checkpoint 10: nothing typed

Build, and run the test. It ends with `PASS: toy, Life, Particles, sort, curves`. From now
on it also fails if one of your barriers records on the declared route. Frame 2 of the
fountain has 13 calls: 11 from the layer, 0 typed, and the engine's two.

<details>
<summary>All cases: calls by hand, and on the declared route</summary>

| Case | By hand | Declared |
| --- | --- | --- |
| Life, 1 step; frame 0; with a Reseed | 8; 9; 9 | 7; 6; 8 |
| Life, 4 steps; 16 steps | 11; 23 | 10; 22 |
| Life, paused; with a Reseed | 3; 4 | 2; 4 |
| Particles, the fountain; at 4x MSAA | 12; 14 | 13; 15 |
| a reset with three steps ahead | 28 | 26. Between these steps nobody but compute reads, so nobody asks for **E** |
| the sort, *n* = 1,024 and 4,096 | 15; 20 | 16; 21 |
| the frame of a check | 17 | 17 |
| the frame that copies a changed curve | 14 | 15 |

</details>

Now on the graphics card, in Debug:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 /t:SandboxGame
if ($LASTEXITCODE -ne 0) { throw 'The game build failed.' }
& ./Build/Artifacts/Debug/SandboxGame/SandboxGame.exe --demo Particles --frame-route declared --frame-explain 60
```

Validation must be silent. The log explains frame 60, with 6 passes, 3 hand-overs and 11
calls. These are the reasons for the two images before the draw:

```text
[INFO]   because: targets.colorImage: read and write after write, "the scene pass" COLOR_ATTACHMENT_OUTPUT/COLOR_ATTACHMENT_WRITE -> COLOR_ATTACHMENT_OUTPUT/COLOR_ATTACHMENT_READ | COLOR_ATTACHMENT_WRITE
[INFO]   because: targets.depthImage: layout change after write, "the scene pass" EARLY_FRAGMENT_TESTS | LATE_FRAGMENT_TESTS | COLOR_ATTACHMENT_OUTPUT/COLOR_ATTACHMENT_WRITE | DEPTH_STENCIL_ATTACHMENT_WRITE -> FRAGMENT_SHADER | EARLY_FRAGMENT_TESTS | LATE_FRAGMENT_TESTS/DEPTH_STENCIL_ATTACHMENT_READ | SHADER_SAMPLED_READ
```

and this is the last barrier of the frame:

```text
[INFO] #3 leaving to "the composite": 1 call
[INFO]   because: targets.colorImage: layout change after write, "particles" COLOR_ATTACHMENT_OUTPUT/COLOR_ATTACHMENT_WRITE -> FRAGMENT_SHADER/SHADER_SAMPLED_READ
[INFO]   transitionImage(commandBuffer, targets.colorImage, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                  VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
[INFO] explain: Particles, frame 60: 6 passes, 3 hand-overs, 11 calls
```

Then try two more. With `--particle-preset smoke` press **Check order**, on each route. The verdict
has the same form on both, such as
`Check order: 183 particles in key order, a permutation; 841 sentinels after them.` And with
`--particle-preset fire-to-smoke --msaa 4 --soft-distance 0.5` the fragment shader reads the depth.
Validation is silent at both.

### The last two mistakes

**C5: the draw forgets its arguments.** In `RecordParticles` delete
`{ m_indirect.buffer, uses::IndirectRead },` from `drawUses`. **C7: it forgets the particles.**
Put the first back, and in its place delete
`{ m_particles.buffer, uses::VertexStorageRead },`. The layer still records a barrier before the
draw. **Predict** for each: does the draw still wait for what it reads? Who notices?

<details>
<summary>Check your answer</summary>

**C5 is a race.** The barrier before the draw is for vertex shaders now. But the arguments
are read earlier, at `DRAW_INDIRECT`. The test says that the pass
`declares no use of m_indirect`, and validation reports a read after a write at
`vkCmdDrawIndirect`.

**C7 goes well, by luck.** The barrier is there for the alive lists, at the same stage and
with the same access, and a `memoryBarrier` covers every buffer. So validation is silent.
But the history is wrong: the layer does not know that the draw has read the particles. Only
the test says so.

</details>

Put it back.

---

## 11. What catches what, and what stays by hand

You have made most of these mistakes yourself. (In the first one the finished program has
section 3's rule for reads again. In C3 `Begin` forgets every history.)

| Mistake | A race on the graphics card? | The supplied test | Validation |
| --- | --- | --- | --- |
| The first rule for reads | Yes, at the copy of the counters, and in the frame of a check at the draw | Fails at "copies out", and in the frame of a check at the draw | Read after write at `vkCmdCopyBuffer` |
| C1: an atomic declared as a read | Yes | Fails: `written as SHADER_STORAGE_WRITE, declared as NONE` | **Silent.** It takes an atomic for a read |
| C2: the counters named only by the step that counts | No | Fails: `declares no use of m_statistics` | Read after write at a `vkCmdDispatch` |
| C3: a layer without a memory | Yes | Fails at the toy, and in Life at the fill: a write after a read | Write after read at `vkQueueSubmit2` |
| C4: each dispatch of the sort declared by its number | No | Fails at every pass of the sort | In the frame of a check, write after read at KEYS |
| C5: the draw without `IndirectRead` | Yes | Fails: `declares no use of m_indirect` | Read after write at `vkCmdDrawIndirect` |
| C6: nobody tells the CPU | Yes, between the card and the CPU | Fails: `never made visible to the host` | **Silent.** It does not look across a fence |
| C7: the draw without the particles | Not in this frame | Fails: `declares no use of m_particles` | **Silent** |

Read it by its columns. Validation misses two real races, C1 and C6. The test finds both. It
also fails at C2, C4 and C7, where nothing goes wrong yet, because a pass has said less than
its shader can do. And neither of them finds what is wrong in your passes *and* in the
test's tables.

**What have you gained?** A new pass costs one line: what it reads, and what it writes. If
you forget something, the test names the buffer.

**What stays in your hands:**

- which of two images, or of two lists, is the current one;
- the barriers in `Setup`, and the promise that you make with `Track`;
- what others do: one `Arrive` or one `Leave` for each of them;
- what a shader reads and writes. (The compiled shader says so, too. The [settings
  lesson](SettingsAsRows.md) looks into one.)
- that an atomic does both;
- `overwrite`: that every texel is written anew;
- `barrier()` inside of a shader, which is another thing than a pipeline barrier;
- the barriers of all other demos.

**What the layer does not do.** It sees whole buffers, so now and then it waits where two
uses touch different parts of one. It never moves a command. And nobody has measured what it
costs. The hand route stays the default.

<details>
<summary>What neither the test nor validation sees</summary>

- What a push constant keeps a shader from doing. The passes, the test and validation all go
  by static use.
- A missing `Track`, in Release or in a demo that the test does not know. In Debug an assert
  stops you.
- The promise of `Track` itself.
- An `UNDEFINED` that throws a picture away which was still needed.
- What the CPU writes.
- A declaration that is wider than it has to be.
- A barrier that names only one of the stages at which something was written. The test takes
  that for enough.
- A pass that names one buffer twice. The test adds the two uses up.
- `barrier()` inside of a shader. Chapter 55's Check order finds that one, for the fountain.

The test has gaps of its own. It judges the scene's images only by its model of the queue,
and leaves out what the 4x resolve reads. It does not hold what you say in a `Leave` against
its tables. A barrier for the CPU counts for it, whether the CPU has waited for that submit
or not. And some things are in none of its cases: the sky, the flipbook, a change of preset,
a reset with the sort on, and the curves or the sort at 4x.

</details>

<details>
<summary>What was run, and on what</summary>

The last column of the table was seen on an RTX 5090, in Debug, with SDK 1.4.363: the eight
mistakes one after the other. On the same card both demos ran on the declared route without
a message, with the sun in the sky, through a change of the window's size and of **MSAA**,
and with the route changed while they ran. Life's two pictures after 300 frames were the
same to the last bit. Later the whole finished program was built with Visual Studio 2022 and
SDK 1.4.357, without a warning, and ran on the declared route on an RTX 4060 laptop card,
again without a message.

</details>

---

## Exit check

In Debug, under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses):

- [ ] The supplied test ends with `PASS: toy, Life, Particles, sort, curves`.
- [ ] `--demo Life` and `--demo Particles`, each with `--frame-route hand` and with
      `--frame-route declared`, without MSAA and with `--msaa 4`: validation is silent. For
      the particles also with `--particle-preset smoke` and with `fire-to-smoke`.
- [ ] Life's pictures after 300 frames are the same on both routes (checkpoint 5).
- [ ] **Check order** finds the particles of Smoke in order, on both routes.
- [ ] Tick **Declared barriers** and untick it while each demo runs. Validation stays
      silent. Press **Explain one frame**, and find each barrier of the print among your
      own, or say why it is different.
- [ ] Take **D** out of Life once more, on the hand route, and run the test. It is still the
      one that notices. Put it back.

[The settings lesson](SettingsAsRows.md) is read after this chapter and [Chapter 53](53-Rolling-Wind.md).

Back on the renderer route: [22 — Deferred Shading](22-Deferred-Shading.md).
