# Scene Documents: Other Ways, And The Tests

> **The finished program** has the prepared exercises and the tests that this page names. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).
> What you type goes into yours.

This page belongs to [Chapter 45](45-Scene-Documents-And-Properties.md), and the chapter does not need it. Here you can look up
how else a program can give names to its data, and how the finished engine tests it.

- [Other ways to give names to data](#reflection-choices)
- [The option for the test projects](#register-only-completed-fixture-sources)
- [The tests](#build-the-listings)

<a id="reflection-choices"></a>

## Other ways to give names to data

The compiler knows that a `Camera` has a `nearPlane`. In the finished program that knowledge
is gone: there is a number, four bytes from the beginning, and nothing says what it is
called. So somebody has to tell the program. Chapter 45, section 2 does it with one line for
each setting. There are other ways:

| Way | Good for | The price |
| --- | --- | --- |
| Everybody who needs the list writes it down: the panel, the file, the command line | The first panel. There is nothing to understand | The list exists several times, and one day two of them disagree |
| **One line for each setting**, and all the rest follows from it | A few dozen settings. You see everything, and the compiler checks the types | You write the lines. Another kind of thing needs a table, a check and a way back into the scene |
| A macro that makes these lines | The same, with less to type | You still choose the settings, and write the checks. And when something is wrong, the compiler points at the macro, and not into it |
| A program that reads your headers and writes the lines | Hundreds of types | It is a part of your build from then on. Somebody has to write it, start it before the compiler, and repair it |
| An object system, in which every object knows its type while the program runs | Plugins, and things that find each other by name | Every object lives by its rules: who owns it, how long it is there, and how it is found |

Whichever you take, two things stay with you. *You* choose which members are settings: a
world matrix is a member, too. And *you* say which values make sense. That 0 < near < far,
no tool can see in the two words `float nearPlane`.

**Another language does not change the question.** Python can list the members of a Python
object ([`inspect`](https://docs.python.org/3/library/inspect.html)), and C# those of a C# object ([.NET reflection](https://learn.microsoft.com/en-us/dotnet/fundamentals/reflection/overview)). Your `Camera`
is neither. To be seen there, it needs a line for each member again, in a library such as
pybind11 ([its way to do that](https://pybind11.readthedocs.io/en/stable/classes.html)).

**A program that writes code** is something else. It runs before the compiler, in whatever
language it is written, and nothing of it is in your program. Clang has [tools that read
C++](https://clang.llvm.org/docs/Tooling.html), [ClangSharp](https://github.com/dotnet/ClangSharp) makes C# out of C++ headers, and Qt's [`moc`](https://doc.qt.io/qt-6/moc.html) looks for a few
macros and writes what belongs to them.

For 31 settings of four kinds of things the lines are quicker to write than any of this is
to set up. If they become many hundreds, let a program write the same lines. The panel and
`main` only know `SceneProperties.h`. They would not notice. (The file would: it has names
of its own, for the reason in section 5.)

<a id="register-only-completed-fixture-sources"></a>

## The option for the test projects

Some chapters add a small program that checks their arithmetic without a picture. Its
project belongs into a block of `premake5.lua` that a plain run of `GenerateProjects.bat`
leaves out. [Chapter 1, section 3](01-Environment-And-Build.md#3-the-corrected-workspace) has both pieces. If your file lacks them, this goes
above the line with `outputdir`:

```lua
newoption { trigger = "tutorial-tests", description = "Generate focused tutorial regression targets" }
```

and this above the `dofile` line at the end, below all projects:

```lua
if _OPTIONS["tutorial-tests"] then
end
```

With the option the projects in the block are part of the solution. The next plain run takes
them out again.

```powershell
.\GenerateProjects.bat --tutorial-tests
```

<a id="build-the-listings"></a>

## The tests

### The large one

`Tests/TutorialHarness/SceneDocumentTests.cpp` is a program without a window. It makes a
scene with a bit of everything: pictures, the picture of a sky, a mesh that two nodes share,
a mirror, a node that has changed its parent. Then

- it saves the scene, loads it, saves it again, and compares the two files;
- it damages the file in more than thirty ways, one at a time. Each has to be refused, and
  the scene in memory has to be what it was;
- it hands every setting that the scene has a value of every wrong type;
- it saves what must not be saved, and looks whether the old file is whole, and whether
  something was left lying around.

It is in the finished engine, the branch `reference-main`. There you start it like this,
from the root:

```powershell
.\GenerateProjects.bat --tutorial-tests
& "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" .\Build\Projects\PillowFort.sln /t:TutorialSceneDocumentTests /m:1 /p:Configuration=Debug /p:Platform=x64
.\Build\Artifacts\Debug\TutorialSceneDocumentTests\TutorialSceneDocumentTests.exe .\Build\SceneDocumentTests
```

The last word is a folder for its files. Four lines begin with `PASS`. If something is
wrong, the last line begins with `FAIL:` and says what.

It also runs on *your* code, when Chapter 45 is done. Copy the file to the same place in
your project, and put this into the block:

```lua
project "TutorialSceneDocumentTests"
    kind "ConsoleApp"
    apply_common_cpp_settings()
    files {
        "Tests/TutorialHarness/SceneDocumentTests.cpp",
        "Source/PillowFort/Scene/SceneDocument.cpp",
        "Source/PillowFort/Scene/SceneProperties.cpp",
        "Source/PillowFort/Scene/Scene.cpp",
        "Source/PillowFort/Scene/Bounds.cpp",
        "Source/PillowFort/Scene/Transform.cpp",
        "Source/PillowFort/Scene/Camera.cpp",
        "Source/PillowFort/Scene/Light.cpp"
    }
    externalincludedirs { "Vendor/TinyUSDZ/src" }
    externalwarnings "Off"
    removelinks { "vulkan-1" }
```

### Three small ones

Three exercises are prepared, each a small program with one thing missing. A check tells you
when it is there.

| Name | The file that you repair | What it is about |
| --- | --- | --- |
| `ch45-bindings` | `Tests/TutorialHarness/Checkpoints/Bindings.h` | Section 2: one setting, read and written by its name |
| `ch45-hierarchy` | `Tests/TutorialHarness/Checkpoints/HierarchyCodec.cpp` | Section 5: the tree of nodes, to JSON and back, without a file. It has two functions of its own for that |
| `ch45-documents` | `Source/PillowFort/Scene/SceneProperties.cpp` | Sections 3 and 6: a change, saved and loaded |

[Working a prepared exercise](ReferenceSolutions.md#working-a-prepared-exercise) says what you need, and how to start one.
