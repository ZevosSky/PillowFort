# 58 — Grass to the Horizon, page 4: how far the cards go

**Chapter 58's pages:** [1. Sections 1 to 3 — How much ground a field hides](58-Grass-To-The-Horizon.md) · [2.
Sections 4 and 5 — What the capture knows](GrassToTheHorizonBake.md) · [3. Sections 6 and 7 — The canopy](GrassToTheHorizonCanopy.md) · **4.
Sections 8 to 10 — How far the cards go**.

The canopy reaches the horizon, but the cards still end at 42 m. This page moves that edge
to where you do not notice it, and finds out what that costs.

The PowerShell window with the functions is still open. The test is at stage 5.

---

## 8. The hand-over

Call `Start-Horizon`, and look at the last cards. Up to there the grass has blades, and it
moves in the wind. Behind them it is smooth, and stands still.

By the arithmetic there is no edge. Cards and canopy always add up to the whole field. But a
card shows blades, and the canopy shows their average. How much of that you notice depends
on two numbers: how far away the cards end, and over how many metres they fade.

The first is a setting already, the reach. The second is not. The cards fade over their last
4 m, and this number belongs to the *blades*: it says over how many metres they change their
level of detail. So the cards get a number of their own, `reachFadeBand`.

<a id="ch58-hand-over"></a>

### Attempt CH58-hand-over: a fade of thirty metres

Say that the cards reach 120 m, and fade over the last 30 m.

1. **Predict:** what do the cards do between 90 and 120 m? What does the canopy do there?
   And their sum?
2. If `reachFadeBand` is 0, all must be as before: the band is `morphBand` then, and at
   least 1 m. Two places in the code need this rule. Which two? And what would you see if
   only one of them had it?
3. `GrassParameters` must keep its 720 bytes, and every old number in it must keep its
   place. Where does the new number go?

Write the rule in both places.

**Acceptance:** Checkpoint 14. The test looks at both places, and an older test looks at the
720 bytes.

**Transfer:** the band is a number of metres. What would a band of 30 m do with a reach of
42 m? What would you take there?

<details>
<summary>Hint 1: two who must agree</summary>

One makes the grass, and one draws what is missing. Both work with the density at each distance.

</details>

<details>
<summary>Hint 2: where they get it</summary>

The first calls `grassPopulationReach`. The second reads `reach.y` from its block. Who puts
it there?

</details>

<details>
<summary>Hint 3: a free place</summary>

Look for `padding` in `GrassTypes.h`.

</details>

<details>
<summary>Worked solution: one rule, in two places</summary>

**The prediction.** From 90 m on there are fewer and fewer cards. At 105 m half as many are
left, and these are fading. At 120 m there are none. The canopy takes over just as many. The
sum is always the whole field.

**The free place.** In `GrassTypes.h`, `padding5` is a number that nobody uses. It becomes

```cpp
    float reachFadeBand;    /* Chapter 58 section 8: metres of the cards' outer fade; 0 keeps max(morphBand, 1); still keeps clumpSize at 424 */
```

**The grass.** In `GrassClumpSource.h`, the last line of `grassPopulationReach` becomes

```cpp
    // Chapter 58 section 8: reachFadeBand widens the cards' outer fade, and the canopy reads the same schedule (the terrain's block
    // carries the band resolved); zero keeps the band this function had before, max(morphBand, 1).
    float band = grass.reachFadeBand > 0.0f ? grass.reachFadeBand : max(grass.morphBand, 1.0f);
    return grassScheduleReach(grass.maxDistance, band, groundDistance);
```

**The canopy.** In `CoastalArea.cpp`, in `makeGrassCanopyBlock`, the line that sets `block.reach`:

```cpp
    block.reach = { packed.maxDistance, packed.reachFadeBand > 0.0f ? packed.reachFadeBand : std::max(packed.morphBand, 1.0f), table.clumpsPerSquareMetre, table.cardArea };
```

