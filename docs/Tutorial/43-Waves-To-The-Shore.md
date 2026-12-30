# 43 — Waves to the Shore

> **The finished program.** You work in it on this page. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Goal:** small waves come in from the open sea and run up the beach. This water is counted:
step by step, the program works out how much of it stands on every square metre of the coast.
None of it comes from nowhere or gets lost.

### Checkpoint route

| Checkpoint | What you do | What you find out |
| --- | --- | --- |
| 1, before section 0 | Stand on the beach, first without this chapter's water and then with it | What a formula cannot know |
| 2, in section 0 | Write one function for a small program without a window | How much passes from one square of water to the next |
| 3, start of section 1 | Draw the squares of the ground, and fly about | What follows you, and what stays |
| 4, in section 2 | Take one term out of a shader | What the water has to know about the ground |
| 5, start of section 3 | Hold the program still for ten seconds | What becomes of the lost time |
| 6, in section 3 | Take the friction away | What the program does when a step is too long |
| 7, start of section 4 | Let the water begin anew, and watch from above | Where the waves come from, and whether the sum is right |
| 8, start of section 5 | Colour the sand by how wet it is | What it does after a wave, and in a pause |
| 9, in section 6 | Colour the water by what it decides | Where you may see through it |

**Form:** problems over the assembled reference. That is the finished program in your
`reference-main` checkout, and it has this chapter in it. You start it and look. Then you
take one piece out, see what happens, work out what has to stand there, and put it back.

**Before you start,** build the program and the two tests of this chapter. In PowerShell, at
the root of the checkout:

```powershell
.\GenerateProjects.bat --tutorial-tests
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Release /p:Platform=x64 /t:SandboxGame,TutorialShorelineTests,TutorialShorelineGpuTests
```

"Build" on this page always means the second of these lines. Close the program before you do
it. After each experiment, `git restore` with the name of the file brings back what stood
there.

**Read after:** [Chapter 41](41-Grass-On-The-Island.md), which put grass and sea on this
coast. You do not need Chapter 42.

**ROADMAP:** step 21+ — the `Horizon` demo grows.

**Prerequisites:**

