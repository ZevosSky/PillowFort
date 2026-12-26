///========================================================
/// @author Gary Yang
/// @brief  The settings lesson's supplied test: what the rows pack, draw, type into and keep against your own
///         hand-written code (SettingsByHand.h), case by case; then the row tables' own rules
/// @copyright (C) Gary 2026
///========================================================

// The reader raises this as the lesson grows the code: 1 in section 3 (the float row and packing from it), 2 in
// section 5 (every kind, for the particles), 3 in section 6 (what a preset leaves alone), and 4 in Chapter 56 section 1
// (the grass's thirteen front settings become the world wind's rows). Code that names a type a section adds is compiled
// only from that stage.
// Not covered: Far highlight's tooltip (shown only when the pointer hovers the disabled slider in blades mode); no case hovers.
#define PF_TEST_STAGE 0   // raised in sections 3, 5 and 6 of the lesson, and in section 1 of Chapter 56

// 1 compares the rows with your copy, SettingsByHand.h. Chapter 56 section 1 changes these settings, so it retires the copy
// whole: from stage 4 this is 0, the file is gone from TutorialSettingRowsTests' files in premake5.lua, and the test still
// runs for a reader at an earlier stage, where the copy is still there.
#define PF_TEST_COPY (PF_TEST_STAGE < 4)

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

#if defined(_WIN32) && defined(_DEBUG)
#include <crtdbg.h>
#endif

// ParticlesDemo's m_settings is private: the test reads and writes it, so only this header sees private as public. This
// works because the test uses no private member that the engine defines out of line: MSVC mangles a member's access into
// its name, so a call to a private member function, to a private virtual override through the vtable this file emits, or to
// a private static data member would not link against the engine, which is built without the define.
#define private public
#include "PillowFort/Demos/Particles/ParticlesDemo.h"
#undef private

#include "PillowFort/DebugPanels/DemoPanel.h"
#include "PillowFort/Demos/Grass/GrassDemo.h"
#include "PillowFort/Demos/Grass/GrassField.h"

using namespace pf::demos::grass;
using namespace pf::demos::particles;

namespace {

// ---------------------------------------------------------------------------------------------------------------
// Reporting: PASS and FAIL lines, and the totals
// ---------------------------------------------------------------------------------------------------------------
int g_checks = 0;
int g_fails = 0;

void passLine(const std::string& name) { std::printf("PASS: %s\n", name.c_str()); }
void failLine(const std::string& name, const std::string& detail)
{
    std::printf("FAIL: %s: %s\n", name.c_str(), detail.c_str());
    ++g_fails;
}

// One check.
void check(bool ok, const std::string& name, const std::string& detail = std::string())
{
    ++g_checks;
    if (ok) { passLine(name); }
    else { failLine(name, detail); }
}

// Many cases of one kind: one PASS line when all pass, one FAIL line for each case that does not (the first dozen).
struct Group
{
    explicit Group(std::string groupName) : name(std::move(groupName)) {}
    std::string name;
    int cases = 0;
    int failed = 0;

    void Case(bool ok, const std::string& caseName, const std::string& detail)
    {
        ++cases;
        ++g_checks;
        if (ok) { return; }
        ++failed;
        ++g_fails;
        if (failed <= 12) { std::printf("FAIL: %s: %s: %s\n", name.c_str(), caseName.c_str(), detail.c_str()); }
    }
    void Finish()
    {
        if (cases == 0)
        {
            ++g_checks;
            ++g_fails;
            std::printf("FAIL: %s: no cases ran\n", name.c_str());
        }
        else if (failed == 0) { std::printf("PASS: %s (%d cases)\n", name.c_str(), cases); }
        else if (failed > 12) { std::printf("FAIL: %s: and %d more of %d cases\n", name.c_str(), failed - 12, cases); }
    }
};

uint32_t bitsOf(float value)
{
    uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof bits);
    return bits;
}

std::string fmtFloat(float value)
{
    char text[48];
    std::snprintf(text, sizeof(text), "0x%08x (%.9g)", bitsOf(value), static_cast<double>(value));
    return text;
}

// ---------------------------------------------------------------------------------------------------------------
// ImGui, headless: no backend, no GPU; the font atlas is serviced by hand
// ---------------------------------------------------------------------------------------------------------------
#if PF_TEST_COPY
struct DrawCommand
{
    unsigned elements;
    ImVec4 clip;
    uint64_t texture;
    unsigned vertexOffset;
    unsigned indexOffset;
};

// What a window's draw list held after the last frame, copied out.
struct DrawListCopy
{
    std::vector<ImDrawVert> vertices;
    std::vector<ImDrawIdx> indices;
    std::vector<DrawCommand> commands;
};
#endif

class Headless
{
public:
    Headless()
    {
        m_context = ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures | ImGuiBackendFlags_RendererHasVtxOffset;
        io.DisplaySize = ImVec2(1000, 7000);
        io.DisplayFramebufferScale = ImVec2(1, 1);
        io.DeltaTime = 1.0f / 60.0f;
        io.Fonts->AddFontDefault();
    }
    ~Headless()
    {
        for (ImTextureData* texture : ImGui::GetPlatformIO().Textures)
        {
            texture->SetTexID(ImTextureID_Invalid);
            texture->SetStatus(ImTextureStatus_Destroyed);
        }
        ImGui::GetIO().BackendFlags &= ~(ImGuiBackendFlags_RendererHasTextures | ImGuiBackendFlags_RendererHasVtxOffset);
        ImGui::DestroyContext(m_context);
    }
    Headless(const Headless&) = delete;
    Headless& operator=(const Headless&) = delete;

    // One frame: one fixed window, the same name, position and size every time, no scrolling, then `body` inside it.
    void Frame(const std::function<void()>& body)
    {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(900, 6900), ImGuiCond_Always);
        const ImGuiWindowFlags flags = ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove
            | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoDocking;
        if (ImGui::Begin("Dump", nullptr, flags)) { body(); }
        ImGui::End();
        ImGui::Render();
        if (ImDrawData* data = ImGui::GetDrawData(); data != nullptr && data->Textures != nullptr)
        {
            for (ImTextureData* texture : *data->Textures)
            {
                switch (texture->Status)
                {
                case ImTextureStatus_WantCreate:
                    texture->SetTexID(m_nextTexture++);
                    texture->SetStatus(ImTextureStatus_OK);
                    break;
                case ImTextureStatus_WantUpdates:
                    texture->SetStatus(ImTextureStatus_OK);
                    break;
                case ImTextureStatus_WantDestroy:
                    texture->SetTexID(ImTextureID_Invalid);
                    texture->SetStatus(ImTextureStatus_Destroyed);
                    break;
                default:
                    break;
                }
            }
        }
    }

#if PF_TEST_COPY
    // The window's draw list as the last Frame left it.
    DrawListCopy Snapshot() const
    {
        const ImDrawList* list = ImGui::FindWindowByName("Dump")->DrawList;
        DrawListCopy copy;
        copy.vertices.assign(list->VtxBuffer.Data, list->VtxBuffer.Data + list->VtxBuffer.Size);
        copy.indices.assign(list->IdxBuffer.Data, list->IdxBuffer.Data + list->IdxBuffer.Size);
        for (const ImDrawCmd& command : list->CmdBuffer)
        {
            copy.commands.push_back({ command.ElemCount, command.ClipRect, static_cast<uint64_t>(command.GetTexID()),
                                      command.VtxOffset, command.IdxOffset });
        }
        return copy;
    }
#endif

private:
    ImGuiContext* m_context = nullptr;
    ImTextureID m_nextTexture = 1;
};

// The colour editors' display and data type, as the person's options set them: float or 8-bit, then RGB or HSV.
void setColourOptions(ImGuiColorEditFlags display, ImGuiColorEditFlags data = ImGuiColorEditFlags_Float)
{
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigColorEditFlags = (io.ConfigColorEditFlags & ~(ImGuiColorEditFlags_DataTypeMask_ | ImGuiColorEditFlags_DisplayMask_))
        | data | display;
}

void openHeaders(const std::vector<const char*>& names)
{
    for (const char* name : names) { ImGui::GetStateStorage()->SetInt(ImGui::GetID(name), 1); }
}

// ---------------------------------------------------------------------------------------------------------------
// Finding a widget by its id, and pressing or typing into it, in a fresh context
// ---------------------------------------------------------------------------------------------------------------
using IdStep = std::variant<std::string, int>;
using IdPath = std::vector<IdStep>;

// A widget's id as the window computes it: under the ids the editors push, the label's "###" id; a colour editor's channel
// is one level further in, under the id its editor pushes.
ImGuiID widgetId(const IdPath& path, const std::string& label, const char* inner = nullptr)
{
    for (const IdStep& step : path)
    {
        if (const std::string* text = std::get_if<std::string>(&step)) { ImGui::PushID(text->c_str()); }
        else { ImGui::PushID(std::get<int>(step)); }
    }
    const std::string full = "###" + label;
    ImGuiID id = 0;
    if (inner != nullptr)
    {
        ImGui::PushID(full.c_str());
        id = ImGui::GetID(inner);
        ImGui::PopID();
    }
    else
    {
        id = ImGui::GetID(full.c_str());
    }
    for (size_t index = 0; index < path.size(); ++index) { ImGui::PopID(); }
    return id;
}

struct Probe
{
    Headless imgui;
    std::function<bool()> draw;
    std::vector<const char*> open;
    std::function<ImGuiID()> findId;
    bool returned = false;
    ImGuiID id = 0;

    void Frame()
    {
        imgui.Frame([this] {
            openHeaders(open);
            id = findId();
            returned = draw() || returned;
        });
    }

    // Two frames to settle, then the keyboard's own activation, which opens a text box on a slider and presses a checkbox.
    void Activate(bool preferInput)
    {
        Frame();
        Frame();
        returned = false;
        ImGui::ActivateItemByID(id);
        if (preferInput) { GImGui->NavNextActivateFlags = ImGuiActivateFlags_PreferInput; }
    }

    // True when the text box opened and the text was typed and accepted.
    bool Type(const std::string& text)
    {
        Activate(true);
        for (int frame = 0; frame < 3 && GImGui->TempInputId != id; ++frame) { Frame(); }
        if (id == 0 || GImGui->TempInputId != id) { return false; }
        ImGuiIO& io = ImGui::GetIO();
        io.AddInputCharactersUTF8(text.c_str());
        Frame();
        Frame();
        io.AddKeyEvent(ImGuiKey_Enter, true);
        Frame();
        io.AddKeyEvent(ImGuiKey_Enter, false);
        for (int frame = 0; frame < 10 && GImGui->TempInputId == id; ++frame) { Frame(); }
        Frame();
        return true;
    }
};

const char* const COLOUR_INNER[4] = { "##X", "##Y", "##Z", "##W" };

// ---------------------------------------------------------------------------------------------------------------
// The grass's wind settings as this test names them: the one list stage 1 and your copy's checks both read. A chapter that
// moves these settings wraps their entries in `#if PF_TEST_STAGE < N`: one edit in this list, and earlier stages keep working.
// ---------------------------------------------------------------------------------------------------------------
struct GrassWind
{
    const char* name;
    float GrassSettings::* member;
    float GrassParameters::* field;
    WindRange range;     // the range constant Chapter 53 names, which your copy and the rows both use
    const char* label;   // the slider's label
    const char* node;    // the tree node that draws it
};

#define PF_GW(NODE, M, RANGE, LABEL) { #M, &GrassSettings::M, &GrassParameters::M, RANGE, LABEL, NODE }
const auto GRASS_WIND = std::to_array<GrassWind>({
#if PF_TEST_STAGE < 4
    PF_GW("Gusts", frontSpeed, FRONT_SPEED_RANGE, "Front speed (x wind)"),
    PF_GW("Gusts", gustSpacing, GUST_SPACING_RANGE, "Gust spacing (m)"),
    PF_GW("Gusts", gustJitter, GUST_JITTER_RANGE, "Gust jitter (spacings)"),
    PF_GW("Gusts", gustCrestLength, GUST_CREST_LENGTH_RANGE, "Gust crest length (m)"),
    PF_GW("Gusts", gustCrestBend, GUST_CREST_BEND_RANGE, "Gust crest bend (spacings)"),
    PF_GW("Gusts", gustOccupancy, GUST_OCCUPANCY_RANGE, "Gust occupancy"),
    PF_GW("Gusts", gustLengthMin, GUST_LENGTH_RANGE, "Gust length min (m)"),
    PF_GW("Gusts", gustLengthMax, GUST_LENGTH_RANGE, "Gust length max (m)"),
    PF_GW("Gusts", frontSizeFloor, FRONT_SIZE_FLOOR_RANGE, "Front size floor"),
    PF_GW("Gusts", swellWeight, SWELL_WEIGHT_RANGE, "Swell weight"),
    PF_GW("Ripples", rippleStrength, RIPPLE_STRENGTH_RANGE, "Ripple strength (x gust lean)"),
    PF_GW("Ripples", rippleSpacing, RIPPLE_SPACING_RANGE, "Ripple spacing (m)"),
    PF_GW("Ripples", rippleJitter, RIPPLE_JITTER_RANGE, "Ripple jitter (spacings)"),
    PF_GW("Ripples", rippleOccupancy, RIPPLE_OCCUPANCY_RANGE, "Ripple occupancy"),
    PF_GW("Ripples", rippleBaseline, RIPPLE_BASELINE_RANGE, "Ripple baseline"),
#else
    // Chapter 56 section 1: the thirteen fronts are the world wind's rows now (stage 4 checks those); two settings stay.
    PF_GW("Answer", swellWeight, SWELL_WEIGHT_RANGE, "Swell weight"),
    PF_GW("Answer", rippleStrength, RIPPLE_STRENGTH_RANGE, "Ripple strength (x gust lean)"),
#endif
    PF_GW("Spring", springFrequency, SPRING_FREQUENCY_RANGE, "Spring frequency (Hz)"),
    PF_GW("Spring", springDamping, SPRING_DAMPING_RANGE, "Spring damping (ratio)"),
    PF_GW("Spring", springSpread, SPRING_SPREAD_RANGE, "Spring spread"),
    PF_GW("Spring", tipLag, TIP_LAG_RANGE, "Tip lag (s)"),
    PF_GW("Lean", steadyLean, STEADY_LEAN_RANGE, "Steady lean (rad)"),
    PF_GW("Lean", gustLean, GUST_LEAN_RANGE, "Gust lean (rad)"),
    PF_GW("Lean", dragKnee, DRAG_KNEE_RANGE, "Drag knee (m/s)"),
    PF_GW("Lean", leanLimit, LEAN_LIMIT_RANGE, "Lean limit (rad)"),
    PF_GW("Lean", impostorLean, IMPOSTOR_LEAN_RANGE, "Impostor lean (x tip lean)"),
    PF_GW("Blades", bladeLagSpread, BLADE_LAG_SPREAD_RANGE, "Blade lag spread (s)"),
    PF_GW("Blades", bladeFlutter, BLADE_FLUTTER_RANGE, "Blade flutter (rad)"),
    PF_GW("Blades", crosswindShrink, CROSSWIND_SHRINK_RANGE, "Crosswind shrink"),
    PF_GW("Blades", swingStraighten, SWING_STRAIGHTEN_RANGE, "Straighten in a swing"),
    PF_GW("Wind shading", gustBrightness, GUST_BRIGHTNESS_RANGE, "Gust brightness"),
    PF_GW("Wind shading", layLight, LAY_LIGHT_RANGE, "Lay light"),
    PF_GW("Wind shading", rootRoughness, ROOT_ROUGHNESS_RANGE, "Root roughness (x tip)"),
    PF_GW("Wind shading", farHighlight, FAR_HIGHLIGHT_RANGE, "Far highlight (Legacy fade)"),
});
#undef PF_GW