If only the grass had the rule, the cards would fade from 90 m on, and the canopy would not
know. There would be a ring with too little grass around you, from 90 to 120 m. If only the
canopy had it, the same clumps would be there twice in this ring.

**The transfer.** The cards would begin to fade at 12 m, close to you, where you see every
blade. The fade is there to hide a change, and for that it must be far away. A quarter of
the reach is a good size, so about 10 m.

</details>

**The setting.** In `GrassField.h`, in `GrassSettings`, below `morphBand`:

```cpp
    float     reachFadeBand     = 0.0f;     // metres, Chapter 58 section 8: the cards' outer fade; 0 keeps max(morphBand, 1)
```

In `GrassField.cpp`, in `PackParameters`, below `.gustScale`:

```cpp
        .reachFadeBand   = settings.reachFadeBand,   // Chapter 58 section 8
```

Two comments speak of the band. In `CoastalArea.cpp` it is the second line of the comment
above `makeGrassCanopyBlock`:

```cpp
// grassPopulationDensity resolves it, and the cards' outer fade band as grassPopulationReach does (GrassClumpSource.h; Chapter 58 section 8 adds reachFadeBand).
```

In `GrassCanopyBlock.h` it is the two lines of `vec4 reach;`:

```cpp
    vec4 reach;          /* x maxDistance; y the cards' outer fade band as grassPopulationReach resolves it: reachFadeBand,
                            or max(morphBand, 1) where that is 0 (Chapter 58 section 8); z clumps per square metre; w the
                            card area, metres squared */
```

**The slider.** In `CoastalArea.cpp`, in `DrawControls`, below **Grass canopy**:

```cpp
    // Chapter 58 section 8: the cards' outer fade, widened so the canopy takes over smoothly; 0 keeps the morph band.
    debug_panels::sliderFloat("Card fade band", &m_grassSettings.reachFadeBand, 0.0f, 100.0f, "%.0f m", ImGuiSliderFlags_AlwaysClamp);
```

In `CoastalArea.h`, below `SetGrassReach`:

```cpp
    void SetGrassReachFade(float band) { m_grassSettings.reachFadeBand = band; }   // Chapter 58 section 8
```

In `HorizonDemo.h`, below its `SetGrassReach`:

```cpp
    void SetGrassReachFade(float band) { m_coastal.SetGrassReachFade(band); }   // --grass-reach-fade
```

**The new defaults.** In `Main.cpp`, in `LaunchSettings`, in place of the line with
`coastGrassReach`:

```cpp
    float                             coastGrassReach = 120.0f;  // Chapter 58 section 8: the cards run to 120 m, provisional (Gary, 2026-11-26)
    float                             grassReachFade = 30.0f;    // and fade out over their last 30 m (0 keeps the morph band); both until the laptop session
```

(The date and the laptop in these comments are notes for later. They say that both numbers
may still change.) In `parseSettings`, in the block for `--grass-wind` and its neighbors,
from its first line to the one that ends with `settings.coastGrassReach;`:

```cpp
        else if (key == "--grass-wind" || key == "--grass-geometry-pixels" || key == "--grass-proxy-pixels"
                 || key == "--grass-sun-elevation" || key == "--grass-sun-azimuth" || key == "--coast-grass-reach"
                 || key == "--grass-reach-fade")
        {
            float& target = key == "--grass-wind" ? settings.grassWind
                : key == "--grass-geometry-pixels" ? settings.grassGeometryPixels
                : key == "--grass-proxy-pixels" ? settings.grassProxyPixels
                : key == "--grass-sun-elevation" ? settings.grassSunElevation
                : key == "--grass-sun-azimuth" ? settings.grassSunAzimuth
                : key == "--coast-grass-reach" ? settings.coastGrassReach : settings.grassReachFade;
```

In `main`, the check of their ranges, from the line with `settings.coastGrassReach < 12` to
its message:

```cpp
        || settings.coastGrassReach < 12 || settings.coastGrassReach > 200
        || settings.grassReachFade < 0 || settings.grassReachFade > 100)
    {
        Log::error("Invalid grass options: use finite key/value pairs; switches 0/1, surface legacy/filtered/blades, wind [0,1], proxy px [2,40], geometry px [proxy+1,80], sun elevation [1,90], azimuth [0,360], coast reach [12,200], reach fade [0,100], work span 1 or 4.");
```

and below `horizonDemo.SetGrassReach(settings.coastGrassReach);`:

```cpp
    horizonDemo.SetGrassReachFade(settings.grassReachFade);
```

### Checkpoint 14: where is the edge?

Raise the stage a last time:

```cpp
#define PF_TEST_STAGE 6   // raised in each section of Chapter 58
```

Then run this test, and two older ones. The first of them knows every byte of
`GrassParameters`, and the second knows the names of its fields:

```powershell
Test-Canopy
foreach ($test in 'PlantWind', 'SettingRows')
{
    Build-Target "Tutorial${test}Tests" 'Debug'
    & ".\Build\Artifacts\Debug\Tutorial${test}Tests\Tutorial${test}Tests.exe"
}
```

The first ends with

```text
PASS: grass canopy, stage 6 (114 checks)
```

and the other two with a line that begins with `PASS:`, too.

Now call `Build-Program`. First start it with the ground as it was before this chapter, and
after that as it is now, where the cards go on to 120 m:

```powershell
Start-Horizon --grass-canopy 0 --coast-grass-reach 42 --grass-reach-fade 0
Start-Horizon
```

![Two strips of Horizon at Wind edge, one above the other, frame 90 of a walk along the view. Above, as before this chapter: blades and cards in front, then flat ground under the oaks. Below, at the defaults: the same blades and cards, and past them the meadow under the oaks has short grass and a darker, grassier colour reaching back to the trees.](images/58-wind-edge-walk.png)

(Above is the old ground, below the new one. An RTX 5090, a few steps into the walk of section 9.)

**Look for the edge.** In **Coastal area** pull **Card fade band** to 0, and back to 30. Do
you see a line at 120 m, once the cards end within 4 m? Then tick **Show canopy cover** and
do it again. **Predict** first: does the *cover* have a step there?

<details>
<summary>Check your answer</summary>

The cover has none, with either band. The canopy takes over exactly what the cards give up,
only faster or more slowly.

Whether you see a line in the *picture* is for you to judge.

</details>

---

## 9. What it costs, standing and walking

120 m of cards cost more than 42 m. And standing still does not show you all of it. The
grass is made anew in every frame, for wherever you are. When you walk, new tiles come in at
the edge. So you measure both.

For that you need a walk that is the same every time. Horizon has a few such flights, with
the flag `--horizon-route`. You add two that begin at whatever view is chosen: `walk` goes
straight ahead, at 3 m/s, and `turn` turns on the spot, by 6° in a second.

In `HorizonDemo.h`, right below `float m_routeTime = 0.0f;`:

```cpp
    // Chapter 58 section 9: the selected view as GoTo takes it, kept for the routes "walk" and "turn".
    struct StartView
    {
        glm::vec2 xz{ 0.0f };
        float     height = 0.0f;   // metres above the ground at xz
        float     yaw    = 0.0f;   // degrees
        float     pitch  = 0.0f;   // degrees
    };
    StartView m_startView;
    bool      m_haveStartView = false;
```

In `HorizonDemo.cpp`, below `constexpr float     VIEW_PITCH = glm::radians(-10.0f);`:

```cpp
// Chapter 58 section 9: the rates of the routes "walk" and "turn".
constexpr float     WALK_SPEED = 3.0f;   // metres a second: an easy walking pace
constexpr float     TURN_RATE  = 6.0f;   // degrees a second: a slow look around, 60 degrees in 10 s
```

