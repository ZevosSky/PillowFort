# 50 — Screen-Space Ambient Occlusion

> **The finished program.** You work in it on this page. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Goal:** things that stand on the ground, and do not float above it. From nothing but the
depth image you work out how much light each point of the picture loses to its neighbors.
Then you take it away from the right light only.

**Form:** problems over the assembled reference, one of them with a prepared
Starter/Solution pair. You work in your `reference-main` checkout. The finished program there
has this chapter in it already. So you look first. Then you write three pieces of it
yourself, put them in the place of the finished ones, and compare the pictures.

### Checkpoint route

| Checkpoint | What you do | What you find out |
| --- | --- | --- |
| 1, start of section 1 | Look for a cube in a grey room | Why you cannot see it, and what would show it |
| 2, end of section 1 | Look down until the wall leaves the picture | What the shader does not know |
| 3, end of section 2 | Write the way from a pixel back to metres | The same picture, or a black cloud |
| 4, in section 3 | Write what a neighbor takes away | How to tell a right formula from a nearly right one |
| 5, in section 4 | Take one line out | Why the picture has a grain |
| 6, in section 5 | Switch the lamps of the room | Which light gets darker, and which does not |
| 7, end of section 5 | Put the darkness into the light | Whether it is right, in four scenes |
| 8, in section 7 | Measure | Which of the two passes is slower, and why |

**ROADMAP:** step 21+ — a renderer refinement.

**Module:** `ScreenSpaceAmbientOcclusion` in `Source/PillowFort/VulkanGraphics/` has two
compute passes, with shaders in `Shaders/AmbientOcclusion/`. `DeferredShading` runs them
between the G-buffer pass and the lighting pass.

**Read after:** Chapter 24. This is a side branch. Chapters 49 and 51 do not need it, and the
way back is at the end.

**Prerequisites:** from earlier chapters:

- Chapter 22: the G-buffer ([section 2](22-Deferred-Shading.md#2-what-the-light-loop-reads-the-g-buffer)),
  a place from a depth ([section 5](22-Deferred-Shading.md#5-where-a-pixel-is-position-from-depth))
  and the lighting pass ([section 6](22-Deferred-Shading.md#6-the-lighting-pass)).
- Chapter 24: the light of the sky, scattered
  ([section 4](24-Image-Based-Lighting.md#4-the-diffuse-cube-and-the-switch)) and reflected
  ([section 8](24-Image-Based-Lighting.md#8-three-brdfs-side-by-side)), and who works it out on
  the deferred path ([section 9](24-Image-Based-Lighting.md#9-both-paths-dome-lights-and-the-cost)).
- Chapter 20: storage images ([section 4](20-Compute-Fundamentals.md#4-storage-images)), and the
  barriers between dispatches ([section 5](20-Compute-Fundamentals.md#5-barriers-between-dispatches)).
- Chapter 10: the projection ([section 2](10-Cameras-And-Depth.md#2-the-projection-built-by-hand)).

---

# Part 1 — A cube in a grey room (sections 1–2)

## 1. What AO Estimates

### Checkpoint 1: where is the cube?

Start the finished program. In PowerShell, at the root of your checkout:

```powershell
.\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe --demo USD --scene Tests\TutorialHarness\GraphicsFixtures\AoContactAmbient.usda --render-path deferred --msaa 1 --ui-section render
```

(If the file is not there, run `GenerateProjects.bat` and build `SandboxGame` in Debug.)
Maximize the window.

You look into a room with a floor and a back wall, both grey. The small circle with a line is
the gizmo of a lamp that is switched off. In the middle of the room stands a cube, 1.4 m high.
**Can you see it?** Click into the picture, a little above the circle. The yellow frame is the
cube.

**Work it out:** why can't you see it? Everything here has the same grey, 0.5. The only light
comes from a dome, and it is 0.5 from every direction. What does the shader work out for the
floor, for the wall, and for the front of the cube?

<details>
<summary>Check your answer</summary>

0.5 · 0.5 = 0.25, for all of them. That is the byte 137. This light has no direction. So no side
of the cube is darker than another, and there is no shadow. The whole room is one number.

</details>

**Work it out:** now think of a real cube, in the middle of a car park, under an evenly grey
sky. Would you see it? And where best?

<details>
<summary>Check your answer</summary>

At its foot. A point on the ground right in front of the cube gets no light from the side where
the cube is, and that is half of the sky. A step farther away the cube hides only a small part
of it. So there is a dark strip along the foot, and it fades out. It is the same at the foot of
a wall, and in every corner.

</details>

How much of the light from all sides reaches a point is called its **visibility**: 1 is all of
it, and 0 is none. What is missing is called **ambient occlusion**, or AO. *Ambient* is the
light from all sides, and *occlusion* says that something stands in its way.

Now see what the program makes of it. Open **Rendering** in the sidebar, and tick
**Screen-space ambient occlusion**. You will hardly notice it. So drag **AO strength** to 4, and
**AO radius (m)** to 1.5.

<details>
<summary>What you see</summary>

| Without | With a strength of 1 |
| --- | --- |
| ![Gray ambient-lit walls and floor at neutral AO strength; a box on the floor is invisible because every face receives the same ambient light.](images/ao-neutral.png) | ![Subtle ambient contact darkening where the walls meet the floor, and a darker band where the hidden box's front edge meets the floor.](images/ao-on.png) |

There is a dark strip where the cube stands on the floor, and another one at the foot of the
wall. The cube hides the middle of that one. (The pictures have the strength and the radius that
the program starts with, 1 and 0.6 m. Open both in their full size.)

</details>

**Work it out:** the upper edge of the cube is still invisible. Why does the shader find nothing to
darken there?

<details>
<summary>Check your answer</summary>

At the foot, the floor and the cube stand in each other's light. At the upper edge the top and
the front look away from each other. From a point on the one you cannot even see the other.

</details>

### What The Shader Knows

To find out how much light reaches a point, you would have to look around from there, in every
direction, through the whole scene. The shader does not do that. After the G-buffer pass there is
something that costs nothing any more: the depth image. It says for each pixel how far away the
nearest surface is. So the shader looks at the pixels around its own, and at nothing else. That is
what *screen-space* means.

**Work it out:** which things take light away from a point in the picture, and are not in the
depth image? There are two kinds.

<details>
<summary>Check your answer</summary>

What is outside of the picture. And what is hidden behind something nearer, such as the back of the
cube.

</details>

### Checkpoint 2: look down

In the sidebar choose **Scene**, and under **Camera** choose **Fly**. Then hold the right
mouse button, and look down slowly, until the wall leaves the picture at the upper edge.
Watch the dark strip on the floor in front of the wall. **Predict** what becomes of it.

<details>
<summary>What you see</summary>

It goes with the wall. As long as you see a good piece of the wall, the strip is there. When only a
narrow piece is left, you hardly notice the strip any more. And when the wall is gone, the floor is
as light there as everywhere. The wall still stands in the room. The shader does not know.

You cannot repair this with a depth image. But with a radius of 0.6 m and a strength of 1 hardly
anybody sees it.

</details>

---

## 2. Undo Projection Before Measuring Distance

The front of the cube is about 5 m away from you, and the wall 8 m. In the depth image these are
0.991 and 0.994. With such numbers nobody can say what is near to what. The shader needs metres.

In Chapter 10 you built the projection. With n for the near plane, f for the far plane, and a
negative z in front of the camera, it makes this of a distance:

$$
d = \frac{f}{f-n} + \frac{f\thinspace n}{(f-n)\thinspace z}
$$

**Work it out:** let n be 1 m and f 11 m. Which depth has a thing 2 m in front of the camera, and
which one a thing 6 m in front, halfway between near and far? Then backwards: how far away is a
thing with the depth 0.88?

<details>
<summary>Check your answers</summary>

2 m: 1.1 − 11 / 20 = 0.55. And 6 m: 1.1 − 11 / 60 = 0.917. So the first metre alone takes more than
half of all depth values.

Backwards: z = −f · n / (f − d · (f − n)) = −11 / (11 − 8.8) = −5. So it is 5 m away.

</details>

But a depth alone is no place. The shader also needs how far to the left and how high up a
thing is, and all three in metres. The inverse of the matrix gives them at once. You have
written that before: `worldFromDepth`, in Chapter 22, section 5. Here the place is wanted as
the camera sees it, in **view space**: the eye is at (0, 0, 0), y points up, and what is in
front has a negative z.

<a id="ch50-depth-position"></a>

### Attempt CH50-depth-position: from a pixel to metres

Write two functions, in an empty file:

```glsl
// Is there a surface at this pixel?
bool aoSurface(ivec2 pixel, ivec2 size, sampler2D depthImage)

// Where is it, in view space and in metres?
vec3 aoViewPosition(ivec2 pixel, ivec2 size, sampler2D depthImage)
```

- `size` is the size of the image. `texelFetch(depthImage, pixel, 0).r` is the depth of one pixel.
- Before the scene is drawn, every depth is 1. And the shader will also ask for pixels beside the
  image. There you must not fetch anything.
- `frame.inverseViewProjection` and `frame.view` belong to the camera of this frame.

**Acceptance:** first on paper, with the planes from above. The picture is square, with 90
degrees of view, and the camera stands at the origin and looks along −z. One pixel lies
exactly in the middle of the picture, another one halfway between the middle and the right
edge. Both have the depth 0.55. Where are the two places? Then checkpoint 3.

**Transfer:** somebody moves the near plane of a camera from 5 cm to 10 cm. What happens to
the numbers in the depth image, what to the places, and what to the picture?

<details>
<summary>Hint 1: the pixel, as the projection left it</summary>

After the projection the picture goes from −1 to 1, in x and in y. So take the middle of the
pixel, at `pixel + 0.5`, divide it by the size, and bring it from 0..1 to −1..1. That makes
two numbers. The depth is the third one, and the fourth is 1.

</details>

<details>
<summary>Hint 2: two matrices, and something in between</summary>

What comes out of the inverse matrix has a fourth number, too, and it is not 1. The place is
the first three, divided by it. That is a place in the world. One matrix is left.

</details>

<details>
<summary>Hint 3: the pixel beside the image</summary>

If the left side of `&&` is false, the right side is not worked out. So ask first whether
the pixel is in the image, and only then for its depth.

</details>

<details>
<summary>Worked solution: two functions</summary>

```glsl
bool aoSurface(ivec2 pixel, ivec2 size, sampler2D depthImage)
{
    return all(greaterThanEqual(pixel, ivec2(0))) && all(lessThan(pixel, size))
        && texelFetch(depthImage, pixel, 0).r < 1.0;
}

vec3 aoViewPosition(ivec2 pixel, ivec2 size, sampler2D depthImage)
{
    vec2 ndc = (vec2(pixel) + 0.5) / vec2(size) * 2.0 - 1.0;
    vec4 world = frame.inverseViewProjection * vec4(ndc, texelFetch(depthImage, pixel, 0).r, 1.0);
    return (frame.view * vec4(world.xyz / world.w, 1.0)).xyz;
}
```

The two places are (0, 0, −2) and (1, 0, −2). With 90 degrees you see as far to the side as
to the front, 2 m. Halfway is 1 m.

If you have left out the half pixel, you will not see it. All places are shifted by nearly
the same step then, and AO only asks how far they are from each other. But the comparison in
checkpoint 3 notices it.

**The transfer.** The numbers all change. A thing at 2 m goes from 0.975 to 0.951. The
places do not, because the inverse matrix comes from the same camera. So the picture stays,
too.

</details>

### Checkpoint 3: the same picture, or a black cloud

First keep the finished program. You compare with it from now on:

```powershell
Copy-Item -Recurse .\Build\Artifacts\Debug\SandboxGame ..\SandboxGame-finished
```

Then open `Shaders/AmbientOcclusion/DepthPosition.glsl`, put your two functions in the place
of the finished ones, and build `SandboxGame` in Debug. (`git restore` and the name of a
file brings back the finished one.) Paste this into PowerShell, and again whenever you open
a new window:

```powershell
$finished = '..\SandboxGame-finished\SandboxGame.exe'
$mine     = '.\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe'
$rooms    = 'Tests\TutorialHarness\GraphicsFixtures'
$ao       = '--demo', 'USD', '--render-path', 'deferred', '--msaa', '1', '--clouds', '0', '--ao', '1'
. .\Tests\TutorialHarness\ImageArtifacts.ps1

# Draws one picture with the finished program and one with yours, and counts the pixels that differ.
function Compare-Pictures($scene)
{
    Remove-Item Build\finished.bmp, Build\mine.bmp -ErrorAction Ignore
    & $finished @ao --scene $scene --frames 8 --capture-output Build\finished.bmp @args | Out-Null
    & $mine     @ao --scene $scene --frames 8 --capture-output Build\mine.bmp     @args | Out-Null
    [TutorialImageDiff]::Compare("$PWD\Build\finished.bmp", "$PWD\Build\mine.bmp", 1).ChangedPixels
}
```

Now look, and then count:

```powershell
& $mine @ao --scene $rooms\AoContactAmbient.usda --ao-view raw --ao-radius 1.5 --ao-strength 2 --ui-section render
Compare-Pictures $rooms\AoContactAmbient.usda --ao-radius 1.5 --ao-strength 2
```

The first line shows the visibility itself, before it touches any light. White is 1. The
second line must print 0. (One or two pixels can come from rounding.)

<details>
<summary>If it is not 0</summary>

| What you see | What is missing |
| --- | --- |
| A black cloud on the wall, around the cube | The division by the fourth number |
| Nearly everything is white | The last matrix, from the world to the camera |
| The strips are much too dark and too wide | The step from 0..1 to −1..1 |
| Nothing, but the number is above a thousand | The half pixel |

It does not tell you everything. In this room a wrong `aoSurface` gives 0 as well, even one
that always says `true`. Compare that one with the worked solution.

</details>

You can measure in metres now. This is a good place to stop for a day.

---

# Part 2 — How dark is a corner? (sections 3–4)

## 3. How Much Light A Point Loses

The shader takes a point p of the picture, and 24 neighbors around it. It asks each of them:
how much light do you take away from p?

**Work it out:** p lies on the floor, so its normal points straight up. These are four
neighbors, seen from p, in metres:

| Neighbor | Where |
| --- | --- |
| A | (0.2, 0, 0) |
| B | (0.1, 0.1, 0) |
| C | (0.1, −0.1, 0) |
| D | (0.1, 3, 0) |

Which of them should count? For D, think of the room in which you are sitting. How much of
the sky could you see from the floor? And is it dark down there?

<details>
<summary>Check your answer</summary>

A is the floor itself, and C is a step down. The light comes from above the floor, so
neither of them stands in its way. B does.

D does, too. But if things like D counted, every room would be black, because walls and a
ceiling hide nearly all of the sky. Real walls are not black. They send light on. So only
what is *near* counts, up to a **radius** that you choose.

</details>

So two things matter: how high a neighbor stands above the plane of the floor, and how far
away it is. Let Δ be the way from p to the neighbor, N the normal, and r the radius. Then
this is what it takes away:

$$
o = \frac{\max(N\cdot\Delta - b,\ 0)}{|\Delta|}\left(1-\frac{|\Delta|^2}{r^2}\right)^2
$$

- N · Δ is the height above the plane. Divided by the distance it is 1 for a neighbor
  straight above p, and 0 for one on the floor.
- b is the **bias**, 2 cm. What is not higher than that does not count. The places have
  small errors, and without a bias a flat floor could darken itself.
- The bracket is 1 close to p, and 0 at the radius. So what moves away fades out, and does
  not vanish from one frame to the next.

**Work it out:** how much does B take away, if the radius is 0.5 m?

<details>
<summary>Check your answer</summary>

The height is 0.1 − 0.02 = 0.08, and the distance is 0.141. That makes 0.566. The bracket is
1 − 0.02 / 0.25 = 0.92, and its square is 0.846. Together that is 0.479.

</details>

### Where The Normal Comes From

It is made of places, too. The way from p to the next pixel on the right lies in the
surface, and so does the way to the pixel below. Their cross product stands on both. (The
G-buffer has two normals. But the normal map is in the first one, and with that a flat wall
of bricks would stand in its own light. The second one has only 8 bits, and on round things
it is smoothed.)

**Work it out:** p is a pixel of the wall, right beside the cube. The next pixel on the
right belongs to the cube, which is 3 m nearer to you. What is wrong with the normal then?
What would you see around the cube? And what would you take instead?

<details>
<summary>Check your answers</summary>

The way to that pixel leads 3 m out of the wall, towards you. The normal stands on it, so it
points to the side, along the wall. With such a normal the wall itself stands above the
plane, and takes light away. You would see a thin dark line on the wall, along the edges of
the cube.

The pixel on the *left* is still the wall. So the shader looks to both sides, and takes the
one where the depth jumps less. It does the same with the pixel above and the one below.

</details>

<a id="ch50-occlusion-field"></a>

### Attempt CH50-occlusion-field: what the neighbors take away

Write the heart of `Generate.comp.glsl`, again in an empty file. This is what stands around it:

```glsl
    float obscurance = 0.0;
    for (uint i = 0u; i < ao.samples; ++i)
    {
        // It picks a pixel in a disc around p. If there is no surface, it goes on to the next one.
        vec3 delta = aoViewPosition(samplePixel, size, sceneDepth) - p;   // from p to this neighbor, in metres

        // Yours: add to obscurance what this neighbor takes away.
    }
    // Yours: a float visibility, from 0 to 1.
    imageStore(rawAo, pixel, vec4(visibility));
```

- You can use `normal`, `ao.bias`, `ao.radius`, `ao.strength` and `ao.samples`.
- Some neighbors lie outside of the radius. And a sample can hit p itself.
- With nothing around p the visibility is 1. If something close by stands in *every*
  direction, it is 0, with a strength of 1. So work out first how much all samples together
  take away in that case. Take it that the directions are spread evenly. Then N · Δ / |Δ|,
  which goes from 1 straight above to 0 at the floor, is one half on average.
- Twice the strength takes away twice as much.

**Acceptance:** first on paper. Of 24 neighbors only B takes something away, those 0.479.
What is the visibility of p with a strength of 1, and with 2? Then checkpoint 4.

**Transfer:** you make the window half as wide and half as high, and stay where you are. How
wide is the dark strip at the foot of the wall now, in pixels, and compared with the wall?
And if somebody had given the radius in pixels, and not in metres?

<details>
<summary>Hint 1: whom you need not ask</summary>

`dot(delta, delta)` is the square of the distance. Compare it with the square of the radius,
before you take a root. And if it is nearly 0, the sample is p itself. Nothing divided by
nothing is no number. Go on to the next one in both cases.

</details>

<details>
<summary>Hint 2: the formula, piece by piece</summary>

The height above the plane is `dot(normal, delta)`. Take the bias off, and let `max` cut off
what is below 0. Divide by the distance. The bracket needs only the two squares.

</details>

<details>
<summary>Hint 3: from the sum to the visibility</summary>

Take the mean over *all* samples, also over those that took nothing. In the worst case it is
0.5. With which number do you have to multiply it, so that 1 minus the result is 0?

</details>

<details>
<summary>Worked solution: what one takes, and what is left</summary>

In the loop, after `delta`:

```glsl
        float distanceSquared=dot(delta,delta);
        if (distanceSquared<1e-10 || distanceSquared>=ao.radius*ao.radius) { continue; }
        float distance=sqrt(distanceSquared);
        float elevation=max(dot(normal,delta)-ao.bias,0.0)/distance;
        float falloff=1.0-distanceSquared/(ao.radius*ao.radius);
        obscurance+=elevation*falloff*falloff;
```

And after the loop:

```glsl
float visibility=clamp(1.0-2.0*ao.strength*obscurance/float(ao.samples),0.0,1.0);
imageStore(rawAo,pixel,vec4(visibility));
```

With B alone that is 1 − 2 · 0.479 / 24 = 0.96, and 0.92 with a strength of 2.

(The directions are not quite even. The 24 pixels are spread evenly over a disc in the
*picture*. So the 2 is an agreement: it says what a strength of 1 means.)

At the top of `main` there is something for the easy cases. The sky is not dark, and with a
strength of 0 there is nothing to work out:

```glsl
if (!aoSurface(pixel,size,sceneDepth) || ao.strength<=0.0)
{
    imageStore(rawAo,pixel,vec4(1.0));
    return;
}
```

**The transfer.** Half as many pixels, and just as wide compared with the wall. The radius
is in metres, and the shader works out for each p how many pixels that is. In a picture with
720 rows 0.6 m are 126 pixels at a distance of 5 m, and 63 at 10 m. If the radius were in
pixels, the strip would be twice as wide on the wall in the small window. And when you walk
up to the wall, it would get narrower.

</details>

### Checkpoint 4: strips that you have worked out

Open `Shaders/AmbientOcclusion/Generate.comp.glsl`, and put your lines in the place of the
finished ones: in the loop everything after the line with `vec3 delta`, and after the loop
the line with `float visibility`. Build, and then:

```powershell
Compare-Pictures $rooms\AoContactAmbient.usda --ao-strength 1
Compare-Pictures $rooms\AoContactAmbient.usda --ao-strength 2 --ao-radius 1.5
& $mine @ao --scene $rooms\AoContactAmbient.usda --ao-view raw --ao-radius 1.5 --ui-section render
```

It must print 0 twice. In the window, drag **AO strength** from 0 to 4. At 0 everything is
white, and then the strips get darker and darker.

<details>
<summary>If it is not 0</summary>

| What you see | What is missing |
| --- | --- |
| A black cloud on the wall, around the cube | The radius: what is far away counts, too |
| The strips are half as dark as they should be | The 2 |
| The strips are black | The mean: you have not divided by the number of samples |
| Right in the corner, but the strips end too early | `max`: some neighbors give light back |

In this room no sample ever hits p itself. If you have forgotten that case, the number does
not tell.

</details>

**Work it out:** in somebody's program the picture is the same for the strengths 1, 2 and 4.
But at 0 everything is white at once. What have they written after the loop? And why does 0
work all the same?

<details>
<summary>Check your answer</summary>

`1.0-2.0*obscurance/float(ao.samples)`, without the strength. With 0 the shader never gets
that far. It has stored a 1 at the top of `main`, and returned.

(Exactly this line is in the prepared exercise for this chapter, `ch50-ao-strength`. It is a
whole copy of the program with one fault in it, and a script checks your repair. It needs
PowerShell 7: [Working a prepared exercise](ReferenceSolutions.md#working-a-prepared-exercise).)

</details>

---

## 4. Twenty-Four Samples Are Few

In a picture with 720 rows, a disc of 0.6 m has 126 pixels to each side when it is 5 m away.
That makes 50,000 pixels, and the shader looks at 24 of them. Set the strength to 4, and
look closely at the wall, a little above its foot. The picture has a grain.

**Work it out:** where does the grain come from? In `Generate.comp.glsl`, look what
`rotation` is, and what it is good for.

<details>
<summary>Check your answer</summary>

`rotation` comes from the place of the pixel, and it looks like chance. So each pixel has
turned its 24 samples by another angle. One pixel finds five that take light away, and the
pixel beside it finds three.

</details>

### Checkpoint 5: all pixels alike

Then why not turn all of them alike? Try it. In `Generate.comp.glsl`, let the line say
`float rotation=0.0;`. Build, start the third line of checkpoint 4 again, and set the
strength to 4.

<details>
<summary>What you see</summary>

The grain is gone, and now there are steps. You see pale copies of the foot of the wall,
higher up on the wall, and copies of the cube on the floor. All pixels look at the same 24
places around them. So where one pixel loses a sample, the whole row beside it loses the
same one, and the picture gets lighter by a step.

A grain is better, because a small blur can take it away. The steps are much too wide for that.

</details>

Bring the old line back, build, and start it again. **Work it out:** the turn depends only
on the place of the pixel. So it is the same in every frame. What would you see if each
frame had another one?

<details>
<summary>Check your answer</summary>

The grain would flicker.

</details>

### The Second Pass

`Filter.comp.glsl` takes the grain away. Each pixel becomes a mean of the 5 × 5 pixels around it.

**Work it out:** the dark strip at the foot of the wall ends at the side of the cube. What
goes wrong there with an ordinary mean? And how can the shader tell which pixels do not
belong together?

<details>
<summary>Check your answers</summary>

At the side of the cube the mean would take in pixels of the wall and of the cube. The strip
would leak onto the cube, two pixels wide, and the edge would be soft.

The pixels of the wall are 3 m farther away. So each pixel gets a weight, and the weight
looks at the depth, too:

```glsl
float depthWeight=exp(-abs(position.z-p.z)/max(0.1*ao.radius,0.001));
float spatialWeight=exp(-float(x*x+y*y)/4.0);
float weight=depthWeight*spatialWeight;
total+=texelFetch(rawAo,q,0).r*weight;
weights+=weight;
```

A pixel of the same wall, two pixels to the side, still has a weight of 0.37. A pixel 3 m
farther away has practically none, because the weight falls to a third with every 6 cm (a
tenth of the radius). At the end the sum is divided by all weights together.

</details>

In the window, choose **Filtered visibility** for **AO view**. Only soft streaks are left of
the grain, and with a strength of 1 nobody sees them. The cube still has sharp edges. This
is a good place to stop for a day.

---

# Part 3 — In the light (sections 5–7)

## 5. Which Light May Get Darker

You have a number between 0 and 1 for each pixel now. What is to be multiplied with it?

The color of a pixel is a sum of four parts:

- the light that the surface sends out by itself (its emission),
- the light of the sun and the lamps,
- the light from all sides that the surface scatters (diffuse),
- the light from all sides that it reflects, as a mirror does (specular).

**Work it out:** which of the four may you multiply with the visibility, and why none of the
others? Write your answer down. Then look at the four, one by one.

### Checkpoint 6: switch the lamps

```powershell
& $mine @ao --scene $rooms\AoContactAmbient.usda --ao-radius 1.5 --ao-strength 2
```

1. In the tree under **Scene**, click **ExplicitDirect**. That is a sun, and its
   **Intensity** is 0. Hold Ctrl, click the number, type 50000, and press Enter. The field
   shows `5e+04` then. (The sun is so small in the sky that it needs that much: Chapter 16,
   section 2.) Now the cube throws a shadow, to its left.
2. Click **ExplicitAmbient**, and set its **Intensity** to 0. Now only the sun shines.
3. In the sidebar choose **Render**, and open **Rendering**. Tick **Screen-space ambient
   occlusion** off and on.
4. Do the same in two other rooms. In `AoContactEmissive.usda` every surface glows by
   itself. In `AoContactSpecular.usda` everything is of metal. Start that one with
   `--sky environment`, so that it has something to reflect.

<details>
<summary>What you see, and why</summary>

In these three nothing changes that you could see. (On the metal some pixels change by one
step out of 255. It is worked out from rounded numbers now, and you will see soon why.)

- The sun: whether it reaches a point, the shadow map has found out already (Chapter 17).
  What stands *beside* the point does not matter to it.
- The glow comes out of the surface itself.
- The metal shows what lies in one direction, that of the mirror. The visibility says how
  much of *all* directions is free. About this one it says nothing.

So only the third part may get darker: the light that comes from all sides, and is scattered.

</details>

**Work it out:** it would be so easy to multiply the finished picture with the visibility,
with one line in the composite. What would you see in the first room, with both lamps on?

<details>
<summary>Check your answer</summary>

A dark strip on the floor in front of the cube, right where the sun shines. And in other
scenes a lamp in a corner would get dimmer.

</details>

> **Jump:** so the visibility has to get *into* the lighting, to one part of a sum. But
> there the order is wrong. Until now the G-buffer pass has worked out the light from all
> sides, while it drew the surfaces. The visibility needs the finished depth image.

**Work it out:** who has to add the light from all sides, if AO is on? Chapter 24, section 9
said why that cannot be done later: the G-buffer does not keep `occlusion`, the material's
own number. And until now the scene's image has held two things, the light from all sides
*and* the emission. So what does the later pass need, besides the G-buffer? And where is
room for it, without another image?

<details>
<summary>Check your answers</summary>

The lighting pass. The base color, the metalness, the roughness and the normal are in the G-buffer.

It also needs the emission, which must not get lost, and `occlusion`. Both fit into the
scene's image: the emission into red, green and blue, and `occlusion` into alpha. Alpha was
always 1, and nobody has read it.

</details>

<a id="ch50-ambient-only"></a>

### Attempt CH50-ambient-only: the light from all sides, and nothing else

Three short pieces, each in an empty file first:

1. **The last line of the G-buffer pass's color.** `color` is the light from all sides
   together with the emission. `emissive` is the emission alone, and `occlusion` the
   material's own number. `deferAmbient` is true if AO is on. What goes into the
   `vec4 outColor`, with AO and without it? (Cut the light off at 64000, as before.)
2. **The beginning of the light in the lighting pass.** `imageLoad(sceneColor, pixel)` gives
   back what the first piece has written. `parameters.ambientOcclusion` is `0u` if AO is
   off, and `ao` is the visibility of this pixel. What is `color`, before the loop adds the
   sun and the lamps? The function below gives you the light from all sides. For
   `flatAmbient` and `mode` it wants `lightHeader.ambient.rgb` and `frame.ambientMode`.
3. **The end of the function that it calls if there is a sky,**
   `evaluateSkyAmbientScreenAO`. `diffuse` is the light that the surface scatters, and
   `reflectance * specularLight` what it reflects. `occlusion` is the material's own number,
   and holds for both, as before. `screenAo` is the visibility. What does it return?

```glsl
// materialAo is the material's own number, and screenAo the visibility.
vec3 evaluateAmbientLightScreenAO(SurfaceSample s, vec3 N, vec3 V, vec3 flatAmbient,
                                  float materialAo, uint mode, float screenAo)
```

**Acceptance:** checkpoint 7.

**Transfer:** in a corner, a metal does not see the whole sky either. In a real room its
reflection would show the other wall. What would the shader have to know, to make the
reflection darker in the right places?

<details>
<summary>Hint 1: the same number in two cases</summary>

Without AO nothing may change: the G-buffer pass writes `color` and an alpha of 1, and the
lighting pass starts from there.

</details>

<details>
<summary>Hint 2: what comes back</summary>

With AO, `imageLoad` gives you a `vec4` whose first three numbers are the emission. So start
from them, add the light from all sides, and hand the fourth number to the function.

</details>

<details>
<summary>Hint 3: which bracket</summary>

Two numbers make the light darker. One of them belongs in front of the whole bracket, and
the other one to a single part in it.

</details>

<details>
<summary>Worked solution: three pieces</summary>

At the end of `GBuffer.frag.glsl`:

```glsl
outColor = deferAmbient ? vec4(min(emissive, vec3(64000.0)), occlusion)
                        : vec4(min(color, vec3(64000.0)), 1.0);
```

In `DeferredLighting.comp.glsl`, before the loop over the lights:

```glsl
vec4 initial = imageLoad(sceneColor, pixel);
vec3 color = initial.rgb;
if (parameters.ambientOcclusion != 0u)
{
    color += evaluateAmbientLightScreenAO(s, N, V, lightHeader.ambient.rgb,
                                         initial.a, frame.ambientMode, ao);
}
```

And the last line of `evaluateSkyAmbientScreenAO`, in `ImageBasedLighting.glsl`:

```glsl
return occlusion * (diffuse * screenAo + reflectance * specularLight);
```

At its end the lighting pass writes an alpha of 1 again. So this use of alpha begins and
ends between two passes. (What the picture calls "material AO" is `occlusion`. The haze in
it comes with later chapters.)

![The opt-in path, from the G-buffer output with emission in scene RGB and material AO in scene alpha, through preparing depth and the G-buffer once, raw then filtered AO, diffuse ambient with screen AO, emission and direct lights, haze applied once and scene alpha restored to one, to the sky, forward glows and post-processing. The four steps from diffuse ambient to the restore are one lighting dispatch, and material AO stays in scene alpha from the G-buffer output until that restore.](images/material-ao-in-scene-alpha.svg)

**The transfer.** Whether something stands in the direction of the mirror, and how far away.
For a rough metal that is a narrow bundle of directions, and not a single one. One number
for all directions together cannot say it.

</details>

### Checkpoint 7: four scenes

Put the three pieces in the place of the finished ones: in
`Shaders/Scene/GBuffer.frag.glsl`, `Shaders/Scene/DeferredLighting.comp.glsl` and
`Shaders/Include/ImageBasedLighting.glsl`. Build, and then:

```powershell
foreach ($room in 'AoContactAmbient', 'AoContactEmissive', 'AoContactSpecular') { Compare-Pictures $rooms\$room.usda --ao-strength 2 --sky environment }
Compare-Pictures Assets\Scenes\ShadowTest.usda --ao-strength 2
Compare-Pictures $rooms\AoContactAmbient.usda --ao 0
```

Five times 0. The rooms are lit by a sky, the fourth scene has a sun with shadows, and the
last line is without AO. (None of them has a picture for its own `occlusion`. If you have
forgotten that one, these numbers do not tell. Compare it with the worked solution.)

<details>
<summary>If they are not all 0</summary>

| Which | What is wrong |
| --- | --- |
| The second and the last | The emission gets lost: the second piece begins with 0, and not with what comes back |
| The first three | `screenAo` stands in front of the whole bracket |
| All but the last | The light from all sides is there twice: the first piece writes `color`, and not `emissive` |
| Only the last | One of the first two pieces does not ask whether AO is on |

</details>

<details>
<summary>What else had to be connected</summary>

This is only for looking up.

- The lighting pass gets four images: the light of the sky, scattered and reflected, at the
  bindings 10 and 11, the table for its reflection at 12, and the visibility at 20.
  `SceneRenderer::SetImageBasedLighting` hands on the first three.
- That table is written once, at the start (Chapter 24, section 7). A compute shader reads
  it now, so the barrier after it names `COMPUTE_SHADER` as well as `FRAGMENT_SHADER`.
  Validation does not notice if it is missing: the table is made in a submit of its own, and
  validation does not look across the wait after it.
- The G-buffer pass has two sets of pipelines, one for each value of `deferAmbient`. The
  views **Normals** and **Mip level**, and those of the G-buffer, always take the one
  without AO.
- With AO on and a strength of 0 the picture can differ a little from the one without AO.
  The light is worked out from the G-buffer then, whose numbers are rounded.

</details>

---

## 6. Who Waits For Whom

In a frame with AO three compute passes follow the G-buffer pass: `Generate`, `Filter` and
the lighting.

**Work it out:**

1. All three read the depth image. How many barriers does it need before them, and between them?
2. `Generate` writes the image `raw`, and `Filter` reads it. `Filter` writes `filtered`, and
   the lighting reads it. In the last frame the lighting has read one of the two. Which
   barriers do they need in this frame?
3. AO is off, and the lighting does not read the visibility. Must its image be there all the
   same? And what should be in it?
4. The visibility is one number from 0 to 1. One byte would do. The program takes four,
   `VK_FORMAT_R32_SFLOAT`. Why?

<details>
<summary>Check your answers</summary>

1. One, before the first of them. `DeferredShading::PrepareLightingInputs` makes it,
   together with those for the G-buffer. If each pass made its own, the second one would
   claim a layout that the image no longer has. (After the lighting comes the way back to
   the depth test, as in Chapter 22.)
2. Four. Both go to `GENERAL` at first, and that barrier waits for the reads of the last
   frame. After `Generate` one makes `raw` readable, and after `Filter` one does it for
   `filtered`.
3. Yes. The shader names it, so there must be an image in the set, in the right layout.
   After each change of size both are filled with 1.
4. A compute shader can write `R32_SFLOAT` on every graphics card. For a format of one byte
   it would need a feature that not every card has (Chapter 20, section 4).

</details>

---

## 7. What It Costs

### Checkpoint 8: which one is slower?

**Predict:** for each pixel, `Generate` reads 62 texels and `Filter` 77. Which of the two
takes longer? Build `SandboxGame` in Release, and then:

```powershell
.\Build\Artifacts\Release\SandboxGame\SandboxGame.exe --demo USD --scene CornellBox.usda --render-path deferred --msaa 1 --sky environment --ao 1 --present immediate --frames 240 --benchmark Build\ao.csv
Import-Csv Build\ao.csv | Measure-Object gpu_ao_generate_ms, gpu_ao_filter_ms -Average | Select-Object Property, Average
```

<details>
<summary>What came out, and why</summary>

With 1280 × 720 pixels, in milliseconds:

| | `Generate` | `Filter` |
| --- | --- | --- |
| RTX 4060 Laptop | 0.7 | 0.17 |
| Radeon 890M | 0.85 | 0.16 |

`Filter` reads more, and is four to five times as fast. Its texels lie side by side, so most
of them are in the cache already. This room is only half a metre wide. So with a radius of
0.6 m the 24 samples of `Generate` are spread over nearly the whole picture, and almost
every one of them has to come from the memory. You can test that. Start it once more,
without `--frames`, `--benchmark` and their numbers. In the panel **Rendering** there is a
line with both times. Drag **AO radius (m)** from 0.6 down to 0.05, and watch the first one.

</details>

**Work it out:** how much memory do the two images take, at 1280 × 720 and at 1920 × 1080?

<details>
<summary>Check your answer</summary>

Two images with 4 bytes for each pixel: 7.4 MB and 16.6 MB. (The panel says 7.03 MiB for the
first, because a MiB is 1024 · 1024 bytes.) They are made for the size of the window,
whether AO is on or not.

</details>

<a id="why-the-horizon-transfer-is-separate"></a>

**Work it out:** choose **Forward**, or **4x** for **Samples per pixel**. The panel says
that AO is not available there. What is missing on the forward path? And why is one
visibility for each pixel not enough with four samples?

<details>
<summary>Check your answers</summary>

On the forward path a surface gets its light while it is being drawn, and at that moment the
depth image is not finished. You would have to draw all depths once before.

With four samples a pixel at an edge has pieces of two surfaces, each with a depth and a
normal of its own (Chapter 22, section 9). The corner of the one says nothing about the
other.

The island of the later chapters has both problems. So it has no AO. It would need all
depths before the light, a rule which of the four depths of a pixel counts, and an answer
for leaves, which are thin, full of holes, and move in the wind. All of that costs time,
too.

</details>

---

## Exit check

- [ ] `Compare-Pictures` prints 0 for all rooms.
- [ ] Change the size of the window, minimize it and bring it back, choose another demo and
      return, with AO on. The strips are there each time, and validation says nothing.
- [ ] Choose **Forward**, and then **Deferred** again. Without AO the picture is the old
      one, and with it the strips are back.
- [ ] Look at `ShadowTest.usda`, and at `SkyTest.usda` with `--sky environment`, with AO off
      and on. The pillars, the ball and the box stand more firmly on the ground, above all
      in the shade.

## If Something Goes Wrong

| Symptom | Cause |
| --- | --- |
| The program ends at once, and says `Screen-space AO currently requires --render-path deferred --msaa 1` | One of the two switches is missing |
| `running scripts is disabled on this system` | Type `Set-ExecutionPolicy -Scope Process RemoteSigned`, and answer with `y`. It holds for this window only |
| The program ends at once, and says `Invalid graphics controls` | `--ao-strength` goes only up to 2. The slider goes to 4 |
| `Compare-Pictures` prints an error in place of a number | One of the two programs has not saved a picture. Start it by hand, and read what it says |
| `Compare-Pictures` prints 0 although you have broken something | The build has not finished, or you have built Release |
| The panel says that AO is suppressed | Choose **Lit** in **Rendering**, and **Lit** in the panel **USD viewer**, too |

Back where you branched: [25 — Grass I: Blades](25-Grass-Blades.md) in number
order, or [28 — Clouds](28-Clouds.md) on the renderer route. The other
refinements: [49 — Bloom and Color Grading](49-Bloom-And-Color-Grading.md) and
[51 — Atmosphere and Aerial Perspective](51-Atmosphere-And-Aerial-Perspective.md).
Or the [routes](../VulkanTutorial.md#routes).
