///========================================================
/// @author Gary Yang
/// @brief  The supplied test of Chapters 64, 65 and 66: scripts on nodes, how they begin and end, and what they may not do
/// @copyright (C) Gary 2026
///========================================================
// The reader raises this with the checkpoints of Chapter 64: 0 before them, 5 when files, scripts and self are there, 6 with
// the ceiling, the step limit and the closed list of names, and 7 with exists, remove and ==. (Before Checkpoint 5 the class
// still changes its shape, so there is no stage.) Every stage runs the ones before it, too. No window is opened. The scripts
// are written into a folder of the test's own, which goes away at the end, and the test sets the files' times itself.
//
// Stage 8 belongs to Checkpoint 5 of Chapter 65: functions that the program offers to scripts. Stage 9 belongs to Checkpoint 6
// of Chapter 66: the last word of a script, levels, and what stays behind. Both read your own Hop.lua, in Assets/Scripts.
//
// Two mistakes in C++ end the whole program. To see them, start this program with one of these words:
//     panic    an error outside of lua_pcall
//     stack    values that nobody takes off Lua's stack (only Debug notices)
#define PF_TEST_STAGE 0   // raised at the checkpoints 5, 6 and 7 of Chapter 64, 5 of Chapter 65 and 6 of Chapter 66

#if PF_TEST_STAGE != 0 && (PF_TEST_STAGE < 5 || PF_TEST_STAGE > 9)
#error "This file knows the stages 0 and 5 to 9. Set PF_TEST_STAGE to one of them."
#endif

#include <iostream>

#if PF_TEST_STAGE >= 5

#include "PillowFort/Scene/Scene.h"
#include "PillowFort/Scripting/ScriptHost.h"

extern "C"
{
#include <lua.h>
#include <lauxlib.h>
}

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>
#if defined(_WIN32)
#include <crtdbg.h>
#endif

namespace {

using namespace pf::scene;
using namespace pf::scripting;

// ------------------------------------------------------------------------------------------------
// What a check says when it fails: what was asked, what was expected, and what came
// ------------------------------------------------------------------------------------------------
int g_failures = 0;
int g_checks   = 0;

void fail(std::string_view what, const std::string& expected, const std::string& came)
{
    ++g_failures;
    if (g_failures > 20) { return; }   // the rest is counted only
    std::cout << "FAIL: " << what << ": expected " << expected << ", came " << came << std::endl;
}

void checkAnswer(std::string_view what, bool expected, bool came)
{
    ++g_checks;
    if (came != expected) { fail(what, expected ? "yes" : "no", came ? "yes" : "no"); }
}

void checkCount(std::string_view what, std::size_t expected, std::size_t came)
{
    ++g_checks;
    if (came != expected) { fail(what, std::to_string(expected), std::to_string(came)); }
}

void checkText(std::string_view what, const std::string& expected, const std::string& came)
{
    ++g_checks;
    if (came != expected) { fail(what, "\"" + expected + "\"", "\"" + came + "\""); }
}

// Where only a part of the text is fixed: how it begins ("Hop.lua:4: "), and what has to be in it.
void checkError(std::string_view what, std::string_view begin, std::string_view inIt, const std::string& came)
{
    ++g_checks;
    if (!came.empty() && came.starts_with(begin) && came.find(inIt) != std::string::npos) { return; }
    fail(what, std::format("a text that begins with \"{}\" and has \"{}\" in it", begin, inIt), "\"" + came + "\"");
}

std::string wordsFor(glm::vec3 point) { return std::format("({}, {}, {})", point.x, point.y, point.z); }

void checkPoint(std::string_view what, glm::vec3 expected, glm::vec3 came)
{
    ++g_checks;
    if (glm::length(came - expected) < 0.001f) { return; }   // written so that a NaN fails
    fail(what, wordsFor(expected), wordsFor(came));
}

void checkRotation(std::string_view what, glm::quat expected, glm::quat came)
{
    ++g_checks;
    // q and -q are the same rotation. A rotation whose length is not 1 fails in the second half.
    if (std::abs(glm::dot(expected, came)) > 0.99999f && std::abs(glm::length(came) - 1.0f) < 0.00001f) { return; }
    const auto words = [](glm::quat q) { return std::format("w {}, x {}, y {}, z {}", q.w, q.x, q.y, q.z); };
    fail(what, words(expected), words(came));
}

void checkUnchanged(std::string_view what, const Transform& before, const Transform& after)
{
    ++g_checks;
    if (before.translation == after.translation && before.rotation == after.rotation && before.scale == after.scale) { return; }
    fail(what, "the node as it was, at " + wordsFor(before.translation),
         std::format("{}, rotation w {}, x {}, y {}, z {}", wordsFor(after.translation), after.rotation.w, after.rotation.x, after.rotation.y, after.rotation.z));
}

// ------------------------------------------------------------------------------------------------
// A folder with scripts, whose times the test sets, and a scene with a host
// ------------------------------------------------------------------------------------------------
std::filesystem::path g_folder;        // everything that is written lies below it
int                   g_folders = 0;

class Folder
{
public:
    Folder() : m_path(g_folder / std::to_string(++g_folders)) { std::filesystem::create_directories(m_path); }

    const std::filesystem::path& Path() const { return m_path; }

    void Write(const std::string& name, std::string_view text)
    {
        {
            std::ofstream file(m_path / name, std::ios::binary | std::ios::trunc);
            file.write(text.data(), static_cast<std::streamsize>(text.size()));
            if (!file) { fail("writing " + name, "a file", "none"); }
        }
        Touch(name);
    }

    void Touch(const std::string& name, std::chrono::seconds later = std::chrono::seconds(2))   // less than 0: an older time
    {
        m_time += later;
        std::filesystem::last_write_time(m_path / name, m_time);
    }

    void Remove(const std::string& name) { std::filesystem::remove(m_path / name); }

private:
    std::filesystem::path           m_path;
    std::filesystem::file_time_type m_time = std::filesystem::file_time_type::clock::now() - std::chrono::hours(48);
};

// Chapter 66 gives BeginAgain the scene. This asks the host which of the two it has, so the file compiles before and after that.
template <typename Host>
void beginAgain(Host& host, Scene& scene)
{
    if constexpr (requires { host.BeginAgain(scene); }) { host.BeginAgain(scene); }
    else                                                { host.BeginAgain(); }
}

struct World
{
    Folder     folder;
    Scene      scene;
    ScriptHost host;

    explicit World(const std::function<void(ScriptHost&)>& beforeOpen = {})   // Chapter 65 offers its functions there
    {
        if (beforeOpen) { beforeOpen(host); }
        const InitializationResult opened = host.Open(folder.Path());
        if (!opened) { fail("Open", "success", opened.message()); }
    }

    NodeHandle Add(const std::string& name, glm::vec3 place = glm::vec3(0.0f), NodeIndex parent = ROOT_NODE)
    {
        return scene.HandleOf(scene.AddNode(name, parent, { .translation = place }));
    }

    NodeHandle AddWith(const std::string& file, glm::vec3 place = glm::vec3(0.0f))   // a node with a script on it
    {
        const NodeHandle node = Add("Has " + file, place);
        host.Attach(node, file);
        return node;
    }

    void CheckStack(std::string_view when) { checkCount(std::format("values left on Lua's stack {}", when), 0, static_cast<std::size_t>(host.LeftOnStack())); }

    void Look(int times = 1)   // each call is more than 0.25 s after the last, so each really looks
    {
        for (int i = 0; i < times; ++i) { host.LookAtFiles(0.3f); }
        CheckStack("after LookAtFiles");
    }

    void Save(const std::string& name, std::string_view text)   // and wait until the host may have read it
    {
        folder.Write(name, text);
        Look(2);
    }

    void Frame(float seconds = 0.5f, int times = 1)
    {
        for (int i = 0; i < times; ++i)
        {
            host.Update(scene, seconds);
            scene.RemoveRequested();
            host.RemoveEnded(scene);
        }
        CheckStack("after Update");
    }

#if PF_TEST_STAGE >= 9
    void BeginAgain()
    {
        beginAgain(host, scene);
        CheckStack("after BeginAgain");
    }

    void Detach(NodeHandle node)
    {
        host.Detach(scene, node);
        CheckStack("after Detach");
    }
#endif

    void End(NodeHandle node)
    {
        scene.RemoveLater(node);
        checkCount("a node was asked for. How many had to stay?", 0, scene.RemoveRequested());
        host.RemoveEnded(scene);
    }

    const Transform& Local(NodeHandle node) const { return scene.GetNode(scene.Find(node)).local; }
    glm::vec3        At(NodeHandle node) const { return Local(node).translation; }

    std::string FileError(std::string_view name) const
    {
        for (const ScriptFile& file : host.Files()) { if (file.name == name) { return file.error; } }
        return "(the host has no such file)";
    }

    std::string ScriptError(NodeHandle node) const
    {
        for (const Script& script : host.Scripts())
        {
            if (script.node.index == node.index && script.node.generation == node.generation) { return script.error; }
        }
        return "(the host has no script on this node)";
    }

    int SelfOf(NodeHandle node) const
    {
        for (const Script& script : host.Scripts())
        {
            if (script.node.index == node.index && script.node.generation == node.generation) { return script.self; }
        }
        return NO_REFERENCE;
    }
};

// Beside every script that fails stands one that must not notice: it goes 1 m further with each call.
constexpr std::string_view WALK = R"lua(function update(self)
    local x, y, z = position(self.node)
    moveto(self.node, x + 1, y, z)
end
)lua";

// ------------------------------------------------------------------------------------------------
// Stage 5: files, scripts and self
// ------------------------------------------------------------------------------------------------
void testOneTurns()
{
    // By hand, without World: Attach comes before Open, and Open comes twice.
    Folder     folder;
    Folder     otherFolder;
    Scene      scene;
    ScriptHost host;
    folder.Write("Turn.lua", "function update(self, dt)\n    turn(self.node, 2 * dt)\nend\n");

    const glm::quat  tilted = glm::angleAxis(0.5f, glm::vec3(1.0f, 0.0f, 0.0f));
    const NodeIndex  parent = scene.AddNode("Parent", ROOT_NODE, { .rotation = glm::angleAxis(1.0f, glm::vec3(0.0f, 0.0f, 1.0f)) });
    const NodeHandle node   = scene.HandleOf(scene.AddNode("Turns", parent, { .translation = { 1.0f, 2.0f, 3.0f }, .rotation = tilted, .scale = glm::vec3(2.0f) }));
    host.Attach(node, "Turn.lua");
    host.Attach(node, "Turn.lua");
    checkAnswer("Open: did it work?", true, static_cast<bool>(host.Open(folder.Path())));
    checkAnswer("Open, a second time and with another folder: did it work?", true, static_cast<bool>(host.Open(otherFolder.Path())));
    checkCount("scripts, after the same file was given to one node twice", 1, host.Scripts().size());
    checkCount("files", 1, host.Files().size());

    host.LookAtFiles(0.0f);   // the very first look reads at once
    for (int frame = 0; frame < 60; ++frame) { host.Update(scene, 1.0f / 60.0f); }
    if (!host.Files().empty()) { checkText("the file's error", "", host.Files()[0].error); }
    if (!host.Scripts().empty()) { checkText("the script's error", "", host.Scripts()[0].error); }

    const Transform& local = scene.GetNode(scene.Find(node)).local;
    checkRotation("a tilted node, turned about its own +Y by 2 radians in 60 frames", tilted * glm::angleAxis(2.0f, glm::vec3(0.0f, 1.0f, 0.0f)), local.rotation);
    checkPoint("its place, which turn leaves alone", { 1.0f, 2.0f, 3.0f }, local.translation);
    checkPoint("its scale, which turn leaves alone", glm::vec3(2.0f), local.scale);
}

void testPlaces()
{
    World world;
    const NodeHandle parent = world.Add("Parent", { 10.0f, 0.0f, 0.0f });
    const NodeHandle child  = world.Add("Child", { 1.0f, 2.0f, 3.0f }, world.scene.Find(parent));
    world.host.Attach(child, "Place.lua");
    world.scene.UpdateWorldTransforms();
    world.Save("Place.lua", R"lua(function update(self, dt)
    local x, y, z = position(self.node)
    moveto(self.node, z, x + dt, y, "too", {}, "many")
end
)lua");
    world.Frame(0.25f);
    checkText("the script's error", "", world.ScriptError(child));
    checkPoint("position and moveto speak of the place seen from the parent; dt is 0.25", { 3.0f, 1.25f, 2.0f }, world.At(child));
    world.scene.UpdateWorldTransforms();
    checkPoint("its place in the world: has the scene been told that it moved?", { 13.0f, 1.25f, 2.0f }, glm::vec3(world.scene.GetNode(world.scene.Find(child)).world[3]));
}

void testOrder()
{
    // Whoever is called takes the next number from the counter.
    constexpr std::string_view NEXT = R"lua(function update(self)
    local counter = find("Counter")
    local number = position(counter) + 1
    moveto(counter, number, 0, 0)
    moveto(self.node, number, 0, 0)
end
)lua";
    World world;
    world.folder.Write("A.lua", NEXT);
    world.folder.Write("B.lua", NEXT);
    const NodeHandle counter = world.Add("Counter");
    const NodeHandle one     = world.Add("One");
    const NodeHandle two     = world.Add("Two");
    const NodeHandle three   = world.Add("Three");
    const NodeHandle four    = world.Add("Four");
    world.host.Attach(four, "A.lua");
    world.host.Attach(two, "B.lua");
    world.host.Attach(one, "A.lua");
    world.host.Attach(three, "B.lua");
    checkCount("files", 2, world.host.Files().size());
    checkCount("scripts", 4, world.host.Scripts().size());
    world.Look(2);

    world.Frame();
    checkPoint("attached first: called as number", { 1.0f, 0.0f, 0.0f }, world.At(four));
    checkPoint("attached second: called as number", { 2.0f, 0.0f, 0.0f }, world.At(two));
    checkPoint("attached third: called as number", { 3.0f, 0.0f, 0.0f }, world.At(one));
    checkPoint("attached fourth: called as number", { 4.0f, 0.0f, 0.0f }, world.At(three));

    world.End(two);
    const NodeHandle five = world.Add("Five");
    world.host.Attach(five, "B.lua");
    world.scene.EditLocal(world.scene.Find(counter)).translation = glm::vec3(0.0f);
    world.Frame();
    checkPoint("the second has ended. The first is called as number", { 1.0f, 0.0f, 0.0f }, world.At(four));
    checkPoint("the third is called as number", { 2.0f, 0.0f, 0.0f }, world.At(one));
    checkPoint("the fourth is called as number", { 3.0f, 0.0f, 0.0f }, world.At(three));
    checkPoint("a new one is called as number", { 4.0f, 0.0f, 0.0f }, world.At(five));

    world.host.Attach(five, "A.lua");
    world.scene.EditLocal(world.scene.Find(counter)).translation = glm::vec3(0.0f);
    world.Frame();
    checkPoint("two files on one node: the second one is called as number", { 5.0f, 0.0f, 0.0f }, world.At(five));
}

void testFileAndSelf()
{
    World world;
    world.folder.Write("Share.lua", R"lua(calls = 0
function start(self)
    self.step = position(self.node)
    self.frames = 0
end
function update(self)
    calls = calls + 1
    self.frames = self.frames + 1
    moveto(self.node, self.step, self.step * self.frames, calls)
end
)lua");
    std::vector<NodeHandle> nodes;
    for (int i = 0; i < 20; ++i) { nodes.push_back(world.AddWith("Share.lua", { static_cast<float>(i), 0.0f, 0.0f })); }
    checkCount("files, for twenty nodes with the same one", 1, world.host.Files().size());
    world.Look(2);
    world.Frame(0.5f, 3);
    for (int i = 0; i < 20; ++i)
    {
        // x and y come from self, so each node has its own. z comes from the file's name `calls`: all twenty count with it.
        const float step = static_cast<float>(i);
        checkPoint(std::format("node {} of 20, after 3 frames: its step, step x frames, calls of the file", i + 1), { step, 3.0f * step, static_cast<float>(41 + i) },
                   world.At(nodes[static_cast<std::size_t>(i)]));
    }
}

