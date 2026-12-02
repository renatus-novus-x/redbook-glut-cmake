# EGL オフスクリーン GLUT シム — 設計と VM 検証

[English](egl-shim.md) | 日本語

## これは何のためにあるか

NetBSD/x68k の X サーバ (`X68k`) には GLX 拡張が無いため、どの
GLUT 実装でもそこで窓を開けません。一方 EGL はそのプラットフォーム
でも動作します。**surfaceless プラットフォーム**と **pbuffer
サーフェス**を使えば、Mesa はウィンドウシステム無しで描画できます
（ix68k で検証済み：`eglCreateContext` から `glReadPixels` までの
全経路が成功し、読み出したピクセルはクリア色と一致。NetBSD/x68k
作業の EGL 切り分け記録を参照）。

`egl-shim/` のシムは、その経路の上に作った最小の GLUT 置き換えです。
*無改造の*赤本サンプルにオフスクリーンでちょうど1フレーム描かせ、
結果を PPM 画像へ書き出します。使えるウィンドウシステムが無い
マシンでも、サンプルの描画を確認できます。

## 設計

* `egl-shim/include/GL/glut.h` — サンプルが使う範囲の API を宣言した
  GLUT 互換ヘッダ。インクルードパスで `egl-shim/include` を**先頭**に
  置くと、サンプルの `#include <GL/glut.h>` が本物の GLUT ではなく
  シムを拾います。サンプルソースは一切変更しません。
* `egl-shim/glut_shim.c` — 実装全体で、C99 の単一ファイルです。
  * `glutCreateWindow()` が EGL のセットアップを行います：
    プラットフォームディスプレイ（surfaceless を優先）、
    `eglInitialize`、`eglChooseConfig`（pbuffer 対応の RGB。
    サンプルのディスプレイモードが要求すれば深さ／ステンシル／
    アルファを追加。緩和した再試行1回）、OpenGL コンテキスト、
    `glutInitWindowSize()` のサイズ（既定 300×300）の pbuffer
    サーフェス、`eglMakeCurrent`。
  * EGL/Mesa が応えられないディスプレイモード要求 —
    `GLUT_INDEX`、`GLUT_ACCUM`、`GLUT_MULTISAMPLE`、`GLUT_STEREO` —
    は、それぞれ stderr に注記を出して無視します。
  * `glutMainLoop()` は決定的で一回きりです：リシェイプコールバック
    を（登録されていれば）1回、ディスプレイコールバックを1回呼び、
    フロントバッファを `glReadPixels` で読み出してバイナリ PPM
    （P6、左上原点になるよう行を反転）へ書き出します。その後復帰
    するので、サンプルの `main()` は正常終了します。
  * 入力／アイドルのコールバック（`glutKeyboardFunc`、
    `glutMouseFunc`、`glutSpecialFunc`、`glutIdleFunc`、…）は
    受け付けて保存しますが、決して呼びません。
    `glutPostRedisplay()` は何もしません。`glutSwapBuffers()` は
    `GLUT_DOUBLE` のときだけ交換します。したがって対話型サンプルは
    初期フレームを描きます — 静止画の確認に必要なのはまさに
    それです。
  * `glutWireCube()` と `glutWireSphere()` は、`cube` と `planet`
    が使うため含まれています。球は GLU の `GLU_LINE` quadric の
    見た目（極軸 +Z：緯度リング＋経度線）で描くので、絵は本物の
    GLUT ビルドと一致します。
  * 形状ヘルパーは、照明系サンプルが必要とする立体版もカバー
    します — `glutSolidSphere()`（GLU quadric、滑らかな法線）、
    `glutSolidCube()`、`glutWireCone()`／`glutSolidCone()`
    （GLU quadric）、`glutWireTorus()`／`glutSolidTorus()`
    （自前テッセレーション）で、後のバッチ向けです。
  * 出力パス：環境変数 `RB_SHIM_OUT`、無ければ
    `<ウィンドウタイトル>.ppm`（タイトルのディレクトリ部分は
    取り除くので、`argv[0]` をタイトルに渡すサンプルでも安全）。

### 移植性の制約（NetBSD ビルド向け）

* 素の C99 のみ — glibc 拡張、Linux 固有のヘッダや呼び出しは
  ありません。
