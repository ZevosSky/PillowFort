# 63 — Things That End

**Chapter 63's pages:** **1. Sections 1 to 4 — Nodes that end** · [2. Sections 5 to 8 — What
the graphics card still reads](ThingsThatEndOnTheCard.md).

**Goal:** pick anything in the Scene graph demo and press T. A rock flies there, and both
are gone, with everything that hung there. Until now your `Scene` could only grow, and so a
plain number was a safe name for a node. Now things end, and whoever keeps such a number has
a problem. You find them one by one, by what goes wrong. Page 2 asks the same about the
meshes on the graphics card.

A rock on its way to Box 3:

![The Scene graph demo seen through MainCamera: the golden sun, the blue planet with its moon, and the ring of red boxes on grey ground. In front a large, angular brown rock flies toward Box 3, which has the yellow outline of the picked node.](images/63-a-rock-on-its-way.png)

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, end of section 1 | A rock, a throw, a flight | Rocks that come, and a number that only climbs |
| 2, end of section 2 | How a node ends, and when | Three faults, and then none of them |
| 3, end of section 3 | More boxes, a storm of rocks, places that are used again | The number stands still. Two new faults |
| 4, end of section 4 | A better name for a node | Both are gone, and so is one that you had not seen |
| [5, end of section 5](ThingsThatEndOnTheCard.md#checkpoint-5-one-rock-at-a-time) | A shape for each rock, and its end | All numbers come back. And the log? |
| [6, end of section 6](ThingsThatEndOnTheCard.md#checkpoint-6-silence) | One line, and then something better | The log, once more |
| [7, section 7](ThingsThatEndOnTheCard.md#checkpoint-7-every-number) | Nothing | Every number, explained |

**Form:** typed into your own program from its own text, as that program is at the end of
Chapter 14. One CPU test is supplied. (Have you come further than Chapter 19? Then read
section 8 before you begin with section 5.)

**Read after:** [Chapter 14](14-Importing-USD-Scenes.md). Then go on to [64 — A Script Moves A Node](64-A-Script-Moves-A-Node.md), for which
this chapter is the ground. Or go back to [15 — Materials and Textures](15-Materials-And-Textures.md).

**Vulkan idea:** the graphics card works a frame or two behind your program. Page 2 is about
what that means for a buffer that you give back.

**ROADMAP:** step 21+ — scripting, its first lesson. The scene and the renderer learn to
give things back.

**Module:** `pf::scene` (`Scene`, `ScenePanels`), and on page 2 `pf::vulkan_graphics`, with
a new class. The demo is Chapter 12's, `pf::demos::scene_graph`.

**Prerequisites:**

- Chapter 12: [how nodes name each other](12-Scene-Graph.md#2-how-nodes-name-each-other) (section 2) and `AddNode` ([section 3](12-Scene-Graph.md#3-the-class-map)),
  `Reparent` and `IsInSubtree` ([section 7](12-Scene-Graph.md#7-reparenting-without-moving)), [the order of a frame](12-Scene-Graph.md#the-order-of-a-frame), and the panels
  ([section 9](12-Scene-Graph.md#9-editing-it-live)). Then its [second page](SceneGraphPicking.md): a click picks a node.
- [Chapter 14, section 10](14-Importing-USD-Scenes.md#10-switching-files-while-it-runs): a scene that ends as a whole. Here its parts end one by one.
- [Chapter 1, section 3](01-Environment-And-Build.md#3-the-corrected-workspace): the block in `premake5.lua` for supplied tests.
- Page 2 lists its own.

## Where this page's code goes

| File | What sections 1 to 4 do there |
| --- | --- |
| `Demos/SceneGraph/SceneGraphDemo.h`, `.cpp` | Section 1: rocks. Section 2: they hit. Section 3: boxes and a storm. Section 4: what the demo keeps |
| `Scene/Scene.h`, `Scene.cpp` | Section 2: a node ends. Section 3: its place. Section 4: its name |
| `Scene/ScenePanels.h`, `ScenePanels.cpp` | Section 2: a button, and what the panels remember. Section 4: the rows of the tree |
| `premake5.lua`, `Tests/TutorialHarness/ThingsThatEndTests.cpp` | Section 2: the supplied test. Sections 3 and 4 raise its stage |

The first three start at `Source/PillowFort/`. This page adds no source file. Only the test
in section 2 needs `GenerateProjects.bat`.

---

## 1. A rock for everything

You need something that makes things end. So the demo gets rocks.

A rock is a ball whose corners are pushed in and out. Nothing in this function is new, so
copy it. It goes into `SceneGraphDemo.cpp`, at file scope, below `withMaterial`. Include
`<algorithm>`, too.

```cpp
// File scope (Chapter 63). A ball whose corners are pushed in and out: another number, another rock. Each triangle gets
// three corners of its own, with the normal of its plane.
static pf::scene::MeshData makeRock(uint32_t number)
{
    const pf::scene::MeshData ball = pf::scene::makeUvSphere(0.35f, 10, 6);
    const float               s    = static_cast<float>(number);
    pf::scene::MeshData       rock;
    for (const uint32_t index : ball.indices)
    {
        // Corners in the same place get the same push, so there are no cracks.
        pf::scene::Vertex corner = ball.vertices[index];
        const glm::vec3   p      = corner.position;
        corner.position *= 1.0f + 0.25f * std::sin(9.0f * p.x + s) * std::sin(11.0f * p.y + 1.7f * s)
                                + 0.15f * std::sin(14.0f * p.z + 2.3f * s);
        rock.indices.push_back(static_cast<uint32_t>(rock.vertices.size()));
        rock.vertices.push_back(corner);
    }
    for (std::size_t i = 0; i < rock.vertices.size(); i += 3)
    {
        const glm::vec3 a = rock.vertices[i].position;
        const glm::vec3 b = rock.vertices[i + 1].position;
        const glm::vec3 c = rock.vertices[i + 2].position;
        for (std::size_t k = i; k < i + 3; ++k) { rock.vertices[k].normal = glm::normalize(glm::cross(b - a, c - a)); }
    }
    rock.submeshes = ball.submeshes;   // one, over all indices, and there are as many as in the ball
    return rock;
}
```

A rock knows two nodes: its own, and the one that it flies to. In `SceneGraphDemo.h`,
include `<cstdint>`, and put this at the top of the private half:

```cpp
    // Chapter 63: a rock on its way.
    struct Rock
    {
        scene::NodeIndex node;
        scene::NodeIndex target;
    };
```

The two functions go below `DrawPanel`, and the members after `m_moonOrbit`:

```cpp
    void             ThrowRock(const scene::Transform& from, scene::NodeIndex target);
    void             FlyRocks(float deltaSeconds);
```

```cpp
    scene::NodeIndex              m_rocksNode   = scene::INVALID_NODE;        // Chapter 63: what the rocks hang on
    std::vector<Rock>             m_rocks;
    uint32_t                      m_rockMesh    = scene::NO_COMPONENT;        // for now one mesh for all of them
    uint32_t                      m_thrown      = 0;                          // so far
```

In `BuildScene` go a material, a mesh, and an empty node. They stand after the other
materials, after the other meshes, and above "The main camera":

```cpp
    const uint32_t rockColor   = m_scene.AddMaterial({ .name = "Rock",   .baseColor = { 0.30f, 0.24f, 0.18f, 1.0f } });
```

```cpp
    m_rockMesh                = m_scene.AddMesh("Rock",   withMaterial(makeRock(1), rockColor));
```

```cpp
    // Chapter 63: what comes later hangs on nodes of its own. More than eight children, and the root's row would close.
    m_rocksNode = m_scene.AddNode("Rocks");
```

A rock starts at the camera, and that is a point of the world. A node's translation is given
in its parent's space. So you need the way back, at file scope, below `makeRock`. (Chapter
12's `SetWorldTransform` could do it, too. But it begins with a walk over the whole tree,
and here it would do that for every rock.)

```cpp
// File scope (Chapter 63). Where a point of the world is, seen from `parent`: a node's translation is given there.
// Scene::SetWorldTransform can do it, too, but it begins with a walk over the whole tree, and for each rock again.
static glm::vec3 seenFrom(const pf::scene::Scene& scene, pf::scene::NodeIndex parent, glm::vec3 point)
{
    return glm::vec3(glm::inverse(scene.GetNode(parent).world) * glm::vec4(point, 1.0f));
}
```

`ThrowRock` makes the node. It goes above `Update`:

```cpp
void SceneGraphDemo::ThrowRock(const scene::Transform& from, scene::NodeIndex target)
{
    ++m_thrown;
    const scene::NodeIndex parent = m_rocksNode;
    const glm::vec3        start  = from.translation + from.Forward() - 0.4f * from.Up();   // below the camera, a little ahead
    const scene::NodeIndex node   = m_scene.AddNode("Rock " + std::to_string(m_thrown), parent,
        { .translation = seenFrom(m_scene, parent, start) });
    m_scene.SetMesh(node, m_rockMesh);
    m_rocks.push_back({ .node = node, .target = target });
}
```

**Write it:** `FlyRocks`. In each frame every rock goes a little nearer to the origin of its
target, at 12 m/s, and never past it. The target may move. Where both of them are, their
`world` matrices say. The new point is one of the world, so `seenFrom` has to bring it back.
A rock that is less than 0.8 m away stays where it is, for now. (That is about half a box,
and the rock's own radius.)

<details>
<summary>One way to write it</summary>

```cpp
void SceneGraphDemo::FlyRocks(float deltaSeconds)
{
    for (const Rock& rock : m_rocks)
    {
        const glm::vec3 at       = glm::vec3(m_scene.GetNode(rock.node).world[3]);
        const glm::vec3 toTarget = glm::vec3(m_scene.GetNode(rock.target).world[3]) - at;
        const float     distance = glm::length(toTarget);
        if (distance < 0.8f) { continue; }   // for now it stays there

        const glm::vec3 next = at + toTarget * std::min(12.0f * deltaSeconds / distance, 1.0f);   // 12 m/s, and never too far
        m_scene.EditLocal(rock.node).translation = seenFrom(m_scene, m_scene.GetNode(rock.node).parent, next);
    }
}
```

</details>

In `Update`, between steps 2 and 3:

```cpp
    // Chapter 63: the rocks.
    FlyRocks(input.deltaSeconds);
    const bool thrown = ImGui::IsKeyPressed(ImGuiKey_T, false) && !ImGui::GetIO().WantTextInput;   // but not a t in a name
    if (thrown && m_editor.selected != scene::INVALID_NODE) { ThrowRock(pose, m_editor.selected); }
```

And the panel. What you work with goes to the top, and the number that you watch right below
it: in a small window the rest falls out of sight. So this stands above "Animate", and the
line about nodes goes out of its old place:

```cpp
        // Chapter 63. First what one works with, and the numbers right below it: in a small window the rest falls out of sight.
        ImGui::SeparatorText("Things that end");
        ImGui::TextUnformatted("T throws a rock at the picked node");
        ImGui::Text("Nodes: %zu", m_scene.NodeCount());

        ImGui::SeparatorText("Drawing");
```

### Checkpoint 1: they come, and stay

Build and run, and choose **Scene graph**. The panel says "Nodes: 27", one more than in
Chapter 12. Click on Box 3, and press T. Throw a few more, at the planet, at the sun, and at
a box on the far side. (If you do not see a rock, pick it in the tree, below **Rocks**, and
press F.)

- What does the rock at the planet do when it has arrived?
- By how much does one rock change "Nodes", and by how much "Prepared draws"? How would you
  get the numbers back?
- Swap the two calls in `Update`: first the throw, then `FlyRocks`. Throw again. Where does
  the rock come from now, and why?

<details>
<summary>Check your answers</summary>

It goes along with the planet. `FlyRocks` asks for the distance in every frame. As soon as
the planet has moved on, the rock flies after it. (The one at the sun is inside it: the
sun's radius is 1.5 m.)

One rock is one node, and one draw while it is in view. You cannot get the numbers back.
`Scene` has no way to take a node out.

With the calls swapped it comes from the middle of the world, under the sun. A new node has
no world matrix yet: it is the identity until step 4 of this frame. `FlyRocks` reads (0, 0,
0) out of it, and goes one step from there. So a new rock has to wait for its first flight
until the next frame. Put the calls back, and let the comment say why:

```cpp
    // Chapter 63: the rocks. New ones come last: a new node has no world matrix before step 4, so it flies from the next frame on.
    FlyRocks(input.deltaSeconds);
    const bool thrown = ImGui::IsKeyPressed(ImGuiKey_T, false) && !ImGui::GetIO().WantTextInput;   // but not a t in a name
    if (thrown && m_editor.selected != scene::INVALID_NODE) { ThrowRock(pose, m_editor.selected); }
```

</details>

---

## 2. A node ends

Chapter 12 said what gets harder with numbers: deleting. So its `Scene` has no delete, and
that changes now. If you erase node 5, all nodes behind it move down by one, and every
number above 5 names another node than before. So nothing is erased here. **The place stays,
and is empty.**

**Work it out:** how can you tell an empty place from a node? You could add a `bool`. But
look at the members of `Node` first. Which of them has a value that no living node has,
except for one that you know?

<details>
<summary>Check your answer</summary>

`parent`. Every node has one, but for the root, and the root is always at 0. So a place that
is not 0 and has no parent is empty. A fresh `Node{}` looks exactly like that: no parent, no
children, no mesh and no camera. So all the loops that run over `NodeCount()` pass over it,
and none of them has to change. The panel's list of cameras is one.

```cpp
bool Scene::IsAlive(NodeIndex node) const
{
    // Every node but the root has a parent. An empty place has none.
    return node < m_nodes.size() && (node == ROOT_NODE || m_nodes[node].parent != INVALID_NODE);
}
```

Two comments in `Scene.h` can say it, too:

```cpp
    NodeIndex              parent = INVALID_NODE;   // INVALID_NODE only for the root, and in an empty place
```

```cpp
    // Nodes. A loop over all places meets empty ones, too: they have no parent, no mesh, no camera and no light.
```

(Lights come in Chapter 16.)

</details>

So `Scene` gets a question, `IsAlive`. Write it, below `AddNode`. In the header, above
"Nodes.", go its declaration and that of the function which comes next:

```cpp
    // Ending (Chapter 63).
    bool        IsAlive(NodeIndex node) const;       // is there a node in this place?
    void        RemoveNode(NodeIndex node);          // for now public: it ends at once, with everything below it
```

<a id="ch63-branch"></a>

### Attempt CH63-branch: a node ends, and all below it

Write `Scene::RemoveNode`.

- The node ends, and with it every node below it, however deep.
- What has ended leaves an empty place, `Node{}`. No other node moves.
- Nobody in the tree names an empty place afterwards.
- The root never ends. For a node that has ended already nothing happens.
- Careful: you go through a list that belongs to the very thing that you are emptying.

**Acceptance:** throw rocks as below. The rock and its target leave the picture and the
tree, and nothing else does. At the end of this section the supplied test asks more.

**Transfer:** you could also keep the children, and hang them on the grandparent. When would
somebody want that? Which function of `Scene` does most of it already?

<details>
<summary>Hint 1: who names it</summary>

Two sorts of nodes: its parent, in the list of children, and its children, in `parent`. The
children end as well. So only one list has to change.

</details>

<details>
<summary>Hint 2: the walk</summary>

A function that calls itself for each child works, if it copies the list first. A list of
the nodes that are still to be visited works without calls. `WorldBounds` has one.

</details>

<details>
<summary>Hint 3: the order in one place</summary>

First take the children's numbers out of the node. Then empty it.

</details>

<details>
<summary>Worked solution: <code>RemoveNode</code></summary>

```cpp
void Scene::RemoveNode(NodeIndex node)
{
    if (node == ROOT_NODE || !IsAlive(node)) { return; }

    std::vector<NodeIndex>& siblings = m_nodes[m_nodes[node].parent].children;
    siblings.erase(std::find(siblings.begin(), siblings.end(), node));

    std::vector<NodeIndex> toVisit{ node };
    while (!toVisit.empty())
    {
        const NodeIndex index = toVisit.back();
        toVisit.pop_back();
        Node& ended = m_nodes[index];
        toVisit.insert(toVisit.end(), ended.children.begin(), ended.children.end());

        ended = Node{};   // an empty place
    }
}
```

The nodes further down are not taken out of their parents' lists, because those parents end, too.

**The transfer.** A crate breaks, and what lay on it should stay in the world. `Reparent`
keeps a node where it is and gives it a new parent. So call it for each child, with the
grandparent, and remove the node after that. (It may refuse, because of a shear. Then you
have to decide.)

</details>

### Three clicks

Now a rock ends when it hits, and so does what it has hit. In `FlyRocks` this is the first
line in the loop:

```cpp
        if (!m_scene.IsAlive(rock.target)) { continue; }   // for now
```

This takes the place of the line that ended with "for now it stays there":

```cpp
        if (distance < 0.8f)
        {
            m_scene.RemoveNode(rock.node);
            m_scene.RemoveNode(rock.target);
            continue;
        }
```

And below the loop, the rocks that are gone leave the list:

```cpp
    std::erase_if(m_rocks, [&](const Rock& rock) { return !m_scene.IsAlive(rock.node); });
```

Build and run. Throw at Box 5, and at another box. It looks right. Then try these three.
Start the program again for each, and **predict** first what will happen:

1. Click on Box 3 and press T. When it is gone, look at the fields below the tree, and into
   the picture, below the sun.
2. Leave Animate on. Pick **MoonOrbit** in the tree, press T, and wait. Then look at its Rotation.
3. Under "Look through" choose **PlanetCamera**. Pick **Planet** in the tree, and press T.

<details>
<summary>What you see, and why</summary>

1. The fields show a node without a name, at 0, 0, 0. In the middle of the world stand three
   axes. `m_editor.selected` still has the box's number. The panel only asks whether it is
   smaller than `NodeCount()`, and it is: the place is still there.
2. The numbers run on, in a node that has no name. `m_moonOrbit` still has its number, and
   `EditLocal` only asks whether there is such a place. So the animation writes into an
   empty place, in every frame.
3. The program ends. (A Debug build may first show a window that says
   `abort() has been called`.) `Update` has taken `cameraNode` at its top. A few lines later
   `FlyRocks` ends the planet, and the camera with it. Then the camera's panel asks for the
   camera of an empty place, number `NO_COMPONENT`. `m_cameras.at` throws, and nobody
   catches it.

</details>

`RemoveNode` is right in all three cases. The mistake is always somewhere else: somebody has
kept a number.

### Who keeps a number?

**Work it out.** Go through `Scene/` and `Demos/SceneGraph/`, and search for `NodeIndex`.
Whenever somebody *keeps* one, write it into a table: who it is, and until when they keep
it. A line that only hands a number on does not count. Whoever keeps a reference to a node
belongs in the table, too. And what about `m_draws`?

<details>
<summary>Check your table</summary>

| Who | Until when |
| --- | --- |
| A node's `parent` and `children` | As long as the node is there. `RemoveNode` puts them right |
| `Scene`'s `m_activeCamera` | Until somebody chooses another camera |
| `selected`, `hovered`, `pressed` and `eulerNode` in the editor's state | From one frame to the next, and on |
| The demo's `m_controlledCamera` | The same |
| The demo's `m_planetOrbit`, `m_moonOrbit` and `m_rocksNode` | As long as the program runs |
| Every rock's `node` and `target` | As long as it flies |
| `cameraNode` in `Update`, `node` and `index` in the inspector, the loops over `children` in the tree | For some lines, in the middle of a function |

`m_draws` keeps no node. A `DrawItem` has a matrix, and the numbers of a mesh and a
material. That is a copy, and a copy does not care whether the node still lives.

There is one more, and it is neither in `Scene` nor in the demo. If you have found it, good.
If not, wait for section 4.

</details>

Look at the second column. There are three ways to deal with somebody who keeps a name, in
this program and in any other:

- **Tell them** when it has ended. For that you have to know them all.
- **Let them ask** whether it is still there, each time before they use it.
- **Wait** until they have let go. A local variable can neither be told nor does it ask. But
  it is gone when its function is over.

### Ask at any time, end once

The local variables are the hard case, and they decide how it works. A node must not end
while one of them is in use. So `FlyRocks` may not end anything. It may only **ask** for it.
The end comes later in the frame, in one place, where no such variable is alive.

**Work it out:** which nodes should never end, whoever asks? Think of what every frame needs.

<details>
<summary>Check your answer</summary>

The root, and the active camera. And with the camera every node that it hangs on, because it
would go along. (You could let another camera take over. But then a rock decides what you
see. Better refuse, and say so.)

```cpp
bool Scene::CanRemove(NodeIndex node) const
{
    return IsAlive(node) && node != ROOT_NODE && !IsInSubtree(m_activeCamera, node);
}
```

`IsInSubtree` walks up from its first argument. So this asks whether the active camera is
`node`, or below it.

</details>

In `Scene.h`, the declaration of `RemoveNode` moves into the private half. In its old place come:

```cpp
    bool        CanRemove(NodeIndex node) const;     // not the root, not the active camera, and nothing that it hangs on
    void        RemoveLater(NodeIndex node) { m_toRemove.push_back(node); }   // with everything below it
    std::size_t RemoveRequested();                   // once per frame: here they end. It says how many had to stay
```

and the last member is the list of what was asked for:

```cpp
    // Chapter 63
    std::vector<NodeIndex>  m_toRemove;          // asked for since the last RemoveRequested
```

**Write it:** `CanRemove` as above, and `RemoveRequested`. Two rocks may ask for the same
box. Somebody may ask for a node and for its parent. If a node has to stay, all others still
go, and nobody asks again for the one that stayed. The answer is how many had to stay. Then
the first line of `RemoveNode` has nothing left to do. Take it out.

<details>
<summary>One way to write it</summary>

```cpp
std::size_t Scene::RemoveRequested()
{
    std::size_t stayed = 0;
    for (const NodeIndex node : m_toRemove)
    {
        if (!IsAlive(node)) { continue; }   // asked for twice, or it went with a node above it
        if (CanRemove(node)) { RemoveNode(node); }
        else                 { ++stayed; }
    }
    m_toRemove.clear();
    return stayed;
}
```

A node that has ended already does not count. It is what was wanted.

</details>

<a id="ch63-place"></a>

### Attempt CH63-place: the one place in a frame

Rocks ask now. In `FlyRocks` the two calls become:

```cpp
            m_scene.RemoveLater(rock.node);
            m_scene.RemoveLater(rock.target);
```

Take the `std::erase_if` below the loop out, too. It has a new home, a function of the demo:

```cpp
    void             EndThings();   // the one place in a frame where things end
```

- It lets the requests happen. If one had to stay, the panel shows a sentence.
  (`std::string m_notice`, and `<string>` in the header.) The next press on T clears it.
- The rocks that are gone leave the list.
- Everybody in your table who keeps an index from one frame to the next is put right. The
  four in the editor's state get a function of `ScenePanels` for it, because every demo that
  lets things end will need it:

```cpp
void forgetRemoved(const Scene& scene, SceneEditorState& state);  // right after RemoveRequested, before a place is used again
```

- `pressed` is an `optional`, and `INVALID_NODE` in it means something: the button went down
  on the background. That is not a node that has ended.
- Then find the line in `Update` for the call. Write down for your line which indices and
  references are in use there, and who comes next.

**Acceptance:** each of the three clicks is right. You build a few lines further down, when
the animation asks, too.

**Transfer:** the inspector will get a button "Remove". Suppose that `RemoveNode` were still
public. What would go wrong if the button called it at once? And if a button in a row of the
tree did?

<details>
<summary>Hint 1: from where to where</summary>

`cameraNode` is taken in step 1. Where is it used for the last time? And what is the first
thing in `Update` that is made *out of* the nodes?

</details>

<details>
<summary>Hint 2: who asks when</summary>

Whoever is told in `EndThings` must be told before anybody else can use the number again. So
do it right after `RemoveRequested`, in the same function.

</details>

<details>
<summary>Hint 3: the four in the state</summary>

A small lambda says whether a node *has ended*: it is not `INVALID_NODE`, and it is not alive.

</details>

<details>
<summary>Worked solution: <code>EndThings</code>, and where it stands</summary>

`ScenePanels.h` gets the declaration below `drawNodeInspector`. In `ScenePanels.cpp`, above
`drawSelection`:

```cpp
void forgetRemoved(const Scene& scene, SceneEditorState& state)
{
    const auto ended = [&](NodeIndex node) { return node != INVALID_NODE && !scene.IsAlive(node); };
    if (ended(state.selected))  { state.selected  = INVALID_NODE; }
    if (ended(state.hovered))   { state.hovered   = INVALID_NODE; }
    if (ended(state.eulerNode)) { state.eulerNode = INVALID_NODE; }
    if (state.pressed && ended(*state.pressed)) { state.pressed.reset(); }
}
```

In `SceneGraphDemo.h`, `<string>`, the declaration, and the last member:

```cpp
    std::string                   m_notice;                                   // why something did not happen
```

In `SceneGraphDemo.cpp`, above `Update`:

```cpp
void SceneGraphDemo::EndThings()
{
    const std::size_t stayed = m_scene.RemoveRequested();
    if (stayed > 0) { m_notice = "A node stays: it is the root, the camera you look through, or something that this camera hangs on."; }
    std::erase_if(m_rocks, [&](const Rock& rock) { return !m_scene.IsAlive(rock.node); });

    // Whoever keeps an index asks now, while the places are still empty.
    scene::forgetRemoved(m_scene, m_editor);
    if (!m_scene.IsAlive(m_controlledCamera)) { m_controlledCamera = scene::INVALID_NODE; }
}
```

In `Update` in place of the line that throws, and in `DrawPanel` below the line about T:

```cpp
    if (thrown && m_editor.selected != scene::INVALID_NODE)
    {
        m_notice.clear();   // here, where somebody asks, and not in ThrowRock
        ThrowRock(pose, m_editor.selected);
    }
```

```cpp
        if (!m_notice.empty()) { ImGui::TextWrapped("%s", m_notice.c_str()); }
```

And in `Update`, between steps 3 and 4:

```cpp
    // Chapter 63: here things end, and nowhere else. No index and no reference is in use, and the draw list is not made yet.
    EndThings();
```

Above this line, `cameraNode` is still needed: `drawCameraPanel` is its last user. Below it,
`UpdateWorldTransforms` and `CollectDraws` read the tree, and should not find what has
ended.

Everywhere above the panels it works, too, but what the inspector asks for then waits for
the next frame. Between the inspector and `drawCameraPanel` it is wrong. In the inspector
you may have chosen another camera in this very frame. Then `cameraNode` is no longer the
active one, and nothing protects it. Below the list of draws a thing that has ended would be
drawn once more. Today that does no harm. On page 2 its mesh ends in the same place, and
then the list would name a mesh that is gone.

**The transfer.** In the inspector `node` is a reference, and it is in use down to the last
line. After `RemoveNode` it would show an empty node. With today's lines nothing worse
happens, but that is luck. In a row of the tree it would go wrong at once. The loop walks
through `children`, and the call takes something out of that very list.

</details>

### The others

The animation is told by nobody. But it looks in every frame, so it can **ask**. In step 2
of `Update`:

```cpp
    // 2. The animation turns the two orbit pivots, nothing else, as long as they are there.
    if (m_animate)
    {
        m_planetAngle += 0.35f * input.deltaSeconds;
        m_moonAngle   += 1.60f * input.deltaSeconds;
        const auto turn = [&](scene::NodeIndex orbit, float angle) {
            if (m_scene.IsAlive(orbit)) { m_scene.EditLocal(orbit).rotation = glm::angleAxis(angle, glm::vec3(0.0f, 1.0f, 0.0f)); }
        };
        turn(m_planetOrbit, m_planetAngle);
        turn(m_moonOrbit, m_moonAngle);
    }
```

Build and run. Try the three clicks again. What does each of them do now?

<details>
<summary>Check your answers</summary>

The first leaves nothing picked. After the second, the moon and its orbit are gone, and the
planet goes on. At the third the rock vanishes, the planet stays, and the panel says that a
node stays.

</details>

From now on an empty place in the wrong hands is a mistake, and it should show at once. All
of `Scene`'s asserts but one ask `IsAlive` now, instead of comparing with `m_nodes.size()`:

```cpp
// AddNode
    assert(IsAlive(parent) && "AddNode: no such parent");
// EditLocal, SetVisible and SetName
    assert(IsAlive(node));
// SetMesh
    assert(IsAlive(node) && (mesh == NO_COMPONENT || mesh < m_meshes.size()));
// SetCamera
    assert(IsAlive(node) && (camera == NO_COMPONENT || camera < m_cameras.size()));
// SetActiveCamera
    assert(IsAlive(node) && m_nodes[node].camera != NO_COMPONENT && "not a camera node");
// Reparent
    assert(IsAlive(node) && IsAlive(newParent));
```

(If you have been in Chapter 16 already: `SetLight`, too.)

**Which one stays, and why?** (It is in `GetNode`.)

<details>
<summary>Check your answer</summary>

`GetNode` may look into an empty place. The loops over all places do that, such as the one
in `DrawPanel`. They find a node without a camera, and go on.

</details>

The rocks' own node is the last one. Somebody can remove "Rocks", and then the next
`AddNode` asks for a parent that is gone. So ask, and make a new one. It has no world matrix
yet, and `ThrowRock` needs that one line later: the trap of Checkpoint 1 once more. So the
matrices are made at once. At file scope, above `seenFrom`:

```cpp
// File scope (Chapter 63). An empty node that others hang on. If somebody has removed it, a new one is made.
static pf::scene::NodeIndex groupNode(pf::scene::Scene& scene, pf::scene::NodeIndex& group, const char* name)
{
    if (!scene.IsAlive(group))
    {
        group = scene.AddNode(name);
        scene.UpdateWorldTransforms();   // seenFrom may ask for its world matrix at once
    }
    return group;
}
```

In `BuildScene` it takes the place of `m_rocksNode = ...`, and the demo says that things may
end here. In `ThrowRock` it gives the parent:

```cpp
    groupNode(m_scene, m_rocksNode, "Rocks");
    m_editor.offerRemove = true;
```

```cpp
    const scene::NodeIndex parent = groupNode(m_scene, m_rocksNode, "Rocks");
```

And the button. The USD viewer has the same inspector, and there nothing ends. So the state
says who offers it, after `lookAt`:

```cpp
    bool      offerRemove = false;       // Chapter 63: this demo lets things end, so the inspector has a button for it
```

In `drawNodeInspector`, below "Look at it (F)":

```cpp
            if (state.offerRemove)
            {
                // Only asked for: `node` is in use down to the end of this function.
                ImGui::BeginDisabled(!scene.CanRemove(index));
                if (ImGui::Button("Remove (Del)")) { scene.RemoveLater(index); }
                ImGui::EndDisabled();
            }
```

The key Del does not belong there. The inspector is drawn only while its window is open, and
you may have folded it up to see more of the picture. So the key stands in `Update`, below
T:

```cpp
    const bool remove = ImGui::IsKeyPressed(ImGuiKey_Delete, false) && !ImGui::GetIO().WantTextInput;   // but not in a text field
    if (remove) { m_scene.RemoveLater(m_editor.selected); }   // nothing picked: a place in which nobody is alive
```

### The supplied test

`Tests/TutorialHarness/ThingsThatEndTests.cpp` checks this chapter on the CPU, one stage for
each checkpoint from 2 to 6. It opens no window. On the `start` branch it stands at stage 0.
In your `premake5.lua`, directly under the line `if _OPTIONS["tutorial-tests"] then`, add:

```lua
    -- Chapter 63: nodes, meshes and buffers that end, on the CPU, one stage per checkpoint. It compiles what it tests, and
    -- links no Vulkan. A name with a star may match nothing: those files come with later checkpoints or chapters.
    project "TutorialThingsThatEndTests"
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files {
            "Tests/TutorialHarness/ThingsThatEndTests.cpp",
            "Source/PillowFort/Scene/Scene.cpp",
            "Source/PillowFort/Scene/ScenePanels.cpp",
            "Source/PillowFort/Scene/Bounds.cpp",
            "Source/PillowFort/Scene/Transform.cpp",
            "Source/PillowFort/Scene/Camera.cpp",
            "Source/PillowFort/Scene/OrbitController.cpp",
            "Source/PillowFort/Scene/MeshGenerators.cpp",
            "Source/PillowFort/DebugPanels/DemoPanel.cpp",
            "Source/PillowFort/VulkanGraphics/DeletionQueue*.cpp",   -- Checkpoint 6
            "Source/PillowFort/Scene/Tangents*.cpp",                 -- Chapter 15
            "Source/PillowFort/Scene/Light*.cpp",                    -- Chapter 16
            "Source/PillowFort/Scene/SceneProperties*.cpp"           -- Chapter 45
        }
        includedirs { "Vendor/GLFW/include", "Vendor/ImGui", "Vendor/ImGui/backends" }
        links { "ImGui", "GLFW" }
        removelinks { "vulkan-1" }
```

(If you have no such line yet, take the option and the block from the end of [Chapter 1,
section 3](01-Environment-And-Build.md#3-the-corrected-workspace).) Near the top of the test, set the stage:

```cpp
#define PF_TEST_STAGE 2   // raised at the checkpoints 2 to 6 of Chapter 63
```

Then generate, build the test, and run it:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Debug /p:Platform=x64 /t:TutorialThingsThatEndTests
if ($LASTEXITCODE -ne 0) { throw 'The test build failed.' }
& .\Build\Artifacts\Debug\TutorialThingsThatEndTests\TutorialThingsThatEndTests.exe
```

Its last line is `PASS: things that end, stage 2 (161 checks)`. A line with `FAIL:` says
what was asked, what was expected, and what came, and it ends the run.

### Checkpoint 2: three clicks, three answers

Build all of it, and run.

- The three clicks once more. No assert may speak.
- Click on a box and press Del. Then fold the Scene window up, and do it once more. Pick
  **Sun**, and press the button. What goes along?
- Pick **Root**. The button is grey. Throw a rock at it all the same.
- Type a name with a t in it for a box, and take a letter away with Del.
- Pick **Rocks** and press Del. Then pick a box, and throw again.
- Pick Box 3, and press T twice, one right after the other. What does the second rock do?

<details>
<summary>Check your answers</summary>

Del works with the window folded up, too: `Update` reads it, and not the inspector. With the
sun go the planet, its camera and the moon.

The rock at the root flies to the middle of the world, and is gone there. The root stays,
with the same sentence.

While you type, T and Del belong to the text field: no rock flies, and the box stays.

After Del on "Rocks", the rocks in the air are gone. The next throw makes a new "Rocks", at
the end of the tree.

The second rock stops in the air, and hangs there. Its target is gone, and it has nowhere to
go. Leave it like that for one more section.

"Nodes" still climbs with every throw. It counts places.

</details>

---

## 3. Places are used again

A place stays for ever, and nobody uses it. Is that bad? Make many, and see. The demo gets a
button that adds a box. And it gets a **Storm**: in every frame a new box and a rock at it,
as long as fewer than 64 rocks are in the air.

In the header go a function and four members:

```cpp
    scene::NodeIndex AddBox();
```

```cpp
    scene::NodeIndex              m_newBoxesNode = scene::INVALID_NODE;
    uint32_t                      m_boxMesh      = scene::NO_COMPONENT;
    uint32_t                      m_boxesAdded   = 0;
    bool                          m_storm        = false;
```

In `BuildScene`, `boxMesh` becomes the member, in both places. The new boxes get a node of
their own, above "Rocks":

```cpp
    m_boxMesh                 = m_scene.AddMesh("Box",    withMaterial(scene::makeCube(1.0f), boxColor));
```

```cpp
        m_scene.SetMesh(box, m_boxMesh);
```

```cpp
    groupNode(m_scene, m_newBoxesNode, "New boxes");
```

The function goes above `ThrowRock`:

```cpp
scene::NodeIndex SceneGraphDemo::AddBox()
{
    const float angle  = 2.4f * static_cast<float>(m_boxesAdded);   // radians: not near the last ones
    const float height = 2.0f + static_cast<float>(m_boxesAdded % 5);
    ++m_boxesAdded;
    const scene::NodeIndex box = m_scene.AddNode("New box " + std::to_string(m_boxesAdded),
        groupNode(m_scene, m_newBoxesNode, "New boxes"),
        { .translation = { 8.0f * std::cos(angle), height, 8.0f * std::sin(angle) } });
    m_scene.SetMesh(box, m_boxMesh);
    return box;
}
```

In `Update`, below the `if` that throws, and in `DrawPanel`, below the line about T:

```cpp
    if (m_storm && m_rocks.size() < 64) { ThrowRock(pose, AddBox()); }
```

```cpp
        if (ImGui::Button("Add a box")) { AddBox(); }
        ImGui::SameLine();
        ImGui::Checkbox("Storm", &m_storm);
```

So `ThrowRock` has two callers now, and only one of them is a person. That is why the
sentence in the panel is cleared where the key is read. In `ThrowRock` the storm would wipe
it away before anybody could read it.

Build and run. "Nodes" says 28. Tick **Storm**, and look at it for a while. Untick it, and
wait until the last rock has hit.

The picture is back where it was, and the tree, too. The number is not. The new boxes stand
about 22 m from the camera. A rock starts a little ahead and has arrived 0.8 m before the
box, so it flies for about 1.7 seconds. With 64 in the air that makes 38 hits in a second,
and each leaves two empty places.

**Work it out:** a place that is never used again has one great advantage. Which? And what
does it cost? A `Node` is 184 bytes in a Release build. Take a storm of one hour.

<details>
<summary>Check your answer</summary>

The number stays a perfect name for ever. It names the one node or nothing, and `IsAlive` is
always right.

76 places a second are about 270,000 in an hour, or 50 MB. And each loop over all places
goes through them, in every frame. For a small game it may be good enough. For a storm it is
not.

</details>

### A list of free places

So an empty place goes on a list, and the next node takes one from there. In `Scene.h`,
below `m_toRemove`, and below `RemoveRequested`:

```cpp
    std::vector<NodeIndex>  m_freeNodes;         // empty places, to be used again
```

```cpp
    std::size_t LiveNodeCount() const { return m_nodes.size() - m_freeNodes.size(); }
```

At the end of the loop in `RemoveNode`:

```cpp
        ended = Node{};
        m_freeNodes.push_back(index);
```

**Write it:** `AddNode`. It takes the place that was freed last, or a new one at the end if
none is free. Nothing of the old node may be left in the new one. And look at the last
parameter. Somebody may write `AddNode("Copy", parent, scene.GetNode(model).local)`. What
does that reference point into?

<details>
<summary>One way to write it</summary>

```cpp
NodeIndex Scene::AddNode(std::string name, NodeIndex parent, const Transform& local)
{
    assert(IsAlive(parent) && "AddNode: no such parent");

    // Made first: `local` may lie in m_nodes, which push_back can move.
    Node      node{ .name = std::move(name), .parent = parent, .local = local };
    NodeIndex index = static_cast<NodeIndex>(m_nodes.size());
    if (m_freeNodes.empty())
    {
        m_nodes.push_back(std::move(node));
    }
    else
    {
        index = m_freeNodes.back();
        m_freeNodes.pop_back();
        m_nodes[index]  = std::move(node);
    }
    m_nodes[parent].children.push_back(index);
    return index;
}
```

`local` may lie in `m_nodes` itself. When the vector grows, it moves, and the reference
points into freed memory. So the new node is finished before the vector is touched.

</details>

In `DrawPanel` the number becomes two:

```cpp
        ImGui::Text("Nodes: %zu in %zu places", m_scene.LiveNodeCount(), m_scene.NodeCount());
```

### Checkpoint 3: and two more faults

Raise the test's stage to 3, build all, and run both. The test says
`PASS: things that end, stage 3 (206 checks)`.

Tick **Storm** again. How high does the second number get, and why not higher? Then untick
it, and wait. You are back at 28 nodes.

<details>
<summary>Check your answer</summary>

At most 156. That is 28, and 64 rocks with a box each. There are never more nodes alive than
that, so there are never more places. (Boxes that you add by hand come on top.)

</details>

Start again, and try two things. **Predict** first.

1. Pick Box 3, and press T twice. The second rock hangs in the air. Now press **Add a box**.
2. Start again, with Animate on. Pick **Planet**, press T, and wait. Then press **Add a
   box**, and once more. Look at both boxes for a while.

<details>
<summary>What you see, and why</summary>

1. The hanging rock turns to the new box, flies there, and both are gone. The rock still has
   the number of Box 3. That place was freed last, so the new box got it. `IsAlive` says
   yes, and it is right: somebody is there. It is only somebody else.
2. The second box turns on the spot, as fast as the moon went round. It has the place of
   MoonOrbit, and the animation still turns whoever is there.

Why the second? `RemoveNode` empties Planet, PlanetCamera, MoonOrbit and Moon, in this
order. The first new box takes the place that was freed last, the moon's. The second takes
MoonOrbit's. (If yours goes through the children in another order, it is another box.)

</details>

The place was used again, and with it the name. Both ask before they do something, but they
ask the wrong question. "Is somebody there?" is not "Is it still the same?"

---

## 4. A name that can be checked

You could go on telling them. In `EndThings` you could look through the rocks and the two
orbits, too, as `forgetRemoved` does for the panels. That works for everybody on your list.
But is the list complete? The next one may be a script's variable, and nobody can look into
that.

**Work it out:** then the name has to be better. A number says which place. What would you
write down next to it, so that you notice when the place has changed hands? Where does the
scene keep its half of that? When does it change?

<details>
<summary>Check your answer</summary>

A count: how many nodes have ended in this place. The scene keeps it in the place, and the
name keeps the count of the day on which it was made. They are equal as long as nobody has
ended there. The usual word for it is the **generation**, and the pair of place and
generation is a **handle**.

A ticket for the cloakroom is the same. Hook 12 is not enough, if yesterday's ticket for
hook 12 still works today.

</details>

In `Scene.h`, above `Node`, as the last member of `Node`, and above `CanRemove`:

```cpp
// Chapter 63: a name for a node that can be kept. An index says only the place, and a place is used again.
struct NodeHandle
{
    NodeIndex index      = INVALID_NODE;
    uint32_t  generation = 0;            // which of the nodes that this place has had
};
```

```cpp
    uint32_t               generation = 0;          // Chapter 63: how many nodes have ended in this place
```

```cpp
    NodeHandle  HandleOf(NodeIndex node) const;      // no node: a handle that finds nothing
    NodeIndex   Find(NodeHandle handle) const;       // where it is, or INVALID_NODE once it has ended
```

A handle is two numbers of 32 bits. You can copy it, print it, or give it to somebody who
has never heard of C++. It points at nothing, so it can never point into freed memory.

<a id="ch63-find"></a>

### Attempt CH63-find: ask for the same one

- Write `HandleOf` and `Find`. A handle of no node finds nothing, and neither does a place
  behind the last one.
- The generation has to go up once for each node that ends. Find the line. Then follow the
  number through a whole life of the place: a node, nobody, the next node.
- 32 bits come to an end, too. After the last generation the count would be 0 again, and
  very old names would fit. So such a place is never used again. "Nodes" must still be right
  then. `std::size_t m_usedUpNodes` counts such places.
- Requests are names that somebody keeps, too. `RemoveLater` takes a `NodeHandle` now, and
  `RemoveRequested` finds the node.

**Acceptance:** the supplied test at stage 4, once section 4 is typed. It makes a thousand
nodes in one place, and keeps all their names. It also goes near the end of the 32 bits.

**Transfer:** one node ends in the same place in every frame, at 60 frames a second. When
are its generations used up? Was the third point worth a line?

<details>
<summary>Hint 1: two questions in one</summary>

`Find` asks whether somebody is there, and whether it is the same. An empty place has a
generation, too. So a handle that somebody has made up could fit it, if you do not ask both.

</details>

<details>
<summary>Hint 2: when it goes up</summary>

When the node ends, not when the next one comes. From that moment on no old name fits.

</details>

<details>
<summary>Hint 3: where it gets lost</summary>

Twice a fresh `Node` is put into the place, and a fresh `Node` has generation 0. In
`RemoveNode` read the old generation before you empty the node, and write the next one into
the empty node. In `AddNode` the new node takes over what stands in the place.

</details>

<details>
<summary>Worked solution: <code>HandleOf</code>, <code>Find</code>, and the count</summary>

```cpp
NodeHandle Scene::HandleOf(NodeIndex node) const
{
    if (!IsAlive(node)) { return {}; }
    return { .index = node, .generation = m_nodes[node].generation };
}

NodeIndex Scene::Find(NodeHandle handle) const
{
    const bool sameNode = IsAlive(handle.index) && m_nodes[handle.index].generation == handle.generation;
    return sameNode ? handle.index : INVALID_NODE;
}
```

In `RemoveNode`, in place of the last two lines in the loop:

```cpp
        const uint32_t generation = ended.generation + 1;   // from here on no old handle fits
        ended = Node{ .generation = generation };
        if (generation != UINT32_MAX) { m_freeNodes.push_back(index); }
        else                          { ++m_usedUpNodes; }   // the next number would be 0 again, and old handles would fit
```

In `AddNode`, in the branch for a free place, above the line that moves the node in:

```cpp
        node.generation = m_nodes[index].generation;   // RemoveNode has counted it up
```

So this is what one place goes through. Box 3 is in place 11:

![One place in the list of nodes, at three moments. First Box 3 is in place 11, with generation 0. RemoveNode leaves the place empty, with generation 1. Then AddNode puts New box 1 there, and the generation stays 1. The index 11, kept since Box 3 was there, finds Box 3, then nobody, then New box 1, which is not the same one. The handle of place 11 and generation 0 finds Box 3, and after that nothing.](images/one-place-used-again.svg)

`RemoveRequested` finds before it asks:

```cpp
std::size_t Scene::RemoveRequested()
{
    std::size_t stayed = 0;
    for (const NodeHandle handle : m_toRemove)
    {
        const NodeIndex node = Find(handle);
        if (node == INVALID_NODE) { continue; }   // asked for twice, or it went with a node above it
        if (CanRemove(node)) { RemoveNode(node); }
        else                 { ++stayed; }
    }
    m_toRemove.clear();
    return stayed;
}
```

In `Scene.h`: the comment above `IsAlive`, `RemoveLater`, the number of living nodes, the
list, and one new member:

```cpp
    // Ending (Chapter 63). A NodeIndex is good until the next RemoveRequested. Whoever keeps a node longer keeps its handle.
```

```cpp
    void        RemoveLater(NodeHandle node) { m_toRemove.push_back(node); }   // with everything below it
```

```cpp
    std::size_t LiveNodeCount() const { return m_nodes.size() - m_freeNodes.size() - m_usedUpNodes; }
```

```cpp
    std::vector<NodeHandle> m_toRemove;          // asked for since the last RemoveRequested
```

```cpp
    std::size_t             m_usedUpNodes = 0;   // empty places that are never used again
```

**The transfer.** 4,294,967,295 / 60 / 86,400 days, that is about 2.3 years. Without the
line the mistake would come once in years, and nobody would ever find it. With 8 bits the
same place is through after four seconds.

</details>

### Who needs one?

**Work it out.** Take your table again. Who has to keep a handle from now on? For whom is an
index still enough, and why?

<details>
<summary>Check your answer</summary>

| Who | What they keep |
| --- | --- |
| The rocks, the two orbits, "Rocks", "New boxes", and the list of requests | A handle. They look later, when the place may have changed hands |
| `selected`, `hovered`, `pressed`, `eulerNode`, `m_controlledCamera` | An index. `EndThings` asks for them while the places are still empty |
| `parent`, `children`, `m_activeCamera` | An index. `RemoveNode` keeps the first two right, and the camera cannot end |
| Local variables | An index. Nothing ends while they are there |

So the rule is: **an index is good until the next `RemoveRequested`. Whoever keeps a node
longer keeps a handle, or is told.** A handle for everybody would be right, too. It costs a
`Find` at every use.

</details>

The demo's changes are small. In `Rock`, and among the members, where the first two and the
two group nodes change their type:

```cpp
        scene::NodeHandle node;
        scene::NodeHandle target;
```

```cpp
    scene::NodeHandle             m_planetOrbit;                              // the pivots the animation turns
    scene::NodeHandle             m_moonOrbit;
    scene::NodeHandle             m_rocksNode;                                // Chapter 63: what the rocks hang on
    scene::NodeHandle             m_newBoxesNode;
```

In `BuildScene` the two orbits become local variables, and the members take their handles at
the end:

```cpp
    const scene::NodeIndex planetOrbit = m_scene.AddNode("PlanetOrbit", sun);
    const scene::NodeIndex planet = m_scene.AddNode("Planet", planetOrbit, { .translation = { 5.0f, 0.0f, 0.0f } });
    m_scene.SetMesh(planet, planetMesh);
    const scene::NodeIndex moonOrbit = m_scene.AddNode("MoonOrbit", planet);
    const scene::NodeIndex moon = m_scene.AddNode("Moon", moonOrbit, { .translation = { 1.4f, 0.0f, 0.0f } });
    m_scene.SetMesh(moon, moonMesh);
    m_planetOrbit = m_scene.HandleOf(planetOrbit);   // Chapter 63: kept for long, and with Animate off nobody looks
    m_moonOrbit   = m_scene.HandleOf(moonOrbit);
```

`groupNode` and the animation's `turn` find before they do anything:

```cpp
// File scope (Chapter 63). An empty node that others hang on. If somebody has removed it, a new one is made.
static pf::scene::NodeIndex groupNode(pf::scene::Scene& scene, pf::scene::NodeHandle& group, const char* name)
{
    pf::scene::NodeIndex node = scene.Find(group);
    if (node == pf::scene::INVALID_NODE)
    {
        node  = scene.AddNode(name);
        group = scene.HandleOf(node);
        scene.UpdateWorldTransforms();   // seenFrom may ask for its world matrix at once
    }
    return node;
}
```

```cpp
        const auto turn = [&](scene::NodeHandle orbit, float angle) {
            const scene::NodeIndex node = m_scene.Find(orbit);
            if (node != scene::INVALID_NODE) { m_scene.EditLocal(node).rotation = glm::angleAxis(angle, glm::vec3(0.0f, 1.0f, 0.0f)); }
        };
```

In `ThrowRock` and in `EndThings` one line each:

```cpp
    m_rocks.push_back({ .node = m_scene.HandleOf(node), .target = m_scene.HandleOf(target) });
```

```cpp
    std::erase_if(m_rocks, [&](const Rock& rock) { return m_scene.Find(rock.node) == scene::INVALID_NODE; });
```

**Write it:** `FlyRocks`, with handles. Find both nodes first, once for each rock. One of
the two is always there: which, and who sees to that? And what should a rock do whose target
is gone? It shall not hang in the air any longer.

Then one more thought. A rock flies, and meanwhile you drag the row of its target onto the
row of the rock. `Reparent` allows that. How far does the rock have to go now, and in the
next frame?

<details>
<summary>One way to write it</summary>

```cpp
void SceneGraphDemo::FlyRocks(float deltaSeconds)
{
    for (const Rock& rock : m_rocks)
    {
        const scene::NodeIndex node   = m_scene.Find(rock.node);   // always there: EndThings lets go of all others
        const scene::NodeIndex target = m_scene.Find(rock.target);
        if (target == scene::INVALID_NODE)   // another rock was faster
        {
            m_scene.RemoveLater(rock.node);
            continue;
        }

        // It is there at 0.8 m: about half a box, and the rock's own radius. And if somebody has hung the target on the rock,
        // it would fly before the rock for ever.
        const glm::vec3 at       = glm::vec3(m_scene.GetNode(node).world[3]);
        const glm::vec3 toTarget = glm::vec3(m_scene.GetNode(target).world[3]) - at;
        const float     distance = glm::length(toTarget);
        if (distance < 0.8f || m_scene.IsInSubtree(target, node))
        {
            m_scene.RemoveLater(rock.node);
            m_scene.RemoveLater(rock.target);
            continue;
        }
        const glm::vec3 next = at + toTarget * std::min(12.0f * deltaSeconds / distance, 1.0f);   // 12 m/s, and never too far
        m_scene.EditLocal(node).translation = seenFrom(m_scene, m_scene.GetNode(node).parent, next);
    }
}
```

The rock itself is always there, because `EndThings` takes all others off the list in the
frame in which they end. A rock without a target asks for its own end.

A target that hangs on its own rock moves along with it, so the distance stays the same, and
the rock would fly for ever. `IsInSubtree` finds that out. Then both end where they are.

</details>

The button in the inspector says `scene.RemoveLater(scene.HandleOf(index))`, and in `Update`
the key says:

```cpp
    if (remove) { m_scene.RemoveLater(m_scene.HandleOf(m_editor.selected)); }   // nothing picked: a handle that finds nothing
```

### The one that is still missing

One more keeps a node, and it is in neither `Scene` nor the demo. Its line is in
`ScenePanels.cpp`: a row that you **drag**. While the mouse is on its way, ImGui keeps what
`SetDragDropPayload` has given it, and that is an index. The remedy seems clear. In
`drawNodeRow`, above `PushID`, then where the drag begins, and where it ends:

```cpp
    const NodeHandle handle = scene.HandleOf(index);
```

```cpp
        ImGui::SetDragDropPayload("PF_NODE", &handle, sizeof(handle));
```

```cpp
            NodeHandle dragged;
            std::memcpy(&dragged, payload->Data, sizeof(dragged));
            reparent = { scene.Find(dragged), index };   // INVALID_NODE if it has ended: then nothing is moved
```

Build and run. The two faults of Checkpoint 3 are gone. Try them. Then tick **Storm**, and
open **New boxes** by its arrow. Scroll the tree until **Boxes** is its top row. The boxes
at the top of the list end first, so take a row from further down. Drag it a little to the
left, over the picture, and hold it there. Read the text beside the mouse for some seconds.
Then drop it on **Boxes**.

**Work it out:** what do you see, and how can that be? You have just given ImGui a handle.
What *else* does ImGui remember of a row, from one frame to the next? With what does it
recognise it again?

<details>
<summary>Check your answer</summary>

The text changes. It says "Move New box 84", and a moment later the number is fifty to
ninety higher. Then you drop a box that you have never touched. (Now and then the text turns
into "..." instead. Wait a moment: often a new box comes into the place after all. If none
does, take another row.)

ImGui remembers which row the mouse holds, by the row's **ID**. That ID comes from `PushID`,
and there still stands the index. Your box ends, and in the next frame a new one takes its
place, below the same parent. So its row has the same ID. For ImGui it is the row that you
hold. `BeginDragDropSource` says yes, and your own code hands over the handle of the
stranger.

So the ID has to be the handle. `PushID` also takes a piece of memory, from its beginning to
its end:

```cpp
    const NodeHandle handle = scene.HandleOf(index);   // its bytes are the ID: two numbers, and no gap between them
    ImGui::PushID(reinterpret_cast<const char*>(&handle), reinterpret_cast<const char*>(&handle + 1));
```

A handle is two numbers without a gap between them, so all its bytes have a meaning. (In a
struct with a gap anything may lie there, and the ID would change from frame to frame.)
These two lines take the place of the handle's line and of `PushID`. The comment above them
can say it:

```cpp
    // The label says what hangs on the node; the ID is the handle, so two nodes
    // with the same name are still two rows, and a new node in an old place is
    // a new row. ImGui keeps the ID of a row while it is dragged (Chapter 63).
```

The inspector's fields have the index as their ID, too. There it does no harm: when the
picked node ends, `forgetRemoved` leaves nothing picked, and ImGui lets go of a field that
is no longer drawn.

</details>

An ID that you give to a library is a name that somebody keeps. No search for `NodeIndex` in
your own classes finds it.

### Checkpoint 4: nobody turns

Raise the stage to 4, build all, and run both.

- The test: `PASS: things that end, stage 4 (344814 checks)`. In a Debug build it now takes
  about ten seconds.
- Pick Box 3, and press T twice. The second rock ends right after the first. Then **Add a
  box**: it stays.
- A rock at the planet, and then five boxes. None of them turns.
- Read "Nodes". Then Storm, and a row of "New boxes" held fast. When its box ends, the text
  turns into "...". Drop it: nothing moves.
- Untick Storm, and wait. There are as many nodes as you have read before the storm, in as
  many places as there have ever been nodes at one time.
- Untick Animate, remove **PlanetOrbit**, add a few boxes, and tick Animate again. Nobody
  turns, though the animation has not looked for a long time.

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| The rock starts below the sun | `ThrowRock` runs before `FlyRocks` (section 1) |
| An assert in `AddNode` after you have removed "Rocks" | The parent does not come from `groupNode` (section 2) |
| The picked box ends, and the fields of another one appear | `forgetRemoved` is not called in `EndThings`, or before `RemoveRequested` (sections 2 and 3) |
| A click on the background does not clear the pick any more | `forgetRemoved` resets `pressed` for `INVALID_NODE`, too (section 2) |
| The first throw is right, and from the second on old names fit again | A fresh `Node` has put the generation back to 0, in `RemoveNode` or in `AddNode` (section 4) |

---

## Exit check

- [ ] The test passes at stage 4.
- [ ] After a minute of Storm, with rows of "New boxes" picked, and dropped on "Boxes",
      there are as many nodes as before.
- [ ] Switching to the other demos and back keeps the scene, rocks in the air included.
- [ ] You can say for each member with a `NodeIndex` why it is no `NodeHandle`.

Nodes can end now. But all rocks have shared one mesh so far, and nothing on the graphics
card has ended yet.

Next in this chapter: [Sections 5 to 8 — What the graphics card still reads](ThingsThatEndOnTheCard.md).