void testOneOfTwentyFails()
{
    World world;
    world.folder.Write("Share.lua", R"lua(calls = 0
function update(self, dt)
    calls = calls + 1
    local x, y = position(self.node)
    moveto(self.node, x, y + 1, calls)
    if x == 7 then trun(self.node, dt) end
end
)lua");
    std::vector<NodeHandle> nodes;
    for (int i = 0; i < 20; ++i) { nodes.push_back(world.AddWith("Share.lua", { static_cast<float>(i), 0.0f, 0.0f })); }
    world.Look(2);
    world.Frame(0.5f, 3);
    for (std::size_t i = 0; i < nodes.size(); ++i)
    {
        const bool fails = i == 7;
        checkText(std::format("the error of script {} of 20", i + 1), fails ? "Share.lua:6: attempt to call a nil value (global 'trun')" : "", world.ScriptError(nodes[i]));
        checkPoint(std::format("script {} of 20: how often it moved its node up in 3 frames", i + 1), { static_cast<float>(i), fails ? 1.0f : 3.0f, 0.0f },
                   glm::vec3(world.At(nodes[i]).x, world.At(nodes[i]).y, 0.0f));
    }
    checkPoint("calls in 3 frames: 20, and then 19 in each", { 19.0f, 3.0f, 58.0f }, world.At(nodes[19]));
    checkText("the file's error, when only a script failed", "", world.FileError("Share.lua"));

    // A new self for all, and the one that failed gets another chance.
    world.scene.EditLocal(world.scene.Find(nodes[7])).translation.x = 7.5f;
    beginAgain(world.host, world.scene);
    world.Frame();
    checkText("the error of script 8, after BeginAgain, with the cause gone", "", world.ScriptError(nodes[7]));
    checkPoint("script 8, after BeginAgain", { 7.5f, 2.0f, 0.0f }, glm::vec3(world.At(nodes[7]).x, world.At(nodes[7]).y, 0.0f));
}

void testTexts()
{
    struct Case
    {
        std::string line;
        std::string text;            // what is said after "T.lua:2: "
        bool        whole = true;    // is that all of it?
    };
    const std::vector<Case> cases{
        { "find(\"Nobody\")", "no node is called 'Nobody'", false },
        { "find(\"Twin\")", "more than one node is called 'Twin'", false },
        { "find(\"Gone\")", "no node is called 'Gone'", false },   // it has ended
        { "find(\"\")", "no node is called ''", false },          // the empty place that it left has no name
        { "find(nil)", "bad argument #1 to 'find' (string expected, got nil)" },
        { "turn(nil, 1)", "bad argument #1 to 'turn' (node expected, got nil)" },
        { "turn()", "bad argument #1 to 'turn' (node expected, got no value)" },
        { "turn(\"Box\", 1)", "bad argument #1 to 'turn' (node expected, got string)" },
        { "turn(0, 1)", "bad argument #1 to 'turn' (node expected, got number)" },
        { "turn({}, 1)", "bad argument #1 to 'turn' (node expected, got table)" },
        { "turn(self, 1)", "bad argument #1 to 'turn' (node expected, got table)" },
        { "turn(self.node)", "bad argument #2 to 'turn' (number expected, got no value)" },
        { "turn(self.node, {})", "bad argument #2 to 'turn' (number expected, got table)" },
        { "position(nil)", "bad argument #1 to 'position' (node expected, got nil)" },
        { "position(print)", "bad argument #1 to 'position' (node expected, got function)" },
        { "moveto(nil, 1, 2, 3)", "bad argument #1 to 'moveto' (node expected, got nil)" },
        { "moveto(self.node, 1, 2)", "bad argument #4 to 'moveto' (number expected, got no value)" },
        { "moveto(self.node, 1, nil, 3)", "bad argument #3 to 'moveto' (number expected, got nil)" },
        { "trun(self.node, 1)", "attempt to call a nil value (global 'trun')" },
        { "angel = 1", "there is no 'angel' in this file: write local, or self.angel" },
        { "local x = self.nothing + 1", "attempt to perform arithmetic on a nil value (field 'nothing')" },
    };

    World world;
    world.Add("Twin");
    world.Add("Twin");
    const NodeHandle node  = world.AddWith("T.lua", { 1.0f, 2.0f, 3.0f });
    const NodeHandle walks = world.AddWith("Walk.lua");
    world.End(world.Add("Gone"));   // as the last one, so that its place stays empty
    world.folder.Write("Walk.lua", WALK);
    const Transform before = world.Local(node);
    float           steps  = 0.0f;
    for (const Case& now : cases)
    {
        world.Save("T.lua", "function update(self, dt)\n    " + now.line + "\nend\n");
        checkText("the file's error, with the line " + now.line, "", world.FileError("T.lua"));
        world.Frame();
        steps += 1.0f;
        if (now.whole) { checkText("the line " + now.line, "T.lua:2: " + now.text, world.ScriptError(node)); }
        else           { checkError("the line " + now.line, "T.lua:2: ", now.text, world.ScriptError(node)); }
        checkUnchanged("the node, after the line " + now.line, before, world.Local(node));
        checkPoint("the script beside it, after the line " + now.line, { steps, 0.0f, 0.0f }, world.At(walks));
    }

    world.Save("T.lua", "function update(dt)\n    local angle = 2 * dt\nend\n");
    world.Frame();
    checkText("update(dt), without self", "T.lua:2: attempt to perform arithmetic on a table value (local 'dt')", world.ScriptError(node));
}

void testNumbers()
{
    const std::array<const char*, 4> calls{ "turn(self.node, values[dt])", "moveto(self.node, values[dt], 2, 3)", "moveto(self.node, 1, values[dt], 3)", "moveto(self.node, 1, 2, values[dt])" };
    const std::array<const char*, 4> places{ "#2 to 'turn'", "#2 to 'moveto'", "#3 to 'moveto'", "#4 to 'moveto'" };
    const std::array<const char*, 8> values{ "0/0", "-(0/0)", "math.huge", "-math.huge", "1e300", "-1e300", "1000001", "-1000001" };
    std::string list;
    for (const char* value : values) { list += std::string(value) + ", "; }

    World            world;
    const NodeHandle node = world.AddWith("N.lua", { 5.0f, 6.0f, 7.0f });
    for (std::size_t call = 0; call < calls.size(); ++call)
    {
        world.Save("N.lua", "values = { " + list + "1000000, -1000000 }\nfunction update(self, dt)\n    " + calls[call] + "\nend\n");
        const Transform before = world.Local(node);
        for (std::size_t value = 0; value < values.size(); ++value)
        {
            beginAgain(world.host, world.scene);
            world.Frame(static_cast<float>(value + 1));   // dt says which value it is
            const std::string what = std::format("{} with {}", calls[call], values[value]);
            checkText(what, std::format("N.lua:3: bad argument {} (not a number, or too large)", places[call]), world.ScriptError(node));
            checkUnchanged("the node, after " + what, before, world.Local(node));
        }
        for (std::size_t value = values.size(); value < values.size() + 2; ++value)   // a million is not beyond a million
        {
            beginAgain(world.host, world.scene);
            world.Frame(static_cast<float>(value + 1));
            checkText(std::format("{} with {}1000000", calls[call], value == values.size() ? "" : "-"), "", world.ScriptError(node));
        }
        world.scene.EditLocal(world.scene.Find(node)) = Transform{ .translation = { 5.0f, 6.0f, 7.0f } };
    }
}

void testErrorsWithoutText()
{
    struct Case
    {
        std::string line;
        std::string text;
        bool        whole = false;
    };
    const std::string       none = "an error without a text";
    const std::vector<Case> cases{
        { "error({})", none },
        { "error(print)", none },
        { "error(true)", none },
        { "error(self.node)", none },
        { "assert(false, {})", none },
        // An error while the first one is made into a text. From Checkpoint 6 on there is no setmetatable, and no such error.
        { "if setmetatable then error(setmetatable({}, { __tostring = function() error(\"inside\") end })) else error({}) end", none },
        { "error(error(\"the inner one\"))", "E.lua:2: the inner one", true },
        { "error(\"only this\", 0)", "only this", true },
        { "assert(false, \"told\")", "told" },
        // Nothing says what their text is. But a script that failed stands still, and `error` is where that is written down.
        { "error()", "" },
        { "error(42)", "" },
        { "error(\"\", 0)", none },
        { "error(\"\", 2)", none },                  // the caller is C++, which has no line to put before it
        { "error(\"\\0and more\", 0)", none },      // to C++ the text ends at the 0
    };

    World            world;
    const NodeHandle node  = world.AddWith("E.lua");
    const NodeHandle walks = world.AddWith("Walk.lua");
    world.folder.Write("Walk.lua", WALK);
    float steps = 0.0f;
    for (const Case& now : cases)
    {
        world.scene.EditLocal(world.scene.Find(node)).translation = glm::vec3(0.0f);
        world.Save("E.lua", "function update(self) local x = position(self.node) moveto(self.node, x + 1, 0, 0)\n    " + now.line + "\nend\n");
        checkText("the file's error, with the line " + now.line, "", world.FileError("E.lua"));
        world.Frame(0.5f, 3);
        steps += 3.0f;
        if (now.whole) { checkText("the line " + now.line, now.text, world.ScriptError(node)); }
        else           { checkError("the line " + now.line, "", now.text, world.ScriptError(node)); }
        checkPoint("calls in 3 frames, of a script that fails at the first: " + now.line, { 1.0f, 0.0f, 0.0f }, world.At(node));
        checkPoint("the script beside it, after the line " + now.line, { steps, 0.0f, 0.0f }, world.At(walks));
    }

    world.Save("E.lua", "error({})\nfunction update(self) end\n");
    checkError("error({}) while the file itself runs", "", none, world.FileError("E.lua"));
}

void testTenThousandFailures()
{
    World            world;
    const NodeHandle node  = world.AddWith("Bad.lua");
    const NodeHandle walks = world.AddWith("Walk.lua");
    world.folder.Write("Walk.lua", WALK);
    world.folder.Write("Bad.lua", R"lua(function update(self, dt)
    if dt == 1 then trun() end
    if dt == 2 then error({}) end
    if dt == 3 then error("a word") end
    turn(nil, dt)
end
)lua");
    world.Look(2);
    const std::array<std::string, 4> texts{ "Bad.lua:2: attempt to call a nil value (global 'trun')", "an error without a text", "Bad.lua:4: a word",
                                            "Bad.lua:5: bad argument #1 to 'turn' (node expected, got nil)" };
    const int before = g_failures;
    for (std::size_t i = 0; i < 10000 && g_failures == before; ++i)
    {
        beginAgain(world.host, world.scene);
        world.Frame(static_cast<float>(i % 4 + 1));
        checkError(std::format("failure {} of 10,000", i + 1), "", texts[i % 4], world.ScriptError(node));
    }
    if (g_failures == before) { checkPoint("the script beside it, after 10,000 frames", { 10000.0f, 0.0f, 0.0f }, world.At(walks)); }
#if PF_TEST_STAGE >= 6
    checkAnswer(std::format("10,000 failures: are {} bytes in use, less than 1 MB?", world.host.Bytes()), true, world.host.Bytes() < 1024 * 1024);
#endif

    // The same for files that are refused.
    for (std::size_t i = 0; i < 300 && g_failures == before; ++i)
    {
        world.Save("Bad.lua", i % 2 == 0 ? "function update(self\n" : "error({})\n");
        checkAnswer(std::format("refused file {} of 300: does the file have an error?", i + 1), true, !world.FileError("Bad.lua").empty());
    }
}

void testSaves()
{
    // x: how often start was called. y: the file's height. z: frames, counted in self.
    const auto text = [](int height) {
        return std::format("height = {}\n", height) + R"lua(function start(self)
    local x, y, z = position(self.node)
    moveto(self.node, x + 1, y, z)
    self.frames = 0
end
function update(self)
    self.frames = self.frames + 1
    moveto(self.node, position(self.node), height, self.frames)
end
)lua";
    };
    // `moveto(node, position(node), ...)`: only the last of several calls in a list gives all its numbers, so this one gives x.

    World            world;
    const NodeHandle node = world.AddWith("Save.lua");
    world.folder.Write("Save.lua", text(1));
    world.Look();   // one is enough for the first
    world.Frame(0.5f, 3);
    checkText("the script's error", "", world.ScriptError(node));
    checkPoint("starts, height, frames, after 3 frames", { 1.0f, 1.0f, 3.0f }, world.At(node));

    world.Save("Save.lua", text(3));
    world.Frame();
    checkPoint("after a save with height 3: starts, height, frames. self stays, and start is not called", { 1.0f, 3.0f, 4.0f }, world.At(node));

    struct Refused
    {
        const char* title;
        std::string text;
        std::string begin;
        std::string inIt;
    };
    const std::vector<Refused> refused{
        { "a mistake in line 2", "height = 9\nheight = = 9\nfunction update(self) end\n", "Save.lua:2: ", "" },
        { "a call of nothing at the top", "height = 9\n\ntrun()\nfunction update(self) end\n", "Save.lua:3: attempt to call a nil value (global 'trun')", "" },
        { "udpate", "function udpate(self) end\n", "", "there is no function update" },
        { "an update that is a number", "update = 5\n", "", "there is no function update" },
        { "an empty file", "", "", "there is no function update" },
        { "find at the top", "local it = find(\"Has Save.lua\")\nturn(it, 1)\nfunction update(self) end\n", "Save.lua:1: ", "may touch the scene" },
        { "half a file", text(9).substr(0, 60), "Save.lua:", "" },
    };
    float frames = 4.0f;
    for (const Refused& now : refused)
    {
        const Transform before = world.Local(node);
        world.Save("Save.lua", now.text);
        checkError(std::format("a save that is refused, {}: the file's error", now.title), now.begin, now.inIt, world.FileError("Save.lua"));
        checkUnchanged(std::format("a save that is refused, {}: the node, before the next frame", now.title), before, world.Local(node));
        const std::string error = world.FileError("Save.lua");
        world.Look(3);
        checkText(std::format("a save that is refused, {}: the error, three looks later", now.title), error, world.FileError("Save.lua"));
        world.Frame();
        frames += 1.0f;
        checkText(std::format("a save that is refused, {}: the script's error", now.title), "", world.ScriptError(node));
        checkPoint(std::format("a save that is refused, {}: the old text goes on. Starts, height, frames", now.title), { 1.0f, 3.0f, frames }, world.At(node));
    }

    // The others touch the scene, too. Here they get nothing that is a node, so either complaint is right.
    for (const char* line : { "turn(nil, 1)", "position(nil)", "moveto(nil, 1, 2, 3)" })
    {
        world.Save("Save.lua", std::string(line) + "\nfunction update(self) end\n");
        checkError(std::format("{} at the top of a file", line), "Save.lua:1: ", "", world.FileError("Save.lua"));
    }

    world.Save("Save.lua", text(5));
    checkText("a save that works, after all of these: the file's error", "", world.FileError("Save.lua"));
    world.Frame();
    checkPoint("a save that works, after all of these: starts, height, frames", { 1.0f, 5.0f, frames + 1.0f }, world.At(node));

    beginAgain(world.host, world.scene);
    world.Frame();
    checkPoint("after BeginAgain: starts, height, frames", { 2.0f, 5.0f, 1.0f }, world.At(node));
}

