# 60 — Light Rays and Fog, page 3: what last frame found

**Chapter 60's pages:** [1. Sections 1 to 5 — Beams](60-Light-Rays-And-Fog.md) ·
[2. Sections 6 to 10 — The air in cells](LightRaysInCells.md) · **3. Sections 11 to 14 — What last frame found**.

Eight samples a cell are steady, and seven of them ask about air that some sample asked about a sixtieth of a second
ago. This page keeps one sample and remembers. Each frame asks at a new point of the cell and mixes the answer into what
the cell already knows. That is easy while you stand still. When you walk, every cell holds the memory of a different
piece of air, and finding the right one is what this page is about. Most of today's effects that look better than they
could be in one frame are built on this trick.

**Read after:** [page 2](LightRaysInCells.md). After this page you are done with the chapter: go back to
[Chapter 28's list of where to go next](CloudsTheLightAndTheCost.md#where-to-go-next).

**Prerequisites:**

- [Page 2](LightRaysInCells.md), all its code, with the test at stage 4.
- Chapter 28, [section 13](CloudsTheLightAndTheCost.md#13-time-slicing-and-the-running-average): the running average,
  how much it smooths, and how far it lags.
- [Chapter 10, sections 2](10-Cameras-And-Depth.md#2-the-projection-built-by-hand) and
  [4](10-Cameras-And-Depth.md#4-where-the-camera-is-the-view-matrix): the projection, and the view matrix.


## Where this page's code goes

| File | What sections 11 to 14 do there |
| --- | --- |
| `Shaders/Fog/FogLight.comp.glsl` | Section 11: a point that moves, and the blend. Section 12: where to read |
| `Shaders/Include/FogMath.h` | Section 12: a point as last frame's camera saw it |
| `Source/PillowFort/VulkanGraphics/FogCells.h`, `FogCells.cpp` | Section 11: one barrier learns to read. Section 12: two blocks that take turns |
| `Source/PillowFort/VulkanGraphics/Fog.h`, `Fog.cpp` | Section 11: a counter and a switch. Section 12: the last camera. Section 13: whether to trust it. Section 14: two defaults |
| `Source/PillowFort/VulkanGraphics/SceneRenderer.h`, `SceneRenderer.cpp`, `Source/PillowFort/Demos/UsdViewer/UsdViewerDemo.cpp` | Sections 12 and 13: the camera and the sun on their way to `Fog` |

This page adds no file, so nothing needs `GenerateProjects.bat`.

## 11. A new point every frame, and a blend

Page 2's formula gives point after point, each in a new place, for as long as you like. With one sample a cell only the
first of them was ever used. So let the frame number choose: this frame asks at point 1,000, the next at 1,001.

**`FogLight.comp.glsl`, in `main`.** The line that sets `place` becomes:

```glsl
        vec3  place     = fogPlace(fog.frame * fog.samples + i);   // section 11: other places every frame
```

One answer a frame is still only one answer. The memory is a running average, as for Chapter 28's clouds: keep nine
tenths of what the cell held and add a tenth of what this frame found. The shader must read the cell before it writes
it. The line that declares `litCells` loses its `writeonly`:

```glsl
layout(set = 0, binding = 18, rgba16f) uniform image3D litCells;   // section 11 reads what a cell held before
```

and the line that divides by the number of samples becomes:

```glsl
    lit /= float(fog.samples);

    // Section 11: a running average (Chapter 28 section 13). A share of 1 keeps nothing of before.
    lit = mix(imageLoad(litCells, cell).r, lit, fog.newShare);
```

**`FogCells.cpp`, in `Record`.** The first barrier now has a read behind it as well as a write. The last line of that
call becomes:

```cpp
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
```

**`Fog.h`, under the member `m_sampler`:**

```cpp
    uint32_t         m_frame              = 0;                // section 11
```

**`Fog.cpp`, in `Write`.** Replace the line that sets `.newShare`. Type `1.0f` where the listing has `0.1f`, for now:

```cpp
        .newShare = settings.remember ? 0.1f : 1.0f,             // section 11: a tenth new, nine tenths old
        .frame    = settings.remember ? m_frame++ : 0u,
```

and in the panel, under "Samples a cell":

```cpp
    ImGui::Checkbox("Remember last frame", &settings.remember);
```

Build, start the hall, and tick **Fog on**, **Read the cells** and **Remember last frame**. (A new start puts every box
back to off, and the samples to 1.) Nothing is remembered yet, because a share of 1 keeps nothing. But the points move,
and the beams boil. That is the noise one sample makes.

Predict, with Chapter 28, section 13's two formulas: how many samples is an average with a weight of 0.1 worth, and how
far does it lag?

<details>
<summary>Check your answer</summary>

It is worth (2 - *w*) / *w* = 19 samples, for the price of one. And it lags (1 - *w*) / *w* = 9 frames, 0.15 seconds at
60 frames a second.

</details>

Now put the `0.1f` in, build again, and tick the three once more. Within half a second the beams are calm.

Now turn your head to one side, quickly, and stop.

## 12. Where was this cell last frame?

Standing still, it was perfect. When you turn, the beams stay where they were on the screen, slide after you, and need
half a second to find their windows again. When you walk it is the same, only slower: the beams blur.

The block moved with you, and the air did not. The cell in the middle of your view, five metres ahead, is now a
different piece of the hall from the one it was a frame ago. Its memory belongs to a place you have already left.

> **Jump:** until now, "the same cell" was the same place in the picture. What stays the same from one frame to the next
> is the piece of air. Keep in mind the question this section asks for every cell: this point of the world, where did
> last frame's camera see it? If you read the grass's optional section: Chapter 26, section 9 asked it once before, for
> a blade and last frame's depth.

You can answer that with what you have had since Chapter 10. A view matrix turns a point of the world into a point in
front of a camera. A projection turns that into a place on the screen. Take the middle of this cell in the world, and
use last frame's view and last frame's projection on it.

<a id="ch60-last-cell"></a>

### Attempt CH60-last-cell: where did it come from?

You are looking straight ahead, and since the last frame you have moved half a metre forward. That is a jump rather than
a step, but it makes the numbers easy to see. The reach is 60 metres. The picture is 160 cells wide, and at its right
edge a ray goes 1.02 metres to the side for every metre forward.

1. A cell in the middle of the picture is 5 metres ahead of you, at slice 32. How far ahead was that air last frame, and
   in which slice?
2. A cell at the right edge is also 5 metres ahead. How far to the right of you is it? Did it move, seen from you? In
   which column was it last frame?

**Acceptance:** a slice for the first, a column for the second, and a sentence that says in which direction all memories
have to be fetched when you walk forward.

**Transfer:** you turn on the spot instead, a quarter of a turn to the left in one frame. Which cells find no memory?

<details>
<summary>Hint 1: the distance</summary>

You came half a metre closer. So it was 5.5 metres away.

</details>

<details>
<summary>Hint 2: the slice</summary>

*s* = 64 · log(1 + 119 · 5.5 / 60) / log(120).

</details>

<details>
<summary>Hint 3: the column</summary>

It is 5.1 metres to your right, then as now. But 5.1 at a distance of 5.5 is not as far out on the screen as 5.1 at 5.

</details>

<details>
<summary>Worked solution: one slice further, seven columns in</summary>

1. 5.5 metres ahead. 64 · log(11.9) / log(120) = 33.1, about one slice further away.
2. 5 × 1.02 = 5.1 metres to the right, and moving forward did not change that. On last frame's screen it lay at 5.1 /
   (5.5 × 1.02) = 0.909 of the way from the middle to the edge. That is column 80 + 0.909 × 80 = 152.7, seven columns
   further in.

So when you walk forward, every memory is fetched from a little closer to the middle of the picture and a little further
away.

**Answer to the transfer.** Nearly all of them. The view is 91 degrees wide and you turned by 90, so only a strip one
degree wide, at the right edge, was in the picture a frame ago.

</details>

**`FogMath.h`, under `fogSliceAt`.** The same two steps, for any point:

```c
/* Section 12: where a point of the air lay in last frame's block, 0 to 1 along each side. Outside that range it was not in it. */
PF_FOG_FUNCTION vec3 fogLastPlace(mat4 lastView, vec4 lastLens, vec3 point)
{
    vec3 view = vec3(lastView * vec4(point, 1.0f));
    if (view.z >= 0.0f) { return vec3(-1.0f); }   /* behind that camera */
    float away = -view.z;
    return vec3(lastLens.x * view.x / away * 0.5f + 0.5f, lastLens.y * view.y / away * 0.5f + 0.5f,
                fogSliceAt(away, lastLens.z) / float(FOG_SLICES));
}
```

**Two blocks, not one.** The memory is now read somewhere else than where the new value is written. In one image, half
of the cells would find what this frame has already written over. So there are two, and they take turns. The frame slots
take turns already: slot 0 writes the first block and reads the second, slot 1 the other way round.

**`FogLight.comp.glsl`.** The declaration becomes write-only again, with last frame's block under it:

```glsl
layout(set = 0, binding = 18, rgba16f) uniform writeonly image3D litCells;
layout(set = 0, binding = 20) uniform sampler3D lastCells;   // section 12: the block as last frame lit it
```

and the blend looks for its memory where it belongs. Replace the two lines of section 11's blend with:

```glsl
    // Section 11: a running average (Chapter 28 section 13). A share of 1 keeps nothing of before.
    if (fog.newShare < 1.0)
    {
        // Section 12: the block moves with the camera and the air does not. So take the middle of this cell in the world, and
        // ask last frame's camera where it saw that.
        float viewDepth = fogSliceDistance(float(cell.z) + 0.5, fog.reach);
        vec3  middle    = frame.cameraPosition.xyz + fogRay((vec2(cell.xy) + 0.5) / vec2(size.xy)) * viewDepth;
        vec3  last      = fogLastPlace(fog.lastView, fog.lastLens, middle);
        if (all(greaterThanEqual(last, vec3(0.0))) && all(lessThanEqual(last, vec3(1.0))))
        {
            lit = mix(textureLod(lastCells, last, 0.0).r, lit, fog.newShare);
        }
    }
```

A place outside 0 to 1 was not in the picture. Then there is nothing to blend with, and this frame's answer stands
alone.

**`FogCells.h`.** Replace `m_lit` with:

```cpp
    // Section 7: how much of the sun reaches each cell. Section 12: one image for each frame slot. The slots take turns, so the
    // other one holds what last frame found.
    std::array<AllocatedImage, FRAMES_IN_FLIGHT> m_lit{};
```

**`FogCells.cpp`.** In `Initialize`, replace the two lines that create the images and the line that checks them with:

```cpp
    static_assert(FRAMES_IN_FLIGHT == 2, "Section 12 takes the other slot's cells for last frame's.");
    for (AllocatedImage& lit : m_lit) { lit = createFogVolume(m_context, m_cells); }
    m_sum = createFogVolume(m_context, { m_cells.width, m_cells.height, m_cells.depth + 1 });
    if (m_lit[0].view == VK_NULL_HANDLE || m_lit[1].view == VK_NULL_HANDLE || m_sum.view == VK_NULL_HANDLE)
```

a binding under binding 19's:

```cpp
        { .binding = 20, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1, .stageFlags = compute },
```

replace the line that fills `litInfo` with:

```cpp
        const VkDescriptorImageInfo  litInfo{ .imageView = m_lit[i].view, .imageLayout = VK_IMAGE_LAYOUT_GENERAL };
        const VkDescriptorImageInfo  lastInfo{ fog.Sampler(), m_lit[1 - i].view, VK_IMAGE_LAYOUT_GENERAL };   // section 12
```

and give `writes` one more entry, under `sumInfo`'s:

```cpp
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_sets[i], .dstBinding = 20, .descriptorCount = 1,
              .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &lastInfo },
```

In `Record`, the first barrier no longer needs its read: this frame does not read the block it writes. What it does
read, the other one, was made visible to compute by last frame's third barrier. So the last line of the first one goes
back to:

```cpp
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
```

and in `Shutdown`, replace the line that destroys `m_lit` with:

```cpp
    for (AllocatedImage& lit : m_lit) { destroyImage(m_context, lit); }
```

**`Fog.h`.** `Write` needs to know the camera, to remember it. Its declaration becomes:

```cpp
    InitializationResult Write(uint32_t frameIndex, const FogSettings& settings, const shared::FrameData& camera);
```

the cells need the sampler, under `UsesCells`:

```cpp
    VkSampler Sampler() const { return m_sampler; }
```

and under the member `m_frame`:

```cpp
    glm::mat4        m_lastView{ 1.0f };                      // section 12: the camera of the last Write
    glm::vec4        m_lastLens{ 1.0f };                      // its projection[0][0] and [1][1], and the reach
```

**`Fog.cpp`.** In `Initialize`, the line that calls `Write` becomes:

```cpp
        if (auto result = Write(i, FogSettings{}, shared::FrameData{}); !result) { return result; }
```

The line with `Write`'s name becomes:

```cpp
InitializationResult Fog::Write(uint32_t frameIndex, const FogSettings& settings, const shared::FrameData& camera)
```

in its list of values, under the line that sets `.frame`:

```cpp
        .lastView = m_lastView,                                  // section 12
        .lastLens = m_lastLens,
```

and further down in `Write`, under the line that sets `m_usesCells`:

```cpp
    m_lastView  = camera.view;   // what the next frame calls last
    m_lastLens  = glm::vec4(camera.projection[0][0], camera.projection[1][1], settings.reach, 0.0f);
```

Look at the order. The shader is handed `m_lastView` while it still holds the camera of the frame before, and only then
is it overwritten with this one.

**On the way there.** In `SceneRenderer.h`, the declaration of `WriteFog` becomes:

```cpp
    InitializationResult WriteFog(uint32_t frameIndex, const FogSettings& settings, const shared::FrameData& camera);
```

in `SceneRenderer.cpp`, the line with its name:

```cpp
InitializationResult SceneRenderer::WriteFog(uint32_t frameIndex, const FogSettings& settings, const shared::FrameData& camera)
```

and its last line:

```cpp
    return m_fog.Write(frameIndex, settings, camera);
```

In `UsdViewerDemo.cpp`, the line that calls it becomes:

```cpp
    if (auto result = m_sceneRenderer.WriteFog(frame.frameIndex, m_fog, frameData); !result) { return result; }   // Chapter 60
```

Set the test's stage to 5, build, and run it. It moves a camera, asks where 2,000 points of the air lay in the block
before, and goes back to check. Set its `FOG_TEST_CONTROL` to 3, which looks the points up with the wrong camera, and
see it fail. Set it back to 0.

Then start the hall, tick the same three, and turn and walk again, with one sample a cell.

![One quick turn to the left, twice. On the left each cell was blended with its own past: the light hangs over the wrong walls and columns. On the right it was blended with what last frame's camera saw there: the beams stand behind their windows.](images/60-turn.jpg)

## 13. When not to trust it

Memory is right as long as nothing has changed that it does not know about.

<a id="ch60-trust"></a>

### Attempt CH60-trust: five ways to be wrong

For each of these, say what the beams would do for the next half second if the program blended as always. Then say who
can notice it: the shader, from last frame's camera, or the CPU?

1. You turn quickly, and part of the picture was not in the picture before.
2. You resize the window, and the picture has a new shape.
3. A cut, as in a film: one frame you stand at this end of the hall, the next at the other.
4. You turn the sun: in the Scene panel open the second **LightHall** row by its arrow, select **Sun**, near the end of the
   list, and drag its rotation below the tree.
5. The fog was off for a minute, or used page 1's loop, and you tick **Read the cells** again.

**Acceptance:** five answers, sorted into "already handled by section 12" and "needs a test". Then type the code below
and try them. For the third, click on the wall at the far end and press F (Chapter 12,
[section 13](SceneGraphPicking.md#13-going-there)): one frame later you stand twelve metres further on.

**Transfer:** a door swings open slowly, and a beam comes in. No test here notices. What will you see, and why is that
acceptable?

<details>
<summary>Hint 1: what the shader checks already</summary>

It asks last frame's own camera, with last frame's own lens, and it throws away what lies outside.

</details>

<details>
<summary>Hint 2: what no camera can tell</summary>

A cell can be in exactly the right place and still have been lit by another sun, or by nobody.

</details>

<details>
<summary>Hint 3: who knows</summary>

The CPU writes the settings every frame. It knows the sun's direction, and whether the last frame recorded the cells.

</details>

<details>
<summary>Worked solution: two tests are enough</summary>

The first three are handled. The shader asks last frame's camera, with that frame's shape of the picture, and a place
outside it gets no memory. After a jump to the other end of the hall most of the air you see was in the old picture too.
It is rightly found, only in cells that were far away and coarse, so the beams start soft and are sharp again within
half a second.

The last two need the CPU. Under another sun, the old beams would fade out over half a second while the new ones fade
in. And cells that nobody filled for a minute hold whatever they held then. So `Write` compares the sun's direction with
last frame's, and asks whether last frame lit any cells at all. If either fails, this frame's answer stands alone.

**Answer to the transfer.** The beam fades in over about half a second behind the door. Nothing here compares shadow
maps, and a light that comes a little late looks like light.

</details>

**`Fog.h`.** The declaration of `Write` once more, with the sun:

```cpp
    // `toward` is the direction the sun's light travels; all zero without a sun.
    InitializationResult Write(uint32_t frameIndex, const FogSettings& settings, const shared::FrameData& camera, glm::vec3 toward);
```

`SetCells` learns that a new block holds nothing, and a second function says when one is filled. The line of `SetCells`
becomes these two:

```cpp
    void SetCells(VkImageView block) { m_cells = block; m_filled = false; }
    void MarkFilled() { m_filled = true; }   // section 13: this frame's cells are recorded, so the next frame may ask them
```

and under `m_lastLens`:

```cpp
    glm::vec3        m_lastToward{ 0.0f };                    // section 13: the sun that lit them
    bool             m_filled             = false;            // whether the last frame lit any cells at all
```

**`Fog.cpp`.** In `Initialize`, the call to `Write`:

```cpp
        if (auto result = Write(i, FogSettings{}, shared::FrameData{}, glm::vec3(0.0f)); !result) { return result; }
```

The line with `Write`'s name, and the brace below it, become this, with a blank line after it:

```cpp
InitializationResult Fog::Write(uint32_t frameIndex, const FogSettings& settings, const shared::FrameData& camera, glm::vec3 toward)
{
    // Section 13: last frame's cells speak for this frame only if there are any, and the same sun lit them. A camera that jumped
    // and a window that changed its shape need no test here: the shader asks last frame's own camera.
    const bool trust = settings.remember && m_filled && toward == m_lastToward;
    m_filled     = false;
    m_lastToward = toward;
    m_frame      = trust ? m_frame + 1 : 0u;   // while nothing is trusted, every cell asks at the same places and holds still
```

The counter goes back to 0 while nothing is trusted. Otherwise a sun that keeps moving would show one new point a frame
and no memory to calm it: the beams would boil again. The two lines that set `.newShare` and `.frame` become:

```cpp
        .newShare = trust ? 0.1f : 1.0f,                         // section 11: a tenth new, nine tenths old
        .frame    = m_frame,
```

and in `Shutdown`, under `m_usesCells = false;`:

```cpp
    m_filled    = false;
```

**`SceneRenderer.cpp`.** The last line of `WriteFog` becomes:

```cpp
    return m_fog.Write(frameIndex, settings, camera, m_sunDirection[frameIndex].value_or(glm::vec3(0.0f)));
```

and the one line in the body of `RecordFogCells`:

```cpp
    if (!m_fogCells.IsReady() || !m_fog.UsesCells()) { return; }
    m_fogCells.Record(commandBuffer, frameIndex);
    m_fog.MarkFilled();   // section 13
```

The sun's direction is the one the shadows use this frame, so the cells and the shadow map never disagree about it.

## 14. Four ways side by side

Predict first. Order the four ways by what they cost the GPU, then by how close they come to a careful picture, standing
and walking, then by how calm they are while you walk: twelve steps a pixel, one sample a cell, eight samples a cell,
and one sample with what last frame found.

<details>
<summary>What was measured</summary>

| Way | Questions to the sun, each frame | What the fog adds | Off a careful picture, standing | Off it, walking | Shimmer, walking |
| --- | --- | --- | --- | --- | --- |
| twelve steps a pixel | 25 million | 1.05 ms | 3.4 | 3.4 | 2.5 |
| one sample a cell | 0.9 million | 0.19 ms | 1.9 | 2.1 | 1.6 |
| eight samples a cell | 7.4 million | 0.39 ms | 1.4 | 1.9 | 0.8 |
| one sample, and what last frame found | 0.9 million | 0.19 ms | 1.4 | 2.5 | 0.6 |

The times are an RTX 4060 Laptop's at 1920 x 1080, without MSAA. The other three columns are in levels of 255, measured
at 1280 x 720 under Raw; walking is 1.4 metres a second. The careful picture is the loop with 64 steps, which adds 4.9
ms. "Off" is how far a pixel lies from it on average (root mean square). "Shimmer" is how much a pixel's change from one
picture to the next differs from the change before it, so a steady change counts as nothing, in a patch of air above the
far benches.

The loop asks for every pixel and pays for every pixel. With one sample the cells cost next to nothing, and most of what
is left is the reading; with eight, lighting them is most of the price. Standing still, eight samples and one sample
with a memory look alike. While you walk the memory is the calmest of all, because it holds the work of many frames, and
it is also the softest of the three that read cells: it lies furthest off the careful picture.

</details>

**Choose what you keep.** The fog stays off until you tick its box. But when you tick it, it may as well be the best
one. In `Fog.h` two defaults change:

```cpp
    bool  cells     = true;     // read the block of cells instead of asking along every ray (section 9)
```

```cpp
    bool  remember  = true;     // blend each cell with last frame's (section 11)
```

Now **Fog on** alone gives you the picture at the top of page 1.

**Smaller cells** cost 0.08 ms more here and take 50 MB instead of 22 MB. The edges get a little sharper, and thin
stripes show inside the beams. It is your picture; the box is there.

**What it gets wrong.**

- **Only the sun makes beams.** The lamps have no shadow maps. They light the walls, and their glow fades with distance,
  but the air around them stays dark. A scene without a sun gets even fog.
- **The same fog everywhere.** No mist over the ground, nothing that drifts. The second pass takes every slice by
  itself, so a density for each cell is the first thing to try next: write it into the green channel of the lit cells,
  and use it where `keep` is worked out. The last piece of air in `fogTo` then needs it too.
- **Light turns only once.** In thick fog real light turns many times and fills the shadows (Chapter 28, section 11 does
  it for clouds). At 0.03 per metre it hardly shows; at 0.2 the hall is darker than it should be.
- **The shade has one color.** The fog takes the flat ambient light of the scene, also when the sky lights the surfaces
  (Chapter 24, section 4). A red evening sky colors the walls and not the air in front of them.
- **Beams end where the shadows end.** Chapter 17's shadow map reaches as far as its **Distance** slider says. Beyond
  that, `fogSunlit` calls the air lit.
- **A little softer while you walk.** Each frame fetches a cell's memory from between last frame's cells, and every
  fetch blurs a little. That is the 2.5 in the table, against 1.4 while you stand still.
- **Light comes late.** A memory of one tenth a frame takes about half a second to believe something new.

### What catches a mistake

| Mistake | Caught by |
| --- | --- |
| A wrong law, or a phase function that makes light | the test, stages 1 and 2 |
| Steps in `fogTo` that do not add up | your eyes: with **Read the cells** off, set **Steps along a ray** to 1. The fog in the shade must keep its brightness. The test has a loop of its own and cannot see yours |
| A slice that does not lead back to its distance | the test, stage 4 (control 2) |
| A wrong place from `fogLastPlace` | the test, stage 5 (control 3) |
| This frame's camera handed to it | your eyes: the beams drag behind you |
| One of the three barriers left out | sync validation in Debug; the first one only with the sky and the shadows off (section 9) |
| A set 0 without bindings 16 and 17 | the validation layer, in the first demo that draws a mesh |
| The memory trusted when it should not be | your eyes: drag the sun, and watch for an old beam that fades out |

## Exit check

- [ ] The test prints `PASS: fog, stage 5 (4366 checks)`.
- [ ] The hall with one sample a cell and **Remember last frame**: the beams hold still while you walk, turn, and stop.
- [ ] Drag the sun: the beams follow at once, and no old one fades out.
- [ ] Resize the window and switch the MSAA count while the fog is on: no trail, and no message from the validation
      layer.
- [ ] A Debug run through every demo, with the fog on in the USD viewer on the way, logs no validation message that it
      did not log before this chapter.
- [ ] With **Fog on** off, every picture is the one you had.

## Sources

- Bartlomiej Wronski, "Volumetric Fog: Unified Compute Shader-Based Solution to Atmospheric Scattering", SIGGRAPH 2014,
  in the course [Advances in Real-Time Rendering in Games](https://advances.realtimerendering.com/s2014/index.html). The
  block shaped like the view, lit in compute and added up from the camera outward, and the idea of asking last frame.
- Sébastien Hillaire, "Towards Unified and Physically-Based Volumetric Lighting in Frostbite", SIGGRAPH 2015, in the
  [same course](https://advances.realtimerendering.com/s2015/index.html): where to go for many lights and fog of many
  densities.
- Christian Sigg and Markus Hadwiger,
  ["Fast Third-Order Texture Filtering"](https://developer.nvidia.com/gpugems/gpugems2/part-iii-high-quality-rendering/chapter-20-fast-third-order-texture-filtering),
  *GPU Gems 2*, chapter 20, 2005. The cubic curve in four reads.
- Jorge Jimenez,
  ["Next Generation Post Processing in Call of Duty: Advanced Warfare"](https://www.iryoku.com/next-generation-post-processing-in-call-of-duty-advanced-warfare/),
  SIGGRAPH 2014. The noise of section 5, which Chapter 59 used for its dither.
- Martin Roberts, "The Unreasonable Effectiveness of Quasirandom Sequences", 2018. Section 10's three fractions are
  1/*g*, 1/*g*² and 1/*g*³, where *g* = 1.2207 is the number with *g*⁴ = *g* + 1.

Have you typed [Chapter 62](62-Better-Clouds.md)? Its [section 9](BetterCloudsTheirShade.md#9-when-you-reach-the-sea-and-if-you-have-the-fog) has the lines with which a cloud puts out the
beams, too.

Back to Chapter 28, where you left it: [Where to go next](CloudsTheLightAndTheCost.md#where-to-go-next).
