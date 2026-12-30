# 22 — Deferred Shading, page 2: tiles, and what each path costs

**Chapter 22's pages:** [1. Part 1 — Deferred shading, every light at every pixel](22-Deferred-Shading.md) · **2.
Part 2 — Tiles, and what each path costs**.

Two ways draw the same picture now, and with both of them each pixel asks all 256 lamps. On
this page a whole square of pixels asks once, and the light gets cheap (section 8). Then
comes what the new way cannot do: several samples in a pixel (section 9), and all that does
not fit into the G-buffer (section 10). At the end each pass is measured by itself (section
11).

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 11, in section 8 | What 64 pixels find out together | Squares, dark ones and bright ones |
| 12, end of section 8 | A short list of lamps | The same picture, much faster |
| 13, end of section 10 | A glow at every lamp | Lamps that you can see |
| 14, end of section 11 | Chapter 21's timestamps | A table with both ways side by side |

What you need is in the [header of page 1](22-Deferred-Shading.md).

<a id="deferred-tiles"></a>

# Part 2 — Tiles, and what each path costs (sections 8–11)

---

## 8. Tiled light culling

In `ManyLights.usda` 14 or 15 lamps reach a pixel, and it asks 256. To find the right ones
by itself it would have to ask them all. But its neighbors see almost the same place. So let
a whole square of 8 × 8 pixels ask together, a **tile**. That makes 256 questions for 64
pixels, and not for each of them.

Section 6 has cut the picture into workgroups of just this size. So one workgroup is one tile.

> **Jump:** until now the invocations of the lighting pass were alone, each with its own
> pixel. From here on the 64 of a workgroup work together, as in Chapter 20's Life step.
> They build something in shared memory, wait for each other at `barrier()`, and then each
> goes on with its pixel. Keep three phases apart: measure the tile, list its lamps, light
> the pixels.

### What a tile sees

**Work it out:** look from the eye through one single tile. Which shape does the part of
the world have that you can see? How many side walls has it? And where does it begin and end, if you
care only for what is *lit*?

<details>
<summary>Check your answer</summary>

