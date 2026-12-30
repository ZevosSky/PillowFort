# 15 — Materials and Textures, page 3: heights out of a picture

**Chapter 15's pages:** [1. Part 1 — Textures](15-Materials-And-Textures.md) ·
[2. Part 2 — Surfaces](MaterialsShadingAndTangents.md) · **3. Part 3 — Optional: heights out of a picture**.

On page 2 a flat wall got sixteen bumps, because somebody had made a normal map for it. Most
pictures that you find have none. They have a color, and that is all. On this page you make
the missing map yourself, out of the color.

Nobody has measured anything, so what comes out can only be a guess. The second half of the
page asks what this guess is worth, on two pictures that have little in common.

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 12, in section 14 | Nothing yet | Three pieces of bark under a low sun |
| 13, in section 15 | A normal map out of heights | The same three pieces |
| 14, end of section 16 | A repair that a test asks for | The test, first red and then green |
| 15, end of section 17 | Heights in metres | The same pictures, and a depth that you could check with a ruler |
| 16, end of section 18 | Nothing | A rock that somebody has measured |
| 17, end of section 19 | The same for plants, after Chapter 39 | The trunks on the island |

**Prerequisites:** [page 2](MaterialsShadingAndTangents.md), with its program at Checkpoint 11. This page builds on its
[section 10](MaterialsShadingAndTangents.md#10-tangents), tangents, and on its [section 11](MaterialsShadingAndTangents.md#11-the-mesh-shaders-rewritten), the shader that reads a normal map.
Section 19 needs [Chapter 39](39-Plants.md) as well, and waits until then. No later chapter needs this
page.

**Supplied:** two scenes, `BumpTest.usda` and `RockTest.usda`, with their pictures, and a
test that runs without a graphics card. You find them on the `start` branch. (If the scenes
are not in your viewer's list, your copy is older than this page. Then take what is missing
in `Assets/Scenes/` and in `Tests/TutorialHarness/` from `start`, and build. Visual Studio
may find nothing to build then, and copy nothing: Chapter 13, section 6 has the remedy.)

Sections 15 and 16 change the list of files, so rerun `GenerateProjects.bat` there.

---

## 14. Three pieces of bark

Open `BumpTest.usda`. At the left, a little further back, stands an oak's trunk, cut off one
metre above the ground. Beside it are two boards with the same bark.

A furrow in bark is a small ditch, with a wall on its left and a wall on its right. You are
going to put the sun low at your right, and then low at your left.

**Predict:** which of a furrow's two walls is bright while the sun is at your right? And
which at your left? Will it be the same on all three pieces?

Then look. Set **Elevation** to 20 and **Azimuth** to 70, and after that **Azimuth** to 290.

<details>
<summary>Check your prediction</summary>

It is the wall that faces the sun: the left one at 70, the right one at 290. You see that on
the board in the middle, and nowhere else. On the trunk and on the right board every furrow
is a dark stripe, wherever the sun stands. The trunk has a sunny side and a dark side, as a
pipe would. It is a pipe, with bark printed on it.

The board in the middle has brought a normal map. Its bark was painted for this guide, and
whoever paints a furrow knows how deep it should be. The other two have only the color.
Choose "No normal maps", and all three are printed.

</details>

### Checkpoint 12: what a color can do alone

You have typed nothing, and you have seen the fault. Remember the sun's three numbers: 20,
70 and 290. You will need them again. Go close to the trunk once, too, and look along its
side.

---

## 15. A first map

**Work it out:** look at one furrow of the right board. It is flat, and still you can tell
that it is deep. **How?** What in the picture says so?

<details>
<summary>Check your answer</summary>

It is dark. On a cloudy day light comes from the whole sky, and the bottom of a ditch sees
only a narrow strip of it. So deep places are often dark, and your eye has learned that.

Often, and not always. But it is all that the picture has. So this is the guess of this
page: **what is dark lies deep.** Section 18 asks what it is worth.

</details>

### A height for each texel

Every texel gets a height from 0 to 1. The two functions for it have no Vulkan in them, so
their files lie beside `Material.h`:

```cpp
// Source/PillowFort/Scene/NormalMap.h
#pragma once

#include "PillowFort/Scene/Material.h"

#include <cstdint>
#include <vector>

namespace pf::scene {

// A height for each texel, from 0 to 1: how bright the picture is there. So what is dark lies deep. (A guess.)
std::vector<float> heightsFromColor(const TextureImage& color);

// A normal map of heights. Row 0 is the top. x points to the right, y up the picture and z out of it, each stored
// as n * 0.5 + 0.5. `strength`: how many texels wide a height of 1 is.
TextureImage normalMapFromHeights(const std::vector<float>& heights, uint32_t width, uint32_t height, float strength);

} // namespace pf::scene
```

The first one is short. Red, green and blue do not add equally much to how bright a color
looks. Green adds most:

```cpp
// Source/PillowFort/Scene/NormalMap.cpp
#include "PillowFort/Scene/NormalMap.h"

#include <glm/glm.hpp>

namespace pf::scene {

std::vector<float> heightsFromColor(const TextureImage& color)
{
    std::vector<float> heights(size_t(color.width) * color.height);
    for (size_t i = 0; i < heights.size(); ++i)
    {
        const uint8_t* texel = &color.pixels[4 * i];
        heights[i] = (0.2126f * texel[0] + 0.7152f * texel[1] + 0.0722f * texel[2]) / 255.0f;
    }
    return heights;
}

} // namespace pf::scene
```

### From heights to directions, on paper

Take a picture whose heights grow by one texel's width from each texel to the next one on
its right. That is a ramp of 45°.

**Work it out:** which way does this ramp look? Write it down as (x, y, z), with a length of
1: x to the right, y up the picture, z toward you. Which three bytes does each of its texels
get? (Each number is stored as n · 0.5 + 0.5, and 0 to 1 as 0 to 255, to the nearest byte.)
And a ramp that rises as much toward the *top* of the picture?

<details>
<summary>Check your answers</summary>

The first one looks away from where it rises, to the left: (−0.71, 0, 0.71). With more
digits, x is −0.7071. Then −0.7071 · 0.5 + 0.5 is 0.1464, and 255 times that is 37.3. The
bytes are (37, 128, 218).

The second one looks down: (0, −0.71, 0.71), with the bytes (128, 37, 218).

Keep the six numbers. The test in section 16 asks for them.

</details>

<a id="ch15-height-map"></a>

### Attempt CH15-height-map: a normal for every texel

Write `normalMapFromHeights` in `NormalMap.cpp`, below the first function. It takes any
heights, not only a ramp.

- The map is as large as the picture of heights. It holds directions and no colors. What
  does that mean for its `srgb`?
- The neighbors of a texel say how steep it is there: the one on the left and the one on the
  right, the one above and the one below. Two neighbors on opposite sides are *two* texels
  apart. And row 0 is the top of the picture.
- `strength` says how many texels wide a height of 1 is. With a strength of 1, your ramp has
  the heights 0, 1, 2, 3 and so on.
- Your two ramps show you how a slope becomes a direction. Now both slopes come together.
- A texel at the rim of the picture lacks a neighbor. For now it stays flat.
- Alpha is 255 everywhere. A cast to `uint8_t` cuts off what is behind the point, so add 0.5
  before it.

**Acceptance:** put both ramps into your formula by hand. The six bytes come out. Then
Checkpoint 13.

**Transfer:** in section 5 a smaller picture had to average *light*, and not bytes.
`heightsFromColor` takes the bytes as they are. Should it turn them into light first? Try it
with a grey of 128.

<details>
<summary>Hint 1: a slope from two neighbors</summary>

Take the height of the right neighbor, minus the height of the left one, times `strength`.
That is how much it rises over *two* texels. Half of it is the slope.

</details>

<details>
<summary>Hint 2: up is against the rows</summary>

If you go up the picture, `y` gets smaller. So the slope upward needs the height of row
`y - 1`, minus the one of row `y + 1`.

</details>

<details>
<summary>Hint 3: from two slopes to a normal</summary>

Call the slopes `right` and `up`. One step to the right along the surface is (1, 0,
`right`), and one step up is (0, 1, `up`). The normal stands at a right angle to both. Try
(−`right`, −`up`, 1): both dot products are 0. Then make it 1 long.

</details>

<details>
<summary>Worked solution: <code>normalMapFromHeights</code></summary>

```cpp
TextureImage normalMapFromHeights(const std::vector<float>& heights, uint32_t width, uint32_t height, float strength)
{
    TextureImage map{ .name = "Bumps", .width = width, .height = height, .srgb = false };
    map.pixels.resize(heights.size() * 4);

    const auto at = [&](uint32_t x, uint32_t y) { return heights[size_t(y) * width + x]; };
    for (uint32_t y = 0; y < height; ++y)
    {
        for (uint32_t x = 0; x < width; ++x)
        {
            glm::vec3 n(0.0f, 0.0f, 1.0f);
            if (x > 0 && y > 0 && x + 1 < width && y + 1 < height)   // for now: the outermost texels stay flat
            {
                // How far it rises from this texel to the next, to the right and up the picture. The rows run down.
                const float right = 0.5f * strength * (at(x + 1, y) - at(x - 1, y));
                const float up    = 0.5f * strength * (at(x, y - 1) - at(x, y + 1));
                n = glm::normalize(glm::vec3(-right, -up, 1.0f));
            }

            uint8_t* texel = &map.pixels[4 * (size_t(y) * width + x)];
            for (int i = 0; i < 3; ++i)
            {
                texel[i] = static_cast<uint8_t>((n[i] * 0.5f + 0.5f) * 255.0f + 0.5f);
            }
            texel[3] = 255;
        }
    }
    return map;
}
```

`srgb` is false. Read as a color, even a flat place would lean over by 39° (section 4).

**The transfer.** No. A grey of 128 is 0.50 as a byte, and 0.22 as light. If you took it as
light, everything that is not quite bright would lie nearly as deep as the bottom of a
furrow: wide ditches between thin ridges. A height is neither light nor a byte. So both are
guesses, and only a measurement can say which of them is nearer. On this bark it has been
measured, against the true normals. Out of bytes the map is 10° off on average, and out of
light 12°, each with the depth that suits it best (section 17).

</details>

### The viewer makes one

`Setup` hands every material to the renderer as the file has it. From now on it hands over a
copy, and before that a new function may give the copy a map. The scene itself keeps what
the file says.

In `UsdViewerDemo.h`, after `void DrawPanel();`:

```cpp
    InitializationResult AddBumps(scene::Material& material);
```

and after `m_brdf`:

```cpp
    bool  m_bumps        = true;    // for now: a normal map out of the color, where a file has none
    float m_bumpStrength = 10.0f;
```

`UsdViewerDemo.cpp` includes `"PillowFort/Scene/NormalMap.h"`. In its `Setup`, the loop over
the materials now does this for each:

```cpp
        scene::Material source = m_scene.GetMaterial(material);   // a copy: the scene keeps what the file says
        if (auto result = AddBumps(source); !result) { return result; }
        uint32_t uploaded;
        if (auto result = m_sceneRenderer.AddMaterial(source, uploaded); !result) { return result; }
```

And below `Setup`:

```cpp
// A material that has a picture for its color, and none for its normals, gets a normal map out of its color.
InitializationResult UsdViewerDemo::AddBumps(scene::Material& material)
{
    const uint32_t color = material.baseColorTexture.image;
    if (!m_bumps || color == scene::NO_TEXTURE || material.normalTexture.image != scene::NO_TEXTURE)
    {
        return InitializationResult::success();
    }

    const scene::TextureImage& picture = m_scene.GetTexture(color);
    const scene::TextureImage  map = scene::normalMapFromHeights(scene::heightsFromColor(picture), picture.width,
                                                                 picture.height, m_bumpStrength);
    uint32_t uploaded = 0;
    if (auto result = m_sceneRenderer.AddTexture(map, uploaded); !result) { return result; }
    material.normalTexture = {
        .image = uploaded,
        .wrapS = material.baseColorTexture.wrapS,   // the map lies where the color lies
        .wrapT = material.baseColorTexture.wrapT,
        // two lines are missing here: .scale and .bias
    };
    return InitializationResult::success();
}
```

**Work out the two lines that are missing.** The shader turns every texel into
`texel * scale + bias` (section 2). The four numbers of a texel are between 0 and 1. Which
`scale` and which `bias` make a direction of the first three again, and leave the fourth as
it is?

<details>
<summary>Check your two lines</summary>

0 has to become −1, and 1 has to stay 1. So it is times 2, minus 1:

```cpp
        .scale = glm::vec4(2.0f, 2.0f, 2.0f, 1.0f),
        .bias  = glm::vec4(-1.0f, -1.0f, -1.0f, 0.0f),
```

</details>

Run `GenerateProjects.bat` for the two new files, and build.

### Checkpoint 13: furrows

Open `BumpTest.usda` again, with the sun at 20 and 70, and then at 290.

- The trunk and the right board have furrows now. Take the same furrow on both boards. The
  same wall must be bright on both.
- Under "No normal maps" they are gone.
- Go close to the trunk, and look along its side once more. **How far do the ridges stand out?**

<details>
<summary>Check your answer</summary>

Not at all. The outline is as smooth as before. A normal map tells the light which way a
surface looks, and nothing else changes: no point of the mesh has moved.

</details>

![BumpTest.usda under a low sun from the right, twice. On the left half the trunk and the right one of the two boards are smooth, with dark stripes printed on them, and only the board between them has furrows with a bright and a dark wall. On the right half all three have furrows, and on all three the same walls are bright.](images/15-bark-with-and-without.jpg)

(Left: before. Right: with your map.)

If the bright wall is the wrong one on the right board, your `right` has the wrong sign.

### A box and a slider

So far every file gets such maps, whether it wants them or not. And nothing says why the
strength is 10. Both belong on the panel. In `DrawPanel`, after the line
`m_brdf = static_cast<uint32_t>(brdf);`:

```cpp
        ImGui::SeparatorText("Bumps");
        bool again = ImGui::Checkbox("Bumps from color", &m_bumps);
        pf::debug_panels::sliderFloat("Strength", &m_bumpStrength, 0.0f, 60.0f, "%.0f");
        again |= ImGui::IsItemDeactivatedAfterEdit();   // when you let go of the slider, and not at every step
        if (again) { RebuildSceneResources(); }
```

(To make the maps takes a moment. So the slider acts only when you let go of it.
`IsItemDeactivatedAfterEdit` is true in that one frame.)

The box starts empty. In `UsdViewerDemo.h`, in place of the line with `m_bumps`:

```cpp
    bool  m_bumps        = false;   // the box: a normal map out of the color, where a file has none
```

and after `void SwitchToFile(int index);`:

```cpp
    void RebuildSceneResources();
```

(If you have done Chapter 45, you have this function already. Then leave this line out, and
write none. Yours returns a `bool`. The call in `DrawPanel` does not look at it, and the
compiler has nothing to say to that.)

**Write `RebuildSceneResources`.** The maps are made in `Setup`. But when you click, the
graphics card may still be drawing the last picture with the old ones. **Which steps does it
take, and in which order?** You have done it before, for another reason.

<details>
<summary>Check your answer, and the code</summary>

It is the end of `SwitchToFile` (Chapter 14, section 10), without another scene: wait until
the graphics card has finished everything, take all copies down, make new ones.

```cpp
// New copies on the graphics card of everything in m_scene, after a change that needs other pictures.
void UsdViewerDemo::RebuildSceneResources()
{
    if (vulkan_graphics::requireSafeDeviceIdle(m_context.vulkan.device, "rebuilding the scene") == VK_ERROR_DEVICE_LOST)
    {
        m_status = "Device lost while rebuilding the scene.";
        Log::error(m_status.c_str());
        m_ready = false;
        return;
    }
    Teardown();
    if (auto result = Setup(m_context); !result)
    {
        Log::error(result.message());
        m_status = result.message();
    }
}
```

If you have done Chapter 22 already, the end of your `SwitchToFile` has a `Resize` in it,
too. Take it along. In place of the last `if`, with `Setup`:

```cpp
    InitializationResult result = Setup(m_context);
    if (result) { result = Resize(m_targets); }   // Chapter 22: the G-buffer is as large as the window
    if (!result)
    {
        Log::error(result.message());
        m_status = result.message();
        m_ready  = false;   // Record then only clears, as after a failed Setup
    }
```

</details>

Build, and use the box and the slider. Your camera stays where it is, because it belongs to
`m_scene`. Only the copies on the graphics card were made anew.

---

## 16. Shapes that you know

**Work it out:** suppose you had taken the row above for the row below. Would you see it on
this bark?

<details>
<summary>Check your answer</summary>

Hardly. The furrows run from top to bottom. So the bark leans to the left and to the right,
and hardly ever up or down. On a brick wall every level joint would be lit from below, and
you would look for the mistake in the shader.

</details>

So the function needs shapes whose normals you know.
`Tests/TutorialHarness/NormalMapTests.cpp` has some: a flat picture, your two ramps, two
roofs, and half a ball. The test runs on the processor. It opens no window, and it needs no
other file of yours than `NormalMap.cpp`.

In your `premake5.lua`, directly under the line `if _OPTIONS["tutorial-tests"] then`, add:

```lua
    project "TutorialNormalMapTests"   -- Chapter 15, page 3: normals out of heights, on the CPU, one stage per section
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/NormalMapTests.cpp", "Source/PillowFort/Scene/NormalMap.cpp" }
```

(Chapter 63's test may stand there already. If you have no such line yet, take the option
and the block from the end of [Chapter 1, section 3](01-Environment-And-Build.md#3-the-corrected-workspace).) Near the top of the test, set the
stage:

```cpp
#define PF_TEST_STAGE 1   // raised in sections 16 and 17 of Chapter 15
```

Then generate, build the test, and run it:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Debug /p:Platform=x64 /t:TutorialNormalMapTests
if ($LASTEXITCODE -ne 0) { throw 'The test build failed.' }
& .\Build\Artifacts\Debug\TutorialNormalMapTests\TutorialNormalMapTests.exe
```

From now on, always generate with `--tutorial-tests`. A plain run leaves the test out again,
and does not say so.

**Two shapes fail,** the two roofs:

```text
FAIL: a roof across the picture, column 1, row 0: must be 37 128 218, is 128 128 255
FAIL: a roof from the top to the bottom, column 0, row 1: must be 128 218 218, is 128 128 255
72 of 2875 checks failed, stage 1.
```

(Each shape names only its first wrong texel. If another shape fails, too, look into [the
table at the end](#if-something-goes-wrong).)

**Work it out:** where in their pictures are these two texels? Your function has made them
flat, as section 15 asked. Why is that wrong here? Think of the trunk. The bark's picture
goes round it twice.

<details>
<summary>Check your answer</summary>

They are at the rim. But a picture that repeats has no rim. To the right of its last column
its first column begins again, and below its last row comes the first. The two roofs fit
onto themselves. So they are as steep at the rim as anywhere else.

</details>

**Write the repair:** give the texels at the rim their neighbors. The `if` goes, and with it
the flat normal. `at` finds the place that is really meant.

<details>
<summary>Check your repair</summary>

`at`, with the rest of a division:

```cpp
    // Past an edge the picture goes on at the opposite edge, because it is laid down again and again.
    const auto at = [&](uint32_t x, uint32_t y) { return heights[size_t(y % height) * width + x % width]; };
```

and in the loop, in place of the first `n` and the whole `if`:

```cpp
            // How far it rises from this texel to the next, to the right and up the picture. The rows run down.
            const float right = 0.5f * strength * (at(x + 1, y) - at(x + width - 1, y));
            const float up    = 0.5f * strength * (at(x, y + height - 1) - at(x, y + 1));
            const glm::vec3 n = glm::normalize(glm::vec3(-right, -up, 1.0f));
```

**Why `y + height - 1`, and not `y - 1`?** `y` has no sign. For the first row `y - 1` is
4,294,967,295, and the rest of that is the last row only if the height is a power of two. So
it would work with every picture of this page, and fail with somebody's 1000 rows. The two
roofs of the test have 12, to find that out. With `x` it is the same.

(A picture that is laid down only once, with `clamp`, has a rim after all. There the texels
at the rim are a little wrong now. It is one row, and this page leaves it at that.)

</details>

### Checkpoint 14: green

Build the test again, and run it:

```text
PASS: normals out of heights, stage 1 (2875 checks)
```

Does it really look at green? A test that never fails would say the same. Near its top, set
`BUMP_TEST_CONTROL` to 1, and run it once more. It turns green round in its own copy of
every map, and now the ramp to the top must fail. Then set it back to 0.

On the bark you see no difference. The rim was one texel wide.

---

## 17. How deep is a furrow?

The file has a second camera. In the viewer's panel, under "Look through", choose **Domes**.
Two small boards hang there, with sixteen half balls each. The left one has brought their
normals: it is the picture of section 11. The right one has brought only their *heights*, as
its color. White is high. So the left board shows the truth, and the right one what your
function makes of it.

Switch the box on, and choose "Normals". **What is different on the right board?** Find the
strength at which both look the same, and then explain that number. One dome is 56 texels
wide.

<details>
<summary>Check your answer</summary>

At 10 its colors are paler, because its domes are too flat. At 28 both boards are the same,
but for a thin ring at the foot of every dome. There the ball gets so steep that two
neighbors cannot tell it any more.

Why 28? Half a ball is as high as it is wide from the middle to the rim. That is 28 texels,
and `strength` says how many texels wide a height of 1 is.

</details>

Leave it at 28, and go back to the camera **Trunk**.

**Work it out:**

1. The bark's picture has 512 × 1024 texels, and it covers 0.75 m × 4 m of the trunk. How
   wide is one texel, and how high, in millimetres?
2. So how deep is it from black to white now, at 28 texels? Measure once with the width of a
   texel, and once with its height.
3. Somebody stores the domes in half the size, 128 × 128. Which strength makes half balls of them?

<details>
<summary>Check your answers</summary>

1. 1.5 mm wide, and 3.9 mm high.
2. 41 mm if you go across the trunk, and 109 mm if you go along it. One and the same furrow
   has two depths.
3. 14, because a dome is only 28 texels wide there.

</details>

> **Jump:** a texel is no unit. How large it is depends on the picture and on the mesh, and
> often it is not even as wide as it is high. A depth is a length. So it needs metres, like
> everything else in the scene. From here on every height has them.

So `strength` goes. (From here to the end of the next attempt nothing can be built. Then the
test can, and at the end of this section the program, too.) `NormalMap.h` gets these
includes:

```cpp
#include "PillowFort/Scene/Material.h"
#include "PillowFort/Scene/MeshData.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <vector>
```

and in place of the old declaration, two:

```cpp
// A normal map of heights. Row 0 is the top. x points to the right, y up the picture and z out of it, each stored
// as n * 0.5 + 0.5. `metresPerTexel`: from one texel to the next, across and down. `depth`: how many metres a height
// of 1 is.
TextureImage normalMapFromHeights(const std::vector<float>& heights, uint32_t width, uint32_t height,
                                  glm::vec2 metresPerTexel, float depth);

// How many metres of a mesh one whole picture covers, across and down, where the mesh wears this material.
// (0, 0) if it does not wear it. In the mesh's own units: metres, if the file is in metres and no node stretches it.
glm::vec2 metresPerPicture(const MeshData& mesh, uint32_t material);
```

In `NormalMap.cpp` the function begins with the same words:

```cpp
TextureImage normalMapFromHeights(const std::vector<float>& heights, uint32_t width, uint32_t height,
                                  glm::vec2 metresPerTexel, float depth)
```

**Write its two slopes anew.** A slope is now: how many metres it rises, for each metre that you go.

<details>
<summary>Check your two lines</summary>

```cpp
            // How many metres it rises for each metre to the right and up the picture. The rows run down.
            const float right = depth * (at(x + 1, y) - at(x + width - 1, y)) / (2.0f * metresPerTexel.x);
            const float up    = depth * (at(x, y + height - 1) - at(x, y + 1)) / (2.0f * metresPerTexel.y);
```

(45° is still a slope of 1. The two neighbors lie two texels apart, and that is what stands
below the line.)

</details>

### How large is a picture?

`metresPerTexel` is the size of the whole picture, divided by its texels. How many texels it
has, you know. But how large is it? The file does not say. (There are file formats that do.
USD's surfaces have no place for it.) The mesh knows it: for every corner it has a place in
space, and a place in the picture. (In space it goes by its own numbers, and the scale of
its nodes is not in them: Chapter 14, section 2. In the files of this page these numbers are
metres. In a file in centimetres they would be a hundred times larger, and your bumps a
hundred times too flat.)

**Where has your program worked this out already, and thrown it away?**

<details>
<summary>Check your answer</summary>

In `generateTangents`. T is how far you go in the world for one unit of `u` (section 10),
and one unit of `u` is one whole picture. A few lines later T is made 1 long, and the length
is gone. It is the same with B, and the height of the picture.

</details>

<a id="ch15-picture-size"></a>

### Attempt CH15-picture-size: metres for one picture

Write `metresPerPicture` at the end of `NormalMap.cpp`. It needs `<cmath>`.

- Only those parts of the mesh count whose `materialIndex` is `material`. If there is none,
  the answer is (0, 0).
- For each of their triangles, take the length of T, and the length of B, as they come out
  of section 10's equations. This time nothing is made 1 long.
- The picture may be larger in one place of the mesh than in another. Give back the mean. A
  triangle counts as much as its area.
- A triangle without an area in the picture says nothing, and does not count.

**Acceptance:** set the test's stage to 2, build it, and run it:

```cpp
#define PF_TEST_STAGE 2   // raised in sections 16 and 17 of Chapter 15
```

```text
PASS: normals out of heights, stage 2 (3282 checks)
```

**Transfer:** every move of the slider makes all maps anew. Must it? The depth only
multiplies the two slopes. And the shader has two numbers for each channel of a texel. Where
could the depth go instead?

<details>
<summary>Hint 1: section 10's equations, and only their length</summary>

r · (dv2 e1 − dv1 e2) and r · (du1 e2 − du2 e1). For a length it does not matter which way
they point. So you need no minus for `v`, and of r only its size.

</details>

<details>
<summary>Hint 2: the area of a triangle</summary>

`glm::cross(e1, e2)` is as long as twice the area. Twice does no harm here, because it is
the same for all.

</details>

<details>
<summary>Hint 3: a mean with weights</summary>

Add up area times length, and add up the areas. At the end divide one by the other. If the
sum of the areas is 0, there was nothing.

</details>

<details>
<summary>Worked solution: <code>metresPerPicture</code></summary>

```cpp
glm::vec2 metresPerPicture(const MeshData& mesh, uint32_t material)
{
    glm::vec2 sum(0.0f);
    float     weights = 0.0f;
    for (const Submesh& part : mesh.submeshes)
    {
        if (part.materialIndex != material) { continue; }
        for (uint32_t i = part.firstIndex; i + 2 < part.firstIndex + part.indexCount; i += 3)
        {
            const Vertex& v0 = mesh.vertices[mesh.indices[i]];
            const Vertex& v1 = mesh.vertices[mesh.indices[i + 1]];
            const Vertex& v2 = mesh.vertices[mesh.indices[i + 2]];

            const glm::vec3 e1 = v1.position - v0.position;
            const glm::vec3 e2 = v2.position - v0.position;
            const glm::vec2 d1 = v1.uv - v0.uv;
            const glm::vec2 d2 = v2.uv - v0.uv;
            const float determinant = d1.x * d2.y - d2.x * d1.y;
            if (std::abs(determinant) < 1e-12f) { continue; }   // no usable texture mapping on this triangle

            // T and B as in Tangents.cpp, before they are made 1 long: how many metres one unit of u is, and one of v.
            const float across = glm::length(d2.y * e1 - d1.y * e2) / std::abs(determinant);
            const float down   = glm::length(d1.x * e2 - d2.x * e1) / std::abs(determinant);
            const float area   = glm::length(glm::cross(e1, e2));   // twice the triangle: the large ones count for more
            sum     += area * glm::vec2(across, down);
            weights += area;
        }
    }
    return weights > 0.0f ? sum / weights : glm::vec2(0.0f);
}
```

**The transfer.** Into `scale` and `bias`, for x and y. Twice the depth makes both slopes
twice as steep. The map holds (−`right`, −`up`, 1), only shorter. If the shader makes x and
y twice as large and then makes the direction 1 long, which it does anyway, you get the same
normal. So one map would do for every depth, and the slider would only change four numbers.
This page does not do it, because it would take a new function in `SceneRenderer`, one that
writes a material's numbers a second time. (It would have to wait for the graphics card as
well, because both frames in flight read that buffer.)

</details>

### The viewer asks the mesh

`AddBumps` has to know which material it is working on. In `UsdViewerDemo.h` it is declared anew:

```cpp
    InitializationResult AddBumps(uint32_t index, scene::Material& material);   // `index`: the material's number in m_scene
```

and the strength becomes a depth:

```cpp
    float m_bumpDepth    = 10.0f;   // mm, from black to white
```

In `Setup` the call hands it over:

```cpp
        if (auto result = AddBumps(material, source); !result) { return result; }
```

In `UsdViewerDemo.cpp` the first line of `AddBumps` changes in the same way. And inside,
this comes in place of `picture` and `map`:

```cpp
    const scene::TextureImage& picture = m_scene.GetTexture(color);
    glm::vec2 metres(0.0f);   // that one picture covers: the first mesh that wears the material decides
    for (uint32_t mesh = 0; mesh < m_scene.MeshCount() && metres.x == 0.0f; ++mesh)
    {
        metres = scene::metresPerPicture(m_scene.GetMesh(mesh).data, index);
    }
    if (metres.x == 0.0f || metres.y == 0.0f) { return InitializationResult::success(); }   // nothing wears it
    Log::info(std::format("{}: a picture covers {:.3f} x {:.3f} m.", material.name, metres.x, metres.y).c_str());

    const glm::vec2 metresPerTexel = metres / glm::vec2(picture.width, picture.height);
    const scene::TextureImage map = scene::normalMapFromHeights(scene::heightsFromColor(picture), picture.width,
                                                                picture.height, metresPerTexel, 0.001f * m_bumpDepth);
```

And in `DrawPanel` the slider becomes:

```cpp
        pf::debug_panels::sliderFloat("Bump depth", &m_bumpDepth, 0.0f, 120.0f, "%.0f mm");
```

### Checkpoint 15: millimetres

Build the program, open `BumpTest.usda`, and switch the box on. The log says:

```text
Bark: a picture covers 0.750 x 4.000 m.
DomesHeights: a picture covers 0.256 x 0.256 m.
```

**Work it out, before you touch the slider:**

1. The domes have 256 texels on 0.256 m. Which **Bump depth** makes half balls of them?
2. Whoever painted the bark made its furrows 15 mm deep. In the picture the bottom of a
   furrow has a brightness of about 52, and the top of a ridge about 183. Which depth from
   black to white fits that?

<details>
<summary>Check your answers</summary>

1. A texel is 1 mm. The radius of a dome is 28 of them, so 28 mm.
2. From 52 to 183 are 131 of 255 steps, so a little more than half: 0.51. If that is 15 mm,
   all of it is 15 / 0.51 = 29 mm.

So one setting serves both. The bark and the domes have nothing in common but metres, and
metres are enough.

</details>

Set it to 28, and look at both: at the domes in "Normals", and then at the bark in "Lit",
with the sun at 20 and 70. Beside your board hangs the one with the true normals.

---

## 18. A real rock

Open `RockTest.usda`. This rock stands somewhere in the world. Somebody took many
photographs of it, from many places, and a program worked out its shape from them. (That is
called **photogrammetry**.) Three boards show the same piece of it, from left to right:

- `RockMeasured` has the color, and the normals that were *measured*.
- `RockHeights` has the measured *heights* in place of a color. Your function makes its map
  out of them.
- `RockColor` has only the color. So it gets everything that this page has guessed.

Leave the box on, and set **Bump depth** to 120. **Predict:** in "Normals", which of the
boards will look alike? Then choose it.

<details>
<summary>Check your prediction</summary>

The first two. The third one looks like sand, and nothing on it reminds you of the rock.

![RockTest.usda in the view "Normals", three boards side by side. The first two show the same rock, with the same slabs, cracks and one long, curved ledge, in soft blues and violets. The third is covered evenly with fine grains of every color, and no crack or ledge can be made out.](images/15-three-rocks.jpg)

</details>

**Work it out:** `NormalMap.cpp` has a function that makes heights, and one that makes
normals out of them. Which of the two is to blame for the sand? What does the board in the
middle say to that?

<details>
<summary>Check your answer</summary>

Neither. The board in the middle goes through both of them, as the third one does, and it
comes out right. What is different is what went in. There it was heights, and here it is a
color. So the fault is in no line of your code. It is the guess itself: that a color says
how deep a place is.

</details>

**Try it the other way round.** On this rock, maybe, what is bright lies deep. For one run,
put `1.0f -` before the brightness in `heightsFromColor`. Is it better? Then take it out
again.

<details>
<summary>What you see</summary>

Other sand. On this rock the brightness has nothing to do with the depth, neither one way
nor the other. (And the board in the middle is wrong now, too. Its heights were right, and
you have turned them round.)

</details>

### In numbers

For every texel you can ask for the angle between the normal in your map and the true one.
This is the mean of all of them:

| The map | The bark | The rock |
| --- | --- | --- |
| None, a flat board | 27.1° | 18.0° |
| Out of the color, 30 mm deep | 10.5° | 40.8° |
| The other way round, 30 mm | 52.7° | 40.6° |
| Out of the measured heights, 120 mm | | 5.6° |

On the bark the guess is far better than nothing. On the rock it is far worse than nothing.

**Work it out:** why is it so good on the bark? Who has decided how dark the furrows are?

<details>
<summary>Check your answer</summary>

Its painter. This bark was painted from heights, and the painter (a script) made dark what
lies deep, as a cloudy sky would do it. Your function only takes that back.

The colors of the rock come from the stone, and from what grows on it. And often the light
is taken out of such pictures on purpose, so that they look right in the light of any scene.
Then the shade in the cracks is gone with it. (Whether that was done here, nobody has said.
What is measured is only that the two do not go together.)

</details>

### A birch, and two scenes of your own

**Work it out:** you have the picture of a birch. Its bark is white and smooth. Short black
lines run across it, and here and there is a black patch. Near the ground the white ends.
There the bark is black, and full of deep cracks. You give it to your function, 30 mm deep.
What does that make of the lines and the patches? What of the foot?

![The bark of a birch, laid out flat. The upper part is nearly white, with many short, thin, dark lines from side to side and two black patches with the shape of a bird's wings. Below it, diamonds of black, rough bark break through the white, and the lowest third is all black, with cracks from top to bottom.](images/15-birch-bark.jpg)

**Where would this birch look better without your map?**

<details>
<summary>Check your answer</summary>

Every line becomes a ditch, and every patch a hole, where there is none. At the foot the
cracks become cracks. This bark was painted from heights, too, so both can be measured:

| Part of the bark | No map | Your map |
| --- | --- | --- |
| The white part | 3.0° | 13.6° |
| The black foot | 40.0° | 19.6° |

So the white part is better without it, and the foot is better with it. Above, black is only
a color. Below, black is deep. The picture does not say which is which. You know it, because
you know what a birch is.

</details>

**A guess like this can go wrong in two ways.** The white part of the birch shows one of
them. **What is the other?** Find both in your own scenes, in "Lit", with the box on, at 30
mm:

1. in `MaterialTest.usda`, on the floor;
2. in `BumpTest.usda`, on the green moss at the foot of the two boards.

<details>
<summary>Check what you found</summary>

1. Each pale square stands 16 mm above the dark ones, with steep edges. *Dark, and not deep.*
2. The furrows go on under the moss, as the board in the middle shows. But the moss covers
   the ditches, too, and there it is much less dark than bare bark would be. So your furrows
   come out half as deep. *Deep, and not dark.* In the moss your map is off by 20°, twice as
   much as beside it.

And the leaf in `MaterialTest.usda` has stayed flat. Its picture is the same green
everywhere. Its shape is in the alpha, and nobody asks that.

</details>

**One more, on paper.** You photograph a wall on a sunny day, with the sun at the left. What
does your function make of a ridge in it?

<details>
<summary>Check your answer</summary>

Its left side is bright, so it counts as high. Its right side is dark, so it counts as deep.
The ridge becomes a step. And the shadow beside it becomes a ditch. So take such photographs
under a cloudy sky.

</details>

### What to do with a picture, then

1. If it comes with normals or heights that were measured, take those.
2. If you have made it yourself, out of heights, make the normals out of the same heights.
   The board in the middle of `BumpTest.usda` has its map from there.
3. Guess only when there is nothing else. Then look at it in a low light, beside a
   photograph of the real thing, and keep it shallow. A map that is too flat looks a little
   dull. One that is too deep looks wrong.

<details>
<summary>How others go on from here</summary>

- **More neighbors.** For each slope take six texels, three on either side, and not two. The
  filters of Sobel and Scharr give them different weights. Microsoft's DirectXTex, a tool in
  wide use, counts them alike. On this bark the guess is then 9° off, and not 10°. Nearly
  all of the error is in the heights, and there it stays.
- **Several sizes.** Blur the heights once a little and once a lot, and add up what is fine
  and what is coarse, each with its own weight. With weights found by hand, 7° on this bark.
- **A second photograph.** Glencross, Ward and others take one under the cloudy sky, and one
  with a flash. The flash shows the color without the shade. One divided by the other leaves
  the shade alone.
- **A compute shader.** Every texel can be worked out on its own, so this is work for a
  graphics card (Chapter 20). The map would then follow the slider while you drag it.

</details>

### Checkpoint 16: the guess, weighed

Nothing is typed, and the `1.0f -` is out again. **When would you switch this box on, and
when would you leave it off?** Say it in two sentences.

<details>
<summary>Compare your two sentences</summary>

On, where dark means that little of the sky gets in: bark, a dry stone wall, a cobbled
street on a cloudy day. Off, where dark means something else: paint, a stain, something that
grows there, or the shadow of one lamp.

</details>

If you have not planted the island yet, go on to the [exit check](#exit-check). Section 19 will wait.

---

## 19. The island's trees

**Read this after [Chapter 39](39-Plants.md).** If you have not done sections 15 to 17 yet, do them
first. They fit into the later program as well.

In **Horizon**, press **Wood**, and fly to the trunk of a near oak. Stop where its sunny
side ends. It is the trunk of section 14 once more: bark that is printed on a pipe.

Your function makes the map. The question is how it gets into Chapter 39's shader.

**Work it out:** a leaf pipeline binds the material's own descriptor set at set 2.
`Leaf.frag.glsl` reads two of its eight bindings. What lies at the one for the normal map,
if a material has none? And what does it cost to declare it in the shader? (Think of Chapter
39's limit for samplers.)

<details>
<summary>Check your answer</summary>

The white texel: `AddMaterial` fills all eight (section 7). And it costs nothing new. There
is no other set to bind, and what counts for the limit is what the *layout* holds. The
layout stays as it is.

</details>

### A map for the bark

Three materials get one: the oak's bark, the pine's, and that of the bushes, whose stems
wear the oak's picture. This time the size of the picture is a constant. The script that
wrote the trees has laid it out for a trunk, 0.75 m × 4 m. Your `metresPerPicture` is right
for a mesh that wears its picture in one size, as the boards and the trunk of section 17 do.
For the whole oak it gives the mean, 0.44 m × 2.09 m, because on a thin branch the same
picture is laid smaller.

Is the map wrong on such a branch, then? No. A map holds slopes and no depths. The same
slopes over a shorter way make a shallower furrow, and that is what a thin branch has.

The depth is a constant, too, and one for both trees: 20 mm. For the oak alone it would be
section 17's 29. But at 30 mm the pine's map is 15° off, and at 20 mm both are 12° off.

In `HorizonDemo.cpp`, with `"PillowFort/Scene/NormalMap.h"`, above `RegisterProps`:

```cpp
// Chapter 15 section 19: how many metres of a trunk one picture of bark covers, across and up, and how many metres it is
// from black to white. This depth suits the oak's bark and the pine's alike.
constexpr glm::vec2 BARK_PICTURE{ 0.75f, 4.0f };
constexpr float     BARK_DEPTH = 0.020f;

// Chapter 15 section 19: gives a bark a normal map, made out of its picture.
InitializationResult HorizonDemo::AddBarkBumps(const scene::TextureImage& picture, scene::Material& bark)
{
    const glm::vec2 metresPerTexel = BARK_PICTURE / glm::vec2(picture.width, picture.height);
    const scene::TextureImage map = scene::normalMapFromHeights(scene::heightsFromColor(picture), picture.width,
                                                                picture.height, metresPerTexel, BARK_DEPTH);
    uint32_t uploaded = 0;
    if (auto result = m_sceneRenderer.AddTexture(map, uploaded); !result) { return result; }
    bark.normalTexture = {
        .image = uploaded,
        .wrapS = bark.baseColorTexture.wrapS,
        .wrapT = bark.baseColorTexture.wrapT,
        .scale = glm::vec4(2.0f, 2.0f, 2.0f, 1.0f),
        .bias  = glm::vec4(-1.0f, -1.0f, -1.0f, 0.0f),
    };
    return InitializationResult::success();
}
```

In `RegisterProps`, in the loop over the materials, after the line with `picture`:

```cpp
        // Chapter 15 section 19: bumps for a bark that has a picture. In a copy: the scene keeps what the file says.
        scene::Material copy  = source;
        const bool      bumps = source.name.ends_with("Bark") && source.baseColorTexture.image != scene::NO_TEXTURE;
        if (bumps)
        {
            if (auto result = AddBarkBumps(world.GetTexture(source.baseColorTexture.image), copy); !result) { return result; }
        }
```

`AddMaterial` gets `copy` now, in place of `source`. (`DescribeMaterial` still gets
`source`.) And at the end of the loop's body:

```cpp
        m_leafMaterials[uploaded].bumps = bumps;
```

Then a box, and a bit that tells the shader about it. In `HorizonDemo.h`, after `RegisterProps`:

```cpp
    InitializationResult AddBarkBumps(const scene::TextureImage& picture, scene::Material& bark);   // Chapter 15: section 19
```

in `LeafMaterial`, after `cutout`:

```cpp
        bool bumps  = false;   // Chapter 15 section 19: a bark, with a normal map of its own
```

and in `PlantSettings`, after `mipFix` (the finished engine starts with `true`):

```cpp
    bool         barkBumps       = false;   // Chapter 15 section 19: a normal map on the bark of the trees and the bushes
```

In `HorizonTypes.h`, after the last `FLAT_` line:

```glsl
#define FLAT_BUMPS   128u    /* Chapter 15 section 19: this bark has a normal map */
```

(64 is left out on purpose, because the finished engine uses it for something else. From 256
on every bit is free in your program. The finished engine has taken 256 and 512, too.) In
`BindLeafRun`, after the `if` with `FLAT_MIP_FIX`:

```cpp
    if (m_plantSettings.barkBumps && leaf.bumps) { flags |= FLAT_BUMPS; }   // Chapter 15 section 19
```

and in `DrawPlantControls`, after "Leaf-card trees":

```cpp
    ImGui::Checkbox("Bark bumps", &m_plantSettings.barkBumps);   // Chapter 15 section 19
```

### Two ways to a tangent

The map is there. But its directions are those of the picture. To turn them into the world
the fragment shader needs a tangent, and none arrives: Chapter 39's vertex shaders hand on a
place, a normal and `uv`.

**Work it out:** it is not far away. Every vertex of every mesh has carried a tangent since
section 10, those of the plants, too. No plant shader reads it. What would you have to
change, so that it arrives? Chapter 39 has two vertex shaders for plants. And in Chapter 56
the trees bend in the wind.

<details>
<summary>Check your answer</summary>

The pipelines need one more vertex attribute. Both vertex shaders have to read it, to turn
it with the plant, and to hand it on with its sign. In Chapter 56 there are two more of
them, and there it has to bend with the branch as well. It can be done, and it is a long
list for a little bark.

</details>

There is a second way, which changes the fragment shader alone. That is the one of this
page. A fragment shader knows its own pixel. **What can it find out about the one beside
it?**

<details>
<summary>Check your answer</summary>

`dFdx` says how much a value changes from this pixel to the next one on the right, and
`dFdy` the same downward (section 5). Of the place, that is a step along the bark, in
metres. Of `uv`, it is the same step in the picture.

Two steps along a surface, and what they are in the picture: section 10 had the same. There
they were two edges of a triangle.

</details>

<a id="ch15-bark-frame"></a>

### Attempt CH15-bark-frame: a frame for every pixel

In `Leaf.frag.glsl`, above `main`:

```glsl
vec3 barkNormal(vec3 N, vec3 n);
```

- `N` is the bark's normal, and `n` the direction out of the picture. The same direction in
  the world comes back, 1 long.
- e1 and e2 are `dFdx(worldPosition)` and `dFdy(worldPosition)`. The steps in the picture
  are `dFdx(uv)` and `dFdy(uv)`. Remember section 10's trap with `v`.
- You need only directions, and no lengths. So what do you need of the number below the line?
- Get B from the equations, too. `cross(N, T)` is not enough here. On most of the oak the
  bark lies mirrored. `tangent.w` says so, and it does not arrive either.
- Make both perpendicular to `N`, and 1 long.
- Far from the middle of the world, and very close to the bark, two pixels can have the same
  place, because a `float` cannot tell them apart. Then T or B is 0. Give back `N`.

**Acceptance:** on paper first. You look straight at a wall, so `N` is (0, 0, 1). The next
pixel on the right is 1 mm further to the right, and its `u` is larger by 0.001. The next
one below is 1 mm lower, and its `v` is larger by 0.001. Where must T and B point, and does
your function say the same? And if the picture is mirrored, so that `u` is *smaller* by
0.001? Then Checkpoint 17.

**Transfer:** in Chapter 56 the trees bend in the wind. The vertex shader does that. What
has to change in `barkNormal`?

<details>
<summary>Hint 1: section 10, without r</summary>

T points along dv2 e1 − dv1 e2, and B along du1 e2 − du2 e1. The number below the line is
du1 dv2 − du2 dv1. It only makes both longer or shorter, or it turns both of them round.

</details>

<details>
<summary>Hint 2: turned round</summary>

They are turned round if that number is negative. So multiply both by −1 then, and otherwise by 1.

</details>

<details>
<summary>Hint 3: <code>v</code> runs down</summary>

Each dv is minus the change of `uv.y`. Put that in. T changes its sign and the number below
the line does, too, so for T nothing happens. B does not change, but the number does. So B
gets turned round once more.

</details>

<details>
<summary>Worked solution: <code>barkNormal</code></summary>

```glsl
// Chapter 15 section 19: a normal out of the picture, turned into the world. The tangents of the plants' vertices do not
// reach this shader. So the picture's two directions come out of the step from one pixel to the next, in metres and in uv.
vec3 barkNormal(vec3 N, vec3 n)
{
    vec3  acrossP = dFdx(worldPosition), downP = dFdy(worldPosition);
    vec2  acrossU = dFdx(uv),            downU = dFdy(uv);
    float turned  = acrossU.x * downU.y - downU.x * acrossU.y < 0.0 ? -1.0 : 1.0;   // the determinant's sign
    vec3  T = turned * (downU.y * acrossP - acrossU.y * downP);   // where u grows
    vec3  B = turned * (downU.x * acrossP - acrossU.x * downP);   // up the picture: against v
    T -= N * dot(N, T);
    B -= N * dot(N, B);
    if (dot(T, T) == 0.0 || dot(B, B) == 0.0) { return N; }       // two pixels, one place: nothing to go by
    return normalize(normalize(T) * n.x + normalize(B) * n.y + N * n.z);
}
```

On paper: T is (1, 0, 0), to the right, and B is (0, 1, 0), up. With the mirrored picture T
is (−1, 0, 0), because `u` grows to the left there. And B is still (0, 1, 0). `cross(N, T)`
would be (0, −1, 0). Then light from above would look as if it came from below.

**The transfer.** Nothing. When the fragment shader sees `worldPosition`, the tree is bent
already. The steps from pixel to pixel are steps along the bent trunk. That is what this way
is good for.

</details>

### The light gets it

`Leaf.frag.glsl` reads the map, below `baseColorTexture`:

```glsl
layout(set = 2, binding = 3) uniform sampler2D normalTexture;      // Chapter 15 section 19: a bark's bumps
```

and in `main`, the lines from `vec3 N` to the end of its `if` become:

```glsl
    vec3 N   = normalize(worldNormal);
    vec3 lit = N;   // the normal that the light meets; the shadow goes by N
    if ((draw.flags & FLAT_LEAF) == 0u)
    {
        N  *= gl_FrontFacing ? 1.0 : -1.0;
        lit = N;
        if ((draw.flags & FLAT_BUMPS) != 0u)   // Chapter 15 section 19: a bark
        {
            lit = barkNormal(N, (texture(normalTexture, uv) * material.normalMap.scale + material.normalMap.bias).xyz);
        }
    }
```

(Chapter 39 reads its picture before everything else, so that every pixel of the 2 × 2 still
runs. This read stands in two `if`s. It may, because the flags are the same for the whole
draw, and no pixel of bark is ever thrown away.)

In the line that calls `lightAt`, its first value is `lit` now, and no longer `N`.
`sunShadow` still gets `N`. **Why?**

<details>
<summary>Check your answer</summary>

The shadow is looked up a little way along the normal, so that a surface does not shade
itself (Chapter 17, section 9). With a bumpy normal that place would jump from texel to
texel, to all sides. The bark would be covered with specks of shadow that belong to nothing.
The bumps are in the light alone.

</details>

### Checkpoint 17: bark

Build, press **Wood**, and go back to the oak's trunk. Open **Plants**, and tick **Bark bumps**.

- The trunk has furrows, and their bright walls are on the side of the sun. Walk round it.
- On a thin branch they are finer.
- Press **Pines**, and look at one of those. The stems of the bushes have changed, too.
- Nothing else has: no leaf, no shadow, and not the ground. If the leaves have changed, look
  at the bit in `BindLeafRun`.

![The trunk of an oak on the island from close by, twice. On the left its bark is smooth, with dark stripes. On the right it has furrows, with bright walls on the side of the sun, and dark ones on the other.](images/15-island-bark.jpg)

---

## Exit check

Run the viewer with validation on, under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] `TutorialNormalMapTests` passes at stage 2.
- [ ] `BumpTest.usda`, with the box on, at 28 mm: both boards with domes look the same in
      "Normals", but for the thin rings. On all three pieces of bark the bright walls change
      sides when the sun does.
- [ ] `RockTest.usda`, at 120 mm: the first two boards look the same in "Normals".
- [ ] With the box off, every file looks as it did at the end of page 2.
- [ ] Use the box and the slider, open another file, resize the window, close the program:
      validation stays silent.
- [ ] After section 19: with **Bark bumps** off, the island looks as it did before.

Next: [16 — Lights](16-Lights.md)

(After section 19 you go on with [Renderer convergence](RendererConvergence.md), before Chapter 40.)

## If something goes wrong

| What you see | Where to look |
| --- | --- |
| With the box on, everything leans to one side, even what should be flat | `scale` and `bias` are missing in `AddBumps` |
| The furrows are lit on the wrong wall, on your boards only | `right` has the wrong sign |
| The test: `a ramp up to the top ... is 128 218 218` | `up` has the wrong sign. The row above is `y - 1` |
| The test: `is 37 127 217` | The cast cuts off. Add 0.5 before it |
| The test: a ramp `is 13 128 185` | The two neighbors are two texels apart, so take half |
| The test: only `a roof from the top to the bottom` fails | `y - 1` without a sign. Write `y + height - 1` |
| `TutorialNormalMapTests` is not there | The projects were generated without `--tutorial-tests` |
| At stage 2 the test does not build: `metresPerPicture` is unresolved | The attempt of section 17 comes first |
| No line `a picture covers` in the log | The box is off, or the material brings normals of its own |
| The log: `a picture covers 75.000 x 400.000 m`, and hardly any bumps | The file is in centimetres, or a node has a scale. `metresPerPicture` goes by the mesh's own numbers |
| After Chapter 22: with the deferred path, the picture is gone after a click on the box | `Resize` is missing in `RebuildSceneResources` |

---

## Sources

- M. Glencross, G. Ward, F. Melendez, C. Jay, J. Liu and R. Hubbold, ["A Perceptually
  Validated Model for Surface Depth Hallucination"](http://www.anyhere.com/gward/papers/DepthHallucination2008.pdf), ACM Transactions on Graphics 27(3),
  2008: that a place under a cloudy sky is as bright as it sees sky, that one picture alone
  does not settle a shape, and the second photograph with a flash. People could not tell
  such guesses from a laser scan. So a guess can look right without being right.
- J. Cohen, M. Olano and D. Manocha, ["Appearance-Preserving Simplification"](http://gamma.cs.unc.edu/APS/APSlossy.pdf), SIGGRAPH
  98: a normal map made from a surface that one *has*, and that it leaves the outline alone.
- Pixar, [*UsdPreviewSurface Specification*](https://openusd.org/release/spec_usdpreviewsurface.html): `scale`, `bias` and `raw` for a normal map
  with 8 bits.
- MaterialX, [*Standard Nodes*](https://github.com/AcademySoftwareFoundation/MaterialX/blob/main/documents/Specification/MaterialX.StandardNodes.md): the node `tiledimage`, which knows how large its picture
  is in the world.
- Microsoft, DirectXTex, [`ComputeNormalMap`](https://github.com/Microsoft/DirectXTex/wiki/ComputeNormalMap): a tool in wide use. It takes six neighbors
  for each slope, goes on at the opposite edge as yours does, and has a strength without a
  unit.
- Unity, ["Photogrammetry in Unity: making real-world objects into digital assets"](https://unity.com/blog/engine-platform/photogrammetry-real-world-objects-into-digital-assets): that
  lighting is removed from such pictures.
- ambientCG, [Rock 045](https://ambientcg.com/view?id=Rock045), under the CC0 licence: the rock. `THIRD_PARTY_NOTICES.md` says
  what was cut out of it.

`Assets/Scenes/make_bump_test.py` writes both scenes, the picture of the domes, and the true
normals of the bark. You do not need to run it.
