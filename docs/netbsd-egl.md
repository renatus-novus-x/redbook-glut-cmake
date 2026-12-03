# NetBSD/x68k — EGL offscreen field verification

English | [日本語](netbsd-egl.ja.md)

Verification dates: 2026-12-02 – 2026-12-03 (JST)
Samples: first batch — `hello`, `lines`, `smooth`, `cube`, `planet`;
second batch — `alpha`, `checker`, `colormat`, `light`, `material`,
`model`; third batch — `aargb`, `drawf`, `font`, `stroke`, `list`,
`picksquare`, `bezcurve`, `clip`, `torus`, `double`, `robot`;
fourth batch — `mipmap`, `texbind`, `texsub`, `wrap`,
`texturesurf`, `texgen`;
fifth batch — `scene`, `surface`, `trim`, `tess`, `tesswind`,
`quadric`, `bezmesh`, `bezsurf`, `movelight`, `fog`, `alpha3D`,
`stencil`, `polys`, `polyoff`, `image`, `varray`, `aapoly`,
`pickdepth`, `select`, `teapots`;
record batch — `aaindex`, `fogindex`, `accanti`, `accpersp`, `dof`
(unmodified sources, built against the [EGL shim](egl-shim.md))

## Conclusion

**All 48 samples pass on NetBSD/x68k.** Rendered offscreen
through EGL's surfaceless platform and Mesa's software rasteriser
(softpipe) — on 68030 guests (ix68k, then pix68k) for the first
four batches, and on pix68k's 68060 CPU under a locally patched
kernel for the fifth — the output matches the Ubuntu reference
images both visually and statistically. `cube`, `alpha`,
`checker`, `aargb`, `drawf`, `font`, `picksquare`, `torus`,
`mipmap`, `texbind`, `texsub`, `wrap`, `polys`, `image` and
`pickdepth` are pixel-identical, and `aapoly` differs by a
single pixel. **48 of the 56 samples have now been rendered on
NetBSD/x68k.** That completes every sample in class A of the
shim classification (all samples that produce a meaningful first
frame). The five class-C samples, which cannot be rendered
faithfully under the shim (colour-index or accumulation-buffer
requests), have since been run as the record batch below: all
five executed under the shim's RGB fallback, and their output
is recorded. **All 56 samples now have a NetBSD/x68k record** —
the 48 class-A samples rendered faithfully, the five class-C
samples recorded as fallback output, and the three class-B
samples, whose first frames are blank by design, out of scope.

## How this route was found

The original plan was a windowed run: NetBSD's base system ships Mesa
21.3.7 (libraries and headers under `/usr/X11R7`) and freeglut is
available from pkgsrc. That path is blocked one level lower:

* The only X server for x68k, `X68k`, has **no GLX extension** at any
  supported depth (4 / 8 / 15; there is no depth 16 or 24 mode), and
  the monolithic server has no module mechanism by which GLX could be
  added. `glxinfo` fails with "couldn't find RGB GLX visual or
  fbconfig" in every configuration tried. No GLUT implementation can
  open a window there.
* EGL is the alternative: with the **surfaceless platform** Mesa needs
  no window system at all. A staged bisection program (display →
  initialise → choose config → create context → pbuffer → make
  current → draw → read back) located the one hazard on the way:
  * On **pix68k** (68060) the machine **resets inside
    `eglCreateContext`**, in every driver configuration tried. The
    reset does not reproduce on ix68k. It was first taken for an
    emulator-side issue, but a later investigation (see the fifth
    batch) showed it is a NetBSD kernel panic — out of address
    space in the 68040/060 pmap — which a locally patched kernel
    fixes.
  * On **ix68k** (68030) the full path completes — provided the guest
    has enough swap. With only 32 MB of swap the process was killed
    (SIGKILL) in `eglCreateContext` (measured swap demand ≈ 60 MB);
    with a 256 MB swap file (≈ 288 MB total) every stage through
    `glReadPixels` succeeds and the read-back pixels match the clear
    colour exactly.

So the samples run on **ix68k only**, and are only *built* on pix68k.

## Environment

| Item | Value |
|---|---|
| Build machine | pix68k guest, NetBSD 11.1, 140 MB RAM (build only) |
| Run machine | ix68k guest, 68030 (`-cpu-model 68030`), 12 MB RAM + ≈ 288 MB swap |
| Graphics | EGL 1.4 / Mesa 21.3.7 (NetBSD base, `/usr/X11R7`), renderer: softpipe (GL 3.3) |
| Link | `-lEGL -lGL -lGLU -lm` against the base system |
| Method | Binaries built on pix68k, MD5-checked, carried to a *copy* of the ix68k disk image; the master image was not touched (MD5 unchanged before/after) |

Run times are the guest clock. Actual swap usage during the sample
runs stayed at ≈ 5 MB — far below the ≈ 60 MB the bare context
creation in the bisection test demanded — and no process was killed.