#if PF_TEST_STAGE >= 1
// ---------------------------------------------------------------------------------------------------------------
// Stage 1 (section 3): the float row, the grass table
// ---------------------------------------------------------------------------------------------------------------
// Test structs: `a` is the float stage 1 uses; `b`, `i`, `k`, `t`, `c` and the block's `b` are used from stage 2, where the
// other kinds arrive.
struct TestSettings
{
    float a = 0.0f;
    float b = 0.0f;
    int i = 0;
    int k = 0;
    bool t = false;
    float c[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
};

struct TestBlock
{
    float a = 0.0f;
    float b = 0.0f;
};

// A table's groups are its own enum, the third parameter of its rows: the test tables have this one.
enum TestGroup : int { TG_FLOATS, TG_INT, TG_TOGGLE, TG_COLOR, TG_EDITOR, TG_FREE, TG_COMBO };

using TestRow = pf::debug_panels::SettingRow<TestSettings, TestBlock, TestGroup>;

// Each rule alone: a row needs a member (from section 5: exactly one kind), a float row's decimals 0 to 3 (so each row that
// is not about decimals sets them), a name, a label and a range with min at most max. ROW_NO_MEMBER leaves its decimals
// unset, so from section 5 only the kinds rule refuses it; ROW_NO_MEMBER_DECIMALS is the row for section 3, where the member
// rule stands alone.
constexpr std::array<TestRow, 1> ROW_NO_MEMBER = { { { .name = "a", .label = "A" } } };
constexpr std::array<TestRow, 1> ROW_NO_MEMBER_DECIMALS = { { { .name = "a", .decimals = 2, .label = "A" } } };
constexpr std::array<TestRow, 1> ROW_DECIMALS_FOUR = { { { .name = "a", .member = &TestSettings::a, .decimals = 4, .label = "L" } } };
constexpr std::array<TestRow, 1> ROW_DECIMALS_NEGATIVE = { { { .name = "a", .member = &TestSettings::a, .decimals = -2, .label = "L" } } };
constexpr std::array<TestRow, 1> ROW_DECIMALS_UNSET = { { { .name = "a", .member = &TestSettings::a, .label = "L" } } };
constexpr std::array<TestRow, 1> ROW_NO_NAME = { { { .name = nullptr, .member = &TestSettings::a, .decimals = 2, .label = "L" } } };
constexpr std::array<TestRow, 1> ROW_INVERTED_RANGE = { { { .name = "a", .member = &TestSettings::a, .range = { 1.0f, 0.0f }, .decimals = 2, .label = "L" } } };
constexpr std::array<TestRow, 1> ROW_NO_LABEL = { { { .name = "a", .member = &TestSettings::a, .decimals = 2 } } };
constexpr std::array<TestRow, 1> ROW_DECIMALS_ZERO = { { { .name = "a", .member = &TestSettings::a, .decimals = 0, .label = "L" } } };
constexpr std::array<TestRow, 1> ROW_DECIMALS_THREE = { { { .name = "a", .member = &TestSettings::a, .decimals = 3, .label = "L" } } };
static_assert(!pf::debug_panels::settingRowsValid(ROW_NO_MEMBER), "a row with no member must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_NO_MEMBER_DECIMALS), "a row with no member, even with decimals, must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_DECIMALS_FOUR), "a row with decimals 4 must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_DECIMALS_NEGATIVE), "a row with negative decimals must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_DECIMALS_UNSET), "a float row that leaves its decimals unset must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_NO_NAME), "a row with no name must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_INVERTED_RANGE), "a row with min above max must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_NO_LABEL), "a drawn row with no label must not be valid");
static_assert(pf::debug_panels::settingRowsValid(ROW_DECIMALS_ZERO), "a row with decimals 0 must be valid");
static_assert(pf::debug_panels::settingRowsValid(ROW_DECIMALS_THREE), "a row with decimals 3 must be valid");

// The index of the first row settingRowsValid refuses, or -1 when it accepts the table.
template <class Settings, class Block, class Where, std::size_t Count>
constexpr int firstInvalidRow(const std::array<pf::debug_panels::SettingRow<Settings, Block, Where>, Count>& rows)
{
    for (std::size_t index = 0; index < Count; ++index)
    {
        const std::array<pf::debug_panels::SettingRow<Settings, Block, Where>, 1> alone = { { rows[index] } };
        if (!pf::debug_panels::settingRowsValid(alone)) { return static_cast<int>(index); }
    }
    return -1;
}

// What a member or field pointer of a row is, by the name of the table row it points at.
std::string nameOfMember(float GrassSettings::* pointer)
{
    if (pointer == nullptr) { return "null"; }
    for (const GrassWind& entry : GRASS_WIND)
    {
        if (entry.member == pointer) { return std::string("GrassSettings::") + entry.name; }
    }
    return "not one of the table's rows";
}

std::string nameOfField(float GrassParameters::* pointer)
{
    if (pointer == nullptr) { return "null"; }
    for (const GrassWind& entry : GRASS_WIND)
    {
        if (entry.field == pointer) { return std::string("GrassParameters::") + entry.name; }
    }
    return "not one of the table's rows";
}

void checkStage1()
{
    // A runtime copy: the header's static_assert already refuses a bad table, and this check prints which row, should a
    // reader remove that assert while working.
    const auto rows = WIND_RESPONSE_SETTINGS;
    const int refused = firstInvalidRow(rows);
    check(refused == -1, "the grass table is valid",
          "settingRowsValid refuses row " + std::to_string(refused) + (refused >= 0 && static_cast<size_t>(refused) < rows.size()
              ? std::string(" (") + (rows[static_cast<size_t>(refused)].name != nullptr ? rows[static_cast<size_t>(refused)].name : "no name") + ")"
              : std::string()));
    // A wind member added after farHighlight moves the member that follows it.
    check(offsetof(GrassSettings, thicken) == offsetof(GrassSettings, farHighlight) + sizeof(float),
          "no member between farHighlight and thicken", "a new member sits between them: does it need a row?");
    check(rows.size() == GRASS_WIND.size(), "the grass table has a row for each of GRASS_WIND's " + std::to_string(GRASS_WIND.size()),
          "the table has " + std::to_string(rows.size()) + " rows");

    // Each expected name once, and at its place.
    Group names("grass rows: each name of GRASS_WIND once, in order");
    bool everyNameOnce = true;
    for (size_t wanted = 0; wanted < GRASS_WIND.size(); ++wanted)
    {
        int count = 0;
        size_t at = 0;
        for (size_t index = 0; index < rows.size(); ++index)
        {
            if (rows[index].name != nullptr && std::string(rows[index].name) == GRASS_WIND[wanted].name) { ++count; at = index; }
        }
        std::string detail;
        if (count == 0) { detail = "missing"; }
        else if (count > 1) { detail = "appears " + std::to_string(count) + " times"; }
        else if (at != wanted) { detail = "at row " + std::to_string(at) + ", wanted " + std::to_string(wanted); }
        everyNameOnce = everyNameOnce && count == 1;
        names.Case(detail.empty(), std::string("row ") + GRASS_WIND[wanted].name, detail);
    }
    names.Finish();
    if (!everyNameOnce) { return; }   // the member and field comparison below would only cascade

    Group group("grass rows: each row's member and field");
    for (const GrassWind& expected : GRASS_WIND)
    {
        size_t at = 0;
        for (size_t index = 0; index < rows.size(); ++index)
        {
            if (std::string(rows[index].name) == expected.name) { at = index; }
        }
        const WindResponseSetting& row = rows[at];
        std::string detail;
        if (row.member != expected.member)
        {
            detail = "its member is " + nameOfMember(row.member) + ", wanted GrassSettings::" + expected.name;
        }
        else if (row.field != expected.field)
        {
            detail = "its field is " + nameOfField(row.field) + ", wanted GrassParameters::" + expected.name;
            for (size_t other = 0; other < rows.size(); ++other)
            {
                if (other != at && rows[other].field == row.field)
                {
                    detail += "; row " + std::to_string(other) + " (" + rows[other].name + ") also writes it";
                }
            }
        }
        group.Case(detail.empty(), std::string("row ") + expected.name, detail);
    }
    group.Finish();
}
#endif

#if PF_TEST_STAGE >= 2
// ---------------------------------------------------------------------------------------------------------------
// Stage 2 (section 5): every kind, for the particles
// ---------------------------------------------------------------------------------------------------------------
const char* const TEST_ITEMS[] = { "one", "two" };
void testEditor(TestSettings& settings) { settings.b = 9.0f; }

constexpr std::array<TestRow, 1> ROW_TWO_KINDS = { { { .name = "a", .member = &TestSettings::a, .decimals = 2, .label = "L", .toggle = &TestSettings::t } } };
constexpr std::array<TestRow, 1> ROW_INTEGER_AND_COLOUR = { { { .name = "i", .label = "L", .integer = &TestSettings::i, .color = &TestSettings::c } } };
constexpr std::array<TestRow, 1> ROW_ITEMS_WITHOUT_INTEGER = { { { .name = "a", .member = &TestSettings::a, .decimals = 2, .label = "L", .items = TEST_ITEMS, .itemCount = 2 } } };
constexpr std::array<TestRow, 1> ROW_HOLDS_ON_TOGGLE = { { { .name = "t", .label = "L", .flags = pf::debug_panels::SETTING_HOLDS, .toggle = &TestSettings::t } } };
constexpr std::array<TestRow, 1> ROW_HOLDS_ON_COLOUR = { { { .name = "c", .label = "L", .flags = pf::debug_panels::SETTING_HOLDS, .color = &TestSettings::c } } };
constexpr std::array<TestRow, 1> ROW_HOLDS_ON_EDITOR = { { { .name = "e", .flags = pf::debug_panels::SETTING_HOLDS, .editor = &testEditor } } };
constexpr std::array<TestRow, 1> ROW_LOGARITHMIC_COMBO = { { { .name = "i", .label = "L", .flags = pf::debug_panels::SETTING_LOGARITHMIC, .integer = &TestSettings::i,
                                                                .items = TEST_ITEMS, .itemCount = 2 } } };
// The same rules from the other side, so a rule typed to fit one example fails: HOLDS on a combo, LOGARITHMIC on a toggle.
constexpr std::array<TestRow, 1> ROW_HOLDS_ON_COMBO = { { { .name = "i", .label = "L", .flags = pf::debug_panels::SETTING_HOLDS, .integer = &TestSettings::i,
                                                             .items = TEST_ITEMS, .itemCount = 2 } } };
constexpr std::array<TestRow, 1> ROW_LOGARITHMIC_ON_TOGGLE = { { { .name = "t", .label = "L", .flags = pf::debug_panels::SETTING_LOGARITHMIC, .toggle = &TestSettings::t } } };
static_assert(!pf::debug_panels::settingRowsValid(ROW_TWO_KINDS), "two kinds set must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_INTEGER_AND_COLOUR), "an integer and a colour must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_HOLDS_ON_COMBO), "SETTING_HOLDS on a combo must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_LOGARITHMIC_ON_TOGGLE), "SETTING_LOGARITHMIC on a toggle must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_ITEMS_WITHOUT_INTEGER), "items without integer must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_HOLDS_ON_TOGGLE), "SETTING_HOLDS on a toggle must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_HOLDS_ON_COLOUR), "SETTING_HOLDS on a colour must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_HOLDS_ON_EDITOR), "SETTING_HOLDS on an editor must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_LOGARITHMIC_COMBO), "SETTING_LOGARITHMIC on a combo must not be valid");

// The rest of section 5's rules, each alone: a field only with a member, and items need a count.
constexpr std::array<TestRow, 1> ROW_FIELD_ON_INTEGER = { { { .name = "i", .field = &TestBlock::a, .label = "L", .integer = &TestSettings::i } } };
constexpr std::array<TestRow, 1> ROW_ITEMS_NO_COUNT = { { { .name = "i", .label = "L", .integer = &TestSettings::i, .items = TEST_ITEMS, .itemCount = 0 } } };
static_assert(!pf::debug_panels::settingRowsValid(ROW_FIELD_ON_INTEGER), "a field on an integer row must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_ITEMS_NO_COUNT), "items with itemCount 0 must not be valid");

// An int slider's ends are whole numbers: either end alone fails.
constexpr std::array<TestRow, 1> ROW_FRACTIONAL_INT_RANGE = { { { .name = "i", .range = { 0.5f, 10.0f }, .label = "L",
                                                                   .integer = &TestSettings::i } } };
constexpr std::array<TestRow, 1> ROW_FRACTIONAL_INT_MAX = { { { .name = "i", .range = { 0.0f, 10.5f }, .label = "L",
                                                                 .integer = &TestSettings::i } } };
static_assert(!pf::debug_panels::settingRowsValid(ROW_FRACTIONAL_INT_RANGE), "an int slider with a fractional minimum must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_FRACTIONAL_INT_MAX), "an int slider with a fractional maximum must not be valid");

// What a row that is not a slider, or an int slider, would carry and drop silently: decimals, a range, and (an editor) a
// label. Each alone.
constexpr std::array<TestRow, 1> ROW_DECIMALS_ON_TOGGLE = { { { .name = "t", .decimals = 2, .label = "L", .toggle = &TestSettings::t } } };
constexpr std::array<TestRow, 1> ROW_DECIMALS_ON_INT_SLIDER = { { { .name = "i", .range = { 0.0f, 10.0f }, .decimals = 2, .label = "L",
                                                                     .integer = &TestSettings::i } } };
constexpr std::array<TestRow, 1> ROW_RANGE_ON_TOGGLE = { { { .name = "t", .range = { 0.0f, 1.0f }, .label = "L", .toggle = &TestSettings::t } } };
constexpr std::array<TestRow, 1> ROW_RANGE_ON_COMBO = { { { .name = "i", .range = { 0.0f, 1.0f }, .label = "L", .integer = &TestSettings::i,
                                                             .items = TEST_ITEMS, .itemCount = 2 } } };
constexpr std::array<TestRow, 1> ROW_LABEL_ON_EDITOR = { { { .name = "e", .label = "L", .editor = &testEditor } } };
static_assert(!pf::debug_panels::settingRowsValid(ROW_DECIMALS_ON_TOGGLE), "decimals on a toggle must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_DECIMALS_ON_INT_SLIDER), "decimals on an int slider must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_RANGE_ON_TOGGLE), "a range on a toggle must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_RANGE_ON_COMBO), "a range on a combo must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_LABEL_ON_EDITOR), "a label on an editor must not be valid");

// A second example for each rule that had one, and the label rule on the other kinds.
constexpr std::array<TestRow, 1> ROW_TOGGLE_NO_LABEL = { { { .name = "t", .toggle = &TestSettings::t } } };
constexpr std::array<TestRow, 1> ROW_COMBO_NO_LABEL = { { { .name = "i", .integer = &TestSettings::i, .items = TEST_ITEMS, .itemCount = 2 } } };
constexpr std::array<TestRow, 1> ROW_COLOUR_NO_LABEL = { { { .name = "c", .color = &TestSettings::c } } };
constexpr std::array<TestRow, 1> ROW_FIELD_ON_TOGGLE = { { { .name = "t", .field = &TestBlock::a, .label = "L", .toggle = &TestSettings::t } } };
constexpr std::array<TestRow, 1> ROW_ITEMS_NEGATIVE_COUNT = { { { .name = "i", .label = "L", .integer = &TestSettings::i, .items = TEST_ITEMS, .itemCount = -1 } } };
constexpr std::array<TestRow, 1> ROW_COUNT_WITHOUT_ITEMS = { { { .name = "i", .label = "L", .integer = &TestSettings::i, .itemCount = 2 } } };
constexpr std::array<TestRow, 1> ROW_INVERTED_INT_RANGE = { { { .name = "i", .range = { 10.0f, 0.0f }, .label = "L", .integer = &TestSettings::i } } };
constexpr std::array<TestRow, 1> ROW_DECIMALS_ON_COMBO = { { { .name = "i", .decimals = 2, .label = "L", .integer = &TestSettings::i,
                                                                .items = TEST_ITEMS, .itemCount = 2 } } };
constexpr std::array<TestRow, 1> ROW_DECIMALS_ON_COLOUR = { { { .name = "c", .decimals = 2, .label = "L", .color = &TestSettings::c } } };
constexpr std::array<TestRow, 1> ROW_RANGE_ON_COLOUR = { { { .name = "c", .range = { 0.0f, 1.0f }, .label = "L", .color = &TestSettings::c } } };
constexpr std::array<TestRow, 1> ROW_NO_NAME_TOGGLE = { { { .name = nullptr, .label = "L", .toggle = &TestSettings::t } } };
static_assert(!pf::debug_panels::settingRowsValid(ROW_TOGGLE_NO_LABEL), "a toggle with no label must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_COMBO_NO_LABEL), "a combo with no label must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_COLOUR_NO_LABEL), "a colour with no label must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_FIELD_ON_TOGGLE), "a field on a toggle must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_ITEMS_NEGATIVE_COUNT), "items with a negative count must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_COUNT_WITHOUT_ITEMS), "a count without items must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_INVERTED_INT_RANGE), "an int slider with min above max must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_DECIMALS_ON_COMBO), "decimals on a combo must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_DECIMALS_ON_COLOUR), "decimals on a colour must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_RANGE_ON_COLOUR), "a range on a colour must not be valid");
static_assert(!pf::debug_panels::settingRowsValid(ROW_NO_NAME_TOGGLE), "a toggle with no name must not be valid");

// Each ParticleSettings member the table must draw, by its own name and the member that holds it.
struct ParticleName
{
    const char* name;
    float ParticleSettings::* floatMember;
    int ParticleSettings::* intMember;
    bool ParticleSettings::* toggleMember;
    float (ParticleSettings::* colourMember)[4];
    bool editor;
};

#define PF_PF(M) { #M, &ParticleSettings::M, nullptr, nullptr, nullptr, false }
#define PF_PI(M) { #M, nullptr, &ParticleSettings::M, nullptr, nullptr, false }
#define PF_PB(M) { #M, nullptr, nullptr, &ParticleSettings::M, nullptr, false }
#define PF_PC(M) { #M, nullptr, nullptr, nullptr, &ParticleSettings::M, false }
// sizeof(ParticleSettings) and sizeof(EmissionSettings) when the members below were listed.
constexpr size_t PARTICLE_SETTINGS_SIZE = 524;
constexpr size_t EMISSION_SETTINGS_SIZE = 40;

const auto PARTICLE_NAMES = std::to_array<ParticleName>({
    PF_PI(shapeKind), PF_PF(shapeSize), PF_PB(launchOutward), PF_PF(emitRate), PF_PF(emitterHeight), PF_PF(speed),
    PF_PF(speedVariation), PF_PF(spreadDegrees), PF_PF(lifetime), PF_PF(lifetimeVariation), PF_PF(prewarmSeconds),
    PF_PF(gravity), PF_PF(drag), PF_PF(restitution), PF_PF(friction), PF_PI(lookKind), PF_PB(flipbook), PF_PC(startColor),
    PF_PC(endColor), PF_PF(startSize), PF_PF(endSize), PF_PI(blend), PF_PF(softDistance),
    { "curves", nullptr, nullptr, nullptr, nullptr, true },
    PF_PB(sortBackToFront), PF_PI(maxParticles), PF_PB(paused), PF_PB(windEnabled), PF_PF(windResponseRate), PF_PF(windRadius),
    PF_PF(windLifetime), PF_PF(windDrift),
});
#undef PF_PF
#undef PF_PI
#undef PF_PB
#undef PF_PC

