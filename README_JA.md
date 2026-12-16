<div align="center">

<a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0"><img src="Gallery/banner.jpg" width="100%" alt="幻想郷 3D · Gensokyo"></a>

<br>

### 手作業モデリング一切なし · [GPT-6.3 Astra](https://openai.com/index/introducing-gpt-6-3-astra/) がコードで生成した 3D 東方幻想郷

博麗神社・人間の里・紅魔館から月の都まで——**全33エリア**がシームレスに繋がり、**2,863室の建物・施設**にそのまま出入り可能。生成コード、**35個の Blender プロジェクト**、Windows リアルタイム探索版をすべてオープンソースで公開しています。

<p><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/stargazers"><img src="Gallery/star-ja.svg" alt="⭐ 気に入っていただけたら右上の Star を押して応援＆新シーンの更新通知を受け取ってください ⭐" width="800"></a></p>

**[▶ 3分間の4K短編を見る](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)**　｜　**[⬇ Windows 探索版をダウンロード](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.6/Play-Gensokyo.exe)**　｜　**[🗺 Blender データをダウンロード](Scenes/README.md)**　｜　**[简体中文](README.md)**　｜　**[English](README_EN.md)**

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
![Blender 5.2.1](https://img.shields.io/badge/Blender-5.2.1-orange)
![Windows 10/11](https://img.shields.io/badge/Windows-10%20%2F%2011-0078D6)
[![Made with GPT-6.3 Astra](https://img.shields.io/badge/Made_with-GPT--6.3_Astra-10A37F)](#制作プロセス)
[![Stars](https://img.shields.io/github/stars/Chaotic-Pendulum/Gensokyo-3D?style=social)](https://github.com/Chaotic-Pendulum/Gensokyo-3D/stargazers)

[![X @jinrui_chen1](https://img.shields.io/badge/X-@jinrui__chen1-000000?logo=x&logoColor=white)](https://x.com/intent/follow?screen_name=jinrui_chen1)
[![Bilibili ClayChallen](https://img.shields.io/badge/Bilibili-ClayChallen-00A1D6?logo=bilibili&logoColor=white)](https://space.bilibili.com/3546794365553243)
[![Xiaohongshu](https://img.shields.io/badge/Xiaohongshu-Follow-FF2442?logo=xiaohongshu&logoColor=white)](https://www.xiaohongshu.com/user/profile/69aba098000000003402d1c5)

</div>

https://github.com/user-attachments/assets/d90c6b98-1a29-41f4-97be-72c7412b3ff3

## ダウンロードと使い方

> 🔧 **探索版を `1.1.6` に更新しました**：一部 CPU で起動しない不具合の修正（汎用 x86-64 ビルド）に加え、初期画質「流暢（Smooth）」起動、初期飛行速度（`15 m/s`）・ホイール速度調整・`Space` 二段ジャンプ・斜面ジャンプ時の地面抜け防止・結界通過時の歩行維持＆落下防止に対応しました。**旧版をお持ちの方は 4.6 MB の [`Play-Gensokyo.exe`](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.6/Play-Gensokyo.exe) だけ上書きすれば OK** です（`.pak` 8個の再取得は不要）。

| 公開データ | 入手先 | 動作環境・品質の違い |
|:--|:--|:--|
| **🎬 4K短編映像『花落之前』** | [単一ファイル 4K版](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/film-4k-v1.0/Gensokyo-Before-the-Petals-Fall-4K.mp4) をダウンロード（3分20秒、Blender フル品質プロジェクトから Cycles でオフラインレンダリング。2.7 GB H.264 マスター版は[リリースページ](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)） | 435 MB · HEVC 対応のスマホ・PC でそのまま再生可能 |
| **🧱 Blender フル品質プロジェクト**<br><sub>（動画・プレビュー画像と同品質）</sub> | まずは最小サイズの [鳥船遺跡](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W22-Trojan-Green-Asteroid.zip) を試すか、下のサムネイルをクリックしてエリア別にダウンロード（[全35パッケージ一覧](Scenes/README.md)） | 29.6 MiB〜 · **動画内の高精細モデル＆Cycles 照明・マテリアルをそのまま収録**（レンダリング・東方MMDステージ変換・二次創作に利用可） · **Blender 5.2.1** が必要（4.x など旧バージョンでは開くと強制終了します） |
| **🕹️ Windows リアルタイム探索版**<br><sub>（軽量化ビルド）</sub> | ランチャー兼本体の [Play-Gensokyo.exe](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.6/Play-Gensokyo.exe)（4.6 MB）を空フォルダに入れて起動し、**准备并进入** を押すと8個の `.pak` リソース（計 10.6 GiB）を自動取得——**この8個の分割 `.pak` に全33エリア＋全2,863室がすべて収録されています（GitHub の 2 GB 上限のため8分割しているだけで、全8個の取得が必須です）**。先に[リリースページ](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/skywalk-v1.1.1)から `.pak` を落として **选择资源包目录** で指定することも可能 | Win 10/11 x64 · D3D11 GPU · 実測：AMD Radeon 780M 内蔵GPUノート（32 GB メモリ）にて初期「流暢」画質 約30 fps（`F` キーで軽量 約48 fps ／ 最高画質 約18 fps に切替可） · **全33エリアをリアルタイムで飛び回れるよう軽量化したビルドです。映像と同品質の非削減モデル＆マテリアルが必要な場合は、上の35個の Blender フル品質プロジェクトをダウンロードしてください** |

### 🕹️ 探索版 5分クイックスタート

> 💡 **「飛ぶとすぐ終わる・箱庭っぽく見える」と感じたら？ この3つで本来のスケールを体験できます**：
> - **`T` キーで等身大の地上歩行（`1.66 m/s`）へ**：上空からの高速飛行は数秒で山一つを越えてしまいます。スポットに着いたら **`T` で地上に降りて石段や庭園を歩く**と、建築本来のスケール感が分かります。
> - **`L` キーで全 2,863 室の室内へ**：各エリアで **`L` を押すと部屋一覧（門牌簿）** が開きます（旧都 1,917室 ／ 畜生界 224室 ／ 人間の里 199室 ／ 妖怪の山 122室 ／ 紅魔館 103室）。**部屋名をクリックすると室内へ直行**します（`Shift`＋クリックで屋外ルートに沿って入場。**室内では `T` で歩行に切り替えると壁抜けせず見て回れます**。`Backspace` で元の場所へ復帰）。
> - **`Tab` と `N → B` で全 33 エリアを巡る**：**`Tab`** で全体マップから地上・地下33エリアへ直接移動でき、**`N → B`** で25対の結界を越えて冥界・月の都・天界・旧作魔界へ行き来できます。

1. **インストールと初回起動**：空フォルダを作成し（ドライブの空き容量 **37 GiB** 以上推奨）、[`Play-Gensokyo.exe`](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/skywalk-v1.1.6/Play-Gensokyo.exe) を入れてダブルクリックします。
   - **「Windows によって PC が保護されました」** と表示されたら → **「詳細情報」→「実行」** をクリックしてください（商用コード署名証明書を未取得のため初回のみ表示されます）。
   - ランチャーの **「准备并进入」** を押すと、既定のブラウザで8個の `.pak` リソース（計 10.6 GiB）が自動ダウンロードされ、検証・展開（初回のみ約3〜5分）の後に博麗神社へ入ります。次回以降はオフラインで起動でき、**起動時のロード画面は約30秒〜2分半ほどかかります**（SSD 速度やキャッシュ状況によります。フリーズではないのでプログレスバー完了までお待ちください）。
2. **入ったらまず試したい基本操作**（開始地点：博麗神社）：
   - **見回す・飛ぶ・ホイール速度調整**：**マウス左／右ドラッグ**で視点回転、`W A S D` で移動、`Space` で上昇、`Q` で下降、`Shift` で3倍加速。初期飛行速度は **`15 m/s`** で、**マウスホイール**で10段階（`1〜720 m/s`）に調整できます。自由飛行は屋根や山を越えられるよう当たり判定がないため、速すぎて地形を突き抜けたときは**ホイールを手前に回して減速**するか、**`R`** で開始位置へリセット、または **`T`** で地上に降りてください。
   - **地上歩行（当たり判定あり）＆ 二段ジャンプ**：**`T`** で地上に降りて歩けます（誤って地面の下に潜ってしまった場合も `T` で自動的に地上へ復帰します）。標準の歩行速度は **`1.66 m/s`**（`Shift` 早歩き **`3.94 m/s`**、歩行中も**マウスホイール**で歩速を微調整可能）。岩や柵に引っかかったときは **`Space` でジャンプ（2回押しで二段ジャンプ）**して乗り越えられ、再び飛ぶときは **`T`** で自由飛行に戻ります。
   - **別のエリアへ移動（全33エリア）**：**`Tab`** で全体マップ（輿図）を開き、行きたい場所をクリック（または矢印キー＋`Enter`）すると直接移動します。
   - **結界を越えて異界へ**：**`N`** で近くの結界を表示 → **`B`** で結界ゲート前へ移動 → `W` で歩いて／飛んで通過（または `E`。歩行中のまま結界を通過しても歩行モードが維持されます）。
   - **部屋一覧から室内へ（全2,863室）**：**`L`** で現在エリアの部屋一覧を開き（文字入力で検索、`Tab` で分類切替）、部屋名をクリックすると室内へ直行します（`Shift`＋クリックで屋外ルートに沿って入場）。室内では **`T`** で地上歩行に切り替えると壁抜けせず内装を見て回れ、**`Backspace`** で元の場所に戻ります。
   - **自動遊覧ルート**：数字キー **`1`〜`9`** で9本のエリア間ルートを自動巡航（例：`1` は人間の里から東麓山道を通って博麗神社へ巡航）。**マウスホイール**で速度調整、**`X`** でいつでも自由飛行に戻れます。
   - **画質切替 ／ 操作確認**：初期状態は「流暢」画質で起動します。ゲーム内で **`F`** を押すと4段階の画質プリセットを切り替えられます（外部GPU搭載機は高画質へ、内蔵GPUでさらに軽くしたい場合は軽量画質へ切替可能）。**`P`** でフレームレート表示、**`H`** でいつでもキーヘルプを開けます。

<details>
<summary><b>⌨️ クリックして開く：全キー操作一覧 ＆ Blender で開く際のヒント</b></summary>

<br>

**探索版のおすすめ初ルート**：開始地点は博麗神社です。`J` でメイン視点にリセット → `Tab` で全体マップを開き「人间之里（人間の里）」を選択 → `1` を押すと東麓山道に沿って神社まで自動巡航します。GPU 負荷が高い場合は `./Play-Gensokyo.exe --quality 1 --fps 30` で軽量起動できます。トラブルシューティングや別PCへのコピー手順は [Engine/README](Engine/README.md) を参照してください（アプリ内 UI は現在中国語表記です）。

| 操作 | キー |
|:--|:--|
| 視点回転・移動 | マウスボタンを押しながらドラッグ、W A S D |
| 移動速度の調整（飛行10段階 ／ 歩行6段階） | マウスホイール（初期値：飛行 15 m/s、歩行 1.66 m/s） |
| 飛行の上昇・下降・加速 | Space（上昇）、Q または Ctrl（下降）、Shift（加速 ／ 早歩き 3.94 m/s） |
| 飛行 ↔ 地上歩行の切り替え ／ 歩行ジャンプ | T（モード切替・地下からの地上復帰）、歩行中 Space でジャンプ（2回押しで二段ジャンプ） |
| 全体マップ・カメラプリセット・部屋一覧・初期位置 | Tab、K、L、R |
| 近くの結界を探す・異界へ転移 | N、B を押してから前進（または E） |
| 画質切り替え・FPS統計・キーヘルプ | F、P、H |

**Blender のヒント**：大規模シーンはまずソリッド表示に切り替えて空間配置を確認し、テンキー `0` でカメラ視点、`F12` でレンダリングしてください（内蔵スクリプトの実行は不要です）。地続きの山道を確認したい場合は、`人間の里`・`東麓山道`・`博麗神社` の3パッケージを合わせて開くと繋がりが分かります。

</details>

## 全33シーン一覧（画像クリックで `.blend` ZIP を直接ダウンロード）

<table>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/01-Hakurei-Shrine.zip"><img src="Gallery/scenes/01.jpg" alt="博麗神社と東部山境"></a><br><sub><b>01</b>　博麗神社と東部山境</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/02-Human-Village.zip"><img src="Gallery/scenes/02.jpg" alt="人間の里と田園"></a><br><sub><b>02</b>　人間の里と田園</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/03-Misty-Lake.zip"><img src="Gallery/scenes/03.jpg" alt="霧の湖と紅魔館"></a><br><sub><b>03</b>　霧の湖と紅魔館</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/04-Youkai-Mountain.zip"><img src="Gallery/scenes/04.jpg" alt="妖怪の山と守矢神社"></a><br><sub><b>04</b>　妖怪の山と守矢神社</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/05-Forest-of-Magic.zip"><img src="Gallery/scenes/05.jpg" alt="魔法の森と西側境界"></a><br><sub><b>05</b>　魔法の森と西側境界</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/06-Bamboo-Forest.zip"><img src="Gallery/scenes/06.jpg" alt="迷いの竹林と永遠亭"></a><br><sub><b>06</b>　迷いの竹林と永遠亭</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/07-Garden-of-the-Sun.zip"><img src="Gallery/scenes/07.jpg" alt="太陽の畑と山野"></a><br><sub><b>07</b>　太陽の畑と山野</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/08-Myouren-Temple.zip"><img src="Gallery/scenes/08.jpg" alt="命蓮寺と夢殿大祀廟"></a><br><sub><b>08</b>　命蓮寺と夢殿大祀廟</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/09-Former-Hell.zip"><img src="Gallery/scenes/09.jpg" alt="旧地獄・旧都と地霊殿"></a><br><sub><b>09</b>　旧地獄・旧都と地霊殿</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/10-Netherworld.zip"><img src="Gallery/scenes/10.jpg" alt="冥界と白玉楼"></a><br><sub><b>10</b>　冥界と白玉楼</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W11-Shining-Needle-Castle.zip"><img src="Gallery/scenes/W11.jpg" alt="輝針城と上空"></a><br><sub><b>11</b>　輝針城と上空</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W12-Sanzu-River.zip"><img src="Gallery/scenes/W12.jpg" alt="三途の川と彼岸"></a><br><sub><b>12</b>　三途の川と彼岸</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W13-Heaven.zip"><img src="Gallery/scenes/W13.jpg" alt="天界と玄雲海"></a><br><sub><b>13</b>　天界と玄雲海</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W14-Senkai.zip"><img src="Gallery/scenes/W14.jpg" alt="仙界と修行地"></a><br><sub><b>14</b>　仙界と修行地</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W15-Hell-and-Animal-Realm.zip"><img src="Gallery/scenes/W15.jpg" alt="地獄と畜生界"></a><br><sub><b>15</b>　地獄と畜生界</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W16-Lunar-Capital.zip"><img src="Gallery/scenes/W16.jpg" alt="月の都と静かの海"></a><br><sub><b>16</b>　月の都と静かの海</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W17-Dream-World.zip"><img src="Gallery/scenes/W17.jpg" alt="夢の世界"></a><br><sub><b>17</b>　夢の世界</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W18-Land-of-the-Back-Door.zip"><img src="Gallery/scenes/W18.jpg" alt="後戸の国"></a><br><sub><b>18</b>　後戸の国</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W19-Makai-and-Hokkai.zip"><img src="Gallery/scenes/W19.jpg" alt="魔界と法界"></a><br><sub><b>19</b>　魔界と法界</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W20-Yakumo-Residence.zip"><img src="Gallery/scenes/W20.jpg" alt="八雲邸と境界異景"></a><br><sub><b>20</b>　八雲邸と境界異景</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W21-Outside-World.zip"><img src="Gallery/scenes/W21.jpg" alt="外の世界と秘封倶楽部"></a><br><sub><b>21</b>　外の世界と秘封倶楽部</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W22-Trojan-Green-Asteroid.zip"><img src="Gallery/scenes/W22.jpg" alt="鳥船遺跡"></a><br><sub><b>22</b>　鳥船遺跡</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W23-Primate-Spirit-Garden.zip"><img src="Gallery/scenes/W23.jpg" alt="霊長園"></a><br><sub><b>23</b>　霊長園</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W24-Fantasy-World.zip"><img src="Gallery/scenes/W24.jpg" alt="夢幻世界と夢幻館"></a><br><sub><b>24</b>　夢幻世界と夢幻館</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W25-Eastern-Land.zip"><img src="Gallery/scenes/W25.jpg" alt="旧作・東の国と幻夢界"></a><br><sub><b>25</b>　旧作・東の国と幻夢界</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W26-Pandemonium.zip"><img src="Gallery/scenes/W26.jpg" alt="旧作・魔界と万魔殿"></a><br><sub><b>26</b>　旧作・魔界と万魔殿</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/W27-Classic-Hell.zip"><img src="Gallery/scenes/W27.jpg" alt="旧作・地獄"></a><br><sub><b>27</b>　旧作・地獄</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/13-Eastern-Foothills.zip"><img src="Gallery/scenes/13.jpg" alt="東麓山道と山裾"></a><br><sub><b>28</b>　東麓山道と山裾</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/14-Western-Woodlands.zip"><img src="Gallery/scenes/14.jpg" alt="西境林道と湖岸"></a><br><sub><b>29</b>　西境林道と湖岸</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/15-Southern-Fields.zip"><img src="Gallery/scenes/15.jpg" alt="南境原野と竹径"></a><br><sub><b>30</b>　南境原野と竹径</sub></td>
</tr>
<tr>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/16-Underground-Passage.zip"><img src="Gallery/scenes/16.jpg" alt="風穴と地底通路"></a><br><sub><b>31</b>　風穴と地底通路</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/17-Temple-Approach.zip"><img src="Gallery/scenes/17.jpg" alt="人里北郊と寺前参道"></a><br><sub><b>32</b>　人里北郊と寺前参道</sub></td>
<td width="33%" align="center"><a href="https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/download/v0.1.0/basin-Chozubachi.zip"><img src="Gallery/scenes/basin.jpg" alt="林下のつくばい（手水鉢）"></a><br><sub><b>33</b>　林下のつくばい（手水鉢）</sub></td>
</tr>
</table>

<sub>各サムネイルをクリックすると、そのエリア単体の `.zip` パッケージを取得できます。このほか共通アセット（`植生ライブラリ` と `水系・道路・境界接続`）2個を含めた全35パッケージの一覧・SHA-256 チェックサムは [Scenes/README](Scenes/README.md) にまとめています。</sub>

| モジュール | 内容とリンク |
|:--|:--|
| **Blender プロジェクト** | メイン27エリア + 接続地形5区間 + 共通ライブラリ2個 + 近景1シーン ＝ 計35 ZIP（5.80 GiB）、[エリア別ダウンロード](Scenes/README.md) |
| **Windows 探索版** | 全33エリアの連続飛行＆歩行、25対の結界ゲート、2,863室の建物・施設、リアルタイム光源、[実行＆ビルド手順](Engine/README.md) |
| **短編映像『花落之前』** | 全76カット、4,800フレーム、3840 × 1728（24 fps）。[`Cinematic/cut.py`](Cinematic/cut.py) からカット番号・フレーム番号指定で単フレーム再現可能 |
| **ソースコード** | [プロシージャル生成 `Generators/`](Generators/)、[リアルタイムエンジン `Engine/`](Engine/)、[カメラワーク `Cinematic/`](Cinematic/)、[検証ツール `Tools/`](Tools/) |

## 制作プロセス

最初に数枚のコンセプト画像で各エリアの空気感を決めたあと、プロシージャルモデリング用スクリプト、C++ / Direct3D 11 製のリアルタイム探索エンジン、短編映像76カット分のカメラ制御コードまで、すべて GPT-6.3 Astra が記述しました。建築物と地形はすべてコードから直接生成し、テクスチャと環境マップには [Poly Haven](https://polyhaven.com/) の CC0 アセットを使用しており、手作業でのポリゴン造形は一切行っていません。

リポジトリには Python 標準ライブラリだけで動く単体ジェネレータを2つ同梱しています。クローン後すぐに `.obj` メッシュを書き出せます：

```sh
python Generators/torifune/export.py shrine shrine.obj   # 天鳥船神社の木造軸組・灯籠・注連縄を書き出し
python Generators/torifune/export.py fig fig.obj         # 温室の絞め殺しの木（幹・気根・葉群）を書き出し
```

その他のスクリプト：[地形の境界接続・高低差テスト](Generators/terrain/terrain.py)　·　[短編『花落之前』の単フレーム再現](Cinematic/)　·　[探索版をソースからビルド](Engine/README.md#开发说明)

## 既知の制限とフィードバック

初回公開の `v0.1.0` では、以下の点にあらかじめご注意ください：

- **地理配置と建築解釈**：各エリアの方角・山川のスケール・室内構造は当チーム独自の空間解釈に基づくもので、原作設定の厳密な考証ではありません。公式設定との食い違いに気づかれた方は、ぜひスクリーンショットや出典を添えて [Issue](https://github.com/Chaotic-Pendulum/Gensokyo-3D/issues/new) で教えてください。
- **旧版シーンの未同梱**：短編映像のうち7カット（第20–22、43–44、51、66カット）で使われている「鏡水回廊」は初期ビルド依存のため今回の `v0.1.0` `.blend` パッケージには含まれていませんが、変換済み空間は Windows 探索版の中で歩いて入れます。
- **初回起動時の「Windows によって PC が保護されました」表示**：商用コード署名証明書を取得していないため、初回起動時に Windows SmartScreen の確認画面が出ます。「詳細情報 → 実行」で起動できます（エンジンの全ソースコードは [`Engine/`](Engine/) に公開しており、Python + Zig で自己ビルドも可能です）。
- **ダブルクリックしても反応がない ／ 動作が重い場合**：まず最新の `1.1.6` 版 EXE であることをご確認ください（AVX-512 非対応 CPU での起動修正および初期「流暢」画質設定を含みます）。動作が重い場合は `./Play-Gensokyo.exe --quality 1 --fps 30` での起動、またはゲーム内で `F` キーによる画質変更をお試しください。AMD Radeon 780M 内蔵GPUノート（32 GB メモリ）での実測では、プロセス本体で約 8.7 GB のメモリ、さらに内蔵GPUの共有VRAMとして約 7.9 GB のシステムメモリを使用します。
- **対応環境と不具合報告**：探索版は現在 64-bit Windows 10/11 対応（アプリ内 UI は中国語）です。起動不可やクラッシュが続く場合は、CPU・GPU 型番・メモリ容量・OS バージョン・`--repair` のコンソール出力を添えて [Issue](https://github.com/Chaotic-Pendulum/Gensokyo-3D/issues/new) でお知らせください。Pull Request も歓迎します。

## ライセンスと権利表記

- 本リポジトリのソースコードおよび当チームのオリジナル制作物は [MIT License](LICENSE) の下で公開しています。
- 『東方Project』の世界観・キャラクター・地名・原曲の著作権は上海アリス幻樂団（ZUN氏）に帰属します。本作は非公式の二次創作物であり、二次利用の際は[東方Project二次創作ガイドライン](https://touhou-project.news/guideline/)もあわせて遵守してください。
- シーンのマテリアルは Poly Haven（CC0）、同梱フォントは SIL Open Font License 1.1 に準拠しています。短編映像の編曲クレジット・環境音の出典は[短編リリースページ](https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/tag/film-4k-v1.0)、個別アセットの一覧は [NOTICE.md](NOTICE.md) をご覧ください。

制作：[Chaotic Pendulum（混沌摆科技）](https://github.com/Chaotic-Pendulum)
