# 53 — Rolling Wind, page 3: seeing the wind

**Chapter 53's pages:** [1. Part 1 — A lean that answers](53-Rolling-Wind.md) · [2. Part 2 — Fronts that travel](RollingWindFronts.md) · **3. Part 3 — Seeing the wind**.

From close by the wind is there: fronts roll over the grass, every clump swings, and nothing
stands still. This page makes you see it from far away. What you need for it, and how the
checkpoints go on, stands on the [first page](53-Rolling-Wind.md).

# Part 3 — Seeing the wind (sections 6–7)

## 6. A gust you can see from far away

Run it from a little higher up:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --sky sun --msaa 4 --grass-view transition
```

Look at the grass 20 to 50 m away. It moves, if you look for it, but no gust crosses it. A
blade is about a pixel wide there, and the one next to it has the same green. In a real
field you do see the gusts from far away, as bands of lighter and darker grass. So it is not
the motion that you see. It is the light.

> **Jump:** until now the lean decided *where* a blade is. From here on it also decides
> *what color* it has. The fragment shader knows no fronts and no spring. It takes what the
> earlier shaders have found: the two angles of a blade, and the gust level.

### The Wind shading group arrives

This is the last group. You will move `gustBrightness` and `layLight`. The other two show
what they do when you set them to one end, once.

**1.** In `GrassTypes.h`, under the line with `swingStraighten`:

```glsl
    /* Wind shading */
    float gustBrightness;  /* how much a gust brightens and a lull darkens the grass */
    float layLight;        /* extra light from above a tip catches per unit of sin(lean) past the steady lean */
    float rootRoughness;   /* the root's roughness as a multiple of the tip's */
    float farHighlight;    /* share of the highlight kept where Legacy fade blends toward the ground (read only there) */
```

**2.** In `GrassSettings`, under the line with `swingStraighten`:

```cpp
    // Wind shading
    float     gustBrightness   = 0.4f;   // how much a gust brightens and a lull darkens the grass
    float     layLight         = 2.0f;   // extra light from above a tip catches per unit of sin(lean) past the steady lean
    float     rootRoughness    = 1.5f;   // the root's roughness as a multiple of the tip's
    float     farHighlight     = 0.5f;   // share of the highlight kept where Legacy fade blends toward the ground (read only there)
```

**3.** In `GrassField.h`, under the definition of `SWING_STRAIGHTEN_RANGE`:

```cpp
inline constexpr WindRange GUST_BRIGHTNESS_RANGE     { 0.0f, 1.5f };
inline constexpr WindRange LAY_LIGHT_RANGE           { 0.0f, 4.0f };
inline constexpr WindRange ROOT_ROUGHNESS_RANGE      { 1.0f, 3.0f };
inline constexpr WindRange FAR_HIGHLIGHT_RANGE       { 0.0f, 1.0f };
```

**4.** In `WIND_RESPONSE_SETTINGS`, under the row with `swingStraighten`:

```cpp
    // Wind shading
    PF_WIND_RESPONSE_ROW(gustBrightness,  GUST_BRIGHTNESS_RANGE,   2),
    PF_WIND_RESPONSE_ROW(layLight,        LAY_LIGHT_RANGE,         2),
    PF_WIND_RESPONSE_ROW(rootRoughness,   ROOT_ROUGHNESS_RANGE,    2),
    PF_WIND_RESPONSE_ROW(farHighlight,    FAR_HIGHLIGHT_RANGE,     2),
```

**5.** In `PackParameters`, under the line with `.swingStraighten`:

```cpp
        // Wind shading
        .gustBrightness  = clampTo(settings.gustBrightness, GUST_BRIGHTNESS_RANGE),
        .layLight        = clampTo(settings.layLight, LAY_LIGHT_RANGE),
        .rootRoughness   = clampTo(settings.rootRoughness, ROOT_ROUGHNESS_RANGE),
        .farHighlight    = clampTo(settings.farHighlight, FAR_HIGHLIGHT_RANGE),
