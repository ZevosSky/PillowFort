///========================================================
/// @author Gary Yang
/// @brief  Failure and cleanup checks against the actual upload implementations
/// @copyright (C) Gary 2026
///========================================================

#include "PillowFort/VulkanGraphics/VulkanResources.h"
#include "PillowFort/VulkanGraphics/GpuMesh.h"
#include "PillowFort/VulkanGraphics/GpuTexture.h"
#include "PillowFort/ErrorReporting/Log.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct Calls
{
    VkResult allocate = VK_SUCCESS, begin = VK_SUCCESS, end = VK_SUCCESS, reset = VK_SUCCESS;
    VkResult submit = VK_SUCCESS, wait = VK_SUCCESS, queueIdle = VK_SUCCESS, deviceIdle = VK_SUCCESS;
    VkResult flush = VK_SUCCESS, invalidate = VK_SUCCESS, image = VK_SUCCESS, view = VK_SUCCESS;
    unsigned failBuffer = 0, nullMappingBuffer = 0, createdBuffers = 0, liveBuffers = 0, liveImages = 0;
    unsigned frees = 0, waits = 0, submits = 0, queueIdles = 0, deviceIdles = 0, copies = 0;
    unsigned invalidations = 0, flushes = 0, failFlush = 0;
    bool recorded = false, fatalDiagnostic = false;
    std::vector<std::string> order;
    std::vector<std::string> warnings;
    std::array<std::byte, 4096> mapping{};
    void* mappingOverride = nullptr;
} calls;

template<class Handle> Handle handle(uintptr_t value) { return reinterpret_cast<Handle>(value); }

void check(bool condition, const char* message)
{
    if (!condition) { throw std::runtime_error(message); }
}

pf::vulkan_graphics::VulkanContext context()
{
    return { .device = handle<VkDevice>(1), .physicalDevice = handle<VkPhysicalDevice>(2),
             .graphicsQueue = handle<VkQueue>(3), .immediatePool = handle<VkCommandPool>(4),
             .immediateFence = handle<VkFence>(5), .allocator = handle<VmaAllocator>(6) };
}

void reset() { calls = {}; }

#ifndef PF_UPLOAD_TESTS_NO_MAIN
// Standalone scalar-create controls do not replace Mirror's descriptor/sampler spies.
enum class ScalarKind { View, Layout, Pool, Sampler, Count };
struct ScalarCalls
{
    bool armed = false, failAllocation = false;
    ScalarKind fail = ScalarKind::Count;
    uintptr_t next = 100;
    std::array<unsigned, 4> attempts{}, created{}, released{};
    std::array<std::set<uintptr_t>, 4> live;
    std::map<uintptr_t, uintptr_t> setPools, viewImages;
    VkImage image = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    unsigned imageCreates = 0, imageReleases = 0, allocationCalls = 0;
} scalarCalls;

size_t scalarIndex(ScalarKind kind) { return static_cast<size_t>(kind); }
template<class Handle> uintptr_t scalarNumber(Handle value) { return reinterpret_cast<uintptr_t>(value); }
template<class Handle> bool scalarLive(ScalarKind kind, Handle value)
{ return scalarCalls.live[scalarIndex(kind)].contains(scalarNumber(value)); }
template<class Handle> VkResult scalarCreate(ScalarKind kind, Handle* out)
{
    check(scalarCalls.armed && out != nullptr, "unexpected standalone scalar create");
    ++scalarCalls.attempts[scalarIndex(kind)];
    *out = handle<Handle>(0xdeadcafe);
    if (scalarCalls.fail == kind) { return VK_ERROR_OUT_OF_HOST_MEMORY; }
    const auto identity = scalarCalls.next++;
    check(scalarCalls.live[scalarIndex(kind)].insert(identity).second, "duplicate scalar identity");
    ++scalarCalls.created[scalarIndex(kind)];
    *out = handle<Handle>(identity);
    return VK_SUCCESS;
}
template<class Handle> void scalarRelease(ScalarKind kind, Handle value)
{
    if (value == VK_NULL_HANDLE) { return; }
    check(scalarCalls.armed && scalarNumber(value) != 0xdeadcafe, "failed scalar output was destroyed");
    check(scalarCalls.live[scalarIndex(kind)].erase(scalarNumber(value)) == 1, "invalid or duplicate scalar cleanup");
    ++scalarCalls.released[scalarIndex(kind)];
}
void beginScalar()
{
    reset(); scalarCalls = {}; scalarCalls.armed = true;
}
void finishScalar()
{
    for (size_t i = 0; i < scalarCalls.live.size(); ++i)
    { check(scalarCalls.live[i].empty() && scalarCalls.created[i] == scalarCalls.released[i], "scalar prefix leaked or cleanup count changed"); }
    check(scalarCalls.image == VK_NULL_HANDLE && scalarCalls.allocation == VK_NULL_HANDLE &&
          scalarCalls.imageCreates == scalarCalls.imageReleases && scalarCalls.viewImages.empty() && scalarCalls.setPools.empty() &&
          calls.liveImages == 0 && calls.liveBuffers == 0, "dependent image, set or staging resource leaked");
    scalarCalls.armed = false;
}
#endif

