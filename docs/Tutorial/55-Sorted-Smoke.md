# 55 — Sorted Smoke

> **The finished program.** You type this chapter into it, as it was on the day before. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Chapter 55's pages:** **1. Parts 1 and 2 — Covering needs an order, and a sort on the
GPU** · [2. Part 3 — Smoke](SortedSmokeFlipbook.md).

**Goal:** smoke. Its particles *cover* what is behind them, so they have to be drawn from
back to front. The graphics card puts them into that order by itself, in every frame. In the
end a flame burns under its own smoke.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, start of section 1 | Nothing | Nothing moves, and it flickers |
| 2, in section 1 | A second row in the ramp | The fire of Chapter 54, with one row too many |
| 3, end of section 1 | Particles that cover | Orange and blue that cannot agree |
| 4, end of section 2 | A key, and pairs | 43 lists in order, on the CPU |
| 5, in section 3 | The sort, as far as one workgroup can do it | 400 puffs, and then 12,000 dots |
| 6, in section 3 | Steps from workgroup to workgroup | The 12,000 dots once more |
| 7, end of section 3 | How many there are to sort, and a panel | 16,384 entries, or only 1,024 |
| 8, end of section 4 | A copy of what the graphics card has sorted | A verdict, in numbers |
| [9, in section 5](SortedSmokeFlipbook.md#checkpoint-9) | Which of 16 pictures belongs to which age | 30 checks, on the CPU |
| [10, in section 5](SortedSmokeFlipbook.md#checkpoint-10) | 64 pictures, drawn by a compute shader | All 64 on every card |
| [11, end of section 5](SortedSmokeFlipbook.md#checkpoint-11) | The right one on each card | Smoke |
| [12, end of section 6](SortedSmokeFlipbook.md#checkpoint-12) | One preset | A flame under its own smoke |

**Form:** typed into your tree from its own text, over the assembled reference; one supplied
CPU test. The page prints every line that changes.

**Before you start.** The finished program has this chapter in it already. So go back to the
day before it, when Chapter 54 had just been finished. In your `reference-main` folder:

```powershell
git switch -c my-55 1e04fee
.\GenerateProjects.bat
```

Later, when you have committed your work, `git switch reference-main` brings you back. (Read
on here, and not in that folder. The guide in it is of that day, too.)

**GPU idea:** a list is sorted by thousands of invocations at once, although nobody but the
graphics card knows how long it is. That works because the pairs that are compared are fixed
before anybody looks at a value. It needs two kinds of waiting: `barrier()` for the
invocations of one workgroup, and a pipeline barrier between two dispatches.

**Read after:** [Chapter 54](54-Shaping-A-Particle-Effect.md). It is a detour, like that one. The main route goes on with
Chapter 22, and [Chapter 57](57-The-Frame-Declared.md) comes after this one.

**ROADMAP:** step 21+ — the `Particles` demo grows.

**Module:** `pf::demos::particles`, in `Source/PillowFort/Demos/Particles/` and
`Shaders/Particles/`. Chapter 21's fountain stays what you see without a preset.

**Math:** what two puffs change when they swap places (section 1), a float that sorts like a
whole number, and a network of pairs (section 2), and which of 16 pictures belongs to which
age (section 5).

**Prerequisites:**

- Chapter 21: the alive lists, filled by atomics ([section 2](21-GPU-Particles.md#2-lists-counters-and-the-gpu-deciding-the-count)), `RecordCompute` and its
  barriers ([section 4](21-GPU-Particles.md#4-recording-the-compute)), the square that faces the camera, and [the two ways to
  blend](21-GPU-Particles.md#blending-additive-or-premultiplied-and-why-not-plain-alpha) (section 5), numbers that come back late ([section 7](21-GPU-Particles.md#7-the-panel-and-the-numbers-that-come-back)), and timestamps
  ([section 8](21-GPU-Particles.md#8-gpu-timing-with-timestamps)).
- Chapter 54: `RecordStep` ([section 4](54-Shaping-A-Particle-Effect.md#4-starting-full)), and the ramp with its two barriers ([sections 5](ShapingAParticleEffectLook.md#5-curves-baked-into-an-image) and [6](ShapingAParticleEffectLook.md#6-one-image-rewritten-inside-the-frame)).
- Chapter 20: `createStorageImage` and `createDescriptorSets` ([section 4](20-Compute-Fundamentals.md#4-storage-images)), barriers
  between dispatches ([section 5](20-Compute-Fundamentals.md#5-barriers-between-dispatches)), shared memory ([section 6](20-Compute-Fundamentals.md#6-shared-memory-and-barrier)), and reading back
  ([section 9](20-Compute-Fundamentals.md#9-reading-results-back-without-stalling)).

You need not have read Chapter 28. Where the smoke borrows something from its clouds, page 2
says it again.

<details>
<summary>Where the code goes: every file, and what the sections do there</summary>

| File | What sections 1 to 6 do there |
| --- | --- |
| **New:** `Shaders/Particles/ParticleCurves.frag.glsl` | Section 1: glow that adds, coverage that covers. Section 5: the flipbook's cells |
| `Shaders/Particles/ParticleCurves.vert.glsl` | Section 1: the ramp's row 1. Section 5: the flipbook's cells, frame blend and turn |
| `Shaders/Particles/ParticleRampMath.h` | Section 1: the rows named, and `particleRampV` |
| `Source/PillowFort/Demos/Particles/ParticleCurves.h`, `Source/PillowFort/Demos/Particles/ParticleCurves.cpp` | Section 1: the coverage curve, its check, and row 1 of the bake |
| `Source/PillowFort/Demos/Particles/ParticleRamp.h`, `Source/PillowFort/Demos/Particles/ParticleRamp.cpp` | Section 1: two rows, in `ParticleRamp.cpp`. Section 5: set 2's binding 1, the atlas, in both |
| **New:** `Shaders/Particles/ParticleSortNetwork.h` | Section 2: the key, the comparison, the pairing and the dispatch count |
| `premake5.lua`, `Tests/TutorialHarness/ParticleSmokeTests.cpp` | Section 2: the test project; the test is supplied. Section 5: its `PF_TEST_FLIPBOOK` line set to 1 |
| **New:** `Source/PillowFort/Demos/Particles/ParticleSort.h`, `Source/PillowFort/Demos/Particles/ParticleSort.cpp`, `Shaders/Particles/ParticleSort.comp.glsl` | Section 3: the items buffer, the sort's set, one pipeline, five passes |
| **New:** `Shaders/Particles/ParticleFlipbook.h` | Section 5: the atlas's layout, the frame index, a cell's origin, the shape and turn |
| **New:** `Source/PillowFort/Demos/Particles/ParticleAtlas.h`, `Source/PillowFort/Demos/Particles/ParticleAtlas.cpp`, `Shaders/Particles/ParticleAtlasBake.comp.glsl` | Section 5: the atlas, baked at `Setup` |
| `Source/PillowFort/Demos/Particles/ParticlesDemo.h`, `Source/PillowFort/Demos/Particles/ParticlesDemo.cpp` | Section 1: the curves pipeline's blend, Coverage keys, Cover test. Section 3: the sort's call and bound, **Sort back to front**, its labelled line, the seventh timestamp. Section 4: Check order, and `TRANSFER_SRC` on the alive lists. Section 5: the atlas, **Flipbook**, the fragment push range from 4 bytes to 8, Smoke. Section 6: Fire to smoke |
| `Tests/TutorialHarness/MirrorBatchTests.cpp` | Section 5: the particle fragment push its check expects, from 4 bytes to 8 |

Sections 1, 2, 3 and 5 add files, so `GenerateProjects.bat` has to run there. From section 2
on run it with `--tutorial-tests`, or the test project drops out again.

</details>

# Part 1 — Covering needs an order (section 1)

## 1. Glow, then cover

### Checkpoint 1: nothing moves, and it flickers

The fault is in your program already. Build `SandboxGame` in Release, and start it with
`--demo Particles --sky sun --clouds 0`. In the group **Look** set **Blending** to
**Premultiplied alpha**, both sizes to 0.6, and **End color** to a blue that is not
transparent. Wait five seconds. Then open **Pool**, and tick **Paused**. (`--clouds 0`,
because the clouds would drift on while the particles are paused.)

Nothing moves any more. And still the picture flickers, wherever an orange dot and a blue
one lie over each other.

**Work it out:** what can be another thing in every frame, when no particle moves? Then set
**Blending** back to **Additive**. The flickering stops. Why?

<details>
<summary>Check your answer</summary>

The *order* in the list. The pause stops the time, but not the passes. In every frame
simulate fills the alive list anew. An atomic gives out the places in it, to whoever comes
first, and that is somebody else each time.

Light that is added does not mind: a + b is b + a. But a dot that covers is drawn over what
is there already. So what comes later lies on top.

</details>

**Work it out:** how much does it change? Two puffs lie over a background with the color
*D*. The first puff has the color *A* and hides the share *a* of what is behind it. The
second has *B* and *b*. To draw a puff over something means: share · its color + (1 − share)
· what was there. Draw the first and then the second, and then the other way round. What is
the difference?

<details>
<summary>Check your answer</summary>

After the first there is *a·A* + (1 − *a*)·*D*. With the second over it that becomes *b·B* +
(1 − *b*)·*a·A* + (1 − *b*)(1 − *a*)·*D*. The other way round it is *a·A* + (1 −
*a*)·*b·B* + (1 − *a*)(1 − *b*)·*D*. The part with *D* is the same, and what is left of the difference
is

  *a · b · (B − A)*.

It is 0 when one of them hides nothing. It is 0 as well when both have the same color. So
the closer the two colors are, the less you see of it. With orange and blue you cannot miss
it.

</details>

### Glow and coverage

Before anything can be sorted, the curves of Chapter 54 have to learn to cover. Until now
they only add light.

> **Jump:** a particle can do two things to a pixel, and from here on you keep them apart.
> It can *add* light: that is its **glow**. And it can *hide* a share of what is behind it,
> and show its own color there: that is its **coverage**. A flame glows and hides nothing.
> Smoke hides and does not glow. A burning cloud does both.

Chapter 21's premultiplied blending can do both in one draw. It computes
`src + dst · (1 − src.a)`. With an alpha of 0 it only adds, and with an alpha of 1 it covers
completely.

So the look needs a fourth curve: how much the particle hides, from 0 to 1, over its life.
And the ramp gets a **second row**. The first stays what it was: the color times the glow,
and the size. The second holds the color *without* the glow, and the coverage.

In `ParticleRampMath.h` the rows get names. The first two lines take the place of the last
line of the comment on top, and the other seven that of the comment
`/* The ramp is one row ...` and the `#define` below it:

```cpp
   is texel i's centre. Chapter 55 adds the rows: the bake writes each row by its
   number, and the vertex shader reads it at particleRampV. */
```

```cpp
/* The ramp's rows are PARTICLE_RAMP_WIDTH texels across. A texel of row 0 holds
   linear rgb x glow, then the size in metres. Chapter 55 adds row 1 below it:
   linear rgb, then the coverage, 0 to 1. */
#define PARTICLE_RAMP_WIDTH     256
#define PARTICLE_RAMP_ROWS      2
#define PARTICLE_RAMP_ROW_GLOW  0
#define PARTICLE_RAMP_ROW_COVER 1
```

In `ParticleCurves.h` the limit goes after `MAX_PARTICLE_GLOW`, and the other two take the
place of `ParticleLook` and of `ParticleRampTable`, each with its comment. (Coverage begins
with 0. So every look that you have hides nothing, and stays as it is.)

```cpp
constexpr float MAX_PARTICLE_COVERAGE = 1.0f;   // Chapter 55: all of what lies behind
```

```cpp
// Everything the effect's draw reads from a particle's age. Glow multiplies the color; it may exceed 1,
// and the tone curve (Chapter 16) takes it from there. Chapter 55: coverage is how much of what lies
// behind the particle it hides, 0 to 1. Zero, the default, hides nothing, so a look that only glows
// draws as it did.
struct ParticleLook
{
    ParticleGradient color    = { { 0.0f, glm::vec3(1.0f) }, { 1.0f, glm::vec3(1.0f) } };
    ParticleCurve    size     = { { 0.0f, 0.1f }, { 1.0f, 0.1f } };
    ParticleCurve    glow     = { { 0.0f, 1.0f }, { 1.0f, 1.0f } };
    ParticleCurve    coverage = { { 0.0f, 0.0f }, { 1.0f, 0.0f } };   // Chapter 55
    bool operator==(const ParticleLook&) const = default;
};
```

```cpp
// The ramp as the GPU reads it: PARTICLE_RAMP_ROWS rows of PARTICLE_RAMP_WIDTH texels, four half floats
// each, row 0 first. Row 0: rgb is linear color times glow, a is size in metres. Row 1 (Chapter 55): rgb
// is linear color, a is coverage. The look must pass Validate.
using ParticleRampTable = std::array<uint16_t, PARTICLE_RAMP_WIDTH * PARTICLE_RAMP_ROWS * 4>;
```

In `ParticleCurves.cpp`, `Validate` looks at the new curve after the size:

```cpp
    if (std::string problem = curveProblem("coverage curve", look.coverage, MAX_PARTICLE_COVERAGE); !problem.empty()) { return problem; }   // Chapter 55
```

and `Bake` writes both rows. The first line takes the place of the one that wrote the table
until now, and the rest goes below the end of that inner loop:

```cpp
            table[(PARTICLE_RAMP_ROW_GLOW * PARTICLE_RAMP_WIDTH + i) * 4 + channel] = glm::packHalf1x16(texel[channel]);
```

```cpp
        // Chapter 55: row 1, the same color without the glow, and the coverage.
        const glm::vec3 linear   = Evaluate(look.color, life);
        const float     cover[4] = { linear.r, linear.g, linear.b, Evaluate(look.coverage, life) };
        for (int channel = 0; channel < 4; ++channel)
        {
            table[(PARTICLE_RAMP_ROW_COVER * PARTICLE_RAMP_WIDTH + i) * 4 + channel] = glm::packHalf1x16(cover[channel]);
        }
```

And in `ParticleRamp.cpp` the image and the copy are two rows high:

```cpp
        .extent        = { PARTICLE_RAMP_WIDTH, PARTICLE_RAMP_ROWS, 1 },   // Chapter 55: two rows
```

```cpp
        .imageExtent      = { PARTICLE_RAMP_WIDTH, PARTICLE_RAMP_ROWS, 1 },
```

### Checkpoint 2: one row too many

The vertex shader has not changed. It still reads the ramp at `v = 0.5`, the middle of the
only row that there was. **Predict** what it gets from two rows. Will validation say
anything?

Then build, and start with `--demo Particles --particle-preset fire`.

<details>
<summary>Check your prediction</summary>

0.5 is the line between the two rows. So the sampler gives you half of each. The size is the
average of the size and the coverage, and the coverage is 0: every particle is half as
large. The color is wrong as well, because a half of it comes without the glow.

Validation is silent. To read between two rows is allowed. It looks like a flame that
somebody has set up badly, and that is why such a fault can stay for weeks.

</details>

<a id="ch55-glow-then-cover"></a>

### Attempt CH55-glow-then-cover: one output that adds a glow and covers with a colour

Three small pieces, in two shaders and the header for both.

- **`particleRampV(row)`** in `ParticleRampMath.h`: where does the vertex shader have to
  read, so that it gets one row and nothing of the other? (Chapter 54's `particleRampU`
  stands above it and does something like it. `#undef PF_RAMP_FUNCTION` stays the last
  thing.)
- **`ParticleCurves.vert.glsl`** reads both rows, and hands the second one on as `cover`, a
  `vec4` at location 2.
- **`ParticleCurves.frag.glsl`** is new. It is `ParticleSoft.frag.glsl` with the input
  `cover`, and with another last line. There `shape` is how much of the card there is at
  this pixel, from 1 in its middle to 0 at its edge, and with the soft fade in it. You have
  `color.rgb`, the light that it adds, and `cover`, its own color and how much it hides.
  What goes into `outColor`, for the blending `src + dst · (1 − src.a)`?

**Acceptance:** with a coverage of 0 everything looks as it did in Chapter 54. With a
coverage of 1 and no glow you see the particle's color in its middle, and nothing of what is
behind. Then Checkpoint 3.

**Transfer:** a glowing particle that hides nothing lies behind one that covers. Does it
matter which of them is drawn first?

<details>
<summary>Hint 1: the middle of a row</summary>

A texel's value sits in its middle. Two rows share the height from 0 to 1, so the first goes
from 0 to 0.5.

</details>

<details>
<summary>Hint 2: what must come out?</summary>

Write down what the pixel has to be when a share *h* of it is hidden: *h* · (its color) + (1
− *h*) · (what was there), and the light on top. Put `src + dst · (1 − src.a)` below it, and
compare the two.

</details>

<details>
<summary>Hint 3: and the shape?</summary>

At the edge of the card there is less of everything: it hides less, and it adds less. So
`shape` goes with both.

</details>

<details>
<summary>Worked solution: two rows, and one output</summary>

In `ParticleRampMath.h`, above `#undef PF_RAMP_FUNCTION`:

```cpp
/* Chapter 55. A row's centre, where the vertex shader reads it: v is
   (row + 0.5) / ROWS, so a fetch there takes nothing from the other row. */
PF_RAMP_FUNCTION float particleRampV(int row)
{
    return (float(row) + 0.5f) / float(PARTICLE_RAMP_ROWS);
}
```

In `ParticleCurves.vert.glsl` there are five places. The second line of its first comment
becomes these two:

```glsl
// size read off the baked look ramp instead of two ends and a fade. Chapter 55 reads the ramp's second
// row too: the color and how much it covers.
```

The comment above set 2:

```glsl
// Set 2: the look ramp, row 0. rgb is linear color times glow, a is size in metres.
// Row 1 (Chapter 55): rgb is linear color, a is coverage.
```

and the output `color`:

```glsl
layout(location = 1) out vec4 color;    // rgb x glow, a = 1: the light the particle adds
layout(location = 2) out vec4 cover;    // Chapter 55: rgb, a = coverage: what it puts over what lies behind
```

The line `// here: textureLod names it. ...` and the one that reads the ramp:

```glsl
    // here: textureLod names it. The ramp has one level, so it is 0. Each row is read at its centre.
    float u    = particleRampU(life);
    vec4  ramp = textureLod(lookRamp, vec2(u, particleRampV(PARTICLE_RAMP_ROW_GLOW)), 0.0);
```

And this one is new, below `color = vec4(ramp.rgb, 1.0);`:

```glsl
    cover = textureLod(lookRamp, vec2(u, particleRampV(PARTICLE_RAMP_ROW_COVER)), 0.0);   // Chapter 55
```

And `ParticleCurves.frag.glsl`:

```glsl
// Shaders/Particles/ParticleCurves.frag.glsl - Chapter 55: glow adds, coverage covers. Written for
// Chapter 21's premultiplied blend, result = src + dst * (1 - src.a). The color the particle puts over
// what lies behind it is its color times its coverage; the light it adds is its color times its glow,
// which row 0 of the ramp already holds. Coverage 0 leaves dst whole, so a look that only glows adds,
// as Chapter 54's did, and in any order.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "FrameBlock.glsl"

layout(set = 1, binding = 5) uniform sampler2D sceneDepth;
layout(push_constant) uniform SoftAppearance
{
    layout(offset = 48) float softDistance;
};

layout(location = 0) in vec2 corner;
layout(location = 1) in vec4 color;   // row 0: linear rgb x glow
layout(location = 2) in vec4 cover;   // row 1: linear rgb, a = coverage
layout(location = 0) out vec4 outColor;

float viewDistance(float depth)
{
    return frame.projection[3][2] / (depth + frame.projection[2][2]);
}

void main()
{
    // The round falloff, then, as ParticleSoft.frag does, the fade where the particle meets a surface.
    float falloff = max(1.0 - dot(corner, corner), 0.0);
    float shape   = falloff * falloff;
    if (softDistance > 0.0)
    {
        ivec2 pixel = ivec2(gl_FragCoord.xy);
        float depth = texelFetch(sceneDepth, pixel, 0).r;
        // A clear pixel has no surface. Leave it alone rather than subtracting
        // two large distances at the far plane.
        if (depth < 1.0)
        {
            float gap = viewDistance(depth) - viewDistance(gl_FragCoord.z);
            shape *= clamp(gap / softDistance, 0.0, 1.0);
        }
    }
    outColor = vec4((cover.rgb * cover.a + color.rgb) * shape, cover.a * shape);
}
```

**The output.** `src.a` is the share that is hidden, so `cover.a * shape`. `src.rgb` is the
color that is shown there, already multiplied by that share, and the light on top, which is
not. With a coverage of 0 only `color.rgb * shape` is left, and that is Chapter 54.

**The transfer.** Yes. If the glow is drawn last it shines through the one that should cover
it. So as soon as *anything* covers, the glowing ones need an order as well.

</details>

### On the demo's side

The pipeline for the curves takes the new shader, and Chapter 21's other way to blend. In
`ParticlesDemo.h`, only the comment is new:

```cpp
    VkPipeline                m_curvesPipeline = VK_NULL_HANDLE;   // Chapter 54: the ramp's look; Chapter 55: premultiplied
```

In `CreateDrawPipelines`, in place of the comment above `const GraphicsPipelineDesc curves{`
and of the description:

```cpp
    // Chapter 55, section 1: its own fragment shader, under Chapter 21's premultiplied blend. Glow adds and
    // coverage covers what lies behind. A look that only glows adds in any order; once anything in it
    // covers, the order matters, for a glow behind a cover too.
    const GraphicsPipelineDesc curves{
        .vertexShader   = "Particles/ParticleCurves.vert.spv",
        .fragmentShader = "Particles/ParticleCurves.frag.spv",
        .colorFormats   = { &m_formats.color, 1 },
        .depthFormat    = m_formats.depth,
        .depthTest      = true,
        .depthWrite     = false,
        .depthCompare   = VK_COMPARE_OP_LESS,
        .blend          = BlendMode::PremultipliedAlpha,
        .layout         = m_curvesLayout,
    };
```

On the panel, the comment at **Blending**, and the keys of the new curve below those of the glow:

```cpp
                // Chapter 21's look only: Curves blends premultiplied (Chapter 55), its glow adding.
```

```cpp
            drawCurve("Coverage", "Coverage", settings.curves.coverage, MAX_PARTICLE_COVERAGE);   // Chapter 55
```

And a preset that is made to show the fault. Its puffs are orange while they are young, and
blue and nearly opaque when they are old. It goes to the end of the table, after the fire:

```cpp
    // Chapter 55, section 1. The order problem made plain: orange young puffs that turn into nearly opaque
    // blue old ones, so a puff drawn in the wrong order shows. It covers, so it flickers unless the alive
    // list is sorted back to front, which section 3 does.
    { "Cover test (the order problem)", "cover-test", ParticleSettings{
        .shapeKind = EMITTER_SHAPE_BALL, .shapeSize = 0.3f,
        .emitRate = 80.0f, .emitterHeight = 0.1f, .speed = 1.1f, .speedVariation = 0.5f, .spreadDegrees = 16.0f,
        .lifetime = 5.0f, .lifetimeVariation = 0.25f,
        .prewarmSeconds = 4.0f,
        .gravity = -0.6f, .drag = 0.6f,
        .lookKind = LOOK_CURVES,
        .curves = {
            .color = { { 0.00f, { 1.00f, 0.55f, 0.15f } }, { 0.30f, { 1.00f, 0.55f, 0.15f } },
                       { 0.60f, { 0.15f, 0.30f, 0.90f } }, { 1.00f, { 0.15f, 0.30f, 0.90f } } },
            .size     = { { 0.0f, 0.4f }, { 0.25f, 0.9f }, { 0.6f, 1.4f }, { 1.0f, 1.9f } },
            .glow     = { { 0.0f, 0.0f }, { 1.0f, 0.0f } },
            .coverage = { { 0.0f, 0.0f }, { 0.08f, 0.85f }, { 0.85f, 0.85f }, { 1.0f, 0.0f } } } },
      { 2.8f, 11.0f, -8.0f } },   // a 5 m column once it fills, a second or two after the 4 s prewarm: look level with its middle
```

### Checkpoint 3: orange and blue cannot agree

Run `GenerateProjects.bat`, for there is a new shader, and build:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Release /p:Platform=x64 /t:SandboxGame
if ($LASTEXITCODE -ne 0) { throw 'The game build failed.' }
```

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Particles --particle-preset fire --sky sun --clouds 0
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Particles --particle-preset firework --sky sun --clouds 0
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Particles --particle-preset cover-test --sky sun --clouds 0
```

- **fire** and **firework** look as in Chapter 54 again.
- **cover-test:** a column of puffs rises, orange at the bottom and blue at the top, and
  they shimmer where they meet. Tick **Paused**. They stand still, and go on shimmering.

  ![Two frames side by side of the same paused column of puffs, orange near the bottom and blue above. The puffs are in the same places in both frames, but where an orange and a blue puff overlap, the colour on top differs between the two: orange over blue in one frame, blue over orange in the other.](images/55-cover-test-unsorted.png)

  Two frames, one right after the other, with **Paused** ticked. (On one graphics card
  21,000 pixels changed from frame to frame.)
- **Is it really the order?** Two things say so. Validation is silent. (Build **Debug** for
  that. In Release nobody watches.) In **Fire**, which hides nothing, it is not there, until
  you drag its **Coverage** keys up.

(It can happen that you see nothing: if the atomics of your graphics card come in the same
order every time. The order is just as wrong then, but always in the same way.)

# Part 2 — A sort on the GPU (sections 2–4)

## 2. Keys, and a network on the CPU first

The list has to be brought into an order, from back to front. In this section you find out
how thousands can sort it together, and try it on the CPU, where you see what goes wrong.
Section 3 takes the same functions to the graphics card.

### By what?

**Work it out:** Chapter 21's squares all face the same way: each of them is parallel to the
picture. Two of them overlap in some pixel. Which number tells you which one is behind the
other: how far its middle is from the camera, or how deep it lies, measured straight ahead
in the direction of the view?

<details>
<summary>Check your answer</summary>

The depth, straight ahead. A square that is parallel to the picture has the *same* depth
everywhere, so the one with the larger depth is behind, in every pixel. The distance is
misleading. A square far out to the side can be farther away and still lie in front.

(This only holds for squares that are parallel to the picture. [Lab 5](ParticleExtensions.md#lab-5--face-another-way-or-order-by-age) turns them another
way, and has to look for another number.)

</details>

**Work it out:** two particles have exactly the same depth. Then either may be the first.
But it must be the same one in *every* frame. By what do you decide?

<details>
<summary>Check your answer</summary>

By the number of their slot. No two particles have the same one, and it does not change
while they live. The place in the list would not do: that is just what the atomics change.

</details>

So what is sorted are pairs, (key, slot): first by the key, and if that is the same, by the slot.

### A float that sorts like a whole number

The key comes out of the depth, but it should be a `uint`. Two whole numbers can always be
compared. A float can be a NaN, and that is neither smaller nor larger than anything. A sort
would leave it anywhere, and all around it in disorder.

So take the 32 bits of the float, and read them as a whole number. (First the sign, then
eight bits for the exponent, then 23 for the digits.) **Work it out:** does that keep the
order? Compare 1.0, −1.0 and −2.0, which are `0x3F800000`, `0xBF800000` and `0xC0000000`.

<details>
<summary>Check your answer</summary>

Among the positive ones yes: the exponent stands in front of the digits, so a larger number
has larger bits. But the negative ones are above all of them, because of the sign bit. And
among themselves they run backwards: −2 has larger bits than −1.

</details>

### Everybody at once

Now to the sorting. `std::sort` compares two items, and what it does next depends on the
answer. One after the other. A graphics card has thousands of invocations that want to work
at the same moment, and no two of them may touch the same item.

A **sorting network** settles that beforehand. It is a fixed list of steps, and in each step
every item meets one partner. If the two stand wrong, they change places. *Who meets whom*
depends only on the places and never on the values. So the CPU can record the whole sort
without knowing a single number.

This network is called **bitonic**. Each of its steps has two numbers, *k* and *j*:

- Item *i* meets item `i ^ j`. That is the one whose number differs in just the one bit *j*.
- If `i & k` is 0, the smaller of the two goes to the front. If it is not, the larger one does.
- *k* goes from 2 up to the length, doubling. For each *k*, *j* begins at *k* / 2 and is
  halved down to 1.

**Work it out with a pencil.** Sort 3 7 4 8 6 2 1 5. Eight items have six steps: (*k*, *j*)
= (2, 1), (4, 2), (4, 1), (8, 4), (8, 2), (8, 1). Write the row down after each.

<details>
<summary>Check your rows</summary>

```text
          3  7  4  8  6  2  1  5
(2, 1)    3  7  8  4  2  6  5  1
(4, 2)    3  4  8  7  5  6  2  1
(4, 1)    3  4  7  8  6  5  2  1
(8, 4)    3  4  2  1  6  5  7  8
(8, 2)    2  1  3  4  6  5  7  8
(8, 1)    1  2  3  4  5  6  7  8
```

</details>

<details>
<summary>Why does that sort?</summary>

A row of numbers is **bitonic** if it goes up and then down, like 1 4 6 5 2. It counts as
well if you begin somewhere in it and go round its end: 5 2 1 4 6.

One trick does everything. Take such a row of *k* items, and compare each item of its first
half with the one *k* / 2 further on. The smaller ones go to the front. After that no item
in the front half is larger than any in the back half. And both halves are bitonic again. So
each can go on alone, in the same way and with half the distance, until it is a single item.
Then the row is sorted.

Where does the first bitonic row come from? Two neighbors always are one. Sort the first
pair upward and the second downward, and the four of them go up and then down. That is what
`i & k` is for: the direction changes from group to group, so that two sorted groups
together make a bitonic one of twice the length.

**And why does the trick work?** Choose any number *v*. Write 1 for every item that is at
least *v*, and 0 for the others. In a bitonic row the 1s stand in one piece (if you go round
the end). Do they fill at most half of it? Then no pair has two of them. So all 1s go to the
back, and the front half is all 0. Do they fill more? Then no pair has two 0s. So all 0s go
to the front, and the back half is all 1. Either way it cannot happen that an item in front
reaches *v* while one at the back does not. That is true for every *v* that you choose. And
in both halves the 1s still stand in one piece.

</details>

**Work it out:** a list of 1,024. How many steps is that? How many comparisons in all?
(`std::sort` needs about ten for each item.)

<details>
<summary>Check your answer</summary>

*k* takes ten values, 2 to 1,024, with 1 to 10 steps each: 55 steps. Each has 512 pairs, so
28,160 comparisons. That is nearly three times as many. But 512 of them happen at once.

</details>

The length must be a power of two, or some items would have no partner. So the list is
filled up at its end, with a pair that comes after every real one: `0xFFFFFFFF` for the key
and for the slot. It is called a **sentinel**.

<details>
<summary>Why this and not another way to sort?</summary>

| Way | What it costs here |
| --- | --- |
| Sorting on the CPU | The positions come back two frames late. By then the atomics have given everybody another place in the list. So the order would have to go up again, slot by slot, and one more pass would have to apply it. |
| A radix sort on the graphics card | It sorts by one digit of the key after the other. For each digit it has to count, over all workgroups, how many come before. And two with the same digit must keep their order. If an atomic gives out the places, they do not, and that is the flicker again. The fastest ones let a workgroup wait for another one, and Vulkan does not promise that the other one ever gets on. |
| **A bitonic network** (this chapter) | Who meets whom is fixed before anybody knows a value. So it is a fixed row of dispatches, without atomics, and no workgroup waits for another. It compares `n/4 · log₂ n · (log₂ n + 1)` times. That is more work than a radix sort has, and little for lists of this size. |

</details>

### What one workgroup can do

After each step everybody has to wait, because the next one reads what this one has written.
Chapter 20 has two ways to wait. Inside a workgroup it is `barrier()`, which costs little.
Between workgroups only a new dispatch helps, with a pipeline barrier.

A workgroup can hold 1,024 pairs in its shared memory. That is 8 KB, half of what every
device has. Call that a **block**.

**Work it out:** which steps can a workgroup do alone, one after the other in one dispatch?
How far apart are two partners? And how many dispatches does a list of 4,096 need?

<details>
<summary>Check your answer</summary>

Two partners are *j* apart. So all steps with a *j* below 1,024 stay inside a block, and
each block can do them by itself. The first dispatch does every *k* up to 1,024. For each
larger *k* there are first the steps with *j* = *k* / 2 down to 1,024, one dispatch each,
and then one dispatch for all smaller *j* together.

For 4,096: the first dispatch; for *k* = 2,048 one step across and one inside; for *k* =
4,096 two across and one inside. That is 1 + 2 + 3 = 6. (For 65,536 it is 28.)

</details>

<a id="ch55-a-key-that-sorts"></a>

### Attempt CH55-a-key-that-sorts: a float that sorts as an integer, and a network that runs over arrays

All of this goes into a header for both languages,
`Shaders/Particles/ParticleSortNetwork.h`, as `EmitterShapes.h` was in Chapter 54. Its first
two pieces are the names, and what is different in C++ and GLSL, with the push constants of
the sort:

```cpp
/* Chapter 55. The sort's key, and the bitonic network's pairing. One header for C++
   and GLSL, like EmitterShapes.h: the sort shader runs these functions on the GPU,
   and the CPU test runs the same ones over arrays and compares with std::sort. */
#ifndef PF_PARTICLE_SORT_NETWORK_H
#define PF_PARTICLE_SORT_NETWORK_H
#include "ParticleTypes.h"

/* One workgroup sorts a block of PARTICLE_SORT_BLOCK items in shared memory: 1,024
   (key, slot) pairs are 8 KB, half the 16 KB every device has. PARTICLE_SORT_GROUP_SIZE
   invocations share the block, 128, the guaranteed minimum for a workgroup's x. */
#define PARTICLE_SORT_BLOCK      1024u
#define PARTICLE_SORT_GROUP_SIZE 128u

/* Pads the list up to a power of two. Only a NaN depth with every bit set gives a real
   key this large, and a real slot is always below it, so a sentinel pair is never less
   than a real pair. */
#define PARTICLE_SORT_SENTINEL   0xFFFFFFFFu

/* What one dispatch of ParticleSort.comp.glsl does. */
#define PARTICLE_SORT_PASS_KEYS        0u   /* a (key, slot) item for every alive particle; sentinels above Alive */
#define PARTICLE_SORT_PASS_BLOCK_SORT  1u   /* every sequence size k up to a block, inside each block */
#define PARTICLE_SORT_PASS_GLOBAL_STEP 2u   /* one (k, j) with j of a block or more, across blocks */
#define PARTICLE_SORT_PASS_BLOCK_MERGE 3u   /* one k, every j below a block, inside each block */
#define PARTICLE_SORT_PASS_WRITE_BACK  4u   /* the sorted slots back into the alive list */
```

```cpp
#ifdef __cplusplus
#include <bit>
namespace pf::demos::particles {
#define PF_SORT_FUNCTION inline
PF_SORT_FUNCTION uint particleFloatBits(float value) { return std::bit_cast<uint>(value); }
#else
#define PF_SORT_FUNCTION
uint particleFloatBits(float value) { return floatBitsToUint(value); }
#endif

/* Push constants for every sort pass (64 bytes). */
struct ParticleSortParameters
{
    vec4 cameraPosition;   /*  0: xyz metres */
    vec4 cameraForward;    /* 16: xyz, unit: the view direction */
    uint pass;             /* 32: PARTICLE_SORT_PASS_* */
    uint k;                /* 36: the size of the bitonic sequences this pass builds */
    uint j;                /* 40: the distance between the two items compared (a global step) */
    uint count;            /* 44: n, the padded size: a power of two, one block or more */
    uint list;             /* 48: the alive list sorted, 0 or 1 */
    uint maxParticles;     /* 52: where alive list 1 starts */
    uint padding0;         /* 56 */
    uint padding1;         /* 60 */
};
```

You write the rest, each function with `PF_SORT_FUNCTION` in front:

- `uint particleOrderedBits(float value)`: the bits of a float as a whole number that sorts
  like the float. `particleFloatBits` gives you the bits.
- `uint particleBackToFrontKey(float depth)`: the same, but so that the *farthest* comes
  first when it is sorted upward.
- `bool particleSortLess(uint keyA, uint slotA, uint keyB, uint slotB)`: does the first pair
  come before the second?
- `uint particleSortLower(uint t, uint j)`: the pairs of a step are numbered 0, 1, 2 and so
  on. Which is the lower item of pair *t*? (Its partner is then *j* further on.)
- `bool particleSortAscending(uint i, uint k)`: does the smaller one go to the front?
- `uint particleSortSize(uint bound, uint capacity)`: how long is the list, filled up, for
  at most `bound` items? A power of two, at least one block, and never more than `capacity`.
- `uint particleSortDispatches(uint n)`: the number of dispatches that you have just worked out.

At its end the header is closed as in Chapter 54: `#undef PF_SORT_FUNCTION`, the brace of
the namespace for C++, and the `#endif`s.

**Acceptance:** Checkpoint 4. On paper: −2.0 becomes `0x3FFFFFFF`, 3.5 becomes `0xC0600000`,
and −0.0 comes right before +0.0.

**Transfer:** somebody wants the *oldest* particle to be drawn first, wherever it is. Which
of these functions has to change?

<details>
<summary>Hint 1: two repairs for the sign</summary>

One turns the order of the negative numbers round *and* clears their sign bit. The other
lifts all positive ones above them. Each is a single operation on the bits.

</details>

<details>
<summary>Hint 2: from back to front without a second network</summary>

If *x* < *y*, then `~x` > `~y`.

</details>

<details>
<summary>Hint 3: the lower item of a pair</summary>

With *j* = 4 the lower items are 0, 1, 2, 3, 8, 9, 10, 11, 16 and so on. Four, then a gap of
four. So: how many whole groups of *j* pairs lie before pair *t*, and which one is it in its
group?

</details>

<details>
<summary>Worked solution: the key, the pairs, and the size</summary>

```cpp
/* A float's bits as an unsigned number that sorts in the float's order. A positive
   float's bits already sort as integers, and setting the sign bit puts every positive
   above every negative. A negative float's bits sort backwards (a larger magnitude has
   larger bits), and flipping all of them reverses that and clears the sign bit. -0
   lands one below +0. */
PF_SORT_FUNCTION uint particleOrderedBits(float value)
{
    uint bits = particleFloatBits(value);
    return (bits & 0x80000000u) != 0u ? ~bits : (bits | 0x80000000u);
}

/* Back to front: the farthest particle first. The network sorts keys ascending, so the
   key is the complement of the view depth's ordered bits. */
PF_SORT_FUNCTION uint particleBackToFrontKey(float viewDepth)
{
    return ~particleOrderedBits(viewDepth);
}

/* (key, slot) pairs compare as a key, then a slot. The slots are distinct, so no two
   real pairs are equal: the order is total, and the same however the list arrived. */
PF_SORT_FUNCTION bool particleSortLess(uint keyA, uint slotA, uint keyB, uint slotB)
{
    return keyA < keyB || (keyA == keyB && slotA < slotB);
}
```

A negative number has all its bits turned over. Then −2.0, which had the larger bits, has
the smaller ones, and the sign bit is 0. A positive one only gets the sign bit set, so it
stands above every negative.

```cpp
/* One step of the network: sequences of size k, items j apart. Pair t's lower item is
   i; it meets item i + j, which is i ^ j because bit j of i is clear. The pair sorts
   ascending when bit k of i is clear, so neighbouring sequences of size k sort in
   opposite directions and together make one bitonic sequence of size 2k. */
PF_SORT_FUNCTION uint particleSortLower(uint t, uint j)
{
    return (t / j) * 2u * j + (t % j);
}

PF_SORT_FUNCTION bool particleSortAscending(uint i, uint k)
{
    return (i & k) == 0u;
}
```

```cpp
/* The padded size for `bound` items: a power of two, at least one block, at most
   `capacity`. The capacity must itself be a power of two of one block or more
   (ParticleSort::Initialize asserts it), or the result can pass it. */
PF_SORT_FUNCTION uint particleSortSize(uint bound, uint capacity)
{
    uint n = PARTICLE_SORT_BLOCK;
    while (n < bound && n < capacity) { n <<= 1u; }
    return n;
}

/* The network's dispatches for n items (n = 2^s, at most 2^30): one block sort covers k
   up to a block, then each k = 2^m above it takes m - 10 global steps (j from k/2 down
   to a block) and one block merge. 1, 3, 6, 10, ... 28 at 65,536 and 66 at 2^20. The
   whole sort is two more: the keys before the network and the write-back after it. */
PF_SORT_FUNCTION uint particleSortDispatches(uint n)
{
    uint dispatches = 1u;
    uint steps      = 1u;   /* the global steps for the next k: 2048 needs one */
    for (uint k = 2u * PARTICLE_SORT_BLOCK; k <= n; k <<= 1u)
    {
        dispatches += steps + 1u;
        ++steps;
    }
    return dispatches;
}

#undef PF_SORT_FUNCTION
#ifdef __cplusplus
static_assert(sizeof(ParticleSortParameters) == 64, "ParticleSortParameters layout drifted.");
static_assert(offsetof(ParticleSortParameters, pass) == 32, "ParticleSortParameters layout drifted.");
static_assert(offsetof(ParticleSortParameters, list) == 48, "ParticleSortParameters layout drifted.");
}
#endif
#endif
```

(The last lines check that both languages lay the push constants out alike.)

**The transfer.** Only the one that makes the key. The network does not care what the
numbers mean. It would be `particleBackToFrontKey` of the age.

</details>

### Checkpoint 4: 43 lists in order

There is a test for this chapter, `Tests/TutorialHarness/ParticleSmokeTests.cpp`. It is in
your folder only from this chapter on, so fetch it:

```powershell
git checkout reference-main -- Tests/TutorialHarness/ParticleSmokeTests.cpp
```

It runs your functions over lists of 1 to 200,000 items, just as the shader will do it
later, and compares the result with `std::sort`. Look into its functions `exchange`,
`blockPass` and `runNetwork` when you have finished: they are the network in plain C++. One
part of it needs a header from section 5. Until then this line, near the top, has to say 0:

```cpp
#define PF_TEST_FLIPBOOK 0   // 0 before section 5, 1 once it adds ParticleFlipbook.h
```

Its project goes into `premake5.lua`, after Chapter 54's:

```lua
    project "TutorialParticleSmokeTests"   -- Chapter 55: the sort's key and network, the cover term, the flipbook, on the CPU
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/ParticleSmokeTests.cpp" }
        links { "PillowFortEngine", "GLFW", "ImGui", "TinyUSDZ" }
```

Generate, build and run it:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 /t:TutorialParticleSmokeTests
if ($LASTEXITCODE -ne 0) { throw 'The acceptance test build failed.' }
& .\Build\Artifacts\Debug\TutorialParticleSmokeTests\TutorialParticleSmokeTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialParticleSmokeTests failed.' }
```

It says `43 lists sorted by the network` on its way, and at the end `17 checks.` and a line
with `PASS`. A line that begins with `FAIL:` names what is wrong. (`SKIP: flipbook` is the
part for section 5.)

**Try it:** break one line, see which checks notice it, and put it back.

| In | Instead of | Write | What fails |
| --- | --- | --- | --- |
| `particleOrderedBits` | the whole `return` | `return bits \| 0x80000000u;` | five checks of the key: nobody turns the negative numbers round |
| `particleSortAscending` | `== 0u` | `!= 0u` | only the one that compares with `std::sort`: every pair goes the wrong way |

---

## 3. The sort on the GPU

Now the same thing in a shader, in every frame, after simulate has filled the list and
before anybody draws it. It takes five kinds of passes:

| Pass | What it does |
| --- | --- |
| keys | fills a new buffer, the **items**, with a pair for each particle, and sentinels behind them |
| block sort | every *k* up to 1,024, each workgroup in a block of its own |
| global step | one step whose partners are in different blocks |
| block merge | the rest of a larger *k*, inside the blocks |
| write back | puts the slots, in their new order, into the alive list |

All five stand in one shader. A push constant says which one a dispatch is to be. So there
is only one pipeline and one set.

> **Jump:** in Chapter 20 you met two things with almost the same name. Here you need both
> in one algorithm, and they do not replace each other. `barrier()` stands *in* the shader.
> It lets the invocations of *one workgroup* wait for each other. A pipeline barrier stands
> *between two dispatches*. It lets everybody wait. How far apart two partners are decides
> which of the two you need.

### The shader

`Shaders/Particles/ParticleSort.comp.glsl` begins with its four buffers, the shared block,
and the comparison of a pair in it:

```glsl
// Shaders/Particles/ParticleSort.comp.glsl - Chapter 55: a bitonic sorting network over the alive list,
// back to front by view depth. One shader; the push block's pass word picks what a dispatch does, so
// one pipeline and one layout serve the five passes.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "ParticleSortNetwork.h"

layout(local_size_x = PARTICLE_SORT_GROUP_SIZE) in;

layout(set = 0, binding = 0, std430) readonly buffer ParticleBuffer { Particle particles[]; };
layout(set = 0, binding = 1, std430) buffer AliveListBuffer { uint aliveLists[]; };   // two lists, maxParticles apart
layout(set = 0, binding = 2, std430) readonly buffer CounterBuffer { ParticleCounters counters; };
layout(set = 0, binding = 3, std430) buffer ItemBuffer { uvec2 items[]; };              // (key, slot)

layout(push_constant) uniform PushConstants
{
    ParticleSortParameters sort;
};

// A block of items, shared by the workgroup. barrier() orders it between steps.
shared uvec2 block[PARTICLE_SORT_BLOCK];

const uint ITEMS_PER_INVOCATION = PARTICLE_SORT_BLOCK / PARTICLE_SORT_GROUP_SIZE;   // 8 items, so 4 pairs a step

// One compare-exchange inside the block: pair t of a step with sequences of size k, items j apart.
void exchangeInBlock(uint base, uint t, uint j, uint k)
{
    uint  i = particleSortLower(t, j);
    uvec2 a = block[i];
    uvec2 b = block[i + j];
    if (particleSortLess(b.x, b.y, a.x, a.y) == particleSortAscending(i, k))   // for now: every block upward
    {
        block[i]     = b;
        block[i + j] = a;
    }
}
```

A workgroup has 128 invocations, the most that every device allows. So each of them has 8 of
the 1,024 items to load, and 4 of the 512 pairs in each step. (`base` is the place of the
block in the whole list. The comparison does not need it yet.)

**Write the first pass.** One invocation for each item up to `sort.count`, the length with
the sentinels. Below the number of living particles it makes a real pair: the slot out of
the list, and the key out of the depth. You have the place of the camera and its direction
in the push constants. Behind that it writes sentinels.

<details>
<summary>The beginning of <code>main</code>, with the keys</summary>

```glsl
void main()
{
    uint listBase = sort.list * sort.maxParticles;

    if (sort.pass == PARTICLE_SORT_PASS_KEYS)
    {
        // One item per invocation: a real one below Alive, a sentinel from there to n.
        uint i     = gl_GlobalInvocationID.x;
        uint alive = counters.aliveCount[sort.list];
        if (i >= sort.count) { return; }
        uvec2 item = uvec2(PARTICLE_SORT_SENTINEL, PARTICLE_SORT_SENTINEL);
        if (i < alive)
        {
            uint  slot  = aliveLists[listBase + i];
            float depth = dot(particles[slot].positionAndAge.xyz - sort.cameraPosition.xyz, sort.cameraForward.xyz);
            item = uvec2(particleBackToFrontKey(depth), slot);
        }
        items[i] = item;
    }
```

</details>

The block sort loads its block, does the steps with a `barrier()` after each, and stores it.
The block merge is the same with a single *k*, so they share a branch:

```glsl
    else if (sort.pass == PARTICLE_SORT_PASS_BLOCK_SORT || sort.pass == PARTICLE_SORT_PASS_BLOCK_MERGE)
    {
        // One workgroup per block: load it into shared memory, run every step whose pairs stay inside it,
        // and store it back. Every invocation reaches every barrier(): the loops' bounds are the push block's.
        uint base = gl_WorkGroupID.x * PARTICLE_SORT_BLOCK;
        uint lid  = gl_LocalInvocationID.x;
        for (uint q = 0u; q < ITEMS_PER_INVOCATION; ++q)
        {
            block[lid + q * PARTICLE_SORT_GROUP_SIZE] = items[base + lid + q * PARTICLE_SORT_GROUP_SIZE];
        }
        barrier();

        // The block sort builds every k up to a block; a block merge finishes one k from j = half a block.
        bool whole  = sort.pass == PARTICLE_SORT_PASS_BLOCK_SORT;
        uint kFirst = whole ? 2u : sort.k;
        uint kLast  = whole ? PARTICLE_SORT_BLOCK : sort.k;
        for (uint k = kFirst; k <= kLast; k <<= 1u)
        {
            for (uint j = min(k >> 1u, PARTICLE_SORT_BLOCK >> 1u); j > 0u; j >>= 1u)
            {
                for (uint q = 0u; q < ITEMS_PER_INVOCATION / 2u; ++q)
                {
                    exchangeInBlock(base, lid + q * PARTICLE_SORT_GROUP_SIZE, j, k);
                }
                barrier();   // this step's writes before the next step's reads, inside the workgroup
            }
        }

        for (uint q = 0u; q < ITEMS_PER_INVOCATION; ++q)
        {
            items[base + lid + q * PARTICLE_SORT_GROUP_SIZE] = block[lid + q * PARTICLE_SORT_GROUP_SIZE];
        }
    }
```

The branch for the global steps comes later. And this is the last one, which writes the result back:

```glsl
    else   // PARTICLE_SORT_PASS_WRITE_BACK
    {
        // The sorted slots replace the list's first Alive entries; the sentinels sorted after them.
        uint i     = gl_GlobalInvocationID.x;
        uint alive = counters.aliveCount[sort.list];
        if (i >= alive || i >= sort.count) { return; }
        aliveLists[listBase + i] = items[i].y;
    }
}
```

### The class

`ParticleSort` owns the items, a set, a layout and the pipeline. The other three buffers
belong to the pool. The header:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 55: the alive list sorted back to front on the GPU, by a bitonic sorting network
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Particles/ParticleSort.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include <glm/glm.hpp>

#include <cstdint>

namespace pf::demos::particles {

// Owns the sort's items, its set and its one pipeline; borrows the pool's buffers. Constructing it
// touches no GPU; Initialize does.
class ParticleSort
{
public:
    // The pool's particles, its two alive lists and its counters, borrowed. `capacity` is the pool's,
    // a power of two of one block or more: the items buffer holds that many (key, slot) pairs.
    InitializationResult Initialize(const vulkan_graphics::VulkanContext& context, VkPipelineCache pipelineCache,
                                    VkBuffer particles, VkBuffer aliveLists, VkBuffer counters, uint32_t capacity);
    // Records the network over alive list `list`: `count` is rounded up to a power of two of one block or
    // more and held to the capacity here. A barrier follows every dispatch. Returns that padded size.
    [[nodiscard]] uint32_t Record(VkCommandBuffer commandBuffer, uint32_t list, uint32_t maxParticles, uint32_t count,
                                  const glm::vec3& cameraPosition, const glm::vec3& cameraForward);
    void Shutdown();

    VkBuffer Items() const { return m_items.buffer; }   // section 4 copies it out to check the order

private:
    vulkan_graphics::VulkanContext   m_vulkan;
    vulkan_graphics::AllocatedBuffer m_items;           // uvec2 (key, slot) per entry, the capacity's worth
    uint32_t              m_capacity  = 0;
    VkDescriptorSetLayout m_setLayout = VK_NULL_HANDLE;
    VkDescriptorPool      m_pool      = VK_NULL_HANDLE;
    VkDescriptorSet       m_set       = VK_NULL_HANDLE;
    VkPipelineLayout      m_layout    = VK_NULL_HANDLE;
    VkPipeline            m_pipeline  = VK_NULL_HANDLE;
};

} // namespace pf::demos::particles
```

**Write `Initialize` and `Shutdown`.** There is nothing new in them: a buffer of 8 bytes for
each slot of the pool, on the graphics card only; `createDescriptorSets` for four storage
buffers; a layout with the push constants; `createComputePipeline`. (Give the items
`TRANSFER_SRC` as well. Section 4 copies them.)

<details>
<summary>Both, and the beginning of <code>ParticleSort.cpp</code></summary>

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 55: the alive list sorted back to front on the GPU, by a bitonic sorting network
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Particles/ParticleSort.cpp
#include "PillowFort/Demos/Particles/ParticleSort.h"

#include "PillowFort/VulkanGraphics/GraphicsPipeline.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"
#include "Particles/ParticleSortNetwork.h"

#include <array>
#include <cassert>
#include <bit>

namespace pf::demos::particles {

using namespace vulkan_graphics;
```

```cpp
InitializationResult ParticleSort::Initialize(const VulkanContext& context, VkPipelineCache pipelineCache,
                                              VkBuffer particles, VkBuffer aliveLists, VkBuffer counters,
                                              uint32_t capacity)
{
    assert(std::has_single_bit(capacity) && capacity >= PARTICLE_SORT_BLOCK);   // a power of two of whole blocks
    m_vulkan   = context;
    m_capacity = capacity;

    // One (key, slot) pair per entry: 8 bytes, 8 MiB at the pool's 2^20. Device-local; section 4 copies it out.
    m_items = createBuffer(m_vulkan, sizeof(uint32_t) * 2 * capacity,
                           VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, false);
    if (m_items.buffer == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the particle sort's items failed.");
    }

    // Its own set: four storage buffers, the guaranteed minimum per stage, so no limit to check.
    std::array<VkDescriptorSetLayoutBinding, 4> bindings{};
    for (uint32_t i = 0; i < bindings.size(); ++i)
    {
        bindings[i] = { .binding = i, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                        .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT };
    }
    if (!createDescriptorSets(m_vulkan, bindings, m_setLayout, m_pool, { &m_set, 1 }))
    {
        return InitializationResult::failure("Creating the particle sort's descriptor set failed.");
    }
    const VkBuffer buffers[] = { particles, aliveLists, counters, m_items.buffer };
    std::array<VkDescriptorBufferInfo, 4> infos{};
    std::array<VkWriteDescriptorSet, 4>   writes{};
    for (uint32_t i = 0; i < 4; ++i)
    {
        infos[i]  = VkDescriptorBufferInfo{ .buffer = buffers[i], .offset = 0, .range = VK_WHOLE_SIZE };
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

    // One pipeline, one layout, one push block for all five passes.
    const VkPushConstantRange pushRange{ VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(ParticleSortParameters) };
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = &m_setLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    VkPipelineLayout createdLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_vulkan.device, &layoutInfo, nullptr, &createdLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the particle sort.");
    }
    m_layout   = createdLayout;
    m_pipeline = createComputePipeline(m_vulkan.device, pipelineCache, "Particles/ParticleSort.comp.spv", m_layout);
    if (m_pipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the particle sort's pipeline failed.");
    }
    return InitializationResult::success();
}
```

```cpp
void ParticleSort::Shutdown()
{
    // Null handles are no-ops, so a partial Initialize is safe.
    if (m_vulkan.device == VK_NULL_HANDLE) { return; }
    vkDestroyPipeline(m_vulkan.device, m_pipeline, nullptr);
    vkDestroyPipelineLayout(m_vulkan.device, m_layout, nullptr);
    vkDestroyDescriptorPool(m_vulkan.device, m_pool, nullptr);   // frees the set
    vkDestroyDescriptorSetLayout(m_vulkan.device, m_setLayout, nullptr);
    destroyBuffer(m_vulkan, m_items);
    m_pipeline  = VK_NULL_HANDLE;
    m_layout    = VK_NULL_HANDLE;
    m_pool      = VK_NULL_HANDLE;
    m_setLayout = VK_NULL_HANDLE;
    m_set       = VK_NULL_HANDLE;
}

} // namespace pf::demos::particles
```

</details>

<a id="ch55-sort-the-alive-list"></a>

### Attempt CH55-sort-the-alive-list: the alive list, back to front, every frame

**`ParticleSort::Record`** records the passes. For now only those that one workgroup can do
alone: the keys, the block sort, and the write back. That is enough for up to 1,024
particles.

- It rounds `count` up with `particleSortSize`, and returns that length.
- A small lambda records one dispatch: it sets `pass`, `k` and `j` in the push constants,
  pushes them, dispatches, and puts Chapter 20's `computeToComputeBarrier` behind it.

**The call** goes into `RecordStep`. Look at Chapter 54's passes there, and decide:

- In a frame with a prewarm there are up to 241 steps. In which of them is it sorted?
- After which pass, and before which barrier? What has to be finished for the sort, and who
  reads what it has written? (The sort binds a set of its own, in the place of the pool's.
  What does that mean for a pass that comes after it?)
- Which of the two lists?

For now ask for as many as the pool can hold, `m_settings.maxParticles`, and sort in every frame.

The demo owns it: `ParticlesDemo.h` includes `ParticleSort.h` after `ParticleRamp.h`, and
has a member after `m_ramp`. `Setup` initializes it after the ramp, and `Teardown` gives it
back after the ramp.

```cpp
    ParticleSort              m_sort;                       // Chapter 55: the alive list, back to front
```

```cpp
    if (auto result = m_sort.Initialize(m_vulkan, m_pipelineCache, m_particles.buffer, m_aliveLists.buffer,
                                        m_counters.buffer, PARTICLE_CAPACITY); !result) { return result; }   // Chapter 55
```

```cpp
    m_sort.Shutdown();  // Chapter 55
```

**Acceptance:** Checkpoint 5.

**Transfer:** somebody sets **Max particles** to 5,000. That is no power of two. How long is
the list that is sorted when the pool is full? Where are the sentinels? And which passes
must never touch the alive list at 5,000 or beyond?

<details>
<summary>Hint 1: who needs the order?</summary>

Only the draw. And in a frame there is one draw, after the last step.

</details>

<details>
<summary>Hint 2: the last pass of a step</summary>

End turns the number of survivors into the arguments of the draw. It neither reads nor
writes the list. After it stands a barrier that waits for compute and lets the vertex shader
read. So what comes before this barrier is covered by it.

</details>

<details>
<summary>Hint 3: which list</summary>

Simulate has read the list `current` and written the other one. Only after that do the two
change places.

</details>

<details>
<summary>Worked solution: <code>Record</code>, and where it is called</summary>

```cpp
uint32_t ParticleSort::Record(VkCommandBuffer commandBuffer, uint32_t list, uint32_t maxParticles, uint32_t count,
                              const glm::vec3& cameraPosition, const glm::vec3& cameraForward)
{
    // The padded size, whatever the caller asked for: a power of two, one block or more, the capacity at most.
    const uint32_t n = particleSortSize(count, m_capacity);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_layout, 0, 1, &m_set, 0, nullptr);
    ParticleSortParameters parameters{
        .cameraPosition = glm::vec4(cameraPosition, 0.0f),
        .cameraForward  = glm::vec4(cameraForward, 0.0f),
        .count          = n,
        .list           = list,
        .maxParticles   = maxParticles,
    };
    // Each dispatch reads what the one before it wrote, so a barrier follows every one.
    const auto dispatch = [&](uint32_t pass, uint32_t k, uint32_t j, uint32_t groups) {
        parameters.pass = pass;
        parameters.k    = k;
        parameters.j    = j;
        vkCmdPushConstants(commandBuffer, m_layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(parameters), &parameters);
        vkCmdDispatch(commandBuffer, groups, 1, 1);
        computeToComputeBarrier(commandBuffer);
    };

    const uint32_t blocks = n / PARTICLE_SORT_BLOCK;
    dispatch(PARTICLE_SORT_PASS_KEYS, 0, 0, groupCount(n, PARTICLE_SORT_GROUP_SIZE));
    dispatch(PARTICLE_SORT_PASS_BLOCK_SORT, 0, 0, blocks);   // every k up to a block

    // the larger ones go here, in a moment

    dispatch(PARTICLE_SORT_PASS_WRITE_BACK, 0, 0, groupCount(n, PARTICLE_SORT_GROUP_SIZE));
    return n;
}
```

In `RecordStep`, between End's dispatch and the comment `// Read three ways: the draw's
arguments, ...`, for now:

```cpp
    if (lastInFrame)   // for now: always, and as long as the whole pool
    {
        (void)m_sort.Record(commandBuffer, 1 - current, static_cast<uint32_t>(m_settings.maxParticles),
                            static_cast<uint32_t>(m_settings.maxParticles),
                            m_cameraTransform.translation, m_cameraTransform.Forward());
    }
```

It is the last step, because nobody draws the others. It comes after End, because End still
needs the pool's set, and before the barrier that hands everything to the draw. And it is
the list `1 - current`, which simulate has just filled.

**The transfer.** 8,192. The sentinels are only in the items, which have room for the
largest pool. The keys pass must not *read* the list at 5,000 or beyond, and the write back
must not *write* there. Both stop at the number of the living, and that is never more than
5,000.

</details>

### Checkpoint 5: 400 puffs, and 12,000 dots

Two new files and a shader: run `GenerateProjects.bat --tutorial-tests`. This time build
**Debug**, so that validation watches the barriers, and start with `--demo Particles
--particle-preset cover-test --sky sun --clouds 0`. It has about 400 puffs. Tick **Paused**.

They stand perfectly still now. Go round them: an orange puff in front of a blue one stays in front.

Untick **Paused**. Then make the picture of checkpoint 1 again: the preset **Fountain**,
**Blending** on **Premultiplied alpha**, both sizes 0.6, and a blue **End color**. After five
seconds it has 12,000 dots.
**Predict**, and then tick **Paused**: does it stand still, and does each dot lie where it
belongs?

<details>
<summary>Check your prediction</summary>

No. There are 12 blocks. Each of them is in order, but no two of them have ever compared
anything. So the second one is drawn over the whole first one, even with those of its dots
that are far away.

And which particles are in which block, the atomics decide, in every frame anew. So it goes
on flickering. (If they come in the same order each time on your graphics card, it stands
still, and is wrong all the same.)

</details>

### From block to block

**Work it out:** until now every block is sorted upward. Now *k* becomes 2,048, and two
blocks have to come together. What must two neighbors be, so that this step can begin? ("Why
does that sort?" says it.) And which number has to change in `exchangeInBlock` for that?

<details>
<summary>Check your answer, and the change</summary>

They have to run against each other, one upward and one downward. Only then do the two
together go up and then down.

The direction comes from the item's number, `i & k`. But `i` counts from the beginning of
the *block*, so all blocks do the same. It has to be the place in the whole list,
`base + i`. This takes the place of the function for now:

```glsl
// One compare-exchange inside the block: pair t of a step with sequences of size k, items j apart.
// The direction comes from the item's index in the whole list, so the blocks alternate as they must.
void exchangeInBlock(uint base, uint t, uint j, uint k)
{
    uint  i = particleSortLower(t, j);
    uvec2 a = block[i];
    uvec2 b = block[i + j];
    if (particleSortLess(b.x, b.y, a.x, a.y) == particleSortAscending(base + i, k))
    {
        block[i]     = b;
        block[i + j] = a;
    }
}
```

Why not at once? In a block that is sorted downward the sentinels come *first*. If nothing
sorts any further, the write back puts them into the alive list as if they were particles,
and the next frame reads particle number 4,294,967,295. Nobody checks that. The graphics
card may take it with a shrug, or it may end your program. So build only when all of this
section is in place.

</details>

**Write it:** the branch for the global step, and the loop in `Record`. In a global step
there is no shared memory. Every invocation takes one pair of the whole list, straight in
the buffer. And for each *k* above 1,024 the CPU records the steps with *j* from *k* / 2
down to 1,024, and then one block merge.

<details>
<summary>The branch and the loop</summary>

In the shader, above the last branch:

```glsl
    else if (sort.pass == PARTICLE_SORT_PASS_GLOBAL_STEP)
    {
        // One pair per invocation, items a block or more apart, straight in the buffer.
        uint t = gl_GlobalInvocationID.x;
        if (t >= sort.count / 2u) { return; }
        uint  i = particleSortLower(t, sort.j);
        uvec2 a = items[i];
        uvec2 b = items[i + sort.j];
        if (particleSortLess(b.x, b.y, a.x, a.y) == particleSortAscending(i, sort.k))
        {
            items[i]          = b;
            items[i + sort.j] = a;
        }
    }
```

In `Record`, in the place that you kept free:

```cpp
    for (uint32_t k = 2 * PARTICLE_SORT_BLOCK; k <= n; k <<= 1)
    {
        for (uint32_t j = k >> 1; j >= PARTICLE_SORT_BLOCK; j >>= 1)   // the steps that cross blocks
        {
            dispatch(PARTICLE_SORT_PASS_GLOBAL_STEP, k, j, groupCount(n / 2, PARTICLE_SORT_GROUP_SIZE));
        }
        dispatch(PARTICLE_SORT_PASS_BLOCK_MERGE, k, 0, blocks);   // the rest of this k, inside each block
    }
```

</details>

### Checkpoint 6: all of them

Build, and look at the same fountain once more, paused. It stands still, and near dots lie
over far ones. The list is 65,536 long now, for that is what you ask for: 28 dispatches for
the network, one for the keys and one to write it back.

**Take a barrier out.** This time you need a safety line first. Without the barrier two passes can
work on one pair at the same moment. Then a sentinel can end up in the list twice, and a particle
not at all, and the write back puts 4,294,967,295 among the living, as in the half-finished
sort. So put this in front of the last line of the write back, the one with `aliveLists`:

```glsl
        if (items[i].y >= sort.maxParticles) { return; }   // for now: a sentinel stays out of the list
```

Now, in the lambda in `Record`, leave the barrier out after the global steps:

```cpp
        if (pass != PARTICLE_SORT_PASS_GLOBAL_STEP) { computeToComputeBarrier(commandBuffer); }   // for now
```

**Predict** what validation says: which access after which other one? Then put the barrier back,
and take the safety line out again.

<details>
<summary>What it says</summary>

`SYNC-HAZARD-WRITE-AFTER-WRITE` at `vkCmdDispatch`. You may have thought of a read after a
write, and that happens, too. But all five passes are one shader. The layer sees a shader
that can write the items and the lists, and does not know which branch this dispatch takes.
So for the layer each of them writes everything.

</details>

### How many are there to sort?

65,536 entries for 400 puffs is a waste. But how many are alive, only the graphics card
knows. The number that comes back is two frames old, and in two frames more can have been
born. If the list were too short, the last ones would not be sorted.

**Work it out:** find a number on the CPU that is *never too small*. What can have made more
of them since that old number was written? And what can only have made fewer? What if the
number does not come back at all?

<details>
<summary>Check your answer</summary>

New ones only come because the CPU asks for them, and it knows what it has asked for. So the
old number, plus everything that was asked for since then, is never too small. Those who
have died only make it too large, and that does no harm. After a reset nothing is left of
the old ones: then only what this frame asks for counts. And if nothing has come back, take
the whole pool.

</details>

In `ParticlesDemo.h`, at the end of the class, what each frame has asked for:

```cpp
    // Chapter 55, section 3: the sort's size comes from a bound the CPU can prove. Births come only from
    // emission requests, so the count read back plus every request recorded since that frame is an upper
    // bound on what simulate can leave in the list.
    std::array<double, vulkan_graphics::FRAMES_IN_FLIGHT> m_slotRequests{};   // what each slot's frame requested
    double   m_frameRequests = 0.0;     // this frame's, so far
    bool     m_resetThisFrame = false;  // the frame's first step resets: nothing from before survives
    bool     m_countKnown     = false;  // the last readback succeeded; if not, the bound is the whole pool
    uint32_t m_sortCount     = 0;       // the last frame's padded size, 0 when the sort is off (the panel's)
```

`RecordCompute` begins to count below `int prewarmSteps = 0;`, and at its end it writes the
sum down for this frame, below the line with `m_readbackList`:

```cpp
    m_frameRequests  = 0.0;               // Chapter 55: the sort's bound counts this frame's requests
    m_resetThisFrame = m_resetRequested;
```

```cpp
    m_slotRequests[frameIndex]    = m_frameRequests;   // Chapter 55: what this copy's frame may have added
```

`RecordStep` adds what each step asks for, below `const double request = ...`:

```cpp
    m_frameRequests += std::floor(request);   // Chapter 55: the whole particles this step asks for
```

`ReadResults` notes whether a number has come back. This takes the place of the `if` with
`readBuffer` and of the line `m_latest = latest;`:

```cpp
        if (auto result = readBuffer(m_vulkan, m_readback[frameIndex], &latest, sizeof(latest)); !result)
        {
            Log::error(result.message());
            m_countKnown = false;   // Chapter 55: the sort's bound cannot lean on an older count
            return;
        }
        m_latest     = latest;
        m_countKnown = true;
```

And the call, in place of the one for now:

```cpp
    // Chapter 55, section 3. The frame's last step sorts the list simulate filled, list 1 - current,
    // back to front, so the draw reads it in order. The barrier after simulate already made its writes
    // visible to compute. End wrote only the draw's arguments, which the sort neither reads nor writes,
    // so nothing stands between them, and the end barrier below covers the sort's write-back for the draw.
    if (lastInFrame)
    {
        WriteTimestamp(commandBuffer, frameIndex, 6);
        m_sortCount = 0;
        if (m_settings.sortBackToFront)
        {
            // The bound: the count read back, plus every request recorded since that frame: the other
            // slots' frames and this one's. A reset this frame leaves nothing from before.
            double bound = m_frameRequests;
            if (!m_resetThisFrame && !m_countKnown)
            {
                bound = static_cast<double>(m_settings.maxParticles);   // no count to start from: the whole pool
            }
            else if (!m_resetThisFrame)
            {
                bound += static_cast<double>(m_latest.aliveCount[m_latestList]);
                for (uint32_t slot = 0; slot < FRAMES_IN_FLIGHT; ++slot)
                {
                    if (slot != frameIndex) { bound += m_slotRequests[slot]; }
                }
            }
            const uint32_t count = static_cast<uint32_t>(std::min(bound, static_cast<double>(m_settings.maxParticles)));
            // Record pads the count itself and says what it sorted.
            m_sortCount = m_sort.Record(commandBuffer, 1 - current, static_cast<uint32_t>(m_settings.maxParticles), count,
                                        m_cameraTransform.translation, m_cameraTransform.Forward());
        }
    }
```

### A switch, and a clock

You want to switch the sort off, to see what it does. And a preset that covers should switch
it on by itself. The setting stands above `// Pool` in `ParticleSettings`:

```cpp
    // Sort (Chapter 55): draw the alive list back to front. A preset that covers turns it on.
    bool  sortBackToFront   = false;
```

Which looks cover? In `ParticlesDemo.cpp`, above the comment
`// Replaces the settings a preset names`:

```cpp
// Chapter 55, section 3. True when these settings draw particles that cover: the curves look with a
// coverage key above zero, or Chapter 21's look blended with premultiplied alpha. Covering particles are
// drawn in order, or they flicker.
static bool coversAnything(const ParticleSettings& settings)
{
    const ParticleCurve& coverage = settings.curves.coverage;
    if (settings.lookKind == LOOK_CHAPTER_21) { return settings.blend != 0; }
    return std::any_of(coverage.keys.begin(), coverage.keys.begin() + coverage.count,
                       [](const CurveKey& key) { return key.value > 0.0f; });
}
```

`applyPreset` uses it. The two lines take the place of the second line of its comment, and
the other one goes below the line for `paused`:

```cpp
// and Chapter 52's wind belong to the person at the panel, not to a look. Chapter 55: a preset that
// covers arrives sorted; one that only glows leaves Sort as it was.
```

```cpp
    applied.sortBackToFront  = coversAnything(applied) || settings.sortBackToFront;
```

<details>
<summary>The panel, and a seventh timestamp</summary>

In `ParticlesDemo.h`: the comment of `end`, a new time after `draw`, and one more timestamp
for each frame:

```cpp
    float end      = 0.0f;   // end; Chapter 55 moves the copy into the next interval
```

```cpp
    float sort     = 0.0f;   // Chapter 55: the sort (when on), the end barrier and the counter readback copy
```

```cpp
    static constexpr uint32_t TIMESTAMP_COUNT   = 7;   // per frame in flight (section 8); Chapter 55's after End
```

In `ReadResults`, in place of the three lines from `.end` to `.draw`:

```cpp
                .end      = milliseconds(2, 6),
                .ground   = milliseconds(3, 4),
                .draw     = milliseconds(4, 5),
                .sort     = milliseconds(6, 3),   // Chapter 55: written after End, before the sort
```

`drawParticlePanel` has one more parameter. And three lines take the place of the one that
begins with `ImGui::Text("  end/copy`. The third says how long the list was:

```cpp
                              EmissionSchedule& schedule, int& picked, uint32_t sortCount)
```

```cpp
            ImGui::Text("  end %.3f  sort/copy %.3f", timings.end, timings.sort);   // Chapter 55: sort/copy
            ImGui::Text("  scene %.3f  particles %.3f", timings.ground, timings.draw);
            ImGui::Text("  sorted %u entries", sortCount);   // Chapter 55: the padded size, 0 when off
```

The box, above the comment `// The counts stay in view;`. It says so when somebody has
switched the sort off although the look needs it:

```cpp
        // Chapter 55, section 3. Unsorted covering particles are shown only as the problem, and say so.
        pf::debug_panels::checkbox("Sort back to front", &settings.sortBackToFront);
        if (!settings.sortBackToFront && coversAnything(settings))
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.75f, 0.2f, 1.0f));
            ImGui::TextWrapped("Sort is off: these particles cover, so they flicker where they overlap. This is the order problem, not the look.");
            ImGui::PopStyleColor();
        }
```

And `Update` hands the length over:

```cpp
                                          m_queryPool != VK_NULL_HANDLE, m_windSources, m_schedule, picked,
                                          m_sortCount);
```

</details>

### Checkpoint 7: as few as will do

Build **Debug** again, and start with the cover test:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Debug /p:Platform=x64 /t:SandboxGame
if ($LASTEXITCODE -ne 0) { throw 'The game build failed.' }
& ./Build/Artifacts/Debug/SandboxGame/SandboxGame.exe --demo Particles --particle-preset cover-test --sky sun --clouds 0
```

- **Sort back to front** is ticked, because the preset covers. The panel says
  `sorted 1024 entries`: 400 puffs fit into one block.

  ![Two consecutive frames of the paused Cover test, sorted, side by side: a rising column of overlapping soft puffs, orange near its base and blue above, and the two frames are identical, every puff drawn the same way in both.](images/55-cover-test-sorted.png)

  Two frames, one after the other. Nothing has changed.
- Untick it. The puffs flicker, and a line in another color says why.
- The fountain with the colors of checkpoint 1: tick **Sort back to front**, for this preset
  does not do it by itself. Once five seconds have passed it says `sorted 16384 entries`.
  And with **Max particles** at 1,048,576? Try it. It does not change.
- `sort/copy` is the time that the sort takes, together with the copy of the counters.
  Untick the sort, and what is left is the copy.

---

## 4. Checking the sort

A picture that stands still is good news. But it only says that the order is always the
same. A sort that puts every particle into a *wrong* place, and always into the same one,
stands still as well.

So look at what the graphics card has really written. A button, **Check order**, copies one
sorted frame to the CPU.

**Work it out:** you get four things out of this frame: the list before the sort, the items
after it, the list after it, and how many are alive. What do you compare, so that no fault
gets through? Think of the order, of particles that got lost or came twice, of the
sentinels, and of the writing back. And which check do you do first, so that you do not
blame the sort for the fault of somebody else?

<details>
<summary>Check your answer</summary>

1. The list *before* the sort has no slot twice, and none outside the pool. If it does,
   somebody else has made a mistake, or the sort of an earlier frame.
2. Among the living, each item comes before the next. The CPU uses the same
   `particleSortLess` as the shader.
3. The slots in the items are those of the list before, each exactly once. Nobody is lost,
   nobody is there twice.
4. The list after the sort holds the slots of the items, in their order. And everything
   behind the living is a sentinel.

</details>

**Work it out:** all of these can be right, and the picture is still wrong. Name two such faults.

<details>
<summary>Check your answer</summary>

The keys could be measured in a wrong direction, or from front to back. Then the order is
perfect, and it is the wrong one. And the draw could be reading the *other* list. Then all
is well in the one that you check, and nobody uses it.

For both you have your eyes: a puff that is nearer must cover one that is farther. The
numbers see what the eye cannot, and the eye sees what the numbers do not say.

</details>

### Where the copies stand

The list before the sort has to be copied *before* the sort, in the middle of the step.
**Work it out:** which two barriers does this copy need? What came before it, and what comes
after it?

<details>
<summary>Check your answer</summary>

Before it, simulate has written the list. So: from `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE`
to `COPY`, `TRANSFER_READ`. After it, the sort writes the same list. That is a write after a
read, and it only has to wait: from `COPY`, `NONE` to `COMPUTE_SHADER`,
`SHADER_STORAGE_WRITE`.

</details>

The other three copies come after the last step, beside the copy of the counters. They need
nothing new: the barrier after End already lets a copy read, and the one behind the copies
already lets the CPU see them.

And two frames later, when the turn of this frame's slot comes again and its fence has been
waited for, `ReadResults` reads the buffer, and gives a verdict. (Chapter 20, section 9 did
the same with Life's numbers.)

<details>
<summary>The code in <code>ParticlesDemo.h</code></summary>

After `#include <cstdint>`, after `CreateTimestamps`, and at the end of the class:

```cpp
#include <string>
```

```cpp
    void                 ReadOrderCheck();           // Chapter 55, section 4
```

```cpp
    // Chapter 55, section 4: one check of the sort, from the keys the GPU sorted. The panel's button asks;
    // the next sorted frame copies the list before the sort, the sorted items, the list after it and the
    // counters into a host buffer of its own; that slot's next turn reads them and gives a verdict.
    struct OrderCheck
    {
        bool                             requested    = false;
        bool                             armed        = false;   // this frame records the copies
        bool                             pending      = false;   // recorded, waiting for its slot's fence
        uint32_t                         frameIndex   = 0;
        uint32_t                         list         = 0;       // the list sorted
        uint32_t                         maxParticles = 0;
        uint32_t                         count        = 0;       // the sort's padded size, n
        vulkan_graphics::AllocatedBuffer buffer;                 // before | items | after | counters
        std::string                      verdict;                // what the panel shows
    };
    OrderCheck m_orderCheck;
```

</details>

<details>
<summary>The verdict: <code>ReadOrderCheck</code></summary>

In `ParticlesDemo.cpp`, above `RecordCompute`. It includes the header of the network, after
`EmitterShapes.h`, and two more, after `<cstring>`:

```cpp
#include "Particles/ParticleSortNetwork.h"   // Chapter 55: the sort's size, comparison and sentinel
```

```cpp
#include <format>
#include <string>
```

```cpp
// Chapter 55, section 4. The verdict, from the GPU's own keys: the items in key order, their slots a
// permutation of the list before the sort, the list after it equal to the items' slots, and sentinels
// from the alive count to the padded size. Necessary, not sufficient (Chapter 21, section 2): it does
// not show that the keys measure depth from this camera, nor that the draw reads the list that was sorted.
void ParticlesDemo::ReadOrderCheck()
{
    OrderCheck&        check     = m_orderCheck;
    const uint32_t     maxCount  = check.maxParticles;
    const VkDeviceSize listBytes = sizeof(uint32_t) * static_cast<VkDeviceSize>(maxCount);
    const VkDeviceSize itemBytes = sizeof(uint32_t) * 2 * static_cast<VkDeviceSize>(check.count);
    std::vector<uint32_t> data((2 * listBytes + itemBytes + sizeof(ParticleCounters)) / sizeof(uint32_t));
    check.pending = false;
    if (auto result = readBuffer(m_vulkan, check.buffer, data.data(), data.size() * sizeof(uint32_t)); !result)
    {
        check.verdict = std::format("Check order: the readback failed: {}", result.message());
        destroyBuffer(m_vulkan, check.buffer);
        return;
    }
    destroyBuffer(m_vulkan, check.buffer);

    const uint32_t* before = data.data();
    const uint32_t* items  = before + maxCount;            // (key, slot) pairs
    const uint32_t* after  = items + 2 * check.count;
    ParticleCounters counters{};
    std::memcpy(&counters, after + maxCount, sizeof(counters));
    const uint32_t alive = counters.aliveCount[check.list];

    // The list before the sort first, so a fault already in it is not blamed on this frame's sort. An earlier
    // frame's sort may have put it there: a list written back with a slot twice is simulated, and kept, twice.
    std::string problem;
    if (alive > maxCount || alive > check.count)
    {
        problem = std::format("{} alive, but the pool holds {} and the sort took {}", alive, maxCount, check.count);
    }
    std::vector<uint8_t> state(maxCount, 0);   // 1: in the list before the sort; 2: and in the sorted items
    for (uint32_t i = 0; i < alive && problem.empty(); ++i)
    {
        if (before[i] >= maxCount || state[before[i]] != 0)
        {
            problem = std::format("the list before the sort already holds slot {} twice or outside the pool, at {} (simulate's, or an earlier frame's sort)", before[i], i);
        }
        else { state[before[i]] = 1; }
    }
    for (uint32_t i = 0; i < alive && problem.empty(); ++i)
    {
        const uint32_t key = items[2 * i], slot = items[2 * i + 1];
        if (i > 0 && !particleSortLess(items[2 * i - 2], items[2 * i - 1], key, slot)) { problem = std::format("out of order at {}", i); }
        else if (slot >= maxCount || state[slot] != 1) { problem = std::format("slot {} at {} was not once in the list before the sort", slot, i); }
        else if (after[i] != slot) { problem = std::format("the list after the sort differs from the items at {}", i); }
        else { state[slot] = 2; }
    }
    for (uint32_t i = alive; i < check.count && problem.empty(); ++i)
    {
        if (items[2 * i] != PARTICLE_SORT_SENTINEL || items[2 * i + 1] != PARTICLE_SORT_SENTINEL) { problem = std::format("no sentinel at {}", i); }
    }
    check.verdict = problem.empty()
        ? std::format("Check order: {} particles in key order, a permutation; {} sentinels after them.", alive, check.count - alive)
        : std::format("Check order FAILED: {}.", problem);
    Log::info(check.verdict.c_str());
}
```

`ReadResults` calls it first of all, below the comment `// ... Neither call waits.`:

```cpp
    // Chapter 55, section 4: nor does reading a Check order this slot recorded. It goes first, so the
    // early return below cannot skip it.
    if (m_orderCheck.pending && m_orderCheck.frameIndex == frameIndex) { ReadOrderCheck(); }
```

</details>

<details>
<summary>The copies, and the buffer for them</summary>

A buffer can only be copied from if it was made for that. So `CreateBuffers` gives the alive
lists one more usage, in place of their line:

```cpp
        { &m_aliveLists, sizeof(uint32_t) * PARTICLE_CAPACITY * 2,
          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT },    // Chapter 55: Check order copies them
```

The demo's own `Record` makes a buffer when somebody has asked, above the comment
`// 3. Sections 3 and 4: emit, simulate, ...`:

```cpp
    // Chapter 55, section 4: a check asked for and the sort on, with none waiting: this frame records it,
    // into a host buffer sized for the pool in use. The sort happens only in the frame's last step.
    if (!m_settings.sortBackToFront) { m_orderCheck.requested = false; }   // asked for a sort that is off: dropped
    if (m_orderCheck.requested && !m_orderCheck.pending)
    {
        m_orderCheck.requested    = false;
        m_orderCheck.verdict      = "Check order: checking the next frame...";
        m_orderCheck.maxParticles = static_cast<uint32_t>(m_settings.maxParticles);
        const VkDeviceSize listBytes = sizeof(uint32_t) * static_cast<VkDeviceSize>(m_orderCheck.maxParticles);
        // The items: the most Record returns for a count held to the pool in use, which is the pool padded.
        const VkDeviceSize itemBytes = sizeof(uint32_t) * 2 * particleSortSize(m_orderCheck.maxParticles, PARTICLE_CAPACITY);
        m_orderCheck.buffer = createReadbackBuffer(m_vulkan, 2 * listBytes + itemBytes + sizeof(ParticleCounters));
        m_orderCheck.armed  = m_orderCheck.buffer.buffer != VK_NULL_HANDLE;
        if (!m_orderCheck.armed) { m_orderCheck.verdict = "Check order: could not create its readback buffer."; }
    }
```

`RecordStep` copies the list before the sort, below the line with `const uint32_t count`,
and notes the length of the list after the call of `m_sort.Record`:

```cpp
            // Chapter 55, section 4. Check order's first copy: the list as simulate left it. Simulate's
            // compute writes before the copy reads them; the copy's read before the write-back writes
            // the list again, which needs only the order, so no access is named on the copy's side.
            if (m_orderCheck.armed)
            {
                const VkDeviceSize listBytes = sizeof(uint32_t) * static_cast<VkDeviceSize>(m_settings.maxParticles);
                memoryBarrier(commandBuffer,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
                const VkBufferCopy before{ .srcOffset = (1 - current) * listBytes, .dstOffset = 0, .size = listBytes };
                vkCmdCopyBuffer(commandBuffer, m_aliveLists.buffer, m_orderCheck.buffer.buffer, 1, &before);
                memoryBarrier(commandBuffer,
                              VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_NONE,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
                m_orderCheck.list = 1 - current;
            }
```

```cpp
            if (m_orderCheck.armed) { m_orderCheck.count = m_sortCount; }
```

`RecordCompute` does the other three, below its copy of the counters:

```cpp
    // Chapter 55, section 4. Check order's other copies: the sorted items, the list after the
    // write-back, and the counters. The last step's end barrier already made the sort's writes visible
    // to copies, and the barrier below makes these copies visible to the host, as the counters' copy.
    if (m_orderCheck.armed)
    {
        const VkDeviceSize listBytes  = sizeof(uint32_t) * static_cast<VkDeviceSize>(m_orderCheck.maxParticles);
        const VkDeviceSize itemBytes  = sizeof(uint32_t) * 2 * static_cast<VkDeviceSize>(m_orderCheck.count);
        const VkBufferCopy items{ .srcOffset = 0, .dstOffset = listBytes, .size = itemBytes };
        const VkBufferCopy after{ .srcOffset = m_orderCheck.list * listBytes, .dstOffset = listBytes + itemBytes,
                                  .size = listBytes };
        const VkBufferCopy counters{ .srcOffset = 0, .dstOffset = 2 * listBytes + itemBytes, .size = sizeof(ParticleCounters) };
        vkCmdCopyBuffer(commandBuffer, m_sort.Items(), m_orderCheck.buffer.buffer, 1, &items);
        vkCmdCopyBuffer(commandBuffer, m_aliveLists.buffer, m_orderCheck.buffer.buffer, 1, &after);
        vkCmdCopyBuffer(commandBuffer, m_counters.buffer, m_orderCheck.buffer.buffer, 1, &counters);
        m_orderCheck.armed      = false;
        m_orderCheck.pending    = true;
        m_orderCheck.frameIndex = frameIndex;
    }
```

And `Teardown` throws away what is still under way, below `m_sort.Shutdown();`:

```cpp
    destroyBuffer(m_vulkan, m_orderCheck.buffer);   // Chapter 55: a check still waiting is dropped
    m_orderCheck.pending = m_orderCheck.armed = m_orderCheck.requested = false;
    m_orderCheck.verdict.clear();   // and the panel's line: a dropped check gives no verdict
```

</details>

<details>
<summary>The button</summary>

`drawParticlePanel` gets two more parameters:

```cpp
                              EmissionSchedule& schedule, int& picked, uint32_t sortCount,
                              bool& checkOrder, const std::string& orderVerdict)
```

The button stands below the line that warns. (The first two lines of this are there already.)

```cpp
            ImGui::PopStyleColor();
        }
        // Chapter 55, section 4: checks the next sorted frame's order from the GPU's own keys.
        if (settings.sortBackToFront && ImGui::Button("Check order")) { checkOrder = true; }
        if (!orderVerdict.empty()) { ImGui::TextWrapped("%s", orderVerdict.c_str()); }
```

`Update` hands them over:

```cpp
                                          m_sortCount, m_orderCheck.requested, m_orderCheck.verdict);
```

</details>

### Checkpoint 8: a verdict

Build **Debug** once more, start with the cover test, and press **Check order**. After a
moment there is a line like this, on the panel and in the log. (The numbers are those that
are alive just then.)

```text
Check order: 402 particles in key order, a permutation; 622 sentinels after them.
```

  ![The Particles panel on the Cover test: the GPU times on three lines, then "sorted 1024 entries", the Sort back to front box ticked, the Check order button, and under it the verdict "Check order: ... particles in key order, a permutation; ... sentinels after them."](images/55-check-order.png)

Press it while you go round the puffs, and with the fountain, where thousands are sorted
across the blocks.

**Now take out the other kind of waiting.** Here, too, a sentinel can end up in the list twice.
So first put checkpoint 6's safety line back into the write back. Then, in
`ParticleSort.comp.glsl`, in the loop over the steps of a block, take the second `barrier()`
out, the one with the comment `// this step's writes before ...`. **Predict:** what does
validation say? And what does **Check order** say to the fountain, once it has 12,000 dots?
Then put it back, and take the safety line out.

<details>
<summary>What happens</summary>

Validation says nothing. It watches the memory *between* two commands, and this is the
memory inside of one.

The fountain fails. On both graphics cards on which this was tried the verdict began with
`Check order FAILED: the list before the sort already holds slot ... twice`. *Before* the
sort: the sort of the last frame has written one slot twice into the list, simulate has kept
both, and from then on they stay.

The smoke of page 2, with 176 puffs in a single block, passed on both cards, and your cover
test may pass, too. So a fault that you do not see with a few hundred can still be there.
Always try it with many.

</details>

<details>
<summary>What the sort costs, on two graphics cards</summary>

`sort/copy` in Release, with about 200 puffs of the smoke that comes on page 2. The last
column was forced, with a list as long as the whole pool.

| GPU | Sort off (the counters' copy) | Padded size 1,024 (3 dispatches) | Padded size 65,536 (30 dispatches) |
| --- | --- | --- | --- |
| RTX 5090 | 0.006 ms | 0.019 ms | 0.066 ms |
| Radeon 2-CU iGPU | 0.006 ms | 0.12 ms | 1.5 ms |

So it is worth while to find out how many there really are.

</details>

Next in this chapter: [Part 3 — Smoke](SortedSmokeFlipbook.md).
