///========================================================
/// @author Gary Yang
/// @brief  Chapter 63's supplied test: nodes, meshes and buffers that end, on the CPU, one stage per checkpoint
/// @copyright (C) Gary 2026
///========================================================
// The reader raises this with the checkpoints of the chapter: 0 before them, 2 when a node and all below it can end, 3 when
// free places are used again, 4 with the handles, 5 with the places of meshes, and 6 with the deletion queue. (Checkpoint 1
// only adds things, so it has no stage.) Every stage runs the ones before it, too. No window is opened and no device is
// created: the graphics card in stage 6 is a pretended one, a few numbers in this file.
#define PF_TEST_STAGE 0   // raised at the checkpoints 2 to 6 of Chapter 63

#include <iostream>

#if PF_TEST_STAGE >= 2

#include "PillowFort/Scene/MeshGenerators.h"
#include "PillowFort/Scene/Scene.h"
#include "PillowFort/Scene/ScenePanels.h"

#if PF_TEST_STAGE >= 6
#include "PillowFort/VulkanGraphics/DeletionQueue.h"
#include "PillowFort/VulkanGraphics/VulkanResources.h"   // FRAMES_IN_FLIGHT
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <format>
#include <initializer_list>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#if defined(_WIN32)
#include <crtdbg.h>
#endif

