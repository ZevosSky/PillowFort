# 49 — Bloom And Color Grading

> **The finished program.** You work in it on this page. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Goal:** a lamp that shines. You find out why the lamps in your pictures do not. Then you put
light around the brightest things, and change the colors of the finished picture to your
taste.

**Form:** problems over the assembled reference, one of them with a prepared
Starter/Solution pair. You type nothing into your own tree. You run the finished program,
look, and write a few short pieces into a prepared copy of it.

### Checkpoint route

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 1, start of section 1 | Nothing | A lamp that does not shine |
| 2, end of section 1 | From light to color, in the right order | Flat colors whose numbers you know before |
| 3, end of section 2 | Nothing | One picture in two files, and they differ |
| 4, end of section 3 | Which light may glow | Three greys, a black and a green, as you have worked them out |
| [5, end of section 4](#second-stopping-point) | The one wrong line in the glow | What a small square of light does to the black around it |
| 6, end of section 5 | A copy of the picture before the panels are drawn | One frame, with the panels and without |
| 7, in section 6 | Nothing | What the glow costs |

**ROADMAP:** step 21+ — a renderer refinement.

**Module:** `Bloom` in `Source/PillowFort/VulkanGraphics/` makes the glow, with a shader in
`Shaders/Bloom/`. The **composite**, the last pass of the frame since Chapter 8, adds it to
the picture and changes the colors. Its shader is in `Shaders/Composite/`.

**Read after:** Chapter 24. This is a side branch. Chapters 50 and 51 do not need it, and the
way back is at the end. (Do you want the glow in your own program? Type
[Chapter 61](61-Bloom.md). You can do that already after Chapter 20.)

**If you have typed Chapter 61,** you know why a lamp glows, and you have built this glow and
its two color controls yourself. Sections 1, 3 and 4 repeat much of that, and the wrong line of
the exercise is an old friend. New for you are:

- why the gain comes before the saturation (section 1,
  [Two Knobs For The Color](#two-knobs-for-the-color)),
- pictures that the program saves itself, and numbers out of them (section 2),
- the copy between the composite and the panels ([CH49-final-output](#ch49-final-output) in
  section 5),
- the measured price (section 6).

Make the exercise of section 1 all the same. The later sections work in it.

**Prerequisites:** from earlier chapters:

- Chapter 8: the scene's image, whose numbers can be above 1
  ([section 3](08-Resources-And-Descriptors.md#3-images-and-the-offscreen-hdr-target)), the
  composite, which encodes for the display
  ([section 4](08-Resources-And-Descriptors.md#4-getting-the-offscreen-image-to-the-screen)),
  and descriptor sets ([section 6](08-Resources-And-Descriptors.md#6-descriptor-sets)).
- Chapter 16: what a lamp's numbers mean
  ([section 2](16-Lights.md#2-light-units-and-lights-as-scene-data)), and stops and tone
  curves ([section 6](16-Lights.md#6-exposure-and-the-tone-curve)).
- For section 5: the three questions behind a barrier
  ([Chapter 4, section 5](04-Commands-And-Synchronization.md#5-barriers-and-the-three-questions-they-answer)),
  and what a rendering scope does with its image at the beginning and at the end
  ([Chapter 5, section 1](05-First-Frame.md#1-recording-the-frame)).
- PowerShell 7 and Visual Studio 2022, from checkpoint 2 on.

---

# Part 1 — From light to color (sections 1–2)

## 1. HDR Is The Input, Display Color Is The Output

### Checkpoint 1: a lamp that does not shine

Start the finished program, the one in your `reference-main` checkout. In PowerShell, at the
root of that checkout:

```powershell
.\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe --demo USD --scene CornellBox.usda --ui-section render
```

(If the file is not there, run `GenerateProjects.bat` and build `SandboxGame` in Debug.)

Maximize the window, so that the panels do not cover the middle. You look into a room with a
red wall on the left and a green one on the right. Two blocks stand in it, and a lamp is
under the ceiling.

In front of the lamp hangs a large yellow disc. The viewer draws one at every lamp (Chapter
22, section 10). It is a round picture, 25 cm in radius, the same for a candle and for a
floodlight, and the ceiling cuts it off in a straight line. Take it away: open **Rendering**
in the sidebar, and untick **Light glows (forward, after either path)**. (The circle and the
line that stay are the lamp's gizmo.)

Now look at the lamp. It lights the room. But does it shine?

**Work it out:** the scene's file gives the lamp the light (17, 12, 4), and that is what
stands in the scene's image. What is left of it on the screen? And what would you see of a
sheet of paper in its place that sends out (1, 1, 1)? When you have an answer, drag
**Exposure (stops)**, under **Tone mapping**, to −4, and look at the lamp again.

<details>
<summary>Check your answers</summary>

The composite cuts off everything above 1. So the lamp and the paper are both (1, 1, 1) there,
and both come out as the bytes (255, 255, 255). What hangs under the ceiling could as well be
a sheet of paper.

At −4 stops every number is divided by 16. The lamp is at (1.06, 0.75, 0.25) now, and that
comes out as (255, 225, 137), a warm yellow. It was never white. The paper would be at 1/16,
a dark grey of 71.

</details>

### Why A Lamp Glows

In a lens, and in your eye too, a little of the light goes astray and lands beside the place
where it belongs. **Work it out:** a wall has a brightness of 0.2, and that comes out as the
byte 124. Right beside a bright thing, a pixel of the wall gets a hundredth of that thing's
light on top. What do you see on the wall beside the sheet of paper, and what beside the lamp?

<details>
<summary>Check your answer</summary>

Beside the paper the wall is at 0.21 instead of 0.2. That is 126 instead of 124, and nobody
sees it. Beside the lamp it is at (0.37, 0.32, 0.24), which comes out as (164, 153, 134):
there is a warm light on the wall.

So everything glows, but you only see it around what is much brighter than white. That is how you
tell a lamp from a sheet of paper in a photograph, although both are white there.

</details>

**Work it out:** somebody gives you only the finished picture, and wants light around
everything that shines. Can you make it?

<details>
<summary>Check your answer</summary>

No. In the finished picture the lamp and the paper are the same number. Either both glow or
neither does. And nobody can say any more that the light of the lamp was warm.

You need the scene's image, where the lamp still is (17, 12, 4). The finished program takes
that one, and right above the lamp its glow comes out at about (130, 110, 65). The same steps
on the finished picture would give (6, 6, 6) there.

</details>

Light around the brightest things is called **bloom**. Look at it now. Set the
exposure back to 0, open **Bloom** under **Tone mapping**, and tick **Enable bloom**. The
black ceiling around the lamp gets a warm light, and the lamp shines. That is where you are
going. Close the program.

### Your Exercise

You write in a copy of the program, the **exercise**. A script makes it: the whole program as it
was when this chapter was written, so some later chapters are missing in it. Whatever you break
there, the finished program stays whole. And one line of the exercise is wrong on purpose.
Section 4 looks for it.

The script needs Visual Studio 2022 and PowerShell 7 (`pwsh`), which is newer than the one that
comes with Windows. `winget install --id Microsoft.PowerShell --source winget` fetches it, and
then it stands beside the old one. In PowerShell 7, at the root of the checkout, paste this. It
gives short names to what you need again and again, so paste it again whenever you open a new
window:

```powershell
$finished = '.\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe'
$exercise = '.\Build\LearningStages\ch49-bloom-normalization\Starter'
$mine     = "$exercise\Source\Build\Artifacts\Debug\SandboxGame\SandboxGame.exe"
$script   = '.\Tests\TutorialHarness\Stages\Invoke-LearningStage.ps1'

# Builds your program. If that does not work, prints what the compiler says.
function Build-Exercise
{
    try { & $script -Stage ch49-bloom-normalization -Action Build -ReuseNativeDependencies }
    catch
    {
        "$_"
        Get-ChildItem "$exercise\Evidence\Debug\*-build.log" | Sort-Object LastWriteTime | Select-Object -Last 1 |
            Select-String ': error' | ForEach-Object Line
    }
}

# Starts your program sixteen times, compares its pixels with what they must be, and prints what is wrong.
function Check-Exercise
{
    & $script -Stage ch49-bloom-normalization -Action Check @args
    Select-String 'FAIL:' "$exercise\Evidence\Debug\SandboxGame.log" | ForEach-Object Line
}

# Draws flat colors with your program, and prints red, green and blue at four places from left to right.
function Show-Colors
{
    Remove-Item Build\colors.bmp -ErrorAction Ignore
    & $mine --demo Graphics --frames 8 --capture-output Build\colors.bmp @args | Out-Null
    Add-Type -AssemblyName System.Drawing
    $picture = [System.Drawing.Bitmap]::new("$PWD\Build\colors.bmp")
    foreach ($eighth in 1, 3, 5, 7)
    {
        $pixel = $picture.GetPixel($picture.Width * $eighth / 8, $picture.Height / 2)
        "$($pixel.R) $($pixel.G) $($pixel.B)"
    }
    $picture.Dispose()
}

# Takes lines out of a file of your program, so that you do not have to read them. You write them again.
function Remove-Lines($file, $first, $last)
{
    $path  = "$exercise\Source\$file"
    $lines = Get-Content $path
    if ($lines -match 'Yours goes here') { 'They are out already.'; return }
    $lines[0..($first - 2)] + '    // Yours goes here.' + $lines[$last..($lines.Count - 1)] | Set-Content $path
}
```

Then make the exercise, and build it. (The two lines in the middle take the comments out of one
shader. They tell too much.)

```powershell
& $script -Stage ch49-bloom-normalization -Action Prepare
$shader = "$exercise\Source\Shaders\Bloom\Bloom.frag.glsl"
(Get-Content $shader) -replace '\s*//.*' | Set-Content $shader
Build-Exercise
```

The first time this takes some minutes. Read on meanwhile, but change nothing in the exercise
before it says `PASS: ch49-bloom-normalization Starter (Build).` If `Prepare` tells you that the
source exists already, the rest still works. To begin again, delete the folder `Starter` in
`Build\LearningStages\ch49-bloom-normalization` first. (For a computer with little memory, or
another edition of Visual Studio, the script has more switches:
[Working a prepared exercise](ReferenceSolutions.md#working-a-prepared-exercise).)

**Change files only in the exercise**, in
`Build\LearningStages\ch49-bloom-normalization\Starter\Source`.

<details>
<summary>The files that this chapter is about, with the same names in both programs</summary>

The line numbers in this chapter are those of the exercise. In the finished program some of these
files have grown.

| File | What it does |
| --- | --- |
| `Shaders/Composite/Composite.frag.glsl` | the composite: from the scene's light to the bytes on the screen |
| `Shaders/Bloom/Bloom.frag.glsl` | which light may glow, and how it is spread |
| `Source/PillowFort/VulkanGraphics/Bloom.h`, `Bloom.cpp` | the images of the glow, and its passes, one after the other |
| `Source/PillowFort/VulkanGraphics/ToneMapping.h`, `ToneMapping.cpp` | exposure, tone curve, gain and saturation, as a person sets them |
| `Shaders/Include/SharedShaderTypes.h` | `ToneMapping`, the 32 bytes that the composite is given |
| `Source/PillowFort/VulkanGraphics/VulkanRenderer.cpp` | the frame from its beginning to its end, and the saved pictures |
| `Shaders/GraphicsTests/`, `Source/PillowFort/Demos/GraphicsTests/` | the flat colors for your sums |
| `Source/SandboxGame/Main.cpp` | the command line, and the rows under **Bloom** |

</details>

### The Order Of The Frame

**Work it out:** all of this has to happen to a frame, but not in this order: *encode for the
display · draw the panels · make the glow · cut off at 1, or bend with a tone curve · draw
the scene · exposure · add the glow*. Which order is right? Ask of each: does it need light,
or does it need colors for the screen?

<details>
<summary>Check your answer</summary>

![The frame order, from demo lighting and atmosphere through the resolved linear HDR scene, the bloom pyramid, scene + strength * bloom, manual exposure with RGB gain and saturation, one tone curve and one sRGB encode, to the UI. The scene also feeds the sum directly, and the composite holds the four steps from the sum to the encode.](images/frame-order-from-hdr-to-display.svg)

Everything that is done with light comes first. The tone curve is the border. After it the
numbers are no light any more, and nothing may be added to them. The encoding comes once, at
the end. The colors of the panels are made for the display already (Chapter 8, section 4), so
the panels come after it.

The exposure could also come before the glow is made. Here it comes later. So what glows
depends on how bright a thing is in the scene, and not on how bright you show it. At −4 stops
the lamp still glows, and its glow gets darker by the same factor as everything else.

</details>

### Two Knobs For The Color

To change the colors of a finished picture to your taste is called **grading**. There are two
knobs for it here:

- **Gain** is a factor for each channel. (1, 1, 1) changes nothing, and (1.2, 1, 0.8) makes a
  picture warmer.
- **Saturation** says how strong the colors are. 1 changes nothing, 0 makes the picture grey,
  and above 1 the colors are stronger than they were.

How bright is the grey that a color turns into? It is not the mean of the three numbers, because
green looks much brighter to you than blue. It is the **luminance**: 0.2126 · red + 0.7152 ·
green + 0.0722 · blue.

**Work it out:** a pixel is (0.25, 0.0625, 0.0156). What does saturation 0 make of it? Now set
the gain to (2, 1, 1) as well. What do you get if the gain comes first, and what if the
saturation comes first?

<details>
<summary>Check your answers</summary>

The luminance is 0.099, and all three channels get that.

With the gain first the pixel is (0.5, 0.0625, 0.0156). Its luminance is 0.152, and so it
comes out grey, three times 0.152. With the saturation first it is grey at 0.099, and then the
gain makes (0.198, 0.099, 0.099) of it. That is a dull red. Saturation 0 would not mean grey
any more, so the gain has to come first.

</details>

<a id="ch49-color-order"></a>

### Attempt CH49-color-order: from light to color

The composite of the exercise is finished already, so take the interesting part out:

```powershell
Remove-Lines Shaders\Composite\Composite.frag.glsl 40 47
```

Then open this file in the exercise. In `main`, between the line that reads `sceneImage` and the
two tone curves, four steps are missing now. Write them, in the order that you have found:

- The saturation is `settings.saturation`. At 1 the color stays what it was.
- The exposure is `settings.exposure`.
- The glow is in `bloomImage`, at the same `uv`. `settings.bloomStrength` says how much of it is
  added. If that is 0, do not read the image at all.
- The gain is `settings.gain.rgb`.

**Acceptance:** Checkpoint 2.

**Transfer:** somebody doubles every number in the scene's image, and you set the exposure one
stop lower. What changes in the picture without bloom, and what with it?

<details>
<summary>Hint 1: stops, or a factor?</summary>

The panel says −4, but the shader is given 2 to the power of −4, 0.0625. `recordFrame` has
worked that out before. So in the shader the exposure is a multiplication and nothing more.

</details>

<details>
<summary>Hint 2: between grey and color</summary>

`dot(color, vec3(0.2126, 0.7152, 0.0722))` is the luminance, one number. A `vec3` with this
number three times is the grey. `mix(grey, color, s)` is the grey for 0 and the color for 1.

</details>

<details>
<summary>Hint 3: a saturation above 1</summary>

There `mix` goes beyond the color, and a weak channel can fall below 0. Negative light does
not exist, and the tone curve cannot do anything sensible with it. `max` brings it back to 0.

</details>

<details>
<summary>Worked solution: glow, exposure, gain, saturation</summary>

```glsl
    if (settings.bloomStrength > 0.0) { color += settings.bloomStrength * texture(bloomImage, uv).rgb; }
    color *= settings.exposure;
    color *= settings.gain.rgb;
    if (settings.saturation != 1.0)
    {
        float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
        color = max(mix(vec3(luminance), color, settings.saturation), vec3(0));
    }
```

(`mix` with 1 gives the color back anyway. The `if` around it only saves the work. The finished
program has one more line after these, from Chapter 59.)

**The transfer.** Without bloom nothing changes, not even one byte: twice the light, and half
of it let in. With bloom more of the picture glows. The **Bloom threshold** in the panel is a
brightness in the *scene*, and it has not moved. So what was a little too dark to glow does
glow now.

</details>

### Checkpoint 2: numbers that you know before

Build your change with `Build-Exercise`. The demo *Graphics tests* draws flat colors and
nothing else, so you can work out on paper what must be on the screen. This is how light comes
out as a byte. From column to column it is one stop more:

| Light | 0.0156 | 0.0313 | 0.0625 | 0.125 | 0.25 | 0.5 | 1 and more |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Byte | 34 | 49 | 71 | 99 | 137 | 188 | 255 |

**Predict** each line before you run it. For line 5 it is enough to say whether you see a color:

```powershell
Show-Colors --graphics-fixture constant --graphics-radiance 4 --exposure -4
Show-Colors --graphics-fixture constant --graphics-radiance 0.25 --exposure 1
Show-Colors --graphics-fixture constant --graphics-radiance 0.25 --grade-gain '2,2,2'
Show-Colors --graphics-fixture patches
Show-Colors --graphics-fixture patches --grade-saturation 0 --grade-gain '2,1,1'
Show-Colors --graphics-fixture constant --graphics-radiance 4 --exposure -4 --grade-gain '2,1,1' --bloom 1 --bloom-strength 0.5 --bloom-levels 1
```

- `constant` is one grey everywhere, as bright as `--graphics-radiance` says.
- `patches` are four stripes: (0.25, 0.0625, 0.0156), (0.125, 0.5, 0.0313), (0.0625, 0.25, 1)
  and a grey of 4.
- In the last line the glow is 3 everywhere. Section 3 says why.
- The quotes are needed. Without them PowerShell makes three numbers of `2,1,1`.

<details>
<summary>What you get</summary>

A number may be off by 1.

| Line | Red, green, blue | Because |
| --- | --- | --- |
| 1 | 137 137 137, at all four places | 4 / 16 = 0.25 |
| 2 and 3 | 188 188 188 | 0.25 · 2 = 0.5. One stop more and a gain of 2 are the same |
| 4 | 137 71 34, 99 188 49, 71 137 255, 255 255 255 | nothing is changed |
| 5 | 109, then 172, 144 and 255, each three times | four greys: the luminance, with the red counted twice |
| 6 | 216 158 158 | (4 + 0.5 · 3) / 16 = 0.344, and twice that for the red |

If line 5 begins with `123 89 89`, the saturation comes before the gain. If line 6 says
`202 158 158`, the glow comes after the gain, and if it is white, the glow comes after the
exposure.

</details>

**Work it out:** lines 2 and 3 use a grey of 0.25. Why not 4, as line 1 does?

<details>
<summary>Check your answer</summary>

A grey of 4 is white, with a gain of 2 and without it. Line 3 would come out right even if your
gain did nothing at all.

</details>

---

## 2. Capture The Pixels You Actually Display

`Show-Colors` gets its numbers out of a file. The program can save a picture in several ways, and
two of them matter here. Both need `--frames`, and write the last frame:

- `--capture` reads the *scene's image*. The CPU works out exposure and tone curve once more.
- `--capture-output` copies the bytes that the composite has written for the screen, before the
  panels are drawn over them.

**Predict:** you save one frame with both of them, and bloom is on. How do the two files differ?

### Checkpoint 3: one picture, two files

```powershell
& $finished --demo Graphics --graphics-fixture impulse --graphics-radiance 16 --exposure -4 --bloom 1 --bloom-strength 1 --frames 8 --capture Build\scene.bmp --capture-output Build\output.bmp
```

`impulse` is a square of light, 16 × 16 pixels, in the middle of a black picture. Open both files
in the folder `Build`.

<details>
<summary>What you see</summary>

In `output.bmp` there is a soft light around the square. In `scene.bmp` there is none, because
the scene's image never had a glow. The composite adds it. Gain and saturation would be missing
in `scene.bmp` as well.

</details>

**Work it out:** why does `--capture` not work out the glow on the CPU, too?

<details>
<summary>Check your answer</summary>

Then there would be two programs for one picture. One day somebody changes only one of them,
and the file shows what the CPU thinks, and not what your graphics card did. `--capture-output`
works out nothing. It copies.

`--capture` is still good for something: it shows the scene without all that comes after it.

</details>

You can go from light to color now, and measure whether it is right. This is a good place to
stop for a day.

---

# Part 2 — The glow (sections 3–4)

## 3. Which Light May Glow

In nature everything glows a little. Look at that in the finished program, and much too strong,
so that you see it:

```powershell
& $finished --demo USD --scene CornellBox.usda --ui-section render --bloom 1 --bloom-strength 1 --bloom-threshold 0 --bloom-knee 0
```

Take the yellow disc away again. The whole room is lighter now, and every edge has a soft border,
as if you looked through a fogged window. Then open **Bloom**, and set **Bloom threshold** to 1.
Only the lamp glows. Everything else in this room is darker than 0.4.

The **threshold** is the border below which nothing glows. What should happen right at it?

**Predict:** the simplest rule is a switch. Whatever is brighter than 1 glows with all of its
light, and the rest not at all. While you move, the edge of a highlight flickers between 0.99
and 1.01. What does its glow do?

<details>
<summary>Check your answer</summary>

It jumps between nothing and 1.01. Nobody sees the difference between 0.99 and 1.01, but
everybody sees a glow that flashes.

</details>

So let through only what is *above* the threshold: L − t, with the luminance L and the
threshold t. Then 1.01 gives 0.01, and nothing jumps. But there is a corner at t. Before it
nothing happens, and after it the glow grows at full speed at once. On a wall that gets slowly
brighter you would see an edge there. So around the threshold a curve takes the place of the
line. It begins flat at t − k, and runs into the line at t + k.
This k is called the **knee**:

```text
s     = L − t + k,  but never below 0 and never above 2k
curve = s · s / (4 · k)
```

What gets through is the larger of the two, line or curve.

**Work it out** for t = 1 and k = 0.5: what gets through of 0.5, 1, 1.5 and 4?

<details>
<summary>Check your answers</summary>

| L | Line | Curve | Gets through |
| --- | --- | --- | --- |
| 0.5 | 0 | 0 | 0 |
| 1 | 0 | 0.125 | 0.125 |
| 1.5 | 0.5 | 0.5 | 0.5 |
| 4 | 3 | 0.5 | 3 |

At 1.5 the curve meets the line, and there both grow equally fast. And with this knee a thing
glows a little from 0.5 on. That is only half of the white.

</details>

That is one number for the whole pixel. **Work it out:** an orange lamp has (2, 1, 0.5). Why not
take the threshold off each channel?

<details>
<summary>Check your answer</summary>

It would leave (1, 0, 0): a red glow around an orange lamp.

So the rule looks at the luminance alone, 1.18 here, and then all three channels are multiplied
by the same factor: what gets through, divided by the luminance. Without the knee that is
0.18 / 1.18 = 0.15, and (0.3, 0.15, 0.075) is the same orange.

</details>

**Write it.** Take the body out of the function that does this, and write it again:

```powershell
Remove-Lines Shaders\Bloom\Bloom.frag.glsl 11 16
```

`bright` gets a color and returns the part of it that may glow. `settings.parameters.x` is the
threshold, `settings.parameters.y` the knee. Count a negative channel as 0. And look for two
divisions that can go wrong: with a knee of 0, and with a black pixel.

<details>
<summary>One way to write it</summary>

```glsl
vec3 bright(vec3 color)
{
    color = max(color, vec3(0));
    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    float knee = max(settings.parameters.y, 1e-5);
    float soft = clamp(luminance - settings.parameters.x + knee, 0.0, 2.0*knee);
    soft = soft*soft/(4.0*knee);
    return color*(max(luminance-settings.parameters.x, soft)/max(luminance, 1e-5));
}
```

A knee of 0 becomes 0.00001, and then only the line is left. For a black pixel the last division
is by 0.00001 and not by 0. With a threshold of 0 the factor is huge then, but 0 times a huge
factor is still 0. And 0 divided by 0 would be no number at all.

</details>

### Checkpoint 4: three greys, a black and a green

`Build-Exercise`. With one level nothing is spread yet, so the glow of a grey is what gets
through, everywhere. **Predict** the light that must be on the screen. The last line has the four
stripes of checkpoint 2, a threshold of 0.1 and no knee. What must the glow leave as it is in the
second one, (0.125, 0.5, 0.0313)?

```powershell
Show-Colors --graphics-fixture constant --graphics-radiance 0.5 --bloom 1 --bloom-strength 1 --bloom-levels 1
Show-Colors --graphics-fixture constant --graphics-radiance 1 --exposure -1 --bloom 1 --bloom-strength 1 --bloom-levels 1
Show-Colors --graphics-fixture constant --graphics-radiance 2 --exposure -2 --bloom 1 --bloom-strength 1 --bloom-levels 1
Show-Colors --graphics-fixture black --bloom 1 --bloom-strength 1 --bloom-levels 1 --bloom-threshold 0
Show-Colors --graphics-fixture patches --bloom 1 --bloom-strength 1 --bloom-levels 1 --bloom-threshold 0.1 --bloom-knee 0
```

<details>
<summary>What you get</summary>

| Grey | Gets through | Light on the screen | Byte |
| --- | --- | --- | --- |
| 0.5 | 0 | 0.5 | 188 |
| 1 | 0.125 | (1 + 0.125) / 2 = 0.563 | 198, and 188 without the knee |
| 2 | 1 | (2 + 1) / 4 = 0.75 | 225 |
| 0 | 0 | 0 | 0 |

With a threshold of 0 the curve gives 0.125 even for black. If your fourth line is not black, the
function returns that number, and not the color times a factor.

The last line says `137 71 34`, `128 240 66`, `90 171 255` and `255 255 255`. The first stripe is
a little below the threshold and stays what it was. The second one has a luminance of 0.386, so
0.286 / 0.386 = 0.74 of it gets through, the same part of each channel. The green gets brighter,
and stays the same green. If you read `108 243 49` there, you have taken the threshold off each
channel.

</details>

---

## 4. A Wide Blur For Little Work

What got through has to be spread. The glow of the lamp should reach some fifty pixels far.

**Work it out:** say a pixel of the glow is the mean of all pixels that are at most 32 pixels
away to each side. How many must be read for one pixel? And for a picture of 1280 × 720?

<details>
<summary>Check your answers</summary>

65 · 65 = 4,225 for one pixel. For the picture that makes 3.9 billion, in every frame.

</details>

There is a cheaper way, because a small picture *is* a blurred picture. Make an image half as
wide and half as high, in which each pixel is the mean of four. From that one make the next, and
so on, five times. A pixel of the fifth image covers 32 × 32 pixels of the screen. And all five
together have only a third as many pixels as the screen. Such a row of images is a **pyramid**,
and each of them is a **level**.

**Work it out:** the first step has two jobs, `bright` and the mean of four. Which comes first?
Take four pixels: one is at 16, and three are black.

<details>
<summary>Check your answer</summary>

`bright` first: 15 gets through of the one, and the mean is 15 / 4 = 3.75. The other way round
the mean is 4, and 3 gets through. A small bright point would lose a fifth of its glow.

So the shader reads the four pixels one by one, asks `bright` four times, and then takes the mean.

</details>

Now back to a large picture. If you stretch the smallest image over the whole screen at once, you
see its pixels as large soft squares. So the way back goes in steps, too. An image is stretched
to twice its size, a small filter smooths it, and it is mixed with the level of that size. Then
comes the next step. The filter reads the pixel and its eight neighbors, with the weights 1, 2, 1
in each direction, which are 16 together.

**Work it out:** take three levels, `down 0`, `down 1` and `down 2`. Write down what each pass
reads and what it writes. Can the way back write into the `down` images?

<details>
<summary>Check your answers</summary>

| Pass | Reads | Writes |
| --- | --- | --- |
| 1 | the scene's image | `down 0` |
| 2 | `down 0` | `down 1` |
| 3 | `down 1` | `down 2` |
| 4 | `down 1` and `down 2` | `up 1` |
| 5 | `down 0` and `up 1` | `up 0` |

No. Pass 4 reads `down 1`, and a pass must not write into the image that it reads. So there is a
second row of images, `up`. The composite reads `up 0`. With one level there is no way back, and
it reads `down 0`.

Look at passes 4 and 5. The first step on the way back gets its small image from the `down`
row, and every later one gets it from the `up` row. So each level but the smallest has two
descriptor sets for the way back, and `Bloom::Record` chooses between them:

```cpp
if (!settings.enabled || settings.strength <= 0.0f || m_levels.empty()) { return; }
const uint32_t count = ActiveLevels(settings);
for (uint32_t i = 0; i < count; ++i)
{
    Draw(commandBuffer, m_levels[i].down, m_levels[i].extent, m_levels[i].downSet,
         settings.threshold, settings.knee, i == 0 ? 0u : 1u);
}
for (uint32_t i = count - 1; i > 0; --i)
{
    const Level& destination = m_levels[i - 1];
    Draw(commandBuffer, destination.up, destination.extent,
         i == count - 1 ? destination.upFromDownSet : destination.upFromUpSet,
         0.0f, 0.0f, 2u);
}
```

`Draw` draws one triangle over the whole target, with a barrier before it and one after it. Its
last argument tells the shader what to do: 0 is `bright` and the mean, 1 only the mean, and 2 a
step on the way back.

</details>

<a id="ch49-bloom-pyramid"></a>

### Attempt CH49-bloom-pyramid: the wrong line

One line of the exercise is wrong. Look at what it does:

```powershell
& $mine --demo Graphics --graphics-fixture constant --bloom 1 --bloom-strength 0.5 --exposure -4 --ui-section render
```

The picture is one grey of 4. **Predict:** with more levels a glow gets wider. What should more
levels do with a picture that is the same everywhere? Then open **Bloom** under **Tone mapping**,
and drag **Bloom levels** from 1 to 6.

<details>
<summary>What should happen, and what does</summary>

Nothing should happen. The mean of equal numbers is that number, however many you take. But with
every level the grey gets lighter. It is at 158 with one level, and at 233 with six.

</details>

Find the line in `Shaders/Bloom/Bloom.frag.glsl`, and repair it. The levels should say how *wide*
the glow is, and only the strength how *bright*.

**Acceptance:** Checkpoint 5.

**Transfer:** you look at the room in a window that is twice as wide and twice as high. How wide is
the glow of the lamp now, compared with the lamp?

<details>
<summary>Hint 1: follow one number</summary>

A picture that is the same everywhere is the best test for a filter. Here 3 gets through. Go
through `main` with this 3, once on the way down and once on the way back. After which line is it
no longer a 3?

</details>

<details>
<summary>Hint 2: the small filter</summary>

It adds up nine reads with the weights 1, 2, 1 in each direction. Their sum is 16, and `color/16.0`
is 3 again. So the filter is right.

</details>

<details>
<summary>Hint 3: a mixture</summary>

Two images are mixed, and both are 3. What must their shares add up to, if the mixture is to be 3?

</details>

<details>
<summary>Worked solution: one half of each</summary>

On the way back two images meet: the level itself, and what comes from below. The wrong line adds
them, and so 3 becomes 6, then 9, then 12. In a mixture the shares add up to 1:

```glsl
        color = 0.5*(texture(highImage, uv).rgb + color/16.0);
```

In the end the first level gets one half, the second a quarter, the third an eighth, and with five
levels the last two get a sixteenth each.

**The transfer.** Half as wide. The lamp is twice as wide in pixels, but the fifth level reaches no
more pixels than before. A sixth level brings most of the width back.

</details>

<a id="second-stopping-point"></a>

### Checkpoint 5: a grey that keeps still, and a halo

`Build-Exercise`, start the grey picture again, and drag **Bloom levels**. Nothing changes. In
numbers:

```powershell
Show-Colors --graphics-fixture constant --bloom 1 --bloom-strength 0.5 --exposure -4 --bloom-levels 3
Show-Colors --graphics-fixture constant --bloom 1 --bloom-strength 0.5 --exposure -4 --bloom-levels 6
```

Both say 158. Now the square of light:

```powershell
& $mine --demo Graphics --graphics-fixture impulse --graphics-radiance 16 --exposure -4 --bloom 1 --bloom-strength 1 --bloom-levels 3 --ui-section render
```

| Bloom off | Bloom on, three levels |
| --- | --- |
| ![Bright square on black with bloom disabled.](images/bloom-off.png) | ![The same square with a soft halo beyond its original footprint.](images/bloom-on.png) |

With three levels the light reaches about as far as the square is wide. **Predict:** each further
level covers twice as many pixels to each side. What will you see with four levels, with five, and
with six? Then drag.

<details>
<summary>What you see</summary>

With four levels the light is clearly wider. From then on hardly anything changes. It is always the
same light, but each new level spreads a part of it over four times the area. So little of it lands
on one pixel then that you do not notice it any more. (Around a larger light, such as the lamp, the
fifth and the sixth level still show.)

</details>

Then look at the lamp, with the glow that you have made. (Take the yellow disc away.)

```powershell
& $mine --demo USD --scene CornellBox.usda --bloom 1 --ui-section render
```

**Work it out:** with the wrong line the lamp would glow more, because five levels are added up and
not mixed. Perhaps you would like that better. Why is it wrong all the same?

<details>
<summary>Check your answer</summary>

Not only the lamp gets brighter. With every level everything above the threshold does: a white
cloud, a bright wall, the grey of 4 from 158 to 233. For more glow there is **Bloom strength**.

</details>

Now let the script look at all of it. Close your program first:

```powershell
Check-Exercise
```

(If your graphics card is no RTX, add `-Gpu` and a part of its name: `Check-Exercise -Gpu Radeon`.)
It takes about a minute, and needs 4 GB of free memory. At the end you read
`PASS: ch49-bloom-normalization Starter (Check).` This is a good place to stop for a day.

---

# Part 3 — Images, files and costs (sections 5–6)

## 5. What Lives How Long

The levels are half, a quarter and an eighth of the window, and so on. So they change with it.
`Bloom` has the four functions that you know from other classes: `Initialize`, `Resize`, `Record`
and `Shutdown`.

**Work it out:**

1. Which of these does `Resize` have to make again: the sampler, the pipeline, the images, the
   descriptor sets?
2. When bloom is off, the composite does not read `bloomImage`. But its descriptor set still has an
   image there, a black one of 1 × 1 pixel. What for?
3. You drag **Bloom levels** from 5 to 1. The composite has to read `down 0` now, and no longer
   `up 0`. What is wrong with writing the new image into its set?
4. A lamp stands at the right edge of the picture. What would you see if the sampler repeated the
   image, instead of stopping at its edge?

<details>
<summary>Check your answers</summary>

1. The images, because their size comes from the window, and the sets, because they point at the
   images. Sampler and pipeline stay.
2. The shader names it. What a shader names must be there, even if nobody reads it in this frame.
3. The frame before this one may still be on its way, and it uses that set (Chapter 4, section 2).
   So there are three sets from the beginning, for black, `down 0` and `up 0`, and each frame
   chooses one of them. `Record` makes nothing and changes no set.
4. A second glow, at the left edge.

</details>

The scene's image has one sample for each pixel when bloom reads it (Chapter 18, section 5). So
bloom knows nothing about MSAA.

> **Jump:** until now the end of the frame was a single rendering scope: the composite, and the
> panels on top of it. Here it becomes two, with a copy in between. The picture has to survive
> the gap.

<a id="ch49-final-output"></a>

### Attempt CH49-final-output: the picture without the panels

`--capture-output` needs the picture after the composite has drawn it, and before the panels cover
it. In the exercise a block of `recordFrame` takes care of that. Take it out:

```powershell
Remove-Lines Source\PillowFort\VulkanGraphics\VulkanRenderer.cpp 1220 1248
```

It stood in `Source/PillowFort/VulkanGraphics/VulkanRenderer.cpp`, right after the draw of the
composite. Write it again. (`--capture-ui` does something like it, a few lines further down. Look
there only when you are stuck.) You have this to work with:

- `m_outputCaptureRequested` says that somebody wants the picture, and `m_outputCaptureReady` that
  it is there. If nobody wants it, or it is there, do nothing. Set the second one when you are
  done.
- The picture is `m_swapchain.image(imageIndex)`, in the layout of a color attachment, and `extent`
  is its size. `m_outputReadback.buffer` is a buffer that the CPU can read. It is large enough.
- You stand in the rendering scope of the composite. `colorAttachment` and `renderingInfo` are its
  two structs, and both are `const`. Right after your block the panels are drawn, and they need an
  open scope.
- `vkCmdCopyImageToBuffer` copies. Its `VkBufferImageCopy` is the one that you know from loading
  textures, only the other way round.
- `transitionImage` is the helper from Chapter 4. For a buffer there is
  `memoryBarrier(commandBuffer, srcStage, srcAccess, dstStage, dstAccess)`. (Chapter 19 adds it to
  your own program. The exercise has it.)

Write down the barriers first, with the three questions of Chapter 4: one before the copy, one so
that the CPU sees the result, one after the copy.

**Acceptance:** Checkpoint 6.

**Transfer:** you save one frame twice, with the panels and without them. Where may the two files
differ, and where must they not? And why does it have to be the *same* frame?

<details>
<summary>Hint 1: a copy cannot happen in a rendering scope</summary>

So the scope of the composite ends before the copy, and a second one begins after it, for the
panels.

</details>

<details>
<summary>Hint 2: who has written, and who reads next?</summary>

Before the copy: the composite has written as a color attachment, and the copy reads
(`VK_PIPELINE_STAGE_2_COPY_BIT`, `VK_ACCESS_2_TRANSFER_READ_BIT`), in the layout
`TRANSFER_SRC_OPTIMAL`. For the CPU: the copy has written into the buffer, and the CPU reads it.
It is a stage of its own, `VK_PIPELINE_STAGE_2_HOST_BIT` with `VK_ACCESS_2_HOST_READ_BIT`. After
the copy: the copy has only read, and the panels come.

</details>

<details>
<summary>Hint 3: what the second scope finds</summary>

The first scope said `LOAD_OP_DONT_CARE`, because it wrote every pixel. The second one must begin
with the picture that is there. And the panels let a little of it through. To do that, they also
*read* what is under them.

</details>

<details>
<summary>Worked solution: end, copy, and go on</summary>

```cpp
vkCmdEndRendering(commandBuffer);
transitionImage(commandBuffer, m_swapchain.image(imageIndex),
    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
    VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
const VkBufferImageCopy copy{
    .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
    .imageExtent = { extent.width, extent.height, 1 },
};
vkCmdCopyImageToBuffer(commandBuffer, m_swapchain.image(imageIndex),
    VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, m_outputReadback.buffer, 1, &copy);
memoryBarrier(commandBuffer, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
    VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
transitionImage(commandBuffer, m_swapchain.image(imageIndex),
    VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
    VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,
    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
    VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
VkRenderingAttachmentInfo uiAttachment = colorAttachment;
uiAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
VkRenderingInfo uiRendering = renderingInfo;
uiRendering.pColorAttachments = &uiAttachment;
vkCmdBeginRendering(commandBuffer, &uiRendering);
m_outputCaptureReady = true;
```

All of it stands inside the `if`. In the last barrier `NONE` in place of `TRANSFER_READ` is as
good: a read leaves nothing behind that has to be written back.

The barrier alone does not keep the picture. `STORE` in the first scope and `LOAD` in the second
one do that. `DONT_CARE` in its place often looks right, because a desktop graphics card has no
reason to throw the picture away. But it may, and then the panels float over garbage.

`saveOutputCapture` waits until the graphics card has finished, and writes the file. It puts blue,
green and red into the order that a BMP wants, and works out nothing else. If the window changes
its size, the flag is taken back, and the next frame tries again.

**The transfer.** Only where ImGui has drawn: the panels, and the circle and the line at a lamp.
Everywhere else every byte must be the same. In another frame something could have moved, and then
a difference would tell you nothing.

</details>

### Checkpoint 6: one frame, two files

```powershell
Build-Exercise
& $mine --demo USD --scene CornellBox.usda --bloom 1 --frames 30 --capture-output Build\output.bmp --capture-ui Build\panels.bmp
```

Both files show the last of the thirty frames. In `output.bmp` you see the room, with
its yellow disc. In `panels.bmp` there is also what ImGui draws: the panels, and the circle and the
line of the lamp. Validation says nothing. If the program does not end by
itself, nobody has set `m_outputCaptureReady`.

Now let the window change its size in that very frame. Add `--resize-at 30`, and look at the files
again: both are 1100 × 650 now.

---

## 6. What It Costs

### Checkpoint 7: time and memory

**Predict:** five levels are five passes down and four back. How long do these nine take for
a picture of 1280 × 720? Times are taken in Release, so build `SandboxGame` in Release, and
then:

```powershell
.\Build\Artifacts\Release\SandboxGame\SandboxGame.exe --demo USD --scene CornellBox.usda --bloom 1 --present immediate --frames 240 --benchmark Build\bloom.csv
$rows = Import-Csv Build\bloom.csv
($rows | Measure-Object gpu_bloom_ms -Average).Average
$rows[0].bloom_bytes
```

The third line prints the milliseconds of these nine passes, the fourth the memory of their images.
(`gpu_composite_ui_ms` in the same file is the composite with the panels.)

**Work it out:** how much memory should it be? There are always six levels, each of them as
`down` and as `up`, and a pixel takes 8 bytes. An odd size is rounded up when it is halved.
And how much is it when bloom is off?

<details>
<summary>Check your answers</summary>

On an RTX 4060 Laptop the nine passes take 0.055 ms, on a Radeon 890M 0.12 ms. There is not much to
do: for each pixel of the screen all of them together make fewer than five texture reads.

The levels are 640 × 360, 320 × 180, 160 × 90, 80 × 45, 40 × 23 and 20 × 12, together
307,160 pixels. Times 16 that is 4.9 MB. The graphics card takes a little more, because it
hands out memory in larger pieces: 5.7 MB on the RTX, 5.5 MB on the Radeon.

With bloom off the time is 0, and the memory is the same. The images are made for the
window, whether somebody uses them or not.

</details>

---

## Exit check

- [ ] `Check-Exercise` ends with `PASS`, and prints no line with `FAIL:`.
- [ ] In your program, change the size of the window, minimize it and bring it back, choose another
      demo and return. The glow is there each time, and validation says nothing.
- [ ] Save the square of light at an odd size. To the line with `impulse` in checkpoint 5 add
      `--width 641 --height 359 --frames 8 --capture-output Build\odd.bmp`. The glow is around the
      square, and nothing is at the edges of the picture.
- [ ] In the room, set **Samples per pixel** under **Antialiasing** to 4x. The lamp glows as before.
- [ ] Look around in the finished program, for instance with `--demo Horizon --sky sun --bloom 1`.
      You can say of each thing that glows why it does. (With the knee it need not be brighter than
      white for that. Half of the white is enough.)

## If Something Goes Wrong

| Symptom | Cause |
| --- | --- |
| The script `cannot be run because it contained a "#requires" statement` | This window is the PowerShell of Windows. Start `pwsh` |
| `Show-Colors` prints the same as before your change | `Build-Exercise` is missing or did not end with `PASS`, or you changed the file in the finished program |
| `FAIL: Native idle guard rejected ...` | A window of `SandboxGame` is still open, or something is being built. Close it, or wait. (Visual Studio can keep `MSBuild` alive for a while) |
| `FAIL: RAM preflight failed ...` | Less than 4,100 MiB of memory are free |
| `FAIL:` with `gain-exposure-equivalence`, `saturation-grayscale` or `visible-halo` | One of the four steps in `Composite.frag.glsl` (section 1) |
| `FAIL:` with `black-` or `below-threshold-neutral` | `bright` lets something through that it should not, or divides by 0 (section 3) |
| `FAIL:` with `mip-independent-constant-gain` | The grey of 4 still depends on the levels (section 4) |
| `FAIL:` with `pre-ui-known-scene` or `same-frame-ui-excluded` | The copy between the composite and the panels (section 5) |

Back where you branched: [25 — Grass I: Blades](25-Grass-Blades.md) in number
order, or [28 — Clouds](28-Clouds.md) on the renderer route. The other
refinements: [50 — Screen-Space Ambient Occlusion](50-Screen-Space-Ambient-Occlusion.md)
and [51 — Atmosphere and Aerial Perspective](51-Atmosphere-And-Aerial-Perspective.md).
Or the [routes](../VulkanTutorial.md#routes).
