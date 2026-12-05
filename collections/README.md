# collections — SGI Advanced サンプル

[English](README.en.md) | 日本語

SGI のコース「Programming with OpenGL: Advanced Graphics
Programming Techniques」（SIGGRAPH '96 / '97 / '99）のデモ
プログラム群を、CMake でビルドできるようにするための足場です。
赤本サンプル（リポジトリ直下）と対になるコレクションで、全体像は
[直下の README](../README.md) を参照してください。

## このコレクションに入っているもの／いないもの

入っているのは**足場だけ**です：`CMakeLists.txt`、取得ロジック、
各コレクションの対応表（`manifest.tsv`）と `patches/` 以下の
小さなパッチ。
サンプル本体のソースは**置いていません**。CMake の構成時に
GLUT 3.7 配布物からダウンロードし、固定した SHA-256 で照合して
からパッチを当てます。取得元の詳細は
[sources.lock](sources.lock) にあります。

- GLUT 3.7 配布物：`glut-3.7.tar.gz`、3,151,216 バイト、
  SHA-256 `7dc4b890a42689bf4ef7d53af0f87c1597574a1bba139a9bc3c82602c6ca09cf`
  - <https://www.opengl.org/resources/libraries/glut/glut-3.7.tar.gz>
- 一部のサンプルが実行時に読む画像データは、Debian の
  `glut-data` パッケージから別途取得します（ビルドには不要）。

## コレクション構成

| ディレクトリ | 内容 |
|---|---|
| `advanced97/` | SIGGRAPH '97 コースのデモ一覧への対応。実体は GLUT 3.7 配布物の `progs/advanced`（'96）と `progs/advanced97`（'97）。 |
| `advanced99/` | SIGGRAPH '99 コースのデモ一覧への対応。'99 専用のソースアーカイブは存在しないため、各デモを GLUT 3.7 配布物内の実体に対応付けています。 |

プログラムは全92本（`progs/advanced` 42本＋`progs/advanced97`
50本）で、ターゲット名は `adv_<名前>` / `adv97_<名前>` です。
コース一覧と実体の対応は各コレクションの `manifest.tsv` に
あります。

## ビルド

独立した CMake プロジェクトです（直下の赤本プロジェクトには
影響しません）。GLUT は赤本側と同じ方針で、macOS は Apple GLUT
フレームワーク、それ以外は freeglut です。

```sh
cmake -S collections -B build-advanced
cmake --build build-advanced -j
```

## NetBSD/x68k：EGL シム版

赤本側と同じ EGL シム（[../egl-shim/](../egl-shim/)）に対する
`<ターゲット>_egl` 版もビルドできます。

```sh
cmake -S collections -B build-advanced -DADVANCED_EGL_SHIM=ON
cmake --build build-advanced -j
```

92本中**89本**がシムでビルド可能です。対象外は3本です：
`zcomposite` の2本（絵全体が GLUT のオーバーレイプレーン依存）と
`videoresize`（SGI のビデオリサイズパネル自体が題材で、
オフスクリーンでは意味を持たないため）。

## 検証結果と画像

- NetBSD/x68k での実地検証：
  [docs/netbsd-egl.ja.md](docs/netbsd-egl.ja.md) —
  シムでビルド可能な89本のうち53本に記録があります
  （合格50本＋「終了すること自体がホストと一致」の記録のみ3本）。
  検証は継続中です。生成画像は
  [docs/screenshots/netbsd-egl/](docs/screenshots/netbsd-egl/)
  にあります。
- ホスト3環境（Ubuntu / Windows / macOS）の撮影・ビルド集計：
  [docs/host-screenshots-report.md](docs/host-screenshots-report.md)
  （日本語のみ）。撮影画像は
  [docs/screenshots/ubuntu/](docs/screenshots/ubuntu/)（67枚）と
  [docs/screenshots/windows/](docs/screenshots/windows/)（86枚）
  にあります。macOS はビルド 92/92 成功で、撮影は Mac 本体での
  画面収録許可待ちです。
