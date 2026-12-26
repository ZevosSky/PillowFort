# Foliage batches: more plants, different sizes

**Goal:** you find out what grows when a field gets more plants, and what does not. You
follow two ferns of different sizes through one draw. And you look for the number that makes
a plant the same plant in the next frame.

**Read after** [Chapter 39's section 10](PlantsUnderstory.md#10-drawn-from-the-counts), and step 1 of [Renderer convergence](RendererConvergence.md#convergence-geometry), which
writes `BuildMeshCommands`. This page is an extra, and no later chapter needs it. You work
in the program that you have by then. You write one line, and take it out again.

| Checkpoint | What you do | What you see |
| --- | --- | --- |
| 1, in section 1 | Read the panel | How many plants there are, near and far |
| 2, in section 3 | Give every plant a number | What happens to a fern while you turn your head |

**What you need** is all in Chapter 39, sections 8 to 10: the ferns, flowers and bushes that
a compute shader plants anew in every frame, `atomicAdd`, and the draws that take their
counts from a buffer. The code is in the reference's `Source/PillowFort/Demos/Horizon/Understory.cpp`, and in `Shaders/Horizon/` in
`UnderstoryTypes.h`, `UnderstoryGenerate.comp.glsl` and `Understory.vert.glsl`. (In the
finished program that last one is short, and what it does stands in `UnderstoryBody.glsl`.)

<details>
<summary>The picture that all this makes</summary>

![Trees, small plants and clumps of grass in a forest of the Horizon demo.](images/forest-floor.png)

Trees, small plants and grass are drawn by three systems. This page is about the small
plants. (The picture shows an older state of the finished program.)

</details>

---

## 1. Predict the number of commands

### Checkpoint 1: what the panel counts

Start with `--demo Horizon`. Under **Ground** press **Stream**, open **Plants**, and pull
**Reach** to 80 m. The panel says what the last frame has planted, near plants and far ones.
With a window of 1280 × 720 Chapter 39 had this, and yours is close to it:

```text
LOD0+LOD1  fern 105+275  flower 1+62
           bush 0+0
```

A command draws one piece of geometry with one material, as often as you like:

| The same for all that one command draws | Different for each plant |
| --- | --- |
| One kind of plant at one level of detail, and one part of it | Where it stands, its size, how it is turned |
| The range of vertices and indices, the pipeline, the material | Whether it is near or far, and so by which command it is drawn |

A fern has one part, its fronds. A flower has two, stem and head, and a bush has bark and
leaves. Each part has a material of its own. And every kind has two levels, near and far.

**Work it out:** how many commands are that? Which of them have something to draw, with the
numbers above? How many plants stand in the buffer, and how many times is a part of a plant
drawn?

<details>
<summary>Check your answers</summary>

2 × (1 + 2 + 2) = **10** commands. That is the list that `BuildMeshCommands` makes.

Six of them draw something: the fronds near and far, and stem and head, near and far. The
four of the bush have a count of 0. `Draw` sends them all the same.

105 + 275 + 1 + 62 = 443 plants, so there are 443 records. And 105 + 275 + 2 · (1 + 62) =
506 parts are drawn. The stem and the head of a flower are two draws that read the same
record.

</details>

**Predict:** there are 100 far flowers in the picture, and then 200. What grows? The
commands, the records, the mesh in memory, the triangles?

<details>
<summary>Check your answer</summary>

There are still ten commands, and the mesh of the flower stands in memory once, as before.
There are 200 records in place of 100, of 32 bytes each, and two of the commands say 200 in
place of 100.

But the work grows with the plants. Each far flower brings 10 triangles, and the pixels of
all the plants lie over one another. So a small number of commands does not promise a quick
frame. Measure each part by itself, as [Chapter 40](40-Forests-To-The-Horizon.md#ch40-measure-the-whole-forest) does for the forest.

</details>

---

## 2. Trace two sizes through one batch

This is all that a draw knows about one plant, a `PlantInstance` of 32 bytes:

| Field | What it holds |
| --- | --- |
| `place.xyz` | the foot of the plant, 5 cm in the ground |
| `place.w` | its size |
| `turn.xy` | the cosine and the sine of its turn |
| `turn.zw` | nothing |

The compute shader writes the records into a storage buffer. The draw reads the same bytes
as vertex attributes, one record for each instance and not for each vertex. Nobody copies
anything in between.

![One plant's route, from a stable world cell through its candidate, the habitat, reach, culling and LOD tests, and its (kind, LOD) instance region and counts, to the indirect command's firstInstance with instance-rate attributes and the shared local mesh transformed for each plant. The compute pass does the first four steps, the draw the last two.](images/a-plant-from-cell-to-draw.svg)

The size is a random number between 0.8 and 1.2. At the edge of the reach it goes down to 0,
so that a plant does not appear from one frame to the next.

**Work it out:** two ferns have been turned by a quarter, A with size 0.8 and B with size
1.2. Their mesh has a vertex at (1, 0.5, 0). Where is it for each of them, seen from its
foot? (A quarter turn takes +X to −Z.) And do their normals differ?

<details>
<summary>Check your answers</summary>

Turned, the vertex is at (0, 0.5, −1). With the size it is at (0, 0.4, −0.8) for A and at
(0, 0.6, −1.2) for B. One mesh, one command, two sizes.

The normals are turned in the same way, and the size does not touch them. If something grows
equally in all directions, its surface looks the same way as before.

</details>

**Work it out:** a fern is drawn with all its leaves as long as the ball around it is at
least 60 pixels wide. That is `radius · size · 1247 / distance` at 720 lines, and the radius
of a fern is 1.96 m. From how far away do A and B change to the far level?

<details>
<summary>Check your answer</summary>

A at 1.96 · 0.8 · 1247 / 60 = 33 m, and B at 49 m. (Each plant's own line is up to 10 %
nearer or farther than that, so that they do not all change at once.)

Between 33 and 49 m the two are in different regions of the buffer and are drawn by
different commands. That comes from the distance on the screen. The size alone never needs a
new command.

</details>

### The ball around a plant

The compute shader leaves out plants that you do not see. It asks for a ball around each of
them. `BuildMeshCommands` measures that ball once for each kind. Its middle is on the
plant's vertical axis, at half the height of the box around the mesh, and its radius is half
of the box's diagonal. For each plant both are multiplied by its size.

**Work it out:** is that right for every plant that someone may bring? Take one that leans
far over, with a box from (2, 0, −1) to (4, 2, 1).

<details>
<summary>Check your answer</summary>

No. The ball has its middle at (0, 1, 0) and a radius of 1.73 m. But the corner (4, 2, 1) is
4.24 m away from there. The plant would disappear while you still look at it.

There are two ways out. The middle of the ball is the middle of the box, (3, 1, 0), and it
is turned and moved with each plant. Or the middle stays on the axis, and the radius reaches
to the farthest vertex.

The three plants of the island stand upright, and for them it is right. The last column
looks at both levels, because both are drawn with the same ball:

| Kind | Radius of the ball | The farthest vertex |
| --- | --- | --- |
| Fern | 1.956 m | 1.515 m |
| Flower | 0.276 m | 0.249 m |
| Bush | 1.345 m | 1.141 m |

A new plant needs the same look before you trust its ball.

</details>

---

## 3. Keep identity when the buffer is rebuilt

In every frame the compute shader begins with an empty buffer. It goes through the 2 m cells
around you, and each cell says by its own random numbers which plant grows in it. If you can
see the plant, `atomicAdd` gives it the next free place.

<a id="ch39-plant-identity"></a>

### Attempt CH39-plant-identity: a number that stays

Say that each plant shall get something of its own that is not in its record: a tint, or the
moment at which it sways in the wind. For that you need a number for each plant. The vertex
shader has one at hand, `gl_InstanceIndex`, the place of the plant in the buffer. Try it. In
`Understory.vert.glsl`, in place of the line with `worldPosition`:

```glsl
    // For now: a size of its own for every plant, from half to one and a half.
    float own     = 0.5 + fract(float(gl_InstanceIndex) * 0.618);
    worldPosition = place.xyz + place.w * own * turned(inPosition, turn.x, turn.y);
```

Build, press **Forest floor**, stand still for a moment, and then turn slowly. What do the
ferns do, and why?

Then write another line for `own`, with a number that stays with the plant. You need no new
field and no change in the compute shader.

**Acceptance:** Checkpoint 2.

**Transfer:** you walk away from a fern, and it changes to the far level. What does each of
the two numbers do then?

<details>
<summary>Hint 1: who has moved?</summary>

No plant has. But while you turn, some leave the picture on one side. Which place in the
buffer does a plant get if the one before it is missing?

</details>

<details>
<summary>Hint 2: what belongs to the plant</summary>

Look at the record. Which of its numbers would be the same if this plant were the only one
on the island?

</details>

<details>
<summary>Hint 3: the name of a cell</summary>

There is at most one plant in a cell of 2 × 2 m, and it never stands closer than 20 cm to
the edge of it. So two whole numbers name it.

</details>

<details>
<summary>Worked solution: the cell</summary>

A plant that is not in the picture gets no place, and all that come after it move up. So
nearly every fern gets another number when you turn, and another size with it. On many
graphics cards they jump even while you stand still. Hundreds of cells are worked on at the
same time, and the order in which they reach `atomicAdd` is not the same in every frame.

What stays is where the plant stands. Its cell is its name:

```glsl
    vec2  cell    = floor(place.xz / 2.0);                      // the 2 m cell in which the plant stands
    float own     = 0.5 + fract(dot(cell, vec2(0.618, 0.414)));
```

`place.xz` itself would do as well, and so would `turn`. The height of the foot would not.
The ground is drawn coarser from afar, and the foot goes with it. And the size `place.w`
shrinks at the edge of the reach.

**The transfer.** The far ferns have a region of their own in the buffer, 6,400 places
farther on. So the first number jumps, and the size with it. The cell does not know about
levels.

Chapter 56 lets the plants sway in the wind, and it begins each sway from the place where
the plant stands, for this very reason.

</details>

### Checkpoint 2: a fern is a fern

- With the place in the buffer the ferns change their size while you turn.
- With the cell every fern has a size of its own, and keeps it, whatever you do.

Now take the lines out again.

### How large the buffer has to be

There are six regions, one for each kind and level. They stand one after the other: fern
near, fern far, flower near, and so on. Each has 6,400 places, and only 443 plants stand in
all of them together at **Stream**.

**Work it out:** why are the regions so large? And where does the one of the near flowers
begin? Two commands draw from it, for the stem and for the head. What do they have in
common?

<details>
<summary>Check your answers</summary>

80 × 80 cells can have a plant each, and it may happen that all of them are the same kind at
the same level. Nobody checks for an overflow, because there cannot be one: 6,400 places are
enough for the worst case. All six take 6 · 6,400 · 32 bytes = 1.2 MB. If you let two plants
grow in a cell, or make the reach longer, that is no longer true.

The near flowers begin after two regions, at 12,800. Both commands have this `firstInstance`
and the same count, so they read the same records.

![Two flowers, of sizes 0.8 and 1.2, drawn from one Flower LOD0 mesh stored once: its stem submesh (FlowerBark) and head submesh (FlowerHead) each have their own indirect command of two instances, both starting at firstInstance 12800, and both commands select the same two 32-byte records, which the generate pass wrote from world cells. The draw runs each command once per record: two stems and two heads make two flowers, the same local shape at two sizes.](images/two-sizes-in-one-flower-batch.svg)

</details>

<details>
<summary>A gap at the edge of the reach</summary>

The square of cells is laid around the *cell* in which you stand, and not around you. So the
circle of the reach can stick out of it a little. Say that you are at x = 3.5 m and the
reach is 10 m. The cells go from −8 m to 12 m, and the reach goes to 13.5 m. A plant at 12.2
m is only 8.7 m away, and nobody asks for it. With the fade at the edge you hardly see that.
If you need every plant within the reach, take one more row of cells on each side, and make
the regions larger.

</details>

---

## 4. If you want to go on

- **Another kind of plant** needs its meshes and materials, a line in the table of kinds,
  its commands, and two more regions. Where it grows is decided by its chances ([Chapter
  38](GroundMaterialsSteepAndFar.md#what-the-next-chapters-read), and Chapter 39, section 8). That has nothing to do with the draws.
- **Groups.** Several plants can share one place and be left out together. That saves work,
  and the ball around the group is larger, so it is left out less often. Each plant keeps
  its own cell or number.
- **Wind.** A plant that moves needs a larger ball, or it disappears while its tip is still
  in the picture. And both of its levels must move alike. Chapter 56 does it.
- **Shadows.** The small plants get shadows and throw none. To throw them they would have to
  be planted once more, for the sun: a plant behind you may have its shadow in front of you.

Go on with [step 2 of Renderer convergence](RendererConvergence.md#convergence-visibility-depth), or with [Chapter 40](40-Forests-To-The-Horizon.md).

---

## Sources

- Francesco Carucci, ["Inside Geometry Instancing"](https://developer.nvidia.com/gpugems/gpugems2/part-i-geometric-complexity/chapter-3-inside-geometry-instancing), GPU Gems 2, sections 3.2.1–3.2.5:
  what copies share and what each has of its own.
- Kurt Pelzer, ["Rendering Countless Blades of Waving Grass"](https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-7-rendering-countless-blades-waving-grass), GPU Gems, sections
  7.4.2–7.4.4: movement for each object without a draw for each.
- M. Pharr, W. Jakob and G. Humphreys, [*Physically Based Rendering*, "Bounding Boxes"](https://www.pbr-book.org/4ed/Geometry_and_Transformations/Bounding_Boxes):
  the ball around a box, with its middle in the box's middle.
- The Khronos Group, *Vulkan Specification*: [attributes for each instance](https://docs.vulkan.org/spec/latest/chapters/fxvertex.html) and [the
  fields of an indirect draw](https://docs.vulkan.org/spec/latest/chapters/drawing.html).
