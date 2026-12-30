# 15 — Materials and Textures, page 2: surfaces

**Chapter 15's pages:** [1. Part 1 — Textures](15-Materials-And-Textures.md) · **2. Part 2 — Surfaces** · [3. Part 3 — Optional: heights out of a picture](MaterialsTheHeightsInAPicture.md).

Every picture is on its surface now, and every surface is as dull as chalk. This page makes
plastic look like plastic and gold like gold (section 9), gives a flat wall bumps that react to
the sun (sections 10 and 11), and cuts a leaf out of its rectangle (section 11).

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 7, in section 9 | Reflection as a function, and a first highlight | Balls that shine, and gold with a fault |
| [8, end of section 9](#materials-brdf-checkpoint) | The model that everybody uses, GGX | Three models, one click apart |
| 9, end of section 10 | A direction along the picture for each vertex | Numbers in the log |
| 10, in section 11 | Bumps from a picture | Sixteen of them, on a flat wall |
| 11, end of section 11 | Holes from a picture | A leaf |

What you need is in the [header of page 1](15-Materials-And-Textures.md).

<a id="materials-surfaces"></a>

# Part 2 — Surfaces (sections 9–13)

---

## 9. Shading: three BRDFs, side by side

Open `MaterialSweep.usda`. The file has two rows of five balls. Those in front are grey plastic,
those behind are gold, and from left to right they go from as smooth as a mirror to as rough as
chalk. You see ten balls of chalk. The importer has read `metallic` and `roughness`, and they are
in the buffer on the graphics card. Nobody uses them.

Chapter 11's line for the light knows only one kind of surface:

```glsl
color = baseColor * (sunColor * max(dot(N, L), 0.0) + ambientColor);
```

It does not even ask where you stand. A highlight moves when you move. So the place of the eye has
to get into it.

> **Jump:** until now light was a formula. From here on a surface *is* a function. It
> gets two directions, one to the light and one to the eye, and says how much of the light that
> comes from the first goes to the second. It is called a **BRDF**. (The letters stand for
> *bidirectional reflectance distribution function*.) Everything around it stays the same for
> every surface: **what leaves = BRDF × what arrives × cos θ**. You write three of them, and each
> fits into the same place.

### Two words for light, and four directions

- **Radiance**, *L*, is what a pixel of a camera measures: how bright a surface looks from one
  side. What a fragment shader writes is a radiance.
- **Irradiance**, *E*, is how much light arrives on each square metre. It is measured on a
  surface that faces the light. A surface that is tilted by θ gets *E* cos θ, because the same
  light is spread over more of it (Chapter 11, section 14).

![Four unit vectors leaving a shaded point on a surface: n straight up, l toward the light, v toward the eye, and h exactly halfway between l and v.](images/shading-directions.svg)

All four have length 1 and point away from the surface. **n** is the normal, **l** goes to the
light, **v** to the eye, and **h** is halfway between these two. The dot product of two of them is
the cosine of the angle between them. In formulas directions are small and bold, because *L* is
already radiance. In code they are `N`, `L`, `V` and `H`, as everywhere in GLSL.

$$
L_{\text{out}} = f \ E \ (\mathbf{n} \cdot \mathbf{l})
$$

*f* is the BRDF. One thing must be true for it: no surface sends out more light than it gets.

### (a) Lambert

Chalk scatters what it does not swallow evenly into all directions, so it looks equally bright from
everywhere. Its BRDF is then a single number for each color. But which one? Not simply the color
itself.

**Work it out:** put a white sheet under a sky that is equally bright everywhere, with the radiance
*L*. Light from above hits it straight, light from the horizon only grazes it. If you add up the
whole sky, each direction with its cosine, you get an irradiance of exactly π · *L*. (Take that as
given.) A white sheet under an even sky looks as bright as the sky. What must *f* be?

<details>
<summary>Check your answer</summary>

*f* · π*L* = *L*, so *f* = 1/π. And for a surface that is not white:

$\displaystyle f_{\text{Lambert}} = \frac{\text{color}}{\pi}$

A grey floor of 0.5 under a sun that brings *E* = 3 from straight above looks 0.5 / π · 3 = 0.48
bright, from every side.

</details>

Chapter 11 had no π, and still looked right. Its `sunColor` was what a white surface sends back when
it faces the sun. That is the irradiance divided by π, so the shader has to pass π · `sunColor`.

`Shaders/Include/PreviewSurface.glsl` holds the three models. It is an include because Chapter 16
calls it once for every light, and others later. It begins with the surface at one point:

```glsl
// Shaders/Include/PreviewSurface.glsl - Chapter 15. Included, never compiled on its own
// (Chapter 06's glob compiles only Name.stage.glsl). Section 9's three BRDFs - Lambert,
// normalized Blinn-Phong, and GGX - and the two functions that light a surface with them.
#ifndef PF_PREVIEW_SURFACE_GLSL
#define PF_PREVIEW_SURFACE_GLSL

#include "SharedShaderTypes.h"   // BRDF_GGX, BRDF_BLINN_PHONG, BRDF_LAMBERT

const float PI            = 3.14159265358979;
const float MIN_ROUGHNESS = 0.05;   // see section 9: keeps the specular peak finite in half float

// One shading point, after its textures have been applied.
struct SurfaceSample
{
    vec3  baseColor;   // linear
    float metallic;
    float roughness;   // perceptual, as authored; squared below
    float ior;
    uint  brdf;        // BRDF_*: which model shades it - FrameData's, the same for every pixel
};

#endif
```

and everything else goes between the struct and the `#endif`:

```glsl
// PreviewSurface.glsl - (a), after the struct.
// (a) Lambert: light leaves equally in every direction, so the BRDF is one number per channel.
vec3 lambertBrdf(SurfaceSample s)
{
    return s.baseColor / PI;
}
```

**Write the function around it**, for Lambert only. It is the formula above, and nothing at all when
the light is behind the surface:

```glsl
// Radiance reflected toward V from one light arriving along L.
vec3 evaluatePreviewSurface(SurfaceSample s, vec3 N, vec3 V, vec3 L, vec3 irradiance);
```

<details>
<summary><code>evaluatePreviewSurface</code>, for now</summary>

```glsl
vec3 evaluatePreviewSurface(SurfaceSample s, vec3 N, vec3 V, vec3 L, vec3 irradiance)
{
    float NdotL = dot(N, L);
    if (NdotL <= 0.0) { return vec3(0.0); }               // the light is behind the surface
    return lambertBrdf(s) * irradiance * NdotL;
}
```

</details>

### Switching between them live

To compare three models, you want to switch while you look. The choice is a number in `FrameData`,
where every shader can read it. Nothing has to be built again when it changes. In
`SharedShaderTypes.h`, above `struct FrameData`:

```c
/* Chapter 15: FrameData::brdf, the model that shades every surface (section 9). */
#define BRDF_GGX         0u
#define BRDF_BLINN_PHONG 1u
#define BRDF_LAMBERT     2u
```

at the end of `FrameData`, after `ambientColor`:

```c
    /* Chapter 15: which BRDF shades every surface, the same for every pixel. */
    uint  brdf;             /* 272  BRDF_*; 0 is GGX */
    uint  padding2;         /* 276  keeps the size a multiple of 16 */
    uint  padding3;         /* 280 */
    uint  padding4;         /* 284 */
```

and the asserts. The first replaces the old one, the second is new:

```c
    static_assert(sizeof(FrameData) == 288, "FrameData layout drifted.");
    static_assert(offsetof(FrameData, brdf) == 272, "FrameData alignment drifted.");
```

**Work it out:** why is GGX number 0, when you write it last?

<details>
<summary>Check your answer</summary>

`makeFrameData` starts from a struct full of zeros, and a demo fills in what it knows. All the other
demos know nothing about this field. They get 0, and 0 should be the best of the three.

</details>

The viewer keeps the choice beside `m_shading`, shows it under the views, and puts it into
the frame's data after the ambient color:

```cpp
// Demos/UsdViewer/UsdViewerDemo.h, private, beside m_shading (Chapter 15).
uint32_t m_brdf = BRDF_GGX;   // Chapter 15 section 9: FrameData::brdf
```

```cpp
        // Demos/UsdViewer/UsdViewerDemo.cpp, DrawPanel: after the shading radio buttons (Chapter 15).
        // Chapter 15 section 9: the BRDF every surface is shaded with, carried by FrameData.
        int brdf = static_cast<int>(m_brdf);
        ImGui::TextUnformatted("BRDF:");
        ImGui::SameLine();
        ImGui::RadioButton("Lambert", &brdf, BRDF_LAMBERT);
        ImGui::SameLine();
        ImGui::RadioButton("Blinn-Phong", &brdf, BRDF_BLINN_PHONG);
        ImGui::SameLine();
        ImGui::RadioButton("GGX", &brdf, BRDF_GGX);
        m_brdf = static_cast<uint32_t>(brdf);
```

```cpp
// Demos/UsdViewer/UsdViewerDemo.cpp, Record: after Chapter 11's frameData.ambientColor (Chapter 15).
frameData.brdf           = m_brdf;   // Chapter 15 section 9
```

The choice is the same for every pixel of a frame. That matters: a graphics card shades
pixels in groups that go through the code together. If half of a group went one way and half
the other, the group would have to go both ways. Here it never does.

### The shader uses it

`Mesh.frag.glsl` includes the new file after `MaterialSet.glsl`:

```glsl
#include "PreviewSurface.glsl"
```

In `main()` two lines compute the color, `diffuse` and `color`, below the comment about
Chapter 11. These take their place. They read three more pictures, each with section 6's
formula:

```glsl
    // For now (section 9): the material's BRDF under Chapter 11's sun. Section 11 replaces main() whole.
    SurfaceSample s;
    s.baseColor = baseColor;
    s.metallic  = material.metallic  * remapScalar(texture(metallicTexture,  uv), material.metallicMap);
    s.roughness = material.roughness * remapScalar(texture(roughnessTexture, uv), material.roughnessMap);
    s.ior       = material.ior;
    s.brdf      = frame.brdf;   // section 9's choice, the same for every pixel
    float occlusion = material.occlusion * remapScalar(texture(occlusionTexture, uv), material.occlusionMap);

    // One sun, as in Chapter 11. sunColor is irradiance / pi (section 9).
    vec3 V = normalize(frame.cameraPosition.xyz - worldPosition);
    vec3 L = -frame.sunDirection.xyz;
    vec3 color = evaluatePreviewSurface(s, N, V, L, PI * frame.sunColor.rgb)
               + frame.ambientColor.rgb * occlusion * s.baseColor   // for now
               + emissive;
```

Run `GenerateProjects.bat`. The build watches only the includes that it knew when the project
was generated, and later you will change the new one alone. Then build, and look at both test
scenes. **Nothing may have changed.** That is the test: the π in the BRDF and the π in the light cancel. If everything is three times too bright or too
dark, one of them is missing.

### Where a highlight comes from

Look at a rough surface closely enough, and it is made of countless tiny mirrors, called
**microfacets**. A mirror sends light from **l** to **v** only if its own normal is exactly
**h**. So the question "how bright is the highlight here?" becomes "how many of the little
mirrors face **h**?" On a smooth surface nearly all of them face **n**, and the highlight is
small and bright. On a rough one they face everywhere, and it is wide and weak. The shape
that one ray of light spreads into is called a **lobe**.

How far they spread is one number, **α**. The `roughness` of a material is not that number.
It is made for a slider, and α is its square, so that more of the slider's way goes to the
smooth end, where the eye sees differences. A roughness of 0.5 gives α = 0.25.

**How much does one of those mirrors reflect?** Less than you would think, if you look
straight at it. And everything, if you look along it. Think of a lake: at your feet you see
the ground, and far away the sky. That is the **Fresnel** effect. With **F0** for looking
straight and **F90** for looking along, Schlick's approximation is

$$
F = F_0 + (F_{90} - F_0)\thinspace(1 - \mathbf{v} \cdot \mathbf{h})^5
$$

**Work it out** for F0 = 0.04 and F90 = 1: how much is reflected at 60° (the cosine is 0.5),
and how much at 85° (0.087)?

<details>
<summary>Check your answers</summary>

At 60° it is 0.04 + 0.96 · 0.5⁵ = 0.07, still next to nothing. At 85° it is 0.65. The fifth
power keeps it low nearly all the way, and then it shoots up.

</details>

**And what is F0?** That depends on what the thing is made of, and there are two kinds.

- **Everything that is no metal**, plastic, wood, stone, skin: a small part is reflected at
  the surface, and it has no color. The rest goes in, is scattered, and comes out again with
  the color of the thing. That is the chalk part. How much is reflected follows from `ior`:
  `((ior − 1) / (ior + 1))²`, which is 0.04 for 1.5.
- **Metals** reflect everything at the surface and give it their color. Nothing comes out
  from inside, so a metal has *no* chalk part. The yellow of gold is the yellow of its
  reflection.

`metallic` blends between them. What is reflected at the surface cannot go in as well, so
the chalk part is multiplied by (1 − F), and by (1 − `metallic`):

```glsl
// PreviewSurface.glsl - shared by (b) and (c), after lambertBrdf.
// What the surface reflects head-on (f0) and at grazing angles (f90). USD's viewer's blend.
void fresnelEndpoints(SurfaceSample s, out vec3 f0, out vec3 f90)
{
    float r    = (1.0 - s.ior) / (1.0 + s.ior);           // 0.2 at ior 1.5: r * r = 0.04
    vec3  tint = mix(vec3(1.0), s.baseColor, s.metallic); // metals tint their reflection
    f0  = mix(r * r * tint, tint, s.metallic);
    f90 = tint;
}

// F: Schlick's Fresnel. How much a facet reflects, from f0 head-on up to f90 at grazing angles.
// The max: VdotH is at most 1 only in exact arithmetic. It is a dot of two normalized vectors, and
// where they nearly coincide a GPU's approximate normalize can put it a hair above 1; pow of a
// negative number is NaN.
vec3 schlickFresnel(vec3 f0, vec3 f90, float VdotH)
{
    return mix(f0, f90, pow(max(1.0 - VdotH, 0.0), 5.0));
}
```

### (b) Normalized Blinn-Phong

The oldest way to count the mirrors is a power: (**n** · **h**)ⁿ. It is 1 where **h** is the
normal, and falls off to the sides, faster for a large n. n is the **shininess**, and
`n = 2 / α² − 2` makes it from the roughness.

**Work it out:** the power is 1 at its peak, whatever n is. You make a surface smoother, so
its highlight gets narrower. What happens to all the light in it together? What should
happen?

<details>
<summary>Check your answer</summary>

It would get less and less, because a narrower peak of the same height holds less. But a
smoother surface does not swallow light, it only spreads it less. So the peak has to grow
while it gets narrow.

</details>

The factor (n + 8) / 8π does that, not exactly, but well enough. For a roughness of 0.5, n
is 30 and the factor 1.5. For 0.2, n is 1248 and the factor 50. Together with the chalk part
the model is

$$
f_{\text{Blinn-Phong}} = (1 - F)(1 - m)\thinspace\frac{\text{color}}{\pi} + F\thinspace\frac{n + 8}{8\pi}\thinspace(\mathbf{n} \cdot \mathbf{h})^n
$$

with *m* for `metallic`. The code of the lobe goes after `schlickFresnel`:

```glsl
// PreviewSurface.glsl - (b), after schlickFresnel.
// (b) Normalized Blinn-Phong: an approximate width normalization of the lobe (N.H)^n.
// The roughness-to-exponent mapping below does not match GGX's peak or full shape,
// or guarantee energy conservation at every view.
float blinnPhongLobe(float NdotH, float alpha)
{
    float n = max(2.0 / (alpha * alpha) - 2.0, 1e-4);   // shininess; above 0, so pow(0, n) is defined
    return (n + 8.0) / (8.0 * PI) * pow(NdotH, n);
}
```

At a roughness of 1 n would be 0, and GLSL does not say what 0 to the power of 0 is. Hence
the `max`.

<a id="ch15-light-contribution"></a>

### Attempt CH15-light-contribution: one light on one surface

Now `evaluatePreviewSurface` gets its second model. Lambert stays as it is, and is chosen
with `BRDF_LAMBERT`. For every other choice, for now, take Blinn-Phong. The functions above
are your parts. Do not change them.

- **h** is halfway between **v** and **l**.
- α is the square of the roughness, but the roughness never goes below `MIN_ROUGHNESS`. At 0
  the peak would be infinitely high.
- The result is what the formula says: the chalk part and the lobe, times the light that
  arrives, times its cosine.

**Acceptance:** Checkpoint 7. And on paper: for Lambert, white, *E* = 1 and **n** · **l** =
0.5 it returns 0.5 / π. A light from behind gives 0 in both models. At `metallic` 1 only the
lobe is left.

**Transfer:** the sun gets twice as strong. What happens to the number that this function
returns, and what to the pixel that you see?

<details>
<summary>Hint 1: two different cosines</summary>

**n** · **l** belongs to the light that arrives. **n** · **h** belongs to the lobe, and
**v** · **h** to Fresnel. None of them replaces another.

</details>

<details>
<summary>Hint 2: the order</summary>

First leave if the light is behind. Then Lambert, which needs nothing more. Then **h**, α,
the two ends of Fresnel, and F.

</details>

<details>
<summary>Hint 3: dot products that go below 0</summary>

`NdotH` and `VdotH` go into powers. Keep them at 0 or above with `max`.

</details>

<details>
<summary>Worked solution: <code>evaluatePreviewSurface</code> with two models</summary>

```glsl
vec3 evaluatePreviewSurface(SurfaceSample s, vec3 N, vec3 V, vec3 L, vec3 irradiance)
{
    float NdotL = dot(N, L);
    if (NdotL <= 0.0) { return vec3(0.0); }               // the light is behind the surface
    if (s.brdf == BRDF_LAMBERT) { return lambertBrdf(s) * irradiance * NdotL; }   // (a)

    vec3  H     = normalize(V + L);
    float NdotH = max(dot(N, H), 0.0);
    float VdotH = max(dot(V, H), 0.0);

    float roughness = max(s.roughness, MIN_ROUGHNESS);
    float alpha     = roughness * roughness;

    vec3 f0;
    vec3 f90;
    fresnelEndpoints(s, f0, f90);
    vec3 F = schlickFresnel(f0, f90, VdotH);

    vec3 specular = F * blinnPhongLobe(NdotH, alpha);                                        // (b)
    vec3 diffuse  = (1.0 - F) * (1.0 - s.metallic) * s.baseColor / PI;
    return (diffuse + specular) * irradiance * NdotL;
}
```

**The transfer.** The number doubles, in every model. The pixel does not: it is encoded, so
twice the light is far from twice the byte, and what is above 1 is cut off (Chapter 8,
section 4).

</details>

One more line, in `Mesh.frag.glsl`. The light from all around meets the same surface. A
metal has no chalk part for it, either. So "for now" becomes

```glsl
               + frame.ambientColor.rgb * occlusion * (1.0 - s.metallic) * s.baseColor   // for now, again
```

### Checkpoint 7: they shine

Build, and open `MaterialSweep.usda`. ("GGX" and "Blinn-Phong" still give the same picture.)

- The balls have highlights now. On the right they are wide and weak, and they get smaller
  and brighter to the left. On the two leftmost balls the highlight is a quarter of a pixel
  wide, and may fall between the pixels. That gold ball is then quite black. They wander when you fly round.
- On the plastic, "Lambert" gives you the chalk back.
- **Something is wrong with the gold.** Look at its shady side.

<details>
<summary>What is wrong, and why</summary>

It is black. A metal shows only what it reflects, and here it has nothing but the sun to
reflect. In a real room it would show you the walls.

</details>

### Ambient, and what occlusion means

`ambientColor` stands for that room: light that comes evenly from everywhere. (Chapter 24
replaces it with a real sky.) A surface reflects a part of it like chalk, and a part at its
surface. For the second part take the simplest answer: the share that is reflected straight
on, F0.

$$
\text{ambient} \cdot \text{occlusion} \cdot \big((1 - F_0)(1 - m) \cdot \text{color} + F_0\big)
$$

`occlusion` is how much of its surroundings a point can see. Deep in a fold that is little.
So it makes the light from all around darker, and not the sun; whether the sun gets there is
a question of shadows (Chapter 17).

**Write `evaluateAmbient`**, the last function of the file. Lambert knows no reflection at
the surface. For it, leave Chapter 11's color times ambient.

```glsl
vec3 evaluateAmbient(SurfaceSample s, vec3 ambient, float occlusion);
```

<details>
<summary><code>evaluateAmbient</code></summary>

```glsl
// PreviewSurface.glsl, after evaluatePreviewSurface: the last function before the #endif.
// Constant light from every direction: the diffuse part plus the head-on reflection. A stand-in
// for image-based lighting (section 9); `occlusion` darkens it, and only it. Lambert has no
// reflection, so it gets Chapter 11's baseColor * ambient.
vec3 evaluateAmbient(SurfaceSample s, vec3 ambient, float occlusion)
{
    if (s.brdf == BRDF_LAMBERT) { return ambient * occlusion * s.baseColor; }
    vec3 f0;
    vec3 f90;
    fresnelEndpoints(s, f0, f90);
    return ambient * occlusion * ((1.0 - f0) * (1.0 - s.metallic) * s.baseColor + f0);
}
```

</details>

In `Mesh.frag.glsl` it takes the place of the line "for now, again". And the last line of
`main` keeps very bright highlights in check:

```glsl
    vec3 color = evaluatePreviewSurface(s, N, V, L, PI * frame.sunColor.rgb)
               + evaluateAmbient(s, frame.ambientColor.rgb, occlusion)
               + emissive;
```

```glsl
    outColor = vec4(min(color, vec3(64000.0)), 1.0);
```

(The scene's image holds numbers up to 65504. What is larger becomes infinite, and one day
somebody divides infinity by infinity.)

Build again. The gold is gold all round.

### (c) The microfacet BRDF: GGX

Blinn-Phong was made to look good. The model that films and games use today starts from the
mirrors, and asks three questions about them:

$$
f_{\text{specular}} = \frac{D \ G \ F}{4\thinspace(\mathbf{n} \cdot \mathbf{l})(\mathbf{n} \cdot \mathbf{v})}
$$

**D: how many of them face h?** The answer is a distribution with the name GGX:

$$
D = \frac{\alpha^2}{\pi\thinspace\big((\mathbf{n} \cdot \mathbf{h})^2\thinspace(\alpha^2 - 1) + 1\big)^2}
$$

**Work it out:** how high is its peak, where **n** · **h** is 1? Put in a roughness of 0.5,
of 0.2 and of 1.

<details>
<summary>Check your answers</summary>

1 / (πα²). With α = 0.25 that is 5.1. A roughness of 0.2 has α = 0.04 and a peak of 199, and
a roughness of 1 has 0.32. A high needle when it is smooth, a flat hill when it is rough.

And at 0.05, the smallest that `MIN_ROUGHNESS` allows, it is 51,000. That is why the last
line of `main` has its `min`.

</details>

To the sides it falls off more slowly than Blinn-Phong's power. That gives each highlight a
soft glow around it, as real materials have.

**G: how many of those are not hidden?** On a rough surface the little mirrors stand in each
other's way, for the light as well as for the eye, and the more so the flatter you look:

$$
G = G_1(\mathbf{n} \cdot \mathbf{v})\ G_1(\mathbf{n} \cdot \mathbf{l}), \qquad G_1(x) = \frac{x}{x\thinspace(1 - k) + k}, \qquad k = \frac{\alpha}{2}
$$

It is 1 when you look straight at the surface, and goes to 0 when you look along it.

**F: how much does each reflect?** You have that.

The number below the line comes from counting correctly: D counts mirrors by the direction
of their *normals*, and you want to know the *light* by its direction. Take it as given.
(Walter et al. derive it; see the sources.)

**Write both functions, and the third model.** They go after `blinnPhongLobe`,
`ggxDistribution(NdotH, alpha)` and `smithGeometry(NdotV, NdotL, alpha)`. In
`evaluatePreviewSurface` only the lobe is another one. You need **n** · **v** now, and it
stands below the line. When you look exactly along a surface it is 0. Do not let it get
below 0.0001.

<details>
<summary>The two functions</summary>

```glsl
// PreviewSurface.glsl - (c), after blinnPhongLobe.
// (c) D: GGX (Trowbridge-Reitz). The share of microfacets facing the half vector.
float ggxDistribution(float NdotH, float alpha)
{
    float alpha2 = alpha * alpha;
    float d      = NdotH * NdotH * (alpha2 - 1.0) + 1.0;
    return alpha2 / (PI * d * d);
}

// (c) G: Smith, Schlick-GGX form, k = alpha / 2. The share visible from both directions.
float smithGeometry(float NdotV, float NdotL, float alpha)
{
    float k = alpha * 0.5;
    return (NdotV / (NdotV * (1.0 - k) + k)) * (NdotL / (NdotL * (1.0 - k) + k));
}
```

</details>

<details>
<summary><code>evaluatePreviewSurface</code>, whole</summary>

```glsl
// PreviewSurface.glsl, after smithGeometry.
// Radiance reflected toward V from one light arriving along L, whose irradiance on a surface
// facing it is `irradiance`. N, V, L: unit vectors in world space, V and L pointing away from
// the surface. s.brdf picks the model; it is the same for every pixel, so the branch is uniform.
vec3 evaluatePreviewSurface(SurfaceSample s, vec3 N, vec3 V, vec3 L, vec3 irradiance)
{
    float NdotL = dot(N, L);
    if (NdotL <= 0.0) { return vec3(0.0); }               // the light is behind the surface
    if (s.brdf == BRDF_LAMBERT) { return lambertBrdf(s) * irradiance * NdotL; }   // (a)

    float NdotV = max(dot(N, V), 1e-4);
    vec3  H     = normalize(V + L);
    float NdotH = max(dot(N, H), 0.0);
    float VdotH = max(dot(V, H), 0.0);

    float roughness = max(s.roughness, MIN_ROUGHNESS);
    float alpha     = roughness * roughness;

    vec3 f0;
    vec3 f90;
    fresnelEndpoints(s, f0, f90);
    vec3 F = schlickFresnel(f0, f90, VdotH);

    vec3 specular;
    if (s.brdf == BRDF_BLINN_PHONG)
    {
        specular = F * blinnPhongLobe(NdotH, alpha);                                         // (b)
    }
    else
    {
        specular = F * ggxDistribution(NdotH, alpha) * smithGeometry(NdotV, NdotL, alpha)
                 / (4.0 * NdotL * NdotV);                                                     // (c)
    }
    vec3 diffuse = (1.0 - F) * (1.0 - s.metallic) * s.baseColor / PI;
    return (diffuse + specular) * irradiance * NdotL;
}
```

</details>

<a id="materials-brdf-checkpoint"></a>

### Checkpoint 8: three models, one click apart

Open `MaterialSweep.usda`, and click through the three.

- [ ] **Lambert:** no highlight anywhere, and the gold is yellow paint.
- [ ] **Blinn-Phong** and **GGX:** the highlights are in the same places. With Blinn-Phong
      they end, with GGX they have a glow around them. On the leftmost plastic ball that is
      the difference between almost nothing and a bright point. The roughest gold is much
      brighter with Blinn-Phong. **Why?** Put a roughness of 1 into (n + 8) / 8π, and into D
      / 4.
- [ ] Set the sun's Azimuth to 180 and its Elevation to 8, so that it is low *behind* the
      balls. Under GGX the smooth plastic balls get a bright edge at the top. **Why there?**
- [ ] `MaterialTest.usda` looks under Lambert as it did at checkpoint 6, and the grey bands
      keep their bytes in all three models.

<details>
<summary>Check your answers</summary>

At a roughness of 1, n is 0, and (n + 8) / 8π is 0.32. D / 4 is 0.08. For smooth surfaces
the 8 does not matter, and the two agree. Here it makes Blinn-Phong four times as high. (That
is for looking straight at it, with the light behind you. At a slant G and the cosines below
the line together make GGX brighter, so the difference is smaller.)

At the edge you look along the surface, and the light comes along it, too. **v** · **h** is
only about 0.2, and Fresnel shoots up from 0.04 to about 0.4: the plastic is nearly half a
mirror there. On
the gold balls the edge is golden, because F90 is the color of the metal.

</details>

---

## 10. Tangents

Open `MaterialTest.usda` and look at `BumpsPanel`. It is flat, although it has a picture of
bumps. That picture is a **normal map**. Each of its texels is a direction: where the
surface *would* look, if the bumps were real. The shader only has to use this direction in
place of the normal.

**Work it out:** a texel says (1, 0, 0), "to the right". The same picture is on a wall and
on the floor. Which way is that in the world?

<details>
<summary>Check your answer</summary>

On each of them another way, and on a wall that is turned, another one again. "Right" is
right *in the picture*. So the directions in the file are relative to the picture: red is to
the right, along `u`. Green is up. And blue is straight out of the surface. (Most of a
surface looks mostly straight out, and (0, 0, 1) is stored as (128, 128, 255). That is why
these pictures are all light blue.)

</details>

So the shader needs three directions in the world: where the picture's right is, where its
up is, and what is straight out. The third is the normal. The first is called the
**tangent**, T, the second the **bitangent**, B. They depend on how the picture lies on the
mesh, so every vertex has its own.

![One textured quad seen from the front, with the frame at a point on it: the tangent T points right along the image, toward +u; the bitangent B points up the image; the normal N points out of the page, toward you.](images/tangent-frame-on-a-quad.svg)

> **Jump:** a vertex had one direction so far, its normal. Now it has three, a small frame
> that lies in the surface. The colors of a normal map are coordinates in this frame. When
> bumps look wrong later, ask which of the three directions is not what the picture means.

**Where they come from.** Take one triangle. Two of its edges are e1 and e2. Along the first
`u` changes by du1 and the "up" of the picture by dv1; along the second by du2 and dv2. On a
flat triangle that means

```text
e1 = du1 T + dv1 B
e2 = du2 T + dv2 B
```

T is how far you go in the world for one unit of `u`. Two equations, two unknowns. **Solve
them for T**, before you look.

<details>
<summary>The solution</summary>

Multiply the first by dv2 and the second by dv1, and subtract. B falls out:

```text
r = 1 / (du1 dv2 - du2 dv1)
T = r (dv2 e1 - dv1 e2)
B = r (du1 e2 - du2 e1)
```

If the number below the line is 0, the triangle has no area in the picture, and there is no answer.

</details>

**Only one bit of B is stored.** It is at a right angle to N and T, so the shader can
compute it: `cross(N, T)`. But that gives one of two directions, and which of the two is
right depends on whether the picture was put on mirrored. (Artists do that all the time: one
painted ear serves for two.) So `tangent.w` holds +1 or −1. The `Vertex` has had this place
since Chapter 11.

**One trap.** Green means *up* in the picture. The engine's `v` runs *down*, since Chapter
14 turned it round. So dv is the negative of the difference in `v`. With the wrong sign each
bump becomes a dent for light from above.

`Source/PillowFort/Scene/Tangents.h`:

```cpp
// Source/PillowFort/Scene/Tangents.h
#pragma once

#include "PillowFort/Scene/MeshData.h"

namespace pf::scene {

// Fills every vertex's tangent from positions, normals, and texture coordinates: xyz is the
// direction in which u increases, w the sign that turns cross(normal, tangent) into the
// direction in which the image's "up" increases. Every vertex gets a unit tangent
// perpendicular to its normal, even where the texture coordinates are degenerate.
void generateTangents(MeshData& mesh);

} // namespace pf::scene
```

<a id="ch15-tangents"></a>

### Attempt CH15-tangents: a frame for every vertex

Write `generateTangents` in `Tangents.cpp`.

- Go through the triangles. Work out T and B for each, and add them to all three of its
  corners. A triangle without an area in the picture adds nothing.
- Then go through the vertices. What you have collected for T is not quite at a right angle
  to the normal, because a vertex belongs to several triangles. Take away the part that
  points along the normal (that step is called **Gram–Schmidt**), and make it 1 long.
- `w` is +1 if `cross(N, T)` goes the way of the B that you have collected, and −1 if not.
- Every vertex needs a T, even if nothing was collected for it. Any direction at a right
  angle to the normal will do.

**Every** mesh needs them, or some demo's shader reads zeros. There are two places where
meshes are made. In `UsdImport.cpp` they all go through `addMesh`. It gets a new first line,
and the file an include:

```cpp
// UsdImport.cpp, the first line of addMesh (Chapter 15). `data` is its MeshData parameter.
pf::scene::generateTangents(data);
```

In `Scene/MeshGenerators.cpp`, `makeCube`, `makeUvSphere` and `makePlane` end with it, just
before `return mesh;`:

```cpp
// In Scene/MeshGenerators.cpp: the last line of makeCube, makeUvSphere, and makePlane,
// before `return mesh;` (Chapter 15). Includes "PillowFort/Scene/Tangents.h".
generateTangents(mesh);
```

**Acceptance:** Checkpoint 9.

**Transfer:** `addMesh` may turn the corners of every triangle round, when the file says
that its triangles run clockwise (Chapter 14, section 12). Is it wrong to compute the
tangents before that?

<details>
<summary>Hint 1: the part along the normal</summary>

`glm::dot(n, t)` is how far `t` goes along `n`. Take that much of `n` away from it.

</details>

<details>
<summary>Hint 2: do not make T and B 1 long too early</summary>

Add them as they come out. Make T 1 long only at the end, for each vertex.

</details>

<details>
<summary>Hint 3: some direction at a right angle</summary>

The cross product of the normal with any axis, unless the axis points the same way as the
normal. If `n.x` is large, take the y axis, otherwise x.

</details>

<details>
<summary>Worked solution: <code>generateTangents</code></summary>

```cpp
// Source/PillowFort/Scene/Tangents.cpp, inside namespace pf::scene. Includes Tangents.h,
// <glm/glm.hpp>, <cmath>, and <vector>.
void generateTangents(MeshData& mesh)
{
    std::vector<glm::vec3> tangents(mesh.vertices.size(), glm::vec3(0.0f));
    std::vector<glm::vec3> bitangents(mesh.vertices.size(), glm::vec3(0.0f));

    for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3)
    {
        const uint32_t corner[3] = { mesh.indices[i], mesh.indices[i + 1], mesh.indices[i + 2] };
        const Vertex& v0 = mesh.vertices[corner[0]];
        const Vertex& v1 = mesh.vertices[corner[1]];
        const Vertex& v2 = mesh.vertices[corner[2]];

        const glm::vec3 e1 = v1.position - v0.position;
        const glm::vec3 e2 = v2.position - v0.position;
        // v is negated: the engine's v grows DOWN the image, and normal maps' green points UP it.
        const float du1 = v1.uv.x - v0.uv.x, dv1 = -(v1.uv.y - v0.uv.y);
        const float du2 = v2.uv.x - v0.uv.x, dv2 = -(v2.uv.y - v0.uv.y);

        const float determinant = du1 * dv2 - du2 * dv1;
        if (std::abs(determinant) < 1e-12f) { continue; }   // no usable texture mapping on this triangle

        const float r = 1.0f / determinant;
        const glm::vec3 t = r * (dv2 * e1 - dv1 * e2);
        const glm::vec3 b = r * (du1 * e2 - du2 * e1);
        for (uint32_t index : corner)
        {
            tangents[index]   += t;
            bitangents[index] += b;
        }
    }

    for (size_t i = 0; i < mesh.vertices.size(); ++i)
    {
        Vertex& vertex = mesh.vertices[i];
        const glm::vec3 n = vertex.normal;

        // Gram-Schmidt: remove the part along the normal.
        glm::vec3 t = tangents[i] - n * glm::dot(n, tangents[i]);
        if (glm::dot(t, t) < 1e-12f)
        {
            // Nothing usable accumulated: any direction perpendicular to the normal will do,
            // and keeps the shader from normalizing a zero vector.
            const glm::vec3 axis = std::abs(n.x) < 0.9f ? glm::vec3(1, 0, 0) : glm::vec3(0, 1, 0);
            t = glm::cross(axis, n);
        }
        t = glm::normalize(t);

        const float handedness = glm::dot(glm::cross(n, t), bitangents[i]) < 0.0f ? -1.0f : 1.0f;
        vertex.tangent = glm::vec4(t, handedness);
    }
}
```

**The transfer.** No. When two corners change places, e1 and e2 do, and so do the
differences in the picture. In the formula the top and the number below the line both change
their sign. T and B stay what they are.

</details>

### Checkpoint 9: the frame in numbers

Run `GenerateProjects.bat`, for the new file. For this check, print the first tangent of
each mesh, in `addMesh` right after the new line:

```cpp
    const glm::vec4 t = data.vertices.front().tangent;   // checkpoint 9 only
    Log::info(std::format("{}: tangent ({:.2f}, {:.2f}, {:.2f}), sign {:+.0f}", prim.element_name(), t.x, t.y, t.z, t.w).c_str());
```

Open `MaterialTest.usda`. **Predict** the line of `BumpsPanel`: it stands upright and looks
towards +Z, and its picture is upright, too. Then the one of the floor.

<details>
<summary>Check your prediction</summary>

(1, 0, 0) and +1, for all five. The panel's right is the world's right, and `cross(N, T)` =
(0, 0, 1) × (1, 0, 0) = (0, 1, 0), which is up. On the floor the picture's up points away
from you, to −Z, and (0, 1, 0) × (1, 0, 0) is just that.

Were the picture mirrored, T would be (−1, 0, 0). Then `cross(N, T)` points down, and the
sign is −1.

</details>

Take the two lines out again.

<details>
<summary>Tangents from files, and normal maps that were baked</summary>

USD has no standard place for tangents, and Blender does not write any. So you compute them.

If a normal map was **baked**, which means computed from a finer model by a tool, it fits
the tangents of that tool. With others you see faint seams. The common standard is
**MikkTSpace**. Blender uses it, and TinyUSDZ has its source in `src/external/mikktspace`.
On ordinary meshes the function above gives nearly the same; near the poles of a ball the
two differ by 2°. If a baked model shows seams one day, put MikkTSpace behind
`generateTangents`.

</details>

---

## 11. The mesh shaders, rewritten

### The tangent's way to the pixel

The tangent is in every vertex, but no pipeline fetches it. In `GpuMesh.cpp`,
`meshVertexAttributes()` gets a fourth entry. The size of a vertex stays as it is:

```cpp
// GpuMesh.cpp, appended to the attribute array meshVertexAttributes() returns (Chapter 15).
{ .location = 3, .binding = 0, .format = VK_FORMAT_R32G32B32A32_SFLOAT,
  .offset = offsetof(pf::scene::Vertex, tangent) },
```

(Why only now? The validation layer complains about an attribute that no shader reads. So
both come in one step.)

<a id="ch15-bumps"></a>

### Attempt CH15-bumps: from the picture's directions to the world's

**The vertex shader** takes the tangent at location 3 and hands on a `vec4 worldTangent`, at
location 3, too.

- Which matrix turns a tangent: `draw.model`, or `draw.normalMatrix`? It lies *in* the surface.
- A matrix that mirrors turns the frame inside out. Its determinant is negative (Chapter 12,
  section 5). What has to happen to `w`?

**The fragment shader** replaces the normal by the one from the picture:

- Between two vertices both N and T get a little shorter, and are no longer at a right
  angle. Repair that, as in `generateTangents`.
- B is `cross(N, T)` times the sign.
- The picture's direction comes out of `remap(texture(normalTexture, uv),
  material.normalMap)`. It is (x, y, z) in the frame (T, B, N). Which direction is that in
  the world?
- On the back of a surface the result is turned round, as Chapter 11 did with the normal.
- And a fourth view, "No normal maps", leaves the picture out, so that you can compare.

**Acceptance:** Checkpoint 10.

**Transfer:** a normal map from another program shows all its bumps lit from below, while
the sun is above. Your code is right. What is different in this picture, and how could you
use it without changing a line?

<details>
<summary>Hint 1: which matrix</summary>

The normal matrix exists because a normal does *not* lie in the surface (Chapter 11, section
13). An edge of the mesh does.

</details>

<details>
<summary>Hint 2: coordinates in a frame</summary>

It is `T * x + B * y + N * z`, made 1 long.

</details>

<details>
<summary>Hint 3: the fourth view</summary>

`ShadingMode` gets `LitWithoutNormalMaps = 3`, `SHADING_MODE_COUNT` becomes 4, and the
shader a constant with the value 3. The loop in `CreatePipelines` does the rest.

</details>

<details>
<summary>Worked solution: the bumps</summary>

```glsl
// Shaders/Scene/Mesh.vert.glsl - Chapter 15's three additions to Chapter 11's shader.

