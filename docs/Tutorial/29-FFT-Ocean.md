# 29 — The FFT Ocean

**Chapter 29's pages:** **1. Part 1 — An FFT on the GPU** · [2. Part 2 — The ocean's
maps](FFTOceanMaps.md) · [3. Part 3 — The surface](FFTOceanSurface.md).

**Goal:** a sea that runs towards the horizon. It is the sum of 65,536 waves, and the graphics
card adds them up anew for every frame. Its crests are sharp, there is foam where they are
squeezed, and the sun glitters on it.
**Part 1** (sections 1–6, this page) builds the machine that adds up waves, a fast Fourier
transform. You test it with waves that you have worked out on paper, before there is any water.
**Part 2** (sections 7–9) makes a sea with it, as pictures in a panel. **Part 3** (sections
10–12) draws the water.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, end of section 1 | A wave, written as an arrow that turns | Bands, in a window that you borrow |
| 2, in section 2 | A sum of four waves, at four places | The four numbers that you have worked out on paper |
| 3, end of section 2 | The same sum, the fast way | Every step of it, as a row of blocks |
| 4, end of section 3 | The demo, empty | A blue window |
| 5, end of section 4 | Eight images, and three sets | Nothing, and no word from validation |
| 6, end of section 5 | The transform, for 256 × 256 numbers | A line in the log, when you take a barrier out |
| 7, in section 6 | A wave to put in, and a panel that shows any image | A dot, and what sixteen stages make of it |
| [8, end of section 6](#ocean-fft-checkpoint) | One small function | Bands that you can predict |

Checkpoints 9 to 15 are on the second page, 16 to 19 on the third.

**ROADMAP:** step 21+. It is a demo, in `Source/PillowFort/Demos/Ocean/` (`pf::demos::ocean`),
with shaders in `Shaders/Ocean/`.

**Module:** `OceanDemo`. It adds nothing to the engine.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter)
lists what is taught here: complex numbers (section 1), the Fourier transform and its fast form
(section 2), random numbers from a bell curve (section 7), how a wave changes from place to place
(section 8), and how much a small square is squeezed (section 9). You need sine, cosine and
angles in radians, arrows (Chapter 10, end of section 8), and the dot product of two of them
(Chapter 11, section 14). `exp` and `ln` are two buttons of a calculator. What each of these does
is said again where you first need it.

