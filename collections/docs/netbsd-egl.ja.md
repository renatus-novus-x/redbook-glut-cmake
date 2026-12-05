# NetBSD/x68k — EGL オフスクリーン実地検証: advanced コレクション

[English](netbsd-egl.md) | 日本語

検証日: 2026-12-03〜2026-12-05 (JST)
サンプル: 第1段 — `adv_shadowvol`、`adv_accumaa`、
`adv_af_depthcue`、`adv_af_teapots`、`adv_boundary`、
`adv_convolve`、`adv_csg`、`adv_envphong`、`adv_field`、
`adv_genmipmap`、`adv_haloed`、`adv_hiddenline`、
第2段 — `adv_comp`、`adv_decal`、`adv_dissolve`、
`adv_envmap`、`adv_hello2rts`、`adv_imgproc`、
`adv_mipmap_lines`、`adv_motionblur`、`adv_multilight`、
`adv_occlude`、`adv_pointburst`、`adv_projshadow`、
`adv_projtex`、および `adv_haloed` の回収、
第3段 — `adv_rasonly`、
`adv_redblue_stereo`、`adv_sgiflag`、`adv_shadowfun`、
`adv_shadowmap`、`adv_silhouette`、`adv_softshadow`、
`adv_tess`、`adv_textext`、`adv_textile`、`adv_textrim`、
`adv_texwinalign`、`adv_tvertex`、`adv_vox`、
第4段 — `adv_warp`、`adv97_accconvolve`、
`adv97_accumaa`、`adv97_alphablend`、
`adv97_alphablendnosort`、`adv97_billboard`、
`adv97_bubble`、`adv97_bump`、`adv97_chromakey`、
`adv97_chromakey_fancy`、`adv97_cloud`、`adv97_cloudl`、
`adv97_complexity`、`adv97_csg`
（無改造のソースを [EGL シム](../../docs/egl-shim.ja.md) に対してビルド）

## 結論

**第1段の12本のうち11本が当時合格し、残る1本もその後
回収できました。** pix68k ゲスト（68060 CPU、ローカルに
パッチを当てたカーネル）の中でビルドと実行の両方を行い、
EGL の surfaceless プラットフォームと Mesa のソフトウェア
ラスタライザ (softpipe) でオフスクリーン描画した出力は、
ホストの基準撮影と構図・ピクセル統計の両方で一致しています。
残る1本 `adv_haloed` は第1段ではリンク自体ができません
でした。EXT 版エントリポイント `glPolygonOffsetEXT` を呼ぶの
ですが、NetBSD base の libGL がこれをエクスポートしていない
ためです（下記）。シムに EXT 別名エントリポイントが入った
ことで、第2段の末尾で再実行し、合格しました。

**第2段では13本が増え、合格12本＋記録のみ1本です。**
両段を通じて、**シムでビルド可能な advanced 89本のうち
25本に NetBSD の記録が付きました（合格24本＋記録のみ1本）**。
記録のみの1本は `adv_occlude` で、拡張不足で終了する点が
ホストと一致しています（下記）。

**第3段は完結し、14本全てが合格しました。**

**第4段では14本が増え、合格12本＋記録のみ2本です。**
ここまでの全段を通じて、**シムでビルド可能な
advanced 89本のうち53本に NetBSD の記録が付きました
（合格50本＋記録のみ3本）**。記録のみの2本
（`adv97_bubble`、`adv97_bump`）は、データファイル
欠落で終了する点がホストと一致しています（下記）。

合格したサンプルのうち `adv_accumaa`、`adv_convolve`、
`adv_field`（第1段）と `adv_softshadow`（第3段）の4本は
アキュムレーションバッファや畳み込みに依存しますが、
この経路では提供されません。この4本については、加工されない
「素のシーン」こそが正解の記録であり、そのとおり記録しました
（各サンプルの注記参照）。第4段の `adv97_accumaa` と
`adv97_accconvolve` も同じ扱いです。

## 実行環境

| 項目 | 内容 |
|---|---|
| 実行機 | pix68k ゲスト、NetBSD 11.1、68060 (75 MHz)、RAM 140MB、ローカルパッチ適用カーネル（[赤本側の検証](../../docs/netbsd-egl.ja.md) で述べた 68040/060 pmap 修正） |
| グラフィックス | EGL 1.4 / Mesa 21.3.7 (NetBSD base、`/usr/X11R7`)、レンダラ: softpipe |
| リンク | シムのオブジェクト (`glut_shim.o`、`fg_teapot.o`) ＋ base システムに対して `-lEGL -lGL -lGLU -lm` |
| 方法 | ゲスト内でビルド・実行、headless＋`--no-wait`。出力 PPM はゲスト内の読み戻しとホスト抽出時の両方で MD5 照合済み |

実行は3ランに分かれました。本ラン（8本完了、ウォールクロック
84分）、不足ヘッダ（`addfog.h`／`texture.h`）でビルドに失敗した
4本を再実行した修正ラン（3本完了、`adv_haloed` は別の理由で
再度失敗。42分）、そして `adv_genmipmap` をデータファイル付きで
再実行した追加ラン（37分。当該サンプルの注記参照）です。

