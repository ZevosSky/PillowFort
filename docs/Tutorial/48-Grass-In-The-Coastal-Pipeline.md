# 48 — Grass In The Coastal Pipeline

> **The finished program.** You work in it on this page. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Goal:** in Chapter 47 a flat meadow learned to draw its far clumps as pictures. Now the
same grass grows on the island's coast. There the ground is steep, sand lies beside soil, in
the next moment you may be a kilometre away, and the sun and the sea want something of the
grass as well. In each section something is not good enough for that. You see what goes
wrong, and you write the few lines that put it right.

### Checkpoint route

| Checkpoint | What you do | What you find out |
| --- | --- | --- |
| 1, at the start | Go from the beach into the hills and back | What the world does while you are away |
| 2, in section 1 | Let a viewpoint do a little more than move you | What the world does then |
| 3, in section 2 | Break something in the grass | What is wrong, and whether it is one thing or two |
| 4, in section 3 | Let the meadow end farther away | What happens to the grass in front of you |
| 5, in section 4 | Make the hills steep, as in Chapter 25 | Whether the grass stands on them now |
| 6, in section 6 | Ask for grass up to 180 m | What the program says to that |
| 7, in section 8 | Count blades and pictures on a slope | What a slope costs |
| 8, in section 10 | Let the sun stand low behind you | How many blades the shadow maps need |
| 9, in section 10 | Go through three kinds of light | Why the program uses the third |
| 10, in section 11 | Measure | Whether the pictures are worth it, on your computer |

**Form:** problems over the assembled reference. That is the finished program, on the branch
`reference-main`, and it has all of this in it already. You break it in one place, look, and
repair it.

**ROADMAP:** step 21+ — the `Horizon` demo grows.

**Prerequisites:** [Chapter 47](47-Grass-Representation-Handover.md), and the words *clump*, *blade*
and *picture* from there. You also meet again:

- the coast: what stands in the frame, roots on the drawn ground, and which ground grows
  grass (Chapter 41, sections [1](41-Grass-On-The-Island.md#1-one-frame-several-systems) to [3](41-Grass-On-The-Island.md#3-habitat-before-density));
- the water at the shore: its clock ([Chapter 43, section
  3](43-Waves-To-The-Shore.md#3-the-same-water-at-different-frame-rates)) and the wet sand
  ([section 5](43-Waves-To-The-Shore.md#5-remember-where-water-has-been));
- the grass on the graphics card, from Chapter 26: whether a ball is in view
  ([section 3](26-Grass-GPU-Generation.md#3-the-generation-pass)), the list of blades
  ([section 4](26-Grass-GPU-Generation.md#4-appending-survivors-and-the-barriers-around-it)), and the
  thinning with the distance ([section 7](26-Grass-GPU-Generation.md#7-thinning-with-distance));
- how a blade is lit, from Chapter 27: round, although it is flat
  ([section 5](27-Grass-Look.md#5-rounded-normals)), like the ground far away
  ([section 6](27-Grass-Look.md#6-the-far-field)), and darker at the root
  ([section 7](27-Grass-Look.md#7-light-through-the-blade-highlights-and-darker-roots));
- for the last part: [Chapter 40, section 3](40-Forests-To-The-Horizon.md#3-a-forest-within-a-measured-budget)
  (how to measure), [Chapter 22's section 10](DeferredShadingTiles.md#10-what-stays-forward) (what the
  deferred path cannot do), [Chapter 17, section 11](17-Shadows.md#11-cascaded-shadow-maps) (cascades), and
  [Chapter 15's section 9](MaterialsShadingAndTangents.md#9-shading-three-brdfs-side-by-side) (`alpha`, the
  width of a highlight).

The four parts hardly need each other. You can do one of them, and come back for the next
one another day.

---

## Start in the finished program

In PowerShell, in the folder of the finished program, build it together with two small programs that
check the grass without a window:

```powershell
.\GenerateProjects.bat --tutorial-tests
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Release /p:Platform=x64 /t:SandboxGame,TutorialGrassClumpTests,TutorialGrassBoundsTests
```

"Build" on this page always means the second of these lines. Close the program before you do
it. Then start it at the coast:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view Coast --sky sun --clouds 0 --msaa 4 `
    --grass-canopy 0 --coast-grass-reach 42 --grass-reach-fade 0
```

(The last line takes out what Chapter 58 adds. In this chapter the grass ends 42 m from you.
[Here is a picture](ReferenceImages.md#compose-the-field-with-the-world) of it in another place, between the
trees.)

### Checkpoint 1: from the beach into the hills

You stand in the dunes, with the water at your right. In the sidebar, under **Scene**, open
**Objects** in Horizon's panel. In the list **Viewpoint** choose **Meadow**, then **Far
forest**, then **Coast** again. Each time a line appears in the PowerShell window, such as

```text
Horizon bookmark Meadow: integrated=1, sea=1, grass=1, flow=1, ticks=1874, bed=...
```

Which number changes from line to line? What goes on there while you stand on a hill,
kilometres away from the sea? And what would you see at the beach if it did not?

<details>
<summary>Check your answer</summary>

`ticks`. It counts the steps of the water at the shore (Chapter 43). The waves go on rolling
and wet the sand while nobody looks. If the clock stood still, you would come back to the
very wave that you left. If it began anew, the beach would be dry.

(`bed` is a number made of all heights of the ground under the water. It has to stay the
same, or the water would lie in another bed after each trip.)

</details>

### How you put a fault in

This page breaks one function after the other. Some of the faults you type in yourself. The
others lie ready in the repository, as small files. One line puts such a fault into your
program:

```powershell
git apply .\Tests\TutorialHarness\Stages\Patches\ch48-grass-appearance.starter.patch
```

(That one comes in section 2.) Do this *before* you open the file. Then you find the broken
function there, and not the finished one. But think on paper first. In some of the files a
comment or the function below it says more than you want to know.

When you are through with a fault, this puts all files of the two folders back as they were:

```powershell
git checkout -- Shaders Source
```

It throws away everything that you have changed there. So look at `git diff` first: it shows
your function beside the one of the finished program. (If `git apply` says
`patch does not apply`, an older change is still in that file. Then this line helps, too.)

Most of these functions stand in `Shaders/Grass/GrassClumpSource.h`. This file is C++ and
GLSL in one. (`PF_CLUMP_FUNCTION`, in front of each function, is `inline` in C++ and nothing
in GLSL.) So a small program on the CPU can check the very lines that run on the graphics
card:

```powershell
& ./Build/Artifacts/Release/TutorialGrassClumpTests/TutorialGrassClumpTests.exe
```

It prints a line for each thing that it checks, with `PASS:` or `FAIL:` in front. Now all
say `PASS`.

<details>
<summary>The same faults as prepared copies</summary>

There are also copies of the whole program, as it was when this chapter was written, each
with one of these faults in it, and with more checks. You do not need them here. [Working a
prepared exercise](ReferenceSolutions.md#working-a-prepared-exercise) says how to start one. They are `ch48-persistent-world` (section 1),
`ch48-grass-appearance` (2), `ch48-grass-terrain` (5), `ch48-coarse-work` (6),
`ch48-canonical-source` (7), `ch48-terrain-frame` (8), `ch48-caster-ownership` and
`ch48-capture-facing` (10).

</details>

---

<a id="coast-grass-world"></a>

# Part 1 — World and appearance (sections 1–3)

## 1. Move The Camera, Not The World

A viewpoint has a name, a place and a direction. In the first version of this program the
function that takes you there did a little more. Put it back in. In `HorizonDemo.cpp`, in
`SelectView`, these lines go above the one with `GoTo(view.xz`:

```cpp
                m_coastalActive = name.starts_with("Coast");
                m_terrainSettings.externalWater = m_coastalActive;
                m_terrainSettings.stableCoast   = m_coastalActive;
```

`m_coastalActive` says whether this world has a sea and grass. `externalWater` tells the
ground that somebody else draws the water. (Without it, the ground draws a flat blue sea by
itself, as in Chapter 36.) `stableCoast` gives the ground at the shore the shape on which
the water runs.

### Checkpoint 2: a viewpoint that does more

**Predict** before you build. You start at **Coast**, go to **Meadow**, then to **Far
forest**, where you hang in the air over the sea, and back. What do you see at each? And
what does the log say?

<details>
<summary>Check your answer</summary>

At **Meadow** there is no grass. At **Far forest** the sea is a flat blue surface, without a wave.
**Coastal area** is gone from the panel, too. The log says `integrated=0, sea=0, grass=0`.

`ticks` is the same as when you left. So at **Coast** all is back again, and the water goes
on with the wave that you had left. From the beach alone you would not have noticed
anything.

</details>

A last picture can look right although the world was gone in between. So there is a tour
that looks at more than the picture:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --sky sun --clouds 0 --msaa 4 --fixed-dt 0.016666667 `
    --horizon-view-cycle-every 60 --frames 361
```

It visits six viewpoints, one after the other, and closes. Among its last lines is
`FAIL: camera bookmarks preserve world systems and shoreline state`.

<a id="ch48-persistent-world"></a>

### Attempt CH48-persistent-world: who may switch what

Three functions of the demo run at different times. `SelectView` runs each time you choose a
viewpoint. `Setup` runs once, when the demo begins. `Resize` runs when the window has
another size. A fourth place is the panel, where you click. Decide for each of these things
where it belongs:

1. the place where you stand, and the direction in which you look;
2. whether there is a sea and grass in this world at all;
3. whether the ground draws a flat sea by itself;
4. the water's clock, and the wet sand;
5. the images in which the water keeps what lies behind it, as large as the window;
6. whether the sea is drawn right now (**FFT sea**).

**Acceptance:** for each of the six, say what you would see if it stood in `SelectView`.
Then take the three lines out again and build. The tour says `PASS`.

**Transfer:** choose another number for **Samples per pixel**, under **Render**. The program
takes the whole demo down for that, and sets it up again (Chapter 18, section 7). What
happens to the wet sand? Does the water depend on how many samples a pixel has? What would
have to change in your list, so that the sand stays wet?

<details>
<summary>Hint 1: what a name can tell</summary>

A viewpoint is a name for a pose. Can the name "Meadow" know whether there is a sea on this island?

</details>

<details>
<summary>Hint 2: how long something lives</summary>

Ask of each thing when it begins, and when it ends. The images end with the size of the window. When
does the wet sand end?

</details>

<details>
<summary>Hint 3: two switches</summary>

"Nobody draws the water right now" and "the ground is responsible for the water" are two
sentences. Chapter 41 has asked about that.

</details>

<details>
<summary>Worked solution: six things, four places</summary>

| What | Where | If a viewpoint did it |
| --- | --- | --- |
| 1, your pose | `SelectView` | that is its job |
| 2, sea and grass exist | `Setup`; it reads the setting once | the bald meadow |
| 3, the ground's own sea | `Setup`, together with 2 | the flat sea from the air |
| 4, clock and wet sand | made in `Setup`; after that only the time changes them | a dry beach, or a wave that waited for you |
| 5, images of the window's size | `Resize` | made anew at each jump, and the graphics card has to be waited for |
| 6, the sea is drawn | the panel | your click would be forgotten |

In the finished program `SelectView` does nothing but move you, and write the line in the log. (With
`--horizon-world legacy` the whole world is without sea and grass, at every viewpoint. That is a
setting, too, and `Setup` reads it.)

**The transfer.** The beach is dry, and `ticks` begins at 0. `Setup` has made the water
anew. But the water does not depend on the samples at all. Only the images that are drawn
into do, and the pipelines. So 4 would have to live longer than one `Setup`: made once, and
kept until the demo is really over. (This program does not do it.)

</details>

## 2. Diagnose Ghosts And Bright Bands

Put the first fault in, build, and start the program as in checkpoint 1, but with
`--horizon-view "Coast dunes"`:

```powershell
git apply .\Tests\TutorialHarness\Stages\Patches\ch48-grass-appearance.starter.patch
```

### Checkpoint 3: what is wrong here?

You stand on the sand and look inland. Look at the clumps in front of your feet. Then choose
**Wind edge** in the list, where the grass is dense, and look at the meadow from about 25 m on.

1. What is wrong at the one place, and what at the other?
2. Is it one mistake, or are there two? Find out without reading any code. You can move, and you can
   untick **Grass clump impostors** under **Coastal area**.
3. Go through **Grass view**: **Normals**, **Albedo**, **Occlusion**.
   (`--grass-debug-view normals` and so on does it at the start.) In which of them do you
   find what is wrong at **Wind edge**?

<details>
<summary>Check your answers</summary>

1. On the dunes you can see through many clumps. The sand shines through blades that should
   be solid. At **Wind edge** the grass gets lighter and smoother from about 25 m on, as if
   someone had painted it.
2. Two. Move a few metres: the light part of the meadow keeps its distance from you. A
   see-through clump stays see-through, wherever you stand. So the one depends on how far
   away it is, and the other on where it grows. Without the pictures both are still there,
   so the pictures have not made them.
3. In **Normals** and in **Occlusion**, but not in **Albedo**. So the color of the blades is
   right. It is their light that changes: from 25 m on they face like the ground under them,
   and their dark roots get light.

</details>

The second fault is about light, and that is the subject of section 10
([checkpoint 9](#checkpoint-9-three-kinds-of-light), and
[the attempt after it](#ch48-filtered-blade-lighting)). It is one line. In `GrassClumpSource.h` it is missing
at the top of `grassSurfaceBlend`. Put it back in:

```cpp
    if (grass.surfaceModel != GRASS_SURFACE_LEGACY) { return 0.0f; }
```

The first one is yours.

<a id="ch48-grass-appearance"></a>

### Attempt CH48-grass-appearance: few plants, but whole ones

Bare sand one metre above the sea lets only about 8 of 100 clumps grow. The function
`grassPopulationCoverage` says how much of a clump is drawn, from 0 to 1. It gets:

| Name | What it is |
| --- | --- |
| `density` | which share of all clumps is wanted at this distance: 1 near you, 0.15 from 42 m on |
| `habitat` | which share of those this ground lets grow: 1 on good soil, 0.08 on that sand |
| `cut` | the clump's own random number, from 0 to 1; it keeps it forever |
| `fadeBand` | 0.08: over how much `density` a clump comes and goes |

This is what stands there now:

```cpp
    return clamp((density * habitat - cut) / max(fadeBand, 0.001f), 0.0f, 1.0f);
```

- First work out what it makes of three clumps on that sand, near you, with the `cut` 0.01,
  0.04 and 0.07.
- Then write it anew. *Which* clumps are there must not change: those with `cut` below
  `density * habitat`.
- Near you, where `density` is 1, each of them is whole.
- With the distance `density` gets smaller, and a clump should fade out over `fadeBand` and
  not vanish at once.
- **A trap:** walk back towards a clump, until `density` is 1 again. By then it has to be
  whole, or it jumps in the last moment. Think of one with the `cut` 0.94 on good soil.

**Acceptance:** on paper, on the sand (`habitat` 0.08): near you, clumps with the `cut`
0.02, 0.05 and 0.07 are whole, and one with 0.09 is not there. At `density` 0.5 the first is
still whole, the second is gone, and one with 0.038 is there to about a third. Then
`TutorialGrassClumpTests` says `PASS` everywhere, and on the dunes nothing shines through.

**Transfer:** a clump stands on ground with a `habitat` of 0.04. One of its blades covers 30
% of a pixel. And the clump is halfway from blades to picture. Which of the three numbers
says whether it exists, which says how many of the pixel's samples it gets, and which says
who draws it? What would you see if the shader multiplied all three into one alpha?

<details>
<summary>Hint 1: ask those that grow</summary>

On the sand, the numbers of the clumps that grow lie between 0 and 0.08. Divide by 0.08. Now
they lie between 0 and 1 again, evenly, as if they were all the clumps there are.

</details>

<details>
<summary>Hint 2: compare like with like</summary>

After that, a clump among the others has a place in the row: 0.25 means that a quarter of
them come before it. At which `density` does it have to go?

</details>

<details>
<summary>Hint 3: the last in the row</summary>

A clump with the place 0.94 has only 0.06 of `density` left until 1. `fadeBand` is 0.08. So
for this one the way has to be shorter. And do not keep the 0.001 of the old line as the
shortest way: for the very last in the row even that is too long.

</details>

<details>
<summary>Worked solution: <code>grassPopulationCoverage</code></summary>

The old line makes 0.88, 0.5 and 0.13 of the three. None of them is whole, and on average
each is half there. A pixel with four samples then gives it two, and the sand has the other
two. That is a ghost.

```cpp
PF_CLUMP_FUNCTION float grassPopulationCoverage(float density, float habitat, float cut, float fadeBand)
{
    if (habitat <= 0.0f || cut >= density * habitat) { return 0.0f; }
    if (density >= 1.0f) { return 1.0f; }
    // Condition the existing rank on habitat admission; habitat is not opacity.
    float rank = cut / habitat;
    float band = max(min(max(fadeBand, 0.001f), 1.0f - rank), 1e-7f);
    return clamp((density - rank) / band, 0.0f, 1.0f);
}
```

`cut / habitat` is the clump's place among those that grow here. The ground decides
*whether* there is a clump, and only the distance decides whether it is on its way out. (The
last `max` is there so that nobody divides by 0.)

At `density` 0.5 the clump with the `cut` 0.02 has the place 0.25, far below 0.5, so it is
whole. The one with 0.05 has 0.625, so it is gone. The one with 0.038 has 0.475: (0.5 −
0.475) / 0.08 is 0.31.

**The transfer.** 0.04 says whether it exists, and it has nothing more to do after that. 30
% is how much of the pixel the blade covers, so it gets about one sample of four. The half
says who draws it: in every second pixel the blades, in the others the picture. Multiplied,
they give 0.006. That is a plant that hardly anybody sees, on ground where there should be
few plants, but whole ones.

</details>

Now `git checkout -- Shaders Source`. (Every exercise ends like this. The page does not say
it again.)

## 3. Separate Population From Reach

Chapter 26 lets the grass get thinner with the distance. Near you all clumps grow, and at
the end of the meadow only 15 of 100. The first version of the rule knew two distances for
that: where the thinning begins, and where the grass ends.

$$
\text{density} = 1 - 0.85 \cdot \frac{\text{distance} - 12\thinspace\text{m}}{\text{end} - 12\thinspace\text{m}}
$$

**Work it out:** how dense is the meadow 30 m away from you if the grass ends at 42 m? And
if it ends at 180 m? So what will you see if you drag **Grass reach** from 42 to 180?

<details>
<summary>Check your answer</summary>

0.49, and 0.91. While you drag, the grass 30 m away gets nearly twice as thick, although you
only wanted to see farther. And the graphics card pays for the new far grass, and for the
new near grass as well.

</details>

<a id="ch48-population-reach"></a>

### Attempt CH48-population-reach: how much grows, and how far you see it

Two questions were mixed in this rule. *How much grows here?* belongs to the meadow. *How
far away is grass still drawn?* belongs to the program and its budget.

- Write the rule for the first question, on paper, as a function of the distance. Use these
  fields of `grass`: `densityStart` (12 m), `densityEnd` (42 m), `farDensity` (0.15).
- What do you do with `maxDistance`, the end of the grass?
- **Which distance?** You fly straight up, until you are 100 m above the meadow. Should the
  grass below you get thinner? Should it be gone? And one thing about the clumps does depend
  on how high you are. Which one?

**Acceptance:** with your rule, a clump 30 m away stays or goes for the same reason, whether
the meadow ends at 42 or at 180 m. And when you look straight down at **Coast aerial**, from
80 m up, there is grass below you.

**Transfer:** **Grass reach** ends at 200 m. Somebody wants 1,600, and makes the buffers a
hundred times larger. Why is that still not a good idea? What would the far grass need
instead?

<details>
<summary>Hint 1: a stranger in the rule</summary>

Which number in the old rule says nothing about the meadow?

</details>

<details>
<summary>Hint 2: straight up</summary>

You fly straight up. How far away are you then, measured along the ground? How large a clump
is on your screen is another question. It decides between blades and picture.

</details>

<details>
<summary>Hint 3: count the clumps</summary>

A clump needs 0.44 m² of ground. How many of them lie within 1,600 m?

</details>

<details>
<summary>Worked solution: <code>grassPopulationDensity</code></summary>

```cpp
PF_CLUMP_FUNCTION float grassScheduleDensity(float start, float end, float farDensity, float groundDistance)
{
    float along = clamp((groundDistance - start) / max(end - start, 0.01f), 0.0f, 1.0f);
    return mix(1.0f, clamp(farDensity, 0.0f, 1.0f), along);
}

PF_CLUMP_FUNCTION float grassPopulationDensity(GrassParameters grass, float groundDistance)
{
    // The landscape population must not change when its representation reach changes.
    // Zero keeps earlier diagnostic callers' explicit legacy parameter contract.
    float end = grass.densityEnd > 0.0f ? grass.densityEnd : grass.maxDistance;
    return grassScheduleDensity(grass.densityStart, end, grass.farDensity, groundDistance);
}
```

(It is two functions, because Chapter 58 uses the first one in another place, too.) The end
of the grass is a rule of its own, `grassPopulationReach`. It lets the clumps of the last 4
m fade out, and the generator multiplies the two.

Both get the distance *along the ground*. From 100 m up you are 0 m away from the meadow
below you. The size on the screen gets the real distance: from there a clump is a few
pixels, and so it is a picture.

**The transfer.** Within 1,600 m there is room for 18 million clumps, and even at 15 % that
is 2.7 million. The shader would look at each of the 18 million in every frame. And nearly
all of them are smaller than a pixel. The work grows with the ground, and what you see does
not. So far away one thing has to stand for many clumps. Chapter 58 does that: there the
ground itself takes over the look of the grass.

</details>

### Checkpoint 4: drag the end of the meadow

In the finished program, at **Coast**, drag **Grass reach** from 42 to 180 and back. The
meadow grows and shrinks at its far end. In front of you nothing changes.

Now put the old rule in. In `grassPopulationDensity`, in `GrassClumpSource.h`, replace the
line that begins with `float end =` by

```cpp
    float end = grass.maxDistance;
```

Build, and drag again. Look at the grass between 15 and 40 m.

---

<a id="coast-grass-surface"></a>

# Part 2 — Surface attachment (sections 4–5)

## 4. Sample What Was Drawn

You know this one. In Chapter 25 you set the hills of the Grass demo to 2 m, one every 5 m,
and the blades hung beside the ground by up to 46 cm. They asked the formula of the hills,
and the ground is drawn as flat triangles. In Chapter 41 you wrote the height of such a
triangle for the island. The finished Grass demo does it, too:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Grass --sky sun --clouds 0 --msaa 4
```

### Checkpoint 5: the hills of Chapter 25

Open **Ground** in Grass's panel. Drag **Hill height** to 2 and **Hill spacing** to 5, and
go to the feet of the blades. They stand on the ground. The red ball does, too, and it is
not a shader that moves the ball. The CPU does.

Now put the old way back in, for a moment. In `Shaders/Grass/GrassTerrainSource.h`, in
`grassTerrainSurface`, this goes above `return surface;`:

```cpp
    surface.height = grassTerrainVertexHeight(xz, shape);
```

Build, and set the two sliders again. **Work it out:** you have changed one line. Why do the
blades *and* the ball hang in the air over the humps now? And what is good about that?

<details>
<summary>Check your answer</summary>

The file is C++ and GLSL in one, and the shader and the CPU call the same function. If each
had one of its own, one could be right and the other wrong, and you would repair only the
one that you see.

</details>

Take the line out again.

What is new is the *slope*. Up to now it was enough to know how high the ground is under a
root. Section 8 lays whole clumps onto it, and for that one has to know how it leans.

<a id="ch48-rendered-standalone-surface"></a>

### Attempt CH48-rendered-standalone-surface: how a triangle leans

Write the *normal* of the drawn ground at a point, on paper: which way it faces, one long.

- A cell is 0.5 m wide. Its corners have the heights `h00`, `h10`, `h01` and `h11`. The
  first digit counts along x, the second along z.
- Each cell is two triangles. The lower one has the corners (0,0), (0,1) and (1,0), the
  upper one (1,0), (0,1) and (1,1). So you need to know in which of the two the point lies,
  as in Chapter 41.
- The formula of the hills has a slope as well, and Chapter 25 has lit the ground with it.
  Why not take that one?

**Acceptance:** three corners at 0 and `h11` at 1 m. In the lower triangle the normal is (0,
1, 0). In the upper one it is (−0.67, 0.33, −0.67). Then compare with the end of
`grassTerrainSurface`.

**Transfer:** somebody cuts each cell along the other diagonal, in the vertex shader of the
ground. What else is wrong from then on? How would you build the program, so that this
mistake is noticed?

<details>
<summary>Hint 1: two edges</summary>

A normal stands at a right angle to every edge of its triangle. Take the edge along x and
the one along z. What are the three numbers of each?

</details>

<details>
<summary>Hint 2: which way it tips</summary>

If the ground rises along x, does the normal tip towards x or away from it?

</details>

<details>
<summary>Hint 3: without a cross product</summary>

Going along x the ground rises by *a* on one cell, going along z by *b*. Try (−a, cell, −b).
Is it at a right angle to (cell, a, 0)? And to (0, b, cell)?

</details>

<details>
<summary>Worked solution: height and normal of a triangle</summary>

```cpp
    vec2 low = floor(xz / cellSize) * cellSize;
    vec2 along = (xz - low) / cellSize;
    float h10 = grassTerrainVertexHeight(low + vec2(cellSize, 0.0f), shape);
    float h01 = grassTerrainVertexHeight(low + vec2(0.0f, cellSize), shape);
    GrassTerrainSample surface;
    if (along.x + along.y <= 1.0f)
    {
        float h00 = grassTerrainVertexHeight(low, shape);
        surface.height = h00 + along.x * (h10 - h00) + along.y * (h01 - h00);
        surface.normal = normalize(vec3(h00 - h10, cellSize, h00 - h01));
    }
    else
    {
        float h11 = grassTerrainVertexHeight(low + vec2(cellSize), shape);
        surface.height = h11 + (1.0f - along.x) * (h01 - h11) + (1.0f - along.y) * (h10 - h11);
        surface.normal = normalize(vec3(h01 - h11, cellSize, h10 - h11));
    }
```

In the upper triangle of the example the ground rises by 1 m on half a metre, along x and
along z. So (−1, 0.5, −1), and that is 1.5 long.

The slope of the formula changes from point to point. The triangle has *one*, everywhere. If
a clump were laid onto the formula's slope, it would lean otherwise than the ground that it
stands on.

**The transfer.** The roots would stand on triangles that nobody draws, a few centimetres
too high or too low, and the normals would be those of other triangles. Two things help. The
vertex shader gets the corners of its triangles from a function in the same file,
`grassTerrainCorner`, right beside the one that you have written. And the small program
builds its own triangles out of these corners, and compares them with your function. If
somebody changes only one of the two, it says `FAIL: standalone grass samples emitted
terrain triangles rather than the analytic hill`.

</details>

## 5. Put The Same Roots On The Island

On the island every root of a clump asks the drawn ground, too. But a clump is sixteen
blades, and a picture of it is one piece.

**Work it out:** a clump grows at the upper edge of the beach. Its middle stands on grass.
Three of its sixteen roots stand on wet sand, where nothing may grow. As blades you could
leave the three out. What do you do with the picture? And what, so that the clump looks the
same both ways?

<details>
<summary>Check your answer</summary>

A picture cannot leave out a blade. So the whole clump has to stand or fall as one. The
generator asks all sixteen roots how well grass grows there, and takes the *smallest* answer
for the clump, for blades and for picture alike. Here that is 0, so this clump does not
grow. The edge of the meadow gets small gaps by that. But nothing changes when you walk
away.

</details>

The sixteen roots also have sixteen heights. The blades take them as they are. In the
picture all stand on one flat piece of ground. (In this section take it as level. Section 8
will change that.)

<a id="ch48-terrain-budget"></a>

### Attempt CH48-terrain-budget: when a picture may stand here

This function decides whether the ground under a clump is flat enough for its picture:

```cpp
bool grassClumpTerrainFits(float rootHeightError, float pixelsPerMetre);
```

```powershell
git apply .\Tests\TutorialHarness\Stages\Patches\ch48-grass-terrain.starter.patch
```

- The generator gives it `rootHeightError`: of all sixteen roots, the largest distance in
  metres between the true height and the height in the picture.
- It also gives it `pixelsPerMetre`: how many pixels a metre is at this distance. With 720
  lines that is 623 divided by the distance in metres.
- An error that you cannot see is no error. Take three quarters of a pixel as the limit.

**Acceptance:** first on paper, with 720 lines. A root is off by 2 cm. May the picture stand
14 m away? And 30 m? Then write the function, build, and run `TutorialGrassClumpTests`.

**Transfer:** at the viewpoint **Meadow** the ground rises half a metre for each metre, and
the roots of a clump are 13 cm off. From which distance on may it be a picture? The grass
ends at 42 m. What does that mean for this meadow?

<details>
<summary>Hint 1: metres on the screen</summary>

Metres times pixels for a metre are pixels.

</details>

<details>
<summary>Hint 2: and what if not?</summary>

The clump does not vanish. It stays what it was near you: sixteen blades, each on its own root.

</details>

<details>
<summary>Hint 3: one line</summary>

The function is a multiplication and a comparison.

</details>

<details>
<summary>Worked solution: <code>grassClumpTerrainFits</code></summary>

```cpp
PF_CLUMP_FUNCTION bool grassClumpTerrainFits(float rootHeightError, float pixelsPerMetre)
{
    return rootHeightError * pixelsPerMetre <= 0.75f;
}

PF_CLUMP_FUNCTION float grassClumpTerrainWeight(float rootHeightError, float pixelsPerMetre)
{
    return 1.0f - smoothstep(0.5f, 0.75f, max(rootHeightError, 0.0f) * max(pixelsPerMetre, 0.0f));
}
```

At 14 m a metre is 45 pixels, so 2 cm are 0.9 pixels: no. At 30 m they are 0.4: yes.

The second function came later. A sudden no would make the clump jump. So the picture fades
out between half a pixel and three quarters, and then this one says no for good. (For that
reason you see nothing in the window when only the first of the two is broken. The small
program sees it.)

**The transfer.** From 108 m on, 623 · 0.13 / 0.75. That is far beyond the end of the grass.
So in this whole meadow hardly a clump may be a picture, and the program draws nearly every
blade. It looks right, and it saves nothing. That is what section 8 is for.

</details>

---

<a id="coast-grass-source"></a>

# Part 3 — Source and placement (sections 6–8)

## 6. Bound The Work Without Changing The Field

The CPU does not hand the graphics card every clump. It hands it a list of squares, 4 m
wide, and the shader looks at the 36 clumps in each. The list has room for 4,096 squares.

### Checkpoint 6: 180 metres of grass

**Work it out:** how many squares of 4 m lie within 180 m of you? Then ask for it.
`--grass-work-span 1` says that every square in the list is a small one:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view "Wind edge" --sky sun --clouds 0 --msaa 4 `
    --grass-canopy 0 --coast-grass-reach 180 --grass-reach-fade 0 --grass-work-span 1
```

<details>
<summary>What happens</summary>

π · 180² / 16 is 6,400, and with those that the circle only touches it is 6,700. That is too
many. The window closes at once, and among the last lines in PowerShell are: `Coastal grass
tile selection exceeds its bounded work/storage budget or has invalid inputs; no partial
field was published.` and `Rendering failed. Shutting down.`

Is that not rude? It could have drawn the first 4,096. But then half of the meadow would be
missing, always on the same side, and you would look for the mistake in your shader. A
program that says no is easier to repair.

</details>

Leave out the last flag, and it runs. In **Stats**, under **Coastal systems**, it says
**Grass work records**, and there are about 800. So the list got eight times shorter. Yet
the meadow has the same plants at the same places.

<a id="ch48-coarse-work"></a>

### Attempt CH48-coarse-work: one owner for each square

Large squares are allowed in the list now: 4 × 4 small ones in one, 16 m wide. The shader
goes through all 576 clumps of such a square, by their old numbers. Near you, up to 32 m,
the squares stay small. (When its grass throws no shadows, the Grass demo leaves out squares
that are not in view. Near you small ones fit the view better.)

- Write down how the CPU goes through the ground, square by square, and what it puts on the list.
- Each small square needs exactly one entry that it belongs to. What do you see if it has
  none? And if it has two?
- Think of negative coordinates, too. Where does the large square begin that holds the small
  one with the number −1?

**Acceptance:** first on paper. Draw 16 × 16 small squares. That is 4 × 4 large ones. You
stand in the middle. A large one is broken up if any part of it is nearer to you than 3
small ones. How many entries has the list? Is every small square covered once? Then put the
fault in, and look at the same view as in checkpoint 6, without the last flag:

```powershell
git apply .\Tests\TutorialHarness\Stages\Patches\ch48-coarse-work.starter.patch
```

In `selectGrassPatches`, in `Source/PillowFort/Demos/Grass/GrassBounds.h`, the marked line
is wrong now. What does it do to the squares that you see? Repair it.
`TutorialGrassBoundsTests` is started like the other small program. Until you are done it
says `FAIL: coarse grass scheduling preserves bounded complete fine-cell ownership`.

**Transfer:** 800 entries in place of 6,700. Has the *graphics card* less to do now? The
shader is started as a rectangle: so many entries high, and as wide as the largest entry
needs. It starts in groups of 64, so 36 clumps cost 64 starts. Count.

<details>
<summary>Hint 1: from the large to the small</summary>

Go through the large squares only. For each one there is one question. What does it depend on?

</details>

<details>
<summary>Hint 2: or, and not and</summary>

A large square goes onto the list itself, *or* its sixteen children do.

</details>

<details>
<summary>Hint 3: where they begin</summary>

The large squares have numbers of their own. Number −1 begins at the small square −4. So
divide and round *down*, also below zero.

</details>

<details>
<summary>Worked solution: <code>selectGrassPatches</code></summary>

```cpp
            const int fineX = x * int(coarseSpan), fineZ = z * int(coarseSpan);
            if (coarseSpan == 1 || fineReach == 0 || squaredDistance(fineX, fineZ, coarseSpan) > double(fineReach) * fineReach)
            {
                emit(fineX, fineZ, coarseSpan);
                continue;
            }
            for (uint32_t dz = 0; dz < coarseSpan && result; ++dz)
            {
                for (uint32_t dx = 0; dx < coarseSpan && result; ++dx)
                {
                    if (++result.examined > workBudget)
                    {
                        result.status = TileSelectionStatus::WorkBudgetExceeded;
                        break;
                    }
                    emit(fineX + int(dx), fineZ + int(dz), 1);
                }
            }
```

On your paper the four large squares in the middle touch you, so they become 64 small ones.
The other twelve stay large. That makes 76 entries, and 64 + 12 · 16 = 256 small squares,
each of them once.

`emit` puts one square onto the list if a part of it lies within the reach. (`examined`
counts what the CPU has looked at. There is a limit for that as well, so that an enormous
reach cannot keep it busy for minutes.)

With the fault the large ones are thrown away in `emit`. So nobody owns the far squares, and
you stand on an island of grass, 32 to 48 m to each side, with corners. If a square had two
owners, each of its plants would be there twice, at the very same place. You would not see
it. You would only pay for it.

**The transfer.** No, a little more. The rectangle is 576 wide now, for small squares as
well. That is 800 · 576 = 460,000 starts, and 260,000 of them find a clump. With small
squares only it was 6,700 · 64 = 430,000. What got smaller is the list, and the work of the
CPU that writes it. Whoever wants less work for the graphics card needs *fewer things* far
away, and not a shorter list of the same things.

</details>

## 7. Author A Source You Can Aggregate

So one day a single picture should stand for a whole square of clumps, and still farther
away one picture for several of these squares. What would such a picture show? A clump gets
its size, its turn and its place from random numbers, and these from its own cell on the
ground. No two squares of the island are alike. For each you would need a picture of its
own.

**Work it out:** how can a meadow look random everywhere, and yet be made of only a few
squares that repeat?

<details>
<summary>Check your answer</summary>

The way a floor of tiles does it, with a few kinds of tiles, each laid in one of four
directions. Here a tile is 12 × 12 clumps, 8 m wide, with 2,304 blades. There are four
kinds. And each of them is again put together from smaller tiles, 3 × 3 clumps, in four
kinds and four directions.

</details>

This meadow is in the program already. Under **Coastal area** set **Grass source** to
**Patch hierarchy** (or start with `--grass-source patches`). Other plants stand there now,
as many as before. (Pictures of whole tiles do not exist yet. The meadow is only ready for
them.)

The shader comes from the other side. It has the number of a clump's cell in the world, and
has to find out: which tile is this, and which place in it? In one direction:

```text
tile = cell / 12        place = cell - 12 * tile        the place has to be 0 ... 11
```

**Work it out:** cells 0, 11 and 12 are easy. Now −1, −12 and −13. Which tile and which
place *should* they have? And what does `cell / 12` say in C++ and in GLSL?

<details>
<summary>Check your answer</summary>

| Cell | Tile | Place | `cell / 12` |
| --- | --- | --- | --- |
| −1 | −1 | 11 | 0 |
| −12 | −1 | 0 | −1 |
| −13 | −2 | 11 | −1 |

A division of whole numbers cuts off what comes after the point, towards zero. So −1 lands
in tile 0. That tile would have 23 cells then, from −11 to 11, and all others 12.

</details>

<a id="ch48-canonical-source"></a>

### Attempt CH48-canonical-source: division below zero

Write two functions, for a `divisor` above 0:

```cpp
int grassSourceFloorDiv(int value, int divisor);    // which tile
int grassSourceRemainder(int value, int divisor);   // which place in it, 0 ... divisor - 1
```

- They run in C++ and in GLSL. GLSL does not say what `%` gives when one of the two numbers
  is negative. So never use it like that.
- **A trap:** `-value` seems to be the way out. For the smallest `int` of all,
  −2,147,483,648, there is no such number.

```powershell
git apply .\Tests\TutorialHarness\Stages\Patches\ch48-canonical-source.starter.patch
```

The first of the two is broken now, in `Shaders/Grass/GrassLandscapeSource.h`. The second
stands right below it, and it is right. So do not open the file before you have both on
paper.

**Acceptance:** the three cells of the table, and 0, 11 and 12. Then
`TutorialGrassClumpTests`. Before you repair it, go to **Meadow**, where all cells are below
zero, and look at **Patch hierarchy**. Do you see that something is wrong?

**Transfer:** all tiles of one kind have to look the same, or no picture fits them. Which of
these may still be drawn by lot for each tile that is laid, and which has to be the same in
all of its kind? How large each clump is; how much drier one clump is than the next; how dry
the whole tile is; the direction of the tile; how far the wind bends it now.

<details>
<summary>Hint 1: count from the other end</summary>

−1 is the last place of its tile, −2 the one before. So count from −1 downwards, beginning
with 0. What is that number for −1, −12 and −13?

</details>

<details>
<summary>Hint 2: without the smallest number</summary>

`-(value + 1)` is 0 for −1, 11 for −12 and 12 for −13. And for the smallest `int` it is the largest.

</details>

<details>
<summary>Hint 3: now it is easy</summary>

That number is not negative. So you may divide it, and `%` is allowed. Then turn the result
round again.

</details>

<details>
<summary>Worked solution: two functions</summary>

```cpp
PF_LANDSCAPE_FUNCTION int grassSourceFloorDiv(int value, int divisor)
{
    if (value >= 0) { return value / divisor; }
    // Neither signed modulo of a negative GLSL value nor -INT_MIN is portable.
    return -1 - (-(value + 1)) / divisor;
}

PF_LANDSCAPE_FUNCTION int grassSourceRemainder(int value, int divisor)
{
    if (value >= 0) { return value % divisor; }
    return divisor - 1 - (-(value + 1)) % divisor;
}
```

For −13: `-(value + 1)` is 12, and 12 / 12 = 1, so the tile is −1 − 1 = −2. 12 % 12 is 0, so
the place is 11.

The way back, from the place in the tile to the plant, needs the two turns as well: first
undo that of the large tile, then that of the small one.

![Above left, one parent: 12 by 12 fine clump cells in 16 patches of 3 by 3, one patch shaded. Above right, that patch's nine clumps as authored and after one positive quarter-turn, which moves the clump at (x, z) to (z, 2 - x). Below, world cells -13 to 0 along one axis with the parent and local cell that floor division gives each: cell -13 is parent -2, local 11; cells -12 to -1 are parent -1, local 0 to 11; cell 0 is parent 0, local 0.](images/nested-grass-source.svg)

(The code calls the large tile *parent* and the small one *patch*.)

**Do you see it?** No. Below zero nearly every cell draws the plant of the next tile: −13
that of −1, −25 that of −13. So each plant is still there, only another cell has brought it.
What is missing is a strip of 8 m, at the far edge. (Beside the lines x = 0 and z = 0 a
strip of plants is there twice, at the very same places.) A meadow with mixed-up plants is
still a meadow. That is why a small program looks at this, and not you.

**The transfer.** What makes one clump of the tile different from the next is in the
picture. So how large each one is, and how much drier than its neighbor, has to be the same
in all tiles of a kind. Nothing is left that a single clump could draw by lot for itself.
How dry the *whole* tile is may differ from tile to tile: that is one number for the whole
picture, and the shader can still change the color. So may the direction. And the wind bends
every tile as it likes, since that happens after the picture is taken. (When this chapter
was written, each tile moved in one piece, by the wind at one point: it had one *wind
anchor*, 8 m from the next. Chapter 53 takes that out again, and gives each clump its own
wind.)

</details>

## 8. Carry A Clump Across A Slope

### Checkpoint 7: what a slope costs

Start as in checkpoint 1, but at **Meadow**, and with `--grass-proxy-pixels 24`, so that a
clump is a picture as soon as it is small enough:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view Meadow --sky sun --clouds 0 --msaa 4 `
    --grass-canopy 0 --coast-grass-reach 42 --grass-reach-fade 0 --grass-proxy-pixels 24
```

The ground is steep here. In **Stats**, under **Coastal systems**, write down **Grass camera
blades** and **Grass camera clumps**. (A clump is a picture there.)

Section 5 has said that hardly a clump may be a picture on this meadow. The program does not
agree. It knows a trick. Take it away: in `Shaders/Grass/GrassGenerateKernel.glsl`, in the
line

```glsl
        heightError = max(heightError, abs(height - centerHeight - dot(terrainGradient, offset.xz)));
```

delete ` - dot(terrainGradient, offset.xz)`. **Predict** the two numbers, then build and look.

<details>
<summary>What you see</summary>

The pictures are gone, except for a handful, and there are about eight times as many blades.
The meadow looks the same.

What you deleted is how high the *slope* is at this root. So before, only what was left over
counted: the small bumps beside the slope. In this meadow that is less than a centimetre,
not thirteen.

</details>

Put the piece back in.

<a id="ch48-terrain-frame"></a>

### Attempt CH48-terrain-frame: lean the picture, not the plants

The trick is allowed only if the picture is then really drawn along the slope. `gradient`
says how many metres the ground rises for one metre along x, and for one along z. A `point`
of the clump is measured from the clump's middle on the ground, in metres, with y upwards.
Write

```cpp
vec3 grassTerrainShear(vec3 point, vec2 gradient);
```

- Each root moves up or down, so that it stands on the slope. It must not move to the side,
  or it would leave its place on the ground.
- What happens to a point 50 cm above a root? A blade that stood upright has to stand upright still.
- The wind bends the clump, too. Which of the two comes first?
- With the points the normals change. The normal of level ground is (0, 1, 0). On a slope
  that rises half a metre for each metre along x, what is it then? Can you use the same
  function for normals?

```powershell
git apply .\Tests\TutorialHarness\Stages\Patches\ch48-terrain-frame.starter.patch
```

**Acceptance:** on paper, with the gradient (0.5, 0): the root (0.3, 0, 0) goes to (0.3,
0.15, 0), and the point (0.3, 0.5, 0) above it to (0.3, 0.65, 0). Then
`TutorialGrassClumpTests`. (In the dense grass you will hardly see the fault. The roots are
a few pixels off, and other blades hide them.)

**Transfer:** a bush is 2 m wide, and all its branches come out of *one* root. Would you
carry it over a slope in the same way?

<details>
<summary>Hint 1: only one number changes</summary>

x and z have to stay. So the whole function is about y.

</details>

<details>
<summary>Hint 2: how much the ground has risen</summary>

On the way from the middle to this point the ground has risen `x` times the one slope and
`z` times the other. How high the point is above the ground does not matter for that.

</details>

<details>
<summary>Hint 3: a normal is not a point</summary>

If you raise one end of a plank, its normal tips to the *other* side. So x and z of the
normal change, and y stays.

</details>

<details>
<summary>Worked solution: a shear</summary>

```cpp
PF_CLUMP_FUNCTION vec3 grassTerrainShear(vec3 point, vec2 gradient)
{
    return vec3(point.x, point.y + point.x * gradient.x + point.z * gradient.y, point.z);
}

PF_CLUMP_FUNCTION vec3 grassTerrainShearNormalVector(vec3 normal, vec2 gradient)
{
    return vec3(normal.x - gradient.x * normal.y, normal.y, normal.z - gradient.y * normal.y);
}
```

That is a **shear**. It is like people on a staircase: each stands upright, and a little
higher than the next.

The wind comes first. It bends a blade about its root, on level ground, and then all of it
moves onto the slope. The other way round the wind would push the roots, too. To go *back*,
from your eye into the picture, the shader undoes the two in the other order: first the
slope, with the negative gradient, and then the wind.

On the slope of a half the normal is (−0.5, 1, 0), and one long (−0.45, 0.89, 0). With the
function for points it would stay (0, 1, 0), which is wrong. (The rule behind it is the one
from Chapter 11: normals take the inverse, transposed.)

The program never leans a clump by more than 2 m for each metre. So a point ends up at most
three times as far from the middle as it was. That is why `bladeReach`, in `GrassBounds.h`,
is three times as large as Chapter 27's: the boxes round the squares of section 6 have to
hold the grass in the worst case as well. (The ball round a single clump grows only as much
as its own slope needs.)

**The transfer.** No. There is only one root that has to stand on the ground. With the shear
the branches on the side of the hill would be pushed up by a metre times the slope, and
those on the other side down. The bush would be crooked. So it only gets the height of its
root, and the hill may cut into its picture.

</details>

What is left over is a ridge, or a small bump: there the roots do not lie in *one* slope.
For that section 5's rule is still there, now with the rest in place of the whole height.
Another rule has come with the pictures. The lowest row of them was taken from 15° *below*
the clump. A clump on a slope that leans away from you can be seen from deeper than that,
and then there is no picture for it (`grassClumpViewFits`).

---

<a id="coast-grass-frame"></a>

# Part 4 — Frame, lighting and cost (sections 9–11)

## 9. Borrow A Frame, Not A Second Renderer

In Chapter 41 you have put one frame of the island in order: first the lists of the grass,
then the shadow maps, then the ground and the trees, then the grass, and at last the water,
which looks at what is behind it. Here is the same frame from the side of the grass.

`GrassField` is one class, and two demos use it: Grass, and Horizon through `CoastalArea`.

<a id="ch48-shared-frame"></a>

### Attempt CH48-shared-frame: what the grass owns

The grass needs all of these:

- the camera; the lights; the wind; the shadow maps; the image that is drawn into, with its depth;
- the pictures of the clumps; the lists of blades and clumps; the pipelines that draw them;
  which clumps are pictures right now.

1. Which of them does `GrassField` own, and which does it borrow from the demo, anew in each frame?
2. For each that it borrows: what would you see if it had one of its own?
3. One thing looks impossible. The first step of the frame makes the lists. For that it
   needs the matrices of the shadow maps, to find out which clump throws a shadow into your
   view. But the program works these matrices out in the *second* step, in `RecordShadows`.
   Is that a mistake?

**Acceptance:** compare the first question with the members of `GrassField.h`. What it
borrows comes in through `Initialize`, `Prepare` and `GrassFrame`. And for the third you can
say when each of the two steps really runs.

**Transfer:** somebody wants to light Horizon by Chapter 22's deferred path. What stays as
it is in the grass, and what does not? (Chapter 22, [section 10](DeferredShadingTiles.md#10-what-stays-forward) has asked something like
that.)

<details>
<summary>Hint 1: who else needs it?</summary>

What nobody else on the island ever looks at can belong to the grass.

</details>

<details>
<summary>Hint 2: two of a kind</summary>

Think of a tree beside the grass. With two shadow maps, onto what does the shadow of the tree fall?

</details>

<details>
<summary>Hint 3: recorded is not run</summary>

`Record` writes down what the graphics card shall do. When does it begin to do it?

</details>

<details>
<summary>Worked solution: own and borrowed</summary>

It owns the pictures, the lists, the pipelines, and the decision who is a picture. (In the
Grass demo it also draws the ground. On the island it borrows that as well.) All the rest is
borrowed:

| Borrowed | If the grass had one of its own |
| --- | --- |
| the camera | grass that slides over the ground when you turn |
| the lights | grass in the sun beside a tree in the shade |
| the wind | the grass bends one way, and the oak the other (Chapter 42) |
| the shadow maps | no tree throws a shadow onto the grass, and no grass onto a stone |
| the image and its depth | two images, and nobody knows which of the two is in front |

The matrices are no mistake. While the steps are *recorded*, nothing runs. The CPU writes
the matrices before it submits the frame, and what was written before that is there for
everything in it, for the first step as well.

**The transfer.** Which clumps there are, and which of them are pictures: that stays. The
end of the fragment shader changes. In place of a color it would write what Chapter 22's
pass writes. But light comes *through* a blade, and the lighting pass there has only one
kind of surface. So it would need a number that says "this is grass". And that path has one
sample in a pixel. So the soft edges go, those of the blades and those between blades and
pictures. Or the grass stays what it is, and is drawn after the lighting pass.

</details>

## 10. Give The Camera And Sun Separate Decisions

### Checkpoint 8: a low sun

Start the Grass demo with the sun low behind you:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --grass-view grazing --sky sun --clouds 0 --msaa 4 `
    --grass-sun-elevation 5 --grass-sun-azimuth 180
```

Read **Camera blades** and **Caster blades** under **Budget**. A **caster** is what throws a
shadow. **Work it out:**

1. How long is the shadow of a blade that is 70 cm high, if the sun stands 5° above the
   horizon? Which way does it fall? So which grass throws its shadow onto the first metres
   of the meadow before you?
2. Why are there so many more casters than blades for the camera?

<details>
<summary>Check your answers</summary>

1. 0.7 m / tan 5° = 8 m, and away from you. So it is the grass that stands up to 8 m *behind* you.
2. All round you stands grass that you do not see, and whose shadow may lie in your view. On
   a laptop there were 97,000 blades for the camera and 372,000 for the shadow maps.

</details>

Now put the fault in, build, and look at the same view:

```powershell
git apply .\Tests\TutorialHarness\Stages\Patches\ch48-caster-ownership.starter.patch
```

What do the two numbers say? And what do you see?

<details>
<summary>Check your answer</summary>

**Caster blades** falls to about a third, 116,000. Nearly all that is behind you is gone
from the shadow maps.

And you see nothing. The meadow looks as before. The blades right before you shade what is
behind them already, so in dense grass nobody misses the shadows from behind. It would take
a single tuft behind you and bare ground in front of you. There are mistakes that only a
number shows, and this is one of them.

</details>

<a id="ch48-caster-ownership"></a>

### Attempt CH48-caster-ownership: two who need the same clump

The generator looks at a clump, and decides what is made of it. Two want something from it:
the camera, and the shadow maps. Each of them can take blades, or a picture, or nothing at
all. The picture for the sun is another one than that for you, because the sun looks from
another side.

- The generator drops a clump that nobody needs. Write down the condition.
- Fill in this table. The blades of a clump are written once, and both can draw them:

  | The camera wants | The shadow maps want | Are blades written? | What must the camera's draw skip? What the shadow's? |
  | --- | --- | --- | --- |
  | blades | a picture | | |
  | a picture | blades | | |
  | a picture | a picture | | |
  | nothing | blades | | |

- One and the same number cannot say all that. What does each clump need?

**Acceptance:** the table has no line in which a clump is drawn twice into the same image,
and none in which it is missing. Then repair the marked line in
`Shaders/Grass/GrassGenerateKernel.glsl`. In checkpoint 8 **Caster blades** goes back to its
old number.

**Transfer:** in Chapter 26 the generator also throws away what is hidden behind a hill, by
last frame's depth. Whom may it ask that for: the camera, the sun, or both?

<details>
<summary>Hint 1: and, or</summary>

A clump may go when the camera does not need it *and* the shadow maps do not.

</details>

<details>
<summary>Hint 2: if one of the two needs them</summary>

Blades are written as soon as one of the two wants blades. Then the other one finds blades
in the list that are not meant for it.

</details>

<details>
<summary>Hint 3: two of each</summary>

Two weights: how far is this clump a picture for the camera, and how far for the sun? And
two yes-or-no: is it in view at all, for the one and for the other?

</details>

<details>
<summary>Worked solution: two weights and two bits</summary>

| The camera wants | The shadow maps want | Blades written? | Skipped |
| --- | --- | --- | --- |
| blades | a picture | yes | the shadow's draw skips the blades, the camera's draw the picture |
| a picture | blades | yes | the camera's draw skips the blades, the shadow's draw the picture |
| a picture | a picture | no | nothing |
| nothing | blades | yes | the camera's draw skips the blades |

Each blade and each clump carries both weights. A blade also has two bits that say who needs
it at all. (A clump does not need them: a weight of 0 says it.) A vertex shader that finds a
blade or a picture that is not for it moves it off the screen, before any pixel is touched.

```glsl
    bool casterNeeded = false;
    bool shadowDepthFits = true;
    float shadowScale = 0.0;
    if (grass.shadowCandidates != 0u && (shadowData.flags & SHADOW_FLAG_ENABLED) != 0u)
    {
        for (uint cascade = 0u; cascade < min(shadowData.cascadeCount, uint(SHADOW_CASCADE_COUNT)); ++cascade)
        {
            if (grassClumpInClip(shadowData.cascadeViewProjection[cascade], root, physicalRadius))
            {
                casterNeeded = true;
                shadowDepthFits = shadowDepthFits && grassClumpInsideDepth(
                    shadowData.cascadeViewProjection[cascade], root, physicalRadius);
                shadowScale = max(shadowScale, grassClumpShadowScale(shadowData.cascadeViewProjection[cascade],
                    shadowData.mapResolution));
            }
        }
    }
    if (!cameraNeeded && !casterNeeded) { return; }
```

In the exercise `casterNeeded` was set to `cameraNeeded`. (`grassClumpInClip` asks whether a
ball lies in the box of a cascade. The rest finds out how large the clump is on the shadow
map. Its picture gets the same tests as the one for the camera: small enough, flat enough,
and seen from a side that was taken. On a slope that leans away from a low sun there is no
such side. Then the shadow comes from blades, although you see a picture.)

**The transfer.** Only the camera ([its optional section](GrassOcclusionCulling.md)). That *you* do not see a clump
behind a hill says nothing about the sun. Its shadow may lie on the hill's top, right before
your eyes.

</details>

### What a picture says about a normal

A picture is blended from four, each taken from another side (Chapter 46). Take a blade that
you see nearly from its edge. The one camera saw its front, and the next one its back. Both
have written down a normal that points *to the camera*.

**Work it out:** the one has written (0, 0, 1), the other (0, 0, −1). You look from between
the two, and get half of each. What is the normal? And what light does it get?

<details>
<summary>Check your answer</summary>

(0, 0, 0). That is no direction. The shader makes one long of whatever rest is left, so the
light on such blades is a matter of chance.

</details>

So each normal has to be turned to *your* side first, and blended after that. But the blades
are lit as if they were round. The stored normal is not the face of the blade. It is
`normalize(F + E)`: the face, plus a piece `E` across the blade, to the edge.

<a id="ch48-capture-facing"></a>

### Attempt CH48-capture-facing: the other side of a blade

```cpp
vec3 grassClumpOrientNormal(vec3 rounded, vec3 face, vec3 ray);
```

`rounded` is the stored normal, `face` the stored face, and `ray` the way to your eye. If
you look at the side that the camera saw, `rounded` is right as it is. If you look at the
other side, what is it then?

- Draw the blade cut across, as a short line, and an eye on each side. Which of the two
  parts, `F` and `E`, changes when you walk round it?
- So why is `-rounded` wrong?
- You do not have `E`. But it stands at a right angle to `F`. How do you turn round only
  that part of `rounded` that lies along `F`?
- Where a pixel is only partly grass, both vectors are shorter than 1. Your formula has to
  stand that.

```powershell
git apply .\Tests\TutorialHarness\Stages\Patches\ch48-capture-facing.starter.patch
```

**Acceptance:** `F` = (0, 0, 1) and `E` = (0.5, 0, 0), so `rounded` is (0.45, 0, 0.89). From
behind it has to become (0.45, 0, −0.89), and `-rounded` would be (−0.45, 0, −0.89). Then
`TutorialGrassClumpTests`.

**Transfer:** far away, a texel of the picture is already the mean of many blades, and so is
its normal. Does your function help there, too? What was lost?

<details>
<summary>Hint 1: what stays when you walk round</summary>

The edge at your right is at your left when you stand on the other side. But it is still the
same edge, at the same place in the world.

</details>

<details>
<summary>Hint 2: how much of it lies along the face</summary>

`dot(rounded, face)` says how much, if `face` is 1 long. If it is not, divide by `dot(face, face)`.

</details>

<details>
<summary>Hint 3: take it away twice</summary>

Once, and nothing is left along `F`. Once more, and it points the other way.

</details>

<details>
<summary>Worked solution: a reflection</summary>

![A blade's cross-section, twice. Left, the eye on the captured side: the face normal F, the edge offset E along the blade's width, and the rounded normal R = normalize(F + E) leaning toward the edge. Right, the eye on the other side: the physical normal is normalize(-F + E), which is R reflected across the blade's plane, with the same lean toward the edge; -R would also reverse the rounding.](images/rounded-blade-face-and-edge.svg)

```cpp
PF_CLUMP_FUNCTION vec3 grassClumpOrientNormal(vec3 rounded, vec3 face, vec3 ray)
{
    // Flip only the face component: negating the rounded normal would also
    // reverse the blade-edge rounding that both sides share.
    float square = dot(face, face);
    if (square <= 1e-12f || dot(face, ray) >= 0.0f) { return rounded; }
    return rounded - face * (2.0f * dot(rounded, face) / square);
}
```

This is what a mirror does that lies in the blade. The length of the vector stays the same.
(That is important for the next attempt.) `-rounded` would round the blade the wrong way:
its left edge would be lit like its right one.

**The transfer.** Hardly. It turns the mean, and not each of the blades that are in it. If
two of them faced opposite sides, they have canceled out before you got to see them. All
that is left of it is that the mean is *shorter* than 1.

</details>

### Checkpoint 9: three kinds of light

Repair everything first. Then go through **Grass shading** at **Wind edge**: **Legacy
fade**, **Filtered blades**, **Blade lighting**. (At the start these are
`--grass-surface legacy`, `filtered` and `blades`.) Look at the grass from 25 m on.

**Legacy fade** is Chapter 27's way, and you know its light from checkpoint 3. Why did
Chapter 27 do that? A far blade is smaller than a pixel. Its highlight is a tiny white spot
that comes and goes. If all normals face like the ground, that is over. But a blade does not
lie down because you walk away.

**Work it out:** can one keep the normals of the blades, and yet have no glitter? A pixel
holds many blades that face a little differently. Each has a small, sharp highlight. What
does the pixel have, all in all?

<details>
<summary>Check your answer</summary>

Many small highlights, each at a slightly different place. Together that is one *wide*
highlight, and a weak one. So leave the normal alone, and make the surface rougher, the more
the blades in the pixel differ.

</details>

<a id="ch48-filtered-blade-lighting"></a>

### Attempt CH48-filtered-blade-lighting: how wide is the highlight?

How do you know how much the blades of a pixel differ? The last attempt has said it: the
more they differ, the shorter is the mean of their normals. Write

```cpp
float grassFilteredAlpha(float roughness, float normalLength, float gradientVariance);
```

- `roughness` is the blade's own, 0.43 at first. The highlight works with its square,
  `alpha` (Chapter 15, section 9).
- `normalLength` is the length L of the mean normal, from 0 to 1. How much the normals
  spread is (1 − L) / L.
- `gradientVariance` is a second source for the same thing. Blades that are drawn as
  triangles have no mean. For them the shader asks how much the normal changes from this
  pixel to the next. It is 0 for pictures.
- What spreads is added to the *square* of `alpha`.

**Acceptance:** one single blade that fills the pixel, L = 1, keeps its own `alpha`. The
shorter the mean, the larger the result. It is never above 1, and there is a result for L =
0 as well. For 0.43 and L = 0.9: 0.185 becomes 0.38. Then compare with the function in
`GrassClumpSource.h`.

**Transfer:** two blades fill a pixel, half each. The light comes from the left. The one
faces left, the other faces right. What is the mean of their *light*? And what light does
the mean of their *normals* get?

<details>
<summary>Hint 1: begin with one blade</summary>

Which spread does L = 1 give? What is left of the formula then?

</details>

<details>
<summary>Hint 2: under the root</summary>

You add in squares, so there is a root at the end.

</details>

<details>
<summary>Hint 3: the two ends</summary>

For L = 0 you must not divide by L. And a surface cannot be rougher than 1.

</details>

<details>
<summary>Worked solution: <code>grassFilteredAlpha</code></summary>

```cpp
PF_CLUMP_FUNCTION float grassFilteredAlpha(float roughness, float normalLength, float gradientVariance)
{
    float alpha = roughness * roughness;
    float meanLength = clamp(normalLength, 0.0f, 1.0f);
    float variance = (1.0f - meanLength) / max(meanLength, 1e-3f) + max(gradientVariance, 0.0f);
    return sqrt(clamp(alpha * alpha + variance, 0.0f, 1.0f));
}
```

It is an estimate, and a good one only for the highlight.

**The transfer.** The one gets all the light, the other none: the mean is one half. The mean
of the two normals is (0, 0, 0). From that you cannot get one half back. So the light of a
mean normal is not the mean of the light, whatever you do with the roughness.

That is what **Filtered blades** does wrong: it blends the normals of four pictures, and
lights the result once. **Blade lighting** lights each of the four by itself, and blends the
*light*. It is what the program uses. It costs something. On a laptop with an RTX 4060 a
frame at **Stream** took 12.9 ms on the graphics card, and 10.8 with **Legacy fade** (1,920
× 1,080, four samples, a reach of 180 m, and no shadows from the grass). (Inside a single
texel the normals are still a mean. For that there is no cure here.)

</details>

## 11. Measure The Whole Trade

A clump as a picture is 2 triangles, and as blades it is 80 or more. Is it faster?

**Work it out:** what does the graphics card have to do for one pixel of a picture that it
does not have to do for a pixel of a blade? Look at `clumpView` and `main` in
`Shaders/Grass/GrassClumpFragmentKernel.glsl`, and count the reads. And what does it have to
do for the pixels of the square where there is *no* grass?

<details>
<summary>Check your answer</summary>

It reads five times for each of the four pictures, so twenty times. It lights the result
four times. And it works out its own depth, so the graphics card cannot throw it away
beforehand when something stands in front of it (as with Chapter 40's trees). For the empty
pixels of the square it does all the reading as well, only to find out that there is
nothing.

So fewer triangles are one side of it, and more work for each pixel the other.

</details>

<a id="ch48-measured-budget"></a>

### Attempt CH48-measured-budget: prove it or drop it

Find out on your computer whether the pictures save time, and where. Chapter 40 has shown
the flags for measuring ([its table](40-Forests-To-The-Horizon.md#ch40-measure-the-whole-forest)). For the grass come these:

| Flag | What it does |
| --- | --- |
| `--grass-impostors 0` | Every clump is drawn as blades |
| `--coast-sea 0` | Leaves out the water, whose time would be in the same row |
| `--grass-shadows 0` | No shadows from the grass |
| `--grass-proxy-pixels 24` | A clump is *only* a picture when its blades are 24 pixels high or less (12 at first). Between that and 32 both are drawn, each in some of the pixels |

- Write down before you measure: which passes get cheaper with the pictures, and which may
  get more expensive?
- What has to be the same in both runs, so that the comparison is fair?
- Measure at **Wind edge**, with a reach of 120 m: with and without pictures, and the
  pictures once with 12 and once with 24 pixels.
- First look at **Grass camera blades** and **Grass camera clumps** in all three cases.
  **Predict** which of the two numbers is different between 12 and 24 pixels.

**Acceptance:** a table with the time of the grass, of the shadows and of the whole frame on
the graphics card, for all three, measured twice. You can say for each row why it is as it
is. If the pictures are slower at one place, that is a result, too.

**Transfer:** why can the same pictures be slower when you stand in the grass, in a window
with 2,160 lines, and still be worth it for a thin, far meadow?

<details>
<summary>Hint 1: a fair pair</summary>

Not another meadow, not another wind, not another day. Only one flag is different.

</details>

<details>
<summary>Hint 2: both at once</summary>

With 1,080 lines a blade of 70 cm is 32 pixels high at 20 m, 24 at 27 m, and 12 at 55 m.
What is drawn between 20 and 27 m, and what between 27 and 55?

</details>

<details>
<summary>Hint 3: the columns of the file</summary>

`gpu_pass_7_ms` is the grass, its list and its draws. `gpu_pass_0_ms` are the shadow maps,
`gpu_render_ms` is the whole frame, and `triangles` counts them.

</details>

<details>
<summary>Worked solution: three runs</summary>

```powershell
$common = '--demo', 'Horizon', '--horizon-view', 'Wind edge', '--sky', 'sun', '--clouds', '0', '--coast-sea', '0',
    '--grass-canopy', '0', '--coast-grass-reach', '120', '--grass-reach-fade', '0',
    '--width', '1920', '--height', '1080', '--msaa', '4', '--present', 'immediate',
    '--fixed-dt', '0.016666667', '--frames', '720', '--warmup', '120'
$game = './Build/Artifacts/Release/SandboxGame/SandboxGame.exe'
& $game @common --grass-impostors 0 --benchmark blades.csv
& $game @common --grass-impostors 1 --grass-proxy-pixels 12 --benchmark pictures-12.csv
& $game @common --grass-impostors 1 --grass-proxy-pixels 24 --benchmark pictures-24.csv
foreach ($name in 'blades', 'pictures-12', 'pictures-24') {
    $rows = Import-Csv "$name.csv"
    foreach ($column in 'gpu_pass_7_ms', 'gpu_pass_0_ms', 'gpu_render_ms', 'triangles') {
        $sorted = @($rows.$column | ForEach-Object { [double]$_ } | Sort-Object)
        '{0,-12} {1,-14} median {2,12:N2}' -f $name, $column, $sorted[[int](0.5 * $sorted.Count)]
    }
}
```

What you may expect: the triangles go down. The list takes about as long as before, because
the shader looks at every clump either way. The draws are the open question, and the answer
depends on your graphics card, on the size of the window, and on how much of the grass is
close to you.

**The two numbers.** There are as many pictures with 24 pixels as with 12, because they
begin at 32 in both cases. But there are a third fewer blades. With 12 pixels every clump
between 20 and 55 m is *both*: some of its pixels come from the blades, the others from the
picture, and all its blades are still written and sent. With 24 pixels that is so only up to
27 m. (Worked out for this place it is about 56,000 blades without pictures, 33,000 with 12
pixels, and 21,500 with 24, and 2,500 pictures both times.)

**The transfer.** Close to you a picture is large, and most of it is empty. Each pixel costs
twenty reads, and with 2,160 lines there are nine times as many as with 720. Far away it is
the other way round. A clump is a few pixels then, but as blades it would still be 80
triangles. And with triangles smaller than a pixel a graphics card is at its slowest.

(The memory does not speak for the pictures. They need 117 MB, and the lists for the blades
stay as large as they are, since the program lets you switch while it runs.)

</details>

### Checkpoint 10: your own table

If the pictures won, put the better one of the two numbers into **Grass impostor**. Then
look at **Wind edge** once more, and move. Do you see where the blades end? If so, the
number is too large, however fast it is. (If the blades won, untick **Grass clump
impostors**, and you know why.)

---

## Exit check

- [ ] `git checkout -- Shaders Source`, build, and both small programs say `PASS` everywhere.
- [ ] The tour of section 1 says `PASS`.
- [ ] At **Coast dunes** you cannot see through any clump near you, and at **Wind edge**
      there is no light strip from 25 m on.
- [ ] With **Hill height** 2 and **Hill spacing** 5, every blade of the Grass demo stands on
      the ground.
- [ ] In checkpoint 8's view **Caster blades** is several times as large as **Camera blades**.
- [ ] In the Debug build the validation layer stays silent, with `--msaa 1` and with
      `--msaa 4`, when you resize the window, and when you choose another demo and come
      back.

## Sources

- The Khronos Group, [GLSL 4.60, operators](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.4.60.html#operators): `%` with a
  negative number.
- The Khronos Group, [host writes before a submit](https://docs.vulkan.org/spec/latest/chapters/synchronization.html#synchronization-submission-host-writes):
  why the matrices of the sun may be written after the step that needs them was recorded.
- Michael Toksvig, [Mipmapping Normal Maps](https://developer.download.nvidia.com/assets/gamedev/docs/Mipmapping_Normal_Maps.pdf), 2005: what
  the length of a mean normal says about the highlight. The function here is simpler.
- Yusuke Tokuyoshi and Anton Kaplanyan, [Improved Geometric Specular Antialiasing](https://yusuketokuyoshi.com/papers/2019/ImprovedGeometricSpecularAA.pdf),
  2019: the same out of the change from pixel to pixel.

This is the end of the three chapters about clumps (46 to 48). [Chapter 53](53-Rolling-Wind.md) gives this grass a wind that rolls over it, and
[Chapter 58](58-Grass-To-The-Horizon.md) lets it go on past the pictures, to the horizon.

Return to the [routes](../VulkanTutorial.md#routes), and choose a branch.
