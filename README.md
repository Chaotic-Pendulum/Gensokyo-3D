# 幻想乡 3D　·　Gensokyo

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

Git 保存源代码、导航资料和两张预览。模型随 [v0.1.0](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/v0.1.0) 单独分发。GitHub 的 **Source code** 压缩包不包含模型，克隆仓库无需 Git LFS。

将附件完整解压至 `Scenes/`。下例核对鸟船遗迹，需 Python 3.11 或以上版本。

```sh
python Tools/scenes.py list W22
python Tools/scenes.py verify W22
```

下载前可先查看[地点目录](Scenes/README.md)。需要跨平台校验时，[清单](Scenes/index.json)中同时提供压缩包与工程文件的 SHA-256。

## 关于本作

这是东方 Project 的非官方同人作品。原作 ZUN、上海爱丽丝幻乐团。本版用于私有协作，开放许可尚未确定。请参阅[素材与许可](NOTICE.md)。

*An unofficial Touhou Project fan work. Each of the 35 Blender projects is available separately through [Releases](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/v0.1.0). Use Blender 5.2.1. One unit equals one metre, Z up.*