In `Update`, above `else if (m_route == "coast-walk")`:

```cpp
        // Chapter 58 section 9: two routes from whatever view is selected. The grass is generated anew for
        // wherever the camera is each frame, so what a reach costs is measured while moving as well as
        // standing; with a fixed clock (--fixed-dt) two runs walk the same path.
        else if (m_route == "walk")
        {
            const float yaw = glm::radians(m_startView.yaw);
            const glm::vec2 heading(-std::sin(yaw), -std::cos(yaw));
            GoTo(m_startView.xz + heading * (WALK_SPEED * m_routeTime), m_startView.height,
                   m_startView.yaw, m_startView.pitch);
        }
        else if (m_route == "turn")
        {
            GoTo(m_startView.xz, m_startView.height, m_startView.yaw + TURN_RATE * m_routeTime, m_startView.pitch);
        }
```

(At a yaw of ψ the camera looks along (−sin ψ, −cos ψ) on the ground.) In `SelectView`,
below `m_route.clear();`:

```cpp
    m_haveStartView = false;   // Chapter 58 section 9: only a ground view below sets it; the Viewpoint and the plates have none
```

and in its loop, below `GoTo(view.xz, view.height, view.yaw, view.pitch);`:

```cpp
                m_startView = { view.xz, view.height, view.yaw, view.pitch };   // Chapter 58 section 9
                m_haveStartView = true;
```

In `SelectRoute`, in place of the first `if`:

```cpp
    if (name != "edge-sweep" && name != "aerial-orbit" && name != "forest-run"
        && name != "coast-walk" && name != "coast-orbit" && name != "coast-rim"
        && name != "walk" && name != "turn" && !name.empty())
    {
        return InitializationResult::failure(std::format("Unknown Horizon route: {} (edge-sweep, aerial-orbit, forest-run, coast-walk, coast-orbit, coast-rim, walk, turn).", name));
    }
    if ((name == "walk" || name == "turn") && !m_haveStartView)
    {
        // Chapter 58 section 9: these two start from a named view, at its height above the ground.
        return InitializationResult::failure(std::format("The route {} starts from a ground view (Wind edge, Coast and the others of --horizon-view); the Viewpoint and the plates have none.", name));
    }
```

<a id="ch58-cost"></a>

### Attempt CH58-cost: what grows most?

From the old ground to the new one, the graphics card has more to do for the cards, for
their shadows, for the pass that makes the grass, and for the canopy. **Predict** which of
these grows most, and which least. Then measure the whole frame four times: before and now,
standing and walking.

**Acceptance:** your four numbers from Checkpoint 15, with the name of your graphics card.
And what the new ground costs you.

**Transfer:** the pass that makes the grass has a timer of its own. On an RTX 5090 it said
0.005 ms for a reach of 42 m, the same for 120 m, and 0.3 ms for 160 m. But the frame as a
whole gets slower quite evenly. What do you think of that timer? And how would you find out
what the pass really costs?

<details>
<summary>Hint 1: the cards</summary>

In section 1 you have pulled the reach to 200 m. What happened to **Clump draw**?

</details>

<details>
<summary>Hint 2: the canopy</summary>

Every pixel of the ground walks back through the grass. Does that depend on the reach of the cards?

</details>

<details>
<summary>Hint 3: a timer</summary>

Two marks in the command buffer enclose a stretch of time. What else may the graphics card
be doing in that time?

</details>

<details>
<summary>Worked solution: the numbers of an RTX 5090</summary>

At **Wind edge**, 1920 × 1080, 4x MSAA:

| Median of 478 frames | standing | walking |
| --- | --- | --- |
| Before this chapter | 3.38 ms | 3.27 ms |
| Now: canopy, 120 m, a fade of 30 m | 4.41 ms | 4.28 ms |
| Now, but without the canopy | 4.16 ms | |