- Chapter 29, [section 7](FFTOceanMaps.md#7-the-starting-waves): the sea is a sum of waves,
  each with a length, a direction and a frequency.
- [Chapter 36, section 2](36-Terrain-To-The-Horizon.md#2-twelve-rings): the ground in rings
  around the camera.
- For section 6: [Chapter 18, section 5](18-Anti-Aliasing.md#5-resolving-under-dynamic-rendering)
  (four samples become one pixel), and
  [Chapter 35, section 6](35-Seeing-Far.md#6-reversed-depth-in-the-frame) (near is large).

---

## Look First

### Checkpoint 1: what is wrong with this beach?

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view "Coast shore" --sky sun --msaa 4 --coast-flow 0
```

You stand on the sand and look out to sea. This is the sea of Chapter 41. Watch the place
where it meets the beach, for four or five of the big waves. **What is wrong with this
water?** Write it down before you go on.

Then close the program, leave out `--coast-flow 0`, and start it again. Give it a minute and
a half, because at first not much happens. **What does this water do that the first one did
not? And for how long does nothing happen?**

<details>
<summary>Check your answers</summary>

In the first run, no wave gets slower on its way in, and none comes to a stop. It goes on
into the sand as if there were none. Between two waves everything is dry at once, even the
hollows. And you cannot see the ground through the water, not even where it is a hand deep.
(The dark spots in the sand beside the water belong to it. There the formula has water
already, and only the drawn sea is too coarse to show it.)

In the second, the edge of the water does not move for a good half minute. (The ripples are only
light and shade.) Then the first wave arrives. It runs up the sand, slower and slower,
stops, and runs back. Behind it the sand is dark, and some water stays in the hollows.

</details>

**Work it out:** seven metres in front of you, the sand has a shallow hollow. In the first run
it was full of water, and a few seconds later empty, again and again. Where did that water
go? And why does the second water need half a minute before anything happens?

<details>
<summary>Check your answers</summary>

It went nowhere. The sea of Chapter 29 is a formula: for any place and any time, it gives a
height. There is no water in it that could stay in a hollow, or run back.

The second water is an amount, and it starts at rest. A wave has to come to you through all
of it, from the edge of this piece of coast. That is about 90 metres, and in shallow water a
wave is slow.

</details>

> **Jump:** until now, water was a height that a formula gave you. From here on it is an
> amount. Every square metre of this coast has a number that says how deep the water is, and
> that number changes only by what flows over from the neighbours. So ask of every drop where
> it came from.

## Files And Experiments

This water covers one piece of the coast, 256 metres long and wide. In the sidebar, under
**Scene**, Horizon's panel has its controls in the group **Coastal area**. Its numbers are under
**Stats**, in the panel **Coastal systems**. And with **Coastal view**, or the flag
`--coast-water-view`, you can colour it:

| Coastal view, and the flag | Dark blue | Yellow |
| --- | --- | --- |
| Elevation, `elevation` | half a metre below the level of the sea | half a metre above it |
| Depth, `depth` | dry | 3 m deep |
| Speed, `speed` | still | 2 m/s |
| Wetness, `wetness` | dry | wet. This one colours the sand, too |

<details>
<summary>Where the code is</summary>

| File | What it does |
| --- | --- |
| `Shaders/Shoreline/ShorelineDomain.h` | Where the square of water lies, and how large it is |
| Terrain (`Source/PillowFort/Demos/Horizon/Terrain.h`) | Works out its ground, once (section 1) |
| `Shaders/Shoreline/ShorelineStep.comp.glsl`, `Shaders/Shoreline/ShorelineFriction.comp.glsl` | A step of the water (sections 0 and 2) |
| `Source/PillowFort/Demos/Horizon/ShorelineClock.h` | How many steps a frame does, and which moment it shows (section 3) |
| ShorelineSimulation (`Source/PillowFort/Demos/Horizon/ShorelineSimulation.h`) | The buffers of the water, and the commands for a step |
| `Shaders/Shoreline/ShorelineAdaptive.comp.glsl`, `Shaders/Shoreline/ShorelineDiagnostics.comp.glsl` | Tries a step again in smaller parts (section 3); adds up, and decides what may be shown |
| `Shaders/Shoreline/ShorelineIncident.comp.glsl`, `Shaders/Shoreline/ShorelineSampling.glsl` | The waves at the edge (section 4) |
| ShorelineSurface (`Source/PillowFort/Demos/Horizon/ShorelineSurface.h`), `Shaders/Shoreline/ShorelineSurface.comp.glsl`, `Shaders/Shoreline/ShorelineWetMaterial.glsl` | What is read when water and ground are drawn, and the wet sand (section 5) |
| ShorelineOptics (`Source/PillowFort/Demos/Horizon/ShorelineOptics.h`), `Shaders/Sea/SeaTransmission.glsl` | Seeing the ground through the water (section 6) |
| CoastalArea (`Source/PillowFort/Demos/Horizon/CoastalArea.h`) | Puts it all together: the start, the clock, the panel |
| `Source/PillowFort/VulkanGraphics/VulkanInstance.cpp` | Switches `VK_EXT_conditional_rendering` on, if the graphics card has it |
| `Source/PillowFort/Demos/Horizon/ShorelineReference.h` | The same step once more, in C++ and with `double`. The tests compare with it |
| `Tests/TutorialHarness/ShorelineTests.cpp`, `Tests/TutorialHarness/ShorelineGpuTests.cpp` | The two tests |
| `Tests/TutorialHarness/Checkpoints/Chapter43Numerics.h`, `Tests/TutorialHarness/Checkpoints/Chapter43Numerics.cpp` | The small program of section 0 |

There are also three prepared copies, for those who have PowerShell 7
([Working a prepared exercise](ReferenceSolutions.md#working-a-prepared-exercise)): the small
program, `ch43-numerics`, and the pairs `ch43-clock` and `ch43-wet-history` for sections 3 and
5. You do not need them. This page makes the same changes in your checkout, and that is quicker.

</details>

---

## 0. A Face, A Still Lake, And A Stable Step

### What a cell knows

The coast is cut into squares of one metre, the *cells*. To begin with, take a single row of
them, so that there is only left and right. Each cell knows:

| | | Unit |
| --- | --- | --- |
| h | how deep the water in it is | m |
| u | how fast it moves, to the right | m/s |
| q = h · u | how much passes in a second, for each metre of width | m²/s |
| bed | how high the ground is | m |

h + bed is the level of the water. (In the program a cell has two q, one in x and one in z.)

Two neighbours share a side, a *face*. What leaves the one comes into the other. So both have to
use the same number for it, F. A step of dt seconds, with cells of dx metres, is

```text
new h = old h - dt/dx * (F at the right side - F at the left side)
```

**Work it out:** two cells between two walls, each 1 m long. In the left one the water is 1 m
deep, and the right one is dry. Through the side between them pass 1.566 m² in a second. How
deep is the water in each after 0.05 s?

<details>
<summary>Check your answer</summary>

0.05 · 1.566 = 0.078 m have gone over. So it is 0.922 m deep on the left and 0.078 m on the
right. Together that is still 1 m. Whatever number F is, nothing can get lost, because both
cells use the same one.

</details>

### What passes through a side

But where does the 1.566 come from? Nothing moves yet. Two things go through a side: the
water, and the motion that it takes along. For water of the depth h with the speed u, these
two numbers are

```text
F(h, u) = ( h*u,  h*u*u + g*h*h/2 )
```

The first changes h, by the line above. The second changes q in the same way. Its last part,
g·h²/2, is the weight of the water, which presses against the side even when it stands still.

At our side two different columns meet, and each has an F of its own. Both count. How much each
of them counts depends on how fast a push gets from one to the other. In shallow water it
travels with √(g·h), on top of the water's own speed. So it runs to the left with the speed a
and to the right with the speed b, and what passes the side is a mixture:

```text
a = min(0, uLeft - sqrt(g*hLeft), uRight - sqrt(g*hRight))
b = max(0, uLeft + sqrt(g*hLeft), uRight + sqrt(g*hRight))
F = (b*F(left) - a*F(right) + a*b*(right - left)) / (b - a)
```

The last line is used twice, for the water and for the motion. In the first, `right - left` is
the difference of the h, and in the second that of the q. (Its name is HLL, after Harten, Lax
and van Leer.)

**Work it out:** the left column is 1 m deep, the right one is dry, nothing moves, and
g = 9.81 m/s². What are a and b? What are both parts of F?

<details>
<summary>Check your answer</summary>

√9.81 = 3.132, so a = −3.132 and b = 3.132. On the left F is (0, 4.905), and on the right
(0, 0).

For the water, a·b·(0 − 1) / (b − a) = 9.81 / 6.264 = **1.566**. For the motion,
b · 4.905 / (b − a) = **2.4525**. The weight of the left column starts it all.

</details>

### A step in the ground

Now a lake between the two walls, with a step in its ground. On the left the ground is at 0,
with 1 m of water on it. On the right it is at 0.5 m, with 0.5 m of water. The level is 1 m on
both sides, and nothing moves. So nothing must ever happen.

**Predict:** what does the formula say?

<details>
<summary>Check your answer</summary>

It lets 0.783 m² pass in a second, to the right. That is uphill. The formula sees 1 m here and
half a metre there, and nobody has told it about the ground.

</details>

So let both sides look at the same ground, the higher one. What stands lower cannot pass
anyway:

```text
hStar = max(0, h + bed - max(bedLeft, bedRight))
```

The formula gets these two depths, and the speeds as they were. **Work it out** for the lake.

<details>
<summary>Check your answer</summary>

`hStar` is 0.5 m on both sides. So no water passes, and the push through the side is
g · 0.5² / 2 = 1.226.

That is better, but not yet right. The wall on the far left is 1 m under water, and pushes the
left cell with 4.905. From the right come only 1.226. So the water in the left cell begins to
move: after the first step its q is 0.05 · (4.905 − 1.226) = 0.184. In a real lake something
else pushes back.

</details>

<a id="ch43-numerical-bridge"></a>

### Attempt CH43-numerical-bridge: the side between two cells

What pushes back? Find it, and write the function that does all of this for one side. Open
`Tests/TutorialHarness/Checkpoints/Chapter43Numerics.h`, and before you read on there, delete
what stands between the braces of `HydrostaticFace`. This is what you get and give back:

```cpp
struct Column
{
    double h = 0;
    double q = 0;
};

struct Face
{
    Column flux;
    double leftPressure = 0;
    double rightPressure = 0;
};

inline Face HydrostaticFace(Column left, Column right, double bedLeft, double bedRight)
```

- `flux` is F, worked out from the two `hStar`.
- `leftPressure` is what the left cell has to add to `flux.q`, so that a lake stays at rest.
  `rightPressure` is the same for the right cell.
- A column no deeper than `DRY_DEPTH`, a tenth of a millimetre, does not move, whatever its
  `q` says.
- Between two dry columns nothing passes. Take care not to divide by zero there.

`GRAVITY` and `DRY_DEPTH` are there already.

**Acceptance:** checkpoint 2. A small program works out the two examples from above with your
function. Then it lets water run along a row of twelve cells, and compares every step with the
C++ version that the tests use.

**Transfer:** the step is only 0.25 m high, and the level is still 1 m. What are the two pushes
now?

<details>
<summary>Hint 1: the left column</summary>

At this side the left column is 1 m deep. With its upper half it leans against the water of
its neighbour. What does it lean against with its lower half?

</details>

<details>
<summary>Hint 2: which depth, which speed</summary>

The speeds are `q / h` of the columns as they come in. Only the depths are cut. So what goes
into the formula is `hStar`, and `hStar` times the speed.

</details>

<details>
<summary>Hint 3: another step</summary>

The water is 2 m deep, and the step is 1.5 m high. The whole column presses with
g · 2² / 2 = 19.62. Half a metre of it leans against the neighbour, and that is
g · 0.5² / 2 = 1.23. The other 18.39 have to go somewhere.

</details>

<details>
<summary>Worked solution: the whole function</summary>

It is the step itself. The lower half of the left column leans against it, and the step pushes
back just as hard: with the whole weight, less the part that the neighbour takes. That is
4.905 − 1.226 = 3.679. With it, the left cell gets 4.905 from the right, as much as from its
wall, and it stays where it is. The right column stands on the step. Its `hStar` is its whole
depth, and it gets nothing extra.

```cpp
inline Face HydrostaticFace(Column left, Column right, double bedLeft, double bedRight)
{
    const double bed = std::max(bedLeft, bedRight);
    const double hl = std::max(0.0, left.h + bedLeft - bed);
    const double hr = std::max(0.0, right.h + bedRight - bed);
    const double ul = left.h > DRY_DEPTH ? left.q / left.h : 0;
    const double ur = right.h > DRY_DEPTH ? right.q / right.h : 0;
    const double a = std::min({0.0, ul - std::sqrt(GRAVITY * hl), ur - std::sqrt(GRAVITY * hr)});
    const double b = std::max({0.0, ul + std::sqrt(GRAVITY * hl), ur + std::sqrt(GRAVITY * hr)});
    const Column fl{hl * ul, hl * ul * ul + 0.5 * GRAVITY * hl * hl};
    const Column fr{hr * ur, hr * ur * ur + 0.5 * GRAVITY * hr * hr};
    Column flux{};
    if (b > a)
    {
        flux = {(b * fl.h - a * fr.h + a * b * (hr - hl)) / (b - a),
                (b * fl.q - a * fr.q + a * b * (hr * ur - hl * ul)) / (b - a)};
    }
    return {flux, 0.5 * GRAVITY * (left.h * left.h - hl * hl),
            0.5 * GRAVITY * (right.h * right.h - hr * hr)};
}
```

Without `leftPressure` no water would be lost. The sum would be right in every step, and still
the lake would begin to move. Counting the water is not enough.

**The transfer.** `hStar` is 0.75 on both sides. So the left push is
g/2 · (1² − 0.75²) = 2.146, and the right one is 0.

</details>

### Checkpoint 2: your numbers

The small program needs no window and no graphics card. Open **Developer PowerShell for VS
2022** from the Start menu, go to the root of the checkout, and let the compiler make it:

```powershell
cl /nologo /std:c++20 /EHsc /I Source /Fo:Build\ /Fe:Build\numerics.exe Tests\TutorialHarness\Checkpoints\Chapter43Numerics.cpp
.\Build\numerics.exe
```

It begins with numbers that you know:

```text
Face: Fh=1.566045976 m^2/s, Fq=2.4525 m^3/s^2
Euler dt=0.05 s: h=[0.9216977012, 0.07830229882] m, q=[0.122625, 0.122625] m^2/s
Lake: Fh=0, Fq=1.22625, PL=3.67875, PR=0; omitted PL gives qL=0.1839375
```

**It must end with `PASS: Chapter 43 numerical bridge`.** Otherwise it stops with a line that
begins with `FAIL:` and says what is wrong. (One thing it does not notice: whether you have
worked out the speeds with h or with `hStar`. Look at that yourself.)

The rest of the file is short. `Euler` does one step for a whole row. `Step` does two, and
takes the mean of the old state and the second result. That is more exact (its name is RK2),
and the graphics card does it in the same way.

### How long may a step be?

In a step, everything flows for dt seconds as it did at the start. If a push could cross a whole
cell in that time, the numbers run wild. So the program allows

```text
dt <= 0.2 * dx / (|u| + |v| + 2*sqrt(g*h))
```

Here v is the speed along z, and the fastest cell counts for all. (This is called the CFL limit,
after Courant, Friedrichs and Lewy. The 0.2 belongs to the method of section 2.)

**Work it out:** in a cell the water is 1 m deep, and moves at 3 m/s in x and 4 m/s in z. The
program would like to make steps of 1/60 s. May it? May it do two of half that length?

<details>
<summary>Check your answer</summary>

3 + 4 + 2 · 3.132 = 13.26 m/s, so a step may last 0.0151 s. A sixtieth is 0.0167 s, and too
long. Half of it fits.

In this chapter's square the water is at most 3 m deep. At rest that makes 10.8 m/s, and a
whole sixtieth fits. But as soon as the water there moves at more than 1.2 m/s, it does not.
Section 3 has to deal with that.

</details>

## 1. A Bed That Does Not Move With The Camera

### Checkpoint 3: the ground under the water

Start the program as in the second run of checkpoint 1. Under **Scene**, open **Terrain**, and
tick **Show cell edges** and **Show rings**. Now fly: along the beach, 200 metres inland, and
up. **Not everything goes with you. How large is what stays, and how large are its cells?**

<details>
<summary>Check your answer</summary>

The rings of Chapter 36 go with you, each in its own colour, with small cells near you and
large ones far away.

One square stays. It is 288 metres wide and green all over, and its cells are one metre wide
however far away you are. That is the ground under this chapter's water: 256 metres for the
water, and 16 more on every side, where it meets the rings.

</details>

**Work it out:** suppose the water used the ground of the rings. You walk away, and when you
are 130 metres off, the cells here become four metres wide. The ground is then drawn coarser:
at one place in the shallows it lies 17 cm lower than before, at others up to 33 cm higher or
lower. The sea was at rest. What does it do?

<details>
<summary>Check your answer</summary>

How deep the water in a cell is, is a number, and your walk has not changed it. So at that
place the level goes down with the ground, by 17 cm, and at others it goes up. Those are holes
and hills as high as the waves, and they run off in all directions. All you did was take a
walk.

So this water gets a ground of its own, which is worked out once, when the program starts.

</details>

<a id="ch43-fixed-bed"></a>

### Attempt CH43-fixed-bed: one number for one cell

The heights of this ground are known at the corners of the cells. Take one cell, seen from
above:

| | x | x + 1 |
| --- | --- | --- |
| **z** | a | b |
| **z + 1** | c | d |

It is drawn as two triangles, which meet along the line from b to c. But a step of the water
wants *one* height for the whole cell. It has to be the one with which depth times area is the
water that you see. Write it down as a formula of a, b, c and d.

**Acceptance:** for a = 0, b = 1, c = 1 and d = 0 it gives 2/3. If all four corners lie in one
slanting plane, it gives the height in the middle of the cell.

**Transfer:** the same four heights, but now the triangles meet along the line from a to d.
What does the cell get?

<details>
<summary>Hint 1: the middle is not the mean</summary>

The middle of the cell lies on the line from b to c. In the example its height is 1, and
everything else is lower.

</details>

<details>
<summary>Hint 2: one triangle</summary>

The mean height of a flat triangle is the mean of its three corners, however it is tilted.

</details>

<details>
<summary>Hint 3: two triangles</summary>

They are equally large, so each counts half. Which corners belong to both?

</details>

<details>
<summary>Worked solution: the formula</summary>

The triangles have the corners a, b, c and b, c, d. Their means are (a + b + c) / 3 and
(b + c + d) / 3, and the mean of these two is (a + 2·b + 2·c + d) / 6. In
`Terrain::CreateCoastalBedCache` it stands like this:

```cpp
// Area mean of the two triangles, not a bilinear midpoint sample.
m_coastalBedMeans[size_t(z) * SHORE_CELLS + x] =
    (nodes[i] + 2 * nodes[i + 1] + 2 * nodes[i + side] + nodes[i + side + 1]) / 6;
```

Everything that touches this ground uses the same corners and the same two triangles: the
picture, the roots of the grass, and the surface of the water, whose corners lie exactly above
those of the ground.

**The transfer.** (2·a + b + c + 2·d) / 6, which is 1/3 in the example. So the same four
corners can hold different amounts of water, and their plain mean, 1/2, is wrong both times.
On this coast it would be wrong by at most 6 mm. But a film of water that runs back down the
sand is thinner than that.

</details>

### The hollow behind the ridge

At the start the sea lies still, at the height 0. So where the ground is lower than that, there
is water, and h = −bed.

**Work it out:** think of the hollow in front of **Coast shore**. Eight of its cells lie up to
4 cm lower than the sea. All around it, the sand is at least 4 cm *higher* than the sea. Is
there water in the hollow at the start? So how does the program have to go about it?

<details>
<summary>Check your answer</summary>

No. Water gets there only when a wave comes over the ridge.

So "every cell that is lower than 0" is the wrong rule. The sea has to flood in from the edge.
The program begins with the low cells on the edge of the square, and goes from each to its four
neighbours, as long as those are low, too. `FillConnectedOcean` in `ShorelineReference.h` does
this with every cell that it comes to:

```cpp
const auto admit = [&](size_t i)
{
    if (!visited[i] && bed[i] < level)
    {
        visited[i] = true;
        pending.push(i);
        state[i].h = level - bed[i];
    }
};
```

There are ten such hollows on this coast.

</details>

<details>
<summary>A row of holes: where two draws share an edge at 4x MSAA</summary>

The square draws its own ground, so the shader of the rings throws its pixels away inside the
square. But it runs once for a pixel, while the edge of the square covers each of the four
samples by itself. So a pixel whose middle lay inside was thrown away, and those of its samples
that lay outside had no ground at all: a dotted line of holes. Now `Terrain.frag.glsl` throws a
pixel away only if the ground under all of it lies inside. Along the edge both are drawn, and
the depth test decides for each sample:

```glsl
vec2 halfPixel = 0.5 * (abs(dFdx(worldPosition.xz)) + abs(dFdy(worldPosition.xz)));
if ((ring & SHORE_PATCH_RING) == 0u && coastalPatchContains(worldPosition.xz - halfPixel) &&
    coastalPatchContains(worldPosition.xz + halfPixel))
{
    discard;
}
```

</details>

## 2. Water That Can Both Stay Still And Move

### Cells with a slope

Section 0 took the water in a cell as flat. That counts right, but it wears the waves down.
Let a wave of 40 cm, from trough to crest, come in on one row of this beach. With the cells of
this section it is 45 cm high where the water is 1 m deep, because waves grow a little as the
water gets shallow. With flat cells it is only 30 cm.

So every cell gets slopes, which it finds by looking at its neighbours: one for the level of
the water, one for the ground, one for the speed. (The name of this is MUSCL.) This function
makes each of them. `l`, `c` and `r` are the numbers of the left neighbour, of the cell itself
and of the right neighbour. The result is by how much the number grows from the left side of
the cell to its right side:

```glsl
float limited(float l, float c, float r)
{
    vec3 d = vec3(1.5*(c-l),0.5*(r-l),1.5*(r-c));
    if (all(greaterThan(d,vec3(0)))) { return min(d.x,min(d.y,d.z)); }
    if (all(lessThan(d,vec3(0)))) { return max(d.x,max(d.y,d.z)); }
    return 0;
}
```

**Work it out:** what does it give for the levels 0, 1, 2? For 0, 1, 1? For 0, 1, 0?

<details>
<summary>Check your answers</summary>

1, then 0, then 0. It has three candidates: a slope from the left neighbour, one from the
right, and one from both. It takes the smallest. If they do not agree on the direction, it
takes none.

In the second case, the slope from the left would lift the right side of the cell to 1.75,
higher than everything around it: a wave out of nothing. The third case is the top of a wave,
and it stays flat. So this method, too, takes a little from every crest.

</details>

### Checkpoint 4: one term less

Open `Shaders/Shoreline/ShorelineStep.comp.glsl`, and search in `main` for this line:

```glsl
rhs.y += e.leftPressure - w.rightPressure - source.x;
```

Take ` - source.x` out of it. (A few lines higher, `source` is worked out. That is the answer
to the next attempt, so do not read it yet.) Build, start as in the second run of
checkpoint 1, wait a minute, and then turn round. **What does the sea do? What does it no longer
know?**

<details>
<summary>Check your answers</summary>

It comes up the beach. No wave brings it. All of it begins to run at once, and after a
quarter of a minute you stand in it. After a minute it is more than a hundred metres inland,
and four metres higher than the sea.

It runs as if the beach were flat. Nothing tells it that the ground rises, so nothing holds
it back.

</details>

<a id="ch43-balanced-transport"></a>

### Attempt CH43-balanced-transport: a slope inside the cell

Between two cells, a step in the ground pushed the water back. That was section 0. Now the
ground also rises *inside* a cell. At its left side the ground is at `bedMinus`, and the water is
`hMinus` deep. At its right side it is `bedPlus` and `hPlus`. What does the ground inside the
cell have to give to q, so that a lake at rest stays at rest? It is one line. In the step it is
multiplied by dt/dx and *added* to q, so a push to the right is positive.

**Acceptance:** (1) A lake with `hMinus` = 1 and `hPlus` = 0.8, on ground that rises from 0 to
0.2. The push through the left side, the push through the right side, and your line have to add
up to 0. (2) Flat ground, with `hMinus` = 1 and `hPlus` = 0.9. That is the slope of a wave, and
the ground has no say in it: your line has to give 0. Then compare with the shader, put the line
of checkpoint 4 back, build, and look whether the sea stays in its place.

**Transfer:** what does your line give for a cell of dry sand, and why does that matter? And
the beach also rises along z. What is needed for that?

<details>
<summary>Hint 1: who pushes where</summary>

Draw the cell from the side. From the left, the water of the neighbour pushes to the right.
From the right, it pushes to the left. And the ground slants. In which direction does slanting
ground push the water that stands on it?

</details>

<details>
<summary>Hint 2: in numbers</summary>

From the left come g · 1² / 2 = 4.905, and from the right g · 0.8² / 2 = 3.139. The ground has
to make up for the difference.

</details>

<details>
<summary>Hint 3: in letters</summary>

x² − y² is (x + y) · (x − y). And in a lake at rest, the depth shrinks by just as much as the
ground rises.

</details>

<details>
<summary>Worked solution: the line</summary>

4.905 − 3.139 = 1.766 are left over, to the right. So the ground has to push with 1.766 to the
left. In letters, that is

```text
g/2 * (hMinus*hMinus - hPlus*hPlus) = g/2 * (hMinus + hPlus) * (hMinus - hPlus)
                                    = g/2 * (hMinus + hPlus) * (bedPlus - bedMinus)
```

because in a lake at rest `hMinus - hPlus` is the same as `bedPlus - bedMinus`. It gets a minus
in front, since it pushes to the left where the ground rises to the right. Only the last form is
right: the first one would take away every push, on flat ground too, and no wave could ever
start. The shader does it for x and z at once:

```glsl
source = -0.5*G*vec2((cx.minusState.x+cx.plusState.x)*(cx.plusBed-cx.minusBed),
    (cz.minusState.x+cz.plusState.x)*(cz.plusBed-cz.minusBed));
```

In a lake, it cancels the two pushes exactly. In water that moves, it is what pulls a wave
back down the beach.

**The transfer.** 0, because both depths are 0. Sand without water must not get a q, or it
would begin to flow. Along z it is the same once more, with the two other sides. That is
`source.y`.

</details>

### The ground holds the water back

Water that runs back down the sand gets thinner and thinner, and thin water gets fast. The
ground has to hold it. How much, says Manning's formula. In it, n is how rough the ground is.
Here it is 0.025, a choice: nobody has measured this sand.

```text
new q = q / (1 + dt * g * n*n * |q| / h^(7/3))
```

**Work it out:** a film of water is 0.18 mm deep, and its q is 0.0174 m²/s. (1) How fast is it?
(2) How long may a step be then, by the rule of section 0? (3) How fast is it after a thousandth
of a second under this formula? (4) The same as (3), for water that is 1 m deep and moves at
1 m/s.

<details>
<summary>Check your answers</summary>

(1) 0.0174 / 0.00018 = 97 m/s, faster than a racing car. (2) 0.2 / 97 = 0.0021 s. (3) h^(7/3) is
about 1.8 · 10⁻⁹, so q is divided by 59, and 97 m/s become 1.6. (4) It still moves at 0.99999 m/s.
The same rule stops a film at once, and a wave does not notice it.

These are nearly the numbers of a real film on this beach, in a run without the formula. What it
did to the rest of the water, you will see in section 3.

</details>

`ShorelineFriction.comp.glsl` does half of this before every step and half after it.

## 3. The Same Water At Different Frame Rates

### Checkpoint 5: ten seconds of nothing

Start the program as in the second run of checkpoint 1, and wait until waves come in. Take the
window by its title bar, move it about for ten seconds, and let go. While you hold it, the
program cannot draw. **What does the water do when you let go?**

<details>
<summary>Check your answer</summary>

It hurries. For about a second all waves run much too fast, and then at their usual pace
again. Ten seconds were missing, and the water has made up for them.

You can also see it under **Stats**, in **Coastal systems**. `Backlog` jumps to ten seconds and
falls to 0 again, and as long as it is large, a line says `Water simulation is behind`.

</details>

The water always moves in *ticks* of 1/60 s. A frame does as many of them as are due.

**Work it out:** why does it not do one step in every frame, just as long as the frame took?

<details>
<summary>Check your answer</summary>

A long frame would need a step that is longer than section 0 allows. And even where it is not,
the water would come out a little different at every frame rate. With ticks, the same waves run
up the same beach on a slow computer and on a fast one.

</details>

<a id="ch43-physical-clock"></a>

### Attempt CH43-physical-clock: how many ticks are due?

Open `Source/PillowFort/Demos/Horizon/ShorelineClock.h`. In `FrameSteps`, the first `else` is for
water that runs. Delete the three lines between its braces before you read them, and write your
own.

- `elapsed` is how many seconds have passed since the last frame.
- `maximum` is how many ticks one frame may do. The program says 8.
- `TICK` is the length of a tick, 1/60 s.
- `m_backlog` is the time that is not worked off yet, in seconds. It stays from frame to frame.
- `count` is your answer: the ticks of this frame.

**Acceptance:** ten seconds make 600 ticks at 30, at 60 and at 144 frames a second. A frame that
took a whole second does 8 ticks, and 0.867 s are still owed. No time gets lost, and none is
made up. Build, and ask the test. It prints some twenty lines about all sorts of things. Yours is
`PASS: 30/60/144 Hz tick equivalence, retained backlog, pause, single-step and reset`. Or it
stops with a line that begins with `FAIL:` and says which promise is broken:

```powershell
.\Build\Artifacts\Release\TutorialShorelineTests\TutorialShorelineTests.exe
```

**Transfer:** after that long frame comes one in which `elapsed` is 0. How many ticks does it
do? Can that be right?

<details>
<summary>Hint 1: two limits</summary>

There cannot be more ticks than there is time for, and not more than `maximum`. The smaller
number counts.

</details>

<details>
<summary>Hint 2: only whole ticks</summary>

At 144 frames a second a frame is shorter than a tick. What it brings is too little for a tick,
but it must not get lost.

</details>

<details>
<summary>Hint 3: what is worked off</summary>

Take off what you have done, and not what you had: `count` ticks, and no more.

</details>

<details>
<summary>Worked solution: three lines</summary>

```cpp
m_backlog += elapsed;
count = uint32_t(std::min(double(maximum), std::floor((m_backlog + 1e-10) / TICK)));
m_backlog = std::max(0.0, m_backlog - count * TICK);
```

The time comes in, whole ticks are taken out, and the rest waits. Fractions such as 1/30 are
never exact in a computer, and a sum of them can come out a hair too small. Without the `1e-10`
a tick would then be late.

**The transfer.** Eight again, because 0.867 s are still owed. A frame that brings no time can
still have work to do.

</details>

**Work it out:** below how many frames a second does the water never catch up? And if a frame
might do only one tick at most?

<details>
<summary>Check your answers</summary>

Eight ticks are 0.133 s. A frame that takes longer brings more time than it works off. So below
7.5 frames a second the backlog only grows, and later the water has to race through all of it.
(Many games throw the rest away instead. Then the water is slow for a while, but it never races.
This program keeps it, so that the same ten seconds always make the same water.)

With one tick it is below 60. At 30 the water would be in slow motion, and at 60 nobody would
notice anything, until the program is held up once. From then on it would always be behind.

</details>

### Between two ticks

**Work it out:** your screen shows 144 frames a second. More than half of them have no tick.
What should the water look like in those?

<details>
<summary>Check your answer</summary>

If they show the last state, the water stands in most frames and jumps in the others. So every
frame shows a mixture of the last two states, depending on how much of the next tick has gone
by. The price is that you see the water up to one tick late, by 17 ms. The FFT around it has to
use the same late time, or the waves would not fit together at the edge.

</details>

### Checkpoint 6: too fast for one step

On this coast a whole tick just fits into one step. The fastest cell comes to 11.4 m/s, and 12
are allowed. The friction of section 2 sees to that. Take it away: set `FLOW_MANNING_N` in
`Source/PillowFort/Demos/Horizon/CoastalArea.h` to `0.0f`, build, and start as in checkpoint 1
with `--fixed-dt 0.1`. Then every frame counts as a tenth of a second. Watch the line `Last tick
subdivisions` in **Coastal systems**, for half a minute or more. **What does the program do when
a step is too long? And when nothing helps any more?**

<details>
<summary>Check your answers</summary>

At first the number is 1. After about 50 seconds of water it is 2, then 4, and in the end 8. The
program tries the tick in one step. If that was too long for some cell, everything goes back to
where it was, and it does two steps instead, or four, or eight.

After about 160 seconds even eight are too long, for some film on the sand. Then the last good
water stays on the screen, the clock stops, and the panel says `Water stopped: flags 1; reset
required`. (The 1 means that a step was too long.) To go on, press **Reset water**. The water then
begins anew.

</details>

Put the friction back, and build.

**Work it out:** the graphics card gets its work as a list, which is finished before it begins.
How many steps stand in that list for each tick? How many of them are needed if the first try
is good?

<details>
<summary>Check your answer</summary>

1 + 2 + 4 + 8 = 15, and one. The graphics card has to skip the other fourteen by itself. The
CPU would hear too late how the first try went.

</details>

<details>
<summary>How the graphics card skips a step</summary>

`ShorelineAdaptive.comp.glsl` writes down whether the next try is needed. With the extension
`VK_EXT_conditional_rendering`, Vulkan looks at that number and leaves the dispatches out. (Its
two functions are not in `vulkan-1.lib`. The program asks for them with `vkGetDeviceProcAddr`.)
Without it, the sizes of the dispatches come out of a buffer, and the shader writes 0 there. An
empty dispatch costs a little, but it does nothing.

To write the list of fifteen steps anew for every tick took the CPU too long. So it is written
once, into two secondary command buffers. (Those are lists that another list calls, with
`vkCmdExecuteCommands`.) There is one for each of the two buffers between which the water goes to
and fro. Only the times of the steps change, which the waves at the edge need (section 4).

It would be cheaper to look for the fastest cell first, and then to choose the number of steps.
But water can get faster within a tick, so the program would still have to look again
afterwards.

</details>

## 4. Waves From The Open Sea

### Checkpoint 7: from above

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view "Coast aerial" --sky sun --msaa 4 --coast-water-view elevation
```

From 80 metres up you look along the coast, with the land on your left and the sea on your
right. The counted water is coloured by its height. Press **Reset water** under **Coastal
area**, and watch for a minute. **Where do the waves come from? What happens to the distance
between them?**

<details>
<summary>Check your answers</summary>

At first all of it has the same colour, because it is level. Then a crest comes in over the
edge of the coloured square, out at sea, and more follow it. Nearer to the beach they get
slower. The next one comes closer, and they crowd together.

</details>

**Is the sum right?** Tick **Paused**, and look at **Coastal systems** under **Stats**. When the
water began, there were 28,894 m³ of it in the square. **Work it out:** which of the numbers
there have to add up to `Volume`?

<details>
<summary>Check your answer</summary>

28,894, and what has come in over the edge (`Boundary`), and what the program itself has added
near the edge (`source`, more about that below), and `Dry correction`. That last one is what it
adds when a cell comes out a hair below 0 and is set to 0. What has gone out has a minus.

What is still missing then stands under `Unaccounted`, as a part of the whole. It should be
below a millionth. If it ever grew to a hundred-thousandth, the water would stop.

</details>

### Which waves may come in?

This way of counting has one fault that no care removes. In it every wave runs with √(g · d),
where d is the depth. A real wave runs with √(g · tanh(k · d) / k), where k is 2π / its length,
and that is slower. With k · d = 0.5 the difference is 4 %, and with 1.5 already 29 %. So only
long waves are let in: at least 42 m long, and with k · d no larger than 0.5. That is the swell
of this sea. The waves that the wind makes here are a good ten metres long. They stay outside,
and reach the beach only as light and shade on the water.

**Work it out:** the FFT of this coast takes the sea as 2 m deep everywhere. There the swell
is 60 m long. On its way in, its frequency stays the same. How many seconds are there
between two waves? And how long are they where the water is 1 m deep, and where it is 25 cm
deep? Take √(g · d) for the speed.

<details>
<summary>Check your answers</summary>

At 2 m it runs at 4.43 m/s, so there is a wave every 13.5 s. At 1 m it runs at 3.13 m/s, and gets
42 m far in that time. At 25 cm it is 1.57 m/s and 21 m. That is how they crowd together.

</details>

### At the edge

Outside, the formula says how deep the water is and how fast it moves. Inside, the program works
both out, step by step. What is right on the edge? If you take the formula's numbers there, a wave that comes back from
the beach runs against them like against a wall, and is thrown back.

In shallow water there are two numbers that travel. Count u outwards, and they are

```text
out = u + 2*sqrt(g*h)     travels outwards
in  = u - 2*sqrt(g*h)     travels inwards
```

So `out` has to come from the water inside, and `in` from the formula outside.

<a id="ch43-offshore-contract"></a>

### Attempt CH43-offshore-contract: what comes in, and what goes out

Write a function for the edge, on paper. It gets the depth and the speed of the last cell
inside, and the depth and the speed that the formula gives for the water outside. It gives back
the depth and the speed on the edge.

**Acceptance:** try it on three edges. (1) The water is 1 m deep and still on both sides. Then
it is on the edge, too. (2) Outside the sea is still and 1 m deep. Inside, a wave is on its way
out: 1.1 m deep, at 0.3 m/s. It must go through nearly unchanged. (3) Inside the water is still
and 1 m deep. From outside comes a wave of 1.1 m, at −0.3 m/s. It must come in nearly unchanged.

**Transfer:** the sea is a sum of waves that run in many directions, and some of them away from
the land. Which of them does the edge out at sea have to let in? And the two edges that run from
the land out to sea?

<details>
<summary>Hint 1: what is known</summary>

`out` and `in` are known: one from inside, one from outside. On the edge itself there are one h
and one u, and both formulas hold for them. That makes two equations.

</details>

<details>
<summary>Hint 2: a shorter name</summary>

Write c for √(g · h). Then out = u + 2·c, and in = u − 2·c. What do you get if you add them? If
you subtract them?

</details>

<details>
<summary>Hint 3: along the edge</summary>

In the program the water can also move along the edge. That speed is carried by the water
itself. So take it from the side that the water comes from.

</details>

<details>
<summary>Worked solution: two equations</summary>

The sum is 2·u, and the difference is 4·c. So

```text
u = (out + in) / 2
c = (out - in) / 4
h = c*c / g
```

For (2), out = 0.3 + 6.57 and in = 0 − 6.26. That gives 0.303 m/s and 1.099 m. (3) is the same
with a minus in front of the speed.

In the program it is this function of `ShorelineSampling.glsl`. `u` is the cell inside and
`target` what the formula says, and each holds a depth and two q:

```glsl
vec3 shoreIncoming(vec3 u, vec4 target, bool zAxis, float outward)
{
    if (u.x <= DRY && target.x <= DRY) { return vec3(0); }
    float ui=u.x > DRY ? outward*(zAxis ? u.z : u.y)/u.x : 0.0;
    float ut=target.x > DRY ? outward*(zAxis ? target.z : target.y)/target.x : 0.0;
    float impedance=max(target.w,0.1);
    float outgoing=ui+2.0*impedance*sqrt(G*max(u.x,0.0));
    float incoming=ut-2.0*impedance*sqrt(G*max(target.x,0.0));
    float normal=0.5*(outgoing+incoming);
    float c=max(0.0,0.25*(outgoing-incoming)/impedance);
    float h=c*c/G;
    vec3 tangent=normal < 0.0 ? target.xyz : u;
    float v=tangent.x > DRY ? (zAxis ? tangent.y : tangent.z)/tangent.x : 0.0;
    return zAxis ? vec3(h,h*v,h*normal*outward) : vec3(h,h*normal*outward,h*v);
}
```

`outward` is −1 or 1, so that one function is enough for all four edges. `tangent` is hint 3.
`impedance` is a little less than 1: the swell is a little slower than √(g · d), and this makes
up for it.

Do not mistake `out` and `in` for a and b of section 0. Those are speeds, with √(g · h) and
without the 2. If you put them in here, a still metre of water comes out 25 cm deep.

**The transfer.** Every wave that runs towards the land. One that runs away from it has to come
from inside, if there is one. A wave that comes at a slant enters over the edge out at sea and
over one of the two others, and leaves over the third. The program takes all waves that have a
part towards the land, `k.x < 0`, and at each edge only their `in` counts.

</details>

No edge is perfect. So the first twelve cells inside are also pulled towards the formula: hard
at the edge, and hardly at all in the twelfth. What that adds or takes away is the `source` in
the sum above.

### Who draws the swell?

**Work it out:** the swell is in the counted water now. It is also still in the FFT. Somebody
finds the beach too calm, and adds the FFT's height on top. What does the sea look like then?

<details>
<summary>Check your answer</summary>

Every wave is there twice. Out at the edge the two lie on each other, and are twice as high.
Farther in, the counted one gets slower, while the other runs on at 4.4 m/s, right into the
sand. So there are two crests for one wave.

So inside the square, the counted level *takes the place* of the FFT's height. Only the short
waves are taken from the FFT there, and only as slopes, for the light.

</details>

<details>
<summary>More about the edge, and a trap in tanh</summary>

- **Depth and speed, not q.** The edge also cuts through the beach, where the water is a
  millimetre deep. The q of a wave in 2 m of water, squeezed through that, would be hundreds of
  metres a second. So the program takes the speed from the formula, and multiplies it with the
  depth that is really there.
- **Worked out once.** `ShorelineIncident.comp.glsl` finds out for every point of the edge what
  each wave does there. Its frequency stays, and so does its length *along* the edge. What is
  left to find is k for the depth at this point.
- **tanh.** With 2 m of water, the smallest waves of the FFT have k · d up to 325. `tanh` is
  1 from about 9 on. But the Windows driver of AMD works it out with `exp`, and beyond about
  88 that is too large for a float. The result is a NaN, and one NaN in an FFT spreads over
  the whole sea. So `depthTanh` in `Shaders/Ocean/Ocean.glsl` takes `tanh(min(kd, 10.0))`.

</details>

## 5. Remember Where Water Has Been

### Checkpoint 8: after a wave

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view "Coast shore" --sky sun --msaa 4 --coast-water-view wetness
```

Dark blue is dry, and yellow is wet. The water is yellow, too, so look at the edge of the yellow
that is nearest to you. **What does the sand there do after a wave?** Watch three of them. Then
choose **Water** under **Coastal view**, tick **Paused** when a wave has gone back, and choose
**Wetness** again. **Predict:** what does the sand do in the pause?

<details>
<summary>Check your answers</summary>

It is yellow as far as the water came, and slowly turns back to blue. Before it gets far, the next
wave makes it yellow again.

In the pause it stays as it is. The sand dries in the water's time, and not in yours. (**Step**
lets both go on for a sixtieth of a second.)

</details>

<a id="ch43-wet-history"></a>

### Attempt CH43-wet-history: sand that remembers

Every cell has one more number, from 0 for dry to 1 for wet. Open
`Shaders/Shoreline/ShorelineSurface.comp.glsl`, and search for `float wet=`. Delete that line
before you have read all of it, and write your own.

- `displayedState(i).x` is how deep the water in this cell is. More than 0.0001 m counts as water.
- `old` is what the cell remembered in the last frame.
- `surface.dt` is how much time has passed for the water since then, in seconds.
- After 25 dry seconds, 1/e of it is left. That is 37 %.

**Acceptance:** under water it is 1. After 12.5 dry seconds it is 0.61. Sand that was never under
water stays at 0. And two frames of 10 ms make the same as one of 20 ms. Build, and ask the test.
(`RTX` is a part of the graphics card's name. Put in a part of yours.) It says `PASS`, or
`FAIL: wet history persists and decays after retreat`:

```powershell
.\Build\Artifacts\Release\TutorialShorelineGpuTests\TutorialShorelineGpuTests.exe RTX Build/wet 12 surface-only
```

**Transfer:** somebody writes `old * 0.99` instead. What happens to the beach when the frame rate
falls from 60 to 10?

<details>
<summary>Hint 1: two cases</summary>

Is there water in the cell or not? One of the two cases does not need `old` at all.

</details>

<details>
<summary>Hint 2: two short frames, one long one</summary>

If 0.9 is left after 10 ms, then 0.9 · 0.9 is left after 20 ms. Which function makes a product
out of a sum?

</details>

<details>
<summary>Hint 3: 25 seconds</summary>

exp(−x) is 1 for x = 0, and 1/e for x = 1. So what must x be after t seconds?

</details>

<details>
<summary>Worked solution: one line</summary>

```glsl
float old=surface.resetHistory != 0u ? 0.0 : imageLoad(wetHistory,p).r;
// World-space inundation, not distance from the sea-level contour.
float wet=displayedState(i).x > 0.0001 ? 1.0 : old*exp(-surface.dt/25.0);
imageStore(wetHistory,p,vec4(wet));
```

exp(−s) · exp(−t) is exp(−(s + t)). So it does not matter how the time is cut into frames.

**The transfer.** At 60 frames a second 55 % are left after one second, because 0.99⁶⁰ = 0.55. At
10 frames it is 90 %. The slower the computer, the longer the beach stays wet.

</details>

### Where the square ends

Wet sand is darker. The shader of the ground multiplies its colour by 1 − 0.45 · wet.

**Work it out:** the square ends out at sea, and only inside it a cell has that number. The sea
floor there has been under water from the start. What do you see through clear water, if the
shader stops there?

<details>
<summary>Check your answer</summary>

A dark square with a sharp edge, on a light sea floor.

So outside the square, the ground asks the FFT whether the sea stands over it right now. That is
no memory. Out at sea it does not matter, because nothing falls dry there. On the beach beside
the square you can see it: when a wave has gone, the sand is light again at once.

</details>

<details>
<summary>Where the numbers are kept, and how many images that makes</summary>

The number lies in an image of its own, with one texel for each cell. A second image has one
texel for each corner, with the level, the depth, the speed and the wetness of the water around
it. That is what the water and the ground read. Both are filled once before the first frame,
because what is in a new image is undefined.

The images of the coast are bindings 4 to 8 of the island's set: the ground's corners, this
second image, and the three cascades of the sea. With them, the fragment shader of the ground
can see 13 images, and Vulkan counts those, read or not. It promises 16, and later chapters need
more than that.

</details>

## 6. See The Bed Through The Water

At the beach you see the sand under the water. Farther out the water gets darker and loses its
red, because on every metre of its way light loses a share, and red loses the most
(Chapter 28, section 2). But how does the water know what is under it? It reads the picture that
is there so far: the colour of every pixel, and its depth. And that is not so easy.

<a id="ch43-opaque-water-inputs"></a>

### Attempt CH43-opaque-water-inputs: look through, without looking at yourself

The water is drawn into the same two images that it wants to read. That is not allowed: while a
pass writes an image, no shader of it can rely on what it reads there. What has to happen
between the last blade of grass and the first drop of water? Write down the steps in their
order, first for one sample in every pixel, and then for four. You know:

- With four samples, everything is drawn into large images. At the end of the pass, the small
  ones are made out of them. The large ones are normally thrown away then (`DONT_CARE`).
- In this demo near is large: 1 is right in front of the camera, and 0 is far away.
- Where something stands in front of the sea, such as the lighthouse, the pixels along its edge
  have some samples of it and some of the sea floor behind it.
- The water gets one depth for each pixel. If that lies in front of the water, it shows only its
  own colour there, and nothing through it.

**Acceptance:** ask your list four things. Is any image read while it is being written? Is
everything that was drawn before still there afterwards, in all four samples? Does the
lighthouse still hide the water behind it? And which depth does the water get for a pixel that
the lighthouse shares with the sea floor?

**Transfer:** if near were small, as in Chapter 10, would you need `MIN` or `MAX`? The program
also has a test for things that are hidden behind others, and that one wants the *farthest*
sample of every pixel. Can the two share one small depth image?

<details>
<summary>Hint 1: one pass or two</summary>

You can end a pass, and begin a new one on the same images. What must the new one do with what
is in them, instead of clearing it?

</details>

<details>
<summary>Hint 2: an image that nobody writes</summary>

What the water reads has to lie in an image into which nobody draws at that moment. How does it
get there?

</details>

<details>
<summary>Hint 3: one depth for four samples</summary>

You may see through the water in a pixel only if *nothing* in that pixel stands in front of the
water. Which of the four samples tells you?

</details>

<details>
<summary>Worked solution: two passes, and two copies between them</summary>

1. End the pass. With four samples, keep the large images: `STORE` instead of `DONT_CARE`.
2. Copy the colour into an image of your own. (With four samples, that is the small one, which
   the end of the pass has just made.) With one sample, copy the depth in the same way. With four,
   make a small depth image of your own out of the large one, with `MAX`. Near is large, so that
   is the nearest sample.
3. Turn your two images into something that a shader can read, and the others back into something
   that can be drawn into.
4. Begin a pass again, with `LOAD`, and draw the water.

```cpp
m_coastal.DrawOpaque(commandBuffer,frame.frameIndex);
if (waterPass)
{
    endScenePass(commandBuffer);
    if (auto result=m_coastal.RecordOpaqueInputs(commandBuffer,frame.targets); !result) { return result; }
    beginScenePass(commandBuffer,frame.targets,nullptr,DepthConvention::Reversed,{.loadAttachments=true});
}
m_coastal.DrawWater(commandBuffer,frame.frameIndex);
```

The nearest sample is the safe one. If there is a piece of the lighthouse in the pixel, the water
gets its depth, sees that something stands in front, and shows only its own colour there. With the
farthest it would take a colour that is partly the lighthouse's for that of the sea floor.

**The transfer.** `MIN`, because then the nearest is the smallest. And no: one of the two wants
the nearest sample, and the other the farthest. So this program makes two small depth images,
one with `MIN` for the test and one with `MAX` for the water.

</details>

### Checkpoint 9: what each pixel decides

The water's shader can show what it decides. Open `Shaders/Sea/SeaCoast.frag.glsl`, and below
`#define SEA_LOCAL_SURFACE 1` add this line:

```glsl
#define PF_SHORELINE_CONTACT_DIAGNOSTIC 1
```

Build, start as in checkpoint 7 without the last flag, and press **Hide tools** at the top. Now
you see the lighthouse, at the top of the picture and a little to the left. Fly there, and stop
where the sea is behind it. Where the water is green, you may see through it. Where it is red,
something stands in front of it. (Blue would be: nothing is behind it.) **Where is it red? And
what changes with `--msaa 1`?**

<details>
<summary>Check your answers</summary>

It is red along the edges of the lighthouse, and of everything else that stands in front of the
sea: a thin line, in the pixels that have both in them.

With one sample there are no such pixels, and so there is no red. A pixel has only one depth
then. It is the lighthouse's, and no water is drawn there at all, or it is not.

</details>

<details>
<summary>What else the water does here, and what the copies cost</summary>

- **It bends the view.** Light changes its direction at the surface. So the shader looks at the
  picture a little beside the pixel. If it finds sky there, or something above the water, or the
  edge of the screen, it takes the straight way instead.
- **It allows for a small error.** The nearest of the four samples need not lie in the middle of
  the pixel. So the water also takes a depth that is nearer than its own by a hair:
  `fwidth(gl_FragCoord.z)` and four steps of a float. Without that there are dark lines where the
  water ends.
- **It reflects** the sun by Chapter 15's GGX and the sky by Chapter 24's blurred images, and no
  longer with the glint of Chapter 29.
- **The copies** have 8 bytes of colour and 4 bytes of depth for every pixel, in every frame. At
  1920 × 1080 that is 23.7 MiB (`Opaque water inputs` in **Coastal systems**). With one sample
  one could do without the second: draw the water without writing depth, and read the depth image
  itself (`DEPTH_READ_ONLY_OPTIMAL`).

</details>

## Before You Go On

**Is everything back?** `git status` names every file that is still changed. Build once more.

**Five minutes of water.** With `--fixed-dt 0.1` every frame counts as a tenth of a second:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view "Coast shore" --sky sun --msaa 4 --fixed-dt 0.1 --frames 3001
```

The program closes by itself, and the console says `Shoreline clock: ticks=18000,
physical=300.000000`. If the water had stopped on the way, there would be a line
`Shoreline stopped at` before it.

**Both tests,** whole:

```powershell
.\Build\Artifacts\Release\TutorialShorelineTests\TutorialShorelineTests.exe
.\Build\Artifacts\Release\TutorialShorelineGpuTests\TutorialShorelineGpuTests.exe RTX
```

<details>
<summary>What this water cannot do</summary>

- Its waves get steeper, but they do not break, and there is no foam or spray on the beach. That
  is planned for Chapter 44, which is not written.
- It is only this one square, and only its long waves are real. (A try at short ones is still in
  the code, switched off: `FLOW_DISPERSION`. The `solve` behind `Unaccounted` belongs to it.)
- The sand does not drink. A hollow that is full stays full.
- Where water flows past other water, HLL slows it down more than it should.
- If you change MSAA while the program runs, the whole demo is set up anew, and the water begins
  at rest again.

</details>

## Sources

- Clawpack: [shallow water](https://www.clawpack.org/riemann_book/html/Shallow_water.html), with
  `out` and `in`; [the mixture of section 0](https://www.clawpack.org/riemann_book/html/Shallow_water_approximate.html);
  [Manning's formula](https://www.clawpack.org/list/manning.html)
- Audusse and others: [the step that pushes back](https://perso.math.u-pem.fr/bouchut.francois/publications/hydroproj_published.pdf)
- Sekora and Colella: [slopes that keep the crests](https://arxiv.org/abs/0903.4200v2)
- Toro, *Riemann Solvers and Numerical Methods for Fluid Dynamics*: a book on sections 0 to 2

Next: [46 — Capturing Grass Clumps](46-Capturing-Grass-Clumps.md)
