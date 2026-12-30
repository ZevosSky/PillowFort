# 15 — Materials and Textures

**Chapter 15's pages:** **1. Part 1 — Textures** · [2. Part 2 — Surfaces](MaterialsShadingAndTangents.md) · [3. Part 3 — Optional: heights out of a picture](MaterialsTheHeightsInAPicture.md).

**Goal:** a USD scene comes with its materials: pictures on its surfaces that stay calm
into the distance, bumps, metal and plastic, and leaves that are cut out of their rectangles.
**Part 1** (sections 1–8, this page) brings the pictures onto the graphics card, still under
Chapter 11's plain light. **Part 2** (sections 9–13, the next page) makes a surface shine.
**Part 3** (sections 14–19) is optional: it makes a normal map where a file has none.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, in section 4 | The constants of a material, and which mesh has it | Blender's colors on `BlenderScene.usdc` |
| [2, end of section 4](#materials-imported-checkpoint) | What a file says about its pictures | The log, and a loud color where a picture is missing |
| 3, in section 5 | One picture on the graphics card | A checkered floor, which glitters in the distance |
| 4, in section 5 | The same picture in every size | No glitter |
| 5, end of section 5 | A sampler that looks along the floor | A floor that is sharp to its edge |
| [6, end of section 8](#materials-textures-checkpoint) | All inputs of a material | Grey bands that are right to the byte |

Checkpoints 7 to 11 are on the next page, and 12 to 17 on the third, which is optional.

**ROADMAP:** step 16.

**Module:** a material goes through three of them, and each keeps to its own side:

- `Source/PillowFort/Scene/` (`pf::scene`): `Material` grows, and `TextureImage` holds the
  pixels of a picture. No Vulkan in it.
- `Source/PillowFort/UsdImport/UsdImport.cpp` (`pf::usd_import`) reads materials and
  decodes pictures. It is still the only file that includes TinyUSDZ.
- `Source/PillowFort/VulkanGraphics/` (`pf::vulkan_graphics`): `GpuTexture`, and a
  descriptor set for each material in `SceneRenderer`.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter)
lists what is taught here: mip levels and how fast a coordinate changes from pixel to pixel
(section 5); on the next page radiance, irradiance, Lambert's 1/π, Schlick's Fresnel and
three BRDFs (section 9), and the tangent frame (section 10).

**Prerequisites:** Chapter 14, built and running, with its `UsdImport.cpp` and its viewer.
From earlier chapters:

- Chapter 2, sections
  [5](02-Instance-And-Device.md#5-choosing-a-physical-device) and
  [6](02-Instance-And-Device.md#6-creating-the-logical-device): how a device feature is asked for
  and enabled. Section 5 needs one more, and so does section 11.
- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer):
  the three questions behind every barrier, and `transitionImage`.
- Chapter 8: [section 3](08-Resources-And-Descriptors.md#3-images-and-the-offscreen-hdr-target)
  (images, samplers, `uploadToImage`),
  [section 4](08-Resources-And-Descriptors.md#4-getting-the-offscreen-image-to-the-screen)
  (`_SRGB` for color, `UNORM` for data),
  [section 6](08-Resources-And-Descriptors.md#6-descriptor-sets) (layout, pool and set), and
  [section 8](08-Resources-And-Descriptors.md#8-one-layout-two-languages) (one struct for C++
  and GLSL).
- [Chapter 10, section 7](10-Cameras-And-Depth.md#7-the-per-frame-buffer): the sets for each
  frame, which you wrote yourself.
- Chapter 11: `SceneRenderer`, `ShadingMode`, the mesh shaders and `DrawData`.
- Chapter 12: `DEFAULT_MATERIAL`, and `Submesh::materialIndex`, which points into the
  scene's list of materials.

Sections 5, 8, 9 and 10 add files, so rerun `GenerateProjects.bat` there.

---

## What you are actually writing

![A material's route through the engine: the USD file's Material, UsdPreviewSurface and UsdUVTexture are imported into scene::Material and scene::TextureImage, which UsdViewerDemo::Setup uploads through SceneRenderer's AddTexture and AddMaterial as a GpuTexture and a MaterialParameters uniform buffer with set 1. RecordDraws binds set 1 when the material changes, and Mesh.frag.glsl samples it.](images/material-route.svg)

> **Jump:** until now a draw carried its color with it, in a push constant. From here on a
> surface is something that is *bound*: a descriptor set, which stays in place from one draw
> to the next until another material takes over. So a material is made once and then named
> by its number, like a mesh. And the order of the draws begins to matter, because every
> change of material costs something. Chapter 19 sorts by it.

---

<a id="materials-textures"></a>

# Part 1 — Textures (sections 1–8)

## 1. The material model: UsdPreviewSurface

USD can describe any network of shaders, and nobody could read them all. So it comes with one
standard surface that every program understands, `UsdPreviewSurface`. Blender turns its own
material into one when it exports. These are its inputs, as far as this chapter uses them:

| Input | When the file says nothing | What it is |
| --- | --- | --- |
| `diffuseColor` | (0.18, 0.18, 0.18) | The color of the surface; your `Material::baseColor` |
| `emissiveColor` | (0, 0, 0) | Light that it gives off by itself. It may be larger than 1 |
| `metallic` | 0 | Metal (1) or not (0) |
| `roughness` | 0.5 | From a mirror (0) to chalk (1) |
| `normal` | (0, 0, 1) | A picture of small bumps (sections 10 and 11) |
| `occlusion` | 1 | How much of the light from all around reaches a point |
| `opacity`, `opacityThreshold` | 1, 0 | With a threshold above 0, whatever is less opaque is cut away (section 11) |
| `ior` | 1.5 | How strongly a surface that is no metal reflects when you look straight at it |

`metallic`, `roughness`, `occlusion` and `ior` wait for Part 2. Part 1 only carries them along.

<details>
<summary>The inputs that this chapter leaves out</summary>

| Input | What happens to it |
| --- | --- |
| `clearcoat`, `clearcoatRoughness` | A second, glossy layer on top. A strength above 0 gives a warning. |
| `displacement` | Moves the points of the mesh. Anything but 0 gives a warning. |
| `useSpecularWorkflow`, `specularColor` | Another way to describe metals. Switched on, it gives a warning. |
| `opacityMode` | Not read. Glass is section 12's subject. |
| `normal` as a constant | Not read; only a picture counts. |

A picture's coordinates can also be moved and turned (`UsdTransform2d`). Nobody reads that
here, and there is no warning either: such a file simply looks different.

</details>

---

## 2. How USD wires a texture to a material

This is one material from `Assets/Scenes/MaterialTest.usda`, the test scene of this chapter:

```usda
def Material "Checker"
{
    token outputs:surface.connect = </MaterialTest/Materials/Checker/Surface.outputs:surface>

    def Shader "Surface"
    {
        uniform token info:id = "UsdPreviewSurface"
        color3f inputs:diffuseColor.connect = </MaterialTest/Materials/Checker/Albedo.outputs:rgb>
        float inputs:roughness = 0.9
        token outputs:surface
    }

    def Shader "Albedo"
    {
        uniform token info:id = "UsdUVTexture"
        asset inputs:file = @Textures/Checker.png@
        token inputs:sourceColorSpace = "sRGB"
        token inputs:wrapS = "repeat"
        token inputs:wrapT = "repeat"
        float2 inputs:st.connect = </MaterialTest/Materials/Checker/TexCoord.outputs:result>
        float3 outputs:rgb
    }

    def Shader "TexCoord"
    {
        uniform token info:id = "UsdPrimvarReader_float2"
        string inputs:varname = "st"
        float2 outputs:result
    }
}
```

**Work it out**, from the bottom up:

1. What are the three shaders for, one sentence each?
2. Where does the surface get its color, and where its roughness?
3. An input can hold a value *and* be connected to another shader. Which of the two should
   count?

<details>
<summary>Check your answers</summary>

1. `TexCoord` fetches the mesh's texture coordinates, `st`. `Albedo` looks up a picture at
   that place. `Surface` is the surface itself. The `Material` only points at it.
2. The color comes from the picture, through the output `rgb` of `Albedo`. The roughness is
   a number, 0.9.
3. The connection. It *replaces* the value. (glTF multiplies the two. USD does not.)

</details>

A `UsdUVTexture`, the middle one, can say more than "look up this file":

- **`wrapS`, `wrapT`**: what lies outside of 0 to 1. The picture again (`repeat`), its mirror
  image (`mirror`), its last row (`clamp`), or nothing (`black`). If the file does not say,
  it is **black**. A floor that has its picture only once and is black beyond comes from such
  a file.
- **`scale`, `bias`**: the value is `texel * scale + bias`, for each channel. That is how a
  picture, which holds only 0 to 1, can stand for a direction from −1 to 1.
- **`sourceColorSpace`**: `sRGB`, `raw` or `auto`. Is it a color or a number? Section 4.
- **`fallback`**: the value to take when the picture cannot be read.
- **Its outputs**: `rgb`, or one of `r`, `g`, `b` and `a`. Often one picture holds three
  different things in its three colors, and three inputs each read their own.

---

## 3. Materials as plain data

The scene's own `Material` is a copy of that table: numbers, and for each input that may have
a picture, everything that a `UsdUVTexture` says about it. The pictures themselves are in a
list of the scene, and a material names them by number. So the inspector, the importer and
the graphics card all read the same struct, and none of them knows the others.

`Source/PillowFort/Scene/Material.h`, whole:

```cpp
// Source/PillowFort/Scene/Material.h - Chapter 11's struct, grown. Includes <glm/glm.hpp>,
// <cstdint>, <string>, and <vector>.
#pragma once

#include <glm/glm.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace pf::scene {

// Index 0 is always there: a scene's constructor makes it (Chapter 12), and a
// mesh nobody assigned a material to uses it.
inline constexpr uint32_t DEFAULT_MATERIAL = 0;
inline constexpr uint32_t NO_TEXTURE       = UINT32_MAX;   // a TextureInput with no image (Chapter 15)

// UsdUVTexture's wrapS / wrapT. The order is used: SceneRenderer indexes its samplers with it.
enum class TextureWrap : uint32_t { Repeat = 0, Mirror = 1, Clamp = 2, Black = 3 };

// A decoded image, ready to upload: 8-bit RGBA, rows top to bottom, tightly packed.
struct TextureImage
{
    std::string          name;            // the asset path it came from - for log messages
    uint32_t             width  = 0;
    uint32_t             height = 0;
    bool                 srgb   = false;  // sRGB-encoded color: uploaded _SRGB, decoded when sampled
    std::vector<uint8_t> pixels;          // width * height * 4 bytes
};

// One material input driven by a UsdUVTexture.
struct TextureInput
{
    uint32_t    image   = NO_TEXTURE;           // index into the Scene's textures
    TextureWrap wrapS   = TextureWrap::Repeat;
    TextureWrap wrapT   = TextureWrap::Repeat;
    glm::vec4   scale   { 1.0f };               // value = texel * scale + bias
    glm::vec4   bias    { 0.0f };
    glm::vec4   channel { 1.0f, 0.0f, 0.0f, 0.0f };   // scalar inputs: the connected output as a mask
};

// UsdPreviewSurface, metallic workflow. A connected input's texture REPLACES its constant.
struct Material
{
    std::string name;
    glm::vec4   baseColor{ 0.8f, 0.8f, 0.8f, 1.0f };   // diffuseColor; LINEAR rgb (Chapter 11)
    glm::vec3   emissiveColor{ 0.0f };                  // linear rgb; may exceed 1
    float       metallic         = 0.0f;
    float       roughness        = 0.5f;
    float       occlusion        = 1.0f;
    float       opacity          = 1.0f;
    float       opacityThreshold = 0.0f;                // > 0: a cutout
    float       ior              = 1.5f;

    TextureInput baseColorTexture;
    TextureInput emissiveTexture;
    TextureInput normalTexture;                         // no constant: untextured means flat
    TextureInput metallicTexture;
    TextureInput roughnessTexture;
    TextureInput occlusionTexture;
    TextureInput opacityTexture;
};

} // namespace pf::scene
```

The defaults of `TextureInput` mean "no picture": an image that does not exist, and a scale and
bias that change nothing. The default color is still Chapter 11's light grey, so that scenes
made in code look as before. The importer writes USD's 0.18 when a file says nothing.

`Scene` keeps the pictures as it keeps meshes and materials. **Write it**, after Chapter 12's
`AddMaterial`, `MaterialCount` and `GetMaterial`:

```cpp
// Source/PillowFort/Scene/Scene.h - added to Scene's public section, after the materials
// (Chapter 15).
uint32_t            AddTexture(TextureImage image);   // returns its index
std::size_t         TextureCount() const { return m_textures.size(); }
const TextureImage& GetTexture(uint32_t texture) const;
```

<details>
<summary>The member and the two functions</summary>

```cpp
// Scene.h, private, after m_materials (Chapter 15).
std::vector<TextureImage> m_textures;   // decoded, CPU-side; the renderer keeps the GPU copies
```

```cpp
// Scene.cpp, inside namespace pf::scene (Chapter 15).
uint32_t Scene::AddTexture(TextureImage image)
{
    m_textures.push_back(std::move(image));   // a few megabytes of pixels: moved, not copied
    return static_cast<uint32_t>(m_textures.size() - 1);
}

const TextureImage& Scene::GetTexture(uint32_t texture) const { return m_textures.at(texture); }
```

</details>

**Work it out:** `TextureImage` holds decoded pixels, several megabytes of them. Why not just
the path of the file, and let the renderer read it?

<details>
<summary>Check your answer</summary>

Somebody has to decode the file, and the decoder is inside TinyUSDZ, which only
`UsdImport.cpp` may include (Chapter 13, section 5). With a path the renderer would need a
library of its own for that. And in a `.usdz` the pictures are no files at all. They are
packed into the archive.

</details>

---

## 4. Reading a shader network in the importer

Everything in this section goes into `UsdImport.cpp`, at file scope, above `addMesh`.

### First the colors

A file may give one material to two hundred meshes. You want it once. So the context of an
import (Chapter 14, section 2) remembers what it has read. After `skipped`:

```cpp
    std::map<std::string, uint32_t>                  materials = {};   // material prim path -> scene material
    std::map<std::pair<std::string, bool>, uint32_t> textures  = {};   // (asset path, srgb) -> scene texture
```

`ImportUsdFile` names both when it builds the context, `.materials = {},` and
`.textures = {},`. The second one is for pictures and waits a little.

A connection is the path of a *property*: `</Mat/Albedo.outputs:rgb>` means the property
`outputs:rgb` of the prim `/Mat/Albedo`. This function finds the shader at its other end, if
it is of the kind that you ask for:

```cpp
// File scope, above the namespace block. The shader node a connection points at -
// "/Mat/Albedo.outputs:rgb" names the prim "/Mat/Albedo" - if that node is a T, else nullptr.
template <typename T>
static const T* connectedNode(const ImportContext& context, const tinyusdz::Path& connection)
{
    const auto prim = context.stage.GetPrimAtPath(tinyusdz::Path(connection.prim_part(), ""));
    if (!prim) { return nullptr; }
    const tinyusdz::Shader* shader = prim.value()->as<tinyusdz::Shader>();
    return shader != nullptr ? shader->value.as<T>() : nullptr;
}
```

It returns `nullptr` for everything that you did not expect. A file that somebody else wrote
is full of that.

And this one answers which material a mesh has. The answer may stand on the mesh, on one of
its subsets, or on a prim above it. TinyUSDZ's Tydra goes that way for you. (It stops one
short of the topmost prim. A material that is bound only there is not found.)

```cpp
// File scope, above the namespace block. Sets each submesh's material from the binding on
// its GeomSubset, else from the binding on the mesh (or the nearest bound ancestor).
static void resolveMaterials(ImportContext& context, const tinyusdz::Prim& meshPrim,
                             const std::vector<const tinyusdz::GeomSubset*>& sources,
                             std::vector<pf::scene::Submesh>& submeshes)
{
    // Returns DEFAULT_MATERIAL when nothing is bound.
    auto boundMaterial = [&](const tinyusdz::Path& primPath) {
        tinyusdz::Path materialPath;
        const tinyusdz::Material* material = nullptr;
        std::string error;
        if (!tinyusdz::tydra::GetBoundMaterial(context.stage, primPath, "", &materialPath, &material, &error) ||
            material == nullptr)
        {
            return pf::scene::DEFAULT_MATERIAL;
        }
        const auto prim = context.stage.GetPrimAtPath(materialPath);
        return prim ? importMaterial(context, *prim.value()) : pf::scene::DEFAULT_MATERIAL;
    };

    const uint32_t meshMaterial = boundMaterial(meshPrim.absolute_path());
    for (size_t i = 0; i < submeshes.size(); ++i)
    {
        const tinyusdz::GeomSubset* subset = sources[i];
        submeshes[i].materialIndex = meshMaterial;
        if (subset != nullptr)
        {
            // A subset's own binding wins for its faces; an unbound subset keeps the mesh's.
            const tinyusdz::Path subsetPath = meshPrim.absolute_path().AppendElement(subset->name);
            const uint32_t subsetMaterial = boundMaterial(subsetPath);
            if (subsetMaterial != pf::scene::DEFAULT_MATERIAL) { submeshes[i].materialIndex = subsetMaterial; }
        }
    }
}
```

It needs `#include <tydra/shader-network.hh>`, beside the library's other headers and inside
the pair of `#pragma`s.

`sources` is Chapter 14's list of subsets, in the order of the submeshes. `importMesh` calls
it after the loop that makes them, and `importShape`, whose shapes have no subsets, before
`addMesh`:

```cpp
// In importMesh, after the loop that pushes one Submesh per source, before the log line that
// lists them (Chapter 15). Every submesh exists by then, each with its source at the same index.
resolveMaterials(context, prim, sources, data.submeshes);
```

```cpp
// In importShape, before its addMesh call (Chapter 15). `shape` is its MeshData parameter.
resolveMaterials(context, prim, { nullptr }, shape.submeshes);
```

(The empty string in `GetBoundMaterial` asks for the material that is meant for everything. A
file can also bind one for previews and another for the final picture.)

<a id="ch15-colors"></a>

### Attempt CH15-colors: the file's colors

One function is missing: `importMaterial`. It goes between the two.

```cpp
static uint32_t importMaterial(ImportContext& context, const tinyusdz::Prim& materialPrim);
```

- It returns the number of the material in the scene. The second time it is asked for the
  same prim, it returns the same number and reads nothing.
- `materialPrim.as<tinyusdz::Material>()` is the material, and its `surface` is connected to
  the surface shader. `get_connections()` returns the paths.
- A surface that is no `UsdPreviewSurface` gives a warning and the default material. That
  answer is worth remembering, too.
- For now it takes over the name and the color. `surface->diffuseColor` is read as Chapter
  14 read a radius, as a `tinyusdz::value::color3f`.

**Acceptance:** Checkpoint 1.

**Transfer:** the crate in `BlenderScene.usdc` has two materials, for two of its parts.
Which part gets which? Its subsets are in Chapter 13's tree, and Chapter 14's Appendix B says
where they lie on the crate. Say it before you look at the picture.

<details>
<summary>Hint 1: remember first, read later</summary>

The key is the prim's path. Look into `context.materials` before anything else, and put the
answer in at every place where you return one.

</details>

<details>
<summary>Hint 2: from the material to the surface</summary>

`connectedNode<tinyusdz::UsdPreviewSurface>(context, ...)`, with the first of the connections.
There may be none at all.

</details>

<details>
<summary>Hint 3: a value that the file leaves out</summary>

Give the color USD's own default, 0.18, before you ask for the file's value. `get_default`
leaves it alone if there is none.

</details>

<details>
<summary>Worked solution: constants only</summary>

```cpp
// File scope, above the namespace block. One UsdPreviewSurface material, read once per prim.
// Returns its index in the scene's materials.
static uint32_t importMaterial(ImportContext& context, const tinyusdz::Prim& materialPrim)
{
    const std::string path = materialPrim.absolute_path().full_path_name();
    if (auto found = context.materials.find(path); found != context.materials.end()) { return found->second; }

    const tinyusdz::Material* usdMaterial = materialPrim.as<tinyusdz::Material>();
    const tinyusdz::UsdPreviewSurface* surface = nullptr;
    if (usdMaterial != nullptr && !usdMaterial->surface.get_connections().empty())
    {
        surface = connectedNode<tinyusdz::UsdPreviewSurface>(context, usdMaterial->surface.get_connections()[0]);
    }
    if (surface == nullptr)
    {
        Log::warning(std::format("Material {} has no UsdPreviewSurface; using the default material.", path).c_str());
        context.materials.emplace(path, pf::scene::DEFAULT_MATERIAL);
        return pf::scene::DEFAULT_MATERIAL;
    }

    pf::scene::Material material{ .name = materialPrim.element_name() };

    tinyusdz::value::color3f diffuseColor{ 0.18f, 0.18f, 0.18f };
    surface->diffuseColor.get_value().get_default(&diffuseColor);
    material.baseColor = glm::vec4(diffuseColor.r, diffuseColor.g, diffuseColor.b, 1.0f);

    const uint32_t index = context.scene.AddMaterial(material);
    context.materials.emplace(path, index);
    return index;
}
```

It needs `#include <utility>`.

**The transfer.** The crate has two subsets, and so two materials: `Blue` for its top and
bottom, `Red` for its sides. The ground is `Grey`, the ball `Yellow`, the cone `Green`.

</details>

### Checkpoint 1: Blender's colors

Build, and open `BlenderScene.usdc`. The crate is red with a blue top, the ball is yellow and
the cone green. Nothing on the graphics card has changed: the viewer hands every material to
`AddMaterial` since Chapter 14, and Chapter 11's shader draws its color.

### Then the pictures

Open `MaterialTest.usda` next. The floor and the leaf are dark grey. That is section 1's
0.18: the file gives no color for them, only a picture, and nobody follows that yet. Four
steps lead to a picture, and each can fail with a file that you did not write.

**First, the wrap modes.** `useMetadata` means "what the picture file says". PNG and JPEG say
nothing about it, so it is black:

```cpp
// File scope, above the namespace block. UsdUVTexture's wrap tokens. "useMetadata" means
// "whatever the image says, else black"; stb_image reports no wrap metadata, so it is black.
static pf::scene::TextureWrap toTextureWrap(tinyusdz::UsdUVTexture::Wrap wrap)
{
    using Wrap = tinyusdz::UsdUVTexture::Wrap;
    switch (wrap)
    {
    case Wrap::Repeat:      return pf::scene::TextureWrap::Repeat;
    case Wrap::Mirror:      return pf::scene::TextureWrap::Mirror;
    case Wrap::Clamp:       return pf::scene::TextureWrap::Clamp;
    case Wrap::Black:
    case Wrap::UseMetadata: return pf::scene::TextureWrap::Black;
    }
    return pf::scene::TextureWrap::Black;
}
```

**Second, the bytes of the file**, from beside the USD file:

```cpp
// File scope, above the namespace block. An asset's bytes, read from beside the USD file.
// Empty when there is no such file - including a texture packed inside a .usdz, whose
// archive nothing here opens (section 4).
static std::vector<uint8_t> readAssetBytes(const ImportContext& context, const std::string& assetPath)
{
    // USD stores asset paths as UTF-8, but on Windows a path made from a std::string reads
    // it in the ANSI code page and misses any non-ASCII file name, so build it from char8_t
    // (Chapter 13 section 13's toUtf8, the other way round).
    const std::u8string utf8(assetPath.begin(), assetPath.end());
    std::ifstream file(context.directory / utf8, std::ios::binary);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}
```

A picture inside a `.usdz` is not found this way, and gets a warning. If you want such files
one day, this is the function that would open the archive.

**Third, is it a color or a number?** Chapter 8, section 4 made this decision for the scene's
own images. An `_SRGB` image is turned into linear values when a shader reads it. A `UNORM`
image is read as it is. `sRGB` and `raw` in the file settle it. `auto` does not.

**Work it out:** a normal map stores a direction as a color. A place without any bump is
(0, 0, 1). With `value * 0.5 + 0.5` that is the byte triple (128, 128, 255). The shader turns
it back with `texel * 2 − 1`. What comes out if somebody reads the picture as `_SRGB`? (sRGB
128 is linear 0.216.) What does that mean for `auto`?

<details>
<summary>Check your answer</summary>

0.216 · 2 − 1 is −0.57, for x and for y. A flat surface would lean over by about 39°, and
nothing would tell you.

So a wrong guess about a number does more harm than a wrong guess about a color. When a file
says `auto`, treat it as sRGB only for an input that is a color, and only for a picture that
looks like one: 8 bits, and three or four channels. (USD's full rule also looks at what the
picture file says about itself. This importer does not.)

</details>

**Fourth, decode it.** TinyUSDZ does that, with the `stb_image` inside it (Chapter 13, section
3). It always returns four channels: a grey picture comes back as (g, g, g, 255). It returns 8
or 16 bits for each, as the file has them. Ask `GetImageInfoFromMemory` how many channels the
*file* had, because after decoding you cannot tell any more:

```cpp
// File scope, above the namespace block. Decodes one texture into the scene, once per
// (asset, color space). colorInput: the material input is a color (section 4's `auto` rule).
static uint32_t importTextureImage(ImportContext& context, const std::string& assetPath, bool colorInput,
                                   tinyusdz::UsdUVTexture::SourceColorSpace space)
{
    using Space = tinyusdz::UsdUVTexture::SourceColorSpace;
    const std::vector<uint8_t> bytes = readAssetBytes(context, assetPath);
    if (bytes.empty())
    {
        Log::warning(std::format("Texture {} not found.", assetPath).c_str());
        return pf::scene::NO_TEXTURE;
    }

    // "auto" needs the file's own channel count, which decoding (forced to RGBA) loses.
    auto info    = tinyusdz::image::GetImageInfoFromMemory(bytes.data(), bytes.size(), assetPath);
    auto decoded = tinyusdz::image::LoadImageFromMemory(bytes.data(), bytes.size(), assetPath);
    if (!info || !decoded)
    {
        Log::warning(std::format("Texture {} could not be decoded: {}", assetPath,
                                 decoded ? info.error() : decoded.error()).c_str());
        return pf::scene::NO_TEXTURE;
    }
    const tinyusdz::Image& image = decoded.value().image;
    if (image.format != tinyusdz::Image::PixelFormat::UInt || (image.bpp != 8 && image.bpp != 16))
    {
        Log::warning(std::format("Texture {} is not an 8- or 16-bit image; skipped.", assetPath).c_str());
        return pf::scene::NO_TEXTURE;
    }

    const bool srgb = space == Space::SRGB ||
                      (space == Space::Auto && colorInput && image.bpp == 8 &&
                       (info.value().channels == 3 || info.value().channels == 4));

    const auto key = std::make_pair(assetPath, srgb);
    if (auto found = context.textures.find(key); found != context.textures.end()) { return found->second; }

    pf::scene::TextureImage texture{
        .name   = assetPath,
        .width  = static_cast<uint32_t>(image.width),
        .height = static_cast<uint32_t>(image.height),
        .srgb   = srgb,
    };
    const size_t texels = size_t(image.width) * size_t(image.height) * 4;
    texture.pixels.resize(texels);
    if (image.bpp == 8)
    {
        std::copy(image.data.begin(), image.data.begin() + texels, texture.pixels.begin());
    }
    else
    {
        // 16 bits per channel, native byte order: keep the top 8, rounded.
        Log::warning(std::format("Texture {} is 16-bit; reduced to 8 bits per channel.", assetPath).c_str());
        const uint16_t* wide = reinterpret_cast<const uint16_t*>(image.data.data());
        for (size_t i = 0; i < texels; ++i)
        {
            texture.pixels[i] = static_cast<uint8_t>((wide[i] + 128u) / 257u);
        }
    }
    const uint32_t index = context.scene.AddTexture(std::move(texture));
    context.textures.emplace(key, index);
    return index;
}
```

One picture may be read in both ways, as a color by one input and as a number by another.
That is why the key in `context.textures` has two parts. A picture with 16 bits loses half of
them here, with a line in the log. Pictures with floating-point values wait until Chapter 16.

The includes are `<image-loader.hh>`, beside `shader-network.hh`, and `<fstream>`,
`<iterator>` and `<optional>`.

<a id="ch15-texture-input"></a>

### Attempt CH15-texture-input: one input, with everything the file says about it

Now one function for all inputs, whether they are a color, a number or a normal:

```cpp
template <typename T>
static std::optional<glm::vec4> importTextureInput(ImportContext& context,
    const tinyusdz::TypedAttributeWithFallback<T>& input, bool colorInput, pf::scene::TextureInput& texture);
```

- If the input is connected to a `UsdUVTexture` whose picture can be read, it fills `texture`
  and returns nothing.
- If the picture *cannot* be read, `texture` stays as it was. The function returns the value
  to use in its place. That is the node's `fallback`, and scale and bias count for it as
  they would for a texel. For an input that is a number, all four parts of the answer are
  the channel that it is connected to.
- If the input is not connected, or to something else, it returns nothing and changes
  nothing. In the second case it warns. The material's own number then stays.
- `channel` is a mask: `outputs:g` is (0, 1, 0, 0). `connection.prop_part()` is the name of
  the output. Colors do not look at the mask.
- Ask `input.has_connections()`. The library also has `is_connection()`, but that one says no
  as soon as the input has a number of its own beside the connection.
- Where the texture coordinates come from, nobody asks. Chapter 14 has put `st` into every
  vertex, and a file that wants another set gets that one.

**Acceptance:** Checkpoint 2. And on paper: a missing picture with a fallback of 0.2 in green, a
scale of 3 and a bias of 0.02 gives the input that is connected to `outputs:g` the value 0.62.

**Transfer:** the same input, connected to `outputs:r`, with a fallback of (0.5, 0.2, 0, 1) and
the same scale and bias. What does it get, and what is in `texture`?

<details>
<summary>Hint 1: fill a copy first</summary>

Collect everything in a local `TextureInput`. Whether the picture can be read is known only
at the end. Copy it into `texture` then, or not at all.

</details>

<details>
<summary>Hint 2: what the node says</summary>

`node->wrapS` and `node->wrapT` start at `UseMetadata`, and are read like a radius.
`node->scale`, `bias` and `fallback` always have a value: `get_value()`. The file is a
`tinyusdz::value::AssetPath` inside `node->file`, and it may be missing.

</details>

<details>
<summary>Hint 3: the fallback is a value, not a texel</summary>

Nobody decodes it, whatever `sourceColorSpace` says; that describes the file. Multiply, add,
and for a number take the dot product with `channel`.

</details>

<details>
<summary>Worked solution: <code>importTextureInput</code></summary>

```cpp
// File scope, above the namespace block. Commits `texture` only when a connected UsdUVTexture
// has a usable image. Returns a replacement constant only when that texture cannot be read:
// its linear fallback, remapped before selecting the connected output. No replacement for
// an unconnected input or unsupported node, so the caller keeps its own constant.
template <typename T>
static std::optional<glm::vec4> importTextureInput(ImportContext& context,
    const tinyusdz::TypedAttributeWithFallback<T>& input, bool colorInput, pf::scene::TextureInput& texture)
{
    // The pinned reader's is_connection() excludes an input that also has an authored value.
    // A connection still takes precedence over that value.
    if (!input.has_connections()) { return std::nullopt; }
    const tinyusdz::Path& connection = input.get_connections()[0];
    pf::scene::TextureInput result;

    const tinyusdz::UsdUVTexture* node = connectedNode<tinyusdz::UsdUVTexture>(context, connection);
    if (node == nullptr)
    {
        Log::warning(std::format("{} is connected to something other than a UsdUVTexture; ignoring that connection.",
                                 connection.full_path_name()).c_str());
        return std::nullopt;
    }

    // Which output the material reads: outputs:r, g, b, a, or rgb.
    const std::string& output = connection.prop_part();
    result.channel = output == "outputs:g" ? glm::vec4(0, 1, 0, 0)
                   : output == "outputs:b" ? glm::vec4(0, 0, 1, 0)
                   : output == "outputs:a" ? glm::vec4(0, 0, 0, 1)
                   :                         glm::vec4(1, 0, 0, 0);   // r, or rgb (colors ignore it)

    tinyusdz::UsdUVTexture::Wrap wrapS = tinyusdz::UsdUVTexture::Wrap::UseMetadata;
    tinyusdz::UsdUVTexture::Wrap wrapT = tinyusdz::UsdUVTexture::Wrap::UseMetadata;
    node->wrapS.get_value().get_default(&wrapS);
    node->wrapT.get_value().get_default(&wrapT);
    result.wrapS = toTextureWrap(wrapS);
    result.wrapT = toTextureWrap(wrapT);

    const tinyusdz::value::float4 scale = node->scale.get_value();
    const tinyusdz::value::float4 bias  = node->bias.get_value();
    result.scale = glm::vec4(scale[0], scale[1], scale[2], scale[3]);
    result.bias  = glm::vec4(bias[0], bias[1], bias[2], bias[3]);

    tinyusdz::UsdUVTexture::SourceColorSpace space = tinyusdz::UsdUVTexture::SourceColorSpace::Auto;
    node->sourceColorSpace.get_value().get_default(&space);

    tinyusdz::value::AssetPath asset;
    const auto file = node->file.get_value();
    if (file && file.value().get_default(&asset) && !asset.GetAssetPath().empty())
    {
        result.image = importTextureImage(context, asset.GetAssetPath(), colorInput, space);
    }
    if (result.image == pf::scene::NO_TEXTURE)
    {
        // fallback is already a linear shader-input value, not an encoded file texel.
        // Apply the same affine remap, then choose rgb for a color or one channel for a scalar.
        const tinyusdz::value::color4f fallback = node->fallback.get_value();
        const glm::vec4 rgba = glm::vec4(fallback.r, fallback.g, fallback.b, fallback.a) * result.scale + result.bias;
        return colorInput ? rgba : glm::vec4(glm::dot(rgba, result.channel));
    }
    texture = result;
    return std::nullopt;
}
```

**The transfer.** 0.5 · 3 + 0.02 = 1.52. That is more than a file should ask for, and nobody
here limits it. `texture` is untouched, and its `image` is still `NO_TEXTURE`.

</details>

### The material, whole

**Write the rest of `importMaterial`.** The color has one more line now: if the function
returns a value, it replaces the color. `emissiveColor` works the same way, with a default of
0. The four numbers `metallic`, `roughness`, `occlusion` and `opacity` are all alike, so a
small lambda does them. `opacityThreshold` and `ior` have no pictures. For `normal` only the
picture counts. And what you will not draw correctly (section 1's fold) deserves a warning for
each material, and so does a material that is transparent without a threshold.

<details>
<summary><code>importMaterial</code>, whole</summary>

```cpp
// File scope, above the namespace block. One UsdPreviewSurface material, read once per prim.
// Returns its index in the scene's materials.
static uint32_t importMaterial(ImportContext& context, const tinyusdz::Prim& materialPrim)
{
    const std::string path = materialPrim.absolute_path().full_path_name();
    if (auto found = context.materials.find(path); found != context.materials.end()) { return found->second; }

    const tinyusdz::Material* usdMaterial = materialPrim.as<tinyusdz::Material>();
    const tinyusdz::UsdPreviewSurface* surface = nullptr;
    if (usdMaterial != nullptr && !usdMaterial->surface.get_connections().empty())
    {
        surface = connectedNode<tinyusdz::UsdPreviewSurface>(context, usdMaterial->surface.get_connections()[0]);
    }
    if (surface == nullptr)
    {
        Log::warning(std::format("Material {} has no UsdPreviewSurface; using the default material.", path).c_str());
        context.materials.emplace(path, pf::scene::DEFAULT_MATERIAL);
        return pf::scene::DEFAULT_MATERIAL;
    }

    pf::scene::Material material{ .name = materialPrim.element_name() };

    tinyusdz::value::color3f diffuseColor{ 0.18f, 0.18f, 0.18f };
    surface->diffuseColor.get_value().get_default(&diffuseColor);
    material.baseColor = glm::vec4(diffuseColor.r, diffuseColor.g, diffuseColor.b, 1.0f);
    if (const auto fallback = importTextureInput(context, surface->diffuseColor, true, material.baseColorTexture))
    {
        material.baseColor = glm::vec4(glm::vec3(*fallback), 1.0f);
    }

    tinyusdz::value::color3f emissiveColor{ 0.0f, 0.0f, 0.0f };
    surface->emissiveColor.get_value().get_default(&emissiveColor);
    material.emissiveColor = glm::vec3(emissiveColor.r, emissiveColor.g, emissiveColor.b);
    if (const auto fallback = importTextureInput(context, surface->emissiveColor, true, material.emissiveTexture))
    {
        material.emissiveColor = glm::vec3(*fallback);
    }

    // The four scalar inputs share one shape: constant, or texture, or the texture's fallback.
    auto scalar = [&](const auto& input, float& value, pf::scene::TextureInput& texture) {
        input.get_value().get_default(&value);
        if (const auto fallback = importTextureInput(context, input, false, texture))
        {
            value = fallback->x;
        }
    };
    scalar(surface->metallic,  material.metallic,  material.metallicTexture);
    scalar(surface->roughness, material.roughness, material.roughnessTexture);
    scalar(surface->occlusion, material.occlusion, material.occlusionTexture);
    scalar(surface->opacity,   material.opacity,   material.opacityTexture);
    surface->opacityThreshold.get_value().get_default(&material.opacityThreshold);
    surface->ior.get_value().get_default(&material.ior);

    // This checkpoint supports normal maps only. Without a usable image packMaterial keeps
    // the flat (0,0,1) normal; authored constant normals and texture fallbacks are not applied.
    (void)importTextureInput(context, surface->normal, false, material.normalTexture);

    // What this renderer does not draw: say so once per material, rather than drawing it wrong silently.
    int   specularWorkflow = 0;
    float clearcoat        = 0.0f;
    float displacement     = 0.0f;
    surface->useSpecularWorkflow.get_value().get_default(&specularWorkflow);
    surface->clearcoat.get_value().get_default(&clearcoat);
    surface->displacement.get_value().get_default(&displacement);
    if (specularWorkflow != 0 || clearcoat > 0.0f || displacement != 0.0f || surface->displacement.has_connections())
    {
        Log::warning(std::format("Material {}: specular workflow, clearcoat, and displacement are not drawn.",
                                 path).c_str());
    }
    const bool translucent = material.opacity < 1.0f || material.opacityTexture.image != pf::scene::NO_TEXTURE;
    if (material.opacityThreshold <= 0.0f && translucent)
    {
        Log::warning(std::format("Material {} is transparent (opacity without opacityThreshold); drawn opaque.",
                                 path).c_str());
    }

    const uint32_t index = context.scene.AddMaterial(material);
    context.materials.emplace(path, index);
    return index;
}
```

</details>

<a id="materials-imported-checkpoint"></a>

### Checkpoint 2: what the file says

Build, and open `MaterialTest.usda`. No picture is on the graphics card yet, so:

- The log has one warning, about `Textures/DoesNotExist.png`. **Predict:** the panel that
  should have that picture is no longer grey. Which color does it have? Look for the
  picture's shader in the file.
- `GreyBandsPanel`, the strip high up, is black. Its picture is a light, and its color is 0.
- Floor and leaf are as dark as before.

<details>
<summary>Check your prediction</summary>

Magenta. That is the `fallback` which the file gives for this picture, (1, 0, 1, 1). A loud
color is a good choice for it.

</details>

---

## 5. Textures on the GPU

### One picture, in one size

Start with the simplest thing that can work: the picture as it is, once, on the graphics card.
You have most of it since Chapter 8. `uploadToImage` copies pixels into an image and leaves it
ready for a fragment shader. And you have written descriptor sets twice.

`Source/PillowFort/VulkanGraphics/GpuTexture.h`, whole. Its comments promise more than the
first version keeps:

```cpp
// Source/PillowFort/VulkanGraphics/GpuTexture.h
#pragma once

#include "PillowFort/Scene/Material.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include <vulkan/vulkan.h>
#include <vma/vk_mem_alloc.h>

namespace pf::vulkan_graphics {

struct GpuTexture
{
    VkImage       image      = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    VkImageView   view       = VK_NULL_HANDLE;
    uint32_t      mipLevels  = 0;
};

// Uploads an 8-bit RGBA image (_SRGB or UNORM per image.srgb) with a full mip chain built on
// the GPU, and leaves every level in SHADER_READ_ONLY_OPTIMAL for fragment shaders.
// Publishes the texture only on success; out must be empty.
[[nodiscard]] InitializationResult uploadTexture(VulkanContext& context, const scene::TextureImage& image, GpuTexture& out);
void       destroyTexture(VulkanContext& context, GpuTexture& texture);

// A trilinear, anisotropic sampler for one pair of UsdUVTexture wrap modes.
VkSampler createMaterialSampler(VkDevice device, VkPhysicalDevice physicalDevice,
                                scene::TextureWrap wrapS, scene::TextureWrap wrapT);

} // namespace pf::vulkan_graphics
```

`SceneRenderer.h` includes it, and gets a struct and these members:

```cpp
// The seven textures a material binds, in set 1 binding order (binding = slot + 1).
enum MaterialTextureSlot : uint32_t
{
    BaseColorSlot, EmissiveSlot, NormalSlot, MetallicSlot, RoughnessSlot, OcclusionSlot, OpacitySlot,
    MATERIAL_TEXTURE_COUNT,
};

// One material on the GPU: its parameters and the set that points at them and its textures.
struct GpuMaterial
{
    AllocatedBuffer parameters;                  // one MaterialParameters, host-visible
    VkDescriptorSet set    = VK_NULL_HANDLE;     // from m_materialPools; freed with its pool
    bool            cutout = false;              // opacityThreshold > 0: drawn with the cutout pipeline
};
```

```cpp
    // public, after AddMesh
    [[nodiscard]] InitializationResult AddTexture(const scene::TextureImage& image, uint32_t& index);

    // private
    InitializationResult CreateMaterialResources();   // section 7: set 1 layout, samplers, white texture
    void                 DestroyMaterialResources();

    // Chapter 15
    VkDescriptorSetLayout          m_materialSetLayout = VK_NULL_HANDLE;
    std::vector<VkDescriptorPool>  m_materialPools;              // where the sets come from
    std::array<VkSampler, 16>      m_materialSamplers{};         // [wrapS * 4 + wrapT]
    GpuTexture                     m_whiteTexture;               // one white texel
    std::vector<GpuTexture>        m_textures;                   // index == the Scene's texture index
    std::vector<GpuMaterial>       m_gpuMaterials;               // index == m_materials' index
```

<a id="ch15-first-picture"></a>

### Attempt CH15-first-picture: the floor gets its picture

A material gets a descriptor set of its own, **set 1**, with one picture in it. This is a
first version, and small on purpose. Section 7 builds the real one, with seven pictures and
the numbers.

- `uploadTexture` makes an image with one mip level, in the format that `srgb` asks for, fills
  it with `uploadToImage`, and makes a view. If a step fails, it cleans up and says so, and
  `out` stays empty. `destroyTexture` undoes it, and does nothing to an empty texture.
- `createMaterialSampler` filters linearly, between two levels as well, and translates the
  wrap modes. Leave anisotropy off for now.
- `CreateMaterialResources`: a layout for set 1 with one combined image sampler, at binding
  **1** (binding 0 is for the numbers); a pool for 64 of them; one sampler that repeats; and a
  white picture of one texel. What is that one for?
- `AddTexture` uploads and returns the number. `AddMaterial` allocates a set and writes the
  picture of the color into it, or the white one, if there is none (yet). Remember section
  2: the picture *replaces* the color.
- The pipeline layout now has two sets. `RecordDraws` binds set 1 whenever the material
  changes, just as it binds a mesh's buffers.
- `Mesh.frag.glsl` multiplies the color of the draw by the picture.
- `Shutdown` takes everything back.
- In the viewer's `Setup` the pictures come before the materials. Why?

**Go in two steps.** Leave the last point out at first: no picture is uploaded then, and
every material reads the white one. Run `GenerateProjects.bat`, because `GpuTexture.cpp` is
new. Then build, and open `BlenderScene.usdc`, which has no pictures. Nothing may have changed, and validation must be silent. That is set 1, tested by
itself. (In `MaterialTest.usda` floor and leaf are white now. They have given up their color
for a picture that is not there yet.) Then add the pictures.

**Acceptance:** Checkpoint 3.

**Transfer:** you upload the checkerboard as `UNORM`, although it is a color. Will the floor be
too bright or too dark? Work it out for a texel with the byte 128.

<details>
<summary>Hint 1: a surface without a picture</summary>

The shader always reads the picture, and a set must have something at each binding that a
shader reads. White changes nothing when you multiply by it.

</details>

<details>
<summary>Hint 2: replaced, not multiplied</summary>

The draw carries the material's color into the shader. If there is a picture, that color has to
be white. The renderer keeps its own copy of each material anyway.

</details>

<details>
<summary>Hint 3: the order in <code>Initialize</code> and in <code>Shutdown</code></summary>

The pipeline layout needs the layout of set 1, so `CreateMaterialResources` comes between
`CreateFrameResources` and `CreatePipelines`. `Shutdown` goes the other way round.

</details>

<details>
<summary>Worked solution: one picture for each material</summary>

`GpuTexture.cpp`:

```cpp
// Source/PillowFort/VulkanGraphics/GpuTexture.cpp
#include "PillowFort/VulkanGraphics/GpuTexture.h"

#include "PillowFort/ErrorReporting/Log.h"

#include <algorithm>
#include <cassert>
#include <format>

// GpuTexture.cpp - file scope, above the namespace block.
static VkSamplerAddressMode addressMode(pf::scene::TextureWrap wrap)
{
    switch (wrap)
    {
    case pf::scene::TextureWrap::Repeat: return VK_SAMPLER_ADDRESS_MODE_REPEAT;
    case pf::scene::TextureWrap::Mirror: return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
    case pf::scene::TextureWrap::Clamp:  return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    case pf::scene::TextureWrap::Black:  return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    }
    return VK_SAMPLER_ADDRESS_MODE_REPEAT;
}

namespace pf::vulkan_graphics {

InitializationResult uploadTexture(VulkanContext& context, const scene::TextureImage& source, GpuTexture& out)
{
    assert(out.image == VK_NULL_HANDLE && out.view == VK_NULL_HANDLE);
    if (source.width == 0 || source.height == 0 ||
        uint64_t(source.width) * source.height > source.pixels.size() / 4 ||
        source.pixels.size() != uint64_t(source.width) * source.height * 4)
    {
        return InitializationResult::failure(std::format("Texture {} has invalid RGBA dimensions or pixel data.", source.name));
    }
    const VkFormat format    = source.srgb ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM;
    const uint32_t mipLevels = 1;   // for now

    const VkImageCreateInfo imageInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = format,
        .extent        = { source.width, source.height, 1 },
        .mipLevels     = mipLevels,
        .arrayLayers   = 1,
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocationInfo{ .usage = VMA_MEMORY_USAGE_AUTO };

    GpuTexture texture{ .mipLevels = mipLevels };
    if (vmaCreateImage(context.allocator, &imageInfo, &allocationInfo,
                       &texture.image, &texture.allocation, nullptr) != VK_SUCCESS)
    {
        return InitializationResult::failure(std::format("vmaCreateImage failed for texture {}.", source.name));
    }
    if (auto uploaded = uploadToImage(context, texture.image, { source.width, source.height },
                                      source.pixels.data(), source.pixels.size()); !uploaded)
    {
        destroyTexture(context, texture);
        return uploaded;
    }

    const VkImageViewCreateInfo viewInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = texture.image,
        .viewType         = VK_IMAGE_VIEW_TYPE_2D,
        .format           = format,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, mipLevels, 0, 1 },
    };
    VkImageView view = VK_NULL_HANDLE;
    if (vkCreateImageView(context.device, &viewInfo, nullptr, &view) != VK_SUCCESS)
    {
        destroyTexture(context, texture);
        return InitializationResult::failure(std::format("vkCreateImageView failed for texture {}.", source.name));
    }
    texture.view = view;
    out = texture;
    return InitializationResult::success();
}

void destroyTexture(VulkanContext& context, GpuTexture& texture)
{
    vkDestroyImageView(context.device, texture.view, nullptr);
    vmaDestroyImage(context.allocator, texture.image, texture.allocation);
    texture = {};
}

VkSampler createMaterialSampler(VkDevice device, VkPhysicalDevice physicalDevice,
                                scene::TextureWrap wrapS, scene::TextureWrap wrapT)
{
    (void)physicalDevice;   // checkpoint 5 asks it for something

    const VkSamplerCreateInfo samplerInfo{
        .sType            = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter        = VK_FILTER_LINEAR,
        .minFilter        = VK_FILTER_LINEAR,
        .mipmapMode       = VK_SAMPLER_MIPMAP_MODE_LINEAR,    // blend between the two nearest levels
        .addressModeU     = addressMode(wrapS),
        .addressModeV     = addressMode(wrapT),
        .addressModeW     = VK_SAMPLER_ADDRESS_MODE_REPEAT,   // 2D textures never use it
        .anisotropyEnable = VK_FALSE,
        .minLod           = 0.0f,
        .maxLod           = VK_LOD_CLAMP_NONE,                // every level the view has
        .borderColor      = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK,   // USD's "black" is (0, 0, 0, 0)
    };
    VkSampler sampler = VK_NULL_HANDLE;
    if (vkCreateSampler(device, &samplerInfo, nullptr, &sampler) != VK_SUCCESS)
    {
        Log::error("vkCreateSampler failed for a material sampler.");
        return VK_NULL_HANDLE;
    }
    return sampler;
}

} // namespace pf::vulkan_graphics
```

`SceneRenderer.cpp`, which now includes `"PillowFort/ErrorReporting/Log.h"`, `<format>` and
`<vulkan/vk_enum_string_helper.h>`:

```cpp
// For now: one picture for each material. Section 7 replaces this function.
InitializationResult SceneRenderer::CreateMaterialResources()
{
    const VkDescriptorSetLayoutBinding binding{
        .binding         = 1,   // 0 is kept for the material's numbers
        .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount = 1,
        .stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT,
    };
    const VkDescriptorSetLayoutCreateInfo layoutInfo{
        .sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = 1,
        .pBindings    = &binding,
    };
    VkDescriptorSetLayout materialSetLayout = VK_NULL_HANDLE;
    if (vkCreateDescriptorSetLayout(m_context.device, &layoutInfo, nullptr, &materialSetLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateDescriptorSetLayout failed for set 1.");
    }
    m_materialSetLayout = materialSetLayout;

    const VkDescriptorPoolSize poolSize{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 64 };
    const VkDescriptorPoolCreateInfo poolInfo{
        .sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets       = 64,
        .poolSizeCount = 1,
        .pPoolSizes    = &poolSize,
    };
    VkDescriptorPool pool = VK_NULL_HANDLE;
    if (vkCreateDescriptorPool(m_context.device, &poolInfo, nullptr, &pool) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateDescriptorPool failed for set 1.");
    }
    m_materialPools.push_back(pool);

    m_materialSamplers[0] = createMaterialSampler(m_context.device, m_context.physicalDevice,
                                                  scene::TextureWrap::Repeat, scene::TextureWrap::Repeat);
    if (m_materialSamplers[0] == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the material sampler failed.");
    }
    return uploadTexture(m_context, scene::TextureImage{
        .name = "White", .width = 1, .height = 1, .srgb = false, .pixels = { 255, 255, 255, 255 } }, m_whiteTexture);
}
```

```cpp
InitializationResult SceneRenderer::AddTexture(const scene::TextureImage& image, uint32_t& index)
{
    index = UINT32_MAX;
    GpuTexture texture;
    if (auto result = uploadTexture(m_context, image, texture); !result) { return result; }
    m_textures.push_back(texture);
    index = static_cast<uint32_t>(m_textures.size() - 1);
    return InitializationResult::success();
}
```

```cpp
// For now: the set holds the picture of the color. Section 7 replaces this function.
InitializationResult SceneRenderer::AddMaterial(const scene::Material& material, uint32_t& index)
{
    index = UINT32_MAX;
    GpuMaterial gpu;
    const VkDescriptorSetAllocateInfo allocateInfo{
        .sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool     = m_materialPools.back(),
        .descriptorSetCount = 1,
        .pSetLayouts        = &m_materialSetLayout,
    };
    if (const VkResult result = vkAllocateDescriptorSets(m_context.device, &allocateInfo, &gpu.set); result != VK_SUCCESS)
    {
        return InitializationResult::failure(std::format("Allocating material {}'s set failed: {}.", material.name, string_VkResult(result)));
    }

    const uint32_t picture = material.baseColorTexture.image;
    const VkDescriptorImageInfo image{
        .sampler     = m_materialSamplers[0],
        .imageView   = picture < m_textures.size() ? m_textures[picture].view : m_whiteTexture.view,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };
    const VkWriteDescriptorSet write{
        .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet          = gpu.set,
        .dstBinding      = 1,
        .descriptorCount = 1,
        .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .pImageInfo      = &image,
    };
    vkUpdateDescriptorSets(m_context.device, 1, &write, 0, nullptr);

    m_materials.push_back(material);
    if (picture != scene::NO_TEXTURE) { m_materials.back().baseColor = glm::vec4(1.0f); }   // the picture replaces it
    m_gpuMaterials.push_back(gpu);
    index = static_cast<uint32_t>(m_materials.size() - 1);
    return InitializationResult::success();
}
```

```cpp
// SceneRenderer.cpp, inside namespace pf::vulkan_graphics (Chapter 15).
void SceneRenderer::DestroyMaterialResources()
{
    for (GpuMaterial& material : m_gpuMaterials)
    {
        destroyBuffer(m_context, material.parameters);
    }
    m_gpuMaterials.clear();
    for (VkDescriptorPool pool : m_materialPools)
    {
        vkDestroyDescriptorPool(m_context.device, pool, nullptr);   // frees its sets too
    }
    m_materialPools.clear();
    for (GpuTexture& texture : m_textures)
    {
        destroyTexture(m_context, texture);
    }
    m_textures.clear();
    destroyTexture(m_context, m_whiteTexture);
    for (VkSampler& sampler : m_materialSamplers)
    {
        vkDestroySampler(m_context.device, sampler, nullptr);
        sampler = VK_NULL_HANDLE;
    }
    vkDestroyDescriptorSetLayout(m_context.device, m_materialSetLayout, nullptr);
    m_materialSetLayout = VK_NULL_HANDLE;
}
```

`Initialize` calls `if (auto result = CreateMaterialResources(); !result) { return result; }`
between the two others, and `Shutdown` calls `DestroyMaterialResources();` right after
`DestroyPipelines();`. In `CreatePipelines` the layout of the pipelines gets its second set:

```cpp
    // In CreatePipelines, where Chapter 11 builds m_meshLayout (Chapter 15): set 1 joins set 0.
    const VkDescriptorSetLayout setLayouts[] = { m_frameSetLayout, m_materialSetLayout };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 2,
        .pSetLayouts            = setLayouts,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &drawRange,
    };
```

In `RecordDraws`, beside `boundMesh`:

```cpp
    uint32_t boundMaterial = UINT32_MAX;   // Chapter 15: no material bound yet
```

and in the loop, after the line that leaves out a mesh without buffers. (`firstSet = 1` puts the
set into place 1 and leaves the frame's set where it is.)

```cpp
        // Chapter 15: an invalid draw-list material index has no set 1 to bind.
        // Required AddMaterial failures already abort Setup; this is a defensive draw guard.
        if (item.material >= m_gpuMaterials.size() || m_gpuMaterials[item.material].set == VK_NULL_HANDLE)
        {
            continue;
        }

        // Per material change: its set 1. Section 11 binds the material's own pipeline here too.
        if (item.material != boundMaterial)
        {
            vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_meshLayout,
                                    1, 1, &m_gpuMaterials[item.material].set, 0, nullptr);   // firstSet = 1
            boundMaterial = item.material;
        }
```

In `Mesh.frag.glsl`, below the push constant, and in the line that computes the lit color:

```glsl
layout(set = 1, binding = 1) uniform sampler2D baseColorTexture;   // for now
```

```glsl
        color = draw.baseColor.rgb * texture(baseColorTexture, uv).rgb
              * (frame.sunColor.rgb * diffuse + frame.ambientColor.rgb);
```

And in the viewer's `Setup`, before the materials, because a material's set points at its
pictures:

```cpp
// Demos/UsdViewer/UsdViewerDemo.cpp, in Setup, before Chapter 14's material loop (Chapter 15):
// the textures first, because a material's set points at them.
for (uint32_t texture = 0; texture < m_scene.TextureCount(); ++texture)
{
    uint32_t uploaded = 0;
    if (auto result = m_sceneRenderer.AddTexture(m_scene.GetTexture(texture), uploaded); !result) { return result; }
}
```

**The transfer.** Too bright. The byte 128 stands for a linear 0.216. Read as a number it is
0.5, and the last step of the frame then encodes it a second time: 188 arrives on the screen
(Chapter 8, section 4).

</details>

### Checkpoint 3: a floor that glitters

Run `GenerateProjects.bat`, build, and open `MaterialTest.usda`. The floor has its squares, and
the leaf its green. Now look along the floor into the distance, and move the camera slowly.

**Work it out:** near you all is well, but far away the squares turn into waves and patterns
that are not in the picture, and they crawl when you move. Why there, and not here? How many
texels lie under one pixel of the far floor, and how many of them does it look at?

<details>
<summary>Check your answer</summary>

Dozens lie under it, or hundreds. The sampler looks at four of them, and blends those. Which
four, that changes with every small movement of the camera. So a far pixel shows a square that
it happened to hit, and not the grey of all the squares below it.

The false waves have a name, **moiré**. Nothing in the picture is wrong. It is only looked at
too rarely.

</details>

### The same picture in every size

The cure is to do the averaging beforehand. A **mip chain** is the picture again and again, each
time half as wide and half as high, down to a single texel. A pixel then looks into the size
whose texels are about as large as the pixel itself.

**Work it out:**

1. How many levels has a picture of 256 × 256? And one of 300 × 100, if halves are rounded
   down and no side gets smaller than 1?
2. How much more memory does the chain take than the picture alone?

<details>
<summary>Check your answers</summary>

1. Nine: 256, 128, 64, 32, 16, 8, 4, 2, 1. For the other one nine as well: 300, 150, 75, 37,
   18, 9, 4, 2, 1, while its height stops at 1 after 100, 50, 25, 12, 6, 3. The longer side
   decides. C++20 has a function for it: `std::bit_width(std::max(width, height))`.
2. A third: 1/4 + 1/16 + 1/64 + …

</details>

**How does a pixel know how large it is on the picture?** The sampler gets a coordinate, and
nothing about the screen. But a graphics card never shades one pixel alone. It takes them in
blocks of two by two, called **quads**, and the four run the same instructions together.
When your shader calls `texture`, the hardware subtracts the coordinate of this pixel from
that of its neighbor on the right, and of the one below. How much a value changes from one
pixel to the next is called its **derivative**. There is one to the right and one down.
Times the size of the picture they are numbers of texels. The larger one counts, and the
level is its logarithm to base 2.

For example: the picture has 256 texels, and the neighbor's coordinate is larger by 1/64. Then
a pixel covers 4 texels, and it looks into level 2, where they have become one. **Work it out**
for a step of 1/16.

<details>
<summary>Check your answer</summary>

16 texels, level 4, in which the whole picture is 16 × 16.

</details>

A shader can ask for derivatives itself: `dFdx(v)` and `dFdy(v)` for one step to the right and
down, and `fwidth(v)`, the sum of both without their signs. One thing follows from the quads.
A pixel needs its neighbors, even if they are not to be drawn. So at the edge of a triangle, or
when a shader throws a pixel away (section 11), it runs on as a **helper**: it computes and
writes nothing.

**Who makes the smaller pictures?** The graphics card. `vkCmdBlitImage` copies one level into
the next and filters while it does so. Each texel of the smaller picture is the average of the
2 × 2 texels above it. For an `_SRGB` image it also does the right thing with the colors: it
averages light, and not bytes. That is why the color space belongs in the format.

**Work it out:** the four texels over one are 255, 255, 0 and 0, two white and two black. What
does the smaller picture hold there, if you average the bytes? And if you average the light?
(Chapter 8, section 4, has the way from a byte to light and back. A half in light is 188.) What
would a floor of such squares look like far away with the first one?

<details>
<summary>Check your answer</summary>

128 with the bytes, 188 with the light. Two of the four are white, so half of the light comes
from there, and 188 is the byte that shines half as bright as 255. A 128 shines with a fifth.
So with the first one the floor would get darker and darker toward the horizon, although
nothing about it changes.

</details>

(In Chapter 37, section 4, you write this averaging yourself, for a map of heights.)

> **Jump:** every barrier so far was for a whole image. Now one image is in several layouts at
> once. The level that is being read is a source, the one below it is a destination, and the
> ones above are finished. A barrier's `subresourceRange` says which levels it means, and each
> level has a layout of its own. Picture a column of levels, and go down it.

This is Chapter 4's `transitionImage` for one level only:

```cpp
// File scope, above the namespace block. Chapter 04's transitionImage, for ONE mip level -
// transitionImage always covers them all.
static void transitionMipLevel(VkCommandBuffer commandBuffer, VkImage image, uint32_t level,
                               VkImageLayout oldLayout, VkImageLayout newLayout,
                               VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
                               VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess)
{
    const VkImageMemoryBarrier2 barrier{
        .sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .srcStageMask        = srcStage,
        .srcAccessMask       = srcAccess,
        .dstStageMask        = dstStage,
        .dstAccessMask       = dstAccess,
        .oldLayout           = oldLayout,
        .newLayout           = newLayout,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image               = image,
        .subresourceRange    = { VK_IMAGE_ASPECT_COLOR_BIT, level, 1, 0, 1 },
    };
    const VkDependencyInfo dependency{
        .sType                   = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers    = &barrier,
    };
    vkCmdPipelineBarrier2(commandBuffer, &dependency);
}
```

<a id="ch15-mip-chain"></a>

### Attempt CH15-mip-chain: down the column

Give `uploadTexture` the whole chain.

- The image has as many levels as you worked out. Each level is written, and most are read, so
  one more usage bit is needed.
- Level 0 comes from a staging buffer, by a copy. Every other level comes from the one above it,
  by a blit with `VK_FILTER_LINEAR`, half as large and never smaller than 1.
- At the end every level is `SHADER_READ_ONLY_OPTIMAL`.
- `uploadToImage` does not fit any more: it hands its image to the shaders right after the copy.
  Write its steps yourself, in one `immediateSubmit`.

**First, on paper.** Take a picture with three levels and write down, step by step, which layout
each level is in. You need four kinds of barrier: before the copy, for all levels; before a
level is read by a blit; when that blit is done with it; and for the last level, which no blit
reads. Answer Chapter 4's questions for each: what came before it, what comes after it, and
which layouts?

**Acceptance:** Checkpoint 4, and validation is silent while the pictures load.

**Transfer:** weaken the second kind: let its second access be `VK_ACCESS_2_NONE`. What does the
validation layer say? Read its last message, too.

<details>
<summary>Hint 1: what is left to wait for</summary>

A new image has no past: `NONE`, and `UNDEFINED` as the old layout. When a level goes from being
read to being sampled, nobody has written it in between. So there is a stage to wait for, but
nothing to flush: the first access is `NONE`.

</details>

<details>
<summary>Hint 2: who wrote the level above?</summary>

For level 0 it was the copy, for all others the blit before. One barrier can name both stages, so
the loop needs no special case.

</details>

<details>
<summary>Hint 3: the blit's rectangles</summary>

`srcOffsets` and `dstOffsets` are two corners each: (0, 0, 0) and (width, height, 1). The source is
level *n* − 1 in `TRANSFER_SRC_OPTIMAL`, the destination level *n* in `TRANSFER_DST_OPTIMAL`.

</details>

<details>
<summary>Worked solution: <code>uploadTexture</code>, whole</summary>

| Barrier | Which levels | From | To |
| --- | --- | --- | --- |
| (1) | all | nothing, `UNDEFINED` | written by a copy or a blit, `TRANSFER_DST` |
| (2) | the one above | written by the copy or the last blit | read by the next blit, `TRANSFER_SRC` |
| (3) | the same | that blit has read it | sampled by fragment shaders, `SHADER_READ_ONLY` |
| (4) | the last | written by the last blit (or the copy, if there is only one level) | sampled by fragment shaders |

```cpp
InitializationResult uploadTexture(VulkanContext& context, const scene::TextureImage& source, GpuTexture& out)
{
    assert(out.image == VK_NULL_HANDLE && out.view == VK_NULL_HANDLE);
    if (source.width == 0 || source.height == 0 ||
        uint64_t(source.width) * source.height > source.pixels.size() / 4 ||
        source.pixels.size() != uint64_t(source.width) * source.height * 4)
    {
        return InitializationResult::failure(std::format("Texture {} has invalid RGBA dimensions or pixel data.", source.name));
    }
    // Both formats can be blitted and filtered linearly on every Vulkan device (section 5).
    const VkFormat format    = source.srgb ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM;
    const uint32_t mipLevels = std::bit_width(std::max(source.width, source.height));

    const VkImageCreateInfo imageInfo{
        .sType       = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType   = VK_IMAGE_TYPE_2D,
        .format      = format,
        .extent      = { source.width, source.height, 1 },
        .mipLevels   = mipLevels,
        .arrayLayers = 1,
        .samples     = VK_SAMPLE_COUNT_1_BIT,
        .tiling      = VK_IMAGE_TILING_OPTIMAL,
        .usage       = VK_IMAGE_USAGE_TRANSFER_SRC_BIT    // each level is the blit source of the next
                     | VK_IMAGE_USAGE_TRANSFER_DST_BIT    // the copy, and every blit, write into it
                     | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocationInfo{ .usage = VMA_MEMORY_USAGE_AUTO };

    GpuTexture texture{ .mipLevels = mipLevels };
    if (vmaCreateImage(context.allocator, &imageInfo, &allocationInfo,
                       &texture.image, &texture.allocation, nullptr) != VK_SUCCESS)
    {
        return InitializationResult::failure(std::format("vmaCreateImage failed for texture {}.", source.name));
    }

    const VkDeviceSize size = source.pixels.size();
    AllocatedBuffer staging = createBuffer(context, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
    if (staging.buffer == VK_NULL_HANDLE || staging.mapped == nullptr)
    {
        destroyBuffer(context, staging);
        destroyTexture(context, texture);
        return InitializationResult::failure(std::format("Creating the staging buffer failed for texture {}.", source.name));
    }
    std::memcpy(staging.mapped, source.pixels.data(), static_cast<size_t>(size));
    if (vmaFlushAllocation(context.allocator, staging.allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        destroyBuffer(context, staging);
        destroyTexture(context, texture);
        return InitializationResult::failure(std::format("Flushing the staging buffer failed for texture {}.", source.name));
    }

    const InitializationResult uploaded = immediateSubmit(context, [&](VkCommandBuffer commandBuffer) {
        // (1) Every level: from nothing to "a transfer is about to write you".
        transitionImage(commandBuffer, texture.image,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                        VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_BLIT_BIT,
                        VK_ACCESS_2_TRANSFER_WRITE_BIT);

        const VkBufferImageCopy region{
            .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
            .imageExtent      = { source.width, source.height, 1 },
        };
        vkCmdCopyBufferToImage(commandBuffer, staging.buffer, texture.image,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

        int32_t width  = static_cast<int32_t>(source.width);
        int32_t height = static_cast<int32_t>(source.height);
        for (uint32_t level = 1; level < mipLevels; ++level)
        {
            // (2) The level above was just written - by the copy, or by the previous blit -
            //     and is about to be read.
            transitionMipLevel(commandBuffer, texture.image, level - 1,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                               VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_BLIT_BIT,
                               VK_ACCESS_2_TRANSFER_WRITE_BIT,
                               VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);

            const int32_t nextWidth  = std::max(width / 2, 1);
            const int32_t nextHeight = std::max(height / 2, 1);
            const VkImageBlit blit{
                .srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, level - 1, 0, 1 },
                .srcOffsets     = { { 0, 0, 0 }, { width, height, 1 } },
                .dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, level, 0, 1 },
                .dstOffsets     = { { 0, 0, 0 }, { nextWidth, nextHeight, 1 } },
            };
            vkCmdBlitImage(commandBuffer,
                           texture.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                           texture.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                           1, &blit, VK_FILTER_LINEAR);

            // (3) The level above is finished: hand it to the fragment shaders.
            transitionMipLevel(commandBuffer, texture.image, level - 1,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                               VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_NONE,
                               VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);

            width  = nextWidth;
            height = nextHeight;
        }

        // (4) The last level was written and never read by a blit.
        transitionMipLevel(commandBuffer, texture.image, mipLevels - 1,
                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                           VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_BLIT_BIT,
                           VK_ACCESS_2_TRANSFER_WRITE_BIT,
                           VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    });
    destroyBuffer(context, staging);
    if (!uploaded)
    {
        destroyTexture(context, texture);
        return uploaded;
    }

    const VkImageViewCreateInfo viewInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = texture.image,
        .viewType         = VK_IMAGE_VIEW_TYPE_2D,
        .format           = format,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, mipLevels, 0, 1 },
    };
    VkImageView view = VK_NULL_HANDLE;
    if (vkCreateImageView(context.device, &viewInfo, nullptr, &view) != VK_SUCCESS)
    {
        destroyTexture(context, texture);
        return InitializationResult::failure(std::format("vkCreateImageView failed for texture {}.", source.name));
    }
    texture.view = view;
    out = texture;
    return InitializationResult::success();
}
```

`GpuTexture.cpp` now also includes `"PillowFort/VulkanGraphics/VulkanBarriers.h"`, `<bit>` and
`<cstring>`.

Without (2) a blit reads a level before it is there, and each level after it is made from
rubbish. (3) and (4) name the fragment shader, although it runs in a later submission: the
second half of a barrier reaches every later command of the queue (Chapter 4, section 5). The
fence of `immediateSubmit` tells only the CPU.

Every Vulkan device can blit and filter the two formats that are used here. For another format
you would have to ask first. Compressed ones cannot be the destination of a blit at all, so
their levels have to be in the file.

**The transfer.** `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdBlitImage`: the level was written,
and nobody made that visible to the read. There are 32 blits or so, and ten messages: after
the tenth of one kind the layer stops, and its last message says so. Put it back.

</details>

### A view that shows the levels

Which level does a pixel look into? `textureQueryLod` says so, and a color for each level makes
it visible. In `SceneRenderer.h` the modes get a third value, and a number that counts them:

```cpp
enum class ShadingMode : uint32_t
{
    Lit      = 0,   // Chapter 11
    Normals  = 1,   // Chapter 11; from section 11 on, the normal-mapped normal
    MipLevel = 2,   // which mip level each pixel samples
};
inline constexpr uint32_t SHADING_MODE_COUNT = 3;
```

`m_meshPipelines` has `SHADING_MODE_COUNT` entries now, in place of 2, and Chapter 11's loop
builds the third by itself. In `Mesh.frag.glsl`, above `main`, and in it, before the last line:

```glsl
// A color per mip level: red is level 0, then orange, yellow, green, cyan, blue, violet.
vec3 mipLevelColor(float level)
{
    const vec3 colors[7] = vec3[](vec3(1.0, 0.0, 0.0), vec3(1.0, 0.5, 0.0), vec3(1.0, 1.0, 0.0),
                                  vec3(0.0, 1.0, 0.0), vec3(0.0, 1.0, 1.0), vec3(0.0, 0.0, 1.0),
                                  vec3(0.6, 0.0, 1.0));
    return colors[clamp(int(level + 0.5), 0, 6)];
}
```

```glsl
    if (shadingMode == 2u) { color = mipLevelColor(textureQueryLod(baseColorTexture, uv).x); }
```

And a button in the viewer's panel:

```cpp
// Demos/UsdViewer/UsdViewerDemo.cpp, DrawPanel: right after Chapter 14's "Normals" radio
// button (Chapter 15). The value is ShadingMode's.
ImGui::SameLine();
ImGui::RadioButton("Mip level", &shading, 2);
```

### Checkpoint 4: calm

Build, and open `MaterialTest.usda` again.

- In "Lit" the far floor is calm. **Predict**, before you look: are the last rows before its
  edge still a checkerboard?
- In "Mip level" the floor is red near you, which is level 0, and then goes through orange,
  yellow, green and cyan to blue and violet. The panels without a picture are red as well. Why?

<details>
<summary>What you see</summary>

The last rows are an even grey, with a few faint waves just in front of it. And long before
that the squares are blurred, much sooner than they would have to be. They are still several pixels *wide* there. They are only very
low. The next step is about that.

A surface without a picture reads the white texel, which has only level 0.

</details>

### Along the floor

**Work it out:** a pixel of the far floor covers 16 texels along your view, and one across. Which
level does the sampler choose? What does that do to the squares? And what would happen if it
chose by the other side?

<details>
<summary>Check your answer</summary>

Level 4, by the longer side. There 16 texels have become one, in *both* directions, so the
squares are blurred across the view as well, where one texel per pixel would have been enough.

By the shorter side it would be level 0, and along the view the floor would glitter again.

![One screen pixel on a floor seen at a glancing angle covers a strip of texture 16 texels long and 1 texel wide. The mip level for 16 texels filters a square far wider than the strip, so it blurs across the strip as well as along it; the level for 1 texel reads one texel, sharp across but aliasing along the strip; anisotropic filtering spreads filtered samples along the strip's long axis.](images/pixel-footprint-and-anisotropy.svg)

</details>

**Anisotropic filtering** chooses by the shorter side and looks several times along the
longer one, as on the right of the picture in the answer. How long a strip it respects,
compared with its width, the sampler says: `maxAnisotropy`. How the card looks along it is
left to the card.

A device does not have to be able to do it. It is a **feature**, `samplerAnisotropy`, and you know
what that means from Chapter 2: ask for it, reject a device that lacks it, and enable it. Three
places in `VulkanInstance.cpp`:

```cpp
// Chapter 02 section 5, hasRequiredFeatures - the return statement grows (Chapter 15):
return features13.dynamicRendering == VK_TRUE
    && features13.synchronization2 == VK_TRUE
    && features.features.samplerAnisotropy == VK_TRUE;
```

```cpp
    if (!hasRequiredFeatures(device))                                 { return "no dynamicRendering, synchronization2, or samplerAnisotropy"; }
```

```cpp
// Chapter 02 section 6, CreateDevice - enabledFeatures gains its 1.0 feature (Chapter 15):
VkPhysicalDeviceFeatures2 enabledFeatures{
    .sType    = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
    .pNext    = &enable13,
    .features = { .samplerAnisotropy = VK_TRUE },
};
```

In `createMaterialSampler` the line with `(void)` becomes

```cpp
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(physicalDevice, &properties);
```

and the line with `anisotropyEnable` becomes

```cpp
        .anisotropyEnable = VK_TRUE,                          // section 5's device feature
        .maxAnisotropy    = std::min(16.0f, properties.limits.maxSamplerAnisotropy),
```

### Checkpoint 5: sharp to its edge

The floor is a fine checkerboard up to its far edge now, and it is calm. In "Mip level" it goes
from red only as far as yellow: the levels are chosen by the short side. Switch the two causes
off, one after the other, and look at the far floor: `mipLevels` at 1, and `anisotropyEnable` at
`VK_FALSE`. Then put both back.

---

## 6. Material parameters, in both languages

So far a material is one picture and one color. Now it gets the rest: eight numbers, and for each
of its seven pictures the scale, the bias and the channel. They go into a uniform buffer, at
binding 0 of set 1. This is the struct for both languages, in `SharedShaderTypes.h` after
`DrawData`'s asserts. The closing brace of the namespace moves below it.

```c
/* Shaders/Include/SharedShaderTypes.h - Chapter 15. One UsdUVTexture's remap of its texel. */
struct TextureTransform
{
    vec4 scale;       /* value = texel * scale + bias, per channel */
    vec4 bias;
    vec4 channel;     /* scalar inputs: the connected output as a mask, (0, 1, 0, 0) for outputs:g */
};

/* Chapter 15. GLSL: MaterialBlock, std140, set 1 binding 0. One per material. */
struct MaterialParameters
{
    vec4  baseColor;            /*   0  linear rgb */
    vec4  emissiveColor;        /*  16  linear rgb */
    float metallic;             /*  32 */
    float roughness;            /*  36 */
    float occlusion;            /*  40 */
    float opacity;              /*  44 */
    float opacityThreshold;     /*  48  > 0: a cutout */
    float ior;                  /*  52 */
    float padding0;             /*  56 */
    float padding1;             /*  60 */
    TextureTransform baseColorMap;   /*  64 */
    TextureTransform emissiveMap;    /* 112 */
    TextureTransform normalMap;      /* 160 */
    TextureTransform metallicMap;    /* 208 */
    TextureTransform roughnessMap;   /* 256 */
    TextureTransform occlusionMap;   /* 304 */
    TextureTransform opacityMap;     /* 352 */
};                                   /* 400 */

#ifdef __cplusplus
    static_assert(sizeof(TextureTransform) == 48, "TextureTransform layout drifted.");
    static_assert(sizeof(MaterialParameters) == 400, "MaterialParameters layout drifted.");
    static_assert(offsetof(MaterialParameters, baseColorMap) == 64, "MaterialParameters alignment drifted.");
    static_assert(offsetof(MaterialParameters, opacityMap) == 352, "MaterialParameters alignment drifted.");
    }
#endif
```

**Work it out:** what are `padding0` and `padding1` for? Take them out in your mind, and compare
where `baseColorMap` begins in C++ and in a GLSL block with `std140` (Chapter 8, section 8).

<details>
<summary>Check your answer</summary>

In C++ it would begin at byte 56, right after `ior`. In `std140` a struct begins at a multiple of
16, so at 64. The shader would read every scale and every bias 8 bytes off. With the two numbers
in both languages, both begin at 64, and the assert proves it.

</details>

<a id="ch15-pack"></a>

### Attempt CH15-pack: one formula for every input

An input is a number, or a picture that replaces it. The shader could ask which. It does not have
to. It can compute the same thing for every input:

```text
value = constant * (texel * scale + bias)
```

Write `packMaterial`, at file scope in `SceneRenderer.cpp`, so that this gives the right value in
both cases:

```cpp
static pf::shared::MaterialParameters packMaterial(const pf::scene::Material& material);
```

- What must the constant be for an input that has a picture? And what the texel, the scale and the
  bias, for one that has none?
- A material without a normal map has the normal (0, 0, 1). There is no constant for it. The texel
  that it reads is white, as for every input without a picture. Which scale and which bias make
  (0, 0, 1) of (1, 1, 1)?

**Acceptance:** Checkpoint 6 needs it. On paper: a roughness of 0.4 without a picture, and one
with a picture whose texel is 0.5, with a scale of −1 and a bias of 1.

**Transfer:** glTF multiplies the picture by the constant. What would you have to change?

<details>
<summary>Hint 1: a factor that changes nothing</summary>

One of the two factors is always the one that counts. The other one has to be 1.

</details>

<details>
<summary>Hint 2: the defaults do half of it</summary>

A `TextureInput` without a picture has a scale of 1 and a bias of 0 already. White times 1 plus 0
is 1.

</details>

<details>
<summary>Hint 3: throwing the texel away</summary>

With a scale of 0 it does not matter what the texel was. Only the bias is left.

</details>

<details>
<summary>Worked solution: <code>packMaterial</code></summary>

```cpp
// SceneRenderer.cpp - file scope, above the namespace block. pf::scene::Material -> its GPU twin.
// UsdPreviewSurface: a connected texture REPLACES the constant. The shader always computes
// constant * (texel * scale + bias), so a textured input's constant becomes 1 here, and an
// untextured input samples white with the identity remap the TextureInput already holds.
static pf::shared::MaterialParameters packMaterial(const pf::scene::Material& material)
{
    auto textured  = [](const pf::scene::TextureInput& input) { return input.image != pf::scene::NO_TEXTURE; };
    auto transform = [](const pf::scene::TextureInput& input) {
        return pf::shared::TextureTransform{ input.scale, input.bias, input.channel };
    };

    pf::shared::MaterialParameters parameters{
        .baseColor        = textured(material.baseColorTexture) ? glm::vec4(1.0f) : material.baseColor,
        .emissiveColor    = glm::vec4(textured(material.emissiveTexture) ? glm::vec3(1.0f)
                                                                         : material.emissiveColor, 0.0f),
        .metallic         = textured(material.metallicTexture)  ? 1.0f : material.metallic,
        .roughness        = textured(material.roughnessTexture) ? 1.0f : material.roughness,
        .occlusion        = textured(material.occlusionTexture) ? 1.0f : material.occlusion,
        .opacity          = textured(material.opacityTexture)   ? 1.0f : material.opacity,
        .opacityThreshold = material.opacityThreshold,
        .ior              = material.ior,
        .padding0         = 0.0f,
        .padding1         = 0.0f,
        .baseColorMap     = transform(material.baseColorTexture),
        .emissiveMap      = transform(material.emissiveTexture),
        .normalMap        = transform(material.normalTexture),
        .metallicMap      = transform(material.metallicTexture),
        .roughnessMap     = transform(material.roughnessTexture),
        .occlusionMap     = transform(material.occlusionTexture),
        .opacityMap       = transform(material.opacityTexture),
    };
    if (!textured(material.normalTexture))
    {
        // White remapped to exactly (0, 0, 1): "no normal map".
        parameters.normalMap = { glm::vec4(0.0f), glm::vec4(0.0f, 0.0f, 1.0f, 0.0f), glm::vec4(0.0f) };
    }
    return parameters;
}
```

On paper: 0.4 · (1 · 1 + 0) = 0.4, and 1 · (0.5 · −1 + 1) = 0.5. The second is how a picture of
gloss becomes roughness.

The usual way for the normal is a second small texture with the bytes (128, 128, 255). But with
`* 2 − 1` that is (0.004, 0.004, 1), and not quite flat, because no byte is exactly one half.

**The transfer.** Only the constants: they would stay what they are, also with a picture. The
shader would not notice.

</details>

---

## 7. Set 1: one descriptor set per material

Now the real set. It replaces the small one from section 5.

| Binding | What it is | Its name in GLSL |
| --- | --- | --- |
| 0 | the numbers of section 6, a uniform buffer | `MaterialBlock` |
| 1 | color | `baseColorTexture` |
| 2 | emission | `emissiveTexture` |
| 3 | normal | `normalTexture` |
| 4 | metallic | `metallicTexture` |
| 5 | roughness | `roughnessTexture` |
| 6 | occlusion | `occlusionTexture` |
| 7 | opacity | `opacityTexture` |

A material is used by many draws, and its set is written once, when it is loaded.

**Write `CreateMaterialResources` anew:** eight bindings, all read by the fragment shader, and
sixteen samplers in place of one. A sampler belongs to no picture (Chapter 8, section 3). It is a
way of looking at one, and the only thing that differs is how it goes on outside of 0 to 1: four
ways for `s`, times four for `t`. `wrapS * 4 + wrapT` finds the right one.

<details>
<summary><code>CreateMaterialResources</code></summary>

```cpp
InitializationResult SceneRenderer::CreateMaterialResources()
{
    // Set 1's shape: the parameters, then the seven textures, all read by the fragment shader.
    std::array<VkDescriptorSetLayoutBinding, 1 + MATERIAL_TEXTURE_COUNT> bindings{};
    for (uint32_t binding = 0; binding < bindings.size(); ++binding)
    {
        bindings[binding] = {
            .binding         = binding,
            .descriptorType  = binding == 0 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER
                                            : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .descriptorCount = 1,
            .stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT,
        };
    }
    const VkDescriptorSetLayoutCreateInfo layoutInfo{
        .sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = static_cast<uint32_t>(bindings.size()),
        .pBindings    = bindings.data(),
    };
    VkDescriptorSetLayout materialSetLayout = VK_NULL_HANDLE;
    if (vkCreateDescriptorSetLayout(m_context.device, &layoutInfo, nullptr, &materialSetLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateDescriptorSetLayout failed for set 1.");
    }
    m_materialSetLayout = materialSetLayout;

    // One sampler per pair of wrap modes, indexed wrapS * 4 + wrapT.
    for (uint32_t s = 0; s < 4; ++s)
    {
        for (uint32_t t = 0; t < 4; ++t)
        {
            m_materialSamplers[s * 4 + t] = createMaterialSampler(
                m_context.device, m_context.physicalDevice,
                static_cast<scene::TextureWrap>(s), static_cast<scene::TextureWrap>(t));
            if (m_materialSamplers[s * 4 + t] == VK_NULL_HANDLE)
            {
                return InitializationResult::failure("Creating the material samplers failed.");
            }
        }
    }

    // What every untextured input samples (section 5).
    if (auto result = uploadTexture(m_context, scene::TextureImage{
            .name = "White", .width = 1, .height = 1, .srgb = false, .pixels = { 255, 255, 255, 255 } }, m_whiteTexture);
        !result)
    {
        return result;
    }
    return InitializationResult::success();
}
```

</details>

### Pool sizing, when materials keep arriving

The pool is missing in there. In Chapter 8 you knew how many sets there would be. A scene adds its
materials one by one, and the renderer does not know when the last one has come. **Work it out:**
which ways do you see, and what does each cost?

<details>
<summary>Check your answer</summary>

You could ask for the number first. Then everyone who loads something has to count, and the pool
has to be made again when more arrive. Or you take a very large one, and hope.

Or you keep a **list of pools** of a fixed size, and add one when the last is full. That costs a
few places in the last pool that nobody uses, and nobody has to count.

</details>

`AllocateMaterialSet` does the last. A pool that is full may say so, with
`VK_ERROR_OUT_OF_POOL_MEMORY` or `VK_ERROR_FRAGMENTED_POOL`. It may also find room all the same,
and drivers differ in that. So the function counts on nothing: it asks, and makes a new pool only
when the answer is no.

> **Memory:** this is how an arena grows. When the block is full, take another of
> the same size, and let all of them go together at the end.

```cpp
    InitializationResult AllocateMaterialSet(VkDescriptorSet& set);   // newest pool, or a new one
```

<details>
<summary><code>AllocateMaterialSet</code></summary>

```cpp
// SceneRenderer.cpp - file scope, above the namespace block (Chapter 15).
static constexpr uint32_t MATERIALS_PER_POOL = 64;
```

```cpp
InitializationResult SceneRenderer::AllocateMaterialSet(VkDescriptorSet& set)
{
    set = VK_NULL_HANDLE;
    if (!m_materialPools.empty())
    {
        const VkDescriptorSetAllocateInfo allocateInfo{
            .sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
            .descriptorPool     = m_materialPools.back(),
            .descriptorSetCount = 1,
            .pSetLayouts        = &m_materialSetLayout,
        };
        const VkResult result = vkAllocateDescriptorSets(m_context.device, &allocateInfo, &set);
        if (result == VK_SUCCESS) { return InitializationResult::success(); }
        if (result != VK_ERROR_OUT_OF_POOL_MEMORY && result != VK_ERROR_FRAGMENTED_POOL)
        {
            return InitializationResult::failure(std::format("vkAllocateDescriptorSets for a material failed: {}.", string_VkResult(result)));
        }
    }

    // The newest pool is full, or there is none yet: add one.
    const VkDescriptorPoolSize poolSizes[] = {
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         MATERIALS_PER_POOL },
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, MATERIALS_PER_POOL * MATERIAL_TEXTURE_COUNT },
    };
    const VkDescriptorPoolCreateInfo poolInfo{
        .sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets       = MATERIALS_PER_POOL,
        .poolSizeCount = 2,
        .pPoolSizes    = poolSizes,
    };
    VkDescriptorPool pool = VK_NULL_HANDLE;
    const VkResult created = vkCreateDescriptorPool(m_context.device, &poolInfo, nullptr, &pool);
    if (created != VK_SUCCESS)
    {
        return InitializationResult::failure(std::format("vkCreateDescriptorPool for material sets failed: {}.", string_VkResult(created)));
    }

    const VkDescriptorSetAllocateInfo allocateInfo{
        .sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool     = pool,
        .descriptorSetCount = 1,
        .pSetLayouts        = &m_materialSetLayout,
    };
    const VkResult allocated = vkAllocateDescriptorSets(m_context.device, &allocateInfo, &set);
    if (allocated != VK_SUCCESS)
    {
        vkDestroyDescriptorPool(m_context.device, pool, nullptr);
        return InitializationResult::failure(std::format("vkAllocateDescriptorSets in a new material pool failed: {}.", string_VkResult(allocated)));
    }
    m_materialPools.push_back(pool);
    return InitializationResult::success();
}
```

</details>

### `AddMaterial`, whole

**Write it.** It packs the numbers into a small buffer that the CPU can write, 400 bytes, and
flushes it. It allocates a set. It writes eight descriptors: the buffer, and for each of the seven
inputs its picture with the sampler that fits its wrap modes, or white if it has none. A picture
that a material names and that was never uploaded is an error, and not white: otherwise nobody
would ever notice.

<details>
<summary><code>AddMaterial</code></summary>

```cpp
InitializationResult SceneRenderer::AddMaterial(const scene::Material& material, uint32_t& index)
{
    index = UINT32_MAX;
    const scene::TextureInput* inputs[MATERIAL_TEXTURE_COUNT] = {
        &material.baseColorTexture, &material.emissiveTexture,  &material.normalTexture,
        &material.metallicTexture,  &material.roughnessTexture, &material.occlusionTexture,
        &material.opacityTexture,
    };
    for (const scene::TextureInput* input : inputs)
    {
        if (input->image != scene::NO_TEXTURE &&
            (input->image >= m_textures.size() || m_textures[input->image].view == VK_NULL_HANDLE))
        {
            return InitializationResult::failure(std::format("Material {} references a texture not uploaded to the GPU.", material.name));
        }
        if (static_cast<uint32_t>(input->wrapS) >= 4 || static_cast<uint32_t>(input->wrapT) >= 4)
        {
            return InitializationResult::failure(std::format("Material {} has an invalid texture wrap mode.", material.name));
        }
    }
    GpuMaterial gpu{ .cutout = material.opacityThreshold > 0.0f };

    const shared::MaterialParameters parameters = packMaterial(material);
    gpu.parameters = createBuffer(m_context, sizeof(parameters), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
    if (gpu.parameters.buffer == VK_NULL_HANDLE || gpu.parameters.mapped == nullptr)
    {
        destroyBuffer(m_context, gpu.parameters);
        return InitializationResult::failure(std::format("Creating material {}'s parameter buffer failed.", material.name));
    }
    {
        std::memcpy(gpu.parameters.mapped, &parameters, sizeof(parameters));
        const VkResult flushed = vmaFlushAllocation(m_context.allocator, gpu.parameters.allocation, 0, VK_WHOLE_SIZE);
        if (flushed != VK_SUCCESS)
        {
            destroyBuffer(m_context, gpu.parameters);
            return InitializationResult::failure(std::format("Flushing material {}'s parameters failed: {}.", material.name, string_VkResult(flushed)));
        }
    }
    if (auto result = AllocateMaterialSet(gpu.set); !result)
    {
        destroyBuffer(m_context, gpu.parameters);
        return result;
    }

    {
        // Each input's texture and sampler, or white and the repeat sampler when untextured.
        std::array<VkDescriptorImageInfo, MATERIAL_TEXTURE_COUNT> images{};
        for (uint32_t slot = 0; slot < MATERIAL_TEXTURE_COUNT; ++slot)
        {
            const scene::TextureInput& input = *inputs[slot];
            const bool usable = input.image < m_textures.size() &&
                                m_textures[input.image].view != VK_NULL_HANDLE;
            const uint32_t sampler = static_cast<uint32_t>(input.wrapS) * 4 + static_cast<uint32_t>(input.wrapT);
            images[slot] = {
                .sampler     = usable ? m_materialSamplers[sampler] : m_materialSamplers[0],
                .imageView   = usable ? m_textures[input.image].view : m_whiteTexture.view,
                .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            };
        }

        const VkDescriptorBufferInfo bufferInfo{
            .buffer = gpu.parameters.buffer,
            .offset = 0,
            .range  = sizeof(shared::MaterialParameters),
        };
        std::array<VkWriteDescriptorSet, 1 + MATERIAL_TEXTURE_COUNT> writes{};
        writes[0] = {
            .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet          = gpu.set,
            .dstBinding      = 0,
            .descriptorCount = 1,
            .descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .pBufferInfo     = &bufferInfo,
        };
        for (uint32_t slot = 0; slot < MATERIAL_TEXTURE_COUNT; ++slot)
        {
            writes[slot + 1] = {
                .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstSet          = gpu.set,
                .dstBinding      = slot + 1,
                .descriptorCount = 1,
                .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                .pImageInfo      = &images[slot],
            };
        }
        vkUpdateDescriptorSets(m_context.device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
    }
    m_materials.push_back(material);
    m_gpuMaterials.push_back(gpu);
    index = static_cast<uint32_t>(m_materials.size() - 1);
    return InitializationResult::success();
}
```

</details>

`AddTexture`, `DestroyMaterialResources` and `RecordDraws` stay as they are.

**Build here once,** and open `BlenderScene.usdc`. The old shader reads only binding 1, and that is
still the color's picture. So nothing may have changed, and validation must be silent. (In
`MaterialTest.usda` floor and leaf are too dark for now. The draw still carries the default 0.18,
and section 8 stops reading it.)

---

## 8. A first textured shader, and the test scene

The shader's side of set 1 goes into a file of its own, because Chapter 17's shadows will read it as
well:

```glsl
// Shaders/Include/MaterialSet.glsl - Chapter 15. Set 1, as section 7 lays it out. Included,
// never compiled on its own.
#ifndef PF_MATERIAL_SET_GLSL
#define PF_MATERIAL_SET_GLSL

#include "SharedShaderTypes.h"

layout(std140, set = 1, binding = 0) uniform MaterialBlock { MaterialParameters material; };
layout(set = 1, binding = 1) uniform sampler2D baseColorTexture;
layout(set = 1, binding = 2) uniform sampler2D emissiveTexture;
layout(set = 1, binding = 3) uniform sampler2D normalTexture;
layout(set = 1, binding = 4) uniform sampler2D metallicTexture;
layout(set = 1, binding = 5) uniform sampler2D roughnessTexture;
layout(set = 1, binding = 6) uniform sampler2D occlusionTexture;
layout(set = 1, binding = 7) uniform sampler2D opacityTexture;

// UsdUVTexture's output: texel * scale + bias. Colors use .rgb.
vec4 remap(vec4 texel, TextureTransform transform)
{
    return texel * transform.scale + transform.bias;
}

// A scalar input: the remapped texel's connected channel.
float remapScalar(vec4 texel, TextureTransform transform)
{
    return dot(remap(texel, transform), transform.channel);
}

#endif
```

**Write the new `Mesh.frag.glsl`.** It reads two of the seven inputs, the color and the emission.
Part 2 reads the rest. Both follow section 6's formula. The emission is added after the light. The
push constant is not read any more, so it goes out of this shader; the vertex shader keeps it. The
two views stay.

<details>
<summary><code>Mesh.frag.glsl</code>, whole</summary>

```glsl
// Shaders/Scene/Mesh.frag.glsl - Chapter 15, Part 1: the material's textures under Chapter 11's
// Lambert sun. Sections 9 and 11 grow it.
#version 450
#extension GL_GOOGLE_include_directive : require

#include "Color.glsl"        // srgbToLinear (Chapter 08 section 5), for the normals view
#include "FrameBlock.glsl"
#include "MaterialSet.glsl"

layout(location = 0) in vec3 worldPosition;
layout(location = 1) in vec3 worldNormal;
layout(location = 2) in vec2 uv;

layout(location = 0) out vec4 outColor;

layout(constant_id = 0) const uint shadingMode = 0;     // ShadingMode (Chapter 11)

const uint SHADING_LIT       = 0u;
const uint SHADING_NORMALS   = 1u;
const uint SHADING_MIP_LEVEL = 2u;

// A color per mip level: red is level 0, then orange, yellow, green, cyan, blue, violet.
vec3 mipLevelColor(float level)
{
    const vec3 colors[7] = vec3[](vec3(1.0, 0.0, 0.0), vec3(1.0, 0.5, 0.0), vec3(1.0, 1.0, 0.0),
                                  vec3(0.0, 1.0, 0.0), vec3(0.0, 1.0, 1.0), vec3(0.0, 0.0, 1.0),
                                  vec3(0.6, 0.0, 1.0));
    return colors[clamp(int(level + 0.5), 0, 6)];
}

void main()
{
    // Every input: constant * remap(texel) (section 6). Part 1 reads two of the seven.
    vec3 baseColor = material.baseColor.rgb * remap(texture(baseColorTexture, uv), material.baseColorMap).rgb;
    vec3 emissive  = material.emissiveColor.rgb * remap(texture(emissiveTexture, uv), material.emissiveMap).rgb;

    vec3 N = normalize(worldNormal);
    if (!gl_FrontFacing) { N = -N; }   // double-sided meshes light their back (Chapter 11)

    // Chapter 11's Lambert, with the color from set 1 instead of the push constant.
    float diffuse = max(dot(N, -frame.sunDirection.xyz), 0.0);
    vec3  color   = baseColor * (frame.sunColor.rgb * diffuse + frame.ambientColor.rgb) + emissive;

    // The normals view: decoded here, so that after the composite's encode the screen shows n * 0.5 + 0.5.
    if (shadingMode == SHADING_NORMALS)   { color = srgbToLinear(N * 0.5 + 0.5); }
    if (shadingMode == SHADING_MIP_LEVEL) { color = mipLevelColor(textureQueryLod(baseColorTexture, uv).x); }

    outColor = vec4(color, 1.0);
}
```

</details>

### The test scene

`Assets/Scenes/MaterialTest.usda` is written by hand, with section 2's `Checker` as the
pattern. Each thing in it tests something that you can check. Three of them are for Part 1:

| Object | What it tests | What you see |
| --- | --- | --- |
| `Floor` | the levels, anisotropy, `repeat` | 20 by 20 pictures of a checkerboard, on 40 m |
| `GreyBandsPanel` | the color space, `auto`, emission | eight bands of grey |
| `MissingPanel` | a picture that is not there | magenta |

**Work it out:** the picture on `GreyBandsPanel` has eight bands with the bytes 0, 32, 64, 96, 128,
160, 188 and 255. The material is black, and the picture is its emission. Follow the band with 128
from the file to the screen. Which byte arrives? And which one, if the picture had been uploaded as
`UNORM`?

<details>
<summary>Check your answer</summary>

128 arrives. A black surface reflects nothing, so the pixel is the emission alone. The sampler
turns the byte into light, 0.216, and the last step of the frame turns it back into 128.

As `UNORM` it would be read as 0.5 and encoded once more: 188. And 64 would become 137.

</details>

<a id="materials-textures-checkpoint"></a>

### Checkpoint 6: right to the byte

Run `GenerateProjects.bat`, build, and open `MaterialTest.usda` with validation on.

- [ ] The log has one warning, about `Textures/DoesNotExist.png`, and that panel is magenta.
- [ ] Each band of `GreyBandsPanel` has its byte on the screen, give or take 1. A screenshot in any
      paint program shows it.
- [ ] The floor looks as at checkpoint 5, and in "Mip level", too.
- [ ] `BumpsPanel` is a flat grey panel, and `LeafPanel` a green rectangle. Both wait for Part 2.
- [ ] Choose another demo and come back. The scene is there again, and validation stays silent, also
      when you close the program.

---

Next in this chapter: [Part 2 — Surfaces](MaterialsShadingAndTangents.md).