// 1. After the inUv input:
layout(location = 3) in vec4 inTangent;       // Chapter 15: meshVertexAttributes() location 3

// 2. After the uv output:
layout(location = 3) out vec4 worldTangent;   // xyz tangent, w bitangent sign

// 3. In main(), before gl_Position. A tangent lies in the surface: it transforms with the model
//    matrix, not the normal matrix. A mirroring transform reverses the frame's handedness, so the
//    sign flips too.
    mat3  linear = mat3(draw.model);
    float mirror = determinant(linear) < 0.0 ? -1.0 : 1.0;
    worldTangent = vec4(linear * inTangent.xyz, inTangent.w * mirror);
```

In `SceneRenderer.h`:

```cpp
    LitWithoutNormalMaps = 3,   // section 11: the comparison for the exit check
};
inline constexpr uint32_t SHADING_MODE_COUNT = 4;   // 3 in Part 1
```

In `Mesh.frag.glsl`, after the input `uv` and after `SHADING_MIP_LEVEL`:

```glsl
layout(location = 3) in vec4 worldTangent;
```

```glsl
const uint SHADING_LIT_WITHOUT_NORMAL_MAPS = 3u;
```

and in `main()`, in place of the line that makes `N` and of the one that turns it round:

```glsl
    // The tangent frame, made orthonormal again after interpolation.
    vec3 N = normalize(worldNormal);
    vec3 T = normalize(worldTangent.xyz - N * dot(N, worldTangent.xyz));
    vec3 B = cross(N, T) * worldTangent.w;
    vec3 tangentNormal = remap(texture(normalTexture, uv), material.normalMap).xyz;
    if (shadingMode != SHADING_LIT_WITHOUT_NORMAL_MAPS)
    {
        N = normalize(T * tangentNormal.x + B * tangentNormal.y + N * tangentNormal.z);
    }
    if (!gl_FrontFacing) { N = -N; }   // double-sided meshes light their back (Chapter 11)