So the new ground costs 1.0 ms. Most of it is the cards. Drawing them took 0.95 ms at 42 m
and 1.63 ms at 120 m, when they did not fade yet, and their shadows grow with them. The
canopy is about 0.24 ms, whatever the reach. Least of all is the pass that makes the grass,
if you believe its timer.

At 60 frames per second there are 16.7 ms for everything. But this is a very fast card. On a
small one 120 m may be too much. The reach is a slider.

**The transfer.** Do not trust it, in either direction. A mark falls when all the work
before it is done. But the graphics card does several things at the same time. So the
stretch between two marks can hold work that belongs to others, and then the number is too
large. And a pass can run beside older work and be done before the first mark falls. Then it
seems to cost nothing. To find out, let the pass run twice in every frame, and see how much
longer the *whole* frame takes.

</details>

### Checkpoint 15: four numbers

Call `Build-Program`, and then:

```powershell
$cases = [ordered]@{
    'before-standing'  = @('--grass-canopy', '0', '--coast-grass-reach', '42', '--grass-reach-fade', '0')
    'before-walking'   = @('--grass-canopy', '0', '--coast-grass-reach', '42', '--grass-reach-fade', '0', '--horizon-route', 'walk')
    'default-standing' = @()
    'default-walking'  = @('--horizon-route', 'walk')
}
foreach ($name in $cases.Keys)
{
    $extra = $cases[$name]
    & ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe --demo Horizon --horizon-view "Wind edge" --msaa 4 `
        --width 1920 --height 1080 --present immediate --fixed-dt 0.016666667 --frames 600 --warmup 120 `
        --benchmark "Build\$name.csv" @extra
    $times = @(Import-Csv "Build\$name.csv" | ForEach-Object { [double]$_.gpu_render_ms } | Sort-Object)
    '{0}: median {1:N3} ms' -f $name, $times[[int][math]::Floor($times.Count / 2)]
}
```

It starts the program four times, and prints four lines. Is walking slower than standing on
your card? On the RTX 5090 it was not.

Then try the other route, with `Start-Horizon --horizon-route turn`. And try the walk from a
view that is not on the ground:

```powershell
.\Build\Artifacts\Release\SandboxGame\SandboxGame.exe --demo Horizon --horizon-view Viewpoint --horizon-route walk
```

It stops at once, and says why: `The route walk starts from a ground view ...`

---

## 10. What Chapter 58 does not do yet, and the exit check

The grass of the coast goes on to the horizon now: blades at your feet, then cards, then the
canopy. All three stand for the same field, and have the same light.

### What it does not do

**What do you notice?** Look at **Wind edge** and at **Coast**, with the canopy and without
it. Then go up, with **Back to the viewpoint** in the group **Camera**. Make a list, and
compare.

<details>
<summary>Check your list</summary>

- **Behind the cards the grass stands still.** The canopy does not move in the wind. It also
  has no height. It lies on the ground, throws no shadow, and does not stand out against the
  sky on a ridge.
- **Far away it is smooth.** Real clumps would leave gaps and tufts. An average has none.
- **It is a little too dark.** At **Wind edge**, 70 to 100 m away, it is 12 to 28 % darker
  than real blades would be. All three colors are, so it is more likely the light than the
  cover.
- **At the coast it is too thin between 30 and 60 m.** The canopy has only 60 to 75 % of the
  τ that real blades have there. The reason is not known. Perhaps the pictures of the clumps
  lose the thinnest blades. Perhaps it is that the clumps stand in a grid, one in every
  square, and so they leave fewer gaps than chance would.
- **The beach gets a green strip,** because the map lets grass grow on the dunes. And from
  the **Viewpoint** the meadows are greyer than before:

  ![Two strips of Horizon from the 1 km Viewpoint, one above the other, frame 90. Above, before this chapter: green meadows, brown soil lines and grey ridges, a pale beach line along the sea. Below, with the canopy: the same island, the meadows a greyer, more mottled green, and the pale beach line mostly gone under green.](images/58-viewpoint.png)

