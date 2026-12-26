# 54 — Shaping a Particle Effect, page 2: a look over a lifetime

**Chapter 54's pages:** [1. Part 1 — Where and when particles start](54-Shaping-A-Particle-Effect.md) · **2. Part 2 — A look over a lifetime**.

Your particles are born where you want and when you want. But they all look alike: an orange dot
that gets redder and smaller. On this page they become a flame, and sparks that begin white-hot.

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 10, in section 5 | Curves, on the CPU | 92 checks, and no window |
| 11, in section 5 | An image for them | Nothing new, and no word from validation |
| 12, in section 5 | A vertex shader that reads it | The first look out of an image |
| 13, in section 5 | Two looks | A flame, and a firework with a fault |
| 14, end of section 5 | Sliders for the curves | A flame that changes under your hand |
| 15, end of section 6 | A copy that nobody waits for | The same, and a mistake that validation can see |

What you need is in the [header of page 1](54-Shaping-A-Particle-Effect.md), and so is how to read
the places. Your program is the one of checkpoint 9.

# Part 2 — A look over a lifetime (sections 5–7)

## 5. Curves baked into an image

Start `firework` once more, and **look at a single spark**. It is orange when the shell bursts, and
a little redder when it goes out. A real one is white-hot for a moment, then gold, then red.

Chapter 21 knows one color for the birth and one for the end, and two sizes. "First white, then
gold" cannot be said with two ends, and neither can "first larger, then smaller".

A **curve** can say it: a few **keys**, each a value at one moment of the life, with straight lines
between them. (0 is the birth, 1 is the end.) A particle gets three of them: one for its color,
one for its size in metres, and one for its **glow**. The color is multiplied by the glow, which
may be more than 1.

In every frame the vertex shader needs these values for each particle. It could get the keys in a
buffer and walk along them. For one effect with a few keys that is as good. This chapter goes
another way. The CPU works out the curves at 256 moments and writes them into an image, 256
texels wide and one high. This is called **baking**. Then the shader asks a sampler, which blends
between two texels anyway. That is one read, however many keys there are. A test can look at the
very table that the shader gets. And a second effect would only be a second row of the image.

> **Jump:** until now a curve was a line in a shader. From here on it is data in an image. Keep
> three things apart. The **keys** are on the CPU, and you move them. The **table** is baked out of
> them, 256 values long. The **ramp** is the table as an image on the graphics card.

<a id="ch54-curves-as-data"></a>

### Attempt CH54-curves-as-data: a life in, a color, a glow and a size out

The CPU writes the table, and the vertex shader reads it. So the two must agree where in the
image a moment of a life is. Write two functions for both languages. (`float(x)` makes a float of
a number in both.)

- `float particleRampLife(int texel)`: the moment that this texel holds. The first key and the last
  one must come out exactly as you set them.
- `float particleRampU(float life)`: the coordinate *u* at which the shader reads this moment.

*u* is 0 at the left edge of the image and 1 at its right edge. And the value of a texel sits in
its middle. **Predict** first: the simplest answer for the second function is `u = life`. What is
wrong with it?

**Acceptance:** `particleRampU(particleRampLife(i))` is the middle of texel *i*, for all 256 of
them. Checkpoint 10 tries them all.

**Transfer:** a texel holds color × glow. Between two texels the sampler blends in a straight line.
But the product of two straight lines is no straight line. Where between the two is the error
largest? And how large is it, if the color changes by Δc from one texel to the next, and the glow
by Δg?

<details>
<summary>Hint 1: four texels</summary>

Draw an image that is four texels wide. The middle of the first is at *u* = 1/8, and the middle of
the last is at 7/8. Which moments of a life should stand there?

</details>

<details>
<summary>Hint 2: from a life to a texel</summary>

Texel 0 holds the birth, and texel 255 the end. How many steps are there from the one to the
other? So how many texels is the moment *L* away from the first?

</details>

<details>
<summary>Hint 3: from a texel to u</summary>

The middle of texel *i* is at (*i* + 0.5) / 256.

</details>

<details>
<summary>Worked solution: the middle of a texel</summary>

Texel *i* holds the moment *i* / 255. With *i* / 256 the last texel would be at 0.996, and the last
key would never come out. So the moment *L* is 255 · *L* texels away from the first middle, and
u = (255 · *L* + 0.5) / 256.

`u = life` reads at the place 256 · *L* − 0.5. That is right only in the middle of a life. Before
it, and after it, the shader reads up to half a texel beside the right place. No eye would see it.
But a test does, and it costs nothing to do it right.

Both stand in one header, so that they cannot drift apart. It is a new file,
`Shaders/Particles/ParticleRampMath.h`:

```cpp
/* Chapter 54. Where a particle's life lands in the baked look ramp. One header
   for C++ and GLSL, like EmitterShapes.h: the bake and the vertex shader use
   its two mappings, and the CPU test checks that particleRampU(particleRampLife(i))
   is texel i's centre. */
#ifndef PF_PARTICLE_RAMP_MATH_H
#define PF_PARTICLE_RAMP_MATH_H

/* The ramp is one row, PARTICLE_RAMP_WIDTH texels across. A texel holds
   linear rgb x glow, then the size in metres. The row's centre is v = 0.5. */
#define PARTICLE_RAMP_WIDTH 256

#ifdef __cplusplus
namespace pf::demos::particles {
#define PF_RAMP_FUNCTION inline
#else
#define PF_RAMP_FUNCTION
#endif

/* The life that texel i holds: the bake writes it. */
PF_RAMP_FUNCTION float particleRampLife(int texel)
{
    return float(texel) / float(PARTICLE_RAMP_WIDTH - 1);
}

/* Texel i holds life i / (WIDTH - 1), and a texel's centre is at (i + 0.5) / WIDTH.
   So life 0 reads the first texel's centre and life 1 the last one's, with no
   blend toward the clamped edge: the end keys come out exactly. */
PF_RAMP_FUNCTION float particleRampU(float life)
{
    return (life * float(PARTICLE_RAMP_WIDTH - 1) + 0.5f) / float(PARTICLE_RAMP_WIDTH);
}

#undef PF_RAMP_FUNCTION
#ifdef __cplusplus
}
#endif
#endif
```

**The transfer.** Halfway between the two, and there it is Δc · Δg / 4. For the firework of this
chapter that is 0.00003 at most. With twice as many texels it would be a quarter of that. (A key
that stands between two texels costs more, because its corner is cut off: 0.0065 in the same
firework. More texels help there, too.)

</details>

### Keys, and what lies between them

**Work it out** first:

1. Two keys stand at the same moment, 0.5. One says 1, and the next says 4. What should the curve
   give there?
2. The color keys are sRGB, as the color editor shows them. What is the middle between black and
   white? Do you blend first, and turn the result into light? Or do you turn both into light, and
   blend then?

<details>
<summary>Check your answers</summary>

1. The later one, 4. That is how you make a hard step. (The image makes a slope of it, one texel
   wide. In a life of 1.4 seconds that is 5.5 ms.)
2. Light first. The middle between 0 and 1 is then 0.5 of the light, which a screen shows as 188.
   If you blend first, it is 128 on the screen, and only 0.21 of the light. That is too dark.
   Chapter 21 does it in this order, too.

</details>

`ParticleCurves.h` is a new file in `Source/PillowFort/Demos/Particles/`, in three pieces. First the
limits. The comment says why a glow ends at 4:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 54: a particle's look over its life as keys - color, glow and size - and the ramp they bake to
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Particles/ParticleCurves.h
#pragma once