void testWhenAFileIsRead()
{
    const auto text = [](int height) { return std::format("function update(self) moveto(self.node, 0, {}, 0) end\n", height); };
    const auto height = [](const World& world, NodeHandle node) { return world.At(node).y; };
    World            world;
    const NodeHandle node = world.AddWith("When.lua");
    world.folder.Write("When.lua", text(1));
    world.Look();
    world.Frame();
    checkPoint("read at the very first look", { 0.0f, 1.0f, 0.0f }, world.At(node));

    // An editor that is still writing: the time is another one at each look.
    for (int i = 0; i < 6; ++i)
    {
        world.folder.Write("When.lua", i % 2 == 0 ? "function upd" : text(2));
        world.Look();
        world.Frame();
        checkText(std::format("the time moves between two looks, look {}: the file's error", i + 1), "", world.FileError("When.lua"));
        checkPoint(std::format("the time moves between two looks, look {}: the old text runs", i + 1), { 0.0f, 1.0f, 0.0f }, world.At(node));
    }
    world.Look();
    world.Frame();
    checkPoint("the time stood still for two looks: the new text runs", { 0.0f, 2.0f, 0.0f }, world.At(node));

    // An older file is put back, for example out of a copy or by git.
    world.folder.Write("When.lua", text(3));
    world.folder.Touch("When.lua", std::chrono::hours(-24));
    world.Look(2);
    world.Frame();
    checkPoint("a file with an older time is a new text, too", { 0.0f, 3.0f, 0.0f }, world.At(node));

    // 100 frames a second. Two looks are 0.25 s apart, so nothing can be read before that; after 0.6 s there were two.
    world.folder.Write("When.lua", text(4));
    for (int frame = 1; frame <= 60; ++frame)
    {
        world.host.LookAtFiles(0.01f);
        world.Frame(0.01f);
        if (frame == 20) { checkAnswer("0.2 s after a save: does the old text still run?", true, height(world, node) == 3.0f); }
    }
    checkAnswer("0.6 s after a save: does the new text run?", true, height(world, node) == 4.0f);

    // Some editors take the file away and put another one there.
    world.folder.Remove("When.lua");
    world.scene.EditLocal(world.scene.Find(node)).translation = glm::vec3(0.0f);
    world.Look(3);
    world.Frame();
    checkPoint("the file is not there for a moment: the old text runs", { 0.0f, 4.0f, 0.0f }, world.At(node));
    world.Save("When.lua", text(5));
    world.Frame();
    checkText("the file is there again: its error", "", world.FileError("When.lua"));
    checkPoint("the file is there again: the new text runs", { 0.0f, 5.0f, 0.0f }, world.At(node));

    // What Windows' Notepad may put before the first letter, and at the end of each line.
    const std::string mark = "\xEF\xBB\xBF";
    world.Save("When.lua", mark + text(6));
    world.Frame();
    checkText("a file with a UTF-8 mark: its error", "", world.FileError("When.lua"));
    checkPoint("a file with a UTF-8 mark runs", { 0.0f, 6.0f, 0.0f }, world.At(node));
    world.Save("When.lua", mark + "-- one\r\n-- two\r\nfunction update(self)\r\n    trun()\r\nend\r\n");
    world.Frame();
    checkText("a UTF-8 mark and Windows' line ends: is the line right?", "When.lua:4: attempt to call a nil value (global 'trun')", world.ScriptError(node));

    // A file that is not there at first.
    const NodeHandle waits = world.AddWith("Later.lua");
    world.Look(2);
    world.Frame();
    checkAnswer("a file that is not there: does it have an error?", true, !world.FileError("Later.lua").empty());
    checkPoint("a file that is not there: its node", glm::vec3(0.0f), world.At(waits));
    world.Save("Later.lua", text(7));
    world.Frame();
    checkText("the file came later: its error", "", world.FileError("Later.lua"));
    checkPoint("the file came later: its node", { 0.0f, 7.0f, 0.0f }, world.At(waits));
}

void testAfterAnError()
{
    // In update: self stays. y counts in self.
    World                      world;
    constexpr std::string_view GOOD = R"lua(function start(self) self.frames = 0 end
function update(self)
    self.frames = self.frames + 1
    moveto(self.node, 0, self.frames, 0)
end
)lua";
    const NodeHandle node = world.AddWith("U.lua");
    world.folder.Write("U.lua", GOOD);
    world.Look();
    world.Frame(0.5f, 2);
    world.Save("U.lua", "function update(self)\n    self.frames = self.frames + 10\n    trun()\nend\n");
    world.Frame(0.5f, 3);
    checkText("an error in update", "U.lua:3: attempt to call a nil value (global 'trun')", world.ScriptError(node));
    checkAnswer("an error in update: is self still there?", true, world.SelfOf(node) != NO_REFERENCE);
    world.Save("U.lua", "function update(self\n");
    world.Save("U.lua", GOOD);
    world.Frame();
    checkText("an error in update, a save that is refused, and one that works: the script's error", "", world.ScriptError(node));
    checkPoint("an error in update, a save that is refused, and one that works: frames 2 + 10 + 1, all in the same self", { 0.0f, 13.0f, 0.0f }, world.At(node));

    // In start: the half-made self goes, and update is not called.
    const std::string starts = R"lua(function start(self)
    self.tries = (self.tries or 0) + 1
    if position(self.node) == 0 then error("not yet") end
end
function update(self) moveto(self.node, 5, self.tries, 0) end
)lua";
    const NodeHandle late = world.AddWith("S.lua");
    world.Save("S.lua", starts);
    world.Frame(0.5f, 2);
    checkText("an error in start", "S.lua:3: not yet", world.ScriptError(late));
    checkAnswer("an error in start: is self gone?", true, world.SelfOf(late) == NO_REFERENCE);
    checkPoint("an error in start: is update called?", glm::vec3(0.0f), world.At(late));
    world.scene.EditLocal(world.scene.Find(late)).translation.x = 1.0f;
    world.Frame();
    checkPoint("an error in start, and the cause is gone: it stands still until its file is saved", { 1.0f, 0.0f, 0.0f }, world.At(late));
    world.Save("S.lua", starts);
    world.Frame(0.5f, 2);
    checkText("an error in start, then a save: the script's error", "", world.ScriptError(late));
    checkPoint("an error in start, then a save: a new self, whose tries are 1", { 5.0f, 1.0f, 0.0f }, world.At(late));
}

void testKeptFunctions()
{
    // self keeps a function of the old text. That function goes on with the names of the old text.
    World            world;
    const NodeHandle node = world.AddWith("Keep.lua");
    const auto       text = [](int amount) {
        return std::format("amount = {}\n", amount) + R"lua(function give() amount = amount + 10 return amount end
function start(self) self.give = give end
function update(self) moveto(self.node, self.give(), amount, 0) end
)lua";
    };
    world.folder.Write("Keep.lua", text(1));
    world.Look();
    world.Frame();
    checkPoint("a function kept in self: what it gives, and the file's amount", { 11.0f, 11.0f, 0.0f }, world.At(node));
    world.Save("Keep.lua", text(2));
    world.Frame(0.5f, 2);
    checkText("a function of the old text, after a save: the script's error", "", world.ScriptError(node));
    checkPoint("a function of the old text, after a save: what it gives, and the new amount", { 31.0f, 2.0f, 0.0f }, world.At(node));

    // A function of another file. Up to Checkpoint 5 both see Lua's own table _G; later nothing is left to pass it through.
    const NodeHandle borrows = world.AddWith("Borrow.lua");
    world.AddWith("Lend.lua");
    world.folder.Write("Lend.lua", "amount = 4\nfunction lent() return amount end\nif _G then _G.lentByLend = lent end\nfunction update(self) end\n");
    world.folder.Write("Borrow.lua", R"lua(amount = 100
function update(self)
    if not self.kept and _G then self.kept = _G.lentByLend end
    if self.kept then moveto(self.node, self.kept(), amount, 0) else moveto(self.node, 4, amount, 0) end
end
)lua");
    world.Look(2);
    world.Frame();
    checkText("a function of another file: the script's error", "", world.ScriptError(borrows));
    checkPoint("a function of another file uses the names of its own: its amount, and the caller's", { 4.0f, 100.0f, 0.0f }, world.At(borrows));
    world.Save("Lend.lua", "amount = 5\nfunction update(self) end\n");
    world.Frame();
    checkPoint("a function of another file, after that file was saved without it", { 4.0f, 100.0f, 0.0f }, world.At(borrows));
}

void testEndedNodes()
{
    const std::array<const char*, 3> calls{ "turn(self.other, dt)", "position(self.other)", "moveto(self.other, 1, 2, 3)" };
    const std::array<const char*, 3> names{ "turn", "position", "moveto" };
    for (std::size_t i = 0; i < calls.size(); ++i)
    {
        World            world;
        const NodeHandle other  = world.Add("Other");
        const NodeHandle keeper = world.AddWith("Keeper.lua");
        world.folder.Write("Keeper.lua", std::format("function start(self) self.other = find(\"Other\") end\nfunction update(self, dt)\n    {}\nend\n", calls[i]));
        world.Look();
        world.Frame();
        checkText(std::format("{}, while the node is there", calls[i]), "", world.ScriptError(keeper));

        world.End(other);
        const NodeHandle stranger = world.Add("Stranger", { 7.0f, 7.0f, 7.0f });
        checkCount("the place of the stranger is that of the node that ended", other.index, stranger.index);
        const Transform before = world.Local(stranger);
        world.Frame();
        checkText(std::format("{}, after the node ended and its place was used again", calls[i]),
                  std::format("Keeper.lua:3: bad argument #1 to '{}' (this node has ended)", names[i]), world.ScriptError(keeper));
        checkUnchanged("the stranger in that place", before, world.Local(stranger));
    }
}

void testAThousandNodes()
{
    World world;
    world.folder.Write("Walk.lua", WALK);
    const NodeHandle        group = world.Add("Group");
    const NodeHandle        stays = world.AddWith("Walk.lua");
    std::vector<NodeHandle> nodes;
    for (int i = 0; i < 1000; ++i)
    {
        nodes.push_back(world.Add("Below", glm::vec3(0.0f), world.scene.Find(group)));
        world.host.Attach(nodes.back(), "Walk.lua");
    }
    world.Look();
    world.Frame(0.5f, 2);
    checkPoint("the last of 1,000, after 2 frames", { 2.0f, 0.0f, 0.0f }, world.At(nodes.back()));
    world.End(group);
    checkCount("scripts, after the group with its 1,000 nodes ended", 1, world.host.Scripts().size());

    const NodeHandle fresh = world.Add("Fresh");
    world.Frame();
    checkPoint("a new node in a place where one with a script was", glm::vec3(0.0f), world.At(fresh));
    world.host.Attach(fresh, "Walk.lua");
    world.Frame();
    checkPoint("the same node, now with a script", { 1.0f, 0.0f, 0.0f }, world.At(fresh));
    checkPoint("the node that was there all the time, after 4 frames", { 4.0f, 0.0f, 0.0f }, world.At(stays));
}

void testTwoHosts()
{
    // Two scenes, two hosts and one folder. x: a number of the file, y: one of self.
    Folder folder;
    folder.Write("Count.lua", R"lua(calls = 0
function start(self) self.frames = 0 end
function update(self, dt)
    calls = calls + 1
    self.frames = self.frames + 1
    moveto(self.node, calls, self.frames, 0)
    if dt == 9 then trun() end
end
)lua");
    Scene      firstScene;
    Scene      secondScene;
    ScriptHost second;
    firstScene.AddNode("One more");   // so that the two nodes are not in the same place
    const NodeHandle inFirst  = firstScene.HandleOf(firstScene.AddNode("Node"));
    const NodeHandle inSecond = secondScene.HandleOf(secondScene.AddNode("Node"));
    const auto       firstAt  = [&] { return firstScene.GetNode(firstScene.Find(inFirst)).local.translation; };
    const auto       secondAt = [&] { return secondScene.GetNode(secondScene.Find(inSecond)).local.translation; };
    second.Attach(inSecond, "Count.lua");
    {
        ScriptHost first;
        first.Attach(inFirst, "Count.lua");
        checkAnswer("two hosts: did both open?", true, static_cast<bool>(first.Open(folder.Path())) && static_cast<bool>(second.Open(folder.Path())));
        first.LookAtFiles(0.3f);
        second.LookAtFiles(0.3f);
        for (int i = 0; i < 3; ++i)
        {
            first.Update(firstScene, 0.5f);
            second.Update(secondScene, 0.5f);
            first.Update(firstScene, 0.5f);
        }
        checkPoint("two hosts: the first, after 6 calls", { 6.0f, 6.0f, 0.0f }, firstAt());
        checkPoint("two hosts: the second, after 3 calls", { 3.0f, 3.0f, 0.0f }, secondAt());

        first.Update(firstScene, 9.0f);
        second.Update(secondScene, 0.5f);
        checkAnswer("two hosts: does the script of the first have an error?", true, !first.Scripts().empty() && !first.Scripts()[0].error.empty());
        checkText("two hosts: the error in the second, after one in the first", "", second.Scripts().empty() ? "(no script)" : second.Scripts()[0].error);
        checkPoint("two hosts: the second goes on", { 4.0f, 4.0f, 0.0f }, secondAt());
    }
    second.Update(secondScene, 0.5f);
    checkPoint("two hosts: the first one is closed, and the second goes on", { 5.0f, 5.0f, 0.0f }, secondAt());
}

// ------------------------------------------------------------------------------------------------
// Stage 6: memory, steps and names
// ------------------------------------------------------------------------------------------------
#if PF_TEST_STAGE >= 6
constexpr std::size_t MEGABYTE = 1024 * 1024;

std::string errorOf(const World& world, NodeHandle node, std::string_view file)   // the script's, or that of its file
{
    const std::string error = world.ScriptError(node);
    return error.empty() ? world.FileError(file) : error;
}

void testWithoutEnd()
{
    struct Trouble
    {
        const char*              title;
        const char*              line;
        std::vector<const char*> texts;   // one of them has to come
    };
    const std::vector<Trouble> troubles{
        { "a loop without end", "while true do end", { "a million steps, and no end" } },
        { "memory without end", "local s = \"x\" while true do s = s .. s end", { "no memory left" } },
        { "calls without end", "local function deeper() return 1 + deeper() end deeper()", { "no memory left", "a million steps, and no end", "stack overflow" } },
    };
    const std::string good = "function update(self) moveto(self.node, 9, 0, 0) end\n";

    for (const Trouble& trouble : troubles)
    {
        for (const std::string where : { "at the top", "in start", "in update" })
        {
            const std::string what = std::format("{} {}", trouble.title, where);
            World             world;
            world.folder.Write("Walk.lua", WALK);
            const NodeHandle before = world.AddWith("Walk.lua");
            const NodeHandle node   = world.AddWith("Bad.lua");
            const NodeHandle after  = world.AddWith("Walk.lua");
            const bool       atTop  = where == "at the top";
            world.folder.Write("Bad.lua", WALK);   // for the case "at the top": the version that has to stay
            if (atTop)
            {
                world.Look();
                world.Frame();
                world.Save("Bad.lua", std::string(trouble.line) + "\nfunction update(self) end\n");
            }
            else
            {
                const std::string body = std::string("(self)\n    ") + trouble.line + "\nend\n";
                world.folder.Write("Bad.lua", where == "in start" ? "function start" + body + "function update(self) end\n" : "function update" + body);
                world.Look();
                world.Frame();
            }

            // No memory in a call: the host's own words, for the whole file has lost what it kept. In a load nothing is lost, the
            // old version goes on, and the words are Lua's.
            const std::string error = errorOf(world, node, "Bad.lua");
            const auto        fits  = [&](std::string text) {
                if (text == "no memory left" && atTop) { return error == "not enough memory"; }
                return error.find(text) != std::string::npos;
            };
            checkAnswer(std::format("{}: is its text one of those that are allowed? It is \"{}\"", what, error), true, std::any_of(trouble.texts.begin(), trouble.texts.end(), fits));
            world.Frame(0.5f, 3);
            checkPoint(what + ": the script before it, after 4 frames", { 4.0f, 0.0f, 0.0f }, world.At(before));
            checkPoint(what + ": the script after it, after 4 frames", { 4.0f, 0.0f, 0.0f }, world.At(after));
            if (atTop) { checkPoint(what + ": the old version goes on", { 4.0f, 0.0f, 0.0f }, world.At(node)); }

            world.Save("Bad.lua", good);
            world.Frame();
            checkText(what + ", then a repaired file: its error", "", errorOf(world, node, "Bad.lua"));
            checkPoint(what + ", then a repaired file: does it run?", { 9.0f, 0.0f, 0.0f }, world.At(node));
        }
    }
}

void testLongButNotEndless()
{
    // Each call stays well below a million steps, and all together are far above it. The count begins anew with each call.
    World world;
    world.folder.Write("Long.lua", R"lua(function update(self)
    local sum = 0
    for i = 1, 150000 do sum = sum + i end
    local x = position(self.node)
    moveto(self.node, x + 1, 0, 0)
end
)lua");
    std::vector<NodeHandle> nodes;
    for (int i = 0; i < 4; ++i) { nodes.push_back(world.AddWith("Long.lua")); }
    world.Look();
    world.Frame(0.5f, 5);
    for (const NodeHandle node : nodes)
    {
        checkText("a long loop that ends, in 4 scripts and 5 frames: the script's error", "", world.ScriptError(node));
        checkPoint("a long loop that ends: calls in 5 frames", { 5.0f, 0.0f, 0.0f }, world.At(node));
    }
}