![Seen from the side, the tile's pixels look out from the eye between two of its four side planes. Inside those planes, between the nearest and the farthest surface the tile shows, is what the tile can light.](images/what-a-tile-can-light.svg)

A thin pyramid with four side walls, and its tip is the eye. So all four go through the eye.
In front and behind it ends where the nearest and the farthest *surface* is that the tile
shows. Nothing nearer or farther has to be lit.

What a lamp reaches is a ball, with its range as the radius. The lamp does not matter for
this tile if the ball lies wholly outside one of the six walls.

</details>

### Phase 1: how near, how far

Every invocation knows how far away its own pixel is. The tile needs the smallest of the 64
distances and the largest. `atomicMin` and `atomicMax` find them, in shared memory, too
(Chapter 20, section 8). But they work only with whole numbers.

**Work it out:** these are the bits of three floats, read as whole numbers: 0.75 is
`0x3F400000`, 2.5 is `0x40200000`, 10.0 is `0x41200000`. What do you notice? And for which
floats would it be wrong?

<details>
<summary>Check your answer</summary>

The larger float is also the larger whole number. A float has its exponent in front and its
fraction behind that, so positive floats have the same order as their bits. For negative
ones it is wrong. The sign is the topmost bit, so −1 would be larger than all of the three,
and −2 larger than −1.

A distance in front of the camera is always positive. So `floatBitsToUint` on the way in, and
`uintBitsToFloat` on the way out.

</details>

<a id="ch22-tile-depth"></a>

### Attempt CH22-tile-depth: 64 pixels, two numbers

In `DeferredLighting.comp.glsl`, above `worldFromDepth`:

```glsl
// Shared by the tile's 64 invocations (Chapter 20 section 6).
shared uint tileNearest;              // the tile's nearest and farthest view depth, as uint bits
shared uint tileFarthest;
```

Write the beginning of `main()` anew, from its first line down to the one with `viewDepth`:

- One invocation gives the two numbers their first values, before anyone compares. Which
  values, so that the first real distance takes their place?
- Each pixel that shows a surface votes. A pixel without one does not.
- So far a pixel outside of the picture returned at once, and so did one without a surface.
  What would happen now if they did?
- After each step comes a `barrier()`.

**Acceptance:** Checkpoint 11.

**Transfer:** a tile shows nothing but the empty background. What do the two numbers hold at
the end? And how can the next phase use that?

<details>
<summary>Hint 1: the first values</summary>

For the nearest something huge, such as 3 · 10³⁸, which is almost the largest `float`. For
the farthest 0.

</details>

<details>
<summary>Hint 2: a flag in place of a <code>return</code></summary>

Keep in a `bool` whether the pixel is inside of the picture. One outside takes the depth
1.0, as if nothing were drawn there. `return` is allowed after the last `barrier()`.

</details>

<details>
<summary>Hint 3: who begins</summary>

The one with `gl_LocalInvocationIndex == 0u`. Then a `barrier()`, or others vote before the
first values are there.

</details>

<details>
<summary>Worked solution: the tile's two distances</summary>

```glsl
    ivec2 pixel  = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size   = imageSize(sceneColor);
    bool  inside = pixel.x < size.x && pixel.y < size.y;   // no early return: barrier() comes below

    if (gl_LocalInvocationIndex == 0u)
    {
        tileNearest    = floatBitsToUint(3.0e38);
        tileFarthest   = 0u;
    }
    barrier();

    // 1. This pixel: is there a surface, where is it, and how far in front of the camera.
    float depth         = inside ? texelFetch(sceneDepth, pixel, 0).r : 1.0;
    bool  surface       = depth < 1.0;   // 1.0 is the clear value: nothing was drawn here
    vec3  worldPosition = worldFromDepth(pixel, depth, size);
    float viewDepth     = -(frame.view * vec4(worldPosition, 1.0)).z;
    if (surface)
    {
        // Positive floats sort like their bit patterns, so integer atomics find the float range.
        atomicMin(tileNearest, floatBitsToUint(viewDepth));
        atomicMax(tileFarthest, floatBitsToUint(viewDepth));
    }
    barrier();

    if (!inside || !surface || parameters.view == DEFERRED_VIEW_UNLIT) { return; }
```

If one invocation leaves early, the others wait for it at `barrier()`. Vulkan does not say
what happens then, and in practice the graphics card hangs (Chapter 20, section 6).

**The transfer.** 3 · 10³⁸ and 0, because nobody has voted. No surface has the distance 0.
So the next phase can tell such a tile by that, and leave it out.

</details>

And for now, show how deep the tile is. After the `switch`:

```glsl
    color = vec3((uintBitsToFloat(tileFarthest) - uintBitsToFloat(tileNearest)) / 20.0);   // for now: white is 20 m
```

### Checkpoint 11: how deep a tile is

Build, and open `ManyLights.usda` with "Deferred", without the light gizmos. **Predict**
first: which tiles will be bright, and which dark?

<details>
<summary>What you see</summary>

On the open ground near you they are almost black. The nearest and the farthest pixel of
such a tile are 10 to 30 cm apart. But along the outline of every pillar and every ball runs
a chain of brighter squares. A part of such a tile shows the pillar, and the rest shows the
ground far behind it. Toward the horizon more and more of them are bright.

</details>

(In the first view seven of ten tiles are less than half a metre deep. The deepest has 67 m,
at the edge of a pillar near you.) If the whole picture is black, nobody has voted.

Take the line out again.

### Phase 2: the four side walls

Chapter 12, section 10 has read planes out of the rows of a matrix. There the left edge of
the picture is x ≥ −w, and that is the plane "row 3 + row 0". The left edge of a tile is not
at −1 but at some *x*<sub>min</sub>.

**Work it out:** x / w ≥ *x*<sub>min</sub>. Which plane is that, made of row 0 and row 3?

<details>
<summary>Check your answer</summary>

w is positive, so you may multiply by it: x − *x*<sub>min</sub> · w ≥ 0. That is **row 0 −
*x*<sub>min</sub> · row 3**.

</details>

In view space the matrix is the projection alone, and its rows are nearly empty: row 0 is
(*P*<sub>00</sub>, 0, 0, 0), row 1 is (0, *P*<sub>11</sub>, 0, 0), and row 3 is (0, 0, −1,
0). **Write down the four walls** of a tile that goes from (*x*<sub>min</sub>,
*y*<sub>min</sub>) to (*x*<sub>max</sub>, *y*<sub>max</sub>).

<details>
<summary>Check your answer</summary>

| Wall | Its four numbers |
| --- | --- |
| left | (*P*<sub>00</sub>, 0, *x*<sub>min</sub>, 0) |
| right | (−*P*<sub>00</sub>, 0, −*x*<sub>max</sub>, 0) |
| top | (0, *P*<sub>11</sub>, *y*<sub>min</sub>, 0) |
| bottom | (0, −*P*<sub>11</sub>, −*y*<sub>max</sub>, 0) |

The fourth number is always 0, because each of them goes through the eye. (*P*<sub>11</sub>
is negative, since y points down. You can use it as it is.)

</details>

If the first three numbers of a wall, its normal, are 1 long, then their dot product with a
point is a distance in metres. A ball lies wholly outside if that distance of its middle is
less than −radius.

**Work it out** for one tile. The window is 1280 pixels wide, *P*<sub>00</sub> is 0.974, and
the tile in column 80 goes from pixel 640 to pixel 648.

1. What are *x*<sub>min</sub> and *x*<sub>max</sub>?
2. What is its right wall, with a normal of length 1?
3. A lamp stands at (0.5, 0.2, −10) in view space. Does it belong in the list if its range
   is 1 m? And if it is 0.3 m?

<details>
<summary>Check your answers</summary>

1. 640 / 1280 · 2 − 1 = 0, and 648 / 1280 · 2 − 1 = 0.0125.
2. (−0.974, 0, −0.0125) divided by its length: (−0.9999, 0, −0.0128).
3. −0.9999 · 0.5 + 0.0128 · 10 is −0.37. The lamp stands 37 cm outside of this wall. With 1
   m it reaches in, and with 0.3 m it does not.

</details>

**And a ball beside an edge of the pyramid**, where two walls meet? It can lie outside of
the pyramid without lying wholly outside of either wall. Is that a mistake?

<details>
<summary>Check your answer</summary>

It gets into the list and lights nothing. That costs a little time, and the picture is
right. The opposite would be a mistake: a lamp that is missing although it reaches
something. That cannot happen with this test.

</details>

### Phase 3: the list

<a id="ch22-tile-list"></a>

### Attempt CH22-tile-list: every lamp that matters, and few others

Below the two shared numbers come the list and its length, and above `main()` a function:

```glsl
const uint TILE_INVOCATIONS = DEFERRED_TILE_SIZE * DEFERRED_TILE_SIZE;

shared uint tileLightCount;
shared uint tileLights[DEFERRED_MAX_TILE_LIGHTS];
```

```glsl
// Can this light reach anything in the tile?
bool lightTouchesTile(LightData light, vec4 sidePlanes[4], float nearest, float farthest);
```

How long the list may get is a number for both languages, below `DEFERRED_TILE_SIZE`:

```c
/* The most lights one tile's list can hold: every light the buffer can (SceneRenderer's MAX_LIGHTS). */
#define DEFERRED_MAX_TILE_LIGHTS 256
```

- `lightTouchesTile` says yes to every distant light. For all others it asks the four walls,
  and whether the lamp reaches the stretch from `nearest` to `farthest`. The lamp's place is
  in the world, and the walls are in view space. Its range is `light.shape.y`.
- In `main()`, between the second `barrier()` and the `return`: make the four walls, and
  test all lamps. The 64 invocations share the work, as they shared the cells in Chapter 20.
  Whoever finds a lamp that passes writes its number into the list. How does each get a
  place of its own there?
- Then a third `barrier()`. And the loop goes over the list now, and no longer over all lamps.

**Acceptance:** Checkpoint 12.

**Transfer:** in every frame the list has another order, because nobody knows who comes
first. Does the picture flicker?

<details>
<summary>Hint 1: a place in the list</summary>

`atomicAdd(tileLightCount, 1u)` returns the number from before. That is your place.
`tileLightCount` needs a first value as well, from the same invocation as the others.

</details>

<details>
<summary>Hint 2: where a tile begins and ends</summary>

It begins at the pixel `gl_WorkGroupID.xy * DEFERRED_TILE_SIZE`, and ends where the next one
begins. Divide by the size of the picture, then `* 2.0 - 1.0`.

</details>

<details>
<summary>Hint 3: who tests which lamp</summary>

Invocation 5 takes the lamps 5, 69, 133 and 197: begin at `gl_LocalInvocationIndex`, and go on by
`TILE_INVOCATIONS`. A tile without a surface needs no list.

</details>

<details>
<summary>Worked solution: test and list</summary>

```glsl
// Section 8: can `light` reach anything in the tile? Distant lights reach everything. A local light's
// reach is a sphere of its range, tested against the tile's four side planes (through the eye, in view
// space) and its depth span. Never false for a light that reaches the tile; sometimes true for one
// that does not.
bool lightTouchesTile(LightData light, vec4 sidePlanes[4], float nearest, float farthest)
{
    if (light.type == LIGHT_DISTANT) { return true; }

    vec3  centre = (frame.view * vec4(light.position.xyz, 1.0)).xyz;
    float radius = light.shape.y;   // the range: the window in lightIrradiance is 0 beyond it
    for (int i = 0; i < 4; ++i)
    {
        if (dot(sidePlanes[i].xyz, centre) < -radius) { return false; }
    }
    float depth = -centre.z;
    return depth + radius >= nearest && depth - radius <= farthest;
}
```

In `main()`, with the first values:

```glsl
        tileLightCount = 0u;
```

After the second `barrier()`, in place of the line with `return`:

```glsl
    // 2. The tile's lights. Its four side planes come from the projection's rows (Chapter 12 section 10);
    //    every invocation tests every 64th light and appends the ones that pass.
    if (tileFarthest != 0u)   // at least one pixel of the tile has a surface
    {
        vec2  tileMin = vec2(gl_WorkGroupID.xy * DEFERRED_TILE_SIZE) / vec2(size) * 2.0 - 1.0;
        vec2  tileMax = vec2((gl_WorkGroupID.xy + 1u) * DEFERRED_TILE_SIZE) / vec2(size) * 2.0 - 1.0;
        float px      = frame.projection[0][0];
        float py      = frame.projection[1][1];
        vec4  sidePlanes[4] = vec4[](vec4( px, 0.0,  tileMin.x, 0.0),    // x >= tileMin.x
                                     vec4(-px, 0.0, -tileMax.x, 0.0),    // x <= tileMax.x
                                     vec4(0.0,  py,  tileMin.y, 0.0),    // y >= tileMin.y
                                     vec4(0.0, -py, -tileMax.y, 0.0));   // y <= tileMax.y
        for (int i = 0; i < 4; ++i) { sidePlanes[i] /= length(sidePlanes[i].xyz); }

        float nearest  = uintBitsToFloat(tileNearest);
        float farthest = uintBitsToFloat(tileFarthest);
        for (uint i = gl_LocalInvocationIndex; i < lightHeader.count; i += TILE_INVOCATIONS)
        {
            if (lightTouchesTile(lights[i], sidePlanes, nearest, farthest))
            {
                tileLights[atomicAdd(tileLightCount, 1u)] = i;
            }
        }
    }
    barrier();

    // 3. This pixel, lit by the tile's lights. Returning is safe from here: no barrier() follows.
    if (!inside || !surface || parameters.view == DEFERRED_VIEW_UNLIT) { return; }
```

The head of the loop has two lines, and three take their place. The rest of it stays, `i` as well:

```glsl
    // Mesh.frag.glsl's loop, over the tile's list instead of every light.
    for (uint t = 0u; t < tileLightCount; ++t)
    {
        uint i = tileLights[t];
```

**The transfer.** Not so that you could see it. A sum of floats depends on the order, but
only in its last bits. At most a pixel here and there is one step brighter or darker.

</details>

The list must have room for every lamp, or it could run over. So `EnableDeferred` makes the
compiler check that, before `inputs`:

```cpp
    static_assert(DEFERRED_MAX_TILE_LIGHTS >= MAX_LIGHTS, "A tile's list must be able to hold every light.");
```

### See the list

One more view shows how long it is. This function goes above `main()`:

```glsl
// Section 8: blue for one light, through green, to red at 32 or more; black for none.
vec3 heatColor(uint count)
{
    if (count == 0u) { return vec3(0.0); }
    float t = clamp(float(count) / 32.0, 0.0, 1.0);
    return t < 0.5 ? mix(vec3(0.0, 0.0, 1.0), vec3(0.0, 1.0, 0.0), t * 2.0)
                   : mix(vec3(0.0, 1.0, 0.0), vec3(1.0, 0.0, 0.0), t * 2.0 - 1.0);
}
```

It gets its `case` after the one for the depth, and in the viewer a button after "Depth":

```glsl
    case DEFERRED_VIEW_LIGHT_COUNT: color = heatColor(tileLightCount);                             break;
```

```cpp
        ImGui::SameLine();
        ImGui::RadioButton("Lights per tile", &view, DEFERRED_VIEW_LIGHT_COUNT);
```

### Checkpoint 12: the same picture, from a few lamps

Build, and open `ManyLights.usda`.

- "Lit", with both buttons: the same picture as before. Look for dark squares. Each of them
  would be a tile that has lost a lamp. Then a wall has the wrong sign, or a normal that is
  not 1 long.
- "Lights per tile": **predict** first where it will be green, and where red.
- In Release, look at the first line of "Frame" with "Forward" and with "Deferred".

<details>
<summary>What you see</summary>

Near you the ground is green, with 15 to 20 lamps in a tile. Farther away it turns yellow
and orange, and close to the horizon it is red, with 32 and more. On average over all that
can be seen a pixel has to ask 23 or 24 lamps now, and no longer 256.

On the RTX 4060 of section 1 the passes that draw the scene take 0.45 ms in place of 3.9,
and on the Radeon 0.8 in place of 5.6.

</details>

![ManyLights.usda from its starting camera, lit on the deferred path: rows of grey pillars, and dark polished and gold spheres between them, stand on a ground washed with overlapping pools of pink, green, blue and amber light. A small bright dot floats over each pool, and the field runs back to a dark horizon.](images/22-many-lights-lit.jpg)

(This picture is the finished program's. The bright dots are section 10's.)

**Work it out:** a pixel close to the horizon is reached by no more lamps than one in the
middle of the field. Why is it red there all the same? Checkpoint 11 has shown it.

<details>
<summary>Check your answer</summary>

The tiles there are deep. Seen so flatly, eight rows of the ground alone cover several
metres. And many tiles show the edge of a pillar, and beside it the ground far behind. Every
lamp along the way is in the list of such a tile, although there is nothing but air around
it.

Two methods help. **2.5D culling** remembers for each tile at which depths there is anything
at all. **Clustered shading** cuts the view into slices of depth as well, so that it becomes
a grid of small boxes, and each has a list of its own. This guide builds neither.

</details>

<details>
<summary>Why 8 × 8, and not larger?</summary>

Larger tiles mean fewer tests and longer lists. With 16 × 16 there are a quarter of the
tests in this view, and 25 lamps in a list on average, not 23. Many engines take 16. Try it:
`DEFERRED_TILE_SIZE` is the only place. (That makes 256 invocations in a workgroup. Vulkan
promises 128, and most graphics cards allow 1024.)

</details>

<details>
<summary>The lighting shader, whole</summary>

```glsl
// Shaders/Scene/DeferredLighting.comp.glsl - Chapter 22: reads what the G-buffer pass has written, and
// makes the picture from it.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "Color.glsl"           // srgbToLinear, for the debug views
#include "FrameBlock.glsl"      // binding 0, as in set 0
#include "PreviewSurface.glsl"
#include "Lights.glsl"          // binding 1, as in set 0
#include "Shadows.glsl"         // bindings 3 and 4, as in set 0
#include "Octahedral.glsl"

layout(local_size_x = DEFERRED_TILE_SIZE, local_size_y = DEFERRED_TILE_SIZE, local_size_z = 1) in;

// The lighting set's own bindings, after set 0's numbers (section 6).
layout(set = 0, binding = 5) uniform sampler2D gbufferBaseColorMetallic;
layout(set = 0, binding = 6) uniform sampler2D gbufferNormal;
layout(set = 0, binding = 7) uniform sampler2D gbufferSurface;
layout(set = 0, binding = 8) uniform sampler2D sceneDepth;
layout(set = 0, binding = 9, rgba16f) uniform image2D sceneColor;   // read, then written

layout(push_constant) uniform PushConstants
{
    DeferredParameters parameters;
};

// Shared by the tile's 64 invocations (Chapter 20 section 6).
shared uint tileNearest;              // the tile's nearest and farthest view depth, as uint bits
shared uint tileFarthest;

const uint TILE_INVOCATIONS = DEFERRED_TILE_SIZE * DEFERRED_TILE_SIZE;

shared uint tileLightCount;
shared uint tileLights[DEFERRED_MAX_TILE_LIGHTS];

// Section 5: a pixel's centre and its depth, back to world space.
vec3 worldFromDepth(ivec2 pixel, float depth, ivec2 size)
{
    vec2 ndc   = (vec2(pixel) + 0.5) / vec2(size) * 2.0 - 1.0;   // -1..1, y down like Vulkan's
    vec4 world = frame.inverseViewProjection * vec4(ndc, depth, 1.0);
    return world.xyz / world.w;
}

// Section 8: can `light` reach anything in the tile? Distant lights reach everything. A local light's
// reach is a sphere of its range, tested against the tile's four side planes (through the eye, in view
// space) and its depth span. Never false for a light that reaches the tile; sometimes true for one
// that does not.
bool lightTouchesTile(LightData light, vec4 sidePlanes[4], float nearest, float farthest)
{
    if (light.type == LIGHT_DISTANT) { return true; }

    vec3  centre = (frame.view * vec4(light.position.xyz, 1.0)).xyz;
    float radius = light.shape.y;   // the range: the window in lightIrradiance is 0 beyond it
    for (int i = 0; i < 4; ++i)
    {
        if (dot(sidePlanes[i].xyz, centre) < -radius) { return false; }
    }
    float depth = -centre.z;
    return depth + radius >= nearest && depth - radius <= farthest;
}

// Section 8: blue for one light, through green, to red at 32 or more; black for none.
vec3 heatColor(uint count)
{
    if (count == 0u) { return vec3(0.0); }
    float t = clamp(float(count) / 32.0, 0.0, 1.0);
    return t < 0.5 ? mix(vec3(0.0, 0.0, 1.0), vec3(0.0, 1.0, 0.0), t * 2.0)
                   : mix(vec3(0.0, 1.0, 0.0), vec3(1.0, 0.0, 0.0), t * 2.0 - 1.0);
}

void main()
{
    ivec2 pixel  = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size   = imageSize(sceneColor);
    bool  inside = pixel.x < size.x && pixel.y < size.y;   // no early return: barrier() comes below

    if (gl_LocalInvocationIndex == 0u)
    {
        tileNearest    = floatBitsToUint(3.0e38);
        tileFarthest   = 0u;
        tileLightCount = 0u;
    }
    barrier();

    // 1. This pixel: is there a surface, where is it, and how far in front of the camera.
    float depth         = inside ? texelFetch(sceneDepth, pixel, 0).r : 1.0;
    bool  surface       = depth < 1.0;   // 1.0 is the clear value: nothing was drawn here
    vec3  worldPosition = worldFromDepth(pixel, depth, size);
    float viewDepth     = -(frame.view * vec4(worldPosition, 1.0)).z;
    if (surface)
    {
        // Positive floats sort like their bit patterns, so integer atomics find the float range.
        atomicMin(tileNearest, floatBitsToUint(viewDepth));
        atomicMax(tileFarthest, floatBitsToUint(viewDepth));
    }
    barrier();

    // 2. The tile's lights. Its four side planes come from the projection's rows (Chapter 12 section 10);
    //    every invocation tests every 64th light and appends the ones that pass.
    if (tileFarthest != 0u)   // at least one pixel of the tile has a surface
    {
        vec2  tileMin = vec2(gl_WorkGroupID.xy * DEFERRED_TILE_SIZE) / vec2(size) * 2.0 - 1.0;
        vec2  tileMax = vec2((gl_WorkGroupID.xy + 1u) * DEFERRED_TILE_SIZE) / vec2(size) * 2.0 - 1.0;
        float px      = frame.projection[0][0];
        float py      = frame.projection[1][1];
        vec4  sidePlanes[4] = vec4[](vec4( px, 0.0,  tileMin.x, 0.0),    // x >= tileMin.x
                                     vec4(-px, 0.0, -tileMax.x, 0.0),    // x <= tileMax.x
                                     vec4(0.0,  py,  tileMin.y, 0.0),    // y >= tileMin.y
                                     vec4(0.0, -py, -tileMax.y, 0.0));   // y <= tileMax.y
        for (int i = 0; i < 4; ++i) { sidePlanes[i] /= length(sidePlanes[i].xyz); }

        float nearest  = uintBitsToFloat(tileNearest);
        float farthest = uintBitsToFloat(tileFarthest);
        for (uint i = gl_LocalInvocationIndex; i < lightHeader.count; i += TILE_INVOCATIONS)
        {
            if (lightTouchesTile(lights[i], sidePlanes, nearest, farthest))
            {
                tileLights[atomicAdd(tileLightCount, 1u)] = i;
            }
        }
    }
    barrier();

    // 3. This pixel, lit by the tile's lights. Returning is safe from here: no barrier() follows.
    if (!inside || !surface || parameters.view == DEFERRED_VIEW_UNLIT) { return; }

    vec4 baseColorMetallic = texelFetch(gbufferBaseColorMetallic, pixel, 0);   // the sRGB format decodes
    vec4 packedSurface     = texelFetch(gbufferSurface, pixel, 0);
    SurfaceSample s;
    s.baseColor = baseColorMetallic.rgb;
    s.metallic  = baseColorMetallic.a;
    s.roughness = packedSurface.r;
    s.ior       = 1.0 + packedSurface.g * 2.0;
    s.brdf      = frame.brdf;   // the same switch as the forward path's
    vec3 N               = decodeOctahedral(texelFetch(gbufferNormal, pixel, 0).xy);
    vec3 geometricNormal = decodeOctahedral(packedSurface.ba * 2.0 - 1.0);
    vec3 V               = normalize(frame.cameraPosition.xyz - worldPosition);

    vec3 color = imageLoad(sceneColor, pixel).rgb;   // the G-buffer pass's ambient light and emission
    // Mesh.frag.glsl's loop, over the tile's list instead of every light.
    for (uint t = 0u; t < tileLightCount; ++t)
    {
        uint i = tileLights[t];
        vec3 L;
        vec3 irradiance = lightIrradiance(lights[i], worldPosition, L);
        if (int(i) == lightHeader.sunIndex)
        {
            irradiance *= sunShadow(worldPosition, geometricNormal, viewDepth);
        }
        color += evaluatePreviewSurface(s, N, V, L, irradiance);
    }
    color *= cascadeDebugColor(viewDepth);

    // Section 7's views: what the G-buffer holds, as Chapter 15's normals view shows a normal.
    switch (parameters.view)
    {
    case DEFERRED_VIEW_BASE_COLOR:  color = s.baseColor;                                          break;
    case DEFERRED_VIEW_NORMAL:      color = srgbToLinear(N * 0.5 + 0.5);                           break;
    case DEFERRED_VIEW_ROUGH_METAL: color = srgbToLinear(vec3(s.roughness, s.metallic, 0.0));      break;
    case DEFERRED_VIEW_DEPTH:       color = srgbToLinear(vec3(viewDepth / (viewDepth + 10.0)));     break;
    case DEFERRED_VIEW_LIGHT_COUNT: color = heatColor(tileLightCount);                             break;
    default:                                                                                       break;
    }
    imageStore(sceneColor, pixel, vec4(min(color, vec3(64000.0)), 1.0));
}
```

</details>

---

## 9. MSAA, and why the deferred path stays at one sample

`EnableDeferred` makes nothing when a pixel has more than one sample (section 4). **Work it
out:** suppose it did.

1. At an edge the four samples of a pixel belong to two surfaces. What does that mean for
   the G-buffer and its depth, 16 bytes for a pixel?
2. The lighting pass lights a pixel once, from its first sample, and gives the result to all
   four. A bright ball hangs in front of a dark wall. What does its outline look like?

<details>
<summary>Check your answers</summary>

1. Each sample needs notes of its own. So it is 64 bytes, and four times as much to write
   and to read.
2. All four samples of a pixel get the same color, that of the ball or that of the wall.
   After the resolve the outline has steps, as if there were only one sample. All the memory
   was for nothing.

So the light would have to be computed for each sample, at least in pixels where the four
are not alike. One can find those pixels, list them, and light them in a second dispatch.
Another cure needs only one sample: temporal anti-aliasing works on the finished picture
(Chapter 18, section 9). This guide builds neither.

</details>

**Try it:** choose 4x in the window "MSAA". The scene is drawn forward, "Deferred" is grey,
the line below it says why, and so does the log. Go back to 1x. The way that you had chosen
is back as well. **Why?**

<details>
<summary>Check your answer</summary>

A new number of samples takes the demo down and sets it up again (Chapter 18, section 7).
`m_renderPath` is a setting of the demo, and no object on the graphics card. So `Teardown`
leaves it alone.

</details>

(Compare the two ways at 1x only. Four samples against one would compare edges, and not light.)

---

## 10. What stays forward

**Work it out:** which of these can go through the G-buffer and the lighting pass, and which
cannot? Why?

1. A pane of glass.
2. Chapter 21's particles.
3. The sky.
4. Grass that lets the light through its blades.
5. A leaf whose edges are soft, by Chapter 18's alpha-to-coverage.

<details>
<summary>Check your answers</summary>

1. and 2. No. In such a pixel two things are seen, one behind the other. The G-buffer has
   room for one.
3. There is no surface. The depth stays at 1, and somebody has to fill these pixels later.
4. Not like this. The lighting pass knows one way in which light meets a surface,
   `evaluatePreviewSurface`, and uses it for every pixel. An engine can write the number of
   a material into the G-buffer, and branch.
5. Only with hard edges. There is no coverage with one sample.

</details>

What cannot go through it is drawn **after** the lighting pass, forward, into the same color
and against the same depth. That works without a change, because `RecordLighting` leaves
both as `endScenePass` does. A renderer that does both is called a **hybrid**.

**Work it out:** a pane of glass stands 5 m in front of you. Close to it, 4.5 m away from
you, is a lamp with a range of 1 m. Behind the pane the tile shows only a wall, 20 m away.
Could the shader of the glass use the list of its tile?

<details>
<summary>Check your answer</summary>

No. 4.5 + 1 is less than 20, so this lamp is not in it. The list was made for the surfaces
in the G-buffer. Glass needs one for the whole way up to them, or the small boxes of
clustered shading.

</details>

### A glow at every lamp

So far only the gizmos show where the lamps are, and they are drawn over everything. Give
the viewer something blended of its own: a soft glow where each lamp is.

<a id="ch22-glows"></a>

### Attempt CH22-glows: a quad for every lamp

`Shaders/UsdViewer/LightGlow.vert.glsl` is Chapter 21's `Particle.vert.glsl` with a lamp in
place of a particle. There is no vertex buffer. Six vertices make a quad, and instance *i*
is lamp *i* of the light buffer. It begins like this:

```glsl
// Shaders/UsdViewer/LightGlow.vert.glsl - Chapter 22: a camera-facing quad at every local light, built
// from gl_VertexIndex and gl_InstanceIndex as Chapter 21 builds a particle. No vertex buffer.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "FrameBlock.glsl"   // frame.view, frame.projection
#include "Lights.glsl"       // set 0 binding 1: instance i draws lights[i]

layout(location = 0) out vec2 corner;   // -1..1 across the quad
layout(location = 1) out vec3 color;    // linear

const float GLOW_RADIUS     = 0.25;   // metres
const float GLOW_BRIGHTNESS = 2.0;    // at the centre: the light's hue, about as bright as a lit bulb

const vec2 corners[6] = vec2[](vec2(-1.0, -1.0), vec2( 1.0, -1.0), vec2( 1.0,  1.0),
                               vec2(-1.0, -1.0), vec2( 1.0,  1.0), vec2(-1.0,  1.0));
```

Write its `main()`:

- The quad looks at the camera, as a particle does, and reaches `GLOW_RADIUS` to each side
  of the lamp.
- The color is the lamp's. But a dim lamp should glow as much as a bright one. So its
  largest channel becomes `GLOW_BRIGHTNESS`. What happens with a lamp that is switched off?
- The light buffer has suns in it as well, and a sun has no place. The draw makes an
  instance for every light, so the shader has to let that quad disappear. How?

**Acceptance:** Checkpoint 13.

**Transfer:** a glow close to a wall ends at the wall in a straight, hard line. What would
the fragment shader have to know to let it end softly? (Chapter 21, section 9 has done
that.)

<details>
<summary>Hint 1: to the side of the camera</summary>

Take the lamp's place into view space first. There the camera's right is +X and its up is
+Y. Add the corner, and then project.

</details>

<details>
<summary>Hint 2: a division by 0</summary>

`max(emission.b, 1e-6)` in the search for the largest channel is enough. 0 divided by that
is still 0.

</details>

<details>
<summary>Hint 3: out of the way</summary>

What lies beyond the far plane is cut away. Which `gl_Position` has a z that is larger than its w?

</details>

<details>
<summary>Worked solution: <code>LightGlow.vert.glsl</code></summary>

```glsl
void main()
{
    LightData light = lights[gl_InstanceIndex];
    corner = corners[gl_VertexIndex];

    // The light's color, scaled so its brightest channel is GLOW_BRIGHTNESS: a dim lamp still shows.
    vec3 emission = light.emission.rgb;
    color = emission / max(max(emission.r, emission.g), max(emission.b, 1e-6)) * GLOW_BRIGHTNESS;

    // A sun is everywhere and nowhere: put its quad past the far plane, where clipping removes it.
    if (light.type == LIGHT_DISTANT)
    {
        gl_Position = vec4(0.0, 0.0, 2.0, 1.0);
        return;
    }

    // Offset in view space, where the camera's right and up are +X and +Y (Chapter 21 section 5).
    vec4 centre = frame.view * vec4(light.position.xyz, 1.0);
    centre.xy  += corner * GLOW_RADIUS;
    gl_Position = frame.projection * centre;
}
```

**The transfer.** How far away the surface behind it is, so it has to sample the scene's
depth. Close to that surface it fades out.

</details>

The fragment shader is a particle's, too, only that it adds light and needs no alpha:

```glsl
// Shaders/UsdViewer/LightGlow.frag.glsl - Chapter 22: a soft round glow, added to what is there.
#version 450

layout(location = 0) in  vec2 corner;
layout(location = 1) in  vec3 color;
layout(location = 0) out vec4 outColor;

void main()
{
    // 1 at the centre, 0 at the circle's edge and beyond, as Chapter 21's particles fade.
    float falloff = max(1.0 - dot(corner, corner), 0.0);
    outColor = vec4(color * falloff * falloff, 0.0);   // additive blending: alpha is not used
}
```

**The C++ side** is Chapter 21, section 5 once more. **Write it**, or copy it:

```cpp
// Demos/UsdViewer/UsdViewerDemo.h - Chapter 22, the glows. Private, after DrawRenderingPanel:
    InitializationResult CreateGlowPipeline();                                           // section 10
    void                 RecordLightGlows(VkCommandBuffer commandBuffer, const RecordContext& frame);   // section 10

// With the other Chapter 22 members. CPU state:
    bool             m_lightGlows   = true;
// GPU objects: Setup to Teardown.
    VkPipelineLayout m_glowLayout   = VK_NULL_HANDLE;   // set 0 only
    VkPipeline       m_glowPipeline = VK_NULL_HANDLE;
```

- `CreateGlowPipeline`: set 0 alone, `BlendMode::Additive`, the depth tested and not
  written. One sample, because the glows are drawn after the scene. `Setup` calls it after
  `EnableDeferred`.
- `RecordLightGlows` is `RecordParticles`: the same two barriers, the same scope, and the
  depth's way back. Only the draw is another one. It has six vertices, and as many instances
  as `WriteLights` has written lights.
- `Record` calls it after the choice between the two ways, for both of them, and before "All
  buffers at once".
- A checkbox in "Rendering", and in `Teardown` the pipeline and its layout.

<details>
<summary>Pipeline, pass, and the four other places</summary>

`UsdViewerDemo.cpp` includes `GraphicsPipeline.h` and `VulkanBarriers.h`.

```cpp
InitializationResult UsdViewerDemo::CreateGlowPipeline()
{
    const VkDescriptorSetLayout frameSetLayout = m_sceneRenderer.FrameSetLayout();
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1,
        .pSetLayouts    = &frameSetLayout,
    };
    VkPipelineLayout createdGlowLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &layoutInfo, nullptr, &createdGlowLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the light glows.");
    }
    m_glowLayout = createdGlowLayout;
    const vulkan_graphics::GraphicsPipelineDesc desc{
        .vertexShader   = "UsdViewer/LightGlow.vert.spv",
        .fragmentShader = "UsdViewer/LightGlow.frag.spv",
        .colorFormats   = { &m_context.formats.color, 1 },
        .depthFormat    = m_context.formats.depth,
        .depthTest      = true,
        .depthWrite     = false,
        .depthCompare   = VK_COMPARE_OP_LESS,
        .blend          = vulkan_graphics::BlendMode::Additive,
        .layout         = m_glowLayout,
    };
    m_glowPipeline = vulkan_graphics::createGraphicsPipeline(m_context.vulkan.device, m_context.pipelineCache, desc);
    if (m_glowPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the light glow pipeline failed.");
    }
    return InitializationResult::success();
}
```

In `Setup`:

```cpp
    if (auto result = CreateGlowPipeline(); !result)            { return result; }
```

```cpp
void UsdViewerDemo::RecordLightGlows(VkCommandBuffer commandBuffer, const RecordContext& frame)
{
    const vulkan_graphics::SceneTargets& targets = frame.targets;

    vulkan_graphics::transitionImage(commandBuffer, targets.colorImage,
                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                    VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    vulkan_graphics::transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT
                        | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);

    const VkRenderingAttachmentInfo colorAttachment{
        .sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView   = targets.colorView,
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .resolveMode = VK_RESOLVE_MODE_NONE,
        .loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD,
        .storeOp     = VK_ATTACHMENT_STORE_OP_STORE,
    };
    const VkRenderingAttachmentInfo depthAttachment{
        .sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView   = targets.depthView,
        .imageLayout = VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL,
        .resolveMode = VK_RESOLVE_MODE_NONE,
        .loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD,
        .storeOp     = VK_ATTACHMENT_STORE_OP_NONE,
    };
    const VkRenderingInfo renderingInfo{
        .sType                = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .renderArea           = { { 0, 0 }, targets.extent },
        .layerCount           = 1,
        .colorAttachmentCount = 1,
        .pColorAttachments    = &colorAttachment,
        .pDepthAttachment     = &depthAttachment,
    };
    vkCmdBeginRendering(commandBuffer, &renderingInfo);

    const VkViewport viewport{ 0.0f, 0.0f,
                               static_cast<float>(targets.extent.width),
                               static_cast<float>(targets.extent.height),
                               0.0f, 1.0f };
    const VkRect2D scissor{ { 0, 0 }, targets.extent };
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

    // A quad per light in the buffer; the vertex shader throws away the distant ones.
    const uint32_t lightCount = static_cast<uint32_t>(std::min<size_t>(m_lights.size(), vulkan_graphics::MAX_LIGHTS));
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_glowPipeline);
    m_sceneRenderer.BindFrameSet(commandBuffer, m_glowLayout, frame.frameIndex);
    vkCmdDraw(commandBuffer, 6, lightCount, 0, 0);

    vkCmdEndRendering(commandBuffer);

    // The depth's return trip, as in Chapter 21.
    vulkan_graphics::transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);
}
```

In `Record`, after the `if` and `else`:

```cpp
    // The hybrid's forward half: blended light glows over the lit scene, on either path (section 10).
    if (m_lightGlows)
    {
        RecordLightGlows(commandBuffer, frame);
    }
```

In `DrawRenderingPanel`, after the `EndDisabled` of the views:

```cpp
        ImGui::Checkbox("Light glows (forward, after either path)", &m_lightGlows);
```

In `Teardown`, after `m_ready = false;`:

```cpp
    if (m_context.vulkan.device != VK_NULL_HANDLE)   // Chapter 22's objects, if Setup made them
    {
        vkDestroyPipeline(m_context.vulkan.device, m_glowPipeline, nullptr);
        vkDestroyPipelineLayout(m_context.vulkan.device, m_glowLayout, nullptr);
    }
    m_glowPipeline = VK_NULL_HANDLE;
    m_glowLayout   = VK_NULL_HANDLE;
```

</details>

### Checkpoint 13: lamps that you can see

Run `GenerateProjects.bat`, build, and untick "Light gizmos" again.

- [ ] In `ManyLights.usda` there is a soft dot at every lamp, with "Forward" and with
      "Deferred". A pillar hides the dots behind it.
- [ ] With "Deferred", tick "All buffers at once", and look up until a glow reaches the
      bottom quarter. The row covers it.
- [ ] Without the tick at "Light glows" they are gone.
- [ ] In `LightTest.usda` the green glow at the right is only half a disc. **Why?**

<details>
<summary>Check your answer</summary>

That lamp lies on its back, 5 cm above the floor, and the glow reaches 25 cm down. The lower
half fails the depth test against the floor. It is the G-buffer pass that has drawn this
floor, and the glow does not notice.

</details>

---

## 11. Measuring both

"Frame" gives one number for everything. What each *pass* takes, Chapter 21's timestamps can
tell (section 8 there). The viewer writes five of them in a frame, and remembers for each
frame slot which way it was drawn.

**Work it out:** four durations are to be measured: the shadows, the scene or the G-buffer,
the lighting, and the glows. Where in `Record` do the five timestamps go? And what about the
lighting when the scene is drawn forward?

<details>
<summary>Check your answer</summary>

| Timestamp | It is written |
| --- | --- |
| 0 | before `RecordShadows` |
| 1 | after it |
| 2 | after the scene pass, or after `RecordGBufferPass` |
| 3 | after `RecordLighting`; forward it comes right after 2 |
| 4 | after the glows |

Forward there is nothing between 2 and 3, and the difference of the two means nothing. So
the panel shows 0 there.

</details>

**Write it.** Most of it you have from Chapter 21. `timestampValidBits` is copied from
`ParticlesDemo.cpp`, unchanged. `CreateTimestamps` and `WriteTimestamp` are the same but for
the names. New is that `ReadTimings` puts its numbers into the column of the way that this
slot was drawn in. Then switching once fills both columns.

In `UsdViewerDemo.h` one include, and a struct before the class:

```cpp
#include <array>
```

```cpp
// Chapter 22 section 11: GPU milliseconds per pass, from timestamp queries.
struct PassTimings
{
    float shadows  = 0.0f;
    float opaque   = 0.0f;   // forward: the scene pass; deferred: the G-buffer pass
    float lighting = 0.0f;   // deferred only
    float glows    = 0.0f;   // the blended light glows, drawn forward on both paths
};
```

and in the class:

```cpp
// Demos/UsdViewer/UsdViewerDemo.h - Chapter 22, the timings. Private, after RecordLightGlows:
    InitializationResult CreateTimestamps();                                             // section 11
    void                 WriteTimestamp(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t which);
    void                 ReadTimings(uint32_t frameIndex);

// CPU state:
    std::array<PassTimings, 2>  m_timings{};   // [RenderPath]: the last measurement of each path
// GPU objects:
    VkQueryPool      m_queryPool       = VK_NULL_HANDLE;
    double           m_timestampPeriod = 0.0;   // nanoseconds per tick
    uint64_t         m_timestampMask   = 0;
    std::array<bool, vulkan_graphics::FRAMES_IN_FLIGHT>                        m_timestampsPending{};
    std::array<vulkan_graphics::RenderPath, vulkan_graphics::FRAMES_IN_FLIGHT> m_timedPath{};   // which path each slot timed
```

<details>
<summary>The functions</summary>

Above the namespace, together with `timestampValidBits`:

```cpp
static constexpr uint32_t TIMESTAMP_COUNT = 5;
```

```cpp
// Chapter 22 section 11: Chapter 21's CreateTimestamps, with five timestamps a frame.
InitializationResult UsdViewerDemo::CreateTimestamps()
{
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(m_context.vulkan.physicalDevice, &properties);
    m_timestampPeriod = static_cast<double>(properties.limits.timestampPeriod);

    const uint32_t validBits = timestampValidBits(m_context.vulkan.physicalDevice);
    if (validBits == 0)
    {
        return InitializationResult::success();   // no timestamps here: the panel omits the timings
    }
    m_timestampMask = validBits >= 64 ? ~0ull : (1ull << validBits) - 1ull;

    const VkQueryPoolCreateInfo queryPoolInfo{
        .sType      = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
        .queryType  = VK_QUERY_TYPE_TIMESTAMP,
        .queryCount = TIMESTAMP_COUNT * vulkan_graphics::FRAMES_IN_FLIGHT,
    };
    VkQueryPool createdQueryPool = VK_NULL_HANDLE;
    if (vkCreateQueryPool(m_context.vulkan.device, &queryPoolInfo, nullptr, &createdQueryPool) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateQueryPool failed for the viewer's timings.");
    }
    m_queryPool = createdQueryPool;
    return InitializationResult::success();
}
```

`Setup` calls it after `CreateGlowPipeline`:

```cpp
    if (auto result = CreateTimestamps(); !result)              { return result; }
```

```cpp
void UsdViewerDemo::WriteTimestamp(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t which)
{
    if (m_queryPool == VK_NULL_HANDLE) { return; }
    vkCmdWriteTimestamp2(commandBuffer, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, m_queryPool,
                         frameIndex * TIMESTAMP_COUNT + which);
}
```

```cpp
// After this slot's fence: what it timed the last time it ran, filed under the path it ran.
void UsdViewerDemo::ReadTimings(uint32_t frameIndex)
{
    if (!m_timestampsPending[frameIndex]) { return; }
    m_timestampsPending[frameIndex] = false;

    uint64_t ticks[TIMESTAMP_COUNT]{};
    if (vkGetQueryPoolResults(m_context.vulkan.device, m_queryPool, frameIndex * TIMESTAMP_COUNT, TIMESTAMP_COUNT,
                              sizeof(ticks), ticks, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT) != VK_SUCCESS)
    {
        return;
    }
    const auto milliseconds = [&](uint32_t from, uint32_t to) {
        return static_cast<float>(static_cast<double>((ticks[to] - ticks[from]) & m_timestampMask)
                                  * m_timestampPeriod * 1e-6);
    };
    const bool deferred = m_timedPath[frameIndex] == vulkan_graphics::RenderPath::Deferred;
    m_timings[static_cast<uint32_t>(m_timedPath[frameIndex])] = PassTimings{
        .shadows  = milliseconds(0, 1),
        .opaque   = milliseconds(1, 2),
        .lighting = deferred ? milliseconds(2, 3) : 0.0f,   // forward has none: timestamps 2 and 3 are adjacent
        .glows    = milliseconds(3, 4),
    };
}
```

In `Teardown` three lines: the first at the beginning of the `if`, the second right after
it, and the third before `m_sceneRenderer.Shutdown();`:

```cpp
        vkDestroyQueryPool(m_context.vulkan.device, m_queryPool, nullptr);

    m_queryPool    = VK_NULL_HANDLE;

    m_timestampsPending.fill(false);
```

</details>

<details>
<summary>The lines in <code>Record</code>, and the table</summary>

After `PrepareDraws`, and before `RecordShadows`:

```cpp
    // Chapter 22 section 11: last time's timings for this slot, then this frame's five timestamps.
    ReadTimings(frame.frameIndex);
    if (m_queryPool != VK_NULL_HANDLE)
    {
        vkCmdResetQueryPool(commandBuffer, m_queryPool, frame.frameIndex * TIMESTAMP_COUNT, TIMESTAMP_COUNT);
    }
    WriteTimestamp(commandBuffer, frame.frameIndex, 0);
```

The other four are one line each, with the numbers 1 to 4, such as

```cpp
WriteTimestamp(commandBuffer, frame.frameIndex, 1);
```

- **1** after `m_lastFrameIndex = frame.frameIndex;`, the line that follows `RecordShadows`.
- **2** in each branch: between `RecordGBufferPass` and `RecordLighting`, and after `endScenePass`.
- **3** right after the `if` and `else`.
- **4** right after the `if` with the glows. So the row of small pictures is not measured.

Before `handBackSceneTarget`, the slot remembers what it has measured:

```cpp
    m_timedPath[frame.frameIndex]         = deferred ? vulkan_graphics::RenderPath::Deferred
                                                     : vulkan_graphics::RenderPath::Forward;
    m_timestampsPending[frame.frameIndex] = m_queryPool != VK_NULL_HANDLE;
```

At the end of "Rendering", after the checkbox for the glows:

```cpp
        // Each path's last measurement stays, so switching shows both.
        if (m_queryPool != VK_NULL_HANDLE && ImGui::BeginTable("timings", 3, ImGuiTableFlags_Borders))
        {
            ImGui::TableSetupColumn("GPU ms");
            ImGui::TableSetupColumn("Forward");
            ImGui::TableSetupColumn("Deferred");
            ImGui::TableHeadersRow();
            const PassTimings& forward  = m_timings[0];
            const PassTimings& deferred = m_timings[1];
            const auto row = [](const char* name, float a, float b) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn(); ImGui::TextUnformatted(name);
                ImGui::TableNextColumn(); ImGui::Text("%.3f", a);
                ImGui::TableNextColumn(); ImGui::Text("%.3f", b);
            };
            row("Shadows", forward.shadows, deferred.shadows);
            row("Scene / G-buffer", forward.opaque, deferred.opaque);
            row("Lighting", forward.lighting, deferred.lighting);
            row("Glows", forward.glows, deferred.glows);
            row("Total", forward.shadows + forward.opaque + forward.lighting + forward.glows,
                deferred.shadows + deferred.opaque + deferred.lighting + deferred.glows);
            ImGui::EndTable();
        }
```

</details>

### Checkpoint 14: the table

Build Release, with the present mode of section 1. In `ManyLights.usda` click each of the
two ways once, and both columns have numbers. Then do the same in `LightTest.usda`, and
**predict** first: it has five lights, and one of them is a sun with shadows. Which way is
faster? (Until you have clicked both ways, a column still shows the numbers of the last
file.)

<details>
<summary>What it says</summary>

Forward, by a little. (Shadows are drawn in both, so look at the rows below them.)

</details>

(Measure only like this. A graphics card that waits for the screen most of the time slows
itself down, and then every number is several times too large.)

### What the numbers say

All four passes together, in milliseconds, in Release at 1280 × 720:

| | RTX 4060 in a laptop | | Radeon 890M | |
| --- | --- | --- | --- | --- |
| | Forward | Deferred | Forward | Deferred |
| `LightTest.usda`, 5 lights | 0.18 | 0.22 | 0.88 | 0.94 |
| `ManyLights.usda`, 256 lamps | 3.91 | 0.45 | 5.61 | 0.79 |

**Work it out:** the new way is seven to nine times as fast with 256 lamps, and slower with
five. What does it pay even without a single lamp?

<details>
<summary>Check your answer</summary>

The G-buffer: 56 bytes to write and to read for each pixel (section 1), and a pass over the
whole window. With five lights there is hardly anything that could be saved to make up for
it.

</details>

**Where do they cross?** Somewhere between 5 lamps and 256. Find out for your graphics card.
Put this into `Record`, before `WriteLights`, for now, and open `ManyLights.usda`:

```cpp
    // For now: 2 leaves every second lamp in both directions of the field, 64 of 256, and 4 leaves 16.
    const size_t step = 2;
    size_t       kept = 0;
    for (size_t i = 0; i < m_lights.size(); ++i)
    {
        if ((i / 16) % step == 0 && (i % 16) % step == 0) { m_lights[kept++] = m_lights[i]; }
    }
    m_lights.resize(kept);
```

Write down both totals for 16, 64 and 256 lamps. Then take it out again. (On the computer
that draws with its CPU the new way was ahead already with 16 lamps, 60 ms against 82.)

### When to take which

| | Forward | Deferred, with tiles |
| --- | --- | --- |
| The loop runs | for each time a pixel is shaded, and every lamp | once for each pixel, and the lamps near its tile |
| On top comes | nothing | the G-buffer, and a pass over the whole window |
| Several samples in a pixel | the shader still runs once for each triangle in it | four times the G-buffer, and light for each sample at the edges |
| Glass and smoke | drawn with the rest | drawn forward afterwards |
| Materials | each may have a shader of its own | one shader for all |
| It is good for | few lamps, MSAA, little memory bandwidth | many lamps, much overdraw |

---

## When it does not work

| Symptom | Likely cause |
| --- | --- |
| Deferred shows only ambient light and emission | The lighting pass sees no lights: its set is not at set number 0 in the pipeline layout, or binding 1 is not the light buffer |
| The deferred image's lighting slides when the camera moves | `inverseViewProjection` is stale or zero: `makeFrameData` does not fill it, fills it before `viewProjection`, or the demo builds its `FrameData` some other way |
| Lighting upside down, or offset by half a pixel | `worldFromDepth` flips *y* (Vulkan's NDC is already *y* down) or omits the `+ 0.5` |
| Banded highlights in Deferred only | The normal stored in 8 bits, or the octahedral encode and decode disagree |
| Dark colors too dark, or banded, in Deferred only | The base color image is `UNORM` instead of `_SRGB`, or the shader decodes it a second time |
| Dark square tiles where a light should reach | `lightTouchesTile` drops it: a plane's sign is wrong, the planes are not normalized, or the radius is not the range |
| Garbage or a hang in the last row or column of tiles | An invocation returned before a `barrier()` |
| Validation: image layout at `vkCmdDispatch` | `RecordLighting`'s or `RecordOverview`'s barriers in are missing, or a descriptor names another layout |
| `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDispatch`, binding 4 | The shadow map's second barrier lacks `COMPUTE_SHADER` (section 6) |
| Deferred breaks right after choosing another file | `SwitchToFile` does not call `Resize`, so the G-buffer was never rebuilt |
| The Deferred button is greyed out | MSAA is above 1x (section 9) |
| Glows show through walls | The glow pipeline's depth test is off |

---

## Exit check

Run the viewer under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses). What you
have ticked at [checkpoint 10](22-Deferred-Shading.md#deferred-switch-checkpoint) and at checkpoint 13 is still true. And:

- [ ] `ManyLights.usda` looks the same with "Forward" and with "Deferred", without a dark
      square anywhere, and the total of the second column is far below that of the first.
- [ ] "Lights per tile" is green near you and red close to the horizon. Where nothing was
      drawn, the background stays.
- [ ] You know from how many lamps on the new way is faster on your graphics card.
- [ ] **The barrier for the G-buffer is needed.** In `RecordLighting`, let its second half
      name `FRAGMENT_SHADER` once more, as at checkpoint 6. Now the layer names three
      bindings, 5, 6 and 7. Put it back.

[Chapter 50](50-Screen-Space-Ambient-Occlusion.md), an optional lesson after 24, reads this G-buffer's depth for ambient
occlusion.

Next: [23 — The Sky](23-The-Sky.md), drawn behind everything, after the opaque scene on either path.

---

## Appendix A — `make_many_lights.py`

`Assets/Scenes/make_many_lights.py` writes the scene, with plain Python 3. You need it only
to change the scene. It takes the number of lamps for one side of the field. Without a
number that is 16, and 16 × 16 = 256 is as many as the light buffer holds.

| Object | What it is | What it is good for |
| --- | --- | --- |
| `Ground` | a grey square, 80 m wide (0.5, roughness 0.7) | light falls on it; the lamps stand over 64 m of it |
| `Pillar_r_c`, 64 | cubes, 0.8 m wide and 2 to 5 m tall, one in every field of 8 m, in `Clay` | they hide each other, so forward some pixels are shaded more than once |
| `Ball_r_c`, 64 | balls with a radius of 0.7 m between the pillars, every third in `Gold` and the rest in `Polished` (roughness 0.2) | highlights, and other values for roughness and metallic |
| `Light_r_c`, one for each place | `SphereLight`s with a radius of 0.05 and an intensity of 4, each with a hue of its own, 0.4 to 1.6 m high, up to 1 m beside the points of a grid | each reaches 10 m, so a tile keeps 23 or 24 of 256 on average |
| `Camera` | 5 m up, 38 m back, 10° down, along the field | near lamps are large, and far ones close together: red tiles toward the horizon |
| `Sky` | a `DomeLight`, faint and blue, intensity 0.02 | night, but nothing is all black |

A lamp with an `intensity` of 4 and `normalize` sends 4 / 4 = 1 (Chapter 16, section 2). Its
range is where 1 / *d*² falls to 0.01, and that is 10 m:

```python
random.seed(22)
SIDE    = int(sys.argv[1]) if len(sys.argv) > 1 else 16   # 16 x 16 = 256 lights
SPACING = 64.0 / SIDE   # metres between lights: the grid always spans the same 64 m
# A sphere light with normalize = 1 has radiant intensity intensity / 4 (Chapter 16 section 2), so 4 is
# an intensity of 1, and Chapter 16's automatic range, where I / d^2 falls to 0.01, is 10 m.
INTENSITY = 4.0
```

```python
# The lights: a jittered grid, each at its own height and in its own hue.
for row in range(SIDE):
    for column in range(SIDE):
        x = (column - (SIDE - 1) / 2) * SPACING + random.uniform(-1.0, 1.0)
        z = (row - (SIDE - 1) / 2) * SPACING + random.uniform(-1.0, 1.0)
        y = random.uniform(0.4, 1.6)
        r, g, b = colorsys.hsv_to_rgb(random.random(), 0.65, 1.0)
        prims.append(f"""
    def SphereLight "Light_{row}_{column}"
    {{
        color3f inputs:color = ({r:.3f}, {g:.3f}, {b:.3f})
        float inputs:intensity = {INTENSITY}
        bool inputs:normalize = 1
        float inputs:radius = 0.05
        double3 xformOp:translate = ({x:.2f}, {y:.2f}, {z:.2f})
        uniform token[] xformOpOrder = ["xformOp:translate"]
    }}""")
```

---

## Sources

Where each idea comes from: [Concept sources](ConceptSources.md#compute-vegetation-and-water).

- **Deferred shading and the G-buffer.** Michael Deering et al., "The Triangle
  Processor and Normal Vector Shader", SIGGRAPH 1988; Takafumi Saito and Tokiichiro
  Takahashi, "Comprehensible Rendering of 3-D Shapes", SIGGRAPH 1990, which
  named the G-buffer.
- **Tiled light culling in compute.** Johan Andersson, "DirectX 11 Rendering in
  Battlefield 3", GDC 2011; Andrew Lauritzen, "Deferred Rendering for Current
  and Future Rendering Pipelines", SIGGRAPH 2010 course *Beyond Programmable
  Shading*.
- **Forward+ and 2.5D culling.** Takahiro Harada, Jay McKee, and Jason C. Yang,
  "Forward+: Bringing Deferred Lighting to the Next Level", Eurographics 2012;
  Takahiro Harada, "A 2.5D Culling for Forward+", SIGGRAPH Asia 2012.
- **Clustered shading.** Ola Olsson, Markus Billeter, and Ulf Assarsson,
  "Clustered Deferred and Forward Shading", High-Performance Graphics 2012.
- **Octahedral normals.** Zina H. Cigolle, Sam Donow, Daniel Evangelakos, Michael
  Mara, Morgan McGuire, and Quirin Meyer, "A Survey of Efficient
  Representations for Independent Unit Vectors", JCGT 3(2), 2014.
- **Which formats every device supports.** The Vulkan specification's
  "Required Format Support" tables.
