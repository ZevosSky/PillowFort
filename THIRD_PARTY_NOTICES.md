# Third-Party Notices

PillowFort redistributes the following development tools and source
dependencies. The revisions below are the revisions pinned by this repository,
not floating version requirements.

| Dependency | Pinned version or revision | Upstream | License copy in tree |
| --- | --- | --- | --- |
| Premake | 5.0.0-beta8 | <https://premake.github.io/> | `Vendor/premake5/licesnse.txt` |
| GLFW | `7b6aead9fb88b3623e3b3725ebb42670cbe4c579` (tag `3.4`) | <https://www.glfw.org/> | `Vendor/GLFW/LICENSE.md` |
| Dear ImGui | `b48d1afbe8ee8b238e2961dc363a949dd7304e23` (tag `v1.92.9b-docking`) | <https://github.com/ocornut/imgui> | `Vendor/ImGui/LICENSE.txt` |

The dependency source trees may contain example or helper code with additional
notices. Those notices remain beside that code in `Vendor/GLFW` and
`Vendor/ImGui`. Review them before selecting additional vendor files for a
binary distribution.

## Assets

The Kenney tree in `ThirdPartyScenes/Kenney/`, the ground textures in
`Assets/Terrain/Ground/`, and EZ-Tree's leaf pictures and the growth ported
from it for `Assets/Scenes/Horizon/Plants/` are other people's work. They are **not** covered by
`MIT-License.txt`, which applies to PillowFort's own code and text; each comes
under its own licence, below, and these notices go with any copy. No
endorsement by their authors is implied.

| Scene | In this repository | Author and source | Licence | What was changed |
| --- | --- | --- | --- | --- |
| Mini Arena tree | `ThirdPartyScenes/Kenney/` | "Mini Arena" by Kenney (www.kenney.nl), additional credit Tony Schär, 2024: `tree.glb`, `Textures/colormap.png` and `License.txt` from `sample/Mini Arena/` in the Godot "Starter Kit Basic Scene", <https://github.com/KenneyNL/Starter-Kit-Basic-Scene>, revision `a6927e6` | Creative Commons Zero (CC0), as `Kenney/source/License.txt` states | Converted from glTF to USD with `ThirdPartyScenes/convert_glb.py`: 35 palette shades reduced to four colours, scaled to 10 m, `LOD1` and `LOD2` added (Chapter 37 section 10) |
| Ground texture: Sand | `Assets/Terrain/Ground/Sand/` | "Ground 055 L" by ambientCG, <https://ambientcg.com/view?id=Ground055L>, downloaded 2026-10-11 | Creative Commons Zero (CC0 1.0) | 1K PNG colour, OpenGL normal and displacement, renamed `Color.png`, `Normal.png` and `Height.png`, otherwise unchanged; the demo tints the colour, stretches the height and packs it into the colour's alpha when it loads them, not in the files |
| Ground texture: Grass | `Assets/Terrain/Ground/Grass/` | "Grass 004" by ambientCG, made procedurally rather than photographed, <https://ambientcg.com/view?id=Grass004>, downloaded 2026-10-11 | Creative Commons Zero (CC0 1.0) | 1K PNG colour, OpenGL normal and displacement, renamed `Color.png`, `Normal.png` and `Height.png`, otherwise unchanged; the demo tints the colour, stretches the height and packs it into the colour's alpha when it loads them, not in the files |
| Ground texture: Soil | `Assets/Terrain/Ground/Soil/` | "Ground 048" by ambientCG, <https://ambientcg.com/view?id=Ground048>, downloaded 2026-10-11 | Creative Commons Zero (CC0 1.0) | 1K PNG colour, OpenGL normal and displacement, renamed `Color.png`, `Normal.png` and `Height.png`, otherwise unchanged; the demo tints the colour, stretches the height and packs it into the colour's alpha when it loads them, not in the files |
| Ground texture: Scree | `Assets/Terrain/Ground/Scree/` | "Gray Rocks" by Dimitrios Savva, Poly Haven, <https://polyhaven.com/a/gray_rocks>, downloaded 2026-10-11 | Creative Commons Zero (CC0 1.0) | 1K PNG colour, OpenGL normal and displacement, renamed `Color.png`, `Normal.png` and `Height.png`, otherwise unchanged; the demo tints the colour, stretches the height and packs it into the colour's alpha when it loads them, not in the files |
| Ground texture: Rock | `Assets/Terrain/Ground/Rock/` | "Rock 045" by ambientCG, <https://ambientcg.com/view?id=Rock045>, downloaded 2026-10-11 | Creative Commons Zero (CC0 1.0) | 1K PNG colour, OpenGL normal and displacement, renamed `Color.png`, `Normal.png` and `Height.png`, otherwise unchanged; the demo tints the colour, stretches the height and packs it into the colour's alpha when it loads them, not in the files |
| Ground texture: Snow | `Assets/Terrain/Ground/Snow/` | "Snow 006" by ambientCG, <https://ambientcg.com/view?id=Snow006>, downloaded 2026-10-11 | Creative Commons Zero (CC0 1.0) | 1K PNG colour, OpenGL normal and displacement, renamed `Color.png`, `Normal.png` and `Height.png`, otherwise unchanged; the demo tints the colour, stretches the height and packs it into the colour's alpha when it loads them, not in the files |
| EZ-Tree's leaf pictures | `Assets/Scenes/Horizon/Plants/Textures/oak.png`, `pine.png`, `ash.png` | From *EZ-Tree* by Daniel Greenheck, <https://github.com/dgreenheck/ez-tree>, `src/app/public/textures/leaves/` at commit `dcf309bd86bd521083d9c70f01f2de45fdc7c457`. EZ-Tree does not say who took the photographs. A question about them, <https://github.com/dgreenheck/ez-tree/issues/30>, was still open on 2026-12-25 | MIT, as EZ-Tree's `src/app/public/textures/LICENSE.md` says of these pictures. EZ-Tree's `LICENSE`, unchanged, is `Assets/Scenes/Horizon/Plants/Textures/LICENSE.txt` | Unchanged |
| EZ-Tree's growth, ported | `Assets/Scenes/make_horizon_plants.py`, and the five plant files it writes in `Assets/Scenes/Horizon/Plants/` | Daniel Greenheck, *EZ-Tree*, `src/lib/tree.js` and `options.js` at commit `dcf309bd86bd521083d9c70f01f2de45fdc7c457`, with its presets `oak_medium`, `pine_medium` and `bush_1` | MIT; the notice is in the script's header and `Plants/Textures/LICENSE.txt` | Written in Python from reading `tree.js`: the growth, the leaf cards and their levels, with the three presets cut down; not seed for seed. The fern's and the flower's pictures are drawn by the script |

