# ビルド＆スクリーンショット報告 — 2026-12-02

[English](build-report.md) | 日本語

公式の赤本（OpenGL Programming Guide 1.1）アーカイブの全56本の
サンプルです。ソースは構成時に取得し（SHA-256 照合済み）、
`patches/` でパッチを当てます。足場の設計は README を参照して
ください。

## 概要

| OS | ツールチェイン | GLUT | ビルド | 警告 | スクリーンショット |
|---|---|---|---|---|---|
| Ubuntu (Muse VM) | gcc 13.3、CMake 3.28、永続 freeglut prefix (`~/workspace/tools/freeglut`) | freeglut 3.4 (prefix) | **56 / 56** | 0（パッチ適用後） | 47 ok / 3 blank / 6 プロセス無し |
| Windows 10 (DESKTOP-KC4KPMK) | MSVC 19.44 (VS 2022)、CMake 3.24、vcpkg ツールチェイン | freeglut 3.4.0 (vcpkg、導入済み) | **56 / 56** | 5 × C4005 マクロ再定義（上流の `near`/`far`/`NUMCOLORS` 定義、無害） | 52 ok / 3 blank / 1 窓無し |
| macOS 14.8.7 (Intel Mac mini) | Apple Clang、CMake 4.5.1 (Homebrew Cellar) | Apple GLUT フレームワーク | **56 / 56** | 7 × `-Wparentheses`（上流のチェッカーボードコードの `^` と `==`、無害） | 0 / 56 — ブロック、後述 |

## パッチで分かったこと（OS ごとに実際に壊れたもの）

1. `0001` GLUT インクルード：全ファイルが `<GL/glut.h>` を
   インクルードしますが、macOS では `<GLUT/glut.h>` が必要です。
   全56本を `#ifdef __APPLE__` の分岐にパッチしました。
2. `0002` GLU コールバック（Ubuntu で発見、その後2回改良）：
   `tess`、`tesswind`、`surface`、`trim`、`quadric` が、型付き
   関数ポインタを `gluTessCallback` / `gluNurbsCallback` /
   `gluQuadricCallback` へ渡します — Mesa GLU では互換性のない
   ポインタの警告が16件。最初の修正は `_GLUfuncptr` へのキャスト
   でしたが、これは Mesa GLU のヘッダに**しか**存在しないことが
   判明しました：Apple GLU では "use of undeclared identifier
   '_GLUfuncptr'" で失敗（55/56 ビルド）、Windows SDK の GLU でも
   同様に失敗（51/56 ビルド、エラー C2065）。最終的な修正：パッチ
   がその5ファイルにプロジェクト独自の typedef `RBGLUfuncptr`
   （Windows では `void (CALLBACK *)(void)`、それ以外では
   `void (*)(void)`）を定義し、それへキャストします。これで
   3 OS すべてで56本すべてがビルドできました。
3. `0003` `varray` が `<stdlib.h>` 無しで `exit()` を呼びます —
   最近の Clang（macOS）ではエラーです。インクルードを1行追加
   しました。
4. `0004` `tess` の `combineCallback` のヒープバッファ
   オーバーフロー（上流のバグ、macOS で実行時にクラッシュ） —
   後述の専用セクションを参照してください。

存在すると思っていたが**この配布物には無かった**問題（全56本の
ソースを走査して確認）：`aux` 依存なし、`M_PI` なし（本のコード
自体が独自定数で置換済み）、`near`/`far` 識別子の衝突なし
（上流で ifdef 済み）、データファイル読み込みなし。

ビルドシステムの注記：素の `git apply` はビルドツリー内からは
パッチを当てられません（ビルドディレクトリがクローン内にあると、
git がパスをリポジトリルート相対で接頭辞付けするため）。そのため
`cmake/FetchRedBook.cmake` は `patch` プログラムを優先し、
フォールバックとしてスタブの `GIT_DIR`/`GIT_WORK_TREE` 付きの
`git apply` を使います。また、CMake の展開は zip の単一トップ
レベルディレクトリ `redbook/` を平らにします。取得モジュールは
どちらのレイアウトも受け付けます。

## 追記 2026-12-02（同日後刻）：macOS での `tess` クラッシュ — 原因と修正

