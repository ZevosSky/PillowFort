# 53 — Rolling Wind, page 2: fronts that travel

**Chapter 53's pages:** [1. Part 1 — A lean that answers](53-Rolling-Wind.md) · **2. Part 2 — Fronts that travel** · [3. Part 3 — Seeing the wind](RollingWindSeen.md).

Your grass leans downwind and stands still, and nobody calls `stepResponse` yet. This page gives the
pushes a place and a time. What you need for it, and how the checkpoints go on, stands on the
[first page](53-Rolling-Wind.md).

# Part 2 — Fronts that travel (sections 4–5)

## 4. Fronts that travel

A wind has many pushes, and here they get an order. They are fronts: lines across the wind,
which travel with it. A push begins when the line reaches a clump, and ends when the line
has gone a few metres farther. So every clump asks the same question. Which fronts have
passed me, and how long ago?

Two groups of settings come first. **Gusts** says where the fronts are, and **Spring** how a clump
answers them. In all six places they stand above **Lean**.

### The Gusts group arrives

These ten say how fast the fronts travel, how far apart they are, how they bend, and how
long they push. You will move `frontSpeed`, `gustSpacing` and `gustJitter`. (`swellWeight`
does nothing before section 5.)

**1.** In `GrassTypes.h`, under the comment that ends `in closed form. */`:

```glsl
    /* Gusts: where the big fronts are */
    float frontSpeed;      /* how fast gust and ripple fronts travel, as a multiple of the wind speed */
    float gustSpacing;     /* metres between gust fronts along the wind, before jitter */
    float gustJitter;      /* how far a gust front moves off its slot, in spacings; 0 is a metronome */
    float gustCrestLength; /* metres per cell of the noise that shapes a front along its crest */
    float gustCrestBend;   /* how far a gust crest bends, in spacings */
    float gustOccupancy;   /* share of a gust crest that carries a gust */
    float gustLengthMin;   /* metres: the shortest push along the wind */
    float gustLengthMax;   /* metres: the longest push (packed as at least the minimum) */
    float frontSizeFloor;  /* smallest size the size noise leaves an occupied front, both layers */
    float swellWeight;     /* how much the slow swell lifts and lowers the gusts and breathes the steady lean */
```

**2.** In `GrassSettings`, under the comment that ends `edits these.`:

```cpp
    // Gusts: where the big fronts are
    float     frontSpeed       = 1.0f;   // how fast gust and ripple fronts travel, as a multiple of the wind speed
    float     gustSpacing      = 17.0f;  // metres between gust fronts along the wind, before jitter
    float     gustJitter       = 0.45f;  // how far a gust front moves off its slot, in spacings; 0 is a metronome
    float     gustCrestLength  = 16.0f;  // metres per cell of the noise that shapes a front along its crest
    float     gustCrestBend    = 0.4f;   // how far a gust crest bends, in spacings
    float     gustOccupancy    = 0.95f;  // share of a gust crest that carries a gust
    float     gustLengthMin    = 3.0f;   // metres: the shortest push along the wind
    float     gustLengthMax    = 6.0f;   // metres: the longest push (packed as at least the minimum)
    float     frontSizeFloor   = 0.15f;  // smallest size the size noise leaves an occupied front, both layers
    float     swellWeight      = 0.35f;  // how much the slow swell lifts and lowers the gusts and breathes the steady lean
```

**3.** In `GrassField.h`, under the comment that ends `share one.`:

```cpp
inline constexpr WindRange FRONT_SPEED_RANGE         { 0.3f, 2.0f };
inline constexpr WindRange GUST_SPACING_RANGE        { 6.0f, 60.0f };
inline constexpr WindRange GUST_JITTER_RANGE         { 0.0f, 0.45f };
inline constexpr WindRange GUST_CREST_LENGTH_RANGE   { 4.0f, 80.0f };
inline constexpr WindRange GUST_CREST_BEND_RANGE     { 0.0f, 0.6f };
inline constexpr WindRange GUST_OCCUPANCY_RANGE      { 0.0f, 1.0f };
inline constexpr WindRange GUST_LENGTH_RANGE         { 0.5f, 30.0f };
inline constexpr WindRange FRONT_SIZE_FLOOR_RANGE    { 0.0f, 1.0f };
inline constexpr WindRange SWELL_WEIGHT_RANGE        { 0.0f, 1.0f };
```

**4.** In `WIND_RESPONSE_SETTINGS`, under its first line:

```cpp
    // Gusts: where the big fronts are
    PF_WIND_RESPONSE_ROW(frontSpeed,      FRONT_SPEED_RANGE,       2),
    PF_WIND_RESPONSE_ROW(gustSpacing,     GUST_SPACING_RANGE,      1),
    PF_WIND_RESPONSE_ROW(gustJitter,      GUST_JITTER_RANGE,       2),
    PF_WIND_RESPONSE_ROW(gustCrestLength, GUST_CREST_LENGTH_RANGE, 1),
    PF_WIND_RESPONSE_ROW(gustCrestBend,   GUST_CREST_BEND_RANGE,   2),
    PF_WIND_RESPONSE_ROW(gustOccupancy,   GUST_OCCUPANCY_RANGE,    2),
    PF_WIND_RESPONSE_ROW(gustLengthMin,   GUST_LENGTH_RANGE,       1),
    PF_WIND_RESPONSE_ROW(gustLengthMax,   GUST_LENGTH_RANGE,       1),
    PF_WIND_RESPONSE_ROW(frontSizeFloor,  FRONT_SIZE_FLOOR_RANGE,  2),
    PF_WIND_RESPONSE_ROW(swellWeight,     SWELL_WEIGHT_RANGE,      2),
```

**5.** In `PackParameters`, under `// Chapter 53: the wind response`. One line is different:
the longest push is never shorter than the shortest one, whatever somebody types.

```cpp
        // Gusts
        .frontSpeed      = clampTo(settings.frontSpeed, FRONT_SPEED_RANGE),
        .gustSpacing     = clampTo(settings.gustSpacing, GUST_SPACING_RANGE),
        .gustJitter      = clampTo(settings.gustJitter, GUST_JITTER_RANGE),
        .gustCrestLength = clampTo(settings.gustCrestLength, GUST_CREST_LENGTH_RANGE),
        .gustCrestBend   = clampTo(settings.gustCrestBend, GUST_CREST_BEND_RANGE),
        .gustOccupancy   = clampTo(settings.gustOccupancy, GUST_OCCUPANCY_RANGE),
        .gustLengthMin   = clampTo(settings.gustLengthMin, GUST_LENGTH_RANGE),
        .gustLengthMax   = std::clamp(settings.gustLengthMax, clampTo(settings.gustLengthMin, GUST_LENGTH_RANGE), GUST_LENGTH_RANGE.max),
        .frontSizeFloor  = clampTo(settings.frontSizeFloor, FRONT_SIZE_FLOOR_RANGE),
        .swellWeight     = clampTo(settings.swellWeight, SWELL_WEIGHT_RANGE),
```

