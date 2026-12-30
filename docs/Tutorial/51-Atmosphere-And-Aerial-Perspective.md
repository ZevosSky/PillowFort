# 51 — Atmosphere And Aerial Perspective

> **The finished program.** You work in it on this page. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Goal:** one cause for three colors: the blue of the sky, the red of the evening sun, and the pale
blue of far mountains. You find out what air does with light. Then the sky, the sunlight and
everything that is far away ask the same air.

**Form:** problems over the assembled reference, one of them with a prepared
Starter/Solution pair. You work in your `reference-main` checkout. The finished program there
has this chapter in it already. So you look first. Then you write three short pieces
yourself, put those that are shader code in the place of the finished ones, and compare the
pictures.

### Checkpoint route

| Checkpoint | What you do | What you find out |
| --- | --- | --- |
| 1, start of section 1 | Let the sun go down, under two skies | What does not fit together under the first one |
| 2, end of section 1 | Write a function in PowerShell | What gets to you from a white house 20 km away |
| 3, end of section 3 | Write a sum for each place in a table | Whether the light is still the same |
| 4, end of section 4 | Take the air away, and change one thing after the other | What color the sky has then, and what has to be worked out anew |
| 5, start of section 5 | Look at far mountains through thin and thick air | What the air does to dark things, and what to bright ones |
| 6, end of section 5 | Write what the air makes of a color | Whether the island is still the same |
| 7, in section 7 | Measure | What costs time, and what does not |

**ROADMAP:** step 21+ — a renderer refinement.

**Module:** `Atmosphere` in `Source/PillowFort/VulkanGraphics/` makes a few small images with the
compute shaders in `Shaders/Atmosphere/`. Chapter 23's `Sky` owns it. The surfaces read the
images in `Shaders/Include/AtmosphereSampling.glsl`.

**Read after:** Chapter 24. This is a side branch. Chapters 49 and 50 do not need it, and the way
back is at the end.

**Prerequisites:** from earlier chapters:

- Chapter 23: a sky as light from every direction
  ([section 1](23-The-Sky.md#1-what-a-sky-is-light-that-arrives-from-a-direction)), and the sky
  that was painted by a formula ([section 6](23-The-Sky.md#6-a-sky-computed-from-the-sun)).
- Chapter 24: the light of the sky on things
  ([section 4](24-Image-Based-Lighting.md#4-the-diffuse-cube-and-the-switch)), and a table that is
  worked out once ([section 7](24-Image-Based-Lighting.md#7-the-lookup-table-equal-shares-of-a-lobe)).
- Chapter 20: an image that a compute shader writes
  ([section 4](20-Compute-Fundamentals.md#4-storage-images)).

**Where it holds:** near the ground, with the eye at most 1,500 m above it. There are no
clouds in it (Chapter 28), and no beams of light (Chapter 60).

---

# Part 1 — What is left of the light (sections 1–2)

## 1. Optical Depth Has No Units

### Checkpoint 1: let the sun go down

Start the finished program. In PowerShell, at the root of your checkout:

```powershell
.\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe --demo Meshes --sky sun --clouds 0
```

(If the file is not there, run `GenerateProjects.bat` and build `SandboxGame` in Debug.)

A red cube, a blue ball and a flat green one stand on a grey ground, under the sky that
Chapter 23 has painted. The sun is behind you. In the panel **Meshes**, drag **Elevation**
slowly from 63 down to 2. Look at the sky, and then at the sides of the cube and the balls
that face the sun. (If a panel covers the cube, turn the picture: drag it with the left
mouse button.) **What does not fit together?**

<details>
<summary>Check your answer</summary>

The sky says that it is evening. It has got dark. The cube and the balls say that it is
noon. Where they face the sun they are as bright as before, and the light on them is as
white as before. Somebody has painted a sky for a low sun, but the sunlight has not been
told.

</details>

Now the other sky. In the sidebar choose **Render**, open **Sky**, and set **Mode** to
**Physical atmosphere**. Go back to **Scene**, and drag the sun up to 60, and slowly down to
2 again. (This sky is darker. If you want to see more of it, set **Exposure (stops)** to 2.)

**Work it out:** at 2 degrees the red cube still shines, in a deep red. The blue ball is not
blue any more, but a dirty brown. What has happened to the light?

<details>
<summary>Check your answer</summary>

There is no blue left in it. A blue ball is blue because it sends back the blue part of the
light, and only little of the rest. And red there still is, so the red cube shines.

</details>

### Each Kilometre Takes Its Share

A low sun sends its light a long way through the air: 930 km at 2 degrees, and only 110 at
63. On its way the light loses something, and more of the blue than of the red. How much?

**Work it out:** take some air of which one kilometre lets 82 % of the light through. How
much comes through 2 km, how much through 3 km, and how much through none?

<details>
<summary>Check your answers</summary>

0.82 · 0.82 = 0.67, and 0.55 after 3 km. After 0 km it is 1, all of it. Each kilometre takes
its share of what is *left*.

</details>

So after d kilometres it is 0.82 to the power of d. One usually writes this with the number e:

$$
T = e^{-\sigma \cdot d}
$$

- σ is the **extinction**. It says how much a kilometre takes away. Here it is 0.2 per
  kilometre, because e to the power of −0.2 is 0.82.
- σ · d is the **optical depth** τ. A number *per kilometre* times kilometres has no unit any more.
- T is the **transmittance**, the part that is left. It goes from 1 down to 0.

<a id="ch51-transmittance"></a>

### Attempt CH51-transmittance: what is left

Write a function in PowerShell, `Get-Rest`. You give it an extinction per *kilometre*, and a
distance in *metres*, because all distances in our scenes are in metres. It returns T.

**Acceptance:** with an extinction of 0.2 it says 1 for 0 m, 0.5488 for 3,000 m, and for
6,000 m the square of that, 0.3012. Then checkpoint 2.

**Transfer:** somebody gives you the extinction per *metre*, 0.0002. What do you change? And
what comes out if you change two things?

<details>
<summary>Hint 1: the units</summary>

The extinction is per kilometre. How many kilometres are 3,000 m?

</details>

<details>
<summary>Hint 2: e in PowerShell</summary>

`[Math]::Exp(x)` is e to the power of x. Look at the sign: with more air, less light must
come through.

</details>

<details>
<summary>Hint 3: which part?</summary>

1 − T would be the part that is lost. You want the other one. With no way or no air the
exponent is 0, and e to the power of 0 is 1. So nothing is lost then.

</details>

<details>
<summary>Worked solution: one line</summary>

```powershell
function Get-Rest($perKilometre, $metres) { [Math]::Exp(-$perKilometre * $metres / 1000) }
```

**The transfer.** The `/ 1000` goes, and nothing else changes. If you also make 0.2 out of
the 0.0002, three metres take away as much as three kilometres should.

</details>

### Checkpoint 2: a white house, 20 km away

Close to the ground, a kilometre of clear air has these extinctions: 0.0102 for red, 0.0180
for green, 0.0375 for blue. A white house stands 20 km away from you. **Predict:** which
part of its red light gets to you, and which part of its blue light? Then ask your function:

```powershell
foreach ($perKilometre in 0.0102, 0.0180, 0.0375) { Get-Rest $perKilometre 20000 }
```

<details>
<summary>What you get</summary>

0.82, 0.70 and 0.47. More than half of the blue is gone. After 100 km it is 0.36, 0.17 and 0.02.

</details>

---

## 2. Density Changes With Height

Higher up, the air gets thinner. At a height of h kilometres there is e to the power of −h /
8 of what there is at the ground. Dust and haze stay lower: for them it is −h / 1.2. The two
also take light away in different ways. At the ground, in each kilometre:

| | Red | Green | Blue |
| --- | --- | --- | --- |
| The air itself | 0.0058 | 0.0136 | 0.0331 |
| Dust and haze | 0.0044 | 0.0044 | 0.0044 |

Added up from the ground to the top, that is as much air as there is in 8 km close to the
ground, and as much dust as in 1.2 km.

**Work it out:** the sun stands straight above you. Which part of its red, green and blue
light gets down to you? (For red, begin with 0.0058 · 8 + 0.0044 · 1.2.)

<details>
<summary>Check your answers</summary>

| | Optical depth | What is left |
| --- | --- | --- |
| Red | 0.052 | 0.950 |
| Green | 0.114 | 0.892 |
| Blue | 0.270 | 0.763 |

</details>

**Work it out:** in the evening, with the sun 2 degrees above the horizon, there is 19 times
as much air in the way. What is left now? You need no new sum for this. Think of the
kilometres in section 1.

<details>
<summary>Check your answer</summary>

Each of the three numbers to the power of 19: 0.38 of the red, 0.11 of the green, 0.006 of
the blue. The program comes to 0.37, 0.12 and 0.006. The sun of `Meshes` is (0.90, 0.85,
0.80), and so something white has the bytes (156, 88, 16) in its light, a deep orange.

</details>

So the evening sun is red, because its light has a longer way. Nobody has to paint it.

<details>
<summary>How long is the way through the air?</summary>

The earth is a ball with a radius of 6360 km here, and the air ends at 6460 km. On a flat
earth, a sun at 2 degrees would have 29 times as much air before it, and not 19.

You stand at the distance r from the middle of the earth, and look in a direction whose
angle with "straight up" has the cosine μ. After t kilometres you are at the distance √(r² +
2rμt + t²) from the middle. Where this is 6460, the air ends. With b = r · μ that is a
quadratic equation, and its positive answer is

$\displaystyle t = -b + \sqrt{b^2 + (6460 - r)(6460 + r)}$

Try it from a height of 1 km, r = 6361. Straight up, b is 6361, and t = 99 km. For the
ground put 6360 in the place of 6460, and take the smaller answer. Straight down, b is
−6361, and that gives 1 km.

If a line of sight to the sun meets the ground, no sunlight comes along it. It is night.

</details>

You know what is left of the light, for every sun and every distance. This is a good place
to stop for a day.

---

# Part 2 — A table, and a sky (sections 3–4)

## 3. One Table For All Sunlight

Each pixel of the ground has to know how much of the sunlight gets to it. The program adds
this up in 128 steps, along the way to the sun.

**Work it out:** how many steps is that in a picture of 1280 × 720? And on what does the sum
depend? Think of two pixels. What must be the same for both, so that they can share one
result?

<details>
<summary>Check your answers</summary>

118 million, in every frame.

It depends on how high the place is, and how high the sun stands above its horizon. (And on
how much air there is, but that is the same for all.) It does not depend on where you look,
nor on the color of the sun.

</details>

So the sums can be done once, and kept in a small image: 256 columns for the angle of the
sun, and 64 rows for the height of the place. That is a **lookup table**, or LUT, as in
Chapter 24, section 7.

**Work it out:** the rows go from the ground up to 100 km. What would be wrong with one row
for every 1.6 km?

<details>
<summary>Check your answer</summary>

Most of the dust lies below 1.2 km. There the table would have a single row.

So row k stands for a height of (k / 63)² · 100 km. The second row is at 25 m, and the last
one at 100 km. The columns are laid out in the same way: most of them are close to the
horizon, where the light changes fastest.

</details>

(Ways that meet the ground are not in the table. The shader asks for them first, and then
the answer is 0.)

<a id="ch51-atmosphere-lut"></a>

### Attempt CH51-atmosphere-lut: one sum for each texel

Write the end of `Shaders/Atmosphere/Transmittance.comp.glsl`, in an empty file. This stands
before it:

```glsl
    // Each texel stands for a place, originHeight kilometres high, and for a sun. mu is the
    // cosine of the angle between the way to the sun and the way straight up.
    // radius: how far the place is from the middle of the earth, in kilometres.
    float distance = atmosphereTopDistanceHeight(originHeight, mu);   // to the end of the air, in kilometres

    // Yours: add up the optical depth of this way, and store what is left of the light.
```

And you can use this:

```glsl
// t kilometres along the way you are this high, in kilometres:
float pointRadius = sqrt(radius*radius + t*t + 2.0*radius*mu*t);
float height      = originHeight + (t*t + 2.0*radius*mu*t)/(pointRadius + radius);

// How much of the red, the green and the blue a kilometre takes away at this height:
vec3 atmosphereExtinction(float heightKm, float density)
```

- Go along the way in 128 equal steps, and ask for the height in the *middle* of each of them.
- `parameters.sunDirectionDensity.w` is the density that you set in the panel. It is 1 at the start.
- `imageStore(outputTransmittance, pixel, ...)` takes a `vec4`. Its alpha is 1.

**Acceptance:** first on paper. Somebody sets the density to 0. What stands in every texel
then? Then checkpoint 3.

**Transfer:** a texel holds 0.5. You double the density. What does it hold now? And which
texels change when you turn round?

<details>
<summary>Hint 1: what you add up</summary>

In each step, what a kilometre takes away at this height, times the length of the step.
Three colors are three sums, but one `vec3` does all of them.

</details>

<details>
<summary>Hint 2: the middle of a step</summary>

The first step begins at 0. Its middle is half a step away from there.

</details>

<details>
<summary>Hint 3: what you store</summary>

The sum is the optical depth. Who reads the table wants to know what is *left*. `exp` takes
a `vec3`, too.

</details>

<details>
<summary>Worked solution: 128 steps, and one store</summary>

```glsl
    vec3 depth = vec3(0);
    const uint count = 128u;
    float stepSize = distance / float(count);
    for (uint i=0u;i<count;++i)
    {
        float t = (float(i)+0.5)*stepSize;
        float pointRadius=sqrt(radius*radius+t*t+2.0*radius*mu*t);
        float height=originHeight+(t*t+2.0*radius*mu*t)/(pointRadius+radius);
        depth += atmosphereExtinction(height,parameters.sunDirectionDensity.w)*stepSize;
    }
    imageStore(outputTransmittance,pixel,vec4(exp(-depth),1));
```

Without air every sum is 0, and each texel holds 1.

**The transfer.** 0.25. Twice the depth is the square of what was left. And nothing changes
when you turn round.

(Why is the height worked out in such a roundabout way? You could take 6360 off
`pointRadius`. But around 6360 a `float` goes in steps of half a metre. The sums of section
4 begin at your eye, and there half a metre matters.)

</details>

### Checkpoint 3: the same light

First keep the finished program, so that you can compare with it. (If you have
`..\SandboxGame-finished` from Chapter 50, you need no second one.)

```powershell
Copy-Item -Recurse .\Build\Artifacts\Debug\SandboxGame ..\SandboxGame-finished
```

Then open `Shaders/Atmosphere/Transmittance.comp.glsl`, and put your lines in the place of
everything after the line with `float distance`, up to the last `}` of the file. That one
stays. Build `SandboxGame` in Debug. (`git restore` and the name of the file brings the
finished one back.) Paste this into PowerShell, and again whenever you open a new window.
(In a window of Chapter 50, too. Its `Compare-Pictures` has the same name and wants other
things.)

```powershell
$finished = '..\SandboxGame-finished\SandboxGame.exe'
$mine     = '.\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe'
. .\Tests\TutorialHarness\ImageArtifacts.ps1

# Draws one picture with the finished program and one with yours, and counts the pixels that differ.
function Compare-Pictures
{
    Remove-Item Build\finished.bmp, Build\mine.bmp -ErrorAction Ignore
    & $finished @args --sky atmosphere --clouds 0 --fixed-dt 0.016 --frames 8 --capture-output Build\finished.bmp | Out-Null
    & $mine     @args --sky atmosphere --clouds 0 --fixed-dt 0.016 --frames 8 --capture-output Build\mine.bmp     | Out-Null
    [TutorialImageDiff]::Compare("$PWD\Build\finished.bmp", "$PWD\Build\mine.bmp", 1).ChangedPixels
}
```

Compare two pictures: pillars with the sun at 35 degrees, and a meadow with the sun at 2.

```powershell
Compare-Pictures --demo USD --scene ShadowTest.usda
Compare-Pictures --demo Grass --grass-sun-elevation 2
```

The first one must be 0. The meadow can differ in a few pixels, because its blades are made
in another order each time.

<details>
<summary>If they differ in many pixels</summary>

Run the line with the pillars once more, and look at both pictures, `Build\finished.bmp` and
`Build\mine.bmp`.

| What you see | What is wrong |
| --- | --- |
| The sunlight is dim and blue in the middle of the day | You have stored the sum itself |
| It is dark red in the middle of the day | Every step has asked for the height of the first one |
| It is too bright, and bluish | The sign |
| You see no difference, but very many pixels are counted | Not the middle of each step |

</details>

---

## 4. Where The Lost Light Goes

**Work it out:** when the sun stands straight above, its light has lost 24 % of its blue on
the way down, and only 5 % of its red. Where are these 24 %?

<details>
<summary>Check your answer</summary>

In the sky. The air does not swallow the light. It sends it off in other directions, and
some of it to you. That is why the sky is blue.

</details>

This is called **scattering**. (Air scatters everything that it takes away. Dust swallows a
tenth.) So the color of the sky in one direction is a sum again, this time along your line
of sight. In each step four numbers are multiplied:

1. what is left of the sunlight when it gets there,
2. how much of it the air there scatters,
3. which part of that goes in your direction,
4. what is left of that on the way to your eye.

**Work it out:** which of the four can you answer already?

<details>
<summary>Check your answer</summary>

Three. The first is in the lookup table. The second is in the table of section 2: all that
the air takes away, and nine tenths of what the dust takes away. The fourth is the law of
section 1 once more, for the way to your eye. The shader adds up that depth while it goes
along.

</details>

The third one is new. It is called the **phase function**.

- The air scatters almost evenly: twice as much forward and backward as to the side.
- Dust sends most of it nearly straight on. Exactly in the old direction it is 45 times as
  much as if the light were spread evenly, and to the side it is a sixth.

**Work it out:** in which part of the sky do you see the dust most? And which color does it
have there?

<details>
<summary>Check your answer</summary>

Right around the sun. There you look against the light, and the dust sends it straight on,
to you. It takes away the same of every color, so this glow is white by day, and as red as
the light itself in the evening. Chapter 23 had to paint it.

</details>

<details>
<summary>The two formulas, and their names</summary>

Let c be the cosine of the angle by which the light is turned: 1 straight on, 0 to the side,
−1 back. Compared with light that is spread evenly, it is

- for the air: ¾ · (1 + c²). This is **Rayleigh** scattering. In the shader it is
  `ATM_RAYLEIGH` and `atmosphereRayleighPhase`.
- for dust: (1 − g²) / (1 + g² − 2 · g · c)^1.5, with g = 0.8. The formula is by Henyey and
  Greenstein. Scattering by such large grains is called **Mie** scattering:
  `ATM_MIE_SCATTER` and `atmosphereMiePhase`. With g = 0 it would be spread evenly.

Put in c = 1 and c = 0 for the dust: 45 and 0.17.

</details>

### Light That Is Scattered Twice

What has been scattered once can be scattered again, and again. To follow all of it would
take very long. The program makes it simple: at each place, a part f of the scattered light
comes back from the air around, and every time it is the same part.

**Work it out:** let the light after the first time be L, and f a quarter. How much is it
all together, in the end?

<details>
<summary>Check your answer</summary>

L + L / 4 + L / 16 + ... = L / (1 − 1/4) = 1.33 · L. The program works out L and f for 32
heights and 32 angles of the sun. That is one more small table.

</details>

And a line of sight that goes down ends at the ground. There the program adds the light of a
plain lit ground, seen through the air. Without it everything below the horizon would be
black.

### Checkpoint 4: without air

Start `Meshes` once more:

```powershell
& $mine --demo Meshes --sky atmosphere --clouds 0
```

This time you need panels from **Scene** and from **Render** at once. So click on **...** at
the upper edge, and choose **Floating windows**. In **Tone mapping**, open **Sky**.

**Predict** each of these, and then do it. (For a start from PowerShell there are
`--atmosphere-density` and `--atmosphere-multiple`.)

1. **Atmosphere density** is 0. Which color does the sky have, and which one does
   the sunlight have in the evening?
2. The density is 4, and the sun stands at 10 degrees.
3. The density is 1 again, and **Atmosphere multiple scattering** is off.

<details>
<summary>What you see</summary>

1. The sky is black, and the sunlight is white at every hour. So it is on the moon.
2. It is a red evening already. What was left with a density of 1, (0.75, 0.53, 0.22), is
   taken to the power of 4: (0.32, 0.08, 0.002).
3. The sky gets a little darker, and its blue most of all. With the sun at 35 degrees, the
   sky close to the horizon, away from the sun, goes from (115, 129, 125) to (110, 119,
   107).

</details>

At the bottom of **Tone mapping** a line counts how often the images have been made.
`optical updates` counts the two tables. `aerial updates` counts what is made for your own
place: the sky as you see it, and the volumes of the next section.

Choose **Fly**. **Predict** which of the two goes up when you turn round, when you fly
straight up, when you drag the sun, and when you change the density. Then try it.

<details>
<summary>Check your answers</summary>

| You | `optical updates` | `aerial updates` | Because |
| --- | --- | --- | --- |
| turn round | no | no | All directions are there already |
| fly up | no | yes | There is less air above you, and you see beyond the old horizon |
| drag the sun | no | yes | The tables have every height of the sun already. The sky has not |
| change the density | yes | yes | Everything depends on it |

With the sun and the density, Chapter 24's cubes are made again, too, because the sky's
light on things changes. When you fly they are not. For them the eye stays at a height of 1
m.

</details>

This is a good place to stop for a day.

---

# Part 3 — The air in front of things (sections 5–7)

## 5. The Air Before A Mountain

### Checkpoint 5: thin air and thick air

```powershell
& $mine --demo Horizon --sky atmosphere --clouds 0 --tone-curve aces --ui-section render
```

This is the island of the later chapters, seen from a height of 1,000 m. On the left, far
away, are mountains with snow on them. Hold the right mouse button, and turn left, until
they stand beside the panel. Then open **Sky**, and drag **Atmosphere density** from 0
slowly up to 4.

First look at the ground close to you. It gets darker and yellower. That is the sunlight of
section 2, which loses its blue on the way down. Then look at the mountains. **What else
happens to their dark woods, and what to their snow?**

<details>
<summary>Check your answer</summary>

The dark woods get lighter, and bluer. The snow does not. It even gets a little darker than
something white close to you.

The air in between does two things. It takes away a part of the light that comes from the
mountain, and most of the blue. And it sends you light of its own: sunlight that it has
scattered, the same as in the sky. For something dark the second one counts more, and for
something bright the first.

As bytes, for 20 km of air close to the ground, with a density of 1 and no tone curve:

| | At the place itself | Seen from 20 km away |
| --- | --- | --- |
| Woods | (39, 48, 33) | (61, 79, 91) |
| Snow in the sun | (218, 202, 175) | (204, 183, 149) |

</details>

To see things change with the distance in this way is called **aerial perspective**.
Painters have used it for centuries.

**Work it out:** a surface wants to know what the air between it and your eye does. Which
two things must it be told?

<details>
<summary>Check your answer</summary>

Which part of its light is left, and how much light the air adds.

Both are sums along the line of sight again, as for the sky. But they end at the surface,
and not at the end of the air.

</details>

For the sky, one image with all directions was enough. Now the distance counts as well. So
the program makes two *volumes*, 3D images with 64 × 64 directions and 32 distances. One
holds the light that the air adds, S. The other one holds the optical depth, τ.

<a id="ch51-finite-segment"></a>

### Attempt CH51-finite-segment: a color, seen through the air

Write the body of this function, in an empty file:

```glsl
// color: the light that leaves the surface. direction: from the eye to it. range: how far, in metres.
vec3 applyAtmosphere(vec3 color, vec3 direction, float range)
```

- `atmosphereSegment(direction, range, scattering,
  opticalDepth)` looks both volumes up. The last two are `vec3`s that it fills: S and τ.
- Everything is light here. The exposure and the tone curve come much later.

**Acceptance:** first on paper. A color of (2, 1, 0.5) is seen through an optical depth of
(0.6, 0, 0), and the air adds (0.3, 0.1, 0). What comes out? What comes out at a distance of
0, and what for a black surface? Then checkpoint 6.

**Transfer:** the painted sky has a haze, too. It is the line `mix(color,
colorOfTheSkyBehind, 1.0 - exp(-range / 20000.0))`. What does it have in common with yours?
What can it not do? And what would happen if both were on?

<details>
<summary>Hint 1: two things</summary>

One multiplies, and one adds. The light that the air adds has its way through the air behind
it already.

</details>

<details>
<summary>Hint 2: from the depth to the part that is left</summary>

It is the law of section 1. The kilometres are in τ already.

</details>

<details>
<summary>Hint 3: rounding</summary>

A color never gets below 0. `max` makes sure of that.

</details>

<details>
<summary>Worked solution: one multiplication, one addition</summary>

```glsl
vec3 applyAtmosphere(vec3 color,vec3 direction,float range)
{
    vec3 scattering,opticalDepth;
    atmosphereSegment(direction,range,scattering,opticalDepth);
    return max(vec3(0),exp(-opticalDepth)*color+scattering);
}
```

(2 · 0.549 + 0.3, 1 + 0.1, 0.5) = (1.40, 1.10, 0.50). At a distance of 0 the color stays as
it is. A black surface shows only the light of the air.

**The transfer.** It has the same form: a part of the color is left, and something is added.
But the same part is left of all three colors, so nothing gets yellow. And what it adds has
the color of the sky behind the thing, at every distance. With both, the air would be there
twice. So `distanceHaze` asks first: if the physical atmosphere is on, it takes yours, and
otherwise the old one. (On the island of today's program only from about 240 m on. Nearer
than that, `applyNearAir` takes a shorter way to the same color.)

</details>

### Checkpoint 6: the same island

Open `Shaders/Include/AtmosphereSampling.glsl`, put your body in the place of the finished
one, and build. Then:

```powershell
Compare-Pictures --demo Horizon
```

It starts the island twice, so it takes a while. It must print 0, or a handful of pixels,
because the grass at the coast is made in another order each time.

**Work it out:** in somebody's program everything close to you looks right. But the farther
away a hill is, the brighter it gets, and snow far away is brighter than snow at your feet.
What have they forgotten?

<details>
<summary>Check your answer</summary>

`exp(-opticalDepth)`. In their program the air only adds light, and takes none away. The
snow of checkpoint 5 would have come out at (222, 211, 192).

(This is the fault in the prepared exercise for this chapter, `ch51-segment-transmission`.
It is a whole copy of the program with one wrong line, and a script checks your repair. It
needs PowerShell 7: [Working a prepared exercise](ReferenceSolutions.md#working-a-prepared-exercise).)

</details>

The same view under the two skies, with ACES:

| Painted sky, painted haze | Physical atmosphere |
| --- | --- |
| ![The island from the Viewpoint bookmark, 1,000 m up, under the analytic SunSky with clouds off: the legacy haze fades the far hills, the coast and the sea toward a pale, nearly white horizon.](images/51-viewpoint-sunsky.jpg) | ![The same view under the physical atmosphere: a deeper blue sky, a dark blue sea out to the horizon, and distant hills and sand that keep their contrast and a warmer colour, with only a slight blue cast.](images/51-viewpoint-atmosphere.jpg) |

Look at the far coast. The painted haze takes much more of it away than ten kilometres of
clear air do. The light on the ground is another one, too.

<details>
<summary>How the two volumes are laid out</summary>

This is only for looking up. The code is in `AerialPerspective.comp.glsl` and
`AtmosphereSampling.glsl`.

- **Directions.** One half of the 64 rows is for lines of sight above the horizon, and the
  other half for those below it. The two halves meet there, and most rows are close by, as
  in section 3. From higher up the horizon lies lower: 0.05 degrees below level at a height
  of 2 m, and 1 degree at 1,000 m.
- **Distances.** The volume reaches 200 km far. (**Aerial LUT range** in the panel, or
  `--atmosphere-distance`.) Slice k stands for 100 · (2001^(k/31) − 1) metres then. So the
  slices are dense near you. The first one is at 0 m, and the last two are at 156 and 200
  km.
- **Between two slices** the shader finds its place by the distance itself, and not by the
  number of the slice. Halfway between 156 and 200 km is 178 km. By the numbers of the
  slices it would be 0.53, and not 0.5.
- **Below the ground.** The volumes go on under the ground, as if there were air. Otherwise
  a value above the ground would be mixed with one that had stopped at it. The shader cuts
  the line of sight off at the ground first, so nobody ever sees that air. (On today's island
  one thing does need it. What is nearer than about 240 m takes its share of one read at
  240 m, and if you look down, that place lies below the ground.)
- **Beyond the last slice** the shader goes on with the air of the last one, until the line
  of sight ends.
- **32 bits for τ.** With 16 bits the rounding was too large for long ways through thick
  air. A graphics card need not be able to blend 32-bit images, so the shader reads the
  eight neighbors and blends them itself.

</details>

<details>
<summary>What else had to be connected</summary>

- Set 0 has three more images: the table at binding 13, and the two volumes at 14 and 15.
  Each demo that draws surfaces calls
  `SceneRenderer::SetAtmosphere(m_sky.AtmosphereImages())` in its `Setup`.
- The images are there even if this sky is never chosen. The table is filled with 1 then,
  and the volumes with 0: no air.
- `FrameData` gets a `vec4` for it at its end, `atmosphere`, at byte 400. With it the block
  has 416 bytes. (In the finished program the wind of Chapters 42 and 56 and the air near the
  eye stand behind it, and the block has 608.) `atmosphere` holds whether this sky is on, its exposure, how far the
  volumes reach, and how high the eye is. `applyAtmosphereSettings` fills it.
- In this mode the brightness of a sun means its light *above* the air. The light on the
  ground, the disk in the sky and the light on the clouds are all what is left of it. So
  **Sky exposure** brightens the ground, too, in this mode.

</details>

---

## 6. Through Air And Water

<details>
<summary>For after Chapter 43: why the sea needs a formula of its own</summary>

The sea of the later chapters shows its bed. It takes the picture of the bed, which is drawn
already, and darkens it by the water in between. But this picture is seen through the air.
It holds C = T₁ · bed + S₁, with T₁ and S₁ for the whole way from the bed to the eye. In
front of the water, only the air from the water to the eye should be there, T₂.

You could take the air out, (C − S₁) / T₁, multiply with the water, and put the other air
in. But far away T₁ is very small, and the picture holds rounded numbers. A small error in
C, divided by a very small T₁, becomes a large one.

All three factors are powers of e. So their exponents can be added first. With W for the
water, and its exponent −w:

$\displaystyle \frac{T_2 \cdot W}{T_1} = e^{\thinspace\tau_1 - \tau_2 - w}$

The bed is farther away than the surface, so τ₁ is larger than τ₂. But water takes away at
least 0.06 per metre, and that is far more than the air does. So the exponent is never above
0, and nothing grows. That is `atmosphereWaterBedRadiance`, in `AtmosphereSampling.glsl`.

</details>

---

## 7. What It Costs

**Work it out:** how much memory do the two volumes take? They have 64 × 64 × 32 texels. One
has four 16-bit numbers in each, and the other four 32-bit numbers.

<details>
<summary>Check your answer</summary>

131,072 texels with 8 and with 16 bytes: 1 MB and 2.1 MB. The four flat images need little
beside that. The program says 3.51 MiB for all six on the RTX, and that is 3.7 MB.

</details>

### Checkpoint 7: what is free, and what is not

**Predict:** you stand still at the coast. In how many frames are the images made? And what
does this sky cost in all the others? Build `SandboxGame` in Release, and run it with both
skies:

```powershell
foreach ($sky in 'sun', 'atmosphere')
{
    .\Build\Artifacts\Release\SandboxGame\SandboxGame.exe --demo Horizon --horizon-view Coast --sky $sky --clouds 0 --msaa 4 --present immediate --frames 240 --benchmark Build\$sky.csv
    Import-Csv Build\$sky.csv | Measure-Object gpu_render_ms, gpu_atmosphere_sky_ms, gpu_atmosphere_aerial_ms -Average | Select-Object Property, Average
}
```

<details>
<summary>What came out</summary>

With 1280 × 720 pixels, in milliseconds:

| | The images, once | While you rise, in each frame | All work of the graphics card in a frame, painted sky | The same, this sky |
| --- | --- | --- | --- | --- |
| RTX 4060 Laptop | 0.53 | 0.16 | 5.5 | 5.9 |
| Radeon 890M | 0.36 | 0.19 | 20.1 | 20.4 |

In one frame only, the first. After that nothing changes any more, and the images are free.
What costs is that every pixel looks them up: a quarter to half a millisecond. (Measured
before the island had its shorter way for everything within about 240 m. So your two numbers
may lie closer together.)

(The file begins after 60 frames, so your numbers for the images are nearly 0. If you want
to see them, choose **Floating windows** again, drag the density, and look at the line
`Atmosphere GPU` at the bottom of **Tone mapping**.)

</details>

---

## Exit check

- [ ] `Compare-Pictures` prints 0, or a handful, for the pillars, the meadow and the island.
- [ ] Under **Physical atmosphere**, let the sun go down in **Meshes**, and below 0 degrees,
      too. Sky and light change together, and at −10 degrees both are dark.
- [ ] Change between the four skies, change the size of the window, choose another demo and
      return. Validation says nothing.
- [ ] Compare the two pictures below. You can say for the sky, for the sand and for the far
      sea why it looks different on the right.

| Coast, painted sky | Coast, physical atmosphere |
| --- | --- |
| ![Grass, sand, lighthouse and sea under SunSky.](images/coast-sun.png) | ![The same coast with physical sky and atmospheric surface illumination.](images/coast-atmosphere.png) |

<details>
<summary>The sky, the sand and the sea</summary>

The sky is worked out from the sunlight, and not painted. It comes out darker and deeper.
The light on the sand has lost more than a third of its blue on the way down, and less blue
comes from the sky, too. The sea mirrors the darker sky, and less haze lies before it.

</details>

## If Something Goes Wrong

| Symptom | Cause |
| --- | --- |
| The physical sky is much darker than the painted one | It is meant to be. Set **Exposure (stops)** to 1 or 2 |
| `running scripts is disabled on this system` | Type `Set-ExecutionPolicy -Scope Process RemoteSigned`, and answer with `y`. It holds for this window only |
| `Compare-Pictures` prints an error in place of a number | One of the two programs has not saved a picture. Start it by hand, and read what it says |
| `Compare-Pictures` prints 0 although you have broken something | The build has not finished, or you have built Release |
| There is no **Atmosphere density** | **Mode** is not **Physical atmosphere** |

## Sources

- Sébastien Hillaire, [A Scalable and Production Ready Sky and Atmosphere Rendering
  Technique](https://github.com/sebh/UnrealEngineSkyAtmosphere), with a program: the tables, and the sum for light that is scattered many
  times.
- Eric Bruneton, [Precomputed Atmospheric Scattering](https://ebruneton.github.io/precomputed_atmospheric_scattering/): the functions, explained one by one.

Back where you branched: [25 — Grass I: Blades](25-Grass-Blades.md) in number
order, or [28 — Clouds](28-Clouds.md) on the renderer route. The other
refinements: [49 — Bloom and Color Grading](49-Bloom-And-Color-Grading.md) and
[50 — Screen-Space Ambient Occlusion](50-Screen-Space-Ambient-Occlusion.md).
Or the [routes](../VulkanTutorial.md#routes).