- **A ledge, and waves shorter than a piece,** are only half right. You saw that at Checkpoint 11.
- **Only Horizon has a canopy.** The Grass demo never asks for the copy.

</details>

### Exit check

Under [the hygiene every exit check assumes](../VulkanTutorial.md#conventions-every-chapter-uses):

- [ ] With all three flags the old picture comes back, to the byte. This must say `the same`
      fifteen times:

  ```powershell
  Compare-WithBefore 'Wind edge', 'Coast', 'Forest floor', 'Lone tree', 'Viewpoint' '--grass-canopy', '0', '--coast-grass-reach', '42', '--grass-reach-fade', '0'
  ```

- [ ] `Start-Horizon` shows grass as far as the horizon. Without **Grass canopy** the flat
      ground is back behind the cards. Without **Island grass** everything goes: blades,
      cards and canopy.
- [ ] **Predict,** then try it: in **Ground** untick **Ground materials**. Is there still a
      canopy? And in **Grass view**, does the canopy have a **Diffuse**? And a **Strip**?
- [ ] A Debug run at **Wind edge** and one at **Coast** say only what they said before the
      chapter: the notice about the settings of validation, and two
      `WARNING-Shader-OutputNotConsumed`.
- [ ] `Test-Canopy` ends with stage 6, with `GRASS_CANOPY_TEST_CONTROL` at 0 and all your
      mistakes put right.

<details>
<summary>Check your prediction</summary>

Without **Ground materials** there is no canopy. It needs their map, to know where grass
grows. **Diffuse** is one of four views that show a part of the light, and the canopy has
the same light, so it shows its part. **Strip** is about blades. There the canopy is not
drawn, and you see the plain ground.

</details>

(**Stream** and the Grass demo are not in the list of pictures. Even without any change, two
runs of them can differ in a few pixels. In the Grass demo that is because many blades are
written at the same time, and their order is not always the same.)

<details>
<summary>Which mistake is found by what</summary>

| The mistake | Who finds it |
| --- | --- |
| The middle piece of the cards' share used everywhere | stage 2 |
| Each texel divided by its alpha before the mean | stage 3 |
| A number in the wrong field of the block | stage 4 |
| The rows of the canopy added up from the roots, in the shader | nobody. The loop stands only there. (Control 3 shows it in the test's own loop.) |
| A piece under the ground that counts | stage 5 |
| A yes or no for each piece, on a hill that faces you | stage 5 |
| The way for level ground, where the ground falls away from you | stage 5 |
| A new field in `GrassParameters` in place of the free one | a `static_assert`, and the test of the plants' wind |
| The light as a function | the compiled shaders differ, and one or two pixels |
| A line of the canopy outside its `#ifdef` | the compiled shaders differ |
| **A** to **D**, the four barriers | validation, in a Debug build. **C** only with `--msaa 1` |
| No barrier before the CPU reads the copy | nobody |
| Cards that overlap and hide less than their share | nobody |
| A color that is a few percent wrong | nobody |

Three of these mistakes are built into the test, 1, 2 and 3 for `GRASS_CANOPY_TEST_CONTROL`:
the middle piece, the alpha, and the rows.

</details>

### Where to go from here

- **A picture of a whole patch,** with many clumps on it, could stand between the cards and
  the canopy. It would give the far grass its tufts and gaps back. [Chapter 48](48-Grass-In-The-Coastal-Pipeline.md) has named
  it already.
- **Height and wind.** If the canopy lay half a metre above the ground, it could stand out
  against the sky on a ridge. And the brightness of the gusts, which the cards have, could
  run on over the canopy.

If you have not done [43 — Waves to the Shore](43-Waves-To-The-Shore.md) yet, it is next. If you have,
return to the [routes](../VulkanTutorial.md#routes), and choose a branch.