**Prerequisites:** Chapter 20, built and running, nearly all of it: compute pipelines and
workgroups (sections [2](20-Compute-Fundamentals.md#2-the-compute-pipeline) and
[3](20-Compute-Fundamentals.md#3-the-execution-model-and-the-first-shader)), storage images,
`createStorageImage`, `createDescriptorSets` and ping-pong
([section 4](20-Compute-Fundamentals.md#4-storage-images)), the barrier between two dispatches and
the return trip ([section 5](20-Compute-Fundamentals.md#5-barriers-between-dispatches)), and a
compute result that graphics reads ([section 7](20-Compute-Fundamentals.md#7-compute-to-graphics)).
You do not need Chapters 22 to 28. From other chapters:

- [Chapter 21, section 3](21-GPU-Particles.md#3-the-passes): two functions of `Random.glsl`,
  `seedRandom` and `randomFloat`. If you skipped that chapter, type these two. Section 7 needs
  them.
- Chapter 9: the `Demo` interface ([section 2](09-Demo-Harness.md#2-the-demo-interface)), what
  every `Record` owes the scene target
  ([section 4](09-Demo-Harness.md#4-the-scene-part-chapter-8s-contract-now-across-a-boundary)), and
  the gradient ([section 8](09-Demo-Harness.md#8-the-second-demo)), whose window you borrow.
- [Chapter 7, section 2](07-ImGui.md#2-the-descriptor-pool--let-the-backend-make-it):
  `ImGui_ImplVulkan_AddTexture`, which shows an image of yours in a panel.
- Chapter 8, sections
  [4](08-Resources-And-Descriptors.md#4-getting-the-offscreen-image-to-the-screen) (linear colors,
  and what a panel shows) and [8](08-Resources-And-Descriptors.md#8-one-layout-two-languages)
  (structs for two languages).
- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer):
  the three questions of a barrier.
- If you skipped Chapter 11, two pieces of it. `Scene/ColorSpace.h` from
  [section 14](11-Meshes.md#14-one-light) must be there from section 3 on. Page 3 needs `cullMode`
  and `frontFace` from [section 8](11-Meshes.md#8-graphicspipelinedesc-grows).
- For page 3: Chapter 10, sections
  [6](10-Cameras-And-Depth.md#6-turning-a-camera-yaw-pitch-and-the-orbit-controller)
  (`rotationFromYawPitch`), [7](10-Cameras-And-Depth.md#7-the-per-frame-buffer)
  (`FrameBindings`), [9](10-Cameras-And-Depth.md#9-the-depth-buffer) (depth) and
  [12](10-Cameras-And-Depth.md#12-both-controllers-and-their-panel) (`CameraControls`), and
  [Chapter 18, section 6](18-Anti-Aliasing.md#6-every-scene-pipeline-declares-the-sample-count)
  (`samples`). If you skipped Chapter 18, leave the line with `.samples` out, and do the exit
  check at 1x only.

Sections 3, 5, 6, 7, 9 and 10 add files, so rerun `GenerateProjects.bat` there.

---

## What you are actually writing

Look at the sea from a cliff. It is not one wave but thousands: long swells from far away,
shorter waves that the wind has just raised, ripples on those, all of them moving, each at
its own speed. Jerry Tessendorf's method, written down in 1999 and used in many films
and games, takes that literally. It describes the sea as a sum of tens of
thousands of simple waves, chooses their sizes as the wind would, and adds them all up at
every point of a grid, in every frame.

![One frame of the ocean. Wind feeds the spectrum pass, which makes h0 only when a setting changes. Time and h0 feed animate, then FFT, then assemble. Assemble writes the displacement map for the surface vertex shader and normals plus foam for the surface fragment shader, and feeds the preview pass.](images/one-frame-of-the-ocean.svg)

The middle of that picture, the FFT, is Part 1. What stands before it, and what its results become,
is Part 2.

The sky of this demo is one single color. A darker blue higher up, and a sun, are only in what the
water reflects. If you come from Chapters 23 and 28: their sky and clouds are not drawn here.
Chapter 30 puts them into the water.

<details>
<summary>Where everything lands</summary>

```text
Shaders/Ocean/
  OceanTypes.h              what C++ hands to the shaders                    sections 5 to 10
  Ocean.glsl                complex numbers, and what a texel stands for     sections 5 to 8
  FftStage.comp.glsl        one stage of the FFT                             section 5
  FftTestWave.comp.glsl     one wave, to test it with                        section 6
  OceanPreview.comp.glsl    the picture in the panel                         sections 6, 7 and 9
  OceanSpectrum.comp.glsl   the waves at the beginning                       section 7
  OceanAnimate.comp.glsl    the waves at this moment                         sections 7 and 8
  OceanAssemble.comp.glsl   from the FFT's output to two maps                section 9
  OceanSurface.vert.glsl    a sheet of triangles, moved                      section 10
  OceanSurface.frag.glsl    water                                            section 10
Source/PillowFort/Demos/Ocean/
  OceanDemo.h/.cpp          the demo                                         sections 3 to 11
Source/SandboxGame/Main.cpp two lines                                        section 3
```

In the finished reference both panels are sections of one sidebar, and the loop of section 5
lives in a class of its own that a second ocean shares ([more at the end of page 3](FFTOceanSurface.md#convergence-after-the-second-ocean)).

</details>

---

<a id="ocean-fft"></a>

# Part 1 — An FFT on the GPU (sections 1–6)

## 1. Waves as numbers

A wave that runs along a line is `h(x) = A cos(k x + φ)`. Three numbers say everything about it:

- **A**, the **amplitude**: how far it rises above the middle and sinks below it, in metres.
- **k**, the **wave number**: how many radians it turns for each metre that you walk.
- **φ**, the **phase**: where in its turn it is at x = 0.

**Work it out:** one wavelength is one whole turn, so 2π. Which *k* does a wave have that
is 100 m long, and which does one of 10 m have?

<details>
<summary>Check your answer</summary>

*k* = 2π / wavelength. That is 0.0628 for 100 m and 0.628 for 10 m. The *shorter* the wave, the
*larger* its *k*.

</details>

On water a wave also runs in some direction. So *k* becomes an arrow, the **wave vector**.
It points the way the wave goes, its length is 2π / wavelength, and the height at a point
*p* is `A cos(k · p + φ)`. (`k · p` is the dot product. It says how far *p* lies in the
direction of *k*, times the length of *k*.) The crests are lines across it:

![One wave, h = A cos(k x + φ), seen from the side along k: crests rise A above the mean level, troughs sink A below it, and a wavelength runs from crest to crest. Seen from above, the crests are parallel lines across the wave vector k.](images/crests-troughs-and-wavelength.svg)

### A window to try waves in

You need no new demo to look at a wave. Chapter 9's **Gradient** fills the whole window with one
fragment shader. Borrow it for this section and the next one. First copy
`Shaders/Gradient/Gradient.frag.glsl` to a place outside of `Shaders`. Then put this in place of its
`main()`:

```glsl
// For now, in place of main(): a sheet to try waves on (Chapter 29, sections 1 and 2).
const float PI = 3.14159265358979;

// Above zero is orange, below zero blue, and zero is black.
vec3 signedColor(float value)
{
    float t = clamp(value, -1.0, 1.0);
    return t >= 0.0 ? t * vec3(1.0, 0.65, 0.2) : -t * vec3(0.25, 0.55, 1.0);
}

void main()
{
    float x = uv.x * 300.0;         // from left to right the window shows 300 m
    float k = 2.0 * PI / 100.0;     // one wave is 100 m long
    outColor = vec4(signedColor(cos(k * x)), 1.0);
}
```

You look down on the water, and the color says how high it is. **Predict:** how many orange
bands will there be, and which color is at the left edge?

<details>
<summary>Check your prediction</summary>

A 100 m wave goes three times into 300 m. At the left edge the cosine is 1, a crest, so orange. That
crest is cut in half, and so is the one at the right edge. In between are two whole ones.

</details>

Build, and start with `--demo Gradient`. (Its panel does nothing for now.) **Try it:** write
`cos(k * x + 1.57)`. The phase is a quarter turn more now. Which way do the bands move, and why?

<details>
<summary>What you see</summary>

To the *left*, by a quarter of a wave. At x = 0 the wave is a quarter turn ahead of where it was, so
everything happens a quarter of a wave earlier.

</details>

### A wave is an arrow that turns

`A` and `φ` belong together. Draw an arrow of length `A` at the angle `φ`. Its shadow on the
horizontal axis is `A cos φ`, the height at x = 0. Now walk along the wave: the arrow turns
by `k x`, and its shadow is still the height.

> **Jump:** until now a number in a shader was a position, a color or a count. In this
> chapter it is a *wave*, and a wave is an arrow that you can turn. Two numbers hold it: how
> far it reaches to the right, and how far up. Whenever you meet the letter *i* on these
> pages, think of turning an arrow. There is nothing else behind it.

Such an arrow is called a **complex number** and written `a + ib`: *a* to the right, *b* up.
*a* is its **real part**, *b* its **imaginary part**. In a shader it is a `vec2(a, b)`. The
arrow of length 1 at the angle θ is `cos θ + i sin θ`, and people write `e^(iθ)` for it.
Read that as a name, "the unit arrow at the angle θ". You need no other property of *e*
here.

To add two of them, put the second arrow at the tip of the first. For two `vec2` that is
`+`. To multiply them is new: **the lengths are multiplied, and the angles are added.** So
multiplying with `e^(iθ)`, whose length is 1, does one thing. It turns an arrow by θ. In
numbers it is

```text
(a + ib)(c + id) = (ac − bd) + i(ad + bc)
```

All of it follows from one rule, `i · i = −1`. (*i* is the arrow that points straight up, a
quarter turn. Two quarter turns are a half turn, and that is −1.)

**Work it out:**

1. An arrow of length 2 at 30° is `1.732 + 1i`. The unit arrow at 60° is `0.5 + 0.866i`.
   What *must* come out when you multiply them, and what does the formula say?
2. What does multiplying with *i* do to `a + ib`?

<details>
<summary>Check your answers</summary>

1. An arrow of length 2 at 90°, so `2i`. The formula agrees:

   ```text
   (1.732 + 1i)(0.5 + 0.866i) = (1.732 × 0.5 − 1 × 0.866) + i(1.732 × 0.866 + 1 × 0.5)
                              = (0.866 − 0.866)          + i(1.5 + 0.5)
                              = 0 + 2i
   ```

2. `i(a + ib) = −b + ia`, a quarter turn. You will use that in section 8.

</details>

**Write** the two functions, above `main`. The first is the formula, the second the unit arrow:

```glsl
vec2 complexMultiply(vec2 a, vec2 b);   // (a.x + i a.y)(b.x + i b.y)
vec2 complexExp(float angle);           // the unit arrow at that angle
```

<details>
<summary>The two functions</summary>

```glsl
// A complex number is a vec2: x the real part, y the imaginary part.
// (a.x + i a.y)(b.x + i b.y), with i * i = -1.
vec2 complexMultiply(vec2 a, vec2 b)
{
    return vec2(a.x * b.x - a.y * b.y, a.x * b.y + a.y * b.x);
}

// e^(i angle) = cos(angle) + i sin(angle): the unit complex number at that angle.
vec2 complexExp(float angle)
{
    return vec2(cos(angle), sin(angle));
}
```

</details>

Then let an arrow make the wave. These lines take the place of the one with `outColor`:

```glsl
    vec2  c     = vec2(1.0, 0.0);                          // the wave at x = 0: length 1, angle 0
    vec2  arrow = complexMultiply(c, complexExp(k * x));   // the wave at x: turned by k x
    float part  = uv.y < 0.5 ? arrow.x : arrow.y;          // above the real part, below the imaginary one
    outColor    = vec4(signedColor(part), 1.0);
```

### Checkpoint 1: one wave

**Predict**, and then build:

1. The upper half of the window shows the wave as before. What is in the lower half?
2. Make `c` the arrow `vec2(0.0, 1.0)`. What is in the two halves now?

<details>
<summary>What you see</summary>

1. The arrow's height, a sine. It is black at the left edge, and its bands are a quarter of a wave
   further to the right.
2. The arrow begins a quarter turn further on. The upper half is black at the left edge, and
   then comes blue: that is −sin. The lower half looks as the upper one did before.

If a half is one single color, `complexExp` gives back a constant. If the bands get wider or
narrower from left to right, *x* went into it twice.

</details>

One number, `c`, holds everything about this wave at x = 0, how large it is and where in its
turn. That is how the whole sea will be stored.

---

## 2. A sum of waves, and the fast way to add it up

> **Jump:** until now an image held values at *places*: a color here, a cell there. A
> **spectrum** is a list of *waves*. Its entry number 3 is not a place. It is the wave that
> turns three times across the water, and the complex number in it says how large that wave
> is and where it begins. To get heights, add up all waves at every place. Keep the two
> apart. This chapter always says which of them an image holds.

### The slow sum

Take *N* places at equal distances across a patch of water, and let the patch repeat in all
directions. Then only waves fit that turn a whole number of times across it: 0, 1, 2, up to
*N* − 1. The spectrum `X` has one complex number for each. At place *n*, wave *w* has made
`w · n / N` of a turn. So

```text
x[n] = sum over w = 0 .. N−1 of   X[w] · e^(2πi · w · n / N)
```

Take each arrow, turn it as far as it has come, and add them all. This is the **inverse
Fourier transform**, from waves to places. (The other direction, from places to waves,
exists as well. The ocean does not need it.)

**Work it out**, on paper: there are four places, and only wave 1 is there, with length 1
and angle 0: `X = [0, 1, 0, 0]`. How far has it turned at each place, and which four numbers
are `x`?

<details>
<summary>Check your answer</summary>

By 0°, 90°, 180° and 270°. So

```text
x = [1, i, −1, −i]
```

</details>

Now let the window say it. Put this in place of `main()`:

```glsl
// For now: N places, and at each of them the sum of N waves.
const int  N    = 4;
const vec2 X[N] = vec2[](vec2(0.0), vec2(1.0, 0.0), vec2(0.0), vec2(0.0));   // the waves 0, 1, 2, 3

vec2 slowSum(int n);   // yours: x[n]

void main()
{
    vec2 sum = slowSum(int(uv.x * float(N)));                                // which place this pixel shows
    outColor = vec4(signedColor(0.5 * (uv.y < 0.5 ? sum.x : sum.y)), 1.0);   // 2 is full brightness
}
```

**Write `slowSum`.** It is the formula, as a loop over the waves.

<details>
<summary><code>slowSum</code></summary>

```glsl
vec2 slowSum(int n)
{
    vec2 sum = vec2(0.0);
    for (int w = 0; w < N; ++w)
    {
        sum += complexMultiply(X[w], complexExp(2.0 * PI * float(w * n) / float(N)));
    }
    return sum;
}
```

</details>

### Checkpoint 2: four numbers

Build. There are four blocks in each half. Above they are orange, black, blue, black: 1, 0,
−1, 0. Below they are black, orange, black, blue: 0, 1, 0, −1. That is `[1, i, −1, −i]`, and
it is what you had on paper. (1 is only half as bright as it could be, to leave room for a
2.)

**It is no list of heights.** A height is a real number, and two of these four are not. The
lower half would have to be black. **Work it out:** wave 3 turns by 270° from place to
place. Which wave is that, if you look at it from the other side? And which number must you
give it, so that everything below becomes black?

<details>
<summary>Check your answer</summary>

270° forward is 90° *back*. So wave 3 is wave −1. It turns the other way round, and its
arrow is always the mirror image of wave 1's: just as far to the right, but down where the
other one is up. With the number 1, too, the imaginary parts cancel, and the real parts add
up:

```text
x = [1 + 1,  i − i,  −1 − 1,  −i + i] = [2, 0, −2, 0]
```

</details>

**Try it:** `X = [0, 1, 0, 1]`. Then predict the next two, and try them:

1. Wave 1 has the number *i*. Which one does wave 3 need?
2. Only wave 2 is there. Which numbers may it have, if the heights are to be real?

<details>
<summary>Check your answers</summary>

1. −*i*. At place 0 the two arrows must be mirror images already. Then they stay so.
2. Only real ones. Wave 2 turns by 180°, and that is the same forward and back. So it is its
   *own* mirror.

</details>

The mirror image of `a + ib` is `a − ib`. It is called the **conjugate**. And this is the
rule that the ocean stands on:

**The transform gives real heights if every wave *w* and its mirror wave −*w* hold conjugate
numbers.** Wave −*w* is stored as wave *N* − *w*.

### Too slow

**Work it out:** your loop has *N* steps at each of *N* places. The ocean has 256 × 256
places and as many waves. How many steps is that for one frame?

<details>
<summary>Check your answer</summary>

65,536 waves at each of 65,536 places: 4.3 billion. That is too much, even for a graphics card.

</details>

The same result can be had with about one million. That is the **fast Fourier transform**,
FFT (Cooley and Tukey, 1965). It has one idea.

### Split, and put together

Sort the waves into the even ones, 0, 2, 4, …, and the odd ones, 1, 3, 5, …. Each half is a
list of *N*/2 waves. Suppose somebody gave you the transforms of the two halves, `E` and
`O`. How do you get `x` out of them?

Wave 2*m* + 1 turns as wave *m* of the smaller list does, and then once more across the
whole patch. This one extra turn is the same for *all* the odd waves. At place *n* it is
`n / N` of a turn. So you turn `O` once, after adding up, and not each wave for itself. For
the first *N*/2 places that is all:

```text
x[n]       = E[n] + e^(2πi n / N) · O[n]
```

A small list has only *N*/2 places, and after them it starts again. So for the other half of
the places you have `E` and `O` already. Only the extra turn has gone on, by half a turn,
and that is a minus:

```text
x[n + N/2] = E[n] − e^(2πi n / N) · O[n]
```

**Work it out** for `X = [0, 1, 0, 0]` again. What are the even and the odd list? The
transform of two numbers `[a, b]` is `[a + b, a − b]`. What are `E`, `O`, the two extra
turns, and `x`?

<details>
<summary>Check your answer</summary>

The even list is `[0, 0]`, so `E = [0, 0]`. The odd one is `[1, 0]`, so `O = [1, 1]`. The
extra turns are 1 for place 0, and *i*, a quarter turn, for place 1.

```text
x[0] = E[0] + 1 · O[0] =  1          x[2] = E[0] − 1 · O[0] = −1
x[1] = E[1] + i · O[1] =  i          x[3] = E[1] − i · O[1] = −i
```

</details>

Two numbers go in, and two come out: their sum and their difference, one of them turned
before. That is called a **butterfly**. And the two halves are divided again, and those
again, until every list has a single number in it. The transform of one number is that
number.

**Work it out:** 256 can be halved eight times, and at each of these levels every place
takes one step. The ocean transforms all rows of its square, and then all columns of what
came out. How many steps is that?

<details>
<summary>Check your answer</summary>

8 · 65,536 for the rows and as many for the columns: 1,048,576. That is 4,096 times fewer
than the slow sum.

</details>

### From the bottom up

The graphics card goes the other way, from the smallest lists to the largest. One level is a
**stage**. Stage 0 combines neighbors. Stage 1 combines numbers that are two places apart,
stage *s* those that are 2^*s* apart. That distance is the **span**, and a **group** is
twice as long.

But then the waves have to stand in the right order at the beginning. **Work it out:** sort
the waves 0 to 7 into even and odd ones. Then sort each half again, by the *places* in it:
first, third, … before second, fourth, …. And once more. Write the places and the waves in
binary next to each other. What do you see?

<details>
<summary>Check your answer</summary>

```text
0 2 4 6 | 1 3 5 7        0 4 | 2 6 | 1 5 | 3 7

place   000 001 010 011 100 101 110 111
wave    000 100 010 110 001 101 011 111
```

Every place holds the wave whose number is its own, read backwards. That is called **bit reversal**.

</details>

So stage 0 fetches its two numbers from the reversed places, and after the last stage
everything stands in the natural order. This is the whole transform for *N* = 4. (The
factors in front of the lower numbers are called **twiddles**.)

```text
          stage 0: span 1, groups of 2          stage 1: span 2, groups of 4
          reads X in bit-reversed order         reads stage 0's s0 .. s3
position  pairs (X0, X2) and (X1, X3)           pairs (s0, s2) and (s1, s3)

   0      s0 = X0 + 1 · X2                      x0 = s0 + 1 · s2
   1      s1 = X0 − 1 · X2                      x1 = s1 + i · s3
   2      s2 = X1 + 1 · X3                      x2 = s0 − 1 · s2
   3      s3 = X1 − 1 · X3                      x3 = s1 − i · s3

          twiddles 1, −1                        twiddles 1, i, −1, −i
```

**Work it out**, once more for `X = [0, 1, 0, 0]`, from left to right. Then look at the
signs. A minus is a turn as well, by half a turn. Write each of the four factors of stage 1
as a turn. What is the rule for the place *j* in a group of the length *G*?

<details>
<summary>Check your answers</summary>

`s = [0, 0, 1, 1]`, and `x = [1, i, −1, −i]`.

The factors are 0°, 90°, 180° and 270°: at place *j* it is `j / G` of a turn,
`e^(2πi j / G)`. In stage 0 it is 0° and 180°, so the rule holds there, too. **So every line
has the same form, `upper + w · lower`, and nobody has to ask whether it is a plus or a
minus.**

</details>

<a id="ch29-an-fft-whose-answer-you-can-derive"></a>

### Attempt CH29-an-fft-whose-answer-you-can-derive: every stage as a row of blocks

Let the window show the whole table. The first row is the spectrum. Then comes a row for
each stage, and last, to compare with, the slow sum. Put this in place of `main()`.
`slowSum` and all that stands above it stay:

```glsl
// For now: every stage as a row of blocks. On the left the real parts, on the right the imaginary ones.
const int STAGES = 2;   // log2(N)

// The lowest `bits` bits of value, in reverse order: 3 bits of 001 is 100.
int reverseBits(int value, int bits)
{
    return int(bitfieldReverse(uint(value)) >> uint(32 - bits));
}

void main()
{
    int  row = int(uv.y * float(STAGES + 2));               // the spectrum, a row for each stage, the slow sum
    int  n   = int(fract(uv.x * 2.0) * float(N));           // which place
    vec2 values[N] = X;
    for (int stage = 0; stage < min(row, STAGES); ++stage)
    {
        vec2 before[N] = values;                            // what the stage before has left
        for (int i = 0; i < N; ++i)
        {
            // Yours: top, bottom and w for the place i.
            values[i] = before[top] + complexMultiply(w, before[bottom]);
        }
    }
    vec2 shown = row == STAGES + 1 ? slowSum(n) : values[n];
    outColor   = vec4(signedColor(0.5 * (uv.x < 0.5 ? shown.x : shown.y)), 1.0);
    if (fract(uv.y * float(STAGES + 2)) > 0.95 || abs(uv.x - 0.5) < 0.004) { outColor = vec4(vec3(0.2), 1.0); }   // lines between them
}
```

Three things are missing. `top` and `bottom` are the two places that the place `i` takes its
numbers from, and `w` is the factor of the lower one.

**Acceptance:** Checkpoint 3.

**Transfer:** with eight numbers, only wave 3 is there. At which places is something left
after stage 0? Say it before you look.

<details>
<summary>Hint 1: the group</summary>

`1 << stage` is 2 to the power of `stage`, the span. `i % group` is the place in the group.

</details>

<details>
<summary>Hint 2: the upper and the lower one</summary>

In the first half of its group a place is the upper one itself, and the lower one is a span
further on. In the second half it is the lower one.

</details>

<details>
<summary>Hint 3: the order</summary>

Only the spectrum is not sorted. So only stage 0 has to look somewhere else, at
`reverseBits(top, STAGES)` and `reverseBits(bottom, STAGES)`.

</details>

<details>
<summary>Worked solution: <code>top</code>, <code>bottom</code> and <code>w</code></summary>

```glsl
            int span   = 1 << stage;
            int group  = 2 * span;
            int j      = i % group;                         // the place in its group
            int top    = (j < span) ? i : i - span;
            int bottom = top + span;
            if (stage == 0)                                 // only the spectrum is not sorted yet
            {
                top    = reverseBits(top, STAGES);
                bottom = reverseBits(bottom, STAGES);
            }
            vec2 w = complexExp(2.0 * PI * float(j) / float(group));
```

**The transfer.** At the places 6 and 7. Place 6 is 110, and read backwards that is 011,
wave 3. It is the upper one of its pair, so both of them get it with a plus.

</details>

### Checkpoint 3: the table, in colors

Build. From top to bottom the left half must say `0 1 0 0`, `0 0 1 1`, `1 0 −1 0`, and the
right half is black until the third row, `0 1 0 −1`. **The last two rows must be the same.**
That is the test: the fast way gives what the slow one gives.

Now make it eight: `N` is 8, `STAGES` is 3, and `X` has eight entries, of which only number
3 is 1. Count the places that hold something, on the left or on the right: one in the first
row, and then 2, 4 and 8. The last two rows still agree.

If the last two rows differ, look at the first row that is not what your paper says. A
mistake in `top` and `bottom` moves blocks, and one in `w` changes their colors.

<details>
<summary>If you compare with a library</summary>

Many libraries divide the inverse transform by *N*, or by *N*² for a square. This one
divides by nothing: a wave with the number 1 and its mirror give a cosine that goes from 2
to −2, as at checkpoint 2. The sizes of the ocean's waves in section 7 are chosen for that.
And the transform in the other direction, from places to waves, turns every arrow the other
way round: `e^(−2πi …)`.

</details>

---

## 3. The demo, empty

Keep what you have written as a text file: `complexMultiply`, `complexExp`, `reverseBits`
and the lines with `top`, `bottom` and `w` come back in section 5. Then put the old
`Gradient.frag.glsl` back.

`OceanDemo` is a demo like the others. Its header is short for now. Every section adds to it
what it needs.

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 29: a Tessendorf ocean - an FFT on the GPU, and the sea it moves
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Ocean/OceanDemo.h
#pragma once

#include "PillowFort/Demos/Demo.h"

namespace pf::demos::ocean {

class OceanDemo final : public Demo
{
public:
    const char*          Name() const override { return "Ocean"; }
    InitializationResult Setup(const DemoContext& context) override;
    InitializationResult Resize(const vulkan_graphics::SceneTargets& targets) override;
    void                 Update(const FrameInput& input) override;
    InitializationResult Record(const RecordContext& frame) override;
    void                 Teardown() override;

private:
    DemoContext                    m_context;
};

} // namespace pf::demos::ocean
```

**Write `OceanDemo.cpp`**, after the model of the gradient. `Setup` keeps the context, so
that the other functions have it. `Record` clears the scene to a sky blue, (0.41, 0.60,
0.80), and hands it back. `Update` and `Teardown` are empty. **And `Resize`?** The images of
this chapter have 256 × 256 texels, whatever the window is. What is there to do?

In `Source/SandboxGame/Main.cpp` it goes behind the last demo.

<details>
<summary>One way to write it</summary>

Nothing. No image here depends on the window, and the scene's own images belong to the renderer.

```cpp
// Source/PillowFort/Demos/Ocean/OceanDemo.cpp
#include "PillowFort/Demos/Ocean/OceanDemo.h"

#include "PillowFort/DebugPanels/DemoPanel.h"
#include "PillowFort/Scene/ColorSpace.h"
#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

#include <imgui.h>
#include <imgui_impl_vulkan.h>

#include <algorithm>
#include <cmath>

namespace pf::demos::ocean {

using namespace vulkan_graphics;

InitializationResult OceanDemo::Setup(const DemoContext& context)
{
    m_context = context;   // first, so Teardown works however far this gets

    return InitializationResult::success();
}

// Nothing here is sized to the window: the FFT's images are N x N, and the
// scene's color and depth targets are the renderer's.
InitializationResult OceanDemo::Resize(const SceneTargets& /*targets*/)
{
    return InitializationResult::success();
}

void OceanDemo::Update(const FrameInput& /*input*/)
{
}

InitializationResult OceanDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;

    const VkClearColorValue sky{ { 0.41f, 0.60f, 0.80f, 1.0f } };   // linear
    beginScenePass(commandBuffer, frame.targets, &sky);
    endScenePass(commandBuffer);
    handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}

void OceanDemo::Teardown()
{
}

} // namespace pf::demos::ocean
```

These are all the includes that the file will ever need.

`Main.cpp`:

```cpp
#include "PillowFort/Demos/Ocean/OceanDemo.h"
```

```cpp
    demoList.push_back(std::make_unique<demos::ocean::OceanDemo>());             // Chapter 29
```

</details>

### Checkpoint 4: a blue window

Run `GenerateProjects.bat`, build, and start with `--demo Ocean`. The window is blue, and
"Ocean" is chosen in the list of demos. Look at the gradient, too. It should be a gradient
again.

---

## 4. The images, and the sets that name them

Everything in this chapter goes from image to image. There are eight, each with 256 × 256 texels:

| Image | Format | What it holds | Written in | Read in |
| --- | --- | --- | --- | --- |
| `m_h0` | `R32G32_SFLOAT` | the waves at the beginning, one complex number for each. It is a spectrum | section 7, when the wind changes | section 8 |
| `m_spectrumA[0]`, `[1]` | `R32G32B32A32_SFLOAT` | two complex numbers in each texel: a spectrum before the FFT, values at places after it | section 8, then by every stage of the FFT | by every stage, then section 9 |
| `m_spectrumB[0]`, `[1]` | the same | two more | as A | as A |
| `m_displacement` | `R16G16B16A16_SFLOAT` | how far each point of the water is moved, in metres | section 9 | section 10, by the vertex shader |
| `m_normals` | `R16G16B16A16_SFLOAT` | the normal of the water, and a number for the foam | section 9 | section 10, by the fragment shader |
| `m_preview` | `R8G8B8A8_UNORM` | a picture of any of the others | section 6 | ImGui |

(Why four complex numbers for one place? The water needs more than its height. Section 8
says what, and how it fits in.)

**Work it out:**

1. Why are there two of A, and two of B?
2. In A and B every number has 32 bits, in the two maps 16. A 16-bit number keeps about
   three digits. Why is that enough for a height of 10 m, and not for the FFT? And what can
   a sampler do with 16 bits that it may not be able to do with 32?

<details>
<summary>Check your answers</summary>

1. A stage reads the *whole* result of the stage before. If it wrote into the same image,
   some texels would be new already while others still need the old ones. So it reads one
   copy and writes the other: ping-pong (Chapter 20, section 4).
2. At 10 m the error is less than a centimetre, and nobody will see that. The FFT adds up
   65,536 numbers, in 16 stages, and there the errors add up as well. The sampler has to
   blend four texels in section 10. Every device can do that with `R16G16B16A16_SFLOAT`. For
   the 32-bit format you would have to ask.

</details>

The header gets, in its private part (with `VulkanResources.h`, `<array>`, `<bit>` and `<cstdint>`):

```cpp
    // OceanDemo.h, private (section 4).
    InitializationResult CreateImages();
    InitializationResult CreateDescriptors();

    // N, the FFT's size: 256 x 256 waves and heights. A power of two.
    static constexpr uint32_t FFT_SIZE   = 256;
    static constexpr uint32_t FFT_STAGES = std::countr_zero(FFT_SIZE);   // log2(N)
    static_assert(std::has_single_bit(FFT_SIZE), "The FFT needs a power of two.");

    // Section 4. The FFT works on A and B together, ping-ponging between [0] and [1].
    vulkan_graphics::AllocatedImage                m_h0;             // rg32f: the starting waves
    std::array<vulkan_graphics::AllocatedImage, 2> m_spectrumA;      // rgba32f: two complex numbers per texel
    std::array<vulkan_graphics::AllocatedImage, 2> m_spectrumB;      // rgba32f: two more
    vulkan_graphics::AllocatedImage                m_displacement;   // rgba16f: what moves the grid
    vulkan_graphics::AllocatedImage                m_normals;        // rgba16f: normal xyz, Jacobian w
    vulkan_graphics::AllocatedImage                m_preview;        // rgba8: the panel's picture

    // Section 4. The FFT's two sets are its ping-pong; one set serves every other pass.
    // A pool for each layout's sets.
    VkDescriptorSetLayout          m_fftSetLayout   = VK_NULL_HANDLE;
    VkDescriptorSetLayout          m_oceanSetLayout = VK_NULL_HANDLE;
    VkDescriptorPool               m_fftPool        = VK_NULL_HANDLE;
    VkDescriptorPool               m_oceanPool      = VK_NULL_HANDLE;
    std::array<VkDescriptorSet, 2> m_fftSets{};
    VkDescriptorSet                m_oceanSet = VK_NULL_HANDLE;
```

`std::countr_zero` counts the zeros at the end of a binary number. 256 is 1 0000 0000, so
that is 8. `FFT_SIZE` is the one number that sets how large everything is. The shaders ask
their images.

**Write `CreateImages`:** a table of image, format and usage, and a loop over it with
`createStorageImage`. All eight are storage images. The last three are sampled as well.

<details>
<summary><code>CreateImages</code></summary>

```cpp
InitializationResult OceanDemo::CreateImages()
{
    // Every image is N x N. The FFT uses 32-bit floats; surface maps use RGBA16F,
    // whose optimal-tiling format guarantees linear filtering. The preview is display bytes.
    const VkImageUsageFlags storage           = VK_IMAGE_USAGE_STORAGE_BIT;
    const VkImageUsageFlags storageAndSampled = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    const struct
    {
        AllocatedImage*   image;
        VkFormat          format;
        VkImageUsageFlags usage;
    } images[] = {
        { &m_h0,           VK_FORMAT_R32G32_SFLOAT,       storage },
        { &m_spectrumA[0], VK_FORMAT_R32G32B32A32_SFLOAT, storage },
        { &m_spectrumA[1], VK_FORMAT_R32G32B32A32_SFLOAT, storage },
        { &m_spectrumB[0], VK_FORMAT_R32G32B32A32_SFLOAT, storage },
        { &m_spectrumB[1], VK_FORMAT_R32G32B32A32_SFLOAT, storage },
        { &m_displacement, VK_FORMAT_R16G16B16A16_SFLOAT, storageAndSampled },
        { &m_normals,      VK_FORMAT_R16G16B16A16_SFLOAT, storageAndSampled },
        { &m_preview,      VK_FORMAT_R8G8B8A8_UNORM,      storageAndSampled },
    };

    // Every image is first touched by a compute shader, in GENERAL: Chapter 20
    // section 4's helper moves each there once; Record moves the three that are
    // sampled out of GENERAL and back every frame (sections 6 and 10).
    for (const auto& entry : images)
    {
        *entry.image = createStorageImage(m_context.vulkan, entry.format, { FFT_SIZE, FFT_SIZE }, entry.usage);
        if (entry.image->image == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating an ocean image failed.");
        }
    }
    return InitializationResult::success();
}
```

`createStorageImage` leaves each of them in the layout `GENERAL`, ready for compute shaders.
The first five stay there for ever.

</details>

### Three sets

There are two kinds of sets. All of their bindings are storage images for compute shaders:

| Binding | FFT set 0 | FFT set 1 | Ocean set |
| --- | --- | --- | --- |
| 0 | `m_spectrumA[0]`, read | `m_spectrumA[1]`, read | `m_h0` |
| 1 | `m_spectrumB[0]`, read | `m_spectrumB[1]`, read | `m_spectrumA[0]` |
| 2 | `m_spectrumA[1]`, written | `m_spectrumA[0]`, written | `m_spectrumB[0]` |
| 3 | `m_spectrumB[1]`, written | `m_spectrumB[0]`, written | `m_displacement` |
| 4 | | | `m_normals` |
| 5 | | | `m_preview` |

**Work it out:** the FFT has 16 stages. The first one reads the copies `[0]`, with set 0,
and the next one uses set 1. Why is it enough if the ocean's set names only the copies
`[0]`?

<details>
<summary>Check your answer</summary>

The first stage writes into the copies `[1]`, the second back into `[0]`, and so on. After
an even number of stages the result is in `[0]` again. So whoever fills the FFT's input and
whoever reads its result both use `[0]`.

</details>

One thing has to be asked first. Vulkan 1.3 promises that a shader stage can have *four*
storage images. The FFT's sets have four. The ocean's has six. The limit is called
`maxPerStageDescriptorStorageImages`.

**Write `CreateDescriptors`.** If the device has too few, fail with a message. The rest is
Chapter 20, section 4 twice: `createDescriptorSets` for each of the two layouts. One array
of six bindings will do for both, for the FFT takes its first four,
`{ bindings.data(), 4 }`. Then write the table into the sets, 14 images. A small lambda with
a set, a binding and an image saves you a lot of lines.

<details>
<summary><code>CreateDescriptors</code></summary>

```cpp
InitializationResult OceanDemo::CreateDescriptors()
{
    // Six storage images are exposed to compute. The Vulkan 1.3 baseline guarantees
    // only four per stage, so this demo checks the selected device's larger budget.
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(m_context.vulkan.physicalDevice, &properties);
    if (properties.limits.maxPerStageDescriptorStorageImages < 6)
    {
        return InitializationResult::failure("The ocean needs six storage images per shader stage.");
    }

    // Every binding is a storage image, read or written by compute. The FFT's set
    // uses the first four bindings, the ocean's set all six.
    std::array<VkDescriptorSetLayoutBinding, 6> bindings{};
    for (uint32_t i = 0; i < bindings.size(); ++i)
    {
        bindings[i] = VkDescriptorSetLayoutBinding{
            .binding         = i,
            .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
            .descriptorCount = 1,
            .stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT,
        };
    }

    // Chapter 20 section 4's helper, once per layout. The FFT's two sets of the first
    // four bindings (a pool of 2 x 4 storage images), the ocean's one set of all six.
    if (!createDescriptorSets(m_context.vulkan, { bindings.data(), 4 }, m_fftSetLayout, m_fftPool, m_fftSets))
    {
        return InitializationResult::failure("Creating the FFT's descriptor sets failed.");
    }
    if (!createDescriptorSets(m_context.vulkan, bindings, m_oceanSetLayout, m_oceanPool, { &m_oceanSet, 1 }))
    {
        return InitializationResult::failure("Creating the ocean's descriptor set failed.");
    }

    // Every descriptor is a storage image in GENERAL; only the set, the binding,
    // and the image differ. The infos live until vkUpdateDescriptorSets returns.
    std::array<VkDescriptorImageInfo, 14> infos{};
    std::array<VkWriteDescriptorSet, 14>  writes{};
    uint32_t count = 0;
    const auto add = [&](VkDescriptorSet set, uint32_t binding, const AllocatedImage& image) {
        infos[count]  = VkDescriptorImageInfo{ .imageView = image.view, .imageLayout = VK_IMAGE_LAYOUT_GENERAL };
        writes[count] = VkWriteDescriptorSet{
            .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet          = set,
            .dstBinding      = binding,
            .descriptorCount = 1,
            .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
            .pImageInfo      = &infos[count],
        };
        ++count;
    };

    // FFT set s reads copy s of A and B and writes copy 1 - s: the ping-pong is
    // two sets built once, never an update per dispatch (Chapter 20 section 4).
    for (uint32_t s = 0; s < 2; ++s)
    {
        add(m_fftSets[s], 0, m_spectrumA[s]);
        add(m_fftSets[s], 1, m_spectrumB[s]);
        add(m_fftSets[s], 2, m_spectrumA[1 - s]);
        add(m_fftSets[s], 3, m_spectrumB[1 - s]);
    }
    add(m_oceanSet, 0, m_h0);
    add(m_oceanSet, 1, m_spectrumA[0]);   // the FFT's input, and its output (section 5)
    add(m_oceanSet, 2, m_spectrumB[0]);
    add(m_oceanSet, 3, m_displacement);
    add(m_oceanSet, 4, m_normals);
    add(m_oceanSet, 5, m_preview);
    vkUpdateDescriptorSets(m_context.vulkan.device, count, writes.data(), 0, nullptr);
    return InitializationResult::success();
}
```

</details>

`Setup` calls the two, after it has kept the context:

```cpp
    if (auto result = CreateImages(); !result)           { return result; }   // section 4
    if (auto result = CreateDescriptors(); !result)      { return result; }   // section 4
```

**Write `Teardown`.** It gives everything back, in the opposite order, and sets the handles
to null, so that the next `Setup` starts clean. (`destroyImage` does that for an image by
itself.)

<details>
<summary><code>Teardown</code>, so far</summary>

```cpp
void OceanDemo::Teardown()
{
    // Null handles are no-ops, so a Setup that failed halfway is safe, too.
    const VkDevice device = m_context.vulkan.device;
    vkDestroyDescriptorPool(device, m_oceanPool, nullptr);   // frees the ocean's set
    vkDestroyDescriptorPool(device, m_fftPool, nullptr);     // frees the FFT's two
    vkDestroyDescriptorSetLayout(device, m_oceanSetLayout, nullptr);
    vkDestroyDescriptorSetLayout(device, m_fftSetLayout, nullptr);

    AllocatedImage* images[] = { &m_preview, &m_normals, &m_displacement, &m_spectrumB[1], &m_spectrumB[0],
                                 &m_spectrumA[1], &m_spectrumA[0], &m_h0 };
    for (AllocatedImage* image : images)
    {
        destroyImage(m_context.vulkan, *image);
    }

    m_oceanPool      = m_fftPool = VK_NULL_HANDLE;
    m_oceanSetLayout = m_fftSetLayout = VK_NULL_HANDLE;
    m_oceanSet       = VK_NULL_HANDLE;
    m_fftSets        = {};
}
```

</details>

### Checkpoint 5: nothing to see

Build and run. The window is blue. Choose another demo and come back, then close the
program. **Validation must be silent** all the way. Eight images and three sets have been
made, never used, and given back.

---

## 5. The FFT pass

Each stage is one dispatch, over the whole image. It has to know two numbers: which stage it
is, and whether it works along the rows or along the columns. As in Chapter 20, both
languages read one header:

```c
/* Shaders/Ocean/OceanTypes.h - Chapter 29's C++/GLSL twins. GLSL includes it as
   "OceanTypes.h", C++ as "Ocean/OceanTypes.h". */
#ifndef PF_OCEAN_TYPES_H
#define PF_OCEAN_TYPES_H

#include "SharedShaderTypes.h"   /* the vec4 and uint aliases, on the C++ side */

/* Every compute pass is 8 x 8 (Chapter 20 section 3): local_size in GLSL, the
   groupCount divisor in C++. One number for both languages. */
#define OCEAN_GROUP_SIZE 8

#ifdef __cplusplus
    namespace pf::demos::ocean {
    using shared::vec4;
    using shared::uint;
#endif

/* The FFT pass's push constants (section 5). */
struct FftParameters
{
    uint stage;               /* 0 .. log2(N) - 1 */
    uint direction;           /* 0: along rows (x), 1: along columns (y) */
};

#ifdef __cplusplus
    static_assert(sizeof(FftParameters) == 8, "FftParameters layout drifted.");
    }
#endif

#endif
```

`OceanDemo.h` includes it as `"Ocean/OceanTypes.h"`.

`Shaders/Ocean/Ocean.glsl` is for everything that several of the ocean's shaders need. The
two functions that you know are the beginning:

```glsl
// Shaders/Ocean/Ocean.glsl - complex numbers and spectrum texels, for the ocean's shaders.
// An include, not a stage: no .comp in its name, so Chapter 06's glob skips it.
#ifndef PF_OCEAN_GLSL
#define PF_OCEAN_GLSL

const float PI = 3.14159265358979;

// A complex number is a vec2: x the real part, y the imaginary part.
// (a.x + i a.y)(b.x + i b.y), with i * i = -1.
vec2 complexMultiply(vec2 a, vec2 b)
{
    return vec2(a.x * b.x - a.y * b.y, a.x * b.y + a.y * b.x);
}

// e^(i angle) = cos(angle) + i sin(angle): the unit complex number at that angle.
vec2 complexExp(float angle)
{
    return vec2(cos(angle), sin(angle));
}

#endif
```

<a id="ch29-one-stage"></a>

### Attempt CH29-one-stage: a stage for the whole image

`Shaders/Ocean/FftStage.comp.glsl` begins like this:

```glsl
// Shaders/Ocean/FftStage.comp.glsl - one stage of the inverse FFT, along rows or
// columns, on both images at once (section 5).
#version 450
#extension GL_GOOGLE_include_directive : require
#include "OceanTypes.h"
#include "Ocean.glsl"

layout(local_size_x = OCEAN_GROUP_SIZE, local_size_y = OCEAN_GROUP_SIZE) in;

// Two complex numbers per texel (.xy and .zw), in two images: four transforms.
layout(set = 0, binding = 0, rgba32f) uniform readonly  image2D inputA;
layout(set = 0, binding = 1, rgba32f) uniform readonly  image2D inputB;
layout(set = 0, binding = 2, rgba32f) uniform writeonly image2D outputA;
layout(set = 0, binding = 3, rgba32f) uniform writeonly image2D outputB;

layout(push_constant) uniform PushConstants
{
    FftParameters fft;
};
```

Write the rest. You have the most difficult part of it already, from the gradient's window.
What is different:

- **One invocation is one place.** There is no loop over `i` any more. `i` is the
  invocation's own place along the line that is being transformed: along x when `direction`
  is 0, along y when it is 1. The other coordinate says which row or column it is.
- **Every texel holds two complex numbers**, in `.xy` and `.zw`, and there are two images.
  So one invocation does four butterflies, all with the same `top`, `bottom` and `w`.
- *N* is the size of the image, and log2 *N* is `findMSB(n)`, the number of the highest bit.

**Acceptance:** it compiles. Whether it is right, checkpoints 7 and 8 show.

**Transfer:** somebody transforms the columns first and then the rows. What is different in
the result?

<details>
<summary>Hint 1: from two places to two texels</summary>

Along a row the upper number is at `ivec2(top, texel.y)`, along a column at `ivec2(texel.x, top)`.

</details>

<details>
<summary>Hint 2: one turn for two numbers</summary>

`complexMultiply(w, pair.xy)` and `complexMultiply(w, pair.zw)`, together in one `vec4`.
That deserves a small function.

</details>

<details>
<summary>Hint 3: the first line of <code>main</code></summary>

The question of every compute shader: is there a texel for me? With 256 texels and groups of
8 there always is. But the size is a number in the header, and somebody may change it.

</details>

<details>
<summary>Worked solution: the rest of <code>FftStage.comp.glsl</code></summary>

```glsl
// The lowest `bits` bits of value, in reverse order: 3 bits of 001 is 100.
int reverseBits(int value, int bits)
{
    return int(bitfieldReverse(uint(value)) >> uint(32 - bits));
}

// w times each of the two complex numbers in a texel.
vec4 twiddleBoth(vec2 w, vec4 pair)
{
    return vec4(complexMultiply(w, pair.xy), complexMultiply(w, pair.zw));
}

void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    int   n     = imageSize(inputA).x;   // N: the images are square
    if (texel.x >= n || texel.y >= n) { return; }

    // Rows first, then columns: i is this output's place along the line being transformed.
    int i = (fft.direction == 0u) ? texel.x : texel.y;

    // The butterfly (section 2): groups of 2 * span entries, each output is
    // top + w * bottom, where top and bottom are span apart.
    int span  = 1 << fft.stage;
    int group = 2 * span;
    int j     = i % group;                  // place inside the group
    int top   = (j < span) ? i : i - span;
    int bottom = top + span;
    if (fft.stage == 0u)
    {
        // Stage 0 reads in bit-reversed order, so the last stage writes in natural order.
        int bits = findMSB(n);              // log2(N)
        top    = reverseBits(top, bits);
        bottom = reverseBits(bottom, bits);
    }

    // The twiddle: e^(+2 pi i j / group). The plus sign makes it the inverse transform.
    vec2 w = complexExp(2.0 * PI * float(j) / float(group));

    ivec2 topTexel    = (fft.direction == 0u) ? ivec2(top, texel.y)    : ivec2(texel.x, top);
    ivec2 bottomTexel = (fft.direction == 0u) ? ivec2(bottom, texel.y) : ivec2(texel.x, bottom);

    imageStore(outputA, texel, imageLoad(inputA, topTexel) + twiddleBoth(w, imageLoad(inputA, bottomTexel)));
    imageStore(outputB, texel, imageLoad(inputB, topTexel) + twiddleBoth(w, imageLoad(inputB, bottomTexel)));
}
```

**The transfer.** Nothing. Each wave turns with x and with y, and the order of two turns
does not matter.

</details>

<details>
<summary>Is the cosine exact enough?</summary>

Vulkan promises little here. `sin` and `cos` may be wrong by 1/2048, and only for angles
between −π and π is even that promised, while the angles of the twiddles go up to 2π. That
would be no better than a 16-bit number. Graphics cards are much better than they have to
be, so this shader is fine. An FFT that has to be exact on every device takes its twiddles
from a table that the CPU has made.

</details>

### The pipeline, and a table that grows

The header gets:

```cpp
    // OceanDemo.h, private (section 5).
    InitializationResult CreateComputePipelines();   // section 5, grown in 6-9
    void RecordFft(VkCommandBuffer commandBuffer);   // section 5

    // Sections 5-9: the compute passes.
    VkPipelineLayout m_fftLayout        = VK_NULL_HANDLE;
    VkPipeline       m_fftPipeline      = VK_NULL_HANDLE;   // section 5
```

**Write `CreateComputePipelines`:** a layout with the FFT's set and 8 bytes of push
constants for the compute stage, and then a table of passes, with a loop over it that calls
`createComputePipeline`. The table has one row now, and will have six.

<details>
<summary><code>CreateComputePipelines</code></summary>

```cpp
InitializationResult OceanDemo::CreateComputePipelines()
{
    // Two layouts. The FFT binds its own set and pushes 8 bytes; every other
    // pass binds the ocean's set and pushes OceanParameters.
    const VkPushConstantRange fftRange{
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        .offset     = 0,
        .size       = sizeof(FftParameters),
    };
    const VkPipelineLayoutCreateInfo fftLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &m_fftSetLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &fftRange,
    };
    VkPipelineLayout createdFftLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &fftLayoutInfo, nullptr, &createdFftLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the FFT.");
    }
    m_fftLayout = createdFftLayout;

    const struct
    {
        VkPipeline*      pipeline;
        const char*      shader;
        VkPipelineLayout layout;
    } passes[] = {
        { &m_fftPipeline,      "Ocean/FftStage.comp.spv",      m_fftLayout },     // section 5
    };
    for (const auto& pass : passes)
    {
        *pass.pipeline = createComputePipeline(m_context.vulkan.device, m_context.pipelineCache,
                                               pass.shader, pass.layout);
        if (*pass.pipeline == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating an ocean compute pipeline failed.");
        }
    }
    return InitializationResult::success();
}
```

The comment already speaks of a second layout and of `OceanParameters`. Both come in section 6.

</details>

`Setup` calls it after `CreateDescriptors`:

```cpp
    if (auto result = CreateComputePipelines(); !result) { return result; }   // sections 5-9
```

<a id="ch29-ping-pong"></a>

### Attempt CH29-ping-pong: sixteen dispatches

Write `RecordFft`. First come the stages 0 to 7 along the rows, then the same along the
columns. Set 0 reads the copies `[0]` and writes `[1]`, and set 1 goes the other way.

Between the dispatches there must be a barrier. **Work it out** before you write it: stage 5
has written copy `[0]`. Who reads that, and who writes over it? So which two later stages
does this one barrier have to hold back, and what must its second half name?

**Acceptance:** Checkpoint 6 for the barrier, checkpoint 7 for the order.

**Transfer:** you make the image 512 × 512. How many stages are there, and in which copy is
the result?

<details>
<summary>Hint 1: what changes from stage to stage</summary>

The push constants, `stage` and `direction`, and the set. The pipeline stays the same.

</details>

<details>
<summary>Hint 2: two sets in turn</summary>

A number that is 0 and 1 in turn: `source = 1 - source`. It does not go back to 0 when the
columns begin.

</details>

<details>
<summary>Hint 3: the barrier</summary>

You have it since Chapter 20: `computeToComputeBarrier`. Look at which accesses it names.

</details>

<details>
<summary>Worked solution: <code>RecordFft</code></summary>

```cpp
void OceanDemo::RecordFft(VkCommandBuffer commandBuffer)
{
    const uint32_t groups = groupCount(FFT_SIZE, OCEAN_GROUP_SIZE);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_fftPipeline);

    uint32_t source = 0;   // which copy the next stage reads: m_fftSets[source]
    for (uint32_t direction = 0; direction < 2; ++direction)   // rows, then columns
    {
        for (uint32_t stage = 0; stage < FFT_STAGES; ++stage)
        {
            const FftParameters fft{ .stage = stage, .direction = direction };
            vkCmdPushConstants(commandBuffer, m_fftLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(fft), &fft);
            vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_fftLayout,
                                    0, 1, &m_fftSets[source], 0, nullptr);
            vkCmdDispatch(commandBuffer, groups, groups, 1);

            // The next stage reads what this one wrote, and overwrites what it read.
            computeToComputeBarrier(commandBuffer);
            source = 1 - source;
        }
    }
    // 2 x log2(N) stages is an even number: the result is back in copy 0.
}
```

Stage 6 *reads* what stage 5 has written. Stage 7 *writes over it*. So the barrier's second
half names both, storage read and storage write. The images stay in `GENERAL`, so there is
no layout to change.

**The transfer.** 9 stages in each direction, 18 in all. That is an even number again, as it
is for every size, because the columns take as many as the rows. So the result is always in
copy `[0]`.

</details>

`Record` calls it, first of all, before the scene is cleared:

```cpp
    RecordFft(commandBuffer);   // section 5
```

and `Teardown` gives the pipeline and its layout back, before the pools:

```cpp
    VkPipeline* pipelines[] = { &m_fftPipeline };
    for (VkPipeline* pipeline : pipelines)
    {
        vkDestroyPipeline(device, *pipeline, nullptr);
        *pipeline = VK_NULL_HANDLE;
    }
    vkDestroyPipelineLayout(device, m_fftLayout, nullptr);
    m_fftLayout = VK_NULL_HANDLE;
```

### Checkpoint 6: a line in the log

Run `GenerateProjects.bat`, build and run. The window is still blue. But in every frame two
images full of garbage go through 16 stages, for nobody has filled them yet. The log stays
silent.

**Try two things**, and predict each:

1. Take the barrier out of the loop.
2. Put it back. In `computeToComputeBarrier` leave out
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` in the *second* half, so that it names only the
   read. (Before you predict, look at the last row of the table in Chapter 20, section 5.)

<details>
<summary>What the log says</summary>

1. `SYNC-HAZARD-READ-AFTER-WRITE` at a `vkCmdDispatch`: a stage reads what the stage before
   may still be writing. The other way round, `WRITE-AFTER-READ`, is reported as well.
2. Nothing. And yet it is wrong. Stage 7 writes over what stage 5 has written. It still
   waits until that is *finished*, for the two stages in the barrier say so. But nothing
   makes it *visible* to a later write any more. Between the two stands stage 6, which reads
   the same image, and the layer takes that for enough. The specification does not.

So here a silent log is no proof. You have to know the second half of this barrier from
Chapter 4's three questions. Put it back.

</details>

---

## 6. Seeing it: a test wave, the sign, and a preview

A transform that runs proves nothing. So give it one wave that you know, and look at what
every stage makes of it.

### One wave in

The waves lie in the image with wave 0 in the *middle*. Texel (n, m) holds the wave that
turns *n* − *N*/2 times from left to right and *m* − *N*/2 times from top to bottom. That is
only a habit, but a good one: the long waves, which have few turns, are the important ones,
and in the middle of the picture you will see them.

**Work it out**, for 256 × 256:

1. In which texel is the wave (3, 0)? And its mirror wave, (−3, 0)?
2. Which formula gives the texel of the mirror wave for any texel (n, m)? What does it give
   for n = 0?

<details>
<summary>Check your answers</summary>

1. (131, 128), and (125, 128).
2. (*N* − n, *N* − m). For n = 0 that would be 256, one past the end. Texel 0 holds the wave
   −128. Its mirror is +128, and as in section 2 that is the same wave. So it is texel 0
   again, and `%` takes care of it.

</details>

This goes into `Ocean.glsl`, before the `#endif`:

```glsl
// The spectrum is centred: texel (N/2, N/2) holds wave number 0. The texel
// holding the mirror wave, -k, is the texel reflected through it.
ivec2 mirrorTexel(ivec2 texel, int n)
{
    return (ivec2(n) - texel) % n;
}
```

All passes but the FFT share one struct of push constants. It is small for now, and grows in
section 7. In `OceanTypes.h`, below `OCEAN_GROUP_SIZE`:

```c
/* OceanParameters::view - what the panel's preview shows. */
#define OCEAN_VIEW_FFT_REAL      0u   /* section 6: the FFT's first output, real part */
#define OCEAN_VIEW_FFT_IMAGINARY 1u   /* ...and its imaginary part */

/* OceanParameters::flags */
#define OCEAN_FLAG_TEST_MIRROR 1u     /* section 6: the test wave gets its mirror at -k */
```

and below `FftParameters`:

```c
/* The push constants of every pass but the FFT. For now these five. */
struct OceanParameters
{
    float previewGain;        /* brightness of the panel's preview */
    uint  view;               /* OCEAN_VIEW_* */
    uint  flags;              /* OCEAN_FLAG_* */
    int   testWaveX;          /* the test wave: waves across the patch in x */
    int   testWaveZ;          /* ...and in z */
};
```

**Write `Shaders/Ocean/FftTestWave.comp.glsl`.** It fills A and B with zeros, and writes one
number 1 into the texel of the wave (`testWaveX`, `testWaveZ`), as A's first complex number.
If `OCEAN_FLAG_TEST_MIRROR` is set, its mirror texel gets the conjugate of that. A is at
binding 1 of the ocean's set, B at binding 2.

<details>
<summary><code>FftTestWave.comp.glsl</code></summary>

```glsl
// Shaders/Ocean/FftTestWave.comp.glsl - Part 1's input: one wave, and if asked
// its mirror, in an otherwise empty spectrum (section 6).
#version 450
#extension GL_GOOGLE_include_directive : require
#include "OceanTypes.h"
#include "Ocean.glsl"

layout(local_size_x = OCEAN_GROUP_SIZE, local_size_y = OCEAN_GROUP_SIZE) in;

layout(set = 0, binding = 1, rgba32f) uniform writeonly image2D spectrumA;
layout(set = 0, binding = 2, rgba32f) uniform writeonly image2D spectrumB;

layout(push_constant) uniform PushConstants
{
    OceanParameters parameters;
};

void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    int   n     = imageSize(spectrumA).x;
    if (texel.x >= n || texel.y >= n) { return; }

    // Wave number (x, z) lives at texel (N/2 + x, N/2 + z): the spectrum is centred.
    ivec2 wave = ivec2(parameters.testWaveX, parameters.testWaveZ) + n / 2;

    // Amplitude 1, phase 0: the complex number 1 + 0i. Its mirror gets the
    // conjugate of that, which is 1 again.
    vec2 value = vec2(0.0);
    if (texel == wave) { value += vec2(1.0, 0.0); }
    if ((parameters.flags & OCEAN_FLAG_TEST_MIRROR) != 0u && texel == mirrorTexel(wave, n))
    {
        value += vec2(1.0, 0.0);
    }

    // Only A's first complex number carries the wave; the other three transforms get zeros.
    imageStore(spectrumA, texel, vec4(value, 0.0, 0.0));
    imageStore(spectrumB, texel, vec4(0.0));
}
```

The conjugate of 1 is 1.

</details>

### A picture of an image

You cannot look at a 32-bit image. So one more pass turns numbers into colors, with the
colors that you know. It writes into `m_preview`. `Shaders/Ocean/OceanPreview.comp.glsl`:

```glsl
// Shaders/Ocean/OceanPreview.comp.glsl - turns one of the ocean's images into
// colors for the panel's preview (section 6; Part 2 adds views in sections 7 and 9).
#version 450
#extension GL_GOOGLE_include_directive : require
#include "OceanTypes.h"
#include "Ocean.glsl"

layout(local_size_x = OCEAN_GROUP_SIZE, local_size_y = OCEAN_GROUP_SIZE) in;

layout(set = 0, binding = 1, rgba32f) uniform readonly  image2D spectrumA;
layout(set = 0, binding = 5, rgba8)   uniform writeonly image2D preview;

layout(push_constant) uniform PushConstants
{
    OceanParameters parameters;
};

// Display values, not linear ones: ImGui shows the preview's bytes as they are
// (Chapter 08 section 4). Above zero is orange, below zero blue, zero black.
vec3 signedColor(float value)
{
    float t = clamp(value * parameters.previewGain, -1.0, 1.0);
    return t >= 0.0 ? t * vec3(1.0, 0.65, 0.2) : -t * vec3(0.25, 0.55, 1.0);
}

void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    if (any(greaterThanEqual(texel, imageSize(preview)))) { return; }

    vec3 color = vec3(0.0);
    switch (parameters.view)
    {
    case OCEAN_VIEW_FFT_REAL:   // amplitude 2 is full brightness
        color = signedColor(0.5 * imageLoad(spectrumA, texel).x);
        break;
    case OCEAN_VIEW_FFT_IMAGINARY:
        color = signedColor(0.5 * imageLoad(spectrumA, texel).y);
        break;
    }
    imageStore(preview, texel, vec4(color, 1.0));
}
```

`view` says which picture you want. There are two for now, and four more will come.
(`m_preview` is no `_SRGB` image. ImGui shows its bytes as they are, so the shader writes
display colors and not light.)

In C++ `OceanDemo.h` gets, above the class,

```cpp
// What the two panels edit. CPU state: it survives Teardown and Setup.
struct OceanSettings
{
    // Part 1: the test wave and the preview (section 6).
    int   testWaveX   = 3;                    // waves across one patch, in x
    int   testWaveZ   = 0;                    // ...and in z
    bool  testMirror  = false;                // add the mirror wave at -k
    int   view        = OCEAN_VIEW_FFT_REAL;  // what the preview shows
    float previewGain = 1.0f;                 // the preview's brightness
};
```

and in its private part

```cpp
    // OceanDemo.h, private (section 6).
    OceanParameters      PackParameters() const;     // section 6, grown in 7-10

    VkDescriptorSet  m_previewTexture   = VK_NULL_HANDLE;   // ImGui's name for m_preview
    VkPipelineLayout m_oceanLayout      = VK_NULL_HANDLE;
    VkPipeline       m_testWavePipeline = VK_NULL_HANDLE;   // section 6
    VkPipeline       m_previewPipeline  = VK_NULL_HANDLE;   // section 6

    // CPU state: survives Teardown, so switching back finds everything as it was.
    OceanSettings    m_settings;
```

In `CreateComputePipelines` there is a second layout now, for the ocean's set with
`OceanParameters`. **Write it** below the first one. The table gets two rows:

```cpp
        { &m_testWavePipeline, "Ocean/FftTestWave.comp.spv",   m_oceanLayout },   // section 6
        { &m_previewPipeline,  "Ocean/OceanPreview.comp.spv",  m_oceanLayout },   // section 6
```

<details>
<summary>The second layout</summary>

```cpp
    const VkPushConstantRange oceanRange{
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        .offset     = 0,
        .size       = sizeof(OceanParameters),
    };
    const VkPipelineLayoutCreateInfo oceanLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &m_oceanSetLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &oceanRange,
    };
    VkPipelineLayout createdOceanLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &oceanLayoutInfo, nullptr, &createdOceanLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the ocean.");
    }
    m_oceanLayout = createdOceanLayout;
```

</details>

`PackParameters` turns the settings into the struct for the shaders:

```cpp
OceanParameters OceanDemo::PackParameters() const
{
    uint32_t flags = 0;
    if (m_settings.testMirror)  { flags |= OCEAN_FLAG_TEST_MIRROR; }

    // In the order of the struct. What is not named here is zero.
    return OceanParameters{
        .previewGain   = m_settings.previewGain,
        .view          = static_cast<uint32_t>(m_settings.view),
        .flags         = flags,
        .testWaveX     = m_settings.testWaveX,
        .testWaveZ     = m_settings.testWaveZ,
    };
}
```

### Into the panel

`ImGui_ImplVulkan_AddTexture` (Chapter 7, section 2) makes a descriptor set of ImGui's own
for an image of yours, and `ImGui::Image` draws it. The layout that you name is the one that
the image will be in *when ImGui draws*. Last in `Setup`:

```cpp
    // ImGui draws the preview through a descriptor set of its own (Chapter 07
    // section 2), made for the layout the image will be in when ImGui draws it.
    m_previewTexture = ImGui_ImplVulkan_AddTexture(m_preview.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
```

And the panel, at the beginning of the namespace. Its place is on the right, below the list
of demos:

```cpp
// Section 6, grown in sections 7 and 9: the preview's choices, in OCEAN_VIEW_* order.
static const char* const VIEW_NAMES[] = {
    "FFT output, real part",
    "FFT output, imaginary part",
};

// Section 6. The preview, and Part 1's test wave. ImGui shows the image through
// the handle ImGui_ImplVulkan_AddTexture returned.
static void drawPreviewPanel(OceanSettings& settings, ImTextureID preview)
{
    ImGui::SetNextWindowPos(debug_panels::clampUiPosition(ImVec2(
        ImGui::GetIO().DisplaySize.x - debug_panels::uiPixels(290.0f),
        debug_panels::uiPixels(280.0f))), ImGuiCond_FirstUseEver);   // below the demo picker
    debug_panels::stopNextWindowAtScreenBottom();                              // taller than the room left
    if (ImGui::Begin("Ocean preview"))
    {
        ImGui::Combo("Show", &settings.view, VIEW_NAMES, IM_ARRAYSIZE(VIEW_NAMES));
        debug_panels::sliderFloat("Brightness", &settings.previewGain, 0.01f, 100.0f, "%.2f", ImGuiSliderFlags_Logarithmic);
        const float side = debug_panels::uiPixels(256.0f);
        ImGui::Image(preview, ImVec2(side, side));

        ImGui::SeparatorText("Test wave");
        ImGui::SliderInt("Waves in x", &settings.testWaveX, -16, 16);
        ImGui::SliderInt("Waves in z", &settings.testWaveZ, -16, 16);
        ImGui::Checkbox("Add its mirror at -k", &settings.testMirror);
    }
    ImGui::End();
}
```

```cpp
void OceanDemo::Update(const FrameInput& /*input*/)
{
    drawPreviewPanel(m_settings, reinterpret_cast<ImTextureID>(m_previewTexture));
}
```

(A `VkDescriptorSet` is a pointer, and ImGui wants a whole number. Hence the cast.)

**One thing for now:** let the panel choose how many of the sixteen stages run. Above `VIEW_NAMES`

```cpp
// For now: how many of the FFT's sixteen stages run.
static int stagesForNow = 16;
```

as the last line in the panel's `if`

```cpp
        ImGui::SliderInt("Stages", &stagesForNow, 0, 16);   // for now
```

and in `RecordFft`, as the first line in the inner loop

```cpp
            if (static_cast<int>(direction * FFT_STAGES + stage) >= stagesForNow) { return; }   // for now
```

### The frame

`Record` has to do these things, in this order: the test wave, the FFT, the preview, and
then the scene. **Work it out** before you write it:

1. The preview pass writes `m_preview`. Later in the same frame ImGui's fragment shader
   samples it. In the next frame the preview pass writes it again. Which two barriers does
   that take? Name stages, accesses and layouts.
2. In the next frame the test wave writes the copies `[0]`. Who has read them last, in
   *this* frame? What has to stand at the beginning of `Record`?
3. The ocean's set and the push constants are bound before the test wave. `RecordFft` binds
   another set and pushes 8 bytes, both with another layout. What does that mean for the
   preview pass?

<details>
<summary>Check your answers</summary>

1. Both are for the image `m_preview`:

| Barrier | What came before | What comes after | Layout |
| --- | --- | --- | --- |
| After the preview pass | `COMPUTE_SHADER`, storage write | `FRAGMENT_SHADER`, sampled read | `GENERAL` to `SHADER_READ_ONLY_OPTIMAL` |
| At the beginning of the next frame | `FRAGMENT_SHADER`, `NONE`: a read leaves nothing to make visible | `COMPUTE_SHADER`, storage write | `UNDEFINED` to `GENERAL`: every texel is written anew |

2. The preview pass. The frame before may still be running, so a `computeToComputeBarrier`
   has to stand first. It is the return trip of Chapter 20, section 5.
3. The ocean's set is no longer bound, and its push constants are gone. Both have to be
   bound once more after `RecordFft`.

</details>

**Write `Record`**, with `groupCount(FFT_SIZE, OCEAN_GROUP_SIZE)` in both directions for
each dispatch. The numbers in the solution's comments have gaps. Part 2 fills them.

<details>
<summary><code>Record</code>, at the end of Part 1</summary>

```cpp
InitializationResult OceanDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    const OceanParameters parameters    = PackParameters();
    const uint32_t        groups        = groupCount(FFT_SIZE, OCEAN_GROUP_SIZE);

    // 1. Return trips. Last frame's dispatches finish before this frame's write
    //    over what they read and wrote; the preview comes back from ImGui.
    computeToComputeBarrier(commandBuffer);
    transitionImage(commandBuffer, m_preview.image,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // Every pass but the FFT binds the ocean's set and reads OceanParameters.
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_oceanLayout,
                            0, 1, &m_oceanSet, 0, nullptr);
    vkCmdPushConstants(commandBuffer, m_oceanLayout, VK_SHADER_STAGE_COMPUTE_BIT,
                       0, sizeof(parameters), &parameters);

    // 3. The FFT's input: the test wave.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_testWavePipeline);
    vkCmdDispatch(commandBuffer, groups, groups, 1);
    computeToComputeBarrier(commandBuffer);

    // 4. Section 5: the inverse FFT.
    RecordFft(commandBuffer);

    // The FFT's layout is not the ocean's, so its binds displaced the ocean's set
    // and push constants: bind them again.
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_oceanLayout,
                            0, 1, &m_oceanSet, 0, nullptr);
    vkCmdPushConstants(commandBuffer, m_oceanLayout, VK_SHADER_STAGE_COMPUTE_BIT,
                       0, sizeof(parameters), &parameters);

    // 6. The panel's picture.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_previewPipeline);
    vkCmdDispatch(commandBuffer, groups, groups, 1);

    // 7. Hand the preview to ImGui's fragment shader.
    transitionImage(commandBuffer, m_preview.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);

    const VkClearColorValue sky{ { 0.41f, 0.60f, 0.80f, 1.0f } };   // linear
    beginScenePass(commandBuffer, frame.targets, &sky);
    endScenePass(commandBuffer);
    handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

</details>

**And `Teardown`:** ImGui gets its set back first, with `ImGui_ImplVulkan_RemoveTexture`.
Two pipelines join the list, and the second layout goes with the first.

<details>
<summary><code>Teardown</code>, at the end of Part 1</summary>

```cpp
void OceanDemo::Teardown()
{
    // Chapter 09 waited for the device. Reverse order of Setup; null handles are
    // no-ops, so a partial Setup is safe. The CPU state is kept.
    if (m_previewTexture != VK_NULL_HANDLE)
    {
        ImGui_ImplVulkan_RemoveTexture(m_previewTexture);
        m_previewTexture = VK_NULL_HANDLE;
    }

    const VkDevice device = m_context.vulkan.device;
    VkPipeline* pipelines[] = { &m_previewPipeline, &m_testWavePipeline, &m_fftPipeline };
    for (VkPipeline* pipeline : pipelines)
    {
        vkDestroyPipeline(device, *pipeline, nullptr);
        *pipeline = VK_NULL_HANDLE;
    }
    vkDestroyPipelineLayout(device, m_oceanLayout, nullptr);
    vkDestroyPipelineLayout(device, m_fftLayout, nullptr);
    vkDestroyDescriptorPool(device, m_oceanPool, nullptr);   // frees the ocean's set
    vkDestroyDescriptorPool(device, m_fftPool, nullptr);     // frees the FFT's two
    vkDestroyDescriptorSetLayout(device, m_oceanSetLayout, nullptr);
    vkDestroyDescriptorSetLayout(device, m_fftSetLayout, nullptr);

    AllocatedImage* images[] = { &m_preview, &m_normals, &m_displacement, &m_spectrumB[1], &m_spectrumB[0],
                                 &m_spectrumA[1], &m_spectrumA[0], &m_h0 };
    for (AllocatedImage* image : images)
    {
        destroyImage(m_context.vulkan, *image);   // null handles: no-op
    }

    m_oceanLayout    = m_fftLayout = VK_NULL_HANDLE;
    m_oceanPool      = m_fftPool = VK_NULL_HANDLE;
    m_oceanSetLayout = m_fftSetLayout = VK_NULL_HANDLE;
    m_oceanSet       = VK_NULL_HANDLE;
    m_fftSets        = {};
}
```

</details>

### Checkpoint 7: what sixteen stages do to a dot

Run `GenerateProjects.bat`, build, and start with `--demo Ocean`. The picture in the panel
has one pixel for each texel, or more if your interface is scaled. If that is too small to
see a single texel, write `uiPixels(512.0f)` for now, and drag the window to the left and
up.

Set **Stages** to 0 and look for the dot. Then **predict**: what will the picture be after
2, 4 and 8 stages? What after 10, 12 and 16? Drag slowly.

<details>
<summary>What you see</summary>

- **0:** one dot, three texels to the right of the middle. That is your spectrum: the wave
  (3, 0), and nothing else.
- **2:** four texels in the same row, but far to the right, from column 192 on. Column 131
  is 1000 0011, and read backwards that is 1100 0001, or 193. The first stage has fetched
  the dot to its sorted place.
- **4, 6, 8:** 16 texels, 64, and then the whole row, 256. Each stage doubles the length, as
  in the gradient's window.
- **10, 12, 14:** now the columns. The row is copied to the four topmost rows, then 16, then 64.
- **16:** the whole square is full.

</details>

Two things are odd. **Work out** the first one:

1. With 1, 3, 5, … stages the picture is the same as with one stage less. Why?
2. With all 16 there are six wide bands, but none of them is orange or blue. Turn the
   brightness up, and look closely. Every second texel is orange, and those between them are
   blue, like a checkerboard.

<details>
<summary>The first one</summary>

After an odd number of stages the newest numbers are in the copy `[1]`. The preview looks at
the copy `[0]`, always. So it shows what was there before the last stage. Validation has no
word for that: both copies may be read. If a picture of yours is one step behind one day, or
never changes, look at the ping-pong.

</details>

<a id="ch29-centring-sign"></a>

### Attempt CH29-centring-sign: every second texel is upside down

The second one is your work. There are three waves in the picture, and nearly all is right.
But half of the values have the wrong sign.

- The transform of section 2 takes the number in place *n* for wave *n*. But in the image,
  place *n* holds the wave *n* − *N*/2.
- Take *N* = 4 and only wave 1. In which place is its 1, when wave 0 is in place 2?
  Transform that list on paper.
- Compare the four numbers with what wave 1 *should* give, `[1, i, −1, −i]`. What must each
  of the four be multiplied with?
- What does that make in two dimensions?

Write the answer as a function in `Ocean.glsl`, and use it in both cases of the preview:

```glsl
// What a texel of the FFT's output has to be multiplied with: 1.0 or -1.0.
float centringSign(ivec2 texel, uint flags);
```

If the flag `OCEAN_FLAG_NO_SIGN_FIX` is set, it gives 1.0, so that you can bring the fault
back with a click. The flag is the number `2u`. In C++ it has a setting, `bool skipSignFix`,
a line in `PackParameters`, and a checkbox, "Skip the sign fix".

**Acceptance:** Checkpoint 8.

**Transfer:** you could also have kept the waves in the transform's own order, with wave 0
in the corner. Then nothing would have to be repaired. What would you have to do instead, to
get a picture of the spectrum with the long waves in the middle?

<details>
<summary>Hint 1: the list</summary>

Wave 1 is in place 3: `[0, 0, 0, 1]`. Wave 3 is wave −1, and it turns backwards.

</details>

<details>
<summary>Hint 2: the comparison</summary>

`[1, −i, −1, i]` is what you get, and `[1, i, −1, −i]` is what you want. The first and the
third are right.

</details>

<details>
<summary>Hint 3: the second direction</summary>

Along y the same happens again. Two wrong signs make a right one. So it depends on x + y,
and on whether that is even.

</details>

<details>
<summary>Worked solution: <code>centringSign</code></summary>

A wave that is *N*/2 places too high makes *N*/2 turns too many on its way across the patch.
That is half a turn more from place to place. So at every second place it points the wrong
way, and the factor is 1, −1, 1, −1, ….

```c
#define OCEAN_FLAG_NO_SIGN_FIX 2u     /* section 6: skip the (-1)^(x+y), to see what it fixes */
```

```glsl
// (-1)^(x + y): what turns a plain inverse FFT of a centred spectrum into the
// right answer (section 6). OCEAN_FLAG_NO_SIGN_FIX turns it off, to show why.
float centringSign(ivec2 texel, uint flags)
{
    if ((flags & OCEAN_FLAG_NO_SIGN_FIX) != 0u) { return 1.0; }
    return ((texel.x + texel.y) & 1) == 0 ? 1.0 : -1.0;
}
```

In `OceanPreview.comp.glsl`:

```glsl
    case OCEAN_VIEW_FFT_REAL:   // amplitude 2 is full brightness
        color = signedColor(0.5 * centringSign(texel, parameters.flags) * imageLoad(spectrumA, texel).x);
        break;
    case OCEAN_VIEW_FFT_IMAGINARY:
        color = signedColor(0.5 * centringSign(texel, parameters.flags) * imageLoad(spectrumA, texel).y);
```

In `OceanSettings`, after `testMirror`; in `PackParameters`; and in the panel, after the
mirror's checkbox:

```cpp
    bool  skipSignFix = false;              // see what the (-1)^(x+y) fixes
```

```cpp
    if (m_settings.skipSignFix) { flags |= OCEAN_FLAG_NO_SIGN_FIX; }
```

```cpp
        ImGui::Checkbox("Skip the sign fix", &settings.skipSignFix);
```

**The transfer.** Move the *picture* and not the numbers: the preview would read the texel
that is half an image further on, in x and in y, with `%`. Both ways are in use. Here the
waves stay in the middle, because then the wave vector of a texel is simply its distance
from the middle (section 7).

</details>

Take the three pieces with `stagesForNow` out again.

<a id="ocean-fft-checkpoint"></a>

### Checkpoint 8: bands that you can predict

Build. Every line of this list is something from section 2. So **predict** each one first:

1. "FFT output, real part", three waves in x, none in z.
2. The same with "imaginary part".
3. "Add its mirror at -k", and both parts again.
4. No waves in x, 2 in z. Then 3 in x and 2 in z.
5. "Skip the sign fix".

<details>
<summary>What you see</summary>

1. Three orange and three blue bands, upright. At the left edge is orange, the middle of a crest.
2. The same bands, a quarter of a wave further to the right, and black at the left edge. The
   two pictures together are `[1, i, −1, −i]`, with 256 places in place of 4.
3. The real part is twice as bright. The imaginary part is black, everywhere: `[2, 0, −2, 0]`.
4. Two orange and two blue bands, lying down. Then stripes that lean like a slash. If you go
   from left to right, you cross three of them, and from top to bottom two. They stand at a
   right angle to the wave vector.
5. The checkerboard is back.

If the bands are in the wrong place, or if the mirror does not make the imaginary part
black, something in `FftStage.comp.glsl` is wrong. Put the slider for the stages back, and
it shows you where it begins. Go on only when all five are right: everything in Part 2 goes
through this shader.

</details>

---

Next in this chapter: [Part 2 — The ocean's maps](FFTOceanMaps.md).
