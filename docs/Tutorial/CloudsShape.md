# 28 — Clouds, page 2: shape

**Chapter 28's pages:** [1. Part 1 — Light through a layer](28-Clouds.md) · **2. Part 2 — Shape** · [3.
Parts 3 and 4 — Light, finished, and cost](CloudsTheLightAndTheCost.md).

Page 1 ended with a slab of fog in daylight, 2.5 km thick and the same everywhere
([section 6](28-Clouds.md#6-sunlight)). This page gives it a shape. The prerequisites are the chapter's, in its
[header](28-Clouds.md).

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 11, in section 7 | Balls of cloud, and a cut through them | An egg box |
| 12, in section 7 | A random place for each ball | Balls anywhere, and a slow program |
| 13, in section 7 | An image with a depth, filled once | The same, and fast |
| 14, end of section 7 | Everything joined together | A closed ceiling |
| 15, end of section 8 | A map of the weather | The map, in red and green |
| 16, in section 9 | Where clouds may be, and how high they grow | Gaps, and then towers |
| 17, in section 9 | Bulges, and ragged edges | Heaps of cloud |
| 18, end of section 9 | A mip level, chosen by hand | Fewer crumbs near the horizon |
| [19, end of section 10](#clouds-shape-checkpoint) | The wind | The sky moves |

<a id="clouds-shape"></a>

# Part 2 — Shape (sections 7–10)

The march asks one question over and over: how much cloud is at this point? The answer was 1
everywhere, or 1 except in a shaft. Everything that makes a sky look like a sky is in a better
answer. This page finds it piece by piece, and each piece repairs what is wrong with the picture
before it. The way is that of *Horizon Zero Dawn*, from Andrew Schneider's talks of 2015 and 2017.

Start the program anew before you begin. The clouds' settings are not saved, so then they are as
they should be: 0.02 per metre, and **Uniform layer** is off.

## 7. Noise that tiles, in three dimensions

### Balls in rows

The shaft was a hole in fog. Turn it around: balls of cloud in clear air. In `cloudDensity`, the
last line goes, and in its place

```glsl
    // For now: a ball of cloud in the middle of every cube of 2 km.
    vec3 q = fract(p / 2000.0) - 0.5;
    return max(1.0 - 2.0 * length(q), 0.0);
```

**Work it out:** what does it return in the middle of a ball, 500 m away from the middle,
and 1,000 m away from it?

<details>
<summary>Check your answer</summary>

1, 0.5 and 0. `q` counts in cells of 2 km, so 1,000 m are 0.5. The ball touches the walls of its
cell, and beyond it there is clear air.

</details>

A cloud with light and shade is hard to judge. So look at the density itself: at a flat cut through
the layer, at one height, seen from below. The panel has a **View** for that already, "Density
slice".

**Write it:** in `debugView`, in place of its last line. The settings have the height, in
`clouds.sliceAltitude`. Where does the line of sight meet it? And what is the density there?

<details>
<summary>Check your answer</summary>

It is section 3's formula, with another height:

```glsl
    float altitude = clouds.sliceAltitude;
    float t        = (altitude - eye.y) / direction.y;
    vec3 p = eye + direction * t;
    return vec4(vec3(cloudDensity(p)), 1.0);
```

</details>

Its slider goes below the **View** list, in `drawCloudPanel`:

```cpp
        changed |= pf::debug_panels::sliderFloat("Slice altitude (m)", &settings.sliceAltitude, 0.0f, 10000.0f, "%.0f", clampInput);
```

### Checkpoint 11: an egg box

First "Shaded": rows of dark balls hang in the sky, and between them it is blue. Then
"Density slice", with the altitude at 3,000 m: round discs in rows, white in their middle
and black around them.

**Predict:** drag the altitude down to 2,000 m. What do you see, and why?

<details>
<summary>Check your answer</summary>

Nothing. The cells are 2 km high, too: one row of balls has its middle at 3,000 m, and the one below
at 1,000 m. At 2,000 m the two only just touch. (Of the lower row, only the caps reach into the
layer.)

</details>

No sky looks like an egg box.

### A random place for each ball

Leave each ball in its cell, but put its middle anywhere in there, at random. Random and yet
the same in each frame: that is a hash of the cell, as in Chapter 20. `Random.glsl` has it.

Noise gets a file of its own, `Shaders/Clouds/CloudNoise.glsl`. When it is there, run
`GenerateProjects.bat`. From then on the build compiles a shader anew when you change this
file. Without that it would not notice:

```glsl
// Shaders/Clouds/CloudNoise.glsl - Chapter 28. Noise for the clouds, on a lattice of cells.
// Include Random.glsl first.
#ifndef PF_CLOUD_NOISE_GLSL
#define PF_CLOUD_NOISE_GLSL

// The random stream of one lattice cell. `seed` gives each use its own points.
uint latticeHash(ivec3 cell, int period, uint seed)
{
    return pcgHash(uint(cell.x) ^ pcgHash(uint(cell.y) ^ pcgHash(uint(cell.z) ^ seed)));
}

#endif
```

It returns the state of a random stream for one cell. Three calls of `randomFloat` make a point of
it: `vec3(cell)` plus three numbers from 0 to 1.

<a id="ch28-worley-in-three-dimensions"></a>

### Attempt CH28-worley-in-three-dimensions: the nearest of many points

Write, below `latticeHash`,

```glsl
float worleyNoise(vec3 p, int period, uint seed)
```

It has `period` cells on each unit of `p`, and one random point in each cell. It returns the
distance from `p` to the nearest of these points, counted in cells, and never more than 1.

Begin with the simplest version: look only at the point of the cell in which `p` lies. To
see it, let the march include `CloudNoise.glsl` below `Random.glsl`, with
`const float SHAPE_SCALE = 8000.0;` below `PI`, and let `cloudDensity` end with

```glsl
    // For now: the noise, worked out at every step. Cells of 2 km.
    float nearest = worleyNoise(p / SHAPE_SCALE, 4, 10u);
    return max(1.0 - 2.0 * nearest, 0.0);
```

Look at the slice at 3,000 m. Say what is wrong with it, and then repair `worleyNoise`.

**Acceptance:** in the slice every ball is a whole disc, wherever you look. Some are near
each other, and some are far apart. Nothing moves.

**Transfer:** the function never returns more than 1. Without that limit, would the cells that you
search still be enough?

<details>
<summary>Hint 1: the cuts</summary>

The balls are cut off along straight lines. Where do these lines run? What does a place on
one side of such a line know about the ball on the other side?

</details>

<details>
<summary>Hint 2: who can be nearer?</summary>

The point of a neighbour may lie right behind the wall. So ask the neighbours, too. In three
dimensions, how many cells touch yours, with those at its edges and corners?

</details>

<details>
<summary>Hint 3: the loop</summary>

Three loops from −1 to 1 around `ivec3(floor(q))`, where `q = p * float(period)`. For each cell the
stream, the point, and `min` of the nearest so far and `distance(q, point)`. Start with 1.0.

</details>

<details>
<summary>Worked solution: 27 cells</summary>

```glsl
float worleyNoise(vec3 p, int period, uint seed)
{
    vec3  q       = p * float(period);
    ivec3 home    = ivec3(floor(q));
    float nearest = 1.0;
    for (int dz = -1; dz <= 1; ++dz)
    {
        for (int dy = -1; dy <= 1; ++dy)
        {
            for (int dx = -1; dx <= 1; ++dx)
            {
                ivec3 cell  = home + ivec3(dx, dy, dz);
                uint  state = latticeHash(cell, period, seed);
                vec3  point = vec3(cell) + vec3(randomFloat(state), randomFloat(state), randomFloat(state));
                nearest = min(nearest, distance(q, point));
            }
        }
    }
    return nearest;
}
```

With one cell the balls are cut off at the walls, because a place beyond the wall does not know of
them.

**The transfer.** No. A cell that you leave out is at least one whole cell away from `p`, so
its point can never be nearer than 1, and the limit makes the search complete. Without the
limit, all points of the 27 cells can be farther away than 1, and then one in a cell farther
out may be the nearest.

</details>

This is **Worley noise**, after Steven Worley, who described it in 1996. Clouds use it
turned around: one minus the distance, so that every point is a bright blob with dark seams
around it. The next picture has both, side by side. (It calls the distance F1, as Worley
did.)

![A slice through Worley noise four cells across, one point per cube. On the left, F1, the distance to the nearest point: near 0, dark, where a point lies in or near the slice, lighter toward the seams; on the right, max(1 - F1, 0), what clouds use: a round, bright blob around each point, fainter for points farther off the slice, with dark seams between them.](images/worley-distance-and-inverted.svg)

### Checkpoint 12: and it is slow

Now set **View** to "Shaded". There are round clouds at random places, some of them grown
together. That looks much more like a sky. Then look at the "Frame" window. (Choose
"IMMEDIATE" as the present mode there, or the display's rate hides the difference.) Write
down the milliseconds. (Leave **Steps** and **Light steps** alone until checkpoint 13. They
can make it ten times as much work, and a slower graphics card may then need so long for one
frame that Windows takes it away from the program.)

**Work it out:** how many cells does one line of sight look at, at the most? And a finished cloud
needs more than this one noise: three finer ones of the same kind, and four of another that looks at
8 corners each. How many is it then?

<details>
<summary>Check your answer</summary>

448 questions for the density (section 6), and 27 cells for each: 12,096. With all of them
it is 448 × (4 × 27 + 4 × 8) = 62,720, for a single line of sight. There are 197,000 of
these in every frame.

And the noise itself never changes. Whoever asks at the same place gets the same answer, in every
frame.

</details>

### An image with a depth

So work it out once, and store it. An image can hold it, if it has a depth as well as a width and a
height.

> **Jump:** a 3D image is a stack of pictures, and it is read with three coordinates.
> Everything that Chapter 15 said about textures holds: the format, the sampler, the filter,
> the mip levels. Each only gets a third direction. A linear filter now blends the eight
> texels around a point, and not four, and each mip level has half the depth as well.

**Work it out:** four bytes for each texel. How large is an image of 128 × 128 × 128 texels?
And one of 256 × 256 × 256? How much do all the smaller mip levels add?

<details>
<summary>Check your answer</summary>

| Image | Texels | Memory | With its mip levels |
| --- | --- | --- | --- |
| 128³ | 2,097,152 | 8 MiB | 9.1 MiB |
| 256³ | 16,777,216 | 64 MiB | 73 MiB |
| 32³, for section 9 | 32,768 | 128 KiB | 146 KiB |
| a flat one of 512², for section 8 | 262,144 | 1 MiB | |

Twice the size is eight times the memory. For the same reason the mip levels cost little:
each has an eighth of the texels of the one above it, and 1/8 + 1/64 + 1/512 + ... is a
seventh. (For a flat image it is a third.)

</details>

So the noise gets 128 texels in each direction, for 8 km of the world: one texel for 62 m.
Beyond that the sampler repeats it. The format is `R8G8B8A8_UNORM`. Every graphics card can
write it from a compute shader and blit it with a linear filter, and it has four channels,
which we will need.

**This is `Shaders/Clouds/CloudShapeNoise.comp.glsl`.** One invocation makes one texel. For now it
makes one kind of noise and leaves three channels empty:

```glsl
// Shaders/Clouds/CloudShapeNoise.comp.glsl - Chapter 28 section 7. Fills the 128^3 shape
// volume once, at setup.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "Random.glsl"
#include "CloudNoise.glsl"

layout(local_size_x = 4, local_size_y = 4, local_size_z = 4) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image3D shapeVolume;

void main()
{
    ivec3 texel = ivec3(gl_GlobalInvocationID);
    ivec3 size  = imageSize(shapeVolume);
    if (any(greaterThanEqual(texel, size))) { return; }   // the dispatch rounds up

    vec3 p = (vec3(texel) + 0.5) / vec3(size);   // 0..1 across the volume

    float worley = 1.0 - worleyNoise(p, 4, 10u);   // round blobs, four in each direction
    imageStore(shapeVolume, texel, vec4(worley, 0.0, 0.0, 0.0));
}
```

**In `Clouds.h`**, include `PillowFort/VulkanGraphics/GpuTimestamps.h`. An image of noise
and its two views go above the class:

```cpp
// One image of noise and its mip chain (section 7): sampled through `view`, every level, and written by
// the generation pass through `storageView`, level 0 alone.
struct NoiseImage
{
    VkImage       image       = VK_NULL_HANDLE;
    VmaAllocation allocation  = VK_NULL_HANDLE;
    VkImageView   view        = VK_NULL_HANDLE;
    VkImageView   storageView = VK_NULL_HANDLE;
    VkExtent3D    extent{};
    uint32_t      mipLevels   = 0;
};
```

Why two views? The march reads all levels. But a shader can only write into the first level of a
view, so the shader that makes the noise gets a view with that one level alone.

Two private functions, below `CreateDescriptors`:

```cpp
    InitializationResult CreateNoise();         // section 7
    InitializationResult GenerateNoise();       // section 7
```

and the members. This section fills the first image, section 8 the two others:

```cpp
    // Section 7: the noise, and the one sampler all three are read through.
    NoiseImage m_shape;                            // 128^3, with mips
    NoiseImage m_detail;                           // 32^3, with mips
    NoiseImage m_weather;                          // 512^2
    VkSampler  m_noiseSampler = VK_NULL_HANDLE;    // linear between texels and levels, repeating
```

```cpp
    CloudTimings  m_timings;
```

`CloudTimings` goes into `CloudSettings.h`, below `CloudSettings`. The bake writes its first number:

```cpp
// What the clouds cost on the GPU, in milliseconds, from timestamps (section 14).
struct CloudTimings
{
    double generateMs = 0.0;   // the noise, once, at Initialize
    double marchMs    = 0.0;   // this frame's faces
    double drawMs     = 0.0;   // blending the cube over the sky
};
```

**In `Clouds.cpp`**, right below the opening of the namespace, two helpers. Chapter 20's
`createStorageImage` makes neither a depth nor a second view, so this one is written out:

```cpp
static InitializationResult createNoiseImage(VulkanContext& context, VkExtent3D extent, bool mipmapped,
                                             const char* name, NoiseImage& noise)
{
    const bool volume = extent.depth > 1;
    noise.extent    = extent;
    noise.mipLevels = mipmapped ? std::bit_width(std::max({ extent.width, extent.height, extent.depth })) : 1;

    const VkImageCreateInfo imageInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType     = volume ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D,
        .format        = VK_FORMAT_R8G8B8A8_UNORM,
        .extent        = extent,
        .mipLevels     = noise.mipLevels,
        .arrayLayers   = 1,
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = VK_IMAGE_USAGE_STORAGE_BIT         // the generation pass writes level 0
                       | VK_IMAGE_USAGE_SAMPLED_BIT         // the march reads every level
                       | VK_IMAGE_USAGE_TRANSFER_SRC_BIT    // each level is the blit source of the next
                       | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocationInfo{ .usage = VMA_MEMORY_USAGE_AUTO };
    if (vmaCreateImage(context.allocator, &imageInfo, &allocationInfo, &noise.image, &noise.allocation, nullptr)
        != VK_SUCCESS)
    {
        return InitializationResult::failure(std::format("vmaCreateImage failed for the cloud {}.", name));
    }

    const VkImageViewType viewType = volume ? VK_IMAGE_VIEW_TYPE_3D : VK_IMAGE_VIEW_TYPE_2D;
    const VkImageViewCreateInfo sampledInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = noise.image,
        .viewType         = viewType,
        .format           = imageInfo.format,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, noise.mipLevels, 0, 1 },
    };
    VkImageViewCreateInfo storageInfo = sampledInfo;
    storageInfo.subresourceRange.levelCount = 1;   // imageStore reaches only a view's base level
    if (vkCreateImageView(context.device, &sampledInfo, nullptr, &noise.view) != VK_SUCCESS ||
        vkCreateImageView(context.device, &storageInfo, nullptr, &noise.storageView) != VK_SUCCESS)
    {
        return InitializationResult::failure(std::format("vkCreateImageView failed for the cloud {}.", name));
    }
    return InitializationResult::success();
}
```

```cpp
static void destroyNoiseImage(VulkanContext& context, NoiseImage& noise)
{
    vkDestroyImageView(context.device, noise.storageView, nullptr);
    vkDestroyImageView(context.device, noise.view, nullptr);
    vmaDestroyImage(context.allocator, noise.image, noise.allocation);   // null image: no-op
    noise = {};
}
```

`Shutdown` uses the second one. Above the line that destroys the cube:

```cpp
        destroyNoiseImage(m_context, m_weather);
        destroyNoiseImage(m_context, m_detail);
        destroyNoiseImage(m_context, m_shape);
```

Above its `if` the sampler goes, and it becomes null with the others:

```cpp
    vkDestroySampler(device, m_noiseSampler, nullptr);
```

```cpp
    m_noiseSampler    = VK_NULL_HANDLE;
```

**This is `CreateNoise`**, below `CreateDescriptors`. It makes the image, the sampler that
repeats, and fills in binding 1 of the march's set, which was a hole until now:

```cpp
InitializationResult Clouds::CreateNoise()
{
    if (auto result = createNoiseImage(m_context, { CLOUD_SHAPE_SIZE, CLOUD_SHAPE_SIZE, CLOUD_SHAPE_SIZE }, false,
                                       "shape volume", m_shape); !result)        { return result; }

    // Linear between texels and between mip levels, and repeating: every image holds whole periods of
    // its noise, so the world can be tiled with it.
    const VkSamplerCreateInfo samplerInfo{
        .sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter    = VK_FILTER_LINEAR,
        .minFilter    = VK_FILTER_LINEAR,
        .mipmapMode   = VK_SAMPLER_MIPMAP_MODE_LINEAR,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .maxLod       = VK_LOD_CLAMP_NONE,
    };
    if (vkCreateSampler(m_context.device, &samplerInfo, nullptr, &m_noiseSampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateSampler failed for the cloud noise.");
    }

    if (auto result = GenerateNoise(); !result) { return result; }

    // The march's bindings 1 to 3, which CreateDescriptors left for here.
    const VkDescriptorImageInfo shape{ .sampler = m_noiseSampler, .imageView = m_shape.view,
                                       .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    const VkWriteDescriptorSet writes[] = {
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_marchSet, .dstBinding = 1,
          .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &shape },
    };
    vkUpdateDescriptorSets(m_context.device, 1, writes, 0, nullptr);
    return InitializationResult::success();
}
```

**This is `GenerateNoise`.** It runs once, so it makes its own descriptor set, its own
pipeline and a clock, uses them, and throws them away. A lambda, `release`, does that on
every way out. Destroying a null handle does nothing, so it can be called at any time. The
lists have one entry each for now:

```cpp
InitializationResult Clouds::GenerateNoise()
{
    // One layout for every generation shader: a single storage image at binding 0, whatever its
    // dimensions - a descriptor does not say whether its image is 2D or 3D, the view does.
    const VkDescriptorSetLayoutBinding binding{ .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
                                                .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT };
    VkDescriptorSetLayout setLayout      = VK_NULL_HANDLE;
    VkDescriptorPool      pool           = VK_NULL_HANDLE;
    VkPipelineLayout      pipelineLayout = VK_NULL_HANDLE;
    std::array<VkPipeline, 1>      pipelines{};
    std::array<VkDescriptorSet, 1> sets{};
    GpuTimestamps                  timer;   // two timestamps, around the whole generation

    const auto release = [&] {
        for (VkPipeline pipeline : pipelines) { vkDestroyPipeline(m_context.device, pipeline, nullptr); }
        vkDestroyPipelineLayout(m_context.device, pipelineLayout, nullptr);
        vkDestroyDescriptorPool(m_context.device, pool, nullptr);
        vkDestroyDescriptorSetLayout(m_context.device, setLayout, nullptr);
        timer.Shutdown();
    };

    // Chapter 20 section 4's helper: a set of the one binding for each image.
    if (!createDescriptorSets(m_context, { &binding, 1 }, setLayout, pool, sets))
    {
        release();
        return InitializationResult::failure("Creating the cloud noise's descriptors failed.");
    }
    const VkPipelineLayoutCreateInfo pipelineLayoutInfo{
        .sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1,
        .pSetLayouts    = &setLayout,
    };
    if (vkCreatePipelineLayout(m_context.device, &pipelineLayoutInfo, nullptr, &pipelineLayout) != VK_SUCCESS)
    {
        release();
        return InitializationResult::failure("Creating the cloud noise's pipeline layout failed.");
    }

    const std::array<const NoiseImage*, 1> images{ &m_shape };
    const char* const shaders[] = { "Clouds/CloudShapeNoise.comp.spv" };
    for (size_t i = 0; i < 1; ++i)
    {
        const VkDescriptorImageInfo target{ .imageView = images[i]->storageView, .imageLayout = VK_IMAGE_LAYOUT_GENERAL };
        const VkWriteDescriptorSet  write{
            .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet          = sets[i],
            .dstBinding      = 0,
            .descriptorCount = 1,
            .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
            .pImageInfo      = &target,
        };
        vkUpdateDescriptorSets(m_context.device, 1, &write, 0, nullptr);
        pipelines[i] = createComputePipeline(m_context.device, m_pipelineCache, shaders[i], pipelineLayout);
        if (pipelines[i] == VK_NULL_HANDLE)
        {
            release();
            return InitializationResult::failure("Creating a cloud noise pipeline failed.");
        }
    }
    if (auto result = timer.Initialize(m_context, 2); !result)
    {
        release();
        return result;
    }

    const InitializationResult generated = immediateSubmit(m_context, [&](VkCommandBuffer commandBuffer) {
        timer.Reset(commandBuffer, 0);
        timer.Write(commandBuffer, 0, 0);

        for (const NoiseImage* image : images)
        {
            transitionImage(commandBuffer, image->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                            VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
        }

        // One invocation per texel: groups of 4 x 4 x 4 for the volumes.
        constexpr uint32_t VOLUME_GROUP = 4;
        const uint32_t groups[1][3] = {
            { groupCount(CLOUD_SHAPE_SIZE, VOLUME_GROUP), groupCount(CLOUD_SHAPE_SIZE, VOLUME_GROUP), groupCount(CLOUD_SHAPE_SIZE, VOLUME_GROUP) },
        };
        for (size_t i = 0; i < 1; ++i)
        {
            vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipelines[i]);
            vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout,
                                    0, 1, &sets[i], 0, nullptr);
            vkCmdDispatch(commandBuffer, groups[i][0], groups[i][1], groups[i][2]);
        }

        for (const NoiseImage* image : images)
        {
            transitionImage(commandBuffer, image->image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        }

        timer.Write(commandBuffer, 0, 1);
    });
    if (!generated)
    {
        release();
        return generated;
    }

    // immediateSubmit waited for its fence, so both timestamps are final.
    if (timer.Read(0))
    {
        m_timings.generateMs = timer.Milliseconds(0, 1);
        Log::info(std::format("Clouds: the noise took {:.1f} ms on the GPU.", m_timings.generateMs).c_str());
    }
    release();
    return InitializationResult::success();
}
```

**Work it out:** the image goes through three states here: made, written, read. Say for each
of the two `transitionImage` calls what it waits for and who waits for it.

<details>
<summary>Check your answer</summary>

The first waits for nothing: nobody has touched the image. The compute shader waits for it,
because it writes. The second waits for the writes of that shader. The march waits for it,
in every frame that follows, because a barrier reaches into all work that is submitted
later.

</details>

`Initialize` calls it after `CreateDescriptors`, whose set it needs:

```cpp
    if (auto result = CreateNoise(); !result)         { return result; }   // section 7
```

Run `GenerateProjects.bat` for the new shader, build, and start the program. The picture is
still the slow one, because the march does not read the image yet. But the console has a new
line, with the time that the noise took. And the validation layer is silent.

**In the march**, `CloudNoise.glsl` is not needed any more: take its include out. Below the cube's
binding comes

```glsl
layout(set = 0, binding = 1) uniform sampler3D   shapeVolume;          // section 7
```

and `cloudDensity` ends with

```glsl
    // For now: the noise, out of the image.
    vec4  shape = textureLod(shapeVolume, p / SHAPE_SCALE, 0.0);
    return max(2.0 * shape.r - 1.0, 0.0);
```

**Work it out:** the noise in the march returned `1.0 - 2.0 * nearest`. The image holds one
minus the distance. Is this the same?

<details>
<summary>Check your answer</summary>

Yes. With *w* = 1 − *d*, 2*w* − 1 = 1 − 2*d*.

</details>

### Checkpoint 13: fast, with a cut

Build, and run it. Look at the "Frame" window: the milliseconds are back
where they were before the noise. The console says once, at the start, what the image has
cost: `Clouds: the noise took N ms on the GPU.` On an RTX 4060 Laptop and on a Radeon 890M
the finished noise takes 4 to 9 ms, once.

In front of you and to your left the balls lie elsewhere, because the image holds four cells
in each direction and repeats them. Now look at the slice, straight up. Two straight cuts
cross above you, and balls end there as if somebody had used a knife.

<a id="ch28-noise-that-repeats"></a>

### Attempt CH28-noise-that-repeats: a picture without a border

The image has 4 cells in each direction, the cells 0 to 3, and it repeats after 8 km. You
stand at the origin of the world, where one copy ends and the next one begins. Find out why
the balls are cut there, and repair `CloudNoise.glsl`.

**Acceptance:** straight above you all discs are whole. So they are 8 km farther on.

**Transfer:** a second noise in the same image shall be twice as fine:
`worleyNoise(p, 8, ...)`. After how many cells does this one have to repeat?

<details>
<summary>Hint 1: who are the neighbours?</summary>

Take a place in cell 3, near its far wall. The loop asks cell 4. But what will really stand
there, in the next copy of the image?

</details>

<details>
<summary>Hint 2: what has to be the same</summary>

Cell 4 has to get the random numbers of cell 0, and cell −1 those of cell 3. That is a remainder: 4
modulo 4 is 0. Only take care of the −1: GLSL does not say what `%` does with a negative number.

</details>

<details>
<summary>Hint 3: once, and only once</summary>

`cell` is used twice: for the hash, and as the place of the point. Only the first may be
wrapped. The point of cell 4 has the random numbers of cell 0, but it still lies behind the
wall of cell 3.

</details>

<details>
<summary>Worked solution: wrap the hash</summary>

```glsl
uint latticeHash(ivec3 cell, int period, uint seed)
{
    uvec3 wrapped = uvec3(cell + period) % uint(period);
    return pcgHash(wrapped.x ^ pcgHash(wrapped.y ^ pcgHash(wrapped.z ^ seed)));
}
```

| Cell | Wrapped | So its point is that of cell |
| --- | --- | --- |
| −1 | 3 | 3: to the left of cell 0 stands the last cell |
| 0 | 0 | 0 |
| 3 | 3 | 3 |
| 4 | 0 | 0: to the right of cell 3 stands the first one |

No cell is ever below −1, so adding one period makes it positive.

**The transfer.** After 8. The image still holds the noise exactly once. If it repeated
after 4 cells, it would hold it twice, and that is a waste, but no cut. After 5 or 6 there
would be one.

</details>

### Everything joined

The balls hang there one by one. A real cloud is one mass with bulges on it. Worley noise makes good
bulges. What makes a good mass?

**Gradient noise** does (Chapter 27, section 2). It has a random slope at each corner of its
cells and blends between them, so it rolls up and down without a break. In three dimensions
a cell has eight corners, and the slopes are Chapter 21's directions, spread evenly over a
ball. Everything else is as in two dimensions. As there, several of them are added, each
twice as fine as the one before and half as strong.

**Work it out:** the first one of the sum has 4 cells across the image. The second is twice as fine.
Which `period` does it need, and the third and the fourth?

<details>
<summary>Check your answer</summary>

8, 16 and 32. The number of cells across the image doubles each time, and each noise has to come out
even at the border. In code that is `period << octave`.

</details>

Add these three functions to `CloudNoise.glsl`, below `worleyNoise`:

```glsl
// A random unit vector for a lattice point: Chapter 21 section 3's sphere burst, with
// cos(theta) uniform over the whole -1..1 and the angle around the axis uniform.
vec3 latticeGradient(ivec3 point, int period, uint seed)
{
    uint  state    = latticeHash(point, period, seed);
    float cosTheta = 2.0 * randomFloat(state) - 1.0;
    float sinTheta = sqrt(max(0.0, 1.0 - cosTheta * cosTheta));
    float phi      = randomFloat(state) * 6.28318530718;
    return vec3(sinTheta * cos(phi), sinTheta * sin(phi), cosTheta);
}

// Chapter 27 section 2's gradient noise, in three dimensions: eight corners instead of
// four, each contributing its gradient dotted with the offset to p, blended with the
// same quintic along x, then y, then z. Mostly -0.4..0.4; zero at every lattice point.
float gradientNoise(vec3 p, int period, uint seed)
{
    vec3  q    = p * float(period);
    ivec3 cell = ivec3(floor(q));
    vec3  f    = q - vec3(cell);
    vec3  u    = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);

    float n000 = dot(latticeGradient(cell + ivec3(0, 0, 0), period, seed), f - vec3(0.0, 0.0, 0.0));
    float n100 = dot(latticeGradient(cell + ivec3(1, 0, 0), period, seed), f - vec3(1.0, 0.0, 0.0));
    float n010 = dot(latticeGradient(cell + ivec3(0, 1, 0), period, seed), f - vec3(0.0, 1.0, 0.0));
    float n110 = dot(latticeGradient(cell + ivec3(1, 1, 0), period, seed), f - vec3(1.0, 1.0, 0.0));
    float n001 = dot(latticeGradient(cell + ivec3(0, 0, 1), period, seed), f - vec3(0.0, 0.0, 1.0));
    float n101 = dot(latticeGradient(cell + ivec3(1, 0, 1), period, seed), f - vec3(1.0, 0.0, 1.0));
    float n011 = dot(latticeGradient(cell + ivec3(0, 1, 1), period, seed), f - vec3(0.0, 1.0, 1.0));
    float n111 = dot(latticeGradient(cell + ivec3(1, 1, 1), period, seed), f - vec3(1.0, 1.0, 1.0));

    float nearZ = mix(mix(n000, n100, u.x), mix(n010, n110, u.x), u.y);
    float farZ  = mix(mix(n001, n101, u.x), mix(n011, n111, u.x), u.y);
    return mix(nearZ, farZ, u.z);
}

// Octaves (Chapter 27 section 2): each one twice the frequency and half the weight of the
// one before, divided by the total weight so the range stays that of one octave or less.
// The period doubles with the frequency, so every octave still tiles.
float gradientFbm(vec3 p, int period, int octaves, uint seed)
{
    float sum    = 0.0;
    float weight = 1.0;
    float total  = 0.0;
    for (int octave = 0; octave < octaves; ++octave)
    {
        sum    += weight * gradientNoise(p, period << octave, seed + uint(octave));
        total  += weight;
        weight *= 0.5;
    }
    return sum / total;
}
```

Four of them together stay between about −0.25 and 0.25. Twice that, plus 0.5, fills the
range from 0 to 1.

**Work it out:** *w* is the Worley blob, *p* the gradient noise, both from 0 to 1. The
result shall be high where *either* of them is high. Start from the blob, and fill *p* of
what is missing to 1. Write that down as a formula. What comes out inside of a blob, with
*w* = 0.8 and *p* = 0.5? And in a gap, with *w* = 0.1 and *p* = 0.5?

<details>
<summary>Check your answer</summary>

*w* + *p* (1 − *w*). Inside of the blob it is 0.8 + 0.5 × 0.2 = 0.9: the blob stays a blob.
In the gap it is 0.1 + 0.5 × 0.9 = 0.55: a bridge. This is known as **Perlin-Worley noise**.

</details>

**This is `CloudShapeNoise.comp.glsl`, finished.** The three other channels get finer blobs
for section 9: 8, 16 and 32 cells across, so 1 km, 500 m and 250 m wide. Each has a `seed`
of its own, or the fine points would be the coarse ones, only smaller:

```glsl
// Shaders/Clouds/CloudShapeNoise.comp.glsl - Chapter 28 section 7. Fills the 128^3 shape
// volume once, at setup. Every channel holds exactly one period of its noise, so the
// volume tiles in all three directions.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "Random.glsl"
#include "CloudNoise.glsl"

layout(local_size_x = 4, local_size_y = 4, local_size_z = 4) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image3D shapeVolume;

void main()
{
    ivec3 texel = ivec3(gl_GlobalInvocationID);
    ivec3 size  = imageSize(shapeVolume);
    if (any(greaterThanEqual(texel, size))) { return; }   // the dispatch rounds up

    vec3 p = (vec3(texel) + 0.5) / vec3(size);   // 0..1 across the volume

    // R: Perlin-Worley. Inverted Worley at 4 cells is a lattice of round blobs; gradient
    // noise, stretched from about -0.25..0.25 to 0..1, joins them into a connected mass.
    // worley + perlin * (1 - worley) is high wherever either one is.
    float perlin       = clamp(gradientFbm(p, 4, 4, 0u) * 2.0 + 0.5, 0.0, 1.0);
    float worley       = 1.0 - worleyNoise(p, 4, 10u);
    float perlinWorley = worley + perlin * (1.0 - worley);

    // G, B, A: inverted Worley at 8, 16, and 32 cells - billows two, four, and eight times
    // smaller, which the march erodes the blobs with.
    vec4 value = vec4(perlinWorley,
                      1.0 - worleyNoise(p, 8, 11u),
                      1.0 - worleyNoise(p, 16, 12u),
                      1.0 - worleyNoise(p, 32, 13u));
    imageStore(shapeVolume, texel, value);
}
```

And the march takes the first channel as it is. `cloudDensity` ends, for now, with

```glsl
    vec4  shape   = textureLod(shapeVolume, p / SHAPE_SCALE, 0.0);
    float density = shape.r;
    return density;
```

### Checkpoint 14: a closed ceiling

The slice looks like marble: one connected mass, with soft light and dark places in it, and no cut
anywhere. Hardly a place is black. On average the noise is 0.74.

In "Shaded" that is a closed lid from one horizon to the other, dark blue, without a gap. It is all
cloud. Something has to say where clouds may be.

## 8. The weather map

From above, a sky is not the same everywhere. There are groups of clouds and wide gaps of
several kilometres between them. Here they grow high, and there they stay flat. So put a map
under the sky. Schneider calls it the **weather map**: a flat image, laid over the world,
that says for each place how cloudy it is and which kind of cloud grows there.

It is made like the shape. It is one slice through the three-dimensional noise, with a fixed
`z`, so it repeats without a cut, too. **This is `Shaders/Clouds/CloudWeather.comp.glsl`:**

```glsl
// Shaders/Clouds/CloudWeather.comp.glsl - Chapter 28 section 8. Fills the 2D weather map
// once, at setup: R is how cloudy each place is, G which type of cloud grows there.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "Random.glsl"
#include "CloudNoise.glsl"

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D weatherMap;

void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size  = imageSize(weatherMap);
    if (any(greaterThanEqual(texel, size))) { return; }

    // One slice through the 3D noise: it tiles in x and y, and z stays fixed.
    vec3 p = vec3((vec2(texel) + 0.5) / vec2(size), 0.5);

    float cloudiness = clamp(gradientFbm(p, 4, 5, 30u) * 2.0 + 0.5, 0.0, 1.0);
    float cloudType  = clamp(gradientFbm(p, 2, 3, 40u) * 2.0 + 0.5, 0.0, 1.0);
    imageStore(weatherMap, texel, vec4(cloudiness, cloudType, 0.0, 1.0));
}
```

**Work it out:** the map covers 40 km of the world. How large are its cloudy regions,
roughly? And how large are the regions with one kind of cloud?

<details>
<summary>Check your answer</summary>

The first noise has 4 cells across the map, so about 10 km, with finer structure from the
other four of its sum. The kind has 2 cells: about 20 km.

</details>

While you are here, make the third image, too. Section 9 needs it for the edges. It is the
Worley noise once more, small and fine, and there is nothing new in it. **This is
`Shaders/Clouds/CloudDetailNoise.comp.glsl`:**

```glsl
// Shaders/Clouds/CloudDetailNoise.comp.glsl - Chapter 28 section 8. Fills the 32^3 detail
// volume once, at setup: inverted Worley at three frequencies, for eroding the edges.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "Random.glsl"
#include "CloudNoise.glsl"

layout(local_size_x = 4, local_size_y = 4, local_size_z = 4) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image3D detailVolume;

void main()
{
    ivec3 texel = ivec3(gl_GlobalInvocationID);
    ivec3 size  = imageSize(detailVolume);
    if (any(greaterThanEqual(texel, size))) { return; }

    vec3 p = (vec3(texel) + 0.5) / vec3(size);

    // A is unused: RGBA8 is on the storage formats every device supports, RGB8 is not.
    vec4 value = vec4(1.0 - worleyNoise(p, 2, 20u),
                      1.0 - worleyNoise(p, 4, 21u),
                      1.0 - worleyNoise(p, 8, 22u),
                      1.0);
    imageStore(detailVolume, texel, value);
}
```

**From one image to three.** In `GenerateNoise`, the lists grow. The five changed places:

```cpp
    std::array<VkPipeline, 3>      pipelines{};
    std::array<VkDescriptorSet, 3> sets{};
```

```cpp
    const std::array<const NoiseImage*, 3> images{ &m_shape, &m_detail, &m_weather };
    const char* const shaders[] = { "Clouds/CloudShapeNoise.comp.spv", "Clouds/CloudDetailNoise.comp.spv",
                                    "Clouds/CloudWeather.comp.spv" };
```

```cpp
        constexpr uint32_t MAP_GROUP    = 8;
        const uint32_t groups[3][3] = {
            { groupCount(CLOUD_SHAPE_SIZE, VOLUME_GROUP), groupCount(CLOUD_SHAPE_SIZE, VOLUME_GROUP), groupCount(CLOUD_SHAPE_SIZE, VOLUME_GROUP) },
            { groupCount(CLOUD_DETAIL_SIZE, VOLUME_GROUP), groupCount(CLOUD_DETAIL_SIZE, VOLUME_GROUP), groupCount(CLOUD_DETAIL_SIZE, VOLUME_GROUP) },
            { groupCount(CLOUD_WEATHER_SIZE, MAP_GROUP), groupCount(CLOUD_WEATHER_SIZE, MAP_GROUP), 1 },
        };
```

and both loops now run to 3. In `CreateNoise`, two more images below the first:

```cpp
    if (auto result = createNoiseImage(m_context, { CLOUD_DETAIL_SIZE, CLOUD_DETAIL_SIZE, CLOUD_DETAIL_SIZE }, false,
                                       "detail volume", m_detail); !result)      { return result; }
    if (auto result = createNoiseImage(m_context, { CLOUD_WEATHER_SIZE, CLOUD_WEATHER_SIZE, 1 }, false,
                                       "weather map", m_weather); !result)       { return result; }
```

two more infos below that of the shape:

```cpp
    const VkDescriptorImageInfo detail{ .sampler = m_noiseSampler, .imageView = m_detail.view,
                                        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    const VkDescriptorImageInfo weather{ .sampler = m_noiseSampler, .imageView = m_weather.view,
                                         .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
```

and two more writes. The call then writes 3 of them, not 1:

```cpp
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_marchSet, .dstBinding = 2,
          .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &detail },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_marchSet, .dstBinding = 3,
          .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &weather },
```

**Reading the map.** The panel has one number for the whole sky, **Coverage**, from 0 to 1.
It pushes the map up or down. For a place where the map says *w*, the cover is

$$
\text{cover} = \operatorname{clamp}(w + 2c - 1,\ 0,\ 1)
$$

**Work it out:** what does a place with *w* = 0.6 get for *c* = 0, 0.35, 0.5 and 0.85?

<details>
<summary>Check your answer</summary>

| *c* | Cover | The sky |
| --- | --- | --- |
| 0 | 0 | empty everywhere |
| 0.35 | 0.3 | only the cloudiest places are left |
| 0.5 | 0.6 | the map as it was made |
| 0.85 | 1 | as cloudy as it gets, almost everywhere |

</details>

In the march, the two bindings, and below `SHAPE_SCALE` the size of the map:

```glsl
layout(set = 0, binding = 2) uniform sampler3D   detailVolume;         // section 8
layout(set = 0, binding = 3) uniform sampler2D   weatherMap;           // section 8
```

```glsl
const float WEATHER_SCALE = 40000.0;
```

and above `cloudDensity` a function that reads it. For the kind of cloud the panel can have its own
opinion; a number below 0 means "ask the map":

```glsl
// Section 8: how cloudy it is above this place, and which kind of cloud grows there, each 0 to 1.
vec2 weatherAt(vec3 p)
{
    vec2 weather  = textureLod(weatherMap, p.xz / WEATHER_SCALE, 0.0).rg;
    float cover   = clamp(weather.r + 2.0 * clouds.coverage - 1.0, 0.0, 1.0);
    float type    = clouds.cloudType < 0.0 ? weather.g : clouds.cloudType;
    return vec2(cover, type);
}
```

**The Coverage view** shows both, red and green, where the line of sight meets the base of
the clouds. In `debugView`, the line of `altitude` becomes the first of these, and the
second goes below the line of `p`:

```glsl
    float altitude = clouds.debugView == CLOUD_VIEW_COVERAGE ? clouds.bottom : clouds.sliceAltitude;
```

```glsl
    if (clouds.debugView == CLOUD_VIEW_COVERAGE) { return vec4(weatherAt(p), 0.0, 1.0); }
```

**The panel** gets three buttons and three controls, above "Altitude (m)". The buttons set
the coverage and the kind together. From there every slider still moves:

```cpp
    // Section 8: three starting points; every slider below still moves from there.
    if (ImGui::Button("Clear"))
    {
        settings.coverage = 0.35f; settings.typeFromWeather = false; settings.cloudType = 1.0f; changed = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Scattered"))
    {
        settings.coverage = 0.5f; settings.typeFromWeather = true; changed = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Overcast"))
    {
        settings.coverage = 0.85f; settings.typeFromWeather = false; settings.cloudType = 0.3f; changed = true;
    }
    changed |= pf::debug_panels::sliderFloat("Coverage", &settings.coverage, 0.0f, 1.0f, "%.3f", clampInput);
    changed |= ImGui::Checkbox("Type from weather map", &settings.typeFromWeather);
    if (!settings.typeFromWeather)
    {
        changed |= pf::debug_panels::sliderFloat("Type", &settings.cloudType, 0.0f, 1.0f, "%.2f (0 stratus, 1 cumulus)", clampInput);
    }
```

### Checkpoint 15: a map in the sky

Run `GenerateProjects.bat`, and build. Set **View** to "Coverage". Straight up there is one
color, because you see only a few kilometres of the map. Look toward the horizon, where the
view takes in tens of kilometres: red, green, yellow and dark patches, pressed flat by the
distance. Drag **Coverage** down, and the red drains out. Untick **Type from weather map**,
and the green is the same everywhere.

The clouds themselves do not know of the map yet. "Shaded" is still a closed lid.

## 9. The density

You have a shape that is cloud everywhere, and a map that says where cloud may be. This section puts
them together in `cloudDensity`, and then it works on the result until it looks like clouds. Do not
mind that they are dark. That is a matter of light, and section 11 repairs it.

Leave **Uniform layer** off, press "Clear", set **View** to "Shaded", and look up at about
25°. "Clear" sets the coverage to 0.35 and makes every cloud a cumulus.

<a id="ch28-coverage"></a>

### Attempt CH28-coverage: where clouds may be

At each point the shape says how dense the cloud would be there, from 0 to 1.
`weatherAt(p).x` is the cover of this place, also from 0 to 1. Make one density of the two.
With a cover of 1 the shape has to stay as it is. With a cover of 0 there must be nothing.
In between, a lower cover shall mean *smaller* clouds with wider gaps between them.

There are two simple ways: multiply, or subtract. Try the one that you think of first. Look at the
sky, and drag **Coverage**.

**Acceptance:** at 0.35 there is blue sky beside large, heavy clouds. At 0 the sky is empty,
and at 1 it is the closed lid of checkpoint 14. The middle of a cloud stays thick in all of
them. (At 0.5 the lid is still closed, and only lighter in some places. That is right, for
now.)

**Transfer:** Schneider's talk writes it in another way: stretch the shape so that the range
from 1 − cover to 1 becomes 0 to 1, and then multiply by the cover. Show that this is your
formula.

<details>
<summary>Hint 1: try to multiply</summary>

If you multiply, the lid stays closed nearly all the way down. Why? Take a density of 0.1,
everywhere. How much light gets through 2,500 m of it, at 0.02 per metre?

</details>

<details>
<summary>Hint 2: what has to go first?</summary>

A gap opens where the density is exactly 0. Which places shall lose their cloud first: those
where the shape is thick, or those where it is thin? What operation takes the thin ones away
completely, and leaves the thick ones?

</details>

<details>
<summary>Hint 3: how much to take away</summary>

With a cover of 1 nothing goes away, and with 0 everything up to 1. So take away 1 − cover,
and never go below 0.

</details>

<details>
<summary>Worked solution: one subtraction</summary>

```glsl
    vec4  shape   = textureLod(shapeVolume, p / SHAPE_SCALE, 0.0);
    float density = shape.r;

    // What the weather lets through: only the thickest parts of the shape where the cover is low.
    vec2 weather = weatherAt(p);
    density  = max(density + weather.x - 1.0, 0.0);
    return density;
```

A density of 0.1 everywhere makes an optical depth of 0.1 × 0.02 × 2500 = 5, and $e^{-5}$ is
less than one percent. So thin fog is a closed lid, too, and multiplying only makes it
thinner. The subtraction cuts away what is thin:

| Shape | Cover 1 | Cover 0.6 | Cover 0.3 | Cover 0.15 |
| --- | --- | --- | --- | --- |
| 0.8, near the middle of a blob | 0.8 | 0.4 | 0.1 | 0 |
| 0.55, in a gap between blobs | 0.55 | 0.15 | 0 | 0 |

At a low cover only the middles of the blobs are left. That is why the clouds of a fine day
are small and round, and not large and pale.

**The transfer.** With *s* for the shape and *c* for the cover, stretching is (*s* − (1 −
*c*)) / *c*. Times *c*, the division goes away: *s* + *c* − 1.

</details>

### Checkpoint 16: gaps, and then towers

With "Clear" about a quarter of the sky is blue. "Scattered" and "Overcast" are still
closed. Look at the slice with "Clear", and drag the altitude from the base to the top: the
clouds are just as large at 3,900 m as at 1,600 m. They fill the layer from the bottom to
the top, and the layer cuts them off flat, below and above.

A real cloud does not. A cumulus has a flat base and grows to a round top. A stratus is a
thin sheet. So each kind gets a **profile** over the height: from the base up it rises from
0 to 1, stays there for a while, and falls to 0 again. Four heights describe it, as parts of
the layer:

| Kind | Four heights | Full from | to | Nothing above |
| --- | --- | --- | --- | --- |
| Stratus, 0 | 0, 0.05, 0.10, 0.25 | 125 m | 250 m | 625 m |
| Stratocumulus, 0.5 | 0, 0.10, 0.30, 0.50 | 250 m | 750 m | 1,250 m |
| Cumulus, 1 | 0, 0.10, 0.60, 0.95 | 250 m | 1,500 m | 2,375 m |

(The metres are counted from the base, in the layer of 2,500 m.) Between two kinds the four numbers
blend, so the clouds change slowly from one region of the map to the next.

**Write it** as a function above `cloudDensity`:

```glsl
float heightProfile(float height, float cloudType);
```

`height` runs from 0 at the base to 1 at the top. The three kinds are `vec4` constants, `STRATUS`,
`STRATOCUMULUS` and `CUMULUS`. Two calls of `smoothstep` make a profile out of one of them. How?

<details>
<summary>Check your answer</summary>

One that rises between the first two heights, times one minus one that rises between the last two:

```glsl
const vec4 STRATUS       = vec4(0.0, 0.05, 0.10, 0.25);
const vec4 STRATOCUMULUS = vec4(0.0, 0.10, 0.30, 0.50);
const vec4 CUMULUS       = vec4(0.0, 0.10, 0.60, 0.95);

float heightProfile(float height, float cloudType)
{
    vec4 type = cloudType < 0.5 ? mix(STRATUS, STRATOCUMULUS, cloudType * 2.0)
                                : mix(STRATOCUMULUS, CUMULUS, cloudType * 2.0 - 1.0);
    return smoothstep(type.x, type.y, height) * (1.0 - smoothstep(type.z, type.w, height));
}
```

![A cumulus's profile, with height in the layer upward and the share of the shape kept across. From 0 to 0.10 it rises, a smoothstep from 0 to 1; from 0.10 to 0.60 the shape is kept whole; from 0.60 to 0.95 it falls, a smoothstep from 1 back to 0; above 0.95 nothing is kept.](images/cumulus-height-profile.svg)

</details>

**Work it out:** the density gets multiplied by the profile. Before the cover is taken off,
or after it? Take a place near the top of a cloud, where the profile is 0.5, with a shape of
0.8 and a cover of 0.6. What comes out each way? And which way gives a cloud a round top?

<details>
<summary>Check your answer</summary>

Before: 0.8 × 0.5 = 0.4, and 0.4 + 0.6 − 1 is 0: no cloud. After: 0.8 + 0.6 − 1 = 0.4, times
0.5 is 0.2: a thinner cloud, but it reaches just as far to the side.

So before. Then the cloud gets narrower the higher it gets, and only its thickest part
reaches the top. Afterwards, it would keep its walls and only fade out.

</details>

In `cloudDensity`, above the line that takes the cover off:

```glsl
    density *= heightProfile(height, weather.y);
```

**Run it,** and press "Clear". The clouds are rounder now, and there is more sky. In the
slice they are smaller at 3,200 m than at 2,000 m, and at 3,900 m there is nothing. Then
drag **Type** from 1 down to 0: the towers sink down to a thin sheet.

### Bulges

The lumps are as smooth as pillows. A cumulus is made of bulges with creases between them.
You have three finer kinds of blobs in the image already, and nobody has looked at them: 1
km, 500 m and 250 m wide, in the channels G, B and A. Added up with the weights 0.625, 0.25
and 0.125 they make one number, `billows`: near 1 on a bulge, and low in a crease.

Now take more away in the creases than on the bulges. For that you need a small tool that
you will use twice. A **remap** moves a range to 0 to 1, and cuts off what lies outside:

$$
\operatorname{remap01}(x, \text{low}, \text{high}) = \operatorname{clamp}\left(\frac{x - \text{low}}{\text{high} - \text{low}},\ 0,\ 1\right)
$$

What is at *low* becomes 0, and what is at *high* becomes 1. Raise *low*, and everything
thin is eaten away, while the thick parts are stretched to their old height.

```glsl
float remap01(float value, float low, float high)
{
    return clamp((value - low) / (high - low), 0.0, 1.0);
}
```

**Work it out:** the shape is 0.7, and *high* is 1. *Low* shall be 0 on a perfect bulge, and
at most 0.5 in the deepest crease. Write *low* as a formula with `billows` in it. What is
left of the 0.7 with `billows` at 0.8, and what with 0.2?

<details>
<summary>Check your answer</summary>

*low* = (1 − billows) × 0.5. On the bulge that is 0.1, and (0.7 − 0.1) / 0.9 = 0.67. In the
crease it is 0.4, and (0.7 − 0.4) / 0.6 = 0.5.

The 0.5 is the setting **Billows**, `clouds.billows`. At 0 the bulges are gone.

</details>

`remap01` goes above `heightProfile`. In `cloudDensity`, these two take the place of the
line that sets `density` to `shape.r`:

```glsl
    float billows       = shape.g * 0.625 + shape.b * 0.25 + shape.a * 0.125;
    float density       = remap01(shape.r, (1.0 - billows) * clouds.billows, 1.0);
```

The slider gets a group of its own, which grows with the next two steps. In `drawCloudPanel`, above
"Light":

```cpp
    if (ImGui::TreeNode("Shape and wind"))
    {
        changed |= pf::debug_panels::sliderFloat("Billows", &settings.billows, 0.0f, 1.0f, "%.3f", clampInput);
        ImGui::TreePop();
    }
```

**Run it,** and drag **Billows** from 0 to 1. The undersides get lumps and hollows.

### Ragged edges

The smallest bulge is 250 m wide, and the edge of a real cloud is torn at a few tens of
metres. That is what the third image is for. It repeats every 700 m and has 32 texels on
that way, 22 m each. It eats at the density with the same tool: *low* is high where its own
blobs are thin.

**Work it out:** say that *low* = (1 − wisps) × 0.5, where `wisps` is the sum of this
image's three channels. Take a place at the edge of a cloud with a density of 0.3. What is
left of it where `wisps` is 0.4, and where it is 0.9? And of a place in the middle, with 0.9
and 0.4?

<details>
<summary>Check your answer</summary>

At the edge: *low* is 0.3, and nothing is left. With 0.9 it is 0.05, and (0.3 − 0.05) / 0.95
= 0.26: almost all of it. In the middle: (0.9 − 0.3) / 0.7 = 0.86. So the middle survives,
and the edge is torn.

</details>

Below `SHAPE_SCALE`:

```glsl
const float DETAIL_SCALE  = 700.0;
```

At the end of `cloudDensity`, in place of `return density;`:

```glsl
    if (!withDetail || density <= 0.0) { return density; }

    // The edges, eaten by small Worley noise.
    vec3  detail    = textureLod(detailVolume, p / DETAIL_SCALE, 0.0).rgb;
    float wisps     = detail.r * 0.625 + detail.g * 0.25 + detail.b * 0.125;
    return remap01(density, (1.0 - wisps) * clouds.erosion, 1.0);
```

**Work it out:** `withDetail` is new. The walk toward the sun does not need these edges: how
much sunlight gets to the middle of a cloud does not depend on its frayed rim. How many
reads of an image does one line of sight save, at the most?

<details>
<summary>Check your answer</summary>

Six of the seven questions of each step come from that walk, so 64 × 6 = 384. That is why
the function gets a parameter, and why it returns early. It also returns early where there
is no cloud at all, and in most skies that is most of the way.

</details>

So `cloudDensity` gets its second parameter:

```glsl
float cloudDensity(vec3 p, bool withDetail)
```

The compiler shows you the three places that call it. The march and the slice say `true`, and
`opticalDepthToSun` says `false`. The slider goes below **Billows**:

```cpp
        changed |= pf::debug_panels::sliderFloat("Erosion", &settings.erosion, 0.0f, 1.0f, "%.3f", clampInput);
```

### Checkpoint 17: heaps of cloud

Now the big masses fall apart into heaps with ragged edges, and small ones float alone. Try
the three buttons once more. "Clear" has a few small clouds. "Scattered" is no lid any more:
half of the sky is blue between its heaps. "Overcast" is a low, flat lid, with a hole here
and there. Drag **Erosion** down to 0 and up again.

Then look low, at 5° to 10° above the horizon, and go close to the screen. The clouds there
are made of crumbs, and the crumbs flicker.

### Which mip level: a footprint, worked out by hand

**Work it out:** a texel of the cube spans 2 / 256 of a radian. How many metres is that at a
distance of 2 km, 10 km and 30 km? And how far apart are two texels of the shape? What does
that mean for two neighbouring lines of sight at 30 km?

<details>
<summary>Check your answer</summary>

16 m, 78 m and 234 m. Two texels of the shape are 8,000 / 128 = 62.5 m apart. At 30 km two
neighbours look at places that are almost four texels apart, and the smallest bulge is 250 m
wide. So each of them picks a value that has almost nothing to do with the other. And the
detail is three times as fine.

</details>

This is Chapter 15's glittering floor, and the cure is the same: a smaller level of the
image, in which these texels are averaged already. Two things are missing: the levels, and
somebody who chooses one.

**The levels.** `createNoiseImage` can make them; it was told `false` until now. Say `true`
for the shape and for the detail. The map stays without. The levels get filled by blits, as
in Chapter 15, section 5, only that a blit now halves the depth as well. Below
`destroyNoiseImage`:

```cpp
static void blitMipChain(VkCommandBuffer commandBuffer, const NoiseImage& noise)
{
    int32_t width  = static_cast<int32_t>(noise.extent.width);
    int32_t height = static_cast<int32_t>(noise.extent.height);
    int32_t depth  = static_cast<int32_t>(noise.extent.depth);
    for (uint32_t level = 1; level < noise.mipLevels; ++level)
    {
        // The level above was just written - by the generation pass or the last blit - and is read now.
        memoryBarrier(commandBuffer,
                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_BLIT_BIT,
                      VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);

        const int32_t nextWidth  = std::max(width / 2, 1);
        const int32_t nextHeight = std::max(height / 2, 1);
        const int32_t nextDepth  = std::max(depth / 2, 1);
        const VkImageBlit blit{
            .srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, level - 1, 0, 1 },
            .srcOffsets     = { { 0, 0, 0 }, { width, height, depth } },
            .dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, level, 0, 1 },
            .dstOffsets     = { { 0, 0, 0 }, { nextWidth, nextHeight, nextDepth } },
        };
        vkCmdBlitImage(commandBuffer, noise.image, VK_IMAGE_LAYOUT_GENERAL, noise.image, VK_IMAGE_LAYOUT_GENERAL,
                       1, &blit, VK_FILTER_LINEAR);
        width  = nextWidth;
        height = nextHeight;
        depth  = nextDepth;
    }
}
```

Every level stays in `GENERAL` here. A blit may read and write that layout, too, and so one memory
barrier for each level is enough. In `GenerateNoise`, below the loop with the dispatches:

```cpp
        blitMipChain(commandBuffer, m_shape);
        blitMipChain(commandBuffer, m_detail);
```

Run it. The picture is right, because nobody reads the new levels yet. But at the start the
validation layer reports `SYNC-HAZARD-WRITE-AFTER-WRITE` at `vkCmdBlitImage`.

**Work it out:** the blit writes a level. Who has written the same level before it, so that
the layer speaks of a second write? (No shader has.)

<details>
<summary>Check your answer</summary>

The barrier in front of the dispatches. A change of the layout is a write, to all levels of
the image. It says that the compute shader has to wait for it. The blits write levels 1 and
up, they come first there, and nobody told them to wait.

The barrier at the end has the same gap. It lets the march wait for the compute shader, but
not for the blits. (The layer may complain about that one, too.)

</details>

So the first barrier lets both wait:

```cpp
            transitionImage(commandBuffer, image->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                            VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_BLIT_BIT,
                            VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT);
```

and the last one waits for both:

```cpp
            transitionImage(commandBuffer, image->image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_BLIT_BIT,
                            VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT,
                            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
```

These are the rows "Noise images before generation" and "Noise images finished, sampled by
the march" in Chapter 4's appendix.

<a id="ch28-mip-from-a-footprint"></a>

### Attempt CH28-mip-from-a-footprint: a level for each step

In a fragment shader the graphics card finds the level by itself, from the pixels beside it.
A compute shader has no neighbours, so `textureLod` wants the number from you. Level 0 has
the full size, and each further level has texels twice as wide.

Work out a level for the shape and one for the detail, at each step of the march.
`cloudDensity` gets a third parameter for it, `float footprint`: how wide, in metres, a
texel of the cube is at this distance. The walk to the sun passes on the footprint of the
step from which it starts.

**Acceptance:** straight up hardly anything changes. Near the horizon there are fewer crumbs, and
they flicker less.

**Transfer:** you make the faces of the cube twice as wide, 512 texels. Which levels does
the march read then?

<details>
<summary>Hint 1: from metres to a level</summary>

How many texels of the image fit into the footprint? With 1 it is level 0, with 2 it is
level 1, with 4 it is level 2. Which function is that?

</details>

<details>
<summary>Hint 2: near by</summary>

Close to you a footprint is narrower than a texel of the image, and then the logarithm is
negative. Take the larger of this number and 1 first.

</details>

<details>
<summary>Hint 3: the names</summary>

Three constants: `TEXEL_ANGLE`, `SHAPE_TEXEL` and `DETAIL_TEXEL`, each a quotient of numbers
that you have. In the march, `footprint = t * TEXEL_ANGLE`. In `debugView` the same, with
its own `t`.

</details>

<details>
<summary>Worked solution: a logarithm to the base of 2</summary>

The constants go below `DETAIL_SCALE`, because two of them need the lines above:

```glsl
const float TEXEL_ANGLE   = 2.0 / float(CLOUD_FACE_SIZE);
const float SHAPE_TEXEL   = SHAPE_SCALE / float(CLOUD_SHAPE_SIZE);
const float DETAIL_TEXEL  = DETAIL_SCALE / float(CLOUD_DETAIL_SIZE);
```

In `cloudDensity`, and its parameter `float footprint`:

```glsl
    float shapeLod      = log2(max(footprint / SHAPE_TEXEL, 1.0));
    vec4  shape         = textureLod(shapeVolume, p / SHAPE_SCALE, shapeLod);
```

```glsl
    float detailLod = log2(max(footprint / DETAIL_TEXEL, 1.0));
    vec3  detail    = textureLod(detailVolume, p / DETAIL_SCALE, detailLod).rgb;
```

In the loop of `marchClouds`:

```glsl
        float footprint = t * TEXEL_ANGLE;   // section 9: how wide this texel is, out here
        float density   = cloudDensity(p, true, footprint);
```

`opticalDepthToSun(vec3 p, float footprint)` passes it on, and `debugView` ends with

```glsl
    return vec4(vec3(cloudDensity(p, true, t * TEXEL_ANGLE)), 1.0);
```

| Distance | Footprint | Level of the shape | Level of the detail |
| --- | --- | --- | --- |
| 2 km, straight up | 16 m | 0 | 0 |
| 10 km | 78 m | 0.3 | 1.8 |
| 30 km | 234 m | 1.9 | 3.4 |

A level like 1.8 is a mixture of two, because the sampler is linear between levels, too.

**The transfer.** A texel is half as wide then, so each level is one less, where it was at
least 1. The clouds get sharper only if the image has something sharper to give.

</details>

### Checkpoint 18: fewer crumbs

Compare the lower part of the sky with what it was. The crumbs have not gone away
altogether: what is left of them comes from the jitter, and section 13 takes care of that.
And right above the horizon there is a strip of pure noise. That is section 12.

## 10. Wind

The sky stands still. Chapter 27's gusts moved over the grass by one trick: the noise stays
as it is, and one reads it at a place that moves.

<a id="ch28-wind"></a>

### Attempt CH28-wind: the sky moves on

The panel has a speed, in metres per second, and an angle: the direction *to* which the wind
blows, in degrees, from −Z toward +X. The push constants have a place for a velocity,
`clouds.wind`, two numbers along `x` and `z`. The seconds are in `clouds.toSun.w`.

- In `MarchParameters`, fill in `.wind`, between `.origin` and `.sliceAltitude`.
- In the march, write `vec3 windOffset()`, how far the wind has blown since the start, in metres.
- In `cloudDensity` and `weatherAt`, move the places at which the images are read. The shape and the
  map move together. The detail moves 1.5 times as fast.

**Acceptance:** set **Blows toward** to 90, and the clouds move toward +X. (From the start
you look along −Z, and +X is to your right.) At 0 they move away from you, toward −Z. At 10
m/s it takes some patience, at 60 m/s you see it at once. While they move their edges
change.

**Transfer:** the program has been running for an hour, at 10 m/s, and you turn the wind by
10°. What happens to the sky, and how far does it move?

<details>
<summary>Hint 1: which way does the place move?</summary>

Take a cloud at the place 100 in the noise. It shall be at 130 now. So at 130 you have to
read what is at 100: the place, minus how far the wind has blown.

</details>

<details>
<summary>Hint 2: an angle as a direction</summary>

At 0° the direction is (0, −1) in `x` and `z`, and at 90° it is (1, 0). The sine starts at
0, and the cosine at 1.

</details>

<details>
<summary>Hint 3: the detail</summary>

`(p - 1.5 * windOffset()) / DETAIL_SCALE`. For the shape, a variable `shapePosition` makes the line
easier to read.

</details>

<details>
<summary>Worked solution: read upwind</summary>

In `MarchParameters`:

```cpp
    const float     windAngle = glm::radians(settings.windAngle);   // Chapter 27's convention: from -Z toward +X
```

```cpp
        .wind          = glm::vec2(std::sin(windAngle), -std::cos(windAngle)) * settings.windSpeed,
```

In the march, above `weatherAt`:

```glsl
vec3 windOffset()
{
    return vec3(clouds.wind.x, 0.0, clouds.wind.y) * clouds.toSun.w;
}
```

In `cloudDensity`, for the shape:

```glsl
    vec3  shapePosition = p - windOffset();
    float shapeLod      = log2(max(footprint / SHAPE_TEXEL, 1.0));
    vec4  shape         = textureLod(shapeVolume, shapePosition / SHAPE_SCALE, shapeLod);
```

for the detail:

```glsl
    vec3  detail    = textureLod(detailVolume, (p - 1.5 * windOffset()) / DETAIL_SCALE, detailLod).rgb;
```

and in `weatherAt`:

```glsl
    vec2 weather  = textureLod(weatherMap, (p.xz - windOffset().xz) / WEATHER_SCALE, 0.0).rg;
```

**The transfer.** It jumps. The offset is the wind of this moment times all the time that
has passed, as if it had always blown like that. After an hour that is 36 km, and turned by
10° its end lies 6 km to the side. [Chapter 42](42-One-Wind.md) shows the cure for the wind in the grass,
and Chapter 56 gives it to the clouds over the island.

</details>

The sliders go below **Erosion**:

```cpp
        changed |= pf::debug_panels::sliderFloat("Wind (m/s)", &settings.windSpeed, 0.0f, 60.0f, "%.3f", clampInput);
        changed |= pf::debug_panels::sliderFloat("Blows toward", &settings.windAngle, 0.0f, 360.0f, "%.0f deg", clampInput);
```

Why does the detail run ahead? The whole cloud would only slide along, like a picture on a
wall. With a detail that goes at another speed, new bites are taken out of it all the time,
and old ones close. The clouds of a real sky change like that, too: on one side they dry up,
and on the other they grow.

<a id="clouds-shape-checkpoint"></a>

### Checkpoint 19: a sky that lives

Leave it running for half a minute. The clouds drift downwind, and their edges change as
they go. A cloud 3 km away moves by about one degree in five seconds.

Try the three skies, and look at "Coverage" and at the slice while the wind blows: the map
moves along with the clouds. With the sun behind you they are still dull and dark, and near
the horizon there is still a strip of noise. Those two are next.

---

Next in this chapter: [Parts 3 and 4 — Light, finished, and cost](CloudsTheLightAndTheCost.md).