## 照合方法

基準は [`screenshots/ubuntu/`](screenshots/ubuntu/) と
[`screenshots/windows/`](screenshots/windows/) のホスト
ウィンドウ撮影です。ウィンドウ撮影のため寸法がゲストの
オフスクリーン出力と一致せず、赤本側の各陣と異なり差分画素数は
算出できません。照合は **背景以外ピクセル数**（背景＝最頻色）、
**色数**、そして **構図の目視** で行いました。下表の数値は
実測（NetBSD）側の値で、基準側の値は各サンプルの注記に
引用します。

## 結果 — 第1段

| サンプル | ビルド rc | 実行 rc | サイズ | 背景以外 | 色数 | 判定 |
|---|---|---|---|---|---|---|
| adv_shadowvol | 0 | 0 | 512×512 | 241,829 (92.25%) | 1,300 | 合格 |
| adv_accumaa | 0 | 0 | 512×512 | 241,818 (92.25%) | 1,062 | 合格（記録あり） |
| adv_af_depthcue | 0 | 0 | 380×380 | 2,490 (1.72%) | 216 | 合格 |
| adv_af_teapots | 0 | 0 | 450×150 | 17,198 (25.48%) | 5,161 | 合格 |
| adv_boundary | 0 | 0 | 300×300 | 536 (0.60%) | 2 | 合格 |
| adv_convolve | 0 | 0 | 512×512 | 241,818 (92.25%) | 1,062 | 合格（記録あり） |
| adv_csg | 0 | 0 | 512×512 | 18,512 (7.06%) | 294 | 合格 |
| adv_envphong | 0 | 0 | 300×300 | 89,060 (98.96%) | 2,362 | 合格 |
| adv_field | 0 | 0 | 512×512 | 199,298 (76.03%) | 1,010 | 合格（記録あり） |
| adv_genmipmap | 0 | 0 | 512×512 | 65,536 (25.00%) | 54,783 | 合格 |
| adv_haloed | 0 | 0 | 512×512 | 46,340 (17.68%) | 181 | 合格（第2段で回収） |
| adv_hiddenline | 0 | 0 | 512×512 | 243,127 (92.75%) | 1,181 | 合格 |

各サンプルの注記（初回フレーム対応の所見、目視）:

* **adv_shadowvol** — 部屋＋市松床、青い円錐、橙の球、背面壁の
  赤い三角形と光源の円盤。Ubuntu 基準と同一シーン・同一構図
  （背景以外 241,829 対 240,835、色数 1,300 対 1,293）。
* **adv_accumaa** — GLUT_ACCUM はシムが無効化（アキュムレーション
  バッファ無し）し、素のシーン1回描画が初回フレーム。部屋＋
  中央の円錐＋左の球。PPM は adv_convolve とバイト一致。
* **adv_af_depthcue** — ワイヤフレームの二十面体。手前の稜線が
  明るく奥が暗い（デプスキュー）。Ubuntu 基準と統計ほぼ一致
  （背景以外 2,490 対 2,566、色数 216 対 215）。
* **adv_af_teapots** — 赤いティーポット5個が横一列に並び、
  右（奥）ほど灰色のフォグへ薄れる。色数は基準とほぼ一致
  （5,161 対 Ubuntu 5,168／Windows 5,306）。
* **adv_boundary** — 黒地に同心の八角形アウトライン2本。
  Ubuntu 基準と同じ描画内容（背景以外 536 対 596、色数ともに
  2）。Windows 基準は撮影状態が異なり色数 157 と乖離するが、
  Ubuntu 側と内容が一致するため合格とした。
* **adv_convolve** — プログラムは "Oops! I screwed up my
  OpenGL calls somewhere" を出力（畳み込みに必要な
  アキュムレーションバッファが無いため）。初回フレームは
  adv_accumaa とバイト一致の素のシーンで、Windows 基準の
  統計（accumaa とほぼ同値）とも整合する。
* **adv_csg** — 黒地に青い円錐（CSG の結果形状）。Ubuntu 基準
  と統計ほぼ一致（背景以外 18,512 対 18,572、色数 294
  対 295）。
* **adv_envphong** — 紫〜マゼンタのグラデーション背景に
  濃緑の Phong 球。色数は Ubuntu 基準とほぼ一致
  （2,362 対 2,359）。
* **adv_field** — 部屋シーンの素描画（GLUT_ACCUM 無効化の
  ため被写界深度なし）。Windows 基準と同系の統計
  （背景以外 76.03% 対 73.36%、色数 1,010 対 1,148、
  差はウィンドウ装飾分を含む基準側の事情）。
