# 56 — Everything Bends, page 2: a tree bends from its foot

**Chapter 56's pages:** [1. Section 1 — One front for the whole island](56-Everything-Bends.md) · **2. Section 2
— A tree bends from its foot** · [3. Part 2 — Every part attached, every view the same](EverythingBendsAttached.md) ·
[4. Parts 3 and 4 — Once a frame, and the clouds aloft](EverythingBendsOnceAFrame.md).

The gusts belong to the island now, and only the grass listens. On this page the trees learn
it: each one leans from its foot, with a spring of its own.

Your program has section 1 in it, and the supplied test stands at stage 1. Keep
`..\SandboxGame-before-56`: this page and the next two run it again. What you need to know
before stands at the top of [page 1](56-Everything-Bends.md).

## 2. A tree bends from its foot

First a second place to stand, in the middle of the oaks. In `HorizonDemo.cpp`, in place of
the line `constexpr std::array<View, 1> WIND_VIEWS{ {` and the one below it:

```cpp
// Section 2 adds "Wind wood": inside the oaks at 4 m, grass and ferns before them, their shadows on the ground.
constexpr std::array<View, 2> WIND_VIEWS{ {
    { "Wind edge", { 808.0f, -60.0f }, 2.5f, 180.0f, -2.0f },
    { "Wind wood", { -380.0f, 700.0f }, 4.0f, -35.0f, -3.0f },
```

<a id="checkpoint-6"></a>

### Checkpoint 6: three ways to move a tree

Before you think about the wind, move the trees somehow. All of them go through one small
vertex shader, `Shaders/Horizon/Leaf.vert.glsl`. Put these lines into its `main`, below the
one that begins with `vec4 world`:

```glsl
    // For now: a wind that no tree survives, 8 m to and fro.
    vec3  foot = instance.model[3].xyz;
    float push = 8.0 * sin(frame.time);
    world.x += push;
```

**Predict** what you will see. Then build, and start with `--demo Horizon --horizon-view
"Wind wood" --msaa 4`.

<details>
<summary>What you see</summary>

The whole wood slides over the ground, like pieces on a board. Every vertex moves by the
same distance, so the roots do, too. (Their shadows stay behind, and that is section 5's
business. The trees farther away than 490 m stand as well: they are pictures. Fly up above
the crowns to see it.)

</details>

So the foot has to stay, and the higher a point is, the farther it should go. Put this in
place of the last line, `world.x += push;`:

```glsl
    float s = max(world.y - foot.y, 0.0) / (12.0 * length(instance.model[1].xyz));   // 0 at the foot, 1 at the top of an oak
    world.x += push * s * s;
```

**Predict:** the roots stand still now. But what does the top of the tree do? Does it come
down when the tree leans over? The trunk is 12 m high. How far from the foot is its top,
when it has moved 8 m to the side?

<details>
<summary>What you see</summary>

The tops glide to and fro along a level line. They do not come down. So the top is √(12² +
8²) = 14.4 m from the foot now, and the trunk, which is curved, is longer still. The trees
are made of rubber.

</details>

A tree does not get longer. So pull each point back, straight towards the foot, until it is
as far from it as it was. This takes the place of the last line:

```glsl
    vec3 before = world.xyz - foot;
    world.x += push * s * s;
    vec3 after  = world.xyz - foot;
    world.xyz   = foot + after * (length(before) / max(length(after), 0.0001));
```

Now the tops swing on an arc, and come down when they lean. That is a tree.

