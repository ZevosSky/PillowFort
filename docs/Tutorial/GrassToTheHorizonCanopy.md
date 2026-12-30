# 58 — Grass to the Horizon, page 3: the canopy

**Chapter 58's pages:** [1. Sections 1 to 3 — How much ground a field hides](58-Grass-To-The-Horizon.md) · [2.
Sections 4 and 5 — What the capture knows](GrassToTheHorizonBake.md) · **3. Sections 6 and 7 — The canopy** · [4.
Sections 8 to 10 — How far the cards go](GrassToTheHorizonReach.md).

The numbers are where the shader of the ground can read them. Two things are missing. The
canopy needs the light of the grass, and that is section 6. And the law of page 1 is asked
at the wrong place, and that is section 7. At the end of this page the grass reaches the
horizon.

The PowerShell window with the functions is still open. The test is at stage 4.

---

## 6. One grass light

The canopy stands for grass, so it must be lit like grass. The sky lights it, the sun lights
its face and shines through its back, and the tips have a highlight. All of that is the
second half of `shadeGrass`, in `GrassFragmentKernel.glsl`. If you copy it into the shader
of the ground, there are two lights. The first time that somebody changes one of them, the
two kinds of grass no longer match.

**Work it out:** the usual cure is a function that both of them call. But those lines read
`grass.roughness`, and five more numbers like it, from the grass's own uniform block at
set 1. Why can the shader of the ground not do the same?

<details>
<summary>Check your answer</summary>

Its set 1 is the island. So the function would have to get the six numbers as arguments.

</details>

A function with six more arguments was tried. The arithmetic was the same. But the compiler
put the branches in another order, and on an RTX 5090 one or two pixels of the grass came
out different, by one step out of 255. After that, nobody could compare a picture of the
grass with an older one to the byte.