**6.** In `drawGrassPanel`, under the `{` of **Wind response**, with a blank line after it:

```cpp
            if (ImGui::TreeNode("Gusts"))
            {
                windSlider("Front speed (x wind)", &settings.frontSpeed, FRONT_SPEED_RANGE, "%.2f");
                windSlider("Gust spacing (m)", &settings.gustSpacing, GUST_SPACING_RANGE, "%.1f");
                windSlider("Gust jitter (spacings)", &settings.gustJitter, GUST_JITTER_RANGE, "%.2f");
                windSlider("Gust crest length (m)", &settings.gustCrestLength, GUST_CREST_LENGTH_RANGE, "%.1f");
                windSlider("Gust crest bend (spacings)", &settings.gustCrestBend, GUST_CREST_BEND_RANGE, "%.2f");
                windSlider("Gust occupancy", &settings.gustOccupancy, GUST_OCCUPANCY_RANGE, "%.2f");
                windSlider("Gust length min (m)", &settings.gustLengthMin, GUST_LENGTH_RANGE, "%.1f");
                windSlider("Gust length max (m)", &settings.gustLengthMax, GUST_LENGTH_RANGE, "%.1f");
                windSlider("Front size floor", &settings.frontSizeFloor, FRONT_SIZE_FLOOR_RANGE, "%.2f");
                windSlider("Swell weight", &settings.swellWeight, SWELL_WEIGHT_RANGE, "%.2f");
                ImGui::TreePop();
            }
```

So the shader is safe. But whoever gives a longest push below the shortest has made a slip,
and should hear of it. In `Main.cpp`, in the block with `scratch`, after the `for` loop:

```cpp
        if (scratch.gustLengthMax < scratch.gustLengthMin)
        {
            Log::warning(std::format("--grass-response: gustLengthMax {} is below gustLengthMin {}; the grass uses {}.",
                                     scratch.gustLengthMax, scratch.gustLengthMin, scratch.gustLengthMin).c_str());
        }
```

### The Spring group arrives

These four are the two numbers of section 3, how much neighbors differ, and how much later
the tip of a blade answers than its foot. You will move all of them. (`springSpread` does
nothing before section 5.)

**1.** In `GrassTypes.h`, under the line with `swellWeight`:

```glsl
    /* Spring: how a clump answers a front */
    float springFrequency; /* the clumps' natural frequency, hertz */
    float springDamping;   /* damping ratio; 0.2 swings back past rest and rings two or three times */
    float springSpread;    /* how far neighbouring clumps' frequency differs, as a share */
    float tipLag;          /* seconds the tip answers after the base */
```

**2.** In `GrassSettings`, under the line with `swellWeight`:

```cpp
    // Spring: how a clump answers a front
    float     springFrequency  = 0.8f;   // the clumps' natural frequency, hertz
    float     springDamping    = 0.2f;   // damping ratio; 0.2 swings back past rest and rings two or three times
    float     springSpread     = 0.15f;  // how far neighbouring clumps' frequency differs, as a share
    float     tipLag           = 0.25f;  // seconds the tip answers after the base
```

**3.** In `GrassField.h`, under the definition of `SWELL_WEIGHT_RANGE`:

```cpp
inline constexpr WindRange SPRING_FREQUENCY_RANGE    { 0.3f, 3.0f };
inline constexpr WindRange SPRING_DAMPING_RANGE      { 0.1f, 0.9f };
inline constexpr WindRange SPRING_SPREAD_RANGE       { 0.0f, 0.3f };
inline constexpr WindRange TIP_LAG_RANGE             { 0.0f, 0.5f };
```

**4.** In `WIND_RESPONSE_SETTINGS`, under the row with `swellWeight`:

```cpp
    // Spring: how a clump answers a front
    PF_WIND_RESPONSE_ROW(springFrequency, SPRING_FREQUENCY_RANGE,  2),
    PF_WIND_RESPONSE_ROW(springDamping,   SPRING_DAMPING_RANGE,    2),
    PF_WIND_RESPONSE_ROW(springSpread,    SPRING_SPREAD_RANGE,     2),
    PF_WIND_RESPONSE_ROW(tipLag,          TIP_LAG_RANGE,           2),
```

**5.** In `PackParameters`, under the line with `.swellWeight`:

```cpp
        // Spring
        .springFrequency = clampTo(settings.springFrequency, SPRING_FREQUENCY_RANGE),
        .springDamping   = clampTo(settings.springDamping, SPRING_DAMPING_RANGE),
        .springSpread    = clampTo(settings.springSpread, SPRING_SPREAD_RANGE),
        .tipLag          = clampTo(settings.tipLag, TIP_LAG_RANGE),
```

**6.** In `drawGrassPanel`, after the **Gusts** node and its blank line, with a blank line after it:

```cpp
            if (ImGui::TreeNode("Spring"))
            {
                windSlider("Spring frequency (Hz)", &settings.springFrequency, SPRING_FREQUENCY_RANGE, "%.2f");
                windSlider("Spring damping (ratio)", &settings.springDamping, SPRING_DAMPING_RANGE, "%.2f");
                windSlider("Spring spread", &settings.springSpread, SPRING_SPREAD_RANGE, "%.2f");
                windSlider("Tip lag (s)", &settings.tipLag, TIP_LAG_RANGE, "%.2f");
                ImGui::TreePop();
            }
```

**Count again.** With 14 floats more the block has 592 + 23 × 4 = 684 bytes, and the table
has 23 rows. So in `GrassTypes.h`, change 628 to 684 in the assert for
`sizeof(GrassParameters)`. In `GrassField.h`, change 9 to 23 in the one below the table. And
under the assert for `sampleCount` goes one that stays:

```cpp
    static_assert(offsetof(GrassParameters, frontSpeed) == 592, "GrassParameters alignment drifted.");
```

(This is a good place for a pause. It builds, and 14 new sliders do nothing.)

> **Jump:** a front is a line, and not a spot. *Along* the wind it has a place, and that moves.
> *Across* the wind it has a shape, and that stays. Keep the two apart.

### How long ago?

Leave out everything irregular for a moment. The fronts stand in a row, 17 m apart, and
travel at 5.5 m/s. Chapter 42's wind tells you how far it has come since the program began:
`windDirection.zw`. After 10 seconds that is 55 m.

**Work it out:** at the beginning one of the fronts stood at 0. A clump stands at 20 m,
downwind of that. How long ago did the last front pass it? And the one before that? (Think
of somebody who travels with the fronts. What do they see?)

<details>
<summary>Check your answer</summary>

