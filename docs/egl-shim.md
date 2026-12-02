# EGL offscreen GLUT shim — design and VM verification

English | [日本語](egl-shim.ja.md)

## Why this exists

On NetBSD/x68k the X server (`X68k`) has no GLX extension, so no GLUT
implementation can open a window there. EGL does work on that platform:
with the **surfaceless platform** and a **pbuffer surface**, Mesa renders
without any window system at all (verified on ix68k: full path from
`eglCreateContext` to `glReadPixels` succeeds, read-back pixels match the
clear colour; see the EGL bisection notes from the NetBSD/x68k work).

The shim in `egl-shim/` is a minimal GLUT replacement built on that path.
It lets an *unmodified* Red Book sample render exactly one frame
offscreen and writes the result to a PPM image, so the sample's drawing
can be checked on a machine that has no usable window system.

## Design

* `egl-shim/include/GL/glut.h` — GLUT-compatible header declaring the
  subset of the API the samples use. Putting `egl-shim/include` **first**
  on the include path makes a sample's `#include <GL/glut.h>` pick the
  shim instead of a real GLUT. No sample source is changed.
* `egl-shim/glut_shim.c` — the whole implementation, one C99 file.
  * `glutCreateWindow()` performs the EGL setup: platform display
    (surfaceless preferred), `eglInitialize`, `eglChooseConfig`
    (pbuffer-capable RGB; depth/stencil/alpha added when the sample's
    display mode asks for them; one relaxed retry), OpenGL context,
    pbuffer surface of the `glutInitWindowSize()` size (default
    300×300), `eglMakeCurrent`.
  * Display-mode requests EGL/Mesa cannot honour — `GLUT_INDEX`,
    `GLUT_ACCUM`, `GLUT_MULTISAMPLE`, `GLUT_STEREO` — are ignored, each
    with a note on stderr.
  * `glutMainLoop()` is deterministic and one-shot: it calls the reshape
    callback once (if registered), the display callback once, then reads
    the front buffer with `glReadPixels` and writes a binary PPM (P6,
    rows flipped to top-left origin). It then returns, so the sample's
    `main()` exits normally.
  * Input/idle callbacks (`glutKeyboardFunc`, `glutMouseFunc`,
    `glutSpecialFunc`, `glutIdleFunc`, …) are accepted and stored but
    never invoked; `glutPostRedisplay()` is a no-op; `glutSwapBuffers()`
    swaps only under `GLUT_DOUBLE`. Interactive samples therefore render
    their initial frame — which is exactly what a still-image check
    needs.
  * `glutWireCube()` and `glutWireSphere()` are included because `cube`
    and `planet` use them. The sphere is drawn the way GLU's `GLU_LINE`
    quadric looks (polar axis +Z: latitude rings + longitude lines), so
    the picture matches the real GLUT build.
  * Geometry helpers also cover the solid variants the lighting
    samples need — `glutSolidSphere()` (GLU quadric, smooth normals) —
    plus `glutSolidCube()`, `glutWireCone()` / `glutSolidCone()` (GLU
    quadrics) and `glutWireTorus()` / `glutSolidTorus()` (own
    tessellation) for later batches.
  * Output path: environment variable `RB_SHIM_OUT`, else
    `<window title>.ppm` (any directory part of the title is stripped,
    so samples that pass `argv[0]` as the title are safe).

### Portability constraints (for the NetBSD build)

* Plain C99 only — no glibc extensions, no Linux-only headers or calls.
* EGL 1.4 core API only. `eglGetPlatformDisplay` is EGL 1.5, so the shim
  looks it up — and its `eglGetPlatformDisplayEXT` variant — through
  `eglGetProcAddress()`, which is how the Mesa 21.3.7 in NetBSD's base
  system exposes the surfaceless platform. If neither exists it falls
  back to `eglGetDisplay(EGL_DEFAULT_DISPLAY)`, where Mesa honours the
  `EGL_PLATFORM=surfaceless` environment variable. The
  `EGL_PLATFORM_SURFACELESS_MESA` value is defined locally so
  `<EGL/eglext.h>` is not required.
* Link line: `-lEGL -lGL -lGLU` for the shim itself (the solid
  sphere/cone helpers use GLU quadrics; NetBSD's base system ships
  libGLU under `/usr/X11R7`, verified present); samples additionally
  link `-lm` and call GLU directly exactly as in the normal build.

## CMake integration

```
cmake -S . -B build-egl -DREDBOOK_EGL_SHIM=ON
cmake --build build-egl
```

`REDBOOK_EGL_SHIM` defaults to **OFF** and only *adds* `<sample>_egl`
targets (sample list in `REDBOOK_EGL_SHIM_SAMPLES`, default
`hello;lines;smooth;cube;planet;alpha;checker;colormat;light;material;model`).
The normal 56 targets are untouched;
a default configure/build was re-verified after adding the option
(56/56 build, no `_egl` targets).

## VM verification (Ubuntu, this machine, 2026-12-02)

Environment: no X server (`DISPLAY` unset), Mesa libEGL present in the
base install, EGL 1.5 / llvmpipe renderer. All five samples exited 0 and
produced PPMs at exactly the sizes their `glutInitWindowSize()` calls
request. PPM→PNG conversion and statistics by `scripts/ppm2png.py`;
images in `docs/screenshots/egl-shim/`.