So this light is not a function. It is **a piece of text**. `#include` pastes it into the
middle of `shadeGrass`, where it has always been. In section 7 it is pasted into the middle
of a function of the ground. Chapter 56 did the same with the leaves ([section 2 there](EverythingBendsATree.md#2-a-tree-bends-from-its-foot)).
Whoever includes it must have all the right names ready, and so its header lists them.

First two numbers that say how much a gust changes the color. The canopy needs them, too. In
`Shaders/Grass/` make `GrassGust.glsl`:

```glsl
// Shaders/Grass/GrassGust.glsl - Chapter 53: how a gust moves the grass's albedo. A file of its own so that the grass
// kernel and Horizon's terrain canopy read the same two numbers.
#ifndef PF_GRASS_GUST_GLSL
#define PF_GRASS_GUST_GLSL

const float GUST_DARKEN            = 0.14;   // how much a lull darkens the albedo at full Gust brightness
const float GUST_BRIGHTEN          = 0.22;   // how much a gust brightens it

#endif
```

In `GrassFragmentKernel.glsl` it takes the place of the two lines that declare `GUST_DARKEN`
and `GUST_BRIGHTEN`:

```glsl
#include "GrassGust.glsl"
```

<a id="ch58-one-light"></a>

### Attempt CH58-one-light: are they still the same shaders?

The light moves into a file of its own, `GrassLightBody.glsl`, and `shadeGrass` includes it.
Not a letter of it changes. Beside each program lie its compiled shaders, as `.spv` files.
**Predict,** before you do it: will those of the grass still be the same files as in the
build that you kept, byte for byte? In a Release build? And in a Debug build? What could
make them differ?

**Acceptance:** Checkpoint 10.

**Transfer:** whoever includes this light must have some names ready. The ground has no
blade. What should it put into `bladeT`, `layLightGain`, `gustSheenSun`, `occlusion`, `far`
and `farHighlight`, if it wants to light the *average* of a whole field?

<details>
<summary>Hint 1: what the compiler gets</summary>

It never sees an `#include`. It sees the text that stands there in the end.

</details>

<details>
<summary>Hint 2: what else is in such a file</summary>

A Debug build compiles the shaders with `-g`. Then the file also says from where each line has come.

</details>

<details>
<summary>Hint 3: for the transfer</summary>

Which of these describe a single blade, and which describe one moment of a gust? Take the
value that changes nothing.

</details>

<details>
<summary>Worked solution: what is in such a file</summary>

They are the same in a Release build, and not in a Debug build. In a Release build the
compiler gets the same text in the same order, so it writes the same bytes. In a Debug build
the file also names the source of each line, and some lines now come from
`GrassLightBody.glsl`. So you compare the Release build.

**The transfer.** `bladeT` is the average height on the blade that you see. The rows of the
capture tell it. `layLightGain` and `gustSheenSun` belong to one moment of a gust, and on
average they are 1. `occlusion` is 1 as well, because the shade at the roots is already in
the average color. `far` is 0 and `farHighlight` is 1, so that nothing is taken away from
the highlight.

</details>

Now do it. In the same folder make `GrassLightBody.glsl`, and type only its header. **Cut
the rest out of `shadeGrass`:** it is all from `float viewDepth` to the brace that closes
`if (lightHeader.sunIndex >= 0)`. Paste it below the header, with its four spaces. It must
look like this:

```glsl
// Shaders/Grass/GrassLightBody.glsl - Chapter 58 section 6: the grass's light, as lines. It is a body, not a function:
// it is included inside shadeGrass (GrassFragmentKernel.glsl) and inside Horizon's terrain canopy (grassCanopy in
// Terrain.frag.glsl), so the grass's compiled code stays byte for byte what it was before the canopy shared it
// (Chapter 56's rule: a shader that must keep its bytes stays an includer of an unchanged body).
//
// The includer must have in scope, before the include:
//   locals:    albedo, occlusion, layLightGain, normal (rounded), faceNormal, toCamera, bladeT, filtered (bool),
//              normalLength, gradientVariance, far, gustSheenSun, worldPosition
//   globals:   frame (FrameBlock.glsl), lightHeader and lights (Lights.glsl), skyDiffuse (samplerCube, set 0 binding 10)
//   grass.*:   roughness, rootRoughness, specular, highlightModel, translucency, farHighlight (a variable named
//              `grass`, the grass's block or a struct with these six fields)
//   functions: lightIrradiance, atmosphereSunTransmission(position, toSun), sunShadow, grassFilteredAlpha,
//              schlickFresnel, ggxDistribution, smithGeometry, blinnPhongLobe; constants AMBIENT_SKY, MIN_ROUGHNESS,
//              PI, GRASS_HIGHLIGHT_GGX
// It defines, in the includer's scope: viewDepth, ambient, color, ambientColor, diffuseColor, throughColor,
// specularColor. Inside the sun's block it uses, and keeps there: L, irradiance, shadow, diffuse, through, halfway,
// NdotH, roughness, alpha, fresnel, highlight, NdotL, NdotV (the last two inside the GGX branch). The includer must
// not have those names in the same scope as the include.
    float viewDepth = -(frame.view * vec4(worldPosition, 1.0)).z;   // Chapter 17's cascade choice
    // Chapter 25 section 8: Chapter 24's switch - the sky's light around the normal, or Chapter 16's constant.
    vec3 ambient = frame.ambientMode == AMBIENT_SKY ? textureLod(skyDiffuse, normal, 0.0).rgb : lightHeader.ambient.rgb;
    vec3 color   = albedo * occlusion * ambient * layLightGain;
    vec3 ambientColor = color, diffuseColor = vec3(0), throughColor = vec3(0), specularColor = vec3(0);
    if (lightHeader.sunIndex >= 0)
    {
        vec3  L;
        vec3  irradiance = lightIrradiance(lights[lightHeader.sunIndex], worldPosition, L);
        irradiance *= atmosphereSunTransmission(worldPosition, L);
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
        // Glossier toward the tip, so a bent blade's highlight is brightest there (rootRoughness: the root's roughness, as a multiple of the tip's).
        float roughness = max(grass.roughness * mix(grass.rootRoughness, 1.0, clamp(bladeT, 0.0, 1.0)), MIN_ROUGHNESS);
        float alpha     = filtered ? grassFilteredAlpha(roughness, normalLength, gradientVariance)
                                   : roughness * roughness;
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
        highlight *= mix(1.0, grass.farHighlight, far);   // section 6: a pixel-sized blade's highlight is sparkle; farHighlight keeps a share of it

        diffuseColor = irradiance * shadow * albedo * occlusion / PI * diffuse * gustSheenSun * layLightGain;
        throughColor = irradiance * shadow * albedo * occlusion / PI * grass.translucency * through * gustSheenSun;
        specularColor = irradiance * shadow * highlight * diffuse;
        color += diffuseColor + throughColor + specularColor;
    }
```

Where these lines stood, `shadeGrass` includes them now:

```glsl
    #include "GrassLightBody.glsl"
```

### Checkpoint 10: compare the shaders

Call `Build-Program`, and compare every compiled shader with the one that you kept:

```powershell
$before = Get-ChildItem -Recurse ..\SandboxGame-before-58\Shaders -Filter *.spv
$after  = Get-ChildItem -Recurse .\Build\Artifacts\Release\SandboxGame\Shaders -Filter *.spv
foreach ($file in $before)
{
    $relative = $file.FullName.Substring((Resolve-Path ..\SandboxGame-before-58\Shaders).Path.Length)
    $other = Join-Path .\Build\Artifacts\Release\SandboxGame\Shaders $relative
    if ((Get-FileHash $file.FullName).Hash -ne (Get-FileHash $other).Hash) { "differs: $relative" }
}
"$($before.Count) before, $($after.Count) after"
```

It says `139 before, 139 after`, and nothing else. A line with `differs:` names a shader
that has changed. Then a line was lost when you cut it out, or the two gust numbers have
changed places.

---

## 7. The canopy

### Back to the grey waves

Think back to the grey ground of Checkpoint 4. The sides of the low waves that faced you
were darker. The law says that you see more of the ground there.

**Work it out:** your ray comes in at 3°, and lands on the side of a wave that faces you. 13
m before that it passed over the crest of the wave in front. Say that this crest is as high
as the place where the ray lands. How high above the crest was the ray? And the grass is
0.71 m high. What does that mean?

<details>
<summary>Check your answer</summary>

13 m · sin 3° = 0.68 m. So the ray went through the grass on the crest. That grass hides the
side behind it.

The law only asks at the place where the ray lands. It never sees the crest. Once this was
measured at the coast, against a field of real blades. 50 to 80 m away they hid 99 % of the
ground, and the law said 80 %.

</details>

So the law is right, but it is asked at the wrong place. **Walk back along the ray,** from
where it lands toward you, as long as it is inside the grass. And add up what it meets.

> **Jump:** from a law at one point to a sum along a way. The grass has a height now, H = 0.71 m,
> from the table. On level ground the way through it is H / sin *e* long, and holds *n · A · m* / H
> clumps for each metre. Multiply the two, and H is gone: that is the old law. Everywhere else,
> each piece of the way asks the ground *under it*. How much grass grows there? How steep is it?
> How far away is it from you?

### How far back, and in how many pieces

**How far?** Until the ray is H above the ground. On level ground it rises by sin *e* for
each metre, so that is H / sin *e*. If the ground climbs toward you as well, the ray stays
in the grass for longer. So the way is worked out with the slowest of three climbs: over
level ground, over the slope where the ray lands, and on average up to your eye. It never
goes back farther than your eye.

**In how many pieces?** In eight, for every pixel of the ground. At the end of each piece
the shader asks how high the ground is. So it knows the **gap** between ray and ground at
both ends of every piece.

The first idea for these pieces was the simplest one. Take the middle of each piece, and
ask: is the ray inside the grass there, yes or no?

**Work it out:** that goes wrong on a hill that faces you. It is 200 m away and rises by 0.3
m for each metre. Your eye is 2.5 m above its foot, so sin *e* is 0.0125. How long is the
whole way? How far back is the middle of the first of the eight pieces? And how high is the
ray above the hill there, if it climbs over it by 0.31 m for each metre?

<details>
<summary>Check your answer</summary>

0.71 / 0.0125 = 57 m. A piece is 7 m long, and the first middle is 3.5 m back. There the ray
is 3.5 · 0.31 = 1.1 m above the hill, higher than the grass. At the other seven it is higher
still. So the answer is "no" eight times, and the hill has no grass at all.

On a flatter hill the first middle lies inside, and all at once a whole piece of 7 m counts.
So on the screen the hills had dark patches with hard edges.

</details>

Two things repair it. Every piece counts with the *share* of it that lies inside the grass.
And the first piece ends where the ray leaves the grass over this slope, if that is nearer
than an eighth of the way. The other seven divide the rest, so that the crest in front is
not missed.

### What color it has

**Work it out:** your ray enters the grass from above. In a thick canopy, what do you see:
tips or roots? And in a thin one?

<details>
<summary>Check your answer</summary>

In a thick one almost only the tips, because they stop the ray before it gets deeper. In a
thin one you see all of it, each part according to how much it covers.

</details>

So the 16 rows of the capture divide τ among themselves, by how much each of them covers.
From the tips down, each row takes its share of what the rows above have left: e^(−above) ·
(1 − e^(−row)). That is the light from front to back of [Chapter 28, section 3](28-Clouds.md#3-marching-a-ray). Together
the shares are the cover again. And the color of the canopy is the average of the rows'
colors, with these shares.

<a id="ch58-march"></a>

### Attempt CH58-march: how much of a piece is in the grass?

Write `grassCanopyLayerShare(gapStart, gapEnd, layerHeight)` for `GrassCanopy.h`. You know
the gap at both ends of a piece. In between, take it as a straight line. The function gives
the share of the piece, from 0 to 1, where the gap lies between 0 and `layerHeight`.

- The gap may grow or shrink along the piece.
- Below 0 nothing counts. There the ray would be under the ground, and it never crossed the
  grass there.
- If the gap is the same at both ends, there is nothing to divide by. Then the whole piece
  counts, or none of it.

**Acceptance:** for a layer of 0.71 m, gaps from 0 to 1.42 m give a half, and gaps from
−0.71 to 0.71 m also give a half. Then Checkpoint 11.

**Transfer:** what does your function say for a piece from −0.1 m to 0.9 m? The shader asks
the height map for the ground. But what you see on the screen are triangles between the
points of that map, and the two can be 10 cm apart. What goes wrong then, and how badly?

<details>
<summary>Hint 1: sort first</summary>

Call the smaller of the two gaps `low` and the larger one `high`. The rest does not care
about the direction.

</details>

<details>
<summary>Hint 2: what counts</summary>

The part of the line from `low` to `high` that also lies between 0 and `layerHeight`. Where
does it begin, and where does it end?

</details>

<details>
<summary>Hint 3: above the grass</summary>

If the whole piece lies above it, that end comes before that beginning. The share must be 0
then, and not less.

</details>

<details>
<summary>Worked solution: four functions for the way back</summary>

Yours is the last of these four. The others do what the text above says.
`grassCanopyRowWeight` is the share of one row. `grassCanopyMarchLength` is how far back the
way goes. `grassCanopyMarchEnd` is where each piece ends. Below `grassCanopyMissingShare`:

```cpp
// Chapter 58 section 7: the share of the view that one layer of the canopy takes. Seen from above, front to back as Chapter 28
// section 3's march takes a cloud's slabs: of what reaches the layer, exp(-above) is left after the optical depth that lies
// in front of it, and the layer's own rowDepth stops 1 - exp(-rowDepth) of that. The layers' weights, summed down the
// canopy, are the cover grassCanopyCover gives for the whole depth.
PF_CANOPY_FUNCTION float grassCanopyRowWeight(float above, float rowDepth)
{
    return exp(-above) * (1.0f - exp(-rowDepth));
}

// Chapter 58 section 7: how far back along the view ray, from the ground it lands on toward the eye, the march looks. The ray
// leaves the layer once it is layerHeight above the ground under it, so the march must run for layerHeight over the rate at
// which the gap between ray and ground grows. On level ground that rate is viewUp (V.y, the sine of the view's elevation).
// Where the ground climbs toward the eye, the gap grows slower, by the ground's rise per metre, and the ray stays in the layer
// longer: two measures of that, and the march takes the slower of them and V.y, so it is never shorter than on level ground.
// slopeClimb is the rate at the hit point, dot(V, N) / N.y for the ground's normal N there; eyeAboveGround over eyeDistance
// is the rate on average all the way to the eye (the eye's height above the ground under it, over its distance from the hit
// point). On a face turned toward the camera both are faster than V.y and the level-ground length stands: a shorter march
// there would miss the crest in front of the face. Within the length the pieces test the real terrain, each counting the
// share of it that is inside the layer. The march never goes past the eye, because nothing behind it is seen.
PF_CANOPY_FUNCTION float grassCanopyMarchLength(float layerHeight, float viewUp, float slopeClimb, float eyeAboveGround,
                                                float eyeDistance)
{
    float averageClimb = eyeAboveGround / max(eyeDistance, 1e-3f);
    float climb        = min(viewUp, min(slopeClimb, averageClimb));
    float path         = layerHeight / max(climb, GRASS_CANOPY_MARCH_MIN_SINE);
    return min(path, eyeDistance);
}

// Where piece i of the march ends, along the ray from the hit point. Piece i runs from the end of piece i - 1 (from the hit
// point, for the first) to here, and the last ends at marchLength. From the hit point the gap between ray and ground grows
// at slopeClimb, so the ray leaves the layer layerHeight / slopeClimb along; on a face turned toward the eye that is far
// nearer than an eighth of the march. The first piece ends there, so the stretch next to the hit point is a piece of its own,
// and the other seven cut the rest of the march into equal parts, so the march still reaches the crest in front of the
// face. Where slopeClimb is 0 or less, the gap does not grow from the hit point, and the eight pieces are equal.
PF_CANOPY_FUNCTION float grassCanopyMarchEnd(float marchLength, float layerHeight, float slopeClimb, int i)
{
    float steps = float(CANOPY_MARCH_STEPS);
    float first = marchLength / steps;
    if (slopeClimb > 0.0f) { first = min(first, layerHeight / slopeClimb); }
    return first + (marchLength - first) * float(i) / (steps - 1.0f);
}

// The share of one piece that is inside the layer. Along the piece the gap between the ray and the ground under it runs
// from gapStart to gapEnd, taken as a straight line between the two, and the share is the part of that line from the ground
// up to the layer's height. Under the ground counts nothing: it is ground the ray never passed through, and its habitat is
// somebody else's. Where the gap does not change along the piece, the whole piece is inside the layer or none of it is, and
// nothing is divided.
PF_CANOPY_FUNCTION float grassCanopyLayerShare(float gapStart, float gapEnd, float layerHeight)
{
    float low  = min(gapStart, gapEnd);
    float high = max(gapStart, gapEnd);
    if (high - low <= 1e-6f) { return (low >= 0.0f && low <= layerHeight) ? 1.0f : 0.0f; }
    return max(min(high, layerHeight) - max(low, 0.0f), 0.0f) / (high - low);
}
```

**The transfer.** 0.71 / 1.0 = 0.71. If the map says that the ground is a little higher than
you see it, a piece can begin "under" it. Then this small part is missing, a tenth of a
metre of grass. If it counted, the function would add grass from a place where the ray has
never been.

</details>

Four more pieces belong in the same file. The second line of the comment above
`GRASS_CANOPY_MIN_SINE` changes, because the shader of the ground does not use that number
any more:

```cpp
// seen edge-on, where the optical depth would grow without bound. The terrain's shader no longer uses it (section 7 marches
// the layer instead, with its own floor, below); section 2's per-pixel law and its test still do.
```

Below its `#define`, with an empty line between, comes the slowest climb for the way back.
It ends the way after 142 m at the latest:

```cpp
// Chapter 58 section 7: the march's floor on how fast the ray climbs away from the ground, and how many samples it takes. The
// floor keeps the division finite where the ray does not climb at all (a view at or below the horizontal, ground rising as
// fast as the ray); it caps the march at H / 0.005, 142 m at the capture's 0.708 m, only where the ray climbs slower than
// that and the eye is farther: 142 m inside the layer is an optical depth above 5 wherever a tenth of the habitat is missing.
// It is not a tuning. Each piece is a height at its end and, where the ray is inside the layer, two reads of the ground map,
// the forest's five and the slope's four texel fetches, so a pixel's march is 8 of those and no more however grazing the ray.
#define GRASS_CANOPY_MARCH_MIN_SINE 0.005f
```

Below the `#endif` of the part for the two languages:

```cpp
const int CANOPY_MARCH_STEPS = 8;
```

And below `grassCanopyOpticalDepth` the law for one metre of the way:

```cpp
// Chapter 58 section 7: the same law per metre of ray path inside the layer, for a march that crosses ground of changing
// habitat and slope. layerHeight is the layer's height in metres. On flat ground a ray at elevation e spends H / sin e
// metres in the layer, so summing this over that path gives grassCanopyOpticalDepth(n, A, m, 1, sin e) exactly: n * A * m / sin e.
PF_CANOPY_FUNCTION float grassCanopyExtinction(float clumpsPerSquareMetre, float projectedArea, float missingShare,
                                               float layerHeight)
{
    return clumpsPerSquareMetre * projectedArea * missingShare / max(layerHeight, 1e-4f);
}
```

### Checkpoint 11: eight pieces against many

Raise the stage, and call `Test-Canopy`:

```cpp
#define PF_TEST_STAGE 5   // raised in each section of Chapter 58
```

It ends like this:

```text
PASS: grass canopy, stage 5 (98 checks)
```

Before that come fifteen lines that compare your eight pieces with the whole way of a ray,
cut into a thousand pieces or more.

<details>
<summary>What these lines say</summary>

| The ground | What the eight pieces find of the whole way |
| --- | --- |
| Level (checked, but not printed) | all of it, the law of section 2 |
| A slope that faces you, with more grass from one place on | all of it at 1° and 2°, and 10 % too much or too little at 5° |
| It falls away from you, by 1.1° to 4.6° | all of it. (The way for level ground alone would find 0.11 to 0.63 of it.) |
| A hill that faces you, 100 and 200 m away | all of it, to within 1 % |
| A valley, seen from a ridge | all of it, to within 1 % |
| A ledge that the ray only grazes | 0.46 of it |
| Waves that are shorter than a piece | between 0.44 and 2.28 of it |

The last two are limits that stay. Section 10 names them again.

</details>

**Would the test notice a mistake?** In `grassCanopyLayerShare` write `low` in place of
`max(low, 0.0f)`, so that a piece under the ground counts. The test has three more grounds
that print nothing: a slope that rises above your eye, a wall across the ray, and a crest
that the ray crosses. **Predict** which of all these grounds find the mistake. Then put it
back.

<details>
<summary>What happens</summary>

Only the last three. Three checks fail, one for each of them. On all other grounds no piece
goes under the ground.

</details>

### The ground draws it

**Work it out:** for each of the eight pieces the shader asks for a height. Where the ray is
inside the grass, it also makes eleven reads, to know what grows there and how steep it is.
That is a lot for every pixel of the ground. What should a frame pay for it that has no
canopy, because somebody has switched it off?

<details>
<summary>Check your answer</summary>

Nothing. And it should be the same picture as before, to the byte. So all new lines stand
between `#ifdef PF_GRASS_CANOPY` and `#endif`, and the shader is compiled twice. Without
that name it becomes the same file as before. With it, it becomes a second file,
`TerrainCanopy.frag.spv`. That one is only bound in a frame that has a canopy.

</details>

**One schedule for both.** The ground must know how densely the grass grows at each
distance. It should use the very formula by which the grass is made. But that one wants all
of `GrassParameters`, which the ground does not have. So its two curves become functions of
their own. In `GrassClumpSource.h`, in place of `grassPopulationDensity` and
`grassPopulationReach`:

```cpp
// Chapter 58 section 7: the schedule's two curves on their own numbers, so that the terrain, which has no GrassParameters, draws the
// population with the arithmetic the generator places it by. end and band are already resolved: the two functions below
// resolve them from the grass's block, and the terrain's canopy block carries them resolved.
PF_CLUMP_FUNCTION float grassScheduleDensity(float start, float end, float farDensity, float groundDistance)
{
    float along = clamp((groundDistance - start) / max(end - start, 0.01f), 0.0f, 1.0f);
    return mix(1.0f, clamp(farDensity, 0.0f, 1.0f), along);
}

PF_CLUMP_FUNCTION float grassScheduleReach(float maxDistance, float band, float groundDistance)
{
    return 1.0f - smoothstep(max(0.0f, maxDistance - band), maxDistance, groundDistance);
}

PF_CLUMP_FUNCTION float grassPopulationDensity(GrassParameters grass, float groundDistance)
{
    // The landscape population must not change when its representation reach changes.
    // Zero keeps earlier diagnostic callers' explicit legacy parameter contract.
    float end = grass.densityEnd > 0.0f ? grass.densityEnd : grass.maxDistance;
    return grassScheduleDensity(grass.densityStart, end, grass.farDensity, groundDistance);
}

PF_CLUMP_FUNCTION float grassPopulationReach(GrassParameters grass, float groundDistance)
{
    return grassScheduleReach(grass.maxDistance, max(grass.morphBand, 1.0f), groundDistance);
}
```

**The name `grass`.** The light of section 6 reads six numbers from something called
`grass`. For the ground that is a small struct. In `Shaders/Horizon/` make
`GrassCanopyLight.glsl`:

```glsl
// Shaders/Horizon/GrassCanopyLight.glsl - Chapter 58 section 7: the six grass terms the light body reads from `grass.`.
// The grass kernel takes them from its own block; the terrain's canopy fills this struct from GrassCanopyBlock.
#ifndef PF_GRASS_CANOPY_LIGHT_GLSL
#define PF_GRASS_CANOPY_LIGHT_GLSL

struct GrassCanopyLight
{
    float roughness;       // the tip's perceptual roughness
    float rootRoughness;   // the root's roughness, as a multiple of the tip's
    float specular;        // the highlight's reflectance head-on: Chapter 15's F0
    float translucency;    // how much sunlight comes through a blade
    uint  highlightModel;  // GRASS_HIGHLIGHT_*
    float farHighlight;    // the share of the highlight kept where the grass fades into the ground
};

#endif
```

**`Terrain.frag.glsl`.** First the includes, right below that of `ShorelineWetMaterial.glsl`:

```glsl
#ifdef PF_GRASS_CANOPY
// Chapter 58 section 7: the grass beyond the blades' reach, drawn by the ground. The grass's own light and population rules, so
// that the two cannot drift apart; PreviewSurface.glsl comes first because the light body needs its PI and specular terms.
#include "PreviewSurface.glsl"
#include "../Grass/GrassTypes.h"
#include "../Grass/GrassClumpSource.h"
#include "Lights.glsl"   // set 0 binding 1: lightHeader and lights, which the grass's light body reads
#include "../Grass/GrassGust.glsl"
#include "GrassCanopyLight.glsl"
#include "../Grass/GrassCanopy.h"
#include "../Grass/IslandGrassRules.h"
#include "GrassCanopyBlock.h"
#endif   // PF_GRASS_CANOPY
```

Below the line with `CoastalOceanBlock`:

```glsl
#ifdef PF_GRASS_CANOPY
// Chapter 58 section 5: the canopy's table and settings, written every frame by Terrain::RecordCanopy; all zero when the grass is off.
layout(std140, set = 1, binding = 10) uniform GrassCanopyUniform { GrassCanopyBlock canopy; };
#endif   // PF_GRASS_CANOPY
```

One of the new includes brings its own `PI`. So the old line is only for the first form of
the shader:

```glsl
#ifndef PF_GRASS_CANOPY
const float PI          = 3.14159265;
#endif   // the canopy variant takes PI from PreviewSurface.glsl (Chapter 58 section 7), the same float
```

Below `waterColor` comes the canopy itself. It is long, but you know every part of it:

1. the area of a clump at this angle, between the two nearest of the seven;
2. the way back in eight pieces, each with the habitat, the forest, the slope and the
   density of the ground under its middle;
3. the rows, from the tips down: their color, their normal, their face;
4. the light, as the piece of text from section 6.

```glsl
#ifdef PF_GRASS_CANOPY
// Chapter 58 section 7: the grass the blades no longer draw, as the average of what a view ray through the missing clumps meets.
// `ground` is the ground's own colour here and `N` the ground's normal from the height map; the result is that colour with the
// canopy over it. `view` is the grass's debug
// view: a light view paints that one light term over the ground. The optical depth is marched: a grazing ray spends tens of
// metres in the grass layer, over crests and over other habitat, before it lands, so one sample at the hit point and the
// slope's sine there (section 2's law, which grassCanopyOpticalDepth keeps for the test) covers far too little. The march
// goes back along the ray from the hit point toward the eye, never past it, and adds grassCanopyExtinction over the part of
// each piece that is inside the layer, with the habitat, the forest, the slope and the schedule's density of the ground under
// that piece. The march's decisions (its length, where each piece ends, how much of it is in the layer) are GrassCanopy.h's,
// which the supplied test calls too.
vec3 grassCanopy(vec3 ground, vec3 N, vec3 V, float sunLit, uint view, out float cover)
{
    cover = 0.0;
    float layerHeight = canopy.wholeFace.w;
    if (layerHeight <= 0.0) { return ground; }

    // The area one clump shows at this view's elevation: the capture's mean alpha between its two nearest elevation rows.
    float coordinate = grassClumpElevationCoordinate(degrees(asin(clamp(V.y, -1.0, 1.0))));
    int   row        = min(int(floor(coordinate)), 5);
    float rowA       = canopy.coverage[row / 4][row % 4];
    float rowB       = canopy.coverage[(row + 1) / 4][(row + 1) % 4];
    float area       = mix(rowA, rowB, coordinate - float(row)) * canopy.reach.w;

    // The march. The ray leaves the layer once the gap between it and the ground below reaches the layer's height; that gap
    // grows at V.y on level ground and slower where the ground climbs toward the eye, measured at the hit point (the normal)
    // and on average to the eye (the eye's height above its own ground). GrassCanopy.h takes the slowest, never shorter than
    // level ground's H / V.y, bounded by the distance to the eye. It is cut into pieces, the first ending where the ray leaves
    // the layer by the hit point's own climb, and each piece counts the share of it that is inside the layer over the real
    // ground. The map's lookups use an eighth of the march as their footprint, so a long march reads the coarser levels, as
    // the ground itself does far away.
    bool  seaDrawn    = (terrain.flags & TERRAIN_EXTERNAL_WATER) == 0u;
    float eyeGround   = terrainHeight(frame.cameraPosition.xz);
    eyeGround         = seaDrawn ? max(eyeGround, 0.0) : eyeGround;
    float slopeClimb  = dot(V, N) / max(N.y, 1e-3);
    float marchLength = grassCanopyMarchLength(layerHeight, V.y, slopeClimb, frame.cameraPosition.y - eyeGround,
                                               distance(worldPosition, frame.cameraPosition.xyz));
    float pathStep    = marchLength / float(CANOPY_MARCH_STEPS);
    float mapTexel    = terrain.heightmap.x / float(textureSize(groundMap, 0).x);
    float mapLevel    = max(log2(pathStep / mapTexel), 0.0);
    float depth       = 0.0;
    // The first piece starts at the hit point, on the drawn ground, where the gap between ray and ground is 0.
    float startAlong  = 0.0;
    float startGround = worldPosition.y;
    float startGap    = 0.0;
    for (int i = 0; i < CANOPY_MARCH_STEPS; ++i)
    {
        float endAlong = grassCanopyMarchEnd(marchLength, layerHeight, slopeClimb, i);
        vec3  endPoint = worldPosition + endAlong * V;
        // The ground's height at the piece's end, as the rings' vertices sample it (the vertex shader's sea flattening
        // included), not the drawn triangles between them, which a piece far along the ray has no ring for: near the hit point
        // the two can differ by about a tenth of a metre at most (estimated from the 8 m noise octave). The share counts the
        // piece from that height up to the layer's, and nothing under it.
        float height    = terrainHeight(endPoint.xz);
        float endGround = seaDrawn ? max(height, 0.0) : height;
        float endGap    = endPoint.y - endGround;
        float share     = grassCanopyLayerShare(startGap, endGap, layerHeight);
        float piece     = endAlong - startAlong;
        // The ground under the piece's middle, and its height there, between the heights at the two ends.
        vec3  position  = worldPosition + (startAlong + 0.5 * piece) * V;
        float drawn     = 0.5 * (startGround + endGround);
        startAlong  = endAlong;
        startGround = endGround;
        startGap    = endGap;
        if (share <= 0.0) { continue; }

        // The habitat's weights there, as the grass kernel is given them: before steep rock takes its share. The map's
        // first layer holds sand, grass, soil (GroundMaterials.glsl); a level of detail, not a derivative, because this
        // read sits in a branch.
        vec2  uv      = groundMapUv(position.xz, terrain.heightmap.x);
        vec3  first   = textureLod(groundMap, vec3(uv, 0.0), mapLevel).rgb;
        vec3  second  = textureLod(groundMap, vec3(uv, 1.0), mapLevel).rgb;
        float total   = max(first.r + first.g + first.b + second.r + second.g + second.b, 1e-6);
        vec4  habitat = vec4(first.g, first.b, first.r, 0.0) / total;   // grass, soil, sand

        float forestHere = forestDensity(heightmap, terrain.heightmap, position.xz);
        float slope      = groundSlope(heightmap, terrain.heightmap, position.xz);
        float up         = inversesqrt(1.0 + slope * slope);   // the normal's y of a slope that steep

        float distanceHere = distance(position.xz, frame.cameraPosition.xz);
        float density = grassScheduleDensity(canopy.schedule.x, canopy.schedule.y, canopy.schedule.z, distanceHere)
                      * grassScheduleReach(canopy.reach.x, canopy.reach.y, distanceHere);
        float habitatShare = islandGrassDensity(habitat, drawn, up, forestHere, canopy.affinity, canopy.conditions);
        float missing = grassCanopyMissingShare(habitatShare, density, canopy.schedule.w);
        depth += grassCanopyExtinction(canopy.reach.z, area, missing, layerHeight) * share * piece;
    }
    cover = grassCanopyCover(depth);
    if (depth <= 0.0) { return ground; }

    // The visible layer: from the tips down, each image row of the capture takes its share of the optical depth in
    // proportion to its mean alpha, and the view reaches it through what lies above. The weights sum to the cover.
    float sumC = 0.0;
    for (int r = 0; r < 16; ++r) { sumC += canopy.rows[r].x; }
    sumC = max(sumC, 1e-6);
    vec3  meanAlbedo = vec3(0.0), meanNormal = vec3(0.0), meanFace = vec3(0.0);
    float meanT      = 0.0, sumW = 0.0, above = 0.0;
    vec3  tip        = mix(canopy.tipColor.rgb, canopy.dryColor.rgb, canopy.control.w);
    // The gust is 0.5 at the steady lean (the kernel's albedo *= mix(...bladeData.y...) line in GrassFragmentKernel.glsl), so its mean
    // in a steady field is the factor at 0.5.
    const float GRASS_MEAN_GUST = 0.5;
    float gust = mix(1.0 - GUST_DARKEN * canopy.light.w, 1.0 + GUST_BRIGHTEN * canopy.light.w, GRASS_MEAN_GUST);
    for (int r = 0; r < 16; ++r)
    {
        float rowDepth = depth * canopy.rows[r].x / sumC;
        float weight   = grassCanopyRowWeight(above, rowDepth);
        above += rowDepth;
        float t = canopy.rows[r].y;
        // The row's colour times its root shade, as a blade has them at height t. The product is what is averaged, since
        // the light multiplies the two together.
        meanAlbedo += weight * mix(canopy.rootColor.rgb, tip, t) * gust * mix(canopy.light.y, 1.0, t);
        meanNormal += weight * canopy.rowNormal[r].xyz;
        meanFace   += weight * canopy.rowFace[r].xyz;
        meanT      += weight * t;
        sumW       += weight;
    }
    sumW = max(sumW, 1e-9);
    meanAlbedo /= sumW;
    meanNormal /= sumW;
    meanFace   /= sumW;
    meanT      /= sumW;

    // The capture's normals are in the view's basis (right, up, toward the eye): up is the world's, toward the eye is the
    // view's horizontal part.
    vec3 toward = dot(V.xz, V.xz) > 1e-8 ? normalize(vec3(V.x, 0.0, V.z)) : vec3(0.0, 0.0, 1.0);
    vec3 right  = cross(vec3(0.0, 1.0, 0.0), toward);
    vec3 normal = normalize(meanNormal.x * right + meanNormal.y * vec3(0.0, 1.0, 0.0) + meanNormal.z * toward + vec3(1e-6));
    vec3 face   = normalize(meanFace.x * right + meanFace.y * vec3(0.0, 1.0, 0.0) + meanFace.z * toward + vec3(1e-6));

    // Chapter 58 section 6's light, with the terms of a field in a steady wind, which is what its mean is: no share of the
    // highlight is lost (farHighlight 1, far 0), the blades' lay adds no light and the gust's sheen is its mean, 1. The
    // mean normal is shorter than one where the blades disagree, and the filtered width widens the highlight by exactly
    // that.
    GrassCanopyLight grass;
    grass.roughness      = canopy.rootColor.w;
    grass.rootRoughness  = canopy.tipColor.w;
    grass.specular       = canopy.dryColor.w;
    grass.translucency   = canopy.light.x;
    grass.highlightModel = uint(canopy.light.z);
    grass.farHighlight   = 1.0;

    // The names the grass's light body reads (GrassLightBody.glsl lists them): the sun's shadow is the body's own, from the
    // blade's face normal, as the grass draws it, so `sunLit` (the ground's shadow) is not used here.
    vec3  albedo           = meanAlbedo;
    float occlusion        = 1.0;
    float layLightGain     = 1.0;
    float gustSheenSun     = 1.0;
    vec3  faceNormal       = face;
    vec3  toCamera         = V;
    float bladeT           = meanT;
    bool  filtered         = true;
    float normalLength     = clamp(length(meanNormal), 0.0, 1.0);
    float gradientVariance = 0.0;
    float far              = 0.0;
    #include "../Grass/GrassLightBody.glsl"

    vec3 lit = color;
    if (view >= GRASS_VIEW_AMBIENT && view <= GRASS_VIEW_SPECULAR)
    {
        lit = view == GRASS_VIEW_AMBIENT ? ambientColor : view == GRASS_VIEW_DIFFUSE ? diffuseColor
            : view == GRASS_VIEW_THROUGH ? throughColor : specularColor;
    }
    return mix(ground, lit, cover);
}
#endif   // PF_GRASS_CANOPY
```

In `main`, below `vec3  color;`:

```glsl
#ifdef PF_GRASS_CANOPY
    bool  canopyDrew  = false;   // Chapter 58 section 7: whether the canopy took part, and the share of the ground it hid
    float canopyCover = 0.0;
#endif
```

Below `color = albedo * lightAt(shading, sunLit, worldPosition);`, where your grey lines have been:

```glsl
#ifdef PF_GRASS_CANOPY

            // Chapter 58 section 7: the grass the blades no longer draw, over this ground. Only the shaded grass, and the
            // four light views of it, reach the terrain: the other views are of the blades themselves.
            uint canopyView = uint(canopy.control.z);
            if (canopy.control.x > 0.5 && (canopyView == GRASS_VIEW_SHADED
                || (canopyView >= GRASS_VIEW_AMBIENT && canopyView <= GRASS_VIEW_SPECULAR)))
            {
                color = grassCanopy(color, N, V, sunLit, canopyView, canopyCover);
                canopyDrew = true;
            }
#endif
```

And above the comment that begins with `// Section 1: dark lines along every cell edge`, a
view of the cover. You know it already:

```glsl
#ifdef PF_GRASS_CANOPY
    // Chapter 58 section 7: the canopy's cover as grey, over whatever the views above drew, unhazed as they are.
    if (canopyDrew && canopy.control.y > 0.5)
    {
        color = vec3(canopyCover);
    }
#endif
```

**Compiling it twice.** In `premake5.lua`, above `local function configureShaderBuilds()`:

```lua
-- Chapter 58 section 7: one source, two shaders. A file listed here is compiled a second time with a macro defined, so the
-- shader without the macro keeps the bytes it had (Chapter 56's rule) and the variant needs no copy of the source.
local shaderVariants = {
    ["Shaders/Horizon/Terrain.frag.glsl"] = { { path = "Horizon/TerrainCanopy.frag", define = "PF_GRASS_CANOPY" } },
}
```

Below `buildoutputs { output }`:

```lua
            for _, variant in ipairs(shaderVariants[file] or {}) do
                buildoutputs { "%{cfg.targetdir}/Shaders/" .. variant.path .. ".spv" }
            end
```

In the loop over the configurations, this takes the place of the eight lines from
`filter { "files:" .. file,` to the `}` that closes `buildcommands`:

```lua
                local function compile(defines, target)
                    return '"$(VULKAN_SDK)/Bin/glslc.exe" -fshader-stage=' .. stage ..
                        ' --target-env=vulkan1.3 ' .. flags .. limits .. defines ..
                        ' -I "%{wks.location}/../../Shaders/Include"' ..
                        ' "%{wks.location}/../../Shaders/' .. path .. '.glsl" -o "' .. target .. '" || exit /b 1'
                end
                local commands = { '{MKDIR} "%{cfg.targetdir}/Shaders/' .. folder .. '"', compile("", output) }
                for _, variant in ipairs(shaderVariants[file] or {}) do
                    table.insert(commands, compile(" -D" .. variant.define, "%{cfg.targetdir}/Shaders/" .. variant.path .. ".spv"))
                end
                filter { "files:" .. file, "configurations:" .. configuration }
                    buildcommands(commands)
```

Call `Build-Program` now, before you go on. If `TerrainCanopy.frag.spv` lies in
`Build\Artifacts\Release\SandboxGame\Shaders\Horizon`, both forms of the shader compile.
Nothing draws with the new one yet.

**Two more pipelines.** `Record` is told which form of the shader to draw with. In
`Terrain.h`, in place of its comment and its declaration:

```cpp
    // Inside the scene pass, after the clear to depth 0: every ring in one draw, centred on `ringCenter`. Chapter 58 section 7:
    // `canopy` draws them with the shader that has the grass canopy; off, the terrain's own shader draws, as before the chapter.
    void Record(VkCommandBuffer commandBuffer, const vulkan_graphics::SceneRenderer& sceneRenderer,
                uint32_t frameIndex, const TerrainSettings& settings, glm::vec2 ringCenter, bool skyOn, bool canopy) const;
    // Chapter 58 section 7: whether the ground is drawn with its materials, the test behind the shader's TERRAIN_GROUND: the
    // setting asks for it and the map was loaded. The canopy sits in that branch of the shader.
    bool GroundMaterialsDrawn(const TerrainSettings& settings) const { return m_materials.MapSize() > 0 && settings.groundMaterials; }
```

Below `VkPipeline       m_pipeline = VK_NULL_HANDLE;`:

```cpp
    VkPipeline       m_canopyPipeline = VK_NULL_HANDLE;   // Chapter 58 section 7: the same state, TerrainCanopy.frag.spv
    VkPipeline       m_coastalBedCanopyPipeline = VK_NULL_HANDLE;   // and the coastal bed's, which shares the fragment shader
```

In `Terrain.cpp`, in `Shutdown`, below the line that destroys `m_pipeline`:

```cpp
    vkDestroyPipeline(device, m_canopyPipeline, nullptr);          // Chapter 58 section 7
    vkDestroyPipeline(device, m_coastalBedCanopyPipeline, nullptr);
```

and below the one that sets it to null:

```cpp
    m_canopyPipeline        = VK_NULL_HANDLE;
    m_coastalBedCanopyPipeline = VK_NULL_HANDLE;
```

In `CreatePipeline`, below the `if` that checks `m_pipeline`:

```cpp
    // Chapter 58 section 7: the terrain's shader with the canopy, for the frames that draw it; everything else is the same.
    auto canopyDesc = desc;
    canopyDesc.fragmentShader = "Horizon/TerrainCanopy.frag.spv";
    m_canopyPipeline = createGraphicsPipeline(m_context.device, m_pipelineCache, canopyDesc);
    if (m_canopyPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the terrain's canopy pipeline failed.");
    }
```

The strip along the beach has a mesh of its own, but the same fragment shader. Below the
line that checks `m_coastalBedPipeline`:

```cpp
    // The coastal bed draws with the terrain's fragment shader too, so its canopy frames need the variant as well.
    coastalDesc.fragmentShader = "Horizon/TerrainCanopy.frag.spv";
    m_coastalBedCanopyPipeline = createGraphicsPipeline(m_context.device, m_pipelineCache, coastalDesc);
    if (!m_coastalBedCanopyPipeline) { return InitializationResult::failure("Creating the stable coastal bed's canopy pipeline failed."); }
```

In `DrawConstants`, in place of the line with `const bool ground`:

```cpp
    const bool ground = GroundMaterialsDrawn(settings);   // Chapter 58 section 7: one test, which CanopyDraws shares
```

The first two lines of `Record`:

```cpp
void Terrain::Record(VkCommandBuffer commandBuffer, const SceneRenderer& sceneRenderer, uint32_t frameIndex,
                     const TerrainSettings& settings, glm::vec2 ringCenter, bool skyOn, bool canopy) const
```

In it, the line that binds `m_pipeline`:

```cpp
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, canopy ? m_canopyPipeline : m_pipeline);
```

and the one that binds `m_coastalBedPipeline`:

```cpp
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, canopy ? m_coastalBedCanopyPipeline : m_coastalBedPipeline);
```

**The switches.** One function, `CanopyDraws`, decides whether there is a canopy in this frame.

**Work it out:** what must be true for that? Find three things.

<details>
<summary>Check your answer</summary>

The grass is on. Its sums have arrived, and they are not there before the third frame. And
the canopy is switched on. Then there are two more. The ground is drawn with its materials,
because the canopy asks them where grass grows. And the view of the grass shows it whole or
shows a part of its light. All other views are about single blades.

</details>

In `CoastalArea.h` the comment of `makeGrassCanopyBlock` changes first:

```cpp
// Chapter 58 section 5: the terrain's canopy block from this frame's packed grass parameters (the colours already linear),
// the island push's habitat inputs and the folded capture. `draws` false gives the zero block, which draws nothing. A free
// function so the supplied test can call it without a device. `coverView` asks the shader to paint the cover as grey; the
// block carries it only where the canopy draws.
```

Below `SetGrassEnabled`:

```cpp
    void SetGrassCanopy(bool enabled) { m_canopy = enabled; }              // Chapter 58 section 7
    void SetGrassCanopyView(bool enabled) { m_canopyView = enabled; }
```

Below `GrassEnabled`, the function:

```cpp
    // Chapter 58 section 7: whether the terrain's canopy shader draws anything this frame, and so whether it is bound at all:
    // the grass is on, its table is folded, the canopy switch is on, the grass's debug view is the shaded grass or one of
    // the four light views, and the ground is drawn with the materials (`groundDrawn`, Terrain::GroundMaterialsDrawn: the
    // setting and a loaded map, the same test that sets the shader's flag). The cover view only adds to a canopy that draws,
    // so it asks for nothing alone. Otherwise the base shader draws, and the frame is the base's by construction.
    bool CanopyDraws(bool groundDrawn) const
    {
        const uint32_t view = static_cast<uint32_t>(m_grassSettings.debugView);
        const bool lightView = view == GRASS_VIEW_SHADED || (view >= GRASS_VIEW_AMBIENT && view <= GRASS_VIEW_SPECULAR);
        return groundDrawn && lightView && m_grassEnabled && m_grass.CanopyTable().valid && m_canopy;
    }
```

Below `bool m_grassEnabled = true;`:

```cpp
    bool m_canopy = true;        // Chapter 58 section 7: the grass beyond the blades' reach, drawn by the terrain
    bool m_canopyView = false;   // and its cover, as grey
```

In `CoastalArea.cpp`, in `Prepare`, the line that calls `makeGrassCanopyBlock`:

```cpp
        canopy = makeGrassCanopyBlock(parameters, push, m_grass.CanopyTable(), m_canopyView,
            m_canopy && m_grass.CanopyTable().valid);
```

In `DrawControls`, below the line with **Island grass**:

```cpp
    debug_panels::checkbox("Grass canopy", &m_canopy);
    debug_panels::checkbox("Show canopy cover", &m_canopyView);
```

In `HorizonDemo.h`, below `SetGrassDebugView`:

```cpp
    void SetGrassCanopy(bool enabled) { m_coastal.SetGrassCanopy(enabled); }               // --grass-canopy
    void SetGrassCanopyView(bool enabled) { m_coastal.SetGrassCanopyView(enabled); }       // --grass-canopy-view
```

In `HorizonDemo.cpp`, in `Record`, the line that calls `m_terrain.Record`:

```cpp
    m_terrain.Record(commandBuffer, m_sceneRenderer, frame.frameIndex, m_terrainSettings, m_ringCenter, skyOn,
                     m_coastalActive && m_coastal.CanopyDraws(m_terrain.GroundMaterialsDrawn(m_terrainSettings)));   // Chapter 58 section 7: the canopy's shader only when the canopy draws
```

**And two flags.** In `Main.cpp`, in `LaunchSettings`, below the line with `coastGrass`:

```cpp
    bool                              grassCanopy = true;       // Chapter 58 section 7: --grass-canopy 0|1
    bool                              grassCanopyView = false;  // --grass-canopy-view 0|1
```

In `parseSettings`, below the block that reads `--coast-grass`:

```cpp
        else if (key == "--grass-canopy" || key == "--grass-canopy-view")
        {
            settings.coastValuesValid &= value == "0" || value == "1";
            (key == "--grass-canopy" ? settings.grassCanopy : settings.grassCanopyView) = value == "1";
        }
```

In `main`, the message about these flags:

```cpp
        Log::error("--coast-grass, --coast-sea, --coast-flow, --grass-canopy and --grass-canopy-view must be 0 or 1.");
```

and below `horizonDemo.SetCoastalGrassEnabled(settings.coastGrass);`:

```cpp
    horizonDemo.SetGrassCanopy(settings.grassCanopy);
    horizonDemo.SetGrassCanopyView(settings.grassCanopyView);
```

### Checkpoint 12: grass to the horizon

Call `Build-Program` and `Start-Horizon`. **Look at the place where the field ended.** The
ground under the last cards and behind them has the color and the light of the grass now, as
far as you can see. In **Coastal area** untick **Grass canopy**, and the flat ground is
back. Tick it again.

Then tick **Show canopy cover**, and leave **Island grass** on this time. It is the grey of
Checkpoint 6, but now with the way back through the grass, and with the real habitat.
**Predict:** where is it different? And what do you expect from **Aerial**, 1,000 m up: more
cover or less? Is the grass lighter there, or darker? (For this last question untick
**Show canopy cover** again.)

<details>
<summary>What you see</summary>

Up to 12 m it is black, as before. The low waves in front of you are more even, because the
crests count now. The hill has two sides. On the left it is as it was, because your ray
lands on it from above, and there is no crest in front. But on the right there is a wood,
and little grass grows under trees. So it is much darker there.

From **Aerial** the land is a darker grey. Your ray is steep and meets few clumps, so it
gets down to the roots. That is why the grass itself is darker there than along the ground,
where you see almost only its light tips. (The land is not darker: four fifths of it are bare
ground. And the black lines on the far slopes are a fault of the program, not bare ground.)

</details>

If the ground is as flat as before: is the line with `Canopy table` in the log, and is
**Grass view** at **Shaded**? If Horizon does not start at all, and the log names the
canopy's pipeline, the second shader is missing. It should lie in
`Build\Artifacts\Release\SandboxGame\Shaders\Horizon`, as `TerrainCanopy.frag.spv`. Then look at `premake5.lua`
again.

### Checkpoint 13: and without it?

Switched off, the canopy must leave nothing behind:

```powershell
Compare-WithBefore 'Wind edge', 'Coast', 'Forest floor' '--grass-canopy', '0'
```

It says `the same` nine times. Then compare the compiled shaders once more, with the lines
of Checkpoint 10. This time it names three, and says `139 before, 140 after`. **Which one is
new? And why have three shaders of the grass changed?**

<details>
<summary>Check your answers</summary>

New is `TerrainCanopy.frag.spv`. The old `Terrain.frag.spv` has not changed by a byte.

The three are `GrassGenerate.comp`, `IslandGrassGenerate.comp` and `GrassShadow.frag`. They
call the two curves in `GrassClumpSource.h` that have become functions of their own. Because
of that the compiler puts two constants in another order. The pictures show that it makes no
difference.

</details>

**Now both barriers of `RecordCanopy` have something to do,** because a shader reads the
block. Break them, one after the other, and run the Debug build:

- **C:** (a) is not there at all. Run it with `--msaa 4`, and then with `--msaa 1`.
- **D:** (b) names `VERTEX_SHADER` in place of `FRAGMENT_SHADER`.

```powershell
Build-Program 'Debug'
.\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe --demo Horizon --horizon-view 'Wind edge' --frames 60 --msaa 4
```

<details>
<summary>What validation says</summary>

- **C** with `--msaa 1`: ten times `SYNC-HAZARD-WRITE-AFTER-READ` at `vkQueueSubmit2`, and
  once `SYNC-HAZARD-WRITE-AFTER-WRITE`. (After ten it stops repeating itself.) The update
  writes what the last frame is still reading.
- **D:** ten times `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDraw`. The ground reads what the
  update may still be writing.
- **C** with `--msaa 4`: nothing. And the mistake is the same. With several samples, a pass
  of the water has a barrier with `ALL_GRAPHICS` (`ShorelineOptics.cpp`). Validation thinks
  that this one covers `CLEAR` as well. By the specification it does not.

So a silent validation is no proof. That is why (a) has such a long comment.

</details>

Put both back.

Next in this chapter: [Sections 8 to 10 — How far the cards go](GrassToTheHorizonReach.md).
