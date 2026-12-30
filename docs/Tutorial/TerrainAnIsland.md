# 36 — Terrain to the Horizon, page 2: an island, to the horizon

**Chapter 36's pages:** [1. Part 1 — Rings](36-Terrain-To-The-Horizon.md) · **2. Parts 2 and 3 — An island, to the horizon**.

Page 1 ended with hills of noise that reach the horizon, and a camera that stands on them.
What this chapter needs from earlier ones, and the table with all checkpoints, are in its
[header](36-Terrain-To-The-Horizon.md).

<a id="terrain-island"></a>

# Part 2 — An island (sections 7–10)

## 7. A heightmap, made by erosion

Noise makes hills. It does not make valleys that run into one another, or ridges, or a
coast, because water makes those. So from here on the large shapes come out of a file,
`Assets/Terrain/Island/Island.png`. It is on the `start` branch, and in this section you
type nothing. Open the file in any program that shows pictures. You see a dark grey island
in a sea that is nearly black. The higher the ground, the brighter it is, and the mountains
branch like trees.

A picture whose texels are heights is called a **heightmap**. **Work it out:**

1. The heights of this one lie between −200 m and 1,000 m. How high is one step if a texel
   has 8 bits? And if it has 16?
2. It has 4,096 × 4,096 texels, one for each 8 m. How wide is the map? How much memory does
   it take with 16 bits, and how much with all its mip levels?

<details>
<summary>Check your answers</summary>

1. 1,200 m in 255 steps are 4.7 m each. Every slope would be a staircase. In 65,535 steps
   they are 1.8 cm.
2. 32,768 m, nearly 33 km. The island in it is about 21 km wide, with sea around it. At two
   bytes a texel that is 33.6 million bytes, or 32 MB of 1,024 · 1,024 bytes each. The mip
   levels make a third more: 43 MB.

</details>

### Rain on a mountain of noise

A Python script has made it, `Assets/Terrain/make_island.py`, in four steps:

1. **The shape,** on a coarser grid with cells of 32 m: a coast about 10.5 km from the
   middle, bent in and out by noise, and mountains where a sum of octaves is high. This is
   Part 1's ground with an edge.
2. **Rain.** A million drops, one after the other. Each falls somewhere and runs downhill.
   The more steeply and the faster it runs, and the more water it has left, the more soil it
   can carry. If it carries less than that, it digs. If it carries more, it lays some down.
   In the sea it ends.
3. **Detail.** The grid is made four times as fine, with a smooth curve through the heights,
   and a little noise is added on land.
4. **The file.** −200 m becomes 0, and 1,000 m becomes 65,535.

**Work it out:** nobody tells the drops to make valleys that join, as those of real rivers
do. Why do they?

<details>
<summary>Check your answer</summary>

Where the ground is a little lower, more drops come together, and dig it deeper. So even
more of them come there. And a valley that is deeper draws the water of the smaller ones
beside it.

</details>

The function that does this, `erode`, is in the appendix.

<details>
<summary>If your <code>Island.png</code> is a small text file</summary>

Then Git has left you a pointer in its place. This happens only in the private repository.
The file has 17.5 MB, and lives in Git LFS there (Chapter 1, section 4). `git lfs pull`
fetches it. Build once more after that, so that `Assets/` is copied again. (One line in
`.gitattributes` marks a folder for Git LFS there:
`Assets/Terrain/Island/** filter=lfs diff=lfs merge=lfs -text`.)

</details>

<details>
<summary>If you want an island of your own</summary>

Run `python make_island.py` in the folder `Assets/Terrain/`. It needs nothing but Python 3,
about two minutes and up to 2.7 GiB of memory. It writes over all three pictures in
`Island/`. The other two are Chapter 38's, and belong to the island of the same run.
(`git restore Assets/Terrain/Island` brings back all three.) With `--quick` it only writes
small previews beside them, in seconds: `IslandQuick.png` and two more. These are the
numbers to turn:

```python
# The numbers the committed Island.png was made with. Change them and run again for another island.
SIZE          = 4096       # texels per side of the PNG
TEXEL         = 8.0        # metres per texel: the map is SIZE * TEXEL = 32,768 m across
WORK          = 1024       # cells per side of the grid steps 1 and 2 work on: 32 m each
SEED          = 36
ISLAND_RADIUS = 10500.0    # metres from the centre to the coast, on average
PEAK          = 950.0      # metres: the highest point after erosion, under the clouds' 1,500 m
SEA_FLOOR     = -160.0     # metres: the sea floor far from the coast
DROPLETS      = 1000000    # raindrops on erosion's finest grid (step 2), about one per cell; a quarter, and a
                           # sixteenth, of that on the grids 2 and 4 times coarser
HEIGHT_MIN    = -200.0     # metres stored as 0
HEIGHT_MAX    = 1000.0     # metres stored as 65535: steps of 1,200 / 65,535 = 1.8 cm
```

Even with the same numbers you do not get the same island, but one like it. The last bit of
some results differs from one Python or C library to the next, and a million drops make
something large out of that. All the numbers in this chapter and the next ones are measured
on the file that is there.

A heightmap out of another program works as well: grey, 16 bits, square. Section 8 has three
constants for its width and its two heights, and section 9 a fourth for its place. At its
edges it should be below the sea, because what is at the edge goes on for ever beyond it.
And its tops should stay below 1,400 m, where your camera stops.

</details>

---

## 8. The heightmap on the GPU

### Decoding it

Chapter 15's importer can read a PNG. **Work it out:** why is it no good for this one?

<details>
<summary>Check your answer</summary>

It makes 8 bits out of 16 (Chapter 15, section 4). There is your staircase of 4.7 m.

</details>

The library inside TinyUSDZ, `stb_image`, could read all 16 bits, but TinyUSDZ keeps its
functions to itself. What you can call is TinyUSDZ's own reader, and only the importer may
include that (Chapter 13, section 5). So a second function goes there. `UsdImport.h`
includes `<cstdint>` and `<vector>` for it:

```cpp
// Chapter 36: a grayscale image of 16 bits per texel, such as a heightmap.
struct GrayImage16
{
    uint32_t              width  = 0;
    uint32_t              height = 0;
    std::vector<uint16_t> texels;   // row by row from the top: width * height of them
};

// Chapter 36: decodes a 16-bit grayscale PNG with the stb_image inside TinyUSDZ, as Chapter 15's textures
// are. Fails, leaving `image` empty, when the file is missing, does not decode, or is not 16 bits.
InitializationResult ImportGrayImage16(const std::filesystem::path& file, GrayImage16& image);
```

And at the end of `UsdImport.cpp`, inside the namespace:

```cpp
// Chapter 36. TinyUSDZ asks stb_image for four channels whatever the file holds, so a gray texel comes back
// as gray, gray, gray, and opaque: the first of each four is the one to keep.
InitializationResult ImportGrayImage16(const std::filesystem::path& file, GrayImage16& image)
{
    image = {};
    std::ifstream stream(file, std::ios::binary);
    const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
    if (bytes.empty())
    {
        return InitializationResult::failure(std::format("{} not found.", toUtf8(file)));
    }
    auto decoded = tinyusdz::image::LoadImageFromMemory(bytes.data(), bytes.size(), toUtf8(file.filename()));
    if (!decoded)
    {
        return InitializationResult::failure(std::format("{} could not be decoded: {}", toUtf8(file.filename()),
                                                         decoded.error()));
    }
    const tinyusdz::Image& source = decoded.value().image;
    if (source.format != tinyusdz::Image::PixelFormat::UInt || source.bpp != 16 || source.channels < 1)
    {
        return InitializationResult::failure(std::format("{} is not a 16-bit image.", toUtf8(file.filename())));
    }

    image.width  = static_cast<uint32_t>(source.width);
    image.height = static_cast<uint32_t>(source.height);
    image.texels.resize(size_t(image.width) * image.height);
    const uint16_t* wide     = reinterpret_cast<const uint16_t*>(source.data.data());   // native byte order
    const size_t    channels = static_cast<size_t>(source.channels);
    for (size_t i = 0; i < image.texels.size(); ++i)
    {
        image.texels[i] = wide[i * channels];
    }
    return InitializationResult::success();
}
```

(The four channels take 128 MB for a moment. What stays are 32.)

### Loading it

`Terrain.h` gets three pieces:

```cpp
// Public, under HeightAt:
    // Section 8: the heightmap's side in texels; 0 when it could not be loaded and the noise stands in.
    uint32_t HeightmapSize() const { return m_hasHeightmap ? m_heightmapSize : 0; }

// Private, under CreatePipeline:
    void                 LoadHeightmap();                                        // section 8
    InitializationResult UploadHeightmap();                                      // section 8

// Private, at the end of the class:
    // Section 8: the heightmap's top level on the CPU, kept for HeightAt, and the image on the GPU.
    std::vector<uint16_t> m_heights;
    uint32_t              m_heightmapSize = 0;       // texels per side
    bool                  m_hasHeightmap  = false;   // false: a one-texel stand-in, and the noise alone
    VkImage               m_heightmap           = VK_NULL_HANDLE;
    VmaAllocation         m_heightmapAllocation = VK_NULL_HANDLE;
    VkImageView           m_heightmapView       = VK_NULL_HANDLE;
    VkSampler             m_heightmapSampler    = VK_NULL_HANDLE;
```

At the top of the namespace in `Terrain.cpp` stands what the numbers of the file mean:

```cpp
// Section 8: the heightmap Assets/Terrain/make_island.py writes, and what its numbers mean: the map's side in
// metres and the heights stored as 0 and as 65,535. For another map, change these to its own; section 9's
// MAP_ORIGIN says which point of the map the world's origin lies over.
constexpr const char* HEIGHTMAP_FILE = "Island.png";   // in Assets/Terrain/Island/, beside the executable
constexpr float       MAP_SIZE       = 32768.0f;       // metres: 4,096 texels of 8 m
constexpr float       HEIGHT_MIN     = -200.0f;        // metres, stored as 0
constexpr float       HEIGHT_MAX     = 1000.0f;        // metres, stored as 65,535
```

and its includes grow, for this section and the next. In place of the last two of them:

```cpp
#include "PillowFort/ErrorReporting/Log.h"
#include "PillowFort/UsdImport/UsdImport.h"
#include "PillowFort/VulkanGraphics/ExecutableFiles.h"
#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"

#include "Horizon/HorizonTypes.h"   // TerrainDraw, shared with the terrain's shaders

#include <algorithm>
#include <bit>
#include <cstring>
#include <filesystem>
#include <format>
#include <utility>
```

**Write it:** `LoadHeightmap`. It returns nothing, because nothing it can meet is a reason to stop.

- The file is `executableDirectory() / "Assets" / "Terrain" / "Island" / HEIGHTMAP_FILE`. It
  has to be square.
- If all is well, the heights go to `m_heights`, and `m_hasHeightmap` is true.
- If the file is missing or wrong, the demo should still run, over Part 1's noise. But from
  section 9 on a shader has a picture bound in any case, so there has to be one. What do you
  put into `m_heights` then?
- Each case writes a line into the log.

<details>
<summary><code>LoadHeightmap</code></summary>

```cpp
// Section 8: the file, decoded by the importer, which is the engine's only door to TinyUSDZ and its
// stb_image. Anything wrong is reported, not fatal: a one-texel stand-in keeps set 1 valid, and the
// shaders fall back to section 3's noise.
void Terrain::LoadHeightmap()
{
    const std::filesystem::path file = executableDirectory() / "Assets" / "Terrain" / "Island" / HEIGHTMAP_FILE;
    usd_import::GrayImage16 image;
    if (auto result = usd_import::ImportGrayImage16(file, image); !result)
    {
        Log::warning(std::format("No heightmap: {} The terrain is noise alone.", result.message()).c_str());
    }
    else if (image.width != image.height)
    {
        Log::warning(std::format("The heightmap is {} x {}, not square; the terrain is noise alone.",
                                 image.width, image.height).c_str());
    }
    else
    {
        m_heights       = std::move(image.texels);
        m_heightmapSize = image.width;
        m_hasHeightmap  = true;
        Log::info(std::format("Heightmap: {} x {} texels of {} m.", m_heightmapSize, m_heightmapSize,
                              MAP_SIZE / static_cast<float>(m_heightmapSize)).c_str());
        return;
    }
    m_heights       = { 0 };
    m_heightmapSize = 1;
    m_hasHeightmap  = false;
}
```

A stand-in of one texel is enough. Nobody will look at it.

</details>

`Initialize` calls it first, above the line with `CreatePipeline`:

```cpp
    LoadHeightmap();                                                            // section 8
```

And at the end of `DrawTerrainControls`:

```cpp
    // Section 8: what was loaded.
    const uint32_t size = m_terrain.HeightmapSize();
    if (size > 0) { ImGui::Text("Heightmap  %u x %u", size, size); }
    else          { ImGui::TextUnformatted("Heightmap  none: noise alone"); }
```

### Checkpoint 10: the file is read

Build and run. The log says `Heightmap: 4096 x 4096 texels of 8 m.`, and the panel says
**Heightmap 4096 x 4096**. The ground has not changed. (In a Debug build the start takes a
few seconds longer now. So does coming back from another demo, because `Setup` reads the
file again.)

If the panel says **none: noise alone**, the log says why.

### The image, and its mip levels

A ring far away has cells of 1,024 m, and the map has a texel every 8 m. So the graphics
card gets the mip levels, too: in each level a texel is the mean of 2 × 2 texels of the
level above.

You have written all of this once, as `uploadTexture` in Chapter 15, section 5: a staging
buffer, a copy into the top level, and from there a blit for each level below. **Write it**
again as `UploadHeightmap`. This is what differs:

- The format is `VK_FORMAT_R16_UNORM`, one number of 16 bits. A shader gets it as 0 to 1.
  Not every device has to filter this format and blit it, so ask
  (`vkGetPhysicalDeviceFormatProperties`), and return a failure if it cannot.
- The heights come from `m_heights`, and stay there. Section 9 needs them on the CPU.
- A barrier may cover several levels. `transitionLevels` is Chapter 15's
  `transitionMipLevel` with one more parameter, the number of levels.
- In the end it is the *vertex* shader that reads it.
- The sampler is linear, between the levels as well, and it clamps at the edges.

**Work it out** first, with Chapter 4's three questions. There are three barriers: before
the copy, before each blit, and at the end. What was written, who reads it next, and in
which layout?

<details>
<summary><code>transitionLevels</code> and <code>UploadHeightmap</code></summary>

```cpp
// File scope, above the namespace block. Section 8: Chapter 04's transitionImage for a range of mip levels,
// the way GpuTexture.cpp's transitionMipLevel does it for one.
static void transitionLevels(VkCommandBuffer commandBuffer, VkImage image, uint32_t firstLevel, uint32_t levels,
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
        .subresourceRange    = { VK_IMAGE_ASPECT_COLOR_BIT, firstLevel, levels, 0, 1 },
    };
    const VkDependencyInfo dependency{
        .sType                   = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers    = &barrier,
    };
    vkCmdPipelineBarrier2(commandBuffer, &dependency);
}
```

