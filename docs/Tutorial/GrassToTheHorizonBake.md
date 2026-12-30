# 58 — Grass to the Horizon, page 2: what the capture knows

**Chapter 58's pages:** [1. Sections 1 to 3 — How much ground a field hides](58-Grass-To-The-Horizon.md) · **2.
Sections 4 and 5 — What the capture knows** · [3. Sections 6 and 7 — The canopy](GrassToTheHorizonCanopy.md) · [4.
Sections 8 to 10 — How far the cards go](GrassToTheHorizonReach.md).

Page 1 took two things on trust: a clump has an area of 0.123 m², and it has the same area
from every angle. This page gets the area out of the pictures of the clumps, for every
angle. It adds up what else the canopy needs, and puts all of it where the shader of the
ground can read it.

Nothing on the screen changes on this page. That is something you can check, to the byte,
and you do it twice. Leave the PowerShell window with the functions of page 1 open. The test
is at stage 2.

---

## 4. Reading the capture back

### What a picture of a clump knows

Chapter 46 has taken pictures of four clumps, each from 8 directions and at 7 angles of
height ([section 2 there](46-Capturing-Grass-Clumps.md#2-put-views-where-the-eye-goes)). That is 224 pictures of 128 × 128 pixels, and all of them
together are called the **capture**. They lie in the layers of three images:

- the first holds the height on the blade in red, and in alpha a 1 where a blade is;
- the second holds the normal;
- the third holds the normal of the blade's face, before it was rounded.

Each image has mip levels, down to a single pixel.

**Work it out:** alpha is 1 where a blade is, and 0 where none is. So what does the alpha of
a texel mean at mip level 3? And a card is 1.68 m² large. How do you get the area of the
clump on it?

<details>
<summary>Check your answer</summary>

A texel of level 3 is the mean of 8 × 8 pixels. So its alpha is the share of these pixels
that show a blade. The mean of all texels is the share of the card that the clump covers.
Times 1.68 m², that is its area.

</details>

So level 3 has the sums half done already. Each picture is only 16 × 16 texels large there.
All of them are 3 · 224 · 256 texels of 8 bytes, which is 1.3 MB, and they are read once.
And its 16 rows still tell the tips of a clump from its roots. A smaller level would mix
them.

Only Horizon asks for this copy. It takes its pictures once, in its first frame. The Grass
demo takes them again whenever you change the clumps, and then two frames in flight could
write into one buffer.

### The place of the copy

`GrassClumpAtlas::Record` draws level 0 of all pictures. Then a blit makes level 1 out of
level 0, the next makes level 2 out of level 1, and so on. After each blit there is a
barrier. It turns the new level from an image that is written into one that the next blit
may read. After the last blit, one barrier hands all eight levels to the fragment shaders.

The copy of level 3 goes between the last blit and this last barrier.

<a id="ch58-read-back"></a>

### Attempt CH58-read-back: what the last barrier must wait for

Three things have to happen in the right order:

1. A blit writes level 3, and then the copy reads it. The barrier after that blit names only
   the next *blit*, and a copy is another stage. So the copy gets a barrier of its own, from
   `BLIT` with `TRANSFER_WRITE` to `COPY` with `TRANSFER_READ`.
2. The copy reads level 3, and then the last barrier changes its layout. Today that barrier
   waits for `BLIT`, with `TRANSFER_READ | TRANSFER_WRITE`. **Which stages must it name now?
   And does the access change?**
3. The copy writes the buffer, and then the CPU reads it. You know this barrier from
   [Chapter 20, section 9](20-Compute-Fundamentals.md#9-reading-results-back-without-stalling). It goes from `COPY` to `HOST`. **Why does it not protect the
   copy from the change of layout as well?**

**Acceptance:** an answer to both questions. At Checkpoint 8 validation tells you whether
they are right.

**Transfer:** the Grass demo could ask for the copy, too, with one buffer for each frame in
flight. Then somebody pulls a slider, and the pictures are taken again, while the first copy
is still on its way. What has to travel with each copy?

<details>
<summary>Hint 1: what a change of layout does</summary>

It rewrites the whole image. Who has to be done before that?

</details>

<details>
<summary>Hint 2: whom a barrier holds back</summary>

Only what its second half names. In the third barrier that is the host.

</details>

<details>
<summary>Hint 3: the access</summary>

`TRANSFER_READ` is in the barrier already. What is missing is the stage that did the reading.

</details>

<details>
<summary>Worked solution: the last barrier</summary>

It waits for `BLIT | COPY` now, and the access stays. In `GrassClumpAtlas.cpp`, in `Record`,
the last barrier stands at the end of the loop over the images. It is the four lines from
`imageBarrier(cb, image.image, 0, GRASS_CLUMP_MIPS,` on. In their place come the first
barrier, the copy, and the last barrier with its new stages:

```cpp
        if (m_capture.buffer)
        {
            // Each mip's barrier above names BLIT as the only reader of the mip it wrote, so a copy, which is a COPY-stage
            // read, needs a dependency of its own.
            memoryBarrier(cb, VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                          VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
            const VkDeviceSize imageBytes = VkDeviceSize(GRASS_CLUMP_LAYERS) * GRASS_CAPTURE_SIDE * GRASS_CAPTURE_SIDE * 8;
            const VkBufferImageCopy copy{
                .bufferOffset = VkDeviceSize(&image - m_images.data()) * imageBytes,
                .imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, GRASS_CAPTURE_MIP, 0, GRASS_CLUMP_LAYERS},
                .imageExtent = {GRASS_CAPTURE_SIDE, GRASS_CAPTURE_SIDE, 1}};
            vkCmdCopyImageToBuffer(cb, image.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, m_capture.buffer, 1, &copy);
        }
        // BLIT | COPY: the layout change must wait for the copy's read of the image too. Without a copy (the Grass demo never
        // captures) the COPY stage waits for nothing, and naming it there costs nothing.
        imageBarrier(cb, image.image, 0, GRASS_CLUMP_MIPS, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_BLIT_BIT | VK_PIPELINE_STAGE_2_COPY_BIT,
                     VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT,
                     VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
```

The change of layout has to wait until the copy has read the image. That is only waiting, so
nothing new has to be said about the access. The barrier to the host does not help here. It
holds back the CPU, and the layout is changed by the graphics card.

If nobody has asked for a copy, `COPY` waits for nothing. So one barrier is right for both demos.

(The buffer gets one layer after the other, each as 16 rows of 16 texels. Row 0 is the top
of the picture, with the tips of the blades. `&image - m_images.data()` is the number of the
image, 0, 1 or 2.)

**The transfer.** A note of which pictures it was copied from. The old copy arrives first,
and without the note its sums would be taken for those of the new pictures. The atlas keeps
such a key already, to know when it must take new pictures.

</details>

### The sums

Three things are added up from the pictures:

- how much of its card a clump covers, at each of the seven angles;
- how high the grass is;
- what you see in each of the 16 rows, from the tips down to the roots: how much of the row
  is covered, how high on the blade that is, and where the blade faces.

**Work it out:** two texels stand side by side. One is full of blade, and its height on the
blade is 0.2. The other holds only a sliver, a tenth of the texel, and its height is 0.9.
The picture keeps the height *times* alpha, so 0.2 and 0.09. How high on the blade are these
two, on average? And what do you get if you divide each by its alpha first, and take the
mean of that?

<details>
<summary>Check your answer</summary>

(0.2 + 0.09) / (1 + 0.1) = 0.26. The other way gives (0.2 + 0.9) / 2 = 0.55, because then
the sliver counts as much as a whole texel. So add up first, and divide last. (That is why
Chapter 46 made the mip levels like this, [section 3 there](46-Capturing-Grass-Clumps.md#3-a-mip-is-not-a-new-material).)

</details>

In `Source/PillowFort/Demos/Grass/` make `GrassCanopyTable.h`. It says what comes out:

```cpp
///========================================================
/// @author Gary Yang
/// @brief The clump capture read back and folded on the CPU into what a canopy needs: coverage, height and facing
/// @copyright (C) Gary 2026
///========================================================
#pragma once
#include "Grass/GrassClumpSource.h"
#include <glm/glm.hpp>
#include <array>
#include <cstdint>
#include <vector>

namespace pf::demos::grass
{

// The capture is mip 3 of the three clump images: 16 x 16 texels a layer, small enough to read back and still fine
// enough to tell the clump's height rows apart.
inline constexpr uint32_t GRASS_CAPTURE_MIP = 3;
inline constexpr uint32_t GRASS_CAPTURE_SIDE = GRASS_CLUMP_TILE >> GRASS_CAPTURE_MIP;   // 16 rows of 16 texels
inline constexpr uint32_t GRASS_CAPTURE_HALVES =
    GRASS_CLUMP_ATTACHMENTS * GRASS_CLUMP_LAYERS * GRASS_CAPTURE_SIDE * GRASS_CAPTURE_SIDE * 4;

// Folded once, on the CPU. "Row" in `c`, `t`, `normal` and `face` is an image row of mip 3 at elevation row 1 (0 degrees):
// row 0 is the top of the image, which holds the blade tips.
struct GrassCanopyTable
{
    bool  valid = false;
    // Per elevation row: mean_v(coverage_v x side_v^2) / mean_v(side_v^2), so coverage x cardArea is exactly the mean over
    // the variants of (coverage_v x side_v^2) x E[scale^2], the area a clump projects. Not a product of two means.
    std::array<float, 7>      coverage{};
    std::array<float, 16>     c{};             // mean alpha of the image row, over the 32 layers of elevation row 1
    std::array<float, 16>     t{};             // sum of material.x / sum of alpha: where up the blade the row sits
    std::array<glm::vec3, 16> normal{};        // mean normal of the covered texels, in the view basis (right, up, toward the eye)
    std::array<glm::vec3, 16> face{};          // mean face normal, flipped toward the eye, same basis
    float     wholeT = 0.0f;                   // the same three means over all 16 rows
    glm::vec3 wholeNormal{ 0.0f };
    glm::vec3 wholeFace{ 0.0f };
    float     cardArea = 0.0f;                 // metres squared: mean bounds.w^2 times E[scale^2]
    float     layerHeight = 0.0f;              // metres: mean_v(side_v x covered image rows / 16) x E[scale], E[scale] = 1
    float     clumpsPerSquareMetre = 0.0f;
};

// The buffer GrassClumpAtlas::TakeCapture returns holds three images back to back (material, normal and depth, face
// normal), each of them layer after layer, each layer 16 rows of 16 texels, 4 halves a texel (red, green, blue, alpha), row
// 0 the top of the image: the bake flips y, so row 0 holds the blade tips. A layer is (variant * 7 + elevation row) * 8 +
// azimuth, as GrassClumpBake.vert.glsl decodes it. The images are premultiplied by coverage: the bake clears to 0 and writes
// alpha 1 where a blade covers, and the mips average, so alpha is the covered share of a texel and the other channels are
// their values times it. Only the material image's alpha is coverage; the normal image keeps depth in its alpha.
GrassCanopyTable foldCanopyTable(const std::vector<uint16_t>& halves, const GrassParameters& parameters);

} // namespace pf::demos::grass
```

(In these comments E[…] is the average over all clumps. No clump is exactly as large as its
picture. They are 0.6 to 1.4 times as large, and so their area is 1.05 times as large, on
average.)

The function that adds it up is long, but it is all loops over texels. In the same folder,
`GrassCanopyTable.cpp`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief The clump capture read back and folded on the CPU into what a canopy needs: coverage, height and facing
/// @copyright (C) Gary 2026
///========================================================
#include "PillowFort/Demos/Grass/GrassCanopyTable.h"
#include <glm/gtc/packing.hpp>
#include <algorithm>

namespace pf::demos::grass
{

GrassCanopyTable foldCanopyTable(const std::vector<uint16_t>& halves, const GrassParameters& parameters)
{
    constexpr uint32_t SIDE = GRASS_CAPTURE_SIDE;
    GrassCanopyTable table;
    if (halves.size() != GRASS_CAPTURE_HALVES) { return table; }
    auto texel = [&](uint32_t image, uint32_t layer, uint32_t y, uint32_t x)
    {
        const size_t base = ((size_t(image) * GRASS_CLUMP_LAYERS + layer) * SIDE * SIDE + size_t(y) * SIDE + x) * 4;
        return glm::vec4(glm::unpackHalf1x16(halves[base]), glm::unpackHalf1x16(halves[base + 1]),
                         glm::unpackHalf1x16(halves[base + 2]), glm::unpackHalf1x16(halves[base + 3]));
    };
    auto layerOf = [](uint32_t variant, uint32_t row, uint32_t azimuth)
    {
        return (variant * GRASS_CLUMP_ELEVATIONS + row) * GRASS_CLUMP_AZIMUTHS + azimuth;
    };

    // Each variant's card is a square of its own side, and its coverage is a share of that square. So the area a clump
    // projects is the mean over the variants of (coverage x side^2), not a product of two means. The table stores
    // coverage[row] = mean_v(coverage_v x side_v^2) / mean_v(side_v^2) and cardArea = mean_v(side_v^2) x E[scale^2], so
    // that coverage[row] x cardArea is exactly that mean area times E[scale^2], and nothing downstream has to know.
    std::array<double, GRASS_CLUMP_VARIANTS> sideOf{};
    double sideSquareSum = 0.0;
    for (uint32_t variant = 0; variant < GRASS_CLUMP_VARIANTS; ++variant)
    {
        sideOf[variant] = double(grassClumpBounds(parameters, variant).w);
        sideSquareSum += sideOf[variant] * sideOf[variant];
    }
    const double divisorSides = std::max(sideSquareSum, 1e-12);

    // The share of the view a clump covers, at each elevation.
    for (uint32_t row = 0; row < GRASS_CLUMP_ELEVATIONS; ++row)
    {
        double weighted = 0.0;
        for (uint32_t variant = 0; variant < GRASS_CLUMP_VARIANTS; ++variant)
        {
            double sum = 0.0;
            for (uint32_t azimuth = 0; azimuth < GRASS_CLUMP_AZIMUTHS; ++azimuth)
            {
                const uint32_t layer = layerOf(variant, row, azimuth);
                for (uint32_t y = 0; y < SIDE; ++y)
                {
                    for (uint32_t x = 0; x < SIDE; ++x) { sum += texel(0, layer, y, x).a; }
                }
            }
            const double coverage = sum / double(GRASS_CLUMP_AZIMUTHS * SIDE * SIDE);   // this variant's share of its own square
            weighted += coverage * sideOf[variant] * sideOf[variant];
        }
        table.coverage[row] = float(weighted / divisorSides);
    }

    // Elevation row 1 is 0 degrees, the view along the ground. The texels are premultiplied, so a mean over the covered
    // texels is a sum divided by the sum of alpha; dividing each texel by its own alpha first would weigh a sliver of a
    // texel like a full one.
    std::array<double, SIDE> alpha{}, tSum{};
    std::array<glm::dvec3, SIDE> normalSum{}, faceSum{};
    std::array<std::array<double, SIDE>, GRASS_CLUMP_VARIANTS> variantAlpha{};   // alpha summed over azimuths and texels
    for (uint32_t variant = 0; variant < GRASS_CLUMP_VARIANTS; ++variant)
    {
        for (uint32_t azimuth = 0; azimuth < GRASS_CLUMP_AZIMUTHS; ++azimuth)
        {
            const uint32_t layer = layerOf(variant, 1, azimuth);
            // The basis of this layer's view: its right, its up, and the direction toward the eye.
            const glm::vec3 direction = grassClumpDirection(azimuth, 1), right = grassClumpRight(azimuth);
            const glm::vec3 up = glm::cross(direction, right);
            for (uint32_t y = 0; y < SIDE; ++y)
            {
                for (uint32_t x = 0; x < SIDE; ++x)
                {
                    const glm::vec4 material = texel(0, layer, y, x);
                    if (material.a <= 0.0f) { continue; }
                    const glm::vec3 n = glm::vec3(texel(1, layer, y, x)), f = glm::vec3(texel(2, layer, y, x));
                    const glm::vec3 oriented = grassClumpOrientNormal(n, f, direction);   // as the fragment kernel orients it
                    const glm::vec3 flipped = glm::dot(f, direction) < 0.0f ? -f : f;     // and flips the face
                    alpha[y] += material.a;
                    variantAlpha[variant][y] += material.a;
                    tSum[y] += material.x;
                    normalSum[y] += glm::dvec3(glm::dot(oriented, right), glm::dot(oriented, up), glm::dot(oriented, direction));
                    faceSum[y] += glm::dvec3(glm::dot(flipped, right), glm::dot(flipped, up), glm::dot(flipped, direction));
                }
            }
        }
    }
    double totalAlpha = 0.0, totalT = 0.0;
    glm::dvec3 totalNormal(0.0), totalFace(0.0);
    for (uint32_t y = 0; y < SIDE; ++y)
    {
        table.c[y] = float(alpha[y] / double(GRASS_CLUMP_VARIANTS * GRASS_CLUMP_AZIMUTHS * SIDE));
        // A row nothing covers has no mean: its sums are 0, so the divisor only has to keep the division finite.
        const double divisor = std::max(alpha[y], 1e-12);
        table.t[y] = float(tSum[y] / divisor);
        table.normal[y] = glm::vec3(normalSum[y] / divisor);
        table.face[y] = glm::vec3(faceSum[y] / divisor);
        totalAlpha += alpha[y];
        totalT += tSum[y];
        totalNormal += normalSum[y];
        totalFace += faceSum[y];
    }
    const double total = std::max(totalAlpha, 1e-12);
    table.wholeT = float(totalT / total);
    table.wholeNormal = glm::vec3(totalNormal / total);
    table.wholeFace = glm::vec3(totalFace / total);

    // The covered height of a clump: for each variant, its side times the image rows from the first to the last whose mean
    // alpha (over the 8 azimuths and the 16 texels) is above 1e-4, as a share of the 16 rows; then the mean over the
    // variants. The generator's scale is 1 + clumpHeight (2u - 1) for u uniform, so E[scale] = 1.
    double height = 0.0;
    for (uint32_t variant = 0; variant < GRASS_CLUMP_VARIANTS; ++variant)
    {
        int first = -1, last = -1;
        for (uint32_t y = 0; y < SIDE; ++y)
        {
            if (variantAlpha[variant][y] / double(GRASS_CLUMP_AZIMUTHS * SIDE) > 1e-4)
            {
                if (first < 0) { first = int(y); }
                last = int(y);
            }
        }
        if (first >= 0) { height += sideOf[variant] * double(last - first + 1) / double(SIDE); }
    }
    table.layerHeight = float(height / double(GRASS_CLUMP_VARIANTS));

    // The card a clump stands for: the mean square of the capture's bounds, times the mean square of the scale the
    // generator draws, so E[scale^2] = 1 + clumpHeight^2 / 3. With coverage above, the product is the mean projected area.
    table.cardArea = float(sideSquareSum / double(GRASS_CLUMP_VARIANTS)) *
                     (1.0f + parameters.clumpHeight * parameters.clumpHeight / 3.0f);
    const float width = grassClumpWidth(parameters);
    table.clumpsPerSquareMetre = 1.0f / (width * width);
    table.valid = true;
    return table;
}

} // namespace pf::demos::grass
```

<details>
<summary>Two places in it that are easy to get wrong</summary>

- The four clumps have cards of different sizes. So the mean *area* is the mean of cover
  times size. It is not the mean cover times the mean size.
- The normals in the pictures point into the world. Here they are turned into the directions
  of the picture: right, up, and toward the eye. So they fit from wherever you look later.

</details>

### Asking for the copy

The atlas learns three things. `EnableCapture` asks for the copy. `Record` is told for which
frame it records. And `TakeCapture` hands the copy over, once that frame is done. In
`GrassClumpAtlas.h`, below `#include <array>`:

```cpp
#include <cstdint>
#include <vector>
```

In place of the two lines that declare `Record`:

```cpp
    // Chapter 58 section 4: asks for mip 3 of every layer to be copied to a host buffer once per bake. Only Horizon asks:
    // the Grass demo rebakes when its source changes, and a buffer shared by the frames in flight would be written by two.
    InitializationResult EnableCapture();
    // frameIndex is the frame slot the commands are recorded for; TakeCapture reads the copy back for that slot. Only a
    // capturing atlas uses it, so callers that never capture (the Grass demo's tests) leave it at 0.
    void Record(VkCommandBuffer commandBuffer, VkPipelineLayout layout, VkDescriptorSet grassSet,
                VkShaderStageFlags pushStages, uint32_t frameIndex = 0);
    // True once per bake, after the fence of the frame that recorded it; halves are laid out as GrassCanopyTable.h says.
    bool TakeCapture(uint32_t frameIndex, std::vector<uint16_t>& halves);
```

Right below `bool m_dirty = true;`:

```cpp
    vulkan_graphics::AllocatedBuffer m_capture{};   // Chapter 58 section 4: the host buffer, empty unless EnableCapture ran
    uint32_t m_captureFrame = 0;                    // the frame slot that recorded the copy
    bool m_capturePending = false;                  // recorded, not yet taken
```

In `GrassClumpAtlas.cpp`, below `#include "PillowFort/Demos/Grass/GrassClumpAtlas.h"`:

```cpp
#include "PillowFort/Demos/Grass/GrassCanopyTable.h"
#include "PillowFort/ErrorReporting/Log.h"
```

Below the function `PrepareSource` comes the one that asks. The buffer is made as in Chapter 20:

```cpp
InitializationResult GrassClumpAtlas::EnableCapture()
{
    if (!m_context.device) { return InitializationResult::failure("Enabling the grass capture readback needs an initialized atlas."); }
    if (m_capture.buffer) { return InitializationResult::success(); }
    m_capture = createReadbackBuffer(m_context, VkDeviceSize(GRASS_CAPTURE_HALVES) * sizeof(uint16_t));
    if (!m_capture.buffer) { return InitializationResult::failure("Allocating the grass capture readback buffer failed."); }
    return InitializationResult::success();
}
```

`Record` begins with its new parameter:

```cpp
void GrassClumpAtlas::Record(VkCommandBuffer cb, VkPipelineLayout layout, VkDescriptorSet grassSet,
                             VkShaderStageFlags stages, uint32_t frameIndex)
```

In the middle of `Record` belongs the solution of the attempt. At its end, above
`m_dirty = false;`, comes the barrier for the CPU, and a note of the frame:

```cpp
    if (m_capture.buffer)
    {
        // The copies' writes to the buffer, made available to the host, which reads it after this frame's fence: Chapter 20,
        // section 9's barrier. No positive control can show it: sync validation does not look across a host fence wait
        // (Chapter 36 section 8), so it is argued by Chapter 4's three questions (who wrote, who reads, what must be visible).
        memoryBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
        m_captureFrame = frameIndex;
        m_capturePending = true;
    }
```

Below `Record`:

```cpp
bool GrassClumpAtlas::TakeCapture(uint32_t frameIndex, std::vector<uint16_t>& halves)
{
    if (!m_capturePending || m_captureFrame != frameIndex) { return false; }
    halves.resize(GRASS_CAPTURE_HALVES);
    if (auto result = readBuffer(m_context, m_capture, halves.data(), VkDeviceSize(GRASS_CAPTURE_HALVES) * sizeof(uint16_t));
        !result)
    {
        Log::error(result.message());
        return false;
    }
    m_capturePending = false;
    return true;
}
```

And in `Shutdown`, below `destroyImage(m_context, m_depth);`:

```cpp
    destroyBuffer(m_context, m_capture);
    m_capturePending = false;
```

`GrassField` owns the atlas. It passes the wish on, and keeps the sums. In `GrassField.h`,
below `#include "PillowFort/Demos/Demo.h"`:

```cpp
#include "PillowFort/Demos/Grass/GrassCanopyTable.h"
```

Below the line that declares `Statistics()`:

```cpp
    // Chapter 58 section 4: asks the clump bake to be read back and folded into CanopyTable(); only Horizon asks.
    InitializationResult CaptureCanopyStatistics() { return m_atlas.EnableCapture(); }
    const GrassCanopyTable& CanopyTable() const { return m_canopyTable; }
```

Right below `GrassStatistics                  m_statistics;`:

```cpp
    GrassCanopyTable                 m_canopyTable;          // Chapter 58 section 4: folded once, after the bake's frame
    GrassParameters                  m_canopyParameters{};   // the parameters the capture was baked from
    std::vector<uint16_t>            m_captureHalves;
```

The sums need the sizes of the clumps that were in the pictures. In `GrassField.cpp`, in
`Prepare`, below `m_dispatchClumps[frameIndex] = maximumClumps;`:

```cpp
    // Horizon never rebakes, so the latest prepared parameters are the ones the atlas was baked from.
    m_canopyParameters = prepared;
```

`ReadStatistics` runs in every frame, right after the fence of this frame's slot. So it can
take the copy. At its top:

```cpp
    // The bake's copy arrives once, after the fence of the slot that recorded it.
    if (m_atlas.TakeCapture(frameIndex, m_captureHalves))
    {
        m_canopyTable = foldCanopyTable(m_captureHalves, m_canopyParameters);
        int firstRow = -1, lastRow = -1;
        for (int row = 0; row < int(m_canopyTable.c.size()); ++row)
        {
            if (m_canopyTable.c[row] > 1e-4f)
            {
                if (firstRow < 0) { firstRow = row; }
                lastRow = row;
            }
        }
        Log::info(std::format("Canopy table: coverage at 0 degrees {:.5f}, rows with cover {}..{} (0 = the tips), card area {:.5f} m^2, layer height {:.5f} m, {:.5f} clumps per square metre",
                              m_canopyTable.coverage[1], firstRow, lastRow, m_canopyTable.cardArea,
                              m_canopyTable.layerHeight, m_canopyTable.clumpsPerSquareMetre).c_str());
    }
```

The first line of `Generate`:

```cpp
    m_atlas.Record(commandBuffer, m_pipelineLayout, m_grassSets[frameIndex], GRASS_STAGES, frameIndex);
```

In `Shutdown`, below `m_islandPush = {};`:

```cpp
    m_canopyTable = {};   // Chapter 58 section 4: a detached field has no table
```

And Horizon asks. In `CoastalArea.cpp`, in `Initialize`, below the line that calls
`m_grass.Initialize`:

```cpp
    if (auto result = m_grass.CaptureCanopyStatistics(); !result) { Shutdown(); return result; }   // Chapter 58 section 4
```

### Checkpoint 7: a capture made by hand

Raise the stage, and call `Test-Canopy`:

```cpp
#define PF_TEST_STAGE 3   // raised in each section of Chapter 58
```

The new lines:

```text
layer height 0.885131 m
card area 1.68387 m^2, 2.25 clumps per square metre
PASS: grass canopy, stage 3 (47 checks)
```

The test fills a buffer by hand, as the copy would, with clumps whose sums it knows. (So
this grass is 0.89 m high. The island's is not.) Set `GRASS_CANOPY_TEST_CONTROL` to 2, and
the test divides each texel by its alpha first, as in the question above. One check fails,
and it is the one about `t`, the height on the blade. Set the number back to 0.

### Checkpoint 8: one line in the log

Now the pictures that the graphics card has taken:

```powershell
Build-Program
Start-Horizon --frames 10
```

In the log stands one new line:

```text
[INFO] Canopy table: coverage at 0 degrees 0.07303, rows with cover 3..12 (0 = the tips), card area 1.68387 m^2, layer height 0.70818 m, 2.25000 clumps per square metre
```

**Read it.** How large is a clump, seen along the ground? How high is the grass? And the
line comes in the third frame. Why not in the first, when the pictures are taken?

<details>
<summary>Check your answers</summary>

0.07303 · 1.68387 m² = 0.123 m². There is the number of section 2. The grass is 0.71 m high.
(Only the rows 3 to 12 hold blades, because the card is larger than the clump.)

The copy is recorded in the first frame. The CPU may read it only when that frame is done.
It waits for that fence when the slot comes round again, and with two frames in flight that
is the third frame.

</details>

If the line is missing, `CoastalArea::Initialize` has not asked for the copy. And look once
more at `Generate`: does it hand on `frameIndex`? Without it you still get the line here,
because the first frame has the slot 0. But after a change of demo the copy could be read
too early, and nobody would tell you.

**Nothing else may have changed.** One more function for your window compares a view with
the build that you kept. It lets each program draw 90 frames, with a clock that ticks the
same for both, and compares three of the pictures to the byte:

```powershell
function Compare-WithBefore($views, $flags = @())
{
    foreach ($view in $views)
    {
        foreach ($run in '..\SandboxGame-before-58', '.\Build\Artifacts\Release\SandboxGame')
        {
            $before = $run -like '*before*'
            & "$run\SandboxGame.exe" --demo Horizon --horizon-view $view --msaa 4 --width 1920 --height 1080 `
                --fixed-dt 0.016666667 --frames 90 --sequence $(if ($before) { 'Build\58-before' } else { 'Build\58-now' }) `
                --sequence-first 30 --sequence-last 90 --sequence-every 30 $(if (-not $before) { $flags })
            if ($LASTEXITCODE -ne 0) { throw "$run stopped with an error." }
        }
        foreach ($picture in Get-ChildItem .\Build\58-before -Filter *.bmp)
        {
            $same = (Get-FileHash $picture.FullName).Hash -eq (Get-FileHash ".\Build\58-now\$($picture.Name)").Hash
            "$view, $($picture.Name): $(if ($same) { 'the same' } else { 'DIFFERENT' })"
        }
    }
}
```

```powershell
Compare-WithBefore 'Wind edge'
```

It must say `the same` three times.

**And your barriers?** Make both mistakes of the attempt, one after the other, and run the
Debug build. It has validation. **Predict** each time: who reads or writes too early?

- **A:** the barrier before the copy names `BLIT` as its second stage, in place of `COPY`.
- **B:** the last barrier waits only for `BLIT`.

```powershell
Build-Program 'Debug'
.\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe --demo Horizon --horizon-view 'Wind edge' --msaa 4 --frames 10
```

<details>
<summary>What validation says</summary>

- **A:** `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdCopyImageToBuffer`, three times, once for
  each image. The copy reads level 3 while the barrier after the blit may still be changing
  it.
- **B:** `SYNC-HAZARD-WRITE-AFTER-READ` at `vkCmdPipelineBarrier2`, three times. The change
  of layout writes what the copy is still reading.

The barrier to the CPU cannot be tested like that. Validation does not look across a fence.
So for that one you have only the three questions of [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer): who wrote,
who reads, and what must be visible?

</details>

Put both back. A right program prints what it printed before this chapter: a notice about
the settings of validation, and two `WARNING-Shader-OutputNotConsumed`.

---

## 5. The table and its block

The shader of the ground needs these sums. It also needs the settings of the grass: where it
gets sparse, how far the cards go, its colors, and its light. The sums stay as they are. The
settings may change in every frame, from the panel. One uniform block holds both, and it is
written once in every frame. It becomes binding 10 of the island's set.

**Work it out:** two frames are in flight, but there is only one island's set, and so only
one such buffer. The CPU makes the numbers for the next frame while the graphics card may
still draw the last one. How can one buffer be enough?

<details>
<summary>Check your answer</summary>

It is enough if the CPU does not write into it. `vkCmdUpdateBuffer` puts the bytes into the
command buffer, and the graphics card copies them when it gets there. A barrier can make it
wait until the last frame has read the old ones. The small plants get their numbers in this
way, too (Chapter 39, [section 9](PlantsUnderstory.md#9-planted-by-the-gpu)).

</details>

In `Shaders/Horizon/` make `GrassCanopyBlock.h`. Everything that the canopy will ever read
has its place in it from the start. It is made of `vec4`s only, so C++ and GLSL put every
number at the same place. The last lines check that:

```cpp
///========================================================
/// @author Gary Yang
/// @brief Chapter 58: the grass canopy's uniform block, shared by the terrain's fragment shader and C++
/// @copyright (C) Gary 2026
///========================================================
/* Shaders/Horizon/GrassCanopyBlock.h - Chapter 58 section 5: the block the terrain's fragment shader reads to draw the grass
   beyond the blades' reach. GLSL includes it as "GrassCanopyBlock.h", C++ as "Horizon/GrassCanopyBlock.h".

   One uniform buffer, binding 10 of the island's set (Terrain), written once a frame with vkCmdUpdateBuffer. Every member is a
   vec4 or an array of vec4, so the std140 layout (Chapter 8, section 8) and the C++ struct agree without a padding word.

   Every field is born here, with the whole of the chapter's reading in mind: later sections change what the CPU puts in them
   and what the shader does with them, never this layout. */
#ifndef PF_GRASS_CANOPY_BLOCK_H
#define PF_GRASS_CANOPY_BLOCK_H

#include "SharedShaderTypes.h"   /* the vec4 alias, on the C++ side */

#ifdef __cplusplus
    #include <cstddef>
    namespace pf::demos::horizon {
    using shared::vec4;
#endif

struct GrassCanopyBlock
{
    vec4 schedule;       /* x densityStart, y densityEnd (0 already resolved to maxDistance, as grassPopulationDensity does),
                            z farDensity, w fadeBand: the rank fade of grassPopulationCoverage */
    vec4 reach;          /* x maxDistance; y the cards' outer fade band, max(morphBand, 1) as grassPopulationReach resolves it;
                            z clumps per square metre; w the card area, metres squared */
    vec4 control;        /* x 1 when the canopy draws; y 1 for the cover view; z the grass's debug view; w the mean dryness,
                            clumpDryness / 2 */
    vec4 affinity;       /* the island push's groundAffinity: grass, soil, sand, the density kept under a closed canopy */
    vec4 conditions;     /* the island push's conditions: sea level; minimum and full dry height above it; minimum up normal */
    vec4 rootColor;      /* rgb linear; w roughness */
    vec4 tipColor;       /* rgb linear; w rootRoughness */
    vec4 dryColor;       /* rgb linear; w specular */
    vec4 light;          /* x translucency, y rootOcclusion, z highlightModel, w gustBrightness */
    vec4 coverage[2];    /* the capture's mean alpha by elevation row: [0] rows 0 to 3, [1] rows 4 to 6 (w unused) */
    vec4 rows[16];       /* per image row of the capture, 0 the blade tips: x c, y t (zw unused) */
    vec4 rowNormal[16];  /* xyz the row's mean normal in the view basis (right, up, toward the eye) */
    vec4 rowFace[16];    /* xyz the row's mean face normal, flipped toward the eye, same basis */
    vec4 wholeNormal;    /* xyz the whole clump's mean normal; w the whole clump's t */
    vec4 wholeFace;      /* xyz the whole clump's mean face normal; w the clump's covered height in metres (the table's layerHeight),
                            which section 7's march reads */
};

#ifdef __cplusplus
    static_assert(sizeof(GrassCanopyBlock) == 976, "GrassCanopyBlock layout drifted: 61 vec4.");
    static_assert(offsetof(GrassCanopyBlock, schedule) == 0, "GrassCanopyBlock alignment drifted.");
    static_assert(offsetof(GrassCanopyBlock, reach) == 16, "GrassCanopyBlock alignment drifted.");
    static_assert(offsetof(GrassCanopyBlock, control) == 32, "GrassCanopyBlock alignment drifted.");
    static_assert(offsetof(GrassCanopyBlock, affinity) == 48, "GrassCanopyBlock alignment drifted.");
    static_assert(offsetof(GrassCanopyBlock, conditions) == 64, "GrassCanopyBlock alignment drifted.");
    static_assert(offsetof(GrassCanopyBlock, rootColor) == 80, "GrassCanopyBlock alignment drifted.");
    static_assert(offsetof(GrassCanopyBlock, tipColor) == 96, "GrassCanopyBlock alignment drifted.");
    static_assert(offsetof(GrassCanopyBlock, dryColor) == 112, "GrassCanopyBlock alignment drifted.");
    static_assert(offsetof(GrassCanopyBlock, light) == 128, "GrassCanopyBlock alignment drifted.");
    static_assert(offsetof(GrassCanopyBlock, coverage) == 144, "GrassCanopyBlock alignment drifted.");
    static_assert(offsetof(GrassCanopyBlock, rows) == 176, "GrassCanopyBlock alignment drifted.");
    static_assert(offsetof(GrassCanopyBlock, rowNormal) == 432, "GrassCanopyBlock alignment drifted.");
    static_assert(offsetof(GrassCanopyBlock, rowFace) == 688, "GrassCanopyBlock alignment drifted.");
    static_assert(offsetof(GrassCanopyBlock, wholeNormal) == 944, "GrassCanopyBlock alignment drifted.");
    static_assert(offsetof(GrassCanopyBlock, wholeFace) == 960, "GrassCanopyBlock alignment drifted.");
    }
#endif

#endif
```

<a id="ch58-the-block"></a>

### Attempt CH58-the-block: two barriers around an update

Write `Terrain::RecordCanopy(VkCommandBuffer, const GrassCanopyBlock&)
const`. It writes the whole block with `vkCmdUpdateBuffer`, between two barriers. To Vulkan
the update is a transfer write in the stage `CLEAR`. And only one shader will ever read this
binding: the fragment shader of the ground.

- **(a)** stands before the update. The last frame may still be reading the block.
- **(b)** stands after it. The ground of this frame must see the new numbers.

Which stage and which access does each of them name, on both sides? The other uploads into
this set name `ISLAND_READERS`, which is vertex, fragment and compute. **What would that
cost here?**

**Acceptance:** at Checkpoint 9 the pictures are still the same. Whether (a) and (b) are
right, validation can tell you in section 7, when a shader reads the block for the first
time.

**Transfer:** `vkCmdUpdateBuffer` takes at most 65,536 bytes. What would you do if the block
got larger than that?

<details>
<summary>Hint 1: reading leaves nothing behind</summary>

A write that comes after a read has to wait for it. But nothing has to be made visible.

</details>

<details>
<summary>Hint 2: who has to wait</summary>

All that comes later in the frame and runs in a stage that the barrier names. What does
Horizon do after this, in its vertex shaders and in its compute passes?

</details>

<details>
<summary>Hint 3: how often</summary>

`ISLAND_READERS` is for uploads that happen once, when the demo starts. How often does this
one happen?

</details>

<details>
<summary>Worked solution: <code>RecordCanopy</code></summary>

In `Terrain.cpp`, above `void Terrain::Record(`:

```cpp
// Chapter 58 section 5: Chapter 39 section 9's pattern (Understory.cpp), for a uniform block. A clear-stage write is what
// vkCmdUpdateBuffer is to synchronization: the spec files it with the clear commands. Only the terrain's canopy fragment
// shader reads binding 10, so both barriers name the fragment stage and no other: naming every stage that reads the island
// set would order each vertex and compute stage of every Horizon frame behind the write, canopy off included.
void Terrain::RecordCanopy(VkCommandBuffer commandBuffer, const GrassCanopyBlock& block) const
{
    // (a) Last frame's terrain may still be reading this block in its fragment shader: this slot's fence is the frame
    //     before last's, and no barrier since names the clear stage as a destination, so the update waits for those reads
    //     here: a write after reads, an execution dependency only. Sync validation may stay silent without it at 4x MSAA
    //     with the shoreline's optics on: that pass's ALL_GRAPHICS barrier (Chapter 43) can be read as covering the clear
    //     stage, which the spec's ALL_GRAPHICS does not include. So this barrier is argued, not shown by a quiet layer.
    memoryBarrier(commandBuffer, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_NONE);
    vkCmdUpdateBuffer(commandBuffer, m_canopyBlock.buffer, 0, sizeof(GrassCanopyBlock), &block);
    // (b) What the update wrote, visible to the fragment stage's uniform reads.
    memoryBarrier(commandBuffer, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_UNIFORM_READ_BIT);
}
```

(a) goes from `FRAGMENT_SHADER` to `CLEAR`, with no access at all. (b) goes from `CLEAR`
with `TRANSFER_WRITE` to `FRAGMENT_SHADER` with `UNIFORM_READ`.

With all three stages in (b), every vertex shader and every compute pass that comes later
would wait for this update, in every frame: the ground, the grass, the plants, the sea. And
none of them reads the block.

(The comment at (a) says that validation may stay silent without it. In section 7 you see
when it does, and when it does not.)

**The transfer.** Then the CPU writes into a buffer of its own, one for each frame in
flight, and `vkCmdCopyBuffer` copies it. Both barriers name `COPY` in place of `CLEAR`.

</details>

### Room for it in the set

In `Terrain.h`, above `#include "Horizon/HorizonTypes.h"`:

```cpp
#include "Horizon/GrassCanopyBlock.h"   // Chapter 58 section 5: RecordCanopy
```

Below the declaration of `DrawConstants`:

```cpp
    // Chapter 58 section 5: writes the grass canopy's block (island set, binding 10) with vkCmdUpdateBuffer, outside any render pass.
    void                  RecordCanopy(VkCommandBuffer commandBuffer, const GrassCanopyBlock& block) const;
```

Below `vulkan_graphics::AllocatedBuffer m_coastalOceanParameters;`:

```cpp
    vulkan_graphics::AllocatedBuffer m_canopyBlock;   // Chapter 58 section 5: island set binding 10
```

In `Terrain.cpp`, in `Shutdown`, below `destroyBuffer(m_context,m_coastalOceanParameters);`:

```cpp
    destroyBuffer(m_context, m_canopyBlock);                       // Chapter 58 section 5
```

In `CreateIslandSet`, above `std::array<VkDescriptorSetLayoutBinding, 10> bindings{};`, the
buffer is made. It begins with zeros, and a block of zeros draws nothing:

```cpp
    // Chapter 58 section 5: binding 10, the grass canopy's block. Zeros, so nothing draws (control.x is 0) until the first
    // RecordCanopy; TRANSFER_DST because vkCmdUpdateBuffer writes it each frame.
    m_canopyBlock = createBuffer(m_context, sizeof(GrassCanopyBlock),
        VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
    if (!m_canopyBlock.buffer || !m_canopyBlock.mapped)
    {
        return InitializationResult::failure("Grass canopy block allocation failed.");
    }
    std::memset(m_canopyBlock.mapped, 0, sizeof(GrassCanopyBlock));
    if (vmaFlushAllocation(m_context.allocator, m_canopyBlock.allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        return InitializationResult::failure("Grass canopy block flush failed.");
    }
```

That line itself grows by one:

```cpp
    std::array<VkDescriptorSetLayoutBinding, 11> bindings{};
```

In the loop below it, the line that begins with `binding == 9 ?`:

```cpp
                binding >= 9 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
```

In place of `std::array<VkWriteDescriptorSet, 10> writes{};`:

```cpp
    const VkDescriptorBufferInfo canopy{m_canopyBlock.buffer, 0, VK_WHOLE_SIZE};
    std::array<VkWriteDescriptorSet, 11> writes{};
```

And in the loop below that, the line with `.pBufferInfo`:

```cpp
            .pBufferInfo = binding == 9 ? &parameters : binding == 10 ? &canopy : nullptr,
```

### Filling it

In `CoastalArea.h`, above the class `CoastalArea`:

```cpp
// Chapter 58 section 5: the terrain's canopy block from this frame's packed grass parameters (the colours already linear),
// the island push's habitat inputs and the folded capture. `draws` false gives the zero block, which draws nothing; `coverView` sets the cover view's flag, which only a drawing block carries. A free
// function so the supplied test can call it without a device.
GrassCanopyBlock makeGrassCanopyBlock(const grass::GrassParameters& packed, const grass::IslandGrassPush& push,
                                      const grass::GrassCanopyTable& table, bool coverView, bool draws);
```

In `CoastalArea.cpp`, above `CoastalArea::Prepare`. Two settings of the grass mean something
special at 0, and here it is written out:

```cpp
// Chapter 58 section 5. The two resolutions below are the grass kernel's own, written out: densityEnd as
// grassPopulationDensity resolves it, and the cards' outer fade band as grassPopulationReach does (GrassClumpSource.h).
GrassCanopyBlock makeGrassCanopyBlock(const grass::GrassParameters& packed, const grass::IslandGrassPush& push,
                                      const grass::GrassCanopyTable& table, bool coverView, bool draws)
{
    GrassCanopyBlock block{};
    if (!draws) { return block; }
    const float densityEnd = packed.densityEnd > 0.0f ? packed.densityEnd : packed.maxDistance;
    block.schedule = { packed.densityStart, densityEnd, packed.farDensity, packed.fadeBand };
    block.reach = { packed.maxDistance, std::max(packed.morphBand, 1.0f), table.clumpsPerSquareMetre, table.cardArea };
    block.control = { 1.0f, coverView ? 1.0f : 0.0f, float(packed.debugView), 0.5f * packed.clumpDryness };
    block.affinity = push.groundAffinity;
    block.conditions = push.conditions;
    block.rootColor = { packed.rootColor.x, packed.rootColor.y, packed.rootColor.z, packed.roughness };
    block.tipColor = { packed.tipColor.x, packed.tipColor.y, packed.tipColor.z, packed.rootRoughness };
    block.dryColor = { packed.dryColor.x, packed.dryColor.y, packed.dryColor.z, packed.specular };
    block.light = { packed.translucency, packed.rootOcclusion, float(packed.highlightModel), packed.gustBrightness };
    block.coverage[0] = { table.coverage[0], table.coverage[1], table.coverage[2], table.coverage[3] };
    block.coverage[1] = { table.coverage[4], table.coverage[5], table.coverage[6], 0.0f };
    for (size_t row = 0; row < table.c.size(); ++row)
    {
        block.rows[row] = { table.c[row], table.t[row], 0.0f, 0.0f };
        block.rowNormal[row] = glm::vec4(table.normal[row], 0.0f);
        block.rowFace[row] = glm::vec4(table.face[row], 0.0f);
    }
    block.wholeNormal = glm::vec4(table.wholeNormal, table.wholeT);
    block.wholeFace = glm::vec4(table.wholeFace, table.layerHeight);
    return block;
}
```

The block is written in every frame. If somebody unticks **Island grass**, it is all zeros.
So the canopy never stays behind when the grass is gone. In `Prepare`, below
`m_timestamps.Write(frame.commandBuffer, slot, 0);`:

```cpp
    // Chapter 58 section 5: the canopy's block, every frame, so a canopy never outlives its grass; zeros until the grass is on.
    GrassCanopyBlock canopy{};
```

Below `m_grass.Generate(frame.commandBuffer, slot);`:

```cpp
        canopy = makeGrassCanopyBlock(parameters, push, m_grass.CanopyTable(), false, m_grass.CanopyTable().valid);
```

Below the brace that closes this block, above `if (m_seaEnabled)`:

```cpp
    terrain.RecordCanopy(frame.commandBuffer, canopy);   // outside any render pass: Horizon begins the scene pass after Prepare
```

(An update is not allowed inside a render pass. `Prepare` runs before Horizon begins one.)

From the next stage on the test includes `CoastalArea.h`, and with it ImGui. In
`premake5.lua`, in the project of the test, this takes the place of the line with
`includedirs`:

```lua
        -- GrassField.h reaches GlfwWindow.h through Demo.h; from stage 4 CoastalArea.h reaches the sea's ImGui panels
        includedirs { "Vendor/GLFW/include", "Vendor/ImGui", "Vendor/ImGui/backends" }
```

### Checkpoint 9: sixty-one times four numbers

Raise the stage, and call `Test-Canopy`:

```cpp
#define PF_TEST_STAGE 4   // raised in each section of Chapter 58
```

There is only one new line, the last:

```text
PASS: grass canopy, stage 4 (68 checks)
```

It fills a block with numbers that it knows, and looks at every field. If a check fails, its
text names the field.

Then compare the pictures again, with `Build-Program` and `Compare-WithBefore 'Wind edge'`.
It says `the same` three times. The block is there in every frame, and no shader reads it
yet.

Next in this chapter: [Sections 6 and 7 — The canopy](GrassToTheHorizonCanopy.md).
