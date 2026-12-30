# 64 — A Script Moves A Node, page 2: scripts on many nodes

**Chapter 64's pages:** [1. Sections 1 to 4 — One script](64-A-Script-Moves-A-Node.md) · **2. Sections 5 to 7 —
Scripts on many nodes**.

On page 1 one text turned one planet. Now any node can have a script, and many nodes can
have the same one. What do sixteen boxes share, and what has each for itself? What may a
script use up? And what does it do when a node that it knows is gone?

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 5, end of section 5 | Files, scripts, and what belongs to which | Sixteen boxes that hop |
| 6, end of section 6 | Three limits | What three small texts do to your program, before and after |
| 7, end of section 7 | Three small functions | What a box does when the one below it is gone |

**Prerequisites:**

- [Page 1](64-A-Script-Moves-A-Node.md), whole. Keep its drawing of the stack beside you.
- Chapter 63: [who keeps a number](63-Things-That-End.md#who-keeps-a-number) (section 2), and [the supplied test](63-Things-That-End.md#the-supplied-test), which shows
  how a test is built.

## Where this page's code goes

| File | What sections 5 to 7 do there |
| --- | --- |
| `Scripting/ScriptHost.h`, `.cpp` | All sections |
| `Scene/Scene.h` | Section 5: one line |
| `Demos/SceneGraph/SceneGraphDemo.h`, `.cpp` | Section 5: who gets which file, and the panel. Section 6: two lines there |
| `Assets/Scripts/` | `Planet.lua` and `Moon.lua`, then `Hop.lua` (section 5), then `Perch.lua` (section 7) |
| `premake5.lua`, `Tests/TutorialHarness/ScriptTests.cpp` | Section 5: the supplied test. Sections 6 and 7 raise its stage |

---

## 5. A file, a script, a self

Two things were not right yet on page 1. Let the planet turn, take the last `)` away, and
save: it stops, although the text before was fine. Repair it. Then delete everything in the
file, and save. **What turns the planet now?**

<details>
<summary>Check your answer</summary>

The old `update`. An empty text has no mistake, so it is loaded, and it defines nothing.
Under the name `update` Lua still has the function from the text before, and C++ asks only
for the name.

</details>

All names that a script sets go into one big table, and every file would share it. With a
second file, its `update` would take the place of the first one. So a file needs two things:
**names of its own**, and C++ has to keep **the function itself** and not its name.

### Names of its own

A text that has been loaded is a function. For every name that is not `local`, it looks into
one table, and it carries that table with it. Normally that is the big one. You can give it
a fresh one instead. (What a function carries with it are its **upvalues**, and this is the
first.)

But then the file would not find `turn` and `math` any more. So the fresh table gets a
**metatable**, a second table that says what happens in special cases. Under `__index`
stands where to look for a name that the first table does not have.

### The function itself

C++ cannot hold a Lua function. But it can leave it in Lua and keep a number for it:

| Call | What it does |
| --- | --- |
| `luaL_ref(L, LUA_REGISTRYINDEX)` | Takes the top value, puts it into the **registry**, and gives you a number for it. The registry is a table inside Lua for C and C++. Scripts do not see it (once section 6 has taken Lua's debugger away) |
| `lua_rawgeti(L, LUA_REGISTRYINDEX, number)` | Puts that value back on top |
| `luaL_unref(L, LUA_REGISTRYINDEX, number)` | You do not need it any more. The number is used again for something else |

As long as the number is taken, the collector leaves the function alone, and with it the
names that it carries.

These you need for tables. `at` is a place, from the bottom or from the top, and it is
counted before the call takes anything:

| Call | Takes from the top | Leaves there | What it does |
| --- | --- | --- | --- |
| `lua_newtable(L)` | nothing | a new table | |
| `lua_getfield(L, at, "x")` | nothing | a value | Reads `x` in the table at that place |
| `lua_setfield(L, at, "x")` | a value | nothing | Writes it as `x` into the table at that place |
| `lua_rawset(L, at)` | a value, and the name below it | nothing | Writes it, too, but asks no metatable |
| `luaL_setmetatable(L, "t")` | nothing | nothing | The table on top gets the metatable called `t` |
| `lua_pushvalue(L, at)` | nothing | what lies at that place, once more | |
| `lua_setupvalue(L, at, 1)` | a value | nothing | It becomes the first upvalue of the function at that place |

In `ScriptHost.h`, at the top of the namespace, and in place of `ScriptFile`:

```cpp
inline constexpr int NO_REFERENCE = -2;   // what Lua calls LUA_NOREF
```

```cpp
// A text file. All nodes that have it share its functions and its names.
struct ScriptFile
{
    std::string                     name;                    // "Hop.lua"
    std::string                     error;                   // why the text on the disk is not the one that runs
    int                             update = NO_REFERENCE;   // Lua's number for its function. NO_REFERENCE: nothing of it runs
    std::filesystem::file_time_type seen{};                  // the file's time at the last look
    std::filesystem::file_time_type tried{};                 // and of the text that was read last
};
```

In `ScriptHost.cpp`, below `NODE` and below the constants:

```cpp
static constexpr const char* NAMES = "pf.names";   // what the tables of names of all files have in common
```

```cpp
static_assert(pf::scripting::NO_REFERENCE == LUA_NOREF);
```

`openBorder` makes the metatable for all files, once:

```cpp
static int openBorder(lua_State* L)
{
    luaL_openlibs(L);              // for now: everything that Lua has
    luaL_newmetatable(L, NODE);

    luaL_newmetatable(L, NAMES);
    lua_pushglobaltable(L);
    luaL_setfuncs(L, OURS, 0);     // for now: our functions beside it
    lua_setfield(L, -2, "__index");        // what a file does not have itself is looked up here
    return 0;
}
```

`runFile` takes the place of `runText`. It gets the text and gives a number back. Both are
in a small struct, and only its address goes through Lua. `lua_pushlightuserdata` puts a
plain address on the stack, and `lua_touserdata` reads it again. What lies there does not
belong to Lua. **Before you read it:** why does the struct lie in C++, in the function that
calls, and not in `runFile`?

<details>
<summary>Check your answer</summary>

Nearly every line in `runFile` can raise an error, and the jump would pass over a
`std::string` in there. It ends in `lua_pcall`, and never gets to the caller. So the strings
are safe there. (Section 3.)

There is a second gain. On page 1 `Load` gave Lua two texts *before* `lua_pcall`. That asks
for memory, and an error there would have been a `PANIC`. Two addresses need none. From now
on nothing in front of the net can fail.

</details>

```cpp
// Lies in the caller's frame, outside of Lua, so its strings are safe there.
struct FileJob
{
    const std::string& text;
    const std::string& chunk;    // "@Hop.lua": with the @, Lua takes it for a file's name
    int                update = LUA_NOREF;
};

static int runFile(lua_State* L)   // 1: the FileJob
{
    FileJob& job = *static_cast<FileJob*>(lua_touserdata(L, 1));
    // "t": only text. Lua does not check compiled code, and a broken one can crash it.
    if (luaL_loadbufferx(L, job.text.data(), job.text.size(), job.chunk.c_str(), "t") != LUA_OK) { return lua_error(L); }

    lua_newtable(L);             // now 2 is the file, as a function, and 3 its names
    luaL_setmetatable(L, NAMES);
    lua_pushvalue(L, 3);
    lua_setupvalue(L, 2, 1);     // a file's first upvalue: where it looks up every name that is not local
    lua_pushvalue(L, 2);
    lua_call(L, 0, 0);           // once from top to bottom. That only defines

    if (lua_getfield(L, 3, "update") != LUA_TFUNCTION)
    {
        return luaL_error(L, "%s: there is no function update", job.chunk.c_str() + 1);   // + 1: without the @
    }
    job.update = luaL_ref(L, LUA_REGISTRYINDEX);   // takes the top value and gives a number
    return 0;
}
```

`Load` calls it, and exchanges the numbers only when all went well. `Update` calls by the
number. It is for now, because there is still only one file:

```cpp
void ScriptHost::Load(const std::string& text)
{
    ScriptFile&       file  = m_file;   // for now there is one
    const std::string chunk = "@" + file.name;
    FileJob           job{ .text = text, .chunk = chunk };
    lua_pushcfunction(m_state, runFile);
    lua_pushlightuserdata(m_state, &job);
    if (Call(1, file.error) == LUA_OK)
    {
        std::swap(file.update, job.update);   // only now. Until here the old function was untouched
        file.error.clear();
    }
    luaL_unref(m_state, LUA_REGISTRYINDEX, job.update);   // the old one, or what a failed load has left
}
```

```cpp
void ScriptHost::Update(scene::Scene& scene, float deltaSeconds)
{
    if (m_file.update == NO_REFERENCE) { return; }
    sceneSlot(m_state) = &scene;
    lua_rawgeti(m_state, LUA_REGISTRYINDEX, m_file.update);
    lua_pushnumber(m_state, deltaSeconds);
    if (Call(1, m_file.error) != LUA_OK)   // for now: what has failed is given back, and does not run again
    {
        luaL_unref(m_state, LUA_REGISTRYINDEX, std::exchange(m_file.update, NO_REFERENCE));
    }
    sceneSlot(m_state) = nullptr;
}
```

Put the text of `Planet.lua` back first. Then build, run, and do both things again. Without
the parenthesis the planet turns on, by the old text, and the panel says what is wrong with
the new one. And an empty file is refused: `Planet.lua: there is no function update`. (A
wrong name such as `trun` still stops the planet. Lua finds it only when it runs the line,
and by then the old function is gone.)

### One file on one node

`Planet.lua` says which node it turns. For sixteen boxes you would need sixteen files. So a
file should not name its node. From now on a **script** is one file on one node, and the
file gets to know its node when it is called.

**Work it out:** sixteen boxes have the file `Hop.lua`. What does C++ have to remember once,
for the file? And what sixteen times, once for each box?

<details>
<summary>Check your answer</summary>

Once: the name, the times, the number of its function, and what is wrong with its text.

Sixteen times: which node, which file, and an error of its own. If one box fails, the others
should go on. And each gets a table of its own in Lua, for whatever its script wants to put
there. It is called `self`, by custom. C++ keeps a number for it.

</details>

`Planet.lua` is this now, and it stays. `Moon.lua` is the same with 1.60:

```lua
-- Planet.lua: turns its node about its own upright axis
speed = 0.35                     -- radians in a second

function update(self, dt)
    turn(self.node, speed * dt)
end
```

`self.node` is the node. `speed` belongs to the file, and the two files can use the same
name without harm.

In `Scene.h`, two handles can be compared now, as the last line in `NodeHandle`:

```cpp
    bool operator==(const NodeHandle&) const = default;   // Chapter 64: the same place and the same number, the same node
```

In `ScriptHost.h`, with `<cstdint>`, `<string_view>` and `<vector>`: the struct goes below
`ScriptFile`. The public functions stand below `Open`, in place of the old ones, and all
that is private is new:

```cpp
// The component: one file on one node.
struct Script
{
    scene::NodeHandle node;
    uint32_t          file = 0;              // in ScriptHost::Files
    int               self = NO_REFERENCE;   // Lua's number for its own table; made before the first call
    std::string       error;                 // not empty: it stands still until this is cleared
};
```

```cpp
    void Attach(scene::NodeHandle node, std::string_view file);              // also before Open. Twice the same: once
    void LookAtFiles(float deltaSeconds);                   // once per frame; really looks at the first call, then every 0.25 s
    void Update(scene::Scene& scene, float deltaSeconds);   // calls every script that can run, in the order of Attach
    void RemoveEnded(const scene::Scene& scene);            // right after Scene::RemoveRequested

    const std::vector<ScriptFile>& Files() const { return m_files; }
    const std::vector<Script>&     Scripts() const { return m_scripts; }
    int                            LeftOnStack() const;     // 0, or somebody forgot to tidy up
```

```cpp
    int  Call(int arguments, std::string& error);           // the only way into Lua. Returns Lua's status
    int  CallWithSelf(Script& script, int function, float seconds);
    int  Begin(Script& script);
    void Load(uint32_t index, const std::string& text);

    std::filesystem::path   m_folder;
    lua_State*              m_state = nullptr;
    std::vector<ScriptFile> m_files;
    std::vector<Script>     m_scripts;
    float                   m_untilLook = 0.0f;   // seconds
```

A script names its file by a place in `m_files`. No file ever leaves that list, so the place
is a good name.

These three make a `self`, and call with it. `makeSelf` goes below `runFile`, the other two
below `Call`:

```cpp
static int makeSelf(lua_State* L)   // 1: the Script
{
    pf::scripting::Script& script = *static_cast<pf::scripting::Script*>(lua_touserdata(L, 1));
    lua_newtable(L);
    pushNode(L, script.node);
    lua_setfield(L, -2, "node");
    script.self = luaL_ref(L, LUA_REGISTRYINDEX);   // as long as this number is kept, the collector leaves the table alone
    return 0;
}
```

```cpp
int ScriptHost::CallWithSelf(Script& script, int function, float seconds)
{
    lua_rawgeti(m_state, LUA_REGISTRYINDEX, function);
    lua_rawgeti(m_state, LUA_REGISTRYINDEX, script.self);
    lua_pushnumber(m_state, seconds);
    return Call(2, script.error);
}

int ScriptHost::Begin(Script& script)
{
    lua_pushcfunction(m_state, makeSelf);
    lua_pushlightuserdata(m_state, &script);
    return Call(1, script.error);
}
```

`LookAtFiles` goes over all files now, and `Load` is told which one. After a good load,
every script of this file that has stopped may try again:

```cpp
void ScriptHost::LookAtFiles(float deltaSeconds)
{
    m_untilLook -= deltaSeconds;
    if (m_untilLook > 0.0f) { return; }
    m_untilLook = 0.25f;
    for (uint32_t index = 0; index < m_files.size(); ++index)
    {
        std::string text;
        if (readIfSaved(m_folder / m_files[index].name, m_files[index], text)) { Load(index, text); }
    }
}

void ScriptHost::Load(uint32_t index, const std::string& text)
{
    ScriptFile&       file  = m_files[index];
    const std::string chunk = "@" + file.name;
    FileJob           job{ .text = text, .chunk = chunk };
    lua_pushcfunction(m_state, runFile);
    lua_pushlightuserdata(m_state, &job);
    if (Call(1, file.error) == LUA_OK)
    {
        std::swap(file.update, job.update);   // only now. Until here the old function was untouched
        file.error.clear();
        for (Script& script : m_scripts)
        {
            if (script.file == index) { script.error.clear(); }   // whoever has stopped tries again
        }
    }
    luaL_unref(m_state, LUA_REGISTRYINDEX, job.update);   // the old one, or what a failed load has left
}
```

**Write it:** the other three.

- `Attach` puts a script on a node. The file may be new, or known already. The same file
  twice on the same node counts once. It may come before `Open`, so it must not touch Lua.
- `Update` goes over the scripts in their order. A script with an error rests, and so does
  one whose file has nothing that runs. One without a `self` gets it first. If one fails,
  the next one runs all the same.
- `RemoveEnded` takes those off the list whose node has ended. What else has to be given back?

<details>
<summary>One way to write it</summary>

```cpp
void ScriptHost::Attach(scene::NodeHandle node, std::string_view file)
{
    uint32_t index = 0;
    while (index < m_files.size() && m_files[index].name != file) { ++index; }
    if (index == m_files.size()) { m_files.push_back({ .name = std::string(file) }); }
    for (const Script& script : m_scripts)
    {
        if (script.node == node && script.file == index) { return; }
    }
    m_scripts.push_back({ .node = node, .file = index });
}

void ScriptHost::Update(scene::Scene& scene, float deltaSeconds)
{
    sceneSlot(m_state) = &scene;
    for (Script& script : m_scripts)
    {
        const ScriptFile& file = m_files[script.file];
        if (file.update == NO_REFERENCE || !script.error.empty()) { continue; }

        int status = LUA_OK;
        if (script.self == NO_REFERENCE) { status = Begin(script); }
        if (status == LUA_OK)            { CallWithSelf(script, file.update, deltaSeconds); }
    }
    sceneSlot(m_state) = nullptr;
}

void ScriptHost::RemoveEnded(const scene::Scene& scene)
{
    std::erase_if(m_scripts, [&](const Script& script) {
        if (scene.Find(script.node) != scene::INVALID_NODE) { return false; }
        luaL_unref(m_state, LUA_REGISTRYINDEX, script.self);   // the collector takes the table when it likes
        return true;
    });
}
```

The number of `self`. Without that, Lua would keep the table for ever.

</details>

Now the demo. In `BuildScene` two lines go directly below `m_scene.SetMesh(moon, moonMesh);`,
where page 1 took two out. In `EndThings`, one line goes directly below `RemoveRequested`: the
scripts are told, as the panels are.

```cpp
    m_scripts.Attach(m_scene.HandleOf(planetOrbit), "Planet.lua");   // Chapter 64: they turn, and no C++ line does it
    m_scripts.Attach(m_scene.HandleOf(moonOrbit), "Moon.lua");
```

```cpp
    m_scripts.RemoveEnded(m_scene);   // Chapter 64: a script ends with its node
```

`DrawScripts` shows one line for each file, with the first of its mistakes. Copy it:

```cpp
void SceneGraphDemo::DrawScripts()
{
    const auto red = [](const std::string& text) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
        ImGui::TextWrapped("%s", text.c_str());
        ImGui::PopStyleColor();
    };
    ImGui::SeparatorText("Scripts");
    ImGui::Text("Left on the stack: %d", m_scripts.LeftOnStack());
    for (uint32_t index = 0; index < m_scripts.Files().size(); ++index)
    {
        const scripting::ScriptFile& file    = m_scripts.Files()[index];
        const scripting::Script*     first   = nullptr;   // of those with an error
        int                          running = 0;
        int                          stopped = 0;
        for (const scripting::Script& script : m_scripts.Scripts())
        {
            if (script.file != index) { continue; }
            if (first == nullptr && !script.error.empty()) { first = &script; }
            const bool runs = file.update != scripting::NO_REFERENCE && script.error.empty();
            if (runs) { ++running; } else { ++stopped; }
        }
        ImGui::Text("%s: %d running, %d stopped", file.name.c_str(), running, stopped);
        if (!file.error.empty()) { red(file.error); }
        if (first != nullptr)    { red(m_scene.GetNode(m_scene.Find(first->node)).name + ": " + first->error); }
    }
}
```

Build and run. Planet and moon are as slow as they were in C++. Write `trun` into
`Planet.lua`, and save. The planet stands still, the panel names the node, the file and the
line, and the moon goes on. Repair it, and save.

### Once, at the beginning

A box that hops has to know where the ground is. Its script should ask for that once, before
its first `update`. So a file may have a second function, `start(self)`. In `ScriptFile`, in
place of `update`:

```cpp
    int                             start  = NO_REFERENCE;   // Lua's numbers for its functions. -1: it has no start
    int                             update = NO_REFERENCE;   // NO_REFERENCE: nothing of it runs
```

In `FileJob`, above `update`:

```cpp
    int                start  = LUA_NOREF;
```

At the end of `runFile`, `update` lies on top. Now `lua_getfield(L, 3, "start")` puts
`start` there. **Write it:** this line, and the two with `luaL_ref`, in place of the one
that is there. Which of the two comes first? What would happen in the other order?

<details>
<summary>Check your answer</summary>

```cpp
    lua_getfield(L, 3, "start");
    job.start  = luaL_ref(L, LUA_REGISTRYINDEX);   // takes the top value and gives a number. For nil: LUA_REFNIL
    job.update = luaL_ref(L, LUA_REGISTRYINDEX);
```

`luaL_ref` takes what lies on top, and that is `start`. In the other order the two change
places: `start` runs in every frame, and `update` once.

</details>

**Write it:** `Load` has to exchange both. Which two lines are new?

<details>
<summary>Check your lines</summary>

Each goes above its twin for `update`:

```cpp
        std::swap(file.start, job.start);
```

```cpp
    luaL_unref(m_state, LUA_REGISTRYINDEX, job.start);
```

</details>

**Work it out:** `start` fails in its second line. Its `self` has been made already, and C++
has a number for it. Then somebody repairs the file and saves it. What happens to this
script, if you do nothing about its `self`?

<details>
<summary>Check your answer</summary>

It has a `self`, so `Update` does not call `Begin` again. `start` never runs to its end, and
`update` finds a `self` that is half made. So this `self` has to go at once.

</details>

`Begin` gets the file, and calls `start` when there is one. In the header its declaration
changes, and one is new. (`EndSelf` follows below.)

```cpp
    int  Begin(Script& script, const ScriptFile& file);
    void EndSelf(Script& script);
```

```cpp
int ScriptHost::Begin(Script& script, const ScriptFile& file)
{
    lua_pushcfunction(m_state, makeSelf);
    lua_pushlightuserdata(m_state, &script);
    int status = Call(1, script.error);
    if (status == LUA_OK && file.start != LUA_REFNIL) { status = CallWithSelf(script, file.start, 0.0f); }
    if (status != LUA_OK) { EndSelf(script); }   // half made: the next try begins with a new one
    return status;
}
```

In `Update`, its call:

```cpp
        if (script.self == NO_REFERENCE) { status = Begin(script, file); }
```

A save does not call `start` again. Mostly that is what you want. But a new text may set
something in `start` that an old `self` does not have. So there is a way to begin again,
public, below `RemoveEnded`:

```cpp
    void BeginAgain();                                      // every script gets a new self, and start is called again
```

```cpp
void ScriptHost::EndSelf(Script& script)   // a number that was given back is used again, as a node's place is: forget it at once
{
    luaL_unref(m_state, LUA_REGISTRYINDEX, std::exchange(script.self, NO_REFERENCE));
}

void ScriptHost::BeginAgain()
{
    for (Script& script : m_scripts)
    {
        EndSelf(script);
        script.error.clear();
    }
}
```

One more mistake can be caught. In Lua a new name needs no declaration. Whoever writes
`x = 5` in `update` and forgets the `local` makes a name for the whole file, and sixteen
boxes write into one `x`. So a name may only be new while the file itself is read. `newName`
goes above `OURS`, and in `openBorder` two lines above `return 0;`. Under `__newindex`
stands who is asked when a name is new:

```cpp
// A name that is new to a file. While the file itself runs, it becomes one of its names. Later it is a forgotten `local`,
// or a wrong letter. (Lua keeps no nil: after `x = nil` at the top, x is still new. Write `x = false`.)
static int newName(lua_State* L)   // 1: the file's names, 2: the name, 3: the value
{
    const char* name = luaL_checkstring(L, 2);
    if (sceneSlot(L) != nullptr) { return luaL_error(L, "there is no '%s' in this file: write local, or self.%s", name, name); }
    lua_rawset(L, 1);
    return 0;
}
```

```cpp
    lua_pushcfunction(L, newName);
    lua_setfield(L, -2, "__newindex");
```

The panel gets two buttons, at the end of `DrawScripts`. And every new box shall hop, so
`AddBox` gets a line above its `return`:

```cpp
    if (ImGui::Button("Begin again")) { m_scripts.BeginAgain(); }

    if (m_editor.selected == scene::INVALID_NODE) { return; }
    const auto give = [&](const char* file) {   // to the picked node, or, if it shows nothing itself, to those directly below it that do
        const scene::Node& picked = m_scene.GetNode(m_editor.selected);
        if (picked.mesh != scene::NO_COMPONENT) { m_scripts.Attach(m_scene.HandleOf(m_editor.selected), file); return; }
        for (const scene::NodeIndex child : picked.children)
        {
            if (m_scene.GetNode(child).mesh != scene::NO_COMPONENT) { m_scripts.Attach(m_scene.HandleOf(child), file); }
        }
    };
    if (ImGui::Button("Give it Hop.lua")) { give("Hop.lua"); }
```

```cpp
    m_scripts.Attach(m_scene.HandleOf(box), "Hop.lua");   // Chapter 64
```

Now `Hop.lua`. Type it as it is:

```lua
height = 1.0
time   = 0

function start(self)
    local x, y, z = position(self.node)
    self.ground = y
end

function update(self, dt)
    time = time + 3 * dt
    local x, _, z = position(self.node)
    moveto(self.node, x, self.ground + height * math.abs(math.sin(time)), z)
end
```

`math.abs` makes hops out of a sine. It moves by 3 radians a second, and a hop is π long, so
there should be about one in a second.

Build and run. Pick **Boxes** in the tree, and press **Give it Hop.lua**. **Is that one hop
in a second?**

<a id="ch64-self"></a>

### Attempt CH64-self: what belongs to the file, what to the node?

The C++ is right. Repair `Hop.lua`, while the program runs.

- First find out how much too fast the boxes are. Follow `time` through one frame, for all
  sixteen of them. Then let each box hop about once in a second.
- The ring should make a wave: each box begins somewhere else in its hop. Its own place can
  tell it where. `math.atan(z, x)` is the angle at which it stands in the ring.
- `height` can stay where it is. Why?
- After your save a red line comes, though nothing is wrong with your text. **Who has not
  been called again?** Do something about it.

**Acceptance:** a wave goes round the ring. Then change `height` to 3, and save. All of them
hop higher at once, and it is still a wave.

**Transfer:** one box should hop twice as high as the others. Where would that number live,
and who writes it? What happens to it when you save?

<details>
<summary>Hint 1: count the calls</summary>

How often is `update` called in one frame? How many `time` are there?

</details>

<details>
<summary>Hint 2: two places</summary>

What stands at the top of a file is there once. What stands in `self` is there once for each node.

</details>

<details>
<summary>Hint 3: where it begins</summary>

`start` sets it, and `update` adds to it. All that you need for the angle is in `start` already.

</details>

<details>
<summary>Worked solution: <code>Hop.lua</code></summary>

In every frame sixteen scripts add `3 * dt` to one and the same number. So it runs sixteen
times too fast: 48 radians a second, or about 15 hops. Each box looks at it a moment after
the one before, so neighbours are nearly at the same height. From the first to the last it
is about a quarter of a hop, at 60 frames a second.

```lua
-- Hop.lua: its node hops
height = 1.0                     -- metres, for all nodes that have this file

function start(self)
    local x, y, z = position(self.node)
    self.ground = y
    self.time   = math.atan(z, x)    -- in radians, half a round is one hop. Each begins elsewhere: a wave
end

function update(self, dt)
    self.time = self.time + 3 * dt
    local x, _, z = position(self.node)
    moveto(self.node, x, self.ground + height * math.abs(math.sin(self.time)), z)
end
```

`time` belongs to the node, so it goes into `self`. `height` is the same for all, and stands
there once.

A save gives the file new functions and new names. It touches no `self`, and it does not
call `start`. So after your repair all sixteen stop: `attempt to perform arithmetic on a nil
value (field 'time')`. Their `self` is from the old `start`, and has no `time`. Press
**Begin again**. (The ring may stand uneven after that. Checkpoint 5 asks why.)

With `height` that is what you want. Every box goes on at its own `time`, and the wave stays
a wave. With `height = 3` it looks like this:

![The Scene graph demo with height = 3 in Hop.lua. Sixteen red boxes stand in a ring round the golden sun, each at another height: a wave with two crests. The panel says that Hop.lua has 16 running and 0 stopped.](images/64-wave.png)

So this is who keeps what, after a new start of the program. (`{9, 0}` is a handle: place
and generation.)

![One file and three of its sixteen scripts. Above, once for the file: its entry in m_files keeps the numbers 8 and 9. Under them Lua’s registry keeps the functions start and update, among the file’s names beside height = 1.0. A good save replaces all of this. Below, once for each node: three entries of m_scripts keep a handle and the numbers 10, 11 and 12. Under each, the registry keeps a table self, with node, ground and time. Its node is the handle of Box 1, Box 2 or Box 3. A save leaves all of this alone.](images/one-file-many-scripts.svg)

**The transfer.** In `self`, and `start` writes it: `self.height = height`, and twice that
for the one box. But then it is a copy, and a save changes only `height`. Better keep the
factor in `self`, and let `update` read `height` each time.

</details>

### The supplied test

`Tests/TutorialHarness/ScriptTests.cpp` checks the host on the CPU, one stage for each
checkpoint from 5 on. In `premake5.lua`, directly under the line
`if _OPTIONS["tutorial-tests"] then`, add:

```lua
    -- Chapter 64: scripts on nodes, without a window, one stage per checkpoint from 5 on. A name with a star may match nothing:
    -- those files come with later checkpoints or chapters. Lua is linked once the host is there, so stage 0 builds before it.
    project "TutorialScriptTests"
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files {
            "Tests/TutorialHarness/ScriptTests.cpp",
            "Source/PillowFort/Scripting/ScriptHost*.cpp",           -- Checkpoint 2
            "Source/PillowFort/ErrorReporting/Log.cpp",
            "Source/PillowFort/Scene/Scene.cpp",
            "Source/PillowFort/Scene/Bounds.cpp",
            "Source/PillowFort/Scene/Transform.cpp",
            "Source/PillowFort/Scene/Camera.cpp",
            "Source/PillowFort/Scene/Tangents*.cpp",                 -- Chapter 15
            "Source/PillowFort/Scene/Light*.cpp"                     -- Chapter 16
        }
        externalincludedirs { "Vendor/Lua" }
        externalwarnings "Off"
        if #os.matchfiles("Source/PillowFort/Scripting/ScriptHost*.cpp") > 0 then links { "Lua" } end
        removelinks { "vulkan-1" }
```

Near the top of the test, set `#define PF_TEST_STAGE 5`. Then generate, build, and run it:

```powershell
.\GenerateProjects.bat --tutorial-tests
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Debug /p:Platform=x64 /t:TutorialScriptTests
& .\Build\Artifacts\Debug\TutorialScriptTests\TutorialScriptTests.exe
```

A line with `FAIL:` says what was asked, what was expected, and what came. The last line
should begin with `PASS: scripts, stage 5`.

### Checkpoint 5: a wave

- The test, at stage 5.
- Give the ring `Hop.lua`, and press **Add a box** five times. Who has told the new boxes to hop?
- Write `if self.ground > 3 then high = true end` as the last line in `update`, and save.
  What does the panel say? How many stop, and what do the others do? Take it out again.
- Press **Begin again** a few times, while the ring hops. **What happens to the boxes, and why?**

<details>
<summary>Check your answers</summary>

`AddBox` has: it attaches the file to every new box.

`there is no 'high' in this file: write local, or self.high`. The five new boxes stand at 2,
3, 4, 5 and 6 metres. The three above 3 have stopped in the middle of a hop, and the 18
others go on.

The ring climbs. `start` asks for the place once more, and at that moment most boxes are in
the air. That is their new ground. `self.ground` is a **copy** of something that belongs to
the scene, and it was made at the wrong time. [Chapter 65](65-Who-Owns-It-Who-Copies-It.md) is about copies.

</details>

---

## 6. What a script may use up

Try three small texts in `Planet.lua`, one after the other. Lua finds no mistake in them.
Read all three first, and **predict**. (Put the good text back before you start the program
again, or it happens at once. And do not leave the third one running for long.)

```lua
function update(self, dt) os.exit() end
```

```lua
function update(self, dt) while true do end end
```

```lua
list = {}
function update(self, dt) for i = 1, 1000 do list[#list + 1] = { i } end end
```

<details>
<summary>What you see, and why</summary>

1. The window closes. `os` is a part of Lua's own library, and `openBorder` has opened all
   of it. `os.exit` is C's `exit`.
2. The window hangs. `update` never comes back. You have to end the program from outside.
3. You see nothing at all. In every frame a thousand small tables come on a list, until your
   computer has no memory left.

</details>

Lua reports errors, and these three are none. So you need three limits: which names there
are, how many steps a call may take, and how much memory there is. Begin with the third. You
cannot even see it yet.

### Every byte goes through you

`luaL_newstate` takes its memory from C. `lua_newstate` asks you instead: you give it a
function, and Lua calls that for every byte. (Vulkan has the same for the driver's memory on
the CPU: the last parameter but one of many calls, `pAllocator`, where you have always
written `nullptr`.)

```cpp
static void* allocate(void* user, void* block, std::size_t oldSize, std::size_t newSize)
```

**Write it,** and count. In `ScriptHost.h` goes a struct above `ScriptFile`, and `<cstddef>`:

```cpp
// All that Lua has asked for and not given back.
struct ScriptMemory
{
    std::size_t bytes   = 0;
    std::size_t ceiling = 8 * 1024 * 1024;
};
```

- `user` is a pointer of yours. It will be the address of a `ScriptMemory`.
- If `newSize` is 0, Lua gives the block back, and wants `nullptr`. Else it wants a block of
  the new size with the old content, as `std::realloc` makes it. If there is no memory, it
  wants `nullptr`, and the old block stays as it was.
- Be careful with a new block: `block` is `nullptr`, and then `oldSize` is *not* a size. Lua
  says there what it needs the block for.
- `bytes` is what Lua has at this moment. Leave `ceiling` alone for now.

<details>
<summary>One way to write it</summary>

```cpp
// Lua asks here for every byte, and gives it back here.
static void* allocate(void* user, void* block, std::size_t oldSize, std::size_t newSize)
{
    pf::scripting::ScriptMemory& memory = *static_cast<pf::scripting::ScriptMemory*>(user);
    if (block == nullptr) { oldSize = 0; }   // for a new block Lua says here what it is for, and not a size
    if (newSize == 0)
    {
        std::free(block);
        memory.bytes -= oldSize;
        return nullptr;
    }
    const std::size_t after = memory.bytes - oldSize + newSize;
    void* moved = std::realloc(block, newSize);
    if (moved != nullptr) { memory.bytes = after; }
    return moved;
}
```

It goes to file scope, below the constants, with `<cstdlib>`.

</details>

`Open` calls the other function now. (The third value is another number at every start. Lua
mixes it into the hashes of its texts.) The class gets a member above `m_state`, and a
function below `Scripts`. The destructor gets a new last line, a check that every byte has
come back, with `<cassert>`:

```cpp
    m_state  = lua_newstate(allocate, &m_memory, luaL_makeseed(nullptr));
```

```cpp
    ScriptMemory m_memory;
```

```cpp
    std::size_t                    Bytes() const { return m_memory.bytes; }
```

```cpp
    assert(m_memory.bytes == 0 && "Lua has not given everything back");
```

From now on Lua keeps an address inside your `ScriptHost`, one more reason why it cannot be
copied. In `DrawScripts`, the line with the stack becomes the first of these. The second
goes to the very end. You need it in section 7:

```cpp
    ImGui::Text("Lua: %.1f KB, left on the stack: %d", static_cast<double>(m_scripts.Bytes()) / 1024.0, m_scripts.LeftOnStack());
```

```cpp
    if (ImGui::Button("Give it Perch.lua")) { give("Perch.lua"); }
```

Build and run. With the good scripts the number stands still: none of them makes anything
new in a frame. Then save the text with the list, watch the number for some seconds, and
save the good text again. Does it come back?

<details>
<summary>Check your answer</summary>

With the good text it stops climbing, but it stays up there. The old names have gone with
the old function, and `list` with them. Nobody can reach it any more, but it still lies
there. Lua's collector works only when somebody asks for memory, and the good scripts never
do.

</details>

> **Memory:** so far your code has said when a thing ends: a destructor, a `free`, or
> Chapter 63's queue when no frame reads it any more. A **garbage collector** asks something
> else: can anybody still reach it? If not, it goes, at a time that nobody has named.

<a id="ch64-ceiling"></a>

### Attempt CH64-ceiling: enough is enough

All scripts together may have 8 MB, `memory.ceiling`.

- One line in `allocate` refuses what goes above it. A block that gets smaller is never
  refused. When Lua gets `nullptr`, it collects its garbage, and asks once more. If that
  fails, too, the call ends with `LUA_ERRMEM`, and its text is `not enough memory`, without
  a file and a line.
- Build with this line alone, and save the text with the list. The script stops. Now look at
  the KB. What happens to the next script that needs a little memory? And to the good text,
  when you save it?
- So write `void LetGo(uint32_t index)`, which goes below `Load` in the header, and call it
  from `Update` when a call has ended with `LUA_ERRMEM`. Decide what has to go, so that the
  others can live. The error of the *file* should say what has happened, and that a save
  begins again.
- Afterwards ask the collector for one full round: `lua_gc(m_state, LUA_GCCOLLECT)`.

**Acceptance:** give the ring `Hop.lua` first. With the list in `Planet.lua`, one red line
comes soon, and not two. The KB fall. The moon and the ring go on. Save the good text, and
the planet turns again.

**Transfer:** `Planet.lua` fills the memory almost to the ceiling, and then stops asking.
Which script gets the error? What would you need, to find the right one?

<details>
<summary>Hint 1: where is the list?</summary>

It stands at the top of the file. So it is not in any `self`. Who keeps it alive?

</details>

<details>
<summary>Hint 2: along the chain</summary>

A number in C++ keeps a function. The function carries the file's names. One of the names is
the list.

</details>

<details>
<summary>Hint 3: a number once given back</summary>

`std::exchange(file.update, NO_REFERENCE)` gives you the number, and forgets it in the same
step. A number that you have given back belongs to somebody else soon. And it may be `self`
that has collected so much, so that goes as well, for each script of this file.

</details>

<details>
<summary>Worked solution: the ceiling, and <code>LetGo</code></summary>

In `allocate`, below `after`:

```cpp
    if (newSize > oldSize && after > memory.ceiling) { return nullptr; }   // Lua collects its garbage, and asks once more
```

Below `Update`:

```cpp
// Lua names no line when memory is out. All that this file and its scripts keep goes, or the next one would find none, either.
void ScriptHost::LetGo(uint32_t index)
{
    ScriptFile& file = m_files[index];
    file.error = file.name + ": no memory left. All that it kept is gone. Save it to begin again.";
    Log::error(file.error.c_str());   // Lua's own text names no file
    luaL_unref(m_state, LUA_REGISTRYINDEX, std::exchange(file.start, NO_REFERENCE));
    luaL_unref(m_state, LUA_REGISTRYINDEX, std::exchange(file.update, NO_REFERENCE));
    for (Script& script : m_scripts)
    {
        if (script.file != index) { continue; }
        EndSelf(script);
        script.error.clear();   // one event, one red line: the file's
    }
    lua_gc(m_state, LUA_GCCOLLECT);
}
```

And in `Update`, in place of the line that calls `CallWithSelf`:

```cpp
        if (status == LUA_OK)            { status = CallWithSelf(script, file.update, deltaSeconds); }
        if (status == LUA_ERRMEM)        { LetGo(script.file); }
```

Without `LetGo` the KB stay up. Every other script that needs memory stops, too, and even
the good text may not find enough. So the file gives up all it has: both functions, and
every `self`. The error of the script goes as well: one event, one red line. None of its
scripts runs until a save brings a new function. When a *load* finds no memory, nothing of
this happens, and the old text goes on.

**The transfer.** Whoever asks next, and that may be `Hop.lua`, which has done nothing
wrong. You would need a count for each file. You could keep one, because you know whom you
have called just now.

</details>

### A million steps

Lua can call a function of yours after a number of steps. A step is about as much as one
small operation. `stopLongCall` goes below `allocate`, and its constant below `NAMES`:

```cpp
static constexpr int STEPS_PER_CALL = 1'000'000;
```

```cpp
// Lua calls this after STEPS_PER_CALL steps. Level 0 is the script's own function: its line goes before the text.
static void stopLongCall(lua_State* L, lua_Debug*)
{
    luaL_where(L, 0);
    lua_pushstring(L, "a million steps, and no end");
    lua_concat(L, 2);
    lua_error(L);
}
```

It raises an error from outside, in the middle of whatever the script is doing. A function
that Lua calls in this way is a **hook**. The new first line of `Call` sets it:

```cpp
    lua_sethook(m_state, stopLongCall, LUA_MASKCOUNT, STEPS_PER_CALL);   // counts from 0 again
```

**Work it out:** once in `Open` would be enough to stop the loop. Why does it stand in
`Call`, and so before every single call?

<details>
<summary>Check your answer</summary>

Lua counts on from one call to the next. A hundred good scripts with a thousand steps each
would have used up the million after ten frames. The error would hit whoever is there at
that moment. So everybody gets a fresh million.

</details>

### What is on the table

`openBorder` has opened everything so far: files, processes, the debugger. You could take
away what is dangerous. Better turn it round, and hand out only what you have looked at.

**Work it out.** These are the 23 functions of Lua's base library. Which would you give to a
script? Think of the two limits that you have just built. Which of these functions could get
round them?

```text
assert   collectgarbage   dofile   error   getmetatable   ipairs   load   loadfile
next   pairs   pcall   print   rawequal   rawget   rawlen   rawset   select
setmetatable   tonumber   tostring   type   warn   xpcall
```

<details>
<summary>Check your answer</summary>

Eight are enough here: `assert`, `error`, `ipairs`, `pairs`, `print`, `tonumber`, `tostring`
and `type`.

- **`pcall` and `xpcall`** catch errors, yours too. If `f` never ends,
  `while true do pcall(f) end` would catch "a million steps" each time, and go on for ever.
- **`load`, `loadfile` and `dofile`** bring in new code, from a text or from the disk.
  `load` also takes compiled code, and Lua does not check that.
- **`getmetatable` and `setmetatable`** reach what holds this border together.
- **`rawset`** writes past `newName`.
- **`collectgarbage`** can switch the collector off, for everybody.
- No script here needs the others.

</details>

The list goes below `OURS`, and `math` stands in it as well:

```cpp
// A list of what is allowed: what a later Lua brings stays outside.
static constexpr const char* THEIRS[] = { "assert", "error", "ipairs", "pairs", "print", "tonumber", "tostring", "type", "math" };
```

**Draw it first.** In the last form of `openBorder` two metatables lie on the stack: at 1
the one for `NODE`, at 2 the one for `NAMES`. `luaL_newlib(L, OURS)` puts a new table on
top, with your functions in it. Then a loop goes over the list, with two calls for each
name: `lua_getglobal(L, name)` and `lua_setfield(L, -2, name)`. **What lies on the stack
between these two?** What would a `-3` do there? And after the loop,
`lua_setfield(L, -2, "__index")`: what goes where?

<details>
<summary>Check your drawing</summary>

| Place | From the top | Between the two calls |
| --- | --- | --- |
| 4 | `-1` | the function, for one `assert` |
| 3 | `-2` | the new table, with your functions |
| 2 | `-3` | the metatable for `NAMES` |
| 1 | `-4` | the metatable for `NODE` |

`lua_setfield` takes the function, and writes it into the table at `-2`. With `-3` it would
go into the metatable. No message comes, but no script would find `assert`.

After the loop the new table lies at `-1`, and the metatable at `-2`. So the table goes
under `__index` of `NAMES`: there every file looks for what it does not have.

</details>

But for two lines, this is the last form. Its first call opens the base library and `math`,
and nothing else:

```cpp
static int openBorder(lua_State* L)
{
    luaL_openselectedlibs(L, LUA_GLIBK | LUA_MATHLIBK, 0);

    luaL_newmetatable(L, NODE);

    luaL_newmetatable(L, NAMES);
    luaL_newlib(L, OURS);
    for (const char* name : THEIRS)
    {
        lua_getglobal(L, name);
        lua_setfield(L, -2, name);
    }
    lua_setfield(L, -2, "__index");        // what a file does not have itself is looked up here
    lua_pushcfunction(L, newName);
    lua_setfield(L, -2, "__newindex");
    return 0;
}
```

**Work it out:** all files share one `math`. What would `math.sin = nil` in one script do to
the others? How could you prevent it, with what you know from the names of a file?

<details>
<summary>Check your answer</summary>

`Hop.lua` stops, for `math.sin` is gone for everybody, until you start the program again.
You could give the scripts an empty table in its place. Its metatable has the real `math`
under `__index`, and under `__newindex` a function that raises an error. It is left out
here: nobody writes that line by accident.

</details>

The libraries `string` and `table` are missing on purpose. `string.find` with a bad pattern,
or `table.move` with a huge count, works inside C for a long time. No steps are counted
there.

### Checkpoint 6: three sentences

- Raise the test's stage to 6.
- Give the ring `Hop.lua`: after a new start no box of it has a script. Then the three texts
  from the beginning of this section, one after the other. What does the panel say each
  time, and what do the moon and the ring do? Is there a hitch with the second one?
- Close the window. The assert in the destructor stays silent: every byte has come back.

<details>
<summary>Check your answers</summary>

- `attempt to index a nil value (global 'os')`. There is no such name.
- `a million steps, and no end`, with the line. They take a moment, so one frame is longer
  than the others.
- `Planet.lua: no memory left. All that it kept is gone. Save it to begin again.` This hitch
  is the longest one: the collector gives about a hundred thousand small tables back at
  once.

The moon and the ring go on, all the time. This is after the second text:

![The ring in the middle of its wave, while one script has stopped. The panel says that Planet.lua has 0 running and 1 stopped, and below that in red: PlanetOrbit: Planet.lua:1: a million steps, and no end. Moon.lua has 1 running, and Hop.lua 16.](images/64-red-line.png)

</details>

**One thing has to be said.** This guards you against mistakes, and not against an enemy. A
script can still join texts until one of them has megabytes, and that takes long and is few
steps. For scripts of people whom you do not trust you need more.

---

## 7. A node that a script knows

`Perch.lua` puts its node on top of Box 3. Type it like this first:

```lua
-- Perch.lua: its node sits on Box 3
function start(self)
    self.seat = find("Box 3")
end

-- Both places are seen from a parent. It fits because the parents of all boxes stand at the origin.
function update(self)
    local x, y, z = position(self.seat)
    moveto(self.node, x, y + 1, z)
end
```

Pick **Box 4**, and press **Give it Perch.lua**. It jumps onto Box 3. **Predict:** what
happens when you now throw a rock at Box 3? Then do it.

<details>
<summary>What you see, and why</summary>

Box 4 stays in the air. The panel says `Box 4: Perch.lua:8: bad argument #1 to 'position'
(this node has ended)`. The script has kept `self.seat`, nobody has told it, and the handle
does not fit any more. But a box can always go, so that should be no mistake. The script
must be able to **ask**.

</details>

**Write it:** `scriptExists` and `scriptRemove`.

- `exists(node)` answers with yes or no. For a node that has ended it says no, and raises no
  error. `lua_pushboolean` puts the answer there.
- `remove(node)` lets a node end, with all below it. When does it really end? What if it is
  one that has to stay? Then the script gets an error, `this node has to stay`.

<details>
<summary>One way to write it</summary>

```cpp
static int scriptExists(lua_State* L)
{
    lua_pushboolean(L, sceneOf(L).Find(checkHandle(L, 1)) != pf::scene::INVALID_NODE);
    return 1;
}

static int scriptRemove(lua_State* L)
{
    const NodeIndex node = checkNode(L, 1);
    luaL_argcheck(L, sceneOf(L).CanRemove(node), 1, "this node has to stay");
    sceneOf(L).RemoveLater(checkHandle(L, 1));   // only asked for, as everybody does
    return 0;
}
```

`exists` takes the handle, and not `checkNode`: that one would raise the error. And `remove`
only asks. The node ends in `EndThings`, like everything else. Until then all scripts can
still work with it.

</details>

They go into the list. In `Perch.lua`, these come at the top of `update`:

```cpp
static const luaL_Reg OURS[] = {
    { "find", scriptFind }, { "exists", scriptExists }, { "position", scriptPosition }, { "moveto", scriptMoveTo },
    { "turn", scriptTurn }, { "remove", scriptRemove }, { nullptr, nullptr },
};
```

```lua
    if not exists(self.seat) then
        remove(self.node)   -- only asked for: this function goes on
        return
    end
```

Build, and start again. Put Box 4 on Box 3, and throw. Now Box 4 goes, too.

**Work it out:** Box 3 has ended. Who knew of it, and how did each of them find out? Think
of the scene, the panels, the rock, the list of scripts, and `self.seat`.

<details>
<summary>Check your answer</summary>

| Who | How |
| --- | --- |
| The parent's list of children | `RemoveNode` puts it right |
| The panels | Told, by `forgetRemoved` |
| The list of scripts | Asks, in `RemoveEnded`. `EndThings` calls that once a frame |
| The rock | Asks, with `Find` |
| `self.seat` | Asks, with `exists` |

C++ can tell only those that it knows. It cannot look into a `self`. Whatever a script keeps
has to be a thing that can be asked.

</details>

### Two values, one node

Start again, pick **Box 3** itself, and give it `Perch.lua`. Where does it go? It wants to
sit one metre above itself, in every frame. That is a mistake, and the script should say so.
As the last line in `start`:

```lua
    if self.seat == self.node then error("a box cannot sit on itself") end
```

Start again, and try it. **It does not help. Why not?** You have answered that on page 1.

<details>
<summary>Check your answer</summary>

`find` has made a new value, and `self.node` is another one. Both have the same handle in
them, but for Lua they are two pieces of memory. So `==` says no.

</details>

Lua asks the type first what `==` should mean, under `__eq`. So C++ can compare what is in
them. Above `newName`, and in `openBorder` directly below `luaL_newmetatable(L, NODE);`:

```cpp
static int nodesEqual(lua_State* L)
{
    lua_pushboolean(L, checkHandle(L, 1) == checkHandle(L, 2));
    return 1;
}
```

```cpp
    lua_pushcfunction(L, nodesEqual);
    lua_setfield(L, -2, "__eq");
```

Build, and try it once more. Box 3 stays where it is, and says why. The line stays in the
file. (As a key in a table the two are still different. `__eq` is for `==` alone.)

### Checkpoint 7: who is still there?

Raise the test's stage to 7. It should pass.

Then start again, and drag the panel up, to the free place right of "Frame": there you see
all its numbers at once. Give the ring `Hop.lua`. Read "Hop.lua: ... running", the KB, and
the nodes. Tick **Storm** for half a minute. Every new box brings a script with it. Untick
it, and wait.

**Predict:** a rock hits a new box. What ends in this frame, one thing after the other? And
which of the three numbers does not have to come back?

<details>
<summary>Check your answers</summary>

`RemoveRequested` ends the two nodes. `RemoveEnded` finds that the box's script has no node
any more, gives the number of its `self` back, and takes it off the list. Then the rock's
mesh goes, and two frames later its buffers.

The nodes and the running scripts come back with the last hit. The KB may stay higher.
Nobody can reach the tables any more, but the collector has not come yet. So how do you tell
that from a leak? Storm a second time. If nobody has forgotten to let go, the number gets
about as high as the first time, and not twice as high.

</details>

### What to take along

For any engine, and for any language in it:

1. **A script is a guest.** It gets values, and never a pointer. What it hands back is
   checked, each time.
2. **There is one way in, and a handful of ways out.** The way in has a net. Every way out
   checks first, then acts, and owns nothing.
3. **Everything that a script keeps has an owner.** It belongs to the file, or to the node.
   When the owner goes, it goes as well.

<details>
<summary>What other engines do</summary>

- **Defold** also uses Lua, and its form is nearly yours: `init(self)`, `update(self, dt)`,
  and one `self` for each object. A `local` at the top of a file is shared by all objects
  that have it.
- **Roblox** has its own Lua, called Luau. A script is one more object of the engine. It
  connects functions to events, and among them are some that come in every frame.
- **LÖVE** turns it round: the whole game is written in Lua, and the engine calls
  `love.update(dt)` and `love.draw()`.
- **Godot** has a language of its own, GDScript. A script belongs to a node, and has
  `_ready()` and `_process(delta)`.
- **Unity** uses C#. A script is a component, with `Start()` and `Update()`. Its fields are
  what `self` is here.

</details>

**Left out here:** adding nodes from a script, events for a script that only waits, and
coroutines, which stop in the middle and go on in the next frame. Taking a script off a node
again comes in Chapter 66.

**What waits.** Give a new box `Perch.lua`. It has `Hop.lua` already, so two scripts write
its height, and the one that comes later in the list wins. Who should own a value that two
want to write? And what does a script keep when not a node goes, but the whole scene?
[Chapter 65](65-Who-Owns-It-Who-Copies-It.md) begins with the first question. The second one waits in [Chapter 66](66-Cleaning-Up.md).

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| A missing parenthesis still stops the planet | `Load` exchanges the numbers before it knows whether all went well (section 5) |
| `attempt to call a table value` | In `runFile` the old line with `luaL_ref` is still there, beside the two new ones (section 5) |
| `there is no 'x' in this file`, but `x` stands at the top | Its value there is `nil`, and Lua keeps no `nil`. Write `false`, or `local x` (section 5) |
| One mistake, and all scripts stand | `Update` returns where it should go on to the next one (section 5) |
| An assert in `GetNode`, called by `DrawScripts` | `RemoveEnded` is not called in `EndThings` (section 5) |
| After some rocks, a script calls the wrong function, or has the `self` of another | A number was given back, and used after that. `std::exchange` is missing (sections 5 and 6) |
| The KB are enormous | For a new block `oldSize` was counted as a size, and the number went below zero (section 6) |
| A good script stops with "a million steps" | The hook is not set anew in `Call` (section 6) |
| The assert in the destructor | Something has asked `allocate` after `lua_close`, or the count is wrong for one of its cases (section 6) |

---

## Exit check

- [ ] The test passes at stage 7.
- [ ] The ring hops in a wave, and a save of `height` reaches all boxes at once.
- [ ] A loop without end, a list without end and `os.exit()` each cost one red line, and no
      other script stops.
- [ ] After a storm there are as many running scripts as before, and a second storm brings
      the KB about as high as the first.
- [ ] You can say for each number in `Hop.lua` who owns it. And what becomes of it at a
      save, at **Begin again**, and when its box is hit?

## Sources

- [Lua 5.5 Reference Manual](https://www.lua.org/manual/5.5/). Section 4 is about the stack, errors, and every function
  that begins with `lua_`. Those with `luaL_` are in section 5, and the two that open Lua's
  own libraries in 6.1.
- Lua's own source, in `Vendor/Lua`: `lbaselib.c` for the base functions, `ldo.c` for the
  jump, `lapi.c` for the checks.
- Roberto Ierusalimschy: [Programming in Lua](https://www.lua.org/pil/). The edition that can be read there is
  about Lua 5.0. Two things of this chapter are newer: `#list`, and `math.atan` with two
  numbers.
- Microsoft on [`longjmp` in C++](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/longjmp).
- What other engines do: Defold on [scripts](https://defold.com/manuals/script/) and on [Lua](https://defold.com/manuals/lua/), Roblox on [`Script`](https://create.roblox.com/docs/reference/engine/classes/Script),
  [events](https://create.roblox.com/docs/scripting/events) and [`RunService`](https://create.roblox.com/docs/reference/engine/classes/RunService), [the main loop of LÖVE](https://github.com/love2d/love/blob/main/src/modules/love/callbacks.lua), Godot's [`Node`](https://docs.godotengine.org/en/stable/classes/class_node.html),
  Unity's [`MonoBehaviour.Update`](https://docs.unity.com/en-us/engine/current/script-reference/unityengine/monobehaviour/update).

Next on the side route: [65 — Who Owns It, Who Copies It](65-Who-Owns-It-Who-Copies-It.md).

Back on the main route: return to [15 — Materials and Textures](15-Materials-And-Textures.md).
