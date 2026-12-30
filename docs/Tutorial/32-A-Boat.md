# 32 — A Boat

**Goal:** a boat in the sea of Chapters 30 and 31. The waves lift it, tilt it and turn it,
because it is moved by the same water that you see. The arrow keys steer it, its hull throws
spray and leaves a trail of foam, and a camera follows it. **Part 1** (sections 1–2) makes
it float. **Part 2** (sections 3–4) makes it sail.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, in section 1 | One line | A boat, nailed down |
| 2, in section 1 | A place for the boat on the graphics card, and a pass that moves it | A cork |
| 3, end of section 1 | Twelve columns of water | A boat that has weight |
| 4, in section 2 | A push that turns | It tilts with the waves |
| 5, in section 2 | Water that holds it back | It lies in the water |
| [6, end of section 2](#boat-floating-checkpoint) | Smaller steps | A slow computer, and a boat that stands it |
| 7, in section 3 | An engine and a rudder | You sail it |
| 8, in section 3 | A camera that follows | The boat stays in the picture |
| 9, in section 3 | A wall around the rock | It does not sail through the stone any more |
| 10, end of section 3 | Sixteen points that sail along | Spray at the hull, and a trail of foam |
| [11, end of section 4](#boat-under-way-checkpoint) | A look at the numbers before each frame | All of it together |

**ROADMAP:** step 21+. Chapter 31's demo grows once more.

**Module:** `pf::demos::sea`, in `Source/PillowFort/Demos/Sea/`. The boat is one more thing
in Chapter 31's `SeaObjects`. One shader is new, `Shaders/Sea/SeaBoat.comp.glsl`. The engine
does not change.

**Math:** [the index's table](../VulkanTutorial.md#the-math-chapter-by-chapter) lists what is taught here: why things float (section 1),
how a force turns a body, how fast one of its points moves, and how a quaternion turns
(section 2).

**Prerequisites:** Chapter 31, built and running. From earlier chapters:

- Chapter 10: [section 3](10-Cameras-And-Depth.md#3-where-a-thing-is-transform) (a rotation as a quaternion), [section 8](10-Cameras-And-Depth.md#8-the-cube-field) (the cross
  product; its numbers are in [Chapter 12, section 5](12-Scene-Graph.md#5-the-camera-becomes-a-node)), and sections [6](10-Cameras-And-Depth.md#6-turning-a-camera-yaw-pitch-and-the-orbit-controller) and [12](10-Cameras-And-Depth.md#12-both-controllers-and-their-panel)
  for the camera that follows (the orbit controller, and `Select`).
- [Chapter 11, section 13](11-Meshes.md#13-how-normals-move-the-normal-matrix): the transpose of a rotation is its inverse.
- [Chapter 20, section 9](20-Compute-Fundamentals.md#9-reading-results-back-without-stalling): numbers that come back to the CPU, two frames late.
- [Chapter 21, section 3](21-GPU-Particles.md#3-the-passes): semi-implicit Euler, one step at a time.
- [Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer): the three questions behind a barrier.

Section 1 adds a file, so rerun `GenerateProjects.bat` there.

---

## What you are actually writing

![Side view of the goal: the rock from Chapter 31 with its spray, and to its right the boat, which pitches, rolls and heaves on the waves and is driven by the arrow keys. Spray flies at its bow when it drops into a wave, and a wake of foam fades behind it.](images/the-boat-and-the-rock.svg)

> **Jump:** until now the graphics card kept pictures from one frame to the next, and long
> lists in which no single entry matters. The boat is *one* thing, and only the graphics
> card knows where it is. The CPU hears of it two frames later. So nothing on the CPU can
> push the boat. It can only send wishes, like "more throttle".

The boat has a pass of its own, `SeaBoat.comp.glsl`, with a single invocation. All the rest
are small changes in Chapter 31's files. Appendix A has the shader and the largest functions
as they end.

<details>
<summary>The files of this chapter, and where each changes</summary>

| File | What changes | Section |
| --- | --- | --- |
| `Shaders/Sea/SeaBoat.comp.glsl` | new: the pass that moves the boat | 1 to 3 |
| `Shaders/Sea/SprayTypes.h` | the state of the boat, its small steps, the points at its hull | 1 to 3 |
| `Demos/Sea/SeaObjects.h`, `.cpp` | a boat beside the rock | 1 to 4 |
| `Shaders/Sea/SeaProp.vert.glsl`, `SeaPropShadow.vert.glsl` | a matrix that comes from the graphics card | 1 |
| `Shaders/Sea/SprayImpact.comp.glsl` | sixteen more points, and the trail | 3 |
| `Demos/Sea/SeaDemo.h`, `.cpp` | the keys, the camera, and the clock of the sea | 3, 4 |
| `Assets/Scenes/Boat.usda` | the boat; it is there already | 1 |

</details>

---

<a id="boat-floating"></a>

# Part 1 — Floating (sections 1–2)

## 1. Floating

The boat is a file, `Assets/Scenes/Boat.usda`: a hull, 6.2 m long and 2.4 m wide, with a deck
and a cabin. Its bow points to −Z. Its origin is its centre of mass, 0.25 m above the
bottom and 0.85 m below the deck.

It starts 25 m to the right of the rock, and 30 m nearer to you. At the top of
`SeaObjects.cpp`, after `ObjectReadback`:

```cpp
// Chapter 32 section 1: where the boat starts, and which way it points, in radians about +Y: 0 points its bow
// along -Z, as the camera starts. 25 m to the right of the rock and 30 m nearer the camera.
constexpr glm::vec4 BOAT_START{ 25.0f, 0.0f, -40.0f, 0.0f };
```

Chapter 31's `LoadProp` takes a second file as it is. In `Initialize`, after the rock:

```cpp
    // For now: the boat stands where it starts.
    const glm::mat4 boatPlacement = glm::translate(glm::mat4(1.0f), glm::vec3(BOAT_START));
    if (auto result = LoadProp(scenesDirectory() / "Boat.usda", boatPlacement); !result) { return result; }
```

### Checkpoint 1: nailed down

Build and run, with "Sun sky". Fly to about (25, 3, −25), and look ahead. There is your
boat, with materials and a shadow. The waves run right through its hull, and wash over the
deck.

It needs a new place and a new tilt in each frame, and they have to come from the water under it.

### Who moves it?

The water is on the graphics card. So there are two ways. You bring the height of the water
at a few points to the CPU, as Chapter 31 did with its curve, and move the boat there. Or
you move the boat where the water is.

**Work it out:** what comes to the CPU is two frames old. A crest of these waves runs at 10
m/s. How far has it gone since, at 60 frames a second? And on a slow computer, at 10?

<details>
<summary>Check your answers</summary>

33 cm, and 2 m. At 60 frames a second nobody would see it. At 10 the boat sinks into the
crests and hangs over the troughs.

</details>

So this boat is moved by the graphics card, in the same frame and with the same maps that
the water is drawn with. That has its price: now it is the *CPU* that hears of the boat two
frames late. For a camera and for a number on the panel that is good enough. A game whose
rules need the boat at once would go the other way ([Where to go from here](#where-to-go-from-here)).

### A place for it on the graphics card

What has to last from frame to frame is a struct, in `SprayTypes.h`, below `SprayRequest`:

```c
/* Chapter 32 section 1. The boat, as the GPU keeps it from frame to frame (std430, 144 bytes). */
struct BoatState
{
    mat4 model;                 /*   0: boat to world, for its vertex shader */
    vec4 position;              /*  64: xyz its middle, metres; w unused */
    vec4 orientation;           /*  80: a unit quaternion, xyz then w */
    vec4 velocity;              /*  96: xyz metres per second; w unused */
    vec4 angularVelocity;       /* 112: xyz radians per second, about world axes; w unused */
    vec4 status;                /* 128: x the hull's fraction under water; y speed, m/s; zw unused */
};
```

and its check, below that of `SprayRequest`:

```c
    static_assert(sizeof(BoatState) == 144, "BoatState layout drifted.");
```

The place, the orientation and the two velocities are what the next frame goes on from. The
matrix is for the vertex shader, and the status for the panel.

`SeaObjects.h` gets:

```cpp
    // SeaObjects.h, in SeaObjectSettings, after foamFade
    bool  boat           = true;     // Chapter 32 section 1: the boat is in the sea

    // in PropPart, after doubleSided
    bool      boat = false;           // Chapter 32 section 1: placed by the GPU's boat state, on top of `model`

    // in the class: LoadProp gets a third parameter
    InitializationResult LoadProp(const std::filesystem::path& file, const glm::mat4& placement, bool boat);

    // at the end of the class
    vulkan_graphics::AllocatedBuffer m_boatState;   // BoatState (Chapter 32 section 1)
    VkPipeline            m_boatPipeline   = VK_NULL_HANDLE;   // Chapter 32
```

`LoadProp` has to know which parts belong to the boat. Its first line becomes

```cpp
InitializationResult SeaObjects::LoadProp(const std::filesystem::path& file, const glm::mat4& placement, bool boat)
```

and each part that it makes gets one more line, after `.doubleSided`:

```cpp
            .boat    = boat,
```

In `Initialize`, both files are loaded like this now. The boat has no placement of its own any more:

```cpp
    // Section 2: the rock where SprayTypes.h says it stands. Chapter 32: the boat, where its state puts it.
    const glm::mat4 rockPlacement = glm::translate(glm::mat4(1.0f), glm::vec3(SPRAY_ROCK_X, SPRAY_ROCK_Y, SPRAY_ROCK_Z));
    if (auto result = LoadProp(scenesDirectory() / "Rock.usda", rockPlacement, false); !result) { return result; }
    if (auto result = LoadProp(scenesDirectory() / "Boat.usda", glm::mat4(1.0f), true); !result) { return result; }
```

**Write it:** a buffer for one `BoatState`, a set and a pipeline.

- The buffer is `m_boatState`. The pass writes it, and later it is copied to the CPU.
- It is binding 4 of the probe set, the number that Chapter 31 has left free. The pass is
  not the only one that reads it: the boat's *vertex* shader will, too.
- The pipeline of `Sea/SeaBoat.comp.spv` is one more row in the table of passes.

<details>
<summary>All the pieces</summary>

```cpp
    // CreateBuffersAndImages, after m_requests
    m_boatState = createBuffer(m_context.vulkan, sizeof(BoatState),
                               VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, false);

    // and the test below it
    if (m_probes.buffer == VK_NULL_HANDLE || m_requests.buffer == VK_NULL_HANDLE || m_boatState.buffer == VK_NULL_HANDLE)

        // CreateProbeSet, in bindings, between 3 and 5
        { 4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,         1, compute | VK_SHADER_STAGE_VERTEX_BIT, nullptr },

    // before writes
    const VkDescriptorBufferInfo boat{ m_boatState.buffer, 0, VK_WHOLE_SIZE };

        // in writes, between 3 and 5
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m_probeSet, .dstBinding = 4, .descriptorCount = 1,
          .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &boat },

        // CreatePipelines, the last row of passes
        { &m_boatPipeline,   "Sea/SeaBoat.comp.spv" },         // Chapter 32 section 1

    // Shutdown, the list of pipelines
    VkPipeline* pipelines[] = { &m_boatPipeline, &m_resolvePipeline, &m_fadePipeline, &m_impactPipeline };

    // before m_requests
    destroyBuffer(m_context.vulkan, m_boatState);
```

</details>

### A cork

`Shaders/Sea/SeaBoat.comp.glsl`. For now it asks the sea how high the water is at the middle
of the boat, and puts the boat there:

```glsl
// Shaders/Sea/SeaBoat.comp.glsl - one invocation moves the boat by one frame (Chapter 32): buoyancy
// at points under its hull (section 1), drag and a rigid body's motion (section 2), and the engine
// and the rudder (section 3). It runs on the GPU because the water it floats on is there.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "SprayTypes.h"
#include "SeaWater.glsl"   // set 0, bindings 0-2: the sea's displacement maps

layout(local_size_x = 1) in;

layout(set = 0, binding = 4, std430) buffer BoatBuffer { BoatState boat; };

layout(push_constant) uniform PushConstants
{
    SprayParameters spray;
};

void main()
{
    if ((spray.flags & SPRAY_FLAG_RESET) != 0u)
    {
        // At its start, at rest.
        boat.position = vec4(spray.boatStart.xyz, 0.0);
        boat.velocity = vec4(0.0);
    }

    // For now: a cork. Its middle is always where the water is.
    vec3 position = boat.position.xyz;
    vec3 velocity = vec3(0.0);
    position.y    = seaHeight(position.xz, spray.patchSizes, spray.weights);

    // What the boat's vertex shader and the panel read, this frame.
    mat3 rotation = mat3(1.0);   // for now: it never turns
    boat.model    = mat4(vec4(rotation[0], 0.0), vec4(rotation[1], 0.0), vec4(rotation[2], 0.0), vec4(position, 1.0));
    boat.position = vec4(position, 0.0);
    boat.velocity = vec4(velocity, 0.0);
    boat.status   = vec4(0.0);
}
```

`PackSpray` sends the start, after `.weights`:

```cpp
        .boatStart      = BOAT_START,
```

In `RecordSimulation` this is step 3. The boat and the foam of step 2 do not touch anything
in common, so one barrier behind both is enough. In place of the barrier that ends step 2:

```cpp
    // 3. Chapter 32 section 1: the boat moves. It touches nothing the fade does, so the two share the barrier.
    //    After a reset it runs even with the boat out of the sea, so that its state holds real numbers.
    if (m_settings.boat || m_reset)
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_boatPipeline);
        vkCmdDispatch(commandBuffer, 1, 1, 1);
    }
    computeToComputeBarrier(commandBuffer);
```

And the matrix goes to the vertex shader. In step 6, below the foam's hand-over:

```cpp
    //    Chapter 32 section 1: the boat's state to the boat's vertex shader and the readback copy.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_COPY_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_TRANSFER_READ_BIT);
```

(The copy to the CPU comes in a minute.) This barrier is in [Chapter 4's appendix](04-Commands-And-Synchronization.md#appendix-barriers-the-later-chapters-add), as "32's boat".

**And the way back?** The next frame writes into the same buffer, while the vertex shaders
of this one may still read it. What stops it?

<details>
<summary>Check your answer</summary>

Step 1. Its barrier is for all buffers, and it waits for the vertex shaders and the copies
of the frame before. So you have nothing to add.

</details>

### Drawn where the graphics card has put it

The parts of the boat take their matrix out of the buffer, and the rock's keep the one from
the push constants. For this the field `boat` has been in Chapter 31's `PropParameters` from
the start. In **both** `SeaProp.vert.glsl` and `SeaPropShadow.vert.glsl`, above the push
constants:

```glsl
// Set 2: the probe set, for the boat's state. Set 1 stays the material's.
layout(set = 2, binding = 4, std430) readonly buffer BoatBuffer { BoatState boat; };
```

and in place of the first line of `main`:

```glsl
    mat4 model = prop.boat != 0u ? boat.model * prop.model : prop.model;
```

So the shadow is drawn with this frame's matrix as well, and stays under the hull.

The pipelines of the props get a third set. In `CreatePipelines`, `setLayouts`, `propRange`
and `propLayoutInfo` become:

```cpp
    const VkDescriptorSetLayout setLayouts[] = {
        m_sceneRenderer->FrameSetLayout(), m_sceneRenderer->MaterialSetLayout(), m_probeSetLayout };
    const VkPushConstantRange propRange{ VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(PropParameters) };
    const VkPipelineLayoutCreateInfo propLayoutInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 3,
        .pSetLayouts = setLayouts,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges = &propRange,
    };
```

**Write it:** `RecordDraw` and `RecordShadowCasters` bind the probe set as set 2. They leave
out the parts of the boat if it is not in the sea (`m_settings.boat`), and they tell the
shader which parts are the boat's.

<details>
<summary>The pieces</summary>

```cpp
    // RecordDraw and RecordShadowCasters, both, after BindFrameSet
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_propLayout, 2, 1, &m_probeSet, 0, nullptr);

        // both, first in the loop
        if (part.boat && !m_settings.boat) { continue; }

            // RecordDraw, in PropParameters, after .model
            .boat = part.boat ? 1u : 0u,

        // RecordShadowCasters: .boat stands between the other two, as in the struct
        const PropParameters prop{ .model = part.model, .boat = part.boat ? 1u : 0u, .cascade = cascade };
```

</details>

### Checkpoint 2: a cork

Run `GenerateProjects.bat`, build and run. The boat goes up and down now, and it is always
*on* the water.

**What is wrong with it?** Look at a steep wave, and at the deck.

<details>
<summary>Check your answer</summary>

It stays level, however steep the water is. And it has no weight. Its middle is exactly
where the water is, in every frame, as if it were glued to it. A real boat lies *in* the
water, comes a little late, and goes a little too far.

</details>

If the boat stands at the origin, or is not there at all, its parts do not say that they are
the boat's, or nobody binds set 2.

### What the CPU hears of it

The next steps are easier to judge with numbers. Chapter 31 copies the counters of the spray
to the CPU in each frame. The boat goes along in the same buffer. `ObjectReadback` gets a
second half:

```cpp
// Section 4: what one readback buffer holds. The spray's counters and, from Chapter 32 section 1, the
// boat, for the panel and the camera.
struct ObjectReadback
{
    particles::ParticleCounters counters;
    BoatState                   boat;
};
```

**Write it:** one more copy in step 7 of `RecordSimulation`, and `ReadResults` keeps what
has arrived, in `m_boat`. `m_haveBoat` says whether that has ever happened.

<details>
<summary>The pieces</summary>

```cpp
    // RecordSimulation, step 7, after counterRegion
    const VkBufferCopy boatRegion{ .srcOffset = 0, .dstOffset = offsetof(ObjectReadback, boat), .size = sizeof(BoatState) };

    // and after the copy of the counters
    vkCmdCopyBuffer(commandBuffer, m_boatState.buffer, m_readback[frameIndex].buffer, 1, &boatRegion);

        // ReadResults, after m_counters
        m_boat     = latest.boat;
        m_haveBoat = true;

    // Shutdown, at its end
    m_haveBoat = false;

    // SeaObjects.h, after m_counters
    BoatState                   m_boat{};                // two frames old, too
    bool                        m_haveBoat    = false;   // m_boat holds something read back
```

</details>

And at the end of the window "Rock and boat":

```cpp
        ImGui::SeparatorText("Boat (Chapter 32)");
        ImGui::Checkbox("Boat", &m_settings.boat);
        if (m_haveBoat)
        {
            ImGui::Text("Speed %.1f m/s", m_boat.status.y);
            ImGui::Text("%.0f%% of the hull under water", 100.0f * m_boat.status.x);
        }
```

### Why things float

A body in water is pushed up by the **weight of the water that it pushes aside**. That is
Archimedes' principle:

$$
F = \rho \thinspace g \thinspace V
$$

ρ is the density of the water, 1025 kg/m³ for the sea. *g* is 9.81 m/s², and *V* is the
volume that is under water. For a hull in waves, this volume has a new and awkward shape in
each frame. So the hull is cut into **columns**. Twelve points lie under it, and each stands
for a column of 1.2 m². If a point is *d* deep in the water, its column pushes aside 1.2 m²
· *d* of water, and it is pushed up by the weight of that.

**Work it out:** the boat weighs 4,000 kg. How deep does each of the twelve columns stand in
calm water?

<details>
<summary>Check your answer</summary>

The weight is 4,000 · 9.81 = 39,240 N. A column is pushed up with 1025 · 9.81 · 1.2 = 12,066
N for each metre that it is deep. So the depths of all twelve have to add up to 3.25 m, and
each one is 0.27 m.

</details>

A column has an end at the top, too. The hull is 1.1 m high. When a point is deeper than
that, the deck is under water, and it does not push aside any more. And a point above the
water pushes nothing.

<a id="ch32-a-floating-body-with-a-measurable-equilibrium"></a>

### Attempt CH32-a-floating-body-with-a-measurable-equilibrium: twelve columns

These go below the push constants of `SeaBoat.comp.glsl`:

```glsl
const float GRAVITY       = 9.81;      // m/s^2
const float WATER_DENSITY = 1025.0;    // kg/m^3, sea water
const float BOAT_MASS     = 4000.0;    // kg
const float HULL_DEPTH    = 1.1;       // metres from the keel to the deck: no column is deeper
const float POINT_AREA    = 1.2;       // m^2 of hull bottom each point stands for

// Twelve points under the hull, in the boat's own space: bow along -Z, the keel at y = -0.25. The
// origin is the boat's centre of mass, low in the hull where the engine sits.
const vec3 HULL_POINTS[12] = vec3[](
    vec3(-0.5, -0.25, -2.2), vec3(0.0, -0.25, -2.2), vec3(0.5, -0.25, -2.2),
    vec3(-0.8, -0.25, -0.8), vec3(0.0, -0.25, -0.8), vec3(0.8, -0.25, -0.8),
    vec3(-0.8, -0.25,  0.6), vec3(0.0, -0.25,  0.6), vec3(0.8, -0.25,  0.6),
    vec3(-0.8, -0.25,  2.0), vec3(0.0, -0.25,  2.0), vec3(0.8, -0.25,  2.0));
```

And this takes the place of the cork:

```glsl
    vec3  position        = boat.position.xyz;
    vec3  velocity        = boat.velocity.xyz;
    float underwater      = 0.0;
    uint  substeps        = 1u;   // for now: one step for the whole frame
    float h               = spray.deltaTime / float(substeps);

    for (uint substep = 0u; substep < substeps; ++substep)
    {
        vec3 force    = vec3(0.0, -BOAT_MASS * GRAVITY, 0.0);   // its weight, at its middle
        underwater    = 0.0;

        // 1. The columns: yours.

        // 3. Semi-implicit Euler (Chapter 21 section 3): the velocity first, and the place with it.
        velocity += force / BOAT_MASS * h;
        position += velocity * h;
    }
```

with the last line of `main` as

```glsl
    boat.status   = vec4(underwater, length(velocity.xz), 0.0, 0.0);
```

The loop runs once for now. It is there because section 2 will need it.

Your part is where it says "yours": go over the twelve points, add up what pushes the boat,
and give `underwater` the share of the hull that is under water, from 0 to 1. The boat does
not turn yet, so a point is simply `position` plus its place under the hull.

**Acceptance:** Checkpoint 3.

**Transfer:** you load 1,000 kg more. How much deeper does the boat lie?

<details>
<summary>Hint 1: how deep is a point?</summary>

As deep as the water stands above it: `seaHeight` at its x and z, less its own y.

</details>

<details>
<summary>Hint 2: two ends</summary>

`clamp` between 0 and `HULL_DEPTH`.

</details>

<details>
<summary>Hint 3: the share</summary>

A column is under water by its depth divided by `HULL_DEPTH`. The share of the hull is the
mean of the twelve.

</details>

<details>
<summary>Worked solution: the columns</summary>

```glsl
        // 1. Buoyancy at each point: Archimedes, a column at a time.
        for (int i = 0; i < 12; ++i)
        {
            vec3  offset = HULL_POINTS[i];   // for now: the boat never turns
            vec3  point  = position + offset;
            float depth  = clamp(seaHeight(point.xz, spray.patchSizes, spray.weights) - point.y, 0.0, HULL_DEPTH);
            float wet    = depth / HULL_DEPTH;

            // The weight of the water the column pushes aside, pushing back up.
            vec3 lift = vec3(0.0, WATER_DENSITY * GRAVITY * POINT_AREA * depth, 0.0);

            force      += lift;
            underwater += wet / 12.0;
        }
```

**The transfer.** All columns together have 14.4 m². 1,000 kg are 0.98 m³ of sea water, and
0.98 / 14.4 = 0.068 m. It lies 7 cm deeper.

</details>

### Checkpoint 3: it has weight

Build and run. First make the sea calm: in the window "Sea", take the tick from **Swell**,
and set **Wind speed** to 1 and **Energy x** to 0.25. Then press "Start again" in "Rock and
boat".

**Predict:** which number stands at "of the hull under water"?

<details>
<summary>Check your prediction</summary>

0.27 m of 1.1 m is 25 %. The number goes up and down around it, by about 3.

</details>

The boat bobs, and it does not stop. Nothing slows it down.

**Work it out:** it is pushed back the harder, the further it is from its place. A weight on
a spring does the same, and there is one rule for both. Think of a point that runs round a
circle, once for each time up and down. With a push of *k* for each metre and the mass *m*,
it turns by √(*k*/*m*) radians in a second. Once round is 2π. How long does the boat take
to go up and down once?

<details>
<summary>Check your answer</summary>

All twelve columns together push with 12 · 12,066 = 144,800 N for each metre. Divided by
4,000 kg that is 36, and √36 = 6 radians a second. 2π / 6 is about one second. Count it on
the screen.

</details>

Now bring the waves back: **Swell** on, wind 12, energy 2. The boat is late now when a wave
comes. It dips in and jumps up. But it is still as level as a table. What pushes at the bow
only lifts it, and never tilts it.

If the boat sinks and does not come back, the push has the wrong sign, or `depth` has. If it
hangs in the air, look at `underwater`: at 0 % there is only weight.

---

## 2. One rigid body

A boat does not bend. It moves as one solid thing, a **rigid body**. Two things say where it
is, its place and its orientation. Two more say how it moves: its velocity, and its
**angular velocity**. That is an arrow as well. It lies along the axis about which the body
turns, and it is as long as the body turns fast, in radians a second.

### A force does two things

**It moves the body.** All forces add up, wherever they push, and the sum divided by the
mass is the acceleration. That is what the boat does already.

**It turns the body,** unless it pushes right at the centre of mass. How hard it turns is
called its **torque**: the cross product of the arrow *r*, from the centre to the place
where it pushes, and the force *F*.

$$
\tau = r \times F
$$

The result is the axis about which the body wants to turn. Point your right thumb along it,
and your fingers show the direction of the turn. (How its three numbers are worked out is in
[Chapter 12, section 5](12-Scene-Graph.md#5-the-camera-becomes-a-node).)

**Work it out:** a wave comes under the bow. The middle point there is at *r* = (0, −0.25,
−2.2), and its column is 0.27 m deeper than the others. That is an extra force of *F* = (0,
3258, 0) N. What is the torque? And does it turn the bow up or down?

<details>
<summary>Check your answers</summary>

(r_y · F_z − r_z · F_y, r_z · F_x − r_x · F_z, r_x · F_y − r_y · F_x) = (2.2 · 3258, 0, 0) =
(7168, 0, 0) N m.

That is a turn about +X, which points to the right. Thumb to the right: the fingers in front
of you go up. The bow rises, as it should.

</details>

### How hard is it to turn?

What the mass is for a push, the **moment of inertia** is for a turn. The torque divided by
it is the angular acceleration. It has a number for each axis, because a long boat is harder
to turn end over end than about its length. This boat has 12,400 kg m² for the bow going up
and down, 13,900 for left and right, and 4,000 for rolling. So the wave from above turns it
with 7168 / 12,400 = 0.58 radians a second, for each second.

<details>
<summary>Where these numbers come from</summary>

A solid box with the mass *m* has *m* (a² + b²) / 12, where *a* and *b* are the sides across
the axis. For 4,000 kg and 6.2 m by 2.4 m by 1.1 m that makes 13,200, 14,700 and 2,300. The
boat's first two are near to that. The third is larger on purpose. With 2,300 it would roll
from side to side in one and a half seconds, and with 4,000 it takes two, as a real boat of
this size does.

</details>

These three numbers are for the boat's own axes, and those turn with it. The torque is in
the axes of the world. So you turn the torque into the boat's axes, divide there, and turn
the result back. `rotation` turns from the boat to the world, and its transpose turns back
(Chapter 11, section 13).

### A quaternion that turns

The orientation is a quaternion, as in Chapter 10. If a body turns with the angular velocity
ω for a short time *h*, its quaternion becomes

$$
q \leftarrow \operatorname{normalize}\left(q + \tfrac{h}{2}\thinspace(\omega, 0)\thinspace q\right)
$$

> **Jump:** take this formula as it is, for once. (ω, 0) is not a rotation. It is ω, written
> as four numbers with a 0 at the end. The product is that of two quaternions, and the
> function for it is below. What the formula says: a small turn by an angle θ adds a little
> of θ / 2 along its axis. It is not quite exact, so the result is made 1 long again.

**Work it out:** a boat is at rest, *q* = (0, 0, 0, 1). It turns about +Y with ω = 0.5, for
*h* = 0.025 s. What is the new *q*? And by which angle has it turned, if (0, sin(θ/2), 0,
cos(θ/2)) is a turn by θ about +Y?

<details>
<summary>Check your answers</summary>

0.0125 · (0, 0.5, 0, 0) = (0, 0.00625, 0, 0). So *q* = (0, 0.00625, 0, 1), and that is
practically 1 long. θ / 2 is 0.00625, and θ = 0.0125 rad. That is ω · *h*, as it has to be.

</details>

GLSL knows nothing about quaternions. These two functions go above `main`, and the inertia
goes to the other constants:

```glsl
const vec3  BOAT_INERTIA  = vec3(12400.0, 13900.0, 4000.0);   // kg m^2 about its own x (pitch), y (yaw), z (roll)

// Section 2: a quaternion's rotation as a matrix (Chapter 10 section 3 used glm's).
mat3 rotationMatrix(vec4 q)
{
    float x = q.x, y = q.y, z = q.z, w = q.w;
    return mat3(1.0 - 2.0 * (y * y + z * z), 2.0 * (x * y + w * z),       2.0 * (x * z - w * y),
                2.0 * (x * y - w * z),       1.0 - 2.0 * (x * x + z * z), 2.0 * (y * z + w * x),
                2.0 * (x * z + w * y),       2.0 * (y * z - w * x),       1.0 - 2.0 * (x * x + y * y));
}

// The product of two quaternions: a turn by b, then by a.
vec4 quaternionMultiply(vec4 a, vec4 b)
{
    return vec4(a.w * b.xyz + b.w * a.xyz + cross(a.xyz, b.xyz), a.w * b.w - dot(a.xyz, b.xyz));
}
```

After a reset the boat points along its heading. The reset is now:

```glsl
        // At its start, pointing along its heading, at rest.
        float heading        = spray.boatStart.w;
        boat.position        = vec4(spray.boatStart.xyz, 0.0);
        boat.orientation     = vec4(0.0, sin(0.5 * heading), 0.0, cos(0.5 * heading));
        boat.velocity        = vec4(0.0);
        boat.angularVelocity = vec4(0.0);
```

<a id="ch32-turn"></a>

### Attempt CH32-turn: the bow goes up

Add what is needed:

```glsl
    // before the loop, after position
    vec4  orientation     = boat.orientation;

    // and after velocity
    vec3  angularVelocity = boat.angularVelocity.xyz;

        // first in the loop
        mat3 rotation = rotationMatrix(orientation);

        // after force
        vec3 torque   = vec3(0.0);
```

Then the rest is yours.

- The points under the hull turn with the boat now.
- Each push adds its torque.
- Step 3 gets two more lines, one for the angular velocity and one for the orientation. The
  velocities come first, and the place and the orientation after them, as before.
- At the end of `main`, `rotation` is made from the orientation, and both new values go back
  into `boat`.

**Acceptance:** Checkpoint 4.

**Transfer:** you write `cross(lift, offset)`. What does the boat do?

<details>
<summary>Hint 1: from the middle to the point</summary>

`rotation * HULL_POINTS[i]` is the arrow *r*, in the axes of the world. You need it twice:
for the place of the point, and for the torque.

</details>

<details>
<summary>Hint 2: there and back</summary>

`transpose(rotation) * torque` is the torque in the boat's axes. Dividing one `vec3` by
another goes number by number, and that is just what is needed here.

</details>

<details>
<summary>Hint 3: the last line</summary>

It is the formula, word by word: `quaternionMultiply(vec4(angularVelocity, 0.0),
orientation)`, times `0.5 * h`, added to `orientation`, and `normalize` around all of it.

</details>

<details>
<summary>Worked solution: what is new in <code>main</code></summary>

```glsl
            // in the loop over the points, in place of the old offset
            vec3  offset = rotation * HULL_POINTS[i];   // from the middle to the point, in the world

            // after force += lift
            torque     += cross(offset, lift);

        // step 3, whole
        vec3 angularAcceleration = rotation * ((transpose(rotation) * torque) / BOAT_INERTIA);
        velocity        += force / BOAT_MASS * h;
        angularVelocity += angularAcceleration * h;
        position        += velocity * h;
        orientation      = normalize(orientation + 0.5 * h * quaternionMultiply(vec4(angularVelocity, 0.0), orientation));
```

And the end of `main`:

```glsl
    // What the boat's vertex shader and the spray read, this frame.
    mat3 rotation        = rotationMatrix(orientation);
    boat.model           = mat4(vec4(rotation[0], 0.0), vec4(rotation[1], 0.0), vec4(rotation[2], 0.0), vec4(position, 1.0));
    boat.position        = vec4(position, 0.0);
    boat.orientation     = orientation;
    boat.velocity        = vec4(velocity, 0.0);
    boat.angularVelocity = vec4(angularVelocity, 0.0);
    boat.status          = vec4(underwater, length(velocity.xz), 0.0, 0.0);
```

**The transfer.** Every push turns it the wrong way. When the boat tilts a little, the
deeper side pushes harder, and now this tilts it further. After about a second it is upside
down.

</details>

### Checkpoint 4: it tilts

Build and run. The bow goes up when a wave comes under it, and the boat rolls when one
passes from the side. That looks right.

**Predict:** how long will it go well? Nothing holds the boat back. Watch it for half a minute.

<details>
<summary>What happens</summary>

After a few seconds it rolls by 40° and more, now more, now less. One of these times it goes
right over, mostly within half a minute. A wave that comes at the wrong moment gives it one
more push, and nothing holds it back.

</details>

"Start again" puts it back.

### Water that holds it back

Water resists everything that moves through it. A hull slips forward easily, and hardly at
all to the side. That is why a boat goes where it points. Here each column brakes the motion
of its own point:

- The force is against the velocity of the point, and grows with it. (For real water it
  grows more like the square of it. This way it is easier to work out how fast the boat can
  get.)
- It is 3,000 N for each metre a second and each square metre of hull, if the column is all
  under water. If only a quarter is, it is a quarter of that.
- Along the boat it is only a tenth as large as to the side, or up and down.

And how fast does one point move? As fast as the boat, *v*, and on top of that it goes round
with it: ω × *r*. The further out it is, the faster.

**Work it out:** the boat turns to the left with 0.5 rad/s, and its middle stands still. How
fast does a point move that is 2 m from the middle?

<details>
<summary>Check your answer</summary>

0.5 · 2 = 1 m/s, at a right angle to the arrow *r*.

</details>

<a id="ch32-drag"></a>

### Attempt CH32-drag: water that holds it back

Two more constants:

```glsl
const float DRAG          = 3000.0;    // N per (m/s) per m^2 of fully submerged hull
const vec3  DRAG_SHAPE    = vec3(1.0, 1.0, 0.1);   // sideways, up and down, and lengthways: a hull slips forward
```

Work out the drag of each point, and let it do both things that a force does.

**Acceptance:** Checkpoint 5.

**Transfer:** in section 3 the boat gets an engine that pushes with 6,000 N, straight ahead.
How fast will it get in calm water? (There, a quarter of each column is under water.)

<details>
<summary>Hint 1: whose velocity?</summary>

`velocity + cross(angularVelocity, offset)`. It is in the axes of the world.

</details>

<details>
<summary>Hint 2: whose axes?</summary>

`DRAG_SHAPE` is for the boat's own axes. So turn the velocity into them, multiply there, and
turn the result back. It is the same way there and back as with the inertia.

</details>

<details>
<summary>Hint 3: both things</summary>

Add it to `force`. And its torque is `cross(offset, ...)`, like that of the lift.

</details>

<details>
<summary>Worked solution: the drag</summary>

In place of the last three lines of the loop over the points:

```glsl
            // Drag against the point's own motion, measured in the boat's axes and so easier to
            // push forward than sideways: that is what keeps a boat going where it points.
            vec3 pointVelocity = velocity + cross(angularVelocity, offset);
            vec3 localVelocity = transpose(rotation) * pointVelocity;
            vec3 drag          = -rotation * (DRAG * POINT_AREA * wet * DRAG_SHAPE * localVelocity);

            force      += lift + drag;
            torque     += cross(offset, lift + drag);
            underwater += wet / 12.0;
```

**The transfer.** Drag along the boat: 3,000 · 1.2 · 0.1 = 360 N for each metre a second and
column. Twelve columns, a quarter of each under water, make 1,080. The boat gets faster
until the drag is as large as the push: 6,000 / 1,080 = 5.6 m/s, or 11 knots.

</details>

### Checkpoint 5: it lies in the water

Build and run. The boat goes with the waves now, and it comes to rest between them. Half of
the time it tilts by less than 13°. A group of large waves can bring it to 50°, and it comes
up again. In a calm sea "of the hull under water" stays at 24 or 25 %.

It also drifts slowly towards you, *against* the waves. A real boat does not do that. The
fold further down says why this one does. "Start again" brings it back.

**An experiment.** In `HULL_POINTS`, change the second number of all twelve points from
−0.25 to −0.6. This puts the centre of mass 60 cm above the bottom, in the middle of the
hull. **Predict** what the boat will do, and watch it for half a minute.

<details>
<summary>Check your prediction</summary>

Most probably it turns over.

When a boat rolls, the columns on its low side get deeper and push harder. This turns it
upright again. But the points lie *below* the centre. So when it rolls, they all swing out
to the high side, and there their push turns it further over. The deeper they lie below the
centre, the further they swing. At some tilt the wrong turn is the stronger one.

That is why a real boat carries its engine and its ballast deep in the hull.

</details>

(It also seems to hover above the water, for the hull is still drawn where it was.)

Put the points back to −0.25.

<details>
<summary>What this model leaves out</summary>

- The drag is measured against water that stands still. In a real wave the water moves, and
  takes the boat along. Here it is the other way round. When a wave lifts or lowers the
  boat, the drag brakes it. It is ten times as strong across the bottom as along it, so it
  acts nearly at a right angle to the bottom. And the bottom is tilted just then, each time
  so that a bit of the force goes against the wave. (With `DRAG_SHAPE` at (1, 1, 1) the boat
  stays where it is.)
- The twelve columns have 14.4 m² together. The hull in the file has 8.2 m² at its bottom
  and 12.6 m² at the deck. A real boat of this shape would lie 0.43 m deep, not 0.27.
- The push of a column acts at its lower end. In truth it acts in the middle of the water
  that is pushed aside, a bit higher. So this boat turns over a little sooner than a real
  one.
- A body that turns fast about two axes at once has one more term in its equation, ω × (*I*
  ω). For a boat that the water slows down all the time it does not matter. David Baraff's
  notes (see the Sources) have the whole of it.

</details>

### A slow computer

The boat makes one step for each frame. On your computer this is a short time. What if a
frame takes a tenth of a second? That is the longest that Chapter 9 lets a frame count. And
in the window "Sea", **Time scale** can multiply it by up to 4.

You do not need a slow computer for this. In `SeaDemo::Update`, replace the line with
`m_deltaTime =`, for now:

```cpp
    m_deltaTime = 0.1f * m_settings.timeScale;   // for now: a computer that needs a tenth of a second for each frame
```

Build and run. The sea runs in fast motion, because every frame counts as a tenth of a
second. The boat stands it. Set **Time scale** to 2: that goes well, too, most of the time.
Set it to 3.

As soon as a wave goes over the boat, it shoots out of the water, and is gone. ("Start
again" brings it back, if the time scale is lower.)

**Work it out:** all of the hull is under water, and the boat rises with 1 m/s. The drag of
the twelve columns is then 3,000 · 14.4 = 43,200 N, and that brakes 4,000 kg with 10.8 m/s².
How fast is the boat after a step of 0.1 s, from the drag alone? And after a step of 0.3 s?

<details>
<summary>Check your answers</summary>

1 − 10.8 · 0.1 = −0.08 m/s. It practically stands. That is what a brake is for.

1 − 10.8 · 0.3 = −2.24 m/s. Now it goes *down*, and more than twice as fast. The next step
makes 5 m/s up of it, then 11 m/s down, then 25 up. The brake was right at the beginning of
the step, and then it went on for far too long.

In a step of 0.025 s, 0.73 m/s are left. So it gets slower bit by bit, as it should.

</details>

So the time of a frame is cut into smaller steps. **Write it:** none is longer than 0.025 s,
and there are at most 16. There are at least 4, too. (A short frame would do with one, as
you have seen. The others cost next to nothing, and leave you some room if you change the
boat.)

- `SprayTypes.h` gets the three numbers, below `SPRAY_MAX_IMPACT`:

```c
/* Chapter 32 section 2. A frame is cut into steps of at most this length, at least 4 and at most 16. */
#define SPRAY_BOAT_MIN_SUBSTEPS 4u
#define SPRAY_BOAT_MAX_SUBSTEPS 16u
#define SPRAY_BOAT_TARGET_STEP  0.025f  /* seconds of the sea */
```

- `SprayParameters` has two free places at its end. The first one, `padding0`, becomes
  `boatSubsteps`. One more check goes beside the others:

```c
    uint  boatSubsteps;         /*  88: how many steps the boat makes in this frame */
```

```c
    static_assert(offsetof(SprayParameters, boatSubsteps) == 88, "Boat substep alignment drifted.");
```

- `PackSpray` gets a second parameter, `uint32_t boatSubsteps`, in the header and in the
  `.cpp`, and sends it after `.flags`.
- `RecordSimulation` works the number out, and the shader uses it.

<details>
<summary>The number, and the lines that change</summary>

In `RecordSimulation`, in place of the line with `PackSpray`:

```cpp
    // For now: the number of steps. Section 4 puts a check in its place.
    const uint32_t boatSubsteps = std::clamp(static_cast<uint32_t>(std::ceil(sea.deltaTime / SPRAY_BOAT_TARGET_STEP)),
                                             SPRAY_BOAT_MIN_SUBSTEPS, SPRAY_BOAT_MAX_SUBSTEPS);
    const SprayParameters spray = PackSpray(sea, boatSubsteps);
```

In `PackSpray`, last:

```cpp
        .boatSubsteps   = boatSubsteps,
```

In `SeaBoat.comp.glsl`, in place of the line with `substeps`:

```glsl
    uint substeps         = clamp(spray.boatSubsteps, SPRAY_BOAT_MIN_SUBSTEPS, SPRAY_BOAT_MAX_SUBSTEPS);
```

</details>

**Work it out:** why are 16 steps always enough?

<details>
<summary>Check your answer</summary>

The longest frame is 0.1 s · 4 = 0.4 s of the sea. That is 16 · 0.025 s.

</details>

All steps of a frame look at the same maps. For the boat the water stands still in the
meantime. Smaller steps make the *boat* right, and not the waves.

<a id="boat-floating-checkpoint"></a>

### Checkpoint 6: it stands a slow computer

Build and run, still with the slow line. At a **Time scale** of 3, and also at 4, the boat
stays in the water.

Take the slow line out, and put the old one back:

```cpp
    m_deltaTime = input.deltaSeconds * m_settings.timeScale;
```

The boat floats. What it lacks is somebody at the helm.

---

<a id="boat-under-way"></a>

# Part 2 — Under way (sections 3–4)

## 3. Steering, spray at the bow, a wake, and a camera that follows

### An engine and a rudder

The CPU knows the keys, and the graphics card knows the boat. So the CPU sends two wishes
with the push constants. `throttle` goes from −0.5, half astern, to 1, full ahead. `rudder`
goes from −1, hard to the left, to 1, hard to the right.

- **The engine** pushes along the bow, with 6,000 N at full throttle. It needs water around
  it. When less than a quarter of the hull is under water, it pushes less, and in the air
  not at all. (At rest it is just a quarter.)
- **The rudder** turns the boat about the +Y of the world. (That is good enough, also when
  the boat tilts.) It turns the harder, the faster the boat goes ahead: 2,000 N m for each
  metre a second, at full rudder. If the boat stands still, the rudder does nothing. If it
  goes astern, the speed ahead is negative, and so is the turn. Seen from above, a rudder to
  the right turns a boat that goes ahead clockwise.

<a id="ch32-motion-without-changing-ownership"></a>

### Attempt CH32-motion-without-changing-ownership: an engine and a rudder

Two constants more:

```glsl
const float THRUST        = 6000.0;    // section 3: N at full throttle
const float RUDDER        = 2000.0;    // section 3: N m of turn per m/s of speed at full rudder
```

Write step 2 of the pass, between the loop over the points and step 3. `spray.throttle` and
`spray.rudder` are there already, and `underwater` has just been added up.

**Acceptance:** Checkpoint 7.

**Transfer:** the CPU has the boat as well, in `m_boat`. Why does it not simply turn the
boat itself, and send it back?

<details>
<summary>Hint 1: where is ahead?</summary>

The bow points to −Z in the boat's own axes. `rotation` turns this arrow into the world.

</details>

<details>
<summary>Hint 2: how fast ahead?</summary>

A product of the velocity with this arrow. If the boat drifts sideways, it is 0.

</details>

<details>
<summary>Hint 3: clockwise</summary>

Point your right thumb up, along +Y. Your fingers go round against the clock, seen from
above. So a turn to the right has a minus.

</details>

<details>
<summary>Worked solution: step 2</summary>

```glsl
        // 2. Section 3: the engine pushes along the bow, less when the hull comes out of the water. The
        //    rudder turns by the speed ahead; to the right is clockwise, seen from above.
        vec3  forward      = rotation * vec3(0.0, 0.0, -1.0);
        float forwardSpeed = dot(velocity, forward);
        force  += forward * (THRUST * spray.throttle * min(underwater * 4.0, 1.0));
        torque += vec3(0.0, -RUDDER * spray.rudder * forwardSpeed, 0.0);
```

**The transfer.** Its boat is two frames old. If it came back, the boat would lose what it
has done since, in every frame. And who works it out then, the one or the other? A thing
that moves should have one place where it is moved. Everybody else may look.

</details>

### The keys

The arrow keys are free: the camera flies with W, A, S, D, Q and E. `HandleEvent` only
remembers which of them are down. Above the members in `SeaObjects.cpp`, after `BOAT_START`:

```cpp
// Chapter 32 section 3: the arrow keys, as bits of m_heldKeys.
enum HeldKey : uint32_t
{
    KEY_AHEAD     = 1u << 0,
    KEY_ASTERN    = 1u << 1,
    KEY_PORT      = 1u << 2,
    KEY_STARBOARD = 1u << 3,
};
```

```cpp
    // SeaObjects.h, public, in place of Update(): in SeaDemo::Update, the arrow keys and the panel
    void HandleEvent(const window::Event& event);
    void Update(float deltaSeconds);
    void ReleaseAll() { m_heldKeys = 0; m_rudder = 0.0f; }

    // at the end of the class
    uint32_t                    m_heldKeys    = 0;       // which arrow keys are down
    float                       m_throttle    = 0.0f;    // -0.5 astern .. 1 full ahead
    float                       m_rudder      = 0.0f;    // -1 port (left) .. 1 starboard (right)
```

```cpp
void SeaObjects::HandleEvent(const window::Event& event)
{
    // Chapter 32 section 3: which arrow keys are held. Repeats change nothing.
    if (!event.isKeyboard() || event.action == GLFW_REPEAT) { return; }
    uint32_t bit = 0;
    switch (event.code)
    {
        case GLFW_KEY_UP:    bit = KEY_AHEAD;     break;
        case GLFW_KEY_DOWN:  bit = KEY_ASTERN;    break;
        case GLFW_KEY_LEFT:  bit = KEY_PORT;      break;
        case GLFW_KEY_RIGHT: bit = KEY_STARBOARD; break;
        default:             return;
    }
    m_heldKeys = event.action == GLFW_PRESS ? (m_heldKeys | bit) : (m_heldKeys & ~bit);
}
```

**Write it:** `Update` has a parameter now, `float deltaSeconds`, and begins with the keys.

- Up and Down move `m_throttle`, by 0.5 in a second. It stays where you leave it, between
  −0.5 and 1.
- Left and Right move `m_rudder`. When you let go, it swings back to 0, like a tiller. In
  each frame it closes a part of the gap to where the keys want it: 4 times `deltaSeconds`,
  and never more than all of it.

<details>
<summary>The first lines of <code>Update</code></summary>

```cpp
    const float ahead = ((m_heldKeys & KEY_AHEAD) ? 1.0f : 0.0f) - ((m_heldKeys & KEY_ASTERN) ? 1.0f : 0.0f);
    const float turn  = ((m_heldKeys & KEY_STARBOARD) ? 1.0f : 0.0f) - ((m_heldKeys & KEY_PORT) ? 1.0f : 0.0f);
    m_throttle = std::clamp(m_throttle + 0.5f * ahead * deltaSeconds, -0.5f, 1.0f);
    m_rudder  += (turn - m_rudder) * std::min(4.0f * deltaSeconds, 1.0f);
```

After a quarter of a second the rudder is about two thirds over. It is Chapter 21's drag
once more, in its simple form.

</details>

`PackSpray` sends both, after `.deltaTime`:

```cpp
        .throttle       = m_throttle,
        .rudder         = m_rudder,
```

`SeaDemo` hands over the events and the time. And if you leave the demo while a key is down,
it lets go of it:

```cpp
    // SeaDemo.h, in place of the old line
    void                 Deactivate() override { m_controls.ReleaseAll(); m_objects.ReleaseAll(); }

        // SeaDemo::Update, in the loop over the events
        m_objects.HandleEvent(event);   // Chapter 32: the arrow keys steer the boat

    // and in place of m_objects.Update()
    m_objects.Update(input.deltaSeconds);   // Chapters 31 and 32: its panel, and the keys
```

In the window, below the tick box "Boat":

```cpp
        ImGui::TextDisabled("Arrow keys: up, down the throttle;");
        ImGui::TextDisabled("left, right the rudder");
        pf::debug_panels::sliderFloat("Throttle", &m_throttle, -0.5f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::Text("Rudder %+.2f", m_rudder);
```

### Checkpoint 7: under way

Build and run. Click on the picture, so that the keys go to the demo, and hold **Up** for
two seconds. The throttle goes to 1. The boat sails away. In these waves it mostly makes 4
to 4.7 m/s, a bit less than the 5.6 of calm water. Hold **Right**. It turns, in a circle
about 26 m wide.

- Take the throttle to 0, and hold **Right** for half a minute. First the boat turns to the
  right, and then slowly to the left. **Why?**
- **Predict:** you go full ahead once more, and press "Start again". What does the boat do?
  Then try it.

<details>
<summary>Check your answers</summary>

As soon as nothing drives it ahead, it drifts astern, as at checkpoint 5: its bow points
with the waves, and it drifts against them. So its speed ahead is negative, and the rudder
turns it the other way. A real boat does this, too, when it goes astern.

With "Start again" it is back at its start, and sails off from there at once. The throttle
stays where you leave it, and the button does not touch it.

</details>

If the boat goes backwards at full throttle, look at the bow: it is −Z and not +Z. If the
keys do nothing, a window of the panel has them: click on the picture first. If the boat is
not there, it has drifted away: "Start again".

At full throttle a steep wave can turn the boat over, once in ten minutes or so. That is the
model, and not a mistake of yours.

After "Start again" the boat should lie at its start and wait for you. Two places put it
there: the button, and the end of `Initialize`, when you come back from another demo. Both
set `m_reset` to `true`. Below that line, in both:

```cpp
    m_throttle = 0.0f;
```

Build again, press "Start again", and sail straight on. Soon you do not see your boat any
more.

### A camera that follows

After half a minute the boat is a hundred metres away. Chapter 10's orbit controller can go
round a point. Let this point be the boat.

`SeaObjects.h` includes `"PillowFort/Scene/CameraControls.h"` and
`"PillowFort/Scene/Transform.h"`. `Update` gets the controls and the camera, in the `.cpp`
as well:

```cpp
    // SeaObjects.h, in SeaObjectSettings, after boat
    bool  followBoat     = false;    // Chapter 32 section 3: the camera orbits the boat

    // in the class, in place of Update(float deltaSeconds)
    void Update(float deltaSeconds, scene::CameraControls& controls, scene::Transform& cameraTransform);

    // SeaDemo::Update
    m_objects.Update(input.deltaSeconds, m_controls, m_cameraTransform);   // Chapters 31-32: its panel, and the camera
```

Below the tick box "Boat" comes another one. `Select` changes the controller without a jump:
you go on looking the same way.

```cpp
        if (ImGui::Checkbox("Follow the boat", &m_settings.followBoat) && m_settings.followBoat)
        {
            controls.Select(scene::ControllerKind::Orbit, cameraTransform);   // keep looking the same way
            controls.orbit.distance = 20.0f;
        }
```

And these are the last lines of `Update`, below `ImGui::End()`:

```cpp
    // Chapter 32 section 3: the camera goes round the boat, where the last readback has put it.
    if (m_settings.followBoat && m_haveBoat)
    {
        controls.orbit.target       = glm::vec3(m_boat.position.x, 1.0f, m_boat.position.z);
        cameraTransform.translation = controls.orbit.target - cameraTransform.Forward() * controls.orbit.distance;
    }
```

The orbit controller moves the camera only when you move the mouse. The boat moves all the
time. So the second line puts the camera there in every frame: from the target back along
the way it looks.

**Work it out:** the target has the boat's x and z, but always y = 1. Why not the boat's own height?

<details>
<summary>Check your answer</summary>

The camera would go up and down with every wave. You would get seasick, and what is worse,
you would not see how the boat moves. It would seem to stand still while the sea goes up and
down around it.

</details>

### Checkpoint 8: you go along

Build and run. Tick **Follow the boat**, and sail. The camera stays 20 m away. Drag with the
left mouse button, and you go round the boat. To fly again, take the tick away, and choose
**Fly** in the window "Camera".

What it follows is three frames old. The numbers come back after two frames, in `Record`. The
camera moves in `Update`, so it uses them one frame later. At 60 frames a second and 4 m/s that
is 20 cm, and nobody sees it.

Now sail at the rock.

### The rock is a wall

The boat goes right through the stone. The rock knows about the water, but the boat does not
know about the rock.

<a id="ch32-wall"></a>

### Attempt CH32-wall: not through the stone

Write step 4, behind step 3, inside of the loop over the steps. A simple wall is enough:

- It is a circle around the middle of the rock. Its radius is that of the rock at the water,
  `SPRAY_ROCK_WATERLINE`, and 2.5 m more, about half a boat.
- If the middle of the boat comes inside of it, it is put back on the circle.
- Whatever part of its velocity points into the rock is taken away.

**Acceptance:** Checkpoint 9.

**Transfer:** why only that part of the velocity, and not all of it?

<details>
<summary>Hint 1: it is flat</summary>

Only x and z count. How high the boat is does not matter to the wall.

</details>

<details>
<summary>Hint 2: away from the rock</summary>

The arrow from the rock to the boat, divided by its length, points straight out. The place
on the circle is the rock's middle plus this arrow, times the radius.

</details>

<details>
<summary>Hint 3: into the rock</summary>

The product of the velocity and that arrow is negative when the boat goes in. Then take that
much away along the arrow. When it is positive, the boat is on its way out, and you leave it
alone.

</details>

<details>
<summary>Worked solution: step 4</summary>

```glsl
        // 4. The rock: no closer than its waterline plus about half a boat, and no speed into it.
        vec2  fromRock = position.xz - vec2(SPRAY_ROCK_X, SPRAY_ROCK_Z);
        float reach    = SPRAY_ROCK_WATERLINE + 2.5;
        float distanceToRock = length(fromRock);
        if (distanceToRock < reach && distanceToRock > 1e-3)
        {
            vec2 away    = fromRock / distanceToRock;
            position.xz  = vec2(SPRAY_ROCK_X, SPRAY_ROCK_Z) + away * reach;
            velocity.xz -= away * min(dot(velocity.xz, away), 0.0);
        }
```

The second half of the test is for a boat exactly in the middle of the rock. There no arrow
points out, and one would divide by 0.

**The transfer.** The other part goes *along* the wall. It stays, so the boat slides round
the rock and does not stick to it.

</details>

### Checkpoint 9: a wall

Build and run, and sail at the rock again, a bit to one side. The boat stops at the stone
and slides around it. If you hit it right in the middle, it stays there, and pushes. (The
wall is a circle, and the rock is not. So the bow may go into the stone, on some sides by a
metre.)

And the water? The rock throws spray at every wave. The boat comes through the same waves,
and not a drop flies.

### Points that sail along

Chapter 31's pass does all that is needed: at 96 points it works out how fast the water
comes, and asks for drops and foam. The boat gets 16 more, around its hull where the water
meets it at rest. In `SprayTypes.h`, in place of `SPRAY_ROCK_SAMPLES` and
`SPRAY_SAMPLE_COUNT`, with the comment above them:

```c
/* Section 4. Where the sea is asked: points around the rock's waterline, then points
   along the boat's bow and sides (Chapter 32 section 3). One invocation each. */
#define SPRAY_ROCK_SAMPLES     96u
#define SPRAY_BOAT_SAMPLES     16u
#define SPRAY_SAMPLE_COUNT    (SPRAY_ROCK_SAMPLES + SPRAY_BOAT_SAMPLES)
```

The buffer of the probes and the dispatch are as large as this number says, so they grow by
themselves. In `SprayImpact.comp.glsl`, below the probes:

```glsl
layout(set = 0, binding = 4, std430) readonly buffer BoatBuffer { BoatState boat; };
```

and above `main`:

```glsl
// Chapter 32 section 3: points round the boat's hull where the water meets it at rest, in its own
// space: xy is the point's x and z, zw which way is out, in x and z.
const vec4 BOAT_POINTS[SPRAY_BOAT_SAMPLES] = vec4[](
    vec4(-0.51,  3.00, -0.00,  1.00), vec4( 0.35,  3.00, -0.00,  1.00),
    vec4( 0.94,  2.73,  1.00,  0.00), vec4( 0.94,  1.87,  1.00,  0.00),
    vec4( 0.94,  1.01,  1.00,  0.00), vec4( 0.94,  0.15,  1.00,  0.00),
    vec4( 0.88, -0.71,  1.00, -0.09), vec4( 0.80, -1.56,  1.00, -0.09),
    vec4( 0.35, -2.25,  0.72, -0.69), vec4(-0.24, -2.36, -0.72, -0.69),
    vec4(-0.79, -1.72, -1.00, -0.09), vec4(-0.86, -0.86, -1.00, -0.09),
    vec4(-0.94, -0.01, -1.00, -0.09), vec4(-0.94,  0.85, -1.00,  0.00),
    vec4(-0.94,  1.71, -1.00,  0.00), vec4(-0.94,  2.57, -1.00,  0.00));
const float BOAT_WATERLINE = 0.0;    // the boat's own y where the water meets it at rest
const float WAKE_FOAM      = 0.15;   // Chapter 32 section 3: foam a hull leaves per m/s of its speed
```

These points are in the boat's own space. That is what is different: a point of the rock
never moves.

<a id="ch32-hull-points"></a>

### Attempt CH32-hull-points: sixteen points that sail along

In step 1, the `if` for the rock gets an `else`. From `id`, work out for a point of the hull
what the rest of `main` needs:

- `point`, its place in the world,
- `outward`, 1 long, away from the hull,
- `objectVelocity`, how fast the point itself moves. (Half of it goes into the drops, so
  that they fly along with the boat.)

`boat.model` has the matrix of this frame, and `boat` has the two velocities.

**Acceptance:** Checkpoint 10.

**Transfer:** section 5 of Chapter 31 measures how fast a point gets deeper, "whether the
water rises or a bow drives down into a wave". Which line of `main` do you have to change
for the bow?

<details>
<summary>Hint 1: which of the sixteen?</summary>

The rock's points come first. So take their number away from `id`.

</details>

<details>
<summary>Hint 2: only the turn</summary>

`mat3(boat.model)` is the turn alone. A place needs the turn and then `boat.position`. A
direction needs only the turn.

</details>

<details>
<summary>Hint 3: a point on a turning body</summary>

You have worked this out for the drag: the velocity of the boat, plus ω × *r*.

</details>

<details>
<summary>Worked solution: the <code>else</code></summary>

```glsl
    else
    {
        // Round the boat's hull, carried along by the boat (Chapter 32 section 3).
        vec4 local     = BOAT_POINTS[id - SPRAY_ROCK_SAMPLES];
        mat3 rotation  = mat3(boat.model);
        vec3 offset    = rotation * vec3(local.x, BOAT_WATERLINE, local.y);
        point          = boat.position.xyz + offset;
        outward        = normalize(rotation * vec3(local.z, 0.0, local.w));
        objectVelocity = boat.velocity.xyz + cross(boat.angularVelocity.xyz, offset);
    }
```

**The transfer.** None. `submersion` is the height of the water less the height of the
point. It grows in the same way when the water rises, and when the point sinks.

</details>

### Foam from a hull, and a boat that is not there

A hull churns the water even where no drop flies. So it leaves foam by its speed as well:
0.15 for each metre a second. In step 4, between the line with `float foam` and the `if`
below it:

```glsl
    if (id >= SPRAY_ROCK_SAMPLES)
    {
        // Chapter 32 section 3: and where a hull churns through the water, by its speed, whether or not it
        // throws spray. Left behind, that foam fades into a wake.
        foam = max(foam, WAKE_FOAM * length(objectVelocity.xz));
    }
```

It stays where it was stamped, and the boat sails on. That is all there is to a wake.

And if you take the tick from "Boat", its points must be quiet. The pass has to know that:

```c
/* SprayParameters::flags */
#define SPRAY_FLAG_RESET 1u     /* put the boat back at its start, forget last frame's samples and foam */
#define SPRAY_FLAG_BOAT  2u     /* the boat is in the sea */
```

`PackSpray` sends it, in place of the old line:

```cpp
        .flags          = (m_reset ? SPRAY_FLAG_RESET : 0u)
                        | (m_settings.boat ? SPRAY_FLAG_BOAT : 0u),
```

And in the pass, between steps 2 and 3:

```glsl
    // Chapter 32 section 3: a boat out of the sea throws nothing.
    if (id >= SPRAY_ROCK_SAMPLES && (spray.flags & SPRAY_FLAG_BOAT) == 0u) { return; }
```

**Work it out:** why does this line stand *behind* step 2, and not right at the start of the
`else`? Think of a boat that is taken out of the sea and comes back a minute later.

<details>
<summary>Check your answer</summary>

Step 2 writes down what the point sees, for the next frame. If the points went home before
that, their numbers would be a minute old when the boat comes back. The pass would take the
difference of a whole minute for that of one frame, and the boat would come back in a
fountain.

</details>

### Checkpoint 10: spray, and a trail

Build and run, and follow the boat.

- Behind it lies a white trail. After 8 seconds, some 30 m behind the boat, a third of it is
  left. Sail in a circle, and it is a ring.
- **Predict:** when does the boat throw more spray, with the waves or against them? Try
  both. The waves run away from where you started.
- Untick **Boat**, wait, and tick it again. It is where it was, without a fountain. (If the
  water stands lower there now, it falls in with a splash. That one is real.)
- Sail far away. More than 128 m from the rock the trail ends in a straight line. **Why?**

<details>
<summary>Check your answers</summary>

Against them, about ten times as much. The boat's own speed and that of the waves add up
there. With the waves the hull runs along with the water, and only about a hundred drops fly
in a second.

The foam map of Chapter 31 is 256 m wide and lies around the rock. Beyond it there is no foam.

</details>

<details>
<summary>For a point that moves, <code>flow</code> is only a rough number</summary>

It is the sideways movement of the water at this frame's place, less that at the place of
the last frame. A part of the difference comes from there being two places. If the sea stood
still, a boat that sails through it would measure a `flow` all the same. How fast the point
gets deeper is right, and that is more than half of what throws the drops.

</details>

### Four comments

At four places `SprayTypes.h` still says "Chapter 32's". Now you know what stands there:

```c
    /* in SprayParameters */
    vec4  boatStart;            /*  32: xyz where the boat starts; w its heading, in radians */
    float throttle;             /*  52: -0.5 half astern .. 1 full ahead */
    float rudder;               /*  56: -1 hard to port (left) .. 1 hard to starboard (right) */

    /* in PropParameters */
    uint boat;                  /* 64: 1: placed by the boat's state, on top of `model`; 0: by `model` alone */
```

---

## 4. The frame, and what it costs

![Chapter 31's frame with this chapter's additions: in SeaObjects::RecordSimulation the boat now moves beside the foam fade, and the impact pass reads the water at the hull as well as at the rock, writing requests and atomic foam and wake maxima. Step 10's shadow cascades take the boat beside the rock, and its scene pass draws the boat among the sea, the rock and the sky, before the spray.](images/one-frame-with-the-boat.svg)

(As in Chapter 31, the picture calls the image `foamMax` "scratch".)

`RecordSimulation` has got three things from the boat: step 3, one more hand-over in step 6,
and one more copy in step 7. Appendix A has it whole.

**Work it out:** the pass of the boat has one invocation. How often does it look into a map
in one frame, with four steps? (Remember what `seaHeight` does.)

<details>
<summary>Check your answer</summary>

4 steps · 12 points · 4 lookups · 3 maps = 576 times, one after the other. With 16 steps it
is 2,304. For a graphics card that is next to nothing, although a single invocation leaves
almost all of it idle.

</details>

<details>
<summary>A barrier that you cannot test</summary>

Take `VERTEX_SHADER` out of the boat's hand-over in step 6. Validation says nothing. Chapter
21's last barrier, at the end of the particles' passes, holds for *all* buffers, and it
comes after the boat's pass. So it does the work as well. The boat has its own all the same.
It should not depend on what the drops happen to do. You know that it is right from the
three questions, and not from a quiet log.

</details>

### Nonsense, once more

Two things can go wrong with the numbers of a frame.

- A setting may be nonsense, as in Chapter 31. Now there are two more of them, the throttle
  and the rudder.
- A frame may be longer than the boat can stand. Sixteen steps are 0.4 s. If somebody sends
  0.5 s, the simple count from section 2 makes sixteen steps that are too long.

So `RecordSimulation` asks before it begins. If the answer is no, nothing is recorded, and
the program ends with "Rendering failed" in the log.

And there is a third thing. Until now `SeaDemo::Update` has moved the clock of the sea
forward, whether or not the frame was recorded. So the sea could run ahead of the boat. From
now on `Update` only notes how long the frame was. `Record` looks at it, asks the boat, and
moves the clock when everything is recorded.

<details>
<summary><code>planSimulation</code> and <code>ValidateSimulation</code>: copy them</summary>

They stand above the members in `SeaObjects.cpp`, below `validateSprayInputs`.
`planSimulation` works out the number of steps, or says why it cannot. It gives the number
out only when all is well.

```cpp
static InitializationResult planSimulation(const SeaObjectSettings& settings, float deltaTime,
                                            float throttle, float rudder, bool reset, uint32_t& boatSubsteps)
{
    if (auto result = validateSprayInputs(settings, deltaTime); !result) { return result; }
    if (!std::isfinite(throttle) || throttle < -0.5f || throttle > 1.0f ||
        !std::isfinite(rudder) || rudder < -1.0f || rudder > 1.0f)
    {
        return InitializationResult::failure("Boat throttle must be in [-0.5,1] and rudder in [-1,1], both finite.");
    }
    uint32_t cuts = SPRAY_BOAT_MIN_SUBSTEPS;
    if (settings.boat || reset)
    {
        const double target = static_cast<double>(SPRAY_BOAT_TARGET_STEP);
        const double maximum = target * SPRAY_BOAT_MAX_SUBSTEPS;
        if (static_cast<double>(deltaTime) > maximum)
        {
            return InitializationResult::failure("Boat delta time exceeds the 16-step integration budget (0.4 s); reduce the sea time scale.");
        }
        // The test above keeps this small enough for a uint32_t. A short frame still gets four steps.
        cuts = std::max(SPRAY_BOAT_MIN_SUBSTEPS,
                        static_cast<uint32_t>(std::ceil(static_cast<double>(deltaTime) / target)));
    }
    boatSubsteps = cuts;   // only now: whoever asked gets no number when something is wrong
    return InitializationResult::success();
}
```

`ValidateSimulation` asks the same without recording anything. It is for `SeaDemo`.

```cpp
InitializationResult SeaObjects::ValidateSimulation(float deltaTime) const
{
    uint32_t boatSubsteps = 0;
    return planSimulation(m_settings, deltaTime, m_throttle, m_rudder, m_reset, boatSubsteps);
}
```

In `SeaObjects.h`, above `RecordSimulation`:

```cpp
    InitializationResult ValidateSimulation(float deltaTime) const;
```

`RecordSimulation` begins with these lines. They take the place of everything above its step 1,
that is the old check, the simple count and the line with `PackSpray`:

```cpp
    uint32_t boatSubsteps = 0;
    if (auto result = planSimulation(m_settings, sea.deltaTime, m_throttle, m_rudder, m_reset, boatSubsteps); !result) { return result; }
    const SprayParameters spray = PackSpray(sea, boatSubsteps);
```

</details>

<details>
<summary>The clock of the sea: copy it</summary>

Three small pieces:

```cpp
    // SeaDemo.h, after m_deltaTime
    float m_committedTime = 0.0f;       // the sea's clock, after the last frame that was recorded whole
    float m_frameDeltaSeconds = 0.0f;   // how long the last frame took, before anybody has looked at it

    // SeaDemo::Update, in place of its last two lines
    m_frameDeltaSeconds = input.deltaSeconds;

    // SeaDemo::Record, before its last return
    m_committedTime = time;
```

And this goes into `SeaDemo::Record`, right after its first two checks, before anything is
read or recorded:

```cpp
    const float scale = m_settings.timeScale;
    if (!std::isfinite(m_frameDeltaSeconds) || m_frameDeltaSeconds < 0.0f ||
        !std::isfinite(scale) || scale < 0.0f || !std::isfinite(m_committedTime) || m_committedTime < 0.0f)
    {
        return InitializationResult::failure("Sea frame delta, time scale and clock must be finite and nonnegative.");
    }
    const double scaled = static_cast<double>(m_frameDeltaSeconds) * static_cast<double>(scale);
    if (scaled > std::numeric_limits<float>::max())
    {
        return InitializationResult::failure("Sea scaled delta time exceeds the finite float domain.");
    }
    const float deltaTime = static_cast<float>(scaled);
    const double advanced = static_cast<double>(m_committedTime) + static_cast<double>(deltaTime);
    if (advanced > std::numeric_limits<float>::max())
    {
        return InitializationResult::failure("Sea clock advance exceeds the finite float domain.");
    }
    const float time = static_cast<float>(advanced);
    if (auto result = m_objects.ValidateSimulation(deltaTime); !result) { return result; }
    m_time = time;          // everybody who packs numbers for the graphics card reads these two
    m_deltaTime = deltaTime;
```

It works in `double` first, because a product or a sum of two `float` numbers may be too
large for a `float`, but never for a `double`.

</details>

<a id="boat-under-way-checkpoint"></a>

### Checkpoint 11: all of it

Build and run. Nothing looks different, and that is how it should be. Sail once around the
rock, with the waves and against them, and look back at your trail.

Then set **Time scale** to 4, and take hold of the window by its title bar for a second.
When you let go, one long frame comes. The boat stands it.

---

## When it does not work

| What you see | Where to look |
| --- | --- |
| The demo does not start, and the log names a file | `Boat.usda` is read from `Assets/Scenes/` beside the program. The build copies it there: build again |
| The boat sinks, or leaps into the sky | The push against the weight: 4,000 kg and twelve columns of 1.2 m² lie 0.27 m deep. If it leaps when the frames are long, look at the number of steps |
| The boat turns over at once | A cross product the wrong way round. It is `cross(offset, force)`, the arrow first |
| The boat turns over after a while | There is no drag, or the points lie too deep: the bottom is 0.25 m below the origin. At full throttle even the finished boat goes over now and then |
| The boat floats a few centimetres above or below the water that you see | The water is drawn as a grid of 2 m, which cuts off the smallest waves. The boat floats on the maps themselves |
| The boat is at the origin, or it is not there | Its parts do not have the mark `boat`, or set 2 is not bound |
| The keys do nothing | A window of the panel has them. Click on the picture |
| The program ends with "Rendering failed. Shutting down." | A frame of more than 0.4 s of the sea, or a setting that is no number. The reason is in `recorded.message()`, in `VulkanRenderer::drawFrame`. Log it there for a moment |

## Exit check

Run `SandboxGame --demo Sea` with "Sun sky", under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] In a calm sea, 24 or 25 % of the hull are under water, and the boat stands still.
- [ ] In the waves of the start it tilts, and with nobody at the helm it does not turn over.
- [ ] You can sail, follow the boat, and slide along the rock.
- [ ] It throws spray against the waves, and leaves a trail.
- [ ] Untick "Boat": it is gone, with its shadow and its spray, and the trail fades. Tick
      it: it is back where it was.
- [ ] Go to another demo and back: the boat is at its start, and the throttle is at 0. If you
      left while a key was down, it is not down any more.
- [ ] Take one of these away at a time, and see what the layer says. Then put it back.

| What you take away | `SYNC-HAZARD-...` |
| --- | --- |
| the barrier behind step 3 | `READ-AFTER-WRITE` at the dispatch of the points, binding 4 (the boat) and binding 7 (the foam) |
| the compute stage in step 8 of `SeaDemo::Record`, for the displacement maps | `READ-AFTER-WRITE` at `vkCmdDispatch`, bindings 0 to 2. Now it is the boat that comes first |

## Where to go from here

- **A trail across the whole sea.** The map of the foam lies around the rock. A second one
  could go along with the camera. The hard part is to move what is in it, by whole texels,
  and to begin clean where new sea comes into view.
- **The trail as waves.** A boat makes waves of its own, in the form of a V. They could be
  added to the displacement around it, as the foam is added to the water.
- **A boat for a game.** Rules that need the boat at once want it on the CPU. A small pass
  asks the sea at the points of the hull, the heights come back two frames late, and the CPU
  moves the boat. You hide the delay by asking for the water a bit ahead of time. Or the CPU
  works out the largest waves itself, from the same numbers.

---

## Sources

Per-lesson sources: [Concept sources](ConceptSources.md#compute-vegetation-and-water).

- Archimedes' principle is in every book on physics.
- David Baraff, *Rigid Body Simulation*, notes for a course at SIGGRAPH ([part 1](https://www.cs.cmu.edu/~baraff/sigcourse/notesd1.pdf)):
  force, torque, inertia in a body's own axes, and where the formula for the quaternion
  comes from.
- Jacques Kerner, *Water interaction model for boats in video games*, Gamasutra, in two
  parts, 2015 and 2016: the push of the water, and its drag, for each piece of a hull. This
  chapter's columns are the simple form of it.

## Appendix A — The pass and the frame, as they end

<details>
<summary><code>SeaBoat.comp.glsl</code></summary>

```glsl
// Shaders/Sea/SeaBoat.comp.glsl - one invocation moves the boat by one frame (Chapter 32): buoyancy
// at points under its hull (section 1), drag and a rigid body's motion (section 2), and the engine
// and the rudder (section 3). It runs on the GPU because the water it floats on is there.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "SprayTypes.h"
#include "SeaWater.glsl"   // set 0, bindings 0-2: the sea's displacement maps

layout(local_size_x = 1) in;

layout(set = 0, binding = 4, std430) buffer BoatBuffer { BoatState boat; };

layout(push_constant) uniform PushConstants
{
    SprayParameters spray;
};

const float GRAVITY       = 9.81;      // m/s^2
const float WATER_DENSITY = 1025.0;    // kg/m^3, sea water
const float BOAT_MASS     = 4000.0;    // kg
const vec3  BOAT_INERTIA  = vec3(12400.0, 13900.0, 4000.0);   // kg m^2 about its own x (pitch), y (yaw), z (roll)
const float HULL_DEPTH    = 1.1;       // metres from the keel to the deck: no column is deeper
const float POINT_AREA    = 1.2;       // m^2 of hull bottom each point stands for
const float DRAG          = 3000.0;    // N per (m/s) per m^2 of fully submerged hull
const vec3  DRAG_SHAPE    = vec3(1.0, 1.0, 0.1);   // sideways, up and down, and lengthways: a hull slips forward
const float THRUST        = 6000.0;    // section 3: N at full throttle
const float RUDDER        = 2000.0;    // section 3: N m of turn per m/s of speed at full rudder

// Twelve points under the hull, in the boat's own space: bow along -Z, the keel at y = -0.25. The
// origin is the boat's centre of mass, low in the hull where the engine sits.
const vec3 HULL_POINTS[12] = vec3[](
    vec3(-0.5, -0.25, -2.2), vec3(0.0, -0.25, -2.2), vec3(0.5, -0.25, -2.2),
    vec3(-0.8, -0.25, -0.8), vec3(0.0, -0.25, -0.8), vec3(0.8, -0.25, -0.8),
    vec3(-0.8, -0.25,  0.6), vec3(0.0, -0.25,  0.6), vec3(0.8, -0.25,  0.6),
    vec3(-0.8, -0.25,  2.0), vec3(0.0, -0.25,  2.0), vec3(0.8, -0.25,  2.0));

// Section 2: a quaternion's rotation as a matrix (Chapter 10 section 3 used glm's).
mat3 rotationMatrix(vec4 q)
{
    float x = q.x, y = q.y, z = q.z, w = q.w;
    return mat3(1.0 - 2.0 * (y * y + z * z), 2.0 * (x * y + w * z),       2.0 * (x * z - w * y),
                2.0 * (x * y - w * z),       1.0 - 2.0 * (x * x + z * z), 2.0 * (y * z + w * x),
                2.0 * (x * z + w * y),       2.0 * (y * z - w * x),       1.0 - 2.0 * (x * x + y * y));
}

// The product of two quaternions: a turn by b, then by a.
vec4 quaternionMultiply(vec4 a, vec4 b)
{
    return vec4(a.w * b.xyz + b.w * a.xyz + cross(a.xyz, b.xyz), a.w * b.w - dot(a.xyz, b.xyz));
}

void main()
{
    if ((spray.flags & SPRAY_FLAG_RESET) != 0u)
    {
        // At its start, pointing along its heading, at rest.
        float heading        = spray.boatStart.w;
        boat.position        = vec4(spray.boatStart.xyz, 0.0);
        boat.orientation     = vec4(0.0, sin(0.5 * heading), 0.0, cos(0.5 * heading));
        boat.velocity        = vec4(0.0);
        boat.angularVelocity = vec4(0.0);
    }

    vec3  position        = boat.position.xyz;
    vec4  orientation     = boat.orientation;
    vec3  velocity        = boat.velocity.xyz;
    vec3  angularVelocity = boat.angularVelocity.xyz;
    float underwater      = 0.0;
    uint substeps         = clamp(spray.boatSubsteps, SPRAY_BOAT_MIN_SUBSTEPS, SPRAY_BOAT_MAX_SUBSTEPS);
    float h               = spray.deltaTime / float(substeps);

    for (uint substep = 0u; substep < substeps; ++substep)
    {
        mat3 rotation = rotationMatrix(orientation);
        vec3 force    = vec3(0.0, -BOAT_MASS * GRAVITY, 0.0);   // its weight, at its middle
        vec3 torque   = vec3(0.0);
        underwater    = 0.0;

        // 1. Buoyancy at each point: Archimedes, a column at a time.
        for (int i = 0; i < 12; ++i)
        {
            vec3  offset = rotation * HULL_POINTS[i];   // from the middle to the point, in the world
            vec3  point  = position + offset;
            float depth  = clamp(seaHeight(point.xz, spray.patchSizes, spray.weights) - point.y, 0.0, HULL_DEPTH);
            float wet    = depth / HULL_DEPTH;

            // The weight of the water the column pushes aside, pushing back up.
            vec3 lift = vec3(0.0, WATER_DENSITY * GRAVITY * POINT_AREA * depth, 0.0);

            // Drag against the point's own motion, measured in the boat's axes and so easier to
            // push forward than sideways: that is what keeps a boat going where it points.
            vec3 pointVelocity = velocity + cross(angularVelocity, offset);
            vec3 localVelocity = transpose(rotation) * pointVelocity;
            vec3 drag          = -rotation * (DRAG * POINT_AREA * wet * DRAG_SHAPE * localVelocity);

            force      += lift + drag;
            torque     += cross(offset, lift + drag);
            underwater += wet / 12.0;
        }

        // 2. Section 3: the engine pushes along the bow, less when the hull comes out of the water. The
        //    rudder turns by the speed ahead; to the right is clockwise, seen from above.
        vec3  forward      = rotation * vec3(0.0, 0.0, -1.0);
        float forwardSpeed = dot(velocity, forward);
        force  += forward * (THRUST * spray.throttle * min(underwater * 4.0, 1.0));
        torque += vec3(0.0, -RUDDER * spray.rudder * forwardSpeed, 0.0);

        // 3. Semi-implicit Euler (Chapter 21 section 3): the velocity first, and the place with it.
        vec3 angularAcceleration = rotation * ((transpose(rotation) * torque) / BOAT_INERTIA);
        velocity        += force / BOAT_MASS * h;
        angularVelocity += angularAcceleration * h;
        position        += velocity * h;
        orientation      = normalize(orientation + 0.5 * h * quaternionMultiply(vec4(angularVelocity, 0.0), orientation));

        // 4. The rock: no closer than its waterline plus about half a boat, and no speed into it.
        vec2  fromRock = position.xz - vec2(SPRAY_ROCK_X, SPRAY_ROCK_Z);
        float reach    = SPRAY_ROCK_WATERLINE + 2.5;
        float distanceToRock = length(fromRock);
        if (distanceToRock < reach && distanceToRock > 1e-3)
        {
            vec2 away    = fromRock / distanceToRock;
            position.xz  = vec2(SPRAY_ROCK_X, SPRAY_ROCK_Z) + away * reach;
            velocity.xz -= away * min(dot(velocity.xz, away), 0.0);
        }
    }

    // What the boat's vertex shader and the spray read, this frame.
    mat3 rotation        = rotationMatrix(orientation);
    boat.model           = mat4(vec4(rotation[0], 0.0), vec4(rotation[1], 0.0), vec4(rotation[2], 0.0), vec4(position, 1.0));
    boat.position        = vec4(position, 0.0);
    boat.orientation     = orientation;
    boat.velocity        = vec4(velocity, 0.0);
    boat.angularVelocity = vec4(angularVelocity, 0.0);
    boat.status          = vec4(underwater, length(velocity.xz), 0.0, 0.0);
}
```

</details>

<details>
<summary><code>RecordSimulation</code></summary>

```cpp
InitializationResult SeaObjects::RecordSimulation(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SeaParameters& sea)
{
    uint32_t boatSubsteps = 0;
    if (auto result = planSimulation(m_settings, sea.deltaTime, m_throttle, m_rudder, m_reset, boatSubsteps); !result) { return result; }
    const SprayParameters spray = PackSpray(sea, boatSubsteps);

    // 1. Return trips. Last frame's compute passes wrote every buffer here; its draw read the spray,
    //    and its copy read the counters out. Chapter 21's barrier, for all of them at once.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT
                      | VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    transitionImage(commandBuffer, m_localFoam.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_probeLayout, 0, 1, &m_probeSet, 0, nullptr);
    vkCmdPushConstants(commandBuffer, m_probeLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(spray), &spray);

    // 2. Section 7: the foam of the last frame, one invocation per texel.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_fadePipeline);
    vkCmdDispatch(commandBuffer, groupCount(SPRAY_FOAM_TEXELS, 8), groupCount(SPRAY_FOAM_TEXELS, 8), 1);

    // 3. Chapter 32 section 1: the boat moves. It touches nothing the fade does, so the two share the barrier.
    //    After a reset it runs even with the boat out of the sea, so that its state holds real numbers.
    if (m_settings.boat || m_reset)
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_boatPipeline);
        vkCmdDispatch(commandBuffer, 1, 1, 1);
    }
    computeToComputeBarrier(commandBuffer);

    // 4. Section 5: where the water comes at the rock fast, spray is asked for. The spray's begin
    //    pass reads the requests next.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_impactPipeline);
    vkCmdDispatch(commandBuffer, groupCount(SPRAY_SAMPLE_COUNT, SPRAY_GROUP_SIZE), 1, 1);
    computeToComputeBarrier(commandBuffer);

    // 4b. Section 7: the most foam of each texel goes back into the map. One invocation per texel.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_resolvePipeline);
    vkCmdDispatch(commandBuffer, groupCount(SPRAY_FOAM_TEXELS, 8), groupCount(SPRAY_FOAM_TEXELS, 8), 1);

    // 5. Section 6: Chapter 21's frame, its emission sized by the requests.
    m_spray.RecordSimulation(commandBuffer, sea.deltaTime, m_settings.sprayDrag, m_reset);

    // 6. Hand-overs. The local foam to the surface's fragment shader, still in GENERAL (section 7).
    transitionImage(commandBuffer, m_localFoam.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    //    Chapter 32 section 1: the boat's state to the boat's vertex shader and the readback copy.
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_COPY_BIT,
                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_TRANSFER_READ_BIT);

    // 7. Section 6: Chapter 20 section 9's readback, the spray's counters for the panel.
    const VkBufferCopy counterRegion{ .srcOffset = 0, .dstOffset = offsetof(ObjectReadback, counters),
                                      .size = sizeof(particles::ParticleCounters) };
    const VkBufferCopy boatRegion{ .srcOffset = 0, .dstOffset = offsetof(ObjectReadback, boat), .size = sizeof(BoatState) };
    vkCmdCopyBuffer(commandBuffer, m_spray.CounterBuffer(), m_readback[frameIndex].buffer, 1, &counterRegion);
    vkCmdCopyBuffer(commandBuffer, m_boatState.buffer, m_readback[frameIndex].buffer, 1, &boatRegion);
    memoryBarrier(commandBuffer,
                  VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    m_readbackPending[frameIndex] = true;

    m_reset = false;
    ++m_frameNumber;
    return InitializationResult::success();
}
```

</details>

<details>
<summary><code>Update</code> and <code>PackSpray</code></summary>

```cpp
void SeaObjects::Update(float deltaSeconds, scene::CameraControls& controls, scene::Transform& cameraTransform)
{
    const float ahead = ((m_heldKeys & KEY_AHEAD) ? 1.0f : 0.0f) - ((m_heldKeys & KEY_ASTERN) ? 1.0f : 0.0f);
    const float turn  = ((m_heldKeys & KEY_STARBOARD) ? 1.0f : 0.0f) - ((m_heldKeys & KEY_PORT) ? 1.0f : 0.0f);
    m_throttle = std::clamp(m_throttle + 0.5f * ahead * deltaSeconds, -0.5f, 1.0f);
    m_rudder  += (turn - m_rudder) * std::min(4.0f * deltaSeconds, 1.0f);

    ImGui::SetNextWindowPos(debug_panels::uiPosition(360.0f, 275.0f), ImGuiCond_FirstUseEver);   // under "Sea preview"
    ImGui::SetNextWindowCollapsed(true, ImGuiCond_FirstUseEver);              // a title bar until clicked
    debug_panels::stopNextWindowAtScreenBottom();                              // open, taller than the room left
    if (ImGui::Begin("Rock and boat"))
    {
        if (ImGui::Button("Start again"))
        {
            m_reset = true;
            m_throttle = 0.0f;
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

        ImGui::SeparatorText("Foam (section 7)");
        pf::debug_panels::sliderFloat("Foam per m/s", &m_settings.foamStamp, 0.0f, 2.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        pf::debug_panels::sliderFloat("Local foam fade (s)", &m_settings.foamFade, 0.5f, 30.0f, "%.1f", ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);

        ImGui::SeparatorText("Boat (Chapter 32)");
        ImGui::Checkbox("Boat", &m_settings.boat);
        if (ImGui::Checkbox("Follow the boat", &m_settings.followBoat) && m_settings.followBoat)
        {
            controls.Select(scene::ControllerKind::Orbit, cameraTransform);   // keep looking the same way
            controls.orbit.distance = 20.0f;
        }
        ImGui::TextDisabled("Arrow keys: up, down the throttle;");
        ImGui::TextDisabled("left, right the rudder");
        pf::debug_panels::sliderFloat("Throttle", &m_throttle, -0.5f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::Text("Rudder %+.2f", m_rudder);
        if (m_haveBoat)
        {
            ImGui::Text("Speed %.1f m/s", m_boat.status.y);
            ImGui::Text("%.0f%% of the hull under water", 100.0f * m_boat.status.x);
        }
    }
    ImGui::End();

    // Chapter 32 section 3: the camera goes round the boat, where the last readback has put it.
    if (m_settings.followBoat && m_haveBoat)
    {
        controls.orbit.target       = glm::vec3(m_boat.position.x, 1.0f, m_boat.position.z);
        cameraTransform.translation = controls.orbit.target - cameraTransform.Forward() * controls.orbit.distance;
    }
}
```

```cpp
SprayParameters SeaObjects::PackSpray(const SeaParameters& sea, uint32_t boatSubsteps) const
{
    return SprayParameters{
        .patchSizes     = sea.patchSizes,
        .weights        = sea.weights,
        .boatStart      = BOAT_START,
        .deltaTime      = sea.deltaTime,
        .throttle       = m_throttle,
        .rudder         = m_rudder,
        .sprayThreshold = m_settings.sprayThreshold,
        .sprayRate      = m_settings.sprayRate,
        .sprayLaunch    = m_settings.sprayLaunch,
        .foamStamp      = m_settings.foamStamp,
        .foamFade       = m_settings.foamFade,
        .frameNumber    = m_frameNumber,
        .flags          = (m_reset ? SPRAY_FLAG_RESET : 0u)
                        | (m_settings.boat ? SPRAY_FLAG_BOAT : 0u),
        .boatSubsteps   = boatSubsteps,
    };
}
```

</details>

<details>
<summary><code>SeaObjects.h</code></summary>

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapters 31 and 32: a rock and a boat in Chapter 30's sea, the spray they throw, the foam they leave
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Sea/SeaObjects.h
#pragma once

#include "PillowFort/Demos/Demo.h"
#include "PillowFort/Demos/Sea/SprayParticles.h"
#include "PillowFort/Scene/CameraControls.h"
#include "PillowFort/Scene/Scene.h"
#include "PillowFort/Scene/Transform.h"
#include "PillowFort/VulkanGraphics/GpuMesh.h"
#include "PillowFort/VulkanGraphics/SceneRenderer.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"
#include "Particles/ParticleTypes.h"
#include "Sea/SeaTypes.h"
#include "Sea/SprayTypes.h"

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

namespace pf::demos::sea {

// What the "Rock and boat" panel edits. CPU state: it survives Shutdown and Initialize.
// Colors are sRGB, as the swatches show them.
struct SeaObjectSettings
{
    float sprayThreshold = 1.0f;     // section 5: m/s the water must come at an object faster than
    float sprayRate      = 150.0f;   // section 6: particles a second, per point, per m/s past the threshold
    float sprayLaunch    = 10.0f;    // section 6: launch speed, m/s, per m/s past the threshold
    float sprayDrag      = 0.6f;     // section 6: per second
    float spraySize      = 0.25f;    // section 6: metres across at birth; three times that at the end
    float sprayOpacity   = 0.6f;     // section 6
    glm::vec3 sprayColor { 0.95f, 0.97f, 1.0f };
    float foamStamp      = 0.4f;     // section 7: foam left per m/s past the threshold
    float foamFade       = 8.0f;     // section 7: seconds for the local foam to fade to 37%
    bool  boat           = true;     // Chapter 32 section 1: the boat is in the sea
    bool  followBoat     = false;    // Chapter 32 section 3: the camera orbits the boat
};

// One part of a prop, ready to draw: which uploaded mesh, which of its submeshes, where, and of what
// material (section 2).
struct PropPart
{
    uint32_t  mesh    = 0;            // index into SeaObjects::m_meshes
    uint32_t  submesh = 0;
    glm::mat4 model{ 1.0f };          // inside the prop: the rock's includes where the rock stands
    uint32_t material = 0;            // its number in the scene renderer
    bool cutout = false;
    bool doubleSided = false;
    bool      boat = false;           // Chapter 32 section 1: placed by the GPU's boat state, on top of `model`
};

// Everything that is in the sea. SeaDemo owns one and calls it at a few points of its frame.
class SeaObjects
{
public:
    SeaObjects() = default;
    SeaObjects(const SeaObjects&) = delete;
    SeaObjects& operator=(const SeaObjects&) = delete;

    InitializationResult Initialize(const DemoContext& context, vulkan_graphics::SceneRenderer& sceneRenderer,
                                    std::span<const VkImageView, SEA_CASCADE_COUNT> displacementMaps);
    void Shutdown();   // device idle first; safe after a partial Initialize, or none. Keeps the settings.

    VkImageView LocalFoamView() const    { return m_localFoam.view; }
    VkSampler   LocalFoamSampler() const { return m_localFoamSampler; }

    void HandleEvent(const window::Event& event);
    void Update(float deltaSeconds, scene::CameraControls& controls, scene::Transform& cameraTransform);
    void ReleaseAll() { m_heldKeys = 0; m_rudder = 0.0f; }
    void ReadResults(uint32_t frameIndex);
    InitializationResult ValidateSimulation(float deltaTime) const;
    InitializationResult RecordSimulation(VkCommandBuffer commandBuffer, uint32_t frameIndex,
                                          const SeaParameters& sea);
    void RecordDraw(VkCommandBuffer commandBuffer, uint32_t frameIndex, const SeaParameters& sea) const;
    void RecordShadowCasters(VkCommandBuffer commandBuffer, uint32_t frameIndex, uint32_t cascade) const;
    void RecordSpray(VkCommandBuffer commandBuffer, const RecordContext& frame, const SeaParameters& sea) const;

private:
    InitializationResult LoadProp(const std::filesystem::path& file, const glm::mat4& placement, bool boat);
    InitializationResult CreateBuffersAndImages();
    InitializationResult CreateProbeSet(std::span<const VkImageView, SEA_CASCADE_COUNT> displacementMaps);
    SprayParameters      PackSpray(const SeaParameters& sea, uint32_t boatSubsteps) const;
    InitializationResult CreatePipelines();

    DemoContext                     m_context;
    vulkan_graphics::SceneRenderer* m_sceneRenderer = nullptr;   // SeaDemo's: set 0, the camera

    // Section 2: the file's scene, and what of it is on the graphics card.
    scene::Scene                          m_propScene;
    std::vector<vulkan_graphics::GpuMesh> m_meshes;
    std::vector<PropPart>                 m_parts;

    VkPipelineLayout          m_propLayout = VK_NULL_HANDLE;
    std::array<VkPipeline, 2> m_propPipelines{};   // solid, with holes
    std::array<VkPipeline, 2> m_propShadowPipelines{};   // the same two, as the sun sees them

    vulkan_graphics::AllocatedBuffer m_probes;   // a vec4 for each point: the water that it saw
    VkSampler             m_repeatSampler  = VK_NULL_HANDLE;   // like Chapter 30's, for the maps
    VkDescriptorSetLayout m_probeSetLayout = VK_NULL_HANDLE;
    VkDescriptorPool      m_probePool      = VK_NULL_HANDLE;
    VkDescriptorSet       m_probeSet       = VK_NULL_HANDLE;
    VkPipelineLayout      m_probeLayout    = VK_NULL_HANDLE;
    VkPipeline            m_impactPipeline = VK_NULL_HANDLE;

    std::array<vulkan_graphics::AllocatedBuffer, vulkan_graphics::FRAMES_IN_FLIGHT> m_readback;
    std::array<bool, vulkan_graphics::FRAMES_IN_FLIGHT>                             m_readbackPending{};

    SeaObjectSettings m_settings;
    bool              m_reset = true;   // there is no last frame to compare with

    vulkan_graphics::AllocatedBuffer m_requests;             // the count, then SprayRequest[SPRAY_REQUEST_CAPACITY]
    SprayParticles                   m_spray;                // Chapter 21's system
    particles::ParticleCounters      m_counters{};           // for the panel, two frames old
    BoatState                   m_boat{};                // two frames old, too
    bool                        m_haveBoat    = false;   // m_boat holds something read back
    uint32_t                         m_frameNumber = 0;      // seeds the random numbers

    vulkan_graphics::AllocatedImage m_localFoam;                          // rgba16f, only r is used
    VkSampler                       m_localFoamSampler = VK_NULL_HANDLE;  // beyond the edge: no foam
    VkPipeline                      m_fadePipeline     = VK_NULL_HANDLE;

    vulkan_graphics::AllocatedImage m_foamMax;   // r32ui: the most foam that anybody brought (section 7)
    VkPipeline m_resolvePipeline = VK_NULL_HANDLE;

    vulkan_graphics::AllocatedBuffer m_boatState;   // BoatState (Chapter 32 section 1)
    VkPipeline            m_boatPipeline   = VK_NULL_HANDLE;   // Chapter 32

    uint32_t                    m_heldKeys    = 0;       // which arrow keys are down
    float                       m_throttle    = 0.0f;    // -0.5 astern .. 1 full ahead
    float                       m_rudder      = 0.0f;    // -1 port (left) .. 1 starboard (right)
};

} // namespace pf::demos::sea
```

</details>

Next: [33 — Path Tracing](33-Path-Tracing.md)