```cpp
// Section 8: an R16_UNORM image with every mip level, made on the GPU as Chapter 15's textures are: the top
// level copied in, each level below blitted, at half the size, from the one above.
InitializationResult Terrain::UploadHeightmap()
{
    // R16_UNORM is not one of the formats every Vulkan device must sample, filter, and blit, so ask.
    const VkFormat format = VK_FORMAT_R16_UNORM;
    VkFormatProperties properties{};
    vkGetPhysicalDeviceFormatProperties(m_context.physicalDevice, format, &properties);
    const VkFormatFeatureFlags needed = VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT
                                      | VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT
                                      | VK_FORMAT_FEATURE_TRANSFER_DST_BIT;
    if ((properties.optimalTilingFeatures & needed) != needed)
    {
        return InitializationResult::failure("This GPU cannot sample, filter, and blit R16_UNORM images.");
    }

    const uint32_t levels = std::bit_width(m_heightmapSize);   // 4,096 down to 1: 13 levels
    const VkImageCreateInfo imageInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = format,
        .extent        = { m_heightmapSize, m_heightmapSize, 1 },
        .mipLevels     = levels,
        .arrayLayers   = 1,
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocationInfo{ .usage = VMA_MEMORY_USAGE_AUTO };
    if (vmaCreateImage(m_context.allocator, &imageInfo, &allocationInfo, &m_heightmap, &m_heightmapAllocation,
                       nullptr) != VK_SUCCESS)
    {
        return InitializationResult::failure("vmaCreateImage failed for the heightmap.");
    }

    const VkDeviceSize size    = m_heights.size() * sizeof(uint16_t);
    AllocatedBuffer    staging = createBuffer(m_context, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
    if (staging.buffer == VK_NULL_HANDLE || staging.mapped == nullptr)
    {
        destroyBuffer(m_context, staging);
        return InitializationResult::failure("Creating the heightmap's staging buffer failed.");
    }
    std::memcpy(staging.mapped, m_heights.data(), static_cast<size_t>(size));
    if (vmaFlushAllocation(m_context.allocator, staging.allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        destroyBuffer(m_context, staging);
        return InitializationResult::failure("Flushing the heightmap's staging buffer failed.");
    }

    const InitializationResult uploaded = immediateSubmit(m_context, [&](VkCommandBuffer commandBuffer) {
        // (1) What is written: every level, by the copy or a blit. Who reads it next: nothing yet; the
        //     image is new, so there is nothing to wait for. The layout: from nothing to TRANSFER_DST.
        transitionLevels(commandBuffer, m_heightmap, 0, levels,
                         VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                         VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                         VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);

        const VkBufferImageCopy region{
            .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
            .imageExtent      = { m_heightmapSize, m_heightmapSize, 1 },
        };
        vkCmdCopyBufferToImage(commandBuffer, staging.buffer, m_heightmap, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               1, &region);

        int32_t side = static_cast<int32_t>(m_heightmapSize);
        for (uint32_t level = 1; level < levels; ++level)
        {
            // (2) What was written: the level above, by the copy or the blit before. Who reads it next: this
            //     blit. The layout: TRANSFER_DST to TRANSFER_SRC.
            transitionLevels(commandBuffer, m_heightmap, level - 1, 1,
                             VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                             VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                             VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);

            // Each texel of the level below is the average of the 2 x 2 above it: a linear filter, exactly
            // halfway between them.
            const int32_t half = std::max(side / 2, 1);
            const VkImageBlit blit{
                .srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, level - 1, 0, 1 },
                .srcOffsets     = { { 0, 0, 0 }, { side, side, 1 } },
                .dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, level, 0, 1 },
                .dstOffsets     = { { 0, 0, 0 }, { half, half, 1 } },
            };
            vkCmdBlitImage(commandBuffer, m_heightmap, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                           m_heightmap, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);
            side = half;
        }

        // (3) What was written: the last level, by the last blit (or, for a one-texel map, by the copy); the
        //     levels above it were read by blits, which wrote nothing to them. Who reads it next: whatever
        //     reads the heightmap in the terrain vertex shader, in a later submission. The layouts: every level to
        //     SHADER_READ_ONLY.
        if (levels > 1)
        {
            transitionLevels(commandBuffer, m_heightmap, 0, levels - 1,
                             VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                             VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_NONE,
                             VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        }
        transitionLevels(commandBuffer, m_heightmap, levels - 1, 1,
                         VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                         VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                         VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    });
    destroyBuffer(m_context, staging);
    if (!uploaded) { return uploaded; }

    const VkImageViewCreateInfo viewInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = m_heightmap,
        .viewType         = VK_IMAGE_VIEW_TYPE_2D,
        .format           = format,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, levels, 0, 1 },
    };
    VkImageView createdHeightmapView = VK_NULL_HANDLE;
    if (vkCreateImageView(m_context.device, &viewInfo, nullptr, &createdHeightmapView) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateImageView failed for the heightmap.");
    }
    m_heightmapView = createdHeightmapView;

    // Linear within a level and between levels; past the edge, the edge texel, which is sea floor. The shader
    // names its level itself.
    const VkSamplerCreateInfo samplerInfo{
        .sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter    = VK_FILTER_LINEAR,
        .minFilter    = VK_FILTER_LINEAR,
        .mipmapMode   = VK_SAMPLER_MIPMAP_MODE_LINEAR,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .maxLod       = VK_LOD_CLAMP_NONE,
    };
    VkSampler createdHeightmapSampler = VK_NULL_HANDLE;
    if (vkCreateSampler(m_context.device, &samplerInfo, nullptr, &createdHeightmapSampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateSampler failed for the heightmap.");
    }
    m_heightmapSampler = createdHeightmapSampler;
    return InitializationResult::success();
}
```

(1), (2) and (3) in it are the three barriers. The third one needs two calls. The last level
was *written*, by the last blit. In all the others, a blit has only *read* since their own
barrier (2). So there is nothing to flush, and their first access is `NONE`. The second half
is the same for all of them, because the vertex shader has not seen any level yet.

</details>

`Initialize` calls it second:

```cpp
    if (auto result = UploadHeightmap(); !result)    { return result; }         // section 8
```

**Write it:** what does `Shutdown` have to give back now?

<details>
<summary><code>Shutdown</code> grows</summary>

Under the line that destroys the pipeline layout:

```cpp
    vkDestroySampler(device, m_heightmapSampler, nullptr);         // section 8
    vkDestroyImageView(device, m_heightmapView, nullptr);
    vmaDestroyImage(m_context.allocator, m_heightmap, m_heightmapAllocation);
    std::vector<uint16_t>{}.swap(m_heights);   // release capacity as well as the elements
    m_heightmapSize       = 0;
    m_hasHeightmap        = false;
    m_heightmap           = VK_NULL_HANDLE;
    m_heightmapAllocation = VK_NULL_HANDLE;
    m_heightmapView       = VK_NULL_HANDLE;
    m_heightmapSampler    = VK_NULL_HANDLE;
```

</details>

### Checkpoint 11: nothing new

Build and run. Nothing has changed, because nobody reads the image yet, and validation is
silent. **Is it awake?** In barrier (2), change `VK_ACCESS_2_TRANSFER_WRITE_BIT` in the
first half to `VK_ACCESS_2_NONE`, build, and run a few frames. The layer has to report
`SYNC-HAZARD-WRITE-AFTER-WRITE` at `vkCmdPipelineBarrier2`: once after the copy, and again
after the blits. (After ten reports it stops.) Put it back.

Now take the second half of barrier (3) away: `VK_PIPELINE_STAGE_2_NONE` and
`VK_ACCESS_2_NONE`, in both calls. **Predict** what the layer says, and what you conclude
from it.

<details>
<summary>Check your answer</summary>

It says nothing. That proves nothing yet, because at this step no shader reads the image. But
it would stay silent later, too, and the barrier is wrong without that half. The one who will
read the image is the vertex shader of a later frame. In between, `immediateSubmit` waits for
a fence, and the layer does not look across such a wait. (A newer version may see it.)

A fence tells the CPU that the work is done. It does not make anything visible to a shader.
That is what this half of the barrier is for, and here you have only Chapter 4's three
questions to know it.

</details>

Put this back as well.

---

## 9. Sampling it

### Set 1

The terrain gets a descriptor set of its own, set 1, with one binding: the heightmap and its
sampler, for the vertex shader. It is written once. In `Terrain.h`:

```cpp
// Private, under UploadHeightmap:
    InitializationResult CreateHeightmapSet();                                   // section 9

// Private, at the end of the class:
    // Section 9: set 1, which points the vertex shader at the heightmap.
    VkDescriptorSetLayout m_setLayout = VK_NULL_HANDLE;
    VkDescriptorPool      m_pool      = VK_NULL_HANDLE;
    VkDescriptorSet       m_set       = VK_NULL_HANDLE;
```

**Write it:** `CreateHeightmapSet`, with Chapter 20's `createDescriptorSets`. And what does
`Shutdown` have to give back for it?

<details>
<summary><code>CreateHeightmapSet</code>, and <code>Shutdown</code></summary>

```cpp
// Section 9: set 1, one binding, written once: the heightmap never changes after Setup.
InitializationResult Terrain::CreateHeightmapSet()
{
    const VkDescriptorSetLayoutBinding binding{
        .binding         = 0,
        .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount = 1,
        .stageFlags      = VK_SHADER_STAGE_VERTEX_BIT,
    };
    if (!createDescriptorSets(m_context, { &binding, 1 }, m_setLayout, m_pool, { &m_set, 1 }))
    {
        return InitializationResult::failure("Creating the terrain's descriptor set failed.");
    }

    const VkDescriptorImageInfo imageInfo{
        .sampler     = m_heightmapSampler,
        .imageView   = m_heightmapView,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };
    const VkWriteDescriptorSet write{
        .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet          = m_set,
        .dstBinding      = 0,
        .descriptorCount = 1,
        .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .pImageInfo      = &imageInfo,
    };
    vkUpdateDescriptorSets(m_context.device, 1, &write, 0, nullptr);
    return InitializationResult::success();
}
```