void testHoard()
{
    // The memory lies once in the file's names and once in self. In both cases saving a repaired file has to be enough.
    for (const std::string place : { "hoard", "self.hoard" })
    {
        World world;
        world.folder.Write("Walk.lua", WALK);
        const NodeHandle walks  = world.AddWith("Walk.lua");
        const NodeHandle hoards = world.AddWith("Hoard.lua");
        const NodeHandle shares = world.AddWith("Hoard.lua", { 100.0f, 0.0f, 0.0f });   // the same file, and nothing wrong here
        world.folder.Write("Hoard.lua", "hoard = {}\nfunction start(self) self.hoard = {} end\nfunction update(self)\n"
                                        "    local x, y, z = position(self.node)\n    moveto(self.node, x, y + 1, z)\n    if x == 100 then return end\n"
                                        "    local s = \"x\"\n    for i = 1, 20 do s = s .. s end\n    " + place + "[#" + place + " + 1] = s\nend\n");
        world.Look();
        world.Frame();
        checkText(place + ", with the first megabyte: its error", "", errorOf(world, hoards, "Hoard.lua"));
        checkAnswer(std::format("{}, with the first megabyte: does Bytes ({}) say so?", place, world.host.Bytes()), true, world.host.Bytes() > MEGABYTE);
        int frames = 1;
        for (; frames < 40 && errorOf(world, hoards, "Hoard.lua").empty(); ++frames)
        {
            world.Frame();
            checkAnswer(std::format("{}, frame {}: are {} bytes below the ceiling?", place, frames + 1, world.host.Bytes()), true, world.host.Bytes() <= ScriptMemory{}.ceiling);
        }
        checkError(place + " grows by a megabyte a frame", "", "no memory left", errorOf(world, hoards, "Hoard.lua"));

        checkText(place + ": the script's own error. One event, one red line, and that is the file's", "", world.ScriptError(hoards));

        // Has it let go of everything? Then there is room for another file, which needs about 4 MB for a moment.
        const NodeHandle needs = world.AddWith("Needs.lua");
        world.Save("Needs.lua", "function update(self)\n    local s = \"x\"\n    for i = 1, 21 do s = s .. s end\n    moveto(self.node, 1, 0, 0)\nend\n");
        world.Frame();
        ++frames;
        checkText(place + ": the error of another file, which needs memory afterwards", "", errorOf(world, needs, "Needs.lua"));
        checkPoint(place + ": another file, which needs memory afterwards, runs", { 1.0f, 0.0f, 0.0f }, world.At(needs));

        const float stoodAt = world.At(shares).y;
        world.Frame(0.5f, 3);
        checkPoint(place + ": the whole file rests, the other node with it", { 100.0f, stoodAt, 0.0f }, world.At(shares));
        checkPoint(place + ": the other file goes on", { static_cast<float>(frames + 3), 0.0f, 0.0f }, world.At(walks));

        world.Save("Hoard.lua", "function start(self) self.new = 1 end\nfunction update(self) moveto(self.node, 0, 0, self.new) end\n");
        world.Frame();
        checkText(place + ", then a repaired file: its error", "", errorOf(world, hoards, "Hoard.lua"));
        checkPoint(place + ", then a repaired file: start was called again, for the first node", { 0.0f, 0.0f, 1.0f }, world.At(hoards));
        checkPoint(place + ", then a repaired file: start was called again, for the second", { 0.0f, 0.0f, 1.0f }, world.At(shares));
    }
}

void testNames()
{
    const std::vector<std::string> closed{
        "_G", "_VERSION", "collectgarbage", "coroutine", "debug", "dofile", "getmetatable", "io", "load", "loadfile", "loadstring", "next", "os", "package", "pcall",
        "rawequal", "rawget", "rawlen", "rawset", "require", "select", "setmetatable", "string", "table", "unpack", "utf8", "warn", "xpcall" };
    World            world;
    const NodeHandle node  = world.AddWith("Names.lua");
    const NodeHandle walks = world.AddWith("Walk.lua");
    world.folder.Write("Walk.lua", WALK);
    std::string text;
    for (const std::string& name : closed) { text += std::format("if {0} ~= nil then error(\"{0} is open\") end\n", name); }
    text += R"lua(for i, name in ipairs({ assert, error, ipairs, pairs, print, tonumber, tostring, type, math.sin, find, position, moveto, turn }) do
    assert(type(name) == "function", "an allowed name is not a function: " .. i)
end
assert(math.pi > 3 and math.floor(2.5) == 2 and tonumber("12") == 12 and tostring(12) == "12")
for key, value in pairs({ one = 1 }) do assert(key == "one" and value == 1) end
function update(self) print("    a script prints", 1, nil, true, self.node) end
)lua";
    world.Save("Names.lua", text);
    checkText("what a script can and cannot name", "", world.FileError("Names.lua"));
    world.Frame();
    checkText("print, with five values", "", world.ScriptError(node));

    struct Case
    {
        const char* line;
        const char* text;
    };
    float steps = 1.0f;
    for (const Case& now : { Case{ "coroutine.yield()", "attempt to index a nil value (global 'coroutine')" }, Case{ "os.exit()", "attempt to index a nil value (global 'os')" },
                             Case{ "local s = \"x\" s = s:rep(1000000000)", "attempt to index a string value" } })
    {
        world.Save("Names.lua", std::format("function update(self)\n    {}\nend\n", now.line));
        world.Frame();
        steps += 1.0f;
        checkError(std::format("the line {}", now.line), "Names.lua:2: ", now.text, world.ScriptError(node));
        checkPoint(std::format("the script beside it, after the line {}", now.line), { steps, 0.0f, 0.0f }, world.At(walks));
    }
    world.Save("Names.lua", "function update(self) moveto(self.node, math.sin(0) + 1, 0, 0) end\n");
    world.Frame();
    checkText("math.sin(0) + 1: the script's error", "", world.ScriptError(node));
    checkPoint("math.sin(0) + 1", { 1.0f, 0.0f, 0.0f }, world.At(node));
}

void testBytes()
{
    World world;
    world.folder.Write("Quiet.lua", "function update(self, dt) turn(self.node, dt) end\n");
    world.folder.Write("Finds.lua", "function start(self) self.text = \"a text\" end\nfunction update(self) moveto(find(\"Target\"), 1, 2, 3) end\n");
    world.Add("Target");
    for (int i = 0; i < 20; ++i) { world.AddWith("Quiet.lua"); }
    world.Look();
    world.Frame(0.01f, 10);
    const std::size_t before = world.host.Bytes();
    world.Frame(0.01f, 1000);
    checkCount("bytes after 1,000 quiet frames", before, world.host.Bytes());

    // Values that are thrown away, and scripts that begin and end: both come back. If one of them stayed, it would be megabytes.
    const NodeHandle finds = world.AddWith("Finds.lua");
    std::size_t      most  = 0;
    world.Look(2);
    for (int i = 0; i < 20000; ++i)
    {
        const NodeHandle brief = world.Add("Short");
        world.host.Attach(brief, "Finds.lua");
        world.Frame(0.01f);
        world.scene.RemoveLater(brief);
        world.scene.RemoveRequested();
        world.host.RemoveEnded(world.scene);
        most = std::max(most, world.host.Bytes());
        if (i % 100 == 0) { beginAgain(world.host, world.scene); }
    }
    checkText("a script that finds a node in every frame: its error", "", world.ScriptError(finds));
    checkAnswer(std::format("20,000 scripts that began and ended: were the most bytes, {}, less than 1 MB?", most), true, most < MEGABYTE);
}

void testTwoCeilings()
{
    World rich;
    World poor;
    for (World* world : { &rich, &poor }) { world->folder.Write("Walk.lua", WALK); }
    const NodeHandle walks = rich.AddWith("Walk.lua");
    poor.AddWith("Walk.lua");
    const NodeHandle hoards = poor.AddWith("Hoard.lua");
    poor.folder.Write("Hoard.lua", "function start(self) local s = \"x\" while true do s = s .. s end end\nfunction update(self) end\n");
    rich.Look();
    poor.Look();
    rich.Frame();
    const std::size_t before = rich.host.Bytes();
    poor.Frame();
    checkError("two hosts: memory without end in one", "", "no memory left", errorOf(poor, hoards, "Hoard.lua"));
    checkCount("two hosts: bytes of the other", before, rich.host.Bytes());
    rich.Frame();
    checkPoint("two hosts: the other goes on", { 2.0f, 0.0f, 0.0f }, rich.At(walks));
}

// ------------------------------------------------------------------------------------------------
// Measured, not judged: these numbers belong to this computer
// ------------------------------------------------------------------------------------------------
double secondsOf(auto&& work)
{
    const auto start = std::chrono::steady_clock::now();
    work();
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

double secondsOfALoop(bool counted)   // straight in Lua, without the host: what does it cost that every step is counted?
{
    lua_State* state = luaL_newstate();
    if (state == nullptr || luaL_loadstring(state, "local sum = 0 for i = 1, 5000000 do sum = sum + i end") != LUA_OK)
    {
        fail("a loop straight in Lua", "a text that Lua reads", "none");
        if (state != nullptr) { lua_close(state); }
        return 0.0;
    }
    if (counted) { lua_sethook(state, [](lua_State*, lua_Debug*) {}, LUA_MASKCOUNT, 1000000); }
    int          status  = LUA_OK;
    const double seconds = secondsOf([&] { status = lua_pcall(state, 0, 0, 0); });
    checkCount("a loop straight in Lua: its status", static_cast<std::size_t>(LUA_OK), static_cast<std::size_t>(status));
    lua_close(state);
    return seconds;
}

void measure()
{
    {
        World world;
        world.folder.Write("Loop.lua", "function update(self) while true do end end\n");
        world.AddWith("Loop.lua");
        world.Look();
        const double seconds = secondsOf([&] { world.host.Update(world.scene, 0.5f); });
        std::cout << std::format("    a million steps, then the end: {:.2f} ms", 1000.0 * seconds) << std::endl;
    }
    {
        const double plain   = secondsOfALoop(false);
        const double counted = secondsOfALoop(true);
        std::cout << std::format("    five million rounds of a loop: {:.1f} ms, and {:.1f} ms when steps are counted", 1000.0 * plain, 1000.0 * counted) << std::endl;
    }
    {
        World world;
        world.folder.Write("Quiet.lua", "function update(self, dt) turn(self.node, dt) end\n");
        world.AddWith("Quiet.lua");
        world.Look();
        world.Frame();
        const std::size_t before = world.host.Bytes();
        for (int i = 0; i < 1000; ++i) { world.AddWith("Quiet.lua"); }
        world.Frame();
        const std::size_t after   = world.host.Bytes();
        const double      seconds = secondsOf([&] { for (int i = 0; i < 100; ++i) { world.host.Update(world.scene, 0.01f); } });
        std::cout << std::format("    one update that turns its node: {:.3f} microseconds; one more script: about {} bytes", seconds * 1.0e6 / (100.0 * 1001.0),
                                 after > before ? (after - before) / 1000 : 0) << std::endl;
    }
}
#endif   // PF_TEST_STAGE >= 6

// ------------------------------------------------------------------------------------------------
// Stage 7: exists, remove and ==
// ------------------------------------------------------------------------------------------------
#if PF_TEST_STAGE >= 7
void testExistsAndEquals()
{
    World            world;
    const NodeHandle other  = world.Add("Other");
    const NodeHandle keeper = world.AddWith("Keeper.lua");
    world.folder.Write("Keeper.lua", R"lua(local function number(answer) if answer then return 1 end return 0 end
function start(self)
    self.other = find("Other")
    self.again = find("Other")
end
function update(self)
    assert(self.other ~= self.node and self.other ~= nil and self.other ~= 1 and self.node == self.node)
    moveto(self.node, number(exists(self.other)), number(self.other == self.again), number(self.other == find("Other")))
end
)lua");
    world.Look();
    world.Frame();
    checkText("exists and ==: the script's error", "", world.ScriptError(keeper));
    checkPoint("a node that is there: exists, is equal to a second value, is equal to what find gives", { 1.0f, 1.0f, 1.0f }, world.At(keeper));

    world.End(other);
    const NodeHandle stranger = world.Add("Other");
    checkCount("the place of the new node is that of the node that ended", other.index, stranger.index);
    world.Frame();
    checkText("exists and == for a node that has ended: the script's error", "", world.ScriptError(keeper));
    checkPoint("a node that has ended: exists, is equal to a second value, is equal to the new node in its place", { 0.0f, 1.0f, 0.0f }, world.At(keeper));
}

void testTextsOfRemove()
{
    World            world;
    const NodeIndex  rig    = world.scene.AddNode("Rig");
    const NodeIndex  arm    = world.scene.AddNode("Arm", rig);
    const NodeIndex  camera = world.scene.AddNode("Eye", arm);
    const NodeHandle other  = world.Add("Other");
    world.scene.SetCamera(camera, world.scene.AddCamera(Camera{}));
    world.scene.SetActiveCamera(camera);
    const NodeHandle  node = world.AddWith("R.lua");
    const std::size_t all  = world.scene.LiveNodeCount();
    for (const std::string& name : { world.scene.GetNode(ROOT_NODE).name, std::string("Rig"), std::string("Arm"), std::string("Eye") })
    {
        world.Save("R.lua", std::format("function update(self)\n    remove(find(\"{}\"))\nend\n", name));
        world.host.Update(world.scene, 0.5f);
        checkError(std::format("remove \"{}\"", name), "R.lua:2: ", "this node has to stay", world.ScriptError(node));
        checkCount(std::format("remove \"{}\": did a request reach the scene?", name), 0, world.scene.RemoveRequested());
        checkCount(std::format("remove \"{}\": living nodes", name), all, world.scene.LiveNodeCount());
    }

    world.Save("R.lua", "function update(self)\n    remove(nil)\nend\n");
    world.Frame();
    checkText("remove(nil)", "R.lua:2: bad argument #1 to 'remove' (node expected, got nil)", world.ScriptError(node));
    world.Save("R.lua", "function update(self)\n    exists(nil)\nend\n");
    world.Frame();
    checkText("exists(nil)", "R.lua:2: bad argument #1 to 'exists' (node expected, got nil)", world.ScriptError(node));
    for (const char* line : { "remove(nil)", "exists(nil)" })
    {
        world.Save("R.lua", std::string(line) + "\nfunction update(self) end\n");
        checkError(std::format("{} at the top of a file", line), "R.lua:1: ", "", world.FileError("R.lua"));
    }

    world.Save("R.lua", "function start(self) self.other = find(\"Other\") end\nfunction update(self)\n    remove(self.other)\nend\n");
    beginAgain(world.host, world.scene);
    world.Frame();
    checkText("remove a node that may go", "", world.ScriptError(node));
    checkAnswer("is it still alive?", false, world.scene.Find(other) != INVALID_NODE);
    world.Frame();
    checkText("remove it again, a frame later", "R.lua:3: bad argument #1 to 'remove' (this node has ended)", world.ScriptError(node));
}

void testEndInTheMiddle()
{
    // Its own node, twice. It ends only in RemoveRequested, so up to there the script can use it.
    {
        World            world;
        const NodeHandle witness = world.Add("Witness");
        const NodeHandle node    = world.AddWith("Own.lua");
        const NodeHandle below   = world.Add("Below", glm::vec3(0.0f), world.scene.Find(node));
        const NodeHandle walks   = world.AddWith("Walk.lua");
        world.host.Attach(below, "Walk.lua");
        world.folder.Write("Walk.lua", WALK);
        world.folder.Write("Own.lua", R"lua(function update(self, dt)
    remove(self.node)
    remove(self.node)
    assert(exists(self.node), "gone too early")
    turn(self.node, dt)
    moveto(find("Witness"), 1, 2, 3)
end
)lua");
        world.Look();
        world.host.Update(world.scene, 0.5f);
        checkText("a script removes its own node twice, and goes on: its error", "", world.ScriptError(node));
        checkPoint("a script removes its own node, and goes on to its last line", { 1.0f, 2.0f, 3.0f }, world.At(witness));
        checkPoint("the script below it, in the same frame", { 1.0f, 0.0f, 0.0f }, world.At(below));
        checkCount("removed twice: how many had to stay?", 0, world.scene.RemoveRequested());
        world.host.RemoveEnded(world.scene);
        checkAnswer("removed by its own script: are it and what hangs below still there?", false, world.scene.Find(node) != INVALID_NODE || world.scene.Find(below) != INVALID_NODE);
        checkCount("scripts left", 1, world.host.Scripts().size());
        world.Frame();
        checkPoint("the script beside it, after 2 frames", { 2.0f, 0.0f, 0.0f }, world.At(walks));
    }

    // Somebody else's node, whose script comes earlier or later in the same frame. In both cases it still runs once.
    for (const bool later : { true, false })
    {
        const std::string when = later ? "a script that comes later" : "a script that came earlier";
        World             world;
        const NodeHandle  witness = world.Add("Witness");
        const NodeHandle  remover = world.Add("Remover");
        const NodeHandle  victim  = world.Add("Victim");
        const NodeHandle  walks   = world.Add("Walks");
        world.host.Attach(later ? remover : victim, later ? "Remover.lua" : "Victim.lua");
        world.host.Attach(later ? victim : remover, later ? "Victim.lua" : "Remover.lua");
        world.host.Attach(walks, "Walk.lua");
        world.folder.Write("Walk.lua", WALK);
        world.folder.Write("Remover.lua", "function start(self) remove(find(\"Victim\")) end\nfunction update(self) end\n");
        world.folder.Write("Victim.lua", "function update(self)\n    local w = find(\"Witness\")\n    moveto(w, position(w) + 1, 0, 0)\nend\n");
        world.Look();
        world.host.Update(world.scene, 0.5f);
        checkText("removing the node of " + when + ": the remover's error", "", world.ScriptError(remover));
        checkText("removing the node of " + when + ": the victim's error", "", world.ScriptError(victim));
        checkPoint("removing the node of " + when + ": how often it ran", { 1.0f, 0.0f, 0.0f }, world.At(witness));
        world.scene.RemoveRequested();
        world.host.RemoveEnded(world.scene);
        checkCount("removing the node of " + when + ": scripts left", 2, world.host.Scripts().size());
        world.Frame(0.5f, 2);
        checkPoint("removing the node of " + when + ": how often it ran, 2 frames later", { 1.0f, 0.0f, 0.0f }, world.At(witness));
        checkPoint("removing the node of " + when + ": the third script, after 3 frames", { 3.0f, 0.0f, 0.0f }, world.At(walks));
    }
}
#endif   // PF_TEST_STAGE >= 7

// ------------------------------------------------------------------------------------------------
// Stage 8 (Chapter 65): the program offers functions, and a script keeps only its own part
// ------------------------------------------------------------------------------------------------
#if PF_TEST_STAGE >= 8
std::filesystem::path g_program;   // this test's own file. From there we look for the project

std::string wordsFor(NodeHandle node) { return std::format("the node in place {} with the number {}", node.index, node.generation); }

void checkHandle(std::string_view what, NodeHandle expected, NodeHandle came)
{
    ++g_checks;
    if (came.index != expected.index || came.generation != expected.generation) { fail(what, wordsFor(expected), wordsFor(came)); }
}

void checkNumber(std::string_view what, float expected, float came, float allowed)
{
    ++g_checks;
    if (std::abs(came - expected) <= allowed) { return; }   // written so that a NaN fails
    fail(what, std::format("{} (or up to {} beside it)", expected, allowed), std::to_string(came));
}

// Hop.lua as the chapter ends it, and beside it the one from before: that keeps the ground, which is a copy.
constexpr std::string_view HOP = R"lua(height = 1.0
whole  = 3
function start(self)
    local x, y, z = position(self.node)
    self.time = math.atan(z, x)
    self.up   = 0
end
function update(self, dt)
    self.time = self.time + 3 * dt
    local left    = lives(self.node) or whole
    local up      = height * left / whole * math.abs(math.sin(self.time))
    local x, y, z = position(self.node)
    moveto(self.node, x, y - self.up + up, z)
    self.up = up
end
)lua";
constexpr std::string_view HOP_WITH_GROUND = R"lua(height = 1.0
function start(self)
    local x, y, z = position(self.node)
    self.ground = y
    self.time   = math.atan(z, x)