// What a row points at, by the name of the listed member (for a coverage failure).
template <class Row>
std::string whatRowPointsAt(const Row& row)
{
    for (const ParticleName& entry : PARTICLE_NAMES)
    {
        if ((row.member != nullptr && row.member == entry.floatMember) || (row.integer != nullptr && row.integer == entry.intMember)
            || (row.toggle != nullptr && row.toggle == entry.toggleMember)
            || (row.color != nullptr && row.color == entry.colourMember))
        {
            return std::string("ParticleSettings::") + entry.name;
        }
    }
    return row.editor != nullptr ? "an editor other than the expected one" : "a member not in the list";
}

void checkParticleTables()
{
    const auto particleRows = PARTICLE_ROWS;
    const auto emissionRows = EMISSION_ROWS;
    // The headers' static_asserts already refuse a bad table; this prints which row, should a reader remove them.
    const int badParticle = firstInvalidRow(particleRows);
    const int badEmission = firstInvalidRow(emissionRows);
    check(badParticle == -1, "the particle table is valid",
          "settingRowsValid refuses row " + std::to_string(badParticle) + (badParticle >= 0
              ? std::string(" (") + particleRows[static_cast<size_t>(badParticle)].name + ")" : std::string()));
    check(badEmission == -1, "the emission table is valid",
          "settingRowsValid refuses row " + std::to_string(badEmission) + (badEmission >= 0
              ? std::string(" (") + emissionRows[static_cast<size_t>(badEmission)].name + ")" : std::string()));
    // The members are a hand list (PARTICLE_NAMES, plus preset and emission): a new member must be listed and given a row,
    // and the size changes with it.
    check(sizeof(ParticleSettings) == PARTICLE_SETTINGS_SIZE, "ParticleSettings has the members this test lists",
          "sizeof is " + std::to_string(sizeof(ParticleSettings)) + ", the list covers " + std::to_string(PARTICLE_SETTINGS_SIZE)
          + ": a new member needs a row, and a line in this list");
    check(sizeof(EmissionSettings) == EMISSION_SETTINGS_SIZE, "EmissionSettings has the members this test lists",
          "sizeof is " + std::to_string(sizeof(EmissionSettings)) + ", the list covers " + std::to_string(EMISSION_SETTINGS_SIZE)
          + ": a new member needs a row, and a line in this list");

    Group coverage("particle rows: each member drawn by exactly one row");
    check(particleRows.size() == PARTICLE_NAMES.size(), "PARTICLE_ROWS has a row for each of PARTICLE_NAMES (every member but preset and emission)",
          "the table has " + std::to_string(particleRows.size()) + " rows");
    for (const ParticleName& expected : PARTICLE_NAMES)
    {
        int matches = 0;
        std::string detail;
        for (const auto& row : particleRows)
        {
            if (std::string(row.name) != expected.name) { continue; }
            ++matches;
            const bool pointsRight = expected.editor ? row.editor == &editCurves
                : expected.floatMember != nullptr ? row.member == expected.floatMember
                : expected.intMember != nullptr ? row.integer == expected.intMember
                : expected.toggleMember != nullptr ? row.toggle == expected.toggleMember
                : row.color == expected.colourMember;
            if (!pointsRight)
            {
                detail = "the row named " + std::string(expected.name) + " points at " + whatRowPointsAt(row);
            }
        }
        if (matches != 1) { detail = std::to_string(matches) + " rows named " + expected.name + ", wanted exactly one"; }
        coverage.Case(detail.empty(), std::string("member ") + expected.name, detail);
    }
    for (const char* absent : { "preset", "emission" })
    {
        bool found = false;
        for (const auto& row : particleRows) { found = found || std::string(row.name) == absent; }
        coverage.Case(!found, std::string("no row for ") + absent, "PARTICLE_ROWS has a row named " + std::string(absent));
    }
    coverage.Finish();

    Group emission("emission rows: duration, looping and the bursts' editor");
    const std::array<const char*, 3> emissionNames = { "duration", "looping", "bursts" };
    emission.Case(emissionRows.size() == 3, "three rows", "EMISSION_ROWS has " + std::to_string(emissionRows.size()) + " rows");
    for (size_t index = 0; index < emissionRows.size() && index < 3; ++index)
    {
        const auto& row = emissionRows[index];
        std::string detail;
        if (std::string(row.name) != emissionNames[index]) { detail = std::string("row ") + std::to_string(index) + " is named " + row.name; }
        else if (index == 0 && row.member != &EmissionSettings::duration) { detail = "duration does not point at EmissionSettings::duration"; }
        else if (index == 1 && row.toggle != &EmissionSettings::looping) { detail = "looping does not point at EmissionSettings::looping"; }
        else if (index == 2 && row.editor != &editBursts) { detail = "bursts is not the editBursts editor row"; }
        emission.Case(detail.empty(), std::string("row ") + emissionNames[index], detail);
    }
    emission.Finish();

    Group fields("particle rows: the seven straight fields of ParticleSimulation");
    const std::array<std::pair<const char*, float ParticleSimulation::*>, 7> straight = { {
        { "speed", &ParticleSimulation::speed }, { "speedVariation", &ParticleSimulation::speedVariation },
        { "lifetime", &ParticleSimulation::lifetime }, { "lifetimeVariation", &ParticleSimulation::lifetimeVariation },
        { "restitution", &ParticleSimulation::restitution }, { "friction", &ParticleSimulation::friction },
        { "windResponseRate", &ParticleSimulation::windResponseRate },
    } };
    int withField = 0;
    for (const auto& row : particleRows) { withField += row.field != nullptr ? 1 : 0; }
    fields.Case(withField == 7, "seven rows have a field", std::to_string(withField) + " rows have a field");
    for (const auto& expected : straight)
    {
        int matches = 0;
        std::string detail;
        for (const auto& row : particleRows)
        {
            if (row.field == nullptr || row.field != expected.second) { continue; }
            ++matches;
            if (std::string(row.name) != expected.first) { detail = "the row of that field is named " + std::string(row.name); }
        }
        if (matches != 1) { detail = std::to_string(matches) + " rows pack into ParticleSimulation::" + expected.first + ", wanted one"; }
        fields.Case(detail.empty(), std::string("field ") + expected.first, detail);
    }
    fields.Finish();
}

// The machinery: a test table with a row of each kind, each kind in its own group (the float rows share one).
constexpr std::array<TestRow, 8> MACHINE_ROWS = { {
    { .name = "a", .member = &TestSettings::a, .field = &TestBlock::a, .range = { 0.0f, 1.0f }, .decimals = 2, .label = "TFloat", .group = TG_FLOATS,
      .flags = pf::debug_panels::SETTING_HOLDS },
    { .name = "b2", .member = &TestSettings::b, .range = { 0.0f, 1.0f }, .decimals = 2, .label = "TFloat2", .group = TG_FLOATS,
      .flags = pf::debug_panels::SETTING_HOLDS },
    { .name = "i", .range = { 0.0f, 100.0f }, .label = "TInt", .group = TG_INT, .flags = pf::debug_panels::SETTING_HOLDS, .integer = &TestSettings::i },
    { .name = "t", .label = "TToggle", .group = TG_TOGGLE, .flags = 0, .toggle = &TestSettings::t },
    { .name = "c", .label = "TColor", .group = TG_COLOR, .flags = 0, .color = &TestSettings::c },
    { .name = "e", .group = TG_EDITOR, .flags = 0, .editor = &testEditor },
    { .name = "k", .label = "TCombo", .group = TG_COMBO, .integer = &TestSettings::k, .items = TEST_ITEMS, .itemCount = 2 },
    { .name = "b", .member = &TestSettings::b, .field = &TestBlock::b, .range = { 0.0f, 1.0f }, .decimals = 2, .label = "TFree", .group = TG_FREE, .flags = 0 },
} };

void checkMachinery()
{
    static_assert(pf::debug_panels::settingRowsValid(MACHINE_ROWS), "the machinery's own table must be valid");
    const auto draw = [](TestSettings& settings, TestGroup group) { return pf::debug_panels::drawSettingRows(MACHINE_ROWS, group, settings); };
    {
        TestSettings settings;
        Probe probe;
        probe.draw = [&] { return draw(settings, TG_FLOATS); };
        probe.findId = [&] { return widgetId({}, "TFloat"); };
        const bool typed = probe.Type("0.5");
        check(typed && probe.returned && bitsOf(settings.a) == bitsOf(0.5f), "drawSettingRows returns true after typing into the float slider",
              typed ? "returned " + std::string(probe.returned ? "true" : "false") + ", stored " + fmtFloat(settings.a) : "the slider's text box did not open");
    }
    {
        // The return value over several rows: group 0 holds two float rows. Typing into the first, then the second, and
        // then neither must give true, true and false. A `changed = ...` in drawSettingRows would lose the first row's change.
        bool results[3] = { false, false, false };
        const char* const labels[2] = { "TFloat", "TFloat2" };
        for (int which = 0; which < 2; ++which)
        {
            TestSettings settings;
            Probe probe;
            probe.draw = [&] { return draw(settings, TG_FLOATS); };
            probe.findId = [&] { return widgetId({}, labels[which]); };
            probe.Type("0.5");
            results[which] = probe.returned;
        }
        {
            TestSettings settings;
            Headless imgui;
            for (int frame = 0; frame < 3; ++frame) { imgui.Frame([&] { results[2] = draw(settings, TG_FLOATS); }); }
        }
        check(results[0] && results[1] && !results[2], "drawSettingRows ORs the changes of a group's rows",
              std::string("typing into the first row returned ") + (results[0] ? "true" : "false") + ", the second "
              + (results[1] ? "true" : "false") + ", neither " + (results[2] ? "true" : "false") + " (wanted true, true, false)");
    }
    {
        // The combo: open it, move to the next item and accept it through the keyboard's navigation.
        TestSettings settings;
        Probe probe;
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        probe.draw = [&] { return draw(settings, TG_COMBO); };
        probe.findId = [&] { return widgetId({}, "TCombo"); };
        probe.Activate(false);
        for (int frame = 0; frame < 3; ++frame) { probe.Frame(); }
        ImGui::GetIO().AddKeyEvent(ImGuiKey_DownArrow, true);
        probe.Frame();
        ImGui::GetIO().AddKeyEvent(ImGuiKey_DownArrow, false);
        probe.Frame();
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter, true);
        probe.Frame();
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter, false);
        for (int frame = 0; frame < 3; ++frame) { probe.Frame(); }
        check(settings.k == 1 && probe.returned, "drawSettingRows returns true after choosing another item in the combo",
              "the combo holds " + std::to_string(settings.k) + ", returned " + (probe.returned ? "true" : "false"));
    }
    {
        TestSettings settings;
        Probe probe;
        probe.draw = [&] { return draw(settings, TG_INT); };
        probe.findId = [&] { return widgetId({}, "TInt"); };
        const bool typed = probe.Type("42");
        check(typed && probe.returned && settings.i == 42, "drawSettingRows returns true after typing into the int slider",
              typed ? "returned " + std::string(probe.returned ? "true" : "false") + ", stored " + std::to_string(settings.i) : "the slider's text box did not open");
    }
    {
        TestSettings settings;
        Probe probe;
        setColourOptions(ImGuiColorEditFlags_DisplayRGB);
        probe.draw = [&] { return draw(settings, TG_COLOR); };
        probe.findId = [&] { return widgetId({}, "TColor", COLOUR_INNER[0]); };
        const bool typed = probe.Type("0.25");
        check(typed && probe.returned && bitsOf(settings.c[0]) == bitsOf(0.25f), "drawSettingRows returns true after typing into a colour channel",
              typed ? "returned " + std::string(probe.returned ? "true" : "false") + ", stored " + fmtFloat(settings.c[0]) : "the channel's text box did not open");
    }
    {
        TestSettings settings;
        Probe probe;
        probe.draw = [&] { return draw(settings, TG_TOGGLE); };
        probe.findId = [&] { return widgetId({}, "TToggle"); };
        probe.Frame();
        probe.Frame();
        probe.Activate(false);
        for (int frame = 0; frame < 3; ++frame) { probe.Frame(); }
        check(settings.t && probe.returned, "drawSettingRows returns true after toggling the checkbox",
              std::string("the box is ") + (settings.t ? "ticked" : "not ticked") + ", returned " + (probe.returned ? "true" : "false"));
    }
    {
        TestSettings settings;
        Headless imgui;
        bool returned = true;
        for (int frame = 0; frame < 2; ++frame) { imgui.Frame([&] { returned = draw(settings, TG_EDITOR); }); }
        check(!returned && bitsOf(settings.b) == bitsOf(9.0f), "drawSettingRows returns false for the editor's group even when the editor changes a value",
              std::string("returned ") + (returned ? "true" : "false") + ", the editor stored " + fmtFloat(settings.b));
    }
    {
        TestSettings settings;
        settings.a = 5.0f;
        settings.b = 5.0f;
        TestBlock clamped;
        TestBlock plain;
        pf::debug_panels::packSettingRows(MACHINE_ROWS, settings, clamped, true);
        pf::debug_panels::packSettingRows(MACHINE_ROWS, settings, plain, false);
        check(bitsOf(clamped.a) == bitsOf(1.0f) && bitsOf(clamped.b) == bitsOf(1.0f), "packSettingRows clamps with true",
              "packed " + fmtFloat(clamped.a) + " and " + fmtFloat(clamped.b) + ", wanted 1");
        check(bitsOf(plain.a) == bitsOf(5.0f) && bitsOf(plain.b) == bitsOf(5.0f), "packSettingRows does not clamp with false",
              "packed " + fmtFloat(plain.a) + " and " + fmtFloat(plain.b) + ", wanted 5");
    }
}
#endif

#if PF_TEST_STAGE >= 3
// ---------------------------------------------------------------------------------------------------------------
// Stage 3 (section 6): what a preset leaves alone
// ---------------------------------------------------------------------------------------------------------------
constexpr std::array<TestRow, 1> ROW_KEPT_EDITOR = { { { .name = "e", .flags = pf::debug_panels::SETTING_KEPT, .editor = &testEditor } } };
static_assert(!pf::debug_panels::settingRowsValid(ROW_KEPT_EDITOR), "SETTING_KEPT on an editor must not be valid");

void checkKept()
{
    const auto emissionRows = EMISSION_ROWS;
    int keptEmission = 0;
    for (const auto& row : emissionRows) { keptEmission += (row.flags & pf::debug_panels::SETTING_KEPT) != 0 ? 1 : 0; }
    check(keptEmission == 0, "no EMISSION_ROWS row is flagged SETTING_KEPT (nothing keeps emission rows)",
          std::to_string(keptEmission) + " emission rows are flagged SETTING_KEPT");

    const auto particleRows = PARTICLE_ROWS;
    const std::array<const char*, 8> wanted = { "softDistance", "maxParticles", "paused", "windEnabled", "windResponseRate", "windRadius",
                                                "windLifetime", "windDrift" };
    Group group("kept rows: exactly the eight a preset leaves alone");
    int kept = 0;
    for (const auto& row : particleRows)
    {
        if ((row.flags & pf::debug_panels::SETTING_KEPT) == 0) { continue; }
        ++kept;
        const bool listed = std::find_if(wanted.begin(), wanted.end(), [&](const char* name) { return std::string(name) == row.name; }) != wanted.end();
        group.Case(listed, std::string("kept row ") + row.name, "a preset leaves " + std::string(row.name) + " alone, and the lesson says it should not");
    }
    group.Case(kept == 8, "eight rows are kept", std::to_string(kept) + " rows are kept");
    for (const char* name : wanted)
    {
        bool isKept = false;
        for (const auto& row : particleRows) { isKept = isKept || (std::string(row.name) == name && (row.flags & pf::debug_panels::SETTING_KEPT) != 0); }
        group.Case(isKept, std::string("row ") + name + " is kept", std::string(name) + " is not marked SETTING_KEPT");
    }
    group.Finish();

    constexpr std::array<TestRow, 5> KEPT_ROWS = { {
        { .name = "a", .member = &TestSettings::a, .decimals = 2, .label = "L", .flags = pf::debug_panels::SETTING_KEPT },
        { .name = "i", .label = "L", .flags = pf::debug_panels::SETTING_KEPT, .integer = &TestSettings::i },
        { .name = "t", .label = "L", .flags = pf::debug_panels::SETTING_KEPT, .toggle = &TestSettings::t },
        { .name = "c", .label = "L", .flags = pf::debug_panels::SETTING_KEPT, .color = &TestSettings::c },
        { .name = "b", .member = &TestSettings::b, .decimals = 2, .label = "L", .flags = 0 },
    } };
    static_assert(pf::debug_panels::settingRowsValid(KEPT_ROWS), "the kept-rows test table must be valid");
    TestSettings from;
    from.a = 1.5f;
    from.i = 7;
    from.t = true;
    from.c[0] = 0.1f; from.c[1] = 0.2f; from.c[2] = 0.3f; from.c[3] = 0.4f;
    from.b = 2.5f;
    TestSettings to;
    to.b = -1.0f;
    pf::debug_panels::keepSettingRows(KEPT_ROWS, from, to);
    check(bitsOf(to.a) == bitsOf(1.5f) && to.i == 7 && to.t && bitsOf(to.c[0]) == bitsOf(0.1f) && bitsOf(to.c[1]) == bitsOf(0.2f)
          && bitsOf(to.c[2]) == bitsOf(0.3f) && bitsOf(to.c[3]) == bitsOf(0.4f),
          "keepSettingRows copies a kept float, int, toggle and colour", "a " + fmtFloat(to.a) + ", i " + std::to_string(to.i) + ", t "
          + (to.t ? "true" : "false") + ", c0 " + fmtFloat(to.c[0]) + ", c1 " + fmtFloat(to.c[1])
          + ", c2 " + fmtFloat(to.c[2]) + ", c3 " + fmtFloat(to.c[3]));
    check(bitsOf(to.b) == bitsOf(-1.0f), "keepSettingRows leaves an unkept float alone", "b became " + fmtFloat(to.b));
}
#endif