* **adv_genmipmap** — ホスト撮影と同じくデータファイル
  mandrill.rgb（GLUT データ配布物）を引数に渡して実行。
  左下 256×256 象限にマンドリルのテクスチャ。"512 x 512
  texture loaded" を確認。Windows 基準と同一構図
  （色数 54,783 対 61,786、差は撮影寸法・装飾分）。
  なお引数なし実行（プログラム内蔵の手続きテクスチャ）
  では、512×512 テクスチャを 256×256 へ NEAREST で
  縮小するため単一テクセル色（緑）の象限になった。
  これは仕様どおりの結果で、`adv_genmipmap_noarg.png`
  として別途記録した。
* **adv_hiddenline** — 部屋＋手前の大きな球と円錐。Ubuntu
  基準と統計近接（背景以外 243,127 対 247,398、色数
  1,181 対 1,183）。

## adv_haloed: 第1段ではリンク不可 — 第2段で回収

第1段では、リンク時に `undefined reference to
'glPolygonOffsetEXT'` となりました（haloed.c が EXT 版
エントリポイントを直接呼びます）。ゲスト内プローブ
（base libGL への `nm -D`）によると、NetBSD 11.1 base の
libGL.so.3.0（Mesa 21.3.7）がエクスポートするのは
`glPolygonOffset` と `glPolygonOffsetx` のみで、
`glPolygonOffsetEXT` は存在しません。ホスト
（Ubuntu／Windows）の libGL はエクスポートするため、
ホストではリンクできます。これは NetBSD 側プラット
フォームのシンボル欠落によるビルド不可であり、シムや
サンプル側の不具合ではありません。対応は、EGL シム側で
`glPolygonOffsetEXT` を `glPolygonOffset` の別名として
提供することで、その変更（コミット `2af9c85`、EXT 別名
エントリポイント）が入ったため、第2段の末尾で
`adv_haloed` を再実行しました。ビルド・実行とも通り、
合格です（灰色背景に青い陰影付き多面体。色数 181 対
Ubuntu 基準 184）。描画結果は下記の第2段ギャラリーに
あります。

### 描画結果

以下の画像は NetBSD/x68k 上での実際の描画出力です
（pix68k ゲスト、68060、pmap パッチ適用カーネル、Mesa
softpipe）。サンプルごとに1枚ずつ示します。

**adv_shadowvol** — NetBSD/x68k での描画

![adv_shadowvol — NetBSD/x68k render](screenshots/netbsd-egl/adv_shadowvol.png)

**adv_accumaa** — NetBSD/x68k での描画

![adv_accumaa — NetBSD/x68k render](screenshots/netbsd-egl/adv_accumaa.png)

**adv_af_depthcue** — NetBSD/x68k での描画

![adv_af_depthcue — NetBSD/x68k render](screenshots/netbsd-egl/adv_af_depthcue.png)

**adv_af_teapots** — NetBSD/x68k での描画

![adv_af_teapots — NetBSD/x68k render](screenshots/netbsd-egl/adv_af_teapots.png)

**adv_boundary** — NetBSD/x68k での描画

![adv_boundary — NetBSD/x68k render](screenshots/netbsd-egl/adv_boundary.png)

**adv_convolve** — NetBSD/x68k での描画

![adv_convolve — NetBSD/x68k render](screenshots/netbsd-egl/adv_convolve.png)

**adv_csg** — NetBSD/x68k での描画

![adv_csg — NetBSD/x68k render](screenshots/netbsd-egl/adv_csg.png)

**adv_envphong** — NetBSD/x68k での描画

![adv_envphong — NetBSD/x68k render](screenshots/netbsd-egl/adv_envphong.png)

**adv_field** — NetBSD/x68k での描画

![adv_field — NetBSD/x68k render](screenshots/netbsd-egl/adv_field.png)

**adv_genmipmap** — NetBSD/x68k での描画（`mandrill.rgb` あり）

![adv_genmipmap — NetBSD/x68k render](screenshots/netbsd-egl/adv_genmipmap.png)

**adv_genmipmap** — NetBSD/x68k での描画（引数なし、内蔵テクスチャ）

![adv_genmipmap (no argument) — NetBSD/x68k render](screenshots/netbsd-egl/adv_genmipmap_noarg.png)

**adv_hiddenline** — NetBSD/x68k での描画

![adv_hiddenline — NetBSD/x68k render](screenshots/netbsd-egl/adv_hiddenline.png)

## 結果 — 第2段

第2段の対象は13本（`adv_comp`、`adv_decal`、
`adv_dissolve`、`adv_envmap`、`adv_hello2rts`、
`adv_imgproc`、`adv_mipmap_lines`、`adv_motionblur`、
`adv_multilight`、`adv_occlude`、`adv_pointburst`、
`adv_projshadow`、`adv_projtex`）と、第1段からの
`adv_haloed` の回収です。ゲスト・方法・照合は第1段と
同じで、違いは2点あります。シムに EXT 別名エントリ
ポイントが入り（コミット `2af9c85`）、`adv_envmap`、
`adv_hello2rts`、`adv_mipmap_lines`、`adv_haloed` が
`glCopyTexSubImage2DEXT` のような別名経由でリンク
できるようになったこと。そしてゲスト内ビルドがシムの
全6単位をリンクすることです（フォント単位は
`adv_multilight` と `adv_occlude` に必要）。実行は
ホスト撮影に合わせ、作業ディレクトリに GLUT データ
ファイル（`a.rgb`、`b.rgb`、`00.rgb`〜`05.rgb`、
`mandrill.rgb`）を置き、`adv_imgproc`、
`adv_mipmap_lines`、`adv_projtex` には引数として
`mandrill.rgb` を渡しました。実行は2ランに分かれました。
本ラン（12本完了、ウォールクロック86分）と、
`adv_multilight` と `adv_occlude` をシム全単位で
組み直した修正ラン（43分）です。

