# 38 — Ground Materials, page 3: cliffs and distance

**Chapter 38's pages:** [1. Part 1 — What the ground is made of](38-Ground-Materials.md) · [2. Part 2 — Up
close](GroundMaterialsCloseUp.md) · **3. Part 3 — Cliffs and distance** ·
[4. Part 4 — Optional: one tile further on](GroundMaterialsWithoutRows.md).

[Page 2](GroundMaterialsCloseUp.md) put six photographs under your feet, with bumps and with borders. On steep
ground and far away they still look wrong. What you need from earlier chapters stands in the
[header of page 1](38-Ground-Materials.md). The checkpoints go on counting.

<a id="ground-cliffs-distance"></a>

# Part 3 — Cliffs and distance (sections 9–11)

## 9. Rock from three sides

### Drawn out

Press **Cliff**, hold **E** until you are 500 m high, and look level at the face. The grain
of the rock runs down it in long streaks. The photograph is laid on from above, and what is
short from above can be long when you stand in front of it.

**Work it out:** a slope stands at an angle θ. How many times as long is it as its shadow on
the ground, when the light comes from straight above? What is that at 30 degrees, and at 77,
as on this face?

<details>
<summary>Check your answers</summary>

1 / cos θ. At 30 degrees it is 1.15, and nobody sees that. At 77 degrees it is 4.4, and a
pebble becomes a streak.

</details>

The photograph is fine. It is laid on from the wrong side. Rock is what steep ground is made
of, so rock gets the cure. Scree lies flatter, most of it below 30 degrees, and stays as it
is.

### Three sides

> **Jump:** so far a picture was laid on in one way, from above. Rock is laid on in three
> ways at once: from above, along *x*, and along *z*. Each of the three is a `Projection`
> like any other, with a `uv`, two differences and an axis. Then the three are mixed at
> every pixel, by how squarely the ground faces each of them.

How squarely it faces them is in the normal. Take its three numbers to the fourth power, and
divide by their sum.

**Work it out:** a slope has the normal (0.6, 0.8, 0). Which shares do the three sides get?
And what would they be with the numbers themselves in place of their fourth powers?

<details>
<summary>Check your answers</summary>

0.6⁴ = 0.13 and 0.8⁴ = 0.41, so the side along *x* gets 0.24, the one from above 0.76, and
the third nothing. Without the powers it would be 0.43 and 0.57. Then two photographs would
be printed over each other nearly everywhere. The power lets the nearest side win quickly,
and keeps the zones narrow in which two are mixed. (It also makes every number positive.)

</details>

<a id="ch38-cliffs-and-distance-share-a-budget"></a>

### Attempt CH38-cliffs-and-distance-share-a-budget: who is worth a read?

`GroundMaterials.glsl`, after `readNormal`:

```glsl
vec3 triplanarWeights(vec3 N);
```

- You get back three shares that add up to 1: *x* for the side along *x*, *y* for the one
  from above, *z* for the side along *z*.
- Every side costs a read of the colour and one of the normal. So a side that would show
  less than 2 % is not read at all. Its share has to be exactly 0, and the others get what
  it would have had.
- The 2 % go after `HEIGHT_DEPTH`:

```glsl
// Section 9: a projection that would show less than this share of the rock is not read at all.
const float SIDE_MIN = 0.02;
```

**Acceptance:** Checkpoint 15. And on paper: the normal (0.3, 0.95, 0).

**Transfer:** up to which angle is a slope of rock read only once? (Let it lean along *x* alone.)

<details>
<summary>Hint 1: the fourth power</summary>

`N * N * N * N` multiplies each of the three by itself.

</details>

<details>
<summary>Hint 2: below 2 %</summary>

`step(SIDE_MIN, weights)` is 0 for each number below the limit and 1 for the others.

</details>

<details>
<summary>Hint 3: how often do you divide?</summary>

Twice. Once to know the shares, and once more after some of them have been taken away.

</details>

<details>
<summary>Worked solution: <code>triplanarWeights</code></summary>

```glsl
// Section 9: how much of each projection shows at N: |n| to the fourth, so the nearest axis wins quickly. A
// share under SIDE_MIN is not read at all, and the others share what it would have had.
vec3 triplanarWeights(vec3 N)
{
    vec3 weights = N * N * N * N;
    weights /= weights.x + weights.y + weights.z;
    weights *= step(SIDE_MIN, weights);
    return weights / (weights.x + weights.y + weights.z);
}
```