#include "Particles/ParticleRampMath.h"

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <initializer_list>
#include <string>

namespace pf::demos::particles {

constexpr int MAX_LOOK_KEYS = 8;

// The largest value a curve may hold. Validate and the panel's sliders share them. One fragment adds
// at most 4 x the colour, so about 16,000 full-glow particles must land on one pixel before the half-float
// scene target (largest value 65,504) overflows. The presets stay far below that; a burst of
// thousands at Speed 0 does not.
constexpr float MAX_PARTICLE_SIZE = 2.0f;   // metres
constexpr float MAX_PARTICLE_GLOW = 4.0f;   // times the color
```

then a key, and a curve of up to eight keys. (`operator==` lets the program ask whether you have
moved something.)

```cpp
// A value at a point in a particle's life: 0 at birth, 1 at the end.
struct CurveKey
{
    float life  = 0.0f;
    float value = 0.0f;
    bool operator==(const CurveKey&) const = default;
};

// Up to eight keys, sorted by life. A repeated life is a hard step.
struct ParticleCurve
{
    std::array<CurveKey, MAX_LOOK_KEYS> keys{};
    int                                 count = 0;

    ParticleCurve() = default;
    ParticleCurve(std::initializer_list<CurveKey> list);   // more than eight is a programmer mistake
    bool operator==(const ParticleCurve&) const = default;
};

// A color at a point in a particle's life, sRGB as the color editor shows it.
struct GradientKey
{
    float     life  = 0.0f;
    glm::vec3 color = glm::vec3(1.0f);
    bool operator==(const GradientKey&) const = default;
};

struct ParticleGradient
{
    std::array<GradientKey, MAX_LOOK_KEYS> keys{};
    int                                    count = 0;

    ParticleGradient() = default;
    ParticleGradient(std::initializer_list<GradientKey> list);
    bool operator==(const ParticleGradient&) const = default;
};
```

and the whole look, with four functions that work on it:

```cpp
// Everything the effect's draw reads from a particle's age. Glow multiplies the color; it may exceed 1,
// and the tone curve (Chapter 16) takes it from there.
struct ParticleLook
{
    ParticleGradient color = { { 0.0f, glm::vec3(1.0f) }, { 1.0f, glm::vec3(1.0f) } };
    ParticleCurve    size  = { { 0.0f, 0.1f }, { 1.0f, 0.1f } };
    ParticleCurve    glow  = { { 0.0f, 1.0f }, { 1.0f, 1.0f } };
    bool operator==(const ParticleLook&) const = default;
};

// The value at `life`: the first key's before it, the last key's after it, a straight line between.
float Evaluate(const ParticleCurve& curve, float life);

// Linear rgb. The keys are sRGB; they are linearized before they are blended, as Chapter 21 blended
// linear colors.
glm::vec3 Evaluate(const ParticleGradient& gradient, float life);

// Why this look cannot be baked, or an empty string.
std::string Validate(const ParticleLook& look);

// The ramp as the GPU reads it: one row of PARTICLE_RAMP_WIDTH texels, four half floats each. rgb is
// linear color times glow, a is size in metres. The look must pass Validate.
using ParticleRampTable = std::array<uint16_t, PARTICLE_RAMP_WIDTH * 4>;
ParticleRampTable Bake(const ParticleLook& look);

} // namespace pf::demos::particles
```

`ParticleCurves.cpp` has four pieces. The constructors, and the search for the two keys on both
sides of a moment:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 54: a particle's look over its life as keys - color, size and glow - and the ramp they bake to
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Particles/ParticleCurves.cpp
#include "PillowFort/Demos/Particles/ParticleCurves.h"

#include "PillowFort/Scene/ColorSpace.h"

#include <glm/gtc/packing.hpp>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <format>

namespace pf::demos::particles {

// File scope. More than eight keys is a programmer mistake.
template <class Key>
static int copyKeys(std::initializer_list<Key> list, std::array<Key, MAX_LOOK_KEYS>& keys)
{
    assert(list.size() <= keys.size());
    const int count = static_cast<int>(std::min(list.size(), keys.size()));
    std::copy_n(list.begin(), count, keys.begin());
    return count;
}

ParticleCurve::ParticleCurve(std::initializer_list<CurveKey> list) : count(copyKeys(list, keys)) {}

ParticleGradient::ParticleGradient(std::initializer_list<GradientKey> list) : count(copyKeys(list, keys)) {}

// File scope. Where `life` falls among sorted keys: the two keys around it, and how far along
// the line between them. A repeated life leaves a gap of no width, which `life` is never
// inside, so at and after a step the later key rules: a hard step.
namespace {
struct Segment
{
    int   from;
    int   to;
    float along;   // 0 at `from`, 1 at `to`
};
} // namespace

template <class Key>
static Segment findSegment(const std::array<Key, MAX_LOOK_KEYS>& keys, int count, float life)
{
    int next = 0;   // the first key past `life`
    while (next < count && keys[next].life <= life) { ++next; }
    if (next == 0)     { return { 0, 0, 0.0f }; }                    // before the first key
    if (next == count) { return { count - 1, count - 1, 0.0f }; }    // after the last
    const float span = keys[next].life - keys[next - 1].life;        // positive: keys[next] is past `life`
    return { next - 1, next, (life - keys[next - 1].life) / span };
}
```

the value at that moment, for a number and for a color:

```cpp
float Evaluate(const ParticleCurve& curve, float life)
{
    const Segment segment = findSegment(curve.keys, curve.count, life);
    return glm::mix(curve.keys[segment.from].value, curve.keys[segment.to].value, segment.along);
}

glm::vec3 Evaluate(const ParticleGradient& gradient, float life)
{
    const Segment segment = findSegment(gradient.keys, gradient.count, life);
    return glm::mix(scene::srgbToLinear(gradient.keys[segment.from].color),
                    scene::srgbToLinear(gradient.keys[segment.to].color), segment.along);
}
```

a check. It says in a sentence what is wrong with a look, or nothing. Presets are typed by hand,
and so they can be wrong:

```cpp
// File scope. Between one and eight keys, each life in [0, 1], none earlier than the one before.
template <class Key>
static std::string keysProblem(const char* name, const std::array<Key, MAX_LOOK_KEYS>& keys, int count)
{
    if (count < 1 || count > MAX_LOOK_KEYS)
    {
        return std::format("The particle {} needs between 1 and {} keys.", name, MAX_LOOK_KEYS);
    }
    for (int i = 0; i < count; ++i)
    {
        if (!std::isfinite(keys[i].life) || keys[i].life < 0.0f || keys[i].life > 1.0f)
        {
            return std::format("The particle {} keys must lie at lives in [0, 1].", name);
        }
        if (i > 0 && keys[i].life < keys[i - 1].life)
        {
            return std::format("The particle {} keys must be sorted by life.", name);
        }
    }
    return {};
}

// File scope. A curve whose values are finite, not negative and at most `maxValue`: the panel's ranges.
static std::string curveProblem(const char* name, const ParticleCurve& curve, float maxValue)
{
    if (std::string problem = keysProblem(name, curve.keys, curve.count); !problem.empty()) { return problem; }
    for (int i = 0; i < curve.count; ++i)
    {
        if (!std::isfinite(curve.keys[i].value) || curve.keys[i].value < 0.0f || curve.keys[i].value > maxValue)
        {
            return std::format("The particle {} values must be finite, from 0 to {}.", name, maxValue);
        }
    }
    return {};
}

std::string Validate(const ParticleLook& look)
{
    if (std::string problem = keysProblem("color gradient", look.color.keys, look.color.count); !problem.empty())
    {
        return problem;
    }
    for (int i = 0; i < look.color.count; ++i)
    {
        const glm::vec3& color = look.color.keys[i].color;
        if (!std::isfinite(color.r) || !std::isfinite(color.g) || !std::isfinite(color.b)
            || glm::any(glm::lessThan(color, glm::vec3(0.0f))) || glm::any(glm::greaterThan(color, glm::vec3(1.0f))))
        {
            return "The particle color keys must be finite colors in [0, 1].";
        }
    }
    if (std::string problem = curveProblem("size curve", look.size, MAX_PARTICLE_SIZE); !problem.empty()) { return problem; }
    return curveProblem("glow curve", look.glow, MAX_PARTICLE_GLOW);
}
```

