# 28 — Clouds, page 3: light, finished, and cost

**Chapter 28's pages:** [1. Part 1 — Light through a layer](28-Clouds.md) · [2. Part 2 — Shape](CloudsShape.md) ·
**3. Parts 3 and 4 — Light, finished, and cost**.

Page 2 gave the fog its shape, up to [section 10](CloudsShape.md#10-wind): scattered clouds that drift with the
wind. They are dull and dark, and near the horizon there is a strip of noise. The
prerequisites are the chapter's, in its [header](28-Clouds.md).

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 20, end of section 11 | A loop around the sunlight | White clouds |
| [21, end of section 12](#clouds-light-checkpoint) | Where the march ends, and how | Clouds that fade into the haze |
| 22, in section 13 | One face of the cube in each frame | The same sky for a sixth of the work |
| 23, end of section 13 | An average over time, and when it has to forget | Grain that melts away |
| [24, end of section 14](#clouds-cost-checkpoint) | Four timestamps | What a sky full of clouds costs |

<a id="clouds-light"></a>

# Part 3 — Light, finished (sections 11–12)

## 11. Light that scattered more than once

Put the sun behind you, 25° up. (In the USD viewer that is **Elevation** 25, and you turn
your back to it.) The clouds are a dark, dull blue, and a real cumulus stands there in
white. How white should it be?

A thick white cloud sends back about 80 % of the light, like fresh snow. So take it for a
white wall. That is Chapter 15's Lambert: the albedo, times the sun's irradiance, divided by
π. The panel's sun brings π × (0.90, 0.85, 0.80). How bright the eye finds a color, as one
number, is its **luminance**: 0.2126 R + 0.7152 G + 0.0722 B. Green counts the most, because
the eye sees it best.

**Work it out:** which luminance should the cloud have, and which byte is that for a grey?
Then take a screenshot and read the whitest place that you find on your clouds.

<details>
<summary>Check your answer</summary>

The sun's color has a luminance of 0.86, and 0.8 times that is 0.69. As a grey that is the
byte 216. Your clouds have something around 80. In light that is 0.08, about an eighth of
what it should be.

</details>

What is missing? Section 6 counted **single scattering**: sunlight that gets to a drop
directly and then turns toward you. But a cloud swallows almost nothing (section 2). Light
that goes in is turned round and round, ten or a hundred times, before it comes out
somewhere. By then it has forgotten where the sun was. It comes out on all sides, and much
of it on the side where it went in. That is the white that you see.

To follow every bounce is work for a path tracer. Films and games use a trick that Magnus
Wrenninge published in 2013. They add the light of section 6 several times, and each copy,
called an **octave**, stands for light that has bounced more often than that of the one
before:

| | From one octave to the next | Because light that has bounced more often |
| --- | --- | --- |
| energy | × 0.8, the setting **Octave energy** | has less of its strength left |
| reach | × 0.5, on the optical depth | has found its way deeper into the cloud |
| sharpness | × 0.5, on both *g* | knows less about where the sun was |

So the octave number *i* brings

$$
a^i \ e^{-b^i \tau} \ p_{c^i g}(\theta)
$$

with *a* = 0.8 and *b* = *c* = 0.5. The octave 0 is what you have.

<a id="ch28-light-with-an-explicit-approximation"></a>

### Attempt CH28-light-with-an-explicit-approximation: light that has bounced

Turn `sunLight` into a loop over `clouds.octaves` of them, six by default. The energy factor
is in `clouds.sunIrradiance.w`. `cloudPhase` gets a second parameter, `float sharpness`,
which multiplies both of its *g*.

**Acceptance:** with one octave the picture is the old one. With six the clouds are white
where the sun shines on them, and their undersides are grey. The halo around the sun is
still there.

**Transfer:** take a drop with an optical depth of 8 toward the sun, 400 m deep in the
cloud, and leave out the phase function. How much of the sunlight does one octave bring
there, and how much do six? And at the edge of the cloud, where the optical depth is 0?

<details>
<summary>Hint 1: three numbers that shrink</summary>

`energy`, `reach` and `sharpness` begin at 1. At the end of each round each of them is
multiplied by its own factor.

</details>

<details>
<summary>Hint 2: what one round adds</summary>

The energy, times `exp` of minus the optical depth with its reach, times the phase function with its
sharpness. The sun's irradiance is the same for all, so it can wait until the end.

</details>

<details>
<summary>Hint 3: the phase function</summary>

`clouds.forwardG * sharpness` and `-clouds.backwardG * sharpness`. With a sharpness near 0
it is the even one.

</details>

<details>
<summary>Worked solution: six rounds</summary>

```glsl
float cloudPhase(float cosAngle, float sharpness)
{
    return mix(henyeyGreenstein(cosAngle,  clouds.forwardG * sharpness),
               henyeyGreenstein(cosAngle, -clouds.backwardG * sharpness), clouds.backwardShare);
}
```

```glsl
vec3 sunLight(float opticalDepth, float cosAngle)
{
    float sum       = 0.0;
    float energy    = 1.0;
    float reach     = 1.0;
    float sharpness = 1.0;
    for (uint octave = 0u; octave < clouds.octaves; ++octave)
    {
        sum       += energy * exp(-reach * opticalDepth) * cloudPhase(cosAngle, sharpness);
        energy    *= clouds.sunIrradiance.w;
        reach     *= 0.5;
        sharpness *= 0.5;
    }
    return clouds.sunIrradiance.rgb * sum;
}
```

**The transfer.**

| Octave | Energy | Reach: $e^{-8 \cdot 0.5^i}$ | Product |
| --- | --- | --- | --- |
| 0 | 1 | 0.00034 | 0.00034 |
| 1 | 0.8 | 0.018 | 0.015 |
| 2 | 0.64 | 0.135 | 0.087 |
| 3 | 0.51 | 0.37 | 0.19 |
| 4 | 0.41 | 0.61 | 0.25 |
| 5 | 0.33 | 0.78 | 0.26 |

Together 0.79, and one octave brings 0.00034: over two thousand times as much. At the edge
all six of the exponentials are 1, so it is 1 against 3.7. The extra light goes where it was
missing, into the depth.

</details>

The two sliders go into the group "Light", below **Backward share**:

```cpp
        changed |= ImGui::SliderInt("Octaves", &settings.octaves, 1, 8, "%d", clampInput);
        changed |= pf::debug_panels::sliderFloat("Octave energy", &settings.octaveEnergy, 0.0f, 0.95f, "%.3f", clampInput);
```

### Checkpoint 20: white clouds

White heaps with grey undersides. Read the whitest place once more. It is around 170 now,
still darker than the white wall. Turn round: near the sun the clouds have bright rims and
dark middles.

Drag **Octaves** down to 1, and the old, dull clouds are back. Set it to 3 and **Octave
energy** to 0.5: hardly better. Wrenninge asks for an energy that is not larger than the
reach, 0.5 here, because only then no octave can bring light that was never there. This
chapter breaks that rule. With 0.8, six octaves bring 3.7 times the light of one at the edge
of a cloud, and that is too generous. Those two numbers were chosen by eye: with them the
clouds come nearer to the white wall, and they still stay below it.

## 12. The horizon

Look at the strip right above the horizon. It is noise, and it flickers.

**Work it out:** a line of sight points 1° up. Where does it meet the layer, 1,500 m above
you? How long is its way through it? And how long is one of the 64 steps?

<details>
<summary>Check your answer</summary>

1,500 m / sin 1° = 86 km, and 2,500 m / sin 1° = 143 km. A step is 2.2 km long. A cloud is
smaller than that, so each step falls into a cloud or beside one by pure chance.

| Above the horizon | Meets the base after | Way through the layer | One step |
| --- | --- | --- | --- |
| 30° | 3 km | 5 km | 78 m |
| 7° | 12 km | 21 km | 320 m |
| 3° | 29 km | 48 km | 750 m |
| 1° | 86 km | 143 km | 2.2 km |

</details>

More steps would help, and most of them would be spent on clouds that nobody sees. A real
cloud 50 km away is lost in the haze, and that haze is Chapter 23's pale horizon. Behind
about 140 km even the curve of the earth hides it. So stop the march at 30 km:

```glsl
// Section 12: how far a march reaches, in metres, and where the fade into the sky starts, as a fraction
// of that. Clouds further away than MARCH_REACH are not drawn at all; the fade hides the edge.
const float MARCH_REACH = 30000.0;
```

In `marchClouds`, above the line of `start`:

```glsl
    float reach = MARCH_REACH;
```

and this takes the place of the line of `end`:

```glsl
    float end   = min((clouds.top - eye.y) / direction.y, reach);
    if (start >= end) { return vec4(0.0); }
```

The two flat views show nothing beyond it either. In `debugView`, below its line of `t`:

```glsl
    if (t > MARCH_REACH) { return vec4(0.0, 0.0, 0.0, 1.0); }
```

**Run it,** and press "Overcast". The noise is gone. In its place the lid ends in a hard
line, about 3° above the horizon.

A cloud should disappear before the march gives up. So let each line fade by the distance at
which it *meets* the layer: all there up to 12 km, gone at 30 km, with a `smoothstep` in
between. The 12 km are a share of the reach, and the constant goes below `MARCH_REACH`:

```glsl
const float FADE_START  = 0.4;
```

**Work it out:** the march returns light and opacity, premultiplied. At the end you have a
factor `fade` from 1 to 0. Which of the four numbers do you multiply by it?

<details>
<summary>Check your answer</summary>

All four. A cloud at half its strength sends half of its light, and it hides half as much of
the sky. With only the opacity it would shine in front of the clear sky. With only the light
it would turn into black smoke.

</details>

The new end of `marchClouds`, in place of its `return`:

```glsl
    // Section 12: far clouds fade into the sky in front of them. And the clouds' own light, light
    // divided by the opacity, stops at the 60000 Chapter 23 holds the sun's disk to: past the largest
    // half float, 65504, the cube would hold infinity. Clamped per unit of opacity, not as a sum, so a
    // thin cloud drawn over the disk stays below 65504 too.
    float fade = 1.0 - smoothstep(FADE_START * reach, reach, start);
    return vec4(min(light, vec3(60000.0 * (1.0 - transmittance))), 1.0 - transmittance) * fade;
```

<details>
<summary>What is the 60,000 for?</summary>

The cube holds half floats, and its largest number is 65,504. With *g* at 0.95 the forward
lobe is 62 for each steradian. A strong sun and a high exposure of the sky make a number of
it that is too large. It would become infinity in the cube, and the average of section 13
would keep it there for good. You would see a dark hole around the sun.

So the clouds' own light stops where Chapter 23 stopped the sun's disk. *Own* light means
light divided by opacity: it says how bright the cloud itself is. A thin cloud in front of
the disk is then a mixture of two numbers of at most 60,000, and the mixture is not larger
than they are.

</details>

<details>
<summary>What this leaves out: the earth is round</summary>

The real layer is a shell around a ball. Over a flat layer a line near the horizon goes much
farther before it meets the clouds. *Horizon Zero Dawn* marches through a shell, so its far
clouds sink down to the horizon as they should. The price is one intersection of a line with
a ball in place of one with a plane. Chapter 33's path tracer has that, and it is a good
place to learn it. Here the fade hides the difference.

</details>

<a id="clouds-light-checkpoint"></a>

### Checkpoint 21: a sky

Press "Scattered".

- **The sun behind you, 25° up:** white heaps with soft, grey undersides.
- **The sun in front of you, 12° up:** the clouds near it have bright rims and dark middles,
  and the sky glows in the gaps.
- **Toward the horizon** they get flat, one behind the other, and fade into the haze. They
  are whole down to about 7° above it, and gone at 3°.

This is the Grass demo of Chapters 25 to 27 with these clouds, the sun out of view, 25° up:

![The grass field under Sun sky with the default Scattered clouds. Heaps of cumulus with white tops and grey undersides are scattered across the blue sky, with open sky between them; toward the horizon they flatten into long bands and fade into a pale haze just above it. The two grey stones stand on the far rise of the field.](images/28-clouds-scattered.jpg)

**And something is not right after sunset.** Drag **Elevation** down to −10°, and look at
the clouds. What is it, and why?

<details>
<summary>Check your answer</summary>

The sky is black, and the clouds in it are as white as by day. The shader of Chapter 23
takes the daylight out of the sky when the sun goes down. Nobody does that for the clouds:
they get the sun's strength as the demo hands it over, and the sun shines on them from
below, through the ground.

</details>

**Repair it** with one factor in `Sky::Update`, where the clouds get the sun's light. The
shader that fills the sky's cube has it already. Which of the modes needs it? (GLM has the
`smoothstep` of GLSL, too.)

<details>
<summary>The line</summary>

It is `daylight`, out of `sunSky` (Chapter 23, section 6). Only **Sun sky** needs it. The
picture of **Environment** does not get dark when the sun goes down. In the call of
`m_clouds.Update`, in place of its line with `.sunIrradiance`:

```cpp
                                                      .sunIrradiance  = inputs.sunIrradiance * (m_mode == SkyMode::SunSky ? glm::smoothstep(-0.1f, 0.3f, toSun.y) : 1.0f),
```

</details>

Build, and drag the sun down once more. Sky and clouds get dark together, and at −6° both
are black.

---

<a id="clouds-cost"></a>

# Part 4 — Cost (sections 13–14)

The clouds look as they should. Now they get cheaper, and then you measure them.

## 13. Time slicing and the running average

### One face a frame

Every frame marches all six faces, 393,216 texels.

**Work it out:** a cloud 3 km away moves at 10 m/s. How far does it get from one frame to
the next, at 60 frames a second? How much of a texel is that, if a texel is 23 m wide there?

<details>
<summary>Check your answer</summary>

17 cm, less than a hundredth of a texel. Almost everything that a frame works out is in the cube
already.

</details>

So let the faces take turns, one in each frame. Then every face is new after six frames.
That is a tenth of a second, and the cloud has moved by one metre.

**Write it.** `Clouds` gets a member `uint32_t m_nextFace = 0;`. The setting is
`facesPerFrame`, from 1 to 6.

- `MarchParameters` fills in `.face`, above `.frame`.
- `Update` dispatches as many faces as the setting says, and moves on by that many.
- In the shader, `gl_GlobalInvocationID.z` counts the faces of this frame, from
  `clouds.face` on. After face 5 comes face 0.

<details>
<summary>Check your answer</summary>

```cpp
        .face          = m_nextFace,
```

In `Update`, above the line of `parameters`:

```cpp
    const uint32_t faces  = static_cast<uint32_t>(std::clamp(settings.facesPerFrame, 1, 6));
```

as the last argument of `vkCmdDispatch`, `faces` in place of `6`, and above `++m_updates;`:

```cpp
    m_nextFace   = (m_nextFace + faces) % 6;
```

In `main` of the shader:

```glsl
    uint face      = (clouds.face + gl_GlobalInvocationID.z) % 6u;   // z counts this frame's faces
```

</details>

**Predict:** five faces are not written in this frame. What does the first barrier in
`Update` say about their old contents? What may you see?

<details>
<summary>Check your answer</summary>

It says `UNDEFINED`: "nobody needs what is in there". The graphics card may throw it away,
and then five faces of the sky are garbage. It may also keep it, on your card and today, and
then nothing tells you of the mistake. The old layout has to be named,
`SHADER_READ_ONLY_OPTIMAL`. That is the layout in which the second barrier has left the
cube.

</details>

So the first barrier begins like this now, with another comment:

```cpp
    // Section 5. Into the march: last frame's draw sampled the cube in its fragment shader. Section 13: the
    // faces that this frame does not write keep what they hold.
    transitionImage(commandBuffer, m_cube,
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL,
```

The slider goes into the group "Cost", below the light steps:

```cpp
        changed |= ImGui::SliderInt("Faces per frame", &settings.facesPerFrame, 1, 6, "%d", clampInput);
```

### Checkpoint 22: the same sky, for a sixth of the work

The sky looks as before, and the clouds drift as before. Set **Faces per frame** to 6 and
back to 1, and look at the milliseconds in the "Frame" window, with "IMMEDIATE" as the
present mode.

### The running average

Now set **Steps** to 8. The march asks only an eighth as often. But the edges of the clouds
dissolve into grain. It is another grain in each texel and in each update, because the
jitter is a new one each time.

Each of these pictures is wrong. Their average is not. So do not throw the old texel away,
but mix the new one into it:

$$
\text{new value} = \text{old value} \times (1 - w) + \text{this update} \times w
$$

The weight *w* is the setting **New sample weight**, 0.25. This is called an **exponential moving
average**.

**Work it out:** an update counts 0.25 when it comes. How much does it count one update
later, and two and three? How old is an average like that, if you count each age with its
weight?

<details>
<summary>Check your answer</summary>

0.19, 0.14 and 0.11: each time three quarters of it are left. It fades away, and is never gone
altogether. The mean age is (1 − *w*) / *w*, and that is 3 updates.

</details>

Two numbers describe such an average.

**How much it smooths.** Noise is measured by its variance, the mean of its square. The
average has only *w* / (2 − *w*) of the variance of a single update. For 0.25 that is 1/7,
as if you had taken the mean of seven updates. The size that you see is the root of it,
0.38.

<details>
<summary>Where does that come from?</summary>

The variances of numbers that know nothing of each other add up, each with the square of its
weight. The weights are *w*, *w*(1 − *w*), *w*(1 − *w*)² and so on. Their squares make a
series in which each number is (1 − *w*)² times the one before, so the sum is *w*² / (1 − (1
− *w*)²), and that is *w* / (2 − *w*).

</details>

**How far it lags.** The average is 3 updates old, and a face gets an update every six frames:

$$
\text{lag} = \frac{1 - w}{w} \times \text{refresh time}
$$

At 60 frames a second that is 0.3 seconds. What moves leaves a trail behind it. This is known as
**ghosting**.

<a id="ch28-a-running-average"></a>

### Attempt CH28-a-running-average: keep three quarters

Let the march mix its result into what the texel held. Three places have to change:

- **The shader.** It reads the texel before it writes it. The weight of the new value is in
  `clouds.origin.w`. The cube's declaration says `writeonly`, and that is over now.
- **`MarchParameters`** gets a third parameter, `float weight`, and puts it there. `Update`
  hands over `settings.newWeight`.
- **The first barrier.** What does the march do with the old texels now that it did not do
  before? Who has to see what?

**Acceptance:** with 8 steps and a weight of 0.25 the grain melts into a soft texture within
a few rounds. With a weight of 1 it is back. The validation layer is silent.

**Transfer:** a slow machine needs 80 ms for a frame, and the wind blows at 40 m/s. How far
do the clouds 3 km away lag behind, in texels? Which weight would keep that below one texel?

<details>
<summary>Hint 1: reading a storage image</summary>

`imageLoad(cloudCube, address)`, with the same `ivec3` as for `imageStore`.

</details>

<details>
<summary>Hint 2: the barrier</summary>

The march of the last round has written these texels, and the barrier after it has made them
visible to the fragment shader. Now a compute shader wants to read them, too. The
destination's access names only the writing.

</details>

<details>
<summary>Hint 3: a weight of 1</summary>

`mix(previous, result, 1.0)` is `previous * 0.0 + result`. What comes out if `previous` is
infinity, or not a number at all?

</details>

<details>
<summary>Worked solution: mix, but not always</summary>

In `CloudMarch.comp.glsl` the cube's line loses its `writeonly`:

```glsl
layout(set = 0, binding = 0, rgba16f) uniform imageCube   cloudCube;    // texel (x, y) of face z; premultiplied
```

and at the end of `main`, in place of its `imageStore`:

```glsl
    // Section 13: blend into what the texel held. Weight 1 replaces it - by choosing result, not by mix,
    // whose previous * 0 is NaN when previous is NaN or infinite: such a texel would never recover.
    ivec3 address  = ivec3(texel, int(face));
    vec4  previous = imageLoad(cloudCube, address);
    imageStore(cloudCube, address, clouds.origin.w >= 1.0 ? result : mix(previous, result, clouds.origin.w));
```

A weight of 1 does not go through `mix`. Zero times infinity is not a number, and neither is
zero times something that is no number. A texel that has once held such a thing would hold
it forever.

`MarchParameters` ends its list of parameters with `float weight`, in `Clouds.h` as well, and

```cpp
        .origin        = glm::vec4(origin, weight),
```

In `Update`, for now:

```cpp
    const float    weight = settings.newWeight;
    const shared::CloudMarchParameters parameters = MarchParameters(settings, inputs, weight);
```

and the last line of the first barrier names both, reading and writing:

```cpp
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
```

That is the row "Cloud cube into the march, contents kept" in Chapter 4's appendix.

**The transfer.** A round of six frames takes 0.48 s, and three rounds 1.44 s. At 40 m/s
that is 58 m, and 2.5 texels. For one texel, (1 − *w*) / *w* × 0.48 × 40 has to be below
23.4, so *w* has to be above 0.45. A smaller weight smooths more and lags more. There is no
weight that is right for everybody.

</details>

The slider goes below **Faces per frame**:

```cpp
        changed |= pf::debug_panels::sliderFloat("New sample weight", &settings.newWeight, 0.05f, 1.0f, "%.3f", clampInput);
```

### When the average restarts

Set the weight to 0.05, and give the sun another color in the viewer's panel. The ground
changes at once. The clouds take their time.

**Work it out:** how much of the old light is left in the clouds after one second?

<details>
<summary>Check your answer</summary>

A face gets ten updates in a second, and 0.95¹⁰ = 0.60. More than half.

</details>

Then untick **Clouds**, look at the empty sky for half a minute, and tick it again. For a
moment the old sky is back, and only then does it turn into the new one.

The average is there for grain. It must not remember what is no longer true.

**Work it out:** make two lists. After which changes is the old content of a texel *wrong*,
so that nothing of it may be mixed in? And after which is it only a little *old*?

<details>
<summary>Check your answer</summary>

Wrong: after any change of the clouds' settings; after a change of the sun's direction or
its strength; after a change of the sky's exposure; after the sky's cube has been filled
anew, because the clouds get their light from it; and after a pause.

A little old: when time goes by and the wind blows, and when you move. If these two started
it anew, there would be no average at all, because both happen in every frame. The exposure
of the "Tone mapping" window does not matter either. It comes after everything.

</details>

One of these the clouds cannot see: that the sky's cube has been filled anew. The view is
the same one, and only the texels are others. So the sky counts, and hands its count over.
In `Sky.h`, below `m_cubeValid`:

```cpp
    uint64_t m_recordedCubeRevision = 0;
```

In `Sky::Update`, in the block that fills the cube, below `m_cubeValid = true;`:

```cpp
        ++m_recordedCubeRevision;
```

`Sky::Initialize` and `Sky::Shutdown` both set it to 0 in their first line. `CloudInputs`
gets a field for it at the end, and the call at the end of `Sky::Update` fills it in, as its
last line:

```cpp
    uint64_t  skyContentRevision = 0;              // recorded sky content, independent of the view handle
```

```cpp
                                                      .skyContentRevision = m_recordedCubeRevision });
```

And a pause has to be noticed. In `Clouds.h`, a public function below `Update`:

```cpp
    // No GPU work. Keep the consumed lighting key; fresh faces replace it when updates resume.
    void Suspend();
```

and below `m_updates`, how many faces are still to be filled anew, and what the clouds had seen when
they last looked:

```cpp
    uint32_t      m_freshFaces = 6;       // faces still to be written at weight 1
    CloudSettings m_lastSettings;
    glm::vec3     m_lastSunDirection{ 0.0f };
    glm::vec3     m_lastSunIrradiance{ 0.0f };
    float         m_lastExposure = 0.0f;
    uint64_t      m_lastSkyContentRevision = 0;
```

<a id="ch28-spend-work-while-controlling-history"></a>

### Attempt CH28-spend-work-while-controlling-history: when to forget

Six faces have to be written with a weight of 1 after each change of the first list, and
`m_freshFaces` counts them.

- `Suspend` switches the clouds off and asks for six fresh faces. `Update` calls it when the
  clouds are not wanted, in place of the line that sets `m_on`. And `Sky::Update` calls it
  when the sky is off.
- In `Update`, find out whether something has changed. If so, remember the new state, and
  ask for six fresh faces.
- As long as faces are missing, the weight is 1. Then it is the one from the panel.

`CloudSettings` has an `operator==` that compares all its fields.

**Acceptance:** with a weight of 0.05, change the color of the sun, and the clouds have it
within a tenth of a second. The same after you change only the sky, from "Sun sky" to
"Environment". Untick the clouds, wait, and tick them: no old sky. And with 8 steps the soft
texture stays soft while the wind blows and while you fly.

**Transfer:** you fly at 100 m/s. The average then mixes what the clouds looked like from
other places. Why is it no help to start it anew?

<details>
<summary>Hint 1: a pause</summary>

`m_on` is still what it was in the last frame when `Update` begins. If it is false now,
there was a pause.

</details>

<details>
<summary>Hint 2: compare, then copy</summary>

One long `if` with `||` between the comparisons: the pause, the settings, and four of the
inputs. Inside of it six lines.

</details>

<details>
<summary>Hint 3: counting down</summary>

At the end of `Update`, take off as many faces as were written, but never go below 0: the
numbers are unsigned.

</details>

<details>
<summary>Worked solution: a key, and a count</summary>

```cpp
void Clouds::Suspend()
{
    m_on = false;
    m_freshFaces = 6;
}
```

The beginning of `Update`:

```cpp
    if (!settings.enabled)
    {
        Suspend();
        return;
    }
    const bool resuming = !m_on;
    m_on = true;

    // Section 13: a texel keeps a running average of its updates. Anything that changes how the clouds
    // look - a slider, direct sunlight or the sampled sky's content - makes the old values wrong.
    // Resuming also replaces stale history, on each face's next scheduled update.
    if (resuming || !(settings == m_lastSettings) || inputs.sunDirection != m_lastSunDirection ||
        inputs.sunIrradiance != m_lastSunIrradiance || inputs.exposure != m_lastExposure ||
        inputs.skyContentRevision != m_lastSkyContentRevision)
    {
        m_freshFaces       = 6;
        m_lastSettings     = settings;
        m_lastSunDirection = inputs.sunDirection;
        m_lastSunIrradiance = inputs.sunIrradiance;
        m_lastExposure     = inputs.exposure;
        m_lastSkyContentRevision = inputs.skyContentRevision;
    }
```

Further down in `Update`, in place of the line that makes `weight`:

```cpp
    const float    weight = m_freshFaces > 0 ? 1.0f : settings.newWeight;
```

At its end, below the line with `m_nextFace`:

```cpp
    m_freshFaces = m_freshFaces > faces ? m_freshFaces - faces : 0;
```

In `Sky::Update`, in place of its line for the mode "Off":

```cpp
    if (m_mode == SkyMode::Off)
    {
        m_clouds.Suspend();
        return;
    }
```

When you change the demo, the same sky is taken down and set up again. So its memory has to
go, too. In `Clouds::Initialize`, below the line of `m_skySampler`:

```cpp
    // A new history lifetime, even if a later GPU setup step fails.
    m_on = false;
    m_nextFace = 0;
    m_updates = 0;
    m_freshFaces = 6;
    m_lastSettings = {};
    m_lastSunDirection = glm::vec3(0.0f);
    m_lastSunIrradiance = glm::vec3(0.0f);
    m_lastExposure = 0.0f;
    m_lastSkyContentRevision = 0;
```

and as the first lines of `Clouds::Shutdown`:

```cpp
    Suspend();
    m_nextFace = 0;
    m_updates = 0;
    m_lastSettings = {};
    m_lastSunDirection = glm::vec3(0.0f);
    m_lastSunIrradiance = glm::vec3(0.0f);
    m_lastExposure = 0.0f;
    m_lastSkyContentRevision = 0;
```

**The transfer.** You move in every frame, so it would start anew in every frame. The weight
would always be 1, and the grain would be back. What helps is to ask where each texel's
piece of cloud was in the frame before, and to read the old value there. [Chapter 60's
section 12](LightRaysLastFrame.md#12-where-was-this-cell-last-frame) does that for fog.

</details>

### Checkpoint 23: grain that melts, and nothing else

Go through the acceptance of both attempts once more, and then set **Steps** back to 64 and
the weight to 0.25.

## 14. Timing it

**What does all this cost?** Chapter 24, section 9 has a class for that, `GpuTimestamps`.
The clouds need four: one before the march and one after it, and one before the draw and one
after it.

In `Clouds.h`, below the other members (`m_timings` is there already, since section 7):

```cpp
    // Section 14: four timestamps a frame - the march's start and end, the draw's start and end.
    static constexpr uint32_t TIMESTAMP_COUNT = 4;
    GpuTimestamps m_timestamps;
    uint32_t      m_slot = 0;   // this frame's set of four
```

`Initialize` makes them, before the cube, and `Shutdown` destroys them, below the line that
destroys the cube's view:

```cpp
    // Section 14: makes the four timestamps.
    if (auto result = m_timestamps.Initialize(m_context, TIMESTAMP_COUNT); !result) { return result; }
```

```cpp
    m_timestamps.Shutdown();
```

**Work it out:** a slot of timestamps may be read when its frame is over. The clouds do not
know the index of the frame. What do they have that will do as well?

<details>
<summary>Check your answer</summary>

`m_updates`. There is at most one update in a frame, so the slot that was used two updates
ago belongs to a frame that is at least two back. Its fence has been waited for.

</details>

In `Update`, below `m_on = true;`:

```cpp
    // Section 14. The clouds count their own updates, which advance once a frame like the engine's frame
    // index: the slot used FRAMES_IN_FLIGHT updates ago belongs to a frame whose fence has been waited.
    m_slot = m_updates % FRAMES_IN_FLIGHT;
    if (m_timestamps.Read(m_slot))
    {
        m_timings.marchMs = m_timestamps.Milliseconds(0, 1);
        m_timings.drawMs  = m_timestamps.Milliseconds(2, 3);
    }
    drawCloudTimings(m_timings, m_timestamps.Available());
    m_timestamps.Reset(commandBuffer, m_slot);
    m_timestamps.Write(commandBuffer, m_slot, 0);
```

Timestamp 1 comes after the second barrier, above the line with `m_nextFace`:

```cpp
    m_timestamps.Write(commandBuffer, m_slot, 1);
```

and 2 and 3 stand around the draw, in `Draw`, before the pipeline is bound and after `vkCmdDraw`:

```cpp
    m_timestamps.Write(commandBuffer, m_slot, 2);
```

```cpp
    m_timestamps.Write(commandBuffer, m_slot, 3);
```

**`drawCloudTimings`** writes the numbers below the sky's header. It is the last function in
`CloudSettings.cpp`:

```cpp
void drawCloudTimings(const CloudTimings& timings, bool measured)
{
    if (ImGui::Begin("Tone mapping"))
    {
        if (measured)
        {
            // Two short lines, so the window stays clear of the demo picker.
            ImGui::Text("Clouds: noise %.2f ms, once", timings.generateMs);
            ImGui::Text("march %.2f ms, draw %.2f ms a frame", timings.marchMs, timings.drawMs);
        }
        else
        {
            ImGui::TextDisabled("Clouds: this device has no timestamps.");
        }
    }
    ImGui::End();
}
```

Its declaration goes to the end of `CloudSettings.h`:

```cpp
// Appends the timings to the "Tone mapping" window, under Chapter 23's Sky header. Clouds::Update calls
// it; the window was drawn earlier in this ImGui frame, so Begin finds it and adds to its end.
void drawCloudTimings(const CloudTimings& timings, bool measured);
```

`Update` calls it while it records. That works because ImGui's frame is open until the
renderer ends it, after the demo has recorded. The window is there already, and another
`Begin` with its name adds to it.

<a id="clouds-cost-checkpoint"></a>

### Checkpoint 24: what a sky costs

The "Tone mapping" window has two new lines below the header of the sky: the noise, once,
and the march and the draw, in each frame.

**Predict,** and then look:

1. The six faces take turns. Which one is the dearest, and which one costs next to nothing?
2. Which of the three skies costs the most: "Clear", "Scattered" or "Overcast"?
3. You halve the light steps, from 6 to 3. By how much does the number of questions to the
   density fall, for a line that is in the cloud all the way?

<details>
<summary>Check your answers</summary>

1. The one that looks straight up: every line of it meets the layer. The one that looks down
   meets nothing, and the four others are half and half. So the number on the panel goes up
   and down in rounds of six.
2. "Scattered". In an overcast sky a line is finished after a few steps, because nothing
   gets through any more. In a clear one there is nothing to light. A sky full of thin edges
   and gaps keeps a line busy for the longest time. Without a graphics card, on a processor
   alone, the face that looks up took 45 ms for "Clear", 96 ms for "Scattered" and 42 ms for
   "Overcast".
3. From 7 for each step to 4. That is a count, and no time. Empty steps ask only once, so
   the gain that you measure is smaller.

</details>

In a Release build, with the settings as they are, one face takes 0.3 to 0.4 ms on a Radeon
890M. On an RTX 4060 Laptop it is 0.3 ms when the card works at full speed. When the frames
wait for the display it is up to 1.4 ms, because the card slows down in the pauses. The draw
is far below a tenth of a millisecond on both.

What can you turn, if that is too much?

| Setting | What it saves | What it costs |
| --- | --- | --- |
| **Light steps** | the most, in thick clouds | coarser shade |
| **Steps** | questions, on every line: with half the steps, about half of them | grain, which the average has to hide |
| **Faces per frame** | at 1, five sixths of the lines | a face can be six frames old |
| **Octaves** | only arithmetic, and no reads | the white of the clouds |
| `CLOUD_FACE_SIZE` | half the size is a quarter of the lines | softer clouds |

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| No clouds at all | The sky is off, or **Clouds** is unticked. If both are on and the timings are missing in the "Tone mapping" window, the demo does not call `Sky::Update` |
| The clouds stand still, or they do not stay behind when you fly | The demo does not fill in `time` or `cameraPosition` (section 5) |
| Black or speckled spots that never go away | An infinity in the cube, held there by `mix` at a weight of 1 (section 13), or an own light without its limit (section 12) |
| The sun shines through a thick cloud | A line that stops early leaves its last percent open (section 6) |
| Rings around a hole, or stripes in a cloud | The first step has no jitter (section 3) |
| A straight cut through the sky, again every few kilometres | A cell is not wrapped before it is hashed, or a finer noise does not repeat after twice as many cells (section 7) |
| Fog everywhere, and never a gap | The cover multiplies the density in place of cutting it off (section 9) |
| The clouds near the horizon crumble and flicker | The levels are not chosen, or not made (section 9) |
| `SYNC-HAZARD-WRITE-AFTER-WRITE` at `vkCmdBlitImage`, at the start | The first barrier of the noise images names only the compute stage (section 9) |
| With the sun behind you the clouds are dull and blue | **Octaves** is at 1, or **Octave energy** at 0.5 or less (section 11) |
| Now and then a face of the sky is garbage | The first barrier in `Update` comes from `UNDEFINED` (section 13) |
| Grain that never melts | **New sample weight** is at 1, or something in the key changes in every frame (section 13) |
| Clouds that move pull a trail behind them | The weight is too small for the wind and the frame rate (section 13) |
| `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDraw` | The barrier after the march does not name the draw's `FRAGMENT_SHADER` (section 5) |
| A mountain stands in front of clouds that should hide its top | That is how it is: the clouds are behind everything (section 1) |

## Exit check

Run it in the USD viewer with `Basics.usda`, and once in another demo with a sky, under the
[hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] Rerun `GenerateProjects.bat` and build. Whenever a demo with a sky opens, the log has
      a line `Clouds: the noise took N ms on the GPU.`
- [ ] **The sun low and in front of you** (**Elevation** about 12°, **Exposure (stops)** at
      −3, so that the disk stands out from its glow): the disk shows in the gaps between the
      clouds. Behind a thick cloud it is gone.
- [ ] **Forward and Deferred** (Chapter 22) show the same clouds.
- [ ] **The known answer** of checkpoint 9 still holds: 163 and 103.
- [ ] Turn the sky and the clouds off and on. They come back, and the validation layer stays silent.
- [ ] **Is the second barrier needed?** In `Clouds::Update`, let the barrier after the march
      wait for `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` in place of
      `VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT`. Every frame with clouds now reports
      `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDraw`. Put it back.

## Where to go next

- **Light in the air around you.** [Chapter 60](60-Light-Rays-And-Fog.md) fills a room with fog: this chapter's
  law, its step and its phase function, and the shadow map to say which air the sun reaches.
- **Clouds that you can fly through.** March on the screen (section 1), and stop at the
  depth of the scene, so that mountains can stand in the clouds. The density, the light and
  the step stay as they are. New are the way back to the frame before, and the question when
  not to trust it. Chapter 60, [section 12](LightRaysLastFrame.md#12-where-was-this-cell-last-frame) and [section 13](LightRaysLastFrame.md#13-when-not-to-trust-it), teach both, on fog.
- **Better clouds, and their shade on the land.** [Chapter 62](62-Better-Clouds.md) begins here. Its first page
  finds out who blurs these clouds. On its second one the ground goes dark when a cloud
  passes before the sun. Now only the sky knows that it is overcast.
- **Better steps.** Here all steps of a line have the same length. One could go in long
  steps until there is cloud, and then go back and take short ones. And the walk to the sun
  could begin with short steps and end with long ones, because the cloud close by matters
  most.
- **A round earth** (section 12), and then the fade can begin much later.
- **Curl noise.** Schneider's talk of 2017 swirls the places at which the detail is read.
  That turns round crumbs into wisps.
- **The "powder" look.** The same talks darken the very edge of a cloud, where little light
  has been scattered yet. The octaves of section 11 do the opposite there: at the edge all
  of them let the light in. It would be one more factor in `sunLight`.
- **The sea** of Chapter 30 mirrors these clouds: it reads `Sky::CloudCubeView` beside the
  sky's cube.

## Sources

Per-lesson sources and their limits: [Concept sources](ConceptSources.md#compute-vegetation-and-water).

- Andrew Schneider and Nathan Vos, "The Real-time Volumetric Cloudscapes of
  *Horizon: Zero Dawn*", SIGGRAPH 2015, Advances in Real-Time Rendering. The
  weather map, Perlin-Worley shape noise, the height profiles per cloud type,
  coverage applied by remap, erosion by detail noise, the light march, and the
  powder term. Also Schneider's chapter "Real-Time Volumetric Cloudscapes" in
  *GPU Pro 7* (2016).
- Andrew Schneider, "Nubis: Authoring Real-Time Volumetric Cloudscapes with the
  Decima Engine", SIGGRAPH 2017, Advances in Real-Time Rendering. Curl noise,
  and reprojection for screen-space clouds.
- Sébastien Hillaire, "Physically Based Sky, Atmosphere and Cloud Rendering in
  Frostbite", SIGGRAPH 2016, Physically Based Shading in Theory and Practice.
  The energy-conserving integral of one step (section 3), and multiple
  scattering by octaves for real time (section 11). Also Hillaire's
  open-source *TileableVolumeNoise*, whose Perlin-Worley combination section 7
  follows.
- Magnus Wrenninge, Christopher Kulla, and Viktor Lundqvist, "Oz: The Great and
  Volumetric", SIGGRAPH 2013 Talks. The octave approximation of multiple
  scattering and its *a* ≤ *b* condition.
- L. G. Henyey and J. L. Greenstein, "Diffuse radiation in the Galaxy",
  *The Astrophysical Journal* 93, 1941. The phase function of section 6.
- Steven Worley, ["A Cellular Texture Basis Function", SIGGRAPH 1996,
  computation section](https://cedric.cnam.fr/~cubaud/PROCEDURAL/worley.pdf#page=2).
  The nearest-point basis; our one-point grid and unit-distance cap are explicit
  choices in section 7.
- Ken Perlin, "Improving Noise", SIGGRAPH 2002. Gradient noise with the quintic
  fade curve, as Chapter 27, section 2 uses it.

## Appendix — `CloudMarch.comp.glsl`, in file order

GLSL wants a function to be declared before its first use, so the order counts. From top to bottom:

1. the head: the three includes, the five bindings, and the push constants (section 5);
2. the constants: `PI` (6), `SHAPE_SCALE` (7), `DETAIL_SCALE` (9), `WEATHER_SCALE` (8), the
   three of the footprint (9), `LIGHT_MARCH_DISTANCE` (6), `MARCH_REACH` and `FADE_START`
   (12);
3. `windOffset` (10), `weatherAt` (8), `remap01` and `heightProfile` with its three kinds
   (9), and `cloudDensity`;
4. `henyeyGreenstein` and `cloudPhase` (6 and 11), `opticalDepthToSun` (6 and 9), `sunLight`
   (11) and `skyAmbient` (6);
5. `marchClouds`, `debugView` and `main`.

Four functions have grown over several sections, and so has `Clouds.h`. This is how they
end. (The order of your members may be another one.)

<details>
<summary><code>cloudDensity</code></summary>

```glsl
// Section 5, grown by section 9: how much cloud there is at p, 0 to 1. `withDetail` is false for the
// light march, which does not need the edges' fine detail (section 9). `footprint` is how wide, in
// metres, the cube texel this sample belongs to is at p's distance; it picks the mip levels (section 9).
float cloudDensity(vec3 p, bool withDetail, float footprint)
{
    float height = (p.y - clouds.bottom) / (clouds.top - clouds.bottom);   // 0 at the base, 1 at the top
    if (height <= 0.0 || height >= 1.0) { return 0.0; }
    if (clouds.uniformLayer != 0u)      { return 1.0; }   // section 5: a slab with a known answer

    // Section 9. The shape: Perlin-Worley blobs, carved by their own smaller Worley billows.
    vec3  shapePosition = p - windOffset();
    float shapeLod      = log2(max(footprint / SHAPE_TEXEL, 1.0));
    vec4  shape         = textureLod(shapeVolume, shapePosition / SHAPE_SCALE, shapeLod);
    float billows       = shape.g * 0.625 + shape.b * 0.25 + shape.a * 0.125;
    float density       = remap01(shape.r, (1.0 - billows) * clouds.billows, 1.0);

    // Tall where the type is tall, then only what coverage lets through.
    vec2 weather = weatherAt(p);
    density *= heightProfile(height, weather.y);
    density  = max(density + weather.x - 1.0, 0.0);
    if (!withDetail || density <= 0.0) { return density; }

    // The edges, eaten by small Worley noise that drifts a little faster than the shape, so the edges
    // churn while the clouds hold together (section 10). Its own mip level: its texels are smaller.
    float detailLod = log2(max(footprint / DETAIL_TEXEL, 1.0));
    vec3  detail    = textureLod(detailVolume, (p - 1.5 * windOffset()) / DETAIL_SCALE, detailLod).rgb;
    float wisps     = detail.r * 0.625 + detail.g * 0.25 + detail.b * 0.125;
    return remap01(density, (1.0 - wisps) * clouds.erosion, 1.0);
}
```

</details>

<details>
<summary><code>marchClouds</code></summary>

```glsl
// Sections 3, 5, 6, 9, 11, and 12: one ray through the layer, as premultiplied color (Chapter 21 section
// 5): rgb is the light that reaches the eye from the clouds; a is their opacity, 1 - transmittance.
vec4 marchClouds(vec3 direction, inout uint random)
{
    vec3 eye = clouds.origin.xyz;

    // Section 3: where the ray is inside the layer. It climbs direction.y metres per metre travelled,
    // so it reaches an altitude h after (h - eye.y) / direction.y metres.
    float reach = MARCH_REACH;
    float start = (clouds.bottom - eye.y) / direction.y;
    float end   = min((clouds.top - eye.y) / direction.y, reach);
    if (start >= end) { return vec4(0.0); }

    float stepLength = (end - start) / float(clouds.steps);
    float t          = start + stepLength * randomFloat(random);   // section 3: jitter the first step

    float cosAngle = dot(direction, clouds.toSun.xyz);
    vec3  ambient  = skyAmbient();

    vec3  light         = vec3(0.0);
    float transmittance = 1.0;
    for (uint i = 0u; i < clouds.steps; ++i, t += stepLength)
    {
        vec3  p         = eye + direction * t;
        float footprint = t * TEXEL_ANGLE;   // section 9: how wide this texel is, out here
        float density   = cloudDensity(p, true, footprint);
        if (density <= 0.0) { continue; }

        // Section 6: the sky lights the top of a cloud more than its base, which the cloud above shades.
        float height    = (p.y - clouds.bottom) / (clouds.top - clouds.bottom);
        vec3  scattered = sunLight(opticalDepthToSun(p, footprint), cosAngle) + ambient * mix(0.3, 1.0, height);

        // Section 3: this step's own share of the light, and of the transmittance.
        float stepTransmittance = exp(-density * clouds.extinction * stepLength);
        light         += transmittance * (1.0 - stepTransmittance) * scattered;
        transmittance *= stepTransmittance;
        // Nothing behind this point would show - except the sun's disk, which is tens of thousands of
        // times brighter than the sky: 1% of it is still white. So a ray that stops here is opaque.
        if (transmittance < 0.01)
        {
            transmittance = 0.0;
            break;
        }
    }

    // Section 12: far clouds fade into the sky in front of them. And the clouds' own light, light
    // divided by the opacity, stops at the 60000 Chapter 23 holds the sun's disk to: past the largest
    // half float, 65504, the cube would hold infinity. Clamped per unit of opacity, not as a sum, so a
    // thin cloud drawn over the disk stays below 65504 too.
    float fade = 1.0 - smoothstep(FADE_START * reach, reach, start);
    return vec4(min(light, vec3(60000.0 * (1.0 - transmittance))), 1.0 - transmittance) * fade;
}
```

</details>

<details>
<summary><code>debugView</code></summary>

```glsl
// Section 5: the debug views, unlit and opaque, so the sky behind does not show through.
vec4 debugView(vec3 direction, inout uint random)
{
    vec3 eye = clouds.origin.xyz;
    if (clouds.debugView == CLOUD_VIEW_TRANSMITTANCE)
    {
        return vec4(vec3(1.0 - marchClouds(direction, random).a), 1.0);
    }
    float altitude = clouds.debugView == CLOUD_VIEW_COVERAGE ? clouds.bottom : clouds.sliceAltitude;
    float t        = (altitude - eye.y) / direction.y;
    if (t > MARCH_REACH) { return vec4(0.0, 0.0, 0.0, 1.0); }
    vec3 p = eye + direction * t;
    if (clouds.debugView == CLOUD_VIEW_COVERAGE) { return vec4(weatherAt(p), 0.0, 1.0); }
    return vec4(vec3(cloudDensity(p, true, t * TEXEL_ANGLE)), 1.0);
}
```

</details>

<details>
<summary><code>Clouds::Update</code>, in <code>Clouds.cpp</code></summary>

```cpp
void Clouds::Update(VkCommandBuffer commandBuffer, const CloudSettings& settings, const CloudInputs& inputs)
{
    if (!settings.enabled)
    {
        Suspend();
        return;
    }
    const bool resuming = !m_on;
    m_on = true;

    // Section 14. The clouds count their own updates, which advance once a frame like the engine's frame
    // index: the slot used FRAMES_IN_FLIGHT updates ago belongs to a frame whose fence has been waited.
    m_slot = m_updates % FRAMES_IN_FLIGHT;
    if (m_timestamps.Read(m_slot))
    {
        m_timings.marchMs = m_timestamps.Milliseconds(0, 1);
        m_timings.drawMs  = m_timestamps.Milliseconds(2, 3);
    }
    drawCloudTimings(m_timings, m_timestamps.Available());
    m_timestamps.Reset(commandBuffer, m_slot);
    m_timestamps.Write(commandBuffer, m_slot, 0);

    // Section 13: a texel keeps a running average of its updates. Anything that changes how the clouds
    // look - a slider, direct sunlight or the sampled sky's content - makes the old values wrong.
    // Resuming also replaces stale history, on each face's next scheduled update.
    if (resuming || !(settings == m_lastSettings) || inputs.sunDirection != m_lastSunDirection ||
        inputs.sunIrradiance != m_lastSunIrradiance || inputs.exposure != m_lastExposure ||
        inputs.skyContentRevision != m_lastSkyContentRevision)
    {
        m_freshFaces       = 6;
        m_lastSettings     = settings;
        m_lastSunDirection = inputs.sunDirection;
        m_lastSunIrradiance = inputs.sunIrradiance;
        m_lastExposure     = inputs.exposure;
        m_lastSkyContentRevision = inputs.skyContentRevision;
    }

    const uint32_t faces  = static_cast<uint32_t>(std::clamp(settings.facesPerFrame, 1, 6));
    const float    weight = m_freshFaces > 0 ? 1.0f : settings.newWeight;
    const shared::CloudMarchParameters parameters = MarchParameters(settings, inputs, weight);

    // Section 5. Into the march: last frame's draw sampled the cube in its fragment shader, and the march
    // reads and writes it as storage.
    transitionImage(commandBuffer, m_cube,
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_marchPipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_marchLayout, 0, 1, &m_marchSet, 0, nullptr);
    vkCmdPushConstants(commandBuffer, m_marchLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(parameters), &parameters);
    // One dispatch for all of this frame's faces: z counts them, on from parameters.face.
    constexpr uint32_t GROUP = 8;   // the shader's local_size_x and _y
    vkCmdDispatch(commandBuffer, groupCount(CLOUD_FACE_SIZE, GROUP), groupCount(CLOUD_FACE_SIZE, GROUP), faces);

    // Out of the march: the draw, later this frame, samples what it wrote.
    transitionImage(commandBuffer, m_cube,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);

    m_timestamps.Write(commandBuffer, m_slot, 1);

    m_nextFace   = (m_nextFace + faces) % 6;
    m_freshFaces = m_freshFaces > faces ? m_freshFaces - faces : 0;
    ++m_updates;
}
```

</details>

<details>
<summary><code>Clouds.h</code></summary>

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Volumetric clouds, marched into a cube of their own and drawn over the sky (Chapter 28)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/Clouds.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/CloudSettings.h"
#include "PillowFort/VulkanGraphics/GpuTimestamps.h"
#include "PillowFort/VulkanGraphics/SceneTargets.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include "CloudTypes.h"   // CLOUD_* sizes, CloudMarchParameters
#include "SkyTypes.h"     // Chapter 23: SkyDrawParameters, which the draw pushes

#include <glm/glm.hpp>
#include <vulkan/vulkan.h>
#include <vma/vk_mem_alloc.h>

#include <cstdint>

namespace pf::vulkan_graphics {

// What the clouds need from the sky each frame (section 5).
struct CloudInputs
{
    glm::vec3 sunDirection{ 0.0f, -1.0f, 0.0f };   // the way sunlight travels, unit: SkyInputs'
    glm::vec3 sunIrradiance{ 0.0f };               // SkyInputs'; zero: the clouds are lit by the sky alone
    glm::vec3 cameraPosition{ 0.0f };              // the cube is seen from here
    float     time     = 0.0f;                     // seconds: moves the wind
    float     exposure = 1.0f;                     // the sky's 2^stops, so the clouds match the cube
    uint64_t  skyContentRevision = 0;              // recorded sky content, independent of the view handle
};

// One image of noise and its mip chain (section 7): sampled through `view`, every level, and written by
// the generation pass through `storageView`, level 0 alone.
struct NoiseImage
{
    VkImage       image       = VK_NULL_HANDLE;
    VmaAllocation allocation  = VK_NULL_HANDLE;
    VkImageView   view        = VK_NULL_HANDLE;
    VkImageView   storageView = VK_NULL_HANDLE;
    VkExtent3D    extent{};
    uint32_t      mipLevels   = 0;
};

// The clouds. Chapter 23's Sky owns one: Initialize and Shutdown with the sky's, Update at the end of the
// sky's Update, and Draw right after the sky's own draw.
class Clouds
{
public:
    Clouds() = default;
    Clouds(const Clouds&) = delete;
    Clouds& operator=(const Clouds&) = delete;

    // The cloud cube, its sets and pipelines, and the noise, made here once. skyCube and skySampler are
    // the sky's own: the march reads the sky for its ambient light.
    InitializationResult Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                    const SceneFormats& formats, VkImageView skyCube, VkSampler skySampler);
    void Shutdown();   // device idle first; safe after a partial Initialize

    // In Record, before the scene pass, after the sky's bake: marches this frame's faces of the cube.
    void Update(VkCommandBuffer commandBuffer, const CloudSettings& settings, const CloudInputs& inputs);
    // No GPU work. Keep the consumed lighting key; fresh faces replace it when updates resume.
    void Suspend();

    // Inside the scene pass, right after the sky: blends the cube over it. `draw` is the value the sky
    // pushed for its own draw: the clouds reuse its vertex shader (Chapter 23).
    void Draw(VkCommandBuffer commandBuffer, const shared::SkyDrawParameters& draw) const;

    // Premultiplied: rgb the light the clouds send each way, a their opacity. For reflections (Chapter 30).
    VkImageView CubeView() const { return m_cubeView; }

private:
    InitializationResult CreateCube();          // section 4
    InitializationResult CreateDescriptors();   // section 4
    InitializationResult CreateNoise();         // section 7
    InitializationResult GenerateNoise();       // section 7
    InitializationResult CreateDrawPipeline();  // section 4
    InitializationResult CreateMarchPipeline(); // section 5
    shared::CloudMarchParameters MarchParameters(const CloudSettings& settings, const CloudInputs& inputs,
                                                 float weight) const;   // section 5

    VulkanContext   m_context;                          // copies of borrowed handles
    VkPipelineCache m_pipelineCache = VK_NULL_HANDLE;   // borrowed
    SceneFormats    m_formats;
    VkImageView     m_skyCube    = VK_NULL_HANDLE;      // borrowed from the sky
    VkSampler       m_skySampler = VK_NULL_HANDLE;      // borrowed: linear, clamped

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

    // Section 7: the noise, and the one sampler all three are read through.
    NoiseImage m_shape;                            // 128^3, with mips
    NoiseImage m_detail;                           // 32^3, with mips
    NoiseImage m_weather;                          // 512^2
    VkSampler  m_noiseSampler = VK_NULL_HANDLE;    // linear between texels and levels, repeating

    // Sections 5 and 13: which faces come next, and when the old texels must not be averaged in.
    bool          m_on         = false;   // the last Update marched, so Draw draws
    uint32_t      m_nextFace   = 0;
    uint32_t      m_updates    = 0;       // counts Updates: seeds the jitter, picks the timestamp slot
    uint32_t      m_freshFaces = 6;       // faces still to be written at weight 1
    CloudSettings m_lastSettings;
    glm::vec3     m_lastSunDirection{ 0.0f };
    glm::vec3     m_lastSunIrradiance{ 0.0f };
    float         m_lastExposure = 0.0f;
    uint64_t      m_lastSkyContentRevision = 0;

    // Section 14: four timestamps a frame - the march's start and end, the draw's start and end.
    static constexpr uint32_t TIMESTAMP_COUNT = 4;
    GpuTimestamps m_timestamps;
    uint32_t      m_slot = 0;   // this frame's set of four
    CloudTimings  m_timings;
};

} // namespace pf::vulkan_graphics
```

</details>

Optional, before 29: [Chapter 60](60-Light-Rays-And-Fog.md) puts this chapter's fog into the USD viewer's scenes, and the
sun's beams with it. [Chapter 62](62-Better-Clouds.md) gives these clouds firm, torn edges, and lets them shade the land. You can take the
two in any order.

Next: [29 — The FFT Ocean](29-FFT-Ocean.md)
