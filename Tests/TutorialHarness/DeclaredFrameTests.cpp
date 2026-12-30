///========================================================
/// @author Gary Yang
/// @brief  Chapter 57: the declared frame against the hand-written one. The layer's rows as Chapter 04 writes them,
///         then each demo's two routes side by side, an independent hazard check of both streams, every declared
///         use checked against a hand-written table of what each command touches, and the layer's calls checked
///         against the barriers the frame really made
/// @copyright (C) Gary 2026
///========================================================

// The reader raises this as the chapter grows the code: 1 in section 4 (Life ready), 2 in section 6 (Particles
// ready), 3 in section 9 (the sort), 4 in section 10 (the scene images and the curves). Code that names a member
// a section adds is compiled only from that stage.
#define PF_TEST_STAGE 0

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <format>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#define private public
#include "PillowFort/VulkanGraphics/DeclaredFrame.h"
#if PF_TEST_STAGE >= 1
#include "PillowFort/Demos/Life/LifeDemo.h"
#include "PillowFort/Demos/Particles/ParticlesDemo.h"
#endif
#undef private
#include <vulkan/vk_enum_string_helper.h>

#define PF_UPLOAD_TESTS_NO_MAIN
#define PF_UPLOAD_TESTS_REAL_BARRIERS
#include "UploadFailureTests.cpp"

namespace spike {
using pf::vulkan_graphics::BarrierHalves;
using pf::vulkan_graphics::DeclaredPass;
using pf::vulkan_graphics::RecordedBarrier;

// ---------------------------------------------------------------- the recorded stream
struct Command
{
    enum class Kind { Barrier, Dispatch, DispatchIndirect, Fill, Copy, CopyToImage, BeginRendering, EndRendering, Draw, DrawIndirect };
    Kind                           kind{};
    VkPipeline                     pipeline = VK_NULL_HANDLE;
    std::array<VkDescriptorSet, 3> sets{};
    uint64_t                       a = 0, b = 0;   // Fill: buffer. Copy: source, destination. Indirect: buffer, offset.
    uint64_t                       dstOffset = 0;  // Copy: the first region's destination offset
    RecordedBarrier                barrier{};
    VkImageView                    colorView = VK_NULL_HANDLE, depthView = VK_NULL_HANDLE;
    VkAttachmentLoadOp             colorLoad = VK_ATTACHMENT_LOAD_OP_DONT_CARE, depthLoad = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    VkAttachmentStoreOp            colorStore = VK_ATTACHMENT_STORE_OP_DONT_CARE, depthStore = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    VkImageLayout                  depthLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VkImageView                    colorResolve = VK_NULL_HANDLE, depthResolve = VK_NULL_HANDLE;   // Nx: the single-sample targets
    size_t                         declarations = 0;   // how many passes the layer had declared when this command was recorded
    uint32_t                       pushPass = ~0u;     // a dispatch: the sort's pass word from the last push constants
};
std::vector<Command>           stream;
bool                           capturing = false;
VkPipeline                     computePipeline = VK_NULL_HANDLE, graphicsPipeline = VK_NULL_HANDLE;
std::array<VkDescriptorSet, 3> computeSets{}, graphicsSets{};
Command                        rendering{};
const pf::vulkan_graphics::DeclaredFrame* activeLayer = nullptr;   // the demo's layer, while its frame records
uint32_t                       lastPushPass = ~0u;

void push(Command command)
{
    if (!capturing) { return; }
    command.declarations = activeLayer ? activeLayer->Declarations().size() : 0;
    stream.push_back(command);
}

// The copy spies pass {source, destination, source offset, destination offset, size} as a const uint64_t*.
void spy(const char* what, const void* detail)
{
    if (!capturing) { return; }
    const std::string_view name(what);
    if (name == "barrier2")
    {
        const auto* info = static_cast<const VkDependencyInfo*>(detail);
        check(info->bufferMemoryBarrierCount == 0, "a buffer barrier: the frames use none");
        for (uint32_t i = 0; i < info->memoryBarrierCount; ++i)
        {
            const VkMemoryBarrier2& m = info->pMemoryBarriers[i];
            push({ .kind = Command::Kind::Barrier,
                   .barrier = { { m.srcStageMask, m.srcAccessMask, m.dstStageMask, m.dstAccessMask } } });
        }
        for (uint32_t i = 0; i < info->imageMemoryBarrierCount; ++i)
        {
            const VkImageMemoryBarrier2& m = info->pImageMemoryBarriers[i];
            push({ .kind = Command::Kind::Barrier,
                   .barrier = { { m.srcStageMask, m.srcAccessMask, m.dstStageMask, m.dstAccessMask, m.oldLayout, m.newLayout },
                                m.image, m.subresourceRange.aspectMask } });
        }
    }
    else if (name == "copyBuffer" || name == "copyBufferToImage")
    {
        check(detail != nullptr, "a copy spy passed no detail: UploadFailureTests.cpp's copy spies need section 3's edit");
        const auto* pair = static_cast<const uint64_t*>(detail);
        push({ .kind = name == "copyBuffer" ? Command::Kind::Copy : Command::Kind::CopyToImage, .a = pair[0], .b = pair[1],
               .dstOffset = name == "copyBuffer" ? pair[3] : 0 });
    }
}

// ---------------------------------------------------------------- flags, short
std::string bits(uint64_t value, const char* (*name)(uint64_t), std::string_view prefix)
{
    if (value == 0) { return "NONE"; }
    std::string out;
    for (int bit = 0; bit < 64; ++bit)
    {
        const uint64_t flag = uint64_t{ 1 } << bit;
        if ((value & flag) == 0) { continue; }
        std::string one = name(flag);
        if (one.starts_with(prefix)) { one.erase(0, prefix.size()); }
        if (one.ends_with("_BIT")) { one.erase(one.size() - 4); }
        out += (out.empty() ? "" : "|") + one;
    }
    return out;
}
const char* stageName(uint64_t b) { return string_VkPipelineStageFlagBits2(b); }
const char* accessName(uint64_t b) { return string_VkAccessFlagBits2(b); }
std::string st(uint64_t v) { return bits(v, stageName, "VK_PIPELINE_STAGE_2_"); }
std::string ac(uint64_t v) { return bits(v, accessName, "VK_ACCESS_2_"); }
std::string lay(VkImageLayout l)
{
    std::string s = string_VkImageLayout(l);
    if (s.starts_with("VK_IMAGE_LAYOUT_")) { s.erase(0, 16); }
    return s;
}

constexpr uint64_t CS  = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, DI = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
constexpr uint64_t VS  = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
constexpr uint64_t EFT = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT, LFT = VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
constexpr uint64_t CAO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, COPY = VK_PIPELINE_STAGE_2_COPY_BIT;
constexpr uint64_t CLEAR = VK_PIPELINE_STAGE_2_CLEAR_BIT, HOST = VK_PIPELINE_STAGE_2_HOST_BIT;
constexpr uint64_t NOSTAGE = VK_PIPELINE_STAGE_2_NONE;
constexpr uint64_t SSR = VK_ACCESS_2_SHADER_STORAGE_READ_BIT, SSW = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
constexpr uint64_t SR = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, ICR = VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
constexpr uint64_t TR = VK_ACCESS_2_TRANSFER_READ_BIT, TW = VK_ACCESS_2_TRANSFER_WRITE_BIT;
constexpr uint64_t CAR = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, CAW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
constexpr uint64_t DSAR = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, DSAW = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
constexpr uint64_t HOST_READ = VK_ACCESS_2_HOST_READ_BIT;
constexpr uint64_t NOACCESS = VK_ACCESS_2_NONE;
constexpr VkImageLayout GENERAL = VK_IMAGE_LAYOUT_GENERAL;
template<class H> uint64_t id(H handle) { return reinterpret_cast<uint64_t>(handle); }

// This test's own idea of a write: the eight access bits that write memory. Every other bit reads. It does not
// use the layer's table, so a mistake in that table is a difference between the two.
constexpr uint64_t WRITE_BITS = VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT
                              | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT
                              | VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_HOST_WRITE_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT
                              | VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
constexpr uint64_t writesOf(uint64_t access) { return access & WRITE_BITS; }
constexpr uint64_t readsOf(uint64_t access) { return access & ~WRITE_BITS; }

// ---------------------------------------------------------------- the oracle: what each command touches
struct Access
{
    uint64_t      resource = 0;
    uint64_t      stage = 0, access = 0;
    VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;   // UNDEFINED: a buffer, or any
    bool          attachment = false;                   // ordered with the scope's other attachment uses
};

struct World
{
    std::map<uint64_t, std::string> names;
    std::map<VkImageView, uint64_t> views;
    virtual ~World() = default;
    virtual std::vector<Access> Accesses(const Command& command) const = 0;
    // The pass names a command may belong to; an entry ending in '*' matches by prefix.
    virtual std::vector<std::string> Passes(const Command& command) const = 0;
    // The resources the layer should be tracking, from this test's own list: the demo's buffers and images, without the
    // engine's scene images, and Check order's buffer while the demo holds it.
    virtual std::set<uint64_t> TrackedHandles() const = 0;
    std::string Name(uint64_t handle) const
    {
        const auto found = names.find(handle & 0xffffffffu);
        return found != names.end() ? found->second : std::format("0x{:x}", handle);
    }
    void Add(uint64_t handle, std::string name) { names[handle] = std::move(name); }
    // Check order's buffer takes disjoint ranges: each destination offset is its own resource here.
    std::map<uint64_t, bool> ranged;
    uint64_t Range(uint64_t buffer, uint64_t offset) const { return ranged.contains(buffer) ? buffer + ((offset + 1) << 32) : buffer; }
    bool Knows(uint64_t resource) const { return names.contains(resource & 0xffffffffu); }
};

// ---------------------------------------------------------------- the checker: a small model of the queue
uint64_t expand(uint64_t stages, bool earlier)
{
    if (stages & VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT) { return ~uint64_t{ 0 }; }
    static const std::vector<std::vector<uint64_t>> orders{
        { DI, VK_PIPELINE_STAGE_2_INDEX_INPUT_BIT, VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT, VS, EFT, FS, LFT, CAO },
        { DI, CS },
    };
    uint64_t out = stages;
    for (const auto& order : orders)
    {
        for (size_t i = 0; i < order.size(); ++i)
        {
            if ((stages & order[i]) == 0) { continue; }
            if (earlier) { for (size_t j = 0; j < i; ++j) { out |= order[j]; } }
            else { for (size_t j = i + 1; j < order.size(); ++j) { out |= order[j]; } }
        }
    }
    return out;
}

uint64_t named(uint64_t stages)   // an access scope holds the stages a mask names; ALL_COMMANDS names them all
{
    return (stages & VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT) ? ~uint64_t{ 0 } : stages;
}
uint64_t accessesOf(uint64_t access)   // MEMORY_READ, MEMORY_WRITE, SHADER_READ and SHADER_WRITE stand for their parts
{
    if (access & VK_ACCESS_2_MEMORY_WRITE_BIT) { access |= WRITE_BITS; }
    if (access & VK_ACCESS_2_MEMORY_READ_BIT) { access |= ~WRITE_BITS; }
    if (access & VK_ACCESS_2_SHADER_WRITE_BIT) { access |= VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT; }
    if (access & VK_ACCESS_2_SHADER_READ_BIT) { access |= VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_UNIFORM_READ_BIT; }
    return access;
}

struct Checker
{
    struct Visible { uint64_t stages, accesses; };
    struct Write { bool present = false, retired = false; uint64_t stage = 0, access = 0, chain = 0; std::vector<Visible> visible; int frame = 0, scope = 0; std::string by; };
    struct Read { uint64_t stage = 0, chain = 0; int frame = 0, scope = 0; std::string by; };
    struct State { Write write; std::vector<Read> reads; VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED; };