| sample | size | non-bg pixels | colours | result |
|---|---|---|---|---|
| hello  | 250×250 | 15,625 (25.00%) | 2 | White square, exactly 125×125 px centred on black — matches the sample's 0.25–0.75 quad. |
| lines  | 400×150 | 1,065 (1.77%) | 2 | Five rows of stippled lines (dotted / dashed / dash-dot, wide row, strips) spanning x 50–349, as drawn by the sample. |
| smooth | 500×500 | 55,611 (22.24%) | 47,369 | Smooth-shaded triangle, red/green/blue corners; the large colour count confirms gradient interpolation (no flat shading). |
| cube   | 500×500 | 964 (0.39%) | 2 | Wireframe cube stretched ×2 vertically by the sample's `glScalef(1,2,1)`; bbox 84×168 confirms the aspect. |
| planet | 500×500 | 6,300 (2.52%) | 2 | Wireframe sun (concentric latitude rings + radial longitudes) with the small planet at +2 on x; `GLUT_DOUBLE` + `glutSwapBuffers` path reads back correctly. |

Comparison with the existing Ubuntu window screenshots
(`docs/screenshots/ubuntu/`): those are cropped window captures at
varying sizes, so the comparison is visual + statistical rather than
pixel-exact. All five shim renders match their screenshots in content,
orientation and proportions. One real difference was found and fixed
during verification: an early version of `glutWireSphere()` used a +Y
polar axis (globe-style grid), while GLU — and therefore the reference
screenshot — uses +Z; the shim now matches GLU.

Second batch (added 2026-12-03, same VM environment; the lighting
samples exercise the new `glutSolidSphere()` helper):

| sample | size | non-bg pixels | colours | result |
|---|---|---|---|---|
| alpha    | 200×200 | 17,068 (42.67%) | 4 | Two alpha-blended triangles — yellow (left), cyan (right), brighter overlap where they blend — matching the sample's drawing. |
| checker  | 250×250 | 9,476 (15.16%) | 2 | Two checkerboard-textured quads in perspective (flat front plane, receding side plane), texture filtering on. |
| colormat | 500×500 | 85,784 (34.31%) | 247 | Lit sphere via `glutSolidSphere`, colour-material tracking with the initial grey diffuse colour. |
| light    | 500×500 | 85,784 (34.31%) | 247 | Lit sphere via `glutSolidSphere` with a white specular highlight. Same view geometry as colormat (hence identical counts) but a different image. |
| material | 600×450 | 91,776 (33.99%) | 15,270 | The 3×4 grid of spheres with different material parameters on the dark teal clear colour — the richest image of the set, confirming per-material lighting. |
| model    | 500×500 | 1,601 (0.64%) | 2 | One solid outline triangle plus its three line-stippled copies under translation, scaling and rotation (modelling transforms). |

All six match their Ubuntu window screenshots in content, colours
and proportions. Images are in `docs/screenshots/egl-shim/`
(`alpha.png`, `checker.png`, `colormat.png`, `light.png`,
`material.png`, `model.png`). The NetBSD run of this batch has not
been done yet; it is expected to follow the first batch's route
(build on pix68k, run on ix68k).

## NetBSD/x68k field verification (2026-12-02 – 2026-12-03)

The first batch was also run on real NetBSD/x68k: built inside the
pix68k guest, executed on an ix68k guest (68030, 12 MB RAM + ≈288 MB
swap, Mesa 21.3.7 softpipe). **All five samples passed** — exit code 0,
output matching the VM reference images above (cube pixel-identical;
the rest within rasterisation rounding). Full environment, timings
and per-sample numbers: [docs/netbsd-egl.md](netbsd-egl.md).

## Building on pix68k for NetBSD/x68k

Final NetBSD binaries are built inside the pix68k guest (68060, 128 MB)
and carried over to ix68k, the same route that worked for the EGL
bisection test program. Files needed — exactly two from this repository,
plus the unmodified sample sources:

| file | role | compile unit |
|---|---|---|
| `egl-shim/glut_shim.c` | the shim implementation | compile once, link into every sample (or archive as a library) |
| `egl-shim/include/GL/glut.h` | shim header | not compiled; put `egl-shim/include` **first** on the include path |
| `<sample>.c` (from redbook.zip, patched copies are fine) | the sample | one per executable |

Native build inside the guest (NetBSD base has EGL/GL/GLU headers and
libraries under `/usr/X11R7`):

```sh
CC=cc
CFLAGS="-O2 -I/path/to/egl-shim/include -I/usr/X11R7/include"
LIBS="-L/usr/X11R7/lib -Wl,-R/usr/X11R7/lib -lEGL -lGL -lGLU -lm"

$CC $CFLAGS -c glut_shim.c -o glut_shim.o
$CC $CFLAGS -o hello_egl  hello.c  glut_shim.o $LIBS
$CC $CFLAGS -o planet_egl planet.c glut_shim.o $LIBS
# … same pattern for lines, smooth, cube
```

Notes for the NetBSD run:

* **Swap**: creating the GL context under Mesa's software rasteriser
  needed roughly 60 MB of swap in the EGL bisection tests. The 12 MB
  ix68k guest killed the process with only 32 MB of swap; a 256 MB swap
  file (≈288 MB total) let the full path complete. Prepare generous
  swap before running the samples.
* pix68k (68060) resets the machine inside `eglCreateContext`; that is
  an emulator-side issue isolated earlier — run the samples on ix68k
  (or real hardware), and only build on pix68k.
* The renderer on NetBSD is softpipe (GL 3.3 / Mesa 21.3.7), not
  llvmpipe (unavailable on m68k), so fine rasterisation details may
  differ slightly from the VM images above. Content, colours and
  proportions are the comparison criteria.
* PPM files can be carried back to a host and converted/checked with
  `scripts/ppm2png.py` (pure python3 stdlib).
* Run with `RB_SHIM_OUT=<name>.ppm` to control the output file name.
