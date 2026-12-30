# 37 — Objects at a Distance, page 2: levels of detail, and trees

> **The finished program** has the prepared exercises and the tests that this page names. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).
> What you type goes into yours.

**Chapter 37's pages:** [1. Part 1 — Objects on the ground](37-Objects-At-A-Distance.md) · **2. Parts 2 and 3 — Levels
of detail, and trees** · [3. Part 4 — Shadows, timers, and a real model](ObjectsShadowsAndTimers.md).

[Page 1](37-Objects-At-A-Distance.md) ended with sixty houses and three towers that stand on the ground as it is drawn
([section 4](37-Objects-At-A-Distance.md#4-the-ground-as-it-is-drawn)). Every one of them shows `LOD0`, at 30 m as at 3 km.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 8, in section 5 | A level for each thing, by its height on the screen | Three colors, and two faults |
| 9, end of section 5 | What repairs them | The same again, without the faults |
| 10, in section 6 | Where trees do not grow | A green island, and something is missing |
| 11, in section 6 | A noise | What was missing |
| 12, in section 6 | The same rule in C++ | A number that agrees with the ground under you |
| 13, in section 7 | Trees, and a slot for each of them | A wood that comes along, and a fault at its edge |
| 14, in section 7 | What repairs it | The same flight once more |
| 15, in section 7 | A clock | What all this costs the CPU |
| 16, end of section 7 | Less work | A smaller number |

---

<a id="objects-lod"></a>

# Part 2 — Levels of detail (section 5)

## 5. Height on screen

### How tall a thing looks

At checkpoint 4 you wrote down two distances. From there on a simpler house was good enough.

**Work it out:** can you use the same two distances for the keep, which is 86 m high? And
for a rock of 1 m? And what if you make the window twice as high?

<details>
<summary>Check your answer</summary>

No, in none of the three cases. The keep is twelve times as high as the house. It looks as
large as the house does from a twelfth of the distance. The rock looks the same from much
nearer. And with twice as many lines everything is twice as many pixels high.

So what you have judged was not a distance. It was a size on the *screen*.

</details>

So the program works out how high a thing is on the screen, in pixels. It takes the ball
around `LOD0`. The radius of this ball is half the diagonal of the mesh's box (Chapter 12,
section 10). A ball looks the same from every side, so a thing does not change its level
because you walk around it.

You know the rest from Chapter 35. What is 1 m tall and 1 m away is (*H*/2) / tan(θ/2) pixels high,
where *H* is the height of the window and θ the angle of the lens. A ball of the radius *r* is 2*r*
tall. At the distance *d* that makes

$$
p = \frac{2r}{d} \cdot \frac{H / 2}{\tan(\theta / 2)} = \frac{r \thinspace H}{d \thinspace\tan(\theta / 2)}
$$

*H* / tan(θ/2) is the same for all things in a frame. In the code it is called
`screenScale`. With 720 lines and your lens of 60° it is 1,247.

**Work it out:** the ball around the house has a radius of 7.6 m. How high is it on the
screen, from 200 m away?

<details>
<summary>Check your answer</summary>

7.6 · 1,247 / 200 = 47 pixels. The house itself, from the ground to its ridge, is only 22
pixels high, because the ball goes around the base and the corners, too. That does not
matter. It is a measure, and it is the same measure for all.

</details>

<details>
<summary>What this measure leaves out</summary>

At the edge of a wide picture things look larger than the formula says, because the picture is
stretched there. So a house at the edge can get a level that is a little too simple. If that is not
good enough for you, use the depth along the view in place of the distance (Chapter 10, section 4).

</details>

### Three lines

Three numbers say what is good enough. They go above the class in `Props.h`, with what the panel can
change and what it shows:

```cpp
// Section 5: the height on screen, in pixels, below which each level gives way to the next: LOD0 above 150,
// LOD1 down to 40, LOD2 down to 4, nothing below that.
inline constexpr std::array<float, 3> LOD_PIXELS{ 150.0f, 40.0f, 4.0f };

// Section 5: the "level" past the last line, which is not drawn.
inline constexpr uint32_t LOD_HIDDEN = 3;

// What the panel changes. The demo keeps it, so it survives Teardown.
struct PropSettings
{
    float lodBias     = 1.0f;    // section 5: every height on screen is multiplied by it
    bool  freezeLod   = false;   // section 5: every object keeps its level
    bool  showLevels  = false;   // section 5: a color per level, which the demo draws
};

// What the last Update found, for the panel.
struct PropCounts
{
    std::array<uint32_t, 4> levels{};   // section 5: objects at LOD0, LOD1, LOD2, and hidden
};
```

A thing shows `LOD0` as long as it is 150 pixels high or more, then `LOD1` down to 40, then
`LOD2` down to 4. What is smaller than that is not drawn at all.

**Work it out:** from which distances on does the house change, in a window of 720 lines?
Compare that with the two distances that you wrote down.

<details>
<summary>Check your answer</summary>

*d* is *r* · 1,247 / *p*. That makes 63 m for 150 pixels, 236 m for 40, and 2.4 km for 4.

Were yours longer? That is likely: in 720 lines the door can still be seen from 236 m away.
Then change the 150 and the 40. Were they shorter? Then you are content with less than this
program, or your window is smaller. The two numbers are nothing but somebody's eyes.

</details>

**Write `chooseLevel`**, for now in its simplest form. It goes below `ASSET_FILES` in
`Props.cpp`, and gives the first level whose line the object reaches, or `LOD_HIDDEN`:

```cpp
static uint32_t chooseLevel(float pixels, uint32_t current);
```

`current` is the level that the object has now. You do not need it yet.

<details>
<summary><code>chooseLevel</code>, for now</summary>

```cpp
// For now: the first level whose line the object reaches.
static uint32_t chooseLevel(float pixels, uint32_t /*current*/)
{
    uint32_t level = 0;
    while (level < LOD_HIDDEN && pixels < LOD_PIXELS[level])
    {
        ++level;
    }
    return level;
}
```

</details>

An `Asset` has to know its ball, an `Object` its level, and each mesh the level it belongs
to. In `Props.h` these go to the end of `Asset`, to the end of `Object`, to the end of the
public part, and to the members:

```cpp
        glm::vec3               centre{ 0.0f };
        float                   radius   = 0.0f;

        uint32_t                        level = LOD_HIDDEN;

    uint32_t          MeshLevel(uint32_t mesh) const { return m_meshLevels[mesh]; }   // section 5: 0 to 2
    const PropCounts& Counts() const { return m_counts; }

    std::vector<uint32_t>   m_meshLevels;   // section 5: by mesh index, the level it belongs to
    PropCounts              m_counts;       // section 5
```

`LoadAsset` fills that in. The first line goes below the one that makes `asset`, the second
one below the line that sets `asset.meshes[level]`, and the last block above `push_back`:

```cpp
    m_meshLevels.resize(m_scene.MeshCount(), 0);

        m_meshLevels[asset.meshes[level]] = level;   // section 5's colors

    // The sphere around LOD0's box: what section 5 measures on screen.
    const scene::Aabb& box = m_scene.GetMesh(asset.meshes[0]).bounds;
    asset.centre   = 0.5f * (box.min + box.max);
    asset.radius   = 0.5f * glm::length(box.max - box.min);
```

`Update` has to know where you are, how large the picture is, and what the panel says. In
`Props.h` its declaration becomes

```cpp
    // Every frame, before CollectDraws. Section 4: every object stands on the ground as the rings draw it now.
    // Section 5: and takes the level that its height on screen asks for. `screenScale` is the viewport's height in
    // pixels over tan(fov / 2): something r metres in radius and d metres away is r * screenScale / d pixels tall.
    void Update(const Terrain& terrain, const TerrainSettings& terrainSettings, glm::vec2 ringCenter,
                glm::vec3 camera, float screenScale, const PropSettings& settings);
```

and in `Props.cpp` it gets the same head. In its loop the first line comes at the top, and
the second one below `base`:

```cpp
        const Asset& asset = m_assets[object.asset];

        const float     distance = glm::distance(base + asset.centre * object.scale, camera);
```

This goes to the end of the loop. And above the loop stands `m_counts = {};`, so that each frame
counts anew.

```cpp
        // Section 5: the level for its height on screen, unless the panel froze them.
        if (!settings.freezeLod)
        {
            const float pixels = settings.lodBias * asset.radius * object.scale * screenScale / std::max(distance, 0.001f);
            object.level = chooseLevel(pixels, object.level);
        }
        for (uint32_t level = 0; level < 3; ++level)
        {
            m_scene.SetVisible(object.levels[level], level == object.level);
        }
        ++m_counts.levels[object.level];
```

Every node that is visible is drawn. So for each object exactly one of the three may be visible. In
`AddObject` the two lines that hide `LOD1` and `LOD2` are not needed any more. Take them out.

`Record` works out `screenScale` and hands everything over. This takes the place of the call and its
comment:

```cpp
    // Chapter 37: the props. Each takes its level and stands on the ground as it is drawn now (sections 4, 5);
    // then what the camera sees (section 2).
    const float screenScale = static_cast<float>(extent.height) / std::tan(0.5f * m_camera.verticalFov);
    m_props.Update(m_terrain, m_terrainSettings, m_ringCenter, m_cameraTransform.translation, screenScale,
                   m_propSettings);
```

### Seeing the levels

If all goes well, you see nothing of all this. So the panel gets a view that shows it: red
for `LOD0`, yellow for `LOD1`, blue for `LOD2`. The flat pipeline paints one color for each
material. So the view gives other materials to the draws. In `HorizonDemo.h`, which needs
`<array>` now, next to `m_draws` and next to `m_props`:

```cpp
    std::array<uint32_t, 3>        m_levelMaterials{};

    PropSettings                    m_propSettings;
```

In `HorizonDemo.cpp`, below `VIEWS`:

```cpp
// Chapter 37 section 5: each level's color in the "Show levels" view: red, yellow, blue.
constexpr std::array<glm::vec3, 3> LEVEL_COLORS{ { { 0.8f, 0.1f, 0.1f }, { 0.8f, 0.7f, 0.1f }, { 0.1f, 0.3f, 0.9f } } };
```

In `Setup`, below `CreatePlates`:

```cpp
    for (uint32_t level = 0; level < 3; ++level)                           // Chapter 37 section 5
    {
        if (auto result = AddFlatMaterial(std::format("LOD{}", level).c_str(), LEVEL_COLORS[level], m_levelMaterials[level], true); !result) { return result; }
    }
```

These lines swap the materials in `Record`:

```cpp
    if (m_propSettings.showLevels)   // Chapter 37 section 5: each draw in its level's color
    {
        for (scene::DrawItem& draw : m_draws)
        {
            draw.material = m_levelMaterials[m_props.MeshLevel(draw.mesh)];
        }
    }
```

**Work it out:** `MeshLevel` looks a mesh up in a list that has one entry for each mesh of
the props. Do these lines go above the lines that add the plates, or below them?

<details>
<summary>Check your answer</summary>

Above, right below `CollectDraws`. The mesh of the plates came after those of the props, so
its number is not in the list, and you would read past the end. Then you get wrong colors or
a crash.

</details>

And at the end of `DrawPropControls`:

```cpp
    // Section 5: the levels, how many objects show each, and the bias.
    const PropCounts& counts = m_props.Counts();
    ImGui::Text("LOD0 %u  LOD1 %u  LOD2 %u  hidden %u", counts.levels[0], counts.levels[1], counts.levels[2],
                counts.levels[3]);
    ImGui::Checkbox("Show levels", &m_propSettings.showLevels);
    ImGui::SameLine();
    ImGui::Checkbox("Freeze levels", &m_propSettings.freezeLod);
    pf::debug_panels::sliderFloat("LOD bias", &m_propSettings.lodBias, 0.25f, 4.0f, "%.2f", ImGuiSliderFlags_Logarithmic);
```

**LOD bias** multiplies every height. With 0.25 each thing takes the level that it would
have at four times the distance. That is the one knob to turn if a graphics card is too
slow. **Freeze levels** lets each thing keep the level that it has, so that you can fly up
to it and look.

### Checkpoint 8: levels, and two faults

Build, click **Village**, and tick **Show levels**. The houses of the village are yellow,
and so are the nearest rocks. What is farther away is blue. (In a window with many lines
some things have a finer level.) Fly up to a house until it turns red. Untick the box and
look at the same change without colors. Do you see it?

Now look for two faults, with **Show levels** on.

1. Fly back until a house turns blue. Then tap S and W in turn. What does the house do?
2. Click **Far side**. On the skyline, in the middle, stands the keep, 7.5 km away. Now drag
   **LOD bias** down to 0.25. What happens to the keep? Is that right? (If your window has
   more than 1,300 lines, make it smaller for this.)

<details>
<summary>What you see</summary>

1. It changes with every tap: box, house, box, house. When you fly, some thing on the island
   crosses a line at every moment. Each change is a small jump that catches the eye, and a
   thing close to a line can jump again and again.
2. It is gone. In 720 lines it was 9 pixels high by the measure, and now it is 2. Below 4
   pixels nothing is drawn. That is right for a rock. But the keep is how you know where the
   summit is, from anywhere on the island.

</details>

### There and back

**Work it out:** a house is 41 pixels high, and shows `LOD1`. You move back a little, and it
is 39. You come again, and it is 41. Must it change twice? What could the program use to
tell the way there from the way back?

<details>
<summary>Check your answer</summary>

It need not change at all. Nobody notices if `LOD1` stays until 34 pixels, or if the box
stays until 46. And the program knows on which side of the line the house is: that is the
level it has now, `current`. So the line can lie somewhere else for each direction.

</details>

This number says how far, above the class in `Props.h`:

```cpp
// Section 5: a change needs the height past the line by LOD_HYSTERESIS, 15 % of the line, in the direction it goes,
// so an object close to a line does not flicker.
inline constexpr float                LOD_HYSTERESIS = 0.15f;
```

<a id="ch37-lod-follows-projected-size"></a>

### Attempt CH37-lod-follows-projected-size: a level that is a little sticky

Write `chooseLevel` once more. A thing gets a coarser level only when it is 15 % below the
line. It gets the finer one back only when it is 15 % above it. Between the two it keeps
what it has. There are three lines, and this holds for each of them. A thing can also cross
two lines at once, if you click a button.

**Acceptance:** Work it out by hand first. A house shows `LOD1`, and then it is so many
pixels high, one frame after the other: 41, 37, 35, 33, 37, 44, 45, 47. Which level does it
have each time? Then checkpoint 9.

**Transfer:** You stand still, and make the angle of the lens smaller. What do the levels
do? Which line of the program takes care of it?

<details>
<summary>Hint 1: two lines out of one</summary>

Each line has two places now, at 0.85 and at 1.15 times its number. Which one counts depends
on where the thing is.

</details>

<details>
<summary>Hint 2: on which side it is</summary>

Go through the lines as before, from the finest one on. At line number `level`: if `current`
is greater than `level`, the thing is already past this line. Then it has to climb higher to
come back.

</details>

<details>
<summary>Hint 3: who remembers</summary>

Each object keeps its own level from frame to frame, in `Object::level`, and hands it to the
function. The function itself remembers nothing. So you can test it with a row of heights:
what comes out goes in again as `current`.

</details>

<details>
<summary>With PowerShell 7: this attempt as a prepared exercise</summary>

You need PowerShell 7 and a checkout of `reference-main`. At its root:

```powershell
.\Tests\TutorialHarness\Stages\Invoke-LearningStage.ps1 -Stage ch37-lod -Variant Starter -ExpectIncomplete
.\Tests\TutorialHarness\Stages\Invoke-LearningStage.ps1 -Stage ch37-lod -Variant Solution
```

The first line makes a copy of the finished engine in which `chooseLevel` has no margin,
builds it, and runs a check. The check has to fail, with lines such as
`FAIL: hysteresis-coarser-0`. In the copy the function is in
`Source/PillowFort/Demos/Horizon/LevelOfDetail.h`. The second line makes another copy, with
the answer in it. [Working a prepared exercise](ReferenceSolutions.md#working-a-prepared-exercise) says how to go on.

</details>

<details>
<summary>Worked solution: <code>chooseLevel</code></summary>

```cpp
// Section 5: the level for an object `pixels` tall on screen that is at `current` now. Each line moves
// LOD_HYSTERESIS away from the side the object is on: past a line (coarser), it needs 15 % more to come back;
// at or before it, 15 % less to go.
static uint32_t chooseLevel(float pixels, uint32_t current)
{
    uint32_t level = 0;
    while (level < LOD_HIDDEN)
    {
        const float margin = current > level ? 1.0f + LOD_HYSTERESIS : 1.0f - LOD_HYSTERESIS;
        if (pixels >= LOD_PIXELS[level] * margin)
        {
            break;
        }
        ++level;
    }
    return level;
}
```

The line at 40 has become two, at 34 and at 46. So the row of levels is 1, 1, 1, 2, 2, 2,
2, 1. For the house that means, in 720 lines: it turns into a box 278 m away, and back into a
house 206 m away. Between the two nothing happens, however often you go back and forth. This
is called **hysteresis**.

A new object begins at `LOD_HIDDEN`, past all lines. So it needs 15 % more for its first level.

**The transfer.** Everything gets larger on the screen, and the things take finer levels,
although nobody has moved. `screenScale` has the angle in it. The rule itself needs no
change, and the same goes for a larger window.

</details>

### Landmarks stay

A landmark is something that you find your way by. It keeps its last level, however small it
gets. That is ten triangles for a tower. In `Asset`, in `LoadAsset`, and in `Update` right
below the call of `chooseLevel`:

```cpp
        bool                    landmark = false;   // section 5: its name begins with Landmark_

    asset.landmark = asset.name.starts_with("Landmark_");   // section 5

            if (object.level == LOD_HIDDEN && asset.landmark)
            {
                object.level = 2;
            }
```

<a id="objects-lod-checkpoint"></a>

### Checkpoint 9: quiet

Build. Do the two things from checkpoint 8 once more. The house does not mind your taps now.
In **Far side** the keep stays on the skyline, with **LOD bias** at 0.25, too, and with
**Show levels** it is blue.

It stays, but it is only 2 pixels wide (in 720 lines). The rule cannot help there. If
something shall be seen from 7.5 km away it has to be large, and that is why this keep is 24
m wide.

---

<a id="objects-trees"></a>

# Part 3 — Trees (sections 6–7)

## 6. Where the forest grows

Before you plant a single tree there has to be a rule that says where trees stand. You can
look at the rule first, without any trees: the ground turns green wherever trees may grow.

### Not on the beach, and not on a cliff

**Work it out:** where on this island would you expect no trees? Which of it can you tell
from the height map alone?

<details>
<summary>Check your answer</summary>

Not on the beach, not high up on the mountains, and not on steep rock. The height map gives you all
three: the height at a point, and how much it changes from one texel to the next.

</details>

The rule gives a number from 0 to 1, and it is made of factors that are multiplied. **Work
it out:** how do you write a factor that goes from 0 to 1 between 4 m and 20 m of height,
stays at 1, and goes back to 0 between 600 m and 760 m? (`smoothstep`, Chapter 16, section
5.)

<details>
<summary>Check your answer</summary>

`smoothstep(4.0, 20.0, height) * (1.0 - smoothstep(600.0, 760.0, height))`. If one of the
factors is 0, all of it is 0.

</details>

This is the file. For the slope it takes texels 16 m to either side of the point:

```glsl
// Shaders/Horizon/ForestDensity.glsl - Chapter 37 section 6: where the forest grows, and the one tree each
// 16 m cell of it may hold. An include with no bindings of its own: the caller passes the heightmap, and
// `map`, TerrainDraw::heightmap's three numbers. Terrain.cpp keeps a copy on the CPU (Terrain::ForestDensity
// and Terrain::TreeInCell), from which the trees are planted; Chapter 39's ferns read this one.
// Change one and you must change the other.
#ifndef PF_HORIZON_FOREST_DENSITY_GLSL
#define PF_HORIZON_FOREST_DENSITY_GLSL

#include "HorizonTypes.h"   // TREE_CELL
#include "Random.glsl"      // pcgHash, randomFloat (Chapter 21)

// The texel of mip level 0 that xz lies in, with the map laid as mapHeight lays it: xz is at xz + MAP_ORIGIN
// on the map (Chapter 36 section 9).
ivec2 texelOf(vec2 xz, float mapSize, int texels)
{
    return ivec2(floor(((xz + MAP_ORIGIN) / mapSize + 0.5) * float(texels)));
}

// One texel of mip level 0, in metres; past the edge, the edge texel, as the sampler clamps.
float texelHeight(sampler2D heights, vec4 map, ivec2 texel)
{
    int last = textureSize(heights, 0).x - 1;
    return map.y + texelFetch(heights, clamp(texel, ivec2(0), ivec2(last)), 0).r * map.z;
}

// How much of the ground at xz is forest, from 0 to 1: none on the beach or above the tree line, none on
// the steep.
float forestDensity(sampler2D heights, vec4 map, vec2 xz)
{
    float texelSize = map.x / float(textureSize(heights, 0).x);
    ivec2 texel     = texelOf(xz, map.x, textureSize(heights, 0).x);
    float height    = texelHeight(heights, map, texel);
    float dx = (texelHeight(heights, map, texel + ivec2(2, 0)) - texelHeight(heights, map, texel - ivec2(2, 0))) / (4.0 * texelSize);
    float dz = (texelHeight(heights, map, texel + ivec2(0, 2)) - texelHeight(heights, map, texel - ivec2(0, 2))) / (4.0 * texelSize);
    float slope     = sqrt(dx * dx + dz * dz);   // metres up for every metre across

    float altitude = smoothstep(4.0, 20.0, height) * (1.0 - smoothstep(600.0, 760.0, height));
    float gentle   = 1.0 - smoothstep(0.45, 0.8, slope);

    return altitude * gentle;   // for now
}

#endif
```

It has no binding of its own. Whoever includes it hands over the height map, and `map` with
three numbers: how wide the map is, which height is stored as 0, and how many metres lie
between that and the largest number, 65,535.

The vertex shader of the ground has the height map already. So it works out the number at
each vertex, and hands it on. `HorizonTypes.h`, below `TERRAIN_SKY`:

```c
#define TERRAIN_SHOW_FOREST 16u  /* Chapter 37 section 6: the forest's density, as a tint */
```

`TerrainSettings` in `Terrain.h`, at its end:

```cpp
    bool     showForest   = false;      // Chapter 37 section 6: the forest's density, as a tint
```

`Terrain::Record`, below the line for the rings:

```cpp
    if (settings.showForest) { flags |= TERRAIN_SHOW_FOREST; }  // Chapter 37 section 6
```

`Terrain.vert.glsl`: below the include of `TerrainHeight.glsl`, below `ring`, and in `main`
below `drawn`:

```glsl
#include "ForestDensity.glsl"   // Chapter 37 section 6: forestDensity

layout(location = 5) out float forest;          // Chapter 37 section 6: the forest's density, for its tint

    // Chapter 37 section 6: how much forest grows here, only while the panel shows it.
    forest = (terrain.flags & TERRAIN_SHOW_FOREST) != 0u ? forestDensity(heightmap, terrain.heightmap, xz) : 0.0;
```

`Terrain.frag.glsl`: below `ring`, and in `main` below the haze:

```glsl
layout(location = 5) in float forest;   // Chapter 37 section 6

    // Chapter 37 section 6: the forest's density, as dark green.
    if ((terrain.flags & TERRAIN_SHOW_FOREST) != 0u)
    {
        color = mix(color, vec3(0.0, 0.3, 0.0), 0.8 * forest);
    }
```

And the panel, at the end of `DrawPropControls`:

```cpp
    // Section 6: the forest.
    ImGui::Checkbox("Show forest", &m_terrainSettings.showForest);
```

### Checkpoint 10: what is missing?

There is a new shader file, so run `GenerateProjects.bat`. Build. **Predict** what the
island will look like from where you start. Then tick **Show forest**.

<details>
<summary>What you see</summary>

Nearly everything is green, four fifths of the land. Bare are the beach, the steep sides, and the
summits. A real island does not look like that. It has woods, and between them open ground.

</details>

### Woods and clearings

For that you need something that is random and still changes slowly from place to place: a
noise. Chapter 36's noise has a slope at each whole point. This one is simpler. At each
whole point it has a *value*, a random number from 0 to 1. Between two points it goes over
from one value to the other. It is called **value noise**.

How does it go over? Let *f* be the part of the way, from 0 to 1. You do not take *f* itself, but

$$
u = f^2 (3 - 2f), \qquad n = (1 - u)\thinspace v_0 + u\thinspace v_1
$$

That is `smoothstep`'s curve.

**Work it out:** one point has the value 0.2, and the next one 0.8. What is the noise a
quarter of the way from the first to the second, with *f* and with *u*? What is gained by
*u*? (Think of how the noise arrives at a point, and how it leaves it.)

<details>
<summary>Check your answer</summary>

With *f* it is 0.35. *u* is 0.0625 · 2.5 = 0.156, and with that it is 0.29.

With *f* the noise is made of straight pieces, and at each whole point there is a corner.
You would see these corners as lines across the ground. With *u* the noise leaves each point
level, and arrives level at the next one. There are no corners.

</details>

The random number of a whole point is a hash of its two coordinates. Above `texelOf`:

```glsl
// A value in [0, 1) at a whole point: a hash of it, as Random.glsl's randomFloat turns a state into a number.
float latticeValue(ivec2 point)
{
    uint state = uint(point.x) * 7919u ^ pcgHash(uint(point.y));
    return randomFloat(state);
}
```

<a id="ch37-value-noise"></a>

### Attempt CH37-value-noise: a value at each whole point

Write `float valueNoise(vec2 p)`, below `latticeValue`. The point `p` lies in a square whose
four corners are whole points. Take their values. First go along x, once on each of the two
sides, and then along y between the two results.

**Acceptance:** Work out by hand what your function gives at `p = (3.0, 7.0)`, and in the
middle of a square. Then checkpoint 11.

**Transfer:** `ivec2(p)` cuts off what is behind the point, so −1.3 becomes −1. What happens
if you take that in place of `floor`? Where on the island would you see it?

<details>
<summary>Hint 1: the square, and the place in it</summary>

`floor(p)` is one corner of the square. `p - floor(p)` is how far you are into it, in both
directions.

</details>

<details>
<summary>Hint 2: two numbers at once</summary>

The curve works for a `vec2` as it does for a `float`: `f * f * (3.0 - 2.0 * f)`.

</details>

<details>
<summary>Hint 3: from four values to one</summary>

`mix(a, b, u.x)` goes along x. You need it for both sides. A third `mix`, with `u.y`, goes
between the two.

</details>

<details>
<summary>Worked solution: <code>valueNoise</code></summary>

```glsl
// Smooth noise from 0 to 1: Chapter 36 section 3's lattice with a value at each whole point in place of a
// slope, the values blended along smoothstep's curve (Chapter 16 section 5).
float valueNoise(vec2 p)
{
    ivec2 cell = ivec2(floor(p));
    vec2  f    = p - floor(p);
    vec2  u    = f * f * (3.0 - 2.0 * f);
    float a    = latticeValue(cell + ivec2(0, 0));
    float b    = latticeValue(cell + ivec2(1, 0));
    float c    = latticeValue(cell + ivec2(0, 1));
    float d    = latticeValue(cell + ivec2(1, 1));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}
```

At (3.0, 7.0) it is the value of this point itself. In the middle of a square it is the mean
of the four corners.

**The transfer.** `floor(-1.3)` is −2, but `ivec2` makes −1 of it. Then the part of the way
is −0.3, and that is no part of a way at all. It happens wherever a coordinate is negative,
so everywhere west and north of the origin. There the noise goes far below 0 and far above
1, and jumps along straight lines. You would see it at once, because you start above the
origin.

</details>

Now the woods. In `forestDensity` this takes the place of the last line:

```glsl
    // Woods and clearings: two octaves of noise, the second turned 37 degrees so that the two lattices do
    // not line up, which would show as a grid.
    vec2  turned  = vec2(0.8 * xz.x - 0.6 * xz.y, 0.6 * xz.x + 0.8 * xz.y);
    float noise   = 0.6 * valueNoise(xz / 500.0) + 0.4 * valueNoise(turned / 190.0);
    float patches = smoothstep(0.38, 0.62, noise);
    return altitude * gentle * patches;
```

Two noises are added, one with 500 m between its points and one with 190 m. The first makes
large woods, and the second frays their edges. The last `smoothstep` turns the soft hills of
the noise into woods with an edge.

### Checkpoint 11: woods and clearings

Build, and look at the green again. Less than two fifths of the land are left, in patches with open
ground between them. Click **Village**: the houses stand on open ground. (Whoever chose these places
has looked at this rule.)

### The same rule on the CPU

The trees will be nodes of the scene, and nodes are made on the CPU. So the CPU needs the same rule.

**Work it out:** in section 4 the CPU's ground was allowed to differ from the drawn one, by some
centimetres or even metres. What would a small difference do here? And for the ground you used the
sampler of the graphics card, `textureLod`. Why does this file read its texels with `texelFetch`?

<details>
<summary>Check your answer</summary>

A tree is there, or it is not. With a small difference a tree stands on ground that the
picture shows as bare. (In Chapter 39 the graphics card plants ferns around the trees that
the CPU has planted. A fern would grow in the middle of a trunk.)

A sampler blends, and it rounds the weights of the blend. How, is up to the graphics card, and you
cannot do that exactly in C++. `texelFetch` gives you the number as it is stored. And the hashes
calculate with whole numbers. All of that is the same in both languages.

</details>

**Write it**, line for line. In `Terrain.cpp`:

- `randomFloat`, `latticeValue` and `valueNoise` go below `noiseOctaves`, above the
  namespace. `pcgHash` is there already, and `randomFloat` is in
  `Shaders/Include/Random.glsl`.
- `texelOf` goes inside the namespace, below `HEIGHT_MAX`. There C++ knows what `MAP_ORIGIN` is.
- `TexelHeight` and `ForestDensity` go to the end of the file. They read `m_heights`.

In `Terrain.h`, the first one below `HeightmapSize`, and the second one below `MapHeight`:

```cpp
    // Chapter 37 section 6: ForestDensity.glsl on the CPU. How much of the ground at xz is forest.
    float ForestDensity(glm::vec2 xz) const;

    float                TexelHeight(glm::ivec2 texel) const;                    // Chapter 37 section 6
```

<details>
<summary>The copy in C++</summary>

```cpp
// File scope, above the namespace block. Chapter 37 section 6: ForestDensity.glsl's helpers on the CPU, line
// for line, and Random.glsl's randomFloat (Chapter 21). Change one and you must change the other.
static float randomFloat(uint32_t& state)
{
    state = pcgHash(state);
    return static_cast<float>(state >> 8u) * (1.0f / 16777216.0f);
}

static float latticeValue(glm::ivec2 point)
{
    uint32_t state = static_cast<uint32_t>(point.x) * 7919u ^ pcgHash(static_cast<uint32_t>(point.y));
    return randomFloat(state);
}

static float valueNoise(glm::vec2 p)
{
    const glm::ivec2 cell = glm::ivec2(glm::floor(p));
    const glm::vec2  f    = p - glm::floor(p);
    const glm::vec2  u    = f * f * (3.0f - 2.0f * f);
    const float      a    = latticeValue(cell + glm::ivec2(0, 0));
    const float      b    = latticeValue(cell + glm::ivec2(1, 0));
    const float      c    = latticeValue(cell + glm::ivec2(0, 1));
    const float      d    = latticeValue(cell + glm::ivec2(1, 1));
    return glm::mix(glm::mix(a, b, u.x), glm::mix(c, d, u.x), u.y);
}
```

```cpp
// Chapter 37 section 6: ForestDensity.glsl's texelOf, inside the namespace because MAP_ORIGIN's vec2 is this
// namespace's (HorizonTypes.h). The texel of mip level 0 under xz, with the map laid as mapHeight lays it
// (Chapter 36 section 9's rule, without the half-texel shift a filtered sample needs).
static glm::ivec2 texelOf(glm::vec2 xz, float mapSize, uint32_t texels)
{
    return glm::ivec2(glm::floor(((xz + MAP_ORIGIN) / mapSize + 0.5f) * static_cast<float>(texels)));
}
```

```cpp
// Chapter 37 section 6: the shader's texelHeight. One texel of mip level 0, in metres, as it is stored: no
// filter, so the GPU's texelFetch finds the same number.
float Terrain::TexelHeight(glm::ivec2 texel) const
{
    const int last = static_cast<int>(m_heightmapSize) - 1;
    texel = glm::clamp(texel, glm::ivec2(0), glm::ivec2(last));
    const float value = static_cast<float>(m_heights[static_cast<size_t>(texel.y) * m_heightmapSize + static_cast<size_t>(texel.x)]) / 65535.0f;
    return HEIGHT_MIN + value * (HEIGHT_MAX - HEIGHT_MIN);
}

// Chapter 37 section 6: the shader's forestDensity, line for line.
float Terrain::ForestDensity(glm::vec2 xz) const
{
    const float      texelSize = MAP_SIZE / static_cast<float>(m_heightmapSize);
    const glm::ivec2 texel     = texelOf(xz, MAP_SIZE, m_heightmapSize);
    const float      height    = TexelHeight(texel);
    const float      dx = (TexelHeight(texel + glm::ivec2(2, 0)) - TexelHeight(texel - glm::ivec2(2, 0))) / (4.0f * texelSize);
    const float      dz = (TexelHeight(texel + glm::ivec2(0, 2)) - TexelHeight(texel - glm::ivec2(0, 2))) / (4.0f * texelSize);
    const float      slope     = std::sqrt(dx * dx + dz * dz);

    const float altitude = glm::smoothstep(4.0f, 20.0f, height) * (1.0f - glm::smoothstep(600.0f, 760.0f, height));
    const float gentle   = 1.0f - glm::smoothstep(0.45f, 0.8f, slope);

    const glm::vec2 turned  = glm::vec2(0.8f * xz.x - 0.6f * xz.y, 0.6f * xz.x + 0.8f * xz.y);
    const float     noise   = 0.6f * valueNoise(xz / 500.0f) + 0.4f * valueNoise(turned / 190.0f);
    const float     patches = glm::smoothstep(0.38f, 0.62f, noise);
    return altitude * gentle * patches;
}
```

If you change the one, change the other, too. (Even so the two are not quite the same. A
graphics card may round a division in another way than the CPU, in the last bit. That
decides over a tree in one cell of about ten million.)

</details>

How do you know that your copy is right? For now the panel says what it gives for the place
under you. This goes to the end of `DrawPropControls`. The first two lines are there already:

```cpp
    // Section 6: the forest.
    ImGui::Checkbox("Show forest", &m_terrainSettings.showForest);
    ImGui::SameLine();
    const glm::vec3& eye = m_cameraTransform.translation;   // for now
    ImGui::Text("  %.2f here", m_terrain.ForestDensity({ eye.x, eye.z }));
```

### Checkpoint 12: a number under your feet

Build, tick **Show forest**, and click **Wood**. You stand on open ground at the edge of a
wood, and the panel says `0.00 here`. Click on the scene and fly into the green with W. The
number climbs as the ground below you gets greener, and in the middle of a wood it is
`1.00`.

If it does not agree with the green, compare the two languages line by line. If it is right
in one place and wrong in the next, look at `texelOf`: without `MAP_ORIGIN` you read the map
7.3 km away.

### One tree in each square

The ground is divided into squares of 16 × 16 m, the **cells** of the forest, and in each
cell there can be one tree. Cell (0, 0) begins at the origin. In `HorizonTypes.h`, below
`FLAT_SKY`:

```c
/* Chapter 37 section 6: metres. One tree at most in each square of this size. */
#define TREE_CELL 16.0f
```

**Work it out:** within the 5 km in which you can fly there are 100,000 trees. You fly away
from a wood, and come back an hour later. The same trees have to stand in the same places,
with the same size. How can the program do that without a list of all the trees?

<details>
<summary>Check your answer</summary>

It works out everything about a tree from the *number of its cell*, each time anew. The
random numbers come from a hash of that number. The same cell gives the same numbers, and so
the same tree.

</details>

<a id="ch37-a-forest-is-a-function-of-world-cells"></a>

### Attempt CH37-a-forest-is-a-function-of-world-cells: the tree of a cell

Write `TreeInCell`, at the end of `Terrain.cpp`. In `Terrain.h` it stands below `ForestDensity`:

```cpp
    // Chapter 37 section 6: the tree that a 16 m cell holds, if it holds one.
    bool  TreeInCell(glm::ivec2 cell, glm::vec2& position, float& turn, float& scale, uint32_t& kind) const;
```

It returns true if a tree grows in this cell, and says where and what it is. This is its
first line. It makes a row of random numbers that belongs to this cell alone:

```cpp
    uint32_t    state = static_cast<uint32_t>(cell.x) * 2654435761u ^ pcgHash(static_cast<uint32_t>(cell.y) + 40503u);
```

Each `randomFloat(state)` gives you the next number of the row. Take them in this order,
because the shaders will do the same. And write one statement for each: if two of them stand
in one call, C++ may take the second one first.

1. Where it stands along x. It keeps a tenth of the cell away from the border.
2. Where it stands along z, in the same way.
3. Its turn, from 0 to 2π.
4. Its size, from 0.8 to 1.2.
5. Its kind. 0 is a broadleaf, and 1 is a pine. Pines like it high up: the chance for one
   goes from 0 at 150 m to 1 at 450 m, along `smoothstep`. (`TexelHeight` gives you the
   height.)
6. Whether it grows at all. The chance is `ForestDensity` at its place.

**Acceptance:** The function gives the same tree for the same cell, whenever and from
wherever you call it. You will see it at checkpoint 13.

**Transfer:** Two trees stand in cells next to each other. How close can their trunks come?

<details>
<summary>Hint 1: from the cell to the place</summary>

The corner of cell (3, 5) is at (48, 80). A number from 0 to 1 has to become one from 0.1 to
0.9, and then a part of 16 m.

</details>

<details>
<summary>Hint 2: how to use a chance</summary>

A random number from 0 to 1 is below 0.3 in three cases out of ten. So
`randomFloat(state) < 0.3f` is true with a chance of 0.3.

</details>

<details>
<summary>Hint 3: work out everything, also if nothing grows</summary>

The sixth number decides, and it comes last. If you decide earlier, the row gets another order, and
the shaders get other trees.

</details>

<details>
<summary>Worked solution: <code>TreeInCell</code></summary>

```cpp
// Chapter 37 section 6: the shader's treeInCell, line for line.
bool Terrain::TreeInCell(glm::ivec2 cell, glm::vec2& position, float& turn, float& scale, uint32_t& kind) const
{
    uint32_t    state = static_cast<uint32_t>(cell.x) * 2654435761u ^ pcgHash(static_cast<uint32_t>(cell.y) + 40503u);
    const float x     = randomFloat(state);
    const float z     = randomFloat(state);
    position = (glm::vec2(cell) + 0.1f + 0.8f * glm::vec2(x, z)) * TREE_CELL;   // anywhere but the cell's rim
    turn     = 6.2831853f * randomFloat(state);
    scale    = 0.8f + 0.4f * randomFloat(state);
    const float pines = glm::smoothstep(150.0f, 450.0f, TexelHeight(texelOf(position, MAP_SIZE, m_heightmapSize)));
    kind = randomFloat(state) < pines ? 1u : 0u;   // more pines higher up
    return randomFloat(state) < ForestDensity(position);
}
```

**The transfer.** Each keeps a tenth of 16 m away from the border between them. So it is 3.2
m at least. Their crowns can touch.

</details>

### The same tree for the shaders

The same function goes into `ForestDensity.glsl`. Nothing in this chapter calls it. But in
Chapter 39 the graphics card plants ferns, and it has to know where your trees stand. It is
`TreeInCell`, line for line.

<details>
<summary><code>treeInCell</code>, below <code>forestDensity</code></summary>

```glsl
// The tree in a TREE_CELL cell, counted from the origin, if the forest has one there: where it stands, its
// turn about +Y (radians), its size (a scale around 1), and its kind (0 broadleaf, 1 pine).
bool treeInCell(sampler2D heights, vec4 map, ivec2 cell, out vec2 position, out float turn, out float scale,
                out uint kind)
{
    uint  state = uint(cell.x) * 2654435761u ^ pcgHash(uint(cell.y) + 40503u);   // the cell's own sequence
    float x     = randomFloat(state);
    float z     = randomFloat(state);
    position = (vec2(cell) + 0.1 + 0.8 * vec2(x, z)) * TREE_CELL;   // anywhere but the cell's rim
    turn     = 6.2831853 * randomFloat(state);
    scale    = 0.8 + 0.4 * randomFloat(state);
    float pines = smoothstep(150.0, 450.0, texelHeight(heights, map, texelOf(position, map.x, textureSize(heights, 0).x)));
    kind = randomFloat(state) < pines ? 1u : 0u;   // more pines higher up
    return randomFloat(state) < forestDensity(heights, map, position);
}
```

</details>

---

## 7. A pool of near trees

### How many trees?

**Work it out:** trees shall stand up to 600 m around you. How many cells is that?

**And this:** the scene has `AddNode`, but nothing that takes a node away again. You fly at
50 m/s for ten minutes. Each time that you have crossed a cell, a new row of 76 cells comes
near. In two of five cells stands a tree, and each tree has four nodes. How many nodes does
the scene have in the end, if you add one tree after the other?

<details>
<summary>Check your answers</summary>

π · 600² / 16² is 4,418 cells.

And the scene has more than 200,000 nodes. In ten minutes you cross 1,875 cells, so 142,500
cells come near. `CollectDraws` goes through all these nodes in every frame, though nearly
all of their trees are far behind you.

</details>

So there is a fixed number of trees, made once. When one of them is far behind you, it gets
another cell, in front of you. That is a **pool**. Its objects are called **slots** here.
The pool has 76 × 76 of them, for a square of 76 × 76 cells around you. In `Props.h`, below
`LOD_HIDDEN`:

```cpp
// Section 7: the pool is a square of TREE_SLOTS cells on a side, TREE_CELL metres each (HorizonTypes.h).
inline constexpr int32_t  TREE_SLOTS = 76;
```

In both directions the square goes from your cell less 38 to your cell plus 37. So on each side it
reaches 592 m at least.

> **Jump:** a slot is not a place. It is a tree that is there for one cell now and for another one
> later. Keep two pairs of numbers apart from here on: the *cell*, which says where something is in
> the world, and the *slot*, which says where the program keeps it.

You fly on, into the next cell. **Work it out:** how many cells leave the square, and how
many come in? What should happen to all the other trees?

<details>
<summary>Check your answer</summary>

A row of 76 leaves at the back, and a row of 76 comes in at the front. The other 5,700 stay
where they are, so nothing at all should happen to their trees.

</details>

<a id="ch37-slots"></a>

### Attempt CH37-slots: which cell does a slot hold?

Here is `PlantTrees`. It goes above `Update`. In most frames you have not left your cell,
and it returns at once. Otherwise it goes through all slots, and gives each one its cell. If
that is the cell that the slot has already, its tree stays as it is.

```cpp
void Props::PlantTrees(const Terrain& terrain, glm::vec3 camera)
{
    const glm::ivec2 first = glm::ivec2(glm::floor(glm::vec2(camera.x, camera.z) / TREE_CELL)) - TREE_SLOTS / 2;
    if (first == m_firstTreeCell) { return; }
    m_firstTreeCell = first;
    for (int32_t z = 0; z < TREE_SLOTS; ++z)
    {
        for (int32_t x = 0; x < TREE_SLOTS; ++x)
        {
            // Your line: the one cell of the square that falls in slot (x, z).
            Object&          slot = m_objects[m_firstSlot + static_cast<size_t>(z * TREE_SLOTS + x)];
            if (slot.cell == cell)
            {
                continue;   // still the cell it holds
            }
            slot.cell = cell;
            glm::vec2 position;
            float     turn  = 0.0f;
            float     scale = 1.0f;
            uint32_t  kind  = 0;
            const bool grows = terrain.TreeInCell(cell, position, turn, scale, kind);
            SetAsset(slot, grows ? m_treeAssets[kind] : NO_ASSET);
            m_scene.SetVisible(slot.node, grows);
            if (grows)
            {
                slot.xz    = position;
                slot.scale = scale;
                slot.level = LOD_HIDDEN;   // a new tree: no level to keep yet
                scene::Transform& local = m_scene.EditLocal(slot.node);
                local.translation = { position.x, local.translation.y, position.y };
                local.rotation    = glm::angleAxis(turn, glm::vec3(0.0f, 1.0f, 0.0f));
            }
        }
    }
}
```

What is missing is `cell`: the cell that slot (`x`, `z`) has to hold when the square begins
at `first`. The square has as many cells as there are slots, and each cell needs a slot of
its own. And when you cross into the next cell, no more than 76 slots may get another one.

Try it on paper first, with one row of 6 slots. You are in cell 3, and the row is the cells
0 to 5. Slot 0 holds cell 0, slot 1 holds cell 1, and so on. Then you go to cell 4, and the
row is the cells 1 to 6. Which slot has to change, and what does it get? And what happens at
the next step?

**Acceptance:** Checkpoint 13. Fly in all four directions, and across the origin.

**Transfer:** What is −3 % 76 in C++? In which part of the island would trees be missing if
you did not think of that?

<details>
<summary>Hint 1: a rule without you in it</summary>

A cell that stays in the square must keep its slot. So the slot of a cell may depend only on
the cell, and not on where you are.

</details>

<details>
<summary>Hint 2: the rule</summary>

Take the remainder: cell 80 is in slot 80 mod 76 = 4, and so is cell 4. These two never are
in the square together, because they are 76 apart.

</details>

<details>
<summary>Hint 3: from the slot back to the cell</summary>

The row has the cells `first.x + 0` to `first.x + 75`. You look for the one whose remainder
is `x`. How far is it from `first.x`? That is a remainder, too, that of `x - first.x`.

</details>

<details>
<summary>Worked solution: the cell of a slot</summary>

The first line goes above the two loops, and the other ones to the marked place:

```cpp
    auto wrap = [](int32_t value) { return ((value % TREE_SLOTS) + TREE_SLOTS) % TREE_SLOTS; };   // never negative

            // The one cell of the square that falls in slot (x, z).
            const glm::ivec2 cell = first + glm::ivec2(wrap(x - first.x), wrap(z - first.y));
```

In the row of six, only slot 0 changes. It gives up cell 0 and gets cell 6. At the next step
it is slot 1.

![Six slots in place of 76: with the camera in cell 3, the square is cells 0 to 5, in slots 0 to 5. When the camera crosses into cell 4, the square is cells 1 to 6, and cell 6 takes slot 0, which cell 0 has left.](images/cells-and-slots-of-the-tree-pool.svg)

**The transfer.** It is −3, because C++ keeps the sign of the first number. That is no slot.
`wrap` adds 76 once more and takes the remainder again, and this gives 73. `x - first.x` is
less than 0 when you are far enough east or south. Without `wrap` such a slot would get a
cell behind the square. In **Wood** you would not notice, because the trees behind you would
be missing. In **Edge**, 2 km to the east, you would see no tree at all, although the panel
goes on counting them.

</details>

### Planting them

In `Props.h`, these go to the end of `Object`, to the end of `PropCounts`, to the private
functions, and to the members:

```cpp
        bool                            tree  = false;      // section 7: a slot of the pool
        glm::ivec2                      cell{ INT32_MIN };  // section 7: the cell it holds; none at first

    uint32_t                trees = 0;  // section 7: slots of the pool holding a tree

    void     PlantTrees(const Terrain& terrain, glm::vec3 camera);                      // section 7

    size_t                  m_firstSlot = 0;                         // section 7: where the slots begin
    glm::ivec2              m_firstTreeCell{ INT32_MIN };
    std::array<uint32_t, 2> m_treeAssets{ { NO_ASSET, NO_ASSET } };  // section 7: by TreeInCell's kind
```

`Props.cpp` includes `"Horizon/HorizonTypes.h"`, for `TREE_CELL`. At the end of `Load`,
above the `return`:

```cpp
    m_treeAssets = { FindAsset("Broadleaf"), FindAsset("Pine") };   // section 7: by TreeInCell's kind
```

At the end of `Place`, the slots. They are made once, and are hidden until they get a tree:

```cpp
    // Section 7: the pool's slots, every one empty until Update plants it.
    m_firstSlot = m_objects.size();
    for (int32_t slot = 0; slot < TREE_SLOTS * TREE_SLOTS; ++slot)
    {
        Object& object = AddObject(NO_ASSET, glm::vec2(0.0f), 0.0f, 1.0f);
        object.tree    = true;
        m_scene.SetVisible(object.node, false);
    }
```

Four places change in `Update`: above `m_counts = {}`, at the top of the loop, where the
node gets its height, and at the end of the loop:

```cpp
    PlantTrees(terrain, camera);   // section 7

        if (object.asset == NO_ASSET)
        {
            continue;   // an empty slot of the pool
        }

        scene::Transform& local = m_scene.EditLocal(object.node);
        local.translation.y = base.y;
        local.scale         = glm::vec3(object.scale);

        m_counts.trees += object.tree ? 1u : 0u;
```

And in the panel the number under your feet has done its work. This takes the place of the
lines about the forest:

```cpp
    // Section 6: the forest. Section 7: beside it, the slots of the pool that hold a tree.
    ImGui::Checkbox("Show forest", &m_terrainSettings.showForest);
    ImGui::SameLine();
    ImGui::Text("  trees %u of %d", counts.trees, TREE_SLOTS * TREE_SLOTS);
```

### Checkpoint 13: a wood that comes along

Build, and click **Wood**. In front of you stands a wood of round trees. The panel counts
about 1,650 in 5,776 slots. Tick **Show forest**: the trees stand on the green. With **Show
levels** you see red trees near you, then yellow and then blue ones.

Now click **Edge**, click on the scene, and hold W. **Look at the wood far ahead. What do you see?**

<details>
<summary>What you see</summary>

The trees jump into the picture. Each time that you cross a cell, a whole row of them is
there at once, 600 m away. Each one is about ten pixels high (in 720 lines), and that is
enough to catch the eye.

</details>

If there are trees in **Wood** and none in **Edge**, look at `wrap`. If there are none
anywhere, the height map is missing.

### The edge of the wood

**What could you do about it**, without drawing more trees?

<details>
<summary>Check your answer</summary>

A tree can come in as a speck and grow. At 600 m it has no size at all. At 500 m it has all
of it, and in between it goes along `smoothstep`.

</details>

Two numbers, above `TREE_SLOTS`:

```cpp
// Section 7: the mesh trees reach TREE_REACH metres from the camera, and shrink to nothing over the last
// TREE_FADE of it.
inline constexpr float    TREE_REACH = 600.0f;   // metres
inline constexpr float    TREE_FADE  = 100.0f;   // metres
```

**Write it**, in `Update`. `shrink` is 1 for everything that is no tree. For a tree it goes
from 1 to 0 over the last 100 m. `scale` is the object's own size times `shrink`. Both go
below `distance`. Then use `scale` for the node and for the height on the screen.

One of the three numbers from section 5 would spoil it. **Which one, and what would you see?**

<details>
<summary>Check your answer, and the code</summary>

It is the last one, the 4 pixels. A tree that shrinks falls below it long before it has no
size any more. It would vanish when it is about 4 pixels high, and come in at that size.
That is a smaller jump, but a jump.

So in these 100 m a tree keeps its last level, as a landmark does. When it has less than 1 %
of its size it is hidden.

```cpp
        const float     shrink   = object.tree ? 1.0f - glm::smoothstep(TREE_REACH - TREE_FADE, TREE_REACH, distance) : 1.0f;
        const float     scale    = object.scale * shrink;
```

The last line of the three for the node:

```cpp
        local.scale         = glm::vec3(scale);
```

And inside `if (!settings.freezeLod)`:

```cpp
            const float pixels = settings.lodBias * asset.radius * scale * screenScale / std::max(distance, 0.001f);
            object.level = chooseLevel(pixels, object.level);
            if (object.level == LOD_HIDDEN && (asset.landmark || shrink < 1.0f))
            {
                object.level = 2;
            }
            if (shrink < 0.01f)
            {
                object.level = LOD_HIDDEN;
            }
```

</details>

(This edge is still the end of the wood. Chapter 40 draws the trees behind it, as pictures.)

### Checkpoint 14: they grow

Build, click **Edge**, click on the scene, and hold W again. Far ahead specks appear and
grow into trees, and none of them jumps.

Then climb with E. **Predict** what happens to the trees below you, and at which height.

<details>
<summary>Check your answer</summary>

They all shrink and are gone from 600 m on. The distance goes from you to the tree, and that is also
the way down. The panel still counts them. They have their slots, but they are hidden.

</details>

### What it costs the CPU

All this happens on the CPU, for 5,776 slots, in every frame. How long does it take? In
`HorizonDemo.cpp`, below `stepsApart`:

```cpp
// File scope, above the namespace block. Chapter 37 section 7: a running average that follows a reading over
// about the last ten frames, so a time on the panel holds still long enough to read. The first reading is
// taken as it is.
static double smoothed(double average, double reading)
{
    return average == 0.0 ? reading : average + 0.1 * (reading - average);
}
```

`<chrono>` has a clock. In `Record`, the first line goes below `screenScale`, and the other
two below `CollectDraws`:

```cpp
    const auto  propsStart  = std::chrono::steady_clock::now();   // Chapter 37 section 7: the props' CPU time

    const std::chrono::duration<double, std::milli> propsTime = std::chrono::steady_clock::now() - propsStart;
    m_propsMilliseconds = smoothed(m_propsMilliseconds, propsTime.count());
```

In `HorizonDemo.h`, at its end:

```cpp
    double                          m_propsMilliseconds = 0.0; // Props::Update and CollectDraws, on the CPU
```

and for now at the end of `DrawPropControls`:

```cpp
    ImGui::Text("CPU ms  props %.2f", m_propsMilliseconds);   // here for now
```

### Checkpoint 15: a number to write down

Build, click **Wood**, wait until the number stands still, and write down **CPU ms**. Then
do the same in a **Release** build. How many times faster is it?

(All the small functions of GLM are real calls in a Debug build. In a Release build they are not.)

### Moving only what shows

In each frame `Update` marks the node of every object. Then `UpdateWorldTransforms` works
out a new matrix for it and for its three levels.

**Work it out:** which trees really have to move in a frame,

1. when you stand still?
2. when you fly?
3. And if the ground under a tree moves by 5 cm, and the tree is 400 m away: how many pixels
   is that?

<details>
<summary>Check your answers</summary>

1. None of them.
2. The rings come along, so the ground under far trees changes its height a little, all the
   time. And the trees in the last 100 m change their size.
3. A length *L* at the distance *d* is *L* · `screenScale` / (2*d*) pixels long: 0.05 ·
   1,247 / 800 = 0.08. Nobody can see that.

</details>

So a node is only touched if you could see it. This number goes below `TREE_SLOTS`:

```cpp
// Section 7: a node is moved or scaled only if that would show, by more than this.
inline constexpr float MOVE_PIXELS = 0.25f;   // pixels
```

**Write it**, in `Update`. Two things can change: the height of the node, and the size of
the ball around the object, which is 2*r* times the scale. Take the larger one of the two
differences, turn it into pixels, and write to the node only if it is more than
`MOVE_PIXELS`.

You need the old values to compare with. **Work it out:** you could take those of the last
frame, or those that stand in the node. Is there a difference?

<details>
<summary>Check your answer, and the code</summary>

There is. A tree can move by a tenth of a pixel in each frame. Compared with the last frame,
that is never enough, and after a hundred frames the tree is ten pixels wrong. The node has
the values that you see. Compared with these, the small steps add up, and in the third frame
the tree moves.

In place of the three lines that write to the node:

```cpp
        // Section 7: write to the node only if the change would show. The larger one of the two differences, in
        // height or in the size of the ball, as pixels: a length L at the distance d is L * screenScale / (2 d).
        // EditLocal marks the node, and UpdateWorldTransforms works its matrix out again.
        const scene::Transform& now    = m_scene.GetNode(object.node).local;
        const float             change = std::max(std::abs(now.translation.y - base.y),
                                                  2.0f * asset.radius * std::abs(now.scale.x - scale));
        if (change * screenScale / (2.0f * std::max(distance, 0.001f)) > MOVE_PIXELS)
        {
            scene::Transform& local = m_scene.EditLocal(object.node);
            local.translation.y = base.y;
            local.scale         = glm::vec3(scale);
        }
```

</details>

<a id="objects-trees-checkpoint"></a>

### Checkpoint 16: a smaller number

Build, click **Wood**, and compare **CPU ms** with what you wrote down. Then fly.

When you stand still, no matrix is worked out any more. When you fly at 50 m/s it is some
100 objects in a frame, of 1,700. What is left of the time goes into other things: a height
and a level for each tree, and `CollectDraws`, which goes through all the nodes. On one PC
that was 3.6 ms in a Debug build, and 0.6 in a Release build.

This is `Update`, with everything in it:

<details>
<summary>The whole of <code>Update</code></summary>

```cpp
void Props::Update(const Terrain& terrain, const TerrainSettings& terrainSettings, glm::vec2 ringCenter,
                   glm::vec3 camera, float screenScale, const PropSettings& settings)
{
    if (!Loaded())
    {
        return;
    }
    PlantTrees(terrain, camera);   // section 7

    m_counts = {};
    for (Object& object : m_objects)
    {
        if (object.asset == NO_ASSET)
        {
            continue;   // an empty slot of the pool
        }
        const Asset& asset = m_assets[object.asset];

        // Section 4: on the ground as the rings draw it now, from where they are centred. Section 7: a tree
        // in the last TREE_FADE metres of the pool's reach shrinks toward nothing.
        const glm::vec3 base(object.xz.x, terrain.HeightAt(object.xz, ringCenter, terrainSettings), object.xz.y);
        const float     distance = glm::distance(base + asset.centre * object.scale, camera);
        const float     shrink   = object.tree ? 1.0f - glm::smoothstep(TREE_REACH - TREE_FADE, TREE_REACH, distance) : 1.0f;
        const float     scale    = object.scale * shrink;

        // Section 7: write to the node only if the change would show. The larger one of the two differences, in
        // height or in the size of the ball, as pixels: a length L at the distance d is L * screenScale / (2 d).
        // EditLocal marks the node, and UpdateWorldTransforms works its matrix out again.
        const scene::Transform& now    = m_scene.GetNode(object.node).local;
        const float             change = std::max(std::abs(now.translation.y - base.y),
                                                  2.0f * asset.radius * std::abs(now.scale.x - scale));
        if (change * screenScale / (2.0f * std::max(distance, 0.001f)) > MOVE_PIXELS)
        {
            scene::Transform& local = m_scene.EditLocal(object.node);
            local.translation.y = base.y;
            local.scale         = glm::vec3(scale);
        }

        // Section 5: the level for its height on screen, unless the panel froze them; a landmark past the last
        // line keeps its coarsest level. Section 7: so does a shrinking tree, which the shrink takes out instead
        // of the line, hidden only when it is almost nothing.
        if (!settings.freezeLod)
        {
            const float pixels = settings.lodBias * asset.radius * scale * screenScale / std::max(distance, 0.001f);
            object.level = chooseLevel(pixels, object.level);
            if (object.level == LOD_HIDDEN && (asset.landmark || shrink < 1.0f))
            {
                object.level = 2;
            }
            if (shrink < 0.01f)
            {
                object.level = LOD_HIDDEN;
            }
        }
        for (uint32_t level = 0; level < 3; ++level)
        {
            m_scene.SetVisible(object.levels[level], level == object.level);
        }
        ++m_counts.levels[object.level];
        m_counts.trees += object.tree ? 1u : 0u;
    }
    m_scene.UpdateWorldTransforms();
}
```

</details>

---

Next in this chapter: [Part 4 — Shadows, timers, and a real model](ObjectsShadowsAndTimers.md).