```cpp
// Under the line that destroys the pipeline layout:
    vkDestroyDescriptorPool(device, m_pool, nullptr);              // section 9: frees the set with it
    vkDestroyDescriptorSetLayout(device, m_setLayout, nullptr);

// Under `m_heightmapSampler    = VK_NULL_HANDLE;`:
    m_setLayout           = VK_NULL_HANDLE;
    m_pool                = VK_NULL_HANDLE;
    m_set                 = VK_NULL_HANDLE;
```

</details>

`Initialize` calls it third, because the layout of the pipeline needs it:

```cpp
    if (auto result = CreateHeightmapSet(); !result) { return result; }         // section 9
```

In `CreatePipeline`, above `pushRange`, and in `layoutInfo` in place of the count and the pointer:

```cpp
    const std::array<VkDescriptorSetLayout, 2> setLayouts{ frameSetLayout, m_setLayout };
```

```cpp
        .setLayoutCount         = static_cast<uint32_t>(setLayouts.size()),
        .pSetLayouts            = setLayouts.data(),
```

And in `Record` three lines:

```cpp
// After the line that raises TERRAIN_SHOW_RINGS:
    if (m_hasHeightmap)     { flags |= TERRAIN_HEIGHTMAP; }     // section 9

// In `draw`, after `.flags     = flags,`:
        .heightmap = { MAP_SIZE, HEIGHT_MIN, HEIGHT_MAX - HEIGHT_MIN, 0.0f },           // section 9

// After the call to `BindFrameSet`:
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_layout, 1, 1, &m_set, 0, nullptr);
```

### Where the world lies over the map

The map is 33 km wide. The camera may go 5 km from the origin (Chapter 35, section 4).
**Work it out:** you put the middle of the map under the origin. The nearest sea is 8.75 km
away from there. What is wrong with that?

<details>
<summary>Check your answer</summary>

You would see the sea, and never get to it.

</details>

So another point of the map lies under the origin, `MAP_ORIGIN`. It is given in metres from
the middle of the map: 7,300 m to the right and 400 m down. From there the sea and the
highest top are both within 5 km. The nearest sea is 2.6 km away, 114° to the right of where
you look at the start. The highest top, 954 m, is 2.55 km away, 66° to the left. Shaders and
C++ both need this point, so it is a macro in `HorizonTypes.h`. It goes under `TerrainDraw`,
and `vec2` joins the names at the top:

```c
    using shared::uint;
    using shared::vec2;
```

```c
/* Chapter 36 section 9: which point of the heightmap lies under the world origin, in metres from the map's
   middle: +x along the image's columns, +z down its rows. A macro, because GLSL and C++ spell a constant
   differently; `vec2` is glm::vec2 in C++ (the using above). */
#define MAP_ORIGIN vec2(7300.0f, 400.0f)
```

The map is binding 0 of set 1. In `TerrainHeight.glsl`, under its include:

```glsl
// Section 9: the heightmap. R16_UNORM, every mip level, clamped at its edges.
layout(set = 1, binding = 0) uniform sampler2D heightmap;
```

<a id="ch36-a-map-with-an-explicit-world-contract"></a>

### Attempt CH36-a-map-with-an-explicit-world-contract: from a point of the world to a height

Write `float mapHeight(vec2 xz)` in `TerrainHeight.glsl`, above `terrainHeight`.

- A point `xz` of the world is at `xz + MAP_ORIGIN` on the map, in metres from its middle.
  From one column of the picture to the next you go along +*x*, and from one row to the next
  along +*z*.
- `terrain.heightmap` has the width of the map in *x*, the height that is stored as 0 in
  *y*, and in *z* how many metres there are from there to the height that is stored as
  65,535.
- `textureLod(heightmap, uv, level)` reads it. Chapter 15's fragment shader did not have to
  name a level, because it can compare a pixel with its neighbour. A vertex has no
  neighbours. For now take the level 0.

**Acceptance:** on paper: which texture coordinates does the origin of the world get? And
Checkpoint 12.

**Transfer:** the rings reach 65 km to every side, and the map does not. Which height does
`mapHeight` give you 40 km away?

<details>
<summary>Hint 1: from metres to 0 … 1</summary>

Divide by the width of the map. The middle of a picture is at 0.5.

</details>

<details>
<summary>Hint 2: what the shader gets</summary>

A number from 0 to 1. 0 is the lowest height, and 1 is `z` metres above it.

</details>

<details>
<summary>Hint 3: one component</summary>

The format has one number, so it is in `.r`.

</details>

<details>
<summary>Worked solution: <code>mapHeight</code>, for now</summary>

```glsl
// Section 9: the heightmap at xz. The world origin lies over the map point MAP_ORIGIN, measured from the
// map's middle, so xz is at xz + MAP_ORIGIN on the map; past the map's edge the sampler clamps to the edge
// texels, which are sea floor.
float mapHeight(vec2 xz)
{
    float level = 0.0;   // for now: the top level, everywhere
    vec2  uv    = (xz + MAP_ORIGIN) / terrain.heightmap.x + 0.5;
    float value = textureLod(heightmap, uv, level).r;
    return terrain.heightmap.y + value * terrain.heightmap.z;
}
```

The origin gets (7,300 / 32,768 + 0.5, 400 / 32,768 + 0.5) = (0.723, 0.512).

**The transfer.** The height at the edge of the map. The sampler clamps, and at the edge
there is the bottom of the sea, 166 m deep. It goes on as far as you like.

</details>

The map does not hold everything. **Work it out:** its shortest waves are two texels long,
16 m. Which of Part 1's thirteen octaves do you still add to it, and which not?

<details>
<summary>Check your answer</summary>

Those of 8, 4 and 2 m, the last three. The longer ones would put hills of noise on top of
the hills of the map.

</details>

So `terrainHeight` becomes

```glsl
// The ground's height at xz. Section 3: thirteen octaves, 8,192 m down to 2 m. Section 9: the heightmap for
// everything its texels can hold, and the last three octaves, 8, 4, and 2 m, for the detail they cannot;
// section 3's octaves alone when there is no heightmap.
float terrainHeight(vec2 xz)
{
    if ((terrain.flags & TERRAIN_HEIGHTMAP) == 0u)
    {
        return noiseOctaves(xz, 8192.0, 13);
    }
    return mapHeight(xz) + noiseOctaves(xz, 8.0, 3);
}
```

### Checkpoint 12: the island

**Predict:** at the origin the ground of the island is 122 m high. You start 100 m above the
origin. What will you see? Then build and run.

<details>
<summary>What you see</summary>

The ground is over your head. You are 22 m under the surface of the island, and look at it
from below. What you see under you is only the plain brown that the sky's picture has below
its horizon. And the panel says **Ground 0.0 m**. The CPU does not know about any island. It
still works out the noise.

</details>

### On the CPU

So the CPU needs `mapHeight` as well, and there is no sampler there. You have to do its work
yourself: take the four texels around a point, and blend them.

A texel's height belongs to its *middle*, and that is half a texel away from its edge.
**Work it out:**

1. A picture has 4 texels in a row and stands for 32 m. A point lies over its middle.
   Between the middles of which two texels is it, counted from 0?
2. Now in both directions, and counted from middle to middle: the middle of texel (1, 1) is
   at (1, 1). It is 100 m high, (2, 1) is 200, (1, 2) is 300, and (2, 2) is 400. How high is
   it at (1.5, 1.25)?

<details>
<summary>Check your answers</summary>

1. The texture coordinate is 0.5. Times 4 that is 2, less a half is 1.5. So it is halfway
   between texel 1 and texel 2.
2. First along the two rows: halfway between 100 and 200 is 150, and between 300 and 400 it
   is 350. Then from the one row to the other: a quarter of the way from 150 to 350 is 200
   m.

</details>

<a id="ch36-map-on-the-cpu"></a>

### Attempt CH36-map-on-the-cpu: four texels, by hand

Write `float Terrain::MapHeight(glm::vec2 xz) const`, above `HeightAt`. In `Terrain.h` it is
private:

```cpp
    float                MapHeight(glm::vec2 xz) const;                          // section 9
```

- It has to give what `mapHeight` gives for the level 0. The same `MAP_ORIGIN`, the same
  width (`MAP_SIZE`), the same texture coordinates.
- `m_heights` has the texels row after row, `m_heightmapSize` in each. They go from 0 to
  65,535, and that means `HEIGHT_MIN` to `HEIGHT_MAX`.
- Beyond the edge the sampler takes the texel at the edge.

**Acceptance:** Checkpoint 13.

**Transfer:** the sampler of a graphics card rounds how much it blends. Vulkan allows it as
few as 16 steps from one texel to the next. On a slope of 45°, how far can the ground that
you see be from the one that you stand on?