and the table. Each texel gets what the curves say at its moment, as four numbers of 16 bits:

```cpp
ParticleRampTable Bake(const ParticleLook& look)
{
    assert(Validate(look).empty());   // the panel keeps every key in range: a failure is a caller's mistake, such as a bad preset
    ParticleRampTable table{};
    for (int i = 0; i < PARTICLE_RAMP_WIDTH; ++i)
    {
        const float     life  = particleRampLife(i);
        const glm::vec3 color = Evaluate(look.color, life) * Evaluate(look.glow, life);   // HDR: may exceed 1
        const float     size  = Evaluate(look.size, life);
        const float     texel[4] = { color.r, color.g, color.b, size };
        for (int channel = 0; channel < 4; ++channel)
        {
            table[i * 4 + channel] = glm::packHalf1x16(texel[channel]);
        }
    }
    return table;
}

} // namespace pf::demos::particles
```

### Checkpoint 10: 92 checks, and no window

All arithmetic of this chapter is there now: the shapes, the clock and the curves. A supplied test
tries it without a graphics card. The day before this chapter it did not exist yet, so fetch it:

```powershell
git restore --source reference-main -- Tests/TutorialHarness/ParticleEffectTests.cpp
```

(A branch that you made from `start` has it already.) Its project goes into `premake5.lua`, inside
`if _OPTIONS["tutorial-tests"] then`. Make it a block of its own below the project
`TutorialGrassWindTests`:

```lua
    project "TutorialParticleEffectTests"   -- Chapter 54: shapes, the clock, the prewarm and the curves, on the CPU
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/ParticleEffectTests.cpp" }
        links { "PillowFortEngine", "GLFW", "ImGui", "TinyUSDZ" }
```

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 /t:TutorialParticleEffectTests
if ($LASTEXITCODE -ne 0) { throw 'The acceptance test build failed.' }
& .\Build\Artifacts\Debug\TutorialParticleEffectTests\TutorialParticleEffectTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialParticleEffectTests failed.' }
```

It prints a line with `PASS:` for each check, then `92 checks.`, and a last `PASS:` for all of them
together. A line with `FAIL:` says in words what is not right.

<details>
<summary>Break it on purpose</summary>

Each of these changes makes the named check fail. Change the line, build and run the test, and put
it back.

| Break this | In | To | The check that fails |
| --- | --- | --- | --- |
| `float r   = radius * sqrt(u0);` | `EmitterShapes.h` | `float r   = radius * u0;` | `disc: 25 % +- 1 % of the points lie within R/2 (area grows as r squared)` |
| `crossings(start, burst.time, duration, settings.looping)` | `EmissionSchedule.cpp` | `crossings(start - 1e-9, burst.time, duration, settings.looping)` | `burst on a step boundary (0.5 s, steps of 0.25 s): fires once per loop, in the step it ends` |
| `const double whole  = std::floor(wanted);` | `EmissionSchedule.cpp` | `const double whole  = std::round(wanted);` | `no bursts: births and carry equal Chapter 21's floor-and-carry bit for bit over 300000 random steps` |
| ` * Evaluate(look.glow, life);` | `ParticleCurves.cpp` | `;` | `bake: texel 0 is the first key's colour x glow, then its size, bit for bit as half floats` |
| `float(texel) / float(PARTICLE_RAMP_WIDTH - 1)` | `ParticleRampMath.h` | `float(texel) / float(PARTICLE_RAMP_WIDTH)` | `ramp: particleRampU(particleRampLife(i)) lands on texel i's centre for all 256 texels` |
| `keys[next].life <= life` | `ParticleCurves.cpp` | `keys[next].life < life` | `Evaluate: at a repeated life the later key wins (a hard step)` |

The prewarm is checked with the test's own arithmetic, and not with your `RecordCompute`.

</details>

### An image for the table

`ParticleRamp` owns the image, its sampler and a descriptor set, and it brings a table into the
image. Both of its files are new. The header:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 54: the look ramp's image, sampler and descriptor set, rewritten inside the frame when a curve is edited
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Particles/ParticleRamp.h
#pragma once

#include "PillowFort/Demos/Particles/ParticleCurves.h"
#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include <array>
#include <cstdint>

namespace pf::demos::particles {

// Owns the one image the curves look's vertex shader samples, and set 2 that binds it. It holds
// no opinion about which table is in it: the caller says when to copy a new one.
// Constructing it touches no GPU; Create does.
class ParticleRamp
{
public:
    InitializationResult Create(const vulkan_graphics::VulkanContext& context);   // section 5
    // An upload through immediateSubmit: Setup's and each edit's; the CPU waits.
    InitializationResult Upload(const ParticleRampTable& table);   // section 5
    void                 Destroy();

    VkDescriptorSetLayout SetLayout() const { return m_setLayout; }
    VkDescriptorSet       Set() const { return m_set; }

private:
    void RecordCopyCommands(VkCommandBuffer commandBuffer, VkBuffer source);   // the two barriers and the copy

    vulkan_graphics::VulkanContext   m_vulkan;
    vulkan_graphics::AllocatedImage  m_ramp;
    VkSampler                        m_sampler        = VK_NULL_HANDLE;
    VkDescriptorSetLayout            m_setLayout      = VK_NULL_HANDLE;
    VkDescriptorPool                 m_descriptorPool = VK_NULL_HANDLE;
    VkDescriptorSet                  m_set            = VK_NULL_HANDLE;
};

} // namespace pf::demos::particles
```

`ParticleRamp.cpp` begins with the format. A color times a glow can be more than 1, so 8 bits are
not enough:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 54: the look ramp's image, sampler and descriptor set, rewritten inside the frame when a curve is edited
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Particles/ParticleRamp.cpp
#include "PillowFort/Demos/Particles/ParticleRamp.h"

#include "PillowFort/VulkanGraphics/VulkanBarriers.h"

#include <cstring>

namespace pf::demos::particles {

using namespace vulkan_graphics;

// Four half floats a texel: linear color times glow is HDR and can pass 1, and size in metres
// needs a range. This format's linear filtering is mandatory for sampled images.
static constexpr VkFormat RAMP_FORMAT = VK_FORMAT_R16G16B16A16_SFLOAT;
```

`Create` makes the image, its view, and a sampler that blends and stops at the edges:

```cpp
InitializationResult ParticleRamp::Create(const VulkanContext& context)
{
    m_vulkan = context;

    // The image: written by a copy, read by the vertex shader.
    const VkImageCreateInfo imageInfo{
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = RAMP_FORMAT,
        .extent        = { PARTICLE_RAMP_WIDTH, 1, 1 },
        .mipLevels     = 1,
        .arrayLayers   = 1,
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocationInfo{ .usage = VMA_MEMORY_USAGE_AUTO };
    if (vmaCreateImage(m_vulkan.allocator, &imageInfo, &allocationInfo,
                       &m_ramp.image, &m_ramp.allocation, nullptr) != VK_SUCCESS)
    {
        return InitializationResult::failure("Creating the particle look ramp failed.");
    }
    const VkImageViewCreateInfo viewInfo{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image            = m_ramp.image,
        .viewType         = VK_IMAGE_VIEW_TYPE_2D,
        .format           = RAMP_FORMAT,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
    };
    VkImageView createdView = VK_NULL_HANDLE;
    if (vkCreateImageView(m_vulkan.device, &viewInfo, nullptr, &createdView) != VK_SUCCESS)
    {
        return InitializationResult::failure("Creating the particle look ramp's view failed.");
    }
    m_ramp.view = createdView;

    // Linear between texels, clamped at the ends, one level: the shader names level 0 anyway.
    const VkSamplerCreateInfo samplerInfo{
        .sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter    = VK_FILTER_LINEAR,
        .minFilter    = VK_FILTER_LINEAR,
        .mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .minLod       = 0.0f,
        .maxLod       = 0.0f,
    };
    VkSampler createdSampler = VK_NULL_HANDLE;
    if (vkCreateSampler(m_vulkan.device, &samplerInfo, nullptr, &createdSampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("Creating the particle look ramp's sampler failed.");
    }
    m_sampler = createdSampler;
```

After an empty line it goes on with set 2, for the vertex shader. The set is written once, because
the view never changes:

```cpp
    // Set 2, read by the vertex shader only. Chapter 20 section 4's helper makes the layout, the pool and the set.
    const VkDescriptorSetLayoutBinding binding{ .binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                                                .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_VERTEX_BIT };
    if (!createDescriptorSets(m_vulkan, { &binding, 1 }, m_setLayout, m_descriptorPool, { &m_set, 1 }))
    {
        return InitializationResult::failure("Creating the particle look descriptor set failed.");
    }
    const VkDescriptorImageInfo imageDescriptor{
        .sampler     = m_sampler,
        .imageView   = m_ramp.view,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };
    const VkWriteDescriptorSet write{
        .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet          = m_set,
        .dstBinding      = 0,
        .descriptorCount = 1,
        .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .pImageInfo      = &imageDescriptor,
    };
    vkUpdateDescriptorSets(m_vulkan.device, 1, &write, 0, nullptr);
    return InitializationResult::success();
}
```

**Work it out** with Chapter 4's three questions. You have moved a key, and a new table is to be
copied into the image. The last frame may still be drawing with the old one.

1. Before the copy: who has used the image last, and does its content still matter?
2. After the copy: who reads it next?

<details>
<summary>Check your answers</summary>

| Barrier | What came before | What comes after | Layout |
| --- | --- | --- | --- |
| Before the copy | `VERTEX_SHADER`, `NONE`: the last frame has *read* it, and a read leaves nothing to make visible | `COPY`, `TRANSFER_WRITE` | `UNDEFINED`, because every texel is written anew, to `TRANSFER_DST_OPTIMAL` |
| After the copy | `COPY`, `TRANSFER_WRITE` | `VERTEX_SHADER`, `SHADER_SAMPLED_READ` | `TRANSFER_DST_OPTIMAL` to `SHADER_READ_ONLY_OPTIMAL` |

