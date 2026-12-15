<div align="center">

<a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0"><img src="Gallery/banner.jpg" width="100%" alt="幻想乡 3D · Gensokyo"></a>

<br>

### 零手捏模型 · [GPT-6.3 Astra](https://openai.com/index/introducing-gpt-6-3-astra/) 写代码生成的完整 3D 东方幻想乡

从博丽神社、人间之里、红魔馆一路飞到月之都——**33 处区域**无缝连通、**2,863 间房屋**可推门走入，代码、**35 个 Blender 工程**与 Windows 实时漫游版全部开源。

<p><b>⭐ 喜欢这个项目，请点亮右上角 <a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/stargazers">Star</a> 支持我们，第一时间接收新场景更新 ⭐</b></p>

**[▶ 看 3 分钟 4K 短片](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)**　｜　**[⬇ 下载 Windows 漫游版](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.1/Play-Gensokyo.exe)**　｜　**[🗺 下载 Blender 工程](Scenes/README.md)**　｜　**[English](#english)**

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
![Blender 5.2.1](https://img.shields.io/badge/Blender-5.2.1-orange)
![Windows 10/11](https://img.shields.io/badge/Windows-10%20%2F%2011-0078D6)
[![Made with GPT-6.3 Astra](https://img.shields.io/badge/Made_with-GPT--6.3_Astra-10A37F)](#制作过程)
[![Stars](https://img.shields.io/github/stars/Chaotic-Pendulum/Gensokyo-3D?style=social)](https://github.com/Chaotic-Pendulum/Gensokyo-3D/stargazers)

[![X @jinrui_chen1](https://img.shields.io/badge/X-@jinrui__chen1-000000?logo=x&logoColor=white)](https://x.com/intent/follow?screen_name=jinrui_chen1)
[![B站 ClayChallen](https://img.shields.io/badge/B%E7%AB%99-ClayChallen-00A1D6?logo=bilibili&logoColor=white)](https://space.bilibili.com/3546794365553243)
[![小红书](https://img.shields.io/badge/%E5%B0%8F%E7%BA%A2%E4%B9%A6-%E5%85%B3%E6%B3%A8-FF2442?logo=xiaohongshu&logoColor=white)](https://www.xiaohongshu.com/user/profile/69aba098000000003402d1c5)

</div>

<!-- VIDEO -->

## 下载与使用

| 内容 | 获取入口 | 环境与体积 |
|:--|:--|:--|
| **🎬 4K 短片《花落之前》** | 下载 [单文件 4K 版](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/film-4k-v1.0/Gensokyo-Before-the-Petals-Fall-4K.mp4)（3 分 20 秒，76 镜走遍全图；H.264 母版见[发行页](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)） | 435 MB · 支持 HEVC 的手机或电脑直接播放 |
| **🕹️ Windows 实时漫游版** | 下载 [Play-Gensokyo.exe](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.1/Play-Gensokyo.exe)，放进空文件夹双击点 **准备并进入** | Win 10/11 · DX11 显卡 · 首次拉取 10.6 GiB（建议留 37 GiB），之后离线可玩 |
| **🧱 Blender 场景工程** | 先下载最小的 [鸟船遗迹](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W22-Trojan-Green-Asteroid.zip) 查看，或点下方任意预览图按处下载（[全部 35 个包目录](Scenes/README.md)） | 29.6 MiB 起 · Blender 5.2.1 打开（米制 / Z 轴向上，可用于渲染或二创） |

<details>
<summary><b>⌨️ 展开查看：漫游版操作按键 & Blender 打开提示</b></summary>

<br>

**漫游版第一程**：出生点在博丽神社。按 `J` 归位主视角 → 按 `Tab` 开舆图点选「人间之里」 → 按 `1` 沿东麓山道自动巡航回神社。显卡吃力可用 `./Play-Gensokyo.exe --quality 1 --fps 30` 降档启动，排障与多机拷贝见 [Engine/README](Engine/README.md)。

| 操作 | 按键 |
|:--|:--|
| 环视、移动 | 按住鼠标拖动、W A S D |
| 上升、下降、冲刺加速 | 空格、Q、Shift |
| 飞行 / 地面步行切换 | T |
| 舆图、预设机位、房间门牌 | Tab、K、L |
| 找结界、穿越异界 | N、B，随后向前飞 |
| 画质档位、按键帮助 | F、H |

**Blender 提示**：大场景建议先切实体模式看空间布局，按小键盘 `0` 进相机，`F12` 渲染。想拼一条连续地面山路，可把 `人类村落`、`东麓山道` 和 `博丽神社` 三个包一起下载对照。

</details>

## 33 处场景一览（点图直下 `.blend` 工程）

<table>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/01-Hakurei-Shrine.zip"><img src="Gallery/scenes/01.jpg" alt="博丽神社与东部山境"></a><br><sub><b>01</b>　博丽神社与东部山境</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/02-Human-Village.zip"><img src="Gallery/scenes/02.jpg" alt="人类村落与田园"></a><br><sub><b>02</b>　人类村落与田园</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/03-Misty-Lake.zip"><img src="Gallery/scenes/03.jpg" alt="雾之湖与红魔馆"></a><br><sub><b>03</b>　雾之湖与红魔馆</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/04-Youkai-Mountain.zip"><img src="Gallery/scenes/04.jpg" alt="妖怪之山与守矢神社"></a><br><sub><b>04</b>　妖怪之山与守矢神社</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/05-Forest-of-Magic.zip"><img src="Gallery/scenes/05.jpg" alt="魔法森林与西侧边界"></a><br><sub><b>05</b>　魔法森林与西侧边界</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/06-Bamboo-Forest.zip"><img src="Gallery/scenes/06.jpg" alt="迷途竹林与永远亭"></a><br><sub><b>06</b>　迷途竹林与永远亭</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/07-Garden-of-the-Sun.zip"><img src="Gallery/scenes/07.jpg" alt="太阳花田与山野"></a><br><sub><b>07</b>　太阳花田与山野</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/08-Myouren-Temple.zip"><img src="Gallery/scenes/08.jpg" alt="命莲寺与地下大祀庙"></a><br><sub><b>08</b>　命莲寺与地下大祀庙</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/09-Former-Hell.zip"><img src="Gallery/scenes/09.jpg" alt="旧地狱、旧都与地灵殿"></a><br><sub><b>09</b>　旧地狱、旧都与地灵殿</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/10-Netherworld.zip"><img src="Gallery/scenes/10.jpg" alt="冥界与白玉楼"></a><br><sub><b>10</b>　冥界与白玉楼</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W11-Shining-Needle-Castle.zip"><img src="Gallery/scenes/W11.jpg" alt="辉针城与高空"></a><br><sub><b>11</b>　辉针城与高空</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W12-Sanzu-River.zip"><img src="Gallery/scenes/W12.jpg" alt="三途河与彼岸"></a><br><sub><b>12</b>　三途河与彼岸</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W13-Heaven.zip"><img src="Gallery/scenes/W13.jpg" alt="天界与玄云海"></a><br><sub><b>13</b>　天界与玄云海</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W14-Senkai.zip"><img src="Gallery/scenes/W14.jpg" alt="仙界与修行地"></a><br><sub><b>14</b>　仙界与修行地</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W15-Hell-and-Animal-Realm.zip"><img src="Gallery/scenes/W15.jpg" alt="现地狱与畜生界"></a><br><sub><b>15</b>　现地狱与畜生界</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W16-Lunar-Capital.zip"><img src="Gallery/scenes/W16.jpg" alt="月之都与静海"></a><br><sub><b>16</b>　月之都与静海</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W17-Dream-World.zip"><img src="Gallery/scenes/W17.jpg" alt="梦境世界"></a><br><sub><b>17</b>　梦境世界</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W18-Land-of-the-Back-Door.zip"><img src="Gallery/scenes/W18.jpg" alt="后户之国"></a><br><sub><b>18</b>　后户之国</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W19-Makai-and-Hokkai.zip"><img src="Gallery/scenes/W19.jpg" alt="魔界与法界"></a><br><sub><b>19</b>　魔界与法界</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W20-Yakumo-Residence.zip"><img src="Gallery/scenes/W20.jpg" alt="八云邸与边界异景"></a><br><sub><b>20</b>　八云邸与边界异景</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W21-Outside-World.zip"><img src="Gallery/scenes/W21.jpg" alt="外界与秘封行旅"></a><br><sub><b>21</b>　外界与秘封行旅</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W22-Trojan-Green-Asteroid.zip"><img src="Gallery/scenes/W22.jpg" alt="鸟船遗迹"></a><br><sub><b>22</b>　鸟船遗迹</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W23-Primate-Spirit-Garden.zip"><img src="Gallery/scenes/W23.jpg" alt="灵长新益京"></a><br><sub><b>23</b>　灵长新益京</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W24-Fantasy-World.zip"><img src="Gallery/scenes/W24.jpg" alt="梦幻世界与梦幻馆"></a><br><sub><b>24</b>　梦幻世界与梦幻馆</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W25-Eastern-Land.zip"><img src="Gallery/scenes/W25.jpg" alt="旧作东之国与幻梦界"></a><br><sub><b>25</b>　旧作东之国与幻梦界</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W26-Pandemonium.zip"><img src="Gallery/scenes/W26.jpg" alt="旧作魔界与万魔殿"></a><br><sub><b>26</b>　旧作魔界与万魔殿</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W27-Classic-Hell.zip"><img src="Gallery/scenes/W27.jpg" alt="旧作地狱"></a><br><sub><b>27</b>　旧作地狱</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/13-Eastern-Foothills.zip"><img src="Gallery/scenes/13.jpg" alt="东麓山道与山脚"></a><br><sub><b>28</b>　东麓山道与山脚</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/14-Western-Woodlands.zip"><img src="Gallery/scenes/14.jpg" alt="西境林路与湖岸"></a><br><sub><b>29</b>　西境林路与湖岸</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/15-Southern-Fields.zip"><img src="Gallery/scenes/15.jpg" alt="南境原野与竹径"></a><br><sub><b>30</b>　南境原野与竹径</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/16-Underground-Passage.zip"><img src="Gallery/scenes/16.jpg" alt="风穴与地底通道"></a><br><sub><b>31</b>　风穴与地底通道</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/17-Temple-Approach.zip"><img src="Gallery/scenes/17.jpg" alt="人里北郊与寺前参道"></a><br><sub><b>32</b>　人里北郊与寺前参道</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/basin-Chozubachi.zip"><img src="Gallery/scenes/basin.jpg" alt="林下手水钵"></a><br><sub><b>33</b>　林下手水钵</sub></td>
</tr>
</table>

<sub>点击任意图片即可下载对应的独立 `.zip` 工程包。另有 `林木与林下植被`、`水系道路与跨区衔接` 两个公共素材包，全套 35 个包的文件名与校验清单见 [Scenes/README](Scenes/README.md)。</sub>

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

## 许可与权利声明

- 本仓库源码与团队原创内容按 [MIT License](LICENSE) 开源。
- 《东方 Project》的世界观、角色、地名与原曲版权归 ZUN（上海爱丽丝幻乐团）所有。本项目为非官方同人作品，二次使用请同时遵守[东方 Project 二次创作指南](https://touhou-project.news/guideline/)。
- 场景材质取自 Poly Haven（CC0），工程内嵌字体遵循 SIL Open Font License 1.1，短片配乐改编与环境音效出处详见[短片发行页](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)，逐项资产清单见 [NOTICE.md](NOTICE.md)。

[混沌摆科技 Chaotic Pendulum](https://github.com/Chaotic-Pendulum) 出品。

---

<a id="english"></a>

## English

<div align="center">

### Zero Hand-Modeled Assets · All of Touhou's Gensokyo, Built in 3D by [GPT-6.3 Astra](https://openai.com/index/introducing-gpt-6-3-astra/)

Fly from Hakurei Shrine and the Human Village all the way to the Scarlet Devil Mansion and the Lunar Capital — **33 connected regions**, **2,863 enterable rooms**, **35 Blender projects**, and a real-time Windows explorer, all open-sourced.

<p><b>⭐ Enjoy this project? Drop a <a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/stargazers">Star</a> at the top right and follow <a href="https://x.com/jinrui_chen1">@jinrui_chen1</a> on X for new scenes ⭐</b></p>

</div>

We generated a few concept images early on to settle the look of each area. Every procedural modeling script, the C++ / Direct3D 11 real-time viewer, and all 76 camera rigs for the short film were written by GPT-6.3 Astra, paired with CC0 PBR textures and HDRIs from [Poly Haven](https://polyhaven.com/). Nothing was modeled by hand.

| Download | Link | Requirements |
|:--|:--|:--|
| **🎬 Watch the 4K Short Film (3:20)** | Download the [single-file 4K HEVC MP4](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/film-4k-v1.0/Gensokyo-Before-the-Petals-Fall-4K.mp4) (76 shots across Gensokyo; 2.7 GB H.264 split archive on the [release page](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)) | 435 MB · Any HEVC-capable player |
| **🕹️ Fly Through It on Windows** | Run [Play-Gensokyo.exe](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.1/Play-Gensokyo.exe) in an empty folder and click **准备并进入** | Win 10/11 x64 · D3D11 GPU · Fetches 10.6 GiB once (~37 GiB free during setup), offline afterwards |
| **🧱 Open the Blender Scenes** | Try the compact [Trojan Green Asteroid](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W22-Trojan-Green-Asteroid.zip) pack, or click any thumbnail in the gallery above | From 29.6 MiB · Blender 5.2.1 (metric, Z-up; no auto-run scripts needed) |

**Viewer controls**: Hold mouse button + drag to look, `WASD` to move, `Space` / `Q` up and down, `Shift` sprint, `T` flight/walk, `Tab` map, `K` camera presets, `L` room list, `N` / `B` locate barriers, `F` quality, `H` help (in-app UI is in Chinese).

**Notes & License**: Initial `v0.1.0` release. Geography and architecture reflect our own spatial layout rather than strict canon, and 7 film shots (20–22, 43–44, 51, 66) use an older corridor build omitted from the `.blend` zips (still walkable in the Windows viewer). Found a lore mismatch or crash? Open an [Issue](https://github.com/Chaotic-Pendulum/Gensokyo-3D/issues/new) or PR. Code and original team work are under the [MIT License](LICENSE); Touhou Project IP belongs to ZUN / Team Shanghai Alice ([derivative guidelines](https://touhou-project.news/guideline/)). Third-party assets are listed in [NOTICE.md](NOTICE.md).