```

The viewer's button, after "Mip level":

```cpp
// Demos/UsdViewer/UsdViewerDemo.cpp, DrawPanel: after section 5's "Mip level" radio button
// (Chapter 15).
ImGui::SameLine();
ImGui::RadioButton("No normal maps", &shading, 3);
```

**The transfer.** Its green points down. That is the convention of DirectX. In the file,
give green a `scale` of −2 and a `bias` of 1.

</details>

### Checkpoint 10: bumps

Build, and open `MaterialTest.usda`. `BumpsPanel` has sixteen round bumps, each bright on
the side of the sun. Move the sun, and the bright side moves with it. Under "No normal maps"
the wall is flat. Go close and look along it: it *is* flat. Only its light is not.

If the bumps are lit from below, the sign in section 10's trap is wrong.

### Holes: the leaf

`LeafPanel` is a rectangle with a picture of a leaf, and around the leaf the picture says
"not there": its fourth channel, the opacity, is 0. The material has a threshold of 0.5.
What is below it is to be thrown away. GLSL has a word for that, `discard`: the shader
writes nothing, no color and no depth.

The opacity gets a function in `MaterialSet.glsl`, after `remapScalar`. Chapter 17's shadows
need the same one, because the shadow must have the shape of the leaf:

```glsl
// MaterialSet.glsl (Chapter 15, section 11), after remapScalar: opacity, as the cutout test and
// Chapter 17's shadow casters read it.
float materialOpacity(vec2 uv)
{
    return material.opacity * remapScalar(texture(opacityTexture, uv), material.opacityMap);
}
```

Try the shortest way first. At the top of `main()` in `Mesh.frag.glsl`:

```glsl
    float opacity = materialOpacity(uv);
    if (opacity < material.opacityThreshold) { discard; }   // for now