end
function update(self, dt)
    self.time = self.time + 3 * dt
    local x, _, z = position(self.node)
    moveto(self.node, x, self.ground + height * math.abs(math.sin(self.time)), z)
end
)lua";

World worldWithLives(const std::optional<double>& left)   // every node has so many. The number may change while scripts run
{
    return World([&left](ScriptHost& host) { host.Offer("lives", [&left](NodeHandle) { return left; }); });
}

void testOffer()
{
    std::vector<NodeHandle> asked;   // in this order
    World                   world([&asked](ScriptHost& host) {
        host.Offer("tenth", [](NodeHandle) -> std::optional<double> { return 0.1; });
        host.Offer("nothing", [](NodeHandle) -> std::optional<double> { return std::nullopt; });
        host.Offer("zero", [](NodeHandle) -> std::optional<double> { return 0.0; });
        host.Offer("huge", [](NodeHandle) -> std::optional<double> { return 1.0e300; });
        host.Offer("aNameThatIsLongerThanASmallTextMayBe", [&asked](NodeHandle node) -> std::optional<double> {
            asked.push_back(node);
            return 7.25;
        });
    });
    const NodeHandle first = world.Add("First");
    world.End(first);
    const NodeHandle node = world.AddWith("Ask.lua");   // in a place that was used before, so its number is not 0
    checkCount("the place of the node is that of one that ended", first.index, node.index);
    world.Save("Ask.lua", R"lua(local function check(what, expected, came)
    if came ~= expected then error(what .. ": expected " .. tostring(expected) .. ", came " .. tostring(came), 0) end
end
function start(self)
    check("a long name, asked in start", 7.25, aNameThatIsLongerThanASmallTextMayBe(self.node))
end
function update(self)
    check("a tenth", 0.1, tenth(self.node))
    check("no number", "nil", tostring(nothing(self.node)))
    check("nil or 3", 3, nothing(self.node) or 3)
    check("zero is a number", "number", type(zero(self.node)))
    check("zero", 0, zero(self.node))
    check("1e300", 1e300, huge(self.node))
    check("a long name, asked in update", 7.25, aNameThatIsLongerThanASmallTextMayBe(self.node))
    moveto(self.node, 1, 2, 3)
end
)lua");
    world.Frame();
    checkText("offered functions: the file's error", "", world.FileError("Ask.lua"));
    checkText("offered functions: the script's error", "", world.ScriptError(node));
    checkPoint("offered functions: did the script come to its last line?", { 1.0f, 2.0f, 3.0f }, world.At(node));
    checkCount("offered functions: how often was the long one asked, once in start and once in update?", 2, asked.size());
    for (const NodeHandle came : asked) { checkHandle("offered functions: which node was it asked about?", node, came); }
}

void testOfferRefuses()
{
    std::size_t      calls = 0;
    World            world([&calls](ScriptHost& host) {
        host.Offer("lives", [&calls](NodeHandle) -> std::optional<double> { ++calls; return 3.0; });
    });
    const NodeHandle other = world.Add("Other");
    const NodeHandle asks  = world.AddWith("Ask.lua");
    const NodeHandle walks = world.AddWith("Walk.lua");
    world.folder.Write("Walk.lua", WALK);
    world.Save("Ask.lua", "function start(self) self.other = find(\"Other\") end\nfunction update(self)\n    lives(self.other)\nend\n");
    world.Frame();
    checkText("lives, while the node is there", "", world.ScriptError(asks));
    checkCount("lives, while the node is there: calls", 1, calls);

    world.End(other);
    const NodeHandle stranger = world.Add("Stranger");
    checkCount("the place of the stranger is that of the node that ended", other.index, stranger.index);
    world.Frame();
    checkText("lives, after the node ended and its place was used again", "Ask.lua:3: bad argument #1 to 'lives' (this node has ended)", world.ScriptError(asks));
    checkCount("lives of a node that has ended: was the program asked?", 1, calls);

    struct Case
    {
        std::string line;
        std::string came;
    };
    float steps = 2.0f;
    for (const Case& now : { Case{ "lives(nil)", "nil" }, Case{ "lives()", "no value" }, Case{ "lives(\"Stranger\")", "string" }, Case{ "lives(1)", "number" }, Case{ "lives(self)", "table" } })
    {
        world.Save("Ask.lua", "function update(self)\n    " + now.line + "\nend\n");
        world.Frame();
        steps += 1.0f;
        checkText("the line " + now.line, std::format("Ask.lua:2: bad argument #1 to 'lives' (node expected, got {})", now.came), world.ScriptError(asks));
        checkCount("the line " + now.line + ": was the program asked?", 1, calls);
        checkPoint("the script beside it, after the line " + now.line, { steps, 0.0f, 0.0f }, world.At(walks));
    }

    // At the top of a file nobody has a node, so either complaint is right: about the node, or about the scene.
    world.Save("Ask.lua", "lives(nil)\nfunction update(self) end\n");
    checkError("lives(nil) at the top of a file", "Ask.lua:1: ", "", world.FileError("Ask.lua"));
    checkCount("lives(nil) at the top of a file: was the program asked?", 1, calls);
}

void testTwentyAsk()
{
    std::vector<NodeHandle> asked;
    World                   world([&asked](ScriptHost& host) {
        host.Offer("place", [&asked](NodeHandle node) -> std::optional<double> {
            asked.push_back(node);
            return 1.5 * node.index;
        });
    });
    world.folder.Write("Ask.lua", "function update(self)\n    local x, y = position(self.node)\n    moveto(self.node, place(self.node), y + 1, 0)\nend\n");
    std::vector<NodeHandle> nodes;
    for (int i = 0; i < 20; ++i) { nodes.push_back(world.AddWith("Ask.lua")); }
    world.Look();
    for (int frame = 1; frame <= 2; ++frame)
    {
        asked.clear();
        world.Frame();
        checkCount(std::format("twenty scripts ask, frame {}: calls", frame), 20, asked.size());
        for (std::size_t i = 0; i < nodes.size(); ++i)
        {
            if (i < asked.size()) { checkHandle(std::format("twenty scripts ask, frame {}: who was number {}?", frame, i + 1), nodes[i], asked[i]); }
            checkText(std::format("twenty scripts ask, frame {}: the error of script {}", frame, i + 1), "", world.ScriptError(nodes[i]));
            checkPoint(std::format("twenty scripts ask, frame {}: the answer for script {}, and its calls", frame, i + 1),
                       { 1.5f * static_cast<float>(nodes[i].index), static_cast<float>(frame), 0.0f }, world.At(nodes[i]));
        }
    }
}

void testOfferIsKept()
{
    // The function lies in self, or in a file's own name. In both cases it is still the program's.
    double           number = 1.0;
    World            world([&number](ScriptHost& host) { host.Offer("lives", [&number](NodeHandle) -> std::optional<double> { return number; }); });
    const NodeHandle node = world.AddWith("Keep.lua");
    const auto       text = [](int version) {
        return "function start(self) self.ask = lives end\nfunction update(self) moveto(self.node, self.ask(self.node), " + std::to_string(version) + ", 0) end\n";
    };
    world.folder.Write("Keep.lua", text(1));
    world.Look();
    world.Frame();
    checkPoint("an offered function that is kept in self: its number, and the file's version", { 1.0f, 1.0f, 0.0f }, world.At(node));
    number = 5.0;
    world.Save("Keep.lua", text(2));
    world.Frame();
    checkText("an offered function that is kept in self, after a save: the script's error", "", world.ScriptError(node));
    checkPoint("an offered function that is kept in self, after a save: its number, and the file's version", { 5.0f, 2.0f, 0.0f }, world.At(node));

    // A file may use the word for itself. That is its own affair.
    const NodeHandle own  = world.AddWith("Own.lua");
    const NodeHandle asks = world.AddWith("Asks.lua");
    world.folder.Write("Own.lua", "lives = 9\nfunction update(self) moveto(self.node, lives, 0, 0) end\n");
    world.folder.Write("Asks.lua", "function update(self) moveto(self.node, lives(self.node), 0, 0) end\n");
    world.Look(2);
    world.Frame();
    checkText("a file with a name of its own that is called like an offered function: its error", "", world.ScriptError(own));
    checkPoint("a file with a name of its own that is called like an offered function", { 9.0f, 0.0f, 0.0f }, world.At(own));
    checkText("the file beside it: its script's error", "", world.ScriptError(asks));
    checkPoint("the file beside it asks the program", { 5.0f, 0.0f, 0.0f }, world.At(asks));
}

void testTwoHostsOffer()
{
    World            one([](ScriptHost& host) {
        host.Offer("lives", [](NodeHandle) -> std::optional<double> { return 1.0; });
        host.Offer("only", [](NodeHandle) -> std::optional<double> { return 1.0; });
    });
    World            two([](ScriptHost& host) { host.Offer("lives", [](NodeHandle) -> std::optional<double> { return 2.0; }); });
    const NodeHandle inOne  = one.AddWith("Ask.lua");
    const NodeHandle inTwo  = two.AddWith("Ask.lua");
    const NodeHandle asksIt = two.AddWith("Only.lua");
    for (World* world : { &one, &two })
    {
        world->folder.Write("Ask.lua", "function update(self) moveto(self.node, position(self.node) + lives(self.node), 0, 0) end\n");
        world->folder.Write("Only.lua", "function update(self)\n    only(self.node)\nend\n");
        world->Look();
    }
    one.Frame();
    two.Frame(0.5f, 2);
    one.Frame();
    checkPoint("two hosts offer the same name: the first, 2 x 1", { 2.0f, 0.0f, 0.0f }, one.At(inOne));
    checkPoint("two hosts offer the same name: the second, 2 x 2", { 4.0f, 0.0f, 0.0f }, two.At(inTwo));
    checkText("a function that only the other host offers", "Only.lua:2: attempt to call a nil value (global 'only')", two.ScriptError(asksIt));
}

// The text of a script of the project: we go up from here, and from this program, to the folder with premake5.lua.
std::string readersScript(const std::string& name)
{
    for (const std::filesystem::path& from : { std::filesystem::current_path(), std::filesystem::absolute(g_program).parent_path() })
    {
        for (std::filesystem::path folder = from; folder.has_relative_path(); folder = folder.parent_path())
        {
            if (!std::filesystem::exists(folder / "premake5.lua")) { continue; }
            const std::filesystem::path path = folder / "Assets" / "Scripts" / name;
            std::ifstream               file(path, std::ios::binary);
            if (!file) { fail("reading your " + name, "a file", "none, at " + path.string()); }
            return std::string(std::istreambuf_iterator<char>(file), {});
        }
    }
    fail("looking for your " + name, "a folder with premake5.lua above this program", "none");
    return {};
}

struct Range
{
    float lowest  = 0.0f;
    float highest = 0.0f;

    float Height() const { return highest - lowest; }
};

Range hop(World& world, NodeHandle node, int frames = 4000)   // 4 seconds in steps of 0.001 s: more than one whole hop
{
    Range range{ world.At(node).y, world.At(node).y };
    for (int i = 0; i < frames; ++i)
    {
        world.host.Update(world.scene, 0.001f);
        range.lowest  = std::min(range.lowest, world.At(node).y);
        range.highest = std::max(range.highest, world.At(node).y);
    }
    return range;
}

void intoTheAir(World& world, NodeHandle node, const Range& range)   // on, until it is above the middle of its hop
{
    for (int i = 0; i < 4000 && world.At(node).y < 0.5f * (range.lowest + range.highest); ++i) { world.host.Update(world.scene, 0.001f); }
}