On paper: 0.3⁴ = 0.008 and 0.95⁴ = 0.81. The first share is 1 %, so it goes, and the result
is (0, 1, 0).

**The transfer.** tan⁴ θ has to be below 0.02 / 0.98, so tan θ is below 0.38. That is 21
degrees. All flat rock costs one read of each picture, as before.

</details>

To see the three shares, show them as red, green and blue. For now, on land, before the last
line of that part:

```glsl
            albedo = triplanarWeights(N);   // for now (section 9)
```

### Checkpoint 15: a cliff in three colours

**Predict:** which colour does the meadow have, and which colours does the cliff have?

<details>
<summary>What you see</summary>

The meadow, the beach and all gentle ground are pure green, because only the picture from
above counts there. At **Cliff** the foot of the face is green. Above it the face is red on
the left and blue on the right, and between them one passes softly into the other. Here and
there a pale patch ends in a hard edge. There a side falls below 2 %, and you leave it out. On
the screen 2 % are 38 of 255, so in pure colours you see the step.

</details>

Take the line out again.

### Standing upright

A photograph on a wall has to stand upright. So *v* runs down the wall. And *u* runs across
it, level. But to which side?

**Work it out:** you stand in front of a wall that faces +*x*, so you look along −*x*. Which
way is your right hand, +*z* or −*z*? And in front of a wall that faces −*x*?

<details>
<summary>Check your answers</summary>

−*z* at the first, and +*z* at the second. (Your right hand is the cross product of where
you look and up: (−1, 0, 0) × (0, 1, 0) = (0, 0, −1).) So the direction depends on the sign
of the normal. With one direction for both, one of the two walls would show the photograph
as in a mirror.

</details>

<a id="ch38-side-projections"></a>

### Attempt CH38-side-projections: a photograph on a wall

After `readNormal`, and above `triplanarWeights`:

```glsl
Projection sideProjection(vec3 position, vec3 dpx, vec3 dpy, vec3 h);
Projection rockProjection(uint side, vec3 position, vec3 N, vec3 dpx, vec3 dpy);
```

- `sideProjection` lays the rock onto a wall. `h` is the level direction in which *u* grows,
  and *v* grows downwards. It is as large as from above. All four members of the
  `Projection` want a value.
- `rockProjection` picks one of the three: `side` 0 is along *x*, 1 is from above, and 2 is
  along *z*. For 1 you have a function already. For the other two it has to find `h`.
- A normal can have an *x* of exactly 0. Then `sign()` gives you 0, and `h` is nothing at all.

**Acceptance:** Checkpoint 16. There you will use the domes again.

**Transfer:** suppose you forget the sign, and *u* runs along −*z* on both kinds of wall.
Would you see that in a photograph of rock? And would you see it in the light?

<details>
<summary>Hint 1: the place on the wall</summary>

How far along `h` is it? `dot(position, h)`. How far down? `-position.y`. Both are divided
by `GROUND_TILE[ROCK]`.

</details>

<details>
<summary>Hint 2: the other three members</summary>

The two differences are treated as the place was. The axis is the direction in which *u*
grows, and you have been given that.

</details>

<details>
<summary>Hint 3: finding <code>h</code></summary>

`float sx = N.x < 0.0 ? -1.0 : 1.0;` is never 0. Along *x*, `h` is (0, 0, −`sx`). Along *z*,
do the same turned by a quarter: a wall that faces +*z* has +*x* on your right.

</details>

<details>
<summary>Worked solution: <code>sideProjection</code> and <code>rockProjection</code></summary>

```glsl
// Section 9: rock on a side face, the photograph standing upright on it: u along `h`, a level direction
// across the face, and v down it.
Projection sideProjection(vec3 position, vec3 dpx, vec3 dpy, vec3 h)
{
    float tile = GROUND_TILE[ROCK];
    Projection p;
    p.uv   = vec2(dot(position, h), -position.y) / tile;
    p.dx   = vec2(dot(dpx, h), -dpx.y) / tile;
    p.dy   = vec2(dot(dpy, h), -dpy.y) / tile;
    p.axis = h;
    return p;
}
```

```glsl
// Section 9: rock's three projections, by `side`: 0 from the x side, 1 from above, 2 from the z side. Seen
// from outside, a face looking along +x has -z to its right, and one looking along -x has +z; so the x side's
// u runs along -z times the sign of N.x, and the z side's along +x times the sign of N.z. No face is mirrored.
Projection rockProjection(uint side, vec3 position, vec3 N, vec3 dpx, vec3 dpy)
{
    if (side == 1u)
    {
        return topProjection(ROCK, position, dpx, dpy);
    }
    float sx = N.x < 0.0 ? -1.0 : 1.0;
    float sz = N.z < 0.0 ? -1.0 : 1.0;
    vec3  h  = side == 0u ? vec3(0.0, 0.0, -sx) : vec3(sz, 0.0, 0.0);
    return sideProjection(position, dpx, dpy, h);
}
```