InitializationResult submit()
{
    auto vulkan = context();
    return pf::vulkan_graphics::immediateSubmit(vulkan, [](VkCommandBuffer) { calls.recorded = true; });
}

} // namespace

extern "C" {

VKAPI_ATTR VkResult VKAPI_CALL vkAllocateCommandBuffers(VkDevice, const VkCommandBufferAllocateInfo*, VkCommandBuffer* out)
{
    if (calls.allocate == VK_SUCCESS) { *out = handle<VkCommandBuffer>(7); }
    return calls.allocate;
}
VKAPI_ATTR VkResult VKAPI_CALL vkBeginCommandBuffer(VkCommandBuffer, const VkCommandBufferBeginInfo*) { return calls.begin; }
VKAPI_ATTR VkResult VKAPI_CALL vkEndCommandBuffer(VkCommandBuffer) { return calls.end; }
VKAPI_ATTR VkResult VKAPI_CALL vkResetFences(VkDevice, uint32_t, const VkFence*) { return calls.reset; }
VKAPI_ATTR VkResult VKAPI_CALL vkQueueSubmit2(VkQueue, uint32_t, const VkSubmitInfo2*, VkFence)
{
    ++calls.submits;
    return calls.submit;
}
VKAPI_ATTR VkResult VKAPI_CALL vkWaitForFences(VkDevice, uint32_t, const VkFence*, VkBool32, uint64_t)
{
    ++calls.waits;
    calls.order.emplace_back("wait");
    return calls.wait;
}
VKAPI_ATTR VkResult VKAPI_CALL vkQueueWaitIdle(VkQueue)
{
    ++calls.queueIdles;
    calls.order.emplace_back("queueIdle");
    return calls.queueIdle;
}
VKAPI_ATTR VkResult VKAPI_CALL vkDeviceWaitIdle(VkDevice)
{
    ++calls.deviceIdles;
    calls.order.emplace_back("deviceIdle");
    return calls.deviceIdle;
}
VKAPI_ATTR void VKAPI_CALL vkFreeCommandBuffers(VkDevice, VkCommandPool, uint32_t, const VkCommandBuffer*)
{
    ++calls.frees;
    calls.order.emplace_back("free");
}
// A test that needs the order of copies and barriers sets this; it stays null otherwise. `what` names the command.
static void (*commandSpy)(const char* what, const void* detail) = nullptr;
VKAPI_ATTR void VKAPI_CALL vkCmdCopyBuffer(VkCommandBuffer, VkBuffer, VkBuffer, uint32_t, const VkBufferCopy*)
{
    ++calls.copies;
    if (commandSpy) { commandSpy("copyBuffer", nullptr); }
}
VKAPI_ATTR void VKAPI_CALL vkCmdCopyBufferToImage(VkCommandBuffer, VkBuffer, VkImage, VkImageLayout, uint32_t, const VkBufferImageCopy*)
{
    ++calls.copies;
    if (commandSpy) { commandSpy("copyBufferToImage", nullptr); }
}
VKAPI_ATTR void VKAPI_CALL vkCmdBlitImage(VkCommandBuffer, VkImage, VkImageLayout, VkImage, VkImageLayout,
                                        uint32_t, const VkImageBlit*, VkFilter) {}
VKAPI_ATTR void VKAPI_CALL vkCmdPipelineBarrier2(VkCommandBuffer, const VkDependencyInfo* info)
{
    if (commandSpy) { commandSpy("barrier2", info); }
}
VKAPI_ATTR VkResult VKAPI_CALL vkCreateImageView(VkDevice, [[maybe_unused]] const VkImageViewCreateInfo* info, const VkAllocationCallbacks*, VkImageView* out)
{
#ifndef PF_UPLOAD_TESTS_NO_MAIN
    if (scalarCalls.armed)
    {
        check(info->image == scalarCalls.image && scalarCalls.image != VK_NULL_HANDLE, "view creation needs its live image");
        const auto result = scalarCreate(ScalarKind::View, out);
        if (result == VK_SUCCESS) { scalarCalls.viewImages.emplace(scalarNumber(*out), scalarNumber(info->image)); }
        return result;
    }
#endif
    if (calls.view == VK_SUCCESS) { *out = handle<VkImageView>(8); }
    return calls.view;
}
VKAPI_ATTR void VKAPI_CALL vkDestroyImageView(VkDevice, [[maybe_unused]] VkImageView view, const VkAllocationCallbacks*)
{
#ifndef PF_UPLOAD_TESTS_NO_MAIN
    if (scalarCalls.armed)
    {
        if (view != VK_NULL_HANDLE)
        { check(scalarCalls.viewImages.erase(scalarNumber(view)) == 1, "view cleanup lost its image relationship"); }
        scalarRelease(ScalarKind::View, view);
    }
#endif
}

#ifndef PF_UPLOAD_TESTS_NO_MAIN
VKAPI_ATTR VkResult VKAPI_CALL vkCreateDescriptorSetLayout(VkDevice, const VkDescriptorSetLayoutCreateInfo* info,
                                                          const VkAllocationCallbacks*, VkDescriptorSetLayout* out)
{
    check(info->bindingCount == 1 && info->pBindings[0].descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
          "descriptor layout shape changed");
    return scalarCreate(ScalarKind::Layout, out);
}
VKAPI_ATTR void VKAPI_CALL vkDestroyDescriptorSetLayout(VkDevice, VkDescriptorSetLayout layout, const VkAllocationCallbacks*)
{ scalarRelease(ScalarKind::Layout, layout); }
VKAPI_ATTR VkResult VKAPI_CALL vkCreateDescriptorPool(VkDevice, const VkDescriptorPoolCreateInfo* info,
                                                     const VkAllocationCallbacks*, VkDescriptorPool* out)
{
    check(scalarCalls.live[scalarIndex(ScalarKind::Layout)].size() == 1 && info->maxSets == 2 &&
          info->poolSizeCount == 1 && info->pPoolSizes[0].descriptorCount == 2, "descriptor pool prefix/count changed");
    return scalarCreate(ScalarKind::Pool, out);
}
VKAPI_ATTR void VKAPI_CALL vkDestroyDescriptorPool(VkDevice, VkDescriptorPool pool, const VkAllocationCallbacks*)
{
    for (auto it = scalarCalls.setPools.begin(); it != scalarCalls.setPools.end(); )
    { if (it->second == scalarNumber(pool)) { it = scalarCalls.setPools.erase(it); } else { ++it; } }
    scalarRelease(ScalarKind::Pool, pool);
}
VKAPI_ATTR VkResult VKAPI_CALL vkAllocateDescriptorSets(VkDevice, const VkDescriptorSetAllocateInfo* info, VkDescriptorSet* out)
{
    check(scalarCalls.armed && scalarLive(ScalarKind::Pool, info->descriptorPool) && info->descriptorSetCount == 2,
          "descriptor allocation needs its successful pool");
    ++scalarCalls.allocationCalls;
    for (uint32_t i = 0; i < info->descriptorSetCount; ++i)
    {
        check(scalarLive(ScalarKind::Layout, info->pSetLayouts[i]), "allocation used a failed layout");
        out[i] = scalarCalls.failAllocation ? VK_NULL_HANDLE : handle<VkDescriptorSet>(scalarCalls.next++);
        if (!scalarCalls.failAllocation) { scalarCalls.setPools.emplace(scalarNumber(out[i]), scalarNumber(info->descriptorPool)); }
    }
    return scalarCalls.failAllocation ? VK_ERROR_OUT_OF_POOL_MEMORY : VK_SUCCESS;
}
VKAPI_ATTR void VKAPI_CALL vkGetPhysicalDeviceProperties(VkPhysicalDevice, VkPhysicalDeviceProperties* out)
{
    check(scalarCalls.armed, "unexpected physical-device property query");
    *out = {}; out->limits.maxSamplerAnisotropy = 8.0f;
}
VKAPI_ATTR VkResult VKAPI_CALL vkCreateSampler(VkDevice, const VkSamplerCreateInfo* info,
                                              const VkAllocationCallbacks*, VkSampler* out)
{
    check(info->anisotropyEnable && info->maxAnisotropy == 8.0f, "sampler did not respect the queried anisotropy limit");
    return scalarCreate(ScalarKind::Sampler, out);
}
VKAPI_ATTR void VKAPI_CALL vkDestroySampler(VkDevice, VkSampler sampler, const VkAllocationCallbacks*)
{ scalarRelease(ScalarKind::Sampler, sampler); }
#endif

VkResult vmaCreateBuffer(VmaAllocator, const VkBufferCreateInfo*, const VmaAllocationCreateInfo*,
                         VkBuffer* buffer, VmaAllocation* allocation, VmaAllocationInfo* info)
{
    ++calls.createdBuffers;
    if (calls.createdBuffers == calls.failBuffer) { return VK_ERROR_OUT_OF_HOST_MEMORY; }
    ++calls.liveBuffers;
    *buffer = handle<VkBuffer>(20 + calls.createdBuffers);
    *allocation = handle<VmaAllocation>(30 + calls.createdBuffers);
    info->pMappedData = calls.createdBuffers == calls.nullMappingBuffer ? nullptr
        : calls.mappingOverride != nullptr ? calls.mappingOverride : calls.mapping.data();
    return VK_SUCCESS;
}
void vmaDestroyBuffer(VmaAllocator, VkBuffer buffer, VmaAllocation)
{
    if (buffer != VK_NULL_HANDLE)
    {
        --calls.liveBuffers;
        calls.order.emplace_back("destroyBuffer");
    }
}
VkResult vmaFlushAllocation(VmaAllocator, VmaAllocation, VkDeviceSize, VkDeviceSize)
{
    ++calls.flushes;
    return calls.flushes == calls.failFlush ? VK_ERROR_OUT_OF_HOST_MEMORY : calls.flush;
}
VkResult vmaInvalidateAllocation(VmaAllocator, VmaAllocation, VkDeviceSize, VkDeviceSize)
{
    ++calls.invalidations;
    return calls.invalidate;
}
void vmaGetHeapBudgets(VmaAllocator, VmaBudget*) {}   // Chapter 63 asks it; no check here does
VkResult vmaCreateImage(VmaAllocator, const VkImageCreateInfo*, const VmaAllocationCreateInfo*,
                        VkImage* image, VmaAllocation* allocation, VmaAllocationInfo*)
{
    if (calls.image != VK_SUCCESS) { return calls.image; }
    ++calls.liveImages;
    *image = handle<VkImage>(40);
    *allocation = handle<VmaAllocation>(41);
#ifndef PF_UPLOAD_TESTS_NO_MAIN
    if (scalarCalls.armed)
    {
        check(scalarCalls.image == VK_NULL_HANDLE, "unexpected concurrent image allocation");
        scalarCalls.image = *image; scalarCalls.allocation = *allocation; ++scalarCalls.imageCreates;
    }
#endif
    return VK_SUCCESS;
}
void vmaDestroyImage(VmaAllocator, VkImage image, [[maybe_unused]] VmaAllocation allocation)
{
#ifndef PF_UPLOAD_TESTS_NO_MAIN
    if (scalarCalls.armed && image != VK_NULL_HANDLE)
    {
        check(image == scalarCalls.image && allocation == scalarCalls.allocation && scalarCalls.viewImages.empty(),
              "image cleanup used the wrong pair or preceded its view");
        scalarCalls.image = VK_NULL_HANDLE; scalarCalls.allocation = VK_NULL_HANDLE; ++scalarCalls.imageReleases;
    }
#endif
    if (image != VK_NULL_HANDLE) { --calls.liveImages; }
}

} // extern C

