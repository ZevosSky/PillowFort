# 56 — Everything Bends, page 3: every part attached

**Chapter 56's pages:** [1. Section 1 — One front for the whole island](56-Everything-Bends.md) · [2. Section 2 —
A tree bends from its foot](EverythingBendsATree.md) · **3. Part 2 — Every part attached, every view the same** ·
[4. Parts 3 and 4 — Once a frame, and the clouds aloft](EverythingBendsOnceAFrame.md).

The trees lean with the gusts, but each one as if it were cut out of a board. The ferns
below them stand still, and so do all shadows.

Your program has section 2 in it, and the supplied test stands at stage 2. Keep
`..\SandboxGame-before-56` for the end of this page. What you need to know before stands at
the top of [page 1](56-Everything-Bends.md).

# Part 2 — Every part attached, every view the same (sections 3–5)

## 3. Branches and leaves that stay attached

Stand in the "Wind wood" and look at one crown. It swings, but no twig moves against the
trunk and no leaf against its neighbor. In a real crown the outer branches are springs of
their own, and the leaves flutter at their tips.

That is easy to say. But a leaf card and the twig that it hangs on are drawn in different
runs, with other meshes and other materials. Nobody tells the one what the other does. And
still they must never come apart.

<a id="ch56-attached"></a>

### Attempt CH56-attached: flutter that keeps every card on its twig

First the leaves. A card has `uv.y` = 1 along its base, where it hangs on the twig, and 0 at
its tip. Here are three rules for a flutter. Each moves a vertex to and fro with the wind,
by a sine of the time, times something:

1. times `uv.y`;
2. times `1 - uv.y`;
3. times `1 - uv.y`, and each card has its own random moment to begin.

- One of them tears the cards off their twigs. Which?
- The other two keep them all in place, and both look wrong, each in its own way. How?
- Now the branch. A twig, the bark under it and the cards on it must move alike. They have
  different vertices, materials and draws. What do they have *in common* at the place where
  they touch? So what may the sway of a branch depend on, and what not?

**Acceptance:** Checkpoint 10.

**Transfer:** a leaf of a fern is one long ribbon and not a set of cards. Its `uv.y` runs
from its base to its tip. What would a random moment for each card do to it?

<details>
<summary>Hint 1: where must it be 0?</summary>

At the end that may not move. What is `uv.y` there?

</details>

<details>
<summary>Hint 2: two cards side by side</summary>

They are a centimetre apart, and each runs by a clock of its own. What do you see, when one
goes to the left and the other to the right?

</details>

<details>
<summary>Hint 3: what they have in common</summary>

The place where they *rest*, before anything moves. If two vertices rest at the same place,
any function of that place gives them the same number.

</details>

<details>
<summary>Worked solution: move everything at one place alike</summary>

**The rules.** The first one tears: at the base `uv.y` is 1, so the base moves most. The
other two keep every base where it is. With the second one all leaves of the wood go to and
fro in step. With the third, neighbors shake against each other. That was tried for this
chapter: the crown shivered like somebody with a fever, and not like a tree in a breeze.

What works lies between the two: a beginning that changes *smoothly* from place to place,
and a small share for each card, a tenth of a round.

**The branch.** It may depend on the place where a vertex rests, and on nothing else: not on
the number of the card, or the mesh, or the draw.

**The transfer.** The vertices of a ribbon do not come in fours. So along one leaf there
would be several moments to begin, and the ribbon would move in pieces. It gets only the
smooth part. In the code a negative number for the card says so.

</details>

> **Jump:** a motion that is a smooth function of the *resting place* moves everything at
> one place alike, whatever draws it. The trunk asks at the foot. The branch asks at the
> resting place of the vertex. The flutter is 0 where a card hangs on its twig. That is why
> nothing tears.

### What moves a branch?

The first try for this chapter was a smooth noise. The crown stayed whole, but it trembled
in a rhythm of its own, and had nothing to do with the gusts that crossed the grass.

So the branch asks for the *same* gusts as the trunk, but at its own place, and with a
quicker spring: 0.7 swings in a second. A gust then reaches one side of the crown a little
before the other. How far it sways grows with the square of its distance from the trunk. A
fern does not sway as far as an oak.

And the leaves: 3 cm to and fro, 1.25 times in a second, more while a gust goes by. They
move with the wind and a little upward.

**Work it out:** why not along the leaf's own normal? Chapter 39 lets all normals of a crown
look away from its middle.

<details>
<summary>Check your answer</summary>

Then whole patches of the crown would swell and shrink, like something that breathes. And
the shadow pass has no normals at all. It must be able to work out the same motion.

</details>

Both fade out where they get smaller than a pixel: the branches between 110 and 150 m, the
leaves between 60 and 80 m.

### The code

All of it goes into `PlantWindSource.h`. In place of the two lines with `@brief`:

```cpp
/// @brief  Chapter 56 sections 2 and 3: a plant's trunk answer to the world wind's fronts, the root-pinned bend it drives, and
///         the branch's sway and the leaves' flutter that ride on it, one text for GLSL and for the CPU test
```

Below `using std::abs;` two more names, `using std::floor;` and `using std::sin;`. Then the
numbers, in place of the last line of the comment above the three distances, the one that
begins with `// three sit below it,`, and of these three:

```cpp
// three sit below it, and the build asserts it (HorizonDemo.cpp). Section 3 adds the branch's and the flutter's nearer ends: a branch's motion is under a
// pixel past 150 m and a leaf's past 80 m.
PF_PLANT_CONST PLANT_TRUNK_FADE_START = 400.0f;
PF_PLANT_CONST PLANT_TRUNK_FADE_END   = 450.0f;
PF_PLANT_CONST PLANT_CUT              = 460.0f;
PF_PLANT_CONST PLANT_BRANCH_FADE_START  = 110.0f;
PF_PLANT_CONST PLANT_BRANCH_FADE_END    = 150.0f;
PF_PLANT_CONST PLANT_FLUTTER_FADE_START = 60.0f;
PF_PLANT_CONST PLANT_FLUTTER_FADE_END   = 80.0f;

// Section 3: the branch spring is quicker than the trunk's (0.7 Hz against 0.5), and its answer is held to a stated range,
// which section 4's margin for the frustum tests needs. The oak's wind height is the reference the branch's metres scale by.
PF_PLANT_CONST PLANT_BRANCH_FREQUENCY  = 0.7f;    // Hz
PF_PLANT_CONST PLANT_BRANCH_DAMPING    = 0.25f;
PF_PLANT_CONST PLANT_ANSWER_MAX        = 1.5f;    // the branch answer is clamped to [-PLANT_ANSWER_MAX, PLANT_ANSWER_MAX]
PF_PLANT_CONST PLANT_H_REF             = 12.13f;  // m: the oak's wind height
PF_PLANT_CONST PLANT_FLUTTER_FREQUENCY = 1.25f;   // Hz
PF_PLANT_CONST FLUTTER_LIFT            = 0.5f;    // the upward share of the flutter's direction, against the downwind one
PF_PLANT_CONST PLANT_FLUTTER_GUST      = 0.5f;    // how much the branch answer (0..PLANT_ANSWER_MAX) grows the flutter
PF_PLANT_CONST PLANT_CARD_SHARE        = 0.1f;    // cycles: each card's own share of the flutter's phase
PF_PLANT_CONST PLANT_NOISE_SCALE       = 0.7f;    // per metre: the lattice of the phase's smooth noise
```

**Work it out:** each card has a small share of its own, so all four vertices of a card need
the same number. But a vertex knows only its own number and its `u`. At the two corners of
the base it does not matter. (Why?) The two at the tip have the numbers *k* + 2 with *u* =
1, and *k* + 3 with *u* = 0. What makes one number of both?

<details>
<summary>Check your answer</summary>

Add 1 where `u` is large. Then both have *k* + 3. At the base the flutter is 0 anyway. If
the two tips had different numbers, the card would fold along its diagonal.

</details>

The helpers go between `plantTrunkLean` and the comment above `bendPlant`: the two fades,
the branch's answer, a smooth noise, a number for each card, and the question whether a
plant moves at all:

```cpp
// Section 3: the share of the branch's sway and of the leaves' flutter at a distance, 1 near and 0 from the end.
PF_PLANT_FUNCTION float plantBranchFade(float distanceToFoot)
{
    return 1.0f - smoothstep(PLANT_BRANCH_FADE_START, PLANT_BRANCH_FADE_END, distanceToFoot);
}

PF_PLANT_FUNCTION float plantFlutterFade(float distanceToFoot)
{
    return 1.0f - smoothstep(PLANT_FLUTTER_FADE_START, PLANT_FLUTTER_FADE_END, distanceToFoot);
}

// Section 3: the branch spring's answer at a vertex's own rest position (world x and z before any bend): the same front field
// the trunk reads, through a quicker spring, held to [-PLANT_ANSWER_MAX, PLANT_ANSWER_MAX]. It is a continuous function of the
// rest position, so everything at one place (bark, twig, card) gets one answer.
PF_PLANT_FUNCTION float plantBranchAnswer(vec2 rest, vec4 windDirection, vec4 windGust, WindFronts fronts, float rippleWeight)
{
    const float answer = plantFrontAnswer(rest, 6.2831853f * PLANT_BRANCH_FREQUENCY, PLANT_BRANCH_DAMPING, windDirection,
                                          windGust, fronts, rippleWeight);
    return clamp(answer, -PLANT_ANSWER_MAX, PLANT_ANSWER_MAX);
}

// A smooth noise in [0, 1] of a point (a hash at each lattice corner, blended with the quintic), for the flutter's phase.
PF_PLANT_FUNCTION float plantHash(int x, int y, int z)
{
    return float(pcgHash(uint(x) * 73856093u ^ uint(y) * 19349663u ^ uint(z) * 83492791u) >> 8u) * (1.0f / 16777216.0f);
}

PF_PLANT_FUNCTION float plantNoise(vec3 p)
{
    const float lx = floor(p.x), ly = floor(p.y), lz = floor(p.z);
    const float tx = p.x - lx, ty = p.y - ly, tz = p.z - lz;
    const float fx = tx * tx * tx * (tx * (tx * 6.0f - 15.0f) + 10.0f);
    const float fy = ty * ty * ty * (ty * (ty * 6.0f - 15.0f) + 10.0f);
    const float fz = tz * tz * tz * (tz * (tz * 6.0f - 15.0f) + 10.0f);
    const int   x = int(lx), y = int(ly), z = int(lz);
    const float x00 = mix(plantHash(x, y, z),         plantHash(x + 1, y, z),         fx);
    const float x10 = mix(plantHash(x, y + 1, z),     plantHash(x + 1, y + 1, z),     fx);
    const float x01 = mix(plantHash(x, y, z + 1),     plantHash(x + 1, y, z + 1),     fx);
    const float x11 = mix(plantHash(x, y + 1, z + 1), plantHash(x + 1, y + 1, z + 1), fx);
    return mix(mix(x00, x10, fy), mix(x01, x11, fy), fz);
}

// A leaf card's own phase, in cycles (0..1), from its tip corners' vertex index and the plant's foot. card() writes a card's
// corners BL, BR, TR, TL and the importer numbers vertices in first-use order, so the tip corners are k+2 (u > 0.5) and k+3
// (u < 0.5): adding 1 for u > 0.5 makes both k+3, one key per card. The foot's seed keeps two trees of one mesh apart.
PF_PLANT_FUNCTION float plantCardPhase(uint vertexIndex, float u, vec3 foot)
{
    const uint seed = pcgHash(floatBitsToUint(foot.x) * 747796405u ^ pcgHash(floatBitsToUint(foot.z) + 17u));
    const uint key  = vertexIndex + (u > 0.5f ? 1u : 0u);
    return float(pcgHash(key * 2654435761u ^ seed) >> 8u) * (1.0f / 16777216.0f);
}

// Whether a plant answers the wind at all: it has a height and a bend, one of the four amounts is not 0, the wind is not calm,
// and it stands inside the cut. Every vertex of one plant gets the same answer.
PF_PLANT_FUNCTION bool plantWindActive(vec3 foot, float height, float bend, vec3 camera, vec4 windGust, PlantWind plant)
{
    const float amounts = abs(plant.steadyLean) + abs(plant.gustLean) + abs(plant.branchMetres) + abs(plant.flutterMetres);
    return height > 0.0f && bend > 0.0f && amounts != 0.0f && windGust.y >= 0.5f && windGust.z > 0.0f &&
           distance(foot, camera) < PLANT_CUT;
}
```

**Then comes `plantWindPoint`,** below `bendNormal`: everything that happens to one vertex.
First the branch, then the flutter, both at the resting place. And last the trunk bends what
has come out, so that branches and leaves ride on it. Type it, and find three places in it:

- Where does the sway grow with the square of the distance from the trunk, and what stops it?
- Where does a gust make the leaves flutter more?
- What does a fern get, which has a ribbon and no cards?

<details>
<summary><code>plantWindPoint</code></summary>

```cpp
// A plant vertex's whole motion: branch and flutter on its rest point, then the trunk's root-pinned bend. `world` is the rest
// point of a plant standing at `foot`, `height` metres tall; `bend` (0..1) scales every term. `flutter` is 1 on a leaf material
// and 0 elsewhere, `uvY` the vertex's raw uv.y (1 at a card's base, so the weight 1 - uvY is 0 there and a card never tears
// off its twig), `cardPhase` the card's own phase from plantCardPhase or negative for a ribbon (a fern's frond moves as one).
// The weight is clamped to [0, 1] and the amplitude multiplied by `flutter`, so a uv.y outside 0..1 or a flutter between 0
// and 1 never moves a vertex farther than the plain 0-or-1 case does; with today's 0-or-1 data the clamp changes nothing.
// Returns the moved point, with s and tipMetres for bendNormal. The flutter's direction needs no normal or tangent, so the
// shadow pass computes the same motion.
PF_PLANT_FUNCTION vec3 plantWindPoint(vec3 world, vec3 foot, float height, float bend, float flutter, float uvY, float cardPhase,
                                      float time, vec3 camera, vec4 windDirection, vec4 windGust, WindFronts fronts,
                                      PlantWind plant, PF_PLANT_OUT s, PF_PLANT_OUT tipMetres)
{
    s         = 0.0f;
    tipMetres = 0.0f;
    if (!plantWindActive(foot, height, bend, camera, windGust, plant))
    {
        return world;
    }
    const float distanceToFoot = distance(foot, camera);
    const vec2  along          = vec2(windDirection.x, windDirection.y);
    tipMetres = height * bend * plantTrunkLean(foot, height, camera, windDirection, windGust, fronts, plant);

    // The branch's answer is read once, where the branch or the flutter wants it; where both fades are 0 it is not evaluated.
    const float branchFade  = plantBranchFade(distanceToFoot);
    const float flutterFade = flutter > 0.0f ? plantFlutterFade(distanceToFoot) : 0.0f;
    const bool  swaying     = branchFade > 0.0f && plant.branchMetres != 0.0f;
    vec3        moved       = world;
    float       answer      = 0.0f;
    if (swaying || flutterFade > 0.0f)
    {
        answer = plantBranchAnswer(vec2(world.x, world.z), windDirection, windGust, fronts, plant.rippleWeight);
    }
    if (swaying)
    {
        const vec3  local   = world - foot;
        const float outward = length(vec2(local.x, local.z)) / (0.35f * height);
        const float reach   = plant.branchMetres * min(1.0f, height / PLANT_H_REF) * min(outward * outward, 2.0f);
        moved += vec3(along.x, 0.0f, along.y) * (reach * answer * branchFade * bend);
    }
    if (flutterFade > 0.0f)
    {
        const float amplitude = plant.flutterMetres * 2.0f * plantDragBend(windGust.z)
                              * (1.0f + PLANT_FLUTTER_GUST * clamp(answer, 0.0f, PLANT_ANSWER_MAX));
        const float drift     = plantNoise(world * PLANT_NOISE_SCALE);
        const float phase     = cardPhase < 0.0f ? drift : drift + PLANT_CARD_SHARE * (cardPhase - 0.5f);
        const float angle     = 6.2831853f * (PLANT_FLUTTER_FREQUENCY * time + phase);
        const vec3  direction = normalize(vec3(along.x, FLUTTER_LIFT, along.y));
        moved += direction * (amplitude * flutter * clamp(1.0f - uvY, 0.0f, 1.0f) * flutterFade * bend * sin(angle));
    }
    return bendPlant(moved, foot, height, along, tipMetres, s);
}
```

</details>

<details>
<summary>The three places</summary>

`min(outward * outward, 2.0f)`: the square is held at 2. `outward` is 1 at about a third of
the plant's height.

In `amplitude`. It grows by half of the branch's answer, which is 1.5 at the most. So a gust
makes the flutter up to 1.75 times as large.

`cardPhase` is negative for it. So it keeps the smooth `drift`, and has no share of its own.

</details>

In `PlantWind.glsl` the function `plantWind` only hands on now, and turns the normal. In
place of it, with its comment:

```glsl
// A vertex of a plant standing at `foot`, `height` metres tall in the world (its plant-space height times its own scale),
// answering the wind with `bend` (0..1) of the lean. `flutter` is 1 on a leaf material (section 3), `uvY` the vertex's raw uv.y,
// `cardPhase` the card's phase (plantCardPhase) or negative for a ribbon. Returns the moved point and corrects `normal`. A
// plant that stands still (no height or bend), a wind that is calm, a plant with no amounts and one past PLANT_CUT all return
// `world`, and `normal` is left as it was.
vec3 plantWind(vec3 world, inout vec3 normal, vec3 foot, float height, float bend, float flutter, float uvY, float cardPhase)
{
    if (!plantWindActive(foot, height, bend, frame.cameraPosition.xyz, frame.windGust, frame.plantWind))   // a per-plant value
    {
        return world;
    }
    float s;
    float tipMetres;
    vec3  moved = plantWindPoint(world, foot, height, bend, flutter, uvY, cardPhase, frame.time, frame.cameraPosition.xyz,
                                 frame.windDirection, frame.windGust, frame.windFronts, frame.plantWind, s, tipMetres);
    normal      = bendNormal(normal, frame.windDirection.xy, height, tipMetres, s);
    return moved;
}
```

