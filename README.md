<div align="center">

<a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0"><img src="Gallery/banner.jpg" width="100%" alt="幻想乡 3D · Gensokyo"></a>

<br>

**用 [GPT-6.3 Astra](https://openai.com/index/introducing-gpt-6-3-astra/) 写代码、程序化建出来的整个东方幻想乡。可以飞进去逛，也可以拿走 Blender 工程。**

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
![Blender 5.2.1](https://img.shields.io/badge/Blender-5.2.1-orange)
![Windows 10/11](https://img.shields.io/badge/Windows-10%20%2F%2011-0078D6)
[![Made with GPT-6.3 Astra](https://img.shields.io/badge/Made_with-GPT--6.3_Astra-10A37F)](#怎么做出来的)
[![Stars](https://img.shields.io/github/stars/Chaotic-Pendulum/Gensokyo-3D?style=social)](https://github.com/Chaotic-Pendulum/Gensokyo-3D/stargazers)

[![X @jinrui_chen1](https://img.shields.io/badge/X-@jinrui__chen1-000000?logo=x&logoColor=white)](https://x.com/intent/follow?screen_name=jinrui_chen1)
[![B站 ClayChallen](https://img.shields.io/badge/B%E7%AB%99-ClayChallen-00A1D6?logo=bilibili&logoColor=white)](https://space.bilibili.com/3546794365553243)
[![小红书](https://img.shields.io/badge/%E5%B0%8F%E7%BA%A2%E4%B9%A6-%E5%85%B3%E6%B3%A8-FF2442?logo=xiaohongshu&logoColor=white)](https://www.xiaohongshu.com/user/profile/69aba098000000003402d1c5)

**[▶ 看 3 分钟短片](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)**　｜　**[⬇ 下载 Windows 漫游版](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.1/Play-Gensokyo.exe)**　｜　**[🗺 按地点下载工程](Scenes/README.md)**　｜　**[English](#english)**

</div>

<!-- VIDEO -->

33 处区域连成一张地图：博丽神社、人间之里、红魔馆、妖怪之山、永远亭、地灵殿、白玉楼，一直到月之都和旧作魔界。2,863 处房间和设施可以走进去，异界之间靠 25 对结界往来。

这个仓库给三类人：

- **东方爱好者**：想在幻想乡里走一圈，看看自己喜欢的地方建成什么样。
- **Blender 和场景美术**：想拆一个完整的大场景，看程序化建模怎么组织 35 个工程。
- **关心 AI 做内容的人**：想看 GPT-6.3 Astra 写的代码能把一个 3D 世界做到什么程度。

## 选一个入口

| 你想 | 怎么做 | 需要 | 大约用时 |
|:--|:--|:--|:--|
| **先看看效果** | 下载 [单文件 4K 短片](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/film-4k-v1.0/Gensokyo-Before-the-Petals-Fall-4K.mp4)（435 MB，HEVC） | 能播 HEVC 的手机或电脑 | 3 分 20 秒 |
| **在幻想乡里飞** | 下载 [Play-Gensokyo.exe](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.1/Play-Gensokyo.exe)，双击选 **准备并进入** | Windows 10/11 x64、DX11 显卡、37 GiB 空间 | 首次下载 10.6 GiB 资源，之后离线进入 |
| **打开 Blender 工程** | 下载 [W22 鸟船遗迹](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W22-Trojan-Green-Asteroid.zip)（29.6 MiB），解压后打开 `.blend` | Blender 5.2.1 | 5 分钟 |

### 漫游版第一段路

进游戏后在博丽神社。按 **J** 回到主机位，**Tab** 打开舆图选人间之里，再按 **1** 沿东麓山道飞回神社。

| 操作 | 按键 |
|:--|:--|
| 环视、移动 | 按住鼠标拖动、W A S D |
| 上升、下降、加速 | 空格、Q、Shift |
| 飞行 / 步行 | T |
| 舆图、机位、门牌 | Tab、K、L |
| 找结界、穿越 | N、B，然后向前飞 |
| 画质、帮助 | F、H |

电脑吃力时可以用 `./Play-Gensokyo.exe --quality 1 --fps 30` 启动。完整按键、修复和离线拷贝见 [Engine/README](Engine/README.md)。

### Blender 工程第一眼

用实体模式先看空间关系，按小键盘 **0** 进当前相机，**F12** 渲染。浏览模型不需要启用内嵌脚本。工程统一用米制，Z 轴向上。想看一条完整的地面路线，可以一起下载 02 人类村落、13 东麓山道和 01 博丽神社。

## 里面有什么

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

<sub>点图片即可下载该处的 Blender 工程。另有 11 林木与林下植被、12 水系道路与跨区衔接两个素材工程，见[场景目录](Scenes/README.md)。</sub>

| 内容 | 规模 |
|:--|:--|
| Blender 工程 | 27 组主景 + 5 段衔接地形 + 2 个辅助工程 + 1 个近景，共 35 个，5.80 GiB，[逐个下载](Scenes/README.md) |
| 实时漫游版 | 33 处区域连续飞行和步行，25 对结界，2,863 处房间与设施，动态光影 |
| 短片《花落之前》 | 76 个镜头，4,800 帧，3840 × 1728，24 帧/秒，[剪辑表](Cinematic/cut.py)可复现单帧 |
| 源码 | [程序化建模](Generators/)、[实时引擎](Engine/)、[镜头脚本](Cinematic/)、[校验工具](Tools/) |


## 怎么做出来的

先用 AI 生成了几张概念图定下各处的样子，之后的建模脚本、实时引擎和 76 个镜头全部由 GPT-6.3 Astra 编写。场景用程序化建模生成，材质用的是 [Poly Haven](https://polyhaven.com/) 的 CC0 素材，没有手工建模。

想看代码怎么长成场景，可以从这两个小例子开始，只用 Python 标准库：

```sh
python Generators/torifune/export.py shrine shrine.obj   # 天鸟船神社：木构、灯笼、编绳
python Generators/torifune/export.py fig fig.obj         # 绞榕：树干、悬根、叶簇
```

更多：[地形试验](Generators/terrain/terrain.py)　·　[渲染《花落之前》任意一帧](Cinematic/)　·　[编译漫游版](Engine/README.md#开发说明)

## 现在的状态

这是首个公开版本，还有不少粗糙的地方：

- 地理和建筑是团队自己的取舍，不能当原作考据结论用，和原作对不上的地方欢迎指出。
- 短片里 7 个镜头（20–22、43–44、51、66）用的镜水回廊等场景依赖旧工程，没有放进 v0.1.0 的工程包。镜水回廊在漫游版里可以走到。
- 漫游版只有 Windows 版，界面是中文。大场景的进入速度和帧率取决于显卡、内存与硬盘。

## 挑错和参与

- **挑错**：哪处位置、尺度、建筑和原作对不上，[开一个 issue](https://github.com/Chaotic-Pendulum/Gensokyo-3D/issues/new)，附上截图和出处。
- **报 bug**：漫游版闪退、卡顿、资源校验失败，请写上显卡、系统和 `--repair` 的输出。
- **改进**：代码改动直接提 Pull Request。

⭐ 觉得有意思就点个 Star，让更多东方众和做 3D 的人看到。新场景和版本更新也会出现在你的 GitHub 动态里。

## 许可与声明

- 本仓库的代码和团队原创内容以 [MIT 许可](LICENSE) 开放。
- 东方 Project 的角色、地名和世界观归 ZUN、上海爱丽丝幻乐团所有。本作是非官方同人作品，二次使用请同时遵守[东方 Project 二次创作指南](https://touhou-project.news/guideline/)。
- Poly Haven 材质为 CC0，嵌入字体为 SIL OFL 1.1，短片音乐与音效的来源和授权见[短片发行页](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)。逐项说明见 [NOTICE](NOTICE.md)。

由 [混沌摆科技 Chaotic Pendulum](https://github.com/Chaotic-Pendulum) 制作。

---

<a id="english"></a>

## English

**Gensokyo 3D** is an unofficial Touhou Project fan work: 33 connected regions of Gensokyo, from the Hakurei Shrine and the Human Village to the Scarlet Devil Mansion, the Youkai Mountain, the Former Hell and the Lunar Capital. 2,863 rooms and facilities can be entered, and the other realms are linked through 25 pairs of barriers.

We sketched a few AI concept images first. After that, every modelling script, the real-time engine and all 76 film shots were written by [GPT-6.3 Astra](https://openai.com/index/introducing-gpt-6-3-astra/). Scenes are generated procedurally with CC0 materials from Poly Haven. Nothing was modelled by hand.

| I want to | Do this | Needs |
|:--|:--|:--|
| See it | Watch the [3:20 4K short film](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/film-4k-v1.0/Gensokyo-Before-the-Petals-Fall-4K.mp4) (435 MB, HEVC) | Any HEVC-capable player |
| Fly around | Run [Play-Gensokyo.exe](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.1/Play-Gensokyo.exe) and click the first button. It fetches 10.6 GiB once, then runs offline | Windows 10/11 x64, D3D11 GPU, 37 GiB free |
| Open a scene | Start with [W22 Trojan Green Asteroid](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W22-Trojan-Green-Asteroid.zip) (29.6 MiB). All 35 projects are listed in [Scenes](Scenes/README.md) | Blender 5.2.1, metres, Z up |

Controls: drag to look, WASD to move, Space / Q up and down, T to land, Tab for the map, H for help. The in-game UI is in Chinese.

This is a first public release. The layout of Gensokyo is our own interpretation, so some places will not match canon. Found one, or a crash? [Open an issue](https://github.com/Chaotic-Pendulum/Gensokyo-3D/issues/new). If you like it, a ⭐ helps others find it. Follow [@jinrui_chen1](https://x.com/jinrui_chen1) on X for updates.

Code and original team content are released under the [MIT License](LICENSE). Touhou Project characters, places and setting belong to ZUN / Team Shanghai Alice; please also follow the [Touhou derivative work guidelines](https://touhou-project.news/guideline/). Third-party assets are listed in [NOTICE](NOTICE.md).