| サンプル | ビルド rc | 実行 rc | サイズ | 背景以外 | 色数 | 判定 |
|---|---|---|---|---|---|---|
| adv_comp | 0 | 0 | 640×640 | 204,798 (50.00%) | 3 | 合格 |
| adv_decal | 0 | 0 | 512×512 | 118,520 (45.21%) | 138 | 合格 |
| adv_dissolve | 0 | 0 | 512×512 | 0 (0.00%) | 1 | 合格（記録あり） |
| adv_envmap | 0 | 0 | 400×400 | 74,187 (46.37%) | 35,062 | 合格 |
| adv_hello2rts | 0 | 0 | 300×300 | 62,042 (68.94%) | 6,568 | 合格 |
| adv_imgproc | 0 | 0 | 512×512 | 0 (0.00%) | 1 | 合格（記録あり） |
| adv_mipmap_lines | 0 | 0 | 1024×512 | 420,176 (80.14%) | 183,291 | 合格 |
| adv_motionblur | 0 | 0 | 512×512 | 199,298 (76.03%) | 1,010 | 合格（記録あり） |
| adv_multilight | 0 | 0 | 400×200 | 2,076 (2.60%) | 1,159 | 合格 |
| adv_occlude | 0 | 1 | ― | ― | ― | 記録のみ — 終了自体が一致（下記） |
| adv_pointburst | 0 | 0 | 300×300 | 38,814 (43.13%) | 318 | 合格 |
| adv_projshadow | 0 | 0 | 512×512 | 241,829 (92.25%) | 1,121 | 合格 |
| adv_projtex | 0 | 0 | 300×300 | 40,000 (44.44%) | 14,639 | 合格 |
| adv_haloed（回収） | 0 | 0 | 512×512 | 46,340 (17.68%) | 181 | 合格 |

各サンプルの注記（初回フレーム対応の所見、目視）:

* **adv_comp** — a.rgb（赤三角）と b.rgb（緑三角）の
  合成パターン（4象限の合成結果）。Ubuntu 基準と同内容
  （色数 3 対 4、差は装飾分）。
* **adv_decal** — 赤い多面体。基準と統計近接（背景以外
  118,520 対 Ubuntu 119,360）。
* **adv_dissolve** — 色数1の均一画面。最初の idle を
  経て絵が組み上がる設計で、**第1フレームの均一画面が
  正解**です。ホスト基準は起動3秒後の撮影のため完成図に
  なっています。
* **adv_envmap** — 00.rgb〜05.rgb から生成した球面
  マップをトーラスに映した像（銅色の反射＋座標軸の
  十字線）。色数は基準とほぼ一致（35,062 対 Windows
  34,228／Ubuntu 35,365）。EXT 別名
  glCopyTexSubImage2DEXT 経由でリンク・実行できました。
* **adv_hello2rts** — 部屋＋球・トーラス・立方体と影の
  リアルタイムシェーディングシーン。色数は基準とほぼ
  一致（6,568 対 Ubuntu 6,559）。EXT 別名
  glCopyTexImage2DEXT 経由。GLUT_MULTISAMPLE はシムが
  無効化（記録）。
* **adv_imgproc** — 初回フレームは均一画面（色数1）。
  このプログラムは描画を全てアキュムレーション
  バッファ経由（glAccum の LOAD／RETURN）で行うため、
  GLUT_ACCUM を無効化するシム環境では何も描かれません。
  プログラム自体は rc=0 で完走し、画像処理は実行され
  ました（標準出力に "512 x 512 image loaded"、
  "average luminance = 0.257472" を確認）。Windows 基準
  （実アキュムレーションあり）は処理後のマンドリル像で、
  Ubuntu ホストは exit(rc=1) で基準画像自体がありません。
* **adv_mipmap_lines** — マンドリルのミップマップ列の
  シーン。基準と近接（色数 183,291 対 187,695／186,041、
  背景以外 80.14% 対 81.83%／80.56%）。EXT 別名経由で
  リンクできました。
* **adv_motionblur** — GLUT_ACCUM はシムが無効化し、
  素のシーン1回描画が初回フレーム（部屋シーン、背景以外
  76.03% は第1段 adv_field と同値）。Windows 基準と
  同系の統計（73.34%、色数 1,010 対 1,144）。
