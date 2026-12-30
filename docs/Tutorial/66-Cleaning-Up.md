# 66 — Cleaning Up

**Goal:** you press **The level again**, ten times, in the middle of a storm, with rocks in
the air. Each time the ring stands there as at the beginning, and you can show with numbers
that nothing has stayed behind. Chapter 63 asked who keeps the *name* of a thing that ends.
This one asks what ends together, in which order, and how you would notice that something
did not end.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| [1, end of section 1](#checkpoint-1-it-comes-down) | A last word for a script | What a script leaves behind when it goes |
| [2, section 2](#checkpoint-2-sixteen-red-boxes) | One line, for now | A new beginning that is not quite new |
| [3, end of section 3](#checkpoint-3-ten-times-in-a-storm) | One block of your code moves | Ten new beginnings |
| [4, end of section 4](#checkpoint-4-nothing-differs) | A count, one number at a time | What two levels have left behind, and two surprises |
| [5, end of section 5](#checkpoint-5-the-same-again) | Lua only, for now | One number, and one more save |
| [6, section 6](#checkpoint-6-all-of-it) | Six lines | The supplied test, for the last time |

**Form:** typed into your own program from its own text, as that program is at the end of
Chapter 65. The test that Chapter 64 has supplied has a stage for this chapter, stage 9.

**Read after:** [Chapter 65](65-Who-Owns-It-Who-Copies-It.md). Then go back to [15 — Materials and Textures](15-Materials-And-Textures.md).

**Vulkan idea:** a whole level ends, with all the meshes of its rocks, and nobody waits for
the graphics card. Chapter 63's queue is enough.

**ROADMAP:** step 21+ — scripting, its fourth lesson. A level that can begin again.

**Module:** `pf::scripting` (`ScriptHost`), and the demo, `pf::demos::scene_graph`.

**Prerequisites:**

- Chapter 65, whole. Its ring still climbs at **Begin again**: this page starts there.
- Chapter 64, on page 2: [the function itself](ScriptsOnManyNodes.md#the-function-itself) and its number (section 5), and [enough is
  enough](ScriptsOnManyNodes.md#ch64-ceiling) (section 6).
- Chapter 63: [the one place in a frame](63-Things-That-End.md#ch63-place) (section 2), handles ([section 4](63-Things-That-End.md#4-a-name-that-can-be-checked)), and [the
  queue](ThingsThatEndOnTheCard.md#a-queue) on its second page.
- [Chapter 14, section 10](14-Importing-USD-Scenes.md#10-switching-files-while-it-runs): a scene that is replaced as a whole.

## Where this page's code goes

| File | What happens there |
| --- | --- |
| `Scripting/ScriptHost.h`, `.cpp` | Section 1, a few lines in section 4, and section 6 |
| `Demos/SceneGraph/SceneGraphDemo.h`, `.cpp` | Sections 1 to 4 |
| `Assets/Scripts/` | `Hop.lua` in section 1. `Planet.lua` in section 5, for now |
| `Tests/TutorialHarness/ScriptTests.cpp` | Section 6: its stage |

No file is new. `Hop.lua` should say `height = 1.0` again, and `Planet.lua` should be the
one from Chapter 64.

---

## 1. A last word

Start, give the ring `Hop.lua`, and press **Begin again** five times. The ring climbs, as in
Chapter 65. Each time a `self` has gone, and its part is still in the world. Nobody else
knows how large that part is. So the script has to take it out before it goes. A file may
get a third function for that, `stop(self)`.

**Work it out:** C++ keeps a number for `start`. Search for `start` in `ScriptHost.h` and
`ScriptHost.cpp`, and follow that number from its birth to its end. `stop` needs the same in
every place. How many places take it, keep it, exchange it, or give it back?

<details>
<summary>Check your answer</summary>

Six. In `ScriptFile` and in `FileJob`, below `update`:

```cpp
    int                             stop   = NO_REFERENCE;   // Chapter 66: what a script does last. -1: it has none
```

```cpp
    int                stop   = LUA_NOREF;
```

In `runFile`, below the line that takes the number of `update`. There `start` and `update`
have left the stack already. So `stop` comes to lie directly above the file's names, and
`luaL_ref` takes it from there:

```cpp
    lua_getfield(L, 3, "stop");
    job.stop = luaL_ref(L, LUA_REGISTRYINDEX);
```

`Load` exchanges it, below the other two, and gives the old one back at its end. `LetGo`
gives it back, too:

```cpp
        std::swap(file.stop, job.stop);
```

```cpp
    luaL_unref(m_state, LUA_REGISTRYINDEX, job.stop);
```

```cpp
    luaL_unref(m_state, LUA_REGISTRYINDEX, std::exchange(file.stop, NO_REFERENCE));
```

If the last two are forgotten, all looks right. But the old function stays, and it holds the
old names of its file.

</details>

<a id="ch66-stop"></a>

### Attempt CH66-stop: who gives it back?

There are two moments when you let a script go, and the node stays: at **Begin again**, and
when you take the script away. The second does not exist yet. In `ScriptHost.h`, public, in
place of `BeginAgain`, and private, below `EndSelf`:

```cpp
    void BeginAgain(scene::Scene& scene);                       // every script stops, gets a new self, and start is called again
    void Detach(scene::Scene& scene, scene::NodeHandle node);   // the node's scripts stop and go, now
```

```cpp
    void Stop(scene::Scene& scene, Script& script);
```

Write the three functions. Write the one in Lua, too, but only on paper for now: Checkpoint
1 begins without it.

- `Stop` is for one script. It says its last word, if it has one, and then its `self` goes.
  Which scripts have nothing to say? What if there is an error in `stop`?
- `Detach` takes all scripts off one node. `BeginAgain` does what it did, but everybody
  stops first. Both work at once, and not in the next `Update`. Why do they get the scene?
- In `Hop.lua`, `stop(self)` puts the height back to what others have made of it.
- And decide for all four moments:

| Moment | Is `stop` called? | Why, or why not? |
| --- | --- | --- |
| **Begin again** | | |
| A script is taken away | | |
| The file is saved | | |
| The node has ended | | |

The panel is only ImGui, so copy it. In `DrawScripts`, in place of the line with "Begin
again", and at the end of the function. (Between the two lines with "Give it" goes an
`ImGui::SameLine();`, or the panel gets too long.)

```cpp
    if (ImGui::Button("Begin again")) { m_scripts.BeginAgain(m_scene); }
```

```cpp
    if (ImGui::Button("Take its scripts away"))   // the picked node's own, and, if it shows nothing itself, those directly below it
    {
        const scene::Node& picked = m_scene.GetNode(m_editor.selected);
        m_scripts.Detach(m_scene, m_scene.HandleOf(m_editor.selected));
        if (picked.mesh == scene::NO_COMPONENT)
        {
            for (const scene::NodeIndex child : picked.children) { m_scripts.Detach(m_scene, m_scene.HandleOf(child)); }
        }
    }
```

**Acceptance:** Checkpoint 1. And with **Animate** unticked, **Begin again** puts the whole
ring on the ground at once.

**Transfer:** three questions. Should `Perch.lua` have a `stop`, too? What would it have to
know? Then give Box 2 both scripts, first `Hop.lua` and then `Perch.lua`, as in Chapter 65.
**Predict** its height after you have taken both away. You try it at Checkpoint 1. And the
last one: a node may end only in `EndThings`. Why may a script end here, in the middle of
the panel?

<details>
<summary>Hint 1: what a call needs</summary>

`stop` calls `moveto`, and that asks for the scene. Look at the first and the last line of `Update`.

</details>

<details>
<summary>Hint 2: in which order</summary>

`stop` needs `self`. So first the call, and then `EndSelf`, however the call went.

</details>

<details>
<summary>Hint 3: a list that you walk through</summary>

Do not take anything off `m_scripts` while you walk through it. Stop them all, and after
that `std::erase_if`.

</details>

<details>
<summary>Worked solution: <code>Stop</code>, <code>Detach</code>, <code>BeginAgain</code>, and <code>stop</code></summary>

Below `EndSelf`, in place of the old `BeginAgain`:

```cpp
// Chapter 66: its last word. It takes its part back out of the world. Then its table goes, whatever stop has said.
void ScriptHost::Stop(scene::Scene& scene, Script& script)
{
    if (script.self == NO_REFERENCE) { return; }   // it has not begun: nothing to say, and nothing to give back
    const int stop = m_files[script.file].stop;
    if (stop != LUA_REFNIL)   // the file has one. It is loaded, or this script would have no self
    {
        sceneSlot(m_state) = &scene;
        const int status = CallWithSelf(script, stop, 0.0f);
        sceneSlot(m_state) = nullptr;
        if (status == LUA_ERRMEM) { LetGo(script.file); }   // as in Update: or the next one would find none, either
    }
    EndSelf(script);   // after LetGo it has none any more: then this does nothing
}
```

```cpp
void ScriptHost::Detach(scene::Scene& scene, scene::NodeHandle node)
{
    for (Script& script : m_scripts)
    {
        if (script.node == node) { Stop(scene, script); }
    }
    std::erase_if(m_scripts, [&](const Script& script) { return script.node == node; });
}
```

```cpp
void ScriptHost::BeginAgain(scene::Scene& scene)
{
    for (Script& script : m_scripts)
    {
        Stop(scene, script);
        script.error.clear();
    }
}
```

A script without a `self` has not begun, or has failed in `start`. It has nothing to give
back. (Or its file has run out of memory. Then its part is lost, and the box stays up:
`stop` could need memory, too.) An error in `stop` is a line in the console, and the script
goes all the same. But if `stop` itself uses up the memory, its file has to let go of all
that it keeps, as in `Update`. Otherwise the next script that asks for memory would find
none.

Before `Open` there is no Lua yet, and nobody has a `self`. So `Stop` returns in its first
line, and touches nothing. And the scene lies in its slot only while `stop` runs. The
comment above `sceneSlot` and the sentence in `sceneOf` name all three functions now:

```cpp
// Lua keeps room for one pointer of ours. The scene stands there only while start, update and stop are called.
```

```cpp
    if (sceneSlot(L) == nullptr) { luaL_error(L, "only start, update and stop may touch the scene"); }
```

At the end of `Hop.lua`:

```lua
function stop(self)
    local x, y, z = position(self.node)
    moveto(self.node, x, y - self.up, z)         -- our part out, and nothing in
end
```

| Moment | Is `stop` called? | Why |
| --- | --- | --- |
| **Begin again** | Yes | The new `self` knows nothing of the old part |
| Taken away | Yes | Nobody would ever take the part out |
| A save | No | `self` stays, and the new text goes on with it |
| The node has ended | No | There is nothing left to put right. `position(self.node)` would raise an error for every box that is hit |

The last row has a price. A script that has changed *another* node cannot put that right
when its own one ends. So keep to a rule: a script writes to its own node, or it asks for an
end.

**The transfer.** Perch has added nothing. It has set the height, and what was there before
is gone. `start` could keep the old place in `self`, and `stop` could put it back. That
would be a copy that nobody has to renew: it says what *was*. (The answer about Box 2 stands
at Checkpoint 1. Try it first.)

A script may end here because nobody walks through `m_scripts` at that moment, and nobody
has kept a number out of it. Of nodes many keep a number: Chapter 63's table was long.

</details>

### Checkpoint 1: it comes down

Build and start with the C++ alone, before `stop` is in `Hop.lua`.

- Give the ring `Hop.lua`. Pick Box 3, and press **Take its scripts away** while it is in
  the air. What does it do?
- Now write `stop`, and save. Do the same with Box 5. It has begun with the old text. Does
  it know its last word?
- Start again, give the ring `Hop.lua`, and press **Begin again** five times.
- Now the question from the Transfer. Pick Box 2, which has `Hop.lua`, and give it
  `Perch.lua`, too. Press **Take its scripts away**. How high does it end?

<details>
<summary>Check your answers</summary>

Box 3 hangs in the air. Box 5 comes down. Its `self` is old, but the functions belong to the
file, and that has new ones. After the third, the ring hops from the ground, as before.

Box 2 ends lower than Perch had put it, by up to a metre, and stays there. Hop's part is in
the height only as long as nobody else sets it. In every frame Perch has set it after Hop.
So `stop` takes a part out that is not in there any more, and nobody puts it right. Whoever
adds needs somebody who does not set. Give each script a node of its own, and it is right
again.

</details>

---

## 2. The level again

Rocks have made holes in the ring, and you want to begin again without closing the program.
A fresh `Scene`, and `BuildScene` once more: Chapter 14 replaces a scene in one line. In
`DrawPanel`, below "Storm", **for now**:

```cpp
        if (ImGui::Button("The level again")) { m_scene = scene::Scene{}; BuildScene(); }   // for now
```

### Checkpoint 2: sixteen red boxes

Build, and start. **Predict** first: what should you see after the button?

1. Give the ring `Hop.lua`. Throw two rocks at Box 3, and wait until both have hit. Press
   **The level again**. Watch the ring for a few seconds. Look at Box 3, and at its slider.
2. Throw one rock at Box 3.
3. Pick Box 5, which nobody has hit, and drag its slider to 1. Who follows, and who does not?
4. Pick **Box 13** in the tree. It is far away. Throw a rock at it, and press **The level
   again** while the rock is in the air.

<details>
<summary>What you see</summary>

1. Sixteen red boxes. But they hop, and nobody has told the new ones to. They sink into the
   ground, each to another depth. Box 3 is red, hops low, and its slider says 1.
2. The red Box 3 ends at one rock.
3. Box 5 hops lower at once. Its color does not follow.
4. The program ends. The console says `Assertion failed: node < m_nodes.size()`, with
   `Scene.cpp` and a line. That line is in `GetNode`.

This is the ring after step 1, with Box 3 picked:

![The ring of red boxes after the button, each sunk into the grey ground to another depth; of two of them only a flat piece looks out. Box 3 is picked, and its yellow outline reaches below the ground. The panel gives it 1 life, though it is red.](images/66-sunk-ring.png)

</details>

<a id="ch66-old-names"></a>

### Attempt CH66-old-names: is `Find` wrong?

This one is on paper. In Chapter 63 a name of an old thing found a new one, and generations
put an end to that. Here it happens again, although everybody uses handles.

- Box 3 has the handle `{ 11, 0 }`. What was it in the old scene, and what is it in the new
  one? Is `Find` wrong?
- Who still has names out of the old scene? Fill this in. There are at least six rows.

| Who | Which names | What you have seen of it |
| --- | --- | --- |
| | | |

- What could you do about it? Find two or three ways, and say of each what it costs.

**Acceptance:** each of the things that you have seen at Checkpoint 2 is explained by one of
your rows. And you have chosen a way, with a reason.

**Transfer:** Chapter 14's `SwitchToFile` replaces its scene in the same way, with
`m_scene = std::move(loaded);`, and there it is right. Why?

<details>
<summary>Hint 1: from where does a new scene count?</summary>

Which places does `BuildScene` fill, and in which order? Which generation has a place that
nobody has used yet?

</details>

<details>
<summary>Hint 2: search for two words</summary>

`NodeHandle` and `NodeIndex`, in the demo and in the host. And one kind of name lies where
no search in C++ finds it.

</details>

<details>
<summary>Hint 3: two entries for one box</summary>

`BuildScene` adds 16 entries to `m_lives`. How many are there now? Which of the two does
`FindLives` return for Box 3? And which one has the last word in `ShowLives`?

</details>

<details>
<summary>Worked solution: a name in one scene</summary>

`{ 11, 0 }` is Box 3 in both. The new scene counts from 0, and `BuildScene` puts everything
into the same places. `Find` does what it says. But a handle is a name **in one scene**, and
it does not say in which.

| Who | Which names | What you have seen |
| --- | --- | --- |
| The scripts in the host | Their node | The new ring hops |
| `self`, in Lua | The node, and `up` | Hop takes a part out that the new box never had. So it sinks |
| `m_lives` | 32 entries, two for each box | `FindLives` finds the old one, with 1. `ShowLives` lets the later one decide: red |
| `m_rocks` | Its node, its target, its mesh | The rock's node is not in the new scene, but its target is. So `FlyRocks` goes on, and asks for a node that is not there |
| `m_newBoxesNode`, `m_rocksNode` | Two nodes | Nothing. They fit by luck |
| The panel | The picked row | Box 3 is still picked, though it is another one |
| `m_controlledCamera` | The camera | Nothing. `BuildScene` sets it anew |

**Tell them all.** A function that empties every list. It works, until somebody adds a list
and forgets it there. No compiler says so.

**Make the name better.** Each scene gets a number, and each handle carries it. That is
right for an engine with several scenes at once.

**Do not replace the scene.** It stays, and only what belongs to the level ends in it, as a
rock does. For that everything is there already: whoever keeps a name of such a node asks,
or is told, in the frame in which the node ends. So you need no new list of those who must
be told.

**The transfer.** The viewer has no scripts, no rocks and no lives. Two members keep names,
`m_editor` and `m_controlledCamera`, and `SwitchToFile` resets both right below that line.

</details>

The next section takes the third way. The line for now goes out again.

---

## 3. What ends together

When a node ends, all that hangs on it ends, too. So let a level be **one node**, `m_level`.
When it has ended, the next one begins.

<a id="ch66-level"></a>

### Attempt CH66-level: what hangs on it?

- Go through `BuildScene`, and sort. What belongs to the level, and what to the program?
  Look at the ground, the sun with all below it, the ring, "New boxes", "Rocks", the main
  camera, the materials, and the meshes.
- What belongs to a level is made in `void OpenLevel()`. `BuildScene` calls it for the first
  one. Which meshes does it need, and who makes them? Think of `Setup`: when does a mesh get
  to the card?
- The button only asks for the end of `m_level`, as everybody does.
- Where does the next level begin? Find the line. Who must have let go of all old names before it?

**Acceptance:** Checkpoint 3.

**Transfer:** let the level end by itself when all boxes are gone. It is one line. Where
does it stand? And then you want to take Box 5 along into the next level. What do you do
with its row in the tree? What will `find("Box 5")` say then?

<details>
<summary>Hint 1: again, or still</summary>

What must be new in every level, and what could the next one use again? You would not want
to lose the place of your camera.

</details>

<details>
<summary>Hint 2: two groups at the root</summary>

`groupNode` hangs its nodes on the root. New boxes and their scripts would survive every
level. So it needs one parameter more.

</details>

<details>
<summary>Hint 3: below everybody who lets go</summary>

One function of the demo takes scripts, lives and rocks off their lists, and tells the
panels. The new level begins at its end.

</details>

<details>
<summary>Worked solution: <code>OpenLevel</code>, and its place</summary>

The ground, the main camera, the materials and the meshes stay with the program. A mesh that
a later `OpenLevel` made would never get to the card, because `Setup` has long been called.
And every level would leave its own ones behind.

In `SceneGraphDemo.h`: below `BuildScene`, below `m_newBoxesNode`, and below `m_boxMeshes`:

```cpp
    void             OpenLevel();   // Chapter 66: what ends with a level
```

```cpp
    scene::NodeHandle             m_level;                                    // Chapter 66: everything that ends with a level hangs on it
```

```cpp
    uint32_t                      m_sunMesh       = scene::NO_COMPONENT;      // Chapter 66: the program's, as m_boxMeshes are. Every level shows them
    uint32_t                      m_planetMesh    = scene::NO_COMPONENT;
    uint32_t                      m_moonMesh      = scene::NO_COMPONENT;
```

In `BuildScene` the three meshes go into their members:

```cpp
    m_sunMesh                 = m_scene.AddMesh("Sun",    withMaterial(scene::makeUvSphere(1.5f, 48, 24), sunColor));
    m_planetMesh              = m_scene.AddMesh("Planet", withMaterial(scene::makeUvSphere(0.6f, 32, 16), planetColor));
    m_moonMesh                = m_scene.AddMesh("Moon",   withMaterial(scene::makeUvSphere(0.25f, 24, 12), moonColor));
```

Now the block that moves. In `BuildScene`, cut everything from the comment that begins with
"The solar system" down to the line with `"Rocks"`. In its place stands one line. Take the
line with `up` out at the top, too: nobody needs it there any more.

```cpp
    OpenLevel();
```

Directly below `BuildScene` comes the new function. This is its beginning. Then follows the
block, and a closing brace:

```cpp
// Chapter 66: what ends with the level hangs on one node. It uses meshes and materials, and makes none.
void SceneGraphDemo::OpenLevel()
{
    using scene::Transform;
    const glm::vec3        up(0.0f, 1.0f, 0.0f);
    const scene::NodeIndex level = m_scene.AddNode("Level");
    m_level = m_scene.HandleOf(level);
```

Seven lines of the block change:

```cpp
    const scene::NodeIndex sun = m_scene.AddNode("Sun", level, { .translation = { 0.0f, 2.5f, 0.0f } });
    m_scene.SetMesh(sun, m_sunMesh);
    m_scene.SetMesh(planet, m_planetMesh);
    m_scene.SetMesh(moon, m_moonMesh);
    const scene::NodeIndex boxes = m_scene.AddNode("Boxes", level);
    groupNode(m_scene, m_newBoxesNode, "New boxes", m_level);
    groupNode(m_scene, m_rocksNode, "Rocks", m_level);
```

The comment above the two groups changes as well, and three lines come below it:

```cpp
    // Chapter 63: what comes later hangs on nodes of its own. More than eight children, and the level's row would close.
    // Always new ones: if somebody has hung an old one elsewhere, it stays there. But what comes now has to end with this level.
    m_newBoxesNode = {};
    m_rocksNode    = {};
```

Why are the two handles emptied first? Suppose that somebody has dragged the row "New boxes"
onto **Root**. Then this group survives the level, and `groupNode` would find it again. The
new boxes of all later levels would hang there, outside of every level.

`groupNode` gets one parameter more: the node on which its own node hangs. So its two other
calls, in `AddBox` and in `ThrowRock`, get `m_level` as their last argument, too. This takes
the place of the old `groupNode`:

```cpp
// File scope (Chapter 63). An empty node that others hang on. If somebody has removed it, a new one is made.
static pf::scene::NodeIndex groupNode(pf::scene::Scene& scene, pf::scene::NodeHandle& group, const char* name,
                                      pf::scene::NodeHandle parent)
{
    pf::scene::NodeIndex node = scene.Find(group);
    if (node == pf::scene::INVALID_NODE)
    {
        node  = scene.AddNode(name, scene.Find(parent));   // it has to be there. m_level always is: see the end of EndThings
        group = scene.HandleOf(node);
        scene.UpdateWorldTransforms();   // seenFrom may ask for its world matrix at once
    }
    return node;
}
```

At the end of `EndThings`:

```cpp
    // Chapter 66: the level has ended, and nobody keeps a name of it any more. Only now the next one begins.
    if (m_scene.Find(m_level) == scene::INVALID_NODE)
    {
        OpenLevel();
    }
```

And in `DrawPanel`, below "Storm":

```cpp
        ImGui::SameLine();
        if (ImGui::Button("The level again"))
        {
            m_notice.clear();
            m_scene.RemoveLater(m_level);   // only asked for, as every end is
        }
```

Above the last lines of `EndThings`, the scripts, the lives, the rocks and the panels have
all let go. If the button opened the next level itself, there would be two of them for the
rest of the frame. A script that asks for "Box 3" would hear that more than one node has
this name.

Say the ring has `Hop.lua`, and one rock is in the air. Then this happens after one press of
**The level again**. A number in the tree says who has a name of that node:

![The tree, and who has a name of something in it, in the order in which they find out that the level is gone. Level and all below it end together: 27 nodes. Then m_scripts asks, and lets 18 entries go. Their tables self in Lua go later, when the collector comes. m_lives asks, and lets 16 go. m_rocks asks, and lets Rock 1 go with its own mesh. The picked row keeps only an index, so EndThings tells it. The controlled camera is MainCamera, and stays. Then EndThings asks for m_level, finds nothing, and opens the next level. There groupNode asks for the two groups and makes new ones. Root, Ground, MainCamera, 7 meshes, 9 materials, the lenses and 3 files stay.](images/what-ends-with-the-level.svg)

**The transfer.** The line stands in `Update`, above `EndThings();`. To try it, pick
**Boxes** and press Del. Then take it out again:

```cpp
    if (m_lives.empty()) { m_scene.RemoveLater(m_level); }   // to try it
```

And Box 5? Close **Sun** in the tree, so that both rows are in sight, and drag the row of
Box 5 onto **Root**. It survives, with its script and its lives, because nobody else ends
it. The new level has a Box 5, too. So `find` says `more than one node is called 'Box 5'`. A
name in quotes is for people.

</details>

### Checkpoint 3: ten times, in a storm

Build, and start. The tree has a row **Level** now, and the panel says 29 nodes.

- Give the ring `Hop.lua`, and tick **Storm**. When many rocks are in the air, press **The
  level again**, ten times. Does the ring hop? Do planet and moon turn?
- Untick **Storm**, and press once more. How many nodes are there?
- Under "Look through" choose **PlanetCamera**, and press the button. Is that right? Then
  look through **MainCamera** again.

<details>
<summary>Check your answers</summary>

The ring stands still. Its scripts have ended with its boxes, and nobody has given them to
the new ones. Planet and moon turn, because `OpenLevel` gives them theirs. There are 29
nodes again.

With PlanetCamera the level stays, and Chapter 63's sentence says why: the camera that you
look through hangs on it. Something has to show the picture between two levels. A game would
change to another camera first, and then end the level.

</details>

Up to 64 rocks have ended in one frame, with all their buffers. The log is silent, and the
end has waited for nobody. The buffers lie in the queue until the last frame that reads them
is done.

---

## 4. How do you know?

It looks right. But in Chapter 63 it looked right, too, while a number climbed. So count.

**Work it out:** nodes, scripts and lives change all the time while you play. At which
moment could you compare two counts? What should they be then?

<details>
<summary>Check your answer</summary>

Between two levels: everybody has let go of the old one, and the new one is not there yet.
What you count there belongs to the program. So it has to be the same each time, unless you
have moved something out of the level, or removed something of the program's.

</details>

In `SceneGraphDemo.h`, with `<cstddef>`: above `BuildScene`, below `OpenLevel`, and below
`m_moonMesh`:

```cpp
    // Chapter 66: what is there when no level is. Always counted at that moment, so it has to be the same.
    struct Stock
    {
        std::size_t nodes    = 0;
        std::size_t meshes   = 0;
        std::size_t scripts  = 0;
        std::size_t lives    = 0;
    };
```

```cpp
    Stock            TakeStock();
```

```cpp
    int                           m_levelsEnded   = 0;
    Stock                         m_stockBefore;                              // when the level before the last one had ended
    Stock                         m_stockNow;                                 // when the last one had
```

In `SceneGraphDemo.cpp`: above `EndThings`, then in it, above `OpenLevel();`, and in
`DrawPanel` below the line that shows `m_notice` (the one with `TextWrapped`):

```cpp
SceneGraphDemo::Stock SceneGraphDemo::TakeStock()
{
    Stock stock;
    stock.nodes    = m_scene.LiveNodeCount();
    stock.meshes   = m_scene.LiveMeshCount();
    stock.scripts  = m_scripts.Scripts().size();
    stock.lives    = m_lives.size();
    return stock;
}
```

```cpp
        m_stockBefore = m_stockNow;
        m_stockNow    = TakeStock();   // between two levels: what is there now is the program's
        ++m_levelsEnded;
```

```cpp
        if (m_levelsEnded > 1)   // after the first one there is nothing to compare it with
        {
            ImGui::TextUnformatted("Left over: the time before, this time");
            const auto count = [](const char* what, std::size_t before, std::size_t now) {
                ImGui::Text("%s: %zu, %zu%s", what, before, now, before == now ? "" : "  differs");
            };
            count("nodes", m_stockBefore.nodes, m_stockNow.nodes);
            count("meshes", m_stockBefore.meshes, m_stockNow.meshes);
            count("scripts", m_stockBefore.scripts, m_stockNow.scripts);
            count("lives", m_stockBefore.lives, m_stockNow.lives);
        }
```

Build, start, and press **The level again** three times. (After the first press nothing
appears: there is no time before yet.) No line says "differs". **Is that a proof that
nothing has stayed behind?**

<details>
<summary>Check your answer</summary>

No. A count shows only what somebody has thought of counting. Two things have not been
counted yet. One is what the scripts keep in Lua. The other one is in the scene, and you
will find it.

</details>

### Two numbers more

First Lua's bytes. That is one line in each of three places: at the end of `Stock`, in
`TakeStock` above the `return`, and at the end of the list in the panel:

```cpp
        std::size_t luaBytes = 0;
```

```cpp
    stock.luaBytes = m_scripts.Bytes();
```

```cpp
            count("bytes in Lua", m_stockBefore.luaBytes, m_stockNow.luaBytes);
```

Build, start, and press it four times. The bytes differ, and there are more of them each
time. **Is that a leak?** Which end from Chapter 64 have you not waited for?

<details>
<summary>Check your answer</summary>

It need not be one. C++ has given the number of each `self` back. The tables still lie there
until the collector comes, and it comes only when Lua has asked for a good deal of new
memory. So this number is what somebody still keeps, and the garbage on top of it. You
cannot tell the two apart. In a storm the number also falls now and then, when the collector
has been there. In calm it climbs with each press, just as it would with a leak.

</details>

So the collector has to run before you count. Between two levels a short pause disturbs
nobody. In `ScriptHost.h` below `Detach`, in `ScriptHost.cpp` above `RemoveEnded`, and as
the first line of `TakeStock`:

```cpp
    void Collect();                                             // what nobody keeps goes now. After Open; only where a pause does no harm
```

```cpp
void ScriptHost::Collect()
{
    lua_gc(m_state, LUA_GCCOLLECT);   // marked "-" in the manual: it raises no error, so it needs no Call
    lua_gc(m_state, LUA_GCCOLLECT);   // once more: after a deep call Lua keeps room for the next one, and each round gives back only half of it
}
```

```cpp
    m_scripts.Collect();   // without it, the garbage of the last level is counted, too
```

(With one round in place of two, the first two counts could differ by a few bytes, though
nothing has stayed behind.)

Build, start, and press it four times again. Nothing differs.

Now the cameras, in the same three places:

```cpp
        std::size_t cameras  = 0;
```

```cpp
    stock.cameras  = m_scene.CameraCount();
```

```cpp
            count("cameras", m_stockBefore.cameras, m_stockNow.cameras);
```

Build, start, and press it three times. The line with the cameras says "differs": there is
one more with each level. It was so from the first level on, only nobody has looked. **Who
makes it, and who should end it? Repair it.**

<details>
<summary>Check your answer</summary>

`OpenLevel` does, in a line that has moved there with all the others:
`m_scene.AddCamera({})`. The node ends, but its lens stays in the scene's list. `Scene` has
no way to end a camera, and Chapter 63 has said so. It did no harm as long as there was one
level.

So the lens belongs to the program, as the meshes do. Below `m_moonMesh`, then in
`BuildScene` above `OpenLevel();`, and in `OpenLevel` in place of the line with `SetCamera`:

```cpp
    uint32_t                      m_planetLens    = scene::NO_COMPONENT;
```

```cpp
    m_planetLens = m_scene.AddCamera({});   // the program's: every level looks through the same one
```

```cpp
    m_scene.SetCamera(planetCamera, m_planetLens);
```

This fits because every level looks through one and the same lens. A level with cameras of
its own needs a `Scene::RemoveCamera`: the list of free places from Chapter 63 once more,
and whoever has made the camera calls it.

</details>

### Checkpoint 4: nothing differs

Build, and start. Tick **Storm**, and press the button while many rocks are in the air.
Untick it, and wait until the last rock has hit. Then press the button three times more.
After the last press no line says "differs".

- Which nodes, cameras and meshes are left between two levels? Name them all.
- The panel shows the last two counts, and not the first and the last. What does it mean if
  a number differs *every* time? And if it differs *once*, for instance after you have saved
  a longer `Hop.lua`?
- Which leak would none of these numbers show?

<details>
<summary>Check your answers</summary>

3 nodes: the root, the ground and the main camera. 2 cameras: the main one and the planet's
 lens. 7 meshes: ground, sun, planet, moon and three for the boxes. No scripts, and no
 lives. The panel after the storm:

![The Scene graph demo after the storm: the ring of sixteen red boxes stands as at the beginning. Under Left over the panel says nodes 3, 3; meshes 7, 7; scripts 0, 0; lives 0, 0; bytes in Lua 15137, 15137; cameras 2, 2. No line says that a number differs.](images/66-after-the-storm.png)

Every time: a leak. Something stays with each level. Once: something has grown, or a file
has other content now. That is no leak, and the next count is quiet again.

Materials: nobody counts them, and they never end. And what the renderer keeps. For that you
have "GPU" in the panel. Compare it when "Ended, but maybe still read" is 0.

</details>

---

## 5. A number that climbs

Your count is ready, so give it something to find. Somebody wants to know which planet has
come farthest. So each planet goes on a list, and whenever a new one begins, the console
says how far the best one has come. `Planet.lua`, **for now**:

```lua
-- Planet.lua, for now: which planet has come farthest?
speed = 0.35                     -- radians in a second
all   = {}

function start(self)
    local best = 0
    for _, other in ipairs(all) do best = math.max(best, other.turned) end
    print("farthest so far", best)
    self.turned = 0
    all[#all + 1] = self
end

function update(self, dt)
    turn(self.node, speed * dt)
    self.turned = self.turned + speed * dt
end
```

Save it. A red line comes, for a reason that you know: this planet's `self` is an old one.
Press **The level again**, and the line is gone. Press it a few more times, and look into
the console, too. **Which number in the panel climbs now?**

<a id="ch66-holds"></a>

### Attempt CH66-holds: who still holds it?

One number climbs with every level. And yet `RemoveEnded` gives the number of each `self`
back when a planet ends, and the collector has run.

- On paper: find the way from something that C++ still keeps to the `self` of a planet that
  ended long ago. Every step is a number, a value that a function carries, or a name in a
  table.
- How many *nodes* are still alive because of this list?
- Repair the script. The console should still say the same. What does the script have to
  keep for that?
- Then one more on paper. Lua can call a function when the collector takes a value away.
  Suppose that a node's value in Lua removed its node then. When would a box vanish?

**Acceptance:** your way begins with a member of `ScriptFile`. After the repair, and two or
three more levels, nothing differs, and the console still says how far the best one has
come.

**Transfer:** a script puts `self.list = all` into its `self`, and then somebody saves the
good text. Is the memory free after that? What is the last thing that still holds it?

<details>
<summary>Hint 1: what C++ keeps of a file</summary>

Three numbers. Under each lies a function.

</details>

<details>
<summary>Hint 2: what a function carries</summary>

Where does a function of this file look for `speed`? The same table has the name `all`.

</details>

<details>
<summary>Hint 3: the thing, or what you want to know of it</summary>

Nobody asks for the planet. Somebody asks for a number.

</details>

<details>
<summary>Worked solution: five steps, and one number</summary>

It is Lua's bytes that climb: each old `self` is still there. `ScriptFile::update` is a
number. In the registry it leads to the function `update`. That carries the table with the
file's names. There stands `all`, and in `all` stands every `self` that has ever begun. C++
has let go of each of them at the right moment. That does not help while something else in
Lua still holds them.

No node is alive because of it. In `self.node` lies a handle, and the panel says 3 nodes, as
before. That is why scripts get handles, and nothing that owns.

The repair keeps the number, and not the planets:

```lua
-- Planet.lua, for now: which planet has come farthest?
speed = 0.35                     -- radians in a second
farthest = 0

function start(self)
    print("farthest so far", farthest)
    self.turned = 0
end

function update(self, dt)
    turn(self.node, speed * dt)
    self.turned = self.turned + speed * dt
    farthest = math.max(farthest, self.turned)
end
```

The console says the same as before. (Only the planets from before the save are forgotten: a
save gives the file new names.) But this text no longer keeps more with each level.

**The box and the collector.** It would vanish some time after any value that names it is
gone. One `find` in a `local` is enough: at the end of the call that value is garbage,
though everybody still wants the box. **The collector may give back names. It never ends
things.**

**The transfer.** Not yet. The old names have gone with the old functions. But that one
`self` still has the list, and its number is still in `m_scripts`. The list goes with the
planet, or at **Begin again**.

</details>

### And an old text

A script can keep a function, too. Again **for now**:

```lua
-- Planet.lua, for now: it keeps a function
speed = 0.35                     -- radians in a second

function start(self)
    self.step = function(dt) turn(self.node, speed * dt) end
end

function update(self, dt)
    self.step(dt)
end
```

Save it. A red line comes once more: this planet's `self` has no `step` yet. Press **The
level again**, so that `start` runs. Only then write `speed = 3`, and save. **Predict** what
the planet does. When does it change its mind?

<details>
<summary>What you see, and why</summary>

Nothing changes, and nothing is red. The new text is loaded, and its `update` is called. But
that calls `self.step`, and that function was made by the *old* text. It looks for `speed`
among the old names, and there it is 0.35. With the next level there is a new `self`, and
the planet races.

So as long as one `self` holds one of its functions, a whole old text stays alive. In
`self`, keep the *name* of a function, or a number that says which one. Do not keep the
function.

</details>

### Checkpoint 5: the same again

`Planet.lua` becomes again what it was:

```lua
-- Planet.lua: turns its node about its own upright axis
speed = 0.35                     -- radians in a second

function update(self, dt)
    turn(self.node, speed * dt)
end
```

Save it, and press **The level again** three times. After the last press nothing differs.

---

## 6. A scene that goes as a whole

One thing is still open: the host cannot be emptied. This demo does not need it, because its
scripts end with their nodes. But when a scene is *replaced*, no node ends. In section 2 you
have seen what the old scripts do then.

**Write it:** `Clear`, public, below `Collect`, and in the `.cpp` above it. All scripts go.
The files stay, and need not be read again. Does anybody get a last word? It may be called
before `Open`, when there is no Lua yet.

<details>
<summary>One way to write it</summary>

```cpp
    void Clear();                                               // all scripts go, without a last word: before their scene goes as a whole
```

```cpp
void ScriptHost::Clear()
{
    for (Script& script : m_scripts) { EndSelf(script); }   // also before Open: nobody has a self then, and Lua is not asked
    m_scripts.clear();
}
```

No last word. The world that a script would put right goes, too.

</details>

<a id="ch66-whole"></a>

### Attempt CH66-whole: in which order?

On paper, twice.

- **A scene is replaced.** Suppose that Chapter 14's viewer had scripts. Four things go: the
  old scene, its copies on the card, the scripts, and the picked row. In which order? And
  where may `m_scripts.Clear()` stand in `SwitchToFile`: above which line not, and before
  what?
- **The program ends.** `main` calls `renderer.shutdown()`. After that the demos are
  destroyed, and each destroys its members, the last one first. When does Lua close, and
  when does the scene go? The device is long gone then. Why is that all right?

**Acceptance:** two orders, with a reason for each step. For `Clear` you can name both
limits, and say what goes wrong beyond each.

**Transfer:** in the demo `m_lives` stands below `m_scripts`, so it is destroyed first. Then
Lua closes, and its scripts could ask for `lives`. Why does nothing happen?

<details>
<summary>Hint 1: who acts?</summary>

Which of the four can do something by itself, in the next frame? It must not find half a world.

</details>

<details>
<summary>Hint 2: who reads?</summary>

One of the readers works a frame or two behind you.

</details>

<details>
<summary>Hint 3: what a script can own</summary>

Go through all that Lua ever gets from you: numbers, a text, handles, an address. Which of
them has to be given back to somebody?

</details>

<details>
<summary>Worked solution: who reads, who acts, the thing, its names</summary>

**A scene is replaced.** The new file is loaded first, so that a mistake costs nothing. Then:

1. Who still **reads**: wait for the card. That can fail, and then the old scene stays, with
   its scripts. So nothing is let go above this line.
2. Who **acts**: the scripts, with `Clear`.
3. The **thing** itself: its copies on the card with `Teardown`, and then
   `m_scene = std::move(loaded)`.
4. All **names** for it: the picked row, the controlled camera.

`Clear` touches neither the scene nor the card. So it may stand anywhere below the wait, as
long as no script runs before it. After the next `Update` it is too late: the scripts would
find new nodes under old names. Directly below the wait nobody can forget it.

**The program ends.** `shutdown` waits for the device, takes the demo's copies down, and
empties the queue. Then the allocator and the device go. Much later the demo's members go:
first Lua, then the scene, because `m_scripts` stands below `m_scene`. That is all right
only because **no value in Lua owns anything**. A script has names. If one of them held a
buffer, Lua would give it back to a device that is gone.

**The transfer.** Closing Lua calls no script. It would only call what a value has asked for
at its end, and none of yours has.

</details>

### Checkpoint 6: all of it

Set `#define PF_TEST_STAGE 9`, build the test, and run it. It also reads **your** `Hop.lua`,
takes this script off its node in the middle of a hop, and plays a hundred levels. The last
line should begin with `PASS: scripts, stage 9`.

Then the last table of these four chapters. Fill it in:

| What | When does it end? | Who sees to it? | How would you notice that it did not? |
| --- | --- | --- | --- |
| A node | | | |
| A script | | | |
| Its `self` | | | |
| An old text of a file | | | |
| The lives of a box | | | |
| A rock's mesh | | | |
| A camera, a material | | | |
| A level | | | |

<details>
<summary>Check your table</summary>

| What | Ends when | Who sees to it | How you notice |
| --- | --- | --- | --- |
| A node | In `RemoveRequested`, with all below it | Whoever asked, and the scene | "Nodes" |
| A script | With its node, or when it is taken away | `RemoveEnded`, or `Detach` after `stop` | "running" |
| Its `self` | Some time after its number was given back | The collector | Lua's bytes, after `Collect` |
| An old text | When nobody holds one of its functions | The collector | A save changes nothing |
| Lives | With the node | The line in `EndThings` | "lives", between two levels |
| A rock's mesh | With the rock. Its buffers two frames later | `EndThings`, then the queue | "Meshes", "GPU" |
| A camera, a material | With the scene, never alone | Nobody yet. So make them once, or give the scene a function for it | "cameras". For materials: nothing |
| A level | When somebody asks | `EndThings`, which opens the next | One of the numbers differs, every time |

</details>

<details>
<summary>What stays between two levels, on purpose</summary>

The ground, the main camera and where you have put it, seven meshes, all materials and one
lens. (If you change the lens of PlanetCamera, the next level has it, too.) The files, with
their functions and names. Empty places for nodes. And the counters for names, so that no
"New box 7" comes twice.

</details>

<details>
<summary>What other engines do at an end</summary>

They all have a last word, and they call it also when the object itself goes. So a script
there can put right what it has changed elsewhere. But it has to be careful with what is
already gone.

- **Unity:** `OnDestroy`, when an object is destroyed, when its scene ends, and when the
  program ends. Only for objects that have been active.
- **Godot:** `_exit_tree`, when a node leaves the tree. The children come first, and then
  their parent. It is also called when the node is only taken out, and lives on.
- **Defold:** `final`, when an object is deleted, when its collection is unloaded, and when
  the program ends.

</details>

### What to take along

Five questions, for anything in any engine. The first three are Chapter 63's:

1. **Who keeps its name, and for how long?** Tell them, let them ask, or wait for them.
2. **Who owns it?** One owner lets go.
3. **Where does it end?** In one place, where nobody holds it. What ends together hangs together.
4. **Who has a copy, and who renews it?** Or does everybody ask?
5. **What tells you that it did not end?** Count at a moment when the answer has to be the same.

**When you come to Chapter 45:** there `ReplaceScene` can put the *old* scene back, when the
card has no room for the new one. Then its scripts should still be there. So `Clear` has
another place there, and not directly below the wait: after the new scene is really in, and
still before the next `Update`.

**What is not written:** a level that comes out of a file, saving what scripts know, events
in place of asking, and a ceiling of memory for each file.

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| A box with `Hop.lua` and `Perch.lua` sinks when its scripts are taken away | Perch has set the height after Hop, so Hop's part was no longer in it, and `stop` took it out once more. One value, one who sets it: two nodes (section 1) |
| A line `only start, update and stop may touch the scene` at **Begin again** | The scene is not in its slot while `stop` runs (section 1) |
| More than 3 nodes are left over, and one more for each box that you add | A group still hangs on the root (section 3) |
| After the button the sun, the planet and the moon are missing | `OpenLevel` makes meshes of its own (section 3) |
| The program ends at the start, in `Collect` | `TakeStock` is called in `OpenLevel`. The constructor comes before `Open` (section 4) |
| Only the bytes differ, and every time | `Collect` is missing, or `Planet.lua` still has its list (sections 4 and 5) |

---

## Exit check

- [ ] **Begin again** leaves the ring at its height, also with **Animate** unticked.
- [ ] Ten levels in a storm: no message from the validation layer, and nothing differs afterwards.
- [ ] The test passes at stage 9.
- [ ] You can say for `self.up`, for the lives and for a rock's buffers who ends them, and when.

## Sources

- [Lua 5.5 Reference Manual](https://www.lua.org/manual/5.5/): section 2.5 on the garbage collector, section 4.3 on the
  registry, and `lua_gc`.
- What other engines do: Unity's [`OnDestroy`](https://docs.unity.com/en-us/engine/current/script-reference/unityengine/monobehaviour/ondestroy), Godot's [`Node`](https://docs.godotengine.org/en/stable/classes/class_node.html), Defold's [application lifecycle](https://defold.com/manuals/application-lifecycle/).

Back on the main route: return to [15 — Materials and Textures](15-Materials-And-Textures.md).
