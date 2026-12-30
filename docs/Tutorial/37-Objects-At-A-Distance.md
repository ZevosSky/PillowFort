# 37 — Objects at a Distance

**Chapter 37's pages:** **1. Part 1 — Objects on the ground** · [2. Parts 2 and 3 — Levels
of detail, and trees](ObjectsLevelsAndTrees.md) · [3. Part 4 — Shadows, timers, and a real model](ObjectsShadowsAndTimers.md).

**Goal:** houses, towers and a wood on the island, and each thing is drawn only as finely as its
size on the screen asks for. A house has three versions: one with a door and windows, one
without, and a box. In every frame the program works out how high the house is on the screen,
and shows the version that is good enough. Trees grow around you wherever you fly, and near you
they throw shadows. At the end you know what all this costs.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, in section 1 | Nothing | A house in a file, and something is wrong with it |
| 2, in section 2 | A first `Props`, and the way into the renderer | The same file in the sky of `Horizon` |
| 3, in section 2 | Things that share a file | Three houses side by side |
| 4, end of section 2 | One light for the ground and the houses | Houses in the light, and two distances that you write down |
| 5, in section 3 | Five villages, and buttons that take you there | A village |
| 6, end of section 3 | Three landmarks | Towers, and something is wrong with them, too |
| 7, in section 4 | What puts that right | They stand |

The two other pages have routes of their own.

**ROADMAP:** step 21+ — the `Horizon` demo grows.

**Module:** `Props` (`pf::demos::horizon`), a class of the demo's own. `HorizonDemo` and `Terrain`
grow. Nothing in the engine changes. The houses and trees lie ready in `Assets/Scenes/Horizon/`.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter) lists what is taught here: the levels of a height map as
means, and a blend between two of them (section 4). On page 2 come an object's height on the
screen in pixels (section 5), value noise (section 6), and a remainder that is never
negative (section 7).

