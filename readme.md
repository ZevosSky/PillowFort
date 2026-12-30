# PillowFort

A small Vulkan engine for relearning Vulkan and building graphics demos.

> **This is the tutorial's starting point:** the branch `start`, which the public
> copy calls `main`. Clone it, run `git submodule update --init --recursive` and
> `.\GenerateProjects.bat`, then open [docs/VulkanTutorial.md](docs/VulkanTutorial.md)
> and begin at Chapter 1.
> It holds what the index's "What you need" lists: Premake and
> `GenerateProjects.bat`, the GLFW and ImGui submodules,
> `ErrorReporting/Log.h`, the older `VulkanGraphics/Camera/`, a placeholder
> `SandboxGame/Main.cpp`, the scenes and pictures in `Assets/` and
> `ThirdPartyScenes/`, and the whole guide. The chapters write the rest.
> `Tests/TutorialHarness/` holds the supplied CPU tests of Chapters 15 (page 3), 53 to 60, 62 to 64 and 67
> and of the lesson on settings, and `UploadFailureTests.cpp`, which Chapter 57's test
> includes.
> The finished program and the prepared exercises are on `reference-main`, which is
> not public. [Which branch is for what](docs/BranchWorkflow.md) says which chapters
> need them.

- [ROADMAP.md](ROADMAP.md) — what belongs to the project, the build order, and what is next.
- [Tutorial guide](docs/VulkanTutorial.md) — 66 chapters and two lessons without a number, and which to read in what order.
- [Which branch is for what](docs/BranchWorkflow.md) — your own folder, and a second one with the finished program.

Todo list
---------

1. [ ]  Demo of the project / brief project at a glance
2. [ ]  .... make more of this list

# Current requirements

1. premake5 (included)
2. Visual Studio 2022 or 2026 with "Desktop development with C++"
3. Windows SDK (it comes with that workload)
4. Vulkan SDK 1.4.357 or later, with its GLM and Vulkan Memory Allocator
   components, and a GPU with Vulkan 1.3
5. git, with Git LFS (the public copy does without it)

## Libraries

1. imgui
2. GLFW

## Build

```
git submodule update --init --recursive
.\GenerateProjects.bat
```

Then build `Build/Projects/PillowFort.sln`. Rerun `GenerateProjects.bat` after
adding or removing any source file.

## Build and run in VS Code

Install the Microsoft C/C++ extension (`ms-vscode.cpptools`). Run
`GenerateProjects.bat` once, after the submodules (above), and open the
repository root in VS Code. From then on **F5** regenerates the projects, builds
`SandboxGame` in Debug and starts it in the debugger, so a new source or shader
file needs no extra step. **Ctrl+Shift+B** only builds. "SandboxGame (Release)"
in the Run and Debug list does the same in Release.

Errors in C++, in shaders and in `premake5.lua` are listed under Problems, one
click from their line. If a build fails, VS Code asks what to do: choose **Show
Errors**. (**Debug Anyway**, the first button, starts the program of the last
build that worked. A build of more than ten seconds brings up a note with the
same button: leave it alone.) If that list is empty, read the last lines under
TERMINAL: for a misspelled value in `premake5.lua`, Premake names no line. If
the CMake Tools extension asks for a `CMakeLists.txt`, choose **[Don't Show
Again]**: the ones it lists belong to GLFW and the other libraries.

There is nothing to set up inside VS Code. Premake writes `.vscode/tasks.json`
and `.vscode/launch.json` from `premake5.lua` whenever it writes the projects
(`Scripts/VSCode.lua`), and git ignores both. The program's arguments stand in
`premake5.lua`, too, and Visual Studio reads the same line:

```lua
debugargs { "--demo", "Scene" }     -- in project "SandboxGame"
```

Run `GenerateProjects.bat` after changing it: VS Code reads the arguments before
F5 regenerates.

## VS Code IntelliSense

The editor helper in `Scripts/VSCode.lua` exports
`.vscode/c_cpp_properties.json` and a compilation database for each configuration
under `Build/IntelliSense/`. Each source file gets its own project's compiler,
language standard, include directories, and defines. Engine-only dependencies
stay out of SandboxGame's include path. Headers without a matching source use
the engine configuration as a fallback.

On Windows, `GenerateProjects.bat` also runs this export and finds the x64
compiler of Visual Studio 2022 or 2026. On Linux, use a Linux Premake 5
executable to export editor settings:

```bash
premake5 --cc=gcc vscode
# Or: premake5 --cc=clang vscode
```

This writes settings for the editor only. The program itself is made for Windows.

Use **C/C++: Select a Configuration** to choose `Debug`, `Release`, or `Dist` to
match the configuration you are building. Rerun the platform's export command
after changing build settings, compiler, or the Vulkan SDK location. `VULKAN_SDK`
must point to that machine's SDK, with the `Include` layout expected by Premake.
The generated file is local and overwritten on regeneration; keep build settings
in `premake5.lua`.

If an already-open VS Code window still shows stale errors, run **C/C++: Reset
IntelliSense Database**, then **Developer: Reload Window**. The compilation
database selects the settings when you open a source file.

To check the generated settings with native compiler probes, run these in a
Visual Studio developer shell or a configured Linux shell:

```powershell
python Tests/Python/test_vscode_export.py --premake Vendor/premake5/premake5.exe
```

```bash
python3 Tests/Python/test_vscode_export.py --premake /path/to/premake5 --compiler gcc
```

Use `--compiler clang` to check Clang. The checks cover Debug, Release, and Dist,
compile C++20 Vulkan/GLM/GLFW/ImGui header probes, and make sure, from Chapter 13
on, that only the engine can include TinyUSDZ. On Windows they also do what F5
does, in a small workspace of their own: both of its tasks, and the program with
its arguments. Logs and probes stay under `Build/EditorTests/`.
