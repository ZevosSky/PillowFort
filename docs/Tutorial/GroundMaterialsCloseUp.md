# 38 — Ground Materials, page 2: up close

**Chapter 38's pages:** [1. Part 1 — What the ground is made of](38-Ground-Materials.md) · **2. Part 2 — Up
close** · [3. Part 3 — Cliffs and distance](GroundMaterialsSteepAndFar.md) ·
[4. Part 4 — Optional: one tile further on](GroundMaterialsWithoutRows.md).

[Page 1](38-Ground-Materials.md) gave the island a map of six materials and painted it from the air. What you
need from earlier chapters stands in its header. The checkpoints go on counting.

<a id="ground-up-close"></a>

# Part 2 — Up close (sections 5–8)

Press **Meadow** and look at your feet. From the air it was grass. From here it is green paint.

## 5. Six photographs

### What makes a good one

A picture for the ground of a whole island has to be more than pretty:

- **Free to use.** Three of these six are CC0, and three are our own. You may ship them, and
  nobody has to be asked.
- **Without seams.** Its right edge goes on at its left, and its top at its bottom.
- **Without light.** No shadow and no shine is in the picture. Your sun does that, and it
  may stand anywhere.
- **Of a known size.** Then you can lay it down as large as it was.
- **Without a mark.** One pale stone in a corner comes back in every repeat, and from low
  down the copies stand in rows.
- **With heights.** You will need them in section 8.

| Layer | Picture | From | Real size | Its average, in linear light |
| --- | --- | --- | --- | --- |
| Sand | painted by `make_ground.py` | this guide | 6.0 m | (0.345, 0.314, 0.223) |
| Grass | Grass 004 | ambientCG | 1.4 m | (0.127, 0.161, 0.034) |
| Soil | Ground 048 | ambientCG | 1.4 m | (0.105, 0.056, 0.038) |
| Scree | painted by `make_ground.py` | this guide | 5.0 m | (0.198, 0.174, 0.137) |
| Rock | painted by `make_ground.py` | this guide | 8.0 m | (0.271, 0.258, 0.195) |
| Snow | Snow 006 | ambientCG | 2.5 m | (0.575, 0.580, 0.583) |

Two of them are photographs. The other four were made by programs. On photographs of grass,
light and dead patches line up into rows when they repeat, and grass covers four fifths of
the island. And a photograph shows only a small piece of a beach or of a mountain. Sand, scree
and rock are 6, 5 and 8 m wide here, so you see their ripples, stones and cracks from farther
away, and they come back less often. (In this chapter all six are called photographs.)

How the gravel was made is at the end of this page.

They are on the `start` branch, in `Assets/Terrain/Ground/`, one folder for each layer with
three files: `Color.png`, `Normal.png` and `Height.png`. All are 1,024 texels wide.

<details>
<summary>Pictures of your own, and the routine for other people's work</summary>

From ambientCG take the **1K PNG** download, and from Poly Haven the three PNG files. Not
JPG: it is made for looking at, and it leaves blocks of 8 × 8 texels in pictures that are
read as numbers. Of two normal maps take the one with **GL** in its name (green goes up the
picture; Chapter 15, section 10). Rename the three files, and change nothing else.

For every file that somebody else has made, this project does three things:

- In the private repository it goes into Git LFS, by its folder. For these the line in
  `.gitattributes` is

```text
Assets/Terrain/Ground/** filter=lfs diff=lfs merge=lfs -text
```

- It gets a row in the table of `THIRD_PARTY_NOTICES.md`: what it is, where it lies, its
  name, author and site, its licence, and what was changed.
- If the licence wants its text to go with the files, that text lies beside them. CC0 does
  not ask for that. The leaves of Chapter 39 have such a file.

</details>

### Two images of six layers

The colours go into one image with six layers, as the map's two files did. The normals go
into another. `uploadLayers` makes both.

**Work it out:**

1. One of the two has to be `_SRGB`, and the other `_UNORM`. Which is which, and why? (A
   normal that points straight out of the ground is stored as (128, 128, 255).)
2. How much memory does one of them take, with all its mip levels?

<details>
<summary>Check your answers</summary>

1. The colours are `_SRGB`. They are stored as a screen wants them, but light has to be
   added up in linear numbers. The graphics card decodes them when it samples, and also when
   it makes a mip level, so that each level is the average of the *light*. Normals are
   numbers. Decoded like a colour, 128 would be 0.22 and not 0.5, and flat ground would lean
   by 39 degrees (Chapter 15, section 4).
2. 1,024 · 1,024 texels of 4 bytes are 4 MiB, and six layers of it 24. All the smaller
   levels together add a third: 32 MiB.

</details>

### Loading them

`GroundMaterials.h` grows in three places. Public, after `MapView`:

```cpp
    // Section 5: the photographs' side in texels, 0 when they could not be loaded; and what the set points at.
    uint32_t    TextureSize() const { return m_hasTextures ? m_textureSize : 0; }
    VkImageView ColorView() const { return m_colors.view; }
    VkImageView NormalView() const { return m_normals.view; }
    VkSampler   LayerSampler() const { return m_layerSampler; }
```

After `LoadMap`:

```cpp
    void LoadTextures();   // section 5
```

And after the map's members:

```cpp
    // Section 5: the photographs, one layer each: their colours, and their normals.
    std::vector<uint8_t> m_colorTexels;
    std::vector<uint8_t> m_normalTexels;
    uint32_t             m_textureSize = 0;
    bool                 m_hasTextures = false;   // false: one-texel stand-ins, and the far colours up close too
    LayeredImage         m_colors;
    LayeredImage         m_normals;
    VkSampler            m_layerSampler = VK_NULL_HANDLE;
```

**Write it:** `LoadTextures`, after `LoadMap`, with `<string>` included.

- It reads three files for each of the six names, from `Assets/Terrain/Ground/<name>/`
  beside the executable.
- All or nothing. If one file is missing, or not as large as the others, there is one
  warning that names it, and none of them is used. Then each layer is a single texel: middle
  grey, with a normal that points straight up.
- The colours of all six go one after the other into `m_colorTexels`, the normals into
  `m_normalTexels`.
- Read the heights, too, so that you hear of it when one is missing. For now nothing is done
  with them.

<details>
<summary><code>LoadTextures</code></summary>

```cpp
// Section 5: three files for each of the six materials, in Assets/Terrain/Ground/<Name>/, decoded one layer
// after another. All or nothing: if any file is missing or a size differs, one warning, and one-texel
// stand-ins that the terrain never blends.
void GroundMaterials::LoadTextures()
{
    const std::filesystem::path folder = executableDirectory() / "Assets" / "Terrain" / "Ground";
    m_colorTexels.clear();
    m_normalTexels.clear();
    m_textureSize = 0;
    std::string problem;
    for (uint32_t layer = 0; layer < GROUND_LAYERS && problem.empty(); ++layer)
    {
        std::array<usd_import::RgbaImage8, 3> images;   // colour, normal, height
        const std::array<const char*, 3> files{ "Color.png", "Normal.png", "Height.png" };
        for (size_t i = 0; i < files.size() && problem.empty(); ++i)
        {
            const std::filesystem::path file = folder / GROUND_NAMES[layer] / files[i];
            if (auto result = usd_import::ImportRgbaImage8(file, images[i]); !result)
            {
                problem = result.message();
            }
            else if (images[i].width != images[i].height || (m_textureSize != 0 && images[i].width != m_textureSize))
            {
                problem = std::format("{}/{} is {} x {}, not square or not the others' size.", GROUND_NAMES[layer],
                                      files[i], images[i].width, images[i].height);
            }
            else
            {
                m_textureSize = images[i].width;
            }
        }
        if (problem.empty())
        {
            m_colorTexels.insert(m_colorTexels.end(), images[0].texels.begin(), images[0].texels.end());
            m_normalTexels.insert(m_normalTexels.end(), images[1].texels.begin(), images[1].texels.end());
        }
    }
    m_hasTextures = problem.empty();
    if (m_hasTextures)
    {
        Log::info(std::format("Ground textures: {} layers of {} x {}.", GROUND_LAYERS, m_textureSize, m_textureSize).c_str());
        return;
    }
    Log::warning(std::format("No ground textures: {} The ground keeps its flat colours up close.", problem).c_str());
    m_textureSize = 1;
    m_colorTexels.assign(4 * GROUND_LAYERS, 128);   // grey, and a height of one half
    m_normalTexels.clear();
    for (uint32_t layer = 0; layer < GROUND_LAYERS; ++layer)
    {
        m_normalTexels.insert(m_normalTexels.end(), { 128, 128, 255, 255 });   // straight up
    }
}
```