* EGL 1.4 コア API のみ。`eglGetPlatformDisplay` は EGL 1.5 の
  ため、シムはそれと `eglGetPlatformDisplayEXT` 版を
  `eglGetProcAddress()` 経由で引きます。NetBSD base の Mesa
  21.3.7 が surfaceless プラットフォームを公開する経路がこれ
  です。どちらも無ければ `eglGetDisplay(EGL_DEFAULT_DISPLAY)` に
  落ち、そこでは Mesa が環境変数 `EGL_PLATFORM=surfaceless` に
  従います。`EGL_PLATFORM_SURFACELESS_MESA` の値はローカルに
  定義しているので、`<EGL/eglext.h>` は不要です。
* リンク行：シム自体は `-lEGL -lGL -lGLU`（立体の球／円錐
  ヘルパーが GLU quadric を使うため。NetBSD base には
  `/usr/X11R7` 配下に libGLU があり、実在確認済み）。サンプルは
  通常ビルドと同様に追加で `-lm` をリンクし、GLU を直接呼びます。

## CMake 連携

```
cmake -S . -B build-egl -DREDBOOK_EGL_SHIM=ON
cmake --build build-egl
```

`REDBOOK_EGL_SHIM` の既定は **OFF** で、`<sample>_egl` ターゲットを
*追加するだけ*です（サンプル一覧は `REDBOOK_EGL_SHIM_SAMPLES`、
既定は
`hello;lines;smooth;cube;planet;alpha;checker;colormat;light;material;model`）。
通常の56ターゲットには触れません。オプション追加後に既定の
構成／ビルドを再検証済みです（56/56 ビルド、`_egl` ターゲット無し）。

## VM 検証（Ubuntu、このマシン、2026-12-02）

環境：X サーバ無し（`DISPLAY` 未設定）、Mesa libEGL は base
インストールにあり、EGL 1.5／llvmpipe レンダラ。5本すべてが
終了コード0で終わり、各サンプルの `glutInitWindowSize()` が要求する
正確なサイズの PPM を生成しました。PPM→PNG 変換と統計は
`scripts/ppm2png.py` によるもので、画像は `docs/screenshots/egl-shim/`
にあります。

| サンプル | サイズ | 背景以外ピクセル | 色数 | 結果 |
|---|---|---|---|---|
| hello  | 250×250 | 15,625 (25.00%) | 2 | 黒地の中央に正確に 125×125 px の白い四角 — サンプルの 0.25–0.75 の四角形と一致。 |
| lines  | 400×150 | 1,065 (1.77%) | 2 | 線種パターンの5行（点線／破線／一点鎖線、太線の行、ストリップ）が x 50–349 に広がる、サンプルの描画どおり。 |
| smooth | 500×500 | 55,611 (22.24%) | 47,369 | 滑らかにシェーディングされた三角形で角が赤／緑／青。色数の多さがグラデーション補間（フラットシェーディングでないこと）を示す。 |
| cube   | 500×500 | 964 (0.39%) | 2 | サンプルの `glScalef(1,2,1)` で縦に×2へ伸びたワイヤフレーム立方体。bbox 84×168 が縦横比を裏付ける。 |
| planet | 500×500 | 6,300 (2.52%) | 2 | ワイヤフレームの太陽（同心の緯度リング＋放射状の経度線）と、x に +2 の小さな惑星。`GLUT_DOUBLE`＋`glutSwapBuffers` の経路も正しく読み出せる。 |

既存の Ubuntu ウィンドウスクリーンショット
（`docs/screenshots/ubuntu/`）との比較：そちらは切り抜かれた
ウィンドウキャプチャでサイズもまちまちのため、比較はピクセル単位
ではなく目視＋統計です。シムの5本すべてが、内容・向き・比率で
スクリーンショットと一致しました。検証中に実差異を1件見つけて
修正済みです：初期版の `glutWireSphere()` は +Y の極軸
（地球儀状の格子）を使っていましたが、GLU — したがって基準
スクリーンショット — は +Z で、シムは GLU に合わせてあります。

第二陣（2026-12-03 追加、同じ VM 環境。照明系サンプルでは新しい
`glutSolidSphere()` ヘルパーが使われます）：

| サンプル | サイズ | 背景以外ピクセル | 色数 | 結果 |
|---|---|---|---|---|
| alpha    | 200×200 | 17,068 (42.67%) | 4 | アルファブレンドされた三角形2つ — 黄（左）、シアン（右）、重なり部分はブレンドで明るく — サンプルの描画と一致。 |
| checker  | 250×250 | 9,476 (15.16%) | 2 | 透視のチェッカー柄テクスチャ四角形2つ（正面の平面と奥へ引ける側面）、テクスチャフィルタリング有効。 |
| colormat | 500×500 | 85,784 (34.31%) | 247 | `glutSolidSphere` による照明された球。カラーマテリアル追跡で初期の灰色の拡散色。 |
| light    | 500×500 | 85,784 (34.31%) | 247 | 白い鏡面ハイライトのある、`glutSolidSphere` による照明された球。colormat と同じ視点形状（そのため数値が同一）だが別の画像。 |
| material | 600×450 | 91,776 (33.99%) | 15,270 | 濃いティールのクリア色の上に、材質パラメータの異なる球の 3×4 グリッド — この組で最も豊かな画像で、材質ごとの照明を確認できる。 |
| model    | 500×500 | 1,601 (0.64%) | 2 | 実線の輪郭三角形1つと、平行移動・拡大縮小・回転（モデリング変換）による線種パターンのコピー3つ。 |

