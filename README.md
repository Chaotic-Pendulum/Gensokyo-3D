# 幻想乡 3D　·　Gensokyo

**[下载 Windows 漫游版](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.1/Play-Gensokyo.exe)**　·　[首次启动与按键](Engine/README.md)　·　[完整资源包](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/skywalk-v1.1.1)

双击 Play-Gensokyo.exe，选择“准备并进入”。首次通过已登录 GitHub 的默认浏览器下载约 10.6 GiB 资源，之后可离线进入。Windows 10 / 11 x64，建议预留 37 GiB。下载和游玩均不需要 Blender。

沿着林间的石阶上博丽神社，推开社务所的门。再远一些，鸟船遗迹的温室里，树根已经长过了气闸。

[按地点下载工程](Scenes/README.md)　·　[发行附件](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/v0.1.0)　·　[素材与许可](NOTICE.md)

![鸟船遗迹，树根与气闸之间的天鸟船神社](Gallery/greenhouse.png)

*W22　鸟船遗迹　·　`w22_green`，Cycles 原生渲染*

## 先看一处

| 推荐起点 | 适合观察 | 下载 |
|:--|:--|--:|
| 鸟船遗迹 | 温室、轨道结构、空中神社 | [29.6 MiB](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W22-Trojan-Green-Asteroid.zip) |
| 博丽神社 | 七开间拜殿、木构与室内尺度 | [203.3 MiB](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/01-Hakurei-Shrine.zip) |
| 妖怪之山 | 峡谷、落水与深山远景 | [631.5 MiB](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/04-Youkai-Mountain.zip) |

用 **Blender 5.2.1** 打开 ZIP 中的 `.blend`，先用实体模式看空间关系。按小键盘 0 进入当前相机，再按 F12 渲染。查看场景无需启用内嵌脚本。

工程统一采用米制，Z 轴向上。首版有 **27 组主景、5 段衔接地形、2 个辅助工程和 1 个近景**。各区分别保存，总计约 5.80 GiB，可按需下载。[导航数据](Scenes/navigation.json)收录 2,863 处房间与设施的入口和室内点。

![博丽神社社务所，纸灯照亮摊开的登记簿](Gallery/office.png)

*01　博丽神社　·　`office`，Cycles 原生渲染*

## 下载与核对

Git 保存源代码、资源清单、导航资料和预览图。Blender 模型随 [v0.1.0](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/v0.1.0) 单独分发。GitHub 的 **Source code** 压缩包不包含模型，克隆仓库无需 Git LFS。

将附件完整解压至 `Scenes/`。下例核对鸟船遗迹，需 Python 3.11 或以上版本。

```sh
python Tools/scenes.py list W22
python Tools/scenes.py verify W22
```

下载前可先查看[地点目录](Scenes/README.md)。需要跨平台校验时，[清单](Scenes/index.json)中同时提供压缩包与工程文件的 SHA-256。

## 从源码开始

### 地形与建筑

从仓库根目录运行下列命令。建模示例只用 Python 标准库，输出文件名需要尚未被占用。导出的 OBJ 保存几何和材质分组，完整灯光与材质请看 W22 工程。

```sh
python -m unittest discover -s Generators/terrain -p test_world.py
python Generators/torifune/export.py shrine shrine.obj
python Generators/torifune/export.py fig fig.obj
```

- [地形试验](Generators/terrain/terrain.py)展示河岸、高差、采样和相邻区块的接边。控制点来自早期地理草案，各地的最终造型以发布的场景为准。
- [天鸟船神社](Generators/torifune/w22_shrine.py)用木构、灯笼和编绳展示程序化建模。[绞榕](Generators/torifune/w22_grove.py)由树干、悬根和叶簇实例构成。这两个例子可以独立运行，保留了模型中使用的空间尺度。

### 《花落之前》镜头

[剪辑表](Cinematic/cut.py)包含 76 个镜头，按每秒 24 帧计算，正片共 4,800 帧。相机运动、焦点和部分动态效果见 [Cinematic](Cinematic/)。音轨和成片单独管理。

将 W22 解压到 `Scenes/`，从仓库根目录执行下列命令。它在内存里设置第 64 镜的第 40 号帧，帧号从 0 开始。默认不出图，添加 `--render` 才会用两个 CPU 线程生成一张 1280 × 576 的 PNG，保存到 `Cinematic/output/`。

```sh
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Cinematic/frame.py -- 64 40
```

20–22、43–44、51、66 号镜头使用历史版本或单独装配的镜水回廊。剪辑表保留了原始运镜设计，首版不含这 7 镜所需的场景文件。单帧示例使用预览参数，结果与最终调色成片会有差别。

### 天游实时漫游

从博丽神社出发，在 33 处区域自由飞行和步行。按 Tab 选地点，T 落地，K 切换机位，L 查看房间，N 和 B 可找到结界。地表和地下道路连续，异界通过 25 对结界互通。

[Windows 漫游版与 8 个独立资源包](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/skywalk-v1.1.1)包含运行所需的预计算数据，和 Blender 工程分开发行。安装、离线复制、修复与编译说明见 [Engine](Engine/README.md)。

## 关于本作

这是东方 Project 的非官方同人作品。原作 ZUN、上海爱丽丝幻乐团。本版用于私有协作，开放许可尚未确定。请参阅[素材与许可](NOTICE.md)。

*An unofficial Touhou Project fan work. Each of the 35 Blender projects is available separately through [Releases](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/v0.1.0). Use Blender 5.2.1. One unit equals one metre, Z up.*
