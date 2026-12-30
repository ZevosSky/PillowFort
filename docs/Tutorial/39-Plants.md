# 39 — Plants

**Chapter 39's pages:** **1. Part 1 — Trees from a script** · [2. Part 2 — Leaves at a
distance](PlantsLeavesAtADistance.md) · [3. Part 3 — The understory](PlantsUnderstory.md) · [4. Part 4 — The bill](PlantsWhatTheyCost.md).

**Goal:** trees made of leaves, and a ground on which something grows. Five plants have been
grown by a small script and written as USD files. You load them, cut their leaves out of a
picture, and see to it that the leaves do not vanish with the distance. Then a compute
shader plants ferns, flowers and bushes around you, all of them anew in every frame.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, in section 1 | Five more files for the props | Trees full of squares |
| 2, in section 1 | A switch | The old trees, in the same places |
| 3, in section 3 | Every material together with its picture | Squares in another colour, and something new on the ground |
| 4, in section 3 | A second pipeline | A picture on every square |
| 5, in section 3 | The cut | Leaves |
| 6, in section 3 | Light | Something that is wrong, and then crowns |
| 7, in section 3 | A tint for each plant | No two trees alike |
| 8, in section 3 | A count of the samplers | A message, if you ask for it |
| 9, end of section 3 | One level for all trees | Each level by itself |
| 10, in section 4 | Another shadow for the far trees | The ground of a far wood |
| [11, end of section 4](#plants-trees-checkpoint) | A count of triangles | What that saves |

Checkpoints 12 to 16 are on [page 2](PlantsLeavesAtADistance.md), 17 to 27 on [page 3](PlantsUnderstory.md), and the last one is on [page 4](PlantsWhatTheyCost.md).

**ROADMAP:** step 21+ — the `Horizon` demo grows.

**Module:** `pf::demos::horizon`. `Props`, `Terrain` and `HorizonDemo` grow, `Understory` is
a new class, and `Shaders/Horizon/` gets six new files. In the engine only `SceneRenderer`
changes: it hands out what it has.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter) lists what is taught here: an arrow turned about an axis
(section 1); the normal of a crown, and fewer cards for the same crown (section 2); a card
against a texel of the shadow map (section 4); a share, and the scale that brings it back
(section 6); a number read through the sRGB curve (section 7); chances out of weights, and a
slope (section 8); the cells that a circle holds (section 9); a turn about +Y (section 10).

**Prerequisites:** Chapters 37 and 38, built and running. Page 1 needs these from them and
from earlier chapters. Each of the other pages begins with a list of its own.