`Assets/Scenes/CornellBox.usda` is PillowFort's own, written by
`Assets/Scenes/make_cornell_box.py`. The room's measurements and the camera are
those that Cornell University's Program of Computer Graphics published. Cornell
measured the colours and the lamp as spectra; the RGB numbers here are the ones
in common use for this scene.

## Code from others

| Code | In this repository | Author and source | Licence | What was changed |
| --- | --- | --- | --- | --- |
| AgX's short form: the two matrices, the 16.5-stop range and the polynomial | `agx`, printed in `docs/Tutorial/59-Exposure-That-Adapts.md`, section 2, for `Shaders/Composite/Composite.frag.glsl` | Benjamin Wrensch, "Minimal AgX Implementation", 2023, after Troy Sobotka's AgX; read from the copy at <https://gist.github.com/Sam-Izdat/c1f7ea42a778a10754f1aa167ebf7f35>, because the author's page no longer answered on 2026-12-22 | MIT, below | Written into one function; a contrast of 1.1 and a saturation of 1.25 added between the curve and the second matrix |
| An older camera | `Source/PillowFort/VulkanGraphics/Camera/Camera.h` and `Camera.cpp`; six lines of it are printed in `docs/Tutorial/10-Cameras-And-Depth.md`, section 2 | From Gary Herron's course code. Both files say "Copyright (c) 2026 Gary Herron" | None is stated. `MIT-License.txt` does not cover these two files | Adapted to this engine by Gary Yang |

```text
MIT License

Copyright (c) 2024 Missing Deadlines (Benjamin Wrensch)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Premake license

Copyright (c) 2003-2022 Jess Perkins and individual contributors.
All rights reserved.

Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.
3. Neither the name of Premake nor the names of its contributors may be used to
   endorse or promote products derived from this software without specific
   prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR
ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

## GLFW license

Copyright (c) 2002-2006 Marcus Geelnard

Copyright (c) 2006-2019 Camilla Löwy

This software is provided 'as-is', without any express or implied warranty. In
no event will the authors be held liable for any damages arising from the use
of this software.

Permission is granted to anyone to use this software for any purpose, including
commercial applications, and to alter it and redistribute it freely, subject
to the following restrictions:

1. The origin of this software must not be misrepresented; you must not claim
   that you wrote the original software. If you use this software in a product,
   an acknowledgment in the product documentation would be appreciated but is
   not required.
2. Altered source versions must be plainly marked as such, and must not be
   misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.

## Dear ImGui license

The MIT License (MIT)

Copyright (c) 2014-2026 Omar Cornut

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
the Software, and to permit persons to whom the Software is furnished to do so,
subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
