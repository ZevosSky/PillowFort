# 40 — Forests to the Horizon, page 2: five kinds of trees

> **The finished program.** You type this chapter into it, as it was on the day before. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Chapter 40's pages:** [1. Forests to the horizon](40-Forests-To-The-Horizon.md) · **2. Five kinds of trees** · [3. Leaves that glow](ForestsLeavesThatGlow.md) · [4. The sky
through a crown](ForestsTheSkyThroughACrown.md).

The island has 549,161 trees, and every one of them is an oak or a pine. On this page a
birch, a beech and a Scots pine join them. To plant the first of them takes three lines. But
the program knows in a dozen places that there are *two* kinds of trees, and most of these
places will not tell you so. You find them by what goes wrong. In between you write the rule
that says which tree stands where.

| Checkpoint | What you write | What you look at |
| --- | --- | --- |
| 6, in section 4 | Three lines | The edge of a wood, in the wind |
| 7, end of section 5 | A table with two rows | The same picture once more |
| 8, end of section 6 | Three rows more | A build that stops, and then the log |
| 9, in section 7 | One line that throws dice | A wood from above |
| 10, end of section 7 | The rule | The same wood, the beach, and the mountains |
| 11, end of section 8 | The same tree from afar | The pines in the west |
| 12, end of section 9 | One word, and one column more | The same picture, a third time |

**Form:** typed into the finished program, as it was on the day before this page; one CPU
test is supplied. Every line that changes is printed.

**Before you start.** The finished program has this page in it already. Go back to the day
before it. If you have changed anything in your `reference-main` folder, commit that first,
or `git switch` may refuse. Then, in this folder: `git switch -c my-trees d82b879`, and
`.\GenerateProjects.bat --tutorial-tests`. Delete the folder `DerivedData` beside the
program (in `Build/Artifacts/Release/SandboxGame/`), if there is one: its files would give
away what is to come. When you are done, commit your work, and `git switch reference-main`
brings you back. (If your rule in section 7 has numbers of its own, delete `DerivedData`
once more then.) Read on here and not in that folder: the guide in it is of that day, too.

**Vulkan idea:** the layer of an image is a coordinate, like `u` and `v`. How many layers
one image may have is a limit, and you have to ask for it (section 6).

**ROADMAP:** step 21+ — the `Horizon` demo's woods get five kinds of trees.

**Prerequisites:** [page 1](40-Forests-To-The-Horizon.md). (Chapter 41 does not need this page.) You meet again:

- from Chapter 37: the cells in which trees grow ([section 6](ObjectsLevelsAndTrees.md#6-where-the-forest-grows)) and the pool of near trees
  ([section 7](ObjectsLevelsAndTrees.md#7-a-pool-of-near-trees));
- from Chapter 39: a tree's three levels ([section 2](39-Plants.md#2-leaves-are-cards)), and the smooth stand-ins that
  throw far shadows ([section 4](39-Plants.md#4-far-trees-cast-their-stand-ins));
- from [Chapter 56](56-Everything-Bends.md) only this: the near trees bend in the wind.

**Where the code goes.** All files but the last two are in `Source/PillowFort/Demos/Horizon/`.

| File | What it does | Sections |
| --- | --- | --- |
| `TreeSpecies.h`, new | The table of the trees | 5, 6, 7, 9 |
| `Props.h`, `Props.cpp` | The trees near you | 4, 5, 7 |
| `Impostors.h`, `Impostors.cpp`, `ForestPopulationCache.cpp` | The trees that are pictures | 5, 6, 8 |
| `Terrain.h`, `Terrain.cpp` | What grows where | 7, 8 |
| `HorizonDemo.h`, `HorizonDemo.cpp` | The wind, the panel, and who is called when | 5 to 9 |
| `Shaders/Horizon/ImpostorTypes.h` | One number, for C++ and the shaders | 6 |
| `Tests/TutorialHarness/TreeSpeciesTests.cpp` | The supplied test: only the numbers at its top | 7, 9 |

Section 5 adds a file, so run `.\GenerateProjects.bat --tutorial-tests` again there.

---

## 4. A birch in every oak's place

Three new trees lie in `Assets/Scenes/Horizon/Plants/`: `BirchTree.usda`, `BeechTree.usda`
and `ScotsPine.usda`. They are built as Chapter 39's plants are, in three levels, and nobody
reads them yet.

Before you change anything, take a picture, to know later what the island looked like today.
Build in Release, and start the program like this. It draws 120 frames, keeps the last one,
and closes:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view Treeline --sky off --msaa 4 --width 1600 --height 900 `
    --fixed-dt 0.016666667 --frames 120 --coast-grass 0 --capture-output before.bmp
```

(`--fixed-dt` makes every frame equally long. So the wind has blown for two seconds, however
fast your computer is.)

<details>
<summary>To be on the safe side: a second picture</summary>

On some graphics cards one view may come out a little differently at each start. So take
another one now, with `--horizon-view "Forest floor"` and as `before-2.bmp`, because after
the next step the program of today is gone.

</details>

Now plant. `PLANT_FILES` in `Props.h` says which files are read. The new ones go to its end,
so that no old plant gets another number:

```cpp
inline constexpr std::array<const char*, 8> PLANT_FILES{
    "OakTree.usda", "PineTree.usda", "Bush.usda", "Fern.usda", "Flower.usda",
    "BirchTree.usda", "BeechTree.usda", "ScotsPine.usda",   // Chapter 40 section 4
};
```

And `SetLeafCards` in `Props.cpp` says which trees stand near you. There, for now, a birch
takes the place of the oak:

```cpp
    const std::array<uint32_t, 2> assets = cards ? std::array{ FindAsset("BirchTree"), FindAsset("PineTree") }
```

**Predict:** near you a tree is a mesh, and farther than about 500 m it is a picture. When a
gust comes over the grass, the trees bend as well. What will you see now: near you, on the
hills, and in a gust?

### Checkpoint 6: white trunks

Build, and start:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view "Wind edge" --sky sun --msaa 4
```

Wait until a gust has rolled past. Then open **Objects** under **Scene**, choose
**Treeline** in the list **Viewpoint**, and fly toward the wood.

<details>
<summary>What you see</summary>

- Near you stand birches. Each has the place and the turn that its oak had. (It is higher:
  15 m, where the oak had 12.)
- In the gust the grass lies down, and the birches stand like posts.
- At **Treeline** the near trees are birches, and everything beyond some 500 m is an oak.
  When you come close, an oak turns into a birch before your eyes.

</details>

So two parts of the program have not heard of your birch. Who are they?

**Work it out:** search the folder `Source/PillowFort/Demos/Horizon` for `OakTree`. Which
find makes which of the two faults? One more find will make a third fault as soon as the
second is repaired. Which one is it, and why will you hardly ever see it?

<details>
<summary>Check your answer</summary>

| Where | What it knows | The fault |
| --- | --- | --- |
| `HorizonDemo.cpp`, `RegisterPlantWind` | Who bends in the wind, and how tall each one is | Posts in the wind |
| `Impostors.cpp`, `Initialize` | Whose pictures are taken | Oaks on the hills |
| `Impostors.cpp`, `CollectCasters` | Whose smooth ball throws the shadow of a picture | A birch far away would have the shadow of an oak |

The third one is hard to see because all shadows end 250 m before you, and a picture stands
at least 490 m away. Its shadow reaches you only when the sun is low, or when the tree
stands high above you (page 1, section 3).

The other finds do no harm: the list of files, an error message, a text in the panel, and
the walls of leaves from Chapter 39.

</details>

`"OakTree"` is spelled right in each of these places. For the compiler it is a word between
quotation marks, and any word is as good as another. **So a name tells nobody that it is
wrong.** You find such a place by searching, or by a tree that stands like a post.

---

## 5. One table

You could write all five names into each of these places. That works until somebody plants a
sixth tree. So the names go into *one* table, and whoever wants to know asks the table.

**Work it out:** what has to stand in a row? Look at what the finds want to know. And look
at `SetLeafCards` once more: what does it plant while **Leaf-card trees** is off?

<details>
<summary>Check your answer</summary>

The finds want one thing, the name of the file. (Everything else about a tree is in its file.)

And with the box off, the pool plants the simple trees of Chapter 37, `Broadleaf` and
`Pine`. So a row also has to say which of these two stands in for its tree. For a birch that
is the broadleaf, for a Scots pine the pine.

</details>

The table begins with the two old trees and nothing else. First everybody learns to ask it.
The new trees come after that. Make the file `TreeSpecies.h`:

```cpp
///========================================================
/// @author Gary Yang
/// @brief  Chapter 40: the trees of the island, a row for each
/// @copyright (C) Gary 2026
///========================================================
#pragma once

#include "Horizon/ImpostorTypes.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>

namespace pf::demos::horizon {

// Whoever has to know how many trees the island has, or what they are called, reads the table below.
struct TreeSpecies
{
    const char* plant;   // Assets/Scenes/Horizon/Plants/<plant>.usda
    const char* plain;   // Chapter 37's tree in its place, while "Leaf-card trees" is off
};

inline constexpr std::array TREE_SPECIES{
    TreeSpecies{ "OakTree", "Broadleaf" },   // the first two stand in the order of TreeInCell's two kinds
    TreeSpecies{ "PineTree", "Pine" },
};
static_assert(TREE_SPECIES.size() == PF_IMPOSTOR_SPECIES, "every tree needs its pictures");

inline bool isTree(std::string_view plant)
{
    return std::any_of(TREE_SPECIES.begin(), TREE_SPECIES.end(), [&](const TreeSpecies& tree) { return plant == tree.plant; });
}

} // namespace pf::demos::horizon
```

(A `std::array` without a number counts its rows itself. Section 6 is about the
`static_assert` below it.)

**The pool.** In `Props.h` the include goes below that of `LevelOfDetail.h`, and the second
line takes the place of the old `m_treeAssets`:

```cpp
#include "PillowFort/Demos/Horizon/TreeSpecies.h"
```

```cpp
    std::array<uint32_t, TREE_SPECIES.size()> m_treeAssets{};   // section 7: by row of TREE_SPECIES (Chapter 40 section 5)
```

In `Props.cpp`, `Load` looked up two names itself. Now it asks `SetLeafCards`. This goes in
place of the line that begins with `m_treeAssets = {`:

```cpp
    SetLeafCards(false);   // section 7: Chapter 37's trees
```

And in `SetLeafCards` this loop takes the place of the two lines that made `assets`, your
birch among them:

```cpp
    std::array<uint32_t, TREE_SPECIES.size()> assets{};
    for (uint32_t species = 0; species < assets.size(); ++species)
    {
        assets[species] = FindAsset(cards ? TREE_SPECIES[species].plant : TREE_SPECIES[species].plain);
    }
```

**The pictures.** `CollectCasters` looked up two names in every frame. Once is enough:
`Initialize` has all three levels of each tree in its hands, and can write the third one
down. In `Impostors.h`, below `m_proxyBounds`:

```cpp
    std::array<uint32_t, IMPOSTOR_SPECIES> m_standIns{};   // Chapter 40 section 5: each tree's LOD2 mesh, which throws a picture's shadow
```

In `Impostors.cpp`, in `Initialize`, in place of the `if` that has `"OakTree"` in it:

```cpp
        if (!props.PlantMeshes(TREE_SPECIES[species].plant, levels))
        {
            return InitializationResult::failure(std::format("The far forest needs the plant {}.", TREE_SPECIES[species].plant));
        }
        m_standIns[species] = levels[2];
```

In `CollectCasters` take out the array `meshes` and the `if` below it. Further down, this
takes the place of the line that begins with `const uint32_t mesh = meshes[`:

```cpp
            const uint32_t mesh = m_standIns[static_cast<uint32_t>(instance.rotationKind.z)];
```

**The wind.** `RegisterPlantWind` in `HorizonDemo.cpp` writes down how tall each plant is,
because a tall tree bends farther than a fern. (Chapter 56 tells the rest.) The `for` with
the five names becomes:

```cpp
    std::vector<const char*> plants;
    for (const TreeSpecies& tree : TREE_SPECIES) { plants.push_back(tree.plant); }   // Chapter 40 section 5
    plants.insert(plants.end(), { "Fern", "Flower", "Bush" });
    for (const char* species : plants)
```

Further down in the same function, in place of the `if` with two names in it:

```cpp
        if (isTree(species))   // section 5: the trees' tallest
```

### Checkpoint 7: five files later

**Predict:** what does the island look like now? And how can you be *sure* of it?

<details>
<summary>Check your answer</summary>

It looks as it did before section 4, birches and all undone, because the table has only the
two old trees. Your eyes cannot be sure of that, and a computer can. Take the picture of
section 4 once more, under another name, and compare the two files, byte for byte.

</details>

Build, and do that:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Horizon --horizon-view Treeline --sky off --msaa 4 --width 1600 --height 900 `
    --fixed-dt 0.016666667 --frames 120 --coast-grass 0 --capture-output after.bmp
Get-FileHash before.bmp, after.bmp
```

Both have to have the same hash.

<details>
<summary>If the two hashes differ</summary>

First let the program make `after.bmp` twice. If even these two differ, it is not you: then
something in the picture hangs on the order in which your graphics card works. Compare the
second pair, `before-2.bmp` and the same view of today.

If they agree with each other, and not with `before.bmp`, look at them. Pines where the oaks
were: the two rows of the table are the wrong way round. No new `after.bmp`: read the log.

</details>

**A word for it:** to change how a program does something, and not what it does, is called
*refactoring*. Do it before the new thing comes, and never together with it. Then one hash
can tell you whether you broke something. Afterwards nothing can.

---

## 6. Five rows

Now the new trees, at the end of the table:

```cpp
    TreeSpecies{ "BirchTree", "Broadleaf" },
    TreeSpecies{ "BeechTree", "Broadleaf" },
    TreeSpecies{ "ScotsPine", "Pine" },
```

Build. **It stops.** What does it say, and how can it know that?

<details>
<summary>Check your answer</summary>

It says `every tree needs its pictures`, once for each file that reads the table. That is
the `static_assert` of section 5. It compares the number of rows with `PF_IMPOSTOR_SPECIES`,
and that is 2.

</details>

`PF_IMPOSTOR_SPECIES` stands in `ImpostorTypes.h`. It says of how many trees there are
pictures, and the two shaders of the far trees read it, too. A search for `OakTree` could
not find it, because it is a number and not a name. But a number can be compared. So this
time the compiler has found the place for you. The line becomes:

```c
#define PF_IMPOSTOR_SPECIES 5u
```

Build again. It stops once more, twice in `Impostors.h`. There C++ describes the uniform
block that these shaders read, and three `static_assert` watch over it. Two of them fail
now: where the last part begins, and how large the whole is.

**Work it out:** the block begins with 48 bytes. Then comes one `vec4` for each tree (the
middle and the width of its pictures). Then come two `vec4` for each picture (a scale for
each of its eight mip levels), and every tree has 56 pictures. Where does this last part
begin with five trees, and how large is the block? Try your sum with two trees first. There
it has to give 80 and 3,664.

<details>
<summary>Check your answer</summary>

A `vec4` has 16 bytes. So the last part begins at 48 + 16 · 5 = 128. A tree adds 56 · 2 · 16
= 1,792 bytes to it, so the block has 128 + 5 · 1,792 = 9,088 bytes.

</details>

In `Impostors.h` the two become:

```cpp
    static_assert(offsetof(Parameters, coverageScales) == 128);
    static_assert(sizeof(Parameters) == 9088);
```

### How many trees fit?

The pictures are the layers of two images, colors in the one and normals in the other. So
each image has 5 · 56 = 280 layers now. How many it may have is for each graphics card to
say. Vulkan 1.3 promises only 256. Nearly every card allows 2,048 or more. For a uniform
block, Vulkan promises 16,384 bytes.

**Work it out:** how many trees fit into 256 layers? How many into 2,048? How many into
16,384 bytes? And if you go on planting, on a card with 2,048 layers and no more than these
bytes: which limit do you meet first?

<details>
<summary>Check your answer</summary>

- 256 / 56: four trees. The fifth is already one too many.
- 2,048 / 56: 36 trees.
- (16,384 − 48) / (16 + 1,792): nine trees. So the block is full long before the layers are.
  (Vulkan 1.4 promises 65,536 bytes. Then both are full at 36.)

</details>

Say somebody has a card with 256 layers. **Nobody tells them, if you do not ask.** To call
`vkCreateImage` with more is not allowed, and only the validation layer would complain,
which a Release build does not have. So the program asks first. In `Impostors.cpp`, in
`Initialize`, below the line with `m_alphaToCoverage`:

```cpp
    // Chapter 40 section 6: every tree brings 56 layers. How many may one image have on this graphics card?
    constexpr uint32_t         layers = IMPOSTOR_AZIMUTHS * IMPOSTOR_ELEVATIONS * IMPOSTOR_SPECIES;
    VkPhysicalDeviceProperties device{};
    vkGetPhysicalDeviceProperties(m_context.physicalDevice, &device);
    if (device.limits.maxImageArrayLayers < layers)
    {
        return InitializationResult::failure(std::format("the trees' pictures need {} layers in one image, and this GPU allows {}.",
                                                         layers, device.limits.maxImageArrayLayers));
    }
```

And then? Until now the whole demo gave up when the far forest could not be made. An island
without far trees is still better than no island. In `Setup` in `HorizonDemo.cpp`, this
takes the place of the last line of the call to `m_impostors.Initialize`, the one that ends
with `return result; }`:

```cpp
                                                  m_regenerateImpostors); !result)
        {
            // Chapter 40 section 6: without the far forest, but not without the demo.
            Log::warning(std::format("No far forest: {}", result.message()).c_str());
            m_impostors.Shutdown();
        }
```

**What would you leave out, so that five trees fit into 256 layers after all?** Look at the
seven elevations of page 1.

<details>
<summary>Check your answer</summary>

The lowest one, from 65° below. Then 5 · 48 = 240 layers are left. To need this row you have
to look up at a far tree very steeply, from more than 40° below. On this island that can
happen with about ten trees of 549,161, and for them the next row would have to do.

</details>

### Checkpoint 8: 168 pictures more

**Predict:** what will be new in the wood now? And what in the log?

Build, and start with `--horizon-view Wood`. The first start takes longer: pictures of five
trees are taken, and each tree needs about a second.

<details>
<summary>What you see</summary>

- In the wood nothing is new. The new trees have pictures, and they would bend in the wind.
  But nobody plants them yet.
- In the log are nine lines more, with `15.00 m`. `RegisterPlantWind` asks the table as
  well, so it knows how tall the new trees are.
- `Impostor bake: generated` says how long the pictures took: 5.3 seconds in Release, on the
  laptop of page 1. The next start says `cache`, and 0.3 seconds.
- **Stats** says 46.7 MiB for **Atlas image**. It was 18.7.

To see what somebody with 256 layers would get, turn the `<` in your question round for one
run. The log says `No far forest: the trees' pictures need 280 layers in one image, and this
GPU allows 2048.` (Or whatever your card says.) The hills are bare, and everything else goes
on.

</details>

**How many draw calls do the far trees need from now on? And how can one draw show trees of
five kinds?**

<details>
<summary>Check your answer</summary>

One, as before (page 1, section 3). A tree is an instance, and one of the eight numbers that
it brings with it says whose pictures are its own. The shader makes the layer out of that:
(tree · 7 + elevation) · 8 + azimuth. Then it reads `texture(colors, vec3(uv, layer))`. The
layer is a third coordinate, beside `u` and `v`. So nothing has to be bound anew between a
birch and a beech, and to the graphics card it is all the same how many kinds there are.

For forty kinds of trees one image would be too small. Then a shader chooses among several
*images*, and has to say that its choice differs from pixel to pixel (`nonuniformEXT`).

</details>

---

## 7. Which tree stands here?

Chapter 37's `TreeInCell` is asked about every cell of 16 m, for the pool near you and for
the list of far trees. A cell draws its random numbers one after the other: where the tree
stands (two of them), how it is turned, how large it is, whether it is a broadleaf or a
pine, and last of all whether a tree grows here at all.

Now somebody has to say which of five trees it is. **Why not draw one more number in there,
right after broadleaf or pine? And why not at the very end of the same function?**

<details>
<summary>Check your answer</summary>

- In the middle, the number after it would become another one. And that one decides whether
  a tree grows here. So there would be a new forest, in other places.
- `TreeInCell` has a twin in GLSL. The shader that plants the ferns asks it where trees
  stand. Both have to be the same, line for line. So whatever you put into one goes into
  both, and no shader wants to know which tree it is.

</details>

So it gets a function of its own, with a row of random numbers of its own. First the rows of
the table get names. In `TreeSpecies.h`, above `TREE_SPECIES`:

```cpp
enum : uint32_t { OAK, PINE, BIRCH, BEECH, SCOTS_PINE };   // section 7: the rows below, by name
```

In `Terrain.h`, below `TreeInCell`:

```cpp
    // Chapter 40 section 7: which row of TREE_SPECIES that tree is. `position` is the one TreeInCell gives.
    uint32_t SpeciesInCell(glm::ivec2 cell, glm::vec2 position) const;
```

In `Terrain.cpp` the include goes below that of `Terrain.h`. The function goes to the end of
the file, above the line that closes the namespace. For now it throws dice:

```cpp
#include "PillowFort/Demos/Horizon/TreeSpecies.h"
```

```cpp
// Chapter 40 section 7: which row of TREE_SPECIES the tree of this cell is. The numbers are the cell's own once more, but
// another row of them (7 in place of 40503), so that none of TreeInCell's six moves.
uint32_t Terrain::SpeciesInCell(glm::ivec2 cell, glm::vec2 /*position*/) const
{
    uint32_t state = static_cast<uint32_t>(cell.x) * 2654435761u ^ pcgHash(static_cast<uint32_t>(cell.y) + 7u);
    return static_cast<uint32_t>(randomFloat(state) * float(TREE_SPECIES.size()));   // for now: any of them, anywhere
}
```

**The pool asks it,** when a box is ticked. In `Props.h` the first line takes the place of
the old `SetLeafCards`. The second goes below `m_treeAssets`:

```cpp
    void SetLeafCards(bool leafCards, bool moreKinds = false);
```

```cpp
    bool                    m_moreKinds = false;   // Chapter 40 section 7: SpeciesInCell says which tree; off, TreeInCell's kind
```

In `Props.cpp`, `SetLeafCards` begins with this line now:

```cpp
void Props::SetLeafCards(bool leafCards, bool moreKinds)
```

These three take the place of the `if` below the loop, with its braces, and of the
`m_treeAssets = assets;` that follows it:

```cpp
    if (assets == m_treeAssets && moreKinds == m_moreKinds) { return; }
    m_treeAssets = assets;
    m_moreKinds  = moreKinds;
```

And in `PlantTrees`, in place of the line with `m_treeAssets[kind]`:

```cpp
            const uint32_t species = grows && m_moreKinds ? terrain.SpeciesInCell(cell, position) : kind;   // Chapter 40 section 7
            SetAsset(slot, grows ? m_treeAssets[species] : NO_ASSET);
```

**The box,** and two places to look from. In `HorizonDemo.h`, in `PlantSettings`, after
`leafCards` (`true` is for now):

```cpp
    bool         moreKinds       = true;    // Chapter 40 section 7: five kinds of trees; off, two
```

In `HorizonDemo.cpp`, `FAR_FOREST_VIEWS` gets two more rows at its end. So the 4 in front of
it becomes a 6:

```cpp
    { "Pine coast", { 3650.0f, -1500.0f }, 90.0f, 60.0f, -14.0f },          // Chapter 40 section 7
    { "Mountain wood", { -1650.0f, -2150.0f }, 130.0f, 38.0f, -15.0f },
```

In `Record`, in place of the line with `SetLeafCards`:

```cpp
    m_props.SetLeafCards(m_plantSettings.leafCards, m_plantSettings.moreKinds);   // Chapter 39 section 1, Chapter 40 section 7
```

In `DrawPlantControls`, in place of the line with `"        Fern, Flower"`, and after the
box **Leaf-card trees**:

```cpp
        ImGui::TextUnformatted("        Fern, Flower, BirchTree,");
        ImGui::TextUnformatted("        BeechTree, ScotsPine");
```

```cpp
    pf::debug_panels::checkbox("More kinds of trees", &m_plantSettings.moreKinds);   // Chapter 40 section 7
```

### Checkpoint 9: dice

Build, and choose **Canopy**. You are 160 m above a wood. All five kinds are there. Then
choose **Pine coast**, and look at the trees by the sea. **What is wrong with these woods?**

<details>
<summary>What you see</summary>

It is the same mixture everywhere: at the edge of the wood and in its middle, on the beach
and in the mountains. A mountain pine stands 10 m above the sea, between a birch and a
beech. It looks like a park in which somebody has planted one of each.

A real wood has an edge, and groups, and trees that stand only where they like it.

</details>

### What each tree likes

- A **Scots pine** can live nearly everywhere. But on good ground others outgrow it. So it
  is left with what they do not want: dry sand, and rock. It needs much light.
- A **birch** needs much light, too. The wind carries its seeds far, and so it comes first
  to open ground: to the edge of a wood, and to slopes where only single trees stand.
- A **beech** bears shade, and makes it. It forms dense, dark woods.
- An **oak** lets more light through. In the lowlands it stands where the beeches do not.
- **In the mountains** it is cold. The oaks stay below, the beeches climb higher, and above
  them stand conifers. The old pine of the island has the shape of a fir, so the heights are
  its place.

And one thing holds for all: most seeds fall near the tree, even the birch's. So trees of
one kind stand together, in groups.

<a id="ch40-which-tree-stands-here"></a>

### Attempt CH40-which-tree-stands-here: a rule for five trees

Write `SpeciesInCell`, so that the woods follow these sentences. You need these numbers:

| Write this | And you get |
| --- | --- |
| `TexelHeight(texelOf(position, MAP_SIZE, m_heightmapSize))` | How many metres above the sea the tree stands |
| `ForestDensity(position)` | How likely it is that a tree grows in such a place, 0 to 1 |
| `valueNoise(position / 110.0f)` | A number from 0 to 1 that changes slowly. It takes about 110 m to become another one, so neighbors get nearly the same |
| `randomFloat(state)` | The next random number of this cell, 0 to 1 |

- Sand is a matter of height here: up to 10 m above the sea all ground is sand, and above 25
  m there is none. (Grass grows on it, so it does not look like sand.) The cold begins at
  250 m, and at 350 m it is cold everywhere.
- No border is a line. Between 10 m and 25 m the sand gets less and less, and so do the
  trees that like it. (`glm::smoothstep` does that.)
- A light place belongs to the birch, and in the mountains to the Scots pine.

**Acceptance:** the supplied test, `Tests/TutorialHarness/TreeSpeciesTests.cpp`. Near its
top set `PF_TEST_STAGE` to 1. While the numbers are your own, set `TREE_TEST_PAGE_NUMBERS`
to 0. It asks about two squares of the real island. Does anything but a Scots pine stand
below 10 m? Where less than half of the ground is wood, are more than half of the trees
birches or Scots pines? Of two neighbors, are more than 60 of 100 alike? And is no kind
missing?

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m /p:Configuration=Release /p:Platform=x64 /t:TutorialTreeSpeciesTests
.\Build\Artifacts\Release\TutorialTreeSpeciesTests\TutorialTreeSpeciesTests.exe
```

**Transfer:** an alder stands with its feet in the stream. Which number would you need for
it, and who on the island has it already?

<details>
<summary>Hint 1: light</summary>

"How likely a tree grows here" is another word for how dense the wood is. What does a small
number say about the light on the ground?

</details>

<details>
<summary>Hint 2: one question after the other</summary>

Each question draws a random number of its own, and whoever gets a yes has the tree: `if
(randomFloat(state) < chance) { return ...; }`. Begin with the sand, because it lets nobody
else in. Then the light, then the rest.

Two of the answers depend on the cold. So ask about it once, before all others, and keep the
answer in a `bool`.

</details>

<details>
<summary>Hint 3: groups</summary>

Let the chance of a beech hang on the number that neighbors share. Where it is large, nearly
every tree is a beech, and where it is small, hardly one.

If the mountains look like dice again: let the same number push the cold up, where it is
large and beeches stand. Take what it has above 0.5, make some hundred metres of that, and
subtract them from the height before you ask how cold it is.

</details>

<details>
<summary>Worked solution: <code>SpeciesInCell</code></summary>

This takes the place of the whole function:

```cpp
// Chapter 40 section 7: which row of TREE_SPECIES the tree of this cell is. The numbers are the cell's own once more, but
// another row of them (7 in place of 40503), so that none of TreeInCell's six moves.
uint32_t Terrain::SpeciesInCell(glm::ivec2 cell, glm::vec2 position) const
{
    uint32_t    state  = static_cast<uint32_t>(cell.x) * 2654435761u ^ pcgHash(static_cast<uint32_t>(cell.y) + 7u);
    const float height = TexelHeight(texelOf(position, MAP_SIZE, m_heightmapSize));
    const float light  = 1.0f - ForestDensity(position);   // where the wood is thin, light reaches the ground
    const float group  = valueNoise(position / 110.0f);    // nearly the same for neighbors: a tree's seeds fall near it

    // It gets cold higher up. But a group of beeches holds on higher than what stands beside it.
    const bool cold = randomFloat(state) < glm::smoothstep(250.0f, 350.0f, height - 350.0f * glm::max(group - 0.5f, 0.0f));
    if (randomFloat(state) < 1.0f - glm::smoothstep(10.0f, 25.0f, height)) { return SCOTS_PINE; }         // sand by the sea
    if (randomFloat(state) < glm::smoothstep(0.15f, 0.6f, light)) { return cold ? SCOTS_PINE : BIRCH; }   // light: the first to come
    if (cold) { return PINE; }
    return randomFloat(state) < glm::smoothstep(0.35f, 0.6f, group) ? BEECH : OAK;                        // shade
}
```

From the second question on a yes ends the function. So the sand is asked before the light,
and only what is left over is divided between beech and oak.

`350.0f * glm::max(group - 0.5f, 0.0f)` pushes the border of the cold up, by at most 175 m,
and only where the number is large. There beeches stand. So in the mountains beeches and
dark pines take turns, in groups. One number answers two questions here.

**The transfer.** You would need to know where water is. In Chapter 38 lines of soil lie
along the streams, and `GroundMaterials::WeightsAt` has the shares of all six kinds of
ground on the CPU. An alder would ask for soil, and it would have to ask before the birch.

</details>

### Checkpoint 10: a wood with an edge

If you want the same wood as on this page, take the page's function, and set
`TREE_TEST_PAGE_NUMBERS` back to 1. Then the test counts every tree. (With numbers of your
own it has 13 checks here, and 26 at the end.)

**Predict:** from **Treeline** you look at the edge of a wood. Who will stand in front?

Build, and look from **Canopy**, **Treeline**, **Pine coast** and **Mountain wood**. (All
this holds up to 490 m. Behind that stand the old oaks and pines.)

<details>
<summary>What you see, and what the test says</summary>

- **Canopy:** a light fringe of birches round the wood. Inside, oaks and beeches in groups,
  100 to 300 m wide.
- **Treeline:** birches in front, and grey beech trunks close behind them.
- **Pine coast:** the flat crowns of the Scots pines on the last few hundred metres before
  the beach.
- **Mountain wood:** dark pines, and between them light groups of beeches. Lower down there
  are oaks as well.

![The wood at Canopy from above, twice. In the upper picture the five kinds of trees are mixed evenly. In the lower one white-stemmed birches stand along the edge, and beeches and oaks in groups inside.](images/40-canopy-dice-and-rule.jpg)

```text
by the sea: OakTree 2625, PineTree 0, BirchTree 656, BeechTree 2622, ScotsPine 726; 82 % of the neighbors are alike
in the mountains: OakTree 202, PineTree 4213, BirchTree 380, BeechTree 1509, ScotsPine 962; 81 % of the neighbors are alike
PASS: the trees of the island, stage 1 (15 checks)
```

With the dice it was 20 % of the neighbors. That is what one of five means.

![Two maps of the same two kilometres of coast, one dot for each tree, colored by its kind. On the left the five colors are mixed evenly. On the right they lie in patches, birches line the edges of the woods, and only Scots pines stand near the beach.](images/two-maps-of-one-wood.svg)

</details>

**Look at the right map:** some borders between two groups are straight, and run exactly up
and down or across. Where do they come from? How did Chapter 37 keep its woods from having
such borders?

<details>
<summary>Check your answer</summary>

They come from the grid of the noise. `valueNoise` has its numbers at the corners of
squares, here 110 m wide, and mixes them in between. In Chapter 37 `ForestDensity` adds a
second noise, turned by 37°, so the two grids do not fall on each other. Two lines would do
the same here. This page leaves them out, because nobody sees the borders from the air.

</details>

---

## 8. The same tree from afar

Near you stand five kinds of trees, and behind 490 m still two. The far trees have to learn it, too.

Each of them has a record of eight numbers (page 1, section 3): its place and its size, the
sine and the cosine of its turn, its old kind, and a last number that has always been 0.
There the row of the table can go. **Why not write it over the old kind, and leave the last
number alone?**

<details>
<summary>Check your answer</summary>

Because somebody may untick the box. Then the program has to know what stood here before,
and nobody can tell that from the new tree. A Scots pine on the beach was an oak. A Scots
pine in the mountains may have been a pine.

</details>

In `Impostors.cpp`, in `Populate`, this takes the place of the `if` with `TreeInCell` and of
the two lines that begin with `Tree tree{`:

```cpp
                    const glm::ivec2 cell = m_firstCell + glm::ivec2(x, z);
                    if (!terrain.TreeInCell(cell, position, turn, scale, kind)) { continue; }
                    const uint32_t species = terrain.SpeciesInCell(cell, position);   // Chapter 40 section 8
                    Tree tree{ { glm::vec4(position.x, 0.0f, position.y, scale),
                                   glm::vec4(std::sin(turn), std::cos(turn), float(kind), float(species)) }, false };
```

From now on there are two answers to "which tree is this?", and which one counts depends on
the box. So one small function decides, and all others ask it. In `Impostors.h` it goes
below `RebuildBounds`, and what it needs to know goes below `m_standIns`:

```cpp
    // Chapter 40 section 8: the row of TREE_SPECIES that a tree is drawn as: its own, or with "More kinds of trees" off that of its old kind.
    uint32_t Shown(const Instance& tree) const { return static_cast<uint32_t>(m_moreKinds ? tree.rotationKind.w : tree.rotationKind.z); }
```

```cpp
    bool m_moreKinds = false;   // Chapter 40 section 8: the box, as Update got it last
```

**Work it out:** search `Impostors.cpp` for `rotationKind.z`. Three places read it. What
does each of them want to know about the tree? A fourth place hands the number on without
naming it. Which one is that, and who reads it then?

<details>
<summary>Check your answer</summary>

- `Update`: where the middle of its picture is, to measure how far away it is.
- `RebuildBounds`: how large a box has to be, so that its picture fits.
- `CollectCasters`: which smooth ball throws its shadow.

The fourth is `output[count++] = tree.instance;`, further down in `Update`. It copies the
whole record for the graphics card. There the shader reads whose pictures to take.

</details>

Now all four ask `Shown`. `Update` gets the box as one more parameter, first in `Impostors.h`:

```cpp
                                bool enabled, bool skyOn, bool coverage, bool moreKinds = false);
```

and then in `Impostors.cpp`:

```cpp
                                        bool enabled, bool skyOn, bool coverage, bool moreKinds)
```

The picture of a beech is wider than that of an oak. So when somebody ticks the box, all
boxes round the trees have to be worked out once more (page 1, section 3). In `Update`, in
place of the line `if (envelope != m_heightEnvelope)` and the brace below it:

```cpp
    if (envelope != m_heightEnvelope || moreKinds != m_moreKinds)
    {
        m_moreKinds = moreKinds;   // Chapter 40 section 8: the picture of a beech is wider than that of an oak
```

A little further down, in place of the line that begins with `const uint32_t kind =`:

```cpp
                const uint32_t kind = Shown(tree.instance);
```

The shaders stay as they are. For them the third number has always meant "whose pictures",
and so the copy for the graphics card says that. These two lines take the place of
`output[count++] = tree.instance;`:

```cpp
                output[count] = tree.instance;
                output[count++].rotationKind.z = float(Shown(tree.instance));   // the shader's number: whose pictures
```

In `RebuildBounds`, in place of the line that begins with `const uint32_t kind =`:

```cpp
            const uint32_t kind = Shown(instance);
```

In `CollectCasters`, in place of your line from section 5:

```cpp
            const uint32_t mesh = m_standIns[Shown(instance)];
```

In `HorizonDemo.cpp`, in `Record`, in place of the last line of the call to `m_impostors.Update`:

```cpp
            farForest, skyOn, m_plantSettings.alphaToCoverage, m_plantSettings.moreKinds); !result)
```

The list of all trees is also kept in a file, and whoever reads it back checks each number.
In `ForestPopulationCache.cpp` the include goes below that of `HorizonTypes.h`, and the
second line below the one that checks `rotationKind.z`:

```cpp
#include "Horizon/ImpostorTypes.h"
```

```cpp
            || tree.rotationKind.w < 0.0f || tree.rotationKind.w >= float(PF_IMPOSTOR_SPECIES)   // Chapter 40 section 8
```

### Checkpoint 11: the pines in the west

Build, and choose **Pines**. You are high in the west of the island, where hardly anything
grows but pines. **Is it right, what you see?**

<details>
<summary>What you see</summary>

Up to 490 m, yes: dark pines, and Scots pines where the wood is thin. Behind them the slopes
are full of oaks, up to where no tree grows any more.

![A mountain valley. Near the camera stand dark conifers and a few Scots pines with flat crowns. Behind them, from one line on, every slope is covered with round, light green oaks.](images/40-oaks-from-yesterday.jpg)

</details>

Your code is right. **So where do these oaks come from?** The log has one line about the
population of the far forest. What does it say? (And which tree is row 0?)

<details>
<summary>Check your answer</summary>

It says `Far forest population: disk cache`. So nobody has asked your rule. The list of
trees came out of a file, `DerivedData/forest-….bin`, and the program wrote that file in
section 6. At that time the last of the eight numbers was 0 for every tree, and row 0 is the
oak.

</details>

**What must have gone into the name of this file, then, and what not?** (Page 1, section 1
asks the same about the pictures: another name means another file.)

<details>
<summary>Check your answer</summary>

The heights of the island went in, the size of a cell, the pictures' own hash, and a
version. Your code did not. A program cannot see that its own rule has changed. Somebody has
to say so, by hand, and that is what the version is for.

</details>

In `Terrain.cpp`, in `LoadHeightmap`, it becomes a 2:

```cpp
        const uint32_t forestPlacementVersion = 2; // Increment when TreeInCell/ForestDensity/SpeciesInCell semantics change.
```

Build, and look again. The mountains have their pines. From **Mountain wood** the groups go
on to the horizon. And the log says `549161 deterministic trees`, and how long it took to
ask about all of them: 0.76 seconds on the laptop of page 1, and about 0.68 seconds before
you had a rule.

Remember that number. If you change your rule tomorrow, the near trees follow it at once.
The far ones follow only when the version goes up.

**Would you keep the kind of tree in that file at all?** To ask the rule about all trees
takes about a tenth of a second, at each start.

<details>
<summary>Check your answer</summary>

Both answers are good ones. In the file it costs no time, and somebody has to think of the
version. If it is worked out at each start, it can never be old. You have just seen the
price of the first answer.

</details>

### The other file

The pictures are kept in a file, too, and its name is made of everything that they are taken
from. The function that does this, `impostorSourceHash` in `ImpostorBaker.cpp`, goes through
the mesh of a tree: its corners, its triangles, and its parts. A part knows its material by
a number, and a material knows its picture by a number. **May these numbers go into the
name?**

<details>
<summary>Check your answer</summary>

No. Such a number says which place in a list something has, and every file that was loaded
before it moves it by one. Then a new fern would cost all trees new pictures.

What the number *points to* has to go in: the color, the threshold for the leaves, each byte
of the picture. Even the name of the material, because the baker turns no normals round if
it ends in `Leaf`. And if one of these things is forgotten, you get no error. You get an old
picture. (`ImpostorTests.cpp` changes them all, one after the other, and looks whether the
name follows.)

</details>

---

## 9. Off is off

### What the box does not know

Choose **Wind edge**. In **Plants**, tick **Bark bumps**, if it is not ticked. (Chapter 15,
[section 19](MaterialsTheHeightsInAPicture.md#19-the-islands-trees) says what it does.) Two birches stand before you. Fly between them, a little
to the right. Behind them stand beeches, with grey trunks. They stand in the shade of their own
crowns, and in the shade nobody sees a bump. So take the shadows away for a moment: choose
**Render**, open **Shadows**, and untick **Enabled**. Now fly round a trunk to its sunny side, up
to two or three meters, and look above all along its rims. **What is wrong with this bark?**

<details>
<summary>Check your answer</summary>

It is rough, as an oak's is. The bark of a beech is smooth.

Chapter 15 makes the bumps by a guess: what is dark lies deep. On a beech, what is dark is
moss, and a scar here and there. Its bark is 2° off flat on average. The guess makes 11° of
that.

(On the birch and on the Scots pine the guess does as much good as harm, so they keep it.)

</details>

So somebody has to say "no bumps for me". Without a table, that would have been one more
place with a name in it. With one, it is one more column. In `TreeSpecies.h`, in the
`struct`, below `plain`:

```cpp
    bool        smoothBark = false;   // section 9: no bumps out of its color (Chapter 15 section 19)
```

Only the beech's row says something about it. All others keep `false`:

```cpp
    TreeSpecies{ "BeechTree", "Broadleaf", true },
```

Below `isTree`:

```cpp
// Section 9: is this the bark of a tree that is smooth, whatever its color says?
inline bool isSmoothBark(std::string_view material)
{
    return std::any_of(TREE_SPECIES.begin(), TREE_SPECIES.end(),
                       [&](const TreeSpecies& tree) { return tree.smoothBark && material.starts_with(tree.plant); });
}
```

And in `RegisterProps` in `HorizonDemo.cpp`, in place of the line that begins with
`const bool      bumps`:

```cpp
        const bool      bumps = source.name.ends_with("Bark") && source.baseColorTexture.image != scene::NO_TEXTURE
                             && !isSmoothBark(source.name);   // Chapter 40 section 9
```

### Checkpoint 12: the two files once more

The box starts empty from now on, so that everything is as it was until somebody ticks it.
In `HorizonDemo.h`:

```cpp
    bool         moreKinds       = false;   // Chapter 40 section 7: five kinds of trees; off, two
```

In the test, set `PF_TEST_STAGE` to 2. Now it looks at all trees of the island. At five
places: do the pool and the far list name the same tree? And with the box off: is every tree
and every box what it was before this page? To make sure that it *could* see a difference,
it asks the same with the box on. Then 346,064 trees have to be others.

Build both, and start the test. In the program tick **More kinds of trees** and **Bark
bumps**, and look at a beech's bark, once more without shadows. Then take the picture of
section 4 for the third time, as `off.bmp`, and compare it with `before.bmp`.

<details>
<summary>What they say</summary>

```text
the whole island: 549161 trees, OakTree 167040, PineTree 51668, BirchTree 75088, BeechTree 212598, ScotsPine 42767
PASS: the trees of the island, stage 2 (29 checks)
```

And the two pictures have the same hash. (Between the lines of the test the far forest
writes its own, about its population and its boxes.)

</details>

### What it cost

Tick the box and untick it, at **Mountain wood**, and read in **Stats**: **Atlas image**,
**Far forest**, **Objects**, and under **Initialization** the line **Terrain bounds**, which
changes with each click. **Before you do that:** which of these depend on the box?

<details>
<summary>What we measured</summary>

On a laptop with an RTX 4060, in Release, at 1920 × 1080 with 4× MSAA:

| | Off | On |
| --- | --- | --- |
| Atlas image | 46.7 MiB | the same: all five have their pictures, whether you see them or not. Before this page it was 18.7 |
| Far forest | 2.12 ms | 2.30 ms. It is one draw call either way, but a beech is broad, and so the squares are 18 % larger on average |
| Objects | 1.17 ms | 1.32 ms. The number of triangles hardly changes, but there are more draw calls: five kinds of bark and leaves in place of two |
| Terrain bounds | | 0.2 seconds for each click, for the boxes round 549,161 trees |

So whoever leaves the box empty saves neither memory nor the longer first start.

</details>

### A sixth tree

**What would you have to touch for a spruce?** Make a list, without looking back. And then:
does your table rule this program, or does it only look as if?

<details>
<summary>Check your answer</summary>

1. `PLANT_FILES`: its file.
2. `TreeSpecies.h`: its row, and its name in the `enum`.
3. `ImpostorTypes.h`: the 5.
4. `Impostors.h`: the two sums.
5. `SpeciesInCell`: a question, to which the spruce is the answer.
6. `Terrain.cpp`: the version of the forest's file, if you have started the program before 5
   was done.
7. The supplied test: `TREE_TEST_PAGE_NUMBERS` 0, because its counts are those of five trees.

(And a text in the panel.) The table rules only those who read it. For everybody else you
have found three other ways on this page, and one place where nothing helps but your own
head:

| What knew that there were two | Who told you |
| --- | --- |
| A name, `"OakTree"` | Nobody. You searched for it, or you saw a post in the wind |
| A number, 2, and what somebody had worked out from it | The compiler, because a `static_assert` says what has to be equal |
| The layers of an image | The graphics card, because you asked it |
| A file from yesterday | Nobody. The log said where the trees came from |

</details>

<details>
<summary>If something goes wrong</summary>

| What you see | Where to look |
| --- | --- |
| No plants at all, only smooth trees. The log says `No plants:` | One of the eight files in `PLANT_FILES` was not found. Then the program does without all of them |
| Near you stands one tree, and from 490 m on another | The version of the forest's file (section 8). If you have changed your rule since: raise it, or delete `DerivedData` |
| Far trees at the edge of the window vanish too early | `RebuildBounds` still measures the old kind, or it does not run when you tick the box |
| The new trees stand like posts | `RegisterPlantWind` still has its old `for` |
| `static_assert` fails with 128 or 9088 | `PF_IMPOSTOR_SPECIES` is not 5 |

</details>

---

## Exit check

- [ ] Tick **More kinds of trees**, and fly toward the wood at **Treeline**. No tree changes
      its kind: a light, round crown stays one. Then tick **Show levels** and do it again,
      to see where the border is.
- [ ] In the rule, let the cold begin at 400 m and be everywhere at 500 m:
      `glm::smoothstep(400.0f, 500.0f, ...`. Build, tick **More kinds of trees**, and look
      from **Mountain wood**. The dark pines near you are gone, and oaks and beeches stand
      in their place. Behind 490 m the pines stand as before, and you know why. Put both
      numbers back.
- [ ] In the test, set `TREE_TEST_CONTROL` to 1. It puts a chessboard of five trees in place
      of your rule, and seven checks fail (five with numbers of your own). Put the 0 back.
- [ ] In the Debug build, with 4× MSAA, the validation layer stays silent while you tick and
      untick the box, change the window's size, and go to another demo and back. (Its first
      start takes about a minute, because it takes its own pictures.)

---

## Sources

- D. L. Kelly and A. Connolly, *A review of the plant communities associated with Scots pine
  (Pinus sylvestris L.) in Europe*, Investigación Agraria: Sistemas y Recursos Forestales,
  Fuera de Serie 1, 2000, pages 16 to 19: why the Scots pine stands on sand and rock.
- EUFORGEN, [silver birch](https://www.euforgen.org/species/betula-pendula), [Scots pine](https://www.euforgen.org/species/pinus-sylvestris), [beech](https://www.euforgen.org/species/fagus-sylvatica) and [pedunculate oak](https://www.euforgen.org/species/quercus-robur): light and shade.
- R. Hrivnák and others, [*Species Richness Pattern along Altitudinal Gradient in Central
  European Beech Forests*](https://doi.org/10.1007/s12224-013-9174-0), Folia Geobotanica 49, 2014, page 428: oaks below the beeches,
  firs and spruces above them.
- Vulkan, [Required Limits](https://docs.vulkan.org/refpages/latest/refpages/source/Required_Limits.html): 256 layers and 16,384 bytes. From Vulkan 1.4 on it is 2,048
  and 65,536. What cards allow: [gpuinfo.org](https://vulkan.gpuinfo.org/displaydevicelimit.php?name=maxImageArrayLayers&platform=windows). Of 2,940 reports from Windows, 2,925 say
  2,048 or more (read on 2026-12-26).
- The rule itself, its numbers and the groups that hold on higher are this guide's own.

Next in this chapter: [page 3, leaves that glow](ForestsLeavesThatGlow.md).

Next without page 3: [41 - Grass on the Island](41-Grass-On-The-Island.md).