</details>

`Initialize` uploads both images before its last line, and makes the sampler of Chapter 15,
which repeats. That one is in

```cpp
#include "PillowFort/VulkanGraphics/GpuTexture.h"
```

```cpp
    // Section 5: the photographs. Their colours are sRGB, which the GPU decodes when it samples them and
    // when it blits their mip levels; alpha, the height (section 8), stays linear. Normals are data: UNORM.
    LoadTextures();
    if (auto result = uploadLayers(m_context, VK_FORMAT_R8G8B8A8_SRGB, m_textureSize, GROUND_LAYERS,
                                   m_colorTexels.data(), ISLAND_READERS, m_colors);
        !result)
    {
        return result;
    }
    if (auto result = uploadLayers(m_context, VK_FORMAT_R8G8B8A8_UNORM, m_textureSize, GROUND_LAYERS,
                                   m_normalTexels.data(), ISLAND_READERS, m_normals);
        !result)
    {
        return result;
    }
    m_colorTexels  = {};   // the CPU's copies, 48 MB: the GPU holds the photographs now
    m_normalTexels = {};

    // Chapter 15's material sampler: repeating, trilinear, as anisotropic as the device allows up to 16x.
    m_layerSampler = createMaterialSampler(m_context.device, m_context.physicalDevice, scene::TextureWrap::Repeat,
                                           scene::TextureWrap::Repeat);
    if (m_layerSampler == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("vkCreateSampler failed for the ground's photographs.");
    }
```

`Shutdown` has three images to give back now, and a sampler:

```cpp
void GroundMaterials::Shutdown()
{
    const VkDevice device = m_context.device;
    if (device == VK_NULL_HANDLE)
    {
        return;   // Initialize never ran
    }
    vkDestroySampler(device, m_layerSampler, nullptr);   // section 5
    for (LayeredImage* image : { &m_map, &m_colors, &m_normals })
    {
        vkDestroyImageView(device, image->view, nullptr);
        vmaDestroyImage(m_context.allocator, image->image, image->allocation);
    }
    std::vector<uint8_t>{}.swap(m_mapTexels);
    std::vector<uint8_t>{}.swap(m_colorTexels);
    std::vector<uint8_t>{}.swap(m_normalTexels);
    m_mapMetres    = 0.0f;
    m_mapSize      = 0;
    m_hasMap       = false;
    m_map          = {};
    m_textureSize  = 0;
    m_hasTextures  = false;
    m_colors       = {};
    m_normals      = {};
    m_layerSampler = VK_NULL_HANDLE;
    m_context      = {};
}
```

In `CreateIslandSet` a 2 becomes a 4 in three places, and the list of images gets two more lines:

```cpp
    // One image for each binding, in binding order.
    const std::array<VkDescriptorImageInfo, 4> images{ {
        { m_heightmapSampler, m_heightmapView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
        { m_heightmapSampler, m_materials.MapView(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
        { m_materials.LayerSampler(), m_materials.ColorView(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
        { m_materials.LayerSampler(), m_materials.NormalView(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
    } };
```

In `TerrainHeight.glsl` the map's lines become

```glsl
// Chapter 38 section 2: the material map, two layers of three weights, through the heightmap's sampler.
// Section 5: the six photographs, one layer each: colour, with the height in alpha, and normals.
layout(set = 1, binding = 1) uniform sampler2DArray groundMap;
layout(set = 1, binding = 2) uniform sampler2DArray groundColors;
layout(set = 1, binding = 3) uniform sampler2DArray groundNormals;
```

And the panel says what was loaded, after the line about the map:

```cpp
    const uint32_t textureSize = materials.TextureSize();
    if (textureSize > 0) { ImGui::Text("Ground textures  6 x %u x %u", textureSize, textureSize); }
    else                 { ImGui::TextUnformatted("Ground textures  none: flat colours"); }
```

### One of them, everywhere

Before you write anything clever, look at one of them. For now the whole island is a lawn.
In `main`, after the footprint:

```glsl
    // For now (section 5): grass, everywhere. This picture is 1.4 m wide in the world.
    vec3 lawn = texture(groundColors, vec3(worldPosition.xz / 1.4, float(GRASS))).rgb;
```

and on land, after `albedo`:

```glsl
            albedo = lawn;   // for now (section 5)
```

### Checkpoint 8: grass everywhere

Build. The demo starts more slowly from now on, in Debug by up to ten seconds: it reads
eighteen pictures, and makes their mip levels. Then the log says
`Ground textures: 6 layers of 1024 x 1024.`

Go to all five places, and to the viewpoint. At **Cliff**, hold **E** until the second
number of **Position** is about 500, and look level at the face. From its foot you look
along it, and see everything shortened. **Write down everything that is wrong.** There are
at least five things.

<details>
<summary>Compare your list</summary>

| What is wrong | Where you see it best | Put right in |
| --- | --- | --- |
| Everything is grass, also the beach and the rock | **Shore**, **Cliff** | Section 6 |
| It is another green than the island's, more yellow | **Meadow** | Section 6 |
| It is flat. The sun lights no blade more than its neighbour | At your feet | Section 7 |
| The blades are drawn out into long streaks | **Cliff**, from 500 m up | Section 9 |
| It repeats in a fine grid, and from the air there is nothing left of the map | The slope at **Meadow**; the viewpoint | Section 10 |

</details>

If the ground is one flat grey, the photographs were not loaded, and the log names the file.

## 6. Tiling in metres, derivatives before branches, and a tint

### How big a texel is

**Work it out:** the picture of the soil shows 1.4 m of the ground, and is 1,024 texels wide.
The sand's shows 6.0 m. How big is a texel of each when it lies on the ground? In a window of 720 lines a pixel covers 1.6
mm for each metre of distance. From how near do you begin to see single texels?

<details>
<summary>Check your answers</summary>

1.4 mm and 5.9 mm. A pixel is as big as that at 0.9 m and at 3.7 m. Your eyes are about 1.8 m
above the ground. So the soil is good enough to stand on. The sand is a little soft right at
your feet, and sharp from a few steps on. That is the price of its width.

</details>

Each picture is laid down as large as it is in reality. Twice as large, and the ripples of
the sand would be dunes.

### Grids that do not meet

A picture repeats in a square grid. If all six lay straight, their grids would run along the
axes of the world and along the cells of the map, and an eye finds such lines at once. So
each is turned by an angle of its own. In `GroundMaterials.glsl`, after `VARIATION`:

```glsl
// Section 6: how big each photograph is on the ground, in metres: its real size; and how far each is turned,
// in degrees, so that no two grids line up, nor one with the world's axes. Rock is not turned: section 9 lays
// it three ways at once.
const float GROUND_TILE[6] = float[](6.0, 1.4, 1.4, 5.0, 8.0, 2.5);
const float GROUND_TURN[6] = float[](23.0, 61.0, 137.0, 41.0, 0.0, 97.0);
const float MIN_WEIGHT     = 1.0 / 255.0;   // a weight under this is not read: less than the map can store
```

The last line is for later: a weight that is smaller than the map can store is not worth a read.

### A projection

Where in its picture does a pixel lie? Take its place on the ground, turn it, and divide by
the picture's size:

$$ u = \frac{x \cos\theta - z \sin\theta}{\text{tile}}, \qquad v = \frac{x \sin\theta + z \cos\theta}{\text{tile}} $$

You will need more than the `uv`. Which mip level is the right one depends on how fast the
`uv` changes from pixel to pixel. So far `texture()` found that out for itself. From now on
you have to say it, and you will see in a moment why. After `groundVariation`:

```glsl
// Section 6: where a pixel falls in a photograph: its uv, and how much the uv changes to the next pixel across
// and down.
struct Projection
{
    vec2 uv;
    vec2 dx;
    vec2 dy;
};
```

<a id="ch38-projection"></a>

### Attempt CH38-projection: a picture, laid on the ground

```glsl
Projection topProjection(uint layer, vec3 position, vec3 dpx, vec3 dpy);
```

- `position` is the pixel's place in the world. Seen from above, only two of its numbers count.
- `dpx` and `dpy` say how far the ground moves to the next pixel, across and down. `main`
  has both already.
- `GROUND_TURN[layer]` is in degrees, `GROUND_TILE[layer]` in metres.
- GLSL fills a `mat2` by columns: `mat2(a, b, c, d)` has (a, b) as its first.

**Acceptance:** Checkpoint 9. And on paper: rock, which is not turned, at the place (4.0,
7.0, 2.0). Which `uv` is that?

**Transfer:** two pictures of the same size are turned, one by 23 degrees and one by 113. Do
their grids meet?

<details>
<summary>Hint 1: the matrix</summary>

The factors of *x* are the first column: cos θ and sin θ. Those of *z* are the second: −sin
θ and cos θ.

</details>

<details>
<summary>Hint 2: and the two differences?</summary>

A step on the ground becomes a step of the `uv` in the same way as a place becomes a `uv`:
turned, and divided by the size.

</details>

<details>
<summary>Hint 3: the numbers that count</summary>

`position.xz`, `dpx.xz` and `dpy.xz`.

</details>

<details>
<summary>Worked solution: <code>topProjection</code></summary>

```glsl
// Section 6: a layer's photograph laid flat on the ground, turned and at its size. `dpx` and `dpy` are how
// far the ground moves from this pixel to the next across and down, taken before any branch.
Projection topProjection(uint layer, vec3 position, vec3 dpx, vec3 dpy)
{
    float turn     = radians(GROUND_TURN[layer]);
    mat2  rotation = mat2(cos(turn), sin(turn), -sin(turn), cos(turn));   // two columns
    float tile     = GROUND_TILE[layer];
    Projection p;
    p.uv   = rotation * position.xz / tile;
    p.dx   = rotation * dpx.xz / tile;
    p.dy   = rotation * dpy.xz / tile;
    return p;
}
```

On paper: (4.0 / 8.0, 2.0 / 8.0) = (0.5, 0.25). The height does not count.

**The transfer.** They do, everywhere. The difference is 90 degrees, and a square grid that
you turn by 90 degrees is the same grid again. No two of the six angles here differ by 90,
or by nothing.

</details>

### Derivatives before branches

You read the lawn at the top of `main`, outside of every `if`. That was no accident.

**Work it out:** the graphics card finds out how fast a `uv` changes by comparing it with
the `uv` of the pixel beside it. Four pixels, 2 × 2, run together for that (Chapter 15,
section 5). Now put the read inside `if (w[SAND] > 0.0)`. One of the four has sand, and its
neighbour has none. What does the card compare with?

<details>
<summary>Check your answer</summary>

With nothing. The neighbour never worked out a `uv` there. So the result is undefined. The
picture may be read from a wrong mip level, and along every border between two materials
runs a seam of blur. On some graphics cards. On others you see nothing at all, and believe
that everything is fine.

</details>

> **Jump:** until now the graphics card chose the mip level. From here on nearly every read
> stands inside an `if`, and you hand it what it needs for the choice. The two differences
> are taken once, at the top of `main`, where all four pixels still run together. You have
> them already: they are `dpx` and `dpy`. A projection turns them into differences of the
> `uv`, and `textureGrad` reads with those. It is allowed anywhere.

**Write it,** after `topProjection`: one read of one layer.

```glsl
vec4 readColor(sampler2DArray colors, uint layer, Projection p);
```

<details>
<summary><code>readColor</code></summary>

```glsl
// Section 6: one read of a layer's photograph: its color, linear, and in alpha its height (section 8). With
// the gradients passed in, it is legal in any branch.
vec4 readColor(sampler2DArray colors, uint layer, Projection p)
{
    return textureGrad(colors, vec3(p.uv, float(layer)), p.dx, p.dy);
}
```

</details>

<details>
<summary>Two places where <code>texture()</code> after an <code>if</code> does no harm</summary>

`lightAt` reads the sky's light with `texture()`, inside the part for the land. That cube
has a single level, so there is nothing to choose.

And a `discard` is not such an `if` here. The shaders are compiled for Vulkan 1.3, where it
becomes a *demote*: the pixel is not written, but it keeps running as a helper for its three
neighbours (Chapter 15, section 11). So derivatives below a `discard` stay defined. Only the
older form, which stops the pixel, would spoil them.

</details>

### All six, by weight

**Write it:** `groundDetail`, the last function of the include. It says what the photographs
show at a pixel.

```glsl
vec3 groundDetail(sampler2DArray colors, float w[6], vec3 position, vec3 dpx, vec3 dpy);
```

- A first loop reads the colour of every material whose weight is above `MIN_WEIGHT`, once,
  and keeps it in an array.
- A second loop adds them up by their shares. For now a share is the weight:
  `float b[6] = w;`. In section 8 something will come between the two loops.

<details>
<summary><code>groundDetail</code>, for now</summary>

```glsl
// Section 6: what the photographs show at a pixel: each material's color, by its weight.
vec3 groundDetail(sampler2DArray colors, float w[6], vec3 position, vec3 dpx, vec3 dpy)
{
    // Section 6: every material with a weight, its color read once.
    vec4 color[6];
    for (uint i = 0u; i < 6u; ++i)
    {
        color[i] = vec4(0.0);
        if (w[i] > MIN_WEIGHT)
        {
            color[i] = readColor(colors, i, topProjection(i, position, dpx, dpy));
        }
    }

    // The share each material shows: its weight, for now (section 8).
    float b[6] = w;

    vec3 albedo = vec3(0.0);
    for (uint i = 0u; i < 6u; ++i)
    {
        if (b[i] > MIN_WEIGHT)
        {
            albedo += b[i] * color[i].rgb;
        }
    }
    return albedo;
}
```

</details>

In `main`, take the two lines with the lawn out again. After the footprint comes how much of
the photographs one sees. For now it is all of them, while a switch is on:

```glsl
    // Section 6: how much of the photographs shows here: all of it, while the switch is on.
    float near = (terrain.flags & TERRAIN_GROUND_DETAIL) != 0u ? 1.0 : 0.0;
```

On land, after `albedo`:

```glsl
            // Section 6: the photographs, while any of them shows.
            if (near > 0.0)
            {
                albedo = mix(albedo, groundDetail(groundColors, w, worldPosition, dpx, dpy) * variation, near);
            }
```

