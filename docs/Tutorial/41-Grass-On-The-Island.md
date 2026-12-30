# 41 — Grass on the Island

> **The finished program.** You work in it on this page. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Goal:** the blades of the Grass demo and the waves of the Sea demo, on one beach of the
island. Three programs become one picture (section 1). The blades get roots in a ground that
was not made for them (section 2). And a rule says where grass may grow, and how dense
(section 3).

**Form:** problems over the assembled reference. That is the finished program, as in Chapter 40.
You start it, look, and work things out. For sections 2 and 3 there is a prepared exercise, in
which you write two functions.

### Checkpoint route

| Checkpoint | What you do | What you see |
| --- | --- | --- |
| 1, at the start | Take the sea away, then the grass | What lies under them |
| 2, in section 2 | Tell the grass something wrong, on purpose, and fly inland | What it does on the way |
| 3, in section 2 | Write the height of a root | It stands, however coarse the ground is |
| 4, in section 3 | Walk from the dunes into the sea and to the meadow | Grass that should not be there |
| 5, in section 3 | Write the rule | A coast |

**ROADMAP:** step 21+ — the `Horizon` demo grows.

**Prerequisites:** [Chapter 40](40-Forests-To-The-Horizon.md), with its exercise script and
PowerShell 7. The whole of the grass (Chapters [25](25-Grass-Blades.md),
[26](26-Grass-GPU-Generation.md), [27](27-Grass-Look.md)) and of the sea (Chapters
[29](29-FFT-Ocean.md), [30](30-A-Rougher-Sea.md)): until now `Horizon` used only pieces of
them. And of the island:

- Chapter 36: the rings ([section 2](36-Terrain-To-The-Horizon.md#2-twelve-rings)), the height
  of the ground ([section 3](36-Terrain-To-The-Horizon.md#3-height-and-the-rule-for-detail)),
  the borders between rings ([section 5](36-Terrain-To-The-Horizon.md#5-cracks-between-rings));
- Chapter 37: the ground as it is drawn
  ([section 4](37-Objects-At-A-Distance.md#4-the-ground-as-it-is-drawn)), and how dense the wood is
  ([section 6](ObjectsLevelsAndTrees.md#6-where-the-forest-grows));
- [Chapter 38, section 2](38-Ground-Materials.md#2-the-map-on-the-gpu-and-the-islands-set): how much
  of the ground is sand, grass, soil or rock;
- [Chapter 35, section 6](35-Seeing-Far.md#6-reversed-depth-in-the-frame), and step 2 of
  [Renderer convergence](RendererConvergence.md#convergence-visibility-depth): depth that runs
  the other way.

---

## Start on the beach

In the folder of the finished program:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view Coast --sky sun --msaa 4 `
    --grass-canopy 0 --coast-grass-reach 42 --grass-reach-fade 0
```

You stand in the dunes, and the sea is on your right:

![The Coast viewpoint at eye height: sparse clumps of dune grass on dry, rippled sand, thinning out a few tens of metres ahead; beyond them bare sand runs to the sea on the right, with the lighthouse on the shore.](images/41-coast-habitat.jpg)

(The last line of the command takes out what Chapter 58 adds. So the grass ends 42 m before you, as
this chapter left it.)

### Checkpoint 1: take them away

In the sidebar, under **Scene**, scroll down in Horizon's panel until you come to **Coastal area**.
Two demos of yours are one tick each there: **Island grass** and **FFT sea**.

**Predict:** you untick **FFT sea**. What will you see where the sea was? Think of Chapter 36: it
had a sea of its own. Then do it.

<details>
<summary>Check your answer</summary>

Dark, wet sand, which goes slowly down: the bed of the sea.

Chapter 36 painted all ground below 0 m as flat blue water. That is switched off here, because the
water comes from somebody else now.

</details>

Untick **Island grass**, too. What is left is the island without any water, and with bare
dunes. Tick both again.

So this picture is made by three programs. When you wrote them, each had a camera, a sky, a sun and
a frame of its own. What has to go, so that they fit into one?

---

## 1. One Frame, Several Systems

<a id="ch41-one-coastal-frame"></a>

### Attempt CH41-one-coastal-frame: one frame out of three programs

This one is on paper. Take the Grass demo, the Sea demo and `Horizon`, and make one frame of them.

1. **Who has what?** Here is what they have between them: a camera, `FrameData`, a sky, the sun
   and its shadow maps, the images that are drawn into, a ground, the blades, the waves, the
   trees, the panel. Which of these are there only once, and who has them? Which belong to the
   grass alone, which to the sea alone?
2. **In which order?** Put these eight into the order of one frame: draw the grass; make the waves
   (compute); draw the sea; write `FrameData`; draw the sky; make the blades (compute); draw the
   ground, the trees and the houses; draw the shadow maps. Then draw a line where the pass begins
   that draws into the picture.
3. **Which way does depth run?** On the island the pass begins with a depth of 0, and a pixel is
   drawn if its depth is `GREATER`. The grass and the sea were made for the other way. The sky
   stands at the far end, at a depth of exactly 0. What does each of these have to compare with:
   the grass, the sea, the sky, the shadow maps? And how can one and the same class for the grass,
   `GrassField`, run here and in the Grass demo?
4. **Who goes first?** The grass and the sea borrow the renderer, the sky and the ground from the
   island. The demo ends. In which order are they taken down?

**Acceptance:** go through your order, and ask at each step: is everything there that it reads?
There is one camera, one write of `FrameData`, and one pass that draws into the picture. Then open
`Source/PillowFort/Demos/Horizon/HorizonDemo.cpp`, and compare your order with `Record`.

**Transfer:** in the finished program there are two switches. **FFT sea** draws the water. The
other has no tick. It is `externalWater`, a setting of the ground, and it says: do not paint a sea
of your own. Why are they two? What would you see if there were only one, and you turned it off?

<details>
<summary>Hint 1: take the grass away</summary>

Think of the island without grass and without waves. Whatever is still needed then is the island's.

</details>

<details>
<summary>Hint 2: who reads the blades?</summary>

A compute shader writes them into a buffer. Two passes draw them out of it. The picture is only one
of the two.

</details>

<details>
<summary>Hint 3: a number and itself</summary>

The pass begins with 0 everywhere, and the sky has the depth 0. Is 0 greater than 0?

</details>

<details>
<summary>Worked solution: one host and two guests</summary>

**Who has what.** The island has the camera, `FrameData`, the sky, the sun with its shadow
maps, the ground and the trees. (The images that are drawn into are the engine's, as for
every demo.) The grass has its blades, the compute pass that makes them, and its pipelines.
The sea has its waves, its Fourier transforms, its foam and its pipelines. The Grass demo's
own ground stays at home, and so do the Sea demo's rock and boat. The two demos' panels stay
at home, too: `CoastalArea` shows the few numbers that one needs here.

So the island is the host, and the grass and the sea are its guests. They get the renderer,
the sky and the ground handed over, and begin no pass of their own. In your program the
grass is still a part of `GrassDemo`, and the sea a part of `SeaDemo`. In the finished one
each is a class of its own, `GrassField` and `SeaSurface`, so that a demo and the island can
both have it. On the island `CoastalArea` has the two. (Both also end with the same haze as
the ground, `distanceHaze`, so that a far wave fades like the hills beside it.)

**The order.** Write `FrameData`; make the blades; make the waves; draw the shadow maps. Now
the pass begins: sky; ground, trees and houses; grass; sea. Yours may be another one and
right, too: the blades and the waves can change places, and so can everything inside the
pass, because the depth sorts it out. What may not change: the blades are made before the
shadow maps, because they throw shadows, too.

`Record` makes use of that. It draws the near trees and the houses first, then the grass, the
ground, the far trees, and the sky last. So it works out no ground that a blade or a near tree
hides, and no sky behind a hill.

(In `Record` one line makes both the blades and the waves, `m_coastal.Prepare`. There are
more steps between the eight. And today the pass is ended and begun once more before the
sea: the water of Chapter 43 shows the ground through itself, so the ground has to be
finished first.)

**Depth.** The grass and the sea: `GREATER`, like the ground. The sky: `GREATER_OR_EQUAL`.
With `GREATER` it would be gone, because 0 is not greater than 0, and nobody would tell you.
The shadow maps: `LESS`, as ever. They are pictures of their own, taken from the sun. (With
several samples in a pixel, the depth of the farthest one is kept. In the Grass demo that is
the largest number, here the smallest.)

And `GrassField` does not know which way it is. It asks the renderer that it was given:
`depthCompareOp(m_renderer->Depth())`. The Grass demo's renderer says one thing, Horizon's another.

**Who goes first.** Whoever borrows. First the grass and the sea, and after them what they have
borrowed. Nobody should hold on to something whose owner is gone.

**The transfer.** One switch belongs to the place: as long as this coast is there, somebody else
brings the water. The other belongs only to the drawing. With one for both, you would never see the
bed of the sea. You would untick it, and the flat blue water of Chapter 36 would be back.

</details>

---

## 2. A Root Belongs To A Triangle

In the Grass demo a blade asks a formula how high the ground is, and the ground is drawn from the
same formula. On the island the ground is drawn by twelve rings, and they get coarser and coarser
away from you. What should a blade ask here?

### The exercise: `ch41-island-grass`

As in Chapter 40, a script makes a copy of the whole program, as it was when this chapter was
written, and leaves one function for you. In PowerShell 7, in the folder of the finished program:

```powershell
.\Tests\TutorialHarness\Stages\Invoke-LearningStage.ps1 -Stage ch41-island-grass -Variant Starter -Configuration Release -ReuseNativeDependencies -ExpectIncomplete
```

It ends with `PASS`: one check has failed, the one that waits for you in section 3. (If it
stops with `Stage source already exists`, you have a copy from an earlier time. Rename its
folder, `Starter`, and start the line again.)

The copy is in `Build/LearningStages/ch41-island-grass/Starter/Source/`. From here on, all
files that you change are in *that* folder.

The function that is left for you says how much grass may grow at a place. So far it says none,
anywhere. At the end of `Shaders/Grass/IslandGrassRules.h` stands:

```glsl
    return 0.0f;
```

For now let grass grow everywhere: `return 1.0f;`. Section 3 is about the right answer.

And then tell the grass something wrong, on purpose. In
`Source/PillowFort/Demos/Horizon/CoastalArea.cpp`, in `Prepare`, it is told how the ground is drawn:

```cpp
            .terrain = terrain.DrawConstants(settings, ringCenter, frame.sky.mode != SkyMode::Off),
```

`ringCenter` is the point round which the rings lie. Write `glm::vec2(camera.x, camera.z)` in its
place, the point where *you* are. The rings follow you, so that is the same point, and you will see
no difference. Unless somebody holds the rings still.

Build again, with the same line, but with `-Action Build` in place of `-ExpectIncomplete`. (`PASS`
after `-Action Build` only says that it could be built.)

### Checkpoint 2: half a minute inland

```powershell
& ./Build/LearningStages/ch41-island-grass/Starter/Source/Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view "Coast dunes" --sky sun --msaa 4
```

Grass stands all round you. In the sidebar, under **Scene**, open **Terrain**, and tick **Freeze
rings**. From now on the ground stays as it is drawn from here, wherever you go. Press **Hide
tools** at the top, click into the scene, and hold **W** for half a minute. You fly inland, 50 m in
each second. Watch the grass below you.

1. What happens to it on the way?
2. Which of the two is wrong, the ground or the grass?

<details>
<summary>Check your answers</summary>

1. After about ten seconds some of it sinks into the ground, and some hangs in the air. After 24
   seconds, 1.2 km from the beach, all of it is gone: it stands metres below the ground. A few
   seconds later, and once more after half a minute, it hangs above your head. And then it goes
   down again.
2. The ground is poor. You are far from the middle of its rings, so its cells are 16 m wide here,
   and 32 m soon after. But it is the ground that you *see*. The grass asks for the ground as it would be drawn round
   you, with cells of half a metre. That would be a better one, only it is not there.

</details>

So a blade must not ask how high the island is. It has to ask how high the ground is **that is
drawn**. Put `ringCenter` back.

### In which cell?

Now the grass knows where the rings are. The next question is in which cell of which ring a root
stands. **Work it out:**

1. A root stands at x = −0.25 m and z = −0.75 m. The cells are half a metre wide, and cell (0, 0)
   begins at the point (0, 0). In which cell is it, and where in it? What would you get from
   `int(x / 0.5f)`?
2. At the outer edge of a ring, every second vertex has no partner in the next, coarser ring.
   Chapter 36 moves it to the middle between its two neighbors. What does that mean for the grass
   in the outermost row of cells?

<details>
<summary>Check your answers</summary>

1. In the middle of cell (−1, −2). −0.25 / 0.5 is −0.5, and the whole number *below* it is −1. That
   is `floor`. `int` cuts off what stands behind the point, so it goes towards 0, and you get cell
   (0, −1). For all places with a negative x or z it is the wrong cell.
2. A corner of such a cell may be one of the moved vertices. So its height is not the height of the
   ground at this point, but the mean of its two neighbors.

</details>

Two finished functions in `Shaders/Horizon/TerrainSurfaceMath.h` do this, `terrainSurfaceCell` and
`terrainStitchPair`. With them, `Shaders/Horizon/TerrainSurface.glsl` finds the heights of the four
corners, and where in the cell the root stands (`fraction`). One step is left:

```glsl
    TerrainSurfaceCell cell = terrainSurfaceCell(xz, terrain.rings, terrain.ringCount);
    vec4 heights = terrainSurfaceHeights(cell);
    height = terrainTriangleHeight(heights, cell.fraction);
    normal = terrainTriangleNormal(heights, cell.fraction, ringCell(cell.ring));
```

<a id="ch41-roots-on-the-rendered-surface"></a>

### Attempt CH41-roots-on-the-rendered-surface: the height between four corners

Write `terrainTriangleHeight` yourself. It is in `TerrainSurfaceMath.h`, and it is finished.
These two lines take its body out, and put `return h.x;` in its place. Start them before you
open the file, in the folder of the finished program:

```powershell
$file = 'Build/LearningStages/ch41-island-grass/Starter/Source/Shaders/Horizon/TerrainSurfaceMath.h'
(Get-Content $file -Raw) -replace '(?s)(float terrainTriangleHeight\(.*?\{).*?\n\}', "`$1`n    return h.x;`n}" | Set-Content $file -NoNewline
```

- `h` holds the heights of the corners (0, 0), (1, 0), (0, 1) and (1, 1), in this order.
- `uv` says where in the cell the root stands. Each of the two goes from 0 to 1.
- The ground is drawn with two triangles in each cell. The edge that they share goes from corner
  (1, 0) to corner (0, 1).
- What you give back has to lie exactly on the triangle that is drawn at this place.
- The file is read by the shader compiler and by the C++ compiler. So write `1.0f`, and use only
  what both of them know. (`PF_TERRAIN_FUNCTION` is `inline` in C++, and nothing in GLSL.)

**Acceptance:** first on paper. The corners are 0, 1, 1 and 4 m high. How high is the ground at
(0.3, 0.3), and how high at (0.8, 0.7)? Then checkpoint 3.

**Transfer:** you walk on, the rings follow you, and a blade that stood in a cell of 1 m now stands
in one of half a metre. What about this blade may change, and what must not? From where does it have
the things that must not?

<details>
<summary>Hint 1: three points make a plane</summary>

Through three points goes exactly one plane. A cell has four corners, so first you have to
know which three. It depends on which side of the shared edge the root stands. What is
`uv.x + uv.y` on this edge?

</details>

<details>
<summary>Hint 2: start at a corner</summary>

Take the triangle with the corners (0, 0), (1, 0) and (0, 1). Start at (0, 0), with its height. If
you go all the way to (1, 0), the height changes by the difference of the two. If you go a part of
the way, it changes by this part of it. The way to (0, 1) works in the same way, and the two add up.

</details>

<details>
<summary>Hint 3: the other triangle is the same, turned round</summary>

Start at (1, 1) and go backwards. How far is it from there to the root, in each of the two
directions?

</details>

<details>
<summary>Worked solution: <code>terrainTriangleHeight</code></summary>

```glsl
PF_TERRAIN_FUNCTION float terrainTriangleHeight(vec4 h, vec2 uv)
{
    return uv.x + uv.y <= 1.0f
        ? h.x + uv.x * (h.y - h.x) + uv.y * (h.z - h.x)
        : h.w + (1.0f - uv.x) * (h.z - h.w) + (1.0f - uv.y) * (h.y - h.w);
}
```

On paper: (0.3, 0.3) is in the first triangle, 0 + 0.3 · 1 + 0.3 · 1 = 0.6 m. And (0.8, 0.7) is in
the second one, 4 + 0.2 · (1 − 4) + 0.3 · (1 − 4) = 2.5 m. If you blend all four corners, as a
sampler does, you get 0.78 m for the first. That is a surface, too, but not the one that is drawn.

`terrainTriangleNormal`, below it in the file, takes the slope out of the same four numbers.

**The transfer.** Its height may change by a little, because the ground changes. Its place
in x and z must not, nor its form, nor which way it faces. All of that comes out of random
numbers. They begin with the number of the blade's own small cell in the world, 17 cm wide
here (Chapter 26, section 1). The cells of the rings have no part in it.

</details>

### Checkpoint 3: it stands

Close the program, and build. (If the script says `Stage engine compilation failed`, the
compiler's own words are in `PillowFortEngine-build.log`, in the folder
`Build/LearningStages/ch41-island-grass/Starter/Evidence/Release/`.) Then ask the small test. It
opens no window and says one line:

```powershell
& ./Build/LearningStages/ch41-island-grass/Starter/Source/Build/Artifacts/Release/TutorialCoastalPlacementTests/TutorialCoastalPlacementTests.exe
```

It goes through its checks one after the other, and stops at the first that fails. The ones for this
section come first. So a line that begins with `FAIL: grass must` is the right one now: that is
section 3. If the line speaks of `both rendered triangles` or of `bilinear height`, look at your
function again.

(One thing the test does not notice: whether you have forgotten the second triangle. Your number on
paper does. At (0.8, 0.7) it has to be 2.5 m, and not 1.5.)

Then start the program as in checkpoint 2, freeze the rings, and fly the same way. Now the grass
stands on the ground all the way, however coarse it gets. (With `return h.x;` you would have seen
terraces: all blades of a cell at one height, on a ground that is slanted.)

**Work it out:** there is a simpler way. The blade could ask the height function,
`terrainHeight(xz)`, once, and not four corners and a triangle. When nobody holds the rings
still, this misses the drawn ground by 2 mm for an ordinary blade, and by 3 cm at most, more
than 30 m away from you. Would you see that? Then what do you get for all the work?

<details>
<summary>Check your answer</summary>

You would not see it. 3 cm are half a pixel at that distance, in a window with 720 lines.

But three things you get. The slope of the ground comes out of the same four numbers, and section 3
needs it. It is right also where the ground is coarse: at the end of your flight the height function
would miss by 15 cm for an ordinary blade, and by 80 cm for every tenth. And "exactly on the
triangle" is something that a small test can check. "Near enough" is not.

</details>

---

## 3. Habitat Before Density

### Checkpoint 4: where no grass should be

Grass still grows everywhere. Let the program of your exercise take you for a walk:

```powershell
& ./Build/LearningStages/ch41-island-grass/Starter/Source/Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-route coast-walk --sky sun --msaa 4
```

Press **Hide tools**. The walk goes from the dunes into the sea, back, on to the meadow, and to the
dunes again, once in 20 seconds.

**Work it out:** at which places on this walk is the grass wrong, and why? Then think of the rest of
the island. Where else should there be less of it, or none?

<details>
<summary>Check your answers</summary>

- In the sea it stands like rice, until the water gets deeper than the blades are high.
- On the wet sand, where each wave runs over it.
- On the dunes, where it is as dense as on the meadow. Little grows in dry sand.
- And on the rest of the island: on cliffs, on rock and snow, and in the middle of the wood, where
  hardly any light comes down.

</details>

So there are several reasons against grass, and they have nothing to do with each other. It is the
**habitat** that decides.

<a id="ch41-grass-habitat"></a>

### Attempt CH41-grass-habitat: where grass may grow

Write `islandGrassDensity` in `Shaders/Grass/IslandGrassRules.h`. It gives back a number from 0 (no
grass here, ever) to 1 (as much as the settings allow). The compute shader calls it once for each
blade that it might make.

| Parameter | What it holds |
| --- | --- |
| `weights` | How much of the ground here is grass, soil and sand: `x`, `y`, `z`. What is missing to 1 is rock, scree and snow |
| `height` | How high the root stands above 0, in metres |
| `up` | The `y` of the ground's normal: 1 on level ground, 0 at a wall |
| `canopy` | How dense the wood is here, from 0 to 1 |
| `affinity` | `x`, `y`, `z`: how well grass grows on grass ground, on soil and on sand. `w`: how much of it is left in the middle of a wood |
| `conditions` | `x`: how high the sea stands. `y`: how far above it the first grass grows. `z`: from how far above it there is as much as there can be. `w`: the smallest `up` that grass can bear. On level ground it grows fully |

The numbers stand in `CoastalArea.cpp`, in the two lines below the one that you changed:

```cpp
            .groundAffinity = { 1.0f, 0.25f, 0.4f, 0.2f },
            .conditions = { 0.0f, 0.6f, 2.0f, 0.7f },
```

(The highest waves of this sea rise about half a metre. And 0.7 is a slope of 45°.)

- If one reason forbids grass, none may grow, however good all the others are.
- No hard borders. Between "none" and "all" the number grows smoothly.
- Below the trees there is less grass, but some.
- The same file goes into the shader and into the small test. `clamp` and `smoothstep` are there in
  both. Write `weights.x` and so on: something like `weights.xyz` is there only in the shader.

If you like, take one reason after the other, build, and go for the walk each time. (If the
script says `Build failed:` and a name, the compiler's own words are in
`Build/LearningStages/ch41-island-grass/Starter/Evidence/Release/`, in the file with that name and `-build.log`.)

**Acceptance:** on paper, with the numbers above: level meadow, 4 m above the sea, no trees; the
same under a closed wood; dry sand 4 m above the sea; sand 10 cm above the sea; a meadow with an
`up` of 0.6. Then checkpoint 5.

**Transfer:** somebody plants a kind of grass that likes salt and sand. It grows close to the water,
and on the dunes as well as elsewhere. Which numbers do you change, and where? And one step further:
the same grass likes hollows, where the wind does not reach it, and hates ridges. Height and slope
can be the same in both. What would the rule have to know?

<details>
<summary>Hint 1: plus or times?</summary>

Give each reason a number from 0 to 1 of its own. Then put them together, so that a single 0 makes
all of it 0.

</details>

<details>
<summary>Hint 2: two of them are ramps</summary>

`smoothstep(a, b, x)` is 0 below `a`, 1 above `b`, and smooth between them. For the height both ends
are in `conditions`, but they count from the sea, and the sea has a height, too. For the slope one
end is there. Where is the other?

</details>

<details>
<summary>Hint 3: the ground and the wood</summary>

The ground is a sum: each part of it, times how well grass grows on it. For the wood think
of the two ends first. Without trees the number is 1, in a closed wood it is `affinity.w`.
Between them it goes along a straight line.

</details>

<details>
<summary>Worked solution: four reasons, multiplied</summary>

```glsl
float ground = clamp(weights.x * affinity.x + weights.y * affinity.y
                   + weights.z * affinity.z, 0.0f, 1.0f);
float dry = smoothstep(conditions.x + conditions.y,
                       conditions.x + conditions.z, height);
float slope = smoothstep(conditions.w, 1.0f, up);
float shade = 1.0f - clamp(canopy, 0.0f, 1.0f) * (1.0f - affinity.w);
return ground * dry * slope * shade;
```

(What the exercise had put between the braces, `#ifdef __cplusplus` and so on, goes.)

On paper: 1; 0.2; 0.4; 0; 0. The first two and the last are what the small test asks for,
and for the two kinds of sand it asks for "some" and "none".

You could also have taken the *smallest* of the four numbers. That gives the same five
answers, and the test lets it pass. But then dry sand under trees would be no worse than a
meadow under trees, 0.2 for both. Multiplied it is 0.08: two half reasons are worse than
one.

What comes out is not yet a blade or no blade. `GrassGenerateKernel.glsl` multiplies it with
the density that the distance allows. Each blade has a random number of its own, which never
changes, and it grows if its number is below this density. So on the dunes four blades in
ten grow, always the same four.

**The transfer.** `affinity.z` goes up, from 0.4 to 1, and in `conditions` `y` and `z` go
down, to 0.2 and 0.8 for example. That is in `CoastalArea.cpp`, in two lines. No shader
changes. (`y` and `z` must not become equal: `smoothstep` with two equal ends is not defined
in GLSL.)

For the hollows the rule has to know the ground *around* the root. Is its mean height, within ten
metres for example, above the root or below it? Above: a hollow. Below: a ridge. And from where the
wind blows.

</details>

### Checkpoint 5: a coast

Let the script build and check all of it:

```powershell
.\Tests\TutorialHarness\Stages\Invoke-LearningStage.ps1 -Stage ch41-island-grass -Variant Starter -Configuration Release -ReuseNativeDependencies -Action Verify
```

(Close the program first.) It has to end with `PASS`. If it does not, start the small test
of checkpoint 3 and read its line.

Now go for the same walk. The sea and the wet sand are bare. The first blades stand about 20
m from the water, single ones. On the dunes there is some grass, and on the meadow it
closes. (It does not look like the picture at the top. There the grass stands in clumps.
They come with Chapters 46 to 48.)

Then start at **Coast dunes** once more, without freezing anything, and hold **W**. After
six seconds you are on the full meadow. After about 16 seconds you come under trees, and
only a quarter of the grass is left.

### Grass behind your back

**Work it out:** your Grass demo leaves out all blades that you do not see (Chapter 26,
section 3, and its [section 9](GrassOcclusionCulling.md#9-occlusion-culling-against-last-frames-depth)). This one does not. It makes every blade within 42 m, all
round you. What for? And how many of them do you see at a time? In a window of 16 to 9 the
picture is 91° wide.

<details>
<summary>Check your answer</summary>

The same blades are drawn into the picture and into each of the four shadow maps. When the
sun stands behind you, the grass behind your back throws its shadows before your feet. If
you left it out, and looked down, you would see shadows vanish when you turn away from the
grass. (Your Grass demo has shadows, too, but they are not thrown by the blades. Chapter 27,
section 8, has a stand-in for them. In the finished Grass demo the blades throw them.)

You see 91 of 360 degrees, a quarter. So for three quarters of the blades the graphics card runs the
vertex shader and throws the triangles away. On a full meadow that is about 80,000 blades, in every
frame.

There is a way between the two: ask *two* questions for each blade. Does the camera need it? Does a
shadow map need it? The finished program does that by now. **Stats** shows both numbers, under
**Coastal systems**: **Grass camera blades** and **Grass caster blades**.

</details>

<details>
<summary>What is still not right</summary>

- **Little grass is small grass here.** A blade whose number is only a little below the
  density is drawn smaller, so that it does not pop when you walk. Near the beach the
  density is small everywhere, so all blades there are. [Chapter 48](48-Grass-In-The-Coastal-Pipeline.md#ch48-grass-appearance) keeps the two apart:
  whether a blade grows, and how much of it you see.
- **The edge is not quite still.** The rule asks for the height and the slope of the ground
  *that is drawn*, and that changes a little when you walk. So at the edge of the beach a
  blade comes or goes.
- **It does not know what stands there.** It asks how dense the wood is, not where the trees
  are. Grass grows through trunks, houses and rocks.
- **The sea has one height.** Turn up **Wave energy**, and the waves run over the grass.
- **The waves do not know the beach.** They go into the sand as if it were not there. In the
  finished program you do not see that any more, because of [Chapter 43](43-Waves-To-The-Shore.md).
- **Far shadow maps draw it for nothing.** Each blade goes into every shadow map, also into
  the coarse ones, where it is thinner than a texel.

</details>

<details>
<summary>Where everything is in the code</summary>

| File | What is in it |
| --- | --- |
| `Source/PillowFort/Demos/Horizon/CoastalArea.h`, `Source/PillowFort/Demos/Horizon/CoastalArea.cpp` | The coast: it has the grass and the sea, chooses their numbers, and shows their panel |
| `Source/PillowFort/Demos/Grass/GrassField.h`, `Source/PillowFort/Demos/Sea/SeaSurface.h` | The two guests. The Grass demo and the Sea demo use the same two classes |
| `Shaders/Horizon/TerrainSurfaceMath.h`, `Shaders/Horizon/TerrainSurface.glsl` | Which ring, which cell, which triangle: the ground as it is drawn |
| `Shaders/Grass/IslandGrassRules.h` | Where grass may grow |
| `Shaders/Grass/GrassGenerateKernel.glsl` | Makes the blades. `PF_GRASS_ISLAND` turns the Grass demo's version into the island's |
| `Tests/TutorialHarness/CoastalPlacementTests.cpp` | The small test |

These are the files of the finished program. The later chapters on the grass and on the shore have
added to them. The files of your exercise are as this chapter left them.

</details>

---

## Exit check

- [ ] Your exercise ends with `PASS`, with `-Action Verify`.
- [ ] Go for the walk once more with the program of your exercise, and look at the grass
      near you. The rings of the ground move with you all the time, and no blade jumps from
      its place.
- [ ] In the finished program, choose another demo and come back. Resize the window. Change
      **Samples per pixel** from 4 to 1 and back. The grass and the sea are there each time.
- [ ] `--coast-grass 0`, then `--coast-sea 0`: each disappears alone, and the other stays as it was.
- [ ] In the Debug build the validation layer stays silent, with all of this.

Next: [42 — One Wind](42-One-Wind.md). It gives the island one wind, and begins with this grass.

You can also go on with the water first: [43 — Waves to the Shore](43-Waves-To-The-Shore.md) does not
need Chapter 42. After it, Chapters [46](46-Capturing-Grass-Clumps.md) to
[48](48-Grass-In-The-Coastal-Pipeline.md) come back to the grass of this coast.
