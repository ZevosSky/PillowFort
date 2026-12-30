# 40 — Forests to the Horizon

> **The finished program.** You work in it on this page. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Chapter 40's pages:** **1. Forests to the horizon** · [2. Five kinds of trees](ForestsFiveKindsOfTrees.md) · [3. Leaves that glow](ForestsLeavesThatGlow.md) ·
[4. The sky through a crown](ForestsTheSkyThroughACrown.md).

**Goal:** every slope of the island has its trees, as far as you can see. There are 549,161
of them, and nearly all are pictures: one square each, which always turns towards you. You
find out what such a picture has to hold, so that it looks right from every side and in any
light (section 1), who draws a tree when you come closer (section 2), and what the whole
forest costs (section 3).

**Form:** problems over the assembled reference. That is the finished program, on the branch
`reference-main`. You do not type it here. You start it, look, work things out, and write one
function in an exercise that is prepared for you.

### Checkpoint route

| Checkpoint | What you do | What you see |
| --- | --- | --- |
| 1, at the start | Switch the far forest off and on | Bare hills, and something else |
| 2, end of section 1 | Switch off one thing about the leaves | How much of the forest hangs on it |
| 3, in section 2 | Bring the change from picture to mesh close to you | What goes wrong at the border |
| 4, in section 2 | Write the function that decides | It goes right, and the check passes |
| 5, in section 3 | Let the program fly the same way twice, and measure | What the forest costs on your computer |
| **[Page 2](ForestsFiveKindsOfTrees.md):** 6 to 12 | Type three more trees into this program | Birches along the woods, beeches in groups, Scots pines by the sea |
| **[Page 3](ForestsLeavesThatGlow.md):** 13 to 20 | Let the sun through the leaves | The same woods, against the sun |
| **[Page 4](ForestsTheSkyThroughACrown.md):** 21 to 25 | Give the far trees their gaps back | A wood that is no longer made of balls |

**ROADMAP:** step 21+ — the `Horizon` demo grows.

**Prerequisites:** [Chapter 39](39-Plants.md), built and running, and steps 1–3 of
[Renderer convergence](RendererConvergence.md). (Its fourth step is for the ocean. You do not
need it here.) You meet again:

- from Chapter 39: a tree's three levels ([section 2](39-Plants.md#2-leaves-are-cards)), the
  tint that each plant has of its own ([section 3](39-Plants.md#3-cutting-them-out)), the
  smooth stand-ins that throw far shadows
  ([section 4](39-Plants.md#4-far-trees-cast-their-stand-ins)), alpha to coverage
  ([section 5](PlantsLeavesAtADistance.md#5-alpha-to-coverage)), a scale for each mip level
  ([section 6](PlantsLeavesAtADistance.md#6-leaves-that-thin-out));
- from Chapter 37: `lightAt` ([section 2](37-Objects-At-A-Distance.md#2-a-scene-of-the-demos-own)),
  height on the screen, and two borders in place of one
  ([section 5](ObjectsLevelsAndTrees.md#5-height-on-screen)), the trees' cells
  ([section 6](ObjectsLevelsAndTrees.md#6-where-the-forest-grows)), the pool of near trees
  ([section 7](ObjectsLevelsAndTrees.md#7-a-pool-of-near-trees)), shadows near you
  ([section 8](ObjectsShadowsAndTimers.md#8-shadows-near-the-camera));
- [Chapter 35, section 6](35-Seeing-Far.md#6-reversed-depth-in-the-frame) (reversed depth),
  [Chapter 19, section 2](19-Instancing-And-Indirect.md#2-two-ways-to-feed-per-instance-data)
  (one attribute for each instance),
  [Chapter 18, section 8](18-Anti-Aliasing.md#8-alpha-to-coverage-for-cutouts) (alpha to coverage),
  [Chapter 17, section 2](17-Shadows.md#2-the-lights-camera-fitted-to-what-you-can-see) (parallel
  rays), [Chapter 15, section 5](15-Materials-And-Textures.md#5-textures-on-the-gpu) (mip levels),
  [Chapter 12, section 10](12-Scene-Graph.md#10-culling-on-the-cpu) (boxes, and the six planes of
  the view) and [Chapter 10, section 9](10-Cameras-And-Depth.md#9-the-depth-buffer) (the depth
  test, before the fragment shader or after it).

---

## Start the finished program

Until now you saw only what you had typed. From here on, for a while, you work in the finished
program, which has every chapter in it. It stands in a folder of its own, your checkout of
`reference-main` ([Which checkout](../VulkanTutorial.md#choose-your-checkout)). Build it there
in Release, as you build your own
([Chapter 1, section 4](01-Environment-And-Build.md#4-getting-the-submodules)): in VS Code that
is **SandboxGame (Release)** and F5. Close the window again. From now on you start it in
PowerShell, in the same folder:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view Uphill --sky sun --msaa 4 --coast-grass 0 --crown-gaps 0
```

You stand on the beach and look up into the hills. (`--coast-grass 0` leaves out the grass
that later chapters have planted here. `--crown-gaps 0` shows the far trees as they were before
page 4 changed them. This page was written with them, so keep it as long as you read here.)

The first start takes about five seconds longer than the next ones. That is when the pictures
are taken. (If the log says `No heightmap:` or `No plants:`, the large files are missing. Run
`git lfs pull` in this folder, and build again.)

### Checkpoint 1: what else changes

A row of trees stands at the left, behind the meadow, and the sidebar hides it. So hold the
right mouse button in the scene, and turn to the left until the row stands free.

In the sidebar, under **Scene**, you find **Objects** in Horizon's panel. Untick **Far forest**
there, and tick it again. The hills lose their trees and get them back. That is one thing.

1. What else changes? Look at the row.
2. With the far forest on, two kinds of trees stand in it. What is the difference, and
   which ones are pictures? Decide by eye. Then tick **Show levels**. It paints every *mesh*
   in the color of its level, and does nothing to a picture.

<details>
<summary>Check your answers</summary>

1. Without the far forest these trees are smooth balls. With it they have branches and
   leaves. (The pictures show the view from the start, without the sidebar. The brown strips on
   the hills are the soil of the woods that are gone. Chapter 39 has laid it there.)

   ![From the beach at the Uphill viewpoint with the far forest off: on the left a band of trees that are smooth balls on sticks, in the middle a single tree with leaves. The hills behind them are bare, with brown strips where the woods stood.](images/40-uphill-far-forest-off.png)

   ![The same view with the far forest on: impostor trees cover every slope behind the near trees, out to the summits, with no gap between the two.](images/40-uphill-far-forest-on.png)

   The ball is LOD2, Chapter 39's coarsest level. With the far forest off, the pool of near
   trees draws alone, out to its 600 m `TREE_REACH`, and a few hundred metres away each tree
   is a ball. With the far forest on, `treeCameraLevel` stops at LOD1, the last level with
   real leaves. The balls only throw shadows then.

2. Some are thinner. You see their trunks, and the hills through their crowns. Those are
   meshes. The denser ones are pictures. So is everything on the hills behind them.

</details>

Now choose **Stats** in the sidebar. Under **Forest** it says **Impostors**, about
402,000 / 549,161. An **impostor** is somebody who pretends to be somebody else. Here it is a
square that pretends to be a tree. The island has 549,161 trees, and about 402,000 of them
lie in the direction in which you look. (**Mesh trees** counts the trees that are meshes now,
on every side of you.)

**Work it out:** an oak has 3,938 triangles at LOD1. How many is that for the whole island,
if every tree is a mesh? And how many, if every tree is a square?

<details>
<summary>Check your answer</summary>

More than two thousand million, in every frame, against 1.1 million. And it would be for
nothing: in this window more than half of the trees before you are less than a pixel high.

</details>

Then go back to **Scene**, and choose **Aerial** in the list **Viewpoint**. You are in the
air, and the nearest tree is a kilometre away. So everything that looks like a tree down
there is a picture, two triangles each. And it looks right from here as well. How can that
be? That is what section 1 is about.

---

## 1. A Picture That Is Still A Surface

Suppose you take one photograph of an oak, from the side, on a sunny afternoon, and that goes
onto all the squares. **Predict:** what do you see

1. when you look down from **Aerial**?
2. when you fly once round a tree, while the sun stays where it is?
3. where a tree stands on a steep slope, and where two trees reach into each other?

<details>
<summary>Check your answers</summary>

1. The square turns towards you. So you look down, and see an oak from the side, as if
   somebody had cut it down.
2. The sunny side of the photograph turns with you. It is always at the left, wherever you are.
3. The square is flat. The ground cuts it off along a straight line. And of the two trees, one
   lies wholly before the other, like two sheets of paper. No branch of the one reaches into the
   other.

</details>

> **Jump:** until now a texture was what a surface *looks like*. From here on it is a list of
> what is *there*. What it looks like is worked out from that, in every frame.

<a id="ch40-bake-a-surface-contract"></a>

### Attempt CH40-bake-a-surface-contract: what one texel has to hold

Each kind of tree is taken from many sides, once. After that the shader has nothing but these
pictures. There are two for each side, and a texel has four bytes. So you have **eight numbers
from 0 to 255** for what is at one place. Decide which.

- The sun may stand anywhere when the picture is used.
- One oak serves for 464,794 trees. Each is turned by another angle, has another tint, and is
  0.8 to 1.2 times as large.
- Where a tree stands on a slope, the ground has to cut it where it would cut the mesh.
- The picture of an oak is 20 m wide, and nine tenths of it are air.

Write down for each number what it says, in which space (the world's, the tree's own, the
camera's), and how it fits into 0 … 255.

**Acceptance:** take one texel, and answer from its eight numbers alone. Is anything there?
How bright is it, if the sun stands behind it? And of two leaves in the same picture: which one is
nearer to you, and by how many metres?

**Transfer:** one of these oaks is turned by 90° and is 1.2 times as large. Nobody takes new
pictures for it. What has to be turned, and which way? What has to be multiplied?

<details>
<summary>Hint 1: leave out what changes</summary>

Begin with the first point. If the light of the sun is in the picture, it is wrong an hour later.
So what do you keep in its place, from which the shader can work out the light by itself? Then ask
the same about the turn, the tint, the size and the slope.

</details>

<details>
<summary>Hint 2: what the light asks for</summary>

What does the shader of a near leaf need to know about a point: for its color, and for `lightAt`?
And what got lost when three dimensions became a picture?

</details>

<details>
<summary>Hint 3: minus one, and ten metres</summary>

The parts of a direction lie between −1 and 1. A point of this oak lies between −10 m and
+10 m of its middle. A byte holds neither, unless you shift it and make it smaller or larger.

</details>

<details>
<summary>Worked solution: two pictures for each side</summary>

| Picture | Red, green, blue | Alpha |
| --- | --- | --- |
| `colors` | the color of the leaf or the bark, linear, without any light | 255 if there is something, 0 if there is not |
| `normals` | where the surface faces: each part of the normal, times 0.5, plus 0.5 | how far it stands in front of the tree's middle: metres, divided by the width of the picture, plus 0.5 |

All of it is meant in the tree's own space, with the middle of the tree as the origin.

So the alpha of the first says whether anything is there. If the sun stands behind it, the
normal points away from the sun, and only the light of the sky is left. (A leaf also lets some
light through. That is [page 3](ForestsLeavesThatGlow.md).) A leaf of the oak with a
depth of 182 stands (182 / 255 − 0.5) · 20 m = 4.3 m in front of the middle. One with 131 stands
0.3 m in front of it. So the first is 4 m nearer to you. One step is 8 cm.

The tint is not in it, because each tree has another one. (The shader works it out from the place
where the tree stands, as for a near one.) It has no roughness, because `lightAt` does not ask for
one. And whatever stands behind the first leaf is lost.

(Two numbers would do for the normal, as in Chapter 22. Then one of the eight would be free.)

**The transfer.** The way to your eye is turned *back* by 90°, into the tree's own space.
There the pictures are chosen and read. The normal that comes out is turned *forward* by 90°,
before the light. Every length out of the picture is multiplied by 1.2.

</details>

### How the pictures are taken

`bakeImpostorAtlas` in `ImpostorBaker.cpp` does it on the CPU, at the first start. It takes the
mesh of LOD1, because that is what a picture will stand in for. It looks from eight azimuths
and seven elevations. (The **azimuth** says from which side, all round the trunk. The
**elevation** says how far from above or from below.) The azimuths are 45° apart. The
elevations are -65, -40, -15, 10, 35, 60 and 85 degrees. Those below zero are for trees that
stand above you on a hill. The rays are parallel, as the sun's are in Chapter 17. In each
texel the nearest thing counts that is not a hole in a leaf.

That makes 56 pictures of each tree, 128 × 128 texels each. The program takes them of five
trees: the oak, the pine, and three that stand in the wood only when you ask for them
([page 2](ForestsFiveKindsOfTrees.md)). They are the 280 **layers** of one image. A second image has the
normals and the depth.

**Work it out:** why 280 layers, and not one large image with 280 pictures side by side? Think
of the smallest mip level.

<details>
<summary>Check your answer</summary>

There each picture is one single texel, and a linear sampler blends it with the texels beside
it. Your oak would get something of a pine. A layer has nobody beside it.

</details>

**Work it out:** which pictures does an eye need? You stand below an oak on a hill. The way
from the oak to your eye goes down by 20°, and its azimuth in the world is 90°. This oak is
turned by 22.5°. Which pictures are nearest, and how much do you take of each?

<details>
<summary>Check your answer</summary>

In the tree's own space the azimuth is 90° − 22.5° = 67.5°. That is halfway between 45° and
90°. And −20° is four fifths of the way from −40° to −15°. So it takes four pictures: 10 % of
each of the two from −40°, and 40 % of each of the two from −15°.

All round the trunk there is no end: between 315° and 360° you blend the pictures from 315°
and from 0°. Upwards there is one. Straight above the tree only the last row is left, 85°.

(`impostorViewBlend` in `ImpostorMath.h` is this calculation. The shader has it once more.)

</details>

### From the square into the tree

Four pictures from four directions, and you look from a fifth one. **Work it out:** a leaf
stands 4.3 m in front of the trunk. In one of the pictures it is right before the trunk. You
look from 22.5° beside that picture's direction. How far beside the trunk do *you* see the
leaf, in metres, and in texels of 16 cm?

<details>
<summary>Check your answer</summary>

4.3 m · sin 22.5° = 1.6 m, so ten texels. In each of the four pictures it lies at another
place, and in none of them where you see it. If you blend them as they are, you get four faint
leaves.

</details>

That is what the depth is for. The shader follows your ray from the square into the tree,
until it meets what the picture says is there. **Write it**, on paper: `p` is a point of the
square, `e` the direction to your eye, `v` the direction from which the picture was taken, and
`d` the depth that the picture has, in metres. All are meant in the tree's own space. For
which `t` does the point `p + t · e` have the depth `d`? And what is the catch?

<details>
<summary>Check your answer</summary>

The depth of a point is how far it goes along `v`. So `(p + t · e) · v = d`, and

$\displaystyle t = \frac{d - p \cdot v}{e \cdot v}$

The catch: you have to read `d` where the ray *ends*, and that is what you are looking for. So
the shader guesses. It reads `d` where the ray starts, goes that far, reads again there, and
corrects itself. In `viewSample` in `Impostor.frag.glsl`, for each of the four pictures:

```glsl
    vec3 reconstructed = point;
    vec2 uv;
    for (uint iteration = 0u; iteration < 2u; ++iteration)
    {
        uv = vec2(0.5 + dot(reconstructed, right) / diameter, 0.5 - dot(reconstructed, up) / diameter);
        float depth = (texture(normalsDepth, vec3(uv, layer)).a - 0.5) * diameter;
        float travel = (depth - dot(point, direction)) / max(dot(eyeDirection, direction), 0.2);
        reconstructed = point + eyeDirection * travel;
    }
```

(The 0.2 is a safety net, for a picture that you see almost from its edge. There a small error in
the depth would throw the point far away. With 56 directions it never comes to that.)

</details>

What comes out is a point, a color and a normal. The normal is turned into the world, and
`lightAt` lights it like every mesh, with the same sun and the same sky. The color gets the tint
of this tree, and the haze lies over all of it. And the depth of the *point* goes into
`gl_FragDepth`, not the depth of the square. So the ground cuts the tree where it would cut
the mesh, and the branches of two trees reach into each other again.

### Down to one texel

Each picture has all its mip levels, from 128 × 128 to 1 × 1. They are needed: at 490 m an oak
is 15 pixels high, in a window with 720 lines, and one pixel is five texels wide.

**Work it out:**

1. Four texels become one. The first is a leaf, (21, 38, 9), with the alpha 255. The other
   three are air, (0, 0, 0), with the alpha 0. What are the four numbers of the new one?
2. From the side, the oak covers 1,778 of the 16,384 texels. Which alpha does the very
   last texel of this picture have? And how far away is an oak whose picture is one pixel wide?

<details>
<summary>Check your answers</summary>

1. (21, 38, 9), with the alpha 64. A quarter of it is leaf, and that is what the alpha says.
   Air has no color. So the mean asks each texel how much of it is there, and weighs its color
   with that, and its normal and its depth as well. The plain mean, (5, 10, 2), would give
   every far tree a black rim.
2. 1,778 / 16,384 is about a tenth, so 28 of 255. And 20 m are one pixel at 12.5 km. That is
   not rare here. From the beach, half of all the trees in view are farther away.

</details>

### Checkpoint 2: a tenth of a pixel

In the list **Viewpoint** choose **Far forest**. You are 1,000 m above the sea, and the island
lies 3 to 15 km before you.

Open **Plants**, below **Objects**. There you find **Alpha to coverage**. With it, a tree
may be a *part* of a pixel. Without it, a pixel is tree or it is not, and the border is at
one half, 128 of 255. These are the largest alphas in all of the oak's pictures. (Up to
level 5 the shader multiplies them by a scale first, as Chapter 39 did with its leaves.
Levels 6 and 7 have none.)

| Level | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Texels across | 128 | 64 | 32 | 16 | 8 | 4 | 2 | 1 |
| Largest alpha | 255 | 255 | 255 | 255 | 247 | 178 | 48 | 28 |

**Predict:** you untick it. From which distance on is there no oak any more? (In a window with
720 lines an oak's picture is 4 pixels wide at 3.1 km.) Then do it.

<details>
<summary>Check your answer</summary>

At level 5 each oak still has texels above the border, at level 6 none. So somewhere between 3.1 km
and 6.2 km each oak goes out. The near part of the wood stays, with hard edges. The far part is
gone. Tick it again, and a fine grain of trees goes up to the last hill.

With **Alpha to coverage** on, the shader softens this cut up to level 5. Between level 5 and level
6 it changes to something simpler: the alpha *is* the share of the pixel.

(With one sample for each pixel, `--msaa 1`, there are no shares. There the far part is
always missing. And how four samples show a share of a tenth is up to the graphics card. So
the grain looks a little different on each.)

</details>

### Kept in a file

About five seconds are long, if you start a program twenty times a day. So the pictures are kept in
`DerivedData/impostors-63592856c6d73f7a.bin`, beside the program. The 16 digits are a
**hash**: one number, made of everything that the pictures were made from. That is the meshes,
the materials, and the pictures of leaves and bark.

**Work it out:** which of these needs new pictures? And does the program notice?

1. Somebody makes the leaves a little darker. Not one triangle changes.
2. The computer crashed, and the second half of the file is missing.
3. You find a mistake in the function that makes one texel of four, and repair it.
4. You let twice as many trees grow.

<details>
<summary>Check your answers</summary>

1. Yes, and it notices. Other leaves make another number, and there is no file with that name.
2. Yes, and it notices. The size has to fit, and the file holds a second number, made of all
   its own bytes.
3. Yes, and it does **not** notice. The number is made of the leaves, not of your code. For
   that there is `IMPOSTOR_BAKE_VERSION`, which goes into the number, too. Whoever changes the
   code has to raise it by hand. (`--impostor-rebake 1` makes the file anew, but only on your
   own computer.)
4. No. A picture shows one tree. Where they all stand is in another file, `forest-….bin`.

</details>

The program tells you in its log what it did. On a laptop it was `Impostor bake: generated`
and 5.3 seconds the first time, and `Impostor bake: cache` and 0.3 seconds from then on.

---

## 2. Exactly One Owner

Far away a tree is a picture, near you it is a mesh. Two parts of the program know it.
`Impostors` has the list of all 549,161 trees. `Props` has the meshes, Chapter 37's pool.

**Work it out:** suppose each of the two decides for itself. `Impostors` draws the picture of
every tree farther than 525 m, and measures to the middle of the tree. `Props` draws the mesh
of every tree nearer than 525 m, and measures to its foot. What do you see at the border when
you look down on a wood? And what when you look up at one, from the beach?

<details>
<summary>Check your answer</summary>

From above, the middle is nearer than the foot, for example 523 m against 528 m. That is too
near for the picture and too far for the mesh. Nobody draws this tree. From below it is the
other way round, and both draw it.

</details>

So only one may decide, and the other has to ask. `Impostors::Update` decides, in every frame.
`Props` asks for each of its trees, `UsesMesh(cell)`, and hides the mesh if the answer is no.

(In your own program a tree shrinks away between 500 and 600 m, so that nobody sees it vanish.
That is gone here. Before a mesh would vanish, the picture has taken over.)

### The exercise: `ch40-impostors`

The function that decides is yours to write, in a copy of the whole program as it was when this
chapter was written. A script makes the copy and builds it. It needs PowerShell 7, which is
newer than the one that comes with Windows. (It is installed with `winget install --id
Microsoft.PowerShell --source winget`, and started with `pwsh`.) In the folder of the finished
program:

```powershell
.\Tests\TutorialHarness\Stages\Invoke-LearningStage.ps1 -Stage ch40-impostors -Variant Starter -Configuration Release -ReuseNativeDependencies -ExpectIncomplete
```

This takes some minutes, because the whole engine is built once more. Then two small programs
check it, and its window opens for a moment. At the end stands `PASS`. You have not written
anything yet, but `-ExpectIncomplete` says that you know. So here `PASS` means: one check has
failed, the one that waits for you. (Your graphics card is no RTX? Then add `-Gpu` and a part
of its name. [Working a prepared exercise](ReferenceSolutions.md#working-a-prepared-exercise)
explains the rest of the script.)

If it stops with `Stage source already exists`, you have a copy from an earlier time. Rename its
folder, `Starter`, and start the line again.

The copy is in `Build/LearningStages/ch40-impostors/Starter/Source/`. In *that* folder, open
`Source/PillowFort/Demos/Horizon/ImpostorMath.h`. This is what is left of the function:

```cpp
inline bool selectTreeMesh(float distance, bool wasMesh)
{
    (void)wasMesh;
    return distance < 525.0f; // Exercise: preserve ownership while inside the overlap.
}
```

It answers one question: does the mesh draw this tree now? `wasMesh` says whether the mesh
drew it in the last frame. So far nobody looks at that.

### Checkpoint 3: the border, close up

525 m away an oak is 14 pixels high. That is too small to see what goes wrong. So bring the
border close to you: write `60.0f` in place of `525.0f`. Build again, with the same line, but
with `-Action Build` in place of `-ExpectIncomplete`. (If it says `Stage engine compilation
failed`, you will find the compiler's own words in
`Build/LearningStages/ch40-impostors/Starter/Evidence/Release/PillowFortEngine-build.log`.) Then
start the program of the exercise:

```powershell
& ./Build/LearningStages/ch40-impostors/Starter/Source/Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view Wood --sky sun --msaa 4
```

Press **Hide tools** at the top, because the sidebar hides one of the trees. Then click into the
scene. The oak nearest to you stands at the left. Watch the next two: one behind it, a little to
its right, and one just right of the middle of the picture. They are 63 and 64 m away. Tap
**W**, then **S**, then **W** again. (You fly 50 m in a second, so a short tap is enough.)

1. What do the two do? What would you see if you hovered here, and swayed a little?
2. Which of the two looks is the picture, and what gives it away?
3. Fly round one of them, with **A** and the mouse, always about 70 m away. How does the crown
   change on the way from one azimuth to the next?

<details>
<summary>Check your answers</summary>

1. They jump from one look to the other, with every tap. If you swayed, they would flicker.
   At 525 m it is the same, only smaller. At the viewpoint **Forest floor**, about 20 trees around
   you change with every 5 m forward or back.
2. The one that you see from farther away. It is softer: one of its texels is one and a half
   pixels wide here.
3. Between two azimuths it is blended from two pictures, each with its gaps at other places. So
   the small gaps close, and the leaves run into each other. At the next azimuth the crown is
   clear again.

</details>

<a id="ch40-stable-handover"></a>

### Attempt CH40-stable-handover: a tree that stays what it is

Write `selectTreeMesh`, so that a tree near the border does not flicker when you sway.

- `distance` is measured once for each tree, from your eye to the middle of its picture.
- `wasMesh` is what this function itself said about this tree one frame ago.
- A tree that you come close to has to become a mesh. One that you fly away from has to become a
  picture.
- For a first look, choose your numbers for the two oaks. They are 63 and 64 m away, and a short
  tap moves you by 5 to 10 m.

**Acceptance:** first on paper. You hover near the border, and sway ten times, 5 m forward and 5 m
back. How often does a tree change? Then you fly 100 m away from it. Does it still become a
picture? After that, Checkpoint 4.

**Transfer:** you stand in the middle of a wood. You choose **Aerial**, and are a kilometre
above it. While you are there, `Update` does not even look at trees that are neither near you
nor in view. Then you come back. What *should* `wasMesh` say about such a tree? What would it say
if the program kept a yes or a no for each of them? And what would you keep in its place?

<details>
<summary>Hint 1: the same distance, twice</summary>

You fly towards a tree, and it is 75 m away. Later you fly away from it, and it is 75 m away once
more. Does the answer have to be the same?

</details>

<details>
<summary>Hint 2: two questions</summary>

A tree that is a mesh asks: am I far enough away to become a picture? A tree that is a picture
asks: am I near enough to become a mesh? The two may compare with different borders.

</details>

<details>
<summary>Hint 3: one line is enough</summary>

First choose the border, by `wasMesh`. Then compare once. "Nearer than this border" is the
answer in both cases.

</details>

<details>
<summary>Worked solution: <code>selectTreeMesh</code></summary>

```cpp
inline bool selectTreeMesh(float distance, bool wasMesh)
{
    return distance < (wasMesh ? TREE_MESH_EXIT : TREE_MESH_ENTER);
}
```

It has two borders. The names are a few lines above, in the same file. The enter distance is 490 m
and the exit distance is 560 m. For the first look, `60.0f` and `90.0f` stand in their place.

On paper: a tree changes once at most. After that you would have to move 30 m until it changes
back, and with the program's own numbers 70 m. That is more than any swaying. And when you fly
away, it becomes a picture at 90 m, or at 560.

Say a tree is 570, 525, 480, 525 and 570 m away, one after the other. Then it is a picture, a
picture, a mesh, a mesh and a picture. Twice it is 525 m away, and the answer is another one. It
depends on where you come from, and the distance alone does not tell that.

**The transfer.** It should say no: the tree is a picture until somebody decides anew. A kept yes
would still be a yes. (That does harm. If such a tree throws a shadow into your view, each of the
two leaves it to the other.) So for each tree the program keeps a number, `meshFrame`: the last
frame in which it was a mesh. `wasMesh` is only true if that was the frame before. A tree that
nobody asked about has an old number, and nobody has to go through the list and tidy up.

</details>

### Checkpoint 4: they stand still

Close the program, write your function, build, and start it once more. The two oaks change once at
most. After that they stay as they are, however often you tap.

Then put the program's own two borders in, `TREE_MESH_ENTER` and `TREE_MESH_EXIT`, and let the
script check:

```powershell
.\Tests\TutorialHarness\Stages\Invoke-LearningStage.ps1 -Stage ch40-impostors -Variant Starter -Configuration Release -ReuseNativeDependencies -Action Verify
```

It has to end with `PASS` again, and this time nothing may fail. If the word is missing: the
script names a folder behind `Evidence:`. In its `TutorialImpostorTests.log` a line begins with
`FAIL:` and says what is wrong. (`-Variant Solution`, without the last switch, makes a second
copy, with the finished function.)

At **Forest floor** 11 trees change with your first 5 m now. And then none, as long as you only
sway.

**Work it out:** the pool of meshes, which reaches at least 592 m from the camera on every side,
has 76 × 76 places. When a tree is too far away, another one gets its place. What would you see
if the outer border were 650 m, and not 560?

<details>
<summary>Check your answer</summary>

You fly away from a tree. It is a mesh, and up to 650 m it stays one. But at about 600 m the
pool gives its place away. There is no mesh any more, and nobody draws a picture, because the
mesh still has the tree. It vanishes, and comes back at 650 m. So both borders have to lie
inside the pool.

</details>

Here are the 56 directions of section 1, and the two borders:

![Above, the 56 baked directions of one species, 8 azimuths 45 degrees apart on each of 7 elevation rows from -65 to 85 degrees, drawn at their true spacing on the sphere: neighbours on the 85 degree row are about 4 degrees apart, on the 10 degree row about 44. Below, the handover by distance: a mesh tree stays a mesh until 560 m, an impostor becomes a mesh only inside 490 m, between the two a tree keeps last frame's owner, and the near pool reaches at least 592 m in every direction, inside its 600 m TREE_REACH.](images/impostor-views-and-handover.svg)

---

## 3. A Forest Within A Measured Budget

Two triangles for a tree: is the forest free now?

**Work it out:** how many draw calls do the 402,000 squares of Checkpoint 1 need? And where
does the vertex shader get their corners from?

<details>
<summary>Check your answer</summary>

One: `vkCmdDraw(commandBuffer, 6, count, 0, 0)`. A tree is an *instance*. Its 32 bytes (place,
size, turn, kind) come from a vertex buffer that goes on by one for each instance. The six
corners are in no buffer. The vertex shader makes them out of `gl_VertexIndex`, puts the tree
on the ground, and turns the square towards you. All squares read the same two images.

</details>

So the call costs nothing. What is left? Somebody has to find the trees that are in view, in every
frame. Each square starts a fragment shader that reads four pictures, each of them more than once.
And then there are the shadows.

**Work it out:** may the square be drawn into the shadow map, too?

<details>
<summary>Check your answer</summary>

No. It turns towards *you*, and not towards the sun. If the sun is at your side, it sees the
square from the edge, and its shadow is a line that turns when you move.

So Chapter 39's smooth stand-in throws it, as for all trees more than 66 m away: the ball of the
oak, the two cones of the pine. For a tree that is a mesh `Props` brings it, for a picture
`Impostors::CollectCasters` does. **Stats** calls these **Far casters**. There are also trees
among them that you do not see, because their shadows may be in view.

You will seldom see one of these shadows. All shadows end 250 m before you, and a picture stands
at least 490 m away. So its shadow reaches you only when the sun is low, or when the tree stands
high above you. And on the far hills no tree throws a shadow at all.

</details>

<a id="ch40-measure-the-whole-forest"></a>

### Attempt CH40-measure-the-whole-forest: what the forest costs

Find out what the far forest costs on *your* computer, and where. The finished program can fly by
itself, always the same way, and write down its times. These flags do it:

| Flag | What it does |
| --- | --- |
| `--horizon-route forest-run` | Flies through the wood, 3 m above the ground, 600 m to one side and 600 m to the other, in 20 seconds |
| `--far-forest 0` | Leaves the pictures out |
| `--benchmark file.csv` | Writes one line of times for each frame. It needs `--frames` |
| `--frames 1320`, `--warmup 120` | Stops after so many frames. The first 120 do not count |
| `--fixed-dt 0.016666667` | Makes all steps of the flight equal, however fast your computer is |
| `--present immediate` | Does not wait for the screen |

- Make a table with two columns, with the far forest and without. These rows you know from
  **Stats**: on the CPU **Forest visibility**, **Props update** and **Far casters**, on the
  graphics card **Shadows and lean pass** (the lean pass belongs to Chapter 56), **Objects** and
  **Far forest**. Add the whole frame, on each of the two. (The graphics card's stands in the file,
  and in **Stats** under **Frame**. The CPU's bar there leaves out the waiting. So take the whole
  frame of the CPU from the file, from the column `cpu_wall_ms`.)
- Before you measure, write into each row what you expect without the forest: less, the same, or
  more?
- The flight has about 1,200 frames, so each row has about 1,200 numbers. Decide which one or two
  of them you write down.
- **Atlas image**, **CPU placement** and the time of the first start are no part of a frame.
  Write them beside the table.

**Acceptance:** you do all of it twice. The numbers of the graphics card agree to a few percent.
Those of the CPU swing more, up to a third, because it has other work to do as well. For each row
you can say why the forest changes it, or why it does not. And you can say what this comparison
does *not* tell you.

**Transfer:** somebody wants pictures with 256 × 256 texels. What does that do to the memory,
and from where would you see it? And what if there were only four azimuths, and not eight?

<details>
<summary>Hint 1: what else is different</summary>

Think of Checkpoint 1. Without the far forest, the near trees are not the same, either.

</details>

<details>
<summary>Hint 2: the columns of the file</summary>

The first line of the file names them. `cpu_forest_visibility_ms`, `cpu_props_update_ms` and
`cpu_forest_casters_ms` are the CPU's three. `gpu_pass_0_ms` are the shadows, `gpu_pass_4_ms`
the objects, `gpu_pass_6_ms` the far forest. The whole frame is `cpu_wall_ms`, and on the
graphics card `gpu_render_ms`.

</details>

<details>
<summary>Hint 3: two numbers out of 1,200</summary>

Sort the numbers of a row. The one in the middle, the **median**, is an ordinary frame. The one
below which 95 % of them lie tells you about the bad ones, and those are what you feel as a
jerk. A mean would mix the two.

</details>

<details>
<summary>Worked solution: one flight, twice</summary>

```powershell
foreach ($forest in 1, 0) {
    & ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
        --demo Horizon --horizon-route forest-run --sky sun --clouds 0 --coast-grass 0 --crown-gaps 0 `
        --width 1920 --height 1080 --msaa 4 --present immediate --fixed-dt 0.016666667 `
        --frames 1320 --warmup 120 --far-forest $forest --benchmark forest-$forest.csv
}
```

And this turns a file into two numbers for each row:

```powershell
foreach ($forest in 1, 0) {
    $rows = Import-Csv forest-$forest.csv
    foreach ($column in 'cpu_forest_visibility_ms', 'cpu_props_update_ms', 'cpu_forest_casters_ms',
                        'gpu_pass_0_ms', 'gpu_pass_4_ms', 'gpu_pass_6_ms', 'cpu_wall_ms', 'gpu_render_ms') {
        $sorted = @($rows.$column | ForEach-Object { [double]$_ } | Sort-Object)
        '{0}  {1,-26} median {2,7:N2}   95 % below {3,7:N2}' -f $forest, $column,
            $sorted[[int](0.5 * $sorted.Count)], $sorted[[int](0.95 * $sorted.Count)]
    }
}
```

This is one laptop, with an RTX 4060, on this flight. It was measured when the chapter was
written, before there was grass or wind on the island, so yours will be different. The right
column is not measured. It is what the code lets you expect:

| Row | With the forest: median, 95 % below | Without it |
| --- | --- | --- |
| Forest visibility | 1.9 ms, 2.6 ms | almost nothing: `Update` returns at once |
| Props update | 0.8 ms, 1.4 ms | a little more: it goes over all places of the pool either way, and now it has to find the ground under each tree by itself |
| Far casters | 0.8 ms, 1.4 ms | almost nothing: it brings only the stand-ins of trees that are pictures |
| Shadows | 0.7 ms, 0.9 ms | about the same: they end 250 m before you, where the trees are meshes either way |
| Objects | 1.1 ms, 2.8 ms | less, although there are more meshes: the far ones are balls again, with 56 triangles each |
| Far forest | 1.5 ms, 1.6 ms | almost nothing |
| Whole frame, CPU | 12.0 ms, 16.8 ms | less |
| Whole frame, graphics card | 5.1 ms, 6.2 ms | less |

Beside the table: 18.7 MiB for the pictures of two trees. (Today **Stats** says 46.7, for five:
[page 2](ForestsFiveKindsOfTrees.md).) For the list of trees 71 MiB when it has just been made, and 57 when it
comes out of its file. And about five seconds more for the first start.

What it does not tell you: that anything became *faster*. The two flights do not show the same
picture. The difference is the price of the forest. And a part of that price stands in the row
**Objects**, where you would not look for it.

**The transfer.** Four times the memory: nearly 80 MB for two trees, and nearly 200 for five.
And you would see it nowhere: at 490 m,
nearer than any picture ever is, one pixel is as wide as five of today's texels, and it would be
as wide as ten of the new ones. Even in a window with 2,160 lines it is wider than one of
today's. With four azimuths, half of the memory. But then the next picture is up to 45° away,
and the leaf of section 1 lies 3 m beside its place, not 1.6. The time stays about the same,
because each pixel still reads four pictures.

</details>

### Checkpoint 5: your own numbers

All rows of your table are filled, twice. Two questions are left. They are about work that you do
not see in the picture.

### A box for every tree

Whether a tree is in view is not asked of the tree but of a box, one in which its square always
fits. The first version of this program worked these boxes out in every frame, for all trees near
you or in the direction in which you look. At **Village** those are 304,000, and it took 38 of the
44 ms of a frame, on the same laptop. In Debug it was 1.1 of 1.2 *seconds*.

**Work it out:**

1. Which of these change from one frame to the next, while you fly? Where a tree stands. How large
   it is. How wide its picture is. How high and how low the ground of the island goes. The six
   planes round your view.
2. The trees stand in 1,311 groups, 32 × 32 cells each, and a group has a box of its own. What do
   you know about its trees if this box is wholly out of view? And if it is wholly in view?

<details>
<summary>Check your answers</summary>

1. Only the planes. So the boxes are worked out once now, in `RebuildBounds`, and after that only
   compared with the planes. (Such a box is as high as the whole island. The ground under a far
   tree is drawn with larger triangles than under a near one, so it rises and sinks a little while
   you fly. This way the box never has to follow.) The price is memory. Each tree has two of them,
   one for its picture and one that has room for its shadow's stand-in as well. That is 2 · 28
   bytes, and 31 MB for all.
2. Out of view: none of them is in view. Wholly in view: all of them are. In both cases nobody has
   to ask a single tree. Only at the edge of the view each tree is asked for itself, and at
   **Village** that leaves 21,000 of the 549,161.

Together the two make 2 ms of the 38. (The second did not always help. At the viewpoint **Far
forest** no group was wholly in view, because the boxes were as high as the island and reached over
the upper edge of the picture. So 294,000 trees were asked, and it took 7 ms. Now the finished
program cuts each group's boxes down to the ground that is there, and asks 69,000.)

</details>

### What the graphics card cannot skip

**Work it out:** a hill hides thousands of squares. The ground is drawn before them, so the depth
of the hill is there already. If the squares were meshes, the graphics card would find that out
*before* it runs the fragment shader, and would not run it. Why can it not do so here?

<details>
<summary>Check your answer</summary>

Because the shader writes the depth itself. Nobody knows it before the shader has run. So each
pixel of each hidden square reads its four pictures, and is thrown away after that.

There is a way out, and this program does not take it. A shader may promise that its depth is
never *nearer* than that of the square: `layout(depth_less) out float gl_FragDepth;` (less,
because the depth runs the other way here). If the square itself is hidden, the graphics card
can skip it again. But for that the square would have to stand in front of the whole tree, and
not in its middle.

</details>

<details>
<summary>What is still not right</summary>

- **Near and far do not match.** The pictures are denser than the meshes beside
  them (Checkpoint 1). The two borders stop the flicker. They do not hide the one change that is
  left. [Page 4](ForestsTheSkyThroughACrown.md#17-what-is-wrong-behind-the-line) finds out why, and mends it.
- **One leaf deep.** A picture knows the first leaf on each ray, and nothing behind it. Where you
  look from between the azimuths, the shader guesses.
- **The directions are not spread evenly.** Neighboring views on the 85 degree row are about 4
  degrees apart, on the 10 degree row about 44. An *octahedral* layout, like Chapter 22's for
  normals, would spread the same number of pictures evenly.
- **Two trees in one pixel.** If each covers half of it, the graphics card may give both the same
  two samples. Then they cover half together, and not three quarters. The near leaves have a
  remedy for that (**Decorrelate coarse samples**, in Chapter 39). The pictures get one on
  [page 4](ForestsTheSkyThroughACrown.md#18-whose-samples).
- **Dark colors in few steps.** The colors are linear, with 8 bits. The blue of an oak leaf is 9
  of 255, and one step is a tenth of that.
- **Two kinds of material only.** The pictures are made for bark and leaves that are matte.
  `bakeImpostorAtlas` says no to a material with a normal map.
- **They do not move.** [Chapter 56](56-Everything-Bends.md) lets the near trees bend in the wind.
  Past about 450 m the forest stands still.
- **The CPU writes the list.** At **Village** 292,000 trees are in view, with 32 bytes each: 9.4 MB
  in every frame. Chapter 26 let the graphics card choose its grass by itself. That would work
  here, too.

</details>

<details>
<summary>Where everything is in the code</summary>

| File | What is in it |
| --- | --- |
| `Source/PillowFort/Demos/Horizon/ImpostorBaker.h`, `Source/PillowFort/Demos/Horizon/ImpostorBaker.cpp` | Takes the pictures, makes their mip levels, and keeps them in a file |
| `Source/PillowFort/Demos/Horizon/ImpostorMath.h`, `Shaders/Horizon/ImpostorTypes.h` | The directions, which pictures an eye needs, and who draws a tree |
| `Source/PillowFort/Demos/Horizon/Impostors.h`, `Source/PillowFort/Demos/Horizon/Impostors.cpp` | All the trees of the island: which are in view, which are pictures now, and their draw |
| `Shaders/Horizon/Impostor.vert.glsl`, `Shaders/Horizon/Impostor.frag.glsl` | Turns the square towards you; finds the leaf that a pixel sees, and lights it |
| `Source/PillowFort/Demos/Horizon/ForestPopulationCache.h` | Keeps the list of trees in a second file |
| `Source/PillowFort/Demos/Horizon/ForestCulling.h` | Is a tree in view? (section 3) |
| `Tests/TutorialHarness/ImpostorTests.cpp` | The checks that your exercise has to pass |

</details>

---

## Exit check

- [ ] Your exercise ends with `PASS`, with `-Action Verify`.
- [ ] `--horizon-route edge-sweep` flies towards a wood and back again, 340 m in 6 seconds, through
      both borders. Tick **Show levels**: the painted trees are the meshes. None is missing, none
      flickers, and each changes once on the way there, and once on the way back.
- [ ] `--horizon-route aerial-orbit` flies once round a wood in 24 seconds, high above it. So each
      picture goes through all azimuths. No tree jumps, not even where 315° goes over into 0°.
- [ ] Delete the folder `DerivedData` beside the program, and start it twice. The log says
      `generated` the first time and `cache` the second. The forest is the same both times.
- [ ] In the Debug build the validation layer stays silent, with `--msaa 1` and with `--msaa 4`,
      when you resize the window, and when you choose another demo and come back. (Its first start
      takes about a minute. It takes its own pictures, and Debug code is slow at that.)

## Sources

- Eric Risser, [True Impostors](https://developer.nvidia.com/gpugems/gpugems3/part-iv-image-effects/chapter-21-true-impostors),
  *GPU Gems 3*, chapter 21: a picture with a depth, into which each pixel follows a ray. The
  method there is another one (it casts the rays through a volume, and does not blend pictures
  from fixed directions).
- What the sources of these chapters do not cover:
  [Concept sources](ConceptSources.md#far-view-composition-and-optional-continuations).

Next in this chapter: [page 2, five kinds of trees](ForestsFiveKindsOfTrees.md).

Next without page 2: [41 - Grass on the Island](41-Grass-On-The-Island.md).