```

Build, and look at the leaf. It is cut out, on both sides. **Now look at the log.**

<details>
<summary>What it says, and what to do</summary>

`VUID-VkShaderModuleCreateInfo-pCode-08740`: the shader uses something that was not enabled.
`discard` does not simply stop. Section 5's quads need all four of their pixels to know how
fast the coordinates change. So `glslc` makes a **demote** of it for Vulkan 1.3: the pixel
goes on as a helper, without writing anything. (For an older target it would end there, and
derivatives after it would be worth nothing.) That is a feature of the device,
`shaderDemoteToHelperInvocation`. Every device with Vulkan 1.3 has it, so nobody has to ask,
but you have to enable it. In `VulkanInstance.cpp`:

```cpp
// Chapter 02 section 6, CreateDevice - enable13 gains discard's feature (Chapter 15):
VkPhysicalDeviceVulkan13Features enable13{
    .sType                          = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
    .shaderDemoteToHelperInvocation = VK_TRUE,   // GLSL discard (section 11)
    .synchronization2               = VK_TRUE,
    .dynamicRendering               = VK_TRUE,
};
```

(The fields of a struct have to be in its own order. So it comes first.)

A picture that looks right, and an error in the log: on another graphics card, or with the
next driver, it need not look right.

</details>

### Two kinds of pipelines

It works, and it costs something, for every mesh in the scene. **Work it out:** a wall hides
half of the scene. The graphics card would like to compare the depth *before* it runs your
shader, and skip what is behind the wall. It would like to write the new depth right away,
as well. What has changed for it, now that there is a `discard` in the shader?

<details>
<summary>Check your answer</summary>

It does not know any more whether a pixel will be there at all. So it may not write the
depth before the shader has run, and what comes next may have to wait for that. (What lies
behind something already drawn it may still skip.) Most materials never throw anything away,
and pay all the same.

</details>

So there are two pipelines for each view: one for ordinary materials, without that line, and
one for those that are cut out. The line is behind a second specialization constant,
`constant_id = 1`, and the compiler takes it out where it is false:

```glsl
layout(constant_id = 1) const bool alphaCutout = false; // the material's pipeline (section 11)
```

**Write it.** `m_meshPipelines` gets a second dimension:

```cpp
    // Section 11: Chapter 11's m_meshPipelines gains a dimension, [ShadingMode][cutout].
    std::array<std::array<VkPipeline, 2>, SHADING_MODE_COUNT> m_meshPipelines{};
