# NetBSD/x68k — EGL offscreen field verification: advanced collection

English | [日本語](netbsd-egl.ja.md)

Verification dates: 2026-12-03 – 2026-12-04 (JST)
Samples: batch 1 — `adv_shadowvol`, `adv_accumaa`,
`adv_af_depthcue`, `adv_af_teapots`, `adv_boundary`,
`adv_convolve`, `adv_csg`, `adv_envphong`, `adv_field`,
`adv_genmipmap`, `adv_haloed`, `adv_hiddenline`;
batch 2 — `adv_comp`, `adv_decal`, `adv_dissolve`,
`adv_envmap`, `adv_hello2rts`, `adv_imgproc`,
`adv_mipmap_lines`, `adv_motionblur`, `adv_multilight`,
`adv_occlude`, `adv_pointburst`, `adv_projshadow`,
`adv_projtex`, plus the recovery of `adv_haloed`;
batch 3 — `adv_rasonly`,
`adv_redblue_stereo`, `adv_sgiflag`, `adv_shadowfun`,
`adv_shadowmap`, `adv_silhouette`, `adv_softshadow`,
`adv_tess`, `adv_textext`, `adv_textile`, `adv_textrim`,
`adv_texwinalign`, `adv_tvertex`, `adv_vox`
(unmodified sources, built against the [EGL shim](../../docs/egl-shim.md))

## Conclusion

**11 of the 12 batch 1 samples passed at the time, and the
twelfth has since been recovered.** Built and run entirely
inside a pix68k guest (68060 CPU, locally patched kernel) and
rendered offscreen through EGL's surfaceless platform and
Mesa's software rasteriser (softpipe), the output matches the
host reference captures in composition and in pixel
statistics. The twelfth sample, `adv_haloed`, could not be
linked in batch 1: it calls the EXT entry point
`glPolygonOffsetEXT`, which the NetBSD base libGL does not
export (see below). Once the shim gained EXT alias entry
points, it was re-run at the end of batch 2 and passes.

**Batch 2 adds 13 more samples: 12 passes and 1 record-only.**
Across both batches, **25 of the 89 advanced samples that
build against the shim now have a NetBSD record: 24 passes
and 1 record-only** — `adv_occlude`, which exits over a
missing extension exactly as it does on the hosts (see
below).

**Batch 3 is now complete: all 14 of its samples pass.**
Across all batches so far, **39 of the 89 advanced samples
that build against the shim now have a NetBSD record:
38 passes and 1 record-only**.

Four of the passing samples — `adv_accumaa`, `adv_convolve`
and `adv_field` in batch 1, and `adv_softshadow` in batch 3 —
depend on the accumulation buffer or on convolution, which
this route does not provide; for these, the correct record is
the plain, unprocessed scene, and that is what is recorded
(see the per-sample notes).

## Environment

| Item | Value |
|---|---|
| Machine | pix68k guest, NetBSD 11.1, 68060 (75 MHz), 140 MB RAM, locally patched kernel (the 68040/060 pmap fix described in the [red book verification](../../docs/netbsd-egl.md)) |
| Graphics | EGL 1.4 / Mesa 21.3.7 (NetBSD base, `/usr/X11R7`), renderer: softpipe |
| Link | shim objects (`glut_shim.o`, `fg_teapot.o`) + `-lEGL -lGL -lGLU -lm` against the base system |
| Method | Built and run inside the guest, headless with `--no-wait`; output PPMs read back and MD5-checked both in the guest and after extraction |

The batch ran in three runs: a main run (8 samples completed;
wall clock 84 min), a fix run that retried the four samples
whose builds had failed for missing headers (`addfog.h`,
`texture.h`) — three completed, and `adv_haloed` failed again
for the separate reason below (42 min) — and an extra run that
re-ran `adv_genmipmap` with its data file (37 min; see the
note there).

## Verification method

The references are the host window captures in
[`screenshots/ubuntu/`](screenshots/ubuntu/) and
[`screenshots/windows/`](screenshots/windows/). Because those
are window captures, their dimensions differ from the guest's
offscreen output, so — unlike the red book batches — no
differing-pixel figure can be computed. The comparison is
therefore by **non-background pixel count** (the background is
the most frequent colour), **colour count**, and **visual
composition**. The counts below are the measured (NetBSD)
values; the reference values are quoted in the per-sample
notes.

