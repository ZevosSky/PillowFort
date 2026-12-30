# 22 — Deferred Shading

**Chapter 22's pages:** **1. Part 1 — Deferred shading, every light at every pixel** · [2.
Part 2 — Tiles, and what each path costs](DeferredShadingTiles.md).

**Goal:** a field with 256 lamps, drawn in a fraction of the time. The work is cut in two. The
first half writes down *what* is seen in each pixel: its color, its normal, how rough it is. The
second half, a compute shader, reads that and adds the light. You switch between this way and the
old one while you look. **Part 1** (sections 1–7, this page) builds both halves, and brings one
buffer after the other onto the screen. **Part 2** (sections 8–11, the next page) lets every small
square of the screen ask only the lamps near it. That is where it gets fast.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, in section 1 | Three lines, for a moment | How many of 256 lamps a pixel needs |
| 2, end of section 3 | A direction in two numbers | The same picture, and then one with a fault |
| 3, in section 4 | A pass that stops before the loop over the lights | What is left without lamps |
| 4, end of section 4 | Three more images for it to draw into | Nothing new, and no word from validation |
| 5, end of section 5 | A function that finds a pixel's place in the world | How far off it is |
| 6, in section 6 | A compute pass that reads what the first one wrote | The first of the buffers |
| 7, in section 6 | The other buffers, and buttons for them | One buffer at a time |
| 8, end of section 6 | The loop over the lights | The lamps are back |
| 9, in section 7 | Nothing | Both pictures, compared |
| [10, end of section 7](#deferred-switch-checkpoint) | Four small pictures over the large one | All buffers at once |

Checkpoints 11 to 14 are on the next page.

**ROADMAP:** step 21+. There is no new demo. `SceneRenderer` gets a second way to draw a scene,
and the USD viewer the switch for it.

**Module:** `DeferredShading` in `Source/PillowFort/VulkanGraphics/` (`pf::vulkan_graphics`) owns
the new images and the compute pass. `SceneRenderer` owns one of them, as it owns `ShadowMaps`, and
draws into it. The new shaders are in `Shaders/Scene/`, and a few in `Shaders/Include/` and
`Shaders/UsdViewer/`.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter)
lists what is taught here: a cost as a product (section 1), a direction in two numbers (section
3), and the way from a pixel back into the world (section 5); on the next page planes through the
eye, and floats that sort like whole numbers (section 8).

**Prerequisites:** Chapter 21, built and running. From earlier chapters:

- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer):
  the three questions behind a barrier.