```

- `CreatePipelines` makes one pipeline for each pair of values. A `bool` in GLSL is a
  `VkBool32` here, with 4 bytes.
- `DestroyPipelines` gets a second loop.
- `RecordDraws` picks the pipeline when the material changes. `GpuMaterial::cutout` says
  which, since section 7. The pipeline is bound only when it is another one than before.

<details>
<summary>The pipelines</summary>

In place of the loop in `CreatePipelines`:

```cpp
    // In CreatePipelines (Chapter 15), replacing Chapter 11's loop: the two constants the mesh
    // fragment shader declares, and a pipeline for every pair of values.
    struct MeshSpecialization
    {
        uint32_t shadingMode = 0;          // constant_id 0
        VkBool32 alphaCutout = VK_FALSE;   // constant_id 1 - a GLSL bool is a 4-byte VkBool32
    };
    const VkSpecializationMapEntry meshEntries[] = {
        { .constantID = 0, .offset = offsetof(MeshSpecialization, shadingMode), .size = sizeof(uint32_t) },
        { .constantID = 1, .offset = offsetof(MeshSpecialization, alphaCutout), .size = sizeof(VkBool32) },
    };

    for (uint32_t mode = 0; mode < SHADING_MODE_COUNT; ++mode)
    {
        for (uint32_t cutout = 0; cutout < 2; ++cutout)
        {
            const MeshSpecialization values{ .shadingMode = mode, .alphaCutout = cutout ? VK_TRUE : VK_FALSE };
            const VkSpecializationInfo specialization{
                .mapEntryCount = 2,
                .pMapEntries   = meshEntries,
                .dataSize      = sizeof(values),
                .pData         = &values,
            };
            // Chapter 11's description, unchanged: only the specialization differs per pipeline.
            const GraphicsPipelineDesc desc{
                .vertexShader           = "Scene/Mesh.vert.spv",
                .fragmentShader         = "Scene/Mesh.frag.spv",
                .vertexBindings         = meshVertexBindings(),
                .vertexAttributes       = meshVertexAttributes(),
                .colorFormats           = { &m_formats.color, 1 },
                .depthFormat            = m_formats.depth,
                .depthTest              = true,
                .depthWrite             = true,
                .depthCompare           = VK_COMPARE_OP_LESS,
                .cullMode               = VK_CULL_MODE_BACK_BIT,          // overridden per draw (dynamic)
                .frontFace              = VK_FRONT_FACE_COUNTER_CLOCKWISE, // overridden per frame (dynamic)
                .dynamicStates          = dynamicStates,
                .fragmentSpecialization = &specialization,
                .layout                 = m_meshLayout,
            };
            m_meshPipelines[mode][cutout] = createGraphicsPipeline(m_context.device, m_pipelineCache, desc);
            if (m_meshPipelines[mode][cutout] == VK_NULL_HANDLE)
            {
                return InitializationResult::failure("Creating a mesh pipeline failed.");
            }
        }
    }
