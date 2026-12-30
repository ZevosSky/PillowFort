# 12 — The Scene Graph

**Chapter 12's pages:** **1. Sections 1 to 10 — The tree, and what is drawn of it** ·
[2. Sections 11 to 13 — Picking in the picture](SceneGraphPicking.md).

**Goal:** a small solar system: a sun, a planet round it, a moon round the planet, and a
camera that rides along. It is held in a tree of nodes that you edit live, seen through
any of its cameras, and drawn without what the camera cannot see. On page 2 you pick a
node by clicking on it.

### Checkpoint route

On this page you run the program at ten checkpoints. Two of them, 1 and 3, print
numbers. The second is the first picture, and the demo grows from there.

| Checkpoint | What you write | What you run |
| --- | --- | --- |
| 1, in section 4 | Nodes, and where each one is in the world | Numbers: a planet and its moon, before and after a quarter turn |
| 2, end of section 4 | Meshes on nodes, and a demo that draws them | Sun, planet and moon, turning |
| 3, in section 5 | A transform read out of a matrix | Numbers: six matrices, taken apart |
| 4, end of section 5 | A camera on a node | The view from the planet |
| 5, end of section 6 | The walk that makes the list of draws | One click hides the planet and its moon |
| 6, end of section 7 | A new parent for a node | The moon leaves the planet |
| [7, end of section 8](#scene-graph-checkpoint) | The rest of the scene | Everything, with a ring of boxes |
| 8, in section 9 | The hierarchy panel | The tree, rearranged by dragging |
| 9, end of section 9 | The inspector, and mirrored nodes | Every node, edited live |
| 10, end of section 10 | Boxes, planes and a test | Draws that nobody would see, left out |

**ROADMAP:** step 13.

**Module:** `Scene` (`Source/PillowFort/Scene/`, `pf::scene`) gets the scene graph:
`Scene` and `Node`, bounding boxes and frusta (`Bounds`), and a panel to edit it
(`ScenePanels`). `SceneRenderer` still draws whatever list of `DrawItem`s it is given;
only its choice of the front face changes, in section 9. The demo is
`Source/PillowFort/Demos/SceneGraph/` (`pf::demos::scene_graph`).

**Prerequisites:** Chapter 11, built and running, with its `SceneRenderer`, its `DrawItem`
and its Meshes demo, which this chapter's demo starts from. It also uses, from earlier:

- Chapter 9, sections [2](09-Demo-Harness.md#2-the-demo-interface) and
  [9](09-Demo-Harness.md#9-what-runs-when): what lives from `Setup` to `Teardown`, what
  survives it, and what runs when in a frame; and section
  [6](09-Demo-Harness.md#6-the-triangle-becomes-a-demo): `uiPixels`, `clampUiPosition` and
  the guarded slider.
- Chapter 10: a matrix's columns are where the axes land (section 1); the projection read by
  rows, and GLM's `[column][row]` (section 2); `Transform`, and why a quaternion (section
  3); `viewMatrix` (section 4); controllers hold input, never the pose (section 6); the
  cross product (section 8's box); `CameraControls` and `Retarget` (section 12).
- Chapter 11: which side is the front (section 7), the normal matrix (section 13), and the
  dot product as `cos θ` (section 14).

Checkpoints 1, 2, 8 and 10 add files, so rerun `GenerateProjects.bat` before you build
there.

Chapter 11's demo built its list of draws by hand: five objects, five transforms, every
frame. That stops working the moment one object should move *with* another, and it cannot
hold a scene that comes from a file (Chapter 14). A scene graph is the structure that both
need.

---

## 1. What a scene graph is for

A scene graph is a tree of **nodes**. Each node has a transform *relative to its parent*,
and something may hang on it: a mesh, a camera, later a light. This is the tree you build
first:

```text
Root
└── Sun                  2.5 m up
    └── PlanetOrbit      at the sun's centre; it turns
        └── Planet       5 m along X
            └── MoonOrbit    at the planet's centre; it turns
                └── Moon     1.4 m along X
```

A node's place in the world is every transform from the root down to it, multiplied.
**Work it out**, on paper:

1. Where are the planet and the moon as long as neither orbit has turned?
2. The planet's orbit makes a quarter turn about +Y, which sends +X to −Z. How many
   transforms did that change? Where are the planet and the moon now?
3. Why is the orbit a node of its own? What would happen if you turned the planet's node
   instead?

<details>
<summary>Check your answers</summary>

1. The planet is at (5, 2.5, 0) and the moon at (6.4, 2.5, 0).
2. One: the orbit's. The planet is at (0, 2.5, −5) and the moon at (0, 2.5, −6.4). Nobody
   touched either of them, but everything below the orbit goes with it.
3. A node turns about its own origin. The planet's node would spin the planet on the
   spot, and carry the moon round with it. An empty node at the sun's centre has the
   right origin. You could turn the sun itself, but then the sun spins too, and a second
   planet could not have a year of its own.

</details>

That is the whole point of the tree: a motion is described once, in the place where it
happens, and everything attached follows.

Four rules shape this engine's scene graph. The tutorial's
[index](../VulkanTutorial.md#cameras-geometry-and-scenes-across-the-tutorial) states them,
and this chapter makes each one into code. How nodes name each other is section 2's
question. World transforms are computed **from the top down, once per frame**,
and only where something changed (section 4). The active camera **is a node** (section 5).
And **the renderer never walks the tree**: it gets a flat list (section 6).

---

## 2. How nodes name each other

A node must know its parent and its children. All nodes of a scene live in one
`std::vector<Node>`. **Work it out:** would you store a parent as a `Node*` or as the number
of the element? Think of what a vector does when it grows. And what does your choice make
harder?

<details>
<summary>Check your answer</summary>

**The number.** A vector moves its elements when it grows, and every `Node*` into it is
left pointing at freed memory. With few nodes that happens at nearly every `AddNode`,
and every scene starts with few. So every scene soon has such pointers. Whether you
notice at once or much later is chance. An index survives the move. It also survives
copying the whole scene, it is half as big, and it can be handed to ImGui as an ID, as
long as no place is used again (Chapter 63, section 4).

**What gets harder is deleting.** An index is a stable name only as long as nothing
shifts. Erase node 5, and every node after it moves down one, while every stored index
above 5 (in parents, in lists of children, in a panel's selection) silently means the
wrong node. The ways out are a list of free places or rewriting every stored index. Until
[Chapter 63](63-Things-That-End.md) you need neither, so **`Scene` has no delete** for now. To make something go
away you hide it (section 6), and a demo that opens another file builds a new `Scene`.

</details>

**This is the top of `Source/PillowFort/Scene/Scene.h`:**

```cpp
// Source/PillowFort/Scene/Scene.h
#pragma once

#include "PillowFort/Scene/Transform.h"

#include <glm/glm.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace pf::scene {

// Nodes and components are referred to by index into the Scene's arrays.
using NodeIndex = uint32_t;
inline constexpr NodeIndex INVALID_NODE = UINT32_MAX;
inline constexpr NodeIndex ROOT_NODE    = 0;            // every scene has it; it has no parent

struct Node
{
    std::string            name;
    NodeIndex              parent = INVALID_NODE;   // INVALID_NODE only for the root
    std::vector<NodeIndex> children;
    Transform              local;                   // relative to the parent
    glm::mat4              world{ 1.0f };           // local -> world; valid after UpdateWorldTransforms
    bool                   localChanged = true;     // world is stale for this node and everything below
};
```

`world` is the product of section 1, kept so that nobody has to multiply it again.
`localChanged` says that it is out of date. Such a mark is called a **dirty flag**.
Later sections add three fields: the mesh and the camera that hang on the node, and
whether it is shown.

---

## 3. The class map

`Scene` owns the nodes, and everything that changes them goes through it. It learns a
little in each section:

| Section | What `Scene` learns |
| --- | --- |
| this one, and 4 | To add, read and edit nodes, and to work out where each one is |
| 4 | Meshes and materials |
| 5 | Cameras, and a node's pose in the world, read and set |
| 6 | To turn itself into a list of draws |
| 7 | To give a node a new parent |
| 10 | To leave out what the camera cannot see |
| 12 and 13, on page 2 | To say what a line meets first, and how far a node's things reach |

**Set up the class: `Scene`.** Its public half, for now, completes the header:

```cpp
class Scene
{
public:
    Scene();   // the root node

    // Building. Each returns the new thing's index.
    NodeIndex AddNode(std::string name, NodeIndex parent = ROOT_NODE, const Transform& local = {});

    // Nodes.
    std::size_t NodeCount() const { return m_nodes.size(); }
    const Node& GetNode(NodeIndex node) const;
    Transform&  EditLocal(NodeIndex node);

    // Once per frame.
    void          UpdateWorldTransforms();

private:
    // Yours to find.
};

} // namespace pf::scene
```

**Write the rest**, in `Scene.h` and `Scene.cpp`: what a `Scene` has to keep, the
constructor, `AddNode`, `GetNode` and `EditLocal`. The update waits for the next
section. An index that names no node is a programmer's mistake, so assert (Chapter 11,
section 6). While you write, answer two questions:

1. `GetNode` hands out a `const Node&`, and the way to change a transform is `EditLocal`.
   Why not a plain `Node&` for both?
2. `AddNode` appends the node, and also puts its index into the parent's list of children.
   Someone starts the function with `Node& parentNode = m_nodes[parent];` and uses it at the
   end. What goes wrong, and when?

<details>
<summary>One way to write it</summary>

```cpp
// Scene.h, in place of "Yours to find."
    std::vector<Node> m_nodes;
```

`Scene.cpp` includes its header, `<cassert>` and `<utility>`:

```cpp
Scene::Scene()
{
    m_nodes.push_back(Node{ .name = "Root" });                       // ROOT_NODE
}
```

```cpp
NodeIndex Scene::AddNode(std::string name, NodeIndex parent, const Transform& local)
{
    assert(parent < m_nodes.size() && "AddNode: no such parent");

    const NodeIndex index = static_cast<NodeIndex>(m_nodes.size());
    m_nodes.push_back(Node{ .name = std::move(name), .parent = parent, .local = local });
    m_nodes[parent].children.push_back(index);   // after the push_back: it may have moved m_nodes
    return index;
}
```

```cpp
const Node& Scene::GetNode(NodeIndex node) const
{
    assert(node < m_nodes.size());
    return m_nodes[node];
}

Transform& Scene::EditLocal(NodeIndex node)
{
    assert(node < m_nodes.size());
    m_nodes[node].localChanged = true;   // the caller is about to change it
    return m_nodes[node].local;
}
```

1. Because a change has a rule to keep: whoever edits a transform must mark the node, or
   its world matrix stays the old one. Later functions have rules, too. With a public
   `Node&` any caller could break them by accident. Use `EditLocal`'s reference at once and
   do not keep it: the update clears the mark, so a later write through it goes unseen.
2. The `push_back` moves all the nodes whenever the vector is full, and it is full at
   the very first `AddNode`. Then `parentNode` points into freed memory. So
   `m_nodes[parent]` is looked up *after* it. That is section 2's argument in its
   smallest form.

There is exactly one root, at index 0, and only it has no parent. Making it touches no
GPU and cannot fail, so a constructor may do it.

</details>

---

## 4. World transforms, top-down

A node's world matrix is its parent's world matrix times its own local one:
`world = parent.world * local.Matrix()`. So a parent has to be finished before its children,
and a change near the top makes everything below it out of date.

<a id="ch12-world"></a>

### Attempt CH12-world: every node where its parents put it

Write `UpdateWorldTransforms`. The program calls it once per frame, after everything that
moves nodes has moved them.

- Afterwards every node's `world` is right.
- It computes a matrix only if it is out of date. That is so when the node's own transform
  has changed, or that of any node above it.
- Nothing else in the class writes `world`.

**Acceptance:** Checkpoint 1.

**Transfer:** `AddNode` always puts a parent before its children in the vector. So a plain
loop from the first node to the last would get every matrix right, without any recursion.
Something in this chapter will break that loop. What?

<details>
<summary>Hint 1: from the root down</summary>

A function that finishes one node, and then calls itself for each of the node's children,
visits every parent before its children by itself.

</details>

<details>
<summary>Hint 2: what a child has to be told</summary>

Two things: its parent's world matrix, and whether that matrix has just changed.

</details>

<details>
<summary>Hint 3: the private helper</summary>

`void UpdateSubtree(NodeIndex node, const glm::mat4& parentWorld, bool parentChanged);`. The
public function calls it for the root, with an identity matrix and `false`.

</details>

<details>
<summary>Worked solution: <code>UpdateWorldTransforms</code></summary>

```cpp
void Scene::UpdateWorldTransforms()
{
    UpdateSubtree(ROOT_NODE, glm::mat4(1.0f), false);
}
```

```cpp
void Scene::UpdateSubtree(NodeIndex index, const glm::mat4& parentWorld, bool parentChanged)
{
    Node& node = m_nodes[index];

    // A world matrix is stale if this node's local transform changed, or any
    // ancestor's did - parentChanged carries the second down the tree.
    const bool changed = node.localChanged || parentChanged;
    if (changed)
    {
        node.world        = parentWorld * node.local.Matrix();
        node.localChanged = false;
    }

    // Parents before children: a child's world needs its parent's, this frame's.
    for (const NodeIndex child : node.children)
    {
        UpdateSubtree(child, node.world, changed);
    }
}
```

A frame in which only the moon's orbit turns computes two matrices, the orbit's and the
moon's. In most scenes most things stand still, so most of the work is gone. The function
still *visits* every node, which is cheap. To skip whole subtrees, each node would need a
second flag, "something below me changed".

For the transfer: section 7, which gives a node another parent. Put node 3 under node 20,
and it comes before its parent.

</details>

**Everything else only leaves marks.** A controller, an animation and a panel write
local transforms, and none of them touches `world`. So the cost depends on what changed,
not on how often. The price: until the update has run, `world` is **last frame's**.

### Checkpoint 1: where the moon is

Before there is a picture, let the program check your paper. Write a function in
`Main.cpp` that builds section 1's tree and logs where the planet and the moon are: at
the start, after a second update without any edit, and after the quarter turn. For this
one run, let the update also log the name of every node whose matrix it computes. How
many names do you expect each time?

<details>
<summary>One way to write it</summary>

```cpp
// Main.cpp, file scope, for this one run: where are the planet and the moon, before and after a quarter turn?
static void checkTree()
{
    scene::Scene scene;
    const scene::NodeIndex sun       = scene.AddNode("Sun", scene::ROOT_NODE, { .translation = { 0.0f, 2.5f, 0.0f } });
    const scene::NodeIndex orbit     = scene.AddNode("PlanetOrbit", sun);
    const scene::NodeIndex planet    = scene.AddNode("Planet", orbit, { .translation = { 5.0f, 0.0f, 0.0f } });
    const scene::NodeIndex moonOrbit = scene.AddNode("MoonOrbit", planet);
    const scene::NodeIndex moon      = scene.AddNode("Moon", moonOrbit, { .translation = { 1.4f, 0.0f, 0.0f } });

    const auto where = [&](const char* when) {
        const glm::vec3 p(scene.GetNode(planet).world[3]);   // column 3: where the origin lands
        const glm::vec3 m(scene.GetNode(moon).world[3]);
        Log::info(std::format("{}: planet ({:.1f}, {:.1f}, {:.1f}), moon ({:.1f}, {:.1f}, {:.1f})",
                              when, p.x, p.y, p.z, m.x, m.y, m.z).c_str());
    };
    scene.UpdateWorldTransforms();
    where("start");
    scene.UpdateWorldTransforms();
    where("nothing edited");
    scene.EditLocal(orbit).rotation = glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    scene.UpdateWorldTransforms();
    where("a quarter turn");
}
```

`Main.cpp` includes `PillowFort/Scene/Scene.h` and `<glm/gtc/quaternion.hpp>`, and calls
`checkTree()` at the top of `main`. In `UpdateSubtree`, inside the `if`, for this run:
`Log::info(node.name.c_str());`, with `PillowFort/ErrorReporting/Log.h`.

</details>

Regenerate, build, and run. Compare the positions with section 1. After it the program goes
on as before; close its window.

<details>
<summary>Check your counts</summary>

Six names the first time, one for every node: a new node is marked from the start. None the
second time. Four after the quarter turn: the orbit, the planet, the moon's orbit and the
moon. The root and the sun are above the change.

</details>

Then swap the two factors in the update, `local * parent.world`, and run again. Now the
quarter turn does not move the planet at all. Why not?

<details>
<summary>Check your answer</summary>

The factor on the right acts first. A point of the planet now goes through its parents
first, the turn included, and only then is it moved by 5 m, along the *world's* X. No
orbit has turned that direction.

</details>

Put them back, and take the check and the extra log line out.

### Meshes on nodes

Now the picture. A mesh hangs on a node as one more index, and `Scene` keeps the meshes and
the materials themselves. In `Scene.h`, after `ROOT_NODE`, in `Node`, and after `Node`:

```cpp
inline constexpr uint32_t  NO_COMPONENT = UINT32_MAX;
```

```cpp
    uint32_t               mesh   = NO_COMPONENT;   // index into the scene's meshes
```

```cpp
// A mesh as the scene keeps it.
struct Mesh
{
    std::string name;
    MeshData    data;     // kept: every later Setup uploads it again
};
```

The class gets these, and the header the includes of `Material.h` and `MeshData.h`:

```cpp
    // Building, after AddNode:
    uint32_t  AddMesh(std::string name, MeshData data);
    uint32_t  AddMaterial(const Material& material);

    // Nodes, after EditLocal:
    void        SetMesh(NodeIndex node, uint32_t mesh);

    // Components.
    std::size_t     MeshCount() const     { return m_meshes.size(); }
    std::size_t     MaterialCount() const { return m_materials.size(); }
    const Mesh&     GetMesh(uint32_t mesh) const;
    Material&       GetMaterial(uint32_t material);
    const Material& GetMaterial(uint32_t material) const;
```

**Write them.** They are a line or two each. The number of a mesh or a material is data:
a submesh carries one, and from Chapter 14 on they come out of a file. So the getters
use the vector's `at`, which throws on a bad index even in Release. And the constructor
makes one thing more: the default material, named "Default", at the index 0 that Chapter
11 reserved for it.

<details>
<summary>One way to write them</summary>

In the private half, `std::vector<Mesh> m_meshes;` and
`std::vector<Material> m_materials;`. In the constructor:

```cpp
    m_materials.push_back(Material{ .name = "Default" });            // DEFAULT_MATERIAL
```

```cpp
uint32_t Scene::AddMesh(std::string name, MeshData data)
{
    m_meshes.push_back(Mesh{ .name = std::move(name), .data = std::move(data) });
    return static_cast<uint32_t>(m_meshes.size() - 1);
}

uint32_t Scene::AddMaterial(const Material& material)
{
    m_materials.push_back(material);
    return static_cast<uint32_t>(m_materials.size() - 1);
}

void Scene::SetMesh(NodeIndex node, uint32_t mesh)
{
    assert(node < m_nodes.size() && (mesh == NO_COMPONENT || mesh < m_meshes.size()));
    m_nodes[node].mesh = mesh;
}

const Mesh&     Scene::GetMesh(uint32_t mesh) const              { return m_meshes.at(mesh); }
Material&       Scene::GetMaterial(uint32_t material)            { return m_materials.at(material); }
const Material& Scene::GetMaterial(uint32_t material) const      { return m_materials.at(material); }
```

`AddMesh` takes the data by value and moves it in: whoever has just generated or imported a
mesh has no further use for it.

</details>

<a id="ch12-solar-system"></a>

### Attempt CH12-solar-system: the tree on the screen

Start the demo as a copy of the Meshes demo: `Demos/SceneGraph`, with a class
`SceneGraphDemo` in `pf::demos::scene_graph` that is called "Scene graph", registered after
the meshes in `Main.cpp`. Take out the mesh and material indices, the shading, the flip, the
spin, the sun's controls and `BuildDraws`. The camera and its controls stay for now.

- The constructor calls `BuildScene`, which fills a `scene::Scene` member with section 1's
  tree and a ground. All colors are linear:

  | Node | Parent | Moved by | Mesh | Color |
  | --- | --- | --- | --- | --- |
  | Ground | Root | | `makePlane(40, 40)` | 0.35, 0.35, 0.35 |
  | Sun | Root | (0, 2.5, 0) | `makeUvSphere(1.5, 48, 24)` | 0.95, 0.55, 0.08 |
  | PlanetOrbit | Sun | | | |
  | Planet | PlanetOrbit | (5, 0, 0) | `makeUvSphere(0.6, 32, 16)` | 0.10, 0.30, 0.85 |
  | MoonOrbit | Planet | | | |
  | Moon | MoonOrbit | (1.4, 0, 0) | `makeUvSphere(0.25, 24, 12)` | 0.55, 0.55, 0.55 |

- Every generator makes a mesh with material 0. Where does a mesh say which material it
  uses? (Chapter 11, section 3.) Give each mesh its own.
- `Setup` uploads the scene's meshes and materials. A `DrawItem`'s numbers have to mean the
  same to the scene and to the renderer. Which order of uploading makes sure of that?
- `Update` turns the two orbits about +Y, the planet's by 0.35 and the moon's by 1.6 radians
  per second, while a checkbox, Animate, is ticked. Then it updates the world matrices, and
  then it fills `m_draws` with one item for every node that has a mesh.
- The panel shows two counts, "Nodes" and "Prepared draws", the length of that list.
- `Record` uses a fixed sun: the direction to it is `normalize(0.4, 1, 0.3)`, its color
  (0.90, 0.85, 0.80), and the ambient light (0.08, 0.09, 0.12).
- The orbit controller starts 22 m from (0, 1.5, 0), at yaw 25° and pitch −25°.

**Acceptance:** Checkpoint 2.

**Transfer:** The sun's size is in its mesh. You could have made a sphere of radius 1 and
scaled the Sun node by 1.5. The sun would look the same. What would not?

<details>
<summary>Hint 1: the material of a mesh</summary>

A mesh's submesh has a `materialIndex`. A small helper that takes a `MeshData`, sets it in
every submesh and returns the mesh saves repeating that four times.

</details>

<details>
<summary>Hint 2: the same numbers on both sides</summary>

Both sides count from 0, in the order in which things are added. So upload the scene's mesh
0 first, then 1, and so on, and the materials the same way, the default one included.

</details>

<details>
<summary>Hint 3: the list</summary>

Go through the nodes from 0 to `NodeCount()`. A node whose `mesh` is `NO_COMPONENT` is
skipped. The item takes the node's `world`, its `mesh`, submesh 0, and that submesh's
material.

</details>

<details>
<summary>Worked solution: the first Scene graph demo</summary>

```cpp
// Source/PillowFort/Demos/SceneGraph/SceneGraphDemo.h
#pragma once

#include "PillowFort/Demos/Demo.h"
#include "PillowFort/Scene/Camera.h"
#include "PillowFort/Scene/CameraControls.h"
#include "PillowFort/Scene/DrawItem.h"
#include "PillowFort/Scene/Scene.h"
#include "PillowFort/VulkanGraphics/SceneRenderer.h"

#include <vector>

namespace pf::demos::scene_graph {

class SceneGraphDemo final : public Demo
{
public:
    SceneGraphDemo();   // CPU only: builds the whole scene

    const char*          Name() const override { return "Scene graph"; }
    InitializationResult Setup(const DemoContext& context) override;
    InitializationResult Resize(const vulkan_graphics::SceneTargets& targets) override;
    void                 Update(const FrameInput& input) override;
    InitializationResult Record(const RecordContext& frame) override;
    void                 Teardown() override;
    bool                 WantsCursorCaptured() const override { return m_controls.WantsCursorCaptured(); }
    void                 Deactivate() override { m_controls.ReleaseAll(); }

private:
    void BuildScene();
    void DrawPanel();

    // GPU objects: created in Setup, released in Teardown.
    DemoContext                    m_context;
    vulkan_graphics::SceneRenderer m_sceneRenderer;

    // CPU state: survives Teardown, so every edit is still there after a switch.
    scene::Scene                  m_scene;
    scene::Camera                 m_camera;
    scene::CameraControls         m_controls;
    scene::NodeIndex              m_planetOrbit = scene::INVALID_NODE;        // the pivots the animation turns
    scene::NodeIndex              m_moonOrbit   = scene::INVALID_NODE;
    std::vector<scene::DrawItem>  m_draws;
    bool                          m_animate       = true;
    float                         m_planetAngle   = 0.0f;
    float                         m_moonAngle     = 0.0f;
    float                         m_time          = 0.0f;
    float                         m_deltaTime     = 0.0f;
};

} // namespace pf::demos::scene_graph
```

```cpp
// Source/PillowFort/Demos/SceneGraph/SceneGraphDemo.cpp
#include "PillowFort/Demos/SceneGraph/SceneGraphDemo.h"

#include "PillowFort/DebugPanels/DemoPanel.h"
#include "PillowFort/Scene/MeshGenerators.h"
#include "PillowFort/Scene/Transform.h"
#include "PillowFort/VulkanGraphics/FrameData.h"

#include <imgui.h>

// File scope, above the namespace block. A generated mesh is one submesh with
// material 0; this gives it another.
static pf::scene::MeshData withMaterial(pf::scene::MeshData mesh, uint32_t material)
{
    for (pf::scene::Submesh& submesh : mesh.submeshes)
    {
        submesh.materialIndex = material;
    }
    return mesh;
}

namespace pf::demos::scene_graph {

SceneGraphDemo::SceneGraphDemo()
{
    BuildScene();
}

void SceneGraphDemo::BuildScene()
{
    // Materials, after the scene's own default at index 0. All linear.
    const uint32_t groundColor = m_scene.AddMaterial({ .name = "Ground", .baseColor = { 0.35f, 0.35f, 0.35f, 1.0f } });
    const uint32_t sunColor    = m_scene.AddMaterial({ .name = "Sun",    .baseColor = { 0.95f, 0.55f, 0.08f, 1.0f } });
    const uint32_t planetColor = m_scene.AddMaterial({ .name = "Planet", .baseColor = { 0.10f, 0.30f, 0.85f, 1.0f } });
    const uint32_t moonColor   = m_scene.AddMaterial({ .name = "Moon",   .baseColor = { 0.55f, 0.55f, 0.55f, 1.0f } });

    // Meshes. Each sphere is its own mesh because each has its own size and color.
    const uint32_t groundMesh = m_scene.AddMesh("Ground", withMaterial(scene::makePlane(40.0f, 40.0f, 1), groundColor));
    const uint32_t sunMesh    = m_scene.AddMesh("Sun",    withMaterial(scene::makeUvSphere(1.5f, 48, 24), sunColor));
    const uint32_t planetMesh = m_scene.AddMesh("Planet", withMaterial(scene::makeUvSphere(0.6f, 32, 16), planetColor));
    const uint32_t moonMesh   = m_scene.AddMesh("Moon",   withMaterial(scene::makeUvSphere(0.25f, 24, 12), moonColor));

    const scene::NodeIndex ground = m_scene.AddNode("Ground");
    m_scene.SetMesh(ground, groundMesh);

    // The solar system. The sun's size is in its mesh, not its node's scale,
    // so it does not scale everything that orbits it. The orbits are empty
    // nodes at their parent's centre: turning one swings its children round.
    const scene::NodeIndex sun = m_scene.AddNode("Sun", scene::ROOT_NODE, { .translation = { 0.0f, 2.5f, 0.0f } });
    m_scene.SetMesh(sun, sunMesh);
    m_planetOrbit = m_scene.AddNode("PlanetOrbit", sun);
    const scene::NodeIndex planet = m_scene.AddNode("Planet", m_planetOrbit, { .translation = { 5.0f, 0.0f, 0.0f } });
    m_scene.SetMesh(planet, planetMesh);
    m_moonOrbit = m_scene.AddNode("MoonOrbit", planet);
    const scene::NodeIndex moon = m_scene.AddNode("Moon", m_moonOrbit, { .translation = { 1.4f, 0.0f, 0.0f } });
    m_scene.SetMesh(moon, moonMesh);

    // The camera, where the orbit controller would put it.
    m_controls.active         = scene::ControllerKind::Orbit;
    m_controls.orbit.target   = glm::vec3(0.0f, 1.5f, 0.0f);
    m_controls.orbit.distance = 22.0f;
    m_camera.transform.rotation    = scene::rotationFromYawPitch({ .yaw = glm::radians(25.0f), .pitch = glm::radians(-25.0f) });
    m_camera.transform.translation = m_controls.orbit.target - m_camera.transform.Forward() * m_controls.orbit.distance;
}

InitializationResult SceneGraphDemo::Setup(const DemoContext& context)
{
    m_context = context;
    if (auto result = m_sceneRenderer.Initialize(m_context.vulkan, m_context.pipelineCache, m_context.formats);
        !result)
    {
        return result;
    }

    // In index order, so that a DrawItem's mesh and material indices mean the
    // same thing to the scene renderer as they do to the scene.
    for (uint32_t mesh = 0; mesh < m_scene.MeshCount(); ++mesh)
    {
        uint32_t uploaded;
        if (auto result = m_sceneRenderer.AddMesh(m_scene.GetMesh(mesh).data, uploaded); !result) { return result; }
    }
    for (uint32_t material = 0; material < m_scene.MaterialCount(); ++material)
    {
        uint32_t uploaded;
        if (auto result = m_sceneRenderer.AddMaterial(m_scene.GetMaterial(material), uploaded); !result) { return result; }
    }
    return InitializationResult::success();
}

// Nothing here is sized to the window.
InitializationResult SceneGraphDemo::Resize(const vulkan_graphics::SceneTargets& /*targets*/)
{
    return InitializationResult::success();
}

void SceneGraphDemo::Update(const FrameInput& input)
{
    DrawPanel();

    // 1. The controllers move the camera.
    for (const window::Event& event : input.events)
    {
        m_controls.HandleEvent(event);
    }
    m_controls.Update(input.deltaSeconds, m_camera.transform);

    // 2. The animation turns the two orbit pivots, nothing else.
    if (m_animate)
    {
        m_planetAngle += 0.35f * input.deltaSeconds;
        m_moonAngle   += 1.60f * input.deltaSeconds;
        m_scene.EditLocal(m_planetOrbit).rotation = glm::angleAxis(m_planetAngle, glm::vec3(0.0f, 1.0f, 0.0f));
        m_scene.EditLocal(m_moonOrbit).rotation   = glm::angleAxis(m_moonAngle, glm::vec3(0.0f, 1.0f, 0.0f));
    }

    // 3. The panels.
    scene::drawCameraPanel(m_camera, m_controls, m_camera.transform);

    // 4. Everything has moved that is going to: world matrices, once, then the
    //    draw list.
    m_scene.UpdateWorldTransforms();
    m_draws.clear();
    for (scene::NodeIndex index = 0; index < m_scene.NodeCount(); ++index)
    {
        const scene::Node& node = m_scene.GetNode(index);
        if (node.mesh == scene::NO_COMPONENT) { continue; }
        m_draws.push_back({ .world = node.world, .mesh = node.mesh, .submesh = 0,
                            .material = m_scene.GetMesh(node.mesh).data.submeshes[0].materialIndex });
    }

    m_time      = input.elapsedSeconds;
    m_deltaTime = input.deltaSeconds;
}

void SceneGraphDemo::DrawPanel()
{
    if (debug_panels::beginDemoPanel("Scene graph", debug_panels::DemoPanelSlot::BelowCamera))
    {
        ImGui::Checkbox("Animate", &m_animate);
        ImGui::Text("Nodes: %zu", m_scene.NodeCount());
        ImGui::Text("Prepared draws: %zu", m_draws.size());
    }
    ImGui::End();
}

InitializationResult SceneGraphDemo::Record(const RecordContext& frame)
{
    // Chapter 11's sun: high, and to the right of the starting camera.
    const glm::vec3 toSun = glm::normalize(glm::vec3(0.4f, 1.0f, 0.3f));

    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    const VkExtent2D      extent        = frame.targets.extent;
    const float           aspect        = static_cast<float>(extent.width) / static_cast<float>(extent.height);

    shared::FrameData frameData = vulkan_graphics::makeFrameData(
        scene::viewMatrix(m_camera.transform.Matrix()), m_camera.Projection(aspect),
        m_camera.transform.translation, m_time, m_deltaTime);
    frameData.sunDirection   = glm::vec4(-toSun, 0.0f);
    frameData.sunColor       = glm::vec4(0.90f, 0.85f, 0.80f, 0.0f);
    frameData.ambientColor   = glm::vec4(0.08f, 0.09f, 0.12f, 0.0f);
    if (auto result = m_sceneRenderer.WriteFrameData(frame.frameIndex, frameData); !result) { return result; }

    const VkClearColorValue clearColor{ { 0.02f, 0.02f, 0.03f, 1.0f } };
    vulkan_graphics::beginScenePass(commandBuffer, frame.targets, &clearColor);
    m_sceneRenderer.RecordDraws(commandBuffer, frame.frameIndex, m_draws);
    vulkan_graphics::endScenePass(commandBuffer);
    vulkan_graphics::handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}

void SceneGraphDemo::Teardown()
{
    m_sceneRenderer.Shutdown();
}

} // namespace pf::demos::scene_graph
```

In `Main.cpp`, include `PillowFort/Demos/SceneGraph/SceneGraphDemo.h`, and after the meshes'
line:

```cpp
    demoList.push_back(std::make_unique<demos::scene_graph::SceneGraphDemo>());
```

Nearly everything here is CPU state that survives `Teardown`: after a switch to another demo
and back, the scene is as it was. Only the `SceneRenderer` comes and goes with the GPU.

(In the finished program step 2 of `Update` looks different: two scripts turn the planet and the
moon there, since Chapter 64. And since Chapter 66 the sun and the boxes hang on one more node
there, **Level**.)

For the transfer: everything below the sun is scaled with it. The planet would be 1.5
times as big, and 7.5 m away instead of 5. The moon and its orbit would grow by the same
1.5. So a size belongs in the mesh, or on a node without children.

</details>

### Checkpoint 2: a small solar system

Regenerate, build, and run `SandboxGame --demo Scene`. The blue planet goes round the
golden sun, and the small grey moon round the planet. Which lines of your program move
the moon?

<details>
<summary>Check your answer</summary>

Both of the lines that turn an orbit, and no other. The moon's own transform never
changes, and neither does the planet's.

</details>

Untick Animate, and tick it again. (Is it under the Camera panel? Maximize the window,
and click the edge of the Scene graph panel that sticks out below.) Switch to another
demo and back: the planet is where you left it.

---

## 5. The camera becomes a node

> **Jump:** In Chapters 10 and 11 a `Camera` held its own `Transform`, and the
> controllers wrote it. From here a camera is two pieces: the lens, which is a
> **component** like a mesh, and the **node** that it hangs on, whose place in the world
> is the camera's. Hang it on the planet and it rides along, with no code that says so.
> Keep in mind which transform a controller now writes: the node's, and that node may
> have a parent that is turning.

### Driving a camera node

A controller works on a pose in the *world* (Chapter 10, section 6: it turns about the
world's up). A camera node's transform is relative to its parent. So a `Scene` hands out a
node's pose in the world, and takes one back:

```cpp
    Transform   WorldTransform(NodeIndex node) const;               // as of the last update
    [[nodiscard]] bool SetWorldTransform(NodeIndex node, const Transform& world);
```

**Work it out.** `SetWorldTransform` knows `P`, the parent's world matrix, and `W`, the
world matrix that the node should have. It needs the local matrix `L`, with `P · L = W`.
What is `L`? Does it matter on which side of `W` you write the new factor?

<details>
<summary>Check your answer</summary>

`L = inverse(P) · W`. Multiply both sides by `inverse(P)` **on the left**, where `P` stands,
and the two cancel. On the right they would not meet: `P · L · inverse(P)` is a different
matrix.

</details>

That gives a matrix, and a node stores a `Transform`. So both functions need something new:
a way back from a matrix to a translation, a rotation and a scale.

### Reading a matrix: axes, cross products, and the determinant

Later chapters come back to this passage. Take what you do not know yet.

**What a column says.** Chapter 10, section 1 read a matrix by its columns:
column *i* is where axis *i* lands, and column 3 where the origin lands. **Work it
out:** scale by 2 along X, then turn 90° about +Y. What are the columns? What can you
read off the first one?

<details>
<summary>Check your answer</summary>

```text
               column 0   column 1   column 2   column 3
               X lands    Y lands    Z lands    origin lands
row 0  x   [      0          0          1          0     ]
row 1  y   [      0          1          0          0     ]
row 2  z   [     -2          0          0          0     ]
row 3  w   [      0          0          0          1     ]
```

Column 0 is `(0, 0, −2)`. Its length, 2, is the scale. Its direction, −Z, is where a quarter
turn about +Y sends X. So reading a transform out of a matrix is reading its columns: the
lengths are the scale, and the directions are the rotation.

</details>

**The cross product, in components.** Chapter 10, section 8's box gave its direction: at
right angles to both inputs, by the right-hand rule. This is how it is computed:

```text
cross(a, b) = (a.y·b.z - a.z·b.y,   a.z·b.x - a.x·b.z,   a.x·b.y - a.y·b.x)
```

With the world's own axes,
`cross((1,0,0), (0,1,0)) = (0·0 − 0·1, 0·0 − 1·0, 1·1 − 0·0) = (0, 0, 1)`: X cross Y is
Z. That is what **right-handed** means for a set of axes. The result is as long as the
area of the parallelogram between the two inputs, so for parallel vectors it is zero.

**Handedness, and a mirror.** Take the first three columns of a matrix, `x`, `y` and
`z`. The number `dot(cross(x, y), z)` says whether `cross(x, y)` still points to the
side where `z` is: positive if it does, negative if it points away. **Work it out:**
what is it for the world's own axes? And after a scale of −1 along X? Could a rotation
have done that?

<details>
<summary>Check your answer</summary>

For the world's axes it is 1. After the scale, `x` is `(−1, 0, 0)`, `cross(x, y)` is
`(0, 0, −1)`, and the number is −1. The axes are **left-handed** now. No rotation does that,
just as turning a right hand never makes it a left one.

</details>

**That number is the determinant** of the 3×3 matrix, and `glm::determinant` computes
it. Its size says how much the matrix scales volumes. Its **sign says whether the matrix
mirrors**: negative exactly when it does. The same sign says when a transform turns a
triangle's winding round on screen, which section 9 needs.

### Back to a Transform: `transformFromMatrix`

Not every matrix is a translation, a rotation and a scale. Turn a child by 45° and scale its
parent by 2 along X:

![On the left, a child's x and y axes turned 45 degrees, 90 degrees apart. On the right, the same axes after the parent's scale of 2 along X: stretched sideways and 127 degrees apart, no longer perpendicular.](images/shear-from-an-uneven-parent.svg)

The child's axes are no longer at right angles. That is a **shear**, and no `Transform` can
say it. So there are two functions, declared at the end of `Transform.h`: one that comes as
close as it can, and one that refuses.

```cpp
// Chapter 12: the TRS that a matrix is, as closely as a Transform can say it.
// Exact for anything built from Transforms whose scales are uniform; any shear
// is dropped, and a mirror becomes a negative X scale.
Transform transformFromMatrix(const glm::mat4& matrix);

// Exact TRS conversion within numerical tolerance. Rejects shear, singular,
// nonfinite, and non-affine matrices; leaves result unchanged on failure.
bool tryTransformFromMatrix(const glm::mat4& matrix, Transform& result);
```

**To make axes perpendicular again** there is a method with a name, **Gram-Schmidt**,
and it rests on one use of the dot product. If `x` has length 1, `dot(y, x)` is how far
`y` reaches along `x`. Subtract that much of `x` from `y`, and what is left stands at
right angles to `x`.

<a id="ch12-matrix"></a>

### Attempt CH12-matrix: a matrix, taken apart

Write both functions in `Transform.cpp`.

- `transformFromMatrix` reads the translation, the scale and the rotation out of the
  columns. A mirror goes into the scale, as a negative X, because the rotation cannot
  hold it. A shear is lost: the rotation is made of axes at right angles.
- `glm::quat_cast(glm::mat3(x, y, z))` makes a quaternion out of three unit axes.
- `tryTransformFromMatrix` succeeds only if the `Transform` it found gives the same matrix
  again. It leaves `result` alone when it fails. A matrix with an infinity or a NaN in it
  fails, and so does one that has an axis of no length.

**Acceptance:** Checkpoint 3.

**Transfer:** The check compares floats, so it needs a tolerance. A scale of 1,000 and a
scale of 0.01 can stand in the same matrix. Why is one fixed number for all the elements a
bad tolerance?

<details>
<summary>Hint 1: the mirror</summary>

Measure the three lengths first. If `dot(cross(x, y), z)` is negative, negate `scale.x`
*and* the axis `x`. What is left is a set of right-handed axes.

</details>

<details>
<summary>Hint 2: three axes at right angles</summary>

Normalize `x`. Take `x`'s part out of `y`, and normalize that. The third is
`cross(x, y)`, which needs nothing more.

</details>

<details>
<summary>Hint 3: exact, or nothing</summary>

Work into a local `Transform`. Build its `Matrix()` and compare element by element, with a
tolerance of a small number plus a small share of the length of the element's axis. Write
`result` in the last line.

</details>

<details>
<summary>Worked solution: <code>transformFromMatrix</code> and <code>tryTransformFromMatrix</code></summary>

```cpp
Transform transformFromMatrix(const glm::mat4& matrix)
{
    // The upper 3x3's columns are the transformed X, Y, and Z axes: their
    // lengths are the scale, their directions the rotation. Column 3 is the
    // translation.
    glm::vec3 x(matrix[0]);
    glm::vec3 y(matrix[1]);
    glm::vec3 z(matrix[2]);

    Transform result;
    result.translation = glm::vec3(matrix[3]);
    result.scale       = { glm::length(x), glm::length(y), glm::length(z) };

    // A left-handed set of axes is a mirror, which no rotation can produce.
    // Put the flip in the scale instead.
    if (glm::dot(glm::cross(x, y), z) < 0.0f)
    {
        result.scale.x = -result.scale.x;
        x = -x;
    }

    // Make the axes exactly perpendicular and unit length (Gram-Schmidt), so
    // they are a rotation even when the matrix had shear; the shear is lost.
    x = glm::normalize(x);
    y = glm::normalize(y - glm::dot(y, x) * x);
    z = glm::cross(x, y);
    result.rotation = glm::quat_cast(glm::mat3(x, y, z));
    return result;
}
```

```cpp
bool tryTransformFromMatrix(const glm::mat4& matrix, Transform& result)
{
    for (int column = 0; column < 4; ++column)
    {
        for (int row = 0; row < 4; ++row)
        {
            if (!std::isfinite(matrix[column][row])) { return false; }
        }
    }
    for (int column = 0; column < 3; ++column)
    {
        if (glm::length(glm::vec3(matrix[column])) < 1e-6f) { return false; }
    }
    const Transform candidate = transformFromMatrix(matrix);
    const glm::mat4 reconstructed = candidate.Matrix();
    for (int column = 0; column < 4; ++column)
    {
        for (int row = 0; row < 4; ++row)
        {
            // The rounding of an axis goes with its length, also in an element that should be 0.
            const float size = column < 3 && row < 3 ? glm::length(glm::vec3(matrix[column]))
                                                     : std::abs(matrix[column][row]);
            const float tolerance = 1e-5f + 1e-4f * size;
            if (!std::isfinite(reconstructed[column][row])
                || std::abs(matrix[column][row] - reconstructed[column][row]) > tolerance) { return false; }
        }
    }
    result = candidate;
    return true;
}
```

For the transfer: a float keeps about seven digits, whatever its size. After the way
there and back, a scale of 1,000 can be off by 0.0007. That is nothing for 1,000, and
seven percent of 0.01. So the tolerance grows with the number. And it goes by the length
of the whole axis, not by the element: a quarter turn makes elements that should be 0,
and their errors come from the large number beside them.

The complete conversion code is the reference's `Source/PillowFort/Scene/Transform.cpp`.

</details>

### Checkpoint 3: six matrices

Take six matrices apart, for one run, at the top of `main`:

- an ordinary one: moved by (1, 2, 3), turned 30° about +Y, scaled by (2, 1, 0.5);
- a mirror on Y: a scale of (1, −1, 1);
- the shear in the picture;
- the same shear, only smaller: the parent's scale is 1.1 along X instead of 2;
- a large one: turned 90° about +Y, scaled by 100 on every axis;
- a flat one: a scale of (1, 0, 1).

For each one log what the checked version gives back. Where it refuses, say so, and ask
the unchecked one. Which will be refused? What will come back for a mirror on *Y*? And
what will the unchecked version make of the picture's shear? Look at the x axis there.

<details>
<summary>One way to write it</summary>

```cpp
// Main.cpp, file scope, for this one run: take a matrix apart, and see what comes back.
static void checkMatrix(const char* name, const glm::mat4& matrix)
{
    scene::Transform back;
    const bool       taken = scene::tryTransformFromMatrix(matrix, back);
    if (!taken) { back = scene::transformFromMatrix(matrix); }
    Log::info(std::format("{} ({}): translation ({:.2f}, {:.2f}, {:.2f}), scale ({:.2f}, {:.2f}, {:.2f}), turned by {:.1f} degrees",
                          name, taken ? "taken" : "refused, so unchecked",
                          back.translation.x, back.translation.y, back.translation.z, back.scale.x, back.scale.y, back.scale.z,
                          glm::degrees(glm::angle(back.rotation))).c_str());
}
```

```cpp
    // At the top of main, for this one run.
    using scene::Transform;
    const glm::vec3 up(0.0f, 1.0f, 0.0f);
    const glm::mat4 child = Transform{ .rotation = glm::angleAxis(glm::radians(45.0f), glm::vec3(0.0f, 0.0f, 1.0f)) }.Matrix();
    checkMatrix("ordinary", Transform{ .translation = { 1, 2, 3 }, .rotation = glm::angleAxis(glm::radians(30.0f), up), .scale = { 2, 1, 0.5f } }.Matrix());
    checkMatrix("mirrored on Y", Transform{ .scale = { 1, -1, 1 } }.Matrix());
    checkMatrix("sheared", Transform{ .scale = { 2, 1, 1 } }.Matrix() * child);
    checkMatrix("sheared a little", Transform{ .scale = { 1.1f, 1, 1 } }.Matrix() * child);
    checkMatrix("large", Transform{ .rotation = glm::angleAxis(glm::radians(90.0f), up), .scale = glm::vec3(100.0f) }.Matrix());
    checkMatrix("flat", Transform{ .scale = { 1, 0, 1 } }.Matrix());
```

</details>

<details>
<summary>Check your predictions</summary>

- The ordinary one and the large one come back as they went in. If yours refuses the
  large one, its tolerance is too small for a long axis.
- The mirror does not come back as a scale of (1, −1, 1), but as (−1, 1, 1) and a half
  turn. It is the same matrix: a mirror on Y is a mirror on X, turned by 180° about Z.
  The matrix does not remember which of the two went in.
- The two shears and the flat one are refused. The unchecked version keeps the x axis
  where it is, so the picture's shear becomes a turn of 26.6° and a scale of (1.58,
  1.58, 1). What was not at right angles is lost. In the flat one an axis has no
  direction, and the turn is not a number.

</details>

These six do not show two of the rules: a matrix with an infinity or a NaN in it is
refused, and a refused call leaves `result` alone. Look for both in your code. Then take
the check out again.

A graph that stores a translation, a rotation and a scale works best with **the same
scale on all axes for everything that has children**. Then there is never a shear.

### The camera on its node

**In `Source/PillowFort/Scene/Camera.h`** the camera loses its transform, and the header
its include of `Transform.h`:

```cpp
// Chapter 12: a lens only. Where the camera is belongs to the scene node that
// holds it; the Cubes and Meshes demos keep a Transform beside theirs.
struct Camera
{
    float verticalFov = glm::radians(60.0f);   // the whole vertical angle, in radians
    float nearPlane   = 0.1f;                  // metres, in world space; must be > 0
    float farPlane    = 500.0f;                // metres, in world space

    // View space to Vulkan's clip space: Y down, depth [0, 1]. aspect is width / height.
    glm::mat4 Projection(float aspect) const;
};
```

**The Cubes and Meshes demos** have no scene, so they keep a `Transform` beside their
camera, in both headers after `m_camera`:

```cpp
scene::Transform      m_cameraTransform;   // Chapter 12: beside the camera, not in it
```

Every `m_camera.transform` in their `.cpp` files becomes `m_cameraTransform`. The Scene
graph demo has a tree to hang its cameras on. **`Scene` gets the camera component**, and
the two functions from above. The last line below is a new field of `Node`.
`Scene.h` includes `Camera.h`:

```cpp
    // Building, after AddMesh:
    uint32_t  AddCamera(const Camera& camera);

    // Nodes, after SetMesh:
    void        SetCamera(NodeIndex node, uint32_t camera);
    Transform   WorldTransform(NodeIndex node) const;               // as of the last update
    [[nodiscard]] bool SetWorldTransform(NodeIndex node, const Transform& world);

    // Components, each after its mesh:
    std::size_t     CameraCount() const   { return m_cameras.size(); }
    Camera&         GetCamera(uint32_t camera);
    const Camera&   GetCamera(uint32_t camera) const;

    // The camera the scene is seen through: a node with a camera component.
    NodeIndex ActiveCamera() const { return m_activeCamera; }
    void      SetActiveCamera(NodeIndex node);
```

```cpp
    uint32_t               camera = NO_COMPONENT;   // index into the scene's cameras
```

<a id="ch12-camera-node"></a>

### Attempt CH12-camera-node: the view from the planet

Write them, and give the demo two cameras.

- `SetWorldTransform` brings the world matrices up to date first, since it needs the
  parent's. It returns false, and changes nothing, if no `Transform` can hold the
  result.
- `SetActiveCamera` takes only a node that has a camera.
- **MainCamera** hangs on the root, at the pose where the orbit controller has started
  so far. It is the active one. **PlanetCamera** hangs on the planet: 1.2 m up, 3.5 m
  back, and pitched down so that it looks at the planet's centre.
- `m_camera` goes. `Update` lets the controllers move the active camera's node, and
  `Record` takes the view from that node's world matrix and the lens from its camera.
- In the panel, under "Look through", there is a radio button for every node with a
  camera. Two nodes may have the same name.

**Two questions before you start.** The first frame's controller asks for the camera's
pose. Who has computed it by then? And when another camera becomes the active one, what
do the controllers have to forget?

<details>
<summary>Check your answers</summary>

Nobody, unless `BuildScene` ends with an update of its own. The controllers forget the
keys and buttons that were held for the other camera, and the orbit gets a new target,
in front of the new one: Chapter 10's `ReleaseAll` and `Retarget`. So the demo remembers
whose pose they hold input for.

</details>

**Acceptance:** Checkpoint 4.

**Transfer:** Look through PlanetCamera with the orbit controller, wait a few seconds, and
drag. Predict what the drag does. Why is the fly controller the better one here?

<details>
<summary>Hint 1: the pitch of the planet's camera</summary>

Seen from the camera, the planet's centre is 1.2 m down and 3.5 m ahead. `atan2` of the
two is the angle.

</details>

<details>
<summary>Hint 2: the controllers' step</summary>

Ask the scene for the node's pose in the world, let the controllers change the copy, and
hand it back only if `Update` says that they did.

</details>

<details>
<summary>Hint 3: buttons with the same name</summary>

ImGui tells widgets apart by their labels. `ImGui::PushID(static_cast<int>(node))`
before a button and `PopID` after it add the node's index to its ID.

</details>

<details>
<summary>Worked solution: cameras on nodes</summary>

In the private half of `Scene`:

```cpp
    std::vector<Camera>   m_cameras;
    NodeIndex             m_activeCamera = INVALID_NODE;
```

```cpp
uint32_t Scene::AddCamera(const Camera& camera)
{
    m_cameras.push_back(camera);
    return static_cast<uint32_t>(m_cameras.size() - 1);
}

void Scene::SetCamera(NodeIndex node, uint32_t camera)
{
    assert(node < m_nodes.size() && (camera == NO_COMPONENT || camera < m_cameras.size()));
    m_nodes[node].camera = camera;
}

Camera&         Scene::GetCamera(uint32_t camera)                { return m_cameras.at(camera); }
const Camera&   Scene::GetCamera(uint32_t camera) const          { return m_cameras.at(camera); }

void Scene::SetActiveCamera(NodeIndex node)
{
    assert(node < m_nodes.size() && m_nodes[node].camera != NO_COMPONENT && "not a camera node");
    m_activeCamera = node;
}
```

```cpp
Transform Scene::WorldTransform(NodeIndex node) const
{
    return transformFromMatrix(GetNode(node).world);
}
```

```cpp
bool Scene::SetWorldTransform(NodeIndex node, const Transform& world)
{
    UpdateWorldTransforms();
    // The local transform that puts the node there, given where its parent is.
    const NodeIndex parent      = GetNode(node).parent;
    const glm::mat4 parentWorld = parent == INVALID_NODE ? glm::mat4(1.0f) : m_nodes[parent].world;
    Transform local;
    if (!tryTransformFromMatrix(glm::inverse(parentWorld) * world.Matrix(), local)) { return false; }
    EditLocal(node) = local;
    return true;
}
```

In `SceneGraphDemo.h`, in place of `m_camera`:

```cpp
    scene::NodeIndex              m_controlledCamera = scene::INVALID_NODE;   // whose pose the controllers hold input for
```

`SceneGraphDemo.cpp` includes `<cmath>`. In `BuildScene`, after the moon, and in place
of the camera's lines at the end (with `using scene::Transform;` at the top of the
function):

```cpp
    // A camera that rides along with the planet, looking back at it.
    const scene::NodeIndex planetCamera = m_scene.AddNode("PlanetCamera", planet, Transform{
        .translation = { 0.0f, 1.2f, 3.5f },
        .rotation    = scene::rotationFromYawPitch({ .yaw = 0.0f, .pitch = std::atan2(-1.2f, 3.5f) }),
    });
    m_scene.SetCamera(planetCamera, m_scene.AddCamera({}));
```

```cpp
    // The main camera, active, where the orbit controller would put it.
    m_controls.active         = scene::ControllerKind::Orbit;
    m_controls.orbit.target   = glm::vec3(0.0f, 1.5f, 0.0f);
    m_controls.orbit.distance = 22.0f;
    Transform view;
    view.rotation    = scene::rotationFromYawPitch({ .yaw = glm::radians(25.0f), .pitch = glm::radians(-25.0f) });
    view.translation = m_controls.orbit.target - view.Forward() * m_controls.orbit.distance;
    const scene::NodeIndex mainCamera = m_scene.AddNode("MainCamera", scene::ROOT_NODE, view);
    m_scene.SetCamera(mainCamera, m_scene.AddCamera({}));
    m_scene.SetActiveCamera(mainCamera);
    m_controlledCamera = mainCamera;

    m_scene.UpdateWorldTransforms();   // so the first frame's world matrices exist
```

In `Update`, the first step, and the camera panel's call in the third:

```cpp
    // 1. The controllers move the active camera's node. They work on its pose
    //    in the world, so they behave the same under any parent.
    const scene::NodeIndex cameraNode = m_scene.ActiveCamera();
    if (cameraNode != m_controlledCamera)
    {
        // Another camera became active: forget what was held, and orbit around
        // whatever the new one is looking at.
        m_controls.fly.ReleaseAll();
        m_controls.orbit.ReleaseAll();
        m_controls.orbit.Retarget(m_scene.WorldTransform(cameraNode));
        m_controlledCamera = cameraNode;
    }
    for (const window::Event& event : input.events)
    {
        m_controls.HandleEvent(event);
    }
    scene::Transform pose = m_scene.WorldTransform(cameraNode);
    if (m_controls.Update(input.deltaSeconds, pose))
    {
        (void)m_scene.SetWorldTransform(cameraNode, pose);   // refused under a parent that would shear it
    }
```

```cpp
    scene::drawCameraPanel(m_scene.GetCamera(m_scene.GetNode(cameraNode).camera), m_controls, pose);
```

At the end of `DrawPanel`'s window:

```cpp
        // Any node with a camera can be the one the scene is seen through.
        ImGui::SeparatorText("Look through");
        for (scene::NodeIndex node = 0; node < m_scene.NodeCount(); ++node)
        {
            if (m_scene.GetNode(node).camera == scene::NO_COMPONENT) { continue; }
            ImGui::PushID(static_cast<int>(node));
            if (ImGui::RadioButton(m_scene.GetNode(node).name.c_str(), m_scene.ActiveCamera() == node))
            {
                m_scene.SetActiveCamera(node);
            }
            ImGui::PopID();
        }
```

At the top of `Record`, and the call that makes the frame's data:

```cpp
    // The camera is a node: its view comes from the node's world matrix, its
    // lens from the camera component.
    const scene::Node&   viewer = m_scene.GetNode(m_scene.ActiveCamera());
    const scene::Camera& camera = m_scene.GetCamera(viewer.camera);
```

```cpp
    shared::FrameData frameData = vulkan_graphics::makeFrameData(scene::viewMatrix(viewer.world), camera.Projection(aspect),
        glm::vec3(viewer.world[3]), m_time, m_deltaTime);
```

`DrawPanel` runs first in `Update`, before the controllers. A camera picked in the panel
is then the camera of the same frame, for the controllers and for `Record`.

For the transfer: the orbit's target is a fixed point in the world, in front of where
the camera was when you chose it. Meanwhile the planet has carried the camera on. The
drag puts it back on a circle round the old point, with a jump. The fly controller has
no target.

</details>

### Checkpoint 4: the view from the planet

Build and run. Choose **PlanetCamera**. Before you do: what stands still in this
picture, and what moves?

<details>
<summary>Check your prediction</summary>

The planet stands still in front of you: it hangs on the same orbit as the camera, and
they turn together. So does the sun, at the left edge and half behind the panels. It is
the middle of that orbit, the one point that the turn does not move. The moon goes round
the planet, and the edges of the ground go by. So does the light: it comes from a fixed
direction in the world, so the bright side wanders round the planet once in every orbit.

</details>

Only the line that turns the planet's orbit moves this camera. Now move it yourself.
Choose the fly controller, click once into the picture, and hold W for a moment: you
glide a little closer, without a jump. Look round for a few seconds, and then back at
the planet. You went on riding all the time, so it is as near as you left it.

Choose the orbit controller first, and then **MainCamera**: you are back where you were,
and dragging and scrolling work as before. The Cubes and Meshes demos look as they did.

---

## 6. The flat draw list

The loop in `Update` draws every node that has a mesh. **Work it out:** the planet
should vanish, and its moon with it. What would your loop have to find out about each
node? In which order would you visit the nodes to know it without looking?

<details>
<summary>Check your answer</summary>

Whether the node *or any node above it* is hidden. If you walk the tree from the root
down, that is free: at a hidden node, turn back. Nothing below it is ever visited.

</details>

A walk needs the children lists, and those are the scene's business. So the scene makes
the list, and you will take the loop out of the demo. `Node` gets a field, and `Scene` two
functions:

```cpp
    bool                   visible      = true;     // false hides the node and its whole subtree
```

```cpp
    // Nodes, after SetCamera:
    void        SetVisible(NodeIndex node, bool visible);

    // Once per frame, after UpdateWorldTransforms:
    void          CollectDraws(std::vector<DrawItem>& out) const;
```

<a id="ch12-collect"></a>

### Attempt CH12-collect: from a tree to a list

Write `SetVisible` and `CollectDraws`, and call it in `Update` in place of your loop.

- A hidden node hides everything below it.
- A visible node with a mesh gives one item for each of the mesh's submeshes. So far
  each mesh has one; Chapter 14's have more.
- `out` holds the draws of this call, and nothing else.

For a test, put a checkbox into the panel that hides the planet's orbit:

```cpp
        static bool planetShown = true;   // until section 9's inspector can do it
        if (ImGui::Checkbox("Planet", &planetShown)) { m_scene.SetVisible(m_planetOrbit, planetShown); }
```

**Acceptance:** Checkpoint 5.

**Transfer:** `SceneRenderer::RecordDraws` could take the `Scene` itself and draw as it
walks. What does the list in between make possible? Think of what else could be done
with it before it is drawn.

<details>
<summary>Hint 1: the same shape as the update</summary>

A private function for one node, which calls itself for the children, and a public one
that starts it at the root.

</details>

<details>
<summary>Hint 2: when to turn back</summary>

The first line looks at `visible`. It comes before the node's own mesh *and* before the
children.

</details>

<details>
<summary>Hint 3: a list that is used again</summary>

`clear` empties a vector and keeps its memory. So after the first frame, building the
list allocates nothing.

</details>

<details>
<summary>Worked solution: <code>CollectDraws</code></summary>

`Scene.h` includes `DrawItem.h`, and its private half gets:

```cpp
    void CollectSubtree(NodeIndex node, std::vector<DrawItem>& out) const;
```

```cpp
void Scene::SetVisible(NodeIndex node, bool visible)
{
    assert(node < m_nodes.size());
    m_nodes[node].visible = visible;
}

void Scene::CollectDraws(std::vector<DrawItem>& out) const
{
    out.clear();
    CollectSubtree(ROOT_NODE, out);
}

void Scene::CollectSubtree(NodeIndex index, std::vector<DrawItem>& out) const
{
    const Node& node = m_nodes[index];
    if (!node.visible) { return; }   // and nothing below it either

    if (node.mesh != NO_COMPONENT)
    {
        const Mesh&    mesh  = m_meshes[node.mesh];
        const uint32_t parts = static_cast<uint32_t>(mesh.data.submeshes.size());
        for (uint32_t submesh = 0; submesh < parts; ++submesh)
        {
            out.push_back(DrawItem{ .world    = node.world,
                                    .mesh     = node.mesh,
                                    .submesh  = submesh,
                                    .material = mesh.data.submeshes[submesh].materialIndex });
        }
    }

    for (const NodeIndex child : node.children)
    {
        CollectSubtree(child, out);
    }
}
```

In `Update`:

```cpp
    m_scene.CollectDraws(m_draws);
```

For the transfer: a list can be kept, sorted and used twice. Chapter 17 collects a
second one for the shadows, and Chapter 19 puts items with the same mesh and material
together, to draw them at once. And the two sides change independently: Chapter 14 fills
the scene from a file, and the renderer never notices.

</details>

### Checkpoint 5: hidden with everything below

Build and run. Untick Planet: the planet and the moon vanish together, and "Prepared
draws" falls from four to two. Look through PlanetCamera meanwhile. It still rides
along: what is hidden still moves.

---

## 7. Reparenting without moving

In section 9 you drag one node onto another in a panel, and it becomes that node's
child. What should happen to its place? If it kept its *local* transform it would jump,
because "1.4 m to the right" means somewhere else under another parent. People expect it
to stay where it is, and only to change what it moves with.

<a id="ch12-reparent"></a>

### Attempt CH12-reparent: change what a node moves with without making it jump

Write `Reparent`. It keeps the node's place in the world and finds the local transform
that gives it, under the new parent.

```cpp
    bool        Reparent(NodeIndex node, NodeIndex newParent);       // keeps its place in the world
```

- It refuses the root, and a node that would go under itself or under anything below
  itself. Why? What would you see if it did not?
- It refuses a local matrix that no `Transform` can hold.
- A refused call changes nothing: neither list of children, nor the parent, nor the
  transform.

For a test, the panel gets three buttons:

```cpp
        // Until section 9's hierarchy can do it. The numbers are the order in which BuildScene
        // adds the nodes: 2 is Sun, 5 MoonOrbit, 6 Moon.
        static bool accepted = true;
        if (ImGui::Button("Moon to the sun"))   { accepted = m_scene.Reparent(6, 2); }
        if (ImGui::Button("Moon to its orbit")) { accepted = m_scene.Reparent(6, 5); }
        if (ImGui::Button("Sun to the moon"))   { accepted = m_scene.Reparent(2, 6); }
        ImGui::TextUnformatted(accepted ? "Done." : "Refused.");
```

**Acceptance:** Checkpoint 6. After every refused call the tree is as it was.

**Transfer:** Give the new parent a scale of 0 on one axis. `glm::inverse` does not
check for that. What does it return, and which of your checks stops it?

<details>
<summary>Hint 1: solve the equation of section 5 again</summary>

`world = newParentWorld * newLocal`, and `world` must not change. Compute the new local
matrix while the old links are still there.

</details>

<details>
<summary>Hint 2: the loop</summary>

Walk *up* from the new parent, by the parent indices. If you meet the node, the new
parent is below it. That is a few steps, and needs no search through children.

</details>

<details>
<summary>Hint 3: first every check, then every change</summary>

Bring the world matrices up to date, compute, and check. Only then take the index out of
the old parent's list, add it to the new parent's, set the parent, and write the
transform through `EditLocal`.

</details>

<details>
<summary>Worked solution: <code>Reparent</code></summary>

In the public half too, because section 9's panel has the same question:

```cpp
    bool        IsInSubtree(NodeIndex node, NodeIndex subtreeRoot) const;   // the node itself, or below it?
```

`Scene.cpp` includes `<algorithm>`, for `std::find`:

```cpp
bool Scene::IsInSubtree(NodeIndex node, NodeIndex subtreeRoot) const
{
    // Walk up from `node`: if we pass subtreeRoot, node is below it.
    for (NodeIndex at = node; at != INVALID_NODE; at = m_nodes[at].parent)
    {
        if (at == subtreeRoot) { return true; }
    }
    return false;
}
```

```cpp
bool Scene::Reparent(NodeIndex node, NodeIndex newParent)
{
    assert(node < m_nodes.size() && newParent < m_nodes.size());

    // The root has no parent to change, and a node cannot go under itself or
    // its own descendant: that would make a loop, which is not a tree.
    if (node == ROOT_NODE || IsInSubtree(newParent, node)) { return false; }
    const NodeIndex oldParent = m_nodes[node].parent;
    if (oldParent == newParent) { return true; }
    UpdateWorldTransforms();

    // Stay where it is in the world: compute the local transform that, under
    // the new parent, gives the same world matrix. Uses the world matrices of
    // the last UpdateWorldTransforms.
    const glm::mat4 local = glm::inverse(m_nodes[newParent].world) * m_nodes[node].world;
    Transform newLocal;
    if (!tryTransformFromMatrix(local, newLocal)) { return false; }

    std::vector<NodeIndex>& siblings = m_nodes[oldParent].children;
    siblings.erase(std::find(siblings.begin(), siblings.end(), node));
    m_nodes[newParent].children.push_back(node);
    m_nodes[node].parent = newParent;
    EditLocal(node)      = newLocal;
    return true;
}
```

**Without the check for a loop,** the sun could go under the moon. Then the two hang on
each other, and neither hangs on the root any more. The update, the list, and later the
hierarchy never get to them. The whole system vanishes, its rows in the tree too, so
there is nothing left to drag back.

The node is marked by `EditLocal`, so the next update computes its world matrix again,
and it comes out as it was. That is the point.

For the transfer: infinities and NaN. `tryTransformFromMatrix` refuses them in its first
check.

The complete scene is the reference's `Source/PillowFort/Scene/Scene.cpp`.

</details>

### Checkpoint 6: the moon changes its parent

Build and run. Press **Moon to the sun** while everything turns. The moon stops where it
is, and the planet goes on without it. **Moon to its orbit** gives it back: it follows
the planet again, from where it was left. How large is its circle now?

And **Sun to the moon**: will it be refused while the moon hangs on its orbit? And while
it hangs on the sun? Predict, and try both.

<details>
<summary>Check your answers</summary>

The circle is as large as the distance between the moon and the planet was at the moment
you gave it back. `Reparent` kept the place, not the 1.4 m.

The sun is refused both times. The moon is below it either way: directly, or through the
planet's orbit.

</details>

---

## 8. The test scene

What is missing is something to look at when you turn away from the sun: a ring of
sixteen red boxes, 12 m from the middle, half a metre up so that they stand on the
ground. The scene is then complete.

**Work it out.** How many nodes, meshes and materials do the sixteen boxes add? How
would you make the whole ring turn, or vanish, with one call?

<details>
<summary>Check your answer</summary>

One mesh and one material: every box node names the same mesh, and the mesh names the
material. And seventeen nodes, because the boxes hang on an empty node, "Boxes". Hide it
or turn it, and all sixteen go with it.

</details>

**Add them** to `BuildScene`, after the planet's camera, under an empty node, "Boxes".
Name them "Box 1" to "Box 16". Box 1 stands on +X, and each next one 22.5° further
towards +Z. Each is turned by the opposite of its angle about +Y, so that it faces the
middle. The color is (0.80, 0.15, 0.10).

<details>
<summary>One way to do it</summary>

`SceneGraphDemo.cpp` includes `<string>`. At the top of `BuildScene`,
`const glm::vec3 up(0.0f, 1.0f, 0.0f);`. After the other materials, after the other
meshes, and after the planet's camera:

```cpp
    const uint32_t boxColor    = m_scene.AddMaterial({ .name = "Box",    .baseColor = { 0.80f, 0.15f, 0.10f, 1.0f } });
```

```cpp
    const uint32_t boxMesh    = m_scene.AddMesh("Box",    withMaterial(scene::makeCube(1.0f), boxColor));
```

```cpp
    // A ring of boxes around everything, to have something to cull.
    const scene::NodeIndex boxes = m_scene.AddNode("Boxes");
    for (int i = 0; i < 16; ++i)
    {
        const float angle = static_cast<float>(i) * glm::radians(360.0f / 16.0f);
        const scene::NodeIndex box = m_scene.AddNode("Box " + std::to_string(i + 1), boxes, Transform{
            .translation = { 12.0f * std::cos(angle), 0.5f, 12.0f * std::sin(angle) },
            .rotation    = glm::angleAxis(-angle, up),
        });
        m_scene.SetMesh(box, boxMesh);
    }
```

</details>

### The order of a frame

`Update` now does six things. **Put them in an order**, and say for each neighbour what
would go wrong if they were swapped: collect the draws; let the controllers move the
camera; draw the panel in which the camera is chosen; turn the orbits; update the world
matrices; draw the panels that edit nodes (section 9).

<details>
<summary>Check your order</summary>

1. The panel that chooses the camera. Swap it with the controllers, and they move the
   old camera for one frame more. Put it after the list, and the frame is drawn through
   one camera with the list made for the other, once section 10 leaves out what the old
   one cannot see.
2. The controllers. They start from where the camera was after the last update. Turn its
   parent first, and they put the camera back to where it was before the turn: it falls
   behind for as long as you steer.
3. The orbits, and the panels that edit nodes, in either order. Both only write local
   transforms.
4. The world matrices, **after** everything that writes a local transform. Earlier, and
   an edit shows one frame late.
5. The list of draws, after the matrices it copies.

</details>

<a id="scene-graph-checkpoint"></a>

### Checkpoint 7: the whole scene

Build and run. The ring stands round the system, and "Prepared draws" says 20.

![The Scene graph demo through MainCamera: a golden sun sphere in the middle of a ring of sixteen red boxes on a grey ground, against a dark background. The blue planet stands to the sun's right, with its small grey moon just above and to its left.](images/12-scene-graph.png)

This is the scene alone, without the panels, about a second after the start. Yours will
be elsewhere on its orbits.

---

## 9. Editing it live

One window with two parts replaces the checkbox and the three buttons. The **hierarchy**
shows the tree, and lets you pick and rearrange nodes. The **inspector**, below it, edits
the node that is picked. Both are free functions over a `Scene&`, as Chapter 7, section 9's
panels are over their data. What they remember between two frames is a struct that the demo
owns. **This is `Source/PillowFort/Scene/ScenePanels.h`**, for now:

```cpp
// Source/PillowFort/Scene/ScenePanels.h
#pragma once

#include "PillowFort/Scene/Scene.h"

namespace pf::scene {

// What the panel remembers between frames. The demo owns it.
struct SceneEditorState
{
    NodeIndex selected = INVALID_NODE;
    std::string transformError;
};

void drawSceneHierarchy(Scene& scene, SceneEditorState& state);   // "Scene": the tree; drag to reparent

} // namespace pf::scene
```

### The hierarchy

ImGui draws a row of a tree with `ImGui::TreeNodeEx(id, flags, format, ...)`. It returns
true if the row is open. Then you draw the children and call `ImGui::TreePop()`. Of its
`ImGuiTreeNodeFlags_`, `OpenOnArrow`, `DefaultOpen` and `SpanAvailWidth` are useful
here, `Leaf` for a row without children, and `Selected` for the picked one. After a row,
`ImGui::IsItemClicked()` tells you about a click on it. And a row can be either end of a
drag: `BeginDragDropSource` and `SetDragDropPayload` send a few bytes off, and
`BeginDragDropTarget` and `AcceptDragDropPayload` get them on the row where they are
dropped.

The tree can be longer than the screen, and the inspector should stay in view below it. So
the tree gets a **child window**, a box inside the window that scrolls by itself. Whatever
you draw between `ImGui::BeginChild(name, size, childFlags, windowFlags)` and
`ImGui::EndChild()` goes into it. With `ImGuiChildFlags_AutoResizeY` it is as high as its
content, and a `SetNextWindowSizeConstraints(least, most)` before it sets a limit. Unlike
`TreePop`, `EndChild` is due whatever `BeginChild` returned.

**Work it out.** A row can be dragged and dropped onto another. ImGui reports the drop
while you draw the row that it fell on. You are deep in a walk through the children
lists at that moment. What happens if you call `Reparent` right there?

<details>
<summary>Check your answer</summary>

It can erase from one of the very vectors that the loops above you are walking through:
drop Box 3 onto Box 1. That is undefined behaviour. It may crash, or the tree may be
wrong for one frame, with a row twice or some of them missing, and nobody notices. So
the row only *notes* what was dropped where, and the panel calls `Reparent` when the
walk is over.

</details>

<a id="ch12-hierarchy"></a>

### Attempt CH12-hierarchy: a row for every node

Write `drawSceneHierarchy` in `ScenePanels.cpp`. Its window is called "Scene", and opens
on the right, below Chapter 9's demo picker, 320 pixels wide and 430 high
(`ImGui::SetNextWindowSize`). It needs a size: a child window is as wide as its window, and
a window without a size is only as wide as what stands in it. The tree stands in a box that
is at most half as high as the window (`ImGui::GetWindowHeight()`), and never higher than a
third of the screen.

- One row for each node, and its children indented below it. The label is the name, and
  behind it stands what hangs on the node: `[mesh]`, `[camera]`, or `[camera, active]`;
  and `(hidden)`.
- Two nodes with the same name are two rows.
- A node with more than eight children starts closed, and so does everything in it. So the
  ring does not fill the box.
- A click on a row picks it. A click on its arrow only opens or closes it.
- Drag a row onto another to make it that row's child. The root cannot be dragged.
- When `Reparent` refuses, a sentence below the box says which node cannot hang on which,
  and why: a loop, or a shear. It stays until the next drop or camera move that works.

Then give the demo a `SceneEditorState`, call the function in `Update`'s third step, above
the camera's panel, and take out the three buttons. So far a camera move that the scene
refused was dropped without a word. Now there is a place for that message, too.

**Acceptance:** Checkpoint 8.

**Transfer:** The state keeps the *index* of the picked node. What would have to happen
to it if nodes could be deleted?

<details>
<summary>Hint 1: which row is which</summary>

`PushID(static_cast<int>(index))` before the row and `PopID` after its children. Then
every row can be called "node", and the visible text comes from the format string.

</details>

<details>
<summary>Hint 2: click or arrow</summary>

`ImGui::IsItemClicked()` is true for both. `ImGui::IsItemToggledOpen()` is true only for
the arrow.

</details>

<details>
<summary>Hint 3: drag and drop</summary>

After the row: `BeginDragDropSource`,
`SetDragDropPayload("PF_NODE", &index, sizeof(index))`, a line of text for the mouse,
`EndDragDropSource`. And `BeginDragDropTarget`, `AcceptDragDropPayload("PF_NODE")`,
`EndDragDropTarget`. The payload's `Data` points at a copy of the index.

</details>

<details>
<summary>Worked solution: the hierarchy</summary>

`ScenePanels.cpp` includes its header, `PillowFort/DebugPanels/DemoPanel.h`,
`<imgui.h>`, `<algorithm>`, `<array>`, `<cfloat>`, `<cstring>` and `<format>`:

```cpp
// File scope, above the namespace block. One row of the tree, and its children
// below it. Reparenting is only *requested* here, in `reparent`: the tree is
// being walked through the very children lists a reparent would change.
static void drawNodeRow(pf::scene::Scene& scene, pf::scene::SceneEditorState& state,
                        pf::scene::NodeIndex index, std::array<pf::scene::NodeIndex, 2>& reparent)
{
    using namespace pf::scene;
    const Node& node = scene.GetNode(index);

    // A long list starts closed, and so does everything in it.
    const bool longList   = node.children.size() > 8;
    const bool inLongList = index != ROOT_NODE && scene.GetNode(node.parent).children.size() > 8;

    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
    if (!longList && !inLongList) { flags |= ImGuiTreeNodeFlags_DefaultOpen; }
    if (node.children.empty())    { flags |= ImGuiTreeNodeFlags_Leaf; }
    if (index == state.selected)  { flags |= ImGuiTreeNodeFlags_Selected; }

    // The label says what hangs on the node; the ID is the index, so two nodes
    // with the same name are still two rows.
    const char* tag = node.camera == NO_COMPONENT ? (node.mesh == NO_COMPONENT ? "" : "  [mesh]")
                    : (index == scene.ActiveCamera() ? "  [camera, active]" : "  [camera]");
    ImGui::PushID(static_cast<int>(index));
    const bool open = ImGui::TreeNodeEx("node", flags, "%s%s%s", node.name.c_str(), tag,
                                        node.visible ? "" : "  (hidden)");
    if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) { state.selected = index; }

    // Drag a row onto another to make it that row's child.
    if (index != ROOT_NODE && ImGui::BeginDragDropSource())
    {
        ImGui::SetDragDropPayload("PF_NODE", &index, sizeof(index));
        ImGui::Text("Move %s", node.name.c_str());
        ImGui::EndDragDropSource();
    }
    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("PF_NODE"))
        {
            NodeIndex dragged = INVALID_NODE;
            std::memcpy(&dragged, payload->Data, sizeof(dragged));
            reparent = { dragged, index };
        }
        ImGui::EndDragDropTarget();
    }

    if (open)
    {
        // Safe to walk while drawing: nothing in this panel changes the tree
        // until the walk is over.
        for (const NodeIndex child : node.children)
        {
            drawNodeRow(scene, state, child, reparent);
        }
        ImGui::TreePop();
    }
    ImGui::PopID();
}
```

```cpp
void drawSceneHierarchy(Scene& scene, SceneEditorState& state)
{
    // Right-hand side, below Chapter 09's demo picker, which grows by a row with every demo.
    ImGui::SetNextWindowPos(debug_panels::clampUiPosition(ImVec2(
        ImGui::GetIO().DisplaySize.x - debug_panels::uiPixels(330.0f), debug_panels::uiPixels(280.0f))), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(debug_panels::uiPixels(320.0f), debug_panels::uiPixels(430.0f)), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Scene"))
    {
        // The tree scrolls in a box of its own, as high as its rows, but at most half as high as the window and a third of the
        // screen. So the sentence and the inspector below it stay in view.
        std::array<NodeIndex, 2> reparent{ INVALID_NODE, INVALID_NODE };   // { node, new parent }
        const float highest = std::min(0.5f * ImGui::GetWindowHeight(), 0.3f * ImGui::GetIO().DisplaySize.y);
        ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), ImVec2(FLT_MAX, highest));
        if (ImGui::BeginChild("Tree", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY,
                              ImGuiWindowFlags_HorizontalScrollbar))
        {
            drawNodeRow(scene, state, ROOT_NODE, reparent);
        }
        ImGui::EndChild();

        // Now that nothing is walking the tree, change it.
        if (reparent[0] != INVALID_NODE)
        {
            const std::string& node   = scene.GetNode(reparent[0]).name;
            const std::string& parent = scene.GetNode(reparent[1]).name;
            state.transformError = scene.Reparent(reparent[0], reparent[1]) ? ""
                : scene.IsInSubtree(reparent[1], reparent[0])
                    ? std::format("{} cannot hang on {}: that would be a loop.", node, parent)
                    : std::format("{} cannot hang on {}: to stay where it is, it would need a shear.", node, parent);
        }
        if (!state.transformError.empty()) { ImGui::TextWrapped("%s", state.transformError.c_str()); }
    }
    ImGui::End();
}
```

`uiPixels` and `clampUiPosition`, for the window's first place, are Chapter 9's.

In the demo's header, the panels' header, and after `m_scene`:

```cpp
#include "PillowFort/Scene/ScenePanels.h"
```

```cpp
    scene::SceneEditorState       m_editor;
```

In `Update`, the first step's `if`, and one line more in the third, above `drawCameraPanel`:

```cpp
    if (m_controls.Update(input.deltaSeconds, pose))
    {
        m_editor.transformError = m_scene.SetWorldTransform(cameraNode, pose) ? ""
            : "Camera move rejected: its parent makes the local pose unrepresentable as TRS.";
    }
```

```cpp
    scene::drawSceneHierarchy(m_scene, m_editor);
```

For the transfer: it would have to be told. The panel would go on editing whichever node
has that number now.

</details>

### Checkpoint 8: the tree

Regenerate, build, and run. (On a scaled display, maximize the window first, or the
lower end of the panel lies below the screen.) The tree is section 1's, with a ground,
two cameras and a ring. Drag **Moon** onto **Sun** and back onto **MoonOrbit**: the
buttons' work, without buttons. Drag **Sun** onto **Moon**, and read the sentence below
the tree. Then open **Boxes** by its arrow: the box grows, then it scrolls, and the
sentence stays in view. What does dragging **PlanetCamera** onto **Root** do to the view
through it?

<details>
<summary>Check your answer</summary>

It stands still from then on, at the place where it was let go. The planet leaves the
picture.

</details>

### The inspector, and angles over a quaternion

<a id="guarded-dragfloat3"></a>

Fields with three numbers are drags, and a drag's text box takes a typed "nan" as a
slider's does. So `DragFloat3` gets a guarded twin beside Chapter 9, section 6's
`sliderFloat`. In `DemoPanel.h`, after it:

```cpp
bool dragFloat3(const char*, float*, float = 1, float = 0, float = 0, const char* = "%.3f", ImGuiSliderFlags = 0);
```

In `DemoPanel.cpp`, after `sliderFloat`:

```cpp
bool dragFloat3(const char* label, float* value, float speed, float low, float high, const char* format,
                ImGuiSliderFlags flags)
{
    const float before[3] = { value[0], value[1], value[2] };
    return ImGui::DragFloat3(label, value, speed, low, high, format, flags)
        && keepFinite(value, before, 3, low <= high ? low : 0.0f);
}
```

Like `sliderFloat`, it puts the old numbers back. If the old number was not finite
either, it becomes `low`. But a drag need not have a range. The inspector's have none:
they leave both limits at 0, and `low` is then the 0 that we want. ImGui also reads
`low > high` as "no range". There `low` could be anything, so the number becomes 0.

Two fields of the inspector are harder than they look.

**The scale.** ImGui rounds a dragged number to what it shows, `%.3f`, so a drag through
zero can land exactly on 0. **Work it out:** which three functions compute an inverse that
this node's scale is in?

<details>
<summary>Check your answer</summary>

`Reparent`, for a new parent. `SetWorldTransform`, for the camera's parent. And Chapter
11, section 13's normal matrix, for the node itself. The first two refuse the infinities
they get, so nothing could be dropped onto that node any more. The third checks nothing,
and the shading turns to NaN. So the inspector must never let a scale be 0. A negative
scale is a mirror, and stays allowed.

</details>

**The rotation.** The node stores a quaternion, and nobody can type one. The inspector
shows three angles in degrees, by `glm::eulerAngles`, and makes a quaternion out of them
again, by `glm::quat(glm::vec3)`.

<a id="ch12-inspector"></a>

### Attempt CH12-inspector: every field of a node

Write `drawNodeInspector` in `ScenePanels.cpp`. It goes on in the same window, below the
tree: a second `ImGui::Begin("Scene")` in the same frame opens nothing new, it adds to what
is there. It edits the node that the hierarchy has picked. If none is picked, it says so.

- The name, by `ImGui::InputText`, which edits a fixed buffer of characters. (`Scene` gets
  `SetName(NodeIndex node, std::string name)`.) A checkbox, Visible.
- The local transform: translation, rotation in degrees, scale. No scale comes closer to
  0 than 0.001, from either side.
- What hangs on the node: the mesh's name with its counts of vertices and submeshes. Or
  the camera's field of view, by Chapter 10, section 12's slider, with a button that
  makes this camera the active one.
- Selecting a node must not mark it as changed. Only an edit does.

**First convert the rotation in the obvious way**, every frame: quaternion to angles, let
ImGui edit them, and back. Pick Box 1, and drag its middle angle, Y, slowly upwards from
0. Watch all three numbers when you come to 90. Can you get past it? Then find a way that
keeps them quiet.

**Acceptance:** Checkpoint 9.

**Transfer:** The moon's orbit turns by itself while you look at it in the inspector.
Which angles should the fields show then, and how does your code notice?

<details>
<summary>Hint 1: why the numbers jump</summary>

One rotation has more than one set of angles. A turn of 94° about Y may come back from
`glm::eulerAngles` as (180, 86, 180). It is the same turn, written differently. So Y
never gets past 90, and the other two jump.

</details>

<details>
<summary>Hint 2: do not ask again</summary>

The person who drags a number wants to see *that* number. Keep the three angles that you
show, between frames, and convert only from them to the quaternion.

</details>

<details>
<summary>Hint 3: when to ask again</summary>

When the node's rotation is not the one that your angles made: another node was picked,
or something else turned this one. So remember the quaternion, too, and the node.

</details>

<details>
<summary>Worked solution: the inspector</summary>

`SceneEditorState` gets three members after `transformError`, and `ScenePanels.h`
includes `<glm/glm.hpp>` and `<glm/gtc/quaternion.hpp>`:

```cpp
    // The inspector shows rotation as three angles, but the node stores a
    // quaternion. These are the angles last shown, and the quaternion they were
    // shown for - Chapter 12 section 9 says why both are kept.
    glm::vec3 eulerDegrees{ 0.0f };
    glm::quat eulerSource{ 0.0f, 0.0f, 0.0f, 0.0f };   // matches no real rotation: "nothing shown yet"
    NodeIndex eulerNode = INVALID_NODE;
```

```cpp
void drawNodeInspector(Scene& scene, SceneEditorState& state);    // the selected node, below the tree
```

`ScenePanels.cpp` includes `<cstdio>`, for `std::snprintf`:

```cpp
void drawNodeInspector(Scene& scene, SceneEditorState& state)
{
    if (ImGui::Begin("Scene"))   // the same window, below the tree
    {
        if (state.selected == INVALID_NODE || state.selected >= scene.NodeCount())
        {
            ImGui::TextWrapped("Click a row.");
        }
        else
        {
            const NodeIndex index = state.selected;
            const Node&     node  = scene.GetNode(index);

            // The index gives every node fields of its own: without it, ImGui hands a name or a number
            // that was left without Enter on to the node picked next.
            ImGui::PushID(static_cast<int>(index));

            // Name. ImGui edits a fixed buffer, not a std::string.
            char name[128];
            std::snprintf(name, sizeof(name), "%s", node.name.c_str());
            if (ImGui::InputText("Name", name, sizeof(name))) { scene.SetName(index, name); }

            bool visible = node.visible;
            if (ImGui::Checkbox("Visible", &visible)) { scene.SetVisible(index, visible); }

            // Translation and scale edit the local transform directly. EditLocal
            // only when something changed, so an untouched node is not marked dirty.
            ImGui::SeparatorText("Local transform");
            Transform local = node.local;
            bool      edited = false;
            edited |= debug_panels::dragFloat3("Translation", &local.translation.x, 0.05f);

            // Rotation: angles in the UI, a quaternion in the node. Re-derive the
            // angles only when the quaternion changed from outside - another
            // node selected, an animation, a controller - never from our own
            // edit, so the numbers being dragged stay the numbers shown.
            if (state.eulerNode != index || state.eulerSource != node.local.rotation)
            {
                state.eulerDegrees = glm::degrees(glm::eulerAngles(node.local.rotation));
                state.eulerSource  = node.local.rotation;
                state.eulerNode    = index;
            }
            if (debug_panels::dragFloat3("Rotation (deg)", &state.eulerDegrees.x, 0.5f))
            {
                local.rotation    = glm::quat(glm::radians(state.eulerDegrees));
                state.eulerSource = local.rotation;
                edited = true;
            }

            if (debug_panels::dragFloat3("Scale", &local.scale.x, 0.01f))
            {
                // Never exactly 0, which a drag reaches by rounding to "%.3f": a node scaled to
                // nothing has no inverse, and Reparent, SetWorldTransform, and the normal matrix
                // all take one. 0.001 is the smallest the field shows. A negative scale, a
                // mirror, is fine.
                for (int axis = 0; axis < 3; ++axis)
                {
                    if (local.scale[axis] > -0.001f && local.scale[axis] < 0.001f)
                    {
                        local.scale[axis] = local.scale[axis] < 0.0f ? -0.001f : 0.001f;
                    }
                }
                edited = true;
            }
            if (edited) { scene.EditLocal(index) = local; }

            if (node.mesh != NO_COMPONENT)
            {
                const Mesh& mesh = scene.GetMesh(node.mesh);
                ImGui::SeparatorText("Mesh");
                ImGui::Text("%s: %zu vertices, %zu submesh(es)", mesh.name.c_str(),
                            mesh.data.vertices.size(), mesh.data.submeshes.size());
            }

            if (node.camera != NO_COMPONENT)
            {
                Camera& camera = scene.GetCamera(node.camera);
                ImGui::SeparatorText("Camera");
                float fovDegrees = glm::degrees(camera.verticalFov);
                if (debug_panels::sliderFloat("Vertical FOV", &fovDegrees, 20.0f, 120.0f, "%.0f deg", ImGuiSliderFlags_AlwaysClamp))
                {
                    camera.verticalFov = glm::radians(fovDegrees);
                }
                if (index != scene.ActiveCamera() && ImGui::Button("Look through this camera"))
                {
                    scene.SetActiveCamera(index);
                }
            }
            ImGui::PopID();
        }
    }
    ImGui::End();
}
```

`Scene` gets, beside `SetVisible`:

```cpp
    void        SetName(NodeIndex node, std::string name);
```

```cpp
void Scene::SetName(NodeIndex node, std::string name)
{
    assert(node < m_nodes.size());
    m_nodes[node].name = std::move(name);
}
```

In the demo's `Update`, after the hierarchy, and the checkbox "Planet" goes:

```cpp
    scene::drawNodeInspector(m_scene, m_editor);
```

**Angles have a second weakness.** Near 90° on the middle one, the other two turn about
the same axis (gimbal lock, Chapter 10, section 3), and the way through the quaternion
may exchange them. The remembered angles hide that, as long as you are the one who turns
the node.

For the transfer: the current ones, made new in every frame. The orbit's quaternion is
never the one that was remembered.

</details>

### Front faces under live transforms

Pick **Boxes**, Ctrl+click its Scale X, type −1, and press Enter. The ring is mirrored.
Look at one box closely: it is drawn inside out. You know that picture from Chapter 11,
section 8.

**Work it out.** A mesh's triangles are counter-clockwise, and that does not change.
What does, and which number of section 5 tells you? The mirror is on "Boxes", not on the
box. Which matrix do you ask?

<details>
<summary>Check your answer</summary>

A mirror turns the winding round on its way to the screen. The sign of the determinant
says whether a matrix does that. Ask the item's *world* matrix: it holds every mirror
from the root down, and two of them cancel.

</details>

<a id="ch12-live-mirror"></a>

### Attempt CH12-live-mirror: keep facing correct when an ancestor changes

Change `SceneRenderer::RecordDraws` so that a mirrored object looks right, whichever
node carries the mirror, and from the same frame on. Chapter 11's Flip front face must
still turn everything round, mirrored or not.

**Acceptance:** The ring looks right with a Scale X of 1 and of −1, and while you drag
from one to the other. Call `SetFrontFaceFlipped(true)` in this demo's `Record` for one
run: every box is inside out, mirrored or not. In the Meshes demo, Flip front face does
what it did.

**Transfer:** Set Scale X to −1 on Boxes *and* on Box 1. What is the determinant's sign
for Box 1 now, and for Box 2?

<details>
<summary>Hint 1: where the front face is set</summary>

Chapter 11 sets it once for the whole list. A list can now hold mirrored and ordinary
items, so the choice belongs to each item.

</details>

<details>
<summary>Hint 2: also for double-sided meshes</summary>

They are never culled, but the fragment shader asks `gl_FrontFacing` which way to turn
the normal. So set the front face for every item that is drawn.

</details>

<details>
<summary>Hint 3: two reasons to flip</summary>

The mirror flips, and the switch flips. Two flips cancel. So clockwise is the front
exactly when one of the two is true and the other is not.

</details>

<details>
<summary>Worked solution: the front face of each item</summary>

In `RecordDraws`, take out the `vkCmdSetFrontFace` above the loop. After the checks of
an item's mesh and submesh:

```cpp
        const bool mirrored = glm::determinant(glm::mat3(item.world)) < 0.0f;
        vkCmdSetFrontFace(commandBuffer, mirrored != m_frontFaceFlipped ? VK_FRONT_FACE_CLOCKWISE
                                                                       : VK_FRONT_FACE_COUNTER_CLOCKWISE);
```

The indices of the mesh stay as they are. An importer that turned them round once, at
load time, would be wrong as soon as somebody changed a scale. Chapter 19, which draws
many items with one call, keeps mirrored and ordinary ones apart for this reason.

For the transfer: positive for Box 1, whose two mirrors cancel, and negative for Box 2.

The complete renderer, with Chapter 19's version of this choice, is
the reference's `Source/PillowFort/VulkanGraphics/SceneRenderer.cpp`.

</details>

### Checkpoint 9: every node, edited live

Build and run.

- Drag Sun's Translation X: the planet, the moon and the planet's camera go with it. Set
  all three of its scales to 2, and the whole system doubles.
- Drag Sun's Scale Y slowly down through 0. The field never stays at 0: it says 0.001 there.
- Type a new name for Moon, and click Planet without pressing Enter. Then do the same
  with a number in Moon's Translation X. If Planet now has the name or the number, ImGui
  takes the fields for the same ones at every node (`PushID`, section 5). Without Enter,
  the number itself is lost.
- Give Box 4 the name Box 3, too, and point at one of the two rows. If ImGui warns about
  a conflicting ID, the rows take theirs from the name.
- Pick Box 1, and drag Rotation Y all the way round. The other two numbers stay at 0.
- Untick Visible on Boxes: sixteen boxes vanish.
- Drag Moon onto Sun, and compare its Translation before and after.
- Type 2 into Ground's Scale X, press Enter, and drag Box 2 onto Ground. Box 2 is turned
  by 22.5°, so this would need a shear. The hierarchy refuses, and nothing has changed.
- One mistake does not show in the picture: a node that is marked as changed because you
  picked it. Put Checkpoint 1's extra log line back for one run, and untick Animate.
  Picking nodes must log nothing.

---

## 10. Culling on the CPU

Every visible mesh is in the list, whether the camera can see it or not. Turn away from
the sun, and all twenty are still drawn. **Frustum culling** leaves out a mesh whose
bounding box lies completely outside the camera's view volume, the **frustum**: a
pyramid without its tip. It is the cheapest large saving a renderer has. Chapter 19 uses
this test for thousands of trees, and Chapter 26 moves it to the GPU, for blades of
grass.

It takes three things: a box round each mesh, the frustum as six planes, and a test of
one against the other. **This is `Source/PillowFort/Scene/Bounds.h`:**

```cpp
// Source/PillowFort/Scene/Bounds.h
#pragma once

#include "PillowFort/Scene/MeshData.h"

#include <glm/glm.hpp>

#include <array>
#include <limits>

namespace pf::scene {

// An axis-aligned bounding box. The defaults are an "empty" box - min above
// max - that growing by any point turns into that point.
struct Aabb
{
    glm::vec3 min{ std::numeric_limits<float>::max() };
    glm::vec3 max{ std::numeric_limits<float>::lowest() };
};

Aabb computeBounds(const MeshData& mesh);                           // around every vertex
Aabb transformBounds(const Aabb& local, const glm::mat4& world);    // a box around the moved box

// Six planes, each (normal, distance) with the normal pointing INTO the
// frustum: a point p is inside a plane when dot(normal, p) + distance >= 0.
struct Frustum
{
    std::array<glm::vec4, 6> planes;   // left, right, top, bottom, near, far (Vulkan's y points down)
};

Frustum frustumFromViewProjection(const glm::mat4& viewProjection);   // world-space planes
bool    intersects(const Frustum& frustum, const Aabb& box);          // false only if surely outside

} // namespace pf::scene
```

### A box around a mesh

An axis-aligned bounding box has its sides parallel to the axes, so two corners say
everything. The box of a mesh is computed once, in the mesh's own space, when the mesh
is added.

The test happens in the world, so the box has to follow its node. **Work it out** for
one box: 4 wide and 2 high, centred on the origin, turned by 45° about Z. How large is
the smallest axis-aligned box around it? Do not transform its corners. Take its two
half-axes, (2, 0) and (0, 1), and ask how far each one reaches along X after the turn.

<details>
<summary>Check your answer</summary>

![A box 4 by 2, turned 45 degrees about Z, inside the axis-aligned box around it, 4.24 square. Its half-axes, (0.707, 0.707) times 2 and (-0.707, 0.707) times 1, reach 1.41 and 0.71 along X: 2.12 in all.](images/box-around-a-turned-box.svg)

The half-axes are `(1.41, 1.41)` and `(−0.71, 0.71)` now. Along X they reach 1.41 and
0.71, without the sign, because a box reaches out on both sides. Together that is 2.12,
so the new box is 4.24 wide. It is as high.

In general: the centre moves like a point. The new half-size is the sum of the matrix's
three axis columns, each made positive and multiplied by the old half-size along that
axis.

</details>

### Six planes from one matrix

> **Jump:** Until now a matrix has been something that a point is multiplied by. Here
> its **rows** are read on their own, and each one is a *plane*. Two ideas make that
> work: a plane can be written as four numbers, and multiplying by a matrix is one dot
> product for each row.

**A plane as four numbers.** Write a plane as `(a, b, c, d)`. `(a, b, c)` is its
**normal**, the direction it faces. For a point `p`, the value `dot(normal, p) + d` is
zero on the plane, positive on the side it faces, and negative behind it. If the normal
has length 1, the value is the distance. (Testing a box does not need that. Testing a
sphere by its radius does, in Chapter 22.) `(1, 0, 0, −2)` is the wall `x = 2`, facing
+X:

![The plane (1, 0, 0, -2) is the wall x = 2, facing +X along its normal (1, 0, 0). The point (1, 0, 0) gives 1·1 - 2 = -1, behind it; the point (3, 0, 0) gives 1·3 - 2 = 1, in front of it.](images/a-plane-as-four-numbers.svg)

**Rows as planes.** Chapter 10, section 2 read the projection by rows: the clip
coordinate `x` is row 0, dotted with `(p, 1)`, and so on up to `w`, which is row 3. Four
numbers, dotted with `(p, 1)`: that is how a plane is evaluated. So every row of a
matrix is a plane, and so is every sum of rows.

After the divide, a point is on screen when `−1 ≤ x/w ≤ 1`, the same for `y`, and
`0 ≤ z/w ≤ 1`. In front of the camera `w` is positive, so you may multiply by it:

```text
-w <= x <= w        -w <= y <= w        0 <= z <= w
```

**Work it out.** `M` is the view-projection matrix, so `x`, `y`, `z` and `w` are rows of
`M` dotted with a world point. Take the first of the six, `−w ≤ x`. Bring it into the
form "something is at least 0". Which rows make that plane, and which way does it face?
Then write down the other five. One of them is a single row. Which?

<details>
<summary>Check your answer</summary>

`x + w ≥ 0`, so the plane is **row 3 + row 0**, and it faces the visible side. The six
are row 3 + row 0, row 3 − row 0, row 3 + row 1, row 3 − row 1, **row 2**, and row 3 −
row 2.

The single one is the near plane, because Vulkan's depth starts at 0. OpenGL's starts at
−1, so its books write row 3 + row 2 there. With our projection that would put the near
plane at about half its distance, and a box between the two would be drawn for nothing.
Nobody would notice.

</details>

<a id="ch12-frustum"></a>

### Attempt CH12-frustum: draw only what the camera can see

Write the four functions in `Source/PillowFort/Scene/Bounds.cpp`.

- `frustumFromViewProjection` makes the six planes face inwards and gives them unit normals.
- `intersects` is false only if the box is *surely* outside: completely behind one of
  the planes. Ask for the corner that lies farthest along the plane's normal. You do not
  have to find it: how far does the box reach in that direction?

**Try them before you use them.** Regenerate, and let the program check them for one
run, at the top of `main`. The turned box of this section has to come out 4.24 wide and
high. Then take a camera at the origin that looks along −Z, with a field of view of 90°
and an aspect of 1, and cubes of 1 m at (0, 0, −5), (0, 0, 5), (10, 0, −5), (5, 0, −5)
and (0, 0, −600). Which of them does it see? Say it first.

<details>
<summary>One way to write it, and the answer</summary>

```cpp
// Main.cpp, file scope, for this one run: a turned box, and five cubes before a camera at the origin.
static void checkBounds()
{
    const glm::quat   turn = glm::angleAxis(glm::radians(45.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    const scene::Aabb box  = scene::transformBounds({ .min = { -2.0f, -1.0f, 0.0f }, .max = { 2.0f, 1.0f, 0.0f } }, glm::mat4_cast(turn));
    Log::info(std::format("the turned box: {:.2f} wide, {:.2f} high", box.max.x - box.min.x, box.max.y - box.min.y).c_str());

    const scene::Camera  camera{ .verticalFov = glm::radians(90.0f) };
    const scene::Frustum frustum = scene::frustumFromViewProjection(camera.Projection(1.0f));   // its view is the identity
    for (const glm::vec3 at : { glm::vec3(0, 0, -5), glm::vec3(0, 0, 5), glm::vec3(10, 0, -5), glm::vec3(5, 0, -5), glm::vec3(0, 0, -600) })
    {
        const bool seen = scene::intersects(frustum, { .min = at - 0.5f, .max = at + 0.5f });
        Log::info(std::format("a cube at ({}, {}, {}): {}", at.x, at.y, at.z, seen ? "seen" : "left out").c_str());
    }
}
```

`Main.cpp` includes `PillowFort/Scene/Bounds.h` and `PillowFort/Scene/Camera.h`, and
calls `checkBounds()`.

It sees the first cube and the fourth. The second is behind the camera, the third
outside on the right, and the last beyond the far plane, at 500 m. The fourth lies
across the edge: 5 m away, the picture reaches 5 m to each side. A box is drawn if any
part of it may be seen.

</details>

Then use them.

- `Mesh` gets `Aabb bounds;`, computed in `AddMesh`.
- `CollectDraws` takes a frustum, or null for "leave nothing out", and says how much it did:

```cpp
struct DrawListStats
{
    uint32_t considered = 0;   // submeshes of visible nodes
    uint32_t culled     = 0;   // of those, outside the frustum
};
```

```cpp
    DrawListStats CollectDraws(std::vector<DrawItem>& out, const Frustum* frustum) const;
```

- What about the children of a node whose mesh is outside?
- The demo makes the frustum from the camera it looks through. For that it needs the
  window's shape, which `Resize` is told.
- The panel gets two checkboxes, Frustum culling and Freeze frustum, and a line with the
  two counts: "Prepared cull: 0 / 20". A frozen frustum stays where it is while the
  camera moves on.

**Acceptance:** Checkpoint 10.

**Transfer:** The test can say "maybe visible" for a box that is outside. Where would
such a box stand? Why is that mistake harmless, and the opposite one not?

<details>
<summary>Hint 1: a row in GLM</summary>

GLM indexes `[column][row]`. Row `i` is `(M[0][i], M[1][i], M[2][i], M[3][i])`.

</details>

<details>
<summary>Hint 2: how far a box reaches</summary>

The same idea as before: the sum of the half-sizes, each multiplied by the *absolute*
value of the normal's component along that axis. That is `dot(abs(normal), extents)`.

</details>

<details>
<summary>Hint 3: the children</summary>

A hidden node hides its children, but a culled one does not: a child's box is not inside
its parent's. So the walk goes on.

</details>

<details>
<summary>Worked solution: <code>Bounds.cpp</code>, and a shorter list</summary>

`Bounds.cpp` includes its header and `<cmath>`:

```cpp
Aabb computeBounds(const MeshData& mesh)
{
    Aabb box;
    for (const Vertex& vertex : mesh.vertices)
    {
        box.min = glm::min(box.min, vertex.position);
        box.max = glm::max(box.max, vertex.position);
    }
    return box;
}
```

```cpp
Aabb transformBounds(const Aabb& local, const glm::mat4& world)
{
    // Centre and half-size: the centre moves like a point, the half-size by the axes' absolute values.
    const glm::vec3 centre  = 0.5f * (local.min + local.max);
    const glm::vec3 extents = 0.5f * (local.max - local.min);

    const glm::vec3 worldCentre = glm::vec3(world * glm::vec4(centre, 1.0f));
    const glm::mat3 axes(world);
    const glm::vec3 worldExtents = glm::abs(axes[0]) * extents.x
                                 + glm::abs(axes[1]) * extents.y
                                 + glm::abs(axes[2]) * extents.z;
    return Aabb{ .min = worldCentre - worldExtents, .max = worldCentre + worldExtents };
}
```

```cpp
Frustum frustumFromViewProjection(const glm::mat4& viewProjection)
{
    // Each plane is a sum or difference of rows of M (section 10). GLM stores
    // columns, so row i is (M[0][i], M[1][i], M[2][i], M[3][i]).
    const auto row = [&](int i) {
        return glm::vec4(viewProjection[0][i], viewProjection[1][i], viewProjection[2][i], viewProjection[3][i]);
    };

    Frustum frustum{ .planes = {
        row(3) + row(0),   // left:   x >= -w
        row(3) - row(0),   // right:  x <=  w
        row(3) + row(1),   // y >= -w (the top of the screen: Vulkan's y points down)
        row(3) - row(1),   // y <=  w
        row(2),            // near:   z >= 0 - not row3 + row2, which is OpenGL's z >= -w
        row(3) - row(2),   // far:    z <= w
    } };

    // Unit normals, so dot(normal, p) + distance is a real distance in metres.
    for (glm::vec4& plane : frustum.planes)
    {
        plane /= glm::length(glm::vec3(plane));
    }
    return frustum;
}
```

```cpp
bool intersects(const Frustum& frustum, const Aabb& box)
{
    const glm::vec3 centre  = 0.5f * (box.min + box.max);
    const glm::vec3 extents = 0.5f * (box.max - box.min);
    for (const glm::vec4& plane : frustum.planes)
    {
        // How far the box reaches towards the plane's normal, and where its
        // centre is. If even the nearest corner is behind the plane, the whole
        // box is outside the frustum.
        const glm::vec3 normal(plane);
        const float     reach    = glm::dot(glm::abs(normal), extents);
        const float     distance = glm::dot(normal, centre) + plane.w;
        if (distance + reach < 0.0f)
        {
            return false;
        }
    }
    return true;   // inside or crossing every plane: possibly visible
}
```

In `Scene.h`, which includes `Bounds.h`, `Mesh` gets a line, and `DrawListStats` goes
above the class. The private walk takes the frustum and the counts along:

```cpp
    Aabb        bounds;   // in the mesh's own space
```

```cpp
    void CollectSubtree(NodeIndex node, std::vector<DrawItem>& out, const Frustum* frustum,
                        DrawListStats& stats) const;
```

```cpp
uint32_t Scene::AddMesh(std::string name, MeshData data)
{
    const Aabb bounds = computeBounds(data);
    m_meshes.push_back(Mesh{ .name = std::move(name), .data = std::move(data), .bounds = bounds });
    return static_cast<uint32_t>(m_meshes.size() - 1);
}
```

```cpp
DrawListStats Scene::CollectDraws(std::vector<DrawItem>& out, const Frustum* frustum) const
{
    out.clear();
    DrawListStats stats;
    CollectSubtree(ROOT_NODE, out, frustum, stats);
    return stats;
}
```

```cpp
void Scene::CollectSubtree(NodeIndex index, std::vector<DrawItem>& out, const Frustum* frustum,
                           DrawListStats& stats) const
{
    const Node& node = m_nodes[index];
    if (!node.visible) { return; }   // and nothing below it either

    if (node.mesh != NO_COMPONENT)
    {
        const Mesh&    mesh  = m_meshes[node.mesh];
        const uint32_t parts = static_cast<uint32_t>(mesh.data.submeshes.size());
        stats.considered += parts;

        // Culled as a whole: the bounds are the mesh's, not each submesh's.
        if (frustum != nullptr && !intersects(*frustum, transformBounds(mesh.bounds, node.world)))
        {
            stats.culled += parts;
        }
        else
        {
            for (uint32_t submesh = 0; submesh < parts; ++submesh)
            {
                out.push_back(DrawItem{ .world    = node.world,
                                        .mesh     = node.mesh,
                                        .submesh  = submesh,
                                        .material = mesh.data.submeshes[submesh].materialIndex });
            }
        }
    }

    for (const NodeIndex child : node.children)
    {
        CollectSubtree(child, out, frustum, stats);
    }
}
```

In `SceneGraphDemo.h`, which includes `Bounds.h`, after `m_draws` and after `m_animate`:

```cpp
    scene::DrawListStats          m_stats;
    scene::Frustum                m_frustum{};
    VkExtent2D                    m_extent{ 1, 1 };    // from Resize: the aspect ratio for culling
```

```cpp
    bool                          m_culling       = true;
    bool                          m_freezeFrustum = false;
```

`Resize` keeps the window's size, because `Update` runs before `Record` is handed the
targets:

```cpp
InitializationResult SceneGraphDemo::Resize(const vulkan_graphics::SceneTargets& targets)
{
    m_extent = targets.extent;   // Update builds the culling frustum before Record sees the targets
    return InitializationResult::success();
}
```

In `Update`, in place of the call of `CollectDraws`:

```cpp
    const scene::Node&   viewer = m_scene.GetNode(m_scene.ActiveCamera());
    const scene::Camera& camera = m_scene.GetCamera(viewer.camera);
    const float          aspect = static_cast<float>(m_extent.width) / static_cast<float>(m_extent.height);
    const glm::mat4      viewProjection = camera.Projection(aspect) * scene::viewMatrix(viewer.world);
    if (!m_freezeFrustum) { m_frustum = scene::frustumFromViewProjection(viewProjection); }
    m_stats = m_scene.CollectDraws(m_draws, m_culling ? &m_frustum : nullptr);
```

In `DrawPanel`, after Animate, and after the count of draws:

```cpp
        ImGui::Checkbox("Frustum culling", &m_culling);
        ImGui::Checkbox("Freeze frustum", &m_freezeFrustum);
```

```cpp
        ImGui::Text("Prepared cull: %u / %u", m_stats.culled, m_stats.considered);
```

For the transfer: beside an edge of the frustum. One part of the box is in front of the
left plane, another part is in front of the top one, and no part is in front of both. It
is drawn and nobody sees it, which costs a little. A box that is thrown away although it
is visible is a hole in the picture.

</details>

### Checkpoint 10: only what the camera sees

Take the check out of `main`, build, and run. With everything in view, "Prepared cull"
says 0 / 20. Take the fly controller and turn away from the sun. The first number rises,
the second stays at 20, and nothing is missing from the picture. To be sure, untick
Frustum culling, and tick it again: the picture must not change.

That is the trouble with culling: when it works, there is nothing to see. So turn until
you see two or three boxes, tick **Freeze frustum**, and then turn back or fly away. Now
you see from outside what was drawn for the frozen view. What is cut off, and what is
not?

<details>
<summary>Check your answer</summary>

Whole objects are missing, never parts of one. The ground is always there, or all of it
is gone: it is one mesh, with one box.

</details>

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| A crash or garbage while nodes are added, or nodes that are never drawn | A `Node&` or `Node*` held across `AddNode`, which moved the vector (section 3) |
| The planet does not move, though its orbit turns | The factors are swapped: `local * parent` instead of `parent * local` (section 4) |
| Children lag one frame behind their parent | A child's matrix is computed before its parent's: a plain loop over the nodes, after one got a new parent (section 4) |
| Everything you move shows one frame late | The world update ran before the edit (section 8) |
| An edit does nothing | The transform was changed without `EditLocal`, so the node was never marked (section 3) |
| Draws have the wrong mesh or color | Meshes or materials were uploaded in another order than the scene's (section 4) |
| Through a camera under a scaled parent, near or far things are cut away, or the picture is stretched | The view is `glm::inverse(world)` instead of `viewMatrix(world)` (Chapter 10, section 4) |
| A camera on the planet falls behind while you steer it | The orbits turned before the controllers asked where the camera is (section 8) |
| Controllers fight a parent that turns | They wrote the local transform as if it were the pose in the world (section 5) |
| The first drag after you choose another camera throws the view away | The orbit still has the old camera's target: `Retarget` is missing (section 5) |
| With Orbit, a place that you type for the active camera is lost at the next drag | No mistake: the orbit turns round its old target. Choose Fly, type the place, and choose Orbit again, which looks for a new one (section 5) |
| A node jumps when it gets a new parent | `Reparent` kept the local transform, or the world matrices were not up to date (section 7) |
| Half the scene vanishes after a drag in the hierarchy, and its rows with it | A loop in the tree: the check with `IsInSubtree` is missing (section 7) |
| The Scene window is a narrow strip without a tree | It has no size, and the child window takes its width from it (section 9) |
| When a node is dropped, the tree flickers for one frame, or the program crashes | `Reparent` ran inside the walk instead of after it (section 9) |
| A name or a number typed for one node turns up on the next one | To ImGui, the fields are the same ones at every node: `PushID` is missing, or its `PopID` comes too early (section 9) |
| The rotation fields jump while you drag | The angles are made from the quaternion in every frame (section 9) |
| A mirrored object is drawn inside out | The front face is chosen once for the list, or from the node's own matrix (section 9) |
| Nearly everything is gone, and comes back without Frustum culling | A plane has the wrong sign, and faces outwards (section 10) |
| Objects vanish at the edge of the screen while they are still partly visible | `transformBounds` or `intersects` lost an absolute value (section 10) |

---

## Exit check

- [ ] Switching to the other demos and back twenty times keeps every edit, brings no
      validation message, and closing the window raises no assertion.
- [ ] Look through PlanetCamera and resize the window. The picture keeps its
      proportions, and nothing vanishes at its edges.
- [ ] Turn the ring by its node, mirror it, and hang the sun on one of the boxes. You
      can say for each step which matrices were computed again.

The finished program has a prepared exercise for this chapter, `ch12-hierarchy`: its `Scene` with
one mistake to find, and a test for the rules of the tree that needs no window.
([Working a prepared exercise](ReferenceSolutions.md#working-a-prepared-exercise) says how to start it.)

Next in this chapter: [Sections 11 to 13 — Picking in the picture](SceneGraphPicking.md).
