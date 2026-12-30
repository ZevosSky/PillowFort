# 37 — Objects at a Distance, page 3: shadows, timers, and a real model

**Chapter 37's pages:** [1. Part 1 — Objects on the ground](37-Objects-At-A-Distance.md) · [2. Parts 2 and 3 — Levels
of detail, and trees](ObjectsLevelsAndTrees.md) · **3. Part 4 — Shadows, timers, and a real model**.

[Page 2](ObjectsLevelsAndTrees.md) ended with a wood that comes along wherever you fly
([section 7](ObjectsLevelsAndTrees.md#7-a-pool-of-near-trees)). But the trees stand on the grass as if somebody had put them on a photograph:
none of them throws a shadow.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 17, in section 8 | Chapter 17's shadows, in this demo | Shadows, and two things that are wrong with them |
| 18, end of section 8 | How far they reach, and who throws them | Shadows that stay |
| 19, end of section 9 | Five marks in the frame | What each part of it costs |
| 20, end of section 10 | Nothing | Trees that somebody else has made |

---

<a id="objects-shadows"></a>

# Part 4 — Shadows, timers, and a real model (sections 8–10)

## 8. Shadows near the camera

### The shadow pass comes into this demo

Everything is there already, from Chapters 17 and 19. `PrepareDraws` takes a second list
with the things that throw shadows. `RecordShadows` draws them into four depth images, the
cascades. And `sunShadow` in `Shadows.glsl` says how much of the sun reaches a point.

The shadow pass needs a lens and settings. In `HorizonDemo.h`, below `m_propSettings`:

```cpp
    scene::Camera                   m_shadowCamera;
    vulkan_graphics::ShadowSettings m_shadowSettings;
```

It gets an ordinary lens, with your angle and from 0.1 to 500 m. At the end of the constructor:

```cpp
    // Chapter 37 section 8: the same field of view, Chapter 10's standard depth from 0.1 to 500 m.
    m_shadowCamera                = scene::Camera{ .verticalFov = m_camera.verticalFov, .nearPlane = 0.1f, .farPlane = 500.0f };
```

(Your own lens would do, too. The shadow maps never see your reversed projection, and they
stop at `maxDistance` in any case, as Chapter 35, section 8 says. But so it stands in one
place what they work with.)

`Update` shows Chapter 17's window, below `DrawPanel`:

```cpp
    vulkan_graphics::drawShadowPanel(m_shadowSettings);   // Chapter 37 section 8: Chapter 17's window
```

And who throws shadows? For now everything that you see. In `Record` the list goes in twice:

```cpp
    // Chapter 35 section 3: the plates, sorted and batched into this slot's instance buffer, before anything
    // binds set 0. Chapter 37: the props with them, and, for now, the same once more as shadow casters.
    if (auto result = m_sceneRenderer.PrepareDraws(frame.frameIndex, m_draws, m_draws); !result) { return result; }
```

Right below that, and before the sky, the shadows are drawn:

```cpp
    // Chapter 37 section 8: the props' shadows, fitted to the shadow camera's ordinary depth, not to the
    // reversed 200 km lens, outside the scene pass.
    if (auto result = m_sceneRenderer.RecordShadows(commandBuffer, frame.frameIndex, m_shadowCamera, frameData.view, aspect,
                                  SUN_TRAVEL, m_shadowSettings); !result) { return result; }
```

### The light learns about the shadows

`HorizonShading.glsl` gets the include that has `sunShadow`. Its beginning, down to the include:

```glsl
// Shaders/Horizon/HorizonShading.glsl - Chapter 37 section 2: the light and the haze every surface of the
// Horizon demo shares: Chapter 36's ground and sea, and the objects that stand on them. An include: the
// including shader has included FrameBlock.glsl first. Declares set 0 bindings 3, 4 (through Shadows.glsl),
// 10 and 11.
#ifndef PF_HORIZON_SHADING_GLSL
#define PF_HORIZON_SHADING_GLSL

#include "Shadows.glsl"   // Chapter 17: sunShadow, from set 0 bindings 3 and 4
```

**Write `lightAt` once more.** It gets a second parameter, `float sunLit`. That is 1 in the
sun and 0 in the shadow. What do you multiply by it? What would the shadows look like if you
multiplied everything?

<details>
<summary><code>lightAt</code></summary>

```glsl
// Chapter 36 section 4: Chapter 11's light, for a matte surface facing N: the sun, whose sunColor is already
// E / pi, and the light from everywhere else, which is Chapter 24's sky when it lights the scene. Chapter 37
// section 8: `sunLit` is how much of the sun reaches the surface, sunShadow's 1 lit to 0 in shadow.
vec3 lightAt(vec3 N, float sunLit)
{
    vec3 ambient = frame.ambientMode == AMBIENT_SKY ? texture(skyDiffuse, N).rgb : frame.ambientColor.rgb;
    return frame.sunColor.rgb * max(dot(N, -frame.sunDirection.xyz), 0.0) * sunLit + ambient;
}
```

Only the light of the sun. A place in the shadow still sees most of the sky. If you multiplied
everything, the shadows would be black.

</details>

`sunShadow(position, normal, viewDepth)` wants the depth along the view, because by that it
chooses the cascade. In `Flat.frag.glsl`, in place of the line with `lightAt`:

```glsl
        float viewDepth = -(frame.view * vec4(worldPosition, 1.0)).z;
        color *= lightAt(N, sunShadow(worldPosition, N, viewDepth));   // section 8: sunShadow
```

The ground needs it twice, for the land and for the water. In `Terrain.frag.glsl` the head
of `waterColor`, with its comment, becomes

```glsl
// Chapter 36 section 10: water `depth` metres deep, seen along V (unit, toward the eye): the sky mirrored
// with Schlick's Fresnel, and the sun's glint (Chapter 30 section 10's lobe), over the water's body, which
// shows the sand below where it is shallow. Chapter 37 section 8: `sunLit`, the shadows on the water.
vec3 waterColor(float depth, vec3 V, float sunLit)
```

The glitter of the sun goes away in the shadow, and the light on the water gets less. Inside
`waterColor` these two lines take the place of the ones that begin alike:

```glsl
    vec3  mirror    = skyColor(R, skyOn, terrain.sky.rgb) + PI * frame.sunColor.rgb * lobe * sunLit;   // E

    vec3 light = lightAt(N, sunLit);
```

In `main`, everything from the comment above `vec3 color;` to the end of the `else`:

```glsl
    // Chapter 36 section 4: the ground, lit; its section 10: or water, where the ground is below sea level.
    // Chapter 37 section 8: the sun's light in the objects' shadows (Chapter 17), out to the shadows' distance.
    float viewDepth = -(frame.view * vec4(worldPosition, 1.0)).z;
    vec3  color;
    if (groundHeight < 0.0)
    {
        color = waterColor(-groundHeight, V, sunShadow(worldPosition, vec3(0.0, 1.0, 0.0), viewDepth));
    }
    else
    {
        vec3 N = normalize(vertexNormal);
        color  = groundAlbedo(groundHeight, N.y) * lightAt(N, sunShadow(worldPosition, N, viewDepth));
    }
```

**Which barrier do you have to add**, so that these two shaders can read the shadow maps?

<details>
<summary>Check your answer</summary>

None. The second barrier of Chapter 17, section 5 makes the maps ready for *every* fragment
shader. The exit check has a test for that.

</details>

### Checkpoint 17: what is wrong with these shadows?

Build, and click **Wood**. The sun stands on your left, so each tree throws a shadow to the
right, and the trunks are dark under their crowns. Two things are not right yet.

1. How far do the shadows go? Open the window **Shadows**, and drag **Distance (m)** to 250,
   and then to 500. What gets better? And what happens to the shadows 150 m away from you?
2. Choose a tree near the left border whose shadow you can see. Turn slowly to the right, until the
   tree has left the picture. What happens to its shadow?

<details>
<summary>What you see</summary>

1. They end 120 m away, in the middle of the wood. That was enough for the rooms of Chapter
   17. With more distance they reach farther, but the same four images have to cover more
   ground. 150 m away, one pixel of a shadow image is 29 cm wide with 250 m, and 58 cm with
   500. So the shadows there get coarse. 250 m is a fair middle.
2. It goes away together with the tree, although the place where it lay is still in the picture.

</details>

### How far

The number goes below `LEVEL_COLORS`, and the line that uses it to the end of the constructor:

```cpp
// Chapter 37 section 8: how far the shadows reach. Chapter 17's 120 m covers a room or a garden; here the
// objects are trees and houses, seen from tens of metres up.
constexpr float SHADOW_DISTANCE = 250.0f;   // metres

    m_shadowSettings.maxDistance  = SHADOW_DISTANCE;
```

The four cascades end 13, 29, 66 and 250 m away now. The first one is still fine enough for
the shadow of a trunk.

### Who throws a shadow

The list of what you see is the wrong one for shadows. **Work it out:** which things can
throw a shadow into your picture? Must they be in the picture? And how far away can they be,
if shadows are drawn up to 250 m from you?

<details>
<summary>Check your answer</summary>

A thing can stand beside you or behind you, and its shadow lies in front of you. So whether
you see it does not matter.

It can also be more than 250 m away, if its shadow is long enough to reach back. Chapter 17 has a
number for that, `casterReach`: 200 m. Together that is 450 m, and what is farther away is left out.

</details>

<a id="ch37-a-shadow-budget-separate-from-view-reach"></a>

### Attempt CH37-a-shadow-budget-separate-from-view-reach: a list of its own

Write `Props::CollectDraws` so that it fills two lists. In `Props.h`:

```cpp
    // Section 2: what the camera sees, culled (Chapter 12, section 10). Section 8: what casts shadows, every
    // object shown within `casterReach` metres of the camera, unculled.
    void CollectDraws(const scene::Frustum& frustum, glm::vec3 camera, float casterReach,
                      std::vector<scene::DrawItem>& draws, std::vector<scene::DrawItem>& casters) const;
```

- `draws` is what the camera sees, as before.
- `casters` is every object that is shown, wherever you look, but only if its node is not
  farther than `casterReach` from `camera`. (`Record` will hand in the 450 m.)

Each object keeps the level that it has for you. So a box far away throws the shadow of a box.

In `HorizonDemo.h` the second list goes below `m_draws`:

```cpp
    std::vector<scene::DrawItem>   m_casters;
```

**Acceptance:** Checkpoint 18.

**Transfer:** How long is the shadow of the keep on flat ground? It is 86 m high, and the
sun stands 35° high (tan 35° = 0.7). Are Chapter 17's 200 m enough for that? And now think
of the place where this keep stands.

<details>
<summary>Hint 1: everything that is shown</summary>

`m_scene.CollectDraws(list, nullptr)` takes no frustum, so it does not ask what the camera sees.

</details>

<details>
<summary>Hint 2: where a draw is</summary>

The last column of its matrix is its place: `item.world[3]`.

</details>

<details>
<summary>Hint 3: to throw out what is too far</summary>

`std::erase_if(list, test)` takes everything out of a vector for which the test is true.

</details>

<details>
<summary>Worked solution: <code>CollectDraws</code>, and its call</summary>

```cpp
void Props::CollectDraws(const scene::Frustum& frustum, glm::vec3 camera, float casterReach,
                         std::vector<scene::DrawItem>& draws, std::vector<scene::DrawItem>& casters) const
{
    m_scene.CollectDraws(draws, &frustum);   // Chapter 12: each shown level's mesh, culled by its box
    m_scene.CollectDraws(casters, nullptr);  // section 8: unculled, as Chapter 17's casters are
    std::erase_if(casters, [&](const scene::DrawItem& item) {
        return glm::distance(glm::vec3(item.world[3]), camera) > casterReach;
    });
}
```

In `Record` both lists are filled:

```cpp
    m_props.CollectDraws(scene::frustumFromViewProjection(frameData.viewProjection), m_cameraTransform.translation,
                         m_shadowSettings.maxDistance + m_shadowSettings.casterReach, m_draws, m_casters);
```

and `PrepareDraws` gets each of them, in place of the call that you wrote for now:

```cpp
    // Chapter 35 section 3: the plates, sorted and batched into this slot's instance buffer, before anything
    // binds set 0. Chapter 37: the props with them, and the shadow casters.
    if (auto result = m_sceneRenderer.PrepareDraws(frame.frameIndex, m_draws, m_casters); !result) { return result; }
```

**The transfer.** 86 / 0.7 is 123 m, and 200 m would be enough for that. But the keep stands
on the highest summit, above a cliff. Most of its shadow goes out over the edge and falls
into the valley, more than 600 m away. If you are there, the keep is too far away to be in
the list, and its shadow is missing. How far a shadow reaches is up to the ground, too.

</details>

### Checkpoint 18: they stay

Build, click **Wood**, and turn slowly once more. The shadow stays when its tree leaves the
picture. And the shadows reach farther into the wood, and fade out 250 m away.

Two things are missing on purpose:

- **Farther than 250 m away nothing has a shadow.** A house there stands in the full sun.
- **The land throws no shadow at all.** With the sun 35° high, a ridge 500 m above its
  valley would throw a shadow 700 m long. Here the valley is bright to its bottom. The
  ground is not in the list, because it is not made of objects.

Have you typed [Chapter 62](62-Better-Clouds.md)? Then the clouds can shade this island, too, also far
beyond those 250 m. Give this demo the viewer's two lines for that ([section 7](BetterCloudsTheirShade.md#7-ask-it-wherever-the-sun-is-asked)):
`SetCloudShadeMap` in `Setup`, below `SetImageBasedLighting`, and `WriteCloudShade` in `Record`,
below `m_sky.Update`. Without them nothing gets dark here when you tick **Shade on the ground**.

---

## 9. What each pass costs

### Where the time goes

**Predict:** one frame in **Wood**. Which of these takes longest, and which is next: the
sky, the ground, the trees, the trees' shadows, or `Props::Update` and `CollectDraws` on the
CPU?

You can measure the last one already. For the others, Chapter 24's `GpuTimestamps` puts
marks into the frame. When the graphics card has finished everything above a mark, it writes
down the time. Between two marks lies one part of the frame.

`HorizonDemo.h` gets an include, a member next to `m_draws`, and one next to the shadow's settings:

```cpp
#include "PillowFort/VulkanGraphics/GpuTimestamps.h"

    vulkan_graphics::GpuTimestamps m_timestamps;

    std::array<double, 4>           m_timings{};               // milliseconds: shadows, sky, terrain, objects
```

`Setup` ends with this, in place of its last line:

```cpp
    // Chapter 37 section 9: five timestamps a frame (Chapter 24's class).
    return m_timestamps.Initialize(m_context.vulkan, 5);
```

and `Teardown` begins with

```cpp
    m_timestamps.Shutdown();                                                     // Chapter 37 section 9
```

<a id="ch37-five-marks"></a>

### Attempt CH37-five-marks: where the marks go

`m_timings` has four numbers: the shadows, the sky, the ground, and the objects. Put five
marks, 0 to 4, into `Record`, so that each of these parts lies between two of them. What you
have:

- `m_timestamps.Write(commandBuffer, frame.frameIndex, n)` puts mark *n* into the frame.
- `m_timestamps.Reset(commandBuffer, frame.frameIndex)` makes all marks of this frame slot
  free again.
- `m_timestamps.Read(frame.frameIndex)` fetches what this slot has measured the last time.
  It returns false if there is nothing yet.
- `m_timestamps.Milliseconds(a, b)` is the time between two marks that have been fetched.

`smoothed` makes the numbers readable, as it does for the CPU's.

**Acceptance:** Checkpoint 19: four numbers, all greater than 0, and validation stays silent.

**Transfer:** You read the marks at the start of the frame that will write them again. Why
not at the end of the frame that has written them?

<details>
<summary>Hint 1: how many times each</summary>

The end of one part is the start of the next one. So four parts need five marks, and not eight.

</details>

<details>
<summary>Hint 2: what comes first</summary>

Fetch, then reset, then mark 0. A reset is not allowed inside the scene pass, but a mark is.

</details>

<details>
<summary>Hint 3: where the parts end</summary>

Look for `RecordShadows`, `clearDepth`, `m_terrain.Record` and the end of `RecordBatches`.
The bake of the sky and the start of the scene pass belong to the sky.

</details>

<details>
<summary>Worked solution: the five marks</summary>

Below `PrepareDraws`:

```cpp
    // Chapter 37 section 9: what this slot measured last time, then this frame's first timestamp.
    if (m_timestamps.Read(frame.frameIndex))
    {
        for (uint32_t pass = 0; pass < m_timings.size(); ++pass)
        {
            m_timings[pass] = smoothed(m_timings[pass], m_timestamps.Milliseconds(pass, pass + 1));
        }
    }
    m_timestamps.Reset(commandBuffer, frame.frameIndex);
    m_timestamps.Write(commandBuffer, frame.frameIndex, 0);
```

And then one line each, below `RecordShadows`, below `clearDepth`, below `m_terrain.Record`,
and below `RecordBatches`:

```cpp
    m_timestamps.Write(commandBuffer, frame.frameIndex, 1);
    m_timestamps.Write(commandBuffer, frame.frameIndex, 2);   // Chapter 37 section 9
    m_timestamps.Write(commandBuffer, frame.frameIndex, 3);   // Chapter 37 section 9
    m_timestamps.Write(commandBuffer, frame.frameIndex, 4);   // Chapter 37 section 9
```

**The transfer.** At the end of `Record` the graphics card has not even begun with this
frame. The CPU would have to wait for it. When the same slot comes round again, its fence
has been waited for, and the numbers are there.

</details>

To compare, you want to see the frame without the objects. In `PropSettings`, and in
`Record` above the lines for **Show levels**:

```cpp
    bool  drawObjects = true;    // section 9: off, the frame without them, to compare the timers with

    if (!m_propSettings.drawObjects)   // Chapter 37 section 9: the frame as Chapter 36 left it, for the timers
    {
        m_draws.clear();
        m_casters.clear();
    }
```

The panel gets a header for all this, closed at first. It goes to the end of
`DrawPropControls`. It has the line with **CPU ms** as well, so take out the one that you
wrote for now:

```cpp
    // Section 9, under a header of its own, closed at first: the frame without the objects, to compare with;
    // what the GPU spent on each pass, their sum, and what the props cost the CPU, each averaged.
    if (ImGui::CollapsingHeader("Times"))
    {
        ImGui::Checkbox("Draw objects", &m_propSettings.drawObjects);
        ImGui::Text("GPU ms  shadows %.2f  sky %.2f", m_timings[0], m_timings[1]);
        ImGui::Text("        terrain %.2f  objects %.2f", m_timings[2], m_timings[3]);
        ImGui::Text("        the four %.2f", m_timings[0] + m_timings[1] + m_timings[2] + m_timings[3]);
        ImGui::Text("CPU ms  props %.2f", m_propsMilliseconds);
    }
```

### Checkpoint 19: compare it with your prediction

Make a **Release** build. Click **Wood**, open **Times**, and wait until the numbers stand
still. (If the panel gets too long, scroll down.) Compare them with what you predicted.

Then untick **Draw objects**. Which numbers get smaller, and which stay?

<details>
<summary>What it was on one PC</summary>

An RTX 5070, 1920 × 1080, 4x MSAA, sun sky, preset **Full**, in milliseconds:

| **Wood** | shadows | sky | terrain | objects | the four | CPU, props |
| --- | --- | --- | --- | --- | --- | --- |
| with objects | 0.04 | 0.21 | 0.13 | 0.02 | 0.40 | 0.62 |
| without | 0.02 | 0.21 | 0.15 | 0.00 | 0.38 | 0.66 |

The CPU takes longer to choose the levels than the graphics card needs for all four parts.
To draw the trees is the cheapest part of all. If this frame had to get faster, `Update` and
`CollectDraws` would be the place to begin.

Without objects the shadow pass still clears its four images. And the CPU's part stays, because the
lists are emptied only after the clock has stopped.

</details>

<details>
<summary>What these numbers do not tell</summary>

A mark says when everything above it was finished. It does not say how long one part would take on
its own. A graphics card works on several things at the same time, so work of one part can lie
between the marks of another one. That is why the time of the ground can change when you switch off
the objects. To learn what something costs, switch it on and off, and look at the sum as well.

The four are not the whole frame. The end of the scene pass, the composite and the panels come after
the last mark.

</details>

<details>
<summary>If you want to compare with somebody else</summary>

Everything has to be the same: a Release build, 4x MSAA, the size of the window (the window
**Frame** shows it), the preset **Full**, the sun sky, and one of the five views.

**The target:** this demo shall make 60 frames in a second on an RTX 4060 Laptop, at 1920 ×
1080 and with 4x MSAA. That is 16.7 ms for a frame. In Chapters 38 and 39 you measure how
much of it they take. A graphics card inside a processor, such as a Radeon 890M, is measured, too,
but it need not reach that.

</details>

<a id="horizon-timing-intervals"></a>

<details>
<summary>The marks of the finished engine</summary>

Your time for a part is the difference of two neighboring marks. That is right as long as nobody
changes the order. If two parts change places, each time stands under the other one's name. Later
chapters add parts, and the finished program draws them in another order. So in its
HorizonDemo::Record (`Source/PillowFort/Demos/Horizon/HorizonDemo.cpp`) each part has two marks
of its own, one where it begins and one where it ends:

| Part | What it is |
| --- | --- |
| **Shadows and lean pass** | the leaning of the trunks (Chapter 56), and the shadows, those of the coast, too |
| **Planting** | planting ferns and bushes (Chapter 39) |
| **Sky pictures** | what the sky and the clouds get ready before the pass begins |
| **Objects** | the objects, and the leaves of the trees |
| **Understory draw** | the ferns and bushes |
| **Terrain** | the ground |
| **Far forest** | the pictures of the far trees (Chapter 40) |
| **Sky** | drawing the sky and the clouds |

The panel adds them up as **Measured passes**. The coast has four parts with marks of their own:
planting the grass, the waves, drawing the grass, and the water. In **Stats**, **Frame** shows all
twelve in one bar, with the whole frame beside them, three pieces of the engine's own (bloom,
exposure, curve and panels), and one for what has no name.

</details>

This is `Record` with everything that this chapter has put into it:

<details>
<summary>The whole of <code>Record</code></summary>

```cpp
InitializationResult HorizonDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;

    // Section 3: the camera, written now: after the fence wait, into this slot's buffer (Chapter 10 section 7).
    const VkExtent2D extent = frame.targets.extent;
    const float      aspect = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    shared::FrameData frameData = makeFrameData(scene::viewMatrix(m_cameraTransform.Matrix()),
        Projection(aspect), m_cameraTransform.translation, m_time, m_deltaTime);
    // Chapter 36 section 4: the light the terrain is shaded with: the sky's sun, and the sky as ambient light
    // when it is on and lights the scene (Chapter 24), else a constant.
    frameData.sunDirection   = glm::vec4(SUN_TRAVEL, 0.0f);
    frameData.sunColor       = glm::vec4(SUN_COLOR, 0.0f);
    frameData.ambientColor   = glm::vec4(FLAT_AMBIENT, 0.0f);
    frameData.ambientMode    = skyLightsScene(frame.sky) ? AMBIENT_SKY : AMBIENT_FLAT;
    if (auto result = m_sceneRenderer.WriteFrameData(frame.frameIndex, frameData); !result) { return result; }

    // Chapter 37: the props. The pool follows the camera, each takes its level and stands on the ground as it
    // is drawn now (sections 3, 4, 5, 7); then what the camera sees, and what casts shadows (sections 2, 8).
    const float screenScale = static_cast<float>(extent.height) / std::tan(0.5f * m_camera.verticalFov);
    const auto  propsStart  = std::chrono::steady_clock::now();   // Chapter 37 section 7: the props' CPU time
    m_props.Update(m_terrain, m_terrainSettings, m_ringCenter, m_cameraTransform.translation, screenScale,
                   m_propSettings);
    m_props.CollectDraws(scene::frustumFromViewProjection(frameData.viewProjection), m_cameraTransform.translation,
                         m_shadowSettings.maxDistance + m_shadowSettings.casterReach, m_draws, m_casters);
    const std::chrono::duration<double, std::milli> propsTime = std::chrono::steady_clock::now() - propsStart;
    m_propsMilliseconds = smoothed(m_propsMilliseconds, propsTime.count());
    if (!m_propSettings.drawObjects)   // Chapter 37 section 9: the frame as Chapter 36 left it, for the timers
    {
        m_draws.clear();
        m_casters.clear();
    }
    if (m_propSettings.showLevels)   // Chapter 37 section 5: each draw in its level's color
    {
        for (scene::DrawItem& draw : m_draws)
        {
            draw.material = m_levelMaterials[m_props.MeshLevel(draw.mesh)];
        }
    }
    if (m_showPlates)                // Chapter 36 section 1: the plates, while the panel shows them
    {
        m_draws.insert(m_draws.end(), m_plates.begin(), m_plates.end());
    }

    // Chapter 35 section 3: the plates, sorted and batched into this slot's instance buffer, before anything
    // binds set 0. Chapter 37: the props with them, and the shadow casters.
    if (auto result = m_sceneRenderer.PrepareDraws(frame.frameIndex, m_draws, m_casters); !result) { return result; }

    // Chapter 37 section 9: what this slot measured last time, then this frame's first timestamp.
    if (m_timestamps.Read(frame.frameIndex))
    {
        for (uint32_t pass = 0; pass < m_timings.size(); ++pass)
        {
            m_timings[pass] = smoothed(m_timings[pass], m_timestamps.Milliseconds(pass, pass + 1));
        }
    }
    m_timestamps.Reset(commandBuffer, frame.frameIndex);
    m_timestamps.Write(commandBuffer, frame.frameIndex, 0);

    // Chapter 37 section 8: the props' shadows, fitted to the shadow camera's ordinary depth, not to the
    // reversed 200 km lens, outside the scene pass.
    if (auto result = m_sceneRenderer.RecordShadows(commandBuffer, frame.frameIndex, m_shadowCamera, frameData.view, aspect,
                                  SUN_TRAVEL, m_shadowSettings); !result) { return result; }
    m_timestamps.Write(commandBuffer, frame.frameIndex, 1);

    // Chapter 35 section 7: Chapter 23's sky, baked again only if it changed, before the scene pass. Chapter
    // 28's clouds in it need the camera and the time.
    m_sky.Update(commandBuffer, frame.frameIndex, frame.sky,
                 { .sunDirection   = SUN_TRAVEL,
                   .sunIrradiance  = glm::pi<float>() * glm::vec3(0.90f, 0.85f, 0.80f),
                   .cameraPosition = m_cameraTransform.translation,
                   .time           = m_time });

    // Chapter 35 section 1: a pale horizon blue where nothing is drawn.
    const VkClearColorValue clearColor{ { 0.45f, 0.60f, 0.80f, 1.0f } };
    beginScenePass(commandBuffer, frame.targets, &clearColor);

    // Chapter 35 section 7: the sky first, while the depth is still the 1.0 the pass cleared it to. Its vertex
    // shader puts it at depth 1.0 and it tests LESS_OR_EQUAL, so it passes at every pixel; it writes no depth.
    m_sky.Draw(commandBuffer, frameData.view, frameData.projection);

    // Chapter 35 section 6: the far plane is depth 0. One clear inside the scope, and everything drawn after it
    // is tested against 0.
    clearDepth(commandBuffer, extent, 0.0f);
    m_timestamps.Write(commandBuffer, frame.frameIndex, 2);   // Chapter 37 section 9

    // Chapter 36 section 1: the ground, after the clear to 0, and before the plates.
    const bool skyOn = frame.sky.mode != SkyMode::Off;
    m_terrain.Record(commandBuffer, m_sceneRenderer, frame.frameIndex, m_terrainSettings, m_ringCenter, skyOn);
    m_timestamps.Write(commandBuffer, frame.frameIndex, 3);   // Chapter 37 section 9

    // Chapter 35 section 3: the plates, through Chapter 19's batches, with this demo's pipeline. Chapter 36
    // section 1: only while the panel shows them, since they would stand in the ground. Chapter 37: and the
    // props, lit, in the same batches.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_flatPipeline);
    m_sceneRenderer.BindFrameSet(commandBuffer, m_flatLayout, frame.frameIndex);
    m_sceneRenderer.RecordBatches(commandBuffer, frame.frameIndex, DrawList::Scene,
                                  [&](VkCommandBuffer cb, const DrawRun& run) {
        vkCmdSetCullMode(cb, run.doubleSided ? VK_CULL_MODE_NONE : VK_CULL_MODE_BACK_BIT);
        vkCmdSetFrontFace(cb, m_sceneRenderer.FrontFace(run));
        const FlatDraw draw{
            .baseColor = m_materialColors[run.material],
            .sky       = glm::vec4(FALLBACK_SKY, m_terrainSettings.hazeDistance),   // Chapter 37: the terrain's
            .flags     = m_materialFlags[run.material] | (skyOn ? FLAT_SKY : 0u),
        };
        vkCmdPushConstants(cb, m_flatLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(draw), &draw);
    });
    m_timestamps.Write(commandBuffer, frame.frameIndex, 4);   // Chapter 37 section 9

    endScenePass(commandBuffer);
    handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

</details>

---

## 10. A real model

### A tree that was made for something else

All your trees come from one script, and it was written for this demo. Most models are not.
This one is by Kenney, and anybody may use it for anything (CC0). It comes from the set
"Mini Arena". You have it already, in `ThirdPartyScenes/Kenney/`: the download in `source/`,
and the tree in the form that this demo wants, `MiniArenaTree.usda`.

A script has turned the one into the other (`convert_glb.py`, appendix B). It had to do
three things.

**1. Colors.** The tree has 330 triangles, and each takes its color from a small picture
with 35 shades. **Work it out:** `AddFlatMaterial` knows one color for each material. What
do 35 of them cost, when `RecordBatches` runs? What would you do?

<details>
<summary>Check your answer</summary>

Each material is a run of its own (Chapter 19, section 5). So one kind of tree would need 35
runs, with 35 push constants. The script puts shades together that are nearly alike, until
four are left: two for the leaves and two for the trunk.

</details>

**2. Both sides.** In 68 places an edge belongs to one triangle only, because the parts of
the tree do not quite close. **Work it out:** what would you see there if the backs of the
triangles were not drawn?

<details>
<summary>Check your answer</summary>

You would look through the gap into the tree, and out again on the other side. So the model is
`doubleSided`: nothing is culled (Chapter 11, section 7). That costs something, because the back of
the tree is drawn, too, behind its front.

</details>

**3. Simpler levels.** The file has only one version. For `LOD1` the script lays a grid of
cells over the tree, 1.25 m wide, and moves all corners in a cell to one point, their mean.

**Work it out:** three corners in one cell are 7.6, 7.9 and 8.5 m high. How high is the
point that is left? What becomes of a triangle that has two of these three corners?

<details>
<summary>Check your answer</summary>

8.0 m. Two corners of the triangle are at the same point now, so it has no area any more,
and it goes. Of 330 triangles 106 are left, and the outline of the tree is nearly the same.
This is called **vertex clustering**. There are better ways, but none is simpler. `LOD2` is
a double cone with 8 triangles, as for your broadleaf.

</details>

<a id="objects-shadows-checkpoint"></a>

### Checkpoint 20: Kenney's wood

**Work it out:** you want Kenney's trees in place of your broadleaves. What do you have to
change in the program?

<details>
<summary>Check your answer</summary>

Nothing. The program finds an asset by the name of its file, and in the file it looks for
three meshes with the names of the levels. So you put Kenney's file where yours is.

</details>

Copy `ThirdPartyScenes/Kenney/MiniArenaTree.usda` over
`Assets/Scenes/Horizon/Broadleaf.usda`. Build, so that the file is copied beside the
program, and start. (If nothing but such a file has changed, Visual Studio finds nothing to
build, and copies nothing. Chapter 13, section 6 has a way out.) The log says:

```text
Broadleaf.usda: imported 6 nodes, 3 meshes (444 triangles), 0 cameras.
```

Click **Wood**. The same trees stand in the same places, but they are Kenney's now, bright
green. Tick **Show levels**: red and yellow end nearer to you than before. **Why?**

<details>
<summary>Check your answer</summary>

Kenney's tree is as high as yours, but its crown is narrower. The ball around it has a
radius of 5.5 m in place of 7.4. So it is smaller on the screen, and each level ends a
quarter nearer to you.

</details>

When you have looked at it, put your own tree back. The next chapters plant it:

```text
git restore Assets/Scenes/Horizon/Broadleaf.usda
```

Then build once more, in the same way. If you forget it, Kenney's trees stand in the next
chapters, too.

Both trees are solid, with leaves like a lump of clay. In a real wood you see the sky between the
leaves. Chapter 39 makes such trees, and there the graphics card gets something to do.

---

## If something goes wrong

| What you see | What it can be |
| --- | --- |
| `No props` in the log, and an empty island | `Assets/Scenes/Horizon/` is not beside the program. A build copies it |
| `Horizon` does not start, because a mesh or a material "changed its index" | Something else was registered before the props. `RegisterProps` comes first in `Setup` (section 2) |
| A box in every house | More than one level is visible (sections 2 and 5) |
| Houses are black, or brighter than the ground | `RegisterProps` does not pass `true`, or the pipeline does not describe the normal (section 2) |
| Towers float, or houses far away are buried | `Update` asks `HeightAt` with the object's own place, or `HeightAt` reads only level 0 (section 4) |
| Things still jump back and forth between two levels | The margin has the wrong sign. To get coarser takes less than the line, to come back takes more (section 5) |
| No tree anywhere | There is no height map, or you are more than 600 m above the ground (sections 6 and 7) |
| No new trees come up as you fly | **Freeze levels** is on. A new tree begins hidden, and it stays so |
| Trees stand where **Show forest** shows nothing | The two languages differ somewhere (section 6) |
| Trees in the sea (**Far side**), and holes in the woods | `texelOf` has no `MAP_ORIGIN` (section 6) |
| **Wood** has trees, and **Edge** has none | `%` without `wrap` (section 7) |
| Trees jump in as small cones | A tree that shrinks does not keep its last level (section 7) |
| No shadows | **Enabled** in the window **Shadows** is off, or `lightAt` does not get `sunShadow` (section 8) |
| Trees throw shadows on each other, but not on the grass | The land in `Terrain.frag.glsl` does not get `sunShadow` (section 8) |
| It runs well in Release and badly in Debug | Look at **CPU ms** in both. It is the props' work on the CPU (section 7) |

## Exit check

You have seen the houses, the towers, the levels, the wood and the shadows at their
checkpoints. This is what is left. Validation has to stay silent, as in [every exit
check](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] **Without a file.** Rename `Assets/Scenes/Horizon/Pine.usda` *beside the program*, and
      start the `.exe` itself. (F5 would build first, and copy the file back.) The log has
      two warnings, one with the path of the file and one that begins with `No props`. The
      island is empty, and everything else works. Name the file back.
- [ ] **There and back.** Go to another demo and back to `Horizon`. Change **MSAA**, and the
      size of the window. The villages stand where they stood.
- [ ] **Far to the south.** Go **Back to the viewpoint**, turn round, and fly 3 km with
      Shift and W, not too high above the ground. Wherever **Show forest** paints the ground
      green, there are trees.
- [ ] **Is validation awake?** In `ShadowMaps::Record`
      (`Source/PillowFort/VulkanGraphics/ShadowMaps.cpp`), in the second `transitionImage`,
      take the stage of the fragment shader out, so that only
      `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` is left there. Build, and run a few frames.
      It has to report `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDraw` (the ground) and at
      `vkCmdDrawIndexedIndirect` (the objects), for binding 4 of set 0. So your two shaders
      are really among those that the barrier waits for. Put it back.

---

## Where to go from here

Chapter 38 gives the ground its materials. These things have been left out here:

- **Shadows from the land.** From each point of the ground you can go towards the sun,
  through the height map, in some dozen steps. If the ground is above the ray somewhere, the
  point lies in the shadow. This sun never moves, so a script could do that once and store
  the result beside the map.
- **A soft change between two levels.** For some frames both are drawn, and each leaves out
  a pattern of pixels, one more and more, the other less and less. That needs one number for
  each instance.
- **One mesh for a whole village**, seen from far away, when `PrepareDraws` has too much to do.
- **Culling on the graphics card**, for more than about 100,000 objects (Chapter 26 does it
  for grass).
- **Simpler levels by themselves**, but better than with a grid: meshoptimizer's `meshopt_simplify`.
- **Light in the windows at night**, each a small bright dot.

Next: [38 — Ground Materials](38-Ground-Materials.md)

---

## Sources

More to read, chapter by chapter: [Where each idea comes from](ConceptSources.md#far-view-composition-and-optional-continuations).

- The Khronos Group, *glTF 2.0 Specification*: what is in a `.glb`, and `doubleSided`.
- Kenney, *Mini Arena* (CC0), in `sample/Mini Arena/` of
  <https://github.com/KenneyNL/Starter-Kit-Basic-Scene> (revision `a6927e6`): `tree.glb`,
  `Textures/colormap.png` and `License.txt`.
- Unity Technologies, *Unity Manual*, "LOD Group": levels chosen by the height on the screen.
- The Souls modding community's Paramdex (`soulsmods/Paramdex`),
  `ER/Defs/PartsDrawParam.xml`: *Elden Ring* has a distance for each change of level and a
  band around it, `lv01_BorderDist` and `lv01_PlayDist`.
- Emil Persson, *Creating Vast Game Worlds: Experiences from Avalanche Studios*, SIGGRAPH
  2012: *Just Cause 2* keeps simple models of its landmarks in memory all the time.
- Guerrilla Games, *GPU-Based Run-Time Procedural Placement in Horizon: Zero Dawn*,
  https://www.guerrilla-games.com/read/gpu-based-procedural-placement-in-horizon-zero-dawn:
  plants from rules over the maps of the world, and always the same ones in the same place.

---

## Appendix A — `make_horizon_props.py`

This script has written the seven assets. It is in `Assets/Scenes/`, needs only Python 3,
and you do not have to run it. If you do, run `python make_horizon_props.py` from that
folder. It writes the same files again, and says how many triangles each level has. It is
not part of the build.

| File | What it is |
| --- | --- |
| `Pine.usda` | a trunk and three cones; then two cones; then one pyramid with four sides |
| `Broadleaf.usda` | a trunk and a lumpy crown; then a coarser crown; then a double cone |
| `Rock.usda` | a flat lump, 1 m in radius, a third of it below the ground; then coarser; then a double cone |
| `House.usda` | 8 m by 6 m: a stone base, walls, a roof, a chimney, a door and windows; then walls and a roof; then a box |
| `Landmark_Lighthouse.usda` | a tower in red and white bands on a stone base, with a gallery and a lamp room; then fewer sides and bands; then one tapering box |
| `Landmark_Tower.usda` | a round stone tower with a wooden lookout and a pointed roof; then fewer sides; then one tapering box |
| `Landmark_Keep.usda` | a square keep with battlements, windows and a pointed roof; then the walls and the roof; then one tapering box |

At its top it has functions that add a part to a shape: `frustum`, `diamond`, `box`,
`gable`, `lumpy`. Then come those that write a material and a mesh as USD text, and then the
seven assets, a few lines each. No normals are written, so the importer gives each face its
own (Chapter 14, section 12).

---

## Appendix B — `convert_glb.py`

This script has turned Kenney's download into `MiniArenaTree.usda`. It is in
`ThirdPartyScenes/`, and it needs only Python 3. To do it again, from that folder, with the
height in metres last:

```text
python convert_glb.py Kenney/source/tree.glb Kenney/MiniArenaTree.usda 10
```

It says what it has found:

```text
material colormap: alphaMode OPAQUE, doubleSided True
35 palette colours, reduced to 4; 68 edges not shared by two triangles
```

At the end it says how many triangles each level has. It reads files with one mesh on one
node that is not moved or turned. Kenney's sets are like that. With any other file it stops
and says why. The three files of the download have come from `sample/Mini Arena/` in the
repository named under Sources:

```text
Models/GLB format/tree.glb                 ->  ThirdPartyScenes/Kenney/source/tree.glb
Models/GLB format/Textures/colormap.png    ->  ThirdPartyScenes/Kenney/source/Textures/colormap.png
License.txt                                ->  ThirdPartyScenes/Kenney/source/License.txt
```

`Textures/` has to lie beside the `.glb`, because the file asks for `Textures/colormap.png`.
The licence stays with them.