Whoever travels with the fronts sees them stand still, at −34, −17, 0, 17 m and so on. For
them it is the clump that drifts, backwards, and it is at 20 − 55 = −35 m now. The front at
−34 m is 1 m downwind of it, so it passed 1 / 5.5 = 0.18 s ago. The one at −17 m is 18 m
downwind, and passed 3.3 s ago. And the one at −51 m has not arrived yet.

Nobody needs a clock for that, and nobody remembers anything. A place and one sum are enough.

</details>

How far a front is downwind of a clump is called its **lead**. The lead divided by the speed of the
fronts is the time since it came.

**Work it out:** a push lasts for as long as the front takes to travel its own length, and
that is 3 to 6 m. How long is that? One swing takes 1.28 s. Is the push still there when the
clump swings back?

<details>
<summary>Check your answer</summary>

0.55 to 1.09 s, or 0.43 to 0.85 of a swing. That is long enough to get the spring going. And
it is over before the first swing is.

</details>

### What bends a front

Straight lines at equal distances look like a machine. Real fronts bend, and they are strong
in one place and weak in another. A noise can do that.

**Work it out:** Chapter 27's noise has two coordinates. You could read it at the clump's
place among the fronts, and take that for the strength of the front. Follow one clump while
one front passes over it. What goes wrong?

<details>
<summary>Check your answer</summary>

The clump drifts through that noise, so the front changes its strength while it passes. Then
the push is no longer one step up and one step down.

The strength may depend only on the place *along the line*. So the noise gets one
coordinate, the place across the wind, and every front has a noise of its own.

</details>

In `GrassWindSource.h`, between `dragBend` and `stepResponse`:

```cpp
// The lean is not a field that drifts past. A gust is a front: a line across the wind that travels downwind and
// pushes the grass for a short while. Each clump answers a front the way a damped spring answers a push that starts
// and later stops, so after the push it swings back past where it stood and rings once or twice. The spring is
// linear, so the answer to a front is a closed form of the time since the front arrived: no state, no taps. The
// answer at a clump is the sum over the fronts that have passed it. A front is a long line, so clumps along the same
// crest are pushed together; clumps further downwind repeat the swing later, so the ring travels with the front.

// A random number in [0, 1) from a lattice point and a salt: the top 24 bits of a pcgHash, as randomFloat does.
PF_WIND_FUNCTION float hash01(int j, int k, uint salt)
{
    return float(pcgHash(uint(j) * 73856093u ^ uint(k) * 19349663u ^ salt * 83492791u) >> 8u) * (1.0f / 16777216.0f);
}

// Smooth noise in [0, 1] along a front's crest: lattice spacing 1 in crestCoordinate, one noise per front (and salt),
// blended with gradientNoise's quintic. Everything that varies across the wind goes through it, so no neighbours
// differ by a step.
PF_WIND_FUNCTION float crestNoise(float crestCoordinate, int frontIndex, uint salt)
{
    float lower    = floor(crestCoordinate);
    float fraction = crestCoordinate - lower;
    float fade     = fraction * fraction * fraction * (fraction * (fraction * 6.0f - 15.0f) + 10.0f);
    int   cell     = int(lower);
    return mix(hash01(frontIndex, cell, salt), hash01(frontIndex, cell + 1, salt), fade);
}
```