```

In place of the loop in `DestroyPipelines`:

```cpp
// DestroyPipelines (Chapter 15): m_meshPipelines is two-dimensional now.
    for (std::array<VkPipeline, 2>& pipelines : m_meshPipelines)
    {
        for (VkPipeline& pipeline : pipelines)
        {
            vkDestroyPipeline(m_context.device, pipeline, nullptr);
            pipeline = VK_NULL_HANDLE;
        }
    }
```

In `RecordDraws` the line that binds the pipeline goes, because at that place no material is
known yet. Beside `boundMaterial`:

```cpp
    VkPipeline boundPipeline = VK_NULL_HANDLE;   // RecordDraws (Chapter 15, section 11), beside boundMaterial
```

and section 5's branch for a new material becomes

```cpp
        // RecordDraws: section 5's material branch, grown. Per material change: its pipeline, opaque
        // or cutout, and its set 1.
        if (item.material != boundMaterial)
        {
            const GpuMaterial& material = m_gpuMaterials[item.material];
            const VkPipeline   pipeline = m_meshPipelines[static_cast<uint32_t>(m_shading)][material.cutout ? 1 : 0];
            if (pipeline != boundPipeline)
            {
                vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
                boundPipeline = pipeline;
            }
            vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_meshLayout,
                                    1, 1, &material.set, 0, nullptr);   // firstSet = 1
            boundMaterial = item.material;
        }