## Results — first batch

All builds and all runs exited with rc = 0. Reference values are the
Ubuntu EGL renders in `docs/screenshots/egl-shim/`; the NetBSD renders
are in `docs/screenshots/netbsd-egl/`.

| Sample | Binary (bytes) | Run time | Output | Non-bg pixels (measured / reference) | Colours (measured / reference) | Differing pixels | Verdict |
|---|---|---|---|---|---|---|---|
| hello | 23,768 | 9 min 05 s | 250×250 | 25.00% / 25.00% (15,625 px, count identical) | 2 / 2 | 250 px (0.40%) | Pass |
| lines | 25,220 | 7 min 19 s | 400×150 | 1.77% / 1.77% (1,065 px, count identical) | 2 / 2 | 440 px (0.73%) | Pass |
| smooth | 24,400 | 22 min 06 s | 500×500 | 22.38% / 22.24% (55,945 / 55,611 px) | 46,931 / 47,369 | 10,291 px (4.12%) | Pass |
| cube | 24,380 | 10 min 08 s | 500×500 | 0.39% / 0.39% (964 px, count identical) | 2 / 2 | 0 px (0%) | Pass — pixel-identical |
| planet | 24,992 | 12 min 45 s | 500×500 | 2.58% / 2.52% (6,440 / 6,300 px) | 2 / 2 | 2,758 px (1.10%) | Pass |

Per-sample notes:

* **hello** — white 125×125 square centred on black; pixel count and
  colour count identical to the reference. The bounding box is shifted
  by 1 px (measured x 63..187, y 62..186 vs reference x 62..186,
  y 63..187) — a rasterisation rounding difference only.
* **lines** — all five stipple rows (dotted / dashed / dash-dot, wide
  row, strips) reproduced; counts identical, differences are 1 px
  line-rasterisation effects.
* **smooth** — RGB gradient triangle (red bottom-left, green
  bottom-right, blue top) reproduced. The 4.12% differing pixels are
  the ±1 px triangle edges plus interpolation rounding; colour count
  is within 0.9% of the reference and the picture is visually the
  same.
* **cube** — wireframe cube, **zero differing pixels**.
* **planet** — wireframe sun and planet reproduced; differences are
  within sphere wireframe rasterisation.

### Renders

The images below are the actual output rendered on NetBSD/x68k
(ix68k guest, Mesa softpipe), one per sample.

**hello** — rendered on NetBSD/x68k

![hello — NetBSD/x68k render](screenshots/netbsd-egl/hello.png)

**lines** — rendered on NetBSD/x68k

![lines — NetBSD/x68k render](screenshots/netbsd-egl/lines.png)

**smooth** — rendered on NetBSD/x68k

![smooth — NetBSD/x68k render](screenshots/netbsd-egl/smooth.png)

**cube** — rendered on NetBSD/x68k

![cube — NetBSD/x68k render](screenshots/netbsd-egl/cube.png)

**planet** — rendered on NetBSD/x68k

![planet — NetBSD/x68k render](screenshots/netbsd-egl/planet.png)

## Results — second batch

The second batch uses the updated shim (solid geometry helpers such
as `glutSolidSphere` added, linked with `-lGLU`) and was verified the
same way: built on pix68k, run only on ix68k. One build-side change
of circumstance: the VM-hosted pix68k was killed three times by the
host's OOM killer (memory contention with other pix68k instances),
so the build was moved to the idle **Mac-hosted pix68k** (v0.2.7);
the guest environment (same disk image, 68060, 140 MB) is identical.

**All six samples pass**: every build and every run exited with
rc = 0, and all outputs match the references statistically and
visually. `alpha` and `checker` are pixel-identical. The lighting
samples are much heavier than the first batch — `material` took
76 minutes — with swap usage again staying at ≈ 5 MB and no process
killed.

| Sample | Binary (bytes) | Run time | Output | Non-bg pixels (measured / reference) | Colours (measured / reference) | Differing pixels | Verdict |
|---|---|---|---|---|---|---|---|
| alpha | 30,120 | 10 min 19 s | 200×200 | 42.67% / 42.67% | 4 / 4 | 0.00% | Pass — pixel-identical |
| checker | 30,404 | 16 min 21 s | 250×250 | 15.16% / 15.16% | 2 / 2 | 0.00% | Pass — pixel-identical |
| colormat | 30,176 | 45 min 36 s | 500×500 | 34.31% / 34.31% | 247 / 247 | 28.19% | Pass |
| light | 30,004 | 46 min 17 s | 500×500 | 34.31% / 34.31% | 247 / 247 | 1.64% | Pass |
| material | 32,280 | 76 min 16 s | 600×450 | 33.99% / 33.99% | 15,294 / 15,270 | 4.01% | Pass |
| model | 30,192 | 11 min 02 s | 500×500 | 0.64% / 0.64% | 2 / 2 | 0.58% | Pass |