And the floor below shallow water is sand from close by, too. In the water's part, after
`seaFloor` got its colour:

```glsl
            if (near > 0.0)
            {
                vec3 sand = readColor(groundColors, SAND, topProjection(SAND, worldPosition, dpx, dpy)).rgb;
                seaFloor  = mix(seaFloor, sand * variation, near);
            }
```

The switch is the third of its kind. In `HorizonTypes.h`, `TerrainSettings` and on the
panel, each after "Show materials":

```c
#define TERRAIN_GROUND_DETAIL   128u   /* Chapter 38 section 2: the photographs are loaded, and shown up close */
```

```cpp
    bool groundDetail    = true;    // section 6: off, the far colours up close too
```

```cpp
    ImGui::Checkbox("Detail up close", &m_terrainSettings.groundDetail);
```

In `Record`, the first two lines of the ground become

```cpp
    // Chapter 38 section 2: the map is read while it was loaded and the panel says so; the photographs, while
    // they were loaded too.
    const bool ground = m_materials.MapSize() > 0 && settings.groundMaterials;
    const bool detail = ground && m_materials.TextureSize() > 0 && settings.groundDetail;
```

and after the line with `showMaterials` comes

```cpp
    if (detail)                  { flags |= TERRAIN_GROUND_DETAIL; }
```

### Checkpoint 9: grain under your feet

- [ ] **Meadow**: the grass has a grain, clearest at the bottom of the window.
- [ ] **Shore**, straight above the water's edge: the grains of sand run on under the water,
      without a seam.
- [ ] Untick **Detail up close**, and tick it again.
- [ ] **What is wrong now?** Look closely at the sand. Look at the slope at **Meadow**,
      where rock and grass meet. And go to the viewpoint, and use the switch there.

<details>
<summary>Check your answers</summary>

- The ripples in the sand are only painted. No sun lights them. (Section 7.)
- Where rock and grass meet, one photograph shines through the other, over many metres. (Section 8.)
- From the viewpoint the whole island changes its colour with the switch. The meadows get
  more yellow, the streams redder, the rock paler.

</details>

### Tinted to the island

Why does the island change its colour? From far away a photograph is nothing but its
average, and that is its own and not the island's. So give each photograph the average that
you want. Multiply every texel by a number, one for red, one for green and one for blue. The
contrast stays, and the average moves.

**Work it out:** the grass has the average (0.127, 0.161, 0.034), and the island's grass is
(0.08, 0.15, 0.04). By what do you multiply?

<details>
<summary>Check your answer</summary>

By the target divided by the average: (0.63, 0.93, 1.18). A good deal less red, and a little
more blue. That takes the yellow away.

</details>

<a id="ch38-close-up-detail-with-correct-data-spaces"></a>

### Attempt CH38-close-up-detail-with-correct-data-spaces: a photograph in the island's colour

`GroundMaterials.cpp`, at file scope, after `uploadLayers`:

```cpp
static void tintLayer(const char* name, glm::vec3 target, std::vector<uint8_t>& color);
```

- `color` has four bytes for each texel. Red, green and blue are encoded for a screen. Leave
  the fourth alone.
- It is an average of light. In which numbers do you have to add up, in the stored ones or
  in the decoded ones? And in which do you multiply?
- `pf::scene::srgbToLinear` and `linearToSrgb` are in `"PillowFort/Scene/ColorSpace.h"`. You
  have three million bytes to decode, but only 256 different ones.
- Nothing is brighter than white.
- Write both averages to the log, before and after.

**Acceptance:** Checkpoint 10. In each of the six lines the second average is the material's
colour from `HorizonTypes.h`, to within 0.002.

**Transfer:** you find a better picture of grass, a much darker one, and put it into the
folder. What changes from the viewpoint? And what do you have to change in the shader?

<details>
<summary>Hint 1: which numbers?</summary>

The decoded ones, for both. The average of the light of two texels is not what you get when
you average their bytes and decode that.

</details>

<details>
<summary>Hint 2: a table, and a careful sum</summary>

Decode all 256 bytes once, into an array. And add up in `double`: a `float` that has reached
half a million has lost the last digits of what you add to it.

</details>

<details>
<summary>Hint 3: the way back</summary>

Multiply, cut off at 1, encode, times 255, plus a half for rounding.

</details>

<details>
<summary>Worked solution: <code>tintLayer</code></summary>

```cpp
// File scope, above the namespace block. Section 6: one photograph's colour, tinted so that its average, in
// linear light, is `target`: every texel's channel times target / mean, which moves the average and keeps the
// contrast; then back to sRGB, rounded, and clamped at white. What it did goes to the log.
static void tintLayer(const char* name, glm::vec3 target, std::vector<uint8_t>& color)
{
    // Every 8-bit sRGB value, decoded once (Chapter 08 section 4).
    std::array<float, 256> linear{};
    for (uint32_t value = 0; value < 256; ++value)
    {
        linear[value] = pf::scene::srgbToLinear(static_cast<float>(value) / 255.0f);
    }
    const size_t texels = color.size() / 4;
    auto mean = [&]() {
        glm::dvec3 sum(0.0);
        for (size_t i = 0; i < texels; ++i)
        {
            sum += glm::dvec3(linear[color[4 * i]], linear[color[4 * i + 1]], linear[color[4 * i + 2]]);
        }
        return glm::vec3(sum / static_cast<double>(texels));
    };

    const glm::vec3 before = mean();
    const glm::vec3 gain   = target / before;
    for (size_t i = 0; i < texels; ++i)
    {
        for (size_t channel = 0; channel < 3; ++channel)
        {
            const float tinted = std::min(linear[color[4 * i + channel]] * gain[static_cast<glm::length_t>(channel)], 1.0f);
            color[4 * i + channel] = static_cast<uint8_t>(pf::scene::linearToSrgb(tinted) * 255.0f + 0.5f);
        }
    }
    const glm::vec3 after = mean();
    Log::info(std::format("{}: mean ({:.3f}, {:.3f}, {:.3f}) tinted to ({:.3f}, {:.3f}, {:.3f})", name, before.r,
                          before.g, before.b, after.r, after.g, after.b).c_str());
}
```

**The transfer.** From the viewpoint nothing changes, because its average is moved to the
same green as before. In the shader you change its size in `GROUND_TILE`, if the new picture
shows more or less than 1.4 m, and nothing else.

</details>

The six targets are the island's colours, in the order of the layers. In the namespace,
after `MAP_FILES`:

```cpp
// Section 6: what each photograph is tinted to average: its material's colour from afar (section 3).
constexpr std::array<glm::vec4, GROUND_LAYERS> GROUND_COLORS{ GROUND_SAND_COLOR, GROUND_GRASS_COLOR, GROUND_SOIL_COLOR,
                                                              GROUND_SCREE_COLOR, GROUND_ROCK_COLOR, GROUND_SNOW_COLOR };
```

And `LoadTextures` tints each layer before its colours join the others:

```cpp
            tintLayer(GROUND_NAMES[layer], glm::vec3(GROUND_COLORS[layer]), images[0].texels);   // section 6
```

### Checkpoint 10: the island's own colours again

- [ ] The log has six new lines. Compare each second average with `HorizonTypes.h`.
- [ ] From the viewpoint you see no difference when you use **Detail up close**.
- [ ] **Meadow** and **Shore** have the same grain as before. Only the hue has moved.

<details>
<summary>What the log says</summary>

```text
Sand: mean (0.345, 0.314, 0.223) tinted to (0.449, 0.400, 0.280)
Grass: mean (0.127, 0.161, 0.034) tinted to (0.080, 0.150, 0.040)
Soil: mean (0.105, 0.056, 0.038) tinted to (0.100, 0.070, 0.040)
Scree: mean (0.198, 0.174, 0.137) tinted to (0.230, 0.220, 0.200)
Rock: mean (0.271, 0.258, 0.195) tinted to (0.210, 0.195, 0.170)
Snow: mean (0.575, 0.580, 0.583) tinted to (0.800, 0.820, 0.850)
```