namespace {

using namespace pf::scene;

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

std::string wordFor(NodeIndex node) { return node == INVALID_NODE ? "INVALID_NODE" : "node " + std::to_string(node); }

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

void checkNode(std::string_view what, NodeIndex expected, NodeIndex came)
{
    ++g_checks;
    if (came != expected) { fail(what, wordFor(expected), wordFor(came)); }
}

void checkText(std::string_view what, const std::string& expected, const std::string& came)
{
    ++g_checks;
    if (came != expected) { fail(what, "\"" + expected + "\"", "\"" + came + "\""); }
}

void checkPoint(std::string_view what, glm::vec3 expected, glm::vec3 came)
{
    ++g_checks;
    if (glm::length(came - expected) < 0.01f) { return; }   // written so that a NaN fails
    fail(what, std::format("({}, {}, {})", expected.x, expected.y, expected.z), std::format("({}, {}, {})", came.x, came.y, came.z));
}

double secondsOf(auto&& work)
{
    const auto start = std::chrono::steady_clock::now();
    work();
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

void checkSeconds(std::string_view what, double most, double came)
{
    ++g_checks;
    if (came > most) { fail(what, std::format("less than {} s", most), std::format("{:.2f} s", came)); }
}

// ------------------------------------------------------------------------------------------------
// Asking for an end
// ------------------------------------------------------------------------------------------------

// The name that RemoveLater takes: up to Checkpoint 3 the node's place, from Checkpoint 4 on its handle.
template <class AnyScene>
auto nameOf(const AnyScene& scene, NodeIndex node)
{
    if constexpr (requires { scene.HandleOf(node); }) { return scene.HandleOf(node); }
    else                                              { return node; }
}

// One frame in which these nodes are asked for. The answer is RemoveRequested's: how many had to stay.
std::size_t endThem(Scene& scene, std::initializer_list<NodeIndex> nodes)
{
    for (const NodeIndex node : nodes) { scene.RemoveLater(nameOf(scene, node)); }
    return scene.RemoveRequested();
}

template <class AnyNode>
bool holdsNothing(const AnyNode& node)
{
    bool nothing = node.parent == INVALID_NODE && node.children.empty() && node.mesh == NO_COMPONENT && node.camera == NO_COMPONENT;
    if constexpr (requires { node.light; }) { nothing = nothing && node.light == NO_COMPONENT; }   // from Chapter 16 on
    return nothing;
}

// Is it a tree? Every living node is named once, in its parent's list, no list names a free place, and a free place holds
// nothing. Like the demos' own loops, this one runs up to NodeCount and looks into the free places, too: GetNode must allow it.
void checkTree(const Scene& scene, std::size_t livingNodes)
{
    ++g_checks;
    std::size_t              living = 0;
    std::vector<std::size_t> named(scene.NodeCount(), 0);
    for (NodeIndex node = 0; node < scene.NodeCount(); ++node)
    {
        if (!scene.IsAlive(node))
        {
            if (!holdsNothing(scene.GetNode(node)))
            {
                fail(std::format("the free place {}", node), "no parent, children, mesh, camera or light", "some of them");
            }
            continue;
        }
        ++living;
        for (const NodeIndex child : scene.GetNode(node).children)
        {
            if (!scene.IsAlive(child))
            {
                fail(std::format("the children of {}", wordFor(node)), "living nodes", "the free place " + std::to_string(child));
                continue;
            }
            ++named[child];
            if (scene.GetNode(child).parent != node)
            {
                fail(std::format("the parent of {}, a child of {}", wordFor(child), wordFor(node)), wordFor(node), wordFor(scene.GetNode(child).parent));
            }
        }
    }
    for (NodeIndex node = 0; node < scene.NodeCount(); ++node)
    {
        const std::size_t expected = node != ROOT_NODE && scene.IsAlive(node) ? 1 : 0;
        if (named[node] != expected)
        {
            fail(std::format("how often lists of children name {}", wordFor(node)), std::to_string(expected), std::to_string(named[node]));
        }
    }
    if (living != livingNodes) { fail("the number of living nodes", std::to_string(livingNodes), std::to_string(living)); }
}

// ------------------------------------------------------------------------------------------------
// Stage 2: a node ends, and everything below it
// ------------------------------------------------------------------------------------------------
void testBranch()
{
    Scene scene;
    const NodeIndex top    = scene.AddNode("Top");
    const NodeIndex before = scene.AddNode("Before", top);
    const NodeIndex branch = scene.AddNode("Branch", top);
    const NodeIndex after  = scene.AddNode("After", top);
    const NodeIndex left   = scene.AddNode("Left", branch);
    const NodeIndex right  = scene.AddNode("Right", branch);
    const NodeIndex leaf   = scene.AddNode("Leaf", left);
    const NodeIndex other  = scene.AddNode("Other");
    checkTree(scene, 9);

    scene.RemoveLater(nameOf(scene, branch));
    checkAnswer("asked for, but RemoveRequested has not run: is the node still there?", true, scene.IsAlive(branch) && scene.IsAlive(leaf));
    checkCount("RemoveRequested: how many had to stay?", 0, scene.RemoveRequested());

    for (const NodeIndex gone : { branch, left, right, leaf })
    {
        checkAnswer(std::format("is {}, in the removed branch, alive?", wordFor(gone)), false, scene.IsAlive(gone));
    }
    for (const NodeIndex stays : { ROOT_NODE, top, before, after, other })
    {
        checkAnswer(std::format("is {}, outside the branch, alive?", wordFor(stays)), true, scene.IsAlive(stays));
    }
    checkTree(scene, 5);
    checkText("the name of the node before the branch", "Before", scene.GetNode(before).name);
    checkText("the name of the node after the branch", "After", scene.GetNode(after).name);

    checkCount("RemoveRequested, with nothing asked for: how many had to stay?", 0, scene.RemoveRequested());
    checkTree(scene, 5);
}

void testAskedTwice()
{
    // A parent (0), its child (1) and the child's child (2), asked for in these orders. A node that has gone already, by
    // itself or with its parent, is nothing to complain about.
    const std::vector<std::vector<int>> orders{ { 0, 0 }, { 0, 1 }, { 1, 0 }, { 2, 0, 1 }, { 1, 1, 2, 0, 0 } };
    for (const std::vector<int>& order : orders)
    {
        for (const bool oneFrame : { true, false })
        {
            Scene scene;
            const NodeIndex parent = scene.AddNode("Parent");
            const NodeIndex child  = scene.AddNode("Child", parent);
            const NodeIndex below  = scene.AddNode("Below", child);
            const NodeIndex other  = scene.AddNode("Other");
            const std::array names{ nameOf(scene, parent), nameOf(scene, child), nameOf(scene, below) };

            std::string how = oneFrame ? "asked for in one frame:" : "asked for frame after frame:";
            for (const int which : order) { how += std::format(" {}", which); }
            for (const int which : order)
            {
                scene.RemoveLater(names[which]);
                if (!oneFrame) { checkCount(how + ". How many had to stay?", 0, scene.RemoveRequested()); }
            }
            checkCount(how + ". How many had to stay, at the end?", 0, scene.RemoveRequested());
            checkAnswer(how + ". Is one of the three left?", false, scene.IsAlive(parent) || scene.IsAlive(child) || scene.IsAlive(below));
            checkAnswer(how + ". Is the bystander left?", true, scene.IsAlive(other));
            checkTree(scene, 2);
        }
    }
}

void testWhatStays()
{
    Scene scene;
    const uint32_t  lens   = scene.AddCamera(Camera{});
    const NodeIndex rig    = scene.AddNode("Rig");
    const NodeIndex arm    = scene.AddNode("Arm", rig);
    const NodeIndex camera = scene.AddNode("Camera", arm);
    const NodeIndex lamp   = scene.AddNode("Lamp", camera);
    const NodeIndex other  = scene.AddNode("Other", rig);
    const NodeIndex spare  = scene.AddNode("Spare camera");
    scene.SetCamera(camera, lens);
    scene.SetCamera(spare, lens);

    // Nobody looks through a camera yet, so only the root has to stay.
    checkAnswer("no active camera: can a node go?", true, scene.CanRemove(rig));
    checkAnswer("no active camera: can the root go?", false, scene.CanRemove(ROOT_NODE));

    scene.SetActiveCamera(camera);
    for (const NodeIndex node : { ROOT_NODE, rig, arm, camera })
    {
        checkAnswer(std::format("can {} go, with the active camera on it?", wordFor(node)), false, scene.CanRemove(node));
        checkCount(std::format("{} was asked for. How many had to stay?", wordFor(node)), 1, endThem(scene, { node }));
        checkTree(scene, 7);
    }
    checkNode("the active camera after the refusals", camera, scene.ActiveCamera());
    checkCount("a refused request is forgotten. How many had to stay in the next frame?", 0, scene.RemoveRequested());
    for (const NodeIndex node : { lamp, other, spare })
    {
        checkAnswer(std::format("can {} go, beside or below the active camera?", wordFor(node)), true, scene.CanRemove(node));
    }
    checkAnswer("can INVALID_NODE go?", false, scene.CanRemove(INVALID_NODE));
    checkAnswer("can a place behind the last one go?", false, scene.CanRemove(static_cast<NodeIndex>(scene.NodeCount() + 7)));
    checkAnswer("is INVALID_NODE alive?", false, scene.IsAlive(INVALID_NODE));

    checkCount("the root and a node above the camera were asked for. How many had to stay?", 2, endThem(scene, { ROOT_NODE, rig }));

    // One that has to stay does not keep the others.
    checkCount("one that must stay and one that may go. How many had to stay?", 1, endThem(scene, { arm, other }));
    checkAnswer("is the one that may go still alive?", false, scene.IsAlive(other));
    checkAnswer("can a node go that has gone?", false, scene.CanRemove(other));
    checkCount("what hangs on the camera was asked for. How many had to stay?", 0, endThem(scene, { lamp }));
    checkTree(scene, 5);

    scene.SetActiveCamera(spare);
    checkAnswer("the view went to another camera. Can the first one's branch go?", true, scene.CanRemove(rig));
    checkCount("it was asked for. How many had to stay?", 0, endThem(scene, { rig }));
    checkNode("the active camera, whose branch was not touched", spare, scene.ActiveCamera());
    checkTree(scene, 2);
}

// Five boxes in a row, 4 m apart, on a group that stands 1 m high. The middle one wears a hat.
struct Street
{
    Scene                    scene;
    uint32_t                 cube  = 0;
    NodeIndex                group = 0;
    std::array<NodeIndex, 5> boxes{};
};

Street makeStreet()
{
    Street street;
    street.cube  = street.scene.AddMesh("Cube", makeCube(1.0f));
    street.group = street.scene.AddNode("Group", ROOT_NODE, { .translation = { 0.0f, 1.0f, 0.0f } });
    for (std::size_t i = 0; i < street.boxes.size(); ++i)
    {
        street.boxes[i] = street.scene.AddNode("Box", street.group, { .translation = { 4.0f * static_cast<float>(i), 0.0f, 0.0f } });
        street.scene.SetMesh(street.boxes[i], street.cube);
    }
    const NodeIndex hat = street.scene.AddNode("Hat", street.boxes[2], { .translation = { 0.0f, 1.0f, 0.0f } });
    street.scene.SetMesh(hat, street.cube);
    street.scene.UpdateWorldTransforms();
    return street;
}

// Whose mesh does a line meet first that runs along the street? A little beside the middle, where a face's two triangles meet.
NodeIndex lookAlong(const Scene& scene, float height, float depth)
{
    return scene.FirstHit({ -10.0f, height + 0.1f, depth + 0.2f }, { 40.0f, height + 0.1f, depth + 0.2f });
}

// Where along X the list of draws puts something, in order.
std::string drawnAt(const Scene& scene)
{
    std::vector<DrawItem> draws;
    scene.CollectDraws(draws, nullptr);
    std::vector<float> places;
    for (const DrawItem& draw : draws) { places.push_back(draw.world[3].x); }
    std::sort(places.begin(), places.end());
    std::string text;
    for (const float x : places) { text += std::format("{} ", x); }
    return text;
}

void testThePicture()
{
    Street street = makeStreet();
    Scene& scene  = street.scene;
    checkText("where something is drawn, before", "0 4 8 8 12 16 ", drawnAt(scene));
    checkNode("the first box that a line along the street meets", street.boxes[0], lookAlong(scene, 1.0f, 0.0f));

    checkCount("three boxes were asked for. How many had to stay?", 0, endThem(scene, { street.boxes[0], street.boxes[2], street.boxes[4] }));
    checkText("where something is drawn, after", "4 12 ", drawnAt(scene));
    checkNode("the first box that a line meets now", street.boxes[1], lookAlong(scene, 1.0f, 0.0f));
    Aabb box = scene.WorldBounds(street.group);
    checkPoint("the box around the group, one corner", { 3.5f, 0.5f, -0.5f }, box.min);
    checkPoint("the box around the group, the other corner", { 12.5f, 1.5f, 0.5f }, box.max);

    // A loop over all places, as the demos have it, finds the two that are left.
    std::size_t meshes = 0;
    for (NodeIndex node = 0; node < scene.NodeCount(); ++node) { meshes += scene.GetNode(node).mesh != NO_COMPONENT ? 1 : 0; }
    checkCount("nodes with a mesh, in a loop up to NodeCount", 2, meshes);
    checkCount("vertices of the mesh that the removed boxes showed", 24, scene.GetMesh(street.cube).data.vertices.size());

    // What is left still moves with its parent.
    scene.EditLocal(street.group).translation.z = 10.0f;
    scene.UpdateWorldTransforms();
    checkPoint("a box that is left, after its parent moved", { 12.0f, 1.0f, 10.0f }, glm::vec3(scene.GetNode(street.boxes[3]).world[3]));
    checkNode("the first box that a line meets there", street.boxes[1], lookAlong(scene, 1.0f, 10.0f));

    checkCount("the group was asked for. How many had to stay?", 0, endThem(scene, { street.group }));
    checkText("where something is drawn in an empty scene", "", drawnAt(scene));
    checkNode("what a line meets in an empty scene", INVALID_NODE, lookAlong(scene, 1.0f, 10.0f));
    box = scene.WorldBounds(ROOT_NODE);
    checkAnswer("is the box around an empty scene empty?", true, box.min.x > box.max.x);
}

void testForgetRemoved()
{
    checkAnswer("may a demo's inspector remove, if the demo has not said so?", false, SceneEditorState{}.offerRemove);

    // In each turn one of the four holders names a node that ends, and the others one that stays.
    const std::array<const char*, 4> holders{ "selected", "hovered", "pressed", "eulerNode" };
    for (std::size_t turn = 0; turn <= holders.size(); ++turn)   // in the last turn none of them does
    {
        Scene scene;
        const NodeIndex stays  = scene.AddNode("Stays");
        const NodeIndex parent = scene.AddNode("Parent");
        const NodeIndex ends   = scene.AddNode("Ends", parent);   // nobody asks for it: it goes with its parent

        const auto       named = [&](std::size_t holder) { return holder == turn ? ends : stays; };
        SceneEditorState state;
        state.selected       = named(0);
        state.hovered        = named(1);
        state.pressed        = named(2);
        state.eulerNode      = named(3);
        state.reveal         = 3;
        state.transformError = "A sentence.";
        checkCount("the parent was asked for. How many had to stay?", 0, endThem(scene, { parent }));
        forgetRemoved(scene, state);

        // A press on something that has ended may be forgotten, or become a press on nothing.
        const std::array<NodeIndex, 4> now{ state.selected, state.hovered, state.pressed.value_or(INVALID_NODE), state.eulerNode };
        for (std::size_t holder = 0; holder < holders.size(); ++holder)
        {
            checkNode(std::format("forgetRemoved: {}, after a node ended that {}", holders[holder],
                                  turn < holders.size() ? std::string("was in ") + holders[turn] : std::string("nobody held")),
                      holder == turn ? INVALID_NODE : stays, now[holder]);
        }
        checkText("forgetRemoved: the sentence in the panel", "A sentence.", state.transformError);
        if (turn != 0) { checkCount("forgetRemoved: the frames for which the picked row is brought into view", 3, static_cast<std::size_t>(state.reveal)); }
    }

    // The button went down on nothing: letting it go there takes the selection away. That is no node that ended.
    Scene            scene;
    SceneEditorState state;
    state.pressed = INVALID_NODE;
    forgetRemoved(scene, state);
    checkAnswer("forgetRemoved: is a press on nothing still a press?", true, state.pressed.has_value());
    checkNode("forgetRemoved: what a press on nothing names", INVALID_NODE, state.pressed.value_or(ROOT_NODE));
    state.pressed.reset();
    forgetRemoved(scene, state);
    checkAnswer("forgetRemoved: is there a press where there was none?", false, state.pressed.has_value());
}

void testManyAtOnce()
{
    // 10,000 of 50,000 nodes end. Half a second is far more than that needs, and far less than a look at every node for
    // each of them would take.
    Scene scene;
    const NodeIndex camera = scene.AddNode("Camera");
    scene.SetCamera(camera, scene.AddCamera(Camera{}));
    scene.SetActiveCamera(camera);
    const NodeIndex stay = scene.AddNode("Stay");
    const NodeIndex go   = scene.AddNode("Go");
    for (int i = 0; i < 40000; ++i) { scene.AddNode("Stays", stay); }
    for (int i = 0; i < 10000; ++i) { scene.AddNode("Goes", go); }

    // 200 of them first: who looks at every node for each one hears so here, and not after minutes.
    const std::vector<NodeIndex> each = scene.GetNode(go).children;
    const auto endSome = [&](std::size_t from, std::size_t to) {
        return secondsOf([&] {
            for (std::size_t i = from; i < to; ++i) { scene.RemoveLater(nameOf(scene, each[i])); }
            scene.RemoveRequested();
        });
    };
    checkSeconds("200 nodes of 50,000, asked for one by one", 0.5, endSome(0, 200));
    if (g_failures != 0) { return; }
    checkSeconds("9,800 nodes, asked for one by one", 0.5, endSome(200, each.size()));
    checkTree(scene, 40004);

    for (int i = 0; i < 10000; ++i) { scene.AddNode("Goes", go); }
    checkSeconds("10,000 nodes that go with their parent", 0.5, secondsOf([&] { endThem(scene, { go }); }));
    checkTree(scene, 40003);
}

#if PF_TEST_STAGE >= 3
// ------------------------------------------------------------------------------------------------
// Stage 3: free places are used again
// ------------------------------------------------------------------------------------------------
void testPlacesComeBack()
{
    Scene scene;
    const NodeIndex parent = scene.AddNode("Parent");
    const NodeIndex first  = scene.AddNode("First", parent);
    const NodeIndex second = scene.AddNode("Second", first);
    const NodeIndex third  = scene.AddNode("Third", parent);
    checkCount("living nodes at the start", 5, scene.LiveNodeCount());
    checkCount("places at the start", 5, scene.NodeCount());

    checkCount("two nodes were asked for, one with a child. How many had to stay?", 0, endThem(scene, { first, third }));
    checkAnswer("is the child gone, too?", false, scene.IsAlive(second));
    checkCount("living nodes after three have ended", 2, scene.LiveNodeCount());
    checkCount("places after three nodes have ended", 5, scene.NodeCount());

    for (std::size_t added = 1; added <= 4; ++added)
    {
        scene.AddNode("New", parent);
        checkCount(std::format("living nodes with {} new ones", added), 2 + added, scene.LiveNodeCount());
        checkCount(std::format("places with {} new nodes, three of which find a free one", added), added <= 3 ? 5 : 6, scene.NodeCount());
    }
    checkTree(scene, 6);
    if (g_failures != 0) { return; }   // in lists that name a wrong node, what follows might go round for ever

    for (int turn = 0; turn < 1000; ++turn)
    {
        const NodeIndex rock = scene.AddNode("Rock", parent);
        scene.AddNode("Moss", rock);
        endThem(scene, { rock });
    }
    checkCount("places after a thousand rocks with moss, one after the other", 8, scene.NodeCount());
    checkCount("living nodes after a thousand rocks with moss", 6, scene.LiveNodeCount());
    checkTree(scene, 6);
}

void testNothingIsInherited()
{
    Street street = makeStreet();
    Scene& scene  = street.scene;

    // An old node with everything that a node can have, but nothing is left of it in the new one.
    const NodeIndex old   = scene.AddNode("Old", ROOT_NODE, { .translation = { 50.0f, 0.0f, 0.0f }, .scale = glm::vec3(3.0f) });
    const NodeIndex child = scene.AddNode("Child", old);
    scene.SetMesh(old, street.cube);
    scene.SetCamera(old, scene.AddCamera(Camera{}));
    scene.SetVisible(old, false);
    scene.UpdateWorldTransforms();   // from here on the old node's world matrix counts as right
    const std::size_t places = scene.NodeCount();
    checkCount("the old node was asked for. How many had to stay?", 0, endThem(scene, { old }));

    std::vector<NodeIndex> added;
    for (int i = 0; i < 2; ++i) { added.push_back(scene.AddNode("New", street.boxes[1], { .translation = { 0.0f, 3.0f, 0.0f } })); }
    checkCount("places, after two nodes came where two had ended", places, scene.NodeCount());
    checkAnswer("did the new nodes take the two free places?", true,
                std::minmax(added[0], added[1]) == std::minmax(old, child));
    scene.UpdateWorldTransforms();
    for (const NodeIndex node : added)
    {
        const Node& now = scene.GetNode(node);
        checkText("the name in a place used again", "New", now.name);
        checkNode("the parent in a place used again", street.boxes[1], now.parent);
        checkCount("the children in a place used again", 0, now.children.size());
        checkAnswer("visible, in a place used again?", true, now.visible);
        checkAnswer("a mesh, in a place used again?", false, now.mesh != NO_COMPONENT);
        checkAnswer("a camera, in a place used again?", false, now.camera != NO_COMPONENT);
        checkPoint("the scale in a place used again", glm::vec3(1.0f), now.local.scale);
        checkPoint("where the world matrix puts a node in a place used again", { 4.0f, 4.0f, 0.0f }, glm::vec3(now.world[3]));
    }
    scene.SetMesh(added[0], street.cube);
    checkNode("what a line meets, 3 m above the street", added[0], lookAlong(scene, 4.0f, 0.0f));
    checkText("where something is drawn, with the new node", "0 4 4 8 8 12 16 ", drawnAt(scene));
    const Aabb box = scene.WorldBounds(added[0]);
    checkPoint("the middle of the box around the new node", { 4.0f, 4.0f, 0.0f }, 0.5f * (box.min + box.max));
    checkTree(scene, 10);
}

void testTransformFromTheScene()
{
    // "Another one just there": the transform is a reference into the very list that AddNode changes. The list grows, moves
    // to new memory now and then, and the reference is good no longer.
    Scene scene;
    const glm::vec3 there(1.0f, 2.0f, 3.0f);
    const NodeIndex model = scene.AddNode("Model", ROOT_NODE, { .translation = there });
    std::size_t     wrong = 0;
    for (int i = 0; i < 3000; ++i)
    {
        const NodeIndex copy = scene.AddNode("Copy", ROOT_NODE, scene.GetNode(model).local);
        wrong += scene.GetNode(copy).local.translation == there ? 0 : 1;
    }
    checkCount("copies whose transform is not the model's, in new places", 0, wrong);

    const std::vector<NodeIndex> all = scene.GetNode(ROOT_NODE).children;
    for (const NodeIndex node : all) { if (node != model) { scene.RemoveLater(nameOf(scene, node)); } }
    checkCount("the copies were asked for. How many had to stay?", 0, scene.RemoveRequested());
    for (int i = 0; i < 3000; ++i)
    {
        const NodeIndex copy = scene.AddNode("Copy", ROOT_NODE, scene.GetNode(model).local);
        wrong += scene.GetNode(copy).local.translation == there ? 0 : 1;
    }
    checkCount("copies whose transform is not the model's, in places used again", 0, wrong);
    checkTree(scene, 3002);
}
#endif   // PF_TEST_STAGE >= 3

#if PF_TEST_STAGE >= 4
// ------------------------------------------------------------------------------------------------
// Stage 4: a name that can be kept
// ------------------------------------------------------------------------------------------------
void testHandles()
{
    Scene scene;
    checkNode("Find, with a handle that nobody has set", INVALID_NODE, scene.Find(NodeHandle{}));
    checkNode("Find, with the handle of INVALID_NODE", INVALID_NODE, scene.Find(scene.HandleOf(INVALID_NODE)));
    checkNode("Find, with INVALID_NODE and some generation", INVALID_NODE, scene.Find({ .index = INVALID_NODE, .generation = 3 }));
    checkNode("Find, with a place behind the last one", INVALID_NODE, scene.Find({ .index = 40, .generation = 0 }));
    checkNode("Find, with the root's handle", ROOT_NODE, scene.Find(scene.HandleOf(ROOT_NODE)));

    const NodeIndex  other = scene.AddNode("Other");
    const NodeIndex  place = scene.AddNode("First");
    const NodeHandle first = scene.HandleOf(place);
    checkNode("Find, while the node is there", place, scene.Find(first));
    const auto equal = [](NodeHandle a, NodeHandle b) { return a.index == b.index && a.generation == b.generation; };
    checkAnswer("are two handles of one node equal?", true, equal(first, scene.HandleOf(place)));
    checkAnswer("are the handles of two nodes equal?", false, equal(first, scene.HandleOf(other)));
    scene.SetName(place, "Another name");
    checkAnswer("can it hang on the other node?", true, scene.Reparent(place, other));
    checkNode("Find, after a new name and a new parent", place, scene.Find(first));

    checkCount("it was asked for. How many had to stay?", 0, endThem(scene, { place }));
    checkNode("Find, once the node has ended", INVALID_NODE, scene.Find(first));
    checkNode("Find, with the next generation while the place is empty", INVALID_NODE, scene.Find({ .index = place, .generation = first.generation + 1 }));

    // The same place, a thousand times over.
    std::vector<NodeHandle> old{ first };
    std::size_t             strangers = 0;
    for (uint32_t ended = 1; ended <= 1000; ++ended)
    {
        const NodeIndex node = scene.AddNode("Next");
        if (node != place) { checkNode("where a new node goes, with one free place", place, node); return; }
        if (scene.GetNode(node).generation != ended) { checkCount("how many nodes have ended in this place", ended, scene.GetNode(node).generation); return; }
        const NodeHandle handle = scene.HandleOf(node);
        if (scene.Find(handle) != node) { checkNode("Find, with the handle of the newest node", node, scene.Find(handle)); return; }
        strangers += scene.Find(old.front()) != INVALID_NODE || scene.Find(old.back()) != INVALID_NODE ? 1 : 0;
        old.push_back(handle);
        endThem(scene, { node });
    }
    const NodeIndex stranger = scene.AddNode("Stranger");
    checkNode("where the last new node goes", place, stranger);
    for (const NodeHandle& handle : old) { strangers += scene.Find(handle) != INVALID_NODE ? 1 : 0; }
    checkCount("old handles that find a stranger", 0, strangers);

    // Asked for with an old name, nothing happens.
    scene.RemoveLater(first);
    scene.RemoveLater(old.back());
    scene.RemoveLater(NodeHandle{});
    checkCount("three handles that find nothing were asked for. How many had to stay?", 0, scene.RemoveRequested());
    checkAnswer("is the stranger in that place still alive?", true, scene.IsAlive(stranger));
    checkTree(scene, 3);
}

// What the test knows about a node, by a number that is never used again. Offsets are whole metres, so nothing is rounded.
struct Known
{
    NodeHandle            handle;
    bool                  alive   = true;
    uint32_t              parent  = 0;   // the parent's number
    std::vector<uint32_t> children;
    glm::vec3             offset{ 0.0f };
    bool                  hasMesh = false;
};

class Model
{
public:
    std::map<uint32_t, Known> all;      // every node ever made; 0 is the root
    std::vector<uint32_t>     living;   // the numbers of those that are there
    uint32_t                  camera = 0;

    uint32_t Add(NodeHandle handle, uint32_t parent, glm::vec3 offset, bool hasMesh)
    {
        const uint32_t number = static_cast<uint32_t>(all.size());
        all[number] = Known{ .handle = handle, .parent = parent, .offset = offset, .hasMesh = hasMesh };
        if (number != 0) { all.at(parent).children.push_back(number); }
        living.push_back(number);
        return number;
    }

    bool IsBelow(uint32_t number, uint32_t top) const   // itself counts, too
    {
        while (number != top && number != 0) { number = all.at(number).parent; }
        return number == top;
    }

    glm::vec3 Place(uint32_t number) const
    {
        glm::vec3 place = all.at(number).offset;
        while (number != 0) { number = all.at(number).parent; place += all.at(number).offset; }
        return place;
    }

    void Leave(uint32_t number)   // its parent's list
    {
        std::erase(all.at(all.at(number).parent).children, number);
    }

    // The same answer that RemoveRequested should give. Who is asked for twice and has to stay counts twice.
    std::size_t End(const std::vector<uint32_t>& asked)
    {
        std::size_t stayed = 0;
        for (const uint32_t top : asked)
        {
            if (!all.at(top).alive)                { continue; }
            if (top == 0 || IsBelow(camera, top))  { ++stayed; continue; }
            Leave(top);
            std::vector<uint32_t> ending{ top };
            while (!ending.empty())
            {
                const uint32_t number = ending.back();
                ending.pop_back();
                Known& known = all.at(number);
                known.alive = false;
                ending.insert(ending.end(), known.children.begin(), known.children.end());
                std::erase(living, number);
            }
        }
        return stayed;
    }
};

std::string nameFor(uint32_t number) { return number == 0 ? "Root" : "n" + std::to_string(number); }

void checkLookup(const Scene& scene, const Model& model, uint32_t number)
{
    const Known&    known = model.all.at(number);
    const NodeIndex found = scene.Find(known.handle);
    ++g_checks;
    if (!known.alive)
    {
        if (found == INVALID_NODE) { return; }
        fail("Find, with the handle of " + nameFor(number) + ", which has ended", "INVALID_NODE", wordFor(found) + ", " + scene.GetNode(found).name);
    }
    else if (found == INVALID_NODE)
    {
        fail("Find, with the handle of " + nameFor(number) + ", which is alive", "a node", "INVALID_NODE");
    }
    else if (scene.GetNode(found).name != nameFor(number))
    {
        fail("the name of the node that a handle finds", nameFor(number), scene.GetNode(found).name);
    }
}

void checkEverything(Scene& scene, const Model& model)
{
    const int before = g_failures;
    scene.UpdateWorldTransforms();
    checkCount("LiveNodeCount", model.living.size(), scene.LiveNodeCount());
    checkTree(scene, model.living.size());
    std::size_t meshes = 0;
    for (const uint32_t number : model.living)
    {
        checkLookup(scene, model, number);
        if (g_failures != before) { return; }
        const Known& known = model.all.at(number);
        const Node&  node  = scene.GetNode(scene.Find(known.handle));
        meshes += known.hasMesh ? 1 : 0;
        if (number != 0) { checkNode("the parent of " + nameFor(number), scene.Find(model.all.at(known.parent).handle), node.parent); }
        checkPoint("where " + nameFor(number) + " is in the world", model.Place(number), glm::vec3(node.world[3]));
    }
    std::vector<DrawItem> draws;
    scene.CollectDraws(draws, nullptr);
    checkCount("the length of the list of draws", meshes, draws.size());
}

void testAgainstAModel()
{
    Scene scene;
    const uint32_t  cube       = scene.AddMesh("Cube", makeCube(1.0f));
    const uint32_t  lens       = scene.AddCamera(Camera{});
    const NodeIndex cameraNode = scene.AddNode(nameFor(1));
    scene.SetCamera(cameraNode, lens);
    scene.SetActiveCamera(cameraNode);

    Model model;
    model.Add(scene.HandleOf(ROOT_NODE), 0, glm::vec3(0.0f), false);
    model.camera = model.Add(scene.HandleOf(cameraNode), 0, glm::vec3(0.0f), false);
    const std::size_t livingAtTheStart = scene.LiveNodeCount();
    std::size_t       mostAtOnce       = model.living.size();

    std::set<std::pair<uint32_t, uint32_t>> handles;   // every handle ever given out
    std::vector<uint32_t>                   asked;
    std::mt19937                            random(63);
    const auto oneOf  = [&](const std::vector<uint32_t>& numbers) { return numbers[random() % numbers.size()]; };
    const auto anyOne = [&] { return static_cast<uint32_t>(random() % model.all.size()); };   // most of them ended long ago
    const auto nodeOf = [&](uint32_t number) { return scene.Find(model.all.at(number).handle); };
    const auto metres = [&] { return static_cast<float>(static_cast<int>(random() % 17) - 8); };

    const int before = g_failures;
    int       frames = 0;
    for (int step = 0; step < 100000; ++step)
    {
        const uint32_t dice = static_cast<uint32_t>(random() % 100);
        if (dice < 45 && model.living.size() < 400)
        {
            const uint32_t  parent = oneOf(model.living);
            const glm::vec3 offset(metres(), metres(), metres());
            const bool      mesh = random() % 3 == 0;
            const NodeIndex node = scene.AddNode(nameFor(static_cast<uint32_t>(model.all.size())), nodeOf(parent), { .translation = offset });
            if (mesh) { scene.SetMesh(node, cube); }
            const NodeHandle handle = scene.HandleOf(node);
            const uint32_t   number = model.Add(handle, parent, offset, mesh);
            checkAnswer("was the handle of " + nameFor(number) + " given out before?", false, !handles.emplace(handle.index, handle.generation).second);
            mostAtOnce = std::max(mostAtOnce, model.living.size());
        }
        else if (dice < 72)
        {
            const uint32_t number = random() % 3 == 0 ? oneOf(model.living) : anyOne();
            scene.RemoveLater(model.all.at(number).handle);
            asked.push_back(number);
        }
        else if (dice < 98)
        {
            const uint32_t number = oneOf(model.living), parent = oneOf(model.living);
            const bool     may    = number != 0 && !model.IsBelow(parent, number);
            checkAnswer("may " + nameFor(number) + " hang on " + nameFor(parent) + "?", may, scene.Reparent(nodeOf(number), nodeOf(parent)));
            if (may && model.all.at(number).parent != parent)
            {
                const glm::vec3 offset = model.Place(number) - model.Place(parent);
                model.Leave(number);
                model.all.at(number).offset = offset;
                model.all.at(number).parent = parent;
                model.all.at(parent).children.push_back(number);
            }
        }
        else if (const uint32_t number = oneOf(model.living); number != 0)
        {
            scene.SetCamera(nodeOf(number), lens);
            scene.SetActiveCamera(nodeOf(number));
            model.camera = number;
        }

        checkLookup(scene, model, anyOne());
        if (random() % 4 == 0)   // the frame is over
        {
            const std::size_t stayed = model.End(asked);
            checkCount("RemoveRequested: how many had to stay?", stayed, scene.RemoveRequested());
            asked.clear();
            if (++frames % 100 == 0) { checkEverything(scene, model); }
        }
        if (g_failures != before) { std::cout << "  (at step " << step << "; what follows it would only repeat it)" << std::endl; return; }
    }
    const std::size_t stayed = model.End(asked);   // the last frame, which was cut short
    checkCount("RemoveRequested, in the last frame: how many had to stay?", stayed, scene.RemoveRequested());
    checkEverything(scene, model);
    checkCount("places, which are never more than the most nodes at once", mostAtOnce, scene.NodeCount());

    // Everything goes but the root and the camera, which hangs on the root for that.
    checkAnswer("can the camera hang on the root?", true, scene.Reparent(nodeOf(model.camera), ROOT_NODE));
    const std::vector<NodeIndex> onTheRoot = scene.GetNode(ROOT_NODE).children;
    for (const NodeIndex node : onTheRoot) { if (node != nodeOf(model.camera)) { scene.RemoveLater(scene.HandleOf(node)); } }
    const std::vector<NodeIndex> onTheCamera = scene.GetNode(nodeOf(model.camera)).children;
    for (const NodeIndex node : onTheCamera) { scene.RemoveLater(scene.HandleOf(node)); }
    checkCount("everything was asked for but the camera. How many had to stay?", 0, scene.RemoveRequested());
    checkCount("living nodes at the end, as at the start", livingAtTheStart, scene.LiveNodeCount());
    checkTree(scene, livingAtTheStart);

    for (const uint32_t number : model.living) { model.all.at(number).alive = number == 0 || number == model.camera; }
    for (const auto& [number, known] : model.all) { checkLookup(scene, model, number); }
    std::cout << "    " << model.all.size() << " nodes in " << scene.NodeCount() << " places, " << frames << " frames" << std::endl;
}

void testTheLastGeneration()
{
    Scene scene;
    scene.AddNode("Stays");
    const NodeIndex  place = scene.AddNode("The first one here");
    const NodeHandle first = scene.HandleOf(place);

    // Four thousand million ends take too long. The scene is this function's own and not const, so its number can be set.
    const_cast<Node&>(scene.GetNode(place)).generation = UINT32_MAX - 3;
    std::vector<NodeHandle> old{ first, scene.HandleOf(place) };
    endThem(scene, { place });

    std::size_t strangers = 0, usedLate = 0;
    for (int turn = 0; turn < 10; ++turn)
    {
        const NodeIndex  node   = scene.AddNode("Next");
        const NodeHandle handle = scene.HandleOf(node);
        checkNode("Find, with the newest handle", node, scene.Find(handle));
        usedLate += turn >= 5 && node == place ? 1 : 0;
        for (const NodeHandle& one : old) { strangers += scene.Find(one) != INVALID_NODE ? 1 : 0; }
        old.push_back(handle);
        checkCount("living nodes, near the last generation", 3, scene.LiveNodeCount());
        endThem(scene, { node });
        checkCount("living nodes, near the last generation, after the end", 2, scene.LiveNodeCount());
    }
    checkCount("times that a place was used after its generations were used up", 0, usedLate);
    checkCount("old handles that find a stranger, near the last generation", 0, strangers);
    checkNode("Find, with the very last generation in the closed place", INVALID_NODE, scene.Find({ .index = place, .generation = UINT32_MAX }));
    checkCount("places: the closed one, and one more in its stead", 4, scene.NodeCount());
    checkTree(scene, 2);
}
#endif   // PF_TEST_STAGE >= 4

#if PF_TEST_STAGE >= 5
// ------------------------------------------------------------------------------------------------
// Stage 5: a mesh ends when its owner says so
// ------------------------------------------------------------------------------------------------
void testMeshPlaces()
{
    Scene scene;
    const uint32_t  cube = scene.AddMesh("Cube", makeCube(1.0f));
    const uint32_t  rock = scene.AddMesh("Rock", makeCube(2.0f));
    const NodeIndex node = scene.AddNode("Rock");
    scene.SetMesh(node, rock);

    endThem(scene, { node });
    checkCount("living meshes, after the last node that showed one ended", 2, scene.LiveMeshCount());
    checkText("the name of that mesh", "Rock", scene.GetMesh(rock).name);

    scene.RemoveMesh(rock);
    checkCount("living meshes, after one was removed", 1, scene.LiveMeshCount());
    checkCount("places for meshes, after one was removed", 2, scene.MeshCount());
    checkCount("vertices in the free place", 0, scene.GetMesh(rock).data.vertices.size());
    checkCount("vertices of the mesh that stays", 24, scene.GetMesh(cube).data.vertices.size());

    const uint32_t next = scene.AddMesh("Next", makeCube(3.0f));
    checkCount("the place of the next mesh", rock, next);
    checkCount("places for meshes, after the free one was used again", 2, scene.MeshCount());
    checkCount("living meshes, after the free place was used again", 2, scene.LiveMeshCount());
    checkText("the name in a mesh's place used again", "Next", scene.GetMesh(next).name);

    const NodeIndex shows = scene.AddNode("Shows it", ROOT_NODE, { .translation = { 5.0f, 0.0f, 0.0f } });
    scene.SetMesh(shows, next);
    scene.UpdateWorldTransforms();
    const Aabb box = scene.WorldBounds(shows);
    checkPoint("the size of the box around the new mesh", glm::vec3(3.0f), box.max - box.min);
    checkText("where the new mesh is drawn", "5 ", drawnAt(scene));

    // A node may also stop showing a mesh, and live on.
    scene.SetMesh(shows, NO_COMPONENT);
    scene.RemoveMesh(next);
    checkText("where something is drawn, without the mesh", "", drawnAt(scene));
    checkCount("living meshes, after the second end", 1, scene.LiveMeshCount());

    // Many come and go. The test knows how large the mesh in each place has to be.
    std::map<uint32_t, float> sizes{ { cube, 1.0f } };
    std::size_t               mostAtOnce = 2;   // the cube and the rock
    std::mt19937              random(5);
    for (int step = 0; step < 5000; ++step)
    {
        if (random() % 2 == 0 || sizes.size() < 2)
        {
            const float    size  = 1.0f + static_cast<float>(random() % 1000);
            const uint32_t place = scene.AddMesh("Some", makeCube(size));
            checkAnswer("was the place of a new mesh free?", true, sizes.emplace(place, size).second);
            mostAtOnce = std::max(mostAtOnce, sizes.size());
        }
        else
        {
            const auto one = std::next(sizes.begin(), static_cast<std::ptrdiff_t>(random() % sizes.size()));
            scene.RemoveMesh(one->first);
            sizes.erase(one);
        }
    }
    checkCount("living meshes, after many came and went", sizes.size(), scene.LiveMeshCount());
    checkCount("places for meshes, which are never more than the most at once", mostAtOnce, scene.MeshCount());
    for (const auto& [place, size] : sizes)
    {
        checkPoint("a corner of the mesh in place " + std::to_string(place), glm::vec3(0.5f * size), scene.GetMesh(place).bounds.max);
    }
}

void testManyMeshes()
{
    // To look at every node for each mesh is allowed in Debug only. So only there it may take longer, and in Release there are
    // so many other nodes that it would take about a second, and not a few thousandths.
#if defined(PF_DEBUG)
    const int    others = 0;
    const double most   = 10.0;
#else
    const int    others = 200000;
    const double most   = 0.2;
#endif
    const int       count = 2000;
    Scene           scene;
    const NodeIndex stay  = scene.AddNode("Stay");
    for (int i = 0; i < others; ++i) { scene.AddNode("Stays", stay); }
    const NodeIndex rocks = scene.AddNode("Rocks");
    const MeshData  shape = makeCube(1.0f);
    std::vector<uint32_t> meshes;
    for (int i = 0; i < count; ++i)
    {
        meshes.push_back(scene.AddMesh("Rock", shape));
        scene.SetMesh(scene.AddNode("Rock", rocks), meshes.back());
    }
    checkSeconds(std::format("{} rocks, each with a mesh of its own, among {} other nodes", count, others), most, secondsOf([&] {
        endThem(scene, { rocks });
        for (const uint32_t mesh : meshes) { scene.RemoveMesh(mesh); }
    }));
    checkCount("living meshes, after all rocks ended", 0, scene.LiveMeshCount());
    checkCount("living nodes, after all rocks ended", 2 + static_cast<std::size_t>(others), scene.LiveNodeCount());
}
#endif   // PF_TEST_STAGE >= 5

#if PF_TEST_STAGE >= 6
// ------------------------------------------------------------------------------------------------
// Stage 6: the graphics card is waited for
// ------------------------------------------------------------------------------------------------
using pf::vulkan_graphics::DeletionQueue;
using pf::vulkan_graphics::FRAMES_IN_FLIGHT;

// A pretended graphics card, and the renderer's part of a frame. Frames are numbered from 1. The program knows that a frame
// is done only when it has waited for the fence of that frame's slot, and then all frames before it are done, too.
class PretendedCard
{
public:
    static constexpr std::size_t NOTHING = SIZE_MAX;

    struct Thing   // a buffer, say
    {
        enum class State { InUse, Waiting, Gone } state = State::InUse;
        uint64_t    lastRead  = 0;         // by this frame; 0: by none yet
        uint64_t    retiredAt = 0;         // so many calls of Collect had begun when it was put into the queue
        std::size_t next      = NOTHING;   // its function puts this one into the queue
    };

    DeletionQueue            queue;
    std::vector<Thing>       things;
    std::vector<std::size_t> inUse;      // every frame reads all of these
    std::vector<std::size_t> waiting;    // put into the queue, and not gone yet

    std::size_t Make()
    {
        things.push_back(Thing{});
        inUse.push_back(things.size() - 1);
        return things.size() - 1;
    }

    void Retire(std::size_t index)
    {
        std::erase(inUse, index);
        waiting.push_back(index);
        things[index].state     = Thing::State::Waiting;
        things[index].retiredAt = m_collects;
        queue.Later([this, index] { Destroy(index); });
        checkAnswer("did Later destroy it at once?", false, IsGone(index));
    }

    // One round of drawFrame. No picture to draw into: the frame is skipped, submits nothing and keeps its slot.
    void Frame(bool skipped = false, std::size_t retiredWhileRecording = NOTHING)
    {
        m_done = std::max(m_done, m_frameInSlot[m_slot]);   // the wait for this slot's fence
        if (skipped) { return; }

        ++m_collects;
        queue.Collect(m_slot);
        ++m_submitted;
        for (const std::size_t index : inUse) { things[index].lastRead = m_submitted; }
        if (retiredWhileRecording != NOTHING) { Retire(retiredWhileRecording); }
        m_frameInSlot[m_slot] = m_submitted;
        m_slot                = (m_slot + 1) % FRAMES_IN_FLIGHT;

        // The first Collect after the end notes the slot. When that slot comes round again, the thing goes.
        for (const std::size_t index : waiting)
        {
            const uint64_t latest = things[index].retiredAt + 1 + FRAMES_IN_FLIGHT;
            if (m_collects < latest) { continue; }
            fail(std::format("thing {}, in the queue for {} calls of Collect", index, m_collects - things[index].retiredAt),
                 std::format("gone after {}", 1 + FRAMES_IN_FLIGHT), "still waiting");
        }
        checkCount("Waiting(), after a frame", waiting.size(), queue.Waiting());
    }

    void FlushWhenIdle()
    {
        m_done = m_submitted;   // the device is idle
        queue.Flush();
        checkCount("things that are left in the queue after Flush", 0, waiting.size());
        checkCount("Waiting(), after Flush", 0, queue.Waiting());
    }

    bool IsGone(std::size_t index) const { return things[index].state == Thing::State::Gone; }

private:
    void Destroy(std::size_t index)
    {
        ++g_checks;
        Thing& thing = things[index];
        if (thing.state != Thing::State::Waiting) { fail(std::format("thing {} is destroyed", index), "once, after it was put into the queue", "once more"); }
        if (thing.lastRead > m_done)
        {
            fail(std::format("thing {} is destroyed. Frame {} reads it, so the last frame that is surely done", index, thing.lastRead),
                 std::format("{} or later", thing.lastRead), std::to_string(m_done));
        }
        thing.state = Thing::State::Gone;
        std::erase(waiting, index);
        if (thing.next != NOTHING) { Retire(thing.next); }
    }

    std::array<uint64_t, FRAMES_IN_FLIGHT> m_frameInSlot{};   // the frame that each slot carried last
    uint32_t m_slot      = 0;
    uint64_t m_submitted = 0;
    uint64_t m_done      = 0;   // every frame up to this one is done, and the program knows it
    uint64_t m_collects  = 0;
};

void testOneBuffer()
{
    // After each number of frames that has been drawn before: a buffer ends in Update, or while a frame is recorded.
    for (uint32_t drawnBefore = 0; drawnBefore <= 2 * FRAMES_IN_FLIGHT; ++drawnBefore)
    {
        for (const bool whileRecording : { false, true })
        {
            PretendedCard     card;
            const std::size_t buffer = card.Make();
            for (uint32_t i = 0; i < drawnBefore; ++i) { card.Frame(); }
            if (whileRecording) { card.Frame(false, buffer); }   // this frame still reads it
            else                { card.Retire(buffer); }         // the last frame that reads it is the one before

            const std::string when = std::format("{} frames drawn, then a buffer ended {}", drawnBefore, whileRecording ? "while the next was recorded" : "in Update");
            for (uint32_t frames = 1; frames <= FRAMES_IN_FLIGHT + 1; ++frames)
            {
                for (int i = 0; i < 5; ++i) { card.Frame(true); }   // skipped frames bring it no nearer to its end
                card.Frame();
                if (card.things[buffer].lastRead != 0 && frames < FRAMES_IN_FLIGHT)
                {
                    checkAnswer(std::format("{}: is it gone {} frame(s) later?", when, frames), false, card.IsGone(buffer));
                }
            }
            checkAnswer(std::format("{}: is it gone {} frames later?", when, FRAMES_IN_FLIGHT + 1), true, card.IsGone(buffer));
        }
    }
}

void testManyFrames()
{
    PretendedCard card;
    std::mt19937  random(2);
    const auto    chance = [&](uint32_t oneIn) { return random() % oneIn == 0; };
    const auto    oneInUse = [&] { return card.inUse[random() % card.inUse.size()]; };
    const int     before = g_failures;
    int           skips  = 0;
    for (int frame = 0; frame < 20000 && g_failures == before; ++frame)
    {
        for (uint32_t i = random() % 3; i > 0; --i) { card.Make(); }
        for (uint32_t i = random() % 3; i > 0 && !card.inUse.empty(); --i) { card.Retire(oneInUse()); }

        if (chance(200)) { skips += 10; for (int i = 0; i < 10; ++i) { card.Frame(true); } }   // a window without a size
        const bool skipped = chance(5);
        skips += skipped ? 1 : 0;
        card.Frame(skipped, !skipped && chance(4) && !card.inUse.empty() ? oneInUse() : PretendedCard::NOTHING);
        if (chance(500)) { card.FlushWhenIdle(); }   // another demo
    }
    const std::size_t inUse = card.inUse.size();
    card.FlushWhenIdle();
    std::size_t gone = 0;
    for (std::size_t i = 0; i < card.things.size(); ++i) { gone += card.IsGone(i) ? 1 : 0; }
    checkCount("things that are gone, all but those in use", card.things.size() - inUse, gone);
    if (g_failures == before) { std::cout << "    " << card.things.size() << " things made, " << skips << " frames skipped" << std::endl; }
}

void testFlush()
{
    PretendedCard card;
    card.FlushWhenIdle();   // an empty queue
    std::vector<std::size_t> ended;
    const std::size_t        stays = card.Make();
    for (uint32_t i = 0; i < 2 * FRAMES_IN_FLIGHT + 1; ++i)   // one ends in each frame, so that every list has some
    {
        ended.push_back(card.Make());
        card.Frame();
        card.Retire(ended.back());
    }
    card.FlushWhenIdle();
    for (const std::size_t index : ended) { checkAnswer(std::format("Flush: is thing {} gone?", index), true, card.IsGone(index)); }
    checkAnswer("Flush: is a thing gone that nobody put into the queue?", false, card.IsGone(stays));
    card.FlushWhenIdle();   // a second time, nothing is destroyed twice

    // The queue goes on afterwards, and what a function has captured goes with the function.
    const auto held = std::make_shared<int>(63);
    card.queue.Later([held] {});
    checkCount("holders of what a waiting function captured", 2, static_cast<std::size_t>(held.use_count()));
    checkCount("Waiting(), with one function", 1, card.queue.Waiting());
    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT + 1; ++i) { card.queue.Collect(i % FRAMES_IN_FLIGHT); }
    checkCount("holders of what it captured, once it has run", 1, static_cast<std::size_t>(held.use_count()));
    checkCount("Waiting(), once it has run", 0, card.queue.Waiting());
}

void testOneEndsTheNext()
{
    // Five things, and each one's function puts the next into the queue: first while frames go on, then in one Flush.
    for (const bool flush : { false, true })
    {
        PretendedCard card;
        for (std::size_t i = 0; i < 5; ++i) { card.Make(); }
        for (std::size_t i = 0; i < 4; ++i) { card.things[i].next = i + 1; }
        for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i) { card.Frame(); }
        card.Retire(0);
        if (flush) { card.FlushWhenIdle(); }
        for (uint32_t i = 0; !flush && i < 5 * (FRAMES_IN_FLIGHT + 1); ++i) { card.Frame(); }
        for (std::size_t i = 0; i < 5; ++i)
        {
            checkAnswer(std::format("each one's function ends the next, {}: is number {} gone?", flush ? "in one Flush" : "frame after frame", i + 1),
                        true, card.IsGone(i));
        }
    }
}
#endif   // PF_TEST_STAGE >= 6