<details>
<summary>Hint 1: the position in texels</summary>

The texture coordinate times the size, less a half. `glm::floor` of that is the first of the
two texels, in both directions, and the rest is how far you are on the way to the second.

</details>

<details>
<summary>Hint 2: a small function for one texel</summary>

A lambda `value(x, z)` that clamps both numbers, looks into `m_heights` and divides by 65,535.

</details>

<details>
<summary>Hint 3: three blends</summary>

`glm::mix` twice along *x*, and once between the two results.

</details>

<details>
<summary>Worked solution: <code>MapHeight</code></summary>

```cpp
// Section 9: the shader's mapHeight at level 0, the level under the camera: a bilinear sample of the same
// 16-bit values, with the texel centres where the GPU puts them, half a texel in from each edge.
float Terrain::MapHeight(glm::vec2 xz) const
{
    const int       last  = static_cast<int>(m_heightmapSize) - 1;
    const glm::vec2 texel = ((xz + MAP_ORIGIN) / MAP_SIZE + 0.5f) * static_cast<float>(m_heightmapSize) - 0.5f;
    const glm::vec2 base  = glm::floor(texel);
    const glm::vec2 f     = texel - base;
    auto value = [&](int x, int z) {
        x = std::clamp(x, 0, last);   // CLAMP_TO_EDGE
        z = std::clamp(z, 0, last);
        return static_cast<float>(m_heights[static_cast<size_t>(z) * m_heightmapSize + static_cast<size_t>(x)]) / 65535.0f;
    };
    const int   x = static_cast<int>(base.x);
    const int   z = static_cast<int>(base.y);
    const float v = glm::mix(glm::mix(value(x, z), value(x + 1, z), f.x),
                             glm::mix(value(x, z + 1), value(x + 1, z + 1), f.x), f.y);
    return HEIGHT_MIN + v * (HEIGHT_MAX - HEIGHT_MIN);
}
```

**The transfer.** On such a slope neighbours differ by 8 m, and a sixteenth of that is half
a metre. The camera stays 1.5 m above the ground, so it does not matter. (Most cards take
256 steps. Then it is 3 cm.)

</details>

`HeightAt` changes as `terrainHeight` did:

```cpp
// Section 6: terrainHeight on the CPU, for rings centred on ringCenter: the octaves fade by the same cell as
// in the shader. Section 9 adds the heightmap's top level, which is what the rings read near their centre.
float Terrain::HeightAt(glm::vec2 xz, glm::vec2 ringCenter, const TerrainSettings& settings) const
{
    const TerrainPreset& preset = TERRAIN_PRESETS[settings.preset];
    const float          cell   = cellSizeAt(xz, ringCenter, preset.finestCell, static_cast<float>(preset.cells));
    if (!m_hasHeightmap)
    {
        return noiseOctaves(xz, cell, 8192.0f, 13);
    }
    return MapHeight(xz) + noiseOctaves(xz, cell, 8.0f, 3);
}
```

(The CPU has the top level only. That is what the rings draw where you are. If they are
frozen and you fly away, they draw coarser ground there, and you can sink into it. Chapter
37 repairs that.)

### A new viewpoint

A height of 100 m is no good place to start any more. The camera would be lifted to 1.5 m
above the ground, and look at the next hill. Go up to 1,000 m, higher than any top, and look
down by 10°:

```cpp
constexpr glm::vec3 VIEWPOINT{ 0.0f, 1000.0f, 0.0f };   // Chapter 36 section 9: above the island's highest ground
constexpr float     VIEW_PITCH = glm::radians(-10.0f);  // Chapter 36 section 9: looking a little down, at it
```

At the end of the constructor, and in `ReturnToViewpoint`:

```cpp
    m_cameraTransform.rotation    = scene::rotationFromYawPitch({ .yaw = 0.0f, .pitch = VIEW_PITCH });   // Chapter 36 section 9
```

```cpp
// Where the camera starts: Chapter 35 section 2 stands the plates in front of it, and Chapter 36 section 9
// raises it above the island and tips it down.
void HorizonDemo::ReturnToViewpoint()
{
    m_cameraTransform.translation = VIEWPOINT;
    m_cameraTransform.rotation    = scene::rotationFromYawPitch({ .yaw = 0.0f, .pitch = VIEW_PITCH });
}
```

### Checkpoint 13: from above

Build and run. The panel says **Ground 121.8 m, camera 878.2 m above**. This number tells
you if you have read the right four texels:

| It says | What is wrong |
| --- | --- |
| 121.6 | The half texel is missing |
| 48.1 | Rows and columns are swapped |
| 281.8 | `MAP_ORIGIN` is missing |

Below you lies the island, cut by valleys. At the right edge the green ends in a pale plain.
That is the bottom of the sea. Drag 385 pixels to the left with the right mouse button
(66°), and you see the highest top.

From here W takes you forward *and* down, because that is where you look. S takes you back up.

Go **Back to the viewpoint** and fly straight ahead with Shift. Watch the mountains that are
2 to 8 km away. **What do they do?**

<details>
<summary>What you see</summary>

They twitch. Again and again a mountain changes its shape from one moment to the next, by up
to 20 pixels in a window of 720 lines. It has gone from one ring to the next.

</details>

### Which level

**Work it out:** a mountain is 6 km away. The ring there has cells of 128 m, and reads a map
with a texel every 8 m. What do its vertices know about the mountain? Which rule of Part 1
is broken?

<details>
<summary>Check your answer</summary>

Each vertex knows one texel out of sixteen in each direction, whatever that is: the ridge,
or the gully beside it. The next ring takes other ones, and draws another mountain. It is
aliasing again. The map holds waves of 16 m, and the rule says: nothing shorter than four
cells at full strength.

</details>

The remedy is on the graphics card already: the mip levels. A level holds no wave that is
shorter than two of its texels. **Work it out:** 1 km away the cells are at most 32 m wide.
Which level is right there? The texels of level 0 are 8 m wide, those of level 1 are 16 m,
and so on.

<details>
<summary>Check your answer</summary>

Four cells are 128 m. That has to be two texels, so a texel should be 64 m wide: level 3. In
general a texel should be two cells wide, and with a top texel of the width *t* that is

$\displaystyle \text{level} = \log_2 \frac{2\thinspace c(d)}{t}$

</details>

Near you two cells are 1 m, less than a texel. Then it is level 0. So `mapHeight` becomes

```glsl
// Section 9: the heightmap at xz, from the mip level whose texels are two cells across. A level holds nothing
// shorter than two of its texels, so that is the noise's rule again: four cells to its shortest wavelength,
// fading to two as the sampler blends toward the next level down. The world origin lies over the map point
// MAP_ORIGIN, measured from the map's middle, so xz is at xz + MAP_ORIGIN on the map; past the map's edge the
// sampler clamps to the edge texels, which are sea floor.
float mapHeight(vec2 xz)
{
    float texel = terrain.heightmap.x / float(textureSize(heightmap, 0).x);
    float level = log2(max(2.0 * cellSizeAt(xz) / texel, 1.0));
    vec2  uv    = (xz + MAP_ORIGIN) / terrain.heightmap.x + 0.5;
    float value = textureLod(heightmap, uv, level).r;
    return terrain.heightmap.y + value * terrain.heightmap.z;
}
```

### Checkpoint 14: no more jumps

Build, and fly the same way again. The jumps are gone. (On a sharp ridge about 1 km away you
may still see one, of a few pixels.) But the mountains grow as you come.

**Why do they grow?** Think of what a texel of level 4 is, and of a narrow ridge.

<details>
<summary>Check your answer</summary>

It is the mean of 16 × 16 texels, a square of 128 m. A narrow ridge is only a small part of
it, so the ground beside it pulls it down. From where you start, the highest top is drawn
737 m high. When you are half a kilometre away it is 932 m, and near it you see all of its
954 m.

</details>

---

## 10. The sea

### Flat water from the same rings

The pale plain on the right is the bottom of the sea, and the water should lie above it, at
the height 0. It needs no geometry of its own. The vertex shader draws all that is below 0
*at* 0. Then the fragment shader has to be told where there is water, and how deep. So it
gets the height from before as well. The new output goes under `vertexNormal`, and the lines
after the normal:

```glsl
layout(location = 2) out float groundHeight;    // section 10: the ground's height before the sea flattened it
```

```glsl
    // Section 10: ground below sea level is drawn at sea level, as water; the fragment shader tells which is
    // which from the height before flattening.
    groundHeight = height;
    float drawn  = max(height, 0.0);
```

