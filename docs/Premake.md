# Building PillowFort with Premake

> **The finished program** has the prepared exercises and the tests that this page names. It has
> [a folder of its own](BranchWorkflow.md#prepared-reference-exercises).
> What you type goes into yours.

How the build works, how you run it every day, and what else Premake could write. The first
two sections are all that you need. ([Chapter 1](Tutorial/01-Environment-And-Build.md) writes
`premake5.lua`, Chapter 6 adds the shaders, and Chapter 13 a library.)

---

## What Premake does here

Premake compiles nothing. It reads `premake5.lua` and writes a solution for Visual Studio, with
a project for each part: `PillowFortEngine`, `SandboxGame`, and the libraries GLFW, ImGui and,
from Chapter 13 on, TinyUSDZ. (Chapter 64, a side branch, adds Lua.) With `--tutorial-tests` the tests in `Tests/TutorialHarness/` join
them. There are three configurations, all for x64:

| Configuration | Defines | What it is for |
| --- | --- | --- |
| `Debug` | `PF_DEBUG`, `PF_VULKAN_VALIDATION` | every day: with validation, and with symbols for the debugger |
| `Release` | `PF_RELEASE` | fast, for measuring |
| `Dist` | `PF_DIST` | fast, without symbols |

**The one rule: Premake looks for files when it *generates*, not when you build.** When you add,
rename, move or delete a source or shader file, run `GenerateProjects.bat` again. (Not when you
only change what is in a file.) If you forget it, you get `LNK2019` for the functions in the new
file, or `LNK1104` for a library that has no files (Chapter 1, section 3).

**And never change a setting in Visual Studio or in a `.vcxproj`.** The next generation throws
it away. Settings go into `premake5.lua`, and nowhere else.

(Premake is `Vendor\premake5\premake5.exe`, version 5.0.0-beta8. `--help` lists what it can
write.)

---

## The everyday path

You need Visual Studio 2022 and the Vulkan SDK
([What you need](VulkanTutorial.md#what-you-need-and-what-it-teaches)). After cloning, once, at
the root of the repository:

```powershell
git submodule update --init --recursive
.\GenerateProjects.bat
```

Then there are three ways, and all build the same.

**F5 in VS Code** generates again, builds `SandboxGame` with one compiler, and starts it in the
debugger ([more below](#vs-code)).

**In Visual Studio** open `Build/Projects/PillowFort.sln`, choose `Debug`, and build.

**In a shell:**

```powershell
& "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64
```

<details>
<summary>Why this line is so long, and what you may change in it</summary>

It uses one compiler at a time. TinyUSDZ needs so much memory from Chapter 13 on that several at
once can use up all that a computer has. If yours has plenty, raise the numbers of `/m`,
`CL_MPCount` and `MultiProcMaxCount` together.
([Microsoft on these switches](https://devblogs.microsoft.com/cppblog/cpp-build-throughput-investigation-and-tune-up/).)
`/nr:false` means that no MSBuild stays behind afterwards.

The path is that of the Community edition. In a Developer PowerShell for VS 2022 `msbuild` alone
is enough. If you only have Visual Studio 2026, its folder is called `18` and not `2022`, and the
line needs `/p:PlatformToolset=v145` as well.

(The verification harness (the reference's `Tests/TutorialHarness/README.md`) uses the same line, and looks at
the free memory before.)

</details>

<details>
<summary>When something does not work</summary>

- **`VULKAN_SDK is not set`.** Install the SDK. Then open a *new* shell, or Visual Studio again:
  one that was open before does not know about it.
- **Horizon shows noise, or bare ground.** In the private repository the island's heights, its
  ground and its plants are in Git LFS. A clone made without it has small text files in their
  places. Run `git lfs pull`, and build again.
- **`git submodule status` shows a `+` at the beginning of a line.** A pull has moved a library.
  Run the command with `submodule update` again.
- **`--tutorial-tests` adds nothing.** The option only switches on a block in `premake5.lua`.
  If yours has no such block, take it from Chapter 1, section 3. It is empty until a chapter
  gives you the lines for its test.

</details>

**Where everything goes:**

```text
Build/
  Projects/                       the .sln and .vcxproj files
  Artifacts/<Config>/<Project>/   SandboxGame.exe; each project's .lib; for
                                  SandboxGame, Shaders/**/*.spv beside the .exe
  Intermediate/<Config>-windows-x86_64/<Project>/   object files
  IntelliSense/<Config>/          compile_commands.json for VS Code (below)
```

From Chapter 13 on `Assets/` is copied beside the program as well. The program itself writes
`pipeline_cache.bin` there when it ends (Chapter 6, section 6). If you change a shader, only that
one is compiled again. If you change a file that shaders include, all are (Chapter 6, section 1).

**Generate again** after

- a new, renamed, moved or deleted source or shader file,
- a change in `premake5.lua` or `Scripts/VSCode.lua`,
- a `git pull` that has brought one of these,
- another version of the Vulkan SDK, because its paths are written into the projects.

(A plain `GenerateProjects.bat` leaves the tests out again. F5 in VS Code repeats the options of
the last time.)

**To clean up, delete `Build/`.** Everything in it can be made again. (`premake5 clean` does
nothing in this version.) Premake also writes three files into `.vscode/`, which git ignores.
They do no harm when they stay.

---

## VS Code

**Building and running.** `Scripts/VSCode.lua` joins in whenever the solution is written, and
writes two more files into `.vscode/`. `tasks.json` says how to build: first Premake, with the
options of your last run, then MSBuild with the line from above, from Visual Studio 2022 or else
from a newer one. `launch.json` says how to start the program in the debugger, which comes with
the C/C++ extension (`ms-vscode.cpptools`).

You write nothing in them by hand. They take names and folders from `premake5.lua`, and the
program's arguments, too:

- `debugargs { "--demo", "Scene" }` in `project "SandboxGame"` is for both editors. A name with a
  space needs quotes inside of the quotes: `'"USD viewer"'`.
- After a change of the program's name or of its arguments, run `GenerateProjects.bat` once, or
  press F5 twice. VS Code reads both files before the first step writes them anew. So the first F5
  after a new name stops with `MSB4057`, and after new arguments it still starts the program with
  the old ones.
- If you take the line out again, delete `Build/Projects/SandboxGame.vcxproj.user` as well.
  Premake leaves that file as it is, and Visual Studio would go on with the old arguments.
- The program starts at the root of the repository, but in Visual Studio in `Build/Projects`. So
  write the whole path of a file among the arguments:
  `'"' .. path.getabsolute("Assets/Scenes/CornellBox.usda") .. '"'`.
- F5 in VS Code cannot set an environment variable for the program. (`debugenvs` in `premake5.lua`
  reaches only Visual Studio.) Set it in a PowerShell window, start the program from there, and
  close the window afterwards:

  ```powershell
  $env:VK_LAYER_VALIDATE_SYNC = 1
  .\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe
  ```

**When a build fails,** VS Code asks what to do. Choose **Show Errors**. (**Debug Anyway**, the
first button, starts the program of the last build that worked. A build of more than ten seconds
brings up a note with the same button: leave it alone.) You find the errors under Problems, each
one click from its line: those of the compiler, of `glslc` in a shader, and of Premake in
`premake5.lua`. If there is nothing, read the last lines under TERMINAL. For a wrong value, such
as `kind "ConsolApp"`, Premake names no line. And of several linker errors (`LNK2019`) in one
object file the list shows only one. The terminal has them all.

If nothing has changed, F5 takes about three seconds. (On `reference-main`, with its tests, eleven.
And do not work in a folder below Windows' folder for temporary files. There MSBuild compiles
everything every time.)

**IntelliSense.** The third file, `c_cpp_properties.json`, and a `compile_commands.json` for each
configuration tell the editor which files there are, with which defines and folders. They are
written together with the solution. ([readme.md](../readme.md) says more, also about Linux.)

---

## Other routes (optional)

The project is made for Windows and Visual Studio. Premake can write other kinds of projects
from the same `premake5.lua`. None of them is supported: take them as a beginning. (Each was
tried once, with `main`'s four projects and Premake for Linux. It wrote all of them without an
error. Only the make files were built after that, and that failed.)

Below, `premake5` means `Vendor\premake5\premake5.exe`. On Linux or macOS you need the same
version for that system. `--os=<system>` writes the files for another system than yours.

<details>
<summary>Make files, for Linux</summary>

```bash
premake5 gmake
make -C Build/Projects config=debug      # debug, release, or dist; "make help" lists them
```

It writes `Build/Projects/Makefile` and one `.make` file for each project. They do not build on
Linux yet:

- GLFW is compiled as strict C11, which hides what it needs there (`unknown type name
  'clockid_t'`). `-std=gnu11` would do.
- `premake5.lua` names only GLFW's sources for Windows, so there would be no window.
- The loader is called `vulkan-1`, and on Linux it is `vulkan`.
- The shaders are compiled with `glslc.exe`.
- The engine calls Windows itself, in `DebugBreak.h` and `ExecutableFiles.cpp`.

All of that would be work in `premake5.lua` and in the code. It is not on the roadmap.

</details>

<details>
<summary>Xcode, for macOS</summary>

```bash
premake5 xcode4
```

It writes a workspace and one project for each part. Nobody has opened them in Xcode. The same
things are missing as for Linux. And a Mac has no Vulkan driver of its own: the SDK brings
MoltenVK, which a program has to ask for with `VK_KHR_portability_enumeration`, and this one does
not.

</details>

<details>
<summary>CMake</summary>

Premake cannot write it. There is a module by somebody else, `Jarod42/premake-cmake`. It is not in
this repository, and nobody has tried it here.

</details>

<details>
<summary>The editor's files alone, on Linux</summary>

```bash
premake5 --cc=gcc vscode      # or --cc=clang
```

On Windows you do not need this, because the solution brings them along. (`vs2026` does not.)
`Tests/Python/test_vscode_export.py` checks what is written, and the steps of F5 with it.

</details>

---

## At a glance

| Action | Command | For this project |
| --- | --- | --- |
| `vs2022` | `.\GenerateProjects.bat` | The supported way. Writes the files for VS Code, too |
| `vscode` | `premake5 --cc=gcc vscode` | Only the files for the editor |
| `gmake`, `gmakelegacy` | `premake5 gmake` | Written, but does not build on Linux |
| `xcode4` | `premake5 xcode4` | Written, never opened |
| `vs2026` | `premake5 vs2026` | Written, never opened |
| `codelite`, `ninja` | `premake5 codelite` | Written, never built |
| CMake | none | Not in Premake |
