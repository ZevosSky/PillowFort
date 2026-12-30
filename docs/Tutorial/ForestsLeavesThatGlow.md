# 40 — Forests to the Horizon, page 3: leaves that glow

> **The finished program.** You type this chapter into it, as it was on the day before. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Chapter 40's pages:** [1. Forests to the horizon](40-Forests-To-The-Horizon.md) · [2. Five kinds of trees](ForestsFiveKindsOfTrees.md) · **3.
Leaves that glow** · [4. The sky through a crown](ForestsTheSkyThroughACrown.md).

Hold a leaf against the sun, and it glows. In Chapter 27 the grass has learned that. The
trees have not. Against the sun they stand there as if somebody had cut them out of dark
cardboard.

On this page you teach it to them. The first try is a line that you know already. After it
comes a question for which nobody has a good answer: which leaves of a tree does the sun
reach?

### Checkpoint route

| Checkpoint | What you write | What you look at |
| --- | --- | --- |
| 13, in section 10 | Nothing yet | The edge of a wood, against the sun |
| 14, end of section 11 | The grass's line, for the leaves | The same place, and then without shadows |
| 15, end of section 12 | A function for one leaf | The same place, and an oak from its sunny side |
| 16, end of section 13 | A color | A wall of leaves, from both sides |
| 17, in section 14 | Nothing | An oak, and what stands round it |
| 18, end of section 14 | A number for each kind of tree | The same, and a bush from nearby |
| 19, end of section 15 | Two functions for a whole tree | Pines in the mountains |
| 20, in section 16 | Nothing | The box, on and off |

**Form:** typed into the finished program, as page 2 is. Every line that changes is printed.
One CPU test is supplied. Where it says "in our model", a number comes from a small program
of ours that draws these trees on the CPU.

