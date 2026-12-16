<div align="center">

<a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0"><img src="Gallery/banner.jpg" width="100%" alt="幻想乡 3D · Gensokyo"></a>

<br>

### 零手捏模型 · [GPT-6.3 Astra](https://openai.com/index/introducing-gpt-6-3-astra/) 写代码生成的完整 3D 东方幻想乡

从博丽神社、人间之里、红魔馆一路飞到月之都——**33 处区域**无缝连通、**2,863 间室内**可进屋浏览，代码、**35 个 Blender 工程**与 Windows 实时漫游版全部开源。

<p><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/stargazers"><img src="Gallery/star-cn.svg" alt="⭐ 喜欢这个项目，请点亮右上角 Star 支持我们，第一时间接收新场景更新 ⭐" width="720"></a></p>

**[▶ 看 3 分钟 4K 短片](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)**　｜　**[⬇ 下载 Windows 漫游版](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.6/Play-Gensokyo.exe)**　｜　**[🗺 下载 Blender 工程](Scenes/README.md)**　｜　**[English](README_EN.md)**　｜　**[日本語](README_JA.md)**

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
![Blender 5.2.1](https://img.shields.io/badge/Blender-5.2.1-orange)
![Windows 10/11](https://img.shields.io/badge/Windows-10%20%2F%2011-0078D6)
[![Made with GPT-6.3 Astra](https://img.shields.io/badge/Made_with-GPT--6.3_Astra-10A37F)](#制作过程)
[![Stars](https://img.shields.io/github/stars/Chaotic-Pendulum/Gensokyo-3D?style=social)](https://github.com/Chaotic-Pendulum/Gensokyo-3D/stargazers)

[![X @jinrui_chen1](https://img.shields.io/badge/X-@jinrui__chen1-000000?logo=x&logoColor=white)](https://x.com/intent/follow?screen_name=jinrui_chen1)
[![B站 ClayChallen](https://img.shields.io/badge/B%E7%AB%99-ClayChallen-00A1D6?logo=bilibili&logoColor=white)](https://space.bilibili.com/3546794365553243)
[![小红书](https://img.shields.io/badge/%E5%B0%8F%E7%BA%A2%E4%B9%A6-%E5%85%B3%E6%B3%A8-FF2442?logo=xiaohongshu&logoColor=white)](https://www.xiaohongshu.com/user/profile/69aba098000000003402d1c5)

</div>

https://github.com/user-attachments/assets/d90c6b98-1a29-41f4-97be-72c7412b3ff3

## 下载与使用

> 🔧 **漫游版已更新至 `1.1.6`**：修复了部分 CPU 双击无反应的问题（通用 x86-64 编译），默认以「流畅」画质档启动，并完成了飞行/步行滚轮调速、步行 `空格` 二段跳、斜坡草地防穿模，以及过结界全程保持步行与防掉桥底优化。**之前下过旧版的玩家只需重新下载 4.6 MB 的 [`Play-Gensokyo.exe`](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.6/Play-Gensokyo.exe) 覆盖原文件**，已下载的 8 个 `.pak` 资源包不用重下。

| 内容 | 获取入口 | 环境与体积 |
|:--|:--|:--|
| **🎬 4K 短片《花落之前》** | 下载 [单文件 4K 版](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/film-4k-v1.0/Gensokyo-Before-the-Petals-Fall-4K.mp4)（3 分 20 秒，由 Blender 满配原版工程 Cycles 离线渲染；H.264 母版见[发行页](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)） | 435 MB · 支持 HEVC 的手机或电脑直接播放 |
| **🧱 Blender 满配原版工程**<br><sub>（视频与预览图同款）</sub> | 先下载最小的 [鸟船遗迹](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W22-Trojan-Green-Asteroid.zip) 查看，或点下方任意预览图按处下载（[全部 35 个包目录](Scenes/README.md)） | 29.6 MiB 起 · **视频里的完整高精度模型与 Cycles 光影材质均在此处** · 需 **Blender 5.2.1** 打开（4.x 等旧版打开会闪退） |
| **🕹️ Windows 实时漫游版**<br><sub>（画质精简版）</sub> | 下载启动器兼本体 [Play-Gensokyo.exe](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.6/Play-Gensokyo.exe)（4.6 MB）放进空文件夹，双击点 **准备并进入** 自动拉取 8 个 `.pak` 资源包（共 10.6 GiB）——**8 个 `.pak` 分卷包即完整全图（已含全部 33 处区域 + 2,863 间室内，仅因 GitHub 单文件 2 GB 限制拆分为 8 卷，须全部下齐）**；也可去[发行页](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/skywalk-v1.1.1)提前下好 `.pak` 再点 **选择资源包目录** | Win 10/11 x64 · DX11 显卡 · 实测 AMD Radeon 780M 核显笔记本（32 GB 内存）默认「流畅」档约 30 帧（按 `F` 切「轻盈」约 48 帧、切最高「电影」档约 18 帧） · **为保 33 区无缝飞行流畅度，模型与光影均做了轻量化裁剪；需要未减面的视频同款高精度模型与材质，请下载上方 35 个 Blender 满配原版工程包** |

### 🕹️ 漫游版 5 分钟上手

> 💡 **觉得飞两下就逛完了、场景像沙盘？用这三招打开完整地图**：
> - **按 `T` 切真人身高步行（`1.66 m/s`）**：空中高速飞掠几秒就会跨过整座山头，到景点后按 **`T` 落地慢慢走石阶、逛庭院**，建筑真实比例立刻出来。
> - **按 `L` 进 2,863 间室内看细节**：每到一处按 **`L` 打开门牌簿**（旧都 1,917 间 / 畜生界 224 间 / 人里 199 间 / 妖怪之山 122 间 / 红魔馆 103 间），**点击房名直达屋内**（按住 `Shift` 点击可沿门外路径走入；**进屋后按 `T` 可在室内慢走防穿墙**，按 `Backspace` 返回）。
> - **按 `Tab` 与 `N → B` 跑齐 33 处区域**：按 **`Tab`** 打开舆图直达 33 处地表与地底区域，按 **`N → B`** 穿 25 对结界往返冥界、月都、天界与旧作魔界。

1. **安装与首次启动**：新建一个空文件夹（建议所在盘预留 **37 GiB** 空间），放入 [`Play-Gensokyo.exe`](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.6/Play-Gensokyo.exe) 双击运行。
   - 若弹出蓝框 **「Windows 已保护你的电脑」** → 点 **「更多信息」→「仍要运行」**（未购买商业代码签名证书，首次运行均会提示）。
   - 点 **「准备并进入」**，浏览器会自动下载 8 个 `.pak` 资源包（共 10.6 GiB），下完自动校验解包（首次解包约 3～5 分钟）进入博丽神社；此后每次双击离线启动，**载入画面约需 30 秒～2.5 分钟**（视 SSD 读写与系统磁盘缓存而定，进度条走完即进入场景，中途并非卡死）。
2. **进场先试这几下**（出生在博丽神社）：
   - **环视、飞行与滚轮调速**：按住**鼠标左/右键拖动**转视角，`W A S D` 移动，`空格` 上升，`Q` 下降，`Shift` 3 倍加速。默认飞行速度 **`15 m/s`**，**滑动鼠标滚轮**可在 10 档（`1 ～ 720 m/s`）间调快慢；贴近地面或飞向长石阶时会自动顺阶滑升防钻地，若高档速飞穿建筑，可**往回滚慢滚轮**、按 **`R`** 回起点，或按 **`T`** 归位落地。
   - **落地防穿模步行 & 二段跳**：按 **`T`** 落到地面步行（带地面与墙石碰撞；即使不慎飞入地下按 `T` 也会自动托回地面）。默认步速 **`1.66 m/s`**（按住 `Shift` 快走 **`3.94 m/s`**，步行时**滑滚轮**也可微调步速）；被石头或栏杆挡住时按 **`空格` 跳跃**（连按两下 **`空格`** 可二段跳翻越高石），想重新飞天再按 **`T`** 起飞。
   - **跨区传送（33 区）**：按 **`Tab`** 打开全图舆图，鼠标点击任意地点（或方向键选中按 `Enter`）直接飞过去。
   - **穿结界去异界**：按 **`N`** 标出附近结界 → 按 **`B`** 到结界门前 → 按 `W` 向前走入或飞过光环（也可按 `E` 过门；步行穿门后继续保持步行）。
   - **门牌直达室内（2,863 间）**：按 **`L`** 打开当前区域的房间门牌簿（可直接打字搜索房名，按 `Tab` 切换分类），点击任一房名即直达室内，按住 `Shift` 点击可沿门外路径走进去；进屋后按 **`T`** 可在屋内慢走看陈设，按 **`Backspace`**（退格键）返回上一处。
   - **自动观光巡航**：按数字键 **`1`～`9`** 体验 9 条预设跨区航线（如按 `1` 从人间之里沿东麓山道飞回神社），**滚轮**调巡航速度，按 **`X`** 随时接管自由飞行。
   - **切换画质 / 查按键**：默认以「流畅」档启动，按 **`F`** 可在四档画质（`轻盈 / 流畅 / 精细 / 电影`）间循环切换（独显玩家可切「精细 / 电影」，核显想更顺可切「轻盈」）；按 **`P`** 看帧率，忘了按键随时按 **`H`**。

<details>
<summary><b>⌨️ 展开查看：完整按键速查表 & Blender 打开提示</b></summary>

<br>

**漫游版第一程**：出生点在博丽神社。按 `J` 归位主视角 → 按 `Tab` 开舆图点选「人间之里」 → 按 `1` 沿东麓山道自动巡航回神社。显卡吃力可用 `./Play-Gensokyo.exe --quality 1 --fps 30` 降档启动，排障与多机拷贝见 [Engine/README](Engine/README.md)。

| 操作 | 按键 |
|:--|:--|
| 环视、前后左右移动 | 按住鼠标拖动、W A S D |
| 调移动速度（飞行 10 档 / 步行 6 档） | 鼠标滚轮（飞行默认 15 m/s，步行默认 1.66 m/s） |
| 飞行升降 / 冲刺加速 | 空格（上升）、Q 或 Ctrl（下降）、Shift（加速 / 快走 3.94 m/s） |
| 飞行 ↔ 地面步行切换 / 步行跳跃 | T（唯一模式切换键；地下按 T 自动回地面）、步行按空格跳跃（可双击二段跳） |
| 舆图、预设机位、房间门牌、回起点 | Tab、K、L、R |
| 找结界、穿越异界 | N、B，随后向前飞（或按 E） |
| 画质档位、帧率统计、按键帮助 | F、P、H |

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
- **首次双击弹出「Windows 已保护你的电脑」**：项目未购买商业代码签名证书，Windows SmartScreen 首次拦截属正常现象，点「更多信息 → 仍要运行」即可；全部引擎源码公开在 [`Engine/`](Engine/) 目录，也可自行用 Python + Zig 编译。
- **双击无反应、进场慢或卡顿严重**：请先确认下载的是 `1.1.6` 版 EXE（已包含针对无 AVX-512 CPU 的兼容修复，并默认开启「流畅」画质档），若核显仍觉吃力可在游戏内按 `F` 切到「轻盈」档（或加 `--quality 0 --fps 30` 启动）。在 AMD Radeon 780M 核显笔记本（32 GB 内存）上实测：游戏进程约占 8.7 GB 内存，核显另借用约 7.9 GB 共享内存作显存。
- **平台与排障反馈**：漫游版目前支持 64 位 Windows 10/11（中文界面）。若仍遇到无法启动、闪退或校验报错，提 [Issue](https://github.com/Chaotic-Pendulum/Gensokyo-3D/issues/new) 时请附上 CPU、显卡型号、内存大小、系统版本及 `--repair` 的终端输出；代码改进欢迎直接提 Pull Request。

## 许可与权利声明

- 本仓库源码与团队原创内容按 [MIT License](LICENSE) 开源。
- 《东方 Project》的世界观、角色、地名与原曲版权归 ZUN（上海爱丽丝幻乐团）所有。本项目为非官方同人作品，二次使用请同时遵守[东方 Project 二次创作指南](https://touhou-project.news/guideline/)。
- 场景材质取自 Poly Haven（CC0），工程内嵌字体遵循 SIL Open Font License 1.1，短片配乐改编与环境音效出处详见[短片发行页](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)，逐项资产清单见 [NOTICE.md](NOTICE.md)。

[混沌摆科技 Chaotic Pendulum](https://github.com/Chaotic-Pendulum) 出品。
