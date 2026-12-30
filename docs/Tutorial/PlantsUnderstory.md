# 39 — Plants, page 3: the understory

**Chapter 39's pages:** [1. Part 1 — Trees from a script](39-Plants.md) · [2. Part 2 — Leaves at a
distance](PlantsLeavesAtADistance.md) · **3. Part 3 — The understory** · [4. Part 4 — The bill](PlantsWhatTheyCost.md).

The trees stand in Chapter 37's pool, and the CPU plants them. What grows under them is much
smaller, there is far more of it, and nobody sees it from a distance. On this page the
graphics card plants it: in every frame, around the camera, and out of nothing but the
number of a place.

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 17, in section 8 | Three rows of plants, for now | A fern, a flower and a bush from near |
| 18, in section 8 | A colour for petals | The flowers again |
| 19, end of section 8 | Three rules | Where on the island each of them may grow |
| 20, in section 9 | One plant for each cell, in the terrain's shader for now | Dots on the ground |
| 21, in section 9 | A class, with meshes of its own | A number in the log |
| 22, in section 9 | Buffers, and a compute pass | Nothing, and a message on demand |
| 23, in section 9 | The dispatch, and a way back to the panel | A number that you have worked out, and a log full of complaints |
| 24, in section 9 | Four barriers | A quiet log |
| 25, in section 9 | What grows in a cell | Three numbers |
| 26, end of section 9 | Into view, near or far, and into a slot | Six numbers |
| [27, in section 10](#plants-understory-checkpoint) | Draws that read those numbers | The understory |
| 27, second part, end of section 10 | Three lines in the terrain's shader, and then better ones | What the ferns stand on |

**Prerequisites:** page 1, and section 6 of [page 2](PlantsLeavesAtADistance.md). And these:

- [Chapter 38, section 2](38-Ground-Materials.md#2-the-map-on-the-gpu-and-the-islands-set): what the ground is made of, in six weights, and the island's set.
- [Chapter 37's section 6](ObjectsLevelsAndTrees.md#6-where-the-forest-grows): how much forest there is at a place, and one tree for each cell of 16 m.
- Chapter 26, sections [3](26-Grass-GPU-Generation.md#3-the-generation-pass) and [4](26-Grass-GPU-Generation.md#4-appending-survivors-and-the-barriers-around-it): a pass that plants, tests against the view, and appends.
- Chapter 20, sections [2](20-Compute-Fundamentals.md#2-the-compute-pipeline) to [5](20-Compute-Fundamentals.md#5-barriers-between-dispatches) (compute pipelines, workgroups,
  `createDescriptorSets`, barriers), [8](20-Compute-Fundamentals.md#8-counting-storage-buffers-atomics-and-subgroups) (`atomicAdd`) and [9](20-Compute-Fundamentals.md#9-reading-results-back-without-stalling) (reading back).
- Chapter 19, sections [2](19-Instancing-And-Indirect.md#2-two-ways-to-feed-per-instance-data) (numbers for each instance as vertex attributes) and [6](19-Instancing-And-Indirect.md#6-indirect-draws)
  (indirect draws).
- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer): the three questions behind a barrier.

Sections 8, 9 and 10 add files, so rerun `GenerateProjects.bat` there.

---

<a id="plants-understory"></a>

# Part 3 — The understory (sections 8–10)

## 8. Three small plants, and where they grow

A fern, a flower and a bush have been loaded since section 1, and nobody has seen them.
Before anything plants them by the thousand, look at one of each from near.

`Props` gives out the three meshes of a plant. In `Props.h`, below `IsPlantMaterial`, and in
`Props.cpp`, above `ShapeCasters`:

```cpp
    // Chapter 39 section 9: a plant's three levels' meshes, for the understory, which draws them itself.
    bool PlantMeshes(const std::string& name, std::array<uint32_t, 3>& meshes) const;
```

```cpp
// Chapter 39 section 9: a plant's three levels' meshes, for a pass that draws them itself.
bool Props::PlantMeshes(const std::string& name, std::array<uint32_t, 3>& meshes) const
{
    const uint32_t asset = FindAsset(name);
    if (asset == NO_ASSET || asset < m_firstPlant)
    {
        return false;
    }
    meshes = m_assets[asset].meshes;
    return true;
}
```

And for now `Record` puts three rows of them on the grass, below the block with
`showLeafPlates`. They are draws like any other, so they go through your leaf pipelines:

```cpp
    // For now: three rows of small plants in front of the view Stream. Ferns on the left, flowers, bushes.
    const std::array<const char*, 3> names{ "Fern", "Flower", "Bush" };
    for (uint32_t i = 0; i < 9; ++i)
    {
        std::array<uint32_t, 3> meshes{};
        if (!m_props.PlantMeshes(names[i % 3], meshes)) { break; }
        const float     ahead = 3.3f + 2.0f * static_cast<float>(i / 3);      // metres from the camera
        const float     right = 2.2f * (static_cast<float>(i % 3) - 1.0f);
        const glm::vec2 xz    = glm::vec2(524.0f, -532.0f) + 0.7071f * glm::vec2(right - ahead, -right - ahead);
        const float     y     = m_terrain.HeightAt(xz, m_ringCenter, m_terrainSettings);
        const scene::MeshData& mesh = m_props.World().GetMesh(meshes[0]).data;
        for (uint32_t part = 0; part < mesh.submeshes.size(); ++part)
        {
            m_draws.push_back({ .world = glm::translate(glm::mat4(1.0f), glm::vec3(xz.x, y, xz.y)), .mesh = meshes[0],
                                .submesh = part, .material = mesh.submeshes[part].materialIndex });
        }
    }
```

### Checkpoint 17: from near

Build. Open the **Ground** header and press **Stream**. Ferns stand on the left, flowers in
the middle, bushes on the right.

- **The fern:** find out what a frond is made of. Fly around one.
- **The flower:** there are three of them, one behind the other. **What is dull about them?**

<details>
<summary>Check your answers</summary>

A frond is a **ribbon**: a flat strip of five pieces, one bent against the next, with one
picture of a whole frond on it. The fern has nine, and no card at all. (The bush is the oak
in small, with the oak's picture and a yellower tint.)

All flowers are the same white. They have the same picture.

</details>

### Three colours of petals

A white picture can take any colour. So let each flower choose one of three, as each plant
chooses its tint: by the place where it stands.

A mark for it, in `HorizonTypes.h` below `FLAT_LEAF`:

```c
#define FLAT_PETALS    8u    /* section 8: a flower's head, in one of three petal colours */
```

`DescribeMaterial` gives it to the materials with names that end in `Head`. They get the
leaf's mark too, because a head is lit like a small dome:

```cpp
    m_materialFlags[material]  = FLAT_LIT | (source.name.ends_with("Leaf") ? FLAT_LEAF : 0u)
                               | (source.name.ends_with("Head") ? FLAT_LEAF | FLAT_PETALS : 0u);
```

**Write the shader's part.** `plantTint` gets a second parameter, `bool petals`. If it is
true, the second random number chooses one of three colours: white (1, 1, 1), yellow (1.0,
0.75, 0.15) or violet (0.55, 0.35, 0.95).

<details>
<summary>The function, and the call</summary>

```glsl
// Section 8: three petal colours, linear: white, yellow and violet.
const vec3 PETALS[3] = vec3[](vec3(1.0, 1.0, 1.0), vec3(1.0, 0.75, 0.15), vec3(0.55, 0.35, 0.95));

// Section 3: each plant a little lighter or darker and yellower or greener than the next, from a hash of
// where it stands, to a quarter of a metre; a flower's head in one of three colours.
vec3 plantTint(vec2 base, bool petals)
{
    ivec2 spot  = ivec2(floor(base * 4.0));
    uint  state = uint(spot.x) * 2654435761u ^ pcgHash(uint(spot.y) + 39u);
    float light = 0.85 + 0.3 * randomFloat(state);
    float warm  = randomFloat(state);
    if (petals)
    {
        return PETALS[min(uint(3.0 * warm), 2u)];
    }
    return light * mix(vec3(1.0), vec3(1.08, 1.0, 0.8), warm);
}
```

```glsl
    // The picture times its tint (the material's) times this plant's.
    vec3 albedo = (texel * material.baseColorMap.scale + material.baseColorMap.bias).rgb * material.baseColor.rgb
                * plantTint(plantBase, (draw.flags & FLAT_PETALS) != 0u);
```

</details>

### Checkpoint 18: petals

Build, and press **Stream**. The nearest flower is violet, the next yellow, and the last has
stayed white.

Now look at the edges of the ferns, from near and from a few metres away. They are as green
as the rest, and that is not the work of `withLeafColorUnderneath`. The script that drew the
fern and the flower has given every clear texel the mean colour of the leaf already. **Which
is the better place for that, the picture or the program?** And why does section 6 not do it
in the pictures?

<details>
<summary>Check your answer</summary>

The picture, if it is yours. Then every program that reads it gets it right, and nobody has
to paint at each start. But the three pictures of section 6 are somebody else's, and page 1
prints a check sum for each. Paint in the file, and you can no longer tell whether you have
the right one.

</details>

### Where they grow

Each kind gets a **chance** at every place: how many of the cells there will grow it, from 0
to 1. What can the shader know about a place? What the ground is made of, as six weights.
How much forest stands there, *f*. And how steep it is.

Two questions first.

**Work it out:** bushes like borders, where the forest ends and the grass begins. The
forest's share *f* goes from 0 to 1 there. Find a simple formula that is 1 in the middle, at
*f* = 0.5, and 0 at both ends.

<details>
<summary>Check your answer</summary>

4 · *f* · (1 − *f*). At 0.9 it is still 0.36. In the shader it is called `edge`.

</details>

**Work it out:** `forestDensity` looks at the height of the ground 16 m to each side. To the
east it is 8 m higher than to the west, and to the north and south it is the same. How many
metres does the ground rise for each metre?

<details>
<summary>Check your answer</summary>

8 / 32 = 0.25, or 14°. (0.6 is 31°, and 1 is 45°.)

</details>

`Shaders/Horizon/Understory.glsl` is a new file without any binding, because two shaders
will include it. Its frame:

```glsl
// Shaders/Horizon/Understory.glsl - Chapter 39 section 8: where the small plants grow: the chance of a fern,
// a flower and a bush on a patch of ground, from what it is made of (Chapter 38), how much forest stands on
// it (Chapter 37 section 6) and how steep it is. An include with no bindings, as ForestDensity.glsl: the
// terrain's Show understory view reads it, and section 9's generate pass plants by it. The includer has
// included GroundMaterials.glsl first, for the materials' order, and through it ForestDensity.glsl's
// valueNoise, texelOf and texelHeight.
#ifndef PF_HORIZON_UNDERSTORY_GLSL
#define PF_HORIZON_UNDERSTORY_GLSL

// The most each kind may have on any one patch of ground.
const float FERN_CHANCE   = 0.5;    // by the streams, and in the forest's shade
const float FLOWER_CHANCE = 0.4;    // in drifts, on open grass
const float BUSH_CHANCE   = 0.35;   // along the scree's edge, and the forest's

// The flowers' drifts: patches about this many metres across, from value noise shifted so that its lattice
// is not the forest's.
const float DRIFT_SIZE = 25.0;

// The plants' false colours in Show understory, linear: the fern's teal, so that it does not read as grass.
const vec3 FERN_FALSE   = vec3(0.05, 0.45, 0.6);
const vec3 FLOWER_FALSE = vec3(0.9, 0.8, 0.1);
const vec3 BUSH_FALSE   = vec3(0.6, 0.3, 0.1);

// How steep the ground is at xz, metres up for every metre across: forestDensity's four texels, two either
// side, from level 0 of the heightmap (Chapter 37 section 6).
float groundSlope(sampler2D heights, vec4 map, vec2 xz)
{
    float texelSize = map.x / float(textureSize(heights, 0).x);
    ivec2 texel     = texelOf(xz, map.x, textureSize(heights, 0).x);
    float dx = (texelHeight(heights, map, texel + ivec2(2, 0)) - texelHeight(heights, map, texel - ivec2(2, 0))) / (4.0 * texelSize);
    float dz = (texelHeight(heights, map, texel + ivec2(0, 2)) - texelHeight(heights, map, texel - ivec2(0, 2))) / (4.0 * texelSize);
    return sqrt(dx * dx + dz * dz);
}

// The strength of an edge: 4w(1 - w) is 1 where a material's weight is a half, and falls to 0 both where it
// is all of the ground and where it is none of it.
float edge(float w)
{
    return 4.0 * w * (1.0 - w);
}

// Show understory: each kind's false colour by its chance, over the ground as it was, stronger where more
// grows; where nothing can grow, the ground unchanged.
vec3 understoryFalseColor(vec3 color, vec3 chance)
{
    float total = chance.x + chance.y + chance.z;
    if (total <= 0.0)
    {
        return color;
    }
    vec3 kinds = (chance.x * FERN_FALSE + chance.y * FLOWER_FALSE + chance.z * BUSH_FALSE) / total;
    return mix(color, kinds, min(2.0 * total, 1.0));
}

#endif
```

<a id="ch39-understory-chance"></a>

### Attempt CH39-understory-chance: three rules

Write this function, below `edge`:

```glsl
vec3 understoryChance(float w[6], float forest, float slope, vec2 xz);
```

It returns the chance of a fern, of a flower and of a bush. `w` are the six weights,
`w[GRASS]`, `w[SOIL]`, `w[SCREE]` and so on.

- Nothing roots in sand, rock or snow. Call the other three together `rootable`, 1 at most.
- **A fern** likes damp soil, or shade. Where the ground is soil, it gets `FERN_CHANCE`. In
  the forest it gets 0.6 of that, but only where the forest is well under way (from 0 at *f*
  = 0.3 to all of it at 0.7) and where something can root. The better of the two counts.
- **A flower** wants grass and no trees: `FLOWER_CHANCE`, less where there is less grass,
  and less where there is more forest. And only in drifts. `valueNoise(xz / DRIFT_SIZE +
  vec2(31.7, -12.3))` gives a number for the place, and it rises from 0 at 0.45 to 1 at 0.7.
- **A bush** grows at the edge of the scree, or at the edge of the forest where something
  can root. Again the better of the two, times `BUSH_CHANCE`.
- All of it up to a slope of 0.6, less and less above that, and nothing from 1.0 on.
- If the three make more than 1 together, make them smaller, all by the same factor.

**Acceptance:** by hand, with *f* = 0 and flat ground: soil 0.8 has to give a fern 0.4. And
scree 0.5 has to give a bush 0.35. Then Checkpoint 19.

**Transfer:** why a slope at all? Chapter 38's map knows already where there is rock.

<details>
<summary>Hint 1: "from 0 at 0.3 to all of it at 0.7"</summary>

`smoothstep(0.3, 0.7, forest)`.

</details>

<details>
<summary>Hint 2: "the better of the two"</summary>

`max`. And "less where there is more" is a product with `1.0 - forest`.

</details>

<details>
<summary>Hint 3: the last rule</summary>

Add the three. If the sum is above 1, divide all three by it.

</details>

<details>
<summary>Worked solution: <code>understoryChance</code></summary>

```glsl
// The chance of a fern (x), a flower (y) and a bush (z) where the ground has the weights w, `forest` of
// forest, and the slope `slope`. Nothing roots on sand, rock or snow; nothing grows on the steep; and if the
// three would add up to more than 1, they are scaled down to 1.
vec3 understoryChance(float w[6], float forest, float slope, vec2 xz)
{
    float rootable = clamp(w[GRASS] + w[SOIL] + w[SCREE], 0.0, 1.0);
    float gentle   = 1.0 - smoothstep(0.6, 1.0, slope);
    float drift    = smoothstep(0.45, 0.7, valueNoise(xz / DRIFT_SIZE + vec2(31.7, -12.3)));
    float fern     = FERN_CHANCE * max(w[SOIL], 0.6 * smoothstep(0.3, 0.7, forest) * rootable);
    float flower   = FLOWER_CHANCE * w[GRASS] * (1.0 - forest) * drift;
    float bush     = BUSH_CHANCE * max(edge(w[SCREE]), edge(forest) * rootable);
    vec3  chance   = gentle * vec3(fern, flower, bush);
    float total    = chance.x + chance.y + chance.z;
    return total > 1.0 ? chance / total : chance;
}
```

**The transfer.** The map is coarse, 32 m to a texel. On 9 % of the island's land the ground
is steeper than 0.6, and two fifths of that is still grass or scree on the map.

</details>

To see it, the terrain paints it. A flag in `HorizonTypes.h`, below `TERRAIN_SHOW_READS`:

```c
#define TERRAIN_SHOW_UNDERSTORY 512u   /* Chapter 39 section 8: where the small plants may grow, in false colours */
```

In `Terrain.frag.glsl`, the include below `GroundMaterials.glsl`, and the block above the
one that begins with `if ((terrain.flags & TERRAIN_SHOW_READS) != 0u)`:

```glsl
#include "Understory.glsl"        // Chapter 39 section 8: where the small plants grow
```

```glsl
    // Chapter 39 section 8: where the small plants may grow, by the chances that this shader's own weights give.
    if ((terrain.flags & TERRAIN_SHOW_UNDERSTORY) != 0u && groundHeight >= 0.0)
    {
        float forestHere = forestDensity(heightmap, terrain.heightmap, worldPosition.xz);
        float slope      = groundSlope(heightmap, terrain.heightmap, worldPosition.xz);
        color = understoryFalseColor(color, understoryChance(w, forestHere, slope, worldPosition.xz));
    }
```

`TerrainSettings` gets a switch after `showReads`, and `Terrain::Record` sets the flag,
below the line for `showReads`:

```cpp
    bool showUnderstory = false;    // Chapter 39 section 8: where the small plants may grow, in false colours
```

```cpp
    if (ground && settings.showUnderstory) { flags |= TERRAIN_SHOW_UNDERSTORY; }   // Chapter 39 section 8
```

But the box stands with the plants, at the end of their header:

```cpp
    // Section 8: where the small plants may grow, painted by the terrain, and its key.
    ImGui::SeparatorText("Understory");
    ImGui::Checkbox("Show understory", &m_terrainSettings.showUnderstory);
    if (m_terrainSettings.showUnderstory)
    {
        ImGui::TextUnformatted("Fern teal, flower yellow, bush brown");
    }
```

### Checkpoint 19: three false colours

**Predict** for four of the views in the **Ground** header what you will see: **Stream** (a
stream, soil along it, grass around), **Meadow** (grass, no forest), **Cliff** (a rock face
with scree at its foot), and **Shore** (a beach).

There is a new shader file, so run `GenerateProjects.bat`. (Else the build does not notice
when you change that file later.) Build, open **Plants**, and tick **Show understory**.

<details>
<summary>Check your predictions</summary>

- Stream: a band of teal along the soil, across the picture and up into the hills, and
  yellow drifts in the grass.
- Meadow: broad yellow drifts, and plain grass between them.
- Cliff: brown where scree and grass meet. The rock stays rock.
- Shore: sand.

</details>

---

## 9. Planted by the GPU

Cut the ground into squares of 2 m, **cells**. In each cell stands one small plant at most.
Which one, and where in the cell, is not written down anywhere. It comes out of the number
of the cell, as Chapter 37's trees came out of theirs. So you can walk away and come back,
and the same fern stands there.

> **Jump:** this is the grass of Chapter 26 once more: plant, test against the view, append.
> Two things are new. The pass reads the island, so it needs the island's set and what the
> terrain pushes. And its draws take each plant out of a *vertex buffer* (Chapter 19,
> section 2). So keep two buffers in mind, and who reads each of them: the **instances**,
> one entry for each plant, and the **commands**, which say how many to draw.

### One plant from one cell

A compute shader shows nothing by itself. So try the rule first where you can see it: in the
terrain's shader, for now.

<a id="ch39-a-plant-from-its-cell"></a>

### Attempt CH39-a-plant-from-its-cell: what grows in here?

In `Terrain.frag.glsl`, below the block for `TERRAIN_SHOW_UNDERSTORY`, write one more with
the same condition. The pixel at `worldPosition` asks: which cell am I in, does a plant grow
in it, and am I close to that plant?

- The cell is `ivec2(floor(worldPosition.xz / 2.0))`.
- Its random numbers start as those of a tree do, with another number at the end:

  ```glsl
  uint state = uint(cell.x) * 2654435761u ^ pcgHash(uint(cell.y) + 39u);
  ```

  Take them in this order, so that your plants are the ones that this page counts: *x*, *z*,
  the turn, the size, the kind.
- The place: anywhere in the middle 80 % of the cell.
- The size: from 0.8 to 1.2.
- The kind: work out the chances *at the plant's place*, and let the last number choose.
  Below the chance of a fern it is a fern (0). Below fern and flower together a flower (1),
  below all three together a bush (2). Above that nothing grows.
- If something grows there, and the pixel is nearer to it than 0.3 m times its size, it gets
  the kind's false colour.

**Acceptance:** Checkpoint 20.

**Transfer:** you take the chances at the pixel, and not at the plant's place. The two are
never more than 2.6 m apart. What can go wrong all the same?

<details>
<summary>Hint 1: what you have for the chances</summary>

The block above calls the same three functions, with `worldPosition.xz`. Now they get the
plant's place. And `groundWeights(groundMap, groundMapUv(xz, terrain.heightmap.x), there)`
fills an array of six weights for it.

</details>

<details>
<summary>Hint 2: the middle 80 %</summary>

`(vec2(cell) + 0.1 + 0.8 * vec2(x, z)) * 2.0`.

</details>

<details>
<summary>Hint 3: one number, four outcomes</summary>

Put the three chances one after the other on a line from 0 to 1. The number falls somewhere on it.

</details>

<details>
<summary>Worked solution: the block</summary>

```glsl
    // For now: one plant for each cell of 2 m, as a dot.
    if ((terrain.flags & TERRAIN_SHOW_UNDERSTORY) != 0u && groundHeight >= 0.0)
    {
        ivec2 cell  = ivec2(floor(worldPosition.xz / 2.0));
        uint  state = uint(cell.x) * 2654435761u ^ pcgHash(uint(cell.y) + 39u);
        float x     = randomFloat(state);
        float z     = randomFloat(state);
        vec2  xz    = (vec2(cell) + 0.1 + 0.8 * vec2(x, z)) * 2.0;
        float angle = 6.2831853 * randomFloat(state);
        float size  = 0.8 + 0.4 * randomFloat(state);
        float roll  = randomFloat(state);

        float there[6];
        groundWeights(groundMap, groundMapUv(xz, terrain.heightmap.x), there);
        vec3 chance = understoryChance(there, forestDensity(heightmap, terrain.heightmap, xz),
                                       groundSlope(heightmap, terrain.heightmap, xz), xz);
        uint kind = roll < chance.x ? 0u : roll < chance.x + chance.y ? 1u : roll < chance.x + chance.y + chance.z ? 2u : 3u;
        if (kind < 3u && distance(worldPosition.xz, xz) < 0.3 * size)
        {
            color = kind == 0u ? FERN_FALSE : kind == 1u ? FLOWER_FALSE : BUSH_FALSE;
        }
    }
```

**The transfer.** Two pixels of the same dot can come to different answers. The dot would be
half fern, or cut in two. Everything about a plant has to be decided once, at one place.

</details>

### Checkpoint 20: dots on the ground

Build, press **Stream**, and tick **Show understory**. On the false colours lie small dots,
teal and yellow, and never two in one square of 2 m.

Turn around, walk on, and come back. **What do the dots do, and why?**

<details>
<summary>Check your answer</summary>

Nothing. A dot depends on its cell and on the island, and neither of them knows about you.

</details>

A dot is a place, a kind and a size. That is all that an instance needs. So now the same
rule goes into a compute shader. The block in the terrain's shader has done its work; you
will move it in a moment.

### Meshes of its own

The three plants are small. The new class copies them into a vertex buffer and an index
buffer of its own, 0.2 MB together, because the big buffers of `SceneRenderer` are its
private matter. (The page after this chapter does away with the copy.)

An indirect draw draws one part of one mesh. The fern has one part, its fronds. The flower
has two, stem and head, and the bush has two, bark and leaves. The pass will use two levels,
LOD0 and LOD1.

**Work it out:**

1. How many draws is that?
2. The instances of a kind at one level lie next to each other in the instance buffer. The
   pass looks 80 m far in every direction, and that makes a square of 80 × 80 cells. In the
   worst case every one of them grows that kind at that level. How many places does each of
   these groups need, and how many has the whole buffer?
3. A draw finds its group by `firstInstance`. Which value does it have for the leaves of a
   bush at LOD1? And for its bark?

<details>
<summary>Check your answers</summary>

1. (1 + 2 + 2) · 2 = 10.
2. 6,400. There are 3 kinds at 2 levels, so 6 groups, and 38,400 places. More can never
   come, so nothing has to be tested later.
3. The group is 2 · kind + level = 2 · 2 + 1 = 5. So it is 5 · 6,400 = 32,000. For its bark
   it is the same: both parts are drawn for the same plants.

</details>

`Shaders/Horizon/UnderstoryTypes.h` is for both languages:

```c
/* Shaders/Horizon/UnderstoryTypes.h - Chapter 39 section 9: the understory's C++/GLSL twins. GLSL includes it
   as "UnderstoryTypes.h", C++ as "Horizon/UnderstoryTypes.h". */
#ifndef PF_HORIZON_UNDERSTORY_TYPES_H
#define PF_HORIZON_UNDERSTORY_TYPES_H

#include "SharedShaderTypes.h"   /* DrawIndexedIndirectCommand, for both sides; on the C++ side, the vec4 and uint aliases */

#ifdef __cplusplus
    namespace pf::demos::horizon {
    using shared::vec4;
    using shared::uint;
    using shared::DrawIndexedIndirectCommand;
#endif

#define UNDERSTORY_CELL     2.0f   /* metres: one small plant at most in each square of this size */
#define UNDERSTORY_KINDS    3u     /* 0 a fern, 1 a flower, 2 a bush: understoryChance's order */
#define UNDERSTORY_COMMANDS 10u    /* one per kind, level and part: (1 + 2 + 2) parts, at LOD0 and LOD1 */
#define UNDERSTORY_GROUP    8u     /* the generate pass's workgroups: 8 x 8 cells */

/* The draws, which the generate pass counts into with atomicAdd, and which are read back for the panel. */
struct UnderstoryCommands
{
    DrawIndexedIndirectCommand commands[UNDERSTORY_COMMANDS];   /*   0 */
};                                                               /* 200 */

#ifdef __cplusplus
    static_assert(sizeof(UnderstoryCommands) == 200, "UnderstoryCommands layout drifted.");
    }
#endif

#endif
```

The class starts small. `Understory.h`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 39: the understory, bushes, ferns and flowers planted by the GPU every frame
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Horizon/Understory.h
#pragma once

#include "PillowFort/Demos/Horizon/Props.h"
#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/Scene/Bounds.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include "Horizon/HorizonTypes.h"      // TerrainDraw
#include "Horizon/UnderstoryTypes.h"   // UnderstoryParams, UnderstoryCommands

#include <glm/glm.hpp>
#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>
#include <functional>
#include <vector>

namespace pf::demos::horizon {

// Section 9: the farthest the understory ever reaches, and so the most cells it ever plants per side: a
// region of the instance buffer holds one plant per cell of that square, so it cannot overflow.
inline constexpr float    UNDERSTORY_MAX_REACH = 80.0f;   // metres
inline constexpr uint32_t UNDERSTORY_MAX_CELLS = 80;      // per side: 6,400 cells

// Section 9: the three kinds, in understoryChance's order (section 8), which is the kind numbers' too.
inline constexpr std::array<const char*, UNDERSTORY_KINDS> UNDERSTORY_PLANTS{ "Fern", "Flower", "Bush" };

// The bushes, ferns and flowers within reach of the camera, placed from nothing every frame by a compute
// pass and drawn by indirect draws. A demo owns one: Initialize in Setup, after the props are registered and
// the terrain has its island set; RecordCompute before the scene pass, Draw inside it.
class Understory
{
public:
    Understory() = default;
    Understory(const Understory&) = delete;
    Understory& operator=(const Understory&) = delete;

    // Section 9: the three plants' LOD0 and LOD1 meshes, copied from the props' scene into buffers of its
    // own; the instances and the commands; the generate pass and its sets.
    InitializationResult Initialize(const vulkan_graphics::VulkanContext& context, VkPipelineCache pipelineCache,
                                    const Props& props, VkDescriptorSetLayout frameSetLayout,
                                    VkDescriptorSetLayout islandSetLayout);
    void Shutdown();   // the host has idled the device; safe after a partial Initialize

private:
    InitializationResult CopyMeshes(const Props& props);                        // section 9

    vulkan_graphics::VulkanContext m_context;                          // copies of borrowed handles
    VkPipelineCache                m_pipelineCache = VK_NULL_HANDLE;   // borrowed

    // The plants' vertices and indices, and what the draws start from: every instance count 0.
    std::vector<scene::Vertex>                m_vertexData;
    std::vector<uint32_t>                     m_indexData;
    UnderstoryCommands                        m_template{};
    std::array<uint32_t, UNDERSTORY_COMMANDS> m_materials{};   // each command's material
    std::array<glm::vec4, UNDERSTORY_KINDS>   m_kinds{};       // UnderstoryParams::kinds
};

} // namespace pf::demos::horizon
```

and `Understory.cpp`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 39: the understory, bushes, ferns and flowers planted by the GPU every frame
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Horizon/Understory.cpp
#include "PillowFort/Demos/Horizon/Understory.h"

#include "PillowFort/ErrorReporting/Log.h"
#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <format>
#include <limits>

namespace pf::demos::horizon {

using namespace vulkan_graphics;

static_assert(sizeof(DrawIndexedIndirectCommand) == sizeof(VkDrawIndexedIndirectCommand), "The command twins drifted.");
```

`CopyMeshes` goes through the kinds, the levels and the parts, and writes a command for
each, with a count of 0:

```cpp
// Section 9: each plant's LOD0 and LOD1, one after the other in one small vertex and index buffer of the
// understory's own, and a command for each of their submeshes: (kind, level, part), the parts of a kind's
// two levels alike (the plant-space contract, section 2): the fern's frond; the flower's stem and head; the
// bush's bark and leaves. Every command of a kind and level draws the same instances, from the start of
// their region: firstInstance.
InitializationResult Understory::CopyMeshes(const Props& props)
{
    const scene::Scene& world = props.World();
    uint32_t command = 0;
    for (uint32_t kind = 0; kind < UNDERSTORY_KINDS; ++kind)
    {
        std::array<uint32_t, 3> meshes{};
        if (!props.PlantMeshes(UNDERSTORY_PLANTS[kind], meshes))
        {
            return InitializationResult::failure(std::format("{} was not loaded.", UNDERSTORY_PLANTS[kind]));
        }
        const uint32_t parts = static_cast<uint32_t>(world.GetMesh(meshes[0]).data.submeshes.size());
        if (world.GetMesh(meshes[1]).data.submeshes.size() != parts || command + 2 * parts > UNDERSTORY_COMMANDS)
        {
            return InitializationResult::failure(std::format("{}'s levels do not match.", UNDERSTORY_PLANTS[kind]));
        }

        // The sphere round LOD0, as Chapter 37 section 5 measures it: its radius, and its middle's height.
        const scene::Aabb& box = world.GetMesh(meshes[0]).bounds;
        m_kinds[kind] = glm::vec4(0.5f * glm::length(box.max - box.min), 0.5f * (box.min.y + box.max.y),
                                  static_cast<float>(command), static_cast<float>(parts));

        for (uint32_t level = 0; level < 2; ++level)
        {
            const scene::MeshData& data        = world.GetMesh(meshes[level]).data;
            const int32_t          firstVertex = static_cast<int32_t>(m_vertexData.size());
            const uint32_t         firstIndex  = static_cast<uint32_t>(m_indexData.size());
            m_vertexData.insert(m_vertexData.end(), data.vertices.begin(), data.vertices.end());
            m_indexData.insert(m_indexData.end(), data.indices.begin(), data.indices.end());
            for (const scene::Submesh& submesh : data.submeshes)
            {
                m_template.commands[command] = {
                    .indexCount    = submesh.indexCount,
                    .instanceCount = 0,
                    .firstIndex    = firstIndex + submesh.firstIndex,
                    .vertexOffset  = firstVertex,
                    .firstInstance = (2 * kind + level) * UNDERSTORY_MAX_CELLS * UNDERSTORY_MAX_CELLS,
                };
                m_materials[command] = submesh.materialIndex;   // the scene's, which RegisterProps kept
                ++command;
            }
        }
    }
    if (command != UNDERSTORY_COMMANDS)
    {
        return InitializationResult::failure("The understory's plants do not have the parts it expects.");
    }
    return InitializationResult::success();
}
```

`m_kinds` holds four numbers for each kind, for the shader: the radius of the ball around
the plant, the height of its middle, its first command, and how many parts it has.

`Initialize` and `Shutdown`, for now. After `CopyMeshes` the namespace is closed.

```cpp
InitializationResult Understory::Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                            const Props& props, VkDescriptorSetLayout /*frameSetLayout*/,
                                            VkDescriptorSetLayout /*islandSetLayout*/)
{
    m_context       = context;
    m_pipelineCache = pipelineCache;
    if (auto result = CopyMeshes(props); !result) { return result; }
    // For now: say what has been copied.
    Log::info(std::format("Understory: {} triangles in {} draws", m_indexData.size() / 3, UNDERSTORY_COMMANDS).c_str());
    return InitializationResult::success();
}
```

```cpp
// For now: only the CPU's copies.
void Understory::Shutdown()
{
    std::vector<scene::Vertex>{}.swap(m_vertexData);
    std::vector<uint32_t>{}.swap(m_indexData);
    m_template  = {};
    m_materials = {};
    m_kinds     = {};
}
```

The demo has one of these. `HorizonDemo.h` includes
`"PillowFort/Demos/Horizon/Understory.h"`, and as its last member:

```cpp
    // Chapter 39 section 9: the understory.
    Understory m_understory;
```

`Setup` starts it below the line that resizes `m_leafMaterials`. If it cannot be had, the
demo goes on without it:

```cpp
    // Chapter 39 section 9: the understory, which copies the small plants' meshes and reads the island; if it
    // cannot, the demo runs on without it.
    if (m_props.PlantsLoaded())
    {
        if (auto result = m_understory.Initialize(m_context.vulkan, m_context.pipelineCache, m_props,
                                                  m_sceneRenderer.FrameSetLayout(), m_terrain.IslandSetLayout());
            !result)
        {
            Log::warning(std::format("No understory: {}", result.message()).c_str());
            m_understory.Shutdown();
        }
    }
```

`Teardown` gets `m_understory.Shutdown();`, below `m_timestamps.Shutdown();`.

### Checkpoint 21: a number in the log

**Predict** the number of triangles that has been copied. The fern has 90 and 20 at its two
levels, the flower 34 and 10, the bush 1,674 and 780.

Run `GenerateProjects.bat`, build, and look into the log.

<details>
<summary>Check your prediction</summary>

`Understory: 2608 triangles in 10 draws`.

</details>

### Buffers and a pass

Each frame the pass writes the instances and counts them in the commands. The draws read
both, and a copy of the commands goes back to the CPU for the panel. What the pass has to
know, camera and view and reach, comes in a small uniform buffer.

**Work it out:** `m_instances` and `m_commands` are written by the pass. By whom are they
read, and by whom else are the commands written? So which usage flags does each of them
need?

<details>
<summary>Check your answer</summary>

The instances: a storage buffer for the pass, and a vertex buffer for the draws.

The commands: a storage buffer for the pass, an indirect buffer for the draws, a transfer
source for the copy, and a transfer destination, because every frame has to start with
counts of 0.

</details>

In `UnderstoryTypes.h`, above `UnderstoryCommands`:

```c
/* One plant, as the draw reads it: two instance-rate vertex attributes (Chapter 19 section 2). */
struct PlantInstance
{
    vec4 place;   /*  0  xyz: where it stands; w: its size, 1 as the plant file has it */
    vec4 turn;    /* 16  x, y: the cosine and sine of its turn about +Y; zw unused */
};                /* 32 */

/* What the generate pass reads. std140, one buffer per frame in flight. */
struct UnderstoryParams
{
    vec4  camera;            /*   0  xyz: the camera; w: the reach (m), past which nothing grows */
    vec4  frustumPlanes[6];  /*  16  Chapter 26 section 3's culling planes: xyz inward unit normal, w distance */
    vec4  clearings[8];      /* 112  xy: the middle of a place where nothing grows; z: its radius (m) */
    vec4  kinds[3];          /* 240  per kind, four numbers in one vec4: x its sphere's radius at size 1,
                                     y its middle's height (m), z its first command, w its parts (commands
                                     per level) */
    float fade;              /* 288  metres: a plant shrinks to nothing over the reach's last `fade` */
    float screenScale;       /* 292  Chapter 37 section 5's: viewport height / tan(fov / 2), times the LOD bias */
    float lodPixels;         /* 296  a plant whose sphere is this many pixels wide or more is LOD0, else LOD1 */
    uint  capacity;          /* 300  instances a region of the instance buffer holds: one per cell */
    int   firstCellX;        /* 304  the square of cells round the camera: its first cell, counted from the */
    int   firstCellZ;        /* 308  origin, and its side */
    uint  cellsPerSide;      /* 312 */
    uint  padding0;          /* 316 */
};                           /* 320 */
```

with their asserts:

```c
    static_assert(sizeof(PlantInstance) == 32, "PlantInstance layout drifted.");
    static_assert(sizeof(UnderstoryParams) == 320, "UnderstoryParams layout drifted.");
    static_assert(offsetof(UnderstoryParams, fade) == 288, "UnderstoryParams alignment drifted.");
```

In `Understory.h`, above the class:

```cpp
// Section 9: what the last frame planted, read back two frames later (Chapter 20 section 9).
struct UnderstoryCounts
{
    std::array<std::array<uint32_t, 2>, UNDERSTORY_KINDS> planted{};   // by kind, then by level
    bool                                                  valid = false;
};
```

below `Shutdown`:

```cpp
    bool Ready() const { return m_pipeline != VK_NULL_HANDLE; }
```

below `CopyMeshes`:

```cpp
    InitializationResult CreateBuffers();                                       // section 9
    InitializationResult CreatePass(VkDescriptorSetLayout frameSetLayout,
                                    VkDescriptorSetLayout islandSetLayout);     // section 9
```

and the rest of the members, at the end:

```cpp
    // The buffers: the plants' vertices and indices, the six regions of instances and the commands, and per
    // frame in flight the parameters, the readback of the commands, and whether the readback holds a copy.
    vulkan_graphics::AllocatedBuffer m_vertices;
    vulkan_graphics::AllocatedBuffer m_indices;
    vulkan_graphics::AllocatedBuffer m_instances;   // 6 regions
    vulkan_graphics::AllocatedBuffer m_commands;
    std::array<vulkan_graphics::AllocatedBuffer, vulkan_graphics::FRAMES_IN_FLIGHT> m_params;
    std::array<vulkan_graphics::AllocatedBuffer, vulkan_graphics::FRAMES_IN_FLIGHT> m_readback;
    std::array<bool, vulkan_graphics::FRAMES_IN_FLIGHT>                             m_pending{};
    UnderstoryCounts                                                                m_counts;

    // The generate pass: its set layout, the pool its sets come from, a set per frame in flight, its pipeline
    // layout and its pipeline.
    VkDescriptorSetLayout                                          m_setLayout = VK_NULL_HANDLE;
    VkDescriptorPool                                               m_pool      = VK_NULL_HANDLE;
    std::array<VkDescriptorSet, vulkan_graphics::FRAMES_IN_FLIGHT> m_sets{};
    VkPipelineLayout                                               m_layout    = VK_NULL_HANDLE;
    VkPipeline                                                     m_pipeline  = VK_NULL_HANDLE;
```

**Write `CreateBuffers`.** Meshes, instances and commands are for the graphics card alone;
the first two are filled with `uploadToBuffer`. For each frame in flight there is a uniform
buffer that the CPU writes, and a `createReadbackBuffer`.

<details>
<summary><code>CreateBuffers</code></summary>

```cpp
InitializationResult Understory::CreateBuffers()
{
    const VkDeviceSize vertexBytes   = m_vertexData.size() * sizeof(scene::Vertex);
    const VkDeviceSize indexBytes    = m_indexData.size() * sizeof(uint32_t);
    const VkDeviceSize instanceBytes = 2 * UNDERSTORY_KINDS * UNDERSTORY_MAX_CELLS * UNDERSTORY_MAX_CELLS * sizeof(PlantInstance);
    m_vertices  = createBuffer(m_context, vertexBytes, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
    m_indices   = createBuffer(m_context, indexBytes, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
    m_instances = createBuffer(m_context, instanceBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, false);
    m_commands  = createBuffer(m_context, sizeof(UnderstoryCommands),
                               VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT
                               | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, false);
    bool ok = m_vertices.buffer != VK_NULL_HANDLE && m_indices.buffer != VK_NULL_HANDLE &&
              m_instances.buffer != VK_NULL_HANDLE && m_commands.buffer != VK_NULL_HANDLE;
    for (uint32_t frame = 0; frame < FRAMES_IN_FLIGHT; ++frame)
    {
        m_params[frame]   = createBuffer(m_context, sizeof(UnderstoryParams), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
        m_readback[frame] = createReadbackBuffer(m_context, sizeof(UnderstoryCommands));
        ok = ok && m_params[frame].buffer != VK_NULL_HANDLE && m_readback[frame].buffer != VK_NULL_HANDLE;
    }
    if (!ok)
    {
        return InitializationResult::failure("Creating the understory's buffers failed.");
    }
    if (auto result = uploadToBuffer(m_context, m_vertices, m_vertexData.data(), vertexBytes); !result) { return result; }
    return uploadToBuffer(m_context, m_indices, m_indexData.data(), indexBytes);
}
```

</details>

`CreatePass` has a set of its own at number 2: the parameters, the instances and the
commands. In front of it stand the frame's set and the island's, as in every pass of this
demo. The push constants are the terrain's:

```cpp
// Section 9: the generate pass. Its layout is the island's plan (Chapter 38 section 2): set 0 the frame's,
// which no compute shader can see but holds the number; set 1 the island; set 2 its own: the parameters, one
// buffer per frame in flight, the instances and the commands. Its push constants are the terrain's.
InitializationResult Understory::CreatePass(VkDescriptorSetLayout frameSetLayout, VkDescriptorSetLayout islandSetLayout)
{
    const std::array<VkDescriptorSetLayoutBinding, 3> bindings{ {
        { .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .descriptorCount = 1,
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
        { .binding = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 1,
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
        { .binding = 2, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 1,
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
    } };
    // A set per frame in flight.
    if (!createDescriptorSets(m_context, bindings, m_setLayout, m_pool, m_sets))
    {
        return InitializationResult::failure("Creating the understory's descriptor sets failed.");
    }
    for (uint32_t frame = 0; frame < FRAMES_IN_FLIGHT; ++frame)
    {
        const std::array<VkDescriptorBufferInfo, 3> buffers{ {
            { m_params[frame].buffer, 0, sizeof(UnderstoryParams) },
            { m_instances.buffer, 0, VK_WHOLE_SIZE },
            { m_commands.buffer, 0, VK_WHOLE_SIZE },
        } };
        std::array<VkWriteDescriptorSet, 3> writes{};
        for (uint32_t binding = 0; binding < writes.size(); ++binding)
        {
            writes[binding] = {
                .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstSet          = m_sets[frame],
                .dstBinding      = binding,
                .descriptorCount = 1,
                .descriptorType  = bindings[binding].descriptorType,
                .pBufferInfo     = &buffers[binding],
            };
        }
        vkUpdateDescriptorSets(m_context.device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
    }

    const std::array<VkDescriptorSetLayout, 3> layouts{ frameSetLayout, islandSetLayout, m_setLayout };
    const VkPushConstantRange pushRange{ .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT, .offset = 0, .size = sizeof(TerrainDraw) };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = static_cast<uint32_t>(layouts.size()),
        .pSetLayouts            = layouts.data(),
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    VkPipelineLayout createdPipelineLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.device, &layoutInfo, nullptr, &createdPipelineLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the understory.");
    }
    m_layout = createdPipelineLayout;
    m_pipeline = createComputePipeline(m_context.device, m_pipelineCache, "Horizon/UnderstoryGenerate.comp.spv", m_layout);
    if (m_pipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the understory's generate pipeline failed.");
    }
    return InitializationResult::success();
}
```

`Initialize` is finished now, and so is `Shutdown`:

```cpp
InitializationResult Understory::Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                            const Props& props, VkDescriptorSetLayout frameSetLayout,
                                            VkDescriptorSetLayout islandSetLayout)
{
    m_context       = context;
    m_pipelineCache = pipelineCache;
    if (auto result = CopyMeshes(props); !result) { return result; }
    if (auto result = CreateBuffers(); !result)   { return result; }
    return CreatePass(frameSetLayout, islandSetLayout);
}
```

```cpp
void Understory::Shutdown()
{
    const VkDevice device = m_context.device;
    if (device == VK_NULL_HANDLE)
    {
        return;   // Initialize never ran
    }
    vkDestroyPipeline(device, m_pipeline, nullptr);
    vkDestroyPipelineLayout(device, m_layout, nullptr);
    vkDestroyDescriptorPool(device, m_pool, nullptr);   // frees the sets with it
    vkDestroyDescriptorSetLayout(device, m_setLayout, nullptr);
    for (uint32_t frame = 0; frame < FRAMES_IN_FLIGHT; ++frame)
    {
        destroyBuffer(m_context, m_params[frame]);
        destroyBuffer(m_context, m_readback[frame]);
    }
    destroyBuffer(m_context, m_commands);
    destroyBuffer(m_context, m_instances);
    destroyBuffer(m_context, m_indices);
    destroyBuffer(m_context, m_vertices);
    std::vector<scene::Vertex>{}.swap(m_vertexData);
    std::vector<uint32_t>{}.swap(m_indexData);
    m_template      = {};
    m_materials     = {};
    m_kinds         = {};
    m_vertices      = {};
    m_indices       = {};
    m_instances     = {};
    m_commands      = {};
    m_params        = {};
    m_readback      = {};
    m_pending       = {};
    m_counts        = {};
    m_setLayout     = VK_NULL_HANDLE;
    m_pool          = VK_NULL_HANDLE;
    m_sets          = {};
    m_layout        = VK_NULL_HANDLE;
    m_pipeline      = VK_NULL_HANDLE;
    m_pipelineCache = VK_NULL_HANDLE;
    m_context       = {};
}
```

And the shader. It begins as every pass does that reads the island. In its `main` each
invocation looks at one cell, and for now it only asks whether the cell's plant would be
near enough:

```glsl
// Shaders/Horizon/UnderstoryGenerate.comp.glsl - Chapter 39 section 9: the understory, planted from nothing
// every frame. One invocation per 2 m cell of the square round the camera: the cell's own random numbers
// say where in it a plant would stand, which kind, its turn and its size; the island says whether it grows
// there (section 8's chances); and a plant that grows, is near enough, outside every clearing and in view is
// appended to its kind and level's region, and counted into that region's draws, which section 10 draws.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "HorizonTypes.h"      // TerrainDraw, TREE_CELL
#include "UnderstoryTypes.h"   // UnderstoryParams, PlantInstance, UnderstoryCommands

layout(local_size_x = UNDERSTORY_GROUP, local_size_y = UNDERSTORY_GROUP) in;

// The terrain's push constants, first, as every pass that reads the island declares them (Chapter 38 section
// 2): TerrainHeight.glsl's functions read `terrain`.
layout(push_constant) uniform TerrainBlock
{
    TerrainDraw terrain;
};

#include "TerrainHeight.glsl"     // set 1, the island; terrainHeight, as the rings draw it this frame
#include "GroundMaterials.glsl"   // Chapter 38's groundWeights; through it forestDensity, treeInCell
#include "Understory.glsl"        // section 8: understoryChance

// Set 2: the understory's own.
layout(std140, set = 2, binding = 0) uniform ParamsBlock { UnderstoryParams params; };
layout(std430, set = 2, binding = 1) writeonly buffer InstanceBlock { PlantInstance plants[]; };
layout(std430, set = 2, binding = 2) buffer CommandBlock { UnderstoryCommands draws; };

void main()
{
    if (gl_GlobalInvocationID.x >= params.cellsPerSide || gl_GlobalInvocationID.y >= params.cellsPerSide)
    {
        return;   // the last workgroups run past the square's edge
    }

    // The cell's own numbers, in the same order every frame: Chapter 37's treeInCell, with another salt. Each
    // randomFloat advances `state`; separate statements make the mapping from each draw to a plant
    // property explicit.
    ivec2 cell  = ivec2(params.firstCellX, params.firstCellZ) + ivec2(gl_GlobalInvocationID.xy);
    uint  state = uint(cell.x) * 2654435761u ^ pcgHash(uint(cell.y) + 39u);
    float x     = randomFloat(state);
    float z     = randomFloat(state);
    vec2  xz    = (vec2(cell) + 0.1 + 0.8 * vec2(x, z)) * UNDERSTORY_CELL;

    // Near enough: the reach, with the last `fade` metres shrinking it to nothing (Chapter 37 section 7).
    float across = distance(xz, params.camera.xz);
    if (across > params.camera.w)
    {
        return;
    }

    atomicAdd(draws.commands[0].instanceCount, 1u);   // for now: every cell counts, as a fern
}
```

### Checkpoint 22: nothing, and no complaint

Run `GenerateProjects.bat`, build, and start. Everything is as before, and the log is quiet.

Is somebody looking at all? In `CreatePass`, give binding 2 the stage
`VK_SHADER_STAGE_VERTEX_BIT` for one run. **What do you expect?** (In the debugger the
program stops at such a message. Ctrl+F5 starts it without one.)

<details>
<summary>Check your answer</summary>

`VUID-VkComputePipelineCreateInfo-layout-07988`. The shader uses a binding that its stage is
not allowed to see. Change it back.

</details>

### The first count

`RecordCompute` does the work of a frame. In `Understory.h`, below `Ready`, and its constant
above the class:

```cpp
    // Section 9. In Record, after the fence wait: what this slot planted last time.
    void ReadCounts(uint32_t frameIndex);

    // Section 9. Outside the scene pass: this frame's plants, within `reach` metres of `camera` and in `view`,
    // on the island as `terrain` draws it.
    InitializationResult RecordCompute(VkCommandBuffer commandBuffer, uint32_t frameIndex, glm::vec3 camera, const scene::Frustum& view,
                       float reach, float screenScale, const TerrainDraw& terrain, VkDescriptorSet islandSet);

    const UnderstoryCounts& Counts() const { return m_counts; }
```

```cpp
// Section 9: a small plant whose sphere is at least this many pixels wide on screen is LOD0, else LOD1.
inline constexpr float UNDERSTORY_LOD_PIXELS = 60.0f;
```

In `Understory.cpp`, above `Initialize`, stands where nothing may grow:

```cpp
// The clearings, where nothing grows, as many as UnderstoryParams::clearings holds: every village, for 90 m
// round its middle, where its houses stand; and every landmark, for 25 m.
constexpr float VILLAGE_CLEARING  = 90.0f;   // metres
constexpr float LANDMARK_CLEARING = 25.0f;   // metres
static_assert(VILLAGES.size() + LANDMARKS.size() == 8, "UnderstoryParams::clearings holds eight.");
```

And the function, at the end:

```cpp
InitializationResult Understory::RecordCompute(VkCommandBuffer commandBuffer, uint32_t frameIndex, glm::vec3 camera,
                               const scene::Frustum& view, float reach, float screenScale, const TerrainDraw& terrain,
                               VkDescriptorSet islandSet)
{
    if (frameIndex >= FRAMES_IN_FLIGHT || m_params[frameIndex].buffer == VK_NULL_HANDLE ||
        m_params[frameIndex].allocation == VK_NULL_HANDLE || m_params[frameIndex].mapped == nullptr ||
        m_params[frameIndex].size < sizeof(UnderstoryParams))
    {
        return InitializationResult::failure("Generating understory requires mapped parameters.");
    }
    if (!std::isfinite(camera.x) || !std::isfinite(camera.y) || !std::isfinite(camera.z) || !std::isfinite(reach))
    {
        return InitializationResult::failure("Generating understory requires a finite camera and reach.");
    }
    // A square of cells round the camera's cell. A reach from the panel is held to what the buffers were made
    // for, before it becomes a count. And every cell of the square must have a number that 32 bits can hold.
    reach = std::clamp(reach, 0.0f, UNDERSTORY_MAX_REACH);
    const uint32_t  side  = std::min(2 * static_cast<uint32_t>(std::ceil(reach / UNDERSTORY_CELL)), UNDERSTORY_MAX_CELLS);
    const glm::vec2 centre = glm::floor(glm::vec2(camera.x, camera.z) / UNDERSTORY_CELL);
    const double firstX = static_cast<double>(centre.x) - static_cast<double>(side / 2);
    const double firstZ = static_cast<double>(centre.y) - static_cast<double>(side / 2);
    const double lastOffset = side == 0 ? 0.0 : static_cast<double>(side - 1);
    constexpr double cellMin = static_cast<double>(std::numeric_limits<int32_t>::min());
    constexpr double cellMax = static_cast<double>(std::numeric_limits<int32_t>::max());
    if (firstX < cellMin || firstZ < cellMin || firstX + lastOffset > cellMax || firstZ + lastOffset > cellMax)
    {
        return InitializationResult::failure("Understory cell window must fit signed 32-bit coordinates.");
    }
    const glm::ivec2 first{ static_cast<int32_t>(firstX), static_cast<int32_t>(firstZ) };
    UnderstoryParams params{
        .camera       = glm::vec4(camera, reach),
        .fade         = 0.25f * reach,   // section 9: the reach's last quarter
        .screenScale  = screenScale,
        .lodPixels    = UNDERSTORY_LOD_PIXELS,
        .capacity     = UNDERSTORY_MAX_CELLS * UNDERSTORY_MAX_CELLS,
        .firstCellX   = first.x,
        .firstCellZ   = first.y,
        .cellsPerSide = side,
    };
    std::copy(view.planes.begin(), view.planes.end(), params.frustumPlanes);
    for (size_t i = 0; i < VILLAGES.size(); ++i)
    {
        params.clearings[i] = glm::vec4(VILLAGES[i].centre, VILLAGE_CLEARING, 0.0f);
    }
    for (size_t i = 0; i < LANDMARKS.size(); ++i)
    {
        params.clearings[VILLAGES.size() + i] = glm::vec4(LANDMARKS[i].position, LANDMARK_CLEARING, 0.0f);
    }
    std::copy(m_kinds.begin(), m_kinds.end(), params.kinds);
    std::memcpy(m_params[frameIndex].mapped, &params, sizeof(params));
    const VkResult flushed = vmaFlushAllocation(m_context.allocator, m_params[frameIndex].allocation, 0, VK_WHOLE_SIZE);
    if (flushed != VK_SUCCESS)
    {
        return InitializationResult::failure(std::format("Flushing understory parameters failed: {}.", int(flushed)));
    }

    // (b) Every draw back to no instances: a copy from the command buffer itself, which vkCmdUpdateBuffer
    //     carries (up to 64 KB), so there is no staging buffer. It is one of the spec's clear commands.
    vkCmdUpdateBuffer(commandBuffer, m_commands.buffer, 0, sizeof(UnderstoryCommands), &m_template);

    // (d) One invocation a cell, in 8 x 8 workgroups: a dispatch in two dimensions.
    const std::array<VkDescriptorSet, 2> sets{ islandSet, m_sets[frameIndex] };
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_layout, 1, 2, sets.data(), 0, nullptr);
    vkCmdPushConstants(commandBuffer, m_layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(terrain), &terrain);
    vkCmdDispatch(commandBuffer, groupCount(side, UNDERSTORY_GROUP), groupCount(side, UNDERSTORY_GROUP), 1);

    // (f) The counts, copied for the CPU to read when this slot comes round again (Chapter 20 section 9).
    const VkBufferCopy region{ .srcOffset = 0, .dstOffset = 0, .size = sizeof(UnderstoryCommands) };
    vkCmdCopyBuffer(commandBuffer, m_commands.buffer, m_readback[frameIndex].buffer, 1, &region);
    m_pending[frameIndex] = true;
    return InitializationResult::success();
}
```

It first refuses what would do harm: a buffer that is not there, a camera that is no number.
Then it lays the square of cells around the camera's cell and fills the parameters. Then
come three steps, and they have letters. (Some letters are missing. You will find out why.)

(b) is a command that you have not used yet. `vkCmdUpdateBuffer` writes up to 64 KB into a
buffer, and the bytes travel in the command buffer itself. So a small reset needs no staging
buffer.

**Work it out:** how many workgroups does (d) start, with 80 cells on a side and groups of 8
× 8? How many cells lie in a circle of 80 m around you?

<details>
<summary>Check your answers</summary>

80 / 8 = 10, so 10 × 10 = 100 groups, with 6,400 invocations.

The circle has π · 80² = 20,106 m², and a cell has 4 m². So about 5,027 cells. The rest of
the square lies in its corners.

</details>

**Write `ReadCounts`.** A slot's copy is finished when its fence has been waited for, two
frames later. If `m_pending` says that there is one, read it with `readBuffer`, and fill
`m_counts`. For a kind *k*, the first command at LOD0 is `m_kinds[k].z`, and the one at LOD1
comes as many commands later as the kind has parts, `m_kinds[k].w`.

<details>
<summary><code>ReadCounts</code></summary>

```cpp
// Section 9: two frames after a slot recorded its pass, its fence has been waited, so its copy is final.
void Understory::ReadCounts(uint32_t frameIndex)
{
    if (!m_pending[frameIndex])
    {
        return;
    }
    UnderstoryCommands read{};
    if (auto result = readBuffer(m_context, m_readback[frameIndex], &read, sizeof(read)); !result)
    {
        Log::error(result.message());
        return;   // keep the last valid statistics; do not publish a failed read
    }
    m_pending[frameIndex] = false;
    for (uint32_t kind = 0; kind < UNDERSTORY_KINDS; ++kind)
    {
        const uint32_t first = static_cast<uint32_t>(m_kinds[kind].z);
        const uint32_t parts = static_cast<uint32_t>(m_kinds[kind].w);
        m_counts.planted[kind] = { read.commands[first].instanceCount, read.commands[first + parts].instanceCount };
    }
    m_counts.valid = true;
}
```

If the read fails, the old numbers stay, and the slot is tried again.

</details>

**The terrain's side.** The pass has to read the island as the rings draw it in this frame,
so it needs the same push constants. `Terrain::Record` puts them together. Take that out
into a function of its own: cut everything from `uint32_t flags = 0;` to the end of the
struct `draw`, and put it above `Record`, with a first line and a `return`:

```cpp
// Chapter 39 section 9: the push constants Record pushes, for any pass that reads the island as the rings
// draw it this frame: Record's own block until Chapter 39, which moved it here for its second user. Its
// comments name the chapters that added each part.
TerrainDraw Terrain::DrawConstants(const TerrainSettings& settings, glm::vec2 ringCenter, bool skyOn) const
{
    const TerrainPreset& preset = TERRAIN_PRESETS[settings.preset];
    uint32_t flags = 0;
    if (settings.showCells) { flags |= TERRAIN_SHOW_CELLS; }    // Chapter 36 section 1
    if (settings.showRings) { flags |= TERRAIN_SHOW_RINGS; }    // Chapter 36 section 2
    if (settings.showForest) { flags |= TERRAIN_SHOW_FOREST; }  // Chapter 37 section 6
    if (m_hasHeightmap)     { flags |= TERRAIN_HEIGHTMAP; }     // Chapter 36 section 9
    if (skyOn)              { flags |= TERRAIN_SKY; }           // Chapter 36 section 10 reads it

    // Chapter 38 section 2: the map is read while it was loaded and the panel says so; the photographs, while
    // they were loaded too.
    const bool ground = m_materials.MapSize() > 0 && settings.groundMaterials;
    const bool detail = ground && m_materials.TextureSize() > 0 && settings.groundDetail;
    if (ground)                  { flags |= TERRAIN_GROUND; }
    if (settings.showMaterials)  { flags |= TERRAIN_SHOW_MATERIALS; }
    if (detail)                  { flags |= TERRAIN_GROUND_DETAIL; }
    if (settings.showReads)      { flags |= TERRAIN_SHOW_READS; }
    if (ground && settings.showUnderstory) { flags |= TERRAIN_SHOW_UNDERSTORY; }   // Chapter 39 section 8

    return TerrainDraw{
        .rings     = { ringCenter.x, preset.finestCell, ringCenter.y, static_cast<float>(preset.cells) },
        .ringCount = TERRAIN_RINGS,                                                     // Chapter 36 section 2
        .flags     = flags,
        .heightmap = { MAP_SIZE, HEIGHT_MIN, HEIGHT_MAX - HEIGHT_MIN, 0.0f },           // Chapter 36 section 9
        .sky       = glm::vec4(FALLBACK_SKY, settings.hazeDistance),                    // Chapter 36 sections 10, 11
    };
}
```

If you have done [page 4 of Chapter 38](GroundMaterialsWithoutRows.md), keep its two lines, below the one for
`showReads`.

What stays of `Record` begins like this:

```cpp
void Terrain::Record(VkCommandBuffer commandBuffer, const SceneRenderer& sceneRenderer, uint32_t frameIndex,
                     const TerrainSettings& settings, glm::vec2 ringCenter, bool skyOn) const
{
    const TerrainPreset& preset = TERRAIN_PRESETS[settings.preset];
    const TerrainDraw    draw   = DrawConstants(settings, ringCenter, skyOn);   // Chapter 39 section 9
```

`Terrain.h` includes the header with the struct, in a group of its own below the
`PillowFort/` includes, and hands out two more things. This takes the place of what you
wrote there in section 3:

```cpp
#include "Horizon/HorizonTypes.h"   // Chapter 39: TerrainDraw, which DrawConstants returns
```

```cpp
    // Chapter 39 section 3: the island set's layout, which every pipeline of the demo holds at set 1. Section
    // 9: and what a pass that reads the island needs: the set, and the push constants its shaders read
    // (TerrainHeight.glsl's `terrain`), as Record pushes them this frame.
    VkDescriptorSetLayout IslandSetLayout() const { return m_setLayout; }
    std::span<const VkDescriptorSetLayoutBinding> IslandSetBindings() const { return m_setBindings; }   // its bindings
    VkDescriptorSet       IslandSet() const { return m_set; }
    TerrainDraw           DrawConstants(const TerrainSettings& settings, glm::vec2 ringCenter, bool skyOn) const;
```

**The demo's side.** Two settings, after `overdraw`:

```cpp
    bool         understory      = true;    // section 9: the ferns, flowers and bushes
    float        reach           = 80.0f;   // section 9: metres
```

In `Record`, below `PrepareDraws`:

```cpp
    // Chapter 39 section 9: what the understory planted when this slot last ran.
    m_understory.ReadCounts(frame.frameIndex);
```

and the pass itself before the scene pass begins, below the timestamp 1:

```cpp
    // Chapter 39 section 9: the understory, planted for this frame outside the scene pass, on the ground as
    // the terrain draws it; not with the objects off (Chapter 37 section 9).
    const bool understory = m_understory.Ready() && m_plantSettings.understory && m_propSettings.drawObjects;
    if (understory)
    {
        if (auto result = m_understory.RecordCompute(commandBuffer, frame.frameIndex, m_cameraTransform.translation,
                                   scene::frustumFromViewProjection(frameData.viewProjection), m_plantSettings.reach,
                                   screenScale * m_propSettings.lodBias,
                                   m_terrain.DrawConstants(m_terrainSettings, m_ringCenter, frame.sky.mode != SkyMode::Off),
                                   m_terrain.IslandSet()); !result) { return result; }
    }
```

The group **Understory** at the end of the header becomes:

```cpp
    // Section 8: where the small plants may grow, painted by the terrain, and its key. Section 9: the
    // understory, its reach, and what it planted, at each level.
    ImGui::SeparatorText("Understory");
    ImGui::Checkbox("Understory", &m_plantSettings.understory);
    ImGui::SameLine();
    ImGui::Checkbox("Show understory", &m_terrainSettings.showUnderstory);
    ImGui::SetNextItemWidth(debug_panels::uiPixels(140.0f));
    debug_panels::sliderFloat("Reach (m)", &m_plantSettings.reach, 20.0f, UNDERSTORY_MAX_REACH, "%.0f");
    const UnderstoryCounts& counts = m_understory.Counts();
    if (m_understory.Ready() && counts.valid)
    {
        ImGui::Text("LOD0+LOD1  fern %u+%u  flower %u+%u", counts.planted[0][0], counts.planted[0][1],
                    counts.planted[1][0], counts.planted[1][1]);
        ImGui::Text("           bush %u+%u", counts.planted[2][0], counts.planted[2][1]);
    }
    if (m_terrainSettings.showUnderstory)
    {
        ImGui::TextUnformatted("Fern teal, flower yellow, bush brown");
    }
```

### Checkpoint 23: a number, and a full log

Build in Debug, and press **Stream**. For now every cell counts as a fern, so the first
number should be near 5,027. **Is it?** Pull **Reach** to 40 m. **What do you expect?**

Then look into the log.

<details>
<summary>What you find</summary>

About 5,033. (The places are thrown at random, so a few more or less fall into the circle.)
With half the reach it is a quarter: 1,256.

And the log is full of complaints:

- `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDispatch` and at `vkCmdCopyBuffer`. One command of
  this frame reads what the one before it has written.
- `SYNC-HAZARD-WRITE-AFTER-READ` at `vkQueueSubmit2`. This frame writes what the last one
  may still be reading.

</details>

The number is right, or it happens to be right on your graphics card. Nobody has told it in
which order to do these things. (If the number jumps, this is why.)

<a id="ch39-four-barriers"></a>

### Attempt CH39-four-barriers: who has to wait for whom?

Four calls of `memoryBarrier` are missing in `RecordCompute`. Each gets the stage and the
access *before*, and the stage and the access *after*.

- **(a)**, before the update. The frame before may still be drawing from these buffers and
  copying from them. (The draws come in section 10. Wait for them already.)
- **(c)**, between the update and the dispatch.
- **(e)**, between the dispatch and the copy. Three readers wait for what the pass has
  written, and the copy is only one of them.
- The last one, after the copy. Who reads next?

Two things that you cannot guess: `vkCmdUpdateBuffer` belongs to Vulkan's *clear* commands,
so its stage is `VK_PIPELINE_STAGE_2_CLEAR_BIT`, and its access a transfer write. And a
vertex buffer is read before any shader runs, at
`VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT`.

**Acceptance:** Checkpoint 24.

**Transfer:** you leave the vertex input out of (e). The log stays quiet. Is the program right?

<details>
<summary>Hint 1: three questions</summary>

Who used the buffer last? Who uses it next? And what has the first one written that the
second one must see? (Chapter 4, section 5)

</details>

<details>
<summary>Hint 2: (a) is of another kind</summary>

There the first ones have only read. So there is nothing that anybody would have to see. It
is enough to wait, with `VK_ACCESS_2_NONE` on both sides.

</details>

<details>
<summary>Hint 3: the three readers of (e)</summary>

The indirect draw reads the commands, at `VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT`. The vertex
input reads the instances. The copy reads the commands.

</details>

<details>
<summary>Worked solution: the four barriers</summary>

```cpp
    // (a) Last frame's draws read the commands and the instances, and its copy read the commands: done with
    //     them before this frame's update and generate pass write them. A write after reads: an execution
    //     dependency, no memory to make visible.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT | VK_PIPELINE_STAGE_2_COPY_BIT,
                  VK_ACCESS_2_NONE,
                  VK_PIPELINE_STAGE_2_CLEAR_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE);
```

```cpp
    // (c) What the update wrote, before the generate pass's atomics read and write it.
    memoryBarrier(commandBuffer, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
```

```cpp
    // (e) What the pass wrote, before the three that read it: section 10's indirect draws read the commands,
    //     its vertex input reads the instances, before any shader runs, and the copy reads the commands.
    memoryBarrier(commandBuffer, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT | VK_PIPELINE_STAGE_2_COPY_BIT,
                  VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_2_TRANSFER_READ_BIT);
```

```cpp
    memoryBarrier(commandBuffer, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
```

**The transfer.** No. The draw might read instances that are not written yet. The validation
layer does not follow what vertex input reads in an indirect draw, so it has nothing to say.
A quiet log proves only what the layer looks at. The rest you have to think through.

</details>

### Checkpoint 24: a quiet log

Build, and press **Stream**. The number is the same, and the log is quiet. Take (c) out
again for one run: ten messages, and each names `vkCmdDispatch` and the update before it.

### What grows there

Now the rule moves from the terrain's shader to where it belongs. Take the block for now out
of `Terrain.frag.glsl`. In `UnderstoryGenerate.comp.glsl` the cell and the first two numbers
are there. The other four follow right below `xz`:

```glsl
    float angle = 6.2831853 * randomFloat(state);
    float size  = 0.8 + 0.4 * randomFloat(state);
    float roll  = randomFloat(state);   // which kind, if any
    float line  = randomFloat(state);   // where this plant's LOD line falls
```

**Then write what comes below the test of the reach,** in place of the line for now:

- Toward the end of the reach the plants shrink: over the last `params.fade` metres to
  nothing. Below a size of 0.01 there is no plant.
- The weights, the chances and the kind, as in your dots. If the kind is 3, nothing grows.
- Nothing grows inside a clearing. `params.clearings` has eight: `xy` is the middle, `z` the radius.
- Nothing grows at the foot of a tree. `treeInCell` tells you whether the 16 m cell around
  `xz` has one, and where, and how large. Keep a distance of 1.5 m times its scale.
- For now, count one more for every part of that kind at LOD0: `params.kinds[kind].z` is its
  first command, `.w` the number of its parts.

<details>
<summary>The lines</summary>

```glsl
    size *= 1.0 - smoothstep(params.camera.w - params.fade, params.camera.w, across);
    if (size < 0.01)
    {
        return;
    }

    // Section 8: which kind grows here, if any. Chapter 38's groundWeights reads the map with texture(), which
    // in a compute shader reads level 0: there are no neighbouring pixels to choose another by. The roll is
    // a kind by where it falls: under the fern's chance a fern (0), under the fern's and the flower's a flower
    // (1), under all three a bush (2); above them, nothing.
    float w[6];
    groundWeights(groundMap, groundMapUv(xz, terrain.heightmap.x), w);
    vec3 chance = understoryChance(w, forestDensity(heightmap, terrain.heightmap, xz),
                                   groundSlope(heightmap, terrain.heightmap, xz), xz);
    uint kind = roll < chance.x ? 0u : roll < chance.x + chance.y ? 1u : roll < chance.x + chance.y + chance.z ? 2u : 3u;
    if (kind == 3u)
    {
        return;
    }

    // Not in a clearing, a village or round a landmark, nor at the foot of a tree.
    for (int i = 0; i < 8; ++i)
    {
        if (distance(xz, params.clearings[i].xy) < params.clearings[i].z)
        {
            return;
        }
    }
    vec2  treePosition;
    float treeTurn;
    float treeScale;
    uint  treeKind;
    if (treeInCell(heightmap, terrain.heightmap, ivec2(floor(xz / TREE_CELL)), treePosition, treeTurn, treeScale, treeKind)
        && distance(xz, treePosition) < 1.5 * treeScale)
    {
        return;
    }

    // For now: every plant counts, wherever it stands, at its finest level.
    uint first = uint(params.kinds[kind].z);
    for (uint part = 0u; part < uint(params.kinds[kind].w); ++part)
    {
        atomicAdd(draws.commands[first + part].instanceCount, 1u);
    }
```

`texture()` in a compute shader reads mip level 0, because there are no neighbouring pixels
to compare with. For the map that is what you want.

</details>

### Checkpoint 25: three numbers

**Predict** for **Stream**: more ferns or more flowers? Any bushes? And what will the
numbers do when you turn around?

Build, press **Stream**, with **Reach** at 80 m.

<details>
<summary>Check your prediction</summary>

`fern 967+0  flower 628+0`, `bush 0+0`. There is no scree here, and no forest that could
end. (One more or less: your graphics card may round in another way at an edge.)

When you turn, nothing changes. The pass does not know yet where you look.

</details>

**Shore** has nothing at all, and **Forest floor** has 1,454 ferns and nothing else.

### Into view, near or far, and into a slot

Most of these plants stand behind you or beside you. And of the others many are so far away
that LOD1 is enough.

The last part of `main` takes the place of the count for now. First where the plant stands:
on the ground as the rings draw it, sunk in by 5 cm. If its ball is outside of the view, it
is not needed. `inView` goes above `main`:

```glsl
// How far below the ground a plant's origin is sunk, so that it does not stand on a slope's high side only.
const float SINK = 0.05;   // metres

// Section 9: a LOD line jittered by each plant's own number, by this share either way.
const float LINE_JITTER = 0.1;

bool inView(vec3 centre, float radius)
{
    for (int i = 0; i < 6; ++i)
    {
        if (dot(params.frustumPlanes[i].xyz, centre) + params.frustumPlanes[i].w < -radius)
        {
            return false;
        }
    }
    return true;
}
```

```glsl
    // On the ground as the rings draw it this frame (Chapter 37 section 4), and in view (Chapter 26 section 3).
    vec4  kindShape = params.kinds[kind];
    float radius    = kindShape.x * size;
    vec3  base      = vec3(xz.x, terrainHeight(xz) - SINK, xz.y);
    vec3  centre    = base + vec3(0.0, kindShape.y * size, 0.0);
    if (!inView(centre, radius))
    {
        return;
    }

    // LOD0 while the plant's sphere is lodPixels wide on screen or more, each plant's line moved by up to
    // LINE_JITTER of it: with no memory of last frame's level, a plant cannot keep it, so the lines are spread
    // instead.
    float pixels = radius * params.screenScale / max(distance(centre, params.camera.xyz), 0.001);
    uint  level  = pixels >= params.lodPixels * (1.0 + LINE_JITTER * (2.0 * line - 1.0)) ? 0u : 1u;
```

A plant is LOD0 as long as its ball is 60 pixels wide or more.

**Work it out:** in a window of 720 lines a ball with a radius of *r* metres is 1,247 · *r*
/ *d* pixels wide at the distance *d*. A fern's radius is 1.96 m, and a flower's 0.28 m. How
far does LOD0 reach for each?

<details>
<summary>Check your answer</summary>

1,247 · 1.96 / 60 = 41 m for a fern, and 6 m for a flower.

</details>

This pass remembers nothing from the frame before, so it cannot hold on to a level as
Chapter 37's trees do. Instead every plant has its own line, up to 10 % nearer or farther,
by its last random number. So the change is not one clear ring around you, but a ragged
band.

<a id="ch39-one-slot-each"></a>

### Attempt CH39-one-slot-each: a place for every plant

Hundreds of invocations have found a plant at the same time. Each has to put it somewhere,
and no two in the same place. Write the end of `main`. You have `kind`, `level`, `base`,
`size`, `angle` and `kindShape`.

- The commands of this kind at this level begin at `kindShape.z`, plus `kindShape.w` for level 1.
- `atomicAdd` on the first of them gives this plant its **slot**, and counts it. If the kind
  has a second part, its command counts it as well.
- The group in the instance buffer is `2 * kind + level`, and each has `params.capacity` places.
- An instance is `PlantInstance(vec4 place, vec4 turn)`: where it stands, with its size, and
  the cosine and sine of its turn.

**Acceptance:** Checkpoint 26.

**Transfer:** a flower has two commands, so you could take two slots as well: one for the
stem, and what the second `atomicAdd` returns for the head. What could happen?

<details>
<summary>Hint 1: what <code>atomicAdd</code> gives back</summary>

The number from *before* it has added. The first plant gets 0.

</details>

<details>
<summary>Hint 2: why nobody gets the same</summary>

The card does the additions one after the other, however many ask for them. So all answers
are different.

</details>

<details>
<summary>Hint 3: the place in the buffer</summary>

`region * params.capacity + slot`.

</details>

<details>
<summary>Worked solution: the end of <code>main</code></summary>

```glsl
    // Appended: one more instance of every part of this kind at this level, all reading the same slot.
    uint first = uint(kindShape.z) + level * uint(kindShape.w);
    uint slot  = atomicAdd(draws.commands[first].instanceCount, 1u);
    for (uint part = 1u; part < uint(kindShape.w); ++part)
    {
        atomicAdd(draws.commands[first + part].instanceCount, 1u);
    }
    uint region = 2u * kind + level;
    plants[region * params.capacity + slot] = PlantInstance(vec4(base, size), vec4(cos(angle), sin(angle), 0.0, 0.0));
```

**The transfer.** Between your two additions another flower can come in. Then you have the
slots 0 and 1, and it has 1 and 0. Both write into both places. If it is the last one in
both, it stands there twice, and your flower is gone. So a slot is taken once, and all parts
are drawn from it.

</details>

### Checkpoint 26: six numbers

**Predict** for **Stream** at 80 m: the sum of near and far ferns was 967. The view is about
a quarter of the circle. What do you expect, and are most of the flowers near or far?

<details>
<summary>Check your prediction</summary>

`fern 105+275  flower 1+62`, `bush 0+0`, in a window of 1280 x 720. 380 ferns are more than
a quarter, so there is more soil in front of you than behind you. And a flower is LOD0 only
within 6 m, so nearly all of them are far ones.

</details>

Turn around: now the numbers change. On the ground nothing is new.

<details>
<summary>The numbers at other views</summary>

Near and far together, with a reach of 40 m and of 80 m, in a window of 1280 x 720:

| View | Ferns | Flowers | Bushes |
| --- | --- | --- | --- |
| Stream | 91, 380 | 34, 63 | 0, 0 |
| Meadow | 0, 0 | 0, 17 | 0, 6 |
| Cliff | 0, 0 | 0, 0 | 15, 15 |
| Shore | 0, 0 | 0, 0 | 0, 0 |
| Village | 39, 315 | 0, 53 | 0, 0 |
| Wood | 0, 128 | 23, 170 | 16, 227 |
| Edge | 0, 0 | 57, 260 | 1, 13 |
| Forest floor | 104, 367 | 0, 0 | 0, 0 |

</details>

---

## 10. Drawn from the counts

The plants lie in the instance buffer, and the commands know how many they are. Nobody on
the CPU has to know it.

The trees' vertex shader reads its instance out of a storage buffer. Here each plant comes
in as a **vertex attribute**, as Chapter 19, section 2 described it: a second vertex buffer,
from which a new entry is taken for every *instance*, and not for every vertex. So the leaf
pipelines' layout can stay as it is.

**Work it out:** an instance has the cosine *c* and the sine *s* of its turn about +Y. Where
does the point (1, 0, 0) go at a quarter turn? (You have worked that out in section 1.)
Write down the formula for any point (x, y, z).

<details>
<summary>Check your answer</summary>

To (0, 0, −1). x' = c · x + s · z, y' = y, and z' = −s · x + c · z.

</details>

**Write `Understory.vert.glsl`.** It gives out the same four things as `Leaf.vert.glsl`.
Locations 0 to 2 are the plant's own vertices. Location 3 is `place`, with the size in `w`,
and location 4 is `turn`, with the cosine in `x` and the sine in `y`. Does it need a normal
matrix?

<details>
<summary>The file</summary>

No. The normal turns with the plant, and one size for all directions does not change where
it points.

```glsl
// Shaders/Horizon/Understory.vert.glsl - Chapter 39 section 10: Leaf.vert.glsl for the understory, whose
// plants the GPU placed. Each comes as two instance-rate vertex attributes, not a model matrix: where it
// stands with its size, and the cosine and sine of its turn about +Y.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"   // set 0 binding 0: frame.viewProjection

layout(location = 0) in vec3 inPosition;   // binding 0: the plant's own vertices, as Leaf.vert reads them
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;
layout(location = 3) in vec4 place;        // binding 1, once per instance: PlantInstance::place
layout(location = 4) in vec4 turn;         // and PlantInstance::turn

layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec3 worldNormal;
layout(location = 2) out vec2 uv;
layout(location = 3) flat out vec2 plantBase;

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
    uv            = inUv;
    plantBase     = place.xz;
    gl_Position   = frame.viewProjection * vec4(worldPosition, 1.0);
}
```

</details>

### The second row

`CreateLeafPipelines` fills the second row of its table. Its comment:

```cpp
// Chapter 39 section 3: the pipelines that draw plants, in one table, [understory][mode]: a row with
// Leaf.vert.glsl, and section 10's with Understory.vert.glsl and the instances at binding 1; opaque, cut out
// (section 3), or counting layers (section 7). Their layout is Chapter 38's set plan: set 0 the frame's, set
// 1 the island's, which no leaf shader reads, and set 2 the run's material, the engine's own set for it.
// FlatDraw and then LeafDraw are pushed to the fragment shader.
```

Two bindings and five attributes, in place of `binding` and `attributes`:

```cpp
    // Binding 0: a plant's vertices, Chapter 11's Vertex with its uv now. Section 10: binding 1, a
    // PlantInstance per instance, not per vertex.
    const std::array<VkVertexInputBindingDescription, 2> bindings{ {
        { .binding = 0, .stride = sizeof(scene::Vertex), .inputRate = VK_VERTEX_INPUT_RATE_VERTEX },
        { .binding = 1, .stride = sizeof(PlantInstance), .inputRate = VK_VERTEX_INPUT_RATE_INSTANCE },
    } };
    const std::array<VkVertexInputAttributeDescription, 5> attributes{ {
        { .location = 0, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(scene::Vertex, position) },
        { .location = 1, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(scene::Vertex, normal) },
        { .location = 2, .binding = 0, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(scene::Vertex, uv) },
        { .location = 3, .binding = 1, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(PlantInstance, place) },
        { .location = 4, .binding = 1, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(PlantInstance, turn) },
    } };
```

the loop over the rows:

```cpp
    for (uint32_t understory = 0; understory < 2; ++understory)
```

and in the description, in place of its first four lines:

```cpp
                .vertexShader           = understory ? "Horizon/Understory.vert.spv" : "Horizon/Leaf.vert.spv",
                .fragmentShader         = "Horizon/Leaf.frag.spv",
                .vertexBindings         = { bindings.data(), understory ? 2u : 1u },
                .vertexAttributes       = { attributes.data(), understory ? 5u : 3u },
```

`BindLeafRun` has known the second row from the start. But small plants are seen from all
sides, so it turns off the culling for them. Above the line with `MaterialSet`:

```cpp
    if (understory)
    {
        vkCmdSetCullMode(commandBuffer, VK_CULL_MODE_NONE);   // every small plant is drawn from both sides
        vkCmdSetFrontFace(commandBuffer, VK_FRONT_FACE_COUNTER_CLOCKWISE);   // generated positive-scale instances
    }
```

### `Draw`

**Write `Understory::Draw`.** It binds the plants' vertices at binding 0 and the instances
at binding 1, and the index buffer. Then for each of the ten commands it calls `bindRun`
with the command's material, and draws one command with `vkCmdDrawIndexedIndirect`. In
`Understory.h`, below `RecordCompute`:

```cpp
    // Section 10. Inside the scene pass: every command, after `bindRun` binds its pipeline and its material.
    void Draw(VkCommandBuffer commandBuffer, const std::function<void(VkCommandBuffer, uint32_t)>& bindRun) const;
```

<details>
<summary><code>Draw</code></summary>

```cpp
// Section 10: the plant's vertices at binding 0, a vertex at a time; the instances at binding 1, an instance
// at a time; and each command drawn from the buffer the generate pass counted into.
void Understory::Draw(VkCommandBuffer commandBuffer, const std::function<void(VkCommandBuffer, uint32_t)>& bindRun) const
{
    const std::array<VkBuffer, 2>     buffers{ m_vertices.buffer, m_instances.buffer };
    const std::array<VkDeviceSize, 2> offsets{ 0, 0 };
    vkCmdBindVertexBuffers(commandBuffer, 0, 2, buffers.data(), offsets.data());
    vkCmdBindIndexBuffer(commandBuffer, m_indices.buffer, 0, VK_INDEX_TYPE_UINT32);
    for (uint32_t command = 0; command < UNDERSTORY_COMMANDS; ++command)
    {
        bindRun(commandBuffer, m_materials[command]);
        vkCmdDrawIndexedIndirect(commandBuffer, m_commands.buffer, command * sizeof(DrawIndexedIndirectCommand), 1,
                                 sizeof(DrawIndexedIndirectCommand));
    }
}
```

</details>

`Record` draws after the objects, below the timestamp 4. And your three rows for now have
done their work: take them out.

```cpp
    // Chapter 39 section 10: the understory, drawn from the counts, through the leaf pipelines' second row.
    if (understory)
    {
        m_understory.Draw(commandBuffer, [&](VkCommandBuffer cb, uint32_t material) {
            BindLeafRun(cb, frame.frameIndex, material, true, skyOn);
        });
    }
```

<a id="plants-understory-checkpoint"></a>

### Checkpoint 27: the understory

Run `GenerateProjects.bat`, build, and press **Stream**. Ferns stand along the soil, the
near ones broad and full, the far ones smaller. Flowers in three colours are strewn over the
grass. The numbers in the panel are the ones from before. (These plants throw no shadow. The
engine does not know them, and they are small.)

Then **Forest floor**: ferns all around you in the shade, and not one flower.

- Tick **Show understory**. Every plant stands where its colour is.
- Untick **Understory**. The plants go, and the numbers stand still.
- On a graphics card the slots are given out in another order in every frame. **Why do you
  not see that?**

<details>
<summary>Check your answer</summary>

Every slot is drawn, whoever has it. And the plants are solid and write their depth, so the
order of drawing does not matter. (Only where two leaves lie at exactly the same depth could
you see a change.)

</details>

### The floor of the wood

Press **Forest floor** again, and look at what the ferns stand on. **Would you find that in
a real wood?**

<details>
<summary>What is wrong</summary>

They stand on a lawn. Under closed crowns grass gets too little light.

</details>

**Work it out:** two numbers tell a pixel how much grass it has to give up. One says how
much forest stands here, and the other is one of the six weights. **Which ones are they?**
And where does the grass's share go, so that the six still make 1?

<details>
<summary>Check your answer</summary>

`forestDensity` and `w[GRASS]`. What the grass loses, the soil gets: in a closed wood you
find soil, with a tuft here and there.

</details>

**Write it:** three lines, right below `addSteepRock(w, N.y);`. Up to *f* = 0.3 the grass
gives up nothing, from 0.7 on `WOOD_SOIL` of itself, and smoothly in between, like the
ferns' shade. The number goes below `DETAIL_FAR`:

```glsl
// Chapter 39 section 10: how much of its grass the ground of a closed wood gives up to the soil. What is left shows where it
// stands highest (Chapter 38 section 8).
const float WOOD_SOIL = 0.7;
```

<details>
<summary>The three lines</summary>

```glsl
            // Chapter 39 section 10: under a closed wood the grass gets too little light, and most of it is soil.
            float soil = WOOD_SOIL * smoothstep(0.3, 0.7, forestDensity(heightmap, terrain.heightmap, worldPosition.xz)) * w[GRASS];
            w[GRASS] -= soil;
            w[SOIL]  += soil;
```

</details>

### Checkpoint 27, second part: the ground under the trees

**Predict:** will there be fewer ferns? And will a far wood change its colour, too?

Build, and look from **Forest floor** and from **Treeline**. Then press **Pines**, and fly
to two slopes without trees, a little left of the middle and more than 400 m away. **What is
odd about their edges, and where does it come from?**

<details>
<summary>Check your answers</summary>

![The Forest floor view: brown soil with a few green tufts among leaf-card oaks, with brown trunks close by on the left and crowns against a blue sky. Ferns stand all round the camera, the near ones large enough to show their leaflets, on ground dappled by the crowns' shadows. No flowers grow there.](images/39-forest-floor.jpg)

(This is the finished engine, with the grass of the later chapters off.)

No fern is gone: the pass that plants them reads the map for itself. (**Show understory**
paints with your weights, so its teal gets a little stronger.) The colour from afar is made
of the six weights, so a far wood is no longer green between its trees. Beyond 600 m you see
it bare. The trees there come with Chapter 40.

The edges run in steps of 8 m. `forestDensity` takes height and slope from the texel in
which the pixel lies, and from one texel to the next both jump. A tree does not mind: it
asks only once.

</details>

But a pixel has a height and a slope of its own, and they do not jump. So cut
`forestDensity` in two, in `ForestDensity.glsl`. The lower half becomes a function above it,
for whoever knows both:

```glsl
// How much of the ground at xz is forest, from 0 to 1, if it is `height` metres high and rises `slope` metres for every metre
// across: none on the beach or above the tree line, none on the steep, and in woods a few hundred metres across with clearings
// between them. Chapter 39 section 10: a function of its own, for a pixel that knows its own height and slope.
float forestShare(vec2 xz, float height, float slope)
{
    float altitude = smoothstep(4.0, 20.0, height) * (1.0 - smoothstep(600.0, 760.0, height));
    float gentle   = 1.0 - smoothstep(0.45, 0.8, slope);

    // Woods and clearings: two octaves of noise, the second turned 37 degrees so that the two lattices do
    // not line up, which would show as a grid.
    vec2  turned  = vec2(0.8 * xz.x - 0.6 * xz.y, 0.6 * xz.x + 0.8 * xz.y);
    float noise   = 0.6 * valueNoise(xz / 500.0) + 0.4 * valueNoise(turned / 190.0);
    float patches = smoothstep(0.38, 0.62, noise);
    return altitude * gentle * patches;
}
```

The upper half now calls it:

```glsl
// The same with the height and the slope of the map's nearest texels, so that the CPU's copy finds exactly the same number.
float forestDensity(sampler2D heights, vec4 map, vec2 xz)
{
    float texelSize = map.x / float(textureSize(heights, 0).x);
    ivec2 texel     = texelOf(xz, map.x, textureSize(heights, 0).x);
    float height    = texelHeight(heights, map, texel);
    float dx = (texelHeight(heights, map, texel + ivec2(2, 0)) - texelHeight(heights, map, texel - ivec2(2, 0))) / (4.0 * texelSize);
    float dz = (texelHeight(heights, map, texel + ivec2(0, 2)) - texelHeight(heights, map, texel - ivec2(0, 2))) / (4.0 * texelSize);
    float slope     = sqrt(dx * dx + dz * dz);   // metres up for every metre across
    return forestShare(xz, height, slope);
}
```

Your lines become these. The slope comes out of the normal, the way back from Chapter 38,
section 3: where that is (0.6, 0.8, 0), the ground rises 0.6 / 0.8 = 0.75 m for every metre.

```glsl
            // Chapter 39 section 10: under a closed wood the grass gets too little light, and most of it is soil.
            // With this pixel's own height and slope: forestDensity takes the map's nearest texels, and the soil would get corners.
            float slope = length(N.xz) / N.y;
            float soil  = WOOD_SOIL * smoothstep(0.3, 0.7, forestShare(worldPosition.xz, groundHeight, slope)) * w[GRASS];
            w[GRASS] -= soil;
            w[SOIL]  += soil;
```

Build, and fly there once more: the edges follow the hill. (From **Pines** one slope is
smaller now and the other gone, and both open when you come nearer. Far ground is drawn with
larger cells, and they smooth out a steep spot.) Then move `WOOD_SOIL` until you like your
wood.

[Foliage batches](FoliageBatches.md) asks what happens when a field gets larger plants, or more of them. It
is a lesson for later: read step 1 of [Renderer convergence](RendererConvergence.md#convergence-geometry) before it.

<details>
<summary><code>Understory.h</code>, as it stands now</summary>

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 39: the understory, bushes, ferns and flowers planted by the GPU every frame
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Horizon/Understory.h
#pragma once

#include "PillowFort/Demos/Horizon/Props.h"
#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/Scene/Bounds.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include "Horizon/HorizonTypes.h"      // TerrainDraw
#include "Horizon/UnderstoryTypes.h"   // UnderstoryParams, UnderstoryCommands

#include <glm/glm.hpp>
#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>
#include <functional>
#include <vector>

namespace pf::demos::horizon {

// Section 9: the farthest the understory ever reaches, and so the most cells it ever plants per side: a
// region of the instance buffer holds one plant per cell of that square, so it cannot overflow.
inline constexpr float    UNDERSTORY_MAX_REACH = 80.0f;   // metres
inline constexpr uint32_t UNDERSTORY_MAX_CELLS = 80;      // per side: 6,400 cells

// Section 9: a small plant whose sphere is at least this many pixels wide on screen is LOD0, else LOD1.
inline constexpr float UNDERSTORY_LOD_PIXELS = 60.0f;

// Section 9: the three kinds, in understoryChance's order (section 8), which is the kind numbers' too.
inline constexpr std::array<const char*, UNDERSTORY_KINDS> UNDERSTORY_PLANTS{ "Fern", "Flower", "Bush" };

// Section 9: what the last frame planted, read back two frames later (Chapter 20 section 9).
struct UnderstoryCounts
{
    std::array<std::array<uint32_t, 2>, UNDERSTORY_KINDS> planted{};   // by kind, then by level
    bool                                                  valid = false;
};

// The bushes, ferns and flowers within reach of the camera, placed from nothing every frame by a compute
// pass and drawn by indirect draws. A demo owns one: Initialize in Setup, after the props are registered and
// the terrain has its island set; RecordCompute before the scene pass, Draw inside it.
class Understory
{
public:
    Understory() = default;
    Understory(const Understory&) = delete;
    Understory& operator=(const Understory&) = delete;

    // Section 9: the three plants' LOD0 and LOD1 meshes, copied from the props' scene into buffers of its
    // own; the instances and the commands; the generate pass and its sets.
    InitializationResult Initialize(const vulkan_graphics::VulkanContext& context, VkPipelineCache pipelineCache,
                                    const Props& props, VkDescriptorSetLayout frameSetLayout,
                                    VkDescriptorSetLayout islandSetLayout);
    void Shutdown();   // the host has idled the device; safe after a partial Initialize
    bool Ready() const { return m_pipeline != VK_NULL_HANDLE; }

    // Section 9. In Record, after the fence wait: what this slot planted last time.
    void ReadCounts(uint32_t frameIndex);

    // Section 9. Outside the scene pass: this frame's plants, within `reach` metres of `camera` and in `view`,
    // on the island as `terrain` draws it.
    InitializationResult RecordCompute(VkCommandBuffer commandBuffer, uint32_t frameIndex, glm::vec3 camera, const scene::Frustum& view,
                       float reach, float screenScale, const TerrainDraw& terrain, VkDescriptorSet islandSet);

    // Section 10. Inside the scene pass: every command, after `bindRun` binds its pipeline and its material.
    void Draw(VkCommandBuffer commandBuffer, const std::function<void(VkCommandBuffer, uint32_t)>& bindRun) const;

    const UnderstoryCounts& Counts() const { return m_counts; }

private:
    InitializationResult CopyMeshes(const Props& props);                        // section 9
    InitializationResult CreateBuffers();                                       // section 9
    InitializationResult CreatePass(VkDescriptorSetLayout frameSetLayout,
                                    VkDescriptorSetLayout islandSetLayout);     // section 9

    vulkan_graphics::VulkanContext m_context;                          // copies of borrowed handles
    VkPipelineCache                m_pipelineCache = VK_NULL_HANDLE;   // borrowed

    // The plants' vertices and indices, and what the draws start from: every instance count 0.
    std::vector<scene::Vertex>                m_vertexData;
    std::vector<uint32_t>                     m_indexData;
    UnderstoryCommands                        m_template{};
    std::array<uint32_t, UNDERSTORY_COMMANDS> m_materials{};   // each command's material
    std::array<glm::vec4, UNDERSTORY_KINDS>   m_kinds{};       // UnderstoryParams::kinds

    // The buffers: the plants' vertices and indices, the six regions of instances and the commands, and per
    // frame in flight the parameters, the readback of the commands, and whether the readback holds a copy.
    vulkan_graphics::AllocatedBuffer m_vertices;
    vulkan_graphics::AllocatedBuffer m_indices;
    vulkan_graphics::AllocatedBuffer m_instances;   // 6 regions
    vulkan_graphics::AllocatedBuffer m_commands;
    std::array<vulkan_graphics::AllocatedBuffer, vulkan_graphics::FRAMES_IN_FLIGHT> m_params;
    std::array<vulkan_graphics::AllocatedBuffer, vulkan_graphics::FRAMES_IN_FLIGHT> m_readback;
    std::array<bool, vulkan_graphics::FRAMES_IN_FLIGHT>                             m_pending{};
    UnderstoryCounts                                                                m_counts;

    // The generate pass: its set layout, the pool its sets come from, a set per frame in flight, its pipeline
    // layout and its pipeline.
    VkDescriptorSetLayout                                          m_setLayout = VK_NULL_HANDLE;
    VkDescriptorPool                                               m_pool      = VK_NULL_HANDLE;
    std::array<VkDescriptorSet, vulkan_graphics::FRAMES_IN_FLIGHT> m_sets{};
    VkPipelineLayout                                               m_layout    = VK_NULL_HANDLE;
    VkPipeline                                                     m_pipeline  = VK_NULL_HANDLE;
};

} // namespace pf::demos::horizon
```

</details>

---

Next in this chapter: [Part 4 — The bill](PlantsWhatTheyCost.md).
