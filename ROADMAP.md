# PillowFort

A small Vulkan engine built to relearn modern Vulkan and to host graphics demos,
with a written guide that builds it step by step.

This file says what belongs to the project, in what order the engine is built,
and what comes next. The steps track the engine that Gary writes by following the
guide, on the private branch `main`: a ticked box means that the work is there
and passed its exit check. The finished code of every chapter is on the branch
`reference-main`; its `REFERENCE.md` records what was built, run and measured.

## Goals

1. Relearn Vulkan 1.3 with dynamic rendering and synchronization 2.
2. Keep clean clone to running executable at three commands.
3. Make a new demo cheap: one folder, one class, one line to register it.
4. Teach all of it: a guide whose lessons run early, leave the reader something
   to work out, and end in the same engine.

The engine serves the demos. When the choice is between better engine
architecture and reaching the next demo sooner, pick the demo. A lesson may
still be about how an engine is built, when that is its subject.

## Non-goals

No asset pipeline, general-purpose editor, physics engine, audio, networking, or
shipping game. The engine has no cooking or conversion step: models in other
formats are converted to USD outside it, before use.

No backend-independent graphics abstraction. There is exactly one backend and
the point is to see it clearly. Demo code may call Vulkan directly.

Three things were ruled out here once and are in scope now:

- **A scene graph** (since October 2026): the engine's own tree of nodes with
  transforms, which USD files import into and ImGui edits live. USD types never
  leave the importer.
- **Scene documents** (since October 2026): typed, editable properties, and
  scenes that the viewer saves and loads (Chapter 45). Horizon's generated
  islands are not part of such a document.
- **Scripting** (since December 2026), as lessons: who owns which data, which
  copies of it exist, and how everything is cleaned up. Lua is the example.

## Stack

| Area | Choice |
| --- | --- |
| Host | Windows x64 |
| Compiler | MSVC, C++20 |
| Project generation | Premake 5, vendored at `Vendor/premake5/`. The build is described in Lua only. Python is for tests, for making assets, and for small helpers. |
| Editor | VS Code: F5 builds the program and starts it. Visual Studio opens the same solution. |
| Graphics | Vulkan 1.3, dynamic rendering, synchronization 2 |
| From the Vulkan SDK | Headers and loader, GLM, the Vulkan Memory Allocator, `glslc` |
| Window and input | GLFW 3.4 (submodule) |
| Debug UI | Dear ImGui, docking branch (submodule) |
| Scenes | USD via TinyUSDZ (submodule, built by Premake), from step 14. Not OpenUSD, and no Assimp: other formats are converted outside the engine. |
| Scripts | Lua 5.5.1 (submodule, built by Premake as C), from Chapter 64. A script gets values, never pointers, and only the functions on a short list, with those that the program offers (Chapter 65). |
| Shaders | GLSL compiled to SPIR-V with `glslc` |
| Frames in flight | 2 |
| Configurations | Debug, Release, Dist |
| Frame budget | RTX 4060 Laptop, 1920x1080, 4x MSAA, 60 frames a second |

The Vulkan SDK is a machine prerequisite; `premake5.lua` fails fast when
`VULKAN_SDK` is unset. The submodules are pinned and built from source.

## The three branches

| Branch | What it holds |
| --- | --- |
| `main` | Gary's own engine, and the guide. |
| `start` | Where a reader begins: the build setup, the guide, and the scripts, scenes and tests that the chapters supply. None of the code the chapters write. |
| `reference-main` | The finished code of every chapter, its tests and its records. The guide is edited here and carried to the other two. |

All three are in a private repository. The public copy is `start` alone, and
there its branch is called `main`.

## Layout

The tree at the end of the guide. Each branch has the part it needs.