void checkHop(const std::string& name, std::string_view text)
{
    std::optional<double> left  = 3.0;
    World                 world = worldWithLives(left);
    const glm::vec3       place(3.0f, 1.0f, 4.0f);
    const NodeHandle      node = world.AddWith("Hop.lua", place);
    world.folder.Write("Hop.lua", text);
    world.Look();
    Range range = hop(world, node);
    checkText(name + ": the file's error", "", world.FileError("Hop.lua"));
    checkText(name + ": the script's error", "", world.ScriptError(node));
    if (g_failures != 0) { return; }

    const float height = range.Height();
    checkAnswer(std::format("{}: it stood at y = 1, and is now between {} and {}. Does it hop? (`height` may be any number but 0)", name, range.lowest, range.highest), true, height > 0.05f);
    const float allowed = 0.01f + 0.003f * height;   // 0.001 s are up to 1.5 mm for each metre of height
    checkAnswer(std::format("{}: it is between {} and {}. Is one of the two the ground, y = 1?", name, range.lowest, range.highest), true,
                std::min(std::abs(range.lowest - place.y), std::abs(range.highest - place.y)) <= allowed);

    // Somebody drags it, while it is in the air.
    const float ground = range.lowest;
    intoTheAir(world, node, range);
    world.scene.EditLocal(world.scene.Find(node)).translation += glm::vec3(10.0f, 2.0f, -20.0f);
    range = hop(world, node);
    checkNumber(name + ": the lowest point, after it was dragged up by 2", ground + 2.0f, range.lowest, allowed);
    checkNumber(name + ": how high it hops, after it was dragged up by 2", height, range.Height(), allowed);
    checkPoint(name + ": x and z, after it was dragged there", { place.x + 10.0f, 0.0f, place.z - 20.0f }, { world.At(node).x, 0.0f, world.At(node).z });

    // Its lives change while it is in the air. It asks in every call, so self stays the same all the time.
    struct Case
    {
        const char*           title;
        std::optional<double> left;
        float                 share;
    };
    for (const Case& now : { Case{ "1 of 3 lives", 1.0, 1.0f / 3.0f }, Case{ "healed: 3 of 3 lives", 3.0, 1.0f }, Case{ "2 of 3 lives", 2.0, 2.0f / 3.0f },
                             Case{ "no lives at all (nil): as with all three", std::nullopt, 1.0f } })
    {
        intoTheAir(world, node, range);
        left  = now.left;
        hop(world, node, 1);   // from here on with the new number
        range = hop(world, node);
        checkText(std::format("{}, {}: the script's error", name, now.title), "", world.ScriptError(node));
        checkNumber(std::format("{}, {}: how high it hops", name, now.title), now.share * height, range.Height(), allowed);
        checkNumber(std::format("{}, {}: the lowest point", name, now.title), ground + 2.0f, range.lowest, allowed);
    }
    world.CheckStack("after many hops");
}

void testHop()
{
    checkHop("the test's own Hop.lua", HOP);

    // Can this test see the old fault at all? A script that keeps its ground falls back to it.
    std::optional<double> left  = 3.0;
    World                 world = worldWithLives(left);
    const NodeHandle      node  = world.AddWith("Ground.lua", { 3.0f, 1.0f, 4.0f });
    world.folder.Write("Ground.lua", HOP_WITH_GROUND);
    world.Look();
    const Range range = hop(world, node);
    intoTheAir(world, node, range);
    world.scene.EditLocal(world.scene.Find(node)).translation.y += 2.0f;
    checkText("the script with self.ground: its error", "", world.ScriptError(node));
    world.host.Update(world.scene, 0.001f);
    checkNumber("the script with self.ground: the lowest point, after it was dragged up by 2. It falls back", range.lowest, hop(world, node).lowest, 0.01f);
}

void testReadersHop()
{
    const std::string text = readersScript("Hop.lua");
    if (g_failures == 0) { checkHop("your Hop.lua", text); }
}

void testDrift()
{
    // Each frame takes the old part out and puts the new one in, and each rounds. With 0 lives there is no part: that is the ground.
    std::optional<double> left  = 3.0;
    World                 world = worldWithLives(left);
    const NodeHandle      node  = world.AddWith("Hop.lua", { 3.0f, 1.0f, 1.0f });
    world.folder.Write("Hop.lua", HOP);
    world.Look();
    for (int i = 0; i < 200000; ++i) { world.host.Update(world.scene, 1.0f / 60.0f); }
    left = 0.0;
    world.host.Update(world.scene, 1.0f / 60.0f);
    checkText("200,000 frames: the script's error", "", world.ScriptError(node));
    checkNumber("the ground after 200,000 frames", 1.0f, world.At(node).y, 0.001f);
    std::cout << std::format("    after 200,000 frames the ground is off by {:.4f} mm", 1000.0f * (world.At(node).y - 1.0f)) << std::endl;
}

double microsecondsForACall(std::string_view update, std::size_t scripts)
{
    const std::optional<double> left  = 3.0;
    World                       world = worldWithLives(left);
    world.folder.Write("Ask.lua", std::format("function start(self) self.x = 1 end\nfunction update(self) {} end\n", update));
    for (std::size_t i = 0; i < scripts; ++i) { world.AddWith("Ask.lua"); }
    world.Look();
    world.Frame();
    const std::size_t frames  = 20000 / scripts;
    const double      seconds = secondsOf([&] { for (std::size_t i = 0; i < frames; ++i) { world.host.Update(world.scene, 0.01f); } });
    checkText("measuring: the script's error", "", world.host.Scripts()[0].error);
    return 1.0e6 * seconds / static_cast<double>(frames * scripts);
}

void measureOffer()
{
    for (const std::size_t scripts : { std::size_t{ 1 }, std::size_t{ 100 }, std::size_t{ 1000 } })
    {
        std::cout << std::format("    {} script(s), one update: {:.3f} microseconds, and {:.3f} with one question to the program", scripts,
                                 microsecondsForACall("local x = 1", scripts), microsecondsForACall("local x = lives(self.node)", scripts)) << std::endl;
    }
    std::cout << std::format("    100 scripts, one update: {:.3f} microseconds with self.x, and {:.3f} with position(self.node)",
                             microsecondsForACall("local x = self.x", 100), microsecondsForACall("local x = position(self.node)", 100)) << std::endl;
}
#endif   // PF_TEST_STAGE >= 8

// ------------------------------------------------------------------------------------------------
// Stage 9 (Chapter 66): the last word of a script, a level that ends, and what stays behind
// ------------------------------------------------------------------------------------------------
#if PF_TEST_STAGE >= 9
// What Log::error writes goes in here, as long as this one lives, and not into the console.
class Listener
{
public:
    Listener() : m_before(std::cerr.rdbuf(m_text.rdbuf())) {}
    ~Listener() { std::cerr.rdbuf(m_before); }
    Listener(const Listener&)            = delete;
    Listener& operator=(const Listener&) = delete;

    std::string Text() const { return m_text.str(); }

private:
    std::ostringstream m_text;
    std::streambuf*    m_before;
};

// Each of the three functions leaves its own mark. y: how often start was called. z: how often update was called. And stop
// speaks to the node "Stops". x there: how often it was called. y there: the number that the last one has kept in its self.
constexpr std::string_view COUNT = R"lua(function start(self)
    local x, y, z = position(self.node)
    moveto(self.node, x, y + 1, z)
    self.mine = x
end
function update(self)
    local x, y, z = position(self.node)
    moveto(self.node, x, y, z + 1)
end
function stop(self)
    local stops = find("Stops")
    moveto(stops, position(stops) + 1, self.mine, 0)
end
)lua";

constexpr std::string_view STOP_OF_HOP = R"lua(function stop(self)
    local x, y, z = position(self.node)
    moveto(self.node, x, y - self.up, z)
end
)lua";

void testStop()
{
    World            world;
    const NodeHandle stops = world.Add("Stops");
    const NodeHandle one   = world.AddWith("Count.lua", { 1.0f, 0.0f, 0.0f });
    const NodeHandle two   = world.AddWith("Count.lua", { 2.0f, 0.0f, 0.0f });
    const NodeHandle three = world.AddWith("Count.lua", { 3.0f, 0.0f, 0.0f });
    world.folder.Write("Count.lua", COUNT);
    world.Look();
    world.Frame(0.5f, 2);
    checkText("three scripts with start, update and stop: the first one's error", "", world.ScriptError(one));
    checkPoint("after 2 frames: x, starts, updates", { 1.0f, 1.0f, 2.0f }, world.At(one));
    checkPoint("after 2 frames: was stop called?", glm::vec3(0.0f), world.At(stops));

    world.Detach(two);
    checkPoint("the second one was taken away: how often stop was called, and whose self it got", { 1.0f, 2.0f, 0.0f }, world.At(stops));
    checkCount("the second one was taken away: scripts", 2, world.host.Scripts().size());
    checkPoint("the second one was taken away: its node, on which stop does nothing", { 2.0f, 1.0f, 2.0f }, world.At(two));
    world.Frame();
    checkPoint("a frame later: the node without a script", { 2.0f, 1.0f, 2.0f }, world.At(two));
    checkPoint("a frame later: the first one goes on", { 1.0f, 1.0f, 3.0f }, world.At(one));
    checkPoint("a frame later: the third one goes on", { 3.0f, 1.0f, 3.0f }, world.At(three));

    world.Detach(two);            // it has none any more
    world.Detach(stops);          // it never had one
    world.Detach(NodeHandle{});   // no node at all
    checkCount("Detach of three that have no script: scripts", 2, world.host.Scripts().size());
    checkPoint("Detach of three that have no script: calls of stop, and the last self", { 1.0f, 2.0f, 0.0f }, world.At(stops));

    world.host.Attach(two, "Count.lua");
    checkCount("the same file, given to it again: scripts", 3, world.host.Scripts().size());
    world.Frame();
    checkPoint("the same file, given to it again: x, starts, updates", { 2.0f, 2.0f, 3.0f }, world.At(two));

    // BeginAgain acts at once. No Update comes in between, as while Animate is off.
    world.BeginAgain();
    checkPoint("BeginAgain: calls of stop, 1 and 3 more, and the last self, that of the second one, which was given last", { 4.0f, 2.0f, 0.0f }, world.At(stops));
    checkPoint("BeginAgain, before the next frame: x, starts, updates", { 1.0f, 1.0f, 4.0f }, world.At(one));
    checkAnswer("BeginAgain: does a script still have its self?", false, world.SelfOf(one) != NO_REFERENCE);
    world.BeginAgain();
    checkPoint("BeginAgain a second time, and nobody has a self: calls of stop, and the last self", { 4.0f, 2.0f, 0.0f }, world.At(stops));
    world.Frame();
    checkPoint("BeginAgain, and a frame: x, starts, updates", { 1.0f, 2.0f, 5.0f }, world.At(one));
    checkCount("BeginAgain, and a frame: scripts", 3, world.host.Scripts().size());
}

void testNoStop()
{
    World            world;
    const NodeHandle stops = world.Add("Stops");
    const auto       calls = [&] { return static_cast<std::size_t>(std::lround(world.At(stops).x)); };
    world.folder.Write("Count.lua", COUNT);

    // Its node has ended. There is nothing left to put right.
    {
        const Listener   listener;
        const NodeHandle ends = world.AddWith("Count.lua", { 1.0f, 0.0f, 0.0f });
        world.Look();
        world.Frame();
        world.End(ends);
        world.Frame();
        world.Detach(ends);
        checkCount("a node has ended: calls of stop", 0, calls());
        checkText("a node has ended: what stands in the log", "", listener.Text());
    }

    // A save: self stays, so nothing begins again.
    const NodeHandle saved = world.AddWith("Count.lua", { 2.0f, 0.0f, 0.0f });
    world.Frame();
    world.Save("Count.lua", COUNT);
    world.Frame();
    checkCount("a save: calls of stop", 0, calls());
    checkPoint("a save: x, starts, updates", { 2.0f, 1.0f, 2.0f }, world.At(saved));

    // Without a self there is nobody who could say something.
    const NodeHandle never = world.Add("Never");
    world.host.Attach(never, "Count.lua");
    world.Detach(never);
    checkCount("taken away before its first frame: calls of stop", 0, calls());
    checkCount("taken away before its first frame: scripts", 1, world.host.Scripts().size());

    world.folder.Write("Fails.lua", R"lua(function start(self) error("not today") end
function update(self) end
function stop(self)
    local stops = find("Stops")
    moveto(stops, position(stops) + 1, 0, 0)
end
)lua");
    const NodeHandle fails = world.AddWith("Fails.lua");
    const NodeHandle gone  = world.AddWith("Nowhere.lua");
    world.Look(2);
    world.Frame();
    checkText("an error in start: the script's error", "Fails.lua:1: not today", world.ScriptError(fails));
    world.Detach(fails);
    world.Detach(gone);
    checkCount("an error in start, and a file that is not there: calls of stop", 0, calls());
    checkCount("an error in start, and a file that is not there: scripts", 1, world.host.Scripts().size());

    // An error in update is another case. Its self is still there, and so is what it has done to the world.
    world.folder.Write("Late.lua", R"lua(function update(self) error("too late") end
function stop(self)
    local stops = find("Stops")
    moveto(stops, position(stops) + 1, 0, 0)
end
)lua");
    const NodeHandle late = world.AddWith("Late.lua");
    world.Look(2);
    world.Frame();
    checkText("an error in update: the script's error", "Late.lua:1: too late", world.ScriptError(late));
    world.Detach(late);
    checkCount("an error in update, then taken away: calls of stop", 1, calls());
}

void testWhichFunctions()
{
    // Each of the two that may be missing is missing once, and then both.
    const std::string update = "function update(self) local x, y, z = position(self.node) moveto(self.node, x, y + 1, z) end\n";
    const std::string start  = "function start(self) local x, y, z = position(self.node) moveto(self.node, x + 1, y, z) end\n";
    const std::string stop   = "function stop(self) local x, y, z = position(self.node) moveto(self.node, x, y, z + 1) end\n";
    struct Case
    {
        const char* title;
        std::string text;
        glm::vec3   after;   // starts, updates, stops
    };
    for (const Case& now : { Case{ "only update", update, { 0.0f, 2.0f, 0.0f } }, Case{ "update and start", update + start, { 1.0f, 2.0f, 0.0f } },
                             Case{ "update and stop", stop + update, { 0.0f, 2.0f, 1.0f } }, Case{ "all three", stop + start + update, { 1.0f, 2.0f, 1.0f } } })
    {
        const Listener   listener;
        World            world;
        const NodeHandle node = world.AddWith("Some.lua");
        world.folder.Write("Some.lua", now.text);
        world.Look();
        world.Frame(0.5f, 2);
        world.Detach(node);
        checkText(std::format("a file with {}: what stands in the log", now.title), "", listener.Text());
        checkPoint(std::format("a file with {}: how often start, update and stop were called", now.title), now.after, world.At(node));
    }

    // Which stop is it, after a save? That of the text that runs.
    const auto text = [&](int version) { return update + "function stop(self) moveto(self.node, " + std::to_string(version) + ", 0, 0) end\n"; };
    World            world;
    const NodeHandle node = world.AddWith("Stop.lua");
    world.folder.Write("Stop.lua", text(1));
    world.Look();
    world.Frame();
    world.Save("Stop.lua", text(2));
    world.BeginAgain();
    checkPoint("a save with another stop: which one is called?", { 2.0f, 0.0f, 0.0f }, world.At(node));
    world.Frame();
    world.Save("Stop.lua", "function stop(self)\n");
    world.scene.EditLocal(world.scene.Find(node)).translation = glm::vec3(0.0f);
    world.BeginAgain();
    checkPoint("a save that is refused: the old stop is called", { 2.0f, 0.0f, 0.0f }, world.At(node));
    world.Save("Stop.lua", update);
    world.Frame();
    world.scene.EditLocal(world.scene.Find(node)).translation = glm::vec3(0.0f);
    world.BeginAgain();
    checkPoint("a save without a stop: none is called", glm::vec3(0.0f), world.At(node));
    world.Frame();
    world.Save("Stop.lua", text(3));
    world.Detach(node);
    checkPoint("a save that brings a stop: it is called, though the script began without one", { 3.0f, 0.0f, 0.0f }, world.At(node));

    // What stop may do: what update may. So it can ask the program, too.
    std::vector<NodeHandle> asked;
    World                   asks([&asked](ScriptHost& host) {
        host.Offer("lives", [&asked](NodeHandle it) -> std::optional<double> {
            asked.push_back(it);
            return 2.0;
        });
    });
    const NodeHandle        last = asks.AddWith("Ask.lua");
    asks.folder.Write("Ask.lua", "function update(self) end\nfunction stop(self) moveto(self.node, lives(self.node), 0, 0) end\n");
    asks.Look();
    asks.Frame();
    asks.Detach(last);
    checkPoint("stop asks the program: the answer", { 2.0f, 0.0f, 0.0f }, asks.At(last));
    checkCount("stop asks the program: how often?", 1, asked.size());
    if (!asked.empty()) { checkHandle("stop asks the program: about which node?", last, asked[0]); }
}

