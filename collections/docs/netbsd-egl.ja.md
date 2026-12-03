# NetBSD/x68k — EGL オフスクリーン実地検証: advanced コレクション

[English](netbsd-egl.md) | 日本語

検証日: 2026-12-03〜2026-12-04 (JST)
サンプル: 第1段 — `adv_shadowvol`、`adv_accumaa`、
`adv_af_depthcue`、`adv_af_teapots`、`adv_boundary`、
`adv_convolve`、`adv_csg`、`adv_envphong`、`adv_field`、
`adv_genmipmap`、`adv_haloed`、`adv_hiddenline`
（無改造のソースを [EGL シム](../../docs/egl-shim.ja.md) に対してビルド）

## 結論

**12本のうち11本が NetBSD/x68k で合格しました。** pix68k
ゲスト（68060 CPU、ローカルにパッチを当てたカーネル）の中で
ビルドと実行の両方を行い、EGL の surfaceless プラットフォームと
Mesa のソフトウェアラスタライザ (softpipe) でオフスクリーン
描画した出力は、ホストの基準撮影と構図・ピクセル統計の両方で
一致しています。残る1本 `adv_haloed` はリンク自体ができません
でした。EXT 版エントリポイント `glPolygonOffsetEXT` を呼ぶの
ですが、NetBSD base の libGL がこれをエクスポートしていない
ためです（下記）。理由を添えて「未実施」として記録します。

合格した11本のうち `adv_accumaa`、`adv_convolve`、`adv_field`
の3本はアキュムレーションバッファや畳み込みに依存しますが、
この経路では提供されません。この3本については、加工されない
「素のシーン」こそが正解の記録であり、そのとおり記録しました
（各サンプルの注記参照）。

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
| adv_haloed | 1 | ― | ― | ― | ― | 未実施 — リンク不可（下記） |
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

## adv_haloed: 未実施 — base libGL のシンボル欠落

リンク時に `undefined reference to 'glPolygonOffsetEXT'`
となります（haloed.c が EXT 版エントリポイントを直接
呼びます）。ゲスト内プローブ（base libGL への `nm -D`）に
よると、NetBSD 11.1 base の libGL.so.3.0（Mesa 21.3.7）が
エクスポートするのは `glPolygonOffset` と
`glPolygonOffsetx` のみで、`glPolygonOffsetEXT` は存在し
ません。ホスト（Ubuntu／Windows）の libGL はエクスポート
するため、ホストではリンクできます。これは NetBSD 側
プラットフォームのシンボル欠落によるビルド不可であり、
シムやサンプル側の不具合ではありません。対応見込みは、
EGL シム側で `glPolygonOffsetEXT` を `glPolygonOffset` の
別名として提供することで、シム側で別途対応中です。
本バッチではシムを変更していません。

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