#if PF_TEST_STAGE >= 4
// ---------------------------------------------------------------------------------------------------------------
// Stage 4 (Chapter 56 section 1): the world wind's thirteen front rows
// ---------------------------------------------------------------------------------------------------------------
using pf::vulkan_graphics::WindFrontSetting;
using pf::vulkan_graphics::WorldWindSettings;
using WindFronts = pf::shared::WindFronts;

// The thirteen, by hand: what each row must name, point at, allow and print with. The one list of the fronts' names and
// ranges this test keeps; the world wind's own table is checked against it, row by row.
struct ExpectedFront
{
    const char* name;
    float WorldWindSettings::* member;
    float WindFronts::* field;
    float min, max;
    int decimals;
    int group;   // 0 Gusts, 1 Ripples: the WindFrontGroup order
};

const auto EXPECTED_FRONTS = std::to_array<ExpectedFront>({
    { "frontSpeed",      &WorldWindSettings::frontSpeed,      &WindFronts::frontSpeed,      0.3f, 2.0f,  2, 0 },
    { "gustSpacing",     &WorldWindSettings::gustSpacing,     &WindFronts::gustSpacing,     6.0f, 60.0f, 1, 0 },
    { "gustJitter",      &WorldWindSettings::gustJitter,      &WindFronts::gustJitter,      0.0f, 0.45f, 2, 0 },
    { "gustCrestLength", &WorldWindSettings::gustCrestLength, &WindFronts::gustCrestLength, 4.0f, 80.0f, 1, 0 },
    { "gustCrestBend",   &WorldWindSettings::gustCrestBend,   &WindFronts::gustCrestBend,   0.0f, 0.6f,  2, 0 },
    { "gustOccupancy",   &WorldWindSettings::gustOccupancy,   &WindFronts::gustOccupancy,   0.0f, 1.0f,  2, 0 },
    { "gustLengthMin",   &WorldWindSettings::gustLengthMin,   &WindFronts::gustLengthMin,   0.5f, 30.0f, 1, 0 },
    { "gustLengthMax",   &WorldWindSettings::gustLengthMax,   &WindFronts::gustLengthMax,   0.5f, 30.0f, 1, 0 },
    { "frontSizeFloor",  &WorldWindSettings::frontSizeFloor,  &WindFronts::frontSizeFloor,  0.0f, 1.0f,  2, 0 },
    { "rippleSpacing",   &WorldWindSettings::rippleSpacing,   &WindFronts::rippleSpacing,   2.0f, 12.0f, 2, 1 },
    { "rippleJitter",    &WorldWindSettings::rippleJitter,    &WindFronts::rippleJitter,    0.0f, 0.45f, 2, 1 },
    { "rippleOccupancy", &WorldWindSettings::rippleOccupancy, &WindFronts::rippleOccupancy, 0.0f, 1.0f,  2, 1 },
    { "rippleBaseline",  &WorldWindSettings::rippleBaseline,  &WindFronts::rippleBaseline,  0.0f, 1.0f,  2, 1 },
});

// What is wrong with a row against its expected entry, or an empty string.
std::string frontRowProblem(const WindFrontSetting& row, const ExpectedFront& expected)
{
    if (row.name == nullptr || std::string(row.name) != expected.name) { return std::string("its name is not ") + expected.name; }
    if (row.member != expected.member) { return std::string("its member is not WorldWindSettings::") + expected.name; }
    if (row.field != expected.field) { return std::string("its field is not WindFronts::") + expected.name; }
    if (row.range.min != expected.min || row.range.max != expected.max) { return "its range is " + fmtFloat(row.range.min) + " to " + fmtFloat(row.range.max); }
    if (row.decimals != expected.decimals) { return "it prints " + std::to_string(row.decimals) + " decimals"; }
    if (static_cast<int>(row.group) != expected.group) { return "its group is " + std::to_string(static_cast<int>(row.group)); }
    if ((row.flags & pf::debug_panels::SETTING_HOLDS) == 0) { return "it does not hold a typed value inside its range"; }
    return std::string();
}

// The number of rows of a table that disagree with the expected list, or the table's size when it is the wrong length.
int frontRowProblems(const std::array<WindFrontSetting, 13>& rows)
{
    int problems = 0;
    for (size_t index = 0; index < rows.size(); ++index)
    {
        if (!frontRowProblem(rows[index], EXPECTED_FRONTS[index]).empty()) { ++problems; }
    }
    return problems;
}

void checkStage4()
{
    const std::array<WindFrontSetting, 13> rows = pf::vulkan_graphics::WIND_FRONT_ROWS;
    static_assert(std::tuple_size_v<decltype(pf::vulkan_graphics::WIND_FRONT_ROWS)> == 13, "the world wind has thirteen front rows");
    const int refused = firstInvalidRow(rows);
    check(refused == -1, "the world wind's front table is valid", "settingRowsValid refuses row " + std::to_string(refused));

    Group group("front rows: each row's name, member, field, range, decimals and group, in order");
    for (size_t index = 0; index < rows.size(); ++index)
    {
        const std::string detail = frontRowProblem(rows[index], EXPECTED_FRONTS[index]);
        group.Case(detail.empty(), std::string("row ") + EXPECTED_FRONTS[index].name, detail);
    }
    group.Finish();

    int gusts = 0;
    int ripples = 0;
    for (const WindFrontSetting& row : rows)
    {
        gusts += row.group == pf::vulkan_graphics::WIND_FRONT_GUSTS ? 1 : 0;
        ripples += row.group == pf::vulkan_graphics::WIND_FRONT_RIPPLES ? 1 : 0;
    }
    check(gusts == 9 && ripples == 4, "nine rows are gusts and four are ripples", std::to_string(gusts) + " gusts, " + std::to_string(ripples) + " ripples");

    // The fields are the block's thirteen floats, in the order the shader block lists them.
    bool inOrder = true;
    for (size_t index = 1; index < rows.size(); ++index)
    {
        const WindFronts probe{};
        const auto at = [&](float WindFronts::* field) { return reinterpret_cast<const char*>(&(probe.*field)) - reinterpret_cast<const char*>(&probe); };
        inOrder = inOrder && at(rows[index].field) == at(rows[index - 1].field) + static_cast<std::ptrdiff_t>(sizeof(float));
    }
    check(inOrder, "the rows' fields are WindFronts' floats in declaration order, 4 bytes apart");

    // Each check must be able to fail: the same comparison on a copy with one thing changed finds it. Planted controls.
    {
        auto wrongMember = rows;
        std::swap(wrongMember[3].member, wrongMember[4].member);
        auto wrongField = rows;
        wrongField[9].field = &WindFronts::rippleJitter;
        auto wrongRange = rows;
        wrongRange[1].range.max = 61.0f;
        auto wrongName = rows;
        wrongName[12].name = "rippleBaselin";
        auto wrongGroup = rows;
        wrongGroup[8].group = pf::vulkan_graphics::WIND_FRONT_RIPPLES;
        check(frontRowProblems(rows) == 0 && frontRowProblems(wrongMember) == 2 && frontRowProblems(wrongField) == 1 &&
              frontRowProblems(wrongRange) == 1 && frontRowProblems(wrongName) == 1 && frontRowProblems(wrongGroup) == 1,
              "control: a wrong member, field, range, name or group in a copy of the table is found, and the real table has none",
              "problems: real " + std::to_string(frontRowProblems(rows)) + ", member " + std::to_string(frontRowProblems(wrongMember)) + ", field " +
              std::to_string(frontRowProblems(wrongField)) + ", range " + std::to_string(frontRowProblems(wrongRange)) + ", name " +
              std::to_string(frontRowProblems(wrongName)) + ", group " + std::to_string(frontRowProblems(wrongGroup)));
    }
}
#endif

} // namespace

#if PF_TEST_COPY
// ---------------------------------------------------------------------------------------------------------------
// Everything that reads your copy, SettingsByHand.h: its include, its helpers, its checks and (in main) their call, all
// behind PF_TEST_COPY. Retiring the copy sets it to 0 and the test still runs the stages above.
// ---------------------------------------------------------------------------------------------------------------
#include "SettingsByHand.h"