```text
PillowFort/
├── premake5.lua              Build definition. The only place build settings live.
├── GenerateProjects.bat      Runs premake.
├── Source/
│   ├── PillowFort/           Engine static library, one folder per module
│   │   ├── ErrorReporting/   The log, and the result that every step returns
│   │   ├── Window/           The GLFW window and its events (step 2)
│   │   ├── VulkanGraphics/   Whatever owns Vulkan objects (step 3)
│   │   ├── DebugPanels/      ImGui (step 8)
│   │   ├── Demos/            One folder per demo (step 10)
│   │   ├── Scene/            Cameras, nodes, lights, meshes (step 11)
│   │   ├── UsdImport/        The only code that includes TinyUSDZ (step 14)
│   │   └── Scripting/        The only code that includes Lua (Chapter 64)
│   └── SandboxGame/          Executable. Owns main().
├── Shaders/                  GLSL, one folder per demo or part of the engine
├── Assets/                   Scenes and textures (step 14), and scripts (Chapter 64)
├── ThirdPartyScenes/         Scenes made by others, and what converts them
├── Scripts/                  VSCode.lua writes what F5 does; other helpers
├── Tests/                    Tests, and the tools that check the guide
├── Vendor/                   GLFW, ImGui, TinyUSDZ, Lua, premake5.exe
├── docs/                     The guide. VulkanTutorial.md is its index.
└── Build/                    Generated. Git-ignored.
```

Headers sit beside their implementation. Includes are rooted at `Source/`:

```cpp
#include "PillowFort/ErrorReporting/Log.h"
```

## Building

```bash
git submodule update --init --recursive
```

```bash
./GenerateProjects.bat
```

Then open `Build/Projects/PillowFort.sln`, pick Debug or Release, and build. Or
open the folder in VS Code and press F5: Premake has written what F5 does
(`Scripts/VSCode.lua`), and from then on it regenerates by itself.

Premake expands the `**.cpp` globs **at generation time** and writes a fixed
file list into each `.vcxproj`. Adding, renaming, moving, or deleting a source
file means rerunning `GenerateProjects.bat`. Editing an existing file does not.

Do not add files or change settings from inside Visual Studio; everything under
`Build/` is regenerated output. Source files go on disk, settings go in
`premake5.lua`.

## Status

**Gary's own engine** (what was on the private branch `main` on 2026-12-25): step
1 is done. Next is step 2, the window, which Chapter 2 has you write first. The
instance of step 3 is begun.

**The guide:** 66 chapters are written, and two lessons without a number. Of
Chapter 67 only the first page is there. Chapter 44 is planned. The index,
[docs/VulkanTutorial.md](docs/VulkanTutorial.md), lists every page and says what to
read in which order.

**The finished engine** has the code of every written page. Since 2026-12-29 its
demo `Horizon` has two islands. It starts on the first one, and
`--horizon-island second` opens the other. What was built, run and measured, when
and on which GPU, is in `reference-main`'s `REFERENCE.md`.

### What is next

In the guide. Gary picks every new lesson. These are the newest ones that are written:

| What | State |
| --- | --- |
| **The rework.** Every chapter has become a learning text: something runs earlier, more is left to work out, and the program at the end is the same. | Written, up to Chapter 60. At 83 places in the middle of 14 to 58 only a graphics card can prove the page. 68 of them have been looked at on one, 15 have not |
| **Scripting**, four lessons, read after Chapter 14. Chapter 63: removing things safely. Chapter 64: a Lua script that moves a node. Chapter 65: who owns data and who copies it. Chapter 66: cleaning up. | All four are written, and have run on a graphics card |
| **A normal map from a picture**, the optional third page of Chapter 15. Its last section, read after Chapter 39, gives the island's trees bumps. | Written. On the RTX 4060 Laptop the bumps cost 0.06 ms at the Forest floor |
| **How people solved tiling**, the optional fourth page of Chapter 38. In the finished program its box **Copies** starts ticked. | Written. On the RTX 4060 Laptop the copies cost half a millisecond at first, and a tenth of one at most since they run in one race |
| **Five kinds of trees**, page 2 of Chapter 40: birches, beeches and Scots pines. In the finished program the box **More kinds of trees** is on at the start, and off when `--sky` is given. | Written |
| **Leaves that glow**, page 3 of Chapter 40: the sun comes through the leaves, near and far. The box **Light through leaves** is on in the finished program. | Written |
| **The sky through a crown**, page 4 of Chapter 40: the far trees keep the gaps in their crowns, and each tree takes samples of its own. With one sample for each pixel, the pines before them keep their needles, too. The box **Gaps in far crowns** is on in the finished program. | Written |
| **Bloom**, Chapter 61, a page after Chapter 20, typed into the reader's own program. The finished `Bloom` stays as it is. | Written, and has run on a graphics card |
| **Better clouds**, Chapter 62, two pages after Chapter 28, typed into the reader's own program: firm, torn edges and a finer cube, then the clouds' shade on the land. The island of the finished program starts with all of it; elsewhere it is off until it is switched on. | Written, and has run on a graphics card |
| **Where the water runs**, Chapter 67, after Chapter 39, typed into the reader's own program. A flood from the sea finds the way of the rain for every square of the island. Then one sees where much water comes together. A supplied program checks it, and draws the brooks. | The first page is written |

