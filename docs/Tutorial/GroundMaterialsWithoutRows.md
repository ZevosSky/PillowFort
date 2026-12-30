# 38 — Ground Materials, page 4: how people solved tiling

**Chapter 38's pages:** [1. Part 1 — What the ground is made of](38-Ground-Materials.md) · [2. Part 2 — Up
close](GroundMaterialsCloseUp.md) · [3. Part 3 — Cliffs and distance](GroundMaterialsSteepAndFar.md) · **4. Part 4 — Optional: one tile further
on**.

A photograph lies on the ground again and again, side by side. So every stone has a twin, one
tile further on. People have fought with this for as long as games have had textures. On
this page you try what they tried, one after the other. And you measure how far each of them
gets you.

| Checkpoint | What you write | What you look at |
| --- | --- | --- |
| 19, in section 12 | Nothing yet | The border between grass and soil |
| 20, end of section 12 | Two numbers for each photograph | Twelve bars |
| 21, end of section 13 | Another place for every tile | The bars, and the beach |
| 22, in section 14 | A grid of triangles | The ground in three colors |
| 23, end of section 14 | Copies that lie over each other | The bars, a wall from nearby, and **Show reads** |
| 24, end of section 15 | Who is seen, and who is read | The same three |
| 25, end of section 16 | A turn for every copy | Small domes, then the beach |
| 26, end of section 17 | Two lines for the rock | The cliff, and what all of it costs |
| 27, end of section 18 | One race in place of three contests | A time, and what it hangs on |

