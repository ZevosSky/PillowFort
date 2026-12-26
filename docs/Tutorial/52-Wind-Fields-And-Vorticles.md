# 52 — Wind Fields and Vorticles

> **The finished program.** You work in it on this page. It has
> [a folder of its own](../BranchWorkflow.md#prepared-reference-exercises).

**Goal:** winds that blow in one place only, and only for a few seconds. You let a whirl, a
gust and a blast loose on Chapter 21's fountain. Then you write the three pieces behind
them: how winds get older and go, how strong one of them is at a given place, and what a
particle does with the wind that it finds there.

The wind of *Ghost of Tsushima* has such pieces, too: a direction for the whole island,
noise, and small winds that move about. They are called **vorticles** there, from *vortex*
and *particle*. (The formulas on this page are this guide's own.)

### Checkpoint route

| Checkpoint | What you do | What you find out |
| --- | --- | --- |
| 1, start of section 1 | Press three buttons | What a wind does to the fountain, and what it leaves alone |
| 2, after the first attempt | Write how winds get older and go | 25 lines that say `PASS`, or some that do not |
| 3, end of section 1 | Stop the time, or try to | Whose time it was |
| 4, start of section 2 | Let the whirl turn like water in a drain | What becomes of the fountain |
| 5, end of section 2 | Write the wind of one source | The three winds are back. And a fourth, of your own |
| 6, in section 3 | Let sixteen whirls pull at once | A rule that looks right, and is not |
| 7, in section 3 | Write how a particle follows the wind | What becomes of the same sixteen |

**Form:** problems over the assembled reference. That is the finished program in your
`reference-main` checkout, and this wind is in it already. So you run it first. Then you put
a mistake in, or take a piece out and write it again. Where a picture cannot tell whether it
is right, a small test can.

**Before you start,** build the program and that test. In PowerShell, at the root of the checkout:

```powershell
.\GenerateProjects.bat --tutorial-tests
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe' .\Build\Projects\PillowFort.sln /m:1 /nr:false /p:CL_MPCount=1 /p:UseMultiToolTask=true /p:MultiProcMaxCount=1 /p:EnforceProcessCountAcrossBuilds=true /p:Configuration=Release /p:Platform=x64 /t:SandboxGame,TutorialParticleWindTests
```

"Build" on this page always means the second of these lines. Close the program before you do
it. When you have changed a header below `Shaders/`, all shaders of the program are made
anew, and that takes a while. For the test alone, `/t:TutorialParticleWindTests` at the end
is enough, and it is quick.

After an experiment `git restore`, with the name of the file, brings back what stood in it.

**Read after:** [Chapter 21](21-GPU-Particles.md). This is a side road. Chapter 22 does not need it.

**ROADMAP:** step 21+ — the `Particles` demo grows.

**Prerequisites:**

- [Chapter 21, section 1](21-GPU-Particles.md#1-the-pool): what is there once, and what once for each frame in flight.
  [Section 3](21-GPU-Particles.md#3-the-passes): how a particle moves, and `exp(-k * dt)`.
- [Chapter 10, section 8](10-Cameras-And-Depth.md#8-the-cube-field): the cross product.
- [Chapter 10, section 7](10-Cameras-And-Depth.md#7-the-per-frame-buffer): a block of numbers that the CPU writes in every frame.

<details>
<summary>Where the code is</summary>

| File | What is in it |
| --- | --- |
| `Source/PillowFort/Demos/Particles/WindSources.h` | The list of the winds |
| `Shaders/Particles/WindFieldTypes.h` | What the graphics card gets to know of them |
| `Shaders/Particles/WindFieldMath.h` | The wind at a place, and how a particle follows it. C++ and GLSL read the same file |
| `Shaders/Particles/ParticleWindSimulate.comp.glsl`, `Shaders/Particles/ParticleSimulate.comp.glsl`, `Shaders/Particles/ParticleSimulateBody.glsl` | Chapter 21's simulate pass, with the wind and without it |
| `Source/PillowFort/Demos/Particles/ParticlesDemo.h`, `Source/PillowFort/Demos/Particles/ParticlesDemo.cpp` | The panel, and the way from the one to the other |
| `Tests/TutorialHarness/ParticleWindTests.cpp`, `Tests/TutorialHarness/ParticleWindGpuTests.cpp` | Two supplied tests |

</details>

---

## 1. Two kinds of particle, two owners

### Checkpoint 1: three winds

```powershell
.\Build\Artifacts\Release\SandboxGame\SandboxGame.exe --demo Particles --tone-curve aces
```

This is Chapter 21's fountain. In the panel **Particles**, open **Local wind (Chapter 52)**.
When the fountain is full, press **Emit swirl**, and watch for ten seconds. Then **Emit
gust**, and then **Emit blast**.

1. What does each of them do to the fountain?
2. Look at **Alive** when you press a button, and at **Invisible sources**. What changes?
3. Press **Emit gust** as often as you can. What happens at the seventeenth time?

<details>
<summary>Check your answers</summary>

1. The swirl turns it round its middle, against the clock when you look from above. In front
   the dots go to the right. The gust blows it over to the right. The blast pushes
   everything away from a point two metres above the floor, and what lies below that point
   is pushed down. Each of them fades, and after eight seconds the fountain is as it was.
   (Meanwhile they drift slowly to the right. So later the blast pushes to the left, too.)

   With all three it gets lower, too, from three metres to about two. Keep that in mind.
   Section 3 asks why.
2. **Alive** stays near 12,000, as always. A wind is not one of the fountain's particles.
   The other number goes up by one, and after eight seconds it goes down again.
3. Nothing. It stays at 16.

</details>

So there are two kinds of particle here. The fountain's you can see. A wind you cannot: it
is a point that moves slowly, with a little wind around it, and after a while it is gone. In
the code it is called a **wind source**.

**Work it out:** Chapter 21 did everything on the graphics card, with a pool, two lists and
atomics. These winds are born, move and die as well. Who should keep them, the CPU or the
graphics card? What is different about them?

<details>
<summary>Check your answer</summary>

The CPU. There are 16 of them, not a million. And they come from the program: somebody
presses a button, or later something explodes. The graphics card only wants to know in every
frame what there is at the moment, and that is one kilobyte.

</details>

The class `WindSources` keeps them, in a plain array with 16 places. The living ones are
always at its beginning. `Emit` adds one. `Advance` is called once in each frame: every wind
moves and gets older, and some go. `Snapshot` copies what the graphics card should get. This
is one entry:

```cpp
    struct Source { WindVorticle field{}; glm::vec3 drift{}; uint64_t identity = 0; };
```

`field` is what the graphics card gets. How a wind drifts, only the CPU knows. And every
wind has a number of its own, which is never given twice.

**Work it out:**

1. A wind has its place in the array. Why does it need a number as well?
2. When all 16 places are taken, `Emit` returns `false`. It could also throw out the oldest
   wind. What would you see then?
3. Which numbers must `Emit` never let in? Think of what the formulas may do with a radius,
   a lifetime, and the axis of a whirl.

<details>
<summary>Check your answers</summary>

1. Because the place changes. When a wind in the middle goes, another one gets its place,
   for the array must have no gaps. Whoever wants to stop their own whirl later would find a
   strange one there.
2. A wind that is still blowing would stop from one frame to the next. That looks like a
   mistake. A button that does nothing is the smaller evil, and the panel says why.
3. A radius or a lifetime of 0, because something is divided by them. An axis of length 0,
   because no direction can be made of it. And a NaN, anywhere: whatever is computed with it
   is a NaN as well, and checkpoint 4 shows what becomes of a particle then. `Valid` looks
   at all of this. It also sets limits, such as 10 km for a radius.

</details>

<a id="ch52-source-owner"></a>

### Attempt CH52-source-owner: everybody gets older, and some go

In
`Source/PillowFort/Demos/Particles/WindSources.h`, find `Advance`. Keep the line with `isfinite` and the `return
true;` at the end. Delete the loop between them, and write it anew.

- `source.field.radialLife.y` is the age of a wind, and it grows by `dt`. `radialLife.z` is
  its lifetime. Whoever has reached it goes.
- `source.field.centerRadius` holds the middle in `xyz`, and it moves by
  `source.drift * dt`. In `w` is the radius, which stays.
- Whoever drifts out of the world goes, too. `Bounded(center, 1.0e6f)` says whether a middle
  is still inside of 1,000 km.
- Afterwards the living ones are in the places from 0 to `m_count - 1`, without a gap. Each
  has kept its own number, and each has got older exactly once.

**Acceptance:** checkpoint 2.

**Transfer:** in Chapter 21 nobody was able to close a gap in a list, and so there are two
lists that take turns. Why is it so much easier here?

<details>
<summary>Hint 1: how to close a gap</summary>

The order does not matter. So take the last one, and put it into the hole. Then the array is
one shorter.

</details>

<details>
<summary>Hint 2: who stands there now</summary>

After that there is another wind at the place that you have just looked at.

</details>

<details>
<summary>Hint 3: the loop</summary>

A `for` whose head does not count up: `for (uint32_t i = 0; i < m_count;)`. Count up only
when you are done with a place.

</details>

<details>
<summary>Worked solution: <code>Advance</code></summary>

```cpp
    bool Advance(float dt)
    {
        if (!std::isfinite(dt) || dt < 0.0f) { return false; }
        for (uint32_t i = 0; i < m_count;)
        {
            Source& source = m_sources[i];
            source.field.radialLife.y += dt;
            const glm::vec3 center = glm::vec3(source.field.centerRadius) + source.drift * dt;
            if (source.field.radialLife.y >= source.field.radialLife.z || !Bounded(center, 1.0e6f))
            {
                source = m_sources[--m_count];
                continue;
            }
            source.field.centerRadius = glm::vec4(center, source.field.centerRadius.w);
            ++i;
        }
        return true;
    }
```

After the swap the loop stays at `i`, because the wind that has just come there has not had
its turn. If you go on to `i + 1`, it is left out in this frame. On the screen you would
never see that: a whirl that is a sixtieth of a second too young. But if many end at once,
half of them are left over.

**The transfer.** Here one thread goes through the list, and nobody else touches it in the
meantime. In Chapter 21 a thousand invocations wanted to close a thousand gaps at the same
moment.

</details>

### Checkpoint 2: 25 times `PASS`

Build, and run the test. It opens no window:

```powershell
.\Build\Artifacts\Release\TutorialParticleWindTests\TutorialParticleWindTests.exe
```

It writes 25 lines, and each begins with `PASS`. If you read
`FAIL: expired sources are retired` and `FAIL: compaction preserves event identity and
advances the moved survivor exactly once`, look at hint 2 again. If it is only the second
one, the hole was not filled.

Then start the program once more and press the buttons. After eight seconds the number of
sources is 0 again.

### Checkpoint 3: whose time stands still?

**Predict** each of these. Then try it, and look at **Invisible sources**.

1. Press **Emit swirl**, open **Pool**, and tick **Paused**. Does the whirl get older? (Take
   the tick off again.)
2. Press **Emit swirl**, and take the tick off **Enable local wind**. After five seconds put
   it back. Is the whirl there, and is it as strong as before?
3. Press **Emit swirl**, choose another demo, and come back after ten seconds.
4. Press **Emit swirl**. While it turns, drag **Source radius** and **Source lifetime**, and
   then **Wind response**.

<details>
<summary>Check your answers</summary>

1. No. The time step is 0, for the fountain and for the winds.
2. It is there, but older and weaker. The box only says whether the particles listen. The
   winds go on.
3. It is there, and as old as it was when you left. Only the demo that is shown gets its
   `Update`, so for the others time stands still. (The fountain begins anew, because its
   pool was destroyed.)
4. The first two do nothing for this whirl. They are the numbers of the *next* one. The
   response works at once. It belongs to the particles and not to the wind, and section 3
   says what it is.

</details>

---

## 2. A local field with no singular center

What does the wind do at a given place? That depends on how far the place is from the middle
of the source, and on what sort of wind it is. This is what the graphics card gets of each
source:

```c
struct WindVorticle
{
    vec4 centerRadius;          /* xyz metres; w positive support radius, metres */
    vec4 axisAngularSpeed;      /* xyz unit rotation axis; w radians/second */
    vec4 linearVelocity;        /* xyz metres/second; w unused */
    vec4 radialLife;            /* x outward speed, m/s; y age, s; z lifetime, s; w unused */
};
```

Every wind is a mixture of three: it blows straight on (`linearVelocity`), it turns about an
axis, and it pushes outwards from its middle. The three buttons set only some of these
numbers:

```cpp
            if (shape == 0) { source.angularSpeed = 3.0f; source.linearVelocity.y = 1.0f; }
            if (shape == 1) { source.linearVelocity = {7.0f, 1.0f, 0.0f}; }
            if (shape == 2) { source.radialSpeed = 10.0f; }
```

A rule that gives a wind for every place is called a **field**.

### Checkpoint 4: like water in a drain

When water runs out of a bath, it turns twice as fast at half the distance from the middle.
Let us take that for the whirl. In `Shaders/Particles/WindFieldMath.h`, in
`windVorticleVelocity`, there is this line:

```c
        + source.axisAngularSpeed.w * cross(vec3(source.axisAngularSpeed), offset)
```

`offset` goes from the middle of the source to the place. `cross(axis, offset)` points into
the direction of the turn, and it is as long as the distance from the axis. Divide it by
that distance *twice*, and what is left is 1 / distance:

```c
        + source.axisAngularSpeed.w * cross(vec3(source.axisAngularSpeed), offset)
            / (offset.x * offset.x + offset.z * offset.z)   // for now
```

Build, and start the program as at checkpoint 1. Set **Source drift +X** to 0, so that the
whirl stands exactly above the place where the dots are born. **Predict** what will happen.
Then press **Emit swirl**, and watch for fifteen seconds.

<details>
<summary>What you see</summary>

The jet is gone, at once. What was in the air falls down, and after four seconds there is
nothing left. But **Alive** says 12,000! After eight seconds the whirl is over, and the
fountain comes back as if nothing had been.

</details>

**Work it out:** where exactly is a particle when it is born, and what comes out of the new
line there? What is left of its velocity and its place after that? And what does the new
line give one centimetre beside the axis? (`axisAngularSpeed.w` is 3.)

<details>
<summary>Check your answers</summary>

On the axis. `offset.x` and `offset.z` are 0, and 0 / 0 is a NaN, *not a number*. Velocity
plus NaN is NaN, and place plus NaN is NaN. From then on this particle is nowhere, and
nothing can bring it back. But it goes on getting older, so it is counted, and in time its
slot is free again.

One centimetre beside the axis it gives 3 / 0.01 = 300 metres a second.

</details>

Put the line back: `git restore Shaders/Particles/WindFieldMath.h`.

Without the division the air turns like a solid disc. In the middle it stands still, and
farther out it is faster. There is nothing to divide, so nothing can go wrong. (A real whirl
is like that in its core, too. A place where a formula has no value is called *singular*,
and this one has none.)

**Work it out:** the blast has the same problem. It pushes outwards. Which way is outwards
when you are in the middle?

<details>
<summary>Check your answer</summary>

There is none. `normalize(offset)` would be 0 / 0 once more. So divide by the *radius* of
the source: `offset / radius`. That is 0 in the middle, and it has the length 1 at the rim.

</details>

### Where a wind ends

A source has a radius, 5 metres, and a lifetime, 8 seconds.

**Work it out:** suppose that the gust blows with its full 7 m/s everywhere inside of its
sphere, and not at all outside. What would you see at the rim? And what after eight seconds?

<details>
<summary>Check your answer</summary>

A wall in the air. On this side of it the dots are carried off, and a hand's breadth farther
nobody feels anything. And after eight seconds all of them would be let go in the same
moment.

</details>

So every source has a **weight**, a number from 0 to 1 that says how much it counts. It is
the product of two. One gets smaller from the middle to the rim. The other gets smaller with
age:

```text
to the rim     (1 − q²)²          with q² = |offset|² / radius²
with age       1 − 3t² + 2t³      with t  = age / lifetime
```

**Work it out:** 1 − *q*² would be 0 at the rim as well. Compute both for *q*² = 0.9. Why is
it squared?

<details>
<summary>Check your answer</summary>

0.1 against 0.01. The plain one is still falling when it reaches the rim, and there it
stops. That is a kink. The squared one gets flat before it ends, so nobody can see where the
wind begins. The second formula does the same in time. (It is `smoothstep`, turned round.)

</details>

<a id="ch52-finite-field"></a>

### Attempt CH52-finite-field: the wind of one source

**First on paper.** A source has its middle at (0, 0, 0) and a radius of 2. Its axis is +Y,
and it turns with 3 radians per second. It blows straight on with (4, 2, 0), and outwards
with 6. It has just been born. What is its wind in its middle, at (1, 0, 0), and at (2, 0,
0)?

**Then in `WindFieldMath.h`.** Delete the bodies of `windVorticleWeight` and
`windVorticleVelocity`, and write them anew.

- The first returns the weight. It is 0 from the rim on, and when the lifetime is over.
- It is also 0 if the source has no strength at all: `linearVelocity.xyz`,
  `axisAngularSpeed.w` and `radialLife.x` are all exactly 0. Such a source is switched off.
  (Section 3 shows what it would do otherwise.)
- The second returns the weight times the sum of the three winds.
- C++ and GLSL read this file. C++ knows only `vec3`, `dot` and `cross` here, so write
  everything else out. Take `vec3(source.centerRadius)`, which both understand, and not
  `.xyz`. And end your numbers with an `f`. (`PF_WIND_FUNCTION` is `inline` in C++, and
  nothing in GLSL.)

**Acceptance:** your three winds from the paper are those in the solution. The test says
`PASS` 25 times.

**Transfer:** you want a cloud of fog that is thickest in its middle and thins out towards
its rim. What of this can you take as it is?

<details>
<summary>Hint 1: one after the other</summary>

On paper, first add up the three winds without the weight. In the middle two of them are 0.

</details>

<details>
<summary>Hint 2: which way it turns</summary>

cross((0, 1, 0), (1, 0, 0)) is (0, 0, −1).

</details>

<details>
<summary>Hint 3: a very weak wind</summary>

Compare the numbers themselves with 0, and not the length of the vector. A length is a root
of squares, and the square of 10⁻³⁰ is 0 for a `float`. One line of the test looks at just
that.

</details>

<details>
<summary>Worked solution: weight and wind</summary>

In the middle it is (4, 2, 0). At (1, 0, 0) the three winds are (4, 2, 0), (0, 0, −3) and
(3, 0, 0), together (7, 2, −3). The weight is (1 − 1/4)² = 9/16. So the wind is (3.9375,
1.125, −1.6875). At (2, 0, 0) is the rim, and there it is 0.

```c
PF_WIND_FUNCTION float windVorticleWeight(WindVorticle source, vec3 position)
{
    float radius = source.centerRadius.w;
    float age = source.radialLife.y;
    float lifetime = source.radialLife.z;
    if (radius <= 0.0f || lifetime <= 0.0f || age < 0.0f || age >= lifetime) { return 0.0f; }
    // Compare components directly: squaring a tiny normal velocity can
    // underflow to zero and incorrectly disable a living source's coupling.
    if (source.linearVelocity.x == 0.0f && source.linearVelocity.y == 0.0f &&
        source.linearVelocity.z == 0.0f &&
        source.axisAngularSpeed.w == 0.0f && source.radialLife.x == 0.0f) { return 0.0f; }
    vec3 offset = position - vec3(source.centerRadius);
    float q2 = dot(offset, offset) / (radius * radius);
    if (q2 >= 1.0f) { return 0.0f; }
    float remaining = 1.0f - age / lifetime;
    float lifeWeight = remaining * remaining * (3.0f - 2.0f * remaining);
    float edge = 1.0f - q2;
    return edge * edge * lifeWeight;
}
```

```c
PF_WIND_FUNCTION vec3 windVorticleVelocity(WindVorticle source, vec3 position)
{
    float weight = windVorticleWeight(source, position);
    if (weight <= 0.0f) { return vec3(0.0f); }
    vec3 offset = position - vec3(source.centerRadius);
    /* Finite core: no division by distance or normalization of offset. Swirl
       and radial motion vanish at the center; only authored linear wind stays. */
    return weight * (vec3(source.linearVelocity)
        + source.axisAngularSpeed.w * cross(vec3(source.axisAngularSpeed), offset)
        + source.radialLife.x * (offset / source.centerRadius.w));
}
```

`remaining` is 1 − *t*. With it the second formula becomes
`remaining² · (3 − 2 · remaining)`, which is the same.

**The transfer.** The weight, whole. It asks only how far away and how old. The wind you do
not need. Fog has no direction.

</details>

### Checkpoint 5: a fourth wind

Build, and run the test and the program. The three winds are as they were at the beginning.

Now make one of your own. In `ParticlesDemo.cpp` find the three lines with `shape` that
stand above. **Predict** what the fountain does if the last number is −10 and not 10. Then
build, set the drift to 0, and press **Emit blast**.

<details>
<summary>What you see</summary>

It pulls everything towards a point two metres above the floor. After two or three seconds
the fountain is a thin column under that point. When the wind fades, it opens again.

</details>

Try a whirl that lies on its side, if you like (`source.axis = { 1.0f, 0.0f, 0.0f };`). Then
`git restore Source/PillowFort/Demos/Particles/ParticlesDemo.cpp`.

<details>
<summary>The three winds as arrows</summary>

![Six vector plots show clockwise circulation in the XZ drawing (Z up the page, the plane seen from below) for a positive-Y swirl, a gust toward positive X, and outward radial wind. The lower row has arrows half as long at half lifetime; all contributions fade to zero at the radius-two boundary.](images/wind-field-slices.svg)

These drawings show the source from the paper, with its weight, one kind of wind in each
column. The dashed circle is the rim. Below, the source has half of its life behind it. In
the left column you look at the floor from *below*: Z goes up on the page. So this whirl
turns with the clock here, and against it when you look from above.

</details>

### What does a particle do with it?

Now every particle can ask for the wind at its place.

**Work it out:** Chapter 21 adds gravity with `velocity += gravity * dt`. Suppose that you
add the wind in the same way. The gust blows with 7 m/s. How fast is a particle after one
second in it, and after three? How fast should it be?

<details>
<summary>Check your answer</summary>

7 m/s, and then 21, three times as fast as the wind that carries it. It should come near to
7, and stay there. The units say so, too. A wind is metres per second. What you add in this
way has to be metres per second *per second*.

</details>

---

## 3. Velocity is not acceleration

A particle **follows** the wind. The larger the gap between its own velocity *v* and the
wind's *u*, the faster the gap closes:

```text
dv/dt = k · (u − v)
```

*k* is the **response**, "Wind response (per s)" on the panel. It says how willingly the
particles follow. A leaf has a large one, a stone a small one.

**Work it out:** at checkpoint 1 the fountain got lower with all three winds, although the
swirl even blows upwards with 1 m/s. Why? (Chapter 21's drag is 0.3 in a second, and the
response is 2.)

<details>
<summary>Check your answer</summary>

A dot leaves the nozzle with 7 m/s upwards. In the swirl and in the gust the air goes up
with 1, and in the blast it even goes down there. So the wind holds the dot back, and it
does that at seven times the rate of the drag. Whoever is faster than the wind is slowed by
it.

</details>

### Weak winds, and several at once

**Work it out:** a gust of 4 m/s has half faded: its weight is 1/2. There are two ways to
say what that means.

- The particles follow a wind of 2 m/s, as willingly as before.
- They follow the full 4 m/s, but half as willingly.

A dot flies along with the gust, at 4 m/s, while the gust fades to nothing. What becomes of
the dot in each case?

<details>
<summary>Check your answer</summary>

In the first case the wind that it follows gets slower and slower, and the dot with it,
until it stands. A gust that fades would be a brake. In the second case the gust lets go of
it, and it flies on. We take the second.

</details>

The same rule puts several winds together. Each pulls towards its own velocity, as hard as
its weight says:

```text
U = the sum of weight · wind          W = the sum of the weights

the particle follows  U / W           with the response  k · W
```

**Work it out:** two gusts blow against each other, with +4 and −4 m/s, both with the
weight 1. What does a dot do between them? And what does it do where there is no wind source at
all?

<details>
<summary>Check your answers</summary>

Between them U is 0 and W is 2. So it follows a wind of 0, twice as willingly as usual: it
is braked until it stands. There *is* air, but it is still.

Without a source W is 0, and nothing may happen to it. If you forgot this case, you would
divide by 0. And if you took "no wind" for "still air", you would have a brake in the whole
world. That is why a source without any strength counts as switched off.

</details>

This is what the shader does for each particle. (`windVorticleVelocity` has multiplied by
the weight already.) The last line hands U, W and *k* to `windRespondToInfluence`. If W is
0, that one changes nothing. Otherwise it calls `windRelaxVelocity` with U / W and *k* · W,
and `windRelaxVelocity` is yours in a moment:

```glsl
vec3 applyParticleWind(vec3 position, vec3 velocity, float dt)
{
    // Branch before reading the UBO; do not pass its whole source array by value.
    if (simulation.windSourceCount == 0u || simulation.windResponseRate <= 0.0 || dt <= 0.0) { return velocity; }
    vec3 weightedVelocity = vec3(0.0);
    float influence = 0.0;
    for (uint i = 0u; i < min(simulation.windSourceCount, uint(PARTICLE_WIND_CAPACITY)); ++i)
    {
        weightedVelocity += windVorticleVelocity(wind.sources[i], position);
        influence += windVorticleWeight(wind.sources[i], position);
    }
    return windRespondToInfluence(weightedVelocity, influence, velocity, simulation.windResponseRate, dt);
}
```

It is called after gravity and drag, and before the particle moves (Chapter 21, section 3:
the velocity first, then the place).

### One step

There is a simple way to go one step of `dt` along that rule:
`velocity += k * dt * (target - velocity)`.

**Work it out:** a dot stands still, the wind blows with 8 m/s, *k* is 2 in a second, and a
step is a tenth of a second. How fast is it after one step, and after two? Then let sixteen
whirls pull at the same place, each with the weight 1, with a response of 10 and steps of a
twentieth of a second. What is `k * W * dt` then, and what becomes of a gap of 1 m/s?

<details>
<summary>Check your answers</summary>

1.6, and then 1.6 + 0.2 · 6.4 = 2.88. That looks right.

With the sixteen it is 10 · 16 · 0.05 = 8. A dot that is 1 m/s too slow gets 8 m/s, and is 7
too fast. In the next step it is 49 too slow. The gap gets seven times as large in every
step.

</details>

### Checkpoint 6: sixteen whirls

See it happen. In `WindFieldMath.h`, in `windRelaxVelocity`, keep the line with
`if (responseRate <= 0.0f ...)`. Take out all that comes after it, and put this there:

```c
    return velocity + responseRate * dt * (target - velocity);   // for now
```

(`responseRate` is *k* · W already.) Build, and start the program like this. Every picture
counts as a twentieth of a second now, as on a slow computer:

```powershell
.\Build\Artifacts\Release\SandboxGame\SandboxGame.exe --demo Particles --tone-curve aces --fixed-dt 0.05
```

Under **Pool** tick **Paused**. Set **Wind response** to 10, **Source lifetime** to 20 and
**Source drift +X** to 0, and press **Emit swirl** until there are 16. The time stands
still, so all of them wait at the same place. **Predict** what you will see. Then take the
tick off **Paused**, and look closely: after 400 pictures the whirls are gone, and on a fast
screen that is less than three seconds.

<details>
<summary>What you see</summary>

The fountain bursts. Nine of ten dots are flung out of the whirls, many of them with more
than 100 m/s. Out there nobody holds them any more, so they fly on.

The bad thing about this mistake is that you may never meet it. With one whirl, the first
response and 60 frames in a second, `k * W * dt` is 0.03, and there is nothing to be seen.
It waits for somebody with a slower computer.

</details>

Run the test as well. (It would have told you at once.) Five of its lines say `FAIL`.

<a id="ch52-wind-response"></a>

### Attempt CH52-wind-response: a step that cannot be too large

Write `windRelaxVelocity(velocity, target, responseRate, dt)`.

- It returns the velocity after `dt` seconds, if the wind stays as it is for that long. It
  follows `dv/dt = k · (u − v)` exactly, and not with one straight step.
- One step of half a second gives the same as two of a quarter.
- With a response or a time step of 0 nothing changes. The line that says so is still there,
  and it stays.

**Acceptance:** on paper: with a gap of 8 m/s, a response of 2 and a tenth of a second the
dot gets 1.45 m/s, not 1.6. The test may leave you one single `FAIL`, and you find out why
below. In the program: checkpoint 7.

**Transfer:** there are two ways to write this step. You can start from the *wind*, and add
what is left of the gap. Or you can start from the *old velocity*, and add what has been
closed of it. On paper both are the same. Write the other one as well, and run the test.
Each of them fails one line, and not the same one. Look these two lines up in
`ParticleWindTests.cpp`: with which numbers do they work? What goes wrong? (A `float` keeps
about seven digits.)

<details>
<summary>Hint 1: you have written this before</summary>

Chapter 21's drag brings a velocity closer to 0, a certain share in each second, and it does
not depend on the frame rate. This is the same, with the wind in the place of 0.

</details>

<details>
<summary>Hint 2: what is left of the gap</summary>

After `dt` seconds the gap is `exp(-k * dt)` times as large as before. So it can get small,
but it never changes its sign.

</details>

<details>
<summary>Hint 3: C++ and GLSL</summary>

`exp` is there in both. In C++ it is `std::exp`, and there `#ifdef __cplusplus` helps.

</details>

<details>
<summary>Worked solution: <code>windRelaxVelocity</code></summary>

```c
PF_WIND_FUNCTION vec3 windRelaxVelocity(vec3 velocity, vec3 target, float responseRate, float dt)
{
    if (responseRate <= 0.0f || dt <= 0.0f) { return velocity; }
    float x = responseRate * dt;
    float alpha;
    if (x < 0.01f)
    {
        // 1-exp(-x), through x^5. Subtracting exp from one loses a weak
        // boundary influence when exp rounds to one; GLSL has no expm1.
        alpha = x * (1.0f - x * (0.5f - x * (1.0f/6.0f - x * (1.0f/24.0f - x/120.0f))));
    }
    else
    {
#ifdef __cplusplus
        alpha = 1.0f - std::exp(-x);
#else
        alpha = 1.0f - exp(-x);
#endif
    }
    if (alpha <= 0.0f) { return velocity; }
    if (alpha >= 1.0f) { return target; }
    return velocity + alpha * (target - velocity);
}
```

`alpha` says how much of the gap is closed, from 0 to 1. It never gets larger than 1, so
nothing can swing over.

**The transfer.** These are the two ways, with *x* = *k* · `dt`:

```c
    return target + (velocity - target) * exp(-x);
    return velocity + (1.0f - exp(-x)) * (target - velocity);
```

The first one fails at `weak compact-boundary influence preserves initial velocity ...`.
That is a dot at the very rim of a huge whirl: `target` is ten million metres a second, and
its weight is almost nothing. `velocity - target` has no digit left for the 0.125 m/s that
the dot really has. When you add `target` again, 0 comes out.

The second one fails at `fully relaxed velocity returns the target exactly`. There the dot
is ten million metres a second fast, and the wind only 0.125. Then ten million minus ten
million is 0, and not 0.125.

The finished function takes the second way, and if the gap is closed, it returns the target
itself. For a small *x* there is another trap: `exp(-x)` is so near to 1 that the difference
loses its digits. So it computes the difference as a sum, *x* − *x*²/2 + *x*³/6 and so on,
which has no such trouble. (C++ has `std::expm1` for this. GLSL does not.)

</details>

### Checkpoint 7: the same sixteen

Build, and run the test: 25 times `PASS`, or one `FAIL` that you can explain. Then do
checkpoint 6 once more, with the same flag, the same numbers and sixteen whirls. **Predict**
what it looks like this time.

<details>
<summary>What you see</summary>

Nothing bursts. Very soon the fountain is only a thin thread. The dots follow so willingly
that hardly anything is left of the 7 m/s with which they were born. They go up with the
air, at 1 m/s. And in the middle of a whirl nothing turns.

</details>

(When you are done with this chapter, `git restore Source Shaders` brings back the finished files.)

### The wind block and its upload

All winds together are one block of 16 · 64 = 1,024 bytes. The CPU writes it in every frame,
and the simulate pass reads it.

**Work it out:**

1. Should it be a storage buffer or a uniform buffer? Think of how many storage buffers this
   pass has already, and how many Vulkan promises (Chapter 21, section 1).
2. The particles are there once. How many of these blocks do you need?
3. When in a frame may the CPU write into one of them?

<details>
<summary>Check your answers</summary>

1. A uniform buffer. The shader only reads it, and it is small: Vulkan promises at least 16
   KB. A storage buffer would be the sixth, and Vulkan promises four.
2. Two. What the CPU writes in every frame needs a copy for each frame in flight.
3. In `Record`, when the renderer has waited for this frame's fence, and before the frame is
   submitted. Earlier, the last frame that used this copy might still be reading it. A
   barrier would not help with that. And none is needed for the new numbers: what the CPU
   has written before the submit is there for everything in it.

![The CPU source owner emits, moves and ages, and retires wind sources, and after this frame slot's fence a snapshot goes into that slot's 1 KiB wind UBO. The GPU fountain runs begin, emit, simulate and sample wind, end and the indirect draw, and reads the UBO only, in its simulate step.](images/wind-sources-from-cpu-to-gpu.svg)

</details>

<details>
<summary>The upload, as the demo does it</summary>

`Record` calls this right after the camera's numbers. If something is wrong, the frame is
not submitted at all.

```cpp
InitializationResult ParticlesDemo::WriteWindSources(uint32_t frameIndex)
{
    if (!std::isfinite(m_settings.windResponseRate) || m_settings.windResponseRate < 0.0f ||
        m_settings.windResponseRate > 1.0e4f)
    {
        return InitializationResult::failure("Particle wind response rate is outside its finite supported range.");
    }
    if (frameIndex >= m_windBuffers.size())
    {
        return InitializationResult::failure("Particle wind frame slot is out of range.");
    }
    AllocatedBuffer& buffer = m_windBuffers[frameIndex];
    if (buffer.buffer == VK_NULL_HANDLE || buffer.allocation == VK_NULL_HANDLE || buffer.mapped == nullptr ||
        buffer.size < sizeof(ParticleWindBlock))
    {
        return InitializationResult::failure("Particle wind frame buffer is not mapped or is too small.");
    }
    const ParticleWindBlock snapshot = m_windSources.Snapshot();
    std::memcpy(buffer.mapped, &snapshot, sizeof(snapshot));
    if (vmaFlushAllocation(m_vulkan.allocator, buffer.allocation, 0, sizeof(snapshot)) != VK_SUCCESS)
    {
        return InitializationResult::failure("Flushing particle wind frame data failed.");
    }
    return InitializationResult::success();
}
```

</details>

### One simulation, two shaders

The sea's spray in Chapter 31 moves with this same simulate pass, and it knows nothing of
these winds.

**Work it out:** if you take the tick off **Enable local wind**, the shader is told that
there are 0 winds, and it does not look at the block at all. Why is that not enough for the
spray?

<details>
<summary>Check your answer</summary>

Because the shader *names* the block. Whoever runs it has to bind a buffer there, whether
the shader reads it or not. The spray would need a second descriptor set with a buffer for
nothing.

</details>

So the pass itself stands in `ParticleSimulateBody.glsl`, and two short shaders include it,
`ParticleWindSimulate.comp.glsl` for the fountain and `ParticleSimulate.comp.glsl` for the
spray. Only the first has the block. In the body it looks like this:

```glsl
    velocity += simulation.gravity.xyz * dt;
    velocity *= exp(-simulation.gravity.w * dt);
#ifdef PF_PARTICLE_WIND_AVAILABLE
    velocity = applyParticleWind(position, velocity, dt);
#endif
    position += velocity * dt;
```

**Work it out:** a leaf, a blade of grass and a heavy crate stand in the same gust. All
three can ask for the wind at their place with the functions of section 2. What does each of
them do with the answer?

<details>
<summary>Check your answer</summary>

The leaf flies along, as these dots do, with a large *k*. The blade cannot fly along. It
bends, the more the harder the wind blows (Chapter 27, section 2). The crate needs a force:
its velocity against the air, the area that it holds against the wind, and its mass. One
field, and three ways to follow it.

</details>

<details>
<summary>If you want the graphics card to check itself</summary>

A second supplied test runs the shaders themselves. It asks for the wind at 729 places and
compares with formulas of its own, and it lets four particles take one step. Build it with
`/t:TutorialParticleWindGpuTests`, and name your graphics card by a part of its name:

```powershell
.\Build\Artifacts\Release\TutorialParticleWindGpuTests\TutorialParticleWindGpuTests.exe RTX
```

Its last line begins with `PASS: bounded vorticle fields`. (More about these tests: the reference's `Tests/TutorialHarness/README.md`, section "Particle wind checks")

</details>

<details>
<summary>All of it in your own program from Chapter 21</summary>

You need the fountain of Chapter 21, and not the sky or the soft particles. In the finished
program the same places hold more by now, so copy only what is named here.

**These files go to the same place in your program:**

| File | |
| --- | --- |
| `Source/PillowFort/Demos/Particles/WindSources.h`, `Shaders/Particles/WindFieldTypes.h`, `Shaders/Particles/WindFieldMath.h` | the three from this page |
| `Shaders/Particles/ParticleSimulateBody.glsl` | your simulate pass, with one call for the wind |
| `Shaders/Particles/ParticleSimulate.comp.glsl` | in place of yours: it only includes the body |
| `Shaders/Particles/ParticleWindSimulate.comp.glsl` | the same, with the wind |

**1. The push constants.** In `ParticleTypes.h`, `ParticleSimulation` has three places left.
`padding0` becomes `windSourceCount`, and `padding1` becomes `windResponseRate`. Keep
`padding2`. The size stays 96 bytes:

```c
    uint  windSourceCount;      /* 84: Chapter 52; zero preserves the original simulation */
    float windResponseRate;     /* 88: inverse seconds, velocity relaxation toward wind */
    uint  padding2;
```

```c
    static_assert(offsetof(ParticleSimulation, windSourceCount) == 84, "ParticleSimulation wind offset drifted.");
    static_assert(offsetof(ParticleSimulation, windResponseRate) == 88, "ParticleSimulation wind offset drifted.");
```

**2. `ParticlesDemo.h`** includes `"PillowFort/Demos/Particles/WindSources.h"`.
`ParticleSettings` gets five numbers, and the class two functions and its members:

```cpp
    bool  windEnabled       = false;    // Chapter 52: opt in to local invisible wind sources
    float windResponseRate  = 2.0f;     // inverse seconds at full source influence
    float windRadius        = 5.0f;     // metres
    float windLifetime      = 8.0f;     // seconds
    float windDrift         = 0.4f;     // metres/second along +X
```

```cpp
// private: functions
InitializationResult CreateWindBindings();       // Chapter 52: per-frame upload snapshots
InitializationResult WriteWindSources(uint32_t frameIndex);

// private: beside the other sets and buffers
std::array<vulkan_graphics::AllocatedBuffer, vulkan_graphics::FRAMES_IN_FLIGHT> m_windBuffers;
std::array<VkDescriptorSet, vulkan_graphics::FRAMES_IN_FLIGHT> m_windSets{};
VkDescriptorSetLayout m_windLayout = VK_NULL_HANDLE;
VkDescriptorPool m_windPool = VK_NULL_HANDLE;

// private: CPU state, beside m_settings
WindSources           m_windSources;
```

**3. The block and its descriptor sets.** `ParticlesDemo.cpp` includes `<cstring>`. Copy
`CreateWindBindings` and `WriteWindSources` from the finished file (`Source/PillowFort/Demos/Particles/ParticlesDemo.cpp`). In `Setup`, call
the first one after `CreateDescriptors` and before `CreateComputePipelines`:

```cpp
    if (auto result = CreateWindBindings(); !result)     { return result; }   // Chapter 52
```

**4. The simulate pass.** In `CreateComputePipelines` the layout gets two sets, and the row
of the simulate pass another shader:

```cpp
    const VkDescriptorSetLayout layouts[] = {m_setLayout, m_windLayout};
    const VkPipelineLayoutCreateInfo layoutInfo{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = 2,
        .pSetLayouts            = layouts,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange,
    };
```

```cpp
        { &m_simulatePipeline, "Particles/ParticleWindSimulate.comp.spv" },
```

In `RecordCompute` these two lines go to the end of `simulation`, and the second set is
bound behind the first:

```cpp
        .windSourceCount   = m_settings.windEnabled ? m_windSources.Count() : 0u,
        .windResponseRate  = m_settings.windResponseRate,
```

```cpp
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_computeLayout,
                            1, 1, &m_windSets[frameIndex], 0, nullptr);
```

**5. The panel, the time, and the upload.** `drawParticlePanel` gets one more parameter,
`WindSources& wind`, and this group, for example in front of "Pool". In `Update` the call
hands over `m_windSources`:

```cpp
        if (ImGui::CollapsingHeader("Local wind (Chapter 52)"))
        {
            ImGui::Checkbox("Enable local wind", &settings.windEnabled);
            ImGui::Text("Invisible sources: %u / %u", wind.Count(), uint32_t(PARTICLE_WIND_CAPACITY));
            pf::debug_panels::sliderFloat("Wind response (per s)", &settings.windResponseRate, 0.0f, 10.0f,
                                           "%.2f", ImGuiSliderFlags_AlwaysClamp);
            ImGui::TextDisabled("Next source: radius, lifetime and drift apply when emitted.");
            pf::debug_panels::sliderFloat("Source radius (m)", &settings.windRadius, 0.5f, 12.0f,
                                           "%.2f", ImGuiSliderFlags_AlwaysClamp);
            pf::debug_panels::sliderFloat("Source lifetime (s)", &settings.windLifetime, 0.5f, 20.0f,
                                           "%.2f", ImGuiSliderFlags_AlwaysClamp);
            pf::debug_panels::sliderFloat("Source drift +X (m/s)", &settings.windDrift, -2.0f, 2.0f,
                                           "%.2f", ImGuiSliderFlags_AlwaysClamp);
            const auto emit = [&](int shape) {
                WindSourceDescription source;
                source.radius = settings.windRadius;
                source.lifetime = settings.windLifetime;
                source.driftVelocity.x = settings.windDrift;
                if (shape == 0) { source.angularSpeed = 3.0f; source.linearVelocity.y = 1.0f; }
                if (shape == 1) { source.linearVelocity = {7.0f, 1.0f, 0.0f}; }
                if (shape == 2) { source.radialSpeed = 10.0f; }
                if (wind.Emit(source)) { settings.windEnabled = true; }
            };
            if (ImGui::Button("Emit swirl")) { emit(0); }
            ImGui::SameLine();
            if (ImGui::Button("Emit gust")) { emit(1); }
            ImGui::SameLine();
            if (ImGui::Button("Emit blast")) { emit(2); }
            if (ImGui::Button("Clear wind sources")) { wind.Clear(); }
            ImGui::TextDisabled("Emit near the fountain at (0, 2, 0). Sources drift and fade.");
            ImGui::TextDisabled("At 16 sources, wait for one to fade or clear them before emitting.");
        }
```

At the end of `Update`, when `m_deltaTime` is known, the winds get older. In `Record` the
block is written right after `WriteFrameData`:

```cpp
    if (!m_windSources.Advance(m_deltaTime))
    {
        Log::error("Particle wind received an invalid time step.");
        m_deltaTime = 0.0f;
    }
```

```cpp
    if (auto result = WriteWindSources(frameIndex); !result) { return result; }
```

**6. `Teardown`,** behind the pipeline layouts, and among the handles at its end:

```cpp
    vkDestroyDescriptorPool(m_vulkan.device, m_windPool, nullptr);
    vkDestroyDescriptorSetLayout(m_vulkan.device, m_windLayout, nullptr);
    for (AllocatedBuffer& buffer : m_windBuffers) { destroyBuffer(m_vulkan, buffer); }
```

```cpp
    m_windPool       = VK_NULL_HANDLE;
    m_windLayout     = VK_NULL_HANDLE;
    m_windSets       = {};
```

Then `GenerateProjects.bat`, because there are new files. Checkpoint 1 works in your program
as it stands. (Choose the curve on the panel.) For checkpoints 2, 6 and 7 you need the
finished one. Yours has neither the test nor `--fixed-dt`.

</details>

---

## 4. Choose the next extension by its hidden mechanism

Every particle asks every wind, in every frame. If that is too slow with a million of them,
measure first (Chapter 21, section 8). Only then build something cleverer, such as a grid
that knows which winds reach which place.

Each of these teaches something new:

| What | Where it goes | What is hard about it |
| --- | --- | --- |
| Winds that get larger | `WindSources::Advance`, and one more number in the source | The radius must never become 0. A dot on the rim must not feel a jolt |
| Winds that the graphics card lets loose, for example where a particle hits something | a list of requests, as in Chapter 31, and a pass that makes winds of them | The list can be full. The winds are there once then, and need a barrier at the beginning of each frame |
| Fixed steps, and a limit to how many of them a frame may take | `Update` and `RecordCompute` | What do you do with the time that is left over, and what if the computer cannot keep up? Births, pauses and lifetimes must come out as before |

[Particle extension labs](ParticleExtensions.md#choose-by-mechanism) has more: several fountains from one pool, trails, collisions.
Chapters [54](54-Shaping-A-Particle-Effect.md) and [55](55-Sorted-Smoke.md) build shapes, curves and smoke.

Back on the renderer route: [22 — Deferred Shading](22-Deferred-Shading.md).

---

## Sources

- B. Rockenbeck, ["Blowing from the West: Simulating Wind in 'Ghost of Tsushima'"](https://www.gdcvault.com/play/1027350/Blowing-from-the-West-Simulating), GDC
  2021, and its [slides](https://media.gdcvault.com/GDC%2B2021/Rockenbeck-Bill-Blowing%2Bfrom%2Bthe%2BWest.pdf): a wind made of a direction, noise, vorticles and displacement,
  and passes of their own for vorticles, smoke and leaves. The formulas here are not taken
  from there.
- M. Vainio, ["How stunning visual effects bring Ghost of Tsushima to life"](https://blog.playstation.com/2021/01/12/how-stunning-visual-effects-bring-ghost-of-tsushima-to-life/#wind): one wind
  that everything shares, and emitters with a wind of their own.
- The Khronos Group, [what the CPU writes before a submit](https://docs.vulkan.org/spec/latest/chapters/synchronization.html#synchronization-submission-host-writes) and [the limits of a uniform
  buffer](https://docs.vulkan.org/spec/latest/chapters/limits.html#limits-minmax) (section 3).