    const World*                  world = nullptr;
    std::map<uint64_t, State>     states;
    std::vector<std::string>      hazards;
    int                           frame = 0, scope = 0;
    std::string                   where;

    void Hazard(const std::string& text) { hazards.push_back(std::format("frame {}, {}: {}", frame, where, text)); }

    static bool Covers(const std::vector<Visible>& visible, uint64_t stages, uint64_t accesses)
    {
        for (int s = 0; s < 64; ++s)
        {
            const uint64_t stage = uint64_t{ 1 } << s;
            if ((stages & stage) == 0) { continue; }
            for (int a = 0; a < 64; ++a)
            {
                const uint64_t access = uint64_t{ 1 } << a;
                if ((accesses & access) == 0) { continue; }
                const bool found = std::ranges::any_of(visible, [&](const Visible& v) { return (v.stages & stage) && (v.accesses & access); });
                if (!found) { return false; }
            }
        }
        return true;
    }

    void FrameStart(int newFrame)
    {
        frame = newFrame;
        for (auto& [handle, state] : states)
        {
            if (state.write.present && state.write.frame <= frame - 2) { state.write.retired = true; }
            std::erase_if(state.reads, [&](const Read& read) { return read.frame <= frame - 2; });
        }
    }

    void Barrier(const RecordedBarrier& recorded)
    {
        const BarrierHalves& h = recorded.halves;
        const uint64_t src = expand(h.srcStage, true), dst = expand(h.dstStage, false);
        for (auto& [handle, state] : states)
        {
            if (recorded.image != VK_NULL_HANDLE && handle != id(recorded.image)) { continue; }
            Write& w = state.write;
            // A fence wait retires the hazards, not the visibility: a retired write still needs making visible.
            const bool writeInScope = w.present
                                   && (((named(h.srcStage) & w.stage) && (accessesOf(h.srcAccess) & w.access)) || (src & w.chain));
            const bool transition = recorded.image != VK_NULL_HANDLE && h.oldLayout != h.newLayout;
            if (recorded.image != VK_NULL_HANDLE)
            {
                if (h.oldLayout != VK_IMAGE_LAYOUT_UNDEFINED && h.oldLayout != state.layout)
                {
                    Hazard(std::format("{} barrier says {} but the image is in {}", world->Name(handle), lay(h.oldLayout), lay(state.layout)));
                }
            }
            if (transition)
            {
                bool readHazard = false;
                for (const Read& read : state.reads)
                {
                    if (((read.stage | read.chain) & src) == 0) { readHazard = true; Hazard(std::format("WRITE-AFTER-READ: {}'s layout change, after {} read it at {}", world->Name(handle), read.by, st(read.stage))); }
                }
                if (!readHazard && state.reads.empty() && w.present && !w.retired && !writeInScope)
                {
                    Hazard(std::format("WRITE-AFTER-WRITE: {}'s layout change, after {} wrote it", world->Name(handle), w.by));
                }
                w = { .present = true, .chain = dst, .visible = { { named(h.dstStage), accessesOf(h.dstAccess) } }, .frame = frame, .by = "a layout change" };
                state.reads.clear();
                state.layout = h.newLayout;
                continue;
            }
            if (writeInScope)
            {
                w.chain |= dst;
                w.visible.push_back({ named(h.dstStage), accessesOf(h.dstAccess) });
            }
            for (Read& read : state.reads)
            {
                if ((read.stage | read.chain) & src) { read.chain |= dst; }
            }
        }
    }

    void Use(const Access& access, const std::string& by)
    {
        auto found = states.find(access.resource);
        if (found == states.end() && world->Knows(access.resource)) { found = states.emplace(access.resource, State{}).first; }
        if (found == states.end()) { return; }   // untracked: host-written and Setup-only resources
        State& state = found->second;
        const int  useScope = access.attachment ? scope : 0;
        const bool reads  = readsOf(access.access) != 0;
        const bool writes = writesOf(access.access) != 0;
        const std::string name = world->Name(access.resource);
        if (access.layout != VK_IMAGE_LAYOUT_UNDEFINED && state.layout != access.layout)
        {
            Hazard(std::format("{} used by {} in {} while it is in {}", name, by, lay(access.layout), lay(state.layout)));
        }
        Write& w = state.write;
        const bool sameScope = useScope != 0 && w.scope == useScope;
        if (reads && w.present && !sameScope && !Covers(w.visible, access.stage, readsOf(access.access)))
        {
            Hazard(std::format("READ-AFTER-WRITE: {} reads {} at {}/{}; {} wrote it", by, name, st(access.stage),
                               ac(readsOf(access.access)), w.by));
        }
        if (writes)
        {
            bool readSeen = false;
            for (const Read& read : state.reads)
            {
                if (useScope != 0 && read.scope == useScope) { continue; }
                readSeen = true;
                for (int s = 0; s < 64; ++s)
                {
                    const uint64_t stage = uint64_t{ 1 } << s;
                    if ((access.stage & stage) && !(read.chain & stage))
                    {
                        Hazard(std::format("WRITE-AFTER-READ: {} writes {} at {}; {} read it at {}", by, name, st(stage), read.by, st(read.stage)));
                        break;
                    }
                }
            }
            if (!readSeen && w.present && !w.retired && !sameScope && !Covers(w.visible, access.stage, writesOf(access.access)))
            {
                Hazard(std::format("WRITE-AFTER-WRITE: {} writes {} at {}/{}; {} wrote it", by, name, st(access.stage),
                                   ac(writesOf(access.access)), w.by));
            }
            w = { .present = true, .stage = access.stage, .access = writesOf(access.access),
                  .frame = frame, .scope = useScope, .by = by };
            state.reads.clear();
        }
        else if (reads)
        {
            state.reads.push_back({ access.stage, 0, frame, useScope, by });
        }
    }

    void HostRead(uint64_t resource, const std::string& by)
    {
        for (auto& [key, state] : states)
        {
            if ((key & 0xffffffffu) != resource || !state.write.present) { continue; }
            if (!Covers(state.write.visible, HOST, HOST_READ))
            {
                Hazard(std::format("HOST: {} reads {}; {}'s write was never made visible to the host", by, world->Name(resource), state.write.by));
            }
        }
    }

