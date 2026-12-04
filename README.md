# redbook-glut-cmake

[English](README.en.md) | 日本語

『OpenGL Programming Guide』（いわゆる「赤本」、Version 1.1）の
GLUT サンプル群を、Windows / macOS / Ubuntu で CMake ビルドできる
ようにするための足場です。最終目標は、軽いサンプルを選んで
NetBSD/x68k 上の Mesa（ソフトウェア描画）で試すことです。

## このリポジトリに入っているもの／いないもの

入っているのは**足場だけ**です：`CMakeLists.txt`、取得ロジック、
`patches/` 以下の小さなパッチ。
サンプル本体のソースは**置いていません**。CMake の構成時に公式
アーカイブからダウンロードし、固定した SHA-256 で照合してから
パッチを当てます。

- 取得元：SGI 公式の OpenGL 1.1 版 Programming Guide 用サンプル
  アーカイブ（1997年、C プログラム 56 本＋`jitter.h`）
  - <https://www.opengl.org/archives/resources/code/samples/redbook/>
  - アーカイブ：`redbook.zip`、2,649,715 バイト、
    SHA-256 `67823eb26d10ff3d0a8cea0e0bdbc463e0acaf310a6c56e5b89c0967045c1174`

## プラットフォーム別の GLUT 実装

| プラットフォーム | GLUT |
|---|---|
| macOS | Apple GLUT フレームワーク |
| Windows | freeglut（vcpkg 経由） |
| Ubuntu | freeglut（`freeglut3-dev`） |
| NetBSD | freeglut（pkgsrc `graphics/freeglut`、予定） |

## パッチ

| パッチ | 内容 |
|---|---|
| `0001-glut-include-apple-compat.patch` | 全56本：Apple では `<GLUT/glut.h>`、それ以外では `<GL/glut.h>` をインクルードするよう分岐。 |
| `0002-glu-callback-function-pointer-cast.patch` | `tess`、`tesswind`、`surface`、`trim`、`quadric`：`gluTessCallback` / `gluNurbsCallback` / `gluQuadricCallback` へ渡すコールバック（`glVertex3dv` を含む）をプロジェクト独自の `RBGLUfuncptr` 型へキャスト（Mesa GLU の `_GLUfuncptr` は Apple／Windows SDK の GLU ヘッダには無いため）。関数ポインタ型の不一致警告を消し、厳しいコンパイラでも通るようにする。 |

| `0003-varray-include-stdlib.patch` | `varray`：`exit()` を使うのに欠けていた `#include <stdlib.h>` を追加。最近の Clang（macOS）では暗黙宣言がエラーになる。 |

それ以外のパッチは不要でした。この配布物は `M_PI` を独自定数へ
置換済み、`near`/`far` の識別子問題も回避済みで、`aux` 依存も
データファイル読み込みもありません。

## ビルド

Ubuntu：

```sh
sudo apt install freeglut3-dev libglu1-mesa-dev libgl1-mesa-dev
cmake -S . -B build
cmake --build build -j
```

macOS（Apple GLUT、導入物なし）：

```sh
cmake -S . -B build
cmake --build build -j
```

Windows（vcpkg の freeglut）：

```powershell
vcpkg install freeglut:x64-windows
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_INSTALLATION_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
```

一部だけビルドする場合：

```sh
cmake -S . -B build -DREDBOOK_SAMPLES_FILTER="hello;lines;cube;planet"
```

## NetBSD/x68k：EGL オフスクリーン描画（検証済み）

NetBSD/x68k では窓を開く経路が使えません。X サーバ `X68k` に GLX
拡張が無く、どの GLUT 実装でも窓を開けないためです。代わりに、
軽いサンプルを **EGL 経由のオフスクリーン描画**（surfaceless
プラットフォーム＋pbuffer）で描きます。受け台は最小の GLUT シム
（[egl-shim/](egl-shim/)、設計は
[docs/egl-shim.ja.md](docs/egl-shim.ja.md)）で、1フレームだけ描いて
画像として書き出します。サンプル本体は無改造です。

ix68k ゲスト（68030、Mesa 21.3.7 softpipe、スワップ約288MB）で
検証済みです。第一陣の `hello`、`lines`、`smooth`、`cube`、
`planet` はすべて正しく描画でき、`cube` は Ubuntu の基準画像と
ピクセル完全一致でした。詳細・実行時間・注意点（特に、コンテキスト
作成で pix68k がリセットするため、pix68k はビルド専用であること）は
[docs/netbsd-egl.ja.md](docs/netbsd-egl.ja.md) にあります。

## SGI Advanced コレクション

SGI の上級コース「Programming with OpenGL: Advanced Graphics
Programming Techniques」のデモ92本も、対になるコレクションとして
[collections/](collections/) に足場を用意しています。NetBSD/x68k
での EGL オフスクリーン検証も進めており、結果は
[collections/docs/netbsd-egl.ja.md](collections/docs/netbsd-egl.ja.md)
にあります。詳しくは
[collections/README.md](collections/README.md) を参照してください。

## サンプル一覧

全56本の分類と NetBSD/x68k 候補の印は
[docs/samples.ja.md](docs/samples.ja.md) を参照してください。
Muse VM（Ubuntu）での検証結果は
[docs/build-report.ja.md](docs/build-report.ja.md) にあります。
