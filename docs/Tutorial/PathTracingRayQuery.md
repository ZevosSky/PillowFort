# 33 — Path Tracing, page 2: route B, then speed and debugging

**Chapter 33's pages:** [1. Part 1 — Route A: compute, by formula](33-Path-Tracing.md) · **2. Parts 2 and 3 —
Route B, then speed and debugging**.

Page 1 asks every ball for every ray. With five things in a scene that is no trouble. This page
makes the same scene out of triangles, and lets the graphics card find what a ray hits (Part 2).
Part 3 tells you how a path tracer gets faster, and how to look into it.

**Not every graphics card can do Part 2.** It takes the extension `VK_KHR_ray_query`. To know
before you type anything, ask in PowerShell:

```powershell
vulkaninfo | Select-String VK_KHR_ray_query
```

You get one line for each graphics card that has it. (An RTX 4060 and a Radeon 890M do.) If
there is none, all of Part 2 still compiles, and the program runs as before, but you never
get to see route B: the panel does not offer it. Then go on with [Part 3](#path-tracing-route-c), which is about
both routes.

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 10, in section 6 | A question to the device | One line in the log |
| 11, in section 6 | The scene as triangles | Two numbers in the log |
| 12, in section 6 | Trees over the triangles | How large they are |
| 13, in section 6 | A ray query in the shader | False colors again, and a fault |
| [14, end of section 6](#path-tracing-route-b-checkpoint) | What takes the fault away | The picture of page 1 |

**Prerequisites:** page 1, to its end. And these, which it did not need:

- [Chapter 2, section 6](02-Instance-And-Device.md#6-creating-the-logical-device): `CreateDevice`,
  and the chain of structs that switches features on.
- Chapter 8, sections [2](08-Resources-And-Descriptors.md#2-a-buffer-end-to-end)
  (`uploadToBuffer`) and [8](08-Resources-And-Descriptors.md#8-one-layout-two-languages) (one struct
  in two languages).
- Chapter 11, sections [2](11-Meshes.md#2-one-vertex-format) (the 48 bytes of a `Vertex`),
  [4](11-Meshes.md#4-meshes-from-a-formula) (`makeUvSphere`, `makePlane`) and
  [13](11-Meshes.md#13-how-normals-move-the-normal-matrix) (the normal matrix).
- [Chapter 19, section 4](19-Instancing-And-Indirect.md#4-one-vertex-buffer-for-every-mesh): several
  meshes in one vertex buffer and one index buffer, and `memoryBarrier`.

| New files | What is in them |
| --- | --- |
| `Source/PillowFort/Demos/PathTracer/MeshScene.h`, `.cpp` | the scene as triangles, and the trees over them |
| `Shaders/PathTrace/Meshes.comp.glsl` | the same scene for the tracer |

`VulkanInstance`, `VulkanResources.h` and `VulkanRenderer.cpp` get a few lines each, and so do the
files of page 1.

---

<a id="path-tracing-route-b"></a>

# Part 2 — Route B: ray query over triangle meshes (section 6, optional)

## 6. Route B: ray query over triangle meshes

### Too many triangles

Chapter 11's ball with 64 segments and 32 rings has 3,968 triangles. Four of them and a floor of two
make 15,874.

**Work it out:** a window of 1280 × 720 has 921,600 pixels, and in this scene a path has
1.75 rays on the average. How many tests is that in each frame, if every ray asks every
triangle?

<details>
<summary>Check your answer</summary>

921,600 · 1.75 · 15,874 is about 26 billion, for a scene of four balls. A real scene has millions of
triangles.

</details>

So the triangles are put into boxes, these boxes into larger ones, and so on, until one box holds
them all. That is a tree. A ray that misses a box has missed all that is in it.

**Work it out:** suppose that every box is split into two halves. How many steps is it from the
largest box down to one of 3,968 triangles?

<details>
<summary>Check your answer</summary>

Twelve, because 2¹² is 4,096. So a ray looks at a few dozen boxes and a few triangles.

</details>

Vulkan calls such a tree an **acceleration structure**. You never build one yourself. You describe
your triangles and bring the memory, and the driver has the graphics card build it, in a form that
nobody tells you.

**Work it out:** four of the five things in this scene are the same ball. What would you store only
once? And if a ball moves, what should have to be built again?

<details>
<summary>Check your answer</summary>

The triangles of the ball, and the tree over them, are there once. Over the five things there is a
second, small tree. Each of its entries has a place, and points to one of the lower trees. If a ball
moves, only the small tree is built again.

![The top-level structure holds five instances: the floor points at the floor BLAS, at (0, 0, 0), and the red, white, green and light spheres all point at one sphere BLAS, at their own positions. The floor BLAS holds 2 triangles; the sphere BLAS holds 3,968, in boxes within boxes.](images/two-level-acceleration-structure.svg)

</details>

The tree over the triangles of one mesh is called **bottom level**, or BLAS. The tree over the
things is called **top level**, or TLAS. An entry of the upper tree is an **instance**: a mesh, and
where it stands.

> **Jump:** until now you handed the graphics card a buffer, as a handle or through a descriptor.
> The build of a tree wants an **address**: a 64-bit number that says where the data begins in the
> memory of the graphics card, like a pointer in C++. You can add to it. And like a pointer it can
> lead to the wrong place without anybody noticing.

### Asking the device

A ray query needs three extensions and two features. The program has to run without them, too. So it
asks, remembers the answer, and switches on only what is there.

`supportsRayQuery` goes into `VulkanInstance.cpp`, below `hasRequiredFeatures`:

```cpp
// File scope, above the namespace block. Chapter 33, route B: the three extensions
// and two features a ray query needs. Optional: a GPU without them runs everything else.
static bool supportsRayQuery(VkPhysicalDevice device)
{
    if (!hasDeviceExtension(device, VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME) ||
        !hasDeviceExtension(device, VK_KHR_RAY_QUERY_EXTENSION_NAME) ||
        !hasDeviceExtension(device, VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME))
    {
        return false;
    }

    VkPhysicalDeviceRayQueryFeaturesKHR rayQuery{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR,
    };
    VkPhysicalDeviceAccelerationStructureFeaturesKHR accelerationStructure{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR,
        .pNext = &rayQuery,
    };
    VkPhysicalDeviceFeatures2 features{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext = &accelerationStructure,
    };
    vkGetPhysicalDeviceFeatures2(device, &features);
    return accelerationStructure.accelerationStructure == VK_TRUE && rayQuery.rayQuery == VK_TRUE;
}
```

(The third extension is never used here. The first one demands it.)

In `CreateDevice` this takes the place of everything from the list of extensions down to the line
with `.pNext` in `enabledFeatures`. What stands below that line stays:

```cpp
    // Chapter 33, route B: the ray query extensions and features, only on a GPU that
    // has them. One without them runs everything else.
    m_rayQueryEnabled = supportsRayQuery(m_physicalDevice);
    std::vector<const char*> deviceExtensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    if (m_rayQueryEnabled)
    {
        deviceExtensions.push_back(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME);
        deviceExtensions.push_back(VK_KHR_RAY_QUERY_EXTENSION_NAME);
        deviceExtensions.push_back(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME);   // acceleration_structure needs it
    }
    VkPhysicalDeviceRayQueryFeaturesKHR enableRayQuery{
        .sType    = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR,
        .rayQuery = VK_TRUE,
    };
    VkPhysicalDeviceAccelerationStructureFeaturesKHR enableAccelerationStructure{
        .sType                 = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR,
        .pNext                 = &enableRayQuery,
        .accelerationStructure = VK_TRUE,
    };

    VkPhysicalDeviceVulkan13Features enable13{
        .sType                          = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .pNext                          = m_rayQueryEnabled ? &enableAccelerationStructure : nullptr,   // Chapter 33
        .shaderDemoteToHelperInvocation = VK_TRUE,   // GLSL discard (Chapter 15 section 11)
        .synchronization2               = VK_TRUE,
        .dynamicRendering               = VK_TRUE,
    };

    // Chapter 33: buffer device addresses (section 6). Acceleration structures read
    // every input through them, and every Vulkan 1.3 GPU has them.
    VkPhysicalDeviceVulkan12Features enable12{
        .sType               = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
        .pNext               = &enable13,
        .bufferDeviceAddress = VK_TRUE,
    };

    VkPhysicalDeviceFeatures2 enabledFeatures{
        .sType    = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext    = &enable12,
```

The list of extensions can grow now. The two features are in the chain only if the graphics card has
them. `bufferDeviceAddress` is there for everyone, because every device with Vulkan 1.3 has it.

In `deviceInfo` these take the place of the two lines about extensions:

```cpp
        .enabledExtensionCount   = static_cast<uint32_t>(deviceExtensions.size()),
        .ppEnabledExtensionNames = deviceExtensions.data(),
```

and below `vkGetDeviceQueue` the log says how it went:

```cpp
    Log::info(m_rayQueryEnabled ? "Ray queries: enabled." : "Ray queries: not on this GPU.");   // Chapter 33
```

The answer has to get to the demos. `VulkanInstance.h` keeps it:

```cpp
    bool             RayQueryEnabled() const { return m_rayQueryEnabled; }   // Chapter 33, route B
```

```cpp
    // Chapter 33: the ray query extensions are on - the GPU had them all.
    bool                     m_rayQueryEnabled = false;
```

`VulkanContext` in `VulkanResources.h` gets a last field for it, and `VulkanRenderer::initialize`
fills it, below `m_context.graphicsQueue`:

```cpp
    bool             rayQuery       = false;            // Chapter 33: ray queries are enabled
```

```cpp
    m_context.rayQuery       = m_vulkan.RayQueryEnabled();   // Chapter 33
```

A buffer has an address only if three places agree: the feature that you have switched on, a flag in
the usage of the buffer, and a flag for its memory. VMA takes care of the last one, if you tell it
once. This is the first field of `allocatorInfo`, in the same function:

```cpp
        .flags            = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,   // Chapter 33
```

### Checkpoint 10: yes or no

Build. The log says `Ray queries: enabled.` or `Ray queries: not on this GPU.` Go through a few
demos. All of them run as before, and validation is silent.

If the answer is no and you have a second graphics card, try that one with `--gpu`.

### The scene as triangles

A ray query will tell the shader something like "triangle 37 of instance 2, at this distance". But
`intersectScene` has to return a normal and a material.

**Work it out:** all meshes share one vertex buffer and one index buffer, as in Chapter 19, section
4. Which numbers does the shader need for each *instance*?

<details>
<summary>Check your answer</summary>

What it is made of: its albedo and its emission. And where its mesh is: at which index the mesh
begins, and at which vertex. The indices of each mesh count from 0, so the second number is added to
each of them, as a draw does it with `vertexOffset`.

</details>

This is a small struct for both languages. It goes into `PathTraceTypes.h`, below
`PathTraceParameters`, and its asserts to the others:

```c
/* Route B (section 6): one instance in the top-level acceleration structure. std430,
   set 1 binding 3, indexed by the instance's position in the TLAS. */
struct MeshInstance
{
    vec4 albedo;         /*  0  rgb linear; a unused */
    vec4 emission;       /* 16  rgb linear; a unused */
    uint firstIndex;     /* 32  where this mesh's indices start in the shared index buffer */
    uint vertexOffset;   /* 36  added to each of its indices, as vkCmdDrawIndexed adds vertexOffset */
    uint padding0;       /* 40  keeps the size a multiple of 16 */
    uint padding1;       /* 44 */
};
```

```c
    static_assert(sizeof(MeshInstance) == 48, "MeshInstance layout drifted.");
    static_assert(offsetof(MeshInstance, firstIndex) == 32, "MeshInstance alignment drifted.");
```

Route B's scene is a class of its own, beside the demo. `MeshScene.h`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Route B's scene: triangle meshes in acceleration structures, for ray queries (Chapter 33)
/// @copyright (C) Gary 2026
///========================================================

// Source/PillowFort/Demos/PathTracer/MeshScene.h
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"

#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>

namespace pf::demos::path_tracer {

// Section 3's floor and spheres as triangle meshes: the two meshes in one vertex and one
// index buffer, a bottom-level acceleration structure for each, and a top-level one
// holding the five instances. Plus set 1, which hands all of it to Meshes.comp.glsl.
class MeshScene
{
public:
    MeshScene() = default;
    MeshScene(const MeshScene&) = delete;
    MeshScene& operator=(const MeshScene&) = delete;

    // Only on a device with ray queries (VulkanContext::rayQuery). Destroy releases
    // whatever a failed Create got as far as making.
    InitializationResult Create(const vulkan_graphics::VulkanContext& context);
    void                 Destroy();

    VkDescriptorSetLayout SetLayout() const { return m_setLayout; }   // null until Create
    void Bind(VkCommandBuffer commandBuffer, VkPipelineLayout layout) const;   // as set 1

private:
    // An acceleration structure lives in a buffer, like an image lives in memory.
    struct AccelerationStructure
    {
        VkAccelerationStructureKHR       handle = VK_NULL_HANDLE;
        vulkan_graphics::AllocatedBuffer buffer;
        VkDeviceAddress                  address = 0;   // what a TLAS instance points at
    };

    // One mesh's place in the shared buffers: Chapter 19 section 4's idea.
    struct MeshRange
    {
        uint32_t firstIndex   = 0;
        uint32_t indexCount   = 0;
        uint32_t vertexOffset = 0;
        uint32_t vertexCount  = 0;
    };

    InitializationResult LoadFunctions();
    InitializationResult CreateGeometry();
    InitializationResult BuildBottomLevel(const MeshRange& mesh, AccelerationStructure& result);
    InitializationResult BuildTopLevel();
    InitializationResult Build(VkAccelerationStructureBuildGeometryInfoKHR& buildInfo,
                               uint32_t primitiveCount, AccelerationStructure& result);
    InitializationResult CreateDescriptors();

    vulkan_graphics::VulkanContext m_vulkan;

    // The five acceleration-structure entry points: extension functions, which the
    // Vulkan loader does not export, so they come from vkGetDeviceProcAddr.
    PFN_vkCreateAccelerationStructureKHR           m_createAccelerationStructure  = nullptr;
    PFN_vkDestroyAccelerationStructureKHR          m_destroyAccelerationStructure = nullptr;
    PFN_vkGetAccelerationStructureBuildSizesKHR    m_getBuildSizes                = nullptr;
    PFN_vkCmdBuildAccelerationStructuresKHR        m_cmdBuildAccelerationStructures = nullptr;
    PFN_vkGetAccelerationStructureDeviceAddressKHR m_getAccelerationStructureAddress = nullptr;
    VkDeviceSize                                   m_scratchAlignment = 0;

    // The geometry, and what each instance is made of.
    vulkan_graphics::AllocatedBuffer m_vertexBuffer;     // every mesh's scene::Vertex
    vulkan_graphics::AllocatedBuffer m_indexBuffer;      // every mesh's indices, each counting from 0
    vulkan_graphics::AllocatedBuffer m_instanceBuffer;   // a MeshInstance per TLAS instance
    std::array<MeshRange, 2>         m_meshes{};         // [sphere, floor]

    std::array<AccelerationStructure, 2> m_bottomLevels{};   // one per mesh
    AccelerationStructure                m_topLevel;

    // Set 1.
    VkDescriptorSetLayout m_setLayout      = VK_NULL_HANDLE;
    VkDescriptorPool      m_descriptorPool = VK_NULL_HANDLE;
    VkDescriptorSet       m_set            = VK_NULL_HANDLE;
};

} // namespace pf::demos::path_tracer
```

You write its functions one after the other. One that is declared and not written does no harm, as
long as nobody calls it.

`MeshScene.cpp` begins with page 1's scene, as a table:

```cpp
#include "PillowFort/Demos/PathTracer/MeshScene.h"

#include "PillowFort/ErrorReporting/Log.h"   // for two checkpoints
#include "PillowFort/Scene/MeshGenerators.h"
#include "PillowFort/VulkanGraphics/VulkanBarriers.h"
#include "PathTrace/PathTraceTypes.h"

#include <glm/glm.hpp>

#include <cstring>
#include <format>   // for two checkpoints
#include <vector>

// File scope, above the namespace block. Section 3's scene as instances of two meshes:
// which mesh, where, and what it is made of. The numbers are Spheres.comp.glsl's.
struct SceneObject
{
    uint32_t  mesh;       // 0 = the sphere, 1 = the floor
    glm::vec3 position;
    glm::vec3 albedo;
    glm::vec3 emission;
};

static const SceneObject sceneObjects[] = {
    { 1, {  0.0f, 0.0f, 0.0f }, { 0.75f, 0.75f, 0.75f }, {  0.0f,  0.0f,  0.0f } },   // the floor
    { 0, { -2.1f, 1.0f, 0.0f }, { 0.75f, 0.15f, 0.15f }, {  0.0f,  0.0f,  0.0f } },   // red
    { 0, {  0.0f, 1.0f, 0.0f }, { 0.75f, 0.75f, 0.75f }, {  0.0f,  0.0f,  0.0f } },   // white
    { 0, {  2.1f, 1.0f, 0.0f }, { 0.15f, 0.75f, 0.15f }, {  0.0f,  0.0f,  0.0f } },   // green
    { 0, {  0.0f, 5.0f, 2.0f }, {  0.0f,  0.0f,  0.0f }, { 12.0f, 12.0f, 12.0f } },   // the light
};

namespace pf::demos::path_tracer {

using namespace vulkan_graphics;

// Everything else of this file goes here.

} // namespace pf::demos::path_tracer
```

`CreateGeometry` makes the two meshes, puts them one behind the other, makes a `MeshInstance` for
each row of the table, and uploads all three.

**Work it out** before you read on: the three copies have written the buffers. Then the build of the
trees reads the vertices and the indices, and later the shader reads all three. (A build reads its
input with the access `SHADER_READ`, as if it were a shader.) What stands in the two halves of the
barrier?

<details>
<summary>Check your answer</summary>

First half: `COPY`, `TRANSFER_WRITE`. Second half: the stages `ACCELERATION_STRUCTURE_BUILD` and
`COMPUTE_SHADER`, and the access `SHADER_READ`.

</details>

```cpp
InitializationResult MeshScene::CreateGeometry()
{
    // Chapter 11's meshes from a formula: a sphere of radius 1, fine enough that its
    // outline looks round, and a floor 1 km square. Both go into one vertex buffer and
    // one index buffer. Each mesh's indices still count from 0; its vertexOffset says
    // where its vertices start.
    const scene::MeshData meshData[] = {
        scene::makeUvSphere(1.0f, 64, 32),
        scene::makePlane(1000.0f, 1000.0f, 1),
    };
    std::vector<scene::Vertex> vertices;
    std::vector<uint32_t>      indices;
    for (size_t i = 0; i < m_meshes.size(); ++i)
    {
        m_meshes[i] = {
            .firstIndex   = static_cast<uint32_t>(indices.size()),
            .indexCount   = static_cast<uint32_t>(meshData[i].indices.size()),
            .vertexOffset = static_cast<uint32_t>(vertices.size()),
            .vertexCount  = static_cast<uint32_t>(meshData[i].vertices.size()),
        };
        vertices.insert(vertices.end(), meshData[i].vertices.begin(), meshData[i].vertices.end());
        indices.insert(indices.end(), meshData[i].indices.begin(), meshData[i].indices.end());
    }

    // What the shader needs to know about each instance: its material, and where its
    // mesh is in the shared buffers.
    std::vector<MeshInstance> instances;
    for (const SceneObject& object : sceneObjects)
    {
        const MeshRange& mesh = m_meshes[object.mesh];
        instances.push_back({
            .albedo       = glm::vec4(object.albedo, 0.0f),
            .emission     = glm::vec4(object.emission, 0.0f),
            .firstIndex   = mesh.firstIndex,
            .vertexOffset = mesh.vertexOffset,
        });
    }

    // The builds read the vertices and indices by device address; the shader reads all
    // three as storage buffers; a copy fills them.
    const VkBufferUsageFlags geometryUsage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR
                                           | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT
                                           | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT
                                           | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    const VkDeviceSize vertexBytes   = vertices.size() * sizeof(scene::Vertex);
    const VkDeviceSize indexBytes    = indices.size() * sizeof(uint32_t);
    const VkDeviceSize instanceBytes = instances.size() * sizeof(MeshInstance);
    m_vertexBuffer   = createBuffer(m_vulkan, vertexBytes, geometryUsage, false);
    m_indexBuffer    = createBuffer(m_vulkan, indexBytes, geometryUsage, false);
    m_instanceBuffer = createBuffer(m_vulkan, instanceBytes,
                                    VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
    if (m_vertexBuffer.buffer == VK_NULL_HANDLE || m_indexBuffer.buffer == VK_NULL_HANDLE ||
        m_instanceBuffer.buffer == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating the path tracer's mesh buffers failed.");
    }

    if (auto result = uploadToBuffer(m_vulkan, m_vertexBuffer, vertices.data(), vertexBytes); !result) { return result; }
    if (auto result = uploadToBuffer(m_vulkan, m_indexBuffer, indices.data(), indexBytes); !result) { return result; }
    if (auto result = uploadToBuffer(m_vulkan, m_instanceBuffer, instances.data(), instanceBytes); !result) { return result; }

    // uploadToBuffer leaves the barrier to its caller. One barrier after all three copies
    // covers them, because its first scope reaches back over everything submitted before
    // it on this queue. The builds read with SHADER_READ; so does the tracer.
    return immediateSubmit(m_vulkan, [](VkCommandBuffer commandBuffer) {
        memoryBarrier(commandBuffer,
                      VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                      VK_ACCESS_2_SHADER_READ_BIT);
    });
}
```

The usage of the two large buffers says all that will happen to them: a build reads them, by their
address; the shader reads them; a copy writes them.

`Destroy` gives everything back, also what a failed `Create` has left half done. It can be
called for a scene that was never made:

```cpp
void MeshScene::Destroy()
{
    if (m_vulkan.device == VK_NULL_HANDLE) { return; }   // never created: nothing to release

    // The caller waited for the device. Reverse order of Create.
    vkDestroyDescriptorPool(m_vulkan.device, m_descriptorPool, nullptr);   // frees the set
    vkDestroyDescriptorSetLayout(m_vulkan.device, m_setLayout, nullptr);
    if (m_destroyAccelerationStructure != nullptr)
    {
        m_destroyAccelerationStructure(m_vulkan.device, m_topLevel.handle, nullptr);   // null: no-op
        for (AccelerationStructure& bottom : m_bottomLevels)
        {
            m_destroyAccelerationStructure(m_vulkan.device, bottom.handle, nullptr);
        }
    }
    destroyBuffer(m_vulkan, m_topLevel.buffer);   // after the structure that lives in it
    for (AccelerationStructure& bottom : m_bottomLevels)
    {
        destroyBuffer(m_vulkan, bottom.buffer);
    }
    destroyBuffer(m_vulkan, m_instanceBuffer);
    destroyBuffer(m_vulkan, m_indexBuffer);
    destroyBuffer(m_vulkan, m_vertexBuffer);

    // Back to "never created", without assigning an owning object.
    m_createAccelerationStructure     = nullptr;
    m_destroyAccelerationStructure    = nullptr;
    m_getBuildSizes                   = nullptr;
    m_cmdBuildAccelerationStructures  = nullptr;
    m_getAccelerationStructureAddress = nullptr;
    m_scratchAlignment                = 0;
    m_vertexBuffer                    = {};
    m_indexBuffer                     = {};
    m_instanceBuffer                  = {};
    m_meshes                          = {};
    m_bottomLevels                    = {};
    m_topLevel                        = {};
    m_setLayout                       = VK_NULL_HANDLE;
    m_descriptorPool                  = VK_NULL_HANDLE;
    m_set                             = VK_NULL_HANDLE;
    m_vulkan                          = {};
}
```

For now, `Create` only makes the geometry:

```cpp
// For now.
InitializationResult MeshScene::Create(const VulkanContext& context)
{
    m_vulkan = context;
    return CreateGeometry();
}
```

and for this checkpoint only, `CreateGeometry` says what it has, above the line that creates the
first buffer:

```cpp
    // For this checkpoint only.
    Log::info(std::format("Route B: {} vertices, {} triangles.", vertices.size(), indices.size() / 3).c_str());
```

In `PathTracerDemo.h` the demo gets an include, and a member below the pipelines:

```cpp
#include "PillowFort/Demos/PathTracer/MeshScene.h"
```

```cpp
    // Section 6: route B's meshes and acceleration structures.
    MeshScene m_meshScene;
```

`Setup` makes the scene between the descriptors and the pipelines:

```cpp
    // Section 6: route B, when the GPU has ray queries. Before the pipelines, whose
    // layout needs its set layout.
    if (m_vulkan.rayQuery)
    {
        if (auto result = m_meshScene.Create(m_vulkan); !result) { return result; }
    }
```

and `Teardown` gives it back, below the pipeline layout:

```cpp
    m_meshScene.Destroy();                                                 // section 6
```

### Checkpoint 11: two numbers

**Predict:** the log will say how many vertices and how many triangles there are. The grid of the
ball has a vertex at each of its 65 × 33 corners. At each pole there are triangles without any area,
and those are left out. The floor is one square.

<details>
<summary>Check your prediction</summary>

`Route B: 2149 vertices, 3970 triangles.` That is 65 · 33 + 4 vertices. The ball has 64 · 32 · 2
triangles, less 64 at each pole: 3,968. The floor has 2.

</details>

Run `GenerateProjects.bat`, build, and start with `--demo Path`. The picture is still page 1's.
Validation must be silent, also when you go to another demo and come back.

### Five functions, by name

The functions for acceleration structures belong to an extension, and `vulkan-1.lib` does not have
them. You ask the device for each of them by its name, as Chapter 2, section 3 asked the instance:

```cpp
InitializationResult MeshScene::LoadFunctions()
{
    // Device-level functions of an enabled extension: looked up by name on the device.
    m_createAccelerationStructure = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(
        vkGetDeviceProcAddr(m_vulkan.device, "vkCreateAccelerationStructureKHR"));
    m_destroyAccelerationStructure = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(
        vkGetDeviceProcAddr(m_vulkan.device, "vkDestroyAccelerationStructureKHR"));
    m_getBuildSizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(
        vkGetDeviceProcAddr(m_vulkan.device, "vkGetAccelerationStructureBuildSizesKHR"));
    m_cmdBuildAccelerationStructures = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(
        vkGetDeviceProcAddr(m_vulkan.device, "vkCmdBuildAccelerationStructuresKHR"));
    m_getAccelerationStructureAddress = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(
        vkGetDeviceProcAddr(m_vulkan.device, "vkGetAccelerationStructureDeviceAddressKHR"));

    if (m_createAccelerationStructure == nullptr || m_destroyAccelerationStructure == nullptr ||
        m_getBuildSizes == nullptr || m_cmdBuildAccelerationStructures == nullptr ||
        m_getAccelerationStructureAddress == nullptr)
    {
        return InitializationResult::failure("An acceleration structure entry point is missing.");
    }
    return InitializationResult::success();
}
```

`vkGetDeviceProcAddr` returns a pointer to a function of no particular kind. The cast says
which kind it is.

### A tree, in six steps

A lower tree and the upper one are built in the same way. Only the first step differs:

1. **Describe** what the tree is over: triangles, or instances.
2. **Ask for sizes.** The driver says how much memory the tree needs, and how much
   **scratch** memory it needs while it is being built.
3. **Make a buffer** for the tree.
4. **Create the tree** in this buffer. Like the view of an image, it is only a handle to memory that
   you own.
5. **Make a buffer for the scratch memory.** It can go as soon as the tree is built.
6. **Build**, on the graphics card.

Two of these steps have a trap.

**Work it out:** the scratch memory must begin at a multiple of a number that the device
names, often 128 or 256. Your buffer begins at the address 1,000,100, and the number is 128.
Where can the scratch memory begin? How much larger than needed must the buffer be, to be on
the safe side?

<details>
<summary>Check your answer</summary>

At 1,000,192, the next multiple of 128. That is `(address + 127) / 128 * 128` with whole numbers.
Here 92 bytes are lost, and it is never more than 127. So one more alignment is enough.

If you get this wrong, validation says `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03710`.
Without validation you may lose the device, or every ray goes through everything.

</details>

**Work it out:** who reads a tree when it is built? What stands in the barrier behind each build?

<details>
<summary>Check your answer</summary>

The build of the upper tree reads the lower ones, and then the shader reads them all.

First half: the stage `ACCELERATION_STRUCTURE_BUILD`, the access `ACCELERATION_STRUCTURE_WRITE`.
Second half: the stages `ACCELERATION_STRUCTURE_BUILD` and `COMPUTE_SHADER`, the access
`ACCELERATION_STRUCTURE_READ`. `immediateSubmit` also waits for its fence. So the build is *done*
before anything else begins, but a fence does not make it visible to later work.

</details>

The device's number, at file scope above the namespace:

```cpp
// File scope, above the namespace block. The build's scratch memory must start at a
// multiple of this, which a buffer's ordinary alignment does not promise.
static VkDeviceSize queryScratchAlignment(VkPhysicalDevice physicalDevice)
{
    VkPhysicalDeviceAccelerationStructurePropertiesKHR accelerationStructure{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR,
    };
    VkPhysicalDeviceProperties2 properties{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
        .pNext = &accelerationStructure,
    };
    vkGetPhysicalDeviceProperties2(physicalDevice, &properties);
    return accelerationStructure.minAccelerationStructureScratchOffsetAlignment;
}
```

And steps 2 to 6, for both kinds of tree. An address is asked for with a small function,
also at file scope:

```cpp
// File scope, above the namespace block. A buffer's GPU address (section 6).
static VkDeviceAddress bufferAddress(VkDevice device, VkBuffer buffer)
{
    const VkBufferDeviceAddressInfo addressInfo{
        .sType  = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
        .buffer = buffer,
    };
    return vkGetBufferDeviceAddress(device, &addressInfo);
}
```

```cpp
InitializationResult MeshScene::Build(VkAccelerationStructureBuildGeometryInfoKHR& buildInfo,
                                      uint32_t primitiveCount, AccelerationStructure& result)
{
    // Step 2: how much memory the structure and its build need. The driver answers from
    // the description alone, before any memory exists.
    VkAccelerationStructureBuildSizesInfoKHR sizes{
        .sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR,
    };
    m_getBuildSizes(m_vulkan.device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,
                    &buildInfo, &primitiveCount, &sizes);

    // Steps 3 and 4: a buffer to hold it, and the structure, created over that buffer.
    result.buffer = createBuffer(m_vulkan, sizes.accelerationStructureSize,
                                 VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR
                                     | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
                                 false);
    if (result.buffer.buffer == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating an acceleration structure's buffer failed.");
    }
    const VkAccelerationStructureCreateInfoKHR createInfo{
        .sType  = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR,
        .buffer = result.buffer.buffer,
        .size   = sizes.accelerationStructureSize,
        .type   = buildInfo.type,
    };
    VkAccelerationStructureKHR createdHandle = VK_NULL_HANDLE;
    if (m_createAccelerationStructure(m_vulkan.device, &createInfo, nullptr, &createdHandle) != VK_SUCCESS)
    {
        return InitializationResult::failure("vkCreateAccelerationStructureKHR failed.");
    }
    result.handle = createdHandle;

    // Step 5: scratch, working memory for the build alone. Its address must be a multiple
    // of m_scratchAlignment, so allocate that much extra and round the address up.
    AllocatedBuffer scratch = createBuffer(m_vulkan, sizes.buildScratchSize + m_scratchAlignment,
                                           VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
                                           false);
    if (scratch.buffer == VK_NULL_HANDLE)
    {
        return InitializationResult::failure("Creating an acceleration structure's scratch buffer failed.");
    }
    const VkDeviceAddress scratchAddress = bufferAddress(m_vulkan.device, scratch.buffer);
    buildInfo.dstAccelerationStructure  = result.handle;
    buildInfo.scratchData.deviceAddress = (scratchAddress + m_scratchAlignment - 1) / m_scratchAlignment
                                        * m_scratchAlignment;

    // Step 6: build it on the GPU, and wait.
    const VkAccelerationStructureBuildRangeInfoKHR  range{ .primitiveCount = primitiveCount };
    const VkAccelerationStructureBuildRangeInfoKHR* ranges = &range;   // one geometry, one range
    const InitializationResult built = immediateSubmit(m_vulkan, [&](VkCommandBuffer commandBuffer) {
        m_cmdBuildAccelerationStructures(commandBuffer, 1, &buildInfo, &ranges);

        // The build's writes, before whatever reads the structure next: the TLAS build
        // reads each BLAS, and the tracer's ray queries read the TLAS.
        memoryBarrier(commandBuffer,
                      VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                      VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                      VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                      VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
    });
    destroyBuffer(m_vulkan, scratch);   // every returned result guarantees cleanup is safe
    if (!built) { return built; }

    // What a TLAS instance stores to point at this structure.
    const VkAccelerationStructureDeviceAddressInfoKHR addressInfo{
        .sType                 = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR,
        .accelerationStructure = result.handle,
    };
    result.address = m_getAccelerationStructureAddress(m_vulkan.device, &addressInfo);
    return InitializationResult::success();
}
```

For this checkpoint only, `Build` tells you the sizes, below the call that asks for them:

```cpp
    // For this checkpoint only.
    Log::info(std::format("A tree over {} of them: {} KiB, and {} KiB to build it.", primitiveCount,
                          sizes.accelerationStructureSize / 1024, sizes.buildScratchSize / 1024).c_str());
```

<a id="ch33-bottom-level"></a>

### Attempt CH33-bottom-level: describe one mesh

`BuildBottomLevel` is step 1 for one mesh. It fills two structs and hands the second one to `Build`,
with the number of triangles:

```cpp
InitializationResult MeshScene::BuildBottomLevel(const MeshRange& mesh, AccelerationStructure& result);
```

`VkAccelerationStructureGeometryKHR` holds a union, `geometry`. For triangles you fill its member
`triangles`, a `VkAccelerationStructureGeometryTrianglesDataKHR`:

| Field | What it wants to know |
| --- | --- |
| `vertexFormat` | the format of *a position* |
| `vertexData.deviceAddress` | where the first position of this mesh is |
| `vertexStride` | how far it is from one position to the next |
| `maxVertex` | the highest number that an index can have |
| `indexType` | how large an index is |
| `indexData.deviceAddress` | where the first index of this mesh is |

- `geometryType` is `VK_GEOMETRY_TYPE_TRIANGLES_KHR`, and `flags` is `VK_GEOMETRY_OPAQUE_BIT_KHR`:
  nothing here has holes, so nobody needs to ask the shader about a hit.
- `VkAccelerationStructureBuildGeometryInfoKHR` names the `type`
  (`VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR`), the `mode` (`..._MODE_BUILD_KHR`), and one
  geometry. Among its `flags` is one for trees that are built once and used always. Look for it.
- Every struct has its `sType`.

**Acceptance:** Checkpoint 12. And on paper: the floor is the second mesh. In front of it
are the 2,145 vertices of the ball, 48 bytes each, and its 11,904 indices, 4 bytes each. So
its positions begin 102,960 bytes behind the start of their buffer, and its indices 47,616
bytes behind the start of theirs.

**Transfer:** you forget to add the offset for the vertices, and the floor's description
begins at the start of the buffer. What happens to the floor?

<details>
<summary>Hint 1: a position in a vertex</summary>

It is the first member of `scene::Vertex`: three floats. The rest is skipped by the stride.

</details>

<details>
<summary>Hint 2: an offset in bytes</summary>

`mesh.vertexOffset` counts vertices. An address counts bytes.

</details>

<details>
<summary>Hint 3: the highest number</summary>

Counting begins at 0. The number of the last vertex is one less than how many there are.

</details>

<details>
<summary>Worked solution: <code>BuildBottomLevel</code></summary>

```cpp
InitializationResult MeshScene::BuildBottomLevel(const MeshRange& mesh, AccelerationStructure& result)
{
    // Step 1: what to build from. A position is the first 12 bytes of each 48-byte
    // scene::Vertex, and the stride skips the rest. Both addresses start at this mesh's
    // part of the shared buffers, so its indices, counting from 0, find its vertices.
    const VkDeviceAddress vertexAddress = bufferAddress(m_vulkan.device, m_vertexBuffer.buffer)
                                        + mesh.vertexOffset * sizeof(scene::Vertex);
    const VkDeviceAddress indexAddress  = bufferAddress(m_vulkan.device, m_indexBuffer.buffer)
                                        + mesh.firstIndex * sizeof(uint32_t);
    const VkAccelerationStructureGeometryKHR geometry{
        .sType        = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR,
        .geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR,
        .geometry     = { .triangles = {
            .sType        = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR,
            .vertexFormat = VK_FORMAT_R32G32B32_SFLOAT,
            .vertexData   = { .deviceAddress = vertexAddress },
            .vertexStride = sizeof(scene::Vertex),
            .maxVertex    = mesh.vertexCount - 1,
            .indexType    = VK_INDEX_TYPE_UINT32,
            .indexData    = { .deviceAddress = indexAddress },
        } },
        .flags        = VK_GEOMETRY_OPAQUE_BIT_KHR,   // nothing for an any-hit test to do: the fast path
    };
    VkAccelerationStructureBuildGeometryInfoKHR buildInfo{
        .sType         = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR,
        .type          = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,
        .flags         = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR,   // built once, traced always
        .mode          = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR,
        .geometryCount = 1,
        .pGeometries   = &geometry,
    };
    return Build(buildInfo, mesh.indexCount / 3, result);   // steps 2-6; a primitive is a triangle
}
```

`PREFER_FAST_TRACE` lets the driver take more time for the build, so that rays are faster later. Its
opposite, `PREFER_FAST_BUILD`, is for what is built anew all the time.

**The transfer.** Its indices, 0 to 3, now mean the first four vertices of the ball. All of them are
at its upper pole. So the two triangles have no area, no ray hits them, and there is no floor.

</details>

### The upper tree

An instance has the address of a lower tree, a mask that can hide it from some rays, and a
place. The place is a matrix with three rows of four numbers.

**Work it out:** the red ball stands at (−2.1, 1, 0). GLM keeps this place in the last column of a
matrix. What are the three rows here?

<details>
<summary>Check your answer</summary>

(1, 0, 0, −2.1), (0, 1, 0, 1) and (0, 0, 1, 0): the upper three rows of the same matrix, written row
by row. The fourth row is always (0, 0, 0, 1), so nobody writes it down.

</details>

`BuildTopLevel` makes one for each row of the table, puts them into a buffer that the CPU
writes, and describes this buffer:

```cpp
InitializationResult MeshScene::BuildTopLevel()
{
    // Step 1, top level: one instance per scene object - a BLAS, and where to put it. The
    // transform is the top three rows of a model matrix, row by row; these objects only move.
    std::vector<VkAccelerationStructureInstanceKHR> instances;
    for (const SceneObject& object : sceneObjects)
    {
        instances.push_back({
            .transform = { .matrix = { { 1.0f, 0.0f, 0.0f, object.position.x },
                                       { 0.0f, 1.0f, 0.0f, object.position.y },
                                       { 0.0f, 0.0f, 1.0f, object.position.z } } },
            .instanceCustomIndex                    = 0,      // unused: the shader asks for the instance's place in this list
            .mask                                   = 0xFF,   // visible to every ray (rayQueryInitializeEXT's 0xFF)
            .instanceShaderBindingTableRecordOffset = 0,      // route C's; a ray query ignores it
            .flags                                  = 0,
            .accelerationStructureReference         = m_bottomLevels[object.mesh].address,
        });
    }

    // The build reads the instances once, by address, so a buffer the CPU writes is enough.
    const VkDeviceSize bytes = instances.size() * sizeof(VkAccelerationStructureInstanceKHR);
    AllocatedBuffer instanceBuffer = createBuffer(m_vulkan, bytes,
                                                  VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR
                                                      | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
                                                  true);
    if (instanceBuffer.buffer == VK_NULL_HANDLE || instanceBuffer.allocation == VK_NULL_HANDLE
        || instanceBuffer.mapped == nullptr || instanceBuffer.size < bytes)
    {
        destroyBuffer(m_vulkan, instanceBuffer);
        return InitializationResult::failure("Creating the mapped TLAS instance buffer failed.");
    }
    std::memcpy(instanceBuffer.mapped, instances.data(), static_cast<size_t>(bytes));
    if (vmaFlushAllocation(m_vulkan.allocator, instanceBuffer.allocation, 0, VK_WHOLE_SIZE) != VK_SUCCESS)
    {
        destroyBuffer(m_vulkan, instanceBuffer);
        return InitializationResult::failure("Flushing the TLAS instance buffer failed.");
    }

    const VkAccelerationStructureGeometryKHR geometry{
        .sType        = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR,
        .geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR,
        .geometry     = { .instances = {
            .sType           = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR,
            .arrayOfPointers = VK_FALSE,   // the instances themselves, side by side
            .data            = { .deviceAddress = bufferAddress(m_vulkan.device, instanceBuffer.buffer) },
        } },
        .flags        = VK_GEOMETRY_OPAQUE_BIT_KHR,
    };
    VkAccelerationStructureBuildGeometryInfoKHR buildInfo{
        .sType         = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR,
        .type          = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR,
        .flags         = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR,
        .mode          = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR,
        .geometryCount = 1,
        .pGeometries   = &geometry,
    };
    const InitializationResult result = Build(buildInfo, static_cast<uint32_t>(instances.size()), m_topLevel);
    destroyBuffer(m_vulkan, instanceBuffer);   // Build waited: the TLAS holds its own copy now
    return result;
}
```

There is no barrier before this build. What the CPU has written and flushed before a submit is
visible to everything in that submit.

`Create` runs through it all, in this order:

```cpp
InitializationResult MeshScene::Create(const VulkanContext& context)
{
    m_vulkan           = context;
    m_scratchAlignment = queryScratchAlignment(m_vulkan.physicalDevice);

    if (auto result = LoadFunctions(); !result)  { return result; }
    if (auto result = CreateGeometry(); !result) { return result; }
    for (size_t i = 0; i < m_meshes.size(); ++i)
    {
        if (auto result = BuildBottomLevel(m_meshes[i], m_bottomLevels[i]); !result) { return result; }
    }
    if (auto result = BuildTopLevel(); !result)     { return result; }   // after the BLASes it points at
    return InitializationResult::success();
}
```

### Checkpoint 12: three trees

Build and start. The log has three lines more: a tree over 3,968 triangles, one over 2, and
one over 5 instances. Validation is silent.

**Compare** the first tree with the triangles of the ball themselves. 2,145 positions of 12
bytes and 11,904 indices of 4 bytes are 72 KiB. How large is the tree? The number comes from
your driver, and another graphics card gives another one.

Then take out the two log lines of the last two checkpoints, and the two includes that they needed.

### Set 1

The shader gets all of this through a second descriptor set:

| Binding | Type | Holds |
| --- | --- | --- |
| 0 `topLevel` | `ACCELERATION_STRUCTURE_KHR` | the TLAS |
| 1 `vertexData` | `STORAGE_BUFFER` | `m_vertexBuffer` |
| 2 `indices` | `STORAGE_BUFFER` | `m_indexBuffer` |
| 3 `instances` | `STORAGE_BUFFER` | `m_instanceBuffer` |

**Work it out:** why is the tree not simply one more binding of set 0?

<details>
<summary>Check your answer</summary>

Route A uses set 0, and has to run on a device that has never heard of such a thing. There,
a layout or a pool that only names this type is already wrong.

</details>

**Write `CreateDescriptors`** with Chapter 20's `createDescriptorSets`. One thing is new. A
tree is no image and no buffer, so the write gets a struct of its own on its `pNext`:
`VkWriteDescriptorSetAccelerationStructureKHR`, with the number of trees and a pointer to
their handles. `Bind` binds the set as number 1, and `Create` calls `CreateDescriptors` at
its end.

<details>
<summary><code>CreateDescriptors</code>, <code>Bind</code>, and the last call in <code>Create</code></summary>

```cpp
InitializationResult MeshScene::CreateDescriptors()
{
    // Set 1, exactly as Meshes.comp.glsl declares it.
    const VkDescriptorSetLayoutBinding bindings[] = {
        { .binding         = 0,   // topLevel
          .descriptorType  = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT },
        { .binding         = 1,   // vertexData
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT },
        { .binding         = 2,   // indices
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT },
        { .binding         = 3,   // instances
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
          .descriptorCount = 1,
          .stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT },
    };
    if (!createDescriptorSets(m_vulkan, bindings, m_setLayout, m_descriptorPool, { &m_set, 1 }))
    {
        return InitializationResult::failure("Creating the mesh scene's descriptor set failed.");
    }

    // An acceleration structure has no image or buffer info of its own: it is written
    // through this struct, chained into the write's pNext.
    const VkWriteDescriptorSetAccelerationStructureKHR topLevel{
        .sType                      = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR,
        .accelerationStructureCount = 1,
        .pAccelerationStructures    = &m_topLevel.handle,
    };
    const VkDescriptorBufferInfo vertices{ .buffer = m_vertexBuffer.buffer, .offset = 0, .range = VK_WHOLE_SIZE };
    const VkDescriptorBufferInfo indices{ .buffer = m_indexBuffer.buffer, .offset = 0, .range = VK_WHOLE_SIZE };
    const VkDescriptorBufferInfo instances{ .buffer = m_instanceBuffer.buffer, .offset = 0, .range = VK_WHOLE_SIZE };
    const VkWriteDescriptorSet writes[] = {
        { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
          .pNext           = &topLevel,
          .dstSet          = m_set,
          .dstBinding      = 0,
          .descriptorCount = 1,
          .descriptorType  = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR },
        { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
          .dstSet          = m_set,
          .dstBinding      = 1,
          .descriptorCount = 1,
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
          .pBufferInfo     = &vertices },
        { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
          .dstSet          = m_set,
          .dstBinding      = 2,
          .descriptorCount = 1,
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
          .pBufferInfo     = &indices },
        { .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
          .dstSet          = m_set,
          .dstBinding      = 3,
          .descriptorCount = 1,
          .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
          .pBufferInfo     = &instances },
    };
    vkUpdateDescriptorSets(m_vulkan.device, 4, writes, 0, nullptr);
    return InitializationResult::success();
}
```

```cpp
void MeshScene::Bind(VkCommandBuffer commandBuffer, VkPipelineLayout layout) const
{
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 1, 1, &m_set, 0, nullptr);
}
```

```cpp
    if (auto result = CreateDescriptors(); !result) { return result; }
```

</details>

### The ray query

`Shaders/PathTrace/Meshes.comp.glsl` is the second scene. It includes the same tracer, and
has the same one thing to bring along: `intersectScene`. The extension wants GLSL 4.60.

```glsl
// Shaders/PathTrace/Meshes.comp.glsl - route B: the same scene as triangle meshes, found by a ray query.
#version 460                                   // 450 will not accept GL_EXT_ray_query
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_ray_query            : require
#include "PathTrace.glsl"   // the tracer: everything except the scene

// Set 1: the top-level acceleration structure, and what it takes to shade a hit.
layout(set = 1, binding = 0) uniform accelerationStructureEXT topLevel;
layout(set = 1, binding = 1, std430) readonly buffer VertexBuffer   { float vertexData[]; };   // scene::Vertex, 12 floats each
layout(set = 1, binding = 2, std430) readonly buffer IndexBuffer    { uint indices[]; };
layout(set = 1, binding = 3, std430) readonly buffer InstanceBuffer { MeshInstance instances[]; };
```

`vertexData` is an array of plain floats, 12 for each vertex. A struct with a `vec3` in it
would not do: in such a buffer a `vec3` begins at a multiple of 16 bytes, and Chapter 11's
vertex does not care about that (Chapter 8, section 8).

A ray query is a search that you start, and then push on until it is done. These are the functions:

| Function | What it does or returns |
| --- | --- |
| `rayQueryInitializeEXT(rayQuery, topLevel, gl_RayFlagsOpaqueEXT, 0xFFu, origin, tMin, direction, tMax)` | starts the search. `rayQuery` is a local variable of the type `rayQueryEXT`. For the two distances take 0 and 10,000 |
| `rayQueryProceedEXT(rayQuery)` | goes on, and returns true as long as there is something to do |
| `rayQueryGetIntersectionTypeEXT(rayQuery, true)` | `gl_RayQueryCommittedIntersectionTriangleEXT`, if the ray has hit something |
| `rayQueryGetIntersectionTEXT(rayQuery, true)` | the distance |
| `rayQueryGetIntersectionInstanceIdEXT(rayQuery, true)` | the number of the instance, an `int` |
| `rayQueryGetIntersectionPrimitiveIndexEXT(rayQuery, true)` | the number of the triangle in its mesh, an `int` |
| `rayQueryGetIntersectionWorldToObjectEXT(rayQuery, true)` | the inverse of the instance's matrix |

With `true` you ask about the nearest hit so far. When the search is done, that is the
nearest of all. Between two calls of `rayQueryProceedEXT` the shader could decide about
triangles with holes. Here everything is solid, so the loop has nothing in it.

<a id="ch33-ray-query"></a>

### Attempt CH33-ray-query: another scene for the same tracer

Write `intersectScene`, so that `tracePath` does not notice any difference. For the normal,
take the one of the flat triangle.

- The number of the instance is also the number of its `MeshInstance`. Both lists were made from the
  same table, in the same order.
- The three corners of triangle number n are the indices 3n, 3n + 1 and 3n + 2 of its mesh. Each
  corner has 12 floats in `vertexData`, and the position comes first.
- The normal has to be the one *in the world*, with length 1. Chapter 11, section 13 has the
  matrix for it. You have half of that matrix already.

**Acceptance:** Checkpoint 13.

**Transfer:** you leave out `instance.vertexOffset`. Which of the five things look wrong?

<details>
<summary>Hint 1: from the instance to an index</summary>

`instance.firstIndex + triangle * 3u` is the place of the first corner in `indices`. What
stands there counts from the beginning of the mesh.

</details>

<details>
<summary>Hint 2: a normal from three corners</summary>

The cross product of two sides (Chapter 11, section 4). The corners run counter-clockwise, seen from
outside.

</details>

<details>
<summary>Hint 3: into the world</summary>

The normal matrix is the transpose of the inverse. A vector on the *left* of a matrix is
multiplied by its transpose.

</details>

<details>
<summary>Worked solution: <code>intersectScene</code> with a ray query</summary>

Below the bindings:

```glsl
// For now: the position of a vertex, the first three of its 12 floats.
vec3 vertexPosition(uint vertex)
{
    uint first = vertex * 12u;
    return vec3(vertexData[first], vertexData[first + 1u], vertexData[first + 2u]);
}
```

```glsl
Hit intersectScene(vec3 origin, vec3 direction)
{
    // The nearest opaque triangle between 0 and 10 km along the ray.
    rayQueryEXT rayQuery;
    rayQueryInitializeEXT(rayQuery, topLevel, gl_RayFlagsOpaqueEXT, 0xFFu,
                          origin, 0.0, direction, 10000.0);
    while (rayQueryProceedEXT(rayQuery)) { }   // empty: opaque triangles only, so the hardware decides

    Hit hit;
    hit.valid = rayQueryGetIntersectionTypeEXT(rayQuery, true) == gl_RayQueryCommittedIntersectionTriangleEXT;
    if (!hit.valid) { return hit; }

    // Which instance, and which of its triangles.
    MeshInstance instance    = instances[rayQueryGetIntersectionInstanceIdEXT(rayQuery, true)];
    uint         triangle    = uint(rayQueryGetIntersectionPrimitiveIndexEXT(rayQuery, true));

    // The triangle's three vertices, found the way vkCmdDrawIndexed finds them.
    uint first = instance.firstIndex + triangle * 3u;
    vec3 p0 = vertexPosition(indices[first]      + instance.vertexOffset);
    vec3 p1 = vertexPosition(indices[first + 1u] + instance.vertexOffset);
    vec3 p2 = vertexPosition(indices[first + 2u] + instance.vertexOffset);

    // For now: one normal for the whole triangle. Its corners run counter-clockwise, seen from outside.
    vec3 localNormal = cross(p1 - p0, p2 - p0);

    // Into world space with the normal matrix, transpose(inverse(model)) (Chapter 11 section 13).
    // The query hands back inverse(model) as worldToObject, and a vector on the left of a
    // matrix multiplies by its transpose.
    mat3 worldToObject = mat3(rayQueryGetIntersectionWorldToObjectEXT(rayQuery, true));
    hit.normal = normalize(localNormal * worldToObject);

    hit.distance = rayQueryGetIntersectionTEXT(rayQuery, true);
    hit.position = origin + direction * hit.distance;
    hit.material = Material(instance.albedo.rgb, instance.emission.rgb);
    return hit;
}
```

The things in this scene are only moved, so the matrix changes nothing here. It is right for every
other instance, too.

**The transfer.** Only the floor. The ball is the first mesh, and its offset is 0. The
floor's corners would be the first four vertices of the ball, all at one place. The cross
product is 0 then, and `normalize` makes NaN of it. The floor is *hit* as before, because
the tree has the right triangles.

(Once the normals come from the vertices, you would not notice it any more: at the pole they
point up, as those of the floor do. Such a mistake waits for the next mesh.)

</details>

### Into the demo

The demo needs a second pipeline, and a way to choose. In `PathTracerDemo.h`:

```cpp
// In PathTracerSettings:
    int route           = 0;   // 0 = route A, spheres by formula; 1 = route B, triangles by ray query

// Private, after m_spheresPipeline:
    VkPipeline       m_meshesPipeline  = VK_NULL_HANDLE;   // route B; null where there are no ray queries
```

In `PathTracerDemo.cpp` (it includes `<vector>` now), `CreatePipelines` begins with a list of sets:

```cpp
    // Set 0 for both routes; route B's set 1 joins it when there is one (section 6).
    std::vector<VkDescriptorSetLayout> setLayouts{ m_setLayout };
    if (m_meshScene.SetLayout() != VK_NULL_HANDLE)
    {
        setLayouts.push_back(m_meshScene.SetLayout());
    }
```

`layoutInfo` takes it, in place of the two lines that named one set:

```cpp
        .setLayoutCount         = static_cast<uint32_t>(setLayouts.size()),
        .pSetLayouts            = setLayouts.data(),
```

and before the last `return` comes the second pipeline:

```cpp
    // Section 6: route B's pipeline, only where its shader can run.
    if (m_meshScene.SetLayout() != VK_NULL_HANDLE)
    {
        m_meshesPipeline = createComputePipeline(m_vulkan.device, m_pipelineCache,
                                                 "PathTrace/Meshes.comp.spv", m_pipelineLayout);
        if (m_meshesPipeline == VK_NULL_HANDLE)
        {
            return InitializationResult::failure("Creating the path tracer's route B pipeline failed.");
        }
    }
```

One layout is enough for both. Route A binds only set 0, and that is all its shader uses.

In `Record`, in place of the line that binds the pipeline:

```cpp
    // One invocation per pixel, with the route the panel picked.
    const bool meshes = m_settings.route == 1 && m_meshesPipeline != VK_NULL_HANDLE;
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, meshes ? m_meshesPipeline : m_spheresPipeline);
```

and below the line that binds set 0:

```cpp
    if (meshes)
    {
        m_meshScene.Bind(commandBuffer, m_pipelineLayout);   // section 6: set 1
    }
```

The panel gets another parameter, and a list above the button:

```cpp
static bool drawPathTracerPanel(PathTracerSettings& settings, bool routeBReady,
                                uint32_t samplesPerPixel, float seconds)
```

```cpp
        if (routeBReady)
        {
            restart |= ImGui::Combo("Route", &settings.route, "A: spheres, by formula\0B: triangles, by ray query\0");
        }
```

`Update` hands it over:

```cpp
    restart |= drawPathTracerPanel(m_settings, m_meshesPipeline != VK_NULL_HANDLE, m_accumulatedSamples,
                                   input.elapsedSeconds - m_restartSeconds);
```

and `Teardown` has two lines more:

```cpp
    // Before the pipeline of route A:
    vkDestroyPipeline(m_vulkan.device, m_meshesPipeline, nullptr);

    // With the other handles:
    m_meshesPipeline  = VK_NULL_HANDLE;
```

### Checkpoint 13: false colors, and a fault

Noise would hide a mistake. So look at the normals first, as at checkpoint 4. In
`tracePath`, below the block for a ray that hits nothing:

```glsl
        if (bounce == 0u) { return hit.normal * 0.5 + 0.5; }   // for this checkpoint only
```

Run `GenerateProjects.bat`, build, and look at route A. That is the picture you know. Now
choose **B** under **Route** in the panel. The balls are where they were, and the colors are
the same.

**Come close to a ball with the wheel. What is different?**

<details>
<summary>Check your answer</summary>

It is made of flat patches. Each triangle has one normal, and so one color. The mesh is only
nearly a ball.

</details>

If a ball is inside out (purple at the top), the cross product is the wrong way round. If
something is missing, look at its row in the table and at `BuildBottomLevel`.

### A normal from three corners

In Chapter 11 the same triangles looked like a smooth ball. Every vertex has a normal of its
own, and the rasterizer blended them from corner to corner. Here you have to do that. The
query tells you where in the triangle the ray has hit, by two numbers u and v. They are
called **barycentrics**. The three corners have the weights 1 − u − v, u, and v.

**Work it out:** a ray hits at u = 0.25 and v = 0.5. How much does each corner count? Which
one is the nearest?

<details>
<summary>Check your answer</summary>

0.25, 0.25 and 0.5. The third is the nearest.

</details>

**Write it.** The function reads the normal now, in place of the position. It comes right behind the
position in a vertex. Then the blend takes the place of the cross product:

```glsl
    vec2         barycentric = rayQueryGetIntersectionBarycentricsEXT(rayQuery, true);
```

<details>
<summary>What changes in <code>Meshes.comp.glsl</code></summary>

In place of `vertexPosition`:

```glsl
// scene::Vertex is 48 bytes: position, normal, uv, tangent. Read as floats, its normal is
// floats 3 to 5 of the 12.
vec3 vertexNormal(uint vertex)
{
    uint first = vertex * 12u + 3u;
    return vec3(vertexData[first], vertexData[first + 1u], vertexData[first + 2u]);
}
```

The line with `barycentric` stands below the one with `triangle`. And in place of the three
corners and the cross product:

```glsl
    vec3 n0 = vertexNormal(indices[first]      + instance.vertexOffset);
    vec3 n1 = vertexNormal(indices[first + 1u] + instance.vertexOffset);
    vec3 n2 = vertexNormal(indices[first + 2u] + instance.vertexOffset);

    // Blended by the barycentrics: (1 - u - v) of vertex 0, u of vertex 1, v of vertex 2.
    vec3 localNormal = n0 * (1.0 - barycentric.x - barycentric.y) + n1 * barycentric.x + n2 * barycentric.y;
```

</details>

Build. The patches are gone. Then take the line with the false colors out of `tracePath`.

<a id="path-tracing-route-b-checkpoint"></a>

### Checkpoint 14: the picture of page 1

Build, and go back and forth between A and B. Each time the sum starts again, and settles to
the same picture. Compare them at the same number of samples, and not pixel by pixel: each
picture is still a game of chance.

Two small differences are real. If you fly very close to a ball, its outline is a polygon.
And the floor of route A never ends, while this one ends 500 m from the middle. **Why do you
not see that?**

<details>
<summary>Check your answer</summary>

You are 2 m above it. Seen from there, its edge is only two or three pixels below the
horizon. What you see in between is the sky, and near the horizon that is nearly as dark as
the floor far away.

</details>

If a whole ball or a whole shadow is brighter or darker than in route A, it is not chance.
Look at the false colors again.

### A whole scene

**Work it out:** you want to trace a file from Chapter 14, with a thousand meshes, with
textures, and with things that come and go. What stays, and what has to change?

<details>
<summary>Check your answer</summary>

The tracer stays, and the way to build a tree. The rest grows:

- Each mesh gets a lower tree, and its buffers get the usage flags of this section. Each
  thing that is drawn becomes an instance, with the upper three rows of its matrix.
- The colors come from textures. A texture coordinate is blended like a normal. And with
  Chapter 15's other BRDFs `albedo` alone is no longer enough (section 8).
- Instances come and go. Then the place in the list is no good number for a material. Every instance
  has a field for a number of your own, `instanceCustomIndex`, and
  `rayQueryGetIntersectionInstanceCustomIndexEXT` returns it.
- Hundreds of trees are built with one submit, not one each. Afterwards they can be copied into less
  memory, which is called compaction.
- If every mesh keeps buffers of its own, the shader can reach them by their addresses.
  `GL_EXT_buffer_reference` makes a pointer of a number.

</details>

---

<a id="path-tracing-route-c"></a>

# Part 3 — Route C, speed and debugging (sections 7–9)

Nothing in this part changes the program for good. All of it is about both routes.

## 7. Route C, and why to skip it

There is a third way: **ray tracing pipelines**. In place of a compute shader there is one
that sends the rays (`vkCmdTraceRaysKHR`), one for rays that hit nothing, and one or more
for hits. A table, the **shader binding table**, says which shader belongs to which
instance.

That is worth the trouble if a scene has many materials whose shaders have little in common.
You need not write one large `if` around all of them. Do not expect it to be faster by
itself: the same hardware goes through the same trees, and whether rays that hit the same
material are shaded together is up to the driver.

The price is that table, a buffer that you fill with handles of shaders. Three numbers of
the device say how they have to be aligned. If a handle is in the wrong place, the wrong
shader runs, or none, and validation cannot know that you meant another one.

So take route B until you have a reason. If you do go on, let Volk, a library in the SDK,
load the many functions for you.

---

## 8. Making it fast

Get it right first. Page 1's calm picture is how you check everything that comes later. Then
look what is slow, and choose:

| What | What it is good for |
| --- | --- |
| **Next event estimation**: from each surface, one more ray straight to a point on the lamp | Most of the white dots. A small lamp is found every time, and not one time in 25 |
| Better random numbers, such as Sobol | Less noise with the same number of samples, because they are spread more evenly |
| A smaller picture while the camera moves | It answers faster |
| A shiny BRDF, such as Chapter 15's GGX | Other materials. The throughput is then BRDF · cos θ / pdf again, for nothing cancels |
| **Wavefront** path tracing: one dispatch for each step of all paths | Paths that do the same thing are worked on together. That is a rebuild of the whole tracer |
| Chapter 23's sky in place of `environmentRadiance` | Light from a real sky, with every bounce |

**Work it out:** you add the first one, a ray to the lamp from every surface, and leave
everything else as it is. What is wrong with the picture?

<details>
<summary>Check your answer</summary>

It is too bright. The lamp's light comes twice now: with the new ray, and when a path
happens to hit the lamp, as before. So a path that finds the lamp after its first surface
must not count it any more. Or both count, with weights that add up to 1. That is called
**multiple importance sampling**.

The new ray needs its own pdf, too: the point is chosen on the lamp, not among the
directions. The book in the sources does both, [first the simple way](https://pbr-book.org/4ed/Light_Transport_I_Surface_Reflection/A_Simple_Path_Tracer) and [then the
better one](https://pbr-book.org/4ed/Light_Transport_I_Surface_Reflection/A_Better_Path_Tracer).

</details>

---

## 9. Debugging

**Show what a path sees.** That is how checkpoints 2, 4 and 13 worked. In place of the
light, write the first normal, the albedo, the distance, or how many surfaces a path has
met. Almost every "the picture is wrong" is answered by one of these.

**Print from the shader.** `debugPrintfEXT` works like `printf`. Validation prints for you,
if you set two variables. In PowerShell, and then you start the program from the same
window:

```powershell
$env:VK_LAYER_PRINTF_ENABLE = 1; $env:VK_LAYER_PRINTF_TO_STDOUT = 1
```

(Close this window afterwards, and they are gone.) `PathTrace.glsl` needs a line above its
includes, `#extension GL_EXT_debug_printf : require`. Then print from `tracePath`, below the
block for a ray that hits nothing. And only for one pixel, or a single frame prints a
million lines:

```glsl
        // The first surface the centre pixel's paths hit.
        if (gl_GlobalInvocationID.xy == uvec2(640, 360) && bounce == 0u)
        {
            debugPrintfEXT("t=%f  normal=(%f,%f,%f)\n", hit.distance, hit.normal.x, hit.normal.y, hit.normal.z);
        }
```

**Predict** the distance, for the camera at its start and a window of 1280 × 720. This is
the pixel in the middle.

<details>
<summary>Check your prediction</summary>

About 7: the camera is 8 m from the middle of the white ball and looks straight at it. The
lines are like `t=7.000036  normal=(-0.004868,0.133022,-0.991101)`. The normal points back
to you, and a little up.

</details>

**Fireflies.** A single sample that is far too bright, from a pdf near 0 or a division by
nearly 0, stays in the mean for thousands of frames. You can cut every sample off at some
brightness, and the dot is gone. But light is gone, too, and the picture is wrong in the
mean. So make it a checkbox that helps you to look, and not a repair.

---

## If something goes wrong

| What you see | Where to look |
| --- | --- |
| The picture never gets calmer | The seed is the same in every frame: `m_frameSeed` (section 4) |
| It gets calmer, and then no more | The image has 16 bits and not 32 (section 4) |
| The noise sticks to the window while you drag | The seed uses `m_accumulatedFrames` (section 5) |
| "Samples per pixel" keeps going back to 0 | Something tells `Update` in every frame that it has changed |
| It looks right, but too dark | A cosine that counts twice (section 4) |
| Black dots that stay | A ray starts on the surface, and not a little above it (section 4) |
| It is upside down | y is turned round twice, or never (section 1) |
| A pixel is black or white, and stays so for ever | It has met a NaN: a zero was divided by a zero, or a vector without length normalized |
| White dots that take very long to go | That is how it is with a small lamp (section 8) |
| Red and green are on the wrong sides | They are not. You look along +Z (section 1) |
| Route B: there is no "Route" in the panel | The log says `Ray queries: not on this GPU.` |
| Route B: validation complains at `vkGetBufferDeviceAddress` or `vkBindBufferMemory` | One of the three flags for an address is missing (section 6) |
| Route B: rays go through everything, or the program hangs | The scratch memory begins at the wrong address, or a barrier behind a build is missing (section 6) |
| Route B: the light on the balls is slightly wrong | The normals are read from the wrong floats (section 6) |

---

## Exit check

Run `--demo Path` under the [hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses).

- [ ] What was true at [checkpoint 9](33-Path-Tracing.md#path-tracing-route-a-checkpoint) is still true, and with
      ray queries also what was true at [checkpoint 14](#path-tracing-route-b-checkpoint).
- [ ] The white ball is green towards the green one and red towards the red one, and the
      floor between them has taken on some of both.
- [ ] Hold Ctrl, click **Max bounces**, and type 0 and then 17. The slider makes 1 and 16 of
      them. **Samples per frame** does the same.
- [ ] Change the size of the window, change to another demo and back, close the program.
      Validation stays silent.
- [ ] **Is validation awake?** Take the call of `computeToComputeBarrier` out of `Record`.
      Within a few frames it must say `SYNC-HAZARD-WRITE-AFTER-WRITE` at `vkQueueSubmit2`:
      two frames write the same image, and nothing stands between them. Put it back.

---

## Sources

More to read, chapter by chapter: [Where each idea comes from](ConceptSources.md#compute-vegetation-and-water).

- James T. Kajiya, "The Rendering Equation", SIGGRAPH 1986: the equation of section 0, and
  path tracing itself.
- Matt Pharr, Wenzel Jakob and Greg Humphreys, *Physically Based Rendering*, 4th edition:
  [adding up by chance](https://pbr-book.org/4ed/Monte_Carlo_Integration/Monte_Carlo_Basics),
  [importance sampling and roulette](https://pbr-book.org/4ed/Monte_Carlo_Integration/Improving_Efficiency),
  [choosing directions](https://pbr-book.org/4ed/Sampling_Algorithms/Sampling_Multidimensional_Functions), and
  [a wavefront path tracer](https://pbr-book.org/4ed/Wavefront_Rendering_on_GPUs/Path_Tracer_Implementation).
- Peter Shirley, *Ray Tracing in One Weekend* and its sequels: the ball on the surface that gives
  directions by the cosine (section 4).
- The Vulkan specification, `VK_KHR_acceleration_structure` and `VK_KHR_ray_query`, and the
  GLSL extension [`GL_EXT_ray_query`](https://raw.githubusercontent.com/KhronosGroup/GLSL/main/extensions/ext/GLSL_EXT_ray_query.txt): how a tree is built, with which accesses, and the
  functions of a query (section 6).
- The same specification, [ray tracing pipelines](https://docs.vulkan.org/spec/latest/chapters/raytracing.html)
  (section 7).

---

The index's closing page, [The engine you built](../VulkanTutorial.md#appendix-the-engine-you-built),
draws the engine as it is at the end of the book.

Next: [34 — Debugging and Profiling](34-Debugging.md), a toolbox to keep at hand.
