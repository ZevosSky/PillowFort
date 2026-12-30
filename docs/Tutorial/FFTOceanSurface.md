# 29 — The FFT Ocean, page 3: the surface

**Chapter 29's pages:** [1. Part 1 — An FFT on the GPU](29-FFT-Ocean.md) · [2. Part 2 — The ocean's
maps](FFTOceanMaps.md) · **3. Part 3 — The surface**.

You have two maps. One says how far each point of the water is moved, the other where its
normal points. This page draws the water: a sheet of triangles that the first map moves and
the second one lights (section 10), a panel that nobody can break (section 11), and the
whole frame once more from its beginning (section 12).

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 16, in section 10 | A sheet of triangles, and a camera | A flat floor that goes with you |
| 17, in section 10 | The way from the maps to the shaders | The floor moves |
| 18, end of section 10 | What one sees in water | The sea |
| [19, end of section 11](#ocean-surface-checkpoint) | A panel that takes any number | The same sea, whatever you type |

What you need is in the [header of page 1](29-FFT-Ocean.md).

<a id="ocean-surface"></a>

# Part 3 — The surface (sections 10–12)

---

## 10. The surface

### A sheet from nothing

First draw the water without any waves. The sheet needs no vertex buffer. Its points lie at
equal distances, so the number of a vertex says where it is, as for the triangle of Chapter
6. One patch has 128 squares on each side, and each square is two triangles.

The maps repeat at their edges, and that is why you can lay the same patch side by side.
Each patch is one **instance** of the same draw. They lie around the patch in which the
camera stands, and go with it.

**Work it out:**

1. How many vertices does one patch have, and how many *different* points? What does that
   mean for the vertex shader?
2. The patch is 300 m wide. How far is one point from the next, and how many texels of the
   maps lie between them?

<details>
<summary>Check your answers</summary>

1. 128 · 128 · 6 = 98,304 vertices, and 129 · 129 = 16,641 points. So nearly every point is
   worked out six times. An index buffer (Chapter 11, section 3) would save most of that.
   Here it stays simple.
2. 2.3 m, and every second texel. What the points miss is not lost: the fragment shader
   reads the normals at every pixel.

</details>

The class gets a constructor, for the place where the camera starts, and everything that the
surface owns. Four of the six handles are for the maps, and wait for the next checkpoint.
The header includes

```cpp
#include "PillowFort/Scene/Camera.h"
#include "PillowFort/Scene/CameraControls.h"
#include "PillowFort/Scene/Transform.h"
#include "PillowFort/VulkanGraphics/FrameBindings.h"

#include <glm/glm.hpp>
```

and gets, in its public part and in its private one:

```cpp
    // OceanDemo.h, public (section 10).
    OceanDemo();   // CPU only: where the camera starts
    bool                 WantsCursorCaptured() const override { return m_controls.WantsCursorCaptured(); }
    void                 Deactivate() override { m_controls.ReleaseAll(); }
```

```cpp
    // OceanDemo.h, private (section 10).
    InitializationResult CreateSurface();            // section 10
    InitializationResult RecordSurface(VkCommandBuffer commandBuffer, const RecordContext& frame,
                       const OceanParameters& parameters);   // section 10

    vulkan_graphics::FrameBindings m_frameBindings;   // section 10: set 0, the camera

    // Section 10: the surface.
    VkSampler             m_sampler          = VK_NULL_HANDLE;
    VkDescriptorSetLayout m_surfaceSetLayout = VK_NULL_HANDLE;
    VkDescriptorPool      m_surfacePool      = VK_NULL_HANDLE;
    VkDescriptorSet       m_surfaceSet       = VK_NULL_HANDLE;
    VkPipelineLayout      m_surfaceLayout    = VK_NULL_HANDLE;
    VkPipeline            m_surfacePipeline  = VK_NULL_HANDLE;

    scene::Camera         m_camera;
    scene::Transform      m_cameraTransform;
    scene::CameraControls m_controls;
```

`FrameBindings` is Chapter 10's set 0, with nothing in it but the camera. The ocean needs no
lights, materials or shadows from the engine.

<a id="ch29-grid"></a>

### Attempt CH29-grid: a sheet that goes with you

Write `main` of `Shaders/Ocean/OceanSurface.vert.glsl`. This is its beginning:

```glsl
// Shaders/Ocean/OceanSurface.vert.glsl - a flat grid, built from gl_VertexIndex (section 10).
#version 450
#extension GL_GOOGLE_include_directive : require
#include "FrameBlock.glsl"   // set 0: frame.viewProjection, frame.cameraPosition
#include "OceanTypes.h"

layout(push_constant) uniform PushConstants
{
    OceanParameters parameters;
};

layout(location = 0) out vec3 worldPosition;
```

`OCEAN_GRID_CELLS`, 128, goes into `OceanTypes.h`, below the group size:

```c
/* The surface: quads along each side of one patch (section 10). */
#define OCEAN_GRID_CELLS 128
```

- Six vertices in a row make one square. The squares are counted row by row.
- The two triangles have to run counter-clockwise *seen from above*. x goes to the right and
  z towards you, so in a drawing on paper z goes *down*. Draw a square, and write down its
  six corners.
- `parameters.tiles` is the number of patches along one edge of the whole sheet, 3 for now,
  and always odd. The instances are counted row by row as well, and the one in the middle is
  the patch that the camera stands in: `frame.cameraPosition` divided by the size of a
  patch.
- For now y is 0.

**Acceptance:** Checkpoint 16.

**Transfer:** why is `tiles` always odd?

<details>
<summary>Hint 1: from a number to a square and a corner</summary>

`gl_VertexIndex / 6` is the square, `gl_VertexIndex % 6` the corner in it. The square is in
column `square % OCEAN_GRID_CELLS` and in row `square / OCEAN_GRID_CELLS`.

</details>

<details>
<summary>Hint 2: counter-clockwise from above</summary>

(0, 0), (0, 1), (1, 1): first down, then to the right. The other triangle is (0, 0), (1, 1), (1, 0).

</details>

<details>
<summary>Hint 3: numbers below zero</summary>

If the camera stands at x = −1, it is in patch −1, and not in patch 0. `floor` does that.
Turning a number into an `int` would not.

</details>

<details>
<summary>Worked solution: <code>main</code>, flat</summary>

```glsl
void main()
{
    // Which quad, and which of its six corners. Two triangles, counter-clockwise
    // seen from above (+Y): Chapter 11's frontFace.
    const uvec2 corners[6] = uvec2[](uvec2(0, 0), uvec2(0, 1), uvec2(1, 1),
                                     uvec2(0, 0), uvec2(1, 1), uvec2(1, 0));
    uint  quad   = uint(gl_VertexIndex) / 6u;
    uvec2 corner = uvec2(quad % OCEAN_GRID_CELLS, quad / OCEAN_GRID_CELLS) + corners[gl_VertexIndex % 6];
    vec2  inPatch = vec2(corner) / float(OCEAN_GRID_CELLS) * parameters.patchSize;   // 0 .. L metres

    // Which patch: tiles x tiles of them, one per instance, centred on the patch
    // under the camera, so the sea follows you wherever you fly.
    int   tiles = int(parameters.tiles);
    ivec2 tile  = ivec2(gl_InstanceIndex % tiles, gl_InstanceIndex / tiles) - tiles / 2;
    vec2  cameraPatch = floor(frame.cameraPosition.xz / parameters.patchSize);
    vec2  gridPosition = (cameraPatch + vec2(tile)) * parameters.patchSize + inPatch;
    worldPosition = vec3(gridPosition.x, 0.0, gridPosition.y);   // flat, for now
    gl_Position   = frame.viewProjection * vec4(worldPosition, 1.0);
}
```

**The transfer.** Only then is there a patch in the middle, with as many on the one side as
on the other.

</details>

For now the fragment shader paints squares of 10 m, so that you can see where the sheet is.
`Shaders/Ocean/OceanSurface.frag.glsl`:

```glsl
// Shaders/Ocean/OceanSurface.frag.glsl - for now, squares of 10 m, and every second patch darker.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "OceanTypes.h"

layout(push_constant) uniform PushConstants
{
    OceanParameters parameters;
};

layout(location = 0) in vec3 worldPosition;

layout(location = 0) out vec4 outColor;

void main()
{
    ivec2 square = ivec2(floor(worldPosition.xz / 10.0));
    ivec2 tile   = ivec2(floor(worldPosition.xz / parameters.patchSize));
    float light  = ((square.x + square.y) & 1) == 0 ? 0.5 : 0.3;
    if (((tile.x + tile.y) & 1) != 0) { light *= 0.5; }
    outColor = vec4(0.2 * light, light, light, 1.0);
}
```

### A pipeline, a camera, a draw

You have done all of this for other demos. **Write it:**

- **The constructor** puts the camera 12 m above the water, turned 8° down, in the fly
  controller with 20 m/s. The near plane is at 0.5 m and the far one at 5 km.
- **`CreateSurface`** makes a pipeline layout, with the camera's set 0 and `OceanParameters`
  as push constants for *both* shaders, and the pipeline. It needs depth, because near waves
  hide far ones. Would you cull the back faces?
- **`RecordSurface`** writes the camera into this frame's buffer, opens the scene pass,
  cleared to the color of the sky, and draws. How many vertices, and how many instances?
- `Setup` begins with the frame bindings and calls `CreateSurface` after the compute
  pipelines. In `Record`, step 8 takes the place of the blue. `Update` begins with the
  camera, as every demo's does that has one. `Teardown` gives it all back.
- The settings get the color of the sky and `tileRadius`: how many patches you see between
  the middle one and each edge of the sheet, 1 for now. In `PackParameters` that becomes
  `tiles`, twice as many and one more, after it has been brought into 0 to 4. The panel gets
  a slider for it, "Patches each side".

<details>
<summary>The pieces</summary>

Would you cull? No. Seen from above the sheet runs counter-clockwise, so the water would
vanish from below, and that is no loss. But where a crest folds over, its triangles are
turned round, and culling would tear holes into just these crests.

```cpp
OceanDemo::OceanDemo()
{
    m_controls.active             = scene::ControllerKind::Fly;
    m_controls.fly.moveSpeed      = 20.0f;
    m_camera.nearPlane            = 0.5f;
    m_camera.farPlane             = 5000.0f;
    m_cameraTransform.translation = glm::vec3(0.0f, 12.0f, 0.0f);
    m_cameraTransform.rotation    = scene::rotationFromYawPitch({ .yaw = 0.0f, .pitch = glm::radians(-8.0f) });
}
```

```cpp
InitializationResult OceanDemo::CreateSurface()
{
    // Set 0 is the camera-only frame bindings (Chapter 10 section 7). The maps will be set 1.
    const VkDescriptorSetLayout setLayouts[] = { m_frameBindings.FrameSetLayout() };
    const VkPushConstantRange   pushRange{
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        .offset     = 0,
        .size       = sizeof(OceanParameters),
    };
    const VkPipelineLayoutCreateInfo pipelineLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 1,
        .pSetLayouts            = setLayouts,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    VkPipelineLayout createdSurfaceLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &pipelineLayoutInfo, nullptr, &createdSurfaceLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the ocean surface.");
    }
    m_surfaceLayout = createdSurfaceLayout;

    // Depth on, like every scene pipeline (Chapter 10 section 9), at the scene's
    // sample count (Chapter 18). No culling: where a crest folds over, its
    // triangles face down, and culling them would punch holes in the crest.
    const GraphicsPipelineDesc desc{
        .vertexShader   = "Ocean/OceanSurface.vert.spv",
        .fragmentShader = "Ocean/OceanSurface.frag.spv",
        .colorFormats   = { &m_context.formats.color, 1 },
        .depthFormat    = m_context.formats.depth,
        .depthTest      = true,
        .depthWrite     = true,
        .depthCompare   = VK_COMPARE_OP_LESS,
        .cullMode       = VK_CULL_MODE_NONE,
        .frontFace      = VK_FRONT_FACE_COUNTER_CLOCKWISE,
        .layout         = m_surfaceLayout,
        .samples        = m_context.formats.samples,
    };
    m_surfacePipeline = createGraphicsPipeline(m_context.vulkan.device, m_context.pipelineCache, desc);
    if (m_surfacePipeline == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the ocean surface pipeline failed.");
    }
    return InitializationResult::success();
}
```

```cpp
InitializationResult OceanDemo::RecordSurface(VkCommandBuffer commandBuffer, const RecordContext& frame,
                              const OceanParameters& parameters)
{
    // The camera, into this slot's frame buffer (Chapter 10 section 7).
    const VkExtent2D extent = frame.targets.extent;
    const float      aspect = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    shared::FrameData frameData = makeFrameData(scene::viewMatrix(m_cameraTransform.Matrix()),
        m_camera.Projection(aspect), m_cameraTransform.translation, m_time, m_deltaTime);
    if (auto result = m_frameBindings.WriteFrameData(frame.frameIndex, frameData); !result) { return result; }

    // Cleared to the horizon's color, so the haze runs into the sky without a line.
    const VkClearColorValue sky{ { parameters.skyColor.r, parameters.skyColor.g, parameters.skyColor.b, 1.0f } };
    beginScenePass(commandBuffer, frame.targets, &sky);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_surfacePipeline);
    m_frameBindings.BindFrameSet(commandBuffer, m_surfaceLayout, frame.frameIndex);
    vkCmdPushConstants(commandBuffer, m_surfaceLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(parameters), &parameters);

    // Six vertices per quad, one instance per patch, no vertex buffer.
    vkCmdDraw(commandBuffer, 6 * OCEAN_GRID_CELLS * OCEAN_GRID_CELLS, parameters.tiles * parameters.tiles, 0, 0);

    endScenePass(commandBuffer);
    return InitializationResult::success();
}
```

`Setup`, before `CreateImages` and after `CreateComputePipelines`:

```cpp
    if (auto result = m_frameBindings.Initialize(m_context.vulkan);
        !result)
    {
        return result;
    }
```

```cpp
    if (auto result = CreateSurface(); !result)          { return result; }   // section 10
```

`Record`, in place of its last lines, from `const VkClearColorValue sky` to `handBackSceneTarget`:

```cpp
    // 8. Section 10: the sea, then the scene target goes back to the engine.
    if (auto result = RecordSurface(commandBuffer, frame, parameters); !result) { return result; }
    handBackSceneTarget(commandBuffer, frame.targets);
```

`Update`, at its beginning:

```cpp
    for (const window::Event& event : input.events)
    {
        m_controls.HandleEvent(event);
    }
    m_controls.Update(input.deltaSeconds, m_cameraTransform);
    scene::drawCameraPanel(m_camera, m_controls, m_cameraTransform);
```

`OceanSettings`, at its end:

```cpp
    glm::vec3 skyColor   { 0.70f, 0.80f, 0.90f };   // sRGB, at the horizon
    int   tileRadius    = 1;                // patches drawn on each side of the camera's
```

`PackParameters`, before the `return`, then after `.wind`, and as its last field:

```cpp
    const uint32_t tileRadius = static_cast<uint32_t>(std::clamp(m_settings.tileRadius, 0, 4));
```

```cpp
        .skyColor      = glm::vec4(scene::srgbToLinear(m_settings.skyColor), 0.0f),
```

```cpp
        .tiles         = 2u * tileRadius + 1u,
```

The panel, at its end:

```cpp
        ImGui::SliderInt("Patches each side", &settings.tileRadius, 0, 4);
```

`Teardown`, whole. This is its last version:

```cpp
void OceanDemo::Teardown()
{
    // Chapter 09 waited for the device. Reverse order of Setup; null handles are
    // no-ops, so a partial Setup is safe. The CPU state is kept.
    if (m_previewTexture != VK_NULL_HANDLE)
    {
        ImGui_ImplVulkan_RemoveTexture(m_previewTexture);
        m_previewTexture = VK_NULL_HANDLE;
    }

    const VkDevice device = m_context.vulkan.device;
    VkPipeline* pipelines[] = { &m_surfacePipeline, &m_assemblePipeline, &m_animatePipeline, &m_spectrumPipeline,
                                &m_previewPipeline, &m_testWavePipeline, &m_fftPipeline };
    for (VkPipeline* pipeline : pipelines)
    {
        vkDestroyPipeline(device, *pipeline, nullptr);
        *pipeline = VK_NULL_HANDLE;
    }
    vkDestroyPipelineLayout(device, m_surfaceLayout, nullptr);
    vkDestroyDescriptorPool(device, m_surfacePool, nullptr);   // frees the surface's set
    vkDestroyDescriptorSetLayout(device, m_surfaceSetLayout, nullptr);
    vkDestroySampler(device, m_sampler, nullptr);
    vkDestroyPipelineLayout(device, m_oceanLayout, nullptr);
    vkDestroyPipelineLayout(device, m_fftLayout, nullptr);
    vkDestroyDescriptorPool(device, m_oceanPool, nullptr);   // frees the ocean's set
    vkDestroyDescriptorPool(device, m_fftPool, nullptr);     // frees the FFT's two
    vkDestroyDescriptorSetLayout(device, m_oceanSetLayout, nullptr);
    vkDestroyDescriptorSetLayout(device, m_fftSetLayout, nullptr);

    AllocatedImage* images[] = { &m_preview, &m_normals, &m_displacement, &m_spectrumB[1], &m_spectrumB[0],
                                 &m_spectrumA[1], &m_spectrumA[0], &m_h0 };
    for (AllocatedImage* image : images)
    {
        destroyImage(m_context.vulkan, *image);   // null handles: no-op
    }
    m_frameBindings.Shutdown();

    m_surfaceLayout  = m_oceanLayout = m_fftLayout = VK_NULL_HANDLE;
    m_surfacePool    = m_oceanPool = m_fftPool = VK_NULL_HANDLE;
    m_surfaceSetLayout = m_oceanSetLayout = m_fftSetLayout = VK_NULL_HANDLE;
    m_sampler        = VK_NULL_HANDLE;
    m_surfaceSet     = m_oceanSet = VK_NULL_HANDLE;
    m_fftSets        = {};
}
```

</details>

### Checkpoint 16: a floor

Run `GenerateProjects.bat`, build, and start with `--demo Ocean`. You stand 12 m above a
flat floor of 10 m squares. Every second patch is darker. Hold the right mouse button to
look around, and fly with W, A, S and D.

1. Look ahead. Where the floor ends you see the color of the sky. Is that where the horizon
   should be?
2. **Predict:** you fly forward, slowly. When does the floor get longer, and by how much?
   (You start at x = 0 and z = 0, which is a corner of a patch.)
3. **Patches each side** at 0, and at 4.
4. Go under the floor and look up.

<details>
<summary>What you see</summary>

1. No. The floor ends 300 m ahead, and that is 2.3° *below* the horizon, seen from 12 m.
2. At once. As soon as you have left the corner you are in the next patch, and everything
   moves on by 300 m. Then nothing changes until you have flown through that patch.
3. One patch, and 9 × 9 of them. If you see none at 0, turn round: at the beginning it lies
   behind you, on the right. The floor never moves under you. It gets new pieces ahead, and
   loses others behind.
4. The floor is there from below, too.

If the floor is not there at all, look at the corners: with `BACK` for culling and a wrong
order it is seen only from below. If it stays behind when you fly, the camera's patch is
missing.

</details>

### The maps come in

Two things change in the shaders: where a point is, and which way it faces. But first the
maps have to get there.

**Work it out:**

1. A texture coordinate is a place on the water divided by the size of a patch. So it is 1.2
   in the next patch. What must the sampler do there?
2. Texel *t* of the maps belongs to the point *t* · *L* / *N*. But the texture coordinate 0
   is the *left edge* of texel 0, where a sampler blends it with its neighbor. Which
   coordinate is the middle of texel *t*? What do you have to add to every coordinate?
3. Both maps are written by the assemble pass, and read by the surface in the same frame,
   and written again in the next one. Which shader reads which map? Write down the four
   barriers: stages, accesses, layouts.
4. The preview pass reads both maps as well, as storage images. Where in the frame do the
   barriers have to stand?

<details>
<summary>Check your answers</summary>

1. What it does at 0.2: start again. `REPEAT`, in both directions.
2. (*t* + 0.5) / *N*. So half a texel, 0.5 / *N*.
3. The displacement is read by the *vertex* shader, the normals by the *fragment* shader:

| Barrier | What came before | What comes after | Layout |
| --- | --- | --- | --- |
| Displacement, before the draw | `COMPUTE_SHADER`, storage write | `VERTEX_SHADER`, sampled read | `GENERAL` to `SHADER_READ_ONLY_OPTIMAL` |
| Normals, before the draw | the same | `FRAGMENT_SHADER`, sampled read | the same |
| Displacement, in the next frame | `VERTEX_SHADER`, `NONE` | `COMPUTE_SHADER`, storage write | `UNDEFINED` to `GENERAL` |
| Normals, in the next frame | `FRAGMENT_SHADER`, `NONE` | the same | the same |

4. The first two after the preview pass, for it needs the maps in `GENERAL`. The other two
   at the beginning of the frame. So each pair stands beside the barrier for the preview's
   own image.

</details>

<a id="ch29-a-surface-that-reads-the-maps-honestly"></a>

### Attempt CH29-a-surface-that-reads-the-maps-honestly: two maps, two stages

- **`CreateSurface`** gets three parts before the pipeline layout: a sampler with linear
  filtering that repeats; set 1 with two combined image samplers, each for the one stage
  that reads it; and the two writes. In these you have to name a layout. Which one? The
  pipeline layout has two sets now.
- **`Record`** gets the four barriers, and `RecordSurface` binds set 1.
- **The vertex shader** gets

  ```glsl
  layout(set = 1, binding = 0) uniform sampler2D displacementMap;

  layout(location = 1) out vec2 surfaceUv;
  ```

  and adds the displacement of its place on the *flat* sheet. A vertex shader cannot choose
  a mip level by itself, so it reads with `textureLod(…, uv, 0.0)`.
- **The fragment shader**, for now, shows the normal as a color, like the preview:

  ```glsl
  // Shaders/Ocean/OceanSurface.frag.glsl - for now, the normal as a color, as in the preview.
  #version 450
  #extension GL_GOOGLE_include_directive : require
  #include "FrameBlock.glsl"
  #include "OceanTypes.h"

  layout(set = 1, binding = 1) uniform sampler2D normalMap;

  layout(push_constant) uniform PushConstants
  {
      OceanParameters parameters;
  };

  layout(location = 0) in vec3 worldPosition;
  layout(location = 1) in vec2 surfaceUv;

  layout(location = 0) out vec4 outColor;

  void main()
  {
      vec3 normal = normalize(texture(normalMap, surfaceUv).xyz);
      outColor    = vec4(0.5 + 0.5 * normal, 1.0);
  }
  ```

**Acceptance:** Checkpoint 17.

**Transfer:** in the panel you make the patch 600 m wide. How far apart are the points of
the sheet now, and how far the texels of the maps? A wave needs at least two points, or two
texels. Which waves are missing now, and which of them would more squares in the sheet bring
back?

<details>
<summary>Hint 1: the layout in the descriptors</summary>

Not the one in which the maps are now, but the one in which they are *while the surface is drawn*.

</details>

<details>
<summary>Hint 2: the coordinate</summary>

`gridPosition / parameters.patchSize`, plus half a texel. `textureSize(displacementMap, 0)`
says how many texels there are.

</details>

<details>
<summary>Hint 3: which place the fragment shader uses</summary>

Hand it the coordinate that the vertex shader has used, as `surfaceUv`. The *moved* place
would be wrong. The normal belongs to the point, wherever it has gone.

</details>

<details>
<summary>Worked solution: sampler, set, barriers, and the vertex shader</summary>

`CreateSurface`, up to the pipeline, which stays as it is:

```cpp
InitializationResult OceanDemo::CreateSurface()
{
    // Linear filtering between texels, and REPEAT: the maps tile, so every patch
    // reads the same texels and the edges meet.
    const VkSamplerCreateInfo samplerInfo{
        .sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter    = VK_FILTER_LINEAR,
        .minFilter    = VK_FILTER_LINEAR,
        .mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
    };
    VkSampler createdSampler = VK_NULL_HANDLE;
    if (vkCreateSampler(m_context.vulkan.device, &samplerInfo, nullptr, &createdSampler) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateSampler failed for the ocean surface.");
    }
    m_sampler = createdSampler;

    // Set 1: the displacement for the vertex shader, the normals for the fragment shader.
    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding         = 0,
          .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_VERTEX_BIT },
        { .binding         = 1,
          .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT },
    };
    if (!createDescriptorSets(m_context.vulkan, bindings, m_surfaceSetLayout, m_surfacePool, { &m_surfaceSet, 1 }))
    {
        return InitializationResult::failure("Creating the ocean surface's descriptor set failed.");
    }

    // The layout the maps are in while the surface draws: Record moves them there.
    const VkDescriptorImageInfo maps[] = {
        { .sampler = m_sampler, .imageView = m_displacement.view, .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
        { .sampler = m_sampler, .imageView = m_normals.view,      .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
    };
    const VkWriteDescriptorSet writes[] = {
        { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
          .dstSet          = m_surfaceSet,
          .dstBinding      = 0,
          .descriptorCount = 1,
          .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
          .pImageInfo      = &maps[0] },
        { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
          .dstSet          = m_surfaceSet,
          .dstBinding      = 1,
          .descriptorCount = 1,
          .descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
          .pImageInfo      = &maps[1] },
    };
    vkUpdateDescriptorSets(m_context.vulkan.device, 2, writes, 0, nullptr);

    // Set 0 is the camera-only frame bindings (Chapter 10 section 7), set 1 the maps;
    // both shaders read OceanParameters.
    const VkDescriptorSetLayout setLayouts[] = { m_frameBindings.FrameSetLayout(), m_surfaceSetLayout };
    const VkPushConstantRange   pushRange{
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        .offset     = 0,
        .size       = sizeof(OceanParameters),
    };
    const VkPipelineLayoutCreateInfo pipelineLayoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 2,
        .pSetLayouts            = setLayouts,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
    VkPipelineLayout createdSurfaceLayout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(m_context.vulkan.device, &pipelineLayoutInfo, nullptr, &createdSurfaceLayout) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreatePipelineLayout failed for the ocean surface.");
    }
    m_surfaceLayout = createdSurfaceLayout;
```

`Record`: the return trips in step 1, before the preview's.

```cpp
    transitionImage(commandBuffer, m_displacement.image,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    transitionImage(commandBuffer, m_normals.image,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
```

and the others in step 7, before the preview's.

```cpp
    transitionImage(commandBuffer, m_displacement.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    transitionImage(commandBuffer, m_normals.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
```

`RecordSurface`, after `BindFrameSet`:

```cpp
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_surfaceLayout,
                            1, 1, &m_surfaceSet, 0, nullptr);
```

`OceanSurface.vert.glsl`, whole:

```glsl
// Shaders/Ocean/OceanSurface.vert.glsl - a flat grid, built from gl_VertexIndex,
// moved by the displacement map (section 10).
#version 450
#extension GL_GOOGLE_include_directive : require
#include "FrameBlock.glsl"   // set 0: frame.viewProjection, frame.cameraPosition
#include "OceanTypes.h"

layout(set = 1, binding = 0) uniform sampler2D displacementMap;

layout(push_constant) uniform PushConstants
{
    OceanParameters parameters;
};

layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec2 surfaceUv;

void main()
{
    // Which quad, and which of its six corners. Two triangles, counter-clockwise
    // seen from above (+Y): Chapter 11's frontFace.
    const uvec2 corners[6] = uvec2[](uvec2(0, 0), uvec2(0, 1), uvec2(1, 1),
                                     uvec2(0, 0), uvec2(1, 1), uvec2(1, 0));
    uint  quad   = uint(gl_VertexIndex) / 6u;
    uvec2 corner = uvec2(quad % OCEAN_GRID_CELLS, quad / OCEAN_GRID_CELLS) + corners[gl_VertexIndex % 6];
    vec2  inPatch = vec2(corner) / float(OCEAN_GRID_CELLS) * parameters.patchSize;   // 0 .. L metres

    // Which patch: tiles x tiles of them, one per instance, centred on the patch
    // under the camera, so the sea follows you wherever you fly.
    int   tiles = int(parameters.tiles);
    ivec2 tile  = ivec2(gl_InstanceIndex % tiles, gl_InstanceIndex / tiles) - tiles / 2;
    vec2  cameraPatch = floor(frame.cameraPosition.xz / parameters.patchSize);
    vec2  gridPosition = (cameraPatch + vec2(tile)) * parameters.patchSize + inPatch;

    // Texel t of the maps belongs to the point t * L / N, and a texel's centre is
    // at texture coordinate (t + 0.5) / N. The sampler repeats, so every patch
    // reads the same maps. textureLod: a vertex shader has no derivatives to pick a level with.
    vec2 uv = gridPosition / parameters.patchSize + 0.5 / vec2(textureSize(displacementMap, 0));
    vec3 displacement = textureLod(displacementMap, uv, 0.0).xyz;

    worldPosition = vec3(gridPosition.x, 0.0, gridPosition.y) + displacement;
    surfaceUv     = uv;
    gl_Position   = frame.viewProjection * vec4(worldPosition, 1.0);
}
```

**The transfer.** The points are 4.7 m apart, the texels 2.3 m. Everything shorter than 4.7
m is not in the maps, and no sheet can bring it back, however fine it is. But the waves from
4.7 to 9.4 m *are* in the maps, and fall between the points of the sheet. Those you would
see with more squares.

</details>

### Checkpoint 17: the floor moves

Build. The floor is a sea, in the colors of its normals. Low above the water you see the
waves run away from you, with the wind.

1. Set **Choppiness** to 0, and then to 2. Look at the crests from the side.
2. Fly across the edges of the patches. Do you find one?
3. **Predict:** the sampler gets `CLAMP_TO_EDGE` in place of `REPEAT`, for one run. What do
   the nine patches look like?
4. In the hand-over of the *displacement*, write `VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT`
   in place of `VERTEX_SHADER`. What does validation say? And what does the picture say?

<details>
<summary>What you see</summary>

1. Round hills, and then sharp crests with broad troughs between them.
2. No. The maps end where they begin.
3. One patch is a sea. (At the beginning it is behind you, on the right.) In all the others
   the coordinate stays at the edge of the maps. So their first or last row is drawn out
   into long furrows, and in the corners there is one flat color.
4. `SYNC-HAZARD-READ-AFTER-WRITE` at the `vkCmdDraw`: this read happens at `VERTEX_SHADER`.
   The barrier makes only the fragment shader wait. The vertex shader runs before that, and
   may read a map that is still being written. The picture is right all the same, most of
   the time. That is what makes this mistake a bad one.

Put 3 and 4 back.

</details>

### What you see in water

Water has hardly a color of its own. Look into a lake at your feet, and you see the ground.
Look across it, and you see the sky and the other shore. How much of the light a surface
reflects depends on the angle at which you look at it. A good approximation for water is
Schlick's:

```text
F = 0.02 + 0.98 · (1 − cos θ)⁵
```

θ is the angle between the normal and the direction to your eye. It is 0 if you look straight down.

**Work it out:** how much is reflected at 0°, at 60° and at 85°? You stand 12 m above the
water. How far away is the place that you see at 85°?

<details>
<summary>Check your answers</summary>

| Angle | 0° | 45° | 60° | 70° | 80° | 85° | 89° |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Reflected | 2% | 2% | 5% | 14% | 40% | 64% | 92% |

12 m · tan 85° = 137 m. So from there on you see mostly sky, and near your feet mostly the
water itself. And every wave turns its sides a little towards you or away from you. That is
what you see of it.

</details>

### A sun, and a few numbers

The shader will need the color of the water, the direction and the strength of the sun, and
how far one can see through the haze. All of them are 0 so far. So they come first.

`parameters.sun.xyz` is the direction in which the sunlight *travels*. In C++ it comes from
two angles of the panel, in a function at file scope. An azimuth of 0 is where the camera
looks at the beginning, −Z, and it grows towards +X:

```cpp
static glm::vec3 sunTravelDirection(float elevationDegrees, float azimuthDegrees);
```

**Write it.** Then the settings get the color of the water, the sun and the haze,
`PackParameters` hands them over, and the panel shows them.

<details>
<summary>The pieces</summary>

Above the namespace in `OceanDemo.cpp`:

```cpp
// File scope, above the namespace block. The direction sunlight travels, from the
// panel's two angles: the reverse of "toward the sun".
static glm::vec3 sunTravelDirection(float elevationDegrees, float azimuthDegrees)
{
    const float elevation = glm::radians(elevationDegrees);
    const float azimuth   = glm::radians(azimuthDegrees);
    const glm::vec3 towardSun{ std::cos(elevation) * std::sin(azimuth),
                               std::sin(elevation),
                               -std::cos(elevation) * std::cos(azimuth) };
    return -towardSun;
}
```

`OceanSettings`: the color of the water before that of the sky, and the sun and the haze after it.

```cpp
    glm::vec3 waterColor { 0.03f, 0.16f, 0.20f };   // sRGB
```

```cpp
    float sunElevation  = 15.0f;            // degrees above the horizon
    float sunAzimuth    = 0.0f;             // degrees, turning from -Z toward +X
    float sunIntensity  = 20.0f;            // how bright its reflection is
    float hazeDistance  = 900.0f;           // metres
```

`PackParameters`, whole:

```cpp
OceanParameters OceanDemo::PackParameters() const
{
    uint32_t flags = 0;
    if (m_settings.testMirror)  { flags |= OCEAN_FLAG_TEST_MIRROR; }
    if (m_settings.skipSignFix) { flags |= OCEAN_FLAG_NO_SIGN_FIX; }

    // Part 2: directions from angles, linear colors from the swatches, and the
    // clock, wrapped at the loop period so a long run keeps its precision.
    const float     windAzimuth = glm::radians(m_settings.windAzimuth);
    const glm::vec2 windToward { std::sin(windAzimuth), -std::cos(windAzimuth) };   // x and z, like the sun's azimuth
    const glm::vec3 sunTravel  = sunTravelDirection(m_settings.sunElevation, m_settings.sunAzimuth);
    const float     shaderTime = m_settings.loopPeriod > 0.0f ? std::fmod(m_time, m_settings.loopPeriod) : m_time;
    // Clamped before it is converted: Update packs, too, for its clock, and the
    // setting may hold any number.
    const uint32_t tileRadius = static_cast<uint32_t>(std::clamp(m_settings.tileRadius, 0, 4));

    return OceanParameters{
        .wind          = glm::vec4(windToward, m_settings.windSpeed, 0.0f),
        .sun           = glm::vec4(sunTravel, m_settings.sunIntensity),
        .waterColor    = glm::vec4(scene::srgbToLinear(m_settings.waterColor), 0.0f),
        .skyColor      = glm::vec4(scene::srgbToLinear(m_settings.skyColor), 0.0f),
        .amplitude     = m_settings.amplitude,
        .patchSize     = m_settings.patchSize,
        .suppression   = m_settings.suppression,
        .choppiness    = m_settings.choppiness,
        .time          = shaderTime,
        .loopPeriod    = m_settings.loopPeriod,
        .foamThreshold = m_settings.foamThreshold,
        .hazeDistance  = m_settings.hazeDistance,
        .previewGain   = m_settings.previewGain,
        .seed          = static_cast<uint32_t>(m_settings.seed),
        .view          = static_cast<uint32_t>(m_settings.view),
        .flags         = flags,
        .testWaveX     = m_settings.testWaveX,
        .testWaveZ     = m_settings.testWaveZ,
        .tiles         = 2u * tileRadius + 1u,
    };
}
```

The panel, before "Patches each side":

```cpp
        debug_panels::colorEdit3("Water", &settings.waterColor.x);
        debug_panels::colorEdit3("Sky", &settings.skyColor.x);
        debug_panels::sliderFloat("Sun elevation", &settings.sunElevation, 0.0f, 90.0f);
        debug_panels::sliderFloat("Sun azimuth", &settings.sunAzimuth, -180.0f, 180.0f);
        debug_panels::sliderFloat("Sun glint", &settings.sunIntensity, 0.0f, 100.0f);
        debug_panels::sliderFloat("Haze (m)", &settings.hazeDistance, 50.0f, 5000.0f, "%.0f", ImGuiSliderFlags_Logarithmic);
```

</details>

<a id="ch29-water"></a>

### Attempt CH29-water: sky, sun, foam and haze

The fragment shader gets its last version. It begins like this, with the sky in a direction,
bright at the horizon and darker and bluer above:

```glsl
// Shaders/Ocean/OceanSurface.frag.glsl - water: the sky it reflects, the color
// it sends back up, the sun's glint, foam, and haze (section 10). Linear values.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "FrameBlock.glsl"
#include "OceanTypes.h"

layout(set = 1, binding = 1) uniform sampler2D normalMap;

layout(push_constant) uniform PushConstants
{
    OceanParameters parameters;
};

layout(location = 0) in vec3 worldPosition;
layout(location = 1) in vec2 surfaceUv;

layout(location = 0) out vec4 outColor;

// The sky in a direction: the horizon color, darker and bluer toward the top.
vec3 skyColor(vec3 direction)
{
    float up = clamp(direction.y, 0.0, 1.0);
    return parameters.skyColor.rgb * mix(vec3(1.0), vec3(0.45, 0.6, 0.85), up);
}
```

`main` takes the normal and *J* from the map, makes the direction to the eye, and then does
four things. **Build after each of them.**

1. **The sky in the water.** What you see in the mirror is the sky in the direction
   `reflect(-toEye, normal)`. The rest, 1 − *F*, is the light that went into the water and
   comes out again: `waterColor`, times 0.4 + 0.6 · `lit`. `lit` is how much the surface
   faces the sun, the dot product of the normal with the direction *to* the sun, and never
   below 0.
2. **The sun in the mirror.** Add it to the sky before you mix: the dot product of the
   mirror direction and the direction to the sun, to the power of 800, times
   `parameters.sun.w`, times the color (1.0, 0.95, 0.85).
3. **Foam.** Where *J* is below the threshold, the color goes over to white, 0.8 · (0.5 +
   0.5 · `lit`). At the threshold there is none of it yet, and 0.3 below it nothing else.
4. **Haze.** Far water takes on the color of the sky at the horizon. After *r* metres
   `1 − exp(−r / hazeDistance)` of its own color is lost. (Do not call your variable
   `distance`. That is a function in GLSL.)

**Acceptance:** Checkpoint 18. And a sea without waves: with a **Wind speed** of 1 the water
is flat. Work out before you look where the sun must stand in it. It is 15° high, and you
are 12 m above the water. How far below the horizon do you see its mirror image, and how far
away on the water is that place?

**Transfer:** with a haze of 900 m, how far would the water have to reach, until 95 % of its
color is lost? How many patches is that?

<details>
<summary>Hint 1: which way the vectors point</summary>

All of them away from the surface: the normal, `toEye`, `toSun`. `reflect` wants the
direction *towards* the surface, so it gets `-toEye`. And the sun comes as the direction of
its light, so `toSun` is the negative of it.

</details>

<details>
<summary>Hint 2: three times <code>mix</code></summary>

`mix(body, mirror, fresnel)`. Then `mix(color, white, foam)`, and
`mix(color, parameters.skyColor.rgb, haze)`.

</details>

<details>
<summary>Hint 3: the foam as one line</summary>

`clamp((parameters.foamThreshold - jacobian) / 0.3, 0.0, 1.0)`.

</details>

<details>
<summary>Worked solution: <code>OceanSurface.frag.glsl</code></summary>

```glsl
void main()
{
    vec4  surface  = texture(normalMap, surfaceUv);
    vec3  normal   = normalize(surface.xyz);
    float jacobian = surface.w;

    vec3  toEye        = normalize(frame.cameraPosition.xyz - worldPosition);
    vec3  toSun        = -parameters.sun.xyz;
    float sunIntensity = parameters.sun.w;

    // 1. Reflection. Water reflects 2% of the light looking straight down and
    //    nearly all of it at a grazing angle: Schlick's approximation of Fresnel.
    vec3  reflected = reflect(-toEye, normal);
    float facing    = clamp(dot(normal, toEye), 0.0, 1.0);
    float fresnel   = 0.02 + 0.98 * pow(1.0 - facing, 5.0);
    vec3  mirror    = skyColor(reflected)
                    + sunIntensity * pow(max(dot(reflected, toSun), 0.0), 800.0) * vec3(1.0, 0.95, 0.85);

    // 2. The water's own color, the light that went in and came back out:
    //    brighter where the surface faces the sun (Lambert, Chapter 11 section 14).
    float lit   = max(dot(normal, toSun), 0.0);
    vec3  body  = parameters.waterColor.rgb * (0.4 + 0.6 * lit);
    vec3  color = mix(body, mirror, fresnel);

    // 3. Foam where the surface is squeezed (section 9), fading in over 0.3 of
    //    Jacobian below the threshold.
    float foam = clamp((parameters.foamThreshold - jacobian) / 0.3, 0.0, 1.0);
    color = mix(color, vec3(0.8) * (0.5 + 0.5 * lit), foam);

    // 4. Haze: far water fades toward the horizon color; with few patches their edge still shows.
    float range = length(frame.cameraPosition.xyz - worldPosition);
    color = mix(color, parameters.skyColor.rgb, 1.0 - exp(-range / parameters.hazeDistance));

    outColor = vec4(color, 1.0);
}
```

**The flat sea.** The mirror image is as far below the horizon as the sun is above it, 15°.
Under this angle you look at a place 12 m / tan 15° = 45 m away. There stands one bright,
round spot, about 8° wide, and it goes with you when you fly.

**The transfer.** 1 − 0.95 = 0.05, and exp(−3) is about that. So three times 900 m, 2.7 km,
nine patches in front of you. The slider ends at four.

</details>

### Checkpoint 18: water

Build. You look over a sea under a pale sky. There is no sun in that sky. You see it only in
the water, where a glittering path leads towards the place at which it would stand, low and
straight ahead.

1. The path is broken into many small pieces. **Why?** Set the wind to 3 and to 12.
2. Look down at your feet, and then to the edge of the water. Where is it dark, and where bright?
3. Move the sun with **Sun azimuth**.
4. **Choppiness** 2, from 3 m above the water: where is the foam?
5. The water still ends 300 m ahead, in a line a little below the horizon. Make it less
   visible, with two different sliders.

<details>
<summary>What you see</summary>

1. Every small slope is a mirror of its own, and it shows you the sun if it happens to lean
   the right way. The more slopes there are, and the steeper they are, the wider the path.
2. Below you is the water's own color, far away the sky's. That is Schlick's formula.
3. The path always leads towards the sun, wherever you fly.
4. On the crests. It comes and goes with them, because it is worked out anew in every frame.
   (Chapter 30 lets it stay for a while.)
5. **Patches each side** moves the line further out, and a shorter **Haze** hides it. At 300
   m only 28 % of the water's color is lost, with the haze as it is.

</details>

<details>
<summary>The picture</summary>

![Broad waves interrupt a bright reflection path running from the foreground toward the horizon under a pale blue sky.](images/reference-ocean.png)

The view from the start, without the panels. Yours shows another moment of the same sea.
Follow one wave beside the bright path from the left to the right, and then the pieces of
light up to the edge of the water.

</details>

---

## 11. The panel

Look through the panel "Ocean" once more. It has two groups, and they are not sorted by what
they are about but by what they *cost*. A slider of the first group lets the spectrum be
made anew. (That is one dispatch more in this frame, and the same dice, so the sea changes
its shape smoothly while you drag.) The second group only changes numbers that go to the
shaders in every frame anyway.

### What if somebody types?

With Ctrl and a click you can *type* a number into an ImGui slider, and then the ends of the
slider do not count. **Work it out** first, from the shaders and from `Update`. Then try
each. What happens to the sea with

1. an **Amplitude** of −0.001?
2. a **Patch size** of 0?
3. a **Choppiness** of 1e30?
4. a **Haze** of −1?
5. a **Time scale** of 3e38, and then 1 again?
6. **Patches each side** at 50?
7. a **Sun elevation** of 400?

<details>
<summary>What happens</summary>

1. The root of a negative number is no number, for every wave. The sea is gone. A good
   amplitude brings it back.
2. A division by zero, with the same end.
3. *J* becomes infinite minus infinite, and the points of the sheet fly away.
4. `exp(r / 1)` grows and grows. From 89 m on it is more than a `float` can hold, and the
   colors out there are no colors any more.
5. The clock adds up what it gets. After a good second it is infinite, and then all waves
   are gone. **They stay gone**, also when the slider is back at 1. Only a new start of the
   program helps.
6. Nothing bad. `PackParameters` makes 4 of it.
7. The sun stands 40° high. That is one turn less, and no harm.

(What a graphics card does with such numbers is not laid down, so on yours some of it may
look different.)

</details>

`ImGuiSliderFlags_AlwaysClamp` keeps what is typed between the ends of the slider. **Give it
to every slider where a wrong number does harm**, and leave the others free. The wind speed
belongs to them, too: the formula divides by *Lw*, and *Lw* is 0 for a wind of 0. So does
the number of patches, because `Record` will soon refuse a wrong one.

(The foam threshold gets it as well, although no number does any harm there. Far below −1
there is no foam at all, and far above 1 there is nothing else. The flag only keeps the
picture useful.)

<details>
<summary><code>drawOceanPanel</code>, whole</summary>

```cpp
// Section 11. The ocean's settings. True when a spectrum setting changed, so h0
// must be rebuilt. `shaderTime` is the time the shaders see, wrapped at the loop period.
static bool drawOceanPanel(OceanSettings& settings, float shaderTime)
{
    bool spectrumChanged = false;
    if (debug_panels::beginDemoPanel("Ocean", debug_panels::DemoPanelSlot::BelowCamera))
    {
        ImGui::SeparatorText("Spectrum (rebuilds h0)");
        // Clamped even when typed: the largest wave is V^2 / g, and a typed 0 divides by it in
        // OceanSpectrum.comp, an infinity that only IEEE rules keep out of h0.
        spectrumChanged |= debug_panels::sliderFloat("Wind speed (m/s)", &settings.windSpeed, 1.0f, 30.0f, "%.3f",
                                                     ImGuiSliderFlags_AlwaysClamp);
        spectrumChanged |= debug_panels::sliderFloat("Wind toward (deg)", &settings.windAzimuth, -180.0f, 180.0f);
        // AlwaysClamp: a value typed with Ctrl+click stays in range too. A negative amplitude or a
        // 0 m patch would put a NaN in h0, and the FFT would spread it over the whole sea (section 7).
        spectrumChanged |= debug_panels::sliderFloat("Amplitude", &settings.amplitude, 0.0001f, 0.01f, "%.4f",
                                                     ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
        spectrumChanged |= debug_panels::sliderFloat("Patch size (m)", &settings.patchSize, 50.0f, 2000.0f, "%.0f",
                                                     ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
        spectrumChanged |= debug_panels::sliderFloat("Suppression (m)", &settings.suppression, 0.0f, 5.0f);
        spectrumChanged |= ImGui::InputInt("Seed", &settings.seed);

        ImGui::SeparatorText("Every frame (no spectrum rebuild)");
        // Clamped even when typed: a huge choppiness overflows the Jacobian to inf - inf, a NaN
        // in the foam.
        debug_panels::sliderFloat("Choppiness", &settings.choppiness, 0.0f, 2.5f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        // Clamped even when typed: m_time adds the scaled step every frame and is never reset, so a typed
        // 3e38 reaches infinity, and its NaN phases fill the sea for the rest of the run.
        debug_panels::sliderFloat("Time scale", &settings.timeScale, 0.0f, 4.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        debug_panels::sliderFloat("Loop period (s)", &settings.loopPeriod, 0.0f, 120.0f, "%.1f");   // 0: never loops
        ImGui::Text("Clock %.1f s", shaderTime);
        debug_panels::sliderFloat("Foam threshold", &settings.foamThreshold, -1.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        debug_panels::colorEdit3("Water", &settings.waterColor.x);
        debug_panels::colorEdit3("Sky", &settings.skyColor.x);
        debug_panels::sliderFloat("Sun elevation", &settings.sunElevation, 0.0f, 90.0f);
        debug_panels::sliderFloat("Sun azimuth", &settings.sunAzimuth, -180.0f, 180.0f);
        debug_panels::sliderFloat("Sun glint", &settings.sunIntensity, 0.0f, 100.0f);
        // Clamped even when typed: a typed negative haze overflows exp(-range / haze) into an infinity,
        // which mix makes NaN pixels of, and a 0 divides by zero.
        debug_panels::sliderFloat("Haze (m)", &settings.hazeDistance, 50.0f, 5000.0f, "%.0f",
                                  ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
        ImGui::SliderInt("Patches each side", &settings.tileRadius, 0, 4, "%d", ImGuiSliderFlags_AlwaysClamp);
    }
    ImGui::End();
    return spectrumChanged;
}
```

</details>

### And without the panel?

Settings can also come from somewhere else, from a file one day. So `Record` looks at the
one number that decides how much is drawn, before it does anything else:

```cpp
    // Refuse a setting that would draw too much, before anything is packed or recorded.
    if (m_settings.tileRadius < 0 || m_settings.tileRadius > 4)
    {
        return InitializationResult::failure("Ocean tile radius must be in [0,4].");
    }
```

`PackParameters` brings the same number into its range without a word, and that is no
contradiction. `Update` calls it for the clock in the panel, and it must never go wrong. But
a frame that is recorded should be the one that was asked for, or none.

<a id="ocean-surface-checkpoint"></a>

### Checkpoint 19: whatever you type

Build, and type all seven numbers again. The sea stays a sea. Then play with it: wind,
amplitude, choppiness, sun and colors. "Ocean preview" still shows every step on the way,
down to the one test wave of page 1.

---

## 12. The frame, in order

Read `Record` once more, from top to bottom ([Appendix A](#appendix-a--setup-and-record-whole)). **Work it out:** how many
dispatches does a frame have, and how many barriers, up to the scene? Which of them stand
between a write and a read, and which are return trips from the frame before?

<details>
<summary>Check your answer</summary>

19 dispatches: the waves of this moment, 16 stages, the maps, and the preview. (And once in
a while the spectrum.)

25 barriers. Four return trips stand at the beginning: one for all that the compute passes
share, and one for each image that was sampled. Then one after the waves, 16 in the FFT, one
after the maps, and at the end three images are handed over to the shaders that sample them.

</details>

Nobody waits for the window. The frame's submit waits for `imageAvailable` only at the stage
`COLOR_ATTACHMENT_OUTPUT`, and no dispatch runs there. So the graphics card can add up the
waves while the last picture is still on the screen.

---

## When it does not work

| What you see | Where to look |
| --- | --- |
| All black, no water at all | One NaN: wave 0 in `phillips`, or in **k** / \|k\| (sections 7 and 8). If it happens for some seeds only, or on one graphics card and not on another: the `max` in `gaussianPair` |
| A fine checkerboard over everything | `centringSign` is missing where the FFT's output is read (section 6) |
| The test wave is in the wrong place, or the mirror does not make the imaginary part black | `FftStage.comp.glsl` (section 5). The slider for the stages (section 6) shows where it begins |
| The preview is one step behind, or never changes | The ping-pong: the result is in the other copy (section 6) |
| A flat sea | The time or the spectrum never gets there: `PackParameters`, `m_spectrumDirty` |
| The right waves, but too large or too small | `2π` is missing in `waveVector`, or the patch has two different sizes |
| Seams between the patches, or furrows | The sampler does not repeat (section 10) |
| The waves run against the wind | The sign of a turn: `−ω t` in section 8, or the twiddles in section 5 |
| Waves that look *nearly* right | The second half of `h(k, t)` (section 8) |
| Foam in the troughs | The sign of `dx` and `dz` (section 8) |
| Holes in the crests at a high choppiness | The pipeline culls back faces (section 10) |
| It flickers, or looks different in every run | A barrier between two stages. Validation finds it (section 5) |
| The first frame is right, and then it flickers | A return trip is missing (section 10) |
| The sea jumps every few seconds | A loop period without the rounding of ω (section 8) |
| `Setup` fails: "six storage images per shader stage" | This device cannot bind so many (section 4) |

---

## Exit check

Run `SandboxGame --demo Ocean` under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] The five lines of [checkpoint 8](29-FFT-Ocean.md#ocean-fft-checkpoint) are still true, with "Instead of the ocean" ticked.
- [ ] Turn the wind: the figure in "Spectrum |h0|" turns with it, and so do the waves on the water.
- [ ] **Patch size** 100 and **Patches each side** 4. Fly up to 400 m and look straight
      down. The same picture, foam and all, every 100 m, and nowhere a seam.
- [ ] **Loop period** 10: the clock goes back to 0, and the sea does not jump.
- [ ] Choose another demo and come back: the settings and the camera are as you left them.
- [ ] Without the barrier in `RecordFft` validation says `SYNC-HAZARD-READ-AFTER-WRITE` at a
      `vkCmdDispatch`, and with the wrong stage of checkpoint 17 at a `vkCmdDraw`. Put both
      back. Then it is silent, at 1x and at 4x MSAA.

---

## Where to go from here

### Going faster

16 dispatches with 16 barriers are the clearest FFT, because every step is an image that you
can look at. They are not the fastest one. Two ways are worth measuring:

- **One workgroup for each row, in shared memory.** It loads a whole row, runs all eight
  stages there with a `barrier()` between them (Chapter 20, section 6), and writes the row
  once. That is 2 dispatches in place of 16. **Work it out:** a row has 256 texels with 32
  bytes each. Does it fit into the 16 KB that every device has?
- **Subgroups.** The first stages exchange numbers only between close neighbors, and those
  can sit in one subgroup and need no memory at all.

<details>
<summary>The answer, and what subgroups ask for</summary>

8 KB, so yes. Even a row of 512 fits, just. And 128 invocations, the size that every device
allows, do two texels each.

For the subgroups you must know which invocation sits where. The number of an invocation in
its workgroup does not tell you its place in the subgroup ([the specification](https://docs.vulkan.org/refpages/latest/refpages/source/SubgroupLocalInvocationId.html)). Ask for
[full subgroups](https://docs.vulkan.org/spec/latest/chapters/shaders.html#shaders-full-subgroups), give each one the row index `gl_SubgroupID * gl_SubgroupSize +
gl_SubgroupInvocationID`, and a second one *N*/2 further on, and load the numbers from the
reversed places as before. With 32 invocations in a subgroup the first five stages (log2 of
32) then exchange their numbers with `subgroupShuffleXor(value, 1u << stage)`. That needs
the extension [`GL_KHR_shader_subgroup_shuffle`](https://github.com/KhronosGroup/GLSL/blob/main/extensions/khr/GL_KHR_shader_subgroup.txt#L853) and a device with
`VK_SUBGROUP_FEATURE_SHUFFLE_BIT`. Keep the other version for devices without it.

</details>

Measure before you do either ([Chapter 21, section 8](21-GPU-Particles.md#8-gpu-timing-with-timestamps)), and compare the whole frame, not
only the FFT.

### What the engine could learn from this

This demo is a chain of passes. Each has its own images and barriers, and all of them are
written by hand. A program could work out the barriers itself, if every pass said what it
reads and what it writes. That is a **render graph**. It is worth building when there are a
few chains like this one to try it on. Chapter 57 builds one part of it, the barriers. And a **timeline semaphore**, one number that only
grows, can say "after step 12" where work runs on several queues (Chapter 4, section 3).
Here everything runs on one queue, in order.

### What comes next

From high above the sea is a tiled floor, the same picture every 300 m. Chapter 30 lays
three patches of different sizes over each other, and the repeat is gone. It takes a
spectrum that was measured on real seas, lets the foam stay for a while, and puts the
engine's sky into the water. What this surface lacks in the distance, smaller maps and fewer
points, stands at [the end of that chapter](RougherSeaSky.md#where-to-go-from-here).

### Convergence after the second ocean

Chapter 30's sea needs the same FFT, for three patches at once. It writes the loop a second
time, and that is on purpose: with two of them you see what they have in common. In the
finished reference both use one class, `OceanFft` (`Source/PillowFort/VulkanGraphics/OceanFft.h`). It owns the pipeline and the sets,
and borrows the four images of every field that it transforms. The spectrum, the time and
the maps stay with each sea. The [fourth step of Renderer convergence](RendererConvergenceOneFftOwner.md#convergence-shared-fft), which you can
take after Chapter 30, makes that class.

## Sources

Where the ideas of all chapters come from: [Concept sources](ConceptSources.md#compute-vegetation-and-water).

- Jerry Tessendorf, ["Simulating Ocean Water", 2002 course-note PDF](https://jtessen.people.clemson.edu/reports/papers_files/coursenotes2002.pdf): equations 19–26
  (PDF p. 6) for the spectrum, the slopes and the waves at a time *t*; equations 29–30 (PDF
  p. 10) for the movement to the side and the Jacobian. He turns time the other way round
  and writes the sideways movement with −*i*. So take a formula from there only together
  with its signs.
- [FFTW's definitions of its transforms](https://www.fftw.org/fftw3_doc/What-FFTW-Really-Computes.html), and [those in several dimensions](https://www.fftw.org/fftw3_doc/Multi_002ddimensional-Transforms.html): what
  divides by *N* and what does not, and where a mirror wave lies.
- J. W. Cooley and J. W. Tukey, "An Algorithm for the Machine Calculation of Complex Fourier
  Series", *Mathematics of Computation* 19 (1965): the FFT.
- G. E. P. Box and M. E. Muller, "A Note on the Generation of Random Normal Deviates",
  *Annals of Mathematical Statistics* 29 (1958).
- Christophe Schlick, "An Inexpensive BRDF Model for Physically-based Rendering", *Computer
  Graphics Forum* 13 (1994): the formula for *F*.
- The [Met Office's Beaufort table](https://weather.metoffice.gov.uk/guides/coast-and-sea/beaufort-scale): for a wind of 12 m/s, force 6, it gives waves of
  about 3 m on an open sea, if it has blown for long enough. The sea of this chapter comes
  close to that.

## Appendix A — `Setup` and `Record`, whole

To compare with yours.

```cpp
InitializationResult OceanDemo::Setup(const DemoContext& context)
{
    m_context = context;   // first, so Teardown works however far this gets

    if (auto result = m_frameBindings.Initialize(m_context.vulkan);
        !result)
    {
        return result;
    }
    if (auto result = CreateImages(); !result)           { return result; }   // section 4
    if (auto result = CreateDescriptors(); !result)      { return result; }   // section 4
    if (auto result = CreateComputePipelines(); !result) { return result; }   // sections 5-9
    if (auto result = CreateSurface(); !result)          { return result; }   // section 10

    // ImGui draws the preview through a descriptor set of its own (Chapter 07
    // section 2), made for the layout the image will be in when ImGui draws it.
    m_previewTexture = ImGui_ImplVulkan_AddTexture(m_preview.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    m_spectrumDirty  = true;   // h0 holds garbage until the spectrum pass has run
    return InitializationResult::success();
}
```

```cpp
InitializationResult OceanDemo::Record(const RecordContext& frame)
{
    // Refuse a setting that would draw too much, before anything is packed or recorded.
    if (m_settings.tileRadius < 0 || m_settings.tileRadius > 4)
    {
        return InitializationResult::failure("Ocean tile radius must be in [0,4].");
    }

    const VkCommandBuffer commandBuffer = frame.commandBuffer;
    const OceanParameters parameters    = PackParameters();
    const uint32_t        groups        = groupCount(FFT_SIZE, OCEAN_GROUP_SIZE);

    // 1. Return trips. Last frame's dispatches finish before this frame's write
    //    over what they read and wrote; the three sampled images come back from
    //    their readers to GENERAL. UNDEFINED: every texel is about to be rewritten.
    computeToComputeBarrier(commandBuffer);
    transitionImage(commandBuffer, m_displacement.image,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    transitionImage(commandBuffer, m_normals.image,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    transitionImage(commandBuffer, m_preview.image,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // Every pass but the FFT binds the ocean's set and reads OceanParameters.
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_oceanLayout,
                            0, 1, &m_oceanSet, 0, nullptr);
    vkCmdPushConstants(commandBuffer, m_oceanLayout, VK_SHADER_STAGE_COMPUTE_BIT,
                       0, sizeof(parameters), &parameters);

    // 2. Section 7: the starting waves, only after a spectrum setting changed.
    if (m_spectrumDirty)
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_spectrumPipeline);
        vkCmdDispatch(commandBuffer, groups, groups, 1);
        computeToComputeBarrier(commandBuffer);
        m_spectrumDirty = false;
    }

    // 3. The FFT's input: this moment's ocean (section 8), or Part 1's test wave.
    if (m_settings.testWave)
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_testWavePipeline);
    }
    else
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_animatePipeline);
    }
    vkCmdDispatch(commandBuffer, groups, groups, 1);
    computeToComputeBarrier(commandBuffer);

    // 4. Section 5: the inverse FFT, in place as far as anyone outside can tell.
    RecordFft(commandBuffer);

    // The FFT's layout is not the ocean's, so its binds displaced the ocean's set
    // and push constants: bind them again.
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_oceanLayout,
                            0, 1, &m_oceanSet, 0, nullptr);
    vkCmdPushConstants(commandBuffer, m_oceanLayout, VK_SHADER_STAGE_COMPUTE_BIT,
                       0, sizeof(parameters), &parameters);

    // 5. Section 9: unpack into the two maps the surface samples.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_assemblePipeline);
    vkCmdDispatch(commandBuffer, groups, groups, 1);
    computeToComputeBarrier(commandBuffer);

    // 6. Section 6: the panel's picture of whichever image it asks for.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_previewPipeline);
    vkCmdDispatch(commandBuffer, groups, groups, 1);

    // 7. Hand the three sampled images to the stages that sample them: the
    //    displacement to the surface's vertex shader, the normals to its
    //    fragment shader, the preview to ImGui's fragment shader.
    transitionImage(commandBuffer, m_displacement.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    transitionImage(commandBuffer, m_normals.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    transitionImage(commandBuffer, m_preview.image,
                    VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);

    // 8. Section 10: the sea, then the scene target goes back to the engine.
    if (auto result = RecordSurface(commandBuffer, frame, parameters); !result) { return result; }
    handBackSceneTarget(commandBuffer, frame.targets);
    return InitializationResult::success();
}
```

<details>
<summary><code>OceanDemo.h</code>, whole</summary>

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 29: a Tessendorf ocean - an FFT on the GPU, and the sea it moves
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/Ocean/OceanDemo.h
#pragma once

#include "PillowFort/Demos/Demo.h"
#include "PillowFort/Scene/Camera.h"
#include "PillowFort/Scene/CameraControls.h"
#include "PillowFort/Scene/Transform.h"
#include "PillowFort/VulkanGraphics/FrameBindings.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"
#include "Ocean/OceanTypes.h"

#include <glm/glm.hpp>

#include <array>
#include <bit>
#include <cstdint>

namespace pf::demos::ocean {

// What the two panels edit (sections 6 and 11). CPU state: it survives Teardown and Setup.
// Colors are sRGB, as the swatches show them; PackParameters converts them.
struct OceanSettings
{
    // Part 1: the test wave and the preview (section 6).
    bool  testWave    = false;              // transform the test wave instead of the ocean
    int   testWaveX   = 3;                  // waves across one patch, in x
    int   testWaveZ   = 0;                  // ...and in z
    bool  testMirror  = false;              // add the mirror wave at -k
    bool  skipSignFix = false;              // see what the (-1)^(x+y) fixes
    int   view        = OCEAN_VIEW_HEIGHT;  // what the preview shows
    float previewGain = 1.0f;               // the preview's brightness

    // The spectrum: changing any of these rebuilds h0 (section 7).
    float windSpeed   = 12.0f;              // m/s
    float windAzimuth = 0.0f;               // degrees the wind blows toward, turning from -Z toward +X
    float amplitude   = 0.002f;             // Phillips A
    float patchSize   = 300.0f;             // L, metres
    float suppression = 0.5f;               // l, metres
    int   seed        = 1;                  // which random ocean

    // Per frame, free (sections 8-10).
    float choppiness    = 1.0f;             // lambda
    float timeScale     = 1.0f;
    float loopPeriod    = 0.0f;             // seconds; 0 never repeats
    float foamThreshold = 0.7f;             // a Jacobian below this is foam
    glm::vec3 waterColor { 0.03f, 0.16f, 0.20f };   // sRGB
    glm::vec3 skyColor   { 0.70f, 0.80f, 0.90f };   // sRGB, at the horizon
    float sunElevation  = 15.0f;            // degrees above the horizon
    float sunAzimuth    = 0.0f;             // degrees, turning from -Z toward +X
    float sunIntensity  = 20.0f;            // how bright its reflection is
    float hazeDistance  = 900.0f;           // metres
    int   tileRadius    = 1;                // patches drawn on each side of the camera's
};

class OceanDemo final : public Demo
{
public:
    OceanDemo();   // CPU only: where the camera starts

    const char*          Name() const override { return "Ocean"; }
    InitializationResult Setup(const DemoContext& context) override;                    // sections 3-10
    InitializationResult Resize(const vulkan_graphics::SceneTargets& targets) override; // section 3
    void                 Update(const FrameInput& input) override;                      // sections 3, 6, 10, 11
    InitializationResult Record(const RecordContext& frame) override;                   // sections 3-10
    void                 Teardown() override;                                           // section 6
    bool                 WantsCursorCaptured() const override { return m_controls.WantsCursorCaptured(); }
    void                 Deactivate() override { m_controls.ReleaseAll(); }

private:
    InitializationResult CreateImages();             // section 4
    InitializationResult CreateDescriptors();        // section 4
    InitializationResult CreateComputePipelines();   // section 5, grown in 6-9
    InitializationResult CreateSurface();            // section 10
    OceanParameters      PackParameters() const;     // section 6, whole in 7
    void RecordFft(VkCommandBuffer commandBuffer);   // section 5
    InitializationResult RecordSurface(VkCommandBuffer commandBuffer, const RecordContext& frame,
                       const OceanParameters& parameters);   // section 10

    // N, the FFT's size: 256 x 256 waves and heights. 512 is the usual choice on a GPU.
    static constexpr uint32_t FFT_SIZE   = 256;
    static constexpr uint32_t FFT_STAGES = std::countr_zero(FFT_SIZE);   // log2(N)
    static_assert(std::has_single_bit(FFT_SIZE), "The FFT needs a power of two.");

    DemoContext                    m_context;
    vulkan_graphics::FrameBindings m_frameBindings;   // section 10: set 0, the camera

    // Section 4. The FFT works on A and B together, ping-ponging between [0] and [1].
    vulkan_graphics::AllocatedImage                m_h0;             // rg32f: the starting waves
    std::array<vulkan_graphics::AllocatedImage, 2> m_spectrumA;      // rgba32f: two complex numbers per texel
    std::array<vulkan_graphics::AllocatedImage, 2> m_spectrumB;      // rgba32f: two more
    vulkan_graphics::AllocatedImage                m_displacement;   // rgba16f: what moves the grid
    vulkan_graphics::AllocatedImage                m_normals;        // rgba16f: normal xyz, Jacobian w
    vulkan_graphics::AllocatedImage                m_preview;        // rgba8: the panel's picture
    VkDescriptorSet                                m_previewTexture = VK_NULL_HANDLE;   // ImGui's name for m_preview

    // Section 4. The FFT's two sets are its ping-pong; one set serves every other pass.
    // A pool for each layout's sets.
    VkDescriptorSetLayout          m_fftSetLayout   = VK_NULL_HANDLE;
    VkDescriptorSetLayout          m_oceanSetLayout = VK_NULL_HANDLE;
    VkDescriptorPool               m_fftPool        = VK_NULL_HANDLE;
    VkDescriptorPool               m_oceanPool      = VK_NULL_HANDLE;
    std::array<VkDescriptorSet, 2> m_fftSets{};
    VkDescriptorSet                m_oceanSet = VK_NULL_HANDLE;

    // Sections 5-9: the compute passes.
    VkPipelineLayout m_fftLayout        = VK_NULL_HANDLE;
    VkPipelineLayout m_oceanLayout      = VK_NULL_HANDLE;
    VkPipeline       m_fftPipeline      = VK_NULL_HANDLE;   // section 5
    VkPipeline       m_testWavePipeline = VK_NULL_HANDLE;   // section 6
    VkPipeline       m_previewPipeline  = VK_NULL_HANDLE;   // section 6
    VkPipeline       m_spectrumPipeline = VK_NULL_HANDLE;   // section 7
    VkPipeline       m_animatePipeline  = VK_NULL_HANDLE;   // section 8
    VkPipeline       m_assemblePipeline = VK_NULL_HANDLE;   // section 9

    // Section 10: the surface.
    VkSampler             m_sampler          = VK_NULL_HANDLE;
    VkDescriptorSetLayout m_surfaceSetLayout = VK_NULL_HANDLE;
    VkDescriptorPool      m_surfacePool      = VK_NULL_HANDLE;
    VkDescriptorSet       m_surfaceSet       = VK_NULL_HANDLE;
    VkPipelineLayout      m_surfaceLayout    = VK_NULL_HANDLE;
    VkPipeline            m_surfacePipeline  = VK_NULL_HANDLE;

    // CPU state: survives Teardown, so switching back finds everything as it was.
    OceanSettings         m_settings;
    scene::Camera         m_camera;
    scene::Transform      m_cameraTransform;
    scene::CameraControls m_controls;
    float                 m_time          = 0.0f;   // ocean seconds: scaled by timeScale
    float                 m_deltaTime     = 0.0f;   // ocean seconds this frame
    bool                  m_spectrumDirty = true;   // h0 must be rebuilt before it is next read
};

} // namespace pf::demos::ocean
```

</details>

If you came by the ocean [route](../VulkanTutorial.md#routes), take the renderer route now, and come
back for 30 to 32. Chapter 30 needs the sky and the clouds, and Chapter 31 needs materials, light
and shadows.

Next: [30 — A Rougher Sea](30-A-Rougher-Sea.md)