**Before you start.** Go on in the folder in which you typed page 2. (Have you switched back
to `reference-main` there? Then `git switch my-trees` first, and run
`.\GenerateProjects.bat --tutorial-tests` again.) You have not typed page 2? The finished
program has this page in it already, so go back to the day before it. Commit first what you
have changed in your `reference-main` folder. Then, in this folder:
`git switch -c my-leaves 7672eab`, and
`.\GenerateProjects.bat --tutorial-tests`. That program has page 2 in it. If you have no
picture out of [page 2, section 4](ForestsFiveKindsOfTrees.md#4-a-birch-in-every-oaks-place), take one now, for the exit check.

In both cases leave the box **More kinds of trees** empty at first. When you are done, commit
your work, and `git switch reference-main` brings you back. Read on here and not in that
folder: the guide in it is of that day, too.

**GPU idea:** a fragment shader can ask how much a number changes from its pixel to the next
one. That tells it how a flat thing stands, although nobody has passed that on.

**Math:** on which side of a plane something lies (section 12), how much light is left after
a way through leaves (section 14), and a mean over all directions (section 15).

**ROADMAP:** step 21+ — the leaves of the `Horizon` demo let the sun through.

**Prerequisites:**

- Page 1, [section 1](40-Forests-To-The-Horizon.md#1-a-picture-that-is-still-a-surface): the eight numbers in each texel of a far tree. Page 2, [section
  5](ForestsFiveKindsOfTrees.md#5-one-table): the table `TREE_SPECIES`.
- [Chapter 39, section 2](39-Plants.md#2-leaves-are-cards): cards, and the normal of the crown. [Section 4](39-Plants.md#4-far-trees-cast-their-stand-ins): who throws
  a tree's shadow.
- [Chapter 27, section 7](27-Grass-Look.md#7-light-through-the-blade-highlights-and-darker-roots): light through a blade.
- [Chapter 17, section 9](17-Shadows.md#9-shadow-acne-peter-panning-and-bias): why a place is moved a little before the shadow map is asked.
- [Chapter 36's section 11](TerrainAnIsland.md#11-haze-and-the-skirt): the law of the haze. [Chapter 8, section 8](08-Resources-And-Descriptors.md#8-one-layout-two-languages): one file for C++ and GLSL.

<details>
<summary>Where the code goes: every file that this page changes</summary>

| File | What happens there |
| --- | --- |
| `Shaders/Horizon/LeafFragment.glsl` | Sections 11 to 14: the light of a leaf close by |
| **New:** `Shaders/Horizon/LeafLight.h` | Section 12: one leaf. Section 13: a color. Section 15: all leaves of a tree at once |
| `Shaders/Horizon/HorizonTypes.h` | Sections 11 and 14: two bits |
| `HorizonDemo.h`, `HorizonDemo.cpp` | Section 11: the box. Section 14: each plant hands on its number. Section 15: the box reaches the far trees |
| `TreeSpecies.h` | Section 14: page 2's table gets a column |
| `Impostors.h`, `Impostors.cpp`, `Impostor.vert.glsl`, `Impostor.frag.glsl` | Section 15: the far trees |
| `premake5.lua`, `Tests/TutorialHarness/LeafLightTests.cpp` | Section 12: the supplied test. Sections 14 and 15 raise its stage |

The C++ files are in `Source/PillowFort/Demos/Horizon/`.

</details>

---

## 10. Against the sun

Build the program in Release, and start it in PowerShell, in its folder:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view "Wind edge" --sky sun --msaa 4
```

The sun of this island never moves. It stands 35° high. Here it is in front of you, a little
to the left and just above the picture. So you look at the shady side of everything.

### Checkpoint 13: the edge of the wood

Look at the grass first, then at the large oak in the middle, and then at the tops of the bushes.

1. Take a leaf in the middle of the oak's crown. **Which of its two sides does the sun hit?
   Which one do you see? And what does the shader add up for it?**
2. A few tufts are light all the same, at the top of the crowns and on top of the bushes.
   **Why these? Is it the right light for them?**

<details>
<summary>Check your answers</summary>

1. The sun hits the side that you do not see. The leaf's normal is that of the crown. On
   your side of the tree it points toward you, and so away from the sun. The cosine in
   `lightAt` is below 0, and all that is left is the light of the sky.

   A blade of grass gets something more: what comes through it. For leaves nobody has written that.

2. At the top the normal of the crown points upward, and the sun stands high enough for it.
   So the shader gives these leaves the sun. But that is the light which a leaf throws back
   on its *sunny* side. You stand below it, on the other side. So it is not their light.

</details>

---

## 11. The line from the grass

In Chapter 27 you had the same trouble, and you wrote `through` against it. It asks two
things. How straight does the sun shine on the side that you do not see? And how straight do
you look into the sun? The rest is the color, the sunlight and the shadow.

So do that for the leaves, too. First they get a mark, and you get a box. In
`HorizonTypes.h` these two lines come in place of the one with `FLAT_BUMPS`:

```c
#define FLAT_BUMPS   128u    /* Chapter 15 section 19: this bark has a normal map */
#define FLAT_GLOW    256u    /* Chapter 40 section 11: this leaf lets light through */
```

In `HorizonDemo.h`, in `PlantSettings`, below `barkBumps`:

```cpp
    bool         glow            = true;    // Chapter 40 section 11: light through leaves
```

In `HorizonDemo.cpp`, in `DrawPlantControls`, below the box "Bark bumps":

```cpp
    pf::debug_panels::checkbox("Light through leaves", &m_plantSettings.glow);   // Chapter 40 section 11
```

and in `BindLeafRun`, below the line that sets `FLAT_BUMPS`:

```cpp
    // Chapter 40 section 11: leaves let light through, petals do not.
    if (m_plantSettings.glow && (m_materialFlags[material] & (FLAT_LEAF | FLAT_PETALS)) == FLAT_LEAF) { flags |= FLAT_GLOW; }
```

(The head of a flower has the mark `FLAT_LEAF` as well. Section 13 says why it is left out here.)

**Write the rest:** the grass's line, for a leaf with this mark. It stands in `main` of
`LeafFragment.glsl`, above the line that begins with `color = hazed(`. In place of the
blade's normal take `N`. A leaf has no slider for its translucency and no `occlusion`, and
`frame.sunColor` is divided by π already. So leave all that out.

<details>
<summary>Check your lines</summary>

```glsl
    if ((draw.flags & FLAT_GLOW) != 0u)   // for now: the grass's line (Chapter 27 section 7), with N
    {
        vec3  toSun   = -frame.sunDirection.xyz;
        float through = max(dot(-N, toSun), 0.0) * (0.25 + 0.75 * pow(max(dot(-toEye / range, toSun), 0.0), 4.0));
        color += albedo * frame.sunColor.rgb * (through * sunShadow(worldPosition, N, viewDepth));
    }
```

</details>

### Checkpoint 14: on, off, on

Build, and look at the large oak. Open **Plants** under **Scene**, untick **Light through
leaves**, and tick it again. **What does it do?**

<details>
<summary>What you see</summary>

Next to nothing. Some tufts at the rim of the crown get a little lighter. (In our model 5 of
100 leaf pixels gain more than 10 of 255.)

</details>

If you have seen nothing at all: your lines are right. Something else is going on, and here
is a clue. Choose **Render** in the sidebar, open **Shadows**, and untick **Enabled**. All
shadows are gone, and now the box does a lot. **Where in the crown is the light? Would you
look for it there?**

<details>
<summary>What you see</summary>

It lies in the middle of the crown, as a pale patch, right where the crown is thickest.
There most leaves stand between you and the sun. So it is where you should see the least of
it.

![An oak against the sun, twice, both times without any shadows. On the left the middle of its crown is dark. On the right a pale green patch lies over it.](images/40-light-in-the-wrong-place.png)

*Left without the box, right with it, and both without shadows. (Drawn with a small program
on the CPU.)*

</details>

Tick **Enabled** again.

**Work it out:** one leaf hangs on the far side of the crown, in the sun. Another one hangs
on your side. What does each of them get from your lines?

| | `dot(-N, toSun)` | `sunShadow` | Together |
| --- | --- | --- | --- |
| The leaf on the far side | | | |
| The leaf on your side | | | |

**One number always spoils the other. Is one of the two wrong?**

<details>
<summary>Check your answers</summary>

| | `dot(-N, toSun)` | `sunShadow` | Together |
| --- | --- | --- | --- |
| The leaf on the far side | below 0, so 0 | 1 | 0 |
| The leaf on your side | up to 1 | 0, because a whole crown stands before it | 0 |

No. `N` is the normal of the *crown*. It says where in the crown a leaf hangs. And where it
says "the sun is behind me", the crown lies in between. (In our model, of the leaves that
you see there: where it clearly says so, 8 in 100 are in the sun. Where it clearly says "the
sun is in front of me", it is 57.)

But you wanted to know something else: on which of *its own* two sides the sun stands. A
blade of grass has a normal of its own. That is why the line works there.

</details>

Take these lines out of `main` again. The mark and the box stay.

---

## 12. Two sides of a leaf

> **Jump:** a leaf has two normals. The crown's says where it hangs. The card's says how it
> stands. The second one was thrown away when the tree was made: no vertex has it.

A card is flat. So the shader can find out by itself how it stands. `worldPosition` is a
point on the card. `dFdx(worldPosition)` is the way from there to the point that the next
pixel shows, and `dFdy(worldPosition)` the way to the one below it. (Chapter 38 has used
them to choose a mip level, in [section 6](GroundMaterialsCloseUp.md#6-tiling-in-metres-derivatives-before-branches-and-a-tint), and Chapter 15 for the bumps of the bark, in
[section 19](MaterialsTheHeightsInAPicture.md#19-the-islands-trees).)

**Work it out:** both ways lie in the card. **How do you get a direction out of them that is
at a right angle to it? And on which side of the card does it point?**

<details>
<summary>Check your answer</summary>

With their cross product. It is one of two directions, the card's normal or the opposite one.

(In a window whose *y* runs down it always points away from you, however the card stands.
But what you build on it should not need that. In another window it is the other way round.)

</details>

<a id="ch40-behind-a-leaf"></a>

### Attempt CH40-behind-a-leaf: the sun on the far side

A test will ask your function, too. So it goes into a file for both languages,
`Shaders/Horizon/LeafLight.h`:

```c
///========================================================
/// @author Gary Yang
/// @brief  Light that comes through leaves (Chapter 40, page 3): one text for GLSL and C++
/// @copyright (C) Gary 2026
///========================================================
#ifndef PF_LEAF_LIGHT_H
#define PF_LEAF_LIGHT_H

#ifdef __cplusplus
    #include <cmath>
    #include <glm/glm.hpp>
    namespace pf::demos::horizon {
    using glm::vec3;
    using glm::dot;
    using glm::max;
    using std::abs;
    using std::pow;
    #define PF_LEAF_FUNCTION inline
#else
    #define PF_LEAF_FUNCTION
#endif

/* Your function goes here. */

#ifdef __cplusplus
    }
#endif

#endif
```

(`max` and `pow` wait for section 15.) In the middle of it write this:

```c
PF_LEAF_FUNCTION float sunFromBehind(vec3 card, vec3 toEye, vec3 toSun);
```

- `card` is at a right angle to the leaf, and 1 long. It may point to either side.
- `toEye` and `toSun` lead from the leaf to your eye and to the sun. `toEye` is not 1 long.
- You give back how straight the sun stands on the side that you do *not* see. That is 1 if
  it shines straight at it, less if it comes in at an angle, and 0 if it shines along the
  leaf. If it stands on *your* side, you give back 0.

**Acceptance:** on paper first. You look straight at a leaf, so `card` and `toEye` are both
(0, 0, 1). What comes out for a sun at (0, 0, −1), at (0, 0, 1) and at (0, 0.8, −0.6)? And
what if `card` is (0, 0, −1)? After that, the test below.

**Transfer:** a gust turns the leaf. What do you have to change, in this function or in the
shader, so that its light turns with it?

<details>
<summary>Hint 1: two questions</summary>

On which side of the leaf is your eye? And on which side is the sun? A dot product answers
such a question with its sign.

</details>

<details>
<summary>Hint 2: two signs</summary>

When is the product of two numbers below 0?

</details>

<details>
<summary>Hint 3: how straight</summary>

The dot product of `card` and `toSun` knows that already. Only its sign is of no use any more.

</details>

<details>
<summary>Worked solution: <code>sunFromBehind</code></summary>

In place of the line in the middle:

```c
/* Section 12: how straight the sun stands on the side of a leaf that you do not see, 0 to 1; and 0 if it stands on yours.
   `card` is at right angles to the leaf, and may point to either side. */
PF_LEAF_FUNCTION float sunFromBehind(vec3 card, vec3 toEye, vec3 toSun)
{
    float sun = dot(card, toSun);
    return sun * dot(card, toEye) < 0.0f ? abs(sun) : 0.0f;
}
```

On paper it is 1, 0 and 0.6, and the same three for the other `card`. Both signs change with
it, and so their product does not.

The grass's second question is gone: how straight do you look into the sun? What comes
through a leaf goes into all directions alike (Habel, in the sources below).

**The transfer.** Nothing. The wind has moved `worldPosition` already, in the vertex shader
(Chapter 56). So the shader finds the card as the gust has turned it, and the crown will
twinkle in the wind.

</details>

### The test

It has a stage for each of the sections 12, 14 and 15. Fetch it:

```powershell
git restore --source reference-main -- Tests/TutorialHarness/LeafLightTests.cpp
```

It comes at its last stage. Near its top, change this line:

```cpp
#define PF_TEST_STAGE 1   // raised in sections 12, 14 and 15 of Chapter 40
```

Its project goes into `premake5.lua`, below `TutorialImpostorTests`:

```lua
    project "TutorialLeafLightTests"   -- Chapter 40, page 3: light through leaves, on the CPU, one stage per section
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/LeafLightTests.cpp" }
        links { "PillowFortEngine", "GLFW", "ImGui", "TinyUSDZ" }
```

This builds and runs it. You will need it again:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Release /p:Platform=x64 /t:TutorialLeafLightTests
if ($LASTEXITCODE -ne 0) { throw 'The test build failed.' }
& .\Build\Artifacts\Release\TutorialLeafLightTests\TutorialLeafLightTests.exe
```

```text
PASS: light through leaves, stage 1 (11 checks)
```

### Whom do you ask about the shadow?

`through` is now the light that *would* come through. Whether the sun reaches the leaf at
all, `sunShadow` has to say. It wants a normal as well, and moves the place a little along
it, so that a surface does not lie in its own shadow. The comment above it asks for a normal
"facing the side being shaded". That is the card's, turned toward you.

**Work it out:** a leaf stands straight in the sun, and you stand on its dark side. The
large oak lies in the second shadow map, where a texel is 3.3 cm wide. By that much the
place is moved, if the normal points away from the sun. **Where does it land, and what will
the map say? Which direction would you hand over in its place?**

<details>
<summary>Check your answer</summary>

It lands 3.3 cm behind the leaf, seen from the sun. So now the leaf itself stands between
this place and the sun, and the map says "in shadow". (In our model a leaf that stands
straight in the sun loses nearly all of its light like that, and one that is turned by 22°
half of it. In the crown of this oak nearly a third of the light is gone, and nobody would
find that by eye.)

Hand over the way to the sun. Then the place is not moved at all, because how far it goes
depends on the angle between the two.

![A leaf from its edge, twice. The sun stands at the upper right, the eye at the lower left. On the left the place that asks the shadow map has been moved toward the eye. It lies behind the leaf, in its shadow. On the right it has stayed on the leaf, and the sunlight reaches it.](images/whom-a-leaf-asks.svg)

</details>

**And the near side of such a leaf, how much of the sun does it get?**

<details>
<summary>Check your answer</summary>

Nothing. The sun cannot shine on both sides at once. So the light that `lightAt` gives it
has to go. Those were the tufts of Checkpoint 13.

</details>

At the top of `LeafFragment.glsl`, below `#include "FilteredCoverage.h"`:

```glsl
#include "LeafLight.h"       // Chapter 40 section 12: sunFromBehind
```

and in `main`, in place of the three lines from `vec3  color     = albedo * lightAt(` to
`float range`:

```glsl
    vec3  toEye     = frame.cameraPosition.xyz - worldPosition;
    float range     = length(toEye);

    // Chapter 40 section 12: a leaf whose far side is lit lets light through, and then its front gets none. The plane of its card
    // comes out of the step from one pixel to the next. The shadow is asked for once, on the side where the sun stands.
    vec3  toSun   = -frame.sunDirection.xyz;
    vec3  card    = normalize(cross(dFdx(worldPosition), dFdy(worldPosition)));
    float through = (draw.flags & FLAT_GLOW) != 0u ? sunFromBehind(card, toEye, toSun) : 0.0;
    bool  behind  = through > 0.0;
    float sunny   = sunShadow(worldPosition, behind ? toSun : N, viewDepth);
    vec3  color   = albedo * lightAt(lit, behind ? 0.0 : sunny, worldPosition);
    color += albedo * frame.sunColor.rgb * atmosphereSunTransmission(worldPosition) * (through * sunny);
```

(`atmosphereSunTransmission` is what the air leaves of the sunlight, from Chapter 51.
`lightAt` multiplies by it, too.)

**`sunShadow` stands here once, and not in an `if` with one call for each side. Why?**

<details>
<summary>Check your answer</summary>

Each call reads the map at nine places, so one is cheaper than two. An `if` would not save
the second one. The graphics card works on pixels in groups. Where some of a group need the
one side and some the other, it goes through both. In a crown nearly every group is such a
mixture.

(And a `texture` inside such an `if` is against the rules: [Chapter 38's section 6](GroundMaterialsCloseUp.md#6-tiling-in-metres-derivatives-before-branches-and-a-tint).) So
first choose the direction, and then ask.

</details>

### Checkpoint 15: leaf by leaf

**Predict:** where in its crown will the light be now?

Build, and look at **Wind edge**, with the box and without. Look at the tops of the bushes,
too. We come back to them in section 14. Then choose **Oak at 10 m** in the list
**Viewpoint**, under **Scene**, **Objects**. There the sun stands behind you, but you look
up steeply, so it is nearly beside you.

<details>
<summary>What you see</summary>

At **Wind edge** single tufts shine at the rim of the crowns and round the gaps, and dark
ones hang beside them. In the middle nothing changes. No sun gets there. The tufts at the
top have lost the light that was not theirs.

At the second place little has changed. The top of the crown is a little darker, by about an
eighth. For some leaves turn their shady side to you here as well, and they have lost the light
of their front. And under the branches some of them shine that were dark before.

</details>

---

## 13. What color is this light?

Until now the light that comes through has the color of what the leaf throws back. Is that
right? Here is an oak leaf in summer. Of 100 parts of light that fall on it, this many

| | red | green | blue |
| --- | --- | --- | --- |
| come back | 7.1 | 11.4 | 3.7 |
| go through | 6.5 | 10.9 | 0 |

**Work it out:** the shader knows what comes back, `albedo`. By what do you multiply it to
get what goes through? What color does the light have then? And something is odd in the last
column: no blue gets through the leaf. Where do the 3.7 parts come from that come back?

<details>
<summary>Check your answers</summary>

By 0.92, 0.96 and 0. We take 0.9, 0.95 and 0. Red and green are nearly as strong as on the
front, and the blue is gone. A green without its blue is a yellow-green.

A leaf lives on blue light, among others, and keeps all of it that gets in. The 3.7 parts
have never been inside. They are the shine of its skin.

</details>

In `LeafLight.h`, below `sunFromBehind`:

```c
/* Section 13: what comes through a leaf, for each part of the light that it throws back; in red, green and blue. */
#define LEAF_THROUGH vec3(0.9f, 0.95f, 0.0f)
```

In `LeafFragment.glsl`, in place of the line that begins with
`color += albedo * frame.sunColor.rgb`:

```glsl
    color += albedo * LEAF_THROUGH * frame.sunColor.rgb * atmosphereSunTransmission(worldPosition) * (through * sunny);
```

**What about petals?** A white petal of our flower throws back 60 of 100 parts. How many
would your line let through? And how many are that together?

<details>
<summary>Check your answer</summary>

57 in green, so 117 together. That is more light than falls on it. For this reason section
11 left the flower heads out. (A real petal lets light through as well. But it needs numbers
of its own.)

</details>

### Checkpoint 16: a wall of leaves

Build, and look at **Wind edge**. Then go to the walls of leaves from [Chapter 39's section
6](PlantsLeavesAtADistance.md#6-leaves-that-thin-out): in **Plants** tick **Show leaf plates**, and press **Look at them**. The sun stands
behind you. Fly past the walls on the left, the nearest ones, and turn round. **What is the
difference between the two sides of such a wall?**

<details>
<summary>What you see</summary>

Both are equally light. The one from which you came is a grayish green. This one is
yellower. It has as much red and green, and much less blue.

</details>

Untick **Show leaf plates** again.

---

## 14. How much sun gets into a crown

### Checkpoint 17: round the oak

Choose **Lone tree** in the list **Viewpoint**. The oak before you is right. But look at the
wood on the left, by the sea. And look at the bushes round you.

**What is wrong with them? And what do the two have in common, that wood and a bush?**

<details>
<summary>Check your answer</summary>

They shine as if there were a lamp inside. *Every* leaf whose back is lit lets light
through, in the middle of the crown as well.

What they have in common: no shadow map knows their leaves.

| Who | Who throws the shadow of its leaves |
| --- | --- |
| A tree up to 66 m away | The leaves themselves |
| A tree from there to 250 m | The smooth stand-in of [Chapter 39, section 4](39-Plants.md#4-far-trees-cast-their-stand-ins) |
| A tree farther away than 250 m | Nobody |
| A bush, a fern, a flower, everywhere | Nobody |

Where there is nobody, `sunShadow` says 1: lit.

</details>

No shadow map will ever know these leaves. So here you cannot ask "does the sun reach *this*
leaf?" But you can ask something else, once for each kind of plant: **what part of its
leaves does the sun reach?**

<a id="ch40-how-many-leaves"></a>

### Attempt CH40-how-many-leaves: a number for each crown

Think of a crown as a ball in which leaves hang everywhere, each turned some way by chance.
This is what is in the files of the plants (their second level):

| | Leaves, one side of each | The crown | From its middle to its edge |
| --- | --- | --- | --- |
| Oak | 192 m² | 411 m³ | 4.61 m |
| Pine | 107 m² | 483 m³ | 4.87 m |
| Birch | 81.6 m² | 209 m³ | 3.68 m |
| Beech | 545 m² | 641 m³ | 5.35 m |
| Scots pine | 261 m² | 284 m³ | 4.08 m |
| Bush | 5.17 m² | 2.07 m³ | 0.79 m |

Find a number for each of them: the part of its leaves that the sun reaches.

**Acceptance:** six numbers from 0 to 1. A crown without any leaves would get 1, and more
leaves in the same crown make the number smaller. After that a test counts the leaves in the
real plants.

**Transfer:** each tree on the island is 0.8 to 1.2 times as large as its file says, with
everything on it. Does each one need a number of its own, then?

<details>
<summary>Hint 1: you know the law</summary>

It is that of the haze ([Chapter 36's section 11](TerrainAnIsland.md#11-haze-and-the-skirt)). There each metre of air took the same
*part* of the light that was left. Here each metre of leaves does it. After *s* metres
e<sup>−*k·s*</sup> of the light is left.

</details>

<details>
<summary>Hint 2: what is <i>k</i>?</summary>

It says how much shade there is in a cubic metre of crown, in square metres. How many square
metres of leaves are in a cubic metre? And how much shade does a leaf throw? If the sun
stands straight over it, as much as it is large. If the sun meets its edge, none. On average
over all directions it is half its area.

</details>

<details>
<summary>Hint 3: which <i>s</i>?</summary>

Take one leaf for all of them: the one in the middle.

</details>

<details>
<summary>Worked solution: half a leaf, and a way out</summary>

For the oak: *k* = ½ · 192 / 411 = 0.234 for each metre. The way is 4.61 m. So e<sup>−0.234
· 4.61</sup> = **0.34**. Of 100 rays of the sun, 34 get as far as the leaf in the middle. We
take that for the whole crown: the sun reaches a third of its leaves.

The middle is a choice. You took ¾ of the way, or a mean over all leaves? That is as good a
guess. The test will tell.

The others in the same way: pine 0.58, birch 0.49, beech 0.10, Scots pine 0.15, bush 0.37.

**The transfer.** No. Make a tree *f* times as large. Its leaves have *f*² times the area,
and its crown *f*³ times the space, so *k* is *f* times smaller. But the way out is *f*
times longer. In *k·s* it cancels.

</details>

The trees' numbers belong into page 2's table. In `TreeSpecies.h`, in the `struct`, below `plain`:

```cpp
    float       sunlit;  // section 14: what part of its leaves the sun reaches
```

and then in the five rows:

```cpp
    TreeSpecies{ "OakTree", "Broadleaf", 0.34f },   // the first two stand in the order of TreeInCell's two kinds
    TreeSpecies{ "PineTree", "Pine", 0.58f },
    TreeSpecies{ "BirchTree", "Broadleaf", 0.49f },
    TreeSpecies{ "BeechTree", "Broadleaf", 0.10f, true },
    TreeSpecies{ "ScotsPine", "Pine", 0.15f },
```

Below the `static_assert`, with a blank line between them:

```cpp
// Section 14: a bush is no tree and has no row, but its leaves shade each other, too.
inline constexpr float BUSH_SUNLIT = 0.37f;
```

Now let the test count. It turns each of these plants four times and looks at it from the
shady side, along 3,600 lines of sight. Of the leaves that have the sun behind them, how
many does it reach? Raise its stage, and build and run it as in section 12. (It takes a few
seconds.)

```cpp
#define PF_TEST_STAGE 2   // raised in sections 12, 14 and 15 of Chapter 40
```

Two lines begin with `FAIL:`. **For which trees? Is it too much sun, or too little? And what
did our sum take for granted that is not so with these two?**

<details>
<summary>Check your answer</summary>

```text
FAIL: BeechTree: the program takes 0.10, counted are 0.30
FAIL: ScotsPine: the program takes 0.15, counted are 0.27
```

They are the two with the densest crowns, and they get far too little. We took one leaf for
all of them, the one in the middle. But at the top and at the rim some leaves have hardly
any way to go. In a dense crown the middle gets next to nothing, and those few get most of
the light. (In the beech, the fifth of the leaves with the shortest ways gets half of it. In
the thin crown of the pine it gets a quarter.)

(With the other plants the sum and the count are less than a third apart. Nobody sees that.)

</details>

So these two take what was counted, in place of their rows:

```cpp
    TreeSpecies{ "BeechTree", "Broadleaf", 0.30f, true },   // counted: in so dense a crown the few at the rim get most of the sun
    TreeSpecies{ "ScotsPine", "Pine", 0.27f },              // counted
```

Build and run the test again. Its last line is now `PASS: light through leaves, stage 2 (25
checks)`.

### The number gets to the leaf

A leaf's material brings it along. `baseColor` in `FlatDraw` has a fourth number that nobody
uses. In `HorizonTypes.h`, in place of its line:

```c
    vec4 baseColor;   /*  0  linear rgb; alpha: what part of a plant's leaves the sun reaches (Chapter 40 section 14) */
```

And the shader has to know who throws a shadow at all. A mark for that, below `FLAT_GLOW`:

```c
#define FLAT_CASTS   512u    /* Chapter 40 section 14: this plant throws a shadow, so a shadow map knows its leaves. Bits 10 to 31 are free */
```

In `HorizonDemo.h`, in `LeafMaterial`, below `bumps`:

```cpp
        float                    sunlit = 1.0f;    // Chapter 40 section 14: what part of its leaves the sun reaches; a fern has no crown
```

In `HorizonDemo.cpp`, in `DescribeMaterial`, below the line that begins with `leaf.cutout =`:

```cpp
    // Chapter 40 section 14: what part of its leaves the sun reaches.
    for (const TreeSpecies& tree : TREE_SPECIES)
    {
        if (source.name == std::string(tree.plant) + "Leaf") { leaf.sunlit = tree.sunlit; }
    }
    if (source.name == "BushLeaf") { leaf.sunlit = BUSH_SUNLIT; }
```

In `BindLeafRun`, below the line that sets `FLAT_GLOW`:

```cpp
    if (!understory) { flags |= FLAT_CASTS; }   // section 14: what grows in the understory throws no shadow
```

and further down, in place of the line that begins with `.flat = { .baseColor =`:

```cpp
        .flat = { .baseColor = glm::vec4(glm::vec3(m_materialColors[material]), leaf.sunlit),   // Chapter 40 section 14
```

**Write the rest:** a function in `LeafFragment.glsl`, above `main`. It says how much of the
sun gets past a plant's own leaves, where no shadow map knows them. That is 1 for all of it
and 0 for nothing.

```glsl
float crownShadow(float viewDepth);
```

- The number is in `draw.baseColor.a`.
- A small plant has no `FLAT_CASTS`. No shadow map ever knows it.
- A tree has its shadow maps, up to `shadowData.maxDistance`, so there it is 1. The last map
  does not end all at once. It fades out over the last 7 % of that distance. Let the number
  fade in there.
- Somebody can switch the shadows off. Then no map knows any leaf, and the bit
  `SHADOW_FLAG_ENABLED` is missing in `shadowData.flags`.

<details>
<summary>Check your function</summary>

```glsl
// Chapter 40 section 14: how much of the sun gets past a plant's own leaves where no shadow map knows them: 1 lit, 0 in shadow,
// as sunShadow has it. The plant's number comes in the alpha of its color.
float crownShadow(float viewDepth)
{
    float sunlit = draw.baseColor.a;
    if ((draw.flags & FLAT_CASTS) == 0u) { return sunlit; }   // a small plant throws no shadow
    // A tree has its shadow map. Where the last one fades out, its number takes over.
    float past = (shadowData.flags & SHADOW_FLAG_ENABLED) != 0u ? smoothstep(0.93, 1.0, viewDepth / shadowData.maxDistance) : 1.0;
    return mix(1.0, sunlit, past);
}
```

</details>

It goes into the light. In `main` this comes in place of the line that begins with
`color += albedo * LEAF_THROUGH`:

```glsl
    color += albedo * LEAF_THROUGH * frame.sunColor.rgb * atmosphereSunTransmission(worldPosition)
           * (through * sunny * crownShadow(viewDepth));
```

### Checkpoint 18: a third of the sun

Build, and look at **Lone tree**. The wood by the sea has no lamp any more. Now fly to a
bush, close enough that you see its single cards, and look at it against the sun.

It is dull. Every card has the same bit of light. **What does 0.37 say about a bush? Some of
the sun for every leaf, or all of the sun for some? And who tells you for which?**

<details>
<summary>Check your answer</summary>

All of it for some. A leaf is in the sun, or it is not. In 37 of 100 cases it is.

Nobody knows which ones these are. So let them draw lots. The lot must not change from one
frame to the next, or the bush would flicker. So take it from something that a card keeps:
the number of its first corner, `coverageVertex` (both triangles of a card have the same),
and the place where the bush stands. In `crownShadow`, in place of the line with
`FLAT_CASTS`:

```glsl
    if ((draw.flags & FLAT_CASTS) == 0u)   // a small plant throws no shadow: all of the sun for some of its cards, drawn by lot
    {
        uint state = coverageVertex ^ pcgHash(floatBitsToUint(plantBase.x));
        return randomFloat(state) < sunlit ? 1.0 : 0.0;
    }
```

Build, and look at the bush once more. Now it has light and dark cards, side by side, as a
bush in the sun has them.

![Three times the same bush, against the sun. In the first all leaves are equally dull. In the second bright yellow-green leaves hang beside dark ones, all over the bush. In the third the bright ones hang at the top and at the rim, and the middle is dark.](images/40-some-sun-for-all.png)

*Left: some sun for all. In the middle: all of it for some, by lot. Right: what a shadow map
of its own would give this bush. A lot does not know that the rim gets more than the middle.
(Drawn with a small program on the CPU.)*

</details>

**The far trees do not draw lots. They keep some of the sun for all. Why?**

<details>
<summary>Check your answer</summary>

Because at 300 m a card is hardly wider than a pixel. You move your head a little, and a
pixel shows another card. With lots it would jump from dark to light. In our model a pixel
of such a crown changes by 8 of 255 from one frame to the next then, and by 4 without lots.
And from there nobody sees single leaves. What you see is the mean, and the mean is some sun
for all.

</details>

---

## 15. A whole tree at once

Choose **Pines**, and turn left until the sun stands before you. The near pines glow. But
from some 500 m on the wood is of another, darker green. A line runs through it.

You know who begins there. A far tree is a picture, and its shader has heard nothing of all this.

**Work it out:** a texel of such a picture has eight numbers ([page 1, section 1](40-Forests-To-The-Horizon.md#1-a-picture-that-is-still-a-surface)). Which
of them says how a leaf stands, as `card` does for a near one?

<details>
<summary>Check your answer</summary>

None. The normal in there is the crown's. And in one pixel there are several leaves from
here on, each turned its own way.

</details>

So do not ask for one leaf. Ask for all of them at once. Think of a heap of leaves in the
air, each turned some way by chance.

**Of those that you see, how many show you a lit back? The sun stands behind you. It stands
behind the heap. It stands beside you.**

<details>
<summary>Check your answers</summary>

None. All. Half.

If the sun stands where you stand, you see what the sun sees: only lit sides. If it stands
opposite, you see only the others.

</details>

**And in between?** There is something in the sky that you have seen with exactly these
three, and with everything in between. What is it? And which part of it is your answer?

<details>
<summary>Check your answer</summary>

The moon. At full moon the sun stands behind you, and no part of it is dark. At new moon it
stands behind the moon, and all of it is dark. At half moon it stands at your side.

So of what you see of the leaves, as much is a lit back as is *dark* of the moon. (A leaf
that you see nearly from its edge counts little.) That is no accident. A ball turns some
spot into every direction, just as your heap has a leaf for every direction.

</details>

> **Jump:** a crown from far away is a moon. You do not see its leaves any more, but how
> much of them is lit, and from which side, depends on one angle only.

Of the moon ½ − ½ · cos φ is dark, measured across its middle. φ is the angle between the
way from it to you and the way from it to the sun. **Write that,** in `LeafLight.h`, below
`LEAF_THROUGH`:

```c
PF_LEAF_FUNCTION float shareLitFromBehind(vec3 toEye, vec3 toSun);
```

Both ways are 1 long this time. The result must never be below 0, not even by a rounding error.

<details>
<summary>Check your function</summary>

```c
/* Section 15: a tree that is too far away to show its leaves one by one. What part of all that you see of them is lit from
   behind: as much as is dark of the moon. Never below 0, which pow could not take. */
PF_LEAF_FUNCTION float shareLitFromBehind(vec3 toEye, vec3 toSun)
{
    return max(0.5f - 0.5f * dot(toEye, toSun), 0.0f);
}
```

</details>

But the sun does not stand straight on all of these backs. So you also need the mean of
`sunFromBehind`, over all that you see of the leaves. The exact sum has been known since
1760, when Johann Heinrich Lambert wanted to know how bright the moon is. This short form is
close enough. It goes below your function:

```c
/* And the mean of sunFromBehind over all that you see of them: the light of Lambert's ball (1760), to within 0.01. */
PF_LEAF_FUNCTION float meanSunFromBehind(float share)
{
    return 2.0f / 3.0f * pow(share, 5.0f / 3.0f);
}
```

Raise the test's stage. It throws 100,000 leaves and counts:

```cpp
#define PF_TEST_STAGE 3   // raised in sections 12, 14 and 15 of Chapter 40
```

```text
PASS: light through leaves, stage 3 (39 checks)
```

### The far trees get it

Each far tree has to bring its number along. Its record has eight numbers, and the shader
reads six of them. It works out the height itself, and the last one is the tree's row in the
table. Only the CPU wants to know that (page 2, [section 8](ForestsFiveKindsOfTrees.md#8-the-same-tree-from-afar)). So in the copy for the
graphics card this place is free.

In `Impostors.h` this comes in place of the last line of `Update`:

```cpp
                                bool enabled, bool skyOn, bool coverage, bool moreKinds = false, bool glow = false);
```

In `Impostors.cpp` the same for its head:

```cpp
                                        bool enabled, bool skyOn, bool coverage, bool moreKinds, bool glow)
```

and further down, below `output[count] = tree.instance;`:

```cpp
                output[count].rotationKind.w = glow ? TREE_SPECIES[Shown(tree.instance)].sunlit : 0.0f;   // Chapter 40 section 15
```

(`Shown` says as which tree it is drawn. With the box off the number is 0, and nothing
glows.) `Record` in `HorizonDemo.cpp` hands the box over, in place of the line that ends in
`m_plantSettings.moreKinds); !result)`:

```cpp
            farForest, skyOn, m_plantSettings.alphaToCoverage, m_plantSettings.moreKinds, m_plantSettings.glow); !result)
```

`Impostor.vert.glsl` passes the number on. Below the output `plantBase`, and in `main` below
the line that sets it:

```glsl
layout(location = 4) flat out float treeSunlit;   // Chapter 40 section 15: what part of its leaves the sun reaches
```

```glsl
    treeSunlit = rotationKind.w;
```

In `Impostor.frag.glsl` it comes in below the input `plantBase`, and the new header goes
below `#include "FilteredCoverage.h"`:

```glsl
layout(location = 4) flat in float treeSunlit;
```

```glsl
#include "LeafLight.h"   // Chapter 40 section 15
```

**Work it out:** near you only a material whose name ends in `Leaf` got the mark. In a far
tree leaf and bark are one picture. How do you keep its trunk from glowing? You have the
eight numbers and nothing else.

<details>
<summary>Check your answer</summary>

By the color. A leaf has much more green than red, and bark has not. We have looked at all
five trees. A fifth more tells them apart, even the greenish bark of the beech.

</details>

In `main`, above the line that begins with `ivec2 spot`:

```glsl
    // Chapter 40 section 15: leaf and bark are one picture here. A leaf has at least a fifth more green than red, and no bark has.
    float sunlit = albedo.g > 1.2 * albedo.r ? treeSunlit : 0.0;
```

**Write the light:** in place of the three lines from `vec3 color = albedo * lightAt(` to
`float range`. It is the same as in `LeafFragment.glsl`, but for all leaves at once. What
part of the leaves shows you a front in the sun? They get it from `lightAt`. For all others
you have your two functions and `sunlit`. Where that is 0, on bark or with the box off,
nobody has a lit back. The shadow is asked for once, with `normal`, as before.

<details>
<summary>Check your lines</summary>

```glsl
    vec3 toEye = frame.cameraPosition.xyz - worldPosition;
    float range = max(length(toEye), 1e-4);
    // LeafFragment.glsl's light, for all leaves of the tree at once.
    vec3 toSun = -frame.sunDirection.xyz;
    float share = sunlit > 0.0 ? shareLitFromBehind(toEye / range, toSun) : 0.0;
    float sunny = sunShadow(worldPosition, normal, viewDepth);
    vec3 color = albedo * lightAt(normal, (1.0 - share) * sunny, worldPosition);
    color += albedo * LEAF_THROUGH * frame.sunColor.rgb * atmosphereSunTransmission(worldPosition)
           * (sunlit * meanSunFromBehind(share) * sunny);
```

</details>

### Checkpoint 19: a picture turns into a tree

Build, and look at **Pines** again, turned to the sun. Then fly toward the wood, and watch
one of its pines. On the way it turns from a picture into a mesh. **Do you see when?**

<details>
<summary>What you see</summary>

Hardly. The far wood has the same warm green as the near one, and there is no line any more.
Its trunks have stayed dark. (It happens 490 m away from you.)

</details>

**It is autumn. The leaves are red and brown. What does this page do with a near oak now,
and what with a far one? What would you need?**

<details>
<summary>Check your answer</summary>

The near one glows in red. The far one goes dark, because by its color all of it is bark
now. So the texel itself would have to say what is a leaf. That takes a number, and all
eight are in use. But three of them are for the normal, and [Chapter 22](22-Deferred-Shading.md#3-a-normal-in-two-numbers) needs only two
for one.

</details>

---

## 16. The box, on and off

### Checkpoint 20: what it costs

Go back to **Wind edge**. Untick **Light through leaves**, and tick it again. That is all of
this page in one click. (The finished program has a flag for this box, `--leaf-glow`.)

![The large oak at the edge of the wood, against the sun, twice. On the left its crown is dark green all over, with a few pale tufts. On the right yellow-green tufts shine at its rim, round the gaps and at its lower branches, and dark ones hang beside them.](images/40-oak-against-the-sun.jpg)

**Work it out:** for one pixel of a near leaf, how many times is the shadow map asked now,
and how many times was it before this page? How many textures are read that were not read
before? So what do you expect of the time?

<details>
<summary>Check your answer</summary>

As many times as before: once. That is why section 12 asked for one direction and not for
both. And no texture has come along, but for the small table of Chapter 51, if you have the
atmosphere on. What is new is some arithmetic.

On our RTX 4060 Laptop, at **Forest floor**, 1080p and 4 samples, nothing can be measured:
**Objects** take 2.71 ms without the box and 2.72 ms with it, **Far forest** takes 1.54 and
1.55 ms, and **Understory draw** 0.13 ms both times.

</details>

## If something goes wrong

| What you see | Why |
| --- | --- |
| The box changes nothing | The sun stands behind you. Or the build does not know the new header: run `GenerateProjects.bat --tutorial-tests` |
| The box changes nothing on the far trees | `Record` does not hand over `m_plantSettings.glow` |
| A crown glows in its middle | `sunny` is missing in the light that comes through, or the shadows are off |
| A crown is lighter than before from every side | The front of a leaf that is lit from behind still gets the sun: `behind ? 0.0 : sunny` |
| Far trunks glow | `treeSunlit` stands in the light where `sunlit` belongs, or `1.2 *` is missing |
| The leaves glow, but those that stand straight in the sun do not | `sunShadow` gets the leaf's own normal, turned toward you (section 12) |
| The compiler says `C2397: conversion from 'float' to 'bool'` | In the row of the beech the number stands behind `true`. It belongs before it |
| The test says `BeechTree: the program takes 1.00` | The beech's number is missing, and `true` has taken its place |
| `TutorialLeafLightTests` does not find a plant | Start it from a folder of the repository |

## Exit check

- [ ] **Round the tree.** At **Wind edge**, fly once round the large oak. Against the sun
      its rim glows and its middle stays dark. Nowhere does it shine as a whole, and nowhere
      does its light jump.
- [ ] **No line.** At **Pines**, turned to the sun, no tree gets darker or bluer when it
      turns from a mesh into a picture.
- [ ] **A test that can fail.** The test ends with `PASS` at stage 3. Set
      `LEAF_TEST_CONTROL` near its top to 1, and it looks at each leaf from the wrong side.
      Now it has to say `9 of 39 checks failed`. Set it back to 0.
- [ ] **Off is off.** Set `glow` to `false` in `PlantSettings`, and take the picture of
      [page 2, section 4](ForestsFiveKindsOfTrees.md#4-a-birch-in-every-oaks-place) once more. It has the same hash as on the day before this page.
      Set it back to `true`.
- [ ] **More kinds of trees.** Tick that box, go to **Mountain wood**, and turn to the sun.
      Birches, beeches and Scots pines glow as well, near and far.
- [ ] In the Debug build the validation layer stays silent, with `--msaa 1` and with
      `--msaa 4`, when you resize the window, and when you choose another demo and come
      back.

## Where to go from here

- **How deep does a leaf hang?** The shader could work out for each leaf how far it is to
  the edge of the crown, toward the sun. For that it has to know where the crown is, and how
  large. Then a bush is light outside and dark inside, without lots.
- **Above and below.** Many leaves are lighter below than above. Now the shader knows on
  which side of a leaf you are. What else does it have to know, to tell *above* from
  *below*?
- **Petals.** Give them numbers of their own. What goes through a petal and what comes back
  must not be more than 1 together.

## Sources

- [Habel, Kusternig, Wimmer: *Physically Based Real-Time Translucency for Leaves*](https://www.cg.tuwien.ac.at/research/publications/2007/Habel_2007_RTT/Habel_2007_RTT-Preprint.pdf)
  (2007). The sun lights only one side of a leaf, and what comes through goes into all
  directions alike.
- [glTF: `KHR_materials_diffuse_transmission`](https://github.com/KhronosGroup/glTF/tree/main/extensions/2.0/Khronos/KHR_materials_diffuse_transmission). The same idea as a rule for materials:
  one color where eye and light are on the same side, and another where they are not.
- [Sousa: *Vegetation Procedural Animation and Shading in Crysis*](https://developer.nvidia.com/gpugems/GPUGems3/gpugems3_ch16.html) (2007). The way of
  section 11, with a normal that belongs to the leaf.
- [Hagemeier, Leuschner: *Leaf and Crown Optical Properties*](https://www.mdpi.com/1999-4907/10/10/925) (2019). How much light real
  leaves of oak, beech and birch throw back and let through.
- [PROSPECT-5](https://github.com/jgomezdans/prosail), a model of what happens to light inside a leaf. The table of section 13
  comes from its numbers for an oak leaf in summer, turned into red, green and blue by us.
- [d'Eon: *An analytic BRDF for materials with spherical Lambertian scatterers*](https://arxiv.org/abs/2103.01618) (2021).
  Its first equation is Lambert's sum for a ball.

Next in this chapter: [page 4, the sky through a crown](ForestsTheSkyThroughACrown.md).

Next without page 4: [41 - Grass on the Island](41-Grass-On-The-Island.md).