**These come next, in this order.** Gary picked them on 2026-12-29, for the open world that
is described below. None of these pages is written yet. The last column says into whose
program a page is typed. *Yours* is the one that you write from Chapter 1 on. *Finished* is
the one on `reference-main`, which is not public.

| | Lesson | Where | What you learn or see | Program |
| ---: | --- | --- | --- | --- |
| 1 | **Draft a Plant:** a shape on the bench | Chapter 68, page 1, read after 27 | How to get from a real plant to a dozen corners. You draw its outline on squared paper and write it as one function, with a slider for each number | yours |
| 2 | **Where Does the Time Go?** Two bars | Chapter 69, page 1, read before 40 | One bar for the graphics card and one for the processor show what a frame is spent on, and every part has its name | yours |
| 3 | **A picture that nobody sees** | Chapter 38, page 5 | One small picture made of noise says where a meadow is dry or lush, and where one ground ends and the next begins | yours |
| 4 | **The floor of a wood** | Chapter 39, page 5 | Leaves, stones and rock stand out from flat ground, and under the trees it is darker than in the meadow | yours |
| 5 | **Where the Water Runs:** a land that rivers made, its bays and shores, and a brook | Chapter 67, pages 2 to 4 | Rain cuts valleys into rising ground, until you stand on an island that your own code has made. Then a brook gets a bed of pebbles | yours |
| 6 | **Draft a Plant:** into the meadow, and a lawn | Chapter 68, pages 2 and 3 | Your plant grows in a meadow that closes. Then comes mown grass, closed up to your feet and far into the distance | yours |
| 7 | **Where Does the Time Go?** Sixteen thousand questions, and what a pixel need not ask | Chapter 69, pages 2 and 3 | How to find what takes the time, and how to leave work out while the picture stays the same | yours; page 3: finished |
| 8 | **Many Plants, One Mesh**, and the edge of a wood | Chapter 70, pages 1 and 2, read before 40 | Ferns in colonies and thickets of bushes, each group drawn as one thing. Then a wood that ends in shrubs and young birches | yours |
| 9 | **Moss on stone and bark** | a page of its own, read after lesson 4 | Moss and lichen grow by a rule in the shader, and a stone looks as if it had always lain there | yours |
| 10 | **What a hill hides** | Chapter 40, page 5 | Trees behind a hill are not drawn any more, and the picture stays the same | finished |
| 11 | **A wood that closes** | Chapter 40, page 6 | Trees share out the room among themselves, until from the air there is one closed roof | finished |
| 12 | **A wood from afar** | Chapter 40, page 7 | Far woods become one dark, calm surface | finished |
| 13 | **Sand and wind** | Chapter 48, page 2 | Ripples run across the wind, and each tuft of grass stands on a mound of sand | finished |
| 14 | **One meadow, drawn in four ways** | Chapter 58, page 5 | Near and far grass are drawn in different ways, and yet a patch of straw at your feet goes on to the horizon | finished |

**Added on the same day, beside that order:**

| Lesson | Where | What you learn or see | Program |
| --- | --- | --- | --- |
| **Each part of the picture adapts by itself** (local exposure) | Chapter 59, page 3 | You see into the shade under the trees, and the meadow in the sun is not burnt out | yours |
| **A tree keeps its own shade** | a page of its own, probably after Chapter 39 | Crowns that are bright outside and dark inside, with soft steps between. That light is worked out once, when the program loads | yours |
| **One panel for all levels of detail** | with lesson 12 | At which distance a simpler form of a thing takes over, and how the two blend without a jump | finished |
| **Rooms behind windows** (interior mapping) | Chapter 71, with a demo of its own | A house with a room behind every window, and no triangle for any of these rooms | yours |
| **The land as a table you can edit** | an optional page of Chapter 70, which needs Lua (Chapter 64) | The rules for what grows where move into a text file. You save it, and the meadow grows anew | yours |
| **An island is a scene file** | a part of Chapter 67 | A small USD file beside the maps names the heights, the villages and the places to look from. Another file is another island | yours |
| **Where snow stays** | with the mountains, step 5 of the open world | Snow lies on ledges and in gullies, and steep rock stays bare | yours |