```

</details>

Set 0 is bound before any pipeline now. That is allowed. A set is bound for a pipeline
*layout*, and all these pipelines share one.

<details>
<summary><code>Mesh.frag.glsl</code>: <code>main()</code>, whole</summary>

```glsl
// Mesh.frag.glsl, main() (Chapter 15, Part 2): UsdPreviewSurface materials, still lit by Chapter 11's sun.
void main()
{
    // Cut out first: nothing below matters for a discarded pixel.
    float opacity = materialOpacity(uv);
    if (alphaCutout && opacity < material.opacityThreshold) { discard; }

    // Every input: constant * remap(texel) (section 6).
    SurfaceSample s;
    s.baseColor = material.baseColor.rgb * remap(texture(baseColorTexture, uv), material.baseColorMap).rgb;
    s.metallic  = material.metallic  * remapScalar(texture(metallicTexture,  uv), material.metallicMap);
    s.roughness = material.roughness * remapScalar(texture(roughnessTexture, uv), material.roughnessMap);
    s.ior       = material.ior;
    s.brdf      = frame.brdf;   // section 9's choice, the same for every pixel
    float occlusion = material.occlusion * remapScalar(texture(occlusionTexture, uv), material.occlusionMap);
    vec3  emissive  = material.emissiveColor.rgb * remap(texture(emissiveTexture, uv), material.emissiveMap).rgb;

    // The tangent frame, made orthonormal again after interpolation.
    vec3 N = normalize(worldNormal);
    vec3 T = normalize(worldTangent.xyz - N * dot(N, worldTangent.xyz));
    vec3 B = cross(N, T) * worldTangent.w;
    vec3 tangentNormal = remap(texture(normalTexture, uv), material.normalMap).xyz;
    if (shadingMode != SHADING_LIT_WITHOUT_NORMAL_MAPS)
    {
        N = normalize(T * tangentNormal.x + B * tangentNormal.y + N * tangentNormal.z);
    }
    if (!gl_FrontFacing) { N = -N; }   // double-sided meshes light their back (Chapter 11)

    // One sun, as in Chapter 11. sunColor is irradiance / pi (section 9).
    vec3 V = normalize(frame.cameraPosition.xyz - worldPosition);
    vec3 L = -frame.sunDirection.xyz;
    vec3 color = evaluatePreviewSurface(s, N, V, L, PI * frame.sunColor.rgb)
               + evaluateAmbient(s, frame.ambientColor.rgb, occlusion)
               + emissive;

    // The normals view: decoded here, so that after the composite's encode the screen shows n * 0.5 + 0.5.
    if (shadingMode == SHADING_NORMALS)   { color = srgbToLinear(N * 0.5 + 0.5); }
    if (shadingMode == SHADING_MIP_LEVEL) { color = mipLevelColor(textureQueryLod(baseColorTexture, uv).x); }

    // Half float holds 65504 at most; past it is infinity, and the composite would make NaN.
    outColor = vec4(min(color, vec3(64000.0)), 1.0);
}
```

</details>

### Checkpoint 11: the leaf

Build, and look at `MaterialTest.usda`. The leaf is cut out as before, the log has no error,
and the rest is as it was. The edge of the leaf has steps: a pixel is there, or it is not.
Chapter 18 smooths them.

---

## 12. Transparency, and why it is not here

Glass has an opacity below 1 and no threshold. This chapter draws it as if it were solid,
and says so in the log.

**Work it out:** two panes of glass stand one behind the other, and you blend each over what
is there already (`BlendMode::Alpha`, Chapter 6). You draw the near one first, and it writes
its depth as everything does. What do you see of the far one? And if it does not write its
depth, is everything all right then?

<details>
<summary>Check your answers</summary>

Nothing: it fails the depth test. So glass may not write depth, and it has to be drawn after
everything solid.

It is still not right. The far pane is then blended *over* the near one. So the panes have
to be sorted, from back to front, in every frame. And two panes that cut through each other
have no right order at all.

</details>

And glass still reflects at its surface, as Fresnel says, however clear it is. So it needs a
pass of its own, sorted, or a method that needs no order. The guide does not build one. With
**cutouts** you get leaves, fences and grilles without all that, because each of their
pixels is either there or not.

---

## 13. The test scenes

`MaterialTest.usda`, through its own camera:

![MaterialTest.usda through its own camera in Lit: a checkerboard floor that stays a fine, even checker to its far edge, without moiré; above, a strip of eight grey bands from black to white; below it, from left to right, a grey panel of sixteen round bumps lit from above, a green ellipse with the rest of its quad cut away, and the magenta panel of the missing texture.](images/15-material-test.png)

(This picture is from the finished engine. The panels throw shadows onto the floor there.
That is Chapter 17.)

**Your own scene from Blender** is the third test. Take anything with a *Principled BSDF*
and pictures; a free material from ambientCG or Poly Haven on a ball and a cube is enough.
Export it as in Chapter 14, section 15, and tick *Textures* as well. Blender puts the
pictures into a folder beside the file. Two things need care:

- **Leaves and fences.** Blender 4.2 and later write a threshold only if they find one among
  the nodes. Put a *Math* node, set to *Round*, between the picture's Alpha and the Alpha of
  the *Principled BSDF*. Without it the file has an opacity and no threshold, and the
  importer warns you.
- **Things that glow.** Their emission can be far above 1, and until Chapter 16 that is
  simply white.

---

## Exit check

Run the viewer with validation on, under the [hygiene every exit check
assumes](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] Everything from [checkpoint 6](15-Materials-And-Textures.md#materials-textures-checkpoint) and [checkpoint 8](#materials-brdf-checkpoint) is still true, except that
      `BumpsPanel` has bumps now, and that `LeafPanel` is a leaf.
- [ ] The bumps follow the sun, and are gone in "No normal maps".
- [ ] The leaf has nothing around it, from both sides.
- [ ] Your scene from Blender has the same pictures on the same surfaces as Blender's
      *Material Preview*. Its metals are dark where they reflect nothing, with colored
      highlights. (To compare the light as well, give Blender one sun and no world.)
- [ ] Change demos, resize the window, close the program: validation stays silent.

Next in this chapter: [Part 3 — Optional: heights out of a picture](MaterialsTheHeightsInAPicture.md)

Next without Part 3: [16 — Lights](16-Lights.md)

---

## Sources

Per-lesson sources and their limits: [Concept sources](ConceptSources.md#foundation-and-scene-renderer).

- Pixar, *UsdPreviewSurface Specification*: the inputs of section 1,
  `UsdUVTexture`, the `auto` color-space rule, and roughness squared before use.
- J. F. Blinn, "Models of Light Reflection for Computer Synthesized Pictures",
  SIGGRAPH 1977: the half-vector highlight of section 9 (b).
- T. S. Trowbridge and K. P. Reitz, "Average Irregularity Representation of a
  Rough Surface for Ray Reflection", JOSA 1975; B. Walter, S. Marschner, H. Li,
  and K. Torrance, "Microfacet Models for Refraction through Rough Surfaces",
  EGSR 2007, which named it GGX: section 9 (c)'s D.
- B. Smith, "Geometrical Shadowing of a Random Rough Surface", IEEE
  Transactions on Antennas and Propagation, 1967: section 9 (c)'s G.
- C. Schlick, "An Inexpensive BRDF Model for Physically-based Rendering",
  Eurographics 1994: the Fresnel approximation, and the approximation of G
  used here.
- B. Karis, "Real Shading in Unreal Engine 4", SIGGRAPH 2013 course notes: the
  metallic workflow and the microfacet model as real-time renderers ship them.
- M. Mikkelsen, "Simulation of Wrinkled Surfaces Revisited", 2008: MikkTSpace
  (section 10).

## Appendix A — `MaterialTest.usda`

The scene is `Assets/Scenes/MaterialTest.usda`, written by hand. Every material has the
shape of section 2's `Checker`. They differ in what is connected:

| Material | What is connected or set | Its picture | What it tests |
| --- | --- | --- | --- |
| `Checker` | color | `Checker.png`, `sRGB`, `repeat` | mip levels (section 5) |
| `GreyBands` | a black metal, with emission from the picture | `GreyBands.png`, `auto`, `clamp` | colors, exact to the byte (section 8) |
| `Bumps` | grey, roughness 0.4, normal | `Bumps.png`, `raw`, `repeat`, `scale` (2, 2, 2, 1), `bias` (−1, −1, −1, 0) | tangents (sections 10, 11) |
| `Leaf` | color from `rgb`, opacity from `a`, threshold 0.5 | `Leaf.png`, `sRGB`, `clamp` | cutouts (section 11) |
| `Missing` | color, `fallback` (1, 0, 1, 1) | `DoesNotExist.png` | a picture that is not there (section 4) |

The `Floor` is 40 m wide and has its picture 20 times in each direction. Three of the panels
stand just above it, and the grey bands hang higher. All of them look towards +Z.

## Appendix B — `make_test_assets.py`

`Assets/Scenes/make_test_assets.py` makes the pictures and `MaterialSweep.usda`, with plain
Python 3. They are in the repository already; you only need the script to change them.

| It writes | What it is |
| --- | --- |
| `Textures/GreyBands.png` | 256 × 32, eight bands with the bytes 0, 32, 64, 96, 128, 160, 188, 255 |
| `Textures/Checker.png` | 256 × 256, 8 × 8 squares of grey 200 and 60 |
| `Textures/Bumps.png` | 256 × 256, a normal map with 4 × 4 round bumps |
| `Textures/Leaf.png` | 256 × 256, green, opacity 255 inside of an ellipse and 0 outside |
| `MaterialSweep.usda` | ten balls: roughness 0, 0.25, 0.5, 0.75 and 1, in plastic and in gold |

This is how it makes a normal map. Green is up, as in Blender and OpenGL:

```python
# A normal map: a 4 x 4 grid of round bumps. OpenGL convention, like Blender's:
# +X right, +Y UP the image, +Z out of the surface; stored as n * 0.5 + 0.5.
def bumps(x, y):
    u = (x % 64 - 31.5) / 28.0
    v = -(y % 64 - 31.5) / 28.0                      # image rows run down; +Y is up
    r2 = u * u + v * v
    nx, ny, nz = (u, v, math.sqrt(1.0 - r2)) if r2 < 1.0 else (0.0, 0.0, 1.0)
    return (round((nx * 0.5 + 0.5) * 255), round((ny * 0.5 + 0.5) * 255),
            round((nz * 0.5 + 0.5) * 255), 255)
```