`hash01` makes a random number out of two whole ones and a **salt**. With another salt you
get other numbers, so one front can have a noise for its bend, and another one for its
strength. `crestNoise` goes from one of these numbers to the next with the curve of Chapter
27, so nothing changes by a step. (The hash is [Chapter 20, section 4](20-Compute-Fundamentals.md#4-storage-images)'s.)

### Which fronts does a clump ask?

It cannot ask all of them. It asks eight: the one that is about to come, and seven that have
passed. As it drifts on among the fronts, a new one joins this list from time to time, and
the oldest one drops out.

**Work it out:** when a front drops out, it is at least 108 m away. (That is seven spacings,
less what the jitter and the bend can take off.) What does the grass do in that frame? At
5.5 m/s it passed 19.6 s ago, and the swing dies like e^(−1.005 *t*). And in a storm of 15
m/s, with the softest spring that the sliders allow? There it passed 7.2 s ago, and the
swing dies like e^(−0.19 *t*).

<details>
<summary>Check your answer</summary>

At 5.5 m/s 3 × 10⁻⁹ of the swing are left, and nobody sees that go. In the storm a quarter
is left, and the grass would jump.

So every front has to fade before it drops out. Between 3.4 and 5.4 spacings downwind of the
clump its weight goes down to 0, and the one that drops out is at least 6.35 spacings away.
The one that joins is still upwind, by 0.35 spacings or more. So neither of them does
anything at that moment.

</details>

These numbers, and all others that the fronts share, go into `GrassWindSource.h`, above the
comment `// Guards for a zero-filled parameter block`, with no blank line between them. The
last five wait for section 5:

```cpp
// Fronts: the gust layer and the ripple layer are the same loop with different numbers.
const int   FRONT_SLOTS          = 8;      // fronts looked at per clump: the one that leaves last fades out before it drops off
const float OCCUPANCY_RAMP       = 0.3f;   // width of the noise ramp that says whether a crest carries a push at a point
const float FRONT_FADE_START     = 3.4f;   // a front's weight falls to nothing between these two distances behind the clump,
const float FRONT_FADE_END       = 5.4f;   // in spacings
const uint  GUST_SALT            = 0u;     // hash salts: the two layers draw different noise
const uint  RIPPLE_SALT          = 10u;
const float RIPPLE_CREST_LENGTH  = 4.0f;   // the ripples' crest length (metres per cell of crest noise), bend (spacings),
const float RIPPLE_CREST_BEND    = 0.8f;   // and push length (metres, shortest and longest): constants, not sliders
const float RIPPLE_LENGTH_MIN    = 1.0f;
const float RIPPLE_LENGTH_MAX    = 2.0f;
```

<a id="ch53-fronts"></a>

### Attempt CH53-fronts: fronts that travel

Write one layer of fronts, as one function in `GrassWindSource.h`, between `stepResponse`
and `softLimit`. `vec2 frontResponse(...)` returns how one clump leans because of these
fronts: now, and a moment ago. It counts in pushes. 1 is where a full push wants the clump.

It gets, in this order:

1. where the clump stands along the wind and across it, for somebody who travels with the fronts;
2. the frequency of its spring, in radians a second, and the damping;
3. the speed of the fronts, and the **tip lag**, which is that moment ago, in seconds;
4. the spacing and the jitter, the length and the bend of the crests;
5. the occupancy, the shortest and the longest push, a baseline, the size floor, and the salt.

What it has to do:

- Go over `FRONT_SLOTS` fronts. The first one stands at or just upwind of the clump.
- Front *i* stands at *i* spacings, and a hash moves it by up to `jitter` spacings to either
  side. A noise along its crest bends it, by `crestBend` spacings from one end to the other.
- One cell of such a noise is as long as `crestLength`. Three more of them say whether there
  is a push here at all, how large it is, and how long it lasts. The first one goes through
  a ramp, `OCCUPANCY_RAMP` wide, that begins at 1 − occupancy. So a push fades out along the
  crest, and does not break off there. The second one goes from the size floor to 1.
- The size is the first two, multiplied. Then `mix(baseline, 1.0f, size)` lifts it. The
  gusts will pass a baseline of 0, and section 5 will not.
- Its weight is the size times the fade.
- Each front adds its weight times a push that began and ended.

**Acceptance:** Checkpoint 7.

**Transfer:** the wind sources of Chapter 52 are places, and not lines. Which of these ideas
would you keep for them? And how would a clump find the ones that matter?

<details>
<summary>Hint 1: from a lead to a push</summary>

The lead gives you the time since the push began. It ended when the front had gone on by its
own length. So how long ago was that?

</details>

<details>
<summary>Hint 2: who may decide what</summary>

A front must stand at the same place for every clump. So its jitter may depend on nothing but its
number. The noises along the crest depend on its number, and on the place across the wind.

</details>

<details>
<summary>Hint 3: a moment ago</summary>

The second answer is the same sum with every time earlier by the tip lag. Both come out of
one loop. A front that has not arrived needs no test: its times are negative, and
`stepResponse` answers 0.

</details>

<details>
<summary>Worked solution: <code>frontResponse</code></summary>

```cpp
// One layer of fronts at one clump. alongWind is the clump's distance along the wind and acrossWind across it, both in
// the frame the fronts travel with. Front frontIndex sits near slot frontIndex (its spacing is irregular), its crest
// bends with the noise across the wind, and it has a push of its own length that is there or not along the crest. A
// front has passed the clump once it lies downwind of it. Returns (the answer now, the answer one tip lag ago): a true
// delay, the step answers evaluated at t - tipLag, for the tip. FRONT_SLOTS fronts cover the ring. The ripples are a
// second, small layer of the same fronts (closer together, shorter, bent more), so nothing is ever still.
PF_WIND_FUNCTION vec2 frontResponse(float alongWind, float acrossWind, float naturalFrequency, float dampingRatio,
                                    float frontMetresPerSecond, float tipLag, float spacing, float jitter, float crestLength,
                                    float crestBend, float occupancy, float lengthMin, float lengthMax, float baseline,
                                    float sizeFloor, uint salt)
{
    float crestCoordinate = acrossWind / crestLength;
    int   firstSlot       = int(floor(alongWind / spacing));
    vec2  answer          = vec2(0.0f);
    // salt + 1, 6, 3, 4, 5: one noise each for the slot jitter, crest bend, occupancy, size and length
    for (int slotOffset = 0; slotOffset < FRONT_SLOTS; ++slotOffset)
    {
        int   frontIndex     = firstSlot + slotOffset;
        float slot           = (float(frontIndex) + jitter * (2.0f * hash01(frontIndex, 0, salt + 1u) - 1.0f)) * spacing;
        float frontPosition  = slot + crestBend * spacing * (crestNoise(crestCoordinate, frontIndex, salt + 6u) - 0.5f);
        float lead           = frontPosition - alongWind;   // metres the front is downwind of the clump
        float occupancyNoise = crestNoise(crestCoordinate, frontIndex, salt + 3u);
        float sizeNoise      = crestNoise(crestCoordinate, frontIndex, salt + 4u);
        float lengthNoise    = crestNoise(crestCoordinate, frontIndex, salt + 5u);
        // size: 0 where the crest carries no push, up to 1 where it does; sizeFloor is the smallest an occupied push gets
        float size = clamp((occupancyNoise - (1.0f - occupancy)) / OCCUPANCY_RAMP, 0.0f, 1.0f) * (sizeFloor + (1.0f - sizeFloor) * sizeNoise);
        size = mix(baseline, 1.0f, size);
        float pushLength = mix(lengthMin, lengthMax, lengthNoise);
        float weight = size * (1.0f - smoothstep(FRONT_FADE_START * spacing, FRONT_FADE_END * spacing, lead));
        if (weight <= 0.0f) { continue; }
        float sinceStart = lead / frontMetresPerSecond;
        float sinceEnd   = (lead - pushLength) / frontMetresPerSecond;
        answer += weight * vec2(stepResponse(sinceStart, naturalFrequency, dampingRatio) - stepResponse(sinceEnd, naturalFrequency, dampingRatio),
                                stepResponse(sinceStart - tipLag, naturalFrequency, dampingRatio) - stepResponse(sinceEnd - tipLag, naturalFrequency, dampingRatio));
    }
    return answer;
}
```

`salt + 1` to `salt + 6` give each noise its own numbers. Section 5's layer has a salt that is ten
higher, so no two of them meet.

Two fronts can stand as close as 1.7 m, and where they bend toward each other they can even
cross. That does no harm. The spring is linear, so two pushes add up like two waves.

**The transfer.** You would keep the push that begins and ends, the time since it came, and
the fade. The spring does not care what pushed it. But the sources do not stand in a row, so
`floor` finds none of them. The loop would go over a list of those that are alive. And each
has its own path, so each has to tell its own time.

</details>

### The fronts, in the shader that makes the grass

All of this goes into `GrassGenerateKernel.glsl`. First a heading, right above `// Lean`,
with no blank line between them:

```glsl
// Wind response constants (Chapter 53).
// The fronts' constants (slots, ramp, fade, salts, the ripples' crest and length, the guards and the lean-limit guard)
// are in GrassWindSource.h, which the CPU tests compile too.
```

In `main`, above the line that begins with `float steadyAngle`, the clump's place among the fronts:

```glsl
    vec2  windAlong  = grass.windDirection.xy;
    vec2  windAcross = vec2(-windAlong.y, windAlong.x);
    vec2  windTravel = grass.windDirection.zw;
    vec2  frontFrame = xz - grass.frontSpeed * windTravel;   // the frame the fronts keep still in
    float alongWind  = dot(frontFrame, windAlong);
    float acrossWind = dot(frontFrame, windAcross);
    float frontMetresPerSecond = max(grass.frontSpeed * grass.windSpeed, MIN_FRONT_SPEED);
    float dampingRatio         = clamp(grass.springDamping, MIN_DAMPING, MAX_DAMPING);
    float tipLag               = max(grass.tipLag, 0.0);
```

The first six lines give the place that somebody sees who travels with the fronts.
(`frontSpeed` is 1 by default, so the fronts travel as fast as the wind.) The last three are
the speed, the damping and the tip lag, each with its smallest value. Below them goes the
frequency, for now the same for every clump, and then the call:

```glsl
    float naturalFrequency = 6.2831853 * grass.springFrequency;
```

```glsl
    vec2  gustAnswer = frontResponse(alongWind, acrossWind, naturalFrequency, dampingRatio, frontMetresPerSecond, tipLag,
                                     max(grass.gustSpacing, MIN_FRONT_METRES), grass.gustJitter,
                                     max(grass.gustCrestLength, MIN_FRONT_METRES), grass.gustCrestBend, grass.gustOccupancy,
                                     grass.gustLengthMin, max(grass.gustLengthMax, grass.gustLengthMin),
                                     /* baseline: gusts have none */ 0.0, grass.frontSizeFloor, GUST_SALT);
```

**How large is a full push?** A gust blows harder than the mean wind, by the **Gust
strength** of the wind. In this demo that is 0.6, so 1.6 times as hard.

**Work it out:** how much farther does that bend the grass? At 5.5 m/s the drag curve gives
0.272, and at the gust's 8.8 m/s 0.489. Multiply what it rises by with `gustLean`, 1.5. How
far does the clump get in its first swing, 1.527 times as far as the push wants it? And how
large is a full push in a wind of 11 m/s, where the curve gives 0.599 and 0.793?

<details>
<summary>Check your answers</summary>

1.5 × (0.489 − 0.272) = 0.325 rad, or 19 degrees. With the steady lean, the first swing gets
to 0.095 + 0.325 × 1.527 = 0.59 rad. The soft stop leaves 0.55 of it, or 32 degrees.

At 11 m/s a full push is 0.29 rad. That is less, although the wind is twice as strong: a
storm holds the grass down, and its gusts add little.

</details>

Under the line that begins with `float steadyAngle`:

```glsl
    float gustSpan      = grass.gustLean * (dragBend(grass, grass.windSpeed * (1.0 + grass.windStrength)) - dragBend(grass, grass.windSpeed));
```

And the two leans get their gusts. The lines that begin with `float baseLean` and `float tipLean`
become

```glsl
    float baseLean = softLimit(grass, steadyAngle + gustSpan * gustAnswer.x);
```

```glsl
    float tipLean = softLimit(grass, steadyAngle + gustSpan * gustAnswer.y);
```

### A blade that answers late

The tip of a blade answers later than its foot. And one blade of a tuft should answer later
than the next, or the whole tuft moves as one block. To ask the spring again for every blade
would cost too much. But a blade already has two angles: how the clump leans now, and how it
leaned a tip lag ago. So a blade that is a little late is somewhere between the two.

In `GrassVertexKernel.glsl`, in `bladeLeans`, in place of `return blade.representation.zw;`:

```glsl
    float bladeDelay = fract(blade.variation.x * 7.9 + 0.37) * grass.bladeLagSpread;
    float laggedShare = clamp(bladeDelay / max(grass.tipLag, MIN_TIP_LAG), 0.0, 1.0);
    return vec2(mix(blade.representation.z, blade.representation.w, laggedShare), blade.representation.w);
```

**Work it out:** a blade is 0.05 s late, and the tip lag is 0.25 s. The clump leans by 0.40
rad now, and leaned by 0.30 a tip lag ago. By how much does the foot of this blade lean? And
can a blade ever run ahead of its clump?

<details>
<summary>Check your answers</summary>

It takes 0.05 / 0.25 = a fifth of the way back: 0.40 − 0.2 × 0.10 = 0.38 rad. And no. A mixture lies
between its two numbers, and both of them are the clump's own.

</details>

### Checkpoint 7: first a machine, then a wind

Build, and look from above in the Wind view, as at checkpoint 4. There are bands now. But
before you look at them, make them as regular as they can be. Open **Gusts**, and set **Gust
jitter (spacings)** to 0, **Gust crest bend (spacings)** to 0, **Front size floor** to 1,
and **Gust length max (m)** to 3.

Straight lines come in at the bottom of the picture and go out at the top, one every 3.1
seconds. Where a front pushes, the grass is orange. Right behind that it is blue, because
there it has swung back past its steady lean.

**Work it out:** behind the blue comes a paler orange, and then a paler blue. Where have you
seen that before? How far apart are two oranges of the same front? And here and there a line
breaks off all the same. Which of the ten sliders is that?

<details>
<summary>Check your answer</summary>

In the third column of section 3's table. Here it lies on the ground: the farther a clump is
behind the front, the later it is in its swing. One swing takes 1.28 s, and in that time the
front goes 5.5 × 1.28 = 7 m.

The line breaks off because of **Gust occupancy**. At 0.95 a few places along the lines
carry no push, or hardly any.

</details>

Now put the four sliders back, one after the other: to 0.45, 0.4, 0.15 and 6. **Say each
time what it will add,** before you do it.

<details>
<summary>Check your answers</summary>

- The jitter: the lines are no longer at equal distances.
- The bend: they bend.
- The size floor: a line is strong in one place, and weak in another.
- The longest push: some are broad, and others narrow.

And together they look like a wind.

![Two aerial views of a grass field coloured by wind, side by side. Left: soft mottled blue and pink blotches. Right: curved orange bands with blue bands behind them.](images/53-wind-view-aerial.png)

Left is Chapter 42's wind, and right the finished one of this chapter, at the same moment. The wind
blows up, and 20 degrees to the right.

</details>

(As a flag: `--grass-response gustJitter=0`, and so on. With only that one the fronts are 17 m apart
again, but they still bend.)

**How fast do the bands go?** These two runs save one picture each, two seconds apart.
**Predict** how far a band has moved from the first to the second:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --sky sun --msaa 4 --grass-view aerial --grass-debug-view wind `
    --fixed-dt 0.016666667 --frames 600 --capture-output fronts-600.bmp
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --sky sun --msaa 4 --grass-view aerial --grass-debug-view wind `
    --fixed-dt 0.016666667 --frames 720 --capture-output fronts-720.bmp
```

<details>
<summary>Check your answer</summary>

2 × 5.5 = 11 m, with the wind. The picture shows 29 m of ground from bottom to top. So the
band is more than a third of the picture farther up.

This is the same over twenty seconds. The column of pixels in the middle was taken out of
301 pictures, and all of them stand side by side. So whatever travels becomes a slanted
stripe:

![Two time-against-position charts of a 28 m line through the Wind view, time from 10 to 30 seconds. Top, Chapter 42: broad, faint, slowly climbing blotches. Bottom, Chapter 53: many steep parallel stripes of orange each followed by blue, climbing to the right, with one dashed reference line in each panel over the first few seconds.](images/53-kymograph-42-vs-53.png)

Above is Chapter 42, below this chapter. Its fronts climb at about 5.9 m/s. (The line stands
20 degrees off the wind, so 5.5 / cos 20° = 5.85 was to be expected.) They come 2 to 6
seconds apart, sometimes in pairs. Chapter 42's spots climb at 3.2 m/s, without an edge, and
no blue follows them. The dashed line in each half shows the speed of the wind. The sharp
little patches are the demo's ball.

</details>

**Three more sliders.** **Say first** what each of them will do to the bands, and to the
blue behind them. Then try it, and put it back before you go on:

- **Gust spacing (m)** at 34, and not 17;
- **Front speed (x wind)** at 2, and not 1;
- **Gust lean (rad)**, under **Lean**, at 3, and not 1.5.

(While you drag the first two, the bands jump or race. Look when you have let go. Section 7
says why.)

<details>
<summary>Check your answers</summary>

- Half as many bands. Each is as broad as before, because the length of a push is in metres.
- They go twice as fast. But a swing still takes 1.28 s. So everything behind a front lies
  twice as far apart, and the blue is twice as broad.
- The same bands, with far more orange and blue. From close to the ground you see the grass
  go down nearly to its soft stop, and swing back far against the wind.

</details>

**The spring.** Under **Spring**, set **Spring damping (ratio)** to 0.9. **What goes?** Then put it
back to 0.2, and try **Spring frequency (Hz)** at 0.3 and at 3.

<details>
<summary>Check your answers</summary>

At 0.9 the blue goes, and with it the swing back, as with `step.exe 0.9`. A slow spring
draws the bands broad and soft, and a fast one draws many thin lines close together.

</details>

**From close to the ground,** as at checkpoint 1, watch one clump while a front passes.
Which goes first, the foot of a blade or its tip? Set **Tip lag (s)** to 0, and to 0.5. Then
look at a whole tuft. Under **Blades**, set **Blade lag spread (s)** to 0, and to 0.3.

<details>
<summary>What you see</summary>

The foot goes first, and the tip follows a quarter of a second later. With a lag of 0 the
blade moves as one, and with a spread of 0 the whole tuft does. At 0.3 its blades go one
after the other.

![Two builds of the Grass demo at the grazing view, two rows of nine close-up frames each, one frame every 0.2 s. The Chapter 42 rows barely change. In the Chapter 53 rows the blades lean to the right, swing back to the left, then stand near upright.](images/53-swing-strip.png)

One front over one tuft, a picture every 0.2 s, with the wind from left to right. The upper
two rows are Chapter 42, and hardly move. In the lower two the front comes at 24.2 s, and
the blades go over, swing back past upright at about 25 s, and settle. (This is the finished
chapter. The brighter blades are section 6, and the small unrest before and after is section
5.)

</details>

Last, run `TutorialGrassImpostorGpuTests` again, with the command of checkpoint 4. It still
leaves all these new fields at 0, and must still pass.

---

## 5. Nothing is ever still

Watch one patch of grass from close to the ground, for ten seconds. A front passes, and the clumps
ring. Then they stand still, until the next one comes.

**Work it out:** the ring dies like e^(−1.005 *t*). After how long is a twentieth of it
left? And how long is it to the next front, on average and at most? The fronts stand 17 m
apart, and the jitter moves each by up to 0.45 spacings.

<details>
<summary>Check your answers</summary>

After ln 20 / 1.005 = 3.0 s. On average the next front comes after 3.1 s. But two neighbors
can be 1.9 spacings apart, and that takes 5.9 s. And some fronts are too weak to notice. So
the grass often stands still for seconds. Real grass never does.

</details>

So the pauses need something small that never stops. And there is a second fault. Look along
a line after a front has passed: all of its clumps swing in the same rhythm, like soldiers.
So every clump gets a rhythm of its own, between 0.68 and 0.92 swings a second.

**Work it out:** the quick way is a random number for each clump. Take two neighbors, one
with 0.68 and one with 0.92. After how many seconds do they swing in opposite directions?
How much of the swing is left then? (It dies like e^(−1.26 *f t*), where *f* is the number
of swings a second.) What does a meadow of such neighbors look like?

<details>
<summary>Check your answers</summary>

They part by 0.24 swings a second, so after 0.5 / 0.24 = 2.1 s they are opposite. The slow
one still has 17 % of its swing then, and the fast one 9 %. That would be so everywhere,
because any two neighbors can draw such numbers. After every front the meadow would look
torn.

</details>

> **Jump:** until now clumps differed only by where they stand. From here on each has a
> rhythm and a strength of its own. Keep one rule: what differs from clump to clump must
> come from a *smooth* noise, and never from a random number for each. Then neighbors are
> always nearly alike.

### The Ripples group arrives

Ripples are a second layer of fronts: small, close together, and never quite gone. You will move
`rippleStrength`. In all six places they stand between **Gusts** and **Spring**.

**1.** In `GrassTypes.h`, under the line with `swellWeight`:

```glsl
    /* Ripples: the small layer, so nothing is still */
    float rippleStrength;  /* the ripples' answer as a share of a gust's */
    float rippleSpacing;   /* metres between ripple fronts */
    float rippleJitter;    /* how far a ripple front moves off its slot, in spacings */
    float rippleOccupancy; /* share of a ripple crest that carries a ripple */
    float rippleBaseline;  /* share of its full size every ripple front keeps, even off its occupied stretch */
```

**2.** In `GrassSettings`, under the line with `swellWeight`:

```cpp
    // Ripples: the small layer, so nothing is still
    float     rippleStrength   = 0.2f;   // the ripples' answer as a share of a gust's
    float     rippleSpacing    = 3.75f;  // metres between ripple fronts
    float     rippleJitter     = 0.45f;  // how far a ripple front moves off its slot, in spacings
    float     rippleOccupancy  = 0.55f;  // share of a ripple crest that carries a ripple
    float     rippleBaseline   = 0.2f;   // share of its full size every ripple front keeps, even off its occupied stretch
```

**3.** In `GrassField.h`, under the definition of `SWELL_WEIGHT_RANGE`:

```cpp
inline constexpr WindRange RIPPLE_STRENGTH_RANGE     { 0.0f, 0.6f };
inline constexpr WindRange RIPPLE_SPACING_RANGE      { 2.0f, 12.0f };
inline constexpr WindRange RIPPLE_JITTER_RANGE       { 0.0f, 0.45f };
inline constexpr WindRange RIPPLE_OCCUPANCY_RANGE    { 0.0f, 1.0f };
inline constexpr WindRange RIPPLE_BASELINE_RANGE     { 0.0f, 1.0f };
```

**4.** In `WIND_RESPONSE_SETTINGS`, under the row with `swellWeight`:

```cpp
    // Ripples: the small layer
    PF_WIND_RESPONSE_ROW(rippleStrength,  RIPPLE_STRENGTH_RANGE,   2),
    PF_WIND_RESPONSE_ROW(rippleSpacing,   RIPPLE_SPACING_RANGE,    2),
    PF_WIND_RESPONSE_ROW(rippleJitter,    RIPPLE_JITTER_RANGE,     2),
    PF_WIND_RESPONSE_ROW(rippleOccupancy, RIPPLE_OCCUPANCY_RANGE,  2),
    PF_WIND_RESPONSE_ROW(rippleBaseline,  RIPPLE_BASELINE_RANGE,   2),
```

**5.** In `PackParameters`, under the line with `.swellWeight`:

```cpp
        // Ripples
        .rippleStrength  = clampTo(settings.rippleStrength, RIPPLE_STRENGTH_RANGE),
        .rippleSpacing   = clampTo(settings.rippleSpacing, RIPPLE_SPACING_RANGE),
        .rippleJitter    = clampTo(settings.rippleJitter, RIPPLE_JITTER_RANGE),
        .rippleOccupancy = clampTo(settings.rippleOccupancy, RIPPLE_OCCUPANCY_RANGE),
        .rippleBaseline  = clampTo(settings.rippleBaseline, RIPPLE_BASELINE_RANGE),
```

**6.** In `drawGrassPanel`, after the **Gusts** node and its blank line, with a blank line after it:

```cpp
            if (ImGui::TreeNode("Ripples"))
            {
                windSlider("Ripple strength (x gust lean)", &settings.rippleStrength, RIPPLE_STRENGTH_RANGE, "%.2f");
                windSlider("Ripple spacing (m)", &settings.rippleSpacing, RIPPLE_SPACING_RANGE, "%.2f");
                windSlider("Ripple jitter (spacings)", &settings.rippleJitter, RIPPLE_JITTER_RANGE, "%.2f");
                windSlider("Ripple occupancy", &settings.rippleOccupancy, RIPPLE_OCCUPANCY_RANGE, "%.2f");
                windSlider("Ripple baseline", &settings.rippleBaseline, RIPPLE_BASELINE_RANGE, "%.2f");
                ImGui::TreePop();
            }
```

**Count again.** Five more: 592 + 28 × 4 = 704 bytes, and 28 rows. Change 684 to 704 in
`GrassTypes.h`, and 23 to 28 in `GrassField.h`.

### A smooth number, and a random one

In `GrassGenerateKernel.glsl`, right between the heading of section 4 and `// Lean`, with no
blank line on either side:

```glsl
// Spring and gain: what neighbouring clumps differ by. Both are gradient noise on 6 m cells, so a clump never differs
// from its neighbour by a jump: a clump 0.4 m downwind must not differ by more than 2 degrees.
const float SPRING_SPREAD_CELL        = 6.0;   // metres per cell of the spring frequency's spread
// where this noise is read, so the three noises differ
const vec2  SPRING_SPREAD_OFFSET      = vec2(41.3, 17.9);
const float SPRING_SPREAD_NOISE_RANGE = 0.7;   // the noise's range, divided out so the spread fills -1..1
const float CLUMP_GAIN_CELL           = 6.0;   // metres per cell of the per-clump gain
const vec2  CLUMP_GAIN_OFFSET         = vec2(12.7, 63.1);
const float CLUMP_GAIN_NOISE_RANGE    = 0.5;
const float CLUMP_GAIN_MIN            = 0.7;   // each clump pushes a little differently: the gain runs from this to the next
const float CLUMP_GAIN_MAX            = 1.3;
const float BLADE_GAIN_MIN            = 0.75;  // a blade's own gain on its clump's answer: this plus a share of the span
const float BLADE_GAIN_SPAN           = 0.5;
// Swell: the slow noise that lifts and lowers the gusts and breathes the steady lean.
const float SWELL_DRIFT          = 0.8;   // the swell travels at this share of the wind's drift
const float SWELL_CELLS_PER_GUST = 7.0;   // swell cell size, in world-wind gust sizes
const vec2  SWELL_OFFSET         = vec2(3.1, 7.7);
const float SWELL_NOISE_RANGE    = 0.24;
const float SWELL_LIMIT          = 2.0;   // the swell's range, -2..2
const float SWELL_ENVELOPE_MIN   = 0.3;   // the gusts' envelope, 1 plus the swell weight times the swell, stays inside this
const float SWELL_ENVELOPE_MAX   = 1.7;
```

After all of these constants, below `MIN_GUST_SCALE`, two functions:

```glsl
// Gradient noise on cells of cellMetres metres, divided by noiseRange and mapped to [0, 1]: what neighbouring clumps
// differ by (spring frequency, gain).
float smoothNoise01(vec2 xz, vec2 offset, float noiseRange, float cellMetres)
{
    return 0.5 + 0.5 * clamp(gradientNoise(xz / cellMetres + offset) / noiseRange, -1.0, 1.0);
}
```

```glsl
// A blade's own gain on the gust's answer, 0.75 to 1.25, from its random number: the blades of one tuft do not lean
// alike. It goes inside the soft stop (the clump's lean is soft-stopped for the impostors and the Wind view; each
// blade's own is soft-stopped too), so no blade leans past the limit.
float bladeGain(float bladeRandom)
{
    return BLADE_GAIN_MIN + BLADE_GAIN_SPAN * fract(bladeRandom * 23.1 + 0.29);
}
```

`smoothNoise01` is Chapter 27's noise, brought to 0 … 1. One of its cells is 6 m wide, so a
clump and the one beside it get nearly the same number, and yet a meadow has many different
ones. `bladeGain` is a random number for each blade. That is allowed, because the blades of
one tuft *should* differ.

<a id="ch53-never-still"></a>

### Attempt CH53-never-still: nothing is ever still

Four things are missing in `main`. `frontResponse` stays as it is.

- **Ripples.** Call it a second time, with the settings of **Ripples** and the constants
  that begin with `RIPPLE_`. What comes out is added to the answer of the gusts, times
  `grass.rippleStrength`.
- **A swell.** A slow, wide noise makes the gusts strong in one part of the field, and weak
  in another. One of its cells is `SWELL_CELLS_PER_GUST` gust sizes wide
  (`grass.gustScale`), and it drifts with `SWELL_DRIFT` of the wind. Divided by
  `SWELL_NOISE_RANGE`, and held at `SWELL_LIMIT`, it goes from −2 to 2. The gusts are
  multiplied by 1 + `grass.swellWeight` × swell, held between `SWELL_ENVELOPE_MIN` and
  `SWELL_ENVELOPE_MAX`. And the steady lean feels a wind that is 1 + `STEADY_BREATH` ×
  `grass.swellWeight` × `grass.windStrength` × swell times as strong.
- **A rhythm.** The frequency of a clump lies up to `grass.springSpread` above or below the setting.
- **A strength.** Each clump takes a gust with a gain of its own, and each of its blades
  with one more.

Decide before you write: which of the four gets a smooth noise, and which more fronts? Which
argument of `frontResponse` keeps a ripple from ever going away? And where must a blade's
own gain go, so that no blade gets past the soft stop?

**Acceptance:** Checkpoint 8.

**Transfer:** the swell moves the steady lean, too, between 4 and 6.9 degrees. You will not
see that in the Wind view. Why not?

<details>
<summary>Hint 1: a second call</summary>

Everything that makes a layer what it is comes in as an argument. So the second call has the
same shape as the first, with other names. The gusts pass a baseline of 0, and the ripples
have one.

</details>

<details>
<summary>Hint 2: from 0 … 1 to a range</summary>

`2.0 * smoothNoise01(...) - 1.0` goes from −1 to 1, and is right for something that lies
above or below. `mix(low, high, smoothNoise01(...))` is right for a gain.

</details>

<details>
<summary>Hint 3: the order</summary>

First the ripples' answer. Then the swell, and with it the steady angle. Then the size of a
full push, and the clump's gain. Then the two answers become one, and at last the two leans
go through the soft stop. The blade's gain comes later, where its record is written.

</details>

<details>
<summary>Worked solution: ripples, a swell, and two gains</summary>

In place of section 4's line with `float naturalFrequency`:

```glsl
    float naturalFrequency     = 6.2831853 * grass.springFrequency
        * (1.0 + grass.springSpread
                 * (2.0 * smoothNoise01(xz, SPRING_SPREAD_OFFSET, SPRING_SPREAD_NOISE_RANGE, SPRING_SPREAD_CELL) - 1.0));
```

Then delete the lines that begin with `float steadyAngle`, `float gustSpan`, `float baseLean` and
`float tipLean`. After the statement with `gustAnswer`:

```glsl
    vec2  rippleAnswer = frontResponse(alongWind, acrossWind, naturalFrequency, dampingRatio, frontMetresPerSecond, tipLag,
                                       max(grass.rippleSpacing, MIN_FRONT_METRES), grass.rippleJitter,
                                       RIPPLE_CREST_LENGTH, RIPPLE_CREST_BEND, grass.rippleOccupancy, RIPPLE_LENGTH_MIN,
                                       RIPPLE_LENGTH_MAX, grass.rippleBaseline, grass.frontSizeFloor, RIPPLE_SALT);
    // The slow swell lifts and lowers the gusts (the ripples keep their size in a trough) and breathes the steady lean.
    float swellNoise    = clamp(gradientNoise((xz - SWELL_DRIFT * windTravel)
                                              / (SWELL_CELLS_PER_GUST * max(grass.gustScale, MIN_GUST_SCALE)) + SWELL_OFFSET)
                                / SWELL_NOISE_RANGE, -SWELL_LIMIT, SWELL_LIMIT);
    float swellEnvelope = clamp(1.0 + grass.swellWeight * swellNoise, SWELL_ENVELOPE_MIN, SWELL_ENVELOPE_MAX);
    float steadyAngle   = grass.steadyLean * dragBend(grass, grass.windSpeed * (1.0 + STEADY_BREATH * grass.swellWeight * grass.windStrength * swellNoise));
    float gustSpan      = grass.gustLean * (dragBend(grass, grass.windSpeed * (1.0 + grass.windStrength)) - dragBend(grass, grass.windSpeed));
    float clumpGain     = mix(CLUMP_GAIN_MIN, CLUMP_GAIN_MAX, smoothNoise01(xz, CLUMP_GAIN_OFFSET, CLUMP_GAIN_NOISE_RANGE, CLUMP_GAIN_CELL));
    vec2  combinedAnswer = swellEnvelope * gustAnswer + grass.rippleStrength * rippleAnswer;
    float baseLean      = softLimit(grass, steadyAngle + gustSpan * clumpGain * combinedAnswer.x);   // the base's, now
    float tipLean       = softLimit(grass, steadyAngle + gustSpan * clumpGain * combinedAnswer.y);   // the tip's: what the clump did one tip lag ago
```

(The line that begins with `float gust` stays below them. `gustSpan` is as it was.)

And where the blade's record is written, in place of the line with `blade.representation`:

```glsl
        // This blade's two lean angles, radians: the clump's gust answer times the blade's own gain, soft-stopped.
        float bladeGustSpan = gustSpan * clumpGain * bladeGain(blade.variation.x);
        blade.representation = vec4(proxy, fade, softLimit(grass, steadyAngle + bladeGustSpan * combinedAnswer.x), softLimit(grass, steadyAngle + bladeGustSpan * combinedAnswer.y));
```

**More fronts** are the ripples. The other three come from smooth noises, and only the gain
of a single blade is random. The **baseline** keeps every ripple at a fifth of its size,
also where its crest carries none. A ripple's push is 1 or 2 m long, so it lasts 0.2 to 0.4
s: a tap, where a gust's is a shove. One comes every 0.7 s, so there are four or five of
them between two gusts.

**The gain of a blade** goes inside the soft stop. Each blade's two angles are stopped by
themselves. The two leans of the clump keep only the clump's gain, because the Wind view and
the cards show the clump, and not a blade.

**How much is it?** A clump takes a full push with 0.7 to 1.3 times its 0.325 rad. With the
blade's gain on top it is 0.17 to 0.53 rad. The largest ripple moves a clump by 0.1 rad. The
gain is on the push alone, and never on the steady lean, so in a wind without gusts all
clumps still stand alike.

**The swell** has cells of seven gust sizes, 70 m here. It drifts with 0.8 of the wind, so
the fronts overtake it by 1.1 m/s, and grow and shrink on their way.

**The transfer.** The level is measured from the steady lean, and the steady lean is what moves.

</details>

### Checkpoint 8: what each of them is for

Build, and watch the same patch again:

```powershell
& ./Build/Artifacts/Release/SandboxGame/SandboxGame.exe `
    --demo Grass --sky sun --msaa 4 --grass-view grazing
```

The pauses are gone. Now find out who does what. Set **Ripple strength (x gust lean)**,
**Swell weight** and **Spring spread** to 0, and look at the patch. Look from above, too, in
the Wind view. (As flags: `--grass-response rippleStrength=0`, and the same with
`swellWeight=0` and `springSpread=0`.) Then put them back one after the other: to 0.2, 0.35
and 0.15. **Say each time what it will bring back,** before you do it.

<details>
<summary>Check your answers</summary>

- All three at 0: this is section 4 again, except for the gains.
- The ripples: something always moves now. In the Wind view there is a fine, faint pattern
  between the bands. (Set them to 0.6, and you cannot miss it.)
- The swell: for a while all bands are strong, and then for a while they are weak. The parts
  of the field that differ are about 70 m wide. That is more than the picture shows from
  above, and each takes a quarter of a minute to pass.
- The spread: after a front the clumps along the line no longer swing all together. A few
  metres on, and a few seconds later, they are out of step.

</details>

The gains have no slider. To see what they do, set `CLUMP_GAIN_MIN`, `CLUMP_GAIN_MAX` and
`BLADE_GAIN_MIN` to 1.0, and `BLADE_GAIN_SPAN` to 0.0, and build. Neighbors go over equally
far now, and the blades of a tuft differ only in how late they are. Then put the four
numbers back.

From close by this wind is finished. From far away nobody would notice it yet.

Next in this chapter: [Part 3 — Seeing the wind](RollingWindSeen.md).