void testTroubleInStop()
{
    struct Trouble
    {
        const char* title;
        const char* line;
        const char* text;            // it stands in the log
        bool        rests = false;   // the memory was out: the whole file stands still until it is saved
    };
    const std::vector<Trouble> troubles{
        { "an error in stop", "error(\"my last word\")", "Bad.lua:4: my last word" },
        { "a stop that never ends", "while true do end", "a million steps, and no end" },
        { "a stop that takes all the memory", "local s = \"x\" while true do s = s .. s end", "no memory left", true },
        // Here the memory is full of something that the file itself still holds. Without the host's help nobody else gets any.
        { "a stop that fills a name of its file", "while true do local s = \"x\" for i = 1, 16 do s = s .. s end kept[#kept + 1] = s end", "no memory left", true },
    };
    for (const Trouble& trouble : troubles)
    {
        for (const bool detach : { true, false })
        {
            const std::string what = std::format("{}, at {}", trouble.title, detach ? "Detach" : "BeginAgain");
            World             world;
            const NodeHandle  stops = world.Add("Stops");
            const NodeHandle  node  = world.AddWith("Bad.lua", { 5.0f, 0.0f, 0.0f });   // the one with the trouble comes first
            world.host.Attach(node, "Count.lua");                                       // the second script of the same node
            const NodeHandle  beside = world.AddWith("Count.lua", { 6.0f, 0.0f, 0.0f });
            world.folder.Write("Count.lua", COUNT);
            const std::string bad = std::format("kept = {{}} function start(self) local x, y, z = position(self.node) moveto(self.node, x, y + 1, z) end\n"
                                                "function update(self) end\nfunction stop(self)\n    {}\nend\n", trouble.line);
            world.folder.Write("Bad.lua", bad);
            world.Look();
            world.Frame();
            checkPoint(what + ": two scripts on one node, a frame before: x, starts of both, updates of one", { 5.0f, 2.0f, 1.0f }, world.At(node));

            std::string log;
            {
                const Listener listener;
                if (detach) { world.Detach(node); }
                else        { world.BeginAgain(); }
                log = listener.Text();
            }
            checkError(what + ": what stands in the log", "", trouble.text, log);
            if (trouble.rests)
            {
                checkError(what + ": the file's error", "Bad.lua: ", "no memory left", world.FileError("Bad.lua"));
                checkAnswer(std::format("{}: are {} bytes, right after it, less than 1 MB?", what, world.host.Bytes()), true, world.host.Bytes() < MEGABYTE);
                const NodeHandle needs = world.AddWith("Needs.lua");   // a file that is given for the first time needs memory at once
                world.Save("Needs.lua", "function update(self) moveto(self.node, 1, 0, 0) end\n");
                checkText(what + ": the error of another file, which is read afterwards", "", world.FileError("Needs.lua"));
                world.End(needs);
            }
            else { checkText(what + ": the file's error", "", world.FileError("Bad.lua")); }
            if (detach)
            {
                checkPoint(what + ": the other script of this node still stops. Calls of its stop, and its self", { 1.0f, 5.0f, 0.0f }, world.At(stops));
                checkCount(what + ": scripts", 1, world.host.Scripts().size());
                world.Frame();
                checkPoint(what + ": nothing moves this node any more", { 5.0f, 2.0f, 1.0f }, world.At(node));
                checkPoint(what + ": the script beside it goes on", { 6.0f, 1.0f, 2.0f }, world.At(beside));
            }
            else
            {
                checkPoint(what + ": the two others still stop. Calls, and the last self", { 2.0f, 6.0f, 0.0f }, world.At(stops));
                checkCount(what + ": scripts", 3, world.host.Scripts().size());
                checkText(what + ": the script's error. All begin again, so nobody stands still", "", world.ScriptError(node));
                world.Frame();
                checkPoint(what + (trouble.rests ? ": only the other script of the node has begun again. x, starts of both, updates of one"
                                                 : ": both scripts of the node have begun again. x, starts of both, updates of one"),
                           { 5.0f, trouble.rests ? 3.0f : 4.0f, 2.0f }, world.At(node));
                checkPoint(what + ": so has the one beside it", { 6.0f, 2.0f, 2.0f }, world.At(beside));
                if (trouble.rests)
                {
                    world.Save("Bad.lua", bad);
                    world.Frame();
                    checkText(what + ", and then a save: the file's error", "", world.FileError("Bad.lua"));
                    checkPoint(what + ", and then a save: this one begins again, too. x, starts of both, updates of one", { 5.0f, 4.0f, 3.0f }, world.At(node));
                }
            }
        }
    }
}

void testRemoveInStop()
{
    // Its own node. It ends where all nodes end, in RemoveRequested, and not in the middle of Detach.
    for (const bool detach : { true, false })
    {
        const std::string what = std::format("stop removes its own node, at {}", detach ? "Detach" : "BeginAgain");
        const Listener    listener;
        World             world;
        const NodeHandle  node  = world.AddWith("Last.lua");
        const NodeHandle  walks = world.AddWith("Walk.lua");
        world.folder.Write("Walk.lua", WALK);
        world.folder.Write("Last.lua", "function update(self) end\nfunction stop(self) remove(self.node) end\n");
        world.Look();
        world.Frame();
        if (detach) { world.Detach(node); }
        else        { world.BeginAgain(); }
        checkAnswer(what + ": is the node still there, right after it?", true, world.scene.Find(node) != INVALID_NODE);
        world.Frame();
        checkAnswer(what + ": is it still there, a frame later?", false, world.scene.Find(node) != INVALID_NODE);
        checkCount(what + ": scripts, a frame later", 1, world.host.Scripts().size());
        checkPoint(what + ": the script beside it", { 2.0f, 0.0f, 0.0f }, world.At(walks));
        checkText(what + ": what stands in the log", "", listener.Text());
    }

    // Another node, which has a script of its own. That one is not asked for a last word: its node ends.
    World            world;
    const NodeHandle stops  = world.Add("Stops");
    const NodeHandle node   = world.AddWith("Takes.lua");
    const NodeHandle victim = world.Add("Victim", { 1.0f, 0.0f, 0.0f });
    world.host.Attach(victim, "Count.lua");
    world.folder.Write("Count.lua", COUNT);
    world.folder.Write("Takes.lua", "function update(self) end\nfunction stop(self) remove(find(\"Victim\")) end\n");
    world.Look();
    world.Frame();
    world.Detach(node);
    world.Frame();
    checkAnswer("stop removes another node: is that one still there?", false, world.scene.Find(victim) != INVALID_NODE);
    checkCount("stop removes another node: scripts", 0, world.host.Scripts().size());
    checkPoint("stop removes another node, which had a stop, too: calls of it", glm::vec3(0.0f), world.At(stops));
}

void testTwoOnOneNode()
{
    // Detach takes all scripts of a node. Then one of the two is given back, and only that one runs.
    World            world;
    const NodeHandle stops = world.Add("Stops");
    const NodeHandle node  = world.AddWith("Count.lua", { 1.0f, 0.0f, 0.0f });
    const NodeHandle walks = world.AddWith("Walk.lua", { 10.0f, 0.0f, 0.0f });
    world.host.Attach(node, "Walk.lua");
    world.folder.Write("Count.lua", COUNT);
    world.folder.Write("Walk.lua", WALK);
    world.Look();
    world.Frame();
    checkPoint("two scripts on one node: steps, starts, updates", { 2.0f, 1.0f, 1.0f }, world.At(node));
    world.Detach(node);
    checkCount("a node with two scripts, taken away: scripts left", 1, world.host.Scripts().size());
    checkPoint("a node with two scripts, taken away: calls of the one stop there is, and its self", { 1.0f, 1.0f, 0.0f }, world.At(stops));
    world.host.Attach(node, "Walk.lua");
    world.Frame();
    checkPoint("one of the two is given back: steps, starts, updates", { 3.0f, 1.0f, 1.0f }, world.At(node));
    checkPoint("another node with that file has noticed nothing", { 12.0f, 0.0f, 0.0f }, world.At(walks));

    // One of the two loses its file for lack of memory, so it stands still without a self. The other one stays, and can still stop.
    world.host.Attach(node, "Hoard.lua");
    world.host.Attach(node, "Count.lua");
    world.folder.Write("Hoard.lua", "function update(self) local s = \"x\" while true do s = s .. s end end\nfunction stop(self) moveto(self.node, 0, 0, 0) end\n");
    world.Look(2);
    world.Frame();
    checkError("a file without memory: its error", "", "no memory left", world.FileError("Hoard.lua"));
    checkPoint("beside a file without memory: steps, starts, updates", { 4.0f, 2.0f, 2.0f }, world.At(node));
    world.Detach(node);
    checkPoint("taken away beside a file without memory: only the other one has a last word. x is what its start has found", { 2.0f, 4.0f, 0.0f }, world.At(stops));
    checkPoint("taken away beside a file without memory: the node", { 4.0f, 2.0f, 2.0f }, world.At(node));
}

void testSceneIsClosedAfterwards()
{
    // The next one who runs Lua is LookAtFiles. While a file itself runs, there is no scene.
    const std::string touches = "local it = find(\"Box\")\nfunction update(self) end\n";
    for (const bool detach : { true, false })
    {
        World            world;
        const NodeHandle node = world.Add("Box");
        world.host.Attach(node, "Walk.lua");
        world.folder.Write("Walk.lua", WALK);
        world.Look();
        world.Frame();
        if (detach) { world.Detach(node); }
        else        { world.BeginAgain(); }
        world.Save("Walk.lua", touches);
        checkError(std::format("a file that touches the scene, saved right after {}: its error", detach ? "Detach" : "BeginAgain"), "Walk.lua:1: ", "may touch the scene",
                   world.FileError("Walk.lua"));
    }
}

// Does the script take its own part back out of the world?
void checkPutsBack(const std::string& name, std::string_view text)
{
    std::optional<double> left  = 3.0;
    World                 world = worldWithLives(left);
    const glm::vec3       place(3.0f, 1.0f, 1.0f);
    const NodeHandle      node   = world.AddWith("Hop.lua", place);
    const NodeHandle      beside = world.AddWith("Hop.lua", { 1.0f, 1.0f, 4.0f });
    world.folder.Write("Hop.lua", text);
    world.Look();
    const Range range = hop(world, node);
    checkText(name + ": the file's error", "", world.FileError("Hop.lua"));
    checkText(name + ": the script's error", "", world.ScriptError(node));
    if (g_failures != 0) { return; }

    intoTheAir(world, node, range);
    checkAnswer(std::format("{}: y is {}. Is it in the air?", name, world.At(node).y), true, std::abs(world.At(node).y - place.y) > 0.01f);
    world.Detach(node);
    checkPoint(name + ", taken away in the middle of a hop: where it stood at the beginning", place, world.At(node));
    const Range other = hop(world, beside);
    checkNumber(name + ": how high the one beside it still hops", range.Height(), other.Height(), 0.01f + 0.003f * range.Height());
    checkPoint(name + ": where the one without a script stands, 4 seconds later", place, world.At(node));

    world.host.Attach(node, "Hop.lua");
    hop(world, node);
    intoTheAir(world, node, range);
    world.scene.EditLocal(world.scene.Find(node)).translation += glm::vec3(5.0f, 2.0f, 0.0f);
    left = 1.0;
    hop(world, node, 100);
    world.Detach(node);
    checkPoint(name + ", dragged by 5 and up by 2, hit twice, and taken away", place + glm::vec3(5.0f, 2.0f, 0.0f), world.At(node));

    left = 3.0;
    world.scene.EditLocal(world.scene.Find(node)).translation = place;
    world.host.Attach(node, "Hop.lua");
    Range all{ place.y, place.y };
    for (int i = 0; i < 100; ++i)
    {
        const Range now = hop(world, node, 100 + 5 * i);   // each time at another point of the hop
        all = { std::min(all.lowest, now.lowest), std::max(all.highest, now.highest) };
        world.BeginAgain();
        if (i == 0) { checkPoint(name + ", BeginAgain in the middle of a hop, before the next frame", place, world.At(node)); }
    }
    checkPoint(name + ", 100 times BeginAgain in the middle of a hop", place, world.At(node));
    const float allowed = 0.01f + 0.003f * range.Height();
    checkAnswer(std::format("{}, 100 times BeginAgain: it was between {} and {}. Did it hop in between, and not beyond {} and {}?", name, all.lowest, all.highest, range.lowest, range.highest),
                true, all.Height() > 0.01f && all.lowest > range.lowest - allowed && all.highest < range.highest + allowed);
}

void testPutsBack()
{
    checkPutsBack("the test's own Hop.lua", std::string(HOP) + std::string(STOP_OF_HOP));

    // Can this test see the old fault at all? Without stop it climbs by a part of a hop each time.
    const std::optional<double> left  = 3.0;
    World                       world = worldWithLives(left);
    const NodeHandle            node  = world.AddWith("NoStop.lua", { 3.0f, 1.0f, 1.0f });
    world.folder.Write("NoStop.lua", HOP);
    world.Look();
    for (int i = 0; i < 100; ++i)
    {
        hop(world, node, 300);
        world.BeginAgain();
    }
    checkText("Hop.lua without stop: its error", "", world.ScriptError(node));
    checkAnswer(std::format("Hop.lua without stop, 100 times BeginAgain: y was 1, and is {}. Has it climbed by more than 10?", world.At(node).y), true, world.At(node).y > 11.0f);
}

void testReadersStop()
{
    const std::string text = readersScript("Hop.lua");
    if (g_failures == 0) { checkPutsBack("your Hop.lua", text); }
}

void testBeforeOpen()
{
    // By hand, without World: there is no Lua yet, and Attach is allowed already.
    Folder     folder;
    Scene      scene;
    ScriptHost host;
    folder.Write("Walk.lua", WALK);
    const NodeHandle one = scene.HandleOf(scene.AddNode("One"));
    const NodeHandle two = scene.HandleOf(scene.AddNode("Two"));
    host.Attach(one, "Walk.lua");
    host.Attach(two, "Walk.lua");
    std::cout << "    BeginAgain" << std::endl;   // if the program ends here, the last line says in which of the three
    beginAgain(host, scene);
    checkCount("BeginAgain before Open: scripts", 2, host.Scripts().size());
    std::cout << "    Detach" << std::endl;
    host.Detach(scene, one);
    checkCount("Detach before Open: scripts", 1, host.Scripts().size());
    host.Attach(one, "Walk.lua");
    std::cout << "    Clear, twice" << std::endl;
    host.Clear();
    host.Clear();
    checkCount("Clear before Open: scripts", 0, host.Scripts().size());

    host.Attach(two, "Walk.lua");
    checkAnswer("Open, after all of these: did it work?", true, static_cast<bool>(host.Open(folder.Path())));
    host.LookAtFiles(0.3f);
    host.Update(scene, 0.5f);
    checkCount("Open, after all of these: scripts", 1, host.Scripts().size());
    checkPoint("Open, after all of these: the node without a script", glm::vec3(0.0f), scene.GetNode(scene.Find(one)).local.translation);
    checkPoint("Open, after all of these: the node with one", { 1.0f, 0.0f, 0.0f }, scene.GetNode(scene.Find(two)).local.translation);
    checkCount("Open, after all of these: values left on Lua's stack", 0, static_cast<std::size_t>(host.LeftOnStack()));
}