In `LeafBody.glsl`, in `main`, in place of the last line of the call,
`uintBitsToFloat(draw.windBendBits));`:

```glsl
                          uintBitsToFloat(draw.windBendBits), uintBitsToFloat(draw.windFlutterBits), inUv.y,
                          plantCardPhase(uint(gl_VertexIndex), inUv.x, instance.model[3].xyz));
```

**Which materials flutter?** Those whose names end in `Leaf`. (The head of a flower is a
round disc and no leaf.) The rule goes into `PlantWindTable.h`, so that the test can ask it.

<details>
<summary>The rule, the comments, and the call</summary>

In `PlantWindTable.h`, in place of the two lines with `@brief`; with
`#include <glm/vec3.hpp>` below `#include <functional>`, and `#include <string_view>` below
`#include <string>`; and below `PLANT_BEND_GAIN`:

```cpp
/// @brief  Chapter 56 sections 2 and 3: the rules from a species' materials to the wind numbers each takes (one plant height
///         for all of them; flutter for the leaf materials), as free functions over plain data, so Horizon's Setup and the
///         supplied test run the same text
```

```cpp
/// A material's wind numbers: x its height in plant space (metres), y the share of the lean it takes, z whether its cards
/// flutter. Leaf materials (names ending "Leaf") flutter; bark, a flower's head (a petal disc, not a leaf card) and every
/// other material do not. A free function of its two arguments, so Horizon's table and the CPU test call the same text.
inline glm::vec3 plantMaterialWind(std::string_view materialName, float windHeight)
{
    const bool leaf = materialName.ends_with("Leaf");
    return { windHeight, PLANT_BEND_GAIN, leaf ? 1.0f : 0.0f };
}
```

In `HorizonTypes.h`, in place of the line that begins with `uint windFlutterBits;`:

```cpp
    uint windFlutterBits;   /* 44  section 3: 1 for a leaf material, 0 for bark and every other, as float bits; LeafBody.glsl reads it */
```

In `HorizonDemo.cpp`, in `RegisterPlantWind`, in place of the call of `SetMaterialWind`:

```cpp
            m_sceneRenderer.SetMaterialWind(material, plantMaterialWind(world.GetMaterial(material).name, table.height));
```

(Two comments follow. The one behind the include says `// Chapter 56 sections 2 and 3:
speciesWindHeight, plantMaterialWind`, and the last line above `RegisterPlantWind` says `//
with the tree. Section 3: leaf materials flutter, through plantMaterialWind.`)

</details>

And a place right in front of an oak. In place of `WIND_VIEWS`, below the comment line that
begins with `// Section 2 adds`:

```cpp
// Section 3 adds "Oak at 10 m": the oak at (-377.6, 694.1) 10 m ahead, its crown in frame, the camera on the slope below it.
constexpr std::array<View, 3> WIND_VIEWS{ {
    { "Wind edge", { 808.0f, -60.0f }, 2.5f, 180.0f, -2.0f },
    { "Wind wood", { -380.0f, 700.0f }, 4.0f, -35.0f, -3.0f },
    { "Oak at 10 m", { -381.3f, 703.3f }, 2.5f, -22.0f, 33.0f },
} };
```

<a id="checkpoint-10"></a>

### Checkpoint 10: a crown that is alive

Set the test to stage 3: in `PlantWindTests.cpp` the `2` in `#define PF_TEST_STAGE 2`
becomes a `3`. There is no new file. Build the game and the test, and run the test:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Release /p:Platform=x64 '/t:SandboxGame;TutorialPlantWindTests'
if ($LASTEXITCODE -ne 0) { throw 'The build failed.' }
& .\Build\Artifacts\Release\TutorialPlantWindTests\TutorialPlantWindTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialPlantWindTests failed.' }
```

It ends with `PASS: plant wind, stage 3 (58 checks)`. Then look:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Horizon --horizon-view "Oak at 10 m" --msaa 4
```

The edges of the crown wander, the leaves flutter, and the trunk moves slowly below them. No
card comes off its twig. In **Wind**, **Plants in the wind**, pull **Branch sway (m)** to 0,
and then **Flutter (m)**. **Predict** what is left each time.

<details>
<summary>What is left</summary>

First the leaves flutter on a crown that leans in one piece. Then nothing but the trunk
moves, and it is the tree of section 2 again.

</details>