macOS のスクリーンショット実行では実際には全サンプルが起動して
いて、そのうち1本がクラッシュしていました：ユーザーが `tess` の
macOS クラッシュレポートを提供しました（2026-12-02 06:46、
SIGABRT）。スタック：`tess` の `init` → `gluTessEndPolygon` →
`__gl_computeInterior` → `WalkDirtyRegions` → `CheckForIntersect`
→ `__gl_meshSplice`（すべて Apple の `libGLU.dylib` 内）→
`nanov2_malloc` → `nanov2_guard_corruption_detected` → `abort`。
つまりヒープ破壊は、テッセレータが行った malloc の最中に Apple
GLU の内部で*検出*された、ということです。

調査と切り分け：

- Mac 上で再現（GUI セッションの LaunchAgent、スクリーンショット
  実行と同じ方法）：0001–0003 パッチ適用済みビルドが rc=134
  (SIGABRT) で終了し、同一スタックの新しいクラッシュレポートを
  生成しました（`tess-2026-12-02-074903.ips`）。
- パッチ 0002 は原因では**ありません**：上流の `tess.c` に
  パッチ 0001 のみを当てた Mac バイナリ（元のキャスト無し
  コールバック引数、`RBGLUfuncptr` 無し）でも同じように
  クラッシュしました（`tess_orig-2026-12-02-075012.ips`）。
  `tess.c` のコールバック署名も GLU 仕様と一致しています
  （特に `GLU_TESS_COMBINE`：`void (GLdouble coords[3], GLdouble
  *vertex_data[4], GLfloat weight[4], GLdouble **dataOut)`）。
- 真因は **`tess.c` の `combineCallback` の上流バグ**です：
  星の頂点は6つの double（xyz + rgb）を持ち、コールバックは
  `malloc(6 * sizeof(GLdouble))` を確保しますが、補間ループは
  `for (i = 3; i < 7; i++)` で回り、確保範囲の1要素（8バイト）先の
  `vertex[6]` へ書き込み、`vertex_data[*][6]` を範囲外読み
  します。Ubuntu の AddressSanitizer はまさにこれを報告します —
  heap-buffer-overflow、`combineCallback` での WRITE of size 8、
  48バイト領域の直後 0 バイト — パッチ無しの上流ソースと
  0001–0003 パッチ適用済みソースの**両方**で、macOS の
  クラッシュと同じ `gluTessEndPolygon` の呼び出し経路です。
  glibc と Windows CRT は上書きを許容する（チャンクの余裕）ため
  Ubuntu/Windows では `tess` が正しく描画できました。macOS の
  アロケータのガードがこれを検出し、次の malloc がたまたま
  Apple GLU の内部だったため、クラッシュが libGLU のバグの
  *ように見えた*のです。
- 修正：新しいパッチ `0004-tess-combine-heap-overflow.patch` が
  ループの上限を `i < 6` に変更します（実際に存在する3つの色
  成分だけを補間）。
- 他の GLU テッセレーション／NURBS／quadric サンプルにはこの
  バグはありません（`tesswind` の combine は3成分だけを確保・
  書き込みし、`surface`/`trim`/`quadric` はエラーコールバック
  だけを登録します）。修正の前後を通じて、macOS でクラッシュ
  したものはありません。
- 修正後に3 OS すべてで再検証：
  - Ubuntu：新規ビルド 56/56。修正済み `tess` の ASan ビルドは
    クリーンに動作してメインループに留まり、`tess`、`tesswind`、
    `surface`、`trim`、`quadric` はすべて Xvfb 下で生存。
  - Windows：フルリビルド 56/56 (BUILD_RC=0)。スクリーンショット
    一巡を再実行 — `tess`、`tesswind`、`surface`、`trim`、
    `quadric` はすべて内容ありで取得（PrintWindow ok）。
  - macOS：4パッチすべてでフルリビルド 56/56。`tess` は今や
    **生存**し（以前は rc=134）、`tesswind`、`surface`、`trim`、
    `quadric` も同様。新しいクラッシュレポートはありません。

## 実行時確認（Ubuntu VM、Xvfb :98、Mesa llvmpipe）

56本中50本が3秒間 GLUT メインループに留まりました。例外：

- `aaindex`、`fogindex` — 起動時に終了：freeglut が "FBConfig
  with necessary capabilities not found" と報告（llvmpipe が
  カラーインデックスのビジュアルを提供しない）。
- `accanti`、`accpersp`、`dof` — 同じエラー（llvmpipe では
  アキュムレーションバッファのビジュアル無し）。3本とも
  Windows では正常に動作します（そちらのコンタクトシート参照）。
- `texprox` — テクスチャプロキシのテスト結果を stdout へ出力
  した後に設計どおり 0 で終了。どの OS でも実質的な窓の内容は
  ありません。

## スクリーンショット

