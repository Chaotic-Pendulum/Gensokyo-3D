<div align="center">

<a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0"><img src="Gallery/banner.jpg" width="100%" alt="Gensokyo 3D · 幻想乡 3D"></a>

<br>

### Zero Hand-Modeled Assets · All of Touhou's Gensokyo, Built in 3D by [GPT-6.3 Astra](https://openai.com/index/introducing-gpt-6-3-astra/)

Fly from Hakurei Shrine and the Human Village all the way to the Scarlet Devil Mansion and the Lunar Capital — **33 connected regions**, **2,863 enterable rooms**, **35 Blender projects**, and a real-time Windows explorer, all open-sourced.

<p><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/stargazers"><img src="Gallery/star-en.svg" alt="⭐ Enjoy this project? Click Star at the top right to support us and get notified as new scenes land ⭐" width="760"></a></p>

**[▶ Watch 3-Min 4K Short Film](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)**　｜　**[⬇ Download Windows Explorer](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.6/Play-Gensokyo.exe)**　｜　**[🗺 Download Blender Projects](Scenes/README.md)**　｜　**[简体中文](README.md)**　｜　**[日本語](README_JA.md)**

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
![Blender 5.2.1](https://img.shields.io/badge/Blender-5.2.1-orange)
![Windows 10/11](https://img.shields.io/badge/Windows-10%20%2F%2011-0078D6)
[![Made with GPT-6.3 Astra](https://img.shields.io/badge/Made_with-GPT--6.3_Astra-10A37F)](#how-it-was-built)
[![Stars](https://img.shields.io/github/stars/Chaotic-Pendulum/Gensokyo-3D?style=social)](https://github.com/Chaotic-Pendulum/Gensokyo-3D/stargazers)

[![X @jinrui_chen1](https://img.shields.io/badge/X-@jinrui__chen1-000000?logo=x&logoColor=white)](https://x.com/intent/follow?screen_name=jinrui_chen1)
[![Bilibili ClayChallen](https://img.shields.io/badge/Bilibili-ClayChallen-00A1D6?logo=bilibili&logoColor=white)](https://space.bilibili.com/3546794365553243)
[![Xiaohongshu](https://img.shields.io/badge/Xiaohongshu-Follow-FF2442?logo=xiaohongshu&logoColor=white)](https://www.xiaohongshu.com/user/profile/69aba098000000003402d1c5)

</div>

https://github.com/user-attachments/assets/d90c6b98-1a29-41f4-97be-72c7412b3ff3

## Download & Usage

> 🔧 **Windows Explorer updated to `1.1.6`**: Includes the generic x86-64 CPU launch fix, defaults out-of-the-box to the *Smooth* quality preset (~30 FPS even on iGPUs), and adds `15 m/s` default flight, mouse-wheel speed tuning in both flight and walk, `Space` double-jumping with sloped-grass anti-clipping, and seamless walking/flight across realm barriers without dropping under bridges. **Existing players only need to replace [`Play-Gensokyo.exe`](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.6/Play-Gensokyo.exe) (4.6 MB)** — keep your existing 8 `.pak` packs.

| Deliverable | Where to Get It | Environment & Fidelity |
|:--|:--|:--|
| **🎬 4K Short Film *Before the Petals Fall*** | Download the [single-file 4K edition](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/film-4k-v1.0/Gensokyo-Before-the-Petals-Fall-4K.mp4) (3m 20s, rendered offline in Cycles from the full Blender projects; 2.7 GB H.264 master on the [release page](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)) | 435 MB · Plays directly on any HEVC-capable phone or PC |
| **🧱 Full-Fidelity Blender Projects**<br><sub>(As seen in the video & gallery)</sub> | Try the smallest pack [Trojan Green Asteroid](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W22-Trojan-Green-Asteroid.zip) first, or click any preview below to download by location ([all 35 packages](Scenes/README.md)) | From 29.6 MiB · **Full high-poly geometry & Cycles lighting shown in the film** · Requires **Blender 5.2.1** (older versions such as 4.x crash when opening these files) |
| **🕹️ Windows Real-Time Explorer**<br><sub>(Lightweight build)</sub> | Download the launcher & client [Play-Gensokyo.exe](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.6/Play-Gensokyo.exe) (4.6 MB) into an empty folder, double-click, and hit **准备并进入** to auto-download the 8 `.pak` packs (10.6 GiB) — **these 8 `.pak` split volumes ALREADY contain the entire 33-region world + all 2,863 interiors (split into 8 parts solely for GitHub's 2 GB file limit; all 8 are required)**; or pre-download `.pak` files from the [release page](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/skywalk-v1.1.1) and click **选择资源包目录** | Win 10/11 x64 · D3D11 GPU · Tested on an AMD Radeon 780M iGPU laptop (32 GB RAM): ~30 FPS at default *Smooth* quality (`F` cycles *Light* ~48 FPS / *Cinema* ~18 FPS) · **Simplified LOD meshes & pre-baked lighting for smooth real-time flight across all 33 regions; for the unreduced high-poly models & Cycles materials seen in the film, download the 35 full-fidelity Blender project packs above** |

### 🕹️ 5-Minute Quick Start (Windows Explorer)

> 💡 **Feels small or like a miniature diorama when flying fast? Use these 3 keys to unlock the true scale**:
> - **Press `T` to walk at human eye-height (`1.66 m/s`)**: High-speed flight crosses an entire hillside in seconds — press **`T` to land on foot** and climb staircases or stroll through courtyards at real human scale.
> - **Press `L` to visit 2,863 room interiors**: Press **`L` in any region to open the Room Directory** (Former Capital 1,917 rooms / Animal Realm 224 / Human Village 199 / Youkai Mountain 122 / Scarlet Devil Mansion 103). **Click any room name to jump straight inside** (hold `Shift` + click to glide in along the outdoor footpath; **press `T` once inside to walk slowly without clipping through walls**, and `Backspace` to return).
> - **Press `Tab` & `N → B` to explore all 33 regions**: Press **`Tab`** for the full 33-region world map, and **`N → B`** to cross 25 pairs of realm barriers into the Netherworld, Lunar Capital, Heaven, and classic Makai.

1. **Install & First Launch**: Put [`Play-Gensokyo.exe`](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.6/Play-Gensokyo.exe) in an empty folder (reserve **37 GiB** of free disk space) and double-click it.
   - If **"Windows protected your PC"** pops up → click **"More info" → "Run anyway"** (we do not have a paid code-signing certificate, so SmartScreen prompts on first launch).
   - Click **准备并进入** (*Prepare & Enter*). Your browser will download the 8 `.pak` asset packs (10.6 GiB total), then the app automatically verifies and unpacks them (~3–5 min on first install) before spawning you at Hakurei Shrine. Subsequent launches work completely offline — **expect ~30 seconds to 2.5 minutes on the loading screen** while 33 regions index from SSD (it is not frozen; wait for the bar to finish).
2. **First Moves Inside Gensokyo** (spawning at Hakurei Shrine):
   - **Look, Fly & Wheel Speed**: Hold **left/right mouse button + drag** to look around, `W A S D` to move, `Space` up, `Q` down, `Shift` for 3× boost. Default flight speed is **`15 m/s`**; **scroll the mouse wheel** across 10 speed gears (`1–720 m/s`). Free flight disables wall collision for roof/mountain traversal — if you scroll too fast and fly through terrain, **roll the wheel down to slow down**, press **`R`** to reset to the region start, or press **`T`** to snap back onto solid ground.
   - **Solid Ground Walk & Double Jump (`T` / `Space`)**: Press **`T`** to land and walk on foot with ground & rock/wall collision (if you accidentally flew underground, pressing `T` automatically pops you back onto the surface above). Default walk speed is **`1.66 m/s`** (hold `Shift` for **`3.94 m/s`** fast walk, and **scroll the mouse wheel** to fine-tune walking pace); press **`Space` to jump** (double-press **`Space`** for a double-jump over tall rocks), and press **`T`** whenever you want to return to free flight.
   - **Jump Across 33 Regions**: Press **`Tab`** to open the world map, then click any location (or select with arrow keys and press `Enter`) to fly there.
   - **Cross Realm Barriers**: Press **`N`** to highlight a nearby barrier → **`B`** to warp in front of the gate → walk or fly forward with `W` (or press `E`; walking mode is preserved across ground barriers).
   - **Enter Rooms via Directory (2,863 interiors)**: Press **`L`** to open the room directory for the current region (type to filter, `Tab` to switch tabs), click any room name to jump straight inside, or hold `Shift` + click to follow the outdoor footpath in; press **`T`** inside to walk around at room scale, and **`Backspace`** to return.
   - **Guided Scenic Cruise**: Press number keys **`1`–`9`** for 9 preset cross-region flight routes (e.g. `1` cruises from Human Village back to Hakurei Shrine along the Eastern Foothills); use the **mouse wheel** to adjust speed and **`X`** to retake manual control.
   - **Quality Presets / Key Help**: Launches in *Smooth* quality by default; press **`F`** in-game to cycle through all 4 presets (*Light / Smooth / Fine / Cinema* — switch up to *Fine / Cinema* on dedicated GPUs, or down to *Light* on iGPUs); press **`P`** for FPS stats and **`H`** anytime for the key overlay.

<details>
<summary><b>⌨️ Expand: Full Key Reference & Blender Opening Tips</b></summary>

<br>

**First route in the Explorer**: You spawn at Hakurei Shrine. Press `J` to reset to the main camera → press `Tab` to open the map and select *Human Village* (人间之里) → press `1` to cruise back to the shrine along the Eastern Foothills trail. On lower-end GPUs, launch with `./Play-Gensokyo.exe --quality 1 --fps 30`. Troubleshooting and portable copy notes are in [Engine/README](Engine/README.md) (in-app UI is currently in Chinese).

| Action | Key |
|:--|:--|
| Look around, move | Hold mouse button + drag, W A S D |
| Adjust speed (10 flight gears / 6 walk gears) | Mouse wheel (default: 15 m/s flight, 1.66 m/s walk) |
| Flight ascend / descend / sprint | Space (up), Q or Ctrl (down), Shift (sprint / 3.94 m/s fast walk) |
| Toggle flight ↔ walk / Jump on foot | T (toggle flight ↔ walk & underground rescue), Space (jump / double-jump on foot) |
| Map, camera presets, room directory, reset start | Tab, K, L, R |
| Locate nearby barrier, cross realm | N, B, then fly forward (or E) |
| Quality preset, FPS stats, key help | F, P, H |

**Blender tips**: Switch to Solid shading first on heavy scenes to inspect spatial layout, press Numpad `0` for the active camera, and `F12` to render (no embedded scripts need to be executed). To inspect a continuous overland trail, download `Human Village`, `Eastern Foothills`, and `Hakurei Shrine` together.

</details>

## All 33 Scenes (Click Any Image to Download `.blend` Zip)

<table>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/01-Hakurei-Shrine.zip"><img src="Gallery/scenes/01.jpg" alt="Hakurei Shrine & Eastern Ridge"></a><br><sub><b>01</b>　Hakurei Shrine & Eastern Ridge</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/02-Human-Village.zip"><img src="Gallery/scenes/02.jpg" alt="Human Village & Farmlands"></a><br><sub><b>02</b>　Human Village & Farmlands</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/03-Misty-Lake.zip"><img src="Gallery/scenes/03.jpg" alt="Misty Lake & Scarlet Devil Mansion"></a><br><sub><b>03</b>　Misty Lake & Scarlet Devil Mansion</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/04-Youkai-Mountain.zip"><img src="Gallery/scenes/04.jpg" alt="Youkai Mountain & Moriya Shrine"></a><br><sub><b>04</b>　Youkai Mountain & Moriya Shrine</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/05-Forest-of-Magic.zip"><img src="Gallery/scenes/05.jpg" alt="Forest of Magic & Western Border"></a><br><sub><b>05</b>　Forest of Magic & Western Border</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/06-Bamboo-Forest.zip"><img src="Gallery/scenes/06.jpg" alt="Bamboo Forest of the Lost & Eientei"></a><br><sub><b>06</b>　Bamboo Forest of the Lost & Eientei</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/07-Garden-of-the-Sun.zip"><img src="Gallery/scenes/07.jpg" alt="Garden of the Sun & Hills"></a><br><sub><b>07</b>　Garden of the Sun & Hills</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/08-Myouren-Temple.zip"><img src="Gallery/scenes/08.jpg" alt="Myouren Temple & Great Mausoleum"></a><br><sub><b>08</b>　Myouren Temple & Great Mausoleum</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/09-Former-Hell.zip"><img src="Gallery/scenes/09.jpg" alt="Former Hell, Old Capital & Chireiden"></a><br><sub><b>09</b>　Former Hell, Old Capital & Chireiden</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/10-Netherworld.zip"><img src="Gallery/scenes/10.jpg" alt="Netherworld & Hakugyokurou"></a><br><sub><b>10</b>　Netherworld & Hakugyokurou</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W11-Shining-Needle-Castle.zip"><img src="Gallery/scenes/W11.jpg" alt="Shining Needle Castle & High Sky"></a><br><sub><b>11</b>　Shining Needle Castle & High Sky</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W12-Sanzu-River.zip"><img src="Gallery/scenes/W12.jpg" alt="Sanzu River & Higan"></a><br><sub><b>12</b>　Sanzu River & Higan</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W13-Heaven.zip"><img src="Gallery/scenes/W13.jpg" alt="Heaven & Sea of Clouds"></a><br><sub><b>13</b>　Heaven & Sea of Clouds</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W14-Senkai.zip"><img src="Gallery/scenes/W14.jpg" alt="Senkai & Hermit Grounds"></a><br><sub><b>14</b>　Senkai & Hermit Grounds</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W15-Hell-and-Animal-Realm.zip"><img src="Gallery/scenes/W15.jpg" alt="Hell & Animal Realm"></a><br><sub><b>15</b>　Hell & Animal Realm</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W16-Lunar-Capital.zip"><img src="Gallery/scenes/W16.jpg" alt="Lunar Capital & Sea of Tranquility"></a><br><sub><b>16</b>　Lunar Capital & Sea of Tranquility</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W17-Dream-World.zip"><img src="Gallery/scenes/W17.jpg" alt="Dream World"></a><br><sub><b>17</b>　Dream World</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W18-Land-of-the-Back-Door.zip"><img src="Gallery/scenes/W18.jpg" alt="Land of the Back Door"></a><br><sub><b>18</b>　Land of the Back Door</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W19-Makai-and-Hokkai.zip"><img src="Gallery/scenes/W19.jpg" alt="Makai & Hokkai"></a><br><sub><b>19</b>　Makai & Hokkai</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W20-Yakumo-Residence.zip"><img src="Gallery/scenes/W20.jpg" alt="Yakumo Residence & Border"></a><br><sub><b>20</b>　Yakumo Residence & Border</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W21-Outside-World.zip"><img src="Gallery/scenes/W21.jpg" alt="Outside World & Secret Sealing"></a><br><sub><b>21</b>　Outside World & Secret Sealing</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W22-Trojan-Green-Asteroid.zip"><img src="Gallery/scenes/W22.jpg" alt="Trojan Green Asteroid (Torifune)"></a><br><sub><b>22</b>　Trojan Green Asteroid (Torifune)</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W23-Primate-Spirit-Garden.zip"><img src="Gallery/scenes/W23.jpg" alt="Primate Spirit Garden"></a><br><sub><b>23</b>　Primate Spirit Garden</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W24-Fantasy-World.zip"><img src="Gallery/scenes/W24.jpg" alt="Fantasy World & Mugenkan"></a><br><sub><b>24</b>　Fantasy World & Mugenkan</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W25-Eastern-Land.zip"><img src="Gallery/scenes/W25.jpg" alt="PC-98 Eastern Land & Genmukai"></a><br><sub><b>25</b>　PC-98 Eastern Land & Genmukai</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W26-Pandemonium.zip"><img src="Gallery/scenes/W26.jpg" alt="PC-98 Makai & Pandemonium"></a><br><sub><b>26</b>　PC-98 Makai & Pandemonium</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W27-Classic-Hell.zip"><img src="Gallery/scenes/W27.jpg" alt="PC-98 Classic Hell"></a><br><sub><b>27</b>　PC-98 Classic Hell</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/13-Eastern-Foothills.zip"><img src="Gallery/scenes/13.jpg" alt="Eastern Foothills Trail"></a><br><sub><b>28</b>　Eastern Foothills Trail</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/14-Western-Woodlands.zip"><img src="Gallery/scenes/14.jpg" alt="Western Woodlands & Lakeshore"></a><br><sub><b>29</b>　Western Woodlands & Lakeshore</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/15-Southern-Fields.zip"><img src="Gallery/scenes/15.jpg" alt="Southern Fields & Bamboo Path"></a><br><sub><b>30</b>　Southern Fields & Bamboo Path</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/16-Underground-Passage.zip"><img src="Gallery/scenes/16.jpg" alt="Wind Cave & Underground Passage"></a><br><sub><b>31</b>　Wind Cave & Underground Passage</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/17-Temple-Approach.zip"><img src="Gallery/scenes/17.jpg" alt="Northern Suburbs & Temple Approach"></a><br><sub><b>32</b>　Northern Suburbs & Temple Approach</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/basin-Chozubachi.zip"><img src="Gallery/scenes/basin.jpg" alt="Forest Chozubachi (Water Basin)"></a><br><sub><b>33</b>　Forest Chozubachi (Water Basin)</sub></td>
</tr>
</table>

<sub>Click any thumbnail to download its standalone `.zip` project. Two shared asset libraries (`Botanical Library` and `Terrain Junctions`) bring the total to 35 packages — full manifest and SHA-256 checksums in [Scenes/README](Scenes/README.md).</sub>

| Module | Scale & Entry |
|:--|:--|
| **Blender Projects** | 27 main regions + 5 connecting terrains + 2 shared libraries + 1 close-up scene = 35 ZIPs (5.80 GiB), [browse & download](Scenes/README.md) |
| **Windows Explorer** | Continuous flight & walking across 33 regions, 25 barrier pairs, 2,863 enterable rooms & facilities, dynamic lighting, [manual & build guide](Engine/README.md) |
| **Short Film *Before the Petals Fall*** | 76 shots, 4,800 frames, 3840 × 1728 at 24 fps; [`Cinematic/cut.py`](Cinematic/cut.py) reproduces individual frames by shot and frame number |
| **Source Code** | [Procedural Modeling `Generators/`](Generators/), [Real-Time Engine `Engine/`](Engine/), [Camera Rigs `Cinematic/`](Cinematic/), [Verification Tools `Tools/`](Tools/) |

## How It Was Built

We generated a few concept images early on to settle the tone of each region. Every procedural modeling script, the C++ / Direct3D 11 real-time viewer, and all 76 camera rigs for the short film were written by GPT-6.3 Astra. All buildings and terrain are generated directly from code, paired with CC0 PBR textures and HDRIs from [Poly Haven](https://polyhaven.com/) — zero hand-modeled geometry.

The repo includes two zero-dependency Python standard-library generators you can run right away to export `.obj` meshes:

```sh
python Generators/torifune/export.py shrine shrine.obj   # Export Torifune Shrine: timber frame, lanterns & shimenawa
python Generators/torifune/export.py fig fig.obj         # Export greenhouse strangler fig: trunk, aerial roots & foliage
```

More scripts: [Terrain seam & elevation tests](Generators/terrain/terrain.py)　·　[Reproduce any frame of *Before the Petals Fall*](Cinematic/)　·　[Build the Windows Explorer from source](Engine/README.md#开发说明)

## Known Limitations & Feedback

This is the `v0.1.0` initial release; a few known boundaries up front:

- **Layout & architectural choices**: Relative locations, terrain scale, and interior structures reflect our own spatial design rather than strict canon research. If a spot conflicts with official Touhou lore, feel free to open an [Issue](https://github.com/Chaotic-Pendulum/Gensokyo-3D/issues/new) with screenshots or source references.
- **Legacy corridor scene omitted from zips**: 7 shots in the short film (shots 20–22, 43–44, 51, 66) rely on an older Mirror-Water Corridor build that is not bundled in the `v0.1.0` `.blend` archives, though the converted space is walkable inside the Windows Explorer.
- **"Windows protected your PC" prompt on first launch**: Because the binary is not signed with a commercial code-signing certificate, Windows SmartScreen flags it on first run — click "More info → Run anyway". Full engine source is available under [`Engine/`](Engine/) if you prefer to audit and build from source with Python + Zig.
- **Double-click does nothing, slow loading, or low FPS**: First confirm you downloaded `1.1.6` (which includes the generic x86-64 CPU fix for processors without AVX-512 and defaults to *Smooth* quality), and try launching with `./Play-Gensokyo.exe --quality 1 --fps 30` or pressing `F` in-game. On our test laptop (AMD Radeon 780M iGPU, 32 GB RAM), the process uses up to ~8.7 GB RAM plus ~7.9 GB shared system memory as VRAM.
- **Platform & bug reports**: The explorer currently targets 64-bit Windows 10/11 (in-app UI is in Chinese). If crashes or checksum errors persist, please open an [Issue](https://github.com/Chaotic-Pendulum/Gensokyo-3D/issues/new) with your CPU, GPU, RAM size, Windows version, and `--repair` console output; Pull Requests are welcome.

## License & Rights

- Source code and original team creations in this repository are released under the [MIT License](LICENSE).
- *Touhou Project* worldbuilding, characters, place names, and original music belong to ZUN (Team Shanghai Alice). This is an unofficial fan work — please also follow the [Touhou Project derivative work guidelines](https://touhou-project.news/guideline/) for any secondary use.
- Scene materials come from Poly Haven (CC0), embedded fonts use SIL Open Font License 1.1, and music arrangement / foley credits are listed on the [short film release page](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0). See [NOTICE.md](NOTICE.md) for the item-by-item manifest.

Built by [Chaotic Pendulum (混沌摆科技)](https://github.com/Chaotic-Pendulum).
