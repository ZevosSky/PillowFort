# 59 — Exposure That Adapts

**Chapter 59's pages:** **1. Sections 1 to 3 — A gentler curve** · [2. Sections 4 to 8 — The meter](ExposureThatAdaptsTheMeter.md).

**Goal:** the picture's brightness stops being a slider you chase. This page adds a tone curve that lets a bright
coloured light fade to white almost without changing colour on the way, and one line of noise that breaks up the bands in a
slow gradient. Page 2 counts how bright the picture is on the GPU, turns the count into one exposure value, and lets the
picture settle to it over a second or two. Fixed exposure stays the default: until you tick a box, every picture is the
one you had.

**Form:** typed into your own program from its own text; one supplied CPU test, on page 2. The two pages are read at
different times: this one needs only what Chapter 16, section 6 built, page 2 what Chapter 20 built. Every line a page
tells you to look for reads the same in your program at that point and in the finished reference.

**GPU idea:** a number measured from the picture on the GPU decides how that same picture is shown, and the CPU never
waits for it. A workgroup counts its own pixels in memory it shares, and hands in one total for each brightness; a
second pass with a single invocation turns the totals into one value; a barrier hands that value to the composite, and
the next frame starts from it. (These are Chapter 20's words, for page 2. This page needs none of them.)

**Read after:** this page after [Chapter 16, section 6](16-Lights.md#6-exposure-and-the-tone-curve), then back to
[section 7](16-Lights.md#7-editing-lights). [Page 2](ExposureThatAdaptsTheMeter.md) after
[Chapter 20](20-Compute-Fundamentals.md), then on to [21 — GPU Particles](21-GPU-Particles.md).

**ROADMAP:** step 21+ — the composite gains a curve that keeps colours, and the exposure gains a meter.

**Module:** `pf::vulkan_graphics`: `ToneMapping`, the composite pass, and, on page 2, a new class, `ExposureMeter`.

**Math:** a matrix that mixes three channels, and brightness in stops (this page); an average between two shares of a
sorted list, and an approach that does not depend on the frame rate (page 2).

**Prerequisites,** for this page (page 2 lists its own):

- [Chapter 16, section 6](16-Lights.md#6-exposure-and-the-tone-curve): stops, the three curves and their table, and the
  Tone mapping panel; and the test room, `LightTest.usda`
  ([section 5](16-Lights.md#5-forward-shading-one-loop-over-the-lights)).
- [Chapter 8, sections 4](08-Resources-And-Descriptors.md#4-getting-the-offscreen-image-to-the-screen) and
  [5](08-Resources-And-Descriptors.md#5-push-constants-the-imgui-slider-path): one sRGB encode a frame, in the composite; push constants.
- [Chapter 9, section 8](09-Demo-Harness.md#8-the-second-demo): the Gradient demo, which is this page's plain grey.

## Where this page's code goes

| File | What sections 2 and 3 do there |
| --- | --- |
| `Shaders/Composite/Composite.frag.glsl` | Section 2: the curve and its branch. Section 3: the noise |
| `Source/PillowFort/VulkanGraphics/ToneMapping.h`, `ToneMapping.cpp` | Section 2: the curve's number and its name in the list. Section 3: a switch and its checkbox |
| `Shaders/Include/SharedShaderTypes.h` | Section 3: what the push constant `mode` carries now |
| `Source/PillowFort/VulkanGraphics/VulkanRenderer.cpp` | Section 3: one line, which fills `mode` |

This page adds no file, so nothing needs `GenerateProjects.bat`.

## 1. What a bright lamp loses

Open Chapter 16's test room with every light on:

```powershell
& .\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe --demo USD --scene LightTest.usda
```

In the Tone mapping panel pick **ACES** and set **Exposure (stops)** to -1. Find three places on the floor: the pool
under the bulb at the left, the round disc the spot throws in the middle, and the plain floor between them. Say what
colour each one is. Now drag the exposure up to +2, watch the same three places, and say it again before you read on.

<details>
<summary>Check your answer</summary>

At -1 the pool is orange and the disc is pale blue. At +2 the pool has gone yellow and then nearly white, and the disc
can hardly be told from the floor around it.

</details>

The lamps did not change. The curve did that, and a lamp's own numbers show how.

<a id="ch59-lamp"></a>

### Attempt CH59-lamp: where does an orange lamp's colour go?

A lamp's light reaches the composite as (4, 2, 0.5) in linear red, green and blue. That is a strong orange: twice as
much red as green, and eight times as much as blue.

Predict on paper what the composite shows, first under Raw and then under ACES. Chapter 16's table has every number you
need: Raw stops at 1, and ACES takes 4 to 0.97, 2 to 0.91 and 0.5 to 0.62. What is left of "twice as much red as green"?
What would you call each of the two colours?

**Acceptance:** two colours in words, and the ratio of red to green before the curve, after Raw and after ACES.

**Transfer:** the same lamp four times weaker is (1, 0.5, 0.125). Which of the two curves keeps its orange, and why?

<details>
<summary>Hint 1: one channel at a time</summary>

Both curves work on each channel alone. Red goes through without knowing what green did.

</details>

<details>
<summary>Hint 2: who arrives first</summary>

Under Raw, red reaches the top at 1 and stays there. Green is still climbing, and reaches the same top.

</details>

<details>
<summary>Hint 3: name the colour</summary>

As much green as red, and less blue, is yellow.

</details>

<details>
<summary>Worked solution: the lamp under both curves</summary>

| | red | green | blue | red : green | on screen, 0 to 255 |
| --- | --- | --- | --- | --- | --- |
| the light | 4 | 2 | 0.5 | 2 | |
| Raw | 1 | 1 | 0.5 | 1 | 255, 255, 188: yellow |
| ACES | 0.97 | 0.91 | 0.62 | 1.07 | 252, 245, 206: pale yellow |

Red reaches the top first and stops. Green catches up, and for a while the two are equal: that is yellow. Blue comes
last, and then everything is white. So a bright orange passes through yellow on its way to white, a colour nobody lit
the room with. A bright blue passes through cyan the same way.

**Answer to the transfer.** Raw: nothing is above 1, so nothing changes, and red is still twice green. ACES already
bends it: 1 becomes 0.80 and 0.5 becomes 0.62, a ratio of 1.3.

</details>

## 2. AgX: mix, bend, unmix

The channels go wrong because each climbs the curve alone. So let them meet before the climb. If every channel first
gives the other two a share of its light, a very bright orange carries some green and blue up with its red. All three
then near the top together, and the orange pales to white the way a hot lamp does in a photograph.

**AgX**, the view transform Chapter 16 said Blender uses, does this in three steps:

1. **Mix.** A matrix moves light between the channels. Each new channel is 84 to 88 % of the old one plus a little of
   the other two, and the shares add up to 1, so grey stays grey. Our lamp (4, 2, 0.5) becomes (3.57, 1.97, 0.77): blue
   got half as much again, from red and green.
2. **Bend.** The curve works on stops, not on light: it takes the logarithm first, so that a step from 1 to 2 counts as
   much as one from 2 to 4. It covers 16.5 stops, from far below the darkest shadow to 4 stops above the old white.
3. **Unmix.** The inverse matrix takes the shares back. In the darks and middle tones that restores the colour. Near
   the top all three channels are close to 1, so there is little to take back, and the pale colour stays pale.

> **Jump:** until now a tone curve was a function of one number, applied three times. This one is a function of a
> colour. Keep in mind that what comes out in red now depends on green and blue too, so you can no longer read a curve
> off a table one channel at a time.

The curve below is Benjamin Wrensch's short form of AgX: a polynomial for the bend, and two matrices. The numbers are
printed as published. Between the bend and the unmix sit three lines that are this guide's choice. AgX as published
looks flat on purpose, because it expects someone to grade the picture afterwards; a contrast of 1.1 and 25 % more
colour stand in for that. In those lines `grey` is the pixel's brightness as one number, a weighted sum of its three
channels; page 2 explains the weights.

**`Composite.frag.glsl`, after `acesApproximation`,** with a blank line between. Type its last line as printed, for now:

```glsl
// AgX (Chapter 59 section 2): Troy Sobotka's view transform, in Benjamin Wrensch's short form (MIT licence,
// THIRD_PARTY_NOTICES.md). It mixes the channels, bends them, and unmixes them.
vec3 agx(vec3 color)
{
    // Mix: every channel gives the other two a share of its light. Each line is one column.
    const mat3 mixChannels = mat3(
        0.842479062253094,  0.0423282422610123, 0.0423756549057051,
        0.0784335999999992, 0.878468636469772,  0.0784336,
        0.0792237451477643, 0.0791661274605434, 0.879142973793104);
    const mat3 unmixChannels = mat3(
         1.19687900512017,   -0.0528968517574562, -0.0529716355144438,
        -0.0980208811401368,  1.15190312990417,   -0.0980434501171241,
        -0.0990297440797205, -0.0989611768448433,  1.15107367264116);
    vec3 x = mixChannels * color;

    // Bend: the 16.5 stops from 12.47 below 1 to 4.03 above it become 0 to 1, then an S-shaped curve.
    const float darkest = -12.47393, brightest = 4.026069;
    x = (clamp(log2(max(x, vec3(1.0e-10))), darkest, brightest) - darkest) / (brightest - darkest);
    vec3 x2 = x * x;
    vec3 x4 = x2 * x2;
    x = 15.5 * x4 * x2 - 40.14 * x4 * x + 31.96 * x4 - 6.868 * x2 * x + 0.4298 * x2 + 0.1191 * x - 0.00232;

    // A little more contrast and colour than the curve alone.
    x = pow(max(x, vec3(0.0)), vec3(1.1));
    float grey = dot(x, vec3(0.2126, 0.7152, 0.0722));
    x = grey + 1.25 * (x - grey);

    return unmixChannels * x;
}
```

**The same file, in `main`.** Add a branch after the one for mode 1:

```glsl
    else if (settings.mode == 3) { color = agx(color); }
```

The comment below it, above the clamp, stops being true. A very pure red or blue can leave AgX a little above 1, and the
clamp catches it. Make the comment say so:

```glsl
    // Raw and AgX can exceed 1.0; the other two curves already stay below it.
```

**`ToneMapping.h`.** The enum gains the number the branch tests:

```cpp
enum class ToneCurve : int32_t { Reinhard = 0, Aces = 1, Raw = 2, AgX = 3 };   // the shader's `mode`
```

**`ToneMapping.cpp`.** The Curve list gains a fourth name. In the `Combo("Curve", ...)` call, change only the string of names:

```cpp
"Reinhard\0ACES\0Raw (clamp)\0AgX\0"
```

Build and run the test room again, at 0 stops, and flip **Curve** between Raw and AgX. Something is wrong: under AgX
the whole room looks washed out. The dark background is grey, and nothing is black.

<a id="ch59-one-encode"></a>

### Attempt CH59-one-encode: find the second encode

The matrices and the polynomial are typed correctly. The fault is in what comes out of them. AgX was fitted to the
values a display is sent, and Chapter 8 allows one encode for a display in a frame.

Predict first. Middle grey, the 18 % grey that photographers set their light meters by, is 0.18 in linear light, and Raw
shows it as 118 of 255. The function above turns 0.18 into about 0.46. What does the composite make of that 0.46, as a
number out of 255? Then repair it, in one line. Which function should that line be in, `agx` or `main`?

**Acceptance:** run the Gradient demo, type 118 for red, green and blue in both of its colours, and flip **Curve**
between Raw and AgX. The grey must hardly change. Then look at the test room again: the background is dark, and the
bright places are still soft.

**Transfer:** you find another curve on the web, without a word about encoding. What single number would you put
through it to find out whether it needs the same repair?

<details>
<summary>Hint 1: follow the number down</summary>

`agx` returns, `main` clamps, and then the last line of `main` calls `linearToSrgb`.

</details>

<details>
<summary>Hint 2: what 0.46 means</summary>

A display that is sent 0.46 shows about 0.18 of its full light. So 0.46 is already the encoded form of middle grey, and
`linearToSrgb` encodes it a second time.

</details>

<details>
<summary>Hint 3: undo, or skip</summary>

`main` encodes for every curve, and on an `_SRGB` swapchain the hardware does it instead. So `main` has to receive
linear light from every curve, this one included.

</details>

<details>
<summary>Worked solution: the second encode</summary>

`linearToSrgb(0.46)` is 0.71, or 181 of 255, where 118 was wanted. Every dark and middle tone is lifted like that, and
that is why the room looks washed out. Replace the last line of `agx`, `return unmixChannels * x;`, with:

```glsl
    // Unmix, then undo the display encoding this curve has built in: main() encodes once, below.
    return pow(max(unmixChannels * x, vec3(0.0)), vec3(2.2));
```

The power of 2.2 is the display curve AgX was fitted for. It is close to sRGB's own, not equal to it, so middle grey
comes out as 119 and not 118. If you called `srgbToLinear` from Chapter 8's `Color.glsl` instead, that is a repair too,
and gives 118; the listing keeps 2.2 because the curve was made for it. The `max` is there because the unmix can take a
very pure colour a little below 0, and a power of a negative number is not a number.

It belongs in `agx`. Skipping the encode in `main` for this one curve would look the same here and go wrong on a
swapchain that encodes for you (Chapter 8, section 4).

**Answer to the transfer.** Middle grey. If 0.18 comes back near 0.18, the curve returns light; if it comes back near
0.46, it returns display values and needs the decode. ACES as Chapter 16 has it gives 0.27, brighter but clearly light.

</details>

Now set ACES at +2 stops, look at the pool, the disc and the floor, and switch to AgX.

![Chapter 16's test room at +2 stops under the ACES curve.](images/59-room-plus2-aces.png)

![The same view at +2 stops under AgX.](images/59-room-plus2-agx.png)

What a curve cannot do is light a dark place. AgX keeps middle grey where Raw puts it, so a picture that is too dark
stays too dark. That is the exposure's job, and page 2's.

## 3. One line of noise

Set the exposure back to 0 and look at the floor far from the lamps, where the light fades slowly. The fade is not
smooth: it goes down in flat bands with an edge between them. If you cannot see it there, run the Gradient demo with 146
in every channel of **Top** and 136 in every channel of **Bottom**, which is a slow fade with nothing else in the
picture.

Predict first. The swapchain keeps 8 bits a channel, so the picture has 256 levels and nothing between them. Say a
stretch of floor 1,000 pixels wide fades from level 146 to level 136. How many bands is that, and how wide is each?

<details>
<summary>Check your answer</summary>

Ten steps down make eleven levels: nine bands of a hundred pixels, and half a band at each end.

</details>

The scene target holds the slow fade finely enough, in 16-bit floats. The bands appear when the last write rounds to a
level. No curve removes them, because they come after the curve.

So make every pixel a little wrong *before* it is rounded. That sounds like a strange cure. But a point 40 % of the way from
level 140 to 141 always rounds down to 140. Add noise between minus half a level and plus half a level first, and it
rounds up in 40 % of its pixels and down in the others. The average of the neighbourhood is right again, and the eye
averages. This is **dither**.

The noise has to be added after the encode, because that is where one level is the same size everywhere. Switched off it
must leave the picture alone, so it needs a switch that reaches the shader. A new field behind `mode` would do today and
be in the way later, because Chapter 61 puts its own fields right there. But `mode` is a 32-bit number that holds 0 to
3. The bits above the lowest eight can carry switches.

**`SharedShaderTypes.h`, in `struct ToneMapping`.** Replace the line that declares `mode` with these three:

```c
    int   mode;       /* the curve in the low byte: 0 Reinhard, 1 ACES, 2 raw, 3 AgX; the switches below above it */
#define TONE_CURVE_MASK 255
#define TONE_DITHER     256   /* Chapter 59 section 3 */
```

**`Composite.frag.glsl`, directly under `#version 450`.** The shader reads those names from the header:

```glsl
#extension GL_GOOGLE_include_directive : require
#include "SharedShaderTypes.h"   // TONE_CURVE_MASK and the switches
```

In its push block, the comment on `mode` moves with the meaning:

```glsl
    int   mode;         // the curve and the switches: ToneMapping in SharedShaderTypes.h
```

In `main`, the three branches read the curve out of the low byte. Replace them with:

```glsl
    int curve = settings.mode & TONE_CURVE_MASK;
    if      (curve == 0) { color = color / (color + 1.0); }   // Reinhard
    else if (curve == 1) { color = acesApproximation(color); }
    else if (curve == 3) { color = agx(color); }
```

And after the `outColor` line and a blank line, before the closing brace:

```glsl
    // Chapter 59 section 3: up to half an 8-bit step of noise, so a slow gradient ends as a mix of two levels
    // and not as a band. It needs the encoded value, so an _SRGB swapchain, which encodes later, goes without.
    if (encodeSrgb && (settings.mode & TONE_DITHER) != 0)
    {
        outColor.rgb += (fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) - 0.5) / 255.0;
    }
```

The line in the middle is Jorge Jimenez's *interleaved gradient noise*. It turns a pixel's position into a number from
0 to 1 that differs a lot between neighbours, with no texture and no random generator, and it is the same every frame, so
the picture does not crawl. Subtracting 0.5 and dividing by 255 makes it half a level either way.

**`ToneMapping.h`, in `ToneMappingSettings`, after `curve`:**

```cpp
    bool      dither        = false;          // Chapter 59 section 3: noise that breaks up bands
```

**`ToneMapping.cpp`, above the Reset button:**

```cpp
        changed |= ImGui::Checkbox("Dither", &settings.dither);
```

**`VulkanRenderer.cpp`, in `recordFrame`.** Where `toneMapping` is filled, the `.mode` line becomes:

```cpp
            .mode     = static_cast<int32_t>(m_toneMapping.curve) | (m_toneMapping.dither ? TONE_DITHER : 0),
```

## Checkpoint

Build, and run the test room again.

- [ ] With **Dither** off, Raw, Reinhard and ACES show what they showed before this page.
- [ ] **AgX** at +2 stops: the bulb's pool is pale but still warm, and the spot's disc still looks blue beside the floor.
      Under ACES both are nearly gone.
- [ ] The Gradient demo's grey at 118 hardly changes between Raw and AgX.
- [ ] Tick **Dither** and look along the floor: the bands are gone, and you cannot see the noise.
- [ ] **Reset** brings back Raw at 0 stops with no dither, Chapter 16's picture exactly.

**Keep both on or off as you like.** Both are off by default, because the pictures in this guide, and every number a
later chapter tells you to compare with, were made without them.

[Page 2](ExposureThatAdaptsTheMeter.md) measures the picture and sets the exposure for you. It needs a compute shader,
so it waits until you have finished [Chapter 20](20-Compute-Fundamentals.md).

Back to Chapter 16, where you left it: [section 7, Editing lights](16-Lights.md#7-editing-lights).
