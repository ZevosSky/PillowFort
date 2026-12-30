# 12 — The Scene Graph, page 2: picking in the picture

**Chapter 12's pages:** [1. Sections 1 to 10 — The tree, and what is drawn of it](12-Scene-Graph.md) ·
**2. Sections 11 to 13 — Picking in the picture**.

Page 1 ends with a tree on one side of the screen and a picture on the other, and
neither knows of the other. Open **Boxes** and pick **Box 3**. Which of the sixteen is
it? So far you find out by changing a number and watching what moves. On this page the
picked node gets an outline in the picture, a click on an object picks its node, and one
key takes the camera there. From Chapter 14 on, files bring hundreds of nodes with them,
and this is how you find your way.

![The Scene graph demo with Sun picked in the tree. In the picture a box of bright yellow lines stands round the golden sun, weaker ones round the blue planet and the small grey moon, and three short lines, red, green and blue, start at the sun's centre. The tree and the fields of the picked node stand in one panel.](images/12-picked-sun.png)

(The picture is the finished program's. Your panels stand elsewhere.)

The geometry behind it is small: where a straight line goes through a plane, and which
line lies behind a pixel.

| Checkpoint | What you write | What you run |
| --- | --- | --- |
| 11, end of section 11 | Lines over the picture | The picked node outlined, with everything that hangs on it |
| 12, end of section 12 | The line behind a pixel, and the first thing on it | A click on an object picks it |
| 13, end of section 13 | A box round a whole subtree, and a distance | One key, and the camera is there |

**Prerequisites:** [page 1](12-Scene-Graph.md), with its program at Checkpoint 10. This page
builds on its [section 10](12-Scene-Graph.md#10-culling-on-the-cpu), planes and boxes, and on
[Chapter 10, section 2](10-Cameras-And-Depth.md#2-the-projection-built-by-hand), the way to
the screen. It adds no files, so there is nothing to regenerate.

---

## 11. The picked node, outlined

ImGui can draw over the scene. `ImGui::GetBackgroundDrawList()` is a list that lies
above the picture and below every panel. Its `AddLine(from, to, color, width)` takes two
places in pixels, and `IM_COL32(r, g, b, a)` makes a color. A point of the world gets to
the screen as a vertex does: by the view-projection matrix and the divide by w. Then −1
to 1 is stretched over the window.

**Start with one line.** `ScenePanels` gets a function that the demo calls at the end of
`Update`, with the matrix that it made the frustum from:

```cpp
// From the tree to the picture, and back. After UpdateWorldTransforms, with the active camera's matrix.
void drawSelection(const Scene& scene, const SceneEditorState& state, const glm::mat4& viewProjection);   // marks the picked node
```

For now it draws a single line, from the middle of the world to the origin of the picked
node. Give the way to the screen a function of its own at file scope, `drawWorldLine`,
with two points of the world and a color. You will call it often.

<details>
<summary>One way to write it</summary>

In `ScenePanels.cpp`, above the namespace block and in it:

```cpp
// File scope. A line in the world, drawn over the scene and under the panels. For now: whole, even behind the camera.
static void drawWorldLine(const glm::mat4& viewProjection, glm::vec3 from, glm::vec3 to, ImU32 color)
{
    const ImVec2 display  = ImGui::GetIO().DisplaySize;
    const auto   onScreen = [&](glm::vec3 point) {
        const glm::vec4 clip = viewProjection * glm::vec4(point, 1.0f);
        return ImVec2((clip.x / clip.w * 0.5f + 0.5f) * display.x, (clip.y / clip.w * 0.5f + 0.5f) * display.y);
    };
    ImGui::GetBackgroundDrawList()->AddLine(onScreen(from), onScreen(to), color, pf::debug_panels::uiPixels(1.5f));
}
```

```cpp
void drawSelection(const Scene& scene, const SceneEditorState& state, const glm::mat4& viewProjection)
{
    if (state.selected >= scene.NodeCount()) { return; }   // INVALID_NODE is larger than any index
    drawWorldLine(viewProjection, glm::vec3(0.0f), glm::vec3(scene.GetNode(state.selected).world[3]), IM_COL32(255, 200, 60, 255));
}
```

In the demo's `Update`, after `CollectDraws`:

```cpp
    // 5. The picked node, marked over the picture.
    scene::drawSelection(m_scene, m_editor, viewProjection);
```

</details>

Build and run, and pick **Box 3**. The line ends in the middle of it, from wherever you
look. Or does it? Take the fly controller, click once into the picture, and turn your
back on the scene. Then look up slowly, until something comes into view.

**Work it out.** What is that line doing there? What does the divide by w make of a
point behind the camera?

<details>
<summary>Check your answer</summary>

It hangs in the empty dark in front of you. Behind the camera w is negative, so x and y
change their signs: what lies behind you, low and on the left, lands in front of you,
high and on the right. With only one end behind you, the line runs across the picture to
the wrong side. The GPU never has this trouble: it cuts everything off at the near
plane, *before* the divide. Your lines are pixels already when it sees them, so you have
to cut them yourself.

</details>

### Where a line goes through a plane

Put both ends of a line into the plane's formula from section 10. You get two distances.
If the line goes through the plane, one is positive and the other is negative, and on
the way between them the distance changes evenly.

**Work it out.** One end is 3 m in front of the plane, and the other 1 m behind it.
After which part of the way does the line go through? Write it down for any `start` and
`end`. Does the plane's normal need length 1 for that?

<details>
<summary>Check your answer</summary>

After three quarters. The whole way changes the distance by 4 m, and the first 3 of them
bring it to 0. In general it is **`start / (start - end)`**. A longer normal makes both
distances larger by the same factor, and the factor cancels.

</details>

For your lines the plane is the near one. In clip coordinates that is `z = 0` (section
10), so the two distances are simply the z's of the two ends.

<a id="ch12-mark"></a>

### Attempt CH12-mark: an outline round the picked node

First cut the line. Then make an outline out of lines.

- What lies behind the near plane is cut off before the divide. A line that lies there
  with both ends is not drawn.
- The mesh on the picked node gets an outline: the twelve edges of its box, turned and
  stretched as the node is. (Section 10's `transformBounds` gives something else, a box
  round the turned box.)
- Every visible mesh *below* the node gets an outline, too, in a weaker color. That is
  what moves with it. (The node itself counts as visible, even if it or a node above it
  is hidden. You picked it to find it.)
- Three lines from the node's origin show its axes, X red, Y green and Z blue. They are
  about equally long on the screen, however far away the node is.
- The row under the mouse shows its node in the same way, in white and without axes. So
  you can go down the tree and look.

**Acceptance:** Checkpoint 11.

**Transfer:** In Chapter 19's forest, eight thousand meshes hang below one node. How many
lines is that, in every frame? What would you do about it?

<details>
<summary>Hint 1: eight corners, twelve edges</summary>

Give the corners the numbers 0 to 7. Each of a number's three bits says which side the
corner is on along one axis: the box's `min` or its `max`. Two corners whose numbers
differ in one bit are the ends of an edge.

</details>

<details>
<summary>Hint 2: always the same length</summary>

The divide by w makes far things small, and w is the distance in front of the camera. So
a line that is `0.1 * w` long in the world looks equally long everywhere.

</details>

<details>
<summary>Hint 3: the walk, and the mouse</summary>

A function that marks one node and then calls itself for the children, as
`UpdateSubtree` does. It takes two colors, one for this node and one for those below.
`ImGui::IsItemHovered()`, asked after a row, says whether the mouse is over it. The
state remembers which row that was, until the picture is drawn.

</details>

<details>
<summary>Worked solution: <code>drawSelection</code></summary>

The cut goes into `drawWorldLine`:

```cpp
// File scope. A line in the world, drawn over the scene and under the panels.
static void drawWorldLine(const glm::mat4& viewProjection, glm::vec3 from, glm::vec3 to, ImU32 color)
{
    glm::vec4 a = viewProjection * glm::vec4(from, 1.0f);
    glm::vec4 b = viewProjection * glm::vec4(to, 1.0f);

    // z says how far a point is in front of the near plane, in some unit. What lies behind it is cut off before the
    // divide by w, which would put a point from behind the camera on the wrong side of the screen.
    if (a.z < 0.0f && b.z < 0.0f) { return; }
    const glm::vec4 cut = a + (b - a) * (a.z / (a.z - b.z));   // where z is 0; used only if one end is behind
    if (a.z < 0.0f) { a = cut; }
    if (b.z < 0.0f) { b = cut; }

    const ImVec2 display  = ImGui::GetIO().DisplaySize;
    const auto   onScreen = [&](const glm::vec4& clip) {
        return ImVec2((clip.x / clip.w * 0.5f + 0.5f) * display.x, (clip.y / clip.w * 0.5f + 0.5f) * display.y);
    };
    ImGui::GetBackgroundDrawList()->AddLine(onScreen(a), onScreen(b), color, pf::debug_panels::uiPixels(1.5f));
}
```

Below it, also at file scope:

```cpp
// File scope. The boxes of a node's mesh and of every visible one below it: all that moves with it. Its own is drawn in
// the first color, the others in the second; `boxesLeft` ends it in a scene of thousands.
static void markSubtree(const pf::scene::Scene& scene, pf::scene::NodeIndex index, const glm::mat4& viewProjection,
                        ImU32 own, ImU32 below, int& boxesLeft)
{
    using namespace pf::scene;
    const Node& node = scene.GetNode(index);
    if (node.mesh != NO_COMPONENT && boxesLeft > 0)
    {
        --boxesLeft;
        const Aabb&              box = scene.GetMesh(node.mesh).bounds;
        std::array<glm::vec3, 8> corners;   // the bits of a corner's number say which side it is on, along X, Y and Z
        for (int i = 0; i < 8; ++i)
        {
            const glm::vec3 corner((i & 1) != 0 ? box.max.x : box.min.x, (i & 2) != 0 ? box.max.y : box.min.y,
                                   (i & 4) != 0 ? box.max.z : box.min.z);
            corners[i] = glm::vec3(node.world * glm::vec4(corner, 1.0f));
        }
        for (int i = 0; i < 8; ++i)
        {
            for (const int bit : { 1, 2, 4 })   // an edge joins two corners that differ in one bit
            {
                if ((i & bit) == 0) { drawWorldLine(viewProjection, corners[i], corners[i | bit], own); }
            }
        }
    }
    for (const NodeIndex child : node.children)
    {
        if (scene.GetNode(child).visible && boxesLeft > 0) { markSubtree(scene, child, viewProjection, below, below, boxesLeft); }
    }
}
```

In place of the first `drawSelection`:

```cpp
void drawSelection(const Scene& scene, const SceneEditorState& state, const glm::mat4& viewProjection)
{
    if (state.selected < scene.NodeCount())   // INVALID_NODE is larger than any index
    {
        int boxesLeft = 500;
        markSubtree(scene, state.selected, viewProjection, IM_COL32(255, 200, 60, 255), IM_COL32(255, 200, 60, 130), boxesLeft);

        // The node's own axes, X red, Y green, Z blue: it turns about the point where they meet. w grows with the distance
        // from the camera, so they keep their size on the screen.
        const glm::mat4& world  = scene.GetNode(state.selected).world;
        const glm::vec3  origin = glm::vec3(world[3]);
        const float      length = 0.1f * (viewProjection * glm::vec4(origin, 1.0f)).w;
        const ImU32      colors[3] = { IM_COL32(240, 80, 80, 255), IM_COL32(90, 220, 90, 255), IM_COL32(90, 150, 255, 255) };
        for (int axis = 0; axis < 3; ++axis)
        {
            const glm::vec3 direction(world[axis]);
            if (direction == glm::vec3(0.0f)) { continue; }   // scaled to nothing
            drawWorldLine(viewProjection, origin, origin + glm::normalize(direction) * length, colors[axis]);
        }
    }
    if (state.hovered < scene.NodeCount() && state.hovered != state.selected)
    {
        int boxesLeft = 500;
        markSubtree(scene, state.hovered, viewProjection, IM_COL32(255, 255, 255, 170), IM_COL32(255, 255, 255, 90), boxesLeft);
    }
}
```

`SceneEditorState` gets a member after `selected`:

```cpp
    NodeIndex hovered  = INVALID_NODE;   // the row under the mouse
```

In `drawNodeRow`, after `TreeNodeEx`:

```cpp
    if (ImGui::IsItemHovered()) { state.hovered = index; }
```

In `drawSceneHierarchy`, above `ImGui::Begin`, because most of the time there is none:

```cpp
    state.hovered = INVALID_NODE;
```

For the transfer: nearly a hundred thousand. This solution stops after 500 boxes, so
that a frame stays short. In the forest those are only the four rows of trees at the
back, as if nothing else hung there. One box round all of them would say more, and
section 13 makes such a box.

</details>

### Checkpoint 11: which one is it?

Build and run. On a scaled display, maximize the window first.

- Go down the tree with the mouse, without a click, and watch the picture. Open
  **Boxes**. Where is Box 3?
- Pick **Sun**, and see what hangs on it. Then untick Visible on **Planet**. Its own
  outline stays. Pick Sun again.
- Pick **PlanetOrbit**, with the planet visible. What do you see there, and what does it do?
- Pick a box in front, and then one at the back. Compare their green axes.
- Pick **Ground**, take the fly controller, click once into the picture, go down close
  to the ground, and turn round slowly.

<details>
<summary>Check your answers</summary>

- Box 3 stands in front, on the right. It is turned by 45°, and its outline with it.
- With the planet hidden, only the sun has an outline: the moon hangs below the planet,
  so it is not drawn either.
- PlanetOrbit has no mesh, so there is no bright outline, only the weak ones of the
  planet and the moon. Its axes stand in the middle of the sun, and turn. That is the
  empty node of section 1, seen for the first time.
- The green axes are about equally long on the screen. An axis that points towards you
  or away from you looks shorter.
- The ground's outline stays on the ground's edges whichever way you look. If a line
  jumps across the picture, it is not cut.

</details>

---

## 12. The node you click on

Now the other way round. You point at a pixel and mean an object. But a pixel is not a
point of the world. Behind it lies a whole line.

**Work it out.** Everything that a camera can show at one pixel lies on one line, from
the near plane to the far one. What are its two ends in clip coordinates, if the mouse
is at x and y, from −1 to 1? Which matrix takes them back into the world, and what is
left to do after it?

<details>
<summary>Check your answer</summary>

(x, y, 0, 1) and (x, y, 1, 1). The inverse of the view-projection matrix takes them
back. And there is a divide by w at the end of this way, too: the matrix gives the point
multiplied by some factor, and w is that factor.

</details>

<a id="ch12-pick"></a>

### Attempt CH12-pick: the first thing on a line

`Scene` gets a question that knows nothing of mice and pixels. In `Scene.h`, after
`IsInSubtree`:

```cpp
    // Where the last update put things.
    NodeIndex   FirstHit(glm::vec3 from, glm::vec3 to) const;       // whose mesh a straight line meets first, or INVALID_NODE
```

- It asks every triangle of every visible mesh, and keeps the answer that comes first on
  the way.
- A line meets a triangle where it goes through the triangle's plane, if that place lies
  inside all three edges. A single-sided triangle counts only from the front: from
  behind it is not drawn.
- The triangles are in their mesh's space, and the line is in the world. Which of the
  two do you move?

Then write `pickInPicture` in `ScenePanels.cpp`. The demo calls it right before
`drawSelection`:

```cpp
void pickInPicture(const Scene& scene, SceneEditorState& state, const glm::mat4& viewProjection);         // a click picks
```

- A click picks what it falls on, and a click on the background picks nothing. What
  counts is what the button was *pressed* on. When it is let go, the moon has moved on.
  `io.MousePos` says where the mouse is, in pixels.
  `ImGui::IsMouseClicked(ImGuiMouseButton_Left)` is true in the frame of the press, and
  `ImGui::IsMouseReleased(ImGuiMouseButton_Left)` in the one in which the button is let
  go.
- A drag still only turns the camera, even if it ends where it began.
  `ImGui::IsMouseDragging(ImGuiMouseButton_Left)` becomes true when the mouse is a few
  pixels from where it was pressed, and stays true while the button is down.
- A press on a panel is the panel's, and one that closes an open list is the list's. In
  the frame of the press, `io.WantCaptureMouse` knows about both (Chapter 7, section 4).

Build and run when you have this much. A click picks already, though the row may be out
of sight. Then look after the panel, and the keys:

- The row of the picked node comes into view. The rows of its parents open, and the tree
  scrolls. `ImGui::SetNextItemOpen(true)` opens the row that you draw next, and
  `ImGui::SetScrollHereY()` scrolls to the one that you have just drawn.
- Its fields come into view, too. In a low window the tree and the fields may both be
  out of sight. Where there is no room for both, the row comes first.
- A row that was dropped somewhere is picked, and comes into view in its new place. That
  may be in a closed list.
- So far a click into the picture gave the keys back to the fly controller (Chapter 7,
  section 4). Now that click picks something. So let a press of the right button do it,
  too. Flying needs that button anyway, and `ImGui::SetWindowFocus(nullptr)` takes the
  keys from the panels. While it is down the mouse is hidden, so a click picks nothing
  then.

**Acceptance:** Checkpoint 12.

**Transfer:** Every triangle is asked, at every press. What would you ask first, to get
past most of a million triangles?

<details>
<summary>Hint 1: inside three edges</summary>

Go round the triangle, from corner to corner. Take the cross product of an edge with the
way from the edge's start to your point. It shows to the front if the point is on the
inner side of that edge. So does the triangle's normal, and the dot product compares the
two.

</details>

<details>
<summary>Hint 2: two points instead of a thousand</summary>

Take the two ends of the line into the mesh's space, by the inverse of the node's world
matrix. A matrix keeps the parts of a way: what is halfway in the world is halfway
there, however the node is stretched. So the parts that you find for different nodes can
be compared. Lengths could not: each mesh has its own.

</details>

<details>
<summary>Hint 3: three things for the state to remember</summary>

From the press to the release: what the button was pressed on. That can be a node, or
nothing at all, so a `std::optional<NodeIndex>` fits. Forget it as soon as the button is
up, for whatever reason: a window that loses the focus gets no release.

From the click to the next frames: that something should come into view, because the
tree is drawn before the click. Which rows have to open? Those that the picked node is
below: `IsInSubtree`. And one frame is not enough. ImGui does not draw a box that is out
of sight, and a box whose content has grown gets its new size a frame later. So count a
few frames down.

From the row to the fields below it: where the row is. The window scrolls down until the
last field is in view, but not so far that the row leaves it. And if the row is out of
sight, the window first goes back to where the tree begins. `ImGui::IsItemVisible()`,
`GetItemRectMin()` and `GetItemRectMax()` tell you about the item that you have just
drawn. `GetClipRectMin()` and `GetClipRectMax()` of `ImGui::GetWindowDrawList()` say
where the visible part of the window begins and ends, and `ImGui::SetScrollY` scrolls
it.

</details>

<details>
<summary>Worked solution: <code>FirstHit</code> and <code>pickInPicture</code></summary>

At file scope in `Scene.cpp`, above the namespace block:

```cpp
// File scope, above the namespace block. Where a line meets a triangle, as a part of the way from `from` to `to`: between
// 0 and 1, or MISSED. A single-sided triangle is met only from the front: from behind it is not drawn.
static constexpr float MISSED = 2.0f;

static float meetTriangle(glm::vec3 from, glm::vec3 to, glm::vec3 a, glm::vec3 b, glm::vec3 c, bool doubleSided)
{
    // How far the two ends are from the triangle's plane, in some unit: positive in front of it, negative behind.
    const glm::vec3 normal = glm::cross(b - a, c - a);
    const float     start  = glm::dot(normal, from - a);
    const float     end    = glm::dot(normal, to - a);
    const bool      enters = start > 0.0f && end <= 0.0f;
    const bool      leaves = start < 0.0f && end >= 0.0f;
    if (!enters && !(leaves && doubleSided)) { return MISSED; }

    // On the way the distance changes evenly, so this is where it is 0. Inside the triangle if it is on the inner
    // side of all three edges.
    const float     part = start / (start - end);
    const glm::vec3 p    = from + part * (to - from);
    const bool      inside = glm::dot(glm::cross(b - a, p - a), normal) >= 0.0f
                          && glm::dot(glm::cross(c - b, p - b), normal) >= 0.0f
                          && glm::dot(glm::cross(a - c, p - c), normal) >= 0.0f;
    return inside ? part : MISSED;
}
```

And in the namespace:

```cpp
NodeIndex Scene::FirstHit(glm::vec3 from, glm::vec3 to) const
{
    NodeIndex              hit   = INVALID_NODE;
    float                  first = MISSED;
    std::vector<NodeIndex> toVisit{ ROOT_NODE };
    while (!toVisit.empty())
    {
        const NodeIndex index = toVisit.back();
        const Node&     node  = m_nodes[index];
        toVisit.pop_back();
        if (!node.visible) { continue; }

        if (node.mesh != NO_COMPONENT)
        {
            // Two points move into the mesh's space, instead of all its vertices into the world. A part of the way is
            // the same part in every space, so the nodes' answers can be compared.
            const MeshData& mesh      = m_meshes[node.mesh].data;
            const glm::mat4 toMesh    = glm::inverse(node.world);
            const glm::vec3 localFrom = glm::vec3(toMesh * glm::vec4(from, 1.0f));
            const glm::vec3 localTo   = glm::vec3(toMesh * glm::vec4(to, 1.0f));
            for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3)
            {
                const float part = meetTriangle(localFrom, localTo, mesh.vertices[mesh.indices[i]].position,
                                                mesh.vertices[mesh.indices[i + 1]].position,
                                                mesh.vertices[mesh.indices[i + 2]].position, mesh.doubleSided);
                if (part < first) { first = part; hit = index; }
            }
        }
        toVisit.insert(toVisit.end(), node.children.begin(), node.children.end());
    }
    return hit;
}
```

`SceneEditorState` gets three members after `hovered`, and `ScenePanels.h` includes
`<optional>`:

```cpp
    std::optional<NodeIndex> pressed;    // what the button was pressed on in the picture, until it is let go
    int       reveal   = 0;              // picked in the picture: for so many frames its row and its fields are brought into view
    float     keep     = 0.0f;           // what must stay in view meanwhile: the tree's upper edge, or the picked row
```

In `drawNodeRow`, around `TreeNodeEx`:

```cpp
    const bool picked = index == state.selected;
    if (state.reveal > 0 && !picked && scene.IsInSubtree(state.selected, index)) { ImGui::SetNextItemOpen(true); }
    const bool open = ImGui::TreeNodeEx("node", flags, "%s%s%s", node.name.c_str(), tag,
                                        node.visible ? "" : "  (hidden)");
    if (state.reveal > 0 && picked)
    {
        ImGui::SetScrollHereY();
        if (ImGui::IsItemVisible()) { state.keep = ImGui::GetItemRectMin().y; }
    }
```

In `drawSceneHierarchy`, above `SetNextWindowSizeConstraints`:

```cpp
        state.keep = ImGui::GetCursorScreenPos().y;
```

And there, at the end of the `if` that calls `Reparent`:

```cpp
            // The new place may be in a closed list: pick the row, and bring it into view there.
            if (state.transformError.empty()) { state.selected = reparent[0]; state.reveal = 5; }
```

In the inspector, after the scale:

```cpp
            // Picked in the picture: these fields come into view, too, but the window does not scroll so far that the picked
            // row leaves it. If the tree is out of sight above, `room` is negative, and the window goes back to it.
            if (state.reveal > 0)
            {
                --state.reveal;
                const ImDrawList* view    = ImGui::GetWindowDrawList();
                const float       missing = std::max(ImGui::GetItemRectMax().y - view->GetClipRectMax().y, 0.0f);
                const float       room    = state.keep - view->GetClipRectMin().y;
                ImGui::SetScrollY(ImGui::GetScrollY() + std::min(missing, room));
            }
```

In `ScenePanels.cpp`, in the namespace:

```cpp
void pickInPicture(const Scene& scene, SceneEditorState& state, const glm::mat4& viewProjection)
{
    // What counts is what the button was pressed on: until it is let go, that may have moved on. A press on a panel, or one
    // that closes an open list, is ImGui's. And while the right button is down, the fly controller has the mouse.
    const ImGuiIO& io = ImGui::GetIO();
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !io.WantCaptureMouse && !ImGui::IsMouseDown(ImGuiMouseButton_Right))
    {
        // From the near plane to the far one, through the mouse: the way to the screen, backwards.
        const glm::mat4 toWorld = glm::inverse(viewProjection);
        const float     x       = io.MousePos.x / io.DisplaySize.x * 2.0f - 1.0f;
        const float     y       = io.MousePos.y / io.DisplaySize.y * 2.0f - 1.0f;
        const glm::vec4 from    = toWorld * glm::vec4(x, y, 0.0f, 1.0f);
        const glm::vec4 to      = toWorld * glm::vec4(x, y, 1.0f, 1.0f);
        state.pressed = scene.FirstHit(glm::vec3(from) / from.w, glm::vec3(to) / to.w);
    }

    // Let go in the same place, it was a click. A drag turns the camera, and picks nothing, even if it ends where it began.
    if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) { state.pressed.reset(); }
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && state.pressed)
    {
        state.selected = *state.pressed;
        state.reveal   = state.selected != INVALID_NODE ? 5 : 0;   // ImGui needs a few frames to open, grow and scroll
    }
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) { state.pressed.reset(); }   // a window that loses the focus gets no release

    // The right button turns the fly controller, which needs the keys, too. They may still be a panel's, and to take them
    // back with a left click would pick something.
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) && !io.WantCaptureMouse) { ImGui::SetWindowFocus(nullptr); }
}
```

And in the first branch of `drawNodeInspector`, the sentence can say more now:

```cpp
            ImGui::TextWrapped("Click a row, or an object in the picture.");
```

And the last step of the demo's `Update`:

```cpp
    // 5. The picked node, marked over the picture; a click in the picture picks another.
    scene::pickInPicture(m_scene, m_editor, viewProjection);
    scene::drawSelection(m_scene, m_editor, viewProjection);
```

For the transfer: the mesh's box. A line that misses the box misses every triangle in
it. Along each axis the line enters the space between two sides of the box after one
part of the way, and leaves it after another: section 11's formula, twice. It goes
through the box if it has entered all three spaces before it leaves one of them. In
`Scene.cpp`, at file scope:

```cpp
// File scope. Does a line pass through a box? One that misses it misses every triangle in it. Along each axis: on which part
// of the way the line enters the space between the box's two sides, and on which it leaves it.
static bool meetsBox(glm::vec3 from, glm::vec3 to, const pf::scene::Aabb& box)
{
    const glm::vec3 atMin = (box.min - from) / (to - from);
    const glm::vec3 atMax = (box.max - from) / (to - from);
    const glm::vec3 enter = glm::min(atMin, atMax);
    const glm::vec3 leave = glm::max(atMin, atMax);
    return !(std::max({ enter.x, enter.y, enter.z, 0.0f }) > std::min({ leave.x, leave.y, leave.z, 1.0f }));
}
```

In `FirstHit` the loop over the triangles then goes into an
`if (meetsBox(localFrom, localTo, m_meshes[node.mesh].bounds))`. From Chapter 14 on it
is worth having. Without it every press in a large file holds up a Debug build for a
moment, even one that only begins a turn. And a mesh of a million triangles is cut into
boxes inside boxes: Chapter 33 has such a tree built for its rays.

</details>

### Checkpoint 12: click on it

Build and run.

- Click on a box at the back of the ring. Its row is in view, and its fields stand below
  the tree.
- Scroll up in the tree, and close **Boxes** by its arrow. Drag the Scene window's lower
  edge up until it is half as high and the scale is out of sight. Now click on another
  box. Its row is there, and below it as many fields as there is room for.
- Click on the planet while it goes round, and then on the moon. Keep the mouse still
  while the button is down: a hand that goes along is a drag.
- Drag across the picture, and back to where you pressed. The camera turns, and the pick
  stays.
- Open the list Present mode in the Frame panel, and click on a box beside it. The list
  closes, and the pick stays.
- Click on the dark background. The outline is gone.
- Pick **Boxes** in the tree, untick Visible, and click where a box was. You get the
  ground. Tick it again.
- Type 0.5 into all three of Sun's scales, and click on it. You get the sun, not the ground.
- Click on the ground. Then choose Fly, press the right button in the picture once, and
  fly below the ground. The pick has stayed. Look up, and click on the ground from
  there.
- Type −1 into Ground's Scale X. Only its red axis turns over. Can you still pick the
  ground from above?
- Close **Boxes** by its arrow, and drag the row of **Moon** onto it. The list opens,
  and there it is.

<details>
<summary>Check your answers</summary>

If you get a box although Boxes is hidden, your search goes on below a hidden node.

If the small sun gives you the ground behind it, you compare lengths, and each mesh
measures them in its own space.

From below the click goes through the ground: it is single-sided, so from there it is
neither drawn nor picked.

And yes, you can still pick the mirrored ground from above. A mirror turns the winding
round in the *world* (section 9), but in the mesh's own space, where `FirstHit` asks,
the front is still the front. If yours fails here, it asks in the world.

</details>

---

## 13. Going there

You have picked a box at the far side, and now you want to look at it. Editors have a
key for that, and in many of them it is **F**.

**Work it out.** A ball of radius r should just fit into the picture. The camera's
angle, from bottom to top, is `angle`. How far from the ball's centre does the camera
have to be? Draw it from the side, with the line of sight that just touches the ball.

<details>
<summary>Check your answer</summary>

`r / sin(angle / 2)`. The line of sight touches the ball at a right angle to the radius
there. So the radius, that line and the way to the centre make a triangle with a right
angle, and the way to the centre is its longest side: that is the sine.

![A camera framing a sphere of radius r: the view's edge touches the sphere at a right angle to the radius, so the camera, the sphere's centre and the touching point make a right triangle. sin theta = r / d, so at theta = 30 degrees, half of a 60 degree view, d = 2r.](images/framing-a-bounding-sphere.svg)

In the drawing θ is half of `angle`. The tangent, which comes to mind first, puts the
camera too near: by 13 percent at 60°. The ball then sticks out above and below.

</details>

<a id="ch12-look-at"></a>

### Attempt CH12-look-at: bring the camera to the picked node

- `Scene` gets the box round a node's mesh and every visible one below it. Without any
  mesh there it stays empty, with its `min` above its `max`:

```cpp
    Aabb        WorldBounds(NodeIndex node) const;                  // around its mesh and every visible one below it; empty without any
```

- `OrbitController` learns to look at a ball. The camera turns to it from where it
  stands, and then goes along that line, nearer or farther. If you saw all of it from
  there, you still see it from nearer, because nothing stood on that line. From then on
  the orbit turns round the ball's centre:

```cpp
    // Chapter 12: turn round a ball from now on. The camera turns to it from where it stands, and then comes so near, or goes
    // back so far, that the ball fills the picture that `lens` makes in a window `aspect` times as wide as it is high.
    void LookAt(glm::vec3 centre, float radius, const Camera& lens, float aspect, Transform& camera);
```

- In a window that is higher than wide, the ball has to fit from side to side.
- Nothing nearer than the lens's near plane is drawn, and nothing beyond its far one. So
  from a tiny ball the camera stays farther away than the sine says, and to a huge one
  it goes nearer. The wheel's limits, 0.5 m and 200 m, give way to both, but the upper
  one must end before the far plane, too.
- `ScenePanels` puts box and orbit together: the ball goes through the corners of the
  box. If the camera stands in the box or straight above it, as it does when you have
  looked at Box 5 and then pick Root, it keeps its heading, and looks down by at least 20°.
  Otherwise it would go back along a level line, and see the ground from its edge, or from
  below. The demo calls this function in `Update`'s first step, right after the
  controllers, with the pose that they work on:

```cpp
bool lookAtSelection(const Scene& scene, SceneEditorState& state, OrbitController& orbit, Transform& camera);   // true if the camera moved
```

- Three things ask for it. The key F: `ImGui::IsKeyPressed(ImGuiKey_F, false)` is true
  once for each press, and `io.WantTextInput` is true while somebody types into a field.
  A button in the inspector, "Look at it (F)". And a double click on the row:
  `ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)`.
- A node with nothing to see, such as PlanetCamera, gets a small box round its origin.
  The active camera cannot look at itself, nor at anything that hangs on it.

**Acceptance:** Checkpoint 13.

**Transfer:** The camera knows nothing of walls. When it goes back, or when you saw only
an edge of the thing before, it may end up behind one. Which of your functions finds that
out, and what should the camera do then?

<details>
<summary>Hint 1: a box that grows by boxes</summary>

`computeBounds` starts with an empty box, and lets it grow by one vertex after the
other. Do the same with boxes. Each comes into the world by `transformBounds`.

</details>

<details>
<summary>Hint 2: the turn, and the smaller angle</summary>

Chapter 10's `yawPitchOf` reads yaw and pitch from the direction in which a rotation
looks. This time you have the direction, and `rotationFromYawPitch` makes the rotation.
Keep the pitch within `MAX_PITCH`, as a drag does.

Chapter 10, section 2: the picture is `aspect` times as wide as it is high. That holds
for the tangents of the half angles, not for the angles.

</details>

<details>
<summary>Hint 3: a wish that waits</summary>

The key is there when the camera moves. The button and the row are drawn later in the
frame, so the state has to remember their wish until the next one. Take it back as soon
as it is heard, whether it can be granted or not.

</details>

<details>
<summary>Worked solution: <code>LookAt</code>, and who calls it</summary>

In `Scene.cpp`:

```cpp
Aabb Scene::WorldBounds(NodeIndex index) const
{
    Aabb                   all;
    std::vector<NodeIndex> toVisit{ index };
    while (!toVisit.empty())
    {
        const Node& node = GetNode(toVisit.back());
        toVisit.pop_back();
        if (node.mesh != NO_COMPONENT)
        {
            const Aabb box = transformBounds(m_meshes[node.mesh].bounds, node.world);
            all.min = glm::min(all.min, box.min);
            all.max = glm::max(all.max, box.max);
        }
        for (const NodeIndex child : node.children)
        {
            if (m_nodes[child].visible) { toVisit.push_back(child); }
        }
    }
    return all;
}
```

`OrbitController.h` includes `PillowFort/Scene/Camera.h`, and in `OrbitController.cpp`:

```cpp
void OrbitController::LookAt(glm::vec3 centre, float radius, const Camera& lens, float aspect, Transform& camera)
{
    // The turn: Chapter 10's yaw and pitch, of a direction this time. What is wholly in sight from here is in sight from nearer, too.
    const glm::vec3 way    = centre - camera.translation;
    const float     ground = glm::length(glm::vec2(way.x, way.z));   // how much of the way goes sideways
    YawPitch        to     = yawPitchOf(camera.rotation);
    if (ground > 0.0f)          { to.yaw = std::atan2(-way.x, -way.z); }   // straight up or down, the heading stays
    if (way != glm::vec3(0.0f)) { to.pitch = std::clamp(std::atan2(way.y, ground), -MAX_PITCH, MAX_PITCH); }
    camera.rotation = rotationFromYawPitch(to);

    // The ball has to fit into the smaller of the lens's two angles, and behind its near plane. Beyond the far plane nothing
    // is drawn, so from something very large the camera goes only so far away that its middle is still in the picture.
    const float half = std::atan(std::tan(0.5f * lens.verticalFov) * std::min(1.0f, aspect));

    target             = centre;
    distance           = std::min(std::max(radius / std::sin(half), radius + lens.nearPlane), 0.6f * lens.farPlane);
    camera.translation = target - camera.Forward() * distance;

    // The wheel's limits are for things of a few metres. They give way to something smaller or larger, but the camera never
    // goes so far that the thing's middle lies beyond the far plane.
    minDistance = std::min(minDistance, 0.5f * distance);
    maxDistance = std::min(std::max({ maxDistance, 200.0f, 1.5f * distance }), 0.9f * lens.farPlane);
}
```

`SceneEditorState` gets its last member, after `keep`:

```cpp
    bool      lookAt   = false;          // the camera should go to the picked node
```

In `drawNodeRow`, the click on a row:

```cpp
    if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
    {
        state.selected = index;
        state.lookAt   = ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
    }
```

In the inspector, after the checkbox Visible:

```cpp
            ImGui::SameLine();
            if (ImGui::Button("Look at it (F)")) { state.lookAt = true; }
```

`ScenePanels.h` includes `PillowFort/Scene/OrbitController.h`. In `ScenePanels.cpp`:

```cpp
bool lookAtSelection(const Scene& scene, SceneEditorState& state, OrbitController& orbit, Transform& camera)
{
    // Asked for by the button, by a double click on a row, or by the key F, but not by an f in a name.
    const bool asked = state.lookAt || (ImGui::IsKeyPressed(ImGuiKey_F, false) && !ImGui::GetIO().WantTextInput);
    state.lookAt = false;
    if (!asked || state.selected >= scene.NodeCount() || scene.IsInSubtree(state.selected, scene.ActiveCamera())) { return false; }

    // The box round everything that hangs there, or a small one round a node with nothing to see.
    Aabb       box   = scene.WorldBounds(state.selected);
    const bool empty = box.min.x > box.max.x;
    if (empty)
    {
        const glm::vec3 origin(scene.GetNode(state.selected).world[3]);
        box = { origin - 0.3f, origin + 0.3f };
    }
    const glm::vec3 centre  = 0.5f * (box.min + box.max);
    const glm::vec3 size    = box.max - box.min;
    const ImVec2    display = ImGui::GetIO().DisplaySize;
    const Camera&   lens    = scene.GetCamera(scene.GetNode(scene.ActiveCamera()).camera);

    // In the box or above it, the way to its middle may be level, or lead up from near the ground, and the camera would go back
    // along the ground, or below it. So there it keeps its heading, and looks down at least 20 degrees.
    const glm::vec3 at = camera.translation;
    if (at.y >= box.min.y && at.x >= box.min.x && at.x <= box.max.x && at.z >= box.min.z && at.z <= box.max.z)
    {
        YawPitch look      = yawPitchOf(camera.rotation);
        look.pitch         = std::min(look.pitch, glm::radians(-20.0f));
        camera.rotation    = rotationFromYawPitch(look);
        camera.translation = centre;   // from the middle LookAt turns nothing
    }
    orbit.LookAt(centre, 0.5f * glm::length(size), lens, display.x / display.y, camera);
    return true;
}
```

In the demo's `Update`, the first step ends like this now:

```cpp
    scene::Transform pose  = m_scene.WorldTransform(cameraNode);
    bool             moved = m_controls.Update(input.deltaSeconds, pose);
    moved |= scene::lookAtSelection(m_scene, m_editor, m_controls.orbit, pose);
    if (moved)
    {
        m_editor.transformError = m_scene.SetWorldTransform(cameraNode, pose) ? ""
            : "Camera move rejected: its parent makes the local pose unrepresentable as TRS.";
    }
```

For the transfer: `FirstHit` finds it out, with a line from the camera to the middle of
the box. The line starts at the near plane: what is nearer is not drawn, and hides
nothing. If the first thing on it is not the picked node, nor hangs on it, the middle is
hidden. But the middle alone says too little. The planet may just pass in front of the
middle of the ring of boxes, and you see the ring all the same. So ask for four more
places, halfway to four of the box's eight corners. No two of the four share an edge, so
they lie on all sides.

If all five are hidden, the camera comes nearer on the same line, 15 percent at a time,
until the middle is in sight. Smaller steps ask `FirstHit` more often, and larger ones can
jump over the place from which you would see it. The camera does not come into the box:
there you may stand inside the thing itself, and from inside its triangles are not drawn.
`nearest` is that limit: the way from the middle to the box's side, plus the near plane.
For a thin wall that you see straight on, that is hardly more than the near plane, so a
tenth of the whole distance is the least. And if something lies right on the middle, a rug
on a floor, the middle never comes in sight, and the camera stays where it is.

In `lookAtSelection`, above its last `return`:

```cpp
    // A wall may stand in between now. If the middle and four places round it are all hidden, the camera comes nearer until
    // the middle is in sight, but not into the box. If that never happens, it stays where it is.
    const glm::vec3 back    = -camera.Forward();
    const auto      inSight = [&](float distance, glm::vec3 place) {
        const glm::vec3 eye   = centre + back * distance;
        const NodeIndex first = scene.FirstHit(eye + glm::normalize(place - eye) * lens.nearPlane, place);
        return first == INVALID_NODE || scene.IsInSubtree(first, state.selected);
    };
    bool hidden = !empty && !inSight(orbit.distance, centre);
    for (const glm::vec3 corner : { glm::vec3(1, 1, 1), glm::vec3(1, -1, -1), glm::vec3(-1, 1, -1), glm::vec3(-1, -1, 1) })
    {
        hidden = hidden && !inSight(orbit.distance, centre + 0.25f * corner * size);
    }
    const glm::vec3 side     = 0.5f * size / glm::abs(back);   // how far the box's sides are from its middle, on this way
    const float     nearest  = std::max(std::min({ side.x, side.y, side.z }) + lens.nearPlane, 0.1f * orbit.distance);
    float           distance = orbit.distance;
    while (hidden && 0.85f * distance > nearest)
    {
        distance *= 0.85f;
        hidden    = !inSight(distance, centre);
    }
    if (!hidden)
    {
        orbit.distance     = distance;
        orbit.minDistance  = std::min(orbit.minDistance, 0.5f * distance);
        camera.translation = centre + back * distance;
    }
```

From Chapter 14 on it is worth having. In the hall that Chapter 60 brings, about a quarter of
all things would be out of sight after F without it, and with it none is.

</details>

### Checkpoint 13: there

Build and run.

- Click on **Box 5**, and press F. Which Distance does the Camera panel show? Work it
  out first: the box is 1 m wide.
- Drag across the picture. The camera turns round the box.
- Double-click on the row of **Box 1**, and then on the row of **Box 9**, on the other
  side of the ring. You came through the middle, so you look at the box from inside the
  ring. Behind it there is only the ground and the dark, and the Camera panel's Position
  is about −10.3, 0.5, 0.1. (At −13.7 the camera turned the wrong way round. Anywhere else
  it did not turn.) Then pick **Root**, and press F: there is everything again, from
  above. (If only an outline is left of the ground, the camera stands below it.)
- Pick **Sun**, and press F. Its planet and its moon are in the picture, too. Hide
  **Planet**, pick Sun again, and press F: 5.20 m. Show Planet again.
- Pick **Boxes**, and press the button Look at it. The whole ring is in the picture.
  Then pick **PlanetCamera**, and press F. You are right beside it, not far out in the
  dark.
- Double-click on the row of **Moon**. The moon goes on, and the camera stays behind. How
  could it go along? There is a way without a line of code. (Take it back before the next
  step.)
- Pick Box 5 again, make the window narrower than it is high, and press F. What happens
  to the distance?
- Make the window wide again. Type 0.02 into all three of Box 5's scales, press Enter,
  and then F. Then pick **Ground**, type 100 into its Scale X and Z, press Enter, and
  then F. Both times you still see what you picked, and if you drag a little, the
  distance stays. How far away is the camera, and why?
- Pick **MainCamera**, and press F. Nothing moves.
- Pick **Sun**, and type a name with an f in it. The camera stays where it is.
- Only with the transfer: start the program again, and untick Visible on **Planet**. Make
  a wall out of **Box 4**: type 1.5 and 3.5 into the X and Z of its Translation, and 0.1,
  12 and 12 into its Scale, with Enter after each number. Then pick Sun in the tree, and
  press F. You see the sun, and not the wall, from 3.75 m away: two steps of 15 percent.
  (With other steps it is another distance below 4.3 m. Without the transfer it is 5.20 m,
  and you see the wall.)

<details>
<summary>Check your answers</summary>

1.73 m. The ball goes through the corners of the box, so its radius is √3 / 2, or 0.87
m, and the sine of 30° is one half. The tangent would give 1.50 m, and cut off a corner.
In a narrow window the distance grows, until the box fits from side to side.

To go along with the moon, drag the row of **MainCamera** onto **Moon**. That is what the
tree is for. Meanwhile the moon has moved on, so double-click on its row once more: now it
stays in the middle. Drag **MainCamera** back onto **Root** before you go on.

The box of 2 cm would fill the picture from 3.5 cm away. But the near plane is 10 cm in
front of the camera, and the box has to lie behind it: 12 cm. The ground of 4 km would
fit from 5.7 km away, far beyond the far plane at 500 m. So you look at its middle, from
300 m. (This solution stops at 0.6 of the way to the far plane. Another distance well
before it does, too.)

</details>

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| A line jumps across the picture when you turn round near the picked node | It is not cut at the near plane, or after the divide instead of before it (section 11) |
| The outline of a turned box is too large, and does not turn with it | Its corners are those of `transformBounds` instead of the mesh's own, moved by the node (section 11) |
| The outline lags one frame behind a moving object | `drawSelection` runs before `UpdateWorldTransforms` (section 11) |
| A click picks something behind the object | The answers of different meshes are lengths in their own spaces, not parts of the way (section 12) |
| A click on the moon picks the ground | The line is made when the button is let go, and the moon has moved on (section 12) |
| Every turn of the camera ends with another pick | A drag counts as a click: `IsMouseDragging` is not asked, or only when the button is let go, and then it is false again (section 12) |
| On a scaled display many clicks pick nothing, and the camera moves a little | A click may still slip only 6 pixels: `io.MouseDragThreshold` has to follow the UI scale (Chapter 7, section 5) |
| A click in a panel picks what is behind the panel, or the click that closes a list picks something | `io.WantCaptureMouse` is not asked in the frame of the press (section 12) |
| The panel always jumps back to the picked row, and you cannot scroll | What the state remembers for bringing it into view never runs out (section 12) |
| After a click in the picture the row or the fields come into view only at the second click | They are brought into view for one frame, and need a few (section 12) |
| W and S do nothing after you have picked a row | The panel has the keys: press the right button in the picture once (section 12) |
| After F a corner of Box 5 is cut off | The distance is made with the tangent (section 13) |
| After F on something small there is nothing to see | It lies nearer than the near plane (section 13) |
| After F something else fills the picture, and only the outline shows | It stands between the camera and the node. No mistake: drag, and you turn round the node. Section 13's transfer brings the camera past it |
| The camera jumps while you type a name | `io.WantTextInput` is not asked (section 13) |

---

## Exit check

- [ ] With nothing picked, and the mouse off the tree, there is no line in the picture.
- [ ] Look through PlanetCamera, untick Animate, and pick Planet and a box by clicking on them. The outlines fit from there, too.
- [ ] Turn until you see two or three boxes, freeze the frustum, and turn back. Pick a box in the tree that is not drawn. Its
      outline shows where it would be.
- [ ] Switching to the other demos and back twenty times keeps the pick, and brings no validation message.

Next: [13 — Adding a Library: TinyUSDZ](13-Adding-TinyUSDZ.md)
