<div align="center">

<a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0"><img src="Gallery/banner.jpg" width="100%" alt="幻想乡 3D · Gensokyo"></a>

<br>

**我们让 [GPT-6.3 Astra](https://openai.com/index/introducing-gpt-6-3-astra/) 写代码，用程序化建模搭出了东方幻想乡。全图 33 处区域都能飞进去逛，35 个 Blender 工程开放下载。**

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
![Blender 5.2.1](https://img.shields.io/badge/Blender-5.2.1-orange)
![Windows 10/11](https://img.shields.io/badge/Windows-10%20%2F%2011-0078D6)
[![Made with GPT-6.3 Astra](https://img.shields.io/badge/Made_with-GPT--6.3_Astra-10A37F)](#制作过程)
[![Stars](https://img.shields.io/github/stars/Chaotic-Pendulum/Gensokyo-3D?style=social)](https://github.com/Chaotic-Pendulum/Gensokyo-3D/stargazers)

[![X @jinrui_chen1](https://img.shields.io/badge/X-@jinrui__chen1-000000?logo=x&logoColor=white)](https://x.com/intent/follow?screen_name=jinrui_chen1)
[![B站 ClayChallen](https://img.shields.io/badge/B%E7%AB%99-ClayChallen-00A1D6?logo=bilibili&logoColor=white)](https://space.bilibili.com/3546794365553243)
[![小红书](https://img.shields.io/badge/%E5%B0%8F%E7%BA%A2%E4%B9%A6-%E5%85%B3%E6%B3%A8-FF2442?logo=xiaohongshu&logoColor=white)](https://www.xiaohongshu.com/user/profile/69aba098000000003402d1c5)

**[▶ 看 3 分钟短片](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)**　｜　**[⬇ 下载 Windows 漫游版](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.1/Play-Gensokyo.exe)**　｜　**[🗺 按地点下载工程](Scenes/README.md)**　｜　**[English](#english)**

</div>

<!-- VIDEO -->

从博丽神社、人间之里、红魔馆、妖怪之山、永远亭、地灵殿、白玉楼，一直到月之都与旧作魔界，33 处区域连成一张连续的世界地图。地表与地下靠山道、水路衔接，异界之间通过 25 对结界往来，共有 2,863 处房间和设施可以推门进去。

## 快速上手

- **看 4K 短片《花落之前》**（3 分 20 秒）：直接下载 [单文件 4K 版](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/film-4k-v1.0/Gensokyo-Before-the-Petals-Fall-4K.mp4)（435 MB，HEVC 编码，支持 HEVC 的手机或电脑可直接播放；H.264 分卷原片见[短片发行页](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)）。
- **跑 Windows 漫游版**：下载 [Play-Gensokyo.exe](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.1/Play-Gensokyo.exe)，放到打算存游戏的文件夹里，双击点 **准备并进入**。首次启动会用默认浏览器拉取约 10.6 GiB 资源包，校验解包后离线可玩。需要 Windows 10/11 x64、Direct3D 11 显卡，同盘下载加安装建议留出 **37 GiB** 空间。
- **拆 Blender 场景工程**：先拿体积最小的 [W22 鸟船遗迹](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W22-Trojan-Green-Asteroid.zip)（29.6 MiB）试手，解压后用 **Blender 5.2.1** 打开 `.blend` 即可。

### 漫游版按键与路线

起点在博丽神社。按 **J** 回到主机位，按 **Tab** 打开舆图选中人间之里，再按 **1** 就能顺着东麓山道一路飞回神社。

| 操作 | 按键 |
|:--|:--|
| 环视、移动 | 按住鼠标拖动、W A S D |
| 上升、下降、加速 | 空格、Q、Shift |
| 飞行 / 步行切换 | T |
| 舆图、机位、门牌 | Tab、K、L |
| 找结界、穿越 | N、B，然后向前飞 |
| 画质、帮助 | F、H |

显卡吃力时在终端跑 `./Play-Gensokyo.exe --quality 1 --fps 30` 降档启动。完整按键、资源修复与多机拷贝见 [Engine/README](Engine/README.md)。

### Blender 打开说明

大场景建议先切实体模式看空间关系，按小键盘 **0** 切进相机视角，**F12** 渲染。看模型和出图都不需要运行内嵌脚本。全套工程统一采用米制、Z 轴向上；想拼一条连续的地面山路，可以把 `02 人类村落`、`13 东麓山道` 和 `01 博丽神社` 一起下回来对照。

## 场景与工程一览

<table>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/01-Hakurei-Shrine.zip"><img src="Gallery/scenes/01.jpg" alt="01 博丽神社与东部山境"></a><br><sub><b>01</b>　博丽神社与东部山境</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/02-Human-Village.zip"><img src="Gallery/scenes/02.jpg" alt="02 人类村落与田园"></a><br><sub><b>02</b>　人类村落与田园</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/03-Misty-Lake.zip"><img src="Gallery/scenes/03.jpg" alt="03 雾之湖与红魔馆"></a><br><sub><b>03</b>　雾之湖与红魔馆</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/04-Youkai-Mountain.zip"><img src="Gallery/scenes/04.jpg" alt="04 妖怪之山与守矢神社"></a><br><sub><b>04</b>　妖怪之山与守矢神社</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/05-Forest-of-Magic.zip"><img src="Gallery/scenes/05.jpg" alt="05 魔法森林与西侧边界"></a><br><sub><b>05</b>　魔法森林与西侧边界</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/06-Bamboo-Forest.zip"><img src="Gallery/scenes/06.jpg" alt="06 迷途竹林与永远亭"></a><br><sub><b>06</b>　迷途竹林与永远亭</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/07-Garden-of-the-Sun.zip"><img src="Gallery/scenes/07.jpg" alt="07 太阳花田与山野"></a><br><sub><b>07</b>　太阳花田与山野</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/08-Myouren-Temple.zip"><img src="Gallery/scenes/08.jpg" alt="08 命莲寺与地下大祀庙"></a><br><sub><b>08</b>　命莲寺与地下大祀庙</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/09-Former-Hell.zip"><img src="Gallery/scenes/09.jpg" alt="09 旧地狱、旧都与地灵殿"></a><br><sub><b>09</b>　旧地狱、旧都与地灵殿</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/10-Netherworld.zip"><img src="Gallery/scenes/10.jpg" alt="10 冥界与白玉楼"></a><br><sub><b>10</b>　冥界与白玉楼</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W11-Shining-Needle-Castle.zip"><img src="Gallery/scenes/W11.jpg" alt="W11 辉针城与高空"></a><br><sub><b>W11</b>　辉针城与高空</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W12-Sanzu-River.zip"><img src="Gallery/scenes/W12.jpg" alt="W12 三途河与彼岸"></a><br><sub><b>W12</b>　三途河与彼岸</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W13-Heaven.zip"><img src="Gallery/scenes/W13.jpg" alt="W13 天界与玄云海"></a><br><sub><b>W13</b>　天界与玄云海</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W14-Senkai.zip"><img src="Gallery/scenes/W14.jpg" alt="W14 仙界与修行地"></a><br><sub><b>W14</b>　仙界与修行地</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W15-Hell-and-Animal-Realm.zip"><img src="Gallery/scenes/W15.jpg" alt="W15 现地狱与畜生界"></a><br><sub><b>W15</b>　现地狱与畜生界</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W16-Lunar-Capital.zip"><img src="Gallery/scenes/W16.jpg" alt="W16 月之都与静海"></a><br><sub><b>W16</b>　月之都与静海</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W17-Dream-World.zip"><img src="Gallery/scenes/W17.jpg" alt="W17 梦境世界"></a><br><sub><b>W17</b>　梦境世界</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W18-Land-of-the-Back-Door.zip"><img src="Gallery/scenes/W18.jpg" alt="W18 后户之国"></a><br><sub><b>W18</b>　后户之国</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W19-Makai-and-Hokkai.zip"><img src="Gallery/scenes/W19.jpg" alt="W19 魔界与法界"></a><br><sub><b>W19</b>　魔界与法界</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W20-Yakumo-Residence.zip"><img src="Gallery/scenes/W20.jpg" alt="W20 八云邸与边界异景"></a><br><sub><b>W20</b>　八云邸与边界异景</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W21-Outside-World.zip"><img src="Gallery/scenes/W21.jpg" alt="W21 外界与秘封行旅"></a><br><sub><b>W21</b>　外界与秘封行旅</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W22-Trojan-Green-Asteroid.zip"><img src="Gallery/scenes/W22.jpg" alt="W22 鸟船遗迹"></a><br><sub><b>W22</b>　鸟船遗迹</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W23-Primate-Spirit-Garden.zip"><img src="Gallery/scenes/W23.jpg" alt="W23 灵长新益京"></a><br><sub><b>W23</b>　灵长新益京</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W24-Fantasy-World.zip"><img src="Gallery/scenes/W24.jpg" alt="W24 梦幻世界与梦幻馆"></a><br><sub><b>W24</b>　梦幻世界与梦幻馆</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W25-Eastern-Land.zip"><img src="Gallery/scenes/W25.jpg" alt="W25 旧作东之国与幻梦界"></a><br><sub><b>W25</b>　旧作东之国与幻梦界</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W26-Pandemonium.zip"><img src="Gallery/scenes/W26.jpg" alt="W26 旧作魔界与万魔殿"></a><br><sub><b>W26</b>　旧作魔界与万魔殿</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W27-Classic-Hell.zip"><img src="Gallery/scenes/W27.jpg" alt="W27 旧作地狱"></a><br><sub><b>W27</b>　旧作地狱</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/13-Eastern-Foothills.zip"><img src="Gallery/scenes/13.jpg" alt="13 东麓山道与山脚"></a><br><sub><b>13</b>　东麓山道与山脚</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/14-Western-Woodlands.zip"><img src="Gallery/scenes/14.jpg" alt="14 西境林路与湖岸"></a><br><sub><b>14</b>　西境林路与湖岸</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/15-Southern-Fields.zip"><img src="Gallery/scenes/15.jpg" alt="15 南境原野与竹径"></a><br><sub><b>15</b>　南境原野与竹径</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/16-Underground-Passage.zip"><img src="Gallery/scenes/16.jpg" alt="16 风穴与地底通道"></a><br><sub><b>16</b>　风穴与地底通道</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/17-Temple-Approach.zip"><img src="Gallery/scenes/17.jpg" alt="17 人里北郊与寺前参道"></a><br><sub><b>17</b>　人里北郊与寺前参道</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/basin-Chozubachi.zip"><img src="Gallery/scenes/basin.jpg" alt="basin 林下手水钵"></a><br><sub><b>basin</b>　林下手水钵</sub></td>
</tr>
</table>

<sub>点击任意图片即可下载对应的独立 `.zip` 工程包。另有 `11 林木与林下植被`、`12 水系道路与跨区衔接` 两个公共素材包，完整清单见 [Scenes/README](Scenes/README.md)。</sub>

| 模块 | 规模与入口 |
|:--|:--|
| **Blender 工程** | 27 组主景 + 5 段衔接地形 + 2 个素材包 + 1 个林下近景，共 35 个 ZIP（5.80 GiB），[按地点下载](Scenes/README.md) |
| **Windows 漫游版** | 33 处区域连续飞行与步行、25 对结界、2,863 处房间与设施、实时动态光影，[运行与编译手册](Engine/README.md) |
| **短片《花落之前》** | 76 个镜头、4,800 帧、3840 × 1728（24 fps），[剪辑表 `cut.py`](Cinematic/cut.py) 支持按镜号与帧号单帧复现 |
| **仓库源码** | [程序化建模 `Generators/`](Generators/)、[实时引擎 `Engine/`](Engine/)、[镜头脚本 `Cinematic/`](Cinematic/)、[校验工具 `Tools/`](Tools/) |

## 制作过程

前期我们先生成了几张概念图定下各区域的调性，后续所有的程序化建模脚本、C++ / D3D11 实时漫游引擎，以及短片里 76 个镜头的运镜代码，全部由 GPT-6.3 Astra 编写。全图建筑与地形均由代码直接生成，贴图与环境球采用 [Poly Haven](https://polyhaven.com/) 的 CC0 资产，全程没有人工手捏模型。

仓库里保留了两个只依赖 Python 标准库的独立生成示例，拉下代码就能直接跑出 `.obj` 模型：

```sh
python Generators/torifune/export.py shrine shrine.obj   # 导出天鸟船神社：木构、灯笼与注连绳
python Generators/torifune/export.py fig fig.obj         # 导出温室绞榕：主干、气生悬根与叶簇
```

进阶脚本：[地形接边与高差测试](Generators/terrain/terrain.py)　·　[单帧复现《花落之前》镜头](Cinematic/)　·　[从源码构建漫游版](Engine/README.md#开发说明)

## 已知局限与反馈

这是 `v0.1.0` 首版，有几处已知边界先摊开说明：

- **方位与建筑取舍**：各地点的相对方位、山川尺度和室内结构是我们自己的空间推演，不能当作原作地理考据；和官方设定对不上的地方，欢迎提 [Issue](https://github.com/Chaotic-Pendulum/Gensokyo-3D/issues/new) 附上原作截图或设定出处。
- **旧版工程未打包**：短片中 7 个镜头（第 20–22、43–44、51、66 镜）用到的镜水回廊依赖早期旧工程，未收入本次 `v0.1.0` 的 `.blend` 压缩包，但在 Windows 漫游版里可以正常走进去。
- **平台与性能**：漫游版目前只支持 Windows 10/11（中文界面），大区块加载速度与帧率吃显卡、内存和固态硬盘读写。遇到闪退或校验报错，提 Issue 时请带上显卡型号、系统版本和 `--repair` 的终端输出；代码改进直接提 Pull Request。

觉得这个项目有意思，欢迎点一颗 ⭐ Star；后续新场景和制作记录会在顶部的 X、B站和小红书账号同步。

## 许可与权利声明

- 本仓库源码与团队原创内容按 [MIT License](LICENSE) 开源。
- 《东方 Project》的世界观、角色、地名与原曲版权归 ZUN（上海爱丽丝幻乐团）所有。本项目为非官方同人作品，二次使用请同时遵守[东方 Project 二次创作指南](https://touhou-project.news/guideline/)。
- 场景材质取自 Poly Haven（CC0），工程内嵌字体遵循 SIL Open Font License 1.1，短片配乐改编与环境音效出处详见[短片发行页](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)，逐项资产清单见 [NOTICE.md](NOTICE.md)。

[混沌摆科技 Chaotic Pendulum](https://github.com/Chaotic-Pendulum) 出品。

---

<a id="english"></a>

## English

**Gensokyo 3D** is an unofficial Touhou Project fan work that connects 33 regions of Gensokyo into one continuous 3D world — from Hakurei Shrine, the Human Village, and the Scarlet Devil Mansion to Youkai Mountain, Former Hell, and the Lunar Capital. Surface roads and underground passages link the main map, 25 pairs of barriers connect the outer realms, and 2,863 rooms and facilities are open to walk into.

We generated a few concept images early on to settle the look of each area. Every procedural modeling script, the C++ / Direct3D 11 real-time viewer, and all 76 camera rigs for the short film were written by [GPT-6.3 Astra](https://openai.com/index/introducing-gpt-6-3-astra/), paired with CC0 PBR textures and HDRIs from [Poly Haven](https://polyhaven.com/). Nothing was modeled by hand.

### Quick Start

- **Watch the 4K short film (3:20)**: Download the single-file [4K HEVC MP4](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/film-4k-v1.0/Gensokyo-Before-the-Petals-Fall-4K.mp4) (435 MB), or grab the 2.7 GB H.264 split archive from the [film release](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0).
- **Explore on Windows**: Download [Play-Gensokyo.exe](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.1/Play-Gensokyo.exe), run it in the folder where you want the game stored, and click the top button (**准备并进入**). On first launch it downloads 8 asset packs (10.6 GiB) through your browser, verifies SHA-256 checksums, and runs offline afterwards. Requires 64-bit Windows 10/11, a Direct3D 11 GPU, and ~37 GiB of free disk space during setup.
- **Inspect the Blender files**: Start with the compact [W22 Trojan Green Asteroid](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W22-Trojan-Green-Asteroid.zip) pack (29.6 MiB) in **Blender 5.2.1** (metric, Z-up; no auto-run scripts required). All 35 scene archives (5.80 GiB total) are indexed in [Scenes/README.md](Scenes/README.md), or click any thumbnail in the gallery above.

**Viewer controls**: Hold mouse button + drag to look, `WASD` to move, `Space` / `Q` to ascend or descend, `Shift` to sprint, `T` to toggle flight/walk, `Tab` for the map, `K` for camera presets, `L` for room directory, `N` / `B` to locate barriers, `F` for quality presets, `H` for help. In-app UI is currently in Chinese.

### Notes & License

This is an initial `v0.1.0` release. Geography and architecture reflect our own spatial layout rather than strict canon, and 7 shots in the short film (shots 20–22, 43–44, 51, 66) rely on an older corridor build omitted from the `.blend` zips (still traversable in the Windows viewer). Spot a lore mismatch or a crash? Open an [Issue](https://github.com/Chaotic-Pendulum/Gensokyo-3D/issues/new) or send a PR. If you enjoy the project, drop a ⭐ Star and follow [@jinrui_chen1](https://x.com/jinrui_chen1) on X for build logs.

Code and original team work are released under the [MIT License](LICENSE). Touhou Project characters, locations, music, and worldbuilding belong to ZUN / Team Shanghai Alice — please follow the [Touhou Project derivative work guidelines](https://touhou-project.news/guideline/) for any reuse. Third-party CC0 and SIL OFL assets are documented in [NOTICE.md](NOTICE.md).
