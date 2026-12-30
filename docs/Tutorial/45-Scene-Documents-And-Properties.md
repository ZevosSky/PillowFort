# 45 — Scene Documents And Typed Properties

**Goal:** every setting of your scene gets a name. Whoever knows the name can read the
setting and change it. A change that makes no sense is refused, and then everything stays as
it was. After that the whole scene goes into a file, with all that you have changed, and
comes back.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, end of section 2 | Names for the three settings of a camera | Four changes by name, from `main`, and what becomes of each |
| 2, end of section 3 | 28 more names, and a check before each change | Seven more, and what becomes of them |
| 3, end of section 4 | One function that draws every setting there is | New rows in the inspector, and the typing mistake from the beginning once more |
| 4, in section 5 | The tree of nodes as text, and back | A file that you can read, and where the lamp is afterwards |
| 5, end of section 5 | Everything else in the scene | Two whole scenes, saved, loaded, and saved again |
| 6, in section 6 | A check of all that a file can say | Seven damaged files, and seven reasons |
| 7, end of section 6 | A save in two steps | What lies on the disk when the program is stopped in the middle |
| 8, end of section 7 | The viewer saves, loads, and gives the graphics card new copies | Your scene after a restart |

**Form:** typed, with tests on the CPU. You type it into your own program, as it is after
Chapter 19. Six of the eight checks need no picture: a few lines at the start of `main`
print what happens.

**ROADMAP:** step 21+: the USD viewer saves scenes and loads them.

**Module:**

- `Source/PillowFort/Scene/` (`pf::scene`): `SceneProperties` holds the names and the
  checks, `SceneDocument` the file, and `ScenePanels` draws the settings. Vulkan is in none
  of them.
- `Source/PillowFort/Demos/UsdViewer/`: three buttons, and what they do to the graphics
  card's copies.

**Read after:** Chapter 19. It needs nothing from the chapters after that. Then go back to
[20 — Compute Fundamentals](20-Compute-Fundamentals.md). If you come here later, a few lines are in your program
already, from Chapters 22 and 23. The page says which.

**Prerequisites:** from the chapters before:

- [Chapter 9, section 5](09-Demo-Harness.md#5-the-renderers-side): `Setup` and `Teardown`, again and again; and [section 6](09-Demo-Harness.md#guarded-float-widgets):
  the guarded sliders.
- Chapter 12: a node, and its number ([section 2](12-Scene-Graph.md#2-how-nodes-name-each-other)); `EditLocal`, which notes that a node
  has moved ([section 3](12-Scene-Graph.md#3-the-class-map)); the inspector ([section 9](12-Scene-Graph.md#9-editing-it-live)).
- [Chapter 14, section 10](14-Importing-USD-Scenes.md#10-switching-files-while-it-runs): another file while the program runs.
- Chapter 15: a material as plain data ([section 3](15-Materials-And-Textures.md#3-materials-as-plain-data)), and its copy on the graphics card
  ([section 7](15-Materials-And-Textures.md#7-set-1-one-descriptor-set-per-material)).
- Chapter 16: `resolveLight` ([section 2](16-Lights.md#2-light-units-and-lights-as-scene-data)), `WriteLights` ([section 4](16-Lights.md#4-the-light-buffer)), and the light
  inspector ([section 7](16-Lights.md#7-editing-lights)).

Sections 2 and 5 add files, so rerun `GenerateProjects.bat` there.

---

## A Typing Mistake

Start your viewer with `--demo USD --scene LightTest.usda`. Move one of the balls. Give the
lamp `Bulb` another color. Then select `Bulb`, hold Ctrl, click on **Exposure (stops)** in
the window **Scene**, type 130, and press Enter. **Predict** what happens before you press
it.

<details>
<summary>What happens</summary>

The program ends. The console says `[ERROR] Rendering failed. Shutting down.`

2^130 does not fit into a `float`. `WriteLights` refuses such a light (Chapter 16, section
4), so the frame cannot be recorded, and `main` stops. The ball is back in its old place at
the next start, and the lamp has its old color.

(The two limits of a drag field, −20 and 20 here, hold while you drag. A typed number goes
past them.)

</details>

Two things went wrong. Nobody looked at the number before it was in the scene. And
everything that you had changed lived only as long as the program. Part 1 is about the
first, Parts 2 and 3 are about the second.

---

# Part 1 — A Name For Every Setting (sections 1–4)

## 1. Choose What Reflection Means Here

Where would you put the check for the 130? You could make the field itself refuse it. But a
number can come from somewhere else tomorrow: from a file, from a second panel, from a
command that somebody types. Each of these would need the same check, and one day somebody
forgets it.

So let there be **one door**. Whoever wants to change something in the scene says three
things: which thing, which of its settings, and the new value.

```cpp
std::string error;
const bool accepted = WriteSceneProperty(scene, PropertyTarget::Node, selected,
    "translation", PropertyValue{ glm::vec3(2.0f, 0.0f, 0.0f) }, error);
```

If the answer is `true`, it has happened. If it is `false`, *nothing* has happened, and
`error` says why.

For that a setting needs a name. A program that can list its own settings by name, and read
and change them by name, has **reflection**. C++20 has none, so you build as much of it as
you need.

**Work it out:** which of these should get a name, and which not?

1. `local.translation` of a node
2. `world` of a node
3. `localChanged` of a node
4. `farPlane` of a camera

<details>
<summary>Check your answer</summary>

The first and the last. Those are yours to decide.

`world` is worked out from the transforms of the node and of everything above it. A new
value would last until the node, or one above it, moves. Then it is gone. And `localChanged`
is a note that the scene writes to itself.

</details>

What is left are 31 settings: five of a node, three of a camera, fourteen of a light and
nine of a material. Left out are the kind of a light, and the mean color of a sky's picture,
which Chapter 16 works out from the picture. Also left out is everything that points to
another thing: a node's mesh, a material's picture. **This is
`Source/PillowFort/Scene/SceneProperties.h`**, whole:

```cpp
// Source/PillowFort/Scene/SceneProperties.h
#pragma once

#include "PillowFort/Scene/Scene.h"

#include <span>
#include <string>
#include <string_view>
#include <variant>

namespace pf::scene {

enum class PropertyTarget { Node, Camera, Light, Material };
enum class PropertyType { Boolean, Float, String, Vec3, Quaternion, Vec4 };
using PropertyValue = std::variant<bool, float, std::string, glm::vec3, glm::quat, glm::vec4>;

struct PropertyDescriptor
{
    std::string_view key;     // for programs: never changes
    std::string_view label;   // for people
    PropertyType type;
};

// The settings of one kind of thing, in the order in which a panel shows them.
std::span<const PropertyDescriptor> SceneProperties(PropertyTarget target);

// `index` counts as the scene's own functions do: a camera's index is its place among the cameras,
// not the number of its node.
// false: nothing has changed, and `error` says why. The graphics card is not told about anything.
[[nodiscard]] bool ValidateSceneProperties(const Scene& scene, std::string& error);
[[nodiscard]] bool ReadSceneProperty(const Scene& scene, PropertyTarget target, uint32_t index,
                                    std::string_view key, PropertyValue& value, std::string& error);
[[nodiscard]] bool WriteSceneProperty(Scene& scene, PropertyTarget target, uint32_t index,
                                     std::string_view key, const PropertyValue& value, std::string& error);

} // namespace pf::scene
```

Nothing here says *how* a name finds its setting. That stays in `SceneProperties.cpp`, and
nobody else has to know.

> **Jump:** `PropertyValue` is a `std::variant`, one variable that holds a `bool`, *or* a
> `float`, *or* a string, and so on, and knows which. `std::get_if<float>(&value)` gives you
> a pointer to the `float`, or `nullptr` if something else is in there. So "you gave me the
> wrong type" is an answer that the program can give. With a cast it would be a crash, or a
> wrong number.

**Work it out:** each setting has a `key`, such as `nearPlane`, and a `label`, such as "Near
plane". Why two?

<details>
<summary>Check your answer</summary>

One day you want the panel to say "Starts at". People read the label, so you may change it.
But somebody may have written the key down, in a command or in a program. It must stay what
it is.

</details>

There are other ways to get such a list: macros, a program that writes the code, another
language beside C++. [The reference page](SceneDocumentsReference.md#reflection-choices) compares them.

---

## 2. Bind A Name To A Real Member

The straightforward way is a long function: `if (key == "nearPlane") { camera.nearPlane =
...; }`, and so on, once for every setting. **Work it out:** how many such lists do you
need? You add a setting to `Light`. What can go wrong then?

<details>
<summary>Check your answer</summary>

Three: one that reads, one that writes, and one that says which settings there are and of
which type. Together 93 lines. If you forget one of them, or write `Float` where the member
is a `glm::vec3`, the compiler says nothing.

</details>

So each setting should stand in *one* line, and all the rest should follow from it. This is
the line that you want:

```cpp
makeProperty<Camera, &Camera::nearPlane>("nearPlane", "Near plane"),
```

> **Jump:** `&Camera::nearPlane` is not an address. There is no camera in it. It means "the
> member `nearPlane`, of whichever camera you give me", and it is called a **pointer to
> member**. `camera.*member` follows it in one camera. Its type is `float Camera::*`, so the
> compiler knows two things from it: it belongs to a `Camera`, and it leads to a `float`.

**Work it out:** what can the program find out from this line alone? And what not?

<details>
<summary>Check your answer</summary>

That the setting is a `float`. How to read it, and how to write it. And that it belongs to a
camera: with a `Light` it does not compile.

It does not know that the near plane must be larger than 0, and smaller than the far one. No
type says that. It comes in section 3.

</details>

`Source/PillowFort/Scene/SceneProperties.cpp` begins like this. What you add to it now goes
into the unnamed namespace:

```cpp
#include "PillowFort/Scene/SceneProperties.h"

#include <array>
#include <cmath>
#include <type_traits>
#include <utility>

namespace {

using namespace pf::scene;
```

Each line of this kind becomes one small record. The records are the same for all settings
of a camera, whatever their types are, so they fit into one array:

```cpp
template<typename Owner>
struct PropertyBinding
{
    PropertyDescriptor descriptor;
    PropertyValue (*read)(const Owner&);
    bool (*write)(Owner&, const PropertyValue&, std::string& error);
};
```

`read` and `write` are ordinary pointers to functions. Behind each stands a function that
the compiler made for one member and its type. And this one says which name a type has in
`PropertyType`:

```cpp
template<typename> inline constexpr bool unsupportedProperty = false;

template<typename Type>
constexpr PropertyType propertyType()
{
    if constexpr (std::is_same_v<Type, bool>) { return PropertyType::Boolean; }
    else if constexpr (std::is_same_v<Type, float>) { return PropertyType::Float; }
    else if constexpr (std::is_same_v<Type, std::string>) { return PropertyType::String; }
    else if constexpr (std::is_same_v<Type, glm::vec3>) { return PropertyType::Vec3; }
    else if constexpr (std::is_same_v<Type, glm::quat>) { return PropertyType::Quaternion; }
    else if constexpr (std::is_same_v<Type, glm::vec4>) { return PropertyType::Vec4; }
    else { static_assert(unsupportedProperty<Type>, "Unsupported scene property type."); }
}
```

(`if constexpr` keeps only the branch that fits. If none does, the `static_assert` in the
last one stops the compiler. So a setting of a type that nobody has thought of cannot slip
in.)

<a id="ch45-property-bindings"></a>

### Attempt CH45-property-bindings: one line for each setting

Two templates of your own, below `propertyType`:

```cpp
template<typename Owner, auto Member, auto Nested = nullptr>
constexpr PropertyBinding<Owner> makeProperty(std::string_view key, std::string_view label);

template<typename Owner, std::size_t Count>
const PropertyBinding<Owner>* findProperty(const std::array<PropertyBinding<Owner>, Count>& bindings, std::string_view key);
```

- `Member` is the pointer to member itself. `auto` in a template's list stands for a *value*
  that is known while compiling.
- The type of the setting comes out of `Member`. Nobody writes it down.
- `read` returns the value of the setting. `write` looks whether a value of the right type
  is in the variant. If not, it says `Scene property value has the wrong type.` in `error`,
  returns `false`, and touches nothing.
- A node's translation is two steps away: `Node::local`, and in it `Transform::translation`.
  `Nested` is the second step, or `nullptr` if there is none.
- `findProperty` looks for a key, and returns `nullptr` if it is not there.

Then the table of a camera, `cameraBindings`, a `constexpr std::array`: `verticalFov`
("Vertical FOV (radians)"), `nearPlane` ("Near plane") and `farPlane` ("Far plane").

**Acceptance:** Checkpoint 1.

**Transfer:** a material's roughness lies between 0 and 1. Write its line. What does your
program know about it then, and what must somebody still tell it?

<details>
<summary>Hint 1: from the member to its type</summary>

Write a small function first, `propertyField<Member, Nested>(owner)`, that follows the
pointer, or both, and returns the setting itself and not a copy: `decltype(auto)` as its
return type does that. `decltype` of a call to it is then `float&`, and
`std::remove_cvref_t` makes `float` of it. You have no camera at that point.
`std::declval<Owner&>()` pretends that you have one.

</details>

<details>
<summary>Hint 2: two functions in one line</summary>

A lambda without anything between its brackets can be stored in a pointer to a function. It
knows `Member` all the same, because that is no variable. So `makeProperty` returns the
three parts in braces: the descriptor, a lambda that reads, and one that writes.

</details>

<details>
<summary>Hint 3: the right type or none</summary>

`const auto* typed = std::get_if<Type>(&value);` is `nullptr` when something else is in the
variant. Ask that first. Then `propertyField<Member, Nested>(owner) = *typed;`.

</details>

<details>
<summary>Worked solution: <code>makeProperty</code>, <code>findProperty</code>, and a camera</summary>

```cpp
// Follows one pointer to member, or two. What comes back is the setting itself, not a copy.
template<auto Member, auto Nested = nullptr, typename Owner>
decltype(auto) propertyField(Owner& owner)
{
    if constexpr (std::is_same_v<decltype(Nested), std::nullptr_t>) { return (owner.*Member); }
    else { return ((owner.*Member).*Nested); }
}

template<typename Owner, auto Member, auto Nested = nullptr>
constexpr PropertyBinding<Owner> makeProperty(std::string_view key, std::string_view label)
{
    using Type = std::remove_cvref_t<decltype(propertyField<Member, Nested>(std::declval<Owner&>()))>;
    return {
        { key, label, propertyType<Type>() },
        [](const Owner& owner) -> PropertyValue { return propertyField<Member, Nested>(owner); },
        [](Owner& owner, const PropertyValue& value, std::string& error) {
            const auto* typed = std::get_if<Type>(&value);
            if (typed == nullptr)
            {
                error = "Scene property value has the wrong type.";
                return false;
            }
            propertyField<Member, Nested>(owner) = *typed;
            return true;
        }
    };
}
```

```cpp
constexpr std::array cameraBindings = {
    makeProperty<Camera, &Camera::verticalFov>("verticalFov", "Vertical FOV (radians)"),
    makeProperty<Camera, &Camera::nearPlane>("nearPlane", "Near plane"),
    makeProperty<Camera, &Camera::farPlane>("farPlane", "Far plane"),
};
```

```cpp
template<typename Owner, std::size_t Count>
const PropertyBinding<Owner>* findProperty(const std::array<PropertyBinding<Owner>, Count>& bindings, std::string_view key)
{
    for (const auto& binding : bindings)
    {
        if (binding.descriptor.key == key) { return &binding; }
    }
    return nullptr;
}

} // namespace
```

A search from the first to the last is fast enough for a list of at most fourteen names.

**The transfer.** `makeProperty<Material, &Material::roughness>("roughness", "Roughness"),`.
The program can find it now, read it, and write it, and refuses a string. It does not know
about 0 and 1. And it does not know that the graphics card has a copy of each material,
which stays as it was. That is section 7.

</details>

A door for now, below the unnamed namespace:

```cpp
namespace pf::scene {

// For now: cameras only, and nobody looks at the value. Section 3 replaces this function.
bool WriteSceneProperty(Scene& scene, PropertyTarget, uint32_t index,
                        std::string_view key, const PropertyValue& value, std::string& error)
{
    const auto* binding = findProperty(cameraBindings, key);
    if (binding == nullptr) { error = "Unknown scene property key."; return false; }
    return binding->write(scene.GetCamera(index), value, error);
}

} // namespace pf::scene
```

### Checkpoint 1: one setting, by its name

Run `GenerateProjects.bat`. Put this at the start of `main`, for this check only, and
**predict** the four lines:

```cpp
    // Checkpoint 1 only. Needs "PillowFort/Scene/SceneProperties.h".
    {
        scene::Scene   world;
        const uint32_t camera = world.AddCamera(scene::Camera{});
        const auto     change = [&](std::string_view key, const scene::PropertyValue& value) {
            std::string          error;
            const bool           accepted = scene::WriteSceneProperty(world, scene::PropertyTarget::Camera, camera, key, value, error);
            const scene::Camera& lens     = world.GetCamera(camera);
            Log::info(std::format("{}: {} It sees from {:.2f} m to {:.2f} m.", key, accepted ? "accepted." : error, lens.nearPlane, lens.farPlane).c_str());
        };
        change("nearPlane", 0.2f);
        change("nearPlane", std::string("close"));
        change("near", 0.3f);
        change("farPlane", 0.05f);
    }
```

<details>
<summary>What it prints</summary>

```text
[INFO] nearPlane: accepted. It sees from 0.20 m to 500.00 m.
[INFO] nearPlane: Scene property value has the wrong type. It sees from 0.20 m to 500.00 m.
[INFO] near: Unknown scene property key. It sees from 0.20 m to 500.00 m.
[INFO] farPlane: accepted. It sees from 0.20 m to 0.05 m.
```

</details>

After every line you see what is in the camera itself. So the name leads to the real
setting, and not to a copy.

**Work it out:** look at the last line. What would you see through this camera? And why did
nothing stop it?

<details>
<summary>Check your answer</summary>

Next to nothing: it draws only what is between 5 cm and 20 cm away. (It takes the two planes
in the wrong order, too, so near and far are exchanged.) 0.05 is a `float`, and more than
that nobody has asked.

</details>

Take the lines out of `main` again, and the include with them. It is the same after every check.

---

## 3. A Change Is Checked Before It Happens

The right type is not enough. The value has to make sense as well.

**Work it out:** there are two ways to refuse a value. You can write it into the camera,
look at the camera, and put the old value back if something is wrong. Or you can change a
*copy*, look at that, and put it into the scene only if it is all right. This page takes the
second way. What can go wrong with the first?

<details>
<summary>Check your answer</summary>

You can forget to put the old value back. And with a node, putting it back is not even
enough. To write into it at all you call `EditLocal`, and that notes that the node has moved,
even if you change your mind. As long as you work on a copy, the scene has not been touched.

And with a copy the scene changes at *one* place, in the last line. Everything that can go wrong comes
before it.

</details>

And look at the *whole* thing, not at the one number. 0.05 is a perfectly good far plane,
for a camera whose near plane is at 0.01.

**Write the four checks**, for a `Node`, a `Camera`, a `Light` and a `Material`: `bool
validate(const Camera& camera, std::string& error)`, and so on. First on paper: what must be
true of a scale? Of a rotation? Of a lens? Of an opacity? And for which light is every
single number fine, and the light still too much?

Then a fifth function, `requireIndex`: is there a thing with this number at all? Your
sentences may be others than mine. (Checkpoint 2 prints mine.)

<details>
<summary>The four checks, and <code>requireIndex</code></summary>

They go into the unnamed namespace, below `findProperty`.

```cpp
bool finite(glm::vec3 v)
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
bool finite(glm::vec4 v)
{
    return finite(glm::vec3(v)) && std::isfinite(v.w);
}
bool unitInterval(float value) { return std::isfinite(value) && value >= 0 && value <= 1; }
bool nonnegative(glm::vec3 value) { return finite(value) && value.x >= 0 && value.y >= 0 && value.z >= 0; }

bool validate(const Node& node, std::string& error)
{
    const auto& t = node.local;
    const auto q = t.rotation;
    if (node.name.size() > 1024 * 1024 || !finite(t.translation) || !finite(t.scale)
        || std::abs(t.scale.x) < 1e-6f || std::abs(t.scale.y) < 1e-6f || std::abs(t.scale.z) < 1e-6f
        || !finite(glm::vec4(q.x, q.y, q.z, q.w)) || std::abs(glm::dot(q, q) - 1.0f) > 1e-3f)
    {
        error = "Node edit needs finite TRS values, nonzero scale, and a unit quaternion.";
        return false;
    }
    return true;
}
bool validate(const Camera& camera, std::string& error)
{
    if (!std::isfinite(camera.verticalFov) || camera.verticalFov <= 0 || camera.verticalFov >= glm::radians(180.0f)
        || !std::isfinite(camera.nearPlane) || !std::isfinite(camera.farPlane)
        || camera.nearPlane <= 0 || camera.farPlane <= camera.nearPlane)
    {
        error = "Camera edit needs 0 < FOV < pi and 0 < near < far.";
        return false;
    }
    return true;
}
bool validate(const Light& light, std::string& error)
{
    const float values[] = { light.intensity, light.exposure, light.colorTemperature, light.angle,
        light.radius, light.width, light.height, light.coneAngle, light.coneSoftness, light.range };
    for (float value : values)
    {
        if (!std::isfinite(value)) { error = "Light values must be finite."; return false; }
    }
    if (!nonnegative(light.color) || light.intensity < 0 || std::abs(light.exposure) > 120
        || light.colorTemperature <= 0 || light.angle < 0 || light.angle > 180
        || light.radius < 0 || light.width < 0 || light.height < 0
        || light.coneAngle < 0 || light.coneAngle > 180 || !unitInterval(light.coneSoftness) || light.range < 0)
    {
        error = "Light edit is outside the supported physical ranges.";
        return false;
    }
    // Every number may be allowed, and what the shader would get still too large for a float: the emission,
    // the radius of a huge panel, or an automatic range. So work the light out, and check what WriteLights
    // checks. The scale of its node is not known here.
    const LightItem resolved = resolveLight(light, glm::mat4(1.0f));
    if (!finite(resolved.emission) || !std::isfinite(resolved.radius) || !std::isfinite(resolved.range)
        || !std::isfinite(resolved.cosOuter) || !std::isfinite(resolved.cosInner))
    {
        error = "Light edit is too large to hold in a float: lower its intensity, exposure or size.";
        return false;
    }
    return true;
}
bool validate(const Material& material, std::string& error)
{
    if (material.name.size() > 1024 * 1024 || !finite(material.baseColor)
        || !nonnegative(glm::vec3(material.baseColor)) || !unitInterval(material.baseColor.a)
        || !nonnegative(material.emissiveColor) || !unitInterval(material.metallic)
        || !unitInterval(material.roughness) || !unitInterval(material.occlusion)
        || !unitInterval(material.opacity) || !unitInterval(material.opacityThreshold)
        || !std::isfinite(material.ior) || material.ior <= 0)
    {
        error = "Material edit needs finite colors, [0, 1] surface factors, and positive IOR.";
        return false;
    }
    return true;
}

bool requireIndex(const Scene& scene, PropertyTarget target, uint32_t index, std::string& error)
{
    const std::size_t count = target == PropertyTarget::Node ? scene.NodeCount()
        : target == PropertyTarget::Camera ? scene.CameraCount()
        : target == PropertyTarget::Light ? scene.LightCount()
        : target == PropertyTarget::Material ? scene.MaterialCount() : 0;
    if (index >= count) { error = "Scene property target index is out of range."; return false; }
    return true;
}
```

- **A scale** must not be 0, because nothing undoes it (Chapter 12, section 9). A negative
  one is a mirror, and stays allowed.
- **A rotation** is four numbers with the length 1.
- **A lens**: an angle between 0 and 180°, and 0 < near < far.
- **A light** of intensity 1000 with an exposure of 120. Both are allowed, and together they
  are 1000 · 2^120, more than a `float` holds. So the check works the light out as Chapter
  16 does for the shader, and looks at what comes out, as `WriteLights` does.
- `NaN` and infinity are never all right. `requireIndex` looks whether there is such a
  thing at all. (After Chapter 63 the place of a node may be empty. Then ask `scene.IsAlive(index)`, too.)

(One thing the check of a light cannot see: the node that it hangs on. If that is a thousand
times larger, the light grows with it, and can still end the program. So can several skies
that are added up.)

</details>

Now the other 28 lines. The node's table stands above the camera's, with a comment for all of them:

```cpp
// Every setting stands here once. Its key is written out, so a member may get another name
// in C++ one day, and a command still finds it.
constexpr std::array nodeBindings = {
    makeProperty<Node, &Node::name>("name", "Name"),
    makeProperty<Node, &Node::visible>("visible", "Visible"),
    makeProperty<Node, &Node::local, &Transform::translation>("translation", "Translation"),
    makeProperty<Node, &Node::local, &Transform::rotation>("rotation", "Rotation (quaternion)"),
    makeProperty<Node, &Node::local, &Transform::scale>("scale", "Scale"),
};
```

and below the camera's:

```cpp
constexpr std::array lightBindings = {
    makeProperty<Light, &Light::color>("color", "Color (linear)"),
    makeProperty<Light, &Light::intensity>("intensity", "Intensity"),
    makeProperty<Light, &Light::exposure>("exposure", "Exposure (stops)"),
    makeProperty<Light, &Light::normalize>("normalize", "Normalize"),
    makeProperty<Light, &Light::enableColorTemperature>("enableColorTemperature", "Color temperature"),
    makeProperty<Light, &Light::colorTemperature>("colorTemperature", "Kelvin"),
    makeProperty<Light, &Light::angle>("angle", "Angle (degrees)"),
    makeProperty<Light, &Light::radius>("radius", "Radius"),
    makeProperty<Light, &Light::width>("width", "Width"),
    makeProperty<Light, &Light::height>("height", "Height"),
    makeProperty<Light, &Light::shaping>("shaping", "Cone (spot)"),
    makeProperty<Light, &Light::coneAngle>("coneAngle", "Cone angle (degrees)"),
    makeProperty<Light, &Light::coneSoftness>("coneSoftness", "Cone softness"),
    makeProperty<Light, &Light::range>("range", "Range (0 = automatic)"),
};
constexpr std::array materialBindings = {
    makeProperty<Material, &Material::name>("name", "Name"),
    makeProperty<Material, &Material::baseColor>("baseColor", "Base color (linear)"),
    makeProperty<Material, &Material::emissiveColor>("emissiveColor", "Emissive color (linear)"),
    makeProperty<Material, &Material::metallic>("metallic", "Metallic"),
    makeProperty<Material, &Material::roughness>("roughness", "Roughness"),
    makeProperty<Material, &Material::occlusion>("occlusion", "Occlusion"),
    makeProperty<Material, &Material::opacity>("opacity", "Opacity"),
    makeProperty<Material, &Material::opacityThreshold>("opacityThreshold", "Opacity threshold"),
    makeProperty<Material, &Material::ior>("ior", "Index of refraction"),
};
```

**Work it out:** you copy the line of `width` to make the one for `height`, and forget to
change the key. What does your program do now?

<details>
<summary>Check your answer</summary>

It compiles. "Width" and "Height" both change the width of the light, because the search
finds the first of the two, and `height` cannot be found at all.

</details>

The tables are there while the program is compiled, so the compiler can look for that. Below
the tables:

```cpp
template<typename Owner, std::size_t Count>
constexpr bool uniquePropertyKeys(const std::array<PropertyBinding<Owner>, Count>& bindings)
{
    for (std::size_t i = 0; i < Count; ++i)
    {
        if (bindings[i].descriptor.key.empty()) { return false; }
        for (std::size_t j = 0; j < i; ++j)
        {
            if (bindings[i].descriptor.key == bindings[j].descriptor.key) { return false; }
        }
    }
    return true;
}
static_assert(uniquePropertyKeys(nodeBindings) && uniquePropertyKeys(cameraBindings)
    && uniquePropertyKeys(lightBindings) && uniquePropertyKeys(materialBindings), "Duplicate or empty scene property key.");
```

And whoever wants to know which settings there are gets the descriptors, without the
functions beside them:

```cpp
template<typename Owner, std::size_t Count>
constexpr auto describeProperties(const std::array<PropertyBinding<Owner>, Count>& bindings)
{
    std::array<PropertyDescriptor, Count> descriptors{};
    for (std::size_t i = 0; i < Count; ++i) { descriptors[i] = bindings[i].descriptor; }
    return descriptors;
}
constexpr auto nodeProperties = describeProperties(nodeBindings);
constexpr auto cameraProperties = describeProperties(cameraBindings);
constexpr auto lightProperties = describeProperties(lightBindings);
constexpr auto materialProperties = describeProperties(materialBindings);
```

```cpp
// In namespace pf::scene, above WriteSceneProperty.
std::span<const PropertyDescriptor> SceneProperties(PropertyTarget target)
{
    switch (target)
    {
    case PropertyTarget::Node: return nodeProperties;
    case PropertyTarget::Camera: return cameraProperties;
    case PropertyTarget::Light: return lightProperties;
    case PropertyTarget::Material: return materialProperties;
    }
    return {};
}

bool ValidateSceneProperties(const Scene& scene, std::string& error)
{
    error.clear();
    for (uint32_t i = 0; i < scene.NodeCount(); ++i) { if (!validate(scene.GetNode(i), error)) { return false; } }
    for (uint32_t i = 0; i < scene.CameraCount(); ++i) { if (!validate(scene.GetCamera(i), error)) { return false; } }
    for (uint32_t i = 0; i < scene.LightCount(); ++i) { if (!validate(scene.GetLight(i), error)) { return false; } }
    for (uint32_t i = 0; i < scene.MaterialCount(); ++i) { if (!validate(scene.GetMaterial(i), error)) { return false; } }
    return true;
}
```

The second function looks at a whole scene. Section 6 uses it for a scene that comes out of a file.

<a id="ch45-typed-properties"></a>

### Attempt CH45-typed-properties: all right, or nothing at all

Write `ReadSceneProperty`, and `WriteSceneProperty` in place of the one for now.

- Four questions, in this order. Is there such a thing (`requireIndex`)? Has it such a
  setting (`findProperty`; if not, `Unknown scene property key.`)? Is the value of the right
  type? Does the whole thing make sense afterwards? The first "no" is the answer.
- When all is well, `error` is empty.
- A camera, a light and a material are copied whole, and the copy goes back into the scene.
- A node is not. Look at what is in a `Node`. What would you copy for nothing? And with
  which functions of the scene do name, visibility and transform go back?
- An enum can hold a number that is none of its names. After the `switch` return `false` for
  it, with the message of a wrong index.

**Acceptance:** Checkpoint 2.

**Transfer:** a camera sees from 0.1 m to 500 m. It shall see from 600 m to 1000 m. In which
order do you make the two changes? And what would someone need who has to change several
settings at once?

<details>
<summary>Hint 1: the same steps for four types</summary>

Find the setting, write it into the copy, look at the copy: these steps are the same for all
four. A lambda with `auto&` for the copy and for the table does them once. Around it is a
`switch` over `target`.

</details>

<details>
<summary>Hint 2: nothing is half done</summary>

`binding->write` has not touched the copy if it returns `false`, and `validate` only looks.
So `return false` is all that you need at every step before the last.

</details>

<details>
<summary>Hint 3: a node goes back by its own functions</summary>

`SetName`, `SetVisible`, and `EditLocal(index) = candidate.local`. The last one also notes
that the node has moved. Without that note neither the node nor its children would move.

</details>

<details>
<summary>Worked solution: <code>ReadSceneProperty</code> and <code>WriteSceneProperty</code></summary>

```cpp
bool ReadSceneProperty(const Scene& scene, PropertyTarget target, uint32_t index,
                       std::string_view key, PropertyValue& value, std::string& error)
{
    error.clear();
    if (!requireIndex(scene, target, index, error)) { return false; }
    const auto read = [&](const auto& owner, const auto& bindings) {
        const auto* binding = findProperty(bindings, key);
        if (binding == nullptr) { error = "Unknown scene property key."; return false; }
        value = binding->read(owner);
        return true;
    };
    switch (target)
    {
    case PropertyTarget::Node: return read(scene.GetNode(index), nodeBindings);
    case PropertyTarget::Camera: return read(scene.GetCamera(index), cameraBindings);
    case PropertyTarget::Light: return read(scene.GetLight(index), lightBindings);
    case PropertyTarget::Material: return read(scene.GetMaterial(index), materialBindings);
    }
    error = "Scene property target index is out of range.";
    return false;
}

bool WriteSceneProperty(Scene& scene, PropertyTarget target, uint32_t index,
                        std::string_view key, const PropertyValue& value, std::string& error)
{
    error.clear();
    if (!requireIndex(scene, target, index, error)) { return false; }
    const auto write = [&](auto& candidate, const auto& bindings) {
        const auto* binding = findProperty(bindings, key);
        if (binding == nullptr) { error = "Unknown scene property key."; return false; }
        if (!binding->write(candidate, value, error)) { return false; }
        return validate(candidate, error);
    };
    switch (target)
    {
    case PropertyTarget::Node:
    {
        const Node& node = scene.GetNode(index);
        // Only what can be edited. The list of children stays in the scene.
        Node candidate{ .name = node.name, .local = node.local, .visible = node.visible };
        if (!write(candidate, nodeBindings)) { return false; }
        if (key == "name") { scene.SetName(index, std::move(candidate.name)); }
        else if (key == "visible") { scene.SetVisible(index, candidate.visible); }
        else { scene.EditLocal(index) = candidate.local; }
        return true;
    }
    case PropertyTarget::Camera:
    {
        Camera candidate = scene.GetCamera(index);
        if (!write(candidate, cameraBindings)) { return false; }
        scene.GetCamera(index) = candidate;
        return true;
    }
    case PropertyTarget::Light:
    {
        Light candidate = scene.GetLight(index);
        if (!write(candidate, lightBindings)) { return false; }
        scene.GetLight(index) = candidate;
        return true;
    }
    case PropertyTarget::Material:
    {
        Material candidate = scene.GetMaterial(index);
        if (!write(candidate, materialBindings)) { return false; }
        scene.GetMaterial(index) = std::move(candidate);
        return true;
    }
    }
    error = "Scene property target index is out of range.";
    return false;
}
```

A node's `children` can be thousands of numbers. The copy leaves them out, and `world` as well.

**The transfer.** First the far plane, to 1000, and then the near one, to 600. The other way
round the first change would make a camera that sees from 600 to 500, and be refused.
Someone who changes several settings at once needs one copy with all the changes in it, one
check at the end, and one step into the scene.

</details>

<details>
<summary>Where everything stands in <code>SceneProperties.cpp</code> now</summary>

```text
SceneProperties.cpp
  includes
  namespace {
      PropertyBinding, propertyType, propertyField, makeProperty       section 2
      nodeBindings, cameraBindings, lightBindings, materialBindings    sections 2 and 3
      uniquePropertyKeys, describeProperties and its four arrays       section 3
      findProperty                                                     section 2
      finite, unitInterval, nonnegative                                section 3
      validate, for each of the four                                   section 3
      requireIndex                                                     section 3
  }
  namespace pf::scene {
      SceneProperties, ValidateSceneProperties                         section 3
      ReadSceneProperty, WriteSceneProperty                            section 3
  }
```

The order only has to put each thing before its first use.

</details>

### Checkpoint 2: seven changes

At the start of `main`, for this check only. The child hangs on the parent, 1 m above it.
**Predict** the last eight lines:

```cpp
    // Checkpoint 2 only. Needs "PillowFort/Scene/SceneProperties.h".
    {
        using scene::PropertyTarget;
        for (const PropertyTarget target : { PropertyTarget::Node, PropertyTarget::Camera, PropertyTarget::Light, PropertyTarget::Material })
        {
            std::string names = "Names:";
            for (const scene::PropertyDescriptor& property : scene::SceneProperties(target)) { names += std::format(" {}", property.key); }
            Log::info(names.c_str());
        }

        scene::Scene           world;
        const scene::NodeIndex parent = world.AddNode("Parent");
        const scene::NodeIndex child  = world.AddNode("Child", parent, { .translation = { 0.0f, 1.0f, 0.0f } });
        const uint32_t         camera = world.AddCamera(scene::Camera{});
        const uint32_t         lamp   = world.AddLight(scene::Light{});
        const auto change = [&](PropertyTarget target, uint32_t index, std::string_view key, const scene::PropertyValue& value) {
            std::string error;
            const bool  accepted = scene::WriteSceneProperty(world, target, index, key, value, error);
            world.UpdateWorldTransforms();
            const glm::vec3 at(world.GetNode(child).world[3]);
            Log::info(std::format("{}: {} The child is at ({:.0f}, {:.0f}, {:.0f}).", key, accepted ? "accepted." : error, at.x, at.y, at.z).c_str());
        };
        change(PropertyTarget::Node, parent, "translation", glm::vec3(3.0f, 4.0f, 5.0f));
        change(PropertyTarget::Node, parent, "translation", std::string("three"));
        change(PropertyTarget::Node, parent, "position", glm::vec3(0.0f));
        change(PropertyTarget::Node, 7, "visible", false);
        change(PropertyTarget::Node, parent, "scale", glm::vec3(0.0f));
        change(PropertyTarget::Camera, camera, "farPlane", 0.05f);
        change(PropertyTarget::Light, lamp, "exposure", 130.0f);

        scene::PropertyValue value;
        std::string          error;
        if (scene::ReadSceneProperty(world, PropertyTarget::Camera, camera, "farPlane", value, error)) { Log::info(std::format("farPlane is {:.0f} m.", std::get<float>(value)).c_str()); }
    }
```

<details>
<summary>What it prints</summary>

```text
[INFO] Names: name visible translation rotation scale
[INFO] Names: verticalFov nearPlane farPlane
[INFO] Names: color intensity exposure normalize enableColorTemperature colorTemperature angle radius width height shaping coneAngle coneSoftness range
[INFO] Names: name baseColor emissiveColor metallic roughness occlusion opacity opacityThreshold ior
[INFO] translation: accepted. The child is at (3, 5, 5).
[INFO] translation: Scene property value has the wrong type. The child is at (3, 5, 5).
[INFO] position: Unknown scene property key. The child is at (3, 5, 5).
[INFO] visible: Scene property target index is out of range. The child is at (3, 5, 5).
[INFO] scale: Node edit needs finite TRS values, nonzero scale, and a unit quaternion. The child is at (3, 5, 5).
[INFO] farPlane: Camera edit needs 0 < FOV < pi and 0 < near < far. The child is at (3, 5, 5).
[INFO] exposure: Light edit is outside the supported physical ranges. The child is at (3, 5, 5).
[INFO] farPlane is 500 m.
```

</details>

- The first change moves the parent, and the child has come along. If it stays at (0, 1, 0),
  you changed the copy and did not give it back.
- After every refused change all is as it was: the child is in its place, and the camera
  ends at 500 m.
- The first four lines come out of a loop that knows no setting. That is what section 4 needs.

**Work it out:** a USD file has a material with a roughness of 1.2. The importer takes it as
it is. You change the *color* of this material. What happens?

<details>
<summary>Check your answer</summary>

The change is refused, and the message speaks of "[0, 1] surface factors". The copy has the
1.2 in it, and it is looked at as a whole. Set the roughness right first, and then the
color. (Chapter 15's importer takes what the file says. `ValidateSceneProperties` after an
import would tell you at once.)

</details>

---

## 4. Generate Controls From The Described Values

In Chapters 12 and 16 you wrote a field for every setting by hand. Now a loop can ask which
settings there are, and of which type each is.

**Work it out:** which kind of field would you draw for each of the six types? For one of
them that is not the end of it. Which, and what is missing?

<details>
<summary>Check your answer</summary>

A checkbox for a `bool`, a text field for a string, and drags with one, three and four
numbers for the rest.

The quaternion needs one thing more. If you change one of its numbers, its length is no
longer 1, and `validate` refuses it. So divide it by its length before you hand it in.
(Nobody likes to turn things by quaternion. The inspector's three angles stay.)

</details>

<a id="guarded-dragfloat4"></a>

Four numbers in one drag are new. So Chapter 12's guarded `dragFloat3` gets a sister. In
`DemoPanel.h`, after `dragFloat3`:

```cpp
bool dragFloat4(const char*, float*, float = 1, float = 0, float = 0, const char* = "%.3f", ImGuiSliderFlags = 0);
```

and in `DemoPanel.cpp`, after its `dragFloat3`:

```cpp
bool dragFloat4(const char* label, float* value, float speed, float low, float high, const char* format,
                ImGuiSliderFlags flags)
{
    const float before[4] = { value[0], value[1], value[2], value[3] };
    return ImGui::DragFloat4(label, value, speed, low, high, format, flags)
        && keepFinite(value, before, 4, low <= high ? low : 0.0f);
}
```

<a id="ch45-generated-inspector"></a>

### Attempt CH45-generated-inspector: a panel that knows no setting

```cpp
bool drawReflectedProperties(Scene& scene, PropertyTarget target, uint32_t index, std::string& error);
```

Write it in `ScenePanels.cpp`, inside the namespace, above `drawSceneHierarchy`.

- For each setting that `SceneProperties` names: read it, draw the field for the type that
  is in the variant, and if the field has changed, hand the new value to
  `WriteSceneProperty`.
- It returns whether at least one change was accepted.
- `error` keeps the message of a refused change until another change is accepted.
- ImGui tells two fields apart by their IDs. It makes an ID from the label, and from what
  you have pushed. Two materials both have a "Roughness". What do you push, so that they are
  never the same field? And if there is a `###` in a label, only what follows it goes into
  the ID, and only what stands before it is shown. What do you write there, so that you may
  change a label?
- `ImGui::InputText` writes into an array of `char` that you give it. The old field ends a
  name after 127 characters. Take a `std::vector<char>` with room to spare.

**Acceptance:** Checkpoint 3.

**Transfer:** a light's color and a node's translation are both a `glm::vec3`, and get the
same three numbers. Why is that not good for the color? What would `PropertyDescriptor` have
to say so that the loop could do better?

<details>
<summary>Hint 1: change the value that you have, not the scene</summary>

`ReadSceneProperty` gives you a copy in a `PropertyValue`. `std::get_if<float>(&value)`
points into it, and ImGui can write there. Then hand in the whole variant. If it is refused,
the next frame reads the old value again, and the field shows that.

</details>

<details>
<summary>Hint 2: what makes a field unique</summary>

The kind of thing, its index, and the key. Push the first two around the loop, and the key
in it. Then the same word can stand behind every label, such as `"###value"`.

</details>

<details>
<summary>Hint 3: one <code>if</code> after the other</summary>

`if (auto* boolean = std::get_if<bool>(&value)) { ... } else if (auto* number =
std::get_if<float>(&value)) { ... }`, and so on. The type comes from the value that you
hold. So you can never take a string for a number, whatever a table says.

</details>

<details>
<summary>Worked solution: <code>drawReflectedProperties</code></summary>

```cpp
bool drawReflectedProperties(Scene& scene, PropertyTarget target, uint32_t index, std::string& error)
{
    bool changed = false;
    ImGui::PushID(static_cast<int>(target));
    ImGui::PushID(static_cast<int>(index));
    for (const PropertyDescriptor& property : SceneProperties(target))
    {
        PropertyValue value;
        std::string readError;
        if (!ReadSceneProperty(scene, target, index, property.key, value, readError))
        {
            error = readError;
            continue;
        }
        ImGui::PushID(property.key.data(), property.key.data() + property.key.size());
        bool edited = false;
        // The ID comes from what follows ###, and from the key. So the label may change.
        const std::string label = std::string(property.label) + "###value";
        if (auto* boolean = std::get_if<bool>(&value))
        {
            edited = ImGui::Checkbox(label.c_str(), boolean);
        }
        else if (auto* number = std::get_if<float>(&value))
        {
            edited = pf::debug_panels::dragFloat(label.c_str(), number, 0.01f);
        }
        else if (auto* vector3 = std::get_if<glm::vec3>(&value))
        {
            edited = pf::debug_panels::dragFloat3(label.c_str(), &vector3->x, 0.01f);
        }
        else if (auto* vector4 = std::get_if<glm::vec4>(&value))
        {
            edited = pf::debug_panels::dragFloat4(label.c_str(), &vector4->x, 0.01f);
        }
        else if (auto* rotation = std::get_if<glm::quat>(&value))
        {
            edited = pf::debug_panels::dragFloat4(label.c_str(), &rotation->x, 0.01f);
            const float length = glm::length(*rotation);
            if (edited && std::isfinite(length) && length > 1e-6f) { *rotation /= length; }
        }
        else if (auto* text = std::get_if<std::string>(&value))
        {
            std::vector<char> buffer(std::max<std::size_t>(text->size() + 256, 1024), '\0');
            std::memcpy(buffer.data(), text->data(), text->size());
            edited = ImGui::InputText(label.c_str(), buffer.data(), buffer.size());
            if (edited) { *text = buffer.data(); }
        }
        if (edited)
        {
            std::string writeError;
            if (WriteSceneProperty(scene, target, index, property.key, value, writeError))
            {
                changed = true;
                error.clear();
            }
            else { error = writeError; }
        }
        ImGui::PopID();
    }
    ImGui::PopID();
    ImGui::PopID();
    return changed;
}
```

`ScenePanels.cpp` includes `<cmath>` for it.

**The transfer.** Colors are linear in the scene. 0.2 looks brighter than you would think,
and nobody sees a brown in three numbers. The descriptor would have to say what the three
numbers *are*: "this is a color". It could say more, too: a range, a unit, a text to help.
You will want that in time. Each of these is one more word in the one line of a setting.

</details>

### Where it goes

`ScenePanels.h` includes `"PillowFort/Scene/SceneProperties.h"` and gets the declaration of
the function. `SceneEditorState` gets three members, after `transformError`:

```cpp
    bool editMaterials = false;     // section 7 switches it on
    bool materialsChanged = false;
    std::string propertyError;
```

The new rows stand at the end of `drawNodeInspector`, inside the branch for a selected node,
below its last `ImGui::PopID()`:

```cpp
if (ImGui::TreeNode("Reflected properties"))
{
    drawReflectedProperties(scene, PropertyTarget::Node, index, state.propertyError);
    if (node.camera != NO_COMPONENT && ImGui::TreeNode("Camera properties"))
    {
        drawReflectedProperties(scene, PropertyTarget::Camera, node.camera, state.propertyError);
        ImGui::TreePop();
    }
    if (node.light != NO_COMPONENT && ImGui::TreeNode("Light properties"))
    {
        drawReflectedProperties(scene, PropertyTarget::Light, node.light, state.propertyError);
        ImGui::TreePop();
    }
    if (state.editMaterials && node.mesh != NO_COMPONENT)
    {
        std::vector<uint32_t> shown;
        for (const Submesh& submesh : scene.GetMesh(node.mesh).data.submeshes)
        {
            const uint32_t material = submesh.materialIndex;
            if (std::find(shown.begin(), shown.end(), material) != shown.end()) { continue; }
            shown.push_back(material);
            ImGui::PushID(static_cast<int>(material));
            if (ImGui::TreeNode("Material", "%s", scene.GetMaterial(material).name.c_str()))
            {
                state.materialsChanged |= drawReflectedProperties(scene,
                    PropertyTarget::Material, material, state.propertyError);
                ImGui::TreePop();
            }
            ImGui::PopID();
        }
    }
    ImGui::TreePop();
}
if (!state.propertyError.empty()) { ImGui::TextWrapped("%s", state.propertyError.c_str()); }
```

The materials wait for section 7: `editMaterials` is `false`, so they are not drawn yet. A
mesh with several parts may use the same material twice. It is drawn once.

### The old fields use the same door

The fields from Chapters 12 and 16 still write straight into the scene, and past every
check. **Write it:** let them hand in their values, too.

- In `drawNodeInspector` name, visibility and the three fields of the transform each become
  a call to `WriteSceneProperty`. The flag `edited`, and the one line at the end that wrote
  the whole transform, go. If a turn is refused, the three angles go back to what the node
  has.
- `drawLightInspector` takes the scene, the index of the light and `error`, in place of a
  `Light&`. It draws a *copy* of the light.
- The angle of a camera goes the same way.

<details>
<summary>The changed lines of <code>drawNodeInspector</code></summary>

After `const Node& node = ...`:

```cpp
            auto commit = [&](std::string_view key, const PropertyValue& value) {
                return WriteSceneProperty(scene, PropertyTarget::Node, index, key, value, state.propertyError);
            };
```

The name and the checkbox:

```cpp
            if (ImGui::InputText("Name", name, sizeof(name))) { commit("name", std::string(name)); }

            bool visible = node.visible;
            if (ImGui::Checkbox("Visible", &visible)) { commit("visible", visible); }
```

The transform, from its `SeparatorText` down to `if (edited) { ... }`:

```cpp
            // Every field hands in its own value, and only when it has changed.
            ImGui::SeparatorText("Local transform");
            Transform local = node.local;
            if (pf::debug_panels::dragFloat3("Translation", &local.translation.x, 0.05f))
            {
                commit("translation", local.translation);
            }

            // Rotation: angles in the UI, a quaternion in the node. Re-derive the
            // angles only when the quaternion changed from outside - another
            // node selected, an animation, a controller - never from our own
            // edit, so the numbers being dragged stay the numbers shown.
            if (state.eulerNode != index || state.eulerSource != node.local.rotation)
            {
                state.eulerDegrees = glm::degrees(glm::eulerAngles(node.local.rotation));
                state.eulerSource  = node.local.rotation;
                state.eulerNode    = index;
            }
            if (pf::debug_panels::dragFloat3("Rotation (deg)", &state.eulerDegrees.x, 0.5f))
            {
                local.rotation    = glm::quat(glm::radians(state.eulerDegrees));
                if (!commit("rotation", local.rotation))
                {
                    state.eulerDegrees = glm::degrees(glm::eulerAngles(node.local.rotation));
                }
                state.eulerSource = node.local.rotation;
            }

            if (pf::debug_panels::dragFloat3("Scale", &local.scale.x, 0.01f))
            {
                // Never exactly 0, which a drag reaches by rounding to "%.3f": a node scaled to
                // nothing has no inverse, and Reparent, SetWorldTransform, and the normal matrix
                // all take one. 0.001 is the smallest the field shows. A negative scale, a
                // mirror, is fine.
                for (int axis = 0; axis < 3; ++axis)
                {
                    if (local.scale[axis] > -0.001f && local.scale[axis] < 0.001f)
                    {
                        local.scale[axis] = local.scale[axis] < 0.0f ? -0.001f : 0.001f;
                    }
                }
                commit("scale", local.scale);
            }
```

The camera, from `Camera& camera = ...` to the end of the slider's braces:

```cpp
                const Camera& camera = scene.GetCamera(node.camera);
                ImGui::SeparatorText("Camera");
                float fovDegrees = glm::degrees(camera.verticalFov);
                if (pf::debug_panels::sliderFloat("Vertical FOV", &fovDegrees, 20.0f, 120.0f, "%.0f deg"))
                {
                    if (WriteSceneProperty(scene, PropertyTarget::Camera, node.camera, "verticalFov",
                                           glm::radians(fovDegrees), state.propertyError))
                    {
                        state.propertyError.clear();
                    }
                }
```

(The slider's `AlwaysClamp` is gone. A typed 170 is an angle like any other. A typed 200 is
none, and the door refuses it.)

And the call for a light:

```cpp
                drawLightInspector(scene, node.light, state.propertyError);
```

</details>

<details>
<summary><code>drawLightInspector</code>, whole</summary>

```cpp
// File scope, above the namespace block (Chapter 16). The numbers of one light.
static void drawLightInspector(pf::scene::Scene& scene, uint32_t index, std::string& error)
{
    using namespace pf::scene;
    Light light = scene.GetLight(index);
    auto commit = [&](std::string_view key, const PropertyValue& value) {
        const bool changed = WriteSceneProperty(scene, PropertyTarget::Light, index, key, value, error);
        light = scene.GetLight(index);
        return changed;
    };
    static const char* const typeNames[] = { "Distant", "Sphere", "Rect", "Disk", "Dome" };
    ImGui::SeparatorText(std::format("Light: {}", typeNames[static_cast<uint32_t>(light.type)]).c_str());

    // Linear in the light, sRGB in the swatch.
    glm::vec3 swatch = pf::scene::linearToSrgb(light.color);
    if (pf::debug_panels::colorEdit3("Color", &swatch.x)) { commit("color", pf::scene::srgbToLinear(swatch)); }
    if (pf::debug_panels::dragFloat("Intensity", &light.intensity, 0.01f, 0.0f, 1.0e6f, "%.3g", ImGuiSliderFlags_Logarithmic))
    {
        commit("intensity", light.intensity);
    }
    if (pf::debug_panels::dragFloat("Exposure (stops)", &light.exposure, 0.05f, -20.0f, 20.0f))
    {
        commit("exposure", light.exposure);
    }
    if (ImGui::Checkbox("Normalize", &light.normalize)) { commit("normalize", light.normalize); }
    if (ImGui::Checkbox("Color temperature", &light.enableColorTemperature))
    {
        commit("enableColorTemperature", light.enableColorTemperature);
    }
    if (light.enableColorTemperature)
    {
        if (pf::debug_panels::sliderFloat("Kelvin", &light.colorTemperature, 1000.0f, 10000.0f, "%.0f"))
        {
            commit("colorTemperature", light.colorTemperature);
        }
    }

    switch (light.type)
    {
    case LightType::Distant:
        if (pf::debug_panels::dragFloat("Angle (deg)", &light.angle, 0.01f, 0.0f, 180.0f)) { commit("angle", light.angle); }
        break;
    case LightType::Sphere:
    case LightType::Disk:
        if (pf::debug_panels::dragFloat("Radius", &light.radius, 0.01f, 0.0f, 100.0f)) { commit("radius", light.radius); }
        break;
    case LightType::Rect:
        if (pf::debug_panels::dragFloat("Width", &light.width, 0.01f, 0.0f, 100.0f)) { commit("width", light.width); }
        if (pf::debug_panels::dragFloat("Height", &light.height, 0.01f, 0.0f, 100.0f)) { commit("height", light.height); }
        break;
    case LightType::Dome:    break;
    }
    if (light.type == LightType::Sphere)
    {
        if (ImGui::Checkbox("Cone (spot)", &light.shaping)) { commit("shaping", light.shaping); }
        if (light.shaping)
        {
            if (pf::debug_panels::sliderFloat("Cone angle", &light.coneAngle, 0.0f, 180.0f, "%.1f deg"))
            {
                commit("coneAngle", light.coneAngle);
            }
            if (pf::debug_panels::sliderFloat("Softness", &light.coneSoftness, 0.0f, 1.0f))
            {
                commit("coneSoftness", light.coneSoftness);
            }
        }
    }
    if (light.type != LightType::Distant && light.type != LightType::Dome)
    {
        if (pf::debug_panels::dragFloat("Range (0 = auto)", &light.range, 0.1f, 0.0f, 10000.0f))
        {
            commit("range", light.range);
        }
    }
}
```

Every `commit` reads the light back. So what you see is always what the scene has, also
after a refusal.

</details>

### Checkpoint 3: 130, once more

Build, and open `LightTest.usda` again. **Predict** each before you do it:

1. Select `Bulb`, and type 130 into its exposure.
2. Open **Reflected properties** and, in it, **Light properties**. Type 0.3 into **Radius**.
   What do the old fields above show?
3. Select `SphereA`. In **Reflected properties** type 0 into the first number of **Scale**.
4. In **Rotation (quaternion)** you see 0, 0, 0 and 1. Type 1 into the first. What are the
   four numbers then? What do the three angles above say?
5. Select `Camera`. In **Reflected properties** open **Camera properties**, and type 60 into
   **Near plane**. What happens to the picture? And to **Far plane**?

<details>
<summary>What you see</summary>

1. The number jumps back to 0, and at the end of the panel (scroll down to it) stands `Light
   edit is outside the supported physical ranges.` The program runs on. The next change that is
   accepted takes the sentence away.
2. The same 0.3. Both write into the same light.
3. The number jumps back to 1, with the sentence about the node. Close the list, and the
   sentence is still there: it stands below the list, not in it. (The old field above does
   not even try. It makes 0.001 of your 0.)
4. 0.707, 0, 0 and 0.707. (1, 0, 0, 1) has the length 1.414, and each number was divided by
   that. It is a turn of 90° about X, and the first angle says so.
5. Everything is gone but the circles that mark the lights, because nothing is 60 m away.
   And the far plane goes from 100 to 120, and that was not you. It was the **Camera**
   window of Chapter 10. As long as it is open, it makes the far plane at least twice the
   near one, in every frame, and it writes past the door. Flying writes past it as well, and
   so does dragging a node onto another. They have limits of their own, so you can leave them as they are.
   But now you know who else writes into your scene. (Type 0.1 again.)

</details>

---

# Part 2 — The Scene In A File (sections 5–6)

## 5. Save What You Decided, Work Out The Rest

**Work it out:** a scene that comes back out of a file has to look the same. Go through what
a `Scene` holds: nodes, meshes, pictures, materials, cameras, lights. For each: what must be
in the file, and what can the program work out again by itself? Write two columns.

<details>
<summary>Check your answer</summary>

| In the file | Worked out again |
| --- | --- |
| Of every node: its name, its parent, its children in their order, its transform, whether it is visible, and what hangs on it | Where it is in the world |
| Of every mesh: its vertices, its indices, and which part has which material | The box around it, and its buffers on the graphics card |
| Every picture, pixel by pixel, and how each material uses it | Images, samplers, descriptor sets |
| Of every camera: its angle and its two planes | The projection, which depends on the window |
| Of every light: its numbers | What the shader gets (Chapter 16, section 2) |
| Which camera you look through | |

The rule: what somebody *decided* goes into the file. What follows from it does not. If you
save both, they can disagree one day, and then which one is right?

One thing breaks the rule. A node's parent follows from the lists of children. The scene
keeps both, so the file does, too, and section 6 has to look whether they agree.

</details>

### Text with names

> **Jump:** your program has written one file for itself so far, the pipeline cache (Chapter
> 6, section 6). That one may be lost, and one that does not fit is thrown away. This one is
> your work. And the program that reads it does not exist yet: it is yours in a year, when
> you have changed half of it. So numbers alone are not enough. The file has to say what
> each of them *is*.

**JSON** is a common way to write that down. `{ "name": "Lamp", "parent": 1 }` is an
**object**, values with names. `[0.0, 1.0, 0.0]` is an **array**, values in an order. An
object may hold arrays and other objects, and so on.

You need no new library. TinyUSDZ brings one along, *JSON for Modern C++*, and your program
has it since Chapter 13, together with its notice. One type is enough, `nlohmann::json`:

```cpp
Json item{ { "name", "Lamp" }, { "children", Json::array() } };
item["children"].push_back(2);
const std::string label = item.at("name").get<std::string>();
```

- `item["children"]` makes the name if it is not there. That is right for writing.
- `item.at("name")` throws an exception if it is not there. That is right for reading.
- `push_back` appends to an array, and `get<std::string>()` makes a C++ value of what is in there.

**Work it out:** what would go wrong if you *read* with `[...]`?

<details>
<summary>Check your answer</summary>

Nobody would tell you that a name is missing or misspelled. The library makes it on the
spot, with nothing in it. (If the document is `const`, it takes for granted that the name is
there.) With `.at` you get a message, and the missing name is in it.

</details>

### The file's front door

**This is `Source/PillowFort/Scene/SceneDocument.h`**, whole. It does not mention JSON.
Nobody outside has to know.

```cpp
// Source/PillowFort/Scene/SceneDocument.h
#pragma once

#include "PillowFort/Scene/Scene.h"

#include <filesystem>
#include <string>

namespace pf::scene {

inline constexpr uint32_t SCENE_DOCUMENT_VERSION = 1;
inline constexpr uint64_t SCENE_DOCUMENT_MAX_BYTES = 256ull * 1024ull * 1024ull;

// false: neither the scene nor the file on the disk has changed, and `error` says why.
// The folder has to be there already.
[[nodiscard]] bool SaveSceneDocument(const std::filesystem::path& path, const Scene& scene, std::string& error);
[[nodiscard]] bool LoadSceneDocument(const std::filesystem::path& path, Scene& scene, std::string& error);

} // namespace pf::scene
```

A `Scene` gives nobody its lists. That is good, and this file is the one exception. In
`Scene.h`, first in the private part:

```cpp
    // SceneDocument.cpp puts a loaded scene together list by list. Nobody else may.
    friend struct SceneDocumentAccess;
```

**This is the beginning of `SceneDocument.cpp`.** The includes and the limits are for the
whole of it:

```cpp
#include "PillowFort/Scene/SceneDocument.h"
#include "PillowFort/Scene/SceneProperties.h"

// Comes with TinyUSDZ. No other file of yours has to know about it.
#include <external/jsonhpp/nlohmann/json.hpp>

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <system_error>
#include <unordered_set>
#include <utility>

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace {

using Json = nlohmann::json;
using namespace pf::scene;
constexpr std::size_t MAX_NODES = 100000;
constexpr std::size_t MAX_COMPONENTS = 100000;
constexpr std::size_t MAX_VERTICES = 4000000;
constexpr std::size_t MAX_INDICES = 12000000;
constexpr uint64_t MAX_IMAGE_BYTES = 256ull * 1024ull * 1024ull;
constexpr uint32_t MAX_DIMENSION = 32768;
constexpr std::size_t MAX_HIERARCHY_DEPTH = 512;
constexpr std::size_t MAX_STRING = 1024 * 1024;
```

Then, still in the unnamed namespace, the helpers that go from JSON to a C++ value and back.
The library would turn a 1.5 into a 1 for you, and a −1 into a node with the number
4294967295. These do not:

```cpp
void require(bool condition, const char* message)
{
    if (!condition) { throw std::runtime_error(message); }
}

const Json& array(const Json& value, std::size_t limit)
{
    require(value.is_array() && value.size() <= limit, "Scene array has the wrong type or exceeds its count limit.");
    return value;
}
uint32_t integer(const Json& value)
{
    require(value.is_number_integer(), "Scene index/dimension must be an integer.");
    if (value.is_number_unsigned())
    {
        const uint64_t number = value.get<uint64_t>();
        require(number <= UINT32_MAX, "Scene integer is outside the uint32 range.");
        return static_cast<uint32_t>(number);
    }
    const int64_t number = value.get<int64_t>();
    require(number >= 0 && number <= UINT32_MAX, "Scene integer is outside the uint32 range.");
    return static_cast<uint32_t>(number);
}
float scalar(const Json& value)
{
    require(value.is_number(), "Scene scalar must be a number.");
    const double number = value.get<double>();
    require(std::isfinite(number) && std::abs(number) <= std::numeric_limits<float>::max(),
            "Scene scalar must be a finite float.");
    return static_cast<float>(number);
}
bool boolean(const Json& value)
{
    require(value.is_boolean(), "Scene flag must be a boolean.");
    return value.get<bool>();
}
std::string string(const Json& value)
{
    require(value.is_string(), "Scene name must be a string.");
    const auto& result = value.get_ref<const std::string&>();
    require(result.size() <= MAX_STRING, "Scene name exceeds its size limit.");
    return result;
}
glm::vec3 vec3(const Json& value)
{
    require(array(value, 3).size() == 3, "Scene vec3 must contain three numbers.");
    return { scalar(value[0]), scalar(value[1]), scalar(value[2]) };
}
glm::vec4 vec4(const Json& value)
{
    require(array(value, 4).size() == 4, "Scene vec4 must contain four numbers.");
    return { scalar(value[0]), scalar(value[1]), scalar(value[2]), scalar(value[3]) };
}
Json encode(glm::vec3 value) { return Json::array({ value.x, value.y, value.z }); }
Json encode(const Transform& value)
{
    const auto q = value.rotation;
    return { { "translation", encode(value.translation) }, { "rotation", Json::array({ q.w, q.x, q.y, q.z }) },
             { "scale", encode(value.scale) } };
}
Transform transform(const Json& value)
{
    const glm::vec4 q = vec4(value.at("rotation"));
    return { .translation = vec3(value.at("translation")), .rotation = glm::quat(q.x, q.y, q.z, q.w),
             .scale = vec3(value.at("scale")) };
}

} // namespace
```

`require` throws when something is not so. A throw is unusual in this guide, but the library
does it, too, and this way every message takes the same road: up to the two functions of the
header, where section 6 catches it.

**Work it out:** look at `encode(const Transform&)`. In which order are the four numbers of
a rotation in the file? And in which order did the inspector show them?

<details>
<summary>Check your answer</summary>

In the file w comes first, in the inspector last. Neither is wrong. But a file must say it
once and never change it, or every saved turn becomes another one.

</details>

At the end of the file:

```cpp
namespace pf::scene {

// Scene lets this struct at its lists, and nobody else.
struct SceneDocumentAccess
{
    static void Validate(const Scene& scene);
    static Json Encode(const Scene& scene);
    static Scene Decode(const Json& document);
};
```

<a id="ch45-document-round-trip"></a>

### Attempt CH45-document-round-trip: a tree, written down and grown again

Write `Encode` and `Decode`, first for the nodes alone. `Validate` waits for section 6.

`Encode` makes one object:

- `format`: always `"PillowFort.Scene"`, and `version`: `SCENE_DOCUMENT_VERSION`. A later
  version of your program can see from them whether it knows this kind of file.
- `activeCamera`: the number of the node.
- Seven arrays: `nodes`, `meshes`, `cameras`, `materials`, `lights`, `textures`,
  `environments`. All but the first stay empty for now.
- In `nodes`, one object for each node, in the scene's order, with `name`, `parent`,
  `children`, `local`, `visible`, `mesh`, `camera` and `light`.

`Decode` goes the other way. It refuses another `format`
(`Not a PillowFort scene document.`) and another `version` (`Unsupported PillowFort scene
document version.`), makes a new `Scene`, fills its list of nodes, and works out the world
matrices.

- A new `Scene` has a node already. What do you do with that?
- Why not build the tree with `AddNode` and `Reparent`? Think of the numbers of the nodes,
  of the order of the children, and of what `Reparent` does to a transform.

**Acceptance:** Checkpoint 4.

**Transfer:** you take the file to another computer that has neither the USD file nor its
pictures. Does it open there, when all seven lists are in it? And the sea of a later chapter
counts its own time, outside of the scene. What of that is in the file?

<details>
<summary>Hint 1: an array of numbers comes for free</summary>

`node.children` is a `std::vector` of numbers. Put it into the braces as it is, and the
library makes an array of it.

</details>

<details>
<summary>Hint 2: every value through a helper</summary>

`string(item.at("name"))`, `integer(item.at("parent"))`, `transform(item.at("local"))`.
`.at` finds out whether it is there, and the helper whether it is the right thing. For a
list there is `array(document.at("nodes"), MAX_NODES)`, and a loop runs through what it
returns.

</details>

<details>
<summary>Hint 3: a node's number is its place</summary>

A node does not say which number it has. It is the place in the list. So push the nodes in
the order of the file, and every `parent` and every child fits. The file has a root of its
own, so empty the list first.

</details>

<details>
<summary>Worked solution: <code>Encode</code> and <code>Decode</code> for the nodes</summary>

```cpp
Json SceneDocumentAccess::Encode(const Scene& scene)
{
    Json document{ { "format", "PillowFort.Scene" }, { "version", SCENE_DOCUMENT_VERSION },
        { "activeCamera", scene.m_activeCamera } };
    for (const char* key : { "nodes", "meshes", "cameras", "materials", "lights", "textures", "environments" })
    {
        document[key] = Json::array();
    }
    for (const Node& node : scene.m_nodes)
    {
        document["nodes"].push_back({ { "name", node.name }, { "parent", node.parent }, { "children", node.children },
            { "local", encode(node.local) }, { "visible", node.visible }, { "mesh", node.mesh },
            { "camera", node.camera }, { "light", node.light } });
    }
    return document;
}

Scene SceneDocumentAccess::Decode(const Json& document)
{
    require(document.is_object() && string(document.at("format")) == "PillowFort.Scene", "Not a PillowFort scene document.");
    require(integer(document.at("version")) == SCENE_DOCUMENT_VERSION, "Unsupported PillowFort scene document version.");
    Scene scene;
    scene.m_nodes.clear();
    scene.m_activeCamera = integer(document.at("activeCamera"));
    for (const auto& item : array(document.at("nodes"), MAX_NODES))
    {
        Node node{ .name = string(item.at("name")), .parent = integer(item.at("parent")),
            .local = transform(item.at("local")), .visible = boolean(item.at("visible")),
            .mesh = integer(item.at("mesh")), .camera = integer(item.at("camera")), .light = integer(item.at("light")) };
        for (const auto& child : array(item.at("children"), MAX_NODES)) { node.children.push_back(integer(child)); }
        scene.m_nodes.push_back(std::move(node));
    }
    scene.UpdateWorldTransforms();
    return scene;
}
```

`AddNode` puts every child at the end of its parent's list. A scene in which you have
dragged nodes around has another order, and `Reparent` works out a new transform for every
node that it moves. The file has the right numbers already. So take them as they are.

**The transfer.** Yes, everything that the picture needs is in it. A shorter file could name
the USD file, and list what you have changed. But then it would need that other file, in the
same place and unchanged. The price of doing without it is the size.

And of the sea nothing at all is in the file, not even the time. You would have to decide
which of its numbers to save, and whether it goes on from there or starts again.

</details>

Two short functions make a door of it, for now:

```cpp
// For now: straight into the file, and out of it, and nobody asks whether it makes sense.
// Section 6 replaces both functions.
bool SaveSceneDocument(const std::filesystem::path& path, const Scene& scene, std::string& error)
{
    std::ofstream output(path, std::ios::binary);
    output << SceneDocumentAccess::Encode(scene).dump(2) << '\n';
    if (!output) { error = "Writing the scene document failed."; return false; }
    return true;
}

bool LoadSceneDocument(const std::filesystem::path& path, Scene& scene, std::string& error)
{
    std::ifstream input(path, std::ios::binary);
    if (!input) { error = "Opening scene document failed."; return false; }
    scene = SceneDocumentAccess::Decode(Json::parse(input));
    return true;
}

} // namespace pf::scene
```

### Checkpoint 4: the lamp comes back

Run `GenerateProjects.bat`. Put this at the start of `main`. A lamp stands on a stand, 1 m
above it, and the stand 2 m to the right of the middle. **Predict** the line:

```cpp
    // Checkpoints 4 and 6 only. Needs "PillowFort/Scene/SceneDocument.h".
    {
        scene::Scene           world;
        const scene::NodeIndex stand = world.AddNode("Stand", scene::ROOT_NODE, { .translation = { 2.0f, 0.0f, 0.0f } });
        const scene::NodeIndex lamp  = world.AddNode("Lamp", stand, { .translation = { 0.0f, 1.0f, 0.0f } });
        std::string            error;
        if (!scene::SaveSceneDocument("small.pfscene", world, error)) { Log::error(error.c_str()); }

        scene::Scene again;
        if (!scene::LoadSceneDocument("small.pfscene", again, error)) { Log::error(error.c_str()); }
        const glm::vec3 at(again.GetNode(lamp).world[3]);
        Log::info(std::format("{} nodes. {} is at ({:.0f}, {:.0f}, {:.0f}).", again.NodeCount(), again.GetNode(lamp).name, at.x, at.y, at.z).c_str());
    }
```

Then open `small.pfscene` in your editor. It lies in the folder that the program was started
in: with F5 in VS Code in the folder of the repository, in Visual Studio in
`Build/Projects`. **Predict** what it says about the lamp.

<details>
<summary>What you see</summary>

```text
[INFO] 3 nodes. Lamp is at (2, 1, 0).
```

The third node is the root. And this is the lamp, in the file:

```text
    {
      "camera": 4294967295,
      "children": [],
      "light": 4294967295,
      "local": {
        "rotation": [
          1.0,
          0.0,
          0.0,
          0.0
        ],
        "scale": [
          1.0,
          1.0,
          1.0
        ],
        "translation": [
          0.0,
          1.0,
          0.0
        ]
      },
      "mesh": 4294967295,
      "name": "Lamp",
      "parent": 1,
      "visible": true
    }
```

(2, 1, 0) is nowhere in it. The file knows that the lamp is 1 m above node 1. The rest was
worked out. 4294967295 is what your code calls `NO_COMPONENT` and `INVALID_NODE`: nothing
there. (The names stand in the order of the alphabet, because the library sorts them.)

</details>

Leave the lines in `main`. You need them once more.

### The other six lists

Each of them is the same work again: one object for each thing, and back.

**Work it out:** `SceneProperties` knows the name and the type of each of the 31 settings,
and there are functions to read and to write them. Why not one loop for all?

<details>
<summary>Check your answer</summary>

You could, and other programs do. Here two things speak against it.

A file is a promise. What you save today must open next year. With a loop, a new row in the
panel would be a new name in the file. Nobody has decided that, and no older file has it.

And most of what the file needs is not in the list: the tree, the meshes, the pictures, what
hangs on a node. That has to be written by hand in any case.

The price is that a setting stands in several places, and nothing reminds you if you forget
one. (If you do write the loop, do not send it through `WriteSceneProperty`. That looks at
the camera after every single value, and one that sees from 600 m to 1000 m fails at its
near plane.)

</details>

**Write the cameras**, after the nodes. Take the keys of their settings as names, so that
one word means one thing.

<details>
<summary>The cameras</summary>

In `Encode`:

```cpp
    for (const Camera& camera : scene.m_cameras)
    {
        document["cameras"].push_back({ { "verticalFov", camera.verticalFov }, { "nearPlane", camera.nearPlane },
            { "farPlane", camera.farPlane } });
    }
```

In `Decode`:

```cpp
    for (const auto& item : array(document.at("cameras"), MAX_COMPONENTS))
    {
        scene.m_cameras.push_back({ .verticalFov = scalar(item.at("verticalFov")),
            .nearPlane = scalar(item.at("nearPlane")), .farPlane = scalar(item.at("farPlane")) });
    }
```

</details>

A light needs one thing first. The sky of a `DomeLight` may be a picture, and the file has
to keep that, too. Chapter 23 shows it behind the scene. Here it is only data.

<details>
<summary>If you have not been in Chapter 23 yet: the picture of a sky</summary>

In `Light.h`, with `<string>` and `<vector>`, above `Light`:

```cpp
struct EnvironmentImage
{
    std::string name;
    uint32_t width = 0;
    uint32_t height = 0;
    std::vector<float> pixels;   // linear RGBA, width * height * 4, top row first
};
inline constexpr uint32_t NO_ENVIRONMENT = UINT32_MAX;
```

In `Light`, one member after `domeTextureAverage`:

```cpp
uint32_t environment = NO_ENVIRONMENT;
```

In `Scene.h`, two functions beside those of the textures, and a private member:

```cpp
uint32_t AddEnvironment(EnvironmentImage image);
const EnvironmentImage& GetEnvironment(uint32_t environment) const;
```

```cpp
std::vector<EnvironmentImage> m_environments;
```

And in `Scene.cpp`:

```cpp
uint32_t Scene::AddEnvironment(EnvironmentImage image)
{
    m_environments.push_back(std::move(image));
    return static_cast<uint32_t>(m_environments.size() - 1);
}

const EnvironmentImage& Scene::GetEnvironment(uint32_t environment) const
{
    return m_environments.at(environment);
}
```

Nobody fills them yet. Chapter 23's importer does.

</details>

A picture is a long row of bytes. **Work it out:** `Checker.png` has 256 × 256 pixels of
four bytes. `dump(2)` writes each number of an array on a line of its own, eight spaces from
the left. How long would the picture be as an array of numbers? And how long as a string of
hexadecimal digits, two for each byte?

<details>
<summary>Check your answer</summary>

262,144 bytes. As a number each takes up to 13 characters: eight spaces, three digits, a
comma, and the end of the line. That makes about 3 million. As digits it is 524,288. And the
library would have to make a value of its own for every single number.

</details>

The rest of the work teaches nothing new. Type it, or copy it.

<details>
<summary>Meshes, materials, lights and pictures: the helpers, and both functions whole</summary>

Three small ones, beside their sisters for a `glm::vec3`:

```cpp
glm::vec2 vec2(const Json& value)
{
    require(array(value, 2).size() == 2, "Scene vec2 must contain two numbers.");
    return { scalar(value[0]), scalar(value[1]) };
}
Json encode(glm::vec2 value) { return Json::array({ value.x, value.y }); }
Json encode(glm::vec4 value) { return Json::array({ value.x, value.y, value.z, value.w }); }
```

Below `transform`, still in the unnamed namespace:

```cpp
Json encode(const TextureInput& value)
{
    return { { "image", value.image }, { "wrapS", static_cast<uint32_t>(value.wrapS) },
        { "wrapT", static_cast<uint32_t>(value.wrapT) }, { "scale", encode(value.scale) },
        { "bias", encode(value.bias) }, { "channel", encode(value.channel) } };
}
TextureInput textureInput(const Json& value)
{
    return { .image = integer(value.at("image")), .wrapS = static_cast<TextureWrap>(integer(value.at("wrapS"))),
        .wrapT = static_cast<TextureWrap>(integer(value.at("wrapT"))), .scale = vec4(value.at("scale")),
        .bias = vec4(value.at("bias")), .channel = vec4(value.at("channel")) };
}

// Byte images use hex to avoid one JSON number/allocation per texel channel.
std::string hex(const std::vector<uint8_t>& bytes)
{
    constexpr char digits[] = "0123456789abcdef";
    std::string result(bytes.size() * 2, '0');
    for (std::size_t i = 0; i < bytes.size(); ++i)
    {
        result[2 * i] = digits[bytes[i] >> 4];
        result[2 * i + 1] = digits[bytes[i] & 15];
    }
    return result;
}
std::vector<uint8_t> unhex(const Json& value, std::size_t expected)
{
    require(value.is_string(), "Texture rgba8Hex must be a string.");
    const auto& text = value.get_ref<const std::string&>();
    require(text.size() == expected * 2, "Texture byte count does not match its dimensions.");
    auto digit = [](char c) -> uint8_t {
        if (c >= '0' && c <= '9') { return static_cast<uint8_t>(c - '0'); }
        if (c >= 'a' && c <= 'f') { return static_cast<uint8_t>(10 + c - 'a'); }
        if (c >= 'A' && c <= 'F') { return static_cast<uint8_t>(10 + c - 'A'); }
        throw std::runtime_error("Texture contains invalid hexadecimal data.");
    };
    std::vector<uint8_t> result(expected);
    for (std::size_t i = 0; i < expected; ++i)
    {
        result[i] = static_cast<uint8_t>((digit(text[2 * i]) << 4) | digit(text[2 * i + 1]));
    }
    return result;
}
uint64_t imageBytes(uint32_t width, uint32_t height, uint32_t channelBytes)
{
    require(width > 0 && height > 0 && width <= MAX_DIMENSION && height <= MAX_DIMENSION,
            "Image dimensions must be in [1, 32768].");
    const uint64_t bytes = uint64_t(width) * height * 4 * channelBytes;
    require(bytes <= MAX_IMAGE_BYTES, "Decoded image exceeds the image byte budget.");
    return bytes;
}
```

`Encode`, in place of yours:

```cpp
Json SceneDocumentAccess::Encode(const Scene& scene)
{
    Json document{ { "format", "PillowFort.Scene" }, { "version", SCENE_DOCUMENT_VERSION },
        { "activeCamera", scene.m_activeCamera } };
    for (const char* key : { "nodes", "meshes", "cameras", "materials", "lights", "textures", "environments" })
    {
        document[key] = Json::array();
    }
    for (const Node& node : scene.m_nodes)
    {
        document["nodes"].push_back({ { "name", node.name }, { "parent", node.parent }, { "children", node.children },
            { "local", encode(node.local) }, { "visible", node.visible }, { "mesh", node.mesh },
            { "camera", node.camera }, { "light", node.light } });
    }
    for (const Mesh& mesh : scene.m_meshes)
    {
        Json item{ { "name", mesh.name }, { "doubleSided", mesh.data.doubleSided },
            { "vertices", Json::array() }, { "indices", mesh.data.indices }, { "submeshes", Json::array() } };
        for (const Vertex& vertex : mesh.data.vertices)
        {
            item["vertices"].push_back({ { "position", encode(vertex.position) }, { "normal", encode(vertex.normal) },
                { "uv", encode(vertex.uv) }, { "tangent", encode(vertex.tangent) } });
        }
        for (const Submesh& submesh : mesh.data.submeshes)
        {
            item["submeshes"].push_back({ { "firstIndex", submesh.firstIndex }, { "indexCount", submesh.indexCount },
                { "material", submesh.materialIndex } });
        }
        document["meshes"].push_back(std::move(item));
    }
    for (const Camera& camera : scene.m_cameras)
    {
        document["cameras"].push_back({ { "verticalFov", camera.verticalFov }, { "nearPlane", camera.nearPlane },
            { "farPlane", camera.farPlane } });
    }
    for (const Material& material : scene.m_materials)
    {
        document["materials"].push_back({ { "name", material.name }, { "baseColor", encode(material.baseColor) },
            { "emissiveColor", encode(material.emissiveColor) }, { "metallic", material.metallic },
            { "roughness", material.roughness }, { "occlusion", material.occlusion }, { "opacity", material.opacity },
            { "opacityThreshold", material.opacityThreshold }, { "ior", material.ior },
            { "baseColorTexture", encode(material.baseColorTexture) }, { "emissiveTexture", encode(material.emissiveTexture) },
            { "normalTexture", encode(material.normalTexture) }, { "metallicTexture", encode(material.metallicTexture) },
            { "roughnessTexture", encode(material.roughnessTexture) }, { "occlusionTexture", encode(material.occlusionTexture) },
            { "opacityTexture", encode(material.opacityTexture) } });
    }
    for (const Light& light : scene.m_lights)
    {
        document["lights"].push_back({ { "type", static_cast<uint32_t>(light.type) }, { "color", encode(light.color) },
            { "intensity", light.intensity }, { "exposure", light.exposure }, { "normalize", light.normalize },
            { "enableColorTemperature", light.enableColorTemperature }, { "colorTemperature", light.colorTemperature },
            { "angle", light.angle }, { "radius", light.radius }, { "width", light.width }, { "height", light.height },
            { "shaping", light.shaping }, { "coneAngle", light.coneAngle }, { "coneSoftness", light.coneSoftness },
            { "domeTextureAverage", encode(light.domeTextureAverage) }, { "environment", light.environment }, { "range", light.range } });
    }
    for (const TextureImage& image : scene.m_textures)
    {
        document["textures"].push_back({ { "name", image.name }, { "width", image.width }, { "height", image.height },
            { "srgb", image.srgb }, { "rgba8Hex", hex(image.pixels) } });
    }
    for (const EnvironmentImage& image : scene.m_environments)
    {
        document["environments"].push_back({ { "name", image.name }, { "width", image.width }, { "height", image.height },
            { "rgba32f", image.pixels } });
    }
    return document;
}
```

and `Decode`:

```cpp
Scene SceneDocumentAccess::Decode(const Json& document)
{
    require(document.is_object() && string(document.at("format")) == "PillowFort.Scene", "Not a PillowFort scene document.");
    require(integer(document.at("version")) == SCENE_DOCUMENT_VERSION, "Unsupported PillowFort scene document version.");
    Scene scene;
    scene.m_nodes.clear();
    scene.m_materials.clear();
    scene.m_activeCamera = integer(document.at("activeCamera"));
    for (const auto& item : array(document.at("nodes"), MAX_NODES))
    {
        Node node{ .name = string(item.at("name")), .parent = integer(item.at("parent")),
            .local = transform(item.at("local")), .visible = boolean(item.at("visible")),
            .mesh = integer(item.at("mesh")), .camera = integer(item.at("camera")), .light = integer(item.at("light")) };
        for (const auto& child : array(item.at("children"), MAX_NODES)) { node.children.push_back(integer(child)); }
        scene.m_nodes.push_back(std::move(node));
    }
    std::size_t vertices = 0, indices = 0;
    for (const auto& item : array(document.at("meshes"), MAX_COMPONENTS))
    {
        Mesh mesh{ .name = string(item.at("name")) };
        mesh.data.doubleSided = boolean(item.at("doubleSided"));
        const auto& vertexArray = array(item.at("vertices"), MAX_VERTICES);
        const auto& indexArray = array(item.at("indices"), MAX_INDICES);
        vertices += vertexArray.size();
        indices += indexArray.size();
        require(vertices <= MAX_VERTICES && indices <= MAX_INDICES, "Scene geometry exceeds its total count budget.");
        mesh.data.vertices.reserve(vertexArray.size());
        for (const auto& vertex : vertexArray)
        {
            mesh.data.vertices.push_back({ .position = vec3(vertex.at("position")), .normal = vec3(vertex.at("normal")),
                .uv = vec2(vertex.at("uv")), .tangent = vec4(vertex.at("tangent")) });
        }
        mesh.data.indices.reserve(indexArray.size());
        for (const auto& index : indexArray) { mesh.data.indices.push_back(integer(index)); }
        for (const auto& submesh : array(item.at("submeshes"), MAX_INDICES / 3))
        {
            mesh.data.submeshes.push_back({ .firstIndex = integer(submesh.at("firstIndex")),
                .indexCount = integer(submesh.at("indexCount")), .materialIndex = integer(submesh.at("material")) });
        }
        mesh.bounds = computeBounds(mesh.data);
        scene.m_meshes.push_back(std::move(mesh));
    }
    for (const auto& item : array(document.at("cameras"), MAX_COMPONENTS))
    {
        scene.m_cameras.push_back({ .verticalFov = scalar(item.at("verticalFov")),
            .nearPlane = scalar(item.at("nearPlane")), .farPlane = scalar(item.at("farPlane")) });
    }
    for (const auto& item : array(document.at("materials"), MAX_COMPONENTS))
    {
        scene.m_materials.push_back({ .name = string(item.at("name")), .baseColor = vec4(item.at("baseColor")),
            .emissiveColor = vec3(item.at("emissiveColor")), .metallic = scalar(item.at("metallic")),
            .roughness = scalar(item.at("roughness")), .occlusion = scalar(item.at("occlusion")),
            .opacity = scalar(item.at("opacity")), .opacityThreshold = scalar(item.at("opacityThreshold")),
            .ior = scalar(item.at("ior")), .baseColorTexture = textureInput(item.at("baseColorTexture")),
            .emissiveTexture = textureInput(item.at("emissiveTexture")), .normalTexture = textureInput(item.at("normalTexture")),
            .metallicTexture = textureInput(item.at("metallicTexture")), .roughnessTexture = textureInput(item.at("roughnessTexture")),
            .occlusionTexture = textureInput(item.at("occlusionTexture")), .opacityTexture = textureInput(item.at("opacityTexture")) });
    }
    for (const auto& item : array(document.at("lights"), MAX_COMPONENTS))
    {
        scene.m_lights.push_back({ .type = static_cast<LightType>(integer(item.at("type"))), .color = vec3(item.at("color")),
            .intensity = scalar(item.at("intensity")), .exposure = scalar(item.at("exposure")),
            .normalize = boolean(item.at("normalize")), .enableColorTemperature = boolean(item.at("enableColorTemperature")),
            .colorTemperature = scalar(item.at("colorTemperature")), .angle = scalar(item.at("angle")),
            .radius = scalar(item.at("radius")), .width = scalar(item.at("width")), .height = scalar(item.at("height")),
            .shaping = boolean(item.at("shaping")), .coneAngle = scalar(item.at("coneAngle")),
            .coneSoftness = scalar(item.at("coneSoftness")), .domeTextureAverage = vec3(item.at("domeTextureAverage")),
            .environment = integer(item.at("environment")), .range = scalar(item.at("range")) });
    }
    uint64_t decodedBytes = 0;
    for (const auto& item : array(document.at("textures"), MAX_COMPONENTS))
    {
        TextureImage image{ .name = string(item.at("name")), .width = integer(item.at("width")),
            .height = integer(item.at("height")), .srgb = boolean(item.at("srgb")) };
        const uint64_t bytes = imageBytes(image.width, image.height, 1);
        decodedBytes += bytes;
        require(decodedBytes <= MAX_IMAGE_BYTES, "Combined decoded images exceed the 256 MiB budget.");
        image.pixels = unhex(item.at("rgba8Hex"), static_cast<std::size_t>(bytes));
        scene.m_textures.push_back(std::move(image));
    }
    for (const auto& item : array(document.at("environments"), MAX_COMPONENTS))
    {
        EnvironmentImage image{ .name = string(item.at("name")), .width = integer(item.at("width")),
            .height = integer(item.at("height")) };
        const uint64_t bytes = imageBytes(image.width, image.height, sizeof(float));
        decodedBytes += bytes;
        require(decodedBytes <= MAX_IMAGE_BYTES, "Combined decoded images exceed the 256 MiB budget.");
        const auto& pixels = array(item.at("rgba32f"), static_cast<std::size_t>(bytes / sizeof(float)));
        require(pixels.size() == bytes / sizeof(float), "Environment float count does not match its dimensions.");
        image.pixels.reserve(pixels.size());
        for (const auto& value : pixels) { image.pixels.push_back(scalar(value)); }
        scene.m_environments.push_back(std::move(image));
    }
    // Section 6 puts a check here.
    scene.UpdateWorldTransforms();
    return scene;
}
```

The materials are cleared as well now, because the file has the default material of its
scene. The box around a mesh is worked out again, by Chapter 12's `computeBounds`. And the
picture of a sky is written as numbers after all. They are `float`s and no bytes, and
nothing is lost that way, but it is long.

</details>

### Checkpoint 5: the same file, twice

If something gets lost on the way, how would you notice? Save a scene, load it, and save
what came out. Two files must be the same, byte for byte. At the start of `main`, for this
check only:

```cpp
    // Checkpoint 5 only. Needs "PillowFort/Scene/SceneDocument.h", "PillowFort/UsdImport/UsdImport.h",
    // "PillowFort/VulkanGraphics/ExecutableFiles.h", <fstream> and <iterator>.
    for (const char* name : { "MaterialTest", "LightTest" })
    {
        const std::string first = std::format("{}.pfscene", name), second = std::format("{}Again.pfscene", name);
        scene::Scene      world, again;
        std::string       error;
        if (const auto result = usd_import::ImportUsdFile(vulkan_graphics::executableDirectory() / "Assets" / "Scenes" / std::format("{}.usda", name), world); !result)
        {
            Log::error(result.message());
            continue;
        }
        const bool done = scene::SaveSceneDocument(first, world, error) && scene::LoadSceneDocument(first, again, error)
                       && scene::SaveSceneDocument(second, again, error);
        const auto text = [](const std::string& file) {
            std::ifstream input(file, std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
        };
        Log::info(std::format("{}: {}", name, !done ? error : text(first) == text(second) ? "the same file, twice." : "two different files!").c_str());
    }
```

It takes a moment in a Debug build. **Predict** which file is larger, `MaterialTest.pfscene`
or `LightTest.pfscene`, and what takes the most room in it.

<details>
<summary>What you see</summary>

```text
[INFO] MaterialTest: the same file, twice.
[INFO] LightTest: the same file, twice.
```

(The lines that the importer writes stand between them.) `MaterialTest.pfscene` is larger.
Its four pictures alone are 1,638,400 characters: three with 256 × 256 pixels, and one with
256 × 32.

</details>

**Work it out:** is this check enough? Think of a member that you forgot in `Encode` *and*
in `Decode`.

<details>
<summary>Check your answer</summary>

No. What is in neither of the two is lost, and both files are the same. A new member of
`Light` has to go into both functions, and nothing reminds you. Those are two more places,
beside its line in `lightBindings` and its rule in `validate`.

</details>

Take these lines out again, and delete the four files. Checkpoint 4's lines stay.

---

## 6. All Of It, Or Nothing

A file can say anything. Somebody has edited it, or half of it is missing, or it comes from
another program.

Try it. In `small.pfscene` the stand has one child, 2. Write 7 instead. Take the line with
`SaveSceneDocument` out of `main`, start again, and **predict** what happens.

<details>
<summary>What happens</summary>

A Debug build stops with `vector subscript out of range`: `UpdateWorldTransforms` has asked
for node 7, and there are three. A Release build does not look, and then anything can
happen.

</details>

Put the line back.

### Is it a tree?

**Work it out:** three numbers in every node say how the tree hangs together: its parent,
its children, and its own place in the list. Which things must be true, so that you can walk
through it without falling off, and without walking for ever? Find four.

<details>
<summary>Check your answer</summary>

1. Every parent and every child is a node that exists. The root alone has no parent.
2. Both sides agree: if A lists B as its child, B names A as its parent.
3. Every node but the root is in exactly one list of children, once.
4. From the root you get to every node.

The fourth does not follow from the others. Two nodes that are each other's parent and child
fulfil the first three.

(After Chapter 63 an empty place has no parent, either. So a scene in which something has ended
is refused here, and cannot be saved. In the viewer nothing ends. To save such a scene you would
leave the empty places out, and give the nodes behind them new numbers.)

</details>

The rest of the scene has rules of this kind, too: a node's `mesh` must be a mesh that
exists, a material's picture a picture that exists, the parts of a mesh must cover its
indices without a gap. And the settings have their own, from section 3.

<a id="ch45-transactional-load"></a>

### Attempt CH45-transactional-load: the old scene, or the whole new one

First the helpers for it, below `imageBytes`, in the unnamed namespace.
(`SceneProperties.cpp` has a `finite` of its own. What stands in an unnamed namespace is
seen in its own file only.)

```cpp
bool finite(glm::vec2 value) { return std::isfinite(value.x) && std::isfinite(value.y); }
bool finite(glm::vec3 value) { return finite(glm::vec2(value)) && std::isfinite(value.z); }
bool finite(glm::vec4 value) { return finite(glm::vec3(value)) && std::isfinite(value.w); }
bool finite(const glm::mat4& value)
{
    for (int column = 0; column < 4; ++column) { if (!finite(value[column])) { return false; } }
    return true;
}
```

- Write the part of `SceneDocumentAccess::Validate` that looks at the nodes. It throws, by
  `require`. Begin with `ValidateSceneProperties`, then your four rules, and what hangs on a
  node must exist. At the end walk from the root, as deep as `MAX_HIERARCHY_DEPTH`. On the
  way work out each world matrix: is it finite, and has it an inverse? And the active camera
  is either none, or a node with a camera.
- `Decode` calls it, right above `UpdateWorldTransforms`. The comment there marks the place.
- Then `LoadSceneDocument`, in place of the one for now. Nothing may leave it as an
  exception: `error` gets the text. And the scene that the caller has handed in must stay as
  it is until the new one is complete. In which line does it change?
- JSON does not forbid the same name twice in one object, and the library takes the last
  one. Whoever edits the first is not told that it does nothing. So refuse it:
  `Scene JSON contains a duplicate object key.` For this `Json::parse` takes a function as
  its second argument, and calls it for every piece that it reads: `callback(int depth,
  Json::parse_event_t event, Json&
  piece)`. You need the events `object_start`, `key` and `object_end`. It returns `true`.

**Acceptance:** Checkpoint 6.

**Transfer:** for a moment two whole scenes are in memory. What do you buy with that? And
when would you rather clear the old one first?

<details>
<summary>Hint 1: count who points at whom</summary>

Make a list of zeros, one for each node. Go through all lists of children, and add 1 for
each child that you meet. In the end there has to be a 1 everywhere but at the root. If a
second one comes along, the same child is in two lists, or twice in one.

</details>

<details>
<summary>Hint 2: a walk without recursion</summary>

A `std::vector` of the nodes that are still to visit, as in Chapter 12's `WorldBounds`. Keep
the depth and the parent's world matrix with each. Count the visits. More visits than nodes:
you walk in a ring. Fewer at the end: there is something that the root does not know about.

</details>

<details>
<summary>Hint 3: one <code>try</code> around everything</summary>

The library throws, `require` throws, and `std::filesystem` throws. All of them are a
`std::exception`, and `what()` is the text. Inside, everything goes into a scene of your
own. The very last step, when nothing can fail any more, moves it over.

</details>

<details>
<summary>Worked solution: <code>Validate</code> and <code>LoadSceneDocument</code></summary>

`Validate` whole, between the struct and `Encode`. The first half is about the nodes. The
second half has the rules for meshes, pictures, materials and lights, and you may copy it.

```cpp
void SceneDocumentAccess::Validate(const Scene& scene)
{
    require(!scene.m_nodes.empty() && scene.m_nodes.size() <= MAX_NODES, "Scene needs a root and at most 100000 nodes.");
    require(!scene.m_materials.empty(), "Scene needs its default material at index zero.");
    for (const std::size_t size : { scene.m_meshes.size(), scene.m_cameras.size(), scene.m_materials.size(),
                                   scene.m_lights.size(), scene.m_textures.size(), scene.m_environments.size() })
    {
        require(size <= MAX_COMPONENTS, "Scene component array exceeds its count limit.");
    }
    std::string propertyError;
    if (!ValidateSceneProperties(scene, propertyError)) { throw std::runtime_error(propertyError); }
    const auto valid = [](uint32_t index, std::size_t count) { return index == NO_COMPONENT || index < count; };
    require(scene.m_nodes[ROOT_NODE].parent == INVALID_NODE, "Scene root must have no parent.");
    std::vector<uint32_t> incoming(scene.m_nodes.size(), 0);
    for (NodeIndex i = 0; i < scene.m_nodes.size(); ++i)
    {
        const Node& node = scene.m_nodes[i];
        require(i == ROOT_NODE || node.parent < scene.m_nodes.size(), "Scene node has an invalid parent.");
        require(valid(node.mesh, scene.m_meshes.size()) && valid(node.camera, scene.m_cameras.size())
                && valid(node.light, scene.m_lights.size()), "Scene node refers to a missing component.");
        for (NodeIndex child : node.children)
        {
            require(child != ROOT_NODE && child < scene.m_nodes.size(), "Scene child index is invalid.");
            require(scene.m_nodes[child].parent == i && ++incoming[child] == 1,
                    "Scene parent/child links disagree or contain duplicate children.");
        }
    }
    for (NodeIndex i = 1; i < incoming.size(); ++i)
    {
        require(incoming[i] == 1, "Every scene node must appear exactly once in its parent's children.");
    }
    struct Visit { NodeIndex node; std::size_t depth; glm::mat4 parent; };
    std::vector<Visit> stack{ { ROOT_NODE, 0, glm::mat4(1) } };
    std::size_t visited = 0;
    while (!stack.empty())
    {
        const Visit visit = stack.back();
        stack.pop_back();
        require(visit.depth <= MAX_HIERARCHY_DEPTH && ++visited <= scene.m_nodes.size(),
                "Scene hierarchy is cyclic or exceeds its depth limit.");
        const Node& node = scene.m_nodes[visit.node];
        const glm::mat4 world = visit.parent * node.local.Matrix();
        require(finite(world) && finite(glm::inverse(world)), "Scene world transform is singular or non-finite.");
        for (NodeIndex child : node.children) { stack.push_back({ child, visit.depth + 1, world }); }
    }
    require(visited == scene.m_nodes.size(), "Scene hierarchy has a cycle or disconnected nodes.");
    require(scene.m_activeCamera == INVALID_NODE || (scene.m_activeCamera < scene.m_nodes.size()
        && scene.m_nodes[scene.m_activeCamera].camera != NO_COMPONENT), "Active camera must name a camera node.");

    std::size_t vertices = 0, indices = 0;
    for (const Mesh& mesh : scene.m_meshes)
    {
        require(mesh.name.size() <= MAX_STRING && !mesh.data.vertices.empty() && !mesh.data.indices.empty()
                && !mesh.data.submeshes.empty(), "Scene mesh is empty or has an oversized name.");
        vertices += mesh.data.vertices.size();
        indices += mesh.data.indices.size();
        require(vertices <= MAX_VERTICES && indices <= MAX_INDICES, "Scene geometry exceeds its total count budget.");
        for (const Vertex& vertex : mesh.data.vertices)
        {
            require(finite(vertex.position) && finite(vertex.normal) && finite(vertex.uv) && finite(vertex.tangent),
                    "Scene mesh vertex is non-finite.");
        }
        for (uint32_t index : mesh.data.indices) { require(index < mesh.data.vertices.size(), "Mesh index refers to a missing vertex."); }
        uint64_t covered = 0;
        for (const Submesh& submesh : mesh.data.submeshes)
        {
            require(submesh.firstIndex == covered && submesh.indexCount > 0 && submesh.indexCount % 3 == 0
                    && covered + submesh.indexCount <= mesh.data.indices.size()
                    && submesh.materialIndex < scene.m_materials.size(), "Submesh range/material is invalid.");
            covered += submesh.indexCount;
        }
        require(covered == mesh.data.indices.size(), "Submeshes must cover every triangle index exactly once.");
    }
    uint64_t decodedBytes = 0;
    for (const TextureImage& image : scene.m_textures)
    {
        const uint64_t expected = imageBytes(image.width, image.height, 1);
        decodedBytes += expected;
        require(image.name.size() <= MAX_STRING && image.pixels.size() == expected, "Texture dimensions/byte count are invalid.");
    }
    for (const EnvironmentImage& image : scene.m_environments)
    {
        const uint64_t expected = imageBytes(image.width, image.height, sizeof(float));
        decodedBytes += expected;
        require(image.name.size() <= MAX_STRING && uint64_t(image.pixels.size()) * sizeof(float) == expected,
                "Environment dimensions/float count are invalid.");
        for (float value : image.pixels) { require(std::isfinite(value), "Environment image contains non-finite values."); }
    }
    require(decodedBytes <= MAX_IMAGE_BYTES, "Combined decoded images exceed the 256 MiB budget.");
    for (const Material& material : scene.m_materials)
    {
        for (const TextureInput* input : { &material.baseColorTexture, &material.emissiveTexture, &material.normalTexture,
            &material.metallicTexture, &material.roughnessTexture, &material.occlusionTexture, &material.opacityTexture })
        {
            require(valid(input->image, scene.m_textures.size()) && static_cast<uint32_t>(input->wrapS) < 4
                    && static_cast<uint32_t>(input->wrapT) < 4 && finite(input->scale) && finite(input->bias)
                    && finite(input->channel), "Material texture input is invalid.");
        }
    }
    for (const Light& light : scene.m_lights)
    {
        require(static_cast<uint32_t>(light.type) <= static_cast<uint32_t>(LightType::Dome)
                && valid(light.environment, scene.m_environments.size()) && finite(light.domeTextureAverage),
                "Light type or environment reference is invalid.");
    }
}
```

In `Decode`, in place of its comment:

```cpp
    Validate(scene);
```

```cpp
bool LoadSceneDocument(const std::filesystem::path& path, Scene& scene, std::string& error)
{
    error.clear();
    try
    {
        const uint64_t bytes = std::filesystem::file_size(path);
        require(bytes > 0 && bytes <= SCENE_DOCUMENT_MAX_BYTES, "Scene document is empty or exceeds the 256 MiB file limit.");
        std::ifstream input(path, std::ios::binary);
        require(input.is_open(), "Opening scene document failed.");
        std::string payload(static_cast<std::size_t>(bytes), '\0');
        input.read(payload.data(), static_cast<std::streamsize>(payload.size()));
        require(input.gcount() == static_cast<std::streamsize>(payload.size()) && input.peek() == std::char_traits<char>::eof(),
                "Scene document changed or could not be read completely.");
        // Called for every piece that is read: not too deep, and no name twice in one object.
        std::vector<std::unordered_set<std::string>> keys;
        auto callback = [&](int depth, Json::parse_event_t event, Json& parsed) {
            require(depth <= 32, "Scene JSON exceeds its nesting limit.");
            if (event == Json::parse_event_t::object_start) { keys.emplace_back(); }
            else if (event == Json::parse_event_t::object_end) { keys.pop_back(); }
            else if (event == Json::parse_event_t::key)
            {
                require(!keys.empty() && keys.back().insert(parsed.get<std::string>()).second,
                        "Scene JSON contains a duplicate object key.");
            }
            return true;
        };
        Scene candidate;
        {
            Json parsed = Json::parse(payload, callback);
            // The text is not needed any more. Give its memory back before the scene is built.
            std::string().swap(payload);
            candidate = SceneDocumentAccess::Decode(parsed);
        }
        scene = std::move(candidate);
        return true;
    }
    catch (const std::exception& exception) { error = exception.what(); return false; }
}
```

The scene of the caller changes in one line, `scene = std::move(candidate)`. What can fail
is above it.

`callback` keeps a list of names for every object that is still open. It also looks how deep
it is. A scene is nested a handful of levels deep, and what goes beyond 32 is none.

**The transfer.** You buy a way back that cannot fail, because nobody has to go back: the
old scene was never touched. For a level of a game that fills the memory by itself you would
have to clear the old one first. Then a file that is broken leaves you with nothing, and you
should have looked at it before.

</details>

<details>
<summary>Why there are upper limits</summary>

A damaged file can say that a picture has 4 billion pixels in each direction. If you ask for
the memory first and look afterwards, the program is gone. So every count is compared with
its limit before anything of that size is made. The product of width and height is worked
out in 64 bits, because in 32 it could wrap round to a small number. A tree may be 512
levels deep, because `UpdateSubtree` calls itself for every level.

The limits are far above what the scenes of this guide need. The file itself may have 256
MiB. A picture takes twice its size in it, so a scene with more than 128 MiB of pictures
cannot be saved. While a file is read, its JSON values and two scenes are in memory
together, and that is a multiple of it.

</details>

### Checkpoint 6: seven damaged files

Add this below checkpoint 4's lines in `main`:

```cpp
    // Checkpoint 6 only.
    {
        scene::Scene old;
        old.AddNode("Still here");
        std::string error;
        const bool  loaded = scene::LoadSceneDocument("damaged.pfscene", old, error);
        Log::info(std::format("{} The second node is \"{}\".", loaded ? "Loaded." : error, old.GetNode(1).name).c_str());
    }
```

Run it once. There is no `damaged.pfscene` yet, and the program says so and goes on. Now
copy `small.pfscene`, and call the copy that. Damage one thing in it, run, and take a fresh
copy for the next one. **Predict** each time what the program says:

| | In `damaged.pfscene` |
| --- | --- |
| 1 | The lamp's `"visible": true` becomes `"visible": 1` |
| 2 | One of the three numbers in the stand's `scale` becomes `0.0` |
| 3 | The lamp's `light` becomes `0` |
| 4 | The stand has the lamp among its children twice |
| 5 | Below the lamp's `name` stands a second line with another `name` |
| 6 | The root has no children, the stand's `parent` is 2, and the lamp's `children` are `[1]` |
| 7 | A comma is missing |

<details>
<summary>What it says</summary>

1. `Scene flag must be a boolean.`
2. `Node edit needs finite TRS values, nonzero scale, and a unit quaternion.` That is
   section 3's check. It has found a second job.
3. `Scene node refers to a missing component.` There is no light in this scene.
4. `Scene parent/child links disagree or contain duplicate children.`
5. `Scene JSON contains a duplicate object key.`
6. `Scene hierarchy has a cycle or disconnected nodes.` Your third rule is fulfilled here,
   and the fourth is not.
7. A message of the library. It begins with `[json.exception.parse_error.101] parse error at
   line`. It names the line in which it noticed, so mostly the one after the gap.

And every time `The second node is "Still here".`

</details>

Take both pieces out of `main`.

### The other direction

Loading leaves the old scene alone if something goes wrong. Saving has the same duty towards
the old *file*. Your `SaveSceneDocument` for now opens the file and writes into it. **Work
it out:** in the middle of that somebody switches the computer off. What is in the file
then? And where is the scene that was in it before?

<details>
<summary>Check your answer</summary>

The first half of the new scene, which no program can read. The old one is gone since the
moment in which the file was opened, because opening a file to write empties it. You have
lost both.

</details>

You have typed the way out before, for another file: `savePipelineCacheFile` in
`ExecutableFiles.cpp` (Chapter 6, section 6). Open it, and **work it out** from there:

1. Which two steps does it take?
2. Why must the new file lie in the *same* folder?
3. A pipeline cache may be lost. The driver compiles again, and that is all. What would you
   do more carefully for a scene?

<details>
<summary>Check your answers</summary>

1. It writes a whole new file beside the old one. Then `MoveFileExW` gives it the old one's
   name. That moves no data. It only changes which file the name leads to, so there is no
   moment with half a file. Everything that can fail, the space on the disk and the writing,
   comes before. If it fails, the old file still has its name.
2. Only on the same drive is it a change of names. To another drive the system would have to
   copy, and you are where you were.
3. When a write is done, the bytes may still be on their way to the disk. If the power fails
   then, the cache's checksum finds it at the next start. For a scene that is too late, so
   wait until they are there. And a file with the new name may exist already, left behind by
   a crash. The cache writes over it. Here take a name that nobody has.

</details>

This is work for the operating system, and nothing to guess. It goes to the end of the
unnamed namespace, below `finite`:

<details>
<summary><code>replaceFile</code>: type it, or copy it</summary>

```cpp
void replaceFile(const std::filesystem::path& path, const std::string& payload)
{
    static std::atomic<uint64_t> sequence{ 0 };
    std::filesystem::path temporary;
#ifdef _WIN32
    HANDLE file = INVALID_HANDLE_VALUE;
#else
    int file = -1;
#endif
    // CREATE_NEW fails if the file is there. Then try the next name.
    for (int attempt = 0; attempt < 16; ++attempt)
    {
        temporary = path;
        const auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
        temporary += ".tmp." + std::to_string(tick) + "." + std::to_string(sequence.fetch_add(1));
#ifdef _WIN32
        file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file != INVALID_HANDLE_VALUE) { break; }
        const DWORD code = GetLastError();
        if (code != ERROR_FILE_EXISTS && code != ERROR_ALREADY_EXISTS)
        {
            throw std::system_error(static_cast<int>(code), std::system_category(), "Creating scene temporary file");
        }
#else
        file = ::open(temporary.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
        if (file >= 0) { break; }
        if (errno != EEXIST) { throw std::system_error(errno, std::generic_category(), "Creating scene temporary file"); }
#endif
    }
#ifdef _WIN32
    require(file != INVALID_HANDLE_VALUE, "Could not allocate a unique scene temporary file.");
#else
    require(file >= 0, "Could not allocate a unique scene temporary file.");
#endif
    try
    {
        std::size_t written = 0;
        while (written < payload.size())
        {
#ifdef _WIN32
            DWORD count = 0;
            const DWORD chunk = static_cast<DWORD>(std::min<std::size_t>(payload.size() - written, 1024 * 1024));
            if (!WriteFile(file, payload.data() + written, chunk, &count, nullptr) || count == 0)
            {
                throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "Writing scene temporary file");
            }
#else
            const auto count = ::write(file, payload.data() + written, payload.size() - written);
            if (count < 0 && errno == EINTR) { continue; }
            if (count <= 0) { throw std::system_error(errno, std::generic_category(), "Writing scene temporary file"); }
#endif
            written += static_cast<std::size_t>(count);
        }
#ifdef _WIN32
        if (!FlushFileBuffers(file))
        {
            throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "Flushing scene temporary file");
        }
        const BOOL closed = CloseHandle(file);
        file = INVALID_HANDLE_VALUE;
        if (!closed) { throw std::runtime_error("Closing scene temporary file failed."); }
        if (!MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        {
            throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "Replacing scene file");
        }
#else
        if (::fsync(file) != 0) { throw std::system_error(errno, std::generic_category(), "Flushing scene temporary file"); }
        const int closed = ::close(file);
        file = -1;
        if (closed != 0) { throw std::runtime_error("Closing scene temporary file failed."); }
        std::filesystem::rename(temporary, path);
#endif
    }
    catch (...)
    {
#ifdef _WIN32
        if (file != INVALID_HANDLE_VALUE) { CloseHandle(file); }
#else
        if (file >= 0) { ::close(file); }
#endif
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        throw;
    }
}
```

What it does, step by step:

- It makes up a name that nobody has, and opens the file with `CREATE_NEW`. That fails if
  the file is there, and does not write into somebody else's.
- `WriteFile` may write less than you ask for. So it is a loop.
- `FlushFileBuffers` waits until the bytes are on the disk and not only on their way. Then
  the file is closed.
- `MoveFileExW` gives it its name.
- Whatever goes wrong, the new file is deleted, and the exception goes on.

(The other half of each `#ifdef` does the same on Linux. A power failure in exactly the
wrong moment can still do harm. That depends on the disk and its driver, and nobody can
promise it here.)

</details>

**Write `SaveSceneDocument`**, in place of the one for now: check the path, check the scene,
make the text, and hand it to `replaceFile`. An exception becomes an `error`, as in
`LoadSceneDocument`. In which order, so that a scene that cannot be saved never touches the
disk?

<details>
<summary><code>SaveSceneDocument</code></summary>

```cpp
bool SaveSceneDocument(const std::filesystem::path& path, const Scene& scene, std::string& error)
{
    error.clear();
    try
    {
        require(!path.empty() && path.has_filename(), "Scene document path needs a filename.");
        SceneDocumentAccess::Validate(scene);
        const std::string payload = SceneDocumentAccess::Encode(scene).dump(2) + '\n';
        require(payload.size() <= SCENE_DOCUMENT_MAX_BYTES, "Scene document exceeds the 256 MiB file limit.");
        replaceFile(path, payload);
        return true;
    }
    catch (const std::exception& exception) { error = exception.what(); return false; }
}
```

Why check a scene that is already in your program? Because this file will be read again. A
scene that `LoadSceneDocument` would refuse must not get into it. You would find out when it
is too late.

One day you will meet this with a USD file. One that has a roughness of 1.2 is imported as
it is (section 3), and cannot be saved. The sentence does not say which material it is. Set
it right in the inspector, where section 7 switches the materials on, and it can.

</details>

### Checkpoint 7: stopped in the middle

At the start of `main`, for this check only. **Predict** the three lines:

```cpp
    // Checkpoint 7 only. Needs "PillowFort/Scene/SceneDocument.h".
    {
        scene::Scene           world;
        const scene::NodeIndex lamp = world.AddNode("Lamp");
        std::string            error;
        const auto save = [&](const char* file) { Log::info(scene::SaveSceneDocument(file, world, error) ? "Saved." : error.c_str()); };
        save("small.pfscene");
        save("Nowhere/small.pfscene");
        world.EditLocal(lamp).scale = glm::vec3(0.0f);
        save("small.pfscene");
    }
```

<details>
<summary>What it prints</summary>

`Saved.`, then a line that begins with `Creating scene temporary file` and says that there
is no such folder, then `Node edit needs finite TRS values, nonzero scale, and a unit
quaternion.` And `small.pfscene` still has the lamp of the first line, with its scale of 1.

</details>

Now stop it in the middle. Set a breakpoint on the line with `MoveFileExW`, and start with
F5. **Predict** what lies in the folder at that moment. Look, open both files in the editor,
and then stop the program with Shift+F5. What have you lost?

<details>
<summary>What you see</summary>

Two files: `small.pfscene`, the old one, whole, and `small.pfscene.tmp.` with some numbers,
the new one, also whole. You have lost nothing. The old file is still there, and the new one
only lacks its name. (The program could not clean up behind itself. Delete the file with
`.tmp.` by hand.)

</details>

Take the breakpoint and the lines out again, and delete the files.

---

# Part 3 — In The Viewer (sections 7–8)

## 7. The Viewer Saves And Loads

Saving only reads the scene, so it needs a button and nothing else. A changed material needs more.

**Work it out:** you set the roughness of a material to 0, and the scene has the new number.
Why does the picture not change? And why should you not write it straight into the
material's buffer on the graphics card? `AddMaterial` has left it mapped, so you could.

<details>
<summary>Check your answer</summary>

Its numbers were copied to the graphics card once, in `Setup`, and nobody copies them again.
(Transforms, cameras and lights go there in every frame, so you see their changes at once.)

There is *one* buffer for each material, and up to two frames are on their way. The older
one may be reading it at this moment. The buffers with the camera and the lights exist
twice, once for each frame, for just this reason. This one does not.

</details>

Another scene has the same trouble with all its meshes, pictures and materials at once. You
have solved that before (Chapter 14, section 10): wait until the graphics card has finished
*everything*, take all copies down, and make new ones. It is slow, and it is right. For a
button that is fine.

### The panel

In `UsdViewerDemo.h`, with `<array>`, in the private part of the class:

```cpp
bool ReplaceScene(scene::Scene loaded);
bool RebuildSceneResources();
void DrawDocumentPanel();

std::array<char, 1024> m_documentPath{};
std::string m_documentStatus;
bool m_imported = false;
vulkan_graphics::SceneTargets m_targets{};
scene::NodeIndex m_domeNode = scene::INVALID_NODE;
```

(`m_targets` and `m_domeNode` are there already if you have been in Chapters 22 and 23.
`m_domeNode` is the node whose sky is shown. It waits for Chapter 23. And if you have done
[Chapter 15's third page](MaterialsTheHeightsInAPicture.md), take its `void RebuildSceneResources();`
out, here and in the `.cpp`: the one of this chapter takes its place.)

Three buttons, a field for the name of the file, and a line for what has happened. This goes
into `UsdViewerDemo.cpp`, below `SwitchToFile`, and needs
`"PillowFort/Scene/SceneDocument.h"`, `<cstdio>` and `<string_view>`:

```cpp
void UsdViewerDemo::DrawDocumentPanel()
{
    ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (!ImGui::CollapsingHeader("Scene document")) { return; }
    ImGui::InputText("Document path", m_documentPath.data(), m_documentPath.size());
    ImGui::TextWrapped("Self-contained .pfscene file. Relative paths use the working directory.");
    const std::string_view pathText(m_documentPath.data());
    const std::filesystem::path path(std::u8string(pathText.begin(), pathText.end()));
    if (ImGui::Button("Save scene"))
    {
        std::string error;
        m_documentStatus = scene::SaveSceneDocument(path, m_scene, error)
            ? "Scene saved to " + toUtf8(path) : error;
    }
    if (ImGui::Button("Load scene"))
    {
        scene::Scene loaded;
        std::string error;
        if (!scene::LoadSceneDocument(path, loaded, error)) { m_documentStatus = error; }
        else if (ReplaceScene(std::move(loaded)))
        {
            m_selectedFile = -1;
            m_documentStatus = "Scene loaded.";
        }
        else { m_documentStatus = m_status; }
    }
    if (ImGui::Button("Apply material changes"))
    {
        m_documentStatus = RebuildSceneResources() ? "Material resources updated." : m_status;
        m_editor.materialsChanged = !m_ready;
    }
    if (m_editor.materialsChanged) { ImGui::TextWrapped("Material edits are pending. Apply to update the rendered scene."); }
    if (!m_documentStatus.empty()) { ImGui::TextWrapped("%s", m_documentStatus.c_str()); }
}
```

- What you type is UTF-8. So it becomes a path by way of `std::u8string`, as in Chapter 13,
  section 13, only the other way round.
- `LoadSceneDocument` fills a scene of its own. Only when that has worked, `ReplaceScene` gets it.
- After a load no file of the list is chosen, so `m_selectedFile` is −1.

The constructor gives the field its first text:

```cpp
UsdViewerDemo::UsdViewerDemo(std::string startFile)
    : m_startFile(std::move(startFile))
{
    m_controls.active = scene::ControllerKind::Orbit;
    std::snprintf(m_documentPath.data(), m_documentPath.size(), "%s", "scene.pfscene");
}
```

`DrawPanel` begins with it, right after `beginDemoPanel`, and the name shown in the list of
files must live with a −1:

```cpp
DrawDocumentPanel();
```

```cpp
const char* current = m_selectedFile >= 0 && static_cast<size_t>(m_selectedFile) < m_files.size()
    ? m_files[static_cast<size_t>(m_selectedFile)].c_str() : "(scene document)";
```

### Old and new at the same time

In Chapter 14 `SwitchToFile` threw the old scene away before it called `Setup`. If `Setup`
failed then, your changes were gone, and the new scene could not be drawn. **Work it out:**

1. What do you have to keep, and until when, so that you can go back after a failed `Setup`?
2. Look at `Setup`. When does it import a file? Is that still right, when a scene can come
   out of a document? What is `m_imported` for?
3. What does the renderer always call after `Setup`? And what is `m_targets` for?

<details>
<summary>Check your answers</summary>

1. The old `Scene`, until the new one is on the graphics card. Its copies there are gone
   when `Setup` begins. But they can be made again from the scene. That is the good side of
   keeping everything on the CPU.
2. Whenever there is nothing in the scene but the root. That was a good guess for "nothing
   has been loaded yet", and it is only a guess. From now on the flag `m_imported` says it.
3. `Resize`, because `Setup` does not know how large the window is. `Resize` wants the
   targets, so the viewer has to remember them, in `m_targets`.

</details>

In `Setup`, the flag takes the place of the question for the number of nodes:

```cpp
    if (!m_imported)
    {
        FindFiles();
        if (m_files.empty())
        {
            return InitializationResult::failure(
                std::format("No .usda, .usdc, or .usdz files in {}", toUtf8(scenesDirectory())));
        }
        if (auto result = loadScene(m_paths[static_cast<size_t>(m_selectedFile)], m_scene); !result)
        {
            return result;
        }
        m_imported = true;
    }
```

Four more lines:

- at the end of `Setup`, beside `m_ready = true;`: `m_editor.editMaterials = true;` Now the
  inspector shows the materials.
- at the start of `Resize`: `m_targets = targets;`
- in `Teardown`, after `m_ready = false;`: `m_domeNode = scene::INVALID_NODE;`
- in `FindFiles` the condition gets one more ending, so that a document in `Assets/Scenes`
  is in the list:

```cpp
if (entry.is_regular_file() &&
    (extension == ".usda" || extension == ".usdc" || extension == ".usdz" ||
     extension == ".usd" || extension == ".pfscene"))
{
    found.emplace_back(toUtf8(entry.path().filename()), entry.path());
}
```

And `loadScene`, above the namespace, learns to read a document. A file without a camera
still gets one from the viewer. It is no fault of a document if it has none.

```cpp
static InitializationResult loadScene(const std::filesystem::path& file, pf::scene::Scene& scene)
{
    if (file.extension() == ".pfscene")
    {
        std::string error;
        if (!pf::scene::LoadSceneDocument(file, scene, error)) { return InitializationResult::failure(error); }
    }
    else if (auto result = pf::usd_import::ImportUsdFile(file, scene); !result) { return result; }
    addCameraIfMissing(scene);
    scene.UpdateWorldTransforms();
    return InitializationResult::success();
}
```

<a id="ch45-gpu-activation"></a>

### Attempt CH45-gpu-activation: new copies, and a way back

```cpp
bool RebuildSceneResources();            // new copies of everything in m_scene
bool ReplaceScene(scene::Scene loaded);  // another scene, or the old one again
```

- `RebuildSceneResources` waits for the graphics card (`requireSafeDeviceIdle`), takes
  everything down, and sets it up again, for the window as it is. If something fails, the
  reason is in `m_status` and in the log, `m_ready` is `false`, and it returns `false`.
  `Record` then only clears the picture (Chapter 14, section 10).
- `ReplaceScene` makes sure that the new scene has a camera and its world matrices. Then it
  puts it in place of the old one, and rebuilds. If that fails, the old scene comes back and
  is rebuilt. In `m_status` stands what went wrong, and whether the old scene is back.
- What in the viewer points into the old scene? What about a key that is held down at this moment?
- What happens to the *changed material* if the rebuild for it fails: does it get its old
  value back? Decide, and say why.
- `SwitchToFile` becomes short. It loads, and calls `ReplaceScene`.

**Acceptance:** Checkpoint 8.

**Transfer:** you wait only for the fence of the frame that you are about to record, not for
the whole device. What can go wrong with a material? And what would you need, to change a
material without waiting at all?

<details>
<summary>Hint 1: the same four steps as Chapter 14's</summary>

Wait, `Teardown`, `Setup(m_context)`, `Resize(m_targets)`. Each step only if the one before
it has worked.

</details>

<details>
<summary>Hint 2: what points into the old scene</summary>

`m_editor` has the selected node and more, `m_controlledCamera` the node of the camera. Set
both back. And `m_controls.ReleaseAll()` lets go of every key, or the camera flies on in the
new scene.

</details>

<details>
<summary>Hint 3: keep the first reason</summary>

The second rebuild writes into `m_status`, too. So copy the text before you call it.

</details>

<details>
<summary>Worked solution: <code>RebuildSceneResources</code>, <code>ReplaceScene</code>, and <code>SwitchToFile</code></summary>

```cpp
bool UsdViewerDemo::RebuildSceneResources()
{
    // Both frames in flight read the same material buffers. So wait for everything.
    if (vulkan_graphics::requireSafeDeviceIdle(m_context.vulkan.device, "rebuilding scene resources") != VK_SUCCESS)
    {
        m_status = "Cannot safely rebuild scene resources; the device did not become idle.";
        Log::error(m_status.c_str());
        m_ready = false;
        m_domeNode = scene::INVALID_NODE;
        return false;
    }
    Teardown();
    InitializationResult result = Setup(m_context);
    if (result) { result = Resize(m_targets); }
    if (!result)
    {
        Log::error(result.message());
        m_status = result.message();
        m_ready  = false;   // Record then only clears, as after a failed Setup
    }
    return static_cast<bool>(result);
}

bool UsdViewerDemo::ReplaceScene(scene::Scene loaded)
{
    addCameraIfMissing(loaded);
    loaded.UpdateWorldTransforms();
    scene::Scene previous = std::move(m_scene);
    m_scene = std::move(loaded);
    m_imported = true;
    m_controls.ReleaseAll();
    m_controlledCamera = scene::INVALID_NODE;
    m_editor = {};
    m_status.clear();
    if (RebuildSceneResources()) { return true; }

    const std::string failure = m_status;
    m_scene = std::move(previous);
    // Back to the old scene, and new copies of it. If even that fails, Record only clears.
    const bool recovered = RebuildSceneResources();
    m_status = "Scene load failed: " + failure + (recovered ? " Previous scene restored." : " GPU recovery also failed.");
    return false;
}
```

```cpp
void UsdViewerDemo::SwitchToFile(int index)
{
    scene::Scene loaded;
    if (auto result = loadScene(m_paths[static_cast<size_t>(index)], loaded); !result)
    {
        // All of it to the log; only the first line to the panel, because
        // TinyUSDZ follows it with a stack of its own source locations.
        Log::error(result.message());
        const std::string message = result.message();
        m_status = message.substr(0, message.find('\n'));
        return;
    }

    if (ReplaceScene(std::move(loaded))) { m_selectedFile = index; }
}
```

The changed material keeps your new value. It is in the scene, and the scene is yours. That
the graphics card could not make a copy is no reason to throw away what you have decided.
The panel says what happened, and you can save.

(Would you give the viewer scripts, after Chapter 66? Then those of the old scene have to go here, too, but only
when the new scene is really in: [Chapter 66, under "What to take along"](66-Cleaning-Up.md#what-to-take-along).)

**The transfer.** The fence says that *this* frame's last work is done. The other frame may
still read the material's buffer, and would get the first half of the old numbers and the
second half of the new ones. To change a material without waiting you need a second buffer
and a second descriptor set for the new numbers. Frames that are recorded from now on use
those. And the old ones may only go when the last frame that knows them has finished.

</details>

### Checkpoint 8: tomorrow it is still there

Build, and open `LightTest.usda`.

1. Move a ball. Give the bulb 5000 K. Select `SphereB`, open **Reflected properties**, and
   in it **Polished**, the material. Set **Metallic** to 1. What do you see, and what not?
   Press **Apply material changes**.
2. Press **Save scene**. Then change more: hide the floor, move the camera. Press **Load scene**.
3. Close the program. Start it with `--demo USD --scene ./scene.pfscene`.
4. Leave it running. Write 99 for some `parent` in the file, and press **Load scene**.
5. Change the number of samples in the MSAA window.

**Predict** each before you do it.

<details>
<summary>What you see</summary>

1. The ball and the light change at once. The material does not: `Material edits are
   pending. Apply to update the rendered scene.` After the button *all three* balls have
   changed, because they share it.
2. Everything is as it was when you saved, the camera as well. It is a node.
3. The same picture, without the USD file. (Without a folder in the name the viewer would
   look in `Assets/Scenes`. `./` is the folder that you are in.)
4. A sentence below the buttons, and the scene stays.
5. Everything stays as you have changed it. `Setup` runs again, and imports nothing.

</details>

The file is yours. The USD file that you began with stays as it was: nothing is written back
into it.

---

## 8. Exit Check

Under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses):

- [ ] Type 130 into the exposure of a lamp, in both places. The program runs on.
- [ ] Load, save and apply ten times in a row, with the largest scene that you have.
      Validation stays silent, and nothing leaks at the end.
- [ ] Save `CornellBox.usda` as a document, and copy it into the folder that the viewer
      reads, `Build/Artifacts/Debug/SandboxGame/Assets/Scenes`. After the next start it is
      in the list, and shows the same picture.
- [ ] Without looking: in which line of `WriteSceneProperty` does the scene change? In which
      line of `LoadSceneDocument`? In which line of `replaceFile` does the old file go? What
      have the three in common?

<details>
<summary>Check your answers</summary>

Where the copy goes back into the scene, the last line of each case.
`scene = std::move(candidate);`. The one with `MoveFileExW`.

Each is the last step that counts. Before it you work on something of your own, a copy, a
second scene, a second file, and look whether it is right. So you can stop at any line, and
nobody has to clean up. If you remember one thing from this chapter, take this.

</details>

<details>
<summary>If you add a setting later: where it has to go</summary>

| What is new | What to do |
| --- | --- |
| A member of a node, a camera, a light or a material | One line in its table. Its rule in `validate`. If it belongs in the file: `Encode` *and* `Decode`, and a new version |
| A type that `PropertyValue` does not have | The variant, `PropertyType`, a branch in `propertyType`, a field in `drawReflectedProperties` |
| Another kind of thing, beside those four | All of the above, `PropertyTarget`, `requireIndex`, and a branch in `SceneProperties`, `ValidateSceneProperties`, `ReadSceneProperty` and `WriteSceneProperty`. If you forget the first, the panel is empty. If you forget the second, nobody looks at such things in a file |

An old file lacks the new name, and `.at` refuses it. If you want to read it all the same,
you have to say what the value is when it is missing.

</details>

<details>
<summary>What is not here</summary>

- **Undo.** The door is a good place for it: whoever goes through it could leave a note with
  the old value.
- **Names that last.** In a file a node is a place in a list. In another file, or after a
  change, node 5 is another one. A command that shall mean *this lamp* for ever needs a name
  that never changes.
- **Files of an older version.** A file with another number is refused, and not converted.
- **The island.** Terrain, wind, grass and sea of the later chapters are not in a `Scene`,
  so they are not in the file.

</details>

Three small programs without a window are prepared for this chapter, each with one thing
missing: `ch45-bindings`, `ch45-hierarchy` and `ch45-documents`. [Reference solutions](ReferenceSolutions.md#working-a-prepared-exercise)
says how to start them. The [reference page](SceneDocumentsReference.md#build-the-listings) has the large test of the finished engine.

If you come to Chapters 22 and 23 after this one, they say what you have already.

Next on the graphics route: return to [20 — Compute Fundamentals](20-Compute-Fundamentals.md), or choose another path
in the [series routes](../VulkanTutorial.md#routes).

---

## Sources

- [JSON for Modern C++](https://json.nlohmann.me/api/basic_json/parse/#exception-safety), version 3.11.2 here: `parse`, `at`, and what they throw.
- Microsoft, [`MoveFileExW`](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-movefileexw): the rename that replaces a file.
- The C++ draft, [`std::get_if`](https://eel.is/c++draft/variant.get): asking a variant what is in it.
