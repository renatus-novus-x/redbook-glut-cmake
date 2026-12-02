# NetBSD/x68k — EGL offscreen field verification

English | [日本語](netbsd-egl.ja.md)

Verification dates: 2026-12-02 – 2026-12-03 (JST)
Samples: first batch — `hello`, `lines`, `smooth`, `cube`, `planet`
(unmodified sources, built against the [EGL shim](egl-shim.md))

## Conclusion

**All five samples pass on NetBSD/x68k.** Rendered offscreen through
EGL's surfaceless platform and Mesa's software rasteriser (softpipe)
on an ix68k guest (68030), the output matches the Ubuntu reference
images both visually and statistically. `cube` is pixel-identical.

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
    reset does not reproduce on ix68k, so it is treated as an
    emulator-side issue, not a Mesa/NetBSD one.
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

## Results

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

## Notes and cautions

* **Do not run these binaries on pix68k.** Context creation resets
  that machine (see above); pix68k is used as a build host only.
  ix68k or real hardware is the run target.
* **Prepare generous swap first.** 12 MB of RAM is not the problem by
  itself — Mesa's context creation wants roughly 60 MB of backing.
  ≈ 288 MB of total swap is the verified-working configuration.
* The renderer is softpipe, not llvmpipe (llvmpipe is unavailable on
  m68k and fails at EGL initialisation), so fine rasterisation details
  differ slightly from the Ubuntu/llvmpipe references. Content,
  colours and proportions are the comparison criteria.
* Renders: [`docs/screenshots/netbsd-egl/`](screenshots/netbsd-egl/)