    void Run(const Command& command, size_t index)
    {
        where = std::format("command {}", index);
        if (command.kind == Command::Kind::Barrier) { Barrier(command.barrier); return; }
        if (command.kind == Command::Kind::BeginRendering)
        {
            ++scope;
        }
        // A command is named by its index in the frame's stream (barriers counted) and by the pass the tables give it.
        const std::vector<std::string> passes = world->Passes(command);
        const std::string by = passes.empty() ? std::format("command {}", index) : std::format("\"{}\" (command {})", passes[0], index);
        for (const Access& access : world->Accesses(command)) { Use(access, by); }
    }
};

// ---------------------------------------------------------------- the report helpers
bool isWork(const Command& c) { return c.kind != Command::Kind::Barrier; }

std::string describe(const Command& c, const World& world)
{
    switch (c.kind)
    {
    case Command::Kind::Barrier:
    {
        const BarrierHalves& h = c.barrier.halves;
        std::string s = c.barrier.image ? std::format("transitionImage({}, {} -> {}, ", world.Name(id(c.barrier.image)), lay(h.oldLayout), lay(h.newLayout))
                                        : std::string("memoryBarrier(");
        return s + std::format("{}/{} -> {}/{})", st(h.srcStage), ac(h.srcAccess), st(h.dstStage), ac(h.dstAccess));
    }
    case Command::Kind::Dispatch: return "vkCmdDispatch";
    case Command::Kind::DispatchIndirect: return "vkCmdDispatchIndirect";
    case Command::Kind::Fill: return std::format("vkCmdFillBuffer({})", world.Name(c.a));
    case Command::Kind::Copy: return std::format("vkCmdCopyBuffer({} -> {})", world.Name(c.a), world.Name(c.b));
    case Command::Kind::CopyToImage: return std::format("vkCmdCopyBufferToImage(-> {})", world.Name(c.b));
    case Command::Kind::BeginRendering: return "vkCmdBeginRendering";
    case Command::Kind::EndRendering: return "vkCmdEndRendering";
    case Command::Kind::Draw: return "vkCmdDraw";
    case Command::Kind::DrawIndirect: return "vkCmdDrawIndirect";
    }
    return "?";
}

struct Gap { std::vector<size_t> barriers; const Command* next = nullptr; };   // indices of the barriers before `next`
std::vector<Gap> gaps(const std::vector<Command>& commands)
{
    std::vector<Gap> out(1);
    for (size_t i = 0; i < commands.size(); ++i)
    {
        if (isWork(commands[i])) { out.back().next = &commands[i]; out.emplace_back(); }
        else { out.back().barriers.push_back(i); }
    }
    return out;
}

// What this compares: the kind of command, its pipeline, the (up to three) descriptor sets bound for it, and its
// two handles (a fill's buffer, a copy's source and destination, an indirect command's buffer and offset). It does
// not compare group counts, push constants, copy regions or rendering info.
bool sameWork(const Command& a, const Command& b)
{
    return a.kind == b.kind && a.pipeline == b.pipeline && a.sets == b.sets && a.a == b.a && a.b == b.b;
}

bool sameBarrier(const RecordedBarrier& a, const RecordedBarrier& b) { return a.halves == b.halves && a.image == b.image; }

std::vector<std::string> failures;
void fail(const std::string& text)
{
    failures.push_back(text);
    std::printf("FAIL: %s\n", text.c_str());
}

std::vector<std::string> groupsRun;

} // namespace spike

// ---------------------------------------------------------------- the stubs
extern "C" {
using namespace spike;
VKAPI_ATTR void VKAPI_CALL vkGetPhysicalDeviceFormatProperties(VkPhysicalDevice, VkFormat, VkFormatProperties* p) { *p = {}; }
VKAPI_ATTR void VKAPI_CALL vkCmdBindVertexBuffers(VkCommandBuffer, uint32_t, uint32_t, const VkBuffer*, const VkDeviceSize*) {}
VKAPI_ATTR void VKAPI_CALL vkCmdBindIndexBuffer(VkCommandBuffer, VkBuffer, VkDeviceSize, VkIndexType) {}
VKAPI_ATTR void VKAPI_CALL vkCmdBindPipeline(VkCommandBuffer, VkPipelineBindPoint point, VkPipeline pipeline)
{
    (point == VK_PIPELINE_BIND_POINT_COMPUTE ? computePipeline : graphicsPipeline) = pipeline;
}
VKAPI_ATTR void VKAPI_CALL vkCmdBindDescriptorSets(VkCommandBuffer, VkPipelineBindPoint point, VkPipelineLayout, uint32_t first,
                                                  uint32_t count, const VkDescriptorSet* sets, uint32_t, const uint32_t*)
{
    auto& bound = point == VK_PIPELINE_BIND_POINT_COMPUTE ? computeSets : graphicsSets;
    for (uint32_t i = 0; i < count && first + i < bound.size(); ++i) { bound[first + i] = sets[i]; }
}
VKAPI_ATTR void VKAPI_CALL vkCmdSetCullMode(VkCommandBuffer, VkCullModeFlags) {}
VKAPI_ATTR void VKAPI_CALL vkCmdSetFrontFace(VkCommandBuffer, VkFrontFace) {}
VKAPI_ATTR void VKAPI_CALL vkCmdDrawIndexed(VkCommandBuffer, uint32_t, uint32_t, uint32_t, int32_t, uint32_t) {}
VKAPI_ATTR void VKAPI_CALL vkCmdDrawIndexedIndirect(VkCommandBuffer, VkBuffer, VkDeviceSize, uint32_t, uint32_t) {}
VKAPI_ATTR void VKAPI_CALL vkCmdDraw(VkCommandBuffer, uint32_t, uint32_t, uint32_t, uint32_t)
{
    Command c = rendering;   // the scope's attachments
    c.kind = Command::Kind::Draw; c.pipeline = graphicsPipeline; c.sets = graphicsSets;
    push(c);
}
VKAPI_ATTR void VKAPI_CALL vkCmdDispatch(VkCommandBuffer, uint32_t, uint32_t, uint32_t)
{
    push({ .kind = Command::Kind::Dispatch, .pipeline = computePipeline, .sets = computeSets, .pushPass = lastPushPass });
}
VKAPI_ATTR void VKAPI_CALL vkCmdDispatchIndirect(VkCommandBuffer, VkBuffer buffer, VkDeviceSize offset)
{
    push({ .kind = Command::Kind::DispatchIndirect, .pipeline = computePipeline, .sets = computeSets, .a = id(buffer), .b = offset, .pushPass = lastPushPass });
}
VKAPI_ATTR void VKAPI_CALL vkCmdResetQueryPool(VkCommandBuffer, VkQueryPool, uint32_t, uint32_t) {}
VKAPI_ATTR void VKAPI_CALL vkCmdWriteTimestamp2(VkCommandBuffer, VkPipelineStageFlags2, VkQueryPool, uint32_t) {}
VKAPI_ATTR void VKAPI_CALL vkCmdDrawIndirect(VkCommandBuffer, VkBuffer buffer, VkDeviceSize offset, uint32_t, uint32_t)
{
    Command c = rendering;   // the scope's attachments
    c.kind = Command::Kind::DrawIndirect; c.pipeline = graphicsPipeline; c.sets = graphicsSets; c.a = id(buffer); c.b = offset;
    push(c);
}
VKAPI_ATTR void VKAPI_CALL vkCmdFillBuffer(VkCommandBuffer, VkBuffer buffer, VkDeviceSize, VkDeviceSize, uint32_t)
{
    push({ .kind = Command::Kind::Fill, .a = id(buffer) });
}
VKAPI_ATTR void VKAPI_CALL vkCmdUpdateBuffer(VkCommandBuffer, VkBuffer, VkDeviceSize, VkDeviceSize, const void*) {}
// The sort's 64-byte push block holds its pass word at byte 32 (ParticleSortParameters::pass).
VKAPI_ATTR void VKAPI_CALL vkCmdPushConstants(VkCommandBuffer, VkPipelineLayout, VkShaderStageFlags stages, uint32_t offset, uint32_t size,
                                             const void* values)
{
    if (stages == VK_SHADER_STAGE_COMPUTE_BIT && offset == 0 && size == 64 && values != nullptr)
    {
        std::memcpy(&lastPushPass, static_cast<const char*>(values) + 32, sizeof lastPushPass);
    }
}
VKAPI_ATTR void VKAPI_CALL vkCmdBeginRendering(VkCommandBuffer, const VkRenderingInfo* info)
{
    Command c{ .kind = Command::Kind::BeginRendering };
    if (info->colorAttachmentCount > 0)
    {
        c.colorView  = info->pColorAttachments[0].imageView;
        c.colorLoad  = info->pColorAttachments[0].loadOp;
        c.colorStore = info->pColorAttachments[0].storeOp;
        if (info->pColorAttachments[0].resolveMode != VK_RESOLVE_MODE_NONE) { c.colorResolve = info->pColorAttachments[0].resolveImageView; }
    }
    if (info->pDepthAttachment != nullptr)
    {
        c.depthView   = info->pDepthAttachment->imageView;
        c.depthLoad   = info->pDepthAttachment->loadOp;
        c.depthStore  = info->pDepthAttachment->storeOp;
        c.depthLayout = info->pDepthAttachment->imageLayout;
        if (info->pDepthAttachment->resolveMode != VK_RESOLVE_MODE_NONE) { c.depthResolve = info->pDepthAttachment->resolveImageView; }
    }
    rendering = c;
    push(c);
}
VKAPI_ATTR void VKAPI_CALL vkCmdEndRendering(VkCommandBuffer)
{
    Command c = rendering;
    c.kind = Command::Kind::EndRendering;
    push(c);
}
VKAPI_ATTR void VKAPI_CALL vkCmdSetViewport(VkCommandBuffer, uint32_t, uint32_t, const VkViewport*) {}
VKAPI_ATTR void VKAPI_CALL vkCmdSetScissor(VkCommandBuffer, uint32_t, uint32_t, const VkRect2D*) {}
VKAPI_ATTR void VKAPI_CALL vkCmdSetDepthBiasEnable(VkCommandBuffer, VkBool32) {}
VKAPI_ATTR void VKAPI_CALL vkCmdSetDepthBias(VkCommandBuffer, float, float, float) {}
VKAPI_ATTR void VKAPI_CALL vkUpdateDescriptorSets(VkDevice, uint32_t, const VkWriteDescriptorSet*, uint32_t, const VkCopyDescriptorSet*) {}
VKAPI_ATTR void VKAPI_CALL vkCmdPipelineBarrier(VkCommandBuffer, VkPipelineStageFlags, VkPipelineStageFlags, VkDependencyFlags, uint32_t,
                                               const VkMemoryBarrier*, uint32_t, const VkBufferMemoryBarrier*, uint32_t, const VkImageMemoryBarrier*) {}
VKAPI_ATTR void VKAPI_CALL vkDestroyPipeline(VkDevice, VkPipeline, const VkAllocationCallbacks*) {}
VKAPI_ATTR void VKAPI_CALL vkDestroyPipelineLayout(VkDevice, VkPipelineLayout, const VkAllocationCallbacks*) {}
VKAPI_ATTR void VKAPI_CALL vkDestroyDescriptorPool(VkDevice, VkDescriptorPool, const VkAllocationCallbacks*) {}
VKAPI_ATTR void VKAPI_CALL vkDestroyDescriptorSetLayout(VkDevice, VkDescriptorSetLayout, const VkAllocationCallbacks*) {}
VKAPI_ATTR void VKAPI_CALL vkDestroySampler(VkDevice, VkSampler, const VkAllocationCallbacks*) {}
VKAPI_ATTR VkResult VKAPI_CALL vkCreateSampler(VkDevice, const VkSamplerCreateInfo*, const VkAllocationCallbacks*, VkSampler* sampler)
{
    *sampler = handle<VkSampler>(107);
    return VK_SUCCESS;
}
void vmaGetAllocationInfo(VmaAllocator, VmaAllocation, VmaAllocationInfo*) { check(false, "unexpected allocation query"); }
} // extern "C"