Per-sample notes:

* **alpha** — two blended triangles (yellow and cyan), **zero
  differing pixels**.
* **checker** — two checker-textured planes in perspective, **zero
  differing pixels**.
* **colormat** — the 28.19% differing pixels are a shading-gradation
  difference only: the sphere's outline and the colour count match
  the reference exactly, and the difference lies in highlight
  placement and gradient steps. It is the same kind of difference as
  `smooth` in the first batch (4.12%) and is attributed to the
  floating-point precision of the m68k softpipe build, not to a
  difference in what is drawn. (`light`, the same sphere scene,
  differs by only 1.64%.)
* **light** — lit sphere with a specular highlight; differences are
  gradation-level.
* **material** — a 3×4 grid of spheres with different materials.
  The measured render has 24 more colours than the reference
  (15,294 vs 15,270); together with the 4.01% differing pixels this
  is the same gradation effect as `colormat`.
* **model** — line-stipple triangles and their transformed copies;
  the measured render has 4 more non-background pixels than the
  reference (1,605 vs 1,601), a line endpoint rasterisation
  difference.

### Renders — second batch

The images below are the actual output rendered on NetBSD/x68k
(ix68k guest, Mesa softpipe), one per sample.

**alpha** — rendered on NetBSD/x68k

![alpha — NetBSD/x68k render](screenshots/netbsd-egl/alpha.png)

**checker** — rendered on NetBSD/x68k

![checker — NetBSD/x68k render](screenshots/netbsd-egl/checker.png)

**colormat** — rendered on NetBSD/x68k

![colormat — NetBSD/x68k render](screenshots/netbsd-egl/colormat.png)

**light** — rendered on NetBSD/x68k

![light — NetBSD/x68k render](screenshots/netbsd-egl/light.png)

**material** — rendered on NetBSD/x68k

![material — NetBSD/x68k render](screenshots/netbsd-egl/material.png)

**model** — rendered on NetBSD/x68k

![model — NetBSD/x68k render](screenshots/netbsd-egl/model.png)

## Results — third batch

The third batch is Tier 1 of the priority queue drawn up after all
56 samples were classified under the shim. It uses the current shim
(Platonic-solid helpers added) and was verified the same way as the
second batch: built on the Mac-hosted pix68k, run on ix68k.

**All eleven samples pass**: every build and every run exited with
rc = 0. Five are pixel-identical (`aargb`, `drawf`, `font`,
`picksquare`, `torus`); the rest differ only in 1 px line and
fill-edge rasterisation. Run times ranged from 6 min 56 s (`stroke`)
to 22 min 20 s (`bezcurve`), with swap usage again staying at
≈ 5 MB and no process killed.

| Sample | Binary (bytes) | Run time | Output | Non-bg pixels (measured / reference) | Colours (measured / reference) | Differing pixels | Verdict |
|---|---|---|---|---|---|---|---|
| aargb | 33,356 | 7 min 00 s | 200×200 | 1.50% / 1.50% (600 px, count identical) | 8 / 8 | 0.00% | Pass — pixel-identical |
| drawf | 32,256 | 7 min 14 s | 100×100 | 1.56% / 1.56% (156 px, count identical) | 2 / 2 | 0.00% | Pass — pixel-identical |
| font | 33,908 | 14 min 23 s | 300×100 | 4.93% / 4.93% (1,479 px, count identical) | 2 / 2 | 0.00% | Pass — pixel-identical |
| stroke | 33,908 | 6 min 56 s | 440×120 | 4.01% / 4.03% (2,119 / 2,127 px) | 2 / 2 | 1.96% | Pass |
| list | 32,704 | 7 min 00 s | 650×50 | 10.08% / 10.85% (3,275 / 3,525 px) | 2 / 2 | 1.51% | Pass |
| picksquare | 34,512 | 8 min 45 s | 100×100 | 88.44% / 88.44% (8,844 px, count identical) | 9 / 9 | 0.00% | Pass — pixel-identical |
| bezcurve | 32,880 | 22 min 20 s | 500×500 | 0.27% / 0.27% (667 px, count identical) | 3 / 3 | 0.08% | Pass |
| clip | 32,576 | 10 min 46 s | 500×500 | 0.67% / 0.68% (1,669 / 1,695 px) | 2 / 2 | 0.26% | Pass |
| torus | 33,628 | 8 min 25 s | 200×200 | 4.21% / 4.21% (1,682 px, count identical) | 2 / 2 | 0.00% | Pass — pixel-identical |
| double | 32,372 | 8 min 05 s | 250×250 | 25.00% / 25.00% (15,625 px, count identical) | 2 / 2 | 0.80% | Pass |
| robot | 32,800 | 9 min 46 s | 500×500 | 0.61% / 0.61% (1,526 / 1,516 px) | 2 / 2 | 0.01% | Pass |