- Chapter 8, sections [3](08-Resources-And-Descriptors.md#3-images-and-the-offscreen-hdr-target)
  and [4](08-Resources-And-Descriptors.md#4-getting-the-offscreen-image-to-the-screen): the scene's
  image, how it is made, and who reads it at the end.
- Chapter 10: the projection and its division by w
  ([section 2](10-Cameras-And-Depth.md#2-the-projection-built-by-hand)), and the depth buffer
  ([section 9](10-Cameras-And-Depth.md#9-the-depth-buffer)).
- [Chapter 14, section 10](14-Importing-USD-Scenes.md#10-switching-files-while-it-runs): how the
  viewer changes its file.
- Chapter 15: `SurfaceSample` and the three models
  ([section 9](MaterialsShadingAndTangents.md#9-shading-three-brdfs-side-by-side)), the mesh
  shaders and their pipelines
  ([section 11](MaterialsShadingAndTangents.md#11-the-mesh-shaders-rewritten)).
- Chapter 16, sections [4](16-Lights.md#4-the-light-buffer) and
  [5](16-Lights.md#5-forward-shading-one-loop-over-the-lights): the light buffer, the loop, and a
  lamp's range.
- Chapter 17: the shadow map's two barriers
  ([section 5](17-Shadows.md#5-recording-the-shadow-pass-and-its-two-barriers)), and `sunShadow`
  ([section 7](17-Shadows.md#7-how-shadows-reach-the-shading)).
- [Chapter 19, section 6](19-Instancing-And-Indirect.md#6-indirect-draws): `RecordBatches`.
- Chapter 20: compute pipelines, workgroups, storage images and `createDescriptorSets`
  ([sections 2](20-Compute-Fundamentals.md#2-the-compute-pipeline) to
  [4](20-Compute-Fundamentals.md#4-storage-images)), and what the validation layer can see
  ([section 5](20-Compute-Fundamentals.md#5-barriers-between-dispatches)).

For the next page also:

- [Chapter 12, section 10](12-Scene-Graph.md#10-culling-on-the-cpu): planes out of the rows of a
  matrix.
- Chapter 18: how the number of samples changes
  ([section 7](18-Anti-Aliasing.md#7-changing-the-sample-count-while-running)), and what several
  samples cannot do ([section 9](18-Anti-Aliasing.md#9-what-msaa-cannot-fix)).
- Chapter 20: shared memory and `barrier()`
  ([section 6](20-Compute-Fundamentals.md#6-shared-memory-and-barrier)), and atomics
  ([section 8](20-Compute-Fundamentals.md#8-counting-storage-buffers-atomics-and-subgroups)).
- Chapter 21: a square for each particle, drawn over the finished scene
  ([section 5](21-GPU-Particles.md#5-drawing-the-particles)), and timestamps
  ([section 8](21-GPU-Particles.md#8-gpu-timing-with-timestamps)).

Sections 3, 4, 6, 7 and 10 add files, so rerun `GenerateProjects.bat` there.

---

## What you are actually writing

![The frame forward and deferred, side by side: both start with the shadow pass and end with the second scope's blended things and the hand-back to the composite. Between them, forward's one scene pass runs the material and every light per fragment, while deferred's G-buffer pass writes the material and a compute lighting pass adds, per pixel, the lights near its tile.](images/forward-and-deferred-frames.svg)

On the left is the frame that you have, on the right the one that you build. Both begin with the
shadows, and both end with the hand-back. What is drawn after them cannot tell which of the two it
was.

> **Jump:** until now the color of a pixel was decided in one place and at one moment: in the
> fragment shader, when a triangle covered it. From here on two passes decide it, and they never
> see each other's variables. The first writes down *what is here*. The second has never seen a
> triangle. It reads, and decides *how it is lit*. What it knows about a surface is what the first
> has written down, and only as exactly as it was written. So when the two pictures differ, ask
> which number did not survive the way through the images.

---

<a id="deferred-every-light"></a>

# Part 1 — Deferred shading, every light at every pixel (sections 1–7)

## 1. Forward and deferred: where the time goes

Measure first. Build **Release**. (In VS Code that is "SandboxGame (Release)" in the list of "Run
and Debug".) Open the USD viewer, and in the window "Frame" choose `VK_PRESENT_MODE_IMMEDIATE_KHR`
as the present mode. (If your list does not have it, `VK_PRESENT_MODE_MAILBOX_KHR` will do.) The
program does not wait for the screen any more, and the first line of "Frame" is what a frame really
takes.

Open `LightTest.usda`, which has five lights, and write the number down. Then open
`ManyLights.usda`. That is a field at night, 80 m wide, with 64 pillars, 64 balls and 256 small
lamps. Write that number down, too.

(In a laptop with a GeForce RTX 4060, at 1280 × 720, the passes that draw the scene took 0.18 ms
for the first and 3.9 ms for the second. With a Radeon 890M it was 0.9 and 5.6.)

**Work it out:** which part of `Mesh.frag.glsl` grows with the number of lamps? And how often does
it run for one picture? It is a product of three numbers. One of them is neither the number of
pixels nor the number of lamps.

<details>
<summary>Check your answer</summary>

The loop over the lights. It runs once for each lamp, and that for each pixel that shows
something. But a pixel can be shaded more than once. The depth test throws away what lies *behind*
something that is there already. What was drawn first and is covered later has been shaded for
nothing. How often a pixel is shaded on average is called the **overdraw**, *o*.

$\displaystyle W_{\text{forward}} = P \cdot o \cdot L$

*P* is the number of pixels that show something, *L* the number of lamps. (Chapter 16 has called
this way of drawing **forward shading**.)

</details>

For the first view of this field, in a window of 1280 × 720, *P* is 539,000, *o* is 1.24 and *L* is
256. So the loop runs 171 million times for one picture. (The renderer sorts by material and
not by distance. Here it draws the ground first, and then the pillars from the far end to
the near one. That is nearly the worst order that there is.)

How many of these runs bring any light? Let the shader count. The light of a lamp ends at its
range, 10 m for these, and beyond that `irradiance` is exactly 0. Three lines in `Mesh.frag.glsl`,
for now. Before the loop:

```glsl
    uint reaching = 0u;   // for now: how many lamps reach this pixel
```

in it, after the line with `lightIrradiance`:

```glsl
        if (irradiance != vec3(0.0)) { ++reaching; }   // for now
```

and after the line with `cascadeDebugColor`:

```glsl
    color = srgbToLinear(vec3(float(reaching) / 32.0));   // for now: white would be 32
```

### Checkpoint 1: 256 are asked

Build, and open `ManyLights.usda`. In the window "USD viewer" untick "Light gizmos", or 256
rings lie over the picture. (Do that for this scene each time from now on.) Then press
"Reset" in the window "Tone mapping", so that nothing changes the numbers on their way to
the screen.

The ground is covered with discs that lie over each other. Each is what one lamp reaches. A byte on
the screen is 8 times the number of lamps:

- The ground near you has about 80 in a screenshot. So ten lamps reach it.
- The brightest place in the picture has 183. There it is 23.
- On average over all that can be seen, 14.5 lamps reach a pixel.

**Work it out:** how often would the loop have to run if each pixel were shaded once, and asked
only the lamps that reach it? Two factors are too large. Which of them wastes more here?

<details>
<summary>Check your answer</summary>

539,000 · 14.5 is 7.8 million, 22 times less than 171 million. Of that the overdraw is a factor of
1.24, and the lamps that are asked in vain are one of nearly 18.

</details>

Take the three lines out again.

### Cut the work in two

Both kinds of waste have the same cause. The loop runs at the moment when a triangle covers a
pixel. At that moment nobody knows whether something nearer will cover it later. And a single pixel
cannot find out which lamps are near without asking all of them.

So do not light at that moment. Do it later, when the picture is complete:

1. The **G-buffer pass** draws the scene as before, but its fragment shader stops where the loop
   would begin. It writes down what the loop would have read: color, normal, roughness. This goes
   into a few images as large as the window, the **G-buffer**. (The G is for geometry.)
2. The **lighting pass** runs once for each pixel. It reads these images, and runs the loop.

That is **deferred shading**. To *defer* something is to put it off until later.

$$
W_{\text{deferred}} = P \cdot L \qquad \text{(and } P \cdot o \text{ times the material)}
$$

The overdraw is gone from the expensive part. The other factor is Part 2's subject. The second pass
has the whole picture before it. So it can first find out which lamps reach a small square of it, a
**tile**, and ask only those:

$$
W_{\text{tiled}} = P \cdot \bar{L}_{\text{tile}}
$$

with the average number of lamps that such a square has to ask.

**Work it out: the price.** What the first pass writes down, the second has to read. Say these
notes take 12 bytes for each pixel. The depth takes 4 bytes more, and the scene's own image 8. The
first pass writes all of it. The second reads all of it, and writes the scene's image once more.
How many bytes is that for one pixel? And for a window of 2560 × 1440, 60 times a second?

<details>
<summary>Check your answer</summary>

24 written, 24 read, 8 written: 56 bytes. For 3.7 million pixels that is 206 MB for each picture,
and 12.4 GB in a second. The old way writes 12 bytes for a pixel. So it is not free, least of all
for a graphics card that shares its memory with the CPU. With a few lamps it does not pay.

(This is a count and not a measurement. Caches and compression make it less, and overdraw makes it
more.)

</details>

<details>
<summary>Could the old way have both, too?</summary>

Yes, and many engines do it. Draw the scene twice: the first time only its depth, and the second
time with the shader, but only what is really in front. Then each pixel is shaded once, and all the
triangles go through the graphics card twice. That is a **depth prepass**. With that depth the
lamps can be sorted into tiles *before* the shading, so that the fragment shader asks only those of
its tile. This is called **Forward+**. It keeps what forward shading does well: several samples in
a pixel, glass, and a shader of its own for every material. This guide does not build it.

</details>

---

## 2. What the light loop reads: the G-buffer

What does the first pass have to write down? All that the loop reads and that the second pass
cannot get in another way.

**Work it out:** go through the loop in `Mesh.frag.glsl`, and through what it calls:
`lightIrradiance`, `sunShadow` and `evaluatePreviewSurface`. Make a list of every value that does
not belong to the lamp. For each of them ask: is it the same for all pixels? Can it be computed
from something that is there anyway? If neither, it has to be written down.

<details>
<summary>Check your list</summary>

| The loop reads | The lighting pass gets it |
| --- | --- |
| `s.baseColor`, `s.metallic`, `s.roughness`, `s.ior` | from the G-buffer; only the material knows them |
| `s.brdf` | from `FrameData`; it is the same for all pixels |
| `N`, the normal with the bumps | from the G-buffer |
| `geometricNormal`, for the shadow's nudge | from the G-buffer |
| `worldPosition` | from the pixel and its depth; section 5 shows how |
| `viewDepth` and `V` | out of `worldPosition`, as before |

</details>

**Work it out:** `occlusion` and `emissive` come out of the material's pictures, too, and are not in
this list. Why do they need no place in the G-buffer?

<details>
<summary>Check your answer</summary>

Neither has anything to do with the lamps. `occlusion` darkens only the light from all around, and
`emissive` is light that the surface makes by itself. So the first pass can finish both, and write
the sum into the scene's image. The second pass adds the lamps to what it finds there.

This is **the light that needs no light list**. Chapter 24's light from the sky is of the same
kind, and goes the same way.

</details>

### As few bits as possible

Every byte is written and read for every pixel. So each value gets no more bits than the eye asks
for.

**Work it out:**

1. Two dark colors are 0.002 and 0.005. Which byte does each become in an image with 8 bits for a
   channel, if it is `UNORM`? And if it is `_SRGB`? (Encoded they are 0.026 and 0.061.)
2. The shader squares the roughness before it uses it (Chapter 15, section 9). Do you store it
   before that or after?
3. An `ior` lies between 1 and 3. (Glass has 1.5, and diamond 2.4.) How does it get into 8 bits? And
   what comes back for 1.5?

<details>
<summary>Check your answers</summary>

1. As `UNORM` both become 1, and two colors are one. As `_SRGB` they are 7 and 16. So the base
   color is stored like the pictures that it comes from, and for the same reason.
2. Before. The square moves the small values together: 0.05 and 0.06 would both become 1 of 255.
3. As (ior − 1) / 2. Then 1.5 is 64 of 255, and comes back as 1.502. What the surface reflects
   straight on changes from 0.0400 to 0.0403. Nobody sees that.

</details>

This is the whole design:

| Image | Format | What is in it |
| --- | --- | --- |
| 1 | `R8G8B8A8_SRGB` | the base color, and in alpha `metallic` (alpha stays linear in such a format) |
| 2 | `R16G16_SFLOAT` | the normal, in two numbers |
| 3 | `R8G8B8A8_UNORM` | roughness, (ior − 1) / 2, and the geometric normal in two numbers of 8 bits |

Each takes 4 bytes for a pixel, 12 together. The depth and the scene's image are there anyway. For
2560 × 1440 pixels that is 44 MB more than before. (Every device can draw into these three formats
and read them. `R16G16_UNORM` would have more even steps, but no device has to be able to draw into
it.)

The three numbers of a normal have become two, once with 16 bits and once with 8. Section 3 is about
both.

---

## 3. A normal in two numbers

A normal is always 1 long. So its three numbers depend on each other, and two should do.

**Work it out:** the shortest way is to store x and y, and to compute z as √(1 − x² − y²). What
goes wrong? Try (0.6, 0, 0.8) and (0.6, 0, −0.8).

<details>
<summary>Check your answer</summary>

Both have the same x and y. The root is never negative, so whatever points to −Z comes back
pointing to +Z. And where z is close to 0, a tiny error in x or y becomes a large one in z.

</details>

The **octahedral encoding** does better. It has three steps:

1. Divide the vector by |x| + |y| + |z|. That presses the ball of all directions into a body with
   eight flat faces, an **octahedron**.
2. Look at it from above, along z. Its upper half fills a diamond, all points with
   |x| + |y| ≤ 1. Their x and y are the two numbers.
3. The lower half would fall onto the same diamond. So its four faces are folded outwards, like the
   flaps of an envelope. Each of them fills one corner of the square from −1 to 1.

![The square from -1 to 1 that holds an octahedral normal: the diamond |x| + |y| <= 1 inside it is the upper half of the sphere, +z at its centre, and the four corner triangles are the lower half folded out, -z at the corners. The normal (0.6, 0, 0.8) lands at (0.4286, 0), and its mirror (0.6, 0, -0.8) folds out to (1, 0.5714).](images/octahedral-normal-square.svg)

For (0.6, 0, 0.8) the sum in step 1 is 1.4, and 0.6 / 1.4 = 0.4286. So it goes to (0.4286, 0). Its
mirror image (0.6, 0, −0.8) falls onto the same point, and is folded out to (1, 0.5714).

<a id="ch22-octahedral"></a>

### Attempt CH22-octahedral: a direction in two numbers

Write `Shaders/Include/Octahedral.glsl`, with an include guard, as the others have one:

```glsl
vec2 encodeOctahedral(vec3 n);   // a unit vector to a point in the square -1..1
vec3 decodeOctahedral(vec2 e);   // and back again, 1 long
```

- A point *p* of the lower half is folded to (1 − |p.y|, 1 − |p.x|), and each of the two gets the
  sign that *p* has there.
- `decodeOctahedral` goes the way back. How does it see, in two numbers, which half they came from?
- **A trap:** −z, that is (0, 0, −1), belongs in a corner. Where does it go if you take the signs
  with GLSL's `sign`, which is 0 for 0? You need a function of your own.

**Acceptance:** Checkpoint 2. On paper, both normals of the picture go there and come back.

**Transfer:** image 3 is `UNORM` and holds only numbers from 0 to 1. What has to happen to the two
numbers before they are written into it, and after they are read?

<details>
<summary>Hint 1: the third number</summary>

On the octahedron |x| + |y| + |z| is 1, so z is 1 − |x| − |y|. For a point in one of the outer
corners that comes out negative.

</details>

<details>
<summary>Hint 2: folding back</summary>

The fold is its own way back. The same formula takes a point from the corner to its place in the
diamond.

</details>

<details>
<summary>Hint 3: how long is it?</summary>

What you get lies on the octahedron, and not on the ball. `normalize` takes it there.

</details>

<details>
<summary>Worked solution: <code>Octahedral.glsl</code></summary>

```glsl
// Shaders/Include/Octahedral.glsl - Chapter 22. A unit vector in two numbers, and back. Included,
// never compiled on its own.
#ifndef PF_OCTAHEDRAL_GLSL
#define PF_OCTAHEDRAL_GLSL

// +1 or -1 per component, never 0: GLSL's sign(0.0) is 0, which would fold an edge onto the centre.
vec2 signNotZero(vec2 v)
{
    return vec2(v.x >= 0.0 ? 1.0 : -1.0, v.y >= 0.0 ? 1.0 : -1.0);
}

// The unit vector n as a point in the square -1..1: onto the octahedron |x| + |y| + |z| = 1, then
// seen from above, with the lower half folded out over the four corners (section 3).
vec2 encodeOctahedral(vec3 n)
{
    vec2 p = n.xy / (abs(n.x) + abs(n.y) + abs(n.z));
    return n.z >= 0.0 ? p : (1.0 - abs(p.yx)) * signNotZero(p);
}

// The inverse: unfold the corners back under the octahedron, then normalize.
vec3 decodeOctahedral(vec2 e)
{
    vec3 n = vec3(e, 1.0 - abs(e.x) - abs(e.y));
    if (n.z < 0.0) { n.xy = (1.0 - abs(n.yx)) * signNotZero(n.xy); }
    return normalize(n);
}

#endif
```

With `sign` both numbers of −z would become 0. That is the middle of the square, and the middle is
+z, the opposite direction. (All four corners mean −z, so it does not matter which one you get.)

**The transfer.** `e * 0.5 + 0.5` before, and `* 2.0 - 1.0` after.

</details>

### Checkpoint 2: there and back

No pass needs it yet. But you can try it in the old shader. Include the file in `Mesh.frag.glsl`,
after `Shadows.glsl`, and put this after the line that begins with `if (!gl_FrontFacing)`, for now:

```glsl
    N = decodeOctahedral(encodeOctahedral(N));   // for now: there and back
```

Run `GenerateProjects.bat`, build, and look at the balls of `MaterialSweep.usda`, "Lit" and
"Normals". **Nothing may have changed.** If one side of a ball has other colors, a fold is wrong.

Then put these lines in its place:

```glsl
    vec2 e = encodeOctahedral(N);                                 // for now
    e = round((e * 0.5 + 0.5) * 255.0) / 255.0 * 2.0 - 1.0;       // what 8 bits would keep of it
    N = decodeOctahedral(e);
```

Click the second ball from the left in the front row, press F, and turn the wheel until the ball
fills the window. **Predict** first: what will 8 bits do to its highlight?

<details>
<summary>What you see</summary>

It falls into patches, several pixels wide, like a wall of flat bricks. With 8 bits a normal turns
by about one degree from step to step, and this highlight is only a few degrees wide. With 16 bits a
step is less than a tenth of a degree.

</details>

So the normal gets 16 bits. The geometric normal only says which way the lookup of a shadow is
nudged (Chapter 17, section 9). There a degree does not matter, and 8 bits will do.

Take out what you have put in, the include as well.

---

## 4. The G-buffer pass

### First take the loop away

Begin with the shader alone, without a new image. It draws into the scene's image, as always, and
leaves out the lamps.

**Write it.** Copy `Shaders/Scene/Mesh.frag.glsl` to `Shaders/Scene/GBuffer.frag.glsl`. Its vertex
shader is still `Mesh.vert.glsl`, so it covers the same pixels.

- Its first two lines say what it is now:

  ```glsl
  // Shaders/Scene/GBuffer.frag.glsl - Chapter 22: Mesh.frag.glsl up to its light loop, with what the
  // loop would have read written down instead. Mesh.vert.glsl is its vertex shader.
  ```

- Take four things out: the include of `Shadows.glsl`, the constants `alphaToCoverage` and
  `SHADING_LIT`, and the comment above `main()`, which is about the old shader.
- This pass always has one sample in a pixel. (Section 9 says why.) So for a material with holes
  two lines are enough:

  ```glsl
      // Mesh.frag.glsl's main() up to its light loop, but for alpha-to-coverage: the G-buffer pass has one
      // sample per pixel (section 9), so a cutout always discards.
      float opacity = materialOpacity(uv);
      if (alphaCutout && opacity < material.opacityThreshold) { discard; }
  ```

- From there down to the line that begins with `if (!gl_FrontFacing)` everything stays: the
  material, and the normal.
- **What stays of the rest?** Section 2 has answered that. And Chapter 15's two views, "Normals"
  and "Mip level", are written here as well. Why can the second pass not draw "Mip level"?

<details>
<summary>The end of <code>main()</code>, for now</summary>

```glsl
    // The light that needs no light list. Chapter 15's two debug views are written here, too.
    vec3 color = evaluateAmbient(s, lightHeader.ambient.rgb, occlusion) + emissive;
    if (shadingMode == SHADING_NORMALS)   { color = srgbToLinear(N * 0.5 + 0.5); }
    if (shadingMode == SHADING_MIP_LEVEL) { color = mipLevelColor(textureQueryLod(baseColorTexture, uv).x); }
    outColor = vec4(min(color, vec3(64000.0)), 1.0);
}
```

The second pass has neither the texture nor its coordinates. And even with both it could not
tell the level. That comes from how fast the coordinates change from one pixel to the next
(Chapter 15, section 5), and only a fragment shader has neighbors to compare itself with.

</details>

### Pipelines, and a choice

`SceneRenderer` gets a second set of pipelines beside the old ones, and a demo may choose between
the two:

```cpp
// SceneRenderer.h, before the class.
// Chapter 22: how a demo that offers both draws its opaque scene. The renderer does not decide; it
// offers both, and the demo records one or the other.
enum class RenderPath : uint32_t { Forward = 0, Deferred = 1 };

// The end of the public part.
    // Chapter 22. Optional: a demo that offers the deferred path calls it in Setup, after Initialize.
    // At more than one sample it builds nothing and DeferredAvailable() stays false (section 9).
    InitializationResult EnableDeferred();
    bool                 DeferredAvailable() const { return m_gbufferPipelines[0][0] != VK_NULL_HANDLE; }   // for now

    // In Record, in place of beginScenePass, RecordDraws, and endScenePass: the first half.
    void RecordGBufferPass(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SceneTargets& targets,
                           const VkClearColorValue& clearColor);

// private: a function, and at the end of the members the pipelines, one for each pair as the mesh pipelines are.
    InitializationResult CreateGBufferPipelines();                       // Chapter 22 section 4

    std::array<std::array<VkPipeline, 2>, SHADING_MODE_COUNT> m_gbufferPipelines{};   // [ShadingMode][cutout]
```

**Write the three functions**, in `SceneRenderer.cpp`:

- `CreateGBufferPipelines` is the double loop of `CreatePipelines` (Chapter 15, section 11) once
  more, with four differences. The fragment shader is `Scene/GBuffer.frag.spv`. The third constant
  is gone. There is always one sample. And the result goes into `m_gbufferPipelines`. The layout is
  the same, `m_meshLayout`. `DestroyPipelines` gets a second loop, before that layout goes.
- `EnableDeferred` calls it. A demo that wants both ways calls `EnableDeferred`, and the others pay
  nothing. With more than one sample it makes nothing, and says so in the log.
- `RecordGBufferPass` is `RecordDraws` with the other pipelines, in a scope of its own. For now
  `beginScenePass` opens that scope.

<details>
<summary>The three functions</summary>

```cpp
InitializationResult SceneRenderer::CreateGBufferPipelines()
{
    // The mesh pipelines' description with another fragment shader.
    // Chapter 15's two specialization constants; no alpha-to-coverage, because there is one sample.
    struct GBufferSpecialization
    {
        uint32_t shadingMode = 0;          // constant_id 0
        VkBool32 alphaCutout = VK_FALSE;   // constant_id 1
    };
    const VkSpecializationMapEntry entries[] = {
        { .constantID = 0, .offset = offsetof(GBufferSpecialization, shadingMode), .size = sizeof(uint32_t) },
        { .constantID = 1, .offset = offsetof(GBufferSpecialization, alphaCutout), .size = sizeof(VkBool32) },
    };
    const VkDynamicState dynamicStates[] = { VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE };

    for (uint32_t mode = 0; mode < SHADING_MODE_COUNT; ++mode)
    {
        for (uint32_t cutout = 0; cutout < 2; ++cutout)
        {
            const GBufferSpecialization values{ .shadingMode = mode, .alphaCutout = cutout ? VK_TRUE : VK_FALSE };
            const VkSpecializationInfo specialization{
                .mapEntryCount = 2,
                .pMapEntries   = entries,
                .dataSize      = sizeof(values),
                .pData         = &values,
            };
            const GraphicsPipelineDesc desc{
                .vertexShader           = "Scene/Mesh.vert.spv",
                .fragmentShader         = "Scene/GBuffer.frag.spv",
                .vertexBindings         = meshVertexBindings(),
                .vertexAttributes       = meshVertexAttributes(),
                .colorFormats           = { &m_formats.color, 1 },   // for now
                .depthFormat            = m_formats.depth,
                .depthTest              = true,
                .depthWrite             = true,
                .depthCompare           = VK_COMPARE_OP_LESS,
                .cullMode               = VK_CULL_MODE_BACK_BIT,
                .frontFace              = VK_FRONT_FACE_COUNTER_CLOCKWISE,
                .dynamicStates          = dynamicStates,
                .fragmentSpecialization = &specialization,
                .layout                 = m_meshLayout,
                .samples                = VK_SAMPLE_COUNT_1_BIT,
            };
            m_gbufferPipelines[mode][cutout] = createGraphicsPipeline(m_context.device, m_pipelineCache, desc);
            if (m_gbufferPipelines[mode][cutout] == VK_NULL_HANDLE)
            {
                return InitializationResult::failure("Creating a G-buffer pipeline failed.");
            }
        }
    }
    return InitializationResult::success();
}
```

At the beginning of `DestroyPipelines`:

```cpp
for (std::array<VkPipeline, 2>& pipelines : m_gbufferPipelines)   // Chapter 22: none unless EnableDeferred ran
{
    for (VkPipeline& pipeline : pipelines)
    {
        vkDestroyPipeline(m_context.device, pipeline, nullptr);
        pipeline = VK_NULL_HANDLE;
    }
}
```

```cpp
InitializationResult SceneRenderer::EnableDeferred()
{
    // Section 9: the deferred path is single-sample. At more than one sample, offer only forward.
    if (m_formats.samples != VK_SAMPLE_COUNT_1_BIT)
    {
        Log::info("Deferred shading needs MSAA at 1x; this scene draws forward.");
        return InitializationResult::success();
    }
    return CreateGBufferPipelines();
}
```

```cpp
void SceneRenderer::RecordGBufferPass(VkCommandBuffer commandBuffer, uint32_t frameIndex,
                                      const SceneTargets& targets, const VkClearColorValue& clearColor)
{
    beginScenePass(commandBuffer, targets, &clearColor);   // for now

    // RecordDraws, with the G-buffer pipelines in place of the mesh pipelines.
    BindFrameSet(commandBuffer, m_meshLayout, frameIndex);
    const uint32_t shading = static_cast<uint32_t>(m_shading);
    RecordBatches(commandBuffer, frameIndex, DrawList::Scene, [&](VkCommandBuffer cb, const DrawRun& run) {
        const GpuMaterial& material = m_gpuMaterials[run.material];
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, m_gbufferPipelines[shading][material.cutout ? 1 : 0]);
        vkCmdSetFrontFace(cb, FrontFace(run));
        vkCmdSetCullMode(cb, run.doubleSided ? VK_CULL_MODE_NONE : VK_CULL_MODE_BACK_BIT);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, m_meshLayout, 1, 1, &material.set, 0, nullptr);
    });

    vkCmdEndRendering(commandBuffer);
}
```

</details>

**The viewer** keeps the choice with its other settings, so that it survives a `Teardown`. In
`UsdViewerDemo.h`, after `DrawPanel`, and at the end of the members:

```cpp
    void DrawRenderingPanel();   // Chapter 22
```

```cpp
    vulkan_graphics::RenderPath m_renderPath   = vulkan_graphics::RenderPath::Forward;
```

**Write the rest of it:**

- `Setup` calls `EnableDeferred`, right after the scene renderer is initialized.
- A window "Rendering", under "Instancing" and closed at first, with two buttons to choose from.
  The second one is grey as long as `DeferredAvailable()` says no. (`ImGui::BeginDisabled(true)`
  does that, up to the next `EndDisabled`.)
- `Record` draws the scene in one way or the other.

<details>
<summary>The switch in the viewer</summary>

In `Setup`:

```cpp
    // UsdViewerDemo::Setup (Chapter 22): right after SceneRenderer::Initialize succeeds.
    if (auto result = m_sceneRenderer.EnableDeferred(); !result) { return result; }
```

In `Record`, in place of the three lines with `beginScenePass`, `RecordDraws` and `endScenePass`.
The line with `handBackSceneTarget` stays below it:

```cpp
    // Chapter 22: the opaque scene, by one path or the other.
    const bool deferred = m_renderPath == vulkan_graphics::RenderPath::Deferred && m_sceneRenderer.DeferredAvailable();
    if (deferred)
    {
        m_sceneRenderer.RecordGBufferPass(commandBuffer, frame.frameIndex, frame.targets, clearColor);
    }
    else
    {
        vulkan_graphics::beginScenePass(commandBuffer, frame.targets, &clearColor);
        m_sceneRenderer.RecordDraws(commandBuffer, frame.frameIndex);
        vulkan_graphics::endScenePass(commandBuffer);
    }
```

The window, and its call in `Update`, after `drawInstancingPanel`:

```cpp
// Chapter 22: the path, and the G-buffer's views.
void UsdViewerDemo::DrawRenderingPanel()
{
    ImGui::SetNextWindowPos(debug_panels::uiPosition(360.0f, 225.0f), ImGuiCond_FirstUseEver);   // under "Instancing"
    debug_panels::stopNextWindowAtScreenBottom();
    ImGui::SetNextWindowCollapsed(true, ImGuiCond_FirstUseEver);              // a title bar until you open it
    if (ImGui::Begin("Rendering", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        // The choice is kept even while MSAA is on; it applies again at 1x (section 9).
        const bool available = m_sceneRenderer.DeferredAvailable();
        int path = static_cast<int>(m_renderPath);
        ImGui::RadioButton("Forward", &path, 0);
        ImGui::SameLine();
        ImGui::BeginDisabled(!available);
        ImGui::RadioButton("Deferred", &path, 1);
        ImGui::EndDisabled();
        m_renderPath = static_cast<vulkan_graphics::RenderPath>(path);
        if (!available)
        {
            ImGui::TextDisabled("Deferred shading needs MSAA at 1x: drawing forward.");
        }
    }
    ImGui::End();
}
```

```cpp
    DrawRenderingPanel();   // Chapter 22
```

</details>

### Checkpoint 3: without the lamps

Run `GenerateProjects.bat`, build, and open `MaterialTest.usda`. Open the window "Rendering"
with the small triangle at its left, and choose "Deferred". **Predict** first: what is left
of the checkerboard, of the bumps, and of the grey bands?

<details>
<summary>What you see</summary>

Everything is dim and flat. What is left is the light from all around, and it comes from every side
alike. So the checkerboard is still there. The bumps are gone, because a bump shows itself only
when the light comes from one side. The grey bands are as bright as before. They make their own
light.

</details>

"Normals" and "Mip level" look the same with both buttons.

Then open `ManyLights.usda` in Release, with the present mode of section 1. It is almost black. Look
at the first line of "Frame" with one button and with the other. **The difference is what the loop
costs.** More than that this chapter cannot win.

### Then give it something to write

Now come the three images, and a class that owns them.
`Source/PillowFort/VulkanGraphics/DeferredShading.h`, whole:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  The G-buffer, and the tiled lighting pass that reads it (Chapter 22)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/DeferredShading.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/SceneTargets.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include <vulkan/vulkan.h>
#include <vma/vk_mem_alloc.h>

#include <array>
#include <cstdint>
#include <span>

namespace pf::vulkan_graphics {

// The G-buffer's images, in attachment order after the scene target (section 2).
enum GBufferImage : uint32_t
{
    GBufferBaseColorMetallic, GBufferNormal, GBufferSurface,
    GBUFFER_IMAGE_COUNT,
};

// SceneRenderer owns one, as it owns ShadowMaps. Everything in it is single-sample (section 9).
class DeferredShading
{
public:
    DeferredShading() = default;
    DeferredShading(const DeferredShading&) = delete;
    DeferredShading& operator=(const DeferredShading&) = delete;

    // For now it keeps the handles and the formats. The images come in Resize. Section 6 grows it.
    InitializationResult Initialize(const VulkanContext& context, VkFormat sceneColorFormat);
    void Shutdown();                                     // device idle; safe after a partial Initialize
    bool IsReady() const { return m_context.device != VK_NULL_HANDLE; }   // for now

    // From the demo's Resize, after every Setup and swapchain recreation: the images at the window's size.
    InitializationResult Resize(const SceneTargets& targets);

    // What a G-buffer pipeline declares: the scene target's format, then the G-buffer's three (section 4).
    std::span<const VkFormat> PassColorFormats() const { return m_passColorFormats; }

    // Section 4: the barriers into the pass, then a rendering scope over the scene target, the
    // G-buffer, and the depth, with the viewport and scissor set. The caller draws, then ends it.
    void BeginGBufferPass(VkCommandBuffer commandBuffer, const SceneTargets& targets,
                          const VkClearColorValue& clearColor);

private:
    void DestroyImages();

    VulkanContext m_context;                           // copies of borrowed handles

    std::array<VkFormat, 1 + GBUFFER_IMAGE_COUNT>  m_passColorFormats{};
    std::array<VkImage, GBUFFER_IMAGE_COUNT>       m_images{};        // window-sized: Resize
    std::array<VmaAllocation, GBUFFER_IMAGE_COUNT> m_allocations{};
    std::array<VkImageView, GBUFFER_IMAGE_COUNT>   m_views{};
};

} // namespace pf::vulkan_graphics
```

`DeferredShading.cpp` includes it and `VulkanBarriers.h`. It begins with the formats of
section 2, and its first two functions are short for now:

```cpp
// File scope, above the namespace block. Section 2's G-buffer, in attachment order. All three are on
// Vulkan's list of formats every device must render to and sample.
static constexpr VkFormat GBUFFER_FORMATS[pf::vulkan_graphics::GBUFFER_IMAGE_COUNT] = {
    VK_FORMAT_R8G8B8A8_SRGB,    // base color, stored as its textures were; metallic in alpha (linear)
    VK_FORMAT_R16G16_SFLOAT,    // the shading normal, octahedral
    VK_FORMAT_R8G8B8A8_UNORM,   // roughness, (ior - 1) / 2, the geometric normal (octahedral, 0..1)
};
```

```cpp
InitializationResult DeferredShading::Initialize(const VulkanContext& context, VkFormat sceneColorFormat)
{
    m_context          = context;
    m_passColorFormats = { sceneColorFormat, GBUFFER_FORMATS[0], GBUFFER_FORMATS[1], GBUFFER_FORMATS[2] };
    return InitializationResult::success();
}

void DeferredShading::Shutdown()
{
    if (m_context.device == VK_NULL_HANDLE) { return; }   // never initialized

    DestroyImages();
    m_context = {};
}
```

**Write `Resize` and `DestroyImages`:** three images as large as the window, each with a view, made
as Chapter 8 makes the scene's image. **Work it out** first: which two uses does each of them need?
And why may `Resize` destroy the old ones without waiting for anyone?

<details>
<summary>Check your answers, and the code</summary>

They are drawn into, and then a shader reads them: `COLOR_ATTACHMENT` and `SAMPLED`. And nobody
uses the old ones any more, because Chapter 9 waits for the device before it calls `Resize`.

```cpp
InitializationResult DeferredShading::Resize(const SceneTargets& targets)
{
    // Chapter 09 calls Resize behind a vkDeviceWaitIdle, so nothing still uses the old images or sets.
    DestroyImages();

    const VmaAllocationCreateInfo allocationInfo{
        .flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,   // window-sized, rebuilt on resize: Chapter 08's choice
        .usage = VMA_MEMORY_USAGE_AUTO,
    };
    for (uint32_t i = 0; i < GBUFFER_IMAGE_COUNT; ++i)
    {
        // Drawn into by the G-buffer pass, then sampled by the lighting pass.
        const VkImageCreateInfo imageInfo{
            .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .imageType     = VK_IMAGE_TYPE_2D,
            .format        = GBUFFER_FORMATS[i],
            .extent        = { targets.extent.width, targets.extent.height, 1 },
            .mipLevels     = 1,
            .arrayLayers   = 1,
            .samples       = VK_SAMPLE_COUNT_1_BIT,
            .tiling        = VK_IMAGE_TILING_OPTIMAL,
            .usage         = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        };
        if (vmaCreateImage(m_context.allocator, &imageInfo, &allocationInfo,
                           &m_images[i], &m_allocations[i], nullptr) != VK_SUCCESS)
        {
            return InitializationResult::failure("vmaCreateImage failed for the G-buffer.");
        }
        const VkImageViewCreateInfo viewInfo{
            .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image            = m_images[i],
            .viewType         = VK_IMAGE_VIEW_TYPE_2D,
            .format           = GBUFFER_FORMATS[i],
            .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
        };
        VkImageView view = VK_NULL_HANDLE;
        if (vkCreateImageView(m_context.device, &viewInfo, nullptr, &view) != VK_SUCCESS)
        {
            return InitializationResult::failure("vkCreateImageView failed for the G-buffer.");
        }
        m_views[i] = view;
    }

    return InitializationResult::success();   // section 6 goes on here
}
```

```cpp
void DeferredShading::DestroyImages()
{
    for (uint32_t i = 0; i < GBUFFER_IMAGE_COUNT; ++i)
    {
        vkDestroyImageView(m_context.device, m_views[i], nullptr);   // null is a no-op
        if (m_context.allocator != VK_NULL_HANDLE)                    // VMA's destroy is not null-safe here
        {
            vmaDestroyImage(m_context.allocator, m_images[i], m_allocations[i]);
        }
        m_views[i]       = VK_NULL_HANDLE;
        m_images[i]      = VK_NULL_HANDLE;
        m_allocations[i] = VK_NULL_HANDLE;
    }
}
```

</details>

**Who calls it?** The renderer calls the demo's `Resize` after every `Setup` and after every
new swapchain. The viewer hands that on to `SceneRenderer`, and it hands it on to its
`DeferredShading`, if that is ready. (The member for it, `m_deferred`, comes at the end of
this section.) **Work it out:** at one place the viewer calls `Setup` by itself. What
becomes of the three images there? (Chapter 14 has asked you that already.)

<details>
<summary>Check your answer, and the code</summary>

In `SwitchToFile`. Its `Teardown` destroys the images, `Setup` cannot know how large they have to
be, and nobody calls `Resize`. The next picture would be drawn into nothing. So the viewer keeps
what the last `Resize` was given, and calls it again itself.

In `SceneRenderer.cpp`:

```cpp
InitializationResult SceneRenderer::Resize(const SceneTargets& targets)
{
    return DeferredAvailable() ? m_deferred.Resize(targets) : InitializationResult::success();
}
```

In `UsdViewerDemo.h`, after `m_extent`:

```cpp
    vulkan_graphics::SceneTargets m_targets;   // Chapter 22: the last Resize's, for SwitchToFile
```

In `UsdViewerDemo.cpp`:

```cpp
InitializationResult UsdViewerDemo::Resize(const vulkan_graphics::SceneTargets& targets)
{
    m_extent  = targets.extent;   // Update builds the culling frustum before Record sees the targets
    m_targets = targets;          // Chapter 22: SwitchToFile resizes too
    return m_sceneRenderer.Resize(targets);   // Chapter 22: the G-buffer follows the window
}
```

and the end of `SwitchToFile`, in place of its `if` with `Setup`:

```cpp
    // Chapter 22: Setup, then Resize, the order Chapter 09's switchDemo uses: the G-buffer is window-sized.
    InitializationResult result = Setup(m_context);
    if (result) { result = Resize(m_targets); }
    if (!result)
    {
        Log::error(result.message());
        m_status = result.message();
        m_ready  = false;   // Record then only clears, as after a failed Setup
    }
}
```

If you have done [Chapter 15's third page](MaterialsTheHeightsInAPicture.md), there is a second place:
`RebuildSceneResources`. The same lines go there, in place of its `if` with `Setup`.

</details>

<details>
<summary>If you have done Chapter 45 already</summary>

Then your viewer has `m_targets`, its `Resize` fills it, and `RebuildSceneResources` calls `Setup`
and `Resize` one after the other. What is missing is only the last line of `Resize` above, which
hands the targets on. Keep your own `SwitchToFile` and everything that it calls.

</details>

<a id="ch22-gbuffer-pass"></a>

### Attempt CH22-gbuffer-pass: one pass, four pictures

Write `DeferredShading::BeginGBufferPass`. `beginScenePass` cannot do this. It opens a scope
over one image for color, and here a triangle is drawn into four at once.

- The scope has four color attachments, and the depth. The scene's image comes first, then the three
  in the order of `GBufferImage`. The place in this list is the `location` in the shader.
- Five images take part, so there are five barriers. Two of them are those of `beginScenePass` for
  one sample. For the three new images ask Chapter 4's questions: who used them last, and for what?
  Does anybody still need what is in them?
- Which of the four have to be cleared? Think of a pixel where nothing is drawn. How can someone who
  reads the images later see that there is nothing?
- Viewport and scissor are those of `beginScenePass`.

**Acceptance:** Checkpoint 4.

**Transfer:** you have flown through the scene for a minute. What do the three images hold where the
picture shows no surface?

<details>
<summary>Hint 1: who used them last</summary>

So far nobody reads them. Their last user was this same pass, one frame ago, and it wrote.

</details>

<details>
<summary>Hint 2: how one sees that there is nothing</summary>

The depth is cleared, to 1. Where it is still 1, nothing was drawn. Whoever reads the images will
look at the depth first, and then at nothing else.

</details>

<details>
<summary>Hint 3: not cleared, and not kept</summary>

`VK_ATTACHMENT_LOAD_OP_DONT_CARE` says that nobody needs the old content. To clear three images as
large as the window takes time, too.

</details>

<details>
<summary>Worked solution: <code>BeginGBufferPass</code></summary>

```cpp
void DeferredShading::BeginGBufferPass(VkCommandBuffer commandBuffer, const SceneTargets& targets,
                                       const VkClearColorValue& clearColor)
{
    // The scene target and the depth: beginScenePass's two barriers at one sample, Chapter 04's rows.
    transitionImage(commandBuffer, targets.colorImage,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);

    // The G-buffer: for now its last user was this same pass, one frame ago, and it wrote. Every texel that
    // somebody will read is drawn again, so UNDEFINED.
    for (const VkImage image : m_images)
    {
        transitionImage(commandBuffer, image,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    }

    // Location 0 is the scene target, cleared as the forward pass clears it. The G-buffer is not cleared:
    // the lighting pass reads it only where the depth says something was drawn.
    std::array<VkRenderingAttachmentInfo, 1 + GBUFFER_IMAGE_COUNT> colorAttachments{};
    colorAttachments[0] = {
        .sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView   = targets.colorView,
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .resolveMode = VK_RESOLVE_MODE_NONE,
        .loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp     = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue  = { .color = clearColor },
    };
    for (uint32_t i = 0; i < GBUFFER_IMAGE_COUNT; ++i)
    {
        colorAttachments[1 + i] = {
            .sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView   = m_views[i],
            .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .resolveMode = VK_RESOLVE_MODE_NONE,
            .loadOp      = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
            .storeOp     = VK_ATTACHMENT_STORE_OP_STORE,
        };
    }
    const VkRenderingAttachmentInfo depthAttachment{
        .sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView   = targets.depthView,
        .imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
        .resolveMode = VK_RESOLVE_MODE_NONE,
        .loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp     = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue  = { .depthStencil = { 1.0f, 0 } },
    };
    const VkRenderingInfo renderingInfo{
        .sType                = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .renderArea           = { { 0, 0 }, targets.extent },
        .layerCount           = 1,
        .colorAttachmentCount = static_cast<uint32_t>(colorAttachments.size()),
        .pColorAttachments    = colorAttachments.data(),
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
}
```

**The transfer.** Anything. Perhaps a wall that was there half a minute ago, and perhaps not even
that: `UNDEFINED` lets the graphics card throw the old content away.

</details>

**The shader writes them.** `GBuffer.frag.glsl` includes `Octahedral.glsl` now, and has three more
outputs:

```glsl
layout(location = 1) out vec4 outBaseColorMetallic;   // R8G8B8A8_SRGB: rgb base color, a metallic
layout(location = 2) out vec2 outNormal;              // R16G16_SFLOAT: the shading normal, octahedral
layout(location = 3) out vec4 outSurface;             // R8G8B8A8_UNORM: roughness, ior, geometric normal
```

**Write what goes into them**, at the end of `main()`. It is section 2's table, line by line.
`geometricNormal` is computed as in `Mesh.frag.glsl`.

<details>
<summary>The packing</summary>

Before the ambient light:

```glsl
    vec3 geometricNormal = normalize(worldNormal) * (gl_FrontFacing ? 1.0 : -1.0);
```

and after `outColor`:

```glsl
    // What the light loop reads, packed (section 2). The unorm targets clamp to 0..1 on their own.
    outBaseColorMetallic = vec4(s.baseColor, s.metallic);
    outNormal            = encodeOctahedral(N);
    outSurface           = vec4(s.roughness, (s.ior - 1.0) * 0.5,
                                encodeOctahedral(geometricNormal) * 0.5 + 0.5);
```

A number above 1 does no harm. A `UNORM` image keeps it at 1.

</details>

**Then the pieces come together.** In the header:

```cpp
// SceneRenderer.h: this one goes with the other includes.
#include "PillowFort/VulkanGraphics/DeferredShading.h"

// public. The first line takes the place of the one that said "for now".
    bool                 DeferredAvailable() const { return m_deferred.IsReady(); }
    // Chapter 22: from the demo's Resize. The G-buffer follows the window, like the engine's targets.
    InitializationResult Resize(const SceneTargets& targets);

// private, after m_gbufferPipelines.
    DeferredShading                                           m_deferred;
```

and in `SceneRenderer.cpp` four lines change:

- In `CreateGBufferPipelines`, `.colorFormats` becomes `m_deferred.PassColorFormats()`. A pipeline
  has to name the same formats as the pass that it draws in, in the same order.
- In `RecordGBufferPass`, `m_deferred.BeginGBufferPass(commandBuffer, targets, clearColor);` takes
  the place of `beginScenePass`.
- In `EnableDeferred`, before its last line:

  ```cpp
      if (auto result = m_deferred.Initialize(m_context, m_formats.color); !result) { return result; }
  ```

- In `Shutdown`, after `DestroyPipelines();`:

  ```cpp
  m_deferred.Shutdown();        // Chapter 22: the G-buffer and the lighting pass, if EnableDeferred ran
  ```

### Checkpoint 4: written, and nobody reads it

Run `GenerateProjects.bat`, and build. With "Deferred" the pictures are those of checkpoint 3. The
new images are filled, and nobody looks into them. **Validation must be silent.** Change the size of
the window, choose another file, set "MSAA" to 4x and back to 1x, and choose another demo and come
back.

If a message speaks of formats, or of the number of color attachments, then the pipelines and the
pass do not have the same list.

---

## 5. Where a pixel is: position from depth

The second pass has no triangle, so nobody hands it a `worldPosition`. It knows which pixel it is,
and it can look up how deep that pixel is. This is enough. The depth buffer holds exactly what the
projection has computed, and what was computed can be undone.

Remember what happened to a point on its way to the screen (Chapter 10, section 2).
`viewProjection` made four numbers of it, and the graphics card divided the first three by the
fourth. What came out are its **normalized device coordinates**. x and y go from −1 to 1 across the
picture, with y downwards. z goes from 0 at the near plane to 1 at the far plane, and this z is what
the depth buffer holds.

The way back needs the inverse of that matrix. It is the same for every pixel, so the CPU computes
it once for a picture. It goes to the end of `FrameData`, in `SharedShaderTypes.h`:

```c
    uint  padding4;         /* 284 */
    /* Chapter 22: clip space back to world space, for a pass that knows only a pixel and its depth. */
    mat4  inverseViewProjection;   /* 288  inverse(viewProjection) */
};
```

with the asserts, of which the first replaces the old one:

```c
    static_assert(sizeof(FrameData) == 352, "FrameData layout drifted.");
    static_assert(offsetof(FrameData, inverseViewProjection) == 288, "FrameData alignment drifted.");
```

and `makeFrameData` fills it, in `FrameData.h`, so every demo has it:

```cpp
// VulkanGraphics/FrameData.h, makeFrameData: after data.viewProjection (Chapter 22).
data.inverseViewProjection = glm::inverse(data.viewProjection);
```

<a id="ch22-position"></a>

### Attempt CH22-position: from a pixel back into the world

```glsl
vec3 worldFromDepth(ivec2 pixel, float depth, ivec2 size);
```

`pixel` counts from the left and from the top, and `size` is the size of the picture in pixels. The
function returns the place in the world.

- First find the normalized device coordinates again. At which point of a pixel is its depth
  measured?
- Then multiply by `frame.inverseViewProjection`.
- Four numbers come out, and the last is not 1. What is it? And what do you have to do with the
  other three?

**Acceptance:** Checkpoint 5. And on paper, with Chapter 10's lens of 90° in a square picture, near
plane 1, far plane 2, and the camera at the origin: in a picture of 600 × 600 pixels the pixel
(400, 150) has the depth 2/3. Its place is (0.5025, 0.7475, −1.5). (The inverse of this matrix makes
(*x*, −*y*, −*w*, *w* − *z*/2) of (*x*, *y*, *z*, *w*).)

**Transfer:** somebody takes the corner of the pixel and not its middle. How far off is the place,
for something 10 m away, with a lens of 60° and a picture of 720 rows?

<details>
<summary>Hint 1: a vector and a multiple of it</summary>

A matrix does the same to both: M(v / w) is (M v) / w. The point had been divided by its w before
you got it. So the inverse gives you the place in the world, but divided by that same w.

</details>

<details>
<summary>Hint 2: the fourth number</summary>

The place in the world had a 1 as its fourth number. Now it is 1 / w.

</details>

<details>
<summary>Hint 3: the middle of the pixel, and which way y goes</summary>

`(vec2(pixel) + 0.5) / vec2(size)` goes from 0 to 1 across the picture. `* 2.0 - 1.0` makes −1 to 1
of that. y stays as it is, because rows and y both count downwards.

</details>

<details>
<summary>Worked solution: <code>worldFromDepth</code></summary>

$\displaystyle (X,\ Y,\ Z,\ W) = (P\thinspace V)^{-1} \cdot (x_{\text{ndc}},\ y_{\text{ndc}},\ \text{depth},\ 1)$

$\displaystyle \text{world} = \left( \frac{X}{W},\ \frac{Y}{W},\ \frac{Z}{W} \right)$

(In the first line both groups of four are columns.)

```glsl
// Section 5: a pixel's centre and its depth, back to world space.
vec3 worldFromDepth(ivec2 pixel, float depth, ivec2 size)
{
    vec2 ndc   = (vec2(pixel) + 0.5) / vec2(size) * 2.0 - 1.0;   // -1..1, y down like Vulkan's
    vec4 world = frame.inverseViewProjection * vec4(ndc, depth, 1.0);
    return world.xyz / world.w;
}
```

On paper: 400.5 / 600 · 2 − 1 is 0.335, and 150.5 / 600 · 2 − 1 is −0.4983. The inverse
makes (0.335, 0.4983, −1, 0.6667) of (0.335, −0.4983, 0.6667, 1). Divided by 0.6667 that is
(0.5025, 0.7475, −1.5).

**The transfer.** One row is 2 · 10 m · tan 30° / 720 high there, 1.6 cm. Half of it is 8 mm, to the
side as well as up.

</details>

### Checkpoint 5: a centimetre is white

The old shader knows the right answer, `worldPosition`. And it knows its pixel and its depth, too:
`gl_FragCoord.xy` is the middle of the pixel, and `gl_FragCoord.z` is the number that goes into the
depth buffer. So let it compare. Put `worldFromDepth` into `Mesh.frag.glsl`, above `main()`, and
these lines before the last line of `main()`, for now:

```glsl
    const ivec2 size = ivec2(1280, 720);   // for now: what "Frame" shows at "Swapchain"
    vec3 rebuilt = worldFromDepth(ivec2(gl_FragCoord.xy), gl_FragCoord.z, size);
    color = vec3(distance(rebuilt, worldPosition) * 100.0);   // for now: white is a centimetre off
```

Build, choose "Forward", and open `ShadowTest.usda`. Near you the picture is almost black.
Farther out it gets lighter, with a grain in it, and far away it is white. If *all* of it is
white, a step is missing. Then change the size of the window. Now everything is wrong,
because the size in the shader is.

**Why is it not black everywhere?**

<details>
<summary>Check your answer</summary>

The depth is a `float` that is almost 1. At 100 m the next larger one is 6 mm farther away (Chapter
10, section 9). And the matrix and its inverse are rounded, too. So the place comes back a few
millimetres beside the old one. Remember that for section 7.

</details>

Take the three lines out. Take `worldFromDepth` out as well, but keep it. The next section needs it.

---

## 6. The lighting pass

### First let it only look

The second half begins small. A compute shader reads the first of the three images and puts it on
the screen. There are no lamps in it yet. For that it needs a descriptor set:

| Binding | Type | What it is |
| --- | --- | --- |
| 5, 6, 7 | combined image sampler | the three images of the G-buffer |
| 8 | combined image sampler | the scene's depth |
| 9 | storage image | the scene's image, read and then written |

(The numbers begin at 5. Those below are somebody else's. You will soon see whose.)

**Work it out:** why is the base color not a storage image, like the scene's?

<details>
<summary>Check your answer</summary>

Hardly any graphics card can use an `_SRGB` format as a storage image (Chapter 20, section 4). So it
is read through a sampler, which also turns its bytes back into linear values.

</details>

A sampler can blend neighbors, and that would be wrong here. `texelFetch(image, pixel, 0)` does not:
it takes exactly one texel, by whole numbers, whatever the sampler's settings are.

`DeferredShading.h` grows:

```cpp
// With the other includes.
#include "SharedShaderTypes.h"   // DEFERRED_TILE_SIZE, for the .cpp

// public. Initialize gets the pipeline cache, and IsReady asks for the last thing that it makes.
    // The sampler, and the lighting pass's set, layout, and pipeline. The images come in Resize.
    InitializationResult Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                    VkFormat sceneColorFormat);                               // section 6
    bool IsReady() const { return m_lightingPipeline != VK_NULL_HANDLE; }

    // Section 6: the dispatch, with its barriers in and out. Leaves the scene color and depth
    // exactly as endScenePass does, so whatever the demo records next needs no change.
    void RecordLighting(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SceneTargets& targets);

// private
    VkPipelineCache m_pipelineCache = VK_NULL_HANDLE;  // borrowed

    VkSampler                                      m_sampler = VK_NULL_HANDLE;   // nearest: texelFetch

    VkDescriptorSetLayout                         m_setLayout        = VK_NULL_HANDLE;
    VkDescriptorPool                              m_pool             = VK_NULL_HANDLE;   // frees the sets with it
    std::array<VkDescriptorSet, FRAMES_IN_FLIGHT> m_sets{};
    VkPipelineLayout                              m_lightingLayout   = VK_NULL_HANDLE;
    VkPipeline                                    m_lightingPipeline = VK_NULL_HANDLE;
```

**Write it:**

- `Initialize` makes the sampler, the sets with `createDescriptorSets`, a pipeline layout, and the
  pipeline of `Scene/DeferredLighting.comp.spv`.
- `Resize` goes on where it ended. It writes the five bindings into both sets. A descriptor says in
  which *layout* the image will be when the shader runs. Which one is it for each of the five?
- `Shutdown` takes everything back.

<details>
<summary>Check the layouts, and the three functions</summary>

The four that are sampled will be in `SHADER_READ_ONLY_OPTIMAL`, the storage image in `GENERAL`.

```cpp
InitializationResult DeferredShading::Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                                 VkFormat sceneColorFormat)
{
    m_context          = context;
    m_pipelineCache    = pipelineCache;
    m_passColorFormats = { sceneColorFormat, GBUFFER_FORMATS[0], GBUFFER_FORMATS[1], GBUFFER_FORMATS[2] };

    // texelFetch reads exactly one texel, so filtering never happens; nearest and clamp say so.
    const VkSamplerCreateInfo samplerInfo{
        .sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter    = VK_FILTER_NEAREST,
        .minFilter    = VK_FILTER_NEAREST,
        .mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
    };
    VkSampler sampler = VK_NULL_HANDLE;
    if (vkCreateSampler(m_context.device, &samplerInfo, nullptr, &sampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateSampler failed for the G-buffer.");
    }
    m_sampler = sampler;

    // The lighting set. This pass's own images have the numbers from 5 on.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding = 5, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1, .stageFlags = compute },
        { .binding = 6, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1, .stageFlags = compute },
        { .binding = 7, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1, .stageFlags = compute },
        { .binding = 8, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1, .stageFlags = compute },
        { .binding = 9, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,          .descriptorCount = 1, .stageFlags = compute },
    };
    // One set per frame in flight, by Chapter 20 section 4's helper.
    if (!createDescriptorSets(m_context, bindings, m_setLayout, m_pool, m_sets))
    {
        return InitializationResult::failure("Creating the lighting set failed.");
    }

    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1,
        .pSetLayouts    = &m_setLayout,
    };
    VkPipelineLayout lightingLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.device, &layoutInfo, nullptr, &lightingLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the lighting pass.");
    }
    m_lightingLayout = lightingLayout;
    m_lightingPipeline = createComputePipeline(m_context.device, m_pipelineCache,
                                               "Scene/DeferredLighting.comp.spv", m_lightingLayout);
    if (m_lightingPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the deferred lighting pipeline failed.");
    }
    return InitializationResult::success();
}
```

In `Resize`, in place of its last lines:

```cpp
    // Bindings 5 to 9: the layouts each image is in while the lighting pass runs (section 6).
    const VkDescriptorImageInfo images[] = {
        { .sampler = m_sampler, .imageView = m_views[GBufferBaseColorMetallic], .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
        { .sampler = m_sampler, .imageView = m_views[GBufferNormal],            .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
        { .sampler = m_sampler, .imageView = m_views[GBufferSurface],           .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
        { .sampler = m_sampler, .imageView = targets.depthView,                 .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
        { .sampler = VK_NULL_HANDLE, .imageView = targets.colorView,            .imageLayout = VK_IMAGE_LAYOUT_GENERAL },
    };
    for (const VkDescriptorSet set : m_sets)
    {
        std::array<VkWriteDescriptorSet, std::size(images)> writes{};
        for (uint32_t i = 0; i < writes.size(); ++i)
        {
            writes[i] = {
                .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstSet          = set,
                .dstBinding      = 5 + i,
                .descriptorCount = 1,
                .descriptorType  = i == 4 ? VK_DESCRIPTOR_TYPE_STORAGE_IMAGE : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                .pImageInfo      = &images[i],
            };
        }
        vkUpdateDescriptorSets(m_context.device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
    }
    return InitializationResult::success();
}
```

```cpp
void DeferredShading::Shutdown()
{
    if (m_context.device == VK_NULL_HANDLE) { return; }   // never initialized

    DestroyImages();
    vkDestroyPipeline(m_context.device, m_lightingPipeline, nullptr);
    vkDestroyPipelineLayout(m_context.device, m_lightingLayout, nullptr);
    vkDestroyDescriptorPool(m_context.device, m_pool, nullptr);        // frees the sets too
    vkDestroyDescriptorSetLayout(m_context.device, m_setLayout, nullptr);
    vkDestroySampler(m_context.device, m_sampler, nullptr);
    m_lightingPipeline = VK_NULL_HANDLE;
    m_lightingLayout   = VK_NULL_HANDLE;
    m_pool             = VK_NULL_HANDLE;
    m_sets             = {};
    m_setLayout        = VK_NULL_HANDLE;
    m_sampler          = VK_NULL_HANDLE;
    m_context          = {};
}
```

`DeferredShading.cpp` includes `GraphicsPipeline.h`, too. And in `EnableDeferred` the call becomes

```cpp
    if (auto result = m_deferred.Initialize(m_context, m_pipelineCache, m_formats.color); !result) { return result; }
```

</details>

Both languages have to know how large a workgroup is. So that goes into `SharedShaderTypes.h`, after
Chapter 21's structs and their asserts:

```c
/* Shaders/Include/SharedShaderTypes.h - Chapter 22: deferred shading. The lighting pass's
   workgroup is one tile of TILE x TILE pixels; 8 x 8 is Chapter 20's 64 invocations. */
#define DEFERRED_TILE_SIZE 8
```

And this is the shader, for now. `Shaders/Scene/DeferredLighting.comp.glsl`:

```glsl
// Shaders/Scene/DeferredLighting.comp.glsl - for now: puts the G-buffer's first image on the screen.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "SharedShaderTypes.h"   // DEFERRED_TILE_SIZE

layout(local_size_x = DEFERRED_TILE_SIZE, local_size_y = DEFERRED_TILE_SIZE, local_size_z = 1) in;

layout(set = 0, binding = 5) uniform sampler2D gbufferBaseColorMetallic;
layout(set = 0, binding = 8) uniform sampler2D sceneDepth;
layout(set = 0, binding = 9, rgba16f) uniform image2D sceneColor;

void main()
{
    ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size  = imageSize(sceneColor);
    if (pixel.x >= size.x || pixel.y >= size.y) { return; }   // the dispatch rounds up (Chapter 20 section 3)

    // Is there a surface here? 1.0 is the depth's clear value: nothing was drawn, and the clear color stays.
    if (texelFetch(sceneDepth, pixel, 0).r == 1.0) { return; }

    vec3 color = texelFetch(gbufferBaseColorMetallic, pixel, 0).rgb;   // the sRGB format decodes
    imageStore(sceneColor, pixel, vec4(color, 1.0));
}
```

<a id="ch22-lighting-pass"></a>

### Attempt CH22-lighting-pass: between the two halves

Write `DeferredShading::RecordLighting`.

- **Before the dispatch.** The first half has just drawn into five images, and now they are
  read. Ask the three questions for each kind: the three of the G-buffer, the depth, and the
  scene's image.
- **The dispatch.** One workgroup for each 8 × 8 pixels of `targets.extent`.
- **After it** the scene's image and the depth have to be as `endScenePass` leaves them. Its comment
  in `SceneTargets.h` says how that is. Then whatever is drawn next need not know which way the
  scene was drawn.

**Acceptance:** Checkpoint 6.

**Transfer:** after the dispatch there is no barrier for the three images of the G-buffer.
Where does the next frame wait until this one has read them? Look at that place. Is what
stands there still right?

<details>
<summary>Hint 1: who wrote the depth</summary>

With one sample it was the depth test, at `EARLY_FRAGMENT_TESTS` and `LATE_FRAGMENT_TESTS`.

</details>

<details>
<summary>Hint 2: the scene's image in the shader</summary>

It is a storage image, so its layout is `GENERAL`. The finished shader reads what the first half has
written there, and then writes the sum. So name both accesses.

</details>

<details>
<summary>Hint 3: what comes after</summary>

The scene's image is loaded as an attachment again, and drawn over. For the depth a depth test comes
next. This pass has only read the depth, and a read leaves nothing to flush.

</details>

<details>
<summary>Worked solution: <code>RecordLighting</code></summary>

| Image | What came before | What comes now | Layout |
| --- | --- | --- | --- |
| G-buffer, each of the three | drawn: `COLOR_ATTACHMENT_OUTPUT`, `COLOR_ATTACHMENT_WRITE` | sampled: `COMPUTE_SHADER`, `SHADER_SAMPLED_READ` | `COLOR_ATTACHMENT_OPTIMAL` to `SHADER_READ_ONLY_OPTIMAL` |
| Depth | the depth test: `EARLY_` and `LATE_FRAGMENT_TESTS`, `DEPTH_STENCIL_ATTACHMENT_WRITE` | sampled, as above | `DEPTH_ATTACHMENT_OPTIMAL` to `SHADER_READ_ONLY_OPTIMAL` |
| The scene's image | drawn, as the G-buffer | `COMPUTE_SHADER`, `SHADER_STORAGE_READ` and `SHADER_STORAGE_WRITE` | `COLOR_ATTACHMENT_OPTIMAL` to `GENERAL` |
| The scene's image, after the dispatch | written: `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE` | drawn over: `COLOR_ATTACHMENT_OUTPUT`, attachment read and write | `GENERAL` to `COLOR_ATTACHMENT_OPTIMAL` |
| Depth, after the dispatch | read: `COMPUTE_SHADER`, `NONE` | the next depth test, read and write | `SHADER_READ_ONLY_OPTIMAL` to `DEPTH_ATTACHMENT_OPTIMAL` |

```cpp
void DeferredShading::RecordLighting(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SceneTargets& targets)
{
    // In (section 6): the G-buffer and the depth, drawn by the G-buffer pass, about to be sampled by the
    // lighting pass; the scene target, about to be read and rewritten by it as a storage image.
    for (const VkImage image : m_images)
    {
        transitionImage(commandBuffer, image,
                        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }
    transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);
    transitionImage(commandBuffer, targets.colorImage,
                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // One workgroup per tile; the last row and column of tiles may hang off the image (Chapter 20 section 3).
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_lightingPipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_lightingLayout,
                            0, 1, &m_sets[frameIndex], 0, nullptr);
    vkCmdDispatch(commandBuffer, groupCount(targets.extent.width, DEFERRED_TILE_SIZE),
                  groupCount(targets.extent.height, DEFERRED_TILE_SIZE), 1);

    // Out (section 6): back to what endScenePass leaves. The color's next user loads it as an attachment;
    // the depth's is a depth test, after this pass's reads.
    transitionImage(commandBuffer, targets.colorImage,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                    VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);
}
```

**The transfer.** In `BeginGBufferPass`. And it is not right any more: it waits for the last user,
and that was the pass itself, which wrote. Now the last user is this dispatch, and it reads. So the
first half changes, and the comment above it:

```cpp
    // The G-buffer: last frame's lighting pass sampled it in a compute shader. A write after a read, and
    // every texel the lighting pass will read is drawn again, so UNDEFINED.
    for (const VkImage image : m_images)
    {
        transitionImage(commandBuffer, image,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    }
```

</details>

Put this loop in the place of the old one. The validation layer would not remind you:
another barrier happens to cover the gap, and checkpoint 8 shows how that comes about.
(Chapter 4's appendix has the new barriers under "Deferred shading".)

`SceneRenderer` hands it on. In the header, after `RecordGBufferPass`, and in the `.cpp`:

```cpp
    void RecordLighting(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SceneTargets& targets);
```

```cpp
void SceneRenderer::RecordLighting(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SceneTargets& targets)
{
    m_deferred.RecordLighting(commandBuffer, frameIndex, targets);   // for now
}
```

and the viewer's `Record` calls it after `RecordGBufferPass`:

```cpp
        m_sceneRenderer.RecordLighting(commandBuffer, frame.frameIndex, frame.targets);
```

### Checkpoint 6: the first buffer

Run `GenerateProjects.bat`, build, and open `MaterialTest.usda` with "Deferred". The
checkerboard, the leaf and the magenta panel have the colors of their pictures, without any
light or shade. `BumpsPanel` is an even grey. This is what the first half has written down.
**The grey bands are black now. Why?**

<details>
<summary>Check your answer</summary>

Their base color *is* black. What you saw before was light that they give off, and that is not in
this image.

</details>

**Is validation awake?** In `RecordLighting`, let the second half of the G-buffer's barrier name
`VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT`, as if the composite pass came next. The layer must say
`SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDispatch`. Put it back.

### The camera, the lamps and the shadow map

The other images are waiting. Which of them the shader shows, a push constant says. It goes
into `SharedShaderTypes.h`, below `DEFERRED_TILE_SIZE`, and the namespace's closing brace
moves below it once more:

```c
/* What the lighting pass writes: the lit image, or one of the G-buffer's debug views. */
#define DEFERRED_VIEW_LIT         0u
#define DEFERRED_VIEW_BASE_COLOR  1u
#define DEFERRED_VIEW_NORMAL      2u
#define DEFERRED_VIEW_ROUGH_METAL 3u   /* roughness in red, metallic in green */
#define DEFERRED_VIEW_DEPTH       4u
#define DEFERRED_VIEW_LIGHT_COUNT 5u   /* section 8 */
#define DEFERRED_VIEW_UNLIT       6u   /* the G-buffer pass's own color: Chapter 15's Normals and Mip level */

/* The lighting pass's push constant. */
struct DeferredParameters
{
    uint view;       /* DEFERRED_VIEW_* */
    uint padding0;
    uint padding1;
    uint padding2;
};

#ifdef __cplusplus
    static_assert(sizeof(DeferredParameters) == 16, "DeferredParameters layout drifted.");
    }
#endif
```

The depth should be shown in metres, and for that the shader needs the camera. Soon it needs the
lamps as well, and the shadow map. All of these are in set 0.

**Work it out:** can this pass use set 0? Look into `SceneRenderer::CreateFrameResources`. What does
each binding say about who may read it?

<details>
<summary>Check your answer</summary>

`stageFlags` says it. The camera, binding 0, is for a compute shader, too. That is so since
Chapter 10. But the lamps, `ShadowData` and the shadow map are not. So it could read the
camera there, and nothing else that it needs.

You could add the stage to these three. But every pipeline of every demo is made for this
layout, and it would change for the sake of one reader. So the lighting pass has **a set of
its own that points at the same buffers, under the same numbers**. `FrameBlock.glsl`,
`Lights.glsl` and `Shadows.glsl` say `set = 0` and `binding = 0`, `1`, `3` and `4`. In this
set the same things stand there. So all three work here as they are.

That is why this pass's own images begin at 5. Set 0 must never use 5 to 9 for something
else, and later chapters go round them. And it has a price: what joins set 0 one day, and is
needed here, has to be entered twice.

</details>

| Binding | Type | What it is |
| --- | --- | --- |
| 0 | uniform buffer | `FrameData` |
| 1 | storage buffer | the lamps |
| 3 | uniform buffer | `ShadowData` |
| 4 | combined image sampler | the shadow map |

(2 is missing. Those are the instances, and nobody needs them here. A gap is allowed.) These four
never change, so they are written once, in `Initialize`:

```cpp
// DeferredShading.h, before the class.
// One frame in flight's buffers, which the lighting set shares with set 0 (section 6).
struct LightingInputs
{
    VkDescriptorBufferInfo frame;     // binding 0: FrameData
    VkDescriptorBufferInfo lights;    // binding 1: the light buffer
    VkDescriptorBufferInfo shadows;   // binding 3: ShadowData
};

// public: both functions get their last parameters.
    InitializationResult Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                    VkFormat sceneColorFormat,
                                    std::span<const LightingInputs, FRAMES_IN_FLIGHT> inputs,
                                    const VkDescriptorImageInfo& shadowMap);                  // section 6

    void RecordLighting(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SceneTargets& targets,
                        const shared::DeferredParameters& parameters);
```

**Write it:**

- In `Initialize` four bindings more, their writes for both sets, and the push constant in the
  pipeline layout.
- In `RecordLighting` the push constant.
- In `EnableDeferred` a `LightingInputs` for each frame in flight. `ShadowMaps` has
  `DataBufferInfo(i)` and `MapImageInfo()` for the last two bindings.

<details>
<summary>The four places</summary>

`Initialize` has the parameters of the header now. At the beginning of `bindings`:

```cpp
        { .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         .descriptorCount = 1, .stageFlags = compute },
        { .binding = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,         .descriptorCount = 1, .stageFlags = compute },
        { .binding = 3, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         .descriptorCount = 1, .stageFlags = compute },
        { .binding = 4, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1, .stageFlags = compute },
```

After the `if` with `createDescriptorSets`:

```cpp
    // Bindings 0 to 4 never change: the same buffers and shadow map that set 0 points at.
    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        const VkWriteDescriptorSet writes[] = {
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_sets[i], .dstBinding = 0,
              .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .pBufferInfo = &inputs[i].frame },
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_sets[i], .dstBinding = 1,
              .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &inputs[i].lights },
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_sets[i], .dstBinding = 3,
              .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .pBufferInfo = &inputs[i].shadows },
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_sets[i], .dstBinding = 4,
              .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &shadowMap },
        };
        vkUpdateDescriptorSets(m_context.device, static_cast<uint32_t>(std::size(writes)), writes, 0, nullptr);
    }
```

Before `layoutInfo`, and as two more members in it:

```cpp
    const VkPushConstantRange pushRange{
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        .offset     = 0,
        .size       = sizeof(shared::DeferredParameters),
    };
```

```cpp
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
```

In `RecordLighting`, before the dispatch:

```cpp
    vkCmdPushConstants(commandBuffer, m_lightingLayout, VK_SHADER_STAGE_COMPUTE_BIT,
                       0, sizeof(parameters), &parameters);
```

```cpp
InitializationResult SceneRenderer::EnableDeferred()
{
    // Section 9: the deferred path is single-sample. At more than one sample, offer only forward.
    if (m_formats.samples != VK_SAMPLE_COUNT_1_BIT)
    {
        Log::info("Deferred shading needs MSAA at 1x; this scene draws forward.");
        return InitializationResult::success();
    }

    // The lighting set points at set 0's own buffers and shadow map (section 6).
    std::array<LightingInputs, FRAMES_IN_FLIGHT> inputs{};
    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        inputs[i] = LightingInputs{
            .frame   = { .buffer = m_frameBuffers[i].buffer, .offset = 0, .range = sizeof(shared::FrameData) },
            .lights  = { .buffer = m_lightBuffers[i].buffer, .offset = 0, .range = VK_WHOLE_SIZE },
            .shadows = m_shadows.DataBufferInfo(i),
        };
    }
    if (auto result = m_deferred.Initialize(m_context, m_pipelineCache, m_formats.color, inputs,
                                            m_shadows.MapImageInfo());
        !result)
    {
        return result;
    }
    return CreateGBufferPipelines();
}
```

</details>

**Now write the shader again.** It goes the way back that `GBuffer.frag.glsl` has come. It reads all
three images into a `SurfaceSample` and two normals, and undoes what was done for storing them. The
color begins as what stands in the scene's image, `imageLoad(sceneColor, pixel)`. If
`parameters.view` asks for a buffer, that takes its place:

- the base color as it is;
- the normal as in "Normals", `srgbToLinear(N * 0.5 + 0.5)`;
- the roughness in red and `metallic` in green, through `srgbToLinear` as well. The composite pass
  undoes that, and a byte on the screen is the number that was stored;
- the depth *d* in metres as d / (d + 10), also through `srgbToLinear`.

And `worldFromDepth` has its place here at last, above `main()`.

<details>
<summary><code>DeferredLighting.comp.glsl</code>, whole</summary>

```glsl
// Shaders/Scene/DeferredLighting.comp.glsl - Chapter 22: reads what the G-buffer pass has written, and
// makes the picture from it.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "Color.glsl"           // srgbToLinear, for the debug views
#include "FrameBlock.glsl"      // binding 0, as in set 0
#include "PreviewSurface.glsl"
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

// Section 5's worldFromDepth goes here, above main().

void main()
{
    ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size  = imageSize(sceneColor);
    if (pixel.x >= size.x || pixel.y >= size.y) { return; }   // the dispatch rounds up (Chapter 20 section 3)

    // Is there a surface here? 1.0 is the depth's clear value: nothing was drawn, and the clear color stays.
    float depth = texelFetch(sceneDepth, pixel, 0).r;
    if (depth == 1.0 || parameters.view == DEFERRED_VIEW_UNLIT) { return; }
    vec3  worldPosition = worldFromDepth(pixel, depth, size);
    float viewDepth     = -(frame.view * vec4(worldPosition, 1.0)).z;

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

    vec3 color = imageLoad(sceneColor, pixel).rgb;   // the G-buffer pass's ambient light and emission

    // Section 7's views: what the G-buffer holds, as Chapter 15's normals view shows a normal.
    switch (parameters.view)
    {
    case DEFERRED_VIEW_BASE_COLOR:  color = s.baseColor;                                          break;
    case DEFERRED_VIEW_NORMAL:      color = srgbToLinear(N * 0.5 + 0.5);                           break;
    case DEFERRED_VIEW_ROUGH_METAL: color = srgbToLinear(vec3(s.roughness, s.metallic, 0.0));      break;
    case DEFERRED_VIEW_DEPTH:       color = srgbToLinear(vec3(viewDepth / (viewDepth + 10.0)));     break;
    default:                                                                                       break;
    }
    imageStore(sceneColor, pixel, vec4(min(color, vec3(64000.0)), 1.0));
}
```

</details>

`SceneRenderer` keeps the view, and hands it on:

```cpp
// public
    void     SetDeferredView(uint32_t view) { m_deferredView = view; }   // DEFERRED_VIEW_*
    uint32_t GetDeferredView() const        { return m_deferredView; }

// private, after m_deferred
    uint32_t                                                  m_deferredView = DEFERRED_VIEW_LIT;
```

```cpp
void SceneRenderer::RecordLighting(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SceneTargets& targets)
{
    // Chapter 15's Normals and Mip level views are finished in the G-buffer pass; the lighting pass leaves them.
    const bool finished = m_shading == ShadingMode::Normals || m_shading == ShadingMode::MipLevel;
    const shared::DeferredParameters parameters{
        .view     = finished ? DEFERRED_VIEW_UNLIT : m_deferredView,
        .padding0 = 0,
        .padding1 = 0,
        .padding2 = 0,
    };
    m_deferred.RecordLighting(commandBuffer, frameIndex, targets, parameters);
}
```

(With "Normals" or "Mip level" the first half has finished the picture already.
`DEFERRED_VIEW_UNLIT` tells the second to leave it alone.)

The viewer gets a member, a line in `Record` after `SetFrontFaceFlipped`, and a row of
buttons at the end of "Rendering":

```cpp
    uint32_t                    m_deferredView = DEFERRED_VIEW_LIT;
```

```cpp
    m_sceneRenderer.SetDeferredView(m_deferredView);
```

```cpp
        // What the lighting pass writes. Only the deferred path has a G-buffer to show.
        ImGui::BeginDisabled(!available || m_renderPath != vulkan_graphics::RenderPath::Deferred);
        int view = static_cast<int>(m_deferredView);
        ImGui::RadioButton("Lit", &view, DEFERRED_VIEW_LIT);
        ImGui::SameLine();
        ImGui::RadioButton("Base color", &view, DEFERRED_VIEW_BASE_COLOR);
        ImGui::SameLine();
        ImGui::RadioButton("Normal", &view, DEFERRED_VIEW_NORMAL);
        ImGui::RadioButton("Roughness, metallic", &view, DEFERRED_VIEW_ROUGH_METAL);
        ImGui::SameLine();
        ImGui::RadioButton("Depth", &view, DEFERRED_VIEW_DEPTH);
        m_deferredView = static_cast<uint32_t>(view);
        ImGui::EndDisabled();
```

### Checkpoint 7: one buffer at a time

Build, open `MaterialTest.usda` with "Deferred", and press "Reset" in "Tone mapping".
**Predict** each of these before you click it:

1. "Normal": which color does the floor have, and which a panel that looks at you?
2. "Roughness, metallic": the floor has a roughness of 0.9. The grey bands have 0.5, and are
   a metal.
3. "Depth": which grey does something have that is 10 m away? Which one would something at 90 m have? And
   what would you see if the number from the depth buffer were shown as it is?

<details>
<summary>Check your predictions</summary>

1. The floor's normal is (0, 1, 0), and becomes (0.5, 1, 0.5): a pale green. A panel that
   looks along +Z is (0.5, 0.5, 1), a light blue. On `BumpsPanel` you see the sixteen bumps
   again.
2. The floor is red, 229 of 255. The bands are yellow-green, 128 and 255.
3. A middle grey, 0.5, and a light one, 0.9. The number itself is above 0.99 for everything
   beyond 10 m (Chapter 10, section 9). You would see white.

</details>

"Lit" still shows checkpoint 3's picture. The lamps are missing.

### The lamps come back

Nearly everything that the loop reads is there, under the names that it uses. So copy the loop from
`Mesh.frag.glsl` as it is, and the line for the tint of the cascades with it. It goes after the
`imageLoad`. **What is still missing?**

<details>
<summary>What is copied, and what is missing</summary>

The lamps and the shadow, after `PreviewSurface.glsl`:

```glsl
#include "Lights.glsl"          // binding 1, as in set 0
#include "Shadows.glsl"         // bindings 3 and 4, as in set 0
```

The direction to the eye, after `geometricNormal`:

```glsl
    vec3 V               = normalize(frame.cameraPosition.xyz - worldPosition);
```

And the loop, after the line with `imageLoad`:

```glsl
    for (uint i = 0u; i < lightHeader.count; ++i)
    {
        vec3 L;
        vec3 irradiance = lightIrradiance(lights[i], worldPosition, L);
        if (int(i) == lightHeader.sunIndex)
        {
            irradiance *= sunShadow(worldPosition, geometricNormal, viewDepth);
        }
        color += evaluatePreviewSurface(s, N, V, L, irradiance);
    }
    color *= cascadeDebugColor(viewDepth);
```

</details>

### Checkpoint 8: lit, and a complaint

Build, open `LightTest.usda`, and choose "Deferred" and "Lit". All five lights are back, and
so are the shadows. **And validation complains:** `SYNC-HAZARD-READ-AFTER-WRITE` at
`vkCmdDispatch`, for binding 4.

**Work it out:** which image is that? Who has written it, and which barrier has never heard of this
reader? And there is a second barrier with the same gap. Which one, and for whom should it wait?

<details>
<summary>Check your answer, and the two lines</summary>

The shadow map. In `ShadowMaps::Record` (Chapter 17, section 5) the barrier after the shadow
pass makes the *fragment* shader wait, because it was the only one that read the map. A
compute shader is not named, so it does not wait at all.

The barrier before the shadow pass has the same gap the other way round. The next frame must
not draw a new map while this lighting pass still reads the old one. Nothing complains about
that, because two other barriers happen to lie in between: the one that gives the scene's
image back after the dispatch, and the hand-back. Name the reader all the same, and do not
rely on them.

Both name two stages from now on, `VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT |
VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`. The first in its first half:

```cpp
    // ---- GPU. Section 5's first barrier: last frame's scene pass sampled every layer in its fragment
    // shader. Overwriting needs only an execution dependency on that read; UNDEFINED discards. ----
    // Chapter 22: or its deferred lighting pass sampled it, in a compute shader.
    transitionImage(commandBuffer, m_image,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);
```

and the second in its second half:

```cpp
    // Section 5's second barrier: every layer's depth writes, visible to the scene pass's fragment shader
    // and, from Chapter 22, to the deferred lighting pass's compute shader.
    transitionImage(commandBuffer, m_image,
                    VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);
```

</details>

Repair both, and build again. The log is silent.

---

## 7. The switch, and seeing the G-buffer

One click in "Rendering" changes the way in which the whole scene is drawn. Nothing has to
be made for it. The pipelines of both ways are there since `Setup`, and every image's first
barrier in a frame names whoever may have used it last, in the one way or in the other.

### Do the two paths agree?

Go back and forth on `MaterialTest.usda`, `LightTest.usda` and `ShadowTest.usda`, with each
of the three models, and with "Normals", "Mip level" and "No normal maps". You should not
see a difference.

But you could measure one. **Predict:** you take a screenshot of each, and subtract the one from the
other. Where are the two not equal? Think of what was stored in how many bits.

<details>
<summary>Check your prediction</summary>

Most pixels are equal. The others are off by one or two of 255, and each kind has its reason:

- **By 1, in bands, over large areas.** The base color has only 8 bits. And the light from
  all around was rounded once, before the lamps were added to it.
- **A few pixels along the edge of a shadow, far away.** The place comes back a few
  millimetres beside the old one (section 5), and the lookup falls into another texel of the
  shadow map.
- **A handful of pixels on the outline of a ball**, and there by more. Where you look along
  the surface, **n** · **v** is almost 0. GGX divides by it, so the last bit of the normal
  counts.

(On the two graphics cards of section 1 the largest difference was 3 of 255 in
`ManyLights.usda`, and 1 in `LightTest.usda`.)

</details>

### Checkpoint 9: the same picture, in the same time?

Now measure as in section 1, in Release and with the same present mode, on
`ManyLights.usda`. **Work it out** before you look. Forward the loop ran 171 million times.
How often does it run now, and what has come on top?

<details>
<summary>Check your answer</summary>

539,000 · 256 is 138 million, a fifth less. On top comes the writing and the reading of the
G-buffer. So do not expect much. On a computer that draws with its CPU alone the new way
even took longer, 680 ms and not 557.

The overdraw was small here, and it is all that you have won so far. The large factor is the
256. The next page is about that.

</details>

### All buffers at once

A view replaces the picture, so to compare two of them you switch back and forth and
remember. Keep the picture instead, and put the four views in a row over its bottom quarter,
each a small copy of the whole screen:

![The USD viewer on the deferred path with All buffers at once ticked. The lit picture fills the window; over its bottom quarter stand four small copies of the whole screen side by side: base color without any shading, normals as colors, roughness in red with metallic in green, and depth as greys, dark on the nearest floor and light at its far edge. Where nothing was drawn all four are black.](images/22-all-buffers.jpg)

(The picture is the finished program's. The sky and the bar at the top come in later chapters.)

**Work it out.** The lighting pass has every one of those values in hand. It could write the
row itself, in place of the lit color of the bottom quarter. What would go wrong once
something is drawn after the lighting? The next page adds a glow at each lamp, and Chapter
23 a sky.

<details>
<summary>Check your answer</summary>

It would lie over the row: a glow wherever a lamp stands behind it, and the sky wherever the
*real* picture has no surface there. The depth test knows nothing of the small pictures. So
the row is a dispatch of its own, and the last thing that is recorded before the hand-back.

</details>

<a id="ch22-overview"></a>

### Attempt CH22-overview: four small screens in a row

Write `Shaders/Scene/GBufferOverview.comp.glsl`, and `DeferredShading::RecordOverview`,
which dispatches it.

- The row covers the bottom quarter of the window. From left to right it shows the base
  color, the normal, roughness and metallic, and the depth, by the formulas of the views.
  Where nothing was drawn it is black.
- Everything that the shader reads and writes is in the lighting pass's set already. So it
  uses that set and that pipeline layout, and only the pipeline is new.
- Dispatch the row, not the window.
- For the depth you need how far away a surface is, not where it is. Chapter 10, section 2's
  projection makes `clip.z = A·z + B` and `clip.w = −z`, and A and B are `projection[2][2]`
  and `projection[3][2]`. Solve the stored depth, `clip.z / clip.w`, for the distance `−z`.
  (If you did the exercise in Chapter 21, section 9, you have solved it already.)
- Work out the barriers before and after the dispatch. The set names the layouts that the
  shader needs. Leave the color and the depth as `RecordLighting` leaves them.
- The viewer gets a checkbox, "All buffers at once", under the views. On the deferred path,
  just before the hand-back, it calls `SceneRenderer::RecordGBufferOverview`, which only
  passes the call on.

**Acceptance:** Checkpoint 10.

**Transfer:** each small picture shows one pixel in sixteen. The average of all sixteen would look
smoother. For which of the fields would an average be wrong?

<details>
<summary>Hint 1: which pixel of the screen</summary>

One small picture is `size / 4`. Divide a pixel's x by its width: the whole part says which
of the four pictures it is in, and the rest is the place inside. One step to the right in a
small picture is four steps on the screen.

</details>

<details>
<summary>Hint 2: the distance</summary>

Write `d` for `−z`. Then `depth = (−A·d + B) / d`, which is `B / d − A`.

</details>

<details>
<summary>Hint 3: the barriers</summary>

`RecordLighting` leaves the picture as if something had just been drawn into it, and the
depth as if a depth test came next. Start from there. Then your barriers also wait for
whatever the next page draws in between. The picture is about to be written as a storage
image, and the depth to be sampled. Afterwards repeat `RecordLighting`'s two barriers. The
G-buffer needs none: nobody has written it since, and the barrier before the lighting pass
is good for every compute shader that comes after it.

</details>

<details>
<summary>Worked solution: the overview, and its checkbox</summary>

```glsl
// Shaders/Scene/GBufferOverview.comp.glsl - Chapter 22 section 7: that section's four views, side by side.
// Four small copies of the screen in a row, over the bottom quarter of the finished picture.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "Color.glsl"        // srgbToLinear
#include "FrameBlock.glsl"   // binding 0: frame.projection
#include "Octahedral.glsl"

layout(local_size_x = DEFERRED_TILE_SIZE, local_size_y = DEFERRED_TILE_SIZE, local_size_z = 1) in;

// The lighting pass's set (section 6), as much of it as this shader needs.
layout(set = 0, binding = 5) uniform sampler2D gbufferBaseColorMetallic;
layout(set = 0, binding = 6) uniform sampler2D gbufferNormal;
layout(set = 0, binding = 7) uniform sampler2D gbufferSurface;
layout(set = 0, binding = 8) uniform sampler2D sceneDepth;
layout(set = 0, binding = 9, rgba16f) uniform writeonly image2D sceneColor;

void main()
{
    ivec2 size  = imageSize(sceneColor);
    ivec2 cell  = size / 4;                            // one small picture: the window's shape, a quarter as wide
    ivec2 inRow = ivec2(gl_GlobalInvocationID.xy);     // the dispatch covers the row only
    if (inRow.x >= size.x || inRow.y >= cell.y) { return; }

    // Which picture is this pixel in, and which pixel of the screen does it show?
    int   field  = min(inRow.x / cell.x, 3);
    ivec2 inCell = ivec2(inRow.x - field * cell.x, inRow.y);
    ivec2 shown  = min(4 * inCell, size - 1);

    vec3  color = vec3(0.0);                           // nothing was drawn there: black
    float depth = texelFetch(sceneDepth, shown, 0).r;
    if (depth < 1.0)
    {
        vec4  baseColorMetallic = texelFetch(gbufferBaseColorMetallic, shown, 0);
        float viewDepth         = frame.projection[3][2] / (frame.projection[2][2] + depth);
        switch (field)   // the lighting pass's views, one to a picture
        {
        case 0:  color = baseColorMetallic.rgb;                                                               break;
        case 1:  color = srgbToLinear(decodeOctahedral(texelFetch(gbufferNormal, shown, 0).xy) * 0.5 + 0.5);  break;
        case 2:  color = srgbToLinear(vec3(texelFetch(gbufferSurface, shown, 0).r, baseColorMetallic.a, 0.0)); break;
        default: color = srgbToLinear(vec3(viewDepth / (viewDepth + 10.0)));                                  break;
        }
    }
    if (inCell.x < 2 || inCell.y < 2) { color = vec3(0.5); }   // a thin line between the pictures
    imageStore(sceneColor, ivec2(inRow.x, size.y - cell.y + inRow.y), vec4(color, 1.0));
}
```

The last line of `main` writes into the bottom of the picture, but the dispatch starts at
(0, 0): the shader adds the offset. A window's width need not be a multiple of four, and up
to three columns may be left over at the right. The first `min` gives them to the last
picture, and the second keeps its reads inside the screen. The line between the pictures is
for the eye only. (The row is a part of the picture from then on. What works on the finished
picture later, such as Chapter 61's bloom, sees it as well.)

In `DeferredShading.h`, after `RecordLighting` and after `m_lightingPipeline`:

```cpp
    // Section 7: the G-buffer's four views in a row, over the bottom quarter of the finished picture. Leaves the
    // scene color and depth as RecordLighting does.
    void RecordOverview(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SceneTargets& targets);

    VkPipeline                                    m_overviewPipeline = VK_NULL_HANDLE;   // section 7: the same set and layout
```

In `DeferredShading.cpp`, `Initialize` builds the second pipeline from the same layout,
above the lighting pipeline. That one stays last, because `IsReady()` asks for it:

```cpp
    m_overviewPipeline = createComputePipeline(m_context.device, m_pipelineCache,
                                               "Scene/GBufferOverview.comp.spv", m_lightingLayout);
    if (m_overviewPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the G-buffer overview's pipeline failed.");
    }
```

and `Shutdown` destroys it, above the lighting pipeline's two lines:

```cpp
    vkDestroyPipeline(m_context.device, m_overviewPipeline, nullptr);
```

```cpp
    m_overviewPipeline = VK_NULL_HANDLE;
```

```cpp
void DeferredShading::RecordOverview(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SceneTargets& targets)
{
    // In (section 7): the finished picture, about to be written as a storage image, and the depth, about to be
    // sampled. Finished, because whatever is drawn later would lie over the row. The G-buffer needs nothing: it
    // is still as the lighting pass read it.
    transitionImage(commandBuffer, targets.colorImage,
                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);

    // Only the bottom quarter: the shader adds the offset.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_overviewPipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_lightingLayout,
                            0, 1, &m_sets[frameIndex], 0, nullptr);
    vkCmdDispatch(commandBuffer, groupCount(targets.extent.width, DEFERRED_TILE_SIZE),
                  groupCount(targets.extent.height / 4, DEFERRED_TILE_SIZE), 1);

    // Out: RecordLighting's two.
    transitionImage(commandBuffer, targets.colorImage,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                    VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);
}
```

Leave out the depth's way back, and nothing complains, not even the validation layer. No
depth test follows the row, the next frame starts its depth from `UNDEFINED`, and the
color's way back makes that frame wait for this dispatch. The barrier is for whoever adds a
pass behind yours.

In `SceneRenderer.h`, after `GetDeferredView`:

```cpp
    // Chapter 22 section 7: the G-buffer's four views in a row, over the bottom quarter of the picture.
    void RecordGBufferOverview(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SceneTargets& targets)
    {
        m_deferred.RecordOverview(commandBuffer, frameIndex, targets);
    }
```

In `UsdViewerDemo.h`, one function after `DrawRenderingPanel` and one member after `m_deferredView`:

```cpp
    void DrawOverviewLabels() const;   // section 7
```

```cpp
    bool                        m_gbufferOverview = false;   // section 7: all four views, over the picture's bottom quarter
```

In `DrawRenderingPanel`, under the views, before their `EndDisabled`:

```cpp
        ImGui::Checkbox("All buffers at once", &m_gbufferOverview);
```

In `Record`, right above `handBackSceneTarget`:

```cpp
    if (deferred && m_gbufferOverview)   // Chapter 22 section 7: last, over everything else
    {
        m_sceneRenderer.RecordGBufferOverview(commandBuffer, frame.frameIndex, frame.targets);
    }
```

and the names over the pictures, drawn by ImGui as Chapter 16's light gizmos are. `Update` calls
`DrawOverviewLabels();` after `DrawRenderingPanel();`:

```cpp
// Chapter 22 section 7: a name for each of the overview's four pictures.
void UsdViewerDemo::DrawOverviewLabels() const
{
    if (!m_ready || !m_gbufferOverview || m_renderPath != vulkan_graphics::RenderPath::Deferred
        || !m_sceneRenderer.DeferredAvailable())
    {
        return;
    }

    const char* const names[] = { "Base color", "Normal", "Roughness, metallic", "Depth" };
    const ImVec2      display = ImGui::GetIO().DisplaySize;
    ImDrawList*       draw    = ImGui::GetBackgroundDrawList();
    for (int i = 0; i < 4; ++i)
    {
        const ImVec2 at(display.x * 0.25f * static_cast<float>(i) + debug_panels::uiPixels(8.0f),
                        display.y * 0.75f + debug_panels::uiPixels(6.0f));
        draw->AddText(ImVec2(at.x + 1.0f, at.y + 1.0f), IM_COL32_BLACK, names[i]);   // a shadow, for bright pictures
        draw->AddText(at, IM_COL32_WHITE, names[i]);
    }
}
```

**The transfer.** The normals. The average of unit vectors is shorter than one. The stored
numbers are worse: section 3's square is folded, so two normals close to −Z can lie in
opposite corners, and the average of those is the middle, +Z. So decode, add, normalize. The
depth, too: at an edge the average is a distance at which there is no surface. The rest can
be averaged: base color as linear values, as Chapter 15's mip levels do, roughness and
metallic as stored, though at an edge the result is a material that neither surface has.
Whatever you average, leave out the pixels where nothing was drawn. Nobody has cleared the
G-buffer there (section 4).

</details>

<a id="deferred-switch-checkpoint"></a>

### Checkpoint 10: all buffers at once

Run `GenerateProjects.bat`, build, open `MaterialTest.usda` with "Deferred", and tick "All
buffers at once". The windows "USD viewer" and "Scene" open over the row. Fold both to their
title bars.

- [ ] Press "Reset" in "Tone mapping", and compare a small picture with that field's own
      view, with the box unticked. Where a surface was drawn, a pixel has the color of the
      pixel that it shows, give or take 1. Everywhere else it is black. (Lines, names and
      light gizmos that are drawn over it do not count.)
- [ ] Above the row nothing changes when you tick the box.
- [ ] With "Forward" and "Deferred" the pictures of `MaterialTest.usda`, `LightTest.usda`
      and `ShadowTest.usda` look alike, with each model and each view.
- [ ] Change the size of the window, and choose another file. It goes on in the same way,
      and validation is silent.

<details>
<summary>If you want it: the way from the command line</summary>

The finished program of this guide reads `--render-path deferred` at the start, and Chapter
50 has it in a command. If you want it now, it goes the way of `--scene` in `Main.cpp`.
`LaunchSettings` gets `bool deferred = false;`, and `parseSettings` a branch:

```cpp
        else if (key == "--render-path") { settings.deferred = value == "deferred"; }
```

`UsdViewerDemo` gets a public function:

```cpp
    void SetRenderPath(vulkan_graphics::RenderPath path) { m_renderPath = path; }
```

and `main` calls it after the line that adds the viewer to `demoList`:

```cpp
    static_cast<demos::usd_viewer::UsdViewerDemo&>(*demoList.back()).SetRenderPath(settings.deferred
        ? vulkan_graphics::RenderPath::Deferred : vulkan_graphics::RenderPath::Forward);
```

</details>

<details>
<summary><code>DeferredShading.h</code>, whole, as it is now</summary>

```cpp
///========================================================
/// @author Gary Yang
/// @brief  The G-buffer, and the tiled lighting pass that reads it (Chapter 22)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/VulkanGraphics/DeferredShading.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/SceneTargets.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include "SharedShaderTypes.h"   // DEFERRED_TILE_SIZE, for the .cpp

#include <vulkan/vulkan.h>
#include <vma/vk_mem_alloc.h>

#include <array>
#include <cstdint>
#include <span>

namespace pf::vulkan_graphics {

// The G-buffer's images, in attachment order after the scene target (section 2).
enum GBufferImage : uint32_t
{
    GBufferBaseColorMetallic, GBufferNormal, GBufferSurface,
    GBUFFER_IMAGE_COUNT,
};

// One frame in flight's buffers, which the lighting set shares with set 0 (section 6).
struct LightingInputs
{
    VkDescriptorBufferInfo frame;     // binding 0: FrameData
    VkDescriptorBufferInfo lights;    // binding 1: the light buffer
    VkDescriptorBufferInfo shadows;   // binding 3: ShadowData
};

// SceneRenderer owns one, as it owns ShadowMaps. Everything in it is single-sample (section 9).
class DeferredShading
{
public:
    DeferredShading() = default;
    DeferredShading(const DeferredShading&) = delete;
    DeferredShading& operator=(const DeferredShading&) = delete;

    // The sampler, and the lighting pass's set, layout, and pipeline. The images come in Resize.
    InitializationResult Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                    VkFormat sceneColorFormat,
                                    std::span<const LightingInputs, FRAMES_IN_FLIGHT> inputs,
                                    const VkDescriptorImageInfo& shadowMap);                  // section 6
    void Shutdown();                                     // device idle; safe after a partial Initialize
    bool IsReady() const { return m_lightingPipeline != VK_NULL_HANDLE; }

    // From the demo's Resize, after every Setup and swapchain recreation: the images at the window's size.
    InitializationResult Resize(const SceneTargets& targets);

    // What a G-buffer pipeline declares: the scene target's format, then the G-buffer's three (section 4).
    std::span<const VkFormat> PassColorFormats() const { return m_passColorFormats; }

    // Section 4: the barriers into the pass, then a rendering scope over the scene target, the
    // G-buffer, and the depth, with the viewport and scissor set. The caller draws, then ends it.
    void BeginGBufferPass(VkCommandBuffer commandBuffer, const SceneTargets& targets,
                          const VkClearColorValue& clearColor);

    // Section 6: the dispatch, with its barriers in and out. Leaves the scene color and depth
    // exactly as endScenePass does, so whatever the demo records next needs no change.
    void RecordLighting(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SceneTargets& targets,
                        const shared::DeferredParameters& parameters);

    // Section 7: the G-buffer's four views in a row, over the bottom quarter of the finished picture. Leaves the
    // scene color and depth as RecordLighting does.
    void RecordOverview(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SceneTargets& targets);

private:
    void DestroyImages();

    VulkanContext m_context;                           // copies of borrowed handles
    VkPipelineCache m_pipelineCache = VK_NULL_HANDLE;  // borrowed

    std::array<VkFormat, 1 + GBUFFER_IMAGE_COUNT>  m_passColorFormats{};
    std::array<VkImage, GBUFFER_IMAGE_COUNT>       m_images{};        // window-sized: Resize
    std::array<VmaAllocation, GBUFFER_IMAGE_COUNT> m_allocations{};
    std::array<VkImageView, GBUFFER_IMAGE_COUNT>   m_views{};
    VkSampler                                      m_sampler = VK_NULL_HANDLE;   // nearest: texelFetch

    VkDescriptorSetLayout                         m_setLayout        = VK_NULL_HANDLE;
    VkDescriptorPool                              m_pool             = VK_NULL_HANDLE;   // frees the sets with it
    std::array<VkDescriptorSet, FRAMES_IN_FLIGHT> m_sets{};
    VkPipelineLayout                              m_lightingLayout   = VK_NULL_HANDLE;
    VkPipeline                                    m_lightingPipeline = VK_NULL_HANDLE;
    VkPipeline                                    m_overviewPipeline = VK_NULL_HANDLE;   // section 7: the same set and layout
};

} // namespace pf::vulkan_graphics
```

</details>

---

Next in this chapter: [Part 2 — Tiles, and what each path costs](DeferredShadingTiles.md).
