# 16 — Lights

**Goal:** the lights in a USD file light your scene: a sun, lamps, a spot, panels, a sky. You
move them and turn them up while you look. And where the picture gets too bright for a
screen, it stays a picture.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, end of section 2 | A light as data, and how much light it sends | Numbers in the log |
| 2, end of section 3 | The importer reads lights | The file's own sun shines, and you turn it by its node |
| 3, end of section 4 | A list of lights on the graphics card | The same picture: a list with one sun in it |
| 4, in section 5 | Each lamp as a point | Every light in its color, but the spot has no edge |
| [5, end of section 5](#lights-checkpoint) | Cones, panels, a limit | Six different lights |
| 6, end of section 6 | Exposure and a tone curve | What was burnt out gets its color back |
| 7, end of section 7 | An inspector for lights, and markers | You arrange the lights yourself |

**ROADMAP:** step 17.

**Module:**

- `Source/PillowFort/Scene/` (`pf::scene`): `Light`, a component of a node like a mesh or a
  camera, and `LightItem`, the same light worked out for the shader. No Vulkan in it.
- `Source/PillowFort/UsdImport/UsdImport.cpp` (`pf::usd_import`): from USD's lights to these.
- `Source/PillowFort/VulkanGraphics/` (`pf::vulkan_graphics`): a buffer with the lights in
  `SceneRenderer`, and exposure and a tone curve in `VulkanRenderer`.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter)
lists what is taught here: solid angles, units of light and the inverse-square law (section
2); a soft end, and `smoothstep` (section 5); stops, and tone curves (section 6). You need
Chapter 15, section 9: radiance, irradiance and Lambert's 1/π.

**Prerequisites:** Chapter 15, built and running. From earlier chapters:

- [Chapter 8, section 5](08-Resources-And-Descriptors.md#5-push-constants-the-imgui-slider-path):
  push constants. And [section 6](08-Resources-And-Descriptors.md#6-descriptor-sets): one copy
  of a buffer for each frame, because the graphics card may still be reading the last one.
- [Chapter 9, section 6](09-Demo-Harness.md#guarded-float-widgets): the guarded sliders.
- [Chapter 10, section 7](10-Cameras-And-Depth.md#7-the-per-frame-buffer): set 0, which gets a
  second binding.
- Chapter 11: `SceneRenderer`, the sun in `FrameData`, and `ColorSpace.h`.
- Chapter 12: nodes and their components, `CollectDraws`, and the inspector.
- Chapter 14: `importPrim`, `asXformable`, and the file's node with its axes and units.

Sections 2, 4 and 6 add files, so rerun `GenerateProjects.bat` there.

---

## What you are actually writing

![A light's route through the engine: importLight turns each UsdLux light type into a scene::Light on a node, and every frame, in the demo's Record, Scene::CollectLights resolves each against its node's world matrix into LightItems plus the ambient, which SceneRenderer::WriteLights writes into this frame's light buffer. Mesh.frag.glsl loops over the lights, and Composite.frag.glsl applies exposure and the tone curve and encodes.](images/light-route.svg)

A light takes the way that a material took in Chapter 15, with one difference. A material goes
to the graphics card once. The lights go there in **every frame**, because you may have moved
one of them, or a node above it.

> **Jump:** what the graphics card read about the scene was either loaded once, like the
> meshes, or one small block in each frame, like the camera. The lights are something new: a
> **list**, written again in each frame, and its length depends on the scene. So it gets
> another kind of buffer, with a number at its front that says how many follow, and the
> shader runs through them. Chapter 19's instances and Chapter 21's particles are lists,
> too. They keep their number elsewhere.

---

## 1. UsdLux, and what each light becomes here

Open `Assets/Scenes/LightTest.usda` in the viewer. A floor and three balls, and the log says that
five types of prims were skipped. The scene is lit by the sun from the panel, as every scene since
Chapter 11.

These are two of the six lights in the file:

```usda
def SphereLight "Bulb"
{
    float inputs:intensity = 40
    bool inputs:normalize = 1
    float inputs:radius = 0.1
    bool inputs:enableColorTemperature = 1
    float inputs:colorTemperature = 2700
    double3 xformOp:translate = (-3, 2.5, 1.5)
    uniform token[] xformOpOrder = ["xformOp:translate"]
}

def SphereLight "Spot" (
    prepend apiSchemas = ["ShapingAPI"]
)
{
    color3f inputs:color = (0.4, 0.6, 1)
    float inputs:intensity = 200
    bool inputs:normalize = 1
    float inputs:radius = 0.05
    float inputs:shaping:cone:angle = 20
    float inputs:shaping:cone:softness = 0.3
    float3 xformOp:rotateXYZ = (-90, 0, 0)
    double3 xformOp:translate = (0, 4, 3)
    uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:rotateXYZ"]
}
```

**Work it out:**

1. Which of the inputs do you understand without any explanation?
2. The spot's node is turned by −90° about X. A light shines along its own −Z, as a camera looks
   along it. Where does this one shine?
3. Nothing in the file is called `direction`. Why not?

<details>
<summary>Check your answers</summary>

1. Probably the color, the radius and the cone. `intensity` is a number of *what*? That is section
   2, and so is `normalize`.
2. Straight down. −90° about X turns −Z into −Y.
3. A light is a prim like any other. Its node says where it is and how it is turned. So it can hang
   on a car.

</details>

The inputs that all lights share:

| Input | When the file says nothing | What it is |
| --- | --- | --- |
| `intensity` | 1, but 50,000 for a `DistantLight` | How bright (section 2) |
| `exposure` | 0 | The same once more, in **stops**: each stop doubles it. The light is `intensity · 2^exposure` |
| `color` | (1, 1, 1) | Linear, and multiplied with it |
| `enableColorTemperature`, `colorTemperature` | off, 6500 | The color of something that glows, in kelvin. 6500 is white, 2700 a light bulb |
| `normalize` | off | Keeps the light's *power* the same when you make it larger (section 2) |

And the types:

| Type | What it is | What it becomes here |
| --- | --- | --- |
| `DistantLight` | A light infinitely far away, along −Z: the sun. `angle` is how large it looks | A sun |
| `SphereLight` | A glowing ball | A lamp, which gets weaker with the distance. With `ShapingAPI`, a spot |
| `RectLight` | A glowing rectangle that shines along −Z | A lamp in its middle that shines to the front (section 5) |
| `DiskLight` | A glowing disk, the same way | The same |
| `DomeLight` | Light from everywhere: a sky, with or without a picture of it | The ambient light, one color. The sky itself comes in Chapters 23 and 24 |
| `CylinderLight`, `GeometryLight`, `PortalLight` | | Skipped, with a warning |

`ShapingAPI` gives a lamp a cone: `cone:angle` is the angle from its axis to its edge, and
`cone:softness` says how much of the cone fades out. Here only a `SphereLight` can have one.
On a panel or a disk it is ignored.

<details>
<summary>What is not read</summary>

`diffuse` and `specular`, which make one half of a light weaker than the other; the cone's
`focus`; and an IES file, which describes how a real lamp sends its light. Nothing warns you
about them.

</details>

---

## 2. Light units, and lights as scene data

> **Jump:** a color was a number from 0 to 1 until now, and 1 was white. From here on light
> is measured. A floor under a lamp sends back 2.2, and sunshine in summer brings 100,000
> (that is counted in *lux*). The numbers no longer say how bright something is on the
> screen. They say how much light there is, and the screen becomes a camera that has to be
> set for it (section 6). Until then a scene with correct lights will burn out to white.

### What `intensity` measures

USD defines it by what a camera sees: **a light of intensity 1, looked at directly, gives a pixel of
1.0.** That is the *radiance* of the light, how bright its surface looks. (USD says *nit*, the
unit for the same thing as an eye sees it. The numbers are the same here.)

The shader needs something else. It stands at a point of the floor and asks how much light *arrives*
there, which is the irradiance *E*. Between the two is one idea.

A **solid angle** says how much of your surroundings something covers. Put a ball with the radius 1
around you, and look which area of it is hidden. All around you is 4π, for that is the surface of
the ball. The half above a floor is 2π.

![A ball of radius r at distance d sends light through a narrow cone to a shaded point inside a sphere of radius 1, covering a small patch of that sphere. The patch's area, about pi r squared over d squared, is the ball's solid angle.](images/solid-angle-of-a-ball.svg)

A lamp of radius *r* looks like a disk with the area π*r*². At the distance *d* it covers
about π*r*² / *d*². And if something with the radiance *L* covers a small solid angle Ω
straight in front of a surface, it brings *E* = *L* · Ω.

**Work it out:** a bulb has a radius of 5 cm and an intensity of 1000. How much light arrives on a
floor 2 m below it? And at 4 m?

<details>
<summary>Check your answer</summary>

Ω = π · 0.05² / 2² = 0.00196, so *E* = 1000 · 0.00196 = 2.0. At twice the distance it covers
a quarter, so 0.5.

That is the **inverse-square law**. *L* · π*r*² belongs to the lamp and does not change,
here 7.9. It is called the **radiant intensity** *I*, and *E* = *I* / *d*². The shader
divides by *d*² itself, so *I* is what it should get. (As a person sees it, *E* is counted
in **lux** and *I* in **candela**.)

</details>

**What `normalize` does.** Without it, a bulb of twice the size sends four times as much
light. With it, the intensity is divided by the surface of the lamp, 4π*r*² for a ball, and
it always sends the same. **Work it out:** what is *I* then?

<details>
<summary>Check your answer</summary>

(`intensity` / 4π*r*²) · π*r*² = `intensity` / 4. The radius is gone. The bulb in the file
has *I* = 40 / 4 = 10.

</details>

**What happens when you go closer and closer?** *I* / *d*² grows without end. **Work it
out:** a point that touches the lamp sees nothing but lamp, half of its surroundings. How
much light can arrive at most? (Chapter 15, section 9 had the number: an even sky of
radiance *L* brings π*L*.)

<details>
<summary>Check your answer</summary>

π*L*. And with *I* = *L*π*r*² that is *I* / *r*². So it is enough never to let the distance
get below the radius, and the lamp's own surface gets the right value.

</details>

**A sky** brings π*L* to every point that sees all of it. A matt surface sends color / π of
that back, so color · *L*. That is just what Chapter 11 called the ambient light. So the
radiance of a `DomeLight` *is* the ambient color.

The other types follow the same way. A flat panel sends *I* = *L* · area along its axis, and
less to the side. A sun covers so little of the sky that all of its light comes from one
direction, and it is given as *E* directly. This table is all that the code has to know,
with `I0 = intensity · 2^exposure · color · tint`:

| Type | What the shader gets | `normalize` off | `normalize` on |
| --- | --- | --- | --- |
| Distant | *E* | `I0 · π sin²(angle / 2)` | `I0` |
| Sphere | *I* | `I0 · π r²` | `I0 / 4` |
| Rect | *I* along its axis | `I0 · width · height` | `I0` |
| Disk | *I* along its axis | `I0 · π r²` | `I0` |
| Dome | *L* from everywhere | `I0 · the average of its picture` | the same |

All lengths are in metres of the world: a lamp below a scaled node is a larger lamp.

(The solid angle of the real sun is only 0.00007. That is why USD gives a `DistantLight` an
intensity of 50,000 when the file says nothing, and not 1.)

### Color temperature

A filament that glows at 2700 K is orange, daylight at 6500 K is white, and above that it
gets blue. The next functions are a formula that somebody fitted to the computed color of a
glowing body. Take them as a black box: kelvin in, a color out. It changes the color of a
light, and not how bright it is.

```cpp
// Source/PillowFort/Scene/Light.cpp - file scope, above the namespace block. The chromaticity
// (x, y) of a blackbody at `kelvin`: Kang et al. 2002's fit to the Planckian locus, valid
// 1667 K to 25000 K.
static glm::vec2 planckianChromaticity(float kelvin)
{
    const double t  = std::clamp(static_cast<double>(kelvin), 1667.0, 25000.0);
    const double t2 = t * t;
    const double t3 = t2 * t;
    const double x  = t <= 4000.0
        ? -0.2661239e9 / t3 - 0.2343589e6 / t2 + 0.8776956e3 / t + 0.179910
        : -3.0258469e9 / t3 + 2.1070379e6 / t2 + 0.2226347e3 / t + 0.240390;
    const double x2 = x * x;
    const double x3 = x2 * x;
    const double y  = t <= 2222.0 ? -1.1063814 * x3 - 1.34811020 * x2 + 2.18555832 * x - 0.20219683
                    : t <= 4000.0 ? -0.9549476 * x3 - 1.37418593 * x2 + 2.09137015 * x - 0.16748867
                    :                3.0817580 * x3 - 5.87338670 * x2 + 3.75112997 * x - 0.37001483;
    return glm::vec2(static_cast<float>(x), static_cast<float>(y));
}

// File scope, above the namespace block. Chromaticity at luminance 1 -> linear Rec. 709 (sRGB's
// primaries, D65 white): xyY -> XYZ, then the standard XYZ -> RGB matrix.
static glm::vec3 chromaticityToLinearRgb(glm::vec2 xy)
{
    const glm::vec3 xyz(xy.x / xy.y, 1.0f, (1.0f - xy.x - xy.y) / xy.y);
    return glm::vec3( 3.2404542f * xyz.x - 1.5371385f * xyz.y - 0.4985314f * xyz.z,
                     -0.9692660f * xyz.x + 1.8760108f * xyz.y + 0.0415560f * xyz.z,
                      0.0556434f * xyz.x - 0.2040259f * xyz.y + 1.0572252f * xyz.z);
}
```

```cpp
// Light.cpp, inside namespace pf::scene.
glm::vec3 colorTemperatureToRgb(float kelvin)
{
    const glm::vec3 white = chromaticityToLinearRgb(planckianChromaticity(6500.0f));
    const glm::vec3 tint  = glm::max(chromaticityToLinearRgb(planckianChromaticity(kelvin)) / white,
                                     glm::vec3(0.0f));
    const float luminance = glm::dot(tint, glm::vec3(0.2126f, 0.7152f, 0.0722f));   // Rec. 709 luma
    return tint / luminance;
}
```

At 2700 K that gives (1.87, 0.82, 0.19). It works from 1667 K to 25,000 K. What is below
shows the color of 1667 K. (Pixar uses a table that differs a little.)

### `Light`, the component

A light keeps what the file says, as a material does. So the inspector shows the numbers of
the file, and changing one is like changing the file. `Source/PillowFort/Scene/Light.h`:

```cpp
// Source/PillowFort/Scene/Light.h
#pragma once

#include <glm/glm.hpp>

#include <cstdint>

namespace pf::scene {

enum class LightType : uint32_t { Distant = 0, Sphere = 1, Rect = 2, Disk = 3, Dome = 4 };

// A UsdLux light, as authored: the node's transform places it, and it emits along the
// node's local -Z. Lengths are in the light's local units; resolveLight scales them by the
// node's world scale.
struct Light
{
    LightType type      = LightType::Sphere;
    glm::vec3 color     { 1.0f };      // linear
    float     intensity = 1.0f;        // nits
    float     exposure  = 0.0f;        // stops: brightness * 2^exposure
    bool      normalize = false;       // divide by the light's size (section 2)
    bool      enableColorTemperature = false;
    float     colorTemperature       = 6500.0f;   // kelvin; 6500 is white

    float angle  = 0.53f;              // Distant: angular diameter, degrees
    float radius = 0.5f;               // Sphere, Disk
    float width  = 1.0f;               // Rect, local X
    float height = 1.0f;               // Rect, local Y

    bool  shaping      = false;        // ShapingAPI: a cone
    float coneAngle    = 90.0f;        // half-angle, degrees
    float coneSoftness = 0.0f;         // fraction of the cone that fades, 0-1

    glm::vec3 domeTextureAverage{ 1.0f };   // Dome: the image's mean, multiplying color

    float range = 0.0f;                // where the light's reach ends, metres; 0 = automatic
};

// One light resolved to world space and to the quantities the shader uses (section 2's table).
// Plain data, so a demo without a Scene can build one by hand.
struct LightItem
{
    LightType type      = LightType::Distant;
    glm::vec3 position  { 0.0f };               // world; unused by Distant
    glm::vec3 direction { 0.0f, -1.0f, 0.0f };  // world, unit: the way the light travels (node -Z)
    glm::vec3 emission  { 0.0f };               // Distant: irradiance. Sphere: radiant intensity.
                                                // Rect, Disk: intensity along `direction`. Dome: luminance
    float     radius    = 0.0f;                 // Sphere: radius. Rect, Disk: sqrt(area / pi)
    float     range     = 0.0f;                 // the falloff window's end; unused by Distant
    float     cosOuter  = -2.0f;                // spot cone, as cosines: -2 and -1 mean "no cone"
    float     cosInner  = -1.0f;
};

LightItem resolveLight(const Light& light, const glm::mat4& world);
glm::vec3 colorTemperatureToRgb(float kelvin);   // linear Rec. 709 tint, luminance 1, white at 6500 K

} // namespace pf::scene
```

`LightItem` is what comes out when a light is worked out for one frame: in the world, and in
the units of the shader.

`range` is not from USD. A lamp lights the whole universe, only very weakly. Here its light
ends somewhere. Section 5 makes that end soft. And Chapter 22 needs it, to ask only those
lamps that are near.

<a id="ch16-resolve-light"></a>

### Attempt CH16-resolve-light: from what the file says to what the shader needs

Write `resolveLight`, in `Light.cpp`.

- Position and direction come from the matrix of the node: the fourth column, and the third
  turned round. The matrix may have a scale in it (Chapter 14's file node has 0.01 for a
  file in centimetres). The direction must be 1 long all the same.
- The lengths grow with the scale. A ball that is scaled differently in each direction is
  still taken as a ball, with the mean of all three. A disk takes the mean of x and y, and a
  panel x for its width and y for its height.
- What else goes into a `LightItem` for each type stands in its comments. A panel has a
  `radius`, too: that of a disk of the same area.
- The rest is the table. The angles of a file may be nonsense: keep both between 0° and
  180°. A sun with an angle of 0 is allowed. It counts as if `normalize` were on.
- `range`: if the light has one, take it. If not, take the distance at which *I* / *d*² has
  fallen to 0.01, for the strongest of the three colors.
- The cone of a ball is kept as two cosines. `cosOuter` is the cosine of `coneAngle`, where
  the light is gone. Full strength begins at `cosOuter + (1 − cosOuter) · softness`. Keep
  these two at least 0.0001 apart, because section 5 divides by their distance.

**Acceptance:** Checkpoint 1.

**Transfer:** you add one stop of exposure to a lamp. What happens to its `emission`, and
what to its automatic `range`?

<details>
<summary>Hint 1: the scale in a matrix</summary>

The length of a column is the scale along that axis. Divide by it, or normalize, and only
the direction is left.

</details>

<details>
<summary>Hint 2: what all types share</summary>

Compute `I0`, with exposure and tint, the position and the direction first. Then a `switch`
over the type.

</details>

<details>
<summary>Hint 3: solve for the distance</summary>

*I* / *d*² = 0.01, so *d* = √(*I* / 0.01). A sun and a sky have no range. Return before that.

</details>

<details>
<summary>Worked solution: <code>resolveLight</code></summary>

```cpp
// Light.cpp, inside namespace pf::scene. Includes Light.h, <glm/gtc/constants.hpp>, <algorithm>,
// and <cmath>.
LightItem resolveLight(const Light& light, const glm::mat4& world)
{
    const float pi = glm::pi<float>();
    const glm::vec3 scale(glm::length(glm::vec3(world[0])), glm::length(glm::vec3(world[1])),
                          glm::length(glm::vec3(world[2])));

    glm::vec3 base = light.color * light.intensity * std::exp2(light.exposure);
    if (light.enableColorTemperature) { base *= colorTemperatureToRgb(light.colorTemperature); }

    LightItem item{
        .type      = light.type,
        .position  = glm::vec3(world[3]),
        .direction = glm::normalize(-glm::vec3(world[2])),
    };

    switch (light.type)
    {
    case LightType::Distant:
    {
        // The sun's disk: a cosine-weighted solid angle of pi sin^2(angle / 2), at most a hemisphere.
        const float sinHalf = std::sin(glm::radians(std::clamp(light.angle, 0.0f, 180.0f)) * 0.5f);
        item.emission = (light.normalize || sinHalf == 0.0f) ? base : base * pi * sinHalf * sinHalf;
        return item;   // no position, range, or cone
    }
    case LightType::Sphere:
    {
        const float radius = light.radius * (scale.x + scale.y + scale.z) / 3.0f;
        item.radius   = radius;
        item.emission = light.normalize ? base * 0.25f : base * pi * radius * radius;
        if (light.shaping)
        {
            // Blender's (and Cycles') spot blend: the cone fades over the inner `softness`
            // fraction of its cosine range.
            const float cosOuter = std::cos(glm::radians(std::clamp(light.coneAngle, 0.0f, 180.0f)));
            item.cosOuter = cosOuter;
            item.cosInner = std::max(cosOuter + (1.0f - cosOuter) * light.coneSoftness, cosOuter + 1e-4f);
        }
        break;
    }
    case LightType::Rect:
    {
        const float area = light.width * scale.x * light.height * scale.y;
        item.radius   = std::sqrt(area / pi);
        item.emission = light.normalize ? base : base * area;
        break;
    }
    case LightType::Disk:
    {
        const float radius = light.radius * (scale.x + scale.y) * 0.5f;
        item.radius   = radius;
        item.emission = light.normalize ? base : base * pi * radius * radius;
        break;
    }
    case LightType::Dome:
        item.emission = base * light.domeTextureAverage;   // luminance from every direction
        return item;
    }

    // Automatic range: where I / d^2 falls to 0.01.
    const float strongest = std::max({ item.emission.r, item.emission.g, item.emission.b });
    item.range = light.range > 0.0f ? light.range : std::sqrt(std::max(strongest, 0.0f) / 0.01f);
    return item;
}
```

**The transfer.** The emission doubles, and the range grows by √2.

</details>

### Lights in the scene graph

A light belongs to a node, as a mesh and a camera do. **Write it** after their pattern: a
number in `Node`, a list in `Scene`, and five functions.

```cpp
// Scene/Scene.h, in struct Node (Chapter 16):
uint32_t light = NO_COMPONENT;   // index into the Scene's lights
```

```cpp
// Scene/Scene.h, added to Scene's public section after the materials (Chapter 16). Written like
// Chapter 12's camera functions. Scene.h gains #include "PillowFort/Scene/Light.h".
uint32_t     AddLight(const Light& light);
void         SetLight(NodeIndex node, uint32_t light);
std::size_t  LightCount() const { return m_lights.size(); }
Light&       GetLight(uint32_t light);
const Light& GetLight(uint32_t light) const;

// Every visible light, resolved with its node's world matrix: the frame's light list.
// Visible dome lights are summed into `ambient` instead. Returns false when the scene has no
// dome light at all.
bool CollectLights(std::vector<LightItem>& out, glm::vec3& ambient) const;
```

`CollectLights` is the only one that is more than a line. It goes through the tree from the
root, as `CollectDraws` does, and leaves out what hangs below an invisible node. So you turn
a lamp off by hiding it. Skies are not put into the list but added up. And the order of the
file must stay, because the first sun in the list will be *the* sun (section 4).

**Work it out:** `CollectLights` returns whether the scene has a sky *at all*, visible or
not. Why does it not simply say whether one is shining?

<details>
<summary>Check your answer</summary>

If a file has no sky, the viewer should help out with its own ambient light. If you *hide*
the sky, you want to see the scene without it, and no help.

</details>

<details>
<summary>The member and the functions</summary>

```cpp
// Scene.h, private, after m_materials (Chapter 16).
std::vector<Light> m_lights;
```

```cpp
// Scene.cpp, inside namespace pf::scene (Chapter 16): the component functions, as for cameras.
uint32_t Scene::AddLight(const Light& light)
{
    m_lights.push_back(light);
    return static_cast<uint32_t>(m_lights.size() - 1);
}

void Scene::SetLight(NodeIndex node, uint32_t light)
{
    assert(node < m_nodes.size() && (light == NO_COMPONENT || light < m_lights.size()));
    m_nodes[node].light = light;
}

Light&       Scene::GetLight(uint32_t light)       { return m_lights.at(light); }
const Light& Scene::GetLight(uint32_t light) const { return m_lights.at(light); }
```

(Have you typed Chapter 63? Then this assert, too, asks `IsAlive(node)` in place of `node < m_nodes.size()`.)

```cpp
// Scene.cpp, inside namespace pf::scene (Chapter 16): the frame's light list.
bool Scene::CollectLights(std::vector<LightItem>& out, glm::vec3& ambient) const
{
    out.clear();
    ambient = glm::vec3(0.0f);

    std::vector<NodeIndex> stack{ ROOT_NODE };
    while (!stack.empty())
    {
        const Node& node = m_nodes[stack.back()];
        stack.pop_back();
        if (!node.visible) { continue; }   // the whole subtree is hidden

        if (node.light != NO_COMPONENT)
        {
            const LightItem item = resolveLight(m_lights[node.light], node.world);
            if (item.type == LightType::Dome) { ambient += item.emission; }
            else                              { out.push_back(item); }
        }
        // Reversed, so children come out of the stack in authored order: the first
        // DistantLight in the file stays first, which makes it the sun (section 4).
        stack.insert(stack.end(), node.children.rbegin(), node.children.rend());
    }

    // Whether the scene HAS a sky, visible or not.
    return std::any_of(m_lights.begin(), m_lights.end(),
                       [](const Light& light) { return light.type == LightType::Dome; });
}
```

A stack takes out last what went in first. That is why the children go in backwards.

</details>

### Checkpoint 1: numbers

Run `GenerateProjects.bat`. Put this at the start of `main`, for this check only, and
**predict** all it prints:

```cpp
    // Checkpoint 1 only. Needs "PillowFort/Scene/Light.h", <glm/gtc/matrix_transform.hpp>.
    for (const bool normalize : { true, false })
    {
        for (const float scale : { 1.0f, 2.0f })
        {
            const scene::Light     bulb{ .type = scene::LightType::Sphere, .intensity = 40.0f, .normalize = normalize, .radius = 0.1f };
            const scene::LightItem item = scene::resolveLight(bulb, glm::scale(glm::mat4(1.0f), glm::vec3(scale)));
            Log::info(std::format("normalize {}, scale {}: radius {:.1f}, intensity {:.2f}, range {:.1f}, direction {:.2f} long", normalize, scale,
                                  item.radius, item.emission.r, item.range, glm::length(item.direction)).c_str());
        }
    }
    const glm::vec3 warm = scene::colorTemperatureToRgb(2700.0f);
    Log::info(std::format("2700 K: {:.2f} {:.2f} {:.2f}", warm.r, warm.g, warm.b).c_str());
```

<details>
<summary>What it prints</summary>

```text
[INFO] normalize true, scale 1: radius 0.1, intensity 10.00, range 31.6, direction 1.00 long
[INFO] normalize true, scale 2: radius 0.2, intensity 10.00, range 31.6, direction 1.00 long
[INFO] normalize false, scale 1: radius 0.1, intensity 1.26, range 11.2, direction 1.00 long
[INFO] normalize false, scale 2: radius 0.2, intensity 5.03, range 22.4, direction 1.00 long
[INFO] 2700 K: 1.87 0.82 0.19
```

40 · π · 0.1² = 1.26, and with twice the radius four times that. √(10 / 0.01) = 31.6.

</details>

Take it out again.

---

## 3. Importing UsdLux

Everything here goes into `UsdImport.cpp`, above `asXformable`. That function comes first:
it lists the types whose transform the importer reads (Chapter 14, section 3), and the
lights are missing from it. Without these lines the walk goes on skipping every light.

```cpp
// UsdImport.cpp, in asXformable (Chapter 16): the light types join Chapter 14's list.
if (const auto* light = prim.as<tinyusdz::DistantLight>()) { return light; }
if (const auto* light = prim.as<tinyusdz::SphereLight>())  { return light; }
if (const auto* light = prim.as<tinyusdz::RectLight>())    { return light; }
if (const auto* light = prim.as<tinyusdz::DiskLight>())    { return light; }
if (const auto* light = prim.as<tinyusdz::DomeLight>())    { return light; }
```

All lights in TinyUSDZ share one struct with the common inputs, `LightAPI`. It has a gap,
and it is worth understanding. For each type of prim the library has a table of the inputs
that it knows. The tables are not complete: for a `SphereLight` it has `color`, `intensity`
and the radius. What it does not know is not lost. It is kept, unread, in a list called
`props`.

**Work it out:** you read `normalize` from the struct, as you would any attribute. The file
says 1, the library has not filled it in, and it is still
0. What does the bulb of the file look like then?

<details>
<summary>Check your answer</summary>

Without `normalize` it has *I* = 40 · π · 0.1² = 1.26 in place of 10. So it is eight times
too dim. The color temperature is missing as well, and it is white and not orange. And
nothing says a word.

</details>

So one function looks in both places, and every input is read with it:

```cpp
// UsdImport.cpp - file scope, above the namespace block (Chapter 16). One UsdLux input: the
// typed attribute when TinyUSDZ parsed it, else the property it left in the prim's `props`.
// `value` keeps its default when neither is authored.
template <typename T>
static void readLightInput(const tinyusdz::TypedAttributeWithFallback<tinyusdz::Animatable<T>>& attribute,
                           const std::map<std::string, tinyusdz::Property>& props, const char* name, T& value)
{
    if (attribute.authored())
    {
        attribute.get_value().get_default(&value);
        return;
    }
    const auto found = props.find(name);
    if (found != props.end() && found->second.is_attribute())
    {
        found->second.get_attribute().get_value(&value);
    }
}
```

```cpp
// UsdImport.cpp - file scope, above the namespace block (Chapter 16). The inputs every UsdLux
// light shares. `props` is the light prim's own: BoundableLight's and NonboundableLight's.
static void readLightApi(const tinyusdz::LightAPI& api, const std::map<std::string, tinyusdz::Property>& props,
                         pf::scene::Light& light)
{
    tinyusdz::value::color3f color{ 1.0f, 1.0f, 1.0f };
    readLightInput(api.color, props, "inputs:color", color);
    light.color = glm::vec3(color.r, color.g, color.b);
    readLightInput(api.intensity, props, "inputs:intensity", light.intensity);
    readLightInput(api.exposure, props, "inputs:exposure", light.exposure);
    readLightInput(api.normalize, props, "inputs:normalize", light.normalize);
    readLightInput(api.enableColorTemperature, props, "inputs:enableColorTemperature", light.enableColorTemperature);
    readLightInput(api.colorTemperature, props, "inputs:colorTemperature", light.colorTemperature);

    // ShapingAPI's cone, when authored (every type that can have one parses it). An unauthored
    // cone is 90 degrees, which would cut away the light's back half - so "not authored" means
    // "no cone", not "90".
    if (api.shapingConeAngle.authored())
    {
        light.shaping = true;
        api.shapingConeAngle.get_value().get_default(&light.coneAngle);
        api.shapingConeSoftness.get_value().get_default(&light.coneSoftness);
    }
}
```

(The cone is read only when the file has one. Without a cone a lamp shines everywhere, and
USD's default of 90° would cut its back half away.)

### A picture of the sky

A `DomeLight` may have a picture of the sky all around, in the format `.hdr`, whose numbers
can be larger than 1. This chapter wants one color from it: the average.

**Work it out:** such a picture is a map like a map of the world. Its rows are latitudes,
and the topmost row is a single point of the sky, stretched to the full width. What is wrong
with the average of all its pixels? What would you do?

<details>
<summary>Check your answer</summary>

The rows near the top and the bottom would count far too much. Each row is a ring round the
sphere, and near the pole it is small. Its size goes with the sine of the angle from the
pole. So multiply each row by that sine, and divide by the sum of all the sines.

</details>

```cpp
// UsdImport.cpp - file scope, above the namespace block (Chapter 16). The mean of a lat-long
// HDR environment over the sphere, each row weighted by the solid angle it covers. (1, 1, 1)
// when there is no usable image. Uses Chapter 15's readAssetBytes.
static glm::vec3 domeTextureAverage(const ImportContext& context, const tinyusdz::DomeLight& dome)
{
    tinyusdz::value::AssetPath asset;
    const auto file = dome.file.get_value();
    if (!file || !file.value().get_default(&asset) || asset.GetAssetPath().empty()) { return glm::vec3(1.0f); }

    const std::vector<uint8_t> bytes = readAssetBytes(context, asset.GetAssetPath());
    auto decoded = tinyusdz::image::LoadImageFromMemory(bytes.data(), bytes.size(), asset.GetAssetPath());
    if (bytes.empty() || !decoded || decoded.value().image.format != tinyusdz::Image::PixelFormat::Float ||
        decoded.value().image.channels != 4)
    {
        Log::warning(std::format("Dome light image {} is not a readable HDR image; using its color alone.",
                                 asset.GetAssetPath()).c_str());
        return glm::vec3(1.0f);
    }
    const tinyusdz::Image& image = decoded.value().image;
    const float* texels = reinterpret_cast<const float*>(image.data.data());

    glm::dvec3 sum(0.0);
    double     weightSum = 0.0;
    for (int y = 0; y < image.height; ++y)
    {
        const double weight = std::sin(glm::pi<double>() * (y + 0.5) / image.height);   // the row's share of the sphere
        for (int x = 0; x < image.width; ++x)
        {
            const float* texel = texels + (static_cast<size_t>(y) * image.width + x) * 4;
            sum       += weight * glm::dvec3(texel[0], texel[1], texel[2]);
            weightSum += weight;
        }
    }
    return glm::vec3(sum / weightSum);
}
```

It needs `<glm/gtc/constants.hpp>`. A picture that cannot be read gives a warning, and the
color of the light alone counts.

### One light

**Write `importLight`**: for each of the five types the common inputs, its own sizes, and
its type. Then the light is added to the scene and to the node. It returns `false` for every
other prim.

```cpp
static bool importLight(ImportContext& context, const tinyusdz::Prim& prim, pf::scene::NodeIndex node);
```

There is one more gap. USD says that a `DistantLight` without an intensity has 50,000.
TinyUSDZ says 1, as for every light. So ask `intensity.authored()`, which says whether the
file has the value. And a ball with a radius of 0 that is not normalized sends no light at
all: warn about it.

<details>
<summary><code>importLight</code></summary>

```cpp
// UsdImport.cpp - file scope, above the namespace block (Chapter 16). One UsdLux prim -> a
// pf::scene::Light on `node`. Returns false for light types this renderer does not draw.
static bool importLight(ImportContext& context, const tinyusdz::Prim& prim, pf::scene::NodeIndex node)
{
    pf::scene::Light light;
    if (const auto* distant = prim.as<tinyusdz::DistantLight>())
    {
        readLightApi(*distant, distant->props, light);
        light.type = pf::scene::LightType::Distant;
        if (!distant->intensity.authored()) { light.intensity = 50000.0f; }   // the schema's default; see above
        distant->angle.get_value().get_default(&light.angle);
    }
    else if (const auto* sphere = prim.as<tinyusdz::SphereLight>())
    {
        readLightApi(*sphere, sphere->props, light);
        light.type = pf::scene::LightType::Sphere;
        sphere->radius.get_value().get_default(&light.radius);
        if (light.radius <= 0.0f && !light.normalize)
        {
            Log::warning(std::format("{}: a sphere light of radius 0 without normalize emits nothing.",
                                     prim.absolute_path().full_path_name()).c_str());
        }
    }
    else if (const auto* rect = prim.as<tinyusdz::RectLight>())
    {
        readLightApi(*rect, rect->props, light);
        light.type = pf::scene::LightType::Rect;
        rect->width.get_value().get_default(&light.width);
        rect->height.get_value().get_default(&light.height);
    }
    else if (const auto* disk = prim.as<tinyusdz::DiskLight>())
    {
        readLightApi(*disk, disk->props, light);
        light.type = pf::scene::LightType::Disk;
        disk->radius.get_value().get_default(&light.radius);
    }
    else if (const auto* dome = prim.as<tinyusdz::DomeLight>())
    {
        readLightApi(*dome, dome->props, light);
        light.type               = pf::scene::LightType::Dome;
        light.domeTextureAverage = domeTextureAverage(context, *dome);
    }
    else
    {
        return false;
    }
    context.scene.SetLight(node, context.scene.AddLight(light));
    return true;
}
```

</details>

In `importPrim` it comes after the camera. The node is there already, with its transform:

```cpp
// UsdImport.cpp, in importPrim's dispatch, after the camera branch (Chapter 16).
else if (importLight(context, prim, node))
{
    // a light component on this prim's node
}
```

**Work it out:** a file in centimetres with Z up has lights in it, too. What has to be
converted here?

<details>
<summary>Check your answer</summary>

Nothing. The file's node turns and scales everything below it. The direction of a light is
its node's −Z in the *world*, and `resolveLight` takes the lengths from the matrix of the
world. `intensity` stays as it is: how bright a surface looks does not depend on the unit in
which you measure it.

(One thing is open. With `normalize` the intensity is divided by the area of the lamp, and
nobody says in which unit that area is meant. This importer takes square metres. A
normalized lamp from a file in centimetres may come out 10,000 times too bright.)

</details>

### Checkpoint 2: the file's sun

The shader knows one sun and one ambient color, in `FrameData`. That is enough for a first
look. In the viewer's header, with the other lists of a frame:

```cpp
// Demos/UsdViewer/UsdViewerDemo.h, private, with the scene's other per-frame lists (Chapter 16).
std::vector<scene::LightItem> m_lights;   // rebuilt every Record; a member so its storage is reused
```

and in `Record`, right before `WriteFrameData`:

```cpp
    // For now: the file's sun and sky in place of the panel's. Section 4 takes this out again.
    glm::vec3 sky{ 0.0f };
    if (m_scene.CollectLights(m_lights, sky)) { frameData.ambientColor = glm::vec4(sky, 0.0f); }
    if (m_scene.LightCount() > 0) { frameData.sunColor = glm::vec4(0.0f); }   // the panel's sun is for files without lights
    for (const scene::LightItem& light : m_lights)
    {
        if (light.type != scene::LightType::Distant) { continue; }
        frameData.sunDirection = glm::vec4(light.direction, 0.0f);
        frameData.sunColor     = glm::vec4(light.emission / glm::pi<float>(), 0.0f);   // irradiance / pi, as in Chapter 11
        break;
    }
```

(`glm::pi` is in `<glm/gtc/constants.hpp>`.)

Build, and open `LightTest.usda`. The warnings are gone. The picture is a little darker, and
otherwise nearly the same, because this sun stands close to where the panel's stood. But it
is the file's: the sliders in the panel do nothing now. Select the node `Sun` and turn it,
about X and about Y. The light on the balls moves, and so do the highlights. Hide `Sun`,
then `Sky`, and it is dark. The other four lights are in the list, and nobody asks for them
yet.

---

## 4. The light buffer

The list goes into a buffer at binding 1 of set 0, beside the camera's. There is one for
each frame in flight, and it is written in every `Record`.

**Work it out:** the camera's block is a uniform buffer. Why not this one? A uniform block
has a fixed size, and a device has to allow only 16 KiB of it. One light takes 80 bytes, and
the front of the buffer 32. How much do 256 lights need?

<details>
<summary>Check your answer</summary>

32 + 256 · 80 = 20,512 bytes, more than every device has to allow. And in a **storage
buffer** the last member may be an array without a size, `lights[]`. The shader reads as
many of them as the number at the front says.

</details>

The structs for both languages go into `SharedShaderTypes.h` after `MaterialParameters` and
its asserts. The closing brace of the namespace moves below them once more:

```c
/* Shaders/Include/SharedShaderTypes.h - Chapter 16. LightData::type values: scene::LightType's. */
#define LIGHT_DISTANT 0u
#define LIGHT_SPHERE  1u   /* point lights, and spot lights: a sphere with a cone */
#define LIGHT_RECT    2u
#define LIGHT_DISK    3u

/* One light, std430, in the set 0 binding 1 storage buffer. A LightItem, packed. */
struct LightData
{
    vec4 position;    /*  0  xyz world position; unused by distant lights */
    vec4 direction;   /* 16  xyz unit world direction the light travels: the node's -Z */
    vec4 emission;    /* 32  rgb: irradiance (distant), intensity (sphere, rect, disk) */
    vec4 shape;       /* 48  x radius, y range, z cos(cone outer), w cos(cone inner) */
    uint type;        /* 64  LIGHT_* */
    uint padding0;    /* 68  keeps the size a multiple of 16 */
    uint padding1;    /* 72 */
    uint padding2;    /* 76 */
};                    /* 80 */

/* The front of the light buffer. */
struct LightBufferHeader
{
    vec4 ambient;     /*  0  rgb: constant light from every direction (dome lights) */
    uint count;       /* 16  how many LightData follow */
    int  sunIndex;    /* 20  the first distant light, or -1: Chapter 17 shadows it */
    uint padding0;    /* 24 */
    uint padding1;    /* 28 */
};                    /* 32 */

#ifdef __cplusplus
    static_assert(sizeof(LightData) == 80, "LightData layout drifted.");
    static_assert(offsetof(LightData, type) == 64, "LightData alignment drifted.");
    static_assert(sizeof(LightBufferHeader) == 32, "LightBufferHeader layout drifted.");
    }
#endif
```

**One of the lights is *the* sun.** Chapter 17 gives it a shadow. It is the first distant
light in the list, and the front of the buffer says which one that is. So the CPU, which
prepares the shadow, and the shader mean the same light.

`SceneRenderer.h` gets a number, two functions and three members. It includes
`"PillowFort/Scene/Light.h"` and `<optional>`:

```cpp
// Source/PillowFort/VulkanGraphics/SceneRenderer.h - Chapter 16's additions. The header gains
// #include "PillowFort/Scene/Light.h" (LightItem) and <optional>; SceneRenderer.cpp gains <algorithm>.
inline constexpr uint32_t MAX_LIGHTS = 256;   // per frame; more are dropped with a warning

class SceneRenderer
{
public:
    // ...Chapters 10, 11, and 15 unchanged...

    // In Record only, after the frame's fence wait - like WriteFrameData. Fills this frame's
    // light buffer: `lights` in order (the first Distant one becomes the sun, section 4),
    // `ambient` as the constant light from every direction.
    [[nodiscard]] InitializationResult WriteLights(uint32_t frameIndex, std::span<const scene::LightItem> lights, glm::vec3 ambient);

    // The direction the sun's light travels (world, unit) as WriteLights last wrote it for this
    // frame slot, or nullopt when the list had no Distant light. Chapter 17 fits its shadow
    // cascades to it, after WriteLights in the same Record.
    std::optional<glm::vec3> SunDirection(uint32_t frameIndex) const { return m_sunDirection[frameIndex]; }

private:
    // Chapter 16: binding 1, one buffer per frame in flight, persistently mapped.
    std::array<AllocatedBuffer, FRAMES_IN_FLIGHT>          m_lightBuffers;
    std::array<std::optional<glm::vec3>, FRAMES_IN_FLIGHT> m_sunDirection{};
    bool                                                   m_warnedTooManyLights = false;
};
```

<a id="ch16-light-list"></a>

### Attempt CH16-light-list: a list in every frame

Two parts. You have done the first once already, for the camera, in Chapter 10.

**`CreateFrameResources` gets a second binding.** A storage buffer at binding 1, for the
vertex and the fragment stage. A place for it in the pool. And for each frame a buffer that
is large enough for the front and 256 lights, stays mapped, and is written into the set. Put
an empty list into it at once. Why? `DestroyFrameResources` takes the buffers back.

**`WriteLights` fills it:**

- The front has the ambient color, the number of lights and the index of the sun, −1 if
  there is none.
- Each `LightItem` becomes a `LightData`. `shape` holds the radius, the range and the two cosines.
- More than 256 lights: take the first 256, and warn, but only once. This function runs in
  every frame.
- Numbers can be too large for a `float`: an intensity of 1000 with an exposure of 120. Look
  at *every* number before you write anything. If one of them is not finite
  (`std::isfinite`), the function fails and says which light it was. A message is better
  than a black picture.
- Remember the direction of the sun for `SunDirection`.

**Acceptance:** Checkpoint 3.

**Transfer:** `WriteLights` writes the buffer while the graphics card draws. Why is there no
danger, and no barrier?

<details>
<summary>Hint 1: a demo that never calls it</summary>

Its buffer would hold whatever was in that memory before, and the shader would take some
number from it as the number of lights.

</details>

<details>
<summary>Hint 2: where the lights begin</summary>

At byte 32, right behind the front. Take the mapped pointer as `std::byte*`, add
`sizeof(shared::LightBufferHeader)`, and view the rest as `shared::LightData*`.

</details>

<details>
<summary>Hint 3: the order</summary>

Check, count, write the lights and find the sun on the way. Then write the front, because
only now you know it. Then flush, as `WriteFrameData` does.

</details>

<details>
<summary>Worked solution: the second binding, and <code>WriteLights</code></summary>

In `CreateFrameResources`, the binding and the place in the pool:

```cpp
// SceneRenderer.cpp, CreateFrameResources (Chapter 16): binding 1 joins the set 0 layout's
// binding array, after Chapter 10's binding 0.
{ .binding         = 1,
  .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
  .descriptorCount = 1,
  .stageFlags      = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT },
```

```cpp
// The pool gains one storage buffer descriptor per frame in flight (Chapter 16):
{ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, FRAMES_IN_FLIGHT },
```

At its end:

```cpp
// At the end of CreateFrameResources, after Chapter 10's loop over the frames (Chapter 16): each
// frame's light buffer, sized for a full header and MAX_LIGHTS lights, starting empty, and
// written into that frame's set.
constexpr VkDeviceSize lightBufferSize = sizeof(shared::LightBufferHeader) + MAX_LIGHTS * sizeof(shared::LightData);
for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i)
{
    m_lightBuffers[i] = createBuffer(m_context, lightBufferSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true);
    if (m_lightBuffers[i].buffer == VK_NULL_HANDLE || m_lightBuffers[i].allocation == VK_NULL_HANDLE ||
        m_lightBuffers[i].mapped == nullptr || m_lightBuffers[i].size < lightBufferSize)
    {
        return InitializationResult::failure("Creating a light buffer failed.");
    }
    // An empty list until the first WriteLights: a demo that never calls it draws unlit, not garbage.
    const shared::LightBufferHeader empty{ .ambient = glm::vec4(0.0f), .count = 0, .sunIndex = -1,
                                           .padding0 = 0, .padding1 = 0 };
    std::memcpy(m_lightBuffers[i].mapped, &empty, sizeof(empty));
    if (vmaFlushAllocation(m_context.allocator, m_lightBuffers[i].allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        return InitializationResult::failure("Flushing the initial empty light buffer failed.");
    }

    const VkDescriptorBufferInfo lightInfo{
        .buffer = m_lightBuffers[i].buffer,
        .offset = 0,
        .range  = lightBufferSize,
    };
    const VkWriteDescriptorSet write{
        .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet          = m_frameSets[i],
        .dstBinding      = 1,
        .descriptorCount = 1,
        .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        .pBufferInfo     = &lightInfo,
    };
    vkUpdateDescriptorSets(m_context.device, 1, &write, 0, nullptr);
}
```

In `DestroyFrameResources`:

```cpp
// DestroyFrameResources, after Chapter 10's loop over m_frameBuffers (Chapter 16).
for (AllocatedBuffer& buffer : m_lightBuffers)
{
    destroyBuffer(m_context, buffer);
}
m_sunDirection = {};
```

And the function. `SceneRenderer.cpp` includes `<algorithm>` and `<cmath>` for it:

```cpp
// SceneRenderer.cpp, inside namespace pf::vulkan_graphics (Chapter 16).
InitializationResult SceneRenderer::WriteLights(uint32_t frameIndex, std::span<const scene::LightItem> lights,
                                glm::vec3 ambient)
{
    if (frameIndex >= m_lightBuffers.size())
    {
        return InitializationResult::failure("Light frame slot is out of range.");
    }
    const uint32_t count = static_cast<uint32_t>(std::min<size_t>(lights.size(), MAX_LIGHTS));

    const AllocatedBuffer& buffer = m_lightBuffers[frameIndex];
    const VkDeviceSize required = sizeof(shared::LightBufferHeader) + VkDeviceSize(count) * sizeof(shared::LightData);
    if (buffer.buffer == VK_NULL_HANDLE || buffer.allocation == VK_NULL_HANDLE ||
        buffer.mapped == nullptr || buffer.size < required)
    {
        return InitializationResult::failure("Light frame buffer is not mapped or is too small.");
    }

    // Authored fields can be finite while resolution overflows. Validate the full
    // supplied list before publishing a prefix or mutating warning/sun state.
    const auto finite3 = [](glm::vec3 value) {
        return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
    };
    if (!finite3(ambient))
    {
        return InitializationResult::failure("Scene ambient lighting must contain finite values.");
    }
    for (size_t i = 0; i < lights.size(); ++i)
    {
        const scene::LightItem& light = lights[i];
        if (!finite3(light.position) || !finite3(light.direction) || !finite3(light.emission) ||
            !std::isfinite(light.radius) || !std::isfinite(light.range) ||
            !std::isfinite(light.cosOuter) || !std::isfinite(light.cosInner))
        {
            return InitializationResult::failure(std::format("Resolved scene light {} contains non-finite values.", i));
        }
    }
    if (lights.size() > MAX_LIGHTS && !m_warnedTooManyLights)
    {
        Log::warning(std::format("{} lights; only the first {} are drawn.", lights.size(), MAX_LIGHTS).c_str());
        m_warnedTooManyLights = true;
    }

    auto* bytes = static_cast<std::byte*>(m_lightBuffers[frameIndex].mapped);
    auto* data  = reinterpret_cast<shared::LightData*>(bytes + sizeof(shared::LightBufferHeader));
    int32_t sunIndex = -1;
    for (uint32_t i = 0; i < count; ++i)
    {
        const scene::LightItem& light = lights[i];
        if (sunIndex < 0 && light.type == scene::LightType::Distant) { sunIndex = static_cast<int32_t>(i); }
        data[i] = shared::LightData{
            .position    = glm::vec4(light.position, 1.0f),
            .direction   = glm::vec4(light.direction, 0.0f),
            .emission    = glm::vec4(light.emission, 0.0f),
            .shape       = glm::vec4(light.radius, light.range, light.cosOuter, light.cosInner),
            .type        = static_cast<uint32_t>(light.type),
            .padding0    = 0,
            .padding1    = 0,
            .padding2    = 0,
        };
    }

    const shared::LightBufferHeader header{
        .ambient  = glm::vec4(ambient, 0.0f),
        .count    = count,
        .sunIndex = sunIndex,
        .padding0 = 0,
        .padding1 = 0,
    };
    std::memcpy(bytes, &header, sizeof(header));
    if (vmaFlushAllocation(m_context.allocator, buffer.allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        return InitializationResult::failure("Flushing the light frame data failed.");
    }

    // The CPU's copy of the same choice, for Chapter 17's cascade fitting.
    m_sunDirection[frameIndex] = sunIndex >= 0 ? std::optional<glm::vec3>(lights[sunIndex].direction)
                                               : std::nullopt;
    return InitializationResult::success();
}
```

(The vertex stage is for Chapter 22, which draws a glow around each lamp.)

**The transfer.** Each frame in flight has a buffer of its own, and `Record` runs only after
the fence of the frame that used it last. And what the CPU writes before `vkQueueSubmit2` is
visible to everything in that submission (Chapter 10, section 7).

</details>

### The shader reads the list

`Shaders/Include/Lights.glsl` holds the shader's side. For now it knows only suns:

```glsl
// Shaders/Include/Lights.glsl - Chapter 16. Set 0 binding 1, and how much light arrives from
// one of its lights. Included, never compiled on its own.
#ifndef PF_LIGHTS_GLSL
#define PF_LIGHTS_GLSL

#include "SharedShaderTypes.h"

layout(std430, set = 0, binding = 1) readonly buffer LightBuffer
{
    LightBufferHeader lightHeader;
    LightData         lights[];
};

// For now: suns only. Section 5 adds the lamps.
vec3 lightIrradiance(LightData light, vec3 worldPosition, out vec3 L)
{
    L = -light.direction.xyz;
    return light.type == LIGHT_DISTANT ? light.emission.rgb : vec3(0.0);
}

#endif
```

`Mesh.frag.glsl` includes it after `PreviewSurface.glsl`:

```glsl
#include "Lights.glsl"
```

and the lines that compute `V`, `L` and `color` from the sun in `FrameData` become a loop:

```glsl
    // Mesh.frag.glsl, main() - Chapter 16: replaces Chapter 15's single sun. Every light in the
    // buffer, then the constant ambient light, then emission.
    vec3 V = normalize(frame.cameraPosition.xyz - worldPosition);
    vec3 color = evaluateAmbient(s, lightHeader.ambient.rgb, occlusion) + emissive;
    for (uint i = 0u; i < lightHeader.count; ++i)
    {
        vec3 L;
        vec3 irradiance = lightIrradiance(lights[i], worldPosition, L);
        color += evaluatePreviewSurface(s, N, V, L, irradiance);
    }
```

The BRDF did not change at all. It gets one light after the other.

### Every demo writes its list

The three demos lit their meshes with the sun in `FrameData`, and the shader does not look
there any more. So each has to write a list now. For the Meshes demo and the Scene graph
demo that is a list of one. The lines are the same in both, right after `WriteFrameData`:

```cpp
// Demos/Meshes/MeshesDemo.cpp and Demos/SceneGraph/SceneGraphDemo.cpp, in Record, right after
// WriteFrameData(frame.frameIndex, frameData) (Chapter 16): FrameData's sun, as a light.
// glm::pi comes from <glm/gtc/constants.hpp>.
const scene::LightItem sun{
    .type      = scene::LightType::Distant,
    .direction = glm::vec3(frameData.sunDirection),
    .emission  = glm::pi<float>() * glm::vec3(frameData.sunColor),
};
if (auto result = m_sceneRenderer.WriteLights(frame.frameIndex, std::span(&sun, 1), glm::vec3(frameData.ambientColor)); !result) { return result; }
```

The viewer takes the lights of the file. Take the lines of checkpoint 2 out again, and write
this after `WriteFrameData`:

```cpp
// Demos/UsdViewer/UsdViewerDemo.cpp, in Record, after WriteFrameData (Chapter 16). glm::pi comes
// from <glm/gtc/constants.hpp>.
glm::vec3 ambient{ 0.0f };
if (!m_scene.CollectLights(m_lights, ambient))
{
    ambient = m_ambientColor;   // no dome in the file: the panel's ambient, as in Chapter 11
}
if (m_scene.LightCount() == 0)
{
    // No lights in the file at all: the panel's sun, as the Meshes demo builds it.
    m_lights.push_back(scene::LightItem{
        .type      = scene::LightType::Distant,
        .direction = glm::vec3(frameData.sunDirection),
        .emission  = glm::pi<float>() * glm::vec3(frameData.sunColor),
    });
}
if (auto result = m_sceneRenderer.WriteLights(frame.frameIndex, m_lights, ambient); !result) { return result; }
```

> **Memory:** a list for one frame, with storage for all of them. `clear` empties a
> `std::vector` but keeps its memory, so after the first frames `m_lights` asks the
> heap for nothing. Chapter 12's draw list works the same way. (The `stack` in
> `CollectLights` does ask, in every frame.)

### Checkpoint 3: nothing new

Run `GenerateProjects.bat`, build, and look at all three demos, and in the viewer at
`LightTest.usda`. **Nothing may have changed.** The sun comes out of the buffer now, and not
from `FrameData`. If a demo is black, its list is empty: it does not call `WriteLights`. If
the validation layer complains about binding 1, look at the pool and at the set.

---

## 5. Forward shading: one loop over the lights

This is **forward shading**: each pixel of each surface asks every light how much it brings.
The cost is the number of shaded pixels times the number of lights. For a few dozen that is
fine. For thousands the lamps are sorted first, so that each part of the screen asks only
those that reach it. That is Chapter 22.

### Every lamp a point

Begin with what section 2 worked out, and nothing else: *E* = *I* / *d*², the same in all
directions.

**Write it**, in `lightIrradiance`: for a sun what is there already, and for everything else
the distance and the direction from the position.

<details>
<summary><code>lightIrradiance</code> with points</summary>

```glsl
// For now: every lamp is a point that shines in all directions.
vec3 lightIrradiance(LightData light, vec3 worldPosition, out vec3 L)
{
    if (light.type == LIGHT_DISTANT)
    {
        L = -light.direction.xyz;
        return light.emission.rgb;
    }

    vec3  toLight         = light.position.xyz - worldPosition;
    float distanceSquared = dot(toLight, toLight);
    L = toLight * inversesqrt(distanceSquared);
    return light.emission.rgb / distanceSquared;
}
```

</details>

### Checkpoint 4: six lights, and three things wrong

Build, and open `LightTest.usda`. The picture is orange at the left and at the right, and
blue between them. Now look closer, and compare with the file. **What is wrong** with the
spot, with the panel and with the disk? (Hide the others one by one.)

<details>
<summary>What you see</summary>

- The **spot** has no cone. It lights the whole scene blue.
- The **panel** stands in front of the balls and shines towards them, but the floor behind
  it is just as bright.
- The **disk** lies on the floor and shines up, at the ball on the right. Around it the
  floor glares, because it is only 5 cm away: 5 / 0.05² = 2000.

</details>

### A shape for each

**A flat panel** is seen from the side as a line, and from behind not at all. So its light
falls off with the cosine of the angle to its axis, as the light on a surface does. Below 0
there is nothing.

**A cone** should not end like a cut. GLSL has a function for a soft step,
`smoothstep(a, b, x)`. It is 0 below *a*, 1 above *b*, and between them an S-shaped curve,
3s² − 2s³ with s = (x − a) / (b − a). It leaves 0 and reaches 1 without a corner, so no line
can be seen. `cosOuter` and `cosInner` are *a* and *b*.

**Work it out** for the spot in the file, 20° with a softness of 0.3. So *a* = cos 20° =
0.940, and *b* = 0.940 + 0.060 · 0.3 = 0.958, which is an angle of 16.7°. How much of the
light gets to a point 18° off the axis (cos 18° = 0.951)?

<details>
<summary>Check your answer</summary>

s = (0.951 − 0.940) / (0.958 − 0.940) = 0.63 with the exact numbers, and 3s² − 2s³ = 0.69.
So 69 %. At 19° it is 24 %.

</details>

A lamp without a cone has the values −2 and −1 there. No cosine is below −1, so `smoothstep`
gives 1 for every direction, and no `if` is needed.

**An end.** At its range the light should be gone. A cut would be seen as a line on the
floor. This **window** takes it to 0 softly:

```text
window(d) = clamp(1 − (d / range)⁴, 0, 1)²
```

**Work it out:** how much of the light is left at half the range? And at 80 % of it?

<details>
<summary>Check your answer</summary>

(1 − 1/16)² = 0.88, and (1 − 0.41)² = 0.35. So a range that is too short makes a lamp
visibly weaker, long before its end. The automatic range is large enough that you do not see
it, unless you turn the exposure far up.

</details>

<a id="ch16-falloff"></a>

### Attempt CH16-falloff: what is left of the light

Make the three things right in `lightIrradiance`, and two more: the distance never counts as
less than the radius (section 2), and the window ends the light at its range.

- `light.shape` has the radius, the range, and the two cosines, in this order.
- `light.direction` is the way the light *travels*, along the lamp's axis. `L` goes from the
  surface *to* the light.
- Everything is one product: `emission · falloff · window · shape`.
- A lamp that sits exactly on a surface has a distance of 0 there. Do not divide by it.

**Acceptance:** Checkpoint 5.

**Transfer:** the panel is 2 m wide. Hold a polished ball close to it. What does the
reflection of the panel look like in your picture, and what would it look like in a real
room?

<details>
<summary>Hint 1: the cosine of the angle to the axis</summary>

`dot(-L, light.direction.xyz)`. That is a cosine already, and so are the two numbers of the
cone. So nobody has to compute an angle.

</details>

<details>
<summary>Hint 2: everything with the square of the distance</summary>

The falloff needs *d*², and the window (*d* / range)⁴, which is (*d*² / range²)². The root
is needed only for `L`, and `inversesqrt` gives it.

</details>

<details>
<summary>Hint 3: which lamp gets which shape</summary>

`LIGHT_SPHERE` gets the `smoothstep`, whether it has a cone or not. The other two get the
cosine, at least 0.

</details>

<details>
<summary>Worked solution: <code>Lights.glsl</code>, whole</summary>

```glsl
// Shaders/Include/Lights.glsl - Chapter 16. Set 0 binding 1, and how much light arrives from
// one of its lights. Included, never compiled on its own.
#ifndef PF_LIGHTS_GLSL
#define PF_LIGHTS_GLSL

#include "SharedShaderTypes.h"

layout(std430, set = 0, binding = 1) readonly buffer LightBuffer
{
    LightBufferHeader lightHeader;
    LightData         lights[];
};

// The irradiance `light` delivers to a surface at `worldPosition` facing it, and the unit
// direction L from the surface toward the light.
vec3 lightIrradiance(LightData light, vec3 worldPosition, out vec3 L)
{
    if (light.type == LIGHT_DISTANT)
    {
        L = -light.direction.xyz;
        return light.emission.rgb;
    }

    vec3  toLight         = light.position.xyz - worldPosition;
    float distanceSquared = max(dot(toLight, toLight), 1e-8);
    L = toLight * inversesqrt(distanceSquared);

    float radius  = light.shape.x;
    float range   = light.shape.y;
    float falloff = 1.0 / max(distanceSquared, radius * radius);       // inverse square, finite inside the light
    float x       = distanceSquared / (range * range);                 // (d / range)^2
    float window  = clamp(1.0 - x * x, 0.0, 1.0);
    window *= window;                                                  // reaches 0 at the range, smoothly

    float cosAxis = dot(-L, light.direction.xyz);                      // the angle off the light's -Z
    float shape   = light.type == LIGHT_SPHERE
                  ? smoothstep(light.shape.z, light.shape.w, cosAxis)  // a spot's cone; 1 with none
                  : max(cosAxis, 0.0);                                 // rect, disk: a flat emitter, one-sided
    return light.emission.rgb * (falloff * window * shape);
}

#endif
```

**The transfer.** A small dot. For the shader the panel is a point in its middle. In a real
room you would see a bright rectangle, and the light would reach round the edges of things.
From far away the difference is gone. What a panel sends to a surface can be computed
exactly for Lambert, and nearly exactly for the others, with [Linearly Transformed
Cosines](https://eheitzresearch.wordpress.com/415-2/) (Heitz and others, 2016). It needs more than this function gives: the corners of
the panel, and the roughness of the surface.

</details>

<a id="lights-checkpoint"></a>

### Checkpoint 5: six different lights

Build, and open `LightTest.usda`.

- [ ] Below the bulb, at the left, is an orange pool of light. In the middle is the pale
      blue disc of the spot, with a soft edge.
- [ ] The panel makes the fronts of the balls orange, and behind it is nothing. The disk
      makes the underside of `SphereC` green, and the floor around it does not glare.
- [ ] Select a light in the tree and untick **Visible**. It goes out.
- [ ] The Meshes demo and the Scene graph demo look as before.
- [ ] **What is not right yet:** the side of `SphereA` near the bulb is one flat peach
      color, and each highlight is a hard white dot. What has happened to the numbers there?

(And every light goes through walls. Shadows come in Chapter 17.)

---

## 6. Exposure and the tone curve

The numbers of a lit scene are right, and many of them are larger than 1. The scene's image
keeps them. But the last step of the frame cuts everything off at 1 (Chapter 8, section 4).
So 1.5, 2.2 and 40 all become the same white, and a red of 3 beside a green of 1.2 becomes
yellow.

A camera has the same problem, and two remedies.

- **Exposure**: let in less light. It multiplies the whole picture, and it is counted in
  **stops**. One stop more is twice as much.
- **A tone curve**: leave the dark parts nearly as they are, and press the bright ones
  together, so that 4 is still brighter than 2.

The simplest curve is `x / (x + 1)`, by **Reinhard**. **Work it out:** where do 0.1, 1 and
10 go? What do you not like about it?

<details>
<summary>Check your answer</summary>

To 0.09, 0.5 and 0.91. Nothing is ever cut off. But what was white before is a middle grey
now, and the picture looks flat.

</details>

The second curve is made after the one that films use, **ACES**. Somebody has fitted a short
formula to it:

| in the scene | 0.02 | 0.1 | 0.5 | 1 | 2 | 4 | 10 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| cut off | 0.02 | 0.10 | 0.50 | 1 | 1 | 1 | 1 |
| Reinhard | 0.02 | 0.09 | 0.33 | 0.50 | 0.67 | 0.80 | 0.91 |
| ACES | 0.01 | 0.13 | 0.62 | 0.80 | 0.91 | 0.97 | 1.0 |

It makes the darkest parts a little darker, lifts the middle, and goes softly into white.
(Blender uses a third one by default, *AgX*. Chapter 59 builds it.)

### In the shader

The last pass of the frame gets both, so every demo has them. In `Composite.frag.glsl`,
after `sceneImage`:

```glsl
// Shaders/Composite/Composite.frag.glsl, after the sceneImage declaration (Chapter 16).
layout(push_constant) uniform ToneMappingBlock
{
    float exposure;     // a multiplier: 2^stops
    int   mode;         // 0 = Reinhard, 1 = ACES, 2 = raw
} settings;
```

after `linearToSrgb` the curve:

```glsl
// Composite.frag.glsl, after linearToSrgb (Chapter 16). Krzysztof Narkowicz's fit of the ACES
// filmic curve: a toe, a soft shoulder, slightly more contrast than Reinhard.
vec3 acesApproximation(vec3 x)
{
    const float a = 2.51, b = 0.03, c = 2.43, d = 0.59, e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}
```

and in `main` the comment and the first line become the following. The line with `outColor` stays:

```glsl
    // Composite.frag.glsl, main (Chapter 16): replaces Chapter 08's clamp of the sampled color.
    vec3 color = texture(sceneImage, uv).rgb * settings.exposure;

    if      (settings.mode == 0) { color = color / (color + 1.0); }   // Reinhard
    else if (settings.mode == 1) { color = acesApproximation(color); }

    // Raw mode can exceed 1.0; the tone curves already stay below it.
    color    = clamp(color, 0.0, 1.0);
```

**The default is an exposure of 1 and no curve.** So the triangle and the gradient look as
they always did, and Chapter 15's grey bands keep their bytes.

### On the CPU

**Write the rest.** You have done each part of it before:

1. The shader's two values as a struct for C++, in `SharedShaderTypes.h` after the lights.
   The brace moves again.

   ```c
   /* Shaders/Include/SharedShaderTypes.h - Chapter 16. The composite pass's push constant. */
   struct ToneMapping
   {
       float exposure;   /* multiplier, 2^stops */
       int   mode;       /* 0 Reinhard, 1 ACES, 2 raw */
   };

   #ifdef __cplusplus
       static_assert(sizeof(ToneMapping) == 8, "ToneMapping layout drifted.");
       }
   #endif
   ```

2. What a person sets are stops and a curve, and not a factor and a number. That is a struct
   with a panel of its own, in `Source/PillowFort/VulkanGraphics/`:

   ```cpp
   // Source/PillowFort/VulkanGraphics/ToneMapping.h
   #pragma once

   #include <cstdint>

   namespace pf::vulkan_graphics {

   enum class ToneCurve : int32_t { Reinhard = 0, Aces = 1, Raw = 2 };   // the shader's `mode`

   struct ToneMappingSettings
   {
       float     exposureStops = 0.0f;           // 0 = Chapter 08's brightness
       ToneCurve curve         = ToneCurve::Raw; // Raw = Chapter 08's clamp
   };

   // The "Tone mapping" panel. Defined in ToneMapping.cpp; true if anything changed.
   bool drawToneMappingPanel(ToneMappingSettings& settings);

   } // namespace pf::vulkan_graphics
   ```

   `drawToneMappingPanel` has a slider from −10 to 10 stops, a list with the three curves,
   and a button that sets both back. It stands at the top right, left of the list of demos.
3. `VulkanRenderer` owns the settings and gives them out with `toneMapping()`.
4. The layout of the composite pipeline gets a range for the push constants, for the fragment stage.
5. `recordFrame` pushes them before it draws the composite. The factor is 2 to the power of
   the stops, `std::exp2`.
6. `main` shows the panel in each frame, after the list of demos.

<details>
<summary>The panel, the renderer and <code>main</code></summary>

```cpp
// Source/PillowFort/VulkanGraphics/ToneMapping.cpp, inside namespace pf::vulkan_graphics.
// Includes ToneMapping.h, PillowFort/DebugPanels/DemoPanel.h and <imgui.h>.
bool drawToneMappingPanel(ToneMappingSettings& settings)
{
    bool changed = false;
    // Top right, left of Chapter 09's demo picker.
    ImGui::SetNextWindowPos(debug_panels::clampUiPosition(ImVec2(
        ImGui::GetIO().DisplaySize.x - debug_panels::uiPixels(600.0f), debug_panels::uiPixels(10.0f))), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Tone mapping", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        changed |= pf::debug_panels::sliderFloat("Exposure (stops)", &settings.exposureStops, -10.0f, 10.0f, "%.1f");
        int curve = static_cast<int>(settings.curve);
        changed |= ImGui::Combo("Curve", &curve, "Reinhard\0ACES\0Raw (clamp)\0");
        settings.curve = static_cast<ToneCurve>(curve);
        if (ImGui::Button("Reset")) { settings = {}; changed = true; }
    }
    ImGui::End();
    return changed;
}
```

```cpp
// VulkanRenderer.h (Chapter 16): the settings, and how main reaches them.
public:
    ToneMappingSettings& toneMapping() { return m_toneMapping; }
private:
    ToneMappingSettings m_toneMapping;
```

```cpp
// VulkanRenderer.cpp, createCompositeObjects (Chapter 16): the pipeline layout gets a push range.
const VkPushConstantRange toneMappingRange{
    .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
    .offset     = 0,
    .size       = sizeof(shared::ToneMapping),
};
const VkPipelineLayoutCreateInfo layoutInfo{
    .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
    .setLayoutCount         = 1,
    .pSetLayouts            = &m_compositeSetLayout,
    .pushConstantRangeCount = 1,
    .pPushConstantRanges    = &toneMappingRange,
};
```

```cpp
// VulkanRenderer.cpp, recordFrame: between binding the composite set and its vkCmdDraw
// (Chapter 16).
const shared::ToneMapping toneMapping{
    .exposure = std::exp2(m_toneMapping.exposureStops),
    .mode     = static_cast<int32_t>(m_toneMapping.curve),
};
vkCmdPushConstants(commandBuffer, m_compositeLayout, VK_SHADER_STAGE_FRAGMENT_BIT,
                   0, sizeof(toneMapping), &toneMapping);
```

```cpp
// Source/SandboxGame/Main.cpp, in the frame loop after the demo picker (Chapter 16).
vulkan_graphics::drawToneMappingPanel(renderer.toneMapping());
```

`VulkanRenderer.h` includes `"PillowFort/VulkanGraphics/ToneMapping.h"`, and
`VulkanRenderer.cpp` `"SharedShaderTypes.h"` and `<cmath>`.

</details>

### Checkpoint 6: it does not burn out

Run `GenerateProjects.bat`, build, and open `LightTest.usda`. Choose ACES, and set the
exposure to −1. The side of `SphereA` near the bulb is no longer flat, and the highlights
end softly.

![LightTest.usda through its own camera at the Raw curve and 0 stops: three polished spheres in a row on a grey floor, their fronts warmed by the orange panel, with an orange pool on the floor under the bulb at the left, the spot's pale blue disc on the floor in front of the middle sphere, and green light on the right sphere's lower edge from the disk. The left sphere's side toward the bulb is a flat, bright peach, and every highlight is a hard white dot. Soft glowing dots in the air mark the lights.](images/16-lights-raw.png)

![The same view under the ACES curve at −1 stop. The background is darker, the left sphere's peach side shades into a gradient, the floor's orange pool and blue disc keep their colors, and the highlights roll off softly into white.](images/16-lights-aces.png)

(Both pictures are from the finished engine. The balls have shadows there, from Chapter 17,
and each lamp has a glow, from Chapter 22.)

"Reset" gives you the first picture back, to the byte. And exposure does not touch the scene
at all. It only changes how the last pass reads it.

The first page of [Chapter 59](59-Exposure-That-Adapts.md) fits here, when you like: one more curve, and a cure for
bands in dark skies. Its second page sets the exposure for you, and needs Chapter
20. [Chapter 61](61-Bloom.md), after 20 as well, lets the light of a lamp spill over its edge, and adds two controls for the colors.

---

## 7. Editing lights

### The inspector

A selected light shows its numbers in the inspector, below its transform: color, intensity,
exposure, `normalize`, the temperature, its size, the cone and the range. They are the
numbers of the file. Where it is and where it shines belongs to the node, and that part is
there already.

Two of them need care:

- **The color** is linear, and ImGui's color field shows sRGB. So it is encoded for the
  field and decoded again when you change it, as in Chapter 11.
- **The intensity** may be 0.1 or 50,000. So the field must be logarithmic: dragging changes
  it by a factor, not by an amount.

<a id="guarded-dragfloat"></a>

Most of these are single numbers to drag, and Chapter 12's guarded `dragFloat3` has no
sister for one number yet. In `DemoPanel.h`, after `dragFloat3`:

```cpp
bool dragFloat(const char*, float*, float = 1, float = 0, float = 0, const char* = "%.3f", ImGuiSliderFlags = 0);
```

and in `DemoPanel.cpp`:

```cpp
bool dragFloat(const char* label, float* value, float speed, float low, float high, const char* format,
               ImGuiSliderFlags flags)
{
    const float before = *value;
    return ImGui::DragFloat(label, value, speed, low, high, format, flags)
        && keepFinite(value, &before, 1, low <= high ? low : 0.0f);
}
```

**Write `drawLightInspector`**, at file scope in `ScenePanels.cpp`, and call it from
`drawNodeInspector` after the camera's part. Show only what the type of the light has.

<details>
<summary><code>drawLightInspector</code></summary>

```cpp
// Source/PillowFort/Scene/ScenePanels.cpp - file scope, above the namespace block (Chapter 16).
// The authored values of one light.
static void drawLightInspector(pf::scene::Light& light)
{
    using pf::scene::LightType;
    static const char* const typeNames[] = { "Distant", "Sphere", "Rect", "Disk", "Dome" };
    ImGui::SeparatorText(std::format("Light: {}", typeNames[static_cast<uint32_t>(light.type)]).c_str());

    // Linear in the light, sRGB in the swatch.
    glm::vec3 swatch = pf::scene::linearToSrgb(light.color);
    if (pf::debug_panels::colorEdit3("Color", &swatch.x)) { light.color = pf::scene::srgbToLinear(swatch); }
    pf::debug_panels::dragFloat("Intensity", &light.intensity, 0.01f, 0.0f, 1.0e6f, "%.3g", ImGuiSliderFlags_Logarithmic);
    pf::debug_panels::dragFloat("Exposure (stops)", &light.exposure, 0.05f, -20.0f, 20.0f);
    ImGui::Checkbox("Normalize", &light.normalize);
    ImGui::Checkbox("Color temperature", &light.enableColorTemperature);
    if (light.enableColorTemperature)
    {
        pf::debug_panels::sliderFloat("Kelvin", &light.colorTemperature, 1000.0f, 10000.0f, "%.0f");
    }

    switch (light.type)
    {
    case LightType::Distant: pf::debug_panels::dragFloat("Angle (deg)", &light.angle, 0.01f, 0.0f, 180.0f); break;
    case LightType::Sphere:
    case LightType::Disk:    pf::debug_panels::dragFloat("Radius", &light.radius, 0.01f, 0.0f, 100.0f); break;
    case LightType::Rect:
        pf::debug_panels::dragFloat("Width", &light.width, 0.01f, 0.0f, 100.0f);
        pf::debug_panels::dragFloat("Height", &light.height, 0.01f, 0.0f, 100.0f);
        break;
    case LightType::Dome:    break;
    }
    if (light.type == LightType::Sphere)
    {
        ImGui::Checkbox("Cone (spot)", &light.shaping);
        if (light.shaping)
        {
            pf::debug_panels::sliderFloat("Cone angle", &light.coneAngle, 0.0f, 180.0f, "%.1f deg");
            pf::debug_panels::sliderFloat("Softness", &light.coneSoftness, 0.0f, 1.0f);
        }
    }
    if (light.type != LightType::Distant && light.type != LightType::Dome)
    {
        pf::debug_panels::dragFloat("Range (0 = auto)", &light.range, 0.1f, 0.0f, 10000.0f);
    }
}
```

```cpp
            // In drawNodeInspector, after Chapter 12's camera section and above its PopID (Chapter 16).
            if (node.light != NO_COMPONENT)
            {
                drawLightInspector(scene.GetLight(node.light));
            }
```

`ScenePanels.cpp` includes `"PillowFort/Scene/ColorSpace.h"`.

</details>

Nobody has to be told when a light has changed. The list is made anew in every frame.

### Gizmos: seeing where the lights are

You see what a lamp lights, but not the lamp. So each gets a **gizmo**: a small circle where
it is, and a line that shows where it shines. ImGui can draw both, right over the picture,
as it draws the outline of the selected node (Chapter 12, section 11).

<a id="ch16-gizmo"></a>

### Attempt CH16-gizmo: a point of the world on the screen

```cpp
void drawLightGizmos(const Scene& scene, const glm::mat4& viewProjection);
```

Write it in `ScenePanels.cpp`, and declare it in `ScenePanels.h`.

- For each light whose own **Visible** is ticked: a circle at its position, with a radius of
  8 pixels (`uiPixels`), in its `color`. The temperature does not count here. A sky gets
  none.
- For everything that shines in one direction, a line from there to the point 1 m further. A
  lamp without a cone has none.
- What the vertex shader and the graphics card do with a point, you do here (Chapter 12's
  `drawWorldLine` does it for a line; for the circle you need it yourself): multiply by the
  matrix, divide by w, and go from −1 … 1 to pixels, `ImGui::GetIO().DisplaySize`.
- What is behind the camera must not be drawn. How do you see that?
- The viewer calls it in `Update`, right after `CollectDraws`, with the same
  `viewProjection`. A checkbox "Light gizmos" in its panel turns it off,
  `m_showLightGizmos`, which is on at first.

**Acceptance:** Checkpoint 7.

**Transfer:** the circle of a lamp behind a wall is drawn over the wall. Is that a mistake?

<details>
<summary>Hint 1: where to draw</summary>

`ImGui::GetBackgroundDrawList()` lies over the picture and under every window. `AddCircle`
and `AddLine` take pixels.

</details>

<details>
<summary>Hint 2: behind the camera</summary>

There w is 0 or less (Chapter 10, section 2). A division by it would give a point that is
mirrored, somewhere on the screen.

</details>

<details>
<summary>Hint 3: which way y goes</summary>

Down, in Vulkan's clip space as well as in ImGui. So nothing has to be turned round.

</details>

<details>
<summary>Worked solution: <code>drawLightGizmos</code></summary>

```cpp
// ScenePanels.cpp, inside namespace pf::scene (Chapter 16).
void drawLightGizmos(const Scene& scene, const glm::mat4& viewProjection)
{
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    ImDrawList*  draw    = ImGui::GetBackgroundDrawList();

    // World -> ImGui's screen coordinates; false behind the camera.
    auto project = [&](glm::vec3 world, ImVec2& screen) {
        const glm::vec4 clip = viewProjection * glm::vec4(world, 1.0f);
        if (clip.w <= 1e-4f) { return false; }
        const glm::vec2 ndc = glm::vec2(clip) / clip.w;   // Vulkan: +y is down, like ImGui
        screen = ImVec2((ndc.x * 0.5f + 0.5f) * display.x, (ndc.y * 0.5f + 0.5f) * display.y);
        return true;
    };

    for (NodeIndex index = 0; index < scene.NodeCount(); ++index)
    {
        const Node& node = scene.GetNode(index);
        if (node.light == NO_COMPONENT || !node.visible) { continue; }
        const Light& light = scene.GetLight(node.light);
        if (light.type == LightType::Dome) { continue; }   // everywhere at once: nothing to mark

        const glm::vec3 position  = glm::vec3(node.world[3]);
        const glm::vec3 direction = glm::normalize(-glm::vec3(node.world[2]));
        const glm::vec3 color     = linearToSrgb(glm::clamp(light.color, 0.0f, 1.0f));   // ImGui draws sRGB
        const ImU32     imColor   = ImGui::ColorConvertFloat4ToU32(ImVec4(color.r, color.g, color.b, 1.0f));

        ImVec2 center;
        ImVec2 tip;
        if (!project(position, center)) { continue; }
        draw->AddCircle(center, debug_panels::uiPixels(8.0f), imColor, 0, debug_panels::uiPixels(2.0f));
        if (light.type != LightType::Sphere || light.shaping)   // everything that points somewhere
        {
            if (project(position + direction, tip)) { draw->AddLine(center, tip, imColor, debug_panels::uiPixels(2.0f)); }
        }
    }
}
```

In `UsdViewerDemo::Update`, after the line with `CollectDraws`:

```cpp
    if (m_showLightGizmos) { scene::drawLightGizmos(m_scene, viewProjection); }
```

in the header `bool m_showLightGizmos = true;`, and in `DrawPanel`, after the other checkboxes:

```cpp
        ImGui::Checkbox("Light gizmos", &m_showLightGizmos);
```

**The transfer.** No. You want to find the lamp, wherever it is. It would need the depth of
the scene to do otherwise, and ImGui knows nothing about that. (A lamp below a hidden node
has its circle, too, because only its own **Visible** is asked.)

</details>

### Checkpoint 7: you are the electrician

Open `LightTest.usda` with ACES at −1.

- [ ] Every light but the sky has its circle, and it sits where the light is, also when you
      fly round. The lines of the spot and the panel show where they shine. (The sun's
      circle stands in the middle of the floor, at its node. That place means nothing.)
- [ ] Drag the spot over the floor. Make its cone wider, and its edge hard. Give the bulb
      5000 K. Hang a lamp onto one of the balls (drag it in the tree), and move the ball.
- [ ] Turn the panel round. The circle stays, the line turns, and the balls lose their orange.
- [ ] (If you type an exposure of 130, the program ends. No `float` can hold such a light,
      so `WriteLights` refuses it. Chapter 45 looks at a number before it is in the scene.)

---

## 8. Lights from Blender

Export with **File → Export → Universal Scene Description**, and tick *Lights*. Blender 4.5
writes these numbers:

| In Blender | In the file |
| --- | --- |
| Sun, strength *S* | `DistantLight`, `intensity` = *S* / 4 |
| Point, *P* watts | `SphereLight`, `intensity` = *P* / π. So *I* = *P* / 4π, as in Blender's own renderer |
| Spot, *P* watts, size θ, blend *b* | the same, with a cone of θ / 2 and a softness of *b* |
| Area, *P* watts | `RectLight` or `DiskLight`, `intensity` = *P* / π |
| Temperature | always written |
| World | `DomeLight` with a picture beside the file. For a plain color the picture has 4 × 4 pixels |

All but the sky have `normalize` on, unless you turned that off for a lamp in Blender.

**The sun is four times too weak.** A strength of 3 means an irradiance of 3 in Blender. The
file says 0.75. Blender's exporter divides by 4, on purpose, to look right in another
program, and its importer multiplies by 4 again. The lamps have no such factor. So a scene
that was balanced in Blender arrives with a weak sun. Change it in the scene, or give the
sun two stops more in the inspector. The importer should read what the file says.

**It will be too bright**, by a stop or more, and its highlights by far more. **Work it
out:** a lamp of 1000 W hangs 3 m above a floor that reflects 0.8. How bright is the floor?

<details>
<summary>Check your answer</summary>

*I* = 1000 / 4π = 79.6. *E* = 79.6 / 9 = 8.8. The floor sends back 0.8 / π · 8.8 = 2.2, more
than twice what the screen can show, and highlights are far above that. Choose ACES, and
turn the exposure down. Blender does the same, with a curve of its own called *AgX*.

</details>

---

## Exit check

Run the viewer on `LightTest.usda` under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses), with the
raw curve at 0 stops unless a line says otherwise.

- [ ] **The sun, in numbers.** Hide everything but `Sun`. It shines 30° off the vertical, so
      the floor gets 2 · cos 30° = 1.73, and a floor of 0.5 sends back about 0.96 · 0.5 / π
      · 1.73 = 0.26. That is about 140 on the screen, away from the highlight, give or take
      a few.
- [ ] **The bulb.** Hide everything but `Bulb`, and double its height. The floor below it
      gets about a quarter.
- [ ] **The spot** has a hard edge with a softness of 0. **The panel** lights nothing behind it.
- [ ] **The sky** alone lights everything evenly and dimly blue.
- [ ] After "Reset" Chapter 15's grey bands still have their bytes.
- [ ] A scene from Blender with a sun, a spot, a panel, a warm lamp and a World color shows
      each of them where it should be, and at some exposure nothing burns out.
- [ ] Switch demos, resize, close: validation stays silent.

Next: [17 — Shadows](17-Shadows.md)

---

## Sources

Per-lesson sources and their limits: [Concept sources](ConceptSources.md#foundation-and-scene-renderer).

- The UsdLux schema's own documentation: units, `normalize`, `ShapingAPI`.
- Blender 4.5's USD exporter, read in its source and checked against a real
  export (section 8's table and the sun's factor of four).
- Kang et al. 2002, the color-temperature fit; Karis 2013, the range window;
  Heitz, Dupuy, Hill, and Neubelt 2016, Linearly Transformed Cosines;
  Narkowicz 2016, the ACES fit.

---

## Appendix A — `LightTest.usda`

`Assets/Scenes/LightTest.usda` is written by hand. The floor has a roughness of 0.6, the
balls 0.15, so that every light leaves a highlight on them. All the lamps are normalized.

| Prim | What it is | What it tests |
| --- | --- | --- |
| `Floor` | A 20 × 20 m quad at y = 0, `Grey` | where each light lands and how it falls off; the sun's 1.73 (exit check) |
| `SphereA`, `SphereB`, `SphereC` | Radius 0.75 at x = −3, 0, 3, `Polished` | highlights; `SphereA`, nearest the bulb, clips first (section 6); `SphereC` takes the disk's light from below |
| `Camera` | A 24 mm lens on 24 mm of film, at (0, 3, 9), tipped down 15° | the viewpoint every check starts from |
| `Sun` | `DistantLight`, intensity 2, rotated (−60, 30, 0) | an irradiance of 2, tilted 30° from straight down |
| `Bulb` | `SphereLight`, intensity 40, radius 0.1, 2700 K, at (−3, 2.5, 1.5) | radiant intensity 40 / 4 = 10; color temperature; the orange pool |
| `Spot` | `SphereLight` with `ShapingAPI`: color (0.4, 0.6, 1), intensity 200, cone 20°, softness 0.3, at (0, 4, 3), rotated −90° about X | the cone and its soft edge (section 5's worked numbers) |
| `Panel` | `RectLight`, 2 × 1 m, color (1, 0.55, 0.3), intensity 12, at (3, 1.5, 4) | the rect approximation: the spheres' fronts, nothing behind its plane |
| `Disk` | `DiskLight`, radius 0.3, color (0.5, 1, 0.5), intensity 5, at (3.9, 0.05, 0.6), rotated +90° about X | a light shining up, at `SphereC`'s underside |
| `Sky` | `DomeLight`, color (0.6, 0.75, 1), intensity 0.08 | ambient luminance of about 0.06: even, dim, blue, with no direction |
