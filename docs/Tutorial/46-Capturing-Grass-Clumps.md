# 46 — Capturing Grass Clumps

> **The finished program.** You work in it on this page. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Goal:** sixteen blades of grass become one picture, as a tree did in Chapter 40. But grass
sways, every clump has a color of its own, and you can change all of it in the panel while the
program runs. So these pictures are taken on the graphics card, and they do not hold colors
(section 1). Then you choose the sides from which they are taken (section 2), and make them
smaller without making the grass thicker or thinner (section 3).

**Form:** problems over the assembled reference. That is the finished program, and here it is the
Grass demo. In two prepared exercises you write one line and one function, and repair two places.

### Checkpoint route

| Checkpoint | What you do | What you see |
| --- | --- | --- |
| 1, at the start | Look for the pictures in the meadow | Where they begin |
| 2, in section 1 | Look at the pictures themselves | One of the sheets is wrong |
| 3, in section 1 | Write one line | The sheet is right |
| 4, in section 2 | Write the function that finds the right row of pictures | The small test agrees |
| 5, in section 2 | Take the picture of the right blade | All checks pass |
| 6, in section 3 | Fill the empty texels with the wrong number | What it does to the meadow |

**ROADMAP:** step 21+ — the Grass demo grows. The coast of Horizon uses the same grass.

**Prerequisites:** [Chapter 40](40-Forests-To-The-Horizon.md), whose idea this is, and
[Chapter 41](41-Grass-On-The-Island.md), with its exercise script. And of the grass:

- Chapter 25: the curve of a blade ([section 6](25-Grass-Blades.md#6-the-curve)) and its normals
  ([section 7](25-Grass-Blades.md#7-normals-two-faces-and-light));
- Chapter 26: the fine blade and the coarse one
  ([section 5](26-Grass-GPU-Generation.md#5-two-levels-of-detail)), and how the one becomes the
  other ([section 6](26-Grass-GPU-Generation.md#6-hiding-the-switch));
- Chapter 27: clumps, and the color of a blade ([section 1](27-Grass-Look.md#1-clumps)), rounded
  normals ([section 5](27-Grass-Look.md#5-rounded-normals)), and the light that comes through a blade
  ([section 7](27-Grass-Look.md#7-light-through-the-blade-highlights-and-darker-roots));
- [Chapter 22, section 4](22-Deferred-Shading.md#4-the-g-buffer-pass): one pass that draws into several
  images;
- [Chapter 15, section 5](15-Materials-And-Textures.md#5-textures-on-the-gpu): mip levels, made with
  `vkCmdBlitImage`.

---

## Start in the meadow

In the folder of the finished program:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --grass-view transition --sky sun --clouds 0 --msaa 4
```

You are about 3.5 m above a meadow, with two standing stones and a red ball in it. (If you
miss the left stone: **Hide tools**, at the top.)

### Checkpoint 1: find the pictures

In the sidebar, under **Scene**, you find **Representation** in Grass's panel. Untick
**Clump impostors**, and tick it again. Do you see where the meadow changes? It is not easy.
So open **Debug**, and choose **LOD** in the list **View**.

1. Three colors you know from Chapter 26: green is the fine blade, blue the coarse one, and
   yellow what lies between. Which color is new? How far away does it begin, and from where
   on is there hardly anything else?
2. A clump has 16 blades here. They stand next to each other, on a square of 40 cm. (Chapter 27 had
   clumps, too, but larger ones. About a dozen of these make one of those.) A coarse blade has 5
   triangles. How many triangles does a picture save?

<details>
<summary>Check your answers</summary>

1. Magenta: that is one picture for each clump. The first ones stand about 14 m from you,
   between blue blades. From about 36 m on nearly all is magenta. The tallest clumps keep a
   few blue points to the end.
2. 16 · 5 = 80 triangles become 2.

</details>

Put the **View** back to **Shaded**. Open **Color**, and give the grass another **Tip**.
Open **Sun**, and turn it. The pictures follow at once, as the blades do. In Chapter 40 a
picture held the color of the leaf. This one cannot.

---

## 1. A Source You Can Compare Against

### The exercise: `ch46-grass-capture`

A script makes a copy of the whole program, as in Chapter 40. In PowerShell 7, in the folder of the
finished program:

```powershell
.\Tests\TutorialHarness\Stages\Invoke-LearningStage.ps1 -Stage ch46-grass-capture -Variant Starter -Configuration Release -ReuseNativeDependencies -ExpectIncomplete
```

It ends with `PASS`: one check has failed, the one that waits for you. (If it stops with
`Stage source already exists`, you have a copy from an earlier time. Rename its folder, `Starter`,
and start the line again.) The copy is in `Build/LearningStages/ch46-grass-capture/Starter/Source/`.

### Checkpoint 2: sheets of pictures

One of its checks takes the pictures on your graphics card, reads them back, and writes them
to disk. Open
`Build/LearningStages/ch46-grass-capture/Starter/Evidence/Release/Artifacts/TutorialGrassImpostorGpuTests/`,
and in it the folder with the newest time. There are three sheets, `atlas-material.bmp`,
`atlas-normals.bmp` and `atlas-face-normals.bmp`.

On each sheet you see the same clumps. From left to right you walk round a clump in eight
steps. From top to bottom you rise: from 15° below it to 20°, to 55°, and to straight above
it. Then the next clump follows. There are four, so that the meadow does not look like a
stamp.

The first sheet looks like grass, but only because the test has colored it. On the two
others a color is a direction: red is x, green is y, blue is z, each from −1 to 1.

**Work it out:** what is wrong with one of the three sheets, and what does that sheet say about the
grass?

<details>
<summary>Check your answer</summary>

On `atlas-normals.bmp` all blades have the same light green, (0.5, 1, 0.5). That is the direction
(0, 1, 0). So each blade says, on every side and in every place: my surface looks straight up.

</details>

### Twelve numbers

Each picture is drawn into three images at once, and a texel has four numbers in each.
**Work it out:** what goes into these twelve numbers? Write them down before you go on.

- Somebody changes the colors of the grass, turns the sun, and lets the wind blow. For none
  of this new pictures are taken.
- The color of a blade goes from the root color to the tip color. Each blade is also a
  little lighter or darker than the next one.
- A blade is flat, but it is lit as if it were round. For two things the shader needs its
  true normal all the same: for the light that comes through the blade, and for the shadow.
- As with the trees, the shader follows a ray into the picture. And it has to know whether
  anything is there at all.

<details>
<summary>Check your answer</summary>

| Image | Red, green, blue | Alpha |
| --- | --- | --- |
| `materialData` | how far up the blade, from 0 to 1; the blade's own random number; the depth, as in Chapter 40 | 1 where there is a blade, 0 where there is none |
| `normalDepth` | the rounded normal | the depth once more |
| `faceData` | the true normal of the blade | 1 where there is a blade |

The first number is the trick. The color is mixed when the meadow is drawn, from the colors
of the panel and the place on the blade. That place does not change when the colors do.

(The depth stands in the first image, too, because following the ray needs only the depth
and the alpha. So that takes one image, and not two. The numbers are 16 bits wide. Section 3
makes some of them very small.)

</details>

<a id="ch46-capture-a-relightable-clump"></a>

### Attempt CH46-capture-a-relightable-clump: a normal for each place

One line of the exercise does not do what it should. It is at the end of
`Shaders/Grass/GrassClumpBake.frag.glsl`. Repair it:

```glsl
    // These are unlit material coordinates, not a picture with the sun baked in.
    materialData = vec4(attributes, 1.0);
    normalDepth = vec4(0.0, 1.0, 0.0, attributes.z); // TODO: capture the source surface normal.
    faceData = vec4(face, 1.0);
```

You have these there:

| Name | What it is |
| --- | --- |
| `face` | The true normal of the blade, one long, on the side that is turned towards the camera |
| `roundOffset` | What has to be added to it to make the blade round: one direction on its left half, the other on its right |
| `attributes` | How far up the blade this is, from 0 to 1; the blade's own random number; the depth |

**Acceptance:** on paper: a blade looks straight at you, (0, 0, 1), and `roundOffset` is
(0.5, 0, 0) at its right edge. Which three numbers do you write there? Then checkpoint 3.

**Transfer:** the finished program counts how often it takes the pictures: **Atlas bakes**,
under **Budget**. Which of these sliders makes it count, and which does not? **Azimuth** of
the sun; **Dryness**; **Height variation**; **Shared facing**; **Roundness**; **Blades per
tile side**. Write down your answer first. Then try them. (They are under **Sun**, **Clumps**,
**Look** and **Generation**.)

<details>
<summary>Hint 1: which of the two normals?</summary>

The second image is for the light. Is it the true normal that the light should see, or the
round one?

</details>

<details>
<summary>Hint 2: two arrows</summary>

The one points out of the blade, the other to its edge. Put the second at the end of the first.

</details>

<details>
<summary>Hint 3: how long?</summary>

What comes out is longer than one, and a normal has to be one long.

</details>

<details>
<summary>Worked solution: the rounded normal</summary>

```glsl
    normalDepth = vec4(normalize(face + roundOffset), attributes.z);
```

On paper: (0.5, 0, 1), which is 1.12 long. Made one long it is (0.45, 0, 0.89).

**The transfer.** New pictures are needed whenever the *form* of a clump changes: **Shared
facing** and **Blades per tile side**. And **Roundness**, because it is in the rounded
normal. The sun, no. **Dryness**, no: it only changes the tip color. **Height variation**
may surprise you: no. All clumps are taken at one size, and each is drawn larger or smaller.
(While you drag one of the three, all pictures are taken anew in every frame. That is why
they are taken on the graphics card. In Chapter 40 it took five seconds.)

</details>

### Checkpoint 3: every blade its own direction

Build the exercise again, with the same line, but with `-Action Build` in place of
`-ExpectIncomplete`. Then start the check by itself. `RTX` is a part of your graphics card's
name, and `Build/my-sheets` is a folder that it makes:

```powershell
& ./Build/LearningStages/ch46-grass-capture/Starter/Source/Build/Artifacts/Release/TutorialGrassImpostorGpuTests/TutorialGrassImpostorGpuTests.exe RTX Build/my-sheets
```

It writes many lines. This one has to be among them, and none may begin with `FAIL`:

```text
PASS: grass capture preserves source material coordinates normals and metric depth
```

On `Build/my-sheets/atlas-normals.bmp` the blades have many colors now: blue, violet,
turquoise, orange and green. And they change while you walk round a clump, but for the row
from straight above. ([A clump from many sides](ReferenceImages.md#capture-surface-data-before-lighting) has both sheets as they should look.)

Then see it in the meadow. Start the program of the exercise, and make the pictures come closer:

```powershell
& ./Build/LearningStages/ch46-grass-capture/Starter/Source/Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --grass-view transition --sky sun --clouds 0 --msaa 4 --grass-flat 1 `
    --grass-geometry-pixels 41 --grass-proxy-pixels 40 --grass-debug-view normals
```

A clump that is less than 40 pixels high is a picture now, and from 12 m on that is most of
them. (`--grass-flat 1` makes the ground flat. On a slope this program takes blades and no
pictures, because a flat picture would float there.) Before your repair all pictures were
light green. Now the colors of the near blades go on in them. Far away it gets light green
all the same: from 25 m on, Chapter 27 lets the grass take the normal of the ground, bit by
bit.

### How the pictures are taken

`GrassClumpAtlas::Record` does it, once at the start and whenever the form changes, in the
middle of an ordinary frame. For each picture it begins a pass of its own, with three images
and a depth image. The three images are cleared to 0. Then it draws the 16 blades of the
clump, as the meadow draws them, with a camera that has parallel rays. They are always the
same 16: `grassClumpPrototype` makes them out of fixed random numbers, for the pictures, for
the meadow and for the tests. After the last picture the mip levels are made, and a barrier
hands the three images to the shaders that draw the meadow.

**Work it out:** the camera needs to know which way is up in the picture. In Chapter 40 it
worked that out from the world's "up" and the direction in which it looks. What goes wrong
here when it looks straight down? And how would you get out of it?

<details>
<summary>Check your answer</summary>

Then the two directions are the same, and their cross product is (0, 0, 0). There is no
"right" and no "up" in the picture.

So `grassClumpRight` does not ask for the direction. It takes the azimuth: that is there
also when you look straight down. "Up" comes from the two after that.

</details>

---

## 2. Put Views Where The Eye Goes

The sheets of this exercise have four rows for each clump: −15°, 20°, 55° and 90°. That was
the first version of the program. **Work it out:** you stand in the meadow, and look
straight ahead at a clump, at 0°. Which two rows does your eye get, and how much of each?
And you see two blades there, one behind the other. Where does the rear one stand in the one
picture, and where in the other?

<details>
<summary>Check your answer</summary>

From −15° to 20° are 35 steps, and 0 is 15 of them from the beginning. So you get 15 / 35 =
43 % of the picture from 20°, and 57 % of the one from −15°.

From above, the rear blade stands higher in the picture than the one in front of it, and
from below it stands lower. Neither is what you see. The depth moves each blade to its place
again, as in Chapter 40. But what one blade hides behind another is hidden in both pictures
in another place, and there the two do not agree.

</details>

So the direction in which everybody looks at grass is the only one from which there is no picture.

**Work it out:** now you may have seven rows, from −15° to 90°. Which angles do you choose, and why?

<details>
<summary>Check your answer</summary>

The program takes −15, 0, 15, 30, 45, 65 and 90. There is a picture at 0°, and one every 15°
around it: that is where you look from when you walk. Above 45° the steps get wider, because
you see grass like that only when you fly. −15° is for grass on a hill above you, and 90° is
the last one there can be.

If yours are others, and close together around 0°, they are as good.

</details>

<a id="ch46-horizon-capture-grid"></a>

### Attempt CH46-horizon-capture-grid: from an angle to a row

The shader knows the angle from which your eye looks at a clump, and needs the row of
pictures. A row is a whole number, but your eye is almost always between two. So write a
function that gives back a row with a fraction: 1.5 is halfway between row 1 and row 2.

It is in the second exercise, which starts from a later program and has the seven rows already:

```powershell
.\Tests\TutorialHarness\Stages\Invoke-LearningStage.ps1 -Stage ch46-last-visual-source -Variant Starter -Configuration Release -ReuseNativeDependencies -ExpectIncomplete
```

The copy is in `Build/LearningStages/ch46-last-visual-source/Starter/Source/`. The function
that you will write is finished in it. These two lines take its body out, and put
`return 0.0f;` in its place. Start them before you open the file:

```powershell
$file = 'Build/LearningStages/ch46-last-visual-source/Starter/Source/Shaders/Grass/GrassClumpSource.h'
(Get-Content $file -Raw) -replace '(?s)(float grassClumpElevationCoordinate\(.*?\{).*?\n\}', "`$1`n    return 0.0f;`n}" | Set-Content $file -NoNewline
```

Now open `Shaders/Grass/GrassClumpSource.h` in the copy. The function
`grassClumpElevationAngle` says which angle a row has:

```cpp
    return row <= 4u ? -15.0f + 15.0f * float(row) : row == 5u ? 65.0f : 90.0f;
```

Below it stands `grassClumpElevationCoordinate`, which goes the other way. Write it for
these seven angles.

- `angle` is in degrees.
- Whoever looks from lower than −15° gets the lowest row. Whoever looks from the top gets
  the last row, which is number 6.
- Between two neighboring angles the row grows evenly.
- The file is read by the shader compiler and by the C++ compiler. (`PF_CLUMP_FUNCTION`, in
  front of each function, is `inline` in C++ and nothing in GLSL. Leave it there.)

**Acceptance:** on paper: −15°, 0°, 7.5°, 55°, 90° and −40°. Then checkpoint 4.

**Transfer:** somebody says: take everything twice. Sixteen azimuths, fourteen angles, 256 ×
256 texels. How much memory is that, if it is 112 MiB now? What will the graphics card say,
if it allows 256 layers for each image? And which fault would still be there?

<details>
<summary>Hint 1: first in words</summary>

How many rows lie below the angle, and how far is it from the last of them to the next? The
first is the whole number, the second is the fraction.

</details>

<details>
<summary>Hint 2: three stretches</summary>

The seven angles are not all equally far apart. But there are stretches in which they are. Find the
stretches, and treat each of them by itself.

</details>

<details>
<summary>Hint 3: one stretch</summary>

In a stretch that begins at angle `a` with row `r`, and in which each row is `s` degrees
wide, the answer is `r + (angle - a) / s`.

</details>

<details>
<summary>Worked solution: <code>grassClumpElevationCoordinate</code></summary>

```cpp
PF_CLUMP_FUNCTION float grassClumpElevationCoordinate(float angle)
{
    if (angle <= 45.0f) { return clamp((angle + 15.0f) / 15.0f, 0.0f, 4.0f); }
    if (angle <= 65.0f) { return 4.0f + (angle - 45.0f) / 20.0f; }
    return 5.0f + (min(angle, 90.0f) - 65.0f) / 25.0f;
}
```

On paper: 0, 1, 1.5, 4.5, 6 and 0.

These are 4 clumps · 8 azimuths · 7 angles = 224 layers. With three images, 8 bytes for each
texel and eight mip levels they take 117,438,720 bytes, 112 MiB. The four rows before took
64 MiB.

**The transfer.** Twice the azimuths, twice the angles, four times the texels: sixteen times
as much, 1.9 GB. And such a card refuses: 4 · 16 · 14 = 896 layers are more than 256. (Every
Vulkan device allows at least 256, many allow 2,048.) What would still be wrong: a picture
knows only the blade in front. What stands behind it is in none of them, however many there
are.

</details>

### Checkpoint 4: the small test

Build with `-Action Build` in place of `-ExpectIncomplete`. (If the script says
`Build failed:` and a name, the compiler's own words are in
`Build/LearningStages/ch46-last-visual-source/Starter/Evidence/Release/`, in the file with that name and `-build.log`. If it speaks of the engine, it is `PillowFortEngine-build.log`.)
Then:

```powershell
& ./Build/LearningStages/ch46-last-visual-source/Starter/Source/Build/Artifacts/Release/TutorialGrassClumpTests/TutorialGrassClumpTests.exe
```

It opens no window, and says one line for each thing that it checks. This one is yours:

```text
PASS: capture view selection brackets the horizon and nonuniform elevation intervals
```

Two other lines begin with `FAIL`. They are the next problem.

<a id="ch46-last-visual-source"></a>

### Attempt CH46-last-visual-source: a picture of the right blade

A picture takes the place of a mesh. So it has to be a picture of *that* mesh. In this
exercise it is not. Two places are wrong. Find out what they should do, and repair them.

1. **What is taken.** A blade is drawn as a strip. The fine one has seven segments, the
   coarse one three (Chapter 26, section 5). In `GrassClumpAtlas::Record`
   (`Source/PillowFort/Demos/Grass/GrassClumpAtlas.cpp`) the pictures are taken of one of
   them. Which one should it be?
2. **From where on.** `grassClumpMeshSourceWeight`, in `GrassClumpSource.h`, says how much
   of a clump may be a picture at a distance: 0 is nothing, 1 is all of it. Here it goes
   from 0 to 1 over the first few metres. Where should it do that? Look at **LOD distance**
   and **Morph band**, `grass.lodDistance` and `grass.morphBand`.

- The shader that takes the pictures knows both strips. It asks `push.segmentCount` which one it is.
- How many vertices does a strip with three segments have? The last point of a blade is one
  single vertex.
- A picture must not appear all at once.
- In the panel somebody can set the morph band to 0. Your function must not fail then.

**Acceptance:** with a LOD distance of 12 m and a morph band of 4 m: how much is a picture
at 11, 12, 14, 16 and 20 m? Then checkpoint 5.

**Transfer:** a clump that has stayed small stands 9 m from you. By its size on the screen
it could be a picture already. What does your function do with it, and is that right? What
would you have to do if you wanted to have pictures there, too?

<details>
<summary>Hint 1: which one is next to it?</summary>

Look at the meadow in the **LOD** view of checkpoint 1. Which color stands next to the first
magenta clumps?

</details>

<details>
<summary>Hint 2: two numbers for one strip</summary>

There are two places in `Record` that know how many segments a blade has. One tells the
shader, the other says how many vertices are drawn. If you change only one, the picture has
only the lower part of each blade, or points that belong to nothing.

</details>

<details>
<summary>Hint 3: when has the fine blade gone?</summary>

At the LOD distance the last fine blade has taken the form of the coarse one. The morph band
is the stretch over which something changes slowly. Use it once more, behind the LOD
distance.

</details>

<details>
<summary>Worked solution: the coarse blade, and only behind its border</summary>

In `GrassClumpAtlas::Record`:

```cpp
        const GrassPush push{.segmentCount = LOW_SEGMENTS, .cascade = layer};
        vkCmdPushConstants(cb, layout, stages, 0, sizeof(push), &push);
        vkCmdDraw(cb, LOW_SEGMENTS * 2u + 1u, GRASS_CLUMP_BLADES, 0, 0);
```

A strip with three segments has seven vertices. The shader turns their numbers into places
on the curve with `LOW_TO_HIGH`, as the meadow does.

In `grassClumpMeshSourceWeight`:

```cpp
    return smoothstep(grass.lodDistance, grass.lodDistance + max(grass.morphBand, 0.001f), groupDistance);
```

The 0.001 is for a morph band of 0: `smoothstep` with two equal ends is not defined.

On paper: 0, 0, one half, 1 and 1.

Does it matter which blade is taken? Both follow the same curve. But three straight pieces
are not seven. Of all texels that show grass, one in seven is covered by only one of the
two, most of them along the edges. And in one place out of ten the two normals are more than
22° apart, mostly because another blade is in front there. That is what you would see as a
jump.

**The transfer.** It stays a mesh, and that is right: at 9 m the fine blade is still there,
and there is no picture of it. If you want one, you have to take both blades: twice the
pictures, and twice the memory.

</details>

### Checkpoint 5: all checks

```powershell
.\Tests\TutorialHarness\Stages\Invoke-LearningStage.ps1 -Stage ch46-last-visual-source -Variant Starter -Configuration Release -ReuseNativeDependencies -Action Verify
```

(Close the program first.) It has to end with `PASS`. If it does not, it names a folder
behind `Evidence:`. In there, look for `FAIL` in two files. `TutorialGrassClumpTests.log`
speaks of the second place, and `TutorialGrassImpostorGpuTests.log` of the first: which
blade was taken can only be seen in the pictures.

---

## 3. A Mip Is Not A New Material

The pictures have 128 × 128 texels, and far away a clump is a few pixels high. So they need
mip levels. In Chapter 40 a function on the CPU made one texel out of four, and it asked
each of the four how much leaf was in it. Here the graphics card does it, with
`vkCmdBlitImage`. And a blit asks nothing. It takes the plain mean.

<a id="ch46-preserve-covered-area"></a>

### Attempt CH46-preserve-covered-area: four texels become one

This is one step out of a real sheet. Three of the four texels are empty. In the fourth
there is a blade:

| | How far up the blade | Alpha |
| --- | --- | --- |
| Three texels | 0 | 0 |
| One texel | 0.592 | 1 |

1. What does the plain mean give for the two numbers?
2. The shader that draws the meadow reads this new texel. How does it get back to 0.592?
   Write the line.
3. The same goes for the normal and the depth. What else has to be done to the normal?
4. This only works because of the numbers in the empty texels. Suppose they were cleared to
   1 and not to 0, with an alpha of 0. What does the mean give then, and what comes out of
   your line? What would the meadow look like, far away?

**Acceptance:** with your line, a texel that is a quarter full gives the same place on the
blade as one that is full. And its alpha still says that it is a quarter full. Then
checkpoint 6.

**Transfer:** at the last level a clump is one texel, with an alpha of about 0.08. Why is it
a mistake to say "below one half is nothing"? And what does the shader lose here, whatever
it does: think of two blades in one texel, of which one faces to the left and the other to
the right.

<details>
<summary>Hint 1: what is a quarter of the texel?</summary>

After the mean, the alpha is the part of the texel that a blade covers. And the first number
has become small, too, by the same factor.

</details>

<details>
<summary>Hint 2: undo it</summary>

Both have been multiplied by the same thing, the part that is covered. And you know this part.

</details>

<details>
<summary>Hint 3: do it for 1</summary>

Three times 1 and once 0.592, divided by four. Then divide by the alpha, as before. Can a
place on the blade be larger than 1?

</details>

<details>
<summary>Worked solution: multiply before, divide after</summary>

1. 0.148 and 0.25. These are the numbers in the sheet.
2. Divide by the alpha: `t = m.x / m.a`. 0.148 / 0.25 = 0.592.
3. It has to be made one long again. (And before you divide, look whether the alpha is 0.
   Then there is nothing, and the pixel goes.)
4. (3 · 1 + 0.592) / 4 = 0.898, and divided by 0.25 that is 3.6. There is no such place on a
   blade, so it is cut off at 1: the tip. Far away the whole meadow would have the color of
   its tips.

This is called **premultiplied**: each number is stored multiplied by the part of the texel
that it is good for. In the large pictures that part is 1 or 0, so nothing has to be done
but to clear to 0. After that the plain mean is always right, at each level. The average
place on the blade is 0.416 in the largest picture of these sheets, and 0.416 in the
smallest. The average alpha is 0.0753 in both.

**The transfer.** At this level no texel is more than 14 % full. If "below one half is
nothing", all grass goes far away. If you make every texel full instead, it gets thicker.
The alpha is a measured area, and what the pixel does with it comes later (Chapter 47).

The two blades: their normals point to the left and to the right, and the mean points
between them. That is the direction of a blade that does not exist. The light on it is not
the mean of the light on the two. [Chapter 48](48-Grass-In-The-Coastal-Pipeline.md#ch48-filtered-blade-lighting) shows how much of this can be saved.

</details>

### Checkpoint 6: the wrong number in the empty texels

See it once. In the second exercise, `GrassClumpAtlas::Record`, the images are cleared here:

```cpp
                                  .clearValue = {}};
```

`.clearValue = {}` means four times 0. For the first image, make the first of the four a 1:

```cpp
                                  .clearValue = {.color = {{index == 0 ? 1.0f : 0.0f, 0.0f, 0.0f, 0.0f}}}};
```

Build. Now you will look at the meadow in its bare colors, without light. **Predict:** where
do you see the fault first, and where most?

```powershell
& ./Build/LearningStages/ch46-last-visual-source/Starter/Source/Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --grass-view transition --sky sun --clouds 0 --msaa 4 --grass-debug-view albedo
```

Tick **Clump impostors** off and on.

<details>
<summary>Check your answer</summary>

Near you nothing changes: these are blades. From about 14 m on the grass gets lighter, the
more the farther away it is, and goes towards the color of its tips. The smaller a picture
is on the screen, the more of its texels are partly empty. At level 2 a picture is 32 texels
wide. There 84 of 100 texels that show grass are partly empty, and the average place on the
blade has gone up from 0.41 to 0.67.

</details>

Put `{}` back. Do not forget it: no check would tell you. They compare the place on the
blade only in the largest pictures, and those stay right.

---

## 4. Exit Check: The Capture Before The Field

The finished program has the same two checks. In its folder, make the projects once more,
with the tests, and build the two:

```powershell
.\GenerateProjects.bat --tutorial-tests
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Release /p:Platform=x64 /t:TutorialGrassClumpTests,TutorialGrassImpostorGpuTests
```

The first one needs no graphics card. The second takes a part of the card's name and a folder:

```powershell
& ./Build/Artifacts/Release/TutorialGrassImpostorGpuTests/TutorialGrassImpostorGpuTests.exe `
    RTX Build/GrassImpostors/Atlas-RTX
```

- [ ] No line begins with `FAIL`.
- [ ] On the three sheets no picture is empty, in no row: not from below, and not from
      straight above.
- [ ] Both exercises end with `PASS`, with `-Action Verify`.
- [ ] In the Grass demo, drag **Roundness**. The count of **Atlas bakes** goes up, and the
      grass changes near you and far away alike.
- [ ] In the Debug build the validation layer stays silent while you do it.

<details>
<summary>What is still not right</summary>

- **One blade deep.** Between two azimuths, 45° apart, the shader has to guess what stands
  behind the first blade.
- **One normal for each texel.** Far away a texel holds many blades, and one arrow cannot
  say where they all look.
- **One size.** A clump that is drawn half as large is the picture of the large one, with
  fewer pixels.
- **Fixed in shape.** The wind leans the whole picture. No blade in it moves by itself.

</details>

<details>
<summary>Where everything is in the code</summary>

| File | What is in it |
| --- | --- |
| `Shaders/Grass/GrassClumpSource.h` | The clump itself: 16 blades, four kinds of it, and the directions from which it is taken |
| `Shaders/Grass/BladeShape.glsl` | The curve of a blade. The meadow, the pictures and the tests use the same one |
| `Shaders/Grass/GrassClumpBake.vert.glsl`, `Shaders/Grass/GrassClumpBake.frag.glsl` | Draw a clump from one side into the three images |
| `Source/PillowFort/Demos/Grass/GrassClumpAtlas.h`, `Source/PillowFort/Demos/Grass/GrassClumpAtlas.cpp` | The three images: when they are taken, how, and their mip levels |
| `Tests/TutorialHarness/GrassImpostorGpuTests.cpp`, `Tests/TutorialHarness/GrassClumpTests.cpp` | The two tests |

</details>

Next: [47 — Grass Representation Handover](47-Grass-Representation-Handover.md). Now you have the pictures. The
next question is which clump may use one.