方法：Ubuntu — Xvfb :98 + ffmpeg x11grab、自動切り抜き
（`scripts/screenshot-vm.py`）。Windows — 対話セッションの
スケジュールタスクで、PrintWindow による窓のみの取得
（`scripts/screenshot-windows.ps1`）。macOS — GUI セッションの
LaunchAgent（`scripts/screenshot-macos.sh`）。

- Ubuntu：`docs/screenshots/ubuntu/` (47) +
  `docs/screenshots/ubuntu-contact-sheet.png`
- Windows：`docs/screenshots/windows/` (52) +
  `docs/screenshots/windows-contact-sheet.png`
- Ubuntu と Windows の**両方**で真っ黒（したがって環境の不具合
  ではなくサンプルの性質）：`feedback`（フィードバックモードの
  デモ。本当の出力は stdout のトークン一覧）、`stencil`
  （この構成では初期フレームが黒く描画される）、`unproject`
  （設計上、マウスクリック後にのみ描画）。
- macOS：**画面収録の許可 (TCC) でブロック**。証拠：GUI
  セッションの LaunchAgent から取った全画面キャプチャには
  デスクトップの壁紙とサンプルのメニューバー（アプリが最前面）
  は映りますが、窓は決して映りません。ウィンドウ ID 指定の取得
  （`screencapture -l`）は "could not create image from window"
  で失敗します。窓自体は存在します — CoreGraphics は例えば
  `hello` を (100, 72)、250×250 で一覧します。許可の付与には
  Mac の前でのユーザー操作（システム設定 → プライバシーと
  セキュリティ → 画面収録）が必要で、取得するバイナリの署名に
  紐付きます。そのため Mac のスクリーンショット一式は、Mac の
  前でのユーザー操作1回を要する残件として残します。視覚確認は
  Ubuntu/Windows の一式でカバーしています。

## サンプルごとの表

ビルドは全サンプルが3 OS すべてで ✓。スクリーンショットの状態：
ok = 内容のある初期フレームを取得、blank = 窓は取得できたが
初期フレームが真っ黒（注記参照）、no-process / no-window =
プログラムが既に終了していたか取得可能な窓が無かった、
blocked-tcc = 上記の macOS 許可の問題。

| サンプル | Ubuntu ビルド | Ubuntu 撮影 | Windows ビルド | Windows 撮影 | macOS ビルド | macOS 撮影 |
|---|:---:|---|:---:|---|:---:|---|
| aaindex | ✓ | no-process | ✓ | ok | ✓ | blocked-tcc |
| aapoly | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| aargb | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| accanti | ✓ | no-process | ✓ | ok | ✓ | blocked-tcc |
| accpersp | ✓ | no-process | ✓ | ok | ✓ | blocked-tcc |
| alpha | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| alpha3D | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| bezcurve | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| bezmesh | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| bezsurf | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| checker | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| clip | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| colormat | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| cube | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| dof | ✓ | no-process | ✓ | ok | ✓ | blocked-tcc |
| double | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| drawf | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| feedback | ✓ | blank | ✓ | blank | ✓ | blocked-tcc |
| fog | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| fogindex | ✓ | no-process | ✓ | ok | ✓ | blocked-tcc |
| font | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| hello | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| image | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| light | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| lines | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| list | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| material | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| mipmap | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| model | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| movelight | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| pickdepth | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| picksquare | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| planet | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| polyoff | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| polys | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| quadric | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| robot | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| scene | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| select | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| smooth | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| stencil | ✓ | blank | ✓ | blank | ✓ | blocked-tcc |
| stroke | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| surface | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| teapots | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| tess | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| tesswind | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| texbind | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| texgen | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| texprox | ✓ | no-process | ✓ | no-window | ✓ | blocked-tcc |
| texsub | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| texturesurf | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| torus | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| trim | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| unproject | ✓ | blank | ✓ | blank | ✓ | blocked-tcc |
| varray | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| wrap | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |

## 残件

- macOS スクリーンショット：Mac の前で画面収録の許可を付与し、
  LaunchAgent 経由で `scripts/screenshot-macos.sh` を再実行する
  必要があります。
- CI：リポジトリは
  <https://github.com/renatus-novus-x/redbook-glut-cmake> として
  公開され、GitHub Actions の3ワークフロー（ubuntu / macos /
  windows）すべてが初回 push（2026-12-02）で成功しました。
- 次の段階（別チャット）：軽いサンプル（`docs/samples.ja.md` の
  ★）を選んで、NetBSD/x68k 上の Mesa で試します。
