# 版权与第三方素材清单 (NOTICE)

《幻想乡 3D》（Gensokyo 3D）是《东方 Project》的非官方同人作品。原作角色、地名、音乐与世界观设定版权归 ZUN（上海爱丽丝幻乐团）及相应权利人所有。全图各区域的方位排布、建筑尺度与道路衔接均为团队自己的空间推演，不作为原作设定考据依据。

## 开源范围与使用边界

本仓库源码与团队原创内容按 [MIT License](LICENSE) 开源（仅覆盖团队自身拥有权利的部分）。涉及《东方 Project》角色、地名、设定与原曲改编的二次使用，请同时遵守[东方 Project 二次创作指南](https://touhou-project.news/guideline/)；下文所列第三方资产各自沿用其原始许可。

调用 Blender Python API（`bpy`）的脚本与 `.blend` 工程产出的许可边界详见 [Blender 官方 FAQ](https://www.blender.org/support/faq/)。本仓库分发内容不含 Blender 软件本体、东方原作游戏文件、原曲音频及同人乐谱源文件。

## 材质与天空环境球（Poly Haven · CC0）

以下 PBR 贴图、植被资产与 HDRI 天空球取自 Poly Haven，均按 [CC0 1.0 公共领域许可](https://polyhaven.com/license) 使用（作者署名整理自工程制作记录，标 `—` 的条目可点进链接查看原始页面）：

| Poly Haven 资产 ID | 原作者 |
|:--|:--|
| [aerial_grass_rock](https://polyhaven.com/a/aerial_grass_rock) | Rob Tuytel |
| [cliff_side](https://polyhaven.com/a/cliff_side) | James Ray Cock, Jenelle van Heerden, Dario Barresi |
| [fern_02](https://polyhaven.com/a/fern_02) | Rob Tuytel, Rico Cilliers |
| [fine_grained_wood](https://polyhaven.com/a/fine_grained_wood) | Rob Tuytel |
| [fir_tree_01](https://polyhaven.com/a/fir_tree_01) | Rob Tuytel, Rico Cilliers |
| [forest_ground_04](https://polyhaven.com/a/forest_ground_04) | Rob Tuytel, Rico Cilliers |
| [grass_medium_02](https://polyhaven.com/a/grass_medium_02) | Rico Cilliers |
| [gravel_floor_03](https://polyhaven.com/a/gravel_floor_03) | Charlotte Baglioni |
| [japanese_cedar_bark](https://polyhaven.com/a/japanese_cedar_bark) | Charlotte Baglioni |
| [japanese_stone_wall](https://polyhaven.com/a/japanese_stone_wall) | Rico Cilliers, Charlotte Baglioni, Dario Barresi |
| [kloofendal_38d_partly_cloudy_puresky](https://polyhaven.com/a/kloofendal_38d_partly_cloudy_puresky) | Greg Zaal, Jarod Guest |
| [lichen_rock](https://polyhaven.com/a/lichen_rock) | Rico Cilliers |
| [moss_01](https://polyhaven.com/a/moss_01) | — |
| [mossy_rock](https://polyhaven.com/a/mossy_rock) | Rob Tuytel |
| [periwinkle_plant](https://polyhaven.com/a/periwinkle_plant) | — |
| [qwantani_moonrise_puresky](https://polyhaven.com/a/qwantani_moonrise_puresky) | Greg Zaal, Jarod Guest |
| [qwantani_morning_puresky](https://polyhaven.com/a/qwantani_morning_puresky) | — |
| [rock_face](https://polyhaven.com/a/rock_face) | Greg Zaal, Dario Barresi |
| [rock_face_03](https://polyhaven.com/a/rock_face_03) | Dario Barresi, Rico Cilliers |
| [rock_face_04](https://polyhaven.com/a/rock_face_04) | Dimitrios Savva |
| [rock_moss_set_01](https://polyhaven.com/a/rock_moss_set_01) | Kless Gyzen |
| [rock_moss_set_02](https://polyhaven.com/a/rock_moss_set_02) | Kless Gyzen |
| [rock_surface](https://polyhaven.com/a/rock_surface) | Amal Kumar |
| [rough_wood](https://polyhaven.com/a/rough_wood) | Rob Tuytel |
| [sakura_bark](https://polyhaven.com/a/sakura_bark) | Charlotte Baglioni |
| [shrub_02](https://polyhaven.com/a/shrub_02) | Rico Cilliers |
| [sparse_grass](https://polyhaven.com/a/sparse_grass) | Amal Kumar |
| [tree_stump_02](https://polyhaven.com/a/tree_stump_02) | Rob Tuytel |

## 工程内嵌字体（SIL OFL 1.1）

`04`、`08`、`17` 号场景工程内嵌了 `Yuji Syuku` 字体，`08` 号工程另嵌 `Ma Shan Zheng` 字体；对应压缩包内均附有原始版权声明与 SIL Open Font License 1.1 全文。

## 版本收录说明

- `v0.1.0` Blender 工程包未单独打包依赖早期旧工程的「镜水回廊」`.blend` 文件（`Cinematic/cut.py` 镜头表中仍保留对应的历史制作编号）；Windows 漫游版 `skywalk-v1.1.1` 已包含转换后的镜水回廊实机场景与通行网格。
- 妖怪之山、永远亭与太阳花田在 `v0.1.0` 中均只收录当前定稿工程，历史迭代版本不再随包分发。
