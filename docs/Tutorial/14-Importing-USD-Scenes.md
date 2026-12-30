# 14 — Importing USD Scenes

**Goal:** a USD file, written by hand or by Blender, becomes a tree of nodes in your
scene. It is drawn the right way up, at the right size, with its faces outward, and
through its own camera. A new demo, the USD viewer, opens any such file.

### Checkpoint route

You begin with a viewer that gets nearly everything wrong. Every section after that
repairs something that you can see.

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, end of section 1 | A node for every prim, spheres and cubes, a first viewer | The file's tree in the panel, and a picture that is not right yet |
| 2, end of section 3 | The file's own axes and units; where each prim is | Two very different files that make the same picture |
| 3, end of section 6 | Which side is the front, and the lens | The scene through its own camera |
| 4, end of section 8 | What the importer leaves out, and that it says so | The numbers that the file must give |
| 5, end of section 9 | The viewer: a list of files, `--scene`, the sun | Any file by its name |
| [6, end of section 10](#usd-hierarchy-checkpoint) | Another file while the program runs | One click, and a broken file that changes nothing |
| 7, end of section 11 | Polygons into triangles | Three cubes in a row, and a question |
| 8, end of section 12 | Normals, texture coordinates, shared vertices | The cubes alike, and a smooth gem |
| 9, end of section 14 | Parts of a mesh with a material of their own | The log names them |
| [10, end of section 15](#usd-polygons-checkpoint) | Nothing | A scene from Blender |

**ROADMAP:** step 15.

**Module:** `UsdImport` (`pf::usd_import`) gets `ImportUsdFile`. The demo is
`Source/PillowFort/Demos/UsdViewer/` (`pf::demos::usd_viewer`). `Main.cpp` changes a
little. The scenes in `Assets/Scenes/` are on the `start` branch already.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter)
lists what is taught here: up axis and units as one matrix (section 2), USD's
row vectors against GLM's columns (section 3), a lens's angle (section 6), and
Newell's method for a polygon's normal (section 12).

**Prerequisites:** Chapter 13, built and running: its words for what is in a file
(sections 7–10), `loadStage`, `logPrim`, and `toUtf8`. From earlier chapters:

- Chapter 12: the `Scene`'s functions; a matrix's columns, its determinant, and
  `tryTransformFromMatrix`, which refuses a shear (section 5); the front face chosen for
  each draw (section 9); how far away a ball just fits into the picture, and
  `WorldBounds` (section 13). Its demo is the one that this chapter starts from.
- Chapter 11: `MeshData` and `Submesh`, counter-clockwise front faces, `makeCube` and
  `makeUvSphere`, and the Meshes demo's "Flip front face", "Normals" and sun.
- Chapter 10: `Camera`, and `viewMatrix`, which ignores a scale.
- Chapter 9: [section 4](09-Demo-Harness.md#4-the-scene-part-chapter-8s-contract-now-across-a-boundary)
  (what every `Record` owes the scene target),
  [section 5](09-Demo-Harness.md#5-the-renderers-side) (`Setup` and `Teardown`, again and
  again), and [section 7](09-Demo-Harness.md#7-sandboxgame-the-list-the-picker-and-the-loop)
  (`LaunchSettings`, `--demo`, one line for each demo).

Section 1 adds files, so rerun `GenerateProjects.bat` there.

Chapter 13 read a file and printed it. Now you turn it into nodes, and nearly every line
of that converts something. A file follows the rules of the tool that wrote it, and your
engine has rules of its own:

| Question | The file (and Blender's) | Your engine | Section |
| --- | --- | --- | --- |
| Which way is up? | `upAxis`: Y or Z (Blender: Z) | +Y | 2 |
| How long is one unit? | `metersPerUnit` (Blender: 1, Maya: 0.01) | one metre | 2 |
| How is a transform written? | a list of operations; points are rows | one `Transform`; points are columns | 3 |
| Which side is the front? | counter-clockwise, unless it says `leftHanded` | counter-clockwise | 4 |
| What is a lens? | focal length and size of the film | an angle | 6 |
| What is a face? | a polygon with any number of corners | a triangle | 11 |
| How many normals has a mesh? | one per face, point or corner | one per vertex | 12 |
| Where is texture coordinate (0, 0)? | bottom left | top left | 12 |
| Which material does a face have? | a list of faces for each material | a range of indices | 13 |

---

<a id="usd-hierarchy"></a>

# Part 1 — The hierarchy (sections 1–10)

At the end of this part the viewer opens every file that is made of cubes, spheres and
cameras. Meshes with points of their own are Part 2.

## 1. A node for every prim

This is `Assets/Scenes/Basics.usda`, the scene for the whole part:

```text
#usda 1.0
(
    defaultPrim = "World"
    metersPerUnit = 1
    upAxis = "Y"
)

def Xform "World"
{
    def Camera "Camera"
    {
        float focalLength = 24
        float verticalAperture = 24
        float2 clippingRange = (0.1, 100)
        double3 xformOp:translate = (0, 1.5, 6)
        float xformOp:rotateX = -10
        uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:rotateX"]
    }

    def Cube "Ground"
    {
        double size = 1
        double3 xformOp:translate = (0, -0.05, 0)
        float3 xformOp:scale = (10, 0.1, 10)
        uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:scale"]
    }

    def Xform "Turntable"
    {
        float xformOp:rotateY = 45
        uniform token[] xformOpOrder = ["xformOp:rotateY"]

        def Cube "Box"
        {
            double size = 1
            double3 xformOp:translate = (-1.2, 0.5, 0)
            uniform token[] xformOpOrder = ["xformOp:translate"]
        }

        def Xform "Mirror"
        {
            double3 xformOp:translate = (1.2, 0, 0)
            float3 xformOp:scale = (-1, 1, 1)
            uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:scale"]

            def Sphere "Ball"
            {
                double radius = 0.6
                double3 xformOp:translate = (0, 0.6, 0)
                uniform token[] xformOpOrder = ["xformOp:translate"]
            }
        }
    }
}
```

**Predict:** three prims in it have a shape. How large is each, if you leave out every
line with `xformOp`? And what would you see then?

<details>
<summary>Check your answer</summary>

A cube with an edge of 1 (`Ground`), another one (`Box`), and a ball with a radius of 0.6.
Without their transforms all three sit on the origin. You would see one cube, because the
two are the same, and the ball sticking out in the middle of each side: 0.6 is more than
half an edge.

</details>

That is your first checkpoint. The rest of Part 1 takes the heap apart.

TinyUSDZ could do more of the work. *Tydra* has a converter that turns a whole stage into
flat arrays: triangles, materials, textures, cameras, and a tree of matrices. But it
leaves the axes, the units, the winding and the origin of the texture coordinates as the
file has them. **Work it out:** would you use it?

<details>
<summary>Check your answer</summary>

It has its points: it can cut polygons that section 11's simple method gets wrong. But
nearly everything in the table above would still be your work. And you would hold every
scene twice, once in the converter's form and once in your own. So this chapter goes
through the stage itself, as `logPrim` does, and asks Tydra only for single things.

</details>

<a id="ch14-walk"></a>

### Attempt CH14-walk: the file's tree in your scene

**The importer.** `UsdImport.h` includes `"PillowFort/Scene/Scene.h"` and gets a second
function. Its comment promises more than the first version will keep:

```cpp
// Chapter 14: append the file to `scene` as one new subtree - a node named after
// the file under ROOT_NODE, and below it one node per imported prim. Everything
// appended is already in the engine's conventions: +Y up, metres, counter-
// clockwise front faces, UV origin top-left. If the scene has no active camera,
// the file's first accepted camera becomes it. Fails, appending nothing, when the file is
// missing or does not parse; prims it cannot import are skipped with a warning.
InitializationResult ImportUsdFile(const std::filesystem::path& file, scene::Scene& scene);
```

- It opens the file with `loadStage` and adds a node for the file, named after it without
  the ending (`file.stem()`). Below that comes one node for every prim, in the file's
  order. No transforms yet.
- A helper at file scope, `importPrim`, does one prim and then its children.
- `prim.as<tinyusdz::GeomSphere>()` gives you a pointer if the prim is a sphere, and
  `nullptr` if it is anything else. `GeomCube` is the cube. A value is read like this:

  ```cpp
  double radius = 1.0;   // USD's default; the library's own is 2
  if (!sphere->radius.is_value_empty()) { sphere->radius.get_value().get_default(&radius); }   // what the file says
  ```

  A cube has a `size`, the length of its edge. If the file says nothing, `get_value()` answers
  with a default of the library's own. For a cube that is 2, as in USD, so there you need not
  ask. For a ball it is 2 as well, where USD says 1. That is why the second line asks first:
  `is_value_empty()` is true if the file gives no number, and then your own 1 stays.
- Chapter 11 makes the meshes. `UsdImport.cpp` includes `"PillowFort/Scene/MeshGenerators.h"`.

**The viewer.** Copy the Scene graph demo to `Demos/UsdViewer/` and rename it: class
`UsdViewerDemo`, namespace `pf::demos::usd_viewer`, `Name()` "USD viewer". Take out what
made the solar system: `withMaterial`, `BuildScene`, both orbits and their angles, the
animation, and "Freeze frustum". What stays works for any scene. Then:

- The constructor only chooses the orbit controller. The scene comes from the file, in
  `Setup`. Why there? And `Setup` runs again each time someone chooses this demo again
  (Chapter 9, section 5). What must not happen then?
- The file is `Assets/Scenes/Basics.usda` beside the executable. Three helpers at file
  scope do that part: `scenesDirectory()`; `loadScene(file, scene)`, which imports, adds a
  camera if there is none, and updates the world transforms; and `addCameraIfMissing`.
- `addCameraIfMissing(scene)`. Many files have no camera, and your importer does not read
  any yet. The new camera is a child of the root. It looks from above and one side (yaw
  30°, pitch −20°) at the middle of everything, from so far away that the ball round it
  just fits into the default lens. Its near plane is at a hundredth of that ball's radius,
  its far plane at a hundred times it. Think of a file without any shape, too.

In `Main.cpp` the demo is registered after the Scene graph. Chapter 13's call and its two
includes go. `LogUsdPrimTree` stays in the module: when an import looks wrong, it shows
what was in the file.

**Acceptance:** Checkpoint 1.

**Transfer:** let the viewer open `BlenderScene.usdc` for one run. Predict what is in the
tree, and what is in the picture.

<details>
<summary>Hint 1: Chapter 13's walk, with a node in place of a line</summary>

`logPrim` told each child how deep it is. `importPrim` tells it which node is its parent.
`AddNode` returns exactly that.

</details>

<details>
<summary>Hint 2: importing once</summary>

`Setup` may fail and say why, a constructor may not. An import that ran again would
put the whole file into the scene once more, beside the first. A scene that nothing has been
imported into has exactly one node, its root.

</details>

<details>
<summary>Hint 3: the camera's place</summary>

`WorldBounds(ROOT_NODE)`, after `UpdateWorldTransforms`, is the box round everything. Half
its diagonal is the ball's radius *r*, and with a lens of 60° the ball fits from a distance
of *r* / sin 30° (Chapter 12, section 13). `pose.Forward()` says where the camera looks, so
it stands that far *behind* the middle. A box round nothing has `min` above `max`.

</details>

<details>
<summary>Worked solution: the first walk and the first viewer</summary>

`UsdImport.cpp`, above the namespace, after `logPrim`:

```cpp
// File scope, above the namespace block: one prim, then its children.
static void importPrim(pf::scene::Scene& scene, const tinyusdz::Prim& prim, pf::scene::NodeIndex parent)
{
    const pf::scene::NodeIndex node = scene.AddNode(prim.element_name(), parent);
    if (const auto* sphere = prim.as<tinyusdz::GeomSphere>())
    {
        double radius = 1.0;   // USD's default; the library's own is 2
        if (!sphere->radius.is_value_empty()) { sphere->radius.get_value().get_default(&radius); }
        scene.SetMesh(node, scene.AddMesh(prim.element_name(), pf::scene::makeUvSphere(static_cast<float>(radius))));
    }
    else if (const auto* cube = prim.as<tinyusdz::GeomCube>())
    {
        double size = 2.0;
        cube->size.get_value().get_default(&size);
        scene.SetMesh(node, scene.AddMesh(prim.element_name(), pf::scene::makeCube(static_cast<float>(size))));
    }

    for (const tinyusdz::Prim& child : prim.children())
    {
        importPrim(scene, child, node);
    }
}
```

and inside it, at the end:

```cpp
InitializationResult ImportUsdFile(const std::filesystem::path& file, scene::Scene& scene)
{
    tinyusdz::Stage stage;
    if (auto result = loadStage(file, stage); !result) { return result; }

    const scene::NodeIndex fileNode = scene.AddNode(toUtf8(file.stem()));
    for (const tinyusdz::Prim& root : stage.root_prims())
    {
        importPrim(scene, root, fileNode);
    }
    return InitializationResult::success();
}
```

`UsdViewerDemo.h` is the Scene graph demo's header without the lines named above. The
`.cpp` begins with these includes:

```cpp
#include "PillowFort/Demos/UsdViewer/UsdViewerDemo.h"

#include "PillowFort/DebugPanels/DemoPanel.h"
#include "PillowFort/ErrorReporting/Log.h"
#include "PillowFort/UsdImport/UsdImport.h"
#include "PillowFort/VulkanGraphics/ExecutableFiles.h"
#include "PillowFort/VulkanGraphics/FrameData.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
```

and the helpers:

```cpp
// File scope, above the namespace block. Where the post-build step of Chapter 13
// puts the scenes: beside the executable, never relative to the working directory.
static std::filesystem::path scenesDirectory()
{
    return pf::vulkan_graphics::executableDirectory() / "Assets" / "Scenes";
}
```

```cpp
// File scope, above the namespace block. A file without a camera still has to be
// seen through something: add one that frames everything the file drew.
static void addCameraIfMissing(pf::scene::Scene& scene)
{
    if (scene.ActiveCamera() != pf::scene::INVALID_NODE) { return; }

    scene.UpdateWorldTransforms();
    const pf::scene::Aabb world  = scene.WorldBounds(pf::scene::ROOT_NODE);
    const bool            empty  = world.min.x > world.max.x;
    const glm::vec3       centre = empty ? glm::vec3(0.0f) : 0.5f * (world.min + world.max);
    const float           radius = empty ? 1.0f : std::max(0.5f * glm::length(world.max - world.min), 0.01f);

    // Back far enough that a sphere of that radius fits the default 60-degree view.
    pf::scene::Transform pose;
    pose.rotation    = pf::scene::rotationFromYawPitch({ .yaw = glm::radians(30.0f), .pitch = glm::radians(-20.0f) });
    pose.translation = centre - pose.Forward() * (radius / std::sin(glm::radians(30.0f)));

    const pf::scene::Camera camera{ .nearPlane = 0.01f * radius, .farPlane = 100.0f * radius };
    const pf::scene::NodeIndex node = scene.AddNode("Viewer camera", pf::scene::ROOT_NODE, pose);
    scene.SetCamera(node, scene.AddCamera(camera));
    scene.SetActiveCamera(node);
    Log::info("The file has no camera; added \"Viewer camera\" framing the whole scene.");
}
```

```cpp
// File scope, above the namespace block. Everything that turns a file into a
// complete scene, on the CPU only, so it can fail without touching the GPU.
static InitializationResult loadScene(const std::filesystem::path& file, pf::scene::Scene& scene)
{
    if (auto result = pf::usd_import::ImportUsdFile(file, scene); !result) { return result; }
    addCameraIfMissing(scene);
    scene.UpdateWorldTransforms();
    return InitializationResult::success();
}
```

The camera hangs on the root and not on the file's node. Its pose is in your engine's own
metres.

The constructor, and what `Setup` does before it uploads the meshes:

```cpp
UsdViewerDemo::UsdViewerDemo()
{
    m_controls.active = scene::ControllerKind::Orbit;
}
```

```cpp
    // Import once per demo object, not once per Setup. A sample-count change
    // (Chapter 18) runs Teardown and Setup again; importing again would throw
    // away every edit made in the inspector and parse the file a second time.
    if (m_scene.NodeCount() == 1)   // only the root: nothing imported yet
    {
        if (auto result = loadScene(scenesDirectory() / "Basics.usda", m_scene); !result) { return result; }
    }
```

The test is the scene itself and not a flag beside it, so the two can never disagree. If
the import fails, the scene is still empty, and the next `Setup` tries again.

`main`, with `"PillowFort/Demos/UsdViewer/UsdViewerDemo.h"` among its includes:

```cpp
    demoList.push_back(std::make_unique<demos::usd_viewer::UsdViewerDemo>());
```

**The transfer.** The tree is complete: every object from Blender, each with its mesh
below it, but also `_materials` with all its materials and shaders. Those are no things in
space, and section 7 will leave them out. The picture is empty. Blender writes only
`Mesh` prims, and your importer knows cubes and spheres so far. The camera frames a ball
of 1 m round the origin then, and not one made of infinities.

</details>

### Checkpoint 1: everything in one heap

Run `GenerateProjects.bat`, build, and start with `--demo USD`. In the panel the tree is
right: `Root`, `Basics`, `World`, and below it the camera, the ground, the turntable with
the box and the mirror, and the ball. `Viewer camera` is the one that your viewer added. In
the picture is the heap that you predicted.

---

## 2. One conversion for the whole file

`Assets/Scenes/Basics_ZUpCm.usda` is the same scene from another tool. There Z points up
and the unit is a centimetre, so its box has a `size` of 100. Let `Setup` open it for one
run. The picture is the same heap, because the viewer goes as far back as it has to. But
look at `Position` in the Camera panel. With the first file it is (0.98, 0.71, 1.69), and with
this one (97.66, 71.09, 169.14). Your engine believes in a box that is 100 m wide, and it lies
on its back.

**Work it out:** there are two places to repair this. One node above everything from the
file could turn and scale all of it. Or you could rewrite every point and every transform
of the file, so that nothing is left to convert. Which one? Think of a camera, which looks
along the −Z of its *own* axes, in USD as in your engine.

<details>
<summary>Check your answer</summary>

**One node.** Rewriting looks tidier. But to write a transform in other axes you must
write each node's own axes anew as well, and some prims mean something by theirs. The
camera's −Z would become its −Y, and `viewMatrix` still looks along −Z: Blender's camera
would look at the sky. You would need a rule of its own for cameras, for lights in Chapter
16, and for whatever comes later. The node above the file needs none. A camera's −Z stays
its −Z, and everything turns together.

</details>

> **Jump:** until now every number in a `Transform` was in metres, with Y up. From here
> on a node's *local* numbers follow the rules of its file, and only its world matrix is
> sure to follow yours. So take a position or a length in metres from the world matrix.
> And normalize a direction that you take out of one of its columns, because the scale is
> in there, too (Chapter 12, section 5).

The walk needs to know more than the scene from now on. All of it goes into one struct, so
that no helper gets a longer and longer list of parameters:

```cpp
// File scope, above the namespace block. Chapter 14 section 2: what every step of
// one import shares.
struct ImportContext
{
    pf::scene::Scene&          scene;
    const tinyusdz::Stage&     stage;                 // chapter 15 resolves material bindings through it
    std::filesystem::path      directory;             // the file's folder: chapter 15's texture paths
    double                     metersPerUnit = 1.0;   // the stage's, for camera distances
    std::map<std::string, int> skipped;               // prim type -> how many were skipped
};
```

`stage` and `directory` wait for Chapter 15, `skipped` for section 7.

<a id="ch14-stage-conversion"></a>

### Attempt CH14-stage-conversion: two files, one world

Write `static pf::scene::Transform stageToEngine(const tinyusdz::StageMetas& metas, double
metersPerUnit)`, and give its result to the file's node. `importPrim` takes an `ImportContext&`
in place of the scene.

- `Y` up needs no turn. `Z` up needs one. After it the file's +Z has to be your +Y. Check
  where its +Y goes, too: Blender calls that direction "forward", into the picture.
- One unit of the file is `metersPerUnit` metres.
- An axis that is neither of the two (`tinyusdz::Axis` has an `X`) gets a warning and
  counts as Y.
- A file may write nonsense: zero, a negative number, even something that is no number at
  all. `ImportUsdFile` warns then and takes 1.
- Nothing else in the file changes, and nothing else needs to know.

**Acceptance:** with `Basics_ZUpCm.usda` the Camera panel's position is the one that
`Basics.usda` gives. The inspector shows a turn of −90° about X and a scale of 0.01 on the
file's node, and nothing on the others.

**Transfer:** somebody moves a child by 100 along the file's +Z in the centimetre file.
How far does it move in your engine, and which way?

<details>
<summary>Hint 1: which way round?</summary>

A quarter turn about X takes Z to +Y or to −Y, depending on its sign. Take the vector
(0, 0, 1) and turn it on paper (Chapter 10, section 1).

</details>

<details>
<summary>Hint 2: a scale, or a scale of some axes?</summary>

A unit is as long in every direction. So all three components are the same, and the scale
does not turn a face round.

</details>

<details>
<summary>Hint 3: a comparison that catches NaN</summary>

What is no number (NaN) compares false with everything. So `!(x > 0.0)` catches it, and
`x <= 0.0` does not.

</details>

<details>
<summary>Worked solution: the file's node</summary>

```cpp
// File scope, above the namespace block. Section 2: the one conversion, from the
// stage's up axis and units to the engine's +Y up and metres, as the transform of
// the node that holds the whole file.
static pf::scene::Transform stageToEngine(const tinyusdz::StageMetas& metas, double metersPerUnit)
{
    pf::scene::Transform conversion;
    if (metas.upAxis.get_value() == tinyusdz::Axis::Z)
    {
        // A quarter turn about +X takes USD's +Z (up) to +Y, and its +Y to -Z.
        conversion.rotation = glm::angleAxis(glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    }
    else if (metas.upAxis.get_value() != tinyusdz::Axis::Y)
    {
        Log::warning("USD stage has an up axis other than Y or Z; treating it as Y.");
    }
    conversion.scale = glm::vec3(static_cast<float>(metersPerUnit));
    return conversion;
}
```

Minus 90° about X takes (x, y, z) to (x, z, −y). The file's up, (0, 0, 1), becomes
(0, 1, 0). Its +Y becomes −Z, away from a camera in its default place. That is into the
picture again, so a scene from Blender looks the same from the front in both programs.

`ImportUsdFile`, between `loadStage` and the loop over the root prims:

```cpp
    double metersPerUnit = stage.metas().metersPerUnit.get_value();
    if (!(metersPerUnit > 0.0))
    {
        Log::warning(std::format("{}: metersPerUnit {} is not positive; using 1.", toUtf8(file.filename()),
                                 metersPerUnit).c_str());
        metersPerUnit = 1.0;
    }
    ImportContext context{
        .scene         = scene,
        .stage         = stage,
        .directory     = file.parent_path(),
        .metersPerUnit = metersPerUnit,
        .skipped       = {},
    };

    const scene::NodeIndex fileNode =
        scene.AddNode(toUtf8(file.stem()), scene::ROOT_NODE, stageToEngine(stage.metas(), metersPerUnit));
```

and `importPrim(context, root, fileNode)` in the loop. `ImportContext` needs `<map>`.

**The transfer.** One metre up.

</details>

---

## 3. Transforms

Now the heap comes apart. Chapter 13 showed how a file writes a transform: a list of
operations. TinyUSDZ multiplies them for you and gives you one matrix, a
`tinyusdz::value::matrix4d` with sixteen doubles in `m[4][4]`.

> **Jump:** two things about that matrix are the other way round than in GLM.
>
> - **USD multiplies a point from the left**, `p · M`. The point is a row. In GLM it is a
>   column on the right, `M · p`. The matrix that does the same job from the other side
>   has its rows and columns exchanged; it is the transpose (Chapter 11, section 13).
> - **USD stores a matrix row by row**: `m[3]` is the last *row*. GLM stores it column by
>   column, and `[3]` is the last *column*.

**Work it out:** take a move by (1, 2, 3). Write down USD's sixteen numbers in the order in
which they lie in memory, and then GLM's. What does a function have to do that turns the
one into the other?

<details>
<summary>Check your answer</summary>

```text
 USD matrix4d: m[i] is a row          glm::dmat4: [i] is a column
 m[0] = (1  0  0  0)                  [0] = (1  0  0  0)
 m[1] = (0  1  0  0)                  [1] = (0  1  0  0)
 m[2] = (0  0  1  0)                  [2] = (0  0  1  0)
 m[3] = (1  2  3  1)  translation     [3] = (1  2  3  1)  translation
```

**Copy them, and change nothing.** The two differences cancel. If you transpose here, "to
be safe", every translation ends up in the wrong place.

One thing does turn round: a product, as you write it on paper. USD writes a child's world
matrix as `local · parentWorld`, GLM as `parentWorld · local`. Once the numbers are in a
`glm::dmat4` it is a GLM matrix, and GLM's order counts.

</details>

So `toGlm` is a copy. The two indices mean a column and a row here, and a row and a column
in `usd`:

```cpp
// File scope, above the namespace block. Section 3: no transpose - section 3's Jump says why.
static glm::dmat4 toGlm(const tinyusdz::value::matrix4d& usd)
{
    glm::dmat4 result(1.0);
    for (int column = 0; column < 4; ++column)
    {
        for (int row = 0; row < 4; ++row)
        {
            result[column][row] = usd.m[column][row];
        }
    }
    return result;
}
```

The matrices stay `double` until they become a `Transform`, because the file's are.

Not every prim can be moved. Those that can derive from `tinyusdz::Xformable`, and
`prim.as<T>()` finds only the exact type, never a base class. So one function asks for
each type in turn. Its comment names section 7, where this list will also decide what is
left out:

```cpp
// File scope, above the namespace block. Section 7: the prim types with a transform
// that this importer understands. Chapter 16 adds the lights.
static const tinyusdz::Xformable* asXformable(const tinyusdz::Prim& prim)
{
    if (const auto* xform = prim.as<tinyusdz::Xform>())       { return xform; }
    if (const auto* sphere = prim.as<tinyusdz::GeomSphere>()) { return sphere; }
    if (const auto* cube = prim.as<tinyusdz::GeomCube>())     { return cube; }
    if (const auto* camera = prim.as<tinyusdz::GeomCamera>()) { return camera; }
    return nullptr;
}
```

<a id="ch14-local-matrix"></a>

### Attempt CH14-local-matrix: every prim in its place

Two helpers at file scope, both `static`, return `false` when the prim cannot be placed:

```cpp
bool usdLocalMatrix(const tinyusdz::Xformable& xformable, const glm::dmat4& parentUsdWorld,
                    const std::string& path, glm::dmat4& matrix);
bool nodeTransform(const glm::dmat4& usdLocal, const std::string& path, pf::scene::Transform& transform);
```

- The library evaluates the list of operations. The call returns a matrix or a reason, in
  the manner of `std::expected`: `if (!local)`, `local.value()`, `local.error()`.

  ```cpp
  bool resetsStack = false;
  const auto local = xformable.GetLocalMatrix(tinyusdz::value::TimeCode::Default(),
                                              tinyusdz::value::TimeSampleInterpolationType::Held,
                                              &resetsStack);
  ```

- `resetsStack` is true when the list begins with `"!resetXformStack!"`: "forget my
  parents". What the matrix says is then the prim's place in the *whole file*. But your
  node has a parent all the same. Which local matrix puts it there?
- For that the walk carries each parent's matrix along, `parentUsdWorld`: its place in the
  file, in the file's own units and axes. Why not take the `world` of the parent's node?
- `nodeTransform` makes a `Transform` of it, with Chapter 12's `tryTransformFromMatrix`.
  That function refuses a shear, or a scale of zero.
- If either of them fails, the log says which prim it was (`path`, from
  `prim.absolute_path().full_path_name()`). The prim is left out, *and everything below
  it*. Why not keep the children?

**Acceptance:** Checkpoint 2.

**Transfer:** in a copy of `Basics.usda`, give `Box` the list
`["xformOp:scale", "xformOp:rotateZ"]` with a scale of (2, 1, 1) and a turn of 45. Predict
the log and the picture.

<details>
<summary>Hint 1: the inverse stands on the left</summary>

The renderer will compute `parentWorld · local`. You know what has to come out, `world`,
and you know `parentWorld`. Chapter 12's `SetWorldTransform` solved the same equation.

</details>

<details>
<summary>Hint 2: when are the nodes' world matrices right?</summary>

Only after `UpdateWorldTransforms`, and that runs when the import is over. Besides, they
hold the file's node as well, and what a file says about its own space knows nothing of
that.

</details>

<details>
<summary>Hint 3: the order in the walk</summary>

First the matrix, then the `Transform`, and only when both are there the node. A child
gets `parentUsdWorld * usdLocal`. A prim that cannot be moved, such as a `Scope`, has the
identity.

</details>

<details>
<summary>Worked solution: from a list to a node</summary>

```cpp
// File scope, above the namespace block. Section 3: the prim's local matrix in
// stage space, from its xformOps at the default time.
static bool usdLocalMatrix(const tinyusdz::Xformable& xformable, const glm::dmat4& parentUsdWorld,
                            const std::string& path, glm::dmat4& matrix)
{
    bool resetsStack = false;
    const auto local = xformable.GetLocalMatrix(tinyusdz::value::TimeCode::Default(),
                                                tinyusdz::value::TimeSampleInterpolationType::Held,
                                                &resetsStack);
    if (!local)
    {
        Log::warning(std::format("{}: cannot evaluate its xformOps ({}); skipping this prim and its subtree.",
                                 path, local.error()).c_str());
        return false;
    }

    // !resetXformStack! means "ignore every ancestor": the ops are the WORLD matrix.
    // The node still has a parent here, so express that matrix relative to it.
    const glm::dmat4 authored = toGlm(local.value());
    matrix = resetsStack ? glm::inverse(parentUsdWorld) * authored : authored;
    return true;
}
```

```cpp
// File scope, above the namespace block. Section 3: a local matrix as a node's TRS.
static bool nodeTransform(const glm::dmat4& usdLocal, const std::string& path, pf::scene::Transform& transform)
{
    if (!pf::scene::tryTransformFromMatrix(glm::mat4(usdLocal), transform))
    {
        Log::warning(std::format("{}: unsupported shear, singular or nonfinite transform; skipping this prim and its subtree.", path).c_str());
        return false;
    }
    return true;
}
```

The walk, for now:

```cpp
// File scope, above the namespace block: one prim, then its children.
static void importPrim(ImportContext& context, const tinyusdz::Prim& prim, pf::scene::NodeIndex parent,
                       const glm::dmat4& parentUsdWorld)
{
    const std::string               path      = prim.absolute_path().full_path_name();
    const tinyusdz::Xformable*      xformable = asXformable(prim);

    glm::dmat4 usdLocal(1.0);
    if (xformable != nullptr && !usdLocalMatrix(*xformable, parentUsdWorld, path, usdLocal)) { return; }
    pf::scene::Transform local;
    if (!nodeTransform(usdLocal, path, local)) { return; }
    const glm::dmat4 usdWorld = parentUsdWorld * usdLocal;
    const pf::scene::NodeIndex node =
        context.scene.AddNode(prim.element_name(), parent, local);
    if (const auto* sphere = prim.as<tinyusdz::GeomSphere>())
    {
        double radius = 1.0;   // USD's default; the library's own is 2
        if (!sphere->radius.is_value_empty()) { sphere->radius.get_value().get_default(&radius); }
        context.scene.SetMesh(node, context.scene.AddMesh(prim.element_name(),
                                                          pf::scene::makeUvSphere(static_cast<float>(radius))));
    }
    else if (const auto* cube = prim.as<tinyusdz::GeomCube>())
    {
        double size = 2.0;
        cube->size.get_value().get_default(&size);
        context.scene.SetMesh(node, context.scene.AddMesh(prim.element_name(),
                                                          pf::scene::makeCube(static_cast<float>(size))));
    }

    for (const tinyusdz::Prim& child : prim.children())
    {
        importPrim(context, child, node, usdWorld);
    }
}
```

`ImportUsdFile` starts it with `importPrim(context, root, fileNode, glm::dmat4(1.0));`.
The new includes are `<glm/glm.hpp>` and `<glm/gtc/quaternion.hpp>`.

A child without its parent would be put somewhere, but not where the file says. So it is
better that the whole branch is missing, and that the log tells you.

A mirror passes. Its determinant is negative, and it becomes a turn and a negative scale
that make the same matrix (Chapter 12, section 5). Do not wonder if the inspector shows
other numbers than the file: Blender itself writes a mirrored object as a half turn with
three negative scales.

**The transfer.** That is a shear: the box is turned, and then stretched along an axis that
no longer runs along one of its edges. The log says `/World/Turntable/Box: unsupported
shear, singular or nonfinite transform; skipping this prim and its subtree.`, and the box
is gone. A program that cares would have to keep a matrix in its nodes. Yours keeps a
`Transform`, so such a thing has to be repaired where it was made.

</details>

### Checkpoint 2: two files, one picture

Build and run with `Basics.usda`: a wide ground, a box turned by 45° and a ball, from above
and one side. Then with `Basics_ZUpCm.usda`. Every length in that file is another one, and
the picture is the same.

Now look at what the file's node does. Select `Basics_ZUpCm` in the tree and type 0 for its
turn about X. **Predict** first.

<details>
<summary>What you see</summary>

The ground stands up like a wall, and the box and the ball hang on it. This is how the
file looks to someone who does not know that its Z is up. Type −90 again.

</details>

---

## 4. Which side is the front

USD's faces run counter-clockwise when you look at their front, as yours do, and so do
Chapter 11's cube and sphere. Two things turn that round:

- **a mirror** somewhere above the mesh, such as `Mirror` in this scene, with its scale of
  (−1, 1, 1);
- **`uniform token orientation = "leftHanded"`** on the prim itself. That is USD's word for
  "my faces run clockwise". It has nothing to do with axes.

**Work it out:** your renderer looks at the determinant of each draw's world matrix and
chooses by it which winding is the front (Chapter 12, section 9). Which of the two does
that take care of? Who has to take care of the other one, and how? And what happens if the
importer repairs both?

<details>
<summary>Check your answer</summary>

The mirror. The renderer sees it in the world matrix, also when it stands far above the
mesh, when two of them cancel, or when somebody types it into the inspector.

`leftHanded` stands in no matrix. The importer has to bring such a mesh into your form,
once, by exchanging two corners of every triangle. After that it is a mesh like any other.

If the importer turned the triangles for the mirror as well, the renderer would turn them
back, and you would look into the ball.

</details>

So every mesh ends in the same last step, whether it was generated or comes from the file:

```cpp
// File scope, above the namespace block. Section 4: the last step for every mesh,
// authored or generated. Fix the winding, then attach it to its node.
static void addMesh(ImportContext& context, const tinyusdz::Prim& prim, pf::scene::MeshData data,
                    bool reverseWinding, pf::scene::NodeIndex node)
{
    if (reverseWinding)
    {
        for (size_t i = 0; i + 2 < data.indices.size(); i += 3)
        {
            std::swap(data.indices[i + 1], data.indices[i + 2]);
        }
    }
    context.scene.SetMesh(node, context.scene.AddMesh(prim.element_name(), std::move(data)));
}
```

`data` is taken by value and moved on, so no vertex is copied. The mesh gets the name of
its prim.

Try the renderer's half now: type −1 into the X scale of `Box`. Its faces stay outward.
The importer's half waits for a file that says `leftHanded`, at checkpoint 7.

---

## 5. Spheres and cubes

`Sphere` and `Cube` have no points in the file, only a size. But they can say
`leftHanded`, and `doubleSided`, like every shape. **Write** `importShape`, which takes the
generator's mesh, reads those two from the prim and hands it to `addMesh`:

```cpp
static void importShape(ImportContext& context, const tinyusdz::Prim& prim, const tinyusdz::GPrim& gprim,
                        pf::scene::MeshData shape, pf::scene::NodeIndex node);
```

`GPrim` is the library's base class of everything with a shape. Its `doubleSided` and
`orientation` answer to `get_value()`, and the value to look for is
`tinyusdz::Orientation::LeftHanded`. Both branches of the walk then call it.

<details>
<summary>One way to write it</summary>

```cpp
// File scope, above the namespace block. Section 5: UsdGeomSphere and UsdGeomCube,
// built by Chapter 11's generators and then treated exactly like an authored mesh.
static void importShape(ImportContext& context, const tinyusdz::Prim& prim, const tinyusdz::GPrim& gprim,
                        pf::scene::MeshData shape, pf::scene::NodeIndex node)
{
    shape.doubleSided = gprim.doubleSided.get_value();
    const bool leftHanded = gprim.orientation.get_value() == tinyusdz::Orientation::LeftHanded;
    addMesh(context, prim, std::move(shape), leftHanded, node);
}
```

and in the walk:

```cpp
        importShape(context, prim, *sphere, pf::scene::makeUvSphere(static_cast<float>(radius)), node);
```

```cpp
        importShape(context, prim, *cube, pf::scene::makeCube(static_cast<float>(size)), node);
```

</details>

---

## 6. Cameras

`Basics.usda` has a camera, and so far you look past it. A USD camera is described the way
a real one is. `focalLength` is the distance from the lens to the film, and
`verticalAperture` is the height of the film. Your `Camera` wants one angle:

![A camera seen from the side: the lens, the middle of the film and the film's top edge make a right triangle, with focalLength as the side along the axis (the near side) and half the verticalAperture as the far side. The angle theta at the lens is half the vertical field of view, the same angle at which light from the scene crosses at the lens.](images/lens-and-film-triangle.svg)

**Work it out:** what is `verticalFov`, from these two? And what does it come to for this
file, with 24 and 24?

<details>
<summary>Check your answer</summary>

In the triangle the tangent of θ is the far side over the near side:
`tan θ = (verticalAperture / 2) / focalLength`. The angle that you want is twice that:

```text
verticalFov = 2 * atan(verticalAperture / (2 * focalLength))
```

For 24 and 24 that is 2 · atan(0.5), about 53.13°.

The unit does not matter, because it is a ratio. USD writes both in *tenths* of the file's
unit: a 35 mm lens is `35` in a file of centimetres and `0.35` in a file of metres. (By that rule
`Basics.usda`, in metres and with 24, has a lens of 2.4 m. The picture does not mind.)

</details>

The width of the film is not needed. Your engine keeps the angle from bottom to top and
takes the width from the window. In a window of another shape you see more at the sides, or
less.

`clippingRange` holds the near and the far plane. It is in whole units of the file,
**whatever scale stands above the camera**. USD takes only the place and the direction of a
camera from its transform, as your `viewMatrix` does. So `metersPerUnit` is the only factor.

<a id="ch14-lens"></a>

### Attempt CH14-lens: the file's own camera

Write `importCamera`, and call it from the walk:

```cpp
static void importCamera(ImportContext& context, const tinyusdz::GeomCamera& camera, pf::scene::NodeIndex node,
                         const std::string& path);
```

- `focalLength`, `verticalAperture`, `clippingRange` (a `tinyusdz::value::float2`) and
  `projection` are read as a cube's `size` was. When the file does not say, they are 50,
  15.2908, (0.1, 1000000) and `tinyusdz::GeomCamera::Projection::Perspective`.
- An orthographic camera is imported as a perspective one, with a warning.
- Chapter 10's projection cannot work with everything that a file can say. A near plane at
  zero, for instance: what does the matrix do then? Write down what has to be true of the
  angle and of the two planes. A camera that breaks one of these rules gets a warning, and
  its node stays, without a camera.
- The first camera that passes becomes the active one, if the scene has none yet.

**Acceptance:** Checkpoint 3.

**Transfer:** Blender can write the same camera in centimetres. Then the file says
`clippingRange = (10, 10000)`, and the camera hangs below a node with a scale of 100. Where
are its near and its far plane?

<details>
<summary>Hint 1: what the projection needs</summary>

Both planes are in front of the camera, and the far one is farther: `0 < near < far`. The
angle lies between 0 and 180°, both excluded. And every number has to be one, and has to
fit into a `float`.

</details>

<details>
<summary>Hint 2: in which order to test</summary>

Multiply the planes by `metersPerUnit` in `double` and look whether they still fit into a
`float` *before* you turn them into one. Then build the `Camera`, and test its three
fields.

</details>

<details>
<summary>Hint 3: the first camera</summary>

`ActiveCamera()` is `INVALID_NODE` as long as there is none. That is also what
`addCameraIfMissing` asks, so it will step back by itself.

</details>

<details>
<summary>Worked solution: <code>importCamera</code></summary>

```cpp
// File scope, above the namespace block. Section 6: a UsdGeomCamera.
static void importCamera(ImportContext& context, const tinyusdz::GeomCamera& camera, pf::scene::NodeIndex node,
                         const std::string& path)
{
    // get_default reads the value authored for the default time. These seeds match
    // the pinned reader's fallbacks when no default-time value is available.
    float focalLength      = 50.0f;
    float verticalAperture = 15.2908f;
    tinyusdz::value::float2 clipping{ 0.1f, 1000000.0f };
    tinyusdz::GeomCamera::Projection projection = tinyusdz::GeomCamera::Projection::Perspective;
    camera.focalLength.get_value().get_default(&focalLength);
    camera.verticalAperture.get_value().get_default(&verticalAperture);
    camera.clippingRange.get_value().get_default(&clipping);
    camera.projection.get_value().get_default(&projection);

    if (projection != tinyusdz::GeomCamera::Projection::Perspective)
    {
        Log::warning(std::format("{}: orthographic cameras are not supported; importing it as perspective.",
                                 path).c_str());
    }

    // clippingRange is in stage units, whatever scale sits above the camera (section 6).
    const double nearPlane = clipping[0] * context.metersPerUnit;
    const double farPlane = clipping[1] * context.metersPerUnit;
    const double maxClip = std::numeric_limits<float>::max();
    if (!std::isfinite(nearPlane) || !std::isfinite(farPlane)
        || std::abs(nearPlane) > maxClip || std::abs(farPlane) > maxClip)
    {
        Log::warning(std::format("{}: converted camera clips are not finite float values; skipping its camera component.",
                                 path).c_str());
        return;
    }
    const pf::scene::Camera result{
        .verticalFov = static_cast<float>(2.0 * std::atan(verticalAperture / (2.0 * focalLength))),
        .nearPlane   = static_cast<float>(nearPlane),
        .farPlane    = static_cast<float>(farPlane),
    };
    // Admit the converted lens fields before attaching the component. Use the engine's
    // finite perspective-lens domain, without the panel's narrower UI ranges.
    if (!std::isfinite(result.verticalFov) || result.verticalFov <= 0.0f || result.verticalFov >= glm::radians(180.0f)
        || !std::isfinite(result.nearPlane) || !std::isfinite(result.farPlane)
        || result.nearPlane <= 0.0f || result.farPlane <= result.nearPlane)
    {
        Log::warning(std::format("{}: camera needs finite 0 < FOV < pi and 0 < near < far after unit conversion; skipping its camera component.",
                                 path).c_str());
        return;
    }
    context.scene.SetCamera(node, context.scene.AddCamera(result));
    if (context.scene.ActiveCamera() == pf::scene::INVALID_NODE)
    {
        context.scene.SetActiveCamera(node);
    }
}
```

In the walk it is one more branch, after the cube's:

```cpp
    else if (const auto* camera = prim.as<tinyusdz::GeomCamera>())
    {
        importCamera(context, *camera, node, path);
    }
```

It needs `<cmath>` and `<limits>`. The four values at the top are what this version of the
library answers when a file is silent. (For the near plane USD itself says 1, not 0.1.)

With a near plane at zero the projection gives every point the depth 1 (Chapter 10, section
2). Then nothing is in front of anything.

**The transfer.** At 0.1 m and 100 m. The scale of 100 above it does not count.

</details>

### Checkpoint 3: through its own camera

Run it with `Basics.usda`. The Camera panel says 53°, a near plane at 0.1 m and a far one at
100 m, and the camera stands at (0, 1.5, 6). With `Basics_ZUpCm.usda` it says the same.

This is the picture, taken with the finished viewer. The box and the ball cast shadows
there, which Chapter 17 adds.

![Basics.usda through its own camera: a grey box turned 45 degrees, left of centre, and a grey ball to its right, on a pale ground, against a dark background. The sun comes from the right: the box's right face and top are lit and its left face is dark, and the mirrored ball is lit from the same side, like the box. Each casts a shadow on the ground.](images/14-basics-usda.png)

The ball hangs below the mirror. It is lit from the same side as the box, and you do not
look into it.

---

## 7. The walk, and the public function

At checkpoint 1's transfer the tree of Blender's file had nodes for materials and shaders.
They are data, and no things in space. The walk has to know what not to make a node of.
**Work it out:** what would you do with each of these? Leave it out alone, leave out what
is below it as well, or keep it? And whom would you tell?

1. A prim that says `active = false`. That is how USD deletes something and keeps the text.
2. A material, a shader, or a `GeomSubset`, which names some faces of its mesh.
3. A `Scope`, or a prim without a type.
4. A light. Your importer learns lights in Chapter 16. The scene has five hundred of them.

<details>
<summary>Check your answers</summary>

1. Leave it out with everything below it, and say nothing. Someone wanted it so.
2. The same. Chapter 15 finds materials where a mesh names them, and section 13 reads the
   subsets with their mesh. TinyUSDZ knows them as `Material`, `Shader` and `GeomSubset`.
3. Keep it. It groups things, and its children need their parent. TinyUSDZ reads a prim
   without a type as a `Model`. (It does the same with a type that it has never heard of. Such
   a prim becomes an empty node, and nobody is told.)
4. Leave it out with what is below it, because you cannot know what its children mean. But
   say so, or people will look for them for a long time. Say it once for each *type*, with
   a number, and not five hundred times.

</details>

**Write it.** The walk gets a test at its start and a test for types that it does not know;
`prim.is<T>()` asks for a type, and `prim.IsActive()` for the first case. `skipped` counts
by `prim.prim_type_name()`. And `ImportUsdFile` ends by telling what it did. Two of its
lines, from two files:

```text
[WARNING] LightTest.usda: skipped 2 prim(s) of type SphereLight and everything under them.
[INFO] Basics.usda: imported 8 nodes, 3 meshes (984 triangles), 1 cameras.
```

It counts what *this* import added, because a second file may go into the same scene.

<details>
<summary>The walk, and <code>ImportUsdFile</code>, whole</summary>

```cpp
// File scope, above the namespace block. Section 7: one prim, then its children.
// parentUsdWorld is the parent's world matrix in stage space.
static void importPrim(ImportContext& context, const tinyusdz::Prim& prim, pf::scene::NodeIndex parent,
                       const glm::dmat4& parentUsdWorld)
{
    // Section 7's list: inactive prims, materials, shaders, and subsets are not nodes.
    if (!prim.IsActive() || prim.is<tinyusdz::Material>() || prim.is<tinyusdz::Shader>() ||
        prim.is<tinyusdz::GeomSubset>())
    {
        return;
    }

    const std::string               path      = prim.absolute_path().full_path_name();
    const tinyusdz::Xformable*      xformable = asXformable(prim);
    if (xformable == nullptr && !prim.is<tinyusdz::Scope>() && !prim.is<tinyusdz::Model>())
    {
        ++context.skipped[prim.prim_type_name()];   // and everything below it
        return;
    }

    // Scopes, and typeless `def` prims, group without transforming.
    glm::dmat4 usdLocal(1.0);
    if (xformable != nullptr && !usdLocalMatrix(*xformable, parentUsdWorld, path, usdLocal)) { return; }
    pf::scene::Transform local;
    if (!nodeTransform(usdLocal, path, local)) { return; }
    const glm::dmat4 usdWorld = parentUsdWorld * usdLocal;
    const pf::scene::NodeIndex node =
        context.scene.AddNode(prim.element_name(), parent, local);
    if (const auto* sphere = prim.as<tinyusdz::GeomSphere>())
    {
        double radius = 1.0;   // USD's default; the library's own is 2
        if (!sphere->radius.is_value_empty()) { sphere->radius.get_value().get_default(&radius); }
        importShape(context, prim, *sphere, pf::scene::makeUvSphere(static_cast<float>(radius)), node);
    }
    else if (const auto* cube = prim.as<tinyusdz::GeomCube>())
    {
        double size = 2.0;
        cube->size.get_value().get_default(&size);
        importShape(context, prim, *cube, pf::scene::makeCube(static_cast<float>(size)), node);
    }
    else if (const auto* camera = prim.as<tinyusdz::GeomCamera>())
    {
        importCamera(context, *camera, node, path);
    }

    for (const tinyusdz::Prim& child : prim.children())
    {
        importPrim(context, child, node, usdWorld);
    }
}
```

```cpp
InitializationResult ImportUsdFile(const std::filesystem::path& file, scene::Scene& scene)
{
    tinyusdz::Stage stage;
    if (auto result = loadStage(file, stage); !result) { return result; }

    double metersPerUnit = stage.metas().metersPerUnit.get_value();
    if (!(metersPerUnit > 0.0))
    {
        Log::warning(std::format("{}: metersPerUnit {} is not positive; using 1.", toUtf8(file.filename()),
                                 metersPerUnit).c_str());
        metersPerUnit = 1.0;
    }
    ImportContext context{
        .scene         = scene,
        .stage         = stage,
        .directory     = file.parent_path(),
        .metersPerUnit = metersPerUnit,
        .skipped       = {},
    };

    const std::size_t nodesBefore   = scene.NodeCount();
    const std::size_t meshesBefore  = scene.MeshCount();
    const std::size_t camerasBefore = scene.CameraCount();

    const scene::NodeIndex fileNode =
        scene.AddNode(toUtf8(file.stem()), scene::ROOT_NODE, stageToEngine(stage.metas(), metersPerUnit));
    for (const tinyusdz::Prim& root : stage.root_prims())
    {
        importPrim(context, root, fileNode, glm::dmat4(1.0));
    }

    for (const auto& [type, count] : context.skipped)
    {
        Log::warning(std::format("{}: skipped {} prim(s) of type {} and everything under them.",
                                 toUtf8(file.filename()), count, type.empty() ? "(none)" : type).c_str());
    }
    std::size_t triangles = 0;
    for (std::size_t mesh = meshesBefore; mesh < scene.MeshCount(); ++mesh)
    {
        triangles += scene.GetMesh(static_cast<uint32_t>(mesh)).data.indices.size() / 3;
    }
    Log::info(std::format("{}: imported {} nodes, {} meshes ({} triangles), {} cameras.",
                          toUtf8(file.filename()), scene.NodeCount() - nodesBefore,
                          scene.MeshCount() - meshesBefore, triangles,
                          scene.CameraCount() - camerasBefore).c_str());
    return InitializationResult::success();
}
```

</details>

Three things stay out, and you may meet them in files of others. A **`class`** prim is a
pattern and should not be drawn; Chapter 19 leaves it out. **`visibility`** is not read, so
what is invisible in the file is drawn, until you hide it in the tree. And **`purpose`** is
not read either: a file that brings a simple and a fine version of a thing shows both.

**The includes of `UsdImport.cpp`** are these from now on. Some of them are for Part 2:

```cpp
// Source/PillowFort/UsdImport/UsdImport.cpp
#include "PillowFort/UsdImport/UsdImport.h"

#include "PillowFort/ErrorReporting/Log.h"
#include "PillowFort/Scene/MeshGenerators.h"

// MSVC's C4702, unreachable code, comes from the optimizer, which /external:W0 does not reach:
// in Release, TinyUSDZ's nonstd::expected::value() has a branch after a throw.
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4702)
#endif
#include <tinyusdz.hh>             // LoadUSDFromFile, Stage, Prim, and every schema type
#include <pprint-enum.hh>          // tinyusdz::to_string(Axis)
#include <tydra/scene-access.hh>   // tinyusdz::tydra::GetGeomSubsetChildren
#ifdef _MSC_VER
#pragma warning(pop)
#endif

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <limits>
#include <map>
#include <string>
#include <vector>
```

The pair of `#pragma`s is for Release. `/external:W0` (Chapter 13, section 5) silences what
the compiler finds while it reads the library's headers. But C4702, "unreachable code",
comes later, from the optimizer, which has put a piece of such a header into your function.

<details>
<summary>Where everything stands in <code>UsdImport.cpp</code> at the end of the chapter</summary>

```text
UsdImport.cpp
  includes                                                          section 7
  static toUtf8, loadStage, logPrim                                 Chapter 13
  struct ImportContext                                              section 2
  static stageToEngine(metas, metersPerUnit)                        section 2
  static toGlm(matrix)                                              section 3
  static usdLocalMatrix(xformable, parentUsdWorld, path, matrix)            section 3
  static nodeTransform(usdLocal, path, transform)                              section 3
  struct Corner                                                     section 11
  static triangulate(counts, indices, pointCount, faceStart, problem)   section 11
  static elementFor(interpolation, corner)                          section 12
  static expectedLength(interpolation, faces, points, faceVertices) section 12
  static readUvs(mesh, uvs, interpolation, name)                    section 12
  static addMesh(context, prim, data, reverseWinding, node)         section 4
  static importMesh(context, prim, mesh, node, path)      sections 11-13
  static importShape(context, prim, gprim, shape, node)   section 5
  static importCamera(context, camera, node, path)                  section 6
  static asXformable(prim)                                          section 3
  static importPrim(context, prim, parent, parentUsdWorld)          section 7
  namespace pf::usd_import {
      LogUsdPrimTree(file)                                          Chapter 13
      ImportUsdFile(file, scene)                                    section 7
  }
```

The order only has to put each function before its first use.

</details>

---

## 8. Two test scenes

A viewer that looks right may still be wrong. These numbers settle it. For `Basics.usda`:

| What | Expected | Because |
| --- | --- | --- |
| The log | `Basics.usda: imported 8 nodes, 3 meshes (984 triangles), 1 cameras.` | the file's node, `World`, `Camera`, `Ground`, `Turntable`, `Box`, `Mirror` and `Ball`; two cubes of 12 triangles and a ball of 960 |
| The camera | 53.13°, near 0.1, far 100, at (0, 1.5, 6), looking down by 10° | section 6 |
| `Box`, in the inspector | (−1.2, 0.5, 0) | its place under the turntable, as the file has it |
| `Box`, in the world | (−0.849, 0.500, 0.849) | the same, turned by 45° about Y |

**How do you read a place in the world?** The inspector shows only local numbers. **Work it
out:** which drag in the tree makes the two the same? (Chapter 12, section 7.)

<details>
<summary>Check your answer</summary>

Drag `Box` onto `Root`. A new parent does not move a node in the world, and the root's own
matrix is the identity. So now its local numbers are its place in the world, in metres.
Start again to undo it.

</details>

`Basics_ZUpCm.usda` was made from the first file by one rule: every length times 100, and
(x, y, z) becomes (x, −z, y). **Work it out** for three of its lines before you look into
the file: the ground's scale of (10, 0.1, 10), the turntable's `rotateY = 45`, and the
camera's `rotateX = -10`.

<details>
<summary>Check your answers</summary>

(10, 10, 0.1), because the thin side is Z now. (A scale is no length, and it points nowhere.
So neither the 100 nor the minus counts. Only its axes change places.) `rotateZ = 45`, a
turn about the axis that is up. And `rotateX = 80`. A camera with no turn at all looks along
−Z, and in this file that is *down*. Turned up by 80° it is still 10° below the horizon. The
−90° of the file's node make −10° of it again.

</details>

### Checkpoint 4: the numbers agree

Both files give the numbers of the table, except that the second one's inspector shows its
own units: (−120, 0, 50) for the box, and the same place in the world. Then open
`LightTest.usda`. **Predict** what the log says about it. (Chapter 13 can print its tree.)

<details>
<summary>What it says</summary>

```text
[WARNING] LightTest.usda: skipped 1 prim(s) of type DiskLight and everything under them.
[WARNING] LightTest.usda: skipped 1 prim(s) of type DistantLight and everything under them.
[WARNING] LightTest.usda: skipped 1 prim(s) of type DomeLight and everything under them.
[WARNING] LightTest.usda: skipped 1 prim(s) of type Mesh and everything under them.
[WARNING] LightTest.usda: skipped 1 prim(s) of type RectLight and everything under them.
[WARNING] LightTest.usda: skipped 2 prim(s) of type SphereLight and everything under them.
[INFO] LightTest.usda: imported 7 nodes, 3 meshes (2880 triangles), 1 cameras.
```

The floor is a mesh, and the balls are not. So you see three balls and no floor.

</details>

---

## 9. The USD viewer

So far the viewer opens one file, whose name stands in the code. Now it gets a list, a
name from the command line, and the switches from the Meshes demo that show whether a mesh
came out right.

### The files

`UsdViewerDemo` learns which files there are. Its header includes `<glm/glm.hpp>`,
`<filesystem>` and `<string>` now, and keeps:

```cpp
    std::string                   m_startFile;
    std::vector<std::string>      m_files;               // the names shown: Assets/Scenes, then --scene's path
    std::vector<std::filesystem::path> m_paths;          // where each of m_files is, to open it
    int                           m_selectedFile = -1;   // index into m_files and m_paths
```

**Write `FindFiles`**, a private function that `Setup` calls before the first import:

- It lists the files in `scenesDirectory()` that end in `.usda`, `.usdc`, `.usdz` or
  `.usd`, sorted by name. If the folder is missing, the list is empty, and `Setup` fails
  and says where it looked. (`directory_iterator` can take a `std::error_code`. Then a
  missing folder does not throw.)
- `m_startFile` comes from `--scene`. It can name one of these files. If it names nothing
  that is there, a warning, and the first file.
- Or it is a path with a folder in it, to a scene anywhere on the computer. Then that file
  joins the end of the list, and the viewer starts with it.
- Names are shown by ImGui, which wants UTF-8. Copy `toUtf8` from Chapter 13, section 13.

<details>
<summary>One way to write it</summary>

```cpp
// File scope, above the namespace block. A file name as UTF-8, which is what ImGui
// draws: Chapter 13's toUtf8, copied. path::string() would convert to the ANSI code
// page on Windows, and MSVC's throws for a name that page cannot hold.
static std::string toUtf8(const std::filesystem::path& path)
{
    const std::u8string utf8 = path.u8string();
    return std::string(reinterpret_cast<const char*>(utf8.c_str()), utf8.size());
}
```

```cpp
// The scene files beside the executable, sorted, and which one to start on.
void UsdViewerDemo::FindFiles()
{
    std::vector<std::pair<std::string, std::filesystem::path>> found;   // the name shown, the file
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(scenesDirectory(), error))
    {
        const std::string extension = toUtf8(entry.path().extension());
        if (entry.is_regular_file() &&
            (extension == ".usda" || extension == ".usdc" || extension == ".usdz" || extension == ".usd"))
        {
            found.emplace_back(toUtf8(entry.path().filename()), entry.path());
        }
    }
    std::sort(found.begin(), found.end());

    // --scene came from the command line in the platform's own encoding; a path reads it that way.
    // With a folder in it, it names a file anywhere - a scene kept outside the repository - which
    // joins the end of the list and is where the viewer starts.
    const std::filesystem::path startPath(m_startFile);
    std::error_code ignored;
    const bool startsElsewhere = startPath.has_parent_path() && std::filesystem::is_regular_file(startPath, ignored);
    if (startsElsewhere)
    {
        found.emplace_back(toUtf8(startPath.filename()), std::filesystem::absolute(startPath, ignored));
    }
    m_files.clear();
    m_paths.clear();
    for (const auto& [name, path] : found)
    {
        m_files.push_back(name);
        m_paths.push_back(path);
    }
    if (startsElsewhere)
    {
        m_selectedFile = static_cast<int>(m_files.size()) - 1;
        return;
    }

    const std::string startFile = toUtf8(startPath);
    const auto start = std::find(m_files.begin(), m_files.end(), startFile);
    if (!m_startFile.empty() && start == m_files.end())
    {
        Log::warning(std::format("--scene \"{}\" is not in {}; starting on the first file.",
                                 startFile, toUtf8(scenesDirectory())).c_str());
    }
    m_selectedFile = start != m_files.end() ? static_cast<int>(start - m_files.begin()) : 0;
}
```

The constructor takes the name, and only keeps it:

```cpp
    // startFile: from --scene, a file name in Assets/Scenes or a path to a scene
    // anywhere; empty means the first one in Assets/Scenes. Only stored - nothing
    // fallible happens in a constructor.
    explicit UsdViewerDemo(std::string startFile);
```

```cpp
UsdViewerDemo::UsdViewerDemo(std::string startFile)
    : m_startFile(std::move(startFile))
{
    m_controls.active = scene::ControllerKind::Orbit;
}
```

`Setup`, whole:

```cpp
InitializationResult UsdViewerDemo::Setup(const DemoContext& context)
{
    m_context = context;
    if (auto result = m_sceneRenderer.Initialize(m_context.vulkan, m_context.pipelineCache, m_context.formats);
        !result)
    {
        return result;
    }

    // Import once per demo object, not once per Setup. A sample-count change
    // (Chapter 18) runs Teardown and Setup again; importing again would throw
    // away every edit made in the inspector and parse the file a second time.
    if (m_scene.NodeCount() == 1)   // only the root: nothing imported yet
    {
        FindFiles();
        if (m_files.empty())
        {
            return InitializationResult::failure(
                std::format("No .usda, .usdc, or .usdz files in {}", toUtf8(scenesDirectory())));
        }
        if (auto result = loadScene(m_paths[static_cast<size_t>(m_selectedFile)], m_scene); !result)
        {
            return result;
        }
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
```

The order of a folder is the file system's business, so the list is sorted. On Windows
`main` gets its arguments in the system's code page. A name with a letter that this page
does not have cannot be given with `--scene`; choose it in the list then.

</details>

In `Main.cpp`, `LaunchSettings` keeps the name:

```cpp
struct LaunchSettings
{
    vulkan_graphics::RendererSettings renderer;
    std::string                       demo;   // part of a demo's Name(); empty = the first one
    std::string                       scene;  // Chapter 14: a file in Assets/Scenes for the USD viewer
};
```

`parseSettings` reads it, after `--demo`:

```cpp
        else if (key == "--scene")
        {
            settings.scene = value;
        }
```

and the demo gets it:

```cpp
    demoList.push_back(std::make_unique<demos::usd_viewer::UsdViewerDemo>(settings.scene));   // Chapter 14
```

### The point that the camera turns round

Make a small world. In the folder beside the executable, copy `Basics.usda` to `Small.usda`,
and write `metersPerUnit = 0.05` into it. Now the ground is half a metre wide, and the camera
about 27 cm away from the box. Start with `--scene Small.usda`, and drag slowly. The box leaves the
picture at once. **Work it out:** what does the camera turn round? (Chapter
10, section 6.) And where should that point be, in a file of any size?

<details>
<summary>Check your answer</summary>

Round a point 10 m ahead, because that is the orbit's distance when nobody has set it. The
box is right in front of the camera, and that point is far behind it. So a small turn moves
the camera sideways by metres, and the box is gone.

As far ahead as the middle of the file, then. But if you stand *in* a forest, that middle
may be a hundred metres away, and you look at the tree in front of you. So when the camera
is inside the box round everything, or close to it, the point is at most 10 m ahead. From
farther away you see more of the file, and the limit is twice the distance to that box.

</details>

In `Update`, where another camera has become active, these lines take the place of the one
with `Retarget`:

```cpp
        // The orbit turns round a point as far ahead as the middle of the file lies. So the first drag turns round the things,
        // however small they are. A camera in the file, or close to it, looks at something nearer: 10 m at most. And the wheel
        // stops before the far plane, beyond which nothing is drawn.
        const scene::Camera&   lens = m_scene.GetCamera(m_scene.GetNode(cameraNode).camera);
        const scene::Transform view = m_scene.WorldTransform(cameraNode);
        const scene::Aabb      all  = m_scene.WorldBounds(scene::ROOT_NODE);
        if (all.min.x <= all.max.x)
        {
            scene::OrbitController& orbit = m_controls.orbit;
            const float size   = glm::length(all.max - all.min);
            const float ahead  = glm::length(0.5f * (all.min + all.max) - view.translation);
            // How far outside the file's box the camera stands, 0 inside: a point clamped into a box is the box's nearest one.
            const float beside = glm::length(glm::clamp(view.translation, all.min, all.max) - view.translation);
            orbit.minDistance = std::min(0.5f, 0.1f * size);
            orbit.distance    = std::min(std::max(ahead, 0.1f * size), std::max(10.0f, 2.0f * beside));
            orbit.maxDistance = std::max(orbit.distance, std::min(std::max(200.0f, 2.0f * orbit.distance), 0.9f * lens.farPlane));
        }
        m_controls.orbit.Retarget(view);
```

A flight ends somewhere else, and there the point has to be near again. So after
`m_controls.Update`, and before `lookAtSelection`:

```cpp
    if (moved && m_controls.active == scene::ControllerKind::Fly)
    {
        m_controls.orbit.distance = std::min(m_controls.orbit.distance, 10.0f);   // after a flight, too, it is something near
    }
```

The controllers themselves need no change. They work in the world, and `SetWorldTransform`
finds the numbers for the camera's own node (Chapter 12, section 5), here in centimetres
and with Z up.

### The switches and the sun

Whether a face looks outward, you can only see if you can flip it. So the panel gets what
the Meshes demo had (Chapter 11): "Lit" and "Normals", "Flip front face", and the sun with
its two angles and two colors. **Do it** as you did there:

- The six members go into `UsdViewerDemo.h`: `m_shading`, `m_frontFaceFlipped`,
  `m_sunAzimuth`, `m_sunElevation`, `m_sunColor`, `m_ambientColor`.
- `DrawPanel` shows the two radio buttons and the flip, then culling and the counts, then
  the sun, and last "Look through". The first count says how many meshes there are, too.
- `Record` takes the sun from the panel, and hands the shading and the flip to the scene
  renderer.

The sun stays in *your* engine's axes. It shines from above, whatever the file calls up.

<details>
<summary>The header, <code>DrawPanel</code> and <code>Record</code>, whole</summary>

`UsdViewerDemo.h`, from `private:` to the end of the class:

```cpp
private:
    void FindFiles();
    void DrawPanel();

    // GPU objects: created in Setup, released in Teardown.
    DemoContext                    m_context;
    vulkan_graphics::SceneRenderer m_sceneRenderer;

    // CPU state: survives Teardown, so every edit is still there after a switch.
    std::string                   m_startFile;
    std::vector<std::string>      m_files;               // the names shown: Assets/Scenes, then --scene's path
    std::vector<std::filesystem::path> m_paths;          // where each of m_files is, to open it
    int                           m_selectedFile = -1;   // index into m_files and m_paths
    scene::Scene                  m_scene;
    scene::SceneEditorState       m_editor;
    scene::CameraControls         m_controls;
    scene::NodeIndex              m_controlledCamera = scene::INVALID_NODE;   // whose pose the controllers hold input for
    std::vector<scene::DrawItem>  m_draws;
    scene::DrawListStats          m_stats;
    scene::Frustum                m_frustum{};
    VkExtent2D                    m_extent{ 1, 1 };    // from Resize: the aspect ratio for culling
    vulkan_graphics::ShadingMode  m_shading          = vulkan_graphics::ShadingMode::Lit;
    bool                          m_frontFaceFlipped = false;
    float                         m_sunAzimuth       = 53.13f;  // degrees, from +Z towards +X
    float                         m_sunElevation     = 63.43f;  // degrees above the horizon
    glm::vec3                     m_sunColor{ 0.90f, 0.85f, 0.80f };   // linear
    glm::vec3                     m_ambientColor{ 0.08f, 0.09f, 0.12f };
    bool                          m_culling       = true;
    float                         m_time          = 0.0f;
    float                         m_deltaTime     = 0.0f;
};
```

```cpp
void UsdViewerDemo::DrawPanel()
{
    if (debug_panels::beginDemoPanel("USD viewer", debug_panels::DemoPanelSlot::BelowCamera))
    {
        int shading = static_cast<int>(m_shading);
        ImGui::RadioButton("Lit", &shading, 0);
        ImGui::SameLine();
        ImGui::RadioButton("Normals", &shading, 1);
        m_shading = static_cast<vulkan_graphics::ShadingMode>(shading);

        ImGui::Checkbox("Flip front face", &m_frontFaceFlipped);
        ImGui::Checkbox("Frustum culling", &m_culling);
        ImGui::Text("Nodes: %zu   meshes: %zu", m_scene.NodeCount(), m_scene.MeshCount());
        ImGui::Text("Prepared draws: %zu", m_draws.size());
        ImGui::Text("Prepared cull: %u / %u", m_stats.culled, m_stats.considered);

        ImGui::SeparatorText("Sun");
        pf::debug_panels::sliderFloat("Azimuth", &m_sunAzimuth, 0.0f, 360.0f, "%.0f deg");
        pf::debug_panels::sliderFloat("Elevation", &m_sunElevation, -10.0f, 90.0f, "%.0f deg");

        // The pickers show and edit sRGB; the light is linear. Convert both ways.
        glm::vec3 sunColor = scene::linearToSrgb(m_sunColor);
        if (pf::debug_panels::colorEdit3("Sun color", &sunColor.x)) { m_sunColor = scene::srgbToLinear(sunColor); }
        glm::vec3 ambient = scene::linearToSrgb(m_ambientColor);
        if (pf::debug_panels::colorEdit3("Ambient", &ambient.x))    { m_ambientColor = scene::srgbToLinear(ambient); }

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
    }
    ImGui::End();
}
```

```cpp
InitializationResult UsdViewerDemo::Record(const RecordContext& frame)
{
    // The direction the light travels: from the sun's position in the sky
    // towards the scene, so the opposite of "up towards the sun".
    const float     azimuth   = glm::radians(m_sunAzimuth);
    const float     elevation = glm::radians(m_sunElevation);
    const glm::vec3 toSun{ std::cos(elevation) * std::sin(azimuth),
                           std::sin(elevation),
                           std::cos(elevation) * std::cos(azimuth) };

    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    const VkExtent2D      extent        = frame.targets.extent;
    const float           aspect        = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    const scene::Node&   viewer = m_scene.GetNode(m_scene.ActiveCamera());
    const scene::Camera& camera = m_scene.GetCamera(viewer.camera);

    shared::FrameData frameData = vulkan_graphics::makeFrameData(scene::viewMatrix(viewer.world), camera.Projection(aspect),
        glm::vec3(viewer.world[3]), m_time, m_deltaTime);
    frameData.sunDirection   = glm::vec4(-toSun, 0.0f);
    frameData.sunColor       = glm::vec4(m_sunColor, 0.0f);
    frameData.ambientColor   = glm::vec4(m_ambientColor, 0.0f);
    if (auto result = m_sceneRenderer.WriteFrameData(frame.frameIndex, frameData); !result) { return result; }

    // The panel's switches, applied where the scene renderer can see them; they
    // live here, not in it, so they survive a Teardown and Setup.
    m_sceneRenderer.SetShadingMode(m_shading);
    m_sceneRenderer.SetFrontFaceFlipped(m_frontFaceFlipped);

    const VkClearColorValue clearColor{ { 0.02f, 0.02f, 0.03f, 1.0f } };
    vulkan_graphics::beginScenePass(commandBuffer, frame.targets, &clearColor);
    m_sceneRenderer.RecordDraws(commandBuffer, frame.frameIndex, m_draws);
    vulkan_graphics::endScenePass(commandBuffer);
    vulkan_graphics::handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

`UsdViewerDemo.cpp` includes `"PillowFort/Scene/ColorSpace.h"` for the two colors, and
`<format>` and `<system_error>`.

</details>

### Checkpoint 5: any file by its name

Try each, and predict it first:

1. `--demo USD --scene Basics.usda`, and in the panel "Flip front face". What turns inside
   out?
2. `--scene Small.usda`, from above, and a slow drag.
3. `--scene Nope.usda`.
4. `--scene` with the full path of a copy of `Basics.usda` that lies outside the project.
5. A copy of `Basics.usda` without its camera, called `NoCamera.usda`, in the folder that
   the viewer reads: `Build/Artifacts/Debug/SandboxGame/Assets/Scenes`.

<details>
<summary>What you see</summary>

1. The box, the ball and the ground, all of them, the mirrored ball as well. A mesh that
   looks right only with the flip on has its winding the wrong way round.
2. The view turns round the box, and the box stays in it.
3. A warning, `--scene "Nope.usda" is not in …; starting on the first file.`, and
   `Basics.usda`.
4. The same scene.
5. `The file has no camera; added "Viewer camera" framing the whole scene.` You see all of
   the ground, from above and one side. `Viewer camera` hangs on the root. The Camera panel
   says 60°, 0.071 m and 710 m, so the ball round everything has a radius of about 7.1 m.

</details>

---

## 10. Switching files while it runs

Comparing two files still takes a restart. Now a click on another file in the panel
replaces the whole scene.

> **Jump:** until now only the renderer called a demo's `Setup` and `Teardown`. Around
> them it kept three promises (Chapter 9, section 5): the device is idle before
> `Teardown`; `Resize` comes after every `Setup`; and after a `Setup` that failed, neither
> `Update` nor `Record` is called. Now the demo calls both itself, out of its own
> `Update`, and the renderer does not know. So the demo has to keep the promises.

**Work it out:** bring these into an order, and say what could go wrong between any two of
them: *forget the old selection · wait for the device · load the new file · `Setup` ·
`Teardown` · put the new scene in place of the old one*. Which of them can fail? And what
should the user see then?

<details>
<summary>Check your answer</summary>

**Load first**, into a scene of its own. That can fail easily, the file may be broken, and
nothing has been touched yet: the old scene stays, with every change, and the panel says
why. Then **wait**, because up to two frames that are already on their way still read the
old meshes. Then **`Teardown`**, **the new scene**, **forget the selection** (it is an
index into the old scene), and **`Setup`**.

`Setup` can fail, too, if rarely. The old meshes are gone by then. So `Record` must be able
to live without a finished `Setup`.

</details>

<a id="ch14-switch"></a>

### Attempt CH14-switch: another file, or none at all

Write `void SwitchToFile(int index)` and the list in the panel.

- `m_status`, a `std::string`, holds the last error for the panel, and is empty when all is
  well. TinyUSDZ's messages are long. The log gets all of it, the panel only the first
  line, in red.
- Chapter 8's `requireSafeDeviceIdle(m_context.vulkan.device, "switching USD files")` waits
  for the GPU. It returns `VK_ERROR_DEVICE_LOST` when there is nobody left to wait for;
  then keep what you have, and say so.
- `m_ready`, a `bool` beside the scene renderer, says that `Setup` has finished. `Setup`
  sets it last, and `Teardown` clears it first.
- What else in the demo knows something about the old scene? Look through the header.
- The panel's list is an ImGui combo, first in `DrawPanel`. And `DrawPanel` has to stay the
  first thing in `Update`. What would go wrong if it came last?
- `Record`, when `m_ready` is false: what does Chapter 9, section 4 ask of every `Record`,
  whatever else it draws?

**Acceptance:** Checkpoint 6.

**Transfer:** the viewer's `Resize` only notes the size of the window, and `SwitchToFile`
does not call it. In a later chapter the viewer will own images as large as the window. What
has to change here then?

<details>
<summary>Hint 1: what points into the old scene</summary>

The editor's selection, `m_editor`, and `m_controlledCamera`, the node whose camera the
controllers hold input for. Set both back, and the next `Update` treats the new file's
camera as a new one.

</details>

<details>
<summary>Hint 2: a list made from the old scene</summary>

`Update` collects the draws, and `Record` hands them to the renderer by number. If the file
changes between the two, the numbers belong to the old meshes.

</details>

<details>
<summary>Hint 3: a frame without a scene</summary>

Every `Record` clears the scene target and hands it back, so that the renderer can show it.
Open the pass, close it, hand back, and return success.

</details>

<details>
<summary>Worked solution: <code>SwitchToFile</code></summary>

In `UsdViewerDemo.h`, among the functions, after `m_sceneRenderer`, and after
`m_selectedFile`:

```cpp
    void SwitchToFile(int index);

    bool                           m_ready = false;   // Setup finished: the scene renderer can draw

    std::string                   m_status;              // the last import's error, shown in the panel
```

The end of `Setup`, and `Teardown`:

```cpp
    m_ready = true;
    return InitializationResult::success();
```

```cpp
// GPU objects only. The imported scene, the camera, and every edit stay in m_scene.
void UsdViewerDemo::Teardown()
{
    m_ready = false;
    m_sceneRenderer.Shutdown();
}
```

```cpp
// Replace the scene with another file's. The new file is loaded first, on the
// CPU: if it fails, the old scene stays and the panel says why. Only then are
// the GPU copies replaced, after waiting for the frames that still draw them.
void UsdViewerDemo::SwitchToFile(int index)
{
    scene::Scene loaded;
    if (auto result = loadScene(m_paths[static_cast<size_t>(index)], loaded); !result)
    {
        // All of it to the log; only the first line to the panel, because
        // TinyUSDZ follows it with a stack of its own source locations.
        Log::error(result.message());
        const std::string message = result.message();
        m_status = message.substr(0, message.find('\n'));
        return;
    }

    if (vulkan_graphics::requireSafeDeviceIdle(m_context.vulkan.device, "switching USD files") == VK_ERROR_DEVICE_LOST)
    {
        m_status = "Device lost while switching USD files; the previous scene was retained for shutdown.";
        Log::error(m_status.c_str());
        m_ready = false;
        return;
    }
    Teardown();
    m_scene            = std::move(loaded);
    m_editor           = {};
    m_controlledCamera = scene::INVALID_NODE;
    m_selectedFile     = index;
    m_status.clear();
    if (auto result = Setup(m_context); !result)
    {
        Log::error(result.message());
        m_status = result.message();
    }
}
```

At the top of the panel, right after `beginDemoPanel`:

```cpp
        const char* current = m_files.empty() ? "(none)" : m_files[static_cast<size_t>(m_selectedFile)].c_str();
        if (ImGui::BeginCombo("File", current))
        {
            for (int i = 0; i < static_cast<int>(m_files.size()); ++i)
            {
                if (ImGui::Selectable(m_files[static_cast<size_t>(i)].c_str(), i == m_selectedFile) &&
                    i != m_selectedFile)
                {
                    SwitchToFile(i);
                }
            }
            ImGui::EndCombo();
        }
        if (!m_status.empty())
        {
            ImGui::PushTextWrapPos(280.0f);   // a long path wraps instead of widening the panel
            ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%s", m_status.c_str());
            ImGui::PopTextWrapPos();
        }
```

The switch happens inside the combo, while ImGui is still building the frame. That is
allowed: ImGui knows nothing of the scene renderer, and `m_files` does not change. In
`Update` the call gets a comment, so that nobody moves it. It is step 1 now, so write a 2
into the comment of the controllers below it:

```cpp
    // 1. The viewer's own panel first: picking another file replaces m_scene,
    //    and everything below must see the new one.
    DrawPanel();
```

And `Record` begins with this. Its later lines with `commandBuffer` and `clearColor` go:

```cpp
    const VkCommandBuffer   commandBuffer = frame.commandBuffer;
    const VkClearColorValue clearColor{ { 0.02f, 0.02f, 0.03f, 1.0f } };

    // An incomplete setup/rebuild cannot use the normal scene bindings or writes.
    // Partial resources may still be owned. Clear and hand back the scene target
    // until setup succeeds, as Chapter 09 asks of every active Record.
    if (!m_ready)
    {
        vulkan_graphics::beginScenePass(commandBuffer, frame.targets, &clearColor);
        vulkan_graphics::endScenePass(commandBuffer);
        vulkan_graphics::handBackSceneTarget(commandBuffer, frame.targets);
        return InitializationResult::success();
    }
```

Without the clear the old file's last picture would stay behind the panels. After a resize
it would be worse: the new target has never been written, and validation says so.

**The transfer.** Those images die in `Teardown` with everything else, and `Setup` does not
know how large they have to be. So `SwitchToFile` must call `Resize` after `Setup`, as the
renderer does, and the demo has to remember the targets for that. Chapter 22 does it.

</details>

> **Memory:** a scene ends as a whole. Its nodes, meshes and images belong to one
> `Scene`, and their GPU copies to one `SceneRenderer`. So nobody asks what is
> still needed: wait for the GPU, let go of everything, and start again.

(If nodes have scripts, those keep names of the old scene, and have to go with it. [Chapter 66, section 6](66-Cleaning-Up.md#6-a-scene-that-goes-as-a-whole)
asks in which order.)

<a id="usd-hierarchy-checkpoint"></a>

### Checkpoint 6: one click

1. Go from `Basics.usda` to `Basics_ZUpCm.usda` and back. The picture stays, and so do the
   camera's numbers. Only the tree shows that it is another file.
2. Pick `FirstStage.usda`, Chapter 13's file. The log says that a `Mesh` was skipped. That
   is Part 2.
3. Put a copy of a scene with one `]` deleted into the folder that the viewer reads, and call it
   `Broken.usda`. Start again with `--scene Basics.usda`, and pick it.
4. Move the box, choose another demo, and come back. Then pick another file, and come back.

<details>
<summary>What you see at 3 and 4</summary>

3. The panel shows the first line of the message in red. The old scene is still there, and
   you can still change it. The log has the line and the column. A good file clears the
   message.
4. After the other demo the box is where you put it. After the other file it is in its old
   place, because picking a file reads it again.

</details>

Validation stays silent through all of it. This is a complete viewer, and a good place to
stop for a day.

---
<a id="usd-polygons"></a>

# Part 2 — The polygons (sections 11–15)

Real files hold meshes with points of their own. This part reads them. The scene for it is
`Assets/Scenes/Facing.usda`: three cubes, written in three different ways, which must look
the same in the end, and above them a gem with eight faces. Appendix A prints the first
cube. Have a look at it now.

## 11. Polygons to triangles

A mesh in USD says in two arrays how its points make faces. `faceVertexCounts` says how
many corners each face has, and `faceVertexIndices` lists the corners of one face after
the other, each as the number of a point. The graphics card wants triangles.

**Work it out:** a face has five corners, v₀ to v₄. Cut it into triangles that keep its
winding. How many does a face with *n* corners give? And for which shape does your way of
cutting go wrong?

<details>
<summary>Check your answer</summary>

(v₀, v₁, v₂), (v₀, v₂, v₃), (v₀, v₃, v₄): a **fan** that starts in the first corner. It has
*n* − 2 triangles.

It is right for every shape without an inward corner. In an L or a star some of the
triangles lie outside the shape, and others cover each other. Blender can write triangles
if you ask it to (section 15), and TinyUSDZ brings *earcut*, which cuts such shapes
correctly (`src/external/mapbox/earcut/earcut.hpp`). None of this chapter's files needs
it.

</details>

A triangle's corner must not forget where it came from. In section 12 you will ask it which
face it belongs to, which point it uses, and which corner of the file it was:

```cpp
// File scope, above the namespace block. Section 11: one entry per triangle corner,
// remembering the three numbers that USD's interpolation modes index by.
struct Corner
{
    uint32_t face;         // which polygon: uniform data, GeomSubsets
    uint32_t faceVertex;   // position in faceVertexIndices: faceVarying data
    uint32_t point;        // faceVertexIndices[faceVertex]: vertex data, positions
};
```

<a id="ch14-fan"></a>

### Attempt CH14-fan: the first meshes on the screen

Write the function that cuts, at file scope:

```cpp
static std::vector<Corner> triangulate(const std::vector<int32_t>& counts, const std::vector<int32_t>& indices,
                                       size_t pointCount, std::vector<uint32_t>& faceStart, std::string& problem);
```

- It returns three corners for each triangle, face after face.
- `faceStart[f]` is where the corners of face *f* begin in the result. It has one entry
  more than there are faces, so that `faceStart[f + 1]` is always the end. Section 13 needs
  it.
- A face with fewer than three corners is allowed, and draws nothing.
- The file can lie. In which two ways can these arrays make you read past the end of
  another one? Then the result is empty, and `problem` says what is wrong.

Then use it, in `importMesh`:

```cpp
static void importMesh(ImportContext& context, const tinyusdz::Prim& prim, const tinyusdz::GeomMesh& mesh,
                       pf::scene::NodeIndex node, const std::string& path);
```

- `mesh.get_points(time)`, `get_faceVertexCounts(time)` and `get_faceVertexIndices(time)`
  give you the arrays. The time is Chapter 13's default time,
  `tinyusdz::value::TimeCode::Default()`.
- A mesh with a problem, or without a triangle, is skipped with a warning. Its node stays.
- A mesh with faces of more than four corners is noted in the log. If a prop looks wrong
  one day, you will know where to look.
- A mesh that does not say `subdivisionScheme = "none"` gets a warning. USD's own default is
  `catmullClark`: such a mesh asks to be drawn as a smooth surface, and its points are only
  the cage of it (Chapter 13, section 9). You draw the cage.
- **For now** every corner becomes a vertex of its own, and every triangle has one normal,
  `cross(b − a, c − a)` (Chapter 11, section 4). Section 12 replaces that part. One
  submesh, with `DEFAULT_MATERIAL`, holds all of it, and `addMesh` does the rest.
- A mesh may also say `orientation`, as in section 4. Do not read it yet: hand on `false`. At
  checkpoint 7 you see what that does.
- The walk has to know the type. `asXformable` gets `GeomMesh`, and `importPrim` a branch.

**Acceptance:** Checkpoint 7.

**Transfer:** a face with four corners has one inward corner. Your fan cuts it from v₀ to
v₂. For which of its four corners is that right?

<details>
<summary>Hint 1: two loops</summary>

The outer one goes through the faces and remembers where each begins in `indices`. The
inner one goes from the second corner to the last but one, and each step is a triangle: the
face's first corner, this one, and the next.

</details>

<details>
<summary>Hint 2: how the file can lie</summary>

The counts can add up to more corners than `indices` has. And an index can name a point
that is not there; it is an `int32_t`, so it can be negative, too. Look at both before you
use the number.

</details>

<details>
<summary>Hint 3: the end of <code>importMesh</code>, for now</summary>

Go through the corners three at a time. `points[corner.point]` has `x`, `y` and `z`. The new
vertex's number is `data.vertices.size()` before you add it.

</details>

<details>
<summary>Worked solution: a fan, and flat triangles</summary>

```cpp
// File scope, above the namespace block. Section 11: fan triangulation. Polygon
// (v0, v1, ..., vn-1) becomes (v0, v1, v2), (v0, v2, v3), ... - exact for convex
// polygons. faceStart[f] is face f's first corner; faces with fewer than three
// vertices produce none. An empty result with `problem` set means the topology
// is invalid and the mesh must be skipped.
static std::vector<Corner> triangulate(const std::vector<int32_t>& counts, const std::vector<int32_t>& indices,
                                       size_t pointCount, std::vector<uint32_t>& faceStart, std::string& problem)
{
    std::vector<Corner> corners;
    faceStart.assign(counts.size() + 1, 0);

    size_t offset = 0;
    for (size_t face = 0; face < counts.size(); ++face)
    {
        faceStart[face] = static_cast<uint32_t>(corners.size());
        const size_t count = static_cast<size_t>(std::max(counts[face], 0));
        if (offset + count > indices.size())
        {
            problem = "faceVertexCounts adds up to more than faceVertexIndices holds";
            return {};
        }
        for (size_t i = offset; i < offset + count; ++i)
        {
            if (indices[i] < 0 || static_cast<size_t>(indices[i]) >= pointCount)
            {
                problem = std::format("faceVertexIndices[{}] = {} is not a point", i, indices[i]);
                return {};
            }
        }
        for (size_t i = 1; i + 1 < count; ++i)
        {
            for (const size_t faceVertex : { offset, offset + i, offset + i + 1 })
            {
                corners.push_back({ .face       = static_cast<uint32_t>(face),
                                    .faceVertex = static_cast<uint32_t>(faceVertex),
                                    .point      = static_cast<uint32_t>(indices[faceVertex]) });
            }
        }
        offset += count;
    }
    faceStart[counts.size()] = static_cast<uint32_t>(corners.size());
    return corners;
}
```

`importMesh`, after `addMesh`:

```cpp
// File scope, above the namespace block. Sections 11-13: a UsdGeomMesh.
static void importMesh(ImportContext& context, const tinyusdz::Prim& prim, const tinyusdz::GeomMesh& mesh,
                       pf::scene::NodeIndex node, const std::string& path)
{
    const double time = tinyusdz::value::TimeCode::Default();
    const std::vector<tinyusdz::value::point3f> points  = mesh.get_points(time);
    const std::vector<int32_t>                  counts  = mesh.get_faceVertexCounts(time);
    const std::vector<int32_t>                  indices = mesh.get_faceVertexIndices(time);

    std::vector<uint32_t>     faceStart;
    std::string               problem;
    const std::vector<Corner> corners = triangulate(counts, indices, points.size(), faceStart, problem);
    if (corners.empty())
    {
        Log::warning(std::format("{}: skipped, {}.", path, problem.empty() ? "no triangles" : problem).c_str());
        return;
    }
    if (std::any_of(counts.begin(), counts.end(), [](int32_t count) { return count > 4; }))
    {
        Log::info(std::format("{}: has polygons with more than four sides; fan triangulation is "
                              "right only if they are convex.", path).c_str());
    }

    // USD's fallback is "catmullClark": a mesh that does not say "none" asks to be
    // drawn as a subdivision surface, and its points are only the control cage.
    if (mesh.subdivisionScheme.get_value() != tinyusdz::GeomMesh::SubdivisionScheme::SubdivisionSchemeNone)
    {
        Log::warning(std::format("{}: asks for subdivision, which this importer does not do; "
                                 "drawing its control cage.", path).c_str());
    }
```

and for now it ends like this:

```cpp
    // Until section 12: every corner is a vertex, and every triangle has one normal.
    pf::scene::MeshData data;
    for (size_t c = 0; c < corners.size(); c += 3)
    {
        const auto at = [&](size_t corner) {
            const auto& p = points[corners[corner].point];
            return glm::vec3(p.x, p.y, p.z);
        };
        const glm::vec3 normal = glm::normalize(glm::cross(at(c + 1) - at(c), at(c + 2) - at(c)));
        for (size_t corner = c; corner < c + 3; ++corner)
        {
            data.indices.push_back(static_cast<uint32_t>(data.vertices.size()));
            data.vertices.push_back({ .position = at(corner), .normal = normal });
        }
    }
    data.submeshes.push_back({ .firstIndex    = 0,
                               .indexCount    = static_cast<uint32_t>(data.indices.size()),
                               .materialIndex = pf::scene::DEFAULT_MATERIAL });
    addMesh(context, prim, std::move(data), false, node);
}
```

In `asXformable`, after `Xform`:

```cpp
    if (const auto* mesh = prim.as<tinyusdz::GeomMesh>())     { return mesh; }
```

and in the walk a first branch, so that the sphere's `if` becomes an `else if`:

```cpp
    if (const auto* mesh = prim.as<tinyusdz::GeomMesh>())
    {
        importMesh(context, prim, *mesh, node, path);
    }
    else if (const auto* sphere = prim.as<tinyusdz::GeomSphere>())
    {
        double radius = 1.0;   // USD's default; the library's own is 2
        if (!sphere->radius.is_value_empty()) { sphere->radius.get_value().get_default(&radius); }
        importShape(context, prim, *sphere, pf::scene::makeUvSphere(static_cast<float>(radius)), node);
    }
```

**The transfer.** For v₀ and v₂. The cut has to begin or end in the inward corner. If it is
v₁ or v₃, one of the two triangles lies outside the face.

</details>

### Checkpoint 7: three cubes in a row

Run it with `--scene Facing.usda`. The three cubes in the file are:

- `RightHanded`, an ordinary cube;
- `LeftHanded`, whose first face is `[3, 2, 1, 0]` where the first cube has
  `[0, 1, 2, 3]`, and so on for each face. It also says
  `uniform token orientation = "leftHanded"`;
- `Mirrored`, an ordinary cube again, below a parent with a scale of (−1, 1, 1).

**Predict** which of them look right, before you look.

<details>
<summary>What you see</summary>

`RightHanded` is right. So is `Mirrored`, because the renderer sees the mirror. You look
*into* `LeftHanded`: its corners run clockwise, and nobody has read yet that it says so.

The gem has facets, although the file has smooth normals for it. Section 12 reads both.

</details>

`FirstStage.usda` shows its table top now, at (1, 0.5, 0), where you had put it in Chapter
13. The log warns that it asks for a subdivision.

---

## 12. Primvars become vertex attributes

First the left-handed cube. This line follows the subdivision warning, and `leftHanded`
goes into `addMesh` in place of `false`:

```cpp
    const bool leftHanded = mesh.orientation.get_value() == tinyusdz::Orientation::LeftHanded;
```

Then the normals and texture coordinates. Chapter 13, section 9 has a table: which
value of an array belongs to a corner, for each way in which a file can spread its values
over a mesh. A `Corner` knows the three numbers that this takes.

<a id="ch14-primvar-corner"></a>

### Attempt CH14-primvar-corner: the right value for a corner

Turn that table into two functions at file scope:

```cpp
static size_t elementFor(tinyusdz::Interpolation interpolation, const Corner& corner);
static size_t expectedLength(tinyusdz::Interpolation interpolation, size_t faces, size_t points, size_t faceVertices);
```

- `elementFor` says which element of the array belongs to the corner. For a corner with
  `face = 2`, `point = 7` and `faceVertex = 11`, the five kinds give 0, 2, 7, 7 and 11.
- `expectedLength` says how long the array has to be. For a mesh with 4 faces, 9 points and
  16 corners: 1, 4, 9, 9 and 16. Whoever reads an array checks its length once with it.
- `tinyusdz::Interpolation` has the values `Constant`, `Uniform`, `Vertex`, `Varying`,
  `FaceVarying`, and one for "none of these". What should the two return for that one, so
  that no array can be read by mistake?

**Acceptance:** the numbers above, on paper or in a debugger. Checkpoint 8 needs both.

**Transfer:** a file has a texture coordinate for each corner, 24 for a cube. Someone
deletes the last one. What happens with your two functions, and what would happen without
the second?

<details>
<summary>Hint 1: whose value is it?</summary>

The name of the interpolation says it: the prim's, the face's, the point's, or the
corner's. `Corner` has a number for each but the first.

</details>

<details>
<summary>Hint 2: corners of the file, not of the triangles</summary>

A face with four corners gives six corners of triangles, but the file has only four values
for it. That is why `Corner` keeps `faceVertex`.

</details>

<details>
<summary>Hint 3: the unknown kind</summary>

A length of 0 fits no array that has something in it, so the array is refused before
anyone asks for an element. For the element itself take the largest `size_t`, `SIZE_MAX`:
if it ever were used, a Debug build would stop you at once.

</details>

<details>
<summary>Worked solution: two switches</summary>

```cpp
// File scope, above the namespace block. Section 12: which element of a primvar's
// array belongs to a corner. The interpolation says what the array is indexed by.
static size_t elementFor(tinyusdz::Interpolation interpolation, const Corner& corner)
{
    switch (interpolation)
    {
    case tinyusdz::Interpolation::Constant:    return 0;
    case tinyusdz::Interpolation::Uniform:     return corner.face;
    case tinyusdz::Interpolation::Vertex:
    case tinyusdz::Interpolation::Varying:     return corner.point;     // the same for a polygon mesh
    case tinyusdz::Interpolation::FaceVarying: return corner.faceVertex;
    default:                                   return SIZE_MAX;
    }
}
```

```cpp
// File scope, above the namespace block. Section 12: how long a primvar's array must
// be for its interpolation - anything else is a malformed file.
static size_t expectedLength(tinyusdz::Interpolation interpolation, size_t faces, size_t points, size_t faceVertices)
{
    switch (interpolation)
    {
    case tinyusdz::Interpolation::Constant:    return 1;
    case tinyusdz::Interpolation::Uniform:     return faces;
    case tinyusdz::Interpolation::Vertex:
    case tinyusdz::Interpolation::Varying:     return points;
    case tinyusdz::Interpolation::FaceVarying: return faceVertices;
    default:                                   return 0;
    }
}
```

**The transfer.** 23 is not 24, so the array is refused, with a warning, and the mesh is
drawn without texture coordinates. Without the check, `elementFor` would return 23 for the
last corner, one past the end.

</details>

### Normals

A mesh may have normals, or none. The three cubes have none. Then you make one for each
face. A face can have more than three corners, and its first three may lie on one line, so
`cross(b − a, c − a)` is not good enough. **Newell's method** takes all of them. For every
edge from a corner *a* to the next corner *b* it adds `cross(a, b)`, with *a* and *b* as
positions.

**Work it out** for the square (0, 0, 0), (1, 0, 0), (1, 1, 0), (0, 1, 0). Where does the
sum point, and how long is it? (Chapter 12, section 5 has the cross product.) And what is
different for a left-handed mesh?

<details>
<summary>Check your answer</summary>

The four products are 0, (0, 0, 1), (0, 0, 1) and 0. The sum is (0, 0, 2). It points to the
side from which the corners run counter-clockwise, and its length is twice the area. So
large and small parts of a bent face count as much as they should, and three corners in a
line do no harm.

A left-handed mesh's front is the other side, so its normal is the negative.

</details>

`mesh.get_normals(time)` returns the file's normals, whichever of the two names they have,
and `get_normalsInterpolation()` says how they are spread. If there are none, or if their
number is wrong, you compute them, and then they are `Uniform`:

```cpp
    // Normals: authored ones if their array fits their interpolation, else one flat
    // normal per face.
    std::vector<glm::vec3> normals;
    tinyusdz::Interpolation normalInterpolation = mesh.get_normalsInterpolation();
    for (const auto& n : mesh.get_normals(time)) { normals.emplace_back(n.x, n.y, n.z); }
    if (!normals.empty() &&
        normals.size() != expectedLength(normalInterpolation, counts.size(), points.size(), indices.size()))
    {
        Log::warning(std::format("{}: {} normals do not match their interpolation; computing flat normals.",
                                 path, normals.size()).c_str());
        normals.clear();
    }
    if (normals.empty())
    {
        // Newell's method: the sum of cross products around the polygon is a vector
        // along its normal, pointing the way its vertices wind counter-clockwise.
        // A left-handed mesh's front is the other side.
        normalInterpolation = tinyusdz::Interpolation::Uniform;
        normals.assign(counts.size(), glm::vec3(0.0f));
        size_t offset = 0;
        for (size_t face = 0; face < counts.size(); ++face)
        {
            const size_t count = static_cast<size_t>(std::max(counts[face], 0));
            glm::vec3 sum(0.0f);
            for (size_t i = 0; i < count; ++i)
            {
                const auto& a = points[static_cast<size_t>(indices[offset + i])];
                const auto& b = points[static_cast<size_t>(indices[offset + (i + 1) % count])];
                sum += glm::cross(glm::vec3(a.x, a.y, a.z), glm::vec3(b.x, b.y, b.z));
            }
            const float length = glm::length(sum);
            normals[face] = (length > 0.0f ? sum / length : glm::vec3(0.0f, 1.0f, 0.0f)) * (leftHanded ? -1.0f : 1.0f);
            offset += count;
        }
    }
```

They stay in the mesh's own space, as the points do. The normal matrix (Chapter 11, section
13) carries them into the world.

### Texture coordinates

They are in the primvar `st`, usually. Older versions of Blender called it after the UV map.
So this function asks for `st`, and otherwise takes the first primvar that has the right
type. `flatten_with_indices` undoes the numbering of an indexed primvar (Chapter 13, section
9), so nobody after it has to know:

```cpp
// File scope, above the namespace block. Section 12: the texture coordinates. USD's
// name for them is `st`; Blender wrote the UV map's own name (`UVMap`) before 4.x,
// so fall back to the first texCoord2f[] primvar there is.
static bool readUvs(const tinyusdz::GeomMesh& mesh, std::vector<glm::vec2>& uvs,
                    tinyusdz::Interpolation& interpolation, std::string& name)
{
    tinyusdz::GeomPrimvar primvar;
    bool found = mesh.get_primvar("st", &primvar);
    if (!found)
    {
        for (const tinyusdz::GeomPrimvar& candidate : mesh.get_primvars())
        {
            if (candidate.type_name() == "texCoord2f[]")
            {
                primvar = candidate;
                found   = true;
                break;
            }
        }
    }
    if (!found)
    {
        return false;
    }

    // flatten_with_indices expands an indexed primvar (values + indices) into one
    // value per element, so the code below never sees the indices.
    std::vector<tinyusdz::value::texcoord2f> texcoords;
    std::vector<tinyusdz::value::float2>     float2s;
    uvs.clear();
    if (primvar.flatten_with_indices(&texcoords))
    {
        for (const auto& t : texcoords) { uvs.emplace_back(t.s, t.t); }
    }
    else if (primvar.flatten_with_indices(&float2s))
    {
        for (const auto& t : float2s) { uvs.emplace_back(t[0], t[1]); }
    }
    else
    {
        return false;
    }
    interpolation = primvar.get_interpolation();
    name          = primvar.name();
    return true;
}
```

```cpp
    std::vector<glm::vec2>  uvs;
    tinyusdz::Interpolation uvInterpolation = tinyusdz::Interpolation::Constant;
    std::string             uvName;
    if (readUvs(mesh, uvs, uvInterpolation, uvName) &&
        uvs.size() != expectedLength(uvInterpolation, counts.size(), points.size(), indices.size()))
    {
        Log::warning(std::format("{}: primvars:{} does not match its interpolation; ignoring it.",
                                 path, uvName).c_str());
        uvs.clear();
    }
```

**Work it out:** in USD (0, 0) is the *bottom* left corner of a picture. Where Vulkan reads
a picture, it is the *top* left one. What do you do, with which of the two numbers, and at
how many places in the program?

<details>
<summary>Check your answer</summary>

`v` becomes `1 − v`, and `u` stays. At exactly one place, right here, when the vertex is
made. If a texture stands on its head in Chapter 15, repair it nowhere else, or it will
stand on its head again for the next file.

</details>

### One vertex for corners that agree

> **Jump:** in Chapter 11 *you* decided how many vertices a corner needs. Here the file
> decides, and it does not even speak of vertices. A **point** is a place. A **vertex** is a
> place *and everything else that is spread over the surface from there*. A cube's corner is
> one point and three vertices, because it has three normals. So the number of a mesh's
> vertices comes from its normals and texture coordinates, and not from its points.

**Work it out** for the gem. It has 6 points, four round its middle, one at the top and one
at the bottom. Its normals are `vertex`. Each of its 8 triangles begins at the top or the
bottom, and goes from there to one point of the middle and to the next. And its texture
coordinates are:

```text
texCoord2f[] primvars:st = [(0, 0), (1, 0), (0.5, 1)] (
    interpolation = "faceVarying"
)
int[] primvars:st:indices = [0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2]
```

How many vertices does it need?

<details>
<summary>Check your answer</summary>

Ten. The top and the bottom are always the first corner of their triangles and always have
(0, 0), so one vertex is enough for each. A point of the middle is the second corner of two
triangles and the third corner of two others. So it needs one vertex with (1, 0) and one
with (0.5, 1): four times two, and two.

</details>

<a id="ch14-merge"></a>

### Attempt CH14-merge: corners become vertices

Replace the part that you wrote for now. After it, `data.vertices` holds every different
vertex once, and `cornerVertex[c]` is the number of the vertex that corner *c* uses.

- Each corner takes its position, its normal and its texture coordinate, each by its own
  interpolation.
- Two corners get the same vertex exactly when all three agree. Not "nearly": if a file
  makes a difference, its author meant it.
- `Vertex` also has a `tangent`. It stays zero until Chapter 15.
- The index buffer is `cornerVertex` then, and still one submesh. Section 13 divides it.

**Acceptance:** Checkpoint 8.

**Transfer:** Blender's smooth ball has 266 points and gets 323 vertices. Its normals agree
wherever faces meet. So where do the 57 others come from?

<details>
<summary>Hint 1: a dictionary</summary>

You need to know whether you have seen these numbers before, and which vertex you made of
them. That is a map from the numbers to a vertex.

</details>

<details>
<summary>Hint 2: what the key is</summary>

Eight floats, in a `std::array<float, 8>`. A `std::map` can compare two of these by itself.

</details>

<details>
<summary>Hint 3: look and insert in one step</summary>

`try_emplace(key, number)` inserts if the key is new, and returns where the entry is and
whether it is new. The number to insert is `data.vertices.size()`, taken before the vertex
is added.

</details>

<details>
<summary>Worked solution: the merge</summary>

```cpp
    // One vertex per distinct (position, normal, uv): corners that agree on all
    // three share a vertex, corners that differ in any one get their own. That is
    // what turns USD's per-corner (faceVarying) data into one index buffer.
    pf::scene::MeshData                         data;
    std::vector<uint32_t>                       cornerVertex(corners.size());
    std::map<std::array<float, 8>, uint32_t>    vertexOf;   // position, normal, uv -> vertex
    for (size_t c = 0; c < corners.size(); ++c)
    {
        const Corner&          corner = corners[c];
        const auto&            p      = points[corner.point];
        const glm::vec2        uv     = uvs.empty() ? glm::vec2(0.0f) : uvs[elementFor(uvInterpolation, corner)];
        const pf::scene::Vertex vertex{
            .position = glm::vec3(p.x, p.y, p.z),
            .normal   = normals[elementFor(normalInterpolation, corner)],
            .uv       = glm::vec2(uv.x, 1.0f - uv.y),   // USD's v runs up from the bottom; Vulkan's down from the top
            .tangent  = glm::vec4(0.0f),                // chapter 15
        };
        const std::array<float, 8> key{ vertex.position.x, vertex.position.y, vertex.position.z,
                                        vertex.normal.x, vertex.normal.y, vertex.normal.z,
                                        vertex.uv.x, vertex.uv.y };
        const auto [it, inserted] = vertexOf.try_emplace(key, static_cast<uint32_t>(data.vertices.size()));
        if (inserted)
        {
            data.vertices.push_back(vertex);
        }
        cornerVertex[c] = it->second;
    }
```

and, until section 13:

```cpp
    data.indices = cornerVertex;
    data.submeshes.push_back({ .firstIndex    = 0,
                               .indexCount    = static_cast<uint32_t>(data.indices.size()),
                               .materialIndex = pf::scene::DEFAULT_MATERIAL });
    addMesh(context, prim, std::move(data), leftHanded, node);
}
```

The new includes, `<array>` and `<map>`, are in section 7's list already. A sorted map is
fast enough for a scene that is read once. A mesh with millions of corners would want a hash
map.

**The transfer.** From the texture coordinates. Where the picture's left and right edge meet
on the ball, every point has two of them, and at each pole every triangle has its own.

</details>

### Checkpoint 8: three of a kind

Run it with `--scene Facing.usda`. All three cubes look the same now, with "Normals", too:
the same colors, face for face. The gem is smooth. Select them one after the other: the
inspector says 24 vertices for each cube, and 10 for the gem. "Flip front face" turns all
four inside out together.

If a mesh of your own ever looks wrong and you cannot see why, test it as Chapter 11, section
4 tested the generators: for every triangle, `cross(b − a, c − a)` must point the same way as
its normals. Do that in the mesh's own space, and not in the world. Below a mirror it is the
other way round there, and that is right.

---

## 13. GeomSubsets become submeshes

One mesh can have several materials. A file writes that as children of the mesh, one
**GeomSubset** for each material, and each lists the numbers of its faces. You have had the
same idea since Chapter 11: a `Submesh` is a range of the index buffer with one material.

**Work it out:** what do you have to do with the index buffer, so that each subset's faces
make one range? And what if a face is in two subsets, or in none?

<details>
<summary>Check your answer</summary>

Write it subset by subset, not face by face in the file's order. `faceStart` says where each
face's corners are.

A face in two subsets is a mistake in the file. The first one gets it, so that no face is
drawn twice. The faces in none get a submesh of their own at the end. In a mesh without
subsets those are all of its faces, so this case needs no code of its own.

</details>

**Write it**, in place of the lines after the merge. This call finds the subsets that stand
for materials:

```cpp
tinyusdz::tydra::GetGeomSubsetChildren(prim, tinyusdz::value::token("materialBind"))
```

It returns a `std::vector<const tinyusdz::GeomSubset*>`. A subset's faces are in its
`indices`, an array of `int32_t`. Keep the list of subsets beside the submeshes, in the same
order, with `nullptr` for the faces that are left: Chapter 15 asks each subset for its
material. If a mesh has more than one submesh, the log names them.

<details>
<summary>One way to write it</summary>

```cpp
    // GeomSubsets: each materialBind subset becomes one submesh, a contiguous range
    // of the index buffer, in the order the file lists them; faces no subset claims
    // form one more. Chapter 15 gives each its material; until then all use the default.
    std::vector<const tinyusdz::GeomSubset*> sources =
        tinyusdz::tydra::GetGeomSubsetChildren(prim, tinyusdz::value::token("materialBind"));
    std::vector<std::vector<uint32_t>> facesOf(sources.size());
    std::vector<bool>                  claimed(counts.size(), false);
    for (size_t s = 0; s < sources.size(); ++s)
    {
        std::vector<int32_t> subsetFaces;
        if (const auto value = sources[s]->indices.get_value())
        {
            value.value().get_default(&subsetFaces);
        }
        for (const int32_t face : subsetFaces)
        {
            if (face >= 0 && static_cast<size_t>(face) < counts.size() && !claimed[static_cast<size_t>(face)])
            {
                claimed[static_cast<size_t>(face)] = true;
                facesOf[s].push_back(static_cast<uint32_t>(face));
            }
        }
    }
    std::vector<uint32_t> unclaimed;
    for (size_t face = 0; face < counts.size(); ++face)
    {
        if (!claimed[face]) { unclaimed.push_back(static_cast<uint32_t>(face)); }
    }
    if (sources.empty() || !unclaimed.empty())
    {
        sources.push_back(nullptr);   // the faces no subset claims (or the whole mesh)
        facesOf.push_back(std::move(unclaimed));
    }
```

```cpp
    std::string subsetNames;
    for (size_t s = 0; s < sources.size(); ++s)
    {
        const uint32_t first = static_cast<uint32_t>(data.indices.size());
        for (const uint32_t face : facesOf[s])
        {
            for (uint32_t c = faceStart[face]; c < faceStart[face + 1]; ++c)
            {
                data.indices.push_back(cornerVertex[c]);
            }
        }
        data.submeshes.push_back({ .firstIndex    = first,
                                   .indexCount    = static_cast<uint32_t>(data.indices.size()) - first,
                                   .materialIndex = pf::scene::DEFAULT_MATERIAL });
        subsetNames += sources[s] != nullptr ? " " + sources[s]->name : " (rest)";
    }
    if (sources.size() > 1)
    {
        Log::info(std::format("{}: {} submeshes:{}", path, sources.size(), subsetNames).c_str());
    }

    data.doubleSided = mesh.doubleSided.get_value();
    addMesh(context, prim, std::move(data), leftHanded, node);
}
```

`doubleSided` comes from the file here at last, and `addMesh` turns the triangles of a
left-handed mesh.

</details>

---

## 14. A polygon test scene: `Facing.usda`

`RightHanded` has two subsets that leave one face out: `Caps` with the faces 4 and 5, and
`Sides` with 0, 1 and 2. **Predict** the line in the log.

<details>
<summary>Check your prediction</summary>

`/World/RightHanded: 3 submeshes: Caps Sides (rest)`. Face 3 is in none of the two, so there is a
third part for the rest.

</details>

### Checkpoint 9: the numbers agree

| What | Expected | Because |
| --- | --- | --- |
| The log | `Facing.usda: imported 8 nodes, 4 meshes (44 triangles), 1 cameras.` | three cubes of 12 triangles, and a gem of 8 |
| `RightHanded`, in the inspector | `24 vertices, 3 submesh(es)` | each face has its own normal, so its four corners are its own |
| `Gem` | `10 vertices, 1 submesh(es)` | section 12 |
| The picture | as at checkpoint 8 | all submeshes have the same material until Chapter 15 |

---

## 15. Scenes from Blender

The last test is a file that nobody wrote by hand. `Assets/Scenes/BlenderScene.usdc` comes
from Blender 4.5: a ground, a crate with two materials below an empty that is turned by 30°,
a smooth ball, a mirrored cone, and a camera. Appendix B lists it object by object.

<a id="usd-polygons-checkpoint"></a>

### Checkpoint 10: Blender's scene

Run `--scene BlenderScene.usdc`. You see what Blender's camera sees: the ball on the left,
the cone further back in the middle, the crate on the right. The numbers:

| What | Expected |
| --- | --- |
| The log | `imported 14 nodes, 4 meshes (572 triangles), 1 cameras`; the crate has `2 submeshes`; the cone's bottom, with 16 corners, is noted. One of the nodes is empty: `_materials`, which waits for Chapter 15 |
| Crate, in the world | (1.299, 0.5, −0.75): Blender's (1.5, 0, 0.5), turned by 30°, with Y up |
| Ball, in the world | (−1.5, 0.6, 0), a radius of 0.6, 323 vertices |
| Cone, in the world | (0, 0.5, −2), so it stands on the ground. Its faces are outward although it is mirrored |
| Camera | at (0, 3, 7), 32.27°, near 0.1, far 100 |

**Then find these in the tree and in the inspector.** Each is a rule of this chapter in a
real file:

1. Every object but the empty, `Rig`, is two nodes. What is on the upper one, and what on the lower?
2. The file says Z up. Which node knows?
3. The cone was mirrored by a scale of (−1, 1, 1). What does the inspector show?
4. With "Flip front face" the ground disappears. Why does it not turn inside out?

<details>
<summary>Check your answers</summary>

1. The upper one has the transform, the lower one the mesh or the camera. Blender writes an
   object and its data as two prims.
2. The file's own node, with its −90°.
3. A scale of (−1, 1, 1) and no turn, just as you mirrored it. But in the *file*
   stand a half turn about X and three negative scales. Both are the same matrix, and a matrix
   does not remember how it was made.
4. It is a single face. You look at it from its front, and after the flip that counts as the
   back. There is no other side behind it.

</details>

### Your own scenes

In Blender choose *File ▸ Export ▸ Universal Scene Description*, with these settings:

| Setting (panel) | Value | Why |
| --- | --- | --- |
| Selection Only, Visible Only (General) | off, on | Everything that you can see. |
| Animation (General) | **off** | Your importer reads the default time, and with an animation there may be no default value (Chapter 13, section 10). |
| Convert Orientation (General) | **off** | The file says Z up, and that is true. On, Blender adds a turn to its own root and writes Y. That comes out right as well. |
| Units (General) | Meters | Then the inspector shows Blender's own numbers. Centimetres come out right as well. |
| Normals, UV Maps, Rename UV Maps (Geometry) | on | Blender's own smoothing, and texture coordinates called `st`. |
| Subdivision (Geometry) | **Tessellate** | You get the mesh that Blender shows. *Best Match* writes the cage, with the warning of section 11. |
| Triangulate Meshes (Geometry) | off | On, if a face has an inward corner (section 11). |
| Instancing (Experimental) | **off** | Copies are written out. On, they become references, which Chapter 19 reads. |
| Materials (Materials) | on, *USD Preview Surface* | Chapter 15 reads these. |
| *Backface Culling* on every material (Material Properties ▸ Settings) | **on** | Without it Blender writes `doubleSided = 1`. Your renderer draws both sides then, and a wrong winding shows only in the light. |

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| The scene lies on its back, or you see it from below | The sign of the turn in `stageToEngine` (section 2) |
| A file in centimetres is a hundred times too large | `metersPerUnit` is not in the scale of the file's node |
| Everything is in the wrong place, and the further down the tree the worse | `toGlm` transposes, or the product `parentUsdWorld * usdLocal` is the wrong way round (section 3) |
| The file's camera looks at the sky | The axes were rewritten in every prim, and not in one node (section 2) |
| The near plane cuts into a scene in centimetres | `clippingRange` was multiplied by the scale above the camera as well (section 6) |
| You look into a mirrored ball | The importer repairs the mirror, too (section 4) |
| You look into a mesh that says `leftHanded` | Nobody reads it (section 12) |
| Every texture stands on its head (Chapter 15) | `1 - v` is missing in section 12, or stands somewhere else a second time |
| Facets on a smooth ball from Blender | It was exported without normals |
| A mesh from Blender looks the same with the flip and without, and only its light changes | It is `doubleSided`: tick *Backface Culling* on its material |
| `skipped N prim(s) of type ...` | Lights wait for Chapter 16, instances for Chapter 19 |
| A thing is missing, and the log does not name it | It says `active = false`, or it is a reference, which nobody follows (Chapter 13, section 11). `LogUsdPrimTree` shows what is in the file |
| A new file in `Assets/Scenes` is not in the list | The list is read once, at the start, and the folder is copied only when the project is built (Chapter 13, section 6) |
| A crash, or the wrong meshes, right after picking another file | `DrawPanel` is not the first thing in `Update`, or `Teardown` ran before the device was idle (section 10) |
| After picking another file a node is selected that you never chose | `m_editor` was not set back |
| Everything is there twice when you come back from another demo | `Setup` imports each time, and not only into an empty scene (section 1) |
| The viewer does not start, and the list of demos says `Could not load ...` | The file that it begins with is broken. Repair it, or start with `--scene` and another one |
| `C4702: unreachable code` in Release | The pair of `#pragma`s round the library's includes (section 7) |

---

## Exit check

Run `SandboxGame --demo USD` with validation on, under the [hygiene every exit
check assumes](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] Debug, Release and Dist build without a warning. Only the last two show whether
      section 7's `#pragma`s are right.
- [ ] The numbers of checkpoints 4, 9 and 10 are yours.
- [ ] Go through every file in the list, and back. Validation stays silent, and nothing is
      inside out.
- [ ] Pick `ShadowTest.usda` and turn the wheel back until the Camera panel's Distance is
      about 50 m. Choose Fly, and fly close to something. Then choose Orbit: the Distance is
      10 m, and a drag turns the view round a point that far ahead.
- [ ] If you like: rename `Shaders/Scene` beside the executable while the viewer runs, and
      pick another file. The panel says `Creating a mesh pipeline failed.`, and the picture
      is empty. Name the folder back and pick another file, and the viewer has recovered. That is
      `m_ready`.

---

## Appendix A: `Facing.usda`

The cube `RightHanded`, with its two subsets:

```text
    def Mesh "RightHanded"
    {
        int[] faceVertexCounts = [4, 4, 4, 4, 4, 4]
        int[] faceVertexIndices = [0, 1, 2, 3, 5, 4, 7, 6, 1, 5, 6, 2, 4, 0, 3, 7, 3, 2, 6, 7, 4, 5, 1, 0]
        point3f[] points = [(-0.5, -0.5, 0.5), (0.5, -0.5, 0.5), (0.5, 0.5, 0.5), (-0.5, 0.5, 0.5), (-0.5, -0.5, -0.5), (0.5, -0.5, -0.5), (0.5, 0.5, -0.5), (-0.5, 0.5, -0.5)]
        uniform token subdivisionScheme = "none"
        double3 xformOp:translate = (-2, 0.5, 0)
        uniform token[] xformOpOrder = ["xformOp:translate"]

        uniform token subsetFamily:materialBind:familyType = "nonOverlapping"

        def GeomSubset "Caps"
        {
            uniform token elementType = "face"
            uniform token familyName = "materialBind"
            int[] indices = [4, 5]
        }

        def GeomSubset "Sides"
        {
            uniform token elementType = "face"
            uniform token familyName = "materialBind"
            int[] indices = [0, 1, 2]
        }
    }
```

`LeftHanded` and `Mirrored` have the same eight points, and no subsets. `LeftHanded` lists
the corners of each face the other way round and says so. `Mirrored` lists them like
`RightHanded`, and stands below `def Xform "Mirror"` with `translate = (2, 0.5, 0)` and
`scale = (-1, 1, 1)`. The gem has six points, eight triangles, a normal for each point, and
the texture coordinates of section 12.

## Appendix B: the Blender test scene

Reference for section 15. The exported file is on the `start` branch at
`Assets/Scenes/BlenderScene.usdc`, with the script that makes it beside it,
`Assets/Scenes/make_blender_scene.py`. To make the file yourself, open the
script in Blender's *Scripting* workspace, set `EXPORT_PATH` to your
checkout's `Assets/Scenes/BlenderScene.usdc`, and run it. It starts from an
empty file, sets the render size to 1280 × 720 (the camera's aperture follows
its aspect), builds the scene below with its camera as the scene's camera,
gives **every** material *Backface Culling* (exported as `doubleSided = 0`),
and exports with the settings of section 15's table. The scene, in Blender's
own axes (Z up):

| Object | What it is | Position, turn, scale | Material | What it tests |
| --- | --- | --- | --- | --- |
| `Ground` | plane, size 10 | at the origin | `Grey` (0.5, 0.5, 0.5) | single-sided: disappears with the flip |
| `Rig` | an empty | turned 30° about Z | none | a parent with a rotation |
| `Crate` | cube, size 1, child of `Rig` | (1.5, 0, 0.5) | `Red` (0.8, 0.05, 0.05) on the sides, `Blue` (0.05, 0.1, 0.8) on top and bottom | two GeomSubsets |
| `Ball` | UV sphere, 24 segments, 12 rings, radius 1, shaded smooth | (−1.5, 0, 0.6), scale 0.6 | `Yellow` (0.8, 0.6, 0.05) | 528 triangles, smooth normals, 323 vertices |
| `MirroredCone` | cone, 16 vertices, radius 0.5, depth 1 | (0, 2, 0.5), scale (−1, 1, 1) | `Green` (0.1, 0.6, 0.1) | a mirror: the renderer must pick clockwise front faces for it (section 4) |
| `Camera` | 35 mm lens, clipping 0.1 to 100 | (0, −7, 3), aimed at (0, 0, 0.5) | none | the lens and film conversion |

Each material is Principled BSDF with that base color. The script ends with
the export, one call whose arguments are the rows of section 15's table in the
operator's own names:

```python
bpy.ops.wm.usd_export(
    filepath=EXPORT_PATH,
    selected_objects_only=False, visible_objects_only=True,
    export_animation=False,          # default-time values only
    export_meshes=True, export_cameras=True, export_lights=True,
    export_normals=True, export_uvmaps=True, rename_uvmaps=True,   # primvars:st
    export_materials=True, generate_preview_surface=True,
    export_subdivision='TESSELLATE', triangulate_meshes=False,
    use_instancing=False, convert_orientation=False,
    convert_scene_units='METERS')
```

---

Optional, before 15: in [Chapter 63](63-Things-That-End.md) you throw rocks at the nodes of Chapter 12's scene, and learn how a thing
ends while others still have its name. In [Chapter 64](64-A-Script-Moves-A-Node.md), after it, a text file turns the planet, and you change it
while the program runs. [Chapter 65](65-Who-Owns-It-Who-Copies-It.md) asks which copy of a value counts, and in [Chapter 66](66-Cleaning-Up.md) the whole level
begins again. You can come back to 15 after 63, after 64, or after 66.

Next: [15 — Materials and Textures](15-Materials-And-Textures.md)
