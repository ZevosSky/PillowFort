# 64 — A Script Moves A Node

**Chapter 64's pages:** **1. Sections 1 to 4 — One script** · [2. Sections 5 to 7 — Scripts
on many nodes](ScriptsOnManyNodes.md).

**Goal:** a text file turns the planet. You change a number in it and save, and the planet
turns faster, while your program runs. The text is written in Lua, a small language that is
made to live inside other programs. You do not have to know it. Most of this chapter is
about the border between Lua and C++: what goes across it, and what happens when something
goes wrong on the other side. Page 2 puts scripts on many nodes.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, end of section 1 | A library in your build | One more `.lib` |
| 2, end of section 2 | A text of three lines, and what carries it into your program | Something moves, and no C++ line moves it. Then one wrong letter |
| 3, end of section 3 | One way into Lua, and a look at the file | The same wrong letter again. Then you save, and it changes |
| 4, end of section 4 | A value that stands for a node | One bad number, and what it costs. Then a sentence for each mistake |
| [5, end of section 5](ScriptsOnManyNodes.md#checkpoint-5-a-wave) | Files, scripts, and what belongs to which | Sixteen boxes that hop |
| [6, end of section 6](ScriptsOnManyNodes.md#checkpoint-6-three-sentences) | Three limits | What three small texts do to your program, before and after |
| [7, end of section 7](ScriptsOnManyNodes.md#checkpoint-7-who-is-still-there) | Three small functions | What a box does when the one below it is gone |

**Form:** typed into your own program from its own text, as that program is at the end of
Chapter 63. One CPU test is supplied, for the checkpoints 5 to 7. It has two stages more, for Chapters 65 and 66.

**Read after:** [Chapter 63](63-Things-That-End.md). Then go on with [65 — Who Owns It, Who Copies It](65-Who-Owns-It-Who-Copies-It.md), or go
back to [15 — Materials and Textures](15-Materials-And-Textures.md).

**Vulkan idea:** none is needed. But another library shows you two things that you know from
Vulkan: checks that are off until you ask for them, and memory that the library asks *you*
for.

**ROADMAP:** step 21+ — scripting, its second lesson. A script moves a node.

**Module:** `pf::scripting` (`Source/PillowFort/Scripting/`), with one class, `ScriptHost`.
It is new, and its one `.cpp` is the only code of the program that includes a Lua header.
The demo is Chapter 12's, `pf::demos::scene_graph`.

**Prerequisites:**

- [Chapter 63, section 4](63-Things-That-End.md#4-a-name-that-can-be-checked): `NodeHandle`, `HandleOf` and `Find`. And [who keeps a
  number](63-Things-That-End.md#who-keeps-a-number) (section 2).
- [Chapter 13, sections 1 to 5](13-Adding-TinyUSDZ.md#1-what-kind-of-library-this-is): a library with a premake project of its own, who
  includes it, and who links it.
- Chapter 12: `EditLocal` and the solar system ([section 4](12-Scene-Graph.md#4-world-transforms-top-down)), and [the order of a frame](12-Scene-Graph.md#the-order-of-a-frame).
- [Chapter 2, section 0](02-Instance-And-Device.md#0-the-result-type-every-step-returns): `InitializationResult`.

## Where this page's code goes

| File | What sections 1 to 4 do there |
| --- | --- |
| `premake5.lua`, `.gitmodules`, `THIRD_PARTY_NOTICES.md` | Section 1: the library |
| **New:** `Source/PillowFort/Scripting/ScriptHost.h`, `.cpp` | Sections 2 to 4 |
| `Demos/SceneGraph/SceneGraphDemo.h`, `.cpp` | Section 2: the animation goes, the scripts come. Section 3: a few lines in the panel |
| **New:** `Assets/Scripts/Planet.lua` | Sections 2 to 4 |

Section 1 and section 2 need `GenerateProjects.bat`. After that no file comes or goes on this page.

---

## 1. A language that comes as a library

To make the planet faster you stop the program, build it, start it, and look for your place
again. A **script** is a text that your program reads while it runs. The library that
understands the text is Lua. It is written in C, it is small, and it needs no other library.

You know the way from TinyUSDZ. Add the submodule, and choose the version:

```bash
git submodule add https://github.com/lua/lua.git Vendor/Lua
git -C Vendor/Lua checkout v5.5.1
git add .gitmodules Vendor/Lua
git submodule status
```

The last command should list `7579fc9d7ed90240487251dfb69168f8e64e9294 Vendor/Lua (v5.5.1)`.

**Work it out:** there is no `CMakeLists.txt` to read this time. In the top folder lie 35
`.c` files, and three of them are not part of the library. Look at the names, and at the
first lines where you doubt. Which three, and why?

<details>
<summary>Check your answer</summary>

- `lua.c` is a program of its own, for the command line. It has a `main`.
- `onelua.c` includes all the others. With it, everything would be there twice.
- `ltests.c`, with its header, is for Lua's own tests.

The 32 others are the library.

</details>

**Write it:** the project `Lua` in `premake5.lua`, above `project "PillowFortEngine"`.

- A static library, compiled as C: `language "C"` and `cdialect "C11"`. It gets the settings
  of all foreign code, `apply_vendor_settings()`.
- A pattern may find the 32 sources. But name `lapi.c` as well, though the pattern has it
  already. What is that good for?
- Lua does not check how you use it, unless `LUA_USE_APICHECK` is defined while Lua itself
  is compiled. You want that in Debug.

<details>
<summary>One way to write it</summary>

```lua
-- Lua 5.5.1 (Chapter 64): Lua's own repository. All in one folder, and 32 of its 35 .c files are the library.
project "Lua"
    kind "StaticLib"
    language "C"                   -- as C, an error is a longjmp. As C++ it would be a throw
    cdialect "C11"
    apply_vendor_settings()

    files
    {
        "Vendor/Lua/*.c",          -- one star: not the folder testes
        "Vendor/Lua/*.h",
        "Vendor/Lua/lapi.c"        -- by name, too: without the submodule the build stops here (Chapter 13)
    }
    removefiles
    {
        "Vendor/Lua/lua.c",        -- the command line program, with a main of its own
        "Vendor/Lua/onelua.c",     -- includes all the others: everything would be there twice
        "Vendor/Lua/ltests.c",     -- Lua's own tests
        "Vendor/Lua/ltests.h"
    }

    -- Lua does not check how we use its stack, unless it is told to. Only its own sources read this name.
    filter "configurations:Debug"
        defines { "LUA_USE_APICHECK" }
    filter {}
```

A pattern that finds nothing is no mistake for premake. Without the submodule the project
would have no source, make no `.lib`, and still succeed. Much later `SandboxGame` would miss
a file. A name that is not there stops the build where the trouble is.

</details>

The engine gets the path, and the program links, as in Chapter 13. In `PillowFortEngine`, in
place of the line with `externalincludedirs`, and in `SandboxGame` in place of its `links`
and the comment line above it:

```lua
    -- Chapter 64: and only Scripting/ScriptHost.cpp includes Lua.
    externalincludedirs { "Vendor/TinyUSDZ/src", "Vendor/Lua" }
```

```lua
    -- deliberately NOT here: SandboxGame never includes a TinyUSDZ header (Chapter 13). So it is with Lua (Chapter 64).
    links { "PillowFortEngine", "GLFW", "ImGui", "TinyUSDZ", "Lua" }
```

`THIRD_PARTY_NOTICES.md` gets a row, `Vendor/Lua` in the paragraph below its table, and a
last section with the license text. There is no license file: the text stands at the very
end of `Vendor/Lua/lua.h`.

```markdown
| Lua | `7579fc9d7ed90240487251dfb69168f8e64e9294` (tag `v5.5.1`) | <https://github.com/lua/lua> | MIT, at the end of `Vendor/Lua/lua.h` |
```

### Checkpoint 1: one more `.lib`

Run `GenerateProjects.bat`, and count:

```powershell
(Select-String -Path Build\Projects\Lua.vcxproj -Pattern '<ClCompile Include=').Count
```

It must say `32`. Build in Debug. There should be no warning, and there should be a file
`Build/Artifacts/Debug/Lua/Lua.lib`. The program does what it did before.

---

## 2. One function, one number

Make the folder `Assets/Scripts`, and in it a file `Planet.lua`:

```lua
function update(dt)
    turn("PlanetOrbit", 2 * dt)
end
```

`function` begins a function, and `end` ends it. `update` has one parameter, `dt`, the
length of the last frame in seconds. Nobody says of which type it is: in Lua a value has a
type, and a name has none. `turn` is not a part of Lua. You will write it in C++. It gets a
text and a number.

**Work it out:** what would go wrong with a plain `2` in the place of `2 * dt`? How long
does a round take with `2 * dt`?

<details>
<summary>Check your answer</summary>

It would turn by 2 radians in every frame, and so be faster on a faster computer. `2 * dt`
makes 2 radians a second. A round is 2π, so it takes 3.1 seconds. In C++ the planet had 0.35
radians a second, and took 18.

</details>

### C++ lets go

With two writers for one angle you could not see who has won. So the C++ animation goes. In
`SceneGraphDemo.h` take out `m_planetOrbit`, `m_moonOrbit`, `m_planetAngle` and
`m_moonAngle`. In `BuildScene` take out the two lines that fill the first two. In `Update`,
the whole of step 2 becomes

```cpp
    // 2. A script turns the planet (Chapter 64).
    if (m_animate) { m_scripts.Update(m_scene, input.deltaSeconds); }
```

`Setup` gets a line after `m_context = context;`, and the header an include,
`"PillowFort/Scripting/ScriptHost.h"`, and a member below `m_scene`:

```cpp
    if (auto opened = m_scripts.Open(scriptsFolder()); !opened) { return opened; }   // Chapter 64
```

```cpp
    scripting::ScriptHost         m_scripts;                                  // Chapter 64: beside the scene, which knows nothing of it
```

And where does the text lie? `Assets/` is copied beside the program, but only when you
build. While you develop, the program should read the very file that you edit. This function
finds it. It goes up from the program, folder by folder, to the one with `premake5.lua`.
Nothing in it is new to you, so copy it. It goes into `SceneGraphDemo.cpp`, at file scope,
above the `namespace` line. Include
`"PillowFort/VulkanGraphics/ExecutableFiles.h"`, `<filesystem>` and `<system_error>`.

```cpp
// File scope (Chapter 64). While you develop, the project's own Assets/Scripts, so that saving is enough. Elsewhere the
// copy beside the program.
static std::filesystem::path scriptsFolder()
{
    const std::filesystem::path program = pf::vulkan_graphics::executableDirectory();
    for (std::filesystem::path folder = program; folder.has_relative_path(); folder = folder.parent_path())
    {
        std::error_code ignored;
        if (std::filesystem::exists(folder / "premake5.lua", ignored)) { return folder / "Assets" / "Scripts"; }
    }
    return program / "Assets" / "Scripts";
}
```

### A stack between two languages

C++ cannot see Lua's variables, and Lua cannot see yours. Between them lies a **stack**, a
pile of values. You put something on top, and Lua takes it from there. The other way round
it is the same.

All that Lua keeps for you is in one thing, a **state**: the names that a script has set,
their values, and that stack. In C++ it is a `lua_State*`. Four functions are enough for
now:

| Call | What it does |
| --- | --- |
| `lua_getglobal(state, "update")` | Looks up the name in Lua, and puts its value on top |
| `lua_pushnumber(state, 0.5)` | Puts a number on top |
| `lua_call(state, 1, 0)` | Calls a function with 1 argument, and wants 0 answers. The arguments lie on top, in their order, and right below them the function. It takes all of these away. Then it puts the answers there |
| `lua_gettop(state)` | How many values lie there? |

**Work it out on paper.** Your program wants to call `update(0.0167)`, and the stack is
empty. Which three calls, in which order? Draw the stack after each of them. How many values
lie there at the end?

<details>
<summary>Check your drawing</summary>

`lua_getglobal` first, because the function has to lie below its arguments: one value. Then
`lua_pushnumber`: two. Then `lua_call(state, 1, 0)`, and it takes both. None is left, and
the stack is as it was before.

</details>

**And the other way round.** While `update` runs, it calls `turn("PlanetOrbit", 0.0333)`.
Your C++ function for that will be called `scriptTurn`. A C++ function that Lua calls gets a
small stack of its own, and nothing lies there but the arguments, counted from 1. What lies
where? And such a function returns an `int`. What could Lua want to know from that number?

<details>
<summary>Check your answer</summary>

At 1 lies the text, at 2 the number. The `int` says **how many answers** the function has
put on top. `scriptTurn` has none, so it returns 0. A function that finds something would
push it, and return 1. Then Lua takes the small stack away.

Here is the whole call, in a frame of a sixtieth of a second. Time runs from left to right,
and the newest value lies on top. `m_state` and `L` are the same Lua. (`L` is the usual name
in a function that Lua calls.)

![One call from C++ into Lua and out again. Before it, the stack of Update is empty. lua_getglobal puts the function update in place 1, and lua_pushnumber puts 0.0167 in place 2. lua_call takes both and runs update, where dt is 0.0167. Its line calls turn, and our function scriptTurn gets a fresh stack: “PlanetOrbit” in place 1 and 0.0333 in place 2. After its return 0 both are gone, with no answer. After lua_call the stack of Update is empty again.](images/one-call-on-the-stack.svg)

</details>

### The host

Now the C++ side. `Source/PillowFort/Scripting/ScriptHost.h` is short, and for now this is
all of it:

```cpp
// Source/PillowFort/Scripting/ScriptHost.h
// No Lua header in here: whoever includes this file needs no path to the library.
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"
#include "PillowFort/Scene/Scene.h"

#include <filesystem>

struct lua_State;

namespace pf::scripting {

class ScriptHost
{
public:
    ScriptHost() = default;
    ~ScriptHost();
    ScriptHost(const ScriptHost&) = delete;
    ScriptHost& operator=(const ScriptHost&) = delete;

    [[nodiscard]] InitializationResult Open(std::filesystem::path folder);   // a second call changes nothing
    void Update(scene::Scene& scene, float deltaSeconds);

private:
    lua_State* m_state = nullptr;
};

} // namespace pf::scripting
```

`ScriptHost.cpp` begins like this:

```cpp
// Source/PillowFort/Scripting/ScriptHost.cpp
#include "PillowFort/Scripting/ScriptHost.h"

extern "C"   // Lua is C, and its headers do not say so
{
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
}

#include <string>

using pf::scene::NodeIndex;
using pf::scene::Scene;
```

`turn` needs the scene, but Lua gives it the state and nothing else. So the scene has to be
found through the state. Lua keeps room for one pointer of yours beside each state, and
`lua_getextraspace` says where. Below the `using` lines:

```cpp
// Lua keeps room for one pointer of ours. The scene stands there only while start and update are called.
static Scene*& sceneSlot(lua_State* L) { return *static_cast<Scene**>(lua_getextraspace(L)); }

static Scene& sceneOf(lua_State* L)
{
    if (sceneSlot(L) == nullptr) { luaL_error(L, "only start and update may touch the scene"); }
    return *sceneSlot(L);
}
```

`luaL_error` raises an error in Lua, with a text. It does not come back: section 3 shows
how. (`start` comes on page 2.)

Then `turn` itself. `luaL_checkstring(L, 1)` gives you the text at place 1, and raises an
error if there is none. `luaL_checknumber` does the same for a number.

```cpp
static int scriptTurn(lua_State* L)   // for now it finds its node by name, in every call
{
    const char* name  = luaL_checkstring(L, 1);
    const float angle = static_cast<float>(luaL_checknumber(L, 2));
    Scene&      scene = sceneOf(L);
    for (NodeIndex node = 0; node < scene.NodeCount(); ++node)
    {
        if (!scene.IsAlive(node) || scene.GetNode(node).name != name) { continue; }
        glm::quat& rotation = scene.EditLocal(node).rotation;
        rotation = glm::normalize(rotation * glm::angleAxis(angle, glm::vec3(0.0f, 1.0f, 0.0f)));
    }
    return 0;   // so many values from the top of the stack are the answer
}
```

It **adds** to the rotation that is there. If the script counted an angle and handed that
over, there would be two for one node. The scene owns it, so it stays there.

At the end of the file, the class. `Open` makes a state, opens all that comes with Lua, and
gives your function a name there. Then it reads the file:

```cpp
namespace pf::scripting {

ScriptHost::~ScriptHost()
{
    if (m_state != nullptr) { lua_close(m_state); }
}

InitializationResult ScriptHost::Open(std::filesystem::path folder)
{
    if (m_state != nullptr) { return InitializationResult::success(); }
    m_state = luaL_newstate();
    if (m_state == nullptr) { return InitializationResult::failure("There is no memory for Lua."); }
    sceneSlot(m_state) = nullptr;
    luaL_openlibs(m_state);
    lua_pushcfunction(m_state, scriptTurn);
    lua_setglobal(m_state, "turn");

    const std::string file = (folder / "Planet.lua").string();
    if (luaL_dofile(m_state, file.c_str()))   // reads it, and runs it once from top to bottom. That only defines
    {
        const std::string reason = lua_tostring(m_state, -1);
        lua_close(m_state);
        m_state = nullptr;
        return InitializationResult::failure(reason);
    }
    return InitializationResult::success();
}

} // namespace pf::scripting
```

To run the file does not turn anything yet. After it there is a function with the name
`update`, and that is all. If something is wrong, Lua leaves the reason on top, and
`lua_tostring` reads it. Places can also be counted from the top: `-1` is the newest value,
`-2` the one below it.

**Write it:** `Update`, below `Open`. The scene's pointer goes into its slot. Then come your
three calls from the paper. At the end the slot is empty again. Why should the pointer not
stay there?

<details>
<summary>One way to write it</summary>

```cpp
void ScriptHost::Update(scene::Scene& scene, float deltaSeconds)
{
    sceneSlot(m_state) = &scene;
    lua_getglobal(m_state, "update");
    lua_pushnumber(m_state, deltaSeconds);
    lua_call(m_state, 1, 0);   // one argument, no answer
    sceneSlot(m_state) = nullptr;
}
```

Between two frames nobody promises that the scene is still there. A script may get a turn at
such a time, for one while its file is read. Then `turn` finds `nullptr`, and the script
gets a sentence. An old pointer would look as good as a new one.

</details>

### Checkpoint 2: who turns the planet?

Two files are new, so run `GenerateProjects.bat`. Build, run, and choose **Scene graph**.

The planet races, and no line of C++ says so. **But what does the moon do, and why?** Find
it out from the tree. Then write its line: it should go round the planet at 5 radians a
second. For now you have to start the program again for that, but you do not have to build.

<details>
<summary>Check your answer</summary>

It does not go round the planet any more. It stays on the side that points away from the
sun. The moon hangs on `MoonOrbit`, and that one on the planet, so it is carried along. But
a C++ line turned `MoonOrbit` itself, and that line is gone.

In `update`, below the first line:

```lua
    turn("MoonOrbit", 5 * dt)
```

</details>

**One wrong letter.** Write `trun` for the first `turn`. Lua reads the file without a
complaint. **Predict:** when does anybody notice, and what happens to your program then?
Start it, and look into the console, too.

<details>
<summary>What you see, and why</summary>

The program stops, and a window says `abort() has been called`. Press **Abort**, and it is
gone. In the console stands `PANIC: unprotected error in call to Lua API`, and then the
file, the line, and `attempt to call a nil value (global 'trun')`.

Nobody has set `trun`. Such a name has the value `nil`, which means: nothing. You cannot
call `nil`. Lua finds that out when it gets to the line, in the first `update`, and not when
it reads the file.

You have called `update` with `lua_call`, and that has no way to give an error back. So Lua
prints the text, and ends the program with `abort()`. One letter in a text file, and
everything is gone.

</details>

Leave the wrong letter in. You need it at once.

Below is a list of the Lua that the scripts use. Leave it closed for now, and come back when
a line is new to you.

<a id="all-the-lua"></a>

<details>
<summary>All the Lua of this chapter</summary>

Not a program, but a line for each thing that you will meet in the scripts of both pages:

```lua
-- A comment goes to the end of its line.
speed = 0.35                        -- a name that the whole file knows
local angle = 2 * speed             -- with `local`: known only from here to the end of its block

function half(x)                    -- a function. `end` closes it, as } does in C++
    return x / 2                    -- / never cuts off: 1 / 2 is 0.5
end

local a, b = 1, 2                   -- several values at once
local x, _, z = position(node)      -- this function gives three. _ is a name like any other, for what you do not need

local self = {}                     -- a table: names, and a value for each
self.time = 0
local list = { "sun", "moon" }      -- without names they get numbers, from 1: list[1] is "sun"
list[#list + 1] = "planet"          -- #list is how many there are

if not ready then return end        -- `ready` was never set, so it is nil, and that counts as no
local first = ready or 5            -- the left one, if it counts as yes. Or else the right one: 5
for i = 1, 3 do print(i) end        -- 1, 2, 3
while true do end                   -- never ends
```

Only `nil` and `false` count as no. 0 counts as yes. "Not equal" is `~=`. And `print(a, b)`
writes into the console.

</details>

---

## 3. A mistake becomes a line

Whoever writes a script tries things out, so there will be mistakes all the time. A mistake
should cost a line in the panel, and nothing else.

### Protected

`lua_pcall` is `lua_call` with a net below it. The **p** stands for protected. It says how
the call went: `LUA_OK`, or a number for the sort of error. In both cases the function and
its arguments are gone from the stack. After an error you find the reason on top (at `-1`),
nearly always a text. (Its last parameter stays 0 here.)

From now on a script is called in one way only, and that goes over this net. In
`ScriptHost.h`, above the class, with `<string>`:

```cpp
// A text file.
struct ScriptFile
{
    std::string name;   // "Planet.lua"
    std::string error;
};
```

These two are public, and go below `Update`. The next two are private. One goes above
`m_state`, and the other below it:

```cpp
    const ScriptFile& File() const { return m_file; }
    int               LeftOnStack() const;                  // how many values lie there
```

```cpp
    int  Call(int arguments, std::string& error);           // the only way into Lua. Returns Lua's status
```

```cpp
    ScriptFile m_file{ .name = "Planet.lua" };   // for now only one
```

In `ScriptHost.cpp`, include `"PillowFort/ErrorReporting/Log.h"`. `LeftOnStack` and `Call`
go below `Open`, and `Update` calls through it now:

```cpp
int ScriptHost::LeftOnStack() const { return m_state != nullptr ? lua_gettop(m_state) : 0; }

// The function and its arguments lie on the stack. An error ends here.
int ScriptHost::Call(int arguments, std::string& error)
{
    const int status = lua_pcall(m_state, arguments, 0, 0);
    if (status == LUA_OK) { return status; }

    // error({}) and error("", 0) are allowed. But an empty text would mean here: no error.
    const char* text = lua_type(m_state, -1) == LUA_TSTRING ? lua_tostring(m_state, -1) : "";
    error = *text != '\0' ? text : "an error without a text";
    Log::error(error.c_str());
    return status;
}

void ScriptHost::Update(scene::Scene& scene, float deltaSeconds)
{
    sceneSlot(m_state) = &scene;
    lua_getglobal(m_state, "update");
    lua_pushnumber(m_state, deltaSeconds);
    Call(1, m_file.error);
    sceneSlot(m_state) = nullptr;
}
```

The panel shows the text of the error, and how many values lie on the stack between two
frames. In `SceneGraphDemo.h` the declaration goes below `DrawPanel`. In the `.cpp` the
function goes above `Record`. Its call takes the place of the comment at the top of
`DrawPanel`: from now on, scripts are what you work with. It is only ImGui, so copy it:

```cpp
    void             DrawScripts();
```

```cpp
        DrawScripts();   // Chapter 64. First: in a small window the rest falls out of sight
```

```cpp
void SceneGraphDemo::DrawScripts()   // for now
{
    const auto red = [](const std::string& text) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
        ImGui::TextWrapped("%s", text.c_str());
        ImGui::PopStyleColor();
    };
    ImGui::SeparatorText("Scripts");
    ImGui::Text("Left on the stack: %d", m_scripts.LeftOnStack());
    if (!m_scripts.File().error.empty()) { red(m_scripts.File().error); }
}
```

Build in **Debug**, and run. `trun` is still in the file. (If a red line falls below the
edge of your window, drag the panel up, to the free place right of "Frame". On a scaled
display it may lie under the Camera panel. Then maximize the window, and click the edge that
sticks out below.)

It ends again, with the same window. But this time it is no `PANIC`. In the console stand
some lines about `trun`, one for each frame, and below them something else:

```text
Assertion failed: L->top.p <= L->ci->top.p, file ...\Vendor\Lua\lapi.c, line ...
```

That is one of the checks that you have turned on in section 1. It is not about the script.
It is about your C++.

<a id="ch64-call"></a>

### Attempt CH64-call: what stops your program now?

- Find out what is wrong in `Call`, and repair it. Play it on paper: one frame in which
  `update` fails, and then the next one.
- Then decide: should `Update` call a script again in the next frame, when it has just
  failed? Name one mistake that would go away by itself, and one that would not. You need no
  new member.

**Acceptance:** with `trun` in the file, the program runs for as long as you like. The panel
shows the error in red, and the stack is at 0. The rest of the demo goes on: throw a rock,
look around. Count the lines about `trun` that ten seconds bring to the console. You can say
why it is that number, and why you want it so.

**Transfer:** suppose that the first line of `update` turns the planet, and the second one
has the mistake. Is the planet turned in that frame? What would it cost to have it the other
way?

<details>
<summary>Hint 1: count</summary>

After a good call the stack is as it was. And after a bad one? You have read the text on
top. Is it gone now?

</details>

<details>
<summary>Hint 2: why did it take so long?</summary>

Lua promises room for 20 values, and no more, unless you ask for it. How many lines about
`trun` are there in the console? What does `Update` put on the stack in the frame after
that?

</details>

<details>
<summary>Hint 3: the two lines</summary>

`lua_pop(state, 1)` takes the top value away. Where may it stand, so that the text is not
lost? And `m_file.error` is empty as long as all is well.

</details>

<details>
<summary>Worked solution: one line in <code>Call</code>, and one in <code>Update</code></summary>

The text of the error stays on the stack, and nobody takes it away. After 19 bad frames
there are 19 texts. The function `update` is value number 20, and for `dt` there is no room
any more.

In `Call`, above `Log::error`:

```cpp
    lua_pop(m_state, 1);
```

It stands below the line that copies the text. `lua_tostring` gives you a pointer into Lua's
own memory, and that is good only while the value lies on the stack. The comment above
`Call` can say it, too:

```cpp
// The function and its arguments lie on the stack. After an error lua_pcall leaves its text there: copied, then taken away.
```

A Release build does not check. There only the number in the panel tells you.

**Call again?** Some mistakes go away: a node is missing, and comes back. But most stay, and
you would get the same line sixty times a second. So the script rests until somebody has
changed its text. As the first line of `Update`:

```cpp
    if (!m_file.error.empty()) { return; }   // the same mistake again, sixty times a second, helps nobody
```

**The transfer.** It is turned. The first line has done its work, and nobody takes it back.
For the other way a script would have to work on a copy of the scene. It is enough to know:
an error stops a script in the middle.

</details>

### How does it get out of there?

An error can happen deep inside. `lua_pcall` has called `update`, and that has called your
`turn`. There `luaL_checknumber` finds a text where a number should be. And the next thing
that runs is the line behind `lua_pcall`. C has no exceptions. It has `longjmp`: a jump back
to a place that was marked before. All the functions in between do not return. They are
left.

**Work it out:** suppose that `scriptTurn` began with
`std::string name = luaL_checkstring(L, 1);`, and then the check for the number fails. What
about that `std::string`? What follows from it for every C++ function that a script can
call?

<details>
<summary>Check your answer</summary>

Its destructor should give memory back, and the jump goes over it. For C++ the behaviour is
undefined when a jump passes an object whose destructor has something to do. We tried it
with Microsoft's compiler and this project's settings: the destructor did not run, and the
memory was lost.

So a function that Lua calls owns nothing: no `std::string` and no `std::vector` of its own.
It checks its arguments first, and then acts. A `const char*` and a `float` have no
destructor, so `turn` is right as it is. `Call` stands on the safe side of the jump, and may
have a `std::string`.

</details>

A comment above `sceneSlot` can say it for all that will follow:

```cpp
// ---- What a script can call. An error jumps out of these functions, and no destructor may be on its way. So each of them
// ---- checks its arguments first, then acts, and has no std::string and no std::vector of its own.
```

### Save, and it changes

Now the program looks at the file again and again. `ScriptFile` gets two more members.
`ScriptHost` gets a public function above `Update`, a private one below `Call`, and its
members become these four:

```cpp
    std::filesystem::file_time_type seen{};
    std::filesystem::file_time_type tried{};
```

```cpp
    void LookAtFiles(float deltaSeconds);                   // once per frame; really looks at the first call, then every 0.25 s
```

```cpp
    void Load(const std::string& text);

    std::filesystem::path m_folder;
    lua_State*            m_state = nullptr;
    ScriptFile            m_file{ .name = "Planet.lua" };   // for now only one
    float                 m_untilLook = 0.0f;               // seconds
```

Loading a text can fail as well: a parenthesis is missing, for one. So that has to go over
the net, too. `lua_pcall` can call a C++ function as well as one from Lua. This one goes to
file scope, below `scriptTurn`:

```cpp
static int runText(lua_State* L)   // 1: the text, 2: its name
{
    std::size_t size = 0;
    const char* text = lua_tolstring(L, 1, &size);
    // "t": only text. Lua does not check compiled code, and a broken one can crash it.
    if (luaL_loadbufferx(L, text, size, lua_tostring(L, 2), "t") != LUA_OK) { return lua_error(L); }
    lua_call(L, 0, 0);   // once from top to bottom. That only defines
    return 0;
}
```

`luaL_loadbufferx` makes a function out of the text, and puts it on the stack. If it cannot,
the reason lies there, and `lua_error` raises it. The text's name comes from you. It stands
at the beginning of every error.

`Open` reads nothing any more. It keeps the folder:

```cpp
InitializationResult ScriptHost::Open(std::filesystem::path folder)
{
    if (m_state != nullptr) { return InitializationResult::success(); }
    m_folder = std::move(folder);
    m_state  = luaL_newstate();
    if (m_state == nullptr) { return InitializationResult::failure("There is no memory for Lua."); }
    sceneSlot(m_state) = nullptr;
    luaL_openlibs(m_state);
    lua_pushcfunction(m_state, scriptTurn);
    lua_setglobal(m_state, "turn");
    return InitializationResult::success();
}
```

And below `Call`:

```cpp
void ScriptHost::LookAtFiles(float deltaSeconds)
{
    m_untilLook -= deltaSeconds;
    if (m_untilLook > 0.0f) { return; }
    m_untilLook = 0.25f;
    std::string text;
    if (readIfSaved(m_folder / m_file.name, m_file, text)) { Load(text); }
}

void ScriptHost::Load(const std::string& text)
{
    lua_pushcfunction(m_state, runText);
    lua_pushlstring(m_state, text.data(), text.size());
    lua_pushstring(m_state, ("@" + m_file.name).c_str());   // with the @, Lua takes it for a file's name
    if (Call(2, m_file.error) == LUA_OK) { m_file.error.clear(); }
}
```

`ScriptHost.cpp` needs `<fstream>`, `<iterator>`, `<system_error>` and `<utility>`, and no
longer `<string>`. In the demo's `Update`, step 2 is now

```cpp
    // 2. The scripts (Chapter 64) turn the two orbits, and whatever else has one. The files are looked at even while
    //    everything stands still: a text that Lua cannot read shows at once.
    m_scripts.LookAtFiles(input.deltaSeconds);
    if (m_animate) { m_scripts.Update(m_scene, input.deltaSeconds); }
```

One function is missing, and it is yours.

<a id="ch64-saved"></a>

### Attempt CH64-saved: when has an editor finished?

```cpp
static bool readIfSaved(const std::filesystem::path& path, pf::scripting::ScriptFile& file, std::string& text)
```

It goes to file scope, below `runText`, and is asked four times a second. It says true, and
gives the text, if there is one that nobody has tried yet.

- It should cost little when nothing has happened. `std::filesystem::last_write_time` says
  when a file was written last. With a `std::error_code` it does not throw.
- An editor may empty a file first, and then write it in steps. You must not load half a
  text. How can you tell that it has finished?
- But the very first text is read at the first look, so that the planet turns from the start.
- A file that was never there gives an error for the panel. One that was read before and is
  missing now does not: some editors take the old file away before the new one comes.
- If you cannot open the file, try again at the next look.
- Some editors begin a text with three bytes, `"\xEF\xBB\xBF"`, to say that it is UTF-8. Lua
  takes them for a mistake. Take them off.

**Acceptance:** Checkpoint 3. On page 2 the supplied test asks more: it saves again between
two of your looks, and takes the file away.

**Transfer:** you could compare times with `>` or with `!=`. When is a file that somebody
has just put there *older* than the one before?

<details>
<summary>Hint 1: two times</summary>

`seen` is what the last look found. `tried` belongs to the text that was read last. What do
you know when `seen` and the file's time are equal?

</details>

<details>
<summary>Hint 2: an editor that is still writing</summary>

Then the time changes from one look to the next. It has finished when two looks, a quarter
of a second apart, find the same time.

</details>

<details>
<summary>Hint 3: the order</summary>

Ask for the time. If there is none, leave. Compare it with `seen`, and only then write it
there. If it is not finished, or has been tried, leave. Then read, and last of all set
`tried`. A fresh `file_time_type{}` in `seen` means that nobody has looked yet.

</details>

<details>
<summary>Worked solution: <code>readIfSaved</code></summary>

```cpp
// True if there is a text that has not been tried yet.
static bool readIfSaved(const std::filesystem::path& path, pf::scripting::ScriptFile& file, std::string& text)
{
    std::error_code missing;
    const auto      saved = std::filesystem::last_write_time(path, missing);
    if (missing)
    {
        if (file.tried == std::filesystem::file_time_type{}) { file.error = file.name + ": there is no such file"; }
        return false;   // some editors take the old file away before the new one comes: what was read goes on
    }
    // An editor may be in the middle of it. A file is finished when two looks find the same time. The first look does not wait.
    const bool finished = file.seen == saved || file.seen == std::filesystem::file_time_type{};
    file.seen = saved;
    if (!finished || saved == file.tried) { return false; }

    std::ifstream stream(path, std::ios::binary);
    if (!stream) { return false; }   // somebody holds it: the next look
    text = std::string(std::istreambuf_iterator<char>(stream), {});
    if (text.starts_with("\xEF\xBB\xBF")) { text.erase(0, 3); }   // the mark of a UTF-8 file, which Lua takes for a mistake
    file.tried = saved;
    return true;
}
```

`tried` is set only when the text is really there. So a file that could not be opened comes
again at the next look. A text that turns out to be wrong does not, until somebody saves it.

The comments of `ScriptFile` can say now what the members are for:

```cpp
// A text file.
struct ScriptFile
{
    std::string                     name;      // "Planet.lua"
    std::string                     error;     // not empty: it stands still until it is saved
    std::filesystem::file_time_type seen{};    // the file's time at the last look
    std::filesystem::file_time_type tried{};   // and of the text that was read last
};
```

**The transfer.** When you copy an old version over it, for one from a backup. A copy often
keeps its old time. With `>` your program would not see it.

</details>

### Checkpoint 3: save, and it changes

Build and run, and leave the program running. Put your editor beside it.

- Repair `trun`, and save. How long does it take?
- **Predict:** you change `2 * dt` to `0.5 * dt` and save. Does the planet jump back to
  where it began?
- Take the last `)` away, and save. Which line does the error name? What does the planet do,
  and was there anything wrong with the text that ran before? Repair it.

<details>
<summary>Check your answers</summary>

It takes a quarter to half a second: one look finds the new time, and the next one finds it again.

It does not jump. The angle was never in the script. The scene has it, and the new text only
adds smaller steps.

The error names the line *after* the mistake. Lua goes on until something cannot be right,
and here that is the `end`. In parentheses it says where the trouble began: `')' expected
(to close '(' at line 3) near 'end'`. The planet stands still. That is a pity, because the
old text was fine. Page 2 repairs it.

</details>

---

## 4. A value for a node

In the tree, pick **PlanetOrbit**, and give it another name. The planet stops, and nobody
says a word. `turn` finds no node with that name, and is done.

A name in quotes is for people. Somebody may change it, two nodes may have the same, and
`turn` walks through the whole scene for it in every frame. A script should find its node
once, and then keep it. But keep what?

**Work it out:** Lua could get one of these four:

- the index, as a number;
- the address of the `Node`, as a pointer;
- a Lua table with `index` and `generation` in it;
- a piece of memory that only C++ can look into, with a type's name on it.

A careless script does three things with it. It writes `node + 1`. It keeps `node` until
long after the node's end. And it calls `turn(7, 1)`. What happens each time?

<details>
<summary>Check your table</summary>

| | `node + 1` | Kept too long | `turn(7, 1)` |
| --- | --- | --- | --- |
| Index | The next node, without a word | Whoever has the place now, without a word. If it is empty, an assert ends the program | Node 7 turns. If there is none, an assert ends the program |
| Address | An error: Lua does not calculate with pointers | Another node, or freed memory, when the vector has moved | An error, if you ask for the type |
| Table | An error | Found out, by the generation | An error. But a script can write `node.index = 7` |
| Memory with a type | An error | Found out, if a handle lies in it | An error, with the type's name |

So the last one, with a `NodeHandle` in it. A script can keep it and hand it back, and nothing else.

</details>

Lua calls such a piece of memory a **userdata**. When no script knows it any more, Lua's
garbage collector frees it. These are the functions for it:

| Call | What it does |
| --- | --- |
| `luaL_newmetatable(L, "node")` | Makes a new type name known, once at the start. It leaves a table on top that stands for the type, its **metatable** |
| `lua_newuserdatauv(L, size, 0)` | Makes a piece of memory, puts it on top as a value, and returns its address |
| `luaL_setmetatable(L, "node")` | The value on top gets this type |
| `luaL_checkudata(L, 1, "node")` | The address of argument 1, if it has this type. If not, an error that names both types |
| `luaL_argcheck(L, condition, 1, "text")` | If the condition does not hold, an error about argument 1, with this text |

<a id="ch64-node"></a>

### Attempt CH64-node: a node's name in Lua

Write three functions at file scope, below `sceneOf`. The type's name is a constant. It goes
below the `using` lines, and those get one for `NodeHandle`.

```cpp
static constexpr const char* NODE = "node";       // our type's name, as Lua's messages print it
```

- `static void pushNode(lua_State* L, NodeHandle handle)` puts a node on the stack.
- `static NodeHandle checkHandle(lua_State* L, int argument)` gives the handle back that
  lies there. Anything else is an error.
- `static NodeIndex checkNode(lua_State* L, int argument)` says where that node is now. If
  it has ended, that is an error: `this node has ended`.
- For how long is the answer of `checkNode` good? And the answer of `checkHandle`?

**Acceptance:** Checkpoint 4. A text in the place of a node gives
`node expected, got string`. A node that has ended gives your sentence, also when another
one has its place already.

**Transfer:** a script calls `find("Planet")` twice, and keeps both answers. Does `a == b`
hold for them? What does Lua compare?

<details>
<summary>Hint 1: into the memory</summary>

`lua_newuserdatauv` returns a `void*`. Make a `NodeHandle*` of it, and write the handle
there. A handle is two numbers without a destructor, so nobody has to clean up.

</details>

<details>
<summary>Hint 2: and out again</summary>

`luaL_checkudata` gives you the same address back. Copy the handle out of it.

</details>

<details>
<summary>Hint 3: is it still there?</summary>

`sceneOf(L)` is the scene, and `Find` is Chapter 63's. The condition for `luaL_argcheck` is
that the answer is not `INVALID_NODE`.

</details>

<details>
<summary>Worked solution: <code>pushNode</code>, <code>checkHandle</code>, <code>checkNode</code></summary>

```cpp
static void pushNode(lua_State* L, NodeHandle handle)
{
    *static_cast<NodeHandle*>(lua_newuserdatauv(L, sizeof(handle), 0)) = handle;
    luaL_setmetatable(L, NODE);
}

static NodeHandle checkHandle(lua_State* L, int argument)
{
    return *static_cast<const NodeHandle*>(luaL_checkudata(L, argument, NODE));
}

// Where the node is, for this call only. If it has ended, this does not come back.
static NodeIndex checkNode(lua_State* L, int argument)
{
    const NodeIndex node = sceneOf(L).Find(checkHandle(L, argument));
    luaL_argcheck(L, node != pf::scene::INVALID_NODE, argument, "this node has ended");
    return node;
}
```

An index is good until the next `RemoveRequested`, and none comes while a script runs. So it
is good for this one call, and nobody keeps it. The handle can be kept.

**The transfer.** It does not hold. These are two pieces of memory, and Lua asks whether it
is the same piece, not what is in it. Page 2 repairs that, when somebody needs it.

</details>

### Four functions that use it

A number gets a function of its own, too, below `checkNode`. It is short for now. And the
new `turn` takes the place of the old one:

```cpp
static float checkFloat(lua_State* L, int argument)
{
    const double number = luaL_checknumber(L, argument);
    return static_cast<float>(number);
}
```

```cpp
static int scriptTurn(lua_State* L)
{
    const NodeIndex node     = checkNode(L, 1);
    const glm::quat by       = glm::angleAxis(checkFloat(L, 2), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::quat&      rotation = sceneOf(L).EditLocal(node).rotation;
    rotation = glm::normalize(rotation * by);   // thousands of small turns: keep it a rotation
    return 0;
}
```

And `position` gives three answers. It goes above `turn`:

```cpp
// The place as the node's parent sees it. World matrices are made later in the frame: here they would be one frame old.
static int scriptPosition(lua_State* L)
{
    const glm::vec3 at = sceneOf(L).GetNode(checkNode(L, 1)).local.translation;
    for (int axis = 0; axis < 3; ++axis) { lua_pushnumber(L, at[axis]); }
    return 3;
}
```

**Write it:** `scriptFind` and `scriptMoveTo`, both above `turn`.

- `find("PlanetOrbit")` pushes the node with this name. What should it do if there is none?
  And if there are two? `luaL_error(L, "no node is called '%s'", name)` raises an error with
  a text. It never comes back, but it has the type `int`, so you can write `return` in front
  of it.
- `moveto(node, x, y, z)` sets the translation. If `z` is wrong, `x` and `y` must not have
  changed yet.

<details>
<summary>One way to write it</summary>

```cpp
static int scriptFind(lua_State* L)
{
    const char*  name  = luaL_checkstring(L, 1);
    const Scene& scene = sceneOf(L);
    NodeIndex    found = pf::scene::INVALID_NODE;
    for (NodeIndex node = 0; node < scene.NodeCount(); ++node)
    {
        if (!scene.IsAlive(node) || scene.GetNode(node).name != name) { continue; }
        if (found != pf::scene::INVALID_NODE) { return luaL_error(L, "more than one node is called '%s'", name); }
        found = node;
    }
    if (found == pf::scene::INVALID_NODE) { return luaL_error(L, "no node is called '%s'", name); }
    pushNode(L, scene.HandleOf(found));
    return 1;   // so many values from the top of the stack are the answer
}
```

It refuses two as well as none. The first of two would often be the right one, and one day not.

```cpp
static int scriptMoveTo(lua_State* L)
{
    const NodeIndex node = checkNode(L, 1);
    const glm::vec3 to{ checkFloat(L, 2), checkFloat(L, 3), checkFloat(L, 4) };   // all checked before one is written
    sceneOf(L).EditLocal(node).translation = to;
    return 0;
}
```

All three numbers are checked before the scene is touched.

</details>

Now Lua has to learn their names. A list goes below `scriptTurn`, and a function hands it
over. In `Open`, that function takes the place of the lines that did this so far. It goes
over the net, too, because most of its calls ask for memory. `lua_pushglobaltable` puts the
table with all global names on top, and `luaL_setfuncs` writes each pair of the list into
it. The empty pair says where the list ends:

```cpp
static const luaL_Reg OURS[] = {
    { "find", scriptFind }, { "position", scriptPosition }, { "moveto", scriptMoveTo }, { "turn", scriptTurn }, { nullptr, nullptr },
};

static int openBorder(lua_State* L)   // for now: everything that Lua has, and our functions beside it
{
    luaL_openlibs(L);
    luaL_newmetatable(L, NODE);
    lua_pushglobaltable(L);
    luaL_setfuncs(L, OURS, 0);
    return 0;
}
```

```cpp
InitializationResult ScriptHost::Open(std::filesystem::path folder)
{
    if (m_state != nullptr) { return InitializationResult::success(); }
    m_folder = std::move(folder);
    m_state  = luaL_newstate();
    if (m_state == nullptr) { return InitializationResult::failure("There is no memory for Lua."); }
    sceneSlot(m_state) = nullptr;

    std::string error;
    lua_pushcfunction(m_state, openBorder);
    if (Call(0, error) == LUA_OK) { return InitializationResult::success(); }
    lua_close(m_state);
    m_state = nullptr;
    return InitializationResult::failure("Lua did not open: " + error);
}
```

And `Planet.lua`:

```lua
local orbit

function update(dt)
    orbit = orbit or find("PlanetOrbit")
    turn(orbit, 2 * dt)
end
```

`local orbit` belongs to the file, and is still there in the next frame. At first it is
`nil`. `or` takes its left side if there is something, and the right side if not. So `find`
runs once.

The moon stands still with this text. **Write its two lines** in the same way.

<details>
<summary>Check your lines</summary>

The first line of the file becomes `local orbit, moon`, and in `update` come

```lua
    moon = moon or find("MoonOrbit")
    turn(moon, 5 * dt)
```

</details>

Build, run, and give PlanetOrbit another name. It goes on turning. **Now predict:** you add
a space to the file, and save it. What happens?

<details>
<summary>Check your answer</summary>

`no node is called 'PlanetOrbit'`, and planet and moon stand still. A save runs the file
again, and that makes a new `orbit`, which is `nil`. So `find` looks once more, and for the
old name.

</details>

Give the node its old name back, take the space out, and save again.

### A number that is none

Everything that a script hands over is checked now. Or is it? **Predict**, and then save
this in the place of the planet's line with `turn`:

```lua
    turn(orbit, 0/0)
```

Look at the picture, at the panel, and into the console. Pick **PlanetOrbit**, and look at
its Rotation. Then put `2 * dt` back, and save. Is all well again?

<details>
<summary>What you see, and why</summary>

The planet is gone, and its moon with it. No red line comes, neither in the panel nor in the
console. But the Rotation of PlanetOrbit is `-nan(ind)`, in all three fields. So Windows
writes NaN.

`0/0` is NaN, "not a number". Lua does not mind, and neither does `luaL_checknumber`. NaN
goes into the quaternion, and from there into the world matrices of everything that hangs on
it. Whatever you calculate with NaN is NaN. So the card gets triangles whose corners are
nowhere, and draws nothing.

It does not come back by itself. `turn` **adds** to the old rotation, and that is NaN now.
Another demo and back does not help, because the scene lives on. Somebody has to type a good
number into the panel, or start the program again. So such a number must not come in.

</details>

**Write it:** one line in `checkFloat`, below the first. It should refuse NaN, infinity, and
`1e300`, which does not fit into a `float`. One comparison is enough for all three. A
million is enough for metres and for radians. This constant goes below `NODE`:

```cpp
static constexpr double LARGEST_NUMBER = 1.0e6;        // metres or radians
```

<details>
<summary>Check your answer</summary>

```cpp
    luaL_argcheck(L, std::abs(number) <= LARGEST_NUMBER, argument, "not a number, or too large");   // with NaN, <= is never true
```

With NaN neither `<` nor `<=` nor `>` is ever true. So ask what you *allow*. A test for what
you forbid, `number > LARGEST_NUMBER`, would let NaN through. (Include `<cmath>`.)

</details>

### Checkpoint 4: a sentence for each mistake

Build, run, and try these. Each of them should give a red line, and the rest should go on.

- `turn(orbit, 0/0)`. Repair it, and save. Does the planet turn again now?
- `turn("PlanetOrbit", 2 * dt)`, and `turn(orbit)`.
- Write `turn(find("PlanetOrbit"), 1)` at the very top of the file, outside of `update`.
- With the good text again, pick **PlanetOrbit** in the tree, press T, and wait for the rock.
- **Write it, in Lua:** start again. The planet turns, and rises by half a metre a second.
  It is the node "Planet", and not its orbit. (How to take three answers stands in [the list
  of this chapter's Lua](#all-the-lua).)

<details>
<summary>Check your answers</summary>

- `bad argument #2 to 'turn' (not a number, or too large)`. After the repair it turns on
  from where it was.
- `bad argument #1 to 'turn' (node expected, got string)`, and `bad argument #2 to 'turn'
  (number expected, got no value)`.
- `only start and update may touch the scene`. While a file is read, there is no scene.
- `bad argument #1 to 'turn' (this node has ended)`, with file and line. Nobody has told the
  script, but its value could be checked.
- `planet` joins the first line of the file, and in `update` come

  ```lua
      planet = planet or find("Planet")
      local x, y, z = position(planet)
      moveto(planet, x, y + 0.5 * dt, z)
  ```

  Afterwards save the shorter text again.

</details>

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| `LNK2019` for `lua_...` | `"Lua"` is missing in the `links` of `SandboxGame`, or `extern "C"` around the headers (sections 1 and 2) |
| `LNK2019` for `ScriptHost` | The projects were not generated again (section 2) |
| "Scene graph" shows an empty picture, and a red text below the list of demos names `Planet.lua` | At Checkpoint 2 a file that is missing or wrong stops `Setup`. From section 3 on it is a red line in the panel |
| An assert in `lapi.c` | Your stack has too many values, or too few. Count what each call puts there and takes away (section 3) |
| Saving changes nothing | You edit the copy in `Build/`. The program reads `Assets/Scripts` of the project (section 2) |

---

## Exit check

- [ ] A mistake in `Planet.lua` is a red line, and "Left on the stack" stays at 0.
- [ ] After a save, the planet follows the new text within half a second.
- [ ] `0/0` for an angle changes nothing in the scene.
- [ ] After a rock has hit PlanetOrbit, the script gets a sentence.
- [ ] You can draw the stack for `moveto(planet, 1, 2, 3)`, and say why `scriptMoveTo` returns 0.

So far there is one text, and one mistake stops it all. What if sixteen boxes want the same text?

Next in this chapter: [Sections 5 to 7 — Scripts on many nodes](ScriptsOnManyNodes.md).