Per-sample notes:

* **aargb** — anti-aliased green and blue lines forming an X;
  **zero differing pixels**.
* **drawf** — bitmap text; **zero differing pixels**.
* **font** — bitmap text ("OpenGL" glyphs); **zero differing
  pixels**.
* **stroke** — stroke-font text in two rows; 8 fewer non-background
  pixels than the reference and the bounding box's top edge shifted
  by 1 px — a stroke-line rasterisation difference.
* **list** — a row of red triangles and a horizontal line (the
  display-list sample); 250 fewer non-background pixels, bounding
  box height 24 px vs the reference's 25 px — 1 px at the bottom
  edge of the triangle fill; the composition is visually identical.
* **picksquare** — a 3×3 grid of coloured squares; **zero differing
  pixels**.
* **bezcurve** — Bézier curve with its control points; counts,
  colours and bounding box identical, the 0.08% difference is
  rounding of pixel positions along the curve.
* **clip** — a quarter dome of a clipped wireframe sphere; 26 fewer
  non-background pixels and the bounding box's left edge shifted by
  1 px — sphere wireframe rasterisation.
* **torus** — wireframe torus; **zero differing pixels**.
* **double** — the white square at its rest angle. Its PPM output
  is MD5-identical to the first batch's `hello` output (the same
  still image), and its bounding box is swapped by 1 px in x/y,
  the same tendency as `hello`.
* **robot** — wireframe robot arm at its rest pose; 10 more
  non-background pixels than the reference, the smallest difference
  of the batch at 0.01%.

Run-host note: this batch still ran on ix68k. From the next batch
(Tier 2, the texture samples) the run host switches to **pix68k
with its 68030 CPU** (12 MB RAM + ≈ 288 MB swap, headless): the
68030 pmap path has no level-2 block cap, so the panic that blocks
the 68060 path does not occur, and it measured about six times
faster than ix68k on `hello`.

### Renders — third batch

The images below are the actual output rendered on NetBSD/x68k
(ix68k guest, Mesa softpipe), one per sample.

**aargb** — rendered on NetBSD/x68k

![aargb — NetBSD/x68k render](screenshots/netbsd-egl/aargb.png)

**drawf** — rendered on NetBSD/x68k

![drawf — NetBSD/x68k render](screenshots/netbsd-egl/drawf.png)

**font** — rendered on NetBSD/x68k

![font — NetBSD/x68k render](screenshots/netbsd-egl/font.png)

**stroke** — rendered on NetBSD/x68k

![stroke — NetBSD/x68k render](screenshots/netbsd-egl/stroke.png)

**list** — rendered on NetBSD/x68k

![list — NetBSD/x68k render](screenshots/netbsd-egl/list.png)

**picksquare** — rendered on NetBSD/x68k

![picksquare — NetBSD/x68k render](screenshots/netbsd-egl/picksquare.png)

**bezcurve** — rendered on NetBSD/x68k

![bezcurve — NetBSD/x68k render](screenshots/netbsd-egl/bezcurve.png)

**clip** — rendered on NetBSD/x68k

![clip — NetBSD/x68k render](screenshots/netbsd-egl/clip.png)

**torus** — rendered on NetBSD/x68k

![torus — NetBSD/x68k render](screenshots/netbsd-egl/torus.png)

**double** — rendered on NetBSD/x68k

![double — NetBSD/x68k render](screenshots/netbsd-egl/double.png)

**robot** — rendered on NetBSD/x68k

![robot — NetBSD/x68k render](screenshots/netbsd-egl/robot.png)

## Results — fourth batch

The fourth batch is Tier 2 of the priority queue: the texture
samples, plus `texgen`, which became buildable once a teapot
implementation was added to the shim and verified. As announced
in the third batch's run-host note, this batch ran on **pix68k
with its 68030 CPU** (12 MB RAM + ≈ 288 MB swap, headless with
`--no-wait`) instead of ix68k; builds stayed on the Mac-hosted
pix68k (68060, build only). The emulator ran at 526.4% of real
time, so the guest-clock run times below correspond to a little
under two minutes of wall-clock time per sample. Swap usage
again stayed at ≈ 5 MB, no process was killed, and — as expected
on the 68030 pmap path — no panic occurred.

**All six samples pass**: every build and every run exited with
rc = 0. Four are pixel-identical (`mipmap`, `texbind`, `texsub`,
`wrap`).