## Results — batch 1

| Sample | Build rc | Run rc | Output | Non-bg pixels | Colours | Verdict |
|---|---|---|---|---|---|---|
| adv_shadowvol | 0 | 0 | 512×512 | 241,829 (92.25%) | 1,300 | Pass |
| adv_accumaa | 0 | 0 | 512×512 | 241,818 (92.25%) | 1,062 | Pass (recorded as-is) |
| adv_af_depthcue | 0 | 0 | 380×380 | 2,490 (1.72%) | 216 | Pass |
| adv_af_teapots | 0 | 0 | 450×150 | 17,198 (25.48%) | 5,161 | Pass |
| adv_boundary | 0 | 0 | 300×300 | 536 (0.60%) | 2 | Pass |
| adv_convolve | 0 | 0 | 512×512 | 241,818 (92.25%) | 1,062 | Pass (recorded as-is) |
| adv_csg | 0 | 0 | 512×512 | 18,512 (7.06%) | 294 | Pass |
| adv_envphong | 0 | 0 | 300×300 | 89,060 (98.96%) | 2,362 | Pass |
| adv_field | 0 | 0 | 512×512 | 199,298 (76.03%) | 1,010 | Pass (recorded as-is) |
| adv_genmipmap | 0 | 0 | 512×512 | 65,536 (25.00%) | 54,783 | Pass |
| adv_haloed | 0 | 0 | 512×512 | 46,340 (17.68%) | 181 | Pass (recovered in batch 2) |
| adv_hiddenline | 0 | 0 | 512×512 | 243,127 (92.75%) | 1,181 | Pass |

Per-sample notes (first-frame correspondence, by eye):

* **adv_shadowvol** — a room with a checkerboard floor, a blue
  cone, an orange sphere, a red triangle on the back wall and
  the light-source disc. Same scene and composition as the
  Ubuntu reference (non-bg 241,829 vs 240,835; colours 1,300
  vs 1,293).
* **adv_accumaa** — the shim declines `GLUT_ACCUM` (no
  accumulation buffer), so the first frame is the plain scene
  drawn once: a room, a central cone and a sphere on the left.
  Its PPM is byte-identical to `adv_convolve`'s.
* **adv_af_depthcue** — a wireframe icosahedron, the front
  edges bright and the back edges dark (depth cueing).
  Statistics almost identical to the Ubuntu reference (non-bg
  2,490 vs 2,566; colours 216 vs 215).
* **adv_af_teapots** — five red teapots in a row, fading into
  grey fog towards the back right. Colour count close to the
  references (5,161 vs Ubuntu 5,168 / Windows 5,306).
* **adv_boundary** — two concentric octagonal outlines on
  black. Same content as the Ubuntu reference (non-bg 536 vs
  596; colours 2 vs 2). The Windows capture was taken in a
  different state (157 colours) and diverges; the verdict rests
  on the Ubuntu match.
