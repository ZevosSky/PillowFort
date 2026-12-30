# PillowFort Vulkan Tutorial

> **This is the `start` guide copy.** What you type goes into a branch of your own. Some chapters
> need the finished program as well, in a second folder: [Which branch is for
> what](BranchWorkflow.md). Where a page points to a file of the finished program, it names it by
> its path, without a link.

A way back into Vulkan, written for this repository: its modules, its build, and the demos that
it is there for. The [roadmap](../ROADMAP.md) says what is built, and in which order. This guide
says how, with code for Vulkan 1.3. Each chapter's header names its step on the roadmap. Look at
its [Guardrails](../ROADMAP.md#guardrails) before you start: some chapters name them by number.

**Start:** [Chapter 1](Tutorial/01-Environment-And-Build.md). If you know Vulkan from the days
of 1.0, first read [the mental model, in one page](#the-mental-model-in-one-page) and
[what changed since then](#what-changed-since-the-tutorials-you-probably-remember). Or
[choose a later route](#choose-a-route-before-choosing-the-next-chapter).
**After a break:** [begin again at a checkpoint](#work-in-checkpoints-and-leave-a-way-back).
**To look something up:** [pages beside the chapters](#pages-beside-the-chapters), and
[where each idea comes from](Tutorial/ConceptSources.md).

---

## Who this is written for

Someone who has used Vulkan before, has not used it recently, and is going to
build these things:

| Demo | What it actually forces you to learn |
| --- | --- |
| Triangle + ImGui controls | Instance/device/swapchain/pipeline, push constants, CPU-to-GPU parameter flow |
| USD scene viewer | Cameras, depth, vertex and index buffers, a scene graph, a third-party library, materials, textures, lights, shadows, MSAA, instancing; then deferred shading, a sky, and light from the sky |
| Conway's Life | Compute pipelines, workgroups, storage images, barriers between dispatches |
| GPU particles | Storage buffers, atomics, compute-written indirect draws, timing the GPU |
| Grass, toward *Ghost of Tsushima* | GPU-generated instances, culling and LOD in compute, procedural blade shape, wind, and shading |
| Clouds | Marching rays through a volume, 3D noise images, a running average across frames |
| FFT ocean, then a rougher sea | Storage images, ping-pong dispatch, compute-to-graphics barriers; then cascades of FFTs, spray the GPU decides to emit, and a boat floated by a rigid body on the GPU |
| Path tracer | Storage-image accumulation, descriptor management, optionally acceleration structures and ray query |
| An island to the horizon | Level of detail, reversed depth, terrain rings over a heightmap, objects chosen by their size on screen, ground materials, leaf-card plants, impostors for the far forest, grass and sea composed on one coast, and shallow water running up a beach: one open world grown chapter by chapter |

You should be at home in C++20: designated initializers, `std::span`, `std::format` and
RAII appear from Chapter 2 on without an introduction. You should know what a triangle, a
matrix and a dot product are. The chapters on the camera and on meshes refresh that, and
everything beyond is explained where it is needed.

Most chapters end with an **exit check**: things to run, to look at, or to break on
purpose, each with what you should see. Each chapter's header names its step in
[ROADMAP.md](../ROADMAP.md).

---

## What you need, and what it teaches

### To build and run it

<a id="choose-your-checkout"></a>

**Which checkout.** Write into a branch of your own, made from `start`. The finished engine
is on `reference-main`. Keep that one in a second folder, to look things up in it.
[Which branch is for what](BranchWorkflow.md)
shows how. (In the public copy `start` is called `main`, and the finished engine is not
there. The same page says which chapters you can do without it.)

- **The `start` branch**, which the chapters write into. In the beginning it has
  `GenerateProjects.bat` and Premake, a nearly empty `SandboxGame/Main.cpp`, an older camera
  that Chapter 10 compares its own with, and `ErrorReporting/Log.h`. That has `Log::info`,
  `Log::warning` and `Log::error`. Each takes a `const char*`, so the chapters write
  `Log::error(std::format(...).c_str())`. Everything else you write yourself.
- **Windows 10 or 11, x64**, with **Visual Studio 2022** (the "Desktop
  development with C++" workload; or Visual Studio 2026, where Chapter 1,
  section 4 says what changes) and PowerShell. If you like one window for the
  guide, the code and the debugger, add **VS Code**: F5 builds and runs there,
  with Visual Studio's compiler (the same section). Premake is in the
  repository; Chapter 1 wires it up, and [Building with Premake](Premake.md)
  is a short guide to using it, other generators included.
- **The Vulkan SDK**, with `VULKAN_SDK` set, and its optional GLM and Vulkan
  Memory Allocator components selected when you install it (Chapter 1,
  section 1 says how to check). The code was checked against 1.4.357.
- **git**, for the submodules: GLFW and ImGui from Chapter 1, TinyUSDZ from
  Chapter 13, and Lua in Chapter 64, a side branch. In the private repository also Git LFS, for the large files
  (Chapter 1, section 4). The public copy does without it.
- **A graphics card and a driver with Vulkan 1.3.** Chapter 2 asks for what it needs, and says
  what is missing if something is. Chapter 10 adds a depth format, Chapter 15 anisotropic
  filtering, and Chapter 19 two features for indirect draws. Two later chapters can use more
  and do without it: ray queries for the path tracer's second way (33), and
  `VK_EXT_conditional_rendering` for the water at the shore (43).
- **Later, and optional:** Python 3 for the scripts that write test scenes
  (15, 17, 19, 22, 23, 31, 60) and the island, its materials and its plants
  (36–39), all of which, with what they write, are on the `start` branch under
  `Assets/`; Blender 4.5 to make your own USD scenes (14, 16); PowerShell 7,
  which is newer than the one in Windows, for the prepared exercises (Chapter
  40 says how to get it); and RenderDoc,
  which Chapter 6's exit check asks for (Chapter 34, sections 1 and 2, with
  its [early-capture route](Tutorial/34-Debugging.md#early-capture-route), are
  a short walkthrough of it on this engine's frame; section 3 waits for
  Chapter 24).

### How long it is

Each group under [Chapters](#chapters) says what you have at its end. A chapter can take
several evenings, and 39 is the longest. Its checkpoints are the places to stop.
Long chapters run over several pages: each page says where it goes on, and has its own row
in the tables.

### The math you will meet

What a demo needs beyond vectors and matrices is explained in the chapter that needs it:
complex numbers and the Fourier transform for the ocean (29), chance and averages for the
path tracer (33), a little of how water flows for the shore (43). If you have never seen
such a thing, read that section before you write any code.

[The math, chapter by chapter](#the-math-chapter-by-chapter), in the
Reference section, lists every passage: use it to find one again, or to see
what is coming.

---

## Chapters

The chapters in reading order, in groups. A chapter's number is its name and not its place:
a side branch stands beside the chapter that it leaves from. "Read after" says which chapter
comes before it, and the Prerequisites at the top of each chapter name the sections that it
uses.

**Foundation, 1–8.** At the end you have a triangle and a panel that changes it, drawn into an
image with more than 8 bits for a color.

| # | Chapter | Covers | Read after | Form | Step |
| --- | --- | --- | --- | --- | --- |
| 01 | [Environment and Build Wiring](Tutorial/01-Environment-And-Build.md) | The SDK, Premake and when it has to run again, the libraries, what validation is told | — | typed | 1 |
| 02 | [Instance, Device, and Queues](Tutorial/02-Instance-And-Device.md) | A window, validation that speaks, a graphics card that can do what you need, and its queues | 1 | typed; run from `main()` at its end | 3 |
| 03 | [The Swapchain](Tutorial/03-Swapchain.md) | The images behind the window: their format, how they are shown, what sRGB is, a new size | 2 | typed; run from `main()` at its end | 4 |
| 04 | [Commands and Synchronization](Tutorial/04-Commands-And-Synchronization.md) | Command buffers, two frames at once, fences and semaphores, barriers | 3 | typed; runs in Chapter 5 | 5 |
| 05 | [The First Frame](Tutorial/05-First-Frame.md) | The first colored frame, and a window that may change its size | 4 | typed | 6 |
| 06 | [Shaders and Pipelines](Tutorial/06-Shaders-And-Pipelines.md) | Shaders that are built with the program, a pipeline, a triangle | 5 | typed | 7 |
| 07 | [ImGui Debug Panels](Tutorial/07-ImGui.md) | A panel with the numbers of the frame, and keys that reach the right side | 6 | typed | 8 |
| 08 | [Resources, Memory, and Descriptors](Tutorial/08-Resources-And-Descriptors.md) | Memory, buffers, images, descriptor sets, push constants: a slider that changes the picture | 7 | typed | 9 |
| 34 | [Debugging and Profiling](Tutorial/34-Debugging.md) | A frame of yours in RenderDoc: take it, read it, find a buffer. Then times, messages of the validation layer, a lost device, and a list for the end of a demo | 6, then in pieces (see [Routes](#routes)) | toolbox | all |

**Step 2 of the roadmap**, the window and the loop, has no chapter of its own. You find it in
four places: Chapter 2, section 4 (the window), Chapter 5, section 3 (the loop), Chapter 7,
section 4 (keys and mouse) and Chapter 10, section 10 (what joins later).

**Scenes and the renderer, 9–24.** 9 to 19 build a viewer for USD files, with materials, lights
and shadows. 20 and 21 let the graphics card do work that is not drawing. 22 to 24 use that for
the light of the scene: many lamps, a sky, and the light that comes from it.

| # | Chapter | Covers | Read after | Form | Step |
| --- | --- | --- | --- | --- | --- |
| 09 | [The Demo Harness](Tutorial/09-Demo-Harness.md) | A program with several demos, a list to choose from, and sliders that refuse a typed "nan" | 8 | typed | 10 |
| 10 | [Cameras and Depth](Tutorial/10-Cameras-And-Depth.md) | Matrices, two ways to steer a camera, and the depth buffer | 9 | typed | 11 |
| 11 | [Meshes](Tutorial/11-Meshes.md) | Vertices and indices in buffers, which side is the front, a transform for each draw, one light | 10 | typed | 12 |
| 12 | [The Scene Graph](Tutorial/12-Scene-Graph.md) | Things that hang on other things, a list of what is to be drawn, a tree and an inspector on the panel (no Vulkan; 15 to 19 need it) | 11 | typed | 13 |
| 12, page 2 | [The Scene Graph: picking in the picture](Tutorial/SceneGraphPicking.md) | Sections 11 to 13: click a thing in the picture, see its outline, and send the camera there | 12's first page | typed | 13 |
| 13 | [Adding a Library: TinyUSDZ](Tutorial/13-Adding-TinyUSDZ.md) | How any library is added here, and what a USD file is (no Vulkan; 15 to 19 need it) | 12 | typed | 14 |
| 14 | [Importing USD Scenes](Tutorial/14-Importing-USD-Scenes.md) | Shapes, places and cameras out of a USD file (no Vulkan; 15 to 19 need it) | 13 | typed | 15 |
| 15 | [Materials and Textures](Tutorial/15-Materials-And-Textures.md) | Materials and their pictures: textures, mip levels, samplers, a descriptor set for each material | 14 | typed | 16 |
| 15, page 2 | [Materials and Textures: surfaces](Tutorial/MaterialsShadingAndTangents.md) | Sections 9 to 13: three ways to shade a surface, side by side, and normal maps | 15's first page | typed | 16 |
| 15, page 3 | [Materials and Textures: heights out of a picture](Tutorial/MaterialsTheHeightsInAPicture.md) | Sections 14 to 19: a normal map made out of a color picture, when that is a good guess and when it is not, and bumps for the island's trees | 15's second page; its section 19 after 39 | typed, optional; two scenes and a test are supplied | 16 |
| 16 | [Lights](Tutorial/16-Lights.md) | The lamps of a USD file, a loop over all lights, units of light, exposure and tone curves | 15 | typed | 17 |
| 17 | [Shadows](Tutorial/17-Shadows.md) | A shadow map for the sun, soft edges, and four maps for near and far | 16 | typed | 18 |
| 18 | [Anti-Aliasing](Tutorial/18-Anti-Aliasing.md) | Smooth edges with several samples for each pixel, soft leaves, and what that cannot repair | 17 | typed | 19 |
| 19 | [Instancing and Indirect Draws](Tutorial/19-Instancing-And-Indirect.md) | Many equal things in one draw, draws that the graphics card reads from a buffer, and a forest of 4,000 trees. [Sections 9 to 11](Tutorial/19-Instancing-And-Indirect.md#instancing-usd) are optional on the [renderer route](#routes) | 18 | typed | 20 |
| 20 | [Compute Fundamentals](Tutorial/20-Compute-Fundamentals.md) | The Game of Life in compute shaders: workgroups, storage images, barriers, counting, and numbers that come back | 19, or 10 on the ocean and path-tracer routes | typed | 21+ |
| 21 | [GPU Particles](Tutorial/21-GPU-Particles.md) | A fountain that lives on the graphics card: births and deaths, draws whose size it decides itself, blending, and how long each step takes | 20 | typed | 21+ |
| 22 | [Deferred Shading](Tutorial/22-Deferred-Shading.md) | Hundreds of lamps: first the surfaces, then the light, and both ways one click apart | 21 | typed | 21+ |
| 22, page 2 | [Deferred Shading: tiles, and what each path costs](Tutorial/DeferredShadingTiles.md) | Sections 8 to 11: for each small tile of the screen only the lamps that reach it, and what both ways cost | 22's first page | typed | 21+ |
| 23 | [The Sky](Tutorial/23-The-Sky.md) | A sky behind every demo: cube maps, pictures of everything around you, and daylight that follows the sun | 22 | typed | 21+ |
| 24 | [Image-Based Lighting](Tutorial/24-Image-Based-Lighting.md) | The sky lights the scene: blue from above, the ground from below, and a mirror that is blurred as much as the surface is rough | 23 | typed | 21+ |

**Side branches that come back.** Each of them leaves the main road at one chapter and comes
back to it: "Read after" in its row says where. Of those in this table only the settings lesson,
56 and 58 need the island. (They come back to 43. If you have done that one, choose another
branch.) Chapter 67 is a side branch, too, but it stands with the island, further down. After 49,
50 or 51 you go on with 25, or on the [renderer route](#routes) with 28. (From Chapter 20 on every
chapter belongs to step 21+ of the roadmap, so the tables from here have no column for it.)

| # | Chapter | Covers | Read after | Form |
| --- | --- | --- | --- | --- |
| 63 | [Things That End](Tutorial/63-Things-That-End.md) | Throw a rock at a node, and both are gone, with all that hangs on them. Who still has a name for a thing that has ended, and how does a name notice it? (no Vulkan) | 14; on to 64, or back to 15 | typed; a test is supplied |
| 63, page 2 | [Things That End: what the graphics card still reads](Tutorial/ThingsThatEndOnTheCard.md) | Sections 5 to 8: meshes that come and go while the program runs, and a queue that keeps a buffer until no frame reads it | 63's first page; on to 64, or back to 15 | typed; a test is supplied |
| 64 | [A Script Moves A Node](Tutorial/64-A-Script-Moves-A-Node.md) | A text file turns the planet. You save it, and the planet turns faster, while the program runs. What goes across the border between Lua and C++, and what does a mistake on the other side cost? (no Vulkan) | 63; on to 65, or back to 15 | typed; a test is supplied |
| 64, page 2 | [A Script Moves A Node: scripts on many nodes](Tutorial/ScriptsOnManyNodes.md) | Sections 5 to 7: one text for sixteen boxes and what each of them has for itself, what a script may use up, and what it does when a node is gone | 64's first page; on to 65, or back to 15 | typed; a test is supplied |
| 65 | [Who Owns It, Who Copies It](Tutorial/65-Who-Owns-It-Who-Copies-It.md) | A box that you can drag while it hops, and that takes three rocks before it ends. The same value is in your program more than once. Which of them counts, and how do the others hear of a change? (no new Vulkan) | 64, both pages; on to 66 | typed; 64's test has a stage for it |
| 66 | [Cleaning Up](Tutorial/66-Cleaning-Up.md) | The level begins again, ten times, in a storm of rocks. What ends together, in which order, and how would you notice that something has stayed behind? (no new Vulkan) | 65; back to 15 | typed; 64's test has a stage for it |
| 59 | [Exposure That Adapts](Tutorial/59-Exposure-That-Adapts.md) | A tone curve that lets bright colors fade to white (AgX), and noise that hides the bands in a slow gradient | Chapter 16, section 6; back to its section 7 | typed; a test is supplied |
| 59, page 2 | [Exposure That Adapts: the meter](Tutorial/ExposureThatAdaptsTheMeter.md) | Sections 4 to 8: a compute shader measures how bright the picture is, and the exposure follows | 59's first page and 20; on to 21 | typed; a test is supplied |
| 61 | [Bloom](Tutorial/61-Bloom.md) | A lamp that shines: fifteen lines make its light spill over the edge, and then a chain of small pictures does it better, and for much less work | 20; on to 21 | typed |
| 60 | [Light Rays and Fog](Tutorial/60-Light-Rays-And-Fog.md) | Fog with the sun in it, so that a beam stands behind each window | 28; back to its list of where to go next, then on to 29 | typed; a scene and a test are supplied |
| 60, page 2 | [Light Rays and Fog: the air in cells](Tutorial/LightRaysInCells.md) | Sections 6 to 10: the same in a grid of cells in front of the camera, so that each pixel only has to look once | 60's first page | typed |
| 60, page 3 | [Light Rays and Fog: what last frame found](Tutorial/LightRaysLastFrame.md) | Sections 11 to 14: what the last frame knew already, when not to believe it, and four ways side by side | 60's second page | typed |
| 62 | [Better Clouds](Tutorial/62-Better-Clouds.md) | Chapter 28's clouds are soft. Who blurs them? Then they get firm, torn edges, and a finer cube that can show them, drawn piece by piece | 28; on to its second page | typed; a test is supplied |
| 62, page 2 | [Better Clouds: their shade](Tutorial/BetterCloudsTheirShade.md) | Sections 6 to 9: a cloud passes before the sun, and its shade passes over the land | 62's first page; back to 28's list of where to go next, then on to 29 | typed; a test is supplied |
| 45 | [Scene Documents And Typed Properties](Tutorial/45-Scene-Documents-And-Properties.md) | Save and load a scene, and change any property of it in the inspector | 19; back to 20 | typed, with tests on the CPU |
| 52 | [Wind Fields And Vorticles](Tutorial/52-Wind-Fields-And-Vorticles.md) | Local winds and whirls that come, push the particles, and fade | 21; back to 22. More labs: [Particle extensions](Tutorial/ParticleExtensions.md) | three problems in the finished program |
| 54 | [Shaping a Particle Effect](Tutorial/54-Shaping-A-Particle-Effect.md) | Fire and fireworks from Chapter 21's fountain: births on a shape, bursts, colors and sizes that change over a life | 21; back to 22. More: [Particle extensions](Tutorial/ParticleExtensions.md) | typed into the finished program of the day before; a test is supplied |
| 54, page 2 | [Shaping a Particle Effect: a look over a lifetime](Tutorial/ShapingAParticleEffectLook.md) | Sections 5 to 7: these curves as an image that the vertex shader reads | 54's first page | typed into the finished program of the day before; a test is supplied |
| 55 | [Sorted Smoke](Tutorial/55-Sorted-Smoke.md) | Smoke covers what is behind it. So its particles are sorted from back to front, on the graphics card and in every frame | 21 and 54; back to 22. More: [Particle extensions](Tutorial/ParticleExtensions.md) | typed into the finished program of the day before; a test is supplied |
| 55, page 2 | [Sorted Smoke: smoke](Tutorial/SortedSmokeFlipbook.md) | Sections 5 to 7: a small moving picture for each puff, so that smoke thins out | 55's first page | typed into the finished program of the day before; a test is supplied |
| 57 | [The Frame, Declared](Tutorial/57-The-Frame-Declared.md) | Each pass says what it reads and writes, and a small layer works out the barriers | 55; back to 22. More: [Particle extensions](Tutorial/ParticleExtensions.md) | typed into the finished program of the day before; a test is supplied |
| 57, page 2 | [The Frame, Declared: Life and Particles, declared, and the whole frame](Tutorial/FrameDeclaredLifeAndParticles.md) | Sections 4 to 11: Life, then the particles, then the whole frame, declared like this | 57's first page | typed into the finished program of the day before; a test is supplied |
| after 57 | [Settings as Rows, and What a Shader Declares](Tutorial/SettingsAsRows.md) | Every setting is one row of a table. The panel, the shader's numbers and the presets all come out of it | 57 and 53; on to 56, or back to 43 | typed into the finished program of the day before; a test is supplied |
| after 57, page 2 | [Settings as Rows, and What a Shader Declares: every kind of setting, and a SPIR-V module](Tutorial/SettingsAsRowsParticles.md) | Sections 5 to 7: settings of every kind, and a look into a compiled shader | the settings lesson's first page | typed into the finished program of the day before; a test is supplied |
| 56 | [Everything Bends](Tutorial/56-Everything-Bends.md) | Trees, bushes and ferns bend in the wind of the grass | The [settings lesson](Tutorial/SettingsAsRows.md) and 53; back to 43 | typed into the finished program of the day before; a test is supplied |
| 56, page 2 | [Everything Bends: a tree bends from its foot](Tutorial/EverythingBendsATree.md) | Section 2: a tree bends from its foot | 56's first page | typed into the finished program of the day before; a test is supplied |
| 56, page 3 | [Everything Bends: every part attached](Tutorial/EverythingBendsAttached.md) | Sections 3 to 5: branches and leaves that move and stay attached, the small plants, and the shadows | 56's second page | typed into the finished program of the day before; a test is supplied |
| 56, page 4 | [Everything Bends: once a frame](Tutorial/EverythingBendsOnceAFrame.md) | Sections 6 to 8: worked out once in a frame by a compute shader, and clouds in the same wind | 56's third page; back to 43 | typed into the finished program of the day before; a test is supplied |
| 58 | [Grass to the Horizon](Tutorial/58-Grass-To-The-Horizon.md) | Grass to the horizon: far away, the ground is shaded as the grass that would stand on it | 56; back to 43 | typed into the finished program of the day before; a test is supplied |
| 58, page 2 | [Grass to the Horizon: what the capture knows](Tutorial/GrassToTheHorizonBake.md) | Sections 4 and 5: what the picture of a clump knows, read back to the CPU | 58's first page | typed into the finished program of the day before; a test is supplied |
| 58, page 3 | [Grass to the Horizon: the canopy](Tutorial/GrassToTheHorizonCanopy.md) | Sections 6 and 7: the grass that is not there, drawn by the shader of the ground | 58's second page | typed into the finished program of the day before; a test is supplied |
| 58, page 4 | [Grass to the Horizon: how far the cards go](Tutorial/GrassToTheHorizonReach.md) | Sections 8 to 10: how far the real clumps go, and what that costs | 58's third page; back to 43 | typed into the finished program of the day before; a test is supplied |
| 49 | [Bloom And Color Grading](Tutorial/49-Bloom-And-Color-Grading.md) | Light that spills over around bright things, and a last step for the colors of the picture | 24; then go on where you were. For a glow in your own program there is 61 | problems in the finished program; one prepared pair |
| 50 | [Screen-Space Ambient Occlusion](Tutorial/50-Screen-Space-Ambient-Occlusion.md) | Corners get darker, because less light finds its way into them | 24, with the deferred path of 22; then go on where you were | problems in the finished program; one prepared pair |
| 51 | [Atmosphere And Aerial Perspective](Tutorial/51-Atmosphere-And-Aerial-Perspective.md) | Air scatters light: a sky out of physics, and haze that grows with the distance | 24, with the sky of 23; then go on where you were | problems in the finished program; one prepared pair |

49, 50 and 51 are independent of each other; take any of them, in any order.

**After 24: grass, then clouds.** The grass (25–27) is optional: nothing on the renderer route
needs it. The clouds (28) are on that route.

| # | Chapter | Covers | Read after | Form |
| --- | --- | --- | --- | --- |
| 25 | [Grass I: Blades](Tutorial/25-Grass-Blades.md) | Forty thousand blades of grass that a vertex shader makes, without a vertex buffer | 24 | typed, optional |
| 26 | [Grass II: GPU Generation](Tutorial/26-Grass-GPU-Generation.md) | Grass without an end: in every frame compute shaders choose the blades around the camera | 25 | typed, optional |
| 26, page 2 | [Grass II: GPU Generation: occlusion culling (optional)](Tutorial/GrassOcclusionCulling.md) | Section 9: blades behind a hill are left out | 26's first page; before 27 | typed, optional |
| 27 | [Grass III: The Look](Tutorial/27-Grass-Look.md) | Clumps, gusts, blades that never get too thin to see, light that comes through them, and a ball that pushes them | 26 | typed, optional |
| 28 | [Clouds](Tutorial/28-Clouds.md) | A ray through a cloud: how light fades and scatters on its way | 27, or 24 with Chapter 27, section 2 read first | typed |
| 28, page 2 | [Clouds: shape](Tutorial/CloudsShape.md) | Sections 7 to 10: noise in 3D images, weather and wind give the clouds their shape | 28's first page | typed |
| 28, page 3 | [Clouds: light, finished, and cost](Tutorial/CloudsTheLightAndTheCost.md) | Sections 11 to 14: the rest of their light, and an average over many frames, because they are expensive | 28's second page | typed |

**From 20, with no way back: the sea and the path tracer.** Neither needs the other. The sea is
needed again at the island's coast (41), and in the optional fourth step of Renderer
convergence.

| # | Chapter | Covers | Read after | Form |
| --- | --- | --- | --- | --- |
| 29 | [The FFT Ocean](Tutorial/29-FFT-Ocean.md) | A sum of thousands of waves: complex numbers, the Fourier transform, and how a graphics card does it | 20; its Prerequisites name what it takes from 11, 18 and 21 | typed |
| 29, page 2 | [The FFT Ocean: the ocean's maps](Tutorial/FFTOceanMaps.md) | Sections 7 to 9: heights, slopes and foam of a sea | 29's first page | typed |
| 29, page 3 | [The FFT Ocean: the surface](Tutorial/FFTOceanSurface.md) | Sections 10 to 12: the surface, and how water looks | 29's second page | typed |
| 30 | [A Rougher Sea](Tutorial/30-A-Rougher-Sea.md) | Large, middle and small waves at once | 29; its Prerequisites name what it takes from the sky (23) and the clouds (28) | typed |
| 30, page 2 | [A Rougher Sea: a measured sea, and foam that lingers](Tutorial/RougherSeaMeasured.md) | Sections 5 to 8: waves as they were measured at sea, and foam that stays for a while | 30's first page | typed |
| 30, page 3 | [A Rougher Sea: the sky in the water](Tutorial/RougherSeaSky.md) | Sections 9 to 11: the sky in the water, and a sea that reaches the horizon | 30's second page | typed |
| 31 | [Spray](Tutorial/31-Spray.md) | A rock in the sea, with light and a shadow | 30; its Prerequisites name what it takes from the renderer route (12 to 24) | typed |
| 31, page 2 | [Spray: spray](Tutorial/SprayParticles.md) | Sections 3 to 6: how high the water stands at one place, and spray where a wave breaks. The graphics card decides where | 31's first page | typed |
| 31, page 3 | [Spray: foam that stays](Tutorial/SprayTheFoamThatStays.md) | Sections 7 and 8: foam that stays where it was made | 31's second page | typed |
| 32 | [A Boat](Tutorial/32-A-Boat.md) | A boat that floats and turns with the waves, worked out on the graphics card. You steer it | 31 | typed |
| 33 | [Path Tracing](Tutorial/33-Path-Tracing.md) | Light followed ray by ray: chance, averages, and a picture that gets cleaner with every frame | 20; its Prerequisites name what it takes from 11, 15, 16 and 21 | typed |
| 33, page 2 | [Path Tracing: route B, then speed and debugging](Tutorial/PathTracingRayQuery.md) | Sections 6 to 9: the same with the ray tracing of the graphics card (optional), then speed, and what can go wrong | 33's first page | typed, optional |

**The part about Vulkan itself ends at 34.** The chapters after it build on that. Only Chapter
57, a side branch, comes back to the barriers.

**The island.** You type 35 to 39, and 39 is the longest chapter of all. After it you can take a side
branch, 67, and find out where the rain on your island runs. 40 to 43 and 46 to 48
are problems in the finished program, but pages 2 to 4 of 40 are typed into it. At the end there is an island that you see to the
horizon, with far forests, grass and sea on one coast, and small waves that run up its shore.
46 to 48 make the far grass cheaper. 53 rolls gusts over it, 56 bends the plants in the same
wind, and 58 takes the grass out to the horizon.

| # | Chapter | Covers | Read after | Form |
| --- | --- | --- | --- | --- |
| 35 | [Seeing Far](Tutorial/35-Seeing-Far.md) | Why far things need less detail, how the depth buffer runs out, and depth the other way round | the renderer route; its Prerequisites name the sections it uses | typed |
| 36 | [Terrain to the Horizon](Tutorial/36-Terrain-To-The-Horizon.md) | Rings of ground around the camera, coarser with the distance | 35 | typed |
| 36, page 2 | [Terrain to the Horizon: an island, to the horizon](Tutorial/TerrainAnIsland.md) | Sections 7 to 11: an island out of a height map, the sea around it, haze, and the horizon | 36's first page | typed |
| 37 | [Objects at a Distance](Tutorial/37-Objects-At-A-Distance.md) | Houses and landmarks on the island | 36 | typed |
| 37, page 2 | [Objects at a Distance: levels of detail, and trees](Tutorial/ObjectsLevelsAndTrees.md) | Sections 5 to 7: three levels of detail, and a forest that the CPU and the shaders agree about | 37's first page | typed |
| 37, page 3 | [Objects at a Distance: shadows, timers, and a real model](Tutorial/ObjectsShadowsAndTimers.md) | Sections 8 to 10: shadows near the camera, times, and a real model | 37's second page | typed |
| 38 | [Ground Materials](Tutorial/38-Ground-Materials.md) | What lies where: grass, rock, sand and more, seen from afar | 37 | typed |
| 38, page 2 | [Ground Materials: up close](Tutorial/GroundMaterialsCloseUp.md) | Sections 5 to 8: six pictures of ground, seen from close by | 38's first page | typed |
| 38, page 3 | [Ground Materials: cliffs and distance](Tutorial/GroundMaterialsSteepAndFar.md) | Sections 9 to 11: cliffs, and the change from near to far | 38's second page | typed |
| 38, page 4 | [Ground Materials: how people solved tiling](Tutorial/GroundMaterialsWithoutRows.md) | Sections 12 to 18: a photograph that is laid down again and again makes rows. You measure them, and then you take them away. At the end: why that costs half a millisecond at first, and how it becomes a tenth of one at most | 38's third page | typed, optional |
| 39 | [Plants](Tutorial/39-Plants.md) | Trees whose leaves are pictures on cards, in three levels of detail | 38 | typed |
| 39, page 2 | [Plants: leaves at a distance](Tutorial/PlantsLeavesAtADistance.md) | Sections 5 to 7: leaves that do not vanish with the distance, nor change their colour | 39's first page | typed |
| 39, page 3 | [Plants: the understory](Tutorial/PlantsUnderstory.md) | Sections 8 to 10: bushes and ferns, planted by a compute shader in every frame, and what they stand on | 39's second page | typed |
| 39, page 4 | [Plants: the bill](Tutorial/PlantsWhatTheyCost.md) | Section 11: what all of it costs | 39's third page | typed |
| 67 | [Where the Water Runs](Tutorial/67-Where-The-Water-Runs.md) | Brown lines run down the valleys of the island, and end in a meadow. Where does the rain go from there? One function finds it out for every square of the land, and then every brook reaches the sea (no Vulkan) | 39, all four pages; on to Renderer convergence | typed, optional; a program is supplied that checks what you write, and draws |
| after 39 | [Renderer convergence](Tutorial/RendererConvergence.md) | Order in the renderer before it grows: one owner for all meshes, a list for each shadow map, one word for the depth, and failed frames that say why | 39; steps 1 to 3 before 40, step 4 only after 29 and 30 | typed problems with tests on the CPU; one prepared pair |
| after 39, page 2 | [Renderer convergence: step 4 (optional), one transform for both seas](Tutorial/RendererConvergenceOneFftOwner.md) | Step 4: one Fourier transform for both seas | Renderer convergence's first page | optional |
| 40 | [Forests to the Horizon](Tutorial/40-Forests-To-The-Horizon.md) | A far tree is a picture, taken from many sides, and it does not flicker when it changes | Renderer convergence, steps 1–3 | problems in the finished program; one prepared pair |
| 40, page 2 | [Forests to the Horizon: five kinds of trees](Tutorial/ForestsFiveKindsOfTrees.md) | Sections 4 to 9: birches, beeches and Scots pines join the woods. One table in place of names in many files, and a rule that says which tree stands where | 40's first page; on to 41 | typed into the finished program of the day before; a test is supplied |
| 40, page 3 | [Forests to the Horizon: leaves that glow](Tutorial/ForestsLeavesThatGlow.md) | Sections 10 to 16: the sun comes through the leaves, one by one nearby, and a whole tree at once far away | 40's second page; on to 41 | typed into the finished program of the day before; a test is supplied |
| 40, page 4 | [Forests to the Horizon: the sky through a crown](Tutorial/ForestsTheSkyThroughACrown.md) | Sections 17 to 20: the far trees get back the gaps in their crowns, and each tree chooses its own samples of a pixel | 40's third page; on to 41 | typed into the finished program of the day before; a test is supplied |
| 41 | [Grass on the Island](Tutorial/41-Grass-On-The-Island.md) | Grass and sea on one coast of the island, in one frame | 40, with the grass (25–27) and the FFT sea (29–30) whole | problems in the finished program; one prepared pair |
| 42 | [One Wind](Tutorial/42-One-Wind.md) | One wind for everything that moves, and one that can turn | 41; 43 does not need it | typed problems in the finished program; one prepared pair |
| 43 | [Waves to the Shore](Tutorial/43-Waves-To-The-Shore.md) | Small waves that run up the shore and back, and leave wet sand | 41 | problems in the finished program; prepared pairs |
| 46 | [Capturing Grass Clumps](Tutorial/46-Capturing-Grass-Clumps.md) | Pictures of a clump of grass, taken from many sides | 27 and 41 | problems in the finished program; prepared pairs |
| 47 | [Grass Representation Handover](Tutorial/47-Grass-Representation-Handover.md) | From blades to pictures of clumps, and back, and it stays the same clump | 46 | problems in the finished program; prepared pairs |
| 48 | [Grass In The Coastal Pipeline](Tutorial/48-Grass-In-The-Coastal-Pipeline.md) | The clumps on the coast: where grass grows, how it is lit, and what it costs | 47; one of its problems also needs 43 | problems in the finished program; prepared pairs |
| 53 | [Rolling Wind](Tutorial/53-Rolling-Wind.md) | Gusts roll over the grass. Each clump goes over, swings back, and comes to rest | 42, with the clumps of 46 to 48; 43 does not need it | typed into the finished program of the day before; a test is supplied |
| 53, page 2 | [Rolling Wind: fronts that travel](Tutorial/RollingWindFronts.md) | Sections 4 and 5: gusts that travel over the island as lines | 53's first page | typed into the finished program of the day before; a test is supplied |
| 53, page 3 | [Rolling Wind: seeing the wind](Tutorial/RollingWindSeen.md) | Sections 6 and 7: how you see the wind from afar | 53's second page | typed into the finished program of the day before; a test is supplied |

**Planned, not written.**

| # | Chapter | Covers |
| --- | --- | --- |
| 44 | Surf and Sand (planned) | Breaking, foam, swash and wet sand; from afar, a white line along the coast and a glitter path from 12 wind ripples |

44 is not a prerequisite of any written chapter; skip its number.
Which lessons are the newest, and which come next, stands in the roadmap, under [What is next](../ROADMAP.md#what-is-next).

**The appendix.**

| # | Page | Covers | Read after |
| --- | --- | --- | --- |
| — | [The engine you built](#appendix-the-engine-you-built) | What owns what, one 3D frame in order, `FrameData` whole, and everything the book names but does not build | 34 (the far view's code lives in its `Horizon` demo) |

<a id="choose-a-route-before-choosing-the-next-chapter"></a>

### Routes

The numbers are names, and you need not take the chapters in their order. When you jump, two
things can be missing: code that an earlier chapter wrote, and an idea that it explained.
The Prerequisites at the top of each chapter name both, down to the section. These are the
routes, with what each one skips:

- **Renderer (1–24, then 28).** In this order, and of Chapter 19 only sections 1 to 8. If you
  leave the grass out, read section 2 of Chapter 27 before 28. Chapters 12 to 14 are
  not about Vulkan (a scene graph, and reading USD files), but 15 to 19 need them.
- **Ocean (29–32).** 1 to 10, then 20, then 29. You do not need the scenes, the grass or the
  sky for it. What else 29 takes from 11, 18 and 21 is little, and its Prerequisites name it.
  30 then needs the sky and the clouds (23, 24 and 28). 31 needs most of the renderer route:
  its rock comes out of a USD file, and has a material, light and a shadow. So walk that route
  after 29, and come back for 30 to 32.
- **Path tracer (33).** 1 to 10, then 20, then route A of 33. Its Prerequisites name the
  sections of 11, 15, 16 and 21 that it uses, and what route B needs. No grass, no sea, and
  no image-based light.
- **Island (35–43).** After the renderer route: 35 to 39, then steps 1 to 3 of
  [Renderer convergence](Tutorial/RendererConvergence.md), then 40, 41 and 43. 42 is optional
  here, and so are page 4 of 38, 67 after 39, and pages 2 to 4 of 40. 41 needs all of the grass (25 to 27) and
  of the FFT sea (29 and 30).
- **Side branches (45–67).** Their rows in the tables above say where each begins, and where
  you go on afterwards. The first that you can take leaves after 14: 63, 64, 65 and 66, in this order,
  and back to 15. (After 63 or 64 you can also go straight back.)
- **Debugging (34).** A toolbox. Sections 1 and 2 help you with Chapter 6's exit check
  ([the early way to a capture](Tutorial/34-Debugging.md#early-capture-route)), section 3 after
  24. Section 5 is about messages of the validation layer, 6 about a lost device, 7 about
  names, and 8 is a list for the end of a demo.

If you no longer know who owns a thing, or which pass comes when, look into
[the engine you built](#appendix-the-engine-you-built).

### Where the code stands

Begin from `start` (see [Which checkout](#choose-your-checkout)). When your program does
something else than the page says, compare it with the chapter's worked solutions first.

The finished engine is on the branch `reference-main`. It holds the code of all written
chapters. Later chapters have changed what earlier ones made, so a file there can be longer
than the one on the page. One chapter, 44, is planned and not written yet.

What was built and run, and on which graphics cards, stands in `REFERENCE.md`.
The end of each chapter was seen on a graphics card. The stops in the middle of Chapters 13 to
58 are newer (December 2026). Every one of them compiles, and what they show was worked out. At
83 places only a graphics card can prove it. 68 of these have been looked at on one, and where a
page was wrong, it was put right. Nobody has looked at the other 15 yet. If one of them shows
something else than its page says, the page may be wrong.

---

## How to work through this

Do not read it all first. Write a piece, run it, look at it, and go on.

### Work in checkpoints, and leave a way back

From Chapter 9 on, most chapters begin with a table of their **checkpoints**: what you
write up to there, and what you see then. Between two of them are rarely more than 250 lines, so a checkpoint
is a good place to begin an evening, and a good one to end it. Before you run it, say
what you expect to see. If you see something else, that is where you learn.

(Chapters 1 to 8, 59 and 60 have no such table. Stop there where the page has you build
and run. Chapters 2 and 3 run from a few lines in `main`: first a window, then the name of the
graphics card, then a swapchain that follows the window. Most of Chapter 4 runs only in
Chapter 5, the first to draw a frame.)

When you stop between two checkpoints, write down three things: which file you are in,
the last thing that worked, and what you were about to try. When you come back, run the
last checkpoint first.

### Questions, attempts and folded answers

- **Work it out**, **Predict** and **Write it** are short. Answer before you open the
  fold, on paper if there are numbers. The numbers are real ones, from the program.
- An **Attempt** is a piece of the program that you write yourself. It says what the
  piece has to do, and **Acceptance** says how you see that it is right. There are three
  hints, from the idea to the details. Open the next one when you do not know what to try.
  The worked solution is always there. If you needed it, close it, and write the piece
  without it. **Transfer** asks one question more.
- A box marked **Jump** stands where a new idea needs another way of thinking. Slow down
  there.

[Reference solutions](Tutorial/ReferenceSolutions.md) lists all attempts. The solution on
a page is for the program as it is at that point. The same file in the finished engine
has grown since, so compare with it, but do not copy it whole.

**In Chapters 2 to 10 you set up the classes yourself.** A new class comes to you as a
job: what it is for, what happens to it in one run of the program, and the names that
later chapters use. Write its declaration, and only then open the folded one and
compare. Where the two differ in taste, keep yours; where later code needs a name,
take it over. In Chapters 11 to 14 the public half of a new class is printed, or you
start from a class that you have, and you find out what it has to keep. From Chapter 15
on the declarations are printed whole, so that your time goes into the graphics.

**Run Debug with validation on, always.** A Vulkan bug caught by a validation
message costs two minutes. The same bug caught by a black screen costs an
afternoon.

---

## The mental model, in one page

Vulkan does not draw for you. It lets you fill lists of commands for a second processor, and
hand them over. Almost everything in it follows from five ideas.

**1. Describe it, create it, destroy it.**
You fill a `Vk*CreateInfo` struct, call `vkCreateX` and get a handle. You give it back
yourself with `vkDestroyX`, before the device goes. `sType` is the first member and is always
set. `pNext` is a chain: newer versions and extensions hang their own structs onto it.

**2. Know what is made from what.**

```text
Loader (vulkan-1.dll)
+-- VkInstance                 -- API version, layers, instance extensions
    +-- VkSurfaceKHR           -- a platform window, wrapped
    +-- VkPhysicalDevice       -- a graphics card; looked up, not created
        +-- VkDevice           -- created from that physical device
            +-- VkQueue        -- where work is submitted; looked up, not created
            +-- VkSwapchainKHR -- the ring of images for the window
            +-- VkImage / VkBuffer / VkDeviceMemory
            +-- VkPipeline / VkPipelineLayout / VkDescriptorSetLayout
            +-- VkCommandPool -> VkCommandBuffer
```

What you have created, you destroy: first wait until the GPU no longer uses it, and then
destroy it before the thing that it was made from. What you only looked up has no destroy
call. (The surface is not made from the device. You need it when you look for a queue that
can present, and for the swapchain.)

**3. To record a command is not to run it.**
A `vkCmd*` function writes into a command buffer. The GPU begins some time after
`vkQueueSubmit2`, and the CPU goes on at once. So whatever the commands use must stay as it is
until the GPU has finished with it. (A command pool and all its command buffers belong to one
thread at a time.)

**4. All waiting is your job.** A barrier can do three things:

- **Order**: these stages wait until those have finished. The rest of the GPU goes on.
- **Memory**: what was written can be seen by those who read next. Without this a reader can
  get old bytes, although it has waited.
- **Layout**: an image is brought into the layout that its next use needs. Buffers have none.

Chapter 4 makes three questions out of them, which you ask before every barrier. And these are
the tools:

| Tool | Who waits for whom | Typical use |
| --- | --- | --- |
| `VkFence` | the CPU for the GPU | "is frame N's command buffer done, so I can reuse it?" |
| Binary `VkSemaphore` | the GPU for the GPU, between submits | the swapchain's image: acquired, drawn, presented |
| Timeline `VkSemaphore` | GPU and CPU, several at once | long chains of work (not used in this guide) |
| Pipeline barrier | later stages for earlier ones, on one queue | layouts, and compute passes that take turns |
| Queue family ownership transfer | one queue family for another | only with a second queue |

**5. The GPU does not know what your data means.**
A `VkBuffer` is a length and some flags. A `VkImage` is a size, a format and some flags. A
shader finds them through **descriptors**, which are bound in sets. Small things come to it as
**push constants**. And it can read from a plain 64-bit **address**, as Chapter 33, section 6
does. You do this once with care, in Chapter 8, and every demo after it gets easier.

---

## What changed since the tutorials you probably remember

If you remember Vulkan from the days of 1.0 or 1.1, about a third of what you had to write
then is optional or gone. This engine asks for **Vulkan 1.3**, where most of that happened.

| You remember | Do this instead | Why |
| --- | --- | --- |
| `VkRenderPass` + `VkFramebuffer` + subpasses | **Dynamic rendering** via `vkCmdBeginRendering` and `VkRenderingInfo` | Deletes two object types; a pipeline states its attachment formats directly instead of naming a compatible render pass. Core in 1.3. |
| `vkCmdPipelineBarrier`, `VkSubmitInfo` | **Synchronization2** via `vkCmdPipelineBarrier2`, `vkQueueSubmit2` | 64-bit stage and access masks, per-barrier stages, far fewer "which stage do I use" mistakes. Core in 1.3. |
| Baked viewport and scissor in the pipeline | `VK_DYNAMIC_STATE_VIEWPORT` and `VK_DYNAMIC_STATE_SCISSOR` | Pipeline survives window resize instead of being rebuilt. |
| A descriptor set written for every draw | Push constants for small per-draw data; sets grouped by how often they change — once per frame, once per material (Chapter 8, section 6) | Few sets, each written when its contents change rather than per draw. Descriptor indexing and buffer device addresses exist for when sets get in the way; in this book only the path tracer's route B needs one, a device address. |
| `vkGetPhysicalDeviceFeatures` | `vkGetPhysicalDeviceFeatures2` with `VkPhysicalDeviceVulkan1{1,2,3}Features` | One struct per API version instead of one per extension. |
| Fence per frame + `renderFinished` semaphore per frame | Fence per frame **in flight**, `renderFinished` semaphore per **swapchain image** | The classic per-frame present semaphore is a genuine validation error. Chapter 4 explains it. |
| Hand-rolled `vkAllocateMemory` per resource | Vulkan Memory Allocator | Ships with your SDK, as an optional component. Chapter 8 shows allocation by hand once (read, not typed), then switches. |

Leave these alone for now: `VK_EXT_shader_object`, graphics pipeline libraries, mesh shaders,
`VK_EXT_descriptor_buffer`, and compute on a second queue. Each is worth it later, and in your
way today. The [appendix](#named-not-built) lists them, with everything else that the guide
names and does not build.

---

## Reference: decisions every chapter relies on

What stands here is decided once and used by many chapters. Skim it now, so that you know it is
there. The chapters link back to it when they need it.

### Pages beside the chapters

These pages stand beside the chapters. You can do without all of them.

| Page | Open it when |
| --- | --- |
| [Reference solutions](Tutorial/ReferenceSolutions.md) | you are stuck at an attempt, or want to work on a prepared exercise ([how to start one](Tutorial/ReferenceSolutions.md#working-a-prepared-exercise)) |
| [Where each idea comes from](Tutorial/ConceptSources.md) | you want to read more about something |
| [Pictures to compare with](Tutorial/ReferenceImages.md) | you are not sure about your own |
| [Building with Premake](Premake.md) | you use Premake every day, or want another generator |
| [Scene documents reference](Tutorial/SceneDocumentsReference.md) | you are in Chapter 45, and want to know how else a program can name its data, or how the finished engine tests a scene file |
| [Particle extensions](Tutorial/ParticleExtensions.md) | you want more to do with particles, after 21, 52, 54 or 55. [Choose by mechanism](Tutorial/ParticleExtensions.md#choose-by-mechanism) helps you to pick |
| [Foliage batches](Tutorial/FoliageBatches.md) | you have the bushes of Chapter 39 and step 1 of [Renderer convergence](Tutorial/RendererConvergence.md#convergence-geometry), and want to follow plants of two sizes through their draws |
| [Which branch is for what](BranchWorkflow.md) | you set up your folders, before Chapter 1 |

[Renderer convergence](Tutorial/RendererConvergence.md) is a lesson. It stands among the
chapters, between 39 and 40.

### Conventions every chapter uses

From Chapter 9 on every chapter does these things in the same way. Each is said once, here or
in the chapter named.

**Barriers come from three questions.** What wrote, what reads next, and in which layout
(Chapter 4, section 5)? The common ones are rows of its
[cookbook](Tutorial/04-Commands-And-Synchronization.md#barrier-cookbook), or of its
[list of later barriers](Tutorial/04-Commands-And-Synchronization.md#appendix-barriers-the-later-chapters-add).
A chapter names the row and says what is different. It explains a barrier in full only when the
case is new.

**A quiet validation layer proves nothing until a deliberate fault has made it speak.** Chapter
5's exit check makes the first one. Chapter 2, section 2 turns on the setting without which the
layer does not look at what shaders read and write. A chapter that adds a barrier gives you a
line to weaken: do that, read the message, and put the line back.

Some faults the layer did not see, in the version that was used here:

- atomics count as reads (20, 26);
- a read through an array of descriptors (30);
- a second rendering scope that loads the same image (21);
- a write after a write with a read in between (29, section 5);
- what a wait for a fence is supposed to make safe (36, section 8);
- the vertex input of an indirect draw (39, section 9).

A newer layer may see more
([its documentation](https://github.com/KhronosGroup/Vulkan-ValidationLayers/blob/main/docs/syncval_usage.md)
says what it can do), so try again when you have changed the SDK.

**The exit check asks for what the checkpoints did not.** And from Chapter 9 on it always asks
for this, without saying so: validation stays silent (from Chapter 18 on at 4 samples as well),
the window can change its size, you can switch to another demo and back, and the program ends
without a complaint about leaked memory (Chapter 9, section 5). Chapter 34, section 8 has a
longer list for the end of a demo.

**A demo is Chapter 9's.** Its interface (section 2), what it is handed (3), its panel (6) and
the one line that registers it (7). The gradient in section 8 is the pattern for all later ones.
A later chapter prints only what its demo has more.

**A slider for a number is a guarded one.** ImGui lets you type "nan" or "inf" into a slider.
So every slider, drag and colour editor for floats here goes through a function of
`pf::debug_panels` that puts the old value back then. It takes the same arguments.
`sliderFloat` and `colorEdit4` come in
[Chapter 9, section 6](Tutorial/09-Demo-Harness.md#guarded-float-widgets), `colorEdit3` in its
section 8, `dragFloat3` in Chapter 12, `dragFloat` in 16, `dragFloatRange2` in 26 and
`dragFloat4` in 45. `sliderFloat3` comes in 61. If one is missing in your program, take it from there.
`ImGuiSliderFlags_AlwaysClamp` stands only where a typed number would be dangerous.

**Descriptor sets.** Chapter 8, section 6 teaches the layout, the pool and the set. The pool is
counted from the layout: if you count wrong, one graphics card may not complain (Chapter 24,
section 3). Chapter 20, section 4 makes a helper out of all this. From there on a chapter
prints its table of bindings and the call.

**Uploads.** A buffer goes through a staging buffer (Chapter 8, section 2). An image with its
mip levels is Chapter 15, section 5. Chapters 36 and 38 show only what differs.

**Time on the GPU.** Chapter 21, section 8 measures it with timestamps, and Chapter 24, section
9 makes a class of that. Milliseconds from one computer do not hold on another. So a chapter
says what to measure, and in which direction a change should move it. Where it prints numbers,
it names the graphics card, and they are there to be compared with each other, not to be
reached.

**Generate again after a new file.** When you add, rename, move or delete a source or shader
file, run `GenerateProjects.bat` again (Chapter 1, section 3 says why). F5 in VS Code does it for
you.

**Where the measured numbers are.** The text prints the few that it teaches with, and those that
you compare. All others are in `REFERENCE.md` on the branch `reference-main`.

**Files you do not type.** Test scenes, the island, its materials and its plants are on the
`start` branch under `Assets/`, together with the scripts that made them. A chapter prints
the part of a script that it teaches, and says how to run it. (The three trees of Chapter 40's
second page are in the finished program, into which that page is typed.) A second island lies in
`Assets/Terrain/Island/Second/`. Only the finished program opens it, and the pages about it are not
written yet.

So are the tests in `Tests/TutorialHarness/`. Chapters 53 to 60, 62 to 64 and 67, the third page of 15, the
second to fourth of 40 and the lesson on settings each bring one, and say how to build it. (Those of 40 are in
the finished program.) Most of them begin with `PF_TEST_STAGE` at 0, and the chapter tells you when to raise
that number, because the test cannot check what you have not written yet. Chapters 65 and 66 go on with the test
of 64: it has a stage for each of them. (If your copy of a test is older than the chapter, take the new one from
`start`.)

**How code is shown.** The first line of a listing is a comment that says where it goes. Short
functions stand whole. When a longer one grows, the text names the place: "after the line
that ...", "in place of ...". Put it there, and do not append a second function of the same
name. "For now" means that the same chapter will replace it.

**Whose program it goes into** stands in each chapter's header. Chapters 1 to 39, Renderer
convergence, 45 and 59 to 67 are typed into your own. Chapters 40 to 43 and 46 to 52 are problems in the finished
program, and print what their answers need. Chapters 53 to 58, the lesson on settings and the
further pages of 40 are typed again, but into the finished program as it was the day before. The header of each has
the command that takes you back to that day.

<a id="resource-owner-identity"></a>

**Owners are not copied.** A class that owns something on the graphics card, or a window, can
be neither copied nor moved. Make it where it is to stay, and call its `Initialize` and
`Shutdown`. `AllocatedBuffer` and `AllocatedImage` are plain records: a copy of one names the
same buffer, so only one of the two may give it back.

**Running `Horizon` (35–43, 48, 56, 58).** Chapter 35, section 1 says how: the sky on,
click the scene before keys reach the demo, and the mouse turns the camera. Since Chapter 58 Horizon draws a
grass canopy over the ground past the coast's clump cards, and the cards reach 120 m with a 30 m fade;
`--grass-canopy 0 --coast-grass-reach 42 --grass-reach-fade 0` gives the grass of Chapters 41 to 57 as they
were written. Newer pages have changed more of the island than its grass, and some of these changes have a flag,
too: `--ground-copies 0` lays the photographs of the ground as they lay before page 4 of Chapter 38,
`--leaf-glow 0` takes away the light that comes through the leaves (page 3 of Chapter 40), and
`--crown-gaps 0` closes the gaps in the far crowns again (page 4 of Chapter 40). Without `--sky` the finished
island also starts with a look of its own: another sky, another curve, and three more kinds of trees.
`--sky off`, or the sky that a page names, takes all of that away.

**Prepared exercises.** A few attempts can also be worked on alone. From Chapter 37 on
that is in an older copy of the finished program, with one piece missing. For Chapters 12,
16, 39, 42, 43 and 45 there are small programs without a window.
[Reference solutions](Tutorial/ReferenceSolutions.md) marks them, and
[says how to start one](Tutorial/ReferenceSolutions.md#working-a-prepared-exercise).

### SandboxGame's command line

`SandboxGame.exe` reads its settings as `--name value` pairs, in `parseSettings`
in `Source/SandboxGame/Main.cpp`. Every flag takes exactly one value, so a
switch is written `--bloom 1`, and an odd number of arguments stops the program.
An unknown flag is reported and ignored; most values outside their range stop
the program with a message that names the limits. Values without a default below
start empty or off. With F5, in Visual Studio and in VS Code, the pairs come
from `debugargs` in `premake5.lua` (Chapter 5, section 3).

The Where column names the chapter that teaches a flag or the setting it
sets. A flag marked *harness* exists in the assembled reference for scripted
runs and the verification harness (the reference's `Tests/TutorialHarness/README.md`); no
chapter asks you to type it into your own `Main.cpp`, and a chapter that uses
one in a command names what it does there.

Your own program knows only the flags that you have typed: `--gpu` and `--present`
(Chapter 5), `--demo` (9), `--scene` (14), `--msaa` (18) and, if you wanted them,
`--render-path` (22) and `--sky` (23). It ignores all others with a warning. Many
of those have a slider or a box in a panel: see the chapter in the Where column.

**Choosing the GPU, the demo and the scene.**

| Flag | Values (default) | What it sets | Where |
| --- | --- | --- | --- |
| `--gpu` | part of a device name | The GPU whose name contains it, as Chapter 2, section 5 chooses between two | Chapter 5, section 3 |
| `--present` | `fifo` (default), `fifo-relaxed`, `mailbox`, `immediate` | The present mode. An unknown name, or a mode the surface lacks (Chapter 3), falls back to FIFO with a warning | Chapter 5, section 3 |
| `--demo` | part of a demo's name | The demo to start on: the first whose name contains it, or the first demo | Chapter 9, section 7 |
| `--scene` | a file in `Assets/Scenes`, or a path | The USD viewer's first scene | Chapter 14, section 9 |
| `--msaa` | `1` (default; `4` for the finished Horizon without `--sky`), `2`, `4`, `8` | The scene's sample count, lowered to what the GPU offers | Chapter 18, section 3 |
| `--width`, `--height` | 320-7680 and 240-4320 (1280 × 720) | The window's size at startup | *harness*; used in 40, 42, 48, 49, 56 and 58 |

**Bounded and scripted runs.**

| Flag | Values (default) | What it sets | Where |
| --- | --- | --- | --- |
| `--frames` | a count (0: run until closed) | Exits after that many frames. The captures below need it | *harness*; used in 40, 42, 43, 48–51, 53 and 56–58 |
| `--fixed-dt` | seconds, 0-0.1 (0: the real clock) | A fixed time step, so an animated frame repeats from run to run | *harness*; used in 40, 42, 43, 48, 51–53, 56 and 58 |
| `--capture` | a `.bmp` path | After the last frame, the resolved HDR scene, tone-mapped again on the CPU, before the UI: no bloom and no grading. It refuses the AgX curve and metered exposure, which the CPU cannot repeat: use `--capture-output` | Chapter 49, section 2; used in 57 |
| `--capture-output` | a `.bmp` path | After the last frame, the bytes the composite actually wrote, before the UI | Chapter 49, section 2; used in 40, 42, 50, 51, 53 and 56 |
| `--capture-ui` | a `.bmp` path | After the last frame, the whole frame with the UI | *harness*; used in 49 |
| `--sequence` | a folder | The scene as one BMP per frame over an interval, made as `--capture` makes it and with the same limits; at most 600 images; not with `--benchmark` | *harness*; used in 42, 56 and 58 |
| `--sequence-first`, `--sequence-last`, `--sequence-every` | frame numbers (1; 0 means `--frames`; 1) | The interval and the stride of `--sequence` | *harness*; used in 42, 56 and 58 |
| `--benchmark` | a `.csv` path | CPU and GPU timings, one row per frame after the warmup | Chapter 40, [the measuring](Tutorial/40-Forests-To-The-Horizon.md#ch40-measure-the-whole-forest); Chapter 48, section 11; Chapter 49, section 6; Chapter 50, section 7; Chapter 51, section 7; Chapter 56; Chapter 58, section 9 |
| `--warmup` | frames (60) | How many frames `--benchmark` skips | *harness*; used in 40, 48, 56 and 58 |
| `--cycle-every` | frames (0: off) | Switches to the next demo every that many frames | *harness* |
| `--resize-at` | a frame number | Resizes the window to 1100 × 650 at that frame | *harness*; used in 49 |
| `--msaa-at` | a frame number | Switches to 4x MSAA at that frame, or to the GPU's largest count if it is lower | *harness* |
| `--ui-scale` | 0.75-3 (0: the window's content scale) | The UI scale, Chapter 7, section 5's live scale | *harness* |
| `--ui-scale-at` | a frame number | Applies `--ui-scale` at that frame instead of at startup | *harness* |
| `--ui-section` | `scene` (default), `render`, `stats` | The sidebar category of the assembled reference's workspace, Chapter 9's optional transfer (after its exit check) | *harness*; used in 49–51 |
| `--ui-controls` | `0`, `1` (1) | Hides or shows that sidebar's controls | *harness* |

**The picture: sky, tone and post-processing.**

In the finished program `Horizon` differs from the other demos. (In your own it starts
like them.) They start plain: no sky, light simply cut off at white, no bloom, one sample
for each pixel. The island starts with nearly all that the chapters have built: the
physical sky, firm clouds that throw shade, the AgX curve with dither, an exposure that
adapts, bloom, four samples and five kinds of trees. The trees right around you throw the
shadow of their next simpler shape there (**LOD0 casts LOD1**, Chapter 39, section 4).
Where a start value differs, the tables say so. An option that you give wins over it.

`--sky` does more than that. **Whoever gives it, with whatever value, chooses everything.**
Then the island has no start look of its own, and `--sky off` starts it as plain as the
others. A chapter that starts the island of today's finished program names `--sky` in its
command, so you see what its page says. With `Horizon`, `--capture` and `--sequence` need
the option, too: they cannot repeat this curve and this exposure. Give `--sky off` also for
a picture whose colors are numbers, such as **Overdraw** or `--grass-debug-view`. The curve,
the exposure, the bloom and the dither would change them.

| Flag | Values (default) | What it sets | Where |
| --- | --- | --- | --- |
| `--sky` | `off` (default; Horizon `atmosphere`), `sun`, `environment`, `atmosphere` | The engine's one sky setting. Any value takes Horizon's own start look away | Chapter 23, section 8; `atmosphere` from Chapter 51 |
| `--clouds` | `0`, `1` (1) | The clouds, whenever a sky is on | Chapter 28 |
| `--cloud-coverage` | 0-1 (0.5; Horizon 0.35) | **Coverage**: where the noise of the weather is cut off | Chapter 28, sections 8 and 9 |
| `--cloud-fine-share`, `--cloud-firmness` | 0-1 (0; Horizon 0.3); 1-8 (1; Horizon 3) | How much of the noise at the edges is the finer one, and how much sooner a cloud is full | Chapter 62, section 2 |
| `--cloud-fine-cube` | `0`, `1` (0; Horizon 1) | Faces of 512 x 512 texels for the clouds, marched in tiles | Chapter 62, section 3 |
| `--cloud-shade` | `0`, `1` (0; Horizon 1) | **Shade on the ground**: the clouds take the sun away from the land | Chapter 62, section 7 |
| `--exposure` | stops, -10 to 10 (0) | Exposure before the tone curve | Chapter 16, section 6; used in 49 |
| `--exposure-mode` | `fixed` (default; Horizon `metered`), `show`, `metered` | `show` counts the picture and draws the meter's bars; `metered` also lets the picture follow it, with `--exposure` as a correction | Chapter 59, sections 5 and 7 |
| `--exposure-range` | `low,high` in per cent, 0-80 and 81-100 (`40,90`) | Which pixels the meter averages, sorted from dark to bright | Chapter 59, section 6 |
| `--tone-curve` | `raw` (default; Horizon `agx`), `aces`, `reinhard`, `agx` | The tone curve | Chapter 16, section 6; `agx` from Chapter 59, section 2; used in 51 and 52 |
| `--dither` | `0`, `1` (0; Horizon 1) | Half an 8-bit step of noise on the encoded picture | Chapter 59, section 3 |
| `--bloom` | `0`, `1` (0; Horizon 1) | Bloom | Chapters 49 and 61 |
| `--bloom-threshold`, `--bloom-knee` | 0-64000 (1, 0.5) | Bloom's soft threshold | Chapter 61, section 4; Chapter 49, section 3 |
| `--bloom-strength`, `--bloom-levels` | 0-2 (0.08); 1-6 (5) | How much bloom is added, and over how many pyramid levels | Chapter 61, section 5; Chapter 49, section 4 |
| `--grade-gain` | `r,g,b`, each 0-16 (`1,1,1`) | The grade's gain per channel | Chapter 61, section 7; Chapter 49 |
| `--grade-saturation` | 0-2 (1) | The grade's saturation | Chapter 61, section 7; Chapter 49 |
| `--graphics-fixture` | `black`, `constant`, `impulse`, `patches` (default) | The Graphics tests demo's picture | Chapter 49, section 1 |
| `--graphics-radiance` | 0-64000 (4) | That picture's radiance | Chapter 49, section 1 |
| `--atmosphere-density` | 0-4 (1) | The physical atmosphere's density | Chapter 51, section 4 |
| `--atmosphere-distance` | metres, 1000-200000 (200000) | The longest distance aerial perspective covers | Chapter 51, section 5 |
| `--atmosphere-multiple` | `0`, `1` (1) | Multiple scattering | Chapter 51, section 4 |

**The USD viewer, the particles and the path tracer.**

| Flag | Values (default) | What it sets | Where |
| --- | --- | --- | --- |
| `--render-path` | `forward` (default), `deferred` | The USD viewer's path | Chapter 22; used in 50 |
| `--fog` | `0`, `1` (0) | Fog in the USD viewer's scenes | Chapter 60, section 2 |
| `--fog-density`, `--fog-lean`, `--fog-reach` | per metre, 0-0.2 (0.03); 0-0.9 (0.55); metres, 5-400 (60) | How much of the light a metre takes, how far forward a droplet throws it, where the fog ends | Chapter 60, sections 2 to 4 |
| `--fog-method` | `steps`, `cells` (`cells`) | A loop for every pixel, or the block of cells | Chapter 60, sections 3 and 9 |
| `--fog-steps`, `--fog-noise` | 1-64 (12); `0`, `1` (0) | The loop's steps, and a start that differs from pixel to pixel | Chapter 60, sections 3 and 5 |
| `--fog-samples`, `--fog-remember` | 1-16 (1); `0`, `1` (1) | Points asked in every cell each frame, and whether what last frame found is blended in | Chapter 60, sections 10 to 13 |
| `--fog-smooth`, `--fog-fine-cells` | `0`, `1` (1); `0`, `1` (0) | The cells read along a cubic curve; cells of 8 pixels instead of 12 at 1920 x 1080 | Chapter 60, section 9 |
| `--fog-slice` | 0-64 | Shows one slice of the block instead of the scene | Chapter 60, sections 7 and 8 |
| `--viewer-walk` | metres a second, -10 to 10 (0) | The USD viewer's camera walks ahead over the ground, for scripted runs | *harness* |
| `--bumps-from-color` | millimetres, 0-120 (0: off) | Starts the USD viewer with its box **Bumps from color** on, so deep from black to white. (The island's **Bark bumps** are a box of their own) | Chapter 15, section 17 |
| `--sky-light` | `0`, `1` (1) | The Sky panel's **Light the scene with the sky** | Chapter 24, section 4 |
| `--ao` | `0`, `1` (0) | Screen-space AO. It needs the USD viewer, `--render-path deferred` and `--msaa 1` | Chapter 50, section 2 |
| `--ao-radius`, `--ao-strength` | metres, 0.01-10 (0.6); 0-2 (1) | The AO radius and strength | Chapter 50, section 2 |
| `--ao-view` | `lit` (default), `raw`, `filtered` | What the AO view shows | Chapter 50, section 2 |
| `--soft-distance` | metres, 0-1 (0: off) | The particles' soft-intersection distance | Chapter 21, section 9 |
| `--particle-preset` | `fountain`, `disc`, `puff`, `firework`, `fire`, `cover-test`, `smoke`, `fire-to-smoke` | Starts the Particles demo on a preset, which also points the camera; an unknown name is an error | Chapters 54, section 2, and 55, section 6 |
| `--frame-route` | `hand` (default), `declared` | The Life and Particles demos' barrier route: the hand-written barriers, or the ones Chapter 57's layer derives from what each pass declares | Chapter 57, section 4 |
| `--frame-explain` | a record's number N, counted from 0 (-1: none) | Prints the declared route's Record N, each derived barrier as the call you would have typed; Main warns if the route is `hand` | Chapter 57, section 4 |
| `--path-route` | `0` (route A, default), `1` (route B) | The path tracer's route | Chapter 33; route B in section 6 |

**Horizon.**

| Flag | Values (default) | What it sets | Where |
| --- | --- | --- | --- |
| `--horizon-view` | a viewpoint's name, such as `Coast` or `Forest floor` | Starts at one of the panel's viewpoints | *harness*; used in 40–43, 48, 51, 56 and 58 |
| `--horizon-route` | `edge-sweep`, `aerial-orbit`, `forest-run`, `coast-walk`, `coast-orbit`, `coast-rim`, `walk`, `turn` | A scripted flight; `walk` and `turn` start from the selected ground view, 3 m/s along its heading or 6 degrees a second in place | Chapter 40, [CH40-measure-the-whole-forest](Tutorial/40-Forests-To-The-Horizon.md#ch40-measure-the-whole-forest); `walk` and `turn`, Chapter 58, section 9 |
| `--horizon-world` | `integrated` (default), `legacy` | The persistent coastal world, or the older isolated one | Chapter 48, [CH48-persistent-world](Tutorial/48-Grass-In-The-Coastal-Pipeline.md#ch48-persistent-world) |
| `--horizon-island` | `first` (default), `second` | Which island opens: its three pictures, what stands on it, and its viewpoints. If its heights cannot be read, the first one opens, with a warning in the log; with `--frames` the run ends with an error instead | *harness* |
| `--horizon-view-cycle-every` | frames (0: off) | Visits the six bookmarks in turn and checks that the world survives | Chapter 48, [CH48-persistent-world](Tutorial/48-Grass-In-The-Coastal-Pipeline.md#ch48-persistent-world) |
| `--far-forest` | `0`, `1` (1) | The far forest | Chapter 40 |
| `--impostor-rebake` | `0`, `1` (0) | Bakes the impostors again instead of reading the cache | Chapter 40 |
| `--more-tree-kinds` | `0`, `1` (1; 0 when `--sky` is given) | **More kinds of trees**: birches, beeches and Scots pines among the island's oaks and pines | Chapter 40, section 7 |
| `--leaf-glow` | `0`, `1` (1) | **Light through leaves** | Chapter 40, sections 11 and 16 |
| `--crown-gaps` | `0`, `1` (1) | **Gaps in far crowns**: a far tree shows one picture and keeps its gaps; `0` mixes four and cuts them, as before Chapter 40's page 4 | Chapter 40, sections 17 and 20 |
| `--ground-copies` | `0`, `1` (1) | **Copies**: the photographs of the ground lie in copies, so that they do not come back in rows (the sand stays as it lies); `0` is the ground from before Chapter 38's page 4 | Chapter 38, sections 13 and 18 |
| `--leaf-decorrelation` | `0`, `1` (1) | **Decorrelate coarse samples** | Chapter 39, section 6, and with one sample Chapter 40, section 20 |
| `--leaf-overlap` | 1-8 (1) | A diagnostic: that many layers per leaf plate, each a turned or mirrored copy of the picture | *harness* |
| `--shadow-culling` | `0`, `1` (1) | **Cull per cascade**: each shadow map draws only what it needs. With `0` every map draws everything, and the picture is the same | [Renderer convergence](Tutorial/RendererConvergence.md), step 2 |
| `--shadow-stabilize` | `0`, `1` (1) | Shadow stabilization, Chapter 17, section 12's idea | *harness* |
| `--shadow-distance`, `--shadow-reach` | metres, 10-500 and 0-500 (Horizon's own) | How much view depth receives shadows, and how far towards the sun past each cascade a caster still casts (Chapter 17, section 2's `maxDistance` and `casterReach`) | Chapter 37, section 8 |
| `--coast-grass`, `--coast-sea`, `--coast-flow` | `0`, `1` (1 each) | The coast's grass (41), its sea (41) and its shoreline flow (43); `--coast-grass 0` also removes Chapter 58's canopy | *harness*; `--coast-grass` used in 40 and 41, `--coast-flow` in 43, `--coast-sea` in 41 and 48 |
| `--coast-water-view` | `water` (default), `elevation`, `depth`, `speed`, `wetness` | The Coastal view selector: what the coastal water shows | Chapter 43, in its Files And Experiments |
| `--coast-grass-reach` | metres, 12-200 (120) | How far the coastal grass's cards reach (42 m before Chapter 58) | Chapters 41, 48 and 58 |
| `--grass-canopy` | `0`, `1` (1) | The grass canopy past the cards; `0` with `--coast-grass-reach 42 --grass-reach-fade 0` gives the grass of Chapters 41 to 57 | Chapter 58, section 7; used in 41 and 48 |
| `--grass-canopy-view` | `0`, `1` (0) | **Show canopy cover**: the canopy's cover as grey | Chapter 58, section 7 |
| `--grass-reach-fade` | metres, 0-100 (30; 0 keeps the morph band) | The cards' outer fade band, over which the canopy takes over | Chapter 58, section 8; used in 41 and 48 |

**Grass, in the Grass demo and on Horizon's coast.**

| Flag | Values (default) | What it sets | Where |
| --- | --- | --- | --- |
| `--grass-view` | `near` (default), `grazing`, `aerial`, `transition` | The Grass demo's camera | Chapter 46, [Start in the meadow](Tutorial/46-Capturing-Grass-Clumps.md#start-in-the-meadow); used in 47, 48 and 53 |
| `--grass-route` | `none` (default), `traverse`, `orbit` | A scripted Grass demo camera | Chapter 47, [Start with a walk](Tutorial/47-Grass-Representation-Handover.md#start-with-a-walk) |
| `--grass-impostors` | `0`, `1` (1) | The captured-clump proxies, in either demo | Chapters 47 and 48 |
| `--grass-geometry-pixels`, `--grass-proxy-pixels` | pixels: proxy+1 to 80 (32); 2-40 (12) | The screen sizes of the handover from blades to proxies | Chapters 46 to 48 |
| `--grass-shadows` | `0`, `1` (1) | Grass shadows | Chapter 48; used in 47 |
| `--grass-surface` | `legacy`, `filtered`, `blades` (default) | The grass's surface model | Chapter 48 |
| `--grass-source` | `legacy` (default), `patches` | The clump source layout | Chapter 48 |
| `--grass-work-span` | `1`, `4` (4) | Fine cells per coarse work cell | Chapter 48, [CH48-coarse-work](Tutorial/48-Grass-In-The-Coastal-Pipeline.md#ch48-coarse-work) |
| `--grass-debug-view` | `shaded` (default), `strip`, `normals`, `lod`, `tiles`, `clumps`, `wind`, `edge-on`, `coverage`, `albedo`, `ambient`, `diffuse`, `transmission`, `specular`, `occlusion` | A debug view of the grass | Chapters 25–27 and 46–48 |
| `--grass-flat` | `0`, `1` (0) | Flattens the Grass demo's ground | *harness*; used in 46 and 47 |
| `--grass-wind` | 0-1 (0.6) | The Grass demo's world-wind gust strength (Chapter 42, section 1) | *harness*; used in 47 |
| `--wind-turn-at`, `--wind-turn-to` | a frame number (0: never); degrees, -360 to 360 | At that frame, sets **Blows toward** in the Grass and Horizon demos, as a drag would; from Chapter 42, section 2 the wind turns there at its turn rate | Chapter 42, section 1 |
| `--wind-guide` | `none` (default), `lighthouse`, `tower`, `keep`; needs `--wind-turn-at` | At that frame, sets Horizon's **Guide toward** | Chapter 42, section 2; Chapter 56 |
| `--wind-speed` | m/s, 0 to 60; outside it is held to it with a warning (the panel's slider stops at 30) | Sets the world wind's **Mean speed** in the Grass and Horizon demos. It does not move the coast's sea-spectrum wind (decoupled since Chapter 42), so on Horizon the grass and the sea disagree | Chapter 53, section 2; used in 56 |
| `--grass-response` | `name=value`, repeatable, the last of a name wins; a value outside the setting's range is held to it with a warning; an unknown name or bad number is an error that lists the names | Sets one of the wind-response settings (the **Wind response** panel's sliders; `springDamping`, ...: 32 in Chapter 53, 19 once Chapter 56 moves the 13 front settings to `--wind-fronts`) in the Grass demo and on Horizon's coast | Chapter 53, section 2; used in 56 |
| `--wind-fronts` | `name=value`, repeatable, the last of a name wins; a value outside the setting's range is held to it with a warning; an unknown name or bad number is an error that lists the names | Sets one of the 13 front settings (`frontSpeed`, `gustSpacing`, ...) of the world wind in the Grass and Horizon demos, the two that own one | Chapter 56, section 1 |
| `--plant-wind` | `0`, `1` (1) | Horizon's **Plants in the wind** switch: `0` draws the trees, the understory and the shadows rigid, as before Chapter 56. Any other value is an error | Chapter 56, section 2 |
| `--grass-sun-elevation`, `--grass-sun-azimuth` | degrees, 1-90 (35); 0-360 (230) | The Grass demo's sun | *harness*; used in 48 and 51 |

### The math, chapter by chapter

Mathematical methods and convention checks, in reading order. Basic linear
algebra entries are refreshers, not additional prerequisites to learn here.
Use this table to find a renderer-specific convention or an unfamiliar method.

| Math | What it is for | Taught in |
| --- | --- | --- |
| Vectors: adding, scaling, length, normalizing | Positions, directions, colors | Assumed |
| The sRGB curve, and why light is added in linear | Every color you store or display | Chapter 3, section 2, with numbers; Chapter 8, section 4, the exact formula |
| Clip space, and values blended across a triangle | Where a vertex lands; the triangle's gradient | Chapter 6, section 2 |
| Blending two values by a fraction: linear interpolation, `mix` | The sRGB curve's two pieces; later, everything that fades | Chapter 8, section 4 |
| Byte layout: alignment and padding (`std140`, `std430`) | Structs shared between C++ and shaders | Chapter 8, section 8 |
| NaN and infinity; why a clamp by `<` and `>` cannot see a NaN | Panels that take a typed value | Chapter 9, section 6 |
| A matrix times a point; its columns as where the axes land; composing right to left; `w = 1` points and `w = 0` directions | Moving things, cameras | Chapter 10, section 1 |
| Perspective projection, read one row at a time; the divide by `w`; depth precision | The camera's picture | Chapter 10, sections 2 and 9 |
| Quaternions, used as a tool | Orientations | Chapter 10, section 3 |
| The inverse of a matrix | The view matrix | Chapter 10, section 4 |
| Yaw and pitch from `sin` and `cos` | Fly and orbit cameras | Chapter 10, section 6 |
| The cross product | Normals, which side is the front | Chapter 10, section 8; applied in Chapter 11, section 4 |
| Winding seen on screen | Back-face culling | Chapter 11, section 7, as pictures |
| Transpose; the normal matrix (inverse transpose); a rotation's transpose as its inverse | Normals under non-uniform scale | Chapter 11, section 13 |
| The dot product as a cosine: Lambert's law | Diffuse light | Chapter 11, section 14 |
| A column's length as its scale; the cross product in components; handedness; the determinant as a mirror test; the dot product with a unit vector as how far along it reaches, and Gram-Schmidt: making one direction perpendicular to another | Taking a matrix apart; a camera's frame | Chapter 12, section 5, building on Chapter 10, sections 1 and 8 |
| A plane as four numbers; a matrix's rows read as planes; the frustum from a matrix | Culling | Chapter 12, section 10, building on Chapter 10, section 2 |
| Where a line goes through a plane, `start / (start - end)`; a point inside three edges; the line behind a pixel, through the inverse of the view-projection | An outline round the picked node; picking by a click | Chapter 12, sections 11 and 12 |
| The distance at which a ball fills an angle, `r / sin(angle / 2)` | The camera goes to the picked node; a camera that fits a whole file | Chapter 12, section 13; used in Chapter 14, section 1 |
| Changing up axis and units with one matrix | Z-up and centimetre scenes | Chapter 14, section 2 |
| Row vectors and column vectors, and how the 16 numbers are stored | Reading USD's transforms | Chapter 14, section 3 |
| A lens's angle from `tan` of half of it | USD cameras | Chapter 14, section 6 |
| A polygon's normal as the sum of cross products around its edges (Newell's method) | Flat normals for imported meshes | Chapter 14, section 12, building on Chapter 12, section 5 |
| Mip levels and `log2`; screen-space derivatives from 2x2 quads | Textures seen from far away; `fwidth` | Chapter 15, section 5 |
| Radiance and irradiance; Lambert's 1/π; Schlick's Fresnel; three BRDFs side by side (Lambert, normalized Blinn-Phong, and the GGX microfacet model with Smith's G), each as an equation and as code | Physically based materials, and a live toggle between the models | Chapter 15, section 9 |
| The tangent frame, made perpendicular with Gram-Schmidt | Normal maps | Chapter 15, section 10, from Chapter 12, section 5 |
| The slope of a surface from the heights of its neighbors, and the normal that belongs to it; how many metres one unit of `u` is; the tangent frame from the step between two pixels | Normal maps out of a picture, as deep as you say; bumps in a shader that gets no tangents | Chapter 15, sections 15, 17 and 19 (optional) |
| Solid angle; light units (lux, candela, watts); inverse-square falloff; color temperature | USD's lights | Chapter 16, section 2 |
| Fading between two values (`smoothstep`) | A spot light's edge; later, level of detail without popping | Chapter 16, section 5, with a worked number; again in Chapter 26, section 6 |
| Exposure in stops; tone curves | Bright scenes on a display | Chapter 16, section 6 |
| A matrix that mixes three channels, a curve on the logarithm, and the inverse matrix | A bright colour that fades to white almost without changing | Optional Chapter 59, section 2 |
| Noise of half a step before rounding: the average of many rounded values is right where one is not | A slow gradient in 8 bits without bands | Optional Chapter 59, section 3 |
| Orthographic projection; a box around a frustum | The sun's shadow camera | Chapter 17, sections 1–2 |
| Normalized device coordinates | Looking a point up in the shadow map | Chapter 17, section 6 |
| Depth-bias slope | Shadow acne | Chapter 17, section 9, in words with a worked number |
| Uniform and logarithmic splits | Shadow cascades | Chapter 17, section 11 |
| An enclosing sphere; snapping to texels | Shadows that hold still | Chapter 17, section 12 |
| Samples and coverage | Anti-aliasing | Chapter 18, sections 1–2 |
| Coverage from `fwidth` | Soft cutout edges | Chapter 18, section 8, building on Chapter 15, section 5 |
| Hashing integers into uniform random numbers | Randomness on the GPU | Chapter 20, section 4; refined in Chapter 21, section 3 |
| An average of logarithms against a logarithm of an average; the average between two shares of a sorted list, read off a histogram | What a picture's brightness is, as one number | Optional Chapter 59, sections 4 and 6 |
| A share of the way left, 1 − e^(−speed × seconds), the same however the time is cut into frames | An exposure that settles alike at 30 and 144 frames a second | Optional Chapter 59, section 7 |
| Uniform random directions in a cone; stepping motion through time (Euler); exponential drag | Emitting and simulating particles | Chapter 21, section 3 |
| View space | Camera-facing billboards | Chapter 21, section 5 |
| Premultiplied alpha | Blending particles | Chapter 21, section 5 |
| Little's law | How many particles are alive | Chapter 21, section 7 |
| Depth back to view distance | Soft particles | Chapter 21, section 9 (exercise) |
| Cost as a product: pixels × overdraw × lights; bytes per pixel as bandwidth | Choosing forward or deferred | Chapter 22, section 1 |
| Octahedral encoding: a unit vector in two numbers | Normals in the G-buffer | Chapter 22, section 3 |
| Position from depth: the inverse view-projection and the divide by `w` | Lighting a pixel from the G-buffer | Chapter 22, section 5 |
| Planes through the eye from two projection entries; a sphere against a plane | Tiled light culling | Chapter 22, section 8, building on Chapter 12, section 10 |
| Positive floats ordered like their bit patterns | A min and max with integer atomics | Chapter 22, section 8 |
| A pixel's direction: un-projecting through the inverse of projection × rotation | The sky behind everything | Chapter 23, section 1 |
| Cube-map faces: the largest component picks the face; each face's right and down | Storing and sampling a sky | Chapter 23, section 2 |
| Latitude and longitude of a direction, both ways | Environment images, USD dome lights | Chapter 23, section 4 |
| A flat label on a sphere: dividing by the forward component | The test environment | Chapter 23, section 5 |
| A disk's solid angle; the radiance that delivers an irradiance, L = E / Ω | The sun's disk | Chapter 23, section 6, from Chapter 16, section 2 |
| Σ and ∫, the book's first: "add up the term for every piece", and the same for infinitely many infinitely small pieces; light on a surface as a cosine-weighted sum over the whole sky, stored as E / π | Ambient light from a sky | Chapter 24, section 1 |
| The solid angle of a cube texel, area / d³ | Adding up a sky stored in a cube | Chapter 24, section 2 |
| A weighted average over a lobe; splitting one sum into two (the split-sum approximation) | Reflections of a sky at every roughness | Chapter 24, sections 5–6 |
| A lobe's share within an angle; points placed by equal shares (importance sampling without random numbers) | The specular lookup table | Chapter 24, section 7 |
| Luminance; a threshold with a soft corner; means and mixtures whose shares add up to 1 | The grey of a color, and a glow that more levels do not make brighter | Optional Chapter 61, sections 4 and 5; again in Chapter 49, sections 1, 3 and 4 |
| A place back from its depth; how high a neighbor stands above a plane; weights that look at the depth | How much light a corner loses, worked out from the depth image | Optional Chapter 50, sections 2–5 |
| What a share per kilometre makes of a distance (e^−τ); sums along a ray, kept in tables; how much light is scattered into which direction; a series | The blue of the sky, the red of the evening sun, and haze in the distance | Optional Chapter 51, sections 1–5 |
| Jittered grids | Placing blades | Chapter 25, section 9 |
| A normal from two slopes | The ground's shading | Chapter 25, section 3; Chapter 36, section 4 |
| Cubic Bézier curves and their tangents | A blade's shape and normal | Chapter 25, sections 6–7 |
| A pyramid of farthest depths; choosing its level with `log2` | Occlusion culling | Chapter 26, section 9 (optional) |
| Voronoi cells; gradient noise | Clumps; wind | Chapter 27, sections 1 and 2 |
| The mean of two directions, as arrows and not as angles | A blade that turns half way to its tuft | Chapter 27, section 1 |
| A push in view space, brought back by the transpose | Blades seen from their edge | Chapter 27, section 3 |
| Pixels per metre from the projection | A minimum blade width | Chapter 27, section 4 |
| Light through a thin surface; a highlight in Blinn-Phong and in GGX | The grass's shading, with its own toggle | Chapter 27, section 7, from Chapter 15, section 9 |
| Density and extinction; mean free path; the number e and `exp`; Beer-Lambert's law, T = e^(−σd); optical depth | How much light gets through fog and cloud | Chapter 28, section 2 |
| A ray against a horizontal plane, t = (h − y) / d_y; a march as a sum of thin slices; one step's exact integral, S × (1 − e^(−σΔs)); jittering the start | Marching through the cloud layer | Chapter 28, section 3 |
| Phase functions; Henyey-Greenstein, one lobe and two | Which way a droplet scatters light; the silver lining | Chapter 28, section 6 |
| A 3D image's memory (n³; a 3D mip chain adds 1/7); Worley noise as the distance to the nearest of many random points, in 3D; noise that tiles; Perlin-Worley | Cloud shapes | Chapter 28, section 7, building on Chapter 27, section 2 |
| Remapping a range onto [0, 1]; coverage as one subtraction; a height profile from two smoothsteps | Cloud density | Chapter 28, section 9 |
| A mip level from a footprint (log2 of metres per texel), without derivatives | Sampling far clouds in a compute shader | Chapter 28, section 9, building on Chapter 15, section 5 |
| Multiple scattering as a sum of octaves | White clouds with the sun behind you | Chapter 28, section 11 |
| A color's luminance as one number, 0.2126 R + 0.7152 G + 0.0722 B | How bright a white cloud should be | Chapter 28, section 11 |
| The exponential moving average: its noise (a variance), w / (2 − w), and its lag, (1 − w) / w | Hiding a march's noise; ghosting | Chapter 28, section 13 |
| Several small numbers in one word: shifts and masks | More settings when a push block is full | Optional Chapter 62, section 2 |
| How far a slanted ray moves sideways, and how long it is, for each metre up (1 / sin of its height); a place counted in repeats, x − floor(x) | How much sun gets through the clouds, and which cloud stands before the sun | Optional Chapter 62, sections 6 and 7, building on Chapter 28, section 2 |
| Slices that grow by a constant factor, and the logarithm that leads back; a sum that answers for every distance at once | A block of air shaped like the view | Optional Chapter 60, sections 6 and 8 |
| A cubic B-spline drawn from four neighbours, in four filtered reads instead of sixteen | An edge without steps | Optional Chapter 60, section 9 |
| A point of the world through last frame's view and projection | Finding a cell's own past | Optional Chapter 60, section 12, building on Chapter 26, section 9 |
| Complex numbers as arrows; multiplying turns them | Waves with amplitude and phase | Chapter 29, section 1 |
| The inverse discrete Fourier transform; the FFT (butterflies, bit reversal) | Adding up every wave at once | Chapter 29, section 2 |
| Gaussian random numbers (Box-Muller, which uses `ln`, the inverse of `exp`); the Phillips spectrum | The sea's starting waves | Chapter 29, section 7 |
| The deep-water dispersion relation; differentiating a wave by multiplying by i k | Waves in motion, slopes, sharp crests | Chapter 29, section 8 |
| The Jacobian: how much a small square is squeezed; the determinant of Chapter 12, section 5 | Foam | Chapter 29, section 9 |
| Fresnel (Schlick) | Water's reflection | Chapter 29, section 10, from Chapter 15, section 9 |
| A repeat distance as a common multiple | Why one patch tiles; choosing patch sizes | Chapter 30, section 1 |
| Wavelength, wave number, and texels per wave; bands that do not overlap | Splitting waves between cascades | Chapter 30, section 2 |
| A spectrum over frequency turned into one over wave vectors (dω/dk, 1/k); the area under a curve in strips; Hs = 4√(variance); how steep a sea is | JONSWAP, and "Energy x" | Chapter 30, section 5 |
| A function of direction normalized by summing it | Directional spreading | Chapter 30, section 6 |
| A narrow peak sampled by a coarse grid | A swell in a cascade | Chapter 30, section 7 |
| Exponential decay and its half-life, τ ln 2 | Foam that lingers | Chapter 30, section 8, from Chapter 21, section 3 and Chapter 28, section 2 |
| Normalizing a cos^p lobe around the reflection, (p+1)/2π | The sun's glint in the sun's units | Chapter 30, section 10, beside the Blinn-Phong factor in Chapter 15, section 9 |
| Premultiplied over: sky × (1 − a) + cloud | Clouds in the water | Chapter 30, section 10, from Chapter 21, section 5 |
| Fixed-point iteration: guess, see where it lands, correct by the miss | The water's height above a place | Chapter 31, section 3 |
| A speed as the change over one frame | How fast water comes at a rock | Chapter 31, section 5 |
| Rounding at random so the average comes out right | How many particles to ask for | Chapter 31, section 6 |
| Archimedes' principle, F = ρgV, a column at a time | Floating | Chapter 32, section 1 |
| Torque r × F; moment of inertia, m(a² + b²)/12 for a box; τ/I in a body's own axes; a rotation's transpose as its inverse | A rigid body | Chapter 32, section 2, building on Chapter 10, section 8, Chapter 12, section 5 and Chapter 11, section 13 |
| The velocity of a point on a turning body, v + ω × r | Drag on the hull; the boat's spray | Chapter 32, section 2 |
| A spring's bob, √(k/m); a quaternion turned by an angular velocity, q + (h/2)(ω,0)q, normalized; substeps for a stiff spring | Moving the boat | Chapter 32, sections 1 (the bob) and 2, from Chapter 21, section 3 |
| A ray against a sphere: a quadratic in t | What each of the path tracer's rays hits | Chapter 33, section 3 |
| Probability, Monte Carlo integration, importance sampling, pdfs, Russian roulette | The path tracer | Chapter 33, sections 0 and 4 (importance sampling first met, without randomness, in Chapter 24, section 7) |
| The area of a disc, πR²: ground grows with the square of the distance; a thing of size s at distance d spans about s/d radians | Why the far view needs level of detail | Chapter 35, Where this is going |
| Float spacing, 2^(k−23) between 2^k and 2^(k+1) | Positions far from the origin; depth | Chapter 35, section 4; again in Chapter 35, section 5 |
| Depth's change per metre, n/d²; the smallest step, d²·2⁻²⁴/n stored the usual way and d·2⁻²³ stored reversed | Seeing far without z-fighting | Chapter 35, section 5 |
| Counting the steps between two floats from their bit patterns | The steps readout | Chapter 35, section 6, from Chapter 22, section 8 |
| Doubling: twelve rings of one grid, each twice the last, reach 2¹¹ times as far for twelve times the cost | Clipmap rings | Chapter 36, section 2 |
| Cells per wavelength (two to draw a wave, four to keep its shape); the largest cell at distance d, d/(N/4 − 1); smoothstep as a fade | Detail by distance | Chapter 36, section 3 |
| A bilinear sample worked by hand | The heightmap's height on the CPU | Chapter 36, section 9 |
| Where a world point lies on a map: (xz + MAP_ORIGIN) over the map's side, plus a half | Which texel lies under a point | Chapter 36, section 9 |
| A mip level as an average, and a blend between two levels | Standing objects on the ground the rings draw | Chapter 37, section 4, from Chapter 36, section 9 |
| An object's height on screen in pixels; a band of hysteresis around each threshold | Choosing an object's level | Chapter 37, section 5, from 35 |
| Value noise | Where the forests stand | Chapter 37, section 6 |
| A remainder that is never negative; the smallest move worth making, in pixels | A pool of near trees that wraps round | Chapter 37, section 7 |
| Weights that add up to 1, and why bilinear filtering and mip levels keep them so | A material map that can be filtered | Chapter 38, section 1 |
| An octave faded by the ground one pixel covers, from the world position's screen derivatives | The far colour's lighter and darker patches | Chapter 38, section 3, from Chapter 36, section 3 and Chapter 15, section 5 |
| A slope s as a normal's y, 1/√(1 + s²) | Rock wherever a pixel is steep | Chapter 38, section 3 |
| A texel's size in metres against a pixel's | Tiling a photograph at its real size | Chapter 38, section 6 |
| A gain in linear light that moves an image's mean and keeps its contrast | Tinting a photograph to the island's colour | Chapter 38, section 6 |
| A tangent made from a world axis, Gram-Schmidt | Normal maps on ground with no tangents | Chapter 38, section 7, from Chapter 15, section 10 |
| A stretch between two percentiles; blending by height | Borders of clumps and stones | Chapter 38, section 8 |
| Three projections weighted by the normal's components to the fourth power; a projection from above stretched by 1/cos | Rock on cliffs | Chapter 38, section 9 |
| How much of a pattern comes back one step further on (its correlation with itself), and its contrast; a triangle's three corners in a leaning grid, and their weights; how much contrast a mixture keeps, √(w₁² + w₂² + w₃²) | Rows in numbers, and ground without them | Chapter 38, sections 12 and 14 (optional) |
| How many groups of 32 pixels share a core's 65,536 registers | Why a shader with fewer instructions can be slower | Chapter 38, section 18 (optional) |
| A ring of points round a turning axis; a frame turned by Rodrigues' rotation | Branches | Chapter 39, section 1, from 10 |
| A normal pointing away from the crown's middle; keeping the leaves' area with fewer cards | Leaf cards and their levels | Chapter 39, section 2 |
| A texel's size against a card's | Why far trees cast their solid stand-ins | Chapter 39, section 4 |
| The share of texels above a cutoff, a quantile, and the scale that restores it | Leaves that do not thin with distance | Chapter 39, section 6, from Chapter 18, section 8 |
| What a clear texel does to a mean of colours, and which colour does no harm there | Leaves that do not turn blue with distance | Chapter 39, section 6 |
| A count added per layer, read through the sRGB curve | The overdraw view | Chapter 39, section 7 |
| An edge as 4w(1 − w); a slope from a central difference; chances from weights | Where the understory grows | Chapter 39, section 8 |
| The cells a circle holds | Sizing the understory's grid | Chapter 39, section 9 |
| A turn about +Y written out | Planting each plant | Chapter 39, section 10 |
| The slope back out of a normal: its level part by its upright part | A wood's floor whose edge follows the hill | Chapter 39, section 10, from Chapter 38, section 3 |
| A budget for one frame, 1,000 / 60 ms, and what is left of it | What the plants may cost | Chapter 39, section 11 |
| The way whose highest place is the lowest, found for all squares at once by a queue that always hands out the lowest one; the steepest of eight ways down, with √2 across the corners; how much lies behind each square, added up in one walk back | Where rain runs, and how much of it comes together | Optional Chapter 67, sections 2 and 3 |
| A box against a plane; a distance back out of a depth, whichever way depth runs; how much haze lies over a surface, 1 − e^(−range / haze distance) | What a shadow map can leave out; near and far, said in one file; haze as a part of the engine | [Renderer convergence](Tutorial/RendererConvergence.md), step 2 and after it |
| A chance that depends on where a thing stands (`smoothstep` of a height, or of the light), one question after the other; one slow number that neighbors share, and that moves a border up and down | Which tree stands where | Chapter 40, section 7, from Chapter 37, section 6 |
| The normal of a plane from two steps on the screen, by a cross product; on which side of a plane two directions lie, by the sign of a product; what is left after a way through leaves, e^(−k·s), with half the leaves' area by the crown's volume as k; how much of a ball is dark, ½ − ½ cos φ | Leaves that let the sun through, and how many of them it reaches | Chapter 40, sections 12, 14 and 15 |
| A position kept as the sum of every frame's move, not velocity times time; the chord between two unit directions, 2 sin(Δθ/2), and the jump it causes, 2·v·t·sin(Δθ/2) | Gusts that do not jump when the wind turns | Chapter 42, section 2, from Chapter 27, section 2 |
| The difference of two angles brought into (−180, 180], the short way round; a turn of at most rate × dt a frame that lands exactly on its target | A wind that turns at a set rate | Chapter 42, section 2 |
| How much water passes from one cell to the next (HLL); the push of a step in the ground; one step in time made of two (RK2); how long such a step may be (the CFL limit) | Moving water without losing volume or disturbing a still lake | Chapter 43, section 0 |
| Exponential relaxation toward a target, v + (u − v)(1 − e^(−kW dt)), exact while the target holds still | A particle's velocity following the wind at any time step | Chapter 52, section 3 |
| A drag curve p/(1 + p) that grows with the speed squared and flattens | How far a wind of a given speed bends the grass | Chapter 53, section 2 |
| A soft limit, x/(1 + (x/L)⁴)^¼, odd, increasing and always under L | A lean that never folds a blade past its limit | Chapter 53, section 2 |
| A damped spring's step response in closed form, 1 − e^(−ζωt)(cos ω_d t + ζ/√(1−ζ²) sin ω_d t), and its overshoot | A clump that goes over, swings back past rest and settles | Chapter 53, section 3 |
| Pushes that add: the response to a sum of pushes is the sum of their responses (superposition), each started at its own time | A gust as a train of fronts, each answered separately | Chapter 53, section 4 |
| A time delay: a response read at t − lag, and a lag that grows along the blade | The tip answering after the root | Chapter 53, section 4 |
| Inverse-CDF sampling: invert the share of the area (or volume) inside a radius, `R√u` on a disc and `R∛u` in a ball | Particles born evenly on a shape | Chapter 54, section 2 |
| A burst as a crossing of a half-open interval (t0, t1], and its wrap | A shell that fires once, never twice and never missed, whatever the frame rate | Chapter 54, section 3 |
| The area under the "still alive" line before the longest life, a trapezoid, times the rate | How full a prewarm leaves the pool | Chapter 54, section 4 |
| Piecewise-linear keys, and texel centres: life i/255 stored in texel i, read at (life·255 + 0.5)/256 | A curve baked into an image and read by a filtered fetch | Chapter 54, section 5 |
| The premultiplied cover term: a particle of coverage a adds its colour times a, plus its glow, and keeps 1 − a of what is behind it | Smoke that hides what is behind it and fire that only adds light, in one blend | Chapter 55, section 1 |
| A float's ordered bits: flip every bit of a negative float and only the sign bit of a positive one, and the unsigned integers sort in the floats' order | A view depth as a key that sorts as an integer, with the slot as the tie-break | Chapter 55, section 2 |
| The bitonic pairing: in step j of stage k, item i meets partner `i ^ j`, and the pair sorts ascending when `(i & k) == 0` | A sort that is a fixed network, with no data-dependent branching | Chapter 55, section 2 |
| n/4 · log2 n · (log2 n + 1) compare-exchanges, and the number of dispatches the steps make | What sorting the alive list costs, and why it is sized from a bound | Chapter 55, section 2 |
| The flipbook's frame index from a particle's age, and what it must do at the two ends of a life | A frame that does not run off the atlas at either end | Chapter 55, section 5 |
| A turn about a point that you choose | Gusts that turn where they stand when the wind turns | Chapter 56, section 1 |
| A bend that keeps every point at its distance from the foot, and what becomes of a normal | Trees that lean and do not grow longer | Chapter 56, section 2, from Chapter 11, section 13 |
| A largest value, as the sum of three largest values | A margin around plants that move, for culling | Chapter 56, section 4 |
| A Poisson count and the chance it is 0: a random field of discs leaves e^(−n a) of the floor bare | How much ground a field of clumps hides from a low eye | Chapter 58, section 2 |
| A mean put together from three pieces | How much of the grass the cards still draw | Chapter 58, section 3 |
| A sum along a ray, piece by piece | Far grass on ground that is not flat | Chapter 58, section 7, from Chapter 28, section 3 |

### Color, across the whole tutorial

Color is decided in one chapter and paid for in four others. Chapter 3, section 2 shows what the sRGB curve does to numbers; Chapter 8, section 4 has
the plan and its full table. *Linear* is where lighting math is correct, and
*sRGB-encoded* is what the display expects and 8-bit images store: everything
the scene computes stays linear, in an `R16G16B16A16_SFLOAT` target, and the
composite pass encodes to sRGB **exactly once**, at the end.

**Who does the encode, chapter by chapter:**

| Chapter | Swapchain | Encoder | What you see |
| --- | --- | --- | --- |
| 3–6 | `B8G8R8A8_SRGB` | The hardware, on every write | Correct. The clear color and triangle are linear values encoded once. |
| 7 | `B8G8R8A8_SRGB` | The hardware — including on ImGui's bytes, which are already sRGB | ImGui looks pale: its colors are encoded a second time. Expected, and left alone for one chapter. |
| 8 | `B8G8R8A8_UNORM` | The composite pass | Scene correct; ImGui correct, because the UNORM image stores its bytes untouched. The triangle looks as it did in Chapter 6 — the check that the switch worked. |
| 16 | `B8G8R8A8_UNORM` | The composite pass, now with exposure and a tone curve | Physical light values — and later the path tracer's HDR output — compress into range instead of clipping. Defaults reproduce Chapter 8 exactly. |

Chapter 59 adds a curve that returns display values, and undoes that inside the curve, so the table does not change: the
composite still encodes once.

**Why not the alternatives.** Keeping `_SRGB` and correcting ImGui's style
colors makes every color picked from a reference wrong. A UNORM swapchain with
no composite pass means every final shader must remember to encode. A
mutable-format swapchain with both an sRGB and a UNORM view works, but needs an
extension to solve what the offscreen target already solves.

**The three rules that follow from it** (Chapter 8, section 4):

1. Everything entering the scene arrives linear: color textures are `_SRGB`,
   data textures `UNORM` or `SFLOAT`. An `_SRGB` image's alpha stays linear,
   so a number can travel there (Chapter 38 keeps a photograph's height in it).
2. What ImGui shows stays in sRGB bytes: images shown only through
   `ImGui::Image` are `UNORM`, and `ColorEdit` colors are converted before the
   scene uses them.
3. Only the composite pass encodes. On an `_SRGB` swapchain its `encodeSrgb`
   specialization constant turns that encode off.

### Memory, across the whole tutorial

Ask when a thing ends. The answer says how to manage its memory, on the CPU as well as on the GPU. A `Memory:` note
marks most of these places in its chapter.

| It ends | So use | Where the guide does it |
| --- | --- | --- |
| With the frame | An **arena**: take piece after piece, give everything back at once | The command pool, reset after the slot's fence (Chapter 4, section 1). The instance buffer (Chapter 19, section 5). The blades that the GPU appends (Chapter 26, section 4) |
| With the scene or the demo | An arena that lives longer | Descriptor pools (Chapter 8, section 6; Chapter 15, section 7; one that lasts as long as a window size, Chapter 61, section 3). One vertex buffer for all meshes (Chapter 19, section 4) |
| One by one, all of one size | A **pool**: equal pieces, and a list of the free ones | The places of nodes and meshes (Chapter 63, sections 3 and 5). The particles' dead list (Chapter 21, section 2) |
| One by one, of any size | A **heap** | VMA for GPU memory (Chapter 8, section 7). `new`, and with it every `std::vector`, on the CPU |
| When the GPU has finished with it | Any of them, but wait first | For one frame's buffers, the slot's fence (Chapter 4, section 2; Chapter 10, section 7). For one thing at a time, the deletion queue (Chapter 63, section 6). For everything at once, `vkDeviceWaitIdle`, before a resize, another file or another size of the clouds' cube (Chapter 3, section 7; Chapter 14, section 10; Chapter 62, section 3) |
| When nobody can reach it any more | A **garbage collector** | Only inside Lua, for what the scripts keep. Lua asks one function of ours for every byte, and that one counts, and says no above a ceiling (Chapter 64, section 6). How many bytes are really still held, you see only right after it has run (Chapter 66, section 4) |

**What you will not find.** The finished program has no arena of its own on the CPU, and does not miss one: a list that
every frame fills is a member and keeps its storage (Chapter 16, section 4). And nothing is shared: every object has
[one owner](#what-owns-what), so `std::shared_ptr` has nothing to do.

### Cameras, geometry, and scenes, across the tutorial

Like color, these are decided once and then used by every chapter from 10 on.
Each row names the chapter that teaches it; this table is only the summary.

**Conventions.**

| Thing | Convention | Taught in |
| --- | --- | --- |
| World space | Right-handed, +Y up, one unit is one metre | 10. A USD stage that is Z-up or in centimetres is converted once, at import (14). |
| View space | The camera sits at the origin looking down −Z, +Y up — what `glm::lookAt` builds | 10 |
| Clip space | Vulkan's: +Y points down, depth runs `[0, 1]`. The projection matrix negates `[1][1]`, and `GLM_FORCE_DEPTH_ZERO_TO_ONE` (premake) gives `[0, 1]`. Nothing else flips Y — not the viewport, not the shaders | 10 (6 previewed it) |
| Depth | `D32_SFLOAT`, cleared to `1.0`, compared with `LESS`. Reverse-Z is explained as an aside (10) and used inside one demo only, Chapter 35's `Horizon`, which teaches it as sky first, depth cleared to 0 mid-pass, then `GREATER`; from step 2 of Renderer convergence (after 39) the pass begins cleared to 0, the sky compares `GREATER_OR_EQUAL`, and there is no mid-pass clear. Shadow maps stay conventional. The engine and every other demo keep this row | 10, 35, Renderer convergence |
| Winding | Meshes are counter-clockwise seen from the front, as in USD, glTF, and OpenGL. The projection's Y flip keeps the picture upright, so they are counter-clockwise on screen too: `frontFace = COUNTER_CLOCKWISE`, `cullMode = BACK`. The triangle from Chapter 6 stays `CLOCKWISE`, because its positions are written straight into Vulkan's Y-down clip space with no projection | 11 |
| Indices | `uint32_t` | 11 |
| The sun's direction | The way sunlight *travels*, from the sun toward the scene (`sunDirection`); code that needs the opposite names it `toSun` | 11, 16 |
| The wind | Where it *blows toward*, in degrees turning from −Z toward +X, which is the unit vector (sin a, −cos a) in world x and z; its mean speed in metres per second; gust strength from 0 to 1; gust size in metres. A demo owns one `WorldWind` and writes it into `FrameData` once a frame; all zero is calm. The owner refuses a gust size under `WorldWind::MIN_GUST_SIZE` (0.5 m), and every reader treats a smaller one, such as calm's 0, as no gusts and never divides by it. The gust offset is the sum of every frame's travel, and the direction turns toward the one it is given at a turn rate, the short way round; the owner refuses an angle past a full turn either way. From Chapter 56 the owner also holds the thirteen front settings (`WindFronts`) and publishes them, with the plants' response (`PlantWind`), in the same block. The sea's spectrum keeps a wind of its own, and so do the clouds except on Horizon, where they drift on the world wind aloft | 27 (section 2), 42 (sections 1 and 2), 56 (sections 1, 2 and 7) |
| Plant space | A plant file stands at the origin, y = 0 is the ground, its stem leaves along +Y; its height is LOD0's top; every card's `uv.y` is 1 at its base; leaf normals are crown normals; subsets come in the same order at every level, `<Plant>Bark` first where it has one (the fern has none), then `<Plant>Leaf`, `<Plant>Head` or `<Plant>Far` | 39 (section 2) |

**Where the code lives.**

| Module | Namespace | Holds |
| --- | --- | --- |
| `Source/PillowFort/Scene/` | `pf::scene` | CPU-side and Vulkan-free: `Transform`, `Camera`, the fly and orbit controllers (10); `Vertex` and `MeshData` (11); `Scene` and its nodes (12), which can end, and handles for whoever keeps one (63); materials (15) and lights (16) as plain data; normal maps out of heights (15) |
| `Source/PillowFort/VulkanGraphics/` | `pf::vulkan_graphics` | The GPU side of the same things: the per-frame buffer (10), mesh upload (11), material descriptor sets (15); the queue for what has ended and may still be read (63); and the CPU owners of what that buffer carries for the whole frame, such as the world wind (42) |
| `Source/PillowFort/UsdImport/` | `pf::usd_import` | The only code that includes a TinyUSDZ header (13, 14; `ImportGrayImage16`, a 16-bit grayscale PNG, Chapter 36, section 8; `ImportRgbaImage8`, an 8- or 16-bit PNG as four 8-bit channels, Chapter 38, section 2) |
| `Source/PillowFort/Scripting/` | `pf::scripting` | The only code that includes a Lua header. `ScriptHost` knows which node has which script, calls them, and says what a script can call (64). The program can offer it more functions, and it never learns what they are about (65). It lets a script say its last word, and can be emptied (66). It knows `pf::scene`, and nothing of Vulkan |
| `Source/PillowFort/Demos/<Name>/`, `Shaders/<Name>/` | per demo | Anything one demo needs and the next would not |

**Names.** Member functions are PascalCase (`Camera::Projection`) in
`VulkanInstance` (2) and in every class from Chapter 9 on (`Demo`,
`SceneRenderer`, `Sky`, ...): the engine's house style. The other classes of
Chapters 2–7 — `InitializationResult` and `GlfwWindow` (2),
`VulkanSwapchain` (3), `VulkanRenderer` (4), and `ImGuiDebugPanels` (7) —
keep lowercase names, like the older `Log`, including what later chapters add
to them (`renderer.setSampleCount`, 18), until they are converted as a whole. Free functions are camelCase (`createBuffer`,
`uploadMesh`, `computeBounds`), except UsdImport's four entry points,
`ImportUsdFile`, `LogUsdPrimTree`, `ImportGrayImage16` and `ImportRgbaImage8`.

**The vertex**, fixed in Chapter 11 so that every later chapter can rely on it:

```cpp
// Source/PillowFort/Scene/MeshData.h
struct Vertex
{
    glm::vec3 position;   // offset  0
    glm::vec3 normal;     // offset 12
    glm::vec2 uv;         // offset 24
    glm::vec4 tangent;    // offset 32: xyz tangent, w = bitangent sign (Chapter 15)
};
static_assert(sizeof(Vertex) == 48);
```

The tangent is there from the start, unused until Chapter 15, so that normal
mapping does not change the vertex format, every pipeline's vertex input, and
the importer at once.

**Descriptor sets.** Chapter 8, section 6 introduced the idea of grouping by how
often things change. From Chapter 10 on it is concrete:

| Set | Bound | Contents | From |
| --- | --- | --- | --- |
| 0 | once per frame | everything every draw in the frame shares; its bindings are listed below | 10, grown by 11, 15, 16, 17, 19, 22, 24, 60, 62, Renderer convergence (after 39), 51, 42 and 56 |
| 1 | per material | binding 0: material parameters; bindings 1 and up: its textures (in Horizon, set 1 is the island: see Horizon's own layouts) | 15 |
| the sky (23) | its own layout | set 0, binding 0: the sky cube (`samplerCube`); push constants: `SkyDrawParameters`. Draw it last in a scope, or rebind your sets after it (Horizon, Chapter 35, section 7, draws it first under reversed depth) | 23 |
| push constants | per draw | the model matrix (and later a material or instance index) | 11 |
| set 0, binding 2 | per instance | transforms indexed by `gl_InstanceIndex`, one buffer per frame in flight, replace the per-draw push constant. Compute-generated instances (21 onward) use their own buffers and layouts. In Horizon from 56 the bending stages read two `w` lanes of the instance's normal-matrix columns, the plant's lean (byte 76) and its wind height (byte 92); a compute pass writes the first, and byte 108 stays free | 19, 56 |
| the fog's cells (60) | its own layout | set 0, one for both of its compute passes: bindings 0, 1, 3 and 4 as in set 0 above (the camera, the lights, the shadows), in the finished reference also 13 (the atmosphere's transmittance, 51), 16 the fog's settings, 18 the lit cells (storage), 19 the sum (storage), 20 the cells as last frame lit them (`sampler3D`), 21 the map of the clouds' shade, as in set 0 (62) | 60, 62 |
| the exposure meter (59) | its own layout | set 0, one for both of its compute passes: binding 0 the finished scene (`sampler2D`), 1 the bars and the exposure (storage); push constants: `ExposureMeterParameters`, 16 bytes, for the second pass. The composite binds the same set as its set 1, on every frame, and reads binding 1 | 59 |

**Horizon's own layouts (35–58).** These are layouts only that demo uses.
In each, set 0 is `SceneRenderer`'s, as listed above.

| Set | Bound | Contents | From |
| --- | --- | --- | --- |
| the Horizon flat pipeline (35) | its own layout | set 0 from `SceneRenderer` (bindings 0 and 2; from 37 also 3, 4, 10 and 11); push constants: `FlatDraw`, 16 bytes, 48 from 37 | 35, 37 |
| the terrain (36, 38) | its own layout | set 0 from `SceneRenderer` (binding 0; bindings 3 and 4, the shadows, from 37; and 10 and 11 for the sky's light); set 1, the island (Chapter 38, section 2): binding 0 the heightmap (`sampler2D`, `R16_UNORM`, every mip level), 1 the material map (`sampler2DArray`, two layers, `R8G8B8A8_UNORM`), 2 the photographs' colours with their heights in alpha (`sampler2DArray`, six layers, `R8G8B8A8_SRGB`), 3 their normals (`sampler2DArray`, six layers, `R8G8B8A8_UNORM`), every binding visible to the vertex, fragment and compute stages; the coast adds bindings 4-9, the coastal bed's nodes (4) and its wet history (5), the coastal sea's three cascade maps (6-8) and their parameters (9, a uniform buffer); Chapter 58 adds binding 10, the grass canopy's block (a 976-byte uniform buffer, written once a frame by `vkCmdUpdateBuffer` and read only by the terrain's canopy fragment shader, `TerrainCanopy.frag`); push constants: `TerrainDraw`, 64 bytes; no vertex buffer | 36, 38, 41, 43, 58 |
| the Horizon leaf pipelines (39) | its own layout | set 0 from `SceneRenderer`, as the flat pipeline's; set 1, the island (Chapter 38, section 2), in the layout and never read by a leaf shader; set 2, the run's material: the engine's own set, from `SceneRenderer::MaterialSet`, bound at 2; push constants: `FlatDraw` then `LeafDraw`, 96 bytes, visible to the vertex and the fragment stage from 56 (it was the fragment stage alone) | 39, 56 |
| the understory's generate pass (39) | its own layout | set 0 in the layout, unbound; set 1, the island; set 2, its parameters (uniform), instances and commands (storage); push constants: `TerrainDraw`, 64 bytes; compute only | 39 |
| the impostors (40) | its own layout | set 0 from `SceneRenderer`; set 1, the island; set 2: binding 0 the trees' pictures (`sampler2DArray`), 1 their normals and depths (`sampler2DArray`), 2 their parameters (a uniform buffer, one per frame in flight); push constants: `TerrainDraw`, 64 bytes, for the vertex stage | 40 |
| the trunk lean pass (56) | its own layout | set 0's numbers 0 and 2 only, compute only, as Chapter 22's lighting set reuses set 0's numbers: binding 0 the frame uniform buffer, binding 2 the per-instance storage buffer, which the pass writes; push constants: one `uint`, the slots written this frame, 4 bytes | 56 |

Set 0's bindings, and the chapter that adds each:

- **binding 0:** the frame uniform buffer, `FrameData` — `view`, `projection`,
  `viewProjection`, `cameraPosition`, and time (10); the sun and the ambient
  light (11); `brdf` (15); `inverseViewProjection` (22); `ambientMode` (24);
  `haze` and `hazeSky`
  ([Renderer convergence](Tutorial/RendererConvergence.md#shared-distance-haze),
  after 39), then the opt-in atmosphere parameters (51), then the world
  wind, `windDirection` and `windGust` (42), and its fronts and the plants' response, `windFronts` and `plantWind` (56),
  and last the air near the eye, `air` (the finished program only). The appendix shows it whole.
- **binding 1:** the light storage buffer (16).
- **binding 2:** the per-instance storage buffer (19); in Horizon from 56 the lean pass also writes it (see above).
- **bindings 3 and 4:** the shadow cascades' uniform buffer and the cascaded
  shadow map, a `sampler2DArrayShadow` (17). The uniform buffer also says whether the
  clouds cast a shade, and where to look for it (62).
- **bindings 10-12:** the sky's light — the diffuse cube and the specular cube
  (`samplerCube`), and the split-sum table (`sampler2D`) (24).
- **bindings 13-15:** the atmosphere's solar transmittance, aerial scattered
  radiance and aerial optical depth (51), borrowed from `Sky`'s atmosphere
  owner. Aerial radiance uses filtered RGBA16F; optical depth uses RGBA32F
  with eight explicit texel fetches and seven vector mixes. Valid neutral
  images are supplied even when physical mode is off.
- **bindings 16 and 17:** the fog's settings (`FogData`, a uniform buffer, read in
  the vertex stage too) and its block of cells (`sampler3D`) (60).
  `SceneRenderer` fills both with "no fog" by itself, so a demo without fog
  writes nothing. Chapter 22's lighting set holds them under the same numbers.
- **binding 21:** the map of the clouds' shade (62), a `sampler2D` that repeats every 40 km,
  borrowed from `Sky`. Until a demo hands it over, `SceneRenderer` puts a white texel there.
  Chapter 22's lighting set holds it under the same number.
- **bindings 5-9** stay free: Chapter 22's lighting set reuses set 0's numbers
  and puts its own images there.

Chapter 50 additionally uses binding 20 in `DeferredShading`'s own lighting
set for screen AO. That is a different layout from the shared scene frame
set; the number does not add AO to every forward pipeline.

The frame block's C++ and GLSL twins live in `Shaders/Include/SharedShaderTypes.h`,
the shared header Chapter 8, section 8 sets up. Compute passes (20 onward) use
their own layouts; nothing above constrains them.

**Who owns what in a frame.** The appendix draws all of it; these are the rules.

- **The engine owns the window-sized images.** `VulkanRenderer` owns the scene
  color target (8), the single-sample scene depth (10, created with `SAMPLED`
  usage so later chapters can read it), and from Chapter 18 the multisampled
  color and depth that resolve into those two. It creates and rebuilds them.
- **When only the extent changes**, it calls the demo's `Resize` with the new
  size and handles, so the demo can rebuild its own window-sized images and
  rewrite descriptors.
- **When a format or the sample count changes** (Chapter 18's picker), it
  re-runs the demo: `Teardown`, then `Setup` with the new formats, exactly like
  switching demos — so pipelines are only ever built in `Setup`. That works
  because `Teardown` releases GPU objects only: a demo's CPU-side state —
  slider values, an imported `pf::scene::Scene`, inspector edits, the camera —
  lives in the demo object and survives.
- **The scene part of the frame belongs to the demo**, exactly as Chapter 8, section 4's contract says: the demo receives the scene target and hands it
  back in `SHADER_READ_ONLY_OPTIMAL` with its writes visible to the fragment
  shader, and everything in between is its business — compute dispatches,
  shadow passes, a rasterized pass, more drawing after it. A rasterizing demo
  opens its pass through an engine helper that sets up the color, depth, and
  (from Chapter 18) multisample-resolve attachments, so the resolve logic
  exists once; a compute demo such as the path tracer never calls it. The
  demo's `Record` is told which frame in flight it is recording, and runs after
  that slot's fence has been waited on.
- **Drawing a `pf::scene::Scene` is a reusable class** in `VulkanGraphics` — it
  owns set 0's layout and per-frame buffers, the mesh pipelines, and the
  recording of a draw list — introduced in Chapter 11 and grown by 15–19 and 22
  (materials, lights, shadows, sample count, instancing, and the deferred path,
  whose G-buffer it rebuilds when the demo's `Resize` passes the new targets
  on). A demo that shows a scene owns one. So does a demo with its own
  pipelines that also draws scene objects, and it binds the renderer's set 0
  into those pipelines: the grass draws its stones and shadows through it, the
  sea its rock and boat with the shared materials, lighting and shadows, and
  Horizon's plates, terrain, plants and impostors all share that set 0.
  Cubes, the particles and the ocean need only the camera, so they own
  Chapter 10's camera-only `FrameBindings` instead (the appendix's "Patterns
  already converged").

**The scene graph**, Chapter 12, in a few sentences. `Scene` owns a vector of
nodes and arrays of meshes, cameras, materials, and lights; nodes refer to
their parent, children, and components by index, never by pointer. Whoever keeps
a node longer than a frame, and is not told when it ends, keeps a handle: the
index and a count (63). Which scripts a node has stands beside the scene, in
`ScriptHost`, and a script, too, gets handles only (64). The values of a game stand
beside it, too: how many lives a box has left is a list in the demo (65). World
transforms are recomputed top-down once per frame, only below nodes whose local
transform changed. The renderer never walks the tree: each frame the scene
produces a flat list of draws — mesh, material, world matrix — and that list is
all the GPU side sees. The active camera is just a node index, and a controller
moves a camera by writing that node's local transform.

Chapter 10 comes before the scene graph, so its camera owns its own `Transform`.
Chapter 12 moves that transform onto a node, and says so in a **Jump** box.

### Dependencies the SDK already gives you

ROADMAP's Guardrail 5 — add a dependency only when it removes work that is not
part of the goal — decides these. What tips the balance is that **all three
ship with the Vulkan SDK**, at `%VULKAN_SDK%\Include\{glm,vma,Volk}`, as
optional components of its Windows installer: GLM and VMA are needed here, so
select them when you install (Chapter 1, section 1 says how to check).
Adopting one is then an `includedirs` line, not a submodule, a build-system
change, or a license question.

| Dependency | Recommendation | Reasoning |
| --- | --- | --- |
| **GLM** | Already in (the `Camera` module uses it) | `GLM_FORCE_DEPTH_ZERO_TO_ONE` encodes Vulkan's `[0, 1]` depth convention, which you would otherwise rediscover painfully. Define it once in `premake5.lua` (Chapter 1's workspace does), never per file — Chapter 6, section 2 says why. It does not handle the Y flip; Chapter 10, section 2 does. Current GLM uses radians unconditionally, so `GLM_FORCE_RADIANS` is no longer needed. |
| **VMA** | Read a hand-rolled allocation once, then switch, both in Chapter 8 | Seeing memory allocated by hand exactly once is genuinely instructive: heaps, memory types, alignment, and mapping. Doing it for the dozens of buffers and textures a scene needs is not, because at that point you are writing a suballocator, which is not a Vulkan learning goal. |
| **Volk** | Skip; reconsider for Chapter 33 route C | You link `vulkan-1.lib` directly and target one platform. Volk buys loader-bypass dispatch and extension-function loading you do not need; route B loads its five ray tracing functions by hand, and Chapter 43's shoreline its two conditional-rendering ones. |

One place the roadmap's defaults are worth bending once the demos start:
**FIFO present mode** is right for the foundation and mildly annoying once you
have ImGui sliders, because it adds latency to every drag. Chapter 3 makes the
present mode a setting — from the command line at startup, from a Chapter 7
picker at runtime — because which modes exist depends on the GPU. The same goes
for the GPU itself on a machine with two (Chapter 2, section 5).

### Repository conventions this tutorial follows

Per [ROADMAP.md](../ROADMAP.md):

```text
VulkanGraphics
  path:      Source/PillowFort/VulkanGraphics
  namespace: pf::vulkan_graphics
  include:   PillowFort/VulkanGraphics/VulkanInstance.h
```

- Backend-specific types carry their backend: `VulkanInstance` (which also
  owns the device),
  `GlfwWindow`, `ImGuiDebugPanels`.
- Constructors do not perform fallible GPU work. Initialization returns a
  descriptive result type.
- Assertions are for programmer mistakes. Unsupported hardware and missing files
  are reported, not asserted.
- Exceptions do not cross module boundaries.

Code in this tutorial follows that style: initialization functions return a
result, and each chapter names its module up front. Where a snippet is not a
whole function, the section says which function it belongs to. From Chapter 15 to
Chapter 38, many chapters have a section "What you are actually writing", which says
first what classes there will be, as a map of what is to come.

---

## Appendix: The engine you built

A reader's map for the end of the book, or for any time you lose track of where
something lives: what owns what, what one 3D frame does in order, the frame
block whole, and one list of everything the chapters name and do not build.
Nothing here is new; each line names the chapter that built it. A line marked
*convergence* names [Renderer convergence](Tutorial/RendererConvergence.md),
the page after Chapter 39 where code the demos had repeated became shared
before Chapter 40: one owner for mesh geometry, an explicit depth convention,
shadow-cascade visibility separate from the camera's, and, in its optional
step 4, one FFT owner, `OceanFft`, for the ocean and the sea.

### What owns what

`SandboxGame`'s `main` constructs everything, in order, and owns all of it. No
object finds another through a global; each is handed what it uses.

```text
main (SandboxGame/Main.cpp)
├── GlfwWindow                          02   the window and its event queue
├── VulkanRenderer                      04   the frame
│   ├── VulkanInstance                  02   instance, debug messenger, surface, device, queue
│   ├── VulkanSwapchain                 03   images, views, a renderFinished semaphore per image
│   ├── FrameResources × 2              04   per frame in flight: command pool and buffer, fence, imageAvailable
│   ├── pipeline cache                  06   saved to disk at shutdown
│   ├── VulkanContext                   08   borrowed handles, the VMA allocator, an immediate-submit pool
│   ├── DeletionQueue                   63   what has ended, but frames in flight may still read; VulkanContext points at it
│   ├── scene color, RGBA16F            08 ┐
│   ├── scene depth, D32, sampled       10 ├ window-sized, rebuilt on resize, lent to the demo as SceneTargets
│   ├── multisampled color and depth    18 ┘
│   ├── composite pass                  08   samples the scene color into the swapchain image
│   ├── ToneMappingSettings             16   exposure and curve, read by the composite pass; main draws the panel
│   ├── ExposureMeter                   59   optional: the scene's brightness counted, one exposure value kept on the GPU
│   ├── Bloom and grading               61   and 49: resolved HDR pyramid before the composite, neutral-default RGB gain/saturation
│   ├── final-output readback           49   requested copy of actual pre-UI swapchain pixels
│   ├── SkySettings (+ CloudSettings)   23   handed to the demo in RecordContext; main draws the panel (28 adds the clouds')
│   ├── ImGuiDebugPanels                07   the backend, the frame panel, the present-mode, demo, and MSAA pickers
│   └── the active Demo, borrowed       09
└── every Demo, one push_back each      09   switched by the picker; only the active one is set up
```

Each demo is a folder under `Demos/` and owns its GPU objects from `Setup` to
`Teardown`. What each one owns, besides its own pipelines:

```text
Triangle, Gradient    09      a pipeline and its push constants (the triangle's moved here from VulkanRenderer)
Cubes                 10      FrameBindings (camera-only set 0), Sky
Meshes                11      SceneRenderer, Sky
Scene graph           12      SceneRenderer, Sky, a pf::scene::Scene and its panels; rocks, each with a mesh of its own (63);
                              ScriptHost (64): Lua, the texts in Assets/Scripts, and which node has which. Two of them turn planet and moon;
                              how many lives each box has left, and three meshes that show it (65); one node, Level, on which all hangs that
                              ends when the level begins again (66)
USD viewer            14-24   SceneRenderer, Sky, a Scene imported by UsdImport, light glows (22), its own timestamps (22)
Life                  20      two cell images, ping-ponged; a statistics buffer and its readback
Particles             21      FrameBindings, Sky, the particle pool and lists, its own timestamps; optional sampled-depth soft intersections;
                              WindSources (52), ParticleRamp (54), ParticleSort and ParticleAtlas (55)
Grass                 25-27   SceneRenderer, a Scene of stone and ball nodes, Sky, blade and counter buffers, a depth pyramid (26), GpuTimestamps (26),
                              a WorldWind (42)
Ocean                 29      FrameBindings, FFT images, a sky gradient of its own
Sea                   30-32   SceneRenderer (materials, lighting and shadows), Sky, three FFT cascades, GpuTimestamps,
                              SeaObjects: retained imported Scene assets, GPU boat pose, the probe set, spray requests, SprayParticles
Path tracer           33      the accumulation image; route B's MeshScene: buffers, BLAS, TLAS
Horizon               35-43/48/58 SceneRenderer (set 0, the batches of its plates and props, shadows), Sky, a flat pipeline of its own, reversed depth inside this one demo;
                              Terrain (36, 38): clipmap rings over an R16 heightmap with its mips, and GroundMaterials (38): the material map and six pictures of ground, in the island's set 1;
                              Props (37): a scene graph of its own, LOD0-LOD2 by height on screen, a pool of near trees; GpuTimestamps;
                              TreeSpecies.h (40): the table of the trees, which the pool, the pictures, the wind and the bark ask;
                              Plants (39): the leaf pipelines (a run's material at set 2, instance-rate attributes for the understory); Understory, a compute pass that plants and counts (section 9), drawn indirectly (section 10), borrowing shared mesh geometry;
                              Impostors (40): cached multi-view surface data, persistent chunked forest cells, shared near/far ownership, independent geometry shadow proxies;
                              LeafLight.h (40): what comes through a leaf, one text for the leaf shaders, the impostors and a test;
                              CrownGaps.h (40): which picture, which mip level and which samples a far tree takes, one text for the impostors and a test;
                              WorldWind (42): the demo's one wind, which the coast's grass and (from 56) Horizon's plants read through FrameData;
                              the grass canopy (58): the clump capture read back and folded (GrassCanopyTable), a block at the island's binding 10, TerrainCanopy.frag
Graphics tests        49      a pipeline that draws pictures with known values
```

The engine classes those demos compose, in `VulkanGraphics`:

```text
FrameBindings           10      camera-only set 0 and its per-frame uniform buffers
FrameData.h             10, 22  CPU camera/matrix preparation, with the projection supplied explicitly by each demo; applyWorldWind (42); applyAtmosphereSettings (51); applyFrameAir, the air near the eye (the finished Horizon only)
SceneRenderer           11-24   rich set 0, and a Scene's draw list, drawn
├── set 0               10      FrameData (10), lights (16), instances (19), shadow data and map (17), sky light (24), the air (51), the fog (60), the clouds' shade (62); from 39, FrameSetBindings(), the bindings its layout was made from
├── geometry            11, 19  every mesh in one vertex buffer and one index buffer; from 63, PutMesh and RemoveMesh, for meshes that come and go
├── materials           15, 39  set 1 per material, textures, sixteen samplers, a white texture; from 31, MaterialSetLayout() and MaterialSet(material), read-only, so a demo's pipeline binds a material's set at a number of its own, and MaterialSetBindings(), the bindings its layout was made from. Horizon counts the samplers its leaf pipelines ask of one stage from FrameSetBindings(), MaterialSetBindings() and Terrain's IslandSetBindings()
├── mesh pipelines      11, 15  one per shading mode, opaque and cutout; a sample count from 18
├── batches             19      instancing and multi-draw indirect
├── ShadowMaps          17      the sun's cascades in one layered depth image; from 62, WriteCloudShade puts the clouds' part into its uniform buffer
├── Fog                 60      optional: the fog's settings in one uniform buffer a slot, and its draw behind every surface
├── FogCells            60      optional: the block of air, lit and added up in two compute passes; made only for a demo that asks
└── DeferredShading     22, 50  the G-buffer and tiled lighting; opt-in spatial AO before diffuse ambient evaluation

Sky                     23      owned by each demo that shows one: Update before the scene pass, Draw inside it
├── the sky cube        23      baked by compute only when its inputs change
├── ImageBasedLighting  24      diffuse cube, specular cube, split-sum table: set 0's bindings 10-12
├── Atmosphere          51      physical sky/transport LUTs, with separate lighting and observer update domains
└── Clouds              28, 62  noise images, a weather map, a march into a cloud cube every frame; from 62, a cube of either size, and one map of the sunlight that gets through

GpuTimestamps           24      used by ImageBasedLighting, Clouds, grass, sea, Horizon and its coast, AO, atmosphere, the fog's cells and renderer bloom boundaries
WorldWind               42      CPU only: one demo's wind, its settings checked, its state written into FrameData once a frame
OceanFft                convergence  step 4, optional: one inverse-FFT resource owner and stage scheduler for Ocean's field and Sea's independent cascades
DeclaredFrame           57      the barriers of Life and of the particles, worked out from what each pass reads and writes

VulkanResources         08, 20  free functions: buffers and uploads (08); createStorageImage and
                                createDescriptorSets (20), which every demo from 20 on uses; memoryInUse (63), what VMA has given out
VulkanBarriers          04-20   transitionImage (04), memoryBarrier (19), computeToComputeBarrier (20)
```

Beside them, `pf::scene` holds everything Vulkan never sees — `Transform`,
`Camera` and its controllers (10), `MeshData` and the mesh generators (11),
`Scene` (12), materials (15), and lights (16) — `pf::usd_import` fills a
`Scene` from a USD file (13–14), and `pf::scripting` lets texts in Lua move its
nodes (64).

### One 3D frame, in order

From the top of the main loop to the present, with every pass the late
chapters add. No demo runs all of it — the USD viewer, the grass, and the sea
each run a different subset — but every demo keeps this order, except that
demos order steps 7–9 differently. Those steps are free to move only where one
does not read another: Chapter 41's coast draws its generated blades into the
shadow cascades, so its compute (7) must come before its shadows (8). One demo
reorders step 10 itself: in your program Horizon draws its sky first, under reversed depth.
Chapter 35 (sections 6 and 7) does that with a clear of depth to 0 mid-pass;
from step 2 of Renderer convergence the pass begins cleared to 0 and the sky compares
`GREATER_OR_EQUAL`. The finished Horizon draws its sky last, as the other demos do. It begins with
what stands near, and then come the ground and the far trees.
The list below stops at Chapter 32's passes, apart from the optional ones of 49, 55 and 59 to 62; Horizon adds
more to steps 7 and 11: the understory's planting (39), the coastal grass
(41), the shoreline solver (43) and the lean of the trunks (56) in compute, and, at the coast, a second
scope after the opaque scene, in which the water reads a copy of the opaque
color and depth (Chapter 43, section 6).

Five side branches put their work into this order, too. Chapter 51 makes its
tables of the air before the sky is baked. Where a surface works out its haze,
it reads from them what the air in front of it takes away, and what it adds.
(The finished Horizon does so from about 240 m on. Nearer, what the air takes
is a number in `FrameData`.)
Chapter 50 needs the deferred path and one sample for each pixel. Between the
G-buffer pass and the lighting it works out how dark the corners get. Chapter 62 makes a map of
the clouds' shade right before their march, but only when the sun or a setting of the clouds'
shape has changed, and `sunShadow` reads it. The fog's cells (60) read it, too, so there the sky (9) comes
before them. Chapter 61,
and 49 in the finished program, adds its glow after the demo has handed the scene back, and
changes the colors in the composite. If you ask for a picture with `--capture-output`, it is copied
after the composite and before the panels.

```text
On the CPU, in main (07, 09)
 1. poll events; begin the ImGui frame; draw the engine's panels and pickers
 2. switch demo or sample count, if asked (09, 18): Deactivate, Teardown, Setup
 3. demo.Update: events, the camera, the demo's panels; behind the panels, the one place where nodes and meshes end (63).
    The Scene graph demo, between the camera and the tree: look at the script files, run the scripts (64), fly the rocks (63).
    At the end of that one place it begins the next level, if the old one has ended (66). Below it the boxes get their colors (65)

VulkanRenderer::drawFrame (04)
 4. wait for this slot's fence; acquire a swapchain image; destroy what no frame reads any more (63);
    reset the slot's command pool

demo.Record — outside any rendering scope first (09)
 5. read back what this slot copied and timed last time; reset its queries         Chapter 20, section 9, Chapter 21, section 8
 6. write this slot's FrameData, lights, and instances into mapped buffers        10, 16, 19
 7. compute that feeds the frame: particles emit and simulate (21) and are sorted (55), blades generated and culled (26),
    FFTs, foam, probes, spray requests, and the boat (29-32)
 8. shadows: one depth pass per cascade (17); then, with fog on, its cells: light them, add them up (60)
 9. Sky::Update: bake the cube if its inputs changed (23), filter its light if it was baked (24),
    make the map of the clouds' shade if it is out of date (62), march the clouds (28).
    Then write where the shade lies in this frame, for sunShadow (62)
10. the opaque scene, one of two ways (with fog on, each surface fogs itself, and one more draw
    after the sky fogs the pixels no surface covers) (60):
      forward   beginScenePass → mesh draws → Sky::Draw, the sky then the clouds → endScenePass,
                which resolves MSAA (18)
      deferred  G-buffer pass → tiled lighting in compute → Sky::DrawInOwnPass (22, 23; 1x only)
11. second scopes over the finished scene: particles (21), light glows (22), spray (31); then, when
    ticked, the viewer's row of G-buffer views (22)
12. hand the scene target back, written and in SHADER_READ_ONLY_OPTIMAL           Chapter 8, section 4, 09
13. the grass only: reduce this frame's depth into the pyramid next frame tests   Chapter 26, section 9

VulkanRenderer::recordFrame, the engine's part (05, 08)
    optional bloom on the resolved HDR scene                                     61, 49
    optional exposure meter: clear, count, decide, copy for the panel            59
14. the swapchain image: UNDEFINED → COLOR_ATTACHMENT_OPTIMAL, after the acquire
15. composite: bloom combine → exposure/gain/saturation → metered exposure →
    tone curve → encode → dither                                                   08, 16, 49, 59, 61
16. ImGui on top                                                                   07
17. → PRESENT_SRC_KHR

drawFrame again
18. after recording succeeds, reset the slot's fence and submit: wait on imageAvailable at
    COLOR_ATTACHMENT_OUTPUT; signal the image's renderFinished and the slot's fence
19. present; recreate the swapchain if it is out of date or the window was resized   Chapter 3, section 7
```

Chapters 4–10 establish `InitializationResult` returns for frame recording
and required mapped-buffer writes. Later chapters extend that same contract,
because an upload can fail after recording has begun. A
failed frame, light, instance, shadow, grass or understory upload reaches
`drawFrame` before anything is submitted, and the slot's fence is reset only
when a submission will follow (step 18), so a failed frame never leaves the
fence waiting for work that was never sent.
[Step 3 of Renderer convergence](Tutorial/RendererConvergence.md#ch39-convergence-fallible-frame)
lets a frame fail on purpose, makes it say why, and asks which failures a frame
may survive. It does not give every Vulkan return value in the program a way back.

### `FrameData`, whole

Set 0, binding 0, written by every 3D demo once per frame. It grew in several
chapters under one rule — append at the end, never move a field — so no
chapter shows its final form. This is it, from
`Shaders/Include/SharedShaderTypes.h`:

```cpp
/* Chapter 56 section 1: where the wind's gust and ripple fronts are. Chapter 53 kept these thirteen numbers in the
   grass's own settings; the world wind publishes them now, so a tree reads the same fronts a blade does. FrameData
   holds one. std140: sixteen floats are 64 bytes in a block and in C++ alike. All zero is calm. */
struct WindFronts
{
    /* Gusts: where the big fronts are */
    float frontSpeed;        /*   0  how fast fronts travel, as a multiple of the wind speed */
    float gustSpacing;       /*   4  metres between gust fronts along the wind, before jitter */
    float gustJitter;        /*   8  how far a gust front moves off its slot, in spacings */
    float gustCrestLength;   /*  12  metres per cell of the noise that shapes a front along its crest */
    float gustCrestBend;     /*  16  how far a gust crest bends, in spacings */
    float gustOccupancy;     /*  20  share of a gust crest that carries a gust */
    float gustLengthMin;     /*  24  metres: the shortest push along the wind */
    float gustLengthMax;     /*  28  metres: the longest push, never shorter than the shortest */
    float frontSizeFloor;    /*  32  smallest size the size noise leaves an occupied front, both layers */
    /* Ripples: the small layer, so nothing is still */
    float rippleSpacing;     /*  36  metres between ripple fronts */
    float rippleJitter;      /*  40  how far a ripple front moves off its slot, in spacings */
    float rippleOccupancy;   /*  44  share of a ripple crest that carries a ripple */
    float rippleBaseline;    /*  48  share of its full size every ripple front keeps, even off its occupied stretch */
    float travelCorrectionX; /*  52  correction to the fronts' travel, in metres of travel: their frame moves by frontSpeed times it (Chapter 56 section 1); only the fronts read it, the wind's offset is untouched */
    float travelCorrectionY; /*  56 */
    float padding2;          /*  60  keeps the size a multiple of 16 */
};

/* Chapter 56 section 2: how the plants answer the fronts: the response of every plant in a frame, the same for all of them
   (a tree's own numbers come from where it stands). All zero is rigid. std140: eight floats, 32 bytes. */
struct PlantWind
{
    float trunkFrequency;   /*   0  Hz: the trunk's own spring, before each plant's spread */
    float trunkDamping;     /*   4  the trunk's damping ratio */
    float steadyLean;       /*   8  fraction of its height at full drag (half of it at the 9 m/s knee) */
    float gustLean;         /*  12  fraction of its height per unit of drag rise, before the plant's gain and the spring's overshoot; the soft stop caps the lean at 0.3 */
    float rippleWeight;     /*  16  how much of the ripple layer the trunk answers, against the gust layer's 1 */
    float branchMetres;     /*  20  section 3: how far a crown's outer branches sway, metres */
    float flutterMetres;    /*  24  section 3: how far a leaf card's tip shivers, metres */
    float spare;            /*  28  free */
};

/* The physical air of Chapter 51, as far as it is the same for every pixel of a frame. The CPU works it out once
   (applyFrameAir in FrameData.h), so that a near pixel makes one read, of the air's light, in place of three. All zero: every
   pixel asks the tables. */
struct FrameAir
{
    vec4 taken;         /*  0  rgb: the optical depth of one metre of air; w: metres up to which a pixel may go by it, 0 for never */
    vec4 sunCurve[3];   /* 16  rgb: what the air leaves of the sun at h kilometres above the sea, [0] + h * ([1] + h * [2]);
                               w: of [0], metres above the sea up to which the curve holds, 0 for never;
                               of [1], where the distance taken.w lies in the volume of the air's light, 0 to 1; of [2], unused */
};

/* Chapter 10: everything that is the same for every draw in a frame. Set 0,
   binding 0, std140. Append-only: a later chapter adds fields at the END and
   updates the asserts, so no shader written earlier reads the wrong offset. */
struct FrameData
{
    mat4  view;             /*   0  world -> view */
    mat4  projection;       /*  64  view -> clip: Vulkan's, Y down, depth [0, 1] */
    mat4  viewProjection;   /* 128  projection * view, multiplied once here, not per vertex */
    vec4  cameraPosition;   /* 192  xyz world-space eye; w = 1 */
    float time;             /* 208  seconds since startup */
    float deltaTime;        /* 212  seconds since the previous frame */
    float padding0;         /* 216  keeps the size a multiple of 16 */
    float padding1;         /* 220 */
    /* Chapter 11: one directional light and an ambient term. */
    vec4  sunDirection;     /* 224  xyz: the unit direction sunlight TRAVELS, sun to scene; w unused */
    vec4  sunColor;         /* 240  rgb linear: what a white surface facing the sun reflects; w unused */
    vec4  ambientColor;     /* 256  rgb linear: light from everywhere else; w unused */
    /* Chapter 15: which BRDF shades every surface, the same for every pixel. */
    uint  brdf;             /* 272  BRDF_*; 0 is GGX */
    uint  padding2;         /* 276  keeps the size a multiple of 16 */
    uint  padding3;         /* 280 */
    uint  padding4;         /* 284 */
    /* Chapter 22: clip space back to world space, for a pass that knows only a pixel and its depth. */
    mat4  inverseViewProjection;   /* 288  inverse(viewProjection) */
    /* Chapter 24: the ambient light's source, the same for every pixel. */
    uint  ambientMode;      /* 352  AMBIENT_*; 0 is Chapter 16's constant */
    uint  padding5;         /* 356  keeps the size a multiple of 16 */
    uint  padding6;         /* 360 */
    uint  padding7;         /* 364 */
    /* Renderer convergence: shared distance haze, off for every earlier caller by default. */
    vec4  haze;             /* 368  fallback linear RGB; w metres, <= 0 disables haze */
    uint  hazeSky;          /* 384  nonzero: use the sky environment behind the surface */
    uint  padding8;         /* 388 */
    uint  padding9;         /* 392 */
    uint  padding10;        /* 396 */
    vec4  atmosphere;       /* 400: enabled, solar exposure, aerial max metres, observer altitude metres */
    /* Chapter 42: the world wind, written once a frame by the demo's one owner. All zero is calm. */
    vec4  windDirection;    /* 416  xy: unit vector the wind blows along, world xz; zw: gust offset, metres */
    vec4  windGust;         /* 432  x strength 0..1, y gust size metres, z mean speed m/s; w unused */
    /* Chapter 56 section 1: where the wind's fronts are, published by the same owner. All zero is calm. */
    WindFronts windFronts;  /* 448  64 bytes */
    /* Chapter 56 section 2: how the plants answer them. All zero is rigid. */
    PlantWind  plantWind;   /* 512  32 bytes */
    /* The air near the eye, for a demo that asks for it. All zero: none, and the tables answer. */
    FrameAir   air;         /* 544  64 bytes */
};

#ifdef __cplusplus
    static_assert(sizeof(WindFronts) == 64, "WindFronts layout drifted.");
    static_assert(offsetof(WindFronts, gustSpacing) == 4 && offsetof(WindFronts, gustLengthMax) == 28 &&
                  offsetof(WindFronts, frontSizeFloor) == 32 && offsetof(WindFronts, rippleSpacing) == 36 &&
                  offsetof(WindFronts, rippleBaseline) == 48 && offsetof(WindFronts, padding2) == 60,
                  "WindFronts alignment drifted.");
    static_assert(sizeof(PlantWind) == 32, "PlantWind layout drifted.");
    static_assert(offsetof(PlantWind, rippleWeight) == 16 && offsetof(PlantWind, spare) == 28, "PlantWind alignment drifted.");
    static_assert(sizeof(FrameAir) == 64 && offsetof(FrameAir, sunCurve) == 16, "FrameAir layout drifted.");
    static_assert(sizeof(FrameData) == 608, "FrameData layout drifted.");
    static_assert(offsetof(FrameData, cameraPosition) == 192, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, time) == 208, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, sunDirection) == 224, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, brdf) == 272, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, inverseViewProjection) == 288, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, ambientMode) == 352, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, haze) == 368, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, hazeSky) == 384, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, atmosphere) == 400, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, windDirection) == 416, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, windGust) == 432, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, windFronts) == 448, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, plantWind) == 512, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, air) == 544, "FrameData alignment drifted.");
#endif
```

| Fields | Added in | Read by |
| --- | --- | --- |
| `view`, `projection`, `viewProjection`, `cameraPosition` | 10 | Every 3D vertex shader, and the shading that needs the eye |
| `time` | 10 | From Chapter 56 the vertex stages of Horizon's plants and of their shadows. No other shader: the passes that animate (particles, grass, sea) carry their own time in their own parameter blocks |
| `deltaTime` | 10 | No shader |
| `sunDirection`, `sunColor`, `ambientColor` | 11 | The mesh shaders of 11 and 15. From 16 the light buffer replaces them there; Meshes, the scene graph, and the USD viewer still fill them, to build their sun's light from the panel. From 36 Horizon's own shaders read them again (`Terrain.frag.glsl`, `HorizonShading.glsl`), and from 41 the sea's surface on the coast |
| `brdf` | 15 | The mesh, G-buffer, and deferred lighting shaders |
| `inverseViewProjection` | 22 | The deferred lighting pass |
| `ambientMode` | 24 | The mesh and G-buffer shaders, and the grass's ground and blades (Chapter 25, section 8) |
| `haze`, `hazeSky` | [Renderer convergence](Tutorial/RendererConvergence.md#shared-distance-haze), after 39 | The mesh and deferred lighting shaders, the grass blades, and the sea's surface; Horizon writes them, while its terrain, plates and impostors haze from their own push constants |
| `atmosphere` | 51 | Shared physical-atmosphere sampling and solar attenuation at supported mesh, deferred, terrain, foliage and Sea surface hooks; disabled on the historical camera-only Ocean route |
| `windDirection`, `windGust` | 42 | Written by the Grass and Horizon demos from their `WorldWind`; zero, which is calm, everywhere else. Until Chapter 56 no shader read them: the grass's compute pass gets its copy through `GrassParameters`, where `PackParameters` hands calm on as no gusts with a gust size it can divide by (Chapter 42, section 1), and from section 2 the gust offset in `windDirection.zw`. From Chapter 56 Horizon's plant stages and its lean pass read them from the block |
| `windFronts` | 56 | The gust and ripple fronts' thirteen settings and the travel correction, written by the Grass and Horizon demos from their `WorldWind`; read by the grass's compute pass (through `GrassParameters`, packed from the world wind's state) and by Horizon's plant stages. Zero is calm |
| `plantWind` | 56 | Horizon's trunk, branch and flutter response, the same for every plant; read by the plant stages (the trees' vertex stages, the understory's, the shadow casters', the lean pass). Zero is rigid, and every other demo leaves it so |
| `air` | no chapter, the finished program only | What the physical air of Chapter 51 does near the eye. Horizon writes it once a frame (`applyFrameAir`). Through `distanceHaze` everything on the island reads it, also the houses and the coast's water; through `nearSunTransmission` the ground, the plants, the far trees and the grass. Zero in every other demo, and then the tables answer |

Before Renderer convergence the block was 368 bytes, and 40 of them no
shader read: 32 of padding, and the 8 of `time` and `deltaTime`, kept for the
first shader that animates by them. (Since Chapter 56 the plants read `time`.
Nothing reads `deltaTime` yet.) Chapter 16 retired the three sun and
ambient fields (48 bytes) from the mesh shaders, but Horizon's shaders read
them again from Chapter 36 on, so they are no longer dead weight. The
append-only rule keeps every field where it is, because removing one moves
every field after it. Taking `deltaTime` out would save nothing: it shares 16
bytes with `time`, and padding would take its place. Renderer convergence appends 32 bytes for the shared haze contract
and alignment, without changing earlier offsets. Chapter 51 appends another
16 bytes for atmosphere, taking the block to 416 bytes, and Chapter 42
appends 32 for the world wind, taking the block to 448 bytes, and Chapter 56 appends 64 for the fronts and 32 for the
plants' response, taking the block to 544. The finished program appends 64 more for the air near the eye, and has 608.
Chapter 51 is a side branch, so a reader can reach 42 without it; 42's
offsets assume 51's `atmosphere` at 400, and Chapter 42, section 1 says what
to do without it. Earlier chapter-stage
listings retain their then-current block size; do not mix an old stage's
uniform allocation with the current shader ABI. Rebuild every dependent shader
when moving a project to Renderer convergence, the atmosphere route, the
world wind or Chapter 56's fronts.

### Named, not built

Every chapter that stops short of something says so where it stops. Here they
are in one place, grouped, each with the chapter or section it belongs to.

**Patterns already converged.** These were once on this list and are now
built, so do not extract them a second time from an older chapter's
description of the demos. The reference builds every demo's `FrameData`
through one helper, `makeFrameData` in `FrameData.h`, and shares the sun's
construction. Cubes, the particles and Ocean own the camera-only
`FrameBindings` rather than a whole `SceneRenderer` with materials and
shadows they never use. Sea keeps its `SceneRenderer` on purpose: its
imported rock and boat use the shared materials, lighting and shadows.

Renderer convergence, after Chapter 39, shares mesh ownership and instance
identity, preserves explicit depth conventions, and prepares independent view
and shadow-cascade visibility lists.
Specialized terrain, water and vegetation passes remain Vulkan passes; sharing
their contracts does not require forcing them into one universal shader.

**Smaller things in the engine.**

- A shader that reads `FrameData`'s `deltaTime` (above).
- The cubes and the particles' ground remain intentionally unlit. Meshes,
  the scene graph, the USD viewer, grass and Sea props use the lighting route
  appropriate to their materials. The water still has its own surface shader;
  sharing object shading does not automatically add water shadow reception.
- A third particle system — rain on the sea, smoke from the boat — is the time
  to move `SprayParticles` into `VulkanGraphics` as `GpuParticles` (31).
- Shader hot reload (Chapter 6, section 8): with sliders already in place, it closes the
  iteration loop, and it is the single most useful addition. The deletion queue that it
  needs is there (Chapter 63, section 6).
- An upload that does not wait: the staging buffer and its command buffer would go into
  the deletion queue, too (Chapter 63, section 6).
- Cameras and materials that end one by one. They stay until the scene ends (Chapter 63,
  section 7), so a level that begins again must not make new ones (Chapter 66, section 4).
- Saving a scene in which something has ended: the empty places would have to be left out
  (Chapter 45, under "Is it a tree?").
- Scripts that add nodes, that wait for an event and are not called in every frame, or that
  stop in the middle and go on in the next frame (Chapter 64, section 7).
- A list of lives in which nobody has to search: one entry for each place in the scene
  (Chapter 65, section 6).
- One description for a value of the game, and out of it the slider, the line in a file and
  the function for scripts (Chapter 65, section 6).
- A handle that also says in which scene it is a name, for an engine with several scenes at
  once (Chapter 66, section 2).
- A level that comes out of a file, and saving what the scripts know (Chapter 66, section 6).
- A count of the memory for each script file. All of them share one ceiling, so the error can
  hit one that has done nothing wrong (Chapter 64, section 6).
- Scripts by people whom you do not trust. The limits are against mistakes, and not against
  an enemy (Chapter 64, section 6).
- A render graph (Chapter 29, [Where to go from here](Tutorial/FFTOceanSurface.md#where-to-go-from-here); ROADMAP defers it), once the
  demos have shown what passes need.
- A per-node "something below me changed" flag, so the transform update skips
  still subtrees (Chapter 12, section 4).
- Object names and command-buffer labels from `VK_EXT_debug_utils`, which the
  engine and its listings leave out by design (Chapter 34, section 7).
- The grass's ground and the horizon's terrain share a grid and a noise, and
  the sea and the horizon share a water shader. These are copies in chapters
  25, 27, 29, 30, 36 and 37 (Chapter 36, sections 3, 6, 10 and 11; Chapter 37, section 6, whose
  woods' noise is Chapter 36, section 3's lattice with a value at each point). Chapter
  41 shared part of it: its coast plants the Grass demo's `GrassField` on the
  triangles the rings draw and reuses the Sea demo's `SeaSurface`, but the
  Grass demo's own ground and the open sea in Horizon's `Terrain.frag.glsl`
  are still copies. Chapter 40 places its far forest on the CPU
  (`Terrain::TreeInCell`), not on the GPU from 37's `ForestDensity.glsl`, so
  it did not become the noise's next user. The code that makes a new land is
  one. So in the finished program the woods' noise has a file of its own on the
  CPU, `ValueNoise.h`. The shaders keep their copies.
- The upload with a mip chain (a staging buffer, a copy into level 0, a blit per
  level) is written three times: Chapter 15's `uploadTexture`, Chapter 36's
  `UploadHeightmap` and Chapter 38's `uploadLayers`, which adds layers. Make it
  one function, taking a format, a layer count and the stages that read the
  result, when a fourth copy appears.
- The generate, append and indirect-draw pass is now written three times:
  Chapter 21's particles, Chapter 26's grass and Chapter 39's understory (Chapter 39, sections 9–10). Extract it when a fourth appears.
- `coverageScales` (Chapter 39, section 6) averages a picture's mip levels on the CPU, for
  analysis only; the GPU's blits still make the levels it samples.

**Rendering.**

- An exposure meter that weighs the middle of the picture more, or leaves out the sky: a weight for each pixel in the
  count (Chapter 59, section 8).
- Fog on the island, fog that is thicker in one place than in another, and beams from lamps, which have no shadow maps
  (Chapter 60, section 14).
- Temporal anti-aliasing (Chapter 18, section 9; named again in Chapters 22 and 27): shading
  aliasing and the grass's sub-pixel blades, which MSAA cannot fix. Chapter 60, section 12, asks last frame's camera
  where a piece of air was; a surface that moves would need its own answer.
- Transparency: sorted, in its own pass, or order-independent (Chapter 15, section 12).
- Many lights: tiled or clustered light lists for forward shading (Chapter 16, section 5);
  Forward+ (Chapter 22, section 1); 2.5D culling and clustered shading (Chapter 22, section 8).
- Shadows for spot, point, and area lights, and many shadowed lights (Chapter 17, section 14);
  soft shadows that widen with distance, PCSS (Chapter 17, section 10); a dithered blend between cascades, with one lookup in place
  of the two in Chapter 17, section 13.
- Energy lost to single-bounce GGX on rough metals, compensated (Chapter 24, section 8); the
  clouds in the sky's light (Chapter 24, section 9; Chapter 62, section 7).
- Making every existing demo use reversed camera depth. The shared renderer
  now accepts an explicit depth policy; Horizon selects reversed depth while
  the other demos retain their taught conventional policy. Shadow maps remain
  conventional under either camera policy.
- `drawIndirectCount`, once something culls whole objects on the GPU (Chapter 19, section 7).
- A second occlusion pass against this frame's depth (Chapter 26, section 9).
- Many emitters counted on the GPU, a mesh's surface as an emitter shape and
  sub-emitters: sketched in 21's "Where to go from here" and in
  [Particle extensions](Tutorial/ParticleExtensions.md), and left to you.
  Shapes (point, disc, ball, sphere's skin, box), bursts and color over life as
  a ramp are built in Chapter 54; covering smoke, its sort and flipbooks are
  [Chapter 55](Tutorial/55-Sorted-Smoke.md); other facing modes and age orders are
  [Lab 5](Tutorial/ParticleExtensions.md#lab-5--face-another-way-or-order-by-age).
- A fixed-step particle simulation with a per-frame work budget: named at the
  end of Chapter 54, section 7, and kept as a row of Chapter 52's extension
  table, and not built.
- Order-independent transparency, which needs no sort; a radix sort, which beats
  a bitonic network on a pool far larger than ours; and mips for the flipbook atlas,
  whose chain would have to stop at level 3, below which a filtered read at a
  content edge reaches the next cell: named in Chapter 55, sections 2, 5 and 7,
  and not built.

**The grass, the clouds, and the sea.**

- Short grass folded into two blades; screen-space shadows between blades; the
  blade's color, and its roughness, as a painted ramp (27).
- A capture of a whole patch of clumps, and coarser levels above it, for the far field; the canopy's height above the
  ground and its parallax, wind on the canopy, and silhouettes on ridges; a canopy for the Grass demo (58).
- Clouds you can fly through, marched on screen with temporal reprojection; a
  round planet; curl noise (28). A shade with edges as torn as its cloud's, and one that is
  right on land as high as the clouds (Chapter 62, section 7).
- A faster FFT, in shared memory or with subgroup shuffles (Chapter 29,
  [Where to go from here](Tutorial/FFTOceanSurface.md#where-to-go-from-here)).
- Mipmaps for the small cascades; a denser grid near the camera; better foam;
  shallow water (Chapter 30, [Where to go from here](Tutorial/RougherSeaSky.md#where-to-go-from-here)), which Chapter 43 begins with gentle long waves on
  one coastal patch; shorter dispersive waves, bores and breaking are still
  to come (43, 44).
- Waves that know the rock is there; spray that lands as foam (31). A wake that
  follows the boat anywhere; the wake as waves; a boat steered from the CPU (32).

**The path tracer.**

- A whole USD scene: a BLAS per mesh, its materials and textures (Chapter 33, section 6).
- Next-event estimation, low-discrepancy samples, a glossy BRDF with its own
  pdf, and wavefront path tracing (Chapter 33, section 8).
- Ray tracing pipelines, route C (Chapter 33, section 7).

**Vulkan you have not used yet.** Timeline semaphores (Chapter 4, section 3;
Chapter 29, [Where to go from here](Tutorial/FFTOceanSurface.md#where-to-go-from-here)); async
compute on a second queue, with ownership transfers; `VK_EXT_shader_object`;
graphics pipeline libraries; mesh shaders; `VK_EXT_descriptor_buffer`;
descriptor indexing. And Slang, when a material system starts wanting generics.

USD composition (Chapter 13, section 11) and subdivision surfaces (14) are not on the list on
purpose: the importer reads one file as Blender writes it, and says so in the
log when a file asks for more.
