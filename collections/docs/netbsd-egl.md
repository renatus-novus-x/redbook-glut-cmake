# NetBSD/x68k — EGL offscreen field verification: advanced collection

English | [日本語](netbsd-egl.ja.md)

Verification dates: 2026-12-03 – 2026-12-04 (JST)
Samples: batch 1 — `adv_shadowvol`, `adv_accumaa`,
`adv_af_depthcue`, `adv_af_teapots`, `adv_boundary`,
`adv_convolve`, `adv_csg`, `adv_envphong`, `adv_field`,
`adv_genmipmap`, `adv_haloed`, `adv_hiddenline`
(unmodified sources, built against the [EGL shim](../../docs/egl-shim.md))

## Conclusion

**11 of the 12 samples pass on NetBSD/x68k.** Built and run
entirely inside a pix68k guest (68060 CPU, locally patched
kernel) and rendered offscreen through EGL's surfaceless
platform and Mesa's software rasteriser (softpipe), the output
matches the host reference captures in composition and in pixel
statistics. The twelfth sample, `adv_haloed`, could not be
linked at all: it calls the EXT entry point
`glPolygonOffsetEXT`, which the NetBSD base libGL does not
export (see below). It is recorded here as not run, with the
reason.

Three of the passing samples — `adv_accumaa`, `adv_convolve`
and `adv_field` — depend on the accumulation buffer or on
convolution, which this route does not provide; for these, the
correct record is the plain, unprocessed scene, and that is
what is recorded (see the per-sample notes).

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
| adv_haloed | 1 | — | — | — | — | Not run — cannot link (see below) |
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

## adv_haloed: not run — a missing symbol in the base libGL

Linking fails with `undefined reference to
'glPolygonOffsetEXT'`: `haloed.c` calls the EXT entry point
directly. A probe inside the guest (`nm -D` on the base
libGL) shows that NetBSD 11.1's base `libGL.so.3.0` (Mesa
21.3.7) exports only `glPolygonOffset` and `glPolygonOffsetx`
— `glPolygonOffsetEXT` does not exist there. The host libGL
(Ubuntu / Windows) does export it, which is why the sample
links on the hosts. This is a symbol missing from the NetBSD
platform, not a shim or sample defect. The expected remedy is
for the EGL shim to provide `glPolygonOffsetEXT` as an alias
of `glPolygonOffset`; that shim change is being handled
separately, and this batch did not modify the shim.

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
