# 65 — Who Owns It, Who Copies It

**Goal:** you can drag a box to any place while it hops. Then each box gets three lives. A
rock changes its color, it hops lower, and the third rock ends it. Each of these is a few
lines. But the same value is in your program more than once: in the scene, in a script, in a
panel, on the graphics card. Which of them counts, and how do the others hear of a change?

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| [1, section 1](#checkpoint-1-x-y-and-a-planet) | Nothing | Two fields of the inspector, and one box |
| [2, end of section 2](#checkpoint-2-while-it-hops) | Half of a small script | A box that you drag while it hops |
| [3, section 3](#checkpoint-3-choose-a-blue) | Two lines, for now | A field for a color |
| [4, end of section 4](#checkpoint-4-three-rocks) | A number for each box | What a rock does to a box now |
| [5, end of section 5](#checkpoint-5-ask-the-program) | A door in the border | A script that knows what the rocks have done |
| [6, section 6](#checkpoint-6-a-thousand-boxes) | A clock | What a thousand scripts cost |

**Form:** typed into your own program from its own text, as that program is at the end of
Chapter 64. The test that Chapter 64 has supplied has a stage for this chapter, stage 8.

**Read after:** [Chapter 64](64-A-Script-Moves-A-Node.md), both pages. Then go on with [66 — Cleaning Up](66-Cleaning-Up.md).

**Vulkan idea:** a mesh on the graphics card is a copy, too. Section 3 asks who keeps it right.

**ROADMAP:** step 21+ — scripting, its third lesson. Values with one owner.

**Module:** `pf::scripting` gets one function more. The demo is Chapter 12's,
`pf::demos::scene_graph`.

**Prerequisites:**

- Chapter 64: [what belongs to the file, what to the node](ScriptsOnManyNodes.md#ch64-self) (section 5), [what is on the
  table](ScriptsOnManyNodes.md#what-is-on-the-table) (section 6), and [why a function that Lua calls owns nothing](64-A-Script-Moves-A-Node.md#how-does-it-get-out-of-there) (section 3).
- Chapter 63: [who keeps a number](63-Things-That-End.md#who-keeps-a-number) (section 2), and `NodeHandle` ([section 4](63-Things-That-End.md#4-a-name-that-can-be-checked)).
- Chapter 12: [the order of a frame](12-Scene-Graph.md#the-order-of-a-frame), and [the inspector](12-Scene-Graph.md#the-inspector-and-angles-over-a-quaternion).

## Where this page's code goes

| File | What happens there |
| --- | --- |
| `Assets/Scripts/Hop.lua` | Section 2, and two lines in section 5 |
| `Demos/SceneGraph/SceneGraphDemo.h`, `.cpp` | Sections 3 to 6 |
| `Scripting/ScriptHost.h`, `.cpp` | Section 5 |
| `Tests/TutorialHarness/ScriptTests.cpp` | Section 5: its stage |

No file is new. **Two habits for both chapters.** A scene keeps what you have done to it
until you close the program. So the text says "start again" where a fresh scene is needed.
Without that you would see something else. And the panel "Scene graph" gets long. So give it
room after each start: roll up "Frame" and "Camera" with the small triangles in their
titles, and drag "Scene graph" up, to just below "Frame". (Not onto its title, or it becomes
a tab there.) Now you see its red lines and all its numbers together, and the boxes beside
it.

---

## 1. One field, two answers

Look into `Hop.lua` first. It should be the one from the end of Chapter 64, with `height = 1.0`.

### Checkpoint 1: X, Y, and a planet

Start the program, and choose **Scene graph**. Pick **Boxes** in the tree, and press **Give
it Hop.lua**. Then click on Box 3. **Predict** each of these before you do it:

1. In the inspector, drag the first field of Translation, X, to the left. (On the right the
   box would go behind the window.)
2. Drag the second one, Y, to the right: the number grows, and the box should rise.
3. Untick **Animate**. Type 5 into Y (a double click opens the field). Then tick **Animate**.
4. Pick **Planet**, and drag its X. A script swings the planet round, in every frame. Will
   that field behave like the box's X, or like its Y?

<details>
<summary>What you see</summary>

1. The box goes along, hops on, and stays where you leave it.
2. It twitches, and jumps back.
3. It stays at 5 while everything stands still. Then it falls back to its old ground, and
   hops there.
4. Like X. The planet stays at its new distance, and goes on round the sun.

</details>

**Work it out,** with `Update` and `Hop.lua` open.

- The inspector and the script both write the height. Which one comes first in a frame? And
  where is the picture made? What does the picture show in the frame in which you drag, and
  what in the next one?
- The same script hands over x and z, too. Why do those stay?
- And why has the planet no such trouble?

<details>
<summary>Check your answers</summary>

The scripts are step 2, the inspector is step 3, and the matrices and the list of draws come
after both. So for one frame the picture has your height. In the next frame the script
writes its own over it.

x and z are read one line above `moveto`, in every call, and go back as they were. The
height is made out of `self.ground`, and that was read once, in `start`. It is a **copy** of
a height of long ago. Every frame the script puts this old copy back over the real one.

Here are two drags of Box 3, one of X and one of Y. Follow each row from left to right:

![One frame while you drag Box 3, and the next one. For x, the script reads 8.485 and writes 8.485 back. The inspector adds 0.500, and the picture shows 8.985. In the next frame the script reads 8.985 and writes that back: x stays. For y, the script drops what it reads and writes self.ground, 0.500, plus the hop, 0.477: 0.977. The inspector adds 0.500, and the picture shows 1.477. In the next frame the script drops 1.477 and writes 0.500 plus 0.433: 0.933. So y jumps back. self.ground lies in Lua and was copied from y only once, in start.](images/one-height-two-writers.svg)

The planet is two nodes. The script turns `PlanetOrbit`. What you drag is `Planet`, and
nobody else writes there: two values, and one writer for each.

</details>

---

## 2. Only its own part

The height of a box belongs to its node. The panel may write it, and any script. So what
does Hop have that is its own?

**Before you write anything,** change one line in the `Hop.lua` that you have, save, and
keep the 0 for now:

```lua
height = 0
```

All boxes stand on the ground. The end of this section shows what that was good for.

<a id="ch65-share"></a>

### Attempt CH65-share: everybody may move the box

Write `Hop.lua` so that anybody may move its node, in any direction, at any moment.

- The C++ stays as it is, and the program goes on running.
- The script may keep only what is its own. What is that? Besides its time it is one number.
- The wave stays, and `height` stays a name of the file.
- After the save a red line comes, although your text may be right. You know the reason from
  Chapter 64: what does a save not do? The button that you need then is there.
- When the red line is gone, write `height = 1.0`, and save.

**Acceptance:** drag Box 3 up and to the side while it hops. It hops on where you let go.
Untick **Animate**, type 5 into Y, tick it again: it stays up there. Leave the ring alone
for a minute: it neither climbs nor sinks.

**Transfer:** pick **Box 2**, and give it `Perch.lua`, too. Now two scripts write its
height. **Predict** what it does, and then look. And suppose that you want both, a box that
rides on Box 3 *and* hops there. You need no new script for it. How does the planet do it?

<details>
<summary>Hint 1: a sum</summary>

At any moment the height is a sum of two parts. One of them is somebody else's, and you do
not know it. The other one you know exactly.

</details>

<details>
<summary>Hint 2: what one frame does</summary>

Read the height as it is now. Take your old part out, and put the new one in.

</details>

<details>
<summary>Hint 3: the names</summary>

`self.up` is how far this script has lifted the node. In `start` it is 0. After `moveto` it
is the new part.

</details>

<details>
<summary>Worked solution: <code>Hop.lua</code></summary>

```lua
-- Hop.lua: its node hops, and it can be moved while it does
height = 1.0                             -- metres, for all nodes that have this file

function start(self)
    local x, y, z = position(self.node)
    self.time = math.atan(z, x)          -- each begins elsewhere: a wave
    self.up   = 0                        -- how much of the node's height is ours. Nobody else knows it
end

function update(self, dt)
    self.time = self.time + 3 * dt
    local up      = height * math.abs(math.sin(self.time))
    local x, y, z = position(self.node)
    moveto(self.node, x, y - self.up + up, z)    -- our old part out, the new one in
    self.up = up
end
```

After the save each box still has the `self` that the old `start` has made. There is no `up`
in it, so the panel says `Box 1: Hop.lua:14: attempt to perform arithmetic on a nil value
(field 'up')`. (Your line may be another one.) **Begin again** calls `start`.

With 5 typed in, its lowest point lies between 4 and 5: as much below 5 as the script had
lifted the box when you unticked **Animate**. What you type is the whole height, and the
script's part is in it.

(Could you do without `self.up`, and work the old part out again, from the old time? No line
gets red then, and the box can be dragged. But as soon as somebody saves another `height`,
the old part comes out wrong, and the difference stays in the box. What you have done to the
world is a fact. Keep it, and do not work it out again.)

(Have you kept `self.ground`, and corrected it whenever the height is not what you wrote
last? That works, too. Section 3 has a name for it.)

**The transfer.** Box 2 sits on Box 3, as if it were glued. Both scripts run in every frame,
in the order in which they were given. Hop changes its part. Then Perch **sets** the height,
and has the last word. Where one sets, nobody else can add. So make two values out of it. In
a scene that means two nodes:

- Save `height = 0` once more. Open **Boxes** in the tree, and drag the row of Box 1 onto
  the row of Box 2.
- Type 0, 1, 0 into the Translation of Box 1. It stands on Box 2.
- Save `height = 1.0`.

Box 2 rides on Box 3, and Box 1 hops on Box 2: two nodes, and two heights. (Box 2 still has
its `Hop.lua`, too, but Perch has the last word there. From Chapter 66 on you can take a
script away again.)

</details>

### Checkpoint 2: while it hops

- The list under Acceptance.
- Then press **Begin again** a few times, while the ring hops. **What happens now, and what
  has been forgotten?**

<details>
<summary>Check your answer</summary>

The ring climbs, and each box by another piece. A new `self` begins with `up = 0`. But the
part of the old one is still in the height, and nobody knows of it any more. That is why you
have set `height` to 0 before you exchanged the text: then there was no part.

So a script should give its part back before it goes. Chapter 66 begins here. Until then,
start again when you need a level ring.

</details>

---

## 3. The copies that are there

How many more copies are there in your program? Give one of them something to do. In
`DrawPanel`, below the line with "Storm", **for now**:

```cpp
        const uint32_t boxColor = m_scene.GetMesh(m_boxMesh).data.submeshes[0].materialIndex;   // for now
        debug_panels::colorEdit3("Boxes", &m_scene.GetMaterial(boxColor).baseColor.x);
```

### Checkpoint 3: choose a blue

Build, and start. Click on the small square beside "Boxes", and choose a blue. What do the
boxes in the picture do? Then choose another demo, and come back.

<details>
<summary>What you see, and why</summary>

The square is blue, and the boxes stay red. After another demo and back they are blue.

You have written into the scene's material. But `RecordDraws` reads `m_materials` in
`SceneRenderer`, a list of copies, and only `Setup` fills it. Another demo and back means
`Teardown` and a new `Setup`.

</details>

Take the two lines out again.

<a id="ch65-copies"></a>

### Attempt CH65-copies: who keeps it right?

This one is on paper, with the code open. Here are six copies. Fill in the empty cells.

| Copy | Of what? | Which line makes it right again, and when? | Good enough? |
| --- | --- | --- | --- |
| `m_draws`, in the demo | | | |
| `world`, in a node | | | |
| `eulerDegrees`, the three angles in the inspector | | | |
| The two buffers of a mesh, on the graphics card | | | |
| `m_materials`, in `SceneRenderer` | | | |
| `self.ground`, in the old `Hop.lua` | | | |

You will find four different ways to keep a copy right. Give each of them a name in one or
two words.

**Acceptance:** there is a function or a comparison from your code in every row, or the word
"nobody". For each row with "nobody" you can say why that is good enough, or since when it
is not.

**Transfer:** the color field should work at once. Which of your four ways would you take,
and who does it? And what becomes harder in Chapter 15, where the numbers of a material lie
in a buffer on the card?

<details>
<summary>Hint 1: go from the copy, not from the original</summary>

Search for the name of the copy, and look for the lines that write it. Then ask who calls
them, and how often.

</details>

<details>
<summary>Hint 2: two members with telling names</summary>

`localChanged` in `Node`, and `eulerSource` in the editor's state. What is each of them for?

</details>

<details>
<summary>Hint 3: the last three</summary>

Nobody renews them. So look at the other side: who writes the *original*, after the copy was made?

</details>

<details>
<summary>Worked solution: four ways</summary>

| Copy | Of what | Who makes it right, and when | Good enough? |
| --- | --- | --- | --- |
| `m_draws` | World matrices, and the numbers of meshes and materials | `CollectDraws`, in every frame: **always** | Yes |
| `world` | `local`, and that of every node above | `EditLocal` sets `localChanged`, and the next update calculates: **when told** | Yes, as long as everybody goes through `EditLocal` |
| `eulerDegrees` | `rotation` | The inspector compares `eulerSource` with the node: **by comparing** | Yes |
| Two buffers | The corners and indices of a mesh | Nobody: **never** | Yes. Nobody writes them after `AddMesh`. Another rock is another mesh, with another `PutMesh` |
| `m_materials` | The scene's materials | Nobody, before the next `Setup`: **never** | It was, until your field came |
| `self.ground` | The height of the node | Nobody: **never** | No. Everybody may write that |

So "never" is no mistake in itself. It is right for what does not change, and it is the
cheapest of the four. The first change of the original makes it wrong, and nobody says a
word.

**Whoever has a copy must be able to say how it is renewed. Whoever cannot, should ask each time.**

**The transfer.** "When told" fits. The field returns true when you have changed the color.
Then the demo hands the material to the renderer again, and that needs a function which
writes over an old entry.

In Chapter 15 a frame in flight may be reading the buffer while you write. So it is Chapter
63's question again: who still reads it? You would have to wait, or write into another
buffer.

</details>

> **Vulkan:** a mesh is uploaded once, and after that nobody writes it. So all frames in
> flight can read it at the same time, without another wait. A copy that nobody has to renew
> is worth a lot on the card.

---

## 4. Three lives

From here on a box can take three hits. Each box needs a number for that. Where does it go?

<a id="ch65-place"></a>

### Attempt CH65-place: who reads it?

**First the quick idea.** Build, and start again. In `start` of `Hop.lua`, for now:

```lua
    self.lives = 3                       -- for now
```

Save it, press **Add a box**, pick "New box 1" and throw **one** rock. **Predict** first.
Then take the line out again.

**Now on paper.** Where should each of these live, and why? The places are: a name in the
file · `self` · the `Node` in the scene · a list in C++, with a handle in each entry · a
member of the demo.

| Value | Who reads it? | So it lives in ... |
| --- | --- | --- |
| How fast all planets turn | | |
| Where a box is in its hop | | |
| Whether a node is visible | | |
| Which node a rock flies to | | |
| The points of the one who throws | | |
| How many lives a box has left | | |

Then one more thought. You could leave the lives in `self`, and build a bridge. C++ could
write into `self.lives`. Or it could call a function `hit(self)` in the script. Or the
script could look for rocks that are near. What do all three do with a box that has no
script, or one that stands still with a red line?

**Acceptance:** one place for each value, with a reader for each. And a sentence about the
lives that would also decide a seventh value.

**Transfer:** a large rock should fly more slowly than a small one. Where does its speed go?

<details>
<summary>Hint 1: what the rock can see</summary>

`FlyRocks` is C++. What does it know of a `self`?

</details>

<details>
<summary>Hint 2: how many readers</summary>

Go through the list, and count the readers of each value. For most of them there is one.

</details>

<details>
<summary>Hint 3: you have built it before</summary>

There are two lists already whose entries begin with a handle: the rocks, and the scripts.

</details>

<details>
<summary>Worked solution: the place follows from the readers</summary>

The box is gone after one rock. The rock is C++, and has never heard of `self.lives`. Nobody
reads that number.

| Value | Who reads it | Place |
| --- | --- | --- |
| How fast all planets turn | All scripts with this file | A name in the file |
| Where a box is in its hop | Its own script | `self` |
| Whether a node is visible | The scene itself, for every node | The `Node` |
| Which node a rock flies to | `FlyRocks` | A list in C++, `m_rocks` |
| The points | The panel. They belong to no node | A member of the demo |
| Lives | The rock, the color, the panel, and soon a script | A list in C++ |

**Put a value where all its readers can reach it, and no further.** In the `Node`, the root
and the camera would have lives, too, and the scene library would know a rule of your game.

None of the three bridges reaches a box without a script. When you start the program, that
is the whole ring. With a red line C++ could still write the number, but nothing in that
script would run and look at it. And **Begin again** would heal everybody, because it makes
a new `self`.

**The transfer.** Into `Rock`. Only `FlyRocks` reads it, and it has the entry in its hand.

</details>

### The list

In `SceneGraphDemo.h`, with `<array>`: the struct goes below `Rock`, the function below
`FlyRocks`, and `m_lives` below `m_rocks`. The last line takes the place of `m_boxMesh`:

```cpp
    // Chapter 65: how many hits a node can still take. A node that is not in the list ends at the first one.
    static constexpr int MOST_LIVES = 3;
    struct Lives
    {
        scene::NodeHandle node;
        int               left = MOST_LIVES;
    };
```

```cpp
    Lives*           FindLives(scene::NodeHandle node);   // nullptr: it has none
```

```cpp
    std::vector<Lives>            m_lives;                                    // Chapter 65: who has how many left
```

```cpp
    std::array<uint32_t, MOST_LIVES> m_boxMeshes{};                           // Chapter 65: by lives left. [0] is for one
```

There are three meshes, because a material hangs on a mesh. Another color is another mesh,
with the same corners. In `BuildScene`, two materials go below `m_rockColor`, and the meshes
come in place of the line with `m_boxMesh`:

```cpp
    const uint32_t hurtColor   = m_scene.AddMaterial({ .name = "Box, two lives", .baseColor = { 0.85f, 0.35f, 0.03f, 1.0f } });
    const uint32_t weakColor   = m_scene.AddMaterial({ .name = "Box, one life",  .baseColor = { 0.85f, 0.75f, 0.10f, 1.0f } });
```

```cpp
    // The same cube three times: here a color belongs to the mesh. Where a node can name a material of its own, one is enough.
    m_boxMeshes = { m_scene.AddMesh("Box, one life",  withMaterial(scene::makeCube(1.0f), weakColor)),
                    m_scene.AddMesh("Box, two lives", withMaterial(scene::makeCube(1.0f), hurtColor)),
                    m_scene.AddMesh("Box",            withMaterial(scene::makeCube(1.0f), boxColor)) };
```

In the loop of the ring, in place of `SetMesh`:

```cpp
        m_scene.SetMesh(box, m_boxMeshes.back());   // to begin with
        m_lives.push_back({ .node = m_scene.HandleOf(box) });
```

`AddBox` shows `m_boxMeshes.back()` now, too. But it makes no entry. The storm throws one
rock at each of its boxes, and Chapter 63's numbers have to come back. The button is another
matter. In `DrawPanel`, in place of its line:

```cpp
        if (ImGui::Button("Add a box")) { m_lives.push_back({ .node = m_scene.HandleOf(AddBox()) }); }   // the storm's boxes get none
```

A box should be healed, too. So the picked box gets a slider from 1 to 3. But with Ctrl and
a click somebody can type a 7 into it, or a million. **What do you do with that?** Four will
read this number: the rock, the color, the panel, and soon a script.

<details>
<summary>Check your answer, and type the slider</summary>

Look at the number once, at the door: where it is written into the list. Then every reader
can rely on it. If each of the four has to look for itself, one day somebody forgets it.

So the slider moves a number of its own, and only a number from 1 to 3 goes to the owner. In
`DrawPanel`, directly below the line about T:

```cpp
        // Nothing picked: a handle that finds nothing.
        if (Lives* lives = FindLives(m_scene.HandleOf(m_editor.selected)))
        {
            int left = lives->left;   // a typed number goes past the slider's ends, so look at it before the owner gets it
            if (ImGui::SliderInt("Lives", &left, 1, MOST_LIVES)) { lives->left = std::clamp(left, 1, MOST_LIVES); }
        }
```

</details>

**Write it,** three pieces:

- `FindLives`, above `FlyRocks`. It returns the address of an entry, or `nullptr`. For how
  long is that address good?
- The hit, in `FlyRocks`, in place of the line that ends the target. A box loses a life, and
  ends when it has none left. What has no entry ends at the first rock, as before. (And if
  you look through a camera that hangs on the box? Then the box has to stay. Its number
  should not run below 0.)
- Entries whose node has ended. Who lets go of them, and where?

<details>
<summary>One way to write it</summary>

```cpp
SceneGraphDemo::Lives* SceneGraphDemo::FindLives(scene::NodeHandle node)
{
    const auto found = std::find_if(m_lives.begin(), m_lives.end(), [&](const Lives& lives) { return lives.node == node; });
    return found != m_lives.end() ? &*found : nullptr;
}
```

The address is good until something is added to the list or taken off it: then the vector
may move its entries. So nobody keeps it.

```cpp
            Lives* lives = FindLives(rock.target);
            if (lives != nullptr && lives->left > 0) { --lives->left; }   // a box that has to stay does not fall below 0
            if (lives == nullptr || lives->left <= 0) { m_scene.RemoveLater(rock.target); }
```

In `EndThings`, below `m_scripts.RemoveEnded`. The lives ask there, as the scripts do:

```cpp
    std::erase_if(m_lives, [&](const Lives& lives) { return m_scene.Find(lives.node) == scene::INVALID_NODE; });   // Chapter 65
```

</details>

And the color? The hit knows that something has changed, so let the hit set it. Directly
below the line with `RemoveLater(rock.target)`, **for now**:

```cpp
            else { m_scene.SetMesh(target, m_boxMeshes[static_cast<std::size_t>(lives->left - 1)]); }   // for now
```

Build, and run. The panel counts 7 meshes now, and 18 allocations. Pick Box 3, and throw a
rock. Throw one more. Then drag the slider **Lives** back to 3. **What color has the box,
and what color comes with the next rock?**

<details>
<summary>What you see, and why</summary>

One rock makes it orange, and two make it yellow. The slider says 3, and the box stays
yellow. The next rock makes it orange.

The number is right all the time. The color is a copy of it, made by the hit. The slider
writes the same number, and has never heard of colors.

</details>

**Write it:** `ShowLives`. From now on it is the only one that chooses the mesh of a box,
for every entry in the list. (The two lines that make a box only say how it looks to begin
with.) The declaration goes below `FindLives`:

```cpp
    void             ShowLives();   // the colors follow the numbers
```

- A box that holds your camera has 0 lives after the third rock, and stays. Which mesh does it show?
- Where in `Update` is the call? Ask who may change a number, and in which step. And ask who
  reads the mesh.
- Which of the four ways from section 3 is it?

<details>
<summary>One way to write it</summary>

Below `FindLives`:

```cpp
void SceneGraphDemo::ShowLives()
{
    for (const Lives& lives : m_lives)   // all of them are there: EndThings has let go of the others
    {
        const int color = std::max(lives.left, 1) - 1;   // 0 left, and still here: it holds the camera
        m_scene.SetMesh(m_scene.Find(lives.node), m_boxMeshes[static_cast<std::size_t>(color)]);
    }
}
```

In `Update`, directly below `EndThings();`:

```cpp
    ShowLives();   // Chapter 65: once per frame, after everybody who may change a number, and before the draw list
```

The slider is drawn at the very beginning, and the rocks fly between the steps 2 and 3. The
list of draws is made in step 4. Any line in between would do. Below `EndThings` nobody
chooses a color for a box that ends in this frame.

It is **always**. "When told" would work, too: the hit tells, the slider tells. And the next
one who changes a number forgets it. For a few dozen boxes "always" is cheap.

</details>

Take the line "for now" at the hit out again.

### Checkpoint 4: three rocks

Build, and start.

- Box 3: two rocks, then the slider back to 3. Then three rocks.
- One rock at **Planet**. Does it have lives?
- Read the numbers of nodes and meshes. Tick **Storm** for some seconds, untick it, and wait
  until the last rock has hit. Are both numbers back?

<details>
<summary>Check your answers</summary>

The color follows the slider at once, and the third rock ends the box. The planet goes at
the first one, with its moon: it has no entry, so `FindLives` says `nullptr`. The storm's
boxes have none either, and the numbers come back. (Where Chapters 63 and 64 say that a rock
ends a box, it takes three from now on.)

</details>

---

## 5. A script asks

A box that has lost lives should hop lower. So `Hop.lua` has to know the number.

You could write a function `lives` beside `find` and `turn`, in `ScriptHost.cpp`. But then
the scripting module would know what a life is, and the next game needs another word. Better
the module has a door, and the program says what is behind it.

In `ScriptHost.h`, with `<functional>` and `<optional>`: above the class, then above `Open`,
and above `m_files`:

```cpp
// Chapter 65: a question that the program answers for scripts, beside what the host has itself (find, position, ...).
// It gets a node that is there, and gives a number, or none: Lua gets nil then. It is called from C, so it must not throw.
// And it must not call the host.
using NodeFunction = std::function<std::optional<double>(scene::NodeHandle)>;

struct Offered
{
    std::string  name;
    NodeFunction function;
};
```

```cpp
    void Offer(std::string name, NodeFunction function);    // before Open. No name that the host looks for in a file
```

```cpp
    std::vector<Offered>    m_offered;            // complete before Open
```

In `ScriptHost.cpp`, above `Open`:

```cpp
void ScriptHost::Offer(std::string name, NodeFunction function)
{
    assert(m_state == nullptr && "Offer: Lua is open already");
    m_offered.push_back({ .name = std::move(name), .function = std::move(function) });
}
```

Lua can only call a plain C function, so one function has to serve for everything that is
offered. How does it know which one is meant? A function in Lua carries values with it, its
upvalues. A C function can do that, too:

| Call | What it does |
| --- | --- |
| `lua_pushlightuserdata(L, address)` | Puts an address on the stack, as a value |
| `lua_pushcclosure(L, callOffered, 1)` | Takes 1 value from the stack, and puts the function `callOffered` there, which carries it |
| `lua_upvalueindex(1)` | In that function: the place of the first value that it carries |

So the border gets the list as its argument, and hands out one closure for each name. In
`openBorder` its first line changes, and the loop goes below `luaL_newlib(L, OURS);`. In
`Open`, these three lines take the place of the two that call it:

```cpp
static int openBorder(lua_State* L)   // 1: what the program offers
```

```cpp
    auto& offered = *static_cast<std::vector<pf::scripting::Offered>*>(lua_touserdata(L, 1));
    for (pf::scripting::Offered& offer : offered)
    {
        lua_pushlightuserdata(L, &offer.function);
        lua_pushcclosure(L, callOffered, 1);        // takes the value from the stack, and keeps it
        lua_setfield(L, -2, offer.name.c_str());
    }
```

```cpp
    lua_pushcfunction(m_state, openBorder);
    lua_pushlightuserdata(m_state, &m_offered);
    if (Call(1, error) == LUA_OK) { return InitializationResult::success(); }
```

Why must everything be offered before `Open`? Look at what the closure carries, and at what
a `std::vector` does when it grows.

**Write it:** `static int callOffered(lua_State* L)`, below `nodesEqual`. At place 1 lies a
node. The upvalue is the address of a `NodeFunction`. If the program has a number for the
node, the script gets it. If not, it gets `nil`, with `lua_pushnil`. Two of your lines can
raise an error. Which C++ objects may be alive at that moment?

<details>
<summary>One way to write it</summary>

```cpp
// Calls one of the program's functions. Its address is in the upvalue: a value that a function in Lua carries with it.
static int callOffered(lua_State* L)
{
    checkNode(L, 1);
    const auto&                 function = *static_cast<const pf::scripting::NodeFunction*>(lua_touserdata(L, lua_upvalueindex(1)));
    const std::optional<double> number   = function(checkHandle(L, 1));
    if (number) { lua_pushnumber(L, *number); } else { lua_pushnil(L); }
    return 1;
}
```

`checkNode` and `checkHandle` can raise an error, and both run before the program's function
is called. After it, only a number or `nil` is pushed, and neither of the two can fail. The
`std::function` itself lies in the host, and not in here. An error of C++ is another matter:
`throw` would have to pass through Lua, which is C. So an offered function must not throw.

And before `Open`, because the closure carries an address into `m_offered`. When a vector
grows, it may move its entries.

</details>

The demo offers one function. It asks the list, and that is all. In `SceneGraphDemo.cpp`,
with `<optional>`:

```cpp
SceneGraphDemo::SceneGraphDemo()
{
    m_scripts.Offer("lives", [this](scene::NodeHandle node) -> std::optional<double> {
        const Lives* lives = FindLives(node);
        if (lives == nullptr) { return std::nullopt; }
        return static_cast<double>(lives->left);
    });
    BuildScene();
}
```

Now `Hop.lua`. `Perch.lua` asks for its seat once, in `start`. So do it in the same way. In `start`:

```lua
    self.left = lives(self.node) or 3    -- for now
```

And in `update`, in place of the line that begins with `local up`:

```lua
    local up      = height * self.left / 3 * math.abs(math.sin(self.time))
```

`or 3` is for boxes that have no lives: they hop as if they had all three.

Build, start, and give the ring `Hop.lua`. **Predict:** you throw two rocks at Box 3. How
high does it hop then?

<details>
<summary>What you see, and why</summary>

It turns yellow, and hops as high as its red neighbours. `start` has asked when there were
three lives. Since then `self.left` is a copy that nobody renews. You have made
`self.ground` once more, with another name.

</details>

<a id="ch65-offer"></a>

### Attempt CH65-offer: how old may the answer be?

Let a box hop lower with each life that it has lost, and higher again when it is healed.

- The C++ is finished. The program goes on running, with a yellow Box 3.
- Section 3 has four ways to keep a copy right. Is there a fifth?
- Before you save: will you need **Begin again** this time? Say why, or why not.

**Acceptance:** you save, and the yellow box hops a third as high as a red one, from the
same ground. The slider brings it back up at once, without a save and without **Begin
again**.

**Transfer:** a box should shake for half a second when it is hit. What must its script
remember for that? Is that a copy, and does somebody have to renew it?

<details>
<summary>Hint 1: when does each function run?</summary>

`start` runs once, `update` in every frame. Where is the number needed?

</details>

<details>
<summary>Hint 2: no copy, no trouble</summary>

What if the script kept nothing at all?

</details>

<details>
<summary>Hint 3: a local</summary>

A `local` in `update` is gone at the end of the call. It cannot grow old.

</details>

<details>
<summary>Worked solution: <code>Hop.lua</code></summary>

```lua
-- Hop.lua: its node hops, and lower with each life that it has lost
height = 1.0                             -- metres, for all nodes that have this file
whole  = 3                               -- lives of a whole box: a copy of MOST_LIVES in C++, and nobody renews it

function start(self)
    local x, y, z = position(self.node)
    self.time = math.atan(z, x)          -- each begins elsewhere: a wave
    self.up   = 0                        -- how much of the node's height is ours. Nobody else knows it
end

function update(self, dt)
    self.time = self.time + 3 * dt
    local left    = lives(self.node) or whole    -- asked for in every call. Without lives: as with all
    local up      = height * left / whole * math.abs(math.sin(self.time))
    local x, y, z = position(self.node)
    moveto(self.node, x, y - self.up + up, z)    -- our old part out, the new one in
    self.up = up
end
```

The fifth way is to have no copy, and to ask in every call. You need no **Begin again**:
`time` and `up` are in the old `self` already, and `update` wants nothing else from it.

With `height = 3`, two lives for Box 4 and one for Box 3, it looks like this:

![The Scene graph demo with height = 3 in Hop.lua. In front three boxes of the ring, side by side, in the middle of a hop: on the left a red one with three lives, high above the ground, in the middle an orange one with two lives, lower, on the right a yellow one with one life, lower still. Behind them the golden sun, the blue planet and the rest of the ring.](images/65-three-lives.png)

One more copy is left in this file: `whole`. It has a name and a comment now, but it is
still a copy of `MOST_LIVES`. Who tells the script when you change that to 5? Nobody, and a
healthy box would hop 5/3 as high. It would be better to offer what the script really wants
to know: which part of its lives a box still has, from 0 to 1.

**The transfer.** The number that it got in the last call, `self.last`. If the new one is
smaller, a rock has hit. That is no copy that could grow old. It says what the number *was*,
and that will always be true. How long it still has to shake is the script's own business,
and lives in `self`.

</details>

### Checkpoint 5: ask the program

- The two sentences under Acceptance. Then heal the box, and drag it while it hops.
- Set `#define PF_TEST_STAGE 8` in the test. Build and run it as in [Chapter 64, on page
  2](ScriptsOnManyNodes.md#the-supplied-test). It reads **your** `Hop.lua`, drags a box with it, and takes lives away. The last
  line should begin with `PASS: scripts, stage 8`.

---

## 6. What asking costs, and how old an answer is

Each of your boxes asks in every frame now, and `FindLives` goes through the list for each
of them. Is that slow? Measure it. In `SceneGraphDemo.h` goes a member below `m_lives`. In
`SceneGraphDemo.cpp`, with `<chrono>`, the second block takes the place of the line with
`m_animate`, in step 2 of `Update`:

```cpp
    float                         m_scriptMilliseconds = 0.0f;
```

```cpp
    const auto begin = std::chrono::steady_clock::now();
    if (m_animate) { m_scripts.Update(m_scene, input.deltaSeconds); }
    const float took = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - begin).count();
    m_scriptMilliseconds += 0.05f * (took - m_scriptMilliseconds);   // calm enough to read
```

In `DrawPanel`, the next block takes the place of two lines: "Add a box", and the
`ImGui::SameLine();` below it. The last line of this section goes into `DrawScripts`, below
the line with the KB:

```cpp
        int boxes = 0;
        if (ImGui::Button("Add a box")) { boxes = 1; }
        ImGui::SameLine();
        if (ImGui::Button("Add 1000 boxes")) { boxes = 1000; }
        for (; boxes > 0; --boxes) { m_lives.push_back({ .node = m_scene.HandleOf(AddBox()) }); }   // the storm's boxes get none
```

```cpp
    ImGui::Text("All scripts: %.3f ms", static_cast<double>(m_scriptMilliseconds));
```

### Checkpoint 6: a thousand boxes

Take a Release build for this one. In Debug every small step costs more. Start, and give the
ring `Hop.lua`. You need four numbers from the line "All scripts". Wait each time until it
is calm.

1. Write it down for the 16 boxes of the ring.
2. Change this line in `Hop.lua`, save, and write it down again:

   ```lua
       local left    = whole    -- for now: nobody is asked
   ```

3. Press **Add 1000 boxes** once, and write it down. (They stand inside each other. That
   does no harm here.)
4. Put the old line back, save, and write it down for the last time.

**Work it out:**

- How many entries does `FindLives` look at in one frame, for all scripts together, with 16
  boxes and with 1,016? There are about 64 times as many boxes. How many times more work is
  that?
- Who is slow: the way over the border, or your search?

<details>
<summary>Check your answers</summary>

The first box is found at once, and the last one after the whole list. So for n boxes it is
1 + 2 + ... + n, or n (n + 1) / 2. That makes 136, and then 516,636. 64 times the boxes are
3,800 times the search. The rest of the work grows only with the number of boxes.

With `local left = whole` nobody asks. So take that time away from the one with asking: what
is left is the price of all the asking. Divide it by the number of boxes, once for 16 and
once for 1,016. (With 16 boxes it is only a few thousandths of a millisecond, so your panel
can hardly show it. Take it as "nearly nothing".) The way over the border costs the same for
each box, however many there are. If a box costs far more in the long list, then it is the
search.

Your numbers belong to your computer. These come from a laptop, from a Release build, and
each is the best of 300 frames. (The panel shows an average, and that is higher: in the same
run 0.025 ms for the first number, and 1.86 for the second.)

| "All scripts" | 16 boxes | 1,016 boxes |
| --- | --- | --- |
| `Hop.lua` as it is | 0.017 ms | 1.31 ms |
| Nobody asks | 0.015 ms | 0.63 ms |

Without asking, 64 times the boxes take about 42 times the time. With asking it is 77 times.
All the asking costs 0.1 microseconds for a box when there are 16, and 0.7 when there are
1,016. The way over the border has not become longer. So most of it is the search.

But look at the size of it, too. Half a million comparisons take about half a millisecond,
and at 60 frames a second a frame lasts about 16 milliseconds. With the ring alone nobody
will ever notice.

</details>

<details>
<summary>How the search goes away</summary>

One entry for each *place* in the scene, so that the index of the handle leads there at
once. The handle in the entry says whether it still counts. This is `FindLives` then:

```cpp
SceneGraphDemo::Lives* SceneGraphDemo::FindLives(scene::NodeHandle node)
{
    if (node.index >= m_lives.size() || m_lives[node.index].node != node) { return nullptr; }
    return &m_lives[node.index];
}
```

Each entry is written at its index, after a `resize`. `ShowLives` has to pass over entries
whose node has ended, and `EndThings` need not take them off any more. Many engines keep the
parts of their nodes in such a way.

You need not build it. With a few dozen boxes nobody notices the search, and a plain list
can be counted. Chapter 66 counts it.

</details>

**And how old is an answer?** Start again, and save `height = 3`.

1. Pick Box 1, and give it `Perch.lua`. Then pick Box 3, and give it `Hop.lua`. Drag upwards
   in the picture, until you see the two boxes from the side. Look at the line where they
   touch.
2. Start again. First Box 3 gets `Hop.lua`, and then Box 1 gets `Perch.lua`.

**What is different, and why?** How far can the two boxes be from touching, at 60 frames a
second? (`self.time` moves by 3 in a second.)

<details>
<summary>Check your answer</summary>

Scripts run in the order in which they were given. In the first case Box 1 asks where Box 3
is, and *then* Box 3 moves. So the answer is one frame old when the picture is made. On the
way up the rider sinks into the box, and on the way down there is a gap. How large is it?
The box is fastest near the ground: 3 metres times 3 a second, so 9 metres a second. A frame
is a sixtieth of a second, and that makes at most 15 cm. In the second case Box 1 asks after
the move, and there is no gap.

This is the first case, on the way down:

![Box 1 rides on Box 3, seen from the side while both fall. Between them is a gap, and through it one sees the dark sky: the rider has asked where its seat is before the seat moved.](images/65-rider.png)

An answer is right at the moment when you ask. If the one who writes comes after you, it is
one frame old. `FlyRocks` lives with that, too: it reads the world matrices of the last
frame.

</details>

Save `height = 1.0` again, and go back to the Debug build. Only there do the validation
layer and Lua's own checks watch what you do, and Chapter 66 needs both.

### What to take along

For any value, in any engine:

1. **Who owns it?** One. Two may write it, if the later one builds on what it finds there.
2. **Who has a copy, and how is it renewed?** Always, when told, by comparing, or never.
   "Never" is right for what does not change.
3. **If nobody can say how, ask instead.** And know in which step the answer was true.
4. **Where does it live?** Where all its readers can reach it, and no further.

**When you come to Chapter 45:** there every setting of the *scene* gets one door,
`WriteSceneProperty`. Every panel goes through it, and it checks what comes in. What comes
out of a file is checked by the same rules, all at once. The lives are a rule of your game,
so they stay outside. But the idea fits them, too: one description of a value, and out of it
come the slider, the line in a file and the function for scripts. With ten such values you
will want that.

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| `attempt to perform arithmetic on a nil value (field 'up')` | The `self` is from before the save. **Begin again** (section 2) |
| The ring is uneven after your first good text | `height` was not 0 when you exchanged the text. Start again (section 2) |
| The boxes rise, and are out of sight in a few seconds | `self.up = up` is missing: every frame puts a part in, and none is taken out (section 2) |
| An assert in `SetMesh` when the first box ends | Nobody lets go of its entry in `m_lives` (section 4) |
| `attempt to call a nil value (global 'lives')` | The loop in `openBorder` is missing, or the name in `Offer` is another one (section 5) |
| The assert "Lua is open already" | `Offer` is called after `Open`. It belongs into the constructor (section 5) |

---

## Exit check

- [ ] A hopping box can be dragged in all three directions, and stays there.
- [ ] Orange, yellow, gone. The slider changes the color and the hop at once.
- [ ] The test passes at stage 8.
- [ ] `ScriptHost.cpp` does not contain the word "lives".
- [ ] You can name a copy in your program that nobody renews, and say why that is right.

## Sources

- [Lua 5.5 Reference Manual](https://www.lua.org/manual/5.5/): section 4.2 on C functions that carry values, and `lua_pushcclosure`.
- The rest is your own program: `Scene.cpp`, `ScenePanels.cpp`, `SceneRenderer.cpp` and
  `SceneGraphDemo.cpp`.

Next on the side route: [66 — Cleaning Up](66-Cleaning-Up.md). It begins with the ring that climbs.
