# 27 — Grass III: The Look

**Goal:** the meadow of Chapter 26 has enough blades, but they look like cut green paper. Now
it becomes grass. It grows in tufts and leans in gusts. It glows when the sun stands low
behind it, it throws a shadow, and it makes way for a ball. Every section begins with
something that looks wrong, finds out why, and repairs it with a few lines of shader.
Each section is one idea, and each is a slider or a toggle you can see.

![The finished grass at eye height, with the two grey stones and the red ball. Olive-green blades grow in clumps of shared height and color, many with paler dry tips and small white highlights, and lean the same way. At the far left the field ends in a line of tufts against smooth, brighter green hills.](images/27-grass-goal.jpg)

(The picture is from the finished engine. Chapter 48 has changed the light on its blades a
little, and there the blades throw shadows of their own.)

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, in section 1 | Something that blades have in common | Fields |
| 2, in section 1 | A place for each tuft | Tufts, and a new fault |
| 3, in section 1 | The numbers of this chapter, and the first sliders | From a carpet to a comb |
| 4, in section 1 | Blades that move together | Ground between the tufts |
| 5, end of section 1 | Four numbers that every blade keeps | No two greens are alike |
| 6, in section 2 | A direction, and a motion | It moves |
| 7, in section 2 | A pattern that comes out of a function | Gusts, in false colors |
| 8, end of section 2 | An answer to the wind | Waves run over the hills |
| 9, end of section 3 | A push to the side | A fuller meadow |
| 10, end of section 4 | A smallest width | The distance calms down |
| 11, end of section 5 | A normal that leans | Blades that look round |
| 12, end of section 6 | The part of the ground | Green hills, as far as the ground goes |
| 13, in section 7 | Less light at the feet | Depth |
| 14, in section 7 | Another way for the light | A glow, against the sun |
| 15, end of section 7 | A highlight, in two models | Flashes |
| 16, in section 8 | Something that stands in for the grass | A roof |
| 17, end of section 8 | A pattern of 16 numbers | Shade |
| 18, end of section 9 | A ball, and what it does | The grass makes way |

**ROADMAP:** step 21+. It is the demo of Chapters 25 and 26, in
`Source/PillowFort/Demos/Grass/` and `Shaders/Grass/`.

**Module:** `pf::demos::grass`. There are three new shaders, `Noise.glsl`,
`GrassShadow.vert.glsl` and `GrassShadow.frag.glsl`, and one header, `GrassBounds.h`. Nothing
outside of the demo's two folders changes.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter) lists what is
taught here: a plane that is divided among points, and the mean of two directions (section 1);
a smooth pattern out of random slopes (section 2); a push in view space (section 3); from
metres to pixels (section 4); light that goes through a thin thing (section 7).

**Prerequisites:** Chapter 26, built and running. Its Part 2 is not needed. Where this chapter
meets it, the text says what you leave out. From earlier chapters:

- [Chapter 10, section 1](10-Cameras-And-Depth.md#1-four-spaces-and-the-one-you-already-know): view space. [Section 2](10-Cameras-And-Depth.md#2-the-projection-built-by-hand): the number `[1][1]` of the projection.
- [Chapter 11, section 4](11-Meshes.md#4-meshes-from-a-formula): `makeUvSphere`. [Section 13](11-Meshes.md#13-how-normals-move-the-normal-matrix): a rotation is undone by its transpose.
- [Chapter 15's section 9](MaterialsShadingAndTangents.md#9-shading-three-brdfs-side-by-side): the three shading models. Its [section 11](MaterialsShadingAndTangents.md#11-the-mesh-shaders-rewritten): `discard`.
- [Chapter 16, section 5](16-Lights.md#5-forward-shading-one-loop-over-the-lights): `lightIrradiance`, and `smoothstep`.
- Chapter 17: a pipeline that only writes depth ([section 4](17-Shadows.md#4-a-pipeline-that-only-writes-depth)) and its depth bias ([section 9](17-Shadows.md#9-shadow-acne-peter-panning-and-bias)); the
  second callback of the shadow pass ([section 5](17-Shadows.md#5-recording-the-shadow-pass-and-its-two-barriers)); a filter that asks several times ([section
  10](17-Shadows.md#10-hard-edges-and-filtering-them)); a map that moves in whole texels ([section 12](17-Shadows.md#12-shimmering-and-holding-the-shadow-still)).
- Chapter 18: alpha-to-coverage ([section 8](18-Anti-Aliasing.md#8-alpha-to-coverage-for-cutouts)), and what four samples cannot do ([section 9](18-Anti-Aliasing.md#9-what-msaa-cannot-fix)).
- [Chapter 21, section 3](21-GPU-Particles.md#3-the-passes): `pcgHash` and `randomFloat`.

Sections 2, 4 and 8 add files, so rerun `GenerateProjects.bat` there.

---

## What is wrong with this meadow

Start the program of Chapter 26 with `--demo Grass --msaa 4` (Chapter 18, section 3), and start
it like this all through the chapter. (After every build it is a new program, and all sliders are
back at their first values.) Now look around. Stand still for a while. Walk, with your eyes on the
horizon. Rise with **E** to about 12 m, and look down. Then open **Sun** and let it stand low in
front of you: elevation 12°, azimuth 0°. **Make a list** of what does not look like grass.

<details>
<summary>Check your list</summary>

| What is wrong | Repaired in |
| --- | --- |
| It is a carpet: every square metre is like the next | section 1 |
| All of it is the same green | section 1 |
| Nothing moves | section 2 |
| Many blades are only a line, because they turn their edge to you | section 3 |
| Far away the blades fall apart into dots, and these flicker when you walk | section 4 |
| Each blade is flat, like cut out of paper | section 5 |
| The meadow has an end. Behind it are brown hills | section 6 |
| As much light falls on the feet of the blades as on their tips. Against the sun all is dark, and nowhere does it shine | section 7 |
| It throws no shadow | section 8 |
| It does not notice anybody who walks through it | section 9 |

This is the plan of the chapter. Whatever stood on your list and not on this one, keep it in
mind until the end.

</details>

---

<a id="grass-look-wind"></a>

# Part 1 — Clumps and wind (sections 1–2)

## 1. Clumps

From above the meadow is a carpet. Every blade has a direction, a height and a bend of its
own. But where everything is different everywhere, one square metre looks like the next.

Grass grows in tufts. The blades of a tuft come out of one root, and so they have much in
common. They are about equally high, they lean the same way, and they are all fresh or all
dry. The next tuft is a different one. *Ghost of Tsushima* calls these tufts **clumps**, and
so does the code.

### Something in common

Begin with the direction. For now, let all blades in the same square of 1.5 m face the same
way. In `GrassGenerate.comp.glsl`, between the line with `xz` and the one with `root`:

```glsl
    // For now: everything in one square of 1.5 m faces the same way.
    ivec2 square      = ivec2(floor(xz / 1.5));
    uint  squareState = pcgHash(uint(square.x) ^ pcgHash(uint(square.y)));
```

and further down, in place of the line with `rootAndFacing`:

```glsl
    blade.rootAndFacing = vec4(root, randomFloat(squareState) * 6.2831853);   // for now
```

**Work it out:** each blade is made by an invocation of its own, and none of them knows the
others. How do the 225 blades of a square come to agree?

<details>
<summary>Check your answer</summary>

They all ask the same question, and `pcgHash` is a function: it gives the same answer every
time. The question is the number of the square. So all 225 begin the same stream of random
numbers, and take its first number. It is Chapter 26's trick once more, only that a cell is
larger now.

</details>

### Checkpoint 1: fields

Build, and look down from 12 m. The carpet has become a land of light and dark fields. (Where
the blades turn their face to the sun it is light.) **Why would nobody take this for a
meadow?**

<details>
<summary>Check your answer</summary>

The fields lie in rows and columns. All are equally large, and every border runs along X or
along Z. Nothing that grows does this. At the height of your eyes it looks better, because
from there you do not see the rows.

</details>

### The nearest point

The squares are good for something: every blade can find its own without asking anybody. But
they should not be the tufts themselves. So put one **point** into each square, at a place
that chance decides. The point is the middle of a tuft. A blade belongs to the point that is
nearest to it.

> **Jump:** until now a blade belonged to the place where it stands, to its cell or its tile.
> From here on it belongs to something that stands somewhere else. When many points divide a
> plane among them, and each takes everything that is nearer to it than to any other, this is
> called a **Voronoi diagram**. A border lies half way between two points, so all borders are
> straight. But they run in every direction, and no two pieces look alike. Keep in mind that
> nobody stores these points. Each is the answer of a function: you name a square, and a hash
> says where in it the point lies.

**Work it out:** which points does a blade have to compare? Is the one in its own square not
always the nearest?

<details>
<summary>Check your answer</summary>

No. Think of a blade at the left edge of its square, whose point lies far to the right. The
point of the left neighbor may be much nearer. In this meadow that is so for 37 of 100
blades. So a blade asks its own square and the eight around it.

</details>

<a id="ch27-nearest-point"></a>

### Attempt CH27-nearest-point: the middle of a tuft

Write this function in `GrassGenerate.comp.glsl`, above `main`:

```glsl
const float CLUMP_SIZE = 1.5;   // for now: metres
void nearestClump(vec2 xz, out vec2 center, out uint clumpHash);
```

- It goes through nine squares of `CLUMP_SIZE` metres: the one in which `xz` lies, and its
  neighbors.
- The hash of a square is made of its two numbers, as in the three lines from before. But mix
  `0x9E3779B9u` into the second number, with `^`, before you hash it. Then no clump begins with
  the same random numbers as some blade.
- With the hash begins a stream. Its first two numbers say where in the square the point lies.
- `center` gets the nearest of the nine points, in metres, and `clumpHash` the hash of its
  square.
- In `main` the call takes the place of the square's lines. Begin a stream `clumpState` with
  `clumpHash`. Its first number is the direction, for now.

**Acceptance:** on paper: let the squares be 1 m wide. A blade stands at (3.1, 0.5). The
point of its own square is at (3.9, 0.5), the one to the left at (2.8, 0.1). To which does
the blade belong? Then Checkpoint 2.

**Transfer:** can the nearest point lie *outside* of the nine squares?

<details>
<summary>Hint 1: nine squares</summary>

`floor(xz / CLUMP_SIZE)` is the middle one, as an `ivec2`. Two loops from −1 to 1 make the
nine.

</details>

<details>
<summary>Hint 2: the nearest one</summary>

Keep the smallest distance that you have seen so far, and begin with a very large one. You
only compare, so the square of the distance will do: `dot(d, d)` for the arrow `d` from the
point to the blade.

</details>

<details>
<summary>Hint 3: where the point is</summary>

Where the blade is in its cell you know already: the cell, plus two random numbers, times the
size of a cell. Here it is the same.

</details>

<details>
<summary>Worked solution: <code>nearestClump</code></summary>

```glsl
const float CLUMP_SIZE = 1.5;   // for now: metres

// Chapter 27 section 1: choose the nearest centre among nine searched cells.
// One centre per coarse cell, jittered inside it. The fixed search can miss
// closer centres outside this neighborhood; it does not guarantee their rank.
void nearestClump(vec2 xz, out vec2 center, out uint clumpHash)
{
    ivec2 home = ivec2(floor(xz / CLUMP_SIZE));
    float best = 1e30;
    for (int dz = -1; dz <= 1; ++dz)
    {
        for (int dx = -1; dx <= 1; ++dx)
        {
            ivec2 cell  = home + ivec2(dx, dz);
            uint  hash  = pcgHash(uint(cell.x) ^ pcgHash(uint(cell.y) ^ 0x9E3779B9u));
            uint  state = hash;
            vec2  point = (vec2(cell) + vec2(randomFloat(state), randomFloat(state))) * CLUMP_SIZE;
            float d     = dot(xz - point, xz - point);
            if (d < best)
            {
                best      = d;
                center    = point;
                clumpHash = hash;
            }
        }
    }
}
```

In `main`, in place of the three lines about the square:

```glsl
    // For now: everything in one clump faces the same way.
    vec2 clumpCenter;
    uint clumpHash;
    nearestClump(xz, clumpCenter, clumpHash);
    uint clumpState = clumpHash;
```

and in place of the line with `rootAndFacing`:

```glsl
    blade.rootAndFacing = vec4(root, randomFloat(clumpState) * 6.2831853);   // for now
```

On paper it is 0.8 m to the point of its own square, and 0.5 m to the one on the left. So it
belongs to the left one.

**The transfer.** Yes, but hardly ever. The point in your own square may be 1.41 squares
away, a whole diagonal. And if you stand at the left edge, a point two squares to the left
may be only a little more than 1.0 away. In a trial with two million places three got the
wrong one. With 25 squares it would always be right, for nearly three times the work. Nobody
sees the difference.

</details>

### Checkpoint 2: tufts

Build. Seen from above, the rows are gone. Most of the tufts have between 1.3 and 3.2 m², and
each has another shape. Now go down to one of them. **What is wrong with it?**

<details>
<summary>Check your answer</summary>

All of its blades stand exactly parallel, as if somebody had combed it.

</details>

### Part of the way

So a blade should turn towards the direction of its tuft, but not all the way. Let it go 60 %
of it.

**Work it out:** a blade faces 350°, and its tuft 10°. Which direction is in the middle? And
what does `mix(350.0, 10.0, 0.5)` say?

<details>
<summary>Check your answer</summary>

0°. But `mix` says 180°, exactly the other way. An angle begins again after 360°, and `mix`
knows nothing about that.

Two *arrows* do not have this problem. Mix the arrows (sin, cos) of both angles, and ask at
the end which angle the mixture has. That is `atan(x, y)`, with the sine first. Only if the
two arrows point in opposite directions, the mixture can be nothing at all. Then take the
tuft's own angle.

</details>

How far the blade turns is a question for a slider. This chapter brings 27 new values for
the shaders. They stand in a struct on which C++ and the shaders must agree to the byte. So
type them once. What no section has filled in yet is 0. In `GrassTypes.h`, as the last members of
`GrassParameters`:

```c
    /* Chapter 27: the look. What no section has filled in yet is 0. */
    vec4  dryColor;         /* linear rgb (section 1) */
    vec4  windDirection;    /* xy: unit vector the wind blows along, in world xz; zw unused (section 2) */
    vec4  interactor;       /* xyz: a sphere's centre; w: its radius, 0 = none (section 9) */
    float windSpeed;        /* metres per second (section 2) */
    float windStrength;     /* 0..1 (section 2) */
    float gustScale;        /* metres (section 2) */
    float gustLean;         /* in blade heights (section 2) */
    float swayFrequency;    /* hertz (section 2) */
    float swayAmount;       /* in blade heights (section 2) */
    float clumpSize;        /* metres between clump centres */
    float clumpPull;        /* 0..1: how far blades move toward their clump's centre */
    float clumpFacing;      /* 0..1: how far blades turn to face their clump's way */
    float clumpHeight;      /* 0..1: how much clumps differ in height */
    float clumpDryness;     /* 0..1: how far a clump's tips can drift toward dryColor */
    float thicken;          /* 0..1 (section 3) */
    float roundness;        /* 0..1 (section 5) */
    float translucency;     /* section 7 */
    float roughness;        /* 0..1 (section 7) */
    float specular;         /* 0..1 (section 7) */
    float rootOcclusion;    /* 0..1 (section 7) */
    float farBlendStart;    /* metres (section 6) */
    float minimumPixels;    /* pixels (section 4) */
    float viewportHeight;   /* pixels (section 4) */
    float time;             /* seconds (section 2) */
    float impostorHeight;   /* in mean blade heights (section 8) */
    float impostorDensity;  /* 0..1 (section 8) */
    uint  highlightModel;   /* section 7 */
```

and further down, in place of the assert that says 352:

```c
    static_assert(sizeof(GrassParameters) == 496, "GrassParameters layout drifted.");
    static_assert(offsetof(GrassParameters, dryColor) == 352, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, windSpeed) == 400, "GrassParameters alignment drifted.");
```

<details>
<summary>If you have left out Part 2 of Chapter 26</summary>

Then two members are missing before this block, and the name `mat4` for C++. Add them all the
same, or every number behind them is in the wrong place. They stay 0, and nobody reads them:

```c
    using shared::mat4;   /* beside the two other lines that begin with using */
```

```c
    mat4  occlusionViewProjection;  /* below padding4: for Chapter 26 section 9, zero without it */
    vec4  occlusionPyramid;
```

The assert that you replace says 272. And whenever you see `occluded` further down, leave out
this line and what belongs to it.

</details>

**Then the first six numbers go the usual way:** a setting, a line in `WriteFrameBuffers`, a
slider. The lines of `parameters` stand in the order of the struct, or MSVC stops with C7560.

<details>
<summary>Settings, parameters, sliders</summary>

`GrassDemo.h`, at the end of `GrassSettings`:

```cpp
    // Chapter 27
    float     clumpSize         = 1.5f;     // section 1: metres between clump centres
    float     clumpPull         = 0.35f;    // 0..1: how far blades move toward their clump's centre
    float     clumpFacing       = 0.6f;     // 0..1: how far blades turn toward their clump's facing
    float     clumpHeight       = 0.4f;     // 0..1: how much clumps differ in height
    float     clumpDryness      = 0.5f;     // 0..1: how far a clump's tips can turn toward dryColor
    glm::vec3 dryColor   { 0.70f, 0.62f, 0.33f };   // sRGB: straw
```

`GrassDemo.cpp`, at the end of `parameters`:

```cpp
        // Chapter 27.
        .dryColor        = glm::vec4(scene::srgbToLinear(m_settings.dryColor), 1.0f),
        .clumpSize       = m_settings.clumpSize,
        .clumpPull       = m_settings.clumpPull,
        .clumpFacing     = m_settings.clumpFacing,
        .clumpHeight     = m_settings.clumpHeight,
        .clumpDryness    = m_settings.clumpDryness,
```

In the panel, a group below "Generation", and a swatch in the group "Color", below "Tip":

```cpp
        if (ImGui::CollapsingHeader("Clumps"))
        {
            pf::debug_panels::sliderFloat("Clump size (m)", &settings.clumpSize, 0.3f, 6.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
            pf::debug_panels::sliderFloat("Pull to centre", &settings.clumpPull, 0.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
            pf::debug_panels::sliderFloat("Shared facing", &settings.clumpFacing, 0.0f, 1.0f);
            pf::debug_panels::sliderFloat("Height variation", &settings.clumpHeight, 0.0f, 0.9f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
            pf::debug_panels::sliderFloat("Dryness", &settings.clumpDryness, 0.0f, 1.0f);
        }
```

```cpp
            pf::debug_panels::colorEdit3("Dry tip", &settings.dryColor.x);
```

</details>

**And the shader.** The blade's own direction is `randomFloat(state)`, as in Chapter 26. Turn
it `grass.clumpFacing` of the way towards its tuft's. And `grass.clumpSize` takes the place of
the constant.

<details>
<summary>The mean of two directions</summary>

In `main`, below the line with `clumpState`:

```glsl
    float clumpFacing = randomFloat(clumpState) * 6.2831853;
```

above `GrassBlade blade;`:

```glsl
    // Chapter 27 section 1. Facing: the blade's own, turned part of the way toward its clump's.
    float ownFacing = randomFloat(state) * 6.2831853;
    vec2  facingDir = mix(vec2(sin(ownFacing), cos(ownFacing)), vec2(sin(clumpFacing), cos(clumpFacing)), grass.clumpFacing);
    float facing    = dot(facingDir, facingDir) > 1e-6 ? atan(facingDir.x, facingDir.y) : clumpFacing;
```

and in place of the line with `rootAndFacing`:

```glsl
    blade.rootAndFacing = vec4(root, facing);
```

In `nearestClump` `CLUMP_SIZE` stands twice. Both times it becomes `grass.clumpSize`, and the
constant goes.

</details>

### Checkpoint 3: from a carpet to a comb

Build, open **Clumps**, and pull "Shared facing". At 0 you have the meadow of Chapter 26, and
at 1 the comb. In between it gets interesting. It begins at 0.6. "Clump size" works, too. The
other three do nothing yet.

### Closer together

The blades of a tuft come out of one root. So they stand close together, and between two tufts
there is some ground. Let each blade go towards the middle of its tuft, a random part of the
way, at most `clumpPull`.

**Work it out:** why a random part, and not the same for all?

<details>
<summary>Check your answer</summary>

If each went exactly a third of the way, the tuft would only be a smaller copy of itself, with
a clean empty strip all around. With chance, one goes far and its neighbor hardly moves. The tuft
gets denser towards its middle, and its edge stays ragged.

</details>

And the height: each tuft gets a factor for all of its blades, between `1 - clumpHeight` and
`1 + clumpHeight`. **Write both.** One of them has to stand above the line with `root`. Which
one, and why?

<details>
<summary>A pull, and a height</summary>

The pull. `root` asks the ground how high it is at the place `xz`. If the blade moved after
that, it would keep the height of its old place, and hang in the air or be stuck in the hill.

In place of everything from the comment "For now" to `clumpFacing`:

```glsl
    // Chapter 27 section 1. Clumps: choose the nearest searched centre, move part of the
    // way toward it, and take the clump's height and facing as well as your own. The
    // root's height is found after the move.
    vec2 clumpCenter;
    uint clumpHash;
    nearestClump(xz, clumpCenter, clumpHash);
    xz = mix(xz, clumpCenter, grass.clumpPull * randomFloat(state));

    uint  clumpState     = clumpHash;
    float clumpHeight    = 1.0 + grass.clumpHeight * (2.0 * randomFloat(clumpState) - 1.0);
    float clumpFacing    = randomFloat(clumpState) * 6.2831853;
```

and above the line with `shape.xy *= grow`:

```glsl
    shape.x  *= clumpHeight;   // Chapter 27 section 1
```

(One more random number is taken out of the blade's stream now, so it is another meadow again:
Chapter 26, section 7. And the tuft's stream begins with the same two numbers that have placed
its point. So a tuft whose point lies far to the right in its square is also a high one. Nobody
sees that.)

</details>

### A tile lends its blades

In Chapter 26 you made a box that no blade of a tile leaves. The CPU believed two things about
a blade there that are no longer true. **Which two?**

<details>
<summary>Check your answer</summary>

It stands inside of its tile: its tuft may have pulled it out. And it is at most as high as the
panel says: a tall tuft makes it 1.4 times as high.

</details>

<a id="ch27-clumps-and-their-bounds"></a>

### Attempt CH27-clumps-and-their-bounds: a blade outside of its tile

- How far can a root move at most? It goes towards the *nearest* point. Which of the nine is
  never far away? And what does `clumpPull` do with that distance?
- Call it `rootReach`. `CollectTiles` has three places that believe a root is in its tile. Find
  them, and repair each.
- `BladeReach` gets the larger height.

**Acceptance:** on paper: how far with the sliders as they are, and how far with "Clump size"
and "Pull to centre" at their ends? Then look at the panel. From the start, in a window of
1280 × 720, it says 184 tiles in place of 162. (In the picture there is nothing to see. From
there not one blade was missing before the repair, and with both sliders at their ends 79 of
103,000. It is the kind of mistake that you have to find on paper.)

**Transfer:** set both sliders to their ends, and read off the number of tiles. What does this
safety cost?

<details>
<summary>Hint 1: how far</summary>

The point in the blade's own square is at most a diagonal away, and that is √2 times
`clumpSize`. If another point is chosen, it is nearer still.

</details>

<details>
<summary>Hint 2: three places</summary>

Which tiles do the loops look at? How far away is a tile? How large is its box?

</details>

<details>
<summary>Hint 3: with the blade or without it</summary>

The shader measures the distance to the *root*. So the loops and the distance need `rootReach`
alone. The box has to hold the whole blade, so it needs both.

</details>

<details>
<summary>Worked solution: <code>rootReach</code></summary>

```cpp
float GrassDemo::BladeReach() const
{
    return m_settings.shapeMax.x * (1.0f + m_settings.clumpHeight) + m_settings.shapeMax.y;
}
```

In `CollectTiles`, in place of everything from the comment about the box to `lastZ`:

```cpp
    // Every blade of a tile fits in this box. Its root was somewhere in the square before its
    // clump pulled it, and is no farther from there than rootReach (Chapter 27 section 1).
    // Nothing of a blade is farther from its root than BladeReach. So: the square grown by
    // both, from the lowest the ground can be to the highest.
    const float rootReach  = std::sqrt(2.0f) * std::abs(m_settings.clumpSize * m_settings.clumpPull);
    const float bladeReach = BladeReach();
    const float totalReach = rootReach + bladeReach;
    const float low        = -m_settings.terrainAmplitude - bladeReach;
    const float high       =  m_settings.terrainAmplitude + bladeReach;
    const float reach      = m_settings.maxDistance;
    const float candidates = reach + rootReach;
    const int firstX = static_cast<int>(std::floor((cullPosition.x - candidates) / TILE_SIZE));
    const int lastX  = static_cast<int>(std::floor((cullPosition.x + candidates) / TILE_SIZE));
    const int firstZ = static_cast<int>(std::floor((cullPosition.z - candidates) / TILE_SIZE));
    const int lastZ  = static_cast<int>(std::floor((cullPosition.z + candidates) / TILE_SIZE));
```

and in the loops, in place of everything from `box` to the end of the `if` with the
`continue`:

```cpp
            const scene::Aabb box{
                .min = { squareMin.x - totalReach, low, squareMin.y - totalReach },
                .max = { squareMax.x + totalReach, high, squareMax.y + totalReach },
            };
            // The nearest place to the camera, on the ground plane, where a root of this tile can be.
            const glm::vec2 camera{ cullPosition.x, cullPosition.z };
            const glm::vec2 nearest = glm::clamp(camera, squareMin - glm::vec2(rootReach), squareMax + glm::vec2(rootReach));
            if (glm::distance(nearest, camera) > reach || !scene::intersects(cullFrustum, box)) { continue; }
```

On paper: √2 · 1.5 · 0.35 = 0.74 m, and √2 · 6 · 1 = 8.49 m. One of the three alone is not
enough. A tile that the loops do not look at is never asked for its distance or its box.

**The transfer.** 346 tiles, and more than half a million blades to try. The shader throws
nearly all of the additional ones away. In truth no blade of this meadow moves farther than
about 6 m, but 8.49 is what you can prove. A bound that is too careful is not seen in the
picture. It is seen in the time.

</details>

### Checkpoint 4: ground between the tufts

Build. Here and there bare ground looks through. Pull "Pull to centre" to 1, and the meadow is
made of separate bunches. "Height variation" makes some of them taller than others.

If blades hang in the air on a slope, `root` is made before the pull.

### No two greens

All of it is still one green. Two things are missing. Each blade is a little lighter or darker
than the one beside it. And some tufts are dry, so that their tips have the color of straw.

**Work it out:** both need a random number. Which one is the blade's own, and which belongs to
the tuft? What would it look like the other way round?

<details>
<summary>Check your answer</summary>

Light and dark is the blade's own, and dry the tuft's. Drought comes to a root, and so to all
of its blades. The other way round there would be single straw-colored blades strewn all over
the meadow, like confetti, and every tuft would be as even as a painted patch.

</details>

The fragment shader needs these numbers, and the wind will need some, too. So every blade
carries four more with it. In `GrassTypes.h`, as the last member of `GrassBlade`, and in place
of its assert:

```c
    vec4 variation;       /* Chapter 27. x: the blade's own random number, 0..1; y: gust strength
                             where it stands, 0..1; z: its clump's dryness, 0..1; w: its clump's
                             random number, 0..1 */
```

```c
    static_assert(sizeof(GrassBlade) == 48, "GrassBlade layout drifted.");
```

A blade is 48 bytes now, and the large buffer grows from 26 to 38 MB.

**Write it:**

- The generation pass takes two more numbers out of the tuft's stream, `clumpDryness` (from 0
  to `grass.clumpDryness`) and `clumpVariation` (from 0 to 1), and one more out of the blade's.
  With 0 for the gust they go into `blade.variation`.
- The vertex shader hands `x`, `y` and `z` on to the pixels as `bladeData`, a `vec4` at
  location 6. (Location 5 waits for section 5.) Its `w` is 1, until section 4.
- The fragment shader mixes the tip's color with `grass.dryColor`, by the dryness. Then it
  makes the whole blade lighter or darker: 0.85 times for a random number of 0, 1.15 times for
  1.

You may also want to see what is one tuft and what is not. This chapter brings four new views,
so enter all of them at once. In the view `Clumps` each tuft has a color of its own, without
any light on it. The other three wait for their sections.

<details>
<summary>Four numbers on their way</summary>

`GrassGenerate.comp.glsl`, below the line that makes `clumpFacing`, and below the one with
`blade.shape`:

```glsl
    float clumpDryness   = randomFloat(clumpState) * grass.clumpDryness;
    float clumpVariation = randomFloat(clumpState);
```

```glsl
    blade.variation     = vec4(randomFloat(state), 0.0, clumpDryness, clumpVariation);   // y: section 2
```

`Grass.vert.glsl`, below `debugColor` among the outputs, and in `main` below the line with
`bladeSide`:

```glsl
layout(location = 6) out vec4  bladeData;      // x: the blade's random number, y: gust, z: dryness, w: coverage
```

```glsl
    bladeData       = vec4(blade.variation.xyz, 1.0);
```

`Grass.frag.glsl`, below `debugColor` among the inputs, and in place of the line that makes
`albedo`:

```glsl
layout(location = 6) in  vec4  bladeData;
```

```glsl
    // Root to tip, each blade a little lighter or darker, and dry clumps' tips
    // drifting toward straw (section 1). Less light reaches the root (section 7).
    vec3  tip       = mix(grass.tipColor.rgb, grass.dryColor.rgb, bladeData.z);
    vec3  albedo    = mix(grass.rootColor.rgb, tip, bladeT) * (0.85 + 0.3 * bladeData.x);
```

The views: in `GrassTypes.h`, below `GRASS_VIEW_TILES`:

```c
#define GRASS_VIEW_CLUMPS   5u   /* Chapter 27: a color per clump */
#define GRASS_VIEW_WIND     6u   /* Chapter 27: gust strength, blue calm to red */
#define GRASS_VIEW_EDGE_ON  7u   /* Chapter 27: section 3 */
#define GRASS_VIEW_COVERAGE 8u   /* Chapter 27: section 4 */
```

In the panel, in place of the line with "View":

```cpp
            ImGui::Combo("View", &settings.debugView,
                         "Shaded\0Strip\0Normals\0LOD\0Tiles\0Clumps\0Wind\0Edge-on\0Coverage\0");
```

In `Grass.vert.glsl`, between the colors for the tiles and the `else`:

```glsl
    else if (grass.debugView == GRASS_VIEW_CLUMPS)
    {
        uint hash  = pcgHash(uint(blade.variation.w * 16777215.0));
        debugColor = vec3(hash & 255u, (hash >> 8) & 255u, (hash >> 16) & 255u) / 255.0;
    }
```

And in `Grass.frag.glsl`, below the view of the normals:

```glsl
    if (grass.debugView >= GRASS_VIEW_CLUMPS)   // clumps, wind, edge-on: unlit, to read the numbers
    {
        outColor = vec4(debugColor, 1.0);
        return;
    }
```

(A tuft's number is made into a whole number again, of 24 bits, and hashed once more. Each
of the three colors takes 8 bits of that.)

</details>

### Checkpoint 5: fresh and dry

Build. Some tufts are fresh and others yellow, and inside of each no blade is quite like the
next. Set **View** to `Clumps` and look down. The borders between the tufts are straight lines
in every direction. That is what your points have made.

Compare it with the picture that you began with. Until now you have not changed how many blades
there are, or how one is drawn. You have only let them have something in common.

---

## 2. Wind

Nothing moves. And wind is something that one does not see, except in what it does: a blade
leans over and comes back, and waves run across the hill.

### Where to

The panel gets one angle for the direction in which the wind blows. It works like the azimuth
of the sun: 0° is straight ahead, along −Z, and it turns to the right, so 90° is +X.

**Work it out:** which arrow (x, z) belongs to 0°, which to 90°, and which to an angle *a*?
And which of the four points of a blade's curve may the wind move? Think of the foot, and of
how the blade comes out of the ground.

<details>
<summary>Check your answers</summary>

(0, −1), then (1, 0), and (sin *a*, −cos *a*). Its length is always 1.

`P0` is the foot, so it stays. `P1` stays, too. It says in which direction the blade leaves
the ground, and if it moved, the blade would tip over like a stick. The wind bends the upper
half: it moves `P2`, and it moves `P3`, the tip, twice as far.

</details>

Begin with a **sway**. The tip goes to and fro, `swayFrequency` times in a second, and
`swayAmount` times its own height to each side.

**Write it.** The numbers of this section go the usual way. Only two of them are more than a
copy: the direction becomes an arrow, and the time is `m_time`. Then comes `applyWind`, in
`Grass.vert.glsl` above `main`:

```glsl
void applyWind(inout BladeCurve curve, GrassBlade blade);
```

It moves two points of the curve, and `main` calls it right after `bladeCurve`.

<details>
<summary>The wind's numbers, and a sway</summary>

`GrassDemo.h`, at the end of `GrassSettings`:

```cpp
    float     windAngle         = 20.0f;    // section 2: degrees, turning from -Z toward +X, where the wind blows to
    float     windSpeed         = 3.0f;     // metres per second the gusts travel
    float     windStrength      = 0.6f;     // 0..1
    float     gustScale         = 15.0f;    // metres across one gust
    float     gustLean          = 0.35f;    // how far a full gust leans a blade, in blade heights
    float     swayFrequency     = 0.8f;     // hertz
    float     swayAmount        = 0.06f;    // in blade heights
```

In `WriteFrameBuffers`, below `sunTravel`:

```cpp
    const float     windAngle = glm::radians(m_settings.windAngle);   // the sun's azimuth convention
```

in `parameters`, below `.dryColor`, and as the last line:

```cpp
        .windDirection   = { std::sin(windAngle), -std::cos(windAngle), 0.0f, 0.0f },
        .windSpeed       = m_settings.windSpeed,
        .windStrength    = m_settings.windStrength,
        .gustScale       = m_settings.gustScale,
        .gustLean        = m_settings.gustLean,
        .swayFrequency   = m_settings.swayFrequency,
        .swayAmount      = m_settings.swayAmount,
```

```cpp
        .time            = m_time,
```

In the panel, below the group "Clumps":

```cpp
        if (ImGui::CollapsingHeader("Wind"))
        {
            pf::debug_panels::sliderFloat("Blows toward", &settings.windAngle, 0.0f, 360.0f, "%.0f deg");
            pf::debug_panels::sliderFloat("Strength", &settings.windStrength, 0.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
            pf::debug_panels::sliderFloat("Gust speed (m/s)", &settings.windSpeed, 0.0f, 15.0f);
            pf::debug_panels::sliderFloat("Gust size (m)", &settings.gustScale, 2.0f, 60.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
            pf::debug_panels::sliderFloat("Gust lean", &settings.gustLean, 0.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
            pf::debug_panels::sliderFloat("Sway (Hz)", &settings.swayFrequency, 0.0f, 3.0f);
            pf::debug_panels::sliderFloat("Sway amount", &settings.swayAmount, 0.0f, 0.3f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        }
```

And the shader:

```glsl
// Section 2. For now: the upper control points sway to and fro.
void applyWind(inout BladeCurve curve, GrassBlade blade)
{
    float height   = blade.shape.x;
    vec3  downwind = vec3(grass.windDirection.x, 0.0, grass.windDirection.y);

    float phase = 6.2831853 * grass.swayFrequency * grass.time;
    float lean  = sin(phase) * grass.swayAmount;

    curve.p2 += downwind * height * lean * 0.5;
    curve.p3 += downwind * height * lean;
}
```

```glsl
    BladeCurve curve = bladeCurve(blade);
    applyWind(curve, blade);          // section 2
```

</details>

Build, open **Wind**, and set "Sway amount" to 0.3. **What is wrong?**

<details>
<summary>What you see</summary>

The whole meadow nods in step, like people at a concert. Every blade has the same sine of the
same time.

</details>

**Repair it** with a number that every blade has already. It should decide where in its swing
the blade begins.

<details>
<summary>One word more</summary>

`blade.variation.x`, its own random number. From 0 to 1 is one whole swing:

```glsl
    // Every blade sways on its own phase, so neighbours never move in step.
    float phase = 6.2831853 * (blade.variation.x + grass.swayFrequency * grass.time);
```

</details>

### Checkpoint 6: each for itself

Build, and set the amount to 0.3 once more. Every blade sways, and no two neighbors do the same.
Then take 0.06, with which it begins. Even without a gust a meadow is never quite still.

### A gust is a place

Now the grass moves as if a fan stood beside it, everywhere the same. In nature the wind is
strong here and weak there, and these places travel. A gust is not a moment. It is a place
that comes along.

So you need a number for every place in the world. It should be large in some regions and
small in others, change smoothly in between, and never repeat. A picture could hold such
numbers, but a picture has an end. A function has none.

> **Jump:** a hash gives every place a number that has nothing to do with the one beside it.
> That is too rough for wind. **Gradient noise**, which Ken Perlin invented, is smooth. Lay a
> grid over the world, and put an arrow of length 1 at each of its corners, in a random
> direction. Each arrow makes a slope. At its own corner the slope is at height 0. It goes up
> in the direction of the arrow, and down against it. At any place four corners have an
> opinion about the height there. Mix the four, the nearer corner more. What comes out goes
> up and down softly, and its hills are about as wide as a square of the grid. Keep in mind
> that at a corner itself the height is always 0. Only the slopes there are a matter of
> chance.

**Work it out** on a line, with two corners, at *x* = 0 and *x* = 1. The slope of the left one
is +1, and that of the right one −1. How high does each of them say it is at *x* = 0.5? What
is the mixture? And what if both slopes are +1?

<details>
<summary>Check your answers</summary>

The left one says +1 · (0.5 − 0) = 0.5, and the right one −1 · (0.5 − 1) = 0.5, too. So there
is a hill of 0.5 between them. With two slopes of +1 they say 0.5 and −0.5, and the mixture is
0. Behind the left corner it goes up, then down through 0 in the middle, and it comes to the
right corner from below.

![Gradient noise on one cell, from x = 0 to 1. With gradients +1 and -1 the two ramps, +1 × (x - 0) and -1 × (x - 1), are both 0.5 at x = 0.5, and the noise is a hump of 0.5 between the points. With +1 and +1 the ramps give +0.5 and -0.5 there and cancel, so the noise crosses zero: a hump, then a dip.](images/gradient-noise-in-one-dimension.svg)

</details>

<a id="ch27-gradient-noise"></a>

### Attempt CH27-gradient-noise: a height out of four arrows

`Shaders/Grass/Noise.glsl` is a new file. The arrows are in it already. They come out of a
hash, like everything that is a matter of chance:

```glsl
// Shaders/Grass/Noise.glsl - two-dimensional gradient noise ("Perlin noise"), Chapter 27.
// Include Random.glsl first: the gradients come from pcgHash.
#ifndef PF_GRASS_NOISE_GLSL
#define PF_GRASS_NOISE_GLSL

// A random unit vector for each integer lattice point, the same every time.
vec2 latticeGradient(ivec2 point)
{
    uint  hash  = pcgHash(uint(point.x) ^ pcgHash(uint(point.y)));
    float angle = float(hash) * (6.2831853 / 4294967296.0);
    return vec2(cos(angle), sin(angle));
}

float gradientNoise(vec2 p);   // yours: write its body here

#endif
```

Write `gradientNoise`. It gets a place in squares of the grid, so its corners are at whole
numbers.

- In which square is `p`, and where in it?
- Each of the four corners says how high it is: the dot product of its arrow and the way from
  the corner to `p`.
- Mix the two on the left with the two on the right, and then below with above. Do not mix by
  the plain place `f` in the square. Take `u` = 6f⁵ − 15f⁴ + 10f³. Like `smoothstep` it goes
  from 0 to 1 and is flat at both ends.

**Acceptance:** on paper: how high is it at a corner? How high in the middle of a square whose
four arrows all point to +X? And if the two on the left point to +X, and the two on the right
to −X?

**Transfer:** how high can it get, and where?

<details>
<summary>Hint 1: which corner is which</summary>

`floor(p)` is one corner, as an `ivec2`. The others are one farther in x, in z, or in both.

</details>

<details>
<summary>Hint 2: the way to <code>p</code></summary>

`fract(p)` is the way from the first corner. From the corner at (1, 0) it is `fract(p)` minus
(1, 0).

</details>

<details>
<summary>Hint 3: three times <code>mix</code></summary>

Two along x, with `u.x`, and one between their results, with `u.y`.

</details>

<details>
<summary>Worked solution: <code>gradientNoise</code></summary>

```glsl
// Smooth noise in about [-0.7, 0.7]. Each corner of the lattice cell holding p
// contributes its gradient dotted with the offset to p - a little slope - and the
// four are blended with a quintic, so the result and its slope are continuous.
float gradientNoise(vec2 p)
{
    ivec2 cell = ivec2(floor(p));
    vec2  f    = fract(p);
    vec2  u    = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);

    float a = dot(latticeGradient(cell + ivec2(0, 0)), f - vec2(0.0, 0.0));
    float b = dot(latticeGradient(cell + ivec2(1, 0)), f - vec2(1.0, 0.0));
    float c = dot(latticeGradient(cell + ivec2(0, 1)), f - vec2(0.0, 1.0));
    float d = dot(latticeGradient(cell + ivec2(1, 1)), f - vec2(1.0, 1.0));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}
```

At a corner the way to it is (0, 0), and the three others count nothing there, so it is 0. In
the middle the two left arrows say 0.5 and the two right ones −0.5, and together that is 0.
In the last case the right ones say 0.5 as well, so it is 0.5.

**The transfer.** In the middle of a square, if all four arrows point there. Each is √½ = 0.71
away from it, and says 0.71. So the noise never leaves the range from −0.71 to 0.71.

</details>

<details>
<summary>Why not mix by the plain place</summary>

With `f` in place of `u` the height would still fit together at the border of two squares, but
its slope would jump there. You would see the grid as fine creases. `smoothstep` takes care of
the slope. The curve with the fifth power does so for the slope of the slope, too, which one
sees when light falls on such hills. Perlin changed to it in 2002.

</details>

### How strong is it here?

**Work it out:** which shader should ask this function, and how often for each blade?

<details>
<summary>Check your answer</summary>

The generation pass, once. The wind is asked for at the root, and all fifteen vertices of a
blade have the same one. The vertex shader would ask fifteen times and get the same answer
fifteen times. The answer has its place in the blade since section 1, `variation.y`.

</details>

<a id="ch27-a-gust-is-shared-state"></a>

### Attempt CH27-a-gust-is-shared-state: one gust for many blades

Write a function in `GrassGenerate.comp.glsl`, below `nearestClump`:

```glsl
float gustStrength(vec2 xz);   // 0: calm. 1: a full gust
```

- It adds two noises. The first has squares of `grass.gustScale` metres. The second is about
  twice as fine and counts half: ask it at 2.03 times the place, moved by (17, 31), so that the
  two never lie corner on corner. Two such layers are called **octaves**.
- The sum lies around 0. Add 0.5, hold the result between 0 and 1, and multiply it by
  `grass.windStrength`.
- And the pattern travels, with `grass.windSpeed` metres per second, in the direction of
  `grass.windDirection`. `grass.time` is in seconds.

The shader includes `Noise.glsl`, below `GrassCompute.glsl`. `blade.variation` gets the gust,
and the view `Wind` shows it, from (0.1, 0.2, 0.9) for calm to (1.0, 0.3, 0.1) for 1.

**Acceptance:** Checkpoint 7.

**Transfer:** wait for a minute, and then turn "Blows toward" slowly. What does the pattern do,
and why?

<details>
<summary>Hint 1: a pattern that moves</summary>

The function itself stands still. If you want to see its pattern move to the right, you have
to look it up farther and farther to the *left*.

</details>

<details>
<summary>Hint 2: how far to the left</summary>

As far as the wind has come since the start: direction times speed times time.

</details>

<details>
<summary>Hint 3: metres and squares</summary>

First the way, in metres. Then divide by `gustScale`, and you have the place in squares.

</details>

<details>
<summary>Worked solution: <code>gustStrength</code></summary>

```glsl
#include "Noise.glsl"         // Chapter 27 section 2
```

```glsl
// Chapter 27 section 2: gust strength where a blade stands, 0 calm to 1 a full gust. Two
// octaves of noise, the whole field sliding downwind at windSpeed.
float gustStrength(vec2 xz)
{
    vec2  drift = grass.windDirection.xy * grass.windSpeed * grass.time;
    vec2  p     = (xz - drift) / grass.gustScale;
    float n     = gradientNoise(p) + 0.5 * gradientNoise(p * 2.03 + vec2(17.0, 31.0));
    return clamp(0.5 + n, 0.0, 1.0) * grass.windStrength;
}
```

In `main`, in place of the line with `blade.variation`:

```glsl
    blade.variation     = vec4(randomFloat(state), gustStrength(xz), clumpDryness, clumpVariation);   // Chapter 27
```

In `Grass.vert.glsl`, below the view for the clumps:

```glsl
    else if (grass.debugView == GRASS_VIEW_WIND)
    {
        debugColor = mix(vec3(0.1, 0.2, 0.9), vec3(1.0, 0.3, 0.1), blade.variation.y);
    }
```

**The transfer.** It rushes across the meadow, sideways. The function multiplies the direction
of *now* with all the time since the start. After a minute the pattern has come 180 m. Turn by
10°, and it has to be 31 m farther to the side, at once. Chapter 42 repairs that.

</details>

### Checkpoint 7: gusts in false colors

Run `GenerateProjects.bat`, because `Noise.glsl` is new, and build. Rise to 12 m, and set
**View** to `Wind`. Regions of 10 to 15 m are blue where it is calm, and pink in the gusts.
They drift away from you and a little to the right, 3 m in every second. Pull "Strength" to 1,
and the strongest get nearly red. If they come towards you, a sign is wrong.

### Leaning over

Now let the blades answer. The motion of the tip, `lean` in the code, gets two parts. The gust
pushes it downwind, by up to `gustLean` times the height. And in a gust the blade sways harder:
the sway is multiplied by 0.3 + gust. **Write it.**

<details>
<summary>Two lines</summary>

In `applyWind`, in place of the line with `lean`:

```glsl
    float gust  = blade.variation.y;
    float lean  = gust * grass.gustLean + sin(phase) * grass.swayAmount * (0.3 + gust);
```

</details>

Build. Set "Strength" and "Gust lean" to 1, and "Blows toward" to 90°, so that the blades lean
to the right. **What do they do when a gust comes?**

<details>
<summary>What you see</summary>

They get longer, as if they were of rubber. Take a blade that stands upright and is 50 cm
high. A full gust moves its tip 50 cm to the side. Then the way from its foot to its tip is
71 cm.

</details>

**Repair it.** The tip may go somewhere else, but not farther from the foot than it was. That
takes one line before the points move, and one after.

<details>
<summary><code>applyWind</code>, as it stays</summary>

```glsl
// Section 2. The upper control points move downwind, then the tip is pulled back
// to the blade's length: it leans, it does not stretch.
void applyWind(inout BladeCurve curve, GrassBlade blade)
{
    float height   = blade.shape.x;
    float gust     = blade.variation.y;
    vec3  downwind = vec3(grass.windDirection.x, 0.0, grass.windDirection.y);

    // Every blade sways on its own phase, so neighbours never move in step; gusts
    // lean it further and make it sway harder.
    float phase = 6.2831853 * (blade.variation.x + grass.swayFrequency * grass.time);
    float lean  = gust * grass.gustLean + sin(phase) * grass.swayAmount * (0.3 + gust);

    float bladeLength = distance(curve.p3, curve.p0);
    curve.p2 += downwind * height * lean * 0.5;
    curve.p3 += downwind * height * lean;
    curve.p3  = curve.p0 + normalize(curve.p3 - curve.p0) * bladeLength;
}
```

It is the straight way from the foot to the tip that is kept. The bow may still get a little
longer. Nobody sees that.

</details>

### The ball around a blade

Chapter 26 leaves out a blade if a ball around its root lies outside of the picture. The ball
is as large as the blade's height plus its width. **Work it out:** the tip still keeps to that.
But the wind has moved one more point. Does anything hold that one back?

<details>
<summary>Check your answer, and a larger ball</summary>

No. `P2` can get up to 1.2 times the height away from the root now, and with the ball of
section 9 up to 1.7 times. The curve follows it a part of the way. With **twice** the height you
are on the safe side. The shader has to know it, and so does the box around a tile:

```glsl
    // Every point of the blade is within its height of the root, and its edges
    // within half its width more. Chapter 27: the wind and the ball lean a blade
    // but keep its length (sections 2 and 9); its control points then stay within
    // twice its height of the root, so the sphere doubles.
    float radius = 2.0 * shape.x + shape.y;
    if (!sphereInFrustum(root, radius)) { return; }
    if (occluded(root, radius))   // with Part 2 of Chapter 26
```

```cpp
    return 2.0f * m_settings.shapeMax.x * (1.0f + m_settings.clumpHeight) + m_settings.shapeMax.y;
```

(The first is in `main` of `GrassGenerate.comp.glsl`, in place of the two old questions. What
stands below `occluded` stays. The second is the line in `BladeReach`.)

</details>

### Checkpoint 8: waves

Build, and set the same three sliders again. The blades bow, and stay as long as they are. Then
go back to 0.6, 0.35 and 20°, stand still, and look over the hills. Waves run through the
grass, away from you. Where one passes, the blades bow and get up again, and between two of
them each still moves a little for itself. From 12 m up the gusts are a little lighter than the
calm places. Then set "Gust speed" to 0. **What stands still now, and what does not?**

<details>
<summary>Check your answer</summary>

The gusts stay where they are, so the same blades lean over all the time. But every blade goes
on swaying. That has its own clock.

</details>

---

<a id="grass-look-thin-blades"></a>

# Part 2 — Thin blades at a distance (sections 3–6)

## 3. Edge-on blades

Stop the wind for a moment: set "Strength" and "Sway amount" to 0. Go down until your eye is
about a metre above the ground, and move sideways, slowly. Each blade changes its width while
you pass. Some are broad and others are only a line. A blade is a ribbon without thickness. If
it turns its edge to you, there is nothing to see.

Chapter 26, section 3 has not left these blades out, because the meadow would get thinner.
*Ghost of Tsushima* goes one step further, and makes them wider.

**Work it out:** why is it not enough to multiply the width of such a blade?

<details>
<summary>Check your answer</summary>

Its width runs along `right`. When the blade shows you its edge, `right` points straight away
from you. A line that you look along stays a dot, however long it is. It would help the blades
that are half turned, and not those that need it most.

</details>

> **Jump:** until now you have worked out where a corner is in the world, and the camera came
> at the very end. This section asks how a blade looks *from here*. That is easy to ask in
> **view space** (Chapter 10, section 1). There you stand at the origin and look along −Z.
> Right on the screen is +X, and up on the screen is +Y. "How far does this face look at me?"
> is the angle between its normal and the way to the origin. "Across the blade, as I see it"
> is at a right angle to the blade in x and y, whatever z may be. Keep in mind that only the
> place of a corner will change. The normal stays, and so the light knows nothing about it.

<a id="ch27-edge-on-visibility"></a>

### Attempt CH27-edge-on-visibility: a push across the screen

In `main` of `Grass.vert.glsl`, below the slide of Chapter 26:

- Bring the corner's `position`, its `normal`, the direction of the curve,
  `bezierDerivative(curve, t)`, and `curve.right` into view space.
- `edgeOn` is 0 if this face looks straight at you, and 1 if you see only its edge.
- `across` is an arrow of length 1 in x and y. On the screen it stands at a right angle to the
  curve, and it points to the side of `right`.
- `widen` says how far a corner moves, in metres: `grass.thicken` times `edgeOn` times half of
  the blade's width at this height.
- The corner goes `across * side * widen` to the side. Bring this step back into the world, and
  add it to the place of the corner.
- The view `Edge-on` shows `edgeOn`, from (0.15, 0.15, 0.15) to (1.0, 0.9, 0.1).

The setting is `thicken`, 0.6. Its slider "Thicken edge-on" opens a new group of the panel,
"Look".

**Acceptance:** on paper: a corner lies straight ahead of you, and its normal in view space is
(0.6, 0, 0.8). How large is `edgeOn`? The curve goes straight up there. What can `across` be?
Then Checkpoint 9.

**Transfer:** you lie on the ground, and a blade bows down until its tip points exactly at
your eye. What is `across` there? What does your code make of it?

<details>
<summary>Hint 1: how far a face looks at you</summary>

The dot product of two arrows of length 1 is 1 if they are parallel, and 0 at a right angle.
A blade has two faces, so its sign does not matter here.

</details>

<details>
<summary>Hint 2: a right angle on the screen</summary>

(x, y) and (y, −x) stand at a right angle. There are two such arrows. If the dot product with
`right` is negative, take the other one.

</details>

<details>
<summary>Hint 3: there and back</summary>

A direction has no place, so `mat3(frame.view)` is enough for it. That is only the rotation of
the camera. A rotation is undone by its transpose (Chapter 11, section 13).

</details>

<details>
<summary>Worked solution: <code>edgeOn</code>, <code>across</code>, <code>widen</code></summary>

Below the slide:

```glsl
    // Section 3. In view space, "how edge-on" and "how wide on screen" are easy to ask.
    vec3  viewPosition = (frame.view * vec4(position, 1.0)).xyz;
    vec3  viewNormal   = mat3(frame.view) * normal;
    vec3  viewTangent  = mat3(frame.view) * bezierDerivative(curve, t);
    vec3  viewRight    = mat3(frame.view) * curve.right;
    float edgeOn       = 1.0 - abs(dot(viewNormal, normalize(-viewPosition)));

    // Across the blade as the screen sees it: perpendicular to its projected
    // tangent, pointing the way its right edge does.
    vec2 across = vec2(viewTangent.y, -viewTangent.x);
    across = dot(across, across) > 1e-12 ? normalize(across) : vec2(1.0, 0.0);
    if (dot(across, viewRight.xy) < 0.0) { across = -across; }

    float halfWidth = 0.5 * curve.width * (1.0 - t * t);
    float widen     = grass.thicken * edgeOn * halfWidth;

    // The view matrix's rotation is orthonormal, so its transpose takes the
    // offset back to world space.
    vec3 viewOffset = vec3(across * side * widen, 0.0);
    worldPosition   = position + transpose(mat3(frame.view)) * viewOffset;
    worldNormal     = normal;
    bladeT          = t;
    bladeSide       = side;
    bladeData       = vec4(blade.variation.xyz, 1.0);
```

So the six lines at the end of `main` go, and this takes their place:

```glsl
    gl_Position = frame.viewProjection * vec4(worldPosition, 1.0);
```

The view, below the one for the wind:

```glsl
    else if (grass.debugView == GRASS_VIEW_EDGE_ON)
    {
        debugColor = mix(vec3(0.15), vec3(1.0, 0.9, 0.1), edgeOn);
    }
```

The setting, its line in `parameters` below `.clumpDryness`, and the group in the panel, below
"Wind":

```cpp
    float     thicken           = 0.6f;     // section 3: 0..1
```

```cpp
        .thicken         = m_settings.thicken,
```

```cpp
        if (ImGui::CollapsingHeader("Look"))
        {
            pf::debug_panels::sliderFloat("Thicken edge-on", &settings.thicken, 0.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        }
```

On paper the way to you is (0, 0, 1). The dot product is 0.8, so `edgeOn` is 0.2. `across` is
(1, 0) or (−1, 0), whichever is on the side of `right`.

**The transfer.** The curve has no direction on the screen then. x and y are 0, and `normalize`
divides by a length of 0. What comes out is no number, and one bad corner is enough to spoil
all triangles around it. So the code looks first. If there is no direction, any will do,
because nobody sees which way such a blade gets wider.

</details>

### Checkpoint 9: a fuller meadow

Build, and stop the wind again. In the view `Edge-on` the broad blades are grey, and the narrow
ones yellow. Go around a tuft, and the two change places. Back in `Shaded`, pull "Thicken
edge-on" from 0 to 1. The gaps between the blades close. At 0.6 little more than half as much
ground shows between them as at 0. And no blade vanishes any more when it turns.

If the blades are twisted like bow ties, `across` does not look to the side of `right`.

---

## 4. A minimum width, as coverage

Walk, with your eyes on the grass 30 to 50 m away. You have four samples for each pixel, and
still the far blades fall apart into dots, and in every frame they are other dots.

**Work it out:** one metre is 624 rows of the picture high if it is one metre away (Chapter
26, section 5). At which distance is a blade of 4.5 cm one pixel wide? How wide is it at 50 m?
And what do four samples do with something that is narrower than the gaps between them?

<details>
<summary>Check your answers</summary>

At 624 · 0.045 = 28 m. And at 50 m it is 0.56 pixels wide.

It slips through. Here a piece of the blade meets a sample, and the next piece does not. So it
becomes a row of dashes, and when you take a step, other pieces are hit (Chapter 18, section
9).

</details>

### Never thinner than a pixel

So draw no blade narrower than one pixel. **Write it,** below the line with `widen`:

- How many pixels is a metre at this corner? The projection knows. Its number `[1][1]` is 1.73
  for your lens, and half of the window has 360 rows. Together that makes the 624, and you
  divide by the distance in front of you. (Take the absolute value. The number is negative,
  because y points down.)
- How wide is the blade on the screen, with what section 3 has added? Take its own width as if
  it faced you. That is simpler, and nearly right.
- If that is less than `grass.minimumPixels`, choose `widen` so that it is exactly this. Leave
  the tip alone. There the width is 0, and it shall stay a point.

The setting is `minimumPixels`, 1. The height of the window is known in `Resize`. Keep it in a
member, and hand it on as `viewportHeight`.

<details>
<summary>A blade that is at least one pixel wide</summary>

```glsl
    // Section 4. For now: no blade is drawn narrower than minimumPixels.
    float pixelsPerMetre = abs(frame.projection[1][1]) * 0.5 * grass.viewportHeight / max(-viewPosition.z, 1e-3);
    float drawnWidth     = 2.0 * (halfWidth + widen) * pixelsPerMetre;
    if (halfWidth > 0.0 && drawnWidth < grass.minimumPixels)
    {
        widen = 0.5 * grass.minimumPixels / pixelsPerMetre - halfWidth;
    }
```

(A blade that is turned away is narrower than this in truth. So at 50 m the blades come out at a
little more than 0.8 pixels on average, and not at 1.)

`GrassDemo.h`, in the settings and at the end of the class:

```cpp
    float     minimumPixels     = 1.0f;     // section 4: pixels
```

```cpp
    float                           m_viewportHeight = 1.0f;          // Chapter 27 section 4, from Resize
```

`GrassDemo.cpp`, as the first line of `Resize`, and in `parameters`, above `.time`:

```cpp
    m_viewportHeight = static_cast<float>(targets.extent.height);
```

```cpp
        .minimumPixels   = m_settings.minimumPixels,   // for now
        .viewportHeight  = m_viewportHeight,
```

In the panel, below "Thicken edge-on":

```cpp
            pf::debug_panels::sliderFloat("Narrowest (px)", &settings.minimumPixels, 0.0f, 3.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
```

(If you have left out Part 2 of Chapter 26, your `Resize` does not use its parameter yet. Give
it back its name, `targets`.)

</details>

Build, and walk again. The distance is calmer. To see what that costs, pull "Narrowest" to 3.
**What is wrong now?**

<details>
<summary>What you see</summary>

The far blades are as broad as strokes of a brush. There are as many as before, but each is
several times too wide. So the meadow gets denser with the distance, and nothing shines
through any more. At 1 it is the same fault, only smaller: at 50 m each blade is drawn almost
twice as wide as it is.

</details>

### Only a part of it

> **Jump:** in Chapter 18, section 8 a leaf had the right size, and the picture on it said
> where its edge was. The alpha was made out of the picture. Here it is the other way round.
> The blade is too wide, on purpose, and its alpha says how much of it is real. Keep in mind
> that alpha-to-coverage hands out *samples*. With one sample in a pixel there is nothing to
> hand out.

**Work it out:** a blade is half a pixel wide, and you draw it 2 pixels wide. Which alpha does
it get? How many of the four samples in each of these pixels does it keep? How wide is that,
all in all?

<details>
<summary>Check your answers</summary>

0.25. So it keeps one of the four, in each of two pixels. That is as much as half a pixel. And
it can no longer slip through.

</details>

<a id="ch27-width-without-excess-coverage"></a>

### Attempt CH27-width-without-excess-coverage: as much as it really is

- The vertex shader works out `coverage`, which part of the drawn width is real. For a blade
  that is wide enough it is 1. It goes to the pixels as `bladeData.w`.
- The fragment shader writes it as the alpha of its color.
- The pipeline of the blades turns on `alphaToCoverage`, if there is more than one sample. Mind
  the place of this line. The members of a description stand in the order of the struct, and
  `topology` is the last one.
- With one sample nobody reads the alpha. What has to happen to `minimumPixels` then?
- The view `Coverage` shows the coverage as grey. Its number is the largest, so it has to stand
  above the `if` with `>=`.

**Acceptance:** at "Narrowest" 3 the brush strokes are gone. In the view `Coverage` the blades
near you are white, and the far ones grey. At 1x the slider does nothing.

**Transfer:** leave it at 3, and look at the grass on top of a hill, in front of the sky. It
has become a veil. Where has the grass gone?

<details>
<summary>Hint 1: which part is real</summary>

What the blade would be wide on the screen, divided by how wide you draw it. Work it out
before `widen` changes.

</details>

<details>
<summary>Hint 2: one sample</summary>

Then every far blade would be too wide, and nothing would make up for it. Better not to touch
it at all. 0 pixels means that.

</details>

<details>
<summary>Hint 3: where the CPU knows it from</summary>

`m_context.formats.samples`. When somebody changes the number of samples, `Setup` runs again
(Chapter 18, section 7), so the pipeline and the parameter always agree.

</details>

<details>
<summary>Worked solution: <code>coverage</code></summary>

`Grass.vert.glsl`, in place of the block "for now", and in place of the line with `bladeData`:

```glsl
    // Section 4. A blade narrower than minimumPixels is drawn that wide, and its
    // fragments carry the fraction of it that is really blade.
    float pixelsPerMetre = abs(frame.projection[1][1]) * 0.5 * grass.viewportHeight / max(-viewPosition.z, 1e-3);
    float drawnWidth     = 2.0 * (halfWidth + widen) * pixelsPerMetre;
    float coverage       = 1.0;
    if (grass.minimumPixels > 0.0 && halfWidth > 0.0 && drawnWidth < grass.minimumPixels)
    {
        coverage = drawnWidth / grass.minimumPixels;
        widen    = 0.5 * grass.minimumPixels / pixelsPerMetre - halfWidth;
    }
```

```glsl
    bladeData       = vec4(blade.variation.xyz, coverage);
```

`Grass.frag.glsl`, below the view of the normals, and as the last line of `main`:

```glsl
    if (grass.debugView == GRASS_VIEW_COVERAGE)
    {
        outColor = vec4(vec3(bladeData.w), 1.0);
        return;
    }
```

```glsl
    // Section 4: alpha is the coverage the width clamp left; alpha-to-coverage
    // turns it into samples at 2x and up, and nothing reads it at 1x.
    outColor = vec4(color * cascadeDebugColor(viewDepth), bladeData.w);
```

In `CreatePipelines`, in the description of the blades, between `.samples` and `.topology`:

```cpp
        .alphaToCoverage = m_context.formats.samples > VK_SAMPLE_COUNT_1_BIT,   // Chapter 27 section 4
```

and in `parameters`, in place of the line with `.minimumPixels`:

```cpp
        // Chapter 27 section 4: the clamp needs samples to turn coverage into; at 1x it stays off.
        .minimumPixels   = m_context.formats.samples > VK_SAMPLE_COUNT_1_BIT ? m_settings.minimumPixels : 0.0f,
```

Nothing is blended here, so the blades need no order, and they go on writing their depth.

**The transfer.** Several blades stand one behind the other there. Each keeps a quarter of the
samples, so four of them should fill the pixel. But the graphics card usually chooses the same
samples for the same alpha (Chapter 18, section 8). Then the second blade falls exactly into
the place of the first, and ten blades cover no more than one. The wider you draw them, the
more grass gets lost like this. So the default is 1 and not 3, and in section 6 the ground
helps out.

</details>

### One more bound

A blade that gets wider may stick out of its ball again. **Work it out** for the ends of the
sliders: a lawn of 5 cm, grass up to 120 m, "Narrowest" at 3. How wide is 3 pixels out there, in
metres? And how large is the ball around such a blade?

<details>
<summary>Check your answer</summary>

One metre is 624 / 120 = 5.2 pixels there. So the blade is drawn 58 cm wide, 29 to each side. Its
ball has a radius of two heights and a width, and that is only 16 cm.

</details>

The CPU works it out for the farthest blade that there can be, `PixelWidthReach`. It adds it to
`BladeReach`, and tells the shader in `cullPosition.w`, which was free. The formula for the
blade's own reach is needed in two places now. So it moves into a header, together with the new
one. Later chapters test both.

<details>
<summary><code>GrassBounds.h</code>, and who uses it</summary>

`Source/PillowFort/Demos/Grass/GrassBounds.h`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Conservative grass bounds shared by the demo's CPU code (Chapter 27)
/// @copyright (C) Gary 2026
///========================================================
#pragma once

#include <algorithm>
#include <cmath>

namespace pf::demos::grass {

// How far any point of a blade can be from its root (sections 1 and 2): the wind and the
// ball keep the control points within twice the tallest blade, clump height
// included, and the edges add the width.
inline float bladeReach(float maximumHeight, float maximumWidth, float clumpHeight)
{
    return 2.0f * maximumHeight * (1.0f + clumpHeight) + maximumWidth;
}

// Section 4's minimum width as a half-width in metres, at the farthest a vertex can
// be from the drawing camera: a root within maximumRootDistance of the culling
// camera, the two cameras cameraSeparation apart, the vertex geometryReach from its
// root. At depth d one pixel is 2 * d * tan(fov/2) / viewportHeight metres tall.
inline float pixelWidthReach(float minimumPixels, float verticalFov, float viewportHeight,
                             float maximumRootDistance, float cameraSeparation, float geometryReach)
{
    const float depth = maximumRootDistance + cameraSeparation + geometryReach;
    return std::max(minimumPixels, 0.0f) * std::tan(0.5f * verticalFov) * depth / std::max(viewportHeight, 1.0f);
}

} // namespace pf::demos::grass
```

`GrassDemo.h`, below `BladeReach`:

```cpp
    float PixelWidthReach() const;
```

`GrassDemo.cpp` includes `PillowFort/Demos/Grass/GrassBounds.h`. In place of `BladeReach`:

```cpp
float GrassDemo::BladeReach() const
{
    return grass::bladeReach(m_settings.shapeMax.x, m_settings.shapeMax.y, m_settings.clumpHeight) + PixelWidthReach();
}
```

```cpp
float GrassDemo::PixelWidthReach() const
{
    const float pixels = m_context.formats.samples > VK_SAMPLE_COUNT_1_BIT ? m_settings.minimumPixels : 0.0f;
    const float geometry = grass::bladeReach(m_settings.shapeMax.x, m_settings.shapeMax.y, m_settings.clumpHeight);
    return grass::pixelWidthReach(pixels, m_camera.verticalFov, m_viewportHeight, m_settings.maxDistance,
                                 glm::distance(m_cameraTransform.translation, m_frozenPosition), geometry);
}
```

In `parameters`, in place of the line with `.cullPosition`:

```cpp
        .cullPosition = glm::vec4(cullPosition, PixelWidthReach()),
```

In `GrassGenerate.comp.glsl`, in place of the line with `radius`:

```glsl
    float radius = 2.0 * shape.x + shape.y + grass.cullPosition.w;
```

In `GrassTypes.h` the comment of `cullPosition` still says "w unused". Change it. `w` is now the
reach that the smallest width adds, in metres.

(While culling is frozen, you may stand much farther away than 50 m, and a pixel is wider
there. That is what `cameraSeparation` is for.)

</details>

### Checkpoint 10: calm

Run `GenerateProjects.bat`, because there is a new header, and build. (With `--msaa 4`, or
there is nothing to see here.) Walk with your eyes on the distance, once with "Narrowest" at 0
and once at 1. At 0 the far blades crumble and flicker. At 1 they hold together. They do not
stand quite still, because every pixel still changes from one blade to another now and then.
Look at the view `Coverage`, too. Its grey looks lighter than the number, because the picture
is encoded at the end.

If the distance is too dense, the pipeline does not turn the alpha into samples. If the
compiler stops with C7560, `.alphaToCoverage` stands below `.topology`.

---

## 5. Rounded normals

Let the sun shine from the left: elevation 25°, azimuth 270°. Go close to a few blades. Each
of them has one tone from its left edge to its right one, like a strip of paper. Real leaves are
not flat. Think of a blade as cut out of a lens: thick in the middle, and thin at both edges. So
to each of its two sides it bulges, and one half of a side looks a little to the left and the
other half a little to the right.

*Ghost of Tsushima* does not make the blade thicker. That would take more corners. It only lets
the **normal** lean to the outside, more and more towards the edge.

**Work it out:** which number tells you how far to the left or to the right a corner of the
blade is? In which direction does the normal have to lean at the right edge, and how far does
it lean if you add half of an arrow of length 1?

<details>
<summary>Check your answers</summary>

`side`, −1 on the left and +1 on the right. It leans along `right`. So `right * side` is what
you add, times `roundness`. In the middle of the blade it is 0. Half of the length makes an
angle of 27°, because its tangent is 0.5.

</details>

<a id="ch27-a-rounder-normal"></a>

### Attempt CH27-a-rounder-normal: which comes first?

The fragment shader turns the normal round when you see the back of a blade (Chapter 25,
section 7). Now it also has to lean.

- The vertex shader hands on `roundOffset`, at location 5: what you have just worked out, times
  `grass.roundness`.
- The fragment shader needs two normals from now on. `faceNormal` is the flat one, of the face
  that you see. `normal` leans, and has length 1.
- **Decide:** do you add `roundOffset` before the normal is turned round, or after it?
- `sunShadow` wants a normal, too, to move a little away from the surface. Which one?

The setting is `roundness`, 0.5, with a slider "Roundness" from 0 to 1.

**Acceptance:** write down first: the sun stands on your left. On which half of a blade must the
light be, if you see its front? And if you see its back? Then Checkpoint 11.

**Transfer:** you see a blade almost from its edge. In which direction does the normal lean on
its far half? What is strange about it?

<details>
<summary>Hint 1: the lens, seen from behind</summary>

Walk around it. The side that you see now bulges towards you as well. Its left half looks to your
left again.

</details>

<details>
<summary>Hint 2: what turning round does</summary>

It takes every arrow and points it the other way. The lean as well, if it is already in it.

</details>

<details>
<summary>Hint 3: the shadow</summary>

The question goes from the surface that there is. A normal that leans would lead it to the
side, along the blade and not away from it.

</details>

<details>
<summary>Worked solution: after the turn</summary>

`Grass.vert.glsl`, above `bladeData`, and above the line that fills it:

```glsl
layout(location = 5) out vec3  roundOffset;    // section 5: added to the normal after the flip
```

```glsl
    roundOffset     = curve.right * side * grass.roundness;              // section 5
```

`Grass.frag.glsl`, above `bladeData`, and in place of the line with `normal`:

```glsl
layout(location = 5) in  vec3  roundOffset;
```

```glsl
    // One triangle, two faces: light the face you are looking at - then, section 5,
    // tilt it across the blade so the blade shades as if it were rounded.
    vec3  faceNormal   = normalize(worldNormal) * (gl_FrontFacing ? 1.0 : -1.0);
    vec3  normal       = normalize(faceNormal + roundOffset);
```

and in place of the line with `shadow`:

```glsl
        float shadow     = sunShadow(worldPosition, faceNormal, viewDepth);
```

The setting, its line in `parameters` below `.thicken`, and the slider below "Narrowest":

```cpp
    float     roundness         = 0.5f;     // section 5: 0..1
```

```cpp
        .roundness       = m_settings.roundness,
```

```cpp
            pf::debug_panels::sliderFloat("Roundness", &settings.roundness, 0.0f, 1.0f);
```

After it. If the lean is already in the normal, turning round takes it along. Then the back of
a blade is hollow, and the light falls on its wrong half. It has to be on the left both times.

**The transfer.** Away from you. So there are pixels that you see, although their normal says
that you cannot. For this light it does no harm. But section 7 will divide by the cosine
between the normal and the way to your eye. Keep it in mind until then.

</details>

### Checkpoint 11: a light half and a dark half

Build, and put the sun on the left again, 25° and 270°. Every blade that the sun reaches has a
lighter half and a darker one, and in between it changes softly. The lighter one is on the
left, on blades that show you their back as well. (The view `Strip` tells you which these are.
Their red half is on the right.) In the view `Normals` the color goes across the blade now, not
only along it. At a roundness of 0 everything is as before.

---

## 6. The far field

Rise to 8 m, and look ahead. After 50 m the meadow stops, and brown hills begin. On the last
metres before that the ground shows between the blades. It was the same in Chapter 26, and there
you were told to wait.

### Brown hills

**Work it out:** real ground is brown, too. Why does it look wrong here?

<details>
<summary>Check your answer</summary>

From far away one never sees the ground of a meadow. The blades in front hide it. But at 50 m
the program draws only 15 of 100 blades, and the others would have hidden the ground. So the
ground has to be what they would have shown.

</details>

**Write it** in `Terrain.frag.glsl`, in place of the line with `albedo`. The ground keeps its
color up to `grass.densityStart`, and has the color of the grass at `grass.maxDistance`. In
between `smoothstep` goes from one to the other. The distance is the one to *your* eye, and not
to the culling camera, because this is about what you see. For the grass take 30 % of the
root's color and 70 % of the tip's.

`smoothstep` is not defined if its first border is not below its second. The CPU keeps these two
apart (Chapter 26, section 7). But do not let the shader rely on that.

<details>
<summary>The ground, far away</summary>

```glsl
    // Where the field thins out, the ground stands in for the blades it lost.
    float viewDistance = distance(frame.cameraPosition.xyz, worldPosition);
    // smoothstep needs edge0 < edge1, and the two sliders can cross: thinning that starts where the grass
    // already ends is no thinning, so the ground turns at once where the grass ends.
    float far          = grass.densityStart < grass.maxDistance
                       ? smoothstep(grass.densityStart, grass.maxDistance, viewDistance)
                       : step(grass.maxDistance, viewDistance);
    vec3  fieldColor   = mix(grass.rootColor.rgb, grass.tipColor.rgb, 0.7);
    vec3  albedo       = mix(grass.groundColor.rgb, fieldColor, far);
```

If there is nothing in between, `step` changes the color all at once, where the grass ends.

</details>

Build. The hills are green as far as the ground goes. From the height of your eyes you have to
look closely to find the last blades. **Now rise to 8 m again. What gives the end away?**

<details>
<summary>What you see</summary>

The ground behind it is lighter, and as smooth as a carpet. From above you look into the
blades, down to where they are dark, and some of them are turned away from the sun. The ground
has none of that.

(From up here you also see where the ground itself ends, about 65 m ahead. That is another end,
and it stays.)

</details>

### One surface

Look at the grass between 30 and 50 m once more. It is full of light and dark dots. Every pixel
shows another blade. One looks into the sun and the next one away from it, and when you walk,
each pixel changes from one to another. From so far away one does not see blades, but one
surface that goes up and down with the hills.

People who heard the talk about *Ghost of Tsushima* report that it lets the normals of far blades
go over into the normal of the ground. (Its own slides show the normal of the clump.)

<a id="ch27-distance-shading-without-a-seam"></a>

### Attempt CH27-distance-shading-without-a-seam: the normal of the hill

In `main` of `Grass.frag.glsl`, before anybody uses `normal`:

- `far` is 0 up to `grass.farBlendStart`, 1 at `grass.maxDistance`, and changes smoothly in
  between. It depends on how far this pixel is from *you*.
- `normal` goes over from the blade's into the ground's, by `far`. The ground has a function
  for that.
- On the CPU: the setting is `farBlendStart`, 25 m, with a slider "Far blend from (m)" from 0
  to 100. In the parameters it stays at least a centimetre below `maxDistance`. You know why.

**Acceptance:** nearer than 25 m nothing changes. In the view `Normals`, with the slider at 0,
the far blades have the colors of the hill on which they stand.

**Transfer:** at both ends the new normal fits exactly. Can there still be a ring in between
that is lighter than what is in front of it and behind it?

<details>
<summary>Hint 1: which distance</summary>

`distance(frame.cameraPosition.xyz, worldPosition)`. Not the culling camera: this is about what
you see.

</details>

<details>
<summary>Hint 2: the ground's normal</summary>

`terrainNormal` is in `Terrain.glsl`. It wants the place on the ground, x and z.

</details>

<details>
<summary>Hint 3: a mixture of arrows</summary>

`mix` makes it shorter than 1, so `normalize` it.

</details>

<details>
<summary>Worked solution: <code>far</code></summary>

`Grass.frag.glsl`, below the include of `GrassTypes.h`, and below the two normals:

```glsl
#include "Terrain.glsl"          // section 6: the ground's normal
```

```glsl
    float viewDistance = distance(frame.cameraPosition.xyz, worldPosition);

    // Section 6. Far away a blade is a pixel or less: it takes the ground's normal,
    // and the dark at its root fades, so the field reads as one surface.
    float far = smoothstep(grass.farBlendStart, grass.maxDistance, viewDistance);
    normal    = normalize(mix(normal, terrainNormal(worldPosition.xz, grass.terrainShape), far));
```

The setting, its line in `parameters` below `.roundness`, and the slider below "Roundness":

```cpp
    float     farBlendStart     = 25.0f;    // section 6: metres
```

```cpp
        .farBlendStart   = std::min(m_settings.farBlendStart, m_settings.maxDistance - 0.01f),
```

```cpp
            pf::debug_panels::sliderFloat("Far blend from (m)", &settings.farBlendStart, 0.0f, 100.0f);
```

**The transfer.** Yes. The normal turns on its way from one to the other. If the sun stands
between the two directions, there is a place where the normal looks straight into it, and that
is lighter than both ends. With a low sun you may see such a ring. It comes from this way of
doing it, and no other curve in place of `smoothstep` takes it away. The finished engine lets
the blades keep their own normals. Chapter 48 compares the two.

</details>

### Checkpoint 12: green up to the horizon

Build. Pull "Far blend from" to 50, and walk with your eyes on the distance. Then to 5. At 5
the far grass is lighter and more even, and its dots come and go less. 25 is in between, so
that near you nothing is lost. And look at the end of the meadow. From the height of your eyes
the last blades are nearly as light as the hills behind them. From 8 m there is still a step, but
a smaller one.

---

<a id="grass-look-light"></a>

# Part 3 — Light, shadow and touch (sections 7–9)

## 7. Light through the blade, highlights, and darker roots

Three things are still missing in the light, and all three have to do with how a meadow is
built. They share five numbers. Enter these first.

<details>
<summary>Five numbers for the light</summary>

`GrassDemo.h`, in the settings, above `farBlendStart`:

```cpp
    float     translucency      = 1.0f;     // section 7
    int       highlightModel    = 0;        // GRASS_HIGHLIGHT_*: GGX, Chapter 15's
    float     roughness         = 0.43f;    // 0..1, for either highlight
    float     specular          = 0.08f;
    float     rootOcclusion     = 0.3f;     // 0..1: the light that reaches the root
```

`GrassTypes.h`, below the views:

```c
/* Chapter 27 section 7: which highlight the blades get (GrassParameters::highlightModel). */
#define GRASS_HIGHLIGHT_GGX         0u   /* Chapter 15's microfacet lobe */
#define GRASS_HIGHLIGHT_BLINN_PHONG 1u   /* the older normalized Blinn-Phong lobe, to compare */
```

In `parameters`, below `.roundness`, and as the last line:

```cpp
        .translucency    = m_settings.translucency,
        .roughness       = m_settings.roughness,
        .specular        = m_settings.specular,
        .rootOcclusion   = m_settings.rootOcclusion,
```

```cpp
        .highlightModel  = static_cast<uint>(m_settings.highlightModel),
```

In the panel, at the end of the group "Look":

```cpp
            pf::debug_panels::sliderFloat("Translucency", &settings.translucency, 0.0f, 2.0f);
            ImGui::Combo("Highlight", &settings.highlightModel, "GGX\0Blinn-Phong\0");
            pf::debug_panels::sliderFloat("Roughness", &settings.roughness, 0.05f, 1.0f);
            pf::debug_panels::sliderFloat("Specular", &settings.specular, 0.0f, 1.0f);
            pf::debug_panels::sliderFloat("Root light", &settings.rootOcclusion, 0.0f, 1.0f);
```

</details>

### Less light at the feet

Look down between the blades. Their color is darker down there, but as much light falls on it as
on the tips. In a meadow the foot of a blade stands in the middle of many others. They take the
sky away from it, and most of the sun.

**Work it out:** Chapter 15 has a number for this, `occlusion`, and its rule was: it darkens
the light that comes from everywhere, and never the sun. For the sun there is the shadow map.
Why is it all right to break this rule here?

<details>
<summary>Check your answer</summary>

Because the shadow map has never heard of the blades. They are not in it. If this number does
not take the sun from their feet, nobody will. (Section 8 brings a shadow after all. Then the
feet get a little of both.)

</details>

**Write it:** `occlusion` is `grass.rootOcclusion` at the foot and 1 at the tip. It multiplies
both kinds of light. And it goes back to 1 by `far`: the green ground behind the meadow has no
dark feet, and the two should not part.

<details>
<summary>Three lines</summary>

`Grass.frag.glsl`, below `albedo`, in place of the line with `color`, and in place of the line
with the sun:

```glsl
    float occlusion = mix(mix(grass.rootOcclusion, 1.0, bladeT), 1.0, far);
```

```glsl
    vec3 color   = albedo * occlusion * ambient;
```

```glsl
        color += albedo * occlusion / PI * irradiance * max(dot(normal, L), 0.0) * shadow;   // for now
```

</details>

### Checkpoint 13: depth

Build. The meadow has got deep: one looks down into it, and it gets dark. Pull "Root light" to 1
and back to 0.3, to see what this one number does.

### Against the sun

Now let the sun stand low in front of you: 12° and 0°. The whole meadow is dark, nearly black.
In nature this is the moment when it glows.

**Work it out:** on which side of a blade does the sun shine now, and which side do you see?
What does the shader make of that?

<details>
<summary>Check your answer</summary>

It shines on the far side, and you see the near one. The cosine between the normal of this side
and the sun is negative, so there is no sun at all. But a blade is as thin as paper. A good
part of the light goes in on one side and comes out on the other.

</details>

<a id="ch27-separate-light-terms"></a>

### Attempt CH27-separate-light-terms: light from behind

Write `through`, in the block of the sun: how much of its light comes through the blade to you.
It is a product of two numbers.

- **How straight does the sun shine on the side that you do not see?** 1 if it shines straight
  on it, and 0 if it is on your side.
- **How straight do you look into the sun?** Light that goes through a leaf keeps to its
  direction, more or less. So take the cosine between the direction in which you look and the
  way to the sun, to the fourth power. But a quarter comes out whatever you do: 0.25 + 0.75 ·
  cos⁴.
- Which of the two normals do you take for the first number, the flat one or the leaning one?

Then the sun's light is the sum of `diffuse`, that is the cosine from before, and `through`
times `grass.translucency`. Both go through the blade's color, `occlusion` and the shadow.

**Acceptance:** on paper: a blade stands upright and faces you, and the sun is exactly behind
it, on the horizon. How large is `through`? How large is it with the sun behind *you*? Then
Checkpoint 14.

**Transfer:** you pull "Translucency" to 2. Where does the additional light come from?

<details>
<summary>Hint 1: the other side</summary>

Its normal is `-faceNormal`. A thin thing lets light through because it is thin, and not
because it is round.

</details>

<details>
<summary>Hint 2: the direction in which you look</summary>

It goes from your eye to the pixel. That is the way to the camera, turned round.

</details>

<details>
<summary>Hint 3: nothing below 0</summary>

Both cosines need a `max` with 0. A negative one to the fourth power would be positive again.

</details>

<details>
<summary>Worked solution: <code>through</code></summary>

`Grass.frag.glsl`, below the line with `normal`:

```glsl
    vec3  toCamera     = normalize(frame.cameraPosition.xyz - worldPosition);
```

and in the block of the sun, in place of the line "for now":

```glsl
        float diffuse = max(dot(normal, L), 0.0);

        // Light through the blade: the sun on the face we cannot see, strongest
        // when we look toward the sun.
        float through = max(dot(-faceNormal, L), 0.0)
                      * (0.25 + 0.75 * pow(max(dot(-toCamera, L), 0.0), 4.0));

        color += irradiance * shadow * albedo * occlusion / PI * (diffuse + grass.translucency * through);   // for now
```

On paper it is 1 · (0.25 + 0.75) = 1. With the sun behind you it is 0, because the first number
is.

**The transfer.** From nowhere, because nobody takes it away from the front. At 2 as much light
comes out behind as is thrown back in front, and a white blade would send out twice what it has
got. These blades are dark enough for it. A strict model would let the front keep only what does
not go through.

</details>

### Checkpoint 14: a glow

Build, and set the sun to 12° and 0° again. The meadow glows yellow-green in front of the dark
ground, and most of all where you look towards the sun. Raise the sun to 35°, and the glow gets
half as strong: you do not look so straight into it any more. (The fourth power is down to a
half at 33°.) At the end of the meadow the last blades are lighter than the hills behind them
now. The ground does not let any light through.

### The highlight, in two models

A blade has a skin of wax, and it reflects a little of the sun like a mirror. You know two
models for that from Chapter 15, section 9, and their functions are in `PreviewSurface.glsl`.
The blades get both. The switch for them is their own, because the one of Chapter 15 is for
meshes. The stones and the ball always have GGX.

**Write it,** below `through`:

- The highlight needs the arrow half way between the sun and your eye. Which normal does it
  take, the flat or the leaning one?
- F0 is `grass.specular`, and F90 is 1. α is the square of `grass.roughness`, and the roughness
  is never below `MIN_ROUGHNESS`.
- For GGX it is F · D · G / (4 · N·L · N·V). Keep both cosines at 0.0001 or more. For
  Blinn-Phong it is F · `blinnPhongLobe`.
- In the distance it fades, by `far`. On a blade as wide as a pixel a highlight is only a
  flash.
- What the sun gives is multiplied by `diffuse`, as with every BRDF. The highlight does not go
  through the color of the blade.

<details>
<summary>The highlight</summary>

The leaning one. A highlight is what shows that a thing is round.

`PreviewSurface.glsl` brings its own `PI`, so the shader's constant goes. The include stands
below `Shadows.glsl`:

```glsl
#include "PreviewSurface.glsl"   // section 7: Chapter 15's specular terms, and PI
```

In the block of the sun, in place of the sum "for now":

```glsl
        // The highlight: Chapter 15's specular term, GGX or normalized Blinn-Phong, at the
        // rounded normal. One roughness drives both; every invocation takes the same branch.
        vec3  halfway   = normalize(L + toCamera);
        float NdotH     = max(dot(normal, halfway), 0.0);
        float roughness = max(grass.roughness, MIN_ROUGHNESS);
        float alpha     = roughness * roughness;
        vec3  fresnel   = schlickFresnel(vec3(grass.specular), vec3(1.0), max(dot(toCamera, halfway), 0.0));
        vec3  highlight;
        if (grass.highlightModel == GRASS_HIGHLIGHT_GGX)
        {
            float NdotL = max(diffuse, 1e-4);
            float NdotV = max(dot(normal, toCamera), 1e-4);
            highlight = fresnel * ggxDistribution(NdotH, alpha) * smithGeometry(NdotV, NdotL, alpha)
                      / (4.0 * NdotL * NdotV);
        }
        else
        {
            highlight = fresnel * blinnPhongLobe(NdotH, alpha);   // comparison mapping: n = 2 / alpha^2 - 2; lobe shapes differ
        }
        highlight *= 1.0 - far;   // section 6: a pixel-sized blade's highlight is sparkle

        color += irradiance * shadow
               * (albedo * occlusion / PI * (diffuse + grass.translucency * through) + highlight * diffuse);
```

With a roughness of 0.43 α is 0.185, and the exponent of Blinn-Phong is 56.5. Both models get
it from the same slider.

</details>

### Checkpoint 15: flashes

Build, and look at both models, first with the sun behind you, as it is, and then with the sun in
front of you, at 12° and 0°.

1. With the sun behind you every light blade has a pale streak. It is a line and not a spot,
   because the normal turns about ten times faster across the blade than along it. Between the
   two models you see next to no difference.
2. Against the sun some blades flash white under GGX. Under Blinn-Phong the same blades are
   only a little paler. **Which part of the formula does this?**

<details>
<summary>Check your answer</summary>

GGX divides by the cosine between the normal and your eye. Against the light you look *along*
many blades, so this cosine is small and the quotient large. Blinn-Phong has nothing like it.
Real grass has this silver shine, too, when you look towards the sun.

A small part of it is not nature. On the far half of a blade the leaning normal may look away
from you (section 5). There the cosine is negative, and the code holds it at 0.0001. In this
view one tenth of the light of all highlights comes from such pixels.

</details>

Farther away the flashes become dots. Pull "Roughness" to 0.65, and they get softer.

---

## 8. Grass shadows from an impostor

Look at the ground between two tufts. The stones throw their shadows on it, but the grass
throws none.

Chapter 25 has said why the blades are not drawn into the shadow maps. It would take four more
draws of 100,000 blades, and in the two far maps a texel is 4 cm and 14 cm wide, so that chance
decides whether a blade is in them at all. *Ghost of Tsushima* takes something else for it: the
**ground**, lifted to the height of the grass. Something cheap that stands in for something
expensive, where nobody looks closely, is called an **impostor**.

### A sheet over the ground

It is Chapter 25's grid once more. It has cells of 1 m and reaches as far as the grass. And it
lies `impostorHeight` times the mean height of a blade above the ground. That is 0.6 · 52 cm =
31 cm. It is drawn only into the shadow maps. Chapter 17 has left a door open for that: a
second callback in `RecordShadows`, which is called once for each map.

**Write `Shaders/Grass/GrassShadow.vert.glsl`.** It is `Terrain.vert.glsl` with two changes. The
place is higher. And it does not go through your camera, but through the sun's: `ShadowData`, at
set 0, binding 3, has a matrix for each map. Which map it is comes as a push constant,
`cascade`, in place of `padding0` in `GrassPush`. The pixels get the place at location 0, and
the number at location 1, `flat`.

<details>
<summary>The sheet's vertex shader</summary>

```c
    uint cascade;         /* Chapter 27 section 8: the shadow cascade the impostor is drawn into */
```

```glsl
// Shaders/Grass/GrassShadow.vert.glsl - Chapter 27 section 8. The grass's stand-in in the shadow
// map: the ground's grid, lifted part of the way up the blades, seen from a cascade's light.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "GrassTypes.h"
#include "Terrain.glsl"

layout(std140, set = 0, binding = 3) uniform ShadowBlock { ShadowData shadowData; };   // Chapter 17's
layout(set = 1, binding = 1) uniform GrassBlock { GrassParameters grass; };
layout(push_constant) uniform GrassPushBlock { GrassPush push; };

layout(location = 0) out vec3 worldPosition;
layout(location = 1) flat out uint cascade;

// Terrain.vert.glsl's two triangles per cell. Culling is off in the shadow pass,
// so their winding does not matter here.
const vec2 corners[6] = vec2[](
    vec2(0.0, 0.0), vec2(0.0, 1.0), vec2(1.0, 0.0),
    vec2(1.0, 0.0), vec2(0.0, 1.0), vec2(1.0, 1.0));

void main()
{
    uint cellsPerSide = uint(push.terrainGrid.w);
    uint cell         = uint(gl_VertexIndex) / 6u;
    vec2 cellXZ       = vec2(cell % cellsPerSide, cell / cellsPerSide);
    vec2 xz           = push.terrainGrid.xy + (cellXZ + corners[gl_VertexIndex % 6]) * push.terrainGrid.z;

    float meanHeight = 0.5 * (grass.shapeMin.x + grass.shapeMax.x);
    float lift       = grass.impostorHeight * meanHeight;

    worldPosition = vec3(xz.x, terrainHeight(xz, grass.terrainShape) + lift, xz.y);
    cascade       = push.cascade;
    gl_Position   = shadowData.cascadeViewProjection[push.cascade] * vec4(worldPosition, 1.0);
}
```

</details>

For now its fragment shader has nothing to do. The depth is written without it:

```glsl
// Shaders/Grass/GrassShadow.frag.glsl - for now: the whole sheet writes its depth.
#version 450
#extension GL_GOOGLE_include_directive : require

layout(location = 0) in vec3 worldPosition;
layout(location = 1) flat in uint cascade;

void main()
{
}
```

**Work it out:** before it calls you, the shadow pass has bound set 0 with *its* pipeline
layout. Is it still bound for a pipeline that has yours?

<details>
<summary>Check your answer</summary>

No. Two layouts are compatible for set 0 only if their push constants are the same, too
(Chapter 17, section 4). The pass has 16 bytes, and yours are 32. So bind set 0 again, with your
own layout, and then set 1.

</details>

**Write the C++ side:**

- A pipeline like the one for casters in Chapter 17: the format of the shadow map, one sample
  whatever the picture has, no color, no culling, and two dynamic states for the depth bias.
  Its layout is the one of the grass.
- `RecordImpostor`: both sets, the push constants, the draw. The grid lies around the culling
  camera, in steps of whole cells, like the ground.
- `Record` gives `RecordShadows` a last argument, a `ShadowCasterCallback`. If it is empty,
  there is nothing more to draw. So a checkbox in the panel only has to leave it empty.

It needs no barrier. The map has its two from Chapter 17, and everything that the sheet reads
has been written by the CPU.

<details>
<summary>The impostor's pieces</summary>

```cpp
// GrassDemo.h. A private function, at the end of the others:
    void RecordImpostor(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t cascade);              // Chapter 27 section 8

// A constant, below TERRAIN_MIN_CELLS:
    // Chapter 27 section 8: the shadow impostor is coarser; it floats over the ground, nobody sees it.
    static constexpr float    IMPOSTOR_CELL = 1.0f;

// And the pipeline, below m_endPipeline:
    VkPipeline       m_impostorPipeline   = VK_NULL_HANDLE;   // Chapter 27 section 8
```

In `GrassSettings`, at its end, and in `parameters`, below `.time`:

```cpp
    bool      grassShadows      = true;     // section 8: the impostor in the shadow map
    float     impostorHeight    = 0.6f;     // in mean blade heights
    float     impostorDensity   = 0.6f;     // the fraction that casts where the field is full
```

```cpp
        .impostorHeight  = m_settings.impostorHeight,
        .impostorDensity = m_settings.impostorDensity,
```

In `CreatePipelines`, below the description of the blades:

```cpp
    // Chapter 27 section 8: depth only, into Chapter 17's shadow map - its format, one sample
    // whatever the scene uses, and the depth bias the shadow pass sets while recording.
    const VkDynamicState biasStates[] = { VK_DYNAMIC_STATE_DEPTH_BIAS_ENABLE, VK_DYNAMIC_STATE_DEPTH_BIAS };
    const GraphicsPipelineDesc impostor{
        .vertexShader   = "Grass/GrassShadow.vert.spv",
        .fragmentShader = "Grass/GrassShadow.frag.spv",
        .depthFormat    = m_sceneRenderer.Shadows().DepthFormat(),
        .depthTest      = true,
        .depthWrite     = true,
        .depthCompare   = VK_COMPARE_OP_LESS,
        .cullMode       = VK_CULL_MODE_NONE,
        .dynamicStates  = biasStates,
        .layout         = m_pipelineLayout,
    };
```

below the line that makes the pipeline of the blades, and in place of the first line of the
`if`:

```cpp
    m_impostorPipeline = createGraphicsPipeline(device, cache, impostor);
```

```cpp
    if (m_terrainPipeline == VK_NULL_HANDLE || m_grassPipeline == VK_NULL_HANDLE || m_impostorPipeline == VK_NULL_HANDLE ||
```

Above `Record`:

```cpp
// Chapter 27 section 8: called by Chapter 17's shadow pass inside each cascade's rendering
// scope, with the viewport, scissor, and depth bias already set.
void GrassDemo::RecordImpostor(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t cascade)
{
    // The pass bound set 0 through its own layout, whose push range is not ours, so
    // set 0 is bound again through the grass's (Chapter 17 section 5), then set 1.
    m_sceneRenderer.BindFrameSet(commandBuffer, m_pipelineLayout, frameIndex);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipelineLayout,
                            1, 1, &m_grassSets[frameIndex], 0, nullptr);

    // A square of coarse cells reaching maxDistance from the culling camera in every
    // direction, snapped to whole cells like the ground, so that its heights do not swim.
    const uint32_t cells   = static_cast<uint32_t>(std::ceil(2.0f * m_settings.maxDistance / IMPOSTOR_CELL)) + 2;
    const float    side    = IMPOSTOR_CELL * static_cast<float>(cells);
    const float    cornerX = std::floor(m_frozenPosition.x / IMPOSTOR_CELL) * IMPOSTOR_CELL - 0.5f * side;
    const float    cornerZ = std::floor(m_frozenPosition.z / IMPOSTOR_CELL) * IMPOSTOR_CELL - 0.5f * side;
    const GrassPush push{
        .terrainGrid = { cornerX, cornerZ, IMPOSTOR_CELL, static_cast<float>(cells) },
        .cascade     = cascade,
    };
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), &push);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_impostorPipeline);
    vkCmdDraw(commandBuffer, 6 * cells * cells, 1, 0, 0);
}
```

In `Record`, in place of the call of `RecordShadows`:

```cpp
    // Chapter 27 section 8: the grass's stand-in joins the scene's casters in every cascade.
    ShadowCasterCallback impostor;
    if (m_settings.grassShadows)
    {
        impostor = [this, frameIndex](VkCommandBuffer cb, uint32_t cascade) { RecordImpostor(cb, frameIndex, cascade); };
    }
    if (auto result = m_sceneRenderer.RecordShadows(commandBuffer, frameIndex, m_camera, view, aspect,
                                  m_sceneRenderer.SunDirection(frameIndex), m_shadowSettings, impostor); !result) { return result; }
```

In `Teardown`, beside the other pipelines, and beside their handles:

```cpp
    vkDestroyPipeline(device, m_impostorPipeline, nullptr);
```

```cpp
    m_impostorPipeline = VK_NULL_HANDLE;
```

In the panel, a group below "Color":

```cpp
        if (ImGui::CollapsingHeader("Shadows from the grass"))
        {
            ImGui::Checkbox("Impostor", &settings.grassShadows);
            pf::debug_panels::sliderFloat("Impostor height", &settings.impostorHeight, 0.0f, 1.5f);
            pf::debug_panels::sliderFloat("Impostor density", &settings.impostorDensity, 0.0f, 1.0f);
        }
```

</details>

### Checkpoint 16: a roof

Run `GenerateProjects.bat`, because there are new shaders, and build. The sheet itself is
nowhere to be seen. But under it night has come: the ground is nearly black, and every blade is
dark up to the same height and light above. Pull "Impostor height", and the border moves up and
down on the blades. (The density does nothing yet.) **What does a meadow do that this sheet does
not?**

<details>
<summary>Check your answer</summary>

It lets light through. A meadow is no roof. Between the blades the sun gets down to the ground
in spots.

</details>

### Holes

So the sheet needs holes. But the shadow map has only one depth in each texel. It can say
"shadow" or "no shadow", and never "a little".

> **Jump:** it does not have to. Chapter 17, section 10 asks the map at nine places for every
> pixel, and takes the mean of the answers. If six of ten texels say "shadow", the mean says 60
> %. Keep in mind that the sheet never throws a weak shadow. It throws a full one through some
> of its texels, and none through the others.

**Work it out:** which texels should cast? You could let chance decide for each of them. What
would the shade look like then? (Chapter 25, section 9 had the same question about blades.)

<details>
<summary>Check your answer</summary>

There would be knots and gaps, larger than the filter can even out, so the shade would have
spots. The holes should lie as evenly as possible, and that for *every* share of holes.

There is an old table for this, made for pictures that have only black dots and white paper,
the **Bayer matrix**. It has 4 × 4 numbers from 0 to 15. The cells with the first four of them
are spread evenly, those with the first five as well, and so on.

</details>

<a id="ch27-a-shadow-proxy-with-a-budget"></a>

### Attempt CH27-a-shadow-proxy-with-a-budget: which texels cast?

Write `GrassShadow.frag.glsl` anew. It includes `GrassTypes.h` and reads the same two uniform
blocks as the vertex shader. This is the table:

```glsl
const float BAYER[16] = float[](
     0.0,  8.0,  2.0, 10.0,
    12.0,  4.0, 14.0,  6.0,
     3.0, 11.0,  1.0,  9.0,
    15.0,  7.0, 13.0,  5.0);
```

- `cover` says which share of the texels casts here. In dense grass it is
  `grass.impostorDensity`. Where the grass gets thinner, so does its shadow, in the same way.
  You have the formula for that.
- Divide the ground into cells, each as wide as a texel of this map,
  `shadowData.cascadeTexelSize[cascade]`. Count them from the origin of the *world*. (Why not
  from the edge of the map?)
- Every 4 × 4 cells have the table once. A cell casts if (its number + 0.5) / 16 is not larger
  than `cover`. Every other one says `discard`.

**Acceptance:** on paper: how many of 16 cells cast at a cover of 0.6? How many at 0.25? Then
Checkpoint 17.

**Transfer:** in Checkpoint 17 you will find fine stripes on the bare ground. Where do they come
from? On which two axes would the cells have to lie, so that there are none?

<details>
<summary>Hint 1: the density</summary>

It is in the generation pass (Chapter 26, section 7): `along`, then `density`, and 0 beyond
`grass.maxDistance`. Copy the three lines. The place is that of the sheet.

</details>

<details>
<summary>Hint 2: every four cells</summary>

`cell.x & 3` keeps the last two bits of a whole number. For −1 that is 3, so it goes on
correctly to the left of the origin. `%` would not.

</details>

<details>
<summary>Hint 3: a table with one index</summary>

The column, plus four times the row.

</details>

<details>
<summary>Worked solution: holes in order</summary>

```glsl
// Shaders/Grass/GrassShadow.frag.glsl - Chapter 27 section 8. Writes depth only where an ordered
// dither says so: the fraction that casts is the fraction of light the grass would stop.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "GrassTypes.h"

layout(std140, set = 0, binding = 3) uniform ShadowBlock { ShadowData shadowData; };
layout(set = 1, binding = 1) uniform GrassBlock { GrassParameters grass; };

layout(location = 0) in vec3 worldPosition;
layout(location = 1) flat in uint cascade;

// A 4 x 4 Bayer matrix: each threshold once, ordered so that the first n of them
// are spread as evenly as n of 16 cells can be.
const float BAYER[16] = float[](
     0.0,  8.0,  2.0, 10.0,
    12.0,  4.0, 14.0,  6.0,
     3.0, 11.0,  1.0,  9.0,
    15.0,  7.0, 13.0,  5.0);

void main()
{
    // As full as the field is here: Chapter 26's density by distance, the same
    // expression the generation pass thins the blades with.
    float distanceToCamera = distance(worldPosition, grass.cullPosition.xyz);
    float along   = clamp((distanceToCamera - grass.densityStart) / (grass.maxDistance - grass.densityStart), 0.0, 1.0);
    float density = distanceToCamera > grass.maxDistance ? 0.0 : mix(1.0, grass.farDensity, along);
    float cover   = grass.impostorDensity * density;

    // Cells one shadow-map texel wide, fixed to the world rather than to the map,
    // so the pattern does not crawl when a cascade moves with the camera.
    ivec2 cell  = ivec2(floor(worldPosition.xz / shadowData.cascadeTexelSize[cascade]));
    uint  index = uint(cell.x & 3) + 4u * uint(cell.y & 3);
    if ((BAYER[index] + 0.5) / 16.0 > cover)
    {
        discard;   // Chapter 15 enabled what this needs: shaderDemoteToHelperInvocation
    }
}
```

At 0.6 ten cells cast, because 9.5 / 16 is 0.59 and 10.5 / 16 is 0.66. At 0.25 there are four,
one in each quarter of the table. From the edge of the map one cannot count, because the map
moves with you, in steps of whole texels. The holes would jump over the ground with every step.

**The transfer.** Two grids lie one over the other, and they do not fit. Your cells lie on the
ground, along X and Z. The texels lie across the light of the sun. If the sun stands low, a
texel is long on the ground, and it is turned, too. So the filter meets four holes here and
seven there, and near you the table is hardly better than chance. It shows what it can do if the
cells lie along the two axes of the *map*, but are still counted from the origin of the world:

```glsl
    vec4  light = shadowData.cascadeViewProjection[cascade] * vec4(worldPosition, 0.0);   // 0: seen from the origin
    ivec2 cell  = ivec2(floor(light.xy * 1024.0));   // half of the map's 2048 texels
```

With this in place of the line with `cell` the shade gets two to four times as even. (It works
because the map moves by whole texels.) The program keeps the simple line. Under the grass
hardly anybody sees the stripes.

</details>

### Checkpoint 17: shade

Build, and look down in front of your feet. The ground is dim and spotted, and the lower half of
every blade is in half shade. The shadows of the stones are as dark and sharp as before.

- **Untick "Impostor"** and tick it again. This is what a meadow looks like without a shadow.
- **"Impostor density"** at 1 is the roof, and at 0 there is nothing.
- **Look for the stripes** on a piece of bare ground. "Pull to centre" at 1 gives you some.
- **Farther out the shade gets weaker,** as the grass gets thinner. Seen from above, bare
  ground may show faint rings around you there. The table has 16 numbers, so the shade can only
  change in 16 steps, and beyond 10 m one of them comes about every 5 m. "Filter radius" 2 in
  the "Shadows" window makes them softer.

One thing it cannot do: no blade throws a shadow on the one beside it. *Ghost of Tsushima* adds
that with shadows that it works out on the screen. They are not built here.

---

## 9. A ball the blades get out of the way of

You can walk through this meadow for hours, and not one blade notices. For that somebody has to
say where something is. A ball will do.

### It rolls

The ball goes round in a circle, 2 m from its middle, a little in front of the place where you
start. In 16 seconds it has gone round once. For the first time the CPU has to know how high the
ground is. So it gets a copy of `terrainHeight`.

**Write it:**

- `terrainHeight(xz, amplitude, wavelength)`, at file scope, in C++. It is the same formula.
- `CreateBall`, called by `Setup` after the stones: Chapter 11's sphere with a radius of 1 m, a
  red material, and a node in the demo's small scene, `m_ballNode`.
- `Update` moves the node. The ball's middle is one radius above the ground. The panel says how
  large it is, and whether it is there at all.
- `Teardown` forgets the node when the scene goes.

<details>
<summary>A ball on the hills</summary>

```cpp
// GrassDemo.h. A private function, at the end of the others:
    InitializationResult CreateBall();                                                                                      // Chapter 27 section 9

// Two constants, below IMPOSTOR_CELL:
    // Chapter 27 section 9: the ball rolls round this circle.
    static constexpr float    BALL_ORBIT_RADIUS = 2.0f;    // metres
    static constexpr float    BALL_ORBIT_SPEED  = 0.4f;    // radians per second

// A member below m_propScene, and one at the end of the class:
    scene::NodeIndex               m_ballNode = scene::INVALID_NODE;
    glm::vec3                       m_ballCenter{ 0.0f };             // Chapter 27 section 9, from Update
```

In `GrassSettings`, at its end:

```cpp
    bool      interactor        = true;     // section 9: the ball
    float     interactorRadius  = 0.4f;     // metres
```

`GrassDemo.cpp`, above the namespace, and below `CreateStones`:

```cpp
// File scope, above the namespace block. Terrain.glsl's terrainHeight, on the CPU,
// for the one thing the CPU has to stand on the ground: Chapter 27 section 9's ball. Change
// one and you must change the other.
static float terrainHeight(glm::vec2 xz, float amplitude, float wavelength)
{
    const glm::vec2 p = xz * (6.2831853f / wavelength);
    const float     h = std::sin(p.x) * std::cos(0.8f * p.y)
                      + 0.50f * std::sin(1.7f * p.x + 1.3f * p.y + 1.0f)
                      + 0.25f * std::sin(-2.9f * p.x + 3.1f * p.y + 2.0f);
    return amplitude * h / 1.75f;
}
```

```cpp
// Chapter 27 section 9: a ball for the blades to get out of the way of. Chapter 11's sphere
// with a radius of one metre, scaled to the panel's radius every frame.
InitializationResult GrassDemo::CreateBall()
{
    const uint32_t material = m_propScene.AddMaterial(scene::Material{
        .name = "Ball", .baseColor = { 0.55f, 0.10f, 0.05f, 1.0f }, .roughness = 0.4f });
    auto sphere = scene::makeUvSphere(1.0f);
    sphere.submeshes[0].materialIndex = material;
    const uint32_t mesh = m_propScene.AddMesh("Ball", std::move(sphere));
    uint32_t uploaded = scene::NO_COMPONENT;
    if (auto result = m_sceneRenderer.AddMaterial(m_propScene.GetMaterial(material), uploaded); !result) { return result; }
    if (auto result = m_sceneRenderer.AddMesh(m_propScene.GetMesh(mesh).data, uploaded); !result) { return result; }
    m_ballNode = m_propScene.AddNode("Ball");
    m_propScene.SetMesh(m_ballNode, mesh);
    return InitializationResult::success();
}
```

In `Setup`, below the line with `CreateStones`:

```cpp
    if (auto result = CreateBall(); !result) { return result; }                                                        // Chapter 27 section 9
```

In `Update`, below the line with `m_deltaTime`:

```cpp
    // Chapter 27 section 9: the ball rolls round a circle in front of where the camera starts,
    // sitting on the ground - the one place the CPU needs the ground's height.
    const float     angle  = BALL_ORBIT_SPEED * m_time;
    const glm::vec2 ballXZ = glm::vec2(0.0f, 3.5f) + BALL_ORBIT_RADIUS * glm::vec2(std::cos(angle), std::sin(angle));
    const float     radius = m_settings.interactorRadius;
    m_ballCenter = glm::vec3(ballXZ.x, terrainHeight(ballXZ, m_settings.terrainAmplitude, m_settings.terrainWavelength) + radius,
                             ballXZ.y);
    scene::Transform& ball = m_propScene.EditLocal(m_ballNode);
    ball.translation = m_ballCenter;
    ball.scale = glm::vec3(radius);
    m_propScene.SetVisible(m_ballNode, m_settings.interactor);
```

In `Teardown`, below the line that empties `m_propScene`:

```cpp
    m_ballNode = scene::INVALID_NODE;
```

In the panel, a group below "Shadows from the grass":

```cpp
        if (ImGui::CollapsingHeader("Interaction"))
        {
            ImGui::Checkbox("Ball", &settings.interactor);
            pf::debug_panels::sliderFloat("Ball radius (m)", &settings.interactorRadius, 0.1f, 1.5f);
        }
```

</details>

Build. A red ball rolls over the hills, throws a shadow, and goes through the grass like a
ghost.

**Work it out:** there are two copies of one formula now, one in GLSL and one in C++. Somebody
changes one of them. What do you see?

<details>
<summary>Check your answer</summary>

The ball hangs in the air in one place and sinks into the ground in another. No compiler and no
message tells you. That is why the comment above it says that one must be changed with the
other.

(On a steep slope it sinks in a little even so. One radius straight up is not one radius away
from a slope.)

</details>

### It pushes

<a id="ch27-an-interaction-that-composes"></a>

### Attempt CH27-an-interaction-that-composes: out of the way

Write this function in `Grass.vert.glsl`, below `applyWind`. `main` calls it right after the
wind.

```glsl
void applyInteractor(inout BladeCurve curve, GrassBlade blade);
```

- `grass.interactor` has the ball's middle in `xyz` and its radius in `w`. A radius of 0 means
  that there is no ball.
- The way to the foot of the blade, on the ground, says in which direction it is pushed.
- How hard: 1 if the foot is right below the middle of the ball. 0 as soon as it is the ball's
  radius plus the blade's height away. In between it falls in a straight line.
- `P2` moves by half of the blade's height, times this number, and `P3` by one and a half times
  the height. And the blade keeps its length, as in the wind.
- On the CPU the parameters get `interactor`: the ball's middle and radius, or zeros if the
  checkbox is off.

**Acceptance:** on paper: the ball has a radius of 40 cm. A blade of 50 cm stands 45 cm away
from its middle, on the ground. How hard is it pushed? How far does its tip go, before you
give it back its length? Then Checkpoint 18.

**Transfer:** behind the ball the blades get up at once. What would you need, so that it leaves
a track that fades slowly?

<details>
<summary>Hint 1: how hard</summary>

`1 - gap / (radius + height)`, held between 0 and 1.

</details>

<details>
<summary>Hint 2: right below the ball</summary>

There the way has no length, so do not divide by it. `max(gap, 1e-4)` is enough. Such a blade
stays where it is, and nobody sees it under the ball.

</details>

<details>
<summary>Hint 3: wind and ball</summary>

`applyWind` has moved the points already. Add to them, and do not begin again with those of
`bladeCurve`. The length to keep is the one that the blade has now.

</details>

<details>
<summary>Worked solution: <code>applyInteractor</code></summary>

```glsl
// Section 9. Blades near the ball are pushed away from it, the way the wind pushes
// them: control points out, then the length restored.
void applyInteractor(inout BladeCurve curve, GrassBlade blade)
{
    float radius = grass.interactor.w;
    if (radius <= 0.0) { return; }

    vec2  away = curve.p0.xz - grass.interactor.xz;
    float gap  = length(away);
    float push = clamp(1.0 - gap / (radius + blade.shape.x), 0.0, 1.0);
    if (push <= 0.0) { return; }

    vec3  outward     = vec3(away.x, 0.0, away.y) / max(gap, 1e-4);
    float bladeLength = distance(curve.p3, curve.p0);
    curve.p2 += outward * blade.shape.x * push * 0.5;
    curve.p3 += outward * blade.shape.x * push * 1.5;
    curve.p3  = curve.p0 + normalize(curve.p3 - curve.p0) * bladeLength;
}
```

```glsl
    applyInteractor(curve, blade);    // section 9
```

In `parameters`, below `.windDirection`:

```cpp
        .interactor      = m_settings.interactor ? glm::vec4(m_ballCenter, m_settings.interactorRadius) : glm::vec4(0.0f),
```

On paper: 1 − 45 / 90 = 0.5, and 0.5 · 1.5 · 50 cm = 37.5 cm.

**The transfer.** Somebody has to remember where the ball has been. A blade cannot, because it
is made anew in every frame. So it has to be a picture that lies over the meadow and is seen
from above. Everything that walks draws itself into it, and in every frame it fades a little.
The vertex shader looks up the place of its foot. With that any number of things can walk
around. It is not built here.

</details>

### Checkpoint 18: the grass makes way

Build. Around the ball the blades lean outwards, and behind it they get up again. Make it larger
under **Interaction**, and the ring gets wider. Let the wind blow, and both add up.

Now look at your list from the beginning of this chapter. What is still on it, you may find at
the end of this page, under "Where to go from here".

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| MSVC stops with C7560 | A line of `parameters`, or `.alphaToCoverage`, is not in the order of the struct |
| All the grass is gone after a new section | `gustScale` or `viewportHeight` has no line in `parameters`. Then it is 0, and the shaders divide by it |
| Blades get longer in the wind | The tip does not keep its distance to the foot (section 2) |
| The gusts come towards you | The pattern is looked up at the place *plus* the way of the wind (section 2) |
| Blades look like bow ties | `across` is not turned to the side of `right` (section 3) |
| At 1x the distance is too dense | `minimumPixels` must be 0 there (section 4) |
| At 4x the distance is too dense | The pipeline does not turn on `alphaToCoverage`, or the shader does not write the coverage as alpha (section 4) |
| The light is on the wrong half of every second blade | The lean is added before the normal is turned round (section 5) |
| No shade at all | "Impostor" is not ticked, its density is 0, or the callback does not reach `RecordShadows` (section 8) |
| Validation names a descriptor set in the shadow pass | `RecordImpostor` has to bind set 0 again, with the layout of the grass (section 8) |
| Validation names `VUID-VkShaderModuleCreateInfo-pCode-08740` | `discard` needs a feature, `shaderDemoteToHelperInvocation` (Chapter 15, section 11) |
| The ball hangs in the air | The two formulas for the ground are not the same (section 9) |

---

## Exit check

Run `SandboxGame --demo Grass --msaa 4` with validation on, under the [hygiene every exit
check assumes](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] In the view `Clumps` the tufts have straight borders in every direction, and in the view
      `Wind` the gusts go where the panel says.
- [ ] Change the number of samples to 1x and back to 4x. At 1x "Narrowest" does nothing. Back
      at 4x the view `Coverage` is grey in the distance again.
- [ ] Against a sun at 12° the meadow glows. Switch "Highlight" there: GGX flashes, Blinn-Phong
      hardly does.
- [ ] **Predict,** and then try it for one run: `RecordImpostor` does not call `BindFrameSet`.
      What happens?
- [ ] Set "Hill height" to 2 m. The ball follows the hills.
- [ ] Choose another demo and come back, resize the window, close it: validation stays silent.
- [ ] Search for "for now" in `Demos/Grass` and `Shaders/Grass`. Nothing is left.

<details>
<summary>Check your prediction</summary>

Validation reports the first draw of the sheet: set 0 is not bound with a layout that is
compatible with its pipeline (`VUID-vkCmdDraw-None-08600`). What you see is not defined. Put the
line back.

</details>

Next: [28 — Clouds](28-Clouds.md)

---

## Where to go from here

Chapter 28 takes the points of section 1 and the arrows of section 2 into three dimensions, and
makes clouds of them. What this meadow could still get:

- **Two blades out of one.** A short blade does not need fifteen vertices. *Ghost of Tsushima*
  folds the strip in the middle and makes a second blade out of the spare ones. So short grass
  gets twice as dense for the same number of instances.
- **Shadows on the screen,** for blades that shade each other.
- **Temporal anti-aliasing** (Chapter 18, section 9). Coverage keeps a blade from falling apart
  within one frame. What changes from one frame to the next is left for this.

And one thing is left for you, as the emitters were in Chapter 21: **the color of a blade as a
ramp.** Now three colors and two mixtures make it. An artist would paint it, in a small picture.
From left to right it goes up the blade, `bladeT`. Each row is another kind of blade, and the
row is chosen by the dryness of the tuft, by the blade's own number, or by a slow noise over
the whole meadow.

<details>
<summary>Where it would go</summary>

- The picture is a combined image sampler at a new binding of set 1, uploaded with
  `uploadToImage` (Chapter 8). If a panel changes it while the program runs, Chapter 21's rule
  about waiting holds.
- In `R8G8B8A8_SRGB` only the color is encoded, and the alpha is linear. So the alpha can hold
  the roughness, and a dry tip may be duller than a fresh foot. The light that goes through
  could be a second picture.
- Use `CLAMP_TO_EDGE`, or the color of the tip leaks into the foot.
- For four or five colors a small array in `GrassParameters` is simpler. The picture is worth
  it as soon as somebody wants to paint.

</details>

<details>
<summary>Where this code goes later</summary>

You need nothing of this now. But if you look into the finished program, do not be surprised.

There the grass belongs to a class of its own, `GrassField` (the end of [Chapter 25](25-Grass-Blades.md#assembled-grass-owner)).
Its wind comes from outside: [Chapter 42](42-One-Wind.md) gives the grass, the trees and the clouds one
wind for all, which can turn without a jump, and [Chapter 53](53-Rolling-Wind.md) makes a blade swing like a
spring. [Chapters 46 to 48](46-Capturing-Grass-Clumps.md) draw whole clumps in the distance, let them throw the shadow
in place of the sheet, and choose another way than `far` for the light out there. And [page 3 of
Chapter 40](ForestsLeavesThatGlow.md) takes the light of section 7 to the leaves of the trees.

</details>

---

## Sources

Per-lesson sources and their limits: [Concept sources](ConceptSources.md#compute-vegetation-and-water).

- Eric Wohllaib, "Procedural Grass in *Ghost of Tsushima*", GDC 2021, and the accounts of it
  that Chapter 25 lists. [Its table](25-Grass-Blades.md#where-each-technique-comes-from) says which of the methods here are the game's, which of them
  only one account mentions, and which are this guide's own.
- Bill Rockenbeck, "Blowing from the West: Simulating Wind in *Ghost of Tsushima*", GDC 2021:
  the wind of the whole game, from which its grass gets the direction.
- Jasmin Patry, "Real-Time Samurai Cinema: Lighting, Atmosphere, and Tonemapping in *Ghost of
  Tsushima*", SIGGRAPH 2021: its light, for comparison.
- Ken Perlin, "Improving Noise", SIGGRAPH 2002: gradient noise and the curve of the fifth power
  (section 2).
- Steven Worley, ["A Cellular Texture Basis Function"](https://cedric.cnam.fr/~cubaud/PROCEDURAL/worley.pdf#page=2), SIGGRAPH 1996: patterns out of the
  nearest of many points. There the number of points in a square is a matter of chance, too. One
  point in each, and nine squares, are the simpler version of section 1.
- Cain Rademan, *Unity-Grass*, and 2Retr0, *GodotGrass* (GitHub): two open programs with clumps,
  wind, wider blades and rounded normals after the talk.

---

## Appendix: complete listings

The files that have grown in many places, whole, as this chapter leaves them. Use them to
compare. In `GrassTypes.h` each number has a longer comment than in section 1, now that you know
what it does, and the members of Chapter 26's Part 2 are in it. `GrassGenerate.comp.glsl` is
without Part 2. If you have done it, yours also has `occluded`, and the `if` that asks it.

<details>
<summary><code>GrassTypes.h</code>, with a comment for each number</summary>

```c
/* Shaders/Grass/GrassTypes.h - the grass demo's C++/GLSL twins. GLSL includes it as
   "GrassTypes.h", C++ as "Grass/GrassTypes.h". */
#ifndef PF_GRASS_TYPES_H
#define PF_GRASS_TYPES_H

#include "SharedShaderTypes.h"   /* the vec4 and uint aliases, on the C++ side */

#ifdef __cplusplus
    namespace pf::demos::grass {
    using shared::vec4;
    using shared::mat4;
    using shared::uint;
#endif

/* What the fragment shaders draw instead of the lit color (GrassParameters::debugView). */
#define GRASS_VIEW_SHADED   0u
#define GRASS_VIEW_STRIP    1u   /* segments as bands, left edge red, right edge green */
#define GRASS_VIEW_NORMALS  2u   /* the normal the light sees, as a color */
#define GRASS_VIEW_LOD      3u   /* Chapter 26: LOD 0 green, morphing yellow, LOD 1 blue */
#define GRASS_VIEW_TILES    4u   /* Chapter 26: a color per tile */
#define GRASS_VIEW_CLUMPS   5u   /* Chapter 27: a color per clump */
#define GRASS_VIEW_WIND     6u   /* Chapter 27: gust strength, blue calm to red */
#define GRASS_VIEW_EDGE_ON  7u   /* Chapter 27: how edge-on the blade is, dark grey to yellow */
#define GRASS_VIEW_COVERAGE 8u   /* Chapter 27: the coverage alpha-to-coverage gets */

/* Chapter 27 section 7: which highlight the blades get (GrassParameters::highlightModel). */
#define GRASS_HIGHLIGHT_GGX         0u   /* Chapter 15's microfacet lobe */
#define GRASS_HIGHLIGHT_BLINN_PHONG 1u   /* the older normalized Blinn-Phong lobe, to compare */

/* One blade. std430, set 1 binding 0, read by the vertex shader with gl_InstanceIndex. */
struct GrassBlade
{
    vec4 rootAndFacing;   /* xyz: the root on the ground, world metres (Chapter 26: the generation
                             pass fills y); w: facing, radians about +Y */
    vec4 shape;           /* x height (m), y width at the root (m), z tilt 0..1, w bend 0..1 */
    vec4 variation;       /* Chapter 27. x: the blade's own random number, 0..1; y: gust strength
                             where it stands, 0..1; z: its clump's dryness, 0..1; w: its clump's
                             random number, 0..1 */
};

/* Everything the panel edits. std140, set 1 binding 1, one buffer per frame in flight. */
struct GrassParameters
{
    vec4 rootColor;       /* linear rgb: the panel's sRGB, converted on the CPU */
    vec4 tipColor;        /* linear rgb */
    vec4 groundColor;     /* linear rgb */
    vec4 terrainShape;    /* x amplitude (m), y wavelength (m), zw unused */
    uint debugView;       /* GRASS_VIEW_* */
    uint padding0;
    uint padding1;
    uint padding2;
    /* Chapter 26: generation, culling, and LOD. */
    vec4  frustumPlanes[6]; /* the culling camera's planes: xyz inward unit normal, w distance */
    vec4  cullPosition;     /* xyz: culling camera; w: conservative screen-width expansion, metres */
    vec4  shapeMin;         /* the smallest height, width, tilt, and bend a blade is given */
    vec4  shapeMax;         /* and the largest */
    float tileSize;         /* metres */
    uint  bladesPerSide;    /* candidates per tile: bladesPerSide * bladesPerSide */
    uint  capacity0;        /* blades LOD 0's region holds; LOD 1's region starts here */
    uint  capacity1;        /* blades LOD 1's region holds */
    float lodDistance;      /* metres: LOD 0 nearer than this, LOD 1 beyond */
    float morphBand;        /* metres: the last stretch before lodDistance (section 6) */
    float densityStart;     /* metres: every candidate grows nearer than this */
    float maxDistance;      /* metres: none grows beyond this */
    float farDensity;       /* the fraction of candidates still growing at maxDistance */
    float fadeBand;         /* a stretch of the density, 0..1 (section 7) */
    uint  padding3;
    uint  padding4;
    /* Chapter 26 section 9 (optional): occlusion against last frame's depth. Zero without it. */
    mat4  occlusionViewProjection;  /* last frame's viewProjection: the one its depth was drawn with */
    vec4  occlusionPyramid;         /* xy: level 0's size in texels, z: its level count, w: 1 to test */
    /* Chapter 27: the look. */
    vec4  dryColor;         /* linear rgb: the color dry clumps' tips drift toward */
    vec4  windDirection;    /* xy: unit vector the wind blows along, in world xz; zw unused */
    vec4  interactor;       /* section 9: xyz centre of a sphere that pushes blades aside; w radius, 0 = none */
    float windSpeed;        /* metres per second the gusts travel */
    float windStrength;     /* 0..1: scales every gust */
    float gustScale;        /* metres across one gust */
    float gustLean;         /* how far a full gust leans a blade, in blade heights */
    float swayFrequency;    /* hertz */
    float swayAmount;       /* how far the sway leans a blade, in blade heights */
    float clumpSize;        /* metres between clump centres */
    float clumpPull;        /* 0..1: how far blades move toward their clump's centre */
    float clumpFacing;      /* 0..1: how far blades turn to face their clump's way */
    float clumpHeight;      /* 0..1: how much clumps differ in height */
    float clumpDryness;     /* 0..1: how far a clump's tips can drift toward dryColor */
    float thicken;          /* 0..1: how much of its lost width an edge-on blade gets back */
    float roundness;        /* 0..1: how far the normals tilt outward across the blade */
    float translucency;     /* how much sunlight comes through a blade */
    float roughness;        /* 0..1: Chapter 15's perceptual roughness; both highlights read it */
    float specular;         /* the highlight's reflectance head-on: Chapter 15's F0 */
    float rootOcclusion;    /* 0..1: the light that reaches the root */
    float farBlendStart;    /* metres: from here normals and occlusion fade toward the ground's */
    float minimumPixels;    /* the narrowest a blade is drawn, in pixels; 0 = no clamp */
    float viewportHeight;   /* pixels */
    float time;             /* seconds */
    float impostorHeight;   /* section 8: how high the shadow stand-in floats, in mean blade heights */
    float impostorDensity;  /* section 8: the fraction of it that casts where the grass is full */
    uint  highlightModel;   /* section 7: GRASS_HIGHLIGHT_* */
};

/* Chapter 26: one visible tile, written by the CPU each frame. std430, set 1 binding 2. */
struct GrassTile
{
    int  x;               /* the tile covers [x, x + 1) * tileSize in world x */
    int  z;               /* and [z, z + 1) * tileSize in world z */
    uint padding0;
    uint padding1;
};

/* Chapter 26: what the generation pass counts. std430, set 1 binding 3. */
struct GrassCounters
{
    uint lodCount[2];     /* blades appended to each LOD's region; may run past its capacity */
    uint occluded;        /* section 9: candidates the depth pyramid hid */
    uint padding0;
};

/* Push constants, vertex stage, shared by every grass pipeline; each reads what it needs. */
struct GrassPush
{
    vec4 terrainGrid;     /* xy: world xz of the grid's corner, z: cell size (m), w: cells per side */
    uint segmentCount;    /* Chapter 26: 7 for LOD 0, 3 for LOD 1 */
    uint cascade;         /* Chapter 27 section 8: the shadow cascade the impostor is drawn into */
    uint padding1;
    uint padding2;
};

#ifdef __cplusplus
    static_assert(sizeof(GrassBlade) == 48, "GrassBlade layout drifted.");
    static_assert(sizeof(GrassParameters) == 496, "GrassParameters layout drifted.");
    static_assert(offsetof(GrassParameters, dryColor) == 352, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, windSpeed) == 400, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, debugView) == 64, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, frustumPlanes) == 80, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, tileSize) == 224, "GrassParameters alignment drifted.");
    static_assert(offsetof(GrassParameters, occlusionViewProjection) == 272, "GrassParameters alignment drifted.");
    static_assert(sizeof(GrassTile) == 16, "GrassTile layout drifted.");
    static_assert(sizeof(GrassCounters) == 16, "GrassCounters layout drifted.");
    static_assert(sizeof(GrassPush) == 32, "GrassPush layout drifted.");
    }
#endif

#endif
```

</details>

<details>
<summary><code>GrassGenerate.comp.glsl</code></summary>

```glsl
// Shaders/Grass/GrassGenerate.comp.glsl - a blade for every candidate of every tile (Chapter 26).
#version 450
#extension GL_GOOGLE_include_directive : require

#include "Random.glsl"
#include "GrassTypes.h"
#include "GrassCompute.glsl"
#include "Noise.glsl"         // Chapter 27 section 2
#include "Terrain.glsl"

layout(local_size_x = 64) in;

// A sphere is outside when it is wholly behind any one of the six planes.
bool sphereInFrustum(vec3 center, float radius)
{
    for (int i = 0; i < 6; ++i)
    {
        vec4 plane = grass.frustumPlanes[i];
        if (dot(plane.xyz, center) + plane.w < -radius) { return false; }
    }
    return true;
}

// Chapter 27 section 1: choose the nearest centre among nine searched cells.
// One centre per coarse cell, jittered inside it. The fixed search can miss
// closer centres outside this neighborhood; it does not guarantee their rank.
void nearestClump(vec2 xz, out vec2 center, out uint clumpHash)
{
    ivec2 home = ivec2(floor(xz / grass.clumpSize));
    float best = 1e30;
    for (int dz = -1; dz <= 1; ++dz)
    {
        for (int dx = -1; dx <= 1; ++dx)
        {
            ivec2 cell  = home + ivec2(dx, dz);
            uint  hash  = pcgHash(uint(cell.x) ^ pcgHash(uint(cell.y) ^ 0x9E3779B9u));
            uint  state = hash;
            vec2  point = (vec2(cell) + vec2(randomFloat(state), randomFloat(state))) * grass.clumpSize;
            float d     = dot(xz - point, xz - point);
            if (d < best)
            {
                best      = d;
                center    = point;
                clumpHash = hash;
            }
        }
    }
}

// Chapter 27 section 2: gust strength where a blade stands, 0 calm to 1 a full gust. Two
// octaves of noise, the whole field sliding downwind at windSpeed.
float gustStrength(vec2 xz)
{
    vec2  drift = grass.windDirection.xy * grass.windSpeed * grass.time;
    vec2  p     = (xz - drift) / grass.gustScale;
    float n     = gradientNoise(p) + 0.5 * gradientNoise(p * 2.03 + vec2(17.0, 31.0));
    return clamp(0.5 + n, 0.0, 1.0) * grass.windStrength;
}

void main()
{
    // x: which candidate in the tile; y: which tile.
    uint perSide   = grass.bladesPerSide;
    uint candidate = gl_GlobalInvocationID.x;
    if (candidate >= perSide * perSide) { return; }   // the last workgroup of a row may not be full
    GrassTile tile = tiles[gl_WorkGroupID.y];

    // The cell's WORLD coordinates name the blade, so the same blade grows in the
    // same place whichever tile list, frame, or invocation produced it.
    ivec2 cell  = ivec2(tile.x, tile.z) * int(perSide) + ivec2(candidate % perSide, candidate / perSide);
    uint  state = pcgHash(uint(cell.x) ^ pcgHash(uint(cell.y)));

    float spacing = grass.tileSize / float(perSide);
    vec2  xz      = (vec2(cell) + vec2(randomFloat(state), randomFloat(state))) * spacing;

    // Chapter 27 section 1. Clumps: choose the nearest searched centre, move part of the
    // way toward it, and take the clump's height and facing as well as your own. The
    // root's height is found after the move.
    vec2 clumpCenter;
    uint clumpHash;
    nearestClump(xz, clumpCenter, clumpHash);
    xz = mix(xz, clumpCenter, grass.clumpPull * randomFloat(state));

    uint  clumpState     = clumpHash;
    float clumpHeight    = 1.0 + grass.clumpHeight * (2.0 * randomFloat(clumpState) - 1.0);
    float clumpFacing    = randomFloat(clumpState) * 6.2831853;
    float clumpDryness   = randomFloat(clumpState) * grass.clumpDryness;
    float clumpVariation = randomFloat(clumpState);
    vec3  root    = vec3(xz.x, terrainHeight(xz, grass.terrainShape), xz.y);

    // Thinning: each blade draws its own cut once, and grows while the density
    // where it stands is above it.
    float distanceToCamera = distance(root, grass.cullPosition.xyz);
    float along   = clamp((distanceToCamera - grass.densityStart) / (grass.maxDistance - grass.densityStart), 0.0, 1.0);
    float density = distanceToCamera > grass.maxDistance ? 0.0 : mix(1.0, grass.farDensity, along);
    float cut     = randomFloat(state);
    if (cut >= density) { return; }
    float grow    = clamp((density - cut) / grass.fadeBand, 0.0, 1.0);

    vec4 shape = mix(grass.shapeMin, grass.shapeMax,
                     vec4(randomFloat(state), randomFloat(state), randomFloat(state), randomFloat(state)));
    shape.x  *= clumpHeight;   // Chapter 27 section 1
    shape.xy *= grow;

    // Every point of the blade is within its height of the root, and its edges
    // within half its width more. Chapter 27: the wind and the ball lean a blade
    // but keep its length (sections 2 and 9); its control points then stay within
    // twice its height of the root, so the sphere doubles.
    float radius = 2.0 * shape.x + shape.y + grass.cullPosition.w;
    if (!sphereInFrustum(root, radius)) { return; }

    // Chapter 27 section 1. Facing: the blade's own, turned part of the way toward its clump's.
    float ownFacing = randomFloat(state) * 6.2831853;
    vec2  facingDir = mix(vec2(sin(ownFacing), cos(ownFacing)), vec2(sin(clumpFacing), cos(clumpFacing)), grass.clumpFacing);
    float facing    = dot(facingDir, facingDir) > 1e-6 ? atan(facingDir.x, facingDir.y) : clumpFacing;

    GrassBlade blade;
    blade.rootAndFacing = vec4(root, facing);
    blade.shape         = shape;
    blade.variation     = vec4(randomFloat(state), gustStrength(xz), clumpDryness, clumpVariation);   // Chapter 27

    // Append to the LOD's region. Check-and-skip: the count may run past the
    // capacity, the write may not.
    uint  lod      = distanceToCamera < grass.lodDistance ? 0u : 1u;
    uint  capacity = lod == 0u ? grass.capacity0 : grass.capacity1;
    uint  slot     = atomicAdd(counters.lodCount[lod], 1u);
    if (slot < capacity)
    {
        blades[(lod == 0u ? 0u : grass.capacity0) + slot] = blade;
    }
}
```

</details>

<details>
<summary><code>Grass.vert.glsl</code></summary>

```glsl
// Shaders/Grass/Grass.vert.glsl - Chapter 26's version: either LOD (section 5).
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"
#include "Random.glsl"
#include "GrassTypes.h"
#include "BladeShape.glsl"

layout(set = 1, binding = 0, std430) readonly buffer BladeBlock { GrassBlade blades[]; };
layout(set = 1, binding = 1) uniform GrassBlock { GrassParameters grass; };
layout(push_constant) uniform GrassPushBlock { GrassPush push; };

layout(location = 0) out vec3  worldPosition;
layout(location = 1) out vec3  worldNormal;
layout(location = 2) out float bladeT;
layout(location = 3) out float bladeSide;
layout(location = 4) out vec3  debugColor;   // what the LOD and tile views show
layout(location = 5) out vec3  roundOffset;    // section 5: added to the normal after the flip
layout(location = 6) out vec4  bladeData;      // x: the blade's random number, y: gust, z: dryness, w: coverage

// Section 2. The upper control points move downwind, then the tip is pulled back
// to the blade's length: it leans, it does not stretch.
void applyWind(inout BladeCurve curve, GrassBlade blade)
{
    float height   = blade.shape.x;
    float gust     = blade.variation.y;
    vec3  downwind = vec3(grass.windDirection.x, 0.0, grass.windDirection.y);

    // Every blade sways on its own phase, so neighbours never move in step; gusts
    // lean it further and make it sway harder.
    float phase = 6.2831853 * (blade.variation.x + grass.swayFrequency * grass.time);
    float lean  = gust * grass.gustLean + sin(phase) * grass.swayAmount * (0.3 + gust);

    float bladeLength = distance(curve.p3, curve.p0);
    curve.p2 += downwind * height * lean * 0.5;
    curve.p3 += downwind * height * lean;
    curve.p3  = curve.p0 + normalize(curve.p3 - curve.p0) * bladeLength;
}

// Section 9. Blades near the ball are pushed away from it, the way the wind pushes
// them: control points out, then the length restored.
void applyInteractor(inout BladeCurve curve, GrassBlade blade)
{
    float radius = grass.interactor.w;
    if (radius <= 0.0) { return; }

    vec2  away = curve.p0.xz - grass.interactor.xz;
    float gap  = length(away);
    float push = clamp(1.0 - gap / (radius + blade.shape.x), 0.0, 1.0);
    if (push <= 0.0) { return; }

    vec3  outward     = vec3(away.x, 0.0, away.y) / max(gap, 1e-4);
    float bladeLength = distance(curve.p3, curve.p0);
    curve.p2 += outward * blade.shape.x * push * 0.5;
    curve.p3 += outward * blade.shape.x * push * 1.5;
    curve.p3  = curve.p0 + normalize(curve.p3 - curve.p0) * bladeLength;
}

void main()
{
    // gl_InstanceIndex includes the draw's firstInstance: LOD 1's draw starts at
    // capacity0, so it reads LOD 1's region without knowing it has one.
    GrassBlade blade = blades[gl_InstanceIndex];
    BladeCurve curve = bladeCurve(blade);
    applyWind(curve, blade);          // section 2
    applyInteractor(curve, blade);    // section 9

    uint  segment     = uint(gl_VertexIndex) / 2u;           // 0 .. push.segmentCount
    float side        = (gl_VertexIndex & 1) == 0 ? -1.0 : 1.0;
    bool  lowLod      = push.segmentCount == LOW_SEGMENTS;
    uint  highSegment = lowLod ? LOW_TO_HIGH[segment] : segment;
    float t           = segmentT(highSegment);

    vec3 position = bladeEdge(curve, t, side);
    vec3 normal   = bladeNormal(curve, t);

    // LOD 0 near the switch distance slides its vertices onto LOD 1's straight
    // segments. At morph = 1 the two outlines are the same.
    float morph = 0.0;
    if (!lowLod)
    {
        float distanceToCamera = distance(blade.rootAndFacing.xyz, grass.cullPosition.xyz);
        morph = smoothstep(grass.lodDistance - grass.morphBand, grass.lodDistance, distanceToCamera);

        uint  low = highSegment < LOW_TO_HIGH[1] ? 0u : (highSegment < LOW_TO_HIGH[2] ? 1u : 2u);
        float ta  = segmentT(LOW_TO_HIGH[low]);
        float tb  = segmentT(LOW_TO_HIGH[low + 1u]);
        float f   = (t - ta) / (tb - ta);
        vec3  onLowLod   = mix(bladeEdge(curve, ta, side), bladeEdge(curve, tb, side), f);
        vec3  lowLodNormal = normalize(mix(bladeNormal(curve, ta), bladeNormal(curve, tb), f));
        position = mix(position, onLowLod, morph);
        normal   = normalize(mix(normal, lowLodNormal, morph));
    }

    // Section 3. In view space, "how edge-on" and "how wide on screen" are easy to ask.
    vec3  viewPosition = (frame.view * vec4(position, 1.0)).xyz;
    vec3  viewNormal   = mat3(frame.view) * normal;
    vec3  viewTangent  = mat3(frame.view) * bezierDerivative(curve, t);
    vec3  viewRight    = mat3(frame.view) * curve.right;
    float edgeOn       = 1.0 - abs(dot(viewNormal, normalize(-viewPosition)));

    // Across the blade as the screen sees it: perpendicular to its projected
    // tangent, pointing the way its right edge does.
    vec2 across = vec2(viewTangent.y, -viewTangent.x);
    across = dot(across, across) > 1e-12 ? normalize(across) : vec2(1.0, 0.0);
    if (dot(across, viewRight.xy) < 0.0) { across = -across; }

    float halfWidth = 0.5 * curve.width * (1.0 - t * t);
    float widen     = grass.thicken * edgeOn * halfWidth;

    // Section 4. A blade narrower than minimumPixels is drawn that wide, and its
    // fragments carry the fraction of it that is really blade.
    float pixelsPerMetre = abs(frame.projection[1][1]) * 0.5 * grass.viewportHeight / max(-viewPosition.z, 1e-3);
    float drawnWidth     = 2.0 * (halfWidth + widen) * pixelsPerMetre;
    float coverage       = 1.0;
    if (grass.minimumPixels > 0.0 && halfWidth > 0.0 && drawnWidth < grass.minimumPixels)
    {
        coverage = drawnWidth / grass.minimumPixels;
        widen    = 0.5 * grass.minimumPixels / pixelsPerMetre - halfWidth;
    }

    // The view matrix's rotation is orthonormal, so its transpose takes the
    // offset back to world space.
    vec3 viewOffset = vec3(across * side * widen, 0.0);
    worldPosition   = position + transpose(mat3(frame.view)) * viewOffset;
    worldNormal     = normal;
    bladeT          = t;
    bladeSide       = side;
    roundOffset     = curve.right * side * grass.roundness;              // section 5
    bladeData       = vec4(blade.variation.xyz, coverage);

    if (grass.debugView == GRASS_VIEW_TILES)
    {
        ivec2 tile = ivec2(floor(blade.rootAndFacing.xz / grass.tileSize));
        uint  hash = pcgHash(uint(tile.x) ^ pcgHash(uint(tile.y)));
        debugColor = vec3(hash & 255u, (hash >> 8) & 255u, (hash >> 16) & 255u) / 255.0;
    }
    else if (grass.debugView == GRASS_VIEW_CLUMPS)
    {
        uint hash  = pcgHash(uint(blade.variation.w * 16777215.0));
        debugColor = vec3(hash & 255u, (hash >> 8) & 255u, (hash >> 16) & 255u) / 255.0;
    }
    else if (grass.debugView == GRASS_VIEW_WIND)
    {
        debugColor = mix(vec3(0.1, 0.2, 0.9), vec3(1.0, 0.3, 0.1), blade.variation.y);
    }
    else if (grass.debugView == GRASS_VIEW_EDGE_ON)
    {
        debugColor = mix(vec3(0.15), vec3(1.0, 0.9, 0.1), edgeOn);
    }
    else
    {
        debugColor = lowLod ? vec3(0.1, 0.3, 0.9) : mix(vec3(0.1, 0.8, 0.1), vec3(0.9, 0.8, 0.1), morph);
    }

    gl_Position = frame.viewProjection * vec4(worldPosition, 1.0);
}
```

</details>

<details>
<summary><code>Grass.frag.glsl</code></summary>

```glsl
// Shaders/Grass/Grass.frag.glsl
#version 450
#extension GL_GOOGLE_include_directive : require

#include "FrameBlock.glsl"
#include "Lights.glsl"
#include "Shadows.glsl"
#include "PreviewSurface.glsl"   // section 7: Chapter 15's specular terms, and PI
#include "GrassTypes.h"
#include "Terrain.glsl"          // section 6: the ground's normal

layout(set = 1, binding = 1) uniform GrassBlock { GrassParameters grass; };
layout(set = 0, binding = 10) uniform samplerCube skyDiffuse;   // Chapter 25 section 8: Chapter 24's sky light, E / pi

layout(location = 0) in  vec3  worldPosition;
layout(location = 1) in  vec3  worldNormal;
layout(location = 2) in  float bladeT;
layout(location = 3) in  float bladeSide;
layout(location = 4) in  vec3  debugColor;
layout(location = 5) in  vec3  roundOffset;
layout(location = 6) in  vec4  bladeData;
layout(location = 0) out vec4  outColor;

void main()
{
    // One triangle, two faces: light the face you are looking at - then, section 5,
    // tilt it across the blade so the blade shades as if it were rounded.
    vec3  faceNormal   = normalize(worldNormal) * (gl_FrontFacing ? 1.0 : -1.0);
    vec3  normal       = normalize(faceNormal + roundOffset);
    vec3  toCamera     = normalize(frame.cameraPosition.xyz - worldPosition);
    float viewDistance = distance(frame.cameraPosition.xyz, worldPosition);

    // Section 6. Far away a blade is a pixel or less: it takes the ground's normal,
    // and the dark at its root fades, so the field reads as one surface.
    float far = smoothstep(grass.farBlendStart, grass.maxDistance, viewDistance);
    normal    = normalize(mix(normal, terrainNormal(worldPosition.xz, grass.terrainShape), far));

    if (grass.debugView == GRASS_VIEW_STRIP)
    {
        float band = mod(min(floor(clamp(bladeT, 0.0, 1.0) * 7.0), 6.0), 2.0) < 1.0 ? 1.0 : 0.6;
        outColor = vec4(band * (bladeSide < 0.0 ? vec3(0.9, 0.1, 0.1) : vec3(0.1, 0.9, 0.1)), 1.0);
        return;
    }
    if (grass.debugView == GRASS_VIEW_NORMALS)
    {
        outColor = vec4(normal * 0.5 + 0.5, 1.0);
        return;
    }
    if (grass.debugView == GRASS_VIEW_COVERAGE)
    {
        outColor = vec4(vec3(bladeData.w), 1.0);
        return;
    }
    if (grass.debugView >= GRASS_VIEW_CLUMPS)   // clumps, wind, edge-on: unlit, to read the numbers
    {
        outColor = vec4(debugColor, 1.0);
        return;
    }

    // Root to tip, each blade a little lighter or darker, and dry clumps' tips
    // drifting toward straw (section 1). Less light reaches the root (section 7).
    vec3  tip       = mix(grass.tipColor.rgb, grass.dryColor.rgb, bladeData.z);
    vec3  albedo    = mix(grass.rootColor.rgb, tip, bladeT) * (0.85 + 0.3 * bladeData.x);
    float occlusion = mix(mix(grass.rootOcclusion, 1.0, bladeT), 1.0, far);
    if (grass.debugView == GRASS_VIEW_LOD || grass.debugView == GRASS_VIEW_TILES)
    {
        albedo = debugColor * (0.35 + 0.65 * bladeT);   // still lit, so the shapes stay readable
    }

    float viewDepth = -(frame.view * vec4(worldPosition, 1.0)).z;   // Chapter 17's cascade choice
    // Chapter 25 section 8: Chapter 24's switch - the sky's light around the normal, or Chapter 16's constant.
    vec3 ambient = frame.ambientMode == AMBIENT_SKY ? texture(skyDiffuse, normal).rgb : lightHeader.ambient.rgb;
    vec3 color   = albedo * occlusion * ambient;
    if (lightHeader.sunIndex >= 0)
    {
        vec3  L;
        vec3  irradiance = lightIrradiance(lights[lightHeader.sunIndex], worldPosition, L);
        float shadow     = sunShadow(worldPosition, faceNormal, viewDepth);

        float diffuse = max(dot(normal, L), 0.0);

        // Light through the blade: the sun on the face we cannot see, strongest
        // when we look toward the sun.
        float through = max(dot(-faceNormal, L), 0.0)
                      * (0.25 + 0.75 * pow(max(dot(-toCamera, L), 0.0), 4.0));

        // The highlight: Chapter 15's specular term, GGX or normalized Blinn-Phong, at the
        // rounded normal. One roughness drives both; every invocation takes the same branch.
        vec3  halfway   = normalize(L + toCamera);
        float NdotH     = max(dot(normal, halfway), 0.0);
        float roughness = max(grass.roughness, MIN_ROUGHNESS);
        float alpha     = roughness * roughness;
        vec3  fresnel   = schlickFresnel(vec3(grass.specular), vec3(1.0), max(dot(toCamera, halfway), 0.0));
        vec3  highlight;
        if (grass.highlightModel == GRASS_HIGHLIGHT_GGX)
        {
            float NdotL = max(diffuse, 1e-4);
            float NdotV = max(dot(normal, toCamera), 1e-4);
            highlight = fresnel * ggxDistribution(NdotH, alpha) * smithGeometry(NdotV, NdotL, alpha)
                      / (4.0 * NdotL * NdotV);
        }
        else
        {
            highlight = fresnel * blinnPhongLobe(NdotH, alpha);   // comparison mapping: n = 2 / alpha^2 - 2; lobe shapes differ
        }
        highlight *= 1.0 - far;   // section 6: a pixel-sized blade's highlight is sparkle

        color += irradiance * shadow
               * (albedo * occlusion / PI * (diffuse + grass.translucency * through) + highlight * diffuse);
    }
    // Section 4: alpha is the coverage the width clamp left; alpha-to-coverage
    // turns it into samples at 2x and up, and nothing reads it at 1x.
    outColor = vec4(color * cascadeDebugColor(viewDepth), bladeData.w);
}
```

</details>

<details>
<summary>The end of <code>GrassSettings</code>, and the end of <code>parameters</code> in <code>WriteFrameBuffers</code></summary>

```cpp
    // Chapter 27
    float     clumpSize         = 1.5f;     // section 1: metres between clump centres
    float     clumpPull         = 0.35f;    // 0..1: how far blades move toward their clump's centre
    float     clumpFacing       = 0.6f;     // 0..1: how far blades turn toward their clump's facing
    float     clumpHeight       = 0.4f;     // 0..1: how much clumps differ in height
    float     clumpDryness      = 0.5f;     // 0..1: how far a clump's tips can turn toward dryColor
    glm::vec3 dryColor   { 0.70f, 0.62f, 0.33f };   // sRGB: straw
    float     windAngle         = 20.0f;    // section 2: degrees, turning from -Z toward +X, where the wind blows to
    float     windSpeed         = 3.0f;     // metres per second the gusts travel
    float     windStrength      = 0.6f;     // 0..1
    float     gustScale         = 15.0f;    // metres across one gust
    float     gustLean          = 0.35f;    // how far a full gust leans a blade, in blade heights
    float     swayFrequency     = 0.8f;     // hertz
    float     swayAmount        = 0.06f;    // in blade heights
    float     thicken           = 0.6f;     // section 3: 0..1
    float     minimumPixels     = 1.0f;     // section 4: pixels
    float     roundness         = 0.5f;     // section 5: 0..1
    float     translucency      = 1.0f;     // section 7
    int       highlightModel    = 0;        // GRASS_HIGHLIGHT_*: GGX, Chapter 15's
    float     roughness         = 0.43f;    // 0..1, for either highlight
    float     specular          = 0.08f;
    float     rootOcclusion     = 0.3f;     // 0..1: the light that reaches the root
    float     farBlendStart     = 25.0f;    // section 6: metres
    bool      grassShadows      = true;     // section 8: the impostor in the shadow map
    float     impostorHeight    = 0.6f;     // in mean blade heights
    float     impostorDensity   = 0.6f;     // the fraction that casts where the field is full
    bool      interactor        = true;     // section 9: the ball
    float     interactorRadius  = 0.4f;     // metres
```

```cpp
        // Chapter 27.
        .dryColor        = glm::vec4(scene::srgbToLinear(m_settings.dryColor), 1.0f),
        .windDirection   = { std::sin(windAngle), -std::cos(windAngle), 0.0f, 0.0f },
        .interactor      = m_settings.interactor ? glm::vec4(m_ballCenter, m_settings.interactorRadius) : glm::vec4(0.0f),
        .windSpeed       = m_settings.windSpeed,
        .windStrength    = m_settings.windStrength,
        .gustScale       = m_settings.gustScale,
        .gustLean        = m_settings.gustLean,
        .swayFrequency   = m_settings.swayFrequency,
        .swayAmount      = m_settings.swayAmount,
        .clumpSize       = m_settings.clumpSize,
        .clumpPull       = m_settings.clumpPull,
        .clumpFacing     = m_settings.clumpFacing,
        .clumpHeight     = m_settings.clumpHeight,
        .clumpDryness    = m_settings.clumpDryness,
        .thicken         = m_settings.thicken,
        .roundness       = m_settings.roundness,
        .translucency    = m_settings.translucency,
        .roughness       = m_settings.roughness,
        .specular        = m_settings.specular,
        .rootOcclusion   = m_settings.rootOcclusion,
        .farBlendStart   = std::min(m_settings.farBlendStart, m_settings.maxDistance - 0.01f),
        // Chapter 27 section 4: the clamp needs samples to turn coverage into; at 1x it stays off.
        .minimumPixels   = m_context.formats.samples > VK_SAMPLE_COUNT_1_BIT ? m_settings.minimumPixels : 0.0f,
        .viewportHeight  = m_viewportHeight,
        .time            = m_time,
        .impostorHeight  = m_settings.impostorHeight,
        .impostorDensity = m_settings.impostorDensity,
        .highlightModel  = static_cast<uint>(m_settings.highlightModel),
```

</details>