```

**6.** In `drawGrassPanel`, after the **Blades** node and its blank line, with a blank line
after it. Only one of the three shading models of this grass, **Legacy fade**, reads **Far
highlight**. For the others the slider is grey, and says why when you point at it:

```cpp
            if (ImGui::TreeNode("Wind shading"))
            {
                windSlider("Gust brightness", &settings.gustBrightness, GUST_BRIGHTNESS_RANGE, "%.2f");
                windSlider("Lay light", &settings.layLight, LAY_LIGHT_RANGE, "%.2f");
                windSlider("Root roughness (x tip)", &settings.rootRoughness, ROOT_ROUGHNESS_RANGE, "%.2f");
                // Only Legacy fade blends far normals toward the ground, so only it reads Far highlight.
                ImGui::BeginDisabled(settings.surfaceModel != GRASS_SURFACE_LEGACY);
                windSlider("Far highlight (Legacy fade)", &settings.farHighlight, FAR_HIGHLIGHT_RANGE, "%.2f");
                if (settings.surfaceModel != GRASS_SURFACE_LEGACY && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                {
                    ImGui::SetTooltip("Only Legacy fade blends far normals toward the ground.");
                }
                ImGui::EndDisabled();
                ImGui::TreePop();
            }
```

**Count for the last time.** 592 + 32 × 4 = 720 bytes, and 32 rows. Change 704 to 720 in
`GrassTypes.h`, and 28 to 32 in `GrassField.h`. Under the assert for `frontSpeed`:

```cpp
    static_assert(offsetof(GrassParameters, farHighlight) == 716, "GrassParameters alignment drifted.");
```

In `GrassFragmentKernel.glsl`, after the line that declares `outColor`, eight numbers
without a slider:

```glsl
// Wind shading constants (Chapter 53).
const float GUST_DARKEN            = 0.14;   // how much a lull darkens the albedo at full Gust brightness
const float GUST_BRIGHTEN          = 0.22;   // how much a gust brightens it
const float SHEEN_ROOT             = 0.4;    // the sheen's size at the root, and the share it grows by toward the tip
const float SHEEN_TIP_GROWTH       = 0.6;
const float SHEEN_SUN              = 0.10;   // the sheen's reach into the sun's terms, and how much of it follows the wind against the view
const float SHEEN_SUN_DOWNWIND     = 0.08;
const float SHEEN_ALBEDO           = 0.04;   // the same in every light
const float SHEEN_ALBEDO_DOWNWIND  = 0.03;
```

<a id="ch53-see-the-gust"></a>

### Attempt CH53-see-the-gust: light that carries a gust

**Predict** first. Here are four ways to make a gust visible from 40 m:

1. Paint the grass lighter where a gust is.
2. Make the back of every blade paler than its front.
3. Let a blade that lies over catch more light from the sky.
4. Make the tips glossier.

Which of them would also make the meadow lighter in a steady wind, without any gust?

Then write two numbers, in `shadeGrass`.

- **The sheen**, `gustSheen`, from −1 to 1. In a gust the grass gets lighter, and in the swing back
  darker. It comes from the gust level, `bladeData.y`, and is largest at the tip. At the root it is
  `SHEEN_ROOT` of that, and it grows by `SHEEN_TIP_GROWTH` from there.
- **The lay light**, `layLightGain`: what the light from above is multiplied by. A blade
  that stands upright shows the sky its thin edge. One that lies over shows its side:
  leaning by an angle *a*, it turns |sin *a*| of its length up. (The shader has the sine and
  the cosine of *a* already, in `leanSineCosine`.) Take how much that is *more* than at the
  steady lean. Multiply it by `grass.layLight` and by how far up the blade the pixel is, and
  add 1. Light is never negative.

What must both of them be in a steady wind? For the lay light you need the steady lean once
more. This shader does not get it from anywhere, so work it out from the block.

**Acceptance:** put a steady wind into both, on paper, and compare with your own answer to
that. After that, checkpoints 9 and 10.

**Transfer:** a mown lawn has stripes, and they change places when you walk around it. Pale
is where the blades lean away from you, and dark where they lean toward you. This sheen only
gets weaker when you look into the wind. Which two of the eight numbers would you change, so
that it turns into its opposite? What would you see of a gust then, if you look straight
across the wind?

<details>
<summary>Hint 1: a sign</summary>

The gust level goes from 0 to 1, and is 0.5 at the steady lean. Bring it to −1 … 1.

</details>

<details>
<summary>Hint 2: the steady lean</summary>

It is `steadyLean` times the drag curve at the mean speed. You wrote that curve in section 2. This
shader does not include its header, but the formula has only two lines.

</details>

<details>
<summary>Hint 3: cards</summary>

`shadeGrass` runs for cards, too, and there `PF_GRASS_PROXY` is defined. A card leans by
`impostorLean` times the lean of the tips. So its steady lean is that much larger.

</details>

<details>
<summary>Worked solution: the sheen and the lay light</summary>

After the line that makes `albedo`:

```glsl
    // Chapter 53: a gust's sheen. Blades bent away from you show their paler backs, blades bent
    // toward you their darker fronts (a mown lawn's stripes), so a front reads as a band of light where its
    // motion is too small to see. bladeData.y is where the clump sits between a lull and a full gust.
    // Signed about the wind's mean lean, so the field's average colour does not change; tips bend most; a
    // little in every light, the rest only where the sun reaches (applied to the sun's terms below).
    vec2  lookXZ       = worldPosition.xz - frame.cameraPosition.xz;
    float downwind     = dot(lookXZ / max(length(lookXZ), 1e-4), grass.windDirection.xy);
    float gustSheen    = (2.0 * bladeData.y - 1.0) * (SHEEN_ROOT + SHEEN_TIP_GROWTH * clamp(bladeT, 0.0, 1.0));
    float gustSheenSun = 1.0 + gustSheen * (SHEEN_SUN + SHEEN_SUN_DOWNWIND * downwind);
    albedo *= 1.0 + gustSheen * (SHEEN_ALBEDO + SHEEN_ALBEDO_DOWNWIND * downwind);
```

The sheen has a part that is the same from every side, and a smaller one that follows the
wind. `downwind` is 1 when you look with the wind, and −1 when you look into it. At the tip,
in a full gust, the grass gets 7 % lighter in the first case, and 1 % in the second. In the
sun it is more: `gustSheenSun` is 1.18 and 1.02. That one waits for the sun's lines below.

After the line that works out `viewDistance`, with a blank line above it and one below:

```glsl
    // Lay light: a blade lying over by angle a turns |sin a| of its length up to the sky and a high sun, so the
    // light from above grows with the lean on either side of upright, most toward the tip. Zero at the steady lean (the
    // generation pass's, without the swell's breathing), so a steady wind gets no lay light.
    // The steady lean below is written in this order on purpose, (steadyLean * pressure) / (1 + pressure): the
    // generation pass writes steadyLean * (pressure / (1 + pressure)), which rounds differently. Do not call dragBend.
    float knee           = max(grass.dragKnee, GRASS_MIN_DRAG_KNEE);   // guarded as dragBend guards it
    float meanPressure   = (grass.windSpeed / knee) * (grass.windSpeed / knee);
    float meanSteadyLean = grass.steadyLean * meanPressure / (1.0 + meanPressure);
#ifdef PF_GRASS_PROXY
    meanSteadyLean *= grass.impostorLean;   // an impostor leans by impostorLean times its tip's lean
#endif
    float layLightGain = max(1.0 + grass.layLight * clamp(bladeT, 0.0, 1.0) * (abs(leanSineCosine.x) - sin(meanSteadyLean)), 0.0);
```

A tip that leans by 0.6 rad gets 1 + 2 × (0.565 − 0.095) = 1.94 times the light from above.
One that stands upright gets 0.81. The drag curve is written out here, because this shader
does not include `GrassWindSource.h`. (Its comment says that the order of the factors is
meant so. And section 5's swell is missing, because only the compute pass knows it.)

**The prediction.** The second and the third. A steady wind lays every blade over, so all of
them catch more light from the sky. And if you look with the wind, all of them show you
their pale backs. The paint does nothing where no gust is. And glossier tips shine in a calm
as well, so it is not the wind that makes them lighter.

So whatever comes from the lean has to be measured from the steady lean, and not from
upright. Then in a steady wind the sheen is 0, and the lay light multiplies by 1. (The soft
stop is left out of it here. So in a steady storm the tips get a little too dark.)

**The transfer.** `SHEEN_ALBEDO` and `SHEEN_SUN`, the parts that are the same from every
side. Set them to 0, and only the part that follows the wind is left. Across the wind
`downwind` is 0, so there you would see no sheen at all. What is left of a gust is its lay
light, and the brighter grass that comes next.

</details>

### The other three

**Brighter grass.** The sheen is strongest at the tips and in the sun. This line works
everywhere, also in the shade. It goes right below the sheen:

```glsl
    // On top of the sheen, a gust brightens the grass and a lull darkens it, from every side (the sheen needs
    // the wind's direction against the view). bladeData.y is the gust, 0.5 at the steady lean; impostors carry the same.
    albedo *= mix(1.0 - GUST_DARKEN * grass.gustBrightness, 1.0 + GUST_BRIGHTEN * grass.gustBrightness, bladeData.y);
```

At the default of 0.4 a full gust makes the grass 9 % lighter, and a lull 6 % darker. (In a
steady wind it is 1.6 % lighter. That is the price. With the slider at 0 it is gone.)

**Glossier tips.** The root of a blade stands in the shade, and may be rougher. The tips
shine, and the gusts move them. (The talk about *Ghost of Tsushima* has this, too.) In the
block of the sun, in place of the line that begins with `float roughness =`:

```glsl
        // Glossier toward the tip, so a bent blade's highlight is brightest there (rootRoughness: the root's roughness, as a multiple of the tip's).
        float roughness = max(grass.roughness * mix(grass.rootRoughness, 1.0, clamp(bladeT, 0.0, 1.0)), MIN_ROUGHNESS);
```

**A normal that leans,** for **Legacy fade** only. Far away, that model turns every normal
into the ground's. But the ground does not lean, so no gust could move a highlight there.
Now the ground's normal is tipped by the lean of the grass. In `if (far > 0.0)`, in place of
everything from `#ifdef PF_GRASS_ISLAND` to `#endif`:

```glsl
        // Toward the ground's normal tipped downwind by the lean, so far away a gust still turns the highlight,
        // instead of every pixel facing the same way. A rotation about up x wind, the axis applyWind turns the blades
        // about: the canopy's own shear (grassClumpLeanNormal) keeps a flat ground's normal pointing up whatever the lean.
#ifdef PF_GRASS_ISLAND
        vec3 farNormal = groundNormal;
#else
        vec3 farNormal = terrainNormal(worldPosition.xz, grass.terrainShape);
#endif
        vec2 windDirection2 = grass.windDirection.xy;
        if (dot(windDirection2, windDirection2) > GRASS_CALM_WIND)   // calm: the wind direction may be zero
        {
            vec3 leanAxis = grassLeanAxis(windDirection2);
            farNormal = normalize(grassRotateAboutAxis(farNormal, leanAxis, leanSineCosine));
        }
        normal = normalize(mix(normal, farNormal, far));
```

And that model used to take the highlight away completely. In the block of the sun, the line
that begins with `highlight *=` leaves a share of it:

```glsl
        highlight *= mix(1.0, grass.farHighlight, far);   // section 6: a pixel-sized blade's highlight is sparkle; farHighlight keeps a share of it
```

**Into the colors.** The two lines that make `color` and `ambientColor` become

```glsl
    vec3 color   = albedo * occlusion * ambient * layLightGain;
    vec3 ambientColor = color, diffuseColor = vec3(0), throughColor = vec3(0), specularColor = vec3(0);
```

and in the block of the sun the four from `diffuseColor =` to `color +=`:

```glsl
        diffuseColor = irradiance * shadow * albedo * occlusion / PI * diffuse * gustSheenSun * layLightGain;
        throughColor = irradiance * shadow * albedo * occlusion / PI * grass.translucency * through * gustSheenSun;
        specularColor = irradiance * shadow * highlight * diffuse;
        color += diffuseColor + throughColor + specularColor;
```

(Light that shines through a blade does not care how the blade lies, so it gets only the sheen. The
highlight gets neither, because it follows the normal.)

**The lean of a card.** A card has no blades of its own, and so no angles either. It gets a
variable for the sine and the cosine of its lean. After the line that begins with
`vec3 worldPosition, worldNormal`:

```glsl
vec2 proxyLeanSineCosine = vec2(0.0, 1.0);   // sine and cosine of the impostor's lean; GrassClumpRuntime.glsl sets it beside the normal
```

and in `shadeGrass`, above the first `#else`:

```glsl
    vec2 leanSineCosine = proxyLeanSineCosine;
```

### Checkpoint 9: what is wrong far away?

Build, and run it from higher up, as at the beginning of this page. The gusts cross the
grass near you as bands of light. **But follow one of them away from you. And compare the
grass near you with the grass 40 m away.** What is wrong? (In the panel, under **Debug**,
**View** has an **LOD**. The cards are pink there.)

<details>
<summary>Check your answer</summary>

Where the cards begin, the band loses most of its light, and all of the grass gets darker.
Nobody has said yet how far a card leans. The variable begins with a sine of 0 and a cosine
of 1, and that is upright, so the light treats every card as if it stood upright in the
wind. Its tips get 1 − 2 × 0.114 = 0.77 of the light from above, in every gust and in every
lull.

</details>

### The three lines that were missing

`clumpWorldNormal` has the card's clump in its hand, and `windFade.xy` is its lean. In
`GrassClumpRuntime.glsl`, at the beginning of that function:

```glsl
#ifdef PF_GRASS_PROXY
    proxyLeanSineCosine = clump.windFade.xy;   // shadeGrass tilts the far normal by the lean this clump is drawn in
#endif
```

(Other shaders include this file as well, and they have no such variable. That is what the
`#ifdef` is for.)

### Checkpoint 10: a band of light

Build, and look 20 to 50 m away. The wind blows away from you here. A broad lighter band
goes with it, often with a darker one behind it. It travels as fast as the fronts, at 5.5
m/s. In motion you see it at once. In a still picture it is faint:

![Two wide frames of a grass field with sky above. The top has broad lighter yellow-green bands in the middle distance; the bottom is more even.](images/53-band-lit.png)

Above is this chapter. Below is the same moment with `gustBrightness=0` and `layLight=0`.
Every blade stands at the same place in both.

**Work it out** before you try it: let the wind blow toward you. In the sun the sheen gives
2 % more light then, and not 18. So is the band still there? (Set **Blows toward** to −160.
The wind needs six seconds to turn. As flags: `--wind-turn-at 2 --wind-turn-to -160`.)

<details>
<summary>Check your answer</summary>

Yes, only weaker. The part of the sheen that follows the wind has turned round, and works
against the other part. But the lay light and the brighter grass do not ask from where you
look.

</details>

Then find out what carries the band. Take the effects away one by one, under **Wind shading**. **Say
first what will be left.**

- **Gust brightness** to 0.
- **Lay light** to 0, as well.
- **Root roughness (x tip)** to 1.

<details>
<summary>Check your answers</summary>

- The sheen and the lay light. The band is strongest when you look with the wind.
- Only the sheen, which has no slider, and that is faint. You are nearly back at the picture
  that this section began with. So it is the lay light that carries most: in a full gust the
  tips get 1.9 times the light from above.
- The highlight no longer gets brighter toward the tips.

</details>

Under **Debug**, set **Shading** to **Legacy fade**. (Or add `--grass-surface legacy`.) Now
**Far highlight** is no longer grey. Beyond 25 m the highlights come and go with the fronts.
Set it to 0, and they fade out toward 50 m.

### Checkpoint 11: a test for what you cannot see

Your eyes have checked the wind so far, and one small program. But a picture does not tell
you whether a front jumps by a hair when it drops out of the list. A test can. It calls the
functions of `GrassWindSource.h` themselves, because C++ compiles that file, too.

It is supplied: `Tests/TutorialHarness/GrassWindTests.cpp`. Fetch it into your folder with
`git restore --source 803a7d4 -- Tests/TutorialHarness/GrassWindTests.cpp`. (The `start`
branch has the same file. The one in the finished program is newer, and does not fit here.)
Its project goes into `premake5.lua`, right below `if _OPTIONS["tutorial-tests"] then`:

```lua
    project "TutorialGrassWindTests"   -- Chapter 53: the grass wind's contract, on the CPU
        kind "ConsoleApp"
        apply_common_cpp_settings()
        files { "Tests/TutorialHarness/GrassWindTests.cpp" }
        includedirs { "Vendor/GLFW/include" }   -- GrassField.h reaches GlfwWindow.h through Demo.h
        links { "PillowFortEngine", "GLFW", "ImGui", "TinyUSDZ" }
```

Then generate, build and run it:

```powershell
.\GenerateProjects.bat --tutorial-tests
if ($LASTEXITCODE -ne 0) { throw 'Project generation failed.' }
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Debug /p:Platform=x64 /t:TutorialGrassWindTests
if ($LASTEXITCODE -ne 0) { throw 'The acceptance test build failed.' }
& .\Build\Artifacts\Debug\TutorialGrassWindTests\TutorialGrassWindTests.exe
if ($LASTEXITCODE -ne 0) { throw 'TutorialGrassWindTests failed.' }
```

It opens no window. It prints 39 lines with `PASS:`, and some notes between them.

<details>
<summary>What it looks at</summary>

| What | How |
| --- | --- |
| The names | 32 rows, in the order of `GrassSettings`; their ranges; the line of **Log values** at the defaults, letter for letter; what `--grass-response` takes and refuses |
| The hash | against numbers from another program |
| The drag curve | 0 in a calm, 0.5 at the knee, 0.8 at twice the knee |
| The spring | against its own equation, solved in tiny steps, for seven springs |
| The fronts | against a sum of springs that were solved in tiny steps, first without any noise and then with all of it |
| No jumps | thousands of small steps along the wind and across it, also where a front joins the list or drops out |
| The soft stop | never past the limit, the same on both sides, and nearly unchanged far below it |
| Blocks full of zeros | every result is a number |

The test cannot call the `main` of a shader. It has copies of the few lines there that hand
the numbers on. So whoever changes those must change the copies.

</details>

**Does it notice anything?** Make a mistake on purpose, and build and run the test, with the
same lines but the first two. Here are six. **Predict** for each what will fail. And would
you have seen it in the picture? (Put every line back afterwards, and do not build the
program in between.)

1. In `GrassSettings`, `layLight` is 2.5 and not 2.
2. In `dragBend`, the pressure is `windSpeed * windSpeed`, without the knee.
3. In `frontResponse`, the noise of the occupancy uses `salt + 7u` in place of `salt + 3u`.
4. In `frontResponse`, in the line with `answer +=`, the tip lag is added both times, and not
   subtracted.
5. In `frontResponse`, `firstSlot` is one larger.
6. `MAX_DAMPING` is `1.0f`.

<details>
<summary>Check your answers</summary>

1. One check. The line of **Log values** is not the recorded one. In the picture you might notice a
   little more light.
2. One: the curve is not 0.5 at the knee. (The compiler warns as well, that nobody uses
   `knee`.) You would see it at once: the grass leans by 19 degrees, and hardly any gust
   moves it.
3. Two, the ones that know the answer with every noise. The fronts are as smooth as before, only
   elsewhere. No picture shows that.
4. Six. The tip runs ahead of the foot. From close by you can see that, if you look for it.
5. Five. A front that has only now arrived is not in the list, and jumps into it later. In
   the picture the grass jerks now and then.
6. Two, those with the zeros. A damping of 1 divides by 0. You would never see it: the
   slider ends at 0.9.

</details>

This wind is finished. It rolls, it swings back, it never stands still, and you see it from
far away.

---

## 7. What this wind does not do yet

**It cannot turn well.** Look from above, in the Wind view, and let it run for a minute.
Then set **Blows toward** to 90. **What do the bands do?** And why did the same thing look
harmless right after the start?

<details>
<summary>Check your answers</summary>

They fly across the picture. For two seconds the fronts come from the wrong side, at up to 160 m/s.

The whole pattern hangs on one point, and that travels with the wind. In the beginning it is
right below you, but after a minute it is 330 m away. When the wind turns, the pattern turns
about that point, and you stand at the end of a very long stick. There 70 degrees are 13
spacings.

The way out is a pattern that turns about *you*. For that somebody has to remember what all
the turns have added up to. [Chapter 56, section 1](56-Everything-Bends.md#1-a-front-is-a-fact-of-the-island) puts that into the wind. In the grass
it is one term more, in the line with `frontFrame`.

</details>

**Some sliders make it jump.** Those 330 m are behind this as well. **Front speed (x wind)**
is multiplied by them, so 0.1 more shifts the pattern by 33 m. **Gust spacing (m)** moves
the front that is nearest to you by 19 m for each metre. And **Mean speed (m/s)** gives
every front another age. Judge these three when you have let go.

**A tree does not feel it.** The fronts belong to the grass. A tree beside it stands still.
[Chapter 56](56-Everything-Bends.md) gives them to the wind of the whole island, and bends the trees with
their shadows, and the bushes.

**Local winds do not reach the grass.** Chapter 52's sources move only the particles of
their own demo.

**No storm has been measured.** The curve, the soft stop and the smallest values are made to
hold in any wind, and you can try 2 or 20 m/s. But the pictures and numbers here are from
5.5 m/s.

**Nobody draws the fronts themselves.** The Wind view shows what the grass does. A map with
every front as a line, as strong and as long as it is, would make it easier to set them. The
functions for it are there.

## The 32 wind-response settings

They stand in the order of the panel and of the code, and the name is the word for
`--grass-response`. The 14 in bold are the ones to play with. The other 18 give the wind its
character. Some of them you have moved once, to see what they do.

<details>
<summary>All 32: name, slider, range, default, and what each one does</summary>

| Group | Setting | Slider | Unit | Range | Default | What it does | Section |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Gusts | **`frontSpeed`** | Front speed (x wind) | multiple of the wind speed | 0.3 to 2 | 1.0 | how fast the fronts travel (the ripples' too) | 4 |
| Gusts | **`gustSpacing`** | Gust spacing (m) | metres | 6 to 60 | 17.0 | metres between gust fronts along the wind, before jitter | 4 |
| Gusts | **`gustJitter`** | Gust jitter (spacings) | spacings | 0 to 0.45 | 0.45 | how far a front moves off its slot; 0 is a metronome | 4 |
| Gusts | `gustCrestLength` | Gust crest length (m) | metres per cell of noise | 4 to 80 | 16.0 | the size of the noise that shapes a front along its crest | 4 |
| Gusts | `gustCrestBend` | Gust crest bend (spacings) | spacings | 0 to 0.6 | 0.4 | how far a crest bends, end to end | 4 |
| Gusts | `gustOccupancy` | Gust occupancy | share | 0 to 1 | 0.95 | the share of a crest that carries a push | 4 |
| Gusts | `gustLengthMin` | Gust length min (m) | metres | 0.5 to 30 | 3.0 | the shortest push along the wind | 4 |
| Gusts | `gustLengthMax` | Gust length max (m) | metres | 0.5 to 30 | 6.0 | the longest push (packed as at least the minimum) | 4 |
| Gusts | `frontSizeFloor` | Front size floor | share | 0 to 1 | 0.15 | the smallest size the size noise leaves an occupied front, in both layers | 4 |
| Gusts | **`swellWeight`** | Swell weight | weight, no unit | 0 to 1 | 0.35 | how much the slow swell lifts and lowers the gusts and breathes the steady lean | 4 (acts from 5) |
| Ripples | **`rippleStrength`** | Ripple strength (x gust lean) | share of a gust's answer | 0 to 0.6 | 0.2 | how much of the ripples' answer is added to the gusts' | 5 |
| Ripples | `rippleSpacing` | Ripple spacing (m) | metres | 2 to 12 | 3.75 | metres between ripple fronts along the wind, before jitter | 5 |
| Ripples | `rippleJitter` | Ripple jitter (spacings) | spacings | 0 to 0.45 | 0.45 | how far a ripple front moves off its slot | 5 |
| Ripples | `rippleOccupancy` | Ripple occupancy | share | 0 to 1 | 0.55 | the share of a ripple crest that carries a ripple | 5 |
| Ripples | `rippleBaseline` | Ripple baseline | share | 0 to 1 | 0.2 | the share of its full size every ripple front keeps, even off its occupied stretch | 5 |
| Spring | **`springFrequency`** | Spring frequency (Hz) | hertz | 0.3 to 3 | 0.8 | the clumps' natural frequency | 4 |
| Spring | **`springDamping`** | Spring damping (ratio) | damping ratio | 0.1 to 0.9 | 0.2 | how quickly a swing dies; 0.2 swings back past rest and rings two or three times | 4 |
| Spring | **`springSpread`** | Spring spread | share | 0 to 0.3 | 0.15 | how far neighbouring clumps' frequency differs | 4 (acts from 5) |
| Spring | **`tipLag`** | Tip lag (s) | seconds | 0 to 0.5 | 0.25 | how long the tip answers after the base | 4 |
| Lean | **`steadyLean`** | Steady lean (rad) | radians | 0 to 1.2 | 0.35 | the lean the mean wind gives at the drag curve's full bend | 2 |
| Lean | **`gustLean`** | Gust lean (rad) | radians per unit of drag-curve rise | 0 to 3 | 1.5 | what a full gust's answer adds to the lean | 2 (acts from 4) |
| Lean | `dragKnee` | Drag knee (m/s) | m/s | 3 to 20 | 9.0 | the wind speed at which the drag curve has bent a blade half way | 2 |
| Lean | **`leanLimit`** | Lean limit (rad) | radians | 0.3 to 1.15 | 0.8 | where the lean's soft stop sits | 2 |
| Lean | `impostorLean` | Impostor lean (x tip lean) | multiple of the tip's lean | 0.2 to 2 | 1.2 | how far the far clump cards lean, as a multiple of the tip's lean | 2 |
| Blades | `bladeLagSpread` | Blade lag spread (s) | seconds | 0 to 0.3 | 0.10 | how much later one blade of a clump answers than another | 2 (acts from 4) |
| Blades | `bladeFlutter` | Blade flutter (rad) | radians | 0 to 0.2 | 0.01 | a blade's own flutter at full load | 2 |
| Blades | `crosswindShrink` | Crosswind shrink | share | 0 to 1 | 0.6 | the share of its crosswind tilt a blade gives up under full load | 2 |
| Blades | `swingStraighten` | Straighten in a swing | share | 0 to 1 | 0.7 | the share of its authored tilt a blade gives up at the biggest swing | 2 (swings from 4) |
| Wind shading | **`gustBrightness`** | Gust brightness | scale on the shader's two brightness constants | 0 to 1.5 | 0.4 | how much a gust brightens and a lull darkens the grass | 6 |
| Wind shading | **`layLight`** | Lay light | gain per unit of sin(lean) | 0 to 4 | 2.0 | the extra light from above a tip catches per unit of sin(lean) past the steady lean | 6 |
| Wind shading | `rootRoughness` | Root roughness (x tip) | multiple of the tip's roughness | 1 to 3 | 1.5 | the root's highlight roughness, as a multiple of the tip's | 6 |
| Wind shading | `farHighlight` | Far highlight (Legacy fade) | share | 0 to 1 | 0.5 | the share of the highlight kept where Legacy fade blends toward the ground (Legacy fade only) | 6 |

</details>

If you have not done [43 — Waves to the Shore](43-Waves-To-The-Shore.md) yet, it is next. If you have,
return to the [routes](../VulkanTutorial.md#routes), and choose a branch.