and the line that sets `worldPosition` changes once more:

```glsl
    worldPosition = vec3(xz.x, drawn, xz.y);
```

**Work it out:** where does the coast run now? Along the edges of the triangles?

<details>
<summary>Check your answer</summary>

Where `groundHeight` is 0. The rasterizer blends it across each triangle, so that line can
run right through one. It is finer than the grid.

</details>

### What water looks like

Look straight down into calm water, and you see into it. Look along it, and it is a mirror.
That is Fresnel, which you know from Chapter 15: 2 % from above, and everything at the
horizon.

- **In the mirror** is the sky, in the direction in which your view bounces off. The sky's
  cube is at binding 11, and its level 0 is the sky as it is, but without the sun's disk. So
  the sun is added, as a small bright spot around its own mirrored direction.
- **Under the mirror** is the water itself. Where it is deep it sends back nearly nothing.
  Where it is shallow you see the sand. The light fades as in Chapter 28's fog, by e^(−depth
  / 3 m).

**Work it out:** how much of the sand do you still see through 3 m of water? Through 9 m?

<details>
<summary>Check your answer</summary>

37 %, and 5 %.

</details>

The fragment shader needs a binding, an input under `vertexNormal`, and two constants under
`outColor`:

```glsl
layout(set = 0, binding = 11) uniform samplerCube skySpecular;   // section 10: level 0 is the sky itself
layout(location = 2) in float groundHeight;
const float PI          = 3.14159265;
const float GLINT_POWER = 800.0;   // section 10: how tight the sun's glint is (Chapter 29's)
```

One function for the colour of the sky comes above `main`. If the engine's sky is off, its
cube is empty, and it returns the demo's own pale blue. A direction that points below the
horizon is lifted to it:

```glsl
// Section 10: the sky in a direction, lifted to the horizon if it points below it (on the open sea, that is
// more sea, about as bright as the horizon). With the engine's sky off, the demo's clear color.
vec3 skyColor(vec3 direction)
{
    if ((terrain.flags & TERRAIN_SKY) == 0u)
    {
        return terrain.sky.rgb;
    }
    direction = normalize(vec3(direction.x, max(direction.y, 0.0), direction.z));
    return textureLod(skySpecular, direction, 0.0).rgb;
}
```

That blue comes with the push constants. In `Terrain.cpp`, above `Initialize`, and in
`Record` under `.heightmap`:

```cpp
// Section 10: what the sky is with the engine's sky off: the demo's clear color (Chapter 35 section 1), so
// the haze fades far ground into the background.
constexpr glm::vec3 FALLBACK_SKY{ 0.45f, 0.60f, 0.80f };
```

```cpp
        .sky       = glm::vec4(FALLBACK_SKY, 0.0f),                                     // section 10; w: section 11
```

<a id="ch36-water"></a>

### Attempt CH36-water: a mirror over sand

Write `vec3 waterColor(float depth, vec3 V)`, below `skyColor`. *V* points from the water to
your eye and has the length 1. The water is flat, so its normal is (0, 1, 0).

- Fresnel: `0.02 + 0.98 * (1 - V.y)^5`. It blends from what is under the mirror to what is in it.
- Under the mirror: deep water is (0.01, 0.04, 0.06). The sand is `groundAlbedo` at the
  height 0 on flat ground. Both are lit by `lightAt`.
- In the mirror: `skyColor` in the mirrored direction *R*, and the sun's spot: (*p* + 1) /
  2π · cos(*angle*)^*p*. The angle is the one between *R* and the way to the sun, and *p* is
  `GLINT_POWER`. With the factor in front, the whole spot together sends out as much light
  as comes in. So multiply it by the sun's light, `PI * frame.sunColor.rgb`.

**Acceptance:** Checkpoint 15.

**Transfer:** you are 1,400 m above the sea and turn your eyes from straight below up to the
horizon. How does the water change?

<details>
<summary>Hint 1: the mirrored direction</summary>

`reflect(-V, N)`. `reflect` wants the way that the light goes *in*, and *V* points out.

</details>

<details>
<summary>Hint 2: to the sun</summary>

`frame.sunDirection` is the way that the light travels, so the way to the sun is
`-frame.sunDirection.xyz`.

</details>

<details>
<summary>Hint 3: two blends</summary>

`mix(deep, sand, exp(-depth / 3.0))` is what is under the mirror.
`mix(that, mirror, fresnel)` is the water.

</details>

<details>
<summary>Worked solution: <code>waterColor</code></summary>

```glsl
// Section 10: water `depth` metres deep, seen along V (unit, toward the eye): the sky mirrored with Schlick's
// Fresnel, and the sun's glint (Chapter 30 section 10's lobe), over the water's body, which shows the sand
// below where it is shallow.
vec3 waterColor(float depth, vec3 V)
{
    const vec3 N    = vec3(0.0, 1.0, 0.0);
    const vec3 DEEP = vec3(0.01, 0.04, 0.06);   // linear: what deep water gives back
    vec3  towardSun = -frame.sunDirection.xyz;
    vec3  R         = reflect(-V, N);
    float facing    = clamp(V.y, 0.0, 1.0);
    float fresnel   = 0.02 + 0.98 * pow(1.0 - facing, 5.0);
    float lobe      = (GLINT_POWER + 1.0) / (2.0 * PI) * pow(max(dot(R, towardSun), 0.0), GLINT_POWER);
    vec3  mirror    = skyColor(R) + PI * frame.sunColor.rgb * lobe;   // the sun's irradiance, E

    vec3 light = lightAt(N);
    vec3 sand  = groundAlbedo(0.0, 1.0);                       // the sea floor at the waterline
    vec3 body  = mix(DEEP, sand, exp(-depth / 3.0)) * light;   // the floor fades out over a few metres
    return mix(body, mirror, fresnel);
}
```

**The transfer.** Below you it is a dark blue, because you look into deep water. That hardly
changes until you look only 45° down. From there on more and more of the sky is in it: 14 %
at 20° below the horizon, 40 % at 10°. At the horizon it is as bright as the sky.

</details>

In `main`, section 4's three lines become

```glsl
    vec3  toEye = frame.cameraPosition.xyz - worldPosition;
    float range = length(toEye);
    vec3  V     = toEye / range;

    // Section 4: the ground, lit. Section 10: or water, where the ground is below sea level.
    vec3 color;
    if (groundHeight < 0.0)
    {
        color = waterColor(-groundHeight, V);
    }
    else
    {
        vec3 N = normalize(vertexNormal);
        color  = groundAlbedo(groundHeight, N.y) * lightAt(N);
    }
```

<a id="terrain-island-checkpoint"></a>

### Checkpoint 15: a sea

Build and run. The nearest coast is 114° to the right. Drag 665 pixels to the right, in two
goes, and you look at it. Then hold Shift and W for five to eight seconds. Now you have it
all before you: sand, shallow water in which the sand fades away, and then the dark sea with
the sky in it. Fly on. After about 13 seconds in all you cross the shore, and **From the
origin** says about 2,600 m.

**Predict:** the sun stands 35° above the horizon, 160° to the right of where you looked at
the start. Where on the water do you see it?

<details>
<summary>Check your answer</summary>

In the same direction, and as far *below* the horizon as the sun is above it. Fly 1 km
farther out and climb to about 1,000 m. Turn 46° more to the right (268 pixels), and look
down by 35°. There it is, a white spot, about 100 pixels wide in a window of 720 lines. If
it is somewhere else, *R* is wrong, or the way to the sun.

</details>

- Switch the sky off. The water mirrors the pale blue.
- Climb to 1,400 m over the sea, and look at the horizon. Between the end of the sea and the
  sky is a thin brown band that belongs to neither.

---

<a id="terrain-horizon"></a>

# Part 3 — To the horizon (section 11)

## 11. Haze and the skirt

### Haze

