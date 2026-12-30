# 30 — A Rougher Sea, page 3: the sky in the water

**Chapter 30's pages:** [1. Part 1 — Cascades](30-A-Rougher-Sea.md) · [2. Parts 2 and 3 — A measured sea, and
foam that lingers](RougherSeaMeasured.md) · **3. Part 4 — The sky in the water**.

You have a sea with measured waves, and foam that stays ([page 2](RougherSeaMeasured.md), Checkpoints 10 to 16).
Water is mostly a mirror, so it can only look as good as what it mirrors. So far that is
two shades of blue. On this page it is the sky of Chapter 23, and the clouds of Chapter 28.
What you need from other chapters is listed on [page 1](30-A-Rougher-Sea.md).

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 17, in section 9 | Four calls | A sky behind the sea, and a brown band |
| 18, end of section 9 | A longer edge | Water up to the horizon |
| 19, in section 10 | A cube to look things up in | The sky in the water |
| 20, in section 10 | One factor | A path of light |
| 21, end of section 10 | A second cube | Clouds in the water, and a path that goes out |
| [22, end of section 11](#sea-sky-checkpoint) | A copy of the settings | A slider that refuses |

---

<a id="sea-sky"></a>

# Part 4 — The sky in the water (sections 9–11)

## 9. The sea under the engine's sky

> **Jump:** until now the demo had a sky of its own, one single color. From here on the sky
> is the engine's. There is one setting for all demos (Chapter 23, section 8), and this demo
> only reads it. So the sea has to look right with each of its three values, and "Off" is
> one of them.

### Four calls

A demo owns a `Sky`, as it owns its renderer, and it talks to it in four places. You have
done that before (Chapter 23, section 9). **Write them:** the member `m_sky`, `Initialize`,
`Update`, `Draw` and `Shutdown`. **Work out** first where each of them goes:

1. The water will read the sky's cube in section 10, so the cube will stand in the set that
   `CreateSurface` makes. What does that mean for `Initialize`?
2. `Update` fills a cube with a compute shader. Where in `Record` is that allowed?
3. `Draw` puts the sky at depth 1.0, wherever nothing else is. Before the water or after it?
4. The sky wants to know about the sun, and the clouds want a time. Whose sun, and whose time?

<details>
<summary>Check your answers, and the lines</summary>

The member is `vulkan_graphics::Sky m_sky;`, and `SeaDemo.h` includes
`PillowFort/VulkanGraphics/Sky.h`.

1. It goes *before* `CreateSurface`. In `Setup`:

```cpp
    if (auto result = m_sky.Initialize(m_context.vulkan, m_context.pipelineCache, m_context.formats); !result)
    {
        return result;   // section 9: before the surface, whose set names the sky's cube
    }
```

2. Before the scene pass begins, for a dispatch is not allowed inside. So it is step 9,
   after the line with `m_foamHistory`. It goes before mark 3. Then "surface" stays what you
   have measured at checkpoint 9, the drawing alone, and the sky and the clouds count as
   "maps".

```cpp
    // 9. Section 9: the engine's sky, baked again only if it changed (Chapter 23 section 7). After this
    //    its cube can be sampled by the surface's fragment shader.
    //    Section 10: Chapter 28's clouds come with it; they need the camera and the time.
    m_sky.Update(commandBuffer, frame.frameIndex, frame.sky,
                 { .sunDirection   = sunTravelDirection(m_settings.sunElevation, m_settings.sunAzimuth),
                   .sunIrradiance  = sunIrradiance(m_settings),
                   .cameraPosition = m_cameraTransform.translation,
                   .time           = m_time });
```

3. After it. Then the sky is only worked out for the pixels that the water has left free. In
   `RecordSurface`, after `vkCmdDraw`:

```cpp
    // Section 9: the sky, wherever the sea did not reach (Chapter 23 section 7). Nothing when it is off.
    m_sky.Draw(commandBuffer, frameData.view, frameData.projection);
```

4. The panel's sun, the same that lights the water, with the same strength. And the time of
   the sea: with **Time scale** at 0 the clouds stand still, too.

`Shutdown` goes into `Teardown`, between the preview and the scene renderer:

```cpp
    m_sky.Shutdown();   // section 9
```

</details>

### Checkpoint 17: a brown band

Build, and start with `--demo Sea`. In the window "Tone mapping" open **Sky**, and set
**Mode** to "Sun sky".

There is a sky with clouds. But the sea has an edge now. Between the water and the horizon
lies a dark brown band.

**Work out what it is.** You are 12 m above the water, and the water in front of you ends
after 250 m.

1. How far below the horizon does the water end, in degrees?
2. What is the sky below the horizon (Chapter 23, section 6)?
3. The same edge was there before. Why did you hardly see it?

<details>
<summary>Check your answers</summary>

1. 12 / 250 = 0.048, that is 2.7°. In a window with 720 lines that is 30 pixels.
2. Ground. A little more than 1° below the horizon it is all brown.
3. Behind the water was the color to which the window is cleared, the pale blue of the
   horizon. At such a flat angle the water mirrors just that color, and the haze adds more
   of it: 84 % of what you see there is the same blue. So both sides of the edge were nearly
   alike.

</details>

### The edge of the sea

More patches would push the edge away, but it takes very many of them. Look at it from the
other side: what does one see of water that is four kilometres away?

**Work it out:** the haze has a distance of 900 m. How much of its own color does the water
have left after 4 km?

<details>
<summary>Check your answer</summary>

exp(−4000 / 900) = 1.2 %. The rest is the color of the horizon. So far out it does not
matter whether there are waves, or how large the triangles are.

</details>

So a few very long triangles will do. The outermost points of the sheet are pulled outwards,
away from the camera, until they are 4 km away. The last ring of squares becomes long
strips. That is called a **skirt**. (The camera sees 5 km far, so 4 km are safe.)

<a id="ch30-skirt"></a>

### Attempt CH30-skirt: water up to the horizon

At the end of `main` in `SeaSurface.vert.glsl`, before `worldPosition` is set:

```glsl
    // Section 9: the skirt.
    bool outerX = false;   // yours: is this point on the left or the right edge of the whole sheet?
    bool outerZ = false;   // yours: and on the near or the far edge?
    if (outerX || outerZ)
    {
        // yours: gridPosition and displacement
    }
```

with a number above `cascadeDisplacement`:

```glsl
// Section 9: how far the skirt reaches, metres. Inside the camera's far plane, 5 km.
const float SKIRT_DISTANCE = 4000.0;
```

- `tile` goes from −1 to 1, or with **Patches each side** at 4 from −4 to 4. `corner` goes
  from 0 to `OCEAN_GRID_CELLS` in each tile. Which points are the outermost ones? Look out:
  a tile in the middle has a corner 0, too.
- Such a point keeps its direction, seen from the camera, but gets the distance `SKIRT_DISTANCE`.
- First leave its height at 0, and go up to 60 m. Is the band gone? **Work out** how far
  below the horizon water is that is 4 km away. Then think of a height at which a point lies
  on the horizon, however far away it is.

**Acceptance:** Checkpoint 18: no band, from 12 m, from 60 m, and with 4 patches on each side.

**Transfer:** a boat sails 2 km away from you, outside of the patches. Do you see it?

<details>
<summary>Hint 1: the outermost points</summary>

On the left edge: the leftmost tile, and in it `corner.x == 0u`. On the right edge: the
rightmost tile, and `corner.x == uint(OCEAN_GRID_CELLS)`.

</details>

<details>
<summary>Hint 2: outwards</summary>

From the camera to the point leads `gridPosition - frame.cameraPosition.xz`. Make its length
1, and go `SKIRT_DISTANCE` metres that way.

</details>

<details>
<summary>Hint 3: the height</summary>

The horizon is where you look straight ahead. A point that is as high as your eye is always there.

</details>

<details>
<summary>Worked solution: the skirt</summary>

```glsl
    // Section 9: the skirt. The grid's outermost vertices are pulled out to SKIRT_DISTANCE and up to
    // the camera's own height, where any distance lies exactly on the horizon: the last ring of quads
    // reaches it from any height, and the sky's ground never shows below it.
    int  edge   = tiles / 2;
    bool outerX = (tile.x == -edge && corner.x == 0u) || (tile.x == edge && corner.x == uint(OCEAN_GRID_CELLS));
    bool outerZ = (tile.y == -edge && corner.y == 0u) || (tile.y == edge && corner.y == uint(OCEAN_GRID_CELLS));
    if (outerX || outerZ)
    {
        gridPosition = frame.cameraPosition.xz + normalize(gridPosition - frame.cameraPosition.xz) * SKIRT_DISTANCE;
        displacement = vec3(0.0, frame.cameraPosition.y, 0.0);   // no wave: from that far, none is a pixel
    }
```

At height 0 the edge would be 60 / 4000 below the horizon, 0.86°, and that is still a line
of 9 pixels. At the height of the camera it is on the horizon, from wherever you look. So
the strips rise by as much as you stand above the water, over nearly four kilometres. Under
the haze nobody sees that.

This is also why **Patches each side** begins at 1. At the start you are right above the
corner of a patch. With no other patches around it, this corner would be an outermost point.
Its direction from the camera would be (0, 0), and `normalize` of that is not a number.

**The transfer.** No. The strips are a slope of water that rises to the height of your eye,
and everything at sea level behind the last patch is hidden by it. For a boat that sails far
out you need more patches, or real water up to the horizon: a sheet whose squares become
larger ring by ring, as [Chapter 36](36-Terrain-To-The-Horizon.md) makes one for land.

</details>

### Checkpoint 18: a sea without an edge

Build and start, with "Sun sky" as before.

- No brown band, from 12 m, from 60 m, and from high above.
- Set the sky to "Off". The sea has to look as it did on page 2.

The sky is there, but something does not fit: the water does not know it. It mirrors Chapter
29's pale blue, and far away it fades into that as well. Above it stands another color. The
clouds are nowhere in the water.

## 10. What the water reflects

### The sky, and the haze

The sky is a cube of colors, and the water can look into it with the direction in which it
mirrors. **Work it out** before you write it:

1. A steep wave close to you may mirror a direction that points *down*. What does the cube
   hold there? And what would you really see there, on an open sea?
2. When the sky is "Off", nobody fills the cube. What is in it then? How does the shader know?
3. Far water has faded into one fixed color until now. Which color should it be, so that
   there is no line at the horizon, wherever you look?

<details>
<summary>Check your answers</summary>

1. The brown ground. On the sea there would be more water, about as bright as the horizon.
   So a direction that points down is lifted up to the horizon.
2. Whatever was in it last, or nothing that has a meaning. The shader needs a flag, and
   without it takes the two shades of blue as before.
3. The one that the sky has at the horizon, *just there*: what the cube says for the
   direction from your eye to the water, lifted to the horizon.

</details>

In C++ the cube is binding 9 of the surface's set, with the sky's own sampler. In
`CreateSurface` the number of bindings becomes `3 * SEA_CASCADE_COUNT + 1`, and below the
loop goes:

```cpp
    infos[3 * SEA_CASCADE_COUNT]     = { m_sky.CubeSampler(), m_sky.CubeView(), readOnly };
```

The flag needs a number in `SeaTypes.h`, a member that remembers what this frame's setting
was, a line before `m_sky.Update`, and its place in `PackSurface`:

```c
#define SEA_FLAG_SKY        2u     /* section 9: the engine's sky is on, and its cube can be sampled */
```

```cpp
    bool                  m_skyOn         = false;  // section 9: this frame's sky setting is not Off
```

```cpp
    m_skyOn    = frame.sky.mode != SkyMode::Off;
```

```cpp
        .flags         = (m_foamHistory ? 0u : SEA_FLAG_FOAM_RESET) | (m_skyOn ? SEA_FLAG_SKY : 0u),
```

(The *layout* of the cube is right from `Initialize` on, also with the sky off. Validation
looks at the layout of every image that a shader could read, whether it does or not.)

**Write `skyReflection`** in the fragment shader, below `skyGradient`, and use it twice: for
what the water mirrors, and for the haze.

```glsl
layout(set = 1, binding = 9) uniform samplerCube skyCube;     // section 9: Chapter 23's sky, without its sun
```

```glsl
vec3 skyReflection(vec3 direction);   // what the water sees when it looks that way
```

<details>
<summary><code>skyReflection</code>, and the two places</summary>

```glsl
vec3 skyReflection(vec3 direction)
{
    direction = normalize(vec3(direction.x, max(direction.y, 0.0), direction.z));
    vec3 sky  = skyGradient(direction);
    if ((sea.flags & SEA_FLAG_SKY) != 0u)
    {
        sky = texture(skyCube, direction).rgb;
    }
    return sky;
}
```

```glsl
    vec3  mirror    = skyReflection(reflected) + sun * lobe;
```

```glsl
    // 3. Haze: far water fades into what the sky shows at the horizon straight ahead.
    float range   = length(frame.cameraPosition.xyz - worldPosition);
    vec3  horizon = skyReflection(-toEye);
    color = mix(color, horizon, 1.0 - exp(-range / sea.hazeDistance));
```

</details>

### Checkpoint 19: the sky in the water

Build and start, with "Sun sky".

- The water is blue where the sky is, and pale towards the horizon. There is no line any
  more where the sea ends.
- Drag **Sun elevation** down to 5°. Sky and water turn orange together.
- "Off": as before.
- **Mode** "Environment" without **Clouds**, and a sea without waves: **Wind speed** 1,
  **Swell** off, **Suppression** 1. Straight ahead half of a disc stands on the horizon,
  that of −Z (Chapter 23, section 5). **Predict** what you see below it.

<details>
<summary>Check your answer</summary>

Its other half. The water mirrors the upper half and turns it upside down, so that both
together are a whole disc again. If they do not fit together, the direction for the cube is
wrong. (The light spot in the lower half is the panel's sun. The water still adds it.)

</details>

Take the sun again, with clouds, and set the sea back: wind 12, swell on, suppression 0.02.

But the sun's path is hardly there. It has been dull since checkpoint 7.

### The sun, counted once

The cube holds the sky **without the sun's disk** (Chapter 23, section 6). That is on
purpose. The sun is so small and so bright that a cube would lose it between its texels. So
the water adds it by itself, as in Chapter 29: `sun * pow(cos, 800)`, a small round light
around the direction in which it mirrors. If the cube had a sun as well, it would be there
twice.

What was wrong is its strength. Chapter 29 had a slider for it, and there it was 20, by eye.
Now it stands beside a sky that is measured in the same units, so it has to be right.

Think of a perfect mirror first. It sends all the light of the sun into one direction. A
pixel of the sea holds thousands of small mirrors, each tilted a little differently. They
send the *same* light, but spread over many directions. The function cos^*p* says how it is
spread. But it must not make more light than there is, or less.

<a id="ch30-count-reflected-light-once"></a>

### Attempt CH30-count-reflected-light-once: as much light as there is

The line `float lobe = …` lacks a factor. Find it, and write it with `GLINT_POWER` and `PI`.

- Over all directions of the half sphere above the water cos^*p* adds up to 2π / (*p* + 1).
  Test that first: for *p* = 0 the function is 1 everywhere. What has to come out? And for
  *p* = 1? That number stands in Chapter 15, under Lambert's reflection.
- What does it add up to for *p* = 800?
- What *should* it add up to? You had the same question in section 6, with the waves of the wind.

**Acceptance:** Checkpoint 20. How many times brighter than now is the middle of the
glitter? Work it out before you look.

**Transfer:** take a power of 100 in place of 800, with the same formula. What happens to
the brightest point? And to the width of the path?

<details>
<summary>Hint 1: which way round</summary>

The total is far below 1. If you *divide* by it, the light becomes stronger.

</details>

<details>
<summary>Hint 2: the factor</summary>

(*p* + 1) / 2π.

</details>

<details>
<summary>Hint 3: how wide is it?</summary>

cos^*p* has fallen to a half where the angle is about √(1.4 / *p*), in radians.

</details>

<details>
<summary>Worked solution: the lobe</summary>

```glsl
    // 1. Reflection, with Schlick's Fresnel (Chapter 29 section 10): the sky, and the sun's glint. The
    //    glint is Chapter 29's lobe, scaled by (p + 1) / 2 pi so that it adds up to the sun's irradiance
    //    (Chapter 15 section 9's idea, for a different lobe). The cube holds no sun, so it is counted once.
    vec3  reflected = reflect(-toEye, normal);
    float facing    = clamp(dot(normal, toEye), 0.0, 1.0);
    float fresnel   = 0.02 + 0.98 * pow(1.0 - facing, 5.0);
    float lobe      = (GLINT_POWER + 1.0) / (2.0 * PI) * pow(max(dot(reflected, toSun), 0.0), GLINT_POWER);
    vec3  mirror    = skyReflection(reflected) + sun * lobe;
```

For *p* = 0 the sum is 2π, the whole half sphere, and for *p* = 1 it is π. For 800 it is 2π
/ 801 = 0.0078. It should be 1, so you divide by it. The factor is 801 / 2π = **127**.

**The transfer.** 101 / 2π = 16, so the brightest point is 8 times darker. And it is √8 =
2.8 times as wide, for the light has to go somewhere: 2.4° from the middle before, 6.7° now.
A rougher sea has a wide, dull path, and a calm one a narrow, glaring one.

</details>

### Checkpoint 20: a path of light

Build and start, with "Sun sky".

- A glittering path leads towards the sun, far brighter than anything else in the picture.
  In its middle it is white: the number there is far above 1, and it is cut off.
- The sea without waves again (wind 1, swell off, suppression 1): one round, white spot in
  the flat water, as far below the horizon as the sun is above it. *One*, not two.
- **Sun strength** at 0.2: sky, water and glitter get darker together, for all three have
  the same sun.

Set everything back. Now turn **Sun azimuth**, until a thick cloud stands before the sun.
**What is wrong?**

### The clouds, over both

The path glitters as if there were no cloud. And the cloud itself is not in the water.

Chapter 28 has the clouds in a cube of their own, as seen from the camera. Each texel holds
the light that comes from the cloud, and in alpha how much of what is *behind* it the cloud
hides. The light is already multiplied by that (Chapter 21, section 5).

**Work it out:** a cloud has (0.60, 0.60, 0.65) with an alpha of 0.8, and the sky behind it
is (0.30, 0.45, 0.80). What do you see?

<details>
<summary>Check your answer</summary>

A fifth of the sky, and all of the cloud's light: 0.2 · (0.30, 0.45, 0.80) + (0.60, 0.60,
0.65) = (0.66, 0.69, 0.81).

</details>

The C++ side goes like that of the sky's cube: the bindings are `3 * SEA_CASCADE_COUNT + 2`,
a second line below the loop, a flag, a member, and its line in `Record`:

```cpp
    infos[3 * SEA_CASCADE_COUNT + 1] = { m_sky.CubeSampler(), m_sky.CloudCubeView(), readOnly };   // section 10
```

```c
#define SEA_FLAG_CLOUDS     4u     /* section 10: and its clouds are on, so their cube is worth reading */
```

```cpp
    bool                  m_cloudsOn      = false;  // section 10: and it has clouds
```

```cpp
    m_cloudsOn = m_skyOn && frame.sky.clouds.enabled;
```

```cpp
        .flags         = (m_foamHistory ? 0u : SEA_FLAG_FOAM_RESET) | (m_skyOn ? SEA_FLAG_SKY : 0u)
                       | (m_cloudsOn ? SEA_FLAG_CLOUDS : 0u),
```

(The clouds have a flag of their own, because their cube keeps its last picture when you
switch them off. Without the flag the water would mirror clouds that are no longer there.)

<a id="ch30-clouds-in-the-water"></a>

### Attempt CH30-clouds-in-the-water: two places

```glsl
layout(set = 1, binding = 10) uniform samplerCube cloudCube;  // section 10: Chapter 28's clouds, premultiplied
```

A cloud changes two things in `SeaSurface.frag.glsl`, and both only if `SEA_FLAG_CLOUDS` is set:

- what the water sees when it looks up,
- and how much of the sun there is to mirror.

**Acceptance:** Checkpoint 21.

**Transfer:** you read the cloud in front of the sun once, in the direction of the sun, and
use it for the whole sea. But a real cloud throws its shadow on *some* of the water, and the
rest glitters. What would the shader have to know to do that?

<details>
<summary>Hint 1: the first place</summary>

It is `skyReflection`. There the water looks up, for the mirror and for the haze.

</details>

<details>
<summary>Hint 2: the second place</summary>

The disk of the sun is hidden as much as the sky behind the cloud: 1 − alpha is left of it.
Multiply the lobe by that.

</details>

<details>
<summary>Hint 3: which direction</summary>

For the first place the direction of `skyReflection`, after it has been lifted. For the
second one `toSun`.

</details>

<details>
<summary>Worked solution: the two places</summary>

In `skyReflection`, before the `return`:

```glsl
    if ((sea.flags & SEA_FLAG_CLOUDS) != 0u)
    {
        // Premultiplied, as Chapter 28 draws them: their own light, and in alpha how much of the sky
        // behind they hide.
        vec4 clouds = texture(cloudCube, direction);
        sky = sky * (1.0 - clouds.a) + clouds.rgb;
    }
```

In `main`, after the line of the lobe:

```glsl
    if ((sea.flags & SEA_FLAG_CLOUDS) != 0u)
    {
        lobe *= 1.0 - texture(cloudCube, toSun).a;   // section 10: under a cloud, the glint goes dark
    }
```

The water's own color and the foam keep their light. Under a cloud they get less from the
sun, but more from all the rest of the sky, and this shader works out neither.

**The transfer.** The cube shows the clouds as *you* see them, from the place of the camera.
For the water 300 m away the sun stands behind another piece of cloud. So for each point of
the water the shader would have to follow the ray to the sun up to the clouds, and look
there how thick they are. The clouds would need a second picture for that, seen from the
sun: a shadow map of the clouds. ([Chapter 62](BetterCloudsTheirShade.md#6-how-much-sun-gets-through) makes one, and from
Chapter 31 on this water can ask it.)

</details>

### Checkpoint 21: under the clouds

Build and start, with "Sun sky".

- Clouds in the water. Below a grey bank the water is grey, and far away it fades into what
  stands at the horizon, cloud or blue.
- Turn **Sun azimuth**, until a cloud covers the sun. The path goes out. Take the tick away
  from **Clouds** in the section "Sky", and it is back at once.
- **Mode** "Off": no sky, no clouds, and the sea of page 2.

Have you typed [Chapter 62](62-Better-Clouds.md)? Then its [section 9](BetterCloudsTheirShade.md#9-when-you-reach-the-sea-and-if-you-have-the-fog) has a few lines for this water. Without
them it still names the old cube after a tick at **Fine cube**.

## 11. The frame, in order

`Record` is complete, and [Appendix A](#appendix-a--record-whole) prints it whole. Its steps, with those of
`RecordWaves`, are the chapter once more: the ways back (1), the starting waves, if somebody
has changed something (2), the waves of this moment (3), the FFT (4), the maps (5), the foam
(6), the preview (7), the hand-overs (8), the sky (9), and the water with the sky behind it
(10).

![One frame of the rougher sea: settings feed the spectrum pass, which makes each cascade's h0, its band only, when a setting changes; animate, FFT and assemble are Chapter 29's passes, unchanged, run three times. New are the foam pass, which keeps the larger of the Jacobian's new foam and what is left of last frame's, and the surface, which adds up every cascade's displacement and slopes and combines its foam.](images/one-frame-of-the-rougher-sea.svg)

(One word in the last box is not quite right. Displacements and slopes are added up. Of the
foam it is the *clear* parts that are multiplied.)

Two things are left that can go wrong, and both sit in the panel.

### What if the numbers do not fit together?

If you drag a slider, it stays inside its own ends. But nobody looks at two of them
together. **Work it out,** then try it: set cascade 2 to 50 m, so that it is larger than
cascade 1.

1. From where to where does each cascade go now? The panel says it, or your `Band`.
2. What is missing from the sea? And what is in it twice?

<details>
<summary>Check your answers</summary>

1. Cascade 0 goes from 250 m to 6.17 m, as before. Cascade 1 would begin at 6.17 m and end
   at 50 / 6 = 8.33 m. That is no band at all. Cascade 2 begins at 8.33 m.
2. Cascade 1 is empty. The waves from 6.17 to 8.33 m are in cascade 0 *and* in cascade 2.
   And everything shorter than 0.39 m is gone, for that is all that a patch of 50 m can
   hold.

</details>

And a number that you *type* is not held back by every slider. Set cascade 2 to 7 m again.
Then hold Ctrl, click on **Swell height**, and type `1e30`. **What happens to the water, and
why?** Type 1.5 again afterwards.

<details>
<summary>What you see</summary>

The water is gone. (1e30 / 4)² is 6e58, and the largest `float` is 3e38. So α is infinite,
infinite times 0 is not a number, and after the FFT nothing in the sea is one. With 1.5 a
new spectrum is made, the foam is thrown away, and all is well again.

`AlwaysClamp` on this slider would help here. But the next number that nobody has thought of
may come from a file, and not from a slider.

</details>

So all numbers that make the waves are checked in one place, before they become the sea's.

**The idea:** the panels no longer edit the settings of the sea, but a **copy**. If the copy
is good, it becomes the settings. If not, it is thrown away, and a line goes into the log,
in every frame in which you hold on to it. The waves never see a bad number, not even for
one frame.

The check is long and simple. Read it once. It asks for three kinds of things: whole numbers
that somebody uses as an index, numbers that somebody divides by or takes the root of, and
products that may be too large although every factor is fine:

<details>
<summary>The check (<code>SeaDemo.cpp</code>, include <code>Log.h</code> and <code>&lt;limits&gt;</code>)</summary>

Below the constants at the top of the namespace:

```cpp
static InitializationResult validateSettingsInputs(const SeaSettings& settings, uint32_t fftSize)
{
    if (settings.tileRadius < 1 || settings.tileRadius > 4)
    { return InitializationResult::failure("Sea tile radius must be in [1,4]."); }
    if (settings.solo < -1 || settings.solo >= static_cast<int>(SEA_CASCADE_COUNT))
    { return InitializationResult::failure("Sea solo cascade must be in [-1,2]."); }
    if (settings.previewCascade < 0 || settings.previewCascade >= static_cast<int>(SEA_CASCADE_COUNT))
    { return InitializationResult::failure("Sea preview cascade must be in [0,2]."); }
    if (settings.view < static_cast<int>(OCEAN_VIEW_SPECTRUM) ||
        settings.view > static_cast<int>(OCEAN_VIEW_JACOBIAN))
    { return InitializationResult::failure("Sea preview view must be in [2,5]."); }
    if (settings.model != static_cast<int>(SEA_SPECTRUM_PHILLIPS) &&
        settings.model != static_cast<int>(SEA_SPECTRUM_JONSWAP))
    { return InitializationResult::failure("Sea spectrum model must be Phillips or JONSWAP."); }

    const auto positive = [](float value) { return std::isfinite(value) && value > 0.0f; };
    const auto nonnegative = [](float value) { return std::isfinite(value) && value >= 0.0f; };
    if (!positive(settings.swellWavelength))
    { return InitializationResult::failure("Sea swell wavelength must be finite and positive."); }
    if (!std::isfinite(settings.foamFade) || settings.foamFade < std::numeric_limits<float>::min())
    { return InitializationResult::failure("Sea foam fade must be finite and at least the smallest normal float."); }
    if (!nonnegative(settings.timeScale))
    { return InitializationResult::failure("Sea time scale must be finite and nonnegative."); }
    if (!nonnegative(settings.energyScale) || !nonnegative(settings.phillipsAmplitude) ||
        !nonnegative(settings.suppression) || !nonnegative(settings.swellHeight))
    { return InitializationResult::failure("Sea energy, amplitude, suppression and swell height must be finite and nonnegative."); }
    if (!nonnegative(settings.windSpeed) || !positive(settings.fetch) ||
        !positive(settings.peakEnhancement) || !positive(settings.spread) || !positive(settings.swellSpread) ||
        !std::isfinite(settings.windAzimuth) || !std::isfinite(settings.swellAzimuth))
    { return InitializationResult::failure("Sea wind and spectrum shape inputs are outside their finite physical domains."); }
    for (float size : settings.patchSizes)
    {
        if (!positive(size))
        { return InitializationResult::failure("Sea cascade patch sizes must be finite and positive."); }
        const float dk = 2.0f * PI / size;
        const float cellArea = dk * dk;
        const float bandEdge = BAND_WAVES * 2.0f * PI / size;
        const float largestCoordinate = 2.0f * PI * (float(fftSize) / 2.0f) / size;
        const float largestSquaredLength = 2.0f * largestCoordinate * largestCoordinate;
        if (!std::isfinite(bandEdge) || !std::isfinite(largestSquaredLength) ||
            !std::isfinite(cellArea) || cellArea < std::numeric_limits<float>::min())
        { return InitializationResult::failure("Sea cascade wave numbers and cell areas exceed the finite normal float domain."); }
    }
    if (!(settings.patchSizes[0] > settings.patchSizes[1] && settings.patchSizes[1] > settings.patchSizes[2]))
    { return InitializationResult::failure("Sea cascade patch sizes must be ordered largest first."); }
    return InitializationResult::success();
}
```

Below `spectrumConstants`. The first function looks at what has been worked out, and the
second one puts everything together:

```cpp
static InitializationResult validateSpectrumConstants(const SeaSettings& settings, const SpectrumConstants& constants)
{
    const auto positive = [](float value) { return std::isfinite(value) && value > 0.0f; };
    if (!positive(constants.alpha) || !positive(constants.peakOmega) || !positive(constants.windNormalization) ||
        !std::isfinite(constants.significantHeight) || constants.significantHeight < 0.0f ||
        !positive(constants.swellOmega) || !positive(constants.swellNormalization) ||
        !std::isfinite(constants.swellAlpha) || constants.swellAlpha < 0.0f ||
        (settings.swellHeight > 0.0f && constants.swellAlpha == 0.0f))
    { return InitializationResult::failure("Sea spectrum constants are outside the finite representable domain."); }
    if (!std::isfinite(settings.energyScale * constants.alpha) ||
        !std::isfinite(settings.energyScale * settings.phillipsAmplitude))
    { return InitializationResult::failure("Sea scaled spectrum amplitudes exceed the finite float domain."); }
    return InitializationResult::success();
}


static InitializationResult checkedSpectrumConstants(const SeaSettings& settings, uint32_t fftSize, SpectrumConstants& constants)
{
    if (auto result = validateSettingsInputs(settings, fftSize); !result) { return result; }
    const SpectrumConstants candidate = spectrumConstants(settings);
    if (auto result = validateSpectrumConstants(settings, candidate); !result) { return result; }
    constants = candidate;
    return InitializationResult::success();
}
```

The smallest foam fade is not 0 but the smallest "normal" `float`, because a graphics card
may take anything smaller for 0. Then 0 / 0 would be in the exponent.

Not everything is asked here. The choppiness, the haze and the foam's threshold are held by
their sliders. The colors and the sun can only spoil the picture, and only as long as they
are wrong.

</details>

**Write `Update` anew.** `checkedSpectrumConstants` gives you both, a verdict and the new constants.

- What must happen with `spectrumChanged`, if the copy is thrown away?
- The clock goes on, whether the copy is good or not.

<details>
<summary><code>Update</code></summary>

```cpp
void SeaDemo::Update(const FrameInput& input)
{
    for (const window::Event& event : input.events)
    {
        m_controls.HandleEvent(event);
    }
    m_controls.Update(input.deltaSeconds, m_cameraTransform);
    scene::drawCameraPanel(m_camera, m_controls, m_cameraTransform);

    if (auto result = validateSettingsInputs(m_settings, FFT_SIZE); !result)
    { Log::error(result.message()); return; }
    SeaSettings candidate = m_settings;
    drawPreviewPanel(candidate, reinterpret_cast<ImTextureID>(m_previewTexture));
    const bool spectrumChanged = drawSeaPanel(candidate, m_constants, m_timings, m_timestamps.Available());
    SpectrumConstants constants;
    if (auto result = checkedSpectrumConstants(candidate, FFT_SIZE, constants); result)
    {
        m_settings = candidate;
        m_constants = constants;
        m_spectrumDirty |= spectrumChanged;
    }
    else { Log::error(result.message()); }

    m_deltaTime = input.deltaSeconds * m_settings.timeScale;
    m_time += m_deltaTime;
}
```

If the copy is thrown away, nothing has changed, and no new spectrum is needed.

(The first question, right behind the camera, is about the settings that the sea already
has. They can only be bad if something other than the panel has set them. Then everything
stands still, the clock as well, and the log says why.)

</details>

`Setup` and `Record` ask as well. `Setup` does it before it creates anything, right after
its first line. In `Record` the two lines take the place of the old question about the
patches:

```cpp
    if (auto result = checkedSpectrumConstants(m_settings, FFT_SIZE, m_constants); !result) { return result; }
```

```cpp
    if (auto result = validateSettingsInputs(m_settings, FFT_SIZE); !result) { return result; }
    if (auto result = validateSpectrumConstants(m_settings, m_constants); !result) { return result; }
```

<a id="sea-sky-checkpoint"></a>

### Checkpoint 22: the whole sea

Build, start with `--demo Sea`, and set the sky to "Sun sky".

1. Drag cascade 2 beyond cascade 1. The slider stops short of cascade 1, and the log says
   "Sea cascade patch sizes must be ordered largest first."
2. Type `1e30` as the swell's height. It jumps back, and the sea does not even notice.
3. Everything else still works. Go through the chapter once: the bands, the model, the
   fetch, the swell, the foam, the clouds.

This is the finished demo, from the place where the camera starts, with "Sun sky", clouds
and 4x MSAA. The picture was made after Chapter 32, so there is a rock in it, with its
spray, and a boat. Your sea has neither. Look at the water: ripples on the waves, the
path of light under a thin cloud, and no line where the sea ends:

![The Sea demo under Sun sky with Chapter 28's clouds, seen from its starting camera 12 m above the water. The low sun glows through a thin cloud above a path of glittering reflections that runs toward the viewer; the swell carries finer ripples and darker troughs, and the far water fades into a pale band at the horizon with no seam. In the middle distance stands Chapter 31's rock, dark and wet, with spray at its foot, and to the right Chapter 32's boat rides over a wave.](images/30-sea-sun-sky.jpg)

---

## When it does not work

| What you see | Where to look |
| --- | --- |
| From above, the same pattern again and again, although there are three cascades | Two cascades hold the same waves: `Band` (section 2). Each ring in the preview must have a hole |
| The same dots in all three spectra | The dice do not count on: `cascade * N * N` (section 3) |
| One cascade far too strong or too weak | Δ*k* with another cascade's patch size (section 3) |
| Smooth water, although all three cascades move it | The slopes of only one cascade (section 4), or normals that were added |
| "JONSWAP", and no waves at all | α or ω<sub>p</sub> is 0: is `m_constants` ever worked out? (section 5) |
| The sea is √2 times higher than the panel says, with every seed | The half in `seaDensity` (section 5) |
| No water at all, only sky | A number that is none. `spreading` without its `max` (section 6), or a setting that nobody checks (section 11) |
| No swell to be seen | The wind hides it: set it to 5 m/s. Or it is bad luck: try another seed (section 7) |
| Foam that comes and goes with the crests | The map does not remember. The reset flag is always set, or the way back says `UNDEFINED` (section 8) |
| Foam that never goes away | `+` in place of `max`, or no factor for the fading (section 8) |
| A grey veil over everything, as soon as "Energy x" goes up | The panel's threshold in place of `FoamThreshold()` (section 8) |
| Rubbish in the foam after a change of the wind | The reset flag is not set (section 8) |
| Validation: "expects layout SHADER_READ_ONLY_OPTIMAL" | A map that stands in the surface's set was not handed over (step 8) |
| Validation: an image view or a sampler is `VK_NULL_HANDLE` | The sky was made after the surface (section 9) |
| A brown band under the horizon | The skirt (section 9) |
| A line where water and sky meet | The haze fades into a fixed color (section 10) |
| Two suns in calm water | One of them comes out of the cube, and it must not have one (Chapter 23, section 6) |

## Exit check

Start with `--demo Sea` in the way [that every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses), with the look into
the shaders switched on (Chapter 20, section 5).

- [ ] The three lines under the patches say 250.0 m to 6.17 m, 6.2 m to 1.17 m, and 1.2 m
      and shorter. Every ring in the preview has its hole.
- [ ] "Energy x" 1 gives "Hs 2.51 m", and 2 gives 3.55 m, both with 68 m and 6.6 s. A fetch
      of 10 km gives 15 m, 3.1 s and 0.99 m, and 300 km 126 m, 9.0 s and 5.80 m.
- [ ] Another demo and back: the settings and the camera are as you left them, and the foam
      begins anew.
- [ ] All three modes of the sky, with and without clouds. No band and no line at the horizon.

Then break three barriers, one after the other. Each time validation has to speak. If it
stays silent, it does not look where you think:

- [ ] **The displacement's hand-over.** In step 8 hand the displacement maps to
      `FRAGMENT_SHADER` in place of `VERTEX_SHADER`. In the first frame comes
      `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDraw`.
- [ ] **The foam's way back.** In step 1 write `NONE` in place of `FRAGMENT_SHADER` as the
      foam's first stage. From the second frame on comes `SYNC-HAZARD-WRITE-AFTER-READ` at
      `vkQueueSubmit2`: the change of the layout may begin while the last frame still draws.
- [ ] **The foam's hand-over.** In step 8 hand the foam to `COMPUTE_SHADER`:
      `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDraw`, for binding 6.

(The first one falls silent when you have built Chapters 31 and 32. They read the same maps
between step 8 and the water, with barriers of their own.)

## Where to go from here

- **Slopes that do not flicker.** Far away one pixel covers many texels of the 7 m patch,
  and their slopes flicker. A picture that stands still has mipmaps for that (Chapter 15,
  section 5). These maps are new in every frame, so their mipmaps would have to be, too. Or
  the shader makes the highlight wider where it can no longer see the waves.
- **More points close to you.** The points of the sheet are 2 m apart, everywhere. With 256
  squares on a side they are 1 m apart. (That takes a number of the sea's own, because
  `OCEAN_GRID_CELLS` belongs to Chapter 29's ocean, too.) A calm sea hardly gains by that,
  but the crests of a rough one get sharper. It costs four times as many vertices. Rings
  around the camera, each with squares twice as large as the one inside it, put the points
  where you see them ([Chapter 36](36-Terrain-To-The-Horizon.md) does that for land).
- **Better foam.** Here it is a flat color. A picture of bubbles, moved with the waves and
  cut off by the amount of foam, looks like foam. And a single map around the camera, in
  place of three that repeat, would not have the same streaks every 37 m.
- **A shore.** JONSWAP is for deep water. Near a coast the waves become slower and steeper,
  and they turn towards the beach. [Chapter 43](43-Waves-To-The-Shore.md) begins with that.

Chapter 31 puts a rock into this sea, with spray from Chapter 21's particles, and Chapter 32 a boat.

## Sources

Where the ideas of all chapters come from: [Concept sources](ConceptSources.md#compute-vegetation-and-water).

- K. Hasselmann et al., [the original JONSWAP report, 1973](https://airsea.ucsd.edu/wp-content/uploads/sites/10/2019/10/Jonswap-Hasselmann1973.pdf), section 2.4, equations 2.4.1
  to 2.4.5: the curve, over the frequency in hertz, and how it follows from wind and fetch.
  The two floors are not from there.
- W. J. Pierson and L. Moskowitz, "A proposed spectral form for fully developed wind seas",
  *Journal of Geophysical Research* 69 (1964): a sea that has all that its wind can give. It
  is the curve without its fourth part.
- H. Mitsuyasu et al., "Observations of the directional spectrum of ocean waves using a
  cloverleaf buoy", *Journal of Physical Oceanography* 5 (1975), and D. E. Hasselmann et al.
  (1980): how waves spread over directions, and how *s* changes with the frequency.
- C. J. Horvath, "Empirical directional wave spectra for computer graphics", DigiPro 2015,
  with [the author's code](https://github.com/blackencino/EncinoWaves/blob/master/src/EncinoWaves/Spectra.h): these and other spectra, for pictures.
- [SWAN's manual, on `umin` and `cfpm`](https://swanmodel.sourceforge.io/online_doc/swanuse/node28.html): where in the air the wind is measured, and the
  number that belongs to it.
- Jerry Tessendorf, "Simulating Ocean Water" (1999–2004): everything that Chapter 29 took from it.
- Patches of different sizes with bands that do not overlap are common in games. Six waves
  for each patch follows Ivan Pensionerov's open FFT ocean (2020).
- [The Vulkan specification, on floating-point formats](https://docs.vulkan.org/spec/latest/chapters/fundamentals.html): how a number may be rounded when
  it is stored in 16 bits.

## Appendix A — `Record`, whole

As it stands at the end, with `RecordWaves`, which it calls.

<details>
<summary><code>Record</code></summary>

```cpp
InitializationResult SeaDemo::Record(const RecordContext& frame)
{
    if (auto result = validateSettingsInputs(m_settings, FFT_SIZE); !result) { return result; }
    if (auto result = validateSpectrumConstants(m_settings, m_constants); !result) { return result; }

    const VkCommandBuffer commandBuffer = frame.commandBuffer;

    // Section 4: what this slot measured last time, then this frame's first timestamp.
    if (m_timestamps.Read(frame.frameIndex))
    {
        m_timings = SeaTimings{
            .waves   = m_timestamps.Milliseconds(0, 1),
            .fft     = m_timestamps.Milliseconds(1, 2),
            .maps    = m_timestamps.Milliseconds(2, 3),
            .surface = m_timestamps.Milliseconds(3, 4),
        };
    }
    m_timestamps.Reset(commandBuffer, frame.frameIndex);
    m_timestamps.Write(commandBuffer, frame.frameIndex, 0);

    // 1. Return trips, as in Chapter 29, for every cascade.
    //    The foam is the exception (section 8): its contents must survive, so its old
    //    layout is the one it is really in, unless nothing in it is worth keeping yet.
    computeToComputeBarrier(commandBuffer);
    const VkImageLayout foamLayout = m_foamHistory ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
                                                   : VK_IMAGE_LAYOUT_UNDEFINED;
    for (const Cascade& cascade : m_cascades)
    {
        transitionImage(commandBuffer, cascade.displacement.image,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
        transitionImage(commandBuffer, cascade.normals.image,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
        // Section 8: the foam, back to the foam pass, which reads it and writes it.
        transitionImage(commandBuffer, cascade.foam.image,
                        foamLayout, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                        VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    }
    transitionImage(commandBuffer, m_preview.image,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // 2-7. Every cascade's waves, maps, and foam, and the preview.
    RecordWaves(commandBuffer, frame.frameIndex);

    // 8. Hand-overs, as in Chapter 29, for every cascade.
    for (const Cascade& cascade : m_cascades)
    {
        transitionImage(commandBuffer, cascade.displacement.image,
                        VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        transitionImage(commandBuffer, cascade.normals.image,
                        VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        // Section 8: the foam, to the fragment shader.
        transitionImage(commandBuffer, cascade.foam.image,
                        VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }
    transitionImage(commandBuffer, m_preview.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    m_foamHistory = true;   // from now on the foam maps hold foam worth keeping

    // 9. Section 9: the engine's sky, baked again only if it changed (Chapter 23 section 7). After this
    //    its cube can be sampled by the surface's fragment shader.
    //    Section 10: Chapter 28's clouds come with it; they need the camera and the time.
    m_skyOn    = frame.sky.mode != SkyMode::Off;
    m_cloudsOn = m_skyOn && frame.sky.clouds.enabled;
    m_sky.Update(commandBuffer, frame.frameIndex, frame.sky,
                 { .sunDirection   = sunTravelDirection(m_settings.sunElevation, m_settings.sunAzimuth),
                   .sunIrradiance  = sunIrradiance(m_settings),
                   .cameraPosition = m_cameraTransform.translation,
                   .time           = m_time });
    m_timestamps.Write(commandBuffer, frame.frameIndex, 3);

    // 10. The sea, then the scene target goes back to the engine.
    if (auto result = RecordSurface(commandBuffer, frame, PackSurface()); !result) { return result; }
    m_timestamps.Write(commandBuffer, frame.frameIndex, 4);
    handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

</details>

<details>
<summary><code>RecordWaves</code></summary>

```cpp
void SeaDemo::RecordWaves(VkCommandBuffer commandBuffer, uint32_t frameIndex)
{
    const uint32_t groups = groupCount(FFT_SIZE, OCEAN_GROUP_SIZE);

    // Binds cascade c's set and pushes its constants for the next dispatch.
    const auto bindCascade = [&](uint32_t c, const void* constants, uint32_t size) {
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_cascadeLayout,
                                0, 1, &m_cascades[c].set, 0, nullptr);
        vkCmdPushConstants(commandBuffer, m_cascadeLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, size, constants);
    };

    // 2. The starting waves, after a spectrum setting changed: each cascade its band.
    if (m_spectrumDirty)
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_spectrumPipeline);
        for (uint32_t c = 0; c < SEA_CASCADE_COUNT; ++c)
        {
            const SeaSpectrumParameters spectrum = PackSpectrum(c);
            bindCascade(c, &spectrum, sizeof(spectrum));
            vkCmdDispatch(commandBuffer, groups, groups, 1);
        }
        computeToComputeBarrier(commandBuffer);
        m_spectrumDirty = false;
        m_foamHistory   = false;   // section 8: the old foam belongs to another sea
    }

    // 3. This moment's waves: Chapter 29's animate pass, once per cascade.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_animatePipeline);
    for (uint32_t c = 0; c < SEA_CASCADE_COUNT; ++c)
    {
        const ocean::OceanParameters parameters = PackCascade(c);
        bindCascade(c, &parameters, sizeof(parameters));
        vkCmdDispatch(commandBuffer, groups, groups, 1);
    }
    computeToComputeBarrier(commandBuffer);
    m_timestamps.Write(commandBuffer, frameIndex, 1);

    // 4. Chapter 29's FFT, for every cascade.
    RecordFft(commandBuffer);
    m_timestamps.Write(commandBuffer, frameIndex, 2);

    // 5. Chapter 29's maps, once per cascade.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_assemblePipeline);
    for (uint32_t c = 0; c < SEA_CASCADE_COUNT; ++c)
    {
        const ocean::OceanParameters parameters = PackCascade(c);
        bindCascade(c, &parameters, sizeof(parameters));
        vkCmdDispatch(commandBuffer, groups, groups, 1);
    }
    computeToComputeBarrier(commandBuffer);

    // 6. Section 8: each cascade's foam, from its Jacobian and its own last frame.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_foamPipeline);
    const SeaParameters sea = PackSurface();
    for (uint32_t c = 0; c < SEA_CASCADE_COUNT; ++c)
    {
        bindCascade(c, &sea, sizeof(sea));
        vkCmdDispatch(commandBuffer, groups, groups, 1);
    }

    // 7. Chapter 29's preview, of the cascade the panel picked.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_previewPipeline);
    const uint32_t               shown   = static_cast<uint32_t>(m_settings.previewCascade);
    const ocean::OceanParameters preview = PackCascade(shown);
    bindCascade(shown, &preview, sizeof(preview));
    vkCmdDispatch(commandBuffer, groups, groups, 1);
}
```

</details>

## Appendix B — `SeaDemo.h` and `SeaTypes.h`, whole

To compare with yours. The order of the members in the class does not matter.

<details>
<summary><code>SeaDemo.h</code></summary>

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 30: a rougher sea - cascades of Chapter 29's ocean, a measured spectrum, lasting foam
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Sea/SeaDemo.h
#pragma once

#include "PillowFort/Demos/Demo.h"
#include "PillowFort/Scene/Camera.h"
#include "PillowFort/Scene/CameraControls.h"
#include "PillowFort/Scene/Transform.h"
#include "PillowFort/VulkanGraphics/GpuTimestamps.h"
#include "PillowFort/VulkanGraphics/SceneRenderer.h"
#include "PillowFort/VulkanGraphics/Sky.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"
#include "Ocean/OceanTypes.h"   // Chapter 29's FftParameters and OceanParameters, as they are
#include "Sea/SeaTypes.h"

#include <glm/glm.hpp>

#include <array>
#include <bit>
#include <cstdint>

namespace pf::demos::sea {

// What the panels edit. CPU state: it survives Teardown and Setup.
// Colors are sRGB, as the swatches show them; PackSurface converts them.
struct SeaSettings
{
    // The cascades (sections 2-4). Changing any of these rebuilds the spectra.
    std::array<float, SEA_CASCADE_COUNT> patchSizes{ 250.0f, 37.0f, 7.0f };   // metres, largest first
    int solo = -1;                          // -1: every cascade, each its own band; c: cascade c alone, every wave it holds

    // The spectrum (sections 5-7). Changing any of these rebuilds the spectra too.
    int   model             = static_cast<int>(SEA_SPECTRUM_JONSWAP);
    float energyScale       = 2.0f;         // section 5: the wind sea's energy over the measured fit's
    float windSpeed         = 12.0f;        // m/s
    float windAzimuth       = 0.0f;         // degrees the wind blows toward, turning from -Z toward +X
    float fetch             = 100.0f;       // km of open water the wind has blown across
    float peakEnhancement   = 3.3f;         // JONSWAP's gamma
    float spread            = 4.0f;         // s: higher keeps the waves closer to the wind's direction
    float phillipsAmplitude = 0.002f;       // Chapter 29's A
    float suppression       = 0.02f;        // metres: waves shorter than this fade out
    bool  swell             = true;
    float swellHeight       = 1.5f;         // metres, significant wave height
    float swellWavelength   = 200.0f;       // metres, at its peak
    float swellAzimuth      = 70.0f;        // degrees it travels toward
    float swellSpread       = 40.0f;        // s
    int   seed              = 1;

    // Per-frame controls without a spectrum rebuild (sections 4 and 8).
    float choppiness    = 1.0f;             // lambda, the same for every cascade
    float timeScale     = 1.0f;
    float foamThreshold = 0.75f;            // a cascade's Jacobian below this foams; at choppiness 1, Energy 1 (section 8)
    float foamFade      = 3.0f;             // seconds for old foam to fade to 37%
    glm::vec3 waterColor { 0.03f, 0.16f, 0.20f };   // sRGB
    glm::vec3 skyColor   { 0.70f, 0.80f, 0.90f };   // sRGB: Chapter 29's horizon, for when the sky is off
    float sunElevation  = 15.0f;            // degrees above the horizon
    float sunAzimuth    = 0.0f;             // degrees, turning from -Z toward +X
    float sunStrength   = 1.0f;             // section 10: times Chapter 11's sun, pi (0.90, 0.85, 0.80)
    float hazeDistance  = 900.0f;           // metres
    int   tileRadius    = 1;                // largest-cascade patches drawn on each side of the camera's

    // Chapter 29's preview, of one cascade at a time.
    int   previewCascade = 0;
    int   view           = static_cast<int>(OCEAN_VIEW_SPECTRUM);
    float previewGain    = 1.0f;
};

// The spectrum's numbers that are worked out on the CPU (sections 5-7): the shader
// needs some, and the panel shows the rest.
struct SpectrumConstants
{
    float alpha              = 0.0f;   // JONSWAP's scale, from the wind and the fetch
    float peakOmega          = 0.0f;   // rad/s, from the wind and the fetch
    float windNormalization  = 0.0f;   // makes the wind sea's spreading add up to 1
    float significantHeight  = 0.0f;   // metres: the wind sea's Hs, for the panel
    float swellAlpha         = 0.0f;   // chosen so the swell's Hs is the panel's height
    float swellOmega         = 0.0f;   // rad/s, from its wavelength
    float swellNormalization = 0.0f;
};

// Section 3. One cascade is Chapter 29's ocean: the same images and the same sets,
// plus a foam map that remembers (section 8).
struct Cascade
{
    vulkan_graphics::AllocatedImage                h0;             // rg32f
    std::array<vulkan_graphics::AllocatedImage, 2> spectrumA;      // rgba32f, the FFT's ping-pong
    std::array<vulkan_graphics::AllocatedImage, 2> spectrumB;      // rgba32f
    vulkan_graphics::AllocatedImage                displacement;   // rgba16f
    vulkan_graphics::AllocatedImage                normals;        // rgba16f: normal xyz, Jacobian w
    vulkan_graphics::AllocatedImage                foam;           // rgba16f, r used: section 8, kept from frame to frame
    std::array<VkDescriptorSet, 2>                 fftSets{};
    VkDescriptorSet                                set = VK_NULL_HANDLE;   // Chapter 29's ocean set, plus binding 6, the foam
};

// GPU milliseconds per stage of the frame (section 4).
struct SeaTimings
{
    double waves    = 0.0;   // the spectra, if rebuilt, and animate
    double fft      = 0.0;
    double maps     = 0.0;   // assemble, foam, the preview, and the hand-overs
    double surface  = 0.0;
};

class SeaDemo final : public Demo
{
public:
    SeaDemo();   // CPU only: where the camera starts

    const char*          Name() const override { return "Sea"; }
    InitializationResult Setup(const DemoContext& context) override;                    // sections 3, 4, 9
    InitializationResult Resize(const vulkan_graphics::SceneTargets& targets) override; // nothing sized to the window
    void                 Update(const FrameInput& input) override;                      // sections 2, 5, 11
    InitializationResult Record(const RecordContext& frame) override;                   // sections 3, 4, 8, 9
    void                 Teardown() override;                                           // sections 3, 4, 8, 9
    bool                 WantsCursorCaptured() const override { return m_controls.WantsCursorCaptured(); }
    void                 Deactivate() override { m_controls.ReleaseAll(); }

private:
    InitializationResult   CreateImages();                             // section 3
    InitializationResult   CreateDescriptors();                        // section 3
    InitializationResult   CreateComputePipelines();                   // section 3, grown in 8
    InitializationResult   CreateSurface();                            // section 4, grown in 8 and 10
    glm::vec2              Band(uint32_t cascade) const;               // section 2
    SeaSpectrumParameters  PackSpectrum(uint32_t cascade) const;       // section 3, grown in 5-7
    ocean::OceanParameters PackCascade(uint32_t cascade) const;        // section 3, its foam threshold from 8
    SeaParameters          PackSurface() const;                        // section 4, grown in 8 and 10
    float                  FoamThreshold() const;                      // section 8
    void RecordWaves(VkCommandBuffer commandBuffer, uint32_t frameIndex);   // section 3, grown in 8
    void RecordFft(VkCommandBuffer commandBuffer);                          // section 3
    InitializationResult RecordSurface(VkCommandBuffer commandBuffer, const RecordContext& frame,
                       const SeaParameters& parameters);                    // section 4

    // Chapter 29's N, for every cascade.
    static constexpr uint32_t FFT_SIZE   = 256;
    static constexpr uint32_t FFT_STAGES = std::countr_zero(FFT_SIZE);   // log2(N)
    static_assert(std::has_single_bit(FFT_SIZE), "The FFT needs a power of two.");

    DemoContext                    m_context;
    vulkan_graphics::SceneRenderer m_sceneRenderer;   // set 0, the camera

    // Section 3: three of Chapter 29's oceans, and one preview they share.
    std::array<Cascade, SEA_CASCADE_COUNT> m_cascades;
    vulkan_graphics::AllocatedImage        m_preview;                          // rgba8
    VkDescriptorSet                        m_previewTexture = VK_NULL_HANDLE;  // ImGui's name for m_preview

    // A pool for each layout's sets: every cascade's FFT sets in one, the cascades' own in the other.
    VkDescriptorSetLayout m_fftSetLayout     = VK_NULL_HANDLE;
    VkDescriptorSetLayout m_cascadeSetLayout = VK_NULL_HANDLE;
    VkDescriptorPool      m_fftPool          = VK_NULL_HANDLE;
    VkDescriptorPool      m_cascadePool      = VK_NULL_HANDLE;

    VkPipelineLayout m_fftLayout        = VK_NULL_HANDLE;
    VkPipelineLayout m_cascadeLayout    = VK_NULL_HANDLE;
    VkPipeline       m_fftPipeline      = VK_NULL_HANDLE;   // Chapter 29's
    VkPipeline       m_spectrumPipeline = VK_NULL_HANDLE;   // section 3
    VkPipeline       m_animatePipeline  = VK_NULL_HANDLE;   // Chapter 29's
    VkPipeline       m_assemblePipeline = VK_NULL_HANDLE;   // Chapter 29's
    VkPipeline       m_previewPipeline  = VK_NULL_HANDLE;   // Chapter 29's
    VkPipeline       m_foamPipeline     = VK_NULL_HANDLE;   // section 8

    // Section 4: the surface.
    VkSampler             m_sampler          = VK_NULL_HANDLE;
    VkDescriptorSetLayout m_surfaceSetLayout = VK_NULL_HANDLE;
    VkDescriptorPool      m_surfacePool      = VK_NULL_HANDLE;
    VkDescriptorSet       m_surfaceSet       = VK_NULL_HANDLE;
    VkPipelineLayout      m_surfaceLayout    = VK_NULL_HANDLE;
    VkPipeline            m_surfacePipeline  = VK_NULL_HANDLE;

    // Section 4: what each stage costs.
    vulkan_graphics::GpuTimestamps m_timestamps;

    // Section 9: the engine's sky, behind the sea and in it (Chapter 23).
    vulkan_graphics::Sky m_sky;

    // CPU state: survives Teardown, so switching back finds everything as it was.
    SeaSettings           m_settings;
    SpectrumConstants     m_constants;
    SeaTimings            m_timings;
    scene::Camera         m_camera;
    scene::Transform      m_cameraTransform;
    scene::CameraControls m_controls;
    float                 m_time          = 0.0f;   // ocean seconds: scaled by timeScale
    float                 m_deltaTime     = 0.0f;   // ocean seconds since the last frame
    bool                  m_spectrumDirty = true;   // the spectra must be rebuilt before they are next read
    bool                  m_foamHistory   = false;  // section 8: the foam maps hold foam worth keeping
    bool                  m_skyOn         = false;  // section 9: this frame's sky setting is not Off
    bool                  m_cloudsOn      = false;  // section 10: and it has clouds
};

} // namespace pf::demos::sea
```

</details>

<details>
<summary><code>SeaTypes.h</code></summary>

```c
/* Shaders/Sea/SeaTypes.h - Chapter 30's C++/GLSL twins. GLSL includes it as
   "SeaTypes.h", C++ as "Sea/SeaTypes.h". The FFT's own types are Chapter 29's
   OceanTypes.h, used as they are. */
#ifndef PF_SEA_TYPES_H
#define PF_SEA_TYPES_H

#include "SharedShaderTypes.h"   /* the vec4 and uint aliases, on the C++ side */

/* Patches of different sizes, each holding its own band of waves (section 2). */
#define SEA_CASCADE_COUNT 3

/* SeaSpectrumParameters::model (section 5). */
#define SEA_SPECTRUM_PHILLIPS 0u   /* Chapter 29's */
#define SEA_SPECTRUM_JONSWAP  1u

/* SeaParameters::flags */
#define SEA_FLAG_FOAM_RESET 1u     /* section 8: the foam maps hold nothing worth keeping */
#define SEA_FLAG_SKY        2u     /* section 9: the engine's sky is on, and its cube can be sampled */
#define SEA_FLAG_CLOUDS     4u     /* section 10: and its clouds are on, so their cube is worth reading */

#ifdef __cplusplus
    namespace pf::demos::sea {
    using shared::vec4;
    using shared::uint;
#endif

/* The spectrum pass's push constants, one cascade at a time (sections 3-7). */
struct SeaSpectrumParameters
{
    vec4  wind;               /*  0  xy: unit direction the wind blows toward, in x and z; z: speed, m/s; w: JONSWAP's alpha */
    vec4  windShape;          /* 16  x: the peak's angular frequency, rad/s; y: gamma; z: spread s; w: the spread's normalization */
    vec4  swell;              /* 32  xy: unit direction the swell travels; z: its peak frequency, rad/s; w: its alpha, 0 = none */
    vec4  swellShape;         /* 48  x: gamma; y: spread s; z: the spread's normalization; w unused */
    vec4  band;               /* 64  x, y: the lowest and highest |k| this cascade holds, rad/m; z: patch size, m; w: suppression, m */
    float phillipsAmplitude;  /* 80  Chapter 29's A */
    uint  model;              /* 84  SEA_SPECTRUM_* */
    uint  seed;               /* 88  which random sea */
    uint  cascade;            /* 92  which cascade: each draws its own random numbers */
};

/* The surface's push constants, and the foam pass's (sections 4, 8, and 10). */
struct SeaParameters
{
    vec4  patchSizes;         /*   0  xyz: each cascade's patch side, metres; w unused */
    vec4  weights;            /*  16  xyz: 1 where a cascade is drawn, 0 where it is not (the panel's "Solo"); w unused */
    vec4  sunDirection;       /*  32  xyz: unit direction sunlight travels; w unused */
    vec4  sunIrradiance;      /*  48  rgb: the sun's irradiance, in the scene's units (Chapter 16); w unused */
    vec4  waterColor;         /*  64  rgb linear: the fraction of light the water sends back up; a unused */
    vec4  skyColor;           /*  80  rgb linear: Chapter 29's horizon, when the engine's sky is off; a unused */
    float hazeDistance;       /*  96  metres */
    float foamThreshold;      /* 100  a Jacobian below this makes foam */
    float foamFade;           /* 104  seconds for old foam to fade to 37% */
    float deltaTime;          /* 108  ocean seconds since the last frame */
    uint  tiles;              /* 112  patches drawn along each side, an odd number */
    uint  flags;              /* 116  SEA_FLAG_* */
    uint  padding0;           /* 120 */
    uint  padding1;           /* 124 */
};

#ifdef __cplusplus
    static_assert(sizeof(SeaSpectrumParameters) == 96, "SeaSpectrumParameters layout drifted.");
    static_assert(offsetof(SeaSpectrumParameters, phillipsAmplitude) == 80, "SeaSpectrumParameters alignment drifted.");
    static_assert(sizeof(SeaParameters) == 128, "SeaParameters layout drifted.");
    static_assert(offsetof(SeaParameters, hazeDistance) == 96, "SeaParameters alignment drifted.");
    }
#endif

#endif
```

</details>

Next: [31 — Spray](31-Spray.md)