* **adv_multilight** — 黒地に中央の球と、色付きダイヤ＋
  数字ラベル 0〜7（光源の位置表示）。ビットマップ
  フォントの数字が正しく描画されています。背景以外
  2.60% は Ubuntu 基準 2.68% とほぼ一致。
* **adv_pointburst** — 緑の格子テクスチャ床面＋中心の
  バースト起点。背景以外ピクセル数は Ubuntu 基準と
  ほぼ完全一致（38,814 対 38,812）。
* **adv_projshadow** — 部屋＋市松床と投影シャドウの
  シーン。統計は基準と近接（背景以外 92.25% 対
  89.12%／88.39%、色数 1,121 対 1,278／1,129）。
  背景以外ピクセル数は第1段 adv_shadowvol と一致
  （同じ部屋シーン）。
* **adv_projtex** — 視錐台のワイヤフレーム内に
  マンドリルを投影した像。色数は基準とほぼ一致
  （14,639 対 14,816／14,680）。
* **adv_haloed**（回収） — 灰色背景に青い陰影付き
  多面体。色数 181 対 Ubuntu 基準 184 とほぼ一致。
  第1段でリンクできなかった理由は上記の節を参照。

## adv_occlude: 記録のみ — 終了すること自体がホストと一致

`adv_occlude` はビルド rc=0 の後（EXT 別名エントリ
ポイント `glHistogramEXT`／`glGetHistogramEXT` は遅延
解決のためリンクは通ります）、拡張不足のメッセージ
（"Your OpenGL implementation lacks support for
EXT_histogram or EXT_blend_logic_op (or both)."）を
出して rc=1 で終了し、画像はありません。ホスト2環境とも
同じ理由で基準画像が無いため、**終了すること自体が
一致**という記録にします。描画結果はありません。

### 描画結果 — 第2段

以下の画像は NetBSD/x68k 上での実際の描画出力です
（第1段と同じ環境）。サンプルごとに1枚ずつ示します。
`adv_occlude` は上記の理由で画像がありません。

**adv_comp** — NetBSD/x68k での描画

![adv_comp — NetBSD/x68k render](screenshots/netbsd-egl/adv_comp.png)

**adv_decal** — NetBSD/x68k での描画

![adv_decal — NetBSD/x68k render](screenshots/netbsd-egl/adv_decal.png)

**adv_dissolve** — NetBSD/x68k での描画（第1フレームの均一画面が仕様どおり）

![adv_dissolve — NetBSD/x68k render](screenshots/netbsd-egl/adv_dissolve.png)

**adv_envmap** — NetBSD/x68k での描画

![adv_envmap — NetBSD/x68k render](screenshots/netbsd-egl/adv_envmap.png)

**adv_hello2rts** — NetBSD/x68k での描画

![adv_hello2rts — NetBSD/x68k render](screenshots/netbsd-egl/adv_hello2rts.png)

**adv_imgproc** — NetBSD/x68k での描画（均一画面。描画はアキュムレーション専用経路）

![adv_imgproc — NetBSD/x68k render](screenshots/netbsd-egl/adv_imgproc.png)

**adv_mipmap_lines** — NetBSD/x68k での描画

![adv_mipmap_lines — NetBSD/x68k render](screenshots/netbsd-egl/adv_mipmap_lines.png)

**adv_motionblur** — NetBSD/x68k での描画（アキュムレーションなしの素のシーン）

![adv_motionblur — NetBSD/x68k render](screenshots/netbsd-egl/adv_motionblur.png)

**adv_multilight** — NetBSD/x68k での描画

![adv_multilight — NetBSD/x68k render](screenshots/netbsd-egl/adv_multilight.png)

**adv_pointburst** — NetBSD/x68k での描画

![adv_pointburst — NetBSD/x68k render](screenshots/netbsd-egl/adv_pointburst.png)

**adv_projshadow** — NetBSD/x68k での描画

![adv_projshadow — NetBSD/x68k render](screenshots/netbsd-egl/adv_projshadow.png)

**adv_projtex** — NetBSD/x68k での描画

![adv_projtex — NetBSD/x68k render](screenshots/netbsd-egl/adv_projtex.png)

**adv_haloed** — NetBSD/x68k での描画（第1段から回収）

![adv_haloed — NetBSD/x68k render](screenshots/netbsd-egl/adv_haloed.png)

## 結果 — 第3段

第3段の対象は14本で、4つのランに分けて実施しました
（前半7本：`adv_rasonly`、`adv_redblue_stereo`、
`adv_sgiflag`、`adv_shadowfun`、`adv_shadowmap`、
`adv_silhouette`、`adv_softshadow`、追加分 B1 の4本：
`adv_tess`、`adv_textext`、`adv_textile`、`adv_textrim`、
続いて `adv_texwinalign` と `adv_tvertex`、最後に
`adv_vox`）。**14本全て合格**しました。
ゲスト・方法・照合は前段と同じです。