</details>

## 7. Bumps without tangents

### A direction to begin with

A normal map has directions of its own. *x* is the way in which *u* grows, *y* goes up the
picture, and *z* comes out of the ground. To light it, you have to know where these three
point in the world. A mesh has tangents for that (Chapter 15, section 10). The ground has
none. But it has projections, and a projection knows which way its *u* grows.

**Work it out:** *u* = (*x* cos θ − *z* sin θ) / tile. In which direction in the world does
*u* grow fastest?

<details>
<summary>Check your answer</summary>

In the direction (cos θ, 0, −sin θ). These are the numbers in front of *x*, *y* and *z*. The
height is not in the formula, so the middle one is 0.

</details>

So `Projection` gets one more member:

```glsl
    vec3 axis;   // section 7: the direction in the world in which u grows
```

and `topProjection` fills it, after `p.dy`:

```glsl
    p.axis = vec3(rotation[0].x, 0.0, rotation[1].x);   // u = this . (x, y, z), up to the tile
```

(`rotation[1].x` is the second column's first number, and that is −sin θ.) On a slope this
direction does not lie on the ground: it is level, and the ground is not. You have met that
problem with the tangents of a mesh.

<a id="ch38-bumps"></a>

### Attempt CH38-bumps: from the picture into the world

```glsl
vec3 bumped(vec3 N, vec3 axis, vec3 n);
```

- `N` is the ground's normal, and `axis` comes from the projection.
- `n` is the normal out of the picture: *x* along *u*, *y* up the picture, *z* out of the ground.
- You get back the same direction in the world, with the length 1.
- You need three directions at right angles: one along the ground in the way of `axis`, one
  up the picture, and `N`. For the second one there are two choices, and one of them is
  wrong. *v* grows *down* the picture.
- It goes after `readColor`.

**Acceptance:** Checkpoint 11, with a shape whose light you can predict. And on paper: a
slope has the normal (0.6, 0.8, 0), and the axis is (1, 0, 0). Which direction along the
ground do you get? Does it really lie on the slope?

**Transfer:** somebody gives you a normal map in which green goes *down* the picture, as
DirectX has it. What would the ground look like, and where would you repair it?

<details>
<summary>Hint 1: along the ground</summary>

Take away from `axis` the part that points along `N`, and normalize the rest. That is
Gram-Schmidt, as for the tangents of Chapter 15.

</details>

<details>
<summary>Hint 2: up the picture</summary>

It is `cross(N, T)` or `cross(T, N)`. Try it on flat ground: `N` is +*y*, and let `T` be
+*x*. Then *v* grows with +*z*. Which of the two gives you −*z*?

</details>

<details>
<summary>Hint 3: put together</summary>

`T * n.x + B * n.y + N * n.z`, normalized.

</details>

<details>
<summary>Worked solution: <code>bumped</code></summary>

```glsl
// Section 7: Chapter 15 section 10's Gram-Schmidt with a world axis in place of a mesh's tangent: T, the axis
// made perpendicular to N; B, perpendicular to both, pointing up the image; and n from that space to the
// world's.
vec3 bumped(vec3 N, vec3 axis, vec3 n)
{
    vec3 T = normalize(axis - N * dot(N, axis));
    vec3 B = cross(N, T);
    return normalize(T * n.x + B * n.y + N * n.z);
}
```

On paper: **N** · **a** = 0.6, and **a** − 0.6 **N** = (0.64, −0.48, 0). Its length is 0.8,
so T = (0.8, −0.6, 0). T · **N** = 0.48 − 0.48 = 0: it lies on the slope and runs straight
down.

**The transfer.** Every bump would be lit from the wrong side, but only in one of the two
directions. Ripples would turn into grooves. Negate `n.y` where you read the picture, or
turn green round when you load it. Leave `bumped` alone, because it is right.

</details>

### First a shape that you know

Is the light on the right side of a blade of grass? Nobody can tell from a photograph of
grass. So begin with a shape whose answer you know: a dome in every tile. For now,
`readNormal` does not read at all. It goes after `bumped`:

```glsl
// For now (section 7): a dome in every tile, in place of the photograph's normal.
vec3 readNormal(sampler2DArray normals, uint layer, Projection p)
{
    vec2 f = fract(p.uv) - 0.5;   // the place in the tile, from -0.5 to 0.5
    return normalize(vec3(2.0 * f.x, -2.0 * f.y, 1.0));
}
```

And let `readColor` begin with this line, for now:

```glsl
    return vec4(0.5);   // for now (section 7): grey, so that only the light shows
```

`groundDetail` has two things to give back from here on. Above it:

```glsl
// Section 6: what the photographs show at a pixel: its albedo, and (section 7) its normal.
struct GroundSurface
{
    vec3 albedo;
    vec3 normal;
};
```

It also needs the normals and the ground's own normal:

```glsl
GroundSurface groundDetail(sampler2DArray colors, sampler2DArray normals, float w[6], vec3 position, vec3 N,
                           vec3 dpx, vec3 dpy)
```

**Write it:** the second loop adds up the normals as well, by the same shares. Think of the
length of the sum.

<details>
<summary>The second loop</summary>

It takes the place of everything after `float b[6] = w;`.

```glsl
    // Section 6: the colors by their shares. Section 7: and the normals, read only where they show.
    GroundSurface surface = GroundSurface(vec3(0.0), vec3(0.0));
    for (uint i = 0u; i < 6u; ++i)
    {
        if (b[i] > MIN_WEIGHT)
        {
            surface.albedo += b[i] * color[i].rgb;
            Projection p = topProjection(i, position, dpx, dpy);
            surface.normal += b[i] * bumped(N, p.axis, readNormal(normals, i, p));
        }
    }
    surface.normal = normalize(surface.normal);
    return surface;
```

An average of directions is shorter than 1, so it is normalized at the end.

</details>

In `main`, everything from `albedo` to the end of the land's part becomes

```glsl
            vec3  albedo    = groundFarColor(w) * variation;
            vec3  shading   = N;

            // Section 6: the photographs, while any of them shows; section 7: their normals.
            if (near > 0.0)
            {
                GroundSurface surface = groundDetail(groundColors, groundNormals, w, worldPosition, N, dpx, dpy);
                albedo  = mix(albedo, surface.albedo * variation, near);
                shading = normalize(mix(N, surface.normal, near));
            }
            color = albedo * lightAt(shading, sunLit);
```

The *shadow* keeps the ground's own normal, `N`. `sunShadow` moves its place a little along
the normal (Chapter 17, section 9), and with a bumpy one it would move in every direction.
You would see acne.

### Checkpoint 11: domes

Press **Meadow**, and look to the left and up until you see the sun. Press **Meadow** again.
Hold the right mouse button and drag down until you look straight at the ground. The sun is
at the upper left then, beyond the edge of the window. **Predict:** which side of a dome is
bright?

<details>
<summary>What you see</summary>

Rows of grey domes, 1.4 m wide, all of them brightest at the upper left and darkest at the
lower right. (The rows stand straight in the window, although the grass is turned by 61
degrees. You are turned as well, by 150, and 150 − 61 is nearly a right angle.)

If they are brightest at the upper *right*, your direction up the picture points down. If it
is the lower right, both of your directions along the ground are wrong.

</details>

- [ ] Now press **Cliff**, rise to 500 m again, and look level at the face. The domes on it
      are drawn out, four times as high as they are wide. Remember them for section 9.

### Checkpoint 12: ripples, clods and stones

Now the photographs' own normals. Take the grey line out of `readColor`, and write the real
`readNormal`. A byte goes from 0 to 1, and a direction from −1 to 1.

<details>
<summary><code>readNormal</code></summary>

```glsl
// Section 7: one read of a layer's normal, in the tangent space of its projection: x along u, y up the image,
// z out of the ground (OpenGL's convention, green up).
vec3 readNormal(sampler2DArray normals, uint layer, Projection p)
{
    return textureGrad(normals, vec3(p.uv, float(layer)), p.dx, p.dy).xyz * 2.0 - 1.0;
}
```

</details>

- [ ] **Shore**: ripples stand out of the sand, bright on the side of the sun. At the
      water's edge they end, although the sand goes on. **Why?**
- [ ] **Stream**: the soil lies in clods, and the grass is a tangle.
- [ ] **Cliff**: the scree at your feet is made of stones.

<details>
<summary>Check your answer</summary>

`main` gives the floor under the water the *colour* of the sand's photograph, with
`readColor`, and no normal. So the floor is lit as if it were flat.

</details>

## 8. Where two layers meet

Press **Meadow**, and fly to the place where the rock comes down into the grass. Over many
metres you see both at once, one printed over the other. A real slope does not look like
that. There the grass grows in the low places between the stones, and the stones stand out
of it. At every point there is one *or* the other.

And you have six pictures left that nobody has used.

### A contest

At each pixel, every material gets a **key**: the height of its own picture there, less a
half, plus its weight from the map. The highest key wins the pixel. Whoever comes within 0.2
of it gets a share as well, the larger the nearer, so that the borders are not cut with a
knife.

**Work it out:** sand and rock meet. At one pixel the sand's picture has the height 0.2 and
the rock's 0.8. Who is seen where both have the weight 0.5? And who is seen where the sand
has 0.8 and the rock 0.2?

<details>
<summary>Check your answers</summary>

With 0.5 each, the keys are 0.2 and 0.8. The sand is far more than 0.2 behind, so the rock
is alone. With 0.8 and 0.2 both keys are 0.5, and they share the pixel in halves.

So where the sand gets more and more, the rock sinks into it. Its highest points are the last to go.

</details>

![A cross-section across a border where the sand's weight rises from 0 to 1 and the rock's falls from 1 to 0. Each layer's key is its photograph's height, centred on 0, plus its weight; the layers whose keys stand within HEIGHT_DEPTH, 0.2, of the highest share the pixel. Below, what the pixels show: the rock's stones stand out of the sand past the middle, and the sand fills the gaps between them before it, where section 6's cross-fade prints one over the other at a fraction of each.](images/height-blend-across-a-border.svg)

<a id="ch38-height-blend"></a>

### Attempt CH38-height-blend: the higher one shows

`GroundMaterials.glsl`, above `GroundSurface`:

```glsl
void heightBlend(vec4 color[6], inout float b[6]);
```

- `color[i].a` is the height of material *i* at this pixel.
- `b` comes in as the six weights and goes out as the six shares. They add up to 1.
- A material whose weight is not above `MIN_WEIGHT` does not take part, however high its
  picture is. Its colour was not even read.
- A share is as large as the key is above the line, 0.2 below the highest one, and then all
  are divided by their sum. After `MIN_WEIGHT`:

```glsl
// Section 8: how far below the highest layer another may stand and still show, in heights of a photograph.
const float HEIGHT_DEPTH = 0.2;
```

**Acceptance:** Checkpoint 13.

**Transfer:** can the sum be 0, so that you divide by nothing? And what is seen at a pixel
where one material has the weight 1?

<details>
<summary>Hint 1: how many loops?</summary>

Three. The first finds the highest key, the second works out the shares and their sum, and
the third divides.

</details>

<details>
<summary>Hint 2: how does somebody not take part?</summary>

With a key that is so low that it never comes near: −1,000,000,000.

</details>

<details>
<summary>Hint 3: the share</summary>

`max(key[i] - highest + HEIGHT_DEPTH, 0.0)`.

</details>

<details>
<summary>Worked solution: <code>heightBlend</code></summary>

```glsl
// Section 8: where two materials meet, the one standing higher in its photograph shows. A layer's key is its
// height, centred on 0, plus its weight; the layers within HEIGHT_DEPTH of the highest key share the pixel,
// each by how far above that line it stands. `b` comes in as the weights and leaves as the shares.
void heightBlend(vec4 color[6], inout float b[6])
{
    float key[6];
    float highest = -1.0e9;
    for (uint i = 0u; i < 6u; ++i)
    {
        key[i]  = b[i] > MIN_WEIGHT ? (color[i].a - 0.5) + b[i] : -1.0e9;
        highest = max(highest, key[i]);
    }
    float sum = 0.0;
    for (uint i = 0u; i < 6u; ++i)
    {
        b[i] = max(key[i] - highest + HEIGHT_DEPTH, 0.0);
        sum += b[i];
    }
    for (uint i = 0u; i < 6u; ++i)
    {
        b[i] /= sum;   // at least HEIGHT_DEPTH: the highest layer's own share
    }
}
```

**The transfer.** It cannot. The winner is 0.2 above the line, whatever the others do. And
with the weight 1 a material is alone, because nobody else takes part.

</details>

In `groundDetail` it stands between the two loops:

```glsl
    // Section 8: the shares the photographs show, from their heights.
    float b[6] = w;
    heightBlend(color, b);
```

Now only those normals are read whose material is seen, and that is usually one.

**And where do the heights come from?** An `_SRGB` image decodes red, green and blue, and
leaves alpha as it is. So the height can travel there. It costs no image, and no read of its
own. In `LoadTextures`, after `tintLayer`, for now:

```cpp
            // For now (section 8): the height as it was published, in the colour's alpha.
            for (size_t i = 0; i < images[0].texels.size(); i += 4) { images[0].texels[i + 3] = images[2].texels[i]; }
```

### Checkpoint 13: borders that look like borders, and an unfair winner

- [ ] **Meadow**: the rock comes down in clumps now, with single stones in the grass before
      it and patches of grass inside.
- [ ] **Stream**: the panel says 62 % grass and 38 % soil. How much of the ground at your
      feet is brown?
- [ ] **Who wins too often?** These are the average heights of the six pictures: sand 0.53,
      grass 0.34, soil 0.57, scree 0.40, rock 0.53, snow 0.65.

<details>
<summary>Check your answers</summary>

About half of it is brown, more than the map says. The soil's picture is higher than the
grass's by 0.23, on average, everywhere. That has nothing to do with the island. Somebody
made these pictures one by one, and each has a scale of its own. Where grass and soil have
the same weight, the soil gets five sixths of the ground. Grass loses against every one of
the others.

</details>

### Fair heights

Give all six the same scale. The average goes to 0.5. And they are stretched, so that all
spread over the same range. But which range? The lowest and the highest texel will not do,
because one deep hole would decide for the whole picture. Take the height that one texel in
a hundred is below, *h*₁, and the one that one in a hundred is above, *h*₉₉:

$$ h' = 0.5 + \frac{h - \bar h}{h_{99} - h_{1}} $$

and cut it off at 0 and 1.

**Work it out:** for the sand *h*₁ is 0.24, *h*₉₉ is 0.74, and the average is 0.53. What
becomes of 0.74?

<details>
<summary>Check your answer</summary>

0.5 + 0.21 / 0.50 = 0.92.

</details>

**Write it,** after `tintLayer`:

```cpp
static void stretchHeight(const char* name, const std::vector<uint8_t>& height, std::vector<uint8_t>& color);
```

- `height` has four bytes for each texel, too. It is grey, so red is enough.
- The result goes into the fourth byte of `color`.
- For the two limits, count how often each of the 256 values occurs. Then go up from 0 until
  you have passed one in a hundred.

<details>
<summary><code>stretchHeight</code></summary>

```cpp
// File scope, above the namespace block. Section 8: one photograph's height, stretched so that its own 1st to
// 99th percentiles span 1 and centred on its mean at 0.5, written into the colour's alpha. What it did goes
// to the log.
static void stretchHeight(const char* name, const std::vector<uint8_t>& height, std::vector<uint8_t>& color)
{
    // The percentiles, from a histogram of the height's 256 values (grey, so red is enough).
    const size_t texels = height.size() / 4;
    std::array<size_t, 256> histogram{};
    double sum = 0.0;
    for (size_t i = 0; i < texels; ++i)
    {
        ++histogram[height[4 * i]];
        sum += height[4 * i];
    }
    auto percentile = [&](double fraction) {
        size_t seen = 0;
        for (uint32_t value = 0; value < 256; ++value)
        {
            seen += histogram[value];
            if (static_cast<double>(seen) >= fraction * static_cast<double>(texels)) { return static_cast<float>(value); }
        }
        return 255.0f;
    };
    const float low    = percentile(0.01);
    const float high   = percentile(0.99);
    const float middle = static_cast<float>(sum / static_cast<double>(texels));
    const float span   = std::max(high - low, 1.0f);
    for (size_t i = 0; i < texels; ++i)
    {
        const float stretched = std::clamp(0.5f + (static_cast<float>(height[4 * i]) - middle) / span, 0.0f, 1.0f);
        color[4 * i + 3] = static_cast<uint8_t>(stretched * 255.0f + 0.5f);
    }
    Log::info(std::format("{}: height {:.2f} to {:.2f}, mean {:.2f}, stretched", name, low / 255.0f, high / 255.0f,
                          middle / 255.0f).c_str());
}
```

</details>

It takes the place of the two lines that were there for now:

```cpp
            stretchHeight(GROUND_NAMES[layer], images[2].texels, images[0].texels);              // section 8
```

<a id="ground-up-close-checkpoint"></a>

### Checkpoint 14: the stream back in its bed

- [ ] The log has a line for each picture. Compare the first with the numbers above:

  ```text
  Sand: height 0.24 to 0.74, mean 0.53, stretched
  ```

- [ ] **Stream**: the soil goes back into the bed of the stream. At your feet about a
      quarter of the ground is still brown.
- [ ] **Meadow**, on your right:

![The Meadow view from 25 m up: grass rolls away toward wooded hills, and on the right a pale, stony slope comes down into it. The slope's lower edge is ragged, with tongues and patches of grass inside the stone and flecks of stone in the grass, not a smooth fade from one to the other.](images/38-meadow-height-blend.jpg)

This is the finished program, so its trees and the two bushes come from later chapters. Your
trees are still those of Chapter 37. But the lower edge of the rock should look the same,
with tongues of grass in the stone and flecks of stone in the grass.

<details>
<summary><code>groundDetail</code> and <code>main</code>, whole, to compare with yours</summary>

```glsl
GroundSurface groundDetail(sampler2DArray colors, sampler2DArray normals, float w[6], vec3 position, vec3 N,
                           vec3 dpx, vec3 dpy)
{
    // Section 6: every material with a weight, its color read once.
    vec4 color[6];
    for (uint i = 0u; i < 6u; ++i)
    {
        color[i] = vec4(0.0);
        if (w[i] > MIN_WEIGHT)
        {
            color[i] = readColor(colors, i, topProjection(i, position, dpx, dpy));
        }
    }

    // Section 8: the shares the photographs show, from their heights.
    float b[6] = w;
    heightBlend(color, b);

    // Section 6: the colors by their shares. Section 7: and the normals, read only where they show.
    GroundSurface surface = GroundSurface(vec3(0.0), vec3(0.0));
    for (uint i = 0u; i < 6u; ++i)
    {
        if (b[i] > MIN_WEIGHT)
        {
            surface.albedo += b[i] * color[i].rgb;
            Projection p = topProjection(i, position, dpx, dpy);
            surface.normal += b[i] * bumped(N, p.axis, readNormal(normals, i, p));
        }
    }
    surface.normal = normalize(surface.normal);
    return surface;
}
```

```glsl
void main()
{
    vec3  toEye = frame.cameraPosition.xyz - worldPosition;
    float range = length(toEye);
    vec3  V     = toEye / range;

    // Chapter 38 section 2: what the ground is made of here. The push constant's flag is the same for every
    // pixel, so the map's implicit derivatives are fine inside the test.
    bool  ground = (terrain.flags & TERRAIN_GROUND) != 0u;
    float w[6];
    if (ground)
    {
        groundWeights(groundMap, groundMapUv(worldPosition.xz, terrain.heightmap.x), w);
    }

    // Chapter 38 section 3: how far the ground moves from this pixel to the next across and down, and so how
    // much ground one pixel covers, in metres. Section 6: taken here, before any branch, while every pixel of
    // the quad still runs, so that every read below may sit in a branch.
    vec3  dpx       = dFdx(worldPosition);
    vec3  dpy       = dFdy(worldPosition);
    float footprint = max(length(dpx), length(dpy));

    // Section 6: how much of the photographs shows here: all of it, while the switch is on.
    float near = (terrain.flags & TERRAIN_GROUND_DETAIL) != 0u ? 1.0 : 0.0;

    // Chapter 36 section 4: the ground, lit; its section 10: or water, where the ground is below sea level.
    // Chapter 37 section 8: the sun's light in the objects' shadows (Chapter 17), out to the shadows' distance.
    float viewDepth = -(frame.view * vec4(worldPosition, 1.0)).z;
    vec3  color;
    if (groundHeight < 0.0)
    {
        // Chapter 38 section 3: under shallow water, what the map says is there; section 6: up close, the
        // sand's photograph. Deeper, Chapter 36's sand, which no one can see by then.
        vec3 seaFloor = groundAlbedo(0.0, 1.0);
        if (ground && -groundHeight < FLOOR_DEPTH)
        {
            float variation = groundVariation(worldPosition.xz, footprint);
            seaFloor = groundFarColor(w) * variation;
            if (near > 0.0)
            {
                vec3 sand = readColor(groundColors, SAND, topProjection(SAND, worldPosition, dpx, dpy)).rgb;
                seaFloor  = mix(seaFloor, sand * variation, near);
            }
        }
        color = waterColor(-groundHeight, V, sunShadow(worldPosition, vec3(0.0, 1.0, 0.0), viewDepth), seaFloor);
    }
    else
    {
        vec3  N      = normalize(vertexNormal);
        float sunLit = sunShadow(worldPosition, N, viewDepth);   // the ground's own N: a bumpy one gives acne
        if (!ground)
        {
            color = groundAlbedo(groundHeight, N.y) * lightAt(N, sunLit);
        }
        else
        {
            // Chapter 38 section 3: the map's weights, rock wherever this pixel is steep, and the color from afar.
            addSteepRock(w, N.y);
            float variation = groundVariation(worldPosition.xz, footprint);
            vec3  albedo    = groundFarColor(w) * variation;
            vec3  shading   = N;

            // Section 6: the photographs, while any of them shows; section 7: their normals.
            if (near > 0.0)
            {
                GroundSurface surface = groundDetail(groundColors, groundNormals, w, worldPosition, N, dpx, dpy);
                albedo  = mix(albedo, surface.albedo * variation, near);
                shading = normalize(mix(N, surface.normal, near));
            }
            color = albedo * lightAt(shading, sunLit);
        }
    }

    // Chapter 36 section 11: haze. Far ground fades into the sky behind it: the fraction left after `range`
    // metres is exp(-range / hazeDistance), as Chapter 30's sea fades (its section 10), at tens of kilometres.
    // The debug views below come after it, so their colors reach the horizon unhazed.
    color = hazed(color, V, range, (terrain.flags & TERRAIN_SKY) != 0u, terrain.sky);

    // Chapter 38 section 2: the map's weights on the land, as false colors.
    if ((terrain.flags & TERRAIN_SHOW_MATERIALS) != 0u && ground && groundHeight >= 0.0)
    {
        color = groundFalseColor(w);
    }

    // Chapter 37 section 6: the forest's density, as dark green.
    if ((terrain.flags & TERRAIN_SHOW_FOREST) != 0u)
    {
        color = mix(color, vec3(0.0, 0.3, 0.0), 0.8 * forest);
    }

    // Section 2: the debug view, a color per ring.
    if ((terrain.flags & TERRAIN_SHOW_RINGS) != 0u)
    {
        color = mix(color, RING_COLORS[ring % 6u] * 0.5, 0.6);
    }
    // Section 1: dark lines along every cell edge, about a pixel wide whatever the cell's size on screen:
    // fwidth is how far cellPosition changes across one pixel.
    if ((terrain.flags & TERRAIN_SHOW_CELLS) != 0u)
    {
        vec2  toEdge = abs(fract(cellPosition + 0.5) - 0.5) / max(fwidth(cellPosition), vec2(1e-6));
        float line   = 1.0 - clamp(min(toEdge.x, toEdge.y), 0.0, 1.0);
        color *= 1.0 - 0.75 * line;
    }
    outColor = vec4(color, 1.0);
}
```

</details>

There is real ground under your feet. On the cliffs it is still drawn out into streaks, and
far away it is a grid.

---

## How the gravel was made

There is nothing to type here. It answers a question that comes with every texture: where does
it come from?

The scree had a photograph once, stones from the path of a park, 1.8 m wide. From near it was
good. But a slope 60 m away was nothing but grey.

**Work it out:** its stones were about 15 cm wide. In a window of 720 lines a pixel covers 1.6
mm for each metre of distance. How many pixels wide is such a stone at 10 m, and how many at 60
m? And how large does a stone have to be to get five pixels at 60 m?

<details>
<summary>Check your answers</summary>

A pixel is 1.6 cm wide at 10 m, so the stone gets nine. At 60 m a pixel is 9.6 cm wide, and the
stone gets one and a half. There every pixel takes the mean of a stone and the gaps around it,
and all these means are alike. For five pixels a stone has to be 48 cm wide.

</details>

So the picture needs larger stones, and for them more ground: 5.0 m in place of 1.8. Real scree
has all sizes, from blocks of half a metre down to splinters.

![The same slope 60 m away, twice, with the sun from the side. On the left, with the photograph, it is an even grey with a faint grid in it. On the right, with the new picture, one can tell that it is made of stones.](images/38-scree-60m.png)

(The old one also had maple leaves in it. On a mountain. A small script has drawn both, with the
lines of your shader. Each is only 360 lines high, so a stone has half as many pixels in it as you
worked out.)

A script has made the new one, `Assets/Terrain/make_ground.py`. Nobody draws a stone in it. It
lets 6,785 stones fall on a heap, and reads all the rest off the heap:

![Five pictures of the same 2.5 m of scree. First every stone in a grey of its own, then the height of the heap, then how much of the sky each place sees, then the normals, then the colour.](images/38-scree-steps.png)

1. **The stones.** Each one is what a few planes leave between them, as if it had broken along
   them. So it has corners and flat faces without anybody making them. The largest fall first,
   20 of about half a metre, and then more and more of the smaller ones.
2. **The height.** Where a stone comes to rest, its top is compared with the heap, place by
   place. Where it is higher, it is the new top. That is Chapter 10's depth test, looked at from
   above.
3. **The shade.** From each texel the script looks in eight directions. How steeply does the
   heap rise there? The steeper, the less sky the texel sees, and the darker it is. No sun has a
   part in it, so it keeps the rule of section 5: a picture without light.
4. **The normals.** How much higher is the neighbour on the right than the one on the left? That
   is the slope, and from the slope comes the normal (section 7).
5. **The colour.** Each stone has a grey of its own. Edges that stand out are rubbed pale, dust
   lies in the gaps, and all of it is multiplied with the shade.

Step 2 is the heart of it:

<details>
<summary><code>pile_up</code>: the stones fall on a heap</summary>

```python
def pile_up(stones, side):
    """The heart of it: the stones fall on a heap, one after the other. It makes two maps of side x side cells, seen
    from above: how high the heap is there, in metres, and the number of the face that one sees."""
    cell = SCREE / side
    height = [array("f", [0.0]) * side for _ in range(side)]
    face = [array("i", [-1]) * side for _ in range(side)]       # -1: the last face of the list, the bare ground
    for stone in stones:
        x0, y0, z0, right, down = come_to_rest(stone, height, cell)
        # Each of its planes is a height over the ground: so high at the stone's middle, and so much more for each
        # metre to the right and down.
        planes = [(right - nx / nz, down - ny / nz, z0 + far / nz, number)
                  for number, nx, ny, nz, far in stone.planes]
        reach = 0.85 * stone.size
        for y in range(int((y0 - reach) / cell), int((y0 + reach) / cell) + 1):
            heights, faces = height[y % side], face[y % side]   # past an edge it goes on at the other side
            line = [(a * cell, z + b * (y * cell - y0) - a * x0, number) for a, b, z, number in planes]
            for x in range(int((x0 - reach) / cell), int((x0 + reach) / cell) + 1):
                # The top of the stone is the lowest of its planes here. As soon as one of them is lower than the
                # heap, the stone is, too, and nobody sees it.
                top, heap = 99.0, heights[x % side]
                for a, z, number in line:
                    z += a * x
                    if z <= heap: break
                    if z < top: top, seen = z, number
                else: heights[x % side], faces[x % side] = top, seen                      # no break: it lies on top
    return height, face
```

</details>

**Work it out:** a stone 40 cm wide comes to rest with its middle 10 cm from the right edge of the
picture. What does the script do with the part that sticks out? And what would you see on the
mountain if it did nothing with it? (Look for the `%`.)

<details>
<summary>Check your answers</summary>

It comes in again at the left edge: `x % side` makes the first column the one after the last.
Without it the stone would be cut off along a straight line. The picture lies side by side with
itself, so you would see such a cut every five metres, across the whole slope.

</details>

It has a price. A texel is 5 mm wide now, and was 1.8. Right at your feet the stones are a little
soft.

The rock of the cliff comes out of the same function. Only now you look at a wall from the front,
and the height is how far a stone stands out of it. Two thirds of what you see has never moved: 419
blocks, none longer than 1.7 m, into which the rock has broken. A thin sheet still hangs on some of
them, and 2,400 small stones lie in the cracks. (A first version had beds, one above the other, as
many a cliff has. But up to about 45 degrees the program lays this picture on the ground, and there
the beds ran along like combed wood.)

The sand has a part of its own in the script. There the wind does the work: ripples along the
lines of a field of directions, about 10 cm apart, and a few shells. The photograph before it had
ripples every 4 cm, and from your height a beach looked like corduroy.

**Try it:** copy the script into an empty folder and start it there with `python make_ground.py 512
scree`. That is half the size, and it takes less than half a minute. Then change the number 53 in
`scree()`, and you get another heap. Or take the two large sizes out of `SIZES`: how far away can you
still tell that it is gravel?

---

Next in this chapter: [Part 3 — Cliffs and distance](GroundMaterialsSteepAndFar.md).