6本すべてが、内容・色・比率で Ubuntu のウィンドウスクリーン
ショットと一致します。画像は `docs/screenshots/egl-shim/`
（`alpha.png`、`checker.png`、`colormat.png`、`light.png`、
`material.png`、`model.png`）にあります。このバッチの NetBSD
実行はまだ行っていません。第一陣と同じ経路（pix68k でビルド、
ix68k で実行）になる見込みです。

## NetBSD/x68k 実地検証（2026-12-02〜2026-12-03）

第一陣は実際の NetBSD/x68k でも実行しました：pix68k ゲスト内で
ビルドし、ix68k ゲスト（68030、RAM 12 MB＋スワップ約 288 MB、
Mesa 21.3.7 softpipe）で実行。**5本すべて合格** — 終了コード0で、
出力は上記の VM 基準画像と一致しました（cube はピクセル完全一致、
他はラスタライズの丸めの範囲内）。環境・実行時間・サンプルごとの
数値の詳細：[docs/netbsd-egl.ja.md](netbsd-egl.ja.md)。

## NetBSD/x68k 向けに pix68k でビルドする

最終的な NetBSD バイナリは pix68k ゲスト内（68060、128 MB）で
ビルドし、ix68k へ持ち込みます。EGL 切り分けテストプログラムで
うまくいったのと同じ経路です。必要なファイルは、このリポジトリ
から正確に2つと、無改造のサンプルソースです：

| ファイル | 役割 | コンパイル単位 |
|---|---|---|
| `egl-shim/glut_shim.c` | シムの実装 | 1回コンパイルし、各サンプルへリンク（またはライブラリとしてアーカイブ） |
| `egl-shim/include/GL/glut.h` | シムのヘッダ | コンパイルしない。インクルードパスで `egl-shim/include` を**先頭**に置く |
| `<sample>.c`（redbook.zip から。パッチ適用済みコピーで可） | サンプル | 実行ファイルごとに1つ |

ゲスト内のネイティブビルド（NetBSD base には `/usr/X11R7` 配下に
EGL/GL/GLU のヘッダとライブラリがあります）：

```sh
CC=cc
CFLAGS="-O2 -I/path/to/egl-shim/include -I/usr/X11R7/include"
LIBS="-L/usr/X11R7/lib -Wl,-R/usr/X11R7/lib -lEGL -lGL -lGLU -lm"

$CC $CFLAGS -c glut_shim.c -o glut_shim.o
$CC $CFLAGS -o hello_egl  hello.c  glut_shim.o $LIBS
$CC $CFLAGS -o planet_egl planet.c glut_shim.o $LIBS
# … lines、smooth、cube も同じパターン
```

NetBSD 実行時の注意：

* **スワップ**：Mesa のソフトウェアラスタライザの下で GL
  コンテキストを作るには、EGL 切り分けテストで約 60 MB の
  スワップが必要でした。RAM 12 MB の ix68k ゲストはスワップ
  32 MB ではプロセスが kill され、256 MB のスワップファイル
  （合計約 288 MB）で全経路が完走しました。サンプル実行前に
  十分なスワップを用意してください。
* pix68k (68060) は `eglCreateContext` の内部でマシンがリセット
  します。先に切り分けたエミュレータ側の問題です — サンプルは
  ix68k（または実機）で実行し、pix68k ではビルドだけを行って
  ください。
* NetBSD のレンダラは llvmpipe ではなく softpipe（GL 3.3／
  Mesa 21.3.7）です（llvmpipe は m68k では利用できません）。
  そのため細部のラスタライズは上記の VM 画像とわずかに異なる
  場合があります。比較の基準は内容・色・比率です。
* PPM ファイルはホストへ持ち帰り、`scripts/ppm2png.py`
  （純粋な python3 標準ライブラリ）で変換・確認できます。
* 出力ファイル名は `RB_SHIM_OUT=<name>.ppm` で制御できます。