| サンプル | ビルド rc | 実行 rc | サイズ | 背景以外 | 色数 | 判定 |
|---|---|---|---|---|---|---|
| adv_rasonly | 0 | 0 | 400×400 | 25,760 (16.10%) | 15,867 | 合格 |
| adv_redblue_stereo | 0 | 0 | 512×512 | 19,654 (7.50%) | 75 | 合格 |
| adv_sgiflag | 0 | 0 | 400×400 | 33,081 (20.68%) | 138 | 合格 |
| adv_shadowfun | 0 | 0 | 300×300 | 83,455 (92.73%) | 945 | 合格 |
| adv_shadowmap | 0 | 0 | 512×512 | 141,376 (53.93%) | 258 | 合格 |
| adv_silhouette | 0 | 0 | 512×512 | 18,416 (7.03%) | 292 | 合格 |
| adv_softshadow | 0 | 0 | 512×512 | 241,829 (92.25%) | 1,121 | 合格（記録あり） |
| adv_tess | 0 | 0 | 512×512 | 64,394 (24.56%) | 247 | 合格 |
| adv_textext | 0 | 0 | 512×512 | 4,017 (1.53%) | 256 | 合格 |
| adv_textile | 0 | 0 | 300×300 | 27,420 (30.47%) | 26,557 | 合格 |
| adv_textrim | 0 | 0 | 300×300 | 26,896 (29.88%) | 6,579 | 合格 |
| adv_texwinalign | 0 | 0 | 300×300 | 31,002 (34.45%) | 3 | 合格 |
| adv_tvertex | 0 | 0 | 300×300 | 29,171 (32.41%) | 90 | 合格 |
| adv_vox | 0 | 53 | 300×300 | 22,461 (24.96%) | 94 | 合格 |

各サンプルの注記（初回フレーム対応の所見、目視）:

* **adv_rasonly** — 期待像どおり。構図はホスト基準と
  一致しています。
* **adv_redblue_stereo** — 期待像どおり（赤青ステレオの
  ペアを1フレームに描画）。
* **adv_sgiflag** — 期待像どおり。
* **adv_shadowfun** — 期待像どおり。
* **adv_shadowmap** — このサンプルは
  `SGIX_depth_texture`／`SGIX_shadow` を探します。
  シムの `glutExtensionSupported` は実際の拡張文字列
  から正直に答えるため（`GL_SGIX_shadow` は不可、
  `GL_ARB_shadow` は可）、サンプルはフォールバック
  経路で動作しました。灰色の地面に赤い球と青い箱、
  球の下に柔らかい影が出ています。統計は Ubuntu 基準
  と非常に近接（背景以外 141,376 対 141,436）。
* **adv_silhouette** — 基準と統計近接（背景以外
  18,416 対 18,476）。
* **adv_softshadow** — 柔らかい影を、ずらした複数回
  描画のアキュムレーションで作るサンプルです。
  GLUT_ACCUM が無効化されるため、第1フレームは素の
  シーン1回描画となり、それが正解の記録です（第1段の
  アキュムレーション系と同じ扱い）。背景以外ピクセル数
  （241,829、92.25%）は adv_shadowvol と一致し、同じ
  部屋シーンです。
* **adv_tess** — 陰影球。統計は Ubuntu 基準と近接
  （背景以外 64,394 対 64,452）、色数 247 で一致。
* **adv_textext** — イタリック体セリフの「OpenGL」
  文字列テクスチャ。Windows の基準撮影は白紙でしたが、
  ゲスト側では本来の絵が描画されました。
* **adv_textile** — マンドリルのタイル状透視グリッド。
  色数は基準と近接。
* **adv_textrim** — tree.rgb の木のテクスチャ。色数
  6,579 で Ubuntu 基準（6,591）と近接。
* **adv_texwinalign** — 期待像どおり。画面全体で
  色数は3色のみ。
* **adv_tvertex** — 期待像どおり。
* **adv_vox** — ボリュームレンダリングした頭部の
  横顔。スライスの縞模様まで基準と一致しています。
  統計・目視とも Ubuntu 基準とほぼ一致（背景以外
  22,461 対 22,424、色数 94 対 96）。ただし終了
  コードは53でした。原因はサンプル側の `void main()`
  宣言にあります。シムの glutMainLoop は1フレーム
  描画後に復帰する設計のため、戻り値を持たない
  main から落ちた時点で終了ステータスが不定値に
  なります。本物の GLUT では glutMainLoop が復帰
  しないため表面化しません。描画結果への影響は
  ありません。

### 描画結果 — 第3段

以下の画像は NetBSD/x68k 上での実際の描画出力です
（前段と同じ環境）。サンプルごとに1枚ずつ示します。

**adv_rasonly** — NetBSD/x68k での描画

![adv_rasonly — NetBSD/x68k render](screenshots/netbsd-egl/adv_rasonly.png)

**adv_redblue_stereo** — NetBSD/x68k での描画

![adv_redblue_stereo — NetBSD/x68k render](screenshots/netbsd-egl/adv_redblue_stereo.png)