// After a test that failed no other one begins: what it said would mostly follow from the first fault.
void run(const char* title, void (*test)())
{
    if (g_failures != 0) { return; }
    std::cout << "  " << title << std::endl;   // written at once: a failed assert ends the program, and this says where
    try { test(); }
    catch (const std::exception& error) { fail(title, "no exception", error.what()); }
}

} // namespace

int main()
{
#if defined(_WIN32)
    // A failed assert is written to stderr and ends the program, instead of putting a box on the screen.
    _set_error_mode(_OUT_TO_STDERR);
#if defined(_DEBUG)
    for (const int report : { _CRT_WARN, _CRT_ERROR, _CRT_ASSERT })
    {
        _CrtSetReportMode(report, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(report, _CRTDBG_FILE_STDERR);
    }
#endif
#endif
    run("a node ends, and all below it", testBranch);
    run("asked for twice", testAskedTwice);
    run("what has to stay", testWhatStays);
    run("the picture without them", testThePicture);
    run("the panels forget them", testForgetRemoved);
    run("ten thousand at once", testManyAtOnce);
#if PF_TEST_STAGE >= 3
    run("free places are used again", testPlacesComeBack);
    run("nothing is inherited", testNothingIsInherited);
    run("a transform out of the scene itself", testTransformFromTheScene);
#endif
#if PF_TEST_STAGE >= 4
    run("handles", testHandles);
    run("a hundred thousand steps against a plain model", testAgainstAModel);
    run("the last generation", testTheLastGeneration);
#endif
#if PF_TEST_STAGE >= 5
    run("places for meshes", testMeshPlaces);
    run("many meshes at once", testManyMeshes);
#endif
#if PF_TEST_STAGE >= 6
    run("one buffer in the queue", testOneBuffer);
    run("twenty thousand frames", testManyFrames);
    run("Flush", testFlush);
    run("one ends the next", testOneEndsTheNext);
#endif
    if (g_failures != 0)
    {
        std::cout << "FAILED at stage " << PF_TEST_STAGE << ": " << g_failures << " line(s) of FAIL, of which 20 at most are printed. The tests after this one were not run.\n";
        return 1;
    }
    std::cout << "PASS: things that end, stage " << PF_TEST_STAGE << " (" << g_checks << " checks)\n";
    return 0;
}

#else   // PF_TEST_STAGE < 2

int main()
{
    std::cout << "Things that end: PF_TEST_STAGE is " << PF_TEST_STAGE << ", so nothing is switched on yet. Checkpoint 2 raises it to 2.\n";
    return 0;
}

#endif