namespace {

const float NAN_VALUE = std::numeric_limits<float>::quiet_NaN();

// A 32-bit word as hex and as a number: kind 'f' a float, 'i' a signed int, 'u' an unsigned int.
std::string fmtWord(uint32_t bits, char kind)
{
    char text[48];
    if (kind == 'f')
    {
        float value = 0.0f;
        std::memcpy(&value, &bits, sizeof value);
        std::snprintf(text, sizeof(text), "0x%08x (%.9g)", bits, static_cast<double>(value));
    }
    else if (kind == 'i')
    {
        std::snprintf(text, sizeof(text), "0x%08x (%d)", bits, static_cast<int>(bits));
    }
    else
    {
        std::snprintf(text, sizeof(text), "0x%08x (%u)", bits, bits);
    }
    return text;
}

// ---------------------------------------------------------------------------------------------------------------
// The seeded stream and the case sets
// ---------------------------------------------------------------------------------------------------------------
uint32_t g_state = 12345u;
void reseed(uint32_t seed) { g_state = seed; }
float nextUnit()
{
    g_state = g_state * 1664525u + 1013904223u;
    return static_cast<float>(g_state >> 8) / 16777216.0f;
}

float widened(float low, float high)
{
    const float span = high - low;
    return (low - 0.1f * span) + nextUnit() * (1.2f * span);
}

int inRange(int low, int high)
{
    const int value = low + static_cast<int>(nextUnit() * static_cast<float>(high - low + 1));
    return std::clamp(value, low, high);
}

std::string midText(float low, float high)
{
    char text[32];
    std::snprintf(text, sizeof(text), "%.4f", static_cast<double>(0.5f * (low + high)));
    return text;
}

// The panel's ranges, written out by hand from the panel's literals.
struct FloatMember
{
    const char* name;
    std::function<float&(ParticleSettings&)> get;
    float min;
    float max;
};

const std::vector<FloatMember>& floatMembers()
{
    static const std::vector<FloatMember> table = {
#define PF_FLOAT(NAME, EXPR, LOW, HIGH) { NAME, [](ParticleSettings& s) -> float& { return EXPR; }, LOW, HIGH },
        PF_FLOAT("shapeSize", s.shapeSize, 0.0f, 5.0f)
        PF_FLOAT("emitRate", s.emitRate, 0.0f, 100000.0f)
        PF_FLOAT("emitterHeight", s.emitterHeight, 0.0f, 10.0f)
        PF_FLOAT("speed", s.speed, 0.0f, 30.0f)
        PF_FLOAT("speedVariation", s.speedVariation, 0.0f, 1.0f)
        PF_FLOAT("spreadDegrees", s.spreadDegrees, 0.0f, 180.0f)
        PF_FLOAT("lifetime", s.lifetime, 0.1f, 10.0f)
        PF_FLOAT("lifetimeVariation", s.lifetimeVariation, 0.0f, 1.0f)
        PF_FLOAT("emission.duration", s.emission.duration, 0.1f, 30.0f)
        PF_FLOAT("prewarmSeconds", s.prewarmSeconds, 0.0f, MAX_PREWARM_SECONDS)
        PF_FLOAT("gravity", s.gravity, -5.0f, 20.0f)
        PF_FLOAT("drag", s.drag, 0.0f, 5.0f)
        PF_FLOAT("restitution", s.restitution, 0.0f, 1.0f)
        PF_FLOAT("friction", s.friction, 0.0f, 1.0f)
        PF_FLOAT("startSize", s.startSize, 0.005f, 1.0f)
        PF_FLOAT("endSize", s.endSize, 0.005f, 1.0f)
        PF_FLOAT("softDistance", s.softDistance, 0.0f, 1.0f)
        PF_FLOAT("windResponseRate", s.windResponseRate, 0.0f, 10.0f)
        PF_FLOAT("windRadius", s.windRadius, 0.5f, 12.0f)
        PF_FLOAT("windLifetime", s.windLifetime, 0.5f, 20.0f)
        PF_FLOAT("windDrift", s.windDrift, -2.0f, 2.0f)
#undef PF_FLOAT
    };
    return table;
}

struct IntMember
{
    const char* name;
    std::function<int&(ParticleSettings&)> get;
    std::vector<int> values;   // what the test tries
    int min;                   // the control's range, for seeded vectors
    int max;
};

const std::vector<IntMember>& intMembers()
{
    static const std::vector<IntMember> table = {
        { "shapeKind", [](ParticleSettings& s) -> int& { return s.shapeKind; }, { 0, 1, 2, 3, 4, 7, -1 }, 0, 4 },
        { "lookKind", [](ParticleSettings& s) -> int& { return s.lookKind; }, { 0, 1 }, 0, 1 },
        { "blend", [](ParticleSettings& s) -> int& { return s.blend; }, { 0, 1 }, 0, 1 },
        { "maxParticles", [](ParticleSettings& s) -> int& { return s.maxParticles; }, { 1024, 65536, 1 << 20, 1, 0, 2000000 }, 1024, 1 << 20 },
        { "preset", [](ParticleSettings& s) -> int& { return s.preset; }, { 0, 1, 2, 3, 4, 5, 6, 7 }, 0, 7 },
    };
    return table;
}

struct BoolMember
{
    const char* name;
    std::function<bool&(ParticleSettings&)> get;
};

const std::vector<BoolMember>& boolMembers()
{
    static const std::vector<BoolMember> table = {
        { "launchOutward", [](ParticleSettings& s) -> bool& { return s.launchOutward; } },
        { "flipbook", [](ParticleSettings& s) -> bool& { return s.flipbook; } },
        { "sortBackToFront", [](ParticleSettings& s) -> bool& { return s.sortBackToFront; } },
        { "paused", [](ParticleSettings& s) -> bool& { return s.paused; } },
        { "windEnabled", [](ParticleSettings& s) -> bool& { return s.windEnabled; } },
        { "emission.looping", [](ParticleSettings& s) -> bool& { return s.emission.looping; } },
    };
    return table;
}

const char* const PRESET_NAMES[] = { "fountain", "disc", "puff", "firework", "fire", "cover-test", "smoke", "fire-to-smoke" };

void fillCurve(ParticleCurve& curve, float maxValue)
{
    curve.count = inRange(2, MAX_LOOK_KEYS);
    std::array<float, MAX_LOOK_KEYS> lives{};
    for (int index = 0; index < curve.count; ++index) { lives[static_cast<size_t>(index)] = nextUnit(); }
    std::sort(lives.begin(), lives.begin() + curve.count);
    for (int index = 0; index < MAX_LOOK_KEYS; ++index)
    {
        const size_t slot = static_cast<size_t>(index);
        curve.keys[slot] = index < curve.count ? CurveKey{ lives[slot], nextUnit() * maxValue } : CurveKey{};
    }
}

void fillGradient(ParticleGradient& gradient)
{
    gradient.count = inRange(2, MAX_LOOK_KEYS);
    std::array<float, MAX_LOOK_KEYS> lives{};
    for (int index = 0; index < gradient.count; ++index) { lives[static_cast<size_t>(index)] = nextUnit(); }
    std::sort(lives.begin(), lives.begin() + gradient.count);
    for (int index = 0; index < MAX_LOOK_KEYS; ++index)
    {
        const size_t slot = static_cast<size_t>(index);
        if (index < gradient.count)
        {
            const float red = nextUnit();
            const float green = nextUnit();
            const float blue = nextUnit();
            gradient.keys[slot] = GradientKey{ lives[slot], glm::vec3(red, green, blue) };
        }
        else
        {
            gradient.keys[slot] = GradientKey{ 0.0f, glm::vec3(0.0f) };
        }
    }
}

// Every member of ParticleSettings set from the seeded stream: floats over their range widened 10 % each side, ints in
// range, bools, colours in [0, 1], the bursts and the curves too.
void fillSeeded(ParticleSettings& settings)
{
    for (const FloatMember& member : floatMembers()) { member.get(settings) = widened(member.min, member.max); }
    for (const IntMember& member : intMembers()) { member.get(settings) = inRange(member.min, member.max); }
    for (const BoolMember& member : boolMembers()) { member.get(settings) = nextUnit() > 0.5f; }
    for (float& channel : settings.startColor) { channel = nextUnit(); }
    for (float& channel : settings.endColor) { channel = nextUnit(); }
    const float duration = std::max(settings.emission.duration, 0.0f);
    for (EmissionBurst& burst : settings.emission.bursts)
    {
        burst.time = nextUnit() * duration;
        burst.count = inRange(0, 1 << 16);
    }
    fillGradient(settings.curves.color);
    fillCurve(settings.curves.size, MAX_PARTICLE_SIZE);
    fillCurve(settings.curves.glow, MAX_PARTICLE_GLOW);
    fillCurve(settings.curves.coverage, MAX_PARTICLE_COVERAGE);
}

// mode 1: every control at its minimum, mode 2: at its maximum, mode 3 and up: seeded.
void fillPanel(ParticleSettings& settings, int mode)
{
    if (mode == 0) { return; }
    if (mode >= 3) { fillSeeded(settings); return; }
    const bool high = mode == 2;
    for (const FloatMember& member : floatMembers()) { member.get(settings) = high ? member.max : member.min; }
    for (const IntMember& member : intMembers()) { member.get(settings) = high ? member.max : member.min; }
    for (const BoolMember& member : boolMembers()) { member.get(settings) = high; }
    for (float& channel : settings.startColor) { channel = high ? 1.0f : 0.0f; }
    for (float& channel : settings.endColor) { channel = high ? 1.0f : 0.0f; }
    for (EmissionBurst& burst : settings.emission.bursts)
    {
        burst.time = high ? settings.emission.duration : 0.0f;
        burst.count = high ? 1 << 16 : 0;
    }
    for (GradientKey& key : settings.curves.color.keys) { key.color = glm::vec3(high ? 1.0f : 0.0f); }
    for (CurveKey& key : settings.curves.size.keys) { key.value = high ? MAX_PARTICLE_SIZE : 0.0f; }
    for (CurveKey& key : settings.curves.glow.keys) { key.value = high ? MAX_PARTICLE_GLOW : 0.0f; }
    for (CurveKey& key : settings.curves.coverage.keys) { key.value = high ? MAX_PARTICLE_COVERAGE : 0.0f; }
}

ParticleSettings presetSettings(const char* name)
{
    auto demo = std::make_unique<ParticlesDemo>();
    demo->SetPreset(name);
    return demo->m_settings;
}

struct ParticleState
{
    ParticleSettings settings;
    EmissionSchedule schedule;
    WindSources wind;
    bool checkOrder = false;
    std::string verdict;
};

const std::vector<const char*> GRASS_NODES = { "Gusts", "Ripples", "Spring", "Lean", "Blades", "Wind shading" };
const std::vector<const char*> PARTICLE_HEADERS = { "Shape", "Emitter", "Emission", "Forces", "Local wind (Chapter 52)", "Look", "Curves", "Pool" };

// ---------------------------------------------------------------------------------------------------------------
// Presets. All 34 members of ParticleSettings, by name, each a word of bits.
// ---------------------------------------------------------------------------------------------------------------
struct Named
{
    std::string name;
    uint32_t bits;
    char kind;   // 'f' float, 'i' signed int (a bool too)
};

void putF(std::vector<Named>& out, const std::string& name, float value) { out.push_back({ name, bitsOf(value), 'f' }); }
void putI(std::vector<Named>& out, const std::string& name, int value) { out.push_back({ name, static_cast<uint32_t>(value), 'i' }); }
void putB(std::vector<Named>& out, const std::string& name, bool value) { out.push_back({ name, value ? 1u : 0u, 'i' }); }

void putCurve(std::vector<Named>& out, const std::string& name, const ParticleCurve& curve)
{
    putI(out, name + ".count", curve.count);
    for (size_t key = 0; key < curve.keys.size(); ++key)
    {
        putF(out, name + ".k" + std::to_string(key) + ".life", curve.keys[key].life);
        putF(out, name + ".k" + std::to_string(key) + ".value", curve.keys[key].value);
    }
}

// All 34 members of ParticleSettings, written out by name; floats as their bits.
std::vector<Named> flatten(const ParticleSettings& s)
{
    std::vector<Named> out;
    putI(out, "preset", s.preset);
    putI(out, "shapeKind", s.shapeKind);
    putF(out, "shapeSize", s.shapeSize);
    putB(out, "launchOutward", s.launchOutward);
    putF(out, "emitRate", s.emitRate);
    putF(out, "emitterHeight", s.emitterHeight);
    putF(out, "speed", s.speed);
    putF(out, "speedVariation", s.speedVariation);
    putF(out, "spreadDegrees", s.spreadDegrees);
    putF(out, "lifetime", s.lifetime);
    putF(out, "lifetimeVariation", s.lifetimeVariation);
    putF(out, "emission.duration", s.emission.duration);
    putB(out, "emission.looping", s.emission.looping);
    for (size_t burst = 0; burst < s.emission.bursts.size(); ++burst)
    {
        putF(out, "emission.burst" + std::to_string(burst) + ".time", s.emission.bursts[burst].time);
        putI(out, "emission.burst" + std::to_string(burst) + ".count", s.emission.bursts[burst].count);
    }
    putF(out, "prewarmSeconds", s.prewarmSeconds);
    putF(out, "gravity", s.gravity);
    putF(out, "drag", s.drag);
    putF(out, "restitution", s.restitution);
    putF(out, "friction", s.friction);
    putI(out, "lookKind", s.lookKind);
    putB(out, "flipbook", s.flipbook);
    for (int channel = 0; channel < 4; ++channel) { putF(out, "startColor" + std::to_string(channel), s.startColor[channel]); }
    for (int channel = 0; channel < 4; ++channel) { putF(out, "endColor" + std::to_string(channel), s.endColor[channel]); }
    putF(out, "startSize", s.startSize);
    putF(out, "endSize", s.endSize);
    putI(out, "blend", s.blend);
    putF(out, "softDistance", s.softDistance);
    putI(out, "curves.color.count", s.curves.color.count);
    for (size_t key = 0; key < s.curves.color.keys.size(); ++key)
    {
        const GradientKey& gradient = s.curves.color.keys[key];
        const std::string base = "curves.color.k" + std::to_string(key);
        putF(out, base + ".life", gradient.life);
        putF(out, base + ".r", gradient.color.x);
        putF(out, base + ".g", gradient.color.y);
        putF(out, base + ".b", gradient.color.z);
    }
    putCurve(out, "curves.size", s.curves.size);
    putCurve(out, "curves.glow", s.curves.glow);
    putCurve(out, "curves.coverage", s.curves.coverage);
    putB(out, "sortBackToFront", s.sortBackToFront);
    putI(out, "maxParticles", s.maxParticles);
    putB(out, "paused", s.paused);
    putB(out, "windEnabled", s.windEnabled);
    putF(out, "windResponseRate", s.windResponseRate);
    putF(out, "windRadius", s.windRadius);
    putF(out, "windLifetime", s.windLifetime);
    putF(out, "windDrift", s.windDrift);
    return out;
}

// Empty when the two settings are the same; otherwise the differing members by name, the first value the copy's.
std::string diffSettings(const ParticleSettings& copy, const ParticleSettings& live)
{
    const std::vector<Named> a = flatten(copy);
    const std::vector<Named> b = flatten(live);
    std::string detail;
    int shown = 0;
    for (size_t index = 0; index < a.size() && index < b.size(); ++index)
    {
        if (a[index].bits == b[index].bits) { continue; }
        if (shown++ < 4)
        {
            detail += std::string(detail.empty() ? "" : "; ") + "member " + a[index].name + ": copy " + fmtWord(a[index].bits, a[index].kind)
                    + ", live " + fmtWord(b[index].bits, b[index].kind);
        }
    }
    return detail;
}

ParticleSettings keptStart(bool sort)
{
    ParticleSettings start;
    start.softDistance = 0.37f;
    start.maxParticles = 4096;
    start.paused = true;
    start.sortBackToFront = sort;
    start.windEnabled = true;
    start.windResponseRate = 3.3f;
    start.windRadius = 7.0f;
    start.windLifetime = 9.0f;
    start.windDrift = -0.5f;
    return start;
}

// The first differing member of two flattened settings, by name, the first value the copy's; empty when they agree.
std::string firstWordDiff(const std::vector<Named>& copy, const std::vector<Named>& live)
{
    for (size_t index = 0; index < copy.size() && index < live.size(); ++index)
    {
        if (copy[index].bits != live[index].bits)
        {
            return "member " + copy[index].name + ": copy " + fmtWord(copy[index].bits, copy[index].kind) + ", live "
                 + fmtWord(live[index].bits, live[index].kind);
        }
    }
    return copy.size() == live.size() ? std::string() : std::string("the lists differ in length");
}

bool sameWords(const std::vector<Named>& a, const std::vector<Named>& b) { return firstWordDiff(a, b).empty(); }

// ---------------------------------------------------------------------------------------------------------------
// Draw lists. The text first (LogToBuffer), then the draw list byte for byte.
// ---------------------------------------------------------------------------------------------------------------
struct PanelCapture
{
    DrawListCopy list;
    std::string text;
    bool returned = false;
};

// Four frames with the headers opened, the draw list copied out of the fourth; then a fifth wrapped in LogToBuffer. The
// log is read before LogFinish, which clears it. LogToBuffer(0) opens no node the person had closed.
PanelCapture capturePanel(const std::function<bool()>& draw, const std::vector<const char*>& open)
{
    Headless imgui;
    PanelCapture capture;
    for (int frame = 0; frame < 4; ++frame)
    {
        imgui.Frame([&] {
            openHeaders(open);
            capture.returned = draw() || capture.returned;
        });
    }
    capture.list = imgui.Snapshot();
    imgui.Frame([&] {
        openHeaders(open);
        ImGui::LogToBuffer(0);
        draw();
        capture.text = GImGui->LogBuffer.c_str();
        ImGui::LogFinish();
    });
    return capture;
}

std::vector<std::string> splitLines(const std::string& text)
{
    std::vector<std::string> lines;
    size_t start = 0;
    while (start <= text.size())
    {
        const size_t end = text.find('\n', start);
        if (end == std::string::npos) { lines.push_back(text.substr(start)); break; }
        lines.push_back(text.substr(start, end - start));
        start = end + 1;
    }
    return lines;
}

// Whether a logged line ends with `label` as a widget's own label: after the value text ("{ 1.00 } Front speed", "[ ] Paused"),
// or as the whole line, or a button's "[ label ]". A substring somewhere else in the line does not count.
bool lineEndsWithLabel(std::string line, const std::string& label)
{
    while (!line.empty() && (line.back() == ' ' || line.back() == '\r')) { line.pop_back(); }
    // Buttons on one line ("[ Play ] [ Stop ]") each carry their own brackets, so they match anywhere in it.
    if (line.find("[ " + label + " ]") != std::string::npos) { return true; }
    if (line.size() < label.size() || line.compare(line.size() - label.size(), label.size(), label) != 0) { return false; }
    const size_t before = line.size() - label.size();
    return before == 0 || line[before - 1] == ' ' || line[before - 1] == '}' || line[before - 1] == ']';
}

// Whether `label` is drawn: a line of the text a panel logs with `open` opened ends with it.
// It runs while the caller's own context is alive (a probe that did not find its widget), and destroying its context leaves none
// current, so the caller's is made current again.
bool labelDrawn(const std::function<bool()>& draw, const std::vector<const char*>& open, const std::string& label)
{
    ImGuiContext* caller = ImGui::GetCurrentContext();
    const std::string text = capturePanel(draw, open).text;
    ImGui::SetCurrentContext(caller);
    for (const std::string& line : splitLines(text))
    {
        if (lineEndsWithLabel(line, label)) { return true; }
    }
    return false;
}

// A widget the test knows by its label (and the ids above it), so a draw-list difference can be named.
struct KnownWidget
{
    std::string label;
    IdPath path;
    const char* inner = nullptr;   // a colour editor's channel
};

// The rectangle `widget` takes in a panel's window: it is given keyboard focus, and ImGui stores the rectangle of the
// item holding focus (window->NavRectRel) as it submits it. False when the panel does not draw it.
bool widgetRect(const std::function<bool()>& draw, const std::vector<const char*>& open, const KnownWidget& widget, ImRect& rect)
{
    Headless imgui;
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    bool alive = false;
    for (int frame = 0; frame < 4; ++frame)
    {
        imgui.Frame([&] {
            openHeaders(open);
            const ImGuiID id = widgetId(widget.path, widget.label, widget.inner);
            GImGui->NavWindow = ImGui::GetCurrentWindow();
            GImGui->NavId = id;
            GImGui->NavIdIsAlive = false;
            draw();
            // Only an item with that id submitted this frame makes it alive: without this a panel that does not draw the
            // widget would give the rectangle of whatever ImGui focused first.
            alive = GImGui->NavIdIsAlive && GImGui->NavId == id;
        });
    }
    ImGuiWindow* window = ImGui::FindWindowByName("Dump");
    const ImRect relative = window->NavRectRel[0];
    if (!alive || relative.GetHeight() <= 0.0f) { return false; }
    rect = ImGui::WindowRectRelToAbs(window, relative);
    return true;
}

// A function that names the widget whose rectangle holds a point, by its label; "between rows" for a point in none (a
// text line, a button, a header). The rectangles are found the first time it is asked, from the panel `draw` draws.
using Namer = std::function<std::string(float, float)>;

Namer makeNamer(const std::function<bool()>& draw, const std::vector<const char*>& open, const std::vector<KnownWidget>& known)
{
    struct Placed
    {
        std::string label;
        ImRect rect;
    };
    auto placed = std::make_shared<std::vector<Placed>>();
    auto computed = std::make_shared<bool>(false);
    return [=](float, float y) -> std::string {
        if (!*computed)
        {
            *computed = true;
            for (const KnownWidget& widget : known)
            {
                ImRect rect;
                if (widgetRect(draw, open, widget, rect)) { placed->push_back({ widget.label, rect }); }
            }
        }
        for (const Placed& item : *placed)
        {
            if (y >= item.rect.Min.y - 1.0f && y <= item.rect.Max.y + 1.0f) { return "the widget '" + item.label + "'"; }
        }
        return "between rows (text, a button or a header)";
    };
}

// Empty when the two logs agree; otherwise the first differing line, both versions.
std::string diffText(const std::string& copy, const std::string& live)
{
    if (copy == live) { return std::string(); }
    const std::vector<std::string> a = splitLines(copy);
    const std::vector<std::string> b = splitLines(live);
    const size_t count = std::max(a.size(), b.size());
    for (size_t line = 0; line < count; ++line)
    {
        const std::string x = line < a.size() ? a[line] : std::string("<no line>");
        const std::string y = line < b.size() ? b[line] : std::string("<no line>");
        if (x != y) { return "text differs at line " + std::to_string(line + 1) + ": copy [" + x + "], live [" + y + "]"; }
    }
    return "text differs";
}

// Empty when the two draw lists are the same bytes; otherwise the first differing command, or failing that the first
// differing index or vertex, which `whereIs` (when given) names by the widget it falls in.
std::string diffDrawLists(const DrawListCopy& copy, const DrawListCopy& live, const Namer& whereIs = Namer())
{
    const size_t commands = std::min(copy.commands.size(), live.commands.size());
    for (size_t index = 0; index < commands; ++index)
    {
        const DrawCommand& a = copy.commands[index];
        const DrawCommand& b = live.commands[index];
        std::string what;
        if (a.elements != b.elements) { what = "element count " + std::to_string(a.elements) + " against " + std::to_string(b.elements); }
        else if (std::memcmp(&a.clip, &b.clip, sizeof a.clip) != 0)
        {
            char text[160];
            std::snprintf(text, sizeof(text), "clip (%g,%g,%g,%g) against (%g,%g,%g,%g)", static_cast<double>(a.clip.x),
                          static_cast<double>(a.clip.y), static_cast<double>(a.clip.z), static_cast<double>(a.clip.w),
                          static_cast<double>(b.clip.x), static_cast<double>(b.clip.y), static_cast<double>(b.clip.z),
                          static_cast<double>(b.clip.w));
            what = text;
        }
        else if (a.texture != b.texture) { what = "texture " + std::to_string(a.texture) + " against " + std::to_string(b.texture); }
        else if (a.vertexOffset != b.vertexOffset) { what = "vertex offset " + std::to_string(a.vertexOffset) + " against " + std::to_string(b.vertexOffset); }
        else if (a.indexOffset != b.indexOffset) { what = "index offset " + std::to_string(a.indexOffset) + " against " + std::to_string(b.indexOffset); }
        if (!what.empty()) { return "draw command " + std::to_string(index) + ": " + what + " (copy against live)"; }
    }
    if (copy.commands.size() != live.commands.size())
    {
        return "draw commands: " + std::to_string(copy.commands.size()) + " in the copy, " + std::to_string(live.commands.size()) + " live";
    }
    if (copy.indices.size() != live.indices.size())
    {
        return "indices: " + std::to_string(copy.indices.size()) + " in the copy, " + std::to_string(live.indices.size()) + " live";
    }
    if (copy.vertices.size() != live.vertices.size())
    {
        return "vertices: " + std::to_string(copy.vertices.size()) + " in the copy, " + std::to_string(live.vertices.size()) + " live";
    }
    for (size_t index = 0; index < copy.indices.size(); ++index)
    {
        if (copy.indices[index] != live.indices[index]) { return "index " + std::to_string(index) + " differs"; }
    }
    for (size_t index = 0; index < copy.vertices.size(); ++index)
    {
        if (std::memcmp(&copy.vertices[index], &live.vertices[index], sizeof(ImDrawVert)) != 0)
        {
            return "vertex " + std::to_string(index) + " differs (copy " + std::to_string(static_cast<double>(copy.vertices[index].pos.x)) + ","
                 + std::to_string(static_cast<double>(copy.vertices[index].pos.y)) + ", live "
                 + std::to_string(static_cast<double>(live.vertices[index].pos.x)) + ","
                 + std::to_string(static_cast<double>(live.vertices[index].pos.y)) + ")"
                 + (whereIs ? ", in " + whereIs(live.vertices[index].pos.x, live.vertices[index].pos.y) : std::string());
        }
    }
    return std::string();
}

bool g_printedSample = false;

// The first logged line with a value on it, once, so a reader can see whether the log gave labels and values.
void printSample(const std::string& text)
{
    if (g_printedSample) { return; }
    for (const std::string& line : splitLines(text))
    {
        if (line.find("Front speed") != std::string::npos || line.find("Sort back") != std::string::npos)
        {
            std::printf("INFO: LogToBuffer sample line: [%s]\n", line.c_str());
            g_printedSample = true;
            return;
        }
    }
}

// `expectLabel`, when given, is a label the live text must contain: proof that LogToBuffer gave labels at all.
void comparePanel(Group& group, const std::string& caseName, const std::function<bool()>& drawCopy,
                  const std::function<bool()>& drawLive, const std::vector<const char*>& open,
                  const char* expectLabel = nullptr, const std::vector<KnownWidget>& known = {})
{
    const PanelCapture copy = capturePanel(drawCopy, open);
    const PanelCapture live = capturePanel(drawLive, open);
    printSample(live.text);
    if (expectLabel != nullptr)
    {
        check(live.text.find(expectLabel) != std::string::npos, std::string("LogToBuffer gives the label ") + expectLabel,
              "the live text of the first case does not contain it");
    }
    std::string detail = diffText(copy.text, live.text);
    if (detail.empty())
    {
        // The text agrees and the pixels do not: a range, a flag or a format. Only the cases that will print are named.
        const Namer namer = group.failed < 12 && !known.empty() ? makeNamer(drawLive, open, known) : Namer();
        detail = diffDrawLists(copy.list, live.list, namer);
    }
    if (detail.empty() && copy.returned != live.returned)
    {
        detail = std::string("returned ") + (copy.returned ? "true" : "false") + " in the copy, "
               + (live.returned ? "true" : "false") + " live";
    }
    group.Case(detail.empty(), "case '" + caseName + "'", detail);
}

GrassSettings grassPanelSettings(int mode, bool legacy)
{
    GrassSettings settings;
    for (const WindResponseSetting& row : WIND_RESPONSE_SETTINGS)
    {
        if (mode == 1) { settings.*(row.member) = row.range.min; }
        else if (mode == 2) { settings.*(row.member) = row.range.max; }
        else if (mode >= 3) { settings.*(row.member) = row.range.min + nextUnit() * (row.range.max - row.range.min); }
    }
    settings.surfaceModel = legacy ? GRASS_SURFACE_LEGACY : GRASS_SURFACE_BLADES;
    return settings;
}

// The CollapsingHeader each group of the particle panel is drawn under in drawParticleSettings, written out here from the panel's
// code (the empty header is above them all): the test says where each row should appear, and the engine's tables say where
// each row's group puts it.
struct HeaderGroups
{
    const char* header;
    std::vector<int> particle;   // ParticleGroup values
    std::vector<int> emission;   // EmissionGroup values
};

#if PF_TEST_STAGE >= 2
const std::vector<HeaderGroups>& headerGroups()
{
    static const std::vector<HeaderGroups> table = {
        { "", { PARTICLE_SORT }, {} },
        { "Shape", { PARTICLE_SHAPE }, {} },
        { "Emitter", { PARTICLE_EMITTER }, {} },
        { "Emission", { PARTICLE_PREWARM }, { EMISSION_CLOCK, EMISSION_BURSTS } },
        { "Forces", { PARTICLE_FORCES }, {} },
        { "Local wind (Chapter 52)", { PARTICLE_WIND_ON, PARTICLE_WIND }, {} },
        { "Look", { PARTICLE_LOOK, PARTICLE_LOOK_21, PARTICLE_LOOK_CURVES, PARTICLE_SOFT }, {} },
        { "Curves", { PARTICLE_CURVES }, {} },
        { "Pool", { PARTICLE_POOL_SIZE, PARTICLE_POOL }, {} },
    };
    return table;
}
#endif

const char* const ROUTE_NO_ROW = "no row has this label: its label differs from the guide's, or its row is missing: compare your row's "
                                 "label with the chapter";
const char* const ROUTE_WRONG_GROUP = "a row has this label, but the row's group is wrong: it is not a group drawn under this header "
                                      "or node: compare the row's group with the chapter";
const char* const ROUTE_NO_CALL = "a row has this label and the right group, but nothing draws it there: no call draws its group "
                                  "under this header or node (the fourth case: a slip outside the rows)";

// What the engine's tables say about a widget the test could not find: whether some row has its label, and whether that
// row's group is one the copy's header (or, for the grass, node) draws. Empty when the tables cannot say (an editor's inner
// widgets, a button, or a stage before the rows). For the grass the nodes are in the WindResponseGroup order.
std::string routeByTables(bool grass, [[maybe_unused]] const std::string& label, const std::string& place)
{
    if (place.find('/') != std::string::npos) { return std::string(); }
#if PF_TEST_STAGE >= 1
    if (grass)
    {
        const auto node = std::find_if(GRASS_NODES.begin(), GRASS_NODES.end(), [&](const char* name) { return place == name; });
        for (const WindResponseSetting& row : WIND_RESPONSE_SETTINGS)
        {
            if (row.label == nullptr || label != row.label) { continue; }
            const int index = static_cast<int>(node - GRASS_NODES.begin());
            const int group = static_cast<int>(row.group);
            const bool rightGroup = node != GRASS_NODES.end() && (group == index || (index == WIND_SHADING && group == WIND_SHADING_LEGACY));
            return rightGroup ? ROUTE_NO_CALL : ROUTE_WRONG_GROUP;
        }
        return ROUTE_NO_ROW;
    }
#endif
#if PF_TEST_STAGE >= 2
    if (!grass)
    {
        const auto header = std::find_if(headerGroups().begin(), headerGroups().end(), [&](const HeaderGroups& entry) { return place == entry.header; });
        const auto inList = [](const std::vector<int>& list, int group) { return std::find(list.begin(), list.end(), group) != list.end(); };
        for (const auto& row : PARTICLE_ROWS)
        {
            if (row.label == nullptr || label != row.label) { continue; }
            return header != headerGroups().end() && inList(header->particle, static_cast<int>(row.group)) ? ROUTE_NO_CALL : ROUTE_WRONG_GROUP;
        }
        for (const auto& row : EMISSION_ROWS)
        {
            if (row.label == nullptr || label != row.label) { continue; }
            return header != headerGroups().end() && inList(header->emission, static_cast<int>(row.group)) ? ROUTE_NO_CALL : ROUTE_WRONG_GROUP;
        }
        return ROUTE_NO_ROW;
    }
#endif
    (void)grass;
    return std::string();
}

// What one typed or toggled case did on one side: whether the widget was found, whether a checkbox toggled, every
// member of the settings afterwards, and what the call returned, ORed over the frames.
struct Outcome
{
    bool found = false;
    bool drawn = false;     // when not found: whether a line of the panel's logged text ends with the label
    std::string route;      // when not found: what the engine's tables say (routeByTables)
    bool toggled = true;
    bool returned = false;
    std::vector<Named> words;
};

// What the test saw when it could not find a widget, so the message points at the right fault. The labels are searched in the
// text each panel logs with every header open.
std::string notFoundDetail(const Outcome& copy, const Outcome& live)
{
    if (!live.found)
    {
        if (!live.route.empty()) { return "a widget the test cannot find in the engine: " + live.route; }
        if (live.drawn)
        {
            return "a widget the test cannot find in the engine: it is drawn, but not inside the header or tree node the test opens: "
                   "a call drawing the wrong group (the fourth case: a slip outside the rows)";
        }
        if (copy.found || copy.drawn)
        {
            return "a widget the test cannot find in the engine: your rows do not draw it as your copy did";
        }
        return "a widget the test cannot find, in the engine or in your copy: drawn in neither, so its label differs from the guide's, "
               "or its row is missing, or no call draws its group: compare your row's label and your copy's with the chapter";
    }
    if (copy.drawn)
    {
        return "a widget the test cannot find in your copy: it is drawn, but not inside the header or tree node the test opens: "
               "compare your copy with the chapter";
    }
    return "a widget the test cannot find in your copy: your copy does not draw it, so its label differs from the guide's or its line "
           "is missing: compare your copy with the chapter";
}

void compareOutcomes(Group& group, const std::string& caseName, const Outcome& copy, const Outcome& live)
{
    std::string detail;
    if (!copy.found || !live.found)
    {
        detail = notFoundDetail(copy, live);
    }
    else if (!copy.toggled || !live.toggled)
    {
        detail = std::string("the checkbox did not toggle (") + (!copy.toggled ? "in your copy" : "")
               + (!copy.toggled && !live.toggled ? " and " : "") + (!live.toggled ? "in the engine" : "") + ")";
    }
    else if (const std::string differs = firstWordDiff(copy.words, live.words); !differs.empty())
    {
        detail = differs;
    }
    else if (copy.returned != live.returned)
    {
        detail = std::string("returned ") + (copy.returned ? "true" : "false") + " in the copy, "
               + (live.returned ? "true" : "false") + " live";
    }
    group.Case(detail.empty(), caseName, detail);
}

Outcome typedOutcome(const IdPath& path, const std::string& label, const char* inner, const std::string& text,
                     const std::vector<const char*>& open, const std::function<bool()>& draw,
                     const std::function<std::vector<Named>()>& read, bool grass, const std::string& place)
{
    Probe probe;
    probe.draw = draw;
    probe.open = open;
    probe.findId = [&] { return widgetId(path, label, inner); };
    Outcome outcome;
    outcome.found = probe.Type(text);
    if (outcome.found)
    {
        outcome.words = read();
        outcome.returned = probe.returned;
    }
    else
    {
        outcome.drawn = labelDrawn(draw, open, label);
        outcome.route = routeByTables(grass, label, place);
    }
    return outcome;
}

// ---------------------------------------------------------------------------------------------------------------
// Grass packing. Your copy's 32 lines against GrassField::PackParameters, field by field.
// ---------------------------------------------------------------------------------------------------------------
// Whether the engine packs zero into `target` even with every wind setting at its maximum: then no row writes it (a row is
// missing or crossed). A zero that is right at a range minimum does not count.
bool engineLeavesAtZero(float GrassParameters::* target)
{
    static GrassField grassField;
    static const GrassParameters packed = [] {
        GrassSettings settings;
        for (const GrassWind& entry : GRASS_WIND) { settings.*(entry.member) = entry.range.max; }
        return grassField.PackParameters(settings, GrassFrame{});
    }();
    return bitsOf(packed.*target) == 0;
}

void comparePackedGrass(Group& group, const std::string& caseName, const GrassSettings& settings)
{
    static GrassField field;
    const GrassParameters live = field.PackParameters(settings, GrassFrame{});
    const GrassParameters copy = by_hand::packWindResponse(settings);
    std::string detail;
    int shown = 0;
    for (const GrassWind& word : GRASS_WIND)
    {
        const float a = copy.*(word.field);
        const float b = live.*(word.field);
        if (bitsOf(a) == bitsOf(b)) { continue; }
        if (shown++ < 4)
        {
            detail += std::string(detail.empty() ? "" : "; ") + word.name + ": copy " + fmtFloat(a) + ", live " + fmtFloat(b)
                    + (bitsOf(b) == 0 && engineLeavesAtZero(word.field) ? " (the engine leaves it at zero: your rows do not write this field: a row is missing or crossed)" : "");
        }
    }
    group.Case(detail.empty(), "case '" + caseName + "'", detail);
}

void checkGrassPacking()
{
    Group group("grass packing: PackParameters against the copy's packWindResponse");
    reseed(12345u);
    comparePackedGrass(group, "default", GrassSettings{});
    const float specials[] = { 1e30f, -1e30f, NAN_VALUE, -0.0f };
    const char* const names[] = { "min", "max", "min-1", "max+1", "1e30", "-1e30", "nan", "-0" };
    for (const WindResponseSetting& row : WIND_RESPONSE_SETTINGS)
    {
        const float values[] = { row.range.min, row.range.max, row.range.min - 1.0f, row.range.max + 1.0f,
                                 specials[0], specials[1], specials[2], specials[3] };
        for (int which = 0; which < 8; ++which)
        {
            GrassSettings settings;
            settings.*(row.member) = values[which];
            comparePackedGrass(group, std::string(row.name) + "=" + names[which], settings);
        }
    }
    GrassSettings allMin;
    GrassSettings allMax;
    for (const WindResponseSetting& row : WIND_RESPONSE_SETTINGS)
    {
        allMin.*(row.member) = row.range.min;
        allMax.*(row.member) = row.range.max;
    }
    comparePackedGrass(group, "all-min", allMin);
    comparePackedGrass(group, "all-max", allMax);
    for (int vector = 0; vector < 20; ++vector)
    {
        GrassSettings settings;
        for (const WindResponseSetting& row : WIND_RESPONSE_SETTINGS) { settings.*(row.member) = widened(row.range.min, row.range.max); }
        comparePackedGrass(group, "random-" + std::to_string(vector), settings);
    }
    const float pairs[5][2] = { { 10.0f, 5.0f }, { 30.0f, 0.5f }, { 20.0f, 3.0f }, { NAN_VALUE, 0.1f }, { 1e30f, -1e30f } };
    for (int pair = 0; pair < 5; ++pair)
    {
        GrassSettings settings;
        settings.gustLengthMin = pairs[pair][0];
        settings.gustLengthMax = pairs[pair][1];
        comparePackedGrass(group, "length-pair-" + std::to_string(pair), settings);
    }
    group.Finish();
}

// ---------------------------------------------------------------------------------------------------------------
// Particle packing, three blocks, every field by name; a vec4 as four lanes
// ---------------------------------------------------------------------------------------------------------------
struct Word
{
    const char* name;
    size_t offset;
    bool isFloat;
};

#define PFW_F(T, M) { #M, offsetof(T, M), true }
#define PFW_U(T, M) { #M, offsetof(T, M), false }
#define PFW_LANES(T, M) { #M ".x", offsetof(T, M), true }, { #M ".y", offsetof(T, M) + 4, true }, \
                       { #M ".z", offsetof(T, M) + 8, true }, { #M ".w", offsetof(T, M) + 12, true }

const std::array<Word, 24> SIMULATION_WORDS = { {
    PFW_LANES(ParticleSimulation, emitterPosition),
    PFW_LANES(ParticleSimulation, gravity),
    PFW_F(ParticleSimulation, deltaTime),
    PFW_F(ParticleSimulation, speed),
    PFW_F(ParticleSimulation, speedVariation),
    PFW_F(ParticleSimulation, spreadAngle),
    PFW_F(ParticleSimulation, lifetime),
    PFW_F(ParticleSimulation, lifetimeVariation),
    PFW_F(ParticleSimulation, groundHeight),
    PFW_F(ParticleSimulation, restitution),
    PFW_F(ParticleSimulation, friction),
    PFW_U(ParticleSimulation, emitRequest),
    PFW_U(ParticleSimulation, frameNumber),
    PFW_U(ParticleSimulation, currentList),
    PFW_U(ParticleSimulation, maxParticles),
    PFW_U(ParticleSimulation, windSourceCount),
    PFW_F(ParticleSimulation, windResponseRate),
    PFW_U(ParticleSimulation, emitterShape),
} };

const std::array<Word, 12> APPEARANCE_WORDS = { {
    PFW_LANES(ParticleAppearance, startColor),
    PFW_LANES(ParticleAppearance, endColor),
    PFW_F(ParticleAppearance, startSize),
    PFW_F(ParticleAppearance, endSize),
    PFW_U(ParticleAppearance, aliveList),
    PFW_U(ParticleAppearance, maxParticles),
} };

const std::array<Word, 2> FRAGMENT_WORDS = { {
    PFW_F(ParticleFragmentWords, softDistance),
    PFW_U(ParticleFragmentWords, flipbook),
} };
#undef PFW_F
#undef PFW_U
#undef PFW_LANES

// Every word of each block is in its list: a block that grows fails here, not silently.
static_assert(sizeof(ParticleSimulation) == 4 * std::tuple_size_v<decltype(SIMULATION_WORDS)>);
static_assert(sizeof(ParticleAppearance) == 4 * std::tuple_size_v<decltype(APPEARANCE_WORDS)>);
static_assert(sizeof(ParticleFragmentWords) == 4 * std::tuple_size_v<decltype(FRAGMENT_WORDS)>);

// The offsets of the words a row packs straight (ParticleSimulation's seven), for the hint on a zero.
const size_t STRAIGHT_OFFSETS[] = { offsetof(ParticleSimulation, speed), offsetof(ParticleSimulation, speedVariation),
                                    offsetof(ParticleSimulation, lifetime), offsetof(ParticleSimulation, lifetimeVariation),
                                    offsetof(ParticleSimulation, restitution), offsetof(ParticleSimulation, friction),
                                    offsetof(ParticleSimulation, windResponseRate) };

// `straight` is whether the block holds words that rows write; `packName` is the function that packs the rest by hand.
template <class T, size_t Count>
std::string diffWords(const T& copy, const T& live, const std::array<Word, Count>& words, bool straight, const char* packName)
{
    std::string detail;
    int shown = 0;
    for (const Word& word : words)
    {
        uint32_t a = 0;
        uint32_t b = 0;
        std::memcpy(&a, reinterpret_cast<const unsigned char*>(&copy) + word.offset, sizeof a);
        std::memcpy(&b, reinterpret_cast<const unsigned char*>(&live) + word.offset, sizeof b);
        if (a == b) { continue; }
        if (shown++ < 4)
        {
            detail += std::string(detail.empty() ? "" : "; ") + word.name + ": copy " + fmtWord(a, word.isFloat ? 'f' : 'u') + ", live "
                    + fmtWord(b, word.isFloat ? 'f' : 'u');
            const bool byRow = straight && std::find(std::begin(STRAIGHT_OFFSETS), std::end(STRAIGHT_OFFSETS), word.offset) != std::end(STRAIGHT_OFFSETS);
            if (byRow)
            {
                detail += b == 0 ? " (the engine leaves it at zero: your rows do not write this field: a row is missing or crossed)" : "";
            }
            else
            {
                detail += std::string(" (packed by hand: compare that line of ") + packName + " with your copy)";
            }
        }
    }
    return detail;
}

void compareParticlePacking(Group& simulationGroup, Group& appearanceGroup, Group& fragmentGroup, const std::string& caseName,
                            const ParticleSettings& settings)
{
    const ParticleStep step{ 0.016f, 123u, 456u, 1u, 3u };
    std::string detail = diffWords(by_hand::packSimulation(settings, step), packSimulation(settings, step), SIMULATION_WORDS, true, "packSimulation");
    simulationGroup.Case(detail.empty(), "case '" + caseName + "'", detail);
    detail = diffWords(by_hand::packAppearance(settings, 1u), packAppearance(settings, 1u), APPEARANCE_WORDS, false, "packAppearance");
    appearanceGroup.Case(detail.empty(), "case '" + caseName + "'", detail);
    detail = diffWords(by_hand::packFragmentWords(settings), packFragmentWords(settings), FRAGMENT_WORDS, false, "packFragmentWords");
    fragmentGroup.Case(detail.empty(), "case '" + caseName + "'", detail);
}

void checkParticlePacking()
{
    Group simulation("particle packing: packSimulation against the copy");
    Group appearance("particle packing: packAppearance against the copy");
    Group fragment("particle packing: packFragmentWords against the copy");
    const auto compare = [&](const std::string& caseName, const ParticleSettings& settings) {
        compareParticlePacking(simulation, appearance, fragment, caseName, settings);
    };
    reseed(777u);
    compare("default", ParticleSettings{});
    for (const char* name : PRESET_NAMES) { compare(std::string("preset-") + name, presetSettings(name)); }
    const float specials[] = { 1e30f, -1e30f, NAN_VALUE, -0.0f };
    const char* const names[] = { "min", "max", "min-1", "max+1", "1e30", "-1e30", "nan", "-0" };
    for (const FloatMember& member : floatMembers())
    {
        const float values[] = { member.min, member.max, member.min - 1.0f, member.max + 1.0f,
                                 specials[0], specials[1], specials[2], specials[3] };
        for (int which = 0; which < 8; ++which)
        {
            ParticleSettings settings;
            member.get(settings) = values[which];
            compare(std::string(member.name) + "=" + names[which], settings);
        }
    }
    for (const IntMember& member : intMembers())
    {
        for (const int value : member.values)
        {
            ParticleSettings settings;
            member.get(settings) = value;
            compare(std::string(member.name) + "=" + std::to_string(value), settings);
        }
    }
    for (const BoolMember& member : boolMembers())
    {
        for (const bool value : { false, true })
        {
            ParticleSettings settings;
            member.get(settings) = value;
            compare(std::string(member.name) + "=" + (value ? "true" : "false"), settings);
        }
    }
    const float channelValues[] = { 0.0f, 1.0f, 0.5f, -1.0f, 1e30f, NAN_VALUE };
    const char* const channelNames[] = { "0", "1", "0.5", "-1", "1e30", "nan" };
    for (int which = 0; which < 2; ++which)
    {
        for (int channel = 0; channel < 4; ++channel)
        {
            for (int value = 0; value < 6; ++value)
            {
                ParticleSettings settings;
                (which == 0 ? settings.startColor : settings.endColor)[channel] = channelValues[value];
                compare(std::string(which == 0 ? "startColor" : "endColor") + "[" + std::to_string(channel) + "]="
                            + channelNames[value], settings);
            }
        }
    }
    for (const int slot : { 0, 3 })
    {
        for (const float time : { 0.0f, 0.5f, 1.0f })
        {
            for (const int count : { 0, 1, 3000 })
            {
                ParticleSettings settings;
                settings.emission.bursts[static_cast<size_t>(slot)] = EmissionBurst{ time, count };
                compare("burst" + std::to_string(slot) + "=" + std::to_string(time) + "," + std::to_string(count), settings);
            }
        }
    }
    for (int vector = 0; vector < 20; ++vector)
    {
        ParticleSettings settings;
        fillSeeded(settings);
        compare("random-" + std::to_string(vector), settings);
    }
    simulation.Finish();
    appearance.Finish();
    fragment.Finish();
}

bool drawParticles(bool live, ParticleState& state)
{
    return live ? pf::demos::particles::drawParticleSettings(state.settings, state.schedule, state.wind, state.checkOrder, state.verdict)
                : by_hand::drawParticleSettings(state.settings, state.schedule, state.wind, state.checkOrder, state.verdict);
}

bool drawGrass(bool live, GrassSettings& settings)
{
    if (live) { pf::demos::grass::drawWindResponse(settings); }
    else { by_hand::drawWindResponse(settings); }
    return false;
}

// The sliders, toggles and combos the particle panel draws, by label, for naming a draw-list difference.
const std::vector<KnownWidget>& particleKnown()
{
    static const std::vector<KnownWidget> known = [] {
        std::vector<KnownWidget> list;
        for (const char* label : { "Sort back to front", "Shape", "Shape size (m)", "Launch outward", "Rate (per s)", "Height (m)",
                                   "Speed (m/s)", "Speed variation", "Spread (deg)", "Lifetime (s)", "Lifetime variation", "Duration (s)",
                                   "Looping", "Prewarm (s)", "Gravity (m/s2)", "Drag (per s)", "Restitution", "Friction",
                                   "Enable local wind", "Wind response (per s)", "Source radius (m)", "Source lifetime (s)",
                                   "Source drift +X (m/s)", "Look", "Start size (m)", "End size (m)", "Blending", "Flipbook",
                                   "Soft intersection (m)", "Max particles", "Paused" })
        {
            list.push_back({ label, {} });
        }
        list.push_back({ "Start color", {}, "##X" });
        list.push_back({ "End color", {}, "##X" });
        return list;
    }();
    return known;
}

const std::vector<KnownWidget>& grassKnown()
{
    static const std::vector<KnownWidget> known = [] {
        std::vector<KnownWidget> list;
        for (const GrassWind& entry : GRASS_WIND) { list.push_back({ entry.label, { std::string(entry.node) } }); }
        return list;
    }();
    return known;
}

void checkPanels()
{
    Group grass("grass panel: drawWindResponse against the copy (text, then draw list)");
    reseed(9001u);
    const char* const modeNames[] = { "default", "all-min", "all-max", "seed1", "seed2", "seed3", "seed4", "seed5" };
    for (const bool legacy : { true, false })
    {
        for (int mode = 0; mode < 8; ++mode)
        {
            const GrassSettings settings = grassPanelSettings(mode, legacy);
            GrassSettings forCopy = settings;
            GrassSettings forLive = settings;
            comparePanel(grass, std::string(modeNames[mode]) + (legacy ? "-legacy" : "-blades"),
                         [&] { return drawGrass(false, forCopy); }, [&] { return drawGrass(true, forLive); }, GRASS_NODES,
                         legacy && mode == 0 ? "Front speed (x wind)" : nullptr, grassKnown());
        }
    }
    {
        GrassSettings forCopy;
        GrassSettings forLive;
        comparePanel(grass, "every tree node closed", [&] { return drawGrass(false, forCopy); },
                     [&] { return drawGrass(true, forLive); }, {}, nullptr, grassKnown());
    }
    grass.Finish();

    Group particles("particle panel: drawParticleSettings against the copy (text, then draw list)");
    reseed(9002u);
    std::vector<std::pair<std::string, ParticleSettings>> kinds;
    kinds.emplace_back("default", ParticleSettings{});
    for (const char* name : PRESET_NAMES) { kinds.emplace_back(std::string("preset-") + name, presetSettings(name)); }
    for (int mode = 1; mode < 8; ++mode)
    {
        ParticleSettings settings;
        fillPanel(settings, mode);
        kinds.emplace_back(modeNames[mode], settings);
    }
    bool firstCase = true;
    const auto both = [&](const std::string& caseName, const ParticleState& state, const std::vector<const char*>& open) {
        ParticleState forCopy = state;
        ParticleState forLive = state;
        comparePanel(particles, caseName, [&] { return drawParticles(false, forCopy); },
                     [&] { return drawParticles(true, forLive); }, open, firstCase ? "Sort back to front" : nullptr,
                     particleKnown());
        firstCase = false;
    };
    for (const int look : { 0, 1 })
    {
        for (const auto& [name, kind] : kinds)
        {
            ParticleState state;
            state.settings = kind;
            state.settings.lookKind = look;
            both("particles-" + name + "-look" + std::to_string(look), state, PARTICLE_HEADERS);
        }
    }
    {
        ParticleState state;
        state.settings = presetSettings("cover-test");
        state.settings.sortBackToFront = false;
        both("sort-off-covering", state, PARTICLE_HEADERS);
    }
    for (const char* verdict : { "Order: ok", "" })
    {
        ParticleState state;
        state.settings.sortBackToFront = true;
        state.verdict = verdict;
        both(std::string("sort-on-verdict-") + (verdict[0] ? "ok" : "empty"), state, PARTICLE_HEADERS);
    }
    {
        ParticleState state;
        WindSourceDescription first;
        first.driftVelocity.x = 0.4f;
        WindSourceDescription second;
        second.radialSpeed = 10.0f;
        state.wind.Emit(first);
        state.wind.Emit(second);
        both("two-wind-sources", state, PARTICLE_HEADERS);
    }
    for (const char* header : PARTICLE_HEADERS)
    {
        ParticleState state;
        state.settings.lookKind = LOOK_CURVES;
        both(std::string("only-") + header, state, { header });
    }
    particles.Finish();
    if (!g_printedSample) { std::printf("INFO: LogToBuffer gave no labelled line\n"); }
}

// Positive control for the names a draw-list difference gets: every known widget has a rectangle, and a point inside one is
// named by its label.
void checkNaming()
{
    Group placed("naming a draw-list difference: each known widget has a rectangle");
    GrassSettings grassSettings;
    ParticleState particleState;
    particleState.settings.lookKind = LOOK_CURVES;   // the curves look draws the Flipbook toggle; Chapter 21's look draws the colours
    ParticleState chapterState;
    for (const KnownWidget& widget : grassKnown())
    {
        ImRect rect;
        placed.Case(widgetRect([&] { return drawGrass(true, grassSettings); }, GRASS_NODES, widget, rect), widget.label,
                    "the test cannot place this slider: its rectangle could not be read");
    }
    for (const KnownWidget& widget : particleKnown())
    {
        ImRect rect;
        const bool inCurves = widgetRect([&] { return drawParticles(true, particleState); }, PARTICLE_HEADERS, widget, rect);
        const bool inChapter = widgetRect([&] { return drawParticles(true, chapterState); }, PARTICLE_HEADERS, widget, rect);
        placed.Case(inCurves || inChapter, widget.label, "the test cannot place this widget: its rectangle could not be read");
    }
    placed.Finish();

    ImRect rect;
    const KnownWidget& third = grassKnown()[2];
    const bool found = widgetRect([&] { return drawGrass(true, grassSettings); }, GRASS_NODES, third, rect);
    const Namer namer = makeNamer([&] { return drawGrass(true, grassSettings); }, GRASS_NODES, grassKnown());
    const std::string named = found ? namer(rect.Min.x + 1.0f, 0.5f * (rect.Min.y + rect.Max.y)) : std::string();
    check(found && named == "the widget '" + third.label + "'", "a point inside a slider's rectangle is named by its label",
          found ? "named: " + named : std::string("the third slider has no rectangle"));
    ImRect none;
    check(!widgetRect([&] { return drawGrass(true, grassSettings); }, GRASS_NODES, KnownWidget{ "No such widget", {} }, none),
          "a widget the panel does not draw has no rectangle", "widgetRect gave a rectangle for a widget that is not drawn");
}

// All 32 wind members, as words: what a typed value may have changed, the target or not.
std::vector<Named> grassWords(const GrassSettings& settings)
{
    std::vector<Named> out;
    for (const GrassWind& entry : GRASS_WIND) { putF(out, entry.name, settings.*(entry.member)); }
    return out;
}

void checkGrassTyped()
{
    Group group("grass typed input: each wind slider, the copy against the engine");
    for (const GrassWind& entry : GRASS_WIND)
    {
        // Four texts, and an infinity; the mid-range one is the midpoint of the range constant this test names.
        const std::vector<std::string> texts = { "1e30", "-1e30", "nan", "inf", midText(entry.range.min, entry.range.max) };
        GrassSettings startSettings;
        startSettings.surfaceModel = GRASS_SURFACE_LEGACY;   // the far highlight's block is enabled
        const std::vector<Named> start = grassWords(startSettings);
        bool reached = false;
        bool allFound = true;
        for (const std::string& text : texts)
        {
            Outcome outcomes[2];
            for (int live = 0; live < 2; ++live)
            {
                GrassSettings settings = startSettings;
                outcomes[live] = typedOutcome({ std::string(entry.node) }, entry.label, nullptr, text, GRASS_NODES,
                                              [&] { return drawGrass(live != 0, settings); },
                                              [&] { return grassWords(settings); }, true, entry.node);
            }
            compareOutcomes(group, std::string(entry.node) + "/" + entry.label + " typed " + text + " (member "
                            + entry.name + ")", outcomes[0], outcomes[1]);
            allFound = allFound && outcomes[0].found && outcomes[1].found;
            reached = reached || (outcomes[1].found && !sameWords(outcomes[1].words, start));
        }
        if (allFound)
        {
            group.Case(reached, std::string(entry.node) + "/" + entry.label + " positive control",
                       std::string("typing did not reach ") + entry.label);
        }
    }
    group.Finish();
}

struct SliderSpec
{
    const char* header;                  // for the label path; empty for none
    IdPath path;
    std::string label;
    float min;
    float max;
    int look;                            // the look the test draws it under
};

void checkParticlesTyped()
{
    Group group("particle typed input: each slider, the copy against the engine");
    // The member each slider edits is written beside it for the reader; the test reads every member afterwards.
    const std::vector<SliderSpec> sliders = {
#define PF_SLIDER(HEADER, LABEL, EXPR, LOW, HIGH, LOOK) { HEADER, {}, LABEL, LOW, HIGH, LOOK },
        PF_SLIDER("Shape", "Shape size (m)", shapeSize, 0.0f, 5.0f, 0)
        PF_SLIDER("Emitter", "Rate (per s)", emitRate, 0.0f, 100000.0f, 0)
        PF_SLIDER("Emitter", "Height (m)", emitterHeight, 0.0f, 10.0f, 0)
        PF_SLIDER("Emitter", "Speed (m/s)", speed, 0.0f, 30.0f, 0)
        PF_SLIDER("Emitter", "Speed variation", speedVariation, 0.0f, 1.0f, 0)
        PF_SLIDER("Emitter", "Spread (deg)", spreadDegrees, 0.0f, 180.0f, 0)
        PF_SLIDER("Emitter", "Lifetime (s)", lifetime, 0.1f, 10.0f, 0)
        PF_SLIDER("Emitter", "Lifetime variation", lifetimeVariation, 0.0f, 1.0f, 0)
        PF_SLIDER("Emission", "Duration (s)", emission.duration, 0.1f, 30.0f, 0)
        PF_SLIDER("Emission", "Prewarm (s)", prewarmSeconds, 0.0f, MAX_PREWARM_SECONDS, 0)
        PF_SLIDER("Forces", "Gravity (m/s2)", gravity, -5.0f, 20.0f, 0)
        PF_SLIDER("Forces", "Drag (per s)", drag, 0.0f, 5.0f, 0)
        PF_SLIDER("Forces", "Restitution", restitution, 0.0f, 1.0f, 0)
        PF_SLIDER("Forces", "Friction", friction, 0.0f, 1.0f, 0)
        PF_SLIDER("Local wind (Chapter 52)", "Wind response (per s)", windResponseRate, 0.0f, 10.0f, 0)
        PF_SLIDER("Local wind (Chapter 52)", "Source radius (m)", windRadius, 0.5f, 12.0f, 0)
        PF_SLIDER("Local wind (Chapter 52)", "Source lifetime (s)", windLifetime, 0.5f, 20.0f, 0)
        PF_SLIDER("Local wind (Chapter 52)", "Source drift +X (m/s)", windDrift, -2.0f, 2.0f, 0)
        PF_SLIDER("Look", "Start size (m)", startSize, 0.005f, 1.0f, 0)
        PF_SLIDER("Look", "End size (m)", endSize, 0.005f, 1.0f, 0)
        PF_SLIDER("Look", "Soft intersection (m)", softDistance, 0.0f, 1.0f, 0)
#undef PF_SLIDER
    };
    // Four texts into one widget, on both sides: every member compared, and the typing must have changed something.
    const auto runTexts = [&](const std::string& labelPath, const IdPath& path, const std::string& label, int look,
                              const std::vector<std::string>& texts, const std::string& place) {
        ParticleState startState;
        startState.settings.lookKind = look;
        const std::vector<Named> start = flatten(startState.settings);
        bool reached = false;
        bool allFound = true;
        for (const std::string& text : texts)
        {
            Outcome outcomes[2];
            for (int live = 0; live < 2; ++live)
            {
                ParticleState state;
                state.settings.lookKind = look;
                outcomes[live] = typedOutcome(path, label, nullptr, text, PARTICLE_HEADERS,
                                              [&] { return drawParticles(live != 0, state); },
                                              [&] { return flatten(state.settings); }, false, place);
            }
            compareOutcomes(group, labelPath + " typed " + text, outcomes[0], outcomes[1]);
            allFound = allFound && outcomes[0].found && outcomes[1].found;
            reached = reached || (outcomes[1].found && !sameWords(outcomes[1].words, start));
        }
        if (allFound) { group.Case(reached, labelPath + " positive control", "typing did not reach " + label); }
    };
    const auto runSlider = [&](const std::string& header, const IdPath& path, const std::string& label, float low,
                               float high, int look) {
        runTexts((header.empty() ? "" : header + "/") + label, path, label, look,
                 { "1e30", "-1e30", "nan", "inf", midText(low, high) }, header);
    };
    for (const SliderSpec& spec : sliders) { runSlider(spec.header, spec.path, spec.label, spec.min, spec.max, spec.look); }

    // The first burst's time slider: under the id the burst's PushID(0) makes.
    runSlider("Emission/Burst 0", { 0 }, "Burst time (s)", 0.0f, 1.0f, 0);

    // The curves look: the first two keys of each table, its life slider and (but the colour table) its value slider.
    struct Table
    {
        const char* name;
        const char* valueLabel;
        float maxValue;
    };
    const std::vector<Table> tables = {
        { "Particle size (m)", "Size (m)", MAX_PARTICLE_SIZE },
        { "Glow", "Glow (x color)", MAX_PARTICLE_GLOW },
        { "Coverage", "Coverage", MAX_PARTICLE_COVERAGE },
    };
    for (int key = 0; key < 2; ++key)
    {
        const std::string keyName = "Key " + std::to_string(key);
        // A default look's keys sit at 0 and 1, so each key's life may range over [0, 1].
        runSlider("Curves/Color/" + keyName, { std::string("Color"), key }, "Life (0-1)", 0.0f, 1.0f, 1);
        for (const Table& table : tables)
        {
            runSlider(std::string("Curves/") + table.name + "/" + keyName, { std::string(table.name), key }, "Life (0-1)",
                      0.0f, 1.0f, 1);
            runSlider(std::string("Curves/") + table.name + "/" + keyName, { std::string(table.name), key },
                      table.valueLabel, 0.0f, table.maxValue, 1);
        }
    }

    // Int sliders.
    const auto runInt = [&](const std::string& labelPath, const IdPath& path, const std::string& label, int low, int high) {
        runTexts(labelPath, path, label, 0, { "99999999", "-5", "nan", std::to_string((low + high) / 2) },
                 labelPath.substr(0, labelPath.rfind('/')));
    };
    runInt("Pool/Max particles", {}, "Max particles", 1024, 1 << 20);
    runInt("Emission/Burst 0/Burst count", { 0 }, "Burst count", 0, 1 << 16);
    group.Finish();
}

void checkToggles()
{
    Group group("particle toggles: each checkbox, the copy against the engine");
    struct Toggle
    {
        const char* label;
        int look;
        const char* header;   // the header it is drawn under
        std::function<bool&(ParticleState&)> get;
    };
    const std::vector<Toggle> toggles = {
        { "Sort back to front", 0, "", [](ParticleState& s) -> bool& { return s.settings.sortBackToFront; } },
        { "Launch outward", 0, "Shape", [](ParticleState& s) -> bool& { return s.settings.launchOutward; } },
        { "Looping", 0, "Emission", [](ParticleState& s) -> bool& { return s.settings.emission.looping; } },
        { "Enable local wind", 0, "Local wind (Chapter 52)", [](ParticleState& s) -> bool& { return s.settings.windEnabled; } },
        { "Flipbook", 1, "Look", [](ParticleState& s) -> bool& { return s.settings.flipbook; } },
        { "Paused", 0, "Pool", [](ParticleState& s) -> bool& { return s.settings.paused; } },
    };
    for (const Toggle& toggle : toggles)
    {
        Outcome outcomes[2];
        for (int live = 0; live < 2; ++live)
        {
            ParticleState state;
            state.settings.lookKind = toggle.look;
            Probe probe;
            probe.draw = [&] { return drawParticles(live != 0, state); };
            probe.open = PARTICLE_HEADERS;
            probe.findId = [&] { return widgetId({}, toggle.label); };
            probe.Frame();
            probe.Frame();
            const bool before = toggle.get(state);
            probe.Activate(false);
            for (int frame = 0; frame < 3; ++frame) { probe.Frame(); }
            outcomes[live].found = labelDrawn(probe.draw, PARTICLE_HEADERS, toggle.label);
            outcomes[live].drawn = outcomes[live].found;
            if (!outcomes[live].found) { outcomes[live].route = routeByTables(false, toggle.label, toggle.header); }
            outcomes[live].toggled = before != toggle.get(state);
            outcomes[live].words = flatten(state.settings);
            outcomes[live].returned = probe.returned;
        }
        compareOutcomes(group, std::string(toggle.label) + " toggled", outcomes[0], outcomes[1]);
    }
    group.Finish();
}

void checkColours()
{
    Group group("colour editors: typed into each channel, the copy against the engine");
    struct Editor
    {
        const char* label;
        IdPath path;
        int look;
        int channels;
        const char* header;   // the header it is drawn under (the curves' keys are nested: no route)
    };
    const std::vector<Editor> editors = {
        { "Start color", {}, 0, 4, "Look" },
        { "End color", {}, 0, 4, "Look" },
        { "Color", { std::string("Color"), 0 }, 1, 3, "Curves/Color" },
    };
    // The editors' three displays: float RGB and HSV, and the default 8-bit RGB, whose boxes take whole numbers.
    struct Display
    {
        const char* name;
        ImGuiColorEditFlags flags;
        ImGuiColorEditFlags data;
        std::vector<const char*> texts;
    };
    const std::vector<Display> displays = {
        { "float-rgb", ImGuiColorEditFlags_DisplayRGB, ImGuiColorEditFlags_Float, { "1e30", "-1e30", "nan", "inf", "0.25" } },
        { "float-hsv", ImGuiColorEditFlags_DisplayHSV, ImGuiColorEditFlags_Float, { "1e30", "-1e30", "nan", "inf", "0.25" } },
        { "uint8-rgb", ImGuiColorEditFlags_DisplayRGB, ImGuiColorEditFlags_Uint8, { "300", "-5", "nan", "128" } },
    };
    // A grey has no hue: typing a hue into it changes nothing, so the editors start on colours that are not grey.
    const auto colourful = [](ParticleSettings& settings, int look) {
        settings.lookKind = look;
        const float colour[4] = { 0.2f, 0.5f, 0.8f, 1.0f };
        std::copy(colour, colour + 4, settings.startColor);
        std::copy(colour, colour + 4, settings.endColor);
        settings.curves.color.keys[0].color = glm::vec3(0.2f, 0.5f, 0.8f);
    };
    for (const Editor& editor : editors)
    {
        for (const Display& display : displays)
        {
            for (int channel = 0; channel < editor.channels; ++channel)
            {
                const std::string name = std::string(editor.label) + " " + display.name + " ch" + std::to_string(channel);
                ParticleState startState;
                colourful(startState.settings, editor.look);
                const std::vector<Named> start = flatten(startState.settings);
                bool reached = false;
                bool allFound = true;
                for (const char* text : display.texts)
                {
                    Outcome outcomes[2];
                    for (int live = 0; live < 2; ++live)
                    {
                        ParticleState state;
                        colourful(state.settings, editor.look);
                        Probe probe;
                        setColourOptions(display.flags, display.data);
                        probe.draw = [&] { return drawParticles(live != 0, state); };
                        probe.open = PARTICLE_HEADERS;
                        probe.findId = [&] { return widgetId(editor.path, editor.label, COLOUR_INNER[channel]); };
                        outcomes[live].found = probe.Type(text);
                        if (outcomes[live].found)
                        {
                            outcomes[live].words = flatten(state.settings);
                            outcomes[live].returned = probe.returned;
                        }
                        else
                        {
                            outcomes[live].drawn = labelDrawn(probe.draw, PARTICLE_HEADERS, editor.label);
                            outcomes[live].route = routeByTables(false, editor.label, editor.header);
                        }
                    }
                    compareOutcomes(group, name + " typed " + text, outcomes[0], outcomes[1]);
                    allFound = allFound && outcomes[0].found && outcomes[1].found;
                    reached = reached || (outcomes[1].found && !sameWords(outcomes[1].words, start));
                }
                if (allFound) { group.Case(reached, name + " positive control", "typing did not reach " + name); }
            }
        }
    }
    group.Finish();
}

// Buttons: pressed in the copy and in the engine, from the same state. What each does is compared (Reset's return, Check
// order's flag, Play's and Stop's schedule, the emit buttons' wind sources), and the engine's own press must have done it.
void checkButtons()
{
    Group group("particle buttons: Reset, Check order, Play, Stop and the three emit buttons, the copy against the engine");
    struct ButtonCase
    {
        const char* label;
        void (*prepare)(ParticleState&);
        bool (*worked)(const ParticleState&, bool returned);
        const char* what;
    };
    const std::vector<ButtonCase> cases = {
        { "Reset", [](ParticleState&) {}, [](const ParticleState&, bool returned) { return returned; }, "the call returned true" },
        { "Check order", [](ParticleState& s) { s.settings.sortBackToFront = true; },
          [](const ParticleState& s, bool) { return s.checkOrder; }, "checkOrder was set" },
        { "Play", [](ParticleState& s) { s.schedule.Stop(); },
          [](const ParticleState& s, bool) { return s.schedule.IsPlaying(); }, "the schedule is playing" },
        { "Stop", [](ParticleState&) {}, [](const ParticleState& s, bool) { return !s.schedule.IsPlaying(); }, "the schedule stopped" },
        { "Emit swirl", [](ParticleState&) {}, [](const ParticleState& s, bool) { return s.wind.Count() == 1 && s.settings.windEnabled; },
          "one wind source was emitted and the wind switched on" },
        { "Emit gust", [](ParticleState&) {}, [](const ParticleState& s, bool) { return s.wind.Count() == 1 && s.settings.windEnabled; },
          "one wind source was emitted and the wind switched on" },
        { "Emit blast", [](ParticleState&) {}, [](const ParticleState& s, bool) { return s.wind.Count() == 1 && s.settings.windEnabled; },
          "one wind source was emitted and the wind switched on" },
    };
    for (const ButtonCase& buttonCase : cases)
    {
        Outcome outcomes[2];
        bool worked = false;
        for (int live = 0; live < 2; ++live)
        {
            ParticleState state;
            buttonCase.prepare(state);
            Probe probe;
            probe.draw = [&] { return drawParticles(live != 0, state); };
            probe.open = PARTICLE_HEADERS;
            probe.findId = [&] { return ImGui::GetID(buttonCase.label); };
            probe.Activate(false);
            for (int frame = 0; frame < 3; ++frame) { probe.Frame(); }
            Outcome& outcome = outcomes[live];
            outcome.found = labelDrawn(probe.draw, PARTICLE_HEADERS, buttonCase.label);
            outcome.drawn = outcome.found;
            outcome.returned = probe.returned;
            outcome.words = flatten(state.settings);
            putB(outcome.words, "checkOrder", state.checkOrder);
            putI(outcome.words, "wind.count", static_cast<int>(state.wind.Count()));
            putB(outcome.words, "schedule.playing", state.schedule.IsPlaying());
            putB(outcome.words, "schedule.finished", state.schedule.IsFinished());
            putI(outcome.words, "schedule.burstsFired", static_cast<int>(state.schedule.BurstsFired()));
            putF(outcome.words, "schedule.time", static_cast<float>(state.schedule.Time(state.settings.emission)));
            if (live != 0) { worked = buttonCase.worked(state, probe.returned); }
        }
        compareOutcomes(group, std::string(buttonCase.label) + " pressed", outcomes[0], outcomes[1]);
        group.Case(worked, std::string(buttonCase.label) + " positive control", std::string("pressing the engine's ") + buttonCase.label
                   + " button did not do its work (" + buttonCase.what + ")");
    }
    group.Finish();
}

void checkPresets()
{
    Group group("presets: SetPreset against the copy's keepWhatAPresetLeaves");
    reseed(4242u);
    std::vector<std::pair<std::string, ParticleSettings>> starts;
    starts.emplace_back("default", ParticleSettings{});
    starts.emplace_back("kept-sort-on", keptStart(true));
    starts.emplace_back("kept-sort-off", keptStart(false));
    for (int vector = 0; vector < 5; ++vector)
    {
        ParticleSettings seeded;
        fillSeeded(seeded);
        starts.emplace_back("seed-" + std::to_string(vector), seeded);
    }
    auto demo = std::make_unique<ParticlesDemo>();
    auto fresh = std::make_unique<ParticlesDemo>();
    int index = 0;
    for (const char* name : PRESET_NAMES)
    {
        for (const auto& [startName, start] : starts)
        {
            // Live: the settings are the start, then SetPreset.
            demo->m_settings = start;
            const bool known = demo->SetPreset(name);
            // Oracle: the preset on default settings, then the copy keeps what a preset leaves alone, then the index.
            fresh->m_settings = ParticleSettings{};
            fresh->SetPreset(name);
            ParticleSettings values = fresh->m_settings;
            by_hand::keepWhatAPresetLeaves(start, values);
            values.preset = index;
            std::string detail = diffSettings(values, demo->m_settings);
            if (!known) { detail = "SetPreset returned false for a preset the copy knows; " + detail; }
            group.Case(detail.empty(), std::string("preset '") + name + "' from start '" + startName + "'", detail);
        }
        ++index;
    }
    for (const auto& [startName, start] : starts)
    {
        demo->m_settings = start;
        const bool known = demo->SetPreset("nope");
        std::string detail = diffSettings(start, demo->m_settings);
        if (known) { detail = "SetPreset(\"nope\") returned true; " + detail; }
        group.Case(detail.empty(), "SetPreset(\"nope\") from start '" + startName + "'", detail.empty() ? detail : "changed settings: " + detail);
    }
    group.Finish();
}

void runCopyChecks()
{
    check(std::size(PRESET_NAMES) == 8, "the lesson's eight presets",
          "the test lists " + std::to_string(std::size(PRESET_NAMES)) + " preset names");
    check(GRASS_WIND.size() == 32, "the lesson's 32 wind sliders",
          "GRASS_WIND lists " + std::to_string(GRASS_WIND.size()) + " settings");
#if PF_TEST_STAGE >= 2
    // The copy's flatten() lists the 34 members of ParticleSettings: PARTICLE_NAMES, plus preset and emission.
    check(PARTICLE_NAMES.size() + 2 == 34, "the lesson's 34 settings members",
          "PARTICLE_NAMES lists " + std::to_string(PARTICLE_NAMES.size()) + " members besides preset and emission");
#endif
    checkGrassPacking();
    checkParticlePacking();
    checkPresets();
    checkPanels();
    checkGrassTyped();
    checkParticlesTyped();
    checkToggles();
    checkColours();
    checkButtons();
    checkNaming();
}

} // namespace
#endif

int main()
{
#if defined(_WIN32) && defined(_DEBUG)
    // An assertion prints and ends the run; no dialog waits.
    _set_error_mode(_OUT_TO_STDERR);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    for (int report : { _CRT_WARN, _CRT_ERROR, _CRT_ASSERT })
    {
        _CrtSetReportMode(report, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(report, _CRTDBG_FILE_STDERR);
    }
#endif
#if PF_TEST_COPY
    runCopyChecks();
#endif
#if PF_TEST_STAGE >= 1
    checkStage1();
#endif
#if PF_TEST_STAGE >= 2
    checkParticleTables();
    checkMachinery();
#endif
#if PF_TEST_STAGE >= 3
    checkKept();
#endif
#if PF_TEST_STAGE >= 4
    checkStage4();
#endif
    if (g_fails == 0)
    {
        std::printf("PASS: settings rows, stage %d (%d checks)\n", PF_TEST_STAGE, g_checks);
        return 0;
    }
    std::printf("FAIL: %d of %d checks, stage %d\n", g_fails, g_checks, PF_TEST_STAGE);
    return 1;
}
