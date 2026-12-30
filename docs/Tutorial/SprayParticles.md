# 31 — Spray, page 2: spray

**Chapter 31's pages:** [1. Part 1 — A rock in the sea](31-Spray.md) · **2. Part 2 — Spray** · [3.
Part 3 — Foam that stays](SprayTheFoamThatStays.md).

The rock stands in the sea, and the waves run through it as if it were not there. On this
page they break on it. For that you have to know where the water is at the rock (sections 3
and 4), and how fast it comes (section 5). Then a speed has to turn into drops (section 6).

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 5, end of section 3 | A lookup that asks the map backwards | Red water where the easy way is wrong, and then none |
| 6, in section 4 | A compute pass that asks the sea at 96 points | A complaint, and then silence |
| 7, end of section 4 | Its answers, back on the CPU | The water around the rock, as a curve |
| 8, end of section 5 | A speed out of two frames | Peaks when a wave hits |
| 9, in section 6 | Chapter 21's particles, a second time | A number |
| 10, in section 6 | Their picture | One drop that flies |
| 11, in section 6 | A place in the list for everybody who asks | A fence of drops |
| [12, end of section 6](#spray-breaking-checkpoint) | Three repairs | Spray |

What you need is in the [header of page 1](31-Spray.md).

<a id="spray-breaking"></a>

# Part 2 — Spray (sections 3–6)

## 3. Where the water is

How high is the water at one side of the rock, right now? The answer is in the displacement
maps. But they were made for another question.

> **Jump:** the vertex shader of the water holds a point of the flat sea and asks the map:
> *where does it go?* The rock stands at a place and asks: *which water is here, and how
> high is it?* That is the same map, read backwards. Keep two places apart: where a bit of
> water *started*, on the flat sea, and where it *is*.

**Work it out:** take a single wave, 60 m long, that rises 1 m above the middle, at
choppiness 1. (Its *k* is 2π / 60 = 0.105.) For the point that starts at *g*, the map holds:
−sin(k · g) to the side, and cos(k · g) up. You stand at 10 m, and you read the map at 10.
Which height do you get? And where is *that* water?

<details>
<summary>Check your answers</summary>

cos(1.047) = 0.50 m. But this water has moved by −0.87 m. It is at 9.13 m, and not where you
stand. The water above you is some other water, which started further to the right. The map
at 10 does not say anything about it.

</details>

### Let the water say how wrong that is

How bad is it on your sea? The water's own vertex shader can tell. It moves each point
itself, so it knows where the water is, and how high. Let it ask the map at that place, as
the rock would do, and compare. Where the two do not agree, it paints the water red.

In `SeaSurface.vert.glsl`, above `main`:

```glsl
layout(location = 2) out float mistake;   // for now

vec3 seaDisplacement(vec2 grid, vec4 patchSizes, vec4 weights)
{
    vec3 sum = vec3(0.0);
    sum += weights.x * textureLod(displacementMap0, grid / patchSizes.x + 0.5 / vec2(textureSize(displacementMap0, 0)), 0.0).xyz;
    sum += weights.y * textureLod(displacementMap1, grid / patchSizes.y + 0.5 / vec2(textureSize(displacementMap1, 0)), 0.0).xyz;
    sum += weights.z * textureLod(displacementMap2, grid / patchSizes.z + 0.5 / vec2(textureSize(displacementMap2, 0)), 0.0).xyz;
    return sum;
}
```

At the end of `main`, when `worldPosition` has its value:

```glsl
    // For now: here is water, worldPosition.y high. What does the map say if you ask it right here?
    mistake = outerX || outerZ ? 0.0
            : abs(seaDisplacement(worldPosition.xz, sea.patchSizes, sea.weights).y - worldPosition.y);
```

(The outermost points of the grid are Chapter 30's skirt. They are not water, so they do not count.)

In `SeaSurface.frag.glsl`, below its other inputs:

```glsl
layout(location = 2) in float mistake;   // for now
```

and right before `outColor` gets its value:

```glsl
    color = mix(color, vec3(1.0, 0.0, 0.0), min(2.0 * mistake, 1.0));   // for now: red, full at half a metre
```

Build and run. Almost half of the water has a touch of red. On a tenth of it the red is
strong, and there the easy lookup is wrong by more than 30 cm. At the worst places it is a
metre. (The red bars at the horizon mean nothing. They are the outermost ring of the water's
grid.)

**Predict:** one slider in the window "Sea" makes all the red go away. Which one, and at
which value?

<details>
<summary>Check your prediction</summary>

**Choppiness**, at 0. Then the waves move the water up and down only. Every bit of water
stays above the place where it started, and the map is right everywhere. The choppier the
sea, the more red.

</details>

### Guess, and correct the guess

There is no formula that turns the map round. But you can find the water by trying. You
guess where it started. The map tells you where that guess goes. It misses you by some
distance, and by about that distance your guess was wrong.

<a id="ch31-ask-the-displaced-surface-then-request-spray"></a>

### Attempt CH31-ask-the-displaced-surface-then-request-spray: the water that is here

```glsl
// What the sea did to the water that is now above the world point `position`: its displacement.
vec3 seaDisplacementAbove(vec2 position, vec4 patchSizes, vec4 weights);
```

- `position` is the place where you stand, x and z.
- The first guess is the simplest one: the water that is here has started here.
- Ask the map where the guess goes, and correct the guess by the miss. Do this three times.
- Give back the whole displacement of the water that you have found. Its height is in y.
  Section 5 needs the other two numbers.

Write it below `seaDisplacement`, in the vertex shader. Then let `mistake` ask this function
in place of the other one.

**Acceptance:** by hand, for the wave of 60 m: your second guess is 10.87, and after three
corrections you are at 10.91, where the water is 0.415 m high. And on the screen: Checkpoint
5.

**Transfer:** by which factor does the miss shrink from step to step? What would the sea
have to be like if it did not shrink at all?

<details>
<summary>Hint 1: the miss</summary>

A guess *g* goes to *g* + D(*g*), and it should go to *p*. So it misses by *g* + D(*g*) − *p*.

</details>

<details>
<summary>Hint 2: take the miss away</summary>

*g* − (*g* + D(*g*) − *p*) is *p* − D(*g*). The old guess has dropped out.

</details>

<details>
<summary>Hint 3: how many lookups?</summary>

Four. Three in the loop, one line each. And one more behind it, at the last guess, for the answer.

</details>

<details>
<summary>Worked solution: <code>seaDisplacementAbove</code></summary>

```glsl
vec3 seaDisplacementAbove(vec2 position, vec4 patchSizes, vec4 weights)
{
    vec2 grid = position;
    for (int step = 0; step < 3; ++step)
    {
        grid = position - seaDisplacement(grid, patchSizes, weights).xz;
    }
    return seaDisplacement(grid, patchSizes, weights);
}
```

The example in numbers:

| Step | Guess `g` | Lands at | Miss | Height there |
| --- | --- | --- | --- | --- |
| 0 | 10.000 | 9.134 | −0.866 | 0.500 |
| 1 | 10.866 | 9.958 | −0.042 | 0.420 |
| 2 | 10.908 | 9.998 | −0.002 | 0.416 |
| 3 | 10.910 | 10.000 | −0.0001 | 0.415 |

**The transfer.** Here by about 20 each time. The factor is how much the sideways movement
changes from one metre to the next. For a single wave that is at most choppiness times *k*
times how high it rises, or 0.105 for this one. In a real sea these numbers add up. Where
the sum reaches 1, the guesses do not come closer any more. On a crest, this is where
Chapter 29's Jacobian becomes 0 and the water folds over. *Several* bits of water are above
one place there, and the question has no single answer.

</details>

### Checkpoint 5: no red

Build and run with the new function. The red is gone. On average the lookup is wrong by a
millimetre now.

Set **Choppiness** to 2.5. A little red comes back, in specks on the sharpest crests. That
is the transfer question on your screen. For the rock it means that the height may jump a
little when such a crest goes by. Section 5 takes care of that.

If the red has not changed, `mistake` still asks the old function. If there is more of it
than before, the miss was added in place of taken away.

### A file for the two functions

Take the red out again: the declaration of `mistake` in both shaders, and the lines that set
and use it. Cut the two functions out of the vertex shader, and put them into a new file,
`Shaders/Sea/SeaWater.glsl`. A compute shader will include it. There the three maps are at
set 0, bindings 0 to 2:

```glsl
// Shaders/Sea/SeaWater.glsl - where the water is, for a compute pass that needs to know (Chapter 31
// section 3). An include, not a stage. It names the three displacement maps at set 0, bindings 0-2,
// which is where the sea's probe set puts them.
#ifndef PF_SEA_WATER_GLSL
#define PF_SEA_WATER_GLSL

layout(set = 0, binding = 0) uniform sampler2D displacementMap0;
layout(set = 0, binding = 1) uniform sampler2D displacementMap1;
layout(set = 0, binding = 2) uniform sampler2D displacementMap2;

// How far the sea moves the point of the flat sea at `grid`: the vertex shader's sum of the
// cascades (Chapter 30 section 4). textureLod, because a compute shader has no derivatives.
vec3 seaDisplacement(vec2 grid, vec4 patchSizes, vec4 weights)
{
    vec3 sum = vec3(0.0);
    sum += weights.x * textureLod(displacementMap0, grid / patchSizes.x + 0.5 / vec2(textureSize(displacementMap0, 0)), 0.0).xyz;
    sum += weights.y * textureLod(displacementMap1, grid / patchSizes.y + 0.5 / vec2(textureSize(displacementMap1, 0)), 0.0).xyz;
    sum += weights.z * textureLod(displacementMap2, grid / patchSizes.z + 0.5 / vec2(textureSize(displacementMap2, 0)), 0.0).xyz;
    return sum;
}

// What the sea did to the water that is now above the world point `position`: its displacement,
// whose y is the water's height there. The maps say where each point of the flat sea goes, not what
// lies above a place, so: guess the point that ends up here, see where it really goes, and move the
// guess back by the miss. Each step shrinks the miss by about lambda A k.
vec3 seaDisplacementAbove(vec2 position, vec4 patchSizes, vec4 weights)
{
    vec2 grid = position;
    for (int step = 0; step < 3; ++step)
    {
        grid = position - seaDisplacement(grid, patchSizes, weights).xz;
    }
    return seaDisplacement(grid, patchSizes, weights);
}

// The water's height above the world point `position`.
float seaHeight(vec2 position, vec4 patchSizes, vec4 weights)
{
    return seaDisplacementAbove(position, patchSizes, weights).y;
}

#endif
```

`seaHeight` is the height alone. One drop in section 6 will ask for it, and then Chapter 32's boat.

---

## 4. The probe set, and one more reader of the maps

The rock asks at 96 points, in a circle of 6.3 m around its middle. That is one every 41 cm.
The program calls them probes. A compute shader has one invocation for each.

**Work it out:** point 0 is on the side of +X, on your right. From there the numbers go
round over +Z, the side that is turned to you. The wind blows away from you. Which point
does a wave reach first, and which one last? How much later, if the wave is 68 m long and
runs at 10 m/s?

<details>
<summary>Check your answers</summary>

Number 24, a quarter of the way round, is first. Then 0 and 48 at the same time, on your
right and on your left. Number 72, on the far side, is last. It is 12.6 m further on, so
that takes a bit more than a second.

</details>

### What the pass gets

`SprayTypes.h` grows. After the numbers of the rock:

```c
/* Section 4. Where the sea is asked: points around the rock's waterline. One invocation each. */
#define SPRAY_ROCK_SAMPLES     96u
#define SPRAY_SAMPLE_COUNT     SPRAY_ROCK_SAMPLES
#define SPRAY_GROUP_SIZE       64
```

Above `PropParameters`:

```c
/* Push constants for the passes that read the sea. Each reads the fields it needs. */
struct SprayParameters
{
    vec4  patchSizes;           /*   0: xyz each cascade's patch size, as SeaParameters has them */
    vec4  weights;              /*  16: xyz the cascades in use */
    vec4  boatStart;            /*  32: Chapter 32's */
    float deltaTime;            /*  48: ocean seconds since the last frame */
    float throttle;             /*  52: Chapter 32's */
    float rudder;               /*  56: Chapter 32's */
    float sprayThreshold;       /*  60: m/s; slower water throws nothing (section 5) */
    float sprayRate;            /*  64: drops a second, per point, per m/s over the threshold (section 6) */
    float sprayLaunch;          /*  68: their speed, m/s, per m/s over the threshold (section 6) */
    float foamStamp;            /*  72: foam left per m/s over the threshold (section 7) */
    float foamFade;             /*  76: seconds for the foam to fade to 37% (section 7) */
    uint  frameNumber;          /*  80: seeds the random numbers (section 6) */
    uint  flags;                /*  84: SPRAY_FLAG_* */
    uint  padding0;             /*  88 */
    uint  padding1;             /*  92 */
};

/* SprayParameters::flags */
#define SPRAY_FLAG_RESET 1u     /* there is no last frame: start from nothing */
```

And beside the other `static_assert`:

```c
    static_assert(sizeof(SprayParameters) == 96, "SprayParameters layout drifted.");
    static_assert(offsetof(SprayParameters, deltaTime) == 48, "SprayParameters alignment drifted.");
```

The passes of `SeaObjects` share this struct, so it has more in it than you need now. Three
fields are for the boat of Chapter 32. They stay 0.

### The pass

`Shaders/Sea/SprayImpact.comp.glsl`. For now it writes down what is above each point, and
nothing else:

```glsl
// Shaders/Sea/SprayImpact.comp.glsl - one invocation per point where the sea meets the rock.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "SprayTypes.h"
#include "SeaWater.glsl"   // set 0, bindings 0-2: the sea's displacement maps

layout(local_size_x = SPRAY_GROUP_SIZE) in;

// Per point, the water that it saw: x how deep under the water the point is, yz the water's
// horizontal displacement there.
layout(set = 0, binding = 3, std430) buffer ProbeBuffer { vec4 probes[]; };

layout(push_constant) uniform PushConstants
{
    SprayParameters spray;
};

void main()
{
    uint id = gl_GlobalInvocationID.x;
    if (id >= SPRAY_SAMPLE_COUNT) { return; }

    // 1. Where the point is, and which way is out from the rock.
    vec3 point;
    vec3 outward;
    if (id < SPRAY_ROCK_SAMPLES)
    {
        // Round the rock's waterline, at the mean sea level.
        float angle = 2.0 * 3.14159265 * float(id) / float(SPRAY_ROCK_SAMPLES);
        outward = vec3(cos(angle), 0.0, sin(angle));
        point   = vec3(SPRAY_ROCK_X, 0.0, SPRAY_ROCK_Z) + SPRAY_ROCK_WATERLINE * outward;
    }

    // For now: what is above the point? (Section 5 puts step 2 in place of these lines.)
    vec3 water = seaDisplacementAbove(point.xz, spray.patchSizes, spray.weights);
    probes[id] = vec4(water.y - point.y, water.xz, 0.0);
}
```

The `if` in step 1 is always true here. In Chapter 32 the points of a boat follow behind the 96.

### Buffer, set and pipeline

What follows is Chapter 20's pattern once more: a buffer, a set, a layout and a pipeline.

`SeaObjects.h` includes `<span>`. `Initialize` gets a third parameter, the three maps. They
are the only door into the sea that this class has:

```cpp
    InitializationResult Initialize(const DemoContext& context, vulkan_graphics::SceneRenderer& sceneRenderer,
                                    std::span<const VkImageView, SEA_CASCADE_COUNT> displacementMaps);
```

And there is more to declare:

```cpp
    // SeaObjects.h, public, after Shutdown: in SeaDemo::Record, before the scene pass
    InitializationResult RecordSimulation(VkCommandBuffer commandBuffer, uint32_t frameIndex,
                                          const SeaParameters& sea);

    // private, after LoadProp
    InitializationResult CreateBuffersAndImages();
    InitializationResult CreateProbeSet(std::span<const VkImageView, SEA_CASCADE_COUNT> displacementMaps);
    SprayParameters      PackSpray(const SeaParameters& sea) const;

    // at the end of the class
    vulkan_graphics::AllocatedBuffer m_probes;   // a vec4 for each point: the water that it saw
    VkSampler             m_repeatSampler  = VK_NULL_HANDLE;   // like Chapter 30's, for the maps
    VkDescriptorSetLayout m_probeSetLayout = VK_NULL_HANDLE;
    VkDescriptorPool      m_probePool      = VK_NULL_HANDLE;
    VkDescriptorSet       m_probeSet       = VK_NULL_HANDLE;
    VkPipelineLayout      m_probeLayout    = VK_NULL_HANDLE;
    VkPipeline            m_impactPipeline = VK_NULL_HANDLE;
```

The answers of the pass stay on the graphics card, in one buffer:

```cpp
InitializationResult SeaObjects::CreateBuffersAndImages()
{
    // What each point saw. The graphics card keeps it from one frame to the next.
    m_probes   = createBuffer(m_context.vulkan, sizeof(glm::vec4) * SPRAY_SAMPLE_COUNT,
                              VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false);
    if (m_probes.buffer == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the sea objects' buffers failed.");
    }

    // The maps repeat, so their sampler does, as Chapter 30's.
    VkSamplerCreateInfo samplerInfo{
        .sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter    = VK_FILTER_LINEAR,
        .minFilter    = VK_FILTER_LINEAR,
        .mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
    };
    VkSampler createdRepeatSampler = VK_NULL_HANDLE;
    if (vkCreateSampler(m_context.vulkan.device, &samplerInfo, nullptr, &createdRepeatSampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateSampler failed for the sea objects.");
    }
    m_repeatSampler = createdRepeatSampler;
    return InitializationResult::success();
}
```

Then the **probe set**. Every pass that asks the sea gets this one:

| Binding | What | From section |
| --- | --- | --- |
| 0–2 | the three displacement maps, as `SeaWater.glsl` wants them | 4 |
| 3 | the probes: what each point saw | 4 |
| 4 | free, for Chapter 32's boat | |
| 5 | the list of drops | 6 |
| 6, 7 | the foam around the rock | 7 |

A set may have gaps in its numbers. The three maps are three bindings, and not one array, so
that the validation layer can follow each of them (Chapter 30, section 4).

```cpp
InitializationResult SeaObjects::CreateProbeSet(std::span<const VkImageView, SEA_CASCADE_COUNT> displacementMaps)
{
    // One set for every pass that reads the sea:
    //   0-2  the cascades' displacement maps     sampled, as the surface's vertex shader reads them
    //   3    the probes                          what each point saw
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    const VkDescriptorSetLayoutBinding bindings[] = {
        { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, compute, nullptr },
        { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, compute, nullptr },
        { 2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, compute, nullptr },
        { 3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,         1, compute, nullptr },
    };
    // Chapter 20 section 4's helper: the layout, a pool for one set of it, and the set.
    if (!createDescriptorSets(m_context.vulkan, bindings, m_probeSetLayout, m_probePool, { &m_probeSet, 1 }))
    {
        return InitializationResult::failure("Creating the sea objects' probe set failed.");
    }

    // The maps in the layout in which SeaDemo's hand-over leaves them.
    std::array<VkDescriptorImageInfo, SEA_CASCADE_COUNT> maps{};
    for (uint32_t c = 0; c < SEA_CASCADE_COUNT; ++c)
    {
        maps[c] = { m_repeatSampler, displacementMaps[c], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    }
    const VkDescriptorBufferInfo probes{ m_probes.buffer, 0, VK_WHOLE_SIZE };
    const VkWriteDescriptorSet writes[] = {
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_probeSet, .dstBinding = 0, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &maps[0] },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_probeSet, .dstBinding = 1, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &maps[1] },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_probeSet, .dstBinding = 2, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &maps[2] },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_probeSet, .dstBinding = 3, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &probes },
    };
    vkUpdateDescriptorSets(m_context.vulkan.device, static_cast<uint32_t>(std::size(writes)), writes, 0, nullptr);
    return InitializationResult::success();
}
```

The passes also share a pipeline layout. It goes to the top of `CreatePipelines`, and behind
it a table of the passes. So far there is one in it:

```cpp
    // Section 4: the passes that read the sea share a layout, the probe set and a SprayParameters.
    const VkPushConstantRange probeRange{ VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(SprayParameters) };
    const VkPipelineLayoutCreateInfo probeLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &m_probeSetLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &probeRange,
    };
    VkPipelineLayout createdProbeLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &probeLayoutInfo, nullptr, &createdProbeLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the sea objects.");
    }
    m_probeLayout = createdProbeLayout;

    const struct { VkPipeline* pipeline; const char* shader; } passes[] = {
        { &m_impactPipeline, "Sea/SprayImpact.comp.spv" },     // section 5
    };
    for (const auto& pass : passes)
    {
        *pass.pipeline = createComputePipeline(m_context.vulkan.device, m_context.pipelineCache, pass.shader, m_probeLayout);
        if (*pass.pipeline == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating a sea objects compute pipeline failed.");
        }
    }
```

`Initialize` has a new head,

```cpp
InitializationResult SeaObjects::Initialize(const DemoContext& context, SceneRenderer& sceneRenderer,
                                            std::span<const VkImageView, SEA_CASCADE_COUNT> displacementMaps)
```

and makes the buffer and the set before the pipelines, whose line is there already:

```cpp
    if (auto result = CreateBuffersAndImages(); !result)         { return result; }   // section 4
    if (auto result = CreateProbeSet(displacementMaps); !result) { return result; }   // section 4
    if (auto result = CreatePipelines(); !result)                { return result; }   // sections 2 and 4
```

**Write it:** give all of it back in `Shutdown`.

<details>
<summary><code>Shutdown</code>, as it is now</summary>

```cpp
void SeaObjects::Shutdown()
{
    // SeaDemo's Teardown waited for the device. Reverse order of Initialize; null handles are no-ops.
    const VkDevice device = m_context.vulkan.device;
    if (device == VK_NULL_HANDLE)
    {
        return;   // Initialize never ran
    }
    for (auto& pipeline : m_propPipelines) { vkDestroyPipeline(device, pipeline, nullptr); pipeline = VK_NULL_HANDLE; }
    for (auto& pipeline : m_propShadowPipelines) { vkDestroyPipeline(device, pipeline, nullptr); pipeline = VK_NULL_HANDLE; }
    VkPipeline* pipelines[] = { &m_impactPipeline };
    for (VkPipeline* pipeline : pipelines)
    {
        vkDestroyPipeline(device, *pipeline, nullptr);
        *pipeline = VK_NULL_HANDLE;
    }
    vkDestroyPipelineLayout(device, m_propLayout, nullptr);
    vkDestroyPipelineLayout(device, m_probeLayout, nullptr);
    vkDestroyDescriptorPool(device, m_probePool, nullptr);
    vkDestroyDescriptorSetLayout(device, m_probeSetLayout, nullptr);

    vkDestroySampler(device, m_repeatSampler, nullptr);
    destroyBuffer(m_context.vulkan, m_probes);
    for (GpuMesh& mesh : m_meshes)
    {
        destroyMesh(m_context.vulkan, mesh);
    }
    m_meshes.clear();
    m_parts.clear();
    m_propScene = scene::Scene{};

    m_propLayout       = m_probeLayout = VK_NULL_HANDLE;
    m_probePool        = VK_NULL_HANDLE;
    m_probeSetLayout   = VK_NULL_HANDLE;
    m_probeSet         = VK_NULL_HANDLE;
    m_repeatSampler    = VK_NULL_HANDLE;
}
```

</details>

### Into the frame

The push constants come out of the sea's own settings, so that the pass reads exactly the
sea that is drawn:

```cpp
SprayParameters SeaObjects::PackSpray(const SeaParameters& sea) const
{
    return SprayParameters{
        .patchSizes     = sea.patchSizes,
        .weights        = sea.weights,
        .deltaTime      = sea.deltaTime,
    };
}
```

And the recording:

```cpp
InitializationResult SeaObjects::RecordSimulation(VkCommandBuffer commandBuffer, uint32_t /*frameIndex*/, const SeaParameters& sea)
{
    const SprayParameters spray = PackSpray(sea);

    // 1. The return trip: the last frame's pass wrote the probes, and this one writes them again.
    computeToComputeBarrier(commandBuffer);

    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_probeLayout, 0, 1, &m_probeSet, 0, nullptr);
    vkCmdPushConstants(commandBuffer, m_probeLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(spray), &spray);

    // 4. Every point asks the sea.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_impactPipeline);
    vkCmdDispatch(commandBuffer, groupCount(SPRAY_SAMPLE_COUNT, SPRAY_GROUP_SIZE), 1, 1);
    return InitializationResult::success();
}
```

The steps are numbered as in the finished function. What is missing in between comes in the
next sections, and number 3 in Chapter 32.

In `SeaDemo::Setup`, the call of `m_objects.Initialize` hands over the maps now:

```cpp
    // Chapter 31: the one door into the sea, the three displacement maps.
    const std::array<VkImageView, SEA_CASCADE_COUNT> displacementMaps{
        m_cascades[0].displacement.view, m_cascades[1].displacement.view, m_cascades[2].displacement.view };
    if (auto result = m_objects.Initialize(m_context, m_sceneRenderer, displacementMaps); !result) { return result; }
```

In `SeaDemo::Record`, after the sky's `Update` and before the timestamp behind it:

```cpp
    // Chapters 31 and 32: the rock and the boat ask the sea where it is; the boat moves, the spray with it.
    if (auto result = m_objects.RecordSimulation(commandBuffer, frame.frameIndex, PackSurface()); !result) { return result; }
```

### Checkpoint 6: a complaint

Run `GenerateProjects.bat`, build and run. The picture is the same, but the log is not
silent. Synchronization validation reports `SYNC-HAZARD-READ-AFTER-WRITE` at
`vkCmdDispatch`, for set 0 and its bindings 0, 1 and 2. (It says each thing at most ten
times. If you have started the program in the debugger, it stops at the first one.) There
is a second kind as well, `SYNC-HAZARD-WRITE-AFTER-READ` at `vkQueueSubmit2`. It belongs
to the last of these questions.

**Work it out:** these are the three maps. Which pass writes them? Which barrier hands them
over, and to whom? And which second barrier has to know about the new reader, too?

<details>
<summary>Check your answers</summary>

Chapter 29's assemble pass writes them. Step 8 of `SeaDemo::Record` hands them over, but
only to the vertex shader, because until today nobody else has read them. Now a compute
shader does, so its stage goes into the second half:

```cpp
        transitionImage(commandBuffer, cascade.displacement.image,
                        VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                        VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
```

In the next frame the maps are written again. That is the way back, in step 1, and it has to
wait for everybody who has read them:

```cpp
        transitionImage(commandBuffer, cascade.displacement.image,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
```

Its access stays `NONE`. Who only reads leaves nothing behind that has to become visible.

The `computeToComputeBarrier` at the start of step 1 does not do this work. It holds back
other compute shaders. But here the image also changes its layout, and that waits only for
the stages that this very call names.

</details>

Put both in, and run again. The log is silent. Both are also in [Chapter 4's appendix](04-Commands-And-Synchronization.md#appendix-barriers-the-later-chapters-add).

### The answers come back

The pass works, and nobody sees what it finds. Chapter 20, section 9 has a way to bring
numbers to the CPU without waiting for the graphics card. For now, these are the 96 probes.
At the top of the namespace in `SeaObjects.cpp`:

```cpp
// What one readback buffer holds. For now, what the 96 points saw.
struct ObjectReadback
{
    std::array<glm::vec4, SPRAY_SAMPLE_COUNT> probes;
};
```

`SeaObjects.h` gets:

```cpp
    // SeaObjects.h, public, after Shutdown: in SeaDemo::Update, the panel
    void Update();

    // before RecordSimulation: first in SeaDemo::Record, after the frame's fence wait
    void ReadResults(uint32_t frameIndex);

    // at the end of the class
    std::array<vulkan_graphics::AllocatedBuffer, vulkan_graphics::FRAMES_IN_FLIGHT> m_readback;
    std::array<bool, vulkan_graphics::FRAMES_IN_FLIGHT>                             m_readbackPending{};
    std::array<glm::vec4, SPRAY_SAMPLE_COUNT> m_seen{};   // for now: what the points saw, for the panel
```

A buffer that is copied needs a flag for it. In `CreateBuffersAndImages`, the last line of
the call for `m_probes` becomes

```cpp
                              VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, false);   // the copy is for now
```

and behind the check of that buffer come the ones on the CPU's side:

```cpp
    // Chapter 20 section 9's readback, one per frame in flight.
    for (AllocatedBuffer& readback : m_readback)
    {
        readback = createReadbackBuffer(m_context.vulkan, sizeof(ObjectReadback));
        if (readback.buffer == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating a sea objects readback buffer failed.");
        }
    }
```

`Initialize` sets the flags to `false`, before its last `return`:

```cpp
    m_readbackPending.fill(false);
```

`Shutdown` gives the buffers back, before `m_probes`:

```cpp
    for (AllocatedBuffer& readback : m_readback)
    {
        destroyBuffer(m_context.vulkan, readback);
    }
```

`ReadResults` reads what the copy brought when this slot was used last:

```cpp
void SeaObjects::ReadResults(uint32_t frameIndex)
{
    // Chapter 20 section 9: this slot's fence has been waited on, so its copy is complete.
    if (m_readbackPending[frameIndex])
    {
        ObjectReadback latest{};
        if (auto result = readBuffer(m_context.vulkan, m_readback[frameIndex], &latest, sizeof(latest)); !result)
        {
            Log::error(result.message());
            return;   // keep the last valid statistics; do not publish a failed read
        }
        m_seen = latest.probes;   // for now
        m_readbackPending[frameIndex] = false;
    }
}
```

And the copy itself goes to the end of `RecordSimulation`, before the `return`. The name of
the parameter `frameIndex` comes out of its comment.

```cpp
    // 7. For now: what the points saw, to the CPU.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
    const VkBufferCopy region{ .size = sizeof(ObjectReadback) };
    vkCmdCopyBuffer(commandBuffer, m_probes.buffer, m_readback[frameIndex].buffer, 1, &region);
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    m_readbackPending[frameIndex] = true;
```

**Work it out:** now the probes have one more reader, the copy. In the next frame the pass
writes them again. What is missing in step 1?

<details>
<summary>Check your answer</summary>

The stage of the copy. Step 1 becomes

```cpp
    // 1. The return trip: the last frame's pass wrote the probes, and its copy read them.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
```

</details>

A small window shows the answers. `PlotLines` takes 96 numbers that are as far apart in
memory as the last parameter says:

```cpp
void SeaObjects::Update()
{
    ImGui::SetNextWindowPos(debug_panels::uiPosition(360.0f, 275.0f), ImGuiCond_FirstUseEver);   // under "Sea preview"
    ImGui::SetNextWindowCollapsed(true, ImGuiCond_FirstUseEver);              // a title bar until clicked
    debug_panels::stopNextWindowAtScreenBottom();                              // open, taller than the room left
    if (ImGui::Begin("Rock and boat"))
    {
        // For now: the water at the 96 points, once round the rock.
        const ImVec2 plotSize(0.0f, debug_panels::uiPixels(80.0f));
        ImGui::PlotLines("Water (m)", &m_seen[0].x, static_cast<int>(m_seen.size()), 0, nullptr,
                         -3.0f, 3.0f, plotSize, static_cast<int>(sizeof(glm::vec4)));
    }
    ImGui::End();
}
```

Two more lines in `SeaDemo.cpp`. In `Update`, after the camera's controls:

```cpp
    m_objects.Update();   // Chapter 31: its panel
```

And in `Record`, before `m_timestamps.Reset`:

```cpp
    m_objects.ReadResults(frame.frameIndex);   // Chapter 31: what this slot copied out last time
```

### Checkpoint 7: the water around the rock

Build, run, and open the window "Rock and boat". The curve goes once round the rock. Its
left end is point 0, on your right. A quarter of the way along it is the side that is turned
to you.

- The curve rises and sinks, by up to 2.5 m, and each wave takes six or seven seconds.
- Look at the hump of a big wave. It begins at a quarter of the curve, and about one second
  later it is at three quarters. You have predicted that.
- Look at the rock and at the curve together. When the water climbs on the side that is
  turned to you, the first quarter goes up.

If the curve is a flat line at 0, look into `PackSpray`: without `weights` there is no sea.
If the line jumps wildly, the maps are read before they are handed over. Then
`RecordSimulation` is called too early in `Record`.

---

## 5. How fast the water comes at the rock

Drops do not fly because the water is *high*, but because it is *fast*. It comes at a rock
in two ways:

- **It climbs.** The surface at the face of the rock rises.
- **It runs in.** Under a wave the water goes round in a circle (Chapter 30, section 8):
  forward under a crest, back in a trough. Water that moves towards the rock is stopped by
  it.

Both are speeds, and there are no speeds in the maps. They hold where the water *is*. But a
speed is a distance divided by the time it took. And the probes still have what the last
frame saw:

$$
\text{rise} = \frac{s_\text{now} - s_\text{last}}{\Delta t}
\qquad
\text{flow} = \frac{D_{xz,\text{now}} - D_{xz,\text{last}}}{\Delta t}
$$

*s* is how deep the point lies under the water, and D is how far the water above it has
moved to the side.

**Work it out:** at 60 frames a second, the water at one point goes from 0.100 m to 0.125 m
in a single frame. In the same frame it moves by 0.010 m towards the rock. How fast does it
climb, and how fast does it run in?

<details>
<summary>Check your answers</summary>

0.025 m · 60 = 1.5 m/s, and 0.010 m · 60 = 0.6 m/s.

</details>

There will be a limit to what counts. It goes into `SprayTypes.h`, below the number of points:

```c
/* Section 5. More than this does not count, m/s. */
#define SPRAY_MAX_IMPACT       20.0f
```

<a id="ch31-impact"></a>

### Attempt CH31-impact: two frames, one number

Write step 2 of `SprayImpact.comp.glsl`, in place of the lines that are there for now. At
its end, `impact` says how fast the water comes at this point, in metres a second.

- `water` comes from `seaDisplacementAbove`, as before. `submersion` is how deep the point
  is under it, and `flow` has two numbers, x and z.
- Only water that comes *towards* the rock counts, and only water that *rises*. The two add up.
- More than `SPRAY_MAX_IMPACT` does not count.
- `probes[id]` holds the last frame when you begin, and this one when you are done: the
  submersion in x, the sideways movement in y and z, and 0 in w.
- Sometimes there is no last frame: after a reset (`SPRAY_FLAG_RESET` in `spray.flags`), or
  when the sea is paused and `spray.deltaTime` is 0. Then the point compares itself with
  itself.

**Acceptance:** Checkpoint 8. And by hand: the example above gives 2.1 m/s.

**Transfer:** a crest goes by. On which side of the rock does the water run in under the
crest, and on which side in the trough behind it?

<details>
<summary>Hint 1: read first</summary>

Take `probes[id]` into a variable of your own before you write into it.

</details>

<details>
<summary>Hint 2: towards the rock</summary>

`outward` points away from the rock. A product with it says how fast the water moves *away*.
Turn the sign round.

</details>

<details>
<summary>Hint 3: never by zero</summary>

If the point compares itself with itself, every difference is 0. But 0 / 0 is still not a
number. Do not divide by less than a ten thousandth of a second.

</details>

<details>
<summary>Worked solution: step 2</summary>

```glsl
    // 2. Section 5: how fast the water comes at the object. It climbs it: the point's depth under the
    //    water grows, whether the water rises or a bow drives down into a wave. And it runs into it:
    //    the water's own horizontal speed toward the object. Both are this frame against last frame's,
    //    which is this point's slot.
    vec3  water      = seaDisplacementAbove(point.xz, spray.patchSizes, spray.weights);
    float submersion = water.y - point.y;
    bool  reset      = (spray.flags & SPRAY_FLAG_RESET) != 0u || spray.deltaTime <= 0.0;
    vec4  previous   = reset ? vec4(submersion, water.xz, 0.0) : probes[id];
    probes[id]       = vec4(submersion, water.xz, 0.0);
    float time       = max(spray.deltaTime, 1e-4);
    float rise       = (submersion - previous.x) / time;
    vec2  flow       = (water.xz - previous.yz) / time;
    float inward     = -dot(flow, outward.xz);
    float impact     = min(max(rise, 0.0) + max(inward, 0.0), SPRAY_MAX_IMPACT);   // m/s; a fold can spike it
```

**The transfer.** Under the crest the water moves with the wave. So it runs in at the side
that is turned to you, and at the far side it runs away. In the trough it moves against the
wave, and comes at the far side. That is why spray does not fly only where the waves come
from.

</details>

### From a speed to a strength

A calm sea goes up and down at a rock without a single drop. So only what is above a
**threshold** counts, 1 m/s for a start. What is left is the **strength**. Drops come out of
it, and later foam. And a point that is more than a metre above or below the water is not at
its edge, so nothing happens there. Step 3:

```glsl
    // 3. Only near the waterline does anything happen, and only the part of the impact past the
    //    threshold counts: the strength, which throws spray (section 6) and leaves foam (section 7).
    if (abs(submersion) > 1.0) { return; }
    float strength = impact - spray.sprayThreshold;
```

To see it, write it into the free number of the probe, for now:

```glsl
    probes[id].w = max(strength, 0.0);   // for now: for the panel
```

The threshold is the first setting of the class. In `SeaObjects.h`, above `PropPart`:

```cpp
// What the "Rock and boat" panel edits. CPU state: it survives Shutdown and Initialize.
// Colors are sRGB, as the swatches show them.
struct SeaObjectSettings
{
    float sprayThreshold = 1.0f;     // section 5: m/s the water must come at an object faster than
};
```

```cpp
    // at the end of the class: CPU state
    SeaObjectSettings m_settings;
    bool              m_reset = true;   // there is no last frame to compare with
```

**Write it:** `PackSpray` sends the threshold and the reset flag. `RecordSimulation` clears
`m_reset` when it is done, and `Initialize` sets it.

<details>
<summary>The lines</summary>

In `PackSpray`, below `.deltaTime`. (Keep the order of the struct in such a list. C++
insists on it.)

```cpp
        .sprayThreshold = m_settings.sprayThreshold,
        .flags          = (m_reset ? SPRAY_FLAG_RESET : 0u),
```

In `Initialize`, above the line with `m_readbackPending`:

```cpp
    m_reset = true;   // the probes hold garbage until the pass has run once
```

In `RecordSimulation`, before the last `return`:

```cpp
    m_reset = false;
```

</details>

And in the window, below the first curve:

```cpp
        debug_panels::sliderFloat("Threshold (m/s)", &m_settings.sprayThreshold, 0.0f, 5.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::PlotLines("Strength (m/s)", &m_seen[0].w, static_cast<int>(m_seen.size()), 0, nullptr,
                         0.0f, 5.0f, plotSize, static_cast<int>(sizeof(glm::vec4)));
```

### Checkpoint 8: peaks

Build, run, and look at both curves.

- At most points the lower one is 0. With most waves a hump shows up in it, about 1 m/s
  high. The strongest ones go up to 5.
- **Predict:** does the hump come before the crest, under it, or after it? Then compare the
  two curves.
- With the threshold at 0 there is always something somewhere. At 3 it is only now and then.
  At 5 you can wait for a minute.
- In the window "Sea", set **Time scale** to 0. The lower curve goes to 0 and stays there.

<details>
<summary>Check your prediction</summary>

Before it, while the water rises. More than nine tenths of all strength comes then. At the
crest itself the surface stands still for a moment.

</details>

If the hump comes when the water *falls*, two numbers are the wrong way round in `rise`. If
there is a wild peak right at the start, the reset does not arrive: the probes have been
compared with whatever was in the memory.

<details>
<summary>How exact is such a speed?</summary>

It is the difference of two numbers that are nearly the same. The maps hold only 16 bits for
each, and between two texels the sampler of most graphics cards knows only 256 steps. At 60
frames a second the speed is off by about 2 cm/s, so it does not matter. The faster the
frames, the smaller the difference, and the larger the error. At 1,000 frames a second it is
about 25 cm/s, and now and then more than 1 m/s.

`flow` is also not exactly the speed of the water. It is how fast the displacement *above
one place* changes. Where a crest squeezes the water together, it is too large, and at a
fold it grows without limit. This is what the limit of 20 m/s is for.

</details>

---

## 6. Spray the GPU asks for

### Who decides

In Chapter 21 the CPU knew how many particles it wanted in each frame, and pushed the
number. Here nobody on the CPU knows it. The strengths are on the graphics card, and they
reach the panel two frames late. Drops that wait for the CPU would come after the wave that
throws them.

So the pass that finds a strength asks for the drops itself. For each drop it writes a
**request** into a list: where it starts, how fast, and how long it lives. Then Chapter 21's
begin pass counts requests, in place of a number that somebody has pushed.

`SprayTypes.h` gets the size of the list, below `SPRAY_GROUP_SIZE`,

```c
/* Section 6. The most drops that fit in the list of one frame. */
#define SPRAY_REQUEST_CAPACITY 4096u
```

and the request, above `SprayParameters`, with its check beside the others:

```c
/* Section 6. One new particle the impact pass asks for (std430, 32 bytes). */
struct SprayRequest
{
    vec4 positionAndLifetime;   /*  0: xyz metres; w seconds it lives */
    vec4 velocity;              /* 16: xyz metres per second; w unused */
};
```

```c
    static_assert(sizeof(SprayRequest) == 32, "SprayRequest layout drifted.");
```

Three shaders will use the list. So it is declared once, in `Shaders/Sea/SprayRequests.glsl`:

```glsl
// Shaders/Sea/SprayRequests.glsl - the list of new particles the impact pass asks for (Chapter 31
// section 6). An include: the probe set and the spray's particle set both name it at binding 5 of
// set 0, so the impact pass that fills it and the passes that read it declare it once, here.
#ifndef PF_SPRAY_REQUESTS_GLSL
#define PF_SPRAY_REQUESTS_GLSL

#include "SprayTypes.h"

layout(set = 0, binding = 5, std430) buffer RequestBuffer
{
    uint         requestCount;   // how many drops this frame asks for
    uint         padding0;
    uint         padding1;
    uint         padding2;
    SprayRequest requests[];     // SPRAY_REQUEST_CAPACITY of them
};

#endif
```

The number of requests comes first, with three words of padding behind it, because the list
has to begin at a multiple of 16 bytes.

Its buffer is made beside that of the probes. This is the beginning of `CreateBuffersAndImages` now:

```cpp
    // Two buffers the GPU keeps from frame to frame: what each sample point saw last frame
    // (section 5), and the list of particles asked for, with its count in front (section 6).
    m_probes   = createBuffer(m_context.vulkan, sizeof(glm::vec4) * SPRAY_SAMPLE_COUNT,
                              VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false);
    m_requests = createBuffer(m_context.vulkan, 4 * sizeof(uint32_t) + sizeof(SprayRequest) * SPRAY_REQUEST_CAPACITY,
                              VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
    if (m_probes.buffer == VK_NULL_HANDLE || m_requests.buffer == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the sea objects' buffers failed.");
    }
```

And before the very first frame the number has to be 0. After that the begin pass sets it
back in each frame. At the end of the function, before its `return`:

```cpp
    // One thing before the first frame: the request count starts at zero. After that, the spray's
    // begin pass zeroes it every frame (section 6).
    if (auto result = immediateSubmit(m_context.vulkan, [&](VkCommandBuffer commandBuffer) {
        vkCmdFillBuffer(commandBuffer, m_requests.buffer, 0, 4 * sizeof(uint32_t), 0);
        memoryBarrier(commandBuffer, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                      VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    }); !result) { return result; }
```

**Write it:** the list is binding 5 of the probe set. Three pieces in `CreateProbeSet`.

<details>
<summary>The three pieces</summary>

```cpp
        // CreateProbeSet, in bindings: the list of drops
        { 5, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,         1, compute, nullptr },

    // before writes
    const VkDescriptorBufferInfo requests{ m_requests.buffer, 0, VK_WHOLE_SIZE };

        // in writes
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_probeSet, .dstBinding = 5, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &requests },
```

</details>

### Chapter 21's particles, a second time

All of Chapter 21 is needed again: the pool, the lists, the counters, five passes and the
quads. Only the demo around it is not. So `SprayParticles` is that system and nothing else.
You have written this code once. Do not type it again. Copy it, and look at what is
different. (There are two of them now. If a third demo needs particles, it will be time to
make one class for all three.)

- The pool has 65,536 slots, and not a million. Spray lives for a second or two.
- The set has a sixth buffer, the list of requests.
- *Reset*, *simulate* and *end* are Chapter 21's shaders, as they are. *Begin* and *emit* are new.
- The floor is 1 km below the sea, so that nothing bounces. A drop falls into the water,
  where nobody sees it any more, and dies of old age.
- There is one kind of blending, and there are no timestamps.

<details>
<summary><code>SprayParticles.h</code>, whole</summary>

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 31: Chapter 21's GPU particles, copied and narrowed to spray thrown by the sea
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Sea/SprayParticles.h
#pragma once

#include "PillowFort/Demos/Demo.h"
#include "PillowFort/VulkanGraphics/SceneRenderer.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"
#include "Particles/ParticleTypes.h"   // Chapter 21's structs, used as they are
#include "Sea/SprayTypes.h"

#include <cstdint>

namespace pf::demos::sea {

// Section 6. Chapter 21's particle system, its second user: the same pool, lists, counters, and
// indirect arguments, the same reset, simulate, and end passes and the same billboards, with a begin
// and an emit of its own. Its emitter is a list of requests that the impact pass fills on the GPU.
// A third user should move this into VulkanGraphics as a GpuParticles that takes its emit and
// simulate shaders as parameters.
class SprayParticles
{
public:
    SprayParticles() = default;
    SprayParticles(const SprayParticles&) = delete;
    SprayParticles& operator=(const SprayParticles&) = delete;

    // Spray never needs Chapter 21's million: a few thousand a second, living a second or two.
    static constexpr uint32_t CAPACITY = 1u << 16;

    // `requests` is the list the impact pass fills: the request count, then SprayRequest[SPRAY_REQUEST_CAPACITY].
    // It is the caller's; the begin and emit passes read it, and begin zeroes its count.
    InitializationResult Initialize(const vulkan_graphics::VulkanContext& vulkan, VkPipelineCache pipelineCache,
                                    const vulkan_graphics::SceneFormats& formats, VkDescriptorSetLayout frameSetLayout,
                                    VkBuffer requests);
    void Shutdown();   // device idle first; safe after a partial Initialize, or none

    VkBuffer CounterBuffer() const { return m_counters.buffer; }   // for a readback copy

    // Before the scene pass: begin, emit, simulate, and end, each with Chapter 21's barrier after it.
    // `reset` frees every particle first. The caller's earlier barrier covers last frame's readers.
    void RecordSimulation(VkCommandBuffer commandBuffer, float deltaTime, float drag, bool reset);

    // After the scene pass: Chapter 21's second rendering scope, blended over what the scene drew.
    void RecordDraw(VkCommandBuffer commandBuffer, const RecordContext& frame,
                    const vulkan_graphics::SceneRenderer& sceneRenderer,
                    const particles::ParticleAppearance& appearance) const;

private:
    vulkan_graphics::VulkanContext m_vulkan;
    VkPipelineCache                m_pipelineCache = VK_NULL_HANDLE;
    vulkan_graphics::SceneFormats  m_formats;

    vulkan_graphics::AllocatedBuffer m_particles;    // Particle[CAPACITY]
    vulkan_graphics::AllocatedBuffer m_deadList;     // uint[CAPACITY]
    vulkan_graphics::AllocatedBuffer m_aliveLists;   // uint[2 * CAPACITY]
    vulkan_graphics::AllocatedBuffer m_counters;     // ParticleCounters
    vulkan_graphics::AllocatedBuffer m_indirect;     // ParticleIndirect

    VkDescriptorSetLayout m_setLayout      = VK_NULL_HANDLE;   // Chapter 21's five bindings, and the requests at 5
    VkDescriptorPool      m_descriptorPool = VK_NULL_HANDLE;
    VkDescriptorSet       m_set            = VK_NULL_HANDLE;

    VkPipelineLayout m_computeLayout    = VK_NULL_HANDLE;
    VkPipeline       m_resetPipeline    = VK_NULL_HANDLE;   // Chapter 21's
    VkPipeline       m_beginPipeline    = VK_NULL_HANDLE;
    VkPipeline       m_emitPipeline     = VK_NULL_HANDLE;
    VkPipeline       m_simulatePipeline = VK_NULL_HANDLE;
    VkPipeline       m_endPipeline      = VK_NULL_HANDLE;   // Chapter 21's
    VkPipelineLayout m_drawLayout       = VK_NULL_HANDLE;
    VkPipeline       m_drawPipeline     = VK_NULL_HANDLE;   // Chapter 21's billboards, premultiplied

    uint32_t m_currentList = 0;   // the alive list holding the live particles
};

} // namespace pf::demos::sea
```

</details>

**Write it:** `Shaders/Sea/SprayBegin.comp.glsl` and `Shaders/Sea/SprayEmit.comp.glsl`.
Begin with Chapter 21's two.

- *Begin* used to take the smaller of two numbers: what the CPU wants, and how many slots
  are free. Which three does it look at now? And what has to happen to the number of
  requests afterwards?
- *Emit* used to throw a die for each particle. Now request number `id` says everything.

<details>
<summary>Both shaders</summary>

```glsl
// Shaders/Sea/SprayBegin.comp.glsl - Chapter 21's begin pass, with the count of new particles read
// from the impact pass's requests instead of pushed by the CPU (section 6).
#version 450
#extension GL_GOOGLE_include_directive : require
#include "../Particles/ParticleBuffers.glsl"   // Chapter 21's set 0, bindings 0-4, and its push constants
#include "SprayRequests.glsl"                  // set 0, binding 5

layout(local_size_x = 1) in;

void main()
{
    uint current = simulation.currentList;
    uint next    = 1u - current;

    // As many as were asked for, as fit in the list, and as the dead list can supply. Then the
    // request count starts again from zero for next frame's impact pass.
    uint emitCount = min(min(requestCount, SPRAY_REQUEST_CAPACITY), counters.deadCount);
    counters.emitCount = emitCount;
    requestCount       = 0u;

    // The rest is Chapter 21's.
    counters.aliveCount[next] = 0u;
    uint simulateCount = counters.aliveCount[current] + emitCount;
    indirect.emit     = DispatchIndirectCommand((emitCount     + PARTICLE_GROUP_SIZE - 1) / PARTICLE_GROUP_SIZE, 1u, 1u);
    indirect.simulate = DispatchIndirectCommand((simulateCount + PARTICLE_GROUP_SIZE - 1) / PARTICLE_GROUP_SIZE, 1u, 1u);
}
```

The number of requests may be larger than the list, as you will see. So the size of the list
is the third number.

```glsl
// Shaders/Sea/SprayEmit.comp.glsl - Chapter 21's emit pass: one invocation per new particle, each
// started from its request rather than from an emitter (section 6).
#version 450
#extension GL_GOOGLE_include_directive : require
#include "../Particles/ParticleBuffers.glsl"   // Chapter 21's set 0, bindings 0-4, and its push constants
#include "SprayRequests.glsl"                  // set 0, binding 5

layout(local_size_x = PARTICLE_GROUP_SIZE) in;

void main()
{
    uint id = gl_GlobalInvocationID.x;
    if (id >= counters.emitCount) { return; }   // the dispatch rounds up

    // Chapter 21's pop: begin made emitCount <= deadCount, so a free slot exists.
    uint deadSlot = atomicAdd(counters.deadCount, uint(-1)) - 1u;
    uint index    = deadList[deadSlot];

    // Request id becomes particle index: where, how fast, and how long, as the impact pass decided.
    SprayRequest request = requests[id];
    particles[index] = Particle(vec4(request.positionAndLifetime.xyz, 0.0),
                                vec4(request.velocity.xyz, request.positionAndLifetime.w));

    // Chapter 21's append to the current alive list.
    uint aliveSlot = atomicAdd(counters.aliveCount[simulation.currentList], 1u);
    aliveLists[simulation.currentList * simulation.maxParticles + aliveSlot] = index;
}
```

</details>

<details>
<summary><code>SprayParticles.cpp</code>, the beginning: copy it</summary>

It is Chapter 21's setup in the same order: five buffers, the check of the limit (six
storage buffers now), the set, five compute pipelines, and the pipeline for the quads.

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 31: Chapter 21's GPU particles, copied and narrowed to spray thrown by the sea
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Sea/SprayParticles.cpp
#include "PillowFort/Demos/Sea/SprayParticles.h"

#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

#include <array>
#include <cstddef>

namespace pf::demos::sea {

using namespace vulkan_graphics;
using particles::Particle;
using particles::ParticleAppearance;
using particles::ParticleCounters;
using particles::ParticleIndirect;
using particles::ParticleSimulation;

InitializationResult SprayParticles::Initialize(const VulkanContext& vulkan, VkPipelineCache pipelineCache,
                                                const SceneFormats& formats, VkDescriptorSetLayout frameSetLayout,
                                                VkBuffer requests)
{
    m_vulkan        = vulkan;
    m_pipelineCache = pipelineCache;
    m_formats       = formats;
    m_currentList   = 0;

    // Chapter 21's buffers (its sections 1 and 4), one copy each.
    const struct
    {
        AllocatedBuffer*   buffer;
        VkDeviceSize       size;
        VkBufferUsageFlags usage;
    } buffers[] = {
        { &m_particles,  sizeof(Particle) * CAPACITY,     VK_BUFFER_USAGE_STORAGE_BUFFER_BIT },
        { &m_deadList,   sizeof(uint32_t) * CAPACITY,     VK_BUFFER_USAGE_STORAGE_BUFFER_BIT },
        { &m_aliveLists, sizeof(uint32_t) * CAPACITY * 2, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT },
        { &m_counters,   sizeof(ParticleCounters),
          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT },
        { &m_indirect,   sizeof(ParticleIndirect),
          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT },
    };
    for (const auto& entry : buffers)
    {
        *entry.buffer = createBuffer(m_vulkan, entry.size, entry.usage, false);
        if (entry.buffer->buffer == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating a spray buffer failed.");
        }
    }

    // Chapter 21 section 1's limit check, one buffer higher: the request list makes six storage
    // buffers per shader stage, where Vulkan guarantees four.
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(m_vulkan.physicalDevice, &properties);
    if (properties.limits.maxPerStageDescriptorStorageBuffers < 6)
    {
        return InitializationResult::failure("The spray needs six storage buffers per shader stage.");
    }

    // Chapter 21's set, one binding longer. Bound at set 0 for compute, set 1 for drawing.
    const VkShaderStageFlags computeOnly      = VK_SHADER_STAGE_COMPUTE_BIT;
    const VkShaderStageFlags computeAndVertex = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT;
    std::array<VkDescriptorSetLayoutBinding, 6> bindings{};
    for (uint32_t i = 0; i < bindings.size(); ++i)
    {
        bindings[i] = VkDescriptorSetLayoutBinding{
            .binding         = i,
            .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .descriptorCount = 1,
            .stageFlags      = (i == 0 || i == 2) ? computeAndVertex : computeOnly,
        };
    }
    if (!createDescriptorSets(m_vulkan, bindings, m_setLayout, m_descriptorPool, { &m_set, 1 }))
    {
        return InitializationResult::failure("Creating the spray's descriptor set failed.");
    }
    const VkBuffer named[] = { m_particles.buffer, m_deadList.buffer, m_aliveLists.buffer, m_counters.buffer,
                               m_indirect.buffer, requests };
    std::array<VkDescriptorBufferInfo, std::size(named)> infos{};
    std::array<VkWriteDescriptorSet, std::size(named)>   writes{};
    for (uint32_t i = 0; i < std::size(named); ++i)
    {
        infos[i]  = VkDescriptorBufferInfo{ .buffer = named[i], .offset = 0, .range = VK_WHOLE_SIZE };
        writes[i] = VkWriteDescriptorSet{
            .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet          = m_set,
            .dstBinding      = i,
            .descriptorCount = 1,
            .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .pBufferInfo     = &infos[i],
        };
    }
    vkUpdateDescriptorSets(m_vulkan.device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);

    // Chapter 21 section 2's compute layout, and five passes: three of them Chapter 21's own.
    const VkPushConstantRange pushRange{
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
        .offset     = 0,
        .size       = sizeof(ParticleSimulation),
    };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &m_setLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    VkPipelineLayout createdComputeLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_vulkan.device, &layoutInfo, nullptr, &createdComputeLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the spray's passes.");
    }
    m_computeLayout = createdComputeLayout;
    const struct { VkPipeline* pipeline; const char* shader; } passes[] = {
        { &m_resetPipeline,    "Particles/ParticleReset.comp.spv" },   // Chapter 21's
        { &m_beginPipeline,    "Sea/SprayBegin.comp.spv" },
        { &m_emitPipeline,     "Sea/SprayEmit.comp.spv" },
        { &m_simulatePipeline, "Particles/ParticleSimulate.comp.spv" },   // Chapter 21's
        { &m_endPipeline,      "Particles/ParticleEnd.comp.spv" },     // Chapter 21's
    };
    for (const auto& pass : passes)
    {
        *pass.pipeline = createComputePipeline(m_vulkan.device, m_pipelineCache, pass.shader, m_computeLayout);
        if (*pass.pipeline == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating a spray compute pipeline failed.");
        }
    }

    // Chapter 21 section 5's billboards: set 0 the camera, set 1 the particles, drawn after the
    // scene pass, single-sample, depth tested and not written, premultiplied.
    const VkDescriptorSetLayout drawSetLayouts[] = { frameSetLayout, m_setLayout };
    const VkPushConstantRange drawRange{
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
        .offset     = 0,
        .size       = sizeof(ParticleAppearance),
    };
    const VkPipelineLayoutCreateInfo drawLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 2,
        .pSetLayouts            = drawSetLayouts,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &drawRange,
    };
    VkPipelineLayout createdDrawLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_vulkan.device, &drawLayoutInfo, nullptr, &createdDrawLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the spray's billboards.");
    }
    m_drawLayout = createdDrawLayout;
    const GraphicsPipelineDesc draw{
        .vertexShader   = "Particles/Particle.vert.spv",
        .fragmentShader = "Particles/Particle.frag.spv",
        .colorFormats   = { &m_formats.color, 1 },
        .depthFormat    = m_formats.depth,
        .depthTest      = true,
        .depthWrite     = false,
        .depthCompare   = VK_COMPARE_OP_LESS,
        .blend          = BlendMode::PremultipliedAlpha,
        .layout         = m_drawLayout,
    };
    m_drawPipeline = createGraphicsPipeline(m_vulkan.device, m_pipelineCache, draw);
    if (m_drawPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the spray's billboard pipeline failed.");
    }
    return InitializationResult::success();
}
```

</details>

<details>
<summary><code>RecordSimulation</code>: copy it</summary>

It is your `RecordCompute` from its step 2 to its step 6. Only five of the fifteen push
constants are left. The reset is a parameter now. The barrier at the start of the frame is
missing here, because `SeaObjects` makes one for everything.

```cpp
void SprayParticles::RecordSimulation(VkCommandBuffer commandBuffer, float deltaTime, float drag, bool reset)
{
    const uint32_t current = m_currentList;
    const ParticleSimulation simulation{
        .gravity      = glm::vec4(0.0f, -9.81f, 0.0f, drag),
        .deltaTime    = deltaTime,
        .groundHeight = -1000.0f,
        .currentList  = current,
        .maxParticles = CAPACITY,
    };
    vkCmdPushConstants(commandBuffer, m_computeLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(simulation), &simulation);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_computeLayout, 0, 1, &m_set, 0, nullptr);

    // 2. Reset, when asked: every slot free, both alive lists empty.
    if (reset)
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_resetPipeline);
        vkCmdDispatch(commandBuffer, groupCount(CAPACITY, PARTICLE_GROUP_SIZE), 1, 1);
        computeToComputeBarrier(commandBuffer);
    }

    // 3. Begin: one invocation writes this frame's counts and dispatch sizes.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_beginPipeline);
    vkCmdDispatch(commandBuffer, 1, 1, 1);

    // Its writes are read two ways: as indirect arguments by the dispatches, and
    // as storage by their shaders.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT
                      | VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // 4. Emit, sized by the GPU.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_emitPipeline);
    vkCmdDispatchIndirect(commandBuffer, m_indirect.buffer, offsetof(ParticleIndirect, emit));
    computeToComputeBarrier(commandBuffer);

    // 5. Simulate, sized by the GPU: everything alive, new particles included.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_simulatePipeline);
    vkCmdDispatchIndirect(commandBuffer, m_indirect.buffer, offsetof(ParticleIndirect, simulate));
    computeToComputeBarrier(commandBuffer);

    // 6. End: one invocation turns the survivors' count into the draw's instance count.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_endPipeline);
    vkCmdDispatch(commandBuffer, 1, 1, 1);

    // Read three ways: the draw's arguments, the vertex shader's particles and
    // alive list, and SeaObjects' copy of the counters.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT
                      | VK_PIPELINE_STAGE_2_COPY_BIT,
                  VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT
                      | VK_ACCESS_2_TRANSFER_READ_BIT);

    m_currentList = 1 - current;   // the survivors are in the other list now
}
```

</details>

<details>
<summary><code>Shutdown</code>, and the end of the file: copy it</summary>

```cpp
void SprayParticles::Shutdown()
{
    const VkDevice device = m_vulkan.device;
    if (device == VK_NULL_HANDLE)
    {
        return;   // never initialized: nothing to destroy
    }
    VkPipeline* pipelines[] = { &m_drawPipeline, &m_endPipeline, &m_simulatePipeline, &m_emitPipeline,
                                &m_beginPipeline, &m_resetPipeline };
    for (VkPipeline* pipeline : pipelines)
    {
        vkDestroyPipeline(device, *pipeline, nullptr);
        *pipeline = VK_NULL_HANDLE;
    }
    vkDestroyPipelineLayout(device, m_drawLayout, nullptr);
    vkDestroyPipelineLayout(device, m_computeLayout, nullptr);
    vkDestroyDescriptorPool(device, m_descriptorPool, nullptr);
    vkDestroyDescriptorSetLayout(device, m_setLayout, nullptr);
    AllocatedBuffer* buffers[] = { &m_indirect, &m_counters, &m_aliveLists, &m_deadList, &m_particles };
    for (AllocatedBuffer* buffer : buffers)
    {
        destroyBuffer(m_vulkan, *buffer);
    }
    m_drawLayout = m_computeLayout = VK_NULL_HANDLE;
    m_descriptorPool = VK_NULL_HANDLE;
    m_setLayout      = VK_NULL_HANDLE;
    m_set            = VK_NULL_HANDLE;
}

} // namespace pf::demos::sea
```

</details>

`RecordDraw` is declared and not written yet. That does no harm as long as nobody calls it.

### One drop

`SeaObjects.h` includes `"PillowFort/Demos/Sea/SprayParticles.h"` and
`"Particles/ParticleTypes.h"`, and gets:

```cpp
    // SeaObjects.h, at the end of the class: the list of drops, and what makes them fly
    vulkan_graphics::AllocatedBuffer m_requests;             // the count, then SprayRequest[SPRAY_REQUEST_CAPACITY]
    SprayParticles                   m_spray;                // Chapter 21's system
    particles::ParticleCounters      m_counters{};           // for the panel, two frames old
    uint32_t                         m_frameNumber = 0;      // seeds the random numbers
```

The settings of the spray go into `SeaObjectSettings`, below the threshold:

```cpp
    float sprayRate      = 150.0f;   // section 6: particles a second, per point, per m/s past the threshold
    float sprayLaunch    = 10.0f;    // section 6: launch speed, m/s, per m/s past the threshold
    float sprayDrag      = 0.6f;     // section 6: per second
    float spraySize      = 0.25f;    // section 6: metres across at birth; three times that at the end
    float sprayOpacity   = 0.6f;     // section 6
    glm::vec3 sprayColor { 0.95f, 0.97f, 1.0f };
```

`PackSpray` sends three more numbers. The first two go below `.sprayThreshold`, the third
above `.flags`:

```cpp
        .sprayRate      = m_settings.sprayRate,
        .sprayLaunch    = m_settings.sprayLaunch,
        .frameNumber    = m_frameNumber,
```

In `Initialize`, the particles come after the call of `CreatePipelines`. They want the list,
and that is there by then:

```cpp
    // Section 6: Chapter 21's particles, fed by the request list.
    if (auto result = m_spray.Initialize(m_context.vulkan, m_context.pipelineCache, m_context.formats,
                                         sceneRenderer.FrameSetLayout(), m_requests.buffer);
        !result)
    {
        return result;
    }
```

`Shutdown` begins with

```cpp
    m_spray.Shutdown();
```

and gives back the list, before `m_probes`:

```cpp
    destroyBuffer(m_context.vulkan, m_requests);
```

**The CPU wants another number now.** How many drops are there? For that the two curves have
to go. Take out what was "for now": the flag `VK_BUFFER_USAGE_TRANSFER_SRC_BIT` (it is gone
from the listing above), `m_seen`, the line with `probes[id].w`, and the curves in the
window. What comes back is Chapter 21's counters:

```cpp
// Section 4: what one readback buffer holds: the spray's counters, for the panel (section 6).
struct ObjectReadback
{
    particles::ParticleCounters counters;
};
```

In `ReadResults`, the line that is "for now" becomes `m_counters = latest.counters;`. And
this is `RecordSimulation`, whole:

```cpp
InitializationResult SeaObjects::RecordSimulation(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SeaParameters& sea)
{
    const SprayParameters spray = PackSpray(sea);

    // 1. Return trips. Last frame's compute passes wrote every buffer here; its draw read the spray,
    //    and its copy read the counters out. Chapter 21's barrier, for all of them at once.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT
                      | VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_probeLayout, 0, 1, &m_probeSet, 0, nullptr);
    vkCmdPushConstants(commandBuffer, m_probeLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(spray), &spray);

    // 4. Section 5: where the water comes at the rock fast, spray is asked for. The spray's begin
    //    pass reads the requests next.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_impactPipeline);
    vkCmdDispatch(commandBuffer, groupCount(SPRAY_SAMPLE_COUNT, SPRAY_GROUP_SIZE), 1, 1);
    computeToComputeBarrier(commandBuffer);

    // 5. Section 6: Chapter 21's frame, its emission sized by the requests.
    m_spray.RecordSimulation(commandBuffer, sea.deltaTime, m_settings.sprayDrag, m_reset);

    // 7. Section 6: Chapter 20 section 9's readback, the spray's counters for the panel.
    const VkBufferCopy counterRegion{ .srcOffset = 0, .dstOffset = offsetof(ObjectReadback, counters),
                                      .size = sizeof(particles::ParticleCounters) };
    vkCmdCopyBuffer(commandBuffer, m_spray.CounterBuffer(), m_readback[frameIndex].buffer, 1, &counterRegion);
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    m_readbackPending[frameIndex] = true;

    m_reset = false;
    ++m_frameNumber;
    return InitializationResult::success();
}
```

Step 1 is Chapter 21's way back now: everybody who used one of these buffers in the last
frame is in its first half. Step 5 is all of Chapter 21.

In the window, in place of the slider and the curves:

```cpp
        if (ImGui::Button("Start again"))
        {
            m_reset = true;
        }
        debug_panels::sliderFloat("Threshold (m/s)", &m_settings.sprayThreshold, 0.0f, 5.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::Text("%u particles alive", SprayParticles::CAPACITY - m_counters.deadCount);
        ImGui::Text("%u new this frame", m_counters.emitCount);
```

And who asks? For a start a single point, once in sixty frames. `SprayImpact.comp.glsl`
includes the list,

```glsl
#include "SprayRequests.glsl"   // set 0, binding 5: the requests, section 6
```

and between its steps 2 and 3 goes:

```glsl
    // For now: one drop in every sixtieth frame, straight up, from the water 1.5 m in front of the rock.
    if (id == 24u && spray.frameNumber % 60u == 0u)
    {
        vec2  place  = point.xz + 1.5 * outward.xz;
        float height = seaHeight(place, spray.patchSizes, spray.weights);
        requestCount = 1u;
        requests[0]  = SprayRequest(vec4(place.x, height, place.y, 2.0), vec4(0.0, 10.0, 0.0, 0.0));
    }
```

### Checkpoint 9: somebody counts

Nobody draws the drops yet. But they are counted.

**Predict:** at 60 frames a second there is one new drop in each second, and it lives for
two. How many does the window say are alive?

<details>
<summary>Check your prediction</summary>

Two. (If you have 165 frames a second, there are 2.75 new ones in each second, and five or
six are alive.)

</details>

Run `GenerateProjects.bat`, build and look. "Start again" brings the number to 0, and it comes back.

- It stays at 0: the begin pass does not see the list. Look at binding 5, in both sets.
- It grows for ever: the drops do not get older. Look at `deltaTime`.
- It says about 120: there is a new drop in every frame. Then `frameNumber` does not arrive,
  or *begin* does not set the number of requests back to 0.

### And its picture

Chapter 21 draws its quads in a second rendering scope after the scene pass, over the
finished picture, tested against its depth.

<details>
<summary><code>SprayParticles::RecordDraw</code>: copy it, too</summary>

```cpp
void SprayParticles::RecordDraw(VkCommandBuffer commandBuffer, const RecordContext& frame,
                                const SceneRenderer& sceneRenderer, const ParticleAppearance& appearance) const
{
    const SceneTargets& targets = frame.targets;

    // Chapter 21 section 5's two barriers into a second scope: blend over the color, test against
    // the depth read-only. The depth's source names both of its possible writers.
    transitionImage(commandBuffer, targets.colorImage,
                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                    VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT
                        | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);

    const VkRenderingAttachmentInfo colorAttachment{
        .sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView   = targets.colorView,
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .resolveMode = VK_RESOLVE_MODE_NONE,
        .loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD,
        .storeOp     = VK_ATTACHMENT_STORE_OP_STORE,
    };
    const VkRenderingAttachmentInfo depthAttachment{
        .sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView   = targets.depthView,
        .imageLayout = VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL,
        .resolveMode = VK_RESOLVE_MODE_NONE,
        .loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD,
        .storeOp     = VK_ATTACHMENT_STORE_OP_NONE,
    };
    const VkRenderingInfo renderingInfo{
        .sType                = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .renderArea           = { { 0, 0 }, targets.extent },
        .layerCount           = 1,
        .colorAttachmentCount = 1,
        .pColorAttachments    = &colorAttachment,
        .pDepthAttachment     = &depthAttachment,
    };
    vkCmdBeginRendering(commandBuffer, &renderingInfo);
    const VkViewport viewport{ 0.0f, 0.0f, static_cast<float>(targets.extent.width),
                               static_cast<float>(targets.extent.height), 0.0f, 1.0f };
    const VkRect2D scissor{ { 0, 0 }, targets.extent };
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_drawPipeline);
    sceneRenderer.BindFrameSet(commandBuffer, m_drawLayout, frame.frameIndex);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_drawLayout, 1, 1, &m_set, 0, nullptr);

    // The list simulate filled is the one RecordSimulation flipped to; the pool's size is CAPACITY.
    ParticleAppearance look = appearance;
    look.aliveList    = m_currentList;
    look.maxParticles = CAPACITY;
    vkCmdPushConstants(commandBuffer, m_drawLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(look), &look);
    vkCmdDrawIndirect(commandBuffer, m_indirect.buffer, offsetof(ParticleIndirect, draw), 1, sizeof(VkDrawIndirectCommand));
    vkCmdEndRendering(commandBuffer);

    // Chapter 21's return trip for the depth, back to what the next scene pass expects.
    transitionImage(commandBuffer, targets.depthImage,
                    VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT);
}
```

</details>

`SeaObjects` says how the drops look: white in the light of the sun, like the foam. They
grow to three times their size while they fly, and fade to a third.

```cpp
    // SeaObjects.h, public, after RecordShadowCasters: in SeaDemo::Record, after the scene pass
    void RecordSpray(VkCommandBuffer commandBuffer, const RecordContext& frame, const SeaParameters& sea) const;
```

```cpp
void SeaObjects::RecordSpray(VkCommandBuffer commandBuffer, const RecordContext& frame, const SeaParameters& sea) const
{
    // Section 6: Chapter 21's billboards, white in the sun's units, as the foam is (Chapter 30 section 8).
    const glm::vec3 color = scene::srgbToLinear(m_settings.sprayColor) * glm::vec3(sea.sunIrradiance) / 3.14159265f;
    const particles::ParticleAppearance appearance{
        .startColor = glm::vec4(color, m_settings.sprayOpacity),
        .endColor   = glm::vec4(color, 0.3f * m_settings.sprayOpacity),
        .startSize  = m_settings.spraySize,
        .endSize    = 3.0f * m_settings.spraySize,
    };
    m_spray.RecordDraw(commandBuffer, frame, *m_sceneRenderer, appearance);
}
```

In `SeaDemo::Record`, right after `RecordSurface`:

```cpp
    m_objects.RecordSpray(commandBuffer, frame, PackSurface());   // Chapter 31: over the finished scene
```

### Checkpoint 10: one drop

Build and run. In front of the rock, on the side that is turned to you, a white dot jumps up
from the water, more than 3 m high. It falls back and is gone. Then comes the next one. From
the start it is small. Fly nearer.

Watch where it begins. On a crest it starts high up, and in a trough low down, but always
*on* the water. This is section 3 at work.

If the drop starts in the air or below the surface, look at `height`. If you see it through
the rock from the other side, the depth test is missing.

### A place in the list for everybody

Now every point with a strength above 0 may ask for a drop. **Work it out:** somebody writes
this for it:

```glsl
requests[requestCount] = drop;
requestCount           = requestCount + 1u;
```

Sixty points do it at the same moment. What may be in the list afterwards?

<details>
<summary>Check your answer</summary>

One drop, and the number 1. All sixty have read the same 0. So they all write to the first
place, and then they all write a 1.

</details>

<a id="ch31-a-place-for-each"></a>

### Attempt CH31-a-place-for-each: nobody writes over anybody

Take out the drop that is there for now. At the end of `main`, behind step 3, each point
with a strength above 0 asks for one drop. It is like the one before, straight up with 10
m/s, but it lives for 1.5 s.

- Chapter 20, section 8 has an instruction that reads and adds in one move.
- The list has `SPRAY_REQUEST_CAPACITY` places. Nobody may write behind its end. The
  *number* may go past it, because the begin pass cuts it off.

**Acceptance:** Checkpoint 11.

**Transfer:** soon a point will ask for several drops at once, say five. What does it add,
and which places are its own?

<details>
<summary>Hint 1: the ones that get nothing</summary>

Most points have a strength of 0 or less. Send them home first.

</details>

<details>
<summary>Hint 2: what comes back</summary>

`atomicAdd(requestCount, 1u)` gives you the number *before* you were added. No two points
get the same one.

</details>

<details>
<summary>Hint 3: the full list</summary>

Your place may be 4096 or more. Then you have been counted, but there is no room for you.

</details>

<details>
<summary>Worked solution: a request from each</summary>

```glsl
    // For now: one drop from every point where the water comes fast enough, straight up.
    if (!(strength > 0.0)) { return; }
    uint first = atomicAdd(requestCount, 1u);
    if (first < SPRAY_REQUEST_CAPACITY)
    {
        requests[first] = SprayRequest(vec4(point.x, water.y, point.z, 1.5), vec4(0.0, 10.0, 0.0, 0.0));
    }
```

**The transfer.** It adds 5, and gets back the number of the first place. That one and the
next four are its own, because the point after it starts five further on.

</details>

### Checkpoint 11: a fence

Build and run. When a wave climbs the rock, a ring of drops jumps up around it. The window
counts up to 96 new ones in a frame. At 60 frames a second, about 1,600 are alive on
average.

Some drops come right out of the stone. The rock has corners, and the circle of the points has
none, so about half of the points lie a little inside of it. Their drops are hidden at
first, and then they break out of the face. For spray that is just right.

But this is not spray. It is a fence. **What is wrong with it?** There are three things, and
for the third you need to think of a faster computer.

<details>
<summary>Check your answer</summary>

1. All drops go straight up, and all at the same speed.
2. A weak hit makes as many as a strong one.
3. It is one per *frame*. With twice as many frames in a second there are twice as many drops.

</details>

### Where to, and how fast

**Write it,** for the first fault. In place of your answer goes, for now,

```glsl
    if (!(strength > 0.0)) { return; }
    uint random = seedRandom(id, spray.frameNumber);
    uint count  = 1u;   // for now
```

(with `#include "Random.glsl"` at the top). Then a loop writes `count` drops, each into its
own place:

- **Direction:** up, plus 0.4 times `outward`, plus a push in any direction of up to 0.4 on
  each axis. Then make it 1 long.
- **Speed:** `spray.sprayLaunch` · strength, times a random number between 0.6 and 1.4.
- **Start:** on the water at the point, up to 0.3 m further out.
- **Life:** one to two seconds.

**Work it out first:** half of all hits are weaker than 0.6. "Launch" is 10. How fast do
such drops fly? And how fast at a strength of 3?

<details>
<summary>Check your answer, and the loop</summary>

At 0.6 between 3.6 and 8.4 m/s, at 3 between 18 and 42 m/s.

```glsl
    // 6. A place in the list for each of them. What does not fit in is left out.
    uint first = atomicAdd(requestCount, count);
    for (uint i = 0u; i < count && first + i < SPRAY_REQUEST_CAPACITY; ++i)
    {
        // Up and out from the object, fanned by a random nudge, faster the harder the water hits.
        vec3  nudge     = vec3(randomFloat(random), randomFloat(random), randomFloat(random)) * 2.0 - 1.0;
        vec3  direction = normalize(outward * 0.4 + vec3(0.0, 1.0, 0.0) + 0.4 * nudge);
        float speed     = spray.sprayLaunch * strength * (0.6 + 0.8 * randomFloat(random));
        vec3  start     = vec3(point.x, water.y, point.z) + outward * (0.3 * randomFloat(random));
        float lifetime  = 1.0 + randomFloat(random);
        requests[first + i] = SprayRequest(vec4(start, lifetime), vec4(direction * speed + 0.5 * objectVelocity, 0.0));
    }
```

`objectVelocity` is for the boat of Chapter 32. Its drops fly along with it. A rock does not
move, so this goes into step 1, below `outward`:

```glsl
    vec3 objectVelocity = vec3(0.0);
```

</details>

Build and run. The fence is gone, and small bursts jump up in its place. But a strong hit
still makes no more drops than a weak one.

### How many

A strong hit should make many drops, and a weak one few. And in one second there should be
as many at 60 frames as at 120. Both are the same formula: a rate, times the strength, times
the time of the frame. The rate is 150 drops a second, for each metre a second of strength.

**Work it out:** a point has a strength of 1.3, at 60 frames a second. How many drops does
it want in this frame? And one with a strength of 0.16?

<details>
<summary>Check your answers</summary>

150 · 1.3 / 60 = 3.25, and 150 · 0.16 / 60 = 0.4.

</details>

<a id="ch31-a-quarter-of-a-drop"></a>

### Attempt CH31-a-quarter-of-a-drop: 3.25 drops

There are no quarters of drops. Work out `count` from `wanted`, so that on average as many
drops fly as are wanted. It has to be right for 3.25 and for 0.4, and no point may have to
remember anything from one frame to the next.

**Acceptance:** Checkpoint 12. Its last test is made for this: at a "Rate" of 20 there is
still spray.

**Transfer:** at 120 frames a second, the first point wants 1.625 drops in a frame. Does it
still make as many in a second?

<details>
<summary>Hint 1: try the easy ways</summary>

Rounding down: 0.4 becomes 0, in each frame, for ever. Rounding to the nearest: 0.4 still
becomes 0, but 0.6 becomes 1, and that is two thirds too much.

</details>

<details>
<summary>Hint 2: ten frames</summary>

In ten frames, 0.4 should make four drops. In which of the ten does not matter.

</details>

<details>
<summary>Hint 3: a die</summary>

`randomFloat(random)` is between 0 and 1. How often is it smaller than 0.4?

</details>

<details>
<summary>Worked solution: step 5</summary>

Take the whole number, and add one more as often as the rest is large. For 3.25 that is 3,
and in a quarter of all frames 4: on average 3 · 0.75 + 4 · 0.25 = 3.25.

```glsl
    // 5. Section 6: only past the threshold does the water throw spray. How many particles: the rate
    //    times the strength times the step. The fraction left over becomes one more particle as often
    //    as it is large, so the average comes out right.
    if (!(strength > 0.0)) { return; }   // this way round, NaN goes home as well
    uint  random = seedRandom(id, spray.frameNumber);
    float wanted = spray.sprayRate * strength * spray.deltaTime;
    if (isnan(wanted) || isinf(wanted) || wanted < 0.0) { return; }
    float rounding = randomFloat(random);
    uint count = wanted >= float(SPRAY_REQUEST_CAPACITY) ? SPRAY_REQUEST_CAPACITY
               : uint(wanted) + (rounding < fract(wanted) ? 1u : 0u);
```

It takes the place of the three lines from `if (!(strength > 0.0))` to `uint count`. The rest
of it is caution. If a number becomes infinite or is not a number any more, turning it into a
`uint` may give anything, so it is sent home first. And no point asks for more than the whole
list holds. So all 96 together add at most 96 · 4096 = 393,216, and `requestCount` can never
run over and begin at 0 again. `SprayTypes.h` can check that, in its `#ifdef __cplusplus`,
above the namespace:

```c
    static_assert(SPRAY_REQUEST_CAPACITY <= (1u << 24), "The float request bound must be exact.");
    static_assert(1ull * SPRAY_SAMPLE_COUNT * SPRAY_REQUEST_CAPACITY < (1ull << 32), "Spray reservations could wrap.");
```

**The transfer.** Yes. 1.625 · 120 = 195, and 3.25 · 60 = 195.

</details>

### The window

All settings get a slider. This is `Update` now:

```cpp
void SeaObjects::Update()
{
    ImGui::SetNextWindowPos(debug_panels::uiPosition(360.0f, 275.0f), ImGuiCond_FirstUseEver);   // under "Sea preview"
    ImGui::SetNextWindowCollapsed(true, ImGuiCond_FirstUseEver);              // a title bar until clicked
    debug_panels::stopNextWindowAtScreenBottom();                              // open, taller than the room left
    if (ImGui::Begin("Rock and boat"))
    {
        if (ImGui::Button("Start again"))
        {
            m_reset = true;
        }

        ImGui::SeparatorText("Spray (sections 5 and 6)");
        debug_panels::sliderFloat("Threshold (m/s)", &m_settings.sprayThreshold, 0.0f, 5.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        debug_panels::sliderFloat("Rate", &m_settings.sprayRate, 0.0f, 1000.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp);
        debug_panels::sliderFloat("Launch", &m_settings.sprayLaunch, 0.0f, 20.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        debug_panels::sliderFloat("Drag", &m_settings.sprayDrag, 0.0f, 4.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        debug_panels::sliderFloat("Size (m)", &m_settings.spraySize, 0.05f, 1.0f);
        debug_panels::sliderFloat("Opacity", &m_settings.sprayOpacity, 0.0f, 1.0f);
        debug_panels::colorEdit3("Spray", &m_settings.sprayColor.x);
        ImGui::Text("%u particles alive", SprayParticles::CAPACITY - m_counters.deadCount);
        ImGui::Text("%u new this frame", m_counters.emitCount);
    }
    ImGui::End();
}
```

<a id="spray-breaking-checkpoint"></a>

### Checkpoint 12: spray

Build and run. When a wave hits the rock, white spray bursts up along it and falls back. The
big waves throw thousands of drops, and in the first half minute there are up to 13,000 at
once. Most of them stay below 6 m, and the highest of a burst fly past 20 m. From the start
you see them in front of the dark side of the rock. The far side sprays as well: you know
why.

- **Threshold** at 3: small bursts, now and then. At 5, next to nothing.
- **Launch** at 4. **Predict:** how high does the spray fly now, compared with before?
- **Rate** at 20: the spray is thin, but it is there, and weak hits still make a drop now
  and then. If you round down in place of throwing a die, almost all of it is gone: 8 drops
  a second are left of 280.

<details>
<summary>Check your prediction</summary>

About a quarter as high. With 0.4 of the speed a drop comes 0.4² = 0.16 as high, if there is
no air. But the air takes more from the fast drops than from the slow ones, so the
difference is smaller.

</details>

One thing is left. Where a wave has hit the rock, the water is as dark as before. Behind a
wave that breaks it should be white, and for a while. That is Part 3.

---

Next in this chapter: [Part 3 — Foam that stays](SprayTheFoamThatStays.md).