The second is Chapter 15's, with the vertex shader where the fragment shader was. The first has more
to do than there, because this image has readers already.
[Chapter 4's list](04-Commands-And-Synchronization.md#geometry-and-textures) has both.

</details>

```cpp
// The rewrite: the copy waits for the vertex shaders that may still be reading the old table, and
// the vertex shaders that follow wait for the copy. Chapter 04's two barrier rows, with the copy as
// the writer and the vertex stage as the reader.
void ParticleRamp::RecordCopyCommands(VkCommandBuffer commandBuffer, VkBuffer source)
{
    // Write after read: no access to make visible, only the reads to finish. The old layout
    // can be UNDEFINED because every texel is rewritten.
    transitionImage(commandBuffer, m_ramp.image,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);

    const VkBufferImageCopy region{
        .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
        .imageExtent      = { PARTICLE_RAMP_WIDTH, 1, 1 },
    };
    vkCmdCopyBufferToImage(commandBuffer, source, m_ramp.image,
                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    // Read after write: the copy's data, to the vertex shaders that sample it next.
    transitionImage(commandBuffer, m_ramp.image,
                    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
}
```

`Upload` is Chapter 15's as well: a staging buffer for this one time, `immediateSubmit`, and the CPU
waits until the copy is done. So the buffer can go right after it:

```cpp
// Chapter 15's upload: a throwaway staging buffer and a submission of its own that the CPU waits for.
InitializationResult ParticleRamp::Upload(const ParticleRampTable& table)
{
    AllocatedBuffer staging = createBuffer(m_vulkan, sizeof(table), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
    if (staging.buffer == VK_NULL_HANDLE || staging.mapped == nullptr)
    {
        destroyBuffer(m_vulkan, staging);
        return InitializationResult::failure("Creating the particle look staging buffer failed.");
    }
    std::memcpy(staging.mapped, table.data(), sizeof(table));
    if (vmaFlushAllocation(m_vulkan.allocator, staging.allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        destroyBuffer(m_vulkan, staging);
        return InitializationResult::failure("Flushing the particle look staging buffer failed.");
    }

    const InitializationResult uploaded = immediateSubmit(m_vulkan, [&](VkCommandBuffer commandBuffer) {
        RecordCopyCommands(commandBuffer, staging.buffer);
    });
    destroyBuffer(m_vulkan, staging);   // immediateSubmit waited: the copy is done
    return uploaded;
}
```

And `Destroy` gives everything back. If `Create` has never run, it does nothing:

```cpp
void ParticleRamp::Destroy()
{
    if (m_vulkan.device == VK_NULL_HANDLE) { return; }   // Create never ran: nothing to free
    vkDestroyDescriptorPool(m_vulkan.device, m_descriptorPool, nullptr);   // frees the set
    vkDestroyDescriptorSetLayout(m_vulkan.device, m_setLayout, nullptr);
    vkDestroySampler(m_vulkan.device, m_sampler, nullptr);
    destroyImage(m_vulkan, m_ramp);
    m_descriptorPool = VK_NULL_HANDLE;
    m_setLayout      = VK_NULL_HANDLE;
    m_set            = VK_NULL_HANDLE;
    m_sampler        = VK_NULL_HANDLE;
}

} // namespace pf::demos::particles
```

**The demo gets a ramp.** In `ParticlesDemo.h`, below the include of `EmissionSchedule.h`:

```cpp
#include "PillowFort/Demos/Particles/ParticleCurves.h"
#include "PillowFort/Demos/Particles/ParticleRamp.h"
```

in the settings, as a block of its own above `// Pool`:

```cpp
    // Curves (Chapter 54): what LOOK_CURVES draws; the ramp bakes it
    ParticleLook curves;
```

below the declaration of `CreateTimestamps`:

```cpp
    void                 BakeLook(const ParticleLook& look);   // Chapter 54: bake the look into the next table
```

below the member `m_drawPipelines`:

```cpp
    VkPipelineLayout          m_curvesLayout   = VK_NULL_HANDLE;   // Chapter 54: m_drawLayout plus set 2
    VkPipeline                m_curvesPipeline = VK_NULL_HANDLE;   // Chapter 54: the ramp's look, drawn additively
    ParticleRamp              m_ramp;                       // Chapter 54: the ramp's image and set 2
```

and as a block of its own below the member `m_schedule`, at the end of the class.
`generation` counts how often the program has baked, and `copied` is the one that the image
has. If the two differ, there is something to do:

```cpp
    // Chapter 54: the curves, baked for the ramp. Update bakes; Record copies a new bake into the image.
    struct RampBake
    {
        ParticleLook      checked;                    // the curves last baked
        ParticleRampTable table{};                    // that bake
        uint64_t          generation = 0;             // counts the bakes
        uint64_t          copied     = 0;             // the bake the image holds
    };
    RampBake m_bake;
```

In `ParticlesDemo.cpp`, `Setup` makes it, above the line with `CreateDrawPipelines`:

```cpp
    if (auto result = m_ramp.Create(m_vulkan); !result)  { return result; }   // Chapter 54
```

and fills it, as a block of its own below the line with `m_sky.Initialize`:

```cpp
    // The ramp holds garbage until the first upload.
    BakeLook(m_settings.curves);
    if (auto result = m_ramp.Upload(m_bake.table); !result) { return result; }
    m_bake.copied = m_bake.generation;
```

`BakeLook` is a block of its own above the function `CreateTimestamps`:

```cpp
// Chapter 54, section 5. Bakes the look into the next table, counting the bake.
void ParticlesDemo::BakeLook(const ParticleLook& look)
{
    m_bake.checked = look;
    m_bake.table = Bake(look);
    ++m_bake.generation;
}
```

In `Teardown` it goes, below the loop that destroys the `m_drawPipelines`:

```cpp
    vkDestroyPipeline(m_vulkan.device, m_curvesPipeline, nullptr);
    m_curvesPipeline = VK_NULL_HANDLE;
    vkDestroyPipelineLayout(m_vulkan.device, m_curvesLayout, nullptr);
    m_ramp.Destroy();   // Chapter 54
```

and in place of the line that begins with `m_drawLayout     = m_groundLayout`:

```cpp
    m_drawLayout     = m_groundLayout = m_computeLayout = m_curvesLayout = VK_NULL_HANDLE;
```

### Checkpoint 11: an image that nobody reads

Run `GenerateProjects.bat --tutorial-tests`, make a Debug build, and start the fountain. **Nothing
has changed,** and that is right. Choose another demo, come back, and close the program.
**Validation must be silent** all the way: an image, a sampler and a set are made, filled, never
used, and given back.

### A vertex shader that reads it

`Shaders/Particles/ParticleCurves.vert.glsl` is Chapter 21's `Particle.vert` with another source for
the color and the size. First what is bound. Set 2 is new:

```glsl
// Shaders/Particles/ParticleCurves.vert.glsl - Chapter 54: Particle.vert's quad, with color, glow and
// size read off the baked look ramp instead of two ends and a fade.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "FrameBlock.glsl"      // set 0: frame.view, frame.projection
#include "ParticleTypes.h"
#include "ParticleRampMath.h"
#include "Random.glsl"

// Set 1: the compute passes' set, bound a second time (readonly: see Particle.vert).
layout(set = 1, binding = 0, std430) readonly buffer ParticleBuffer  { Particle particles[]; };
layout(set = 1, binding = 2, std430) readonly buffer AliveListBuffer { uint aliveLists[]; };

// Set 2: the look ramp, one row. rgb is linear color times glow, a is size in metres.
layout(set = 2, binding = 0) uniform sampler2D lookRamp;

// The same 48 bytes Particle.vert reads; this shader uses only aliveList and maxParticles.
layout(push_constant) uniform PushConstants
{
    ParticleAppearance appearance;
};

layout(location = 0) out vec2 corner;   // -1..1 across the quad
layout(location = 1) out vec4 color;    // rgb x glow, a = 1: ParticleSoft.frag adds it, faded

const vec2 corners[6] = vec2[](vec2(-1.0, -1.0), vec2( 1.0, -1.0), vec2( 1.0,  1.0),
                               vec2(-1.0, -1.0), vec2( 1.0,  1.0), vec2(-1.0,  1.0));
```

**Work it out:** a fragment shader calls `texture`, and the sampler finds out by itself which mip
level to take. What does it look at for that? And why can it not do so in a vertex shader?

<details>
<summary>Check your answer</summary>

At how far the coordinate moves from one pixel to the next (Chapter 15, section 5). A vertex has no
neighbouring pixels. So this shader has to say which level it wants, with `textureLod`. The ramp
has only one, level 0.

</details>

After an empty line:

```glsl
void main()
{
    uint     index    = aliveLists[appearance.aliveList * appearance.maxParticles + uint(gl_InstanceIndex)];
    Particle particle = particles[index];

    // How far through its life, 0 to 1: where on the ramp to read.
    float life = clamp(particle.positionAndAge.w / particle.velocityAndLifetime.w, 0.0, 1.0);

    // A vertex shader has no screen-space derivatives, so a sampler cannot choose a mip level
    // here: textureLod names it. The ramp has one level, so it is 0.
    vec4 ramp = textureLod(lookRamp, vec2(particleRampU(life), 0.5), 0.0);

    // A fixed per-slot variation in size, so a cloud does not look stamped out.
    uint  random = pcgHash(index);
    float size   = ramp.a * (0.75 + 0.5 * float(random >> 8u) * (1.0 / 16777216.0));

    corner = corners[gl_VertexIndex];
    vec4 centre = frame.view * vec4(particle.positionAndAge.xyz, 1.0);
    centre.xy  += corner * (0.5 * size);
    gl_Position = frame.projection * centre;

    color = vec4(ramp.rgb, 1.0);
}
```

**The pipeline.** In `CreateDrawPipelines` it goes below the loop that makes the other two, with an
empty line above it. Its layout is theirs with one more set at the end, and with the same push
constants. So what is bound for them stays bound for this one (Chapter 17, section 4). It adds its
light, as Chapter 21's first one does:

```cpp
    // Chapter 54, section 5: the curves look. The same layout with the ramp's set added as set 2, and
    // the same push ranges, so sets 0 and 1 stay bound whichever look draws.
    const VkDescriptorSetLayout curvesSetLayouts[] = { frameSetLayout, m_setLayout, m_ramp.SetLayout() };
    const VkPipelineLayoutCreateInfo curvesLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 3,
        .pSetLayouts            = curvesSetLayouts,
        .pushConstantRangeCount = 2,
        .pPushConstantRanges    = drawRanges,
    };
    VkPipelineLayout createdCurvesLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_vulkan.device, &curvesLayoutInfo, nullptr, &createdCurvesLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the particle curves look.");
    }
    m_curvesLayout = createdCurvesLayout;
    // Chapter 21's soft fragment shader, under Chapter 21's additive blend: it adds the vertex shader's
    // rgb x glow, faded. Added light does not depend on the order it is drawn in.
    const GraphicsPipelineDesc curves{
        .vertexShader   = "Particles/ParticleCurves.vert.spv",
        .fragmentShader = "Particles/ParticleSoft.frag.spv",
        .colorFormats   = { &m_formats.color, 1 },
        .depthFormat    = m_formats.depth,
        .depthTest      = true,
        .depthWrite     = false,
        .depthCompare   = VK_COMPARE_OP_LESS,
        .blend          = BlendMode::Additive,
        .layout         = m_curvesLayout,
    };
    m_curvesPipeline = createGraphicsPipeline(m_vulkan.device, m_pipelineCache, curves);
    if (m_curvesPipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the particle curves pipeline failed.");
    }
```

**A list to choose the look.** In `ParticlesDemo.h`, as a block of its own above the comment
`// Chapter 54, section 2. Where an orbit camera looks`:

```cpp
// Chapter 54, section 5: which pipeline draws the particles.
constexpr int LOOK_CHAPTER_21 = 0;   // two ends and a fade, in push constants
constexpr int LOOK_CURVES     = 1;   // the curves, baked into the look ramp
```

and in the settings, below `// Look`:

```cpp
    int   lookKind          = LOOK_CHAPTER_21;   // Chapter 54: LOOK_CHAPTER_21 or LOOK_CURVES
```

In `ParticlesDemo.cpp`, below the assert for `SHAPE_LABELS`:

```cpp
static constexpr const char* LOOK_LABELS[] = { "Chapter 21", "Curves" };
static_assert(std::size(LOOK_LABELS) == LOOK_CURVES + 1);
```

and in place of the whole group **Look** on the panel. Chapter 21's settings are only shown where
they count:

```cpp
        if (ImGui::CollapsingHeader("Look"))
        {
            pf::debug_panels::combo("Look##kind", &settings.lookKind, LOOK_LABELS, static_cast<int>(std::size(LOOK_LABELS)));
            if (settings.lookKind == LOOK_CHAPTER_21)
            {
                pf::debug_panels::colorEdit4("Start color", settings.startColor);
                pf::debug_panels::colorEdit4("End color", settings.endColor);
                pf::debug_panels::sliderFloat("Start size (m)", &settings.startSize, 0.005f, 1.0f, "%.3f", ImGuiSliderFlags_Logarithmic);
                pf::debug_panels::sliderFloat("End size (m)", &settings.endSize, 0.005f, 1.0f, "%.3f", ImGuiSliderFlags_Logarithmic);
                // Chapter 21's look only: Curves always adds.
                pf::debug_panels::combo("Blending", &settings.blend, "Additive\0Premultiplied alpha\0");
            }
            pf::debug_panels::sliderFloat("Soft intersection (m)", &settings.softDistance, 0.0f, 1.0f,
                               "%.2f", ImGuiSliderFlags_AlwaysClamp);
        }
```

(The list in it is called `"Look##kind"`. You know the reason from checkpoint 4.)

**The draw.** In `RecordParticles`, in place of the line that binds one of the `m_drawPipelines`:

```cpp
    const bool curvesLook = m_settings.lookKind == LOOK_CURVES;
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      curvesLook ? m_curvesPipeline : m_drawPipelines[m_settings.blend == 0 ? 0 : 1]);
    // Sets 0 and 1 are bound with m_drawLayout and stay valid for the curves layout too: the two
    // layouts match through set 1 and their push ranges are identical.
```

below the line with `1, 1, &m_set`:

```cpp
    if (curvesLook)
    {
        const VkDescriptorSet rampSet = m_ramp.Set();
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_curvesLayout,
                                2, 1, &rampSet, 0, nullptr);
    }
```

and in place of the one line of comment above `const float* start`:

```cpp
    // The curves look reads only aliveList and maxParticles of these 48 bytes; the rest is
    // Chapter 21's two ends and a fade. ImGui's swatches are sRGB; the shader wants linear. Alpha
    // is linear already.
```

### Checkpoint 12: the first look out of an image

Run `GenerateProjects.bat --tutorial-tests` for the new shader, build, and start the fountain. Open
**Look**. **Predict** what you will see when you choose **Curves**. It is the look that a new
`ParticleLook` has.

<details>
<summary>Check your answer</summary>

White dots, all of them about 10 cm wide. They do not fade and do not shrink, and at the end of
their lives they go out like lamps. That is right. Each curve of this look says the same at the
birth and at the end.

</details>

If you see nothing at all, set 2 is not bound. A Debug build says so.

### Two looks

First the sparks. In the table of presets, in place of the comment above `{ "Firework"`:

```cpp
    // A shell: 3,000 particles at once, every 1.5 s, in a ball that is white-hot, then gold, then
    // faded before the next. Glow adds light, so the pieces overlap in any order.
```

and in place of its line that begins with `.gravity`:

```cpp
        .gravity = 4.0f, .drag = 1.0f,
        .lookKind = LOOK_CURVES,
        .curves = {
            .color = { { 0.00f, { 1.00f, 1.00f, 0.90f } }, { 0.12f, { 1.00f, 0.55f, 0.08f } },
                       { 0.60f, { 0.90f, 0.25f, 0.02f } }, { 1.00f, { 0.20f, 0.03f, 0.00f } } },
            .size = { { 0.0f, 0.16f }, { 1.0f, 0.07f } },
            .glow = { { 0.0f, 1.2f }, { 0.35f, 0.8f }, { 0.8f, 0.2f }, { 1.0f, 0.0f } } } },
```

A spark is white at its birth, gold after an eighth of its life, and red in the end. Its glow falls
to 0, so it fades and does not go out like a lamp.

Then the fire, as the last entry of the table. It is born on a small disc, and gravity pulls it
*up*:

```cpp
    // A small flame: a disc of births that rise (negative gravity) and slow (drag), white-hot at
    // birth, then orange, deep red and dark, swelling and thinning as they go.
    { "Fire", "fire", ParticleSettings{
        .shapeKind = EMITTER_SHAPE_DISC, .shapeSize = 0.35f,
        .emitRate = 300.0f, .emitterHeight = 0.1f, .speed = 2.2f, .speedVariation = 0.3f, .spreadDegrees = 12.0f,
        .lifetime = 1.4f,
        .prewarmSeconds = 1.5f,
        .gravity = -2.5f, .drag = 1.2f,
        .lookKind = LOOK_CURVES,
        .curves = {
            .color = { { 0.00f, { 1.00f, 0.95f, 0.70f } }, { 0.25f, { 1.00f, 0.65f, 0.15f } },
                       { 0.60f, { 0.70f, 0.12f, 0.03f } }, { 1.00f, { 0.10f, 0.03f, 0.02f } } },
            .size = { { 0.0f, 0.25f }, { 0.3f, 0.7f }, { 1.0f, 0.2f } },
            .glow = { { 0.0f, 0.45f }, { 1.0f, 0.0f } } } } },
```

**Work it out:** how many particles is this fire, once it burns? And is it full in the first
picture?

<details>
<summary>Check your answers</summary>

300 a second × 1.4 seconds = 420. In the first picture it is nearly full. The longest life is 1.82
seconds, and the prewarm is 1.5. So the oldest are missing, about 20 of them.

</details>

### Checkpoint 13: a flame, and a firework with a fault

Build, and start the fire:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Particles --particle-preset fire --sky sun
```

A flame, from the first picture on. It is white at its foot, then orange, then dark red, and it
swells before it gets thin. (These are the first picture of a run and the 120th.)

![Two frames side by side of the same flame: a bright white-yellow core at the base, orange in the middle and a thin dim red tip, standing on the ground grid. The two frames look the same.](images/54-fire.png)

**Work it out:** its glow begins at 0.45. So at its birth one particle gives (0.45, 0.40, 0.20) of
light, a dull yellow. Why is the foot of the flame white?

<details>
<summary>Check your answer</summary>

Because light adds up, and at the foot many of them overlap. Five of them give (2.25, 2, 1), and a
screen ends at 1.

A sum is the same in any order. So it does not matter which of them is drawn first. For smoke it
does, and that is Chapter 55.

</details>

Then `--particle-preset firework`. Each spark is white-hot for a moment, then gold, then red:

![Five frames of one firework shell on a dark background. A solid white disc, then a yellow-gold ball, then an orange ring of sparks, then a wider red scatter, then a very faint, wide red haze.](images/54-firework-shell.png)

**One thing is wrong still.** Start the fire again, and choose **Firework** in the list **Preset**.
What is wrong with this shell, and why?

<details>
<summary>Check your answer</summary>

It has the colors of the flame, and its sizes: soft blobs, more than half a metre wide. The
settings are those of the firework. But the image still holds the table that `Setup` has baked.
(With the flag it was right, because the flag is read before `Setup`.)

</details>

### A flame under your hand

So the program looks at the curves in every frame, and bakes when they have changed. In `Update`,
as a block of its own below the line with `if (picked >= 0)`:

```cpp
    // Chapter 54: an edit to the curves bakes a new table. Record copies it into the ramp, once.
    if (m_settings.curves != m_bake.checked) { BakeLook(m_settings.curves); }
```

And a new table has to go into the image. In `Record`, as a block of its own below the line with
`WriteWindSources`. Section 6 replaces it:

```cpp
    // Chapter 54, section 5: an edit uploads now, through immediateSubmit, and the CPU waits for it.
    // Section 6 moves the copy inside the frame.
    if (m_bake.copied != m_bake.generation)
    {
        if (auto result = m_ramp.Upload(m_bake.table); !result) { return result; }
        m_bake.copied = m_bake.generation;
    }
```

(You are in the middle of recording a frame there. That does no harm. `immediateSubmit` has a
command buffer of its own, and it is on its way before this frame's.)

Now the sliders. One function draws the keys of any curve. A key stays between its neighbours, so
that they never get out of order. It is a block of its own above `// Section 7. Edits the settings`:

```cpp
// File scope. One table's keys: a life and whatever `drawValue` shows for a key.
template <class Table, class DrawValue>
static void drawKeys(const char* name, Table& table, DrawValue drawValue)
{
    ImGui::SeparatorText(name);
    ImGui::PushID(name);
    for (int i = 0; i < table.count; ++i)
    {
        ImGui::PushID(i);
        // A key stays between its neighbours, so a drag can never unsort the table.
        const float earliest = i > 0 ? table.keys[i - 1].life : 0.0f;
        const float latest   = i + 1 < table.count ? table.keys[i + 1].life : 1.0f;
        pf::debug_panels::sliderFloat("Life (0-1)", &table.keys[i].life, earliest, latest, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        // The slider rounds after its own clamp: keep the key between its neighbours.
        keepInRange(table.keys[i].life, earliest, latest);
        drawValue(table.keys[i]);
        ImGui::PopID();
    }
    ImGui::PopID();
}
```

The group is a block of its own above `if (ImGui::CollapsingHeader("Pool"))`. A color editor lets
you type 300, and `Bake` could not take that. So each channel goes back to between 0 and 1:

```cpp
        // Chapter 54: the Curves look's keys. Life 0 is birth and 1 the end of a particle's life.
        if (settings.lookKind == LOOK_CURVES && ImGui::CollapsingHeader("Curves"))
        {
            drawKeys("Color", settings.curves.color, [](GradientKey& key) {
                pf::debug_panels::colorEdit3("Color", &key.color.x);
                // A typed 300 must not leave a channel outside 0 to 1.
                for (int channel = 0; channel < 3; ++channel) { keepInRange(key.color[channel], 0.0f, 1.0f); }
            });
            const auto drawCurve = [](const char* name, const char* valueLabel, ParticleCurve& curve, float maxValue) {
                drawKeys(name, curve, [&](CurveKey& key) {
                    pf::debug_panels::sliderFloat(valueLabel, &key.value, 0.0f, maxValue, "%.3f", ImGuiSliderFlags_AlwaysClamp);
                });
            };
            drawCurve("Particle size (m)", "Size (m)", settings.curves.size, MAX_PARTICLE_SIZE);
            drawCurve("Glow", "Glow (x color)", settings.curves.glow, MAX_PARTICLE_GLOW);
        }
```

### Checkpoint 14: move a key

Make a Debug build, and start the fire.

- Choose **Firework** in the list, and then **Fire** again. Now both are right.
- Open **Curves**. Set the first **Glow (x color)** to 2, and move the **Life (0-1)** of
  another key. Then change a **Color**. The flame follows at once.
- **Is validation awake?** In `RecordCopyCommands`, in the first `transitionImage`, write
  `VK_PIPELINE_STAGE_2_NONE` in place of `VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT`, and move a key.
  The layer must report `SYNC-HAZARD-WRITE-AFTER-READ` at `vkQueueSubmit2`: the last frame was still
  reading. Put it back.

---

## 6. One image, rewritten inside the frame

Something is wrong with this, and you cannot see it. While you move a key, the CPU hands in a copy
of 2 KB in every frame, stops, and waits for its fence. That one is signaled only when everything
is done that was handed in before. So the CPU waits for the whole last frame, too. At a steady 60
pictures a second it would have waited anyway, and nothing is lost. In a frame that has no time
left, it is.

The copy belongs into the frame itself. Then nobody has to wait.

<a id="ch54-one-upload-inside-the-frame"></a>

### Attempt CH54-one-upload-inside-the-frame: a rewrite no one waits for

While you record this frame, the last one may still be running on the graphics card. Answer on
paper first:

- The table goes through a staging buffer, which the CPU writes. Who may still be reading it? How
  many of them do you need, and how does the CPU know that one is free?
- All frames use the one image. Who may still be reading it when the copy writes? What makes the
  copy wait? Is one image enough?
- Where in the frame can a copy stand? (There is one place where it is not allowed.)

Then write two functions of `ParticleRamp`. The buffers are `m_staging`, and they stay mapped.

- `InitializationResult Stage(uint32_t frameIndex, const ParticleRampTable& table)` brings a table
  into the staging buffer of this frame.
- `void RecordCopy(VkCommandBuffer commandBuffer, uint32_t frameIndex)` records the copy into the
  image.

**Acceptance:** checkpoint 15. And a frame in which nobody moves a key records no copy.

**Transfer:** two mistakes. (1) There is only one staging buffer for both frames. What could you
see on the screen? (2) The frame with the copy in it is never submitted, because something after
it has failed. What do `generation` and `copied` say then? And why does this do no harm here?

<details>
<summary>Hint 1: what the fence has told you</summary>

`Record` runs after the wait for the fence of this slot. So the graphics card has finished the last
frame that used *this* slot. About the other slot the fence says nothing.

</details>

<details>
<summary>Hint 2: how far a barrier reaches</summary>

Its first half reaches back over everything that came before it on this queue, also into the last
frame. Chapter 17 used one shadow map for all frames because of that.

</details>

<details>
<summary>Hint 3: what you have already</summary>

`RecordCopyCommands` has both barriers and the copy. It wants a command buffer, and a buffer to copy
from.

</details>

<details>
<summary>Worked solution: a fence for the buffer, a barrier for the image</summary>

| | Who may still be reading it | Who says that it is free | How many |
| --- | --- | --- | --- |
| Staging buffer | The copy of the frame that had this slot before | The fence of the slot, to the CPU | One for each slot |
| Image | The vertex shaders of the last frame | The barrier before the copy, to the graphics card | One |

A copy is not allowed between `vkCmdBeginRendering` and `vkCmdEndRendering`. So it stands near the
beginning of the frame, before all passes.

(You could also give each slot an image of its own. But then every change has to go into both, and
you have to remember which of them has it already.)

The two functions go between `Upload` and `Destroy` in `ParticleRamp.cpp`, each as a block of its
own:

```cpp
InitializationResult ParticleRamp::Stage(uint32_t frameIndex, const ParticleRampTable& table)
{
    const AllocatedBuffer& staging = m_staging[frameIndex];
    std::memcpy(staging.mapped, table.data(), sizeof(table));
    if (vmaFlushAllocation(m_vulkan.allocator, staging.allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        return InitializationResult::failure("Flushing the particle look staging buffer failed.");
    }
    return InitializationResult::success();
}

void ParticleRamp::RecordCopy(VkCommandBuffer commandBuffer, uint32_t frameIndex)
{
    RecordCopyCommands(commandBuffer, m_staging[frameIndex].buffer);
}
```

**The transfer.** (1) The CPU writes the next table while the copy of the last frame is still
reading. So the image gets one part of the one and one part of the other. For one picture, young
particles would have the new colors and old ones still the old. (2) Both say the same, although
the image has the old table. So no later frame would copy the new one. It does no harm, because a
frame that fails ends the program.

</details>

### The copy joins the frame

In `ParticleRamp.h`, in place of the comment above `Upload`:

```cpp
    // Setup's one upload, through immediateSubmit.
```

below `Upload`:

```cpp
    // Section 6. Writes this frame slot's staging buffer. Only after that slot's fence has been waited on.
    InitializationResult Stage(uint32_t frameIndex, const ParticleRampTable& table);
    // Section 6. Records the rewrite into the frame's command buffer, outside a rendering scope.
    void                 RecordCopy(VkCommandBuffer commandBuffer, uint32_t frameIndex);
```

and below the member `m_set`:

```cpp
    // One staging buffer per frame slot: the CPU writes a slot's after that slot's fence, so it never
    // races a copy still reading it. The image itself is shared, and the barriers protect it.
    std::array<vulkan_graphics::AllocatedBuffer, vulkan_graphics::FRAMES_IN_FLIGHT> m_staging;
```

In `ParticleRamp.cpp`, `Create` makes the buffers, below the line with `vkUpdateDescriptorSets` and
with an empty line above them:

```cpp
    // Section 6: a host-visible staging buffer for each frame slot, mapped for good.
    for (AllocatedBuffer& staging : m_staging)
    {
        staging = createBuffer(m_vulkan, sizeof(ParticleRampTable), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        if (staging.buffer == VK_NULL_HANDLE || staging.mapped == nullptr)
        {
            return InitializationResult::failure("Creating a particle look staging buffer failed.");
        }
    }
```

and `Destroy` gives them back, below the line with the sampler:

```cpp
    for (AllocatedBuffer& staging : m_staging) { destroyBuffer(m_vulkan, staging); }
```

In `Record`, in `ParticlesDemo.cpp`, the block of section 5 goes. In its place:

```cpp
    // Chapter 54, section 6: when the curves have changed since the image was written, this slot's
    // staging gets the table (the slot's fence has been waited on) and the frame copies it, once.
    if (m_bake.copied != m_bake.generation)
    {
        if (auto result = m_ramp.Stage(frameIndex, m_bake.table); !result) { return result; }
        m_ramp.RecordCopy(commandBuffer, frameIndex);
        m_bake.copied = m_bake.generation;
    }
```

### Checkpoint 15: the same, and nobody waits

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Debug /p:Platform=x64 /t:SandboxGame
if ($LASTEXITCODE -ne 0) { throw 'The game build failed.' }
& ./Build/Artifacts/Debug/SandboxGame/SandboxGame.exe --demo Particles --particle-preset fire --sky sun
```

- Move a key. Everything is as before, and validation is silent.
- **Is validation awake?** In `RecordCopyCommands`, in the *second* `transitionImage`, write
  `VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT` in place of `VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT`.
  Start the fire, and there is silence. Move a key, and the layer must report
  `SYNC-HAZARD-READ-AFTER-WRITE` at `vkCmdDrawIndirect`. Put it back.

**Work it out:** why was there silence before you moved a key? And what would the layer have said
about this mistake in the program of section 5?

<details>
<summary>Check your answer</summary>

Until then the only copy was the one of `Setup`. That one goes through `immediateSubmit`,
and the CPU waits for its fence before it draws anything. The layer does not look across
such a wait (Chapter 11, section 6). In section 5 every copy went that way, so it would have
said nothing at all.

The mistake is there all the same. Where the layer cannot look, only the three questions find it.

</details>

### Exit check

- [ ] `fountain`, `disc`, `puff`, `firework` and `fire`, each with `--particle-preset`, look as they
      did at their checkpoints, also with `--msaa 4`.
- [ ] The fountain is still Chapter 21's, with the number that you wrote down at checkpoint 1.
- [ ] And [what every exit check asks for](../VulkanTutorial.md#conventions-every-chapter-uses).

<details>
<summary>What was measured, and with what</summary>

| What | Result |
| --- | --- |
| **Alive** in the fountain, 60 steps a second | about 11,967 |
| Alive after 4 and after 3 seconds of prewarm, 20 runs of the supplied test's own simulation | 11,976 and 11,085 on average. Worked out: 12,000 and 11,100 |
| All compute passes in a frame with 4 seconds of prewarm | 2.48 ms on an RTX 5090, 5.06 ms on a Radeon with two compute units |
| The same in a normal frame | 0.012 ms, and 0.05 to 0.13 ms |
| The pictures | An RTX 5090, 1280 × 720, steps of 1/60 s. Fountain and disc: frame 240. Puff: frames 3, 14, 32, 50 and 68. Shell: 4, 12, 25, 42 and 58 frames after its burst |

</details>

---

## 7. What this effect does not do yet

**It only adds light.** A sum is the same in any order, so nothing in this chapter fights over who
is in front. Smoke *covers* what is behind it, and then the order counts. But the list of the
living comes back in another order in every frame (Chapter 21, section 5). Puffs that overlap would
flicker. [Chapter 55](55-Sorted-Smoke.md) sorts them. Particles that face another way than towards
you are [Lab 5](ParticleExtensions.md#lab-5--face-another-way-or-order-by-age).

**Its steps are as long as your frames.** Only a prewarm has steps of one length. And the floor
takes away a share of the speed at every touch, not in every second. So at another frame rate a
particle slides another distance. Steps of a fixed length would end that, and section 4 shows how
to put several into a frame. How many it should be, and what happens to the rest of the time, is a
row in
[Chapter 52's table](52-Wind-Fields-And-Vorticles.md#4-choose-the-next-extension-by-its-hidden-mechanism).

**There is one emitter, and it stands still.** A campfire is two, a flame and its sparks.
[Lab 2](ParticleExtensions.md#lab-2--several-emitters-share-one-bounded-pool) puts two into one pool.
An emitter that moves, or sparks that leave sparks behind, need more than that. Chapter 21 has an
idea for them, under
["Where to go from here"](21-GPU-Particles.md#where-to-go-from-here).

**You can move keys, but not add any.** And between two keys there is always a straight line. A
soft curve, or one that somebody has painted, would only change `Bake`.
[Lab 3](ParticleExtensions.md#lab-3--change-the-lifetime-shape-then-add-a-flipbook) goes on there.

Read next: [55 — Sorted Smoke](55-Sorted-Smoke.md), which draws covering smoke back to front.

Back on the renderer route: [22 — Deferred Shading](22-Deferred-Shading.md).