namespace spike {

// ---------------------------------------------------------------- stage 0: the layer alone, Chapter 04's rows
struct Expected
{
    BarrierHalves halves;
    VkImage       image = VK_NULL_HANDLE;   // null: a memoryBarrier
};

void toyGroup()
{
    using namespace pf::vulkan_graphics;
    std::printf("\n==== toy group (stage 0): the layer's rows as Chapter 04 writes them\n");
    const VkCommandBuffer cb = handle<VkCommandBuffer>(7000);
    const VkBuffer       counters = handle<VkBuffer>(7001), readback = handle<VkBuffer>(7004), results = handle<VkBuffer>(7005);
    const VkImage        cells = handle<VkImage>(7002), table = handle<VkImage>(7003);
    DeclaredFrame        toy;
    toy.Track(counters, "toy counters");
    toy.Track(readback, "toy readback");
    toy.Track(results, "toy results");
    toy.Track(cells, "toy cells", VK_IMAGE_LAYOUT_GENERAL);
    toy.Track(table, "toy table", VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    size_t derived = 0;
    const auto mem = [](uint64_t ss, uint64_t sa, uint64_t ds, uint64_t da) { return Expected{ { ss, sa, ds, da } }; };
    // One pass (or leave): what the spy saw while it ran, against the rows expected.
    const auto step = [&](const char* label, const std::vector<Expected>& expected, const std::function<void()>& call) {
        const size_t mark = stream.size();
        capturing = true;
        call();
        capturing = false;
        const size_t made = stream.size() - mark;
        if (made != expected.size())
        {
            fail(std::format("toy \"{}\": {} barriers, expected {}", label, made, expected.size()));
            return;
        }
        for (size_t i = 0; i < made; ++i)
        {
            const RecordedBarrier& got = stream[mark + i].barrier;
            const Expected&        want = expected[i];
            if (!(got.halves == want.halves && got.image == want.image))
            {
                fail(std::format("toy \"{}\": got {}/{} -> {}/{} ({} -> {}), expected {}/{} -> {}/{} ({} -> {})", label,
                                 st(got.halves.srcStage), ac(got.halves.srcAccess), st(got.halves.dstStage), ac(got.halves.dstAccess),
                                 lay(got.halves.oldLayout), lay(got.halves.newLayout), st(want.halves.srcStage),
                                 ac(want.halves.srcAccess), st(want.halves.dstStage), ac(want.halves.dstAccess),
                                 lay(want.halves.oldLayout), lay(want.halves.newLayout)));
            }
            else { ++derived; }
        }
    };
    const auto frame = [&](int number, const std::function<void()>& body) {
        stream.clear();
        capturing = true;
        toy.Begin(cb, true, true, "toy");
        capturing = false;
        body();
        // The layer's own record of the frame must be the stream the spy saw, call for call.
        const auto& recorded = toy.Recorded();
        std::vector<RecordedBarrier> seen;
        for (const Command& c : stream) { if (c.kind == Command::Kind::Barrier) { seen.push_back(c.barrier); } }
        bool same = seen.size() == recorded.size();
        for (size_t i = 0; same && i < seen.size(); ++i) { same = sameBarrier(seen[i], recorded[i]); }
        if (!same) { fail(std::format("toy frame {}: Recorded() ({} calls) is not the stream ({} calls)", number, recorded.size(), seen.size())); }
        capturing = true;
        const std::vector<std::string> lines = toy.End();
        capturing = false;
        std::printf("-- toy frame %d: %zu calls\n", number, seen.size());
        for (const std::string& line : lines) { std::printf("   | %s\n", line.c_str()); }
    };

    frame(0, [&] {
        step("write", {}, [&] { toy.Pass("write", { { counters, uses::ComputeWrite } }); });
        step("read", { mem(CS, SSW, CS, SSR) }, [&] { toy.Pass("read", { { counters, uses::ComputeRead } }); });
        step("write again", { mem(CS, SSW, CS, SSW) }, [&] { toy.Pass("write again", { { counters, uses::ComputeWrite } }); });
        step("copy out", { mem(CS, SSW, COPY, TR) }, [&] { toy.Pass("copy out", { { counters, uses::CopyRead } }); });
        step("fill cells", {}, [&] { toy.Pass("fill cells", { { cells, uses::ComputeWrite } }); });
        step("read cells", { mem(CS, SSW, CS, SSR) }, [&] { toy.Pass("read cells", { { cells, uses::ComputeRead } }); });
        step("copy", {}, [&] { toy.Pass("copy", { { readback, uses::CopyWrite }, { results, uses::CopyWrite } }); });
        step("upload",
             { Expected{ { NOSTAGE, NOACCESS, COPY, TW, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL }, table } },
             [&] { toy.Pass("upload", { { table, uses::CopyOverwrite } }); });
        step("the host", { mem(COPY, TW, HOST, HOST_READ) },
             [&] { toy.Leave("the host", { { readback, uses::HostRead }, { results, uses::HostRead } }); });
        step("the fragment shaders",
             { Expected{ { COPY, TW, FS, SR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }, table } },
             [&] { toy.Leave("the fragment shaders", { { table, uses::SampledByComposite } }); });
    });
    frame(1, [&] {
        // Chapter 04's row for a fill after a compute write and a copy read.
        step("clear", { mem(CS | COPY, SSW, CLEAR, TW) }, [&] { toy.Pass("clear", { { counters, uses::ClearWrite } }); });
    });
    frame(2, [&] {
        // Two frames after the Leave: the host's read is done and its slot's fence has been waited, the per-slot
        // readback pattern. The fence ordered the copy, so the next copy needs no barrier; it made nothing
        // visible, so a read on the GPU still waits for the copy's write.
        step("copy again", {}, [&] { toy.Pass("copy again", { { readback, uses::CopyWrite } }); });
        step("read results", { mem(COPY, TW, CS, SSR) }, [&] { toy.Pass("read results", { { results, uses::ComputeRead } }); });
    });
    if (failures.empty()) { std::printf("PASS: stage 0: %zu barriers derived as Chapter 04's rows\n", derived); }
}

#if PF_TEST_STAGE >= 1

// ---------------------------------------------------------------- Life's oracle (a second, hand-written declaration)
struct LifeWorld : World
{
    pf::demos::life::LifeDemo* demo = nullptr;
    VkImage scene = VK_NULL_HANDLE;
    std::vector<Access> Accesses(const Command& command) const override
    {
        auto& d = *demo;
        std::vector<Access> out;
        // m_sets[i] reads image i and writes image 1 - i (LifeDemo.h, section 4).
        const int i = command.sets[0] == d.m_sets[0] ? 0 : 1;
        const uint64_t in = id(d.m_cells[i].image), cellsOut = id(d.m_cells[1 - i].image);
        switch (command.kind)
        {
        case Command::Kind::Dispatch:
            if (command.pipeline == d.m_seedPipeline) { out.push_back({ cellsOut, CS, SSW, GENERAL }); }
            if (command.pipeline == d.m_stepPipeline)
            {
                out.push_back({ in, CS, SSR, GENERAL });
                out.push_back({ cellsOut, CS, SSW, GENERAL });
                out.push_back({ id(d.m_statistics.buffer), CS, SSR | SSW });   // atomicAdd: a read and a write
            }
            if (command.pipeline == d.m_displayPipeline)
            {
                out.push_back({ in, CS, SSR, GENERAL });
                out.push_back({ id(scene), CS, SSW, GENERAL });
            }
            break;
        case Command::Kind::Fill: out.push_back({ command.a, CLEAR, TW }); break;
        case Command::Kind::Copy:
            out.push_back({ command.a, COPY, TR });
            out.push_back({ command.b, COPY, TW });
            break;
        default: break;
        }
        return out;
    }
    std::vector<std::string> Passes(const Command& command) const override
    {
        auto& d = *demo;
        switch (command.kind)
        {
        case Command::Kind::Dispatch:
            if (command.pipeline == d.m_seedPipeline) { return { "seed" }; }
            if (command.pipeline == d.m_stepPipeline) { return { "step" }; }
            if (command.pipeline == d.m_displayPipeline) { return { "display" }; }
            break;
        case Command::Kind::Fill: return { "clear statistics" };
        case Command::Kind::Copy: return { "copy statistics" };
        default: break;
        }
        return {};
    }
    std::set<uint64_t> TrackedHandles() const override
    {
        std::set<uint64_t> out;
        for (const auto& [handle, name] : names) { if (handle != id(scene)) { out.insert(handle); } }
        return out;
    }
};

enum class Route { Hand, Declared, HandThenDeclared, DeclaredThenHand };

// What one frame left behind: the commands, the checker's hazards, and the layer's record of the frame.
struct FrameLog
{
    std::vector<Command>         commands;
    std::vector<std::string>     hazards;
    bool                         declaredRoute = false;
    std::vector<RecordedBarrier> recorded;
    std::vector<DeclaredPass>    declarations;
    std::set<uint64_t>           tracked;   // the layer's own resources after the frame (the engine's scene images are not)
    std::vector<std::string>     tracking;  // where the layer's tracked set and this test's list disagree
};

// The layer tracks exactly what this test says it should: checked after every frame, so that the reader's
// TrackResources() and Check order's Track and Forget are all held to the test's own list.
template<class Demo>
std::vector<std::string> trackingErrors(const World& world, const Demo& demo)
{
    std::set<uint64_t> layer;
    for (const auto& resource : demo.m_passes.m_resources)
    {
        if (!resource.arrived) { layer.insert(resource.handle); }
    }
    const std::set<uint64_t> expected = world.TrackedHandles();
    std::vector<std::string> errors;
    for (uint64_t handle : expected)
    {
        if (!layer.contains(handle)) { errors.push_back(std::format("the layer does not track {}", world.Name(handle))); }
    }
    for (uint64_t handle : layer)
    {
        if (!expected.contains(handle)) { errors.push_back(std::format("the layer tracks {}, which the test does not list", world.Name(handle))); }
    }
    return errors;
}

// Runs `frames` frames of one route; `prepare(frame)` edits the demo's CPU state first; `hostReads(frame)`
// names what the host reads at the top of that frame, after its slot's fence.
bool msaa = false;   // the next runs record at 4x (Particles only)

template<class Demo>
std::vector<FrameLog> runRoute(Demo& demo, World& world, Route route, int frames,
                               const std::function<void(Demo&, int)>& prepare,
                               const std::function<std::vector<uint64_t>(Demo&, int)>& hostReads,
                               const std::function<void(Checker&)>& seed)
{
    Checker checker;
    checker.world = &world;
    seed(checker);
    std::vector<FrameLog> logs;
    activeLayer = &demo.m_passes;
    for (int frame = 0; frame < frames; ++frame)
    {
        prepare(demo, frame);
        const bool declared = route == Route::Declared || (route == Route::HandThenDeclared && frame >= 2)
                           || (route == Route::DeclaredThenHand && frame < 2);
        demo.m_declaredBarriers = declared;
        demo.m_explainFrame = declared ? frame : -1;
        checker.FrameStart(frame);
        const size_t before = checker.hazards.size();   // the host reads at the top of the frame count too
        checker.where = "the host, top of frame";
        for (uint64_t resource : hostReads(demo, frame)) { checker.HostRead(resource, "the host"); }
        pf::demos::RecordContext context{};
        context.commandBuffer = handle<VkCommandBuffer>(9000);
        context.frameIndex = static_cast<uint32_t>(frame % pf::vulkan_graphics::FRAMES_IN_FLIGHT);
        context.targets.extent = { 64, 32 };
        context.targets.colorImage = handle<VkImage>(9100);
        context.targets.colorView = handle<VkImageView>(9101);
        context.targets.depthImage = handle<VkImage>(9102);
        context.targets.depthView = handle<VkImageView>(9103);
        context.sky.mode = pf::vulkan_graphics::SkyMode::Off;
        if (msaa)
        {
            context.targets.formats.samples = VK_SAMPLE_COUNT_4_BIT;
            context.targets.multisampleColorImage = handle<VkImage>(9104);
            context.targets.multisampleColorView = handle<VkImageView>(9105);
            context.targets.multisampleDepthImage = handle<VkImage>(9106);
            context.targets.multisampleDepthView = handle<VkImageView>(9107);
            context.targets.depthResolveMode = VK_RESOLVE_MODE_MAX_BIT;
        }
        stream.clear();
        computeSets = graphicsSets = {};
        lastPushPass = ~0u;
        capturing = true;
        const InitializationResult result = demo.Record(context);
        capturing = false;
        check(bool(result), "a frame failed to record");
        FrameLog log;
        log.commands = stream;
        log.declaredRoute = declared;
        log.recorded = demo.m_passes.Recorded();
        log.declarations = demo.m_passes.Declarations();
        log.tracked = world.TrackedHandles();
        log.tracking = trackingErrors(world, demo);
        for (size_t i = 0; i < stream.size(); ++i) { checker.Run(stream[i], i); }
        // The engine's composite samples the scene color after the demo.
        checker.where = "the composite";
        checker.Use({ id(context.targets.colorImage), FS, SR, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }, "the composite");
        log.hazards.assign(checker.hazards.begin() + static_cast<std::ptrdiff_t>(before), checker.hazards.end());
        logs.push_back(std::move(log));
    }
    activeLayer = nullptr;
    return logs;
}

// ---------------------------------------------------------------- declared uses against the oracle's tables
bool nameAllowed(const char* name, const std::vector<std::string>& allowed)
{
    for (const std::string& entry : allowed)
    {
        if (!entry.empty() && entry.back() == '*' ? std::string_view(name).starts_with(std::string_view(entry).substr(0, entry.size() - 1))
                                                   : entry == name)
        {
            return true;
        }
    }
    return false;
}

// Empty when the declaration covers every access the command makes to a tracked resource: the stages inside the
// stages of the declaration's uses of that resource, the read bits inside their read bits, the write bits inside
// their write bits. These are unions per resource, not pairs: a pass that declares one resource twice, reading at
// one stage and writing at another, covers a write at the first stage too. The test cannot see that.
std::string uncovered(const DeclaredPass& pass, const std::vector<Access>& accesses, const std::set<uint64_t>& tracked, const World& world)
{
    for (const Access& a : accesses)
    {
        const uint64_t handle = a.resource & 0xffffffffu;
        if (!tracked.contains(handle)) { continue; }
        uint64_t stages = 0, reads = 0, writes = 0;
        bool     used = false;
        for (const pf::vulkan_graphics::PassUse& u : pass.uses)
        {
            if (u.handle != handle) { continue; }
            used = true;
            stages |= u.use.stage;
            reads |= readsOf(u.use.access);
            writes |= writesOf(u.use.access);
        }
        if (!used) { return std::format("pass \"{}\" declares no use of {}", pass.name, world.Name(handle)); }
        if (a.stage & ~stages)
        {
            return std::format("pass \"{}\": {} is used at {}, declared at {}", pass.name, world.Name(handle), st(a.stage), st(stages));
        }
        if (readsOf(a.access) & ~reads)
        {
            return std::format("pass \"{}\": {} is read as {}, declared as {}", pass.name, world.Name(handle), ac(readsOf(a.access)), ac(reads));
        }
        if (writesOf(a.access) & ~writes)
        {
            return std::format("pass \"{}\": {} is written as {}, declared as {}", pass.name, world.Name(handle), ac(writesOf(a.access)), ac(writes));
        }
    }
    return {};
}

// The covering declaration is the nearest non-leaving one before the command, and the oracle must allow its name. No
// searching ahead and no skipping: a pass that is missing or too narrow fails at its own command.
void checkDeclared(const char* name, size_t frame, const FrameLog& log, const World& world)
{
    const bool any = std::ranges::any_of(log.declarations, [](const DeclaredPass& p) { return !p.leaving; });
    if (!any)
    {
        std::printf("frame %zu: no pass declared, so no declared use is checked\n", frame);
        return;
    }
    for (size_t i = 0; i < log.commands.size(); ++i)
    {
        const Command& command = log.commands[i];
        if (!isWork(command)) { continue; }
        const std::vector<Access> accesses = world.Accesses(command);
        const bool touches = std::ranges::any_of(accesses, [&](const Access& a) { return log.tracked.contains(a.resource & 0xffffffffu); });
        if (!touches) { continue; }
        const std::vector<std::string> allowed = world.Passes(command);
        const DeclaredPass* found = nullptr;
        for (size_t j = std::min(command.declarations, log.declarations.size()); j-- > 0;)
        {
            if (!log.declarations[j].leaving) { found = &log.declarations[j]; break; }
        }
        if (found == nullptr)
        {
            fail(std::format("{} frame {}: no pass declared before {} (command {})", name, frame, describe(command, world), i));
            continue;
        }
        if (!nameAllowed(found->name, allowed))
        {
            fail(std::format("{} frame {}: {} (command {}) runs under pass \"{}\", which is not its own", name, frame,
                             describe(command, world), i, found->name));
            continue;
        }
        const std::string why = uncovered(*found, accesses, log.tracked, world);
        if (!why.empty()) { fail(std::format("{} frame {}: {} (command {}, {})", name, frame, why, i, describe(command, world))); }
    }
}

// ---------------------------------------------------------------- the comparison and the report
void compare(const char* name, const World& world, const std::vector<FrameLog>& hand, const std::vector<FrameLog>& declared,
             int designated)
{
    std::printf("\n==== %s\n", name);
    for (size_t frame = 0; frame < hand.size(); ++frame)
    {
        const FrameLog& h = hand[frame];
        const FrameLog& d = declared[frame];

        std::vector<const Command*> hw, dw;
        for (const Command& c : h.commands) { if (isWork(c)) { hw.push_back(&c); } }
        for (const Command& c : d.commands) { if (isWork(c)) { dw.push_back(&c); } }
        bool same = hw.size() == dw.size();
        for (size_t i = 0; same && i < hw.size(); ++i) { same = sameWork(*hw[i], *dw[i]); }
        if (!same) { fail(std::format("{} frame {}: the routes recorded different work", name, frame)); }

        // Which declared-route barriers are the layer's: the next unmatched entry of Recorded(), in order.
        std::vector<char> isLayer(d.commands.size(), 0);
        size_t            matched = 0;
        for (size_t i = 0; i < d.commands.size(); ++i)
        {
            if (d.commands[i].kind == Command::Kind::Barrier && matched < d.recorded.size()
                && sameBarrier(d.commands[i].barrier, d.recorded[matched]))
            {
                isLayer[i] = 1;
                ++matched;
            }
        }
        if (matched != d.recorded.size())
        {
            fail(std::format("{} frame {}: Recorded() is not a subsequence of the barrier stream ({} of {} found)", name, frame,
                             matched, d.recorded.size()));
        }
        if (d.declaredRoute) { checkDeclared(name, frame, d, world); }
        for (const FrameLog* log : { &h, &d })
        {
            for (const std::string& error : log->tracking) { fail(std::format("{} frame {}: {}", name, frame, error)); }
        }

        size_t handCalls = 0, declaredCalls = 0, engine = 0, from = 0;
        std::vector<char> isEngine(d.commands.size(), 0);
        for (const Command& c : h.commands) { handCalls += c.kind == Command::Kind::Barrier; }
        for (size_t i = 0; i < d.commands.size(); ++i)
        {
            const Command& c = d.commands[i];
            declaredCalls += c.kind == Command::Kind::Barrier;
            if (!isWork(c)) { continue; }
            // beginScenePass clears the scene color: the barriers on the scene's images right before it are the
            // engine's, typed by no route. (A memory barrier in the same gap, the copies' hand-over to the host, and any
            // barrier on another image are the demo's.)
            if (c.kind == Command::Kind::BeginRendering && c.colorLoad == VK_ATTACHMENT_LOAD_OP_CLEAR)
            {
                for (size_t j = from; j < i; ++j)
                {
                    const uint64_t image = id(d.commands[j].barrier.image);
                    const bool     scene = image == 9100 || image == 9102 || image == 9104 || image == 9106;   // runRoute's targets
                    if (!isLayer[j] && d.commands[j].kind == Command::Kind::Barrier && scene)
                    {
                        ++engine;
                        isEngine[j] = 1;
                    }
                }
            }
            from = i + 1;
        }
        const long typed = static_cast<long>(declaredCalls) - static_cast<long>(d.recorded.size()) - static_cast<long>(engine);
        if (engine != 0)
        {
            std::printf("frame %zu: hand %zu calls; declared %zu calls: %zu from the layer, %ld typed, %zu the engine's\n", frame,
                        handCalls, declaredCalls, d.recorded.size(), typed, engine);
        }
        else
        {
            std::printf("frame %zu: hand %zu calls; declared %zu calls: %zu from the layer, %ld typed\n", frame, handCalls,
                        declaredCalls, d.recorded.size(), typed);
        }

#if PF_TEST_STAGE >= 4
        // From section 10 every barrier of a declared frame is the layer's or the engine's: nothing is typed.
        if (d.declaredRoute && typed != 0) { fail(std::format("{} frame {}: {} typed barriers on the declared route", name, frame, typed)); }
#endif
        if (static_cast<int>(frame) == designated)
        {
            const auto hg = gaps(h.commands), dg = gaps(d.commands);
            for (size_t g = 0; g < hg.size() && g < dg.size(); ++g)
            {
                if (hg[g].barriers.empty() && dg[g].barriers.empty()) { continue; }
                std::printf("   gap before %s\n", hg[g].next ? describe(*hg[g].next, world).c_str() : "the end of the frame");
                for (size_t i : hg[g].barriers) { std::printf("      hand:     %s\n", describe(h.commands[i], world).c_str()); }
                for (size_t i : dg[g].barriers)
                {
                    std::printf("      declared: %s [%s]\n", describe(d.commands[i], world).c_str(),
                                isLayer[i] ? "layer" : isEngine[i] ? "engine" : "typed");
                }
            }
        }
        for (const std::string& line : h.hazards) { fail(std::format("{} (hand): {}", name, line)); }
        for (const std::string& line : d.hazards) { fail(std::format("{} (declared): {}", name, line)); }
    }
}

// ---------------------------------------------------------------- Life
struct LifeFixture
{
    std::unique_ptr<pf::demos::life::LifeDemo> demo = std::make_unique<pf::demos::life::LifeDemo>();
    std::array<pf::demos::life::LifeStatistics, 2> readbacks{};
    LifeWorld world;
    LifeFixture()
    {
        auto& d = *demo;
        d.m_vulkan = context();
        d.m_seedPipeline = handle<VkPipeline>(1201);
        d.m_stepPipeline = handle<VkPipeline>(1211);
        d.m_displayPipeline = handle<VkPipeline>(1221);
        d.m_pipelineLayout = handle<VkPipelineLayout>(1202);
        d.m_sets = { handle<VkDescriptorSet>(1203), handle<VkDescriptorSet>(1213) };
        d.m_cells[0].image = handle<VkImage>(1230);
        d.m_cells[1].image = handle<VkImage>(1231);
        d.m_statistics.buffer = handle<VkBuffer>(1204);
        for (uint32_t slot = 0; slot < 2; ++slot)
        {
            d.m_readback[slot] = { .buffer = handle<VkBuffer>(1206 + slot), .allocation = handle<VmaAllocation>(1208 + slot),
                                   .mapped = &readbacks[slot], .size = sizeof(readbacks[slot]) };
        }
        d.m_current = 0;
        d.m_settings.reseed = true;
        d.m_readbackPending.fill(false);
        d.TrackResources();   // the end of Setup
        world.demo = demo.get();
        world.scene = handle<VkImage>(9100);
        world.Add(id(d.m_cells[0].image), "m_cells[0]");
        world.Add(id(d.m_cells[1].image), "m_cells[1]");
        world.Add(id(d.m_statistics.buffer), "m_statistics");
        world.Add(id(d.m_readback[0].buffer), "m_readback[0]");
        world.Add(id(d.m_readback[1].buffer), "m_readback[1]");
        world.Add(id(world.scene), "targets.colorImage");
    }
    void Seed(Checker& c) const
    {
        for (const auto& [handle, name] : world.names) { c.states[handle] = {}; }
        c.states[id(demo->m_cells[0].image)].layout = GENERAL;
        c.states[id(demo->m_cells[1].image)].layout = GENERAL;
        c.states[id(world.scene)].layout = VK_IMAGE_LAYOUT_UNDEFINED;   // a new scene image: the first frame's I
    }
};

void lifeCase(const char* name, int frames, const std::function<void(pf::demos::life::LifeDemo&, int)>& settings,
              Route route = Route::Declared, int designated = -1)
{
    using pf::demos::life::LifeDemo;
    LifeFixture hand, declared;
    const auto hostReads = [](LifeDemo& d, int frame) {
        std::vector<uint64_t> reads;
        const uint32_t slot = static_cast<uint32_t>(frame % 2);
        if (d.m_readbackPending[slot]) { reads.push_back(id(d.m_readback[slot].buffer)); }
        return reads;
    };
    const auto handLogs = runRoute<LifeDemo>(*hand.demo, hand.world, Route::Hand, frames, settings, hostReads,
                                             [&](Checker& c) { hand.Seed(c); });
    const auto declaredLogs = runRoute<LifeDemo>(*declared.demo, declared.world, route, frames, settings, hostReads,
                                                 [&](Checker& c) { declared.Seed(c); });
    compare(name, hand.world, handLogs, declaredLogs, designated);
}

void lifeGroup()
{
    using pf::demos::life::LifeDemo;
    lifeCase("Life, 1 step", 4, [](LifeDemo& d, int) { d.m_settings.stepsPerFrame = 1; }, Route::Declared, 2);
    lifeCase("Life, 4 steps", 4, [](LifeDemo& d, int) { d.m_settings.stepsPerFrame = 4; });
    lifeCase("Life, 16 steps", 3, [](LifeDemo& d, int) { d.m_settings.stepsPerFrame = 16; });
    lifeCase("Life, 1 step, Reseed at 2", 4, [](LifeDemo& d, int frame) {
        d.m_settings.stepsPerFrame = 1;
        if (frame == 2) { d.m_settings.reseed = true; }
    });
    lifeCase("Life, paused from frame 2, Reseed at 3", 5, [](LifeDemo& d, int frame) {
        d.m_settings.stepsPerFrame = 1;
        d.m_settings.paused = frame >= 2;
        if (frame == 3) { d.m_settings.reseed = true; }
    });
    lifeCase("Life, hand then declared at frame 2", 5, [](LifeDemo& d, int) { d.m_settings.stepsPerFrame = 2; }, Route::HandThenDeclared);
    lifeCase("Life, declared then hand at frame 2", 5, [](LifeDemo& d, int) { d.m_settings.stepsPerFrame = 2; }, Route::DeclaredThenHand);
    groupsRun.emplace_back("Life");
}

#endif   // PF_TEST_STAGE >= 1

#if PF_TEST_STAGE >= 2

// ---------------------------------------------------------------- Particles' oracle
struct ParticleWorld : World
{
    pf::demos::particles::ParticlesDemo* demo = nullptr;
    VkImage color = VK_NULL_HANDLE, depth = VK_NULL_HANDLE;
    std::vector<Access> Accesses(const Command& command) const override
    {
        auto& d = *demo;
        const uint64_t particles = id(d.m_particles.buffer), dead = id(d.m_deadList.buffer), alive = id(d.m_aliveLists.buffer);
        const uint64_t counters = id(d.m_counters.buffer), indirect = id(d.m_indirect.buffer), items = id(d.m_sort.Items());
        std::vector<Access> out;
        switch (command.kind)
        {
        case Command::Kind::DispatchIndirect:
            out.push_back({ command.a, DI, ICR });
            [[fallthrough]];
        case Command::Kind::Dispatch:
            // The shaders' static use, read from the GLSL by hand; an atomic is a read and a write.
            if (command.pipeline == d.m_resetPipeline) { out.push_back({ counters, CS, SSW }); out.push_back({ dead, CS, SSW }); }
            if (command.pipeline == d.m_beginPipeline) { out.push_back({ counters, CS, SSR | SSW }); out.push_back({ indirect, CS, SSW }); }
            if (command.pipeline == d.m_emitPipeline)
            {
                out.push_back({ counters, CS, SSR | SSW }); out.push_back({ dead, CS, SSR });
                out.push_back({ particles, CS, SSW });       out.push_back({ alive, CS, SSW });
            }
            if (command.pipeline == d.m_simulatePipeline)
            {
                out.push_back({ counters, CS, SSR | SSW }); out.push_back({ dead, CS, SSW });
                out.push_back({ particles, CS, SSR | SSW }); out.push_back({ alive, CS, SSR | SSW });
            }
            if (command.pipeline == d.m_endPipeline) { out.push_back({ counters, CS, SSR }); out.push_back({ indirect, CS, SSW }); }
            if (command.pipeline == d.m_sort.m_pipeline)
            {
                out.push_back({ particles, CS, SSR }); out.push_back({ alive, CS, SSR | SSW });
                out.push_back({ counters, CS, SSR });  out.push_back({ items, CS, SSR | SSW });
            }
            break;
        case Command::Kind::Fill: out.push_back({ command.a, CLEAR, TW }); break;
        case Command::Kind::Copy:
            out.push_back({ command.a, COPY, TR });
            out.push_back({ Range(command.b, command.dstOffset), COPY, TW });
            break;
        case Command::Kind::CopyToImage:
            out.push_back({ command.a, COPY, TR });
            out.push_back({ command.b, COPY, TW, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL });
            break;
        case Command::Kind::BeginRendering:
            out.push_back({ views.at(command.colorView), CAO, command.colorLoad == VK_ATTACHMENT_LOAD_OP_LOAD ? CAR : CAW,
                            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, true });
            out.push_back({ views.at(command.depthView), EFT, command.depthLoad == VK_ATTACHMENT_LOAD_OP_LOAD ? DSAR : DSAW,
                            command.depthLayout, true });
            break;
        case Command::Kind::Draw:   // the ground, in the scene pass
            out.push_back({ views.at(command.colorView), CAO, CAW, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, true });
            out.push_back({ views.at(command.depthView), EFT | LFT, DSAR | DSAW, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, true });
            break;
        case Command::Kind::DrawIndirect:   // the particles
            out.push_back({ command.a, DI, ICR });
            out.push_back({ particles, VS, SSR });
            out.push_back({ alive, VS, SSR });
            if (command.pipeline == d.m_curvesPipeline) { out.push_back({ id(d.m_ramp.Image()), VS, SR, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }); }
            out.push_back({ views.at(command.colorView), CAO, CAR | CAW, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, true });
            out.push_back({ views.at(command.depthView), EFT | LFT, DSAR, VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL, true });
            out.push_back({ id(depth), FS, SR, VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL });   // the soft fragment shaders' static use
            break;
        case Command::Kind::EndRendering:
            // STORE and DONT_CARE both write; NONE does not. A resolve writes its target in COLOR_ATTACHMENT_OUTPUT,
            // depth included (Chapter 18). The 4x resolve's reads of the multisampled colour and depth are left out:
            // where they stand against the store operation is not modelled here, and those images are the engine's.
            if (command.colorStore != VK_ATTACHMENT_STORE_OP_NONE) { out.push_back({ views.at(command.colorView), CAO, CAW, VK_IMAGE_LAYOUT_UNDEFINED, true }); }
            if (command.depthStore != VK_ATTACHMENT_STORE_OP_NONE) { out.push_back({ views.at(command.depthView), LFT, DSAW, VK_IMAGE_LAYOUT_UNDEFINED, true }); }
            if (command.colorResolve) { out.push_back({ views.at(command.colorResolve), CAO, CAW, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, true }); }
            if (command.depthResolve) { out.push_back({ views.at(command.depthResolve), CAO, CAW, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, true }); }
            break;
        default: break;
        }
        return out;
    }
    std::vector<std::string> Passes(const Command& command) const override
    {
        auto& d = *demo;
        switch (command.kind)
        {
        case Command::Kind::DispatchIndirect:
        case Command::Kind::Dispatch:
            if (command.pipeline == d.m_resetPipeline) { return { "reset" }; }
            if (command.pipeline == d.m_beginPipeline) { return { "begin" }; }
            if (command.pipeline == d.m_emitPipeline) { return { "emit" }; }
            if (command.pipeline == d.m_simulatePipeline) { return { "simulate" }; }
            if (command.pipeline == d.m_endPipeline) { return { "end" }; }
            if (command.pipeline == d.m_sort.m_pipeline)
            {
                static const char* const sortPasses[] = { "sort: keys", "sort: block sort", "sort: global step", "sort: block merge",
                                                          "sort: write back" };
                if (command.pushPass < 5) { return { sortPasses[command.pushPass] }; }
                return {};   // an unknown pass word: no declared name is allowed, so the check fails
            }
            break;
        case Command::Kind::Copy:
            // Check order's buffer takes the alive list at offset 0 before the sort; every other copy is a copy out.
            if (command.a == id(d.m_aliveLists.buffer) && ranged.contains(command.b) && command.dstOffset == 0) { return { "list before the sort" }; }
            return { "copies out" };
        case Command::Kind::CopyToImage: return { "ramp copy" };
        case Command::Kind::DrawIndirect: return { "particles" };
        default: break;
        }
        return {};
    }
    std::set<uint64_t> TrackedHandles() const override
    {
        std::set<uint64_t> out;
        for (const auto& [handle, name] : names)
        {
            if (handle == id(color) || handle == id(depth) || handle == 9104 || handle == 9106 || ranged.contains(handle)) { continue; }
            out.insert(handle);
        }
        if (demo->m_orderCheck.buffer.buffer != VK_NULL_HANDLE) { out.insert(id(demo->m_orderCheck.buffer.buffer)); }
        return out;
    }
};

// ---------------------------------------------------------------- Particles
std::vector<std::byte> bigMapping(1u << 22);

struct ParticleFixture
{
    std::unique_ptr<pf::demos::particles::ParticlesDemo> demo = std::make_unique<pf::demos::particles::ParticlesDemo>();
    std::array<pf::shared::FrameData, 2> cameras{};
    std::array<pf::demos::particles::ParticleWindBlock, 2> winds{};
    std::array<pf::demos::particles::ParticleCounters, 2> counters{};
    std::array<pf::demos::particles::ParticleRampTable, 2> ramps{};
    ParticleWorld world;
    ParticleFixture(uint32_t pool)
    {
        using namespace pf::demos::particles;
        auto& d = *demo;
        d.m_vulkan = context();
        d.m_frameBindings.m_context = context();
        d.m_computeLayout = handle<VkPipelineLayout>(1501);
        d.m_groundLayout = handle<VkPipelineLayout>(1502);
        d.m_drawLayout = handle<VkPipelineLayout>(1503);
        d.m_curvesLayout = handle<VkPipelineLayout>(1504);
        d.m_resetPipeline = handle<VkPipeline>(1601);
        d.m_beginPipeline = handle<VkPipeline>(1602);
        d.m_emitPipeline = handle<VkPipeline>(1603);
        d.m_simulatePipeline = handle<VkPipeline>(1604);
        d.m_endPipeline = handle<VkPipeline>(1605);
        d.m_groundPipeline = handle<VkPipeline>(1606);
        d.m_drawPipelines = { handle<VkPipeline>(1607), handle<VkPipeline>(1608) };
        d.m_curvesPipeline = handle<VkPipeline>(1609);
        d.m_particles.buffer = handle<VkBuffer>(1701);
        d.m_deadList.buffer = handle<VkBuffer>(1702);
        d.m_aliveLists.buffer = handle<VkBuffer>(1703);
        d.m_counters.buffer = handle<VkBuffer>(1704);
        d.m_indirect.buffer = handle<VkBuffer>(1705);
        d.m_set = handle<VkDescriptorSet>(1505);
        for (uint32_t slot = 0; slot < 2; ++slot)
        {
            d.m_windSets[slot] = handle<VkDescriptorSet>(1506 + slot);
            d.m_frameBindings.m_sets[slot] = handle<VkDescriptorSet>(1508 + slot);
            d.m_frameBindings.m_buffers[slot] = { .buffer = handle<VkBuffer>(1510 + slot), .allocation = handle<VmaAllocation>(1512 + slot),
                                                  .mapped = &cameras[slot], .size = sizeof(cameras[slot]) };
            d.m_windBuffers[slot] = { .buffer = handle<VkBuffer>(1514 + slot), .allocation = handle<VmaAllocation>(1516 + slot),
                                      .mapped = &winds[slot], .size = sizeof(winds[slot]) };
            d.m_readback[slot] = { .buffer = handle<VkBuffer>(1518 + slot), .allocation = handle<VmaAllocation>(1520 + slot),
                                   .mapped = &counters[slot], .size = sizeof(counters[slot]) };
            d.m_ramp.m_staging[slot] = { .buffer = handle<VkBuffer>(1522 + slot), .allocation = handle<VmaAllocation>(1524 + slot),
                                         .mapped = &ramps[slot], .size = sizeof(ramps[slot]) };
        }
        d.m_ramp.m_vulkan = context();
        d.m_ramp.m_ramp.image = handle<VkImage>(1540);
        d.m_ramp.m_set = handle<VkDescriptorSet>(1541);
        d.m_sort.m_vulkan = context();
        d.m_sort.m_pipeline = handle<VkPipeline>(1610);
        d.m_sort.m_layout = handle<VkPipelineLayout>(1611);
        d.m_sort.m_set = handle<VkDescriptorSet>(1612);
        d.m_sort.m_items.buffer = handle<VkBuffer>(1706);
        d.m_sort.m_capacity = ParticlesDemo::PARTICLE_CAPACITY;
#if PF_TEST_STAGE >= 3
        d.m_sort.m_particles = d.m_particles.buffer;
        d.m_sort.m_aliveLists = d.m_aliveLists.buffer;
        d.m_sort.m_counters = d.m_counters.buffer;
#endif
        d.m_settings = ParticleSettings{};
        d.m_settings.maxParticles = static_cast<int>(pool);
        d.m_deltaTime = 1.0f / 60.0f;
        d.m_resetRequested = false;
        d.m_bake.copied = d.m_bake.generation;
        d.TrackResources();   // the end of Setup
        world.demo = demo.get();
        world.color = handle<VkImage>(9100);
        world.depth = handle<VkImage>(9102);
        world.views[handle<VkImageView>(9101)] = id(world.color);
        world.views[handle<VkImageView>(9103)] = id(world.depth);
        world.views[handle<VkImageView>(9105)] = 9104;
        world.views[handle<VkImageView>(9107)] = 9106;
        world.Add(9104, "the multisampled color");
        world.Add(9106, "the multisampled depth");
        world.Add(id(d.m_particles.buffer), "m_particles");
        world.Add(id(d.m_deadList.buffer), "m_deadList");
        world.Add(id(d.m_aliveLists.buffer), "m_aliveLists");
        world.Add(id(d.m_counters.buffer), "m_counters");
        world.Add(id(d.m_indirect.buffer), "m_indirect");
        world.Add(id(d.m_readback[0].buffer), "m_readback[0]");
        world.Add(id(d.m_readback[1].buffer), "m_readback[1]");
        world.Add(id(d.m_sort.Items()), "the sort's items");
        world.Add(id(d.m_ramp.Image()), "the ramp");
        world.Add(id(world.color), "targets.colorImage");
        world.Add(id(world.depth), "targets.depthImage");
        // Check order's buffer comes from the UploadFailure VMA stub: 20 + the creation count.
        for (unsigned n = 1; n < 8; ++n) { world.Add(20 + n, std::format("Check order's buffer #{}", n)); world.ranged[20 + n] = true; }
        calls.mappingOverride = bigMapping.data();
    }
    void Seed(Checker& c) const
    {
        for (const auto& [handle, name] : world.names) { c.states[handle] = {}; }
        c.states[id(demo->m_ramp.Image())].layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    }
};

void particleCase(const char* name, int frames, uint32_t pool,
                  const std::function<void(pf::demos::particles::ParticlesDemo&, int)>& settings,
                  Route route = Route::Declared, int designated = -1)
{
    using pf::demos::particles::ParticlesDemo;
    const auto hostReads = [](ParticlesDemo& d, int frame) {
        std::vector<uint64_t> reads;
        const uint32_t slot = static_cast<uint32_t>(frame % 2);
        if (d.m_readbackPending[slot]) { reads.push_back(id(d.m_readback[slot].buffer)); }
        if (d.m_orderCheck.pending && d.m_orderCheck.frameIndex == slot) { reads.push_back(id(d.m_orderCheck.buffer.buffer)); }
        return reads;
    };
    ParticleFixture hand(pool), declared(pool);
    calls.createdBuffers = 0;
    const auto handLogs = runRoute<ParticlesDemo>(*hand.demo, hand.world, Route::Hand, frames, settings, hostReads,
                                                  [&](Checker& c) { hand.Seed(c); });
    calls.createdBuffers = 0;
    const auto declaredLogs = runRoute<ParticlesDemo>(*declared.demo, declared.world, route, frames, settings, hostReads,
                                                      [&](Checker& c) { declared.Seed(c); });
    compare(name, hand.world, handLogs, declaredLogs, designated);
}

void particlesGroup()
{
    using pf::demos::particles::ParticlesDemo;
    particleCase("Particles, default fountain", 4, 1000, [](ParticlesDemo&, int) {}, Route::Declared, 2);
    particleCase("Particles, reset with 3 prewarm steps", 3, 1000, [](ParticlesDemo& d, int frame) {
        if (frame == 1) { d.m_resetRequested = true; d.m_settings.prewarmSeconds = 3.0f / 60.0f; }
    });
    msaa = true;
    particleCase("Particles, default at 4x", 3, 1000, [](ParticlesDemo&, int) {});
    msaa = false;
    groupsRun.emplace_back("Particles");
}

#endif   // PF_TEST_STAGE >= 2

#if PF_TEST_STAGE >= 3

void sortGroup()
{
    using pf::demos::particles::ParticlesDemo;
    particleCase("Particles, sort on, n 1,024", 3, 1000, [](ParticlesDemo& d, int) { d.m_settings.sortBackToFront = true; },
                 Route::Declared, 2);
    particleCase("Particles, sort on, n 4,096", 3, 4000, [](ParticlesDemo& d, int) {
        d.m_settings.sortBackToFront = true;
        d.m_countKnown = false;   // the bound is the whole pool: n = 4096
    });
    particleCase("Particles, sort on, Check order at frame 1", 4, 1000, [](ParticlesDemo& d, int frame) {
        d.m_settings.sortBackToFront = true;
        if (frame == 1) { d.m_orderCheck.requested = true; }
    });
    groupsRun.emplace_back("sort");
}

#endif   // PF_TEST_STAGE >= 3

#if PF_TEST_STAGE >= 4

void curvesGroup()
{
    using pf::demos::particles::ParticlesDemo;
    particleCase("Particles, curves look, an edit at frame 1", 4, 1000, [](ParticlesDemo& d, int frame) {
        d.m_settings.lookKind = pf::demos::particles::LOOK_CURVES;
        if (frame == 1) { ++d.m_bake.generation; }
    }, Route::Declared, 1);
    particleCase("Particles, fountain then curves, an edit at frame 1", 4, 1000, [](ParticlesDemo& d, int frame) {
        if (frame == 1) { d.m_settings.lookKind = pf::demos::particles::LOOK_CURVES; ++d.m_bake.generation; }
    });
    particleCase("Particles, sort on, hand then declared at frame 2", 4, 1000,
                 [](ParticlesDemo& d, int) { d.m_settings.sortBackToFront = true; }, Route::HandThenDeclared);
    particleCase("Particles, sort on, declared then hand at frame 2", 4, 1000,
                 [](ParticlesDemo& d, int) { d.m_settings.sortBackToFront = true; }, Route::DeclaredThenHand);
    groupsRun.emplace_back("curves");
}

#endif   // PF_TEST_STAGE >= 4

} // namespace spike

int main()
{
    using namespace spike;
    commandSpy = &spike::spy;
    try
    {
        toyGroup();
        groupsRun.emplace_back("toy");
#if PF_TEST_STAGE >= 1
        lifeGroup();
#else
        std::printf("\nSKIP: Life: PF_TEST_STAGE is below 1 (Chapter 57, section 4 raises it)\n");
#endif
#if PF_TEST_STAGE >= 2
        particlesGroup();
#else
        std::printf("SKIP: Particles: PF_TEST_STAGE is below 2 (Chapter 57, section 6 raises it)\n");
#endif
#if PF_TEST_STAGE >= 3
        sortGroup();
#else
        std::printf("SKIP: sort: PF_TEST_STAGE is below 3 (Chapter 57, section 9 raises it)\n");
#endif
#if PF_TEST_STAGE >= 4
        curvesGroup();
#else
        std::printf("SKIP: curves: PF_TEST_STAGE is below 4 (Chapter 57, section 10 raises it)\n");
#endif
    }
    catch (const std::exception& error)
    {
        std::printf("FAIL: %s\n", error.what());
        return 2;
    }
    if (!failures.empty())
    {
        std::printf("\nFAIL: %zu failures\n", failures.size());
        return 1;
    }
    std::string run;
    for (const std::string& group : groupsRun) { run += (run.empty() ? "" : ", ") + group; }
    std::printf("\nPASS: %s\n", run.c_str());
    return 0;
}