**The transfer.** Not in the photograph: stone in a mirror is stone. But `bumped` works out
"up the picture" from `N` and the axis. On the wall that faces −*x* it would get (0, −1, 0),
which is down, and every bump on this wall would be lit from below.

</details>

**Write two more:** rock's colour and rock's normal, each mixed from the sides that count.
They go after `triplanarWeights`.

```glsl
vec4 rockColor(sampler2DArray colors, vec3 position, vec3 N, vec3 dpx, vec3 dpy);
vec3 rockNormal(sampler2DArray normals, vec3 position, vec3 N, vec3 dpx, vec3 dpy);
```

<details>
<summary><code>rockColor</code> and <code>rockNormal</code></summary>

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
```

```glsl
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

</details>

In `groundDetail`, rock goes its own way in both loops. In the first, in place of the line
that reads the colour:

```glsl
            color[i] = i == ROCK ? rockColor(colors, position, N, dpx, dpy)
                                 : readColor(colors, i, topProjection(i, position, dpx, dpy));
```

and in the second, in place of the two lines with the normal:

```glsl
            if (i == ROCK)
            {
                surface.normal += b[i] * rockNormal(normals, position, N, dpx, dpy);
            }
            else
            {
                Projection p = topProjection(i, position, dpx, dpy);
                surface.normal += b[i] * bumped(N, p.axis, readNormal(normals, i, p));
            }
```

The contest of heights needs nothing new. Rock's height is mixed together with its colour.

### Checkpoint 16: a cliff of rock

- [ ] **Cliff**, from 500 m up, level: nothing runs down the face in streaks any more. (From
      its foot you see little of the change, because you look along the face.)
- [ ] Put the domes of section 7 in again, both pieces, and look from the same height. On
      the face they are as high as they are wide now, and bright on the same side as their
      neighbours. Where one side passes into the other, two rows of domes lie over each
      other like a lattice. That is the mixing, and no mistake. Take the domes out again.
- [ ] Look at the whole face, here or at **Snow**. Choose a stone that you would know again. **Where
      do you find its twin?**

<details>
<summary>Check your answer</summary>

8 m higher, or 8 m further on along *x* or *z*, because that is how wide the photograph is. (Where
the wall stands askew to both, that is more along the wall: here up to 10 m.) Its copies stand side
by side like tiles in a bathroom. The rows are level, and they run on round every corner, because on
both sides *v* is nothing but the height. You have to search for them: this picture was made so that nothing
in it catches the eye. The one before it was 2.4 m wide, and one saw the rows at once.

</details>

## 10. The far island

### Far away

**Work it out:** in a window of 720 lines a pixel covers 1.6 mm for each metre of distance.
The picture of the grass is 1.4 m wide. How many pixels wide is it at 50 m, at 150 m and at
300 m?

<details>
<summary>Check your answers</summary>

17, 6 and 3. At 50 m it is a meadow. At 150 m it is a handful of pixels, over and over, and
that makes a fine grid. At 300 m nothing is left of it but its average. And yet it is read
as often as before.

</details>

So the photographs end. Up to 150 m you see all of them. By 300 m they have faded into the
colour from the air, and beyond that nothing is read. In `Terrain.frag.glsl`, above
`RING_COLORS`:

```glsl
// Chapter 38 section 10: the photographs up to DETAIL_NEAR metres away, fading into the far color by DETAIL_FAR.
const float DETAIL_NEAR = 150.0;
const float DETAIL_FAR  = 300.0;
```

**Write it:** `near`, in `main`. While the switch is on it is 1 up to the first distance and
0 from the second one on. `main` has worked out the distance already.

<details>
<summary><code>near</code></summary>

```glsl
    // Section 6: how much of the photographs shows here, while the switch is on; section 10: all of it up to
    // DETAIL_NEAR, fading out by DETAIL_FAR.
    float near = (terrain.flags & TERRAIN_GROUND_DETAIL) != 0u ? 1.0 - smoothstep(DETAIL_NEAR, DETAIL_FAR, range) : 0.0;
```

</details>