![Four time strips from the Oak at 10 m view, time running down: rows through the crown's left and right edges and a column through its top wander from side to side, while a row across the trunk stays nearly straight.](images/56-oak-strips.png)

Time strips from **Oak at 10 m**, the reference's run on the RTX 5090: frames 30 to 600,
every second frame, native 1280x720, time running down; the labels in the top band are drawn
into the image. A and B are rows through the crown's left and right edges, C a column
through its top, laid on its side, D a row across the trunk. The crown's edges wander with
the fronts; the trunk hardly moves.

**Break it, twice.** Both times in `plantWindPoint`. Build the test, look what it says, and
put the line back.

- Rule 1: `clamp(uvY, 0.0f, 1.0f)` in place of `clamp(1.0f - uvY, 0.0f, 1.0f)`. **Predict:**
  do you see it on the screen, at 3 cm?
- Rule 3: `cardPhase` in place of `drift + PLANT_CARD_SHARE * (cardPhase - 0.5f)`.

<details>
<summary>What happens</summary>

Rule 1: two checks fail. The base of a card no longer moves as the bark does. On the screen
it was not to be seen. That is what the test is for.

Rule 3: one check fails. Two neighbors may be apart by 0.7 of the flutter at most, and now
it is 1.27.

</details>

## 4. The understory, keyed by where it stands

The ferns, flowers and bushes still stand still. They are planted anew in every frame, by a
compute shader that leaves out what is not in view (Chapter 39, sections [9](PlantsUnderstory.md#9-planted-by-the-gpu) and
[10](PlantsUnderstory.md#10-drawn-from-the-counts)). Their draws go through the same leaf runs as the trees. And the three numbers of
their materials stand in the table already. Two things are new: they have no fixed place in
a buffer, and somebody throws them out before they are drawn.

<a id="ch56-understory"></a>

### Attempt CH56-understory: a phase that stays with the plant

- Say that a fern takes its moment to begin from `gl_InstanceIndex`, its place in this
  frame's buffer. You turn the camera, and a neighbor leaves the picture. What do you see?
- What can it take instead?
- The compute shader asks for each plant whether a sphere around it is in view. The sphere
  is around the plant at *rest*. What goes wrong at the edge of the picture, once the plants
  bend? What must the question allow for?

**Acceptance:** Checkpoint 11.

**Transfer:** the particles of Chapter 21 stand in their list in the order in which the
atomics hand out the places, too. Say that each should flicker at a pace of its own. Where
does it get that from? (Not from where it is. A particle moves.)

<details>
<summary>Hint 1: how a place is given out</summary>

`atomicAdd` says how many plants came before. When does that number change from one frame to
the next?

</details>

<details>
<summary>Hint 2: a leaf that leans into the picture</summary>

The plant stands just outside, and its leaf leans in. The sphere is outside. How much larger
would it have to be?

</details>

<details>
<summary>Hint 3: without touching the shader</summary>

The question is `dot(n, c) + w < -radius`, for six planes that Horizon hands over. Their
normals have the length 1. So what does it mean when you add 0.7 to `w`?

</details>

<details>
<summary>Worked solution: the foot, and a margin</summary>

**The place in the buffer.** When a plant leaves the picture, all behind it move up by one,
and each takes the moment of the one before. They all jump. And the atomics may hand the
places out in another order anyway, in every frame. Then the whole floor would flicker.

**Instead:** its foot, `place.xyz`. All functions of `PlantWindSource.h` ask for that already.

**The edge.** A plant is thrown out although one of its leaves leans into the picture. So
the sphere has to be larger, by the farthest that the wind can move any vertex. Adding a
length to `w` of every plane does just that.

**The transfer.** A number that it gets once, when it is born, and keeps.

</details>

> **Jump:** what you throw out must contain all that you would draw. Until now each box and
> each sphere held its whole object. A plant that bends leaves its own. So from now on the
> question needs a **margin**. It is not measured. It is worked out from the limits that
> stand in the code, and holds whatever the wind does.

### The farthest that a vertex can go

**Work it out:** *h* is the height of a plant, and 3 cm and 15 cm are its flutter and its
sway. Take each motion for itself, and look in the code for its limit:

- the trunk: what is the most that it leans?
- the branch: the square of the distance is held at 2, and the answer of the spring at 1.5.
- the flutter: 2 · drag · (1 + 0.5 · answer), with a drag below 1.

And how do you put the three together, if you do not know in which direction each one goes?

<details>
<summary>Check your answer</summary>

You add them. In the worst case they all go the same way.

$\displaystyle E = 0.31\thinspace h + 2 \cdot 0.15 \cdot \min(1, h/12.13) \cdot 1.5 + 2 \cdot 1.75 \cdot 0.03$

The trunk leans by 0.3 at most. The pull back to the old distance makes the way a little
longer than the shear alone, by 1.2 %. So 0.31. For the tallest plant on the ground, 1.74 m,
that is 0.71 m.

</details>

The test wants to try this with the largest numbers there are. No gust gives you those when
you ask for them. So the function falls into two: one that asks the gusts, and one that gets
their answers handed over, and moves the vertex. The second one the test can call with
anything.

<details>
<summary>In <code>PlantWindSource.h</code>: the split, and the bound</summary>

Between `plantFrontAnswer` and the comment above `plantTrunkLean`:

```cpp
// The soft stop on a raw lean (a fraction of the height): nearly the lean itself below PLANT_LEAN_LIMIT, none further past it,
// so |result| < PLANT_LEAN_LIMIT for any raw lean. Written without pow, whose base GLSL leaves undefined when negative, and an
// underdamped trunk rings back past upright: q^4 is q2 * q2. Odd in the lean.
PF_PLANT_FUNCTION float plantSoftStop(float lean)
{
    const float q  = lean / PLANT_LEAN_LIMIT;
    const float q2 = q * q;
    return lean / sqrt(sqrt(1.0f + q2 * q2));
}
```

In `plantTrunkLean`, in place of the seven lines from `float       lean     = steady +
gustSpan * gain * answer;` to `return fade * lean;`:

```cpp
    return fade * plantSoftStop(steady + gustSpan * gain * answer);
```

In place of `plantWindPoint` and its comment. (The two `if` blocks have moved into the first
function, and `windGust.z` is called `windSpeed` there.)

```cpp
// A plant vertex's motion once the wind's answers are known: branch and flutter on its rest point, then the trunk's root-pinned
// bend. `tipMetres` is the trunk's whole displacement of the tip (height * bend * the faded, soft-stopped lean) and `answer` the
// branch spring's answer at the vertex's rest position, held to [-PLANT_ANSWER_MAX, PLANT_ANSWER_MAX]; `windSpeed` is
// windGust.z. plantWindPoint reads them from the fronts and calls this; the test calls it with the answers at their maxima
// (section 4), which no front can be asked for.
PF_PLANT_FUNCTION vec3 plantWindMoved(vec3 world, vec3 foot, float height, float bend, float flutter, float uvY, float cardPhase,
                                      float time, vec3 camera, vec2 along, float windSpeed, float tipMetres, float answer,
                                      PlantWind plant, PF_PLANT_OUT s)
{
    const float distanceToFoot = distance(foot, camera);
    const float branchFade     = plantBranchFade(distanceToFoot);
    const float flutterFade    = flutter > 0.0f ? plantFlutterFade(distanceToFoot) : 0.0f;
    vec3        moved          = world;
    if (branchFade > 0.0f && plant.branchMetres != 0.0f)
    {
        const vec3  local   = world - foot;
        const float outward = length(vec2(local.x, local.z)) / (0.35f * height);
        const float reach   = plant.branchMetres * min(1.0f, height / PLANT_H_REF) * min(outward * outward, 2.0f);
        moved += vec3(along.x, 0.0f, along.y) * (reach * answer * branchFade * bend);
    }
    if (flutterFade > 0.0f)
    {
        const float amplitude = plant.flutterMetres * 2.0f * plantDragBend(windSpeed)
                              * (1.0f + PLANT_FLUTTER_GUST * clamp(answer, 0.0f, PLANT_ANSWER_MAX));
        const float drift     = plantNoise(world * PLANT_NOISE_SCALE);
        const float phase     = cardPhase < 0.0f ? drift : drift + PLANT_CARD_SHARE * (cardPhase - 0.5f);
        const float angle     = 6.2831853f * (PLANT_FLUTTER_FREQUENCY * time + phase);
        const vec3  direction = normalize(vec3(along.x, FLUTTER_LIFT, along.y));
        moved += direction * (amplitude * flutter * clamp(1.0f - uvY, 0.0f, 1.0f) * flutterFade * bend * sin(angle));
    }
    return bendPlant(moved, foot, height, along, tipMetres, s);
}

// A plant vertex's whole motion: branch and flutter on its rest point, then the trunk's root-pinned bend. `world` is the rest
// point of a plant standing at `foot`, `height` metres tall; `bend` (0..1) scales every term. `flutter` is 1 on a leaf material
// and 0 elsewhere, `uvY` the vertex's raw uv.y (1 at a card's base, so the weight 1 - uvY is 0 there and a card never tears
// off its twig), `cardPhase` the card's own phase from plantCardPhase or negative for a ribbon (a fern's frond moves as one).
// The weight is clamped to [0, 1] and the amplitude multiplied by `flutter`, so a uv.y outside 0..1 or a flutter between 0
// and 1 never moves a vertex farther than the plain 0-or-1 case does; with today's 0-or-1 data the clamp changes nothing.
// Returns the moved point, with s and tipMetres for bendNormal. The flutter's direction needs no normal or tangent, so the
// shadow pass computes the same motion.
PF_PLANT_FUNCTION vec3 plantWindPoint(vec3 world, vec3 foot, float height, float bend, float flutter, float uvY, float cardPhase,
                                      float time, vec3 camera, vec4 windDirection, vec4 windGust, WindFronts fronts,
                                      PlantWind plant, PF_PLANT_OUT s, PF_PLANT_OUT tipMetres)
{
    s         = 0.0f;
    tipMetres = 0.0f;
    if (!plantWindActive(foot, height, bend, camera, windGust, plant))
    {
        return world;
    }
    const float distanceToFoot = distance(foot, camera);
    const vec2  along          = vec2(windDirection.x, windDirection.y);
    tipMetres = height * bend * plantTrunkLean(foot, height, camera, windDirection, windGust, fronts, plant);

    // The branch's answer is read once, where the branch or the flutter wants it; where both fades are 0 it is not evaluated.
    const bool swaying = plantBranchFade(distanceToFoot) > 0.0f && plant.branchMetres != 0.0f;
    float      answer  = 0.0f;
    if (swaying || (flutter > 0.0f && plantFlutterFade(distanceToFoot) > 0.0f))
    {
        answer = plantBranchAnswer(vec2(world.x, world.z), windDirection, windGust, fronts, plant.rippleWeight);
    }
    return plantWindMoved(world, foot, height, bend, flutter, uvY, cardPhase, time, camera, along, windGust.z, tipMetres, answer,
                          plant, s);
}

// Section 4: the cull margin. How far from its rest position any vertex of a plant `height` metres tall can be moved by
// plantWindPoint, in metres, with the bend `bend` (0..1) on a material whose cards flutter (`flutter` 1) or do not (0): what is
// culled must contain what is drawn. Three terms, added (the triangle inequality, so the bound need not know how the motions
// combine); each is the most its motion can be, whatever the wind.
//   Trunk T: the soft stop keeps the lean under PLANT_LEAN_LIMIT (0.3) of the height for any raw lean; bendPlant clamps the
//   height fraction s to [0, 1], so the shear is never more than the tip's, and a tip the flutter lifts above `height` takes
//   no larger share; the pull-back to the old distance from the foot makes the chord at most 1.012 times the shear. 0.3 times
//   1.012 is 0.3036, held up to PLANT_TRUNK_REACH.
//   Branch B: outward squared is clamped to 2, the metres scale by min(1, height / PLANT_H_REF), the answer is clamped to
//   PLANT_ANSWER_MAX, the fade is at most 1.
//   Sprig F: the amplitude is flutterMetres * 2 * drag * (1 + PLANT_FLUTTER_GUST * answer) with the drag below 1 and the answer
//   at most PLANT_ANSWER_MAX, and the amplitude is multiplied by `flutter` (0 or 1 today, never above 1); the sine, the weight
//   clamp(1 - uv.y, 0, 1) and the fade are at most 1, and the direction is a unit vector.
// The bend gain is at most 1 (PlantWindTable.h), so `bend` is the whole of every term's share.
PF_PLANT_CONST PLANT_TRUNK_REACH = 0.31f;

PF_PLANT_FUNCTION float plantWindBound(float height, float bend, float branchMetres, float flutterMetres, float flutter)
{
    const float trunk  = PLANT_TRUNK_REACH * height * bend;
    const float branch = 2.0f * abs(branchMetres) * min(1.0f, height / PLANT_H_REF) * PLANT_ANSWER_MAX * bend;
    const float sprig  = 2.0f * (1.0f + PLANT_FLUTTER_GUST * PLANT_ANSWER_MAX) * abs(flutterMetres) * flutter * bend;
    return trunk + branch + sprig;
}
```

</details>

### The twin, and the margin

`Understory.vert.glsl` gets a twin, just as `Leaf.vert.glsl` did: a body, and two files that
include it. (Without the define the old text is left, to the byte.)

<details>
<summary>The three shaders</summary>

`Understory.vert.glsl`, all of it; `UnderstoryBody.glsl`, new; and `UnderstoryWind.vert.glsl`, new:

```glsl
// Shaders/Horizon/Understory.vert.glsl - Chapter 39 section 10: the understory's vertex stage. Chapter 56 section 4 moved its
// body to UnderstoryBody.glsl, which UnderstoryWind.vert.glsl includes with the wind on; this file is the body with it off.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "UnderstoryBody.glsl"
```

```glsl
// Shaders/Horizon/UnderstoryBody.glsl - Chapter 39 section 10: Leaf.vert.glsl for the understory, whose
// plants the GPU placed. Each comes as two instance-rate vertex attributes, not a model matrix: where it
// stands with its size, and the cosine and sine of its turn about +Y.
// Chapter 56 section 4: the body of both Understory.vert.glsl and UnderstoryWind.vert.glsl. The includer's #version, extension and
// (for the wind twin) `#define PF_PLANT_WIND` come first; with the define off, the preprocessor leaves exactly Chapter 39's text.

#include "FrameBlock.glsl"   // set 0 binding 0: frame.viewProjection

#ifdef PF_PLANT_WIND
#include "HorizonTypes.h"    // FlatDraw: its wind words are the run's
#include "PlantWind.glsl"

// The leaf layout's push range reaches this stage (vertex | fragment); only FlatDraw's first 48 bytes are read here.
layout(push_constant) uniform WindPush { FlatDraw draw; };
#endif

layout(location = 0) in vec3 inPosition;   // binding 0: the plant's own vertices, as Leaf.vert reads them
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;
layout(location = 3) in vec4 place;        // binding 1, once per instance: PlantInstance::place
layout(location = 4) in vec4 turn;         // and PlantInstance::turn

layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec3 worldNormal;
layout(location = 2) out vec2 uv;
layout(location = 3) flat out vec2 plantBase;
layout(location = 4) flat out uint coverageVertex;

// A turn about +Y by the angle whose cosine and sine are c and s, written out (Chapter 10 section 1): x and z
// mix, y stays.
vec3 turned(vec3 v, float c, float s)
{
    return vec3(c * v.x + s * v.z, v.y, -s * v.x + c * v.z);
}

void main()
{
    worldPosition = place.xyz + place.w * turned(inPosition, turn.x, turn.y);
    worldNormal   = turned(inNormal, turn.x, turn.y);   // a turn and one size for all axes: no normal matrix
#ifdef PF_PLANT_WIND
    // Keyed by where the plant stands (place.xyz, its foot), never by gl_InstanceIndex: the understory is compacted every
    // frame, so an index would shift every later plant's phase when a neighbour is culled. The height is the run's, in plant
    // space, times this plant's own size. A negative card phase: a fern's fronds are ribbons that move as one, and a bush's
    // cards give up their 0.1-cycle share of phase, so every vertex takes the smooth noise alone.
    worldPosition = plantWind(worldPosition, worldNormal, place.xyz, uintBitsToFloat(draw.windHeightBits) * place.w,
                              uintBitsToFloat(draw.windBendBits), uintBitsToFloat(draw.windFlutterBits), inUv.y, -1.0);
#endif
    uv            = inUv;
    plantBase     = place.xz;
    coverageVertex = uint(gl_VertexIndex);
    gl_Position   = frame.viewProjection * vec4(worldPosition, 1.0);
}
```

```glsl
// Shaders/Horizon/UnderstoryWind.vert.glsl - Chapter 56 section 4: Understory.vert.glsl's body with the plant bent on the
// world wind's fronts. A run whose material has wind draws with this while "Plants in the wind" is on; every other run, and
// every run with it off, draws with Understory.vert.glsl, which is Chapter 39's text.
#version 450
#extension GL_GOOGLE_include_directive : require
#define PF_PLANT_WIND
#include "UnderstoryBody.glsl"
```

</details>

<details>
<summary>In <code>HorizonDemo.h</code> and <code>HorizonDemo.cpp</code>: the margin, and the pipelines</summary>

In `HorizonDemo.h`: below the declaration of `RegisterPlantWind`; below
`m_plantWindSettings;`; and in place of the two comment lines above `m_leafPipelines`:

```cpp
    float                UnderstoryWindBound(const shared::PlantWind& amounts) const;   // Chapter 56 section 4: E_u, metres
```

```cpp
    float                              m_understoryWindHeight = 0.0f;   // section 4: the tallest fern, flower or bush's wind height
```

```cpp
    // [wind][understory][mode]: Chapter 56 section 2 adds the first index, the wind twins of the pipelines; section 4 fills
    // [1][1], the understory's (16 pipelines: eight base, eight wind).
```

In `HorizonDemo.cpp`, below the `static_assert` that ends with `"the wind's fade and cut
must end before the handover to impostors");`:

```cpp
// Chapter 56 section 4: the largest instance size the understory's generate pass gives a plant: its `float size = 0.8 + 0.4 *
// randomFloat(state)` (Shaders/Horizon/UnderstoryGenerate.comp.glsl, in main), whose draw is below 1.
constexpr float UNDERSTORY_MAX_SIZE = 0.8f + 0.4f;
```

In `RegisterPlantWind`, above the loop `for (const auto& entry : table.materials)`; and
behind the loop over the kinds, before it returns:

```cpp
        for (const char* kind : UNDERSTORY_PLANTS)   // section 4: the understory's largest wind height
        {
            if (std::string_view(kind) == species) { m_understoryWindHeight = std::max(m_understoryWindHeight, table.height); }
        }
```

```cpp
    shared::PlantWind block{};
    debug_panels::packSettingRows(PLANT_WIND_ROWS, m_plantWindSettings, block, true);
    Log::info(std::format("Horizon wind: the understory's margin E_u is {:.3f} m (wind height {:.2f} m times size {:.1f}, with the amounts at start).",
                          UnderstoryWindBound(block), m_understoryWindHeight, UNDERSTORY_MAX_SIZE).c_str());
```

Below `RegisterPlantWind`:

```cpp
// Chapter 56 section 4: E_u, the most the understory's plants move from where the generate pass put them, in metres: the bound
// (PlantWindSource.h) at the largest wind height an understory plant can have, with the amounts the frame carries. Flowers do
// not flutter (their material is not a leaf rule), but a fern and a bush's cards do, so flutter is 1: the margin's safe maximum,
// never short of what is drawn.
float HorizonDemo::UnderstoryWindBound(const shared::PlantWind& amounts) const
{
    return plant_wind::plantWindBound(m_understoryWindHeight * UNDERSTORY_MAX_SIZE, PLANT_BEND_GAIN, amounts.branchMetres,
                                      amounts.flutterMetres, 1.0f);
}
```

In `Record`, inside `if (understory)`, in place of the first two lines of the call of
`RecordCompute`:

```cpp
        // Chapter 56 section 4: what is culled must contain what is drawn. A bent plant leaves its rest sphere by at most E_u, so
        // the generate pass's inView (dot(n, c) + w < -radius, unit normals, so w is metres) tests radius + E_u: every plane's w
        // grows by it. The level of detail keeps the rest radius. With the switch off, nothing is added.
        scene::Frustum understoryView = scene::frustumFromViewProjection(frameData.viewProjection);
        if (m_plantWindOn)
        {
            const float margin = UnderstoryWindBound(frameData.plantWind);
            for (glm::vec4& plane : understoryView.planes) { plane.w += margin; }
        }
        if (auto result = m_understory.RecordCompute(commandBuffer, frame.frameIndex, m_cameraTransform.translation,
                                   understoryView, m_plantSettings.reach,
```

Farther down, in the lambda for `m_understory.Draw`:

```cpp
            BindLeafRun(cb, frame.frameIndex, material, true, skyOn, m_plantWindOn);   // Chapter 56 section 4: its wind twin
```

In `CreateLeafPipelines`, take out the line `if (wind != 0 && understory != 0) { continue;
}`. And this takes the place of the *first* line of `.vertexShader`. The second stays:

```cpp
                    .vertexShader           = understory ? (wind ? "Horizon/UnderstoryWind.vert.spv" : "Horizon/Understory.vert.spv")
```

In `BindLeafRun`, in place of the two lines of comment and the line with `windNumbers`:

```cpp
    // Chapter 56 section 2 (section 4 for the understory's row): the wind twin is chosen per frame and per material: the switch is
    // on and the material's wind is not zero. Every other run draws with Chapter 39's shaders and pushes zeros, which it ignores.
    const glm::vec3 windNumbers = windOn ? m_sceneRenderer.MaterialWind(material) : glm::vec3(0.0f);
```

In `DrawWindControls`, in place of the line that begins with `ImGui::TextWrapped("Trees:`:

```cpp
    ImGui::TextWrapped("Trees and understory: the same fronts (Plants in the wind); far forest: still past 450 m");
```

</details>

<a id="checkpoint-11"></a>

### Checkpoint 11: ferns that sway

Set the test to stage 4. Two files are new:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
```

Then build and run as at checkpoint 10. The test tries 153,600 vertices with the largest
numbers that there are:

```text
      E_u: the worst vertex moves 0.961511 of the margin over 153600 points; the sprig alone, 0.917433 of its term
PASS: plant wind, stage 4 (63 checks)
```

(`E_u` is the margin of the plants on the ground, and "the sprig" the flutter's part of it.)
So the margin holds, and it is not much too large. Go to the forest's floor:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Horizon --horizon-view "Forest floor" --msaa 4
```

The log names the margin, 0.709 m. The ferns sway with the trees above them. Hold the right
mouse button and turn, so that plants leave the picture. No other one jumps.

**Break it:** let each fern sway once more, and take its moment to begin from its place in
the buffer. For now, in `UnderstoryBody.glsl`, below the call of `plantWind`:

```glsl
    worldPosition.x += 0.3 * (worldPosition.y - place.y) * sin(3.0 * frame.time + float(gl_InstanceIndex));   // for now
```

As long as you stand still it looks good. **Predict** what you see when you turn. (On some
graphics cards it flickers even when you do not. Why?)

<details>
<summary>Check your answer</summary>

When you turn, plants at the edge of the picture leave the buffer, and others come in. So
the rest get other places, and jump to another moment of their swing. And the places are
given out in the order in which the invocations of the compute shader arrive. On some
graphics cards that is another order in every frame.

</details>

Then take the line out.

**And break the margin:** in the test, in `marginOf`, the last argument of `plantWindBound`
is 1.0f. Write 0.0f there, as if nothing fluttered. The worst vertex goes 2.64 times as far
as the margin then, and the check says so.

(Two things nobody has seen on a screen: the margin at work, and that Horizon really adds
it. The test knows only how large it is.)

## 5. Shadows that follow the crown

Stand in the "Wind wood" once more, and look at the ground. The crowns swing, and their
shadows lie still. Then look at the light and shade *on* a crown. It crawls over the leaves.

**Work it out:** why does it crawl?

<details>
<summary>Check your answer</summary>

The shadow pass draws the tree at rest. So the spots of shade stand where the crown *was*,
and the crown moves through them.

</details>

<a id="ch56-shadows"></a>

### Attempt CH56-shadows: one bend in every pass

- The camera's pass bends a vertex with numbers from the frame's block, from the instance
  and from the push constants. Which of these does the shadow pass have? ([Chapter 42,
  section 1](42-One-Wind.md#1-four-winds-in-one-frame) had this question.)
- When is a shadow *exactly* where its tree is?
- There are two more questions "is it in view?", one for the trees and one for what casts a
  shadow, in each cascade. What do both need now?

**Acceptance:** Checkpoint 12.

**Transfer:** the plants on the ground cast no shadows. If they did, with draws of their
own, where would their margin go? They never pass through `PrepareDraws`.

<details>
<summary>Hint 1: what the pass has</summary>

It has bound set 0, with the frame's block and the instances. `ShadowDrawData` has had three
free words since Chapter 19.

</details>

<details>
<summary>Hint 2: exactly</summary>

Not "with a similar formula". The same function, with the same numbers. Go through what
`plantWind` is given, one by one.

</details>

<details>
<summary>Hint 3: whose camera?</summary>

The motion fades out with the distance from the camera. In the shadow pass, is that the
light, or you?

</details>

<details>
<summary>Worked solution: the same function, everywhere</summary>

It has the first two, and the third fits into its free words. A shadow is where its tree is
when both passes call the same function with the same numbers: the frame's block, the foot
(the caster has its tree's own matrix), and the height, the bend and the flutter of the
material. The fade asks for `frame.cameraPosition`, and that is you, also in the shadow
pass.

Both questions need the margin of section 4: the trees one for the tallest tree there is,
and each caster its own.

**The transfer.** Into the planes, as in section 4, once for each cascade.

</details>

Three times the shadow and its tree do *not* agree. From 66 m on a tree casts the shadow of
a coarse stand-in, which leans with it but has no leaves that could flutter. **Show levels**
paints the trees with materials that have no wind, and so they stand still while their
shadows move. And there will be a switch that holds all shadows still, so that you can see
what you have won.

### The twin of the shadow pass

<details>
<summary>The words, and three shaders</summary>

In `SharedShaderTypes.h`, in `ShadowDrawData`, in place of `padding0` to `padding2`:

```cpp
    uint windHeightBits;                /*  4  Chapter 56 section 5: floatBitsToUint of the run's plant height in plant space,
                                              metres; 0 is rigid. Only ShadowDepthWind.vert reads the three. Words of the
                                              type the base had (uint), so no base shader's code changes (Release byte for
                                              byte; Debug once its names are stripped) when a struct member is named a float */
    uint windBendBits;                  /*  8  floatBitsToUint of the share of the lean this material takes, 0..1 (0: Still shadows) */
    uint windFlutterBits;               /* 12  floatBitsToUint of 1 for a leaf material, 0 for bark and every other */
```

`ShadowDepth.vert.glsl`, all of it; `ShadowDepthBody.glsl`, new; and
`ShadowDepthWind.vert.glsl`, new:

```glsl
// Shaders/Shadows/ShadowDepth.vert.glsl - Chapter 19: the model matrix per instance. Chapter 56 section 5 moved its body to
// ShadowDepthBody.glsl, which ShadowDepthWind.vert.glsl includes with the wind on; this file is the body with it off.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "ShadowDepthBody.glsl"
```

```glsl
// Shaders/Shadows/ShadowDepthBody.glsl - Chapter 19: the model matrix per instance.
// Chapter 56 section 5: the body of both ShadowDepth.vert.glsl and ShadowDepthWind.vert.glsl. The includer's #version, extension and
// (for the wind twin) `#define PF_PLANT_WIND` come first; with the define off, the preprocessor leaves exactly Chapter 19's text.

#ifdef PF_PLANT_WIND
#include "FrameBlock.glsl"   // set 0 binding 0: the camera pass's frame, vertex-visible in the shadow pass too (Chapter 42)
#include "PlantWind.glsl"
#endif
#include "SharedShaderTypes.h"

layout(location = 0) in  vec3 position;   // scene::Vertex, Chapter 11's vertex input
layout(location = 2) in  vec2 uv;
layout(location = 0) out vec2 outUv;      // read only by ShadowCutout.frag

layout(std140, set = 0, binding = 3) uniform ShadowBlock { ShadowData shadowData; };
layout(std430, set = 0, binding = 2) readonly buffer InstanceBuffer { InstanceData instances[]; };
layout(push_constant) uniform ShadowDrawBlock { ShadowDrawData draw; };

void main()
{
#ifdef PF_PLANT_WIND
    // The camera pass's own function, from the same frame, the same foot and the run's push: a caster keeps its tree's matrix
    // (Chapter 19 section 8), and a species has one wind height, so the shadow bends as the tree does. The flutter needs no
    // normal (section 3), so the unused one below is only the function's argument.
    InstanceData instance = instances[gl_InstanceIndex];
    vec4 world  = instance.model * vec4(position, 1.0);
    vec3 unused = vec3(0.0, 1.0, 0.0);
    world.xyz = plantWind(world.xyz, unused, instance.model[3].xyz, uintBitsToFloat(draw.windHeightBits) * length(instance.model[1].xyz),
                          uintBitsToFloat(draw.windBendBits), uintBitsToFloat(draw.windFlutterBits), uv.y, plantCardPhase(uint(gl_VertexIndex), uv.x, instance.model[3].xyz));
    gl_Position = shadowData.cascadeViewProjection[draw.cascade] * world;
#else
    gl_Position = shadowData.cascadeViewProjection[draw.cascade]
                * instances[gl_InstanceIndex].model * vec4(position, 1.0);
#endif
    outUv       = uv;
}
```

```glsl
// Shaders/Shadows/ShadowDepthWind.vert.glsl - Chapter 56 section 5: ShadowDepth.vert.glsl's body with the plant bent on the world
// wind's fronts, by the function the camera pass calls. A run whose material has wind draws with this while "Plants in the wind"
// is on and the demo registered material wind; every other run, and every other demo, draws with ShadowDepth.vert.glsl.
#version 450
#extension GL_GOOGLE_include_directive : require
#define PF_PLANT_WIND
#include "ShadowDepthBody.glsl"
```

</details>

Only Horizon has plants that bend. So `ShadowMaps` makes the two new pipelines only when
somebody asks for them. They differ from the old ones in one shader. So what they have in
common becomes a function.

<details>
<summary>In <code>ShadowMaps.h</code> and <code>ShadowMaps.cpp</code></summary>

In `ShadowMaps.h`: below the declaration of `CreatePipelines`; in place of the one line of
`CasterPipeline`; between the line of `SHADOW_FORMAT` and the declaration of `FitCascades`;
and below `m_cutoutPipeline`:

```cpp
    // Chapter 56 section 5: the twins of the two caster pipelines, with ShadowDepthWind.vert in place of ShadowDepth.vert (same
    // layouts, same state), made only by a demo that registers material wind: every other demo keeps two pipelines. After CreatePipelines.
    InitializationResult CreateWindPipelines(VkPipelineCache cache);
    bool                 HasWindPipelines() const { return m_windOpaquePipeline != VK_NULL_HANDLE; }
```

```cpp
    VkPipeline             CasterPipeline(bool cutout, bool wind = false) const
    {
        if (wind) { return cutout ? m_windCutoutPipeline : m_windOpaquePipeline; }
        return cutout ? m_cutoutPipeline : m_opaquePipeline;
    }
```

```cpp
    void DestroyWindPipelines();                                // Chapter 56 section 5
```

```cpp
    VkPipeline       m_windOpaquePipeline = VK_NULL_HANDLE;   // Chapter 56 section 5: the wind twins of those two
    VkPipeline       m_windCutoutPipeline = VK_NULL_HANDLE;
```

In `ShadowMaps.cpp`, above `ShadowMaps::CreatePipelines`:

```cpp
// One caster pipeline: depth only, no color attachments, no fragment shader for opaque casters (`fragmentShader` null), one sample
// whatever the scene uses. Depth bias is dynamic so the panel can tune it; culling is off (section 4). The shadow vertex shader
// reads only position (location 0) and uv (location 2) of scene::Vertex. Describing the other two would work, with a warning
// per pipeline that nothing consumes them.
static VkPipeline createCasterPipeline(VkDevice device, VkPipelineCache cache, const char* vertexShader,
                                       const char* fragmentShader, VkPipelineLayout layout, VkFormat depthFormat)
{
    const VkDynamicState biasStates[] = { VK_DYNAMIC_STATE_DEPTH_BIAS_ENABLE, VK_DYNAMIC_STATE_DEPTH_BIAS,
                                          VK_DYNAMIC_STATE_FRONT_FACE, VK_DYNAMIC_STATE_CULL_MODE };
    const std::array<VkVertexInputAttributeDescription, 2> attributes = {
        meshVertexAttributes()[0], meshVertexAttributes()[2],
    };
    GraphicsPipelineDesc desc{
        .vertexShader     = vertexShader,
        .vertexBindings   = meshVertexBindings(),
        .vertexAttributes = attributes,
        .depthFormat      = depthFormat,
        .depthTest        = true,
        .depthWrite       = true,
        .depthCompare     = depthCompareOp(DepthConvention::Conventional),
        .cullMode         = VK_CULL_MODE_NONE,
        .dynamicStates    = biasStates,
        .layout           = layout,
    };
    if (fragmentShader != nullptr) { desc.fragmentShader = fragmentShader; }
    return createGraphicsPipeline(device, cache, desc);
}
```

In `CreatePipelines`, in place of everything from the comment that begins with
`// Depth only: no color attachments` to the line that makes `m_cutoutPipeline`:

```cpp
    // Depth only (createCasterPipeline's comment says what that means).
    m_opaquePipeline = createCasterPipeline(m_context.device, cache, "Shadows/ShadowDepth.vert.spv", nullptr, m_opaqueLayout, SHADOW_FORMAT);
    m_cutoutPipeline = createCasterPipeline(m_context.device, cache, "Shadows/ShadowDepth.vert.spv",
                                            "Shadows/ShadowCutout.frag.spv", m_cutoutLayout, SHADOW_FORMAT);
```

And below `CreatePipelines`. `DestroyWindPipelines();` also becomes the first line of
`DestroyPipelines`:

```cpp
// Chapter 56 section 5: the same two pipelines with the wind twin's vertex shader.
InitializationResult ShadowMaps::CreateWindPipelines(VkPipelineCache cache)
{
    if (m_opaqueLayout == VK_NULL_HANDLE || m_cutoutLayout == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("The shadow wind pipelines need CreatePipelines first.");
    }
    DestroyWindPipelines();
    m_windOpaquePipeline = createCasterPipeline(m_context.device, cache, "Shadows/ShadowDepthWind.vert.spv", nullptr, m_opaqueLayout, SHADOW_FORMAT);
    m_windCutoutPipeline = createCasterPipeline(m_context.device, cache, "Shadows/ShadowDepthWind.vert.spv",
                                                "Shadows/ShadowCutout.frag.spv", m_cutoutLayout, SHADOW_FORMAT);
    if (m_windOpaquePipeline == VK_NULL_HANDLE || m_windCutoutPipeline == VK_NULL_HANDLE)
    {
        DestroyWindPipelines();
        return InitializationResult::failure("Creating the shadow caster wind pipelines failed.");
    }
    return InitializationResult::success();
}

void ShadowMaps::DestroyWindPipelines()
{
    vkDestroyPipeline(m_context.device, m_windCutoutPipeline, nullptr);
    vkDestroyPipeline(m_context.device, m_windOpaquePipeline, nullptr);
    m_windCutoutPipeline = m_windOpaquePipeline = VK_NULL_HANDLE;
}
```

</details>

<details>
<summary>In <code>SceneRenderer.h</code> and <code>SceneRenderer.cpp</code>: the choice, and the casters' margin</summary>

In `SceneRenderer.h`, below `MaterialWind`, and below `m_materialWind`:

```cpp
    // Chapter 56 section 5: once, after the last SetMaterialWind, makes the shadow pass's wind twins (two pipelines). A demo that
    // never registers material wind never calls it and keeps the two Chapter 17 pipelines.
    [[nodiscard]] InitializationResult EnableMaterialWindShadows() { return m_shadows.CreateWindPipelines(m_pipelineCache); }
    // What a frame's wind draws with, set by the demo each frame before PrepareDraws: whether the plants are bending at all, the
    // amounts the frame block carries (the cull margins read them), and Still shadows (the cascades push bend 0). Off, the
    // default, every shadow run draws with Chapter 17's pipeline and every caster bound is exact.
    struct MaterialWindFrame
    {
        bool              on            = false;
        bool              stillShadows  = false;
        shared::PlantWind amounts{};
    };
    void SetMaterialWindFrame(const MaterialWindFrame& frame) { m_windFrame = frame; }
```

```cpp
    MaterialWindFrame              m_windFrame;                  // section 5: this frame's switch and amounts
```

In `SceneRenderer.cpp`, behind the engine's includes, with `#include <bit>` below
`#include <algorithm>`:

```cpp
#include "PlantWindSource.h"   // Chapter 56 section 4: plantWindBound, the margin a bending caster's bounds grow by
```

In `PrepareDraws`, inside the casters' `if`, below the line that sets `frame.bounds[instance]`:

```cpp
                // Chapter 56 section 5: what is culled must contain what is drawn. A caster whose material bends leaves its
                // rest box by at most this slot's E (its own height, bend and flutter), so the box grows by it; off, by 0.
                const glm::vec3 wind = MaterialWind(item.material);
                if (m_windFrame.on && wind.x > 0.0f && wind.y > 0.0f)
                {
                    const float margin = plant_wind::plantWindBound(wind.x * glm::length(glm::vec3(item.world[1])), wind.y,
                                                                    m_windFrame.amounts.branchMetres,
                                                                    m_windFrame.amounts.flutterMetres, wind.z);
                    frame.bounds[instance].min -= glm::vec3(margin);
                    frame.bounds[instance].max += glm::vec3(margin);
                }
```

In `Shutdown`, below `m_materialWind.clear();`:

```cpp
    m_windFrame = {};             // Chapter 56 section 5: the demo sets this frame's switch again each frame
```

In `RecordShadows`, take out the line `const shared::ShadowDrawData push{ .cascade =
cascade, ...
};` above `bindRun`. And in `bindRun`, in place of the line with `vkCmdBindPipeline`:

```cpp
            // Chapter 56 section 5: the wind twin is chosen per frame and per material: the switch is on, the demo made the twins,
            // and the material's wind is not zero. Every other run draws with Chapter 17's pipeline and pushes zeros, which it
            // ignores. Still shadows pushes bend 0 in the cascades only: the twin then leaves every vertex where it rests.
            const glm::vec3 wind = (m_windFrame.on && m_shadows.HasWindPipelines()) ? MaterialWind(run.material) : glm::vec3(0.0f);
            const bool      bends = wind.x > 0.0f && wind.y > 0.0f;
            const shared::ShadowDrawData push{
                .cascade         = cascade,
                .windHeightBits  = std::bit_cast<uint32_t>(bends ? wind.x : 0.0f),
                .windBendBits    = std::bit_cast<uint32_t>(bends && !m_windFrame.stillShadows ? wind.y : 0.0f),
                .windFlutterBits = std::bit_cast<uint32_t>(bends ? wind.z : 0.0f) };
            vkCmdBindPipeline(runCb, VK_PIPELINE_BIND_POINT_GRAPHICS, m_shadows.CasterPipeline(material.cutout, bends));
```

</details>

<details>
<summary>In <code>HorizonDemo.h</code> and <code>HorizonDemo.cpp</code>: three views, a switch, and the trees' margin</summary>

In `HorizonDemo.h`, below the declaration of `UnderstoryWindBound`, and below
`m_understoryWindHeight`:

```cpp
    float                TreeWindBound(const shared::PlantWind& amounts) const;         // Chapter 56 section 5: the trees' E, metres
```

```cpp
    float                              m_treeWindHeight = 0.0f;         // section 5: the taller of the oak's and the pine's
    bool                               m_stillShadows = false;          // section 5: "Still shadows", bend 0 in the cascades' pushes only
```

In `HorizonDemo.cpp`, in place of the comment line that begins with `// Section 3 adds` and
of `WIND_VIEWS`:

```cpp
// Section 3 adds "Oak at 10 m": the oak at (-377.6, 694.1) 10 m ahead, its crown in frame, the camera on the slope below it.
// Section 5 adds three views of one lone oak, the one at (1101.3, 133.0) (scale 1.175, no other tree within 57 m), looking along +Z with
// the wind running left to right and Horizon's sun behind the tree: "Lone tree" (34 m back: its ground shadow runs toward the camera,
// inside one cascade, beside its crown), "Frustum edge" (the tree 47 m to the left; it frames one crown just past the left edge of the
// frame. The reference's run saw no crown enter the frame from it: stage 5 of PlantWindTests checks the bound's size, and nothing checks that the
// margin is applied) and "Cascade edge" (38 m back: the shadow, and the crown, cross the split at 34.3 m).
constexpr std::array<View, 6> WIND_VIEWS{ {
    { "Wind edge", { 808.0f, -60.0f }, 2.5f, 180.0f, -2.0f },
    { "Wind wood", { -380.0f, 700.0f }, 4.0f, -35.0f, -3.0f },
    { "Oak at 10 m", { -381.3f, 703.3f }, 2.5f, -22.0f, 33.0f },
    { "Lone tree", { 1097.8f, 99.0f }, 8.0f, 180.0f, -8.0f },
    { "Frustum edge", { 1054.2f, 99.0f }, 8.0f, 180.0f, -8.0f },
    { "Cascade edge", { 1097.8f, 95.0f }, 8.0f, 180.0f, -8.0f },
} };
```

In `DrawWindControls`, below the box **Plants in the wind**:

```cpp
        debug_panels::checkbox("Still shadows", &m_stillShadows);   // section 5: the cascades push bend 0, the camera pass bends
```

In `Record`, in place of the first line of the call of `m_props.CollectDraws`:

```cpp
    // Chapter 56 section 5: what is culled must contain what is drawn. A bent tree leaves its rest box by at most E, so every plane's
    // w grows by it while the switch is on; with it off nothing is added. The cascades' margins are PrepareDraws's.
    scene::Frustum treeView = scene::frustumFromViewProjection(frameData.viewProjection);
    if (m_plantWindOn)
    {
        const float margin = TreeWindBound(frameData.plantWind);
        for (glm::vec4& plane : treeView.planes) { plane.w += margin; }
    }
    m_sceneRenderer.SetMaterialWindFrame({ .on = m_plantWindOn, .stillShadows = m_stillShadows, .amounts = frameData.plantWind });
    m_props.CollectDraws(treeView, m_cameraTransform.translation,
```

Below `UNDERSTORY_MAX_SIZE`:

```cpp
// Chapter 56 section 5: the largest scale Terrain::TreeInCell gives a tree (scale = 0.8 + 0.4 r, r in [0, 1)).
constexpr float TREE_MAX_SCALE = 0.8f + 0.4f;
```

In `RegisterPlantWind`, above the loop `for (const char* kind : UNDERSTORY_PLANTS)`; and in
place of `shared::PlantWind block{};` and the line below it:

```cpp
        if (std::string_view(species) == "OakTree" || std::string_view(species) == "PineTree")   // section 5: the trees' tallest
        {
            m_treeWindHeight = std::max(m_treeWindHeight, table.height);
        }
```

```cpp
    if (auto result = m_sceneRenderer.EnableMaterialWindShadows(); !result) { return result; }   // section 5: the shadow twins
    shared::PlantWind block{};
    debug_panels::packSettingRows(PLANT_WIND_ROWS, m_plantWindSettings, block, true);
    Log::info(std::format("Horizon wind: the trees' margin E is {:.3f} m (wind height {:.2f} m times scale {:.1f}, with the amounts at start).",
                          TreeWindBound(block), m_treeWindHeight, TREE_MAX_SCALE).c_str());
```

And above `UnderstoryWindBound`:

```cpp
// Chapter 56 section 5: E, the most a tree's vertex moves from where it rests, in metres: the same bound at the tallest tree's wind
// height (the oak's or the pine's) times the largest scale a tree is placed at (Terrain::TreeInCell, 0.8 + 0.4 r). Every tree
// material takes the whole bend gain, and the leaves flutter, so flutter is 1. Houses and rocks are tested against the grown
// frustum too: a few more draws, the same picture.
float HorizonDemo::TreeWindBound(const shared::PlantWind& amounts) const
{
    return plant_wind::plantWindBound(m_treeWindHeight * TREE_MAX_SCALE, PLANT_BEND_GAIN, amounts.branchMetres,
                                      amounts.flutterMetres, 1.0f);
}
```

</details>

<a id="checkpoint-12"></a>

### Checkpoint 12: a shadow that swings with its tree

Set the test to stage 5, generate, build and run. It ends with

```text
      E_u: the worst vertex moves 0.961511 of the margin over 153600 points; the sprig alone, 0.917433 of its term
      E: the worst tree vertex moves 0.952408 of the trees' margin, and 0.971504 of its caster's, over 144000 points
      T: the worst trunk vertex moves 0.978109 of the trunk's term over 254016 points
PASS: plant wind, stage 5 (72 checks)
```

Then look at a tree that stands alone:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Horizon --horizon-view "Lone tree" --msaa 4
```

Its shadow lies on the grass between you and the oak, and swings with the crown.

  ![Horizon at the Lone tree view: one oak in the middle of a grassy slope, its shadow on the grass in front of it, other trees farther off.](images/56-lone-tree.png)

Now tick **Still shadows**, in **Wind**, **Plants in the wind**. **Predict** the shadow on
the ground, and the shade on the crown. Then look.

<details>
<summary>What you see</summary>

The shadow on the ground stands still, and the shade crawls over the leaves. That is how it
looked at the beginning of this section.

</details>

The log has a second margin now. For the trees it is 5.778 m. **Work it out:** in an
ordinary gust the top of an oak goes over by 0.8 m. Why is the margin seven times as large?

<details>
<summary>Check your answer</summary>

It has to hold whatever the wind does, and for the tallest tree. That is a pine of 14.04 m,
1.2 times as large as in its file: 16.85 m. The trunk goes to its limit, 0.31 of that, which
is 5.22 m. Then come 0.45 m for the branches and 0.105 m for the leaves.

</details>

Two more places are worth a look. At "Cascade edge" the shadow lies across the border
between two cascades. (**Show cascades**, in the window of the shadows, paints them.) Is
there a step in it? There should be none, for both sides call the same function. And at
"Frustum edge" a crown stands just outside of the picture. When this was run, no leaf ever
leaned in, with the margin or without it.

**Without wind it is the old picture still.** Both programs, two views, without the plants' wind:

```powershell
foreach ($view in 'Forest floor', 'Coast')
{
    $name = $view -replace ' ', '-'
    & ..\SandboxGame-before-56\SandboxGame.exe --demo Horizon --horizon-view $view --sky off --msaa 4 `
        --width 1600 --height 900 --fixed-dt 0.016666667 --frames 120 --capture-output "$name-before.bmp"
    & ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Horizon --horizon-view $view --sky off --msaa 4 `
        --plant-wind 0 --width 1600 --height 900 --fixed-dt 0.016666667 --frames 120 --capture-output "$name-calm.bmp"
}
Get-FileHash Forest-floor-before.bmp, Forest-floor-calm.bmp, Coast-before.bmp, Coast-calm.bmp
```

Each pair has one hash. (On an RTX 5090. If yours differ, Chapter 42, section 1 says how to
judge that.)

**Break it:** in the test, in `stage5`, in the line that calls `trunkTerm`, write `0.30f` in
place of `pw::PLANT_TRUNK_REACH`. So the trunk is allowed to go only as far as it leans,
without the little that the pull back adds. The line with `T:` says 1.0107 then, and one
check fails.

Next in this chapter: [Parts 3 and 4 — Once a frame, and the clouds aloft](EverythingBendsOnceAFrame.md), sections 6 to 8.
