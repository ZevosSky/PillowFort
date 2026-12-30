# 39 — Plants, page 4: the bill

**Chapter 39's pages:** [1. Part 1 — Trees from a script](39-Plants.md) · [2. Part 2 — Leaves at a
distance](PlantsLeavesAtADistance.md) · [3. Part 3 — The understory](PlantsUnderstory.md) · **4. Part 4 — The bill**.

Everything stands and grows. This page asks what it costs, where the time goes, and what you
would give up first.

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| [28, end of section 11](#plants-cost-checkpoint) | More timestamps | Where the time goes |

**Prerequisites:** pages 1 to 3, and [Chapter 37's section 9](ObjectsShadowsAndTimers.md#9-what-each-pass-costs): the header **Times** and
the box **Draw objects**.

---

<a id="plants-cost"></a>

# Part 4 — The bill (section 11)

## 11. What plants cost

### More marks in a frame

Chapter 37 puts five marks into every frame, and reads the four times between them: shadows,
sky, terrain, objects. The plants have brought two passes, one that plants and one that
draws.

**Work it out:** how many marks does a frame need now, and where do the new ones go? What
becomes of the marks 2, 3 and 4?

<details>
<summary>Check your answer</summary>

Seven marks, with six times between them.

| Mark | After |
| --- | --- |
| 0 | nothing: the start |
| 1 | the shadows |
| 2 | **the planting** |
| 3 | the sky and the clear |
| 4 | the terrain |
| 5 | the objects |
| 6 | **the drawing of the understory** |

So the old 2, 3 and 4 become 3, 4 and 5.

</details>

`Setup` asks for seven, in its last line:

```cpp
    // Chapter 37 section 9: timestamps a frame (Chapter 24's class): Chapter 39 section 11, seven.
    return m_timestamps.Initialize(m_context.vulkan, 7);
```

In `HorizonDemo.h` there is room for six times. The loop that fills them goes as far as
there is room, so it stays as it is:

```cpp
    std::array<double, 6>           m_timings{};               // milliseconds: shadows, planting, sky, terrain,
                                                               // objects, understory draw (Chapter 39 section 11)
```

In `Record`, give the marks 2, 3 and 4 their new numbers. The two new ones stand below the
block that plants, and below the block that draws. They stand *outside* of the `if`: a mark
that is missing in one frame spoils all the times of that frame.

```cpp
    m_timestamps.Write(commandBuffer, frame.frameIndex, 2);   // section 11: written whether it ran or not

    m_timestamps.Write(commandBuffer, frame.frameIndex, 6);   // section 11
```

The header **Times** shows them, in place of its lines below **Draw objects**. "The four"
are the times that Chapter 37 has, so that you can compare:

```cpp
        // Chapter 39 section 11: six passes; "the four" are Chapter 37's. The casters' triangles are in the
        // Plants header (section 4).
        const double four = m_timings[0] + m_timings[2] + m_timings[3] + m_timings[4];
        ImGui::Text("GPU ms  shadows %.2f  planting %.2f", m_timings[0], m_timings[1]);
        ImGui::Text("        sky %.2f  terrain %.2f", m_timings[2], m_timings[3]);
        ImGui::Text("        objects %.2f", m_timings[4]);
        ImGui::Text("        understory draw %.2f", m_timings[5]);
        ImGui::Text("        the four %.2f  the six %.2f", four, four + m_timings[1] + m_timings[5]);
        ImGui::Text("CPU ms  props %.2f", m_propsMilliseconds);
        ImGui::Text("Triangles  objects %.2f M", 1e-6 * static_cast<double>(m_drawTriangles));
```

The last line needs one more sum in `Record`, `m_drawTriangles = triangles(m_draws);` below
the one for the casters, and the member `uint64_t m_drawTriangles = 0;` below
`m_casterTriangles`.

### Where Low starts

On a computer without a graphics card the terrain starts with the preset **Low** (Chapter
36, section 2). The plants should start lighter there, too. Below `PlantSettings`:

```cpp
// Chapter 39 section 11: what the Low preset (a CPU device: lavapipe) changes of PlantSettings when Setup
// chooses it: a shorter reach, and LOD0 casting LOD1. The Full preset keeps PlantSettings as it is.
inline constexpr float LOW_PLANT_REACH    = 40.0f;   // metres
inline constexpr bool  LOW_COARSE_CASTERS = true;
```

and in `Setup`, below the line that sets `m_presetChosen`:

```cpp
        if (m_terrainSettings.preset == 1)   // Chapter 39 section 11: Low starts the plants lighter
        {
            m_plantSettings.reach          = LOW_PLANT_REACH;
            m_plantSettings.shadows.coarse = LOW_COARSE_CASTERS;
        }
```

<a id="plants-cost-checkpoint"></a>

### Checkpoint 28: where the time goes

Build **Release** this time. In Debug the validation layer looks at every call, and the
compiler leaves the code slow, so the times say little.

Open **Times**, and visit **Shore**, **Wood** and **Forest floor**. Wait at each until the
numbers are calm.

- **Predict:** which of the six grow from Shore to Forest floor, and which stay?
- Untick **Draw objects**. **Which ones fall to almost nothing?**
- The triangles of the objects are 0.72 M in Wood, and 0.98 M on the Forest floor, in a
  window of 1280 x 720. Force level 0. **What happens to them?**

<details>
<summary>Check your answers</summary>

The shadows, the objects and the understory's two passes grow with the plants. The sky and
the terrain change much less.

Without the objects four of them are gone: shadows, planting, objects and the understory's
drawing. What is left there is the price of the marks. The sky is Chapter 38's again, and so
is the terrain, but for the soil of the woods: that costs about 0.1 ms.

At level 0 even the balls far away become whole trees. In Wood that makes about 9 M, twelve
times as many, and most of them are smaller than a pixel.

</details>

### What may it cost?

The guide aims at a laptop with an RTX 4060, at 1920 x 1080 with four samples, and 60 frames
in a second.

**Work it out:** how long may a whole frame take? If the plants and objects had 3.0 ms of it
and their shadows 2.5 ms, how much would be left for everything else?

<details>
<summary>Check your answer</summary>

1,000 / 60 = 16.7 ms. 11.2 ms would be left, for the island, the sky, the window, and for
all that later chapters bring.

The 5.5 ms are a plan, and no measurement. A plan says when to stop adding, and when to
start cutting.

</details>

And if it is too much? These are the switches that you have, those first that save much and
spoil little:

| What to change | Which time should fall | What you lose |
| --- | --- | --- |
| **Stand-ins from** 66 → 45 → 30 m | shadows | holes in the shadows farther away |
| **LOD0 casts LOD1** | shadows | the near shadows get coarser |
| The filter radius in the window "Shadows", 1 → 0 | all that is lit: terrain, objects, understory | soft edges of shadows |
| **Reach** 80 → 40 m | planting, understory | small plants far away |
| **LOD bias** 1.0 → 0.8 → 0.65 | objects, shadows, understory | every plant is a level coarser sooner |
| Shadow distance 250 → 150 m, cascades 4 → 3 | shadows | shadows far away |
| **Alpha to coverage** | objects | soft leaves |

<a id="ch39-make-the-performance-claim-falsifiable"></a>

### Attempt CH39-make-the-performance-claim-falsifiable: one change, and what it saves

Take one row of the table, and find out whether it is true on your graphics card.

- Before you touch anything, write down which of the six times will fall, and about by how
  much. Write down, too, what will look worse.
- Measure: Release, one place, one size of the window, one number of samples. Write down all
  six times, and both counts of triangles.
- Change this one thing, and nothing else. Measure again.
- Change it back, and measure a third time.

**Acceptance:** the third measurement agrees with the first. If it does not, your numbers
move by themselves, and the second one says nothing. Then you can say whether you were
right, and if not, why.

**Transfer:** suppose the buffers were larger, and the understory reached 160 m in place of
80. How much more work would the planting be? And the drawing?

<details>
<summary>Hint 1: numbers that move by themselves</summary>

A graphics card changes its clock with its load and its heat. So wait, and look at each
number for a few seconds. A laptop needs its charger.

</details>

<details>
<summary>Hint 2: where to stand</summary>

At a place where the thing that you change matters. The shadows of plants cost most where
many stand near you.

</details>

<details>
<summary>Hint 3: a second witness</summary>

A count of triangles does not depend on the card or its clock. If a time falls and the count
does not, ask where it comes from.

</details>

<details>
<summary>Worked solution: how such a note can look</summary>

> *Forest floor, 1280 x 720, 4x, Release. I turn on **LOD0 casts LOD1**. Shadows should
>fall: near oaks cast 3,938 triangles in place of 13,806, four times each. The other five
>times should stay. The near shadows will get coarser.*  *Triangles of the casters: 0.82 M
>before, 0.32 M after, 0.82 M again. Triangles of the objects: 0.98 M all three times.*
>*Shadows: ... ms before, ... ms after, ... ms again.*

The triangles will be the same for you. The times are your own. If the shadows do not fall
as much as the triangles, then triangles were not all that they cost: every leaf's picture
is read, and four maps are filled.

**The transfer.** Planting: four times as much. The area grows with the square of the reach,
and every cell is asked. Drawing: less than four times. What comes on top is far away,
small, and LOD1.

</details>

---

## If something goes wrong

| What you see | Why |
| --- | --- |
| The old trees, and "No plants: ..." in the log | A file is missing in `Assets/Scenes/Horizon/Plants/`, or the `Assets` folder beside the program is an old one (Chapter 13, section 6) |
| Blue-grey squares after section 3 | `IsPlantMaterial` is wrong, so the plants still go through the flat pipeline |
| Dark squares that nobody cuts out, and "Texture ... not found" in the log | A picture is missing in `Plants/Textures/` |
| A picture of 131 bytes | It is only a pointer of Git LFS (section 2) |
| No plants at all, and no message | A pipeline that does not compare with `GREATER` (section 3) |
| A message about set 0 after a plant | Set 0 is not bound again when the pipelines change families (section 3) |
| Crowns with dark leaves on the sunny side | A leaf's normal is turned round: `FLAT_LEAF` is missing (section 3) |
| No demo, and "The leaf pipelines need ..." | Your graphics card allows fewer samplers than the layout has (section 3) |
| Bare trunks as shadows far away | `ShapeCasters` is not called, or **Stand-ins from** is larger than the reach of the shadows (section 4) |
| Leaves that are bluer far away than near you, or pink | A picture goes to the graphics card without `withLeafColorUnderneath`, or the pink is still in it (section 6) |
| **Overdraw** dim and flat | The counting pipeline writes depth (section 7) |
| **Overdraw** pale all over | The colour is not cleared (section 7) |
| You change `Understory.glsl`, and nothing changes on the screen | The build does not know the file: run `GenerateProjects.bat`, and build again (section 8) |
| Flowers on the beach | The map of materials is missing. Then all ground counts as grass (Chapter 38) |
| No numbers below **Reach** | The pass is not recorded, or `ReadCounts` is not called |
| Small plants that float or sink on hills | The pass got other push constants than the terrain (section 9) |
| Ferns that flicker when you turn | The pass got the camera or the view of another frame (section 9) |
| Soil whose edge runs in steps of 8 m | The terrain's shader still asks `forestDensity` (section 10) |
| Times that never move | One of the seven marks is missing in some frames (section 11) |

## Exit check

- [ ] **Wood**, 4x: leaves with soft edges, no two trees alike, shadows with holes near you,
      and solid ovals from 66 m on. **Leaf-card trees** off: Chapter 37's wood, at the same
      places.
- [ ] The walls of leaves, sky off, 1x: with **Mip fix** those at 50, 100 and 200 m are
      equally dense, and each row has one green. (The pine's at 200 m may be thinner.)
- [ ] The log has six lines with *k*, and the oak's begins with 25.6 %.
- [ ] **Overdraw**: orange crowns, olive trunks, and black ground.
- [ ] **Show understory**: teal at Stream, yellow at Meadow, brown at the foot of the Cliff,
      and nothing at Shore.
- [ ] Stream, with a reach of 80 m: `fern 105+275  flower 1+62`, `bush 0+0`, give or take
      one, in a window of 1280 x 720.
- [ ] **Leaf-card trees** and **Understory** off: the picture is Chapter 38's, but for the
      ground in the woods.
- [ ] The validation layer is quiet in all of this, at 1x and at 4x, and when you change the
      size of the window. And it is not quiet when you take out barrier (c).

## Where to go from here

None of this is built here:

- **Light through leaves.** A leaf with the sun behind it glows, as a blade of grass does
  (Chapter 27, section 7). That is [page 3 of Chapter 40](ForestsLeavesThatGlow.md).
- **Shadows of the small plants.** Chapter 17 lets a demo add casters of its own.
- **Culling the trees on the graphics card**, as the understory is.
- **A depth pass for leaves first**, and then only the pixels that are left are lit. It
  helps when **Overdraw** is what costs.
- **More seeds** for each kind, and the seasons.

Chapter 40 lets the wood go on to the horizon. Before it, the engine has to learn a few
things from this chapter: steps 1 to 3 of the next page.

The trunks are still printed: their furrows look the same wherever the sun stands. Chapter 15,
[section 19](MaterialsTheHeightsInAPicture.md#19-the-islands-trees), gives them bumps, in some sixty lines. It needs
the rest of that page, and nothing after it needs them.

The brown lines on the ground are the beds of streams, and they end in the meadows. [Chapter 67](67-Where-The-Water-Runs.md)
finds out where the rain runs from there, and draws a second map, on which every brook reaches the
sea. It needs this chapter, about 130 lines and no Vulkan, and nothing after it needs it.

Next, before Chapter 40: [Renderer convergence](RendererConvergence.md)

---

## Sources

[Concept sources](ConceptSources.md#far-view-composition-and-optional-continuations) says where each idea of this chapter comes from.

- Daniel Greenheck, *EZ-Tree*, <https://github.com/dgreenheck/ez-tree>, commit
  `dcf309bd86bd521083d9c70f01f2de45fdc7c457`, MIT licence: the growth, the
  leaf cards and their levels (`src/lib/tree.js`, `options.js`), the oak, pine
  and bush presets, and the oak, pine and ash leaf pictures.
- *Vulkan 1.4 specification*: "Clear Commands" (`vkCmdUpdateBuffer`),
  "Synchronization" (`VK_PIPELINE_STAGE_2_CLEAR_BIT`,
  `VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT`), "Fixed-Function Vertex
  Processing" (`VK_VERTEX_INPUT_RATE_INSTANCE`), and "Multisample Coverage"
  (alpha to coverage).
- *The OpenGL Shading Language 4.50*, section 8.9 "Texture Functions": outside
  a fragment shader, an implicit level of detail is level 0.
- Olinde Rodrigues, 1840, for the rotation about an axis; Chapter 10 has it as
  a matrix.
- NVIDIA, *GPU Gems 3*, chapter 4, "Next-Generation SpeedTree Rendering",
  <https://developer.nvidia.com/gpugems/gpugems3/part-i-geometry/chapter-4-next-generation-speedtree-rendering>:
  alpha to coverage on leaves that lie behind each other (section 6).

## Appendix — the plants script

`Assets/Scenes/make_horizon_plants.py` has grown the five plants and drawn four of the
pictures. It is plain Python 3 with nothing but the standard library, 1,355 lines long, and it
begins with EZ-Tree's licence. You do not need it for this chapter. To play with it, run it
in `Assets/Scenes/`:

```text
python make_horizon_plants.py [--bare] [--no-crop] [--flip-v] [--black-fill] [--no-pictures]
```

| Flag | What it does | Section |
| --- | --- | --- |
| `--bare` | branches without leaves | 1 |
| `--no-crop` | every card as wide as its whole picture | 2 |
| `--flip-v` | every picture upside down | 2 |
| `--black-fill` | black where the fern's and the flower's pictures are clear. `withLeafColorUnderneath` takes it out again (section 6) | 8 |
| `--no-pictures` | only the shapes: the pictures stay as they are, and it takes seconds in place of half a minute | - |

It writes over the files in `Horizon/Plants/`. Without a flag it writes the ones that came
with the guide.

<details>
<summary>What the file holds, in its order</summary>

| Part | Functions | What they do | Section |
| --- | --- | --- | --- |
| Vectors, and a frame that turns | `add`, `sub`, `scale`, `dot`, `cross`, `mix`, `normalize`, `rotate`, `Frame` | the vector helpers; Rodrigues' rotation; a branch's three unit vectors, and their turns | 1 |
| Growing | `Skeleton`, `grow`, `along`, `spread`, `children`, `leaf_size`, `leaves` | every random number is drawn here, so all three levels of a plant share one skeleton; a point part-way along a branch; where children and leaves leave a branch, turned by the golden angle | 1 |
| Wood | `Limb`, `nearest`, `way_out`, `between`, `grown_wood`, `lay_bark`, `bark_v` | how thick a branch is for the leaves that it carries; where it comes out of the one that carries it; bark laid round a branch in metres, without a seam | 1, 2 |
| Meshing | `Mesh`, `kept`, `tube`, `swelling`, `through`, `heading`, `bark`, `ribbon`, `card`, `ellipsoid`, `cone` | the mesh a level is made of; every `stride`th section; a stem as a ring of points a section; a branch in its bark, with the foot of a trunk, and the collar where a branch leaves it; a frond or a blade; a leaf card; the stand-ins' ball and cones | 1, 2, 8 |
| Levels | `percentile`, `crown_box`, `crowned`, `mesh_level`, `proxy`, `build` | the crown's box and its normal; LOD0 and LOD1 from a level's detail; LOD2, the stand-in; the whole of one plant | 2 |
| Pictures | `write_png`, `segment_distance`, `paint`, `fern_picture`, `flower_picture` | the PNG writer; the fern's frond and the flower's head painted from strokes, alpha falling to 0 over two texels, every clear texel filled with the leaf's mean colour | 8 |
| Bark, painted | `noise`, `crests`, `blur`, `relief`, `oak_bark`, `pine_bark`, `few_colours`, `write_bark` | a height of ridges and furrows first, and from it the colour: dark in the depth, pale on the ridges, as if light came from everywhere | 3 |
| Writing | `number`, `material_text`, `mesh_text`, `write` | the USD text: materials with their picture and tint, meshes with normals and texture coordinates, one subset per material | 2 |
| The plants | `OAK`, `PINE`, `BUSH`, `FERN`, `FLOWER`, `PLANTS` | the tables of numbers for each plant: its levels of branches, leaves, crop, tint, far colour, stand-in and detail per level, EZ-Tree's presets cut down where noted | 1, 2, 8 |
| `main` | `sha256`, `main` | grows and writes each plant, draws the four pictures, checks that every card's t is 0 at its base, and prints a SHA-256 for each file | 2 |

</details>
