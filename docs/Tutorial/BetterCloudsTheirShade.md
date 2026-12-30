# 62 — Better Clouds, page 2: their shade

**Chapter 62's pages:** [1. Sections 1 to 5 — Finer and firmer](62-Better-Clouds.md) · **2. Sections 6 to 9 —
Their shade**.

**Goal:** a cloud passes before the sun, and its shade passes over the land. It stays off
until you tick a box.

![The same view twice, with torn clouds over an empty plain. On the left the sun stands free between them, and the ground is bright. On the right a cloud has moved before the sun, and the whole ground is dark blue.](images/62-cloud-passes.png)

This is what you have at the end of the page.

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 6, in section 6 | A file of its own for the clouds' shapes | Whether anything has changed |
| 7, in section 6 | A second small shader, and its picture | The clouds from above |
| 8, end of section 6 | The way to the sun | Three greys that you have worked out, and a time |
| 9, in section 7 | The map's way to every surface | First nothing. Then a dark ground, with two faults |
| 10, in section 7 | Two repairs | A cloud, the sun and the ground |
| 11, end of section 7 | Two more | The torn clouds again, and a low sun |

**Vulkan idea:** a compute pass writes an image, and everything that the sun lights reads it.

**Prerequisites:**

- [Page 1](62-Better-Clouds.md), whole, with its screenshot from checkpoint 5. [Its test](62-Better-Clouds.md#the-supplied-test) stands at stage 2.
- Chapter 28: the law of fog ([section 2](28-Clouds.md#2-fog-measured)), the walk to the sun ([section 6](28-Clouds.md#6-sunlight)), the
  wind ([section 10](CloudsShape.md#10-wind)), and where clouds fade ([section 12](CloudsTheLightAndTheCost.md#12-the-horizon)).
- Chapter 17: what `sunShadow` answers, and where ([section 7](17-Shadows.md#7-how-shadows-reach-the-shading)), and how it ends in the
  distance ([section 13](17-Shadows.md#13-choosing-a-cascade-per-pixel-and-hiding-the-seams)).
- [Chapter 22, section 6](22-Deferred-Shading.md#6-the-lighting-pass): the lighting pass has a set of its own, with set 0's numbers.
- [Chapter 7, section 2](07-ImGui.md#2-the-descriptor-pool--let-the-backend-make-it): a picture in a panel.

## Where this page's code goes

| File | Sections |
| --- | --- |
| **New:** `Shaders/Clouds/CloudDensity.glsl`, `CloudShade.comp.glsl` | 6 and 7 |
| `Shaders/Clouds/CloudMarch.comp.glsl` | 6 and 7 |
| `Shaders/Include/CloudTypes.h` | 6 |
| `Shaders/Include/CloudMath.h`, and in `VulkanGraphics`: `CloudSettings`, `Clouds` | 6 and 7 |
| `Shaders/Include/SharedShaderTypes.h`, `Shadows.glsl` | 7 |
| In `VulkanGraphics`: `Sky.h`, `ShadowMaps`, `DeferredShading`, `SceneRenderer` | 7 |
| `Demos/UsdViewer/UsdViewerDemo.cpp` | 7 |

`VulkanGraphics` and `Demos` are folders in `Source/PillowFort/`.

<a id="shade-each-run"></a>

## After each start, from checkpoint 7 on

Start as on [page 1](62-Better-Clouds.md#every-start):

```powershell
& .\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe --demo USD --scene ShadowTest.usda
```

1. **Mode** "Sun sky" and **Fly**, as there.
2. Ctrl+click **Coverage**, and type 0.35. (The button **Clear** changes more than that.)
3. Under **Shape and wind**, set **Firmness** to 3 and **Erosion** to 0. That makes smooth
   clouds. The end of section 7 says why. Leave **Fine wisps** at 0, and **Fine cube**
   unticked.
4. Set **Wind (m/s)** to what the checkpoint says.

To move the sun, go to the window "Scene". (Is its left edge behind "Tone mapping"? A click
on "Scene" brings it to the front.) Open the inner `ShadowTest` by its arrow, and scroll to
the end of its long list. Click `Sun`, and change the first number of **Rotation (deg)**:
−90 is straight overhead, −30 is 30° high. At the start it is −35.

---

## 6. How much sun gets through

A surface could do what a cloud does in Chapter 28: walk toward the sun, and add up the
cloud on the way. But two pixels are centimetres apart on the ground, and a cloud is
hundreds of metres wide. Nearly always they get the same answer.

So ask once for each *place*, and keep the answers in a map. One texel stands for one place,
and holds the share of the sunlight that gets through the clouds.

**Work it out:** the wind blows. Do you have to make the map anew in each frame? Look for
`windOffset()` in `CloudMarch.comp.glsl`. It moves three things. How fast does each of them
go?

<details>
<summary>Check your answer</summary>

Shape and weather go equally fast. So the wind only slides these clouds, and one map stays
right. It shows them as they stand without wind. Whoever looks something up has to look
further upwind.

The noise at the edges goes 1.5 times as fast. A map that only slides cannot hold it, so it
stays out.

</details>

> **Jump:** a map of the *whole* sky that stays still, while the place where you look
> slides. Chapter 17's shadow map was made anew in each frame, for what the camera sees.
> This one belongs to no camera and no moment. Keep two questions apart from here on: what
> is *in* the map, and *where* do I read it?

### The shapes move out

So the map needs the clouds of the march, but without the noise at their edges. That is the
first half of `cloudDensity`, and it gets a name of its own: `cloudShape`. Both halves move
into a file that march and map include.

**Work it out:** what must go along with `cloudDensity`, so that it still compiles? Follow
the names that it uses. And what stays?

<details>
<summary>Check your answer</summary>

Four pieces go, in this order:

1. The bindings 1, 2 and 3: the noise.
2. The push constants, `MarchBlock`.
3. Five numbers about the noise: `SHAPE_SCALE`, `DETAIL_SCALE`, `WEATHER_SCALE`,
   `SHAPE_TEXEL` and `FINE_SCALE`.
4. Everything from `windOffset` to the end of `cloudDensity`. That is seven functions, and
   the three kinds of clouds.

(Do your functions stand in another order than in the listing below? Keep it. A function
only has to stand above the first one that calls it.)

The cube, the sky, the reach of the marches, and all about light stay.

</details>

Make the file `Shaders/Clouds/CloudDensity.glsl`:

```glsl
// Shaders/Clouds/CloudDensity.glsl - Chapter 62 section 6: how much cloud there is at a point, for the march and for the
// map of the sun's light. Both have the same push constants and the same bindings 1 to 3, so they are declared here.
// A section without a chapter is Chapter 28's: from there comes everything but the finer wisps and firm().
#ifndef PF_CLOUD_DENSITY_GLSL
#define PF_CLOUD_DENSITY_GLSL

#include "CloudMath.h"    // CloudMarchParameters, cloudFineShare, cloudFirmness

#endif
```

Cut the four pieces out of the march, and paste them above the `#endif`, in this order. In
the march, this takes the place of the include of `CloudMath.h`:

```glsl
#include "CloudDensity.glsl"   // Chapter 62: cloudDensity, weatherAt, and what they read
```

Then cut the function in two, in the new file. The comment of `cloudDensity` and its first
line become:

```glsl
// Section 9: how much cloud there is at p before anything is taken off its edges, 0 to 1. Chapter 62's map asks for this alone.
// `footprint` is how wide, in metres, the texel this sample belongs to is out there; it picks the mip levels.
float cloudShape(vec3 p, float footprint)
```

And these take the place of its line with `density + weather.x`, and of the `if` below that:

```glsl
    return max(density + weather.x - 1.0, 0.0);
}

// Section 5, grown by section 9: how much cloud there is at p, 0 to 1. `withDetail` is false for the
// light march, which does not need the edges' fine detail (section 6). The slab has no edges.
float cloudDensity(vec3 p, bool withDetail, float footprint)
{
    float density = cloudShape(p, footprint);
    bool  slab    = (clouds.uniformLayer & 1u) != 0u;
    if (!withDetail || slab || density <= 0.0) { return firm(density); }
```

<details>
<summary>The whole new file, to compare</summary>

```glsl
// Shaders/Clouds/CloudDensity.glsl - Chapter 62 section 6: how much cloud there is at a point, for the march and for the
// map of the sun's light. Both have the same push constants and the same bindings 1 to 3, so they are declared here.
// A section without a chapter is Chapter 28's: from there comes everything but the finer wisps and firm().
#ifndef PF_CLOUD_DENSITY_GLSL
#define PF_CLOUD_DENSITY_GLSL

#include "CloudMath.h"    // CloudMarchParameters, cloudFineShare, cloudFirmness

layout(set = 0, binding = 1) uniform sampler3D   shapeVolume;          // section 7
layout(set = 0, binding = 2) uniform sampler3D   detailVolume;         // section 8
layout(set = 0, binding = 3) uniform sampler2D   weatherMap;           // section 8

layout(push_constant) uniform MarchBlock
{
    CloudMarchParameters clouds;
};

const float SHAPE_SCALE   = 8000.0;
const float DETAIL_SCALE  = 700.0;
const float WEATHER_SCALE = 40000.0;

const float SHAPE_TEXEL   = SHAPE_SCALE / float(CLOUD_SHAPE_SIZE);

// Chapter 62 section 2: the detail volume once more, smaller. 163 and 700 have no common factor: the two repeat together only after 114 km.
const float FINE_SCALE = 163.0;

vec3 windOffset()
{
    return vec3(clouds.wind.x, 0.0, clouds.wind.y) * clouds.toSun.w;
}

// Section 8: how cloudy it is above this place, and which kind of cloud grows there, each 0 to 1.
vec2 weatherAt(vec3 p)
{
    vec2 weather  = textureLod(weatherMap, (p.xz - windOffset().xz) / WEATHER_SCALE, 0.0).rg;
    float cover   = clamp(weather.r + 2.0 * clouds.coverage - 1.0, 0.0, 1.0);
    float type    = clouds.cloudType < 0.0 ? weather.g : clouds.cloudType;
    return vec2(cover, type);
}

float remap01(float value, float low, float high)
{
    return clamp((value - low) / (high - low), 0.0, 1.0);
}

const vec4 STRATUS       = vec4(0.0, 0.05, 0.10, 0.25);
const vec4 STRATOCUMULUS = vec4(0.0, 0.10, 0.30, 0.50);
const vec4 CUMULUS       = vec4(0.0, 0.10, 0.60, 0.95);

float heightProfile(float height, float cloudType)
{
    vec4 type = cloudType < 0.5 ? mix(STRATUS, STRATOCUMULUS, cloudType * 2.0)
                                : mix(STRATOCUMULUS, CUMULUS, cloudType * 2.0 - 1.0);
    return smoothstep(type.x, type.y, height) * (1.0 - smoothstep(type.z, type.w, height));
}

// Chapter 62 section 2: the small Worley noise that eats the edges, 0 to 1. One repeat of it is `scale` metres wide. A
// smaller repeat has smaller texels, so each scale has a mip level of its own (Chapter 28 section 9).
float wispsAt(vec3 p, float scale, float footprint)
{
    float texel = scale / float(CLOUD_DETAIL_SIZE);
    float lod   = log2(max(footprint / texel, 1.0));
    vec3  noise = textureLod(detailVolume, (p - 1.5 * windOffset()) / scale, lod).rgb;
    return noise.r * 0.625 + noise.g * 0.25 + noise.b * 0.125;
}

// Chapter 62 section 2: a firmer cloud is full sooner, so its rim is thinner. At 1 the density goes through untouched.
float firm(float density)
{
    float firmness = cloudFirmness(clouds.uniformLayer);
    return firmness > 1.0 ? min(density * firmness, 1.0) : density;
}

// Section 9: how much cloud there is at p before anything is taken off its edges, 0 to 1. Chapter 62's map asks for this alone.
// `footprint` is how wide, in metres, the texel this sample belongs to is out there; it picks the mip levels.
float cloudShape(vec3 p, float footprint)
{
    float height = (p.y - clouds.bottom) / (clouds.top - clouds.bottom);   // 0 at the base, 1 at the top
    if (height <= 0.0 || height >= 1.0) { return 0.0; }
    if ((clouds.uniformLayer & 1u) != 0u) { return 1.0; }   // section 5: a slab with a known answer
    vec3  shapePosition = p - windOffset();
    float shapeLod      = log2(max(footprint / SHAPE_TEXEL, 1.0));
    vec4  shape         = textureLod(shapeVolume, shapePosition / SHAPE_SCALE, shapeLod);
    float billows       = shape.g * 0.625 + shape.b * 0.25 + shape.a * 0.125;
    float density       = remap01(shape.r, (1.0 - billows) * clouds.billows, 1.0);

    // What the weather lets through: only the thickest parts of the shape where the cover is low.
    vec2 weather = weatherAt(p);
    density *= heightProfile(height, weather.y);
    return max(density + weather.x - 1.0, 0.0);
}

// Section 5, grown by section 9: how much cloud there is at p, 0 to 1. `withDetail` is false for the
// light march, which does not need the edges' fine detail (section 6). The slab has no edges.
float cloudDensity(vec3 p, bool withDetail, float footprint)
{
    float density = cloudShape(p, footprint);
    bool  slab    = (clouds.uniformLayer & 1u) != 0u;
    if (!withDetail || slab || density <= 0.0) { return firm(density); }

    // The edges, eaten by small Worley noise.
    float wisps = wispsAt(p, DETAIL_SCALE, footprint);
    // Chapter 62 section 2: a share of them from the same noise at a quarter of the size.
    float share = cloudFineShare(clouds.uniformLayer);
    if (share > 0.0) { wisps = mix(wisps, wispsAt(p, FINE_SCALE, footprint), share); }
    return firm(remap01(density, (1.0 - wisps) * clouds.erosion, 1.0));
}

#endif
```

</details>

### Checkpoint 6: look for a difference

Run `GenerateProjects.bat --tutorial-tests`, for the new file, and build.

This once, set the program up as at the end of page 1: **Wind** 0, **Coverage** 0.5, **Fine
wisps** 0.3, **Firmness** 3, and **Fine cube** ticked. Look straight up. It has to be the
sky of your last screenshot.

### A map from above

**Work it out:** the sky has no end. How large must a map be that holds *all* of its clouds?
You have just moved the scales: the shape of the clouds uses 8,000 m, and the weather 40,000
m.

<details>
<summary>Check your answer</summary>

40 km by 40 km. The weather begins again after 40 km, and the shape after 8 km, five times
in between. So after 40 km the same clouds stand there again, and a sampler that repeats
goes on with the map by itself.

</details>

With 1024 texels on a side, one is 39 m wide. That is finer than anything in the shape. In
`CloudTypes.h`, below `CLOUD_FACE_FINE`:

```c
#define CLOUD_SHADE_SIZE   1024  /* Chapter 62 section 6: the map of the sun's light, 1024 x 1024 */

/* Metres one repeat of the clouds covers: the weather map's 40000, five times the shape volume's 8000 (Chapter 62 section 6). */
#define CLOUD_SHADE_WIDTH  40000.0f
```

**This is `Shaders/Clouds/CloudShade.comp.glsl`.** For now it goes straight up:

```glsl
// Shaders/Clouds/CloudShade.comp.glsl - Chapter 62 section 6: how much of the sun gets through the clouds. One texel is one place
// of the layer's base; from there the way goes straight up through the whole layer.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "CloudDensity.glsl"   // bindings 1 to 3, the push constants, cloudShape, firm

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D shadeMap;

const int SHADE_STEPS = 32;

void main()
{
    const float TEXEL = CLOUD_SHADE_WIDTH / float(CLOUD_SHADE_SIZE);   // 39 m, finer than the shape volume's 62.5
    vec2  entry  = (vec2(gl_GlobalInvocationID.xy) + 0.5) * TEXEL;     // x and z, where the way goes into the layer
    float climb  = (clouds.top - clouds.bottom) / float(SHADE_STEPS);  // metres up for each step

    float cloud = 0.0;   // metres of full cloud above this place
    for (int i = 0; i < SHADE_STEPS; ++i)
    {
        float up = (float(i) + 0.5) * climb;
        cloud += firm(cloudShape(vec3(entry.x, clouds.bottom + up, entry.y), TEXEL)) * climb;
    }
    float light = exp(-cloud * clouds.extinction);   // Chapter 28 section 2's law
    imageStore(shadeMap, ivec2(gl_GlobalInvocationID.xy), vec4(vec3(light), 1.0));
}
```

### Its image and its set

In `CloudSettings.h`, below `sliceAltitude`:

```cpp
    // Chapter 62 section 7: the ground lies in the clouds' shade.
    bool  castShade       = false;
```

and the comment at `marchMs` grows, for the map will be made inside the same measurement:

```cpp
    double marchMs    = 0.0;   // this frame's faces; and the map of the shade, when it is made (Chapter 62 section 6)
```

In `CloudSettings.cpp`, below the checkbox **Clouds**:

```cpp
    changed |= ImGui::Checkbox("Shade on the ground", &settings.castShade);   // Chapter 62
```

In `Clouds.h`, below `CreateMarchPipeline`:

```cpp
    InitializationResult CreateShade();         // Chapter 62 section 6
    void RecordShade(VkCommandBuffer commandBuffer, const shared::CloudMarchParameters& march);   // Chapter 62 section 6
```

and below `m_noiseSampler`:

```cpp
    // Chapter 62 section 6: the map of the shade, written with the march's layouts.
    NoiseImage                   m_shadeMap;                         // 1024^2: one repeat of the clouds, 40 km
    VkDescriptorSet              m_shadeSet      = VK_NULL_HANDLE;   // from the march's pool: the map to write, the noise
    VkPipeline                   m_shadePipeline = VK_NULL_HANDLE;
    VkDescriptorSet              m_shadePicture  = VK_NULL_HANDLE;   // ImGui's name for the map
```

The new shader needs the same kind of set as the march: an image to write at binding 0, and
the noise at 1 to 3. (It never names the sky, so nobody has to write binding 4.) One layout
serves both, and the pool gets two sets. In `Clouds.cpp`, `CreateDescriptors`, these lines
take the place of the comment about Chapter 20's helper and of the first call below it:

```cpp
    // Chapter 20 section 4's helper, once per layout: for each of its two sets the march's pool holds 1 storage
    // image and 4 combined image samplers, the draw's 1 combined image sampler.
    std::array<VkDescriptorSet, 2> marchSets{};
    if (!createDescriptorSets(m_context, marchBindings, m_marchSetLayout, m_marchPool, marchSets))
    {
        return InitializationResult::failure("Creating the cloud march's descriptor sets failed.");
    }
    m_marchSet = marchSets[0];
    m_shadeSet = marchSets[1];
```

`CreateShade` makes the image with the noise's own function. `VkCopyDescriptorSet` takes the
noise over from the march's set, and a count of 3 runs on through the bindings 1, 2 and 3.
Above `Clouds::MarchParameters`:

```cpp
// Chapter 62 section 6: the map of the sunlight that the clouds let through, and its pass. The march's layouts serve, because
// a storage image at binding 0 may have any shape. The noise is the march's own, so its three bindings are copied.
InitializationResult Clouds::CreateShade()
{
    if (auto result = createNoiseImage(m_context, { CLOUD_SHADE_SIZE, CLOUD_SHADE_SIZE, 1 }, false, "shade map", m_shadeMap); !result)
    {
        return result;
    }

    const VkDescriptorImageInfo target{ .imageView = m_shadeMap.storageView, .imageLayout = VK_IMAGE_LAYOUT_GENERAL };
    const VkWriteDescriptorSet  write{ .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_shadeSet, .dstBinding = 0,
                                       .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &target };
    const VkCopyDescriptorSet   noise{ .sType = VK_STRUCTURE_TYPE_COPY_DESCRIPTOR_SET, .srcSet = m_marchSet, .srcBinding = 1,
                                       .dstSet = m_shadeSet, .dstBinding = 1, .descriptorCount = 3 };   // bindings 1 to 3
    vkUpdateDescriptorSets(m_context.device, 1, &write, 1, &noise);

    m_shadePipeline = createComputePipeline(m_context.device, m_pipelineCache, "Clouds/CloudShade.comp.spv", m_marchLayout);
    if (m_shadePipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the cloud shade pipeline failed.");
    }
    return InitializationResult::success();
}
```

> **Memory:** the map takes 4 MiB, whether the box is ticked or not.

Its call goes to the end of `Initialize`, below `CreateMarchPipeline`:

```cpp
    if (auto result = CreateShade(); !result)         { return result; }   // Chapter 62 section 6
```

### Its pass

**Work it out:** there is one map, and two frames are on their way. In section 7 every
surface will read it. For both barriers around the pass: who comes before, and who comes
after? Think of Forward and of Deferred.

<details>
<summary>Check your answer</summary>

Before it: the surfaces of the *last* frame may still be reading, in fragment shaders
(Forward) or in the lighting's compute shader (Deferred). The pass waits for both. Every
texel is written anew, so the old layout can be `UNDEFINED`.

After it: the surfaces of *this* frame read, in both kinds of shader. They wait for the
storage write.

</details>

Above `Clouds::Update`:

```cpp
// Chapter 62 section 6: fills the map.
void Clouds::RecordShade(VkCommandBuffer commandBuffer, const shared::CloudMarchParameters& march)
{
    // Only what shapes a cloud. No seconds: the map holds the clouds as they stood before the wind blew, and
    // whoever reads it adds the wind (section 7).
    const shared::CloudMarchParameters shade{
        .uniformLayer = march.uniformLayer,
        .bottom       = march.bottom,
        .top          = march.top,
        .coverage     = march.coverage,
        .extinction   = march.extinction,
        .billows      = march.billows,
        .cloudType    = march.cloudType,
    };

    // The last frame's surfaces may still be reading the map: they finish before it is written. Every texel is, so the old
    // ones can go.
    transitionImage(commandBuffer, m_shadeMap.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_shadePipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_marchLayout, 0, 1, &m_shadeSet, 0, nullptr);
    vkCmdPushConstants(commandBuffer, m_marchLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(shade), &shade);
    vkCmdDispatch(commandBuffer, groupCount(CLOUD_SHADE_SIZE, 8), groupCount(CLOUD_SHADE_SIZE, 8), 1);
    // This frame's surfaces read it next: in fragment shaders, and Chapter 22's lighting in a compute shader.
    transitionImage(commandBuffer, m_shadeMap.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
}
```

(`toSun.w`, the seconds, stays 0 here. So `windOffset()` is 0, too.)

To see the map, this goes above `Clouds::Initialize`:

```cpp
// Chapter 62 section 6: the map as a picture, under the clouds' timings. White is full sun; x runs to the right and z downward.
static void drawShadePicture(VkDescriptorSet picture)
{
    if (ImGui::Begin("Tone mapping"))
    {
        ImGui::TextUnformatted("Sunlight through the clouds, 40 km:");
        // At most a third of the screen, so that the times above it stay in view at every scale of the UI.
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        const float  side   = std::min(debug_panels::uiPixels(256.0f), std::min(screen.x, screen.y) / 3.0f);
        ImGui::Image(reinterpret_cast<ImTextureID>(picture), ImVec2(side, side));
    }
    ImGui::End();
}
```

with an include in the first group, and two in a group of their own below it:

```cpp
#include "PillowFort/DebugPanels/DemoPanel.h"
```

```cpp
#include <imgui.h>
#include <imgui_impl_vulkan.h>
```

In `Update`, below the line of `parameters`:

```cpp
    // Chapter 62 section 6: the shade.
    if (settings.castShade)
    {
        RecordShade(commandBuffer, parameters);
        if (m_shadePicture == VK_NULL_HANDLE)
        {
            m_shadePicture = ImGui_ImplVulkan_AddTexture(m_shadeMap.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        }
        drawShadePicture(m_shadePicture);
    }
```

In `Shutdown`, below the first `return`:

```cpp
    if (m_shadePicture != VK_NULL_HANDLE) { ImGui_ImplVulkan_RemoveTexture(m_shadePicture); }   // Chapter 62
    vkDestroyPipeline(device, m_shadePipeline, nullptr);
```

above the line that destroys `m_weather`:

```cpp
        destroyNoiseImage(m_context, m_shadeMap);
```

and two of the lines that set everything to null grow:

```cpp
    m_drawPipeline    = m_marchPipeline  = m_shadePipeline = VK_NULL_HANDLE;
```

```cpp
    m_marchSet        = m_drawSet        = m_shadeSet = m_shadePicture = VK_NULL_HANDLE;
```

### Checkpoint 7: the sky from above

Run `GenerateProjects.bat --tutorial-tests` for the new shader, and build. Set the program
up [as above](#shade-each-run), with **Wind** at 60. Take the march's time as [on page 1](62-Better-Clouds.md#read-the-time). Then open
**Sky** again, tick **Shade on the ground**, below **Clouds**, and close it. The new picture
stands below the times.

White is full sun, and dark is under a cloud. The picture shows 40 km by 40 km, x to the
right and z downward. You are in its upper left corner, close to the origin of the world.
The sky drifts, and the picture stands still, as it should. The ground has not changed, for
nobody asks the map yet.

![The window "Tone mapping", with the header Sky closed. Below it are two lines of times, and then the map: a white square, and on about a third of it the clouds as black patches with torn edges.](images/62-map.png)

Two things are wrong. Look for them:

1. Turn the node `Sun` from −35 to −90. What should change in the map, and does it?
2. What has happened to the march's time? Wait a little: does it go down again? And has the
   picture changed meanwhile?

<details>
<summary>What you find</summary>

1. Nothing changes. But the light of a low sun comes at a slant. It has a longer way through
   the clouds, and it comes down somewhere else.
2. It has grown, and it stays up. A million places with 32 steps each are 34 million
   densities. And you pay it in every frame, for a picture that is always the same. On a
   laptop with an RTX 4060 the march took 0.7 ms before, and 1.1 ms with the map. (The
   picture says 1.60 ms. In a Debug build the number jumps, and the smallest one counts.)

</details>

### Toward the sun

A texel stands for one place at the *base* of the clouds. From there the ray climbs toward
the sun, and with each metre up it also moves sideways.

Two functions about that go into `CloudMath.h`, below `cloudTile`. C++ needs a name for
`vec3` there, above `ivec3`:

```c
    using vec3  = glm::vec3;   /* for the functions only: a vec3 in a struct would not lie as std140 lays it */
```

<a id="ch62-slope-and-path"></a>

### Attempt CH62-slope-and-path: a slanted ray

Write both bodies:

```c
PF_CLOUD_FUNCTION vec2 cloudShadeSlope(vec3 toSun);
PF_CLOUD_FUNCTION float cloudShadePath(vec3 toSun);
```

`toSun` has the length 1 and points to the sun. `cloudShadeSlope` gives the metres along x
and z for one metre up. `cloudShadePath` gives the metres along the ray for one metre up. At
the horizon a ray never gets to the top of the layer. So where `toSun.y` is below 0.05, take
0.05 in its place. That is a sun 3° high.

Before you run it, work out three greys. Take a slab of even fog, 100 m thick, with an
extinction of 0.01 for each metre. What does the map show, from 0 to 255, for a sun
overhead, for one at 30°, and for the scene's own at 35°?

**Acceptance:** the test at stage 3, and your three greys at checkpoint 8, within 1.

**Transfer:** the sun stands 10° high. How thick may this slab be, so that half of the light
still gets through?

<details>
<summary>Hint 1: one metre along the ray</summary>

Go one metre along `toSun`. You are `toSun.y` metres higher, and you have moved by `toSun.x`
and `toSun.z`.

</details>

<details>
<summary>Hint 2: one metre up</summary>

How many of those metres do you need to be one metre higher? Multiply the sideways part by that.

</details>

<details>
<summary>Hint 3: the length</summary>

For each metre up the ray goes `slope.x` along x, 1 up, and `slope.y` along z. The `length`
of these three is the path, with the limit of 0.05 in it already.

</details>

<details>
<summary>Worked solution: divide by the climb</summary>

```c
/* Section 6: how far a ray toward the sun moves over the ground (x, z) for each metre that it climbs. A sun lower than 3 degrees
   counts as one at 3: at the horizon the way through the layer would have no end. */
PF_CLOUD_FUNCTION vec2 cloudShadeSlope(vec3 toSun)
{
    float climb = toSun.y > 0.05f ? toSun.y : 0.05f;
    return vec2(toSun.x, toSun.z) / climb;
}

/* And how long that ray is for each metre that it climbs: 1 / sin(elevation). */
PF_CLOUD_FUNCTION float cloudShadePath(vec3 toSun)
{
    vec2 slope = cloudShadeSlope(toSun);
    return length(vec3(slope.x, 1.0f, slope.y));
}
```

The greys: overhead the way is 100 m, and 255 · e⁻¹ = 93.8. At 30° it is twice as long: 255
· e⁻² = 34.5. At 35° it is 1.74 times as long: 44.6.

**The transfer.** e^−0.7 is a half (Chapter 28, section 2). So half is left after 0.7 / 0.01
= 70 m of fog. At 10° each metre up costs 5.8 metres of way. So the slab may be 12 m thick.

</details>

In `CloudShade.comp.glsl` the comment at the top follows:

```glsl
// of the layer's base; from there the way goes on toward the sun, up through the whole layer.
```

The slope is needed once, below `entry`:

```glsl
    vec2  slope  = cloudShadeSlope(clouds.toSun.xyz);
```

At `cloud` the comment changes, and the line in the loop that adds to it becomes two:

```glsl
    float cloud = 0.0;   // full cloud on the way to the sun, in metres of height; cloudShadePath makes metres of way out of them
```

```glsl
        vec2  xz = entry + slope * up;
        cloud += firm(cloudShape(vec3(xz.x, clouds.bottom + up, xz.y), TEXEL)) * climb;
```

And the law of fog gets the longer way:

```glsl
    float light = exp(-cloud * clouds.extinction * cloudShadePath(clouds.toSun.xyz));   // Chapter 28 section 2's law, slanted
```

In `RecordShade`, the sun becomes the first member of `shade`. Its fourth number stays 0:

```cpp
        .toSun        = glm::vec4(glm::vec3(march.toSun), 0.0f),
```

### And only once

`shade` now holds everything that the map depends on. So keep the last one, to compare. In
`Clouds.h`, below `m_shadePipeline`:

```cpp
    shared::CloudMarchParameters m_shadeMade{};                      // what the map holds: the clouds and the sun it was made for
```

In `Clouds.cpp`, below `<cmath>`, and as the first line of `CreateShade`:

```cpp
#include <cstring>
```

```cpp
    m_shadeMade = {};   // nothing in the map yet
```

**Write it:** two lines in `RecordShade`, below the struct. If this map is there already,
there is nothing to do. `memcmp` compares bytes, as Chapter 23 does for its sky.

<details>
<summary>Check your lines</summary>

```cpp
    if (std::memcmp(&shade, &m_shadeMade, sizeof(shade)) == 0) { return; }
    m_shadeMade = shade;
```

</details>

Two comments there follow:

```cpp
// Chapter 62 section 6: fills the map, if it is not the right one already.
```

```cpp
    // Only what shapes a cloud, and the sun. No seconds: the map holds the clouds as they stood before the wind blew, and
```

**Work it out:** which of these makes a new map: the wind, the camera's place, **Erosion**,
**Coverage**, the sun, **Fine wisps**? And which new map looks like the old one?

<details>
<summary>Check your answer</summary>

**Coverage**, the sun and **Fine wisps**. The others are not in `shade`. The fine wisps are,
because they ride in one word with the firmness. But the map has no edges, so it comes out
the same.

</details>

### Checkpoint 8: a slab, and three suns

Set the test to stage 3:

```cpp
#define PF_TEST_STAGE 3   // raised in sections 2, 3, 6 and 7 of Chapter 62
```

Build it and run it. Then build the program, and set it up as for checkpoint 7, with the box
ticked and six faces in a frame. The time is back where it was without the box. Now drag the
first number of the sun's rotation. The time jumps up, for each new sun needs a new map. (In
a Debug build it soon falls again, even while you drag: a card that has more to do speeds
up. In a Release build it stays up until you let go.)

Tick **Uniform layer**, and type 1500 and 1600 into **Altitude (m)** and 0.01 into
**Extinction (/m)**. The map is one even grey. Read it from a screenshot, with any color
picker, for the sun at −90, at −35 and at −30. (Here it was 94, 45 and 34.)

The way to the sun is right. But the map is only a picture in a panel.

---

## 7. Ask it wherever the sun is asked

**Work it out:** search your shaders for calls of `sunShadow(`. How many are there? Where
should the clouds' share be multiplied in?

<details>
<summary>Check your answer</summary>

Four: the meshes, the lighting pass, the grass and its ground. (Without Chapters 25 to 27
only the first two.) All of them multiply the sun by the answer. *Inside* `sunShadow` one
line serves them all, and everything that you add later.

</details>

`sunShadow` needs two things. The map goes once, in `Setup`, from the clouds into two kinds
of descriptor sets. A switch, the sun, and an **offset** go into `ShadowData` in each frame.
(The clouds drift, and the map stands still. So the place where you read it has to move, and
the offset says how far.) You type the two one after the other.

### First the map

The sets get it as number 21. (Later chapters use 13 to 20.) In `Clouds.h`, below `CubeView`:

```cpp
    // Chapter 62: the map of the sunlight that the clouds let through, the same image from Initialize to Shutdown.
    VkDescriptorImageInfo ShadeMap() const { return { m_noiseSampler, m_shadeMap.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; }
```

This says that the image is in the layout `SHADER_READ_ONLY_OPTIMAL`. **Work it out:** is
it, as long as nobody has ticked the box?

<details>
<summary>Check your answer</summary>

No, it is still `UNDEFINED`. Its first barrier stands in `RecordShade`, and nobody has called that.

</details>

So this takes the place of the last `return` in `CreateShade`:

```cpp
    // Every surface's set names the map, also while no cloud casts a shade. So it is in the layout they name from the start.
    return immediateSubmit(m_context, [&](VkCommandBuffer commandBuffer) {
        transitionImage(commandBuffer, m_shadeMap.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    });
```

In `Sky.h`, below `CloudCubeView`:

```cpp
    // Chapter 62: the map of the clouds' shade, for SceneRenderer::SetCloudShadeMap in Setup.
    VkDescriptorImageInfo CloudShadeMap() const { return m_clouds.ShadeMap(); }
```

Then the lighting pass. In `DeferredShading.h`, below `IsReady`:

```cpp
    void SetCloudShadeMap(const VkDescriptorImageInfo& map);   // Chapter 62: binding 21 of both frames' lighting sets
```

In `DeferredShading.cpp`, below the line of binding 9, and above `Resize`:

```cpp
        { .binding = 21, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1, .stageFlags = compute },   // Chapter 62
```

```cpp
// Chapter 62 section 7: the map of the clouds' shade, at set 0's number for it. In Setup: no frame may be using the sets.
void DeferredShading::SetCloudShadeMap(const VkDescriptorImageInfo& map)
{
    for (const VkDescriptorSet set : m_sets)
    {
        const VkWriteDescriptorSet write{ .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = set, .dstBinding = 21, .descriptorCount = 1,
                                          .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &map };
        vkUpdateDescriptorSets(m_context.device, 1, &write, 0, nullptr);
    }
}
```

In `SceneRenderer.h`, below `SetImageBasedLighting`, and below `m_shadows`:

```cpp
    // Chapter 62. In Setup, after this and the demo's Sky are initialized: the map of the clouds' shade, for everything that asks
    // sunShadow. Until then a white texel stands in for it, so a demo without clouds needs no line.
    void SetCloudShadeMap(const VkDescriptorImageInfo& map);
```

```cpp
    VkDescriptorImageInfo m_cloudShadeMap{};   // Chapter 62: borrowed from Sky, or the white texture
```

In `SceneRenderer.cpp`, `CreateFrameResources`, below binding 12 and at the end of the pool's sizes:

```cpp
        { .binding = 21, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1,   // Chapter 62: the clouds' shade
          .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT },
```

```cpp
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, FRAMES_IN_FLIGHT },       // Chapter 62: binding 21
```

In `Initialize`, below `CreateMaterialResources`. A set needs something at this number, even
in a demo without clouds:

```cpp
    SetCloudShadeMap({ m_materialSamplers[0], m_whiteTexture.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL });   // Chapter 62: no cloud anywhere
```

In `EnableDeferred`, above its last `return`:

```cpp
    m_deferred.SetCloudShadeMap(m_cloudShadeMap);   // Chapter 62
```

and above the comment of `SetImageBasedLighting`:

```cpp
// Chapter 62 section 7: set 0's binding 21, and the same number in the lighting pass's own set.
void SceneRenderer::SetCloudShadeMap(const VkDescriptorImageInfo& map)
{
    m_cloudShadeMap = map;
    if (DeferredAvailable()) { m_deferred.SetCloudShadeMap(map); }
    for (const VkDescriptorSet set : m_frameSets)
    {
        const VkWriteDescriptorSet write{ .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = set, .dstBinding = 21, .descriptorCount = 1,
                                          .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &map };
        vkUpdateDescriptorSets(m_context.device, 1, &write, 0, nullptr);
    }
}
```

In `UsdViewerDemo.cpp`, `Setup`, below `SetImageBasedLighting`:

```cpp
    m_sceneRenderer.SetCloudShadeMap(m_sky.CloudShadeMap());   // Chapter 62
```

**Build, and run it.** Tick the box, and choose **Forward** and then **Deferred** in the
window "Rendering". Nothing is new, for no shader reads number 21 yet. And the log is
silent. That is a first check: if number 21 is missing in one of the two layouts, the log
says so now. Two things it cannot tell you yet. A pool that is too small is not always
reported (Chapter 20, section 4), so look at its new line once more. And a set that nobody
has written is reported only when a shader reads it, at checkpoint 9.

### Then into the light

`ShadowData` has room left for the two numbers of the offset. In `SharedShaderTypes.h`,
inside the struct `ShadowData`, these lines take the places of `sunDirection` and of
`padding1`. (`FrameData`, further up, has the same two names. It stays as it is.)

```c
    vec4  sunDirection;                 /* 288  xyz the direction sunlight travels (unit); w: x of cloudShadeOffset (Chapter 62) */
```

```c
    float cloudOffsetZ;                 /* 332  z of cloudShadeOffset; its x is sunDirection.w (Chapter 62) */
```

The switch goes below `SHADOW_FLAG_SHOW_CASCADES`, and a check below the last
`static_assert` of `ShadowData`:

```c
#define SHADOW_FLAG_CLOUDS        4u    /* Chapter 62: the clouds shade the ground, cloudShade() */
```

```c
    static_assert(offsetof(ShadowData, cloudOffsetZ) == 332, "ShadowData alignment drifted.");
```

In `CloudMath.h`, below `cloudShadePath`, comes the place to read. The way to the sun moves
sideways by the slope for each metre that it climbs. A point at the height `point.y` has
fewer metres to climb, so their share is taken off. What is the same for all points of a
frame comes in `offset`, and that is 0 for now:

```c
/* Section 7: the map is one repeat of the clouds, CLOUD_SHADE_WIDTH metres wide, and a place in it is where the way to the sun
   goes into the layer. 0 to 1 is one repeat. `offset` is the part of it that is the same for every point of a frame. */
PF_CLOUD_FUNCTION vec2 cloudShadePlace(vec3 point, vec3 toSun, vec2 offset)
{
    return (vec2(point.x, point.z) - cloudShadeSlope(toSun) * point.y) / CLOUD_SHADE_WIDTH + offset;
}
```

In `Shadows.glsl` the comment at the top counts one binding more:

```glsl
// draws into the scene. Included, never compiled on its own. Declares set 0 bindings 3, 4 and 21 (Chapter 62).
```

Below the include of `SharedShaderTypes.h`:

```glsl
#include "CloudMath.h"   // Chapter 62: cloudShadePlace
```

Below the line of `shadowMap`:

```glsl
layout(set = 0, binding = 21) uniform sampler2D cloudShadeMap;   // Chapter 62 section 6: what the clouds let through

// Chapter 62 section 7: how much of the sun the clouds let through to this point, which has to lie below them: inside or
// above the layer it would still get the shade of the whole layer. 1 as long as the clouds cast no shade.
float cloudShade(vec3 worldPosition)
{
    if ((shadowData.flags & SHADOW_FLAG_CLOUDS) == 0u) { return 1.0; }
    vec2 offset = vec2(shadowData.sunDirection.w, shadowData.cloudOffsetZ);
    return textureLod(cloudShadeMap, cloudShadePlace(worldPosition, -shadowData.sunDirection.xyz, offset), 0.0).r;
}
```

At the end of `sunShadow`, its last `return` becomes:

```glsl
    return lit * cloudShade(worldPosition);   // Chapter 62
```

### What the clouds say

In `CloudSettings.h`, an include above the namespace, and a small struct below `CloudTimings`:

```cpp
#include <glm/glm.hpp>
```

```cpp
// Chapter 62: what ShadowData has to know about the clouds this frame, so that sunShadow can ask for their shade.
struct CloudShade
{
    bool      on = false;
    glm::vec3 sunDirection{ 0.0f, -1.0f, 0.0f };   // the way sunlight travels, unit
    glm::vec2 offset{ 0.0f };                       // shared::cloudShadeOffset (section 7)
};
```

In `Clouds.h`, below `ShadeMap`, and below `m_shadeMade`:

```cpp
    // And what the last Update found out about it. Off as long as the clouds are, or cast no shade.
    CloudShade Shade() const { return m_shadeNow; }
```

```cpp
    CloudShade                   m_shadeNow;
```

In `Clouds.cpp` this line goes into two places: in `Initialize` below `m_fineCube = false;`,
and at the end of `Suspend`:

```cpp
    m_shadeNow = {};
```

In `Update` these two take the place of the comment above `if (settings.castShade)`:

```cpp
    // Chapter 62 sections 6 and 7: the shade, from the same sun as this frame's clouds.
    m_shadeNow = { .on = settings.castShade, .sunDirection = inputs.sunDirection };   // for now: no offset
```

In `Sky.h`, below `CloudShadeMap`:

```cpp
    // And what the last Update says about it, for SceneRenderer::WriteCloudShade in Record.
    CloudShade CloudShadeNow() const { return m_clouds.Shade(); }
```

### Into the buffer

`ShadowMaps` owns `ShadowData`. In `ShadowMaps.h`, an include in the group at the top, a
function below `Record`, and one at the top of the private functions:

```cpp
#include "PillowFort/VulkanGraphics/CloudSettings.h"   // Chapter 62: CloudShade
```

```cpp
    // Chapter 62 section 7. In Record, after this class's Record and after the clouds' Update: the clouds' part of this frame's
    // ShadowData. Works without Record, too, for a demo that has no shadow maps.
    [[nodiscard]] InitializationResult WriteCloudShade(uint32_t frameIndex, const CloudShade& shade);
```

```cpp
    InitializationResult Upload(uint32_t frameIndex);           // m_data into this frame's buffer
```

In `ShadowMaps.cpp`, in `Record`, the `memcpy` of `m_data` and the `if` with the flush below
it become one line:

```cpp
    if (auto result = Upload(frameIndex); !result) { return result; }
```

They stand in a function of their own, above `Record`, for two functions fill the buffer now:

```cpp
InitializationResult ShadowMaps::Upload(uint32_t frameIndex)
{
    std::memcpy(m_dataBuffers[frameIndex].mapped, &m_data, sizeof(m_data));
    if (vmaFlushAllocation(m_context.allocator, m_dataBuffers[frameIndex].allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        return InitializationResult::failure("Flushing the shadow frame data failed.");
    }
    return InitializationResult::success();
}
```

Below it goes the second one, the clouds' part:

```cpp
// Chapter 62 section 7.
InitializationResult ShadowMaps::WriteCloudShade(uint32_t frameIndex, const CloudShade& shade)
{
    if (frameIndex >= FRAMES_IN_FLIGHT || m_dataBuffers[frameIndex].mapped == nullptr)
    {
        return InitializationResult::failure("Writing the clouds' shade requires a mapped shadow data buffer.");
    }
    m_data.flags = (m_data.flags & ~SHADOW_FLAG_CLOUDS) | (shade.on ? SHADOW_FLAG_CLOUDS : 0u);
    if (shade.on)
    {
        m_data.sunDirection = glm::vec4(shade.sunDirection, shade.offset.x);   // Record writes it only while the shadows are on
        m_data.cloudOffsetZ = shade.offset.y;
    }
    return Upload(frameIndex);
}
```

`SceneRenderer` hands it on. In its header and its `.cpp`, below `SetCloudShadeMap`:

```cpp
    // In Record, after both RecordShadows and the sky's Update (their order does not matter): whether the clouds cast a shade, and where.
    [[nodiscard]] InitializationResult WriteCloudShade(uint32_t frameIndex, const CloudShade& shade);
```

```cpp
InitializationResult SceneRenderer::WriteCloudShade(uint32_t frameIndex, const CloudShade& shade)
{
    return m_shadows.WriteCloudShade(frameIndex, shade);
}
```

And in the viewer's `Record`, below the call of `RecordShadows`:

```cpp
    if (auto result = m_sceneRenderer.WriteCloudShade(frame.frameIndex, m_sky.CloudShadeNow()); !result) { return result; }   // Chapter 62
```

<details>
<summary>The other demos with a sky</summary>

**Meshes**, **Scene graph** and the **Grass** demo need the viewer's two lines, too, or they
stay as they are. The first goes below `SetImageBasedLighting`, and the second below
`m_sky.Update`. (**Horizon** will, too, once it has shadows in Chapter 37.) In **Cubes** and
**Particles** nothing gets dark: their shaders never call `sunShadow`. And in **Meshes** and
**Scene graph** you see it only from checkpoint 10 on. Section 7 finds out why.

</details>

### Checkpoint 9: the sun, and the ground

Build. Set the program up, with **Wind** at 0, and tick **Shade on the ground**. Most of the
ground goes dark. The sky still lights it, so it is not black.

**First,** turn to the right, by about 130°, until the pillars are behind you. Look up until
the bright place in the sky and the ground are both in the picture. A cloud stands before
the sun. (Near the sun everything is plain white. The sun is free only when its glow has
blue sky around it.)

<a id="wait-for-the-wind"></a>

Now wait until the program has run for a minute and a half. The wind is multiplied by the
seconds since the start, so from then on a small step of the slider moves the clouds far.
Drag **Wind** slowly up to 60, and stop at two places: where the sun is free, and where a
cloud covers it again. (After 100 seconds these are about 20 and about 43.) **What does the
ground do?**

**Then** set **Coverage** to 0.5, and turn back to the pillars. The ground is dark, at any
wind. But look at the last pillars, close to the horizon: they stand in the sun. What ends
there? Open the window "Shadows", a title bar at first, and drag **Distance (m)** down to
10. **What do you see on the ground?**

<details>
<summary>What you see</summary>

The ground does not answer at all. It stays dark, also under a sun in clear sky.

And with **Distance** at 10 the dark ends ten metres in front of you, at a straight line.
Behind it the ground is in full sun, and the pillars have lost their own shadows.

![The test scene under a cloudy sky. The ground in front is dark blue, and that ends at a straight line from one side of the picture to the other. Behind the line the ground, the pillars and the ball are in full sun.](images/62-line.png)

</details>

### The first fault: whose shade is it?

With an offset of 0, a point at the height 0 reads the map at its own x and z.

**Work it out:** the sun is 35° high, and the clouds begin at 1,500 m. How far away from
you, over the ground, is the cloud that stands before the sun?

<details>
<summary>Check your answer</summary>

1,500 m / tan 35° = 2.1 km. You read the cloud right above you, and not that one. And the
wind is missing, too, so it is not even the cloud that is above you *now*.

</details>

<a id="ch62-offset"></a>

### Attempt CH62-offset: where to look

A texel of the map stands for a place at the base of the clouds, before any wind. Write the
part of the way there that is the same for all points of a frame. It goes into
`CloudMath.h`, above `cloudShadePlace` and its comment:

```c
PF_CLOUD_FUNCTION vec2 cloudShadeOffset(vec3 toSun, float bottom, vec2 blown)
```

`bottom` is the height of the base, and `blown` says how many metres along x and z the wind
has moved the clouds. What comes back is counted in maps, as in `cloudShadePlace`. Leave
whole maps out, so that it stays from 0 to 1. The sampler repeats the map, so they change
nothing, and a small number leaves more digits for the place itself.

In `Clouds::Update` these lines take the place of the line that says "for now", and of the
comment right above it:

```cpp
    // Chapter 62 sections 6 and 7: the shade, from the same sun and the same wind as this frame's clouds.
    m_shadeNow = { .on           = settings.castShade,
                   .sunDirection = inputs.sunDirection,
                   .offset       = shared::cloudShadeOffset(glm::vec3(parameters.toSun), parameters.bottom, parameters.wind * parameters.toSun.w) };
```

**Acceptance:** the test at stage 4. Then the first part of checkpoint 9 again: the ground
is bright when the sun stands in clear sky, and dark when a cloud covers it.

```cpp
#define PF_TEST_STAGE 4   // raised in sections 2, 3, 6 and 7 of Chapter 62
```

**Transfer:** you climb a hill that is 1,000 m high. How far away is the cloud before the
sun now? Which line takes care of that?

<details>
<summary>Hint 1: up to the base</summary>

From a point at the height *y* the ray has to climb `bottom` − *y* metres. For each of them
it moves by the slope. `cloudShadePlace` has the part with *y* already.

</details>

<details>
<summary>Hint 2: against the wind</summary>

The cloud above a place has come there with the wind. In the map it still stands where it
was. So do you add `blown`, or subtract it?

</details>

<details>
<summary>Hint 3: whole maps</summary>

Divide by `CLOUD_SHADE_WIDTH`. Then `x - floor(x)` leaves the whole maps out, for negative
numbers, too.

</details>

<details>
<summary>Worked solution: to the base, and back by the wind</summary>

With it the comment above `cloudShadePlace` changes. All this takes its place:

```c
/* Section 7: the map is one repeat of the clouds, CLOUD_SHADE_WIDTH metres wide. A place in it is where the way to the sun goes
   into the layer, less the metres the wind has blown. The part of that which is the same for every point of a frame: */
PF_CLOUD_FUNCTION vec2 cloudShadeOffset(vec3 toSun, float bottom, vec2 blown)
{
    vec2 repeats = (cloudShadeSlope(toSun) * bottom - blown) / CLOUD_SHADE_WIDTH;
    return repeats - floor(repeats);   /* whole repeats change nothing, and a small number keeps its last digits */
}

/* And the place itself, 0 to 1 for one repeat. */
```

**The transfer.** 500 m are left to climb, so it is 714 m away. The part with `point.y` in
`cloudShadePlace` does that. It is different for each point, so it cannot be in the offset.

</details>

### The second fault: a bright world behind a line

Do the second part of checkpoint 9 again, with **Wind** at 0. The line is still there. Now
read `sunShadow` from its first line on.

<a id="ch62-both-ways-out"></a>

### Attempt CH62-both-ways-out: where the factor stands

Change `sunShadow`, so that a cloud's shade does not end at the line. Ask the map once for
each point.

**Acceptance:** with **Distance** at 10 there is no line. With **Enabled** unticked in
"Shadows", the pillars cast nothing, and the clouds' shade stays. **Forward** and
**Deferred** show the same.

**Transfer:** every point that is nearer than **Distance** goes through `sampleCascade`. Why
is the factor not in there?

<details>
<summary>Hint 1: count the ways out</summary>

How many times does `return` stand in `sunShadow`? With **Distance** at 10, which one does a
point take that is 50 m away?

</details>

<details>
<summary>Hint 2: what the first one says</summary>

It says: "So far away I do not look for shadows, so this point has all of the sun." For
pillars that is good enough. But a cloud's shade does not end anywhere.

</details>

<details>
<summary>Hint 3: once</summary>

Ask at the very top, keep the answer in a variable, and use it at both ends.

</details>

<details>
<summary>Worked solution: one question, two answers</summary>

As the first line of the function:

```glsl
    float cloud = cloudShade(worldPosition);   // Chapter 62: asked first. It goes on beyond the shadows' distance, and also when they are off.
```

The early way out returns it:

```glsl
        return cloud;
```

and the last line uses it, too:

```glsl
    return lit * cloud;
```

**The transfer.** The last cascade fades to 1 at its far end, so the clouds' shade would
fade out with it. And where two cascades overlap, the map would be asked twice.

</details>

In `SharedShaderTypes.h` a comment follows:

```c
#define SHADOW_FLAG_ENABLED       1u    /* off: nothing reads the shadow map, and sunShadow() returns the clouds' shade alone */
```

### Checkpoint 10: a cloud passes

Build, and set the program up with **Wind** at 0. Tick **Shade on the ground**. Look at the
sun and the ground together, [wait again](#wait-for-the-wind), and drag **Wind**. When the sun comes free,
the ground gets bright, and behind you the pillars have their shadows. When a cloud covers
it, the ground gets dark, and those shadows are gone.

**Predict:** the ground is 400 m wide. How long does the edge of a cloud's shade need to
cross it, at 60 m/s? From down here you cannot see that, for all of the ground gets dark at
once. So go up. In the window "Camera" set **Speed** to 50, click once on the scene, and
hold **E** for four seconds. Then look steeply down at the ground. Set **Wind** to 60, and
then drag it slowly down until an edge lies across the ground. Let go, and watch it walk.

<details>
<summary>Check your answer</summary>

At 60 m/s about seven seconds, and at 40 about ten, for the shade moves as fast as the
cloud. And its edge is no line. The rim of a cloud lets a part of the light through, so the
edge of its shade is 150 to 200 m wide.

![The square ground from 200 m up, four times, two seconds apart. A soft edge walks over it from the lower left to the upper right. Before it the ground is dark blue, and behind it bright.](images/62-edge-from-above.png)

</details>

### The torn clouds again

Click on the scene, go down again with **Q**, and set the wind to 0. A cloud stands before
the sun, and the ground is dark. Now set **Erosion** back to 0.5, its value at the start.
The clouds get smaller, and the sun comes free. But the ground stays dark.

**Work it out:** why? And would it help if the map read the noise, too?

<details>
<summary>Check your answer</summary>

The map asks `cloudShape`, so it holds the clouds before anything is taken off them. And the
erosion takes more than a rim: in some places every density below 0.2 is gone, in others
every density below 0.3. Of a thin cloud that is all of it. So the map shades more than
three times as much land as it should. (Worked out on the processor.)

The noise would not help. It moves 1.5 times as fast as the clouds. And 40 km is no whole
number of its 700 m, so the map would show a cut where it repeats.

</details>

**Work it out:** the map cannot know `wisps` at each place. But it may have *one* number for
the whole sky. Which one?

<details>
<summary>Check your answer</summary>

The average. Measured over the whole volume it is 0.476, for the finer wisps, too. With
**Erosion** at 0.5, every density below (1 − 0.476) × 0.5 = 0.26 is gone then.

</details>

In `CloudShade.comp.glsl`, below `SHADE_STEPS`:

```glsl
// Section 7: the noise at the edges is not in the map. It drifts faster than the clouds, so the map could not slide with them. But
// what it takes away on average has to be: without that, the shade is several times as large as the clouds.
const float MEAN_WISPS = 0.476;   // measured: the average of wispsAt over the whole detail volume
```

**Write it:** take it off in the loop, as the last line of `cloudDensity` does with the
wisps. And which member does `shade` need now, in `RecordShade`?

<details>
<summary>Check your lines</summary>

In place of the line that adds to `cloud`:

```glsl
        float shape = cloudShape(vec3(xz.x, clouds.bottom + up, xz.y), TEXEL);
        cloud += firm(remap01(shape, (1.0 - MEAN_WISPS) * clouds.erosion, 1.0)) * climb;
```

Below `.billows`, so that a new **Erosion** makes a new map:

```cpp
        .erosion      = march.erosion,
```

</details>

Build, and turn **Erosion** from 0 to 0.5 again. Now the ground gets bright with the sun.

If you leave a detail out, put its average in its place, and not nothing. The small images
of a texture do the same (Chapter 15).

### A low sun

Set **Coverage** to 0.5, and turn the sun to −3. It stands 3° high, and no cloud covers it.
**Look first,** back at the pillars, whose fronts face this sun: how much of its light gets
there? And what does the map show? (Untick the box to compare.)

**Work it out:** how far is it to the clouds, on the way to this sun? And what does the
march do with clouds so far away?

<details>
<summary>Check your answer</summary>

1,500 m / sin 3° = 28.7 km. From 12 km on the march lets clouds fade into the sky, and past
30 km it draws none. So you see 2 % of a cloud before this sun. The map takes all of it. So
nearly all of the map is black, and the pillars get no sun. (The white streaks are ways that
slip through between the clouds.)

</details>

So march and map need the same fade. Cut the comment and the two lines of `MARCH_REACH` and
`FADE_START` out of `CloudMarch.comp.glsl`. Put them into `CloudDensity.glsl`, below
`FINE_SCALE`, with a function below them:

```glsl
// Section 12: how far a march reaches, in metres, and where the fade into the sky starts, as a fraction
// of that. Clouds further away than MARCH_REACH are not drawn at all; the fade hides the edge.
const float MARCH_REACH = 30000.0;
const float FADE_START  = 0.4;

// Section 12: how much of a cloud is drawn, 1 near by and 0 at MARCH_REACH. `start`: how many metres away the layer begins there.
float cloudFade(float start)
{
    return 1.0 - smoothstep(FADE_START * MARCH_REACH, MARCH_REACH, start);
}
```

In `marchClouds` the line with `smoothstep` becomes:

```glsl
    float fade = cloudFade(start);
```

And in `CloudShade.comp.glsl`, above `imageStore`:

```glsl
    // Section 7: a cloud so far away that the sky does not draw it covers no sun, so it gives no shade. Toward a low sun all are far.
    float start = clouds.bottom / max(clouds.toSun.y, 0.001);   // metres from the ground to the layer, on the way to the sun
    light = mix(1.0, light, cloudFade(start));
```

This is how much light comes through the thickest cloud, before and now:

| Sun | Way to the clouds | `cloudFade` | Before | Now |
| --- | --- | --- | --- | --- |
| 30° | 3.0 km | 1 | 0.00 | 0.00 |
| 5° | 17.2 km | 0.80 | 0.00 | 0.20 |
| 4° | 21.5 km | 0.46 | 0.00 | 0.54 |
| 3° | 28.7 km | 0.02 | 0.00 | 0.98 |

### Checkpoint 11: torn clouds, and a low sun

Build, and leave **Coverage** and **Erosion** at 0.5 this time. Set **Wind** to 0,
**Firmness** to 3 and **Fine wisps** to 0.3, and tick **Fine cube** and **Shade on the
ground**. With the sun at −3 the fronts of the pillars are bright. Turn it back to −35, look
at the sun and the ground together, [wait](#wait-for-the-wind), and drag **Wind**. Torn clouds pass now, and
the ground gets dark and bright with them. It is the picture from the top of this page.

Four things stay as they are. **The shade has no torn edge,** only the average of one. **The
sky's own light knows no clouds:** under a closed ceiling the shade is as blue as on a clear
day. **Land as high as the clouds** gets the shade of those below it, too. And **you cannot
fly through these clouds.** They are still a picture around the eye.

---

## 8. How much of the land is dark?

Nothing to type. You want patches of shade on a sunny land. Which **Coverage** makes them?
At 0.35, with the sun overhead, 7 % of the land gets less than half of the sun. **Predict:**
how much is it with the sun at 35°? And at **Coverage** 0.5, with each of the two suns?

<details>
<summary>Check your answer</summary>

| Coverage | Sun overhead | Sun at 35° |
| --- | --- | --- |
| 0.35 | 7 % | 10 % |
| 0.5 | 39 % | 48 % |

(Worked out on the processor, for 5,000 places, with **Firmness** 3 and **Fine wisps** 0.3.)
So 0.35 gives a sunny land with a few patches, and 0.5 a land that is half dark. That fits
what you see from below: 0.5 is "Scattered" in Chapter 28, and half of that sky is blue.

**Coverage** is no share of the sky. It says where a noise is cut off, and most of it lies
in the middle of its range. So a small step changes a lot. And a slanted ray goes 3.6 km
sideways on its way up through the layer. So it also meets clouds that do not stand above
the place, and more land lies in the shade.

</details>

Compare it with the map. Patches that drift need a wide land, and this test scene is no
wider than ten texels of the map. The island of the **Horizon** demo, which you build from
Chapter 35 on, is wide enough:

![The island from 1,000 m up. Clouds hang over it from side to side, and their shade lies on the land in large soft patches, across forest, grass, sand and sea.](images/62-island.png)

---

## 9. When you reach the sea, and if you have the fog

Skip what you do not have yet. Chapters 30, 31 and 60 send you back here.

### Chapter 30, section 10: the water mirrors the clouds

The water keeps the clouds' cube in a set of its own. A tick at **Fine cube** destroys it,
and the water would still name it. So the clouds count their cubes, as in the transfer of
[CH62-change-cube](62-Better-Clouds.md#ch62-change-cube). In `Clouds.h`, below `CubeView`, and below `m_fineCube`:

```cpp
    // Chapter 62 section 3: counts the cubes made. Whoever keeps CubeView in a set of its own writes that set again when it changes.
    uint32_t CubeNumber() const { return m_cubeNumber; }
```

```cpp
    uint32_t      m_cubeNumber     = 0;                // never set back, so that no two cubes have the same
```

In `Clouds::UseCube`, below `m_freshFaces`, and in `Sky.h`, below `CloudCubeView`:

```cpp
    ++m_cubeNumber;
```

```cpp
    uint32_t    CloudCubeNumber() const { return m_clouds.CubeNumber(); }   // Chapter 62 section 3: another number, another view
```

In `SeaDemo.h`, below `m_cloudsOn`, and in `SeaDemo::CreateSurface`, below the line with
`CloudCubeView`:

```cpp
    uint32_t m_cloudCubeNumber = 0;   // Chapter 62 section 9: which of the clouds' cubes m_surfaceSet names
```

```cpp
    m_cloudCubeNumber = m_sky.CloudCubeNumber();   // Chapter 62 section 9
```

In `RecordSurface`, above the line that binds `m_surfaceSet`:

```cpp
    // Chapter 62 section 9: the clouds have a new cube, finer or coarser. They waited for the device before they made it, and no
    // frame has drawn the water since, so nobody is using the set.
    if (m_sky.CloudCubeNumber() != m_cloudCubeNumber)
    {
        const VkDescriptorImageInfo clouds{ m_sky.CubeSampler(), m_sky.CloudCubeView(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        const VkWriteDescriptorSet write{ .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_surfaceSet, .dstBinding = 10, .descriptorCount = 1,
                                          .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &clouds };
        vkUpdateDescriptorSets(m_context.vulkan.device, 1, &write, 0, nullptr);
        m_cloudCubeNumber = m_sky.CloudCubeNumber();
    }
```

### Chapter 31, section 2: the water asks `sunShadow`

`SeaDemo` needs the viewer's two lines: `SetCloudShadeMap` in `Setup`, where the sky and the
scene renderer are both initialized, and `WriteCloudShade` below `RecordShadows`.

Since Chapter 30 the water dims the glint under a cloud by itself. With the shade on, that
would be twice. In `SeaSurface.frag.glsl` these lines take the place of the `if` above
`lobe *= 1.0 - texture(cloudCube, toSun).a;`:

```glsl
    // Chapter 62 section 9: once the clouds shade the sea, sunShadow has dimmed the sun already. Once is enough.
    bool sunBehindClouds = (sea.flags & SEA_FLAG_CLOUDS) != 0u && (shadowData.flags & SHADOW_FLAG_CLOUDS) == 0u;
    if (sunBehindClouds)
```

### Chapter 60: the fog

The fog asks the shadow map itself, in `fogSunlit`. It has the same two ways out. In
`Fog.glsl`, two lines take the place of its first one, and one the place of its last:

```glsl
    float cloud = cloudShade(point);   // Chapter 62: under a cloud a beam goes out
    if ((shadowData.flags & SHADOW_FLAG_ENABLED) == 0u || viewDepth >= shadowData.maxDistance) { return cloud; }
```

```glsl
    return cloud * textureGrad(shadowMap, vec4(lightClip.xy * 0.5 + 0.5, float(cascade), lightClip.z), vec2(0.0), vec2(0.0));
```

Chapter 60's second page gives the fog's cells a set of their own. In `FogCells.h`, below
`Record`, and in `FogCells.cpp`, as the last binding and above `Record`:

```cpp
    // Chapter 62: the map of the clouds' shade, at 21. With the device idle.
    void SetCloudShadeMap(const VkDescriptorImageInfo& map) const;
```

```cpp
        { .binding = 21, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1, .stageFlags = compute },   // Chapter 62
```

```cpp
// Chapter 62 section 7: the map of the clouds' shade, at set 0's number for it. With the device idle.
void FogCells::SetCloudShadeMap(const VkDescriptorImageInfo& map) const
{
    for (const VkDescriptorSet set : m_sets)
    {
        const VkWriteDescriptorSet write{ .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = set, .dstBinding = 21, .descriptorCount = 1,
                                          .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &map };
        vkUpdateDescriptorSets(m_context.device, 1, &write, 0, nullptr);
    }
}
```

In `SceneRenderer.cpp`, one line in `SetCloudShadeMap`, below the one for the lighting pass,
and one in `CreateFogCells`, above `m_fog.SetCells`:

```cpp
    if (m_fogCells.IsReady()) { m_fogCells.SetCloudShadeMap(map); }
```

```cpp
    m_fogCells.SetCloudShadeMap(m_cloudShadeMap);   // Chapter 62
```

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| The map is black everywhere | **Uniform layer** is still ticked, or **Coverage** is near 1. Or the sun is low, and `cloudFade` is missing (section 7) |
| The march's time stays up | Something in `shade` changes in every frame, such as the seconds (section 6) |
| The validation layer speaks of binding 21 | It is missing in one of the two layouts, or nobody has called `SetCloudShadeMap` (section 7) |
| The log says `vkAllocateDescriptorSets failed for set 0.` | The pool in `CreateFrameResources` does not have its new line (section 7). On some cards it goes well without it |
| The ground does not get dark at all, and the log is silent | The viewer's `Setup` does not call `SetCloudShadeMap`, so the white texel is still there. Or its `Record` does not call `WriteCloudShade` (section 7) |
| The ground is dark, and the sun is free | The average is not taken off, or `.erosion` is not in `shade` (section 7) |

## Exit check

- [ ] With **Shade on the ground** unticked, every demo looks as it did before.
- [ ] Set up as at checkpoint 11, the ground goes dark and bright with the sun. **Forward**
      and **Deferred** agree.
- [ ] The supplied test says `PASS: better clouds, stage 4`.
- [ ] Tick and untick **Clouds**, change the window's size, and choose another demo and come
      back. The log is silent.
- [ ] No line that you typed says "for now" any more.
- [ ] **Is the map's second barrier needed?** In `RecordShade`, take
      `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` out of the last line. Who will complain,
      Forward or Deferred, and when? Try both, and drag the sun. Then put it back.

<details>
<summary>What it says</summary>

Forward stays silent: fragment shaders are still named. Deferred reads the map in a compute
shader, so it complains, but only in frames that make a map: while you drag.

The validation layer reports `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDispatch`, for binding
21. Its last sentence even names the repair: the barrier "must allow these accesses at
VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT".

</details>

## Sources

- Epic Games, [Volumetric Cloud Component](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-cloud-component-in-unreal-engine): another engine's clouds, which throw their
  shade through such a map, too.
- Khronos, [VkCopyDescriptorSet](https://docs.vulkan.org/refpages/latest/refpages/source/VkCopyDescriptorSet.html): copying from set to set, and how a count runs on
  through the bindings.

Back to Chapter 28, where you left it: [Where to go next](CloudsTheLightAndTheCost.md#where-to-go-next).