> **Jump:** so a bend is not a slide and not a turn. It is two steps. First every point
> moves downwind, the farther the higher it is. (Such a move is called a *shear*. [Chapter
> 47, section 4](47-Grass-Representation-Handover.md#4-animate-derived-data) has one for the grass.) Because it grows with the *square* of the
> height, the trunk curves. Then every point goes back to its old distance from the foot.

Take all these lines out again. The rest of this page makes something better of them.

### What a tree answers

**Work it out:** push a clump of grass, and it swings 0.8 times in a second. Would an oak
swing faster or slower? And the gusts are 17 m apart and travel at 5.5 m/s. How much time is
between two of them? What would happen if the oak needed just as long for one swing?

<details>
<summary>Check your answer</summary>

Slower. A tall trunk is a soft spring with a heavy crown on it. This chapter takes 0.5
swings a second, so 2 seconds for one, and a damping of 0.3.

Between two gusts there are 3.1 seconds on average. If the oak needed 3 seconds as well,
each gust would push it in time with its own swing, like a child on a swing. With little
damping that would add up. With 0.3 only a seventh of a swing is left after one round, so
nothing adds up, and each gust is a push and a release.

</details>

A small plant is quicker: the number of swings grows with the root of (12 m / its height),
up to four times as many. And two trees side by side must not sway as one. So each gets a
strength and a pace of its own.

**How far away does it still move?** From 490 m on a tree is a picture ([Chapter 40, section
2](40-Forests-To-The-Horizon.md#2-exactly-one-owner)), and a picture does not bend. A tree that swings and then all at once stands still
would be seen. So between 400 and 450 m the motion fades out.

<details>
<summary>How large is that swing on the screen? (Chapter 37, section 5 once more)</summary>

At 450 m, with 1,080 lines and a lens of 60 degrees, one pixel is 2 · 450 · tan 30° / 1,080
= 0.48 m. In a full gust the top of an oak goes over by 0.8 m. That is one or two pixels,
and you give them up for a change that nobody sees.

</details>

### The header

One text for the shaders and for the test, as `GrassWindSource.h` was in Chapter 53. In
`Shaders/Include/`, create `PlantWindSource.h`. The first part holds the names that C++ and
GLSL do not share, the distances, and one function that you know: `plantFrontAnswer` looks
for the gusts and the ripples at one place, with the lines of the grass's shader. So a tree
feels what the grass at its foot feels.

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 56 section 2: a plant's trunk answer to the world wind's fronts and the root-pinned bend it drives, one
///         text for GLSL and for the CPU test
/// @copyright (C) Gary 2026
///========================================================
// Every function takes the frame's blocks and the camera as arguments, so a vertex stage, a compute stage and the test all
// call it with what they have (PlantWind.glsl passes `frame`'s). The front answer is Chapter 53's frontResponse, included
// unchanged; the lines that put a plant's foot into the fronts' frame are the grass kernel's, copied by hand (no C++ compiles
// the kernel, so nothing can compare the two copies: the test checks this header against its own hand copy).
#ifndef PF_PLANT_WIND_SOURCE_H
#define PF_PLANT_WIND_SOURCE_H

#include "../Grass/GrassWindSource.h"   // frontResponse, hash01, pcgHash and the front constants, Chapter 53's
#include "SharedShaderTypes.h"          // FrameData's blocks: WindFronts, PlantWind

#ifdef __cplusplus
#include <algorithm>
#include <cmath>
#include <glm/common.hpp>
#include <glm/exponential.hpp>
#include <glm/geometric.hpp>
#include <glm/glm.hpp>
namespace pf::plant_wind
{
using namespace pf::demos::grass;
using shared::PlantWind;
using shared::WindFronts;
using shared::uint;
using glm::clamp;
using glm::distance;
using glm::dot;
using glm::floatBitsToUint;
using glm::length;
using glm::max;
using glm::min;
using glm::normalize;
using glm::smoothstep;
using glm::vec2;
using glm::vec3;
using glm::vec4;
using std::abs;
using std::sqrt;
#define PF_PLANT_FUNCTION inline
#define PF_PLANT_OUT float&
#define PF_PLANT_CONST inline constexpr float   // constexpr in C++, so a static_assert can read it
#else
#define PF_PLANT_FUNCTION
#define PF_PLANT_OUT out float
#define PF_PLANT_CONST const float
#endif

// Where a plant stops answering, by its distance from the camera (metres, camera to foot): the trunk's motion fades out
// between these two, and past PLANT_CUT nothing is evaluated at all. The fade ends at 450 m because the far forest's
// hand-over to impostors (Chapter 40, TREE_MESH_ENTER) is at 490 m, where a tree becomes a picture that never bends. All
// three sit below it, and the build asserts it (HorizonDemo.cpp). Section 3 adds the branch's and the flutter's nearer ends.
PF_PLANT_CONST PLANT_TRUNK_FADE_START = 400.0f;
PF_PLANT_CONST PLANT_TRUNK_FADE_END   = 450.0f;
PF_PLANT_CONST PLANT_CUT              = 460.0f;

PF_PLANT_CONST PLANT_KNEE       = 9.0f;    // m/s: Chapter 53's drag knee, for a tree
PF_PLANT_CONST PLANT_LEAN_LIMIT = 0.3f;    // the soft stop on the lean, as a fraction of the height

// Chapter 53's saturating drag, as a function of a plant's wind speed: 0..1.
PF_PLANT_FUNCTION float plantDragBend(float windSpeed)
{
    const float pressure = (windSpeed / PLANT_KNEE) * (windSpeed / PLANT_KNEE);
    return pressure / (1.0f + pressure);
}

// The trunk's share of the wind at a distance: 1 near the camera, 0 past PLANT_TRUNK_FADE_END.
PF_PLANT_FUNCTION float plantTrunkFade(float distanceToFoot)
{
    return 1.0f - smoothstep(PLANT_TRUNK_FADE_START, PLANT_TRUNK_FADE_END, distanceToFoot);
}

// The gust layer's answer (and rippleWeight times the ripple layer's) at a plant's foot: the fronts' frame first, as the
// grass kernel builds it (along the wind, across it, the fronts' own travel taken off, the front speed floored), then
// frontResponse for each layer. 0 when the wind is calm or the gust size is 0.
PF_PLANT_FUNCTION float plantFrontAnswer(vec2 foot, float naturalFrequency, float dampingRatio, vec4 windDirection,
                                         vec4 windGust, WindFronts fronts, float rippleWeight)
{
    const float speed = windGust.z;
    if (windGust.y < 0.5f || speed <= 0.0f)
    {
        return 0.0f;
    }
    const vec2  along      = vec2(windDirection.x, windDirection.y);
    const vec2  across     = vec2(-along.y, along.x);
    const vec2  frontFrame = foot - fronts.frontSpeed * (vec2(windDirection.z, windDirection.w) + vec2(fronts.travelCorrectionX, fronts.travelCorrectionY));
    const float alongWind  = dot(frontFrame, along);
    const float acrossWind = dot(frontFrame, across);
    const float frontMetresPerSecond = max(fronts.frontSpeed * speed, MIN_FRONT_SPEED);
    const float zeta = clamp(dampingRatio, MIN_DAMPING, MAX_DAMPING);
    const float gust = frontResponse(alongWind, acrossWind, naturalFrequency, zeta, frontMetresPerSecond, 0.0f,
                                     max(fronts.gustSpacing, MIN_FRONT_METRES), fronts.gustJitter,
                                     max(fronts.gustCrestLength, MIN_FRONT_METRES), fronts.gustCrestBend, fronts.gustOccupancy,
                                     fronts.gustLengthMin, max(fronts.gustLengthMax, fronts.gustLengthMin),
                                     0.0f, fronts.frontSizeFloor, GUST_SALT).x;
    const float ripple = frontResponse(alongWind, acrossWind, naturalFrequency, zeta, frontMetresPerSecond, 0.0f,
                                       max(fronts.rippleSpacing, MIN_FRONT_METRES), fronts.rippleJitter,
                                       RIPPLE_CREST_LENGTH, RIPPLE_CREST_BEND, fronts.rippleOccupancy, RIPPLE_LENGTH_MIN,
                                       RIPPLE_LENGTH_MAX, fronts.rippleBaseline, fronts.frontSizeFloor, RIPPLE_SALT).x;
    return gust + rippleWeight * ripple;
}
```

It reads a block that `FrameData` does not have yet: how the plants answer. It is the same
for all of them, seven numbers and a spare one. In `SharedShaderTypes.h`, below the end of
`WindFronts`:

```cpp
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
```

`FrameData` gets it at its end, below `windFronts`. The second listing takes the place of
the assert with 512, and below the assert for the offset of `windFronts` stands
`static_assert(offsetof(FrameData, plantWind) == 512, "FrameData alignment drifted.");`

```cpp
    /* Chapter 56 section 2: how the plants answer them. All zero is rigid. */
    PlantWind  plantWind;   /* 512  32 bytes */
```

```cpp
    static_assert(sizeof(PlantWind) == 32, "PlantWind layout drifted.");
    static_assert(offsetof(PlantWind, rippleWeight) == 16 && offsetof(PlantWind, spare) == 28, "PlantWind alignment drifted.");
    static_assert(sizeof(FrameData) == 544, "FrameData layout drifted.");
```

(If all of it is zero, a plant is rigid. So every other demo stays as it is.)

<details>
<summary>Two of your tests know the size</summary>

In `WorldWindTests.cpp`, in place of the line with 512, and in
`RendererConvergenceTests.cpp`, in place of the two lines with 512:

```cpp
static_assert(sizeof(shared::FrameData) == 544, "FrameData must be 544 bytes from Chapter 56 section 2.");
```

```cpp
            check(sizeof(frame) == 544 && frame.haze == glm::vec4(0.0f) && frame.hazeSky == 0,
                  "FAIL: FrameData is 544 bytes (haze, wind, fronts and the plants' block) and its haze is off by default");
```

</details>

<a id="ch56-tree-bends"></a>

### Attempt CH56-tree-bends: a tree that leans from its foot

Write the three functions that the header still lacks, each with `PF_PLANT_FUNCTION` in front.

**`float plantTrunkLean(vec3 foot, float height, vec3 camera, vec4 windDirection, vec4
windGust, WindFronts fronts, PlantWind plant)`** says how far a tree leans, as a share of
its height. (`windGust.z` is the speed of the wind, and `windGust.x` how much faster a gust
is.)

- A steady part: `steadyLean` · drag. (`plantDragBend` gives you the drag for a speed.)
- And the gusts: `gustLean` · (the drag in a gust − the drag without one) · the answer of
  `plantFrontAnswer`.
- It swings `trunkFrequency` times in a second. A plant of less than 12 m does it more
  often, by the root of (12 m / its height), but never more than four times as often.
  (`plantFrontAnswer` wants radians in a second: times 2π.)
- Each tree has a strength between 0.7 and 1.3 for the gusts, and swings up to 15 % faster
  or slower. Take both from a hash of something that never changes while the tree stands.
- However hard it blows, a tree never leans by more than 0.3 of its height. But below that
  the limit should not be felt. (It also swings back past upright, so the number may be
  negative.)
- It is 0 for a height of 0, for a calm, if the four amounts of the block are 0
  (`steadyLean`, `gustLean`, `branchMetres` and `flutterMetres`), and where `plantTrunkFade`
  says so. (Calm means: no speed, or a gust size below 0.5 m.)

**`vec3 bendPlant(vec3 world, vec3 foot, float height, vec2 along, float tipMetres,
PF_PLANT_OUT s)`** is what you did at checkpoint 6. `s` is how far up the point is, from 0
to 1, and is handed back. Below the foot and above the height it stays at 0 and at 1.

**`vec3 bendNormal(vec3 normal, vec2 along, float height, float tipMetres, float s)`** turns
the normal with the surface. For the shear alone you can work it out on paper: how steep is
it at the height `s`? And what does that do to a normal? ([Chapter 11, section 13](11-Meshes.md#13-how-normals-move-the-normal-matrix) has
the rule.)

At its end the header is closed: three `#undef`s, the brace of the namespace for C++, and
the `#endif`s.

**Acceptance:** Checkpoint 7.

**Transfer:** Chapter 39 has walls of leaves, the leaf plates, and they are drawn with the
leaves of the oak and of the pine. Once these materials bend, what do the walls do? How do
they stay still, without a flag at every draw?

<details>
<summary>Hint 1: a stop that is not felt</summary>

With *q* = lean / 0.3: lean / ⁴√(1 + *q*⁴). For a small *q* the root is 1, and for a large
one it is *q*. Write it with multiplications and two square roots. GLSL does not say what
`pow` does with a negative number.

</details>

<details>
<summary>Hint 2: something that never changes</summary>

Where it stands. `floatBitsToUint(foot.x)` makes a number of it that `pcgHash` can take. The
place in the instance buffer would not do. It changes from frame to frame.

</details>

<details>
<summary>Hint 3: the slope of the shear</summary>

A point at the height *y* moves by `tip` · (*y* / *h*)². One step higher it moves by 2 ·
`tip` · *s* / *h* more. Call that *k*. Then the surface's own directions change by the
matrix [1, *k*; 0, 1], in (along the wind, up). A normal goes by its inverse, transposed.

</details>

<details>
<summary>Worked solution: three functions</summary>

```cpp
// The trunk's whole answer as a fraction of the plant's height: the fade times the soft-stopped lean. 0 for a rigid plant
// (no height), a calm wind, all four amounts at 0, or a plant past the trunk's fade. The plant's own gain, spread and
// frequency come from a hash of where it stands, never of an instance slot, which changes with the draw order.
PF_PLANT_FUNCTION float plantTrunkLean(vec3 foot, float height, vec3 camera, vec4 windDirection, vec4 windGust,
                                       WindFronts fronts, PlantWind plant)
{
    const float speed   = windGust.z;
    const float amounts = abs(plant.steadyLean) + abs(plant.gustLean) + abs(plant.branchMetres) + abs(plant.flutterMetres);
    if (height <= 0.0f || amounts == 0.0f || windGust.y < 0.5f || speed <= 0.0f)
    {
        return 0.0f;
    }
    const float fade = plantTrunkFade(distance(foot, camera));
    if (fade <= 0.0f)
    {
        return 0.0f;
    }
    const uint  seed  = pcgHash(floatBitsToUint(foot.x) * 747796405u ^ pcgHash(floatBitsToUint(foot.z) + 17u));
    const float gain  = mix(0.7f, 1.3f, float(seed >> 8u) * (1.0f / 16777216.0f));
    const float apart = float(pcgHash(seed + 1u) >> 8u) * (1.0f / 16777216.0f);
    // A small plant answers faster: the natural frequency rises as the square root of the height falls, to four times.
    const float naturalFrequency = 6.2831853f * plant.trunkFrequency * (1.0f + 0.15f * (2.0f * apart - 1.0f))
                                 * clamp(sqrt(12.0f / height), 1.0f, 4.0f);
    const float answer = plantFrontAnswer(vec2(foot.x, foot.z), naturalFrequency, plant.trunkDamping, windDirection, windGust,
                                          fronts, plant.rippleWeight);
    const float strength = windGust.x;
    const float steady   = plant.steadyLean * plantDragBend(speed);
    const float gustSpan = plant.gustLean * (plantDragBend(speed * (1.0f + strength)) - plantDragBend(speed));
    float       lean     = steady + gustSpan * gain * answer;
    // The soft stop: nearly the lean itself below the limit, none further past it. Written without pow, whose base GLSL
    // leaves undefined when negative, and an underdamped trunk rings back past upright: q^4 is q2 * q2.
    const float q  = lean / PLANT_LEAN_LIMIT;
    const float q2 = q * q;
    lean = lean / sqrt(sqrt(1.0f + q2 * q2));
    return fade * lean;
}

// A root-pinned shear: the point moves along the wind by tipMetres * s^2 (s: how far up the plant it is, 0..1), then is
// pulled back to its old distance from the foot: each point keeps its distance to the foot, not the curve's length, so a
// crown swings on an arc and does not stretch. The foot (s = 0) stays.
PF_PLANT_FUNCTION vec3 bendPlant(vec3 world, vec3 foot, float height, vec2 along, float tipMetres, PF_PLANT_OUT s)
{
    s = clamp((world.y - foot.y) / height, 0.0f, 1.0f);
    const vec3 moved  = world + vec3(along.x, 0.0f, along.y) * (tipMetres * s * s);
    const vec3 before = world - foot;
    const vec3 after  = moved - foot;
    return foot + after * (length(before) / max(length(after), 1.0e-4f));
}

// The normal of the sheared plant: the shear's slope is 2 * tip * s / height, and a normal tilts against it. This is the
// shear's exact inverse transpose; the pull-back's turn is left out, and it is first order in the lean, not small. Where s is
// clamped the true slope is 0; the code keeps it.
PF_PLANT_FUNCTION vec3 bendNormal(vec3 normal, vec2 along, float height, float tipMetres, float s)
{
    normal.y -= 2.0f * tipMetres / height * s * dot(along, vec2(normal.x, normal.z));
    return normalize(normal);
}

#undef PF_PLANT_FUNCTION
#undef PF_PLANT_OUT
#undef PF_PLANT_CONST
#ifdef __cplusplus
}
#endif
#endif
```

**The normal.** The inverse of [1, *k*; 0, 1] is [1, −*k*; 0, 1], and transposed [1, 0;
−*k*, 1]. So a normal (*a*, *u*) becomes (*a*, *u* − *k* · *a*), and that is the one line.
For a tree of 12 m whose top moves by 1 m, a normal that looks downwind at half its height
tips by 0.083, or 4.8 degrees.

That is right for the shear. The pull back to the old distance turns the surface once more,
and this is left out. It is not small: near the top of a tree that leans by 0.05 of its
height it would be 2.6 degrees, and at the stop 15. A leaf that looks straight up keeps its
normal, though the tree leans. The chapter lives with that.

**The transfer.** They would bend as well. Section 2 decides for each *material* whether it
bends. So the walls get copies of these two materials, and a copy has no wind. You will type
that before checkpoint 9.

</details>

### One height for each kind of tree

The functions want to know how tall a tree is. **Work it out:** an oak is one mesh with two
parts, bark and leaves, and each part has a material of its own. The leaves reach higher than
the bark. What goes wrong if each part uses its own height?

<details>
<summary>Check your answer</summary>

At the same place, bark and leaf would have another `s`, and so another bend. The leaves
would come off their twigs.

</details>

So all materials of a kind share one height, that of the whole mesh. A small header has
the rule. It knows nothing of Vulkan, and so the test can run it, too. In
`Source/PillowFort/Demos/Horizon/`, create `PlantWindTable.h`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 56 section 2: the rule that gives every material of a species one plant height, as a free function over
///         plain data, so Horizon's Setup and the supplied test run the same text
/// @copyright (C) Gary 2026
///========================================================
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <format>
#include <functional>
#include <map>
#include <string>

namespace pf::demos::horizon
{
/// What speciesWindHeight decided: one height for the species, and every material that takes it; or the reason it failed.
struct SpeciesWindHeight
{
    bool                        ok     = false;
    float                       height = 0.0f;   // metres in plant space; 0 when the species has no real material
    std::map<uint32_t, float>   materials;       // every material that takes it, with that height, by material index
    std::string                 error;           // set when ok is false
};

/// A species' materials must share one height, because the shadows and the lean pass read it as the plant's whichever
/// material a vertex has. `lod0` and `lod1` are the real levels: for each material they use, the tallest mesh that uses it
/// (in plant space, metres). The first material's height is the species'; any other more than 0.01 m from it is a data
/// error, and the failure names the two materials. `standIn` is the LOD2 stand-in's materials with their own meshes' heights:
/// it is a smaller shape by design (the oak's is 10.83 m against 12.13 m), so it is never measured, and each of its materials
/// that no real level uses takes the species' height, so its shadow leans with the tree.
inline SpeciesWindHeight speciesWindHeight(const std::string& species, const std::map<uint32_t, float>& lod0,
                                           const std::map<uint32_t, float>& lod1, const std::map<uint32_t, float>& standIn,
                                           const std::function<std::string(uint32_t)>& materialName)
{
    std::map<uint32_t, float> heights;
    for (const std::map<uint32_t, float>* level : { &lod0, &lod1 })
    {
        for (const auto& [material, height] : *level)
        {
            float& merged = heights[material];
            merged        = std::max(merged, height);
        }
    }
    SpeciesWindHeight result;
    const float       first = heights.empty() ? 0.0f : heights.begin()->second;
    for (const auto& [material, height] : heights)
    {
        if (std::abs(height - first) > 0.01f)
        {
            result.error = std::format(
                "{}'s materials do not share one height in plant space ({} is {:.3f} m, {} is {:.3f} m); the wind bends a plant by one height.",
                species, materialName(heights.begin()->first), first, materialName(material), height);
            return result;
        }
    }
    for (const auto& entry : standIn)
    {
        heights.try_emplace(entry.first, first);   // its own height, entry.second, is never read
    }
    result.ok     = true;
    result.height = first;
    for (const auto& entry : heights)
    {
        result.materials[entry.first] = first;
    }
    return result;
}

/// How much of its lean a plant material takes, at most 1: a gain above 1 would lean a crown past the bound section 4 derives,
/// and no plant takes more than the whole.
inline constexpr float PLANT_BEND_GAIN = 1.0f;
}   // namespace pf::demos::horizon
```

(The coarse tree that casts the shadows far away is smaller, by design. It is not measured,
and takes the height of the real one, so that its shadow leans as far. If two materials do
not agree by more than a centimetre, somebody has made a mistake in the scene, and the
program says so when it starts.)

<a id="checkpoint-7"></a>

### Checkpoint 7: 47 checks

Set the supplied test to the next stage:

```cpp
#define PF_TEST_STAGE 2   // raised in each section of Chapter 56
```

`PlantWindSource.h` and `PlantWindTable.h` are new, so generate. Build and run the five
tests with the commands of checkpoint 5. The supplied one ends with
`PASS: plant wind, stage 2 (47 checks)`. It has looked whether roots stay, whether a point
keeps its distance from the foot, whether a tree and a clump of grass at the same place get
the same answer to a gust, and whether anything leans that should not.

### The seven settings

Horizon owns the numbers. They are rows, like the fronts. (The last two are for section 3.)
In `HorizonDemo.h`, with `#include
"PillowFort/DebugPanels/SettingRows.h"` below the include of `CoastalArea.h`, this goes below `LOW_COARSE_CASTERS`:

```cpp
// Chapter 56 section 2: how the plants answer the world wind, as rows: the settings, and the PlantWind block each is packed
// into. The first five are the trunk's; the last two are section 3's, here so the block has all its numbers.
struct PlantWindSettings
{
    float trunkFrequency = 0.5f;    // Hz: an oak's own spring, slower than a clump of grass's 0.8
    float trunkDamping   = 0.3f;    // underdamped: each front is a push and a release
    float steadyLean     = 0.04f;   // fraction of its height at full drag (half of it at the 9 m/s knee)
    float gustLean       = 0.30f;   // fraction of its height per unit of drag rise, before gain and overshoot; the soft stop caps the lean at 0.3
    float rippleWeight   = 0.3f;    // how much of the ripple layer the trunk answers
    float branchMetres   = 0.15f;   // section 3
    float flutterMetres  = 0.03f;   // section 3
};

enum PlantWindGroup : int
{
    PLANT_WIND_RESPONSE
};

using PlantWindSetting = debug_panels::SettingRow<PlantWindSettings, shared::PlantWind, PlantWindGroup>;

// Designated, as the fronts' rows are. A typed value stays inside its range: a damping of 1 has no ringing to compute.
#define PF_PLANT_WIND_ROW(M, MIN, MAX, DECIMALS, LABEL) \
    { .name = #M, .member = &PlantWindSettings::M, .field = &shared::PlantWind::M, .range = { MIN, MAX }, .decimals = DECIMALS, \
      .label = LABEL, .group = PLANT_WIND_RESPONSE, .flags = debug_panels::SETTING_HOLDS }
inline constexpr auto PLANT_WIND_ROWS = std::to_array<PlantWindSetting>({
    PF_PLANT_WIND_ROW(trunkFrequency, 0.05f, 3.0f, 2, "Tree frequency (Hz)"),
    PF_PLANT_WIND_ROW(trunkDamping, 0.02f, 0.95f, 2, "Damping"),
    PF_PLANT_WIND_ROW(steadyLean, 0.0f, 0.5f, 3, "Steady lean"),
    PF_PLANT_WIND_ROW(gustLean, 0.0f, 1.0f, 3, "Gust lean"),
    PF_PLANT_WIND_ROW(rippleWeight, 0.0f, 2.0f, 2, "Ripple weight"),
    PF_PLANT_WIND_ROW(branchMetres, 0.0f, 1.0f, 3, "Branch sway (m)"),
    PF_PLANT_WIND_ROW(flutterMetres, 0.0f, 0.2f, 3, "Flutter (m)"),
});
static_assert(PLANT_WIND_ROWS.size() == 7, "one row per plant response setting");
static_assert(debug_panels::settingRowsValid(PLANT_WIND_ROWS));
#undef PF_PLANT_WIND_ROW
```

A switch for all of it, below `m_windGuide`, and its setter, below `SetWindFront`:

```cpp
    // Chapter 56 section 2: "Plants in the wind". Off, every plant run draws with Chapter 39's shaders and the block is zero.
    bool                               m_plantWindOn = true;
    PlantWindSettings                  m_plantWindSettings;
```

```cpp
    void SetPlantWind(bool enabled) { m_plantWindOn = enabled; }   // Chapter 56 section 2: --plant-wind 0|1
```

In `HorizonDemo.cpp`, `Record` fills the block below the line with `applyWorldWind`:

```cpp
    // Chapter 56 section 2: how the plants answer it; with the switch off every amount is 0, which is rigid.
    if (m_plantWindOn) { debug_panels::packSettingRows(PLANT_WIND_ROWS, m_plantWindSettings, frameData.plantWind, true); }
```

And in `DrawWindControls`, in place of the line `ImGui::TextWrapped("Trees, understory, far
forest: nothing yet");`:

```cpp
    ImGui::TextWrapped("Trees: the same fronts (Plants in the wind); understory, far forest: nothing yet");
    // Chapter 56 section 2: how the plants answer it. Off, every plant draws with Chapter 39's shaders and the block is 0.
    if (ImGui::TreeNode("Plants in the wind"))
    {
        debug_panels::checkbox("Plants in the wind", &m_plantWindOn);
        debug_panels::drawSettingRows(PLANT_WIND_ROWS, PLANT_WIND_RESPONSE, m_plantWindSettings);
        ImGui::TreePop();
    }
```

The shaders call the functions through a small file that hands over what `frame` holds. In
`Shaders/Include/`, create `PlantWind.glsl`:

```glsl
// Shaders/Include/PlantWind.glsl - Chapter 56 section 2: a plant bends on the world wind's fronts, from its foot.
// An include, not a stage. The including shader says #extension GL_GOOGLE_include_directive : require, then
// #include "FrameBlock.glsl" (for `frame`) first. PlantWindSource.h holds the functions over arguments, so the test runs
// the same text; this file only hands them what `frame` holds.
#ifndef PF_PLANT_WIND_GLSL
#define PF_PLANT_WIND_GLSL

#include "PlantWindSource.h"

// A vertex of a plant standing at `foot`, `height` metres tall in the world (its plant-space height times its own scale),
// answering the wind with `bend` (0..1) of the lean. Returns the moved point and corrects `normal`. A plant that stands
// still (no height or bend), a wind that is calm, a plant with no amounts and one past PLANT_CUT all return `world`.
vec3 plantWind(vec3 world, inout vec3 normal, vec3 foot, float height, float bend)
{
    PlantWind plant   = frame.plantWind;
    float     amounts = abs(plant.steadyLean) + abs(plant.gustLean) + abs(plant.branchMetres) + abs(plant.flutterMetres);
    if (height <= 0.0 || bend <= 0.0 || amounts == 0.0 || frame.windGust.y < 0.5 || frame.windGust.z <= 0.0)
    {
        return world;
    }
    if (distance(foot, frame.cameraPosition.xyz) >= PLANT_CUT)   // a per-plant value
    {
        return world;
    }
    vec2  along     = frame.windDirection.xy;
    float tipMetres = height * bend * plantTrunkLean(foot, height, frame.cameraPosition.xyz, frame.windDirection,
                                                     frame.windGust, frame.windFronts, plant);
    float s;
    vec3  moved = bendPlant(world, foot, height, along, tipMetres, s);
    normal      = bendNormal(normal, along, height, tipMetres, s);
    return moved;
}

#endif
```

<a id="checkpoint-8"></a>

### Checkpoint 8: the gust reaches the trees

You are a few lines away from seeing it. In `Leaf.vert.glsl`, below the include of
`FrameBlock.glsl`:

```glsl
#include "PlantWind.glsl"   // for now
```

and in `main`, in place of the two lines that set `worldPosition` and `worldNormal`:

```glsl
    // For now: every plant is 12 m tall, times its own scale.
    vec3 normal   = instance.normalMatrix * inNormal;
    world.xyz     = plantWind(world.xyz, normal, instance.model[3].xyz, 12.0 * length(instance.model[1].xyz), 1.0);
    worldPosition = world.xyz;
    worldNormal   = normal;
```

Build, and go back to where you began, `--horizon-view "Wind edge"`. A gust comes over the
grass, and runs into the wood, and the oaks lean, one after the other. (Look at their tops.
They go over by half a metre.) Each swings back past upright, and comes to rest.

Open **Wind** and **Plants in the wind**. Pull **Gust lean** up and down, and then **Tree
frequency (Hz)**. What does an oak look like that swings three times in a second?
(Ctrl+click and type 0.5 to go back.)

**Work it out:** three things are not right yet, though you hardly see them. What about the
height? What does a program pay that has the switch off? And what happens to the leaf
plates?

<details>
<summary>Check your answer</summary>

Not every tree is 12 m tall. A pine has 14. With the switch off nothing leans, but every
vertex of every tree still walks through the wind's code to find that out. And whatever uses
this shader bends, the plates as well.

</details>

Take these lines out again. What follows says the same properly: a number for each material,
and a second pipeline for those that bend.

### A number for each material

Three numbers belong to a material and not to the frame: its height, how much of the lean it
takes, and one for section 3. `FlatDraw` still has three free words, and the leaf pipelines
push it for every run anyway. In `HorizonTypes.h`, in place of `padding0` to `padding2`:

```cpp
    uint windHeightBits;    /* 36  Chapter 56 section 2: the run's plant height in plant space, metres, as float bits (read with
                                  uintBitsToFloat); 0 is rigid. Only the wind pipelines' vertex stage reads it. These three
                                  words stay uint, as ShadowDrawData's do, so no base shader's code changes (Release byte
                                  for byte; Debug once its names are stripped) */
    uint windBendBits;      /* 40  the share of the lean this material takes, 0..1, as float bits */
    uint windFlutterBits;   /* 44  section 3: 1 for a leaf card, 0 for bark, as float bits; nothing reads it yet */
```

`SceneRenderer` keeps a table, one entry for each material, all zero at first. In
`SceneRenderer.h`, below `MaterialCount()`, and below `m_gpuMaterials`; and in
`SceneRenderer.cpp`, in `Shutdown`, below `m_materials.clear();`:

```cpp
    // Chapter 56 section 2: how a material's parts answer the world wind: x its height in plant space (metres), y the share of
    // the lean it takes (0..1), z its leaf cards' flutter (0 or 1; section 3 reads it). The demo that draws bending plants
    // fills it once and pushes a run's numbers when it binds the run. Zero, the default, is rigid, so no other demo changes.
    void SetMaterialWind(uint32_t material, glm::vec3 wind)
    {
        if (m_materialWind.size() <= material) { m_materialWind.resize(material + 1, glm::vec3(0.0f)); }
        m_materialWind[material] = wind;
    }
    glm::vec3 MaterialWind(uint32_t material) const { return material < m_materialWind.size() ? m_materialWind[material] : glm::vec3(0.0f); }
```

```cpp
    std::vector<glm::vec3>         m_materialWind;               // Chapter 56 section 2: SetMaterialWind's, by material
```

```cpp
    m_materialWind.clear();       // Chapter 56 section 2: the demo registers the wind table again after Initialize
```

Horizon fills it once. In `HorizonDemo.cpp` the first include goes below that of
`HorizonDemo.h`, and the second below that of `HorizonTypes.h`. `#include <map>` goes below
`#include <limits>`:

```cpp
#include "PillowFort/Demos/Horizon/PlantWindTable.h"   // Chapter 56 section 2: speciesWindHeight
```

```cpp
#include "PlantWindSource.h"          // Chapter 56 section 2: PLANT_CUT, the wind's distance rules
```

This goes below `RegisterProps`, and its call into `Setup`, below that of `RegisterProps()`:

<details>
<summary><code>RegisterPlantWind</code>: measure each kind, and fill the table</summary>

```cpp
// Chapter 56 section 2: the trunk's fade and the cut end below the handover to impostors, where a tree is a picture that never
// bends (Chapter 40's 490 m): a plant that would bend is always a mesh.
static_assert(plant_wind::PLANT_TRUNK_FADE_END < plant_wind::PLANT_CUT && plant_wind::PLANT_CUT < TREE_MESH_ENTER,
              "the wind's fade and cut must end before the handover to impostors");

// Chapter 56 section 2: the wind table. For each species, the height in plant space of every material its two real levels
// (LOD0 and LOD1) use (the tallest mesh that uses it): a species' bark and leaf must share one height, because section 5's
// shadows and the lean pass read it as the plant's, whichever material a vertex has. The heights come from the scene's
// meshes, so a mismatch is a data error: Setup fails and says which species. The LOD2 stand-in is a smaller shape by design
// (the oak's is 10.83 m against 12.13 m), so it is not measured: its materials take the species' height, and its shadow leans
// with the tree. Flutter is 0 until section 3.
InitializationResult HorizonDemo::RegisterPlantWind()
{
    if (!m_props.PlantsLoaded())
    {
        return InitializationResult::success();
    }
    static_assert(PLANT_BEND_GAIN <= 1.0f, "a bend gain above 1 leans past section 4's bound");
    const scene::Scene& world = m_props.World();
    for (const char* species : { "OakTree", "PineTree", "Fern", "Flower", "Bush" })
    {
        std::array<uint32_t, 3> meshes{};
        if (!m_props.PlantMeshes(species, meshes))
        {
            continue;
        }
        // By scene material: the tallest mesh of the level that uses it.
        const auto heightsOf = [&](uint32_t mesh) {
            std::map<uint32_t, float> byMaterial;
            const scene::Mesh&        source = world.GetMesh(mesh);
            for (const scene::Submesh& submesh : source.data.submeshes)
            {
                float& height = byMaterial[submesh.materialIndex];
                height        = std::max(height, source.bounds.max.y);
            }
            return byMaterial;
        };
        const SpeciesWindHeight table = speciesWindHeight(
            species, heightsOf(meshes[0]), heightsOf(meshes[1]), heightsOf(meshes[2]),
            [&](uint32_t material) { return world.GetMaterial(material).name; });
        if (!table.ok)
        {
            return InitializationResult::failure(table.error);
        }
        for (const auto& entry : table.materials)
        {
            const uint32_t material = entry.first;
            m_sceneRenderer.SetMaterialWind(material, glm::vec3(table.height, PLANT_BEND_GAIN, 0.0f));
            Log::info(std::format("Horizon wind: {} height {:.2f} m (plant space).", world.GetMaterial(material).name, table.height).c_str());
        }
    }
    return InitializationResult::success();
}
```

```cpp
    if (auto result = RegisterPlantWind(); !result) { return result; }   // Chapter 56 section 2
```

</details>

### A second pipeline from the same text

**Work it out:** the bend could stand in `Leaf.vert.glsl`, behind an `if`. What would that
cost a tree that does not bend? And how would you show that the picture without wind is the
old one, on every graphics card?

<details>
<summary>Check your answer</summary>

Every vertex of a calm tree would still carry the wind's code. And that the picture is the
same you could only show by comparing pictures, on one graphics card after the other.

With a second shader the old one keeps its code, line for line. A run whose material bends
takes the new one, and all others take the old. It costs nothing to choose, because
`BindLeafRun` binds a pipeline for each run already.

</details>

But two copies of a shader drift apart. So there is one text, and two files that include it.
The one for the wind defines `PF_PLANT_WIND` first. In `Shaders/Horizon/`, create
`LeafBody.glsl`:

```glsl
// Shaders/Horizon/LeafBody.glsl - Chapter 39 section 3: Flat.vert.glsl, with the texture coordinates the
// leaf cards are cut out by, and where the plant stands, for its tint.
// Chapter 56 section 2: the body of both Leaf.vert.glsl and LeafWind.vert.glsl. The includer's #version, extension and (for the
// wind twin) `#define PF_PLANT_WIND` come first; with the define off, the preprocessor leaves exactly Chapter 39's text.

#include "FrameBlock.glsl"   // set 0 binding 0: frame.viewProjection

#ifdef PF_PLANT_WIND
#include "HorizonTypes.h"    // FlatDraw: its wind words are the run's
#include "PlantWind.glsl"

// The leaf layout's push range reaches this stage (vertex | fragment); only FlatDraw's first 48 bytes are read here.
layout(push_constant) uniform WindPush { FlatDraw draw; };
#endif

// Chapter 11's 48-byte Vertex: position, normal and uv; its tangent, at offset 32, no plant shader reads.
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;

layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec3 worldNormal;
layout(location = 2) out vec2 uv;
layout(location = 3) flat out vec2 plantBase;   // the plant's own origin, x and z: the same for all of it
layout(location = 4) flat out uint coverageVertex; // stable provoking vertex, not a draw-order instance ID

// Set 0 binding 2: every instance PrepareDraws wrote this frame (Chapter 19 section 3).
layout(std430, set = 0, binding = 2) readonly buffer InstanceBuffer { InstanceData instances[]; };

void main()
{
    InstanceData instance = instances[gl_InstanceIndex];
    vec4 world    = instance.model * vec4(inPosition, 1.0);
#ifdef PF_PLANT_WIND
    vec3 normal = instance.normalMatrix * inNormal;
    // The plant's height in plant space times its own scale, from the run's push; 0 is rigid.
    world.xyz = plantWind(world.xyz, normal, instance.model[3].xyz, uintBitsToFloat(draw.windHeightBits) * length(instance.model[1].xyz),
                          uintBitsToFloat(draw.windBendBits));
#endif
    worldPosition = world.xyz;
#ifdef PF_PLANT_WIND
    worldNormal   = normal;
#else
    worldNormal   = instance.normalMatrix * inNormal;
#endif
    uv            = inUv;
    plantBase     = instance.model[3].xz;
    coverageVertex = uint(gl_VertexIndex);
    gl_Position   = frame.viewProjection * world;
}
```

This is all that is left of `Leaf.vert.glsl`, and `LeafWind.vert.glsl` is its **twin**:

```glsl
// Shaders/Horizon/Leaf.vert.glsl - Chapter 39 section 3: the leaf pipelines' vertex stage. Chapter 56 section 2 moved its
// body to LeafBody.glsl, which LeafWind.vert.glsl includes with the wind on; this file is the body with it off.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "LeafBody.glsl"
```

```glsl
// Shaders/Horizon/LeafWind.vert.glsl - Chapter 56 section 2: Leaf.vert.glsl's body with the plant bent on the world wind's
// fronts. A run whose material has wind draws with this while "Plants in the wind" is on; every other run, and every run
// with it off, draws with Leaf.vert.glsl, which is Chapter 39's text.
#version 450
#extension GL_GOOGLE_include_directive : require
#define PF_PLANT_WIND
#include "LeafBody.glsl"
```

<details>
<summary>The pipelines: one more index</summary>

In `HorizonDemo.h`, in place of the line with `m_leafPipelines{};`:

```cpp
    // [wind][understory][mode]: Chapter 56 section 2 adds the first index, the wind twins of the tree pipelines (the
    // understory's twins are section 4's, so [1][1] stays empty here).
    std::array<std::array<std::array<VkPipeline, 4>, 2>, 2> m_leafPipelines{};
```

In `CreateLeafPipelines` the vertex shader now reads push constants, too. This takes the
place of the line with `pushRange`:

```cpp
    // Chapter 56 section 2: the range reaches the vertex stage too, for the wind twins' FlatDraw wind words.
    const VkPushConstantRange pushRange{ .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, .offset = 0,
                                         .size = sizeof(LeafPush) };
```

And the loop goes one level deeper. In place of everything from `for (uint32_t understory =
0; understory < 2; ++understory)` to its last brace:

```cpp
    for (uint32_t wind = 0; wind < 2; ++wind)   // Chapter 56 section 2: every leaf pipeline exists twice, base and wind
    {
        for (uint32_t understory = 0; understory < 2; ++understory)
        {
            if (wind != 0 && understory != 0) { continue; }   // section 4 adds the understory's wind twins
            for (uint32_t mode = 0; mode < 4; ++mode)   // 0 opaque, 1 hardware cutout, 2 overdraw, 3 explicit cutout
            {
                const Constants            values{ mode == 1 || mode == 3 ? VK_TRUE : VK_FALSE, mode == 2 ? VK_TRUE : VK_FALSE,
                                                    static_cast<uint32_t>(m_context.formats.samples) };
                const VkSpecializationInfo specialization{
                    .mapEntryCount = static_cast<uint32_t>(entries.size()),
                    .pMapEntries   = entries.data(),
                    .dataSize      = sizeof(values),
                    .pData         = &values,
                };
                const GraphicsPipelineDesc desc{
                    .vertexShader           = understory ? "Horizon/Understory.vert.spv"
                                            : wind ? "Horizon/LeafWind.vert.spv" : "Horizon/Leaf.vert.spv",
                    .fragmentShader         = mode != 3 ? "Horizon/LeafHardware.frag.spv"
                        : m_context.formats.samples == VK_SAMPLE_COUNT_64_BIT
                            ? "Horizon/Leaf64.frag.spv" : "Horizon/Leaf.frag.spv",
                    .vertexBindings         = { bindings.data(), understory ? 2u : 1u },
                    .vertexAttributes       = { attributes.data(), understory ? 5u : 3u },
                    .colorFormats           = { &m_context.formats.color, 1 },
                    .depthFormat            = m_context.formats.depth,
                    .depthTest              = true,
                    .depthWrite             = mode != 2,   // section 7: counting hides nothing behind it
                    .depthCompare           = VK_COMPARE_OP_GREATER,   // Chapter 35 section 6: reversed, as every pipeline here
                    .frontFace              = VK_FRONT_FACE_COUNTER_CLOCKWISE,
                    .dynamicStates          = dynamicStates,
                    .blend                  = mode == 2 ? BlendMode::Additive : BlendMode::Opaque,
                    .fragmentSpecialization = &specialization,
                    .layout                 = m_leafLayout,
                    .samples                = m_context.formats.samples,
                    .alphaToCoverage        = mode == 1 && multisampled,
                };
                m_leafPipelines[wind][understory][mode] = createGraphicsPipeline(m_context.vulkan.device, m_context.pipelineCache, desc);
                if (m_leafPipelines[wind][understory][mode] == VK_NULL_HANDLE)
                {
                    return InitializationResult::failure("Creating the leaf pipelines failed.");
                }
            }
        }
    }
```

`Teardown` does the same, in place of its loop over `m_leafPipelines`:

```cpp
    for (const auto& rows : m_leafPipelines)                                     // Chapter 39 section 3
    {
        for (const std::array<VkPipeline, 4>& pipelines : rows)
        {
            for (VkPipeline pipeline : pipelines)
            {
                vkDestroyPipeline(m_context.vulkan.device, pipeline, nullptr);
            }
        }
    }
```

</details>

<details>
<summary><code>BindLeafRun</code> chooses the twin</summary>

In `HorizonDemo.h`, in place of the lines from its declaration down to that of `CreateLeafPlates`:

```cpp
    void                 BindLeafRun(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t material,
                                     bool understory, bool skyOn, bool wind);   // Chapter 39: sections 3, 5-7; Chapter 56 section 2: wind
    InitializationResult CreateLeafPlates();                                   // Chapter 39: section 6
    InitializationResult RegisterPlantWind();                                  // Chapter 56 section 2: the materials' wind table
```

In `HorizonDemo.cpp`, in place of its first lines, down to `vkCmdBindPipeline`; and in place
of the lines from `.flags     = flags },` down to `vkCmdPushConstants`:

```cpp
void HorizonDemo::BindLeafRun(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t material, bool understory,
                              bool skyOn, bool windOn)
{
    // Chapter 56 section 2: the wind twin is chosen per frame and per material: the switch is on and the material's wind is
    // not zero. Every other run draws with Chapter 39's shaders and pushes zeros, which it ignores.
    const glm::vec3 windNumbers = windOn && !understory ? m_sceneRenderer.MaterialWind(material) : glm::vec3(0.0f);
    const bool      wind        = windNumbers.x > 0.0f && windNumbers.y > 0.0f;
    const LeafMaterial& leaf = m_leafMaterials[material];
    const bool explicitCoverage = m_context.formats.samples != VK_SAMPLE_COUNT_1_BIT
        && m_plantSettings.alphaToCoverage && m_plantSettings.mipFix && m_plantSettings.decorrelateCoarse;
    const uint32_t mode = m_plantSettings.overdraw ? 2u : leaf.cutout ? (explicitCoverage ? 3u : 1u) : 0u;
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_leafPipelines[wind ? 1 : 0][understory ? 1 : 0][mode]);
```

```cpp
                  .flags     = flags,
                  .windHeightBits  = std::bit_cast<uint32_t>(wind ? windNumbers.x : 0.0f),
                  .windBendBits    = std::bit_cast<uint32_t>(wind ? windNumbers.y : 0.0f),
                  .windFlutterBits = std::bit_cast<uint32_t>(wind ? windNumbers.z : 0.0f) },
        .leaf = { .mipScale = { leaf.mipScale[0], leaf.mipScale[1], leaf.mipScale[2] } },
    };
    vkCmdPushConstants(commandBuffer, m_leafLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), &push);
```

In `Record` the call for the trees hands over the switch, and the one for the plants on the
ground says `false` until section 4:

```cpp
            BindLeafRun(cb, frame.frameIndex, run.material, false, skyOn, m_plantWindOn);
```

```cpp
            BindLeafRun(cb, frame.frameIndex, material, true, skyOn, false);   // section 4 gives the understory its twin
```

</details>

<details>
<summary>The leaf plates get materials of their own</summary>

In `CreateLeafPlates`, in place of the comment line that begins with `// Each row's
material: the ash's, and the trees' leaves`:

```cpp
    // Each row's material: the ash's, and the trees' leaves, found by name in the props' scene. Chapter 56 section 2: the
    // plates stay rigid, so the oak's and the pine's rows take their own copies of those two materials, as the ash's row has
    // its own: a copy has no wind in the table, so the per-material choice draws it with Chapter 39's shaders.
```

and below the end of the `if` that logs "No leaf plates: the trees' leaves are not loaded."
and returns:

```cpp
    for (size_t row = 1; row < LEAF_ROWS.size(); ++row)
    {
        const scene::Material& tree     = world.GetMaterial(materials[row]);
        const uint32_t         treePicture = tree.opacityTexture.image;
        uint32_t               copy     = 0;
        if (auto result = m_sceneRenderer.AddMaterial(tree, copy); !result) { return result; }
        DescribeMaterial(copy, tree, treePicture != scene::NO_TEXTURE ? &world.GetTexture(treePicture) : nullptr, true);
        materials[row] = copy;
    }
```

</details>

<details>
<summary>The flag <code>--plant-wind</code></summary>

In `Main.cpp`: below `farForest` in `LaunchSettings`; below the line that reads
`--far-forest`; below the block that checks `--wind-fronts`; and below
`horizonDemo.SetFarForestEnabled`:

```cpp
    int                               plantWind = 1;         // Chapter 56 section 2: --plant-wind 0|1; -1 a bad value
```

```cpp
        else if (key == "--plant-wind") { settings.plantWind = value == "0" ? 0 : value == "1" ? 1 : -1; }   // refused below
```

```cpp
    if (settings.plantWind < 0)
    {
        Log::error("--plant-wind must be 0 or 1.");
        return 1;
    }
```

```cpp
    horizonDemo.SetPlantWind(settings.plantWind == 1);   // Chapter 56 section 2: Plants in the wind, on at first
```

</details>

<a id="checkpoint-9"></a>

### Checkpoint 9: with the wind, and without

There are new shaders, so generate once more, and build the game:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Horizon --horizon-view "Wind edge" --msaa 4
```

It looks as at checkpoint 8. In the log each material stands with its height, 12.13 m for
the oak and 14.04 m for the pine. Stand in the "Wind wood" as well. The branches and the
leaves still move as one with the trunk, as if the tree were cut out of a board. That is the
next page.

Now untick **Plants in the wind**. The trees stand still, and the grass rolls on. Is it
really the *old* picture? Ask both programs for the forest's floor. (The old one does not
know `--plant-wind`. It warns, and goes on.)

```powershell
& ..\SandboxGame-before-56\SandboxGame.exe `
    --demo Horizon --horizon-view "Forest floor" --plant-wind 0 --sky off --msaa 4 `
    --width 1600 --height 900 --fixed-dt 0.016666667 --frames 120 --capture-output floor-before-56.bmp
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view "Forest floor" --plant-wind 0 --sky off --msaa 4 `
    --width 1600 --height 900 --fixed-dt 0.016666667 --frames 120 --capture-output floor-56-2.bmp
Get-FileHash floor-before-56.bmp, floor-56-2.bmp
```

Both hashes are the same (on an RTX 5090). If yours differ, it is the order in which the
atomics hand out the ferns. Chapter 42, section 1 says how to judge that.

**Think ahead:** every vertex of a near oak works out how far its trunk leans. There are
thousands of them. Does something about that strike you? Section 6 comes back to it.

Next in this chapter: [Part 2 — Every part attached, every view the same](EverythingBendsAttached.md), sections 3 to 5.