> **Jump:** what do they fade *into*? Into the colour of section 3, which no file holds. It
> is worked out from the map's mip levels, the six colours and the patches. Keep section 1
> in mind: a mip level of the map is an average of weights, so it is true at every distance.
> And the tint of section 6 has given each photograph the same average. That is why the two
> meet.

### Checkpoint 17: where the photographs end

- [ ] **Meadow**: fly low over the grass, towards the hills, and look for the line where the
      photographs end.
- [ ] From the viewpoint, use the switch **Detail up close**. **How many pixels change, and why?**
- [ ] Set `DETAIL_FAR` to 2,000 and look from the viewpoint once more. Then put it back.

<details>
<summary>Check your answers</summary>

There is no line. And from the viewpoint not one pixel changes, because the nearest ground
is 878 m below you. With 2,000 m some of the ground below does read the photographs, and the
switch changes it.

</details>

<details>
<summary>Do the two really have the same average?</summary>

Nearly. The contest of heights gives a material more or less than its weight, the smallest
mip levels are rounded, and the bumps change the light a little. At **Meadow**, over all the
ground between 100 and 300 m, the average colour moves by about 1 %.

</details>

<details>
<summary>And the rows on the cliff?</summary>

They are near, so nothing in this section helps. [Page 4](GroundMaterialsWithoutRows.md) is about
them. It is optional, and nothing after it needs it.

</details>

## 11. What it costs

### Counting

What a pixel of ground costs is mostly what it reads. So let it count.

**Work it out:** how many reads of this chapter's pictures does each of these pixels make?
The map has two layers, and both are always read.

1. Land that is 500 m away.
2. Grass at your feet, and nothing but grass.
3. Flat ground where grass and rock meet.
4. The worst that can happen: all six materials, all of them seen, and the rock from three sides.

<details>
<summary>Check your answers</summary>

| Pixel | Map | Colours | Normals | Together |
| --- | --- | --- | --- | --- |
| **Ground materials** is off | 0 | 0 | 0 | 0 |
| 1. Land beyond 300 m, or deep water | 2 | 0 | 0 | 2 |
| Shallow water nearby | 2 | 1 | 0 | 3 |
| 2. One material | 2 | 1 | 1 | 4 |
| 3. Two materials: one has won, or both can be seen | 2 | 2 | 1 or 2 | 5 or 6 |
| A cliff: rock from two or three sides, and one other | 2 | 3 or 4 | 1 to 4 | 6 to 10 |
| 4. The worst | 2 | 8 | 8 | 18 |

The colour of every material with a weight is read, because the contest needs its height. A
normal is read only for those that have won something.

</details>

In `GroundMaterials.glsl`, after `SIDE_MIN`, stands a number that every function of the file
can reach:

```glsl
// Section 11: how many reads of the ground's images this pixel has made.
uint groundReads = 0u;
```

**Where does it grow?** In three functions, and with these two lines. Put each where it belongs:

```glsl
    groundReads += 2u;                               // section 11
```

```glsl
    groundReads += 1u;   // section 11
```

<details>
<summary>Check your answer</summary>

The first in `groundWeights`, after its two reads. The second in `readColor` and in
`readNormal`, before each one's `textureGrad`. Rock needs none of its own, because it reads
through these two.

</details>

Four colours for the counts, in `HorizonTypes.h` after the six colours, because the panel
shows them, too:

```c
/* Chapter 38 section 11: Show reads' colours, linear, by how many ground reads a pixel made. */
#define READS_GREEN   vec4(0.10f, 0.70f, 0.10f, 1.0f)   /* up to 3 */
#define READS_YELLOW  vec4(0.90f, 0.80f, 0.10f, 1.0f)   /* 4 to 6 */
#define READS_ORANGE  vec4(1.00f, 0.45f, 0.05f, 1.0f)   /* 7 to 10 */
#define READS_RED     vec4(0.90f, 0.05f, 0.05f, 1.0f)   /* 11 or more */
```

The last function of the include picks one of them:

```glsl
// Section 11: a pixel's ground reads as a color (HorizonTypes.h): green up to 3, yellow 4 to 6, orange 7 to
// 10, red 11 or more.
vec3 readsColor(uint reads)
{
    return reads <= 3u  ? READS_GREEN.rgb
         : reads <= 6u  ? READS_YELLOW.rgb
         : reads <= 10u ? READS_ORANGE.rgb
                        : READS_RED.rgb;
}
```

In `main`, after the false colours, it is mixed into the picture, half and half, so that a
cliff still looks like a cliff:

```glsl
    if ((terrain.flags & TERRAIN_SHOW_READS) != 0u)
    {
        color = mix(color, readsColor(groundReads), 0.5);
    }
```

And the fourth switch, in the same places as the third:

```c
#define TERRAIN_SHOW_READS      256u   /* Chapter 38 section 2: how many ground reads each pixel makes */
```

```cpp
    bool showReads       = false;   // section 11: how many ground reads each pixel makes
```

```cpp
    if (settings.showReads)      { flags |= TERRAIN_SHOW_READS; }
```

```cpp
    ImGui::SameLine();
    ImGui::Checkbox("Show reads", &m_terrainSettings.showReads);
```

Under it, the panel says what the colours mean:

```cpp
    // Section 11: while Show reads is on, what its colours mean.
    if (m_terrainSettings.showReads)
    {
        constexpr std::array<glm::vec4, 4>   bands{ READS_GREEN, READS_YELLOW, READS_ORANGE, READS_RED };
        constexpr std::array<const char*, 4> counts{ "0-3", "4-6", "7-10", "11+" };
        ImGui::TextUnformatted("Reads");
        for (size_t band = 0; band < bands.size(); ++band)
        {
            const glm::vec3 shown = scene::linearToSrgb(glm::vec3(bands[band]));   // ImGui's colors are sRGB
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(shown.r, shown.g, shown.b, 1.0f), "%s", counts[band]);
        }
    }
```

### Checkpoint 18: what each pixel costs

**Predict** the colour of the island from the viewpoint, of the meadow at **Meadow**, and of
the face at **Cliff**. Green is up to 3 reads, yellow 4 to 6, orange 7 to 10, and red more.
Then tick **Show reads**.

<details>
<summary>What you see</summary>

- [ ] From the viewpoint everything is green: two reads for each pixel, for the map.
- [ ] **Meadow** is yellow where there is only grass, and green behind it. Along the clumps
      of rock there is orange, and a little red.
- [ ] **Cliff** is about half yellow and half orange: yellow where the rock is read from two
      sides, orange where it is three, or where scree joins in.

</details>

A count is not yet a time. A read is one instruction. At a flat angle the sampler fetches up
to sixteen times as many texels for it, and two pixels with the same colour can take
differently long. What it costs on your graphics card you see on the panel, under **Times**,
in the line for the terrain. Read it at the same place three times: with **Ground
materials** off, with it on, and with **Detail up close** off. (Other work can fall into
that interval, too: Chapter 37, section 9.)

<details>
<summary>A budget, and what to cut first</summary>

A time is only good or bad against a limit. Chapter 37, section 9 has one for the whole
demo, for an RTX 4060 Laptop at 1920 × 1080 with 4× MSAA. For the ground's materials allow
0.4 ms more, at the worst of **Wood**, **Village** and **Edge**, where half of the window is
ground within 300 m. That is an aim, and not a measurement.

If you need more than that, cut in this order, and measure after each:

1. The sampler's sixteenfold reach at flat angles (anisotropy), to 8 and then to 4. For that
   the photographs need a sampler of their own, because `createMaterialSampler` always asks
   for 16.
2. The two distances, to 100 and 200 m, and then to 75 and 150 m.
3. Rock from three sides. From above only, it is one read of each picture.
4. The normals beyond 64 m.
5. The order: draw the terrain after the objects, so that nothing is spent on ground behind
   a house. That changes Chapter 37's `Record` and its timers. The next part is about it.

</details>

<a id="ground-who-comes-first"></a>

### Who comes first?

The fifth point takes nothing away from the picture. The depth test leaves the same pixels,
whatever is drawn first. But the order decides how much is worked out for nothing. If
something nearer is there already, a pixel is dropped *before* its shader runs. If that comes
later, the pixel has been worked out, and is painted over.

On the island of the later chapters both are expensive, the ground and what stands on it.
Should the ground come first, or last?

**Work it out** before you open the answers. What is worked out for nothing in each of the
two orders, and which one is better?

1. You stand in a meadow, at the edge of a wood. The grass reaches to your knees, and it is
   drawn together with the trees.
2. You stand in a wood, on a slope. Behind the top of the hill the wood goes on.

<details>
<summary>Check your answers</summary>

1. The ground last. The blades hide most of the ground around you. If it comes first, all of
   it is worked out, and then covered.
2. Here both orders waste something. The trees hide ground. But the hill hides trees, too,
   and the program does not know that. It only asks whether a tree is in view, and not what
   stands before it. If the trees come first, all the leaves behind the hill are worked out,
   and then the hill covers them. Leaves lie in many layers, so in this wood it is a little
   better to begin with the ground.

