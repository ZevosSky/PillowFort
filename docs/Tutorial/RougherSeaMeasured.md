# 30 — A Rougher Sea, page 2: a measured sea, and foam that lingers

**Chapter 30's pages:** [1. Part 1 — Cascades](30-A-Rougher-Sea.md) · **2. Parts 2 and 3 — A measured sea, and
foam that lingers** · [3. Part 4 — The sky in the water](RougherSeaSky.md).

You have a sea out of three cascades, right from close by and from above ([page 1](30-A-Rougher-Sea.md),
Checkpoints 1 to 9). On this page its waves get the heights of a real sea, and then its foam
learns to stay. What you need from other chapters is listed on page 1.

| Checkpoint | What you write | What you see |
| --- | --- | --- |
| 10, in section 5 | A formula from the North Sea, on the processor | A line of numbers about the sea |
| 11, end of section 5 | The same formula in the shader | A sea that runs in every direction |
| 12, end of section 6 | Which way the waves run | Half a disc |
| [13, end of section 7](#sea-spectrum-checkpoint) | A swell from far away | Long crests across the others, and what luck has to do with it |
| 14, in section 8 | A map of foam, and a pass that fills it | Specks that come and go |
| 15, in section 8 | A memory | Trails, and a sea that turns grey |
| [16, end of section 8](#sea-foam-checkpoint) | One line | The right amount of foam |

---

<a id="sea-spectrum"></a>

# Part 2 — A measured sea (sections 5–7)

## 5. JONSWAP: a spectrum fitted to real seas

Chapter 29's recipe has the right shape, but nobody can say how high its waves are for 12
m/s of wind. Its number *A* was chosen by eye. People have measured that. In 1968 and 1969 a
row of buoys lay in the North Sea, up to 160 km from the island of Sylt, and wrote down how
the water rose and fell. The project was called **JONSWAP**.

### What a buoy measures

A buoy rides on the waves, and for twenty minutes it writes down its height. The average of
*h*², counted from the middle, says how rough the sea is. That is the **variance**. Its root
is σ, how far the heights spread. What a sailor calls "the height of the waves", from trough
to crest and only of the larger ones, is about four times σ. It is called the **significant
wave height**, *Hs*.

**Work it out:** the heights of your cascade 0 spread by 84 cm. What *Hs* does that sea have?

<details>
<summary>Check your answer</summary>

3.4 m.

</details>

The buoy cannot see how long a wave is. But it notices how *often* it rises. So the
measurements sort the variance by the frequency ω: *S*(ω) says how much of it belongs to
which frequency. Between ω and a little more, ω + δω, there is *S*(ω) · δω of it. All such
strips together, the **area under the curve**, are the whole variance.

> **Jump:** Chapter 29's spectrum was sorted by the wave vector *k*, by length and
> direction. This one is sorted by ω, by how often. It is the same waves. You know the link
> between the two, ω = √(g |*k*|). First you will use the curve as it is, to get *Hs*. Then
> you turn it into something that the FFT can use.

### The formula

$$
S(\omega) = \frac{\alpha g^2}{\omega^5}
            \exp\left(-\frac{5}{4}\left(\frac{\omega_p}{\omega}\right)^4\right)
            \gamma^{\thinspace r},
\qquad
r = \exp\left(-\frac{(\omega - \omega_p)^2}{2\sigma_p^2\omega_p^2}\right)
$$

It has four parts:

- **ω<sub>p</sub>** is the frequency of the peak, where most of the sea is.
- **α g² / ω⁵** falls off towards the short waves. α says how strong the whole sea is.
- **exp(…)** is nearly 0 for waves that are longer than the peak's. This wind cannot raise them.
- **γ<sup>r</sup>** makes the peak itself higher. At the peak *r* is 1, and a little further
  off it is 0. In the North Sea γ was 3.3 on average. How wide the peak is, is
  σ<sub>p</sub>: 0.07 below it, 0.09 above it. (That is another σ than the one of the
  heights. In the code it is called `sigma`.)

**Work it out** with a calculator: how high is the curve at its peak, for α = 0.0109,
ω<sub>p</sub> = 0.949 and γ = 3.3? And how high would it be without the last part?

<details>
<summary>Check your answer</summary>

α g² = 1.05. Times 1 / ω<sub>p</sub>⁵ = 1.30, times exp(−5/4) = 0.287, that is 0.39. The
last part makes 3.3 times as much of it, **1.29 m² s**.

</details>

### Wind and fetch

α and ω<sub>p</sub> are not free. They follow from the wind speed *U*, ten metres above the
water, and from the **fetch** *F*, the distance in metres that the wind has blown over open
water:

$$
\alpha = 0.076\left(\frac{U^2}{F g}\right)^{0.22}
\qquad
\omega_p = 22\left(\frac{g^2}{U F}\right)^{1/3}
$$

A longer fetch gives longer waves. But a sea does not grow for ever. After some hundred
kilometres it has all that this wind can give. So neither number may fall below a floor:
0.0081 for α, and 0.855 *g* / *U* for ω<sub>p</sub>.

**Work it out** for 12 m/s and 100 km: α, ω<sub>p</sub>, how long the waves of the peak are
(2π*g* / ω<sub>p</sub>²), and how many seconds pass from crest to crest (2π /
ω<sub>p</sub>).

<details>
<summary>Check your answer</summary>

α = 0.0109, ω<sub>p</sub> = 0.949, 68 m, 6.6 s. The panel will show you the last two in a moment.

</details>

**Write `jonswapEnergy`,** the formula in C++, with g as a constant beside `PI`:

```cpp
constexpr float GRAVITY = 9.81f;   // m/s^2
```

```cpp
static float jonswapEnergy(float omega, float alpha, float peakOmega, float gamma);   // S(omega), m^2 s
```

<details>
<summary><code>jonswapEnergy</code></summary>

```cpp
// Section 5. JONSWAP, as SeaSpectrum.comp.glsl has it: energy per unit of angular frequency.
static float jonswapEnergy(float omega, float alpha, float peakOmega, float gamma)
{
    const float sigma  = omega <= peakOmega ? 0.07f : 0.09f;
    const float offset = (omega - peakOmega) / (sigma * peakOmega);
    const float ratio  = peakOmega / omega;
    return alpha * GRAVITY * GRAVITY / std::pow(omega, 5.0f)
         * std::exp(-1.25f * ratio * ratio * ratio * ratio)
         * std::pow(gamma, std::exp(-0.5f * offset * offset));
}
```

</details>

<a id="ch30-measured-height"></a>

### Attempt CH30-measured-height: the area under a curve

*Hs* = 4 · √(variance), and the variance is the area under *S*. There is no tidy formula for
that area. So add it up:

```cpp
static float jonswapVariance(float alpha, float peakOmega, float gamma);   // m^2
```

- Cut the frequencies into thin strips. Each is as high as the curve in its middle.
- Where do you begin? What happens at ω = 0?
- Where may you stop? The curve never becomes 0. Look at how fast it falls, and measure in
  multiples of the peak.
- How thin must a strip be? The narrowest thing in the curve is its peak, about a tenth as
  wide as ω<sub>p</sub>.

**Acceptance:** for the numbers above, 0.395 m². So *Hs* is 2.51 m. The panel shows it at
Checkpoint 10.

**Transfer:** α stands in front of the whole formula. How much larger is *Hs*, if α is twice
as large? And how large would α have to be for an *Hs* of 1.5 m? (Section 7 needs just
this.)

<details>
<summary>Hint 1: one strip</summary>

It has the area *S*(middle) · width. The first one has its middle half a width away from 0,
so nobody divides by 0.

</details>

<details>
<summary>Hint 2: where to stop</summary>

At twice the peak 95 % are behind you, and at ten times the peak all but a ten-thousandth.

</details>

<details>
<summary>Hint 3: how many</summary>

With 2000 strips up to ten times the peak, a strip is 0.005 ω<sub>p</sub> wide. Then some 30
of them lie in the peak. With 20 strips for everything, you would get only 60 % of the area.

</details>

<details>
<summary>Worked solution: <code>jonswapVariance</code></summary>

```cpp
// Section 5. The area under S(omega), added up in thin strips: the variance of the
// sea's height, m0. The significant wave height is 4 sqrt(m0).
static float jonswapVariance(float alpha, float peakOmega, float gamma)
{
    const float steps = 2000.0f;
    const float width = 10.0f * peakOmega / steps;   // past ten times the peak, nothing is left to add
    float sum = 0.0f;
    for (float i = 0.5f; i < steps; i += 1.0f)
    {
        sum += jonswapEnergy(i * width, alpha, peakOmega, gamma) * width;   // a strip at its middle
    }
    return sum;
}
```

**The transfer.** The area is twice as large, and its root √2 times. To get 1.5 m, work out
the variance once with α = 1. You need (1.5 / 4)² = 0.141 m². So α is 0.141 divided by what
you have got.

</details>

### Into the panel

Everything that follows from the settings alone goes into one struct, and one function fills
it. `SeaDemo.h`, above the class:

```cpp
// The spectrum's numbers that are worked out on the CPU (sections 5-7): the shader
// needs some, and the panel shows the rest.
struct SpectrumConstants
{
    float alpha              = 0.0f;   // JONSWAP's scale, from the wind and the fetch
    float peakOmega          = 0.0f;   // rad/s, from the wind and the fetch
    float significantHeight  = 0.0f;   // metres: the wind sea's Hs, for the panel
};
```

```cpp
    SpectrumConstants     m_constants;   // in the class
```

In `SeaDemo.cpp`, below the two functions. The two `max` are the floors:

```cpp
// Sections 5-7. Everything about the spectrum that is a formula of the settings alone.
static SpectrumConstants spectrumConstants(const SeaSettings& settings)
{
    const float windSpeed = std::max(settings.windSpeed, 0.1f);
    const float fetch     = settings.fetch * 1000.0f;   // metres

    SpectrumConstants constants;
    // JONSWAP's two numbers, from the wind and the fetch. Neither falls below its floor.
    constants.alpha     = std::max(0.076f * std::pow(windSpeed * windSpeed / (fetch * GRAVITY), 0.22f), 0.0081f);
    constants.peakOmega = std::max(22.0f * std::pow(GRAVITY * GRAVITY / (windSpeed * fetch), 1.0f / 3.0f),
                                   0.855f * GRAVITY / windSpeed);
    // What such a sea has on average, times Energy x.
    constants.significantHeight =
        4.0f * std::sqrt(settings.energyScale
                         * jonswapVariance(constants.alpha, constants.peakOmega, settings.peakEnhancement));

    return constants;
}
```

Here is a number that the formula does not have, `energyScale`. The fit has a weakness. In
it, height and length always go together. With 12 m/s and any fetch from 10 km on, the waves
of the peak are 20 to 30 times as long as *Hs* is high. That is what the buoys measured, on
average, and it is a tame sea. A rough one is *steeper*. So one slider leaves the fit on
purpose. "Energy x" makes every wave stronger, and none of them longer.

**Work it out:** what becomes of the 2.51 m and of the 68 m with "Energy x" at 2?

<details>
<summary>Check your answer</summary>

Twice the variance makes √2 times the height, 3.55 m. The peak stays at 68 m. So the waves
are √2 times as steep.

</details>

The settings get four new members. Two go before `windSpeed`, and two after `windAzimuth`:

```cpp
    int   model             = static_cast<int>(SEA_SPECTRUM_JONSWAP);
    float energyScale       = 2.0f;         // section 5: the wind sea's energy over the measured fit's
```

```cpp
    float fetch             = 100.0f;       // km of open water the wind has blown across
    float peakEnhancement   = 3.3f;         // JONSWAP's gamma
```

`SEA_SPECTRUM_JONSWAP` is a new number in `SeaTypes.h`, below the count of the cascades:

```c
/* SeaSpectrumParameters::model (section 5). */
#define SEA_SPECTRUM_PHILLIPS 0u   /* Chapter 29's */
#define SEA_SPECTRUM_JONSWAP  1u
```

The panel gets the numbers, too. Its first line, and in its group "Spectrum" these lines
before "Wind speed", and these after "Wind toward":

```cpp
static bool drawSeaPanel(SeaSettings& settings, const SpectrumConstants& constants,
                         const SeaTimings& timings, bool timed)
```

```cpp
            changed |= ImGui::Combo("Model", &settings.model, "Phillips (Chapter 29)\0JONSWAP\0");
            // Section 5: the wind sea's energy, either model's, as a multiple of what its fit or its A gives. Clamped
            // even when typed (Ctrl+click): a negative energy is the square root of a negative density in
            // SeaSpectrum.comp, a NaN the FFT spreads. A typed 1000 is only a sea 30 times taller.
            changed |= pf::debug_panels::sliderFloat("Energy x", &settings.energyScale, 0.25f, 4.0f, "%.2f",
                                                     ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
```

```cpp
            if (settings.model == static_cast<int>(SEA_SPECTRUM_JONSWAP))
            {
                changed |= pf::debug_panels::sliderFloat("Fetch (km)", &settings.fetch, 1.0f, 1000.0f, "%.0f",
                                                         ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
                changed |= pf::debug_panels::sliderFloat("Peak enhancement", &settings.peakEnhancement, 1.0f, 7.0f, "%.3f",
                                                         ImGuiSliderFlags_AlwaysClamp);
                const float peakWavelength = 2.0f * PI * GRAVITY / (constants.peakOmega * constants.peakOmega);
                ImGui::Text("Peak %.0f m, every %.1f s; Hs %.2f m", peakWavelength, 2.0f * PI / constants.peakOmega,
                            constants.significantHeight);
            }
            else
            {
                changed |= pf::debug_panels::sliderFloat("Amplitude", &settings.phillipsAmplitude, 0.0001f, 0.01f, "%.4f",
                                                         ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
            }
```

`Update` hands them over, and works them out anew afterwards. The constructor does it once,
as its last line, so that the first frame has numbers, too:

```cpp
    m_spectrumDirty |= drawSeaPanel(m_settings, m_constants, m_timings, m_timestamps.Available());
    m_constants = spectrumConstants(m_settings);
```

```cpp
    m_constants                   = spectrumConstants(m_settings);
```

And "Energy x" has to reach the sea that you have. In `PackSpectrum`:

```cpp
        .phillipsAmplitude = s.energyScale * s.phillipsAmplitude,
```

### Checkpoint 10: the numbers of a sea

Build, start with `--demo Sea`, and open **Spectrum**.

1. The line under the sliders must say "Peak 68 m, every 6.6 s; Hs 3.55 m". With "Energy x"
   at 1 it is "Hs 2.51 m".
2. **Predict**, then try: a lake, with a **Fetch** of 10 km. Are the waves longer or
   shorter? Higher or lower?
3. Drag the fetch from 100 up to 1000 km. Where does the peak stop? What does *Hs* do then?

<details>
<summary>What you see</summary>

2. "Peak 15 m, every 3.1 s; Hs 0.99 m". Short, low waves that follow each other quickly.
3. At 250 km, with 126 m. There ω<sub>p</sub> has reached its floor. But α has not, and it
   goes on falling until 390 km. So *Hs* sinks a little, from 5.92 to 5.65 m. A real sea
   does not do that. It comes from the two floors, which know nothing of each other.

</details>

The water has become higher, for "Energy x" is 2 now. But to "Fetch" it does not listen yet.
It is still Chapter 29's, whatever **Model** says.

### From frequencies to wave vectors

A texel of the FFT is a small square in the plane of the wave vectors. It wants to know how
much variance there is *per square*, in m⁴. The buoys say how much there is *per frequency*.
How do you get from one to the other?

By counting the same waves twice. Take all waves with a frequency between ω and ω + δω. In
the plane of the wave vectors they have a length between |*k*| and |*k*| + δ*k*. So they
fill a thin **ring**. **For now** let the sea run in all directions equally.

**Work it out:**

1. How large is the area of this ring?
2. ω² = g |*k*|. If |*k*| grows by a small δ*k*, by how much does ω grow? (ω² then grows by 2ω δω.)
3. The ring holds *S*(ω) δω of variance. How much is that per unit of its area?

<details>
<summary>Check your answers</summary>

1. 2π |*k*| long and δ*k* wide: 2π |*k*| δ*k*.
2. 2ω δω = g δ*k*, so δω = *g* / (2ω) · δ*k*.
3. *S*(ω) · *g* / (2ω) / (2π |*k*|). The two δ are gone.

</details>

<a id="ch30-control-a-measured-spectrum-in-measured-units"></a>

### Attempt CH30-control-a-measured-spectrum-in-measured-units: a curve becomes a plane

In `SeaSpectrum.comp.glsl`, below `phillips`, write the same formula as in C++, once more in GLSL,

```glsl
float jonswap(float omega, float alpha, float peakOmega, float gamma);   // S(omega), m^2 s
```

and then the function that you have worked out:

```glsl
// The strength of the wave k, per unit of wave-vector area, m^4. For now the same in every direction.
float jonswapDensity(float kLength, float alpha, float peakOmega, float gamma);
```

- The caller has made sure that |*k*| is not 0.
- The suppression and the texel's Δ*k*² are not your business. `main` does both, for every recipe.

**Acceptance:** Checkpoint 11. On paper: at the peak of the default sea |*k*| is 0.0918, *S*
is 1.29, and your function gives 11.6 m⁴.

**Transfer:** a buoy's curve could also be drawn over the frequency *f* in hertz, with ω =
2π*f*. The sea stays the same, and so does its variance. Is the curve at its peak then as
high as before, higher, or lower?

<details>
<summary>Hint 1: where the numbers come from</summary>

You get |*k*|, and need ω first: √(`GRAVITY` · |*k*|).

</details>

<details>
<summary>Hint 2: three factors</summary>

*S*(ω), then *g* / (2ω), then one over the length of the ring.

</details>

<details>
<summary>Hint 3: the curve in GLSL</summary>

It is your C++ function word for word, with `pow` and `exp` in place of `std::pow` and `std::exp`.

</details>

<details>
<summary>Worked solution: <code>jonswap</code> and <code>jonswapDensity</code></summary>

```glsl
// JONSWAP (section 5): energy per unit of angular frequency, m^2 s. The
// Pierson-Moskowitz shape of a fully grown sea, with its peak raised gamma times.
float jonswap(float omega, float alpha, float peakOmega, float gamma)
{
    float sigma  = omega <= peakOmega ? 0.07 : 0.09;          // the peak's width, each side
    float offset = (omega - peakOmega) / (sigma * peakOmega);
    float raise  = pow(gamma, exp(-0.5 * offset * offset));   // gamma at the peak, 1 far from it
    float ratio  = peakOmega / omega;
    return alpha * GRAVITY * GRAVITY / pow(omega, 5.0)
         * exp(-1.25 * ratio * ratio * ratio * ratio)
         * raise;
}
```

```glsl
// The strength of the wave k, per unit of wave-vector area, m^4. For now the same in every direction.
float jonswapDensity(float kLength, float alpha, float peakOmega, float gamma)
{
    float omega = sqrt(GRAVITY * kLength);   // Chapter 29 section 8's dispersion
    return jonswap(omega, alpha, peakOmega, gamma)
         / (2.0 * PI)                             // for now
         * GRAVITY / (2.0 * omega * kLength);     // d omega / dk = g / (2 omega), and one over |k|
}
```

**The transfer.** Higher, by 2π. The same waves now lie in a strip that is 2π times
narrower, and the area has to stay. It is the same thought as with the ring: a number "per
something" changes when the something does. In old reports you find the curve over *f*.
Whoever takes it for one over ω gets a sea that is √(2π), 2.5 times, too high.

</details>

### One thing that nobody would see

One thing is still wrong, but the sea would look good with it. **Work it out** with the wave
that you know from Chapter 29, section 8. One texel of `h0` held the number 1, and all
others 0. The wave went from 2 to −2.

1. A wave of the amplitude *a* has the variance *a*² / 2. What is it for this one?
2. And |h0|² is 1. So how much variance does a sea have, compared with the sum of all |h0|²?
3. What has to be done with the measured numbers?

<details>
<summary>Check your answers</summary>

1. 2² / 2 = 2.
2. Twice as much. The shader for this moment's waves uses every texel twice, once for its
   own wave and once for the mirror wave.
3. Only half of it goes into `h0`. Without the half, every sea would be √2 times too high:
   3.55 m where the panel says 2.51. And it would look good. Only somebody who knows the
   number could tell.

For Phillips there is nothing to do. Its *A* was chosen by looking at the finished sea.

</details>

So a last function, below `jonswapDensity`, chooses the recipe and halves what is measured:

```glsl
// The energy this sea puts in the wave k, per unit of wave-vector area.
float seaDensity(vec2 k, float kLength)
{
    // JONSWAP is measured: its energy is the sea's real variance.
    float measured = 0.0;
    if (spectrum.model == SEA_SPECTRUM_JONSWAP)
    {
        measured += jonswapDensity(kLength, spectrum.wind.w, spectrum.windShape.x, spectrum.windShape.y);
    }

    // Chapter 29's h(k, t) puts every wave in twice: in its own texel, and again as
    // its mirror's conjugate. Phillips's A was chosen by eye and absorbs that; a
    // measured spectrum gives each half its energy (section 5).
    float density = 0.5 * measured;
    if (spectrum.model == SEA_SPECTRUM_PHILLIPS)
    {
        density += phillips(k, kLength);
    }
    return density;
}
```

In `main`, `phillips(k, kLength)` becomes `seaDensity(k, kLength)`. The struct in
`SeaTypes.h` gets two members more, and `PackSpectrum` fills them. α goes into the empty
place beside the wind:

```c
/* The spectrum pass's push constants, one cascade at a time. */
struct SeaSpectrumParameters
{
    vec4  wind;               /* xy: unit direction the wind blows toward, in x and z; z: speed, m/s; w: JONSWAP's alpha */
    vec4  windShape;          /* x: the peak's angular frequency, rad/s; y: gamma; z and w come in section 6 */
    vec4  band;               /* x, y: the lowest and highest |k| this cascade holds, rad/m; z: patch size, m; w: suppression, m */
    float phillipsAmplitude;  /* Chapter 29's A */
    uint  model;              /* SEA_SPECTRUM_* */
    uint  seed;               /* which random sea */
    uint  cascade;            /* which cascade: each draws its own random numbers */
};
```

```cpp
        .wind              = glm::vec4(azimuthDirection(s.windAzimuth), s.windSpeed, s.energyScale * k.alpha),
```

```cpp
        .windShape         = glm::vec4(k.peakOmega, s.peakEnhancement, 0.0f, 0.0f),
```

```cpp
        .model             = static_cast<uint32_t>(s.model),
```

(`k` is a new local: `const SpectrumConstants& k = m_constants;`. The order in the braces is
the struct's.)

### Checkpoint 11: a sea without a direction

Build and start. Show "Spectrum |h0|" for cascade 0, and switch **Model** back and forth.

<details>
<summary>What you see</summary>

With "Phillips" the disc with the dark line across the wind. With "JONSWAP" a disc without
any line, as bright below the middle as above it. In the middle a few texels are black.
Waves much longer than the peak's do not exist in this sea, and the peak lies 3.7 texels
from the middle.

</details>

Now the sea listens to the fetch. Set it to 10 km and to 300 km, and look at the water. But
something is wrong with it. Look at the disc once more, and think of the wind.

## 6. Waves spread over directions

In this picture the wind blows upwards. So the whole lower half of the disc holds waves that
run *against* it. The curve of the buoys does not forbid that, for a buoy does not know
where a wave comes from. The direction has to come from somewhere else. A function *D*(θ)
says how the waves of one frequency are shared among the directions. θ is the angle between
a wave and the wind:

$$
D(\theta) = N(s) \left(\frac{1 + \cos\theta}{2}\right)^{s}
$$

**Work it out:** how large is the bracket for a wave that runs with the wind, across it, and
against it? And to the power of 4?

<details>
<summary>Check your answer</summary>

1, 1/2 and 0. To the power of 4 that is 1, 1/16 and 0. At 45° it is still 0.53. So *s* is a
knob: with 1 the waves run nearly everywhere, and with 32 nearly all in one direction.

</details>

`dot(k / |k|, wind)` is the cosine, so the shader never needs the angle itself. **Write
`spreading`** in `SeaSpectrum.comp.glsl`, above `jonswapDensity`. But look at one place
first: what does `pow` do, if the bracket is −0.0000001?

```glsl
float spreading(vec2 kDirection, vec2 direction, float s, float normalization);   // normalization: N(s)
```

<details>
<summary><code>spreading</code>, and that one place</summary>

Straight against the wind the bracket is 0 on paper. But a graphics card may calculate the
length of a vector with a tiny error, and then the cosine is a little below −1. `pow` of a
negative number is not a number, one such texel is enough, and after the FFT the whole
cascade is gone. The `max` costs nothing.

```glsl
// Directional spreading (section 6): ((1 + cos angle) / 2)^s - 1 along `direction`,
// 0 against it - scaled by `normalization` so that it adds up to 1 around the circle.
// The max: against the wind the base is 0 only in exact arithmetic. A GPU normalizes k
// with an approximate reciprocal, the dot can come out a hair below -1, and pow of a
// negative number is NaN, which the FFT then spreads over the whole cascade.
float spreading(vec2 kDirection, vec2 direction, float s, float normalization)
{
    return normalization * pow(max(0.5 + 0.5 * dot(kDirection, direction), 0.0), s);
}
```

</details>

And *N*(*s*)? *D* only shares out what is there. It must not make the sea stronger. So all
its values around the circle have to add up to **1**.

<a id="ch30-spread"></a>

### Attempt CH30-spread: what a circle adds up to

```cpp
static float spreadNormalization(float s);   // N(s)
```

- Add up ((1 + cos θ) / 2)^*s* around the circle, in thin slices of angle, as you did with the area.
- *N* is what this sum must be multiplied with to become 1.

**Acceptance:** *N*(1) you can work out by hand: how large is the average of (1 + cos θ) / 2
around a circle, and how long is the circle in radians? Your function must give the same.
For *s* = 4 it is 0.582.

**Transfer:** suppose you leave *N* out, so that it is always 1. What happens to the height
of the sea, while you drag *s* from 1 to 32?

<details>
<summary>Hint 1: by hand</summary>

The average of cos θ around a circle is 0. So the average of the bracket is 1/2.

</details>

<details>
<summary>Hint 2: the slices</summary>

720 slices are half a degree wide each. A slice adds its height, taken in its middle, times
its width in radians.

</details>

<details>
<summary>Hint 3: the last line</summary>

`return 1.0f / sum;`

</details>

<details>
<summary>Worked solution: <code>spreadNormalization</code></summary>

```cpp
// Section 6. What ((1 + cos angle) / 2)^s must be multiplied by to add up to 1 around
// the circle, found by adding it up.
static float spreadNormalization(float s)
{
    const float steps = 720.0f;
    const float width = 2.0f * PI / steps;
    float sum = 0.0f;
    for (float i = 0.5f; i < steps; i += 1.0f)
    {
        sum += std::pow(0.5f + 0.5f * std::cos(-PI + i * width), s) * width;
    }
    return 1.0f / sum;
}
```

By hand: 1/2 on average, 2π long, so the sum is π, and *N*(1) = 1/π = 0.318.

**The transfer.** For *s* = 1 the sum is 3.14, and for 32 it is 0.62. The sea would lose
four fifths of its strength on the way and become 2.2 times lower, although the wind stays
as it is.

</details>

Now `jonswapDensity` gets its last form. In place of "the same in every direction", 1 / 2π,
stands *D*:

```glsl
// One JONSWAP sea, the wind's or the swell's, as energy per unit of wave-vector
// area (section 5): E(k) = S(omega) D(angle) (d omega / dk) / k, with d omega / dk = g / (2 omega).
float jonswapDensity(vec2 k, float kLength, vec2 direction, float alpha, float peakOmega,
                     float gamma, float s, float normalization)
{
    float omega = sqrt(GRAVITY * kLength);   // Chapter 29 section 8's dispersion
    return jonswap(omega, alpha, peakOmega, gamma)
         * spreading(k / kLength, direction, s, normalization)
         * GRAVITY / (2.0 * omega * kLength);
}
```

`seaDensity` has to hand over more. This is its call:

```glsl
        measured += jonswapDensity(k, kLength, spectrum.wind.xy, spectrum.wind.w,
                                   spectrum.windShape.x, spectrum.windShape.y,
                                   spectrum.windShape.z, spectrum.windShape.w);
```

`windShape.z` is *s*, and `windShape.w` is *N*. A setting after `peakEnhancement`, a number
in `SpectrumConstants` after `peakOmega`, the line that fills it, after the one for
`peakOmega`, and in `PackSpectrum` the whole `windShape`:

```cpp
    float spread            = 4.0f;         // s: higher keeps the waves closer to the wind's direction
```

```cpp
    float windNormalization  = 0.0f;   // makes the wind sea's spreading add up to 1
```

```cpp
    constants.windNormalization = spreadNormalization(settings.spread);
```

```cpp
        .windShape         = glm::vec4(k.peakOmega, s.peakEnhancement, s.spread, k.windNormalization),
```

The slider goes below "Peak enhancement":

```cpp
                // Clamped even when typed (Ctrl+click). Upwind, spreading's max leaves a base of exactly 0, and
                // pow(0, s) for s <= 0 is a NaN or an infinity on a GPU, which the FFT spreads (section 6).
                changed |= pf::debug_panels::sliderFloat("Spread s", &settings.spread, 0.5f, 32.0f, "%.1f",
                                                         ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
```

### Checkpoint 12: with the wind

Build and start. "Spectrum |h0|", cascade 0:

- Half a disc. It is bright on the side to which the wind blows, and it fades out towards
  the other side. Against the wind there is nothing.
- **Spread s** at 1 and at 32. **Predict** what the water does. Then look at "Height".
- **Wind toward** turns the half disc round.

<details>
<summary>What you see</summary>

With 1 the waves run every way but against the wind, and the crests are short. With 32
nearly all of them run in one direction. The crests are long, straight and one behind the
other. The number "Hs" does not move, for *N* takes care of that.

</details>

(Real waves spread more, the further their frequency is from the peak. One *s* for all is
the simple version.)

## 7. A swell from a distant storm

Waves live longer than the wind that has raised them. A storm a thousand kilometres away
sends out long waves. They run for days, the long ones ahead of the short ones, for they are
faster. What arrives is a row of long, even crests from one direction: a **swell**. Where it
meets the waves of the wind, two patterns lie across each other.

It needs no new shader function. A swell is a second JONSWAP sea with a very narrow peak: γ
= 7, and an *s* of 40. `seaDensity` adds it to whatever the wind has made, before the
comment about each wave twice:

```glsl
    if (spectrum.swell.w > 0.0)   // section 7: a swell from a distant storm, added to either model
    {
        measured += jonswapDensity(k, kLength, spectrum.swell.xy, spectrum.swell.w,
                                   spectrum.swell.z, spectrum.swellShape.x,
                                   spectrum.swellShape.y, spectrum.swellShape.z);
    }
```

In the panel you choose its length and its height, for nobody knows the wind of a storm that
is far away. **Work it out:** the swell is 200 m long and 1.5 m high (*Hs*). What are its
ω<sub>p</sub> and its α? You have solved both already, one in section 5 and one in an
attempt.

<details>
<summary>Check your answer</summary>

ω² = *g*|*k*| with |*k*| = 2π / 200, so ω<sub>p</sub> = 0.555, and a crest comes every 11.3
s. α is the transfer of "the area under a curve": the variance that you want, (1.5 / 4)²,
divided by the variance for α = 1.

</details>

**Write it:** the numbers of the swell at the end of `spectrumConstants`, and a constant for
its γ beside `BAND_WAVES`.

```cpp
    bool  swell             = true;
    float swellHeight       = 1.5f;         // metres, significant wave height
    float swellWavelength   = 200.0f;       // metres, at its peak
    float swellAzimuth      = 70.0f;        // degrees it travels toward
    float swellSpread       = 40.0f;        // s
```

(These settings go before `seed`.)

```cpp
    float swellAlpha         = 0.0f;   // chosen so the swell's Hs is the panel's height
    float swellOmega         = 0.0f;   // rad/s, from its wavelength
    float swellNormalization = 0.0f;
```

(And these at the end of `SpectrumConstants`.)

```cpp
// Section 7. A swell is old: its energy sits in a narrow peak.
constexpr float SWELL_PEAK_ENHANCEMENT = 7.0f;
```

<details>
<summary>The end of <code>spectrumConstants</code></summary>

```cpp
    // The swell: its peak from its wavelength (deep water: omega^2 = g k), and its
    // alpha chosen so that its significant height is the panel's.
    constants.swellOmega = std::sqrt(GRAVITY * 2.0f * PI / settings.swellWavelength);
    const float heightPerAlpha = jonswapVariance(1.0f, constants.swellOmega, SWELL_PEAK_ENHANCEMENT);
    const float quarterHeight  = settings.swellHeight / 4.0f;
    constants.swellAlpha         = quarterHeight * quarterHeight / heightPerAlpha;
    constants.swellNormalization = spreadNormalization(settings.swellSpread);
```

</details>

The struct for the shader gets its last form, and two asserts that watch over it. They go
into the last `#ifdef __cplusplus` of `SeaTypes.h`, before its brace:

```c
/* The spectrum pass's push constants, one cascade at a time (sections 3-7). */
struct SeaSpectrumParameters
{
    vec4  wind;               /*  0  xy: unit direction the wind blows toward, in x and z; z: speed, m/s; w: JONSWAP's alpha */
    vec4  windShape;          /* 16  x: the peak's angular frequency, rad/s; y: gamma; z: spread s; w: the spread's normalization */
    vec4  swell;              /* 32  xy: unit direction the swell travels; z: its peak frequency, rad/s; w: its alpha, 0 = none */
    vec4  swellShape;         /* 48  x: gamma; y: spread s; z: the spread's normalization; w unused */
    vec4  band;               /* 64  x, y: the lowest and highest |k| this cascade holds, rad/m; z: patch size, m; w: suppression, m */
    float phillipsAmplitude;  /* 80  Chapter 29's A */
    uint  model;              /* 84  SEA_SPECTRUM_* */
    uint  seed;               /* 88  which random sea */
    uint  cascade;            /* 92  which cascade: each draws its own random numbers */
};
```

```c
    static_assert(sizeof(SeaSpectrumParameters) == 96, "SeaSpectrumParameters layout drifted.");
    static_assert(offsetof(SeaSpectrumParameters, phillipsAmplitude) == 80, "SeaSpectrumParameters alignment drifted.");
```

`PackSpectrum`, below `.windShape`, and a group of its own in the panel, below "Spectrum":

```cpp
        .swell             = glm::vec4(azimuthDirection(s.swellAzimuth), k.swellOmega, s.swell ? k.swellAlpha : 0.0f),
        .swellShape        = glm::vec4(SWELL_PEAK_ENHANCEMENT, s.swellSpread, k.swellNormalization, 0.0f),
```

```cpp
        if (ImGui::CollapsingHeader("Swell (rebuilds)"))
        {
            changed |= ImGui::Checkbox("Swell", &settings.swell);
            changed |= pf::debug_panels::sliderFloat("Swell height (m)", &settings.swellHeight, 0.0f, 5.0f);
            changed |= pf::debug_panels::sliderFloat("Swell wavelength (m)", &settings.swellWavelength, 30.0f, 600.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp);
            changed |= pf::debug_panels::sliderFloat("Swell toward (deg)", &settings.swellAzimuth, -180.0f, 180.0f);
            changed |= pf::debug_panels::sliderFloat("Swell spread s", &settings.swellSpread, 1.0f, 200.0f, "%.0f",
                                                     ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
            ImGui::Text("Swell period %.1f s", 2.0f * PI / constants.swellOmega);
        }
```

<a id="sea-spectrum-checkpoint"></a>

### Checkpoint 13: two seas across each other

Build and start.

1. Set the **Wind speed** to 1. The waves of the wind are only 4 cm high then. (They are as
   steep as ever, so there are still ripples on the water.) Look at "Height" for cascade 0.
   There is the swell alone: long crests, at an angle.
2. Wind 12 again. Switch **Swell** off and on.
3. Wind 1 again. Change the **Seed**: 1, 2, 3, 4, … The panel asks for 1.5 m each time.
   **Watch** how high the swell really is, on the water or in "Height" with a **Brightness**
   of 3.
4. Set the three patches to 1000, 148 and 28 m, and go through the seeds again.

<details>
<summary>What you see</summary>

3. It is different every time. With seed 1 it is only 0.94 m high, with seed 2 it is 1.67 m,
   and with seed 12 more than two metres.
4. Now it stays between 1.2 and 1.9 m.

</details>

**Work out why.** The peak of the swell lies at |*k*| = 2π / 200 = 0.031, and it is about
0.009 wide. How far apart are the texels of the 250 m patch? And what do dice have to do
with it?

<details>
<summary>Check your answer</summary>

Δ*k* is 0.025. The whole peak is narrower than one texel. Nine tenths of the swell's
strength lie in **7 texels**, and each of them throws its dice once. Seven throws are few,
and so the sum depends on luck. For the sea of the wind it takes 150 texels to get as far,
and there the luck evens out: with four seeds of five it is within a tenth of what the panel
says.

And there is a second reason. A texel asks the curve at a single point, its middle, and
takes the answer for its whole square. That is good enough where the curve is wide. But here
the middles lie *beside* the narrow peak. So even on average over all seeds this swell is
only 1.22 m high, and not 1.5.

In a patch of 1000 m the texels lie four times closer together. Then 57 of them share the
swell, and the average is right. The price is that the smallest waves are gone: the smallest
patch is 28 m now, and nothing shorter than 22 cm fits into it.

A swell of exactly 1.5 m would take one more step: measure the waves that the dice have
made, and scale them.

</details>

Set everything back: wind 12, seed 1, and the patches to 250, 37 and 7.

---

<a id="sea-foam"></a>

# Part 3 — Foam that lingers (section 8)

## 8. Foam with a memory

Since checkpoint 7 the sea has no foam. In Chapter 29 there was foam wherever the water was
squeezed *at this moment*. First you give each cascade the same again, but as a map of its
own. Then the map learns to remember.

### A map of foam

One more image for each cascade. In the struct `Cascade` it goes after `normals`, in
`CreateImages` and in `Teardown` with the others:

```cpp
    vulkan_graphics::AllocatedImage                foam;           // rgba16f, r used: section 8, kept from frame to frame
```

```cpp
            { &cascade.foam,         VK_FORMAT_R16G16B16A16_SFLOAT, storageAndSampled },   // section 8
```

```cpp
        AllocatedImage* images[] = { &cascade.foam, &cascade.normals, &cascade.displacement, &cascade.spectrumB[1],
                                     &cascade.spectrumB[0], &cascade.spectrumA[1], &cascade.spectrumA[0], &cascade.h0 };
```

It holds one number per texel, and yet it has four channels, `rgba16f`. **Work out why,**
with the list of Chapter 20, section 4, and with what Chapter 29, section 4 said about the
maps for the surface. A shader has to write it, and a sampler has to filter it.

<details>
<summary>Check your answer</summary>

Vulkan promises both only for some formats. `r32f` can always be written, but not every
graphics card can filter it. With `r16f` it is the other way round. `rgba16f` can do both on
every card. The other three channels go unused.

(`rgba8` can do both, too, and takes half the room. But it has only 256 steps. Soon this
foam will fade a little in every frame, and faint foam would lose less than half a step each
time. Then it would never go away.)

</details>

In the set of a cascade the map is binding 6. So in `CreateDescriptors` a stage sees seven
storage images, there are 15 writes for each cascade, and `bindings` has 7 places. (Where a
comment says six, it is seven now.)

```cpp
    // Seven storage images are exposed to compute. The Vulkan 1.3 baseline guarantees
    // only four per stage, so this demo checks the selected device's larger budget.
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(m_context.vulkan.physicalDevice, &properties);
    if (properties.limits.maxPerStageDescriptorStorageImages < 7)
    {
        return InitializationResult::failure("The sea needs seven storage images per shader stage.");
    }
```

```cpp
    std::array<VkDescriptorImageInfo, 15 * SEA_CASCADE_COUNT> infos{};
    std::array<VkWriteDescriptorSet, 15 * SEA_CASCADE_COUNT>  writes{};
```

```cpp
        add(cascade.set, 6, cascade.foam);     // section 8
```

**The pass.** `Shaders/Sea/SeaFoam.comp.glsl` reads *J* where Chapter 29 has left it, in the
`w` of the normal map, and makes foam of it as Chapter 29's surface did:

```glsl
// Shaders/Sea/SeaFoam.comp.glsl - one cascade's foam (section 8).
#version 450
#extension GL_GOOGLE_include_directive : require
#include "SeaTypes.h"
#include "../Ocean/OceanTypes.h"   // OCEAN_GROUP_SIZE

layout(local_size_x = OCEAN_GROUP_SIZE, local_size_y = OCEAN_GROUP_SIZE) in;

layout(set = 0, binding = 4, rgba16f) uniform readonly image2D normalMap;   // w: the Jacobian
layout(set = 0, binding = 6, rgba16f) uniform writeonly image2D foamMap;    // r: foam

layout(push_constant) uniform PushConstants
{
    SeaParameters sea;
};

void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    if (any(greaterThanEqual(texel, imageSize(foamMap)))) { return; }

    // New foam: Chapter 29's whitecap, fading in over 0.3 of Jacobian below the threshold.
    float jacobian = imageLoad(normalMap, texel).w;
    float whitecap = clamp((sea.foamThreshold - jacobian) / 0.3, 0.0, 1.0);
    imageStore(foamMap, texel, vec4(whitecap));   // for now: only this moment's
}
```

`SeaParameters` gets one number more, after `hazeDistance`, and `PackSurface` fills it:

```c
    float foamThreshold;      /* a Jacobian below this makes foam */
```

```cpp
        .foamThreshold = m_settings.foamThreshold,
```

Its pipeline is a new member, `m_foamPipeline`, the last row in the table, and one more name
in `Teardown`, before `&m_fftPipeline`:

```cpp
        { &m_foamPipeline,     "Sea/SeaFoam.comp.spv",         m_cascadeLayout },   // section 8
```

In `RecordWaves` the pass is step 6, between the maps and the preview:

```cpp
    // 6. Section 8: each cascade's foam, from its Jacobian and its own last frame.
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_foamPipeline);
    const SeaParameters sea = PackSurface();
    for (uint32_t c = 0; c < SEA_CASCADE_COUNT; ++c)
    {
        bindCascade(c, &sea, sizeof(sea));
        vkCmdDispatch(commandBuffer, groups, groups, 1);
    }
```

**Which barriers does it need?** Three questions (Chapter 4, section 5), and the answers are
nearly those for the normals. **Work it out:** what stands before the pass, what after it,
and what on the way back at the beginning of the next frame?

<details>
<summary>Check your answer</summary>

- *Before:* it reads the normal map, which step 5 has just written. The barrier after step 5
  is there already.
- *After:* the surface samples the foam in its fragment shader. In step 8, in the loop,
  after the normals:

```cpp
        // Section 8: the foam, to the fragment shader.
        transitionImage(commandBuffer, cascade.foam.image,
                        VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
```

- *The way back,* in step 1, in the loop: the fragment shader of the last frame has to be
  finished. For now nobody needs what is in the map, so `UNDEFINED` is right.

```cpp
        // Section 8: the foam, back to the foam pass.
        transitionImage(commandBuffer, cascade.foam.image,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
```

</details>

**On the water.** The surface's set gets three more maps, 6 to 8, for the fragment shader.
In `CreateSurface` the 2 in `2 * SEA_CASCADE_COUNT` becomes a 3, and the loop one line
longer:

```cpp
        infos[2 * SEA_CASCADE_COUNT + c] = { m_sampler, m_cascades[c].foam.view,         readOnly };
```

In `SeaSurface.frag.glsl`, below the normal maps, and below `cascadeSlope`:

```glsl
layout(set = 1, binding = 6) uniform sampler2D foamMap0;   // section 8
layout(set = 1, binding = 7) uniform sampler2D foamMap1;
layout(set = 1, binding = 8) uniform sampler2D foamMap2;
```

```glsl
float cascadeFoam(sampler2D map, vec2 position, float patchSize)
{
    return texture(map, cascadeUv(map, position, patchSize)).r;
}
```

**Work it out:** at one place cascade 0 covers half of the water with foam. Cascade 1 covers
half of it, too, and knows nothing of cascade 0. How much is white then? How do you write
that for three?

<details>
<summary>Check your answer</summary>

Think of what is left *clear*. Cascade 0 leaves a half, and of that cascade 1 leaves a half:
a quarter is clear, and three quarters are white. The clear parts multiply. That can never
be more than all.

</details>

After the normal, and between the water's own color and the haze:

```glsl
    // Foam from any cascade covers the water: a point is clear only if every
    // cascade leaves it clear.
    float clear = (1.0 - weights.x * cascadeFoam(foamMap0, gridPosition, sea.patchSizes.x))
                * (1.0 - weights.y * cascadeFoam(foamMap1, gridPosition, sea.patchSizes.y))
                * (1.0 - weights.z * cascadeFoam(foamMap2, gridPosition, sea.patchSizes.z));
    float foam = 1.0 - clear;
```

```glsl
    // Section 8: foam, lit like the water's body.
    color = mix(color, vec3(0.8) * sun / PI * (0.5 + 0.5 * lit), foam);
```

And the slider comes back, below "Time scale":

```cpp
            pf::debug_panels::sliderFloat("Foam threshold", &settings.foamThreshold, -1.0f, 1.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
```

### Checkpoint 14: specks that come and go

Run `GenerateProjects.bat`, build, and start with `--demo Sea`. Light specks lie on the
crests, large and small. Look at a single one for a while.

It runs along with its crest, and then it is gone from one moment to the next. Real foam
does not do that. Where a wave breaks, it leaves a white patch. The wave runs on, the patch
stays, and for some seconds it gets thinner.

### Fading

So each texel has to remember its foam from one frame to the next. Two things happen to it
in every frame: the old foam fades, and new foam comes, where the water is squeezed now.

Foam fades as a particle slows down (Chapter 21, section 3): in the same time always the
same *part* of it goes. After a step of `dt` seconds exp(−dt / τ) of it is left. τ will be a
slider, "Foam fade", and it begins at 3 seconds.

**Work it out:**

1. How much is left after one frame at 60 frames a second? After 3 seconds?
2. After what time is half of it gone?
3. A crest takes half a second to cross a texel, 30 frames, and in each of them it brings
   0.2 of new foam. What do you get if you *add* it to the old? And what if you keep the
   larger of the two?

<details>
<summary>Check your answers</summary>

1. exp(−1/180) = 99.4 %. After 3 seconds exp(−1) = 37 %.
2. exp(−t / 3) = 1/2 gives t = 3 · ln 2 = 2.1 seconds. That is the **half-life**.
3. Adding makes nearly 6, six times as white as white can be. Keeping the larger one makes
   0.2, and never more than 1.

</details>

And where is a texel's foam? A texel belongs to a point of the *flat* sea, and the crest
runs through these points. So the foam stays where it was made, and the crest runs on. That
is just how water behaves. It goes round in a circle when a wave passes, and does not travel
with it.

<a id="ch30-foam-history-is-state"></a>

### Attempt CH30-foam-history-is-state: old foam and new

Change the end of `SeaFoam.comp.glsl`: read what the texel held in the last frame, let it
fade, and combine it with `whitecap`.

- `foamMap` must no longer be `writeonly`.
- `sea.deltaTime` is the time since the last frame, in seconds of the sea, and `sea.foamFade` is τ.
- After `Setup` there is rubbish in the map. And when somebody changes the wind, the old
  foam belongs to another sea. Then `SEA_FLAG_FOAM_RESET` is set in `sea.flags`, for one
  frame. What must the shader do then?

**Acceptance:** Checkpoint 15. And with **Time scale** at 0 the foam must stand still,
neither more nor less.

**Transfer:** the map holds 16-bit numbers. Near 0.7 the next smaller one is 0.0005 away.
Now take 144 frames a second and a fade of 20 seconds. By how much does 0.7 shrink in one
frame? What becomes of it when it is stored?

<details>
<summary>Hint 1: at rest</summary>

With `deltaTime` 0 the factor is exp(0) = 1. So nothing special has to be done for a sea
that stands still.

</details>

<details>
<summary>Hint 2: combine</summary>

The larger of the two: a crest that breaks once more makes the patch white again, but never
whiter than white.

</details>

<details>
<summary>Hint 3: rubbish</summary>

Rubbish may even be "not a number". So do not read it and multiply it by 0. Do not read it at all.

</details>

<details>
<summary>Worked solution: <code>SeaFoam.comp.glsl</code></summary>

```glsl
// Shaders/Sea/SeaFoam.comp.glsl - one cascade's foam, remembered (section 8): new
// whitecaps where the surface is squeezed, and old foam fading, never blinking out.
#version 450
#extension GL_GOOGLE_include_directive : require
#include "SeaTypes.h"
#include "../Ocean/OceanTypes.h"   // OCEAN_GROUP_SIZE

layout(local_size_x = OCEAN_GROUP_SIZE, local_size_y = OCEAN_GROUP_SIZE) in;

layout(set = 0, binding = 4, rgba16f) uniform readonly image2D normalMap;   // w: the Jacobian
layout(set = 0, binding = 6, rgba16f) uniform image2D foamMap;              // r: foam. Read, then written

layout(push_constant) uniform PushConstants
{
    SeaParameters sea;
};

void main()
{
    ivec2 texel = ivec2(gl_GlobalInvocationID.xy);
    if (any(greaterThanEqual(texel, imageSize(foamMap)))) { return; }

    // New foam: Chapter 29's whitecap, fading in over 0.3 of Jacobian below the threshold.
    float jacobian = imageLoad(normalMap, texel).w;
    float whitecap = clamp((sea.foamThreshold - jacobian) / 0.3, 0.0, 1.0);

    // Old foam: what this texel held last frame, fading like Chapter 21's drag.
    // After a reset the image holds garbage, so nothing is read from it.
    float old = 0.0;
    if ((sea.flags & SEA_FLAG_FOAM_RESET) == 0u)
    {
        old = imageLoad(foamMap, texel).r * exp(-sea.deltaTime / sea.foamFade);
    }

    // A crest that breaks again tops the foam back up; it never adds past full.
    imageStore(foamMap, texel, vec4(max(old, whitecap)));
}
```

An invocation reads and writes only its own texel. So nobody reads what somebody else has
written, and the pass needs no barrier inside.

**The transfer.** 0.7 · (1 − exp(−1 / 2880)) is 0.00024, half a step. A card that rounds to
the nearest number stores 0.7 again, and the foam **stops fading**. A card that cuts off
lets it fade too fast. With 3 seconds and 60 frames the step is 0.004, and all is well. Who
needs a long fade at many frames could let the foam fade only in every tenth frame, by ten
times as much, or remember the *time* at which it was made.

</details>

### Everything around it

`SeaParameters` gets its last form: the fade, the time, and the flags. The two numbers
without a use at the end make it 128 bytes, a multiple of 16. The define goes above the
structs, and the two asserts to the others:

```c
/* SeaParameters::flags */
#define SEA_FLAG_FOAM_RESET 1u     /* section 8: the foam maps hold nothing worth keeping */
```

```c
/* The surface's push constants, and the foam pass's (sections 4, 8, and 10). */
struct SeaParameters
{
    vec4  patchSizes;         /*   0  xyz: each cascade's patch side, metres; w unused */
    vec4  weights;            /*  16  xyz: 1 where a cascade is drawn, 0 where it is not (the panel's "Solo"); w unused */
    vec4  sunDirection;       /*  32  xyz: unit direction sunlight travels; w unused */
    vec4  sunIrradiance;      /*  48  rgb: the sun's irradiance, in the scene's units (Chapter 16); w unused */
    vec4  waterColor;         /*  64  rgb linear: the fraction of light the water sends back up; a unused */
    vec4  skyColor;           /*  80  rgb linear: Chapter 29's horizon, when the engine's sky is off; a unused */
    float hazeDistance;       /*  96  metres */
    float foamThreshold;      /* 100  a Jacobian below this makes foam */
    float foamFade;           /* 104  seconds for old foam to fade to 37% */
    float deltaTime;          /* 108  ocean seconds since the last frame */
    uint  tiles;              /* 112  patches drawn along each side, an odd number */
    uint  flags;              /* 116  SEA_FLAG_* */
    uint  padding0;           /* 120 */
    uint  padding1;           /* 124 */
};
```

```c
    static_assert(sizeof(SeaParameters) == 128, "SeaParameters layout drifted.");
    static_assert(offsetof(SeaParameters, hazeDistance) == 96, "SeaParameters alignment drifted.");
```

In `SeaDemo.h` a setting, below `foamThreshold`, and a member that knows whether the maps
hold anything:

```cpp
    float foamFade      = 3.0f;             // seconds for old foam to fade to 37%
```

```cpp
    bool                  m_foamHistory   = false;  // section 8: the foam maps hold foam worth keeping
```

The slider for it, below the threshold's:

```cpp
            pf::debug_panels::sliderFloat("Foam fade (s)", &settings.foamFade, 0.1f, 20.0f, "%.1f", ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
```

`PackSurface`, around `.tiles`:

```cpp
        .foamFade      = m_settings.foamFade,
        .deltaTime     = m_deltaTime,
        .tiles         = 2u * tileRadius + 1u,
        .flags         = m_foamHistory ? 0u : SEA_FLAG_FOAM_RESET,
```

`m_foamHistory` becomes false in two places: at the end of `Setup`, and in `RecordWaves`,
when a new spectrum has been made. It becomes true at the end of step 8, when the maps have
been written:

```cpp
    m_foamHistory    = false;   // and so do the foam maps (section 8)
```

```cpp
        m_foamHistory   = false;   // section 8: the old foam belongs to another sea
```

```cpp
    m_foamHistory = true;   // from now on the foam maps hold foam worth keeping
```

**One more thing, and it is easy to miss.** Look at the way back that you wrote for the foam
in step 1. It says `UNDEFINED`. **Work it out:** what does that word promise to the driver?
Why was it right until now, and why is it wrong from here on? What must stand there instead?
And what in the very first frame?

<details>
<summary>Check your answer</summary>

`UNDEFINED` as the old layout means: "What is in this image, I do not need any more." The
driver may then throw it away, and some do. For the displacement and the normals that is
right, for they are written anew in every frame. But the foam map is the memory. It would be
gone, or full of rubbish, on some cards and not on others. Validation says nothing about
that, for throwing away is allowed.

So the old layout must be the real one, `SHADER_READ_ONLY_OPTIMAL`, in which the last frame
left the map. In the very first frame that would be a lie. There the map is still in
`GENERAL`, and nothing in it is worth keeping. So there `UNDEFINED` is right.

Before the loop:

```cpp
    const VkImageLayout foamLayout = m_foamHistory ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
                                                   : VK_IMAGE_LAYOUT_UNDEFINED;
```

In the loop. The pass reads the map now, too, so the second half has a `READ`:

```cpp
        // Section 8: the foam, back to the foam pass, which reads it and writes it.
        transitionImage(commandBuffer, cascade.foam.image,
                        foamLayout, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                        VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
```

</details>

### Checkpoint 15: trails, and a grey sea

Build and start.

- **Foam fade** at 0.1: specks that come and go, as before.
- At 3 the crests leave trails. The patches stay where they are, and get thinner.
- For one run, write `old + whitecap` in place of `max(old, whitecap)`. **Predict** what you
  will see after ten seconds.
- Set the wind to 14. The foam is gone, and comes anew. That is the reset.

<details>
<summary>What you see with +</summary>

White patches that grow and turn into something glaring, for a few of them reach 30 and
more. With three factors (1 − foam), of which some are below 0, the colors become absurd.
Take the `+` out again.

</details>

But is this a sea? It looks as if somebody had poured grey dust over it. There is a veil of
foam nearly everywhere: on average a quarter of the water's color is foam. In Chapter 29,
with a threshold of 0.7, it was a thousandth. **Work out** what has changed. *J* goes away from 1 by about λ
times how much the sideways movement changes from place to place (Chapter 29, section 9).
What is larger now?

<details>
<summary>Check your answer</summary>

"Energy x" is 2. All heights are √2 times larger, all movements sideways, too, and so are
all distances of *J* from 1. The values of *J* spread by 0.15 now where they spread by 0.1
before. A threshold of 0.75 was two and a half times the spread away from 1. Now it is only
1.7 times. That sounds like little, but there are many more such places. And the memory
keeps each of them for seconds.

</details>

### A threshold that follows the sea

So the threshold must go away from 1 as fast as *J* does. The panel's number stays what it
is, 0.75 for a calm sea. What the shaders get is this:

```cpp
    float                  FoamThreshold() const;                      // SeaDemo.h, private
```

**Write it.** At a choppiness of 1 and "Energy x" 1 it gives the panel's number. Its
distance from 1 grows with λ, and with the *root* of the energy.

<details>
<summary><code>FoamThreshold</code></summary>

```cpp
// Section 8. The panel's foam threshold, scaled by a first-order estimate of Jacobian spread: about 0.1
// around 1 at choppiness 1 and Energy 1, varying roughly with choppiness and the square root of energy.
// Only an estimate, but the amount of foam stays about the same.
float SeaDemo::FoamThreshold() const
{
    return 1.0f - (1.0f - m_settings.foamThreshold) * m_settings.choppiness * std::sqrt(m_settings.energyScale);
}
```

For the default sea that is 1 − 0.25 · √2 = 0.65.

</details>

`PackSurface` and `PackCascade` both take it in place of the panel's number, so that the
preview shows white where there will be foam:

```cpp
        .foamThreshold = FoamThreshold(),
```

<a id="sea-foam-checkpoint"></a>

### Checkpoint 16: a rough sea

Build and start. The veil is gone. Some 4 % of the water's color is foam now, in patches
behind the crests.

1. Drag **Energy x** and **Choppiness**. The sea changes a lot, and the amount of foam only
   a little.
2. **Foam threshold** still says how much there is: at 0.65 hardly any, at 0.85 a lot.
3. A rough sea: wind 16, **Fetch** 50, **Choppiness** 1.5. The panel says "Peak 52 m, every
   5.8 s; Hs 3.12 m". **Work it out:** is this sea higher than the one before? Is it
   steeper?

<details>
<summary>Check your answer</summary>

It is lower, 3.12 m in place of 3.55. But its waves are 52 m long and not 68. So it is
steeper, 3.12 / 52 = 0.060 against 0.052. The crests are sharper and closer together, and
there is more foam than before, about 11 %.

</details>

Do not expect the foam to be pure white. It is lit by a low, warm sun, and where it has half
gone, the dark water shines through. It is a grey-brown patch then, and only up close is it
plain what it is. A texture with bubbles would help. That is one of the ideas at [the end of
the chapter](RougherSeaSky.md#where-to-go-from-here).

---

Next in this chapter: [Part 4 — The sky in the water](RougherSeaSky.md).
