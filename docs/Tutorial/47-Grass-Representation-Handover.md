# 47 — Grass Representation Handover

> **The finished program.** You work in it on this page. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Goal:** a clump of grass that gets small on the screen becomes one of Chapter 46's pictures, and
when you come closer it becomes sixteen blades again. It has to be the same clump before and after.
There are five ways to get that wrong, and each has a section.

**Form:** problems over the assembled reference. That is the finished program, and here it is the
Grass demo. In two prepared exercises you write four short functions. The fifth problem is on paper.

### Checkpoint route

| Checkpoint | What you do | What you see |
| --- | --- | --- |
| 1, at the start | Walk through the meadow and watch one clump | It changes, and it does not |
| 2, in section 2 | Write two functions | The pictures come in |
| 3, in section 3 | Look at a meadow from above that has a fault | Something is wrong with the pictures |
| 4, in section 3 | Write a function, repair a line | The fault is gone |
| 5, in section 4 | Write the way back out of the wind | The whole meadow leans, near and far |

**ROADMAP:** step 21+ — the Grass demo grows.

**Prerequisites:** [Chapter 46](46-Capturing-Grass-Clumps.md): the pictures of a clump, and what a
texel of them holds. And from earlier chapters:

- [Chapter 40, section 2](40-Forests-To-The-Horizon.md#2-exactly-one-owner): one thing decides who
  draws a tree;
- Chapter 27: wind ([section 2](27-Grass-Look.md#2-wind)) and coverage
  ([section 4](27-Grass-Look.md#4-a-minimum-width-as-coverage));
- [Chapter 26, section 1](26-Grass-GPU-Generation.md#1-a-field-is-a-function-of-position): a blade gets
  its random numbers from its place in the world;
- [Chapter 37's section 5](ObjectsLevelsAndTrees.md#5-height-on-screen): how high a thing is on the
  screen;
- Chapter 18: the samples of a pixel ([section 2](18-Anti-Aliasing.md#2-how-msaa-works)), and alpha to
  coverage ([section 8](18-Anti-Aliasing.md#8-alpha-to-coverage-for-cutouts));
- [Chapter 11, section 13](11-Meshes.md#13-how-normals-move-the-normal-matrix): why a normal does not
  move like a point;
- Chapter 38, [section 6](GroundMaterialsCloseUp.md#6-tiling-in-metres-derivatives-before-branches-and-a-tint):
  how the graphics card finds the mip level, and when it cannot.

---

## Start with a walk

In the folder of the finished program:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --grass-route traverse --sky sun --clouds 0 --msaa 4 --grass-debug-view lod
```

The camera walks through the meadow by itself, 24 m in 12 seconds, and begins anew. You see the LOD
view, as in Chapter 46.

### Checkpoint 1: the same clump

Choose one of the nearest magenta clumps in front of you, and follow it with your eyes until
it is green.

1. What changes on the way?
2. What stays the same? Then look at it once more without the colors: open **Debug** in
   Grass's panel, and choose **Shaded** in the list **View**.

<details>
<summary>Check your answers</summary>

1. Magenta is a picture. It gives way to blue, the coarse blades, in a fine grid of single
   pixels. Later blue turns yellow, and yellow goes over into green, the fine blades. So a
   picture became sixteen blades, and the blades became finer ones.
2. The place, the height, the direction in which it faces, and how dry it is. It is the same clump.
   (Only how it bends in the wind changes a little. Section 4 comes to that.)

</details>

Nobody carries these things over from the picture to the blades. Every frame the compute
shader makes the whole meadow anew. How does it know which clump it was?

---

## 1. Keep The Plants

The compute shader of Chapter 26 went through a grid of cells. For each cell it made random
numbers, and out of them a blade. Now a cell holds a clump of sixteen blades. It gets random
numbers for its place, and for which of the four clumps of Chapter 46 it is. Its size, the
way it faces, its dryness and when it sways it shares with about a dozen neighbors: that
comes from the nearest of Chapter 27's large clumps.

**Work it out:** there are two lists, one of pictures and one of blades. The shader writes
each clump into one of them, or into both. In which order do the clumps stand in such a
list? May any of these numbers depend on the place in the list?

<details>
<summary>Check your answer</summary>

In any order. Thousands of threads write at once, and `atomicAdd` gives out the places as they come
(Chapter 21, section 2). In the next frame it is another order.

So nothing may depend on it. Otherwise a clump would be another one in each frame, and the
meadow would flicker. All numbers come from the cell and its place, and before it is decided
whether the clump is a picture.

One of these numbers, its **rank**, decides whether the clump grows at all: it grows where
the meadow is dense enough for its rank. (Near that limit it fades, so that it does not pop
when you walk.) So there are not more or fewer clumps when some of them become pictures.

</details>

### The exercise: `ch47-grass-handover`

In PowerShell 7, in the folder of the finished program:

```powershell
.\Tests\TutorialHarness\Stages\Invoke-LearningStage.ps1 -Stage ch47-grass-handover -Variant Starter -Configuration Release -ReuseNativeDependencies -ExpectIncomplete
```

It ends with `PASS`: one check has failed, the one that waits for you in section 2. (If it
stops with `Stage source already exists`, you have a copy from an earlier time. Rename its
folder, `Starter`, and start the line again.)

The copy is in `Build/LearningStages/ch47-grass-handover/Starter/Source/`. All that you
write for sections 1, 2 and 4 goes into one file there, `Shaders/Grass/GrassClumpSource.h`.
It is read by the shader compiler and by the C++ compiler. So a small test can call your
functions without a graphics card.

Two of the functions that you will write are finished in this copy. These lines take their
bodies out, and put `return 0;` and `return point;` there. Start them before you open the
file:

```powershell
$file = 'Build/LearningStages/ch47-grass-handover/Starter/Source/Shaders/Grass/GrassClumpSource.h'
(Get-Content $file -Raw) -replace '(?s)(int grassClumpCell\(.*?\{).*?\n\}', "`$1`n    return 0;`n}" `
                         -replace '(?s)(vec3 grassClumpUnlean\(.*?\{).*?\n\}', "`$1`n    return point;`n}" | Set-Content $file -NoNewline
```

<a id="ch47-stable-clump-identity"></a>

### Attempt CH47-stable-clump-identity: a number for each clump

The compute shader knows a clump by two numbers: in which tile of the meadow it is, and
which clump it is in this tile. Make one number out of them. Do it for one direction only;
for the other it is called once more.

In `GrassClumpSource.h`, write `grassClumpCell`.

- `tile` is the number of the tile, 4 m wide each. It can be negative: left of the middle of
  the world are the tiles −1, −2 and so on.
- `local` counts the clumps in the tile, from 0.
- `bladesPerSide` is how many blades stand along one side of a tile. A clump has four of
  them on each side (`GRASS_CLUMP_SIDE`).
- No two clumps in a row may have the same number, and the numbers have no gap. The clump
  right of the last one in tile −1 is the first one in tile 0.

**Acceptance:** on paper, with 40 blades on a side: tile 0, clump 3; tile 2, clump 0; tile
−1, clump 9; tile −1, clump 0. Then checkpoint 2.

**Transfer:** you could also get the number from the place, by dividing it by the width of a
clump and cutting off what stands behind the point. What goes wrong at the middle of the
world? And what would you see if you let the order of the tiles in the list decide?

<details>
<summary>Hint 1: how many fit into a tile?</summary>

40 blades on a side, four in each clump. How many clumps lie between the beginning of tile 0 and the
beginning of tile 2?

</details>

<details>
<summary>Hint 2: left of the middle</summary>

The numbers count to the right there, too. In tile −1 the first clump has the smallest
number, and the last one has the largest.

</details>

<details>
<summary>Hint 3: two kinds of whole numbers</summary>

`tile` is an `int`, and `bladesPerSide` a `uint`, which knows nothing below 0. Make an `int`
of what you multiply with.

</details>

<details>
<summary>Worked solution: <code>grassClumpCell</code></summary>

```cpp
    return tile * int(bladesPerSide / GRASS_CLUMP_SIDE) + local;
```

On paper: 3, 20, −1 and −10.

**The transfer.** Cutting off goes towards 0. The first clump on the left of the middle and
the first on the right would both get the number 0, and there would be twins all along the
line. `floor` would be right.

The order of the tiles changes whenever you walk. So all clumps would change with each step.
(The program may write the tiles into its list in any order. The clumps come out in another
order then, and each of them is the same as before.)

</details>

---

## 2. Spend An Error Budget

In Chapter 40 a tree changed at 490 m. **Work it out:** a clump of ordinary size is 0.7 m
high. (They go from 0.4 to 1 m.) You look at the meadow with a picture angle of 60°, first
in a window with 720 lines, and then on a screen with 2,160. How far away is a clump that is
12 pixels high, in the one and in the other? What would you see on the large screen if the
border were fixed in metres?

<details>
<summary>Check your answer</summary>

In the small window, one metre at a distance of one metre is 720 / (2 · tan 30°) = 623
pixels high. So 0.7 · 623 / 12 = 36 m. On the large screen everything is three times as
large, so it is 109 m.

With a border at 36 m you would see pictures there that are 36 pixels high. That is large
enough to see that they are pictures. The same happens if you look through a stronger lens.

</details>

So the border is one in *pixels*. From 32 pixels up a clump is made of blades only, from 12
down it is a picture only, and between them it goes over from the one to the other.

<a id="ch47-projected-handover"></a>

### Attempt CH47-projected-handover: how much of it is a picture?

Write `grassClumpWeight`. In the exercise it says that nothing ever becomes a picture:

```cpp
    return 0.0f; // TODO: hand over the same source group using its projected size.
```

- `pixels` is how high the clump is on the screen now. (It is worked out from the depth
  straight ahead, and not from the distance: at the edge of the picture a clump is as large
  as in the middle, if both are equally deep.)
- `fullGeometryPixels` is 32, `fullProxyPixels` is 12. In the panel they are **Full geometry
  (px)** and **Full impostor (px)**.
- What comes back is 0 for "only blades" and 1 for "only a picture". Between them it changes
  smoothly, and never goes back.

**Acceptance:** on paper: how much of a clump is a picture at 40, 32, 22, 12 and 8 pixels?
Then checkpoint 2.

**Transfer:** you double the height of the window, and do not move. A clump was half a
picture before. What is it now? And what if you make the picture angle of the camera half as
wide instead?

<details>
<summary>Hint 1: which way round?</summary>

A small number of pixels gives a large answer, and a large one a small answer.

</details>

<details>
<summary>Hint 2: you know the curve</summary>

`smoothstep(a, b, x)` goes from 0 to 1 while `x` goes from `a` to `b`. You need the same,
but falling.

</details>

<details>
<summary>Hint 3: do not turn the two ends round</summary>

`smoothstep(32, 12, x)` looks like the answer, but it is not defined when the first end is
larger than the second. What is 1 minus something that rises?

</details>

<details>
<summary>Worked solution: <code>grassClumpWeight</code></summary>

```cpp
    return 1.0f - smoothstep(fullProxyPixels, fullGeometryPixels, pixels);
```

On paper: 0, 0, one half, 1 and 1.

**The transfer.** Twice the height of the window is twice the pixels: 44 and not 22. So it
is all blades again, and that is right, because you see more of it. Half the angle does
nearly the same. It makes everything about twice as large on the screen.

</details>

### One pixel, one of the two

A clump that is half a picture is in both lists. Both are drawn at the same place. **Work it
out:** each of them could throw dice in every pixel, and draw itself there in half of the
cases. In how many pixels would you see both then, and in how many nothing? How can the two
agree on it, without asking each other?

<details>
<summary>Check your answer</summary>

A quarter of the pixels would have both, and a quarter none. So the clump gets holes just
while it changes.

Both use the *same* dice. Each pixel has a fixed number between 0 and 1, from its place on
the screen. The picture draws itself where this number is below the weight. The blades draw
themselves where it is not. So each pixel has exactly one of the two:

```glsl
bool grassRepresentationVisible(float proxyWeight, bool proxy)
{
    bool selected = grassOrderedThreshold(ivec2(gl_FragCoord.xy)) < proxyWeight;
    return selected == proxy;
}
```

The numbers repeat every 4 × 4 pixels. That is the fine grid that you saw on your walk.

</details>

### Checkpoint 2: the pictures come in

Build the exercise, with the same line, but with `-Action Build` in place of
`-ExpectIncomplete`. (If it says `Build failed:` and a name, the compiler's own words are in
`Build/LearningStages/ch47-grass-handover/Starter/Evidence/Release/`, in the file with that name and `-build.log`.
If it speaks of the engine, it is `PillowFortEngine-build.log`.) Then ask the small test. It opens no window:

```powershell
& ./Build/LearningStages/ch47-grass-handover/Starter/Source/Build/Artifacts/Release/TutorialGrassClumpTests/TutorialGrassClumpTests.exe
```

Among its lines there have to be these two:

```text
PASS: projected clump handover is bounded and monotonic
PASS: clump world identity survives negative tile boundaries
```

One other line begins with `FAIL`. It speaks of the lean, and that is section 4. (The first
of the two lines says `PASS` also if your weight jumps from 0 to 1. On the walk you see it:
then there is no fine grid.)

Then go for the walk of checkpoint 1 with the program of the exercise:

```powershell
& ./Build/LearningStages/ch47-grass-handover/Starter/Source/Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --grass-route traverse --sky sun --clouds 0 --msaa 4 --grass-debug-view lod
```

Before, there was no magenta in it. Now it begins about 14 m from you, and from 36 m on
nearly all is magenta. What is still blue there is a tall clump, or it stands on a slope. A
picture is flat at its foot, and on a slope it would float, so the program does not take one
there.

---

## 3. Make Coverage Observable

The pictures have the right form, the right color, and the right normals: the checks of
Chapter 46 say so. And still a meadow can go wrong. The second exercise begins with such a
one:

```powershell
.\Tests\TutorialHarness\Stages\Invoke-LearningStage.ps1 -Stage ch47-explicit-coverage -Variant Starter -Configuration Release -ReuseNativeDependencies -ExpectIncomplete
```

### Checkpoint 3: the meadow from above

```powershell
& ./Build/LearningStages/ch47-explicit-coverage/Starter/Source/Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --grass-view aerial --grass-flat 1 --grass-wind 0 --grass-shadows 0 `
    --grass-geometry-pixels 41 --grass-proxy-pixels 40 `
    --sky sun --clouds 0 --msaa 4 --grass-debug-view normals
```

You look straight down from 25 m, on flat ground, without wind, and the grass throws no
shadows. A color is a direction, as on the sheets of Chapter 46. From here a clump is 10 to
24 pixels high. The flags in the middle make a picture of everything below 40, so all clumps
are pictures, but for a few around the ball.

**Work it out:** look at the clumps, and then untick **Clump impostors**. What is wrong with
the pictures? They have the right direction in each texel. What else has a texel said that
somebody did not listen to?

<details>
<summary>Check your answer</summary>

The clumps are thick blobs with hard edges, as if somebody had cut them out of paper. The
blades are thin and have gaps between them.

A texel also says how much of it is grass: its alpha. A pixel that is one part grass and
three parts ground is drawn all grass here.

</details>

In Chapter 18 a leaf had the same trouble, and the answer was alpha to coverage: the
graphics card takes the alpha, and fills that part of the pixel's samples. But *how* it does
that is up to the maker of the card. With grass one sees the difference: the same meadow was
full on one card and thin on another. So here the shader itself says which samples are
filled. It writes a number into `gl_SampleMask`, one bit for each sample.

<a id="ch47-explicit-sample-coverage"></a>

### Attempt CH47-explicit-sample-coverage: a third of a pixel

A pixel has four samples. How do you fill 30 % of it?

First write the function that answers this: `grassCoverageSamples` in
`Shaders/Grass/GrassCoverageRules.h`, in the folder of the second exercise. Both compilers
read this file, too. These lines take out what you will write, and put `return 0u;` there.
Start them before you open the file:

```powershell
$file = 'Build/LearningStages/ch47-explicit-coverage/Starter/Source/Shaders/Grass/GrassCoverageRules.h'
(Get-Content $file -Raw) -replace '(?s)(uint grassCoverageSamples\(.*?#endif).*?\n\}', "`$1`n    return 0u;`n}" | Set-Content $file -NoNewline
```

- `area` is the part of the pixel that is grass, from 0 to 1.
- `samples` is 4, or 1 if there is no multisampling.
- `rank` is a number from 0 to 15, and this time it is a pixel's. In each block of 4 × 4
  pixels every pixel has another one. The pixels with the small ranks are the first to be
  filled.
- What comes back is how many samples of this pixel are filled: a whole number.
- One pixel alone cannot be 30 % full. But a block of sixteen pixels has 64 samples. There
  it has to come out as near to 30 % as it can. If two numbers are equally near, it is the
  smaller one.

Then find out who does not listen to your answer. It is one line in
`Shaders/Grass/GrassCoverage.glsl`:

```glsl
    // TODO: preserve fractional area instead of filling every multisample.
    gl_SampleMask[0] = samples == 4u ? 15 : int(mask);
```

(Two lines above it, `yx` and two added numbers look like a mistake. They are none. They let
this pattern begin at another place than the one of section 2.)

**Acceptance:** on paper: an area of 0.3 and four samples. How many samples does each of the
sixteen pixels get, and how many is that in the block? Then checkpoint 4.

**Transfer:** somebody starts the program with `--msaa 1`. What becomes of an area of 0.3
now, and what will you see? And somebody else starts it with `--msaa 8`. What would you have
to change?

<details>
<summary>Hint 1: 1.2 samples</summary>

30 % of four samples are 1.2. Every pixel gets the 1. What is left is 0.2, and that has to
be shared out among the sixteen.

</details>

<details>
<summary>Hint 2: who gets one more?</summary>

0.2 of the pixels, so about three out of sixteen, and these are the ones with the smallest
ranks. But a pixel knows only its own rank. With what does it have to compare it?

</details>

<details>
<summary>Hint 3: a rank is a threshold</summary>

Make a number between 0 and 1 out of the rank, in the middle of its sixteenth: (rank + 0.5)
/ 16. The pixel gets one more if what is left is larger than this number.

</details>

<details>
<summary>Worked solution: the whole samples, and one more for some</summary>

```cpp
    samples = samples == 4u ? 4u : 1u;
    float expected = area * float(samples);
    uint whole = uint(expected);
    float threshold = (float(rank & 15u) + 0.5f) / 16.0f;
    return whole + (expected - float(whole) > threshold ? 1u : 0u);
```

And in `GrassCoverage.glsl`:

```glsl
    gl_SampleMask[0] = int(mask);
```

On paper: 1.2 samples. The ranks 0, 1 and 2 give the thresholds 0.03, 0.09 and 0.16, all
below 0.2. So three pixels get two samples, and thirteen get one. That is 19 of 64, or 29.7
%.

In the exercise all four samples were filled as soon as one was. So everything that was at
least a quarter full came out full, and even a pixel with a fifteenth of grass was a quarter
full on average.

(`grassCoverageMask` decides *which* samples are filled. It turns the choice from pixel to
pixel, so that it is not always the same corner.)

**The transfer.** With one sample a pixel is grass or it is not. An area of 0.3 fills five
pixels out of sixteen, in a fixed pattern, and you see the pattern: far grass looks like a
fine sieve. For eight samples the function would need the 8, and `grassCoverageMask` would
need masks with eight bits, in an order that is good for that. The program does not have
that, and it says so: with `--msaa 8` the demo does not start, and the log says
`supports 1x and 4x MSAA`.

</details>

### Checkpoint 4: soft edges

```powershell
.\Tests\TutorialHarness\Stages\Invoke-LearningStage.ps1 -Stage ch47-explicit-coverage -Variant Starter -Configuration Release -ReuseNativeDependencies -Action Verify
```

(Close the program first.) It has to end with `PASS`. If it does not, the logs in
`Build/LearningStages/ch47-explicit-coverage/Starter/Evidence/Release/` say why. One of them has a line with `FAIL` in it. Or, if the script said `Build
failed:` and a name, it is the file with that name and `-build.log`.

(One of its checks draws sixteen strips, each a little fuller than the one before, and reads
back from the graphics card how bright they came out.)

Then look at the meadow from above once more. The clumps have the same outline as before.
But now you see the ground through them, and their edges are soft. When you tick **Clump
impostors** off and on, the meadow stays about as full as it was. (The blades have become
thinner, too. They go through the same line.)

---

## 4. Animate Derived Data

The pictures were taken of a clump that stands upright. But there is wind.

**Work it out:** you could take new pictures in every frame, of the clump as it leans now.
Why does that not work? Think of how many clumps there are, and whether they all lean alike.

<details>
<summary>Check your answer</summary>

Gusts run over the meadow. Each clump leans in its own way, at each moment, and there are
tens of thousands of them. You would need the 56 pictures of its kind for each of them, in
every frame.

</details>

So the pictures stay as they are. The clump leans in one piece: every point moves along with
the wind, the more the higher it is, and the clump gets a little lower while it leans. This
function does it, `grassClumpLean`:

```cpp
    return vec3(point.x + wind.x * sineCosine.x * point.y, sineCosine.y * point.y,
                point.z + wind.y * sineCosine.x * point.y);
```

`wind` is the direction in which the wind blows, along x and z, one long. `sineCosine` holds
the sine and the cosine of the angle by which the clump leans. `point` is counted from the
root. A root has a height of 0, so it stays where it is.

The compute shader works the sine and the cosine out once for each clump. It writes them
into the record of its picture (`windFade`), and into the record of each of its blades
(`representation`). So both lean alike.

<details>
<summary>What else is in these two records</summary>

| Record | x | y | z | w |
| --- | --- | --- | --- | --- |
| A picture's `windFade` | the sine | the cosine | how much of the clump is there, near the limit where it stops growing (section 1) | the gust |
| A blade's `representation` | how much of its clump is a picture | how much of the clump is there | the sine | the cosine |

(In the finished program `z` and `w` of a blade hold two angles of its own, one for its base and
one for its tip. That comes with [Chapter 53](53-Rolling-Wind.md).)

</details>

The blades of a clump go through `grassClumpLean`. For its picture you need the other way.
The picture knows only the upright clump, and your eye looks at the leaning one. So the
*eye* is leaned back, and then everything fits again.

<a id="ch47-live-deformation"></a>

### Attempt CH47-live-deformation: the way back

Write `grassClumpUnlean`, in the file and in the exercise of section 1. So far it gives back
the point that it gets.

- It gets a point of the leaning clump, and gives back where this point was when the clump
  stood upright.
- `wind` and `sineCosine` are the same as in `grassClumpLean`.
- The angle is never more than 0.8, about 46°. So the cosine is never 0.

**Acceptance:** on paper: the wind blows along x, so `wind` is (1, 0), and the clump leans
by 30°: the sine is 0.5, the cosine 0.866. Where does the point (0.1, 0.5, 0) go? And does
your function bring it back? Then checkpoint 5.

**Transfer:** a blade stands upright, and its normal points to where the wind blows, (1, 0,
0). The clump leans by 30°. Where does the blade point now, and where its normal? Is that
what `grassClumpLean` makes of (1, 0, 0)?

<details>
<summary>Hint 1: which of the three first?</summary>

There are three equations, for x, y and z. One of them has only one unknown number in it.
Begin with that one.

</details>

<details>
<summary>Hint 2: the old height</summary>

x and z have moved by something that depends on the height. Which height: the one before the
leaning, or the one after it?

</details>

<details>
<summary>Hint 3: a right angle</summary>

(For the transfer.) A normal stands at a right angle to its blade, before and after. If you
know where the blade points, you know where the normal has to point.

</details>

<details>
<summary>Worked solution: <code>grassClumpUnlean</code></summary>

```cpp
    float y = point.y / sineCosine.y;
    return vec3(point.x - wind.x * sineCosine.x * y, y, point.z - wind.y * sineCosine.x * y);
```

First the height, because it was only made smaller. With the *old* height you know how far x
and z were moved.

On paper: (0.1 + 0.5 · 0.5, 0.866 · 0.5, 0) = (0.35, 0.433, 0). Back: 0.433 / 0.866 = 0.5,
and 0.35 − 0.5 · 0.5 = 0.1.

**The transfer.** The blade was (0, 1, 0), and now it points along (0.5, 0.866, 0). At a
right angle to that stands (0.866, −0.5, 0). `grassClumpLean` would leave (1, 0, 0) as it
is, because its height is 0. That is wrong. A normal needs a rule of its own (Chapter 11,
section 13), and here it is `grassClumpLeanNormal`.

</details>

### Checkpoint 5: a storm

Close the program, build the first exercise, and ask its small test again. This line says
`PASS` now:

```text
PASS: shared canopy lean pins roots has an inverse and transforms normals correctly
```

Then walk through the meadow in the strongest wind:

```powershell
& ./Build/LearningStages/ch47-grass-handover/Starter/Source/Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --grass-route traverse --sky sun --clouds 0 --msaa 4 --grass-wind 1
```

The gusts run through the whole meadow, over near clumps and far ones. Look for the place
where the pictures begin. It should be hard to find. (In the finished program it is easier.
Since [Chapter 53](53-Rolling-Wind.md) each near blade bends for itself, and the far clumps still lean in one
piece.)

At the end let the script check all three functions, with `-Action Verify` in place of
`-ExpectIncomplete`.

**Work it out:** the red ball rolls through the grass, and pushes single blades aside. No
picture shows a clump with a ball in it. What should the program do with the clumps around
the ball?

<details>
<summary>Check your answer</summary>

It makes no pictures of them. A clump that the ball touches is drawn as blades, however
small it is. There are few of these, so that costs little. (In the finished program the
picture comes back slowly after that, over one metre. So the clump does not jump when the
ball has gone.)

</details>

---

## 5. Reconstruct The Surface

You know from Chapter 40 how a pixel of the square finds the leaf that it sees. For grass it
is the same way, with one more turn: the eye has to be leaned back first. And the graphics
card needs help with the mip levels.

<a id="ch47-surface-depth"></a>

### Attempt CH47-surface-depth: from a pixel to a blade

This one is on paper. The shader of a picture does these seven things. Put them in order:

- **A.** Follow the ray into the picture, twice.
- **B.** Lean the eye back, turn it back, and divide by the size of the clump.
- **C.** Divide what was read by the alpha.
- **D.** Find the four nearest pictures, and how much is taken of each.
- **E.** Throw the pixel away, if there is nothing.
- **F.** Take the place that was found times the size, turn it, lean it, bring it to the
  screen, and write its depth.
- **G.** Work out how fast the coordinates in the picture change from one pixel to the next.

Then say why: G has to be done before A; the shader must not work out anything like G after
E; C has to be done before F.

**Acceptance:** each step has what it needs from the steps before. And you can say what one
would see if a square wrote its own depth, the depth of a flat piece of paper, with a stone
standing in the middle of the clump. Then compare your order with the two shaders of a
picture: `main` in `Shaders/Grass/GrassClumpVertexKernel.glsl`, and `main` and `clumpView` in
`Shaders/Grass/GrassClumpFragmentKernel.glsl`.

**Transfer:** grass throws shadows, too, and here the pictures do it themselves. In Chapter
40 they could not. Now the shadow map is drawn, and the sun is the eye. What changes in the
seven steps? And why was it wrong in Chapter 40, and is right here?

<details>
<summary>Hint 1: what does the mip level come from?</summary>

The graphics card compares the coordinates in four neighboring pixels. If they are far
apart, the texture is small on the screen, and it takes a small level. After A the ray in
one pixel may have hit a near blade, and in the next one a blade far behind it.

</details>

<details>
<summary>Hint 2: who is left?</summary>

Four neighboring pixels are worked on together. If one of them has been thrown away, what
does its neighbor compare itself with?

</details>

<details>
<summary>Hint 3: the picture takes the side from which it is looked at</summary>

The square turns to somebody. In Chapter 40 it always turned to you. Who looks at it when a
shadow map is drawn?

</details>

<details>
<summary>Worked solution: the seven steps in order</summary>

B, D, G, A, C, E, F. First the eye goes into the upright clump (B). Its direction says which
pictures are the nearest (D). Then the changes from pixel to pixel (G), the ray (A), the
alpha (C). If there is nothing, the pixel goes (E). Otherwise the place goes back into the
world and to the screen (F). E before C is right, too: then nobody divides by 0.

(B is the same for the whole square, so the vertex shader does it. The rest is in the
fragment shader, and some of it is woven together there. Each of the two steps of A divides
by the alpha for itself, and the way to the screen is worked out before anything is thrown
away.)

**G before A.** On the square itself the coordinates change evenly. After the ray they jump
from blade to blade, and the graphics card would think that the picture is tiny there, and
take a much smaller level: a frayed edge around every blade. So the shader measures on the
square, and hands over what it has measured by itself, with `textureGrad`.

**Nothing like G after E.** Such a number comes from the neighbors. If a neighbor has been
thrown away, the number is not defined.

**C before F.** The depth is stored multiplied by the alpha, like everything else (Chapter
46, section 3). Without the division, a texel that is half full would stand at the wrong
place.

A flat piece of paper goes through the middle of the clump. Where the stone is nearer to you
than the paper, it hides all blades, also those that stand in front of it. Where it is
farther away, all blades are in front of it, also those that stand behind it. And the border
between the two is a straight line that no blade has made.

**The transfer.** In B it is the direction to the sun that is leaned back, and it is the
same for all pixels. Nobody needs a color or a normal, so only the first image is read. In F
the place goes to the shadow map, with the sun's matrix. And the shadow offset has to be
added by hand, because the graphics card adds its own to the depth of the square, and the
shader writes another one.

In Chapter 40 there was one square, and it was turned to you. The sun would have seen it
from the edge. Here a square of its own is made for the shadow map, and it is turned to the
sun. (With the trees that would be possible, too. There the smooth stand-in was there
already.)

</details>

---

## Exit check

- [ ] Both exercises end with `PASS`, with `-Action Verify`.
- [ ] In the finished program, walk with `--grass-route traverse`, and with `orbit`, which
      goes round the meadow. No clump jumps, none is there twice, and none is missing for a
      moment.
- [ ] `--grass-view grazing` looks flat over the meadow, `--grass-view aerial` straight down
      on it. Tick **Clump impostors** off and on. (Or start with `--grass-impostors 0`.) The
      meadow stays about as full as it was.
- [ ] With `--msaa 1` it is the same meadow, but you see a fine pattern in the far grass.
- [ ] Look at the standing stones. The grass in front of them is in front, and the grass
      behind them is behind, also where it is a picture.
- [ ] In the Debug build the validation layer stays silent, with `--msaa 1` and with `--msaa 4`.

<details>
<summary>What is still not right</summary>

- **It is a grid while it changes.** Between 12 and 32 pixels each clump is made of single
  pixels of the one and of the other. If you know it, you see it.
- **It leans in one piece.** For blades that flutter by themselves you would need to know,
  for each texel, which blade it belongs to, and pictures of what comes out from behind it.
- **A middle of two depths is no place.** Where two of the four pictures show different
  blades, the middle of their depths lies in the air between them.
- **Two far clumps fill the same samples.** Where they lie over each other in a pixel, they
  hide less than they should. [Chapter 58](58-Grass-To-The-Horizon.md) comes back to this.

</details>

<details>
<summary>Where everything is in the code</summary>

| File | What is in it |
| --- | --- |
| `Shaders/Grass/GrassClumpSource.h` | Which clump it is, how much of it is a picture, and how it leans |
| `Shaders/Grass/GrassGenerateKernel.glsl` | Makes the clumps, and writes each into the list of the pictures, of the blades, or into both |
| `Shaders/Grass/GrassCoverageRules.h`, `Shaders/Grass/GrassCoverage.glsl` | Which of the two draws a pixel, and which of its samples are filled |
| `Shaders/Grass/GrassClumpVertexKernel.glsl`, `Shaders/Grass/GrassClumpFragmentKernel.glsl` | Draw a picture: into the meadow, and into the shadow maps |
| `Tests/TutorialHarness/GrassClumpTests.cpp`, `Tests/TutorialHarness/GrassImpostorGpuTests.cpp` | The small test, and the one that needs a graphics card |

These are the files of the finished program. Chapters 48, 53 and 58 have added to them.

</details>

Next: [48 — Grass In The Coastal Pipeline](48-Grass-In-The-Coastal-Pipeline.md). The pictures go to the coast of the island, where the
ground is not flat, the grass grows only here and there, and much more of it is in sight.
