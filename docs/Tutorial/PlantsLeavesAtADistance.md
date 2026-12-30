# 39 — Plants, page 2: leaves at a distance

**Chapter 39's pages:** [1. Part 1 — Trees from a script](39-Plants.md) · **2. Part 2 — Leaves at a
distance** · [3. Part 3 — The understory](PlantsUnderstory.md) · [4. Part 4 — The bill](PlantsWhatTheyCost.md).

On page 1 you have cut leaves out of their pictures. Near you they look right. This page is
about what happens to them as they get smaller: their edges, the leaves themselves, their
colour, and the price of so many layers.

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 12, end of section 5 | Three lines for the edge of a leaf | Edges |
| 13, in section 6 | Four walls of leaves for each of three pictures | What the distance does to them |
| 14, in section 6 | A number for each mip level | Six lines in the log |
| 15, in section 6 | That number, in the shader | The walls once more |
| 15, second part, end of section 6 | A function that every picture goes through | Where the pink gets to, and then one green |
| [16, end of section 7](#plants-distant-leaves-checkpoint) | A pipeline that only counts | How many layers every pixel draws |

**Prerequisites:** page 1, to its end. And these:

- [Chapter 18, section 8](18-Anti-Aliasing.md#8-alpha-to-coverage-for-cutouts): alpha to coverage.
- [Chapter 15, section 5](15-Materials-And-Textures.md#5-textures-on-the-gpu): how mip levels are made, and how the sampler chooses one.
- Chapter 35, sections [2](35-Seeing-Far.md#2-test-plates) (plates to look at) and [6](35-Seeing-Far.md#6-reversed-depth-in-the-frame) (a clear inside the scene pass).
- [Chapter 21, section 5](21-GPU-Particles.md#5-drawing-the-particles): additive blending.
- [Chapter 16, section 6](16-Lights.md#6-exposure-and-the-tone-curve): the curve **Raw (clamp)**.

---

<a id="plants-distant-leaves"></a>

# Part 2 — Leaves at a distance (sections 5–7)

## 5. Alpha to coverage

Choose 4x in the window "MSAA", and press **Wood**. **Look at the edge of a near trunk, and
then at the edge of a leaf before the sky. What is different?** And your pipeline has asked
for alpha to coverage: `.alphaToCoverage = mode == 1 && multisampled`. **Why does it not
help?**

<details>
<summary>Check your answers</summary>

The trunk is smooth now. The leaf still has steps, each of them a whole pixel.

The graphics card keeps as many samples as alpha says. Your shader says 0 or 1, and nothing
in between. So it is all four or none.

</details>

**Write it**, in `Leaf.frag.glsl`: a function `leafCoverage(float alpha, float cutoff)`
above `plantTint`, with Chapter 18's formula. It makes the edge one pixel wide, wherever the
leaf is. The cut takes it if the flag `FLAT_COVERAGE` is set, and else `step` as before.

<details>
<summary>The function, and the cut</summary>

```glsl
// Section 5: Chapter 18 section 8's coverage: alpha's distance from the cutoff, in pixels, so that the edge
// is one pixel wide at any distance.
float leafCoverage(float alpha, float cutoff)
{
    return clamp((alpha - cutoff) / max(fwidth(alpha), 1e-4) + 0.5, 0.0, 1.0);
}
```

```glsl
    // Sections 3 and 5: the cut. A fragment that covers no sample is thrown away before it is lit.
    float coverage = 1.0;
    if (CUTOUT)
    {
        coverage = (draw.flags & FLAT_COVERAGE) != 0u ? leafCoverage(alpha, cutoff) : step(cutoff, alpha);
        if (coverage <= 0.0)
        {
            discard;
        }
    }
```

A pixel without any coverage is still thrown away. Nobody has to light it.

</details>

The last lines of `main` stay as they are, but now they say more:

```glsl
    // Section 5: with alpha to coverage, the coverage goes out as alpha, and the GPU keeps that share of the
    // pixel's samples.
    outColor = vec4(color, coverage);
```

The flag goes below the others in `HorizonTypes.h`:

```c
#define FLAT_COVERAGE 16u    /* section 5: under MSAA, the cut-out's edge as coverage; off, all or nothing */
```

It is on when the switch is on and there is more than one sample. In `BindLeafRun` this
takes the place of the line that sets `flags`:

```cpp
    uint32_t flags = m_materialFlags[material] | (skyOn ? FLAT_SKY : 0u);
    if (m_plantSettings.alphaToCoverage && m_context.formats.samples != VK_SAMPLE_COUNT_1_BIT)
    {
        flags |= FLAT_COVERAGE;   // section 5
    }
```

The switch, in `PlantSettings` after `shadows`:

```cpp
    bool         alphaToCoverage = true;    // section 5: under MSAA; greyed at 1x
```

and at the end of the header. With one sample it is grey:

```cpp
    // Section 5: greyed at one sample, where there is no coverage to give.
    ImGui::SeparatorText("Leaves at a distance");
    ImGui::BeginDisabled(m_context.formats.samples == VK_SAMPLE_COUNT_1_BIT);
    ImGui::Checkbox("Alpha to coverage", &m_plantSettings.alphaToCoverage);
    ImGui::EndDisabled();
```

### Checkpoint 12: soft leaves

Build, and choose 4x again. The edges of the leaves are soft, before the sky and before the
grass. Untick **Alpha to coverage**: steps. Tick it again, and go down to 1x: steps too,
because there is only one sample to keep.

---

## 6. Leaves that thin out

Stay at 1x, and press **Wood**. Fly away from a near oak, backwards, and keep an eye on its
crown. **Does it only get smaller? If not, from about where on?**

<details>
<summary>What you see</summary>

It gets thinner, too, from about 50 m on. At 80 m two thirds of its leaves are gone. A
little later the tree changes to LOD1 with its larger cards, and for a while it is fuller
again. At 150 m next to nothing is left: there is sky where there were leaves, and a far
wood is a lattice of twigs.

</details>

Nobody has taken a leaf away. To find out what goes on, you need crowns that hold still, and
something to compare.

### Walls of leaves

In Chapter 35 you put up plates to look at the depth. Now put up walls of cards, seen from
the same `VIEWPOINT`. Every row has one picture, four times: 50, 100, 200 and 400 m away. A
wall *d* metres away has *n* × *n* cards of 1 m, with *n* = *d* / 12.5.

**Work it out:** in a window of 720 lines, something 1 m high and *d* metres away is 624 /
*d* pixels high. How high is each of the four walls on the screen, and how high is one card?
The picture has 1,024 texels. At which mip level is it read in each wall?

<details>
<summary>Check your answers</summary>

A wall: 624 / 12.5 = 50 pixels, all four of them. A card: 12.5, 6.2, 3.1 and 1.6 pixels.

log₂(1,024 / 12.5) = 6.4, and then 7.4, 8.4 and 9.4.

</details>

So the four walls have the same picture and the same size. The mip level is the only thing
in which they differ. The rows show the oak, the pine, and an ash that no tree here uses.

Below `PLANT_VIEWS`:

```cpp
// Chapter 39 section 6: the leaf plates. A row of four walls per picture, standing against the sky seen from
// VIEWPOINT, one at each distance: a wall d metres away is n x n cards of 1 m, n = d / 12.5, so every wall is
// 4.6 degrees wide (50 pixels at 720p) while its cards shrink from 12.5 to 1.6 pixels. The ash's picture is
// no plant's: it is here because it thins the most.
struct LeafRow
{
    const char* material;
    float       elevation;   // degrees above the level, seen from VIEWPOINT
};
constexpr std::array<LeafRow, 3> LEAF_ROWS{ { { "AshLeaf", 16.0f }, { "OakTreeLeaf", 10.0f }, { "PineTreeLeaf", 4.0f } } };
constexpr std::array<float, 4>   LEAF_AZIMUTHS{ -12.0f, -4.0f, 4.0f, 12.0f };       // degrees, as PlatePair's
constexpr std::array<float, 4>   LEAF_DISTANCES{ 50.0f, 100.0f, 200.0f, 400.0f };   // metres, by azimuth
constexpr float                  LEAF_PITCH = glm::radians(10.0f);   // looking at the oak's row from VIEWPOINT
```

`CreateLeafPlates` goes below `BindLeafRun`. It reads the ash's picture, as Chapter 38 read
its photographs, and makes a material of it. The other two it finds by their names. Then it
puts up the cards. The file needs `#include "PillowFort/UsdImport/UsdImport.h"`.

```cpp
// Chapter 39 section 6: the leaf plates. Like Chapter 35's plates, walls that face VIEWPOINT, so a leaf's
// mip level is set by its distance alone: a row of four walls for the ash, the oak and the pine, each wall
// as wide on screen as the others, of cards of 1 m that shrink with distance. The oak's and the pine's are
// the trees' own materials; the ash's picture is read here, as Chapter 38 reads the ground's photographs.
InitializationResult HorizonDemo::CreateLeafPlates()
{
    m_leafPlates.clear();
    const std::filesystem::path file = executableDirectory() / "Assets" / "Scenes" / "Horizon" / "Plants" / "Textures" / "ash.png";
    usd_import::RgbaImage8 ash;
    if (auto result = usd_import::ImportRgbaImage8(file, ash); !result)
    {
        Log::warning(std::format("No leaf plates: {}", result.message()).c_str());
        return InitializationResult::success();
    }
    const scene::TextureImage picture{ .name = "ash.png", .width = ash.width, .height = ash.height, .srgb = true,
                                       .pixels = std::move(ash.texels) };
    uint32_t texture = 0;
    if (auto result = m_sceneRenderer.AddTexture(picture, texture); !result) { return result; }
    const scene::Material material{
        .name             = "AshLeaf",
        .opacityThreshold = 0.5f,
        .baseColorTexture = { .image = texture, .wrapS = scene::TextureWrap::Clamp, .wrapT = scene::TextureWrap::Clamp },
        .opacityTexture   = { .image = texture, .wrapS = scene::TextureWrap::Clamp, .wrapT = scene::TextureWrap::Clamp,
                              .channel = { 0.0f, 0.0f, 0.0f, 1.0f } },
    };
    uint32_t ashMaterial = 0;
    if (auto result = m_sceneRenderer.AddMaterial(material, ashMaterial); !result) { return result; }
    DescribeMaterial(ashMaterial, material, true);

    // Each row's material: the ash's, and the trees' leaves, found by name in the props' scene.
    std::array<uint32_t, LEAF_ROWS.size()> materials{ ashMaterial, UINT32_MAX, UINT32_MAX };
    const scene::Scene& world = m_props.World();
    for (uint32_t i = 0; i < world.MaterialCount(); ++i)
    {
        for (size_t row = 1; row < LEAF_ROWS.size(); ++row)
        {
            if (world.GetMaterial(i).name == LEAF_ROWS[row].material)
            {
                materials[row] = i;
            }
        }
    }
    if (materials[1] == UINT32_MAX || materials[2] == UINT32_MAX)
    {
        Log::warning("No leaf plates: the trees' leaves are not loaded.");
        return InitializationResult::success();
    }

    // One card, 1 m square, drawn from both sides: Chapter 35's plate, with the whole picture on it.
    scene::MeshData square = scene::makePlane(1.0f, 1.0f, 1);
    square.doubleSided     = true;
    uint32_t mesh = 0;
    if (auto result = m_sceneRenderer.AddMesh(square, mesh); !result) { return result; }
    for (size_t row = 0; row < LEAF_ROWS.size(); ++row)
    {
        const float elevation = glm::radians(LEAF_ROWS[row].elevation);
        for (size_t wall = 0; wall < LEAF_AZIMUTHS.size(); ++wall)
        {
            const float     azimuth = glm::radians(LEAF_AZIMUTHS[wall]);
            const glm::vec3 toward  = { std::cos(elevation) * std::sin(azimuth), std::sin(elevation),
                                        -std::cos(elevation) * std::cos(azimuth) };
            const glm::vec3 right   = glm::normalize(glm::cross(toward, glm::vec3(0.0f, 1.0f, 0.0f)));
            const glm::vec3 up      = glm::cross(right, toward);
            // makePlane lies in XZ facing +Y, with v down the picture along +Z: its x goes right, its normal
            // back toward VIEWPOINT, and its z down the wall, so every picture stands the right way up.
            const glm::mat4 facing(glm::vec4(right, 0.0f), glm::vec4(-toward, 0.0f), glm::vec4(-up, 0.0f),
                                   glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
            const float distance = LEAF_DISTANCES[wall];
            const int   cards    = static_cast<int>(distance / 12.5f);
            for (int y = 0; y < cards; ++y)
            {
                for (int x = 0; x < cards; ++x)
                {
                    const glm::vec3 centre = VIEWPOINT + toward * distance
                                           + right * (static_cast<float>(x) - 0.5f * static_cast<float>(cards) + 0.5f)
                                           + up * (static_cast<float>(y) - 0.5f * static_cast<float>(cards) + 0.5f);
                    m_leafPlates.push_back({ .world = glm::translate(glm::mat4(1.0f), centre) * facing,
                                             .mesh = mesh, .material = materials[row] });
                }
            }
        }
    }
    return InitializationResult::success();
}
```

`facing` is written in columns, and each says where one of the card's own axes points to in
the world: x to the right, y back to you, and z down.

In `HorizonDemo.h`, the function below `BindLeafRun`, and the list at the end of the members:

```cpp
    InitializationResult CreateLeafPlates();                                   // Chapter 39: section 6
```

```cpp
    // Chapter 39 section 6: the leaf plates.
    std::vector<scene::DrawItem> m_leafPlates;
```

`Setup` calls it below `CreateLeafPipelines`, before the table of materials gets its size:

```cpp
    if (auto result = CreateLeafPlates(); !result) { return result; }                                         // section 6: and the ash's material
```

`Teardown` empties the list, with `m_leafPlates.clear();` below `m_meshTriangles.clear();`.
And `Record` adds it to the draws, right below the block that begins with
`if (m_showPlates)`:

```cpp
    if (m_plantSettings.showLeafPlates)   // Chapter 39 section 6: the leaf plates, after the level colours too
    {
        m_draws.insert(m_draws.end(), m_leafPlates.begin(), m_leafPlates.end());
    }
```

The switch, after `alphaToCoverage`:

```cpp
    bool         showLeafPlates  = false;   // section 6: the walls of cards that measure it
```

and in the header, at its end, with a button that takes you there:

```cpp
    ImGui::Checkbox("Show leaf plates", &m_plantSettings.showLeafPlates);
    ImGui::SameLine();
    if (ImGui::Button("Look at them"))
    {
        m_cameraTransform.translation = VIEWPOINT;
        m_cameraTransform.rotation    = scene::rotationFromYawPitch({ .yaw = 0.0f, .pitch = LEAF_PITCH });
    }
```

### Checkpoint 13: four walls

**Predict:** same picture, same size. What will you see from left to right?

Build. Set the **Mode** of the sky to **Off**, so that the walls stand before one flat
colour. Stay at 1x. Tick **Show leaf plates** and press **Look at them**. The ash is at the
top, then the oak, then the pine.

<details>
<summary>What you see</summary>

The walls on the left are dense. To the right they get thinner. At 100 m the ash has half of
its leaves left, and at 200 m not one. The oak has a few dots left at 200 m, and the pine
next to none. The walls at 400 m are empty.

This is how much of the ash's walls was leaf, in a window of 1280 x 720, where the picture
itself has 0.157:

| 50 m | 100 m | 200 m | 400 m |
| --- | --- | --- | --- |
| 0.152 | 0.078 | 0.000 | 0.000 |

</details>

### Where do they go?

**Work it out:**

1. Four texels lie in a square. Two of them are leaf, with an alpha of 1, and two are clear,
   with 0. What does the next mip level have in their place? Does it pass the cut at 0.5?
   And if only one of the four is leaf?
2. A picture has 4 × 4 texels, and five of them are leaf: two in one of the four squares,
   and one in each of the others. How much of the picture passes the cut now, and how much
   at the next level? And what has become of the mean?

<details>
<summary>Check your answers</summary>

1. 0.5, and that just passes. One of four gives 0.25, and that is cut away.
2. 5 of 16 before, or 0.3125. Afterwards one of four texels passes, or 0.25. The mean is
   0.3125 both times.

![Five leaf texels in sixteen, and the next mip level down. Each of its texels is the average of four: two leaf and two gap make 0.5, which passes the cutoff, and one leaf and three gaps make 0.25, which does not. The mean alpha stays 0.3125 at both levels, while the share at or above 0.5 falls from 0.3125 to 0.25, and that share is what the cutoff keeps.](images/averaging-loses-the-cut-share.svg)

</details>

A mip level keeps the *mean*. The cut asks for something else: how much lies above 0.5.
Nobody has promised to keep that. And once a texel is as large as a leaf, it is soon gone.

### A number that brings them back

So multiply alpha by a number *k*, another one for each level, and choose it so that as much
passes as in the picture itself.

**Work it out:** a level is read in eight places: 0.10, 0.40, 0.00, 0.20, 0.30, 0.10, 0.35
and 0.05. In the picture itself a quarter is leaf. How many of the eight should pass? Which
*k* does it?

<details>
<summary>Check your answer</summary>

Two of eight. The second largest is 0.35, and it has to get to 0.5. So *k* = 0.5 / 0.35 = 1.43.

</details>

That is the whole idea. Sort the readings, go down from the top as far as the share of the
picture reaches, and take the alpha *q* that stands there. It is called a **quantile**. *k*
= 0.5 / *q*.

There is one trap. At level 8 the oak's picture has 4 × 4 texels, and 6 of them pass. That
is 0.375, *more* than the 0.256 of the picture. Do the leaves get denser? No: the sampler
reads *between* the texels, too, and over the whole square only 0.179 passes. So look at
each level as the sampler does.

<a id="ch39-coverage-is-a-measurable-signal"></a>

### Attempt CH39-coverage-is-a-measurable-signal: as many leaves at every level

Write this function in `HorizonDemo.cpp`, at file scope above `smoothed`. (The file needs
`<functional>` for one line of it.)

```cpp
static std::array<float, 12> coverageScales(const pf::scene::TextureImage& image, float cutoff, float& share);
```

It returns *k* for the mip levels 0 to 11, and in `share` how much of the picture passes the
cut at level 0.

- It needs only the alphas, one byte for each texel. A texel passes if it has `cutoff * 255`
  or more.
- Level 0 gets 1.
- Each level is made out of the one before it: the mean of 2 × 2 texels, rounded to a whole
  byte, as the graphics card does it. Where one side is down to 1, it is the mean of two.
- Read a level at 127 × 127 points, spread evenly. Each is blended out of the four texels
  around it, and at the edge of the picture the outermost texel counts again.
- A level can be so small that the share is less than half a texel. Then it takes the *k* of
  the level before.
- *k* stays between 0.25 and 4.

**Acceptance:** the lines of Checkpoint 14, to the last digit or one beside it.

**Transfer:** you want thinner crowns, and give the material a threshold of 0.7. What has to
be done to the table?

<details>
<summary>Hint 1: the order in the loop</summary>

For every level: first find its *k*, then make the next level out of it, and put that in its place.

</details>

<details>
<summary>Hint 2: where the points are</summary>

Texel 0 has its middle at 0.5. So point *i* of 127 lies at (*i* + 0.5) / 127 · width − 0.5.
The whole part is the texel on the left, and the rest says how much the one on the right
counts.

</details>

<details>
<summary>Hint 3: the n-th largest without sorting</summary>

`std::nth_element(readings.begin(), readings.begin() + (n - 1), readings.end(),
std::greater<>())` puts it at place n − 1.

</details>

<details>
<summary>Worked solution: <code>coverageScales</code></summary>

```cpp
// File scope, above the namespace block. Chapter 39 section 6: why a cut-out's leaves thin with distance,
// and the scale that keeps them. At level 0 a share of the picture's texels, `share`, have an alpha at the
// cutoff or above. Each mip level below averages the 2 x 2 texels above it, rounded to 8 bits as the blits
// round, and an average of leaf and gap is usually a gap, so a smaller share passes. The sampler reads a
// level between its texels, so the level is read here as the sampler reads it: at 127 x 127 points across
// it, each blended from the four texels round it (127 is odd, so the points land at every offset between
// texels, and not only halfway). Sorted from the most opaque down, those readings reach some alpha q at the
// level-0 share: scaled by k = cutoff / q, that share passes again. A level too small for the share to hold
// half a texel keeps the level above's k. Twelve entries, for mip levels 0 to 11.
static std::array<float, 12> coverageScales(const pf::scene::TextureImage& image, float cutoff, float& share)
{
    uint32_t             width  = image.width;
    uint32_t             height = image.height;
    std::vector<uint8_t> alpha(static_cast<size_t>(width) * height);
    for (size_t i = 0; i < alpha.size(); ++i)
    {
        alpha[i] = image.pixels[4 * i + 3];
    }
    const auto passes = std::count_if(alpha.begin(), alpha.end(), [&](uint8_t a) { return a >= cutoff * 255.0f; });
    share = static_cast<float>(passes) / static_cast<float>(alpha.size());

    std::array<float, 12> scales{};
    for (uint32_t level = 0; level < scales.size(); ++level)
    {
        const size_t kept = static_cast<size_t>(std::lround(share * static_cast<float>(alpha.size())));
        if (level == 0)
        {
            scales[level] = 1.0f;   // the picture as it was drawn
        }
        else if (kept >= 1)
        {
            // The level as the sampler reads it, clamped at the picture's edges, as the leaves' sampler is.
            constexpr uint32_t POINTS = 127;
            const auto texel = [&](float x, float y) {
                const auto tx = static_cast<uint32_t>(std::clamp(x, 0.0f, static_cast<float>(width - 1)));
                const auto ty = static_cast<uint32_t>(std::clamp(y, 0.0f, static_cast<float>(height - 1)));
                return static_cast<float>(alpha[static_cast<size_t>(ty) * width + tx]) / 255.0f;
            };
            std::vector<float> readings;
            readings.reserve(POINTS * POINTS);
            for (uint32_t j = 0; j < POINTS; ++j)
            {
                for (uint32_t i = 0; i < POINTS; ++i)
                {
                    const float x  = (static_cast<float>(i) + 0.5f) / POINTS * static_cast<float>(width) - 0.5f;
                    const float y  = (static_cast<float>(j) + 0.5f) / POINTS * static_cast<float>(height) - 0.5f;
                    const float x0 = std::floor(x);
                    const float y0 = std::floor(y);
                    readings.push_back(glm::mix(glm::mix(texel(x0, y0), texel(x0 + 1.0f, y0), x - x0),
                                                glm::mix(texel(x0, y0 + 1.0f), texel(x0 + 1.0f, y0 + 1.0f), x - x0), y - y0));
                }
            }
            const size_t n = std::max<size_t>(static_cast<size_t>(std::lround(share * POINTS * POINTS)), 1);
            std::nth_element(readings.begin(), readings.begin() + static_cast<std::ptrdiff_t>(n - 1), readings.end(),
                             std::greater<>());
            scales[level] = std::clamp(cutoff / std::max(readings[n - 1], 1e-6f), 0.25f, 4.0f);
        }
        else
        {
            scales[level] = level > 0 ? scales[level - 1] : 1.0f;
        }

        // The next level: each texel the rounded average of the ones above it, 2 x 2, or 2 x 1 once a side is 1.
        const uint32_t nextWidth  = std::max(width / 2, 1u);
        const uint32_t nextHeight = std::max(height / 2, 1u);
        std::vector<uint8_t> next(static_cast<size_t>(nextWidth) * nextHeight);
        for (uint32_t y = 0; y < nextHeight; ++y)
        {
            for (uint32_t x = 0; x < nextWidth; ++x)
            {
                uint32_t sum   = 0;
                uint32_t count = 0;
                for (uint32_t dy = 0; dy < std::min(height, 2u); ++dy)
                {
                    for (uint32_t dx = 0; dx < std::min(width, 2u); ++dx)
                    {
                        sum += alpha[static_cast<size_t>(std::min(2 * y + dy, height - 1)) * width + std::min(2 * x + dx, width - 1)];
                        ++count;
                    }
                }
                next[static_cast<size_t>(y) * nextWidth + x] = static_cast<uint8_t>((sum + count / 2) / count);
            }
        }
        alpha  = std::move(next);
        width  = nextWidth;
        height = nextHeight;
    }
    return scales;
}
```

**The transfer.** Make it anew. With 0.7 another share of the picture passes, and *k* is 0.7
/ *q*, with another *q*. A table belongs to one picture and one threshold.

</details>

`DescribeMaterial` works the table out and keeps it. For that it needs the picture. In
`HorizonDemo.h` its declaration becomes

```cpp
    void                 DescribeMaterial(uint32_t material, const scene::Material& source,
                                          const scene::TextureImage* picture, bool plant);   // Chapter 39: sections 3, 6
```

and `LeafMaterial` gets a field after `cutout`:

```cpp
        std::array<glm::vec4, 3> mipScale{ glm::vec4(1.0f), glm::vec4(1.0f), glm::vec4(1.0f) };   // section 6
```

In the function, the last line of the comment and the signature:

```cpp
// plant's, and whether it is cut out. Section 6: a cut-out's k for every mip level, from its picture, with
// a line in the log.
void HorizonDemo::DescribeMaterial(uint32_t material, const scene::Material& source, const scene::TextureImage* picture,
                                   bool plant)
```

and at its end:

```cpp
    if (!leaf.cutout || picture == nullptr)
    {
        return;
    }

    // Section 6: k per level, and in the log the share of texels kept at level 0 and k by level.
    float share = 0.0f;
    const std::array<float, 12> scales = coverageScales(*picture, source.opacityThreshold, share);
    std::string table;
    for (uint32_t level = 0; level < scales.size(); ++level)
    {
        leaf.mipScale[level / 4][level % 4] = scales[level];
        table += std::format(" {:.2f}", scales[level]);
    }
    Log::info(std::format("{}: {:.1f} % of texels kept at level 0; k by level{}", source.name, 100.0f * share, table).c_str());
```

`RegisterProps` hands the picture on. The body of its loop over the materials:

```cpp
        const scene::Material& source  = world.GetMaterial(material);
        const uint32_t         picture = source.opacityTexture.image;
        uint32_t uploaded = scene::NO_COMPONENT;
        if (auto result = m_sceneRenderer.AddMaterial(source, uploaded); !result) { return result; }
        if (uploaded != material) { return InitializationResult::failure("Prop material registration changed its index."); }
        DescribeMaterial(uploaded, source, picture != scene::NO_TEXTURE ? &world.GetTexture(picture) : nullptr,
                         m_props.IsPlantMaterial(material));
```

And `CreateLeafPlates` hands on the picture that it has read:

```cpp
    DescribeMaterial(ashMaterial, material, &picture, true);
```

### Checkpoint 14: six lines in the log

**Predict:** at which levels will *k* be about 1, and at which ones far from it? And at
level 7 the ash has 1.24. Which alpha has been found there?

Build, start, and look into the log. It has a line for each picture that is cut out.

<details>
<summary>Check your prediction, and the lines</summary>

```text
OakTreeLeaf: 25.6 % of texels kept at level 0; k by level 1.00 0.97 0.92 0.92 0.92 0.94 0.98 1.05 1.16 1.76 1.76 1.76
PineTreeLeaf: 22.9 % of texels kept at level 0; k by level 1.00 0.93 0.91 0.93 0.95 0.95 1.00 1.12 1.34 1.65 1.65 1.65
BushLeaf: 25.6 % of texels kept at level 0; k by level 1.00 0.97 0.92 0.92 0.92 0.94 0.98 1.05 1.16 1.76 1.76 1.76
FernLeaf: 27.1 % of texels kept at level 0; k by level 1.00 0.96 0.92 0.94 0.96 0.98 1.14 1.36 1.44 1.59 1.59 1.59
FlowerHead: 55.2 % of texels kept at level 0; k by level 1.00 0.96 0.93 0.88 0.84 0.99 0.89 0.91 0.90 0.90 0.90 0.90
AshLeaf: 15.7 % of texels kept at level 0; k by level 1.00 1.00 0.98 0.93 0.92 0.93 1.04 1.24 1.48 2.28 2.28 2.28
```

For the trees little changes up to level 6: until there a leaf is larger than a texel. From
there on the texels are mostly mixtures. The fern goes the same way, one level earlier. The
flower stays near 1. A head of petals has few gaps, so in most of its mixtures the petals
have the larger part. (The last numbers of a line are all the same, because those levels are
too small.)

0.5 / 1.24 = 0.403.

</details>

On the screen nothing has changed yet.

### In the shader

The table goes to the shader with every run. In `HorizonTypes.h`, below the flags:

```c
/* Chapter 39 section 6: what a leaf pipeline's run pushes after FlatDraw: k for mip levels 0 to 11, four to
   a vec4: the scale that keeps a cut-out's share of kept texels at every level. */
struct LeafDraw
{
    vec4 mipScale[3];   /*  0 */
};
```

with its size among the asserts of the C++ side:

```c
    static_assert(sizeof(LeafDraw) == 48, "LeafDraw layout drifted.");
```

and in `HorizonDemo.cpp`, below the constants of the walls, both parts as one block:

```cpp
// Chapter 39 section 6: what a leaf pipeline's run pushes, FlatDraw then LeafDraw: 96 of the 128 bytes
// every GPU offers.
struct LeafPush
{
    FlatDraw flat;
    LeafDraw leaf;
};
static_assert(sizeof(LeafPush) == 96, "LeafPush layout drifted.");
```

Now the leaf layout really is another one than the flat layout. In `CreateLeafPipelines`:

```cpp
    const VkPushConstantRange pushRange{ .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT, .offset = 0, .size = sizeof(LeafPush) };
```

A new flag, below `FLAT_COVERAGE`:

```c
#define FLAT_MIP_FIX  32u    /* section 6: alpha scaled for the mip level the leaf is read at */
```

and in `BindLeafRun`, in place of `draw` and of the push below it:

```cpp
    if (m_plantSettings.mipFix)
    {
        flags |= FLAT_MIP_FIX;    // section 6
    }

    const LeafPush push{
        .flat = { .baseColor = m_materialColors[material],
                  .sky       = glm::vec4(FALLBACK_SKY, m_terrainSettings.hazeDistance),
                  .flags     = flags },
        .leaf = { .mipScale = { leaf.mipScale[0], leaf.mipScale[1], leaf.mipScale[2] } },
    };
```

```cpp
    vkCmdPushConstants(commandBuffer, m_leafLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), &push);
```

In `Leaf.frag.glsl` the block grows:

```glsl
layout(push_constant) uniform LeafBlock
{
    FlatDraw draw;   // 0: Chapter 37's, as the flat pipeline has it
    LeafDraw leaf;   // 48
};
```

and the shader asks the sampler at which level it is reading. It says something like 7.4:

```glsl
    // Read first, while every pixel of the 2 x 2 quad still runs (Chapter 38 section 6): the picture, and the
    // mip level the sampler reads it at.
    vec4  texel = texture(baseColorTexture, uv);
    float level = textureQueryLod(baseColorTexture, uv).x;
```

**Write `float mipScale(float level)`**, above `leafCoverage`. At 7.4 the sampler blends two
levels, 7 and 8. Do the same with the two numbers of the table, `leaf.mipScale`: twelve of
them, four in each `vec4`. Then use it: right below the line that takes `alpha`, if the flag
is set.

<details>
<summary>The function, and where it is used</summary>

```glsl
// Section 6: k for this mip level: LeafDraw's table, read between its two nearest whole levels, as the
// sampler reads between two mip levels.
float mipScale(float level)
{
    float l = clamp(level, 0.0, 11.0);
    uint  i = uint(l);
    uint  j = min(i + 1u, 11u);
    return mix(leaf.mipScale[i / 4u][i % 4u], leaf.mipScale[j / 4u][j % 4u], l - float(i));
}
```

```glsl
    if ((draw.flags & FLAT_MIP_FIX) != 0u)
    {
        alpha *= mipScale(level);
    }
```

</details>

The switch, in `PlantSettings` before `showLeafPlates`:

```cpp
    bool         mipFix          = true;    // section 6: alpha scaled per mip level
```

and in the header, right below `ImGui::EndDisabled();`:

```cpp
    ImGui::SameLine();
    ImGui::Checkbox("Mip fix", &m_plantSettings.mipFix);
```

### Checkpoint 15: the walls once more

Build. Sky off, 1x, **Show leaf plates**, **Look at them**. Untick **Mip fix**, and tick it
again. The walls at 50, 100 and 200 m are equally dense now.

The walls at 400 m stay thin or empty. **Why can no *k* help them?**

<details>
<summary>Check your answer</summary>

They are read at level 9 and 10. There the picture has 2 × 2 texels, or a single one.
Multiply a single number as you like: either the whole card passes, or nothing.

The ash again, with the fix: 0.175, 0.174, 0.151 and 0.000. (Not every graphics card chooses
its level in the same way. On an RTX 5090 the pine's wall at 200 m stays clearly thinner
than the others.)

</details>

Turn the sky on again and press **Treeline**. The far crowns are full.

The shadows are read without this table. That is one more reason for the stand-ins of section 4.

<details>
<summary>What the finished engine does with the last two levels</summary>

One number for the whole picture still says something: the ash's last texel is 0.16, so
about a sixth of this card is leaf. With four samples you can use that, as a coverage. So
over the last mip levels the finished engine goes from the scaled mask to the plain mean:

```glsl
coverage = mix(edge, clamp(rawAlpha, 0.0, 1.0), smoothstep(8.0, 9.0, level));
```

Here `edge` is your `leafCoverage`, `rawAlpha` is alpha before the scale, and the picture
has eleven levels. (The function is `filteredCoverage`, in
`Shaders/Horizon/FilteredCoverage.h`.)

That brings a second trouble. Eight such cards lie one behind the other, each with a
coverage of 0.25. If each took a sample at random, together they would cover 1 − 0.75⁸ = 90
% of the pixel. But the graphics card takes the *same* sample for the same alpha every time,
and all eight together cover 25 %. So the shader chooses the samples itself. `gl_SampleMask`
is an array of bits that it can write, one bit for each sample. A random number, made out of
the card, the plant and the pixel, decides about each. The pipeline's own alpha to coverage
is off then. In the finished engine this is the box **Decorrelate coarse samples**, or
`--leaf-decorrelation 0` and `1`. (With one sample there is no part of a pixel to give. There it
throws dice for the whole card: Chapter 40, [section 20](ForestsTheSkyThroughACrown.md#and-the-pines-before-the-line).)

</details>

### Equally green?

Turn the sky off once more, and press **Look at them**. The first three walls of each row
are equally dense now. **Are they equally green, too?** Look at the pine's row, the lowest,
from left to right. Then fly to its first wall, until one card fills the window.

<details>
<summary>What you see</summary>

From near the needles are green. From `VIEWPOINT` the same cards are bluer, and every wall a
little more than the one before it.

</details>

**Work it out:** from near you see the photograph itself. The other levels are means of its
texels, and at the edge of a needle some of those are clear. That is why somebody filled the
clear ones with a plain green, as you saw at Checkpoint 4. **Is it the right green?** The
walls can tell you.

<details>
<summary>Check your answer</summary>

No. It has more blue in it than the needles. And it is one and the same green in all three
pictures, so it can hardly be right for the ash, the oak and the pine.

The graphics card takes the mean of the colours and the mean of the alphas each for itself.
So for the colour, a clear texel counts as much as a needle.

Take two texels of a needle, (0.12, 0.18, 0.03) in linear light, and two clear ones, (0.06,
0.16, 0.07). Together they make (0.09, 0.17, 0.05), which has two thirds more blue than the
needle. Their alpha is 0.5, so it is drawn. (The pine's tint makes blue stronger still. That
is why you see it best there.)

</details>

If that is right, you can prove it: paint the clear texels pink. This function goes to file
scope, below `coverageScales`:

```cpp
// File scope, above the namespace block. Chapter 39 section 6: a leaf's picture with another colour under its clear texels,
// where nobody sees it.
static pf::scene::TextureImage withLeafColorUnderneath(pf::scene::TextureImage picture)
{
    const glm::vec3 paint(255.0f, 0.0f, 255.0f);   // for now: pink

    for (size_t i = 0; i < picture.pixels.size(); i += 4)
    {
        uint8_t* texel = &picture.pixels[i];
        if (texel[3] < 128)   // clear: it does not pass the cut
        {
            texel[0] = static_cast<uint8_t>(paint.r);
            texel[1] = static_cast<uint8_t>(paint.g);
            texel[2] = static_cast<uint8_t>(paint.b);
        }
    }
    return picture;
}
```

The graphics card gets the painted copy. In `RegisterProps`, in place of the line with `AddTexture`:

```cpp
        // Section 6: a leaf's picture with the leaf's own colour under its clear texels.
        if (auto result = m_sceneRenderer.AddTexture(withLeafColorUnderneath(world.GetTexture(texture)), uploaded); !result) { return result; }
```

and in `CreateLeafPlates` the same for the ash:

```cpp
    if (auto result = m_sceneRenderer.AddTexture(withLeafColorUnderneath(picture), texture); !result) { return result; }
```

### Checkpoint 15, second part: pink, and then green

**Predict:** what turns pink, the needles right before you or the walls far away?

Build. Sky off, 1x, **Show leaf plates**, **Look at them**. Then fly to the first wall of the ash.

<details>
<summary>What you see</summary>

The walls, and the farther away, the pinker. The pine's are violet, because its tint takes
away two thirds of the red. From near the leaves stay green, but they have a thin pink rim.
There the sampler mixes a texel of a leaf with a clear one beside it.

</details>

So that colour has to be the leaf's own. **Write it** in place of the line with the pink:
the mean colour of all texels with an alpha of 128 or more, in linear light, as the graphics
card takes its means. `pf::scene::srgbToLinear` and `linearToSrgb` take a whole colour, from
0 to 1.

<details>
<summary>The function, as it stands then</summary>

```cpp
// File scope, above the namespace block. Chapter 39 section 6: a leaf's picture with another colour under its clear texels,
// where nobody sees it. A mip level does: it takes the mean of the colours, whatever the alphas are, and mixes that colour into
// the leaf. So it is the leaf's own: the mean, in light, of the texels that pass the cut. A picture without clear texels stays
// as it is.
static pf::scene::TextureImage withLeafColorUnderneath(pf::scene::TextureImage picture)
{
    glm::vec3 sum(0.0f);
    float     count = 0.0f;
    for (size_t i = 0; i < picture.pixels.size(); i += 4)
    {
        const uint8_t* texel = &picture.pixels[i];
        if (texel[3] >= 128)   // leaf: it passes the cut
        {
            sum   += pf::scene::srgbToLinear(glm::vec3(texel[0], texel[1], texel[2]) / 255.0f);
            count += 1.0f;
        }
    }
    const glm::vec3 paint = pf::scene::linearToSrgb(sum / std::max(count, 1.0f)) * 255.0f + 0.5f;

    for (size_t i = 0; i < picture.pixels.size(); i += 4)
    {
        uint8_t* texel = &picture.pixels[i];
        if (texel[3] < 128)   // clear: it does not pass the cut
        {
            texel[0] = static_cast<uint8_t>(paint.r);
            texel[1] = static_cast<uint8_t>(paint.g);
            texel[2] = static_cast<uint8_t>(paint.b);
        }
    }
    return picture;
}
```

</details>

Build. Sky off, 1x, **Show leaf plates**, **Look at them**. Every row has one green now, on
all its walls and from near. Then turn the sky on, and press **Pines**. Its wood was
blue-green until now.

<details>
<summary>Another cure</summary>

You know it from Chapter 21: premultiplied colour. Multiply the colour of each texel by its
alpha before the smaller levels are made, and divide by the alpha again in the shader. In
such a mean a clear texel counts nothing. That is exact, but every shader that reads the
picture's colour has to divide.

</details>

---

## 7. Counting layers

A crown is cards behind cards. For each of them the graphics card runs your shader in every
pixel that the card covers, and most of the time the pixel is thrown away. How often does
that happen for one pixel? The picture does not tell. So make one that does.

Every layer adds a little to its pixel: red if it was drawn, and green as well if the cut
would have kept it.

**Work it out:** you start from the pipeline that cuts. Three of its settings have to change
so that all layers add up. Which ones? And one has to stay. Think of who hides whom, of how
two colours meet in one pixel, and of what happens to alpha.

<details>
<summary>Check your answer</summary>

- It must not write depth, or a layer hides the next.
- It blends additively: what comes is added to what is there (Chapter 21, section 5).
- It has no alpha to coverage. That would take samples away from the sum.

The depth *test* stays. A hill still hides the wood behind it.

</details>

`Leaf.frag.glsl` gets a second constant, below `CUTOUT`, and how much a layer adds, below
`outColor`:

```glsl
layout(constant_id = 1) const bool OVERDRAW = false;   // section 7: count layers instead of shading them

// Section 7: what one layer adds to the overdraw view's red (drawn) and green (kept).
const float LAYER = 1.0 / 64.0;
```

<a id="ch39-count-the-layers"></a>

### Attempt CH39-count-the-layers: one layer, one step

Write the shader's part, in place of the line `float cutoff = material.opacityThreshold;`.

- `cutoff` stays, as the first line of it.
- If `OVERDRAW` is set, the colour is (`LAYER`, `LAYER` or 0, 0, 1), and the shader is done.
- Green is for a layer that the cut keeps. It decides as the cut does. Bark and stand-ins
  have a threshold of 0, and are always kept.

**Acceptance:** Checkpoint 16.

**Transfer:** somebody forgets the first of the three settings, and depth is written. What
does the picture show then? Does it show too much, or too little?

<details>
<summary>Hint 1: why in this place</summary>

Above it alpha has been scaled for its mip level. Below it the cut throws pixels away. The
count has to know the first, and must not suffer the second.

</details>

<details>
<summary>Hint 2: what kept means</summary>

`alpha >= cutoff`. And what holds for a threshold of 0?

</details>

<details>
<summary>Hint 3: how to be done</summary>

`return` ends `main`.

</details>

<details>
<summary>Worked solution: the block</summary>

```glsl
    // Section 7: one layer drawn in red; in green too if it would be kept, below the test, as the shading.
    float cutoff = material.opacityThreshold;
    if (OVERDRAW)
    {
        bool kept = cutoff <= 0.0 || alpha >= cutoff;
        outColor  = vec4(LAYER, kept ? LAYER : 0.0, 0.0, 1.0);
        return;
    }
```

**The transfer.** Too little. The first card that is drawn writes its depth, over its whole
square, and after that only cards in front of it are counted. The crowns are dim and flat.

</details>

In `CreateLeafPipelines` the constants become two, in place of `Constants` and `entries`:

```cpp
    // Leaf.frag.glsl's two constants, CUTOUT and OVERDRAW (Chapter 15 section 11's way).
    struct Constants
    {
        VkBool32 cutout;
        VkBool32 overdraw;
    };
    const std::array<VkSpecializationMapEntry, 2> entries{ {
        { .constantID = 0, .offset = offsetof(Constants, cutout), .size = sizeof(VkBool32) },
        { .constantID = 1, .offset = offsetof(Constants, overdraw), .size = sizeof(VkBool32) },
    } };
```

the loop makes one more pipeline:

```cpp
        for (uint32_t mode = 0; mode < 3; ++mode)   // 0 opaque, 1 cut out, 2 overdraw
        {
            const Constants            values{ mode == 1 ? VK_TRUE : VK_FALSE, mode == 2 ? VK_TRUE : VK_FALSE };
```

and in the description one line changes, and one is new, after `.dynamicStates`:

```cpp
                .depthWrite             = mode != 2,   // section 7: counting hides nothing behind it

                .dynamicStates          = dynamicStates,
                .blend                  = mode == 2 ? BlendMode::Additive : BlendMode::Opaque,
```

In this view everything is counted, houses and rocks as well. So the lambda in `Record`
sends every run to `BindLeafRun`, and that takes the third pipeline:

```cpp
        // Chapter 39 section 3: a plant's run through the leaf pipelines, not the understory's; section 7: every
        // run, to count.
        if (m_leafMaterials[run.material].plant || m_plantSettings.overdraw)

    const uint32_t      mode = m_plantSettings.overdraw ? 2u : leaf.cutout ? 1u : 0u;
```

The count has to begin at black. But the terrain is drawn first, because its depth is
needed. So its colour is wiped away again, inside the pass.

**Write `clearColorAttachment`**, above `coverageScales`. It gets a command buffer, an
extent and a `VkClearColorValue`. It is Chapter 35's `clearDepth`, for the colour.

<details>
<summary><code>clearColorAttachment</code></summary>

```cpp
// File scope, above the namespace block. Chapter 39 section 7: the colour attachment set to one colour
// everywhere, from inside the rendering scope, as clearDepth sets the depth.
static void clearColorAttachment(VkCommandBuffer commandBuffer, VkExtent2D extent, const VkClearColorValue& color)
{
    const VkClearAttachment attachment{
        .aspectMask      = VK_IMAGE_ASPECT_COLOR_BIT,
        .colorAttachment = 0,
        .clearValue      = { .color = color },
    };
    const VkClearRect rect{ .rect = { { 0, 0 }, extent }, .baseArrayLayer = 0, .layerCount = 1 };
    vkCmdClearAttachments(commandBuffer, 1, &attachment, 1, &rect);
}
```

</details>

`Record` calls it right after the terrain, below the timestamp 3:

```cpp
    // Chapter 39 section 7: the overdraw view counts into black: what the terrain hides is still hidden, by
    // its depth, which stays.
    if (m_plantSettings.overdraw)
    {
        clearColorAttachment(commandBuffer, extent, VkClearColorValue{ { 0.0f, 0.0f, 0.0f, 1.0f } });
    }
```

The switch, after `showLeafPlates`:

```cpp
    bool         overdraw        = false;   // section 7: layers drawn and kept, in place of the picture
```

and the header's last lines on this page:

```cpp
    ImGui::Checkbox("Overdraw", &m_plantSettings.overdraw);
    if (m_plantSettings.overdraw)
    {
        ImGui::TextUnformatted("Red drawn, green kept, 1/64 a layer");
        ImGui::TextUnformatted("Raw (clamp): 1 34, 4 71, 16 137, 64 255");
    }
```

**Work it out:** where do the numbers in that text come from? A layer adds 1/64, the curve
**Raw (clamp)** leaves it alone, and then the sRGB curve makes a byte of it: 1.055 ·
x^(1/2.4) − 0.055, times 255. What is it for 4 layers?

<details>
<summary>Check your answer</summary>

x = 4 / 64 = 0.0625. 0.0625^(1/2.4) = 0.315, times 1.055 is 0.332, less 0.055 is 0.277.
Times 255 makes 71.

</details>

<a id="plants-distant-leaves-checkpoint"></a>

### Checkpoint 16: how many layers

**Predict:** which colour does a trunk have? And a crown in which every pixel draws ten
layers and keeps four?

Build, 1x, sky on, **Wood**, and tick **Overdraw**. If the window "Tone mapping" is not at
**Raw (clamp)** and 0 stops, set it so.

<details>
<summary>Check your prediction</summary>

Whatever a trunk draws is kept, so red and green are the same: a dim olive. The far
stand-ins are olive, too. The crown has red 10/64 and green 4/64: orange.

</details>

The ground and the sky are black. The crowns go from orange to yellow, and they are
brightest at the far edge of the wood, where many lie behind each other. A crown of cards
draws five to nine times as many layers as one of the solid trees of Chapter 37, and keeps
about two in five.

This is an upper bound. In the real picture a leaf writes its depth, and then the graphics
card can skip the shader for what comes behind it.

- Untick **Leaf-card trees**, and compare.
- Go through the levels 0, 1 and 2 by hand. This is the view in which the 1.6 of section 2
  was found.

---

Next in this chapter: [Part 3 — The understory](PlantsUnderstory.md).