**Prerequisites:** [Chapter 36](36-Terrain-To-The-Horizon.md), built and running. From it you need how wide a cell is
at a distance ([section 3](36-Terrain-To-The-Horizon.md#3-height-and-the-rule-for-detail)), `HeightAt` ([section 6](36-Terrain-To-The-Horizon.md#6-standing-on-it-the-cpus-copy)), the levels of the height map
([section 8](TerrainAnIsland.md#8-the-heightmap-on-the-gpu)), and which of them the rings read ([section 9](TerrainAnIsland.md#9-sampling-it)). From earlier chapters:

- Chapter 35: `AddFlatMaterial` ([section 2](35-Seeing-Far.md#2-test-plates)) and the flat pipeline ([section 3](35-Seeing-Far.md#3-a-pipeline-of-the-demos-own-and-the-frame)).
- Chapter 12: nodes ([section 2](12-Scene-Graph.md#2-how-nodes-name-each-other)), their transforms ([section 4](12-Scene-Graph.md#4-world-transforms-top-down)), hidden nodes and
  the list of draws ([section 6](12-Scene-Graph.md#6-the-flat-draw-list)), and what the camera cannot see ([section 10](12-Scene-Graph.md#10-culling-on-the-cpu)).
- Chapter 14: what `ImportUsdFile` adds to a scene ([section 7](14-Importing-USD-Scenes.md#7-the-walk-and-the-public-function)), and the viewer ([section 9](14-Importing-USD-Scenes.md#9-the-usd-viewer)).
- Chapter 19, [section 5](19-Instancing-And-Indirect.md#5-batching-the-draw-list): `PrepareDraws`. Chapter 11, [section 13](11-Meshes.md#13-how-normals-move-the-normal-matrix): how normals move.
- For page 3: shadows (Chapter 17, [sections 2](17-Shadows.md#2-the-lights-camera-fitted-to-what-you-can-see), [5](17-Shadows.md#5-recording-the-shadow-pass-and-its-two-barriers) and [6](17-Shadows.md#6-sampling-it-set-0-bindings-3-and-4-and-a-comparison-sampler)) and `GpuTimestamps`
  (Chapter 24, [section 9](24-Image-Based-Lighting.md#9-both-paths-dome-lights-and-the-cost)).

---

## Where this is going

Chapter 36 made an island, and nothing stands on it. In this chapter it gets five villages, a
lighthouse, a watchtower, a keep on the highest summit, and a wood.

**Work it out:** the nearest village is 1.1 km away on the map. You start 1,000 m up, so
through the air it is 1.4 km. A house is 7 m high and 8 m wide, and consists of 86
triangles. How many pixels does it cover in a window of 720 lines? How many triangles come
to one pixel? (In this window something that is 1 m tall is 624 pixels high from 1 m away.)

<details>
<summary>Check your answer</summary>

7 · 624 / 1,400 is 3 pixels in height, and it is 3 or 4 wide. That is about ten pixels, and more
than eight triangles for each. Nearly all of them are worked out and never seen. And with each small
move of yours another one lies under the middle of a pixel, so the house flickers.

</details>

For the ground there was a way out: a ring that is far away has large cells. A house cannot do
that. It needs other versions of itself, which somebody has made. This is what the chapter is about:

- **Part 1**, on this page: the versions of a house, five villages, and three towers.
- **Part 2**, on [page 2](ObjectsLevelsAndTrees.md): which version is good enough, and when to change.
- **Part 3**, also there: a wood around you, wherever you are.
- **Part 4**, on [page 3](ObjectsShadowsAndTimers.md): shadows, what each part of the frame costs, and a tree that somebody else
  has made.

| New files | What is in them |
| --- | --- |
| `Source/PillowFort/Demos/Horizon/Props.h`, `.cpp` | everything that stands on the ground |
| `Shaders/Horizon/HorizonShading.glsl` | the light and the haze, for the ground and for the things on it |
| `Shaders/Horizon/ForestDensity.glsl` | where trees grow (section 6) |

---

<a id="objects-ground"></a>

# Part 1 — Objects on the ground (sections 1–4)

## 1. Assets with three levels

Seven files in `Assets/Scenes/Horizon/` hold what will stand on the island: a house, a rock, two
trees and three towers. Before you write anything, look at one of them.

### Checkpoint 1: what is wrong with this house?

Start the program from the project's folder, and give the USD viewer the house:

```text
--demo USD --scene Assets/Scenes/Horizon/House.usda
```

Look at the roof and at the walls. Move a little. Then find out where it comes from: open the tree
in the window **Scene**, click a node, and untick **Visible** below the tree.

<details>
<summary>What you find</summary>

The corners of a box stick out of the roof. The walls have two colors at once, in stripes or
specks that change when you move.

The file holds three houses, `LOD0`, `LOD1` and `LOD2`, and they all stand in the same place. Hide
any two of them, and the third one is all right.

The specks come from walls that lie in the same plane. They have almost the same depth, and in
each pixel the rounding decides which of them you see. You know that from Chapter 35's plates.

</details>

### Three versions of a house

They are called **levels of detail**, or LOD for short:

| | What is left of the house | Triangles |
| --- | --- | --- |
| `LOD0` | all of it: a stone base, a door, windows, a chimney | 86 |
| `LOD1` | walls and a roof | 16 |
| `LOD2` | a box | 10 |

**Work it out:** the box has only one color. The house has light walls, a red roof, a grey base, and
a black door and black windows. 50 of the 86 triangles belong to the door and the windows. Which
color should the box have, so that from far away nobody notices the change?

<details>
<summary>Check your answer</summary>

From far away you see a mixture, and what counts in it is the *area*. The door and the windows have
more than half of the triangles, but only 9 of 406 m². So each color is taken times the area of its
faces. Add that up, and divide it by the whole area. This gives (0.37, 0.27, 0.22), a brownish grey.
If you went by the number of triangles, the box would be only half as bright.

</details>

### What the program can rely on

The program knows nothing about houses. It relies on this:

- **The names.** An asset is a file with three meshes, called `LOD0`, `LOD1` and `LOD2`, in metres,
  with +Y up. (USD has a way of its own to say "one of these", the variant set. TinyUSDZ drops
  it, as Chapter 13, section 11 says. So here only the names tell.)
- **y = 0 is where a thing meets the ground.** Below that it goes on. The house has a base that goes
  2 m down, and the keep one of 12 m.
- **Nothing is moved.** The program takes the three meshes, and leaves everything else. If
  the file moves, turns or scales one of its nodes, that is lost.
- **A file whose name begins with `Landmark_`** is something special. Section 5 comes to that.

**Work it out:** what is the base good for? The house is 8 m long, and stands with its
middle on a slope that falls 1 m in 4 along it. How far is it from the lower end of the
house to the ground? How steep may the slope be?

<details>
<summary>Check your answer</summary>

The end is 4 m from the middle, and there the ground is 1 m lower. Without a base you would look
under the house. The base goes 2 m down, so the slope may fall 2 m in 4.

</details>

These are all seven:

| Asset | `LOD0` | `LOD1` | `LOD2` | How high it stands above the ground |
| --- | --- | --- | --- | --- |
| `Pine` | 82 | 32 | 6 | 12 m |
| `Broadleaf` | 160 | 44 | 8 | 10 m |
| `Rock` | 144 | 36 | 8 | 1 m |
| `House` | 86 | 16 | 10 | 7 m, its chimney 8 |
| `Landmark_Lighthouse` | 360 | 128 | 10 | 52 m |
| `Landmark_Tower` | 126 | 52 | 10 | 62 m |
| `Landmark_Keep` | 534 | 14 | 10 | 86 m |

The keep is far larger than a real one. All three towers are there to be seen from kilometres away.

<details>
<summary>Where the files come from</summary>

A Python script has written them, `Assets/Scenes/make_horizon_props.py`. You do not have to run it.
All seven are made in the same way. This is the pine:

```python
# A pine, 12 m tall: a trunk and three stacked cones; then two; then one four-sided pyramid.
PINE = {"Bark": (0.16, 0.10, 0.06), "Needles": (0.04, 0.11, 0.04)}
pine = [Shape(), Shape(), Shape()]
frustum(pine[0], "Bark", 0.35, 0.20, -1.0, 4.0, 8, top=False, bottom=False)
for r, y0, y1 in [(3.2, 2.5, 7.0), (2.5, 5.0, 9.5), (1.7, 7.5, 12.0)]:
    frustum(pine[0], "Needles", r, 0.0, y0, y1, 12)
frustum(pine[1], "Bark", 0.35, 0.20, -1.0, 4.0, 4, top=False, bottom=False)
for r, y0, y1 in [(3.2, 2.5, 8.5), (2.3, 6.0, 12.0)]:
    frustum(pine[1], "Needles", r, 0.0, y0, y1, 7)
frustum(pine[2], "Needles", 3.0, 0.0, -1.0, 12.0, 4)
write("Pine", PINE, pine)
```

`frustum` puts a cone around +Y into a shape: its color, its radius at the bottom and at the top,
where it begins and ends, and how many sides it has. A tree is a trunk with three cones, then with
two, and then one pyramid with four sides. Appendix A, on page 3, says more.

</details>

---

## 2. A scene of the demo's own

In the viewer you have hidden two of three nodes by hand. Now the program has to do that, for each
thing on the island, in every frame. Chapter 12's scene graph has what it needs: a node for each
thing, a child for each level, and a flag that hides a node with everything under it.

But first you put the same muddle into `Horizon`. When you see it there, the way from the file to
the screen works.

> **Jump:** you have put the plates into a list by hand. From here on a scene fills the list. Keep
> this way in mind: nodes, then `CollectDraws`, a list of `DrawItem`s, `PrepareDraws`, and
> `RecordBatches`, which calls your own code once for each material.

### The file, as it is

The things get a class of their own, as the ground has `Terrain`. There is no Vulkan in it, only a
scene. **`Props.h`**:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 37: objects on the ground, each drawn at the level of detail its size on screen asks for
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Horizon/Props.h
#pragma once

#include "PillowFort/Demos/Horizon/Terrain.h"
#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/Scene/Bounds.h"
#include "PillowFort/Scene/DrawItem.h"
#include "PillowFort/Scene/Scene.h"

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace pf::demos::horizon {

// Everything that stands on the terrain, in a scene graph of its own (Chapter 12). CPU state only: the demo
// keeps it across Teardown, as it keeps the camera, and registers its meshes and materials in every Setup.
class Props
{
public:
    InitializationResult Load(const std::filesystem::path& folder);
    bool                 Loaded() const { return m_scene.MeshCount() > 0; }   // for now
    const scene::Scene&  World() const { return m_scene; }   // section 2: its meshes and materials, to register

    void CollectDraws(const scene::Frustum& frustum, std::vector<scene::DrawItem>& draws) const;

private:
    scene::Scene            m_scene;
};

} // namespace pf::demos::horizon
```

**`Props.cpp`**:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 37: objects on the ground, each drawn at the level of detail its size on screen asks for
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Horizon/Props.cpp
#include "PillowFort/Demos/Horizon/Props.h"

#include "PillowFort/ErrorReporting/Log.h"
#include "PillowFort/UsdImport/UsdImport.h"

#include <glm/gtc/quaternion.hpp>

#include <format>

namespace pf::demos::horizon {

// For now: one file as it is, hung into the air in front of the viewpoint.
InitializationResult Props::Load(const std::filesystem::path& folder)
{
    if (auto result = usd_import::ImportUsdFile(folder / "House.usda", m_scene); !result) { return result; }
    const scene::NodeIndex house = m_scene.GetNode(scene::ROOT_NODE).children.back();   // the file's node
    m_scene.EditLocal(house).translation = { 0.0f, 988.0f, -40.0f };   // the viewpoint is at 1,000 m
    m_scene.UpdateWorldTransforms();
    return InitializationResult::success();
}

void Props::CollectDraws(const scene::Frustum& frustum, std::vector<scene::DrawItem>& draws) const
{
    m_scene.CollectDraws(draws, &frustum);   // Chapter 12: each shown level's mesh, culled by its box
}

} // namespace pf::demos::horizon
```

`ImportUsdFile` puts everything from the file under one node, and that is the last child of the
root (Chapter 14, section 7). This node gets a place in the air, 40 m in front of the point from
where you start.

`HorizonDemo.h` gets an include, a private function, a list next to `m_plates`, and the props. The
props go to the end, to the state that survives `Teardown`:

```cpp
#include "PillowFort/Demos/Horizon/Props.h"

    InitializationResult RegisterProps();                                      // Chapter 37: section 2

    // Chapter 37: what the props draw this frame.
    std::vector<scene::DrawItem>   m_draws;

    // Chapter 37: the props.
    Props                           m_props;
```

### Numbers that have to agree

A `DrawItem` names its mesh and its material by number. Here the numbers are those of the scene in
`Props`. The renderer gives out numbers of its own, in the order in which you add things to it.

**Work it out:** what has to be true so that both mean the same? Do the props go into the renderer
before `CreatePlates`, or after it? What would you see if you took the wrong one?

<details>
<summary>Check your answer</summary>

The scene's meshes and materials have to be the first ones that the renderer gets, in the scene's
order. So they come before `CreatePlates`. If they came after it, the scene's mesh 0 would be the
renderer's mesh 0, and that is the square of a plate. You would see a square where a wall should be,
in the color of one of the plates.

</details>

**Write `RegisterProps`**, at the end of `HorizonDemo.cpp`. For each mesh of
`m_props.World()` it calls `m_sceneRenderer.AddMesh(mesh.data, number)`, and for each
material `AddFlatMaterial`, with the material's name and its `baseColor`. Compare each
number that you get back with the scene's, and return a failure if they differ. Then a
mistake in the order cannot stay hidden.

<details>
<summary><code>RegisterProps</code></summary>

```cpp
// Chapter 37 section 2: the props' meshes and materials, in index order, as the USD viewer registers its scene
// (Chapter 14 section 9): a DrawItem from the props' scene then means the same mesh and material here. Every
// material is drawn in its base color.
InitializationResult HorizonDemo::RegisterProps()
{
    const scene::Scene& world = m_props.World();
    for (uint32_t mesh = 0; mesh < world.MeshCount(); ++mesh)
    {
        uint32_t uploaded = scene::NO_COMPONENT;
        if (auto result = m_sceneRenderer.AddMesh(world.GetMesh(mesh).data, uploaded); !result) { return result; }
        if (uploaded != mesh) { return InitializationResult::failure("Prop mesh registration changed its index."); }
    }
    for (uint32_t material = 0; material < world.MaterialCount(); ++material)
    {
        const scene::Material& source = world.GetMaterial(material);
        uint32_t uploaded = scene::NO_COMPONENT;
        if (auto result = AddFlatMaterial(source.name.c_str(), glm::vec3(source.baseColor), uploaded); !result) { return result; }
        if (uploaded != material) { return InitializationResult::failure("Prop material registration changed its index."); }
    }
    return InitializationResult::success();
}
```

</details>

In `Setup` this takes the place of the line that calls `CreatePlates`:

```cpp
    // Chapter 37 section 2: the props, imported once per demo object; then their meshes and materials, before
    // anything else, so that the scene's indices are the scene renderer's too. Missing files are reported,
    // and the demo runs without props.
    if (!m_props.Loaded())
    {
        const std::filesystem::path folder = executableDirectory() / "Assets" / "Scenes" / "Horizon";
        if (auto result = m_props.Load(folder); !result)
        {
            Log::warning(std::format("No props: {}", result.message()).c_str());
        }
    }
    if (auto result = RegisterProps(); !result) { return result; }
    if (auto result = CreatePlates(); !result) { return result; }                                                        // Chapter 35 section 2
```

`Loaded` keeps the file from being read twice. The scene stays when you go to another demo, but the
renderer is made anew each time. So the meshes have to be registered in every `Setup`.

`Record` collects what the camera sees, right below `WriteFrameData`, and adds the plates if
you want to see them. The call of `PrepareDraws` with its comment is replaced:

```cpp
    // Chapter 37 section 2: what the camera sees of the props.
    m_props.CollectDraws(scene::frustumFromViewProjection(frameData.viewProjection), m_draws);
    if (m_showPlates)                // Chapter 36 section 1: the plates, while the panel shows them
    {
        m_draws.insert(m_draws.end(), m_plates.begin(), m_plates.end());
    }
```

```cpp
    // Chapter 35 section 3: the plates, sorted and batched into this slot's instance buffer, before anything
    // binds set 0. Chapter 37: the props with them.
    if (auto result = m_sceneRenderer.PrepareDraws(frame.frameIndex, m_draws); !result) { return result; }
```

At the end of the scene pass, the draw stands in an `if (m_showPlates)`. That `if` goes, with its
braces. The draw runs in every frame now, with whatever is in the list.

`HorizonDemo.cpp` needs `PillowFort/ErrorReporting/Log.h`, `PillowFort/Scene/Bounds.h`,
`PillowFort/VulkanGraphics/ExecutableFiles.h`, `<filesystem>` and `<format>`.

### Checkpoint 2: the same house, in the sky

Two files are new, so run `GenerateProjects.bat`. Build, and start with `--demo Horizon`.
(Switch the sky on, here and at every checkpoint of this chapter: Chapter 35, section 7.)

The house from the viewer hangs in front of you, a little below the middle, with the box in it. The
log says:

```text
House.usda: imported 6 nodes, 3 meshes (112 triangles), 0 cameras.
```

If there is no house, look for `No props` in the log. Then `Assets/Scenes/Horizon/` is not beside
the program. A build copies it there.

### One file, many houses

Sixty houses will stand on the island. **Work it out:** you could import the file sixty times. What
would you have in memory then, and what would the renderer have to upload? Which part of a node lets
you do better?

<details>
<summary>Check your answer</summary>

180 meshes, and always the same three. But a node does not hold a mesh. It holds the *number* of a
mesh. So sixty houses can share three meshes.

</details>

So each file is imported once, and its node is hidden for good. It is the **prototype**. Nobody ever
sees it, but its three meshes are used again and again. Each house on the island is a node of its
own with three children, and each child shows one of these meshes.

In `Props.h` the first two functions change, and there is a third one:

```cpp
    // Section 2: once per demo object. Every asset file into the scene as a hidden prototype.
    InitializationResult Load(const std::filesystem::path& folder);
    bool                 Loaded() const { return !m_assets.empty(); }

    // Once, before the first frame.
    void Place();
```

This is the whole private part now:

```cpp
    static constexpr uint32_t NO_ASSET = UINT32_MAX;

    // Section 2: one imported file: its name, and its three levels' meshes.
    struct Asset
    {
        std::string             name;
        std::array<uint32_t, 3> meshes{};
    };

    // Section 2: one object in the world: a node where it stands, and under it a node per level.
    struct Object
    {
        scene::NodeIndex                node = scene::INVALID_NODE;
        std::array<scene::NodeIndex, 3> levels{};
        uint32_t                        asset = NO_ASSET;
        glm::vec2                       xz{ 0.0f };
        float                           scale = 1.0f;
    };

    uint32_t LoadAsset(const std::filesystem::path& file);                              // section 2
    uint32_t FindAsset(const std::string& name) const;                                  // section 2
    Object&  AddObject(uint32_t asset, glm::vec2 xz, float turn, float scale);          // section 2
    void     SetAsset(Object& object, uint32_t asset);                                  // section 2

    scene::Scene            m_scene;
    std::vector<Asset>      m_assets;
    std::vector<Object>     m_objects;
```

An `Asset` is one file. An `Object` is one thing in the world, and `asset` says what it is.

In `Props.cpp` two helpers go above the namespace. The first one finds a node by its name:

```cpp
// File scope, above the namespace block. Section 2: the first node named `name` below `node`, depth first.
static pf::scene::NodeIndex findNode(const pf::scene::Scene& scene, pf::scene::NodeIndex node, const std::string& name)
{
    for (const pf::scene::NodeIndex child : scene.GetNode(node).children)
    {
        if (scene.GetNode(child).name == name)
        {
            return child;
        }
        if (const pf::scene::NodeIndex found = findNode(scene, child, name); found != pf::scene::INVALID_NODE)
        {
            return found;
        }
    }
    return pf::scene::INVALID_NODE;
}

// File scope, above the namespace block. Section 2: a path's last part as UTF-8, for names and messages:
// path::string() would convert it to the ANSI code page on Windows. The third copy of Chapter 13 section
// 13's toUtf8, after UsdImport.cpp's and the USD viewer's.
static std::string utf8(const std::filesystem::path& path)
{
    const std::u8string text = path.u8string();
    return std::string(text.begin(), text.end());
}
```

`Load` reads all seven files now, and `LoadAsset` one of them. They take the place of the
old `Load`:

```cpp
// Section 2: the files make_horizon_props.py writes, in Assets/Scenes/Horizon/.
constexpr std::array<const char*, 7> ASSET_FILES{
    "Pine.usda", "Broadleaf.usda", "Rock.usda", "House.usda",
    "Landmark_Lighthouse.usda", "Landmark_Tower.usda", "Landmark_Keep.usda",
};

InitializationResult Props::Load(const std::filesystem::path& folder)
{
    for (const char* file : ASSET_FILES)
    {
        if (LoadAsset(folder / file) == NO_ASSET)
        {
            *this = Props{};
            return InitializationResult::failure(std::format("{} is missing, or has no LOD0 to LOD2.", file));
        }
    }
    return InitializationResult::success();
}
```

```cpp
// Section 2: one file, appended to the scene under a node of its own, which is hidden: a prototype, whose
// levels' meshes every copy shares. It must have children LOD0, LOD1, and LOD2, each with a mesh.
uint32_t Props::LoadAsset(const std::filesystem::path& file)
{
    if (auto result = usd_import::ImportUsdFile(file, m_scene); !result)
    {
        Log::warning(std::format("Props: {}", result.message()).c_str());
        return NO_ASSET;
    }
    const scene::NodeIndex prototype = m_scene.GetNode(scene::ROOT_NODE).children.back();   // the file's node
    m_scene.SetVisible(prototype, false);

    Asset asset{ .name = utf8(file.stem()) };
    for (uint32_t level = 0; level < 3; ++level)
    {
        const scene::NodeIndex node = findNode(m_scene, prototype, std::format("LOD{}", level));
        if (node == scene::INVALID_NODE || m_scene.GetNode(node).mesh == scene::NO_COMPONENT)
        {
            Log::warning(std::format("Props: {} has no mesh named LOD{}.", utf8(file.filename()), level).c_str());
            return NO_ASSET;
        }
        asset.meshes[level] = m_scene.GetNode(node).mesh;
    }
    m_assets.push_back(asset);
    return static_cast<uint32_t>(m_assets.size() - 1);
}
```

If a file is missing or has no `LOD0`, you get a line in the log, and an island without houses.

Below that come two short ones: one finds an asset by its name, the other one tells an object what
it is.

```cpp
uint32_t Props::FindAsset(const std::string& name) const
{
    for (uint32_t asset = 0; asset < m_assets.size(); ++asset)
    {
        if (m_assets[asset].name == name)
        {
            return asset;
        }
    }
    return NO_ASSET;
}
```

```cpp
// Section 2: what an object draws, at each level: the asset's three meshes. Section 7: a slot of the pool
// changes asset when it is given another tree.
void Props::SetAsset(Object& object, uint32_t asset)
{
    object.asset = asset;
    if (asset == NO_ASSET)
    {
        return;
    }
    for (uint32_t level = 0; level < 3; ++level)
    {
        m_scene.SetMesh(object.levels[level], m_assets[asset].meshes[level]);
    }
}
```

(Why is that a function of its own? In section 7 a tree will turn into another tree.)

<a id="ch37-objects-retain-their-hierarchy"></a>

### Attempt CH37-objects-retain-their-hierarchy: one asset, many things

Write `AddObject`, above `SetAsset`. It puts one thing into the world:

```cpp
Props::Object& Props::AddObject(uint32_t asset, glm::vec2 xz, float turn, float scale)
```

- A new node under the root. It stands at `xz`, at the height 0. It is turned around +Y by
  `turn`, in radians, and it is `scale` times as large as in the file.
- Under it a node for each level. `SetAsset` gives them their meshes.
- Only `LOD0` is to be seen for now.
- The object goes to the end of `m_objects`. The function returns it.

So that you can see all three levels, `Place` puts three houses into the air. In each of them it
shows another level. It goes below `SetAsset`:

```cpp
// For now: three houses in the air in front of the viewpoint, each at another level.
void Props::Place()
{
    if (!Loaded() || !m_objects.empty())
    {
        return;   // nothing to place, or placed already
    }
    for (uint32_t level = 0; level < 3; ++level)
    {
        const glm::vec2 xz{ 14.0f * static_cast<float>(level) - 14.0f, -45.0f };
        const Object&   house = AddObject(FindAsset("House"), xz, glm::radians(30.0f), 1.0f);
        m_scene.EditLocal(house.node).translation.y = 988.0f;
        for (uint32_t other = 0; other < 3; ++other)
        {
            m_scene.SetVisible(house.levels[other], other == level);
        }
    }
    m_scene.UpdateWorldTransforms();
}
```

`Setup` calls it when the terrain is ready, above the sky:

```cpp
    m_props.Place();   // Chapter 37 section 2: once
```

**Acceptance:** Checkpoint 3.

**Transfer:** You keep the reference that `AddObject` returns, and call `AddObject` once
more. Then you move the first house through your reference. What can happen?

<details>
<summary>Hint 1: what a node needs</summary>

`m_scene.AddNode(name, parent, transform)` returns the number of the new node. A `scene::Transform`
has a `translation`, a `rotation` and a `scale`.

</details>

<details>
<summary>Hint 2: a turn around +Y</summary>

`glm::angleAxis(turn, axis)` makes the quaternion. `Props.cpp` includes its header already.

</details>

<details>
<summary>Hint 3: what comes when</summary>

`SetAsset` gives meshes to `object.levels`. So the three nodes have to be there before you call it.
And copy the object into the list last, when everything is in it.

</details>

<details>
<summary>Worked solution: <code>AddObject</code></summary>

```cpp
// Section 2: a node where the object stands, turned and scaled, and under it one node per level, each showing
// the asset's mesh for that level. Section 5 shows one of them at a time.
Props::Object& Props::AddObject(uint32_t asset, glm::vec2 xz, float turn, float scale)
{
    Object object{ .xz = xz, .scale = scale };
    object.node = m_scene.AddNode(std::format("Prop {}", m_objects.size()), scene::ROOT_NODE,
                                  scene::Transform{ .translation = { xz.x, 0.0f, xz.y },
                                                    .rotation    = glm::angleAxis(turn, glm::vec3(0.0f, 1.0f, 0.0f)),
                                                    .scale       = glm::vec3(scale) });
    for (uint32_t level = 0; level < 3; ++level)
    {
        object.levels[level] = m_scene.AddNode(std::format("LOD{}", level), object.node);
    }
    m_scene.SetVisible(object.levels[1], false);
    m_scene.SetVisible(object.levels[2], false);
    SetAsset(object, asset);
    m_objects.push_back(object);
    return m_objects.back();
}
```

**The transfer.** Your reference may point to nothing. `m_objects` is a vector. When it has no room
for one more object, it moves all of them to another place in memory, and your reference still
points to the old one. That is why `Place` is done with each house before it makes the next one. The
number of a node would stay right.

</details>

### Checkpoint 3: three houses in a row

Build. Three houses hang side by side: one with a door, windows and a chimney, one with
walls and a roof, and a box. All three come out of one file, and the log says now that seven
files were imported.

If you see one house with everything in it, all three stand in the same place, or `SetVisible` hides
nothing.

### Lit like the ground

The houses look as if they were cut out of paper. A wall in the sun and a wall in the shade have the
same color. And from far away they would stand sharp and clear in front of hills that fade into the
haze.

The ground has all that already: `lightAt`, `skyColor` and the line with the haze, in
`Terrain.frag.glsl`. You could write it once more for the houses. But then there are two of them,
and one day somebody changes only one. So it goes into an include, and both shaders use it.

**Work it out:** `lightAt`, `skyColor` and the line with the haze read some values that they did not
get as parameters. Which of these can every shader of this demo read? Which belong to the ground?

<details>
<summary>Check your answer</summary>

`frame` is in set 0, and so are the two cubes of the sky. Every pipeline of this demo has set 0. But
`terrain.flags` and `terrain.sky` are the push constants of the ground. An include for everybody
cannot use them, so they have to become parameters.

</details>

<a id="ch37-one-light"></a>

### Attempt CH37-one-light: the light in one place

Write `Shaders/Horizon/HorizonShading.glsl` with these three functions:

```glsl
vec3 lightAt(vec3 N);
vec3 skyColor(vec3 direction, bool skyOn, vec3 fallback);
vec3 hazed(vec3 color, vec3 V, float range, bool skyOn, vec4 sky);
```

- `lightAt` is the ground's, unchanged.
- `skyColor` gives you `fallback` if `skyOn` is false.
- `hazed` lets `color` fade into the sky behind it. `range` is how far away the surface is, and `V`
  points from it to your eye. `sky` is what the ground has in `terrain.sky`: a color for the case
  that the sky is off, and in `w` how far the haze lets you see.

The file has this frame:

```glsl
// Shaders/Horizon/HorizonShading.glsl - Chapter 37 section 2: the light and the haze every surface of the
// Horizon demo shares: Chapter 36's ground and sea, and the objects that stand on them. An include: the
// including shader has included FrameBlock.glsl first. Declares set 0 bindings 10 and 11.
#ifndef PF_HORIZON_SHADING_GLSL
#define PF_HORIZON_SHADING_GLSL

layout(set = 0, binding = 10) uniform samplerCube skyDiffuse;    // Chapter 24's light, E / pi
layout(set = 0, binding = 11) uniform samplerCube skySpecular;   // level 0 is the sky itself

// The three functions go here.

#endif
```

Then make the ground use it. In `Terrain.frag.glsl` two functions and two lines are too many now.

**Acceptance:** There is a new file, so run `GenerateProjects.bat`. Build. The island looks
as before: the sea mirrors the sky, and far hills fade. The slider **Haze (m)** still works,
with the sky on and with the sky off.

**Transfer:** The sky is off. What do far hills fade into? What would you see if `hazed` faded into
black instead?

<details>
<summary>Hint 1: what does not change</summary>

`lightAt` can be cut and pasted. In `skyColor` only the first lines change.

</details>

<details>
<summary>Hint 2: which direction is behind the surface</summary>

`V` points to your eye. So you look along −V, and that is where the sky behind the surface is.

</details>

<details>
<summary>Hint 3: the places in <code>Terrain.frag.glsl</code></summary>

The include stands below the push constants. The two lines with the bindings 10 and 11 go, because
the include has them. `waterColor` calls `skyColor`, and `main` has the line with the haze.

</details>

<details>
<summary>Worked solution: <code>HorizonShading.glsl</code>, and the ground that uses it</summary>

```glsl
// Chapter 36 section 4: Chapter 11's light, for a matte surface facing N: the sun, whose sunColor is already
// E / pi, and the light from everywhere else, which is Chapter 24's sky when it lights the scene.
vec3 lightAt(vec3 N)
{
    vec3 ambient = frame.ambientMode == AMBIENT_SKY ? texture(skyDiffuse, N).rgb : frame.ambientColor.rgb;
    return frame.sunColor.rgb * max(dot(N, -frame.sunDirection.xyz), 0.0) + ambient;
}

// Chapter 36 section 10: the sky in a direction, lifted to the horizon if it points below it (on the open
// sea, that is more sea, about as bright as the horizon). With the engine's sky off, `fallback`: the demo's
// clear color.
vec3 skyColor(vec3 direction, bool skyOn, vec3 fallback)
{
    if (!skyOn)
    {
        return fallback;
    }
    direction = normalize(vec3(direction.x, max(direction.y, 0.0), direction.z));
    return textureLod(skySpecular, direction, 0.0).rgb;
}

// Chapter 36 section 11: haze. A surface `range` metres away along -V (V is unit, toward the eye) fades into
// the sky behind it: the fraction left is exp(-range / hazeDistance). `sky` is TerrainDraw::sky: rgb the
// fallback, w the haze distance.
vec3 hazed(vec3 color, vec3 V, float range, bool skyOn, vec4 sky)
{
    return mix(color, skyColor(-V, skyOn, sky.rgb), 1.0 - exp(-range / sky.w));
}
```

In `Terrain.frag.glsl`, in place of the two bindings, the old `lightAt` and the old `skyColor`:

```glsl
#include "HorizonShading.glsl"   // Chapter 37 section 2: lightAt, skyColor and hazed, the objects' too
```

In `waterColor`, in place of the line that begins with `vec3  mirror`:

```glsl
    bool  skyOn     = (terrain.flags & TERRAIN_SKY) != 0u;
    vec3  mirror    = skyColor(R, skyOn, terrain.sky.rgb) + PI * frame.sunColor.rgb * lobe;   // the sun's irradiance, E
```

In `main`, in place of the line with the haze:

```glsl
    color = hazed(color, V, range, (terrain.flags & TERRAIN_SKY) != 0u, terrain.sky);
```

**The transfer.** They fade into the color with which `Record` clears the picture, and that is what
stands behind them. With black, the hills would get darker the farther away they are, and the last
of them would stand black before a pale blue.

</details>

### The same light on the houses

The flat pipeline needs three things for that: a normal, a place in the world, and what the ground
has in its push constants.

In `HorizonTypes.h`, `FlatDraw` grows:

```c
/* The flat pipeline's push constants: one material's color, for one run of draws (section 3). Chapter 37
   section 2: and how to light it. */
struct FlatDraw
{
    vec4 baseColor;   /*  0  linear rgb; alpha unused */
    vec4 sky;         /* 16  Chapter 37: TerrainDraw::sky, the sky's color when it is off and the haze distance */
    uint flags;       /* 32  Chapter 37: FLAT_* */
    uint padding0;    /* 36  keeps the size a multiple of 16 */
    uint padding1;    /* 40 */
    uint padding2;    /* 44 */
};

/* Chapter 37: bits of FlatDraw::flags. With none, a plate's color exactly, as Chapter 35 drew it. */
#define FLAT_LIT      1u   /* section 2: lit by the sun and the sky, shadowed and hazed, as the terrain is */
#define FLAT_SKY      2u   /* section 2: the engine's sky is on (TERRAIN_SKY's twin) */
```

and so does the check at the end of the file:

```c
    static_assert(sizeof(FlatDraw) == 48, "FlatDraw layout drifted.");
```

**`Flat.vert.glsl`** reads the normal, and hands on where the vertex is in the world. These lines go
below the first `in`:

```glsl
layout(location = 1) in vec3 inNormal;     // Chapter 37: the next 12

layout(location = 0) out vec3 worldPosition;   // Chapter 37
layout(location = 1) out vec3 worldNormal;     // Chapter 37
```

and this is what `main` does now:

```glsl
    InstanceData instance = instances[gl_InstanceIndex];
    vec4 world    = instance.model * vec4(inPosition, 1.0);
    worldPosition = world.xyz;
    worldNormal   = instance.normalMatrix * inNormal;   // Chapter 11's normal matrix, which PrepareDraws wrote
    gl_Position   = frame.viewProjection * world;
```

The pipeline has to say where the normal is in a vertex. If it does not, validation
complains about an input that nobody describes. In `CreateFlatPipeline` this takes the place
of `binding` and `position`, with the comment above them:

```cpp
    // Chapter 11's vertex buffer, of which the shader reads only the position. Chapter 37: and the normal.
    const VkVertexInputBindingDescription binding{
        .binding   = 0,
        .stride    = sizeof(scene::Vertex),
        .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
    };
    const std::array<VkVertexInputAttributeDescription, 2> attributes{ {
        { .location = 0, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(scene::Vertex, position) },
        { .location = 1, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(scene::Vertex, normal) },
    } };
```

and `.vertexAttributes` gets both:

```cpp
        .vertexAttributes = attributes,
```

**`Flat.frag.glsl`**, whole:

```glsl
// Shaders/Horizon/Flat.frag.glsl - Chapter 35 section 3: one color per material and no light, so a plate
// reads as exactly its color in a screenshot. Chapter 37 section 2: and for the objects, the same color lit
// and hazed as the ground around them is.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"   // Chapter 37: the camera, the sun, the ambient light
#include "HorizonTypes.h"    // FlatDraw

layout(push_constant) uniform FlatBlock
{
    FlatDraw draw;
};

#include "HorizonShading.glsl"   // Chapter 37: the terrain's lightAt and hazed

layout(location = 0) in vec3 worldPosition;   // Chapter 37
layout(location = 1) in vec3 worldNormal;     // Chapter 37

layout(location = 0) out vec4 outColor;

void main()
{
    vec3 color = draw.baseColor.rgb;
    if ((draw.flags & FLAT_LIT) != 0u)
    {
        // Chapter 37 section 2: the terrain's light and haze. The normal faces the side being drawn: a
        // double-sided mesh shows its back faces too (Chapter 11).
        vec3  N         = normalize(worldNormal) * (gl_FrontFacing ? 1.0 : -1.0);
        color *= lightAt(N);

        vec3  toEye = frame.cameraPosition.xyz - worldPosition;
        float range = length(toEye);
        color = hazed(color, toEye / range, range, (draw.flags & FLAT_SKY) != 0u, draw.sky);
    }
    outColor = vec4(color, 1.0);
}
```

A plate must keep its exact color, because it is a test. So each material says whether it is
lit. In `HorizonDemo.h`, `AddFlatMaterial` gets one more parameter, and next to
`m_materialColors` there is a second list:

```cpp
    InitializationResult AddFlatMaterial(const char* name, glm::vec3 color, uint32_t& index, bool lit = false);   // section 2; Chapter 37 section 2: lit

    std::vector<uint32_t>        m_materialFlags;    // Chapter 37: by material index, FLAT_LIT or not
```

and in `HorizonDemo.cpp`

```cpp
// A material the flat pipeline can draw: registered with the scene renderer, which batches by material,
// and its color kept here, under the same index, for the run's push constant. Chapter 37 section 2: and
// whether it is lit, which the plates are not.
InitializationResult HorizonDemo::AddFlatMaterial(const char* name, glm::vec3 color, uint32_t& index, bool lit)
{
    if (auto result = m_sceneRenderer.AddMaterial(scene::Material{ .name = name, .baseColor = glm::vec4(color, 1.0f) }, index);
        !result) { return result; }
    m_materialColors.resize(std::max<std::size_t>(m_materialColors.size(), index + 1));
    m_materialColors[index] = glm::vec4(color, 1.0f);
    m_materialFlags.resize(m_materialColors.size());
    m_materialFlags[index] = lit ? FLAT_LIT : 0u;
    return InitializationResult::success();
}
```

In `Teardown`, below the colors:

```cpp
    m_materialFlags.clear();    // Chapter 37
```

In `RegisterProps` the call passes `true`, so the houses are lit:

```cpp
        if (auto result = AddFlatMaterial(source.name.c_str(), glm::vec3(source.baseColor), uploaded, true); !result) { return result; }
```

The color behind everything is needed by the houses, too. `FALLBACK_SKY` moves from `Terrain.cpp` to
`Terrain.h`, below `TERRAIN_RINGS`:

```cpp
// Chapter 36 section 10: what the sky is with the engine's sky off: the demo's clear color (Chapter 35
// section 1), so the haze fades far ground into the background. Chapter 37: here, so the objects' haze
// reads it too.
inline constexpr glm::vec3 FALLBACK_SKY{ 0.45f, 0.60f, 0.80f };
```

Last, `Record`. The ground and the houses both have to know whether the sky is on:

```cpp
    const bool skyOn = frame.sky.mode != SkyMode::Off;
    m_terrain.Record(commandBuffer, m_sceneRenderer, frame.frameIndex, m_terrainSettings, m_ringCenter, skyOn);
```

and in the callback of `RecordBatches`:

```cpp
        const FlatDraw draw{
            .baseColor = m_materialColors[run.material],
            .sky       = glm::vec4(FALLBACK_SKY, m_terrainSettings.hazeDistance),   // Chapter 37: the terrain's
            .flags     = m_materialFlags[run.material] | (skyOn ? FLAT_SKY : 0u),
        };
```

### Checkpoint 4: from how far away is it good enough?

Build. The sun stands behind your right shoulder. So the walls that face you are bright, and
those on the left get hardly any of it.

Now comes the question of this whole chapter, and your own eyes answer it. Click on the
scene, and tap S to go back, some metres at a time. Compare the houses.

1. From where on does the one in the middle look like the one on the left?
2. From where on could the box on the right be a house?

**Write both distances down.** The houses stand at z = −45, and the panel shows your own z under
**Position**. You need them in section 5.

---

## 3. Villages and landmarks

### Where things stand

Somebody has searched the map for good places: five for villages, where the ground is gentle and
above the sea, and three for towers. The numbers go above the class in `Props.h`:

```cpp
// Section 3: where the villages and the landmarks stand, metres from the origin, picked by hand from the
// heightmap. Each village is a clearing on a gentle slope; its houses face along `turn` (degrees), which runs
// along the slope, or across it.
struct Village
{
    glm::vec2 centre;
    uint32_t  houses;
    float     turn;
};
inline constexpr std::array<Village, 5> VILLAGES{ {
    { { 72.0f, -1128.0f }, 14, 23.0f },       // 1.1 km from the viewpoint, straight ahead, below the tower's hill
    { { 1384.0f, -1816.0f }, 12, 54.0f },     // 2.3 km, ahead and to the right
    { { -2040.0f, -2808.0f }, 10, 72.0f },    // 3.5 km, ahead and to the left, on a shelf 335 m up
    { { 2040.0f, 1000.0f }, 14, 49.0f },      // 2.3 km, behind and to the right, by the lighthouse
    { { -4392.0f, 520.0f }, 10, -6.0f },      // 4.4 km, to the left, in the mountains 600 m up
} };
struct Landmark
{
    const char* asset;
    glm::vec2   position;
    float       turn;   // degrees
};
inline constexpr std::array<Landmark, 3> LANDMARKS{ {
    { "Landmark_Lighthouse", { 2339.0f, 1041.0f }, 0.0f },   // on the shore nearest the viewpoint, 2.6 km
    { "Landmark_Tower", { 88.0f, -2600.0f }, 0.0f },         // on a hilltop straight ahead of the viewpoint
    { "Landmark_Keep", { -2328.0f, -1044.0f }, 30.0f },      // on the island's highest ground, 954 m
} };
```

### Throwing houses into a circle

The houses of a village shall lie about as if by chance, all within 75 m of its middle.

**Work it out:** you take a random angle, and a random distance between 0 and 75 m. How many
of 14 houses stand in the inner half, within 37.5 m? What part of the ground is that? And
what could you do about it?

<details>
<summary>Check your answer</summary>

Half of them, seven, stand on a quarter of the ground. For the same area there are three times as
many houses inside as outside, so the village is crowded in the middle.

A quarter of the houses should be within half the distance. The square root does that, because
√(1/4) is 1/2. With *u* from 0 to 1 the distance is 75 m · √*u*.

</details>

**Work it out:** not every spot will do. Which ones do you refuse, and how do you notice
them? You can ask the ground at each point for its height.

<details>
<summary>Check your answer</summary>

- A spot in the sea. The ground has to be 2 m high at least.
- One where another house stands already. The middles have to be 14 m apart at least.
- One that is too steep for the base of the house. You can take the height at both ends of the
  house and at both sides, and look at the differences. If they add up to more than 2 m, you go on
  to the next spot.

</details>

`Place` asks the ground now, so it gets two parameters, in `Props.h`:

```cpp
    // Once, after the terrain has loaded its heightmap.
    void Place(const Terrain& terrain, const TerrainSettings& terrainSettings);
```

and in `Setup`:

```cpp
    // Chapter 37 section 2: the props, placed once, now that the terrain has its heightmap.
    m_props.Place(m_terrain, m_terrainSettings);
```

The three houses in the air have done their work. This takes their place:

```cpp
void Props::Place(const Terrain& terrain, const TerrainSettings& terrainSettings)
{
    if (!Loaded() || !m_objects.empty())
    {
        return;   // nothing to place, or placed already
    }
    const uint32_t house = FindAsset("House");
    const uint32_t rock  = FindAsset("Rock");
    std::mt19937   random(37);   // the same villages every run
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);

    // Section 3: each village's houses, at random within 75 m of its centre, no two closer than 14 m. A spot
    // less than 2 m above the sea is passed over, and so is one where the ground's drop across the house's
    // 8 m and its drop along its 6 m add up to more than 2 m, the depth of its plinth. Some rocks round it.
    for (const Village& village : VILLAGES)
    {
        std::vector<glm::vec2> placed;
        for (uint32_t attempt = 0; attempt < 200 && placed.size() < village.houses; ++attempt)
        {
            // The square root spreads the spots evenly over the disc's area, not crowded at its centre.
            const float     angle = glm::two_pi<float>() * unit(random);
            const glm::vec2 xz    = village.centre + 75.0f * std::sqrt(unit(random)) * glm::vec2(std::cos(angle), std::sin(angle));
            const bool crowded = std::any_of(placed.begin(), placed.end(),
                                             [&](glm::vec2 other) { return glm::distance(xz, other) < 14.0f; });
            auto ground = [&](glm::vec2 offset) { return terrain.HeightAt(xz + offset, xz, terrainSettings); };
            const float drops = std::abs(ground({ 4.0f, 0.0f }) - ground({ -4.0f, 0.0f }))
                              + std::abs(ground({ 0.0f, 3.0f }) - ground({ 0.0f, -3.0f }));
            if (crowded || ground({ 0.0f, 0.0f }) < 2.0f || drops > 2.0f)
            {
                continue;
            }
            const float quarter = static_cast<float>(static_cast<int>(4.0f * unit(random)));   // 0 to 3 quarter turns
            const float turn    = glm::radians(village.turn + 90.0f * quarter + 16.0f * (unit(random) - 0.5f));
            AddObject(house, xz, turn, 1.0f);
            placed.push_back(xz);
        }
        for (uint32_t i = 0; i < 8; ++i)
        {
            const float     angle = glm::two_pi<float>() * unit(random);
            const glm::vec2 xz    = village.centre + (90.0f + 40.0f * unit(random)) * glm::vec2(std::cos(angle), std::sin(angle));
            AddObject(rock, xz, glm::two_pi<float>() * unit(random), 0.8f + 1.6f * unit(random));
        }
    }
}
```

The random numbers always begin at the same point (37). So the villages are the same at every start.
And because every spot can be refused, there is a limit to how often you try.

`Props.cpp` needs `<glm/gtc/constants.hpp>`, `<algorithm>`, `<cmath>` and `<random>`.

Everything still lies at the height 0, because that is where `AddObject` puts it. **Write the end of
`Place`:** a loop that puts each object on the ground under it. Then bring the world matrices up to
date. You know `HeightAt(xz, ringCenter, settings)` from the camera. Its second argument says where
the rings are centred, and for the camera that was the camera's own place.

<details>
<summary>One way to write it</summary>

```cpp
    // For now: every object on the ground under it.
    for (const Object& object : m_objects)
    {
        m_scene.EditLocal(object.node).translation.y = terrain.HeightAt(object.xz, object.xz, terrainSettings);
    }
    m_scene.UpdateWorldTransforms();
```

</details>

### Buttons that take you there

From 1,000 m above, a village is a handful of dots. Five buttons in the panel take you to
where there is something to see. These lines go below `GROUND_CLEARANCE` in
`HorizonDemo.cpp`:

```cpp
// Chapter 37 section 3: places to look at the props from: over a point, so many metres above the ground there,
// turned (yaw, degrees: positive turns left from -Z) and tipped (pitch, degrees: positive looks up).
struct View
{
    const char* label;
    glm::vec2   xz;
    float       height;
    float       yaw;
    float       pitch;
};
constexpr std::array<View, 5> VIEWS{ {
    { "Village", VILLAGES[0].centre + glm::vec2(110.0f, 110.0f), 20.0f, 45.0f, -4.0f },   // from its south-east
    { "Wood", { 808.0f, -112.0f }, 12.0f, 105.0f, -3.0f },                                // at its edge, looking in
    { "Tower", LANDMARKS[1].position + glm::vec2(0.0f, 800.0f), 60.0f, 0.0f, 15.0f },    // 800 m off, below it
    { "Far side", { 4651.0f, 1693.0f }, 30.0f, 69.0f, 5.0f },                             // the keep, 7.5 km off
    { "Edge", { 2028.0f, -311.0f }, 10.0f, -15.0f, -1.0f },                               // a wood 540-750 m ahead
} };
```

`HorizonDemo.h` gets two more functions:

```cpp
    void                 DrawPropControls();                                   // Chapter 37: sections 3, 5, 6, 7, 9
    void                 GoTo(glm::vec2 xz, float height, float yaw, float pitch);   // Chapter 37: section 3
```

**Write `GoTo`**, at the end of `HorizonDemo.cpp`. The camera goes over the point `xz`,
`height` metres above the ground there. `yaw` and `pitch` are in degrees, and
`scene::rotationFromYawPitch` wants radians. And if the point lies in the sea?

<details>
<summary><code>GoTo</code></summary>

```cpp
// Chapter 37 section 3: the camera over a point, `height` metres above the ground there, turned and tipped.
void HorizonDemo::GoTo(glm::vec2 xz, float height, float yaw, float pitch)
{
    const float ground = std::max(m_terrain.HeightAt(xz, xz, m_terrainSettings), 0.0f);
    m_cameraTransform.translation = { xz.x, ground + height, xz.y };
    m_cameraTransform.rotation    = scene::rotationFromYawPitch({ .yaw = glm::radians(yaw), .pitch = glm::radians(pitch) });
}
```

The bottom of the sea is below 0. There the camera stays above the water.

</details>

Below it comes the panel's group for the objects:

```cpp
// Chapter 37: the props' group, under the terrain's.
void HorizonDemo::DrawPropControls()
{
    ImGui::SeparatorText("Objects");

    // Section 3: places to look from.
    for (const View& view : VIEWS)
    {
        if (ImGui::Button(view.label)) { GoTo(view.xz, view.height, view.yaw, view.pitch); }
        ImGui::SameLine();
    }
    ImGui::NewLine();
}
```

`DrawPanel` calls it below `DrawTerrainControls`:

```cpp
        DrawPropControls();      // Chapter 37 section 3
```

### Checkpoint 5: a village

Build, and click **Village**. Fourteen houses with red roofs stand on a meadow, with rocks around
them. Fly through them, and look for a house on a slope: on its lower side you see more of the grey
base, and no gap.

(Nothing stands where the other four buttons take you. That is what comes next.)

### Landmarks

The three towers have fixed places, and ten rocks lie around the keep. This goes into `Place`, above
the loop at its end:

```cpp
    // Section 3: the landmarks, and rocks round the keep on its summit.
    for (const Landmark& landmark : LANDMARKS)
    {
        AddObject(FindAsset(landmark.asset), landmark.position, glm::radians(landmark.turn), 1.0f);
    }
    for (uint32_t i = 0; i < 10; ++i)
    {
        const float     angle = glm::two_pi<float>() * unit(random);
        const glm::vec2 xz    = LANDMARKS[2].position + (16.0f + 25.0f * unit(random)) * glm::vec2(std::cos(angle), std::sin(angle));
        AddObject(rock, xz, glm::two_pi<float>() * unit(random), 1.0f + 2.0f * unit(random));
    }
```

### Checkpoint 6: what is wrong with the towers?

Build, and leave the **Preset** at **Full**. Click **Tower**. The watchtower is on a hill
800 m away, higher than you. Look at its foot.

Then go **Back to the viewpoint**. In the middle of the picture you find the same tower, 2.6
km away: a light stroke, 15 pixels high in a window of 720 lines. Where is its foot now? Fly
to it. Hold W, with Shift at first. **What happens as you come closer? And which of the two
moves, the tower or the hill?**

<details>
<summary>What you see</summary>

From 800 m away there is a gap of 17 m between the tower and its hill, and you see the sky
through it.

From where you start the gap is 120 m, twice the height of the tower. (There you look down
on it. So what you see through the gap is the land behind it.) The keep on the highest
summit hangs even higher.

As you come closer the gap closes, and from 250 m away the tower stands. But the tower has
not moved. Nothing in your program moves it. The hill has grown until it touched the foot of
the tower.

</details>

---

## 4. The ground, as it is drawn

### Two heights

**Work it out**, with the preset **Full**. It has 128 cells in a row, and the height map has a texel
every 8 m. The tower is 2,600 m away.

1. How wide are the cells there at most? (Chapter 36, section 3: the distance, divided by 31.)
2. Which level of the height map do the rings read there? (Chapter 36, section 9: the one whose
   texels are two cells wide.)
3. A texel of level 4 is the mean of how many texels of level 0? What does that do to the top of a
   hill?

<details>
<summary>Check your answers</summary>

1. 2,600 / 31 is 84 m. (The ring that lies there has cells of 64 m. The rule takes the
   widest that there can be, so that two rings agree where they meet.)
2. Two cells are 168 m. The texels of level 4 are 8 · 2⁴ = 128 m wide, and those of level 5
   are 256 m. So it is a mixture of the two: log₂(168 / 8) = 4.4.
3. Of 16 · 16 = 256. The top comes into one mean with the slopes around it, and all of them are
   lower. This hill is 516 m high, and from here it is drawn 386 m high.

</details>

So the tower has the right height, and the hill has the wrong one. You cannot do anything
about the hill. If the rings read a finer level so far away, it would twitch (Chapter 36,
section 9). So the tower has to stand on the ground that is *drawn*.

**Predict:** you work out this other height once, in `Place`, for the point where you start. Is that
enough?

<details>
<summary>Check your answer</summary>

No. How the hill is drawn depends on where you are. When you fly there it grows to 516 m, and the
tower would be buried in it. So everything has to be put on the ground again in every frame.

</details>

> **Jump:** until now the CPU had to know the ground only under the camera, and there the rings read
> level 0. From here on it has to know the *drawn* ground everywhere you can see. That takes two
> things: all levels, not only the first one, and the choice between them.

### The levels on the CPU

`m_heights` is level 0. The graphics card has made all the others from it: each texel is the mean of
the four above it. The CPU needs the same ones. In `Terrain.h`, below `m_heights`:

```cpp
    std::vector<std::vector<uint16_t>> m_mips;       // Chapter 37 section 4: mip levels 1 and down, as the blits make them
```

`Shutdown` gives them back, below `m_heights`:

```cpp
    std::vector<std::vector<uint16_t>>{}.swap(m_mips);
```

In `LoadHeightmap` they are made as soon as the file is read, below `Log::info` and above
the `return`:

```cpp
        // Chapter 37 section 4: the mip levels below, as UploadHeightmap's blits make them on the GPU: each
        // texel the average of the 2 x 2 above it, rounded to 16 bits again. HeightAt reads the ones the rings
        // read.
        m_mips.clear();
        uint32_t above = m_heightmapSize;   // the side of the level above
        while (above > 1)
        {
            const std::vector<uint16_t>& source = m_mips.empty() ? m_heights : m_mips.back();
            const uint32_t               side   = above / 2;
            std::vector<uint16_t>        level(static_cast<size_t>(side) * side);
            // Your loop goes here.
            m_mips.push_back(std::move(level));
            above = side;
        }
```

**Write that loop:** it fills the `side` × `side` texels of `level` from `source`, whose
side is `above`. The graphics card stores whole numbers from 0 to 65,535, and rounds to the
nearest one. Your division has to do the same. If the four texels are 10, 11, 11 and 11,
what does `/ 4` give you, and what should come out?

<details>
<summary>The loop</summary>

```cpp
            for (uint32_t z = 0; z < side; ++z)
            {
                for (uint32_t x = 0; x < side; ++x)
                {
                    const size_t   corner = static_cast<size_t>(2 * z) * above + 2 * x;   // the 2 x 2's top left
                    const uint32_t sum    = source[corner] + source[corner + 1] + source[corner + above]
                                          + source[corner + above + 1];
                    level[static_cast<size_t>(z) * side + x] = static_cast<uint16_t>((sum + 2) / 4);
                }
            }
```

43 / 4 is 10 in whole numbers. But the mean is 10.75, and the nearest whole number is 11.
With 2 more it comes out right: 45 / 4 is 11.

</details>

**Work it out:** level 0 takes 32 MB of memory. How much do all the other levels take together?

<details>
<summary>Check your answer</summary>

Level 1 takes a quarter of it, level 2 a quarter of that, and so on. Together that is a
third: 11 MB.

</details>

`MapHeight` reads level 0. Now it is told which level to read. In `Terrain.h`:

```cpp
    float                MapHeight(glm::vec2 xz, uint32_t level) const;          // section 9; Chapter 37 section 4: the mip level
```

In `Terrain.cpp` three things change in it. Its first lines, with the comment:

```cpp
// Chapter 36 section 9: the shader's mapHeight at mip level 0, the level under the camera: a bilinear sample
// of the same 16-bit values, with the texel centres where the GPU puts them, half a texel in from each edge.
// Chapter 37 section 4: at any whole mip level, from the CPU's copy of it.
float Terrain::MapHeight(glm::vec2 xz, uint32_t level) const
{
    const std::vector<uint16_t>& heights = level == 0 ? m_heights : m_mips[level - 1];
    const uint32_t               size    = std::max(m_heightmapSize >> level, 1u);
```

the lines with `last` and `texel`:

```cpp
    const int       last  = static_cast<int>(size) - 1;
    const glm::vec2 texel = ((xz + MAP_ORIGIN) / MAP_SIZE + 0.5f) * static_cast<float>(size) - 0.5f;
```

and the line in the lambda that reads a texel:

```cpp
        return static_cast<float>(heights[static_cast<size_t>(z) * size + static_cast<size_t>(x)]) / 65535.0f;
```

<a id="ch37-ground-as-drawn"></a>

### Attempt CH37-ground-as-drawn: the height that the rings draw

Write `Terrain::HeightAt` once more, so that it gives the height at `xz` as the rings draw
it when they are centred at `ringCenter`. Its head stays the same, and so do the noise and
the case without a height map. What you have:

- `cellSizeAt` says how wide a cell is there. The old `HeightAt` calls it already.
- `MapHeight(xz, level)` reads one whole level.
- `m_mips.size()` is also the number of the last level, because `m_mips` begins with level 1.

The right level is hardly ever a whole number. The sampler of the graphics card reads the two whole
levels around it, and blends them (Chapter 15, section 5). You have to do that, too.

`Terrain.cpp` needs `<cmath>`.

**Acceptance:** Checkpoint 7.

**Transfer:** What does your new `HeightAt` give right under the camera? And what gets
better for the camera when the rings are frozen and you fly away from them?

<details>
<summary>Hint 1: the steps</summary>

They are those of `mapHeight` in `TerrainHeight.glsl`: the width of the cell, from that the
level, and then the height. Only the last step is new, because the CPU has no sampler.

</details>

<details>
<summary>Hint 2: the level</summary>

It is log₂ of 2 · cell / texel, and never less than 0. A texel is
`MAP_SIZE / m_heightmapSize` metres wide.

</details>

<details>
<summary>Hint 3: the blend</summary>

For 4.39 you take level 4 and level 5. The part of level 5 is 0.39. Neither of the two may
be greater than the last level.

</details>

<details>
<summary>Worked solution: <code>HeightAt</code></summary>

```cpp
// Chapter 36 section 6: terrainHeight on the CPU, for rings centred on ringCenter: the octaves fade by the
// same cell as in the shader. Its section 9 adds the heightmap. Chapter 37 section 4: from the mip level the
// shader's mapHeight reads there, blended between the two whole levels around it as the sampler blends them,
// so this is the ground as it is drawn at any distance, not only under the camera.
float Terrain::HeightAt(glm::vec2 xz, glm::vec2 ringCenter, const TerrainSettings& settings) const
{
    const TerrainPreset& preset = TERRAIN_PRESETS[settings.preset];
    const float          cell   = cellSizeAt(xz, ringCenter, preset.finestCell, static_cast<float>(preset.cells));
    if (!m_hasHeightmap)
    {
        return noiseOctaves(xz, cell, 8192.0f, 13);
    }
    const float    texel = MAP_SIZE / static_cast<float>(m_heightmapSize);
    const float    level = std::log2(std::max(2.0f * cell / texel, 1.0f));
    const uint32_t last  = static_cast<uint32_t>(m_mips.size());
    const uint32_t below = std::min(static_cast<uint32_t>(level), last);
    const uint32_t upper = std::min(below + 1, last);
    const float    map   = glm::mix(MapHeight(xz, below), MapHeight(xz, upper), std::min(level - static_cast<float>(below), 1.0f));
    return map + noiseOctaves(xz, cell, 8.0f, 3);
}
```

**The transfer.** Under the camera the cells are 0.5 m wide. Two of them are less than a
texel, so it is level 0, and nothing has changed. But far away from frozen rings the old
function still gave you level 0, while the rings draw a coarser one. The camera could stop
above a hill that nobody saw, or sink into ground that is drawn higher. Now it stops above
the ground that you see.

</details>

### Standing on it

**Write `Update`**, below `Place`. In every frame it puts each object on the ground as it is
drawn now. It does nothing if there are no props. In `Props.h`:

```cpp
    // Every frame, before CollectDraws. Section 4: every object stands on the ground as the rings draw it now.
    void Update(const Terrain& terrain, const TerrainSettings& terrainSettings, glm::vec2 ringCenter);
```

<details>
<summary><code>Update</code></summary>

```cpp
void Props::Update(const Terrain& terrain, const TerrainSettings& terrainSettings, glm::vec2 ringCenter)
{
    if (!Loaded())
    {
        return;
    }

    for (Object& object : m_objects)
    {
        // Section 4: on the ground as the rings draw it now, from where they are centred.
        const glm::vec3 base(object.xz.x, terrain.HeightAt(object.xz, ringCenter, terrainSettings), object.xz.y);
        m_scene.EditLocal(object.node).translation.y = base.y;
    }
    m_scene.UpdateWorldTransforms();
}
```

</details>

Then take the loop at the end of `Place` out again, with its comment and the line below it. In
`Record` the call goes above `CollectDraws`, in place of the comment there:

```cpp
    // Chapter 37: the props stand on the ground as it is drawn now (section 4); then what the camera sees (section 2).
    m_props.Update(m_terrain, m_terrainSettings, m_ringCenter);
```

<a id="objects-ground-checkpoint"></a>

### Checkpoint 7: they stand

Build. From where you start, the tower stands on its hill. Turn left by 66° (a drag of 385
pixels with the right mouse button), and the keep stands on its summit. Go back, and fly to
the tower with Shift and W: the hill grows, and the tower rides up with it, by 130 m.

Now go **Back to the viewpoint**, tick **Freeze rings**, and click **Tower**. **Predict**
what the hill looks like, and where the tower stands.

<details>
<summary>What you see</summary>

The hill is low and round, as from 2.6 km away, because that is where the middle of the rings still
is. The tower stands on this hill. It has to stand on what is drawn, and not on what is right.

</details>

If a tower still floats, look at the second argument of `HeightAt` in `Update`. It has to be
the middle of the rings, and not the object's own place.

<details>
<summary>How exact is it?</summary>

`HeightAt` works out the height of one point. What you see is a triangle whose corners are a
cell apart. For the houses the difference is 13 cm on the average, seen from where you
start, and never more than 60 cm. On a sharp summit it is more: the keep stands 5 m above
the triangle that is drawn there. Its base goes 12 m down and covers that. (If you fly up to
the keep, three of its corners hang over the edge of a cliff. That is the place, and not
your program.)

</details>

### One odd frame

Switch **Freeze rings** off again. Click **Edge**, and then **Tower**. After the click you may see
one odd frame, in which the hill is low and round once more.

**Work it out:** read `Update` in `HorizonDemo.cpp` from top to bottom, for the frame in which you
click. When does the camera move, and what has been worked out before that? Which line do you
have to move, and where to?

<details>
<summary>Check your answer</summary>

`Update` puts the rings around you, and then it calls `DrawPanel`. A button in the panel moves
you, and until the next frame the rings are where you were. The panel is input, as the keys are.
So it comes first, as in the USD viewer (Chapter 14, section 10). Take `DrawPanel();` out, and
put it at the top of `Update`:

```cpp
    // Chapter 37 section 4: the panel comes first. A button in it may move the camera, and everything below
    // must see the new place.
    DrawPanel();
```

(Did you put `DrawPanel();` just above the rings instead, or the rings below it? Both give the
same order. It is right for the buttons, but not for **Freeze rings**. Far from the middle of
frozen rings, `KeepCameraInBounds` keeps you above the coarse ground. When you let the rings go,
that has happened already, and for one frame you may be below the fine ground.)

</details>

Build, and click them once more.

---

Next in this chapter: [Parts 2 and 3 — Levels of detail, and trees](ObjectsLevelsAndTrees.md).