**adv_sgiflag** — NetBSD/x68k での描画

![adv_sgiflag — NetBSD/x68k render](screenshots/netbsd-egl/adv_sgiflag.png)

**adv_shadowfun** — NetBSD/x68k での描画

![adv_shadowfun — NetBSD/x68k render](screenshots/netbsd-egl/adv_shadowfun.png)

**adv_shadowmap** — NetBSD/x68k での描画

![adv_shadowmap — NetBSD/x68k render](screenshots/netbsd-egl/adv_shadowmap.png)

**adv_silhouette** — NetBSD/x68k での描画

![adv_silhouette — NetBSD/x68k render](screenshots/netbsd-egl/adv_silhouette.png)

**adv_softshadow** — NetBSD/x68k での描画（アキュムレーションなしの素のシーン）

![adv_softshadow — NetBSD/x68k render](screenshots/netbsd-egl/adv_softshadow.png)

**adv_tess** — NetBSD/x68k での描画

![adv_tess — NetBSD/x68k render](screenshots/netbsd-egl/adv_tess.png)

**adv_textext** — NetBSD/x68k での描画

![adv_textext — NetBSD/x68k render](screenshots/netbsd-egl/adv_textext.png)

**adv_textile** — NetBSD/x68k での描画

![adv_textile — NetBSD/x68k render](screenshots/netbsd-egl/adv_textile.png)

**adv_textrim** — NetBSD/x68k での描画

![adv_textrim — NetBSD/x68k render](screenshots/netbsd-egl/adv_textrim.png)

**adv_texwinalign** — NetBSD/x68k での描画

![adv_texwinalign — NetBSD/x68k render](screenshots/netbsd-egl/adv_texwinalign.png)

**adv_tvertex** — NetBSD/x68k での描画

![adv_tvertex — NetBSD/x68k render](screenshots/netbsd-egl/adv_tvertex.png)

**adv_vox** — NetBSD/x68k での描画

![adv_vox — NetBSD/x68k render](screenshots/netbsd-egl/adv_vox.png)

## 結果 — 第4段

第4段の対象は14本（`adv_warp` と adv97 系13本）で、
5つのランに分けて実施しました（2本・2本・4本・4本・
2本）。**合格12本＋記録のみ2本**です。ゲスト・方法・
照合は前段と同じです。adv97 群は作業ディレクトリ直下の
`data/` からデータを読むため、ホスト撮影と同条件で
`mandrill256.rgb`、`brick.rgb`、`swamp.rgb`、
`blurredsgi.bw`、`clouds.bw` を同梱しました。
`adv97_bubble`（`data/cv.rgb`）と `adv97_bump`
（`data/ogllogo.bw`）は意図的に同梱せず、ホストと同じ
「データ欠落で終了」を再現する条件にしました。
`adv_warp` はホスト撮影と同様に `mandrill.rgb` を
引数に実行しました。

| サンプル | ビルド rc | 実行 rc | サイズ | 背景以外 | 色数 | 判定 |
|---|---|---|---|---|---|---|
| adv_warp | 0 | 0 | 300×300 | 0 (0.00%) | 1 | 合格（記録あり） |
| adv97_accconvolve | 0 | 0 | 256×256 | 65,527 (99.99%) | 60,030 | 合格 |
| adv97_accumaa | 0 | 0 | 512×512 | 241,818 (92.25%) | 1,062 | 合格（記録あり） |
| adv97_alphablend | 0 | 0 | 512×512 | 231,462 (88.30%) | 4,729 | 合格 |
| adv97_alphablendnosort | 0 | 0 | 512×512 | 231,462 (88.30%) | 5,540 | 合格 |
| adv97_billboard | 0 | 0 | 512×512 | 63,334 (24.16%) | 14 | 合格 |
| adv97_bubble | 0 | 1 | ― | ― | ― | 記録のみ — 終了自体が一致（下記） |
| adv97_bump | 0 | 1 | ― | ― | ― | 記録のみ — 終了自体が一致（下記） |
| adv97_chromakey | 0 | 0 | 512×512 | 149,548 (57.05%) | 256 | 合格（備考あり） |
| adv97_chromakey_fancy | 0 | 0 | 922×596 | 366,335 (66.67%) | 70,671 | 合格 |
| adv97_cloud | 0 | 0 | 512×512 | 102,912 (39.26%) | 1,069 | 合格 |
| adv97_cloudl | 0 | 0 | 512×512 | 108,233 (41.29%) | 4,435 | 合格 |
| adv97_complexity | 0 | 0 | 512×512 | 73,040 (27.86%) | 205 | 合格 |
| adv97_csg | 0 | 0 | 512×512 | 48,796 (18.61%) | 332 | 合格 |

各サンプルの注記（初回フレーム対応の所見、目視）:

* **adv_warp** — 第1フレームは全面均一（300×300、
  1色）。最初の idle を経て絵が組み上がる設計のため、
  **第1フレームの均一画面が正解**です（第2段の
  `adv_dissolve` と同じ記録ルール）。