void Log::info(const char*) {}
void Log::warning(const char* message) { calls.warnings.emplace_back(message); }
void Log::error(const char* message)
{
    calls.fatalDiagnostic |= std::string(message).find("GPU completion is unknown") != std::string::npos;
}

#ifndef PF_UPLOAD_TESTS_REAL_BARRIERS
namespace pf::vulkan_graphics {
void transitionImage(VkCommandBuffer, VkImage, VkImageLayout, VkImageLayout,
                     VkPipelineStageFlags2, VkAccessFlags2, VkPipelineStageFlags2, VkAccessFlags2, VkImageAspectFlags) {}
} // namespace pf::vulkan_graphics
#endif

// These are the production definitions, linked to fault-controlled Vulkan and VMA calls above.
#include "../../Source/PillowFort/VulkanGraphics/VulkanResources.cpp"
#include "../../Source/PillowFort/VulkanGraphics/GpuMesh.cpp"
#include "../../Source/PillowFort/VulkanGraphics/GpuTexture.cpp"

#ifndef PF_UPLOAD_TESTS_NO_MAIN
namespace {

void checkScalarPublication()
{
    using namespace pf::vulkan_graphics;
    unsigned dirty = 0, laterFailures = 0, positives = 0, repeated = 0;
    auto vulkan = context();
    const auto cleanupImage = [&](AllocatedImage& image) {
        destroyImage(vulkan, image);
        const auto released = scalarCalls.released;
        const auto imageReleases = scalarCalls.imageReleases;
        destroyImage(vulkan, image);
        check(scalarCalls.released == released && scalarCalls.imageReleases == imageReleases, "repeated image cleanup released twice");
        ++repeated; finishScalar();
    };
    for (unsigned stage = 0; stage < 3; ++stage)
    {
        beginScalar();
        if (stage == 0) { scalarCalls.fail = ScalarKind::View; }
        if (stage == 1) { calls.submit = VK_ERROR_OUT_OF_DEVICE_MEMORY; }
        auto image = createStorageImage(vulkan, VK_FORMAT_R8G8B8A8_UNORM, {1, 1}, VK_IMAGE_USAGE_STORAGE_BIT);
        check((image.image != VK_NULL_HANDLE) == (stage == 2) &&
              (image.view != VK_NULL_HANDLE) == (stage == 2), "storage image failure published a partial resource");
        check(scalarCalls.imageCreates == 1 && scalarCalls.created[scalarIndex(ScalarKind::View)] == (stage > 0 ? 1u : 0u) &&
              calls.submits == (stage > 0 ? 1u : 0u), "storage image successful prefix changed");
        stage == 0 ? ++dirty : stage == 1 ? ++laterFailures : ++positives;
        cleanupImage(image);
    }
    const pf::scene::TextureImage source{ .name = "Scalar Test", .width = 1, .height = 1, .pixels = {255, 255, 255, 255} };
    for (bool failure : {true, false})
    {
        beginScalar();
        if (failure) { scalarCalls.fail = ScalarKind::View; }
        GpuTexture texture;
        check(bool(uploadTexture(vulkan, source, texture)) == !failure &&
              (texture.image != VK_NULL_HANDLE) == !failure && (texture.view != VK_NULL_HANDLE) == !failure,
              "texture view failure published a partial resource");
        check(scalarCalls.imageCreates == 1 && calls.submits == 1 && calls.liveBuffers == 0 &&
              scalarCalls.created[scalarIndex(ScalarKind::View)] == (failure ? 0u : 1u), "texture successful prefix/staging lifetime changed");
        destroyTexture(vulkan, texture);
        const auto released = scalarCalls.released;
        const auto imageReleases = scalarCalls.imageReleases;
        destroyTexture(vulkan, texture);
        check(scalarCalls.released == released && scalarCalls.imageReleases == imageReleases, "repeated texture cleanup released twice");
        failure ? ++dirty : ++positives;
        ++repeated; finishScalar();
    }
    const std::array bindings{VkDescriptorSetLayoutBinding{.binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT}};
    for (unsigned stage = 0; stage < 4; ++stage)
    {
        beginScalar();
        if (stage == 0) { scalarCalls.fail = ScalarKind::Layout; }
        if (stage == 1) { scalarCalls.fail = ScalarKind::Pool; }
        scalarCalls.failAllocation = stage == 2;
        VkDescriptorSetLayout layout = VK_NULL_HANDLE;
        VkDescriptorPool pool = VK_NULL_HANDLE;
        std::array<VkDescriptorSet, 2> sets{};
        check(createDescriptorSets(vulkan, bindings, layout, pool, sets) == (stage == 3), "descriptor helper result changed");
        check((layout != VK_NULL_HANDLE) == (stage > 0) && (pool != VK_NULL_HANDLE) == (stage > 1) &&
              scalarNumber(layout) != 0xdeadcafe && scalarNumber(pool) != 0xdeadcafe &&
              scalarCalls.created[scalarIndex(ScalarKind::Layout)] == (stage > 0 ? 1u : 0u) &&
              scalarCalls.created[scalarIndex(ScalarKind::Pool)] == (stage > 1 ? 1u : 0u) &&
              scalarCalls.allocationCalls == (stage > 1 ? 1u : 0u), "descriptor helper published a failed output or lost its prefix");
        for (auto set : sets)
        { check((set != VK_NULL_HANDLE) == (stage == 3), "descriptor allocation failure did not null its outputs"); }
        check(scalarCalls.setPools.size() == (stage == 3 ? 2u : 0u), "descriptor set ownership changed");
        const auto cleanup = [&] {
            vkDestroyDescriptorPool(vulkan.device, pool, nullptr); pool = VK_NULL_HANDLE; sets = {};
            vkDestroyDescriptorSetLayout(vulkan.device, layout, nullptr); layout = VK_NULL_HANDLE;
        };
        cleanup(); const auto released = scalarCalls.released; cleanup();
        check(scalarCalls.released == released, "repeated descriptor cleanup released twice");
        stage < 2 ? ++dirty : stage == 2 ? ++laterFailures : ++positives;
        ++repeated; finishScalar();
    }
    for (bool failure : {true, false})
    {
        beginScalar();
        if (failure) { scalarCalls.fail = ScalarKind::Sampler; }
        auto sampler = createMaterialSampler(vulkan.device, vulkan.physicalDevice,
                                              pf::scene::TextureWrap::Repeat, pf::scene::TextureWrap::Clamp);
        check((sampler != VK_NULL_HANDLE) == !failure && scalarNumber(sampler) != 0xdeadcafe &&
              scalarCalls.created[scalarIndex(ScalarKind::Sampler)] == (failure ? 0u : 1u), "failed sampler escaped as a handle");
        vkDestroySampler(vulkan.device, sampler, nullptr); sampler = VK_NULL_HANDLE;
        const auto released = scalarCalls.released; vkDestroySampler(vulkan.device, sampler, nullptr);
        check(scalarCalls.released == released, "repeated sampler cleanup released twice");
        failure ? ++dirty : ++positives;
        ++repeated; finishScalar();
    }
    check(dirty == 5 && laterFailures == 2 && positives == 4 && repeated == 11, "standalone scalar case inventory changed");
}

} // namespace

