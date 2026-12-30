# 54 — Shaping a Particle Effect

> **The finished program.** You type this chapter into it, as it was on the day before. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Chapter 54's pages:** **1. Part 1 — Where and when particles start** · [2. Part 2 — A look over a lifetime](ShapingAParticleEffectLook.md).

**Goal:** a campfire and a firework, both out of Chapter 21's fountain. You find out what a
fountain lacks for that, and give it one thing after the other. In the end you draw how a
particle's color, its glow and its size change over its life, while the program runs.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, in section 1 | Nothing | A fountain, and what it cannot do |
| 2, in section 2 | A disc, the way that comes to mind first | A disc |
| 3, in section 2 | Another way | A better one |
| 4, in section 2 | Shapes on the panel | Five of them, one click apart |
| 5, end of section 2 | A name for a whole look | A cloud, and a ball that lacks something |
| 6, in section 3 | A clock with bursts | Some lines, and no window |
| 7, in section 3 | Two effects that use it | The first shell of a firework |
| 8, end of section 3 | The clock on the panel | Stop, play, and a pool that is too small |
| 9, end of section 4 | Many steps in one frame | A fountain that is full at once |

Checkpoints 10 to 15 are on the next page.

**Form:** typed into your tree from its own text. A test comes with the chapter, and that one
you do not type.

**Before you start.** The finished program has this chapter in it already. Go back to the day
before it. In your `reference-main` folder: `git switch -c my-54 544cc39`, then
`.\GenerateProjects.bat`. `git switch reference-main` brings you back afterwards. Read on here
and not in that folder: the guide in it is of that day, too.

That program has all that this chapter builds on: Chapter 21 *with its section 9*, the soft
particles, which are optional there; the sky of Chapter 23; and the wind of Chapter 52. One
thing in it is older. Its sliders and color editors still take a typed "nan" (Chapter 9,
section 6), so do not type one. And commit your work before you switch back.

<details>
<summary>If you would rather type into your own program</summary>

It must have Chapter 21 with section 9. This is different then:

| Where | What to do |
| --- | --- |
| The wind of Chapter 52 | In `ParticleSettings`, `applyPreset` and `RecordStep`, leave out the lines with `wind`. In the panel's signature leave out `WindSources& wind,`, and `m_windSources,` in its call. `RecordStep` binds one set, not two |
| A place that is named by a line of the wind | Put the new lines *below* one of these: the assert for `deltaTime`, the entry `.maxParticles`, the include of `ParticleTypes.h`, the member `m_timings`, the call of `WriteFrameData` |
| A place that is named by `m_sky` | Without Chapter 23, take the line with `CreateTimestamps` in `Setup`. Leave `--sky sun` out of the commands |
| `SetSoftDistance` and `--soft-distance` | You may not have them. The two new functions go below the constructor. In `Main.cpp` the member goes to the end of `LaunchSettings`, the branch above the last `else`, and the call below the line that makes `ParticlesDemo` |
| `pf::debug_panels::combo`, `checkbox`, `beginCombo`, `sliderInt` | They come with [Chapter 9's sidebar](09-Demo-Harness.md#control-workspace-transfer), which is optional. Without it write `ImGui::Combo`, `ImGui::Checkbox`, `ImGui::BeginCombo`, `ImGui::SliderInt` |
| `TutorialGrassWindTests` in `premake5.lua` | You may not have it. The project of this chapter's test can also stand alone in that block |

</details>

**GPU idea:** a sampler can work out a curve. The curves of a particle's life are baked into a
small image, and the vertex shader reads all of them at once. When you move one of their points,
the frame itself copies the new numbers into that image. And one frame can hold many steps of a
simulation, because the graphics card does not know what a frame is.

**Read after:** [Chapter 21](21-GPU-Particles.md) and its section 9. This is a side branch. Go on
with [Chapter 55](55-Sorted-Smoke.md), or go back to Chapter 22.

**ROADMAP:** step 21+ — the `Particles` demo grows.

**Module:** `pf::demos::particles`, the same demo with the same pool. No block of push constants
gets longer. The Sea's spray uses some of these shaders, too, and does not change.

**Math:** places that are spread evenly over a disc and in a ball (section 2); a moment that a
step passes (section 3); how many are alive, as the area under a line (section 4); straight
lines between points, and the middle of a texel (section 5).

**Prerequisites:**

- Chapter 21, above all: [section 1](21-GPU-Particles.md#1-the-pool) (one pool for all frames),
  [section 3](21-GPU-Particles.md#3-the-passes) (the passes, and random numbers),
  [section 4](21-GPU-Particles.md#4-recording-the-compute) (`RecordCompute`, and
  [the return trip](21-GPU-Particles.md#the-return-trip)),
  [section 5](21-GPU-Particles.md#5-drawing-the-particles) (a square for each particle, and light
  that is added) and [section 7](21-GPU-Particles.md#7-the-panel-and-the-numbers-that-come-back)
  (how many are alive).
- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer):
  the three questions behind a barrier.
- [Chapter 8, section 4](08-Resources-And-Descriptors.md#4-getting-the-offscreen-image-to-the-screen):
  sRGB for the eye, linear light for the arithmetic.
- [Chapter 15, section 5](15-Materials-And-Textures.md#5-textures-on-the-gpu): how an image gets
  its content.
- [Chapter 16, section 6](16-Lights.md#6-exposure-and-the-tone-curve): light that is brighter
  than 1.
- [Chapter 20, section 4](20-Compute-Fundamentals.md#4-storage-images): `createDescriptorSets`.

<details>
<summary>Where the code goes: every file that this chapter changes</summary>

| File | What this chapter does there |
| --- | --- |
| `Shaders/Particles/ParticleTypes.h` | Section 2: two free places in the push constants get a meaning |
| **New:** `Shaders/Particles/EmitterShapes.h` | Section 2: where on a shape a particle is born, and which way it leaves |
| `Shaders/Particles/ParticleEmit.comp.glsl` | Section 2: the shape |
| **New:** `Source/PillowFort/Demos/Particles/EmissionSchedule.h`, `Source/PillowFort/Demos/Particles/EmissionSchedule.cpp` | Section 3: the clock and its bursts |
| **New:** `Shaders/Particles/ParticleRampMath.h`, `Shaders/Particles/ParticleCurves.vert.glsl` | Section 5: where a life is in the image, and the vertex shader that reads it |
| **New:** `Source/PillowFort/Demos/Particles/ParticleCurves.h`, `Source/PillowFort/Demos/Particles/ParticleCurves.cpp` | Section 5: the points of the curves, and the table that is made of them |
| **New:** `Source/PillowFort/Demos/Particles/ParticleRamp.h`, `Source/PillowFort/Demos/Particles/ParticleRamp.cpp` | Section 5: the image. Section 6: a copy inside the frame |
| `Source/PillowFort/Demos/Particles/ParticlesDemo.h`, `Source/PillowFort/Demos/Particles/ParticlesDemo.cpp` | Section 2: the settings in groups, shapes and presets. Section 3: bursts. Section 4: prewarm, and `RecordCompute` in two functions. Section 5: the curves and their pipeline. Section 6: the copy |
| `Source/SandboxGame/Main.cpp` | Section 2: `--particle-preset` |
| `premake5.lua`, `Tests/TutorialHarness/ParticleEffectTests.cpp` | Section 5: a project for the test, and the test itself, which is supplied |

</details>

**How to read the places.** *Below* and *above* a line mean: directly there, without an
empty line between. *A block of its own* has one empty line above it and one below it. (At
the end of a class there is none below it.) *In place of* means that the old lines go. Type
the code as it is printed, comments included, also where you had your own idea first:
Chapters 55 and 57 find their places by these lines. Only what says "for now" goes again.

"Build" on this page means the two lines below. For a Debug build, write `Debug` in place of
`Release`. After a new file, run `GenerateProjects.bat` first. The checkpoints say when.

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Release /p:Platform=x64 /t:SandboxGame
if ($LASTEXITCODE -ne 0) { throw 'The game build failed.' }
```

---

# Part 1 — Where and when particles start (sections 1–4)

## 1. One fountain is not an effect

### Checkpoint 1: what it cannot do

Build, and run the fountain as Chapter 21 left it:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Particles
```

**Work it out** before you look at the panel: 4,000 particles are born in every second, and each
lives for 3 seconds on average. How many are alive at once? Then give it five seconds, and read
**Alive**. It says a little less. Why?

<details>
<summary>Check your answers</summary>

4,000 × 3 = 12,000 (Chapter 21, section 7). The panel says about 11,970, if your screen shows 60
pictures a second.

A particle dies in the first frame in which it is old enough. So it is counted for half a frame
less than it lives, on average: 4,000 × (3 − 1/120) = 11,967.

</details>

Write the number down. Then press **Reset**, in **Pool**, and watch it climb. It takes four
seconds until it holds. The longest life is 3.9 seconds, and only then as many die as are born.

It is a good fountain. **Work it out:** think of a campfire, of a firework, and of a dandelion
that someone blows at. What does each of them need that this fountain cannot do? Look for four
things.

<details>
<summary>Check your answer</summary>

| What is missing | Where you see it | Section |
| --- | --- | --- |
| Births on a shape | Every particle comes out of the same point. A fire burns across its hearth | 2 |
| Births at one moment | They come evenly, like water. A shell is 3,000 at once, and then nothing | 3 |
| A full start | After a reset it has to fill. A campfire that you come upon is burning already | 4 |
| A look with more than two ends | Chapter 21 knows one color for the birth and one for the end. A flame is white, then orange, then dark red, and it swells before it gets thin | 5 and 6 |

</details>

For none of them do you need another pool. The lists, the passes and the indirect draw stay as
they are.

---

## 2. Births on a shape

Look at the foot of the fountain. Everything comes out of one point. From now on births have a
**shape**: a disc, a ball, the skin of a ball, or a box.

### Room for two more numbers

The emit shader has to know which shape it is, how large it is, and whether the particles are to
fly away from its middle. **Work it out:** `ParticleSimulation`, in
`Shaders/Particles/ParticleTypes.h`, has the push constants of all passes. Open it. Where is
there room, without making it longer?

<details>
<summary>Check your answer</summary>

In two places. `emitterPosition` is a `vec4`, and nobody reads its `w`. That is for the size, in
metres. And the last word, `padding2`, is free. One `uint` is enough for the rest: the lowest
byte says which shape, and one bit above it says "away from the middle".

</details>

In place of the line with `emitterPosition`:

```cpp
    vec4  emitterPosition;      /*  0: xyz metres; w the shape's size: radius or box half-extent, 0 is a point */
```

in place of `uint  padding2;`:

```cpp
    uint  emitterShape;         /* 92: Chapter 54: the shape's kind (EmitterShapes.h) plus its launch bit */
```

and below the assert for `windResponseRate`:

```cpp
    static_assert(offsetof(ParticleSimulation, emitterShape) == 92, "ParticleSimulation shape offset drifted.");
```

### Three more random numbers

A place on a shape needs three random numbers. The emit shader draws its numbers one after the
other out of one stream (Chapter 21, section 3): two for the direction, one for the speed, one
for the life. **Work it out:** what happens to the fountain if the shape takes its three first,
out of the same stream? And what if it has a stream of its own, which begins with the same seed?

<details>
<summary>Check your answers</summary>

If it takes them first, all that comes after gets other numbers. As soon as you choose a shape,
every particle has another direction, another speed and another life. You could no longer compare
anything.

With the same seed, the second stream gives the same numbers as the first. The number that says
where on the disc a particle is born would also say which way it flies: whatever is born on the
left would fly to the left.

So the shape has a second stream, with another seed. It is the number of the frame with some of
its bits flipped.

</details>

### One header for two languages

The places are plain arithmetic. The shader needs it, and so does a test on the CPU (checkpoint
10). So it goes into a header that C++ and GLSL can both read,
`Shaders/Particles/EmitterShapes.h`. It is a new file in four pieces, with an empty line between
them. First the names:

```cpp
/* Chapter 54. Where on a shape a particle is born, and which way it leaves.
   One header for C++ and GLSL, like WindFieldMath.h: the CPU test and the emit
   pass call the same functions. */
#ifndef PF_EMITTER_SHAPES_H
#define PF_EMITTER_SHAPES_H
#include "ParticleTypes.h"

/* ParticleSimulation::emitterShape: the shape's kind in the low byte, and one
   flag above it. */
#define EMITTER_SHAPE_POINT   0u
#define EMITTER_SHAPE_DISC    1u   /* a flat disc in the XZ plane, across the cone's +Y axis */
#define EMITTER_SHAPE_BALL    2u   /* a filled ball */
#define EMITTER_SHAPE_SPHERE  3u   /* the ball's skin only */
#define EMITTER_SHAPE_BOX     4u   /* a box; the size is its half-extent on every axis */
#define EMITTER_SHAPE_KIND_MASK      0xFFu
#define EMITTER_SHAPE_LAUNCH_OUTWARD 0x100u
/* The shape draws from a stream of its own, so Chapter 21's stream draws the same
   numbers whatever the shape. Its seed is the frame number xor this, so its numbers
   are not Chapter 21's: with the same seed, a disc's angle would be the cone's
   azimuth. Any constant with its top bit set works; the frame number would need
   2^31 steps to reach it. */
#define EMITTER_SHAPE_SALT    0x9E3779B9u

/* A full turn, in radians. */
#define EMITTER_TWO_PI        6.28318530718f
```

Then what the two languages do not agree about. C++ needs the namespace, and the names that GLSL
has built in. And it wants `inline` before a function in a header, a word that GLSL does not
know. The first function is a direction in space. It is Chapter 21's cone, opened so wide that
it is a whole sphere:

```cpp
#ifdef __cplusplus
#include <cmath>
namespace pf::demos::particles {
using glm::vec3;
using glm::dot;
using std::sqrt;
using std::pow;
using std::sin;
using std::cos;
#define PF_EMITTER_FUNCTION inline
#else
#define PF_EMITTER_FUNCTION
#endif

/* A direction uniform over the whole sphere. This is Chapter 21's randomInCone
   with a half-angle of pi: the height cos(theta) runs from 1 to -1, uniform, and
   the angle around +Y is uniform. */
PF_EMITTER_FUNCTION vec3 emitterRandomDirection(float u1, float u2)
{
    float cosTheta = 1.0f - 2.0f * u1;
    float sinTheta = sqrt(1.0f - cosTheta * cosTheta);
    float phi      = EMITTER_TWO_PI * u2;
    return vec3(sinTheta * cos(phi), cosTheta, sinTheta * sin(phi));
}
```

(Every number ends in `f`. Without it C++ would take it for a `double`.)

The third piece will be your work. For now, put this in its place. It is a disc, the way that
comes to mind first. (Its last number has no name, because nobody needs it yet.)

```cpp
/* For now: a disc, the way that comes to mind first. */
PF_EMITTER_FUNCTION vec3 emitterShapeOffset(uint kind, float size, float u0, float u1, float)
{
    if (kind != EMITTER_SHAPE_DISC) { return vec3(0.0f); }
    float r   = size * u0;               /* a random distance from the middle */
    float phi = EMITTER_TWO_PI * u1;     /* a random angle */
    return vec3(r * cos(phi), 0.0f, r * sin(phi));
}
```

The last piece is about the direction. A shape can also throw its particles away from its
middle. Then the direction is the way from the middle to the place of birth, divided by its
length. **Work it out:** for which birth does this go wrong, and what becomes of such a particle?

<details>
<summary>Check your answer</summary>

For one that is born exactly in the middle. 0 / 0 is not a number (a NaN). One step later its
place is a NaN, too, and nobody ever sees it. It gets older all the same, and gives its slot
back in the end.

It happens to one birth in 17 million: the random number has to be exactly 0, and it has 24
bits. But the remedy is cheap. Within a millionth of a metre of the middle, the cone decides.

</details>

```cpp
/* The launch direction: away from the emitter's centre when the shape asks for
   it, otherwise the cone's. Within a micrometre of the centre (1e-12 m squared,
   far above the denormals a GPU may flush to zero) there is no reliable "away", so
   the cone decides there too. A box throws more toward its corners; only a ball
   or a sphere throws evenly. */
PF_EMITTER_FUNCTION vec3 emitterLaunchDirection(uint shape, vec3 offset, vec3 coneDirection)
{
    float squaredLength = dot(offset, offset);
    if ((shape & EMITTER_SHAPE_LAUNCH_OUTWARD) != 0u && squaredLength > 1.0e-12f)
    {
        return offset / sqrt(squaredLength);
    }
    return coneDirection;
}

#undef PF_EMITTER_FUNCTION
#ifdef __cplusplus
}
#endif
#endif
```

### The shape in the emit shader

`ParticleEmit.comp.glsl` changes in three places. Below `#include "Random.glsl"`:

```glsl
#include "EmitterShapes.h"
```

in place of the two lines of comment that begin with `// A different stream per new particle`:

```glsl
    // A different stream per new particle and per frame. Chapter 21's fountain starts every
    // particle at the emitter, upwards within the spread angle of +Y; Chapter 54's shape,
    // below, may move the start and turn the launch outward.
```

and as a block of its own below `vec3 direction = randomInCone(random, simulation.spreadAngle);`:

```glsl
    // Chapter 54: a shape moves where the particle starts, and may replace the direction.
    // Its three numbers come from a second stream, so the stream above draws the same numbers in the same
    // order whatever the shape. Size zero is the point, exactly.
    uint  shape = simulation.emitterShape;
    float size  = simulation.emitterPosition.w;
    if ((shape & EMITTER_SHAPE_KIND_MASK) != EMITTER_SHAPE_POINT && size > 0.0)
    {
        uint shapeRandom = seedRandom(id, simulation.frameNumber ^ EMITTER_SHAPE_SALT);
        float u0 = randomFloat(shapeRandom);
        float u1 = randomFloat(shapeRandom);
        float u2 = randomFloat(shapeRandom);
        vec3 offset = emitterShapeOffset(shape & EMITTER_SHAPE_KIND_MASK, size, u0, u1, u2);
        position += offset;
        direction = emitterLaunchDirection(shape, offset, direction);
    }
```

For the point, and for the size 0, nothing of this runs. So the fountain stays what it was, to
the last bit.

### Checkpoint 2: a disc, given by hand

The panel knows nothing about shapes yet. So give the shader a disc by hand. In
`ParticlesDemo.cpp`, below the include of `VulkanBarriers.h`:

```cpp
#include "Particles/EmitterShapes.h"
```

In `RecordCompute`, for now, in place of the line with `.emitterPosition`:

```cpp
        .emitterPosition   = glm::vec4(0.0f, 0.05f, 0.0f, 1.5f),   // for now: 1.5 m large
```

and below the line with `.windResponseRate`:

```cpp
        .emitterShape      = EMITTER_SHAPE_DISC,                   // for now
```

Run `GenerateProjects.bat`, because there is a new file. Build, and start the fountain. In
**Emitter**, set **Rate (per s)** to 500 and **Speed (m/s)** to 0. In **Forces**, set **Gravity
(m/s2)** to 0. Now every particle stays where it was born. Look down at them from above. **What
is wrong with this disc, and why?**

<details>
<summary>Check your answer</summary>

The middle is crowded, and towards the rim it gets thin.

The distance from the middle is a random number from 0 to 1.5 m. Half of all such numbers are
below 0.75, so half of the births are in the inner half. But that has only a *quarter* of the
area. It is three times as crowded as what lies around it.

</details>

If all of them still sit in one point, the shader does not add the offset to `position`.

<a id="ch54-fill-a-shape-evenly"></a>

### Attempt CH54-fill-a-shape-evenly: births spread evenly over a disc and a ball

Write two functions that do it right. `u0`, `u1` and `u2` are random numbers, and each value from
0 to 1 is as likely as any other. In front of both stands `PF_EMITTER_FUNCTION`, as above.

- `vec3 emitterDiscPoint(float radius, float u0, float u1)`: a place on a flat disc, whose y is 0.
  On every square centimetre as many are born as on any other.
- `vec3 emitterBallPoint(float radius, float u0, float u1, float u2)`: a place anywhere in a
  ball, and the same is true for every cubic centimetre. `emitterRandomDirection` gives you the
  direction.

**Acceptance:** checkpoint 3. On paper: work out which share is born within half the radius, for
the disc and for the ball. It must be the share of the area there, and of the volume. A test
throws 200,000 of each at checkpoint 10.

**Transfer:** a ring is a disc with a hole, from the radius *a* to the radius *b*. Which *r*
belongs to the random number *u* there? And the last comment of the file says that a ball throws
its particles evenly, and a box does not. Why?

<details>
<summary>Hint 1: how much of a disc lies within r</summary>

The area grows with r². So how much of it lies within half the radius? As many of the births
belong there.

</details>

<details>
<summary>Hint 2: turn the question round</summary>

Take the random number for a *share* of the area. Within *r* lie r² / R² of the disc. For which
*r* is this share just *u*?

</details>

<details>
<summary>Hint 3: the ball</summary>

Its volume grows with r³. The rest is the same. GLSL has no cube root, but it has
`pow(u, 1.0f / 3.0f)`. How far out a particle is born has nothing to do with the direction, so
each gets random numbers of its own.

</details>

<details>
<summary>Worked solution: the share, turned round</summary>

**The disc.** Within *r* lies the share r² / R² of the area. If *u* is to be this share, then
r = R · √u. Try it: a quarter of all random numbers are below 0.25, and √0.25 is 0.5. So a
quarter of the births lands within half the radius, and that is a quarter of the area.

**The ball.** Within *r* lies the share r³ / R³, so *r* is *R* times the cube root of *u*. Half
the radius holds an eighth.

The third piece of the file has both, and the choice between the shapes. It goes in place of the
one for now. A box is easy, because each of its three axes is even by itself. A number that
stands for no shape gives no offset:

```cpp
/* A point uniform over a disc of radius `radius`. The area inside r grows as r
   squared, so r = radius * sqrt(u) is the radius that holds a fraction u of it. */
PF_EMITTER_FUNCTION vec3 emitterDiscPoint(float radius, float u0, float u1)
{
    float r   = radius * sqrt(u0);
    float phi = EMITTER_TWO_PI * u1;
    return vec3(r * cos(phi), 0.0f, r * sin(phi));
}

/* The same for a ball: the volume inside r grows as r cubed. */
PF_EMITTER_FUNCTION vec3 emitterBallPoint(float radius, float u0, float u1, float u2)
{
    float r = radius * pow(u0, 1.0f / 3.0f);
    return emitterRandomDirection(u1, u2) * r;
}

/* The offset from the emitter for a shape's kind. A kind this header does not
   know gives no offset. `size` is the radius, or the box's half-extent. */
PF_EMITTER_FUNCTION vec3 emitterShapeOffset(uint kind, float size, float u0, float u1, float u2)
{
    if (kind == EMITTER_SHAPE_DISC) { return emitterDiscPoint(size, u0, u1); }
    if (kind == EMITTER_SHAPE_BALL) { return emitterBallPoint(size, u0, u1, u2); }
    if (kind == EMITTER_SHAPE_SPHERE) { return emitterRandomDirection(u1, u2) * size; }
    if (kind == EMITTER_SHAPE_BOX) { return (vec3(u0, u1, u2) * 2.0f - vec3(1.0f)) * size; }
    return vec3(0.0f);
}
```

**The transfer.** The ring: r = √(a² + u · (b² − a²)). With *a* = 0 it is the disc again. A box
has more room in the direction of its corners, so more particles are born there, and fly there. A
ball has the same room in every direction.

</details>

### Checkpoint 3: the better disc

Build, and set the three sliders as before. The disc is as dense at its rim as in its middle.

### Settings in groups

`ParticleSettings`, in `ParticlesDemo.h`, gets the new numbers, and an order: a group for each
header on the panel. So it is printed whole. It goes in place of the old one, from its comment
`// What the panel edits (section 7).` to its closing `};`:

```cpp
// What the panel edits (section 7), grouped by the panel's headers and ordered for the presets'
// designated initializers. CPU state: it survives Teardown and Setup.
// Colors are sRGB here, as the swatches show them; Record converts them.
struct ParticleSettings
{
    int   preset            = 0;        // Chapter 54: the table's entry the panel last applied

    // Shape (Chapter 54)
    int   shapeKind         = 0;        // 0 point, 1 disc, 2 ball, 3 sphere, 4 box (EmitterShapes.h)
    float shapeSize         = 1.0f;     // metres: the radius, or the box's half-extent
    bool  launchOutward     = false;    // leave the shape's centre instead of through the cone

    // Emitter
    float emitRate          = 4000.0f;  // particles per second
    float emitterHeight     = 0.05f;    // metres above the origin
    float speed             = 7.0f;     // metres per second
    float speedVariation    = 0.2f;     // +- fraction
    float spreadDegrees     = 15.0f;    // the cone's half-angle
    float lifetime          = 3.0f;     // seconds, the average
    float lifetimeVariation = 0.3f;     // +- fraction

    // Forces
    float gravity           = 9.81f;    // metres per second squared, downwards
    float drag              = 0.3f;     // per second
    float restitution       = 0.4f;     // vertical speed kept in a bounce
    float friction          = 0.3f;     // horizontal speed lost in a bounce

    // Look
    float startColor[4]     = { 1.0f, 0.75f, 0.35f, 1.0f };
    float endColor[4]       = { 0.9f, 0.2f, 0.05f, 0.0f };
    float startSize         = 0.12f;    // metres
    float endSize           = 0.04f;
    int   blend             = 0;        // 0 additive, 1 premultiplied alpha
    float softDistance      = 0.0f;     // metres; zero preserves the chapter's original draw

    // Pool
    int   maxParticles      = 65536;    // how much of the pool is in use
    bool  paused            = false;

    // Local wind (Chapter 52)
    bool  windEnabled       = false;    // opt in to local invisible wind sources
    float windResponseRate  = 2.0f;     // inverse seconds at full source influence
    float windRadius        = 5.0f;     // metres
    float windLifetime      = 8.0f;     // seconds
    float windDrift         = 0.4f;     // metres/second along +X
};
```

The rest is in `ParticlesDemo.cpp`. The panel needs a name for each shape. The assert counts
them: with one name too few, this does not compile. As a block of its own below
`using namespace vulkan_graphics;`:

```cpp
// The shape and look combos' labels, indexed by EMITTER_SHAPE_* and LOOK_*.
static constexpr const char* SHAPE_LABELS[] = { "Point", "Disc", "Ball", "Sphere", "Box" };
static_assert(std::size(SHAPE_LABELS) == EMITTER_SHAPE_BOX + 1);
```

In the panel itself, below the comment that begins with `// The counts stay in view;`. An empty
line comes after it:

```cpp
        if (ImGui::CollapsingHeader("Shape"))
        {
            pf::debug_panels::combo("Shape", &settings.shapeKind, SHAPE_LABELS, static_cast<int>(std::size(SHAPE_LABELS)));
            pf::debug_panels::sliderFloat("Shape size (m)", &settings.shapeSize, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
            ImGui::TextDisabled("Radius, or a box's half-extent. A disc lies flat, across the cone's +Y axis.");
            pf::debug_panels::checkbox("Launch outward", &settings.launchOutward);
        }
```

below the two lines of the slider "Rate (per s)", a slider that lifts the emitter off the floor:

```cpp
            pf::debug_panels::sliderFloat("Height (m)", &settings.emitterHeight, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
```

and in place of the slider "Spread (deg)", one that goes all the way round:

```cpp
            pf::debug_panels::sliderFloat("Spread (deg)", &settings.spreadDegrees, 0.0f, 180.0f);
```

In `RecordCompute`, the two lines "for now" go. In place of the one with `.emitterPosition`:

```cpp
        .emitterPosition   = glm::vec4(0.0f, m_settings.emitterHeight, 0.0f,
                                                  (static_cast<uint32_t>(m_settings.shapeKind) & EMITTER_SHAPE_KIND_MASK) == EMITTER_SHAPE_POINT ? 0.0f : m_settings.shapeSize),
```

and in place of the one with `.emitterShape`:

```cpp
        .emitterShape      = (static_cast<uint32_t>(m_settings.shapeKind) & EMITTER_SHAPE_KIND_MASK)
                           | (m_settings.launchOutward ? EMITTER_SHAPE_LAUNCH_OUTWARD : 0u),
```

### Checkpoint 4: five shapes

Build, and start the fountain. In its panel, open the group **Shape**, and click the list
**Shape** in it. It does not open. Point at it, and ImGui says that there are two visible items
with the same ID. **Work it out:** ImGui makes an item's ID out of its name. Which two does it
mean?

<details>
<summary>Check your answer</summary>

The group and the list in it. Both are called "Shape", so for ImGui they are one and the same. The
group comes first, and takes every click for itself.

What stands behind `##` in a name belongs to the ID and is not shown. So in the line with
`combo("Shape"` write `"Shape##kind"`, and build again.

</details>

Now it opens.

- Choose **Disc**, and drag **Shape size (m)**. The foot of the fountain gets as wide as you like,
  and at 0 it is the old one again. **Alive** stays at the number that you wrote down. A shape
  moves the births, and nothing else.
- Set the three sliders as at checkpoint 2, and **Height (m)** to 2. Go through the shapes, and
  press **Reset**, in **Pool**, after each. **Which one is hollow?**
- Start the program anew, and choose **Disc**. **Predict** where the particles fly to if you tick
  **Launch outward**.

<details>
<summary>Check your answers</summary>

The **Sphere** is hollow. Births are only on its skin. The **Ball** and the **Box** are full.

From the disc they run outward over the floor, on all sides. It is flat, so the way from its
middle to any place on it is flat, too. After about a metre they come to rest, and a ring lies
on the floor.

</details>

If another shape makes no difference, `RecordCompute` still has a line "for now".

### A name for a whole look

For one ball you had to move four sliders. A look is a shape, a speed, a gravity, a size and
more, all chosen together. So you give such a set a name. That is a **preset**. It also says
where the camera stands, because a firework bursts 8 m above the ground, and Chapter 21's
camera does not look there.

In `ParticlesDemo.h`, below `#include <cstdint>`:

```cpp
#include <string_view>
```

as a block of its own above the comment `// What the panel edits`:

```cpp
// Chapter 54, section 2. Where an orbit camera looks: the target's height, how far away, and the
// pitch. The default is the constructor's, Chapter 21's.
struct ParticleFraming
{
    float targetHeight = 1.5f;     // metres
    float distance     = 14.0f;    // metres
    float pitchDegrees = -15.0f;
};
```

and below `SetSoftDistance`:

```cpp
    bool SetPreset(std::string_view name);              // applies one; false for a name the table does not have
    void Frame(const ParticleFraming& framing);  // Chapter 54: points the orbit camera
```

Then `ParticlesDemo.cpp`. Two blocks go between `using namespace vulkan_graphics;` and the
comment `// The shape and look combos' labels`. A preset has a name for the panel, one for the
command line, its settings, and its camera:

```cpp
// Chapter 54, section 2. A named set of the Shape, Emitter, Emission, Forces and Look settings,
// listing only what differs from ParticleSettings{}: that is Chapter 21's fountain, the first entry.
// The initializers follow the struct's order.
struct ParticlePreset
{
    const char*      label;      // the panel's combo
    const char*      name;       // --particle-preset
    ParticleSettings values;
    ParticleFraming  framing;    // where the camera looks, applied when the preset is picked
};
```

The table has all presets. Each says only what is different from the fountain, and so the
fountain says nothing. (C++ wants these names in the order of the struct.)

```cpp
static const ParticlePreset PRESETS[] = {
    { "Fountain (Chapter 21)", "fountain", ParticleSettings{} },
    // A disc of births that drifts up slowly, so the cloud still reads as a disc.
    { "Disc", "disc", ParticleSettings{
        .shapeKind = EMITTER_SHAPE_DISC, .shapeSize = 1.5f,
        .speed = 0.5f, .speedVariation = 0.3f, .spreadDegrees = 5.0f,
        .gravity = 0.2f,
        .startSize = 0.08f } },
    // A ball of births, every one leaving the centre: a dandelion head.
    { "Puff", "puff", ParticleSettings{
        .shapeKind = EMITTER_SHAPE_BALL, .shapeSize = 0.5f, .launchOutward = true,
        .emitRate = 2000.0f, .emitterHeight = 1.5f, .speed = 3.0f,
        .lifetime = 1.5f, .lifetimeVariation = 0.2f,
        .gravity = 1.0f, .drag = 1.5f,
        .startSize = 0.08f, .endSize = 0.02f } },
};
constexpr int PRESET_COUNT = static_cast<int>(std::size(PRESETS));
```

Two more blocks go below the assert for `SHAPE_LABELS`. The first turns the camera, as the
constructor did:

```cpp
// Points the orbit camera as a preset says, from the same side as the constructor.
void ParticlesDemo::Frame(const ParticleFraming& framing)
{
    m_controls.orbit.target   = glm::vec3(0.0f, framing.targetHeight, 0.0f);
    m_controls.orbit.distance = framing.distance;
    m_cameraTransform.rotation    = scene::rotationFromYawPitch({ .yaw   = glm::radians(20.0f),
                                                                  .pitch = glm::radians(framing.pitchDegrees) });
    m_cameraTransform.translation = m_controls.orbit.target
                                  - m_cameraTransform.Forward() * m_controls.orbit.distance;
}
```

The second takes a preset over. **Work it out:** which of your settings should a preset leave as
they are?

<details>
<summary>Check your answer</summary>

Those that belong to you and not to the look: whether the demo is paused, how large the pool is,
how soft particles meet the floor, and the wind.

</details>

```cpp
// Replaces the settings a preset names, its prewarm included. Paused, the pool, the soft distance
// and Chapter 52's wind belong to the person at the panel, not to a look.
static void applyPreset(ParticleSettings& settings, int index)
{
    ParticleSettings applied = PRESETS[index].values;
    applied.preset           = index;
    applied.softDistance     = settings.softDistance;
    applied.maxParticles     = settings.maxParticles;
    applied.paused           = settings.paused;
    applied.windEnabled      = settings.windEnabled;
    applied.windResponseRate = settings.windResponseRate;
    applied.windRadius       = settings.windRadius;
    applied.windLifetime     = settings.windLifetime;
    applied.windDrift        = settings.windDrift;
    settings = applied;
}

bool ParticlesDemo::SetPreset(std::string_view name)
{
    for (int i = 0; i < PRESET_COUNT; ++i)
    {
        if (name == PRESETS[i].name)
        {
            applyPreset(m_settings, i);
            Frame(PRESETS[i].framing);
            m_resetRequested = true;
            return true;
        }
    }
    return false;
}
```

**The panel** gets a list of them. It cannot turn the camera itself, so it tells its caller which
one was chosen. In place of the two lines of its signature:

```cpp
static bool drawParticlePanel(ParticleSettings& settings, const ParticleCounters& counters,
                              uint32_t drawnList, const ParticleTimings& timings, bool timed, WindSources& wind,
                              int& picked)
```

above the comment that begins with `// Little's law`, and with an empty line after it:

```cpp
        // Chapter 54: a preset replaces the groups below it, and starts the pool clean.
        if (pf::debug_panels::beginCombo("Preset", PRESETS[settings.preset].label))
        {
            for (int preset = 0; preset < PRESET_COUNT; ++preset)
            {
                if (ImGui::Selectable(PRESETS[preset].label, preset == settings.preset))
                {
                    applyPreset(settings, preset);   // choosing the current one restores it
                    picked = preset;
                    reset = true;
                }
            }
            ImGui::EndCombo();
        }
```

and in `Update`, in place of the two lines that call the panel:

```cpp
    int picked = -1;   // the preset chosen in the panel this frame, if any
    m_resetRequested |= drawParticlePanel(m_settings, m_latest, m_latestList, m_timings,
                                          m_queryPool != VK_NULL_HANDLE, m_windSources, picked);
    if (picked >= 0) { Frame(PRESETS[picked].framing); }
```

**A flag** lets the program begin with a preset. In `Main.cpp`, below the member `softDistance`:

```cpp
    std::string                       particlePreset;   // Chapter 54: empty keeps the demo's own settings
```

below the branch for `--soft-distance`:

```cpp
        else if (key == "--particle-preset") { settings.particlePreset = value; }
```

and below the call of `SetSoftDistance`:

```cpp
    if (!settings.particlePreset.empty() && !static_cast<demos::particles::ParticlesDemo&>(*demoList.back()).SetPreset(settings.particlePreset))
    {
        Log::error(std::format("Unknown --particle-preset \"{}\"; see the Particles demo's Preset list.",
                               settings.particlePreset).c_str());
        renderer.shutdown(); window.shutdown(); return 1;
    }
```

### Checkpoint 5: a cloud, and a ball that lacks something

Build, and start each of them:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Particles --particle-preset disc
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Particles --particle-preset puff
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Particles --particle-preset fountain
```

**Disc:** a flat cloud, 3 m across and up to 0.7 m high. Each particle in it rises for two seconds
and then sinks. (On the left is the fountain, for comparison. The picture was taken with
`--sky sun`.)

![Two frames side by side. Left: the default fountain, a bright narrow cone of sparks fanning out and falling into a wide scatter on the ground grid. Right: the Disc preset, a flat, dense, bright oval of sparks lying on the ground.](images/54-disc-vs-fountain.png)

Turn the camera away, and choose **Disc** in the list **Preset**. The pool begins anew, and the
camera is back in its place.

**Puff:** a ball of births, and everything flies away from its middle. It should be a dandelion.
**What is wrong with it?**

<details>
<summary>Check your answer</summary>

Nobody ever blows. It never bursts and it never ends, because its births come at a rate, 2,000 in
every second. It is a fountain in the shape of a ball. The next section is about that.

</details>

A name that is not in the table, such as `--particle-preset nope`, ends the program with a
message.

---

## 3. A clock for the effect

Chapter 21 asks for *rate × time* births in every frame. A rate cannot say *now*. A shell of a
firework is 3,000 particles in one instant, then nothing, and 1.5 seconds later the next one.

So the effect gets a **clock**. It runs from 0 to its **duration**, and begins again. On it stand
up to four **bursts**. Each is a time and a number of particles.

<a id="ch54-a-burst-is-a-crossing"></a>

### Attempt CH54-a-burst-is-a-crossing: a burst fires once per crossing

Frames are not equally long. The clock moves on by 17 ms, then by 16, and now and then by 100. A
burst is a point on the clock, and a step is a stretch of it, from *t0* to *t1*.

Find a rule that says how often a burst fires in one step. It has to be right in all these cases:

1. A step ends *exactly* on the burst, and the next one begins there.
2. The clock is 1.5 s long, with a burst at 0. A step goes from 1.49 s to 1.52 s.
3. It is the very first step, and there is a burst at 0.
4. A step of 3.5 s, on a clock of 1 s with a burst at 0.3 s. (Only a test does that.)
5. The clock does not begin again, and a step goes past its end.

Then write it as code: one small function, and the line that uses it.

**Acceptance:** go through the five cases with numbers. In each round of the clock every burst
fires once, whatever the steps are. Checkpoint 6 shows it, and at checkpoint 10 twelve checks of a
test try the hard cases.

**Transfer:** a burst stands exactly at the end, at 1.5 s on a clock of 1.5 s. When does it fire
if the clock begins again, and when if it does not?

<details>
<summary>Hint 1: a point and a stretch</summary>

Do both ends of the stretch belong to the step? Then a burst exactly at *t1* fires in this step
and in the next one. Does none of them? Then it never fires. So one end belongs to it, and one
does not.

</details>

<details>
<summary>Hint 2: do not look for the point, count</summary>

Let the time run on and never set it back. How often has a burst at *b* happened up to the time
*t*, on a clock that takes *D* seconds? Not at all before *b*. Once from *b* on. Twice from *b* +
*D* on. Look at this number at the beginning of a step, and at its end.

</details>

<details>
<summary>Hint 3: the first step, and the last</summary>

Before the very first step nothing has happened yet, whatever your function says for 0. And if
the clock does not begin again, the last step ends where the clock ends.

</details>

<details>
<summary>Worked solution: count, and take the difference</summary>

If *t* is never set back, a burst at *b* has happened ⌊(*t* − *b*) / *D*⌋ + 1 times from *b* on.
(⌊ ⌋ rounds down.) A step fires what this number gains from its beginning to its end. The
function begins a new file, `Source/PillowFort/Demos/Particles/EmissionSchedule.cpp`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 54: the effect clock - the rate's fractional carry, and bursts placed on a loop
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Particles/EmissionSchedule.cpp
#include "PillowFort/Demos/Particles/EmissionSchedule.h"

#include <algorithm>
#include <cmath>

namespace pf::demos::particles {

// File scope. How many times a burst at `burst` has happened by time `t`: its
// first at `burst`, then one every `duration` when looping.
static double crossings(double t, double burst, double duration, bool looping)
{
    if (t < burst) { return 0.0; }
    return looping ? std::floor((t - burst) / duration) + 1.0 : 1.0;
}
```

A step fires `crossings(end) - crossings(start)`. The five cases:

1. The number goes up *at b*. The step that ends there gains it. The next step has it already at
   its beginning, and gains nothing. So a step owns its end and not its beginning, which is
   written (*t0*, *t1*].
2. crossings(1.52) = 2 and crossings(1.49) = 1. It fires once. The end of a round is nothing
   special, because the time runs on.
3. crossings(0) is 1 already, so the burst would be lost. For the first step the number before
   it is taken as 0.
4. crossings(3.5) = ⌊3.2⌋ + 1 = 4. It fires four times: at 0.3, 1.3, 2.3 and 3.3.
5. Then the number is 1 from *b* on, for ever, and the step is cut at the end of the clock.

You could also give a step its beginning and not its end. That passes all five cases, too, and the
first step would need no rule of its own. But then a burst at the very end of a clock that does not
begin again never fires. So here a step owns its end, and the test wants it so.

So the question is not *is it time now?* but *what has happened since the last step?* That has the
same answer in fast frames and in slow ones.

**The transfer.** At the end of every round: at 1.5, 3 and 4.5 s. And if the clock does not begin
again, once, in its last step.

</details>

### The clock

It is a class of its own, and it knows nothing about Vulkan. Its header, `EmissionSchedule.h`,
stands beside the file that you have begun. First comes what the panel changes:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 54: the effect clock - the rate's fractional carry, and bursts placed on a loop
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Particles/EmissionSchedule.h
#pragma once

#include <array>
#include <cstdint>

namespace pf::demos::particles {

// A burst: `count` particles at `time` seconds into the effect. A count of zero
// is an unused slot.
struct EmissionBurst
{
    float time  = 0.0f;
    int   count = 0;
};

// What the panel edits. Bursts must lie inside [0, duration] to fire.
struct EmissionSettings
{
    static constexpr int MAX_BURSTS = 4;

    float                                duration = 1.0f;   // seconds; one loop of the clock
    bool                                 looping  = true;
    std::array<EmissionBurst, MAX_BURSTS> bursts{};
};
```

then, with an empty line between, the class. A step calls `Advance` and gets back how many
particles are to be born. It hands in the rate, too, and the fraction that Chapter 21 carries
from frame to frame:

```cpp
// The CPU's side of emission: a clock, and the births each step owes. Pure CPU,
// so a test can drive it with any sequence of steps.
class EmissionSchedule
{
public:
    void Play();                        // restart the clock at zero; the first step owns [0, t1]
    void Stop();                        // no more births; the living particles finish their lives
    bool IsPlaying() const { return m_playing && !m_finished; }
    bool IsFinished() const { return m_finished; }   // a non-looping effect reached its duration

    double   Time(const EmissionSettings& settings) const;   // seconds into the current loop
    uint64_t BurstsFired() const { return m_burstsFired; }

    // Advances the clock by `deltaSeconds` and returns the whole particles to
    // emit this step: the rate's share (its fraction carried in `carry`, as
    // Chapter 21's fountain did) plus every burst the step crosses. Bursts are
    // whole counts and never enter the carry.
    double Advance(const EmissionSettings& settings, double rate, double deltaSeconds, double& carry);

private:
    double   m_elapsed     = 0.0;    // seconds since Play; double, so a long run does not drift
    uint64_t m_burstsFired = 0;
    bool     m_playing     = true;   // a fresh effect plays
    bool     m_finished    = false;
    bool     m_atStart     = true;   // the next step is the first since Play
};

} // namespace pf::demos::particles
```

`EmissionSchedule.cpp` goes on with the start, the stop, and the time for the panel:

```cpp
void EmissionSchedule::Play()
{
    m_elapsed     = 0.0;
    m_burstsFired = 0;
    m_playing     = true;
    m_finished    = false;
    m_atStart     = true;
}

void EmissionSchedule::Stop()
{
    m_playing = false;
}

double EmissionSchedule::Time(const EmissionSettings& settings) const
{
    const double duration = settings.duration;
    return settings.looping ? std::fmod(m_elapsed, duration) : std::min(m_elapsed, duration);
}
```

and ends with `Advance`. It has three parts. The first cuts the last step of a clock that does
not begin again. The second is your rule. The third is Chapter 21's rate, for the time that the
step has spent inside of the effect:

```cpp
double EmissionSchedule::Advance(const EmissionSettings& settings, double rate, double deltaSeconds, double& carry)
{
    // The time this step spends inside the effect, and the bursts it crosses.
    double span        = 0.0;
    double burstBirths = 0.0;
    if (IsPlaying() && deltaSeconds > 0.0)
    {
        const double duration = settings.duration;
        const double start    = m_elapsed;
        double       end      = start + deltaSeconds;
        span                  = deltaSeconds;
        if (!settings.looping && end >= duration)
        {
            end        = std::max(start, duration);   // a clock already past the end stays put
            span       = end - start;
            m_finished = true;
        }

        // The step owns (start, end]; the first step after Play owns [0, end],
        // so a burst at time zero fires at once. A burst on a step's edge
        // belongs to the step it ends, and never to the next.
        for (const EmissionBurst& burst : settings.bursts)
        {
            if (burst.count <= 0 || burst.time > duration) { continue; }
            const double before = m_atStart ? 0.0 : crossings(start, burst.time, duration, settings.looping);
            const double fired  = crossings(end, burst.time, duration, settings.looping) - before;
            burstBirths   += fired * burst.count;
            m_burstsFired += static_cast<uint64_t>(fired);
        }
        m_elapsed = end;
        m_atStart = false;
    }

    // Chapter 21's rate: the product of two finite floats fits in double, and
    // the fraction is carried so that 4000 per second at 60 Hz averages 66.67.
    const double wanted = rate * span + carry;
    const double whole  = std::floor(wanted);
    carry               = wanted - whole;
    return whole + burstBirths;
}

} // namespace pf::demos::particles
```

A burst is a whole number, and it is added at the end. So it cannot disturb the fraction.

### Checkpoint 6: the clock alone

A clock needs no window. In `ParticlesDemo.h`, above the include of `WindSources.h`:

```cpp
#include "PillowFort/Demos/Particles/EmissionSchedule.h"
```

and, for now, at the beginning of `main` in `Main.cpp`:

```cpp
    if (argc == 1)   // for now: without any argument, the clock alone
    {
        demos::particles::EmissionSchedule       schedule;
        const demos::particles::EmissionSettings shells{ .duration = 1.5f, .bursts = { { { 0.0f, 3000 } } } };
        double seconds = 0.0;
        double carry   = 0.0;
        for (int step = 1; step <= 330; ++step)
        {
            const double dt = step == 185 ? 0.1 : 0.016;   // one long step among the short ones
            seconds += dt;
            const double births = schedule.Advance(shells, 0.0, dt, carry);
            if (births > 0.0) { Log::info(std::format("{:.3f} s: {:.0f} are born", seconds, births).c_str()); }
        }
        return 0;
    }
```

One shell every 1.5 seconds, steps of 16 ms, and one of them takes 100 ms. **Predict** the lines
that come. How many are there, and which times do they show?

Run `GenerateProjects.bat` for the two new files, build, and start the program *without*
`--demo`:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe
```

<details>
<summary>Check your answer</summary>

```text
[INFO] 0.016 s: 3000 are born
[INFO] 1.504 s: 3000 are born
[INFO] 3.044 s: 3000 are born
[INFO] 4.500 s: 3000 are born
```

The first fires at once, in the first step. The others come at 1.5, 3 and 4.5 seconds, each in
the step that has this time in it, and so a little late. Even the long step has lost none, and
none fires twice.

If the first line is missing, the very first step has no rule of its own yet.

</details>

Take these lines out of `main` again.

### Two effects that need it

The settings get the clock's numbers. In `ParticlesDemo.h`, as a block of its own above
`// Forces`:

```cpp
    // Emission (Chapter 54)
    EmissionSettings emission;          // the effect's clock and its bursts
```

and below the member `m_windSources` comes the clock itself:

```cpp
    EmissionSchedule      m_schedule;                 // Chapter 54: the clock; the carry above stays here
```

In `ParticlesDemo.cpp`, `RecordCompute` asks it. Its first eight lines go, from
`// This frame's emission` to the one that sets `m_emitCarry`. In their place:

```cpp
    // A reset restarts the effect's clock, so a burst at time zero fires on this frame.
    if (m_resetRequested)
    {
        m_schedule.Play();
    }

    // This step's emission, from the effect's clock: the rate's share, with its
    // fraction carried, plus the bursts this step crosses. Cap the nonnegative
    // whole count before converting to uint; the begin pass clamps it again to the free slots.
    const double births  = m_schedule.Advance(m_settings.emission, static_cast<double>(m_settings.emitRate),
                                              static_cast<double>(m_deltaTime), m_emitCarry);
    const double request = std::min(births, static_cast<double>(m_settings.maxParticles));
```

Now one puff every 2.5 seconds. In the table, in place of the old `Puff` and its comment:

```cpp
    // A ball of births, every one leaving the centre: a dandelion head, one burst a puff, each gone
    // before the next.
    { "Puff", "puff", ParticleSettings{
        .shapeKind = EMITTER_SHAPE_BALL, .shapeSize = 0.5f, .launchOutward = true,
        .emitRate = 0.0f, .emitterHeight = 1.5f, .speed = 3.0f,
        .lifetime = 1.5f, .lifetimeVariation = 0.2f,
        .emission = { .duration = 2.5f, .bursts = { { { 0.0f, 3000 } } } },
        .gravity = 1.0f, .drag = 1.5f,
        .startSize = 0.08f, .endSize = 0.02f } },
```

And a firework. **Work it out** before you open the fold. A shell bursts 8 m above the ground,
into 3,000 sparks that fly in all directions, and every 1.5 seconds there is another one. Which
settings need a new value for that, and what value?

<details>
<summary>Check your answer</summary>

The rate is 0, the height 8 and the spread 180 degrees. On a clock of 1.5 seconds stands a burst
of 3,000 at the time 0. The rest is taste.

It is the last entry of the table, and the first that says where the camera stands. You look up
at it from below, into the dark sky:

```cpp
    // A shell: 3,000 particles at once, every 1.5 s, in a ball.
    { "Firework", "firework", ParticleSettings{
        .emitRate = 0.0f, .emitterHeight = 8.0f, .speed = 6.0f, .speedVariation = 0.15f, .spreadDegrees = 180.0f,
        .lifetime = 1.3f, .lifetimeVariation = 0.2f,
        .emission = { .duration = 1.5f, .bursts = { { { 0.0f, 3000 } } } },
        .gravity = 4.0f, .drag = 1.0f },
      { 8.0f, 18.0f, 20.0f } },   // the shell hangs 8 m up: look level with it, from below, at the dark sky
```

</details>

### Checkpoint 7: the first shell

Build, and start it:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Particles --particle-preset firework
```

A ball of sparks bursts over your head and fades, and 1.5 seconds later comes the next. (It is
orange all over, like everything so far. Section 5 changes that.) If a steady stream comes in
place of a shell, the burst fires in every step.

**Work it out:** **Alive** jumps up by 3,000 with every shell. Before the next one it is down to
about 350. Why not to 0? A spark lives for 1.3 seconds, 20 percent more or less.

<details>
<summary>Check your answer</summary>

The lives are spread evenly from 1.04 to 1.56 seconds. The next shell comes after 1.5. The share
that lives longer is 0.06 / 0.52, or 11.5 percent. That is 346 of 3,000.

</details>

**One line on the panel is wrong now.** Behind **Alive** it says "expected about 0". Where does
the 0 come from? And when is that number right at all?

<details>
<summary>Check your answer</summary>

The panel multiplies the rate by the life, and the rate is 0 here.

The rule holds for a steady flow, in which as many are born as die. A burst has no such balance.
So the panel should give this number only if there is no burst and the clock begins again.

</details>

Start `puff` as well. Now it bursts (taken with `--sky sun`, too):

![Five frames in a row of one puff. A small bright ball of pale yellow-orange sparks grows into a larger sphere, thins out into scattered orange points, then fades to a faint ghost of the sphere.](images/54-puff-strip.png)

### The clock on the panel

First the wrong line. In the panel, everything from the comment `// Little's law` to the line
that prints `Alive` goes. In its place:

```cpp
        // Little's law: at equilibrium, alive = births per second x average lifetime. Only a
        // steady rate has an equilibrium: looping, with no burst to make the count swing.
        const bool steady = settings.emission.looping
            && std::none_of(settings.emission.bursts.begin(), settings.emission.bursts.end(),
                            [](const EmissionBurst& burst) { return burst.count > 0; });
        if (steady)
        {
            const float expected = std::min(settings.emitRate * settings.lifetime,
                                            static_cast<float>(settings.maxParticles));
            ImGui::Text("Alive     %u  (expected about %.0f)", counters.aliveCount[drawnList], expected);
        }
        else
        {
            ImGui::Text("Alive     %u", counters.aliveCount[drawnList]);
        }
```

A burst can stand no later than the end of its clock, and you can move that end. So its slider
has a limit that moves. ImGui holds a number to its limits first, and rounds it to two digits
afterwards. So the number can end up a little behind the limit. This brings it back. It is a
block of its own above the comment `// Section 7. Edits the settings`:

```cpp
// File scope. For what a clamped, guarded slider cannot hold: a range that moves, past which the
// slider's rounding can step, and the colour editors, which keep a typed 300. This puts any value
// outside [low, high], NaN included, back inside: NaN and anything below go to low.
static void keepInRange(float& value, float low, float high)
{
    value = value >= low ? std::min(value, high) : low;
}
```

The new group is a block of its own above `if (ImGui::CollapsingHeader("Forces"))`:

```cpp
        if (ImGui::CollapsingHeader("Emission"))
        {
            EmissionSettings& emission = settings.emission;
            pf::debug_panels::sliderFloat("Duration (s)", &emission.duration, 0.1f, 30.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
            pf::debug_panels::checkbox("Looping", &emission.looping);
            if (ImGui::Button("Play")) { schedule.Play(); }
            ImGui::SameLine();
            if (ImGui::Button("Stop")) { schedule.Stop(); }
            ImGui::Text("Effect time %.2f s  (%s)", schedule.Time(emission),
                        schedule.IsFinished() ? "finished" : schedule.IsPlaying() ? "playing" : "stopped");
            ImGui::Text("Bursts fired %llu", static_cast<unsigned long long>(schedule.BurstsFired()));
            ImGui::TextDisabled("A burst is a time on the clock and a count; zero is unused.");
            for (int i = 0; i < EmissionSettings::MAX_BURSTS; ++i)
            {
                ImGui::PushID(i);
                // On an edit only: a burst left beyond a shortened duration stays there, and Advance skips it.
                if (pf::debug_panels::sliderFloat("Burst time (s)", &emission.bursts[i].time, 0.0f, emission.duration, "%.2f",
                                                  ImGuiSliderFlags_AlwaysClamp))
                {
                    keepInRange(emission.bursts[i].time, 0.0f, emission.duration);
                }
                pf::debug_panels::sliderInt("Burst count", &emission.bursts[i].count, 0, 1 << 16, "%d",
                                            ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
                ImGui::PopID();
            }
        }
```

(If you make the clock shorter, a burst behind its new end stays where it is, and `Advance`
leaves it out.)

The panel must get the clock for that. Its signature, in place of the old one:

```cpp
static bool drawParticlePanel(ParticleSettings& settings, const ParticleCounters& counters,
                              uint32_t drawnList, const ParticleTimings& timings, bool timed, WindSources& wind,
                              EmissionSchedule& schedule, int& picked)
```

and its call in `Update`, in place of the old one:

```cpp
    int picked = -1;   // the preset chosen in the panel this frame, if any
    m_resetRequested |= drawParticlePanel(m_settings, m_latest, m_latestList, m_timings,
                                          m_queryPool != VK_NULL_HANDLE, m_windSources, m_schedule, picked);
    if (picked >= 0) { Frame(PRESETS[picked].framing); }
```

### Checkpoint 8: stop, play, and a pool that is too small

Build, start `firework` again, and open **Emission**.

- **Bursts fired** goes up by one with every shell. **Stop**: the last shell fades, and no other
  comes. **Play**: there is one at once.
- After a few shells, untick **Looping**. **Predict** what the line with **Effect time** says, and
  what **Play** does then.
- **Predict:** in **Pool**, set **Max particles** to 2,048. (Hold Ctrl, click the slider, and
  type.) A shell wants 3,000. What becomes of the rest? And why is the second shell smaller than
  the first?

<details>
<summary>Check your answers</summary>

**Looping.** The line says "finished" at once, because the clock is past its end already. **Play**
gives one shell. After 1.5 seconds it says "finished" again, and nothing more comes.

**The pool.** The rest is never born. The CPU asks for no more than the pool can hold, and the
begin pass gives no more than there are free slots (Chapter 21, section 3). Nothing waits in a
queue. The first shell fills the pool: 2,048 alive, none free. When the next one comes, more than
200 sparks of the last still have their slots (checkpoint 7), and it gets only the free ones. For a
moment the pool is nearly full. Then the old sparks die, and for about a second **Alive** stays near
1,830, and **Free** near 220.

</details>

Set **Max particles** back to 65,536.

---

## 4. Starting full

Choose **Fountain** in the list, press **Reset**, and watch. It takes four seconds until it looks
like itself. A campfire that you come upon has been burning for hours.

You cannot wait for these seconds. But the graphics card can work them out before the first
picture: 240 steps of the simulation, one after the other, in the command buffer of a single
frame. This is called **prewarm**.

> **Jump:** until now a frame was a step. From here on one frame can hold many. The graphics card
> does not know what a frame is. It gets a list of commands and works through it. So for each
> command ask whether it belongs to a *step*, or to the *frame*.

<a id="ch54-prewarm-to-equilibrium"></a>

### Attempt CH54-prewarm-to-equilibrium: a reset that starts full

After a reset, `RecordCompute` is to record many steps, and then the frame's own. Open the one
that you have. In its order, it does this:

- ask the clock how many are to be born;
- push the constants, with the number of the frame in them;
- bind the two descriptor sets;
- the return trip: the barrier at the beginning;
- reset, if someone has asked for it;
- begin, emit, simulate, end, each with its barrier;
- write two timestamps in between, 1 and 2;
- copy the counters for the panel;
- make the other list the current one.

Sort them on paper. What belongs to *every step*? What only to the *first* step, what only to the
*last*, and what comes *once, after all of them*?

**Acceptance:** for each part you can say what would go wrong in another place. Then compare with
the table in the worked solution, and do checkpoint 9.

**Transfer:** you give **Firework** 4 seconds of prewarm. How many shells have burst before the
first picture, and what do you see in it?

<details>
<summary>Hint 1: what the second step reads</summary>

It reads what the first one has written: the particles, the lists, the counters. Which barrier
stood between one frame and the next for that?

</details>

<details>
<summary>Hint 2: what the number of the frame is for</summary>

It is the seed of the random numbers. What if two steps have the same?

</details>

<details>
<summary>Hint 3: what there is only one of</summary>

A timestamp's slot can be written once in a frame. The panel shows one set of counters. And a
pool that is emptied has lost what was in it.

</details>

<details>
<summary>Worked solution: one table</summary>

| Part | When | Why |
| --- | --- | --- |
| Ask the clock | Every step | Each step has its own stretch of time, with its own births and bursts |
| Push constants | Every step | The births and the current list are others each time |
| The number of the frame | Goes up with every step | With the same seed two steps would give birth to the same particles |
| Bind the sets | First step | They stay bound |
| The return trip | Every step | The second step reads and writes what the first has written. This barrier waits for compute shaders already |
| Reset | First step | It empties the pool. Later it would throw away the work of the steps before it |
| Begin, emit, simulate, end | Every step | They are the step |
| Two timestamps | Last step | A slot can be written only once in a frame. (So in this one frame, "begin/emit" on the panel holds the whole prewarm) |
| Copy the counters | Once, after all | The panel wants the last ones |
| The other list | Every step | What this step has written is what the next one reads |

**How many steps?** As many as it takes to have none longer than 1/60 second, which is what the
fountain is used to. *T* seconds are ⌈60 · *T*⌉ steps (⌈ ⌉ rounds up). For 4 seconds that is 240.

**The transfer.** Three: at 0, at 1.5 and at 3 seconds. You see the third, one second old and
nearly faded. The clock has run along with the steps.

</details>

### Many steps in one frame

In `ParticlesDemo.h`, below the setting `EmissionSettings emission;`:

```cpp
    float prewarmSeconds    = 0.0f;     // seconds simulated on the frame of a reset, so an effect starts full
```

and below the declaration of `RecordCompute`:

```cpp
    void RecordStep(VkCommandBuffer commandBuffer, uint32_t frameIndex, float deltaSeconds,   // Chapter 54: step
                    int step, int stepCount);                                                // of stepCount in the frame
```

In `ParticlesDemo.cpp`, as a block of its own above the comment
`// Chapter 54, section 2. A named set`, the limits. A fountain is full after 3.9 seconds, so
nobody needs more than 4:

```cpp
// Chapter 54, section 4. Prewarm runs a reset's first frame as many short steps: at most 60 a
// second of effect time, and the panel's slider stops at MAX_PREWARM_SECONDS.
static constexpr float MAX_PREWARM_SECONDS      = 4.0f;
static constexpr float PREWARM_STEPS_PER_SECOND = 60.0f;
```

In the group **Emission**, below the checkbox "Looping":

```cpp
            pf::debug_panels::sliderFloat("Prewarm (s)", &settings.prewarmSeconds, 0.0f, MAX_PREWARM_SECONDS, "%.1f",
                                          ImGuiSliderFlags_AlwaysClamp);
            ImGui::TextDisabled("After a reset, simulate this long before the first frame is drawn.");
```

In `Record`, above the check of `m_deltaTime`. A preset could bring in any number, and this one
says how long a command buffer gets. (Why is it not `x < 0 || x > MAX`? A NaN is neither, and
would get through.)

```cpp
    if (!(m_settings.prewarmSeconds >= 0.0f && m_settings.prewarmSeconds <= MAX_PREWARM_SECONDS))
    {
        return InitializationResult::failure("Particle prewarm must be finite and in [0,MAX_PREWARM_SECONDS] seconds.");
    }
```

Now the old `RecordCompute` goes, all of it, and two functions take its place. The first is the
frame: it counts the steps, and copies the counters at the end. The second is one step. Look for
the parts that you have sorted, and for `firstInFrame` and `lastInFrame`. (With no prewarm there
is one step, and the commands are the same as Chapter 21's, in the same order.)

```cpp
void ParticlesDemo::RecordCompute(VkCommandBuffer commandBuffer, uint32_t frameIndex)
{
    // A reset restarts the effect's clock, so a burst at time zero fires on this frame. It also
    // starts the pool full: the prewarm's steps run first, in this same command buffer. The GPU
    // knows no frames, only commands in order, so many steps are just many step recordings.
    int prewarmSteps = 0;
    if (m_resetRequested)
    {
        m_schedule.Play();
        prewarmSteps = static_cast<int>(std::ceil(m_settings.prewarmSeconds * PREWARM_STEPS_PER_SECOND));
    }
    const float prewarmStep = prewarmSteps > 0 ? m_settings.prewarmSeconds / static_cast<float>(prewarmSteps) : 0.0f;

    // The wind set is bound once, in the frame's first step, and the sources advance once a
    // frame (Update), so every prewarm step reads the frame's wind: prewarm is wind-frozen.
    const int stepCount = prewarmSteps + 1;   // the prewarm's, then the frame's own
    for (int step = 0; step < stepCount; ++step)
    {
        RecordStep(commandBuffer, frameIndex, step < prewarmSteps ? prewarmStep : m_deltaTime, step, stepCount);
    }

    // 7. Chapter 20 section 9: the counters, out to this slot's readback buffer.
    const VkBufferCopy region{ .size = sizeof(ParticleCounters) };
    vkCmdCopyBuffer(commandBuffer, m_counters.buffer, m_readback[frameIndex].buffer, 1, &region);
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    m_readbackPending[frameIndex] = true;
    m_readbackList[frameIndex]    = m_currentList;   // the list the last step's simulate filled
}

void ParticlesDemo::RecordStep(VkCommandBuffer commandBuffer, uint32_t frameIndex, float deltaSeconds,
                               int step, int stepCount)
{
    const bool firstInFrame = step == 0;
    const bool lastInFrame  = step == stepCount - 1;

    // This step's emission, from the effect's clock: the rate's share, with its
    // fraction carried, plus the bursts this step crosses. Cap the nonnegative
    // whole count before converting to uint; the begin pass clamps it again to the free slots.
    const double births  = m_schedule.Advance(m_settings.emission, static_cast<double>(m_settings.emitRate),
                                              static_cast<double>(deltaSeconds), m_emitCarry);
    const double request = std::min(births, static_cast<double>(m_settings.maxParticles));

    const uint32_t current = m_currentList;
    const float    spread  = glm::radians(m_settings.spreadDegrees);
    const ParticleSimulation simulation{
        .emitterPosition   = glm::vec4(0.0f, m_settings.emitterHeight, 0.0f,
                                                  (static_cast<uint32_t>(m_settings.shapeKind) & EMITTER_SHAPE_KIND_MASK) == EMITTER_SHAPE_POINT ? 0.0f : m_settings.shapeSize),
        .gravity           = glm::vec4(0.0f, -m_settings.gravity, 0.0f, m_settings.drag),
        .deltaTime         = deltaSeconds,
        .speed             = m_settings.speed,
        .speedVariation    = m_settings.speedVariation,
        .spreadAngle       = spread,
        .lifetime          = m_settings.lifetime,
        .lifetimeVariation = m_settings.lifetimeVariation,
        .groundHeight      = 0.0f,
        .restitution       = m_settings.restitution,
        .friction          = m_settings.friction,
        .emitRequest       = static_cast<uint32_t>(request),
        .frameNumber       = m_frameNumber++,   // once per step: it seeds the births
        .currentList       = current,
        .maxParticles      = static_cast<uint32_t>(m_settings.maxParticles),
        .windSourceCount   = m_settings.windEnabled ? m_windSources.Count() : 0u,
        .windResponseRate  = m_settings.windResponseRate,
        .emitterShape      = (static_cast<uint32_t>(m_settings.shapeKind) & EMITTER_SHAPE_KIND_MASK)
                           | (m_settings.launchOutward ? EMITTER_SHAPE_LAUNCH_OUTWARD : 0u),
    };
    vkCmdPushConstants(commandBuffer, m_computeLayout, VK_SHADER_STAGE_COMPUTE_BIT,
                       0, sizeof(simulation), &simulation);
    if (firstInFrame)
    {
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_computeLayout,
                                0, 1, &m_set, 0, nullptr);
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_computeLayout,
                                1, 1, &m_windSets[frameIndex], 0, nullptr);
    }

    // 1. The return trip. The draw read the indirect arguments and the particles, the
    //    readback copy read the counters, and the compute passes wrote all of it. This
    //    step's compute writes them again. The same barrier opens every step after the
    //    frame's first, where the previous step's passes are the readers and writers.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT
                      | VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // 2. Reset, when asked: every slot free, both alive lists empty. It belongs to the
    //    frame's first step, because the reset pass reads the pool size from its push constants.
    if (firstInFrame && m_resetRequested)
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_resetPipeline);
        vkCmdDispatch(commandBuffer, groupCount(simulation.maxParticles, PARTICLE_GROUP_SIZE), 1, 1);
        computeToComputeBarrier(commandBuffer);
        m_resetRequested = false;
        m_emitCarry      = 0.0f;
    }

    // 3. Begin: one invocation writes this step's counts and dispatch sizes.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_beginPipeline);
    vkCmdDispatch(commandBuffer, 1, 1, 1);

    // Its writes are read two ways: as indirect arguments by the dispatches, and
    // as storage by their shaders.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT
                      | VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // 4. Emit, sized by the GPU. The timestamps bracket the frame's last step, so every
    //    slot is written once a frame whatever the prewarm.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_emitPipeline);
    vkCmdDispatchIndirect(commandBuffer, m_indirect.buffer, offsetof(ParticleIndirect, emit));
    computeToComputeBarrier(commandBuffer);
    if (lastInFrame) { WriteTimestamp(commandBuffer, frameIndex, 1); }

    // 5. Simulate, sized by the GPU: everything alive, new particles included.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_simulatePipeline);
    vkCmdDispatchIndirect(commandBuffer, m_indirect.buffer, offsetof(ParticleIndirect, simulate));
    computeToComputeBarrier(commandBuffer);
    if (lastInFrame) { WriteTimestamp(commandBuffer, frameIndex, 2); }

    // 6. End: one invocation turns the survivors' count into the draw's instance count.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_endPipeline);
    vkCmdDispatch(commandBuffer, 1, 1, 1);

    // Read three ways: the draw's arguments, the vertex shader's particles and
    // alive list, and the copy of the counters after the last step.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT
                      | VK_PIPELINE_STAGE_2_COPY_BIT,
                  VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT
                      | VK_ACCESS_2_TRANSFER_READ_BIT);

    // The survivors are in the other list now; the next step, or the next frame, starts from it.
    m_currentList = 1 - current;
}
```

(Chapter 52's wind stands still during a prewarm. It moves once in a frame, and all steps feel the
wind of the same moment.)

### How full is full?

The fountain gives birth to 4,000 in every second, and their lives are spread evenly from 2.1 to
3.9 seconds. **Work it out:** how many are alive in the first picture after 4 seconds of prewarm?
And after only 3? Draw it first. To the right goes the time since a particle's birth. Upwards
goes the share of those that are still alive.

<details>
<summary>Check your answers</summary>

Up to 2.1 seconds all of them are alive. From there the line falls evenly, and at 3.9 it is at 0.
The number of the living is the rate times the area under this line.

- **4 seconds** hold the whole area: a rectangle of 2.1, and a triangle of 1.8 × 1 / 2 = 0.9.
  Together that is 3, the mean life. 4,000 × 3 = 12,000.
- **3 seconds** cut it off at 3. There the line is at one half. Left are the 2.1, and a piece 0.9
  wide whose mean height is 0.75: 0.675. Together 2.775, so 11,100.

The missing 900 are those that would be more than 3 seconds old by now. Nobody has given birth to
them.

</details>

### Checkpoint 9: full at once

This time make a Debug build, because validation has something to say:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Debug /p:Platform=x64 /t:SandboxGame
if ($LASTEXITCODE -ne 0) { throw 'The game build failed.' }
& ./Build/Artifacts/Debug/SandboxGame/SandboxGame.exe --demo Particles
```

- In **Emission**, set **Prewarm (s)** to 4. In **Pool**, press **Reset**. The first picture is a
  whole fountain, and **Alive** is close to 12,000 at once.
- Set it to 3, and reset. **Alive** begins near 11,100, and climbs for about a second.
- **Is validation awake?** In `RecordStep`, put the first `memoryBarrier` into
  `if (firstInFrame) { ... }`. Reset with 4 seconds. The layer must report
  `SYNC-HAZARD-WRITE-AFTER-WRITE` at a `vkCmdDispatch`: the second step writes where the first has
  written, and nothing makes it wait. Put the barrier back, and there is silence. (If it says
  nothing at all, [Chapter 20, section 5](20-Compute-Fundamentals.md#5-barriers-between-dispatches)
  knows why.)
- **Predict:** what would the fountain look like if every step had the same seed? To see it, write
  `0u` in place of `m_frameNumber++` in `RecordStep`. (And put it back.)

<details>
<summary>Check your answer</summary>

Like 67 threads. A step gives birth to 66 or 67 particles, and each has a number. With the same
seed, number 5 of every step gets the same direction, the same speed and the same life. So they
all fly along the same way, one behind the other.

</details>

Are 240 steps in one frame too much? On an RTX 5090 they took 2.5 ms, and on a small graphics
card inside a processor 5 ms. That is one frame, after a reset.

Next in this chapter: [Part 2 — A look over a lifetime](ShapingAParticleEffectLook.md).
