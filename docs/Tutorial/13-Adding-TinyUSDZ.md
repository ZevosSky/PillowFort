# 13 — Adding a Library: TinyUSDZ

**Goal:** your program opens a scene file that another tool could have written, and lists
what is in it. For that you build TinyUSDZ, 153 source files, with a premake project of
your own. And you learn enough of USD to read such a file line by line.

### Checkpoint route

You run something at five points. The library's first build takes a while: start it at
checkpoint 1 and read on.

| Checkpoint | What you write | What you run |
| --- | --- | --- |
| 1, end of section 4 | A premake project for TinyUSDZ | The library by itself: 153 sources, no warnings, one `.lib` |
| 2, end of section 6 | The module that opens a file | One line in the log, or the reason why not |
| 3, end of section 8 | A walk over the file's tree | The tree that you have drawn by then |
| 4, end of section 10 | The three settings of the whole file | What the library says when a file says nothing |
| 5, end of section 13 | File names in any language | A folder called `Jürgen` |

**ROADMAP:** step 14.

**Module:** `UsdImport` (`Source/PillowFort/UsdImport/`, `pf::usd_import`). It is new, and
the only code that will ever include a TinyUSDZ header. `premake5.lua`, `.gitmodules`,
`THIRD_PARTY_NOTICES.md` and `Main.cpp` change. `SandboxGame` gets one more build
step. (`Assets/`, the folder with the scenes, is on the `start` branch already.)

**Prerequisites:** Chapter 12, built and running. Nothing here uses the scene graph:
Chapter 14 turns what this chapter reads into nodes. From earlier chapters it uses:

- [Chapter 1, section 3](01-Environment-And-Build.md#3-the-corrected-workspace): GLFW's
  and ImGui's projects, `apply_vendor_settings`, which project gets which `includedirs`,
  and that premake looks for files when it *generates*; and
  [section 4](01-Environment-And-Build.md#4-getting-the-submodules): submodules and pins.
- [Chapter 2, section 0](02-Instance-And-Device.md#0-the-result-type-every-step-returns):
  `InitializationResult`.
- [Chapter 6, section 1](06-Shaders-And-Pipelines.md#1-the-shader-build): where the program
  finds the files that it reads.
- [Chapter 9, section 7](09-Demo-Harness.md#7-sandboxgame-the-list-the-picker-and-the-loop):
  `main`, which gets one call.

Sections 4 and 6 add files, so rerun `GenerateProjects.bat` before you build there.

---

## A file to read first

This is `Assets/Scenes/FirstStage.usda`. It is a scene in **USD**, a format in which
Blender, Maya, Houdini and many other tools hand scenes to each other. Nothing in it has
been explained yet. Read it anyway:

```text
#usda 1.0
(
    defaultPrim = "World"
    metersPerUnit = 1
    upAxis = "Y"
)

def Xform "World"
{
    def Scope "Geometry"
    {
        def Xform "Table" (
            doc = "Turned 30 degrees about its own +Y, then moved to (1, 0.5, 0)."
        )
        {
            double3 xformOp:translate = (1, 0.5, 0)
            float xformOp:rotateY = 30
            uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:rotateY"]

            def Mesh "Top"
            {
                int[] faceVertexCounts = [4]
                int[] faceVertexIndices = [0, 1, 2, 3]
                point3f[] points = [(-1, 0, 1), (1, 0, 1), (1, 0, -1), (-1, 0, -1)]
                texCoord2f[] primvars:st = [(0, 0), (1, 0), (1, 1), (0, 1)] (
                    interpolation = "vertex"
                )
            }
        }
    }

    def Camera "MainCamera"
    {
        float focalLength = 35
        float verticalAperture = 24
        float2 clippingRange = (0.1, 100)
        double3 xformOp:translate = (0, 1.5, 6)
        uniform token[] xformOpOrder = ["xformOp:translate"]
    }
}
```

**Work it out**, on paper:

1. Draw what hangs on what, as a tree, like Chapter 12's.
2. Where is the middle of the table's top? How large is it, and how is it turned?
3. The top has one face. How many corners does it have?
4. Three settings are about the whole file. Which are they, and what might they say?
5. What do you not understand? Keep that list.

<details>
<summary>Check your answers</summary>

1. The word after `def` says what a thing is, the name in quotes is its name, and what
   stands in its braces hangs below it:

   ```text
   World
   ├── Geometry
   │   └── Table
   │       └── Top
   └── MainCamera
   ```

2. Its middle is at (1, 0.5, 0). It is 2 by 2, because its points go from −1 to 1, and it
   is turned by 30° about Y. The `doc` line says in words which of the two happens first.
   The three lines with `xformOp` say the same, and section 9 is about how to read them.
3. Four: that is what `faceVertexCounts = [4]` says.
4. The three between the first parentheses: which thing is meant when nobody names one,
   how many metres one unit is, and which axis points up (section 10).
5. Sections 7 to 10 should empty it.

</details>

Keep your drawing. At checkpoint 3 your program prints this tree.

---

# Part 1 — A library in your build

## 1. What kind of library this is

A library whose code you bring along comes in one of two forms. A **header-only** library is an
include path and nothing more, at most with one `.cpp` of yours that switches its code
on. A **compiled** library has sources of its own. They must be built with the right
settings into a `.lib`, which you link.

**Work it out:** you have used four libraries so far, GLM, VMA, GLFW and Dear ImGui.
Which is of which kind?

<details>
<summary>Check your answer</summary>

GLM and VMA are header-only. VMA's code is switched on in `VmaImplementation.cpp`
(Chapter 8, section 7). GLFW and ImGui are compiled, each by a project in `premake5.lua`.

</details>

TinyUSDZ is compiled, and it comes with a build of its own, for CMake. So there are two
ways to get it into your solution. You can run its CMake once and link the `.lib` that
comes out. Or you can write a premake project that compiles its sources.

**Work it out:** the first way is less work today. But then two build systems make parts
of one program. What do they have to agree on, and who notices if they do not?

<details>
<summary>Check your answer</summary>

On everything that changes the compiled code: debug or release runtime (`/MDd` or `/MD`),
the architecture, and every `#define` that one of the library's headers looks at. For
every configuration, by hand.

The linker notices a wrong runtime (`LNK2038: mismatch detected for 'RuntimeLibrary'`).
Nobody notices a wrong define.

And a fresh clone builds with three commands so far: fetch the submodules, generate, build.
Now it would need more.

</details>

So it gets a project of its own, as GLFW did, whose build is CMake, too. The price is one
careful reading of the library's `CMakeLists.txt`. That is sections 3 and 4.

Pixar's own library, OpenUSD, would be the obvious choice. It needs CMake and TBB
to build, and Python for most of its tools, and it loads its file formats as DLLs while
the program runs. TinyUSDZ needs nothing outside its own folder, and that is what
makes a premake project possible at all.

---

## 2. Picking and pinning a revision

A submodule records one commit. Whoever clones the repository next year builds the code
that you build today. So which commit? List the versions, without downloading anything:

```bash
git ls-remote --tags --refs --sort=-v:refname https://github.com/lighttransport/tinyusdz.git "v*"
```

This chapter was written in October 2026, and there was no `v1.0.0` yet. The list began with
`v1.0.0-rc4` down to `-rc1`, then came `v0.9.9-rc7` down to `-rc1`, and then `v0.9.4`. An
`rc` is a release candidate. **Work it out:** which one would you have pinned then?

<details>
<summary>Check your answer</summary>

**`v0.9.4`, the newest that is not a candidate.** You want to forget about a pin for
months. A candidate is something that its own authors expect to replace within days.

</details>

By the same rule a new project would take `v1.0.0` today. Take `v0.9.4` all the same:
version 1.0 renames the library to *LightUSD*, with other headers and another namespace, and
this guide's code is written for 0.9.4. Section 5 keeps the library inside one folder of
yours, so that a later move stays small.

```bash
git submodule add https://github.com/lighttransport/tinyusdz.git Vendor/TinyUSDZ
git -C Vendor/TinyUSDZ checkout v0.9.4
git add .gitmodules Vendor/TinyUSDZ
git submodule status
```

The last command should list
`dc7684519883358379964a9e6f925969d7477df3 Vendor/TinyUSDZ (v0.9.4)`, without a `+` or `-`
in front (Chapter 1, section 4). That hash is the pin, and the only thing here that
cannot be out of date: at this tag the library's own header still calls itself 0.9.1.

The clone is about 180 MB, because it brings the project's whole history. If the address
stops working one day, `lighttransport/lightusd` is the same repository. Change the `url`
in `.gitmodules` then, and run `git submodule sync`.

---

## 3. Choosing what to compile

`src/` holds more than the library. It and three folders below it, `core/`,
`crate-path-utils/` and `tydra/`, have 175 `.cc` files. With the options below, the
library's own build compiles 149 of them. Which? `Vendor/TinyUSDZ/CMakeLists.txt` knows. As
with GLFW in Chapter 1, you read it in an editor and never run it. It is long, but the
sources are in three lists:

| List | From line | What it holds |
| --- | --- | --- |
| `TINYUSDZ_SOURCES` | 409 | The core: the readers and writers, every type of thing a scene can hold, and `Stage` |
| the block `if (TINYUSDZ_WITH_TYDRA)` | 530 | *Tydra*, helpers for programs that draw: walking a scene, finding the material of a mesh |
| `TINYUSDZ_DEP_SOURCES` | 627 | Code by others that the library brings along |

A list inside an `if (TINYUSDZ_WITH_...)` counts only when that option is on. You choose
the options:

| Option | Here | Why |
| --- | --- | --- |
| `TINYUSDZ_WITH_TYDRA` | on | Chapter 14 uses one of its helpers, and Chapter 15 finds materials with it. |
| `TINYUSDZ_WITH_BUILTIN_IMAGE_LOADER` | on | `stb_image`, compiled into the library. Chapter 15 reads PNG and JPEG files with it. |
| the four with `MODULE` in their name | on | They are the readers and writers of the two formats. |
| every other `TINYUSDZ_WITH_*`, and the tests, examples and tools | off | More image formats (EXR, TIFF), materials of another system, JSON, FBX, voxels, audio, subdivision, WebAssembly, other languages. And a compression, Zstandard, that only TinyUSDZ itself writes. A viewer needs none of them. |

CMake would also pass two defines for these options, `TINYUSDZ_WITH_TYDRA` and
`FPNG_NO_SSE=1`. At this pin neither changes anything: no source reads the first, and
`fpng.cpp` sets the second itself.

One thing to remember for Chapter 15. TinyUSDZ compiles `stb_image` with
`STB_IMAGE_STATIC`, so its functions, such as `stbi_load`, cannot be called from outside
the library. Pictures are read through `tinyusdz::image::LoadImageFromMemory` instead.
For its `stb_image_write` and `stb_image_resize2` it does not do that. A second copy of
either in your code would clash with them in the linker.

---

## 4. The premake project

CMake also sets how the files are compiled. Some of that is written in the file, some is
not:

| CMake does | You need | Why |
| --- | --- | --- |
| C++17 | the same | It is what the library is written and tested for. Your engine stays C++20. MSVC's standard library is the same for both, so they can be linked together. |
| `/bigobj` | the same | Some of the files have more sections than an object file may normally have, and MSVC stops with `C1128`. |
| `/MP` | `multiprocessorcompile "On"` | It compiles several files at once. One at a time, 153 files take minutes. |
| `/DWIN32`, for every file, without a word in `CMakeLists.txt` | the define `WIN32`, on Windows | See below. |
| nothing | `/utf-8` | The sources are UTF-8, and four of them lack the mark that would tell MSVC so. |
| nothing | `linkoptions { "/IGNORE:4006" }` | About 200 functions are compiled twice, both times the same. Each would be a warning. |

**Predict:** the library has a struct with two more members when `WIN32` is defined. MSVC
does not define that name, only `_WIN32`. But `windows.h` does. One source includes
`windows.h` before the struct, and another uses the struct without it. Suppose you forget
the define. When do you notice, and how?

<details>
<summary>Check your answer</summary>

Not when you build. The compiler sees one file at a time, and each is right in itself.
The linker does not compare structs. So the program builds, and has two ideas of how
large that struct is. The first file you load makes one side write past the end of what
the other side has set aside, and the program crashes in `tinyusdz::io::MMapFile`, far
from the cause.

This is section 1's define that nobody notices. With `WIN32` set for the whole project,
every source agrees.

</details>

<a id="ch13-library"></a>

### Attempt CH13-library: compile what CMake would

Write the project `TinyUSDZ` in `premake5.lua`, between `ImGui` and `PillowFortEngine`.
GLFW's project is the pattern: `kind "StaticLib"`, `apply_vendor_settings()`, the files,
and the include path that the library's own sources need, `Vendor/TinyUSDZ/src`.

- It compiles exactly what `CMakeLists.txt` compiles with section 3's options: 149 `.cc`
  files and four others, 153 in all. (`image-loader.cc` stands in the lists twice.)
- It has the settings of the table above.
- Decide first how you name the files: 153 names, or patterns and a list of exceptions?
  Think of who reads this file later, and of the day when the pin moves.
- Whatever you leave out has its reason beside it.

**Acceptance:** Checkpoint 1.

**Transfer:** a year from now you move the pin. The new version has three more files in
`src/`, and one of them belongs to an option that you have off. What does your project
do, and how would you find out?

<details>
<summary>Hint 1: which way round is the shorter list?</summary>

In the four folders nearly every `.cc` file is compiled: 149 of 175. The 26 others are
the interesting ones. Premake has `removefiles`, which takes files out again that
`files` has found. The four that are not `.cc` files are easier by name.

</details>

<details>
<summary>Hint 2: finding the 26</summary>

Thirteen of them stand in `CMakeLists.txt` inside an `if` whose option is off, or in a
list that belongs to another library: `TINYUSDZ_C_API_SOURCES`. The other thirteen do not
stand in it at all. They are leftovers, and no build compiles them. PowerShell finds them,
from the root of the repository:

```powershell
$cmake = Get-Content Vendor\TinyUSDZ\CMakeLists.txt -Raw
$folders = "src", "src\core", "src\crate-path-utils", "src\tydra" | ForEach-Object { "Vendor\TinyUSDZ\$_" }
Get-ChildItem $folders -Filter *.cc | Where-Object { -not $cmake.Contains($_.Name) } | ForEach-Object Name
```

</details>

<details>
<summary>Hint 3: the four others, and one star or two</summary>

The four are `integerCoding.cpp`, `lz4/lz4.c`, `external/mikktspace/mikktspace.c` and
`external/fpng.cpp`, all below `src/`. In a pattern one `*` stays in its folder. `**` goes
into every folder below it, and `src/` has some that no build compiles. The compiler's
options belong under `filter "toolset:msc*"`, and `WIN32` under `filter "system:windows"`.

</details>

<details>
<summary>Worked solution: the project</summary>

```lua
-- TinyUSDZ v0.9.4 (Chapter 13). The sources are what TinyUSDZ's own CMakeLists.txt compiles for
-- the options in Chapter 13 section 3: every .cc in four folders and four bundled files by name,
-- less the 26 files CMake leaves out, 153 in all. Read CMakeLists.txt again when the pin moves.
project "TinyUSDZ"
    kind "StaticLib"
    language "C++"
    cppdialect "C++17"            -- what TinyUSDZ's CMake asks for; it is not tested as C++20
    apply_vendor_settings()

    files
    {
        -- TINYUSDZ_SOURCES (parsers, writers, schemas, the Stage) and the TINYUSDZ_WITH_TYDRA block
        -- (the scene-access helpers): globs, which premake expands when it generates (Chapter 01)
        "Vendor/TinyUSDZ/src/*.cc",
        "Vendor/TinyUSDZ/src/core/*.cc",
        "Vendor/TinyUSDZ/src/crate-path-utils/*.cc",
        "Vendor/TinyUSDZ/src/tydra/*.cc",

        -- TINYUSDZ_DEP_SOURCES for these options, named as CMake names them: Pixar's integer coding
        -- and LZ4 (USDC compression), MikkTSpace (Tydra's tangents), fpng (the built-in image
        -- loader's PNG writer). Its lz4-compression.cc is a src/*.cc, found above.
        "Vendor/TinyUSDZ/src/integerCoding.cpp",
        "Vendor/TinyUSDZ/src/lz4/lz4.c",
        "Vendor/TinyUSDZ/src/external/mikktspace/mikktspace.c",
        "Vendor/TinyUSDZ/src/external/fpng.cpp"
    }

    -- The globs' files that CMakeLists.txt does not compile for these options.
    removefiles
    {
        -- Compiled only when an option that is OFF here is ON (section 3's table)
        "Vendor/TinyUSDZ/src/c-tinyusd.cc",              -- TINYUSDZ_WITH_C_API; its own library
        "Vendor/TinyUSDZ/src/c-tinyusd-helpers.cc",      -- TINYUSDZ_WITH_C_API
        "Vendor/TinyUSDZ/src/c-tinyusd-tydra.cc",        -- TINYUSDZ_WITH_C_API
        "Vendor/TinyUSDZ/src/json-to-usd.cc",            -- TINYUSDZ_WITH_JSON
        "Vendor/TinyUSDZ/src/json-util.cc",              -- TINYUSDZ_WITH_JSON
        "Vendor/TinyUSDZ/src/json-writer.cc",            -- TINYUSDZ_WITH_JSON
        "Vendor/TinyUSDZ/src/usd-to-json.cc",            -- TINYUSDZ_WITH_JSON
        "Vendor/TinyUSDZ/src/pxr-compat.cc",             -- TINYUSDZ_WITH_PXR_COMPAT_API
        "Vendor/TinyUSDZ/src/subdiv.cc",                 -- TINYUSDZ_WITH_OPENSUBDIV
        "Vendor/TinyUSDZ/src/usdFbx.cc",                 -- TINYUSDZ_WITH_USDFBX
        "Vendor/TinyUSDZ/src/usdVox.cc",                 -- TINYUSDZ_WITH_USDVOX
        "Vendor/TinyUSDZ/src/zstd-compression.cc",       -- TINYUSDZ_WITH_ZSTD_COMPRESSION
        "Vendor/TinyUSDZ/src/tydra/wasm-runtime.cc",     -- TINYUSDZ_WITH_WAMR

        -- Named nowhere in CMakeLists.txt: leftovers that no build compiles
        "Vendor/TinyUSDZ/src/nanobind-bindinds.cc",      -- a Python binding; needs nanobind
        "Vendor/TinyUSDZ/src/prim-reconstruct-light.cc", -- does not compile
        "Vendor/TinyUSDZ/src/prim-reconstruct-skel.cc",  -- does not compile
        "Vendor/TinyUSDZ/src/tydra/json-export.cc",      -- compiles; nothing includes its header
        -- Pieces attribute-eval-typed-all.cc has absorbed: it instantiates the same templates
        "Vendor/TinyUSDZ/src/tydra/attribute-eval-typed-animatable-fallback-inst-array.cc",
        "Vendor/TinyUSDZ/src/tydra/attribute-eval-typed-animatable-fallback-inst-scalar.cc",
        "Vendor/TinyUSDZ/src/tydra/attribute-eval-typed-animatable-inst-array.cc",
        "Vendor/TinyUSDZ/src/tydra/attribute-eval-typed-animatable-inst-scalar.cc",
        -- An unfinished split of render-data.cc: four do not compile, and the texture one defines
        -- two of render-data.cc's functions a second time
        "Vendor/TinyUSDZ/src/tydra/render-animation-converter.cc",
        "Vendor/TinyUSDZ/src/tydra/render-index-builder.cc",
        "Vendor/TinyUSDZ/src/tydra/render-light-converter.cc",
        "Vendor/TinyUSDZ/src/tydra/render-mesh-merge.cc",
        "Vendor/TinyUSDZ/src/tydra/render-texture-converter.cc"
    }

    includedirs { "Vendor/TinyUSDZ/src" }

    -- CMake passes TINYUSDZ_WITH_TYDRA and FPNG_NO_SSE=1, but at this pin no source reads the
    -- first and fpng.cpp defaults the second to 1 itself (section 3). The one define that
    -- matters is one CMake passes without saying so: WIN32, below.

    -- CMake's default MSVC flags carry /DWIN32. io-util.hh gives MMapFileHandle two more members
    -- when WIN32 is defined, and windows.h defines it too, so without this io-util.cc (which
    -- includes windows.h first) and tinyusdz.cc disagree on the struct, and the first
    -- LoadUSDFromFile writes past it and crashes. Only TinyUSDZ's own sources include io-util.hh.
    filter "system:windows"
        defines { "WIN32" }
    filter {}

    multiprocessorcompile "On"     -- /MP: 153 heavy files; MSBuild /m alone builds them one at a time

    filter "toolset:msc*"
        buildoptions
        {
            "/bigobj",            -- TinyUSDZ's CMake sets it: some files exceed 2^16 sections (C1128)
            "/utf-8"              -- its sources are UTF-8, four of them without a BOM
        }
        -- For lib.exe, which warnings "Off" does not reach: 200 functions are defined twice, all
        -- identically (ascii-parser-basetype-typedarray.cc #includes ascii-parser-basetype.cc, and
        -- core/prim-enums.cc repeats three of prim-types.cc's), and each is an LNK4006.
        linkoptions { "/IGNORE:4006" }
    filter {}
```

**Names or patterns?** The 26 exceptions are the information. A list of 153 names would
repeat what the folder says anyway, and nobody would see what is missing from it, or why.

- **A path in `removefiles` that matches nothing removes nothing**, and premake does not
  say so. A misspelled line leaves its file in the build. Some of the 26 do not compile,
  and then you notice. Most compile and change the library without a word. Counting finds
  every one of them.
- **`lz4.c` in a C++ project** is compiled as C all the same. Visual Studio goes by the
  file's ending.
- **`linkoptions`** in a static library go to `lib.exe`, the program that packs the
  archive. The price of `/IGNORE:4006` is that a function defined twice in *different*
  ways would now be silent, too.
- **An empty `Vendor/TinyUSDZ`** finds nothing for the patterns, but the four named files
  stay in the project. So the build stops with `C1083: Cannot open source file`, and does
  not succeed without a `.lib` (Chapter 1, section 3's trap).

**The transfer.** With patterns, all three files would be in the build after the next
`GenerateProjects.bat`, without a word. (With 153 names, none of them would, and the linker
would miss what is in the two that you need.) The count tells you that something has
changed, and git tells you what, before you generate:

```bash
git -C Vendor/TinyUSDZ diff v0.9.4 <new-tag> -- CMakeLists.txt
git -C Vendor/TinyUSDZ diff --name-status --diff-filter=ADR v0.9.4 <new-tag> -- src
```

The first command shows the lists and options that changed, the second every file that was
added (`A`), deleted (`D`) or renamed (`R`). An added file stays if a list names it under
an option that is on. If not, it gets a line in `removefiles`, with the reason. Then count
again. The number to expect comes from the new lists.

</details>

### Checkpoint 1: the library by itself

Run `GenerateProjects.bat` and count what premake found:

```powershell
(Select-String -Path Build\Projects\TinyUSDZ.vcxproj -Pattern '<ClCompile Include=').Count
```

It must say `153`. Nothing uses the library yet, and F5 in VS Code builds only what the
program links. So let the program link it. In `SandboxGame`, the `links` line grows by one:

```lua
    -- TinyUSDZ is linked here, where the executable is made - PillowFortEngine is a
    -- static library and does not carry its dependencies. Its include directory is
    -- deliberately NOT here: SandboxGame never includes a TinyUSDZ header (Chapter 13).
    links { "PillowFortEngine", "GLFW", "ImGui", "TinyUSDZ" }
```

Then generate and build. The build must end without a warning, and
`Build/Artifacts/Debug/TinyUSDZ/TinyUSDZ.lib` must be there.

The first build takes a few minutes, or about a quarter of an hour with F5 in VS Code,
which compiles one file at a time. Read sections 5 to 8 meanwhile. Afterwards the library
is built again only when the pin moves, once for each configuration.

It is the heaviest build in this guide. `/MP` starts one compiler for each core, and these
files need a lot of memory. If your computer runs out of it, close other programs, or give
`/MP` a number: `buildoptions { "/MP2" }` in place of `multiprocessorcompile "On"`.

---

## 5. Who includes it, who links it, and the notices

Two projects have to do with TinyUSDZ. `PillowFortEngine` will hold `UsdImport.cpp`, the only
source that includes `<tinyusdz.hh>`. `SandboxGame` makes the executable. **Work it out:**
you have just let `SandboxGame` link the library. Why not the engine, whose code calls it?
And which of the two needs the path to its headers?

<details>
<summary>Check your answer</summary>

The engine is a static library, an archive of compiled files. Nothing is linked when it is
made. Its calls into TinyUSDZ stay open until there is an executable, and **the executable
links the library**.

A header is needed where a source includes it. So **the engine gets the include path**.

</details>

In the project `PillowFortEngine`, after its `includedirs` block:

```lua
    -- Chapter 13: only UsdImport/ includes TinyUSDZ. "External" because its headers are
    -- compiled inside our translation units, at our warning level, and are not ours to fix.
    externalincludedirs { "Vendor/TinyUSDZ/src" }
    externalwarnings "Off"
```

Why *external*? A library's headers are compiled inside your own file, at your warning
level, `/W4`. TinyUSDZ's headers were not written for that, and you would get warnings in
`UsdImport.cpp` that you can neither fix nor stop. `externalwarnings "Off"`, which is
`/external:W0` for the compiler, silences what it finds while it reads the headers from this
path.

**`SandboxGame` does not get the include path, and that is on purpose.** The rule is:
TinyUSDZ's types never leave `UsdImport/`. Section 6 has a trial that shows who watches over
it.

### `THIRD_PARTY_NOTICES.md`

You are about to pass on other people's work inside your program. TinyUSDZ's license,
Apache 2.0, asks two things for that: a copy of the license, and the copyright notices.
The file gets:

1. A row in its table:

   ```markdown
   | TinyUSDZ | `dc7684519883358379964a9e6f925969d7477df3` (tag `v0.9.4`) | <https://github.com/lighttransport/tinyusdz> | `Vendor/TinyUSDZ/LICENSE` |
   ```

2. `Vendor/TinyUSDZ` in the paragraph below the table, beside `Vendor/GLFW` and
   `Vendor/ImGui`.
3. A last section, `## TinyUSDZ license`. It holds the two copyright lines from
   `Vendor/TinyUSDZ/LICENSE`, the table of this chapter's Appendix, with a sentence that
   each of those licenses lies beside its code in `Vendor/TinyUSDZ`, and the full text of
   <https://www.apache.org/licenses/LICENSE-2.0.txt>, in a ` ```text ` fence.

The Appendix's table is there because TinyUSDZ brings code by others, and some of it ends
up in your `.exe`. Which parts? The folder listing would mislead you both ways: `miniz.c`
lies in `src/external/` and is not compiled, while a JSON library is, although the JSON
option is off. The compiler knows: `/showIncludes` lists what each source really
includes. It does not see what was pasted into the library's own files. A search for
`Copyright` and `license` finds that. None of them asks for more than its notice.

---

## 6. Where the program's files live: `Assets/`

Your program has to find `FirstStage.usda`, on your computer and on someone else's.
**Work it out:** the shaders had the same problem in Chapter 6, section 1. What was the
rule? And what is easier this time?

<details>
<summary>Check your answer</summary>

**Look beside the executable, never in the working directory**, which depends on who
starts the program. For that a build step has to put the files there. Shaders are
compiled on the way. These only need to be copied.

</details>

`Assets/` is the folder for everything that the program reads while it runs, except
shaders. `SandboxGame` gets one more build step, after its `links` line:

```lua
    -- Chapter 13: Assets/ is copied beside the executable after every build, so code
    -- finds it through executableDirectory() (Chapter 06), never the working directory.
    postbuildcommands { '{COPYDIR} "%{wks.location}/../../Assets" "%{cfg.targetdir}/Assets"' }
```

`{COPYDIR}` is premake's word for "copy a folder with all that is in it"; in Visual Studio
it becomes `xcopy`. The copy makes the build folder complete. It runs from anywhere, and
it is what you would hand to someone else.

Two traps come with it:

- **Visual Studio does not know about `Assets/`.** Change only a `.usda` file, press F5
  there, and it may find nothing to build, skip the step, and run with the old copy.
  Change something small in `Main.cpp` then, a space is enough, save it, and build. (Rebuild
  would do as well, but it compiles TinyUSDZ again, too.) F5 in VS Code builds by the command
  line and copies every time.
- **A file that you delete from `Assets/` stays in the copy.** `xcopy` adds and replaces,
  and never removes.

### The module's front door

**This is `Source/PillowFort/UsdImport/UsdImport.h`**, all that the rest of the program
sees of the module:

```cpp
// Source/PillowFort/UsdImport/UsdImport.h, inside namespace pf::usd_import.
// Deliberately includes no TinyUSDZ header, so nothing that includes this one
// needs TinyUSDZ's include directory.
#pragma once

#include "PillowFort/ErrorReporting/InitializationResult.h"

#include <filesystem>

namespace pf::usd_import {

// Load a .usda, .usdc, or .usdz file and log its stage metadata and prim tree,
// one line per prim. Nothing is kept.
InitializationResult LogUsdPrimTree(const std::filesystem::path& file);

} // namespace pf::usd_import
```

There is no TinyUSDZ in it. That is section 5's rule: whoever includes this header needs
no include path for the library. A missing or broken file is nothing unusual, so the
function returns Chapter 2's result and does not assert. (Free functions are camelCase
here. The few ways into this module are the one exception, so that they stand out.)

<a id="ch13-open"></a>

### Attempt CH13-open: open the file

Write `UsdImport.cpp`, and call the function from `main`. For now `LogUsdPrimTree` opens
the file and says so; the tree comes in section 8. From the library you need one function,
out of `<tinyusdz.hh>`:

```cpp
// In namespace tinyusdz. True when the file could be read; `stage` then holds all of it.
bool LoadUSDFromFile(const std::string& filename, Stage* stage,
                     std::string* warn, std::string* err,
                     const USDLoadOptions& options = USDLoadOptions());
```

- Put the call into a helper at file scope, `loadStage`, which takes the path and a
  `tinyusdz::Stage&`. Chapter 14 will use it as well.
- The library may have something to say about a file that it can read. That is the third
  argument, and it belongs in the log. When it cannot read the file, the result says which
  file, and why.
- `LogUsdPrimTree` logs the name of the file, without its folder, once it is open.
- `main` calls it right after `parseSettings`, for `Assets/Scenes/FirstStage.usda` beside
  the executable. If that fails, the program says so and runs on.
- `file.string()` turns a path into the `std::string` that the library wants. Section 13
  comes back to that.

**Acceptance:** Checkpoint 2.

**Transfer:** add `#include <tinyusdz.hh>` to `Main.cpp`. What will the compiler say, and
why do you want it to?

<details>
<summary>Hint 1: who keeps the stage?</summary>

The caller makes a `tinyusdz::Stage` and passes it in, because the caller is the one who
will walk through it. The stage owns everything that was read and gives it back in its
destructor. So an early `return` loses nothing.

</details>

<details>
<summary>Hint 2: the two strings</summary>

Both are empty when there is nothing to say. Look at the warning first, whether the file
was read or not. Then return a failure with the file's name and the error in it.

</details>

<details>
<summary>Hint 3: the call in <code>main</code></summary>

`vulkan_graphics::executableDirectory()` (in `ExecutableFiles.h`) gives the folder, and
`/` joins paths. It needs nothing from Vulkan and no window, so it can stand first.

</details>

<details>
<summary>Worked solution: the first <code>UsdImport.cpp</code></summary>

```cpp
// Source/PillowFort/UsdImport/UsdImport.cpp
#include "PillowFort/UsdImport/UsdImport.h"

#include "PillowFort/ErrorReporting/Log.h"

#include <tinyusdz.hh>      // LoadUSDFromFile, Stage, Prim, and every schema type

#include <format>
#include <string>

// File scope, above the namespace block. Chapter 14 calls it too.
static InitializationResult loadStage(const std::filesystem::path& file, tinyusdz::Stage& stage)
{
    std::string warning;
    std::string error;
    const bool loaded = tinyusdz::LoadUSDFromFile(file.string(), &stage, &warning, &error);

    if (!warning.empty())
    {
        Log::warning(std::format("TinyUSDZ: {}", warning).c_str());
    }
    if (!loaded)
    {
        return InitializationResult::failure(
            std::format("Could not load {}: {}", file.string(), error));
    }
    return InitializationResult::success();
}

namespace pf::usd_import {

InitializationResult LogUsdPrimTree(const std::filesystem::path& file)
{
    tinyusdz::Stage stage;
    if (auto result = loadStage(file, stage); !result) { return result; }

    Log::info(std::format("{} is open.", file.filename().string()).c_str());
    return InitializationResult::success();
}

} // namespace pf::usd_import
```

In `Main.cpp`, with `"PillowFort/UsdImport/UsdImport.h"` and
`"PillowFort/VulkanGraphics/ExecutableFiles.h"` among its includes, right after
`parseSettings`:

```cpp
    // Chapter 13's exit check: a hand-written stage's prim tree, printed once at startup.
    // A failure is reported, not fatal - nothing else depends on it yet.
    const auto firstStage = vulkan_graphics::executableDirectory() / "Assets" / "Scenes" / "FirstStage.usda";
    if (const auto result = usd_import::LogUsdPrimTree(firstStage); !result)
    {
        Log::warning(std::format("USD: {}", result.message()).c_str());
    }
```

**The transfer.** `C1083: Cannot open include file: 'tinyusdz.hh'`. `SandboxGame` has no
path to that header, so nobody can use one of the library's types there, not even by
accident. If this error comes one day without such a line in `Main.cpp`, then one of those
types has got into a header that `Main.cpp` includes. The mistake is in that header, and not
in `premake5.lua`. Take the line out again.

</details>

### Checkpoint 2: it opens

Add the two files, run `GenerateProjects.bat`, build, and start the program. The first
line in the console is

```text
[INFO] FirstStage.usda is open.
```

and everything else is as it was at the end of Chapter 12. Then break it twice:

1. In `Assets/Scenes/`, write `floot` for `float` in the line with `rotateY`. Build and
   run. Which line does the library name? What does it say about the word?
2. Put the word right again, and rename the file. Delete the old copy, too, in
   `Build/Artifacts/Debug/SandboxGame/Assets/Scenes/`. What does the program do?

Then undo both.

<details>
<summary>What it says</summary>

1. `USD: Could not load ...FirstStage.usda: Failed to parse USDA`, followed by a list of
   places in the library's own source. Read it from below. At the end stand the lines of
   *your* file, with a `>` before the wrong one and a `^` under the place. The entry above
   them says what is wrong: `Error at line 17, column 39`, and ``Unknown or unsupported
   primtive attribute type `floot``.
2. `USD: Could not load ...FirstStage.usda: Failed to open file.` The program starts all
   the same, because nothing needs this file yet.

The library is not strict about everything. Delete the last `}` of the file, and it reads
the scene without a word.

</details>

---

# Part 2 — What is in the file

## 7. USD in one page: stages, layers, prims, paths

> **Jump:** until now you made every vertex, transform and camera yourself, by your own
> rules. From here on they come from a file that someone else's tool has written, by *its*
> rules: which axis is up, how long a unit is, which way a triangle winds. Keep two things
> apart in this chapter and the next: **USD's model**, which is this chapter, and **the
> engine's scene graph**, Chapter 12's nodes. Chapter 14 turns the first into the second.

These are USD's words for what you have read already. They are the same in Blender, in
Pixar's library and in TinyUSDZ.

- **A layer is a file.** `.usda`, `.usdc` and `.usdz` are three ways to write the same
  thing (section 12).
- **A stage is what you get when you open one**, the scene as USD sees it. Large
  productions build one stage out of many layers (section 11). Here it is always one.
- **A prim is one thing in it**, a node of the tree. It has a name, a type, properties, and
  other prims below it.
- **A path** says where a prim is, written like the path of a file: `/World` is the first
  prim in ours. Prims use paths to point at each other. A mesh names its material that way.
- **`def` makes a prim.** You will also meet `class`, a pattern that other prims copy and
  that is never drawn itself (Chapter 19).

**Work it out:** what are the paths of the table's top and of the camera? And is `points`
a child of `Top`?

<details>
<summary>Check your answers</summary>

`/World/Geometry/Table/Top` and `/World/MainCamera`. `points` is not a child but a
**property** of `Top`. A prim's children are prims, and its data are its properties.

</details>

---

## 8. Typed schemas, attributes, relationships, and metadata

The word after `def` is a **schema**. It fixes which properties the prim has, of which
types, and what they mean. These four come first:

| Schema | What it is | What Chapter 14 makes of it |
| --- | --- | --- |
| `Xform` | A transform and nothing else: a group that moves what is below it | A node |
| `Scope` | A group *without* a transform, only for order | A node that does not move anything |
| `Mesh` | Points, faces, normals, texture coordinates | A node with a mesh |
| `Camera` | A lens: focal length, film size, near and far limit | A node with a camera |

A mesh or a camera may have a transform of its own as well. `MainCamera` has one. A prim
without a type, `def "Name"`, is allowed and acts like a `Scope`. A type that a program
does not know, such as a light before Chapter 16, still has its place in the tree.

Besides other prims, three kinds of things stand inside a prim:

- **An attribute** holds a value: `float focalLength = 35`. It has a type. Some types say
  what the numbers are for: `point3f`, `normal3f` and `texCoord2f` are three, three and
  two floats with a meaning. `[]` is an array. A `token` is a word out of a fixed
  list, such as `"Y"`. An `asset` is the name of a file, written between two `@`. `uniform`
  means that the value cannot change over time.
- **A relationship** holds paths: `rel material:binding = </World/Looks/Red>`. It links
  things without copying them.
- **Metadata** says how to read what it stands beside. It goes in parentheses: between
  the name of a prim and its brace, after an attribute, or at the top of the file.

**Work it out:** which kind is each of these pieces of the file?
`def Scope "Geometry"` · `doc = "Turned 30 degrees ..."` · `int[] faceVertexCounts = [4]` ·
`interpolation = "vertex"` · `uniform token[] xformOpOrder = [...]` · `upAxis = "Y"`

<details>
<summary>Check your answers</summary>

A prim. Metadata of the prim `Table`. An attribute of `Top`. Metadata of the attribute
`primvars:st`. An attribute, one that cannot change over time. Metadata of the file.

</details>

A prim can also carry **API schemas**, extra sets of properties on top of its type:
`prepend apiSchemas = ["MaterialBindingAPI"]`. Chapters 15 and 16 read them. (`prepend` puts
something in front of a list that another file may have begun.)

<a id="ch13-stage-report"></a>

### Attempt CH13-stage-report: the tree in the log

Let `LogUsdPrimTree` print every prim of the file, one in a line: its name, and its type
in parentheses. A child stands below its parent, two spaces further in, in the order of
the file. The first prims are two spaces in already, because they hang below the file.

TinyUSDZ gives you:

| Call | What you get |
| --- | --- |
| `stage.root_prims()` | the prims directly below `/` |
| `prim.children()` | the prims below a prim |
| `prim.element_name()` | its name, the last part of its path |
| `prim.prim_type_name()` | the word after `def`, empty if there is none |

**Acceptance:** Checkpoint 3.

**Transfer:** `Assets/Scenes/BlenderScene.usdc` was written by Blender, in the binary
format that no editor shows. Print it. What do you recognise?

<details>
<summary>Hint 1: a function that calls itself</summary>

One prim is one line, and then the same again for each of its children, one step deeper.
Chapter 12's `UpdateSubtree` goes through its tree in the same way.

</details>

<details>
<summary>Hint 2: what a child has to be told</summary>

How deep it is. A helper at file scope, `logPrim(prim, depth)`, passes `depth + 1` on.

</details>

<details>
<summary>Hint 3: a string of spaces</summary>

`std::string(n, ' ')` is a string of `n` spaces. `n` is a `size_t`, so an `int` depth
needs a cast at `/W4`.

</details>

<details>
<summary>Worked solution: walking the prims</summary>

```cpp
// File scope, above the namespace block. Depth first, so the log reads like the file.
static void logPrim(const tinyusdz::Prim& prim, int depth)
{
    Log::info(std::format("{}{} ({})", std::string(static_cast<size_t>(depth) * 2, ' '),
                          prim.element_name(), prim.prim_type_name()).c_str());

    for (const tinyusdz::Prim& child : prim.children())
    {
        logPrim(child, depth + 1);
    }
}
```

and in `LogUsdPrimTree`, after the line that says that the file is open:

```cpp
    for (const tinyusdz::Prim& root : stage.root_prims())
    {
        logPrim(root, 1);
    }
```

**The transfer.** Point the call in `main` at the other file for one run:

```text
[INFO] BlenderScene.usdc is open.
[INFO]   root (Xform)
[INFO]     Ball (Xform)
[INFO]       Sphere (Mesh)
[INFO]     Camera (Xform)
[INFO]       CameraData (Camera)
[INFO]     Ground (Xform)
[INFO]       Plane (Mesh)
[INFO]     MirroredCone (Xform)
[INFO]       Cone (Mesh)
[INFO]     Rig (Xform)
[INFO]       Crate (Xform)
[INFO]         Cube (Mesh)
[INFO]           Blue (GeomSubset)
[INFO]           Red (GeomSubset)
[INFO]     _materials (Scope)
[INFO]       Blue (Material)
[INFO]         Principled_BSDF (Shader)
[INFO]       Green (Material)
[INFO]         Principled_BSDF (Shader)
[INFO]       Grey (Material)
[INFO]         Principled_BSDF (Shader)
[INFO]       Red (Material)
[INFO]         Principled_BSDF (Shader)
[INFO]       Yellow (Material)
[INFO]         Principled_BSDF (Shader)
```

Every object from Blender is an `Xform`, and what it holds hangs below it: a mesh, the camera,
or another object. Two things are new. A `GeomSubset` names the faces of a mesh that have one
material (Chapter 14, section 13). And at the end stand the materials, each with its shader
(Chapter 15).

</details>

### Checkpoint 3: your tree

Build and run. Compare the log with the drawing that you made before section 1.

<details>
<summary>What it prints</summary>

```text
[INFO] FirstStage.usda is open.
[INFO]   World (Xform)
[INFO]     Geometry (Scope)
[INFO]       Table (Xform)
[INFO]         Top (Mesh)
[INFO]     MainCamera (Camera)
```

</details>

---

## 9. Primvars, interpolation, and transforms

This section needs no code. It is the part of USD that Chapter 14 turns into vertices and
matrices, and each half begins with a question that you can settle on paper.

### Primvars and their interpolation

A mesh has values that spread over its surface: texture coordinates, colors, normals. USD
calls such an attribute a **primvar**, and writes `primvars:` before its name.
`primvars:st` are the texture coordinates. Each primvar says how many values it has and
what they belong to. That is its **interpolation**:

| Interpolation | One value for each |
| --- | --- |
| `constant` | prim |
| `uniform` | face |
| `vertex` | point |
| `varying` | point, too |
| `faceVarying` | corner of a face |

(`uniform` is an unlucky word. Here it means "one for each face". Before an attribute it means
"does not change over time". The two have nothing to do with each other.)

(`varying` and `vertex` differ only on a **subdivision surface**. There the points are a
coarse cage, and splitting the faces again and again makes a smooth surface out of it.
Chapter 14 does not do that, so for it they are the same.)

**Work it out**, for a cube with 8 points and 6 faces:

1. Its normals are `uniform`, its colors `vertex`, its texture coordinates `faceVarying`.
   How many of each are in the file?
2. The mesh lists the corners of all its faces, one after the other, in `faceVertexIndices`.
   Take corner *i* of that list. It belongs to face *f* and uses point *p*. In an array
   called `values`, which element belongs to this corner, for each of the five?
3. The graphics card takes one index per corner, and that index picks position, normal
   and texture coordinate together (Chapter 11, section 3). How many vertices does it need
   for this cube?

<details>
<summary>Check your answers</summary>

1. 6 normals, 8 colors, 24 texture coordinates.
2. That is the whole rule Chapter 14 needs:

   | Interpolation | Number of values | The value at corner *i* |
   | --- | --- | --- |
   | `constant` | 1 | `values[0]` |
   | `uniform` | one per face | `values[f]` |
   | `vertex`, `varying` | one per point | `values[p]` |
   | `faceVarying` | one per corner | `values[i]` |

3. It needs 24. Three faces meet in each point, and each wants another normal there. A
   vertex has only one, so each face needs its own copy of the point.

</details>

`faceVarying` is what an exporter needs for a hard edge or a seam in a texture: two faces
share a point and disagree about it.

Three details that Chapter 14 comes back to. A primvar can be **indexed**: `primvars:st`
then holds the different values and `primvars:st:indices` says which one is meant, so the
value of element *e* is `values[indices[e]]`. Normals may be written as `normals` or as
`primvars:normals`, and the second one wins. And some programs name the texture
coordinates after Blender's UV map, and not `st`.

### Transforms are a list of operations

USD does not write a transform as a matrix. It writes a list of operations, each an
attribute, and one more attribute that names them in order. This is the table's:

```text
double3 xformOp:translate = (1, 0.5, 0)
float xformOp:rotateY = 30
uniform token[] xformOpOrder = ["xformOp:translate", "xformOp:rotateY"]
```

**The list reads like a product of matrices**: *translate · rotateY*, applied to a point.
So the last one acts first (Chapter 10, section 1). The table turns first, about its own middle,
which stays where it is, and then it moves. **Work it out:**

1. Swap the two names in the list. Where is the middle of the table's top now, and why? (+90°
   about Y turns +X to −Z.)
2. Chapter 10's `Transform` is *T · R · S*. Which list would that be?

<details>
<summary>Check your answers</summary>

1. At (0.87, 0.5, −0.5). Now it moves first, one unit along X, and then the turn swings it
   round the parent's Y axis: cos 30° = 0.87 along X, and sin 30° = 0.5 towards −Z.

   ![Two top-down views of a prim, with +Y toward you, the parent's x to the right and -z up. In the order written above, translate then rotateY (T · R), the prim turns 30 degrees about its own centre while that centre is at the origin, then moves to (1, 0.5, 0). Reversed (R · T), it moves to (1, 0.5, 0) first, then swings 30 degrees about the parent's Y axis, on a circle of radius 1 around the parent's origin, to (0.87, 0.5, -0.5). It ends turned the same way in both.](images/xform-op-order-from-above.svg)

2. `["xformOp:translate", "xformOp:rotateXYZ", "xformOp:scale"]`. Blender writes exactly
   that.

</details>

There are more operations: `scale`, a turn about each axis, three angles at once in any
order, `orient` for a quaternion, and `transform` for a whole matrix. An operation that
the list does not name does not count. `"!resetXformStack!"` at the start of a list means
"forget my parent's transform". And a list may say what a `Transform` cannot hold:
`["xformOp:scale", "xformOp:rotateZ"]` turns first and scales then, and an unequal scale makes
a shear of that (Chapter 12, section 5). Chapter 14 deals with all
of these.

---

## 10. Stage metadata: up axis, units, and time

The first line, `#usda 1.0`, says that this is a text file in USD's format 1.0. Then come the
three settings:

- **`upAxis`**, `"Y"` or `"Z"`. Both are in use. Maya and Houdini have Y up, Blender and
  3ds Max have Z up. Nothing else in the file tells you.
- **`metersPerUnit`**, how long a 1 is. `1` is a metre, `0.01` a centimetre.
- **`defaultPrim`**, the prim that another file gets when it asks for this one and names
  none. It does not limit what is drawn.

Your engine has +Y up and one unit per metre. So the first two are what Chapter 14 has to
convert, once, when it reads a file.

**Write the line.** Replace "is open" by a line with these three, before the tree:

```text
[INFO] FirstStage.usda: upAxis Y, metersPerUnit 1, defaultPrim "World"
```

`stage.metas()` gives you `upAxis`, `metersPerUnit` and `defaultPrim`. The first two know
what to answer when the file says nothing: their `get_value()` returns what the file says,
or else the library's own default. `tinyusdz::to_string`, from `<pprint-enum.hh>`, writes
an axis, and `defaultPrim` has a `str()`.

<details>
<summary>One way to write it</summary>

```cpp
#include <pprint-enum.hh>   // tinyusdz::to_string(Axis)
```

```cpp
    const tinyusdz::StageMetas& metas = stage.metas();
    Log::info(std::format("{}: upAxis {}, metersPerUnit {}, defaultPrim \"{}\"",
                          file.filename().string(),
                          tinyusdz::to_string(metas.upAxis.get_value()),
                          metas.metersPerUnit.get_value(),
                          metas.defaultPrim.str()).c_str());
```

</details>

### Checkpoint 4: what a file does not say

Run it; the first line is the one above. Then delete the whole block in parentheses at the
top of the file. **Predict** the line before you build and run. Then put the block back.

<details>
<summary>What it prints</summary>

```text
[INFO] FirstStage.usda: upAxis Y, metersPerUnit 1, defaultPrim ""
```

USD's own defaults are Y and a **centimetre**, 0.01. TinyUSDZ takes the Y, but a metre. So the
same file is a hundred times as large in one program as in the other, and nobody is told. Write
all three into every file that you make.

</details>

**Time.** An attribute that is not `uniform` can have a value for each moment,
`float xformOp:rotateY.timeSamples = { 0: 0, 24: 360 }`, and beside them one that belongs
to no moment, its **default**. This engine has no animation and always asks for the
default. If a file has only values in time, there is none, and the importer falls back to
what the schema says (50 mm for a lens) or to nothing. Blender writes defaults as long as
you do not export an animation.

---

## 11. Composition, and why this tutorial does none

USD's real strength is **composition**: building one stage out of many files. A layer can
lie on top of others, like layers in a picture. A prim can **reference** another prim, in
another file or in this one, which then appears in its place as if it had been written there.
Blender writes copies of an object that way. A **payload** is a
reference that is loaded only when asked for. And a **variant set** holds several versions
of a thing, of which one is chosen.

**This tutorial does none of it.** `LoadUSDFromFile` reads one file. Layers below it are
not read, a prim with a reference arrives empty, and what is inside a variant does not
appear at all. Only Chapter 19 takes one small step: it follows a reference to a prim in
the same file. Blender writes single files by default, and Chapter 14 says which settings
keep it that way. (TinyUSDZ can compose, by another call. At this pin that call loses the
`PointInstancer` prims which Chapter 19 needs.)

---

## 12. `.usda`, `.usdc`, `.usdz`

`LoadUSDFromFile` reads all of them, and looks at the content and not at the name:

| Ending | What it is | When you see it |
| --- | --- | --- |
| `.usda` | Text | Files written by hand, and files you want to look into. Slow and large for big meshes. |
| `.usdc` | Binary, compressed | What the tools write for real scenes. Fast. |
| `.usdz` | A zip, itself not compressed, with one of the others and its pictures | One file to hand on, on phones for instance. |
| `.usd` | One of the first two | When a file may change its format and keep its name. |

Write `.usda` while you learn: you can look at what the exporter did.

---

## 13. A folder called `Jürgen`

Your program has a bug that you may never see on your own computer. It is in
`file.string()`.

<a id="ch13-utf8"></a>

### Attempt CH13-utf8: file names in any language

Make a folder called `Jürgen` beside the executable, in
`Build/Artifacts/Debug/SandboxGame/`, and copy `FirstStage.usda` into it. Point the call
in `main` at the copy, for these runs only:

```cpp
const auto firstStage = vulkan_graphics::executableDirectory() / u8"J\u00FCrgen" / "FirstStage.usda";
```

(`\u00FC` is the ü. Written out like this it means the same however your editor saves
`Main.cpp`.)

**Predict** what the program says, then run it. Then try the same with a folder called 東京,
`u8"\u6771\u4EAC"`.

<details>
<summary>What it says, and why</summary>

With `Jürgen`: `Failed to open file.`, although the file is there. With 東京 the program does not
even start. (If your Windows is set to use UTF-8 everywhere, both open at once. The repair does no
harm then.) It comes from two facts:

- On Windows a path is kept in UTF-16. `string()` turns it into the **code page** of the
  system, an old table of characters that differs from country to country. If the table has no
  東, `string()` throws a `std::system_error`, which nothing here catches.
- TinyUSDZ expects a file name in **UTF-8**. There an ü is two bytes and not one.

</details>

Write a helper that gives the library what it expects, and use it wherever a path becomes
text.

**Acceptance:** Checkpoint 5.

**Transfer:** after the repair, rename the file in `Jürgen`, so that it is missing. In many consoles
the message now says `J├╝rgen`. Which of the two is wrong, your program or the console?

<details>
<summary>Hint 1: the path can do it itself</summary>

`std::filesystem::path` has one function for each kind of text. One of them is
`u8string()`.

</details>

<details>
<summary>Hint 2: why it does not fit at once</summary>

Since C++20 it returns a `std::u8string`, which is made of `char8_t`, and the library
wants a `std::string`. The bytes are the right ones. Only the type is not.

</details>

<details>
<summary>Hint 3: the same bytes, seen as <code>char</code></summary>

`reinterpret_cast<const char*>` on the first character, and the length. A `std::string`
can be made from these two. There are three places that need the helper: the call, the
message of a failure, and the file's name in the log.

</details>

<details>
<summary>Worked solution: <code>toUtf8</code></summary>

It goes first at file scope, above `loadStage`:

```cpp
// File scope, above the namespace block. TinyUSDZ takes UTF-8 file names and
// widens them itself on Windows; path::string() would convert to the ANSI code
// page instead and break any path with a character outside it.
static std::string toUtf8(const std::filesystem::path& path)
{
    const std::u8string utf8 = path.u8string();
    return std::string(reinterpret_cast<const char*>(utf8.c_str()), utf8.size());
}
```

`loadStage` uses it twice, for the library and for the message:

```cpp
    const bool loaded = tinyusdz::LoadUSDFromFile(toUtf8(file), &stage, &warning, &error);
```

```cpp
            std::format("Could not load {}: {}", toUtf8(file), error));
```

and `LogUsdPrimTree` once, where the line about the file begins:

```cpp
    Log::info(std::format("{}: upAxis {}, metersPerUnit {}, defaultPrim \"{}\"",
                          toUtf8(file.filename()),
```

**The transfer.** The console. The text is right, and it is UTF-8. The console shows each of its
bytes as a character of *its* old table. Type `chcp 65001` there before you start the program.
That number means UTF-8, and the ü is back.

The complete importer, with everything that later chapters add, is
the reference's `Source/PillowFort/UsdImport/UsdImport.cpp`.

</details>

### Checkpoint 5: Jürgen can open it, too

After the repair both folders give you the tree. Point `main` at `Assets/Scenes/FirstStage.usda`
again, and delete them.

These lines stay in `main` until Chapter 14, whose demo reads the same file, turns it into
nodes, and draws it.

---

## If something goes wrong

| Symptom | Likely cause |
| --- | --- |
| `C1083: Cannot open source file` for `fpng.cpp`, `mikktspace.c`, `integerCoding.cpp` and `lz4.c`, and for no other file of TinyUSDZ | The submodule is not checked out: `git submodule update --init --recursive`, then `GenerateProjects.bat` |
| Not 153 sources | A line in `removefiles` is misspelled, the project was generated before the submodule was there, or the pin has moved (section 4) |
| Errors in a file such as `prim-reconstruct-light.cc` or `render-light-converter.cc` | Its line in `removefiles` is missing or misspelled |
| `C1128: number of sections exceeded object file format limit` | `/bigobj` does not reach the TinyUSDZ project |
| About 200 times `LNK4006: ... already defined in ...` | `/IGNORE:4006` is missing from the project's `linkoptions` |
| The program crashes in `tinyusdz::io::MMapFile` at the first file | `WIN32` is not defined for the TinyUSDZ project (section 4) |
| `LNK2019` for `tinyusdz::LoadUSDFromFile` | `"TinyUSDZ"` is missing from `SandboxGame`'s `links` |
| `LNK2038: mismatch detected for 'RuntimeLibrary'` | The library comes from its own CMake, and not from your project (section 1) |
| Many warnings `C4244` from `list-op.hh` and other headers of the library | The engine has the path in `includedirs`, and not in `externalincludedirs` (section 5) |
| `LNK2019` for `stbi_load`, or `LNK2005` for a name that begins with `stbi_write_` or `stbir_` | Section 3, the last paragraph |
| `USD: Could not load ...FirstStage.usda: Failed to open file.` | `Assets/` was not copied (section 6), or the file is somewhere else |
| `upAxis Y` for a file that should have Z up | The file does not say `upAxis = "Z"`, or not in a way that the library accepted. Look for a `TinyUSDZ:` warning above the line |

---

## Exit check

- [ ] `git submodule status` lists
      `dc7684519883358379964a9e6f925969d7477df3 Vendor/TinyUSDZ (v0.9.4)`, without a `+`
      or `-` in front.
- [ ] A fresh clone still builds with three commands: the submodules, `GenerateProjects.bat`, and
      the build. The solution has five projects, TinyUSDZ has 153 sources, and Debug, Release
      and Dist build without a warning.
- [ ] The program prints the six lines first, started from the editor, from Explorer, and
      from a terminal in another folder.
- [ ] `THIRD_PARTY_NOTICES.md` has the new row, the license with its two copyright lines,
      and the table below.

---

## Appendix: bundled code compiled into `TinyUSDZ.lib`

What section 3's options compile into the library, and the license of each. This table
goes into `THIRD_PARTY_NOTICES.md`.

| Bundled code | Where | License |
| --- | --- | --- |
| LZ4 | `src/lz4/` | BSD 2-Clause (in `lz4.c`'s header) |
| MikkTSpace | `src/external/mikktspace/` | zlib-style (in `mikktspace.h`) |
| fpng | `src/external/fpng.cpp` | Unlicense (public domain), at the end of the file |
| stb_image, stb_image_write, stb_image_resize2 | `src/external/` | MIT or public domain, at the end of each file |
| `integerCoding` (from Pixar's USD) | `src/integerCoding.cpp` | Apache 2.0 with Pixar's trademark modification (in the file) |
| fast_float | `src/external/fast_float/` | Apache 2.0, MIT, or Boost (`LICENSE-*`) |
| dragonbox | `src/external/dragonbox/` | Apache 2.0 with LLVM exception, or Boost |
| optional-lite, expected-lite, span-lite (nonstd) | `src/nonstd/` | Boost Software License 1.0 |
| ghc::filesystem | `src/external/filesystem/` | MIT |
| glob | `src/external/glob/` | MIT |
| nlohmann/json | `src/external/jsonhpp/` | MIT |
| mapbox earcut, eternal | `src/external/mapbox/` | ISC |
| linalg | `src/external/linalg.h` | Unlicense |
| xxHash | `src/external/xxhash.h` | BSD 2-Clause |
| yyjson (header) | `src/external/yyjson.h` | MIT |
| atoi (jsteemann) | `src/external/jsteemann/` | Apache 2.0 |
| sRGB transform (Project Nayuki) | in `src/image-util.cc` | MIT (in the file) |
| Error messages of Windows (from llama.cpp) | in `src/io-util.cc` | MIT |
| base64 (René Nyffenegger) | in `src/str-util.cc` | zlib-style (in the file) |
| `sin_pi`, `cos_pi` (from Boost, John Maddock) | in `src/math-util.inc` | Boost Software License 1.0 |
| Parts of Pixar's USD | in `src/xform.cc`, `src/lz4-compression.cc`, `src/crate-format.hh` | Apache 2.0 with Pixar's trademark modification (in the files) |

---

Next: [14 — Importing USD Scenes](14-Importing-USD-Scenes.md)
