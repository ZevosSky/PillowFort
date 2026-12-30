# Pictures to compare with

Most chapters show a picture where the text says what you should see. Here are some more, for
the moment when you are not sure about your own. Do not compare pixel by pixel. They come from
the finished program, so there can be things in them that a later chapter has added. Look for
what the words beside them name.

(Who made the models in them stands in `THIRD_PARTY_NOTICES.md` on `start`.
How all pictures of the guide were made stands in `REFERENCE.md`, on the branch
`reference-main`.)

<a id="orient-the-first-draws"></a>

## Chapters 6 and 10: the first draws

<details>
<summary>The triangle</summary>

![An upward-pointing triangle centered against a red clear color, with a horizontal lower edge and colored interior.](images/reference-triangle.png)

Its point is up, its lower edge lies flat, and there is red on all three sides. (The colors
inside come from later chapters.)

</details>

<details>
<summary>The cubes</summary>

![A perspective field of colored cubes, with near cubes hiding parts of farther cubes and each visible box showing solid faces.](images/reference-cubes.png)

Choose a place where a near cube stands before a far one, and follow the edge of the far one. It
ends at the near one. (Whether the depth buffer does that, a picture cannot tell you. Turn it
off in your program, and look again.)

</details>

<a id="follow-light-to-the-surface"></a>

## Chapter 16: lamps

<details>
<summary><code>LightTest.usda</code></summary>

![Three spheres on a gray floor with warm and cool light pools, small specular highlights, and soft colored glows at the lights.](images/reference-lights.png)

Find the orange light beside the left ball, the cool cone on the floor, and the green light
on the floor, to the right of the right ball. (The soft colored disks are
[Chapter 22's glows](DeferredShadingTiles.md#10-what-stays-forward), and the shadows are
Chapter 17's.)

</details>

<a id="recognize-the-baseline-fountain"></a>

## Chapter 21: the fountain

<details>
<summary>The fountain</summary>

![An orange and yellow particle fountain rises from one point near the center of a gray ground grid and spreads into a wider plume.](images/reference-particles.png)

Everything begins at one point and spreads on its way up. That the particles bounce, fade and
die, you only see in a window that moves.

</details>

<a id="read-the-water-surface"></a>

## Chapters 29 and 30: water

<details>
<summary>The ocean</summary>

![Broad ocean waves interrupt the central bright reflection path, with a pale sky above the horizon.](images/reference-ocean.png)

Follow one wave outside of the bright path. Then look how the path breaks up towards the
horizon.

</details>

<details>
<summary>The rougher sea</summary>

![The assembled Sea has broad crests with finer ripples, a rock near the center, and a boat at right.](images/reference-sea.png)

Choose a crest in front, and look for the small waves on it. What is left when you set
**Solo** to cascade 0? Think first, and then try it. (The rock and the boat are Chapters 31 and 32.)

</details>

<a id="capture-surface-data-before-lighting"></a>

## Chapter 46: a clump from many sides

<details>
<summary>Color and direction</summary>

| Its color | Its normals |
| --- | --- |
| ![Grass capture tiles reconstructed as material color, surrounded by black uncovered pixels.](images/grass-atlas-material.png) | ![The same grass capture tiles with shading normals mapped to RGB colors.](images/grass-atlas-normals.png) |

Each tile is the clump from another side. Choose one, and find it in both pictures. On the right
a color means a direction, not a light. Where it is black there is no grass. (The pictures are
from an older version of the capture.)

</details>

<a id="compose-the-field-with-the-world"></a>

## Chapter 48: grass between the trees

![The forest floor of the finished program: ferns and clumps of grass on the ground, trunks, and leaf cards at several distances.](images/forest-floor.jpg)

Look where the grass meets the ground on a slope, and where the clumps in front go over into
the trees.

<a id="separate-a-halo-from-filter-gain"></a>

## Chapter 49: light that spills over

| Without | With |
| --- | --- |
| ![A small bright square on a black background without bloom.](images/bloom-off.png) | ![The same bright square with a localized soft bloom halo.](images/bloom-on.png) |

A small square of light on black. Look outside of the square. Whether more levels also make a
flat picture brighter, a glow alone cannot show. The
[chapter](49-Bloom-And-Color-Grading.md#second-stopping-point) looks at that with one grey. Both
pictures have the same exposure, and no tone curve.

<a id="darken-nearby-ambient-contact"></a>

## Chapter 50: corners

| Without | With |
| --- | --- |
| ![A gray ambient-lit floor and walls without contact darkening; a box on the floor is invisible because every face receives the same ambient light.](images/ao-neutral.png) | ![The same ambient-lit fixture with subtle darkening near wall-floor contacts and a darker band where the hidden box's front edge meets the floor.](images/ao-on.png) |

A box of 1.4 m stands in front of the back wall. In the first picture you cannot see it, because
the same light comes from everywhere. In the second you see where its front edge meets the
floor, and the corners of the room are darker. The difference is small, so open both in their
full size.

<a id="keep-sky-surfaces-and-air-consistent"></a>

## Chapter 51: a sky out of physics

| Chapter 23's sky | Chapter 51's |
| --- | --- |
| ![Coast reference with SunSky: grass and sand in front of a lighthouse and sea.](images/coast-sun.png) | ![The same coast under the physical atmosphere, with changed sky and surface illumination.](images/coast-atmosphere.png) |

The same place under two skies. Look at the ground, too: with the sky the light on it changes.