**Prerequisites:** [page 3](GroundMaterialsSteepAndFar.md), with its program at Checkpoint 18. This page builds on
`Projection` from [section 6](GroundMaterialsCloseUp.md#6-tiling-in-metres-derivatives-before-branches-and-a-tint), on the contest of heights from [section 8](GroundMaterialsCloseUp.md#8-where-two-layers-meet), and on the
rock from three sides of [section 9](GroundMaterialsSteepAndFar.md#9-rock-from-three-sides). You will also meet `bumped` and the domes of
[section 7](GroundMaterialsCloseUp.md#7-bumps-without-tangents), **Show reads** from [section 11](GroundMaterialsSteepAndFar.md#11-what-it-costs), and `treeInCell` from Chapter 37, [section
6](ObjectsLevelsAndTrees.md#6-where-the-forest-grows). No later chapter needs this page. It fits into a later program as well.

**Where the code goes:** nearly all of it into `GroundMaterials.glsl`. No file is new, and
no picture is changed.

What you build here hangs on a box, **Copies**. Yours starts empty, that of the finished program
ticked. Reads and times in later chapters are those without it.

<a id="ground-without-rows"></a>

# Part 4 — Optional: one tile further on (sections 12–18)

## 12. A number for the rows

Press **Stream**. You stand two metres above the grass, and in front of you it thins out into
brown soil. In the middle of the window, where green turns into brown, there are rows. **Which
way do they run, and how far is one from the next?** (There is no ruler in the window. But you
know how wide the photographs are.)

Then tap **E** until the panel says that the camera is about 15 m above the ground. Look down
at the same border.

<details>
<summary>Check your answers</summary>

They run straight away from you. That is why they fan out from one point, like the furrows of
a ploughed field. They are the soil's: its photograph is turned by 137 degrees, and from this
place you look along it.

They are 1.4 m apart, as wide as that photograph is (section 6). From above, the border looks
knitted: one small pattern, again and again.

</details>

### Checkpoint 19: the border at the stream

You have typed nothing. Remember this place, because you will come back to it after every
step.

**Work it out:** the grass comes back every 1.4 m as well. Why do you see the rows here, and
hardly in the middle of the meadow?

<details>
<summary>Check your answer</summary>

In the meadow, light green stands beside dark green. Here green stands beside brown. The
contest of section 8 decides which of the two you see, and it asks the heights. The heights
repeat, too. So the same clods of earth win in every tile.

</details>

### And the rock?

Now press **Cliff**, hold **E** until you are 500 m high, and look level at the face, as in
section 9. The rock's photograph is 8 m wide. At Checkpoint 16 you searched for a stone's
twin here, and it was hard to find.

Has this rock no rows, then? Or do you only not see them? Your eye cannot settle that. A
number can.

Take a place on the ground by chance. *a* is how bright it is there, and *b* how bright it is
one tile further on. Do that for many places. If *b* is always the same as *a*, everything
comes back. If *b* knows nothing of *a*, nothing does.

Multiply the two, and take the average over all pairs. If they know nothing of each other,
that is *m*², where *m* is the average brightness. So take *m*² away. Then divide by what the
same steps give for *a* and itself. Now 1 means that all of it comes back:

$$\text{comes back} = \frac{\overline{a\thinspace b} - m^2}{\overline{a^2} - m^2}$$

(A line over something means its average.)

**Work it out:** at four places *a* is 3, 1, 3, 1, so *m* is 2. What comes out if *b* is 3, 1,
3, 1? What if *b* is 1, 3, 1, 3? And what if *b* is 3, 3, 1, 1?

<details>
<summary>Check your answers</summary>

The average of *a*² is (9 + 1 + 9 + 1) / 4 = 5. So below the line stands 5 − 4 = 1.

- *a* · *b* is 9, 1, 9, 1, on average 5. The number is 1, or 100 %: every place has its twin.
- *a* · *b* is 3, 3, 3, 3. The number is −1: it is dark exactly where it was bright.
- *a* · *b* is 9, 3, 3, 1, on average 4. The number is 0: *b* knows nothing of *a*.

</details>

**You want this number to be 0. Which ground would do that, and still be no good?**

<details>
<summary>Check your answer</summary>

An even grey with a little noise in it. (Paint of one single color is no better. There the
formula gives 0 / 0.) So the first number needs a second one beside it, the **contrast**:
how far the brightness strays from its average, as a share of the average. That is the
square root of what stood below the line, divided by *m*. In the example it is 1 / 2, or 50
%. Good ground does not come back, *and* it keeps its contrast.

</details>

<a id="ch38-comes-back"></a>

### Attempt CH38-comes-back: two numbers for a photograph

At the end of `GroundMaterials.glsl`, above the `#endif`:

```glsl
vec2 rowsOf(sampler2DArray colors, uint layer);
```

- *x* is how much comes back, and 1 is all of it. *y* is the contrast.
- Take 1,024 pairs of places. A place is a `uv`, anywhere on 64 × 64 tiles. Its partner lies
  one tile further on along *u*.
- Read through `readColor`, as the ground does. It wants a `Projection`. Choose `dx` and `dy`
  so that a tile is 32 pixels wide. (It does not look at `axis`.)
- `randomFloat(state)` gives you a number from 0 to 1, and it changes `state` for the next
  one. The file has it already, from Chapter 21. Begin with the layer's number as `state`.
- Red, green and blue do not add equally much to how bright a color looks. They count 0.2126,
  0.7152 and 0.0722.

**Acceptance:** put the three examples through your sums on paper. Then Checkpoint 20.

**Transfer:** what becomes of the two numbers when a tile is only 4 pixels wide, and not 32?

<details>
<summary>Hint 1: one pixel further on</summary>

From one pixel to the next the `uv` changes by 1/32. To the right it changes along *u*, and
down along *v*. So `dx` is (1/32, 0), and `dy` is (0, 1/32).

</details>

<details>
<summary>Hint 2: three sums</summary>

Go through the pairs once, and add up three things: *a* + *b*, *a*² + *b*², and *a* · *b*.

</details>

<details>
<summary>Hint 3: from the sums to the two numbers</summary>

Two of the sums hold 2 · 1,024 values, and the third one 1,024. After the divisions you have
*m*, the average of the squares, and the average of the products.

</details>

<details>
<summary>Worked solution: <code>rowsOf</code></summary>

```glsl
// Section 12: two numbers for a layer, from 1024 pairs of places that lie one tile apart. x, how much comes back:
// 1 when the second place is always as bright as the first, 0 when it knows nothing of it. y, the contrast: how
// far the brightness strays from its mean, as a share of the mean. A tile is 32 pixels wide here.
vec2 rowsOf(sampler2DArray colors, uint layer)
{
    const uint PAIRS  = 1024u;
    const vec3 BRIGHT = vec3(0.2126, 0.7152, 0.0722);   // how much red, green and blue add to what looks bright
    Projection p;
    p.dx = vec2(1.0 / 32.0, 0.0);
    p.dy = vec2(0.0, 1.0 / 32.0);

    uint  state    = layer;
    float sum      = 0.0;
    float squares  = 0.0;
    float products = 0.0;
    for (uint i = 0u; i < PAIRS; ++i)
    {
        p.uv = 64.0 * vec2(randomFloat(state), randomFloat(state));   // anywhere on 64 x 64 tiles
        float a = dot(readColor(colors, layer, p).rgb, BRIGHT);
        p.uv.x += 1.0;
        float b = dot(readColor(colors, layer, p).rgb, BRIGHT);
        sum      += a + b;
        squares  += a * a + b * b;
        products += a * b;
    }
    float mean     = sum / float(2u * PAIRS);
    float variance = squares / float(2u * PAIRS) - mean * mean;
    return vec2((products / float(PAIRS) - mean * mean) / variance, sqrt(variance) / mean);
}
```

**The transfer.** The first one stays at 100 %, because every place still has its twin. The
second one falls. The rock has 6.4 % at 32 pixels, and 0.9 % at 4. So far away the rows are
still there, and there is nothing left to see them by.

</details>

### Bars in the window

A shader cannot print a number, but it can draw one. This function comes below yours:

```glsl
// Section 12: the two numbers of all six layers, as bars in a field of 300 x 144 pixels. Each layer has 24 rows:
// above, in red, how much comes back, 3 pixels for 1 %; below, in its false color, the contrast, 20 pixels for 1 %.
vec3 rowsMeter(sampler2DArray colors, vec3 color, vec2 pixel)
{
    if (pixel.x < 0.0 || pixel.x >= 300.0 || pixel.y < 0.0 || pixel.y >= 144.0) { return color; }
    uint  layer = uint(pixel.y) / 24u;
    float row   = pixel.y - 24.0 * float(layer);
    vec2  bars  = rowsOf(colors, layer) * vec2(300.0, 2000.0);
    if (row < 10.0 && pixel.x < bars.x) { return vec3(0.8, 0.05, 0.05); }
    if (row >= 10.0 && row < 20.0 && pixel.x < bars.y) { return FALSE_COLORS[layer]; }
    return vec3(0.01);
}
```

A fifth switch turns the bars on, in the same four places as the fourth:

```c
#define TERRAIN_SHOW_ROWS       16384u /* Chapter 38 section 12: how much of the ground comes back, as bars */
```

```cpp
    bool showRows        = false;   // section 12: how much of the ground comes back one tile further on, as bars
```

```cpp
    if (settings.showRows)       { flags |= TERRAIN_SHOW_ROWS; }
```

```cpp
    ImGui::Checkbox("Show rows", &m_terrainSettings.showRows);
```

(The flags in between belong to later chapters.) And in `main`, below the block for **Show
reads**:

```glsl
    // Chapter 38 section 12: the bars, whose upper left corner is at this place in the window.
    if ((terrain.flags & TERRAIN_SHOW_ROWS) != 0u)
    {
        color = rowsMeter(groundColors, color, gl_FragCoord.xy - vec2(500.0, 540.0));
    }
```

### Checkpoint 20: twelve bars

**Predict:** how long are the six red bars? And which photograph has the most contrast, and
which one the least?

Build, press **Stream**, and tick **Show rows**. From top to bottom you see sand, grass, soil,
scree, rock and snow. (If the panel covers the bars, drag it away, or change the two numbers
in `main`. And do not read any times while the box is on: each pixel of this field makes 2,048
reads.)

<details>
<summary>What you see</summary>

All six red bars go to the end. One tile further on lies the same texel, so all of it comes
back. The rock's rows are as complete as those at the stream. You do not see them, and the
number does.

Scree has the most contrast, 10 %. Rock and soil have a little over 6 %, grass 5 %, and snow
and sand only 2 %. That is why nobody finds rows on the beach.

</details>

---

## 13. The first cures

**A picture of a large piece of ground, in which nothing catches the eye.** This is the
simplest cure, and the rock has it already. All of it still comes back, every 8 m, and yet you
had to search for its twin. The price: a texel of it is 8 mm wide, so it is soft at your feet.

**A larger pattern over the small one.** You have that, too: `groundVariation`, with its
patches of 160 and 40 m. The bars know nothing of them, because `rowsOf` reads the photograph
alone. **Would a red bar get shorter if it could see the patches?**

<details>
<summary>Check your answer</summary>

No. Two places that are 8 m apart lie in the same patch, and get nearly the same brightness
from it. So a stone and its twin become lighter or darker together. The patches help from far
away, where one sees them and no stones.

</details>

**The same photograph once more,** four times as large, turned a little, and multiplied in.
Now a stone's twin lies on another part of the large one. **What will the red bar say, and
what the bar below it?**

<details>
<summary>What we measured</summary>

The rock's red bar falls to 21 %. That sounds good. But its contrast rises from 6 % to 14 %,
because the large copy brings its own. The rows are as strong as before, and something louder
stands in front of them. And the cliff has spots now.

</details>

**Dominoes.** Jos Stam used sixteen different tiles in place of one, in 1997. Their edges fit
together in many ways, so the order of the tiles need never repeat. And a pixel still reads
only one of them. In later sets it is the corners that have to fit. There are two colors of
corner, and what lies around a corner depends only on its color.

**Work it out:** how many different tiles does such a set need? And about how much comes back,
one tile further on?

<details>
<summary>Check your answers</summary>

A tile has four corners with two colors each, so 2⁴ = 16. All sixteen have to be made
beforehand, for each of your photographs.

About half. The next corner has the same color in one case of two, and then the same stones
lie around it. (We measured 51 %. With three colors it is 37 %, and the set has 81 tiles.)

</details>

### A place of its own for every tile

Something cheaper than new pictures would be good. Every tile shows the same photograph. But
it does not have to begin at the same place in it. A photograph repeats, so it goes on at
every edge, wherever you begin.

<a id="ch38-another-place"></a>

### Attempt CH38-another-place: the same photograph, moved

`GroundMaterials.glsl`, after `topProjection`:

```glsl
Projection copyOf(uint layer, Projection p, ivec2 place);
```

- You get back `p`, with its `uv` moved: by an amount from 0 to 1 along *u*, and by another
  one along *v*.
- The two amounts belong to `place`, a pair of whole numbers. Whoever comes again with the
  same `place` and the same `layer` gets the same amounts.
- `treeInCell` (Chapter 37, [section 6](ObjectsLevelsAndTrees.md#6-where-the-forest-grows)) had the same task: two whole numbers become one
  `state`. Do it like that, and let `layer` take part.
- What has to happen to `dx` and `dy`?

**Acceptance:** Checkpoint 21.

**Transfer:** two pixels stand side by side, and the edge of a tile runs between them.
Suppose `readColor` used `texture`, and not `textureGrad`. Which mip level would the graphics
card choose for these two?

<details>
<summary>Hint 1: one state out of two numbers</summary>

`uint(place.x) * 2654435761u ^ pcgHash(uint(place.y))` is the line of `treeInCell`, without its
40503. Add `layer` to one of the two.

</details>

<details>
<summary>Hint 2: the amounts</summary>

`randomFloat(state)` twice.

</details>

<details>
<summary>Hint 3: the two differences</summary>

The whole tile is moved in one piece. So how much does the `uv` change from one pixel to the
next, before and after?

</details>

<details>
<summary>Worked solution: <code>copyOf</code></summary>

```glsl
// Section 13: a copy of a layer's photograph, moved by an amount that belongs to `place`, a whole point.
Projection copyOf(uint layer, Projection p, ivec2 place)
{
    uint state = uint(place.x) * 2654435761u ^ pcgHash(uint(place.y) + layer);
    p.uv += vec2(randomFloat(state), randomFloat(state));
    return p;
}
```

`dx` and `dy` stay as they are.

**The transfer.** Level 5. The two pixels read places that lie some 500 texels apart, because
each tile was moved by an amount of its own. The card takes that for the length of one very
long and narrow pixel. Our sampler looks up to sixteen times along such a pixel ([Chapter 15,
section 5](15-Materials-And-Textures.md#5-textures-on-the-gpu)). That leaves some 33 texels for each look, and 33 is about 2⁵. (Without
anisotropy it would be level 9.)

So along every edge would run a thin line with hardly any detail in it. Your differences were
taken before the move, and know nothing of it.

</details>

A sixth switch turns it on. In `GroundMaterials.glsl`, after `groundReads`:

```glsl
// Section 13: whether the photographs lie in copies. `main` sets it from the panel's box.
bool groundCopies = false;
```

Then the four places, after the lines of the fifth:

```c
#define TERRAIN_GROUND_COPIES   32768u /* Chapter 38 section 13: the photographs lie in copies, moved by chance */
```

```cpp
    bool groundCopies    = false;   // section 13: the photographs in copies, so that no row comes back
```

```cpp
    if (settings.groundCopies)   { flags |= TERRAIN_GROUND_COPIES; }
```

```cpp
    ImGui::SameLine();
    ImGui::Checkbox("Copies", &m_terrainSettings.groundCopies);
```

`main` begins with this line:

```glsl
    groundCopies = (terrain.flags & TERRAIN_GROUND_COPIES) != 0u;   // Chapter 38 section 13
```

**Which `place` does a tile have?** `readColor` and `readNormal` both begin with the same
line, for now.

<details>
<summary>Check your line</summary>

The whole numbers of its `uv`:

```glsl
    if (groundCopies) { p = copyOf(layer, p, ivec2(floor(p.uv))); }   // for now (section 13): each tile is moved
```

Color, height and bumps of a tile move together, because all three ask with the same `place`.

</details>

### Checkpoint 21: every tile moved

**Predict:** what do the twelve bars say with **Copies**? And what does **Show reads** say?

Build, tick **Copies**, and look at the stream, at the bars and at the reads. Then press
**Shore**, and look at the sand before your feet. **What do the bars not see?**

<details>
<summary>What you see</summary>

The knitted border is gone. The red bars are gone, too. What is left of them, 5 % at the
most, is chance: 1,024 pairs are not many. The contrast is what it was, and so are the reads.

But a straight line runs through the sand, from the middle of the window to its lower right
corner. On one side of it the ripples lie elsewhere than on the other. At every edge of a tile
one photograph ends like this, and another one begins. On the cliff it is the stones that are
cut off. The bars ask only about twins. Nobody has asked them about cuts.

</details>

---

## 14. Copies that overlap

A cut has two sides, and neither knows anything of the other. So let the copies lie over each
other. Each of them is strong in its middle, and grows weaker until it is gone. Where nothing
of it is left, nobody can see its edge.

**Work it out:** the middles of the copies stand on a grid. How many copies lie over each
other at a pixel, if it is a grid of squares? And if it is a grid of triangles?

<details>
<summary>Check your answers</summary>

Four, and three. A pixel lies between the four corners of a square, or between the three of a
triangle. And every copy has to be read. That is why Eric Heitz and Fabrice Neyret took
triangles, in 2018.

</details>

### Triangles

![On the left the ground with a grid of triangles, whose corners are the middles of the copies. One leaning cell of the grid is marked. A line parts it into two triangles, and a pixel lies in the first of them, so its three corners are cell, cell + (1, 0) and cell + (0, 1). The other triangle has the corner cell + (1, 1) in place of cell. Round another corner a dashed hexagon shows where its copy is nearer than any other. On the right the same cell, pushed upright: a square whose sides f.x and f.y go from 0 to 1, with the same line from corner to corner and the same pixel.](images/the-three-corners-of-a-pixel.svg)

Squares are easy to count: `floor` finds the one that you are in. Triangles are not. But two
of them make a cell that leans to the right, and all cells lean alike. Push the whole grid
upright, and the cells become squares. Then `floor` works again, and a line from corner to
corner parts the two triangles.

In our triangles all three sides are equally long, half a photograph each. So one corner down
is half a side to the right, and √3/2 of a side down. After `SIDE_MIN`:

```glsl
// Section 14: how far it is from the middle of one copy to the middle of the next, in photographs.
const float COPY_EDGE = 0.5;
```

<a id="ch38-three-corners"></a>

### Attempt CH38-three-corners: which three, and how near?

After `copyOf`:

```glsl
vec3 threeCorners(vec2 uv, out ivec2 corner[3]);
```

- `corner` gets the three corners of the triangle that `uv` lies in, as in the drawing.
- You give back a weight for each of them. It is 1 at the corner itself, and 0 all along the
  side across from it. In between it changes evenly. So the three always add up to 1.
- A cell holds two triangles. Which one is it?

**Acceptance:** on paper first. Which weights belong to `f` = (0.2, 0.3)? And which corners and
weights to `f` = (0.9, 0.6)? Then Checkpoint 22.

**Transfer:** how wide is one copy, from the place where it begins to the place where it ends?
And what would you see if `COPY_EDGE` were 1?

<details>
<summary>Hint 1: the first two lines</summary>

```glsl
    vec2  upright = vec2(uv.x - 0.57735027 * uv.y, 1.15470054 * uv.y) / COPY_EDGE;   // the grid, pushed upright
    ivec2 cell    = ivec2(floor(upright));
```

The two numbers are 1/√3 and 2/√3. Try them with the corner that is one step down, half a
side to the right and √3/2 of a side down. You get (0, 1).

</details>

<details>
<summary>Hint 2: the first triangle</summary>

It is the one with `f.x + f.y < 1.0`. On the way from `cell` to `cell + (1, 0)`, `f.x` goes
from 0 to 1. And all along the side across from `cell + (1, 0)` it is 0. That is a weight
already.

</details>

<details>
<summary>Hint 3: the other triangle</summary>

Stand at `cell + (1, 1)` and look back. `1.0 - f.x` and `1.0 - f.y` now do what `f.x` and
`f.y` did before. But look twice which corner each of them leads to.

</details>

<details>
<summary>Worked solution: <code>threeCorners</code></summary>

```glsl
// Section 14: the triangle that uv lies in. `corner` gets its three corners, as whole numbers in the leaning grid; the
// three weights that come back say how near uv is to each of them. They add up to 1.
vec3 threeCorners(vec2 uv, out ivec2 corner[3])
{
    vec2  upright = vec2(uv.x - 0.57735027 * uv.y, 1.15470054 * uv.y) / COPY_EDGE;   // the grid, pushed upright
    ivec2 cell    = ivec2(floor(upright));
    vec2  f       = upright - floor(upright);
    corner[1] = cell + ivec2(1, 0);
    corner[2] = cell + ivec2(0, 1);
    if (f.x + f.y < 1.0)
    {
        corner[0] = cell;
        return vec3(1.0 - f.x - f.y, f.x, f.y);
    }
    corner[0] = cell + ivec2(1, 1);   // the cell's other triangle
    return vec3(f.x + f.y - 1.0, 1.0 - f.y, 1.0 - f.x);
}
```

On paper: (0.2, 0.3) lies in the first triangle, with 0.5 for `cell`, 0.2 for (1, 0) and 0.3
for (0, 1). (0.9, 0.6) lies in the other one, with 0.5 for (1, 1), 0.4 for (1, 0) and 0.1 for
(0, 1).

**The transfer.** From its middle a copy reaches to the next middles, half a photograph each
way. So it is one photograph wide, and it never shows the same stone twice. With 1 it would
be two photographs wide, and every copy would bring small rows of its own.

</details>

To see the weights, make them red, green and blue. For now, in `main`, above the line that
begins with `color = albedo * lightAt(`:

```glsl
            // For now (section 14): the three weights as red, green and blue. Two neighbors never have the same color.
            ivec2 corner[3];
            vec3  weights = threeCorners(topProjection(ROCK, worldPosition, dpx, dpy).uv, corner);
            for (uint i = 0u; i < 3u; ++i)
            {
                albedo[uint(corner[i].x - corner[i].y + 30000) % 3u] = weights[i];
            }
```

### Checkpoint 22: three colors

**Predict:** which color does a corner have? Which one the middle of a side, and which one
the middle of a triangle? Then look at **Meadow**.

<details>
<summary>What you see</summary>

A corner is pure red, green or blue. The middle of a side has half of two colors, and the
middle of a triangle is grey. Around each corner its own color is the strongest, in the shape
of a hexagon.

There is no hard edge anywhere. If every second triangle has one, or is black, then the
weights of the other triangle are wrong.

</details>

Take these lines out again.

### Two functions in between

> **Jump:** until now a layer was one photograph, and a pixel read one place in it. From here on
> a layer is a heap of copies, and several of them lie over each pixel. `Projection` says where
> the pixel is in the layer, and `copyOf` says where that is in one of the copies.

From now on the ground is read through two new functions. **Write both,** below `readNormal`:

```glsl
vec4 laidColor(sampler2DArray colors, uint layer, Projection p, out vec3 share);
vec3 laidNormal(sampler2DArray normals, uint layer, Projection p, vec3 share);
```

- Without **Copies** they read once, as before, and `share` is (1, 0, 0).
- With it, the three corners are three places for `copyOf`. `share` says how much of each copy
  is seen. For now, that is its weight.
- `laidNormal` gets the same `share`, and reads only what shows more than `MIN_WEIGHT`. What
  it gives back need not be 1 long, because `bumped` takes care of that.

<details>
<summary><code>laidColor</code> and <code>laidNormal</code></summary>

```glsl
// Section 14: a layer's color and height where it lies in copies: three of them, one for each corner. `share` says
// how much of each copy shows. laidNormal needs it.
vec4 laidColor(sampler2DArray colors, uint layer, Projection p, out vec3 share)
{
    share = vec3(1.0, 0.0, 0.0);
    if (!groundCopies) { return readColor(colors, layer, p); }

    ivec2 corner[3];
    vec3  weights = threeCorners(p.uv, corner);
    vec4  color[3];
    for (uint i = 0u; i < 3u; ++i)
    {
        color[i] = readColor(colors, layer, copyOf(layer, p, corner[i]));
    }
    share = weights;   // for now (section 14): each copy shows as much as its corner is near
    return share.x * color[0] + share.y * color[1] + share.z * color[2];
}
```

```glsl
// Section 14: and its normal, from the copies that show. It lies in the space of `p`, as one from readNormal does.
vec3 laidNormal(sampler2DArray normals, uint layer, Projection p, vec3 share)
{
    if (!groundCopies) { return readNormal(normals, layer, p); }

    ivec2 corner[3];
    threeCorners(p.uv, corner);
    vec3 normal = vec3(0.0);
    for (uint i = 0u; i < 3u; ++i)
    {
        if (share[i] > MIN_WEIGHT)
        {
            normal += share[i] * readNormal(normals, layer, copyOf(layer, p, corner[i]));
        }
    }
    return normal;
}
```

</details>

The two lines "for now" in `readColor` and in `readNormal` go. The rest is handing on. Rock
has three sides, and three copies on each of them. In place of the old `rockColor` and
`rockNormal`:

```glsl
// Section 9: rock's color, from its three projections. Section 14: each of them lies in copies. `sides` and `copies`
// say how much of each side shows, and of each copy on it; rockNormal needs both.
vec4 rockColor(sampler2DArray colors, vec3 position, vec3 N, vec3 dpx, vec3 dpy, out vec3 sides, out vec3 copies[3])
{
    sides = triplanarWeights(N);
    vec4 color[3];
    for (uint side = 0u; side < 3u; ++side)
    {
        color[side] = vec4(0.0);
        if (sides[side] > 0.0)
        {
            color[side] = laidColor(colors, ROCK, rockProjection(side, position, N, dpx, dpy), copies[side]);
        }
    }
    return sides.x * color[0] + sides.y * color[1] + sides.z * color[2];
}
```

```glsl
// Section 9: and its normal, each projection's bent into the world through its own axis (section 7).
vec3 rockNormal(sampler2DArray normals, vec3 position, vec3 N, vec3 dpx, vec3 dpy, vec3 sides, vec3 copies[3])
{
    vec3 normal = vec3(0.0);
    for (uint side = 0u; side < 3u; ++side)
    {
        if (sides[side] > MIN_WEIGHT)
        {
            Projection p = rockProjection(side, position, N, dpx, dpy);
            normal += sides[side] * bumped(N, p.axis, laidNormal(normals, ROCK, p, copies[side]));
        }
    }
    return normalize(normal);
}
```

In `groundDetail`, below `vec4 color[6];`:

```glsl
    vec3 copies[6];       // section 14: how much of each layer's three copies shows
    vec3 rockSides;       // and of the rock's three sides,
    vec3 rockCopies[3];   // with the three copies on each
```

in its first loop, in place of the lines with `rockColor` and `readColor`:

```glsl
            color[i] = i == ROCK ? rockColor(colors, position, N, dpx, dpy, rockSides, rockCopies)
                                 : laidColor(colors, i, topProjection(i, position, dpx, dpy), copies[i]);
```

and in its second loop two lines add to the normal. In place of the one for the rock, and then
in place of the other:

```glsl
                surface.normal += b[i] * rockNormal(normals, position, N, dpx, dpy, rockSides, rockCopies);
```

```glsl
                surface.normal += b[i] * bumped(N, p.axis, laidNormal(normals, i, p, copies[i]));
```

The bars have to measure what is drawn. So in `rowsOf` these lines come in place of the ones
from `float a` to `float b`:

```glsl
        vec3  share;   // section 14: not needed here
        float a = dot(laidColor(colors, layer, p, share).rgb, BRIGHT);
        p.uv.x += 1.0;
        float b = dot(laidColor(colors, layer, p, share).rgb, BRIGHT);
```

### Checkpoint 23: three at once

**Predict:** what do the red bars say, and what the bars below them? And how many reads does a
pixel of pure grass make now?

Build, and look at the bars. Then go to **Cliff**, up to 500 m, and look level. Fly with
**W** until the wall is some ten metres away. Look at **Show reads** from there, too.

<details>
<summary>What you see</summary>

No rows, and no cuts. But on the wall the stones shine through each other, as in a photograph
that was taken several times. The bars below the red ones are three tenths shorter than before.

Pure grass makes eight reads: two for the map, three colors and three normals. The rock of
the wall is read from two sides, and most of it is red.

</details>

**Work it out:** in the middle of a triangle each copy has the weight 1/3. How much of the
contrast is left there? And in the middle of a side? (When you mix things that know nothing
of each other, their contrasts add up as squares: √(w₁² + w₂² + w₃²).)

<details>
<summary>Check your answers</summary>

√(3 · 1/9) is 0.58, and √(2 · 1/4) is 0.71. At a corner all of it is left. Over all places
together it is 0.71, and that is what the bars say.

</details>

<details>
<summary>What Heitz and Neyret did about it</summary>

They pushed the mixed color away from its average again, by just that number. Thomas Deliot
and Eric Heitz write it like this (2019), with E for the average:

G = (w₁G₁ + w₂G₂ + w₃G₃ − E) / √(w₁² + w₂² + w₃²) + E

With the weights 0.5, 0.3 and 0.2 that is 1.6 times. It brings back the right contrast, but
the right *colors* only if they lie around their average like a bell. The colors of a
photograph do not. So each photograph is changed beforehand until they do, and a small table
changes the mixed color back.

It works well for whatever has no clear shape, such as moss. Our stones would still shine
through each other, only with more contrast.

</details>

---

## 15. Who is seen, and who is read

Stones that shine through each other: you have seen that before in this chapter. **Where was
it, and what did you do about it?**

<details>
<summary>Check your answer</summary>

In section 8, where rock and grass met. There you asked the heights, and whoever stood
higher was seen. In 2021 Jason Booth told how he did the same with copies. He had built the
way with the table first, and left it for this one.

</details>

It is section 8's rule once more, for three. A copy's key is its height, plus eight times its
weight. Whoever comes within `HEIGHT_DEPTH` of the highest key shows, too. After
`COPY_EDGE`:

```glsl
// Section 15: how much more a copy's weight counts than its height.
const float COPY_SHARP = 8.0;
```

**Write it,** below `threeCorners`. The heights are in the alphas of the colors, and three
shares come back.

```glsl
vec3 contest(vec4 color[3], vec3 weights);
```

<details>
<summary><code>contest</code>, and its line in <code>laidColor</code></summary>

```glsl
// Section 15: section 8's contest, between three: whoever stands highest shows.
vec3 contest(vec4 color[3], vec3 weights)
{
    vec3 key   = vec3(color[0].a, color[1].a, color[2].a) + COPY_SHARP * weights;
    vec3 share = max(key - max(key.x, max(key.y, key.z)) + HEIGHT_DEPTH, 0.0);
    return share / (share.x + share.y + share.z);
}
```

(Section 8 takes a half away from each height. Here all three would lose it, so it changes
nothing.) In `laidColor`, in place of `share = weights;`:

```glsl
    share = contest(color, weights);   // section 15
```

</details>

Build, and look at the bars and at the wall. The bars below the red ones are as long as at the
start. On the right half of the wall the stones are whole again. (The left half waits for
section 17.) And **Show reads** is better already, because only the normals that show are read.

<a id="ch38-who-can-win"></a>

### Attempt CH38-who-can-win: who has lost already?

**What is left to save?** All three colors are still read at every pixel, and mostly one of them
shows. But you know the three weights before you have read anything. And a copy with a small
weight has often lost by then, whatever its height is. Below `threeCorners`, above `contest`:

```glsl
bool canWin(float weight, vec3 weights);
```

- `weight` is one of the three in `weights`.
- The answer is true if this copy could still show, with the best luck: it stands as high as
  a height can be, and the others as low as they can.
- Heights go from 0 to 1. `HEIGHT_DEPTH` is 0.2, and a weight counts eight times.
- In `laidColor`, only copies that can win are read. Which `color[i]` do the others get, so
  that `contest` never takes them?

**Acceptance:** on paper, the weights 0.5, 0.36 and 0.14. Who can win? Then Checkpoint 24:
every picture has to stay as it is.

**Transfer:** in section 8 a weight counts only once. If it did so here, who could be left
out?

<details>
<summary>Hint 1: the best luck</summary>

Compare this copy with the one that has the largest weight. Its own height is 1, and the
other one's is 0.

</details>

<details>
<summary>Hint 2: as keys</summary>

It shows if 1 + 8 · `weight` is larger than 0 + 8 · `most` − 0.2.

</details>

<details>
<summary>Hint 3: the others</summary>

What is the key of a copy that was not read, and whose color is all zeros?

</details>

<details>
<summary>Worked solution: <code>canWin</code>, and the loop</summary>

```glsl
// Section 15: can a copy with this weight still show, however high the ground is on it?
bool canWin(float weight, vec3 weights)
{
    float most = max(weights.x, max(weights.y, weights.z));
    return COPY_SHARP * (most - weight) < 1.0 + HEIGHT_DEPTH;
}
```

In the loop of `laidColor`, in place of the line that reads:

```glsl
        color[i] = vec4(0.0);   // section 15: who cannot win is not read
        if (canWin(weights[i], weights)) { color[i] = readColor(colors, layer, copyOf(layer, p, corner[i])); }
```

On paper: 0.36 is 0.14 behind. Eight times that is 1.12, less than 1.2, so it can win. 0.14 is
far too far behind. And all zeros mean the height 0, with a weight that could not even win
with the height 1.

**The transfer.** Nobody. A weight is never more than 1 behind, and 1 is less than 1.2. So
every pixel would read three times. That is what the eight is for. (Take 100, and the cuts
are back, in the shape of hexagons.)

</details>

### Checkpoint 24: one read, mostly

**Work it out:** how far behind may a weight be? And in which part of all pixels is only one
copy read? (In a third of each triangle one corner is ahead. Where it is far enough ahead,
that third has the same shape, only smaller.)

<details>
<summary>Check your answers</summary>

1.2 / 8 = 0.15. So the smaller shape has 0.85 of the width, and 0.85² = 72 % of the area. On
average a layer now reads 1.3 colors, and one normal and a bit.

</details>

Build, and look at the stream, at the bars, at the wall, and at **Show reads**.

- [ ] The pictures have not changed, and **Show reads** has. At **Stream** and at **Meadow** most is
      yellow again, and about a quarter is orange.
- [ ] At **Cliff** there is still more orange than there was, and some red. That waits for
      section 17.

![The border between grass and soil from 15 m up, twice. On the left the flecks of soil stand in rows, and the border looks knitted. On the right they lie about without any order.](images/38-rows-at-stream.jpg)

(Left: **Copies** off. Right: on.)

---

## 16. The same stone, the other way up

Press **Cliff**, and turn round. Behind you lies a field of scree. Fly some hundred metres out
over it, and look down. Choose a stone that is easy to know, a pale one that is nearly square.
**How often do you find it with Copies, and how often without?**

<details>
<summary>Check your answer</summary>

As often. It is there once for every 25 m² of scree, before and after. Nobody has taken a
twin away. They only stand somewhere else. And because all of them lie the same way up, you
know them again at once.

</details>

So turn the copies, too. (Morten Mikkelsen showed how in 2022.) `Projection` gets one more member:

```glsl
    mat2 turn;   // section 16: how a copy is turned; copyOf sets it
```

**Write it into `copyOf`.** A third number by chance becomes an angle, and `turn` a matrix as
in `topProjection`. **What else in `p` has to turn with the `uv`?**

<details>
<summary>Check your <code>copyOf</code></summary>

```glsl
// Section 13: a copy of a layer's photograph, moved by an amount that belongs to `place`, a whole point. Section 16:
// and turned, by an angle that belongs to it.
Projection copyOf(uint layer, Projection p, ivec2 place)
{
    uint  state = uint(place.x) * 2654435761u ^ pcgHash(uint(place.y) + layer);
    vec2  moved = vec2(randomFloat(state), randomFloat(state));
    float angle = 6.2831853 * randomFloat(state);
    p.turn = mat2(cos(angle), sin(angle), -sin(angle), cos(angle));
    p.uv   = p.turn * p.uv + moved;
    p.dx   = p.turn * p.dx;
    p.dy   = p.turn * p.dy;
    return p;
}
```

`dx` and `dy` turn as well. They are steps in the same photograph. If you forget them, the
sampler reaches the wrong way where you look along the ground, and some patches are blurred.
(Nobody asks a copy for its `axis`.)

</details>

### And the bumps?

With the photograph you have turned its bumps. Are they still right? Ask section 7's domes
once more. For now, `readColor` begins with this line:

```glsl
    return vec4(0.5);   // for now (section 16)
```

and `readNormal` with these two:

```glsl
    vec2 f = fract(6.0 * p.uv) - 0.5;                     // for now (section 16): section 7's dome,
    return normalize(vec3(2.0 * f.x, -2.0 * f.y, 1.0));   // but six in a row on each photograph
```

Build, and look at **Stream** with **Copies**. **Where is the sun?**

<details>
<summary>What you see</summary>

Everywhere. In each patch the domes are bright on another side. The light is right, and the
normals are not: they still say what is left and what is up in the *copy*. `bumped` takes
that for left and up in `p`.

</details>

<a id="ch38-turned-back"></a>

### Attempt CH38-turned-back: one line for the bumps

In `laidNormal`, between the read and the sum. You need the copy in a variable of its own,
because you want its `turn`:

```glsl
            Projection copy = copyOf(layer, p, corner[i]);
            vec3       n    = readNormal(normals, layer, copy);
```

- `n.x` goes along the copy's *u*, and `n.y` up the copy. You want them along the *u* of `p`,
  and up `p`.
- `copy.turn` leads from `p` to the copy. You want the way back. So is it `copy.turn * n.xy`,
  or the inverse, `n.xy * copy.turn`?

**Acceptance:** every dome in the window is bright on the same side.

**Transfer:** suppose *v* ran up the photograph, as `n.y` does. Which of the two would be
right then?

<details>
<summary>Hint 1: a turn that you can see through</summary>

Take a quarter turn, with a cosine of 0 and a sine of 1. Then `turn` makes (*u*, *v*) into
(−*v*, *u*).

</details>

<details>
<summary>Hint 2: where does the copy's <i>u</i> point?</summary>

It is −*v*. So it grows where *v* gets smaller. *v* runs down, so that is up.

</details>

<details>
<summary>Hint 3: so what must come out?</summary>

A bump that leans along the copy's *u* is `n.xy` = (1, 0). In `p` it leans up, and that is
(0, 1). Which of the two gives you that?

</details>

<details>
<summary>Worked solution: the line, and what stands around it</summary>

```glsl
            Projection copy = copyOf(layer, p, corner[i]);
            vec3       n    = readNormal(normals, layer, copy);
            n.xy = copy.turn * n.xy;   // section 16: from the copy's own directions to those of p
            normal += share[i] * n;
```

`turn` times (1, 0) is its first column, (cosine, sine), and that is (0, 1). The inverse
gives (0, −1). You wanted the way back, and still it is not the inverse. For `n.y` points up,
and *v* runs down. Two things are turned round here, and they cancel.

**The transfer.** The inverse. Then only the way back would be left.

</details>

Look at the domes again. Then take all three lines for them out.

### What must not be turned

Now look at three places with **Copies**: at the beach at **Shore**, at the wall of **Cliff** from
ten metres, and at **Snow**. **Which photographs must not be turned?**

<details>
<summary>What you see</summary>

![A beach whose ripples run another way in every patch, with clear borders between the patches.](images/38-ploughed-beach.jpg)

The beach is a ploughed field. Wind makes ripples that run one way, and here every patch has
a wind of its own.

The wall is a heap of gravel. In rock most cracks run level or upright. Turned, they run
anywhere, and nothing holds the wall together. The snow is fine.

</details>

So each photograph gets its own rule. After `COPY_SHARP`:

```glsl
// Section 16: what Copies may do to each photograph.
const uint AS_IT_LIES = 0u;
const uint MOVED      = 1u;
const uint TURNED     = 2u;   // moved, and turned as well
```

**Decide for all six,** in the order sand, grass, soil, scree, rock and snow, and write
`COPIES` below. Three lines ask it: the angle in `copyOf`, and the first `if` in `laidColor`
and in `laidNormal`. Try sand and snow with `MOVED`, too, before you settle.

<details>
<summary>Our choice, and the three lines</summary>

```glsl
const uint COPIES[6]  = uint[](AS_IT_LIES, TURNED, TURNED, TURNED, MOVED, TURNED);
```

```glsl
    float angle = COPIES[layer] == TURNED ? 6.2831853 * randomFloat(state) : 0.0;
```

```glsl
    if (!groundCopies || COPIES[layer] == AS_IT_LIES) { return readColor(colors, layer, p); }
```

```glsl
    if (!groundCopies || COPIES[layer] == AS_IT_LIES) { return readNormal(normals, layer, p); }
```

Even where sand is only moved, its ripples stop at the borders of the copies. And snow that is
only moved looks like linen, because its photograph has fine streaks along both of its sides.

(You want the sand moved all the same? Then `main` has to read the floor under shallow water
through `laidColor`, too. It still reads it with `readColor`, and so the sand would change along
the edge of the water.)

</details>

### Checkpoint 25: a beach, a wall, and snow

- [ ] **Shore** looks as at Checkpoint 18, and the wall is a wall.
- [ ] Look at the bars. **One of the red ones is long again. Which one, and is that bad?**

<details>
<summary>Check your answer</summary>

The one of the sand. It lies as it lay before, so it comes back every 6 m. But the bar below
it is the shortest of all. With so little contrast nobody will ever see the rows.

</details>

---

## 17. The cliff, and the price

Go to the wall once more, up to ten metres. On its right half the stones are whole. Towards the
left they still shine through each other. **What is mixed there, if it is not the copies?**

<details>
<summary>Check your answer</summary>

The sides of the rock. This wall stands askew to *x* and to *z*. On the left the second side
has a weight of nearly 40 %, on the right less than 20. And section 9 mixes the sides evenly,
as you mixed the copies before Checkpoint 24.

</details>

It shows in the reads, too. At Checkpoint 18 **Cliff** was half yellow and half orange. Now there
is more orange, and some red: three sides, with up to three copies on each. **What do three
sides have in common with three copies?**

<details>
<summary>Check your answer</summary>

Each has a weight, and each has a height. And one that is far behind is read for nothing. So
the two functions of section 15 fit here as they are.

</details>

**Write it.** It takes two lines in `rockColor`. Without **Copies**, everything has to stay as
it was.

<details>
<summary>Check your two lines</summary>

In place of the old `if`:

```glsl
        if (groundCopies ? canWin(sides[side], sides) : sides[side] > 0.0)   // section 17
```

and above the `return`:

```glsl
    if (groundCopies) { sides = contest(color, sides); }   // section 17
```

</details>

### Checkpoint 26: the price

**Predict:** will **Cliff** have more orange than at Checkpoint 18, or less?

- [ ] **Cliff** with **Show reads**, and then the left half of the wall, from ten metres.
- [ ] The terrain's time on the panel, under **Times**, at **Meadow** and at **Cliff**, with
      **Copies** and without.
- [ ] Without **Copies**: is the ground still that of Checkpoint 18, everywhere?

<details>
<summary>What you see</summary>

Less. Nine tenths are yellow. On the wall one side shows at each place, and not two at half
strength. So all stones are whole, and a second side is read only where it can still win.

![The same piece of the cliff three times, from ten metres away. On the left most stones shine through each other, as in a photograph that was taken several times, and it looks flat and pale. In the middle it is less so. On the right every stone is whole, with clear edges.](images/38-copies-on-the-wall.jpg)

(From left to right: Checkpoints 23, 24 and 26.)

These are the reads of a pixel of land, on average. (A script has counted them with the
formulas of the shader, without trees and houses.)

| | Without **Copies** | Checkpoint 23, always three copies | Checkpoint 26 |
| --- | --- | --- | --- |
| **Meadow** | 4.7 | 9.9 | 4.5 |
| **Stream** | 5.1 | 11.4 | 5.8 |
| **Cliff** | 6.9 | 16.7 | 5.1 |

A count is not a time (section 11). At **Cliff** a pixel makes a quarter fewer reads now. Is it
faster, too? What does your panel say? Section 18 is about that.

</details>

### All of them side by side

| The way | Rock: comes back | Contrast | Reads of the color | What is wrong with it |
| --- | --- | --- | --- | --- |
| A large picture in which nothing catches the eye (the rock as it lies) | 100 % | 6.4 % | 1 | The rows are there, only hard to find. Soft from nearby |
| The same once more, four times as large | 21 % | 14.3 % | 2 | Spots, and the rows behind them |
| Dominoes, 16 or 81 tiles | 51 or 37 % | 6.3 % | 1 | Half of it is still there, and all tiles have to be made |
| Every tile moved | 0 % | 6.4 % | 1 | Cuts |
| Three copies, evenly | 0 % | 4.5 % | 3 | Double exposure |
| Three copies and a table | 0 % | 6.4 % | 3, and the table | Double exposure, with contrast |
| Three copies and the heights | 0 % | 6.3 % | 1.3 | It needs heights. A stone that one knows is still there |

**One more way is missing.** Why lay down a picture again and again at all? One could paint the
whole island once. **Work it out:** the map of the island is 32.8 km wide. One picture for all
of it should be as fine as the scree, 1,024 texels on 5 m, with 4 bytes for each. How large is it?

<details>
<summary>Check your answer</summary>

6.7 million texels on each side, and 180 terabytes. No disk of yours holds that. But only a
small part of it is in view. That part one can paint while the camera moves, and keep for a
while. This is called a **virtual texture**. In id Software's *Rage* one such picture was
some 130,000 texels wide, and it was painted beforehand. In *Far Cry 4* the ground's pieces are
painted while one plays, out of small photographs that are laid down again and again. So one still
needs one of the ways in the table.

</details>

---

## 18. One race

At Checkpoint 26 a pixel at **Cliff** reads a quarter less with **Copies** than without, and yet the
terrain is no faster. And compared with the ground before this page, our finished program took
half a millisecond more with **Copies**, at every place (RTX 4060 Laptop). So it is not the reads.

**Which of these two is faster?**

- Your shader, as it is now.
- One that carries out only a third of the instructions that the copies have added. But at
  its fullest place a pixel has to remember 124 numbers, and in yours 96.

<details>
<summary>Check your answer</summary>

Yours. The other one looked so good on paper that we built it. The half millisecond became 0.84.

</details>

What is so bad about remembering? A core of this card has room for 65,536 numbers, its
**registers**. It works on groups of 32 pixels, and while one group waits for its texels, it goes on
with another. But each pixel gets as many registers as the fullest place of the shader needs, all
the time.

**Work it out:** how many groups find room with 64 registers for a pixel, as before this page? With
96, and with 124?

<details>
<summary>Check your answer</summary>

32, then 21, then 16. The fewer there are, the more often all of them wait at the same time. Then
the core stands still.

</details>

<details>
<summary>How do we know these numbers?</summary>

From the driver, for our finished program. The device needs the extension
`VK_KHR_pipeline_executable_properties`, and its feature `pipelineExecutableInfo`. The
pipeline is made with the flag
`VK_PIPELINE_CREATE_CAPTURE_STATISTICS_BIT_KHR`. Then `vkGetPipelineExecutablePropertiesKHR`
lists the programs that the driver has made of it, and
`vkGetPipelineExecutableStatisticsKHR` gives names and numbers for each. NVIDIA calls ours
`Register Count`. Other drivers use other names, or say nothing. You do not need any of it
for this page.

</details>

**Where is the fullest place of your shader?** A copy of the rock is being read. What lies ready
beside it?

<details>
<summary>Check your answer</summary>

The other copies, for their contest. The other sides of the rock, for theirs. And every layer that
was read before, for the contest of section 8. Three contests stand inside each other, and not
one of them is decided yet.

</details>

One contest would do: each copy, on each side, of each layer, against the best one so far. Then a
pixel remembers only that one.

<a id="ch38-lead"></a>

### Attempt CH38-lead: what a copy brings to the start

In all three contests a key is a height and something known beforehand:

| Who runs | The key |
| --- | --- |
| Three copies | height + 8 · the corner's weight |
| Three sides | height + 8 · the side's weight |
| Six layers | height + the layer's weight |

In one race a copy brings all of that along in one number, its **lead**: its key is its height plus
its lead. The nearest copies have to run as before. **What is the lead?**

**Acceptance:** on paper. The layer weighs 0.7. The side weighs 0.05 less than the nearest side, the
corner 0.1 less than the nearest corner: a lead of −0.5. The best key so far is 1.1. Does this
copy have to be read?

**Transfer:** a layer weighs only 0.05. Can its nearest copy still show beside one of 0.95?

<details>
<summary>Hint 1: less for all</summary>

Take the same number away from all three keys of one contest. Who wins now?

</details>

<details>
<summary>Hint 2: the nearest one</summary>

So take away what the nearest corner has. Its copy is left with the bare height. What is
left for a corner that weighs 0.1 less?

</details>

<details>
<summary>Hint 3: the layer</summary>

Do the same for the sides. Now the nearest copy on the nearest side has the bare height. What does
it need to run against other layers?

</details>

<details>
<summary>Worked solution: the lead</summary>

The layer's weight, minus 8 times what the side lacks, minus 8 times what the corner lacks. Here
that is 0.7 − 0.4 − 0.8 = −0.5.

One thing is different now. A copy that is behind, and wins on its side all the same, keeps its
handicap to the end. Before, it met the other layers with its full height. For that reason
another layer wins at 4 in 1,000 pixels at **Stream**.

Nobody has to read it. With the best luck its height is 1, and then its key is 0.5. That is more
than 0.2 below 1.1.

**The transfer.** Yes, where the other one is low. Its key can come to 1.05, and that is enough as
long as the other's height is below 0.3. So a little soil shows in the deepest gaps of the grass,
as it did before.

</details>

All that a pixel remembers, in place of `canWin`:

```glsl
// Section 18: all that the race remembers: the best color so far and its key, and for the bumps, whose it is.
struct Winner
{
    vec3  color;
    float key;
    uint  layer;
    uint  side;   // as rockProjection counts them; 1, from above, for the other layers
    uint  copy;
};

// Section 18: can a copy with this lead still show, however high the ground is on it?
bool canWin(float lead, Winner best)
{
    return 1.0 + lead > best.key - HEIGHT_DEPTH;
}
```

What one copy does, in place of `laidColor`:

```glsl
// Section 18: one copy enters the race. Its key is its height plus its lead. Where it is close to the best, the two
// are mixed: half and half if both are equal, not at all HEIGHT_DEPTH apart.
void enter(inout Winner best, sampler2DArray colors, uint layer, uint side, uint copy, Projection p, float lead)
{
    if (!canWin(lead, best)) { return; }   // and so it is not read

    vec4  color = readColor(colors, layer, copyOf(layer, p, copy));
    float key   = color.a + lead;
    float share = clamp(0.5 + 0.5 * (key - best.key) / HEIGHT_DEPTH, 0.0, 1.0);
    best.color  = mix(best.color, color.rgb, share);
    if (key > best.key)
    {
        best.key   = key;
        best.layer = layer;
        best.side  = side;
        best.copy  = copy;
    }
}
```

The bumps are read once, for the winner. To find its copy again, `copyOf` now gets a number, and
makes all its chance out of it.

<details>
<summary>The rest of the race, and what goes</summary>

These are about 160 lines. More than half of them you have typed before.

**A number for each copy.** In place of the old `copyOf`:

```glsl
// Section 13: a copy of a layer's photograph, moved by chance. Section 16: and turned. Section 18: `copy` is its
// number. The hash makes 32 bits of chance out of it, 16 for each way that the copy is moved; and the direction from
// the middle of the tile to that place is its turn.
Projection copyOf(uint layer, Projection p, uint copy)
{
    if (COPIES[layer] == AS_IT_LIES) { p.turn = mat2(1.0); return p; }

    vec2 moved = unpackUnorm2x16(pcgHash(copy));
    vec2 way   = COPIES[layer] == TURNED ? normalize(moved - 0.5) : vec2(1.0, 0.0);
    p.turn = mat2(way.x, way.y, -way.y, way.x);
    p.uv   = p.turn * p.uv + moved;
    p.dx   = p.turn * p.dx;
    p.dy   = p.turn * p.dy;
    return p;
}
```

(One hash is enough for it, and no sine.) In place of the old `threeCorners`:

```glsl
// Section 14: the triangle that uv lies in. The three weights that come back say how near uv is to each of its
// corners. They add up to 1. Section 18: `copies` gets a number for each corner, and the nearest comes first.
vec3 threeCorners(vec2 uv, out uvec3 copies)
{
    const uint DOWN = 2654435761u;   // from a corner to the one below it, the number grows by this; to the right, by 1
    vec2  upright = vec2(uv.x - 0.57735027 * uv.y, 1.15470054 * uv.y) / COPY_EDGE;   // the grid, pushed upright
    ivec2 cell    = ivec2(floor(upright));
    vec2  f       = upright - floor(upright);
    uint  here    = uint(cell.x) + DOWN * uint(cell.y);
    vec3  weights = vec3(1.0 - f.x - f.y, f.x, f.y);
    copies = uvec3(here, here + 1u, here + DOWN);
    if (weights.x < 0.0)   // the cell's other triangle
    {
        weights  = vec3(-weights.x, 1.0 - f.y, 1.0 - f.x);
        copies.x = here + 1u + DOWN;
    }
    if (weights.y > weights.x) { weights = weights.yxz; copies = copies.yxz; }
    if (weights.z > weights.x) { weights = weights.zyx; copies = copies.zyx; }
    return weights;
}
```

**One side.** Below `enter`:

```glsl
// Section 18: one side of a layer enters it, with its three copies. `lead` is the lead of the nearest one.
void enterSide(inout Winner best, sampler2DArray colors, uint layer, uint side, Projection p, float lead)
{
    if (!canWin(lead, best)) { return; }
    if (COPIES[layer] == AS_IT_LIES) { enter(best, colors, layer, side, 0u, p, lead); return; }

    uvec3 copies;
    vec3  weights = threeCorners(p.uv, copies);
    vec3  leads   = lead - COPY_SHARP * (weights.x - weights);
    enter(best, colors, layer, side, copies.x, p, leads.x);
    enter(best, colors, layer, side, copies.y, p, leads.y);
    enter(best, colors, layer, side, copies.z, p, leads.z);
}
```

And below that, for the bars, a short `laidColor`:

```glsl
// Section 18: a layer alone in the race, for the bars of section 12.
vec3 laidColor(sampler2DArray colors, uint layer, Projection p)
{
    if (!groundCopies) { return readColor(colors, layer, p).rgb; }
    Winner best = Winner(vec3(0.0), -1.0e9, layer, 1u, 0u);
    enterSide(best, colors, layer, 1u, p, 0.0);
    return best.color;
}
```

In `rowsOf`, in place of the four lines from `vec3  share;` on:

```glsl
        float a = dot(laidColor(colors, layer, p), BRIGHT);
        p.uv.x += 1.0;
        float b = dot(laidColor(colors, layer, p), BRIGHT);
```

Take out `contest` and `laidNormal`.

**The old ground.** Without **Copies** nobody runs. So `rockColor`, `rockNormal` and `groundDetail`
are again what they were at Checkpoint 18, except for one line at the beginning of the last one.
(If you committed your work then, copy them from there.)

```glsl
// Section 9: rock's color, from its three projections, blended by triplanarWeights.
vec4 rockColor(sampler2DArray colors, vec3 position, vec3 N, vec3 dpx, vec3 dpy)
{
    vec3 weights = triplanarWeights(N);
    vec4 color   = vec4(0.0);
    for (uint side = 0u; side < 3u; ++side)
    {
        if (weights[side] > 0.0)
        {
            color += weights[side] * readColor(colors, ROCK, rockProjection(side, position, N, dpx, dpy));
        }
    }
    return color;
}

// Section 9: and its normal, each projection's bent into the world through its own axis (section 7).
vec3 rockNormal(sampler2DArray normals, vec3 position, vec3 N, vec3 dpx, vec3 dpy)
{
    vec3 weights = triplanarWeights(N);
    vec3 normal  = vec3(0.0);
    for (uint side = 0u; side < 3u; ++side)
    {
        if (weights[side] > 0.0)
        {
            Projection p = rockProjection(side, position, N, dpx, dpy);
            normal += weights[side] * bumped(N, p.axis, readNormal(normals, ROCK, p));
        }
    }
    return normalize(normal);
}
```

```glsl
GroundSurface groundDetail(sampler2DArray colors, sampler2DArray normals, float w[6], vec3 position, vec3 N,
                           vec3 dpx, vec3 dpy)
{
    if (groundCopies) { return groundRace(colors, normals, w, position, N, dpx, dpy); }   // section 18

    // Section 6: every material with a weight, its color read once.
    vec4 color[6];
    for (uint i = 0u; i < 6u; ++i)
    {
        color[i] = vec4(0.0);
        if (w[i] > MIN_WEIGHT)
        {
            color[i] = i == ROCK ? rockColor(colors, position, N, dpx, dpy)
                                 : readColor(colors, i, topProjection(i, position, dpx, dpy));
        }
    }

    // Section 8: the shares the photographs show, from their heights.
    float b[6] = w;
    heightBlend(color, b);

    // Section 6: the colors by their shares. Section 7: and the normals, read only where they show.
    GroundSurface surface = GroundSurface(vec3(0.0), vec3(0.0));
    for (uint i = 0u; i < 6u; ++i)
    {
        if (b[i] > MIN_WEIGHT)
        {
            surface.albedo += b[i] * color[i].rgb;
            if (i == ROCK)
            {
                surface.normal += b[i] * rockNormal(normals, position, N, dpx, dpy);
            }
            else
            {
                Projection p = topProjection(i, position, dpx, dpy);
                surface.normal += b[i] * bumped(N, p.axis, readNormal(normals, i, p));
            }
        }
    }
    surface.normal = normalize(surface.normal);
    return surface;
}
```

**All together.** Above `groundDetail`:

```glsl
// Section 18: the ground in copies: one race for every copy on every side of every layer. There is only one winner, so
// little has to be remembered while a photograph is read. The layers are written out and not in a loop: then the
// compiler knows each of them, and works out its size and its turn beforehand.
GroundSurface groundRace(sampler2DArray colors, sampler2DArray normals, float w[6], vec3 position, vec3 N,
                         vec3 dpx, vec3 dpy)
{
    // Somebody reaches at least the largest weight. The race begins so far below it that none of this first color is
    // left at the end, and whoever cannot come near it is not read.
    float  most = max(max(max(w[SAND], w[GRASS]), max(w[SOIL], w[SCREE])), max(w[ROCK], w[SNOW]));
    Winner best = Winner(vec3(0.0), most - 2.0 * HEIGHT_DEPTH, SAND, 1u, 0u);
    if (w[ROCK] > MIN_WEIGHT)
    {
        vec3 sides = triplanarWeights(N);
        vec3 leads = w[ROCK] - COPY_SHARP * (max(sides.x, max(sides.y, sides.z)) - sides);
        enterSide(best, colors, ROCK, 0u, rockProjection(0u, position, N, dpx, dpy), leads.x);
        enterSide(best, colors, ROCK, 1u, rockProjection(1u, position, N, dpx, dpy), leads.y);
        enterSide(best, colors, ROCK, 2u, rockProjection(2u, position, N, dpx, dpy), leads.z);
    }
    if (w[GRASS] > MIN_WEIGHT) { enterSide(best, colors, GRASS, 1u, topProjection(GRASS, position, dpx, dpy), w[GRASS]); }
    if (w[SOIL] > MIN_WEIGHT)  { enterSide(best, colors, SOIL, 1u, topProjection(SOIL, position, dpx, dpy), w[SOIL]); }
    if (w[SCREE] > MIN_WEIGHT) { enterSide(best, colors, SCREE, 1u, topProjection(SCREE, position, dpx, dpy), w[SCREE]); }
    if (w[SNOW] > MIN_WEIGHT)  { enterSide(best, colors, SNOW, 1u, topProjection(SNOW, position, dpx, dpy), w[SNOW]); }
    if (w[SAND] > MIN_WEIGHT)  { enterSide(best, colors, SAND, 1u, topProjection(SAND, position, dpx, dpy), w[SAND]); }

    // The bumps are read once, for the winner.
    Projection p    = best.layer == ROCK ? rockProjection(best.side, position, N, dpx, dpy)
                                         : topProjection(best.layer, position, dpx, dpy);
    Projection copy = copyOf(best.layer, p, best.copy);
    vec3       n    = readNormal(normals, best.layer, copy);
    n.xy = copy.turn * n.xy;   // section 16: from the copy's own directions to those of p
    return GroundSurface(best.color, bumped(N, p.axis, n));
}
```

</details>

### Checkpoint 27: the bill, once more

**Predict:** will a pixel at **Cliff** read more than before, or less?

- [ ] The five places and the wall, with **Copies**.
- [ ] **Cliff** with **Show reads**.
- [ ] The terrain's time at **Meadow** and **Cliff**, both ways.

<details>
<summary>What you see</summary>

The same kind of ground. Each copy comes from another place now, and where two of them meet, only
one gives the bumps. Without **Copies** it is the ground of Checkpoint 18.

Less. Nearly all of **Cliff** is yellow now. A copy that is read has to have a chance
against a height that is already known. And the bumps are read only once. At **Cliff** that
makes 4.6 reads in place of 5.1, at **Stream** 5.0, and at **Meadow** 4.1. So with
**Copies** a pixel reads less than without.

These are the numbers of our finished program (RTX 4060 Laptop, 1080p, 4× MSAA). The time is that
of the terrain, compared with the ground before this page, on average over four places:

| The shader | Registers | Time |
| --- | --- | --- |
| Before this page | 64 | |
| Three contests inside each other (Checkpoint 26) | 96 | 0.54 ms more |
| A third of the instructions, and more to remember | 124 | 0.84 ms more |
| One race | as many as before this page | 0.04 ms more |
| The same shader, without **Copies** | the same | 0.02 ms more |

Look at the last two rows. The half millisecond is gone, and at **Cliff** the box even saves
0.1 ms now. (0.04 ms is no more than two measurements of the same ground can differ by.) In the
last row the box is empty, and the race and the bars lie unused in the same shader. Nobody pays
for them, because the old ground needs as many registers anyway. At Checkpoint 26 that was not
so. With the box empty, the terrain still took 0.2 ms more than before this page.

Do you like the ground better with **Copies**? Then let `groundCopies` start with `true`, in
`Terrain.h`.

</details>

---

## If something goes wrong

| What you see | Why |
| --- | --- |
| Six red bars, and nothing below any of them | No photographs: the log names the file (section 5) |
| A red bar ends a little before 300 pixels | The partner does not lie one whole tile further on (section 12) |
| Dotted grey lines along the edges of tiles or triangles | `texture` in place of `textureGrad`, or differences that were taken after the move (section 13) |
| Black or bright triangles, half of all | The weights of the cell's other triangle (section 14) |
| Dark patches with **Copies** | A copy that was not read has a share: `contest` is not asked (section 15) |
| The bumps of one stone lie on the color of another | `laidNormal` got other shares than `laidColor` gave (section 14), or `COPIES` stands in only one of the two. At Checkpoint 27: `enter` does not keep `side` or `copy` |
| Some patches are blurred when you look along the ground | `dx` and `dy` were not turned (section 16) |
| Every patch has a sun of its own | The inverse of `turn`, or no turn at all (section 16) |
| One layer is missing, or lies everywhere | A line of `groundRace` names one layer and weighs another (section 18) |

## Exit check

- [ ] **The old ground is still there.** Without **Copies**, all five places and their reads
      are those of Checkpoint 18.
- [ ] **Whose shadow is it?** Take `best.copy  = copy;` out of `enter`, build, and go to
      **Cliff**. Each stone wears the shadows of another. Put it back.
- [ ] **Why eight?** With `COPY_SHARP` at 1, a third of **Cliff** is red under **Show
      reads**. Put the 8 back.
- [ ] With 4× MSAA, validation stays silent.

---

## Where to go from here

- **A stone that everybody knows.** A white one is found again wherever it lies. Take it out of the
  photograph, and place it as an object.
- **Bricks and planks** lie in rows on purpose. For them, dominoes are still the best way.
- **No heights?** Then take the brightness, as Jason Booth does. ([Chapter 15's third
  page](MaterialsTheHeightsInAPicture.md) asks what such a guess is worth.)
- **Always two reads.** Inigo Quilez mixes two of eight moves. On our rock a good part still comes
  back.
- **Two softnesses.** Bartlomiej Wronski mixes coarse shapes softly and fine ones sharply (2025).

Next: [39 — Plants](39-Plants.md)

---

## Sources

- Eric Heitz and Fabrice Neyret, *High-Performance By-Example Noise using a
  Histogram-Preserving Blending Operator*, HPG 2018,
  <https://eheitzresearch.wordpress.com/722-2/>: where the three copies on a grid of triangles
  come from, and the contrast that is given back.
- Thomas Deliot and Eric Heitz, *Procedural Stochastic Textures by Tiling and Blending*, GPU Zen
  2, 2019, <https://eheitzresearch.wordpress.com/738-2/>: the formula in section 14, and the
  differences that are taken before the move.
- Brent Burley, *On Histogram-Preserving Blending for Randomized Texture Tiling*, JCGT 8(4),
  2019, pages 31 to 53, <https://jcgt.org/published/0008/04/02/>: the lost contrast, and the
  double exposures.
- Jason Booth, *Stochastic Texturing*, 24 December 2021,
  <https://medium.com/@jasonbooth_86226/stochastic-texturing-3c2e58d76a14>: the heights
  in place of the table, and copies that are not read because they cannot win.
- Morten S. Mikkelsen, *Practical Real-Time Hex-Tiling*, Journal of Computer Graphics
  Techniques 11, 2022,
  <https://jcgt.org/published/0011/03/05/>: turned copies, and what becomes of their bumps.
- Bartlomiej Wronski, *GPU-Friendly Laplacian Texture Blending*, JCGT 14(1), 2025,
  pages 21 to 39, <https://arxiv.org/pdf/2502.13945>.
- Inigo Quilez, *Texture repetition*, <https://iquilezles.org/articles/texturerepetition/>.
- Jos Stam, *Aperiodic Texture Mapping*, ERCIM report R046, 1997,
  <https://www.dgp.toronto.edu/public_user/stam/reality/Research/pdf/R046.pdf>, and Ares Lagae,
  *Tile-Based Methods in Computer Graphics*, K.U.Leuven, 2007,
  <https://lirias.kuleuven.be/retrieve/67304>: tiles whose edges, or whose corners, fit.
- Johan Andersson, *Terrain Rendering in Frostbite Using Procedural Shader Splatting*, SIGGRAPH
  2007,
  <https://www.advances.realtimerendering.com/s2007/Andersson-TerrainRendering(Siggraph07)-CourseNotes.pdf>:
  a large map of colors over small photographs.
- J.M.P. van Waveren, *id Tech 5 Challenges*, SIGGRAPH 2009,
  <https://www.quaddicted.com/webarchive/mrelusive.com_20170131/publications/presentations/2009_siggraph/05-JP_id_Tech_5_Challenges.pdf>,
  and Ka Chen, *Adaptive Virtual Texture Rendering in Far Cry 4*, GDC 2015,
  <https://gdcvault.com/play/1021761/>: virtual textures.
- The numbers for our ground: measured for this page.