On the RTX 4060 Laptop, with 1920 × 1080 pixels and four samples, in milliseconds:

| | The ground | The trees | The whole frame |
| --- | --- | --- | --- |
| **Wind edge**, a meadow, the ground first | 4.2 | 2.5 | 19.7 |
| **Wind edge**, the ground last | 2.7 | 2.1 | 17.1 |
| **Forest floor**, a wood, the ground first | 4.5 | 3.5 | 16.9 |
| **Forest floor**, the ground last | 3.6 | 4.7 | 17.2 |

(The card changes its speed while it works. The same frame, measured again a little later,
was up to 1 ms longer or shorter. So in the wood the two parts say more than the whole. And the
finished program is faster than all four rows by now, because it saves in other places, too: 14.7
at Wind edge and 13.2 at Forest floor.)

</details>

The finished program draws the near trees, the houses and the grass first, and then the ground.
The meadow gains more than the wood loses, and the wood has a cure of its own: not to draw
trees that stand behind a hill at all.

Two things come even later. The far trees of Chapter 40 are one. Their shader writes the depth
itself. So nobody knows it before the shader has run, and no order can save them anything. The
sky is the other. It lies behind everything, so it comes last.

If you try it in your own `Record`, look at **Times**. The ground stands under the name of
the objects now, because each time is what lies between two marks.
[Chapter 37, page 3](ObjectsShadowsAndTimers.md#horizon-timing-intervals) says what the
finished program does about that.

### What the next chapters read

The map is there for more than the ground's colour. Most of what grows on this island asks it first:

| Who | What for | Chapter |
| --- | --- | --- |
| The ferns, flowers and bushes | Which of them grows here: a compute shader reads all six weights | 39 |
| The grass | How dense it stands: the weights of grass, soil and sand | 41 |
| The coast | It adds images of its own to set 1, from binding 4 on | 43 |
| The grass far away | How much of the ground looks like grass, where no blade is drawn any more | 58 |

Other games do the same. Far Cry 5 feeds its trees, its grass and its rocks from the data of
its terrain, and Horizon Zero Dawn places its plants by rules over maps of the world. (Both
are in the sources.) After Chapter 39, [Foliage batches](FoliageBatches.md) shows the next step: the weights
choose *what* grows at a place, and shared meshes and materials decide how all of it is
drawn.

Chapter 37's forest does not ask the map, and it need not: 95 % of it stands on grass and
soil as it is.

---

## If something goes wrong

| What you see | Why |
| --- | --- |
| You change `GroundMaterials.glsl`, and the picture stays as it was | The build does not know the file: run `GenerateProjects.bat`, and build again (section 2) |
| The log says "No material map", and the ground is Chapter 37's | One of the two files is missing beside the executable, or it is a small text file and not a picture: run `git lfs pull`, then build again (section 2) |
| Streams in the sea, beaches on the hills | The map and the heightmap come from two different runs of the script. All three files have to come from one (the appendix) |
| The map's colours are shifted, or wrong in one place | The file was opened and saved in a picture editor. Take the original again |
| Validation names set 1 and the fragment stage when a pipeline is made | A binding of the island's set is not visible to the fragment shader: every one takes `ISLAND_STAGES` (section 2) |
| The far ground flickers while you turn | The patches do not fade, or the footprint is worked out inside an `if` (section 3) |
| The log says "No ground textures", and the ground is flat up close | The warning names the file. It is missing, or of another size, or a small text file (section 5) |
| Up close the ground is too bright, too dark or of another hue, with a border at 150 to 300 m | The tint is missing (section 6), or the colours are in an `_UNORM` image (section 5) |
| Seams of blur along the borders of the materials, on some graphics cards only | A `texture()` inside an `if` (section 6) |
| Every bump is lit from below | A normal map with green down the picture (section 5), or the wrong one of two directions in `bumped` (section 7) |
| Speckled shadows on ground that lies in the sun | `sunShadow` got the bumpy normal (section 7) |
| Walls that face one way are lit from below, and the others are right | The sign of `h` (section 9) |

## Exit check

- [ ] **The ground of Chapter 37 is still there.** Switch the clouds off, so that the sky
      stands still. Without the tick at **Ground materials**, the viewpoint and **Wood**
      look as they did before this chapter, to the last pixel.
- [ ] **Clumps, and no clumps.** Take the line with `heightBlend` out of `groundDetail`,
      build, and look at the slope at **Meadow**: a pale band of rock over the grass. Put it
      back.
- [ ] **Streaks, and no streaks.** Let `triplanarWeights` return `vec3(0.0, 1.0, 0.0)`,
      build, and look at **Cliff** from 500 m up. Put it back.
- [ ] **Files may be missing.** Rename `IslandMaterials1.png` beside the executable: one
      warning, **Map none**, and Chapter 37's ground. Give it its name back, and rename
      `Assets/Terrain/Ground/Snow/Height.png` there: one warning that names the file, and
      flat colours up close. The demo runs in both cases.
- [ ] **The layer watches the stages.** In `CreateIslandSet`, after the loop, take the
      fragment stage away from binding 1, build and run:

  ```cpp
      bindings[1].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT;
  ```

  Validation reports `VUID-VkGraphicsPipelineCreateInfo-layout-07988` when the terrain's
  pipeline is made, and names `groundMap`. Put it back.
- [ ] With 4× MSAA, and while you change the size of the window, validation stays silent.

---

## Where to go from here

- **Tiles that do not repeat.** Each pixel mixes copies of a picture that are moved by chance
  (Heitz and Neyret), and turned as well (Mikkelsen). That is [page 4](GroundMaterialsWithoutRows.md).
- **Two sizes for each layer.** The same picture once more, four or five times as large,
  multiplied in. It brings spots of another size. (The rows stay as strong as they were.
  Page 4 measures it.)
- **Depth from the heights.** They are in the alpha of the colours already. A shader can
  march through them along the line of sight (parallax), or tessellation can move the
  nearest vertices by them.
- **More materials.** A third layer of the map has room for three more, and costs one more
  read. For dozens of them, engines store something else in each cell: the *numbers* of its
  two to four strongest materials, and their weights. Then the reads stay the same, but you
  have to do the filtering yourself, because numbers that are names cannot be averaged.
- **Something on top.** The snow line of a season, leaves under the trees, paths between the
  villages: painted into a small map of their own and laid over these weights.
- **Compressed pictures.** BC7 for the colours and BC5 for the normals take a quarter of the
  memory. They need a loader for such files, and a question to the device.
- **A normal from the heightmap for each pixel,** far away, where a cell of the ring is
  larger than a ridge.

Next in this chapter: [Part 4 — Optional: one tile further on](GroundMaterialsWithoutRows.md)

Next without Part 4: [39 — Plants](39-Plants.md)

---

## Sources

Per-lesson sources and their limits: [Concept sources](ConceptSources.md#far-view-composition-and-optional-continuations).

- Hans Theobald Beyer, *Implementation of a method for hydraulic erosion*, 2015
  (Chapter 36's source): the droplets whose footprints section 1 records.
- ambientCG, CC0: *Grass 004*, made procedurally,
  <https://ambientcg.com/view?id=Grass004>; *Ground 048*,
  <https://ambientcg.com/view?id=Ground048>; *Snow 006*,
  <https://ambientcg.com/view?id=Snow006>. Downloaded 2026-10-11.
- The sand, the scree and the rock are this guide's own: `Assets/Terrain/make_ground.py` paints
  them.
- The Khronos Group, *Vulkan Specification*, "Image Copies with Scaling"
  (`vkCmdBlitImage`: an sRGB source is converted to linear before filtering),
  and *The OpenGL Shading Language*, "Derivative Functions" (derivatives are
  undefined in non-uniform control flow).
- Andrey Mishkinis, *Advanced Terrain Texture Splatting*, 2013,
  <https://www.gamedeveloper.com/programming/advanced-terrain-texture-splatting>: section 8's
  contest of heights, for two materials, and with the same 0.2.
- Ubisoft, *Terrain Rendering in Far Cry 5*, GDC 2018: the same terrain data
  feeds the trees, grass and rocks.
- Guerrilla Games, *GPU-Based Run-Time Procedural Placement in Horizon: Zero
  Dawn*,
  https://www.guerrilla-games.com/read/gpu-based-procedural-placement-in-horizon-zero-dawn:
  placement by rules over world maps such as humidity and distance to a river.
- Eric Heitz and Fabrice Neyret, *High-Performance By-Example Noise using a
  Histogram-Preserving Blending Operator*, Proceedings of the ACM on Computer
  Graphics and Interactive Techniques 1(2), 2018 (HPG 2018): tiles blended
  from randomly offset copies on a triangle grid, with no visible repeat.
- Morten S. Mikkelsen, *Practical Real-Time Hex-Tiling*, Journal of Computer
  Graphics Techniques 11, 2022, <https://jcgt.org/published/0011/03/05/>: the
  same on hexagons, with turned copies, and cheap enough for real time.

---

## Appendix — the material map in `make_island.py`

You need this only for a map of your own: with more streams, a lower snow line, or another
island. The script is on the `start` branch, `Assets/Terrain/make_island.py`. It is plain
Python 3, with nothing to install. In that folder, `python make_island.py` takes two to
three minutes and up to 2.7 GiB of memory. At the end it says what the land is made of:

```text
land: sand 6.89 %, grass 80.77 %, soil 2.05 %, scree 4.44 %, rock 5.80 %, snow 0.04 %
snow 0.148 km2
```

It writes `Island.png` and the two files of the map as one set. With another version of
Python, or another C library, it makes *another island*, and a map that fits that one
(Chapter 36, section 7). So never mix the files of two runs. `git restore` brings the
original ones back.

`SOIL_FROM` and `SOIL_TO` say how many drops make a stream. With 90 and 260 in place of 150
and 420, 7 % of the land is soil and not 2 %. `SNOW_LOW` and `SNOW_HIGH` move the snow. With
`--quick` you get a small preview beside the others, in seconds, and nothing loads it.

### What it counts

`fx` and `fy` say where in its cell a drop is. The nearest cell gets the count:

```python
            # Chapter 38: the footprint, in the cell the drop was nearest to. It draws nothing from rng and
            # leaves the four lines below as they are, so the heights come out exactly the same.
            near = i + (fx >= 0.5) + (fy >= 0.5) * w
            visits[near] += 1.0
            if amount > 0.0:
                settled[near] += amount
```

### What it makes of that

`make_materials` knows five things of each cell:

| Name | What it is |
| --- | --- |
| `h` | its height in metres |
| `s` | its slope, measured between its two neighbours |
| `v` | how many drops came through, averaged over 3 × 3 cells, as if one drop had fallen on each cell |
| `d` | how much soil was left there, in metres, averaged over 3 × 3 cells, twice |
| `n` | how much of the 13 × 13 cells around it is cliff, with a slope above 0.8 |

```python
            if h <= 0.0:
                weights = (1.0, 0.0, 0.0, 0.0, 0.0, 0.0)
            else:
                soil = smoothstep(SOIL_FROM, SOIL_TO, v)
                scree = smoothstep(0.04, 0.30, n) * (0.25 + 0.75 * smoothstep(10.0, 70.0, d))
                rock = smoothstep(0.65, 1.05, s)
                rock += (1.0 - rock) * 0.5 * smoothstep(640.0, 800.0, h)
                snow = smoothstep(SNOW_LOW, SNOW_HIGH, h) * (1.0 - smoothstep(SNOW_STEEP_FROM, SNOW_STEEP_TO, s))
                sand = (1.0 - smoothstep(2.5, 9.0, h)) * (1.0 - smoothstep(0.12, 0.30, s))
                # Grass first, then each layer over what is there: what it covers keeps (1 - its mask).
                weights = [0.0, 1.0, 0.0, 0.0, 0.0, 0.0]
                for index, mask in ((2, soil), (3, scree), (4, rock), (5, snow), (0, sand)):
                    weights = [weight * (1.0 - mask) for weight in weights]
                    weights[index] = mask
```

Rock has a second line here: between 640 and 800 m, half of what is not rock yet becomes
rock, also on flat ground. That is the bare ground above the trees.

**Work it out:** around a cell 17 % of the ground is cliff, and the water has left 40 m of
soil. How strong is its coat of scree?

<details>
<summary>Check your answer</summary>

17 % is half way from 4 to 30 %, and 40 m is half way from 10 to 70 m. So both `smoothstep`s
are 0.5, and 0.5 · (0.25 + 0.75 · 0.5) = 0.31.

</details>

<details>
<summary>How a script grows without changing its island</summary>

The island was there before the map, and it had to stay the same to the last bit. A random
number more, anywhere, moves all that come after it. A sum in another order is rounded in
another way, and a million drops make another island of that. These four rules stand in the
script:

```python
# Rules that keep Island.png byte for byte the same while the map is made beside it:
#   1. recording the footprints (erode) draws nothing from rng;
#   2. erode's four `h[...] += amount * ...` lines are never rewritten (precomputing their weights would
#      change the order of the rounding, and the heights);
#   3. the map is made after the PEAK scale and before step 3, from heights step 3 does not change;
#   4. any noise a map ever needs comes from its own random.Random(SEED + 38), never from rng.
```

</details>