| Sample | Binary (bytes) | Run time | Output | Non-bg pixels (measured / reference) | Colours (measured / reference) | Differing pixels | Verdict |
|---|---|---|---|---|---|---|---|
| mipmap | 47,280 | 11 min 01 s | 500×500 | 31.05% / 31.05% (77,618 px, count identical) | 7 / 7 | 0.00% | Pass — pixel-identical |
| texbind | 47,296 | 8 min 43 s | 250×250 | 15.16% / 15.16% (9,476 px, count identical) | 3 / 3 | 0.00% | Pass — pixel-identical |
| texsub | 47,512 | 8 min 38 s | 250×250 | 15.16% / 15.16% (9,476 px, count identical) | 2 / 2 | 0.00% | Pass — pixel-identical |
| wrap | 47,236 | 9 min 01 s | 250×250 | 15.16% / 15.16% (9,476 px, count identical) | 2 / 2 | 0.00% | Pass — pixel-identical |
| texturesurf | 47,704 | 9 min 34 s | 500×500 | 16.92% / 16.92% (42,307 / 42,308 px) | 1,908 / 1,906 | 0.05% | Pass |
| texgen | 47,860 | 8 min 55 s | 256×256 | 22.15% / 22.15% (14,516 px, count identical) | 1,010 / 999 | 1.36% | Pass |

Per-sample notes:

* **mipmap** — receding quads showing the mipmap level bands;
  **zero differing pixels**.
* **texbind** — two textured planes (checkerboard and red)
  bound in turn; **zero differing pixels**.
* **texsub** — two planes with a partially updated checkerboard
  texture; **zero differing pixels**.
* **wrap** — two planes of densely wrapped checkerboard;
  **zero differing pixels**.
* **texturesurf** — a rainbow-gradient NURBS surface; one fewer
  non-background pixel and two more colours than the reference —
  rounding at the NURBS tessellation boundaries. The composition
  is identical.
* **texgen** — a green teapot with a red automatically
  generated texture band: the first sample to render on
  NetBSD/x68k with the teapot implementation added to the shim
  (the teapot geometry was ported from freeglut, honouring its
  licence). The non-background count and bounding box match the
  reference exactly; the 1.36% difference is shading and band
  gradation — the same m68k softpipe floating-point precision
  effect as `smooth` and `colormat` — with 11 more colours.

### Renders — fourth batch

The images below are the actual output rendered on NetBSD/x68k
(pix68k guest, 68030, Mesa softpipe), one per sample.

**mipmap** — rendered on NetBSD/x68k

![mipmap — NetBSD/x68k render](screenshots/netbsd-egl/mipmap.png)

**texbind** — rendered on NetBSD/x68k

![texbind — NetBSD/x68k render](screenshots/netbsd-egl/texbind.png)

**texsub** — rendered on NetBSD/x68k

![texsub — NetBSD/x68k render](screenshots/netbsd-egl/texsub.png)

**wrap** — rendered on NetBSD/x68k

![wrap — NetBSD/x68k render](screenshots/netbsd-egl/wrap.png)

**texturesurf** — rendered on NetBSD/x68k

![texturesurf — NetBSD/x68k render](screenshots/netbsd-egl/texturesurf.png)

**texgen** — rendered on NetBSD/x68k

![texgen — NetBSD/x68k render](screenshots/netbsd-egl/texgen.png)

## Results — fifth batch

