# 35 — Seeing Far

**Goal:** a camera that sees 200 km, and flies over a stretch of land 10 km wide. Far away
stand four pairs of test plates, and something is wrong with them. You find out what it is
by counting the numbers that a depth buffer has for the distance, and put it right. The demo
is called `Horizon`, and the chapters after this one build an island in it.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, end of section 1 | A demo with a far plane 200 km away | An empty window, and a position that runs |
| 2, in section 3 | Four pairs of plates | Which pairs come out right, and which do not |
| 3, end of section 3 | A pipeline of your own | The same, in exactly your colours |
| 4, end of section 4 | A limit for the camera | An edge, and a number that grows |
| 5, in section 6 | Another projection | Another picture, and another question |
| 6, in section 6 | The two places that have to follow | All four pairs, whole |
| 7, end of section 6 | A count of the steps | The numbers that you worked out by hand |
| 8, in section 7 | The sky | A sky behind the plates |
| 9, end of section 7 | A ceiling | The end of the climb |

**ROADMAP:** step 21+ — a demo of its own, `Horizon`, which grows through Chapters 36 to 43.

**Module:** `HorizonDemo` (`pf::demos::horizon`) in `Source/PillowFort/Demos/Horizon/`, with
its shaders in `Shaders/Horizon/`. `Main.cpp` gets two lines. Nothing else in the engine
changes.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter) lists what is taught here: how the ground grows with
distance, and how large a far thing looks (Where this is going); how far apart two floats
are (section 4); how fine depth is at a distance (section 5); counting the floats between
two numbers (section 6).

**Prerequisites:** the renderer route, built and running: Chapters 1 to 24, and [28](28-Clouds.md).
From earlier chapters:

- Chapter 4, [section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer): the three questions behind a barrier.
- Chapter 10: the projection and its depth ([section 2](10-Cameras-And-Depth.md#2-the-projection-built-by-hand)), `viewMatrix` ([section 4](10-Cameras-And-Depth.md#4-where-the-camera-is-the-view-matrix)), the depth
  buffer ([section 9](10-Cameras-And-Depth.md#9-the-depth-buffer)), and the fly controller ([section 11](10-Cameras-And-Depth.md#11-the-fly-controller)).
- Chapter 11, [section 4](11-Meshes.md#4-meshes-from-a-formula): `makePlane`.
- Chapter 19: how `PrepareDraws` sorts ([section 5](19-Instancing-And-Indirect.md#5-batching-the-draw-list)), and what `RecordBatches` leaves to
  its callback ([section 6](19-Instancing-And-Indirect.md#6-indirect-draws)).
- Chapter 22, [section 8](DeferredShadingTiles.md#8-tiled-light-culling): positive floats sort like their bit patterns.
- Chapter 23: a sky at depth 1.0, drawn last ([section 7](23-The-Sky.md#7-behind-everything-update-and-draw)), and one setting for all demos
  ([section 8](23-The-Sky.md#8-one-setting-and-the-first-demo)).

Sections 1 and 3 add files, so rerun `GenerateProjects.bat` there.

---

## Where this is going

Most of your demos end at a far plane 500 m away. The chapters after this one build an
island that you see out to the horizon, 65 km and more. Can a graphics card draw that much?

**Work it out:**

1. You stand on flat ground and see everything within 500 m. Then you see everything within
   64 km. How many times as much ground is that?
2. A bush is 1 m tall and stands 30 km away. How many pixels high is it in a window of 1440
   lines? (With your lens of 60°, something 1 m tall is 1,250 pixels high when it stands 1 m
   away.)

<details>
<summary>Check your answers</summary>

1. Ground is an area, π · R². The distance is 128 times as long, so there is 128² = 16,384
   times as much ground: 12,900 km² in place of 0.8.
2. It is 30,000 times as far away, and looks 30,000 times as small. 1,250 / 30,000 is a
   twenty-fourth of a pixel. (In general, a thing of the size *s* at the distance *d* spans
   *s*/*d* radians, and near the middle of this window a radian is 720 / tan 30° = 1,250
   pixels.)

</details>

The first answer says that it cannot be done. The second says that nobody would see most of
it. So each thing is drawn only as finely as its size on the screen asks for. That is called
**level of detail**, or LOD. Chapter 36 cuts the ground into rings around you. Each is twice
as wide as the one inside it, and twice as coarse, so all cost the same, and twelve of them
reach 65 km. The chapters after it do the same with houses, trees and grass.

<details>
<summary>Layers by distance: what is drawn where, and in which chapter</summary>

| Distance | What is drawn there | Built in |
| --- | --- | --- |
| 0-150 m | The finest terrain rings, with noise added to the heightmap for detail; objects at full detail; trees as meshes; shadows | 36, 37 |
| 150 m-1 km | Coarser rings; objects at their simpler levels, picked by their height on screen; shadows, up to 250 m; the mesh trees hand over to flat pictures of trees | 37, 40 |
| 1-8 km | Houses gone, landmarks at their coarsest; forests as tree pictures; haze begins | 37, 40 |
| 8-65 km | The outer rings, over the heightmap's coarsest levels; landmarks; heavy haze | 36 |
| Beyond | The sea, out to the horizon, and the sky | 36 |

</details>

But first there has to be a camera that sees so far, and a depth buffer that can still tell
near from far out there.

---

<a id="seeing-far-problem"></a>

# Part 1 — The problem on screen (sections 1–3)

## 1. The demo and its lens

This view needs a demo of its own. Its far plane is 400 times as far away as Chapter 10's,
its camera has to be fast enough for an island, and from section 6 on its depth buffer is
not like that of the others. Here is the class, whole. A function that is declared and not
written does no harm as long as nobody calls it, so you can build after every section.

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 35: a camera that sees 200 km, and depth that keeps up with it
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Horizon/HorizonDemo.h
#pragma once

#include "PillowFort/Demos/Demo.h"
#include "PillowFort/Scene/Camera.h"
#include "PillowFort/Scene/CameraControls.h"
#include "PillowFort/Scene/DrawItem.h"
#include "PillowFort/Scene/Transform.h"
#include "PillowFort/VulkanGraphics/SceneRenderer.h"
#include "PillowFort/VulkanGraphics/Sky.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

namespace pf::demos::horizon {

class HorizonDemo final : public Demo
{
public:
    HorizonDemo();   // CPU only: the lens, the speed, and where the camera starts (section 1)

    const char*          Name() const override { return "Horizon"; }
    InitializationResult Setup(const DemoContext& context) override;                    // sections 1-3
    InitializationResult Resize(const vulkan_graphics::SceneTargets& targets) override; // nothing sized to the window
    void                 Update(const FrameInput& input) override;                      // sections 1, 4
    InitializationResult Record(const RecordContext& frame) override;                   // sections 1, 3, 6, 7
    void                 Teardown() override;                                           // section 1
    bool                 WantsCursorCaptured() const override { return m_controls.WantsCursorCaptured(); }
    void                 Deactivate() override { m_controls.ReleaseAll(); }

private:
    void                 ReturnToViewpoint();                                  // section 1
    void                 DrawPanel();                                          // section 1, grown in 6
    void                 DrawCameraControls();                                 // section 1, grown in 4
    InitializationResult AddFlatMaterial(const char* name, glm::vec3 color, uint32_t& index);   // section 2
    InitializationResult CreatePlates();                                       // section 2
    InitializationResult CreateFlatPipeline();                                 // section 3, one line in 6
    glm::mat4            Projection(float aspect) const;                       // section 3, rewritten in 6
    void                 KeepCameraInBounds();                                 // section 4, grown in 7
    void                 DrawDepthReadout();                                   // section 6

    DemoContext                    m_context;
    vulkan_graphics::SceneRenderer m_sceneRenderer;   // set 0, and the plates' mesh, materials, and batches
    vulkan_graphics::Sky           m_sky;             // section 7: Chapter 23's, with Chapter 28's clouds

    // Sections 2 and 3: what the demo draws, and its own pipeline to draw it with.
    std::vector<scene::DrawItem> m_plates;           // eight: a white back plate and a colored front one per pair
    std::vector<glm::vec4>       m_materialColors;   // by material index: what each run pushes
    VkPipelineLayout             m_flatLayout   = VK_NULL_HANDLE;
    VkPipeline                   m_flatPipeline = VK_NULL_HANDLE;

    // CPU state: survives Teardown, so switching back finds everything as it was.
    scene::Camera         m_camera;
    scene::Transform      m_cameraTransform;
    scene::CameraControls m_controls;
    float                 m_time = 0.0f;
    float                 m_deltaTime = 0.0f;
};

} // namespace pf::demos::horizon
```

`HorizonDemo.cpp` begins like this, and ends with `} // namespace pf::demos::horizon`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 35: a camera that sees 200 km, and depth that keeps up with it
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Horizon/HorizonDemo.cpp
#include "PillowFort/Demos/Horizon/HorizonDemo.h"

#include "PillowFort/DebugPanels/DemoPanel.h"
#include "PillowFort/Scene/ColorSpace.h"
#include "PillowFort/Scene/MeshGenerators.h"
#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>   // glm::perspective, translate, rotate, scale
#include <imgui.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <limits>

namespace pf::demos::horizon {

using namespace vulkan_graphics;
```

Under that come the constants of each section, one after the other. The first four:

```cpp
// Section 1: the lens, how fast the camera flies, and where it starts, looking along -Z.
constexpr float     NEAR_PLANE = 0.1f;        // metres
constexpr float     FAR_PLANE  = 200000.0f;   // metres: 200 km
constexpr float     FLY_SPEED  = 50.0f;       // metres per second; Shift multiplies it by 4
constexpr glm::vec3 VIEWPOINT{ 0.0f, 100.0f, 0.0f };
```

The near plane stays at 0.1 m, because later you will want to walk up to a tree. 50 m/s are
180 km/h, and with Shift it is four times that.

**Write it:** five functions that every demo with a camera has. You have done that several times.

- The constructor: both planes, the fly controller and its speed, the place where you start.
- `Setup` keeps the context and initializes `m_sceneRenderer`. More will follow in later sections.
- `Resize`: nothing in this demo is as large as the window.
- `Teardown`, for everything that the class can ever hold, in the opposite order: the sky,
  the pipeline and its layout, the two lists, the renderer. Why can you write it whole now,
  although most of it is not made yet?
- `Update`: the events go to `m_controls`, then comes its own `Update`, then `DrawPanel()`,
  and at the end the two times.

<details>
<summary>The five functions</summary>

```cpp
// CPU state only (Chapter 09): the lens, the speed, and the camera at its viewpoint, looking along -Z.
HorizonDemo::HorizonDemo()
{
    m_camera.nearPlane            = NEAR_PLANE;
    m_camera.farPlane             = FAR_PLANE;
    m_controls.active             = scene::ControllerKind::Fly;
    m_controls.fly.moveSpeed      = FLY_SPEED;
    m_cameraTransform.translation = VIEWPOINT;
}
```

```cpp
InitializationResult HorizonDemo::Setup(const DemoContext& context)
{
    m_context = context;   // first, so Teardown works however far this gets

    if (auto result = m_sceneRenderer.Initialize(m_context.vulkan, m_context.pipelineCache, m_context.formats);
        !result)
    {
        return result;
    }

    return InitializationResult::success();
}
```

```cpp
// Nothing of this demo's is sized to the window: the engine rebuilds its own targets.
InitializationResult HorizonDemo::Resize(const SceneTargets& /*targets*/)
{
    return InitializationResult::success();
}
```

```cpp
// Safe after a partial Setup, or one that has not grown its later steps yet: a null handle destroys
// nothing, and Sky::Shutdown returns at once if Initialize never ran. GPU objects only: the camera stays.
void HorizonDemo::Teardown()
{
    m_sky.Shutdown();                                                            // section 7
    vkDestroyPipeline(m_context.vulkan.device, m_flatPipeline, nullptr);         // section 3
    vkDestroyPipelineLayout(m_context.vulkan.device, m_flatLayout, nullptr);
    m_flatPipeline = VK_NULL_HANDLE;
    m_flatLayout   = VK_NULL_HANDLE;
    m_plates.clear();           // section 2: they name meshes and materials of the scene renderer below
    m_materialColors.clear();
    m_sceneRenderer.Shutdown();
}
```

```cpp
void HorizonDemo::Update(const FrameInput& input)
{
    for (const window::Event& event : input.events)
    {
        m_controls.HandleEvent(event);
    }
    m_controls.Update(input.deltaSeconds, m_cameraTransform);
    DrawPanel();
    m_time = input.elapsedSeconds;
    m_deltaTime = input.deltaSeconds;
}
```

To destroy a null handle does nothing, and `Sky::Shutdown` returns at once if there is no
sky. So `Teardown` is right at every stage, and also after a `Setup` that stopped half way.

</details>

### The panel

Every demo with a camera calls `drawCameraPanel`. **Work it out:** its **Far** slider goes
from 10 m to 5 km. What happens in this demo if you touch it?

<details>
<summary>Check your answer</summary>

The value goes into the slider's range. Your 200 km become 5 km at most, and everything
behind that is gone. A longer slider would change the window for all the other demos, too.
So this demo does without that window, and draws a few lines of its own.

</details>

They go where the Camera window would be, under "Frame". (`BelowFrame` starts 260 pixels
below the top. So in a window 720 pixels high, at a UI scale of 100 %, the panel can be 450
pixels high.)

```cpp
void HorizonDemo::DrawPanel()
{
    // Horizon draws no Camera window (section 1), so its panel takes that window's place, under Frame.
    if (debug_panels::beginDemoPanel("Horizon", debug_panels::DemoPanelSlot::BelowFrame))
    {
        DrawCameraControls();   // sections 1, 4
    }
    ImGui::End();
}
```

```cpp
// Section 1: in place of Chapter 10's Camera window, whose Far slider stops at 5 km.
void HorizonDemo::DrawCameraControls()
{
    ImGui::SeparatorText("Camera");
    ImGui::TextUnformatted("WASD move, Q/E down/up, Shift x4");
    ImGui::TextUnformatted("Hold the right mouse button to look");
    if (ImGui::Button("Back to the viewpoint")) { ReturnToViewpoint(); }
    const glm::vec3& position = m_cameraTransform.translation;
    ImGui::Text("Position  %.1f, %.1f, %.1f", position.x, position.y, position.z);
}
```

```cpp
// Where the camera starts, looking along -Z: section 2 stands the plates in front of it.
void HorizonDemo::ReturnToViewpoint()
{
    m_cameraTransform.translation = VIEWPOINT;
    m_cameraTransform.rotation    = glm::identity<glm::quat>();
}
```

### A first frame

`Record` opens the scene pass with a pale blue, closes it again, and hands the picture back.
Leave this function at the end of the file. Nearly every section adds something to it. All
other member functions go above it, in the order in which they come.

```cpp
InitializationResult HorizonDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;

    // Section 1: a pale horizon blue where nothing is drawn.
    const VkClearColorValue clearColor{ { 0.45f, 0.60f, 0.80f, 1.0f } };
    beginScenePass(commandBuffer, frame.targets, &clearColor);

    endScenePass(commandBuffer);
    handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

`Source/SandboxGame/Main.cpp` gets two lines, one among the includes and one at the end of the list:

```cpp
#include "PillowFort/Demos/Horizon/HorizonDemo.h"
```

```cpp
    demoList.push_back(std::make_unique<demos::horizon::HorizonDemo>());         // Chapter 35
```

### Checkpoint 1: nothing to see, but it moves

Run `GenerateProjects.bat`, build, and start with `--demo Horizon`. The window is pale blue,
and the panel stands on the left. Click once on the blue, or the keys stay with ImGui.

**Predict:** you hold W for ten seconds, and then ten seconds more with Shift. What does
`Position` say each time?

<details>
<summary>Check your answer</summary>

About (0, 100, −500), and then (0, 100, −2500). Forward is −Z. Chapter 10's walker would
have needed eight minutes for that.

</details>

If `Horizon` is not in the list, or the linker does not find it, `GenerateProjects.bat` has
not run since you added the files.

### How to run `Horizon`, here and in the chapters after this one

- Start it with `--demo Horizon`.
- After each click on a panel, click once on the scene. Otherwise the keys stay with ImGui.
- To look around, hold the right mouse button and drag. Each pixel turns you by 0.003
  radians. So 385 pixels are 66°, 665 are 114°, and 1,050 are half a turn.
- **Back to the viewpoint** puts you where you started, looking the same way.
- From section 7 on there is a sky, and the pictures of the later chapters are taken with
  it. It is off at every start of your program. Section 7 says where you switch it on.
  (The finished program starts `Horizon` with a sky; with `--sky off` it starts like yours.)

---

## 2. Test plates

How do you see whether depth works 30 km away? Put something there that looks wrong as soon
as it does not. A pair of plates will do: a coloured one, and 1 m behind it a white one that
is a little larger. If all is well, you see a coloured square in a white frame. If there is
white where the colour should be, the wrong plate has won.

![One pair of plates along its line from the camera, seen from above and not to scale: the coloured front plate, then 1 m behind it the white back plate, a little wider.](images/a-plate-pair-from-above.svg)

Four pairs stand at 1, 5, 10 and 30 km. Each coloured plate is as wide as a tenth of its
distance, and the white one is a fifth wider. So all pairs look the same size, about 60
pixels in a window of 720 lines. They stand side by side: at 18° and 6° to the left of
straight ahead, and at 6° and 18° to the right.

```cpp
// Section 2: the test plates. Every pair faces VIEWPOINT, where the camera starts.
constexpr float     PLATE_GAP  = 1.0f;    // metres from a front plate to its back plate
constexpr float     FRONT_SIZE = 0.10f;   // a plate's side, as a fraction of its distance: every pair
constexpr float     BACK_SIZE  = 0.12f;   // looks the same size, the back plate a frame round the front one

struct PlatePair
{
    float       distance;   // metres from VIEWPOINT to the front plate
    float       azimuth;    // degrees, turning from -Z toward +X
    glm::vec3   color;      // the front plate's, linear
    const char* label;
};
constexpr std::array<PlatePair, 4> PLATE_PAIRS{ {
    { 1000.0f,  -18.0f, { 0.80f, 0.04f, 0.04f }, "1 km"  },   // red
    { 5000.0f,   -6.0f, { 0.80f, 0.55f, 0.02f }, "5 km"  },   // yellow
    { 10000.0f,   6.0f, { 0.04f, 0.50f, 0.06f }, "10 km" },   // green
    { 30000.0f,  18.0f, { 0.04f, 0.12f, 0.80f }, "30 km" },   // blue
} };
constexpr glm::vec3 BACK_COLOR{ 0.85f, 0.85f, 0.85f };   // white, behind every pair
```

Below the constants, and above the constructor:

```cpp
// Section 2: the unit direction from VIEWPOINT toward a pair.
static glm::vec3 pairDirection(const PlatePair& pair)
{
    const float azimuth = glm::radians(pair.azimuth);
    return { std::sin(azimuth), 0.0f, -std::cos(azimuth) };
}
```

The renderer wants a material for each thing that it draws. Section 3's pipeline will want
nothing but a colour. So each colour goes to both of them, under the same number:

```cpp
// A material the flat pipeline can draw: registered with the scene renderer, which batches by material,
// and its color kept here, under the same index, for the run's push constant.
InitializationResult HorizonDemo::AddFlatMaterial(const char* name, glm::vec3 color, uint32_t& index)
{
    if (auto result = m_sceneRenderer.AddMaterial(scene::Material{ .name = name, .baseColor = glm::vec4(color, 1.0f) }, index);
        !result) { return result; }
    m_materialColors.resize(std::max<std::size_t>(m_materialColors.size(), index + 1));
    m_materialColors[index] = glm::vec4(color, 1.0f);
    return InitializationResult::success();
}
```

**Work it out:** one thing has to be settled before you write the plates. Suppose the depth
buffer cannot tell the two plates of a pair apart, and gets the *same* depth for both. The
test is `LESS`. Which of the two do you see? And which one do you *want* to see, if this is
a test?

<details>
<summary>Check your answer</summary>

You see the one that was drawn first. The other one is not nearer, only equal, and fails. If
that is the coloured one, you see a coloured square, and the test says "all is well" by
luck. So the white plates have to be drawn first.

</details>

<a id="ch35-expose-the-depth-error"></a>

### Attempt CH35-expose-the-depth-error: four pairs of plates

Write `CreatePlates`. It fills `m_plates` with two `DrawItem`s for each pair. `Setup` calls
it right after the renderer's `Initialize`.

- All eight share one mesh, `scene::makePlane(1.0f, 1.0f, 1)`. That is a square with sides
  of 1 m. It lies flat in XZ and faces +Y. Both of its sides have to be seen
  (`doubleSided`).
- A front plate stands `distance` metres from `VIEWPOINT`, in its pair's direction. The back
  plate stands `PLATE_GAP` farther along the same line. Both face `VIEWPOINT`.
- Their sides are `FRONT_SIZE` and `BACK_SIZE` times `distance`.
- The white plates have to be drawn before the coloured ones. But you do not draw.
  `PrepareDraws` sorts your list first (Chapter 19, section 5). How do you get your order?

**Acceptance:** Checkpoint 2.

**Transfer:** you put the front plate of each pair into the list *before* its back plate.
What changes in the picture?

<details>
<summary>Hint 1: how a plate stands up</summary>

A quarter turn about X takes +Y to +Z. Then the square stands, and looks back to where you start.

</details>

<details>
<summary>Hint 2: how it faces you</summary>

The azimuth goes from −Z towards +X, so clockwise when you look down from above. A positive
turn about Y goes the other way round.

</details>

<details>
<summary>Hint 3: the order of the matrices, and of the materials</summary>

`translate * turn about Y * turn about X * scale`: the size first, the place last. And where
everything else is alike, the lower material number comes first. A number is given when you
call `AddFlatMaterial`.

</details>

<details>
<summary>Worked solution: <code>CreatePlates</code></summary>

```cpp
InitializationResult HorizonDemo::CreatePlates()
{
    // One square, 1 m on a side, drawn from both sides; each plate scales it.
    scene::MeshData square = scene::makePlane(1.0f, 1.0f, 1);
    square.doubleSided     = true;
    uint32_t mesh = 0;
    if (auto result = m_sceneRenderer.AddMesh(square, mesh); !result) { return result; }

    // The white material first. PrepareDraws sorts by material once cutout and double-sidedness, which every
    // plate shares, are equal (Chapter 19 section 5), so every back plate is drawn before every front one,
    // and where the two store the same depth, LESS keeps the back one.
    uint32_t back = 0;
    if (auto result = AddFlatMaterial("Back plate", BACK_COLOR, back); !result) { return result; }

    m_plates.clear();
    for (const PlatePair& pair : PLATE_PAIRS)
    {
        uint32_t front = 0;
        if (auto result = AddFlatMaterial(pair.label, pair.color, front); !result) { return result; }
        const glm::vec3 direction = pairDirection(pair);

        // makePlane lies in XZ, facing +Y. Stood up, it faces +Z; turned by -azimuth about Y, it faces
        // back along `direction`, toward VIEWPOINT.
        const glm::mat4 facing = glm::rotate(glm::mat4(1.0f), glm::radians(-pair.azimuth), glm::vec3(0.0f, 1.0f, 0.0f))
                               * glm::rotate(glm::mat4(1.0f), glm::half_pi<float>(), glm::vec3(1.0f, 0.0f, 0.0f));
        auto plate = [&](float distance, float size) {
            return glm::translate(glm::mat4(1.0f), VIEWPOINT + direction * distance) * facing
                 * glm::scale(glm::mat4(1.0f), glm::vec3(size));
        };
        m_plates.push_back({ .world = plate(pair.distance + PLATE_GAP, BACK_SIZE * pair.distance),
                             .mesh = mesh, .material = back });
        m_plates.push_back({ .world = plate(pair.distance, FRONT_SIZE * pair.distance),
                             .mesh = mesh, .material = front });
    }
    return InitializationResult::success();
}
```

and in `Setup`:

```cpp
    if (auto result = CreatePlates(); !result) { return result; }         // section 2
```

All four pairs may share the one white material.

**The transfer.** Nothing. The list is sorted before it is drawn, by the number of the
material and not by the place in the list. What counts is which material you add first.

</details>

---

## 3. A pipeline of the demo's own, and the frame

### The frame

The projection comes from a function of the demo's own, because section 6 will rewrite it.
For now it gives you Chapter 10's lens:

```cpp
// Section 3. Record takes its projection from here: Chapter 10's lens, until section 6 rewrites it.
glm::mat4 HorizonDemo::Projection(float aspect) const
{
    return m_camera.Projection(aspect);
}
```

The camera and the sorted list have to be in this frame's buffers before the pass begins. In
`Record`, right under the line with `commandBuffer`:

```cpp
    // Section 3: the camera, written now: after the fence wait, into this slot's buffer (Chapter 10 section 7).
    const VkExtent2D extent = frame.targets.extent;
    const float      aspect = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    shared::FrameData frameData = makeFrameData(scene::viewMatrix(m_cameraTransform.Matrix()),
        Projection(aspect), m_cameraTransform.translation, m_time, m_deltaTime);
    if (auto result = m_sceneRenderer.WriteFrameData(frame.frameIndex, frameData); !result) { return result; }

    // Section 3: the plates, sorted and batched into this slot's instance buffer, before anything binds set 0.
    if (auto result = m_sceneRenderer.PrepareDraws(frame.frameIndex, m_plates); !result) { return result; }
```

You want to see the plates soon. So for now the engine's own pipelines draw them. Those want
light. Right under `PrepareDraws`:

```cpp
    // For now: white light from everywhere, and no lamp, for the engine's own shaders.
    if (auto result = m_sceneRenderer.WriteLights(frame.frameIndex, {}, glm::vec3(1.0f)); !result) { return result; }
```

and between `beginScenePass` and `endScenePass`:

```cpp
    m_sceneRenderer.RecordDraws(commandBuffer, frame.frameIndex);   // for now: the engine's own pipelines
```

Their shaders also name the light of a sky (Chapter 24, section 4). So there has to be a
sky, although nobody sees it yet. This goes to the end of `Setup`. It stays there, because
section 7 needs it as well:

```cpp
    // Section 7: the sky, and its light in set 0 for the shaders that will read it (Chapter 24).
    if (auto result = m_sky.Initialize(m_context.vulkan, m_context.pipelineCache, m_context.formats); !result)
    {
        return result;
    }
    m_sceneRenderer.SetImageBasedLighting(m_sky.Lighting());
```

### Checkpoint 2: is a metre enough?

Build and run, and **do not turn**. From the start you look between the pairs and not
straight at one of them. That shows most. (If you have moved: **Back to the viewpoint**.)

**Predict:** in each pair there is a whole metre between the two plates. Which pairs will be right?

<details>
<summary>What you see</summary>

From left to right they are red (1 km), yellow (5 km), green (10 km) and blue (30 km).

- The red square is right, or nearly. On some graphics cards it has thin white stripes along
  one side.
- In the yellow, the green and the blue square there is white: stripes from top to bottom,
  or white all over.

How much white there is differs from card to card. On an RTX 5070 the yellow and the green
square were white all over, and the blue one to two thirds. A driver that computes the
picture on the processor made stripes in all three.

</details>

Take a screenshot (Win+Shift+S), for later. Then click on the scene and fly with W. White
and colour change places all the time. That is Chapter 10's **z-fighting**: two surfaces
take turns in winning the depth test.

If something else is wrong:

| What you see | What it is |
| --- | --- |
| No plates | `CreatePlates` is not called, or the plates lie flat, and you look at their edges |
| Black squares | `WriteLights` is missing |
| Hardly any white in any square, not even at 30 km | The coloured plates are drawn first. The test is nearly blind |
| The red and the blue square are narrower than they are high | They do not face you. The azimuth has the wrong sign |
| White squares without a frame, and no colour at 1 km either | The white plate is the *nearer* one |

### Why a pipeline of its own

There are two reasons. The first is in your screenshot. Your red is (0.80, 0.04, 0.04), and
on the screen that is (231, 56, 56). But a colour picker finds (232, 79, 79) in the red
square. **Work it out:** where does the rest come from?

<details>
<summary>Check your answer</summary>

The engine *lights* what it draws. A surface that is no metal reflects 4 % of the light that
comes from the front (Chapter 15, section 9), whatever its colour is, and your light is
white. A test should show the colour that you gave it.

</details>

The second: in section 6 you will change how the pipeline tests depth, and later chapters
will add haze to its shader. The engine's pipelines belong to all demos.

So this demo gets the *flat* pipeline: one colour, and no light. All the rest it takes from
the renderer, the shared vertex and index buffers, the sorted list, and set 0. The set of a
material belongs to the renderer, so the colour comes as a push constant.
`Shaders/Horizon/HorizonTypes.h` is for both languages, and will grow:

```c
/* Shaders/Horizon/HorizonTypes.h - the Horizon demo's C++/GLSL twins (Chapter 35). GLSL includes it as
   "HorizonTypes.h", C++ as "Horizon/HorizonTypes.h". */
#ifndef PF_HORIZON_TYPES_H
#define PF_HORIZON_TYPES_H

#include "SharedShaderTypes.h"   /* the vec4 alias, on the C++ side */

#ifdef __cplusplus
    namespace pf::demos::horizon {
    using shared::vec4;
#endif

/* The flat pipeline's push constants: one material's color, for one run of draws (section 3). */
struct FlatDraw
{
    vec4 baseColor;   /*  0  linear rgb; alpha unused */
};

#ifdef __cplusplus
    static_assert(sizeof(FlatDraw) == 16, "FlatDraw layout drifted.");
    }
#endif

#endif
```

`HorizonDemo.cpp` includes it as `"Horizon/HorizonTypes.h"`, in a group of its own between
the engine's includes and GLM's.

The vertex shader is the engine's, with everything but the position left out. The fragment
shader writes the colour as it is:

```glsl
// Shaders/Horizon/Flat.vert.glsl - Chapter 35 section 3: Chapter 19's mesh vertex shader, cut down to the
// position.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"   // set 0 binding 0: frame.viewProjection

layout(location = 0) in vec3 inPosition;   // the first 12 bytes of Chapter 11's 48-byte Vertex

// Set 0 binding 2: every instance PrepareDraws wrote this frame (Chapter 19 section 3).
layout(std430, set = 0, binding = 2) readonly buffer InstanceBuffer { InstanceData instances[]; };

void main()
{
    vec4 world  = instances[gl_InstanceIndex].model * vec4(inPosition, 1.0);
    gl_Position = frame.viewProjection * world;
}
```

```glsl
// Shaders/Horizon/Flat.frag.glsl - Chapter 35 section 3: one color per material and no light, so a plate
// reads as exactly its color in a screenshot.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "HorizonTypes.h"   // FlatDraw

layout(push_constant) uniform FlatBlock
{
    FlatDraw draw;
};

layout(location = 0) out vec4 outColor;

void main()
{
    outColor = vec4(draw.baseColor.rgb, 1.0);
}
```

**Write it:** `CreateFlatPipeline`. `Setup` calls it after `CreatePlates`. What is special about it:

- Its layout has the renderer's set 0, which `FrameSetLayout()` gives you, and push
  constants as large as a `FlatDraw`, for the fragment stage.
- Of the 48 bytes of a vertex it reads only the position.
- Cull mode and front face are dynamic, because `RecordBatches` leaves both to you.
- It tests and writes depth. Leave the comparison as it is.
- The number of samples comes from `m_context.formats`.

<details>
<summary><code>CreateFlatPipeline</code></summary>

```cpp
InitializationResult HorizonDemo::CreateFlatPipeline()
{
    // Set 0 is the scene renderer's: the camera, and the instance buffer PrepareDraws fills.
    // The push constant is one run's color.
    const VkDescriptorSetLayout setLayout = m_sceneRenderer.FrameSetLayout();
    const VkPushConstantRange   pushRange{
        .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
        .offset     = 0,
        .size       = sizeof(FlatDraw),
    };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &setLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    VkPipelineLayout createdFlatLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &layoutInfo, nullptr, &createdFlatLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the flat pipeline.");
    }
    m_flatLayout = createdFlatLayout;

    // Chapter 11's vertex buffer, of which the shader reads only the position.
    const VkVertexInputBindingDescription binding{
        .binding   = 0,
        .stride    = sizeof(scene::Vertex),
        .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
    };
    const VkVertexInputAttributeDescription position{
        .location = 0,
        .binding  = 0,
        .format   = VK_FORMAT_R32G32B32_SFLOAT,
        .offset   = offsetof(scene::Vertex, position),
    };

    // The cull mode per run, as SceneRenderer's own pipelines take it (Chapter 19 section 6).
    const VkDynamicState dynamicStates[] = { VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE };
    const GraphicsPipelineDesc desc{
        .vertexShader     = "Horizon/Flat.vert.spv",
        .fragmentShader   = "Horizon/Flat.frag.spv",
        .vertexBindings   = { &binding, 1 },
        .vertexAttributes = { &position, 1 },
        .colorFormats     = { &m_context.formats.color, 1 },
        .depthFormat      = m_context.formats.depth,
        .depthTest        = true,
        .depthWrite       = true,
        .frontFace        = VK_FRONT_FACE_COUNTER_CLOCKWISE,
        .dynamicStates    = dynamicStates,
        .layout           = m_flatLayout,
        .samples          = m_context.formats.samples,
    };
    m_flatPipeline = createGraphicsPipeline(m_context.vulkan.device, m_context.pipelineCache, desc);
    if (m_flatPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the flat pipeline failed.");
    }
    return InitializationResult::success();
}
```

```cpp
    if (auto result = CreateFlatPipeline(); !result) { return result; }   // section 3
```

</details>

Now take the two lines marked "for now" out of `Record` again. In place of the second one,
between `beginScenePass` and `endScenePass`:

```cpp
    // Section 3: the plates, through Chapter 19's batches, with this demo's pipeline.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_flatPipeline);
    m_sceneRenderer.BindFrameSet(commandBuffer, m_flatLayout, frame.frameIndex);
    m_sceneRenderer.RecordBatches(commandBuffer, frame.frameIndex, DrawList::Scene,
                                  [&](VkCommandBuffer cb, const DrawRun& run) {
        vkCmdSetCullMode(cb, run.doubleSided ? VK_CULL_MODE_NONE : VK_CULL_MODE_BACK_BIT);
        vkCmdSetFrontFace(cb, m_sceneRenderer.FrontFace(run));
        const FlatDraw draw{ .baseColor = m_materialColors[run.material] };
        vkCmdPushConstants(cb, m_flatLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(draw), &draw);
    });
```

<a id="seeing-far-problem-checkpoint"></a>

### Checkpoint 3: the same, in your colours

Run `GenerateProjects.bat`, build and run. There are the same four pairs, with the same
trouble. The red square is (231, 56, 56) now, where it is red. **Validation is silent.** It
has no objection to any of this.

If the plates are gone, look at three things: is the pipeline bound, is set 0 bound with
`m_flatLayout`, and are the two `.spv` names right?

Commit this state. From here on you repair it.

---

<a id="seeing-far-reversed-depth"></a>

# Part 2 — Floats, and where they are (sections 4–8)

## 4. Floats, and how far the camera may go

Why does a metre get lost? The answer lies in the way a `float` holds a number. In a depth
buffer that is hard to see. In a position it is easier, and the reason is the same. So look
at a position first.

**Predict:** everything in this demo is placed from one constant, `VIEWPOINT`: the camera,
and all eight plates. Move all of it 1,000 km to the right, for one run:

```cpp
constexpr glm::vec3 VIEWPOINT{ 1.0e6f, 100.0f, 0.0f };   // for one run: 1,000 km to the right
```

Between you and the plates nothing changes. Will you see another picture? Build, look, and
then turn your head *slowly* to the left and to the right.

<details>
<summary>What you see</summary>

The same picture, as long as you do not turn. But your head no longer turns smoothly. It
stays where it is, and then it jumps, by 3.6° each time. In a window of 720 lines that is
about 40 pixels. Up and down all is well. And after a jump the red square, which was right,
can be white all over: its depth comes out of the same large numbers.

`viewMatrix` gives `glm::lookAt` two points: your eye, and a point 1 m in front of it
(Chapter 10, section 4). At x = 1,000,000 a float knows only every sixteenth of a metre. So
the second point moves sideways in jumps of 6.25 cm, and seen from 1 m away that is 3.6°.

</details>

Put the constant back to `{ 0.0f, 100.0f, 0.0f }`.

### How far apart floats are

A float has 24 binary digits and a power of two. The first of these digits is always 1, so
it is not stored. With the other 23 you can write 2²³ = 8,388,608 different numbers. So from
one power of two to the next, say from 4,096 to 8,192, there are always 8,388,608 floats,
evenly spread. For an *x* between 2ᵏ and 2ᵏ⁺¹ that means

$$
\text{spacing}(x) = 2^{k-23}
$$

**Work it out:** how far apart are two floats at 5,000 m? At 10,000 m? And at 1,000,000 m?

<details>
<summary>Check your answers</summary>

5,000 lies between 4,096 = 2¹² and 8,192 = 2¹³. So it is 2⁻¹¹ m, about half a millimetre.
10,000 lies between 2¹³ and 2¹⁴, so it is 2⁻¹⁰ m, about a millimetre. And 1,000,000 lies
between 2¹⁹ and 2²⁰. That makes 2⁻⁴ m, the sixteenth of a metre from above.

</details>

A float is always equally good *for its size*, to about seven digits. The larger the number,
the wider the gap to the next one.

### The travel limit

**Work it out:**

1. You are 5 km away from the origin. By how much does the point 1 m in front of you jump
   now? How many pixels is that in a window of 1440 lines, where 1 m at a distance of 1 m is
   1,250 pixels high? And if you are 10 km away?
2. The blue plates stand 30 km away, and a float knows their place only to 2 mm. Why does
   *that* not matter?

<details>
<summary>Check your answers</summary>

1. By half a millimetre, and that is 0.6 pixels. At 10 km it is 1.2. (Other roundings come
   on top when the matrices are multiplied. All together, most things near you are off by
   less than half a pixel at 5 km, and the worst by about two. At 10 km it is twice as
   much.)
2. They are far away from *you*. At 30 km, 2 mm is nothing. What counts is the error
   compared with the distance to the camera. So when the camera is far out, it is the *near*
   things that shake.

</details>

An error that is mostly below half a pixel is hard to see. So the camera of this demo stays
within 5 km of the origin. (Out to 8,192 m the gaps are no wider. That leaves room for the
things that stand near you when you are at the edge.)

**Write it:** the constant `TRAVEL_LIMIT`, and `KeepCameraInBounds`, which `Update` calls
right after the controller. If you are farther out than the limit, measured over the ground,
it brings you back to the edge. And if you go on flying against the edge, you should slide
along it, and not stick to it.

<details>
<summary><code>KeepCameraInBounds</code></summary>

```cpp
// Section 4: how far the camera may go from the origin, across the ground.
constexpr float TRAVEL_LIMIT = 5000.0f;   // metres
```

```cpp
// Section 4. Back inside the disc where float positions stay precise; section 7: and under the clouds.
void HorizonDemo::KeepCameraInBounds()
{
    glm::vec3& position = m_cameraTransform.translation;
    const float fromOrigin = std::sqrt(position.x * position.x + position.z * position.z);
    if (fromOrigin > TRAVEL_LIMIT)
    {
        const float pullBack = TRAVEL_LIMIT / fromOrigin;   // back onto the circle, along the same line
        position.x *= pullBack;
        position.z *= pullBack;
    }
}
```

In `Update`:

```cpp
    m_controls.Update(input.deltaSeconds, m_cameraTransform);
    KeepCameraInBounds();   // section 4
```

Both coordinates shrink by the same factor. So you go straight back towards the origin until
you stand on the circle, and what you have flown *along* the edge remains.

</details>

The panel gets two more lines, at the end of `DrawCameraControls`: how far out you are, and
how wide the gap is at the largest of your three coordinates. `std::nextafter(a, b)` is the
next float after *a* on the way to *b*.

```cpp
    // Section 4: how far out the camera is, and the gap between its largest coordinate and the next float.
    const float fromOrigin = std::sqrt(position.x * position.x + position.z * position.z);
    ImGui::Text("From the origin  %.0f of %.0f m", fromOrigin, TRAVEL_LIMIT);
    const float largest = std::max({ std::abs(position.x), std::abs(position.y), std::abs(position.z) });
    const float spacing = std::nextafter(largest, std::numeric_limits<float>::infinity()) - largest;
    ImGui::Text("Float spacing here  %.3f mm", static_cast<double>(spacing) * 1000.0);
```

### Checkpoint 4: the edge

Build and run. Click on the scene, hold W and Shift, and watch **Float spacing here**.
**Predict:** at which distances does it change? And what does it say at the end?

<details>
<summary>Check your answer</summary>

It doubles at every power of two: at 128 m, 256 m and so on, for the last time at 4,096 m.
There it goes from 0.244 to 0.488 mm.

</details>

After 25 seconds you are at the edge, and **From the origin** stands still at 5,000. Now
hold D as well. `Position` changes, and the distance does not: you slide along the edge. (Up
and down, nothing holds you yet. Section 7 puts up a ceiling, and Chapter 36 a ground.)

---

## 5. Why the far plates fight

### Count the steps

A depth is a float, too (`D32_SFLOAT`), so it has gaps as well. Where do the plates land,
and how many floats are there?

For a surface at the distance *d*, with the near plane at *n* and the far plane at *f*,
Chapter 10, section 2 found

$$
\text{depth} = \frac{f}{f-n}\left(1 - \frac{n}{d}\right) \approx 1 - \frac{n}{d}
$$

(Your far plane is so far away that the first fraction is 1.0000005. Leave it out.)

**Work it out** with a pencil. *n* is 0.1 m.

1. What is the depth at 10 km, and what is it at 20 km?
2. Both are a little less than 1. How far apart are two floats there, between 0.5 and 1?
3. So how many steps does the depth buffer have for all the ten kilometres in between?

<details>
<summary>Check your answers</summary>

1. 1 − 0.1 / 10,000 = 0.99999, and 1 − 0.1 / 20,000 = 0.999995.
2. 0.5 is 2⁻¹, so it is 2⁻²⁴, or 0.00000006.
3. The two depths are 0.000005 apart. That makes **84 steps** for ten kilometres, one every
   120 m. And your plates stand 1 m apart.

</details>

So both plates of the green pair get the same number. That is a tie, and the white plate was
there first.

### The smallest step

How far does a surface have to move before its depth changes at all? If it moves away by Δ,
its depth grows by

$$
\frac{n}{d} - \frac{n}{d+\Delta} \approx \frac{n}{d^2}\thinspace\Delta
$$

The depth buffer does not notice that before it comes to 2⁻²⁴. So the smallest step is

$$
\Delta_{\min} \approx \frac{d^2 \cdot 2^{-24}}{n}
$$

**Work it out:** how large is it for each of your four pairs? And at which distance is it just 1 m?

<details>
<summary>Check your answers</summary>

| Pair | Smallest step | What that does to a gap of 1 m |
| --- | --- | --- |
| 1 km | 0.6 m | it is one step or two |
| 5 km | 15 m | a tie |
| 10 km | 60 m | a tie |
| 30 km | 536 m | a tie |

It is 1 m at about 1.3 km. The step grows with the *square* of the distance: ten times as
far away, a hundred times as coarse.

</details>

Why are there stripes, then, and not simply white? Your graphics card rounds several times
on the way: in the matrix, when it divides by *w*, and between the corners of the triangle.
So here and there the coloured plate still comes out one step nearer. The plates face you,
but you look past them. Depth counts along the way you look, and not along the line to a
plate. So it changes across the plate, from left to right, and such places line up as
stripes. With every move of the camera they are somewhere else. That is the flicker. Where
they are is up to your card, and at 1 km a metre is enough for one card and not quite for
another. (If you look straight at a pair, a whole plate has one and the same depth. Then it
is luck whether it is white or coloured, all of it or half of it.)

**Work it out:** Chapter 10 had a remedy, a near plane that is farther out, because the step
is divided by *n*. Where would it have to be, so that the green pair can hold its metre? And
what would you lose?

<details>
<summary>Check your answer</summary>

At 6 m. The step is 60 m, and has to be 60 times as small, so the plane has to be 60 times
as far out. But then everything that is closer than 6 m is cut away. And for the blue pair
it would have to be at 54 m.

</details>

### Where all the other steps are

From 0 to 1 a float has 1,065,353,216 values, more than a thousand million. Your ten
kilometres got 84 of them. **Work it out:** how many of all these lie between 0.5 and 1? At
which distance is the depth 0.5? And what are all the others good for?

<details>
<summary>Check your answers</summary>

From one power of two to the next there are 8,388,608. That is less than 1 % of all.

The depth is 0.5 where 0.1 / *d* is 0.5, so 20 cm in front of you. So more than 99 % of all
the steps serve the ten centimetres between 10 and 20 cm in front of your nose. The whole
world behind that has to share the rest.

</details>

**Work it out:** so there are plenty of floats close to 0. How would you get them to where
you need them?

<details>
<summary>Check your answer</summary>

Turn depth round. Let the near plane be 1 and the far plane 0. Then far things land close to
0. In the formula, near and far change places:

$\displaystyle \text{depth}_{\text{rev}} = \frac{n}{f-n}\left(\frac{f}{d} - 1\right) \approx \frac{n}{d}$

This is exactly 1 minus the old depth. Nothing has moved, and 1 m still changes the depth by
*n*/*d*². But where the far things land, the gaps are not the same any more.

</details>

**Work it out** for the green pair, at 10 km. Fill in the second line. (0.00001 lies between
2⁻¹⁷ and 2⁻¹⁶.) How many steps does its metre have now?

| At 10 km | Depth | Change for 1 m | Gap to the next float | Smallest step |
| --- | --- | --- | --- | --- |
| as it is | 0.99999 | 10⁻⁹ | 2⁻²⁴ ≈ 6 × 10⁻⁸ | 60 m |
| turned round | ? | ? | ? | ? |

<details>
<summary>Check your answer</summary>

| At 10 km | Depth | Change for 1 m | Gap to the next float | Smallest step |
| --- | --- | --- | --- | --- |
| turned round | 0.00001 | 10⁻⁹ | 2⁻⁴⁰ ≈ 9 × 10⁻¹³ | 0.9 mm |

The metre has 10⁻⁹ / 2⁻⁴⁰ = 1,100 steps. And the ten kilometres from 10 to 20 km? From
0.000005 to 0.00001 a number doubles, and from a number to its double it is always 8,388,608
steps. It was 84.

</details>

Now you have a rule that is easy to remember. The gap to the next float is at most 2⁻²³ of
the number. The number is *n*/*d* now, so a step is at most 2⁻²³ of the distance:

$$
\Delta_{\min} \le d \cdot 2^{-23}
$$

That is 1.2 mm at 10 km, 3.6 mm at 30 km, and a ten-thousandth of a millimetre at 1 m, so
you have paid nothing for it near you. And the far plane is not in it. It could be
infinitely far away.

**Work it out** for the other three pairs, too, and write the numbers down. In section 6 the
program will count them. (0.0001 lies between 2⁻¹⁴ and 2⁻¹³, 0.00002 between 2⁻¹⁶ and 2⁻¹⁵,
and 0.0000033 between 2⁻¹⁹ and 2⁻¹⁸.)

<details>
<summary>Check your numbers</summary>

- 1 km: 10⁻⁷ / 2⁻³⁷, about 13,700 steps.
- 5 km: 4 × 10⁻⁹ / 2⁻³⁹, about 2,200.
- 30 km: 1.1 × 10⁻¹⁰ / 2⁻⁴², about 490.

</details>

**Work it out:** could you not leave the projection as it is, and compute `1.0 - depth` in a shader?

<details>
<summary>Check your answer</summary>

No. The old depth was rounded to steps of 6 × 10⁻⁸, and what is lost there is gone. One
minus it still has steps of that size. The small number has to come out of the matrix
itself.

</details>

<details>
<summary>And if the depth buffer held whole numbers?</summary>

In an integer format such as `D24` all steps are equal, from 0 to 1. There is no dense end
where the far things could go, so turning it round gains much less. (Not nothing: a part of
the error comes from the arithmetic before the rounding. *Just Cause 2* turned its 24-bit
integer depth round as well, and what was wrong stood still at least, and did not flicker.)
Your engine's depth is a float.

</details>

> **Jump:** until now, depth went from 0 near to 1 far, in everything that you have written.
> From here on it goes the other way in this demo: near is 1, far is 0, and nearer is
> *larger*. In all other demos, and in the shadow maps, it stays as it was. So with whatever
> you take from the engine, ask first which way it believes in. It will not tell you when it
> is the wrong one.

---

## 6. Reversed depth in the frame

<a id="ch35-change-a-convention-as-one-contract"></a>

### Attempt CH35-change-a-convention-as-one-contract: the same lens, the other way round

Rewrite `Projection`, so that the near plane gets the depth 1 and the far plane the depth 0.
The angle and the two distances stay. So does Chapter 10's Y flip, which
`Camera::Projection` made for you until now. Change nothing else yet.

**Acceptance:** on paper, before you build. The third row of your matrix has two numbers
that are not 0. Work out with them which depth a point 10 km in front of you gets. It has to
come out about 5 % smaller than the 0.00001 of section 5. Why is that?

**Transfer:** let the far plane go away to infinity. What becomes of the two numbers, and
what is the depth then?

<details>
<summary>Hint 1: what the function does with its arguments</summary>

`glm::perspective` gives the depth 0 to its third argument, and the depth 1 to its fourth.
(That is so because premake defines `GLM_FORCE_DEPTH_ZERO_TO_ONE`.)

</details>

<details>
<summary>Hint 2: which one has to be the smaller</summary>

None. The formula does not care.

</details>

<details>
<summary>Hint 3: the point 10 km in front of you</summary>

You look along −Z, so its *z* is −10,000. Its *w* is its distance, 10,000, and the depth is
the third row's result divided by it.

</details>

<details>
<summary>Worked solution: <code>Projection</code></summary>

```cpp
// Section 3. Record takes its projection from here. Section 6: the same lens with near and far swapped, so
// near lands on depth 1 and far on 0; then Chapter 10 section 2's Y flip, which Camera::Projection would
// have made.
glm::mat4 HorizonDemo::Projection(float aspect) const
{
    glm::mat4 projection = glm::perspective(m_camera.verticalFov, aspect, m_camera.farPlane, m_camera.nearPlane);
    projection[1][1]     = -projection[1][1];
    return projection;
}
```

The third row holds *n*/(*f* − *n*) = 0.0000005 for *z*, and *n* · *f*/(*f* − *n*) = 0.1 for
the 1. So at 10 km it gives 0.0000005 · (−10,000) + 0.1 = 0.095, and divided by 10,000 that
is 0.0000095. Section 5 took *n*/*d* for it, and so left out the first of the two numbers.
That one brings the depth down to 0 at the far plane, and 10 km are a twentieth of the way
there.

**The transfer.** They become 0 and *n*. Then the depth is exactly *n*/*d*, and nothing is
too far away any more. Some engines do that.

</details>

### Checkpoint 5: the right numbers

**Predict:** you have changed the projection, and nothing else. No pair ties any more. What
will you see? Then build and run.

<details>
<summary>What you see, and why</summary>

Four **white** squares. No stripes, no flicker, and no colour.

The white plates are drawn first. They are farther away, so their depth is *smaller* now.
Then come the coloured ones with a larger depth, and `LESS` says that they are not nearer.
The depth buffer can tell the plates apart at last, and the test takes the wrong one,
everywhere.

</details>

### What else has to follow

**Work it out:** which two other places in your frame still believe that 0 is near?

<details>
<summary>Check your answer</summary>

The comparison in your pipeline, `LESS`. And what is in the depth buffer before you draw:
1.0. That was the far plane, and now it is the near one.

</details>

First the comparison. In `CreateFlatPipeline`, under `.depthWrite`:

```cpp
        .depthCompare     = VK_COMPARE_OP_GREATER,   // section 6: depth runs the other way, so nearer is larger
```

**Predict** once more, then build and run. What do you see?

<details>
<summary>What you see, and why</summary>

Nothing but the pale blue. The pass has cleared the depth to 1.0, and no plate is greater than that.

And **validation is silent**. A test that always fails is allowed. When a picture is empty,
the log need not know why.

</details>

The other place is not yours. `beginScenePass` clears for all demos, so leave it as it is,
and clear once more inside the pass, before the plates. `vkCmdClearAttachments` can stand
between two draws. It sets a rectangle of an attachment to one value: a `VkClearAttachment`
says which attachment and which value (for depth, the aspect names it), and a `VkClearRect`
says where, and on how many layers. Here that is one, and 0 is not allowed. **Write** this
function at file scope, and call it with 0 right after `beginScenePass`:

```cpp
static void clearDepth(VkCommandBuffer commandBuffer, VkExtent2D extent, float depth);
```

**Work it out:** this command writes depth, and right after it your plates test depth. Is a
barrier missing? Ask Chapter 4's three questions.

<details>
<summary><code>clearDepth</code>, and the barrier</summary>

```cpp
// File scope, above the namespace block. Section 6: the depth attachment set to one value everywhere,
// from inside the rendering scope.
static void clearDepth(VkCommandBuffer commandBuffer, VkExtent2D extent, float depth)
{
    const VkClearAttachment attachment{
        .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
        .clearValue = { .depthStencil = { depth, 0 } },
    };
    const VkClearRect rect{ .rect = { { 0, 0 }, extent }, .baseArrayLayer = 0, .layerCount = 1 };
    vkCmdClearAttachments(commandBuffer, 1, &attachment, 1, &rect);
}
```

```cpp
    // Section 6: the far plane is depth 0. One clear inside the scope, and everything drawn after it is
    // tested against 0.
    clearDepth(commandBuffer, extent, 0.0f);
```

There is none missing. The clear writes the depth, and the plates' tests read it, but both
happen inside one rendering scope. There, depth is tested and written in the order in which
you recorded the commands, just as with two draws, one over the other. This is called
**rasterization order**, and this clear belongs to it. The layout does not change, either.
(`vkCmdClearDepthStencilImage` is something else: a transfer, which stands outside of a pass
and does need barriers.)

With `--msaa 4` the pass tests an image with four samples for each pixel. The clear sets all
of them.

</details>

### Checkpoint 6: all four

Build and run. There are four coloured squares, each in a whole white frame, out to 30 km.
Compare them with your screenshot. Then fly. Nothing flickers.

Now hold E for a second. You rise, so the plates have to sink. If they rise with you,
`Projection` has lost the Y flip. With plates like these you would not see that otherwise.

### The steps between the plates

How much room is there now between two plates? Let the program count it.

<a id="ch35-count-the-steps"></a>

### Attempt CH35-count-the-steps: from one float to another

```cpp
static uint32_t stepsApart(float a, float b);     // how many steps from one float to the other
static float    storedDepth(double distance);     // what the depth buffer holds for a surface so far in front of you
```

- `stepsApart` returns 0 if the two are equal, 1 if they are neighbours, and so on. Both are
  positive. A loop with `std::nextafter` could go round a thousand million times. Do it
  without a loop.
- `storedDepth` is section 5's new depth for a surface straight in front of you. Compute it
  in `double`, and round only once, at the end. Why?
- The first one stands at file scope. The second one knows the two planes of this demo, so
  it stands inside the namespace, below `pairDirection`.

**Acceptance:** Checkpoint 7.

**Transfer:** give `stepsApart` the depths of Part 1 instead. What does it say for your four pairs?

<details>
<summary>Hint 1: two neighbours</summary>

1.0 has the bits `0x3F800000`. The next float after it has the bits `0x3F800001`.

</details>

<details>
<summary>Hint 2: the bits of a float</summary>

`std::bit_cast<uint32_t>(a)`, from `<bit>`, gives you the same 32 bits as a whole number.

</details>

<details>
<summary>Hint 3: whole numbers without a sign</summary>

Take the smaller one from the larger one. The other way round, the difference would not be a
small negative number but a very large one.

</details>

<details>
<summary>Worked solution: <code>stepsApart</code> and <code>storedDepth</code></summary>

```cpp
// File scope, above the namespace block. Section 6: how many steps apart two depths are. Positive floats
// are ordered like their bit patterns read as whole numbers, so the difference counts the steps.
static uint32_t stepsApart(float a, float b)
{
    const uint32_t bitsA = std::bit_cast<uint32_t>(a);
    const uint32_t bitsB = std::bit_cast<uint32_t>(b);
    return bitsA > bitsB ? bitsA - bitsB : bitsB - bitsA;
}
```

```cpp
// Section 6: the depth a surface `distance` metres in front of the camera stores: section 5's reversed
// formula, worked in double so that the only rounding is the float's own.
static float storedDepth(double distance)
{
    const double n = NEAR_PLANE;
    const double f = FAR_PLANE;
    return static_cast<float>(n / (f - n) * (f / distance - 1.0));
}
```

A float is first its sign, then its power of two, then its 23 digits. Read as one whole
number, the next float is therefore always the next number (Chapter 22, section 8).

And in `float` the formula itself would round several times. Then you would count your own
mistakes, and not the gaps of the depth buffer.

**The transfer.** 1, 0, 0 and 0. (Or 2, 1, 0 and 0, if you have left out the first fraction
again. A step more or less is luck here.) That is the picture of Part 1, in numbers.

</details>

The panel shows the count for each pair, in the pair's colour. ImGui wants sRGB, so the
colour is converted first:

```cpp
// Section 6: how many steps apart each pair's two plates store their depths.
void HorizonDemo::DrawDepthReadout()
{
    ImGui::SeparatorText("Depth");
    ImGui::TextUnformatted("Steps apart, front plate to back:");
    for (const PlatePair& pair : PLATE_PAIRS)
    {
        const uint32_t  steps = stepsApart(storedDepth(pair.distance), storedDepth(pair.distance + PLATE_GAP));
        const glm::vec3 shown = scene::linearToSrgb(pair.color);   // ImGui's colors are sRGB
        ImGui::TextColored(ImVec4(shown.r, shown.g, shown.b, 1.0f), "  %-5s  %u", pair.label, steps);
    }
}
```

`DrawPanel` calls it at the top, above `DrawCameraControls`:

```cpp
        DrawDepthReadout();     // section 6
```

### Checkpoint 7: your own numbers

Build and run. The panel has a new group, **Depth**. Compare its four numbers with those
that you wrote down in section 5.

<details>
<summary>What it says</summary>

13,730, 2,199, 1,100 and 488. They do not change when you fly, because they belong to plates
that stand straight in front of the start. (The real ones stand up to 18° to the side. That
makes about 5 %.)

</details>

This picture is from the finished demo, with 4x MSAA and without a sky. The island below the
plates comes in Chapters 36 to 38. (It has a sea, too, and that hides the lower edge of the
blue pair.)

![Four plate pairs against the pale blue clear colour, left to right red, yellow, green and blue: each a coloured square without a spot of white in it, in a white frame, above a green island that later chapters add. The sea covers the lower edge of the blue pair, which is the farthest.](images/35-plates-reversed.jpg)

---

## 7. The sky comes back

### Where every demo draws it

Most of your 3D demos can have a sky behind them. This one has had a sky since section 3:
`Setup` makes it last of all, and hands its light to set 0. But nobody fills it, and nobody
draws it. First it needs a sun. One that stands still will do, 35° above the horizon and
behind your right shoulder at the start. The direction in which its light travels goes below
the other constants:

```cpp
// Section 7: the direction sunlight travels, from 35 degrees above the horizon, behind the camera's right
// shoulder at the start. Chapter 25 section 2's sunTravelDirection(35.0f, 160.0f), worked out.
constexpr glm::vec3 SUN_TRAVEL{ -0.280166566f, -0.57357645f, -0.769751132f };
```

`Sky::Update` fills the sky when something has changed. That has to happen outside of the
pass. In `Record`, under `PrepareDraws`:

```cpp
    // Section 7: Chapter 23's sky, baked again only if it changed, before the scene pass. Chapter 28's
    // clouds in it need the camera and the time.
    m_sky.Update(commandBuffer, frame.frameIndex, frame.sky,
                 { .sunDirection   = SUN_TRAVEL,
                   .sunIrradiance  = glm::pi<float>() * glm::vec3(0.90f, 0.85f, 0.80f),
                   .cameraPosition = m_cameraTransform.translation,
                   .time           = m_time });
```

(The sun's light is π times the `sunColor` that you know from Chapter 11. The camera's place
and the time are for Chapter 28's clouds.) And the sky is drawn last, as in every demo,
right above `endScenePass`:

```cpp
    m_sky.Draw(commandBuffer, frameData.view, frameData.projection);
```

Which sky is shown is one setting for all demos, and it is **Off** at every start of your
program. In the window "Tone mapping" open the header **Sky**, and set **Mode** to **Sun
sky**. Then close the header again. While it is open, the window can cover the two pairs on
the right.

**Predict:** build, run, and switch it on. What do you see?

<details>
<summary>What you see, and why</summary>

No sky. Around the plates it is as pale blue as before, and **validation is silent** again.

The sky's shader puts it at the depth 1.0, and it passes where 1.0 is less than what is
there, or equal. That used to mean "where nothing is". But now there is a 0 where nothing
is, and on the plates there is something far below 1. So it passes nowhere.

</details>

### A place for it

**Work it out:** the sky belongs to all demos, so it stays as it is. But there is one moment
in your pass when it would pass its test at *every* pixel. When is that?

<details>
<summary>Check your answer</summary>

Right after `beginScenePass`. At that moment the depth buffer still holds the engine's 1.0.
So draw the sky first, and only then clear to 0. The sky writes no depth, so it leaves
nothing behind.

Take the line away at the end of the pass, and put this right under `beginScenePass`, above
`clearDepth`:

```cpp
    // Section 7: the sky first, while the depth is still the 1.0 the pass cleared it to. Its vertex shader puts
    // it at depth 1.0 and it tests LESS_OR_EQUAL, so it passes at every pixel; it writes no depth.
    m_sky.Draw(commandBuffer, frameData.view, frameData.projection);
```

```text
 depth, in the order the scope records it:
   the pass clears it to 1.0
   the sky tests LESS_OR_EQUAL against 1.0, and writes nothing
   vkCmdClearAttachments sets it to 0
   the plates test GREATER against 0, and write their own
```

</details>

### Checkpoint 8: a sky

Build, run, and switch on **Sun sky**. Behind the plates is the sky with Chapter 28's
clouds, and all four pairs are whole.

**Work it out:**

1. Chapter 23 draws the sky last, and has a reason for it. What does it cost to draw it first?
2. `Sky::Draw` gets your projection. It finds the direction of a pixel by going back from
   the depth 0 into the world (Chapter 23, section 1). In other demos the depth 0 is the
   near plane. What is it here? And is the direction still right?

<details>
<summary>Check your answers</summary>

1. Its shader now runs for every pixel, also for those that a plate covers a moment later.
   It looks into a cube once, and once more for the clouds. That is not much.
2. It is the far plane, 200 km away. The near point and the far point of a pixel lie on one
   line through the camera, so the direction is the same. Chapter 23 did not want to take
   the far one, because its *w* came out of the difference of two numbers that are nearly
   the same. With your matrix it is simply 1/*f*, and nothing is lost. (Only with a far
   plane at infinity you would have to take care. There *w* is 0, and the shader divides by
   it.)

</details>

### The ceiling

Chapter 28's clouds begin at 1,500 m, and they are made to be seen from below. If you rose
above them, they would still hang over your head. So the camera stays below 1,400 m. **Write
it:** a constant `CEILING` under `TRAVEL_LIMIT`, and one line at the end of
`KeepCameraInBounds`.

<details>
<summary>The two pieces</summary>

```cpp
// Section 7: how high it may go: under Chapter 28's cloud layer, which starts at 1,500 m.
constexpr float CEILING = 1400.0f;   // metres
```

```cpp
    position.y = std::min(position.y, CEILING);   // section 7
```

</details>

### Checkpoint 9: the end of the climb

Hold E and Shift. After about seven seconds the height stands still at 1,400 m, and you can
still fly to all sides.

### The frame, as this chapter leaves it

```text
 FrameData: view, Projection() (sections 3, 6), viewProjection, camera   WriteFrameData
 the plates, batched into this slot's instance buffer (section 3)        PrepareDraws
 the sky's bake, if anything changed (section 7; Chapter 23)             Sky::Update
 beginScenePass: color cleared, depth cleared to 1.0 (section 1)         (Chapters 10, 18)
     the sky, at depth 1.0, LESS_OR_EQUAL, writing none (section 7)      Sky::Draw
     depth to 0, in rasterization order (section 6)                      vkCmdClearAttachments
     the plates: flat pipeline, set 0, GREATER (sections 3, 6)           RecordBatches
 endScenePass; the scene target to the composite (Chapter 08)            handBackSceneTarget
```

---

## 8. What reversed depth means for everything else

The rest of the engine still believes in the old direction. **Work it out:** which of these
would go wrong in this demo, and which would not?

1. The renderer's own mesh pipelines, which you used at checkpoint 2.
2. The lighting pass of Chapter 22, section 6. It leaves out every pixel whose depth is 1.0.
3. The depth of a pixel with four samples. Chapter 18, section 3 takes the largest of the
   four, if the card can do that.
4. Chapter 17's shadow maps.
5. Frustum culling, which reads its six planes out of the matrix (Chapter 12, section 10).

<details>
<summary>Check your answers</summary>

1. **Wrong.** They compare with `LESS`, and would draw nothing. So the pipelines of the next
   chapters are all written like your flat one.
2. **Wrong.** "Nothing is here" is a 0 now. The pass would try to light the empty background.
3. **Wrong.** It is meant to be the farthest of the four. The largest is the *nearest* now.
4. **Right.** They are images of their own, with a projection of their own. What they take
   from your camera is its view matrix, its angle and its two distances. They never see your
   projection. And they end at `maxDistance`, 120 m, so a far plane at 200 km does not
   stretch them. Chapter 37 brings them into this demo.
5. **Right.** The near plane comes from "depth above 0", and the far plane from "depth below
   1". Turned round, the two change places, and it is the same six planes.

</details>

Nothing in this demo reads the depth after the pass. If something does one day, its test has
to be turned round, too.

<a id="seeing-far-later-stages"></a>

<details>
<summary>Later, the engine learns it by itself</summary>

After Chapter 39, step 2 of [Renderer convergence](RendererConvergence.md#convergence-visibility-depth) gives the engine a `DepthConvention`.
Then `beginScenePass` clears to 0 by itself, and `clearDepth` goes. The `GREATER` of your
pipeline stays. In the finished program the sky knows about it, too. It compares with
`GREATER_OR_EQUAL` there, so its place in the pass no longer matters, and it is drawn last
again, as in the other demos. `Horizon` is still the only demo that uses any of this.

</details>

---

## If something goes wrong

<details>
<summary>Pictures, and what is behind them</summary>

| What you see | What it is |
| --- | --- |
| Only the sky, no plates | The clear to 0 is missing, or it comes after the plates. Or the comparison is still `LESS` |
| No sky, only the pale blue | The sky is off, or it is drawn after the clear to 0 |
| Every pair is white, or nearly | `GREATER`, but near and far are not exchanged in `Projection`. Then the *farther* plate wins |
| All is upside down, the sky as well | `Projection` has lost the Y flip. The sky gets the same matrix |
| WASD does nothing | ImGui has the keyboard. Click once on the scene |
| `Horizon` is not in the list, or the linker does not find it | `GenerateProjects.bat` has not run since the files were added, or a line is missing in `Main.cpp` |

</details>

## Exit check

Run the finished demo under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses), with **Sun sky** on.

- [ ] From the start all four pairs are whole, and the panel says your four numbers. In your
      screenshot from checkpoint 2 they were not.
- [ ] Fly straight ahead with Shift, then along the edge, then up. The spacing goes to 0.488
      mm, the distance stops at 5,000 and the height at 1,400. No pair flickers on the way.
- [ ] Start it with `--msaa 4`. The picture is the same, with smoother edges.
- [ ] **What is a silent log worth?** Delete the line with `.depthCompare` in
      `CreateFlatPipeline`, build and run. **Predict** three things first: the picture, the
      four numbers on the panel, and what validation says. Then put the line back.

<details>
<summary>Check your prediction</summary>

The sky and the clouds, and no plates: nothing is less than the 0 in the depth buffer. The
four numbers are the same, because the program computes them and never looks into the depth
buffer. And validation is silent. It tells you whether a frame is *allowed*. Whether it is
right, you have to see for yourself.

</details>

---

## Where to go from here

- **To travel farther than 5 km**, give the graphics card no large numbers at all. Take the
  camera's position away from the position of each thing, on the processor and in `double`,
  and let the view matrix only turn. That is *camera-relative rendering*, and near things
  never shake then. (*Unreal Engine 5* does something like it with its "large world
  coordinates": `double` in the program, and in a shader a tile and an offset.) What shakes
  in the program itself, in physics for example, may want a *floating origin*: from time to
  time the whole world is moved, so that you are near its origin again.
- **A world that does not fit into the memory** has to come in pieces, or *tiles*, which are
  loaded around you while you fly. Their uploads must not hold up a frame, and those of this
  engine still wait for the graphics card.
- **Logarithmic depth** is another road to the same end. The fragment shader has to write
  `gl_FragDepth` for it, and that takes away the early depth test (Chapter 15, section 11).

---

## Sources

More of them: [Where each idea comes from](ConceptSources.md#far-view-composition-and-optional-continuations).

- Emil Persson, [*Creating Vast Game Worlds: Experiences from Avalanche Studios*](http://www.humus.name/Articles/Persson_CreatingVastGameWorlds.pdf),
  SIGGRAPH 2012: *Just Cause 2*'s reversed depth, and what it did for a buffer of whole
  numbers (slide 14).
- Nathan Reed, [*Depth Precision Visualized*](https://www.reedbeta.com/blog/depth-precision-visualized/), 2015: standard and reversed depth, integer
  and float, side by side.
- Outerra, [*Maximizing Depth Buffer Range and Precision*](https://outerra.blogspot.com/2012/11/maximizing-depth-buffer-range-and.html), 2012: reversed floating-point
  depth in a renderer of whole planets.
- The Vulkan specification, ["Clear Commands"](https://docs.vulkan.org/spec/latest/chapters/clears.html): `vkCmdClearAttachments` writes in
  rasterization order, as the draws around it do.
- IEEE 754, the standard for floating-point numbers: why the gaps grow with the size.
- Epic Games, [*Large World Coordinates in Unreal Engine 5*](https://dev.epicgames.com/documentation/en-us/unreal-engine/large-world-coordinates-in-unreal-engine-5), and the page on rendering
  that belongs to it.

Next: [36 — Terrain to the Horizon](36-Terrain-To-The-Horizon.md)
