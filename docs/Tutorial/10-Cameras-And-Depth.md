# 10 — Cameras and Depth

**Goal:** orbit around a field of cubes, with near cubes hiding far ones; then
fly through it with mouse and keyboard, tuned from an ImGui panel.

### Checkpoint route

You run the program at seven checkpoints, always in one demo, Cubes. The first is
after section 4, with a single cube.

| Checkpoint | What you write | What you run |
| --- | --- | --- |
| 1, end of section 4 | A camera's two matrices, and a demo that draws one cube | A cube, seen by a fixed camera |
| 2, end of section 6 | The orbit controller | The same cube, turned with the mouse |
| 3, end of section 7 | The per-frame buffer | The same picture |
| [4, end of section 8](#cameras-cube-field-checkpoint) | A field of cubes | 225 turning boxes, not drawn right yet |
| [5, end of section 9](#cameras-depth-checkpoint) | The depth buffer | The same field, right from every side |
| 6, end of section 11 | The fly controller | Flying through the field |
| [7, end of section 12](#cameras-fly-checkpoint) | Both controllers, and the Camera panel | Switching between them |

**ROADMAP:** step 11.

**Module:** a new module, `Scene` (`Source/PillowFort/Scene/`, namespace
`pf::scene`), for the camera, its transform, and the controllers that move it.
Nothing in it calls Vulkan. `VulkanGraphics` (`pf::vulkan_graphics`) gains the
per-frame buffer (`FrameBindings`) and the depth target. The demo is
`Source/PillowFort/Demos/Cubes/` (`pf::demos::cubes`). Small additions to
`Window`, `Demos/Demo.h`, and `SandboxGame/Main.cpp`.

**Prerequisites:** Chapter 9, built and running. It also uses, from earlier:

- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer):
  the three barrier questions, and `transitionImage`'s `aspect` argument.
- [Chapter 5, section 1](05-First-Frame.md#1-recording-the-frame): load and
  store ops.
- Chapter 6, sections [2](06-Shaders-And-Pipelines.md#2-the-triangle-shaders)
  and [8](06-Shaders-And-Pipelines.md#8-when-the-second-pipeline-arrives): clip
  space, and `GraphicsPipelineDesc`'s depth fields.
- [Chapter 7, section 4](07-ImGui.md#4-input-forwarding-and-why-the-roadmap-is-right):
  the `WantCapture*` filter.
- Chapter 8, sections
  [2](08-Resources-And-Descriptors.md#2-a-buffer-end-to-end)–[8](08-Resources-And-Descriptors.md#8-one-layout-two-languages):
  mapped buffers, the scene target and its resize path, push constants,
  descriptor sets, and `SharedShaderTypes.h` with the `std140` rules.
- [Chapter 9, section 8](09-Demo-Harness.md#8-the-second-demo): your gradient
  demo. The Cubes demo starts as a copy of it.

Vectors, matrix products and the idea of an inverse are assumed. Where a passage
only refreshes them, it is folded and says so.

Checkpoints 1, 2, 3, 6 and 7 add files, so rerun `GenerateProjects.bat` before you
build there.

---

<a id="cameras-seeing-in-3d"></a>

# Part 1 — Seeing in 3D (sections 1–9)

## 1. Four spaces, and the one you already know

Chapter 6's triangle wrote its corners directly in **clip space**, the space of
the vertex shader's `gl_Position`. With `w = 1` those numbers were also the
coordinates after the GPU's divide: X from −1 at the window's left edge to 1 at
the right, **Y from −1 at the top to 1 at the bottom**, and depth from 0 at the
near plane to 1 at the far plane. A 3D scene puts three more spaces in front of
it, and a matrix between each one and the next:

![The chain of spaces from local (object) space through world, view and clip space to the framebuffer. The model, view and projection matrices are computed on the CPU; the divide by w and the viewport are done by the GPU.](images/from-local-space-to-pixels.svg)

World space is right-handed, with +Y up and one unit per metre. View space is
the camera's own: the camera sits at the origin and looks down its −Z. The three
matrices are `glm::mat4`s that this chapter computes on the CPU. Only the last
arrow is not yours: the GPU does that one, after your vertex shader has applied the
matrices in one line:

```glsl
gl_Position = frame.viewProjection * model * vec4(localPosition, 1.0);
```

`viewProjection` is the projection times the view, multiplied once per frame on
the CPU instead of once per vertex on the GPU.

Three facts about these matrices are used in every section that follows:

1. A matrix's columns say where the axes point, and column 3 where the origin
   lands. GLM indexes a matrix `m[column][row]`, so `glm::vec3(m[3])` reads that
   origin.
2. A position has `w = 1` and picks up the translation. A direction has `w = 0`
   and skips it.
3. Factors act from right to left. `A * B * p` applies `B` first, so in the
   shader's line the model matrix acts first, then the view, then the
   projection.

**Check that they are fresh.** An object is turned 90° about +Y,
counter-clockwise seen from above, and then moved 5 m along +X. Where does its
own point `(1, 0, 0)` land in the world? And where would it land if the object
were moved first and turned afterwards?

<details>
<summary>Check your answer</summary>

At `(5, 0, -1)`: the turn swings +X round to −Z, then the move adds 5 along X.
The other way round, the move gives `(6, 0, 0)`, and the turn, which is about the
*world's* origin, swings that to `(0, 0, -6)`. If this took more than a minute,
the refresher below is for you.

</details>

<details>
<summary>Refresher: what a matrix does to a point</summary>

A `glm::mat4` is sixteen numbers in four columns of four. Multiplying it by a
point `(x, y, z, w)` is easiest to read column by column:

```text
M · (x, y, z, w)  =  x · column0  +  y · column1  +  z · column2  +  w · column3
```

The object above, turned a quarter about +Y and then moved 5 m along +X, has
this matrix:

```text
          column0   column1   column2   column3
   x   [     0         0         1         5     ]
   y   [     0         1         0         0     ]
   z   [    -1         0         0         0     ]
   w   [     0         0         0         1     ]
```

Read each column as an answer:

- **Column 0, `(0, 0, -1)`**: where the object's own +X axis points. A quarter
  turn about +Y swings +X round to −Z.
- **Column 1, `(0, 1, 0)`**: where its +Y points. It turned about Y, so that is
  unchanged.
- **Column 2, `(1, 0, 0)`**: where its +Z points.
- **Column 3, `(5, 0, 0)`**: where its origin lands.

The fourth coordinate tells positions from directions:

- **A point** one metre along the object's +X is `(1, 0, 0, 1)`. It gives
  `1 · column0 + 1 · column3 = (0, 0, -1, 0) + (5, 0, 0, 1) = (5, 0, -1, 1)`:
  turned to −Z, then moved 5 m along X.
- **A direction**, "the object's +X", is `(1, 0, 0, 0)`. It gives
  `1 · column0 = (0, 0, -1, 0)`: turned, but not moved.

`A * B * p` means `A * (B * p)`: the matrix next to the point acts first. Call
the quarter turn `R` and the move `T`. The matrix above is `T * R`: `R` turns
the point to `(0, 0, -1)`, then `T` moves it to `(5, 0, -1)`. `R * T` is a
different object, and gives the `(0, 0, -6)` of the question.

</details>

> **Jump:** Until now every position in the tutorial was in one space, the one
> the GPU wants. From here on a vector means nothing without its space: a normal
> in local space is not a normal in world space, and a value from a depth buffer
> is not metres. When a 3D picture is wrong, first ask which space each vector
> in the failing line is in. The drawing above is the answer key.

---

## 2. The projection, built by hand

A perspective camera sees a pyramid with its tip at the eye. Things look smaller
the farther away they are: a point at distance `d` in front of the camera, so at
view-space `z = -d`, lands on screen at its `x` and `y` *divided by* `d`. A
matrix cannot divide. That is what clip space's fourth coordinate is for: the
matrix puts `d` into `w`, and after the vertex shader the GPU divides `x`, `y`
and `z` by `w`.

<a id="ch10-projection"></a>

### Attempt CH10-projection: find the matrix from what it has to do

Take `n` and `f` for the distances of the near and far planes,
`t = tan(fovY / 2)`, and `a = width / height`. At distance `d` the view's top
edge is at `y = d·t` and its right edge at `x = d·a·t`. Find the sixteen numbers
of the projection. Each output is one row, multiplied term by term with
`(x, y, z, 1)` and summed, so work row by row:

1. `w_clip` is the distance in front of the camera.
2. After the divide, the right edge of the view lands on the right edge of the
   window, and the top edge on the top. Vulkan's Y points down.
3. After the divide, depth is 0 at `d = n` and 1 at `d = f`. Try
   `z_clip = A·z + B`, and solve for `A` and `B`.
4. No other entry is needed: the rest are 0.

`glm::perspective(fovY, aspect, near, far)` builds this matrix for you, with depth
in `[0, 1]` because `premake5.lua` defines `GLM_FORCE_DEPTH_ZERO_TO_ONE`. But GLM
keeps OpenGL's +Y up in clip space. Which one of your entries does it get wrong
for Vulkan?

**Acceptance:** With a 90° field of view, a square window, `n = 1` and `f = 2`,
your matrix sends the view-space point `(0.5, 1, -2)` to `(0.25, -0.5, 1)` after
the divide.

**Transfer:** Double the aspect ratio, and leave `t`, `n`, `f` and the point as
they are. Predict the point's new `x` and depth on screen before you multiply.

<details>
<summary>Hint 1: the last row</summary>

`w_clip = d`, and `d = -z`. Which row, multiplied with `(x, y, z, 1)`, gives `-z`?

</details>

<details>
<summary>Hint 2: the first two rows</summary>

A point on the top edge has `y = d·t`, and must give −1 after the divide by `d`.
So what multiplies `y`? The right edge works the same way, with `a·t` and +1.

</details>

<details>
<summary>Hint 3: two equations for depth</summary>

At `d = n`, `z = -n` and `w = n`: `(-A·n + B) / n = 0`. At `d = f`:
`(-A·f + B) / f = 1`. The first gives `B = A·n`; put that into the second.

</details>

<details>
<summary>Worked solution: the matrix</summary>

```text
              column 0     column 1    column 2         column 3
row 0  x:  [  1/(a·t)        0            0                0          ]
row 1  y:  [    0         -1/t            0                0          ]
row 2  z:  [    0            0         f/(n-f)        f·n/(n-f)       ]
row 3  w:  [    0            0           -1                0          ]
```

GLM indexes `[column][row]`, so `[2][3]` is column 2, row 3: the `z` input, into
the `w` output.

- **`[2][3] = -1`** is the divide: `w = -z`, the distance.
- **`[0][0]` and `[1][1]`** put the edges of the view on ±1. `x` also divides by
  the aspect ratio, so a square stays square in a wide window.
- **`[2][2]` and `[3][2]`** are `A` and `B`. Together they give
  `z_clip = f·(d-n)/(f-n)`, and dividing by `d` gives depth
  `f/(f-n) · (1 - n/d)`: exactly 0 at `n` and exactly 1 at `f`. Without
  `GLM_FORCE_DEPTH_ZERO_TO_ONE`, GLM would write OpenGL's `[-1, 1]`, and Vulkan
  would clip away everything below 0.
- **The minus sign on `[1][1]`** is Vulkan's, and the one thing GLM does not
  write.

The point of the acceptance test, worked through. A 90° field of view gives
`t = 1`, a square window `a = 1`, and the point is half a metre right, one up and
two ahead:

```text
x_clip = 1 · 0.5                 =  0.5
y_clip = -1 · 1                  = -1
z_clip = 2/(1-2) · (-2) - 2·1/1  =  4 - 2 = 2
w_clip = -(-2)                   =  2

after the divide by w:  (0.25, -0.5, 1.0)
```

A quarter of the way from the centre to the right edge, halfway from the centre
to the top (Y down, so up is negative), and depth 1, because the point is on the
far plane.

For the transfer: `x` is halved, to 0.125. Depth is unchanged, because row 2
does not contain the aspect ratio.

</details>

**Flip exactly once, here.** Nothing else in the engine flips Y, not the
viewport and not a shader. Two flips cancel: the image is upside down again, and
because a mirror also reverses every triangle's winding, meshes come out inside
out (Chapter 11). The projection is the place, because every camera's image goes
through it.

**Predict:** with `n = 1` and `f = 2` again, what depth does a point straight
ahead at `d = 1.5` get, halfway between the two planes?

<details>
<summary>Check your prediction</summary>

`z_clip = 3 - 2 = 1` and `w = 1.5`, so depth **0.67**, not 0.5. Depth is not
spread evenly over distance. Section 9 asks what that costs.

</details>

<details>
<summary>The repository's older camera builds the same matrix</summary>

`VulkanGraphics/Camera/Camera.cpp`, which came with the repository from Gary
Herron's course code, writes this matrix by hand (`ry` is `t`, `rx = ry * aspect`,
and `front` and `back` are `n` and `f`):

```cpp
P[0][0] = 1.0f/rx;                         // 1/(a·t)
P[1][1] = -1.0f/ry;                        // -1/t: Vulkan's Y down
P[2][2] = -back/(back-front);              // f/(n-f)
P[3][2] = -(front*back)/(back-front);      // -f·n/(f-n)
P[2][3] = -1;                              // w = -z
P[3][3] = 0;                               // the one zero it writes
```

It starts from `glm::mat4 P;`, which GLM leaves uninitialized unless
`GLM_FORCE_CTOR_INIT` is defined, so the other ten entries are whatever was in
memory. Start a hand-built matrix from `glm::mat4 P(0.0f)`.

</details>

---

## 3. Where a thing is: `Transform`

Before a camera can have a position, something has to hold one. A `Transform` is
a translation, a rotation, and a scale, kept apart.

**Three parts, and not a `glm::mat4`,** because nearly everything that *changes*
a transform wants the parts: a controller turns the camera without moving it, an
inspector edits the scale (Chapter 12), an importer reads them from a file
(Chapter 14). The GPU wants a matrix, and `Matrix()` makes one on demand.

**A quaternion, and not three angles.** Angles are how people think about an
orientation, but a poor way to *store* one. Three Euler angles have orientations
where two of the axes line up and a degree of freedom disappears (gimbal lock),
and there are twelve conventions for which axis turns first. A unit quaternion
has neither problem. Its four numbers are not readable, so the controllers in
section 6 work in yaw and pitch, and convert.

> **Using a quaternion without its math.** Treat `glm::quat` as a box holding
> one orientation; you never read or write its four numbers.
> `glm::angleAxis(angle, axis)` builds one: a turn of `angle` radians about the
> unit vector `axis`. `q * v` turns the vector `v` by it. `q1 * q2` is the
> orientation that turns by `q2` first, then by `q1`: right to left, like
> matrices. `glm::identity<glm::quat>()` is the turn that turns nothing (GLM leaves a
> `glm::quat` without a value uninitialized),
> `glm::mat4_cast(q)` gives a turn as a matrix, and `glm::normalize(q)` repairs the
> drift that many small multiplications cause. All of it comes with
> `<glm/gtc/quaternion.hpp>`.

**Set up the struct: `Transform`**, in `Source/PillowFort/Scene/Transform.h` and `.cpp`,
`namespace pf::scene`. Its three parts are `translation`, `rotation` and `scale`, in
this order. A new `Transform` leaves every point where it is. Give the members their
defaults and write no constructor, because later code fills it as
`Transform{ .rotation = … }`. It answers two questions:

- `Matrix()` gives the matrix that takes a point from the object's own space to the
  world. The object is stretched along its own axes, and turns on the spot. In which
  order do the three act? Besides `glm::mat4_cast` you need `glm::translate` and
  `glm::scale`, from `<glm/gtc/matrix_transform.hpp>`. Both take a matrix to start from,
  here `glm::mat4(1.0f)`, and a vector.
- `Forward()`, `Right()` and `Up()` say where the object's own axes point, as
  directions in the world. A camera looks down its −Z, so which vector does `Forward`
  turn?

<details>
<summary>One way to set it up: <code>Transform.h</code> and <code>Transform.cpp</code></summary>

```cpp
// Source/PillowFort/Scene/Transform.h
#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace pf::scene {

struct Transform
{
    glm::vec3 translation{ 0.0f };
    glm::quat rotation = glm::identity<glm::quat>();   // unit length, or it is not a rotation
    glm::vec3 scale{ 1.0f };

    glm::mat4 Matrix() const;    // translate * rotate * scale: scale first, translate last

    // The rotated axes. A camera looks down its -Z, so Forward is where it looks.
    glm::vec3 Forward() const { return rotation * glm::vec3(0.0f, 0.0f, -1.0f); }
    glm::vec3 Right() const   { return rotation * glm::vec3(1.0f, 0.0f, 0.0f); }
    glm::vec3 Up() const      { return rotation * glm::vec3(0.0f, 1.0f, 0.0f); }
};
```

```cpp
} // namespace pf::scene
```

(Section 6 adds two functions between the struct and the closing brace.)

`Transform.cpp` includes `Transform.h`, and `<glm/gtc/matrix_transform.hpp>` for
`glm::translate` and `glm::scale`:

```cpp
glm::mat4 Transform::Matrix() const
{
    // Read right to left: a point is scaled, then rotated, then moved.
    return glm::translate(glm::mat4(1.0f), translation)
         * glm::mat4_cast(rotation)
         * glm::scale(glm::mat4(1.0f), scale);
}
```

Scaling after rotating would stretch the object along the *world's* axes instead
of its own, and rotating after translating would swing it round the world's
origin, section 1's second answer.

</details>

---

## 4. Where the camera is: the view matrix

**Set up the struct: `Camera`**, in `Source/PillowFort/Scene/Camera.h`. A camera is a
lens and a position. The lens is section 2's projection, which three numbers describe:
`verticalFov`, in radians like every angle in GLM, `nearPlane` and `farPlane`. Start
with 60 degrees, 0.1 m and 500 m. The position is a `Transform`, `transform`,
which in this chapter the camera owns. It has one function, `Projection`. Beside the
struct stands a free one, `viewMatrix(cameraWorld)`, which makes the view matrix out
of the camera's world matrix.

Section 2 needed a fourth number, the aspect ratio. Is it a member of the camera, or
an argument of `Projection`? And which value must `nearPlane` never have?

<details>
<summary>One way to set it up: <code>Camera.h</code></summary>

```cpp
// Source/PillowFort/Scene/Camera.h
#pragma once

#include "PillowFort/Scene/Transform.h"

#include <glm/glm.hpp>

namespace pf::scene {

struct Camera
{
    float     verticalFov = glm::radians(60.0f);   // the whole vertical angle, in radians
    float     nearPlane   = 0.1f;                  // metres; must be > 0
    float     farPlane    = 500.0f;                // metres
    Transform transform;                           // where it is. Chapter 12 moves this onto a node.

    // View space to Vulkan's clip space: Y down, depth [0, 1]. aspect is width / height.
    glm::mat4 Projection(float aspect) const;
};

// World space to view space, from the camera's world matrix. Uses only its
// rigid part - position and orientation - so a scaled camera, or one under a
// scaled parent (Chapter 14's imports), still has a view measured in metres.
glm::mat4 viewMatrix(const glm::mat4& cameraWorld);

} // namespace pf::scene
```

- **An argument**, because the aspect ratio belongs to the image being drawn: it
  changes with the window, and one camera can draw into targets of different shapes.
- **Never 0.** At 0, section 2's formula gives every point depth 1.
- `verticalFov` is the whole vertical angle. The horizontal one follows from the
  aspect ratio, so a wider window shows more to the sides.

</details>

`Camera.cpp` includes `Camera.h` and `<glm/gtc/matrix_transform.hpp>`, and holds
the two functions.

**Write `Camera::Projection`.** `glm::perspective` does nearly all of it, and
section 2 found the entry it leaves to you.

<details>
<summary>Check your function</summary>

```cpp
glm::mat4 Camera::Projection(float aspect) const
{
    // Right-handed, depth [0, 1]: premake defines GLM_FORCE_DEPTH_ZERO_TO_ONE for
    // every file, so this is glm::perspectiveRH_ZO.
    glm::mat4 projection = glm::perspective(verticalFov, aspect, nearPlane, farPlane);

    // GLM writes OpenGL's +Y up. Vulkan's clip space has +Y down. This is the one
    // place in the engine that flips Y - section 2.
    projection[1][1] = -projection[1][1];
    return projection;
}
```

</details>

**The view matrix is the inverse of the camera's world transform.** That
transform takes a point from the camera's own space to the world. The view does
the opposite: it takes a world point and says where it is relative to the
camera. For a camera at `(0, 0, 5)` that is not turned, the view moves the whole
world by `(0, 0, -5)`: the world's origin lands five metres in front of the lens,
which looks down −Z.

**Write `viewMatrix`.** `glm::lookAt(eye, center, up)` builds that inverse from a
description: where the camera is, a point it looks at, and which way is up.
Section 1 said what a matrix's columns mean. Where in `cameraWorld` do you find
the eye, the direction the camera looks in, and its up? And why not simply call
`glm::inverse(cameraWorld)`? Think of a camera under a parent that is scaled by 2.

<details>
<summary>Check your function</summary>

```cpp
glm::mat4 viewMatrix(const glm::mat4& cameraWorld)
{
    // The camera's position and axes, read straight out of its world matrix:
    // column 3 is where it is, column 2 its +Z (it looks down -Z), column 1 its +Y.
    const glm::vec3 eye     = glm::vec3(cameraWorld[3]);
    const glm::vec3 forward = -glm::normalize(glm::vec3(cameraWorld[2]));
    const glm::vec3 up      = glm::normalize(glm::vec3(cameraWorld[1]));

    // lookAt builds the inverse of a rigid transform from exactly these, and
    // re-orthonormalizes them on the way, so no scale or shear gets through.
    return glm::lookAt(eye, eye + forward, up);
}
```

The eye is column 3, the way it looks is minus column 2, and up is column 1.
`glm::inverse(cameraWorld)` would give the same matrix as long as there is no scale.
With one, it would divide every view-space distance by it, and the near plane and the
depth buffer would no longer be in metres. `lookAt` uses only the *directions* of the
two columns, whatever their length, so no scale gets through.

</details>

### One cube

Two matrices are ready, and one cube is enough to see whether they are right.
Its corners need no buffer: like Chapter 6's triangle, they come from
`gl_VertexIndex`. Each cube's matrix and color go in a push constant, 80 bytes
of the 128. `SharedShaderTypes.h` needs one more alias for that, after
`using vec4`:

```c
using mat4 = glm::mat4;   /* Chapter 10: column-major, 64 bytes, as GLSL's mat4 */
```

**This is `Shaders/Cubes/CubesTypes.h`:**

```c
/* Shaders/Cubes/CubesTypes.h - one cube's push constants, in both languages. */
#ifndef PF_CUBES_TYPES_H
#define PF_CUBES_TYPES_H

#include "SharedShaderTypes.h"   /* the mat4 and vec4 aliases on the C++ side */

#ifdef __cplusplus
    namespace pf::demos::cubes {
    using shared::mat4;
    using shared::vec4;
#endif

struct CubeDraw
{
    mat4 model;   /*  0  this cube's local -> world */
    vec4 color;   /* 64  linear rgb; a unused */
};

#ifdef __cplusplus
    static_assert(sizeof(CubeDraw) == 80, "CubeDraw layout drifted.");
    }
#endif

#endif
```

**This is `Shaders/Cubes/Cube.vert.glsl`.** A cube has six faces of two
triangles, 36 vertices. The shader does not list them: it describes each face by
its normal and two axes across it, and builds the corners from those:

```glsl
// Shaders/Cubes/Cube.vert.glsl - a unit cube from gl_VertexIndex alone: draw 36 vertices.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "CubesTypes.h"      // CubeDraw

layout(push_constant) uniform CubeBlock
{
    CubeDraw cube;
};

layout(location = 0) out vec3 faceColor;

// One face per row: its outward normal, and two axes across it with
// cross(u, v) == normal, so walking the corners -u-v, +u-v, +u+v, -u+v goes
// counter-clockwise seen from outside. Chapter 11 says why that matters.
const vec3 faceNormal[6] = vec3[](vec3( 1, 0, 0), vec3(-1, 0, 0), vec3(0,  1, 0),
                                  vec3( 0,-1, 0), vec3( 0, 0, 1), vec3(0,  0,-1));
const vec3 faceU[6]      = vec3[](vec3( 0, 0,-1), vec3( 0, 0, 1), vec3(1,  0, 0),
                                  vec3( 1, 0, 0), vec3( 1, 0, 0), vec3(-1, 0, 0));
const vec3 faceV[6]      = vec3[](vec3( 0, 1, 0), vec3( 0, 1, 0), vec3(0,  0,-1),
                                  vec3( 0, 0, 1), vec3( 0, 1, 0), vec3(0,  1, 0));

// Two triangles per face, as corner signs along (u, v): (0,1,2) and (0,2,3).
const vec2 corner[6] = vec2[](vec2(-1,-1), vec2( 1,-1), vec2( 1, 1),
                              vec2(-1,-1), vec2( 1, 1), vec2(-1, 1));

// Not lighting - Chapter 11 has the light. A fixed brightness per face, so the
// faces of one cube can be told apart and its edges read clearly.
const float faceShade[6] = float[](0.80, 0.55, 1.00, 0.35, 0.90, 0.65);

void main()
{
    int  face = gl_VertexIndex / 6;
    vec2 c    = corner[gl_VertexIndex % 6];

    // Half a unit out along the normal, and half a unit across in each direction.
    vec3 localPosition = 0.5 * (faceNormal[face] + c.x * faceU[face] + c.y * faceV[face]);

    gl_Position = cube.model * vec4(localPosition, 1.0);   // for now, model holds the camera too
    faceColor   = cube.color.rgb * faceShade[face];
}
```

`faceShade` is not lighting. It is a fixed brightness per face, so that you can
tell the faces apart. **And `Cube.frag.glsl`:**

```glsl
// Shaders/Cubes/Cube.frag.glsl
#version 450

layout(location = 0) in  vec3 faceColor;
layout(location = 0) out vec4 outColor;

void main()
{
    outColor = vec4(faceColor, 1.0);   // linear; the composite pass encodes (Chapter 08)
}
```

<a id="ch10-one-cube"></a>

### Attempt CH10-one-cube: put one cube in front of the camera

Start the Cubes demo from your gradient, as Chapter 9 says every demo starts:
copy `Demos/Gradient/` to `Demos/Cubes/`, rename, and register it in `main` after
the gradient. (`Shaders/Cubes/` is complete already.) The class is
`pf::demos::cubes::CubesDemo`, its name "Cubes". It needs no panel yet.

- It owns a `scene::Camera`. The constructor puts it at `(0, 0, 3)`. A new
  `Transform` is not turned, so where does that camera look?
- `Setup` builds one pipeline from the two cube shaders, with `CubeDraw` as the
  vertex stage's push constant.
- `Record` clears to a dark color, takes the aspect ratio from the target's
  extent, and pushes `projection * view * model` in `CubeDraw::model`. (Section 7
  moves the camera's part out of the push constant.) The cube's own `Transform`
  is turned 30° about +X.
- Draw only the two faces this camera sees, the front (+Z) and the top (+Y). The
  shader takes its face from `gl_VertexIndex / 6`, and `vkCmdDraw`'s fourth
  argument is the first vertex. Which two draws are those?

Before you run it, sketch what you expect: which of the two faces is on top,
which is brighter, and which edge of the top face is longer?

**Acceptance:** `--demo Cubes` shows what you sketched, and resizing the window
does not stretch it. Moving the camera to `(1, 0, 3)` moves the cube to the left.

**Transfer:** Now draw all 36 vertices with one call,
`vkCmdDraw(commandBuffer, 36, 1, 0, 0)`. The faces are drawn in the order of the
shader's rows: +X, −X, +Y, −Y, +Z, −Z. Nothing hides anything yet. Which face do
you expect to see where? Run it, and leave it that way.

<details>
<summary>Hint 1: what stays of the gradient</summary>

`Setup` keeps its shape: one push-constant range, now for the vertex stage and
`sizeof(CubeDraw)`, one layout, one pipeline with both formats from the context.
`Resize`, `Teardown` and the scene pass stay. `Update` has nothing to do.

</details>

<details>
<summary>Hint 2: the matrix</summary>

`m_camera.Projection(aspect) * scene::viewMatrix(m_camera.transform.Matrix())`,
times the cube's `Transform::Matrix()`. The turn is
`glm::angleAxis(glm::radians(30.0f), glm::vec3(1.0f, 0.0f, 0.0f))`.

</details>

<details>
<summary>Hint 3: the two draws</summary>

+Z is row 4 of the shader's tables, so its six vertices start at 24. +Y is row
2. Both draws take 6 vertices and use the same push constant.

</details>

<details>
<summary>Worked solution: the Cubes demo with one cube</summary>

```cpp
// Source/PillowFort/Demos/Cubes/CubesDemo.h, with one cube. Section 8 grows it.
#pragma once

#include "PillowFort/Demos/Demo.h"
#include "PillowFort/Scene/Camera.h"

namespace pf::demos::cubes {

class CubesDemo final : public Demo
{
public:
    CubesDemo();   // CPU only: puts the camera somewhere useful

    const char*          Name() const override { return "Cubes"; }
    InitializationResult Setup(const DemoContext& context) override;
    InitializationResult Resize(const vulkan_graphics::SceneTargets& targets) override;
    void                 Update(const FrameInput& input) override;
    InitializationResult Record(const RecordContext& frame) override;
    void                 Teardown() override;

private:
    DemoContext      m_context;
    VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
    VkPipeline       m_pipeline       = VK_NULL_HANDLE;

    scene::Camera    m_camera;   // CPU state: survives Teardown
};

} // namespace pf::demos::cubes
```

```cpp
// Source/PillowFort/Demos/Cubes/CubesDemo.cpp, with one cube.
#include "PillowFort/Demos/Cubes/CubesDemo.h"

#include "PillowFort/Scene/Transform.h"
#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"

#include "Cubes/CubesTypes.h"

namespace pf::demos::cubes {

CubesDemo::CubesDemo()
{
    // Not turned, so it looks down -Z: at the origin, three metres ahead.
    m_camera.transform.translation = glm::vec3(0.0f, 0.0f, 3.0f);
}

InitializationResult CubesDemo::Setup(const DemoContext& context)
{
    m_context = context;   // first, so Teardown works however far this gets

    const VkPushConstantRange pushRange{
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
        .offset     = 0,
        .size       = sizeof(CubeDraw),
    };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 0,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    VkPipelineLayout createdPipelineLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &layoutInfo, nullptr, &createdPipelineLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the cube.");
    }
    m_pipelineLayout = createdPipelineLayout;

    const vulkan_graphics::GraphicsPipelineDesc cube{
        .vertexShader   = "Cubes/Cube.vert.spv",
        .fragmentShader = "Cubes/Cube.frag.spv",
        .colorFormats   = { &m_context.formats.color, 1 },
        .depthFormat    = m_context.formats.depth,
        .layout         = m_pipelineLayout,
    };
    m_pipeline = vulkan_graphics::createGraphicsPipeline(m_context.vulkan.device, m_context.pipelineCache, cube);
    if (m_pipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the cube pipeline failed.");
    }
    return InitializationResult::success();
}

InitializationResult CubesDemo::Resize(const vulkan_graphics::SceneTargets& /*targets*/)
{
    return InitializationResult::success();
}

void CubesDemo::Update(const FrameInput& /*input*/)
{
}

InitializationResult CubesDemo::Record(const RecordContext& frame)
{
    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    const VkExtent2D      extent        = frame.targets.extent;

    const float     aspect         = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    const glm::mat4 viewProjection = m_camera.Projection(aspect) * scene::viewMatrix(m_camera.transform.Matrix());

    const VkClearColorValue clearColor{ { 0.02f, 0.02f, 0.03f, 1.0f } };
    vulkan_graphics::beginScenePass(commandBuffer, frame.targets, &clearColor);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline);

    // Tilted towards the camera, so that it shows its front and its top.
    const scene::Transform placement{
        .rotation = glm::angleAxis(glm::radians(30.0f), glm::vec3(1.0f, 0.0f, 0.0f)),
    };
    const CubeDraw draw{
        .model = viewProjection * placement.Matrix(),   // section 7 takes the camera out of here
        .color = glm::vec4(0.9f, 0.4f, 0.1f, 1.0f),     // linear
    };
    vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT,
                       0, sizeof(CubeDraw), &draw);
    vkCmdDraw(commandBuffer, 6, 1, 24, 0);   // +Z, the front: vertices 24 to 29
    vkCmdDraw(commandBuffer, 6, 1, 12, 0);   // +Y, the top: vertices 12 to 17

    vulkan_graphics::endScenePass(commandBuffer);
    vulkan_graphics::handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}

void CubesDemo::Teardown()
{
    vkDestroyPipeline(m_context.vulkan.device, m_pipeline, nullptr);
    vkDestroyPipelineLayout(m_context.vulkan.device, m_pipelineLayout, nullptr);
    m_pipeline       = VK_NULL_HANDLE;
    m_pipelineLayout = VK_NULL_HANDLE;
}

} // namespace pf::demos::cubes
```

In `main`, after the gradient's line:
`demoList.push_back(std::make_unique<demos::cubes::CubesDemo>());`, with
`#include "PillowFort/Demos/Cubes/CubesDemo.h"` beside the other demos'.

**The sketch.** The top face is above the front one and brighter (1.0 against
0.9). Its lower edge, the one it shares with the front, is the longer one: it is
nearer. If the top is under the front, the projection's Y is flipped twice or not
at all. If nothing is there, the camera looks the wrong way: forward is *minus*
column 2.

**The transfer.** The last face drawn is −Z, the far side of the cube. It lies
over most of the top and the upper part of the front, and the cube looks like an
open box. The order of the draws decides, not the distance. Section 9 repairs
it.

</details>

### Checkpoint 1: one cube

Regenerate, build, and run `SandboxGame --demo Cubes`: first with the two draws,
then with the one that draws everything. (Is the cube behind the Frame panel?
Maximize the window. Chapter 9 says why.)

---

## 5. Input a camera can use

A camera does not move itself; a controller turns input into motion. This chapter
writes two, because they answer different questions: an **orbit** controller for
looking *at* something from all sides, in section 6, and a **fly** controller for
moving *through* a scene, in Part 2.

Everything the first one needs already arrives in Chapter 9's
`FrameInput::events`, after the ImGui filter:

- **the mouse buttons**, as `MouseButton` events with `GLFW_PRESS` or
  `GLFW_RELEASE`;
- **the wheel**, as `Scroll` events whose `y` is the number of notches (fractions,
  on a touchpad);
- **the cursor**, as `CursorPosition` events, whether a button is down or not.

**Before you set up the first controller:** dragging turns the camera by how far the
mouse *moved*, but a `CursorPosition` event only says where it *is*. What does a
controller have to remember between two events? And what should it do with the
first position after the button goes down?

<details>
<summary>Check your answer</summary>

Whether the button is down, and the last position: the movement is the difference
between two positions. The first one after the press is only a reference and moves
nothing. If it counted, it would be measured from wherever the last drag ended, and
the view would jump. So there is a third thing to remember: whether this drag has a
last position yet.

</details>

---

## 6. Turning a camera: yaw, pitch, and the orbit controller

**A controller holds input, never the pose.** The camera's `Transform` is the one
place its position and orientation live. Each frame a controller reads the
transform, applies the input that arrived, and writes it back. If it kept a yaw
and pitch of its own, it would undo whatever else turned the camera in the
meantime: Chapter 12's inspector, a camera from a file, the other controller.

### Yaw and pitch

Both controllers turn the camera the same way: **yaw** about the world's up axis,
**pitch** about the camera's own sideways axis, and no **roll**, so the horizon
stays level. The quaternion has to be converted to those two angles and back.
**This is the rest of `Transform.h`**, between the struct and the end of the
namespace:

```cpp
// An orientation with no roll, as two angles: yaw about world +Y, then pitch
// about the turned X axis. Both camera controllers think in these (section 6).
struct YawPitch
{
    float yaw   = 0.0f;   // radians; 0 looks down -Z, positive turns left
    float pitch = 0.0f;   // radians; positive looks up
};

// Controllers clamp pitch just short of straight up or down: at exactly 90
// degrees "forward" and "up" are the same line, and yaw stops meaning anything.
inline constexpr float MAX_PITCH = glm::radians(89.0f);

YawPitch  yawPitchOf(const glm::quat& rotation);              // any roll is discarded
glm::quat rotationFromYawPitch(const YawPitch& angles);
```

![Two views of the camera's angles. Seen from above, with +Y towards you, yaw 0 looks down -Z and yaw grows turning left, reaching -X at yaw +90 degrees. Seen from the side, pitch is the angle of forward above the yaw direction: forward climbs sin(pitch) and keeps cos(pitch) along the ground.](images/yaw-and-pitch.svg)

With no roll, the forward vector is
`(-cos(pitch)·sin(yaw), sin(pitch), -cos(pitch)·cos(yaw))`. Check that against
the drawing: at yaw 0 and pitch 0 it is `(0, 0, -1)`.

<a id="ch10-yaw-pitch"></a>

### Attempt CH10-yaw-pitch: from a rotation to two angles, and back

Write both functions, in `Transform.cpp`, which gains `<algorithm>` and
`<cmath>`.

- `rotationFromYawPitch` is two `glm::angleAxis` turns multiplied. Yaw is about
  the *world's* +Y, pitch about the *camera's* +X. In which order do they stand?
- `yawPitchOf` turns −Z by the rotation and reads the two angles out of the
  result, with the formula above. Pitch is one arcsine, of a number that rounding
  can push a hair past 1. For yaw, which function covers the whole circle, and
  what do you hand it so that `cos(pitch)` cancels?

**Acceptance:** `yawPitchOf(rotationFromYawPitch(angles))` gives the same angles
back, to a few digits, for all nine pairs of yaw 0, 90° and −170° with pitch 0,
60° and −60°. (With one of the two at 0 it does so even in the wrong order.) A few
lines in the demo's constructor that log them are enough; take them out
afterwards.

**Transfer:** The header's comment says why `MAX_PITCH` stops short of 90°. Which
line of your `yawPitchOf` loses the yaw at exactly 90°, and what would you see?

<details>
<summary>Hint 1: which turn is next to the vector</summary>

The camera pitches about its own X, before anything has turned it. So the pitch
acts first, and stands on the right.

</details>

<details>
<summary>Hint 2: the pitch</summary>

`forward.y` is the sine of the pitch. Rounding can push it a hair past 1, where
`std::asin` returns a NaN, so clamp it to −1 to 1 first.

</details>

<details>
<summary>Hint 3: the yaw</summary>

`std::atan2(a, b)` returns the angle whose tangent is `a / b`, and reads the
quadrant from the two signs. `-forward.x` is `cos(pitch)·sin(yaw)`. What is
`cos(pitch)·cos(yaw)`?

</details>

<details>
<summary>Worked solution: the two conversions</summary>

```cpp
YawPitch yawPitchOf(const glm::quat& rotation)
{
    // Where -Z ends up says everything a no-roll orientation needs: its
    // horizontal heading is the yaw, its height the sine of the pitch.
    const glm::vec3 forward = rotation * glm::vec3(0.0f, 0.0f, -1.0f);
    return YawPitch{
        .yaw   = std::atan2(-forward.x, -forward.z),
        .pitch = std::asin(std::clamp(forward.y, -1.0f, 1.0f)),
    };
}
```

```cpp
glm::quat rotationFromYawPitch(const YawPitch& angles)
{
    // Yaw about the WORLD up, applied last; pitch about the camera's own X,
    // applied first. The other order would tilt the yaw axis with the pitch.
    return glm::angleAxis(angles.yaw,   glm::vec3(0.0f, 1.0f, 0.0f))
         * glm::angleAxis(angles.pitch, glm::vec3(1.0f, 0.0f, 0.0f));
}
```

In the other order, the pitch would be about a *world* X that the yaw had
already turned away from, and the horizon would tilt. The header's comment tells
the same story from the other end: yaw first, then pitch about the X axis that the
yaw has turned.

`cos(pitch)` is never negative, so it cancels in `atan2` and leaves
`sin(yaw) / cos(yaw)`. A rotation *with* a roll comes back without it.

For the transfer: looking straight up, forward is `(0, 1, 0)`, and
`atan2(0, 0)` has no meaningful answer. The yaw is lost, and the view snaps
round. One degree short of it, the horizontal part is small but still there.

</details>

### The orbit controller

The camera sits on a sphere around a target and always looks at it. Dragging
with the left mouse button moves it round the sphere, and scrolling changes the
sphere's radius.

**Set up the class: `OrbitController`**, in
`Source/PillowFort/Scene/OrbitController.h` and `.cpp`. Many events arrive in a frame,
or none, and the camera needs one pose. So it has two functions. `HandleEvent` is
called for every event, and only records it. `Update(deltaSeconds, transform)` is
called once per frame, turns what was recorded into a pose, and says whether it moved
the transform. (The time is for its twin in section 11. An orbit does not need it.)

Its settings are public members, so that a demo can change them. Most keep the default
you give them here: `target`, the origin; `distance`, 10 m, between `minDistance`,
0.5 m, and `maxDistance`, 200 m; `rotateSensitivity`, 0.005 radians per pixel; and
`zoomStep`, 0.1, the part of the distance that one notch towards the target takes away.
(A scroll event's `y` is positive for that direction.)

Write the declaration, with what section 5 made you remember, and with what
`HandleEvent` collects until the next `Update`: a turn in radians, and notches. Then
write `HandleEvent`. Which way does the camera turn when the mouse moves right, if
positive yaw turns left?

<details>
<summary>One way to set it up: <code>OrbitController.h</code> and <code>HandleEvent</code></summary>

```cpp
// Source/PillowFort/Scene/OrbitController.h
#pragma once

#include "PillowFort/Scene/Transform.h"
#include "PillowFort/Window/GlfwWindow.h"

namespace pf::scene {

// The camera sits on a sphere around `target` and always looks at it. Drag with
// the left mouse button to move around the sphere, scroll to change its radius.
class OrbitController
{
public:
    glm::vec3 target{ 0.0f };
    float     distance          = 10.0f;   // metres from the target
    float     minDistance       = 0.5f;
    float     maxDistance       = 200.0f;
    float     rotateSensitivity = 0.005f;  // radians per pixel of drag
    float     zoomStep          = 0.1f;    // fraction of the distance per scroll notch

    void HandleEvent(const window::Event& event);
    bool Update(float deltaSeconds, Transform& transform);   // true if it moved the transform

private:
    bool   m_dragging   = false;
    bool   m_haveCursor = false;
    double m_cursorX    = 0.0;
    double m_cursorY    = 0.0;
    float  m_pendingYaw   = 0.0f;
    float  m_pendingPitch = 0.0f;
    float  m_pendingZoom  = 0.0f;   // scroll notches; positive zooms in
};

} // namespace pf::scene
```

`OrbitController.cpp` includes `OrbitController.h`, `<algorithm>` and `<cmath>`:

```cpp
void OrbitController::HandleEvent(const window::Event& event)
{
    if (event.kind == window::EventKind::MouseButton && event.code == GLFW_MOUSE_BUTTON_LEFT)
    {
        m_dragging   = event.action == GLFW_PRESS;
        m_haveCursor = false;
    }
    else if (event.kind == window::EventKind::CursorPosition && m_dragging)
    {
        if (m_haveCursor)
        {
            m_pendingYaw   -= static_cast<float>(event.x - m_cursorX) * rotateSensitivity;
            m_pendingPitch -= static_cast<float>(event.y - m_cursorY) * rotateSensitivity;
        }
        m_cursorX    = event.x;
        m_cursorY    = event.y;
        m_haveCursor = true;
    }
    else if (event.kind == window::EventKind::Scroll)
    {
        m_pendingZoom += static_cast<float>(event.y);   // a wheel notch is 1.0; touchpads send fractions
    }
}
```

Moving the mouse right turns right, which is a *decreasing* yaw. Screen Y grows
downward, so moving it down decreases the pitch.

</details>

<a id="ch10-orbit"></a>

### Attempt CH10-orbit: keep the target in the middle

Write `OrbitController::Update`:

- If nothing is pending, change nothing and return false. Another part of the
  program may have placed the camera, and that must survive.
- Add the pending turns to the angles *read from the transform*, and keep the
  pitch within `MAX_PITCH`.
- Zooming should feel the same at 1 m and at 100, so one notch towards the target
  takes a tenth of the distance away. What do two and a half notches do? Keep the
  distance between its two limits.
- Put the camera where it looks at `target` from `distance` away.
- Forget what was pending, and return true.
- `deltaSeconds` is there so that both controllers are called alike. This one does
  not need it: leave the parameter unnamed.

Then give the demo one: an `m_orbit` member with a distance of 3 m, an `Update`
that hands it every event and then calls its `Update` with the camera's
transform, and a constructor that places the camera where the orbit would.

**Acceptance:** Checkpoint 2: dragging turns the view round the cube, which stays
in the middle of the window; dragging down looks from higher up and never passes
straight over the top; scrolling zooms and stops at both ends.

**Transfer:** Some other code moves the camera off the sphere, two metres to the
right. What happens at the next drag? (Section 12 meets this again.)

<details>
<summary>Hint 1: orientation first</summary>

The orientation does not depend on the position, but the position does depend on
the orientation. So change the angles first and write the rotation back.

</details>

<details>
<summary>Hint 2: where the camera stands</summary>

The camera sees the target straight ahead, at `distance`. So it stands at the
target, moved back along its own line of sight: against `transform.Forward()`.

</details>

<details>
<summary>Hint 3: the zoom</summary>

Every notch multiplies the distance by the same factor, `1 - zoomStep`. Taking
off a fixed length instead would crawl at 100 m and overshoot at 1 m.
`std::pow(1.0f - zoomStep, m_pendingZoom)` is the factor for any number of
notches, fractions included.

</details>

<details>
<summary>Worked solution: <code>OrbitController::Update</code>, and its place in the demo</summary>

```cpp
bool OrbitController::Update(float /*deltaSeconds*/, Transform& transform)
{
    if (m_pendingYaw == 0.0f && m_pendingPitch == 0.0f && m_pendingZoom == 0.0f)
    {
        return false;   // leave the pose alone, so an edit made elsewhere survives
    }

    YawPitch angles = yawPitchOf(transform.rotation);
    angles.yaw  += m_pendingYaw;
    angles.pitch = std::clamp(angles.pitch + m_pendingPitch, -MAX_PITCH, MAX_PITCH);

    // Each notch scales the distance by the same factor, so zooming feels the
    // same at 1 metre and at 100.
    distance = std::clamp(distance * std::pow(1.0f - zoomStep, m_pendingZoom), minDistance, maxDistance);

    // Looking at the target from `distance` away means standing behind it along
    // the camera's own +Z, which is backwards from where it looks.
    transform.rotation    = rotationFromYawPitch(angles);
    transform.translation = target - transform.Forward() * distance;

    m_pendingYaw   = 0.0f;
    m_pendingPitch = 0.0f;
    m_pendingZoom  = 0.0f;
    return true;
}
```

In `CubesDemo.h`, `#include "PillowFort/Scene/OrbitController.h"` and, after the
camera:

```cpp
    scene::OrbitController m_orbit;
```

In `CubesDemo.cpp`, the constructor and `Update` become:

```cpp
CubesDemo::CubesDemo()
{
    // Where the orbit controller would put it, so that the first drag continues from here.
    m_orbit.distance = 3.0f;
    m_camera.transform.translation = m_orbit.target - m_camera.transform.Forward() * m_orbit.distance;
}

void CubesDemo::Update(const FrameInput& input)
{
    for (const window::Event& event : input.events)
    {
        m_orbit.HandleEvent(event);
    }
    m_orbit.Update(input.deltaSeconds, m_camera.transform);
}
```

For the transfer: the view snaps back onto the sphere, because the position is
worked out from the target and never read. Its orientation is kept.

</details>

### Checkpoint 2: a cube you can turn

Regenerate, build, and run. Because nothing hides anything, the cube looks wrong
from nearly every side. **Turn it until you find one from which it looks right.**
Why that one?

<details>
<summary>Check your answer</summary>

From behind, looking straight at −Z. It is the face drawn last, and from there it
is also the nearest, so what it covers it should cover.

</details>

---

## 7. The per-frame buffer

The camera went through the push constant because one cube was all there was. That
does not scale to a whole scene: every shader needs the camera, and three matrices
and a position are over the 128-byte budget. So they go in a **uniform buffer**,
one per frame in flight, persistently mapped and bound through a descriptor set
(Chapter 8, sections 5 and 6). From here on that set has a fixed number and a
fixed meaning, the index's descriptor-set table:

| Set | Bound | Contents |
| --- | --- | --- |
| 0 | once per frame | binding 0: the frame uniform buffer, `FrameData`. Later chapters add bindings 1-4 (lights, instances, shadows), 10-17 (the sky's light, the atmosphere, the fog) and 21 (the clouds' shade) |
| 1 | per material | from Chapter 15 |
| push constants | per draw | the model matrix |

### One layout, two languages

**This is `Shaders/Include/SharedShaderTypes.h`.** Its first struct goes in place
of the two comment lines Chapter 8 left for it. The closing brace of
`namespace pf::shared` moves into the new struct's asserts, as it will for every
struct after it, so that `FrameData` is inside the namespace:

```c
/* Chapter 10: everything that is the same for every draw in a frame. Set 0,
   binding 0, std140. Append-only: a later chapter adds fields at the END and
   updates the asserts, so no shader written earlier reads the wrong offset. */
struct FrameData
{
    mat4  view;             /*   0  world -> view */
    mat4  projection;       /*  64  view -> clip: Vulkan's, Y down, depth [0, 1] */
    mat4  viewProjection;   /* 128  projection * view, multiplied once here, not per vertex */
    vec4  cameraPosition;   /* 192  xyz world-space eye; w = 1 */
    float time;             /* 208  seconds since startup */
    float deltaTime;        /* 212  seconds since the previous frame */
    float padding0;         /* 216  keeps the size a multiple of 16 */
    float padding1;         /* 220 */
};

#ifdef __cplusplus
    static_assert(sizeof(FrameData) == 224, "FrameData layout drifted.");
    static_assert(offsetof(FrameData, cameraPosition) == 192, "FrameData alignment drifted.");
    static_assert(offsetof(FrameData, time) == 208, "FrameData alignment drifted.");
    }
#endif
```

The layout is `std140`, Chapter 8, section 8's rules: a `mat4` is four `vec4`
columns in both languages, the position is a `vec4` and not a `vec3`, and the
four floats at the end fill one 16-byte row.

**The struct only grows at the end.** Chapter 11 appends the light, and later
chapters append more; nothing is ever inserted or reordered. A shader written
against an earlier version then still reads the right offsets.

Every shader that reads set 0 wraps the struct in the same block, so the block is
an include. **This is `Shaders/Include/FrameBlock.glsl`:**

```glsl
// Shaders/Include/FrameBlock.glsl - set 0, binding 0, as FrameBindings lays it out (Chapter 10).
// An include, not a shader: no .vert/.frag/.comp in the name, so Chapter 06's glob skips it.
// The including shader says #extension GL_GOOGLE_include_directive : require first.
#include "SharedShaderTypes.h"

layout(std140, set = 0, binding = 0) uniform FrameBlock
{
    FrameData frame;   // frame.viewProjection, frame.cameraPosition, ...
};
```

The block has an instance name, `frame`, which keeps its members out of the
shader's global names: a shader can still have a `time` of its own.

### Who owns it: `FrameBindings`

The buffers, the set layout, the pool and the sets need an owner: `FrameBindings`,
for this demo and every later one that brings its own pipelines. (Chapter 11's
`SceneRenderer`, which draws meshes, gets a set 0 of its own, with more bindings.)

**Set up the class: `FrameBindings`**, in
`Source/PillowFort/VulkanGraphics/FrameBindings.h`. A demo initializes it in `Setup`
with its `VulkanContext`, and shuts it down in `Teardown`. Its pipeline layout names
the set layout. In every `Record` the demo first writes this frame's data, and then
binds this frame's set. Later chapters call `Initialize(context)`, `Shutdown()`,
`FrameSetLayout()`, `WriteFrameData(frameIndex, data)` and
`BindFrameSet(commandBuffer, layout, frameIndex)`. Which of them can fail? (Writing ends
with a flush.) Why do only two need the frame slot? And how many of each Vulkan object
does it hold? Two private steps do the long work, `CreateFrameResources` for
`Initialize` and `DestroyFrameResources` for `Shutdown`.

<details>
<summary>One way to set it up: <code>FrameBindings.h</code></summary>

```cpp
// Source/PillowFort/VulkanGraphics/FrameBindings.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/FrameData.h"
#include "PillowFort/VulkanGraphics/SceneTargets.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include "SharedShaderTypes.h"   // FrameData, shared with GLSL (Chapter 08 section 8)

#include <vulkan/vulkan.h>

#include <array>

namespace pf::vulkan_graphics {

// Camera-only set 0: a demo owns its buffers and descriptors from Setup to Teardown.
class FrameBindings
{
public:
    FrameBindings() = default;
    FrameBindings(const FrameBindings&) = delete;
    FrameBindings& operator=(const FrameBindings&) = delete;

    // Copies borrowed context handles; creates only camera buffers and descriptors.
    InitializationResult Initialize(const VulkanContext& context);
    // Device idle first (Teardown runs after a wait). Safe after a partial Initialize.
    void Shutdown();

    // Set 0's camera-only shape, for the demo's own pipeline layout.
    VkDescriptorSetLayout FrameSetLayout() const { return m_layout; }

    // In Record only: after the fence wait, the GPU is done with this slot's buffer.
    InitializationResult WriteFrameData(uint32_t frameIndex, const shared::FrameData& data);
    void BindFrameSet(VkCommandBuffer commandBuffer, VkPipelineLayout layout, uint32_t frameIndex) const;

private:
    InitializationResult CreateFrameResources();   // set 0: layout, pool, buffers, sets
    void                 DestroyFrameResources();

    VulkanContext   m_context;                         // copies of borrowed handles

    // Set 0: one uniform buffer and one set per frame in flight.
    VkDescriptorSetLayout                         m_layout = VK_NULL_HANDLE;
    VkDescriptorPool                              m_pool      = VK_NULL_HANDLE;   // frees the sets with it
    std::array<AllocatedBuffer, FRAMES_IN_FLIGHT> m_buffers;                      // persistently mapped
    std::array<VkDescriptorSet, FRAMES_IN_FLIGHT> m_sets{};
};

} // namespace pf::vulkan_graphics
```

- **Two can fail:** `Initialize`, and `WriteFrameData`, whose flush can.
- **Two need the slot:** writing and binding. The set layout is the same for every slot.
- **One layout and one pool**, and `FRAMES_IN_FLIGHT` buffers and sets.

</details>

`FrameBindings.h` includes a small header beside it, **`FrameData.h`**. Every demo fills
the struct the same way, so the filling is one function:

```cpp
// Source/PillowFort/VulkanGraphics/FrameData.h
#pragma once

#include "SharedShaderTypes.h"   // shared::FrameData (Chapter 08 section 8)

namespace pf::vulkan_graphics {

inline shared::FrameData makeFrameData(const glm::mat4& view, const glm::mat4& projection,
                                       glm::vec3 position, float time, float deltaTime)
{
    shared::FrameData data{};
    data.view = view;
    data.projection = projection;
    data.viewProjection = projection * view;
    data.cameraPosition = glm::vec4(position, 1.0f);
    data.time = time;
    data.deltaTime = deltaTime;
    return data;
}

} // namespace pf::vulkan_graphics
```

<a id="ch10-frame-set"></a>

### Attempt CH10-frame-set: one buffer and one set for each frame in flight

Write `FrameBindings.cpp`. You have built a set layout, a pool and a set once,
for the composite pass (Chapter 8, section 6), and mapped buffers in Chapter 8,
section 2. What is new is that there are `FRAMES_IN_FLIGHT` of them. If that
recipe is still fresh, take `CreateFrameResources`, the long one, from the worked
solution, and write the others.

- The layout has one binding, a uniform buffer that vertex, fragment and compute
  shaders may read. The pool holds exactly what is allocated from it.
- Every slot has its own buffer, host-visible and mapped for its whole life, and
  its own set. A set always points at its own slot's buffer, so it is written
  once.
- `WriteFrameData` copies into one slot's buffer and flushes it
  (`vmaFlushAllocation`): VMA may have picked memory that is not coherent. A slot
  out of range, a missing buffer and a failed flush are failures, and the caller
  must not draw after one.
- `Shutdown` is safe after a partial `Initialize`, and after none at all.

Then move the camera in the Cubes demo:

- `CubesDemo` gets a `vulkan_graphics::FrameBindings m_frameBindings`. `Setup`
  initializes it first, and the pipeline layout names its set layout. `Teardown`
  shuts it down last.
- `Record` calls `makeFrameData` and `WriteFrameData` before it opens the scene
  pass, so that a failure leaves no pass open, and binds the set after the
  pipeline. The demo keeps the two times from `Update` for it, in `m_time` and
  `m_deltaTime`. `CubeDraw::model` is now the model matrix alone.
- `Cube.vert.glsl` includes the block above `CubesTypes.h`, and its `main` ends
  with the full chain:

```glsl
#include "FrameBlock.glsl"   // set 0: frame.viewProjection
```

```glsl
    gl_Position = frame.viewProjection * cube.model * vec4(localPosition, 1.0);
```

**Acceptance:** Checkpoint 3: the picture has not changed, dragging still works,
and validation is silent, also on closing.

**Transfer:** Suppose there were one buffer instead of two, written every frame
in `Record`. What goes wrong, and would you see it with this scene?

<details>
<summary>Hint 1: count by the layout</summary>

The pool needs `FRAMES_IN_FLIGHT` sets and `FRAMES_IN_FLIGHT` uniform buffer
descriptors. `vkAllocateDescriptorSets` can allocate both sets in one call: it
takes an array of layouts, here the same one twice.

</details>

<details>
<summary>Hint 2: the buffers</summary>

`createBuffer` with a size of `sizeof(shared::FrameData)`,
`VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT`, and `true` for host-visible gives a mapped
buffer. Check both its handle and `mapped`.

</details>

<details>
<summary>Hint 3: destroying</summary>

Destroying the pool frees the sets. `destroyBuffer` accepts an empty buffer. If
`m_context.device` is null, `Initialize` never ran, and there is nothing to
destroy anything with.

</details>

<details>
<summary>Worked solution: <code>FrameBindings.cpp</code>, and the demo's side</summary>

`FrameBindings.cpp` includes `FrameBindings.h` and `<cstring>`. Its functions, in
`namespace pf::vulkan_graphics`:

```cpp
InitializationResult FrameBindings::Initialize(const VulkanContext& context)
{
    m_context = context;

    if (auto result = CreateFrameResources(); !result) { return result; }
    return InitializationResult::success();
}
```

```cpp
InitializationResult FrameBindings::CreateFrameResources()
{
    // Camera data may be read by graphics or compute; only binding 0 exists here.
    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding         = 0,
          .descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_COMPUTE_BIT },
    };
    const VkDescriptorSetLayoutCreateInfo setLayoutInfo{
        .sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = static_cast<uint32_t>(std::size(bindings)),
        .pBindings    = bindings,
    };
    VkDescriptorSetLayout createdLayout = VK_NULL_HANDLE;
    if (vkCreateDescriptorSetLayout(m_context.device, &setLayoutInfo, nullptr, &createdLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateDescriptorSetLayout failed for set 0.");
    }
    m_layout = createdLayout;

    // Exactly what the sets below take: one set per frame in flight, each taking one
    // descriptor of every binding in the layout above, written or not. A pool of our
    // own, so no other owner's sizing matters.
    const VkDescriptorPoolSize poolSizes[] = {
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, FRAMES_IN_FLIGHT },
    };
    const VkDescriptorPoolCreateInfo poolInfo{
        .sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets       = FRAMES_IN_FLIGHT,
        .poolSizeCount = static_cast<uint32_t>(std::size(poolSizes)),
        .pPoolSizes    = poolSizes,
    };
    VkDescriptorPool createdPool = VK_NULL_HANDLE;
    if (vkCreateDescriptorPool(m_context.device, &poolInfo, nullptr, &createdPool) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateDescriptorPool failed for set 0.");
    }
    m_pool = createdPool;

    std::array<VkDescriptorSetLayout, FRAMES_IN_FLIGHT> layouts;
    layouts.fill(m_layout);
    const VkDescriptorSetAllocateInfo allocateInfo{
        .sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool     = m_pool,
        .descriptorSetCount = FRAMES_IN_FLIGHT,
        .pSetLayouts        = layouts.data(),
    };
    if (vkAllocateDescriptorSets(m_context.device, &allocateInfo, m_sets.data()) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkAllocateDescriptorSets failed for set 0.");
    }

    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i)
    {
        // Host-visible and mapped for its whole life (Chapter 08 section 2):
        // written every frame, read once, small.
        m_buffers[i] = createBuffer(m_context, sizeof(shared::FrameData),
                                         VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
        if (m_buffers[i].buffer == VK_NULL_HANDLE || m_buffers[i].mapped == nullptr)
        {
            return InitializationResult::failure("Creating a FrameData buffer failed.");
        }

        // Written once: the set always points at the same buffer. What changes
        // every frame is the buffer's contents, not the set.
        const VkDescriptorBufferInfo bufferInfo{
            .buffer = m_buffers[i].buffer,
            .offset = 0,
            .range  = sizeof(shared::FrameData),
        };
        const VkWriteDescriptorSet write{
            .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet          = m_sets[i],
            .dstBinding      = 0,
            .descriptorCount = 1,
            .descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .pBufferInfo     = &bufferInfo,
        };
        vkUpdateDescriptorSets(m_context.device, 1, &write, 0, nullptr);
    }
    return InitializationResult::success();
}
```

```cpp
InitializationResult FrameBindings::WriteFrameData(uint32_t frameIndex, const shared::FrameData& data)
{
    if (frameIndex >= m_buffers.size())
    {
        return InitializationResult::failure("Camera frame slot is out of range.");
    }
    AllocatedBuffer& buffer = m_buffers[frameIndex];
    if (buffer.buffer == VK_NULL_HANDLE || buffer.allocation == VK_NULL_HANDLE
        || buffer.mapped == nullptr || buffer.size < sizeof(data))
    {
        return InitializationResult::failure("Camera frame buffer is not mapped or is too small.");
    }
    std::memcpy(buffer.mapped, &data, sizeof(data));

    // VMA may have picked memory that is not HOST_COHERENT; then the write must
    // be flushed before the GPU can see it. On coherent memory this does nothing.
    if (vmaFlushAllocation(m_context.allocator, buffer.allocation, 0, sizeof(data)) != VK_SUCCESS)
    {
        return InitializationResult::failure("Flushing camera frame data failed.");
    }
    return InitializationResult::success();
}
```

```cpp
void FrameBindings::BindFrameSet(VkCommandBuffer commandBuffer, VkPipelineLayout layout,
                                 uint32_t frameIndex) const
{
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, layout,
                            0, 1, &m_sets[frameIndex], 0, nullptr);
}
```

```cpp
void FrameBindings::Shutdown()
{
    // Initialize never ran: there is no device to destroy anything with.
    if (m_context.device == VK_NULL_HANDLE) { return; }
    DestroyFrameResources();
}
```

```cpp
void FrameBindings::DestroyFrameResources()
{
    vkDestroyDescriptorPool(m_context.device, m_pool, nullptr);   // frees the sets too
    vkDestroyDescriptorSetLayout(m_context.device, m_layout, nullptr);
    for (AllocatedBuffer& buffer : m_buffers)
    {
        destroyBuffer(m_context, buffer);   // a null buffer is a no-op
    }
    m_pool      = VK_NULL_HANDLE;
    m_layout = VK_NULL_HANDLE;
    m_sets      = {};
}
```

In the demo, `CubesDemo.h` includes
`"PillowFort/VulkanGraphics/FrameBindings.h"`, and its members are now:

```cpp
private:
    DemoContext                    m_context;
    vulkan_graphics::FrameBindings m_frameBindings;   // set 0 and FrameData
    VkPipelineLayout               m_pipelineLayout = VK_NULL_HANDLE;
    VkPipeline                     m_pipeline       = VK_NULL_HANDLE;

    scene::Camera          m_camera;   // CPU state: survives Teardown
    scene::OrbitController m_orbit;
    float                  m_time      = 0.0f;
    float                  m_deltaTime = 0.0f;
```

In `Setup`, before the push-constant range:

```cpp
    if (auto result = m_frameBindings.Initialize(m_context.vulkan); !result) { return result; }
    const VkDescriptorSetLayout setLayout = m_frameBindings.FrameSetLayout();
```

with `.setLayoutCount = 1` and `.pSetLayouts = &setLayout` in the
`VkPipelineLayoutCreateInfo`. The sets were allocated with this same set layout,
which is why they can be bound through this pipeline layout. `Update` ends by
storing the two times, `m_time = input.elapsedSeconds;` and
`m_deltaTime = input.deltaSeconds;`. In `Record`, these lines take the place of the
ones that built `viewProjection`:

```cpp
    // This frame's camera, written now: after the fence wait, into this slot's buffer.
    const float aspect = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    const shared::FrameData frameData = vulkan_graphics::makeFrameData(
        scene::viewMatrix(m_camera.transform.Matrix()), m_camera.Projection(aspect),
        m_camera.transform.translation, m_time, m_deltaTime);
    if (auto written = m_frameBindings.WriteFrameData(frame.frameIndex, frameData); !written)
    {
        return written;
    }
```

`m_frameBindings.BindFrameSet(commandBuffer, m_pipelineLayout, frame.frameIndex);`
goes after `vkCmdBindPipeline`, `CubeDraw::model` is `placement.Matrix()`, and
`Teardown` ends with `m_frameBindings.Shutdown();`.

**The transfer.** With one buffer, the CPU would overwrite the camera while the
GPU may still be drawing the previous frame with it. That frame would mix two
cameras: some of its cubes in the old place and some in the new. Here one draw
reads it for a fraction of a millisecond, so you would probably never see it, and
validation may not report it either. `Update` runs before the fence wait
(Chapter 9, section 9), so there even the slot's own buffer may still be in use.

</details>

**No barrier is needed** between the CPU's write and the shaders' reads.
Submitting a command buffer makes every earlier host write visible to it, and the
flush covers memory that is not coherent (Chapter 8, section 7).

> **Memory:** nothing here is allocated while a frame is drawn. A slot's buffer is
> made once, and used again each time the slot comes round.

### Checkpoint 3: the same cube, from set 0

Regenerate, build, and run. The picture is checkpoint 2's.

---

## 8. The cube field

One cube shows a camera. To see why a scene needs a depth buffer, it takes many:
a grid of boxes of different heights, each slowly turning. From a low angle every
box hides part of the one behind it, or should.

<a id="ch10-cube-field"></a>

### Attempt CH10-cube-field: from one cube to 225

Grow `CubesDemo` into the field:

- `m_gridSize` cubes along each side, 15 to begin with, `m_spacing` = 3 m apart
  and centred on the origin. With `half = 0.5 * (m_gridSize - 1)`, a cube's grid
  position is `fx = x - half`, `fz = z - half`. Draw row after row, from −Z to +Z.
- Its height is `1 + 2 * (0.5 + 0.5 * sin(1.7 * fx + 2.3 * fz))`, and it turns by
  `0.4 * time + 0.7 * (fx - fz)` radians about +Y. It stands on the ground,
  `y = 0`.
- Its color goes from corner to corner:
  `(0.05 + 0.9 * u, 0.2, 0.05 + 0.9 * v)`, linear, with `u` and `v` from 0 to 1
  along x and z (0.5 for a single cube).
- The orbit starts 35 m from the origin, at yaw 30° and pitch −25°.
- A panel named Cubes, below the Camera panel's place, edits the grid size from 1
  to 40 and has a checkbox, Depth test, ticked at first. Size 40 is 1,600 draws:
  `Record` refuses a size outside that range before it does anything else.
- The checkbox, `m_depthTest`, chooses between two pipelines, `m_pipelines[0]` and
  `m_pipelines[1]`, which differ only in `depthTest` and `depthWrite`, with
  `VK_COMPARE_OP_LESS`. Until section 9 they do the same.

Before you run it: from the starting camera the rows are drawn from the back to
the front. What will be wrong with each box, and what will be right between
boxes? And after you have orbited half way round?

**Acceptance:** Checkpoint 4's list.

**Transfer:** You could sort the cubes by distance every frame and draw the
farthest first. Which of the two faults would that repair, and which can it never
repair?

<details>
<summary>Hint 1: one cube's transform</summary>

The unit cube is scaled to its height, turned, and moved. It reaches from −0.5 to
0.5, so after the scale its foot is half a height below its centre.

</details>

<details>
<summary>Hint 2: what to do once</summary>

Bind the pipeline and set 0 once, before the loops. Inside, only the push
constant and the draw change.

</details>

<details>
<summary>Hint 3: starting where the orbit would put it</summary>

Set `m_orbit.target` and `m_orbit.distance`, then the transform's rotation with
`rotationFromYawPitch`, then its position from those, as `OrbitController::Update`
does. The first drag then continues from there.

</details>

<details>
<summary>Worked solution: the Cubes demo with the field</summary>

`CubesDemo.h`, as Part 1 leaves it:

```cpp
// Source/PillowFort/Demos/Cubes/CubesDemo.h
#pragma once

#include "PillowFort/Demos/Demo.h"
#include "PillowFort/Scene/Camera.h"
#include "PillowFort/Scene/OrbitController.h"
#include "PillowFort/VulkanGraphics/FrameBindings.h"

#include <array>

namespace pf::demos::cubes {

class CubesDemo final : public Demo
{
public:
    CubesDemo();   // CPU only: puts the camera somewhere useful

    const char*          Name() const override { return "Cubes"; }
    InitializationResult Setup(const DemoContext& context) override;
    InitializationResult Resize(const vulkan_graphics::SceneTargets& targets) override;
    void                 Update(const FrameInput& input) override;
    InitializationResult Record(const RecordContext& frame) override;
    void                 Teardown() override;

private:
    // GPU objects: created in Setup, released in Teardown.
    DemoContext                    m_context;
    vulkan_graphics::FrameBindings m_frameBindings;                 // set 0 and FrameData
    VkPipelineLayout               m_pipelineLayout = VK_NULL_HANDLE;
    std::array<VkPipeline, 2>      m_pipelines{};                   // [depth test off, on]

    // CPU state: survives Teardown, so switching back finds everything as it was.
    scene::Camera          m_camera;
    scene::OrbitController m_orbit;
    int                    m_gridSize  = 15;     // cubes along each side
    float                  m_spacing   = 3.0f;   // metres between cube centres
    bool                   m_depthTest = true;
    float                  m_time      = 0.0f;
    float                  m_deltaTime = 0.0f;
};

} // namespace pf::demos::cubes
```

`CubesDemo.cpp` includes `PillowFort/DebugPanels/DemoPanel.h`,
`PillowFort/Scene/Transform.h`, `PillowFort/VulkanGraphics/GraphicsPipeline.h`,
`"Cubes/CubesTypes.h"`, `<imgui.h>`, and `<cmath>`:

```cpp
CubesDemo::CubesDemo()
{
    // Orbiting the middle of the field, from above and to one side. Placing the
    // camera exactly where the orbit controller would put it means the first
    // drag continues smoothly from here.
    m_orbit.target   = glm::vec3(0.0f);
    m_orbit.distance = 35.0f;
    m_camera.transform.rotation    = scene::rotationFromYawPitch({ .yaw   = glm::radians(30.0f),
                                                                   .pitch = glm::radians(-25.0f) });
    m_camera.transform.translation = m_orbit.target - m_camera.transform.Forward() * m_orbit.distance;
}
```

```cpp
InitializationResult CubesDemo::Setup(const DemoContext& context)
{
    m_context = context;   // first, so Teardown works however far this gets

    if (auto result = m_frameBindings.Initialize(m_context.vulkan);
        !result)
    {
        return result;
    }

    // Set 0 is this demo's camera-only FrameBindings data; the push constant is one cube.
    const VkDescriptorSetLayout setLayout = m_frameBindings.FrameSetLayout();
    const VkPushConstantRange pushRange{
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
        .offset     = 0,
        .size       = sizeof(CubeDraw),
    };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &setLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    VkPipelineLayout createdPipelineLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &layoutInfo, nullptr, &createdPipelineLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the cubes.");
    }
    m_pipelineLayout = createdPipelineLayout;

    // Two pipelines that differ only in the depth test, so the panel can show
    // what the depth buffer is for. Both declare the depth format: the pass has
    // a depth attachment either way, and the formats must match.
    for (int depthTest = 0; depthTest < 2; ++depthTest)
    {
        const vulkan_graphics::GraphicsPipelineDesc desc{
            .vertexShader   = "Cubes/Cube.vert.spv",
            .fragmentShader = "Cubes/Cube.frag.spv",
            .colorFormats   = { &m_context.formats.color, 1 },
            .depthFormat    = m_context.formats.depth,
            .depthTest      = depthTest == 1,
            .depthWrite     = depthTest == 1,
            .depthCompare   = VK_COMPARE_OP_LESS,
            .layout         = m_pipelineLayout,
        };
        m_pipelines[depthTest] = vulkan_graphics::createGraphicsPipeline(m_context.vulkan.device,
                                                                         m_context.pipelineCache, desc);
        if (m_pipelines[depthTest] == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating a cube pipeline failed.");
        }
    }
    return InitializationResult::success();
}
```

Both pipelines declare `formats.depth`, which is still `UNDEFINED` (Chapter 9,
section 3). From section 9 on the pass has a depth attachment, and a pipeline
drawn in it must declare its format whether it tests depth or not.

```cpp
// The depth target is the renderer's; nothing here is sized to the window.
InitializationResult CubesDemo::Resize(const vulkan_graphics::SceneTargets& /*targets*/)
{
    return InitializationResult::success();
}
```

```cpp
void CubesDemo::Update(const FrameInput& input)
{
    // Input first: Record draws whatever the transform says afterwards.
    for (const window::Event& event : input.events)
    {
        m_orbit.HandleEvent(event);
    }
    m_orbit.Update(input.deltaSeconds, m_camera.transform);

    if (debug_panels::beginDemoPanel("Cubes", debug_panels::DemoPanelSlot::BelowCamera))
    {
        ImGui::SliderInt("Grid size", &m_gridSize, 1, 40, "%d", ImGuiSliderFlags_AlwaysClamp);
        ImGui::Checkbox("Depth test", &m_depthTest);
    }
    ImGui::End();

    m_time      = input.elapsedSeconds;
    m_deltaTime = input.deltaSeconds;
}
```

```cpp
InitializationResult CubesDemo::Record(const RecordContext& frame)
{
    if (m_gridSize < 1 || m_gridSize > 40)
    {
        return InitializationResult::failure("Cube grid size must be in [1,40].");
    }
    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    const VkExtent2D      extent        = frame.targets.extent;

    // This frame's camera, written now: after the fence wait, into this slot's
    // buffer. The aspect ratio comes from the target, so a resize just works.
    const float aspect = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    const shared::FrameData frameData = vulkan_graphics::makeFrameData(
        scene::viewMatrix(m_camera.transform.Matrix()), m_camera.Projection(aspect),
        m_camera.transform.translation, m_time, m_deltaTime);
    if (auto written = m_frameBindings.WriteFrameData(frame.frameIndex, frameData); !written)
    {
        return written;
    }

    const VkClearColorValue clearColor{ { 0.02f, 0.02f, 0.03f, 1.0f } };
    vulkan_graphics::beginScenePass(commandBuffer, frame.targets, &clearColor);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipelines[m_depthTest ? 1 : 0]);
    m_frameBindings.BindFrameSet(commandBuffer, m_pipelineLayout, frame.frameIndex);

    // Rows from the back (-Z) to the front (+Z): back to front from the starting
    // camera, front to back from the other side, where "Depth test" off shows
    // it most.
    const float half = 0.5f * static_cast<float>(m_gridSize - 1);
    for (int z = 0; z < m_gridSize; ++z)
    {
        for (int x = 0; x < m_gridSize; ++x)
        {
            const float fx = static_cast<float>(x) - half;
            const float fz = static_cast<float>(z) - half;

            // A different height and a slow spin per cube, so the field has
            // something to hide behind and visibly runs.
            const float height = 1.0f + 2.0f * (0.5f + 0.5f * std::sin(fx * 1.7f + fz * 2.3f));
            const float spin   = 0.4f * m_time + 0.7f * (fx - fz);

            // Section 3's Transform: stretched to its height, turned, then moved
            // into the grid, lifted by half its height so it stands on the ground.
            const scene::Transform placement{
                .translation = glm::vec3(fx * m_spacing, 0.5f * height, fz * m_spacing),
                .rotation    = glm::angleAxis(spin, glm::vec3(0.0f, 1.0f, 0.0f)),
                .scale       = glm::vec3(1.0f, height, 1.0f),
            };

            const float u = m_gridSize > 1 ? static_cast<float>(x) / static_cast<float>(m_gridSize - 1) : 0.5f;
            const float v = m_gridSize > 1 ? static_cast<float>(z) / static_cast<float>(m_gridSize - 1) : 0.5f;
            const CubeDraw draw{
                .model = placement.Matrix(),
                .color = glm::vec4(0.05f + 0.9f * u, 0.2f, 0.05f + 0.9f * v, 1.0f),   // linear
            };
            vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT,
                               0, sizeof(CubeDraw), &draw);
            vkCmdDraw(commandBuffer, 36, 1, 0, 0);   // 6 faces x 2 triangles x 3 vertices
        }
    }

    vulkan_graphics::endScenePass(commandBuffer);
    vulkan_graphics::handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

```cpp
// Safe after a partial Setup. GPU objects only: the camera stays where it is.
void CubesDemo::Teardown()
{
    for (VkPipeline& pipeline : m_pipelines)
    {
        vkDestroyPipeline(m_context.vulkan.device, pipeline, nullptr);
        pipeline = VK_NULL_HANDLE;
    }
    vkDestroyPipelineLayout(m_context.vulkan.device, m_pipelineLayout, nullptr);
    m_pipelineLayout = VK_NULL_HANDLE;
    m_frameBindings.Shutdown();
}
```

**The predictions.** Each box shows parts of its far faces over its near ones, as
your single cube did. Between boxes the starting view is right, because the back
rows are drawn first; from the other side the far rows are drawn last and paint
over the near ones.

**The transfer.** Sorting repairs the second fault, as long as no two objects
reach into each other or overlap in a circle. It can never repair the first: it
does not reorder the triangles inside one draw.

</details>

<a id="cameras-cube-field-checkpoint"></a>

### Checkpoint 4: the field, not right yet

Build, and run `SandboxGame --demo Cubes`. You should see:

- a grid of turning boxes of different heights, from above and to one side;
- the view turning round the middle of the field as you drag, and zooming as you
  scroll;
- the image keeping its proportions as you resize the window;
- the two faults you predicted. The "Depth test" checkbox changes nothing yet.

<details>
<summary>Refresher: normals and the cross product (Chapter 11 needs it)</summary>

The shader's tables say that `cross(u, v)` is each face's normal, and later
chapters build on it. A *normal* is the unit-length arrow pointing straight out of
the front of a surface. `cross(a, b)` is an arrow perpendicular to both `a` and
`b`, and its direction follows the right-hand rule: point your right hand's
fingers along `a`, curl them towards `b`, and your thumb points along
`cross(a, b)`. So `cross(+X, +Y) = +Z`, and swapping the arguments flips it:
`cross(+Y, +X) = −Z`.

For a triangle `a, b, c`, `cross(b − a, c − a)` points out of the side from which
`a → b → c` runs counter-clockwise. That is why a face whose `cross(u, v)` is its
outward normal has corners that run counter-clockwise seen from outside. Chapter
11 turns culling on, and needs it.

</details>

---

## 9. The depth buffer

A **fragment** is one triangle's claim on one pixel; a pixel gets several, one
from each triangle that covers it. A **depth buffer** keeps, for every pixel, the
depth of the nearest one drawn so far, and only a nearer fragment is written.
That repairs both faults, whatever the order of the draws.

It is sized to the window, like the scene color target, and every chapter from
here to the ocean draws into it. So it is the **renderer's**: created and
destroyed in Chapter 8, section 4's `createSceneTarget` and
`destroySceneTarget`, it follows the window with no new code. A demo never makes
one.

### The format

The format is `D32_SFLOAT`. Later chapters also *read* the depth buffer in
shaders (Chapter 21's particles, Chapter 26's grass), so it must work both as a
depth attachment and as a sampled image. Vulkan's [required depth
formats](https://docs.vulkan.org/spec/latest/chapters/formats.html#formats-mandatory-features)
do not promise D32 by name, so the renderer checks once and reports a device that
cannot do it. **This is `VulkanRenderer.cpp`, above the namespace block:**

```cpp
// File scope, above the namespace block. Chapter 10: can this GPU render depth
// into `format` and sample it in a shader afterwards?
static bool supportsSampledDepth(VkPhysicalDevice physicalDevice, VkFormat format)
{
    const VkFormatFeatureFlags needed = VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT
                                      | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
    VkFormatProperties properties{};
    vkGetPhysicalDeviceFormatProperties(physicalDevice, format, &properties);
    return (properties.optimalTilingFeatures & needed) == needed;
}
```

and in `initialize`, in place of the `createSceneTarget` line:

```cpp
// Chapter 10: check the chosen sampled-depth format before allocating the targets.
if (!supportsSampledDepth(m_vulkan.PhysicalDevice(), m_sceneDepthFormat))
{
    return InitializationResult::failure("This GPU cannot render D32_SFLOAT depth and sample it afterwards.");
}
if (auto result = createSceneTarget(m_swapchain.extent()); !result) { return result; }
```

### How much precision it has, and where

Section 2's formula for the depth at distance `d` is `f/(f-n) · (1 - n/d)`: it
follows `1/d`, not `d`. **Work out the depth of points at 0.2 m, 1 m and 10 m**
with this chapter's defaults, `n = 0.1` and `f = 500`. Where does most of the range
go?

<details>
<summary>Check your numbers</summary>

| Distance `d` | Depth |
| --- | --- |
| 0.1 m (the near plane) | 0 |
| 0.2 m | 0.5 |
| 1 m | 0.9 |
| 10 m | 0.99 |
| 100 m | 0.999 |
| 500 m (the far plane) | 1 |

Half the range is spent on the 10 centimetres just beyond the near plane, and
from 10 m out to 500 m nearly the whole view shares the last 1%.

</details>

`D32_SFLOAT` can still separate surfaces 6 mm apart at 100 m, and 15 cm apart at
500 m: plenty for these scenes. With less, distant surfaces flicker through each
other, which is called "z-fighting". The lever you have is `n`, because precision
at every distance scales with it: **make the near plane as far out as the scene
allows.** 0.1 m suits a room-sized scene, and 0.01 m would cost a factor of ten
everywhere.

<details>
<summary>Aside: reverse-Z</summary>

Most modern engines swap the depth range (near at 1, far at 0, cleared to 0,
compared with `GREATER`), because floats are densest near 0, which then offsets
the `1/d` squeeze: the smallest gap depth can resolve becomes roughly a fixed
fraction of the distance, instead of growing with its square. The tutorial does
not: these scenes do not need it, and it would change the projection, the clear
value, the compare op, and every later reader of depth. Chapter 35 does it
inside one demo, whose view reaches 200 km, and shows each of those changes.

</details>

### The image and its view

The create-info is a twin of `sceneTargetInfo`, beside it above the namespace
block: `sceneDepthInfo(VkExtent2D extent, VkFormat format)`. Two fields differ.
Its `format` is the parameter, and its `usage` is
`VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT`,
without the color target's `STORAGE` and `TRANSFER_SRC`.

Four members go with the scene target's in `VulkanRenderer.h`:

```cpp
VkFormat              m_sceneDepthFormat     = VK_FORMAT_D32_SFLOAT;  // Chapter 10: checked in initialize
VkImage               m_sceneDepthImage      = VK_NULL_HANDLE;        // beside the scene target
VmaAllocation         m_sceneDepthAllocation = VK_NULL_HANDLE;
VkImageView           m_sceneDepthView       = VK_NULL_HANDLE;
```

`createSceneTarget` gains a second half, the color target's two steps once more.
It goes after `m_sceneView = sceneView;`, in place of the final
`return InitializationResult::success();`, and ends with that return itself:

```cpp
// Chapter 10: the depth target, the same way. Created here, so every path that
// rebuilds the color target - startup and recreateSwapchain - rebuilds it too.
const VkImageCreateInfo depthInfo = sceneDepthInfo(extent, m_sceneDepthFormat);
if (vmaCreateImage(m_context.allocator, &depthInfo, &allocationInfo,
                   &m_sceneDepthImage, &m_sceneDepthAllocation, nullptr) != VK_SUCCESS)
{
    return InitializationResult::failure("vmaCreateImage failed for the scene depth target.");
}

// A depth view names the DEPTH aspect; COLOR here is a validation error.
const VkImageViewCreateInfo depthViewInfo{
    .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
    .image            = m_sceneDepthImage,
    .viewType         = VK_IMAGE_VIEW_TYPE_2D,
    .format           = m_sceneDepthFormat,
    .subresourceRange = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1 },
};
VkImageView sceneDepthView = VK_NULL_HANDLE;
if (vkCreateImageView(m_device, &depthViewInfo, nullptr, &sceneDepthView) != VK_SUCCESS)
{
    return InitializationResult::failure("vkCreateImageView failed for the scene depth target.");
}
m_sceneDepthView = sceneDepthView;
return InitializationResult::success();
```

`destroySceneTarget` destroys both, in three places beside the color target's own
lines:

```cpp
// destroySceneTarget, Chapter 10's lines. Beside the color view's destroy:
vkDestroyImageView(m_device, m_sceneDepthView, nullptr);

// Inside the allocator check, beside the color image's:
vmaDestroyImage(m_context.allocator, m_sceneDepthImage, m_sceneDepthAllocation);

// And with the other resets at the end:
m_sceneDepthView       = VK_NULL_HANDLE;
m_sceneDepthImage      = VK_NULL_HANDLE;
m_sceneDepthAllocation = VK_NULL_HANDLE;
```

### What a demo sees of it

**This is `SceneTargets.h`:** `SceneTargets` gains two handles, with null
defaults,

```cpp
VkImage      depthImage = VK_NULL_HANDLE;   // Chapter 10: single-sample, also SAMPLED for later readers
VkImageView  depthView  = VK_NULL_HANDLE;
```

and `VulkanRenderer::sceneTargets` fills them. Its `.formats` line changes, and
two lines join the end of the initializer:

```cpp
        .formats    = SceneFormats{ .depth = m_sceneDepthFormat },   // Chapter 10: depth is on
```

```cpp
        .depthImage = m_sceneDepthImage,   // Chapter 10
        .depthView  = m_sceneDepthView,
```

`switchDemo` takes the `DemoContext`'s formats from `sceneTargets()`, so from now
on every demo's `Setup` is handed `formats.depth == D32_SFLOAT`. The triangle,
the gradient and the cubes already pass it on.

### The pipeline side

Nothing changes here: Chapter 6, section 8's `createGraphicsPipeline` builds this
state from `GraphicsPipelineDesc` whenever `depthFormat` is set.

```cpp
const VkPipelineDepthStencilStateCreateInfo depthStencil{
    .sType            = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
    .depthTestEnable  = desc.depthTest  ? VK_TRUE : VK_FALSE,
    .depthWriteEnable = desc.depthWrite ? VK_TRUE : VK_FALSE,
    .depthCompareOp   = desc.depthCompare,
};
```

- **`depthTestEnable`**: compare each fragment with the buffer, and discard the
  ones that fail.
- **`depthWriteEnable`**: write the depth of the ones that pass. An opaque object
  tests and writes. A transparent one (Chapter 21's particles) tests but does not
  write: walls hide it, but it does not hide what is behind it.
- **`depthCompareOp = LESS`**: "passes" means "nearer than what is there".

<a id="ch10-depth-pass"></a>

### Attempt CH10-depth-pass: clear it, use it, and wait for the last frame

One depth image serves both frames in flight. `beginScenePass` has to get it
ready and attach it, whenever the targets have a depth view:

- a barrier for the depth image, after the color target's, and
- a `VkRenderingAttachmentInfo` beside the color attachment, with
  `pDepthAttachment` pointing at it.

Work the barrier out with Chapter 4's three questions before you look anything
up. Who wrote this image last, and in which stages does a GPU read and write
depth? Who uses it next, and how? Does the old content matter? Then the
attachment: which value must every pixel start from, so that the first fragment
always passes `LESS`? And should the pass store the result, if a later chapter
will read it?

**Acceptance:** Checkpoint 5's list, with validation silent through resizing and
closing.

**Transfer:** Change the barrier's source access to `VK_ACCESS_2_NONE`. It looks
like the color target's first barrier now, which has `NONE` as well. Why is it
wrong here and right there, and what does the layer report? Put it back
afterwards.

<details>
<summary>Hint 1: two stages</summary>

A GPU tests depth before the fragment shader where it can, and after it where it
must: `EARLY_FRAGMENT_TESTS` and `LATE_FRAGMENT_TESTS`. Writes can come from
both, and the next frame's clear and tests happen in both.

</details>

<details>
<summary>Hint 2: a write after a write</summary>

The last frame *wrote* this image, and this frame's clear writes it again. So the
source side names the writes: `DEPTH_STENCIL_ATTACHMENT_WRITE`. The destination
side reads (the test) and writes.

</details>

<details>
<summary>Hint 3: layouts, aspect, values</summary>

From `UNDEFINED`, because the clear replaces everything, to
`DEPTH_ATTACHMENT_OPTIMAL`, with `VK_IMAGE_ASPECT_DEPTH_BIT` as the last argument.
Clear to 1.0, the far plane, and store.

</details>

<details>
<summary>Worked solution: <code>beginScenePass</code> with depth</summary>

The barrier, after the color target's and before the attachments:

```cpp
// Chapter 10: the depth target, every frame, before the pass that clears it.
// Chapter 04's "Depth attachment, start of frame" row. One depth image serves
// both frames in flight, so the last frame's depth writes must finish before
// this frame's clear - a write after a write, so both sides name the writes.
// UNDEFINED: the clear replaces whatever was there.
if (targets.depthView != VK_NULL_HANDLE)
{
    transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);
}
```

It is Chapter 4's cookbook row "Depth attachment, start of frame". The
attachment, beside the color one:

```cpp
// Cleared to 1.0, the far plane: every fragment that passes LESS is nearer
// than nothing at all. Stored, not discarded, because later chapters read it
// after the pass (particles in 21, the grass's occlusion culling in 26).
const VkRenderingAttachmentInfo depthAttachment{
    .sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
    .imageView   = targets.depthView,
    .imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
    .resolveMode = VK_RESOLVE_MODE_NONE,
    .loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR,
    .storeOp     = VK_ATTACHMENT_STORE_OP_STORE,
    .clearValue  = { .depthStencil = { 1.0f, 0 } },
};
```

and in the rendering info:

```cpp
    .pDepthAttachment     = targets.depthView != VK_NULL_HANDLE ? &depthAttachment : nullptr,
```

**Store, although Chapter 5 said a depth buffer nobody reads should not be:**
somebody will read this one. On hardware that really discards it, a `DONT_CARE`
store would hand Chapters 21 and 26 garbage.

**The transfer.** The layer reports `SYNC-HAZARD-WRITE-AFTER-WRITE` on the depth
image. The color target's last user only *read* it (the composite pass), and a
read has nothing to make available: waiting for its stage is enough. The depth
image's last user wrote it.

</details>

`endScenePass` stays as it is, but its comment in `SceneTargets.h` says what it
leaves behind now:

```cpp
// Ends the scope. Leaves the color target in COLOR_ATTACHMENT_OPTIMAL, last
// written at COLOR_ATTACHMENT_OUTPUT with COLOR_ATTACHMENT_WRITE, and the depth
// target in DEPTH_ATTACHMENT_OPTIMAL, last written at EARLY_ and
// LATE_FRAGMENT_TESTS with DEPTH_STENCIL_ATTACHMENT_WRITE (Chapter 10).
```

<details>
<summary>For Chapter 21 and later: who reads this image, and what they owe it</summary>

A later chapter that samples the depth image adds its own barrier to a read-only
layout after the pass, and **owns the return trip**: after its read, a barrier
back to `DEPTH_ATTACHMENT_OPTIMAL`, from its read stage with `NONE` access to the
fragment-test stages. That chains into this section's barrier in the next frame,
so `beginScenePass` never changes for a new reader.

</details>

<a id="cameras-depth-checkpoint"></a>

### Checkpoint 5: the field, right from every side

Build and run the Cubes demo again. Nothing in it changed, and now:

- every box is solid: its near faces in front, its far faces hidden;
- near cubes hide far ones from every side. Orbit all the way round to check;
- with "Depth test" unticked, section 8's picture comes back. Tick it again;
- validation stays silent through resizing and closing.

![The cube field from its starting camera, above and to one side, with the depth test on: a grid of boxes of different heights, tinted green at the far corner, blue down the left, orange down the right and pink and violet at the front. Every box is solid, and each near box hides the parts of the boxes behind it.](images/10-cubes-depth-on.png)

This is the finished reference program's Cubes demo at its starting view, at
1600 × 900 and without its panels.

---

<a id="cameras-flying"></a>

# Part 2 — Flying the camera (sections 10–12)

The orbit controller looks *at* one point. To move *through* a scene you want
W, A, S, D and mouse-look. That takes two things the window does not give yet
(section 10), the controller itself (section 11), and a way to switch between the
two controllers (section 12).

## 10. What the window must add

### A key let go over a panel

**Find the fault first.** Chapter 9's filter keeps from the demo whatever ImGui
wants. The user holds W, so the camera flies forward. Still holding it, they
click a panel, and ImGui wants the keyboard now. Then they let go of W. What
happens to the camera, and which events must the filter never drop?

<details>
<summary>Check your answer</summary>

The release is dropped, so the camera never hears it and flies on forever. No
release may be dropped. Letting one through can do no harm: if ImGui had taken
the press, the demo is told "not held", which it believes already.

</details>

**This is `main`'s event filter** (Chapter 9, section 7). The two `WantCapture`
lines move inside a test:

```cpp
            // A release is never filtered: if the press reached the demo, the
            // release must too, or the key stays held forever. The kind test is
            // needed because GLFW_RELEASE is 0, which is also the action of
            // every scroll and cursor event.
            const bool isRelease = event.action == GLFW_RELEASE &&
                                   (event.kind == window::EventKind::Key ||
                                    event.kind == window::EventKind::MouseButton);
            if (!isRelease)
            {
                if (io.WantCaptureMouse && event.isMouse())       { continue; }   // Chapter 07 section 4
                if (io.WantCaptureKeyboard && event.isKeyboard()) { continue; }
            }
```

GLFW itself sends a release for every held key when the window loses focus, so
alt-tabbing away with W held does not leave the camera flying either.

The keyboard half of the filter has one effect you meet at once. Chapter 7,
section 3 turned on ImGui's keyboard navigation, so after a click on a panel
ImGui keeps the keyboard: W, A, S, and D reach the demo only after you click once
on the scene.

### The cursor, captured

For mouse-look the cursor has to disappear, and no edge may stop it, or a turn would
end at the side of the screen. GLFW does this with
`GLFW_CURSOR_DISABLED`: the cursor is hidden, and `CursorPosition` events keep
coming as an unbounded *virtual* position. GLFW calls stay inside the `Window`
module, so this is a method on `GlfwWindow`, in the public section after
`setInputForwarding`:

```cpp
// Chapter 10: hide the cursor and stop it at no edge, for mouse-look.
// Cursor positions keep arriving, as an unbounded virtual position.
void setCursorCaptured(bool captured);
```

with a private member beside `m_forwarding`:

```cpp
bool               m_cursorCaptured = false;   // Chapter 10
```

and the function in `GlfwWindow.cpp`, before `drainEvents`:

```cpp
void GlfwWindow::setCursorCaptured(bool captured)
{
    // Called every frame; only a change reaches GLFW, which moves the real
    // cursor when it switches modes.
    if (captured == m_cursorCaptured) { return; }
    glfwSetInputMode(m_window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    m_cursorCaptured = captured;
}
```

A demo never receives the window. So the demo *says* whether it wants the cursor,
and `main` applies it. **This is `Source/PillowFort/Demos/Demo.h`**, gaining one
function at the end of the class:

```cpp
// Chapter 10: true while the demo wants the mouse to itself - hidden and
// unbounded, for mouse-look. Main applies it after Update. Not pure, so
// demos without a camera need not say anything.
virtual bool WantsCursorCaptured() const { return false; }
```

**And in `main`'s loop**, after the `if` block that calls the active demo's
`Update`:

```cpp
// Chapter 10: mouse-look hides the cursor and frees it from the window's
// edges for as long as the demo asks - and gives it back the moment it
// stops asking, or when there is no demo at all.
window.setCursorCaptured(renderer.demo() != nullptr && renderer.demo()->WantsCursorCaptured());
```

`main` asks every frame. That is what brings the cursor back in every case: the
button released, the controller switched, the demo switched away, or no demo at
all.

---

## 11. The fly controller

W, A, S, and D move forward, left, back, and right; Q and E move down and up;
Shift goes four times faster. Holding the right mouse button turns the camera
with the mouse, as in most 3D editors.

**Set up the class: `FlyController`**, in `Source/PillowFort/Scene/FlyController.h` and
`.cpp`. It is the orbit controller's twin, with the same two functions, so set it up
on your own, `HandleEvent` included. Two functions come on top: `WantsCursorCaptured`,
for section 10, and `ReleaseAll`, which forgets everything that is held, because a
controller that is switched away from never hears of the release. Its settings are
`moveSpeed`, 5 metres per second, `lookSensitivity`, 0.003 radians per pixel, and
`boostMultiplier`, 4. What is new is that keys are *held*: how do you keep track of
seven of them from press and release events, and what do you do with a repeat?

<details>
<summary>One way to set it up: <code>FlyController.h</code>, <code>HandleEvent</code> and <code>ReleaseAll</code></summary>

```cpp
// Source/PillowFort/Scene/FlyController.h
#pragma once

#include "PillowFort/Scene/Transform.h"
#include "PillowFort/Window/GlfwWindow.h"   // window::Event, and GLFW's key codes

#include <cstdint>

namespace pf::scene {

// W/S forward and back, A/D left and right, Q/E down and up, Shift to go
// faster; hold the right mouse button to look around. Holds input state only:
// the pose lives in the Transform that Update is handed.
class FlyController
{
public:
    float moveSpeed       = 5.0f;     // metres per second
    float lookSensitivity = 0.003f;   // radians per pixel of mouse movement
    float boostMultiplier = 4.0f;     // while Shift is held

    void HandleEvent(const window::Event& event);
    bool Update(float deltaSeconds, Transform& transform);   // true if it moved the transform
    bool WantsCursorCaptured() const { return m_looking; }
    void ReleaseAll();                                       // forget everything held

private:
    enum HeldKey : uint32_t
    {
        MoveForward = 1u << 0, MoveBack = 1u << 1, MoveLeft = 1u << 2, MoveRight = 1u << 3,
        MoveDown    = 1u << 4, MoveUp   = 1u << 5, Boost    = 1u << 6,
    };

    uint32_t m_held       = 0;       // HeldKey bits, from press and release events
    bool     m_looking    = false;   // right button down
    bool     m_haveCursor = false;   // a cursor position seen since the button went down
    double   m_cursorX    = 0.0;
    double   m_cursorY    = 0.0;
    float    m_pendingYaw   = 0.0f;  // radians, collected from events until the next Update
    float    m_pendingPitch = 0.0f;
};

} // namespace pf::scene
```

`FlyController.cpp` includes `FlyController.h` and `<algorithm>`:

```cpp
void FlyController::HandleEvent(const window::Event& event)
{
    if (event.kind == window::EventKind::Key)
    {
        uint32_t bit = 0;
        switch (event.code)
        {
        case GLFW_KEY_W:            bit = MoveForward; break;
        case GLFW_KEY_S:            bit = MoveBack;    break;
        case GLFW_KEY_A:            bit = MoveLeft;    break;
        case GLFW_KEY_D:            bit = MoveRight;   break;
        case GLFW_KEY_Q:            bit = MoveDown;    break;
        case GLFW_KEY_E:            bit = MoveUp;      break;
        case GLFW_KEY_LEFT_SHIFT:
        case GLFW_KEY_RIGHT_SHIFT:  bit = Boost;       break;
        default:                    return;
        }
        // REPEAT changes nothing: the key was already held.
        if (event.action == GLFW_PRESS)   { m_held |= bit; }
        if (event.action == GLFW_RELEASE) { m_held &= ~bit; }
    }
    else if (event.kind == window::EventKind::MouseButton && event.code == GLFW_MOUSE_BUTTON_RIGHT)
    {
        m_looking    = event.action == GLFW_PRESS;
        m_haveCursor = false;   // the next position is the reference, not a movement
    }
    else if (event.kind == window::EventKind::CursorPosition && m_looking)
    {
        if (m_haveCursor)
        {
            // Screen Y grows downward, so moving the mouse down looks down.
            m_pendingYaw   -= static_cast<float>(event.x - m_cursorX) * lookSensitivity;
            m_pendingPitch -= static_cast<float>(event.y - m_cursorY) * lookSensitivity;
        }
        m_cursorX    = event.x;
        m_cursorY    = event.y;
        m_haveCursor = true;
    }
}
```

```cpp
void FlyController::ReleaseAll()
{
    m_held         = 0;
    m_looking      = false;
    m_haveCursor   = false;
    m_pendingYaw   = 0.0f;
    m_pendingPitch = 0.0f;
}
```

One bit for each held key, set by a press and cleared by a release. Seven `bool`s would
do as well; with bits, all seven are forgotten in one assignment.

</details>

<a id="ch10-fly-motion"></a>

### Attempt CH10-fly-motion: make speed independent of frame rate and key count

Write `FlyController::Update`:

- Turn first, the way the orbit controller does: the pending turns are added to
  the angles read from the transform, and used up.
- Then move: along the camera's own forward and right for W, A, S and D, and along
  the world's up for Q and E.
- Opposite keys cancel, and W+D covers as much ground in a second as W alone.
- Ten updates of 0.1 s move the camera as far as one of a second.
- Shift multiplies the speed by `boostMultiplier`.
- Return true if the transform changed.

**Acceptance:** Measure the list before you fly. A few lines in the demo's
constructor are enough: make a controller and a `Transform`, hand the controller
`window::Event::key(GLFW_KEY_W, GLFW_PRESS, 0)` and events like it, call `Update`,
and log the position. After the releases, nothing moves any more. Take the lines
out afterwards.

**Transfer:** Turn the camera 90 degrees to the left and repeat the W+D test with
boost, for one second. Predict the direction in the world, and the distance.

<details>
<summary>Hint 1: add up the intent before measuring distance</summary>

Add and subtract the held directions, then normalize the sum. Normalizing each
key's direction alone would still leave a faster diagonal.

</details>

<details>
<summary>Hint 2: the transform remains the source of orientation</summary>

Read yaw and pitch from its rotation, add the pending mouse changes, clamp the
pitch and write the rotation back. Clear the pending changes. Then build the
movement from that new orientation.

</details>

<details>
<summary>Hint 3: handle zero intent before normalizing</summary>

Test `dot(direction, direction) > 0` before you normalize. Multiply the unit
direction by `moveSpeed`, the boost, and `deltaSeconds`. Q and E use `(0, 1, 0)`,
not the camera's pitched up vector.

</details>

<details>
<summary>Worked solution: fly-controller motion</summary>

```cpp
bool FlyController::Update(float deltaSeconds, Transform& transform)
{
    bool changed = false;

    // Look. The angles come from the transform every time, not from a copy kept
    // here, so anything else that turns the camera is respected.
    if (m_pendingYaw != 0.0f || m_pendingPitch != 0.0f)
    {
        YawPitch angles = yawPitchOf(transform.rotation);
        angles.yaw  += m_pendingYaw;
        angles.pitch = std::clamp(angles.pitch + m_pendingPitch, -MAX_PITCH, MAX_PITCH);
        transform.rotation = rotationFromYawPitch(angles);
        m_pendingYaw   = 0.0f;
        m_pendingPitch = 0.0f;
        changed = true;
    }

    // Move: along where the camera looks, and along world up for Q and E.
    glm::vec3 direction{ 0.0f };
    if (m_held & MoveForward) { direction += transform.Forward(); }
    if (m_held & MoveBack)    { direction -= transform.Forward(); }
    if (m_held & MoveRight)   { direction += transform.Right(); }
    if (m_held & MoveLeft)    { direction -= transform.Right(); }
    if (m_held & MoveUp)      { direction += glm::vec3(0.0f, 1.0f, 0.0f); }
    if (m_held & MoveDown)    { direction -= glm::vec3(0.0f, 1.0f, 0.0f); }

    if (glm::dot(direction, direction) > 0.0f)
    {
        // Normalized, so a diagonal is not faster than straight ahead; scaled by
        // the frame's duration, so speed does not depend on the frame rate.
        const float speed = moveSpeed * ((m_held & Boost) ? boostMultiplier : 1.0f);
        transform.translation += glm::normalize(direction) * speed * deltaSeconds;
        changed = true;
    }
    return changed;
}
```

Forward follows the view, pitch included: looking up and pressing W climbs, while
Q and E move along the world's up. A walking controller would flatten forward
onto the ground instead. Chapter 9 caps `deltaSeconds` at 0.1 s, so the frame
after a pause does not teleport the camera.

For the transfer: turned to the left, forward is −X and right is −Z. W+D with
boost covers 5 · 4 = 20 m in a second, along `(-1, 0, -1)` made one unit long: to
`(-14.1, 0, -14.1)`.

</details>

### Checkpoint 6: flying

Fly before there is a panel: for this one run the demo gets a fly controller beside
its orbit. In `CubesDemo.h`, include `"PillowFort/Scene/FlyController.h"`, and add
a member after `m_orbit`:

```cpp
    scene::FlyController   m_fly;   // checkpoint 6 only
```

and section 10's function after `Teardown`:

```cpp
    bool                 WantsCursorCaptured() const override { return m_fly.WantsCursorCaptured(); }
```

In `Update`, both `m_orbit` become `m_fly`. Regenerate, build, and run
`SandboxGame --demo Cubes`:

- Click once on the scene (section 10), and move with W, A, S, D, Q and E, faster
  with Shift.
- Hold the right mouse button and look around. The cursor disappears. When you let
  go, it comes back at the place where you pressed the button.
- Hold W, click a panel's title bar while still holding it, and release W: the
  camera stops.

---

## 12. Both controllers, and their panel

Every demo with a camera from here on wants both controllers, one active at a
time, and a panel to pick between them. So the pair has one home, in `Scene`.

### What the orbit controller needs for it

To the demo both controllers should look alike. So give `OrbitController` the two
functions that only the fly controller has so far, `ReleaseAll` and
`WantsCursorCaptured`. Does orbiting need the cursor to itself?

It needs a third one, **for a switch from flying to orbiting without a jump.** You fly
somewhere, looking at something, and switch to Orbit. Section 6's transfer showed what
happens at the first drag if nothing is done: the camera snaps back to the sphere round
the old target. So the switch has to move the target. Where to? Write it as
`Retarget(camera)`, which takes the camera's transform.

<details>
<summary>Check your three functions</summary>

Orbiting works with a visible cursor: you see what you drag, and a drag that ends at the
side of the screen is taken up again. And the new target goes straight ahead of the
camera, at the orbit's distance. Then the camera is already on the new sphere, and the
view does not move.

In `OrbitController.h`, after `Update`:

```cpp
    bool WantsCursorCaptured() const { return false; }       // the cursor stays visible while dragging
    void ReleaseAll();

    // Put the target `distance` in front of the camera, so that switching to
    // orbiting does not move the view.
    void Retarget(const Transform& camera);
```

In `OrbitController.cpp`:

```cpp
void OrbitController::ReleaseAll()
{
    m_dragging     = false;
    m_haveCursor   = false;
    m_pendingYaw   = 0.0f;
    m_pendingPitch = 0.0f;
    m_pendingZoom  = 0.0f;
}
```

```cpp
void OrbitController::Retarget(const Transform& camera)
{
    target = camera.translation + camera.Forward() * distance;
}
```

</details>

### The pair

**Set up the struct: `CameraControls`**, in `Source/PillowFort/Scene/CameraControls.h`
and `.cpp`. It holds both controllers, `fly` and `orbit`, and `active`, a
`ControllerKind`: an `enum class` beside the struct, `Fly` or, to begin with, `Orbit`. A
demo should not have to ask which one that is. So to the demo the pair looks like one
controller: it has the same four functions, and hands each call on. A fifth,
`Select(kind, current)`, switches to the other controller, for a camera that stands at
the transform `current`. What must it do so that no key stays held and the view does not
jump? And what if the kind picked is already the active one?

<details>
<summary>One way to set it up: <code>CameraControls.h</code> and its functions</summary>

```cpp
// Source/PillowFort/Scene/CameraControls.h
#pragma once

#include "PillowFort/Scene/Camera.h"
#include "PillowFort/Scene/FlyController.h"
#include "PillowFort/Scene/OrbitController.h"

namespace pf::scene {

enum class ControllerKind { Fly, Orbit };

// What every camera-driving demo owns. Only the active controller sees input.
struct CameraControls
{
    ControllerKind  active = ControllerKind::Orbit;
    FlyController   fly;
    OrbitController orbit;

    void HandleEvent(const window::Event& event);
    bool Update(float deltaSeconds, Transform& transform);
    bool WantsCursorCaptured() const;
    void ReleaseAll()
    {
        fly.ReleaseAll();
        orbit.ReleaseAll();
    }

    // Switch controllers without a jump: the old one forgets what was held, and
    // an orbit starts around a point in front of where the camera already looks.
    void Select(ControllerKind kind, const Transform& current);
};

// One ImGui window, "Camera". Edits the projection and the controllers, and
// shows where the camera is. True if anything changed.
bool drawCameraPanel(Camera& camera, CameraControls& controls, const Transform& cameraTransform);

} // namespace pf::scene
```

`CameraControls.cpp` includes `CameraControls.h`:

```cpp
void CameraControls::HandleEvent(const window::Event& event)
{
    if (active == ControllerKind::Fly) { fly.HandleEvent(event); }
    else                               { orbit.HandleEvent(event); }
}
```

```cpp
bool CameraControls::Update(float deltaSeconds, Transform& transform)
{
    return active == ControllerKind::Fly ? fly.Update(deltaSeconds, transform)
                                         : orbit.Update(deltaSeconds, transform);
}
```

```cpp
bool CameraControls::WantsCursorCaptured() const
{
    return active == ControllerKind::Fly && fly.WantsCursorCaptured();
}
```

```cpp
void CameraControls::Select(ControllerKind kind, const Transform& current)
{
    if (kind == active) { return; }
    ReleaseAll();
    if (kind == ControllerKind::Orbit) { orbit.Retarget(current); }
    active = kind;
}
```

- **Picking the active kind again does nothing.** Otherwise a click on Fly while you fly
  would let go of the keys you hold.
- `WantsCursorCaptured` asks only the fly controller, because the orbit's answer is
  always no.

</details>

The panel is given. It is a free function beside the data it edits, as in Chapter 7,
section 9. The header in the fold above declares it already. In a header of your own,
include `Camera.h`, and declare it after the struct:

```cpp
bool drawCameraPanel(Camera& camera, CameraControls& controls, const Transform& cameraTransform);
```

In `CameraControls.cpp` it needs `"PillowFort/DebugPanels/DemoPanel.h"`, `<imgui.h>` and
`<algorithm>`:

```cpp
bool drawCameraPanel(Camera& camera, CameraControls& controls, const Transform& cameraTransform)
{
    bool changed = false;
    ImGui::SetNextWindowPos(debug_panels::uiPosition(10.0f, 260.0f), ImGuiCond_FirstUseEver);   // below "Frame" and its UI scale row
    debug_panels::stopNextWindowAtScreenBottom();
    if (ImGui::Begin("Camera"))
    {
        // Degrees in the UI, radians in the struct.
        float fovDegrees = glm::degrees(camera.verticalFov);
        if (debug_panels::sliderFloat("Vertical FOV", &fovDegrees, 20.0f, 120.0f, "%.0f deg", ImGuiSliderFlags_AlwaysClamp))
        {
            camera.verticalFov = glm::radians(fovDegrees);
            changed = true;
        }
        // Logarithmic: the interesting values of both span orders of magnitude.
        changed |= debug_panels::sliderFloat("Near", &camera.nearPlane, 0.01f, 10.0f, "%.3f m",
                                             ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
        changed |= debug_panels::sliderFloat("Far", &camera.farPlane, 10.0f, 5000.0f, "%.0f m",
                                             ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
        camera.farPlane = std::max(camera.farPlane, camera.nearPlane * 2.0f);   // keep near < far

        ImGui::Separator();
        int kind = controls.active == ControllerKind::Fly ? 0 : 1;
        const bool flyPicked   = ImGui::RadioButton("Fly", &kind, 0);
        ImGui::SameLine();
        const bool orbitPicked = ImGui::RadioButton("Orbit", &kind, 1);
        if (flyPicked || orbitPicked)
        {
            controls.Select(kind == 0 ? ControllerKind::Fly : ControllerKind::Orbit, cameraTransform);
            changed = true;
        }

        if (controls.active == ControllerKind::Fly)
        {
            ImGui::TextUnformatted("WASD move, Q/E down/up, Shift faster");
            ImGui::TextUnformatted("Hold the right mouse button to look");
            changed |= debug_panels::sliderFloat("Speed", &controls.fly.moveSpeed, 0.5f, 50.0f, "%.1f m/s",
                                                 ImGuiSliderFlags_Logarithmic);
        }
        else
        {
            ImGui::TextUnformatted("Drag with left mouse to orbit, scroll to zoom");
            const glm::vec3& target = controls.orbit.target;
            ImGui::Text("Target:    %.2f, %.2f, %.2f", target.x, target.y, target.z);
            ImGui::Text("Distance:  %.2f m", controls.orbit.distance);
        }

        const glm::vec3& position = cameraTransform.translation;
        ImGui::Text("Position:  %.2f, %.2f, %.2f", position.x, position.y, position.z);
    }
    ImGui::End();
    return changed;
}
```

Far is kept above Near, because `n = f` divides by zero in the projection.
`AlwaysClamp` also holds a typed number to the range, so that nobody types a near
plane or a field of view of 0.

### The cubes, with both

`CubesDemo` swaps its two controllers for the pair. In `CubesDemo.h`,
`#include "PillowFort/Scene/CameraControls.h"` replaces the two controllers'
includes, and one member replaces `m_orbit` and `m_fly`:

```cpp
    scene::CameraControls m_controls;
```

After `Teardown` come two functions now. `Deactivate` is Chapter 9's hook, called
just before every `Teardown`: a key held at that moment must be forgotten, or it
is still held when the demo comes back.

```cpp
    bool                 WantsCursorCaptured() const override { return m_controls.WantsCursorCaptured(); }
    void                 Deactivate() override { m_controls.ReleaseAll(); }
```

In the constructor every `m_orbit` becomes `m_controls.orbit`, and one line comes
first:

```cpp
    m_controls.active          = scene::ControllerKind::Orbit;
```

`Update`'s first lines, through the controller's `Update` call, become:

```cpp
    // Input first, then the panel: both may move the camera, and Record draws
    // whatever the transform says afterwards.
    for (const window::Event& event : input.events)
    {
        m_controls.HandleEvent(event);
    }
    m_controls.Update(input.deltaSeconds, m_camera.transform);
    scene::drawCameraPanel(m_camera, m_controls, m_camera.transform);
```

<a id="cameras-fly-checkpoint"></a>

### Checkpoint 7: both cameras

Regenerate, build, and run. In the Camera panel, which on a scaled display may lie
under the Cubes panel until you maximize the window:

- Switch between Fly and Orbit. The view must not jump either way.
- Change the field of view, and how fast you fly.
- With Orbit, scroll in until the nearest cubes are a few metres away, then drag
  Near up towards 10 m: cubes nearer than the near plane are cut away, and one
  that straddles it is sliced open. Drag it back to 0.1 m.

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| Nothing visible, no validation errors | The camera is inside or behind everything: check the Position line in the Camera panel |
| "This GPU cannot render D32_SFLOAT depth and sample it afterwards." at startup | The selected device/driver did not report the required attachment and sampled-format capabilities (section 9); inspect that query and try another available GPU with `--gpu` |
| Validation: the pipeline's depth attachment format does not match the rendering's | A pipeline built without `depthFormat = context.formats.depth` drawing in a pass that now has depth |
| Validation: image view aspect / format mismatch on the depth view | The view was created with `VK_IMAGE_ASPECT_COLOR_BIT` |
| `SYNC-HAZARD-WRITE-AFTER-WRITE` on the depth image | The depth barrier's source access is `NONE`, or the barrier is missing |
| Boxes look hollow, and far cubes are drawn over near ones from one side | The depth test is off — the Cubes panel's checkbox — or the pipeline has `depthTest` but not `depthWrite`, or the pass has no depth at all: `sceneTargets` does not fill `formats.depth` and the depth view (section 9) |
| The view snaps when the right button is pressed | The first cursor position after the press was used as a movement instead of a reference |
| The camera keeps moving after a key is released while a panel has focus | Section 10's release rule is missing from the event filter |
| The cursor stays hidden after looking around | `setCursorCaptured` is not called every frame, or not after `Update` |
| Movement is faster at a higher frame rate | Speed not multiplied by `deltaSeconds` |
| The camera jumps when switching from fly to orbit | `Select` did not `Retarget` |

---

## Exit check

- [ ] Section 9's weakened barrier was reported, and is back as it was.
- [ ] Switch from Cubes to the triangle and back: the camera is where you left it.
- [ ] Work out the depth at 10 m again, with Near at 1 m: 0.90 instead of 0.99. You can
      say what gets better by that, and what you lose close to the camera.

Next: [11 — Meshes](11-Meshes.md)