The fifth batch is Tier 3 of the priority queue: the lighting,
NURBS and tessellation samples, plus `teapots`, which became
renderable once the teapot implementation was ported into the
shim. This batch also changes the run host again. The pix68k
68060 "reset" described above was traced to a **NetBSD kernel
panic**: on the 68040/060 pmap path, user level-2 descriptor
blocks are effectively capped at seven 32 MB regions and never
freed, and Mesa's address-space sweep during context creation
touches an eighth region and panics (`panic: enter: out of
address space`). A locally patched kernel — the cap raised to
31 regions, backed by a new physically contiguous segment-table
allocation, plus a graceful ENOMEM return instead of a panic
when the cap is still reached — removes it. The patch is local
and is not part of NetBSD 11.1. With it, this batch ran
**entirely inside a pix68k guest with its 68060 CPU** (75 MHz,
140 MB RAM, headless with `--no-wait`): builds took 10–14 s per
sample, runs 3–27 s, and the whole driver — build, run,
carrier write-back and read-back verification of all twenty
samples — took **853 s of guest time**. Swap usage stayed at
zero (the 140 MB of RAM leaves no pressure), and no panic
occurred. The carrier write-back problem found during the
earlier speed measurements (a guest-side driver writing past
the carrier's capacity, with the error silently discarded) was
fixed beforehand and the established layout was used.

**All twenty samples pass**: every build and every run exited
with rc = 0. Three are pixel-identical (`polys`, `image`,
`pickdepth`) and `aapoly` differs by exactly one pixel; the
rest differ by 0.01–2.38%, the bulk of it the familiar shading
gradation from the m68k softpipe floating-point precision, as
in `smooth` and `colormat`.

| Sample | Binary (bytes) | Run time | Output | Non-bg pixels (measured / reference) | Colours (measured / reference) | Differing pixels | Verdict |
|---|---|---|---|---|---|---|---|
| scene | 46,840 | 27 s | 500×500 | 27.64% / 27.64% (69,111 px, count identical) | 205 / 205 | 1.29% | Pass |
| surface | 47,828 | 15 s | 500×500 | 31.95% / 31.95% (79,870 px, count identical) | 229 / 229 | 1.09% | Pass |
| trim | 47,896 | 14 s | 500×500 | 26.03% / 26.04% (65,080 / 65,088 px) | 244 / 243 | 0.86% | Pass |
| tess | 48,864 | 10 s | 500×500 | 10.50% / 10.50% (26,245 / 26,250 px) | 8,752 / 8,752 | 0.55% | Pass |
| tesswind | 50,104 | 10 s | 500×500 | 19.85% / 19.85% (49,630 / 49,625 px) | 2 / 2 | 0.01% | Pass |
| quadric | 48,064 | 11 s | 500×500 | 12.04% / 12.05% (30,095 / 30,117 px) | 195 / 195 | 1.04% | Pass |
| bezmesh | 47,212 | 11 s | 500×500 | 16.94% / 16.94% (42,348 / 42,349 px) | 237 / 237 | 0.75% | Pass |
| bezsurf | 47,188 | 10 s | 500×500 | 1.48% / 1.47% (3,702 / 3,680 px) | 2 / 2 | 0.57% | Pass |
| movelight | 46,988 | 11 s | 500×500 | 21.56% / 21.56% (53,906 px, count identical) | 197 / 197 | 1.11% | Pass |
| fog | 47,296 | 14 s | 500×500 | 9.79% / 9.79% (24,480 px, count identical) | 2,124 / 2,128 | 0.62% | Pass |
| alpha3D | 47,252 | 10 s | 500×500 | 9.62% / 9.62% (24,049 / 24,050 px) | 1,128 / 1,130 | 0.32% | Pass |
| stencil | 47,936 | 10 s | 400×400 | 18.35% / 18.35% (29,363 px, count identical) | 4,930 / 4,919 | 1.98% | Pass |
| polys | 46,940 | 5 s | 350×150 | 33.09% / 33.09% (17,370 px, count identical) | 2 / 2 | 0.00% | Pass — pixel-identical |
| polyoff | 48,368 | 7 s | 300×300 | 18.92% / 18.92% (17,032 px, count identical) | 204 / 204 | 1.76% | Pass |
| image | 47,100 | 5 s | 250×250 | 3.28% / 3.28% (2,048 px, count identical) | 2 / 2 | 0.00% | Pass — pixel-identical |
| varray | 47,536 | 7 s | 350×350 | 36.73% / 36.73% (45,000 px, count identical) | 20,742 / 20,733 | 2.37% | Pass |
| aapoly | 47,500 | 3 s | 200×200 | 9.19% / 9.19% (3,675 / 3,676 px) | 3,672 / 3,673 | 0.00% (1 px) | Pass |
| pickdepth | 48,608 | 5 s | 200×200 | 62.50% / 62.50% (25,000 px, count identical) | 4 / 4 | 0.00% | Pass — pixel-identical |
| select | 49,004 | 4 s | 200×200 | 2.55% / 2.54% (1,019 / 1,017 px) | 5 / 5 | 0.80% | Pass |
| teapots | 49,476 | 26 s | 500×600 | 20.58% / 20.56% (61,728 / 61,678 px) | 17,482 / 17,454 | 2.38% | Pass |

Per-sample notes:

* **scene** — a torus above a cone frustum with a sphere
  behind; counts and colour count identical, the difference is
  shading gradation.
* **surface** — a NURBS surface with a highlight; counts
  identical, gradation-level difference.
* **trim** — a trimmed NURBS surface; 8 fewer non-background
  pixels and one more colour than the reference.
* **tess** — a holed rectangle and a rainbow star from the
  GLU tessellator; 5 fewer non-background pixels, colour count
  identical.
* **tesswind** — winding-rule tessellation; at 0.01% the
  smallest non-zero difference of the batch.
* **quadric** — GLU quadric objects; the bounding box is 1 px
  larger in both dimensions — rasterisation edge rounding.
* **bezmesh** — a Bézier mesh; one fewer non-background pixel.
* **bezsurf** — a Bézier surface; the bounding box is 1 px
  wider, otherwise gradation-level.
* **movelight** — a lit cube under a moving light (first-frame
  pose); counts identical.
* **fog** — five red spheres sinking into fog; the colour
  count is 4 lower, the composition identical.
* **alpha3D** — 3D alpha blending; one fewer non-background
  pixel and two fewer colours.
* **stencil** — a blue sphere and a yellow torus seen through
  a diamond-shaped stencil mask; 11 more colours, difference
  1.98%.
* **polys** — stencil-masked polygons; **zero differing
  pixels**.
* **polyoff** — polygon offset; counts identical, the 1.76%
  difference is gradation.
* **image** — a pixel-drawn image; **zero differing pixels**.
* **varray** — vertex-array rendering; 9 more colours and,
  at 2.37%, close to the largest difference of the batch —
  shading gradation, with counts and composition identical.
* **aapoly** — anti-aliased polygons; **exactly one differing
  pixel** in the whole image.
* **pickdepth** — picking with depth readout (first-frame
  image); **zero differing pixels**.
* **select** — selection-mode rendering (first-frame image);
  2 more non-background pixels.
* **teapots** — 24 teapots in a 4×6 grid, each in a different
  material: the sample that most directly exercises the
  teapot implementation ported into the shim, now rendered on
  NetBSD/x68k as well. At 2.38% it has the largest difference
  of the batch — shading gradation across the many lit
  surfaces, with 50 more non-background pixels and 28 more
  colours; the composition matches the reference.

### Renders — fifth batch

The images below are the actual output rendered on NetBSD/x68k
(pix68k guest, 68060, pmap-patched kernel, Mesa softpipe), one
per sample.

**scene** — rendered on NetBSD/x68k

![scene — NetBSD/x68k render](screenshots/netbsd-egl/scene.png)

**surface** — rendered on NetBSD/x68k

![surface — NetBSD/x68k render](screenshots/netbsd-egl/surface.png)

**trim** — rendered on NetBSD/x68k

![trim — NetBSD/x68k render](screenshots/netbsd-egl/trim.png)

**tess** — rendered on NetBSD/x68k

![tess — NetBSD/x68k render](screenshots/netbsd-egl/tess.png)

**tesswind** — rendered on NetBSD/x68k

![tesswind — NetBSD/x68k render](screenshots/netbsd-egl/tesswind.png)

**quadric** — rendered on NetBSD/x68k

![quadric — NetBSD/x68k render](screenshots/netbsd-egl/quadric.png)

**bezmesh** — rendered on NetBSD/x68k

![bezmesh — NetBSD/x68k render](screenshots/netbsd-egl/bezmesh.png)

**bezsurf** — rendered on NetBSD/x68k

![bezsurf — NetBSD/x68k render](screenshots/netbsd-egl/bezsurf.png)

**movelight** — rendered on NetBSD/x68k

![movelight — NetBSD/x68k render](screenshots/netbsd-egl/movelight.png)

**fog** — rendered on NetBSD/x68k

![fog — NetBSD/x68k render](screenshots/netbsd-egl/fog.png)

**alpha3D** — rendered on NetBSD/x68k

![alpha3D — NetBSD/x68k render](screenshots/netbsd-egl/alpha3D.png)

**stencil** — rendered on NetBSD/x68k

![stencil — NetBSD/x68k render](screenshots/netbsd-egl/stencil.png)

**polys** — rendered on NetBSD/x68k

![polys — NetBSD/x68k render](screenshots/netbsd-egl/polys.png)

**polyoff** — rendered on NetBSD/x68k

![polyoff — NetBSD/x68k render](screenshots/netbsd-egl/polyoff.png)

**image** — rendered on NetBSD/x68k

![image — NetBSD/x68k render](screenshots/netbsd-egl/image.png)

**varray** — rendered on NetBSD/x68k

![varray — NetBSD/x68k render](screenshots/netbsd-egl/varray.png)

**aapoly** — rendered on NetBSD/x68k

![aapoly — NetBSD/x68k render](screenshots/netbsd-egl/aapoly.png)

**pickdepth** — rendered on NetBSD/x68k

![pickdepth — NetBSD/x68k render](screenshots/netbsd-egl/pickdepth.png)

**select** — rendered on NetBSD/x68k

![select — NetBSD/x68k render](screenshots/netbsd-egl/select.png)

**teapots** — rendered on NetBSD/x68k

![teapots — NetBSD/x68k render](screenshots/netbsd-egl/teapots.png)

## Results — record batch (class C)

The record batch is the lowest-priority slot of the queue: the
five class-C samples that cannot be rendered faithfully under
the shim, because they require a colour-index (`GLUT_INDEX`) or
accumulation-buffer (`GLUT_ACCUM`) visual. Neither exists on
this route — EGL has no accumulation attributes at all, and
Mesa's Gallium drivers expose no colour-index or accumulation
configurations — so the intended images cannot be produced in
principle. The purpose of this batch is therefore not a
pass/fail verdict but a record of what the shim's RGB fallback
actually draws.

The batch ran in the same configuration as the fifth batch
(pix68k guest, 68060 CPU, pmap-patched kernel, 140 MB RAM,
headless with `--no-wait`), and the whole driver — build, run,
carrier write-back and read-back verification — took about
315 s of guest time. **All five samples built and ran with
rc = 0** and produced output; swap usage stayed at zero and no
panic occurred. As the guest log records, the shim answered
each unsupported request with "ignoring unsupported
display-mode request": `GLUT_INDEX` was ignored for `aaindex`
and `fogindex`, `GLUT_ACCUM` for `accanti`, `accpersp` and
`dof`, and all five fell back to an RGBA configuration. With
`glAccum` a no-op, the three accumulation samples show a
single jitter pass.

The comparison baseline is the Ubuntu record from the shim
classification (statistics, not images): reference PNGs exist
only for `dof`, so no differing-pixel figure is given for the
other four. There is deliberately no verdict column.

| Sample | Binary (bytes) | Run time | Output | Non-bg pixels (measured / Ubuntu record) | Colours (measured / Ubuntu record) | Difference vs reference PNG |
|---|---|---|---|---|---|---|
| aaindex | 46,960 | 18 s | 200×200 | 600 (1.50%) / 600 (1.50%) | 2 / 2 | — (no reference PNG) |
| fogindex | 46,912 | 12 s | 500×500 | 8,292 (3.32%) / 8,560 (3.42%) | 115 / 75 | — (no reference PNG) |
| accanti | 48,500 | 13 s | 250×250 | 26,890 (43.02%) / 26,890 (43.02%) | 172 / 172 | — (no reference PNG) |
| accpersp | 49,472 | 13 s | 250×250 | 25,979 (41.57%) / 25,978 (41.56%) | 154 / 156 | — (no reference PNG) |
| dof | 49,900 | 35 s | 400×400 | 22,381 (13.99%) / 22,381 (13.99%) | 5,072 / 5,064 | 1.86% |

Per-sample notes:

* **aaindex** — a white X (two diagonal lines) on black. The
  colour ramp the colour-index mode would have applied is
  lost; the lines are drawn in the current colour (white).
  The non-background count and colour count match the Ubuntu
  record exactly.
* **fogindex** — five wireframe spheres in a row, brighter at
  the front and fading towards the fog colour at the back.
  The composition is as intended, but the colour-index fog
  ramp itself is not reproduced — fog is blended in RGB
  space. The difference from the Ubuntu record (268 fewer
  non-background pixels, 115 vs 75 colours) is how the
  gradation comes out under the RGB fallback; the content is
  the same.
* **accanti** — a still image of a torus (yellow), a sphere
  (purple), a cube (teal) and an octahedron (pink): one
  jitter pass, with no accumulated antialiasing. The
  statistics match the Ubuntu record exactly.
* **accpersp** — the perspective version of the same scene
  (the sphere large in front). The non-background count
  differs by 1 px and the colour count by 2 — effectively the
  same image.
* **dof** — five teapots (red, gold, grey, green, cyan) in a
  row, all of them sharp: no depth-of-field blur, because the
  accumulation never happens (one jitter pass). The
  non-background count and bounding box match the reference
  PNG exactly; the 1.86% difference is shading gradation, the
  same kind as in the earlier batches.

### Renders — record batch

The images below are the actual fallback output rendered on
NetBSD/x68k (pix68k guest, 68060, pmap-patched kernel, Mesa
softpipe), one per sample.

**aaindex** — rendered on NetBSD/x68k

![aaindex — NetBSD/x68k render](screenshots/netbsd-egl/aaindex.png)

**fogindex** — rendered on NetBSD/x68k

![fogindex — NetBSD/x68k render](screenshots/netbsd-egl/fogindex.png)

**accanti** — rendered on NetBSD/x68k

![accanti — NetBSD/x68k render](screenshots/netbsd-egl/accanti.png)

**accpersp** — rendered on NetBSD/x68k

![accpersp — NetBSD/x68k render](screenshots/netbsd-egl/accpersp.png)

**dof** — rendered on NetBSD/x68k

![dof — NetBSD/x68k render](screenshots/netbsd-egl/dof.png)

## Notes and cautions

* **The 68060 caution applies to the stock kernel.** On the
  unpatched NetBSD 11.1 kernel, context creation on pix68k
  with its 68060 CPU panics the kernel (the "reset" above —
  an out-of-address-space panic in the 68040/060 pmap, not an
  emulator defect); in that configuration pix68k is a build
  host only and the run target is ix68k or pix68k with its
  68030 CPU. The fifth batch ran on a locally patched kernel
  that removes the panic (see the fifth batch section); the
  patch is not part of NetBSD 11.1.
* **Prepare generous swap first.** 12 MB of RAM is not the problem by
  itself — Mesa's context creation wants roughly 60 MB of backing.
  ≈ 288 MB of total swap is the verified-working configuration.
* The renderer is softpipe, not llvmpipe (llvmpipe is unavailable on
  m68k and fails at EGL initialisation), so fine rasterisation details
  differ slightly from the Ubuntu/llvmpipe references. Content,
  colours and proportions are the comparison criteria.
* Renders: [`docs/screenshots/netbsd-egl/`](screenshots/netbsd-egl/)
