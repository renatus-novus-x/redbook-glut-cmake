# SGI Advanced コレクション ホスト3環境の撮影・ビルド集計レポート

対象: `collections/` の SGI「Programming with OpenGL: Advanced Graphics
Programming Techniques」サンプル全92本（`adv_*` = progs/advanced 43本、
`adv97_*` = progs/advanced97 49本）。実施日: 2026-12-03。
スクリーンショットと各環境の生結果は `docs/screenshots/` 配下
（`ubuntu/`、`windows/`、`macos/` フォルダと、各コンタクトシート）。

## まとめ

| 環境 | ビルド | 撮影成功 | 真っ黒・真っ白 | 起動失敗 | 備考 |
|---|---|---|---|---|---|
| Ubuntu (Xvfb + llvmpipe, freeglut) | 92/92 | 67 | 5 (blank) | 20 (exit) | exit の主因はアキュムレーション |
| Windows (DESKTOP-KC4KPMK, NVIDIA, freeglut) | 90/92 | 80 | 6 (黒3・白3) | 4 | ビルド失敗2本は MSVC 非互換 |
| macOS (Mac mini, Apple GLUT) | 92/92 | 0 | — | — | 撮影は画面収録許可 (TCC) 待ち |

## Ubuntu: exit 20本の理由分類

- **アキュムレーションバッファの visual が取れない: 16本。**
  freeglut が `FBConfig with necessary capabilities not found` で終了した。
  16本すべてがソースで `GLUT_ACCUM` を要求していることを確認した
  （accconvolve, accumaa (97), chromakey, chromakey_fancy, interp,
  multiaccumaa, noise, softshadow2, spectral, accumaa (advanced),
  convolve, field, genmipmap, imgproc, motionblur, softshadow）。
  Xvfb + llvmpipe の FBConfig にはアキュムレーションビットを持つものが
  無いためで、プログラム側の問題ではない。対照として Windows
  (NVIDIA ドライバ) ではアキュムレーション付き visual が提供され、
  同じ16本はすべて起動できている（うち chromakey のみ初回フレームが
  真っ黒だった）。