int main(int argc, char** argv)
{
    if (argc == 2 && std::string(argv[1]) == "--fatal-device-idle")
    {
        std::set_terminate([] {
            std::exit(calls.fatalDiagnostic && calls.liveBuffers == 1 &&
                      calls.order == std::vector<std::string>{ "deviceIdle" } ? 0 : 2);
        });
        calls.deviceIdle = VK_ERROR_OUT_OF_DEVICE_MEMORY;
        auto vulkan = context();
        auto resource = pf::vulkan_graphics::createBuffer(vulkan, sizeof(uint32_t), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        (void)pf::vulkan_graphics::requireSafeDeviceIdle(vulkan.device, "test lifecycle cleanup");
        pf::vulkan_graphics::destroyBuffer(vulkan, resource);
        return 3;
    }
    if (argc == 2 && std::string(argv[1]) == "--fatal-idle")
    {
        std::set_terminate([] {
            std::exit(calls.frees == 0 && calls.fatalDiagnostic && calls.deviceIdles == 1 ? 0 : 2);
        });
        calls.wait = calls.queueIdle = calls.deviceIdle = VK_ERROR_OUT_OF_HOST_MEMORY;
        (void)submit();
        return 3;
    }
    try
    {
        for (VkResult idle : { VK_SUCCESS, VK_ERROR_DEVICE_LOST })
        {
            reset();
            calls.deviceIdle = idle;
            auto vulkan = context();
            auto resource = pf::vulkan_graphics::createBuffer(vulkan, sizeof(uint32_t), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
            check(pf::vulkan_graphics::requireSafeDeviceIdle(vulkan.device, "test lifecycle cleanup") == idle,
                  "safe idle did not preserve success/device-loss result");
            pf::vulkan_graphics::destroyBuffer(vulkan, resource);
            check(calls.order == std::vector<std::string>{ "deviceIdle", "destroyBuffer" } && calls.liveBuffers == 0,
                  "cleanup ran before safe idle or leaked its resource");
        }
        reset();
        calls.allocate = VK_ERROR_OUT_OF_HOST_MEMORY;
        check(!submit() && !calls.recorded && calls.frees == 0 && calls.submits == 0, "allocate failure records or submits");
        reset();
        calls.begin = VK_ERROR_OUT_OF_HOST_MEMORY;
        check(!submit() && !calls.recorded && calls.frees == 1 && calls.submits == 0, "begin failure cleanup");
        for (VkResult* step : { &calls.end, &calls.reset, &calls.submit })
        {
            reset();
            *step = VK_ERROR_OUT_OF_HOST_MEMORY;
            check(!submit() && calls.frees == 1 && calls.waits == 0, "failed preparation or submit waited");
        }
        reset();
        calls.wait = VK_ERROR_OUT_OF_HOST_MEMORY;
        check(!submit() && calls.order == std::vector<std::string>{ "wait", "queueIdle", "free" }, "free before queue completion");
        reset();
        calls.wait = calls.queueIdle = VK_ERROR_OUT_OF_HOST_MEMORY;
        check(!submit() && calls.order == std::vector<std::string>{ "wait", "queueIdle", "deviceIdle", "free" }, "free before device completion");
        reset();
        calls.wait = VK_ERROR_DEVICE_LOST;
        check(!submit() && calls.frees == 1 && calls.queueIdles == 0, "device-loss cleanup");
        reset();
        auto vulkan = context();
        const uint32_t word = 42;
        auto readback = pf::vulkan_graphics::createReadbackBuffer(vulkan, sizeof(word));
        std::memcpy(readback.mapped, &word, sizeof(word));
        uint32_t read = 77;
        calls.invalidate = VK_ERROR_OUT_OF_HOST_MEMORY;
        check(!pf::vulkan_graphics::readBuffer(vulkan, readback, &read, sizeof(read)) && read == 77 && calls.invalidations == 1,
              "failed invalidation changed the destination");
        calls.invalidate = VK_SUCCESS;
        check(bool(pf::vulkan_graphics::readBuffer(vulkan, readback, &read, sizeof(read))) && read == word && calls.invalidations == 2,
              "successful readback did not publish invalidated data");
        for (unsigned invalid = 0; invalid < 6; ++invalid)
        {
            auto bad = readback;
            auto badContext = vulkan;
            if (invalid == 0) { bad.buffer = VK_NULL_HANDLE; }
            if (invalid == 1) { bad.allocation = VK_NULL_HANDLE; }
            if (invalid == 2) { bad.mapped = nullptr; }
            if (invalid == 3) { bad.size = 0; }
            if (invalid == 4) { badContext.allocator = VK_NULL_HANDLE; }
            void* out = invalid == 5 ? nullptr : &read;
            check(!pf::vulkan_graphics::readBuffer(badContext, bad, out, sizeof(read)) && read == word && calls.invalidations == 2,
                  "invalid readback reached invalidation or changed its destination");
        }
        check(bool(pf::vulkan_graphics::readBuffer(vulkan, {}, nullptr, 0)) && calls.invalidations == 2,
              "zero-sized readback was not a no-op");
        pf::vulkan_graphics::destroyBuffer(vulkan, readback);
        check(calls.liveBuffers == 0, "readback checks leaked a buffer");
        reset();
        pf::vulkan_graphics::AllocatedBuffer destination{ .buffer = handle<VkBuffer>(10), .size = sizeof(word) };
        calls.failBuffer = 1;
        check(!pf::vulkan_graphics::uploadToBuffer(vulkan, destination, &word, sizeof(word)) && calls.submits == 0,
              "staging allocation failure reached submit");
        reset();
        calls.flush = VK_ERROR_OUT_OF_HOST_MEMORY;
        check(!pf::vulkan_graphics::uploadToBuffer(vulkan, destination, &word, sizeof(word)) && calls.liveBuffers == 0,
              "flush failure leaked staging");
        reset();
        calls.submit = VK_ERROR_OUT_OF_DEVICE_MEMORY;
        check(!pf::vulkan_graphics::uploadToBuffer(vulkan, destination, &word, sizeof(word)) && calls.waits == 0 && calls.liveBuffers == 0,
              "submit failure waited or leaked staging");
        reset();
        check(bool(pf::vulkan_graphics::uploadToBuffer(vulkan, destination, &word, sizeof(word))) && calls.copies == 1 &&
              calls.order == std::vector<std::string>{ "wait", "free", "destroyBuffer" }, "successful upload lifetime order");

        pf::scene::MeshData mesh;
        mesh.vertices.resize(3);
        mesh.indices = { 0, 1, 2 };
        for (unsigned failure : { 1u, 2u, 3u })
        {
            reset();
            calls.failBuffer = failure;
            pf::vulkan_graphics::GpuMesh output;
            check(!pf::vulkan_graphics::uploadMesh(vulkan, mesh, output) && output.vertexBuffer.buffer == VK_NULL_HANDLE &&
                  calls.liveBuffers == 0, "failed mesh published or leaked partial buffers");
        }
        reset();
        calls.submit = VK_ERROR_OUT_OF_DEVICE_MEMORY;
        pf::vulkan_graphics::GpuMesh meshOutput;
        check(!pf::vulkan_graphics::uploadMesh(vulkan, mesh, meshOutput) && meshOutput.vertexCount == 0 && calls.liveBuffers == 0,
              "failed mesh submission published or leaked");
        const pf::scene::TextureImage image{ .name = "Test", .width = 1, .height = 1, .pixels = { 255, 255, 255, 255 } };
        reset();
        calls.failBuffer = 1;
        pf::vulkan_graphics::GpuTexture textureOutput;
        check(!pf::vulkan_graphics::uploadTexture(vulkan, image, textureOutput) && textureOutput.image == VK_NULL_HANDLE && calls.liveImages == 0,
              "failed texture staging published or leaked");
        reset();
        calls.view = VK_ERROR_OUT_OF_HOST_MEMORY;
        check(!pf::vulkan_graphics::uploadTexture(vulkan, image, textureOutput) && calls.liveImages == 0 && calls.liveBuffers == 0,
              "failed texture view published or leaked");
        checkScalarPublication();
        std::cout << "PASS: 5 dirty scalar-create failures, 2 later-stage failures, 4 helper positives, and 11 repeated cleanups.\n";
        std::cout << "Upload failure and cleanup checks passed.\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
#endif