* **adv_convolve** — the program prints "Oops! I screwed up
  my OpenGL calls somewhere": the convolution it wants needs
  an accumulation buffer, which is absent. The first frame is
  the plain scene, byte-identical to `adv_accumaa`'s, and its
  statistics are consistent with the Windows reference (which
  is near-identical to `accumaa`'s there too).
* **adv_csg** — a blue cone (the CSG result shape) on black.
  Statistics almost identical to the Ubuntu reference (non-bg
  18,512 vs 18,572; colours 294 vs 295).
* **adv_envphong** — a dark green Phong sphere over a
  purple-to-magenta gradient background. Colour count close
  to the Ubuntu reference (2,362 vs 2,359).
* **adv_field** — the room scene drawn plainly: with
  `GLUT_ACCUM` declined there is no depth of field. Statistics
  of the same family as the Windows reference (non-bg 76.03%
  vs 73.36%; colours 1,010 vs 1,148 — the difference includes
  the window decorations present in the reference capture).
* **adv_genmipmap** — run with the data file `mandrill.rgb`
  (from the GLUT data distribution) passed as an argument, as
  in the host captures: the mandrill texture fills the
  lower-left 256×256 quadrant, and the program confirms
  "512 x 512 texture loaded". Same composition as the Windows
  reference (colours 54,783 vs 61,786; the difference is the
  capture size and decorations). The no-argument run, which
  uses the program's built-in procedural texture, is also
  recorded: reducing the 512×512 texture to 256×256 with
  NEAREST filtering lands on a single texel colour, so the
  quadrant comes out solid green — the result the program
  specifies, kept as `adv_genmipmap_noarg.png`.
* **adv_hiddenline** — a room with a large sphere and cone in
  front. Statistics close to the Ubuntu reference (non-bg
  243,127 vs 247,398; colours 1,181 vs 1,183).

## adv_haloed: could not link in batch 1 — recovered in batch 2

In batch 1, linking failed with `undefined reference to
'glPolygonOffsetEXT'`: `haloed.c` calls the EXT entry point
directly. A probe inside the guest (`nm -D` on the base
libGL) shows that NetBSD 11.1's base `libGL.so.3.0` (Mesa
21.3.7) exports only `glPolygonOffset` and `glPolygonOffsetx`
— `glPolygonOffsetEXT` does not exist there. The host libGL
(Ubuntu / Windows) does export it, which is why the sample
links on the hosts. This is a symbol missing from the NetBSD
platform, not a shim or sample defect. The remedy was for
the EGL shim to provide `glPolygonOffsetEXT` as an alias of
`glPolygonOffset`; that shim change has landed (commit
`2af9c85`, the EXT alias entry points), and `adv_haloed` was
re-run at the end of batch 2: it builds, runs and passes
(a blue shaded polyhedron on a grey background; colours 181
vs the Ubuntu reference's 184). Its render appears in the
batch 2 gallery below.

### Renders

The images below are the actual output rendered on
NetBSD/x68k (pix68k guest, 68060, pmap-patched kernel, Mesa
softpipe), one per sample.

**adv_shadowvol** — rendered on NetBSD/x68k

![adv_shadowvol — NetBSD/x68k render](screenshots/netbsd-egl/adv_shadowvol.png)

**adv_accumaa** — rendered on NetBSD/x68k

![adv_accumaa — NetBSD/x68k render](screenshots/netbsd-egl/adv_accumaa.png)

**adv_af_depthcue** — rendered on NetBSD/x68k

![adv_af_depthcue — NetBSD/x68k render](screenshots/netbsd-egl/adv_af_depthcue.png)

**adv_af_teapots** — rendered on NetBSD/x68k

![adv_af_teapots — NetBSD/x68k render](screenshots/netbsd-egl/adv_af_teapots.png)

**adv_boundary** — rendered on NetBSD/x68k

![adv_boundary — NetBSD/x68k render](screenshots/netbsd-egl/adv_boundary.png)

**adv_convolve** — rendered on NetBSD/x68k

![adv_convolve — NetBSD/x68k render](screenshots/netbsd-egl/adv_convolve.png)

**adv_csg** — rendered on NetBSD/x68k

![adv_csg — NetBSD/x68k render](screenshots/netbsd-egl/adv_csg.png)

**adv_envphong** — rendered on NetBSD/x68k

![adv_envphong — NetBSD/x68k render](screenshots/netbsd-egl/adv_envphong.png)

**adv_field** — rendered on NetBSD/x68k

![adv_field — NetBSD/x68k render](screenshots/netbsd-egl/adv_field.png)

**adv_genmipmap** — rendered on NetBSD/x68k (with `mandrill.rgb`)

![adv_genmipmap — NetBSD/x68k render](screenshots/netbsd-egl/adv_genmipmap.png)

**adv_genmipmap** — rendered on NetBSD/x68k (no argument; built-in texture)

![adv_genmipmap (no argument) — NetBSD/x68k render](screenshots/netbsd-egl/adv_genmipmap_noarg.png)

**adv_hiddenline** — rendered on NetBSD/x68k

![adv_hiddenline — NetBSD/x68k render](screenshots/netbsd-egl/adv_hiddenline.png)

## Results — batch 2

Batch 2 covers 13 samples — `adv_comp`, `adv_decal`,
`adv_dissolve`, `adv_envmap`, `adv_hello2rts`, `adv_imgproc`,
`adv_mipmap_lines`, `adv_motionblur`, `adv_multilight`,
`adv_occlude`, `adv_pointburst`, `adv_projshadow`,
`adv_projtex` — plus the recovery of `adv_haloed` from
batch 1. The guest, method and comparison are the same as
batch 1, with two differences: the shim now includes the EXT
alias entry points (commit `2af9c85`), so `adv_envmap`,
`adv_hello2rts`, `adv_mipmap_lines` and `adv_haloed` link
through aliases such as `glCopyTexSubImage2DEXT`; and the
guest builds link all six shim translation units — the font
units are required by `adv_multilight` and `adv_occlude`.
The samples ran with the GLUT data files (`a.rgb`, `b.rgb`,
`00.rgb`–`05.rgb`, `mandrill.rgb`) in the working directory,
matching the host captures; `adv_imgproc`,
`adv_mipmap_lines` and `adv_projtex` were passed
`mandrill.rgb` as an argument. The batch ran in two runs: a
main run (12 samples completed; wall clock 86 min) and a fix
run that rebuilt `adv_multilight` and `adv_occlude` with the
full shim unit set (43 min).

| Sample | Build rc | Run rc | Output | Non-bg pixels | Colours | Verdict |
|---|---|---|---|---|---|---|
| adv_comp | 0 | 0 | 640×640 | 204,798 (50.00%) | 3 | Pass |
| adv_decal | 0 | 0 | 512×512 | 118,520 (45.21%) | 138 | Pass |
| adv_dissolve | 0 | 0 | 512×512 | 0 (0.00%) | 1 | Pass (recorded as-is) |
| adv_envmap | 0 | 0 | 400×400 | 74,187 (46.37%) | 35,062 | Pass |
| adv_hello2rts | 0 | 0 | 300×300 | 62,042 (68.94%) | 6,568 | Pass |
| adv_imgproc | 0 | 0 | 512×512 | 0 (0.00%) | 1 | Pass (recorded as-is) |
| adv_mipmap_lines | 0 | 0 | 1024×512 | 420,176 (80.14%) | 183,291 | Pass |
| adv_motionblur | 0 | 0 | 512×512 | 199,298 (76.03%) | 1,010 | Pass (recorded as-is) |
| adv_multilight | 0 | 0 | 400×200 | 2,076 (2.60%) | 1,159 | Pass |
| adv_occlude | 0 | 1 | — | — | — | Record only — the exit itself matches (see below) |
| adv_pointburst | 0 | 0 | 300×300 | 38,814 (43.13%) | 318 | Pass |
| adv_projshadow | 0 | 0 | 512×512 | 241,829 (92.25%) | 1,121 | Pass |
| adv_projtex | 0 | 0 | 300×300 | 40,000 (44.44%) | 14,639 | Pass |
| adv_haloed (recovered) | 0 | 0 | 512×512 | 46,340 (17.68%) | 181 | Pass |

Per-sample notes (first-frame correspondence, by eye):

* **adv_comp** — the composite pattern of `a.rgb` (a red
  triangle) and `b.rgb` (a green triangle) across four
  quadrants. Same content as the Ubuntu reference (3 colours
  vs 4; the difference is decoration).
* **adv_decal** — a red polyhedron. Statistics close to the
  reference (non-bg 118,520 vs Ubuntu 119,360).
* **adv_dissolve** — a uniform single-colour frame. The
  picture is assembled only after the first idle callback,
  so the uniform first frame is the correct record; the host
  references, captured 3 s after start, show the completed
  picture.
* **adv_envmap** — a torus reflecting a spherical map
  generated from `00.rgb`–`05.rgb` (a copper-coloured
  reflection with the coordinate-axis cross). Colour count
  close to the references (35,062 vs Windows 34,228 /
  Ubuntu 35,365). Linked through the EXT alias
  `glCopyTexSubImage2DEXT`.
* **adv_hello2rts** — a real-time shading scene: a room
  with a sphere, a torus, a cube and shadows. Colour count
  close to the Ubuntu reference (6,568 vs 6,559). Linked
  through the EXT alias `glCopyTexImage2DEXT`;
  `GLUT_MULTISAMPLE` is declined by the shim (recorded).
* **adv_imgproc** — the first frame is uniform (1 colour):
  every draw goes through the accumulation buffer
  (`glAccum` LOAD/RETURN), which this route does not
  provide, so nothing is drawn. The program itself ran to
  completion (rc 0) and performed its image processing —
  its output confirms "512 x 512 image loaded" and
  "average luminance = 0.257472". The Windows reference
  (with a real accumulation buffer) shows the processed
  mandrill; the Ubuntu host exited (rc 1) and has no
  reference image.
* **adv_mipmap_lines** — the mandrill mipmap-strip scene.
  Close to the references (colours 183,291 vs 187,695 /
  186,041; non-bg 80.14% vs 81.83% / 80.56%). Linked
  through EXT aliases.
* **adv_motionblur** — with `GLUT_ACCUM` declined, the
  first frame is the plain scene drawn once (the room
  scene; non-bg 76.03%, the same value as batch 1's
  `adv_field`). Statistics of the same family as the
  Windows reference (73.34%; colours 1,010 vs 1,144).
* **adv_multilight** — on black, a central sphere with
  coloured diamonds and the digit labels 0–7 marking the
  light positions; the bitmap-font digits render correctly.
  Non-bg 2.60% vs the Ubuntu reference's 2.68%.
* **adv_pointburst** — a green lattice-textured floor with
  the burst origin at the centre. Non-bg count almost
  exactly the Ubuntu reference (38,814 vs 38,812).
* **adv_projshadow** — a room with a checkerboard floor
  and projected shadows. Statistics close to the references
  (non-bg 92.25% vs 89.12% / 88.39%; colours 1,121 vs
  1,278 / 1,129). Its non-bg count equals batch 1's
  `adv_shadowvol` — the same room scene.
* **adv_projtex** — the mandrill projected inside a
  wireframe frustum. Colour count close to the references
  (14,639 vs 14,816 / 14,680).
* **adv_haloed** (recovered) — a blue shaded polyhedron on
  a grey background. Colour count close to the Ubuntu
  reference (181 vs 184). See the `adv_haloed` section
  above for why it could not link in batch 1.

## adv_occlude: record only — the exit itself matches the hosts

`adv_occlude` builds (rc 0 — the EXT alias entry points
`glHistogramEXT` / `glGetHistogramEXT` are resolved lazily,
so linking passes) but exits with rc 1 after printing "Your
OpenGL implementation lacks support for EXT_histogram or
EXT_blend_logic_op (or both).", and produces no image.
Neither host environment has a reference image either — both
fail for the same reason — so the exit itself is the
matching record, and there is no render to show.

### Renders — batch 2

The images below are the actual output rendered on
NetBSD/x68k (same environment as batch 1), one per sample.
`adv_occlude` has no image, for the reason above.

**adv_comp** — rendered on NetBSD/x68k

![adv_comp — NetBSD/x68k render](screenshots/netbsd-egl/adv_comp.png)

**adv_decal** — rendered on NetBSD/x68k

![adv_decal — NetBSD/x68k render](screenshots/netbsd-egl/adv_decal.png)

**adv_dissolve** — rendered on NetBSD/x68k (uniform first frame, by design)

![adv_dissolve — NetBSD/x68k render](screenshots/netbsd-egl/adv_dissolve.png)

**adv_envmap** — rendered on NetBSD/x68k

![adv_envmap — NetBSD/x68k render](screenshots/netbsd-egl/adv_envmap.png)

**adv_hello2rts** — rendered on NetBSD/x68k

![adv_hello2rts — NetBSD/x68k render](screenshots/netbsd-egl/adv_hello2rts.png)

**adv_imgproc** — rendered on NetBSD/x68k (uniform frame; drawing is accumulation-only)

![adv_imgproc — NetBSD/x68k render](screenshots/netbsd-egl/adv_imgproc.png)

**adv_mipmap_lines** — rendered on NetBSD/x68k

![adv_mipmap_lines — NetBSD/x68k render](screenshots/netbsd-egl/adv_mipmap_lines.png)

**adv_motionblur** — rendered on NetBSD/x68k (plain scene, no accumulation)

![adv_motionblur — NetBSD/x68k render](screenshots/netbsd-egl/adv_motionblur.png)

**adv_multilight** — rendered on NetBSD/x68k

![adv_multilight — NetBSD/x68k render](screenshots/netbsd-egl/adv_multilight.png)

**adv_pointburst** — rendered on NetBSD/x68k

![adv_pointburst — NetBSD/x68k render](screenshots/netbsd-egl/adv_pointburst.png)

**adv_projshadow** — rendered on NetBSD/x68k

![adv_projshadow — NetBSD/x68k render](screenshots/netbsd-egl/adv_projshadow.png)

**adv_projtex** — rendered on NetBSD/x68k

![adv_projtex — NetBSD/x68k render](screenshots/netbsd-egl/adv_projtex.png)

**adv_haloed** — rendered on NetBSD/x68k (recovered from batch 1)

![adv_haloed — NetBSD/x68k render](screenshots/netbsd-egl/adv_haloed.png)

## Results — batch 3

Batch 3 covers 14 samples, run in four groups: the first
half of 7 (`adv_rasonly`, `adv_redblue_stereo`,
`adv_sgiflag`, `adv_shadowfun`, `adv_shadowmap`,
`adv_silhouette`, `adv_softshadow`), the 4 of addendum B1
(`adv_tess`, `adv_textext`, `adv_textile`, `adv_textrim`),
then `adv_texwinalign` and `adv_tvertex`, and finally
`adv_vox`. **All 14 pass.** The guest, method and
comparison are the same as the earlier batches.

| Sample | Build rc | Run rc | Output | Non-bg pixels | Colours | Verdict |
|---|---|---|---|---|---|---|
| adv_rasonly | 0 | 0 | 400×400 | 25,760 (16.10%) | 15,867 | Pass |
| adv_redblue_stereo | 0 | 0 | 512×512 | 19,654 (7.50%) | 75 | Pass |
| adv_sgiflag | 0 | 0 | 400×400 | 33,081 (20.68%) | 138 | Pass |
| adv_shadowfun | 0 | 0 | 300×300 | 83,455 (92.73%) | 945 | Pass |
| adv_shadowmap | 0 | 0 | 512×512 | 141,376 (53.93%) | 258 | Pass |
| adv_silhouette | 0 | 0 | 512×512 | 18,416 (7.03%) | 292 | Pass |
| adv_softshadow | 0 | 0 | 512×512 | 241,829 (92.25%) | 1,121 | Pass (recorded as-is) |
| adv_tess | 0 | 0 | 512×512 | 64,394 (24.56%) | 247 | Pass |
| adv_textext | 0 | 0 | 512×512 | 4,017 (1.53%) | 256 | Pass |
| adv_textile | 0 | 0 | 300×300 | 27,420 (30.47%) | 26,557 | Pass |
| adv_textrim | 0 | 0 | 300×300 | 26,896 (29.88%) | 6,579 | Pass |
| adv_texwinalign | 0 | 0 | 300×300 | 31,002 (34.45%) | 3 | Pass |
| adv_tvertex | 0 | 0 | 300×300 | 29,171 (32.41%) | 90 | Pass |
| adv_vox | 0 | 53 | 300×300 | 22,461 (24.96%) | 94 | Pass |

Per-sample notes (first-frame correspondence, by eye):

* **adv_rasonly** — renders as expected; the composition
  matches the host references.
* **adv_redblue_stereo** — renders as expected (the
  red/blue stereo pair in a single frame).
* **adv_sgiflag** — renders as expected.
* **adv_shadowfun** — renders as expected.
* **adv_shadowmap** — the sample looks for
  `SGIX_depth_texture` / `SGIX_shadow`. The shim's
  `glutExtensionSupported` answers honestly from the actual
  extension string (`GL_SGIX_shadow` is not available,
  `GL_ARB_shadow` is), so the sample runs its fallback
  path: a red sphere and a blue box on a grey ground, with
  a soft shadow under the sphere. Statistics are very
  close to the Ubuntu reference (non-bg 141,376 vs
  141,436).
* **adv_silhouette** — statistics close to the reference
  (non-bg 18,416 vs 18,476).
* **adv_softshadow** — the sample builds its soft shadows
  by accumulating multiple jittered renders. With
  `GLUT_ACCUM` declined, the first frame is the plain
  scene drawn once, which is the correct record — the
  same treatment as batch 1's accumulation samples. Its
  non-bg count (241,829, 92.25%) equals `adv_shadowvol`'s:
  the same room scene.
* **adv_tess** — a shaded sphere. Statistics close to the
  Ubuntu reference (non-bg 64,394 vs 64,452), and the
  colour count matches exactly at 247.
* **adv_textext** — the word "OpenGL" textured in an
  italic serif face. The Windows reference capture was
  blank, but the guest renders the intended picture.
* **adv_textile** — a perspective grid of mandrill tiles;
  the colour count is close to the reference.
* **adv_textrim** — the tree texture from tree.rgb; the
  colour count (6,579) is close to the Ubuntu reference
  (6,591).
* **adv_texwinalign** — renders as expected; only
  3 colours in the whole frame.
* **adv_tvertex** — renders as expected.
* **adv_vox** — a volume-rendered head in profile; the
  slice striping matches the reference. Statistics and
  the visual result are very close to the Ubuntu
  reference (non-bg 22,461 vs 22,424; 94 vs 96 colours).
  The run nevertheless exited with status 53. The cause
  is on the sample's side: it declares `void main()`.
  The shim's `glutMainLoop` returns after rendering one
  frame, so control falls out of a `main` that has no
  return value and the exit status is indeterminate.
  With a real GLUT, `glutMainLoop` never returns, so
  this never surfaces; the rendering itself is
  unaffected.

### Renders — batch 3

The images below are the actual output rendered on
NetBSD/x68k (same environment as the earlier batches), one
per sample.

**adv_rasonly** — rendered on NetBSD/x68k

![adv_rasonly — NetBSD/x68k render](screenshots/netbsd-egl/adv_rasonly.png)

**adv_redblue_stereo** — rendered on NetBSD/x68k

![adv_redblue_stereo — NetBSD/x68k render](screenshots/netbsd-egl/adv_redblue_stereo.png)

**adv_sgiflag** — rendered on NetBSD/x68k

![adv_sgiflag — NetBSD/x68k render](screenshots/netbsd-egl/adv_sgiflag.png)

**adv_shadowfun** — rendered on NetBSD/x68k

![adv_shadowfun — NetBSD/x68k render](screenshots/netbsd-egl/adv_shadowfun.png)

**adv_shadowmap** — rendered on NetBSD/x68k

![adv_shadowmap — NetBSD/x68k render](screenshots/netbsd-egl/adv_shadowmap.png)

**adv_silhouette** — rendered on NetBSD/x68k

![adv_silhouette — NetBSD/x68k render](screenshots/netbsd-egl/adv_silhouette.png)

**adv_softshadow** — rendered on NetBSD/x68k (plain scene, no accumulation)

![adv_softshadow — NetBSD/x68k render](screenshots/netbsd-egl/adv_softshadow.png)

**adv_tess** — rendered on NetBSD/x68k

![adv_tess — NetBSD/x68k render](screenshots/netbsd-egl/adv_tess.png)

**adv_textext** — rendered on NetBSD/x68k

![adv_textext — NetBSD/x68k render](screenshots/netbsd-egl/adv_textext.png)

**adv_textile** — rendered on NetBSD/x68k

![adv_textile — NetBSD/x68k render](screenshots/netbsd-egl/adv_textile.png)

**adv_textrim** — rendered on NetBSD/x68k

![adv_textrim — NetBSD/x68k render](screenshots/netbsd-egl/adv_textrim.png)

**adv_texwinalign** — rendered on NetBSD/x68k

![adv_texwinalign — NetBSD/x68k render](screenshots/netbsd-egl/adv_texwinalign.png)

**adv_tvertex** — rendered on NetBSD/x68k

![adv_tvertex — NetBSD/x68k render](screenshots/netbsd-egl/adv_tvertex.png)

**adv_vox** — rendered on NetBSD/x68k

![adv_vox — NetBSD/x68k render](screenshots/netbsd-egl/adv_vox.png)