void testOldNames()
{
    // A trap, written down: a new Scene counts from 0 again, so an old handle fits a node that it has never met.
    World            world;
    const NodeHandle old = world.AddWith("Frames.lua");
    world.folder.Write("Frames.lua", "function start(self) self.frames = 0 end\nfunction update(self) self.frames = self.frames + 1 moveto(self.node, self.frames, 0, 0) end\n");
    world.Look();
    world.Frame(0.5f, 3);
    checkPoint("the old scene, after 3 frames", { 3.0f, 0.0f, 0.0f }, world.At(old));

    world.scene            = Scene{};
    const NodeHandle fresh = world.Add("Fresh");
    checkHandle("the first node of a new scene has the same name as the first one of the old scene", old, fresh);
    world.host.RemoveEnded(world.scene);
    checkCount("a new scene: scripts that believe their node is still there", 1, world.host.Scripts().size());
    world.Frame();
    checkPoint("a new scene: the old script moves the new node, and goes on counting", { 4.0f, 0.0f, 0.0f }, world.At(fresh));

    // The way out, for whoever does replace a scene.
    world.host.Clear();
    world.scene             = Scene{};
    const NodeHandle second = world.Add("Fresh");
    world.Frame();
    checkPoint("a new scene, after Clear: nobody moves the new node", glm::vec3(0.0f), world.At(second));
}

void testClear()
{
    World world;
    world.folder.Write("Count.lua", COUNT);
    world.Add("Stops");
    for (int i = 0; i < 20; ++i) { world.AddWith("Count.lua", { static_cast<float>(i), 0.0f, 0.0f }); }
    world.Look();
    world.Frame(0.5f, 2);
    const Listener   listener;
    const NodeHandle stops = world.scene.HandleOf(1);
    world.host.Clear();
    world.CheckStack("after Clear");
    checkCount("Clear: scripts", 0, world.host.Scripts().size());
    checkPoint("Clear: calls of stop. The world that it would put right goes, too", glm::vec3(0.0f), world.At(stops));
    world.host.Clear();
    world.host.Collect();
    world.CheckStack("after Collect");
    world.Frame();

    world.scene = Scene{};
    world.Add("Stops");
    std::vector<NodeHandle> nodes;
    for (int i = 0; i < 20; ++i) { nodes.push_back(world.Add("New", { static_cast<float>(i), 0.0f, 0.0f })); }
    world.Frame();
    checkPoint("Clear, and a new scene: a node in the place of an old one", { 7.0f, 0.0f, 0.0f }, world.At(nodes[7]));
    world.host.Attach(nodes[7], "Count.lua");
    world.Frame();   // no look at the files in between
    checkCount("Clear, and a new scene: files", 1, world.host.Files().size());
    checkPoint("Clear, and a new scene: the file runs without being read again. x, starts, updates", { 7.0f, 1.0f, 1.0f }, world.At(nodes[7]));
    checkPoint("Clear, and a new scene: the node beside it", { 8.0f, 0.0f, 0.0f }, world.At(nodes[8]));
    checkText("Clear, and a new scene: what stands in the log", "", listener.Text());
}

// A level: one node, twenty boxes below it, a script on each. It ends as a whole, as in the demo. The result is Lua's bytes then.
std::size_t playLevel(World& world, const std::string& file)
{
    const std::size_t nodes   = world.scene.LiveNodeCount();
    const std::size_t scripts = world.host.Scripts().size();
    const NodeHandle  level   = world.Add("Level");
    for (int i = 0; i < 20; ++i)
    {
        world.host.Attach(world.Add("Box " + std::to_string(i), { static_cast<float>(i), 0.0f, 0.0f }, world.scene.Find(level)), file);
    }
    world.Look(2);
    checkText("a level: the file's error", "", world.FileError(file));
    world.Frame(0.05f, 5);
    for (const Script& script : world.host.Scripts()) { checkText("a level: a script's error", "", script.error); }
    world.End(level);
    checkCount("a level has ended: living nodes", nodes, world.scene.LiveNodeCount());
    checkCount("a level has ended: scripts", scripts, world.host.Scripts().size());
    world.host.Collect();
    world.CheckStack("after Collect");
    return world.host.Bytes();
}

std::string levelText(std::string_view keep)
{
    return R"lua(all      = {}
farthest = 0
function start(self)
    self.turned = 0
    self.names  = { "box " .. position(self.node), "a name" }
)lua" + std::string(keep) + R"lua(
end
function update(self, dt)
    self.turned = self.turned + dt
    local first = find("Box 1")
    if first == self.node then turn(first, dt) end
    farthest = math.max(farthest, self.turned)
end
)lua";
}

void testLevels()
{
    // Nothing is kept but a number. The first two levels may leave something behind: tables that have grown to their size.
    World world;
    world.folder.Write("Level.lua", levelText(""));
    std::size_t places = 0;
    std::size_t bytes  = 0;
    for (int level = 1; level <= 100 && g_failures == 0; ++level)
    {
        const std::size_t now = playLevel(world, "Level.lua");
        if (level == 1) { places = world.scene.NodeCount(); }
        checkCount(std::format("level {}: places for nodes, as after the first", level), places, world.scene.NodeCount());
        if (level <= 3) { bytes = now; }
        checkCount(std::format("level {}: Lua's bytes after Collect, as after the third", level), bytes, now);
    }

    // Saves in between: the old versions go, too. One save in each level, also in the first three.
    for (int level = 1; level <= 13 && g_failures == 0; ++level)
    {
        world.folder.Write("Level.lua", levelText(""));   // playLevel looks twice, so it is read there
        const std::size_t now = playLevel(world, "Level.lua");
        if (level <= 3) { bytes = now; }
        checkCount(std::format("level {} of those with a save: Lua's bytes after Collect, as after the third", level), bytes, now);
    }
}

void testLeaks()
{
    // Can the bytes show a leak at all? All selfs of a level are kept, and then a single one of the twenty. It has to be seen each time.
    struct Case
    {
        const char* title;
        const char* keep;
    };
    for (const Case& now : { Case{ "every self is kept", "    all[#all + 1] = self" }, Case{ "one self of twenty is kept", "    if position(self.node) == 1 then all[#all + 1] = self end" } })
    {
        World world;
        world.folder.Write("Level.lua", levelText(now.keep));
        std::size_t before = 0;
        for (int level = 1; level <= 40 && g_failures == 0; ++level)
        {
            const std::size_t bytes = playLevel(world, "Level.lua");
            if (level > 3) { checkAnswer(std::format("{}, level {}: bytes before {}, now {}. Are there more?", now.title, level, before, bytes), true, bytes > before); }
            before = bytes;
        }

        // The file is saved without the list. Then nothing keeps the old names, and what was in them goes.
        world.folder.Write("Level.lua", levelText(""));
        const std::size_t after = playLevel(world, "Level.lua");
        checkAnswer(std::format("{}, and then a save without the list: bytes before {}, now {}. Are there less?", now.title, before, after), true, after < before);
    }
}

void testGivenBack()
{
    // What C++ has a number for, C++ has to give back: a self, and three functions of a file.
    struct Case
    {
        const char*                                             title;
        std::function<void(World& world, const NodeHandle& node)> work;
    };
    const std::vector<Case> cases{
        { "taken away and given again", [](World& world, const NodeHandle& node) { world.Detach(node); world.host.Attach(node, "Count.lua"); } },
        { "BeginAgain", [](World& world, const NodeHandle&) { world.BeginAgain(); } },
        { "Clear, and given again", [](World& world, const NodeHandle& node) { world.host.Clear(); world.host.Attach(node, "Count.lua"); } },
        { "a save", [](World& world, const NodeHandle&) { world.Save("Count.lua", COUNT); } },
        { "a save that is refused at its last line", [](World& world, const NodeHandle&) { world.Save("Count.lua", std::string(COUNT) + "error(\"no\")\n"); } },
    };
    for (const Case& now : cases)
    {
        const Listener   listener;   // the refused saves say so in every round
        World            world;
        const NodeHandle node = world.AddWith("Count.lua");
        world.Add("Stops");
        world.folder.Write("Count.lua", COUNT);
        world.Look();
        world.Frame();
        std::size_t bytes = 0;
        for (int round = 1; round <= 30 && g_failures == 0; ++round)
        {
            now.work(world, node);
            world.Frame();
            world.host.Collect();
            if (round <= 3) { bytes = world.host.Bytes(); }
            checkCount(std::format("{}, round {}: Lua's bytes after Collect, as after the third", now.title, round), bytes, world.host.Bytes());
        }
    }

    // When the memory is out, a file lets go of everything. Its stop holds the file's names, and so all that lies in them.
    World            world;
    const NodeHandle node = world.AddWith("Hoard.lua");
    world.folder.Write("Hoard.lua", "hoard = {}\nfunction update(self)\n    local s = \"x\"\n    for i = 1, 20 do s = s .. s end\n    hoard[#hoard + 1] = s\nend\n"
                                    "function stop(self) moveto(self.node, #hoard, 0, 0) end\n");
    world.Look();
    for (int i = 0; i < 40 && world.FileError("Hoard.lua").empty(); ++i) { world.Frame(); }
    checkError("a file with a stop that hoards: its error", "", "no memory left", world.FileError("Hoard.lua"));
    checkAnswer(std::format("a file with a stop that hoards, after the memory was out: are {} bytes less than 1 MB?", world.host.Bytes()), true, world.host.Bytes() < MEGABYTE);
    world.Detach(node);
    checkPoint("taken away after the memory was out: there is no self, so there is no last word", glm::vec3(0.0f), world.At(node));
    checkCount("taken away after the memory was out: scripts", 0, world.host.Scripts().size());
}

void measureCollect()
{
    for (const int scripts : { 20, 1000 })
    {
        World world;
        world.folder.Write("Level.lua", levelText(""));
        for (int i = 0; i < scripts; ++i) { world.host.Attach(world.Add("Box " + std::to_string(i)), "Level.lua"); }
        world.Look();
        world.Frame();
        const double seconds = secondsOf([&] { for (int i = 0; i < 100; ++i) { world.host.Collect(); } }) / 100.0;
        std::cout << std::format("    Collect with {} scripts and {} bytes: {:.3f} ms", scripts, world.host.Bytes(), 1000.0 * seconds) << std::endl;
    }

    World world;
    world.folder.Write("Level.lua", levelText("    all[#all + 1] = self"));
    std::size_t third = 0;
    std::size_t last  = 0;
    for (int level = 1; level <= 13; ++level)
    {
        last = playLevel(world, "Level.lua");
        if (level == 3) { third = last; }
    }
    std::cout << std::format("    one self that is kept, with a node, a number and a table of two names: about {} bytes", last > third ? (last - third) / 200 : 0) << std::endl;
}
#endif   // PF_TEST_STAGE >= 9

// ------------------------------------------------------------------------------------------------
// Two mistakes in C++ that end the program
// ------------------------------------------------------------------------------------------------
int endOnPurpose(std::string_view how)
{
    lua_State* state = luaL_newstate();
    if (state == nullptr) { return 1; }
    if (how == "panic")
    {
        std::cout << "An error outside of lua_pcall. Lua says PANIC, and the program ends:" << std::endl;
        luaL_error(state, "nobody catches this");
    }
    std::cout << "50 values, and nobody takes them off. In Debug an assert in lapi.c ends the program:" << std::endl;
    for (int i = 0; i < 50; ++i) { lua_pushnumber(state, i); }
    std::cout << "Nothing was noticed: " << lua_gettop(state) << " values lie on a stack that has room for 20." << std::endl;
    lua_close(state);
    return 0;
}

// After a test that failed no other one begins: what it said would mostly follow from the first fault.
void run(const char* title, void (*test)())
{
    if (g_failures != 0) { return; }
    std::cout << "  " << title << std::endl;   // written at once: a failed assert ends the program, and this says where
    try { test(); }
    catch (const std::exception& error) { fail(title, "no exception", error.what()); }
}

} // namespace

int main(int count, char** words)
{
#if defined(_WIN32)
    // A failed assert is written to stderr and ends the program, instead of putting a box on the screen.
    _set_error_mode(_OUT_TO_STDERR);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#if defined(_DEBUG)
    for (const int report : { _CRT_WARN, _CRT_ERROR, _CRT_ASSERT })
    {
        _CrtSetReportMode(report, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(report, _CRTDBG_FILE_STDERR);
    }
#endif
#endif
    if (count > 1)
    {
        const std::string_view word = words[1];
        if (word == "panic" || word == "stack") { return endOnPurpose(word); }
        std::cout << "The words are: panic, stack. Without one, the tests run.\n";
        return 1;
    }

    // Log::error writes into std::cerr, and here more than ten thousand errors are made on purpose. The checks read the errors where
    // the host keeps them, so the console stays free for what the checks say. (A failed assert does not go through std::cerr.)
    std::cerr.rdbuf(nullptr);

#if PF_TEST_STAGE >= 8
    g_program = words[0];
#endif
    g_folder = std::filesystem::temp_directory_path() / std::format("PillowFortScriptTests-{:08x}", std::random_device{}());
    run("a script turns its node", testOneTurns);
    run("places, and seconds", testPlaces);
    run("the order of scripts", testOrder);
    run("one file and twenty nodes", testFileAndSelf);
    run("one of twenty fails", testOneOfTwentyFails);
    run("what the errors say", testTexts);
    run("numbers that are none, or too large", testNumbers);
    run("errors without a text, and an error inside an error", testErrorsWithoutText);
    run("ten thousand failures", testTenThousandFailures);
    run("what a save keeps", testSaves);
    run("when a file is read", testWhenAFileIsRead);
    run("after an error", testAfterAnError);
    run("functions that are kept", testKeptFunctions);
    run("nodes that have ended", testEndedNodes);
    run("a thousand nodes", testAThousandNodes);
    run("two hosts", testTwoHosts);
#if PF_TEST_STAGE >= 6
    run("without end", testWithoutEnd);
    run("long, but not without end", testLongButNotEndless);
    run("a file that hoards", testHoard);
    run("names", testNames);
    run("bytes", testBytes);
    run("two hosts, two ceilings", testTwoCeilings);
    run("measured, not judged", measure);
#endif
#if PF_TEST_STAGE >= 7
    run("exists and ==", testExistsAndEquals);
    run("what remove says", testTextsOfRemove);
    run("a node that ends in the middle", testEndInTheMiddle);
#endif
#if PF_TEST_STAGE >= 8
    run("the program offers functions", testOffer);
    run("what an offered function refuses", testOfferRefuses);
    run("twenty scripts ask in one frame", testTwentyAsk);
    run("an offered function that is kept", testOfferIsKept);
    run("two hosts offer the same name", testTwoHostsOffer);
    run("a hop that can be dragged", testHop);
    run("your own Assets/Scripts/Hop.lua", testReadersHop);
    run("200,000 frames", testDrift);
    run("asking, measured, not judged", measureOffer);
#endif
#if PF_TEST_STAGE >= 9
    run("the last word", testStop);
    run("when there is no last word", testNoStop);
    run("which of the three functions", testWhichFunctions);
    run("trouble in stop", testTroubleInStop);
    run("stop removes a node", testRemoveInStop);
    run("two scripts on one node", testTwoOnOneNode);
    run("the scene is closed afterwards", testSceneIsClosedAfterwards);
    run("a script takes its own part back", testPutsBack);
    run("your own Assets/Scripts/Hop.lua, with its last word", testReadersStop);
    run("before Open", testBeforeOpen);
    run("old names in a new scene", testOldNames);
    run("a host that is emptied", testClear);
    run("a hundred levels", testLevels);
    run("a leak that must be seen", testLeaks);
    run("what C++ gives back", testGivenBack);
    run("Collect, measured, not judged", measureCollect);
#endif

    std::error_code problem;
    std::filesystem::remove_all(g_folder, problem);
    if (problem) { fail("removing the test's folder", "nothing left", g_folder.string() + ": " + problem.message()); }
    if (g_failures != 0)
    {
        std::cout << "FAILED at stage " << PF_TEST_STAGE << ": " << g_failures << " line(s) of FAIL, of which 20 at most are printed. The tests after this one were not run.\n";
        return 1;
    }
    std::cout << "PASS: scripts, stage " << PF_TEST_STAGE << " (" << g_checks << " checks)\n";
    return 0;
}

#else   // PF_TEST_STAGE < 5

int main()
{
    std::cout << "Scripts: PF_TEST_STAGE is " << PF_TEST_STAGE << ", so nothing is switched on yet. Checkpoint 5 raises it to 5.\n";
    return 0;
}

#endif
