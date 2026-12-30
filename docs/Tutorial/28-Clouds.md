# 28 — Clouds

**Chapter 28's pages:** **1. Part 1 — Light through a layer** · [2. Part 2 — Shape](CloudsShape.md) · [3.
Parts 3 and 4 — Light, finished, and cost](CloudsTheLightAndTheCost.md).

**Goal:** clouds in the sky of every demo that has one: a few heaps on a fine day, a sky full of
them, or a grey lid. The sun lights them, the wind carries them along, and they change their
shape on the way. They are no pictures of clouds. They are a piece of air with a density at
every point, and a walk along each line of sight adds up the light that reaches your eye.
**Part 1** (sections 1–6) sends light through a plain slab of fog. **Part 2** (7–10) gives the fog
the shape of clouds. **Part 3** (11–12) finds the light that is still missing. **Part 4** (13–14)
looks at the price.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, in section 1 | A layer in the sky's own shader | A ceiling of squares, 1,500 m above you |
| 2, end of section 2 | How much light gets through fog | A grey slab, as bright as you have worked out before |
| 3, in section 3 | A walk along the line of sight | The slab glows |
| 4, end of section 3 | A place without fog, and a cure for rings | You look up a shaft |
| 5, in section 4 | A class for the clouds, and its draw | A green sky |
| [6, end of section 4](#clouds-cube-checkpoint) | A cube image | A red sky |
| 7, in section 5 | A compute shader that fills the cube | The shaft again |
| 8, in section 5 | The settings, and where you are | The shaft moves when you fly |
| [9, end of section 5](#clouds-known-answer) | The panel | The number of checkpoint 2, from another road |
| [10, end of section 6](#clouds-layer-checkpoint) | The sun and the sky, inside the fog | A halo around the sun, and blue shade |
| 11 to 19, [Part 2](CloudsShape.md#clouds-shape) | Noise in three dimensions, a map of the weather, the wind | Clouds |
| 20 and 21, [Part 3](CloudsTheLightAndTheCost.md#clouds-light) | Light that has bounced many times; the horizon | White clouds |
| 22 to 24, [Part 4](CloudsTheLightAndTheCost.md#clouds-cost) | Work spread over several frames, and a clock | What a sky full of clouds costs |

**ROADMAP:** step 21+. The clouds are no demo of their own. They belong to Chapter 23's sky, so
every demo that shows the sky shows them, too.

**Module:** a class `Clouds` in `Source/PillowFort/VulkanGraphics/` (`pf::vulkan_graphics`), of
which every `Sky` owns one, and beside it `CloudSettings`, which `SkySettings` carries. The
shaders are in `Shaders/Clouds/`, and `CloudTypes.h` is in `Shaders/Include/`.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter) lists what is taught here: how much light gets through fog (section
2), a march as a sum (3), which way a droplet sends light (6), noise in three dimensions (7), a
density out of noise (9), light that bounces many times (11), and an average over time (13). You
need `e^x` and `log2` as buttons on a calculator.

**Prerequisites:** Chapter 24, built and running. You can come straight from there: the grass of
Chapters 25 to 27 is optional. From earlier chapters:

- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer): the three questions behind a barrier.
- Chapter 15, sections [5](15-Materials-And-Textures.md#5-textures-on-the-gpu) (mip levels, and making them with blits) and [9](MaterialsShadingAndTangents.md#9-shading-three-brdfs-side-by-side) (radiance
  and irradiance).
- Chapter 16, sections [2](16-Lights.md#2-light-units-and-lights-as-scene-data) (solid angles), [5](16-Lights.md#5-forward-shading-one-loop-over-the-lights) (`smoothstep`) and [6](16-Lights.md#6-exposure-and-the-tone-curve) (exposure and the tone curve).
- [Chapter 19, section 4](19-Instancing-And-Indirect.md#4-one-vertex-buffer-for-every-mesh): `memoryBarrier`.
- Chapter 20, sections [2](20-Compute-Fundamentals.md#2-the-compute-pipeline) to [5](20-Compute-Fundamentals.md#5-barriers-between-dispatches) and [7](20-Compute-Fundamentals.md#7-compute-to-graphics): compute pipelines, `groupCount`, storage images,
  `createDescriptorSets`, and barriers around a dispatch.
- Chapter 21, sections [3](21-GPU-Particles.md#3-the-passes) (random numbers in a shader, and directions spread evenly over a
  ball) and [5](21-GPU-Particles.md#5-drawing-the-particles) (premultiplied alpha).
- Chapter 23, sections [1](23-The-Sky.md#1-what-a-sky-is-light-that-arrives-from-a-direction) (a direction for each pixel), [2](23-The-Sky.md#2-cube-maps-six-faces-one-direction) and [3](23-The-Sky.md#3-the-cube-on-the-gpu) (a cube, and a compute
  shader that fills it), [6](23-The-Sky.md#6-a-sky-computed-from-the-sun) (the sun's disk), [7](23-The-Sky.md#7-behind-everything-update-and-draw) (its two barriers) and [8](23-The-Sky.md#8-one-setting-and-the-first-demo) (its settings).
- [Chapter 24, section 9](24-Image-Based-Lighting.md#9-both-paths-dome-lights-and-the-cost): `GpuTimestamps`.
- For section 7 only: [Chapter 27, section 2](27-Grass-Look.md#2-wind), its box on gradient noise and the example after it.
  You do not need the grass for that.

Sections 4, 5, 7 and 8 add files, so rerun `GenerateProjects.bat` there.

**For every run of this chapter** take the USD viewer with `Basics.usda`, the scene with
which it starts. In the "Tone mapping" window leave **Curve** on "Raw (clamp)" and
**Exposure (stops)** at 0: then the screen shows the numbers of the shader as they are. Open
**Sky** there, and set **Mode** to "Sun sky". In the "Camera" window choose **Fly**. Then
hold the right mouse button to look around, and fly with W, A, S and D. Shift makes it four
times as fast. The program forgets all of this when it ends, so do it again after each
start.

---

## Where this is going

A cloud is a piece of air full of tiny drops of water. It has no surface. Light goes in, bounces
from drop to drop, and comes out somewhere else: a little of it straight toward you, and most of
it elsewhere. What you see of a cloud is the sum of all the light that your line of sight
collects on its way through.

So that is what the shader works out. For every direction it walks along the line in steps. At
each step it asks how dense the cloud is there and how much sunlight gets to that place, and it
adds up what comes toward the eye:

![The cloud layer lies between 1500 m and 4000 m. From the eye, one ray leaves through each texel of a cube face and is marched in steps from where it enters the layer to where it leaves. At each step: how dense is the cloud here, how much sun gets in, and how much of that leaves toward the eye.](images/rays-through-the-cloud-layer.svg)

> **Jump:** until now light went through empty space from one surface to the next, and every
> shader worked out something *at* a surface: a material, a light, a shadow. A cloud has no
> surface. Light changes at every point of the way, a little at a time. So "how bright is this
> pixel?" becomes "add up the light of every point along this pixel's line, each one dimmed by
> what lies in front of it".

<details>
<summary>The files of this chapter, and where each is written</summary>

| File | What is in it | Section |
| --- | --- | --- |
| `Shaders/Sky/Sky.frag.glsl` | the first clouds, for a while | 1–3 |
| `VulkanGraphics/Clouds.h`, `Clouds.cpp` | the class | 4, 5, 7–10, 13, 14 |
| `Shaders/Clouds/Clouds.frag.glsl` | puts the clouds over the sky | 4 |
| `Shaders/Include/CloudTypes.h` | sizes, and what the march gets as push constants | 4, 5 |
| `Shaders/Clouds/CloudMarch.comp.glsl` | the walk through the clouds; its functions in order are in the [appendix](CloudsTheLightAndTheCost.md#appendix--cloudmarchcompglsl-in-file-order) | 3–13 |
| `VulkanGraphics/CloudSettings.h`, `CloudSettings.cpp` | what a person can change, and the panel | 5, and most later ones |
| `VulkanGraphics/Sky`, `SkySettings` | own the clouds and hand them what they need | 4, 5, 12, 13 |
| every demo with a sky | the camera's place and the time | 5 |
| `Shaders/Clouds/CloudNoise.glsl` | noise that repeats without a seam | 7 |
| `CloudShapeNoise.comp.glsl`, `CloudDetailNoise.comp.glsl`, `CloudWeather.comp.glsl` | fill three images with it, once | 7, 8 |

</details>

---

<a id="clouds-layer"></a>

# Part 1 — Light through a layer (sections 1–6)

Part 1 builds everything except the shape. Its cloud is the simplest one there is: a slab of fog
between two heights, the same everywhere. You can work out on paper what it has to look like, so
every mistake shows. Part 2 then gives it a shape.

## 1. Where the clouds are drawn

The base of a fair-weather cloud is about 1,500 m above the ground. Put a flat layer there first.

**Work it out:** you look 30° up. How far away does your line of sight meet the layer? And in
which direction and how far must you walk, to stand right below that place?

<details>
<summary>Check your answer</summary>

A direction of length 1 that points 30° up has a `y` of sin 30° = 0.5. So the line climbs half a
metre with every metre, and it meets the layer after 1,500 / 0.5 = 3,000 m. In general that is
1,500 / `direction.y`.

The place below it is `direction.xz` times the same number. Here that is 0.87 × 3,000 = 2,600 m
straight ahead.

</details>

That is enough for a first layer. The quickest place for it is a shader that knows the direction
of every pixel already: the sky's own. **For now** put this function into `Sky.frag.glsl`, above
`main`. It hangs a sheet of paper into the sky and paints squares of 1 km on it. Every second one
hides half of what is behind it:

```glsl
// For now, in the sky's own shader: a sheet of squares, 1,500 m above the eye.
vec4 cloudLayer(vec3 direction)
{
    if (direction.y < 0.001) { return vec4(0.0); }   // level, or down: this way never meets the layer

    float t       = 1500.0 / direction.y;                  // metres along the line of sight
    vec2  square  = floor(direction.xz * t / 1000.0);      // which square of 1 km it meets
    float opacity = mod(square.x + square.y, 2.0) * 0.5;   // every second one hides half of the sky
    return vec4(vec3(0.8) * opacity, opacity);             // premultiplied (Chapter 21, section 5)
}
```

In `main`, right after the line that adds the sun's disk (`radiance += disk * ...`), put the
sheet over the sky:

```glsl
    vec4 cloud = cloudLayer(direction);
    radiance   = cloud.rgb + radiance * (1.0 - cloud.a);
```

### Checkpoint 1: a ceiling

Build, run, and look up. White squares and blue ones hang above you. They get smaller and
smaller toward the horizon. Just above it they are narrower than a pixel, and there they
flicker when you turn.

If the squares cover the ground as well, the first line of the function is missing. If they do not
get smaller toward the horizon, the division by `direction.y` is.

Now hold Shift and D, and fly to the side for ten seconds. That is 200 m.

**Work it out:** by how many degrees should a square straight above you have moved? And what do
you see? Why?

<details>
<summary>Check your answers</summary>

By atan(200 / 1500) = 7.6°. That is a lot, fifteen times the width of the moon. But the squares do
not move at all.

The shader knows the direction of a pixel and nothing else, so it puts the sheet 1,500 m above
your eye wherever you are. Chapter 23's sky does the same, and there it is right, because the sky
is infinitely far away. Clouds are not. Section 5 tells them where you are.

</details>

### On the screen, or in a cube

There is a second thing in this shader to think about. It works out the clouds anew for every
pixel of every frame. For a sheet of paper that costs nothing. Later a single line of sight asks
hundreds of times how dense the cloud is. There are two ways to do that work:

- **On the screen.** A line for every pixel, or for every fourth one in each direction and the
  picture blown up afterwards. *Horizon Zero Dawn* marches only one pixel of sixteen in each frame,
  and finds the others in the frames before, moved to where they are now. That last part is
  *temporal reprojection*. It is what makes this way fast, and it is a project of its own.
- **In a cube around the eye.** The clouds become an image with one texel for each direction, like
  Chapter 23's sky, and then they are drawn like it, too.

**Work it out:** how many lines of sight does a window of 1600 × 1000 pixels need? How many has a
cube with faces of 256 × 256 texels? And how wide is one of these texels on your screen? (The
middle of a face is one unit away, and the face is two units wide. In a window 1,000 pixels high
the viewer's picture has 1,000 pixels for each radian, in its middle.)

<details>
<summary>Check your answers</summary>

1,600,000 against 393,216, a quarter. And the cube needs that many only when all of its faces are
new. With one face in each frame (section 13) it is 65,536.

A texel spans 2 / 256 of a radian, which is 0.45°. On your screen that is almost 8 pixels.

</details>

This chapter takes the cube. Its number of lines never changes, however large the window is. A
texel always looks the same way, so that an average over several frames is one line of code
(section 13). And others can read it, too: the sea of Chapter 30 mirrors the clouds.

It has its price:

- **Your eye has to stay below the clouds.** The cube shows the layer from below. Whoever wants to
  fly through clouds, or above them, has to march on the screen. When a camera climbs above the
  base, this chapter still draws what one sees from just below it.
- **The clouds are behind everything**, like the sky. A mountain that reaches into them would be
  drawn in front of clouds that should hide its top.
- **They are a little soft**, because of those 8 pixels. Clouds are soft anyway.

For now the sheet stays in the sky's shader. Sections 2 and 3 are about light, and there it is
quickly changed. Section 4 moves it into the cube.

## 2. Fog, measured

A sheet of paper is no cloud. Take a layer with a thickness: from 1,500 m up to 4,000 m, full of
fog.

Two words first. The **density** is how much stuff there is at a place: here, how many drops of
water. In this chapter it is a number from 0 to 1. 0 is clear air, and 1 is the thickest cloud
that we make. The **extinction**, written σ (sigma), says how much of the light a metre of it
takes out of its straight path. It belongs to the density: σ is the density times a number that
you set, and for our clouds that is 0.02 per metre.

Now take one metre of fog with σ = 0.02. It stops 2 % of the light that enters it. The next metre
stops 2 % again, but of what is *left*. Every metre takes the same share, and never the same
amount.

**Predict:** 100 metres of this fog take 2 % each. How much of the light is left behind them:
nothing, a tenth, or half?

<details>
<summary>Check your answer</summary>

0.98 times 0.98 times 0.98, a hundred times: 0.98¹⁰⁰ = 0.133. A little more than a tenth. It would
be nothing if every metre took 2 % of the light at the start.

</details>

What is left is called the **transmittance**, *T*. It runs from 1, everything gets through, to 0.
It halves, and then it halves again, like a sample that decays. The function that falls in this
way is $e^{-x}$, and with it the rule is

$$
T = e^{-\sigma d}
$$

for a way of *d* metres. This is the **Beer-Lambert law**. The 100 metres above come out at
$e^{-0.02 \times 100} = e^{-2}$ = 0.135. (Your 0.133 took steps of a whole metre. The law takes
infinitely small ones.)

**Work it out:** how much gets through 35 m of this fog, and how much through 1 km? And how far
does light go, on average, before it hits a drop?

<details>
<summary>Check your answers</summary>

$e^{-0.7}$ = 0.50, half of it. And $e^{-20}$, two parts in a billion: a cloud that is a kilometre
thick is a wall.

If a metre takes 0.02 of the light, it goes 1 / 0.02 = 50 m on average. This is the **mean free
path**, 1/σ.

</details>

The number in the exponent has a name of its own, too: σ*d* is the **optical depth** τ (tau). It
counts how many mean free paths deep you are. When the density changes on the way, cut the way
into pieces. The shares that get through multiply, so the optical depths *add*:

$$
T = e^{-\tau_1} \thinspace e^{-\tau_2} \thinspace e^{-\tau_3} \cdots = e^{-(\tau_1 + \tau_2 + \tau_3 + \cdots)}
$$

Half of this chapter is in that line: add up σ times length along the way, and take e to minus
the sum.

<details>
<summary>How dense are real clouds?</summary>

| What | σ, per metre | Mean free path |
| --- | --- | --- |
| Clear air, light haze | 0.0001 to 0.001 | 1 to 10 km |
| Thick fog | about 0.04 | 25 m |
| Stratus | 0.02 to 0.05 | 20 to 50 m |
| The core of a cumulus | 0.05 to 0.2 | 5 to 20 m |
| This chapter, at density 1 | 0.02 (the panel's default) | 50 m |

Our clouds are a little thinner than a real cumulus. Section 3 walks in steps of 40 m and
more, and when a step is much longer than the mean free path, the steps begin to show.

</details>

**Where does the light go?** It can be *absorbed*: then it is gone, and turns into heat. Or it is
*scattered*: it goes on in another direction. Soot absorbs, so smoke can be black. A drop of water
hardly ever does. Of the light that it stops, it swallows less than one part in a thousand. So in
a cloud all the light that is missing on one line turns up on another one. That is why clouds are
white, and why one number, σ, is enough for both.

<a id="ch28-a-layer-with-a-known-answer"></a>

### Attempt CH28-a-layer-with-a-known-answer: a slab of fog

Turn the sheet into the slab: fog with σ = 0.0004 per metre everywhere from 1,500 m to 4,000 m
above the eye. (That is fifty times thinner than a cloud, so that you can see through it.) It
takes light away and gives none back yet. Write `cloudLayer` anew; only its first line stays.

What it returns is premultiplied, as before: the light of the fog in `rgb`, and in `a` how much of
the sky it hides.

Before you run it, work out two brightnesses: straight up, and 30° above the horizon. Then turn
them into bytes. (Chapter 8, section 4 has the formula of the sRGB curve.)

**Acceptance:** the sky is dimmed, and most of all near the horizon. Then let the function return
the transmittance itself as an opaque grey, for one run. Straight up, the middle of the picture
has the byte that you have worked out. Take a screenshot and any color picker for that.

**Transfer:** make σ twice as large. What happens to the transmittance straight up, and why is it
the square of the old one?

<details>
<summary>Hint 1: how much fog?</summary>

How long is the way through the slab? Straight up it is 2,500 m. At 30° the line climbs only half
a metre with each metre.

</details>

<details>
<summary>Hint 2: from the way to the share</summary>

`exp(-sigma * path)` is the share that gets through. What the fog hides is the rest.

</details>

<details>
<summary>Hint 3: the return value</summary>

No light of its own: `rgb` is 0. And `a` is one minus the transmittance. To see the transmittance
as a grey, return it three times, with an `a` of 1.

</details>

<details>
<summary>Worked solution: the slab in three lines</summary>

```glsl
// For now, in the sky's own shader: fog from 1,500 m to 4,000 m above the eye.
const float EXTINCTION = 0.0004;   // per metre

vec4 cloudLayer(vec3 direction)
{
    if (direction.y < 0.001) { return vec4(0.0); }   // level, or down: this way never meets the layer

    float path          = (4000.0 - 1500.0) / direction.y;   // metres of fog on this line of sight
    float transmittance = exp(-EXTINCTION * path);
    return vec4(vec3(0.0), 1.0 - transmittance);             // it hides the rest, and gives no light yet
}
```

For the one run with the grey, the last line is
`return vec4(vec3(transmittance), 1.0);`.

Straight up the way is 2,500 m, and τ = 0.0004 × 2500 = 1. So *T* = $e^{-1}$ = 0.368, and the sRGB
curve makes the byte 163 of it. At 30° the way is twice as long: $e^{-2}$ = 0.135, byte 103.

**The transfer.** Twice σ is twice the optical depth, and $e^{-2\tau} = (e^{-\tau})^2$. The
second half of the fog takes the same share of the light as the first: 0.368 × 0.368 =
0.135, byte 103.

</details>

### Checkpoint 2: a grey filter

With the transmittance as a grey, straight up is 163, and it gets darker on all sides. Ten degrees
above the horizon the way through the fog is 14 km long, and nothing gets through any more.

Then let the function return the fog again. A dark filter lies over the sky. The sun's glow is grey
now, and in it you see the disk as a small white dot: a third of 40,000 is still white. And that is
what is wrong with this cloud: it takes light away, and none of it ever turns up again.

## 3. Marching a ray

The fog lets a share of the sky through. That is one half of what you see. The other half is the
light that the fog sends by itself: daylight that some drop on your line of sight has turned
toward you. The light of a drop far behind has to come through all the fog in front of it. So walk
away from the eye in steps, and at each step take the light that this slice sends, times the
transmittance of everything between it and you:

$$
L = \sum_{\text{steps } i} T_i \times \big(\text{the light that step } i \text{ sends toward the eye}\big)
$$

That is the whole **march**. *T* only ever gets smaller on the way out, so keep it as a product
that grows with each step.

> **Jump:** if you know integrals, this is one, ∫ *T*(s) σ(s) *S*(s) ds, cut into steps. If you
> do not, all you need is this: an integral is a sum of infinitely many thin slices, and a march is
> the same sum with a few dozen thick ones. Thick slices are cheap. The rest of this section makes
> them right.

### How much light does a step send?

Say that the light around the drops has the brightness *S*, for now the same from all sides. A
drop that stops light sends light on. So a slice that stops a lot also sends a lot, and the first
guess is this: a step of Δs metres has the optical depth σΔs, and it sends *S* × σΔs. Try it.

**Where does the walk begin and end?** In section 1 the layer was 1,500 m above your eye. In
general a line that climbs *d*<sub>y</sub> metres with each metre, from an eye at the height
*e*<sub>y</sub>, reaches the height *h* after

$$
t = \frac{h - e_y}{d_y}
$$

metres. With the two heights of the layer that is where it goes in and where it comes out. The
stretch between them is cut into 64 steps.

In `Sky.frag.glsl` **these lines take the place of** `EXTINCTION` and `cloudLayer`. The four
numbers of the layer are in a struct with the name `clouds`, because section 5 sends them from the
panel under that name, and then this function will not have to change:

```glsl
// For now: the numbers of the layer. Section 5 sends them, under the same names.
struct Layer
{
    float bottom;       // metres
    float top;
    float extinction;   // per metre, at density 1
    uint  steps;
};
const Layer clouds = Layer(1500.0, 4000.0, 0.0004, 64u);

// How much cloud there is at p, from 0 to 1.
float cloudDensity(vec3 p)
{
    return 1.0;   // for now: the same everywhere
}

// One line of sight through the layer. rgb: the light that reaches the eye from it; a: how much it hides.
vec4 marchClouds(vec3 direction)
{
    vec3 eye = vec3(0.0);   // for now: section 5 knows where you are

    // Section 3: where the ray is inside the layer. It climbs direction.y metres per metre travelled,
    // so it reaches an altitude h after (h - eye.y) / direction.y metres.
    float start = (clouds.bottom - eye.y) / direction.y;
    float end   = (clouds.top - eye.y) / direction.y;

    float stepLength = (end - start) / float(clouds.steps);
    float t          = start;

    vec3  light         = vec3(0.0);
    float transmittance = 1.0;
    for (uint i = 0u; i < clouds.steps; ++i, t += stepLength)
    {
        vec3  p       = eye + direction * t;
        float density = cloudDensity(p);
        if (density <= 0.0) { continue; }

        vec3 scattered = vec3(0.6);   // for now: section 6 lights the cloud

        // Section 3: your three lines.
    }

    return vec4(light, 1.0 - transmittance);
}
```

In `main` the call becomes

```glsl
    vec4 cloud = direction.y > 0.001 ? marchClouds(direction) : vec4(0.0);
```

**Write it:** the loop has a gap, and it takes three lines. `light` is the sum so far.
`transmittance` is the share that gets through everything in front of this step. Work out the
optical depth of the step, add its light, and make the step a part of what lies in front of the
next one. Does it matter which of the last two you do first?

<details>
<summary>Check your answer</summary>

```glsl
        float opticalDepth = density * clouds.extinction * stepLength;
        light             += transmittance * opticalDepth * scattered;
        transmittance     *= exp(-opticalDepth);
```

It does. The light of this step is dimmed by what lies in *front* of it. If the step is already in
the product, it dims itself.

</details>

### Checkpoint 3: fog that glows

Run it. The sky is behind a bright haze, as on a white winter day. The haze gets thicker and
brighter toward the horizon.

Now make the 64 in `clouds` a 4. The fog is the same, and so is the light. Only the steps are
longer.

**Predict:** what should change in the picture? Then run it, and look at the lower part of the sky.

<details>
<summary>Check your answer</summary>

Nothing should. But a wide band above the horizon is now glaring white.

That cannot be right for a simple reason: all the light around has a brightness of 0.6. Fog that
hands this light on cannot be brighter than that. Ten degrees above the horizon it comes out at
1.13, and at five degrees at 1.8. Even with 64 steps it is 0.66 there.

</details>

<a id="ch28-one-exact-step"></a>

### Attempt CH28-one-exact-step: what a thick step sends

`S * opticalDepth` is right for a thin step and wrong for a thick one. The first metres of a thick
step stand in front of the last ones. Find out what the whole step sends, for any length, and put
it into the loop in place of `opticalDepth`. You need no integral. Think of a fog that never ends.

**Acceptance:** the picture is the same with 4 steps and with 64. Just above the horizon it has one
grey, the one that a brightness of 0.6 makes; work out that byte before you look.

**Transfer:** cut one step into two halves, and let each half let the share *t* through. Write down
the light of both, and show that it is the light of the whole step.

<details>
<summary>Hint 1: a white-out</summary>

You stand in an endless fog, and the light around has the brightness *S* everywhere. What do you see
in each direction? Mountaineers call it a white-out: there is one brightness, wherever you look.
Which one must it be?

</details>

<details>
<summary>Hint 2: cut the endless fog in two</summary>

In front of you is one step of the fog, and behind it all the rest. The rest is still
endless, so it sends *S*. The step lets the share *T* of that through. And you still have to
see *S* in the end. How much has the step added?

</details>

<details>
<summary>Hint 3: the lines</summary>

Work out `stepTransmittance` first, what this step alone lets through. The light of the step has the
factor `1.0 - stepTransmittance`, and `transmittance` gets multiplied by `stepTransmittance`.

</details>

<details>
<summary>Worked solution: one minus what gets through</summary>

What comes from behind is *T* × *S*. What you see in the end is *S*. So the step adds *S* − *TS*:

$\displaystyle \big(1 - e^{-\sigma \Delta s}\big) \thinspace S$

A step sends the same share of its light that it takes away from the light behind it, because
these drops hand on everything that they stop. In place of your three lines:

```glsl
        float stepTransmittance = exp(-density * clouds.extinction * stepLength);
        light         += transmittance * (1.0 - stepTransmittance) * scattered;
        transmittance *= stepTransmittance;
```

The byte just above the horizon is 203, out of 0.6. For a thin step both forms agree, because
1 − $e^{-x}$ is almost *x* when *x* is small. Three steps of 50 m with σ = 0.01 and *S* = 1 show
the difference:

| Step | *T* so far | Naive: *T* × *S* × σΔs | Exact: *T* × *S* × (1 − e^-σΔs) |
| --- | --- | --- | --- |
| 1 | 1.000 | 0.500 | 0.393 |
| 2 | 0.607 | 0.303 | 0.239 |
| 3 | 0.368 | 0.184 | 0.145 |
| **Sum** | | **0.987** | **0.777** |

The real fog of 150 m sends 1 − $e^{-1.5}$ = 0.777.

**The transfer.** The near half sends (1 − *t*)*S*. The far half sends the same, dimmed by
the near one: *t*(1 − *t*)*S*. Together that is (1 − *t*²)*S*, and *t*² is what the whole
step lets through. So in an even fog the number of steps does not matter at all.

</details>

### A shaft

But then one step would do, and why march? Because clouds are not even. `cloudDensity` may return
something else at every point, and the loop does not care. Try the simplest thing that is not
even: fog with a round shaft of clear air in it, right above you. In `cloudDensity`:

```glsl
    return length(p.xz) < 600.0 ? 0.0 : 1.0;   // for now: fog, with a round shaft of clear air
```

**Predict:** the shaft has a radius of 600 m, and its wall is as sharp as a wall can be. You stand
below it and look up. What do you see around the blue hole: a sharp edge, or a soft one?

<details>
<summary>Check your answer</summary>

A soft one. The upper end of the shaft is 4,000 m above you, so the blue hole reaches atan(600 /
4000) = 8.5° to each side. A line that is more tilted leaves the shaft through its wall, and the
rest of its way is fog. The more tilted, the more fog. Only from 21.8° on, atan(600 / 1500), is all
of it fog.

So the soft edge is the wall of the shaft, seen from below. A sheet of paper with a hole in it
would never look like that. This is the first thing in this chapter that has a depth.

</details>

Run it with 64 steps, and look straight up. Then set the steps to 8, and look again.

**Work it out:** there are rings around the hole now. Where do they come from? And at how
many circles does the grey jump?

<details>
<summary>Check your answer</summary>

Each line takes its samples at the same eight heights. Take a line that leaves the shaft between
the third height and the fourth: three samples in clear air, five in fog. All its neighbours have
three and five as well, so they all have the same grey. A little farther out it is two and six, and
the grey jumps. That makes one circle for each step, eight in all.

</details>

More steps make the rings finer, and the frame slower. There is a trick that costs nothing.

**Work it out:** eight steps have to do. How can you get rid of the rings all the same?

<details>
<summary>Check your answer</summary>

Do not let every line begin at the same height. Each one starts a little later than it could, by a
random part of a step. Then a line and its neighbour no longer agree about the slices, and the
rings fall apart into fine grain:

![Rays marched up through the same heap of cloud. When every ray starts at the entry point, neighbouring rays sample the same slices, and the texels, shaded by how many samples fell inside the cloud, form bands. When each ray starts a random fraction of a step later, the same texels break up into fine noise.](images/jittered-first-step.svg)

This is called **jitter**. The grain is still wrong, but it is much easier to get rid of. Give each
line another random start in the next frame, and take the average over a few frames. Section 13 does
that.

</details>

The random numbers are Chapter 21's. In `Sky.frag.glsl`, below the include of `SkyTypes.h`:

```glsl
#include "Random.glsl"   // Chapter 21: seedRandom, randomFloat
```

`marchClouds` gets the state of the random numbers as a second parameter:

```glsl
vec4 marchClouds(vec3 direction, inout uint random)
```

In it, `t` no longer starts at `start`:

```glsl
    float t          = start + stepLength * randomFloat(random);   // section 3: jitter the first step
```

And `main` gives each pixel a number of its own:

```glsl
    uint random = seedRandom(uint(gl_FragCoord.y) * 4096u + uint(gl_FragCoord.x), 0u);
    vec4 cloud  = direction.y > 0.001 ? marchClouds(direction, random) : vec4(0.0);
```

### Checkpoint 4: grain in place of rings

With 8 steps, the edge of the hole is now soft and grainy, and there is no ring left. Set the
steps back to 64: the grain is so fine that you have to look for it.

If the picture still has rings, `t` starts at `start`. If whole columns or rows look alike, two
pixels share a number.

## 4. The cloud cube, and drawing it

The clouds have outgrown the sky's shader. They need a place of their own. And as section 1
said, each frame should work out fewer of them. That takes two things, and each can be tried
alone: a class that draws clouds over the sky, and a cube image from which it draws them.

### A class for the clouds

A demo owns a `Sky`, and the sky owns the clouds. So no demo has to do anything to have them.

First clear the desk. Cut three things out of `Sky.frag.glsl`: `Layer` with its numbers,
`cloudDensity` and `marchClouds`. They go into a new file,
`Shaders/Clouds/CloudMarch.comp.glsl`, between this head

```glsl
// Shaders/Clouds/CloudMarch.comp.glsl - Chapter 28. One face of the cloud cube per dispatch: each texel
// marches its direction through the cloud layer, and blends what it finds into what the texel held.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "Random.glsl"    // Chapter 21: seedRandom, randomFloat

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;
```

and an empty

```glsl
void main()
{
}
```

It does nothing yet; section 5 wakes it. In `Sky.frag.glsl` take out the include of
`Random.glsl` as well, and the three lines with `random` and `cloud` in `main`. That shader
is now again what Chapter 23 made of it.

**`Shaders/Clouds/Clouds.frag.glsl`** is what the clouds draw with. For now it paints every pixel in
a color that no cloud has:

```glsl
// Shaders/Clouds/Clouds.frag.glsl - for now: half-opaque green, premultiplied.
#version 450

layout(location = 0) in  vec3 viewDirection;   // from Sky.vert: world space, not unit length
layout(location = 0) out vec4 outColor;

void main()
{
    float green = viewDirection.y > 0.0 ? 0.5 : 0.1;   // the direction arrives, too: darker below the horizon
    outColor = vec4(0.0, green, 0.0, 0.5);
}
```

**This is `Source/PillowFort/VulkanGraphics/Clouds.h`.** It will grow. The last two parameters of
`Initialize` are the sky's own cube and its sampler, which the clouds need from section 6 on:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Volumetric clouds, marched into a cube of their own and drawn over the sky (Chapter 28)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/Clouds.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/SceneTargets.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include "SkyTypes.h"     // Chapter 23: SkyDrawParameters, which the draw pushes

#include <glm/glm.hpp>
#include <vulkan/vulkan.h>
#include <vma/vk_mem_alloc.h>

#include <cstdint>

namespace pf::vulkan_graphics {

// The clouds. Chapter 23's Sky owns one: Initialize and Shutdown with the sky's, and Draw right after the
// sky's own draw.
class Clouds
{
public:
    Clouds() = default;
    Clouds(const Clouds&) = delete;
    Clouds& operator=(const Clouds&) = delete;

    // skyCube and skySampler are the sky's own: the clouds read the sky for the light around them.
    InitializationResult Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                    const SceneFormats& formats, VkImageView skyCube, VkSampler skySampler);
    void Shutdown();   // device idle first; safe after a partial Initialize

    // Inside the scene pass, right after the sky: blends the clouds over it. `draw` is the value the sky
    // pushed for its own draw: the clouds reuse its vertex shader (Chapter 23).
    void Draw(VkCommandBuffer commandBuffer, const shared::SkyDrawParameters& draw) const;

private:
    InitializationResult CreateDrawPipeline();  // section 4

    VulkanContext   m_context;                          // copies of borrowed handles
    VkPipelineCache m_pipelineCache = VK_NULL_HANDLE;   // borrowed
    SceneFormats    m_formats;
    VkImageView     m_skyCube    = VK_NULL_HANDLE;      // borrowed from the sky
    VkSampler       m_skySampler = VK_NULL_HANDLE;      // borrowed: linear, clamped

    VkPipelineLayout      m_drawLayout     = VK_NULL_HANDLE;
    VkPipeline            m_drawPipeline   = VK_NULL_HANDLE;
};

} // namespace pf::vulkan_graphics
```

**This is the frame of `Clouds.cpp`**, with `Initialize`. Some of the headers are for later
sections:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Volumetric clouds, marched into a cube of their own and drawn over the sky (Chapter 28)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/Clouds.cpp
#include "PillowFort/VulkanGraphics/Clouds.h"

#include "PillowFort/ErrorReporting/Log.h"
#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <format>

namespace pf::vulkan_graphics {

InitializationResult Clouds::Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                        const SceneFormats& formats, VkImageView skyCube, VkSampler skySampler)
{
    m_context       = context;
    m_pipelineCache = pipelineCache;
    m_formats       = formats;
    m_skyCube       = skyCube;
    m_skySampler    = skySampler;

    if (auto result = CreateDrawPipeline(); !result)  { return result; }   // section 4

    return InitializationResult::success();
}

} // namespace pf::vulkan_graphics
```

Everything else in this file goes between `Initialize` and the end of the namespace.

**The pipeline** is almost that of the sky, in `Sky::CreatePipelines`. The vertex shader
stays, and so do the push constants: the same range, for the same stages, with the same
value. That is why `Draw` gets the sky's `SkyDrawParameters`.

**Work it out:**

1. In the sky's shader you wrote `cloud.rgb + radiance * (1.0 - cloud.a)`. This shader cannot read
   what is behind it. Who does that sum now?
2. At which depth do the clouds lie, with which comparison, and do they write their depth?

<details>
<summary>Check your answers</summary>

1. The blend unit: `BlendMode::PremultipliedAlpha`, Chapter 21's. It takes the new color
   times 1, plus the old one times (1 − the new alpha).
2. As the sky: at 1.0, with `LESS_OR_EQUAL`, and they write none. So the clouds land on
   exactly those pixels that the sky has painted.

</details>

```cpp
InitializationResult Clouds::CreateDrawPipeline()
{
    // The sky's push range, exactly: Sky.vert reads the same SkyDrawParameters at the same offset.
    const VkPushConstantRange drawRange{
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        .offset     = 0,
        .size       = sizeof(shared::SkyDrawParameters),
    };
    const VkPipelineLayoutCreateInfo drawLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &drawRange,
    };
    if (vkCreatePipelineLayout(m_context.device, &drawLayoutInfo, nullptr, &m_drawLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the cloud draw.");
    }

    // Chapter 23's sky pipeline, but blended: premultiplied color over what the sky drew.
    const VkFormat colorFormats[] = { m_formats.color };
    const GraphicsPipelineDesc desc{
        .vertexShader   = "Sky/Sky.vert.spv",
        .fragmentShader = "Clouds/Clouds.frag.spv",
        .colorFormats   = colorFormats,
        .depthFormat    = m_formats.depth,
        .depthTest      = true,
        .depthWrite     = false,
        .depthCompare   = VK_COMPARE_OP_LESS_OR_EQUAL,
        .blend          = BlendMode::PremultipliedAlpha,
        .layout         = m_drawLayout,
        .samples        = m_formats.samples,
    };
    m_drawPipeline = createGraphicsPipeline(m_context.device, m_pipelineCache, desc);
    if (m_drawPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the cloud draw pipeline failed.");
    }
    return InitializationResult::success();
}
```

**`Draw` and `Shutdown`** are short:

```cpp
void Clouds::Draw(VkCommandBuffer commandBuffer, const shared::SkyDrawParameters& draw) const
{
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_drawPipeline);
    vkCmdPushConstants(commandBuffer, m_drawLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(draw), &draw);
    vkCmdDraw(commandBuffer, 3, 1, 0, 0);   // Chapter 08's full-screen triangle, at depth 1.0
}
```

```cpp
void Clouds::Shutdown()
{
    // Device idle first. Initialize never ran: no device to destroy anything with. Otherwise null handles
    // are no-ops, so a partial Initialize is safe; each pool frees its set.
    const VkDevice device = m_context.device;
    if (device == VK_NULL_HANDLE) { return; }
    vkDestroyPipeline(device, m_drawPipeline, nullptr);
    vkDestroyPipelineLayout(device, m_drawLayout, nullptr);

    m_drawPipeline = VK_NULL_HANDLE;
    m_drawLayout   = VK_NULL_HANDLE;
}
```

**The sky owns one.** In `Sky.h`, include `PillowFort/VulkanGraphics/Clouds.h`, and add as the last
private member:

```cpp
    Clouds m_clouds;   // Chapter 28: marched into a cube of their own, drawn over this one
```

In `Sky.cpp` it takes three places. In `Initialize`, after `CreatePipelines`:

```cpp
    // Chapter 28: the clouds, which read this cube for the light of the sky around them.
    if (auto result = m_clouds.Initialize(m_context, m_pipelineCache, m_formats, m_cubeView, m_cubeSampler); !result)
    {
        return result;
    }
```

At the very end of `Draw`, with the push constants that the sky has just used:

```cpp
    m_clouds.Draw(commandBuffer, draw);   // Chapter 28: blended over the sky, with the same push constants
```

And in `Shutdown`, right after the line that checks the device. The clouds go first, because soon
a descriptor set of theirs points at the sky's cube:

```cpp
    m_clouds.Shutdown();   // Chapter 28: first, because the clouds' set points at this cube
```

### Checkpoint 5: a green sky

Run `GenerateProjects.bat`, and build. The whole sky is green, and below the horizon, beyond
the floor of the scene, it is a dark green. So the direction of each pixel arrives, too.
Each pixel of the sky is (0, 0.5, 0) plus half of what the sky has painted, so the pale
horizon and the glow of the sun still show through.

Set **Mode** to "Off", and the green is gone together with the sky. Who has done that? `Sky::Draw`
returns before it gets to the clouds. That also covers Chapter 22's deferred path, which calls the
same `Draw`: switch the viewer to "Deferred", and the sky stays green.

If there is no green, the clouds' line in `Sky::Draw` is missing, or it stands before the sky's own
`vkCmdDraw`. If the sky does not shimmer through the green, the pipeline does not blend.

### A cube to draw from

**This is `Shaders/Include/CloudTypes.h`**, so far with four sizes. Chapter 23's `SkyTypes.h` is
built in the same way:

```c
/* Shaders/Include/CloudTypes.h - Chapter 28: the clouds' sizes and push constants, in both languages.
   GLSL and C++ both include it as "CloudTypes.h": Shaders/Include is on both include paths. */
#ifndef PF_CLOUD_TYPES_H
#define PF_CLOUD_TYPES_H

#include "SharedShaderTypes.h"   /* vec2, vec4, uint */

/* Texels along each side of each image (sections 4, 7, and 8). */
#define CLOUD_SHAPE_SIZE   128   /* the shape volume, 128 x 128 x 128 */
#define CLOUD_DETAIL_SIZE  32    /* the detail volume, 32 x 32 x 32 */
#define CLOUD_WEATHER_SIZE 512   /* the weather map, 512 x 512 */
#define CLOUD_FACE_SIZE    256   /* each face of the cloud cube, 256 x 256 */

#endif
```

Take `CLOUD_FACE_SIZE` as it is. The three others are for the images of Part 2.

**The cube** is Chapter 23's once more, with smaller faces and with something else in it.

**Work it out:** the sky's cube has a color for each direction. What does a cloud need for each
direction? How many channels is that, and of which kind?

<details>
<summary>Check your answer</summary>

Two things: the light that it sends toward you, and how much it hides of what is behind it. These
are the two results of the march, `light` and `1.0 - transmittance`. That makes four channels, and
the light has no upper limit, so they are floats: `R16G16B16A16_SFLOAT`. It is premultiplied color
again. The light is already dimmed by the cloud in front of it, and nobody has to multiply it by
the alpha once more.

</details>

`Clouds.h` includes `"CloudTypes.h"` above `"SkyTypes.h"`. It gets two more private functions,
above `CreateDrawPipeline`:

```cpp
    InitializationResult CreateCube();          // section 4
    InitializationResult CreateDescriptors();   // section 4
```

one public one, below `Draw`, for the sea of Chapter 30:

```cpp
    // Premultiplied: rgb the light the clouds send each way, a their opacity. For reflections (Chapter 30).
    VkImageView CubeView() const { return m_cubeView; }
```

and these members in place of `m_drawLayout` and `m_drawPipeline`. Section 5 fills those of the
march:

```cpp
    // Section 4: the cloud cube.
    VkImage       m_cube           = VK_NULL_HANDLE;
    VmaAllocation m_cubeAllocation = VK_NULL_HANDLE;
    VkImageView   m_cubeView       = VK_NULL_HANDLE;   // CUBE: the march writes it, the draw samples it

    // Section 4: two sets, each in a pool of its own (one layout per pool: Chapter 20 section 4's helper).
    VkDescriptorPool      m_marchPool      = VK_NULL_HANDLE;   // frees the march's set with it
    VkDescriptorPool      m_drawPool       = VK_NULL_HANDLE;   // frees the draw's set with it
    VkDescriptorSetLayout m_marchSetLayout = VK_NULL_HANDLE;   // the cube to write, the noise, the sky
    VkDescriptorSetLayout m_drawSetLayout  = VK_NULL_HANDLE;   // the cube
    VkDescriptorSet       m_marchSet       = VK_NULL_HANDLE;
    VkDescriptorSet       m_drawSet        = VK_NULL_HANDLE;
    VkPipelineLayout      m_marchLayout    = VK_NULL_HANDLE;
    VkPipeline            m_marchPipeline  = VK_NULL_HANDLE;
    VkPipelineLayout      m_drawLayout     = VK_NULL_HANDLE;
    VkPipeline            m_drawPipeline   = VK_NULL_HANDLE;
```

**This is `CreateCube`.** Read what it does at the end, before the last barrier:

```cpp
InitializationResult Clouds::CreateCube()
{
    const VkImageCreateInfo imageInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .flags         = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = VK_FORMAT_R16G16B16A16_SFLOAT,
        .extent        = { CLOUD_FACE_SIZE, CLOUD_FACE_SIZE, 1 },
        .mipLevels     = 1,
        .arrayLayers   = 6,
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = VK_IMAGE_USAGE_STORAGE_BIT        // the march writes it, face by face
                       | VK_IMAGE_USAGE_SAMPLED_BIT        // the draw reads it by direction
                       | VK_IMAGE_USAGE_TRANSFER_DST_BIT,  // cleared once, below
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocationInfo{ .usage = VMA_MEMORY_USAGE_AUTO };
    if (vmaCreateImage(m_context.allocator, &imageInfo, &allocationInfo, &m_cube, &m_cubeAllocation, nullptr)
        != VK_SUCCESS)
    {
        return InitializationResult::failure("vmaCreateImage failed for the cloud cube.");
    }

    // One cube view for both uses, as Chapter 23's: an imageCube to the march, a samplerCube to the draw.
    const VkImageViewCreateInfo viewInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = m_cube,
        .viewType         = VK_IMAGE_VIEW_TYPE_CUBE,
        .format           = imageInfo.format,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 6 },
    };
    if (vkCreateImageView(m_context.device, &viewInfo, nullptr, &m_cubeView) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateImageView failed for the cloud cube.");
    }

    // Cleared to "no cloud" - zero light, zero opacity - so a face drawn before its first march shows the
    // sky, and the first march's average starts from numbers rather than whatever the memory held.
    if (auto result = immediateSubmit(m_context, [&](VkCommandBuffer commandBuffer) {
        transitionImage(commandBuffer, m_cube,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                        VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        const VkClearColorValue       clear{ { 0.0f, 0.0f, 0.0f, 0.0f } };
        const VkImageSubresourceRange range{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 6 };
        vkCmdClearColorImage(commandBuffer, m_cube, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1, &range);
        transitionImage(commandBuffer, m_cube,
                        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                        VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
    }); !result) { return result; }
    return InitializationResult::success();
}
```

It is cleared to "no light, and nothing hidden". So a face that nobody has filled yet shows the
plain sky. (Section 13 fills one face in each frame.) And after that the cube is readable, as
Chapter 23's is, so a descriptor set may name it at any time. The two barriers around the clear
are the rows "Cloud cube created, before its one-time clear" and "...cleared, readable before the
first march" in Chapter 4's appendix.

**This is `CreateDescriptors`.** There are two sets, one for each pass:

| Set | Binding | What | Written by |
| --- | --- | --- | --- |
| march | 0 | the cloud cube, a storage image (`imageCube`) | here |
| march | 1, 2, 3 | the shape volume, the detail volume, the weather map | `CreateNoise` (section 7) |
| march | 4 | Chapter 23's sky cube, for the ambient light | here |
| draw | 0 | the cloud cube, sampled by direction | here |

```cpp
InitializationResult Clouds::CreateDescriptors()
{
    const auto sampled = [](uint32_t binding, VkShaderStageFlags stages) {
        return VkDescriptorSetLayoutBinding{ .binding = binding, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                                             .descriptorCount = 1, .stageFlags = stages };
    };
    const VkDescriptorSetLayoutBinding marchBindings[] = {
        { .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .descriptorCount = 1,
          .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT },
        sampled(1, VK_SHADER_STAGE_COMPUTE_BIT),   // the shape volume
        sampled(2, VK_SHADER_STAGE_COMPUTE_BIT),   // the detail volume
        sampled(3, VK_SHADER_STAGE_COMPUTE_BIT),   // the weather map
        sampled(4, VK_SHADER_STAGE_COMPUTE_BIT),   // the sky
    };
    const VkDescriptorSetLayoutBinding drawBinding = sampled(0, VK_SHADER_STAGE_FRAGMENT_BIT);

    // Chapter 20 section 4's helper, once per layout: the march's pool holds 1 storage image and 4 combined
    // image samplers, the draw's 1 combined image sampler.
    if (!createDescriptorSets(m_context, marchBindings, m_marchSetLayout, m_marchPool, { &m_marchSet, 1 }))
    {
        return InitializationResult::failure("Creating the cloud march's descriptor set failed.");
    }
    if (!createDescriptorSets(m_context, { &drawBinding, 1 }, m_drawSetLayout, m_drawPool, { &m_drawSet, 1 }))
    {
        return InitializationResult::failure("Creating the cloud draw's descriptor set failed.");
    }

    // The march writes the faces in GENERAL; the draw and the march read in SHADER_READ_ONLY_OPTIMAL,
    // the layouts the barriers in Update put each image in.
    const VkDescriptorImageInfo faces{ .imageView = m_cubeView, .imageLayout = VK_IMAGE_LAYOUT_GENERAL };
    const VkDescriptorImageInfo sky{ .sampler = m_skySampler, .imageView = m_skyCube,
                                     .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    const VkDescriptorImageInfo cube{ .sampler = m_skySampler, .imageView = m_cubeView,
                                      .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    const VkWriteDescriptorSet writes[] = {
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_marchSet, .dstBinding = 0,
          .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &faces },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_marchSet, .dstBinding = 4,
          .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &sky },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_drawSet, .dstBinding = 0,
          .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &cube },
    };
    vkUpdateDescriptorSets(m_context.device, 3, writes, 0, nullptr);
    return InitializationResult::success();
}
```

**Work it out:** bindings 1 to 3 of the march's set are not written here. Why may a set have holes?

<details>
<summary>Check your answer</summary>

A binding has to be valid when a shader that uses it runs (Chapter 20, section 7). The march
does not read the noise before section 7. Until then nobody looks.

</details>

**The rest** are single lines. The layout of the draw needs its set. In `CreateDrawPipeline`, in
`drawLayoutInfo`, below its `.sType`:

```cpp
        .setLayoutCount         = 1,
        .pSetLayouts            = &m_drawSetLayout,
```

`Draw` binds it, between the pipeline and the push constants:

```cpp
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_drawLayout, 0, 1, &m_drawSet, 0, nullptr);
```

`Initialize` makes the cube and the sets before the pipeline:

```cpp
    if (auto result = CreateCube(); !result)          { return result; }   // section 4
    if (auto result = CreateDescriptors(); !result)   { return result; }   // section 4
```

`Shutdown` takes everything apart again:

```cpp
void Clouds::Shutdown()
{
    // Device idle first. Initialize never ran: no device to destroy anything with. Otherwise null handles
    // are no-ops, so a partial Initialize is safe; each pool frees its set.
    const VkDevice device = m_context.device;
    if (device == VK_NULL_HANDLE) { return; }
    vkDestroyPipeline(device, m_drawPipeline, nullptr);
    vkDestroyPipelineLayout(device, m_drawLayout, nullptr);
    vkDestroyPipeline(device, m_marchPipeline, nullptr);
    vkDestroyPipelineLayout(device, m_marchLayout, nullptr);
    if (m_context.allocator != VK_NULL_HANDLE)   // VMA asserts on a null allocator: Initialize never ran
    {
        vmaDestroyImage(m_context.allocator, m_cube, m_cubeAllocation);
    }
    vkDestroyDescriptorPool(device, m_drawPool, nullptr);
    vkDestroyDescriptorPool(device, m_marchPool, nullptr);
    vkDestroyDescriptorSetLayout(device, m_drawSetLayout, nullptr);
    vkDestroyDescriptorSetLayout(device, m_marchSetLayout, nullptr);
    vkDestroyImageView(device, m_cubeView, nullptr);

    m_drawPipeline    = m_marchPipeline  = VK_NULL_HANDLE;
    m_drawLayout      = m_marchLayout    = VK_NULL_HANDLE;
    m_drawPool        = m_marchPool      = VK_NULL_HANDLE;
    m_drawSetLayout   = m_marchSetLayout = VK_NULL_HANDLE;
    m_marchSet        = m_drawSet        = VK_NULL_HANDLE;
    m_cubeView        = VK_NULL_HANDLE;
    m_cube            = VK_NULL_HANDLE;
    m_cubeAllocation  = VK_NULL_HANDLE;
}
```

`Sky.h` hands the cube on, below `CubeSampler`:

```cpp
    VkImageView CloudCubeView() const { return m_clouds.CubeView(); }   // Chapter 28: premultiplied clouds
```

And the shader looks up its direction. **This is all of `Clouds.frag.glsl`**, for good:

```glsl
// Shaders/Clouds/Clouds.frag.glsl - Chapter 28 section 4. Drawn right after the sky, with Chapter 23's
// Sky.vert and its push constants: each pixel looks up its own direction in the cloud cube. The cube
// holds premultiplied color, so the pipeline's PremultipliedAlpha blend keeps the sky behind - its sun
// disk included - in proportion to how much light gets through the clouds.
#version 450

layout(location = 0) in  vec3 viewDirection;   // from Sky.vert: world space, not unit length
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform samplerCube cloudCube;

void main()
{
    outColor = texture(cloudCube, normalize(viewDirection));
}
```

<a id="clouds-cube-checkpoint"></a>

### Checkpoint 6: a cube that you can recognize

Run `GenerateProjects.bat`, because there is a new header. The cube is empty, and an empty
cube looks like a broken one. So give it a color for one run. In `CreateCube`, clear to
half-opaque red:

```cpp
                const VkClearColorValue       clear{ { 0.5f, 0.0f, 0.0f, 0.5f } };   // for this run only: half-opaque red
```

The sky turns from green to a pinkish red, on both paths. The red comes out of the cube: the image,
its view, the set and the lookup are right. Then put the four zeros back.

If it stays green, the old shader is still there. If you see the plain sky, the clear still has its
zeros.

## 5. The march

You have a walk through the fog, and you have a cube with a texel for each direction. A compute
shader brings them together. It runs once for each texel. It finds out in which direction its texel
looks, walks that way, and stores what it has found.

### One texel, one direction

In `CloudMarch.comp.glsl`, two more headers go above `Random.glsl`:

```glsl
#include "CloudTypes.h"   // CloudMarchParameters, CLOUD_*
#include "CubeMap.glsl"   // Chapter 23: cubeTexelDirection
```

and below `local_size` the cube, as a storage image:

```glsl
layout(set = 0, binding = 0, rgba16f) uniform writeonly imageCube cloudCube;   // texel (x, y) of face z; premultiplied
```

**Write it:** `main`. You have written one that is almost the same: the one that fills
Chapter 23's cube, in `SkyBake.comp.glsl`. One dispatch covers all six faces, and
`gl_GlobalInvocationID.z` is the face. What has to be new is the call: a direction that
climbs by more than 0.001 gets `marchClouds`, and all others get nothing. And every texel
needs a random number of its own, on every face another one.

<details>
<summary>Check your answer</summary>

```glsl
void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    if (texel.x >= CLOUD_FACE_SIZE || texel.y >= CLOUD_FACE_SIZE) { return; }   // the dispatch rounds up

    uint face      = gl_GlobalInvocationID.z;
    vec3 direction = cubeTexelDirection(face, (vec2(texel) + 0.5) / float(CLOUD_FACE_SIZE));

    // Section 3: a different jitter for every texel.
    uint random = seedRandom(uint(texel.y * CLOUD_FACE_SIZE + texel.x) + face * uint(CLOUD_FACE_SIZE * CLOUD_FACE_SIZE),
                             0u);

    // Below the horizon, and on the -Y face, the eye under the layer sees no cloud.
    vec4 result = vec4(0.0);
    if (direction.y > 0.001)
    {
        result = marchClouds(direction, random);
    }

    imageStore(cloudCube, ivec3(texel, int(face)), result);
}
```

</details>

### The dispatch

The pipeline has no news in it. In `Clouds.h` below `CreateDrawPipeline`:

```cpp
    InitializationResult CreateMarchPipeline(); // section 5
```

In `Clouds.cpp`:

```cpp
InitializationResult Clouds::CreateMarchPipeline()
{
    const VkPipelineLayoutCreateInfo marchLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &m_marchSetLayout,
    };
    if (vkCreatePipelineLayout(m_context.device, &marchLayoutInfo, nullptr, &m_marchLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the cloud march.");
    }
    m_marchPipeline = createComputePipeline(m_context.device, m_pipelineCache, "Clouds/CloudMarch.comp.spv", m_marchLayout);
    if (m_marchPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the cloud march pipeline failed.");
    }
    return InitializationResult::success();
}
```

and in `Initialize`, as the last thing that it makes:

```cpp
    if (auto result = CreateMarchPipeline(); !result) { return result; }   // section 5
```

A new public function records the march. In `Clouds.h`, above `Draw`:

```cpp
    // In Record, before the scene pass, after the sky's bake: marches the cube's faces.
    void Update(VkCommandBuffer commandBuffer);
```

The sky calls it at the very end of its own `Update`:

```cpp
    m_clouds.Update(commandBuffer);   // Chapter 28: the clouds march every frame, whether or not the sky changed
```

There it stands outside of any rendering scope, as a dispatch must. The middle of the function is

```cpp
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_marchPipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_marchLayout, 0, 1, &m_marchSet, 0, nullptr);
    constexpr uint32_t GROUP = 8;   // the shader's local_size_x and _y
    vkCmdDispatch(commandBuffer, groupCount(CLOUD_FACE_SIZE, GROUP), groupCount(CLOUD_FACE_SIZE, GROUP), 6);
```

<a id="ch28-two-barriers"></a>

### Attempt CH28-two-barriers: before the march, and after it

Around these lines the cube changes hands twice. Write `Clouds::Update`: the lines above, with one
`transitionImage` before them and one after. Ask Chapter 4's three questions each time. Who used
the cube last, and who uses it next? What did they write, and who has to see it? In which layout is
it, and in which one must it be?

All six faces are written anew in every frame.

**Acceptance:** the shaft from section 3 is back in the sky, and synchronization validation stays
silent while you turn around for a few seconds.

**Transfer:** one day another compute shader reads this cube after the march, to darken the ground
below a cloud. Which of your two barriers has to change, and how? And why not write it like that at
once?

<details>
<summary>Hint 1: the user before the march is far away</summary>

The last one that touched the cube in this frame is: nobody. Look into the frame before. It may
still be running.

</details>

<details>
<summary>Hint 2: what may be thrown away</summary>

A read leaves nothing that has to be flushed. And if every texel is written anew, nobody needs what
was in there before.

</details>

<details>
<summary>Hint 3: the four stages</summary>

First barrier: from `FRAGMENT_SHADER` to `COMPUTE_SHADER`, into `GENERAL`. Second one: from
`COMPUTE_SHADER` to `FRAGMENT_SHADER`, into `SHADER_READ_ONLY_OPTIMAL`.

</details>

<details>
<summary>Worked solution: two barriers around one dispatch</summary>

```cpp
void Clouds::Update(VkCommandBuffer commandBuffer)
{
    // Section 5. Into the march: last frame's draw sampled the cube in its fragment shader. Every texel is
    // written anew, so the old contents can go.
    transitionImage(commandBuffer, m_cube,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_marchPipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_marchLayout, 0, 1, &m_marchSet, 0, nullptr);
    constexpr uint32_t GROUP = 8;   // the shader's local_size_x and _y
    vkCmdDispatch(commandBuffer, groupCount(CLOUD_FACE_SIZE, GROUP), groupCount(CLOUD_FACE_SIZE, GROUP), 6);

    // Out of the march: the draw, later this frame, samples what it wrote.
    transitionImage(commandBuffer, m_cube,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
}
```

Before: the last frame's `Clouds::Draw` read the cube in its fragment shader. The march must wait
until that is over. There is nothing to make visible, so the source access is `NONE`. The old
contents can go, so the old layout is `UNDEFINED`. After: the draw of this frame waits for the march
and sees what it has written.

**The transfer.** Both. In the second one `COMPUTE_SHADER` joins `FRAGMENT_SHADER` as a
destination, because that shader has to wait for the march. In the first one it joins it as
a source: the march of the next frame must not write while that shader may still be reading.
If you wrote it like that today, every compute dispatch that comes later in the frame would
wait for the clouds, and none of them needs them.

</details>

### Checkpoint 7: the shaft, out of the cube

The picture of section 3 is back, a little softer than before. You are looking at 393,216
texels now, and no longer at your own pixels. Turn around, go to another demo with a sky,
choose "Deferred" in the viewer: the clouds are there each time.

If the shaft is somewhere else, `face` is not the third number of the invocation. If one side of the
sky has no clouds, look at the last argument of the dispatch: it has to be 6.

### What a person edits

The layer is four numbers in a shader, and each change is a build. They belong on a panel. And the
fog needs to know where you are.

The shader will get everything as push constants. Three of the numbers need a thought first.

**Work it out:** the march takes it for granted that the eye is below the layer.

1. The camera flies up to 1,600 m. From where should the shader look then?
2. The sky's cube has the sky's own exposure in it, as a factor. The clouds stand in front of that
   sky. What follows for the sunlight that they get?
3. `SkyInputs` says which way the sunlight *travels*. What does the shader want?

<details>
<summary>Check your answers</summary>

1. The place of the camera, but one metre below the base at most. Otherwise `clouds.bottom - eye.y`
   is negative, and the walk begins behind you.
2. It needs the same factor. If the sky gets twice as bright, its clouds should, too.
3. The way *to* the sun, so with a minus.

</details>

There are two structs for all this. `CloudSettings` is what a person changes.
`CloudMarchParameters` is what the shader gets, as push constants. Both hold everything that
this chapter will ever need, and each group of numbers names its section. Type them once,
and look at section 5's numbers only.

**This is `Source/PillowFort/VulkanGraphics/CloudSettings.h`:**

```cpp
///========================================================
/// @author Gary Yang
/// @brief  The clouds as a person edits them: settings and the panel section (Chapter 28)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/CloudSettings.h
#pragma once

namespace pf::vulkan_graphics {

// Part of SkySettings: one for the whole engine, edited under the Sky header of the "Tone mapping" window,
// handed to every demo's sky.
// Each group names the section that explains it.
struct CloudSettings
{
    bool  enabled         = true;

    // Sections 2 and 5: the layer, and how thick the cloud is.
    float bottom          = 1500.0f;   // metres above y = 0
    float top             = 4000.0f;
    float extinction      = 0.02f;     // per metre at density 1: light goes 50 m, on average, before it scatters
    bool  uniformLayer    = false;     // density 1 everywhere in the layer: a test with a known answer

    // Section 6: how a droplet scatters sunlight.
    float forwardG        = 0.8f;      // Henyey-Greenstein g of the forward lobe
    float backwardG       = 0.3f;      // and of the backward lobe, leaning the other way
    float backwardShare   = 0.3f;      // 0..1: the backward lobe's share

    // Sections 8 and 9: what the sky holds.
    float coverage        = 0.5f;      // 0 clear .. 1 overcast
    bool  typeFromWeather = true;      // each place's cloud type from the weather map ...
    float cloudType       = 1.0f;      // ... or this one everywhere: 0 stratus, 0.5 stratocumulus, 1 cumulus
    float billows         = 0.5f;      // how deeply the shape volume's small Worley octaves carve it
    float erosion         = 0.5f;      // how deeply the detail volume eats the edges

    // Section 10: the wind.
    float windSpeed       = 10.0f;     // metres per second
    float windAngle       = 30.0f;     // degrees, turning from -Z toward +X: where the wind blows to

    // Section 11: light that scattered more than once.
    int   octaves         = 6;         // 1 = single scattering only
    float octaveEnergy    = 0.8f;      // each octave's energy, as a share of the one before

    // Section 13: cost.
    int   steps           = 64;        // march steps through the layer
    int   lightSteps      = 6;         // steps toward the sun from each sample
    int   facesPerFrame   = 1;         // of the cube's six
    float newWeight       = 0.25f;     // how much each update counts against what the texel held

    // Section 5: what the cube shows.
    int   debugView       = 0;         // CLOUD_VIEW_*
    float sliceAltitude   = 2000.0f;   // metres, for the density slice

    // Section 13: a change that the old texels must not be averaged with.
    bool operator==(const CloudSettings&) const = default;
};

} // namespace pf::vulkan_graphics
```

**In `CloudTypes.h`**, below the four sizes, for both languages:

```c
/* CloudMarchParameters::debugView (section 5). */
#define CLOUD_VIEW_SHADED        0u
#define CLOUD_VIEW_COVERAGE      1u   /* the weather map where each ray meets the cloud base: red cover, green type */
#define CLOUD_VIEW_DENSITY_SLICE 2u   /* the density where each ray crosses sliceAltitude */
#define CLOUD_VIEW_TRANSMITTANCE 3u   /* how much of the sky gets through: white clear, black opaque */

#ifdef __cplusplus
    namespace pf::shared {
#endif

/* The march's push constants (std430): exactly the 128 bytes every device guarantees. */
struct CloudMarchParameters
{
    vec4  toSun;           /*   0  xyz: unit direction TOWARD the sun; w: seconds, which moves the wind */
    vec4  sunIrradiance;   /*  16  rgb: the sun's irradiance times the sky's exposure; w: each octave's energy, 0..1 */
    vec4  origin;          /*  32  xyz: where the cube is seen from, below the cloud base; w: this update's blend weight */
    vec2  wind;            /*  48  wind velocity along world x and z, m/s */
    float sliceAltitude;   /*  56  metres: where CLOUD_VIEW_DENSITY_SLICE cuts the layer */
    uint  uniformLayer;    /*  60  1: density 1 everywhere in the layer, the test of section 5; 0: the noise */
    float bottom;          /*  64  the cloud layer, metres above y = 0 */
    float top;             /*  68 */
    float coverage;        /*  72  0 clear .. 1 overcast */
    float extinction;      /*  76  per metre, at density 1 */
    float billows;         /*  80  how deeply the shape's own Worley octaves carve it, 0..1 */
    float erosion;         /*  84  how deeply the detail volume eats the edges, 0..1 */
    float cloudType;       /*  88  0 stratus .. 1 cumulus; below 0: the weather map's */
    float forwardG;        /*  92  Henyey-Greenstein g of the forward lobe */
    float backwardG;       /*  96  g of the backward lobe, a positive number */
    float backwardShare;   /* 100  0..1: how much of the scattering the backward lobe takes */
    uint  face;            /* 104  which cube face this dispatch marches: 0..5 */
    uint  frame;           /* 108  counts updates; seeds the jitter */
    uint  steps;           /* 112  march steps through the layer */
    uint  lightSteps;      /* 116  steps toward the sun from each sample */
    uint  octaves;         /* 120  multiple-scattering octaves, 1 = single scattering */
    uint  debugView;       /* 124  CLOUD_VIEW_* */
};

#ifdef __cplusplus
    static_assert(sizeof(CloudMarchParameters) == 128, "CloudMarchParameters layout drifted.");
    static_assert(offsetof(CloudMarchParameters, bottom) == 64, "CloudMarchParameters alignment drifted.");
    static_assert(offsetof(CloudMarchParameters, face) == 104, "CloudMarchParameters alignment drifted.");
    }
#endif
```

That is exactly 128 bytes, as much as every graphics card takes as push constants. There is no room
for one more number. That is why each `vec4` has something in its `w` that belongs to it.

In `Clouds.h`, include `PillowFort/VulkanGraphics/CloudSettings.h`, and put what the clouds
need from the sky above the class:

```cpp
// What the clouds need from the sky each frame (section 5).
struct CloudInputs
{
    glm::vec3 sunDirection{ 0.0f, -1.0f, 0.0f };   // the way sunlight travels, unit: SkyInputs'
    glm::vec3 sunIrradiance{ 0.0f };               // SkyInputs'; zero: the clouds are lit by the sky alone
    glm::vec3 cameraPosition{ 0.0f };              // the cube is seen from here
    float     time     = 0.0f;                     // seconds: moves the wind
    float     exposure = 1.0f;                     // the sky's 2^stops, so the clouds match the cube
};
```

`Update` takes both. A private function below `CreateMarchPipeline` turns them into push
constants, and two members at the end of the class remember something from frame to frame:

```cpp
    // In Record, before the scene pass, after the sky's bake: marches this frame's faces of the cube.
    void Update(VkCommandBuffer commandBuffer, const CloudSettings& settings, const CloudInputs& inputs);
```

```cpp
    shared::CloudMarchParameters MarchParameters(const CloudSettings& settings, const CloudInputs& inputs) const;   // section 5
```

```cpp
    bool          m_on         = false;   // the last Update marched, so Draw draws
    uint32_t      m_updates    = 0;       // counts Updates: seeds the jitter
```

**This is `MarchParameters`:**

```cpp
shared::CloudMarchParameters Clouds::MarchParameters(const CloudSettings& settings, const CloudInputs& inputs) const
{
    // The cube is seen from the camera, but never from inside or above the layer: the march assumes the
    // eye is below the clouds.
    const glm::vec3 origin{ inputs.cameraPosition.x,
                            std::min(inputs.cameraPosition.y, settings.bottom - 1.0f),
                            inputs.cameraPosition.z };

    return {
        .toSun         = glm::vec4(-inputs.sunDirection, inputs.time),
        .sunIrradiance = glm::vec4(inputs.sunIrradiance * inputs.exposure, settings.octaveEnergy),
        .origin        = glm::vec4(origin, 1.0f),
        .sliceAltitude = settings.sliceAltitude,
        .uniformLayer  = settings.uniformLayer ? 1u : 0u,
        .bottom        = settings.bottom,
        .top           = std::max(settings.top, settings.bottom + 1.0f),
        .coverage      = settings.coverage,
        .extinction    = settings.extinction,
        .billows       = settings.billows,
        .erosion       = settings.erosion,
        .cloudType     = settings.typeFromWeather ? -1.0f : settings.cloudType,
        .forwardG      = settings.forwardG,
        .backwardG     = settings.backwardG,
        .backwardShare = settings.backwardShare,
        .frame         = m_updates,
        // A limit for every loop of the shader, whoever has filled in the settings.
        .steps         = static_cast<uint32_t>(std::clamp(settings.steps, 1, 256)),
        .lightSteps    = static_cast<uint32_t>(std::clamp(settings.lightSteps, 1, 16)),
        .octaves       = static_cast<uint32_t>(std::clamp(settings.octaves, 1, 8)),
        .debugView     = static_cast<uint32_t>(settings.debugView),
    };
}
```

The three clamps at the end are there because a loop in a shader should have a limit, whoever fills
in the settings.

`Update` gets its new first line, asks whether the clouds are wanted at all, and fills the push
constants:

```cpp
void Clouds::Update(VkCommandBuffer commandBuffer, const CloudSettings& settings, const CloudInputs& inputs)
{
    if (!settings.enabled)
    {
        m_on = false;
        return;
    }
    m_on = true;

    const shared::CloudMarchParameters parameters = MarchParameters(settings, inputs);
```

The barrier follows as before. Below the line that binds the descriptor set, it pushes them:

```cpp
    vkCmdPushConstants(commandBuffer, m_marchLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(parameters), &parameters);
```

and as its last line it counts:

```cpp
    ++m_updates;
```

`Draw` has nothing to do while the clouds are off. As its first line:

```cpp
    if (!m_on) { return; }
```

And the pipeline's layout has to allow for 128 bytes. In `CreateMarchPipeline` first

```cpp
    const VkPushConstantRange marchRange{
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        .offset     = 0,
        .size       = sizeof(shared::CloudMarchParameters),
    };
```

and in `marchLayoutInfo`, below `.pSetLayouts`:

```cpp
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &marchRange,
```

**From the demo to the clouds.** `SkySettings.h` includes
`PillowFort/VulkanGraphics/CloudSettings.h`, and `SkySettings` gets a last member. The
engine has one `SkySettings` and hands it to every demo's sky, so the clouds' settings
travel along:

```cpp
    CloudSettings clouds;           // Chapter 28
```

`SkyInputs`, in `Sky.h`, gets two more fields at its end:

```cpp
    glm::vec3 cameraPosition{ 0.0f };              // Chapter 28: where the clouds are seen from
    float     time = 0.0f;                         // Chapter 28: seconds, which move the clouds' wind
```

`Sky::Update` passes everything on. In place of its last line:

```cpp
    // Chapter 28: the clouds march every frame, whether or not the sky changed.
    m_clouds.Update(commandBuffer, settings.clouds, { .sunDirection   = inputs.sunDirection,
                                                      .sunIrradiance  = inputs.sunIrradiance,
                                                      .cameraPosition = inputs.cameraPosition,
                                                      .time           = inputs.time,
                                                      .exposure       = exposure });
```

And the demos fill in the two fields. In the USD viewer, right above `m_sky.Update`:

```cpp
    skyInputs.cameraPosition = glm::vec3(frameData.cameraPosition);   // Chapter 28: for the clouds
    skyInputs.time           = m_time;
```

Cubes, Meshes, Scene graph and Particles write their inputs into the braces of the call. There the
two go after `.sunIrradiance`:

```cpp
                   .cameraPosition = glm::vec3(frameData.cameraPosition),   // Chapter 28
                   .time           = m_time
```

The Grass demo, if you have it, keeps its camera elsewhere: `.cameraPosition =
m_cameraTransform.translation`. A demo
without these two lines still has clouds. They stand still, and they see you at the origin of the
world.

**The shader** loses `Layer` and its numbers. In their place it gets the real thing, below
the cube's line:

```glsl
layout(push_constant) uniform MarchBlock
{
    CloudMarchParameters clouds;
};
```

In `marchClouds`, `eye` is

```glsl
    vec3 eye = clouds.origin.xyz;
```

and in `main`, the last argument of `seedRandom` is `clouds.frame` in place of `0u`. Now the
jitter is another one in each frame.

### Checkpoint 8: you move, and the shaft does not

The fog is fifty times as thick as before, because the settings start with 0.02 per metre.
Look straight up. The hole has a sharp edge now: a line that leaves the shaft through its
wall is lost in the fog at once.

**Predict:** hold Shift and D for ten seconds, and let go. That is 200 m. By how many
degrees does the blue hole move? By the 7.6° of section 1?

<details>
<summary>Check your answer</summary>

By 2.9°. All that you see of the shaft in this fog is its upper end, 4,000 m above you, and
atan(200 / 4000) = 2.9°. The lower end has moved by 7.6°, but there grey stands in front of
grey.

</details>

The grain at its edge flickers. `clouds.frame` changes, and with it the start of every line.

If the shaft stays above you, the demo does not fill in `cameraPosition`. If there is no
cloud at all, look whether `Update` sets `m_on` and pushes the constants: without them all
numbers are 0.

### The panel

**This is `CloudSettings.cpp`.** Each later section adds the sliders for its own numbers:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  The clouds as a person edits them: settings and the panel section (Chapter 28)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/CloudSettings.cpp
#include "PillowFort/VulkanGraphics/CloudSettings.h"

#include "PillowFort/DebugPanels/DemoPanel.h"

#include <imgui.h>

namespace pf::vulkan_graphics {

bool drawCloudPanel(CloudSettings& settings)
{
    // Apply the declared range to Ctrl+click text input too.
    constexpr ImGuiSliderFlags clampInput = ImGuiSliderFlags_AlwaysClamp;
    bool changed = false;
    ImGui::SeparatorText("Clouds");
    changed |= ImGui::Checkbox("Clouds", &settings.enabled);

    changed |= pf::debug_panels::dragFloatRange2("Altitude (m)", &settings.bottom, &settings.top, 10.0f, 200.0f, 10000.0f,
                                                 "%.0f", "%.0f", ImGuiSliderFlags_AlwaysClamp);
    changed |= pf::debug_panels::sliderFloat("Extinction (/m)", &settings.extinction, 0.0001f, 0.2f, "%.4f",
                                             ImGuiSliderFlags_Logarithmic | clampInput);
    changed |= ImGui::Checkbox("Uniform layer", &settings.uniformLayer);

    if (ImGui::TreeNode("Cost"))
    {
        changed |= ImGui::SliderInt("Steps", &settings.steps, 8, 256, "%d", clampInput);
        ImGui::TreePop();
    }
    if (ImGui::TreeNode("Debug"))
    {
        changed |= ImGui::Combo("View", &settings.debugView, "Shaded\0Coverage\0Density slice\0Transmittance\0");
        ImGui::TreePop();
    }
    return changed;
}

} // namespace pf::vulkan_graphics
```

<details>
<summary>If you have skipped the grass: one more function in <code>DemoPanel</code></summary>

`dragFloatRange2` is a slider with two ends, and Chapter 26 writes it. It guards against a
typed "nan", like the others in there (Chapter 9, section 6). Take its line for `DemoPanel.h`
and its body for `DemoPanel.cpp` from
[Chapter 26, section 2](26-Grass-GPU-Generation.md#guarded-dragfloatrange2). You need nothing
else from that chapter.

</details>

The declaration of `drawCloudPanel` goes into `CloudSettings.h`, below the struct:

```cpp
// The "Clouds" part of the Sky panel: call between the panel's Begin and End. True if anything changed.
bool drawCloudPanel(CloudSettings& settings);
```

`drawSkyPanel`, in `SkySettings.cpp`, draws it below its own exposure slider, inside the header:

```cpp
        changed |= drawCloudPanel(settings.clouds);   // Chapter 28
```

Two of its controls need a line in the shader. **Uniform layer** fills the shaft. In `cloudDensity`,
above the `return`:

```glsl
    if (clouds.uniformLayer != 0u)      { return 1.0; }   // section 5: a slab with a known answer
```

And **View** shows a number in place of the clouds. **`debugView`** goes below `marchClouds`:

```glsl
// Section 5: the debug views, unlit and opaque, so the sky behind does not show through.
vec4 debugView(vec3 direction, inout uint random)
{
    vec3 eye = clouds.origin.xyz;
    if (clouds.debugView == CLOUD_VIEW_TRANSMITTANCE)
    {
        return vec4(vec3(1.0 - marchClouds(direction, random).a), 1.0);
    }
    return vec4(0.0, 0.0, 0.0, 1.0);   // the two other views: sections 7 and 8
}
```

In `main`, the line with the call becomes

```glsl
        result = clouds.debugView == CLOUD_VIEW_SHADED ? marchClouds(direction, random) : debugView(direction, random);
```

<a id="clouds-known-answer"></a>

### Checkpoint 9: the known answer

Run `GenerateProjects.bat`, and build. In section 2 you read the byte 163 from one formula.
Now 64 steps, a cube, a push constant and a texture lookup lie between the formula and the
screen.

**Predict:** which extinction do you have to set for the same number, and does it matter how many
steps you take?

<details>
<summary>Check your answer</summary>

0.0004 per metre, and 0.0008 for the square of it. The steps do not matter: in an even fog the exact
step has no error (`CH28-one-exact-step`).

</details>

Tick **Uniform layer**, set **Extinction** (hold Ctrl and click a slider to type a number), and set
**View**, under "Debug", to "Transmittance". Look straight up, and read the pixel in the middle of
the picture. It is (163, 163, 163), and (103, 103, 103) with twice the extinction. Every direction
farther down is darker.

If the number changes with **Steps**, the march counts one too many or one too few: with one
too many it is 154 at 8 steps and 162 at 64. This view shows only what gets through. Whether
a step sends the right *light* you see with **View** at "Shaded": just above the horizon it
has to be the 203 of section 3, with 8 steps and with 64. Look for such a mistake now. As
soon as there is noise in the fog, nobody can find it.

## 6. Sunlight

The fog still glows with the same 0.6 everywhere. Now it gets the light that is really there. The
brightest light in the sky is the sun. At each step the march asks two things: how much sunlight
gets to this place? And how much of it turns toward you?

Take the second one first. This section has several runs. **After each start** tick
**Uniform layer**, set **Extinction** to 0.001, and in the USD viewer's panel set the sun's
**Elevation** to 25. ("Sun sky" and **Fly** are gone after a start, too.)

### Which way does a drop send the light?

Not evenly in all directions. A drop in a cloud is about twenty times as wide as a wave of light is
long. Such a drop sends most of the light on, close to the way that it was already going. The
function that says how much goes where is called the **phase function**, *p*(θ). θ is the angle
between the way in and the way out. For the shader it is the angle between your line of sight and
the direction to the sun: 0° when you look into the sun, 180° when it is behind you.

It is a share for each steradian (Chapter 16, section 2), and over the whole ball of directions the
shares add up to 1, because all the light goes somewhere.

**Work it out:** how large is *p* if a drop sends the light evenly in all directions?

<details>
<summary>Check your answer</summary>

The whole ball has 4π steradians, so 1 / 4π = 0.08 for each.

</details>

In 1941 Louis Henyey and Jesse Greenstein needed such a function for the dust between the stars. One
number, *g*, leans it forward (up to 1) or backward (down to −1):

$$
p(\theta) = \frac{1}{4\pi} \cdot \frac{1 - g^2}{\big(1 + g^2 - 2g\cos\theta\big)^{3/2}}
$$

For *g* = 0 it is the even one. For the drops of a cloud, 0.8 is about right.

**Write it** as a function above `marchClouds`:

```glsl
float henyeyGreenstein(float cosAngle, float g);
```

GLSL's `pow` is slow, and $x^{3/2}$ is $x\sqrt{x}$. Then work out with it, or by hand: how much more
light does a drop with *g* = 0.8 send straight on than straight back?

<details>
<summary>Check your answer</summary>

```glsl
float henyeyGreenstein(float cosAngle, float g)
{
    float denominator = 1.0 + g * g - 2.0 * g * cosAngle;
    return (1.0 - g * g) / (4.0 * PI * denominator * sqrt(denominator));
}
```

| θ | cos θ | 1 + *g*² − 2*g* cos θ | *p*(θ), per steradian | compared with even |
| --- | --- | --- | --- | --- |
| 0° (looking toward the sun) | 1 | 0.04 | 3.58 | 45 times |
| 90° (the sun to your side) | 0 | 1.64 | 0.0136 | a sixth |
| 180° (the sun behind you) | −1 | 3.24 | 0.0049 | a sixteenth |

729 times as much.

</details>

**That is the silver lining.** Look past the edge of a cloud toward the sun. The thin edge lets the
sunlight in and out again, on toward you, so it blazes. The thick middle lets none through and goes
dark. Turn around, and the clouds there send you only the light that goes back.

And that is too little. 0.0049 is a sixteenth of the even share, and a real cloud with the sun
behind you is white. Most of the light that comes back has bounced many times; section 11 takes care
of it. A first help is a second lobe that leans backward and gets 30 % of the light:

```glsl
float cloudPhase(float cosAngle)
{
    return mix(henyeyGreenstein(cosAngle,  clouds.forwardG),
               henyeyGreenstein(cosAngle, -clouds.backwardG), clouds.backwardShare);
}
```

The constant for them goes below the push constants:

```glsl
const float PI = 3.14159265359;
```

In `marchClouds`, the angle is the same for all steps of a line. Below the line of `t`:

```glsl
    float cosAngle = dot(direction, clouds.toSun.xyz);
```

And in the loop the 0.6 goes. In place of it, for now:

```glsl
        vec3 scattered = clouds.sunIrradiance.rgb * cloudPhase(cosAngle);
```

Irradiance times a share for each steradian: that is a radiance again, in the units of the
sky and of every lit surface since Chapter 16.

The panel gets the three numbers. In `drawCloudPanel`, above "Cost":

```cpp
    if (ImGui::TreeNode("Light"))
    {
        changed |= pf::debug_panels::sliderFloat("Forward g", &settings.forwardG, 0.0f, 0.95f, "%.3f", clampInput);
        changed |= pf::debug_panels::sliderFloat("Backward g", &settings.backwardG, 0.0f, 0.95f, "%.3f", clampInput);
        changed |= pf::debug_panels::sliderFloat("Backward share", &settings.backwardShare, 0.0f, 1.0f, "%.3f", clampInput);
        ImGui::TreePop();
    }
```

**Run it,** and look at the sun. A broad white blot covers it. Set **Curve** to "ACES", and
it becomes a halo that fades over tens of degrees. Drag **Forward g** to 0.95, and it
shrinks to a bright spot. Drag it to 0, and it is gone. Then turn your back to the sun: a
dull grey. (Reset the curve to "Raw (clamp)", and *g* to 0.8.)

### How much sunlight gets in?

Something is wrong with this halo. The fog is 2.5 km thick, and it is as bright at the bottom as
at the top, as if there were no fog above it. The sunlight that gets to a drop has come through
the cloud, too. Section 2 says what is left of it. So at each step a second walk starts, from the
drop toward the sun.

**Work it out:** until now nobody ever asked for the density outside of the layer. Who does it now?
And what does `cloudDensity` answer?

<details>
<summary>Check your answer</summary>

The walk to the sun leaves the layer at the top, and `cloudDensity` says 1 there, too, because
**Uniform layer** is ticked. So it needs to know where the layer ends. As its first lines:

```glsl
    float height = (p.y - clouds.bottom) / (clouds.top - clouds.bottom);   // 0 at the base, 1 at the top
    if (height <= 0.0 || height >= 1.0) { return 0.0; }
```

</details>

<a id="ch28-light-march"></a>

### Attempt CH28-light-march: the way to the sun

Write `float opticalDepthToSun(vec3 p)`, above `marchClouds`: the optical depth from `p` toward the
sun. The direction is `clouds.toSun.xyz`. The walk is 1,000 m long and has `clouds.lightSteps` steps
of the same length, six by default:

```glsl
// Section 6: how far toward the sun each sample looks for cloud in the light's way, in metres.
const float LIGHT_MARCH_DISTANCE = 1000.0;
```

It returns the optical depth and not the transmittance, because section 11 needs it. Then
write `vec3 sunLight(float opticalDepth, float cosAngle)`, which returns what one step
scatters toward you, and use both in the loop.

**Acceptance:** seen from below, the fog is darker than before. Look away from the sun: at 0.001 the
brightness has fallen to less than half, and at 0.01 it is black. Toward the sun there is still a
halo at 0.001.

**Transfer:** how often does one line of sight ask for the density now, at the most? And how
often do all lines of one frame?

<details>
<summary>Hint 1: which half of section 2?</summary>

Along the way the optical depths add. This walk needs no light and no transmittance, only one sum.

</details>

<details>
<summary>Hint 2: where to look</summary>

Each step stands for its whole length, so take the density in its middle: `(float(i) + 0.5)` steps
away from `p`. (No jitter is needed here.) It adds density × extinction × length.

</details>

<details>
<summary>Hint 3: the light of a step</summary>

The sun's irradiance, times `exp(-opticalDepth)`, times the phase function.

</details>

<details>
<summary>Worked solution: a sum toward the sun</summary>

```glsl
float opticalDepthToSun(vec3 p)
{
    float stepLength = LIGHT_MARCH_DISTANCE / float(clouds.lightSteps);
    float depth      = 0.0;
    for (uint i = 0u; i < clouds.lightSteps; ++i)
    {
        vec3 q = p + clouds.toSun.xyz * (stepLength * (float(i) + 0.5));
        depth += cloudDensity(q) * clouds.extinction * stepLength;
    }
    return depth;
}
```

```glsl
vec3 sunLight(float opticalDepth, float cosAngle)
{
    return clouds.sunIrradiance.rgb * exp(-opticalDepth) * cloudPhase(cosAngle);
}
```

In the loop:

```glsl
        vec3 scattered = sunLight(opticalDepthToSun(p), cosAngle);
```

Why is 1,000 m enough? At the density of a real cloud that way has an optical depth of 20.
After that there is no sunlight left that the rest could take away. And why is it black at
0.01? The 1,000 m make an optical depth of 10, and $e^{-10}$ is 0.00005.

**The transfer.** 64 steps, and each of them asks once for itself and six times toward the
sun: 448. About half of the 393,216 texels look upward, so that is 88 million questions in
each frame. This is the expensive part of the chapter.

</details>

Give the panel the number of these steps. Under "Cost", below "Steps":

```cpp
        changed |= ImGui::SliderInt("Light steps", &settings.lightSteps, 1, 16, "%d", clampInput);
```

**When is a line finished?** In thick fog nothing gets through after a few steps, and the
rest of the walk is wasted. So stop as soon as less than one percent gets through:

```glsl
        if (transmittance < 0.01) { break; }
```

**Predict:** you look at a cloud that is a kilometre thick, and the sun stands behind it.
What do you see at the place of the sun?

<details>
<summary>Check your answer</summary>

A sharp white disk, right through the cloud. The sky is about 0.3, and one percent of that
is nothing. But Chapter 23 draws the sun's disk with up to 60,000, and one percent of that
is 600.

So a line that stops early has to be opaque. This goes in place of your `if` with the `break`,
at the end of the loop, below the line that makes `transmittance` smaller:

```glsl
        // Nothing behind this point would show - except the sun's disk, which is tens of thousands of
        // times brighter than the sky: 1% of it is still white. So a ray that stops here is opaque.
        if (transmittance < 0.01)
        {
            transmittance = 0.0;
            break;
        }
```

</details>

**Run it.** The halo is smaller, and everything away from the sun is dark and brownish. Set the
extinction to 0.01, and the fog is black.

### The sky's light

Real fog is never black. The sun is not the only light: the whole blue sky shines on the cloud from
above. It fills the shade. You have that sky already, as a cube.

A drop with the same light around it on all sides, of the brightness *L*, sends *L* toward
you. Its phase function does not matter for that, because all its shares together are 1. So
all you need is the average of the sky above.

In the shader, below the cube:

```glsl
layout(set = 0, binding = 4) uniform samplerCube skyCube;              // Chapter 23: the sky, for the ambient light
```

and above `marchClouds`:

```glsl
vec3 skyAmbient()
{
    vec3 sum = texture(skyCube, vec3(0.0, 1.0, 0.0)).rgb;
    sum += texture(skyCube, normalize(vec3( 1.0, 0.577,  0.0))).rgb;
    sum += texture(skyCube, normalize(vec3(-1.0, 0.577,  0.0))).rgb;
    sum += texture(skyCube, normalize(vec3( 0.0, 0.577,  1.0))).rgb;
    sum += texture(skyCube, normalize(vec3( 0.0, 0.577, -1.0))).rgb;
    return sum / 5.0;
}
```

That is five looks: straight up, and in four directions at 30° (0.577 is the tangent of
30°). For the light from below it takes the same number, which is a little too bright.

**Work it out:** which of the numbers in this function are different for another texel, or
for another step?

<details>
<summary>Check your answer</summary>

None. It is the same for the whole sky, so it belongs above the loop, and never inside. All
the lines of a frame still work it out again and again. Chapter 24 has filtered the same
light into a small cube of its own; a look into that one would do. If you want something to
do later, that is a good one.

</details>

A drop near the base sees less of the sky than a drop near the top, because there is cloud above it.
The simplest stand-in for that is a factor: 0.3 at the base, 1 at the top. Below the line of
`cosAngle`:

```glsl
    vec3  ambient  = skyAmbient();
```

and in the loop, in place of the line of `scattered`:

```glsl
        // Section 6: the sky lights the top of a cloud more than its base, which the cloud above shades.
        float height    = (p.y - clouds.bottom) / (clouds.top - clouds.bottom);
        vec3  scattered = sunLight(opticalDepthToSun(p), cosAngle) + ambient * mix(0.3, 1.0, height);
```

<a id="clouds-layer-checkpoint"></a>

### Checkpoint 10: fog in daylight

- **Toward the sun** there is a halo. **Away from the sun** the slab is an even, dull blue-grey.
- **Set the extinction to 0.01.** The halo is gone, and the slab is a dark blue lid. The
  sun's disk is gone as well. It was gone at 0.001 already: 25° above the horizon the way
  through the slab is 5.9 km, an optical depth of 5.9, so the line had stopped and counted
  as opaque.
- **Set the sky to "Environment".** The fog takes the colors of that sky, and gets a green tinge.
- **"Transmittance" still reads 163** at 0.0004, straight up. The light has not touched it.

That is Part 1. A line of sight walks through a layer, finds fog, and lights it with the sun and the
sky. Everything is there except the clouds.

---

Next in this chapter: [Part 2 — Shape](CloudsShape.md).