- **実行時データ不足: 3本。** glut-data 3.7 配布に含まれないファイルを
  要求して終了した: adv97_bubble (`data/cv.rgb`)、adv97_bump
  (`data/ogllogo.bw`)、adv97_volume (`data/skull/skull0.la` ほか頭蓋
  データ一式）。Windows でも同じ3本が同じ理由で起動失敗しており、
  環境ではなく配布物の欠落が原因。
- **拡張機能の不足: 1本。** adv_occlude が、実装に
  EXT_histogram / EXT_blend_logic_op のどちらも無いと報告して終了した。
  Windows (OpenGL 4.6 / NVIDIA) でも同じ理由で起動失敗しており、
  現行の実装では両環境ともこの2拡張を提供していない。

blank 5本（起動はするが初回フレームが単色）: adv97_genspheremap、
adv97_paint、adv97_sbias、adv97_zcomposite、adv_textext。
Windows との対照では、paint は対話型のお絵描きプログラムで白い
キャンバスが初期状態、textext は撮影フレームに文字が写っていなかった
もので、どちらも「描画できない」わけではない。genspheremap と
zcomposite (97) は Windows でも真っ黒だった。

## Windows: 本ごとの集計

`windows/results.txt` の集計: OK 80、BLACK 3
(adv97_chromakey, adv97_genspheremap, adv97_zcomposite)、
BLANK WHITE 3 (adv97_paint, adv97_sbias, adv_textext)、
LAUNCH FAILED 4、BUILD FAILED 2。撮影できた PNG は 86枚
（OK 80 + 黒3 + 白3）。

- LAUNCH FAILED 4本の内訳: データ不足3本（bubble, bump, volume、
  Ubuntu と同一）、拡張不足1本（adv_occlude、Ubuntu と同一）。
  当初は glutInit 欠落の2本（adv_envmap, adv_shadowmap）も
  起動失敗だったが、0002 パッチ適用後に再撮影して OK になった
  （下記）。
- BUILD FAILED 2本: adv_videoresize（`unistd.h` を要求する Unix
  専用ソース）、adv_vox（`rand()` の呼び出しが MSVC の CRT と
  非互換）。どちらも上流ソース自体の移植性問題。

## macOS の状況

- **ビルドは 92/92 成功**（Intel Mac mini、macOS 14.8.7、Apple GLUT
  フレームワーク）。ただし試行レベルの回避策が2点必要だった。
  いずれもリポジトリには未反映で、今後の課題として記録する。
  1. サンプルは `<GL/glut.h>` を include するが、macOS には
     `<GLUT/glut.h>` しかない。ローカルに置いた橋渡し用ヘッダ
     （`GL/glut.h` 等からフレームワークヘッダへ転送）を
     `-I` で渡して回避した。赤本側は同じ問題をパッチ0001で
     解決しており、collections 側にも Apple 用 include パッチが
     要る。
  2. 現在の Apple clang は K&R 時代の暗黙の int／関数宣言を
     エラーにするため、`-Wno-error=implicit-int
     -Wno-error=implicit-function-declaration` を付けて警告に
     戻した。
- **撮影は 0/92 で、画面収録許可 (TCC) 待ちと確定した。**
  2026-12-03 に LaunchAgent 経由で1本だけ試行した: adv_shadowvol は
  起動してウィンドウも存在した（ウィンドウID 1891 を取得）が、
  `screencapture` が `could not create image from window` で
  失敗し（rc=1）、画像は生成されなかった。赤本の macOS 撮影で
  判明したのと同じ壁で、Mac 本体側で一度だけ画面収録許可を
  与える操作が必要。試行用の LaunchAgent は撤去済みで、試行
  スクリプトとログは Mac の `~/adv-shots/` に残してある。
  詳細は `docs/screenshots/macos/results.txt`。

## 0002 パッチについて

`collections/advanced99/patches/0002-add-missing-glutinit.patch`
（未追跡ファイルとして作業ツリーにある）:
progs/advanced の `envmap.c` と `shadowmap.c` は、`glutInit()` を
呼ばずに `glutInitDisplayMode()` / `glutCreateWindow()` を呼んで
いる。寛容な GLUT 実装では動くが、freeglut は
「Function <glutCreateWindow> called without first calling
'glutInit'」と報告して終了させる。パッチは両ファイルの `main()`
先頭に `glutInit(&argc, argv);` を1行ずつ追加する。
Windows 撮影でこの2本が起動失敗したことで顕在化した。
Ubuntu 撮影時のビルドツリーと、今回の macOS ビルドでは、
Fetch のパッチ適用により修正済みのソースでビルドされている
（パッチ済みソースと macOS の configure ログで確認）。
2026-12-04 に Windows 側の作業コピーへも 0002 を適用して
この2本だけを再ビルド・再撮影し、両本とも正常な描画
（envmap は環境マップを映すトーラス、shadowmap は球と箱の
影マップのシーン）を確認した。

## 本ごとの結果一覧

Ubuntu は `ubuntu/results.txt` のステータス（ok / blank /
exit(rc=1)）、Windows は `windows/results.txt` の分類、macOS は
ビルド成否（撮影は全本未取得・TCC 待ち）。

| サンプル | Ubuntu | Windows | macOS ビルド |
|---|---|---|---|
| adv97_accconvolve | exit(rc=1) | OK | ビルド成功 |
| adv97_accumaa | exit(rc=1) | OK | ビルド成功 |
| adv97_alphablend | ok | OK | ビルド成功 |
| adv97_alphablendnosort | ok | OK | ビルド成功 |
| adv97_billboard | ok | OK | ビルド成功 |
| adv97_bubble | exit(rc=1) | LAUNCH FAILED | ビルド成功 |
| adv97_bump | exit(rc=1) | LAUNCH FAILED | ビルド成功 |
| adv97_chromakey | exit(rc=1) | BLACK | ビルド成功 |
| adv97_chromakey_fancy | exit(rc=1) | OK | ビルド成功 |
| adv97_cloud | ok | OK | ビルド成功 |
| adv97_cloudl | ok | OK | ビルド成功 |
| adv97_complexity | ok | OK | ビルド成功 |
| adv97_csg | ok | OK | ビルド成功 |
| adv97_decal | ok | OK | ビルド成功 |
| adv97_dissolve | ok | OK | ビルド成功 |
| adv97_explode | ok | OK | ビルド成功 |
| adv97_fire | ok | OK | ビルド成功 |
| adv97_genspheremap | blank | BLACK | ビルド成功 |
| adv97_highlight | ok | OK | ビルド成功 |
| adv97_interp | exit(rc=1) | OK | ビルド成功 |
| adv97_lightmap | ok | OK | ビルド成功 |
| adv97_lightp | ok | OK | ビルド成功 |
| adv97_line | ok | OK | ビルド成功 |
| adv97_multiaccumaa | exit(rc=1) | OK | ビルド成功 |
| adv97_multialphablend | ok | OK | ビルド成功 |
| adv97_multialphablendnosort | ok | OK | ビルド成功 |
| adv97_multimirror | ok | OK | ビルド成功 |
| adv97_multiscreendoor | ok | OK | ビルド成功 |
| adv97_multispheremap | ok | OK | ビルド成功 |
| adv97_noise | exit(rc=1) | OK | ビルド成功 |
| adv97_nthsurfdemo | ok | OK | ビルド成功 |
| adv97_paint | blank | BLANK WHITE | ビルド成功 |
| adv97_projtex | ok | OK | ビルド成功 |
| adv97_sbias | blank | BLANK WHITE | ビルド成功 |
| adv97_screendoor | ok | OK | ビルド成功 |
| adv97_smoke | ok | OK | ビルド成功 |
| adv97_softshadow2 | exit(rc=1) | OK | ビルド成功 |
| adv97_spectral | exit(rc=1) | OK | ビルド成功 |
| adv97_tess | ok | OK | ビルド成功 |
| adv97_texgen | ok | OK | ビルド成功 |
| adv97_texmovie | ok | OK | ビルド成功 |
| adv97_texpage | ok | OK | ビルド成功 |
| adv97_textile | ok | OK | ビルド成功 |
| adv97_underwater | ok | OK | ビルド成功 |
| adv97_usespheremap | ok | OK | ビルド成功 |
| adv97_vapor | ok | OK | ビルド成功 |
| adv97_volume | exit(rc=1) | LAUNCH FAILED | ビルド成功 |
| adv97_warp | ok | OK | ビルド成功 |
| adv97_water | ok | OK | ビルド成功 |
| adv97_zcomposite | blank | BLACK | ビルド成功 |
| adv_accumaa | exit(rc=1) | OK | ビルド成功 |
| adv_af_depthcue | ok | OK | ビルド成功 |
| adv_af_teapots | ok | OK | ビルド成功 |
| adv_boundary | ok | OK | ビルド成功 |
| adv_comp | ok | OK | ビルド成功 |
| adv_convolve | exit(rc=1) | OK | ビルド成功 |
| adv_csg | ok | OK | ビルド成功 |
| adv_decal | ok | OK | ビルド成功 |
| adv_dissolve | ok | OK | ビルド成功 |
| adv_envmap | ok | ok（0002 適用後に再撮影） | ビルド成功 |
| adv_envphong | ok | OK | ビルド成功 |
| adv_field | exit(rc=1) | OK | ビルド成功 |
| adv_genmipmap | exit(rc=1) | OK | ビルド成功 |
| adv_haloed | ok | OK | ビルド成功 |
| adv_hello2rts | ok | OK | ビルド成功 |
| adv_hiddenline | ok | OK | ビルド成功 |
| adv_imgproc | exit(rc=1) | OK | ビルド成功 |
| adv_mipmap_lines | ok | OK | ビルド成功 |
| adv_motionblur | exit(rc=1) | OK | ビルド成功 |
| adv_multilight | ok | OK | ビルド成功 |
| adv_occlude | exit(rc=1) | LAUNCH FAILED | ビルド成功 |
| adv_pointburst | ok | OK | ビルド成功 |
| adv_projshadow | ok | OK | ビルド成功 |
| adv_projtex | ok | OK | ビルド成功 |
| adv_rasonly | ok | OK | ビルド成功 |
| adv_redblue_stereo | ok | OK | ビルド成功 |
| adv_sgiflag | ok | OK | ビルド成功 |
| adv_shadowfun | ok | OK | ビルド成功 |
| adv_shadowmap | ok | ok（0002 適用後に再撮影） | ビルド成功 |
| adv_shadowvol | ok | OK | ビルド成功 |
| adv_silhouette | ok | OK | ビルド成功 |
| adv_softshadow | exit(rc=1) | OK | ビルド成功 |
| adv_tess | ok | OK | ビルド成功 |
| adv_textext | blank | BLANK WHITE | ビルド成功 |
| adv_textile | ok | OK | ビルド成功 |
| adv_textrim | ok | OK | ビルド成功 |
| adv_texwinalign | ok | OK | ビルド成功 |
| adv_tvertex | ok | OK | ビルド成功 |
| adv_videoresize | ok | BUILD FAILED | ビルド成功 |
| adv_vox | ok | BUILD FAILED | ビルド成功 |
| adv_warp | ok | OK | ビルド成功 |
| adv_zcomposite | ok | OK | ビルド成功 |

## 残件

- macOS の撮影: Mac 本体で画面収録許可を与えた後、赤本側の
  `scripts/screenshot-macos.sh` と同じ方式で再試行する。
- macOS ビルドの回避策2点（include の橋渡し、暗黙宣言の警告化）を、
  collections 側の正式な対応（Apple 用パッチ／CMake 設定）に
  取り込むかどうかは未決定。
- データ不足3本（bubble, bump, volume）は、不足ファイルの出所が
  判明しない限り両環境とも起動できない。