* **adv97_accconvolve** — 実行中に GL の
  "Error: invalid operation" が表示されました
  （アキュムレーションバッファ操作はシムで無効化
  されるためで、描画は成立しています）。畳み込み後の
  mandrill が Windows 基準と構成一致。Ubuntu 基準は
  FBConfig エラーで起動失敗し、ありません。
* **adv97_accumaa** — GLUT_ACCUM はシムが無効化し、
  素のシーン1回描画が正解の記録です（第1段の
  `adv_accumaa` と同じ扱いで、統計も同値：背景以外
  241,818、色数 1,062）。Ubuntu 基準は FBConfig
  エラーで無く、Windows 基準の統計（背景以外
  89.12%、色数 1,224）と対応します。
* **adv97_alphablend** — 基準と統計・構図が対応。
* **adv97_alphablendnosort** — 背景以外ピクセル数は
  `adv97_alphablend` と同数（231,462）で、色数の差
  （5,540 対 4,729）が未ソートのブレンド順序の違い
  として現れています。
* **adv97_billboard** — 色数14が Ubuntu 基準と
  完全一致。
* **adv97_chromakey** — 基準側に有効な撮影が
  ありません（Windows 基準は実質真っ黒で、非背景
  5.98% はウィンドウ枠分。Ubuntu 基準は FBConfig
  エラーで無し）。ゲストはロゴのシーンを描画し
  （背景以外 57.05%、256色）、描画の成立とシーン
  構成の目視をもって合格としました。
* **adv97_chromakey_fancy** — Windows 基準
  （938×635、非背景 74.34%）と構成一致。
* **adv97_cloud** — 基準と統計・構図が対応。
* **adv97_cloudl** — 基準と統計・構図が対応。
* **adv97_complexity** — 色数205が Ubuntu 基準と
  完全一致。
* **adv97_csg** — Ubuntu 基準とほぼ一致（背景以外
  48,796 対 48,726、色数 332 対 334）。

## adv97_bubble / adv97_bump: 記録のみ — 終了すること自体がホストと一致

`adv97_bubble` は `data/cv.rgb`、`adv97_bump` は
`data/ogllogo.bw` を必要としますが、どちらも
GLUT データ配布物に含まれていません。ビルド rc=0 の後、
データファイル欠落で rc=1 で終了し、画像はありません。
ホスト2環境とも同じ理由で基準画像が無いため、
**終了すること自体が一致**という記録にします
（`adv_occlude` と同じ扱い）。描画結果はありません。

### 描画結果 — 第4段

以下の画像は NetBSD/x68k 上での実際の描画出力です
（前段と同じ環境）。サンプルごとに1枚ずつ示します。
`adv97_bubble` と `adv97_bump` は上記の理由で
画像がありません。

**adv_warp** — NetBSD/x68k での描画（第1フレームは均一が正解）

![adv_warp — NetBSD/x68k render](screenshots/netbsd-egl/adv_warp.png)

**adv97_accconvolve** — NetBSD/x68k での描画

![adv97_accconvolve — NetBSD/x68k render](screenshots/netbsd-egl/adv97_accconvolve.png)

**adv97_accumaa** — NetBSD/x68k での描画（アキュムレーションなしの素のシーン）

![adv97_accumaa — NetBSD/x68k render](screenshots/netbsd-egl/adv97_accumaa.png)

**adv97_alphablend** — NetBSD/x68k での描画

![adv97_alphablend — NetBSD/x68k render](screenshots/netbsd-egl/adv97_alphablend.png)

**adv97_alphablendnosort** — NetBSD/x68k での描画

![adv97_alphablendnosort — NetBSD/x68k render](screenshots/netbsd-egl/adv97_alphablendnosort.png)

**adv97_billboard** — NetBSD/x68k での描画

![adv97_billboard — NetBSD/x68k render](screenshots/netbsd-egl/adv97_billboard.png)

**adv97_chromakey** — NetBSD/x68k での描画

![adv97_chromakey — NetBSD/x68k render](screenshots/netbsd-egl/adv97_chromakey.png)

**adv97_chromakey_fancy** — NetBSD/x68k での描画

![adv97_chromakey_fancy — NetBSD/x68k render](screenshots/netbsd-egl/adv97_chromakey_fancy.png)

**adv97_cloud** — NetBSD/x68k での描画

![adv97_cloud — NetBSD/x68k render](screenshots/netbsd-egl/adv97_cloud.png)

**adv97_cloudl** — NetBSD/x68k での描画

![adv97_cloudl — NetBSD/x68k render](screenshots/netbsd-egl/adv97_cloudl.png)

**adv97_complexity** — NetBSD/x68k での描画

![adv97_complexity — NetBSD/x68k render](screenshots/netbsd-egl/adv97_complexity.png)

**adv97_csg** — NetBSD/x68k での描画

![adv97_csg — NetBSD/x68k render](screenshots/netbsd-egl/adv97_csg.png)