- Chapter 37: the props' scene, `RegisterProps`, `FlatDraw` and `lightAt` ([section 2](37-Objects-At-A-Distance.md#2-a-scene-of-the-demos-own)),
  the buttons for places ([section 3](37-Objects-At-A-Distance.md#3-villages-and-landmarks)), levels by size on the screen ([section 5](ObjectsLevelsAndTrees.md#5-height-on-screen)),
  one tree for each cell of 16 m ([section 6](ObjectsLevelsAndTrees.md#6-where-the-forest-grows)), the pool of near trees ([section 7](ObjectsLevelsAndTrees.md#7-a-pool-of-near-trees)),
  and what casts shadows ([section 8](ObjectsShadowsAndTimers.md#8-shadows-near-the-camera)).
- [Chapter 38, section 2](38-Ground-Materials.md#2-the-map-on-the-gpu-and-the-islands-set): set 0 is the frame, set 1 the island.
- [Chapter 35, section 6](35-Seeing-Far.md#6-reversed-depth-in-the-frame): depth is turned round, and every pipeline compares with `GREATER`.
- Chapter 15, sections [5](15-Materials-And-Textures.md#5-textures-on-the-gpu) (mip levels), [7](15-Materials-And-Textures.md#7-set-1-one-descriptor-set-per-material) (a descriptor set for each material) and
  [11](MaterialsShadingAndTangents.md#11-the-mesh-shaders-rewritten) (specialization constants, and the opacity of a material).
- Chapter 17, sections [4](17-Shadows.md#4-a-pipeline-that-only-writes-depth) (shadows with holes) and [11](17-Shadows.md#11-cascaded-shadow-maps) (cascades).
- [Chapter 10, section 8](10-Cameras-And-Depth.md#8-the-cube-field): the cross product.

Section 3 adds files, so rerun `GenerateProjects.bat` there. The later pages say it where they do.

<details>
<summary>What a frame does at the end of the chapter, and which file holds what</summary>

```text
 the pool's trees: the new ones, or Chapter 37's                 section 1
 every tree's level, by its size                                 Chapter 37
    or by hand                                                   section 3
 the casters: far trees as their stand-ins                       section 4
 the shadows                                                     Chapter 37
 the compute pass that plants the understory                     section 9
 the sky, the depth clear, the terrain                           Chapters 35 to 38
 the objects: props through one pipeline, plants through others  section 3
 the understory                                                  section 10
```

| File | What comes into it | Section |
| --- | --- | --- |
| `Assets/Scenes/Horizon/Plants/` | five plants and their pictures; they are there already | 1, 2 |
| `Demos/Horizon/Props` | loading the plants, one level for all, other levels for shadows | 1, 3, 4 |
| `Demos/Horizon/HorizonDemo` | the **Plants** header, the leaf pipelines, the walls of leaves | 1–11 |
| `VulkanGraphics/SceneRenderer`, `Demos/Horizon/Terrain` | what they hand out to those pipelines | 3, 9 |
| `Shaders/Horizon/Leaf.vert.glsl`, `Leaf.frag.glsl` | every plant's colour | 3, 5–8 |
| `Shaders/Horizon/Understory.glsl` | where the small plants grow | 8 |
| `Shaders/Horizon/Terrain.frag.glsl`, `ForestDensity.glsl` | the same in false colours; and what the ground of a wood is made of | 8, 10 |
| `Demos/Horizon/Understory`, `Shaders/Horizon/UnderstoryTypes.h`, `UnderstoryGenerate.comp.glsl`, `Understory.vert.glsl` | the small plants themselves | 9, 10 |

</details>

---

<a id="plants-trees"></a>

# Part 1 — Trees from a script (sections 1–4)

> **For every run in this chapter:** the sky is on (**Sun sky**, Chapter 35, section 7),
> unless the text says otherwise. The new **Plants** header is the last one in the panel,
> below **Camera**. In a window of 1280 x 720 you have to scroll the panel to get there.

## 1. A tree is branches on branches

Chapter 37's trees are cones and balls. From 150 m away that is enough. Walk into the wood,
and you see what they are.

A real tree is a trunk that carries branches. They carry smaller branches, and so on, down
to the twigs with the leaves. A script has grown five plants in this way: an oak, a pine, a
bush, a fern and a flower. They lie in `Assets/Scenes/Horizon/Plants/`, and each has three
levels of detail, as Chapter 37's props have. So load them first. How they grew comes after
that, when they stand in front of you.

### Five more files

`Props` has loaded seven files so far. Five more go into the same scene. In `Props.h`, below
`PropSettings`:

```cpp
// Chapter 39 section 1: the plants make_horizon_plants.py writes, in Assets/Scenes/Horizon/Plants/.
inline constexpr std::array<const char*, 5> PLANT_FILES{
    "OakTree.usda", "PineTree.usda", "Bush.usda", "Fern.usda", "Flower.usda",
};
```

Three functions, after `Counts`:

```cpp
    // Chapter 39 section 1: the five plants, after Load, into the same scene. A missing file is reported:
    // the pool keeps Chapter 37's trees, and there is no understory.
    InitializationResult LoadPlants(const std::filesystem::path& folder);
    bool                 PlantsLoaded() const { return m_firstPlant < m_assets.size(); }

    // Chapter 39 section 1: which trees the pool plants: the plants' leaf-card trees, or Chapter 37's. A
    // change plants every slot again, in the same cells.
    void SetLeafCards(bool leafCards);
```

And two numbers at the end of the class, after `m_treeAssets`:

```cpp
    size_t                  m_firstPlant         = SIZE_MAX;   // Chapter 39 section 1: the plants' first asset,
    uint32_t                m_firstPlantMaterial = 0;          // and first material: every one after is a plant's
```

These two numbers are all that tells a plant from a prop. The plants are loaded last. So
every asset from `m_firstPlant` on is a plant, and every material from
`m_firstPlantMaterial` on belongs to one.

<a id="ch39-five-plants"></a>

### Attempt CH39-five-plants: load them, or forget them again

Write `Props::LoadPlants`, at the end of `Props.cpp`.

- It loads each file of `PLANT_FILES` out of `folder`, with Chapter 37's `LoadAsset`.
- When all five are in, it sets the two numbers and calls `SetLeafCards(true)`. That is the
  function that you write after this one.
- If a file is missing, it returns a failure with the text
  `"{} is missing, or has no LOD0 to LOD2."`. Then there must be no plant at all. But the
  houses and the old trees have to stay. (`Load` threw everything away in such a case.)

**Acceptance:** Checkpoint 1. And rename `Fern.usda` for one run, in the `Assets` folder
beside the program: the log says `No plants: Fern.usda is missing ...`, and the wood is the
one of Chapter 37.

**Transfer:** the third file is missing. What of the first two is still in the scene then,
and does anybody draw it?

<details>
<summary>Hint 1: before the first file</summary>

Which two numbers can you only know as long as no plant is loaded?

</details>

<details>
<summary>Hint 2: how to forget</summary>

A plant is an entry of `m_assets`. `m_assets.resize(n)` throws away every entry behind the first n.

</details>

<details>
<summary>Hint 3: when to set the numbers</summary>

`PlantsLoaded` compares `m_firstPlant` with the number of assets, and it starts at the
largest number there is. So as long as you have not set it, there are no plants. Set it when
nothing can go wrong any more.

</details>

<details>
<summary>Worked solution: <code>Props::LoadPlants</code></summary>

```cpp
// Chapter 39 section 1: the five plants, appended to the scene as Load appended Chapter 37's assets, each a
// hidden prototype with three levels. A plant's materials and meshes come after every prop's, so a material
// at or past the first plant's is a plant's. If one is missing, the plants are forgotten again and the pool
// keeps Chapter 37's trees; their meshes stay in the scene, unused.
InitializationResult Props::LoadPlants(const std::filesystem::path& folder)
{
    const size_t   firstAsset    = m_assets.size();
    const uint32_t firstMaterial = static_cast<uint32_t>(m_scene.MaterialCount());
    for (const char* file : PLANT_FILES)
    {
        const uint32_t asset = LoadAsset(folder / file);
        if (asset == NO_ASSET)
        {
            m_assets.resize(firstAsset);
            return InitializationResult::failure(std::format("{} is missing, or has no LOD0 to LOD2.", file));
        }
    }
    m_firstPlant         = firstAsset;
    m_firstPlantMaterial = firstMaterial;
    SetLeafCards(true);
    return InitializationResult::success();
}
```

**The transfer.** Their nodes, meshes and materials. But the nodes are hidden prototypes,
and there is no asset any more that names them. So nobody draws them, and they cost a little
memory until the program ends.

</details>

### Which trees the pool plants

`SetLeafCards` decides between the new trees and the old ones. The pool of Chapter 37 takes
a tree's asset out of `m_treeAssets`, by the kind that `TreeInCell` gives: 0 is a broadleaf,
1 a pine.

**Work it out:** you put two other assets into `m_treeAssets` while the camera stands still.
Why does the wood stay as it was? What does every slot have to forget? And `PlantTrees`
begins with a line that returns at once: what does it compare, and what follows for you?

<details>
<summary>Check your answers</summary>

A slot is planted again only when another cell falls to it, and every slot still holds its
cell. So it has to forget that cell.

`PlantTrees` returns as long as the square of cells around the camera is the one of the last
frame, `m_firstTreeCell`. So that has to be forgotten as well. Without it nothing happens
until you walk into the next cell, up to 16 m away.

</details>

**Write `SetLeafCards`.** If `leafCards` is true and the plants are loaded, the two assets
are `OakTree` and `PineTree`, else `Broadleaf` and `Pine`. It will be called in every frame,
so it must do nothing when nothing has changed.

<details>
<summary><code>SetLeafCards</code></summary>

```cpp
// Chapter 39 section 1: the pool's trees by TreeInCell's kind, 0 broadleaf and 1 pine. Every slot forgets its
// cell, so the next PlantTrees plants all of them again, in the same cells with the same turn and size.
void Props::SetLeafCards(bool leafCards)
{
    const bool cards = leafCards && PlantsLoaded();
    const std::array<uint32_t, 2> assets = cards ? std::array{ FindAsset("OakTree"), FindAsset("PineTree") }
                                                 : std::array{ FindAsset("Broadleaf"), FindAsset("Pine") };
    if (assets == m_treeAssets || m_objects.empty())
    {
        m_treeAssets = assets;
        return;
    }
    m_treeAssets = assets;
    m_firstTreeCell = glm::ivec2(INT32_MIN);
    for (size_t slot = m_firstSlot; slot < m_objects.size(); ++slot)
    {
        m_objects[slot].cell = glm::ivec2(INT32_MIN);
    }
}
```

</details>

In `Setup` the plants come right after the props. The first four lines are there already:

```cpp
        if (auto result = m_props.Load(folder); !result)
        {
            Log::warning(std::format("No props: {}", result.message()).c_str());
        }
        // Chapter 39 section 1: the plants, after the props, into the same scene.
        else if (auto plants = m_props.LoadPlants(folder / "Plants"); !plants)
        {
            Log::warning(std::format("No plants: {} The pool keeps Chapter 37's trees, and there is no understory.",
                                     plants.message()).c_str());
        }
```

### Checkpoint 1: what hangs in the trees?

Build, open **Horizon**, and press **Wood**.

You see branches at last, brown and forking. But every crown is a heap of dark, blue-grey
squares, and its shadow is one solid blot. Far away stand smooth green balls on short
trunks.

Fly up to a crown. How do the squares sit on the branches? And why do they come in pairs?
Section 2 has the answer.

If you see the old trees, look for `No plants:` in the log.

### A switch

It should be easy to compare the new trees with the old. The settings of this chapter get a
struct of their own, above the class in `HorizonDemo.h`. Each section that has a switch adds
a line to it:

```cpp
// Chapter 39: what the Plants header changes. The demo keeps it, so it survives Teardown.
struct PlantSettings
{
    bool         leafCards       = true;    // section 1: off, Chapter 37's trees
};
```

The demo has one of them, after `m_propsMilliseconds`, and a function for the panel, after
`DrawGroundControls`:

```cpp
    // Chapter 39 section 1: the plants' settings.
    PlantSettings m_plantSettings;

    void                 DrawPlantControls();                                  // Chapter 39: section 1
```

`Record` hands the choice on, right before `m_props.Update(`:

```cpp
    m_props.SetLeafCards(m_plantSettings.leafCards);              // Chapter 39 section 1
```

`DrawPanel` draws the new header after the camera's, so nothing above it moves:

```cpp
        DrawCameraControls();    // Chapter 35 sections 1, 4
        DrawPlantControls();     // Chapter 39 section 1
```

and the header itself goes to the end of `HorizonDemo.cpp`. Every section adds its lines at
the end of this function:

```cpp
// Chapter 39: the plants' group, a header of its own after the camera's, closed at first, so that nothing
// above it moves. Inside it, a separator before each later group: the shadows (section 4), the leaves at a
// distance (Part 2) and the understory (Part 3).
void HorizonDemo::DrawPlantControls()
{
    if (!ImGui::CollapsingHeader("Plants"))
    {
        return;
    }
    // Section 1: what was loaded, PLANT_FILES' five or none, over two lines to keep the panel narrow; and the
    // trees the pool plants.
    if (m_props.PlantsLoaded())
    {
        ImGui::TextUnformatted("Plants: OakTree, PineTree, Bush,");
        ImGui::TextUnformatted("        Fern, Flower");
    }
    else
    {
        ImGui::TextUnformatted("Plants: none; Chapter 37's trees");
    }
    ImGui::Checkbox("Leaf-card trees", &m_plantSettings.leafCards);
}
```

### Checkpoint 2: the same places

Open **Plants** and untick **Leaf-card trees**. The cones and balls are back, each at the
place of one of the new trees. Tick it again.

If the trees change only after you have walked a few metres, the slots have forgotten their
cells, but the pool still knows its square.

### How such a tree grows

The script is `Assets/Scenes/make_horizon_plants.py`. It is plain Python, and you do not
have to run it: what it writes is there already. It follows EZ-Tree, a generator of trees by
Daniel Greenheck (MIT licence).

Call how far a branch is from the trunk its **order**. The trunk has order 0, the limbs have
order 1, their branches order 2. A handful of numbers for each order makes an oak an oak.
What makes this oak different from the next one is a single number, the seed of the random
numbers.

A branch grows in short, straight sections. It has a direction. But it also has to know what
lies *across* that direction, because a ring of points is drawn around it, and because its
children leave to the side. So it carries a **frame**: three arrows at right angles to each
other, all 1 long. `axis` points along the branch, `side` and `front` across it. When the
branch bends, all three are turned together.

To turn an arrow **v** by an angle θ about an axis **k** of length 1, there is a formula of
Olinde Rodrigues:

$$
\mathbf{v}' = \mathbf{v}\cos\theta + (\mathbf{k}\times\mathbf{v})\sin\theta + \mathbf{k}\thinspace(\mathbf{k}\cdot\mathbf{v})(1-\cos\theta)
$$

It is the rotation that Chapter 10 wrote as a matrix. Here it is written with arrows,
because the axis is another one at every step.

**Work it out:** turn (1, 0, 0) by 90° about +Y.

<details>
<summary>Check your answer</summary>

The cosine is 0 and the sine is 1. **k** · **v** is 0. So only the middle part is left: (0,
1, 0) × (1, 0, 0) = (0, 0, −1).

</details>

After each section the script turns the frame three times:

- **gnarl** is a small random turn to the side, stronger in a thin branch;
- **twist** is a fixed turn about the branch itself;
- **force** is a turn toward the light, up along +Y, by at most `force / r` radians. *r* is
  the radius of the branch at this place.

**Work it out:** the oak's force is 0.02. By how many degrees can a twig with a radius of
0.1 bend at each section? And the trunk, with 1.41?

<details>
<summary>Check your answer</summary>

0.02 / 0.1 = 0.2 radians, or 11.5°. The trunk: 0.8°. So the twigs reach for the light, and
the trunk stands. (These are the units of EZ-Tree. In the end the script scales the whole
tree to its height in metres.)

</details>

<details>
<summary>The function that does it: <code>grow</code></summary>

```python
def grow(plant, level, origin, frame, length, radius, rng, out, shape=None):
    """One branch, section by section, into out.branches; then the branches it carries, or its leaves. Its
    sections and segments are its level's, or `shape`'s: a tip carrying on takes its parent's."""
    p = plant["levels"][level]
    n, segments = shape or (p["sections"], p["segments"])
    sections = []
    for i in range(n + 1):
        r = radius * (1.0 - i / n) if plant["evergreen"] else radius * (1.0 - p["taper"] * i / n)
        sections.append((origin, frame, r))
        origin = add(origin, scale(frame.axis, length / n))
        g = p["gnarl"] * max(1.0, 1.0 / math.sqrt(max(r, 1e-4)))   # a thin branch wanders more
        frame = frame.turned(frame.side, rng.uniform(-g, g))
        frame = frame.turned(frame.front, rng.uniform(-g, g))
        frame = frame.turned(frame.axis, p["twist"])
        frame = frame.toward(UP, plant["force"] / max(r, 1e-4))   # toward the light, more where thin
    out.branches.append((level, sections, segments))
    tip, tip_frame, tip_radius = sections[-1]
    if level + 1 < len(plant["levels"]):
        children(plant, level + 1, sections, rng, out)
        if plant["tips"]:                                   # a broadleaf's branch carries on from its tip
            grow(plant, level + 1, tip, tip_frame, plant["levels"][level + 1]["length"], tip_radius, rng, out,
                 (n, segments))
    elif "leaves" in plant:
        leaves(plant, sections, rng, out)
        if plant["tips"]:
            out.leaves.append((tip, tip_frame, leaf_size(plant, rng)))
```

</details>

Where do the children sit? Along the branch, each gets a stretch of its own, and a random
place in that stretch. Around the branch, each is turned by about the same angle against the
one before it.

**Work it out:** what would a tree look like if that angle were 120°? What do you want of a
good angle?

<details>
<summary>Check your answer</summary>

The fourth child would stand exactly above the first, and the fifth above the second. The
tree would have three rows of branches, and empty space between them.

A good angle never comes back to a place where it has been. Plants use the **golden angle**,
π(3 − √5), or 137.5°. Each new child falls into one of the widest gaps that are left.

</details>

At last every branch becomes a tube: a ring of points around each section, and triangles
from ring to ring. The branches are grown only once. LOD0 and LOD1 are two nets of triangles
around the same branches, a fine one and a coarser one. LOD2 is something else: the smooth
ball that you have seen from afar.

<details>
<summary>If you have Python: a winter wood</summary>

This grows the plants without their leaves. In `Assets/Scenes/`:

```powershell
python make_horizon_plants.py --bare
```

It writes over the five files. Build, and press **Wood**. (Visual Studio may find nothing to
build, because only `.usda` files have changed. Chapter 13, section 6 has the remedy.) You
see bare limbs and twigs, brown, with thin, crossing shadows on the grass. Only the
balls far away are still green. They are fitted to the tips of the branches now.

To get the leaves back, run the script once more without `--bare`, or, from the root of the
repository, `git checkout -- Assets/Scenes/Horizon/Plants`. (After the script, git may show
the files as changed: another C library rounds a last digit in another way.)

</details>

---

## 2. Leaves are cards

Nobody models a leaf. What you saw as a square is a **card**: a flat quad that is made to
carry the picture of a sprig, a few leaves on a stem. The picture's alpha says where there
is leaf, and where there is nothing.

The middle of a card's base sits on the branch, and the card rises from there. A second one
goes through the same axis at a right angle. So from wherever you look, one of the two shows
you its face. The oak has 2,660 such pairs, on its thinnest branches.

**Work it out:** the oak's bark has 3,166 triangles. How many has the whole tree?

<details>
<summary>Check your answer</summary>

A pair is two quads, or 4 triangles. 2,660 · 4 = 10,640, and with the bark 13,806. That is
the finest level, LOD0.

</details>

Three things about a card are chosen with care.

**How wide it is.** The sprig does not fill its picture. In `oak.png`, 1,024 texels wide,
only the columns 177 to 845 hold any leaf.

**Work it out:** how much of a square card would be drawn for nothing? What can be done
about it, without one more triangle?

<details>
<summary>Check your answer</summary>

669 of the 1,024 columns are used, or 65 %. 35 % of the card would be empty.

The script makes the card as narrow as that, and lets its u run over the same columns. (For
the pine it saves 22 %.)

</details>

**Which way is up.** The stems are at the bottom of the pictures. USD counts from the bottom
of a picture to the top, the engine from the top to the bottom, and the importer turns the
one into the other (Chapter 14, section 12). So in the engine `uv.y` is 1 at the base of
every card, and 0 at its tip.

**Its normal.** Suppose every card were lit by its own normal. Then a crown would be a
thousand flat things, each bright or dark by how it happens to stand. So each corner of a
card gets the **normal of the crown** instead. It points away from the middle of all leaves.

**Work it out:** a leaf hangs 3 m beside the middle, toward +X, and 1 m above it. What is
its normal? And what will the whole crown look like in the sun?

<details>
<summary>Check your answer</summary>

(3, 1, 0) / √10 = (0.95, 0.32, 0). The crown is lit as a ball is: bright on one side, dark
on the other.

Keep in mind that this normal has nothing to do with the direction in which the card looks.
You will need that in section 3.

</details>

<details>
<summary>The function that makes a card: <code>card</code></summary>

```python
def card(mesh, material, point, frame, size, crossed, crop):
    """A leaf card: `size` metres tall, its base's middle on the branch, rising along the frame's axis, and as
    wide as the columns of the picture that hold any leaf, u0 to u1 of it (`crop`). Crossed: a second card
    through the same axis, at a right angle to the first."""
    u0, u1 = (0.0, 1.0) if NO_CROP or crop is None else crop
    for across in ([frame.side, frame.front] if crossed else [frame.side]):
        corners = []
        for u, t in ((u0, 0.0), (u1, 0.0), (u1, 1.0), (u0, 1.0)):
            p = add(add(point, scale(across, (u - 0.5) * size)), scale(frame.axis, t * size))
            corners.append(mesh.vertex(p, frame.front, (u, 1.0 - t if FLIP_V else t)))
        mesh.quad(material, *corners)
        mesh.bases += corners[:2]
    mesh.cards += 1
```

</details>

### Three levels

- **LOD0** has every section of every branch, and every card.
- **LOD1** has fewer sections, and of the oak's pairs of cards only one in four. Each of
  those is larger.
- **LOD2** of a tree has no card at all. It is a solid **stand-in**, a ball or two cones on
  a trunk, in the mean colour of the leaves. The bush has a ball without a trunk. (The fern
  and the flower have no stand-in. Their LOD2 is LOD1 again: nobody sees them from so far
  away.)

**Work it out:** one pair in four is left. By how much does the side of a card have to grow,
so that all together have the same area as before? The script takes only 1.6. Why could that
be right?

<details>
<summary>Check your answer</summary>

Four times the area is √4 = 2 times the side.

But in a crown the leaves hide each other. The few that are left hide less, so with the same
area the crown would look fuller than before. The 1.6 was found by trying, with the view
that you build in section 7.

</details>

### The colour from afar

From 150 m on a leaf is a few pixels, and what you see is a mean of many. Chapter 37 has a
colour for that: (0.07, 0.15, 0.03) for broadleaves. The leaves in `oak.png` are brighter.
Their mean is (0.127, 0.226, 0.044). So the file brings a **tint** along, by which the
picture is multiplied.

**Work it out:** which tint?

<details>
<summary>Check your answer</summary>

(0.07 / 0.127, 0.15 / 0.226, 0.03 / 0.044) = (0.551, 0.664, 0.682). The pine's is (0.339,
0.611, 1.290).

</details>

### What is in the files

A leaf material names one picture for two things: its rgb is the colour, and its alpha is
the opacity. The `opacityThreshold` is 0.5, and the tint is the picture's scale. There is no
colour beside the picture.

**Work it out:** then where did the blue-grey of the squares come from?

<details>
<summary>Check your answer</summary>

Chapter 37's pipeline knows only a colour, and never reads a picture. A USD material that
gives no colour has the default, a grey of 0.18. And the blue comes from the sky that lights
it.

</details>

Later chapters count on these five things. The code calls them the **plant-space contract**:

> 1. A plant stands at the origin, on the plane y = 0, and rises along +Y. A tree's trunk
>    reaches 1 m deeper, so that it can stand on a slope.
> 2. Its height is the top of LOD0. The crown of a tree or a bush is the stand-in of LOD2.
> 3. `uv.y` is 1 at the base of every card and every fern frond, and 0 at the tip.
> 4. The normals of leaves are normals of the crown, the same from both sides. Nothing that is
>    kept of a plant, in its file or in a picture of it, depends on the place from which you
>    see it. (Its light does, from [page 3 of Chapter 40](ForestsLeavesThatGlow.md) on.)
> 5. The parts come in the same order at every level: `<Plant>Bark` first, if there is one,
>    then `<Plant>Leaf`, `<Plant>Head` or `<Plant>Far`. The materials have these names.

<details>
<summary>Where the pictures come from</summary>

`oak.png`, `pine.png` and `ash.png` are EZ-Tree's, unchanged, from its folder
`src/app/public/textures/leaves/` at commit `dcf309bd86bd521083d9c70f01f2de45fdc7c457`. They
are on `start`, in `Assets/Scenes/Horizon/Plants/Textures/`, with EZ-Tree's licence beside
them as `LICENSE.txt`. The script draws the other four pictures itself: a fern's
frond, a flower's head, and the bark of the oak and of the pine.

You can also fetch them yourself. EZ-Tree keeps them in Git LFS, so the plain "raw" link
gives you a text file of 131 bytes that only names the picture. Take them from GitHub's host
for such files:

```text
https://media.githubusercontent.com/media/dgreenheck/ez-tree/dcf309bd86bd521083d9c70f01f2de45fdc7c457/src/app/public/textures/leaves/oak.png
```

and the same with `pine.png` and `ash.png`. They have 238,115, 303,684 and 181,423 bytes,
and these SHA-256 sums (`certutil -hashfile oak.png SHA256`):

```text
24451223cf396d22910a4932b8bb996a7274e63d81e24128c96a430ab67822b1  oak.png
88be36a2387554ac4b7c7d1549eae454a37ad896e8e33a7d6ae5956bd169ab08  pine.png
5ec987db3829a839856c32c79b18a33a78f209e911cad55c65abfb77f30e2d29  ash.png
```

</details>

<details>
<summary>What the script says when it runs</summary>

```text
OakTree: LOD0 13806 triangles, 2660 cards; LOD1 3938 triangles, 665 cards; LOD2 56 triangles, 0 cards; far colour (0.07, 0.15, 0.03)
PineTree: LOD0 12492 triangles, 2460 cards; LOD1 4852 triangles, 820 cards; LOD2 20 triangles, 0 cards; far colour (0.04, 0.11, 0.04)
Bush: LOD0 1674 triangles, 252 cards; LOD1 780 triangles, 126 cards; LOD2 24 triangles, 0 cards; far colour (0.1, 0.17, 0.04)
Fern: LOD0 90 triangles, 0 cards; LOD1 20 triangles, 0 cards; LOD2 20 triangles, 0 cards
Flower: LOD0 34 triangles, 2 cards; LOD1 10 triangles, 2 cards; LOD2 10 triangles, 2 cards
cards: base t = 0
```

A crossed pair counts as one card here. The last of these lines lists every t that was
written at the base of a card. Zero alone is right; a card that hangs upside down would add
a 1. After it the script prints a check sum for each file.

</details>

---
## 3. Cutting them out

Chapter 37's pipeline cannot draw a leaf. It gets no texture coordinate, reads no picture,
and throws nothing away. So the plants get pipelines of their own. But first the pictures
have to be on the graphics card.

### The engine gets the pictures

So far `RegisterProps` has told the engine nothing but the colour of each material
(`AddFlatMaterial`). The engine can take a whole one, with `AddMaterial`: with its
threshold, its tint and its pictures. All of it goes into the material's descriptor set
(Chapter 15): the numbers at binding 0, the picture of the colour at binding 1.

The demo remembers two things about each material. In `HorizonDemo.h`, after `m_plantSettings`:

```cpp
    // Chapter 39 section 3: by material, what the leaf pipelines need.
    struct LeafMaterial
    {
        bool plant  = false;   // drawn by the leaf pipelines
        bool cutout = false;   // its alpha is tested
    };
    std::vector<LeafMaterial>                m_leafMaterials;
```

and after `DrawPlantControls`:

```cpp
    void                 DescribeMaterial(uint32_t material, const scene::Material& source,
                                          bool plant);                         // Chapter 39: section 3
```

`Props.h` can say to whom a material belongs, after `SetLeafCards`:

```cpp
    // Chapter 39 section 3: whether a material is a plant's, which the leaf pipelines draw.
    bool IsPlantMaterial(uint32_t material) const { return PlantsLoaded() && material >= m_firstPlantMaterial; }
```

`DescribeMaterial` goes after `RegisterProps`, and writes down what the demo needs:

```cpp
// Chapter 39 section 3: what the demo keeps of a material it registered whole: the colour the flat pipeline
// pushes, which for a picture is its tint; how it is lit; and for the leaf pipelines, whether it is a
// plant's, and whether it is cut out.
void HorizonDemo::DescribeMaterial(uint32_t material, const scene::Material& source, bool plant)
{
    m_materialColors.resize(std::max<std::size_t>(m_materialColors.size(), material + 1));
    m_materialFlags.resize(m_materialColors.size());
    m_leafMaterials.resize(m_materialColors.size());
    const bool textured = source.baseColorTexture.image != scene::NO_TEXTURE;
    m_materialColors[material] = textured ? glm::vec4(glm::vec3(source.baseColorTexture.scale), 1.0f) : source.baseColor;
    m_materialFlags[material]  = FLAT_LIT;   // for now: a leaf is lit as a wall is
    LeafMaterial& leaf = m_leafMaterials[material];
    leaf.plant  = plant;
    leaf.cutout = source.opacityThreshold > 0.0f;
}
```

**Write the new `RegisterProps`.** The meshes stay as they are. After them come all pictures
of the scene, `world.TextureCount()` of them, in their order, with
`m_sceneRenderer.AddTexture`. Then every material as a whole, with `AddMaterial` in place of
`AddFlatMaterial`, and `DescribeMaterial` for each. Chapter 37 looks after each mesh and
each material whether its number has stayed the same. Keep that, and do it for the pictures,
too. **Why do the pictures have to come before the materials, and in their order?**

<details>
<summary>Check your answer, and the function</summary>

A material names its picture by a number, and that is its number in the scene. `AddMaterial`
looks it up among the pictures of the engine. So both have to count alike.

```cpp
// Chapter 37 section 2: the props' meshes and materials, in index order, as the USD viewer registers its scene
// (Chapter 14 section 9): a DrawItem from the props' scene then means the same mesh and material here.
// Chapter 39 section 3: the scene's pictures before its materials, so that a material's texture index is the
// renderer's; then every material whole, with its set, which the leaf pipelines bind.
InitializationResult HorizonDemo::RegisterProps()
{
    const scene::Scene& world = m_props.World();
    for (uint32_t mesh = 0; mesh < world.MeshCount(); ++mesh)
    {
        uint32_t uploaded = scene::NO_COMPONENT;
        if (auto result = m_sceneRenderer.AddMesh(world.GetMesh(mesh).data, uploaded); !result) { return result; }
        if (uploaded != mesh) { return InitializationResult::failure("Prop mesh registration changed its index."); }
    }
    for (uint32_t texture = 0; texture < world.TextureCount(); ++texture)
    {
        uint32_t uploaded = scene::NO_COMPONENT;
        if (auto result = m_sceneRenderer.AddTexture(world.GetTexture(texture), uploaded); !result) { return result; }
        if (uploaded != texture) { return InitializationResult::failure("Prop picture registration changed its index."); }
    }
    for (uint32_t material = 0; material < world.MaterialCount(); ++material)
    {
        const scene::Material& source = world.GetMaterial(material);
        uint32_t uploaded = scene::NO_COMPONENT;
        if (auto result = m_sceneRenderer.AddMaterial(source, uploaded); !result) { return result; }
        if (uploaded != material) { return InitializationResult::failure("Prop material registration changed its index."); }
        DescribeMaterial(uploaded, source, m_props.IsPlantMaterial(material));
    }
    return InitializationResult::success();
}
```

</details>

### Checkpoint 3: half a colour

**Predict** before you build: the pipeline is still the old one, and it paints
`m_materialColors`. What does `DescribeMaterial` put there for an oak leaf? What colour will
the squares have in the wood? And up in the mountains, where the pines grow?

<details>
<summary>Check your prediction</summary>

It puts the tint there: (0.551, 0.664, 0.682). So the squares are a pale blue-grey now. The
pines have (0.339, 0.611, 1.290), a bright blue. A tint is half a colour. The other half is
the picture.

</details>

Build, press **Wood**, and look at the ground below the near oaks. **What is new there? You
have not written a line for it. Who did it?**

<details>
<summary>Check your answer</summary>

The shadows have holes, as the shadows of leaves have. The shadows are the engine's. For a
material with an `opacityThreshold` it takes Chapter 17's second pipeline, which reads the
picture out of the material's set and throws away what is clear. Since a moment ago the
engine knows both, the threshold and the picture.

</details>

So the shadow knows already what the tree does not.

### A pipeline that reads a picture

> **Jump:** a material's set does not care about its number. The engine's own pipelines have
> it at number 1. In `Horizon`, number 1 is the island. But a set has no number of its own;
> the *pipeline layout* gives it one. So the leaf pipelines say: 0 the frame, 1 the island,
> 2 the material. And they bind the same set at 2. (No leaf shader reads the island. So
> number 1 stays unbound, and Vulkan does not mind.)

The layout needs two set layouts that others have made. In `SceneRenderer.h`, at the end of
the public part (if you have typed Chapter 31, they are there):

```cpp
    // Chapter 39: a demo's own pipeline can bind a material's set (Chapter 15 section 7) at a number of its own.
    VkDescriptorSetLayout MaterialSetLayout() const { return m_materialSetLayout; }
    VkDescriptorSet       MaterialSet(uint32_t material) const { return m_gpuMaterials[material].set; }
```

and in `Terrain.h`, after `Materials()`:

```cpp
    // Chapter 39 section 3: the island set's layout, which every pipeline of the demo holds at set 1.
    VkDescriptorSetLayout IslandSetLayout() const { return m_setLayout; }
```

In `HorizonDemo.h`, below the leaf materials:

```cpp
    // Chapter 39 section 3: the pipelines that draw plants, [understory][mode] (sections 3, 7, 10); and which
    // layout set 0 was last bound with.
    VkPipelineLayout                         m_leafLayout  = VK_NULL_HANDLE;
    std::array<std::array<VkPipeline, 4>, 2> m_leafPipelines{};
    VkPipelineLayout                         m_boundLayout = VK_NULL_HANDLE;
```

and two more functions, before `DescribeMaterial`:

```cpp
    InitializationResult CreateLeafPipelines();                                // Chapter 39: section 3
    void                 BindLeafRun(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t material,
                                     bool understory, bool skyOn);              // Chapter 39: section 3
```

The pipelines stand in a table. You fill two places of it now: one for what is solid, bark
and stand-ins, and one for what is cut out. Section 7 adds a third, and section 10 a second
row for the small plants. (The fourth column stays empty here. The finished engine fills it;
page 2 says with what, in section 6.)

**Work it out** before you read the function: which depth comparison does it need, and what
happens with the one that you know from other demos? What has to be in the vertex input that
`CreateFlatPipeline` did not have?

<details>
<summary>Check your answers</summary>

`GREATER`, as every pipeline in this demo, because depth is turned round. With `LESS` there
would be no plant at all, and no message either. And the texture coordinate.

</details>

`CreateLeafPipelines` goes right above `DrawPlantControls`. The shader has a constant
`CUTOUT`, and each of the two pipelines gets another value for it (Chapter 15, section 11):

```cpp
// Chapter 39 section 3: the pipelines that draw plants, in one table, [understory][mode]: a row with
// Leaf.vert.glsl, to which section 10 adds the understory's; opaque, or cut out, to which section 7 adds a
// mode. Their layout is Chapter 38's set plan: set 0 the frame's, set 1 the island's, which no leaf shader
// reads, and set 2 the run's material, the engine's own set for it.
InitializationResult HorizonDemo::CreateLeafPipelines()
{
    const std::array<VkDescriptorSetLayout, 3> setLayouts{ m_sceneRenderer.FrameSetLayout(), m_terrain.IslandSetLayout(),
                                                           m_sceneRenderer.MaterialSetLayout() };
    const VkPushConstantRange pushRange{ .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT, .offset = 0, .size = sizeof(FlatDraw) };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = static_cast<uint32_t>(setLayouts.size()),
        .pSetLayouts            = setLayouts.data(),
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    VkPipelineLayout createdLeafLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &layoutInfo, nullptr, &createdLeafLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the leaf pipelines.");
    }
    m_leafLayout = createdLeafLayout;

    // A plant's vertices: Chapter 11's Vertex, with its uv now.
    const VkVertexInputBindingDescription binding{
        .binding   = 0,
        .stride    = sizeof(scene::Vertex),
        .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
    };
    const std::array<VkVertexInputAttributeDescription, 3> attributes{ {
        { .location = 0, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(scene::Vertex, position) },
        { .location = 1, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(scene::Vertex, normal) },
        { .location = 2, .binding = 0, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(scene::Vertex, uv) },
    } };

    // Leaf.frag.glsl's constant CUTOUT (Chapter 15 section 11's way).
    struct Constants
    {
        VkBool32 cutout;
    };
    const std::array<VkSpecializationMapEntry, 1> entries{ {
        { .constantID = 0, .offset = offsetof(Constants, cutout), .size = sizeof(VkBool32) },
    } };
    const VkDynamicState dynamicStates[] = { VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE };
    const bool multisampled = m_context.formats.samples != VK_SAMPLE_COUNT_1_BIT;
    for (uint32_t understory = 0; understory < 1; ++understory)   // section 10 adds the second row
    {
        for (uint32_t mode = 0; mode < 2; ++mode)   // 0 opaque, 1 cut out; section 7 adds 2
        {
            const Constants            values{ mode == 1 ? VK_TRUE : VK_FALSE };
            const VkSpecializationInfo specialization{
                .mapEntryCount = static_cast<uint32_t>(entries.size()),
                .pMapEntries   = entries.data(),
                .dataSize      = sizeof(values),
                .pData         = &values,
            };
            const GraphicsPipelineDesc desc{
                .vertexShader           = "Horizon/Leaf.vert.spv",
                .fragmentShader         = "Horizon/Leaf.frag.spv",
                .vertexBindings         = { &binding, 1 },
                .vertexAttributes       = attributes,
                .colorFormats           = { &m_context.formats.color, 1 },
                .depthFormat            = m_context.formats.depth,
                .depthTest              = true,
                .depthWrite             = true,
                .depthCompare           = VK_COMPARE_OP_GREATER,   // Chapter 35 section 6: reversed, as every pipeline here
                .frontFace              = VK_FRONT_FACE_COUNTER_CLOCKWISE,
                .dynamicStates          = dynamicStates,
                .fragmentSpecialization = &specialization,
                .layout                 = m_leafLayout,
                .samples                = m_context.formats.samples,
                .alphaToCoverage        = mode == 1 && multisampled,   // Chapter 18 section 8's toCoverage
            };
            m_leafPipelines[understory][mode] = createGraphicsPipeline(m_context.vulkan.device, m_context.pipelineCache, desc);
            if (m_leafPipelines[understory][mode] == VK_NULL_HANDLE)
            {
                return InitializationResult::failure("Creating the leaf pipelines failed.");
            }
        }
    }
    return InitializationResult::success();
}
```

`Setup` calls it right after `m_terrain.Initialize`, because the island's layout comes from
there. By then more materials have been added, for the plates and the levels' colours. So
the table of leaf materials gets a place for each of them:

```cpp
    // Chapter 39 section 3: the plants' pipelines, whose layout holds the island's set, so after the terrain.
    if (auto result = CreateLeafPipelines(); !result) { return result; }
    m_leafMaterials.resize(m_sceneRenderer.MaterialCount());   // every material added since: not a plant's
```

And in `Teardown`, after `m_timestamps.Shutdown();`:

```cpp
    for (const std::array<VkPipeline, 4>& pipelines : m_leafPipelines)           // Chapter 39 section 3
    {
        for (VkPipeline pipeline : pipelines)
        {
            vkDestroyPipeline(m_context.vulkan.device, pipeline, nullptr);
        }
    }
    vkDestroyPipelineLayout(m_context.vulkan.device, m_leafLayout, nullptr);
    m_leafPipelines = {};
    m_leafLayout    = VK_NULL_HANDLE;
    m_leafMaterials.clear();
```

**Write `Leaf.vert.glsl`.** It is a copy of `Flat.vert.glsl` with two more things to hand
on: the texture coordinate `uv` at location 2, which comes in as `inUv` at location 2, and
`plantBase` at location 3. That is x and z of the place where the plant stands. **Where do
you find that place? And how does it reach the fragment shader without being blended?**

<details>
<summary>Check your answers, and the file</summary>

In the last column of the model matrix. It is the same for every corner of the plant, so it
goes on as `flat`.

```glsl
// Shaders/Horizon/Leaf.vert.glsl - Chapter 39 section 3: Flat.vert.glsl, with the texture coordinates the
// leaf cards are cut out by, and where the plant stands, for its tint.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"   // set 0 binding 0: frame.viewProjection

// Chapter 11's 48-byte Vertex: position, normal and uv; its tangent, at offset 32, no plant shader reads.
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;

layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec3 worldNormal;
layout(location = 2) out vec2 uv;
layout(location = 3) flat out vec2 plantBase;   // the plant's own origin, x and z: the same for all of it

// Set 0 binding 2: every instance PrepareDraws wrote this frame (Chapter 19 section 3).
layout(std430, set = 0, binding = 2) readonly buffer InstanceBuffer { InstanceData instances[]; };

void main()
{
    InstanceData instance = instances[gl_InstanceIndex];
    vec4 world    = instance.model * vec4(inPosition, 1.0);
    worldPosition = world.xyz;
    worldNormal   = instance.normalMatrix * inNormal;
    uv            = inUv;
    plantBase     = instance.model[3].xz;
    gl_Position   = frame.viewProjection * world;
}
```

</details>

`Leaf.frag.glsl` starts with everything that it will need in this section, and with a `main`
that does next to nothing:

```glsl
// Shaders/Horizon/Leaf.frag.glsl - Chapter 39 section 3: everything a plant is made of: its bark, its leaf
// cards cut out by their picture's alpha, its stand-in, all lit, shadowed and hazed as Flat.frag.glsl lights
// the objects round it.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"   // the camera, the sun, the ambient light
#include "HorizonTypes.h"    // FlatDraw, FLAT_*, MaterialParameters
#include "Random.glsl"       // pcgHash, randomFloat (Chapter 21)

layout(push_constant) uniform LeafBlock
{
    FlatDraw draw;   // Chapter 37's, as the flat pipeline has it
};

#include "HorizonShading.glsl"   // Chapter 37: lightAt, sunShadow, hazed

// Set 2: the run's material, Chapter 15's set, which the engine binds at set 1 in its own pipelines. This
// pipeline's set 1 is the island's (Chapter 38 section 2), which these shaders do not read.
layout(std140, set = 2, binding = 0) uniform MaterialBlock { MaterialParameters material; };
layout(set = 2, binding = 1) uniform sampler2D baseColorTexture;   // colour and alpha: one picture (section 2)

layout(constant_id = 0) const bool CUTOUT   = false;   // section 3: the material's alpha is tested

layout(location = 0) in vec3 worldPosition;
layout(location = 1) in vec3 worldNormal;
layout(location = 2) in vec2 uv;
layout(location = 3) flat in vec2 plantBase;

layout(location = 0) out vec4 outColor;

void main()
{
    // Read first, while every pixel of the 2 x 2 quad still runs (Chapter 38 section 6): the picture.
    vec4 texel = texture(baseColorTexture, uv);

    // The picture times its tint (the material's).
    vec3 albedo = (texel * material.baseColorMap.scale + material.baseColorMap.bias).rgb * material.baseColor.rgb;

    outColor = vec4(albedo, 1.0);   // for now: nothing is cut out, and there is no light
}
```

### Two families of pipelines

`RecordBatches` calls your lambda once for every run of draws with the same material. From
now on a plant's run goes to `BindLeafRun`, and any other to the flat pipeline.

**Work it out:** set 0 is bound once for the whole frame. It stays bound when another
pipeline comes, but only if both pipeline layouts agree: in the set layouts up to that
number, and in the *push constants*. The flat layout pushes 48 bytes. The leaf layout will
push 96 from section 6 on. What do you have to do at every change from one family to the
other?

<details>
<summary>Check your answer</summary>

Bind set 0 again. `m_boundLayout` remembers for which of the two it was bound last. There
are only a few changes in a frame, because `PrepareDraws` sorts by material.

</details>

In `Record`, before `RecordBatches`. The first two lines are there already:

```cpp
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_flatPipeline);
    m_sceneRenderer.BindFrameSet(commandBuffer, m_flatLayout, frame.frameIndex);
    m_boundLayout = m_flatLayout;   // Chapter 39 section 3: which layout set 0 is bound with
```

The call, and the first lines of the lambda. What follows in it stays:

```cpp
    m_sceneRenderer.RecordBatches(commandBuffer, frame.frameIndex, DrawList::Scene,
                                  [&](VkCommandBuffer cb, const DrawRun& run) {
        vkCmdSetCullMode(cb, run.doubleSided ? VK_CULL_MODE_NONE : VK_CULL_MODE_BACK_BIT);
        vkCmdSetFrontFace(cb, m_sceneRenderer.FrontFace(run));
        // Chapter 39 section 3: a plant's run through the leaf pipelines, not the understory's.
        if (m_leafMaterials[run.material].plant)
        {
            BindLeafRun(cb, frame.frameIndex, run.material, false, skyOn);
            return;
        }
        if (m_boundLayout != m_flatLayout)
        {
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, m_flatPipeline);
            m_sceneRenderer.BindFrameSet(cb, m_flatLayout, frame.frameIndex);
            m_boundLayout = m_flatLayout;
        }
```

And the function, after `CreateLeafPipelines`. `understory` chooses the row of the table. It
is `false` until section 10:

```cpp
// Chapter 39 section 3: one run of a plant: its pipeline, from the table's first row, or from the second for
// section 10's understory; set 0 again if the last run used the flat layout; the material's own set at set 2;
// and what it pushes.
void HorizonDemo::BindLeafRun(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t material, bool understory,
                              bool skyOn)
{
    const LeafMaterial& leaf = m_leafMaterials[material];
    const uint32_t      mode = leaf.cutout ? 1u : 0u;
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_leafPipelines[understory ? 1 : 0][mode]);
    if (m_boundLayout != m_leafLayout)
    {
        m_sceneRenderer.BindFrameSet(commandBuffer, m_leafLayout, frameIndex);
        m_boundLayout = m_leafLayout;
    }
    const VkDescriptorSet set = m_sceneRenderer.MaterialSet(material);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_leafLayout, 2, 1, &set, 0, nullptr);

    uint32_t flags = m_materialFlags[material] | (skyOn ? FLAT_SKY : 0u);
    const FlatDraw draw{
        .baseColor = m_materialColors[material],
        .sky       = glm::vec4(FALLBACK_SKY, m_terrainSettings.hazeDistance),
        .flags     = flags,
    };
    vkCmdPushConstants(commandBuffer, m_leafLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(draw), &draw);
}
```

### Checkpoint 4: a picture on every square

Run `GenerateProjects.bat` for the new shaders, build, and press **Wood**.

Every square shows a few leaves now, and the trunks have bark. There is no light in it yet: the
trunks look like paper, the same on all sides, and the crowns have no bright side.

- The leaves lie on a plain, darker green. **That is where the picture is clear. Why did
  somebody paint it green, if nobody is ever to see it?**
- Read the picture at `vec2(uv.x, 1.0 - uv.y)` for one run. **What do you see?**

<details>
<summary>Check your answers</summary>

For the smaller mip levels. Each of their texels is a mean of four, and at the edge of a
leaf some of the four are clear. If those were black, every leaf would get a dark rim with
the distance. (Whether this is the right green, you will see at the end of section 6.)

Every sprig hangs from its tip, with the stem in the air. This is what a wrong turn of v
looks like. Change it back.

</details>

If all plants have vanished and nothing complains, the comparison is not `GREATER`.

### The cut

**Write it**, between the read and `albedo`:

- `alpha` is the material's opacity. Chapter 15's `materialOpacity` worked it out:
  `material.opacity`, times the picture put through the map's `scale`, `bias` and `channel`.
  The map here is `material.opacityMap`, and the picture is the one that you have read.
- If `CUTOUT` is set, `coverage` is 1 where `alpha` reaches `material.opacityThreshold`, and
  0 below it. Where it is 0, `discard`. Without `CUTOUT` it is 1.
- What goes out is `vec4(albedo, coverage)`.

**Two questions about the order.** Why is the picture read before anything is thrown away?
And why is the cut above everything that has to do with light? For the second one: 25.6 % of
the texels in `oak.png` are leaf, and the card uses 65.3 % of its columns.

<details>
<summary>Check your answers, and the lines</summary>

The sampler takes its mip level from the differences between the four pixels of a 2 × 2
block (Chapter 38, section 6). So all four have to get as far as the read.

0.256 / 0.653 = 0.392. So 6 of 10 pixels of a card are clear. For those the shader need not
ask for shadow, sky and haze.

```glsl
    // The material's opacity, as Chapter 15's materialOpacity takes it, through the opacity map's scale and
    // channel. Chapter 15 reads the opacity picture at binding 7; a plant's opacity picture is its colour
    // picture (section 2), so binding 1's texel serves both.
    float alpha = material.opacity * dot(texel * material.opacityMap.scale + material.opacityMap.bias,
                                         material.opacityMap.channel);

    float cutoff = material.opacityThreshold;

    // The cut: below the cutoff, thrown away before it is lit.
    float coverage = 1.0;
    if (CUTOUT)
    {
        coverage = step(cutoff, alpha);
        if (coverage <= 0.0)
        {
            discard;
        }
    }
```

```glsl
    outColor = vec4(albedo, coverage);   // for now: there is no light
```

</details>

### Checkpoint 5: leaves

Build, and press **Wood**. The squares are gone. You see leaves, with the sky between them.

### Light

Now the light of Chapter 37: the sun with its shadow, the sky, and the haze. These lines are
`Flat.frag.glsl`'s, with the normal turned to the side that you see. They take the place of
the last line of `main`:

```glsl
    // Lit as the objects are (Chapter 37 section 2): the normal faces the side being drawn.
    vec3  N         = normalize(worldNormal) * (gl_FrontFacing ? 1.0 : -1.0);   // for now
    float viewDepth = -(frame.view * vec4(worldPosition, 1.0)).z;
    vec3  color     = albedo * lightAt(N, sunShadow(worldPosition, N, viewDepth));
    vec3  toEye     = frame.cameraPosition.xyz - worldPosition;
    float range     = length(toEye);
    color = hazed(color, toEye / range, range, (draw.flags & FLAT_SKY) != 0u, draw.sky);

    // Under MSAA, alpha to coverage keeps the share of the pixel's samples that alpha says (Chapter 18
    // section 8): all of them, here; section 5 changes this comment.
    outColor = vec4(color, coverage);
```

### Checkpoint 6: the sunny side

Build, press **Wood**, and fly to the sunny side of an oak. **What is wrong with its leaves?
With which of them, and why?** Think of the normal in section 2.

<details>
<summary>Check your answer</summary>

About half of them are dark there, right beside bright ones. These are the cards that you
see from behind. Their normal was turned round, and now it points *into* the crown.

But this normal never said how the card stands. It says on which side of the crown the leaf
is, and that is the same from in front and from behind.

</details>

So a leaf has to be marked. In `HorizonTypes.h`, below `FLAT_SKY`:

```c
/* Chapter 39: more bits of FlatDraw::flags, which only the leaf pipelines read. */
#define FLAT_LEAF      4u    /* section 3: foliage: the crown's normal, the same from either face */
```

`DescribeMaterial` gives the mark to every material with a name that ends in `Leaf`, in
place of the line for now:

```cpp
    m_materialFlags[material]  = FLAT_LIT | (source.name.ends_with("Leaf") ? FLAT_LEAF : 0u);
```

**Write the shader's side:** bark and stand-ins turn their normal, and a leaf does not.

<details>
<summary>The lines, in place of the comment and <code>N</code> for now</summary>

```glsl
    // Lit as the objects are (Chapter 37 section 2). A leaf's normal is the crown's (section 2), the same from
    // both faces; anything else faces the side being drawn.
    vec3 N = normalize(worldNormal);
    if ((draw.flags & FLAT_LEAF) == 0u)
    {
        N *= gl_FrontFacing ? 1.0 : -1.0;
    }
```

</details>

Build again. Every crown is round now, with a bright side and a dark one.

### No two alike

Look along the edge of the wood. Every oak has exactly the same green.

<a id="ch39-plant-tint"></a>

### Attempt CH39-plant-tint: a green for each plant

Write `vec3 plantTint(vec2 base)` above `main`. It makes a small difference in colour out of
the place where a plant stands.

- Round `base` down to a quarter of a metre: `ivec2 spot`.
- Make the start of a row of random numbers out of it, as `treeInCell` does:

  ```glsl
  uint state = uint(spot.x) * 2654435761u ^ pcgHash(uint(spot.y) + 39u);
  ```

- The first `randomFloat(state)` says how light the plant is, from 0.85 to 1.15. The second
  says how yellow: at 0 the tint is (1, 1, 1), at 1 it is (1.08, 1.0, 0.8).
- Multiply `albedo` by it.

**Acceptance:** Checkpoint 7.

**Transfer:** `gl_InstanceIndex` is a number for each plant, too, and you would not have to
pass anything on. What would you see when you turn your head?

<details>
<summary>Hint 1: where the plant stands</summary>

`plantBase` has been waiting at location 3.

</details>

<details>
<summary>Hint 2: from 0 … 1 to 0.85 … 1.15</summary>

`0.85 + 0.3 * randomFloat(state)`.

</details>

<details>
<summary>Hint 3: from one colour to another</summary>

`mix(a, b, t)`. And every call of `randomFloat` moves `state` on, so two calls give two numbers.

</details>

<details>
<summary>Worked solution: <code>plantTint</code></summary>

```glsl
// Section 3: each plant a little lighter or darker and yellower or greener than the next, from a hash of
// where it stands, to a quarter of a metre.
vec3 plantTint(vec2 base)
{
    ivec2 spot  = ivec2(floor(base * 4.0));
    uint  state = uint(spot.x) * 2654435761u ^ pcgHash(uint(spot.y) + 39u);
    float light = 0.85 + 0.3 * randomFloat(state);
    float warm  = randomFloat(state);
    return light * mix(vec3(1.0), vec3(1.08, 1.0, 0.8), warm);
}
```

```glsl
    // The picture times its tint (the material's) times this plant's.
    vec3 albedo = (texel * material.baseColorMap.scale + material.baseColorMap.bias).rgb * material.baseColor.rgb
                * plantTint(plantBase);
```

**The transfer.** The colours would jump from tree to tree. In every frame the draws are
chosen and sorted anew, and a tree that has just come into view moves the numbers of all
behind it.

</details>

### Checkpoint 7: a wood

Build, and press **Wood**. No two neighbours have the same green. Walk toward one tree from
far away: it keeps its colour, although it changes its level twice on the way. **Why does
the stand-in have it, too?**

<details>
<summary>Check your answer</summary>

Because everything out of a plant's file goes through these pipelines, bark and stand-in
included, and all levels stand at the same place.

</details>

### How many samplers?

A graphics card has a limit for the samplers that one stage of a pipeline may have. Vulkan
promises only 16. What counts is what the *layout* holds, and not what the shader reads.

**Work it out:** how many has the fragment stage in your new layout? Set 0 has the shadow
map and three images of the sky. The island has its heightmap, the map of materials, and two
arrays of photographs. A material can have seven pictures.

<details>
<summary>Check your answer</summary>

4 + 4 + 7 = 15. One more would be allowed. (Have you typed [Chapter 60](60-Light-Rays-And-Fog.md) or
[Chapter 62](62-Better-Clouds.md)? Each of them has given set 0 one more. So with one of them it is 16, and
with both 17.)

Later chapters give more to the frame and to the island, and then some cards say no. It is
better if the program counts first, and says what is missing. And it should count what is
really there, so that nobody has to remember a number.

</details>

Vulkan gives nothing back out of a set layout. So whoever makes one keeps a copy of its
bindings and hands that out. In `SceneRenderer.h`, below `FrameSetLayout()`:

```cpp
    // The bindings it was made from, so a pipeline that holds it can count what it asks of a stage (Chapter 39).
    std::span<const VkDescriptorSetLayoutBinding> FrameSetBindings() const { return m_frameSetBindings; }
```

and below `MaterialSetLayout()`:

```cpp
    std::span<const VkDescriptorSetLayoutBinding> MaterialSetBindings() const { return m_materialSetBindings; }
```

with the two copies beside `m_frameSetLayout` and `m_materialSetLayout`:

```cpp
    std::vector<VkDescriptorSetLayoutBinding>     m_frameSetBindings;                  // what it was made from
```

```cpp
    std::vector<VkDescriptorSetLayoutBinding> m_materialSetBindings;   // what it was made from
```

`Terrain.h` does the same, below `IslandSetLayout()` and beside `m_setLayout`. It includes
`<span>` for it:

```cpp
    std::span<const VkDescriptorSetLayoutBinding> IslandSetBindings() const { return m_setBindings; }   // its bindings
```

```cpp
    std::vector<VkDescriptorSetLayoutBinding> m_setBindings;   // what m_setLayout was made from
```

Each copy is made where its layout is made, and emptied where the layout goes:

| In | Below the line | Comes |
| --- | --- | --- |
| `SceneRenderer::CreateFrameResources` | `m_frameSetLayout = createdLayout;` | `m_frameSetBindings.assign(std::begin(bindings), std::end(bindings));` |
| `SceneRenderer::CreateMaterialResources` | `m_materialSetLayout = materialSetLayout;` | `m_materialSetBindings.assign(bindings.begin(), bindings.end());` |
| `SceneRenderer::DestroyFrameResources` | `m_frameSetLayout = VK_NULL_HANDLE;` | `m_frameSetBindings.clear();` |
| `SceneRenderer::DestroyMaterialResources` | `m_materialSetLayout = VK_NULL_HANDLE;` | `m_materialSetBindings.clear();` |
| `Terrain::CreateIslandSet` | the check of `createDescriptorSets` | `m_setBindings.assign(bindings.begin(), bindings.end());` |
| `Terrain::Shutdown` | `m_setLayout = VK_NULL_HANDLE;` | `m_setBindings.clear();` |

<a id="ch39-count-samplers"></a>

### Attempt CH39-count-samplers: what a set asks of a stage

In `HorizonDemo.cpp`, above `stepsApart`, write

```cpp
struct StageSamplers
{
    uint32_t samplers      = 0;
    uint32_t sampledImages = 0;
};

static void countStageSamplers(std::span<const VkDescriptorSetLayoutBinding> bindings, VkShaderStageFlags stage,
                               StageSamplers& count);
```

It adds to `count` what these bindings ask of `stage`. The file needs `<span>`.

- A binding counts only if the stage can see it.
- There are two limits, one for samplers and one for sampled images. A `SAMPLER` counts as
  the first, a `SAMPLED_IMAGE` and a `UNIFORM_TEXEL_BUFFER` as the second, and a
  `COMBINED_IMAGE_SAMPLER` as both.
- A binding can be an array.

**Acceptance:** Checkpoint 8.

**Transfer:** the island is in the layout, and no leaf shader reads it. What would you win
with an empty set layout at number 1? What would you lose?

<details>
<summary>Hint 1: can the stage see it?</summary>

`binding.stageFlags` has one bit for each stage. `&` tells you.

</details>

<details>
<summary>Hint 2: two questions, not one of four cases</summary>

"Does it have a sampler?" and "does it have an image?" are two separate `if`s. A combined
one answers yes twice.

</details>

<details>
<summary>Hint 3: arrays</summary>

Add `binding.descriptorCount`, and not 1.

</details>

<details>
<summary>Worked solution: <code>countStageSamplers</code></summary>

```cpp
// File scope, above the namespace block. Chapter 39 section 3: what a set's bindings ask of one shader stage, by
// Vulkan's per-stage limits. A combined image sampler counts as a sampler and as a sampled image.
struct StageSamplers
{
    uint32_t samplers      = 0;
    uint32_t sampledImages = 0;
};

static void countStageSamplers(std::span<const VkDescriptorSetLayoutBinding> bindings, VkShaderStageFlags stage,
                               StageSamplers& count)
{
    for (const VkDescriptorSetLayoutBinding& binding : bindings)
    {
        if ((binding.stageFlags & stage) == 0) { continue; }
        const VkDescriptorType type = binding.descriptorType;
        if (type == VK_DESCRIPTOR_TYPE_SAMPLER || type == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        {
            count.samplers += binding.descriptorCount;
        }
        if (type == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER || type == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE ||
            type == VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER)
        {
            count.sampledImages += binding.descriptorCount;
        }
    }
}
```

**The transfer.** The count would be 11. But then this layout would no longer follow the
plan that all others in the demo follow. And a leaf shader that wants to know its ground
some day could not read it.

</details>

`CreateLeafPipelines` begins with the question, for both of its stages:

```cpp
    // Samplers in each stage the pipelines run, counted from the bindings of the three sets the layout holds,
    // not by what the shaders read: later chapters add bindings to set 0 and the island's set, so a written-in
    // number goes stale. Vulkan promises 16 of each kind; a GPU may offer more.
    const std::array<std::span<const VkDescriptorSetLayoutBinding>, 3> setBindings{
        m_sceneRenderer.FrameSetBindings(), m_terrain.IslandSetBindings(), m_sceneRenderer.MaterialSetBindings() };
    VkPhysicalDeviceProperties device{};
    vkGetPhysicalDeviceProperties(m_context.vulkan.physicalDevice, &device);
    for (const VkShaderStageFlags stage : { VkShaderStageFlags(VK_SHADER_STAGE_VERTEX_BIT), VkShaderStageFlags(VK_SHADER_STAGE_FRAGMENT_BIT) })
    {
        StageSamplers count;
        for (const auto& bindings : setBindings) { countStageSamplers(bindings, stage, count); }
        if (device.limits.maxPerStageDescriptorSamplers < count.samplers ||
            device.limits.maxPerStageDescriptorSampledImages < count.sampledImages)
        {
            return InitializationResult::failure(std::format(
                "The leaf pipelines need {} samplers and {} sampled images in one stage; this GPU allows {} and {}.",
                count.samplers, count.sampledImages, device.limits.maxPerStageDescriptorSamplers,
                device.limits.maxPerStageDescriptorSampledImages));
        }
    }
```

### Checkpoint 8: a limit that says something

Build. Nothing has changed, if your card allows as many as you have counted.

Now turn the first `<` of the check into `>=` for one run. **Which number does the log give
for the samplers, and why is it not the one that you have counted?**

<details>
<summary>Check your answer</summary>

`The leaf pipelines need 4 samplers and 4 sampled images in one stage; this GPU allows ...`,
and the demo is taken away (Chapter 9, section 5). The vertex stage is asked first, and it
sees only the four of the island. Change it back.

</details>

### One level for all

For the next sections you want to look at one level at a time. `PropSettings` in `Props.h`
gets a field, at its end:

```cpp
    int32_t forceLevel = -1;     // Chapter 39 section 3: every object at this level; -1, by its size
```

`Update` chooses an object's level by its size. The first idea is short: if a level is
forced, that goes into `object.level`, frozen or not. Else everything is as before.

**Work it out:** a house stands exactly on the line between two levels, and it is at LOD2.
You tick **Freeze levels**. Then you force level 1, and then you go back to **by size**.
Which level does it have now, and which should it have?

<details>
<summary>Check your answer</summary>

It has level 1, and keeps it as long as the levels are frozen. It should be back at 2. The
forced level was written over its own, and nobody remembers that.

</details>

So an object needs two levels: the one that its size asks for, and the one that is shown. In
`Object`, below `level`:

```cpp
        uint32_t                        automaticLevel = LOD_HIDDEN;
```

A slot that gets a new tree forgets both. In `PlantTrees`, in place of `slot.level = LOD_HIDDEN;`:

```cpp
                slot.level = LOD_HIDDEN;
                slot.automaticLevel = LOD_HIDDEN;
```

<a id="ch39-forced-level"></a>

### Attempt CH39-forced-level: two levels for each object

In `Update`, write the block anew that begins with `if (!settings.freezeLod)` and ends above
the loop with `SetVisible`.

- **Freeze levels** stops only `automaticLevel`. As long as it is off, that goes on, also
  while a level is forced.
- What is shown is the forced level, or `automaticLevel` if `forceLevel` is −1.
- Two rules of Chapter 37 stay, and now they are for the shown level, frozen or not. Where a
  landmark or a shrinking tree would be `LOD_HIDDEN`, it gets level 2. And a tree that has
  shrunk below 0.01 is hidden.

**Acceptance:** Checkpoint 9.

**Transfer:** why does the automatic level go on while another one is forced? Nobody sees it.

<details>
<summary>Hint 1: what stays inside the <code>if</code></summary>

Only the two lines that work out `pixels` and choose a level.

</details>

<details>
<summary>Hint 2: what it starts from</summary>

`chooseLevel` wants to know the level from before, so that an object near a line does not
flicker. That is `automaticLevel` too.

</details>

<details>
<summary>Hint 3: the order of the rest</summary>

First choose between the two. Then the landmark's rule. The hidden tree comes last, because
it is stronger.

</details>

<details>
<summary>Worked solution: the block</summary>

```cpp
        if (!settings.freezeLod)
        {
            const float pixels = settings.lodBias * asset.radius * scale * screenScale / std::max(distance, 0.001f);
            object.automaticLevel = chooseLevel(pixels, object.automaticLevel);
        }
        object.level = settings.forceLevel >= 0 ? static_cast<uint32_t>(settings.forceLevel) : object.automaticLevel;
        if (object.level == LOD_HIDDEN && (asset.landmark || shrink < 1.0f))
        {
            object.level = 2;
        }
        if (shrink < 0.01f)
        {
            object.level = LOD_HIDDEN;
        }
```

The comment of `freezeLod` in `Props.h` should say it, too: every object's *own* level stays
as it is.

**The transfer.** So that you get the right one at once when you let go. If it stood still,
it would start again from a level that was right some hundred metres ago.

</details>

Three places are good for looking at plants. They go below `GROUND_VIEWS`:

```cpp
// Chapter 39 section 3: places to look at the plants from: an oak wood 100 to 400 m ahead, where far trees
// cast their stand-ins (section 4) and leaves thin (section 6); a pine wood the same, high in the west, where
// the pines grow; and the densest wood, from inside, where plants cost the most.
constexpr std::array<View, 3> PLANT_VIEWS{ {
    { "Treeline", { 1620.0f, 20.0f }, 12.0f, 270.0f, -2.0f },
    { "Pines", { -4080.0f, -360.0f }, 12.0f, 120.0f, -2.0f },
    { "Forest floor", { -400.0f, 700.0f }, 2.0f, 0.0f, -8.0f },
} };
```

and into the header, at the end of `DrawPlantControls`:

```cpp
    // Section 3: every object at one level, or each by its size; and places to look at the plants from.
    ImGui::TextUnformatted("Level");
    for (int32_t level = -1; level < 3; ++level)
    {
        ImGui::SameLine();
        ImGui::RadioButton(level < 0 ? "by size" : std::format("{}", level).c_str(), &m_propSettings.forceLevel, level);
    }
    for (const View& view : PLANT_VIEWS)
    {
        if (ImGui::Button(view.label)) { GoTo(view.xz, view.height, view.yaw, view.pitch); }
        ImGui::SameLine();
    }
    ImGui::NewLine();
```

### Checkpoint 9: each level by itself

Build, and press **Wood**. Go through the levels 0, 1 and 2, and back to **by size**.

- With 2 the whole wood is balls. With 1 you see fewer and larger leaves on the near trees.
- Try the house. In the village, walk away from one until it has changed to LOD2 (**Show
  levels** tells you). Then freeze, force 1, and go back to **by size**. It has to be at 2
  again.
- Press **Pines**, and then **Forest floor**. You stand at a height of 152 m there. **Why is
  there no pine around you?**

<details>
<summary>Check your answer</summary>

Pines begin at 150 m above the sea, a few at first, and from 450 m on there is nothing else
(Chapter 37, section 6). Of the 271 trees within 150 m of you not one is a pine.

</details>

---
## 4. Far trees cast their stand-ins

Press **Treeline**. A wood stands there, 100 to 400 m ahead. **Look at the grass between its
nearest trees. What do they cast?** Then press **Wood**, and look below an oak near you.

<details>
<summary>What you see</summary>

At Treeline it is next to nothing: the thin line of a trunk, and a few specks. In Wood an
oak near you has a shadow full of holes.

</details>

Somewhere on the way the leaves get lost.

**Work it out:**

1. The last of the four shadow maps covers the ground from 66 to 250 m. One of its texels is
   0.29 m wide there. An oak's card at LOD1 is about 0.7 m high, and its picture has 1,024
   rows. At which mip level does the shadow pass read that picture?
2. At level 9 the picture has 2 × 2 texels. Their alphas are 77, 61, 41 and 79, of 255. What
   happens to the card?

<details>
<summary>Check your answers</summary>

1. The card is 0.7 / 0.29 = 2.4 texels of the map high. So one of them covers 1,024 / 2.4 =
   427 rows of the picture, and log₂ 427 = 8.7. It is read between the levels 8 and 9,
   nearer to 9.
2. The cut is at 0.5, or 128. None of the four gets there, and the little that level 8 adds
   is not enough. The whole card is thrown away.

</details>

A leaf is too small for this map. But a crown of 9 m is 30 texels wide. So a far tree should
cast something as simple as itself: the solid ball of its LOD2, which it has anyway.

### Another level for the shadow

`Props.h`, below `PLANT_FILES`:

```cpp
// Chapter 39 section 4: which of its levels a plant casts its shadow with.
struct PlantShadows
{
    float proxiesFrom = 66.0f;   // metres: a plant farther than this casts its LOD2 stand-in
    bool  coarse      = false;   // a plant at LOD0 casts its LOD1
};
```

66 m is where the last map begins. `coarse` is a second, cheaper choice, for the near trees:
the finest level casts as if it were the next one.

The function, below `IsPlantMaterial`:

```cpp
    // Chapter 39 section 4: after CollectDraws. Points the casters of plants farther than `proxiesFrom` from
    // `camera` at their LOD2 stand-in, and with `coarse` those at LOD0 at their LOD1.
    void ShapeCasters(glm::vec3 camera, const PlantShadows& shadows, std::vector<scene::DrawItem>& casters) const;
```

A caster is a draw item. It names a mesh, a part of that mesh, and a material. From the mesh
you get to its level, `m_meshLevels`. Now you also need to know to which asset it belongs.
The table for that goes below `m_meshLevels`:

```cpp
    std::vector<uint32_t>   m_meshAssets;   // Chapter 39 section 4: by mesh index, the asset it belongs to
```

`LoadAsset` fills both. The first line goes below the one that resizes `m_meshLevels`, the
second below the one that sets a level. (There the new asset is not in `m_assets` yet, so
its number is `m_assets.size()`.)

```cpp
    m_meshAssets.resize(m_scene.MeshCount(), NO_ASSET);   // Chapter 39 section 4

        m_meshAssets[asset.meshes[level]] = static_cast<uint32_t>(m_assets.size());   // Chapter 39 section 4
```

<a id="ch39-shape-casters"></a>

### Attempt CH39-shape-casters: another mesh for the same shadow

Write `Props::ShapeCasters`, at the end of `Props.cpp`. It goes through the casters and
changes some of them:

- Only plants. Houses, rocks and Chapter 37's trees cast as before.
- With `shadows.coarse`, a plant at level 0 takes level 1.
- A plant that stands farther from `camera` than `shadows.proxiesFrom` takes level 2. That
  is the stronger rule. Its place is the last column of `item.world`.
- Where the level changes, the item gets the mesh of that level, and the material that fits.

**Acceptance:** Checkpoint 10.

**Transfer:** which map a shadow falls into is decided by the place where it *falls*. You
decide by the place where the tree *stands*. The sun stands 35° high, and an oak is 12 m
tall. What can look odd near 66 m?

<details>
<summary>Hint 1: from the item to the asset</summary>

`m_meshAssets[item.mesh]`. If that is `NO_ASSET`, or lies before `m_firstPlant`, go on with
the next item.

</details>

<details>
<summary>Hint 2: which material?</summary>

An item is one part of a tree: its bark, or its leaves. The fifth promise of section 2 says
that the parts come in the same order at every level. So the part keeps its number.

</details>

<details>
<summary>Hint 3: where the material stands</summary>

`m_scene.GetMesh(m_assets[asset].meshes[to]).data.submeshes[item.submesh].materialIndex`.
First look whether that level has so many parts.

</details>

<details>
<summary>Worked solution: <code>Props::ShapeCasters</code></summary>

```cpp
// Chapter 39 section 4: a plant farther than `proxiesFrom` casts its LOD2 stand-in, and with `coarse` a plant
// at LOD0 casts its LOD1. Each submesh keeps its place (Bark first where the plant has one, then Leaf or Far,
// at every level: the plant-space contract) and takes that level's material. Chapter 37's props, every asset
// before the first plant, cast as they always have.
void Props::ShapeCasters(glm::vec3 camera, const PlantShadows& shadows, std::vector<scene::DrawItem>& casters) const
{
    for (scene::DrawItem& item : casters)
    {
        const uint32_t asset = m_meshAssets[item.mesh];
        if (asset == NO_ASSET || asset < m_firstPlant)
        {
            continue;
        }
        const uint32_t level = m_meshLevels[item.mesh];
        uint32_t       to    = shadows.coarse && level == 0 ? 1u : level;
        if (glm::distance(glm::vec3(item.world[3]), camera) > shadows.proxiesFrom)
        {
            to = 2;
        }
        const std::vector<scene::Submesh>& submeshes = m_scene.GetMesh(m_assets[asset].meshes[to]).data.submeshes;
        if (to != level && item.submesh < submeshes.size())
        {
            item.mesh     = m_assets[asset].meshes[to];
            item.material = submeshes[item.submesh].materialIndex;
        }
    }
}
```

**The transfer.** The shadow is 12 / tan 35° = 17 m long. A tree at 70 m can throw it 17 m
toward you, onto ground at 53 m, which is in the finer map. There you see a solid oval among
shadows with holes. It would be more exact to choose for each map by itself. The distance of
the tree is a cheap stand-in for that.

</details>

`Record` calls it right after `m_props.CollectDraws(...)`:

```cpp
    m_props.ShapeCasters(m_cameraTransform.translation, m_plantSettings.shadows, m_casters);   // Chapter 39 section 4
```

`PlantSettings` gets a line, after `leafCards`:

```cpp
    PlantShadows shadows;                   // section 4: which level each plant casts with
```

and the header a group of its own, at its end:

```cpp
    // Section 4: which level each plant casts with.
    ImGui::SeparatorText("Shadows");
    ImGui::Checkbox("LOD0 casts LOD1", &m_plantSettings.shadows.coarse);
    ImGui::SetNextItemWidth(debug_panels::uiPixels(140.0f));   // the panel's width: its longest line, label and all
    debug_panels::sliderFloat("Stand-ins from (m)", &m_plantSettings.shadows.proxiesFrom, 0.0f, 250.0f, "%.0f");
```

### Checkpoint 10: a far wood

Build, and press **Treeline** again. There is a dark oval now under every tree up to 250 m
away. (There the shadows end.) Pull **Stand-ins from** to 250 m, and they fade away to the
trunks. Pull it back.

Then **Wood**: the near shadows have holes, and from 66 m on they are solid.

### What does it save?

A shadow is not free. Every tree that casts one is drawn into all four maps.

**Work it out:** how many triangles is that for one oak at LOD0? And at LOD2, with its 56?

<details>
<summary>Check your answer</summary>

4 · 13,806 = 55,224, and 4 · 56 = 224.

</details>

So count them. `RegisterProps` writes down how many triangles each part of each mesh has.
The body of its first loop becomes:

```cpp
        const scene::MeshData& data = world.GetMesh(mesh).data;
        uint32_t uploaded = scene::NO_COMPONENT;
        if (auto result = m_sceneRenderer.AddMesh(data, uploaded); !result) { return result; }
        if (uploaded != mesh) { return InitializationResult::failure("Prop mesh registration changed its index."); }
        std::vector<uint32_t>& triangles = m_meshTriangles.emplace_back();   // section 4
        for (const scene::Submesh& submesh : data.submeshes)
        {
            triangles.push_back(submesh.indexCount / 3);
        }
```

`HorizonDemo.h`, below `m_boundLayout`:

```cpp
    // Chapter 39 section 4: each submesh's triangles, by mesh, and the casters' this frame.
    std::vector<std::vector<uint32_t>> m_meshTriangles;
    uint64_t                           m_casterTriangles = 0;
```

`Teardown` empties the table, with `m_meshTriangles.clear();` below
`m_leafMaterials.clear();`. `Record` adds up, below the block that begins with
`if (m_showPlates)`:

```cpp
    // Chapter 39 section 4: how many triangles the casters are, from each submesh's count.
    auto triangles = [&](const std::vector<scene::DrawItem>& items) {
        uint64_t sum = 0;
        for (const scene::DrawItem& item : items)
        {
            if (item.mesh < m_meshTriangles.size() && item.submesh < m_meshTriangles[item.mesh].size())
            {
                sum += m_meshTriangles[item.mesh][item.submesh];
            }
        }
        return sum;
    };
    m_casterTriangles = triangles(m_casters);
```

And the header says it, below `ImGui::SeparatorText("Shadows");`:

```cpp
    ImGui::Text("Casters %zu: %.2f M triangles x %d", m_casters.size(), 1e-6 * static_cast<double>(m_casterTriangles),
                m_shadowSettings.cascadeCount);
```

<a id="plants-trees-checkpoint"></a>

### Checkpoint 11: what it saves

Build, press **Wood**, and open **Plants**. In a window of 1280 x 720 it says
`Casters 1316: 0.08 M triangles x 4`. (In a larger window the trees are larger, too, and
have more triangles.) Pull **Stand-ins from** to 250 m: 0.96 M, twelve times as many. **Why
does the number of the casters stay the same?**

<details>
<summary>Check your answer</summary>

A caster is one part of a tree. Every tree has two, bark and leaves or bark and ball, at
every level. You only change which mesh stands behind it.

</details>

**Forest floor**, with trees all around you, has 3.30 M triangles with the slider at 250 m,
and 0.82 M at 66 m. **LOD0 casts LOD1** takes away another 0.50 M.

![The Wood view under the Sun sky: leaf-card oaks spread over a grassy slope toward hills and a mountain with a tower under clouds. The near oaks on the left cast dappled shadows full of gaps; the oaks farther off, on the right, each cast a solid dark oval. Small bushes and specks of flowers dot the grass in front.](images/39-wood-standin-shadows.jpg)

This is the finished engine, with four samples. It is ahead of you in three things: bushes
and flowers stand in the grass (page 3), the trees on the hills are Chapter 40's, and the
far crowns are fuller than yours will be before section 6.

---

Next in this chapter: [Part 2 — Leaves at a distance](PlantsLeavesAtADistance.md).