A mountain 20 km away is as dark and as sharp as a hill in front of you, so it does not look
far. In real air some light is lost on every metre, and light from the sky comes in between.
Chapter 28's rule says how much of a thing's own light is left after *r* metres:
e^(−*r*/*h*). *h* is the **haze distance**.

**Work it out:** *h* is 20 km. How much is left of a mountain that is 5 km away? 20 km? 65
km, where the rings end? And into which colour does the rest go?

<details>
<summary>Check your answers</summary>

78 %, 37 % and 4 %. The rest is the colour of the sky *straight behind* the mountain. So its
edge disappears where it meets the sky.

</details>

You have a function for that colour already. **Write it:** one line in `main`, after the
ground or the water, and above the two debug views, so that their colours stay as they are.
The haze distance is in `terrain.sky.w`.

<details>
<summary>The line</summary>

```glsl
    // Section 11: haze. Far ground fades into the sky behind it: the fraction left after `range` metres
    // is exp(-range / hazeDistance), as Chapter 30's sea fades (its section 10), at tens of kilometres. The
    // debug views below come after it, so their colors reach the horizon unhazed.
    color = mix(color, skyColor(-V), 1.0 - exp(-range / terrain.sky.w));
```

`-V` is the way from your eye to the ground. It mostly points down, and `skyColor` lifts it
to the horizon.

</details>

The distance is a setting, at the end of `TerrainSettings`:

```cpp
    float    hazeDistance = 20000.0f;   // section 11: metres
```

In `Record`, in place of section 10's line:

```cpp
        .sky       = glm::vec4(FALLBACK_SKY, settings.hazeDistance),                    // sections 10, 11
```

And a slider at the end of `DrawTerrainControls`. It is logarithmic, because from 2 to 100
km is a long way:

```cpp
    // Section 11: how far the air lets you see.
    pf::debug_panels::sliderFloat("Haze (m)", &m_terrainSettings.hazeDistance, 2000.0f, 100000.0f, "%.0f",
                                  ImGuiSliderFlags_Logarithmic);
```

### Checkpoint 16: how far away everything is

Build and run. The far land gets paler and bluer, until it is sky. Turn to the highest top
(385 pixels to the left) and move **Haze**. At 2 km the top is only a shadow, and there is
nothing behind it. At 100 km all is as hard as before.

This picture is of the finished demo at the default, with Chapter 28's clouds. So its ground
has Chapter 38's materials already, there are Chapter 37's houses on it, and the sea has the
waves of Chapter 41. The next step is done in it, too.

![The island from 1,000 m up under the sun sky and its clouds: green hills and grey mountains in front, cut by brown streams; the far mountains and the far coast paling into the sky; and the sea running out to the horizon.](images/36-island-haze.jpg)

### The skirt

The rings end 65.5 km away. **Work it out:** you are 1,400 m up. How far below the horizon
is their edge, in degrees? And in pixels, in a window of 720 lines? (Near the middle of the
picture a radian is 623 pixels.)

<details>
<summary>Check your answer</summary>

1,400 / 65,536 is 0.021 radians. That is 1.2°, and 13 pixels. This is the band that you saw.
There you look past the end of the sea, at the plain brown under the horizon of the sky's
picture.

</details>

One more ring would only make the band half as wide. But there is a place that is on the
horizon however far away it is: any point *as high as your eye*. So take the outer edge of
the last ring, and pull it far out and up to there. The last row of triangles then reaches
from the sea to the horizon. That is called a **skirt**:

![Seen from the side: the sea runs out from under the eye to 65 km, where the rings end. From there the skirt, one row of long triangles, climbs to a point 150 km out at the eye's height, which is on the horizon, where the eye's level line of sight meets it.](images/the-skirt-from-the-side.svg)

<a id="ch36-a-horizon-without-hiding-near-errors"></a>

### Attempt CH36-a-horizon-without-hiding-near-errors: the edge of the last ring

Above `ringCell` there is a new constant:

```glsl
// Section 11: how far out the skirt pulls the last ring's outer edge, in metres: past the 65 km the rings
// reach, inside the 200 km far plane.
const float SKIRT_DISTANCE = 150000.0;
```

Put this into `main`, below section 10's lines: each vertex on the outer edge of the *last*
ring goes to this distance and to the height of your eye.

- `terrain.ringCount` says how many rings there are. `onXEdge` and `onZEdge` are section 5's.
- It goes straight away from the middle of the rings, `terrain.rings.xz`.
- `drawn` is the height that is drawn, and `frame.cameraPosition` is your eye. The normal points up.

**Acceptance:** Checkpoint 17.

**Transfer:** can haze hide a crack? Suppose you had left section 5 out, and set **Haze** to
2 km. Would the magenta specks go away?

<details>
<summary>Hint 1: the last ring</summary>

The first one is 0, so the last one is `terrain.ringCount - 1u`.

</details>

<details>
<summary>Hint 2: straight away from the middle</summary>

`normalize(xz - terrain.rings.xz)` is the direction. Add `SKIRT_DISTANCE` times that to the middle.

</details>

<details>
<summary>Hint 3: where the lines belong</summary>

They change `xz` and `drawn`, and both are used in the line that sets `worldPosition`. So
they come above it.

</details>

<details>
<summary>Worked solution: the skirt</summary>

```glsl
    // Section 11: the skirt. The last ring's outer edge goes out to SKIRT_DISTANCE and up to the camera's
    // height, which from any height is on the horizon: no edge to the world, and none of the sky's ground
    // below it (Chapter 30 section 9's skirt, further out).
    if (ring == terrain.ringCount - 1u && (onXEdge || onZEdge))
    {
        xz           = terrain.rings.xz + normalize(xz - terrain.rings.xz) * SKIRT_DISTANCE;
        drawn        = frame.cameraPosition.y;
        vertexNormal = vec3(0.0, 1.0, 0.0);
    }
```

The height of the ground at these vertices stays what it was, the bottom of the sea. So the
skirt is water, and all of it is haze by then.

**The transfer.** No. The haze is worked out for each pixel that a triangle covers. In a
crack there is no triangle. What you see there is the clear colour, as sharp as ever. A test
in magenta finds it at any setting.

</details>

<a id="terrain-horizon-checkpoint"></a>

### Checkpoint 17: a horizon

Build and run. Fly out over the sea, climb, and look out. The water meets the sky, and there
is nothing in between.

<details>
<summary><code>main</code> in <code>Terrain.vert.glsl</code>, from top to bottom</summary>

The order counts. A line that stands below the one with `worldPosition` changes a number
that nobody draws.

```text
 which cell, which corner of it                              section 1
 the seals' vertices                                         section 5
 the ring, its cell and corner; the collapse                 section 2
 lattice, xz, and float height                               sections 1, 3
 the odd vertices on the outer edge, averaged                section 5
 the normal, from four heights a cell apart                  section 4
 groundHeight, and drawn: the sea at sea level               section 10
 the last ring's outer edge pulled out: the skirt            section 11
 worldPosition (from drawn), cellPosition, gl_Position       sections 1, 3, 10
```

And what is new in Chapter 35's frame:

```text
 FrameData: the camera, and the sun and ambient light (section 4)      WriteFrameData
     the terrain: twelve rings, one draw, GREATER (sections 1-5, 9-11) Terrain::Record
     the plates, if the panel shows them (section 1): flat, GREATER    RecordBatches
```

</details>

---

## If something goes wrong

<details>
<summary>Pictures, and what is behind them</summary>

| What you see | What it is |
| --- | --- |
| Two colours fight in the middle of the rings | The hole is missing, or it lies in the wrong place (section 2) |
| Specks along the borders of the rings | The odd vertices keep their own height, or the lines stand below `worldPosition` (section 5) |
| A single pixel flashes now and then | `Record` does not draw the seals, or the pipeline culls (section 5) |
| Everything is black, or one flat green | The sun and the ambient light are not in `FrameData` (section 4) |
| You can fly into hills | `HeightAt` and `terrainHeight` do not say the same, or only one of them adds `MAP_ORIGIN` (sections 6 and 9) |
| Land on all sides, and no sea within 5 km | `MAP_ORIGIN` is missing in both (section 9) |
| Stairs on every slope | Somewhere on the way 16 bits became 8 (section 8) |
| The island is too large, too tall or under water | `MAP_SIZE`, `HEIGHT_MIN` or `HEIGHT_MAX` does not fit the file (section 8) |
| Far mountains jump while you fly | The level is still 0 (section 9) |
| The ground lies under the sea, and only its colour is water | `worldPosition` still draws `height` (section 10) |
| `This GPU cannot sample, filter, and blit R16_UNORM images.` | The device does not have to, and yours does not. If it is only the blit that is missing, the levels could be made on the CPU (section 8) |

</details>

## Exit check

Run the finished demo under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] **No crack over the island, either.** Make the clear colour magenta as in section 5,
      and switch the sky off. Look for specks towards the coast (**Back to the viewpoint**,
      then 665 pixels to the right), and towards the highest top (**Back to the viewpoint**,
      then 385 to the left). The horizon is in row 250 of 720 now. There is none.
- [ ] **What the culling did.** Put `VK_CULL_MODE_BACK_BIT` back, and look at the same two
      views. **Predict** what comes back, and why. Then put `NONE` and the pale blue back.
- [ ] **You stand on the island.** Fly at the highest top with Shift and W, and dive with Q.
      You stop 1.5 m above the ground, and ride up on it.
- [ ] **No file.** Rename `Island.png` beside the executable, and run. **Predict** the log,
      the panel and the picture. Then name it back.

<details>
<summary>Check your predictions</summary>

- A few single specks, perhaps none. On a software driver there were ten in the first view
  and one in the second. They are the seals that the rounding has turned away from you.
- A warning that begins with `No heightmap:`, and **Heightmap none: noise alone**. The
  ground is Part 1's hills, now with a sea in their valleys.

</details>

---

## Where to go from here

- **Finer ground than 8 m** would need a larger map. At 1 m for 100 km it has 20 GB. Then it
  is cut into tiles, and they are loaded around you as you go. *The Witcher 3* does that
  (Gollent, in the sources).
- **If you see a ring's border move over the ground,** let each vertex near the outer edge
  glide to where the next ring would draw it. This is called a *morph band* (Losasso and
  Hoppe).
- **If the vertex shader takes too long:** each vertex is worked out six times now, once for
  each triangle that has it. With an index buffer the graphics card can use it again.
- **If you want culling back:** draw twice, the grid with culling and the seals without. The
  cull mode has to be dynamic for that, as in Chapter 35's flat pipeline.

---

## Sources

More of them: [Where each idea comes from](ConceptSources.md#far-view-composition-and-optional-continuations).

- Frank Losasso and Hugues Hoppe, *Geometry Clipmaps: Terrain Rendering Using
  Nested Regular Grids*, SIGGRAPH 2004. The nested rings, each twice the size,
  following the viewer, and the band at each ring's edge that blends toward
  the coarser ring.
- Arul Asirvatham and Hugues Hoppe, *Terrain Rendering Using GPU-Based
  Geometry Clipmaps*, GPU Gems 2, chapter 2, 2005. The same rings, with the
  work moved to the GPU.
- Marcin Gollent, *Landscape Creation and Rendering in REDengine 3*, GDC 2014.
  *The Witcher 3*'s terrain as a geometry clipmap, with tiles streamed into its
  levels.
- Hans Theobald Beyer, *Implementation of a method for hydraulic erosion*,
  bachelor's thesis, Technische Universität München, 2015. The raindrop
  erosion in `make_island.py`.
- Christophe Schlick, *An Inexpensive BRDF Model for Physically-based
  Rendering*, 1994: the Fresnel term.
- The Vulkan specification, "Required Format Support": which formats every
  device must sample, filter and blit, and that `R16_UNORM` is not among them;
  and `VkPhysicalDeviceLimits::subTexelPrecisionBits`, whose minimum is 4.

---

## Appendix — `make_island.py`

The script that writes the heightmap: `Assets/Terrain/make_island.py`, plain Python 3. You
need it only to change the island. (In Chapter 38 the same script writes the map of the
ground's materials, too. The file on `start` has that part already.)

| File | Made by | What it is |
| --- | --- | --- |
| `Island/Island.png` | `python make_island.py` | the heightmap: 4,096 × 4,096 texels of 16 bits, 8 m each, −200 to 1,000 m as 0 to 65,535; 17.5 MB (in the private repository in Git LFS) |
| `Island/IslandQuick.png` | `--quick` | a preview of 1,024 × 1,024 texels of 32 m, from a sixteenth of the drops. (Two small maps of materials come with it.) |
| `Island/IslandMaterials0.png`, `IslandMaterials1.png` | the same run | Chapter 38's map of materials |

| Step | Functions | What they do |
| --- | --- | --- |
| 1 | `catmull_rom`, `enlarge_line`, `enlarge`, `value_noise` | Catmull-Rom's smooth curve through every sample, used to make value noise from a coarse random lattice and, in step 3, to enlarge a grid |
| 1 | `smoothstep`, `make_shape` | the 1,024 x 1,024 grid of 32 m: a coastline bent by noise, and mountains where a sum of noise octaves is high, taller toward the middle |
| 2 | `erode` | one raindrop at a time; below |
| 2 | `soften`, `shrink`, `erode_coarse_to_fine` | a 3 x 3 blur; a grid made smaller; the drops run first on a grid four times coarser, then two, then the grid itself, each pass adding what it changed |
| 2b | `box_blur`, `slope_grid`, `make_materials`, `write_png_rgb`, `sha256` | Chapter 38's material map, and a fingerprint of each file written; Chapter 38's appendix |
| 3, 4 | `png_chunk`, `write_png`, `main` | the highest point scaled to `PEAK`; the grid enlarged four times with detail noise added on land; heights stored as 0 to 65,535 in a 16-bit grayscale PNG |

This is `erode`. A few lines of the file are left out here. They are marked `# Chapter 38`,
and change no height.

```python
# Raindrops, one at a time (Hans Theobald Beyer, "Implementation of a method for hydraulic erosion", 2015).
# Each starts somewhere at random with a little water and no soil, and steps one cell at a time downhill,
# keeping some of its direction (inertia). How much soil it can carry grows with how steeply it is falling,
# how fast it moves, and how much water it has left. Carrying less than that, it picks soil up; carrying
# more, or going uphill, it drops some. The soil comes from, and goes to, the four cells around it.
def erode(heights, work, droplets, rng):
    cell = SIZE * TEXEL / work   # metres per cell of this grid
    w = work
    h = array.array("d", (v / cell for row in heights for v in row))   # heights in cells: slopes are plain numbers
    INERTIA, CAPACITY, MIN_SLOPE = 0.1, 4.0, 0.01
    DEPOSIT, ERODE, EVAPORATE, GRAVITY, STEPS = 0.02, 0.15, 0.02, 4.0, 64
    sqrt = math.sqrt
    random01 = rng.random
    for _ in range(droplets):
        x = 1.0 + random01() * (w - 3)
        y = 1.0 + random01() * (w - 3)
        dx = dy = 0.0
        speed, water, soil = 1.0, 1.0, 0.0
        for _ in range(STEPS):
            ix, iy = int(x), int(y)
            fx, fy = x - ix, y - iy
            i = iy * w + ix
            h00, h10, h01, h11 = h[i], h[i + 1], h[i + w], h[i + w + 1]
            gx = (h10 - h00) * (1.0 - fy) + (h11 - h01) * fy
            gy = (h01 - h00) * (1.0 - fx) + (h11 - h10) * fx
            here = h00 + (h10 - h00) * fx + (h01 - h00) * fy + (h00 - h10 - h01 + h11) * fx * fy
            dx = dx * INERTIA - gx * (1.0 - INERTIA)
            dy = dy * INERTIA - gy * (1.0 - INERTIA)
            length = sqrt(dx * dx + dy * dy)
            if length < 1e-9:
                break
            dx /= length
            dy /= length
            x += dx
            y += dy
            if x < 1.0 or y < 1.0 or x >= w - 2 or y >= w - 2:
                break
            jx, jy = int(x), int(y)
            gx2, gy2 = x - jx, y - jy
            k = jy * w + jx
            a, b, c, d = h[k], h[k + 1], h[k + w], h[k + w + 1]
            there = a + (b - a) * gx2 + (c - a) * gy2 + (a - b - c + d) * gx2 * gy2
            if there < 0.0:
                break   # into the sea, which carries its soil away: the coast keeps its shape
            drop = there - here   # negative going downhill
            capacity = max(-drop, MIN_SLOPE) * speed * water * CAPACITY
            if soil > capacity or drop > 0.0:
                amount = min(drop, soil) if drop > 0.0 else (soil - capacity) * DEPOSIT
                soil -= amount
            else:
                amount = -min((capacity - soil) * ERODE, -drop)
                soil -= amount
            # amount > 0 deposits, < 0 erodes; shared by the four cells the drop was among.
            h[i] += amount * (1.0 - fx) * (1.0 - fy)
            h[i + 1] += amount * fx * (1.0 - fy)
            h[i + w] += amount * (1.0 - fx) * fy
            h[i + w + 1] += amount * fx * fy
            speed = sqrt(max(speed * speed - drop * GRAVITY, 0.0))
            water *= 1.0 - EVAPORATE
    return [[h[j * w + i] * cell for i in range(w)] for j in range(w)]
```

(Why does it run on coarser grids first? A drop takes 64 steps at most. On cells of 32 m
that is 2 km, enough for a gully, and not for a long valley. On a grid four times as coarse
it is 8 km.)

Next: [37 — Objects at a Distance](37-Objects-At-A-Distance.md)