**A scene is a USD file.** From now on every new lesson after Chapter 14 brings its scene as
one (Gary, on 2026-12-29).

Arenas, pools and the other kinds of memory get no chapter. Short notes say where
the guide already uses them, and the index has
[a table](docs/VulkanTutorial.md#memory-across-the-whole-tutorial).

Who sets up the classes: in Chapters 2 to 10 the reader does it from a
description. In Chapters 11 to 14 the public half of a new class is printed, or
the reader starts from a class that is there, and finds what it has to keep. From
Chapter 15 on a class is printed whole.

**Still to be measured on the RTX 4060 Laptop:** the list in `REFERENCE.md`,
"Owed: the RTX 4060 Laptop session". Until then the frame budget is an estimate,
and the 120 m reach of the coast's grass is provisional. The grass reach (item 5)
and the timing of Chapters 37 to 39 (item 3) come first. The other items are
measured when their chapters are worked on.

### The open world

On 2026-12-28 Gary went through 140 things that a good-looking open world can have, and
picked 89 of them for the island. They come in these steps, and one can stop after any of
them. After each step the frame is measured on the RTX 4060 Laptop at the Forest floor and
at Wind edge, its two most expensive places.

The order changed once, on the same day: Gary saw that the woods would stay too thin, and the
land too plain, whatever else is added. The rule that plants the trees allows one in a square
of 16 x 16 m, and the first island is a round plain with thin ridges. Slopes, water, woods,
paths and villages are all worked out from the heights, so the land comes first now.

| Step | What comes |
| --- | --- |
| 1. Switch on what is built | Done, on 2026-12-29: on the RTX 4060 every place takes less than 16.7 ms at 1080p. The island starts with the natural sky, the exposure that adapts, the clouds of Chapter 62 and five kinds of trees. What stands near is drawn first, then the ground, the far trees and the sky ([Chapter 38, page 3](docs/Tutorial/GroundMaterialsSteepAndFar.md#ground-who-comes-first)). Near trees throw a simpler shadow, and the air near the eye is worked out once a frame. The times are in `REFERENCE.md`, "The island's own start look, and bars for the frame's time" |
| 2. An island shaped by rivers | The land is there, since 2026-12-29: a second island beside the first. It is a round bay with one gate to the open sea, two rivers, five villages and three towers. Code makes it out of 33 strokes on a map: the ground rises, rain cuts the valleys, and the sea comes in. `--horizon-island second` opens it. The finished program still starts on the first island, and the chapters and their tests keep that one. Of [Chapter 67](docs/Tutorial/67-Where-The-Water-Runs.md) the first page is written. Next come its pages on how such a land is made, and on an island of the reader's own. No graphics card has drawn the second island yet, so its times are not known |
| 3. Woods that close | Begun: the processor has room for denser woods. At the Forest floor its work for the trees, their shadows and the objects took 9.9 ms, and takes 4.4 now (on the laptop, without the calls to Vulkan). Next, trees behind a hill are no longer drawn. That makes room for about three times as many, a little larger, with young trees below them and an edge where a wood ends |
| 4. Air | Haze that lies in the valleys, dust in the air, light from the clouds, a calm far sea |
| 5. Mountains | A picture of all slopes, so that the light finds every rib. Ragged rock, the shade of mountains |
| 6. The ground | Mixed once and then kept. Straw and herbs, leaves under trees, worn earth, shine where it is wet. No single ground covers more than half of the land |
| 7. The meadow | Grass that depends on its place, a color for each region, gusts in the far grass, dense grass near the eye |
| 8. Paths and brooks | Paths from village to village, brooks that run to the sea, light on the sea floor, and walking at eye height |
| 9. Evening and night | A day on the island, and beams between the trunks |
| 10. Stone | Boulders, dead wood, moss, and cliffs out of pieces |
| 11. Villages | Houses along a lane, fields and hedges, smoke, lit windows |
| 12. Trees, flowers and wings | Several shapes of each tree, no jump between two levels, flowers, gulls |
| 13. Tracks | The creature that walks by itself, sheep, and then snow with footprints |
| 14. Places | A lake, dunes, a cave. Stones that stand out, and rays for far shade, are trials |

The lessons do not follow these steps one by one. They have an order of their own, under
[What is next](#what-is-next): there the ground and the meadow come before the woods.

Between the steps, as a change of scene: soft shadows, shadows of lamps, painted lamps,
reflections, glass, shaders that reload while the program runs, and averaging over frames.

The water at the shore is Gary's own work and stands in no step: foam under a cloud, waves
that calm down at a beach, the surf. Rain and weather are not picked. New models are made
in rounds of looking and correcting, without a new script for each.

## Steps

Do not start a step before the previous exit check passes. Each one ends in
something you can run, except step 5, which step 6 finishes. The reference column
names the chapter that teaches the step.

| # | Step | Reference |
| --- | --- | --- |
| 1 | Make the build link | 01 |
| 2 | Window and frame loop | 02 section 4, 05 section 3 |
| 3 | Instance, device, queues | 02 |
| 4 | Swapchain | 03 |
| 5 | Commands and synchronization | 04 |
| 6 | Clear frame | 05 |
| 7 | Shaders and the triangle | 06 |
| 8 | ImGui panels | 07 |
| 9 | Resources, offscreen target, composite | 08 |
| 10 | Demo harness | 09 |
| 11 | Camera and depth | 10 |
| 12 | Meshes | 11 |
| 13 | Scene graph | 12 |
| 14 | TinyUSDZ | 13 |
| 15 | USD scene import | 14 |
| 16 | Materials and textures | 15 |
| 17 | Lights | 16 |
| 18 | Shadows | 17 |
| 19 | Anti-aliasing | 18 |
| 20 | Instancing and indirect draws | 19 |
| 21+ | Demos | 20-33, 35-43, 45-67, and the settings lesson (44 planned) |

Chapter 34 (debugging) is reference material throughout.

### 1. Make the build link

- [x] Add `Source/SandboxGame/Main.cpp` with the only `main()`.
- [x] Call `Log::info` from it, crossing the static library boundary.
- [x] Regenerate, then build and run Debug and Release.

**Exit:** `SandboxGame.exe` runs and prints from `Log`. Done — Debug prints the
`LOG_INFO` lines, Release compiles them out.

### 2. Window and frame loop

- [ ] Add `Source/PillowFort/Window/`.
- [ ] Create a GLFW window with `GLFW_NO_API`.
- [ ] Own every GLFW callback here; queue resize events. Key and mouse events
      join them in step 8. Closing is asked for, not queued.
- [ ] Add a frame loop that drains the queue once per frame. In step 6 it takes
      its time from `std::chrono::steady_clock`.
- [ ] Wait for events instead of spinning while the framebuffer is zero-sized.

**Exit:** the window opens, reports a resize, minimizes without burning CPU,
restores, and closes cleanly.

### 3. Instance, device, queues

- [ ] Add `Source/PillowFort/VulkanGraphics/`.
- [ ] Create the instance; enable validation and the debug messenger in Debug.
- [ ] Take required instance extensions from GLFW.
- [ ] Create the surface.
- [ ] Pick a Vulkan 1.3 device with presentation, swapchain, dynamic rendering,
      and synchronization 2.
- [ ] Create the logical device and one graphics/present queue.

**Exit:** startup prints the selected GPU, shutdown reports no validation errors
and no leaked objects.

### 4. Swapchain

- [ ] Create the swapchain and image views.
- [ ] Prefer an SRGB surface format; use FIFO present mode.
- [ ] Recreate on resize and on out-of-date results, waiting for a nonzero
      framebuffer first.

**Exit:** repeated resize, minimize, restore, and monitor changes stay
validation-clean.

### 5. Commands and synchronization

- [ ] Create command pools and per-frame command buffers.
- [ ] Create acquire and present semaphores plus one fence per frame in flight.
- [ ] Establish the two-frames-in-flight acquire, record, submit, present cycle.

**Exit:** it builds without warnings. Whether frames cycle without validation
errors or deadlocks shows in step 6, the first program that draws.

### 6. Clear frame

- [ ] Record a dynamic-rendering clear and present it.
- [ ] Prove that synchronization validation is on, with a deliberate mistake.
- [ ] Verify teardown order: ImGui, then Vulkan objects, then surface, then
      window.

**Exit:** a clear color renders, frames cycle without validation errors or
deadlocks, and it survives the resize stress from step 4.

### 7. Shaders and the triangle

- [ ] Add `Shaders/Triangle/Triangle.vert.glsl` and `Triangle.frag.glsl`.
- [ ] Compile with `glslc` for Vulkan 1.3 through tracked Premake custom-build rules.
- [ ] Write SPIR-V beside the executable and resolve it relative to the
      executable, never the working directory.
- [ ] Create shader modules, pipeline layout, and graphics pipeline.
- [ ] Generate vertex positions from `gl_VertexIndex`.

No vertex buffers, descriptor sets, or camera data yet.

**Exit:** the triangle renders and survives swapchain recreation.

### 8. ImGui panels

- [ ] Add `Source/PillowFort/DebugPanels/`.
- [ ] Queue key, mouse, and scroll events in `Window`.
- [ ] Initialize the GLFW backend without letting it install callbacks; forward
      input from `Window`.
- [ ] Shut ImGui down before Vulkan.
- [ ] Show frame time, FPS, GPU name, and swapchain extent.

**Exit:** panels are interactive over the triangle and break neither input,
resize, nor shutdown.

### 9. Resources, offscreen target, composite

- [ ] Buffers and images allocated through VMA, after reading the
      hand-rolled version once.
- [ ] Render the scene to an `R16G16B16A16_SFLOAT` target; composite it to a
      UNORM swapchain as the frame's only sRGB encode.
- [ ] Push-constant parameters edited from ImGui; the composite samples the
      scene target through a descriptor set.

**Exit:** the triangle looks as it did in step 7, ImGui is no longer washed out,
and resizing rebuilds the offscreen target.

### 10. Demo harness

This is the step the rest of the project exists for.

- [ ] Add `Source/PillowFort/Demos/` with a `Demo` interface: setup, update,
      record, resize, teardown. `resize` rebuilds a demo's own window-sized
      images after the engine rebuilds its targets; a demo whose `resize`
      fails is detached, and the program keeps running.
- [ ] Move the triangle behind it as the first demo.
- [ ] Let `SandboxGame` list demos and switch between them from an ImGui panel.
- [ ] Give each demo its own folder and its own shaders.

**Exit:** the triangle runs as a registered demo, and adding a second demo
touches only its own folder plus one registration line.

### 11. Camera and depth

- [ ] A camera as projection parameters plus a transform, with fly and orbit
      controllers fed by `Window` events that ImGui did not capture.
- [ ] A per-frame camera uniform buffer, one per frame in flight.
- [ ] A depth buffer beside the scene target, rebuilt on resize.

**Exit:** a field of cubes can be flown through and orbited, near cubes hide far
ones, and resizing stays validation-clean.

### 12. Meshes

- [ ] Vertex input state, an interleaved vertex format, and index buffers.
- [ ] CPU mesh data uploaded through staging into device-local buffers.
- [ ] Per-draw transforms by push constant; one directional light.

**Exit:** procedural cube, sphere, and plane meshes render lit, with back faces
culled and correct winding.

### 13. Scene graph

- [ ] `Source/PillowFort/Scene/`: nodes with local transforms, parents, and
      children; world transforms updated top-down from dirty flags.
- [ ] Meshes, cameras, and (from step 17) lights are referenced from nodes.
- [ ] The renderer consumes a flat draw list built from the graph each frame.
- [ ] An ImGui hierarchy and inspector edit the running scene.
- [ ] What the camera cannot see is left out of the draw list.
- [ ] A click in the picture picks a node, its outline shows which, and F turns
      the camera to it.

**Exit:** moving a parent moves its children; the active camera can be any
camera node; edits in the inspector show immediately.

### 14. TinyUSDZ

- [ ] Add TinyUSDZ as a pinned submodule with its own premake project.
- [ ] Update `THIRD_PARTY_NOTICES.md`.
- [ ] Load a `.usda` file and log its prim hierarchy.

**Exit:** a clean clone still builds in three commands, and the test scene's
prim tree prints.

### 15. USD scene import

- [ ] `Source/PillowFort/UsdImport/` is the only code that includes TinyUSDZ.
- [ ] Import transforms, meshes (triangulated), and cameras into the scene
      graph, honoring the stage's up axis, units, and winding.

**Exit:** the committed test scene and a Blender-exported scene both render with
correct scale, orientation, and facing.

### 16. Materials and textures

- [ ] `UsdPreviewSurface` imported as a material; one descriptor set per
      material.
- [ ] Textures uploaded with mipmaps, color textures `_SRGB`, data textures
      `UNORM`.

**Exit:** a textured scene matches its Blender viewport render in color and
roughness response.

### 17. Lights

- [ ] UsdLux distant, sphere, and rect lights imported as scene nodes.
- [ ] Lights in a per-frame buffer; forward shading loops over them.
- [ ] Exposure and a tone curve in the composite pass.

**Exit:** each light type moves and recolors from the inspector, and a
Blender-exported light rig renders without clipping.

### 18. Shadows

- [ ] A shadow map for the sun, with depth bias and filtering.
- [ ] Cascaded shadow maps covering the camera's view distance.

**Exit:** shadows are stable while the camera moves, with no acne and no
visible cascade seams.

### 19. Anti-aliasing

- [ ] Multisampled color and depth, resolved into the single-sample scene
      target with dynamic rendering's resolve attachments.
- [ ] Alpha-to-coverage for cutout materials.

**Exit:** geometric edges are smooth at 4x MSAA, and cutout edges stop
stair-stepping.

### 20. Instancing and indirect draws

- [ ] Per-instance data in a storage buffer indexed by `gl_InstanceIndex`.
- [ ] USD instances and point instancers draw as instanced meshes.
- [ ] Draws issued from an indirect buffer.

**Exit:** thousands of instances of one mesh draw in one call.

### 21+. Demos

Add them in whatever order stays interesting. A demo is a folder under
`Source/PillowFort/Demos/`; the others are additions to the engine or to a demo
that exists.

Compute, particles and ray tracing:

- [ ] Compute fundamentals exercise (chapter 20).
- [ ] GPU particles (chapter 21).
- [ ] Local winds that push the particles (chapter 52).
- [ ] Shaping a particle effect: births on a shape, bursts, curves for colour,
      glow and size (chapter 54).
- [ ] Smoke that covers, sorted back to front on the GPU (chapter 55).
- [ ] The frame, declared: Life and Particles say what they read and write, and
      a small layer records the barriers (chapter 57).
- [ ] Settings as rows, and what a shader declares (the settings lesson).
- [ ] Path tracer (chapter 33).

Light and picture, in every scene that wants them:

- [ ] Deferred shading beside forward, with a live switch in the USD viewer and
      a view of all its buffers at once (chapter 22).
- [ ] A sky every 3D demo can switch on (chapter 23).
- [ ] Image-based lighting: the sky lights the scene, diffuse and specular,
      for each BRDF (chapter 24).
- [ ] Bloom and color grading (chapters 61 and 49).
- [ ] Screen-space ambient occlusion in the USD viewer (chapter 50).
- [ ] A physical atmosphere, near and far (chapter 51).
- [ ] Exposure that adapts, and AgX (chapter 59).
- [ ] Volumetric clouds in the sky (chapter 28).
- [ ] Better clouds, and their shade on the ground (chapter 62).
- [ ] Light rays and fog in the USD viewer's scenes (chapter 60).

Water:

- [ ] FFT ocean via compute shaders (chapter 29).
- [ ] A rougher sea: cascades, JONSWAP and swell, lingering foam, sky and
      clouds in the water (chapter 30).
- [ ] Spray: GPU-decided spray at a rock, a local foam map (chapter 31).
- [ ] A boat: floating, steered, moved on the GPU, with a wake (chapter 32).

Grass and the far view:

- [ ] Grass, toward Ghost of Tsushima (chapters 25-27), its clumps as cards for
      the distance (chapters 46-48), and wind that rolls through it
      (chapter 53).
- [ ] The far view: one Horizon demo that sees to the horizon, with a 200 km
      lens and depth reversed inside it, terrain in rings and a flat sea, objects
      by level of detail, ground materials, plants, forests as billboards, grass
      and one wind (chapters 35-42).
- [ ] Where the water runs on that island: each square knows who takes its rain,
      and how much comes together there (chapter 67).
- [ ] Waves to the shore of that island (chapter 43).
- [ ] Plants, shadows and clouds that take the same wind (chapter 56).
- [ ] Grass all the way to the horizon (chapter 58).

Scenes:

- [ ] Scene documents: typed properties, saved and loaded by the USD viewer
      (chapter 45).
- [ ] Things that end: nodes, meshes and buffers that go while the program runs
      (chapter 63).
- [ ] Scripts in Lua that move nodes, and are read again when they are saved
      (chapter 64).
- [ ] Boxes with three lives. The number has one owner, and colors, panel and
      scripts follow it (chapter 65).
- [ ] A level that begins again, and a count that shows whether something has
      stayed behind (chapter 66).

## Conventions

- `SandboxGame` owns the only `main()` and constructs everything explicitly.
  No singletons, service locators, static registration, or generated entry
  points.
- Constructors do not perform fallible GPU initialization. Initialization
  returns a descriptive result.
- Assertions are for programmer mistakes. Missing files, unsupported hardware,
  and initialization failures are reported, not asserted.
- Exceptions are not used for ordinary control flow.
- Name a module for the work it does, not its architectural position.
- Backend-specific types carry their backend in the name: `GlfwWindow`,
  `VulkanSwapchain`.
- `PF_DEBUG` marks debug code. Two files keep MSVC's `_DEBUG`: `Log.h` and the
  finished `Main.cpp`.

## Guardrails

1. Finish a vertical slice before generalizing it.
2. Write a pattern twice before automating it.
3. Premake is authoritative for compiling and linking. Edit `premake5.lua`,
   never a generated `.vcxproj`.
4. `Build/` is disposable in a fresh clone: deleting it and regenerating must
   always work.
5. Add a dependency only when it removes work that is not part of the goal.

## Deferred

Parked deliberately. Listed so they stop reappearing as open questions. What
single chapters leave out is in the guide's index, under
[Named, not built](docs/VulkanTutorial.md#named-not-built).

| Parked | Why |
| --- | --- |
| Python build layer, `PillowFort.toml`, shader catalog, compile cache | Premake's globs already find the sources, and it builds the shaders. Revisit only if Premake cannot do something. |
| `PillowFortTests` project | Not in `premake5.lua`. The finished engine's tests are in `Tests/TutorialHarness/` on `reference-main`. |
| Backend-independent `GraphicsCommands` | One backend, and hiding Vulkan defeats the purpose. |
| Schema-driven C++/GLSL codegen | One shared header holds both sides, and `static_assert`s pin its offsets (`Shaders/Include/SharedShaderTypes.h`, Chapter 8, section 8). Chapter 6, section 8 names generating pipeline layouts from SPIR-V as an idea for later. |
| Render graph, timeline semaphores, multiple queues, multiple windows | Not needed to run demos. |
| A chapter on shader variants | Offered in November 2026 and not picked. |
| Assimp | USD is the one scene format; everything else is converted outside the engine. Revisit only if conversion becomes the bottleneck. |
| Full editor workflows | The tree, the inspector, picking in the picture and F are in scope. Undo and redo, arrows that drag an object in the picture, a search field and a click on a light's circle are not. For scene documents: IDs that hold across files, streamed assets and converting old file versions. |
| Floating origin | The Horizon demo keeps the camera within 5 km of the origin, where float32 positions are still precise (Chapter 35, section 4). Needed once the camera travels further. |
| Engine-wide reversed depth | The depth contract stays standard-Z (`D32_SFLOAT`, cleared to 1.0, `LESS`). Reversed depth lives inside the Horizon demo (Chapter 35, section 8 lists what an engine-wide change would touch). |
| Chapter 44, Surf and Sand | Planned, and parked since November 2026. It keeps its number; no chapter needs it. |
| The sea's new look and sea states (Chapter 30) | Designed, not built, and parked since November 2026. |
| Ambient occlusion outside the USD viewer's deferred path (gate A4) | The other paths light a surface while they draw it, before the depth is complete. [Chapter 50](docs/Tutorial/50-Screen-Space-Ambient-Occlusion.md#why-the-horizon-transfer-is-separate) says what has to be settled first. |
| `drawIndirectCount` | Cut from Chapter 19. It comes back only if the GPU culls whole objects. |
| A test of the path tracer against known light | Planned in November 2026, not written. |

### Reserved for later investigation

Ideas, not plans: cached or baked shadows, reflections, fog and light rays on
the island, transparency and refraction, temporal rendering and upscaling,
indirect light, a render scale, compressed textures, and wider culling. Some of
them are planned by now, in one form or another: "What is next" and "The open
world" say which.

`THIRD_PARTY_NOTICES.md` names every dependency, asset and piece of borrowed
code. Update it whenever one is added, such as TinyUSDZ at step 14.
