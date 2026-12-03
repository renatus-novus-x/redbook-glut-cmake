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
* `egl-shim/glut_shim.c` — the shim implementation proper, one C99
  file (the teapot lives in its own imported file, below).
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
  * Platonic solids (`glutWire/SolidTetrahedron`,
    `glutWire/SolidOctahedron`, `glutWire/SolidIcosahedron`) share one
    table-driven implementation; the octahedron is the one the samples
    use (`accanti` / `accpersp`). The dodecahedron
    (`glutWire/SolidDodecahedron`) uses the vertex/face tables of
    freeglut's `fg_geometry.c` at their native scale (circumscribed
    radius √3, as in classic GLUT and freeglut — verified against the
    freeglut build of the SGI `decal` sample). `glutSetColor()` is a
    no-op stub so the colour-index samples still link.
  * The teapot — `glutSolidTeapot()` / `glutWireTeapot()`, plus
    freeglut's teacup and teaspoon entry points from the same file —
    is **imported from freeglut 3.4.0**: `egl-shim/fg_teapot.c` with
    the byte-identical data header `egl-shim/fg_teapot_data.h`. The
    import keeps freeglut's copyright and permission notices
    verbatim, lists the shim-side modifications in a marked note
    inside the file, and is attributed in `egl-shim/NOTICE.md`.
    Because the geometry is freeglut's own Bézier-patch evaluation,
    the teapot matches the freeglut/GLUT reference builds.
  * Fonts — `glutBitmapCharacter()` / `glutBitmapWidth()` /
    `glutBitmapLength()` / `glutBitmapHeight()` and the
    `glutStroke*()` counterparts, with the `GLUT_BITMAP_*` /
    `GLUT_STROKE_*` font handles — are **imported from freeglut
    3.4.0** the same way as the teapot: `egl-shim/fg_font.c` plus the
    unmodified data files `fg_font_data.c`, `fg_stroke_roman.c`,
    `fg_stroke_mono_roman.c` (see `egl-shim/NOTICE.md`). The SGI
    Advanced samples need them (`multilight`, `occlude`).
  * Queries and registrations the SGI Advanced samples use:
    `glutExtensionSupported()` is an honest lookup in
    `glGetString(GL_EXTENSIONS)` (whole-token match; 0 when no
    context exists yet) — samples that probe SGI extension names
    Mesa does not expose (e.g. `GL_SGIX_shadow`) take their own
    fallback paths, exactly as on a host build.
    `glutInitDisplayString()` parses the criterion string and folds
    the capability words the shim honours (`rgb`, `double`, `depth`,
    `stencil`, `accum`, `samples`, …) into the display mode; numeric
    criteria are accepted and cut at the first comparison operator,
    matching how the samples use them.
    `glutGet(GLUT_DISPLAY_MODE_POSSIBLE)` runs a real
    `eglChooseConfig` probe with the current display mode instead of
    answering unconditionally. `glutLayerGet()` answers for the one
    normal plane the shim has (overlay questions get 0; the normal
    plane reports damaged, so first frames clear every buffer).
    Visibility and timer callbacks are registered and stored like
    the input callbacks (never fired — there is no event loop), the
    cursor entry points are no-ops, and the menu family is stubbed
    like the menu calls the shim already had.
  * EXT-named GL entry points are supplied as aliases where a
    libGL build exports only the core name. The NetBSD 11.1 base
    libGL (Mesa 21.3.7) lacks six EXT names the SGI Advanced
    samples use — `glPolygonOffsetEXT` (first hit in the field by
    `haloed`), `glCopyTexImage2DEXT`, `glCopyTexSubImage2DEXT`,
    `glTexSubImage2DEXT`, `glHistogramEXT` and `glGetHistogramEXT`
    (presence and absence verified against that libGL's symbol
    table) — so the shim defines each as a forward to the core
    entry point of the same signature. EXT names that build does
    export (`glBindTextureEXT`, `glTexImage3DEXT`,
    `glBlendEquationEXT`, …) are not redefined. The histogram pair
    is resolved lazily through `eglGetProcAddress()`: the core
    imaging-subset entry points are missing from the GLVND
    libOpenGL the root project links against, and a direct
    reference from the shim would break the link of every shim
    user there. (The one user, `occlude`, checks for
    `GL_EXT_histogram` first and exits before calling them when
    the extension is absent.)
  * The pixel readback first drains any GL error the sample itself
    left pending (the accumulation samples raise `GL_INVALID_OPERATION`
    from every `glAccum()` call); a stale error must not fail the
    readback.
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
targets. `REDBOOK_EGL_SHIM_SAMPLES` selects which samples get a shim
target; since the full classification below it defaults to **empty,
meaning all 56 samples** (an explicit list such as
`-DREDBOOK_EGL_SHIM_SAMPLES="hello;cube"` still works and builds only
those). The normal 56 targets are untouched;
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

## Full 56-sample classification (2026-12-03)

All 56 samples were built against the shim and run once on this VM
(same headless EGL environment as above), to map out how far the shim
path reaches before running more samples on NetBSD/x68k. Classes:

* **A** — the initial frame is a meaningful picture; a NetBSD run
  candidate. (48 samples)
* **B** — runs, but the initial frame is blank or incidental *by the
  sample's own design* (input-driven or stdout-driven). (3)
* **C** — runs to completion and even produces an approximation image,
  but the sample requests a feature no EGL config can provide
  (colour-index visual, accumulation buffer), so the picture is not
  the one the sample demonstrates. (5)
* **D** — does not link: a GLUT function the shim does not implement.
  (0 — the three former members were resolved by the freeglut teapot
  import, see below.)

Build result: **56/56** shim targets build (before the teapot import
it was 53/56, with `teapots` / `texgen` / `dof` failing to link on
`glutSolidTeapot`). Every sample exited 0. A-class images are in
`docs/screenshots/egl-shim/` (48 PNGs, plus the class-C `dof`
approximation frame).

| sample | class | size | non-bg pixels | colours | note |
|---|---|---|---|---|---|
| aaindex | C | 200×200 | 600 (1.50%) | 2 | Requests `GLUT_INDEX`; no EGL config offers a colour-index visual. RGB fallback draws the two anti-aliased lines in the current colour — the colour-index ramp is lost. |
| aapoly | A | 200×200 | 3,676 (9.19%) | 3,673 | Blending-antialiased filled polygons. |
| aargb | A | 200×200 | 600 (1.50%) | 8 | Anti-aliased lines with an RGB colour ramp (the RGB counterpart of aaindex). |
| accanti | C | 250×250 | 26,890 (43.02%) | 172 | Requests `GLUT_ACCUM`; EGL/Mesa has no accumulation buffer, so `glAccum` is inert and the frame is a single jittered pass (torus, sphere, cube, octahedron) without the accumulated antialiasing. |
| accpersp | C | 250×250 | 25,978 (41.56%) | 156 | Same as accanti, with the perspective scene. |
| alpha | A | 200×200 | 17,068 (42.67%) | 4 | (Batch 2, see above.) |
| alpha3D | A | 500×500 | 24,050 (9.62%) | 1,130 | Two lit spheres and a cube with depth — initial frame of the idle-animated scene. |
| bezcurve | A | 500×500 | 667 (0.27%) | 3 | Bézier curve with its control points. |
| bezmesh | A | 500×500 | 42,349 (16.94%) | 237 | Lit Bézier mesh (evaluators + lighting). |
| bezsurf | A | 500×500 | 3,680 (1.47%) | 2 | Wireframe Bézier surface. |
| checker | A | 250×250 | 9,476 (15.16%) | 2 | (Batch 2, see above.) |
| clip | A | 500×500 | 1,695 (0.68%) | 2 | Wire sphere cut by clipping planes. |
| colormat | A | 500×500 | 85,784 (34.31%) | 247 | (Batch 2, see above.) |
| cube | A | 500×500 | 964 (0.39%) | 2 | (Batch 1, see above.) |
| dof | C | 400×400 | 22,381 (13.99%) | 5,064 | Builds and runs since the teapot import, but still requests `GLUT_ACCUM`: `glAccum` is inert, so the frame is a single jittered pass over the five-teapot row (red, gold, grey, green, cyan) without the accumulated depth-of-field blur. |
| double | A | 250×250 | 15,625 (25.00%) | 2 | The spinning square at its rest angle; the animation is idle-driven, the still is the sample's content. |
| drawf | A | 100×100 | 156 (1.56%) | 2 | `glBitmap` glyphs; the sample carries its own bitmap font data (no GLUT font API needed). |
| feedback | B | 100×100 | 51 (0.51%) | 2 | The sample's real output is the feedback token dump on stdout; the framebuffer catches only a fragment of one glyph. |
| fog | A | 500×500 | 24,480 (9.79%) | 2,128 | Five spheres receding into fog. |
| fogindex | C | 500×500 | 8,560 (3.42%) | 75 | Requests `GLUT_INDEX`. RGB fallback: the wire spheres still fade toward the black fog colour, but the colour-index fog ramp the sample demonstrates cannot be reproduced. |
| font | A | 300×100 | 1,479 (4.93%) | 2 | Bitmap text rows; the sample carries its own font bitmaps. |
| hello | A | 250×250 | 15,625 (25.00%) | 2 | (Batch 1, see above.) |
| image | A | 250×250 | 2,048 (3.28%) | 2 | `glDrawPixels` raster image (procedurally generated). |
| light | A | 500×500 | 85,784 (34.31%) | 247 | (Batch 2, see above.) |
| lines | A | 400×150 | 1,065 (1.77%) | 2 | (Batch 1, see above.) |
| list | A | 650×50 | 3,525 (10.85%) | 2 | Display-list torus in a wide, short window. |
| material | A | 600×450 | 91,776 (33.99%) | 15,270 | (Batch 2, see above.) |
| mipmap | A | 500×500 | 77,618 (31.05%) | 7 | Textured quads at several depths, showing the mipmap levels. |
| model | A | 500×500 | 1,601 (0.64%) | 2 | (Batch 2, see above.) |
| movelight | A | 500×500 | 53,906 (21.56%) | 197 | Solid torus with the light-position marker cube (initial position; motion is mouse-driven). |
| pickdepth | A | 200×200 | 25,000 (62.50%) | 4 | Three overlapping spheres; the scene renders statically (depth picking itself is mouse-driven). |
| picksquare | A | 100×100 | 8,844 (88.44%) | 9 | Grid of coloured squares; picking is mouse-driven, the board renders statically. |
| planet | A | 500×500 | 6,300 (2.52%) | 2 | (Batch 1, see above.) |
| polyoff | A | 300×300 | 17,032 (18.92%) | 204 | Sphere with a polygon-offset wireframe overlay. |
| polys | A | 350×150 | 17,370 (33.09%) | 2 | Stipple-masked polygons. |
| quadric | A | 500×500 | 30,117 (12.05%) | 195 | Row of GLU quadrics (sphere, cylinder, disk, partial disk). |
| robot | A | 500×500 | 1,516 (0.61%) | 2 | Wireframe robot arm at its rest pose (joint motion is keyboard-driven). |
| scene | A | 500×500 | 69,111 (27.64%) | 205 | Lit scene — torus on a cone stand, sphere behind — exercising the shim's solid cone/torus/sphere. |
| select | A | 200×200 | 1,017 (2.54%) | 5 | Selection-test scene renders statically; the hit list is produced on mouse clicks. |
| smooth | A | 500×500 | 55,611 (22.24%) | 47,369 | (Batch 1, see above.) |
| stencil | A | 400×400 | 29,363 (18.35%) | 4,919 | Blue sphere and yellow torus masked through the stencil buffer (the EGL config supplies stencil bits when `GLUT_STENCIL` is requested). |
| stroke | A | 440×120 | 2,127 (4.03%) | 2 | Stroke-font text; the sample carries its own stroke letter data. |
| surface | A | 500×500 | 79,870 (31.95%) | 229 | Lit NURBS surface (GLU NURBS). |
| teapots | A | 500×600 | 61,678 (20.56%) | 17,454 | 24 teapots (4 columns × 6 rows), each with different material parameters, drawn by the imported freeglut `glutSolidTeapot`. Matches the Windows freeglut reference position for position. |
| tess | A | 500×500 | 26,250 (10.50%) | 8,752 | Tessellated quad-with-hole and rainbow star (GLU tessellation). |
| tesswind | A | 500×500 | 49,625 (19.85%) | 2 | Star polygons under the four winding rules. |
| texbind | A | 250×250 | 9,476 (15.16%) | 3 | Two checker-textured quads (texture-object binding). |
| texgen | A | 256×256 | 14,516 (22.15%) | 999 | Green teapot with red stripes — `glTexGen` object-linear coordinates over the sample's stripe texture, on the imported freeglut teapot. Matches the Windows reference. |
| texprox | B | — | — | — | By design: the texture-proxy test runs in `init()`, prints its verdict on stdout, and `display()` is `exit(0)`. No frame exists. |
| texsub | A | 250×250 | 9,476 (15.16%) | 2 | Checker texture with a replaced sub-image. |
| texturesurf | A | 500×500 | 42,308 (16.92%) | 1,906 | Checker-textured Bézier surface. |
| torus | A | 200×200 | 1,682 (4.21%) | 2 | Wireframe torus from the sample's own evaluator code. |
| trim | A | 500×500 | 65,088 (26.04%) | 243 | Trimmed NURBS surface. |
| unproject | B | 500×500 | 0 (0.00%) | 1 | `display()` only clears; points are plotted from the mouse callback, which never fires. |
| varray | A | 350×350 | 45,000 (36.73%) | 20,733 | Two large triangles drawn through vertex arrays. |
| wrap | A | 250×250 | 9,476 (15.16%) | 2 | Checker quads under the texture wrap modes. |

### The teapot: imported from freeglut (2026-12-03)

This section previously explained why the teapot was left
unimplemented: `glutSolidTeapot` / `glutWireTeapot` need the Utah
teapot's Bézier patch dataset (32 patches; 129 unique control points
in freeglut's deduplicated form, 306 counting duplicates), the
dataset was not present in this repository's reach, and reproducing
it from memory risked a subtly deformed teapot — worse than none for
screenshot comparison.

The blocker was resolved by importing the implementation from a
trusted source: **freeglut 3.4.0**'s own `src/fg_teapot.c` and
`src/fg_teapot_data.h`, taken from the freeglut tree on this machine.
The import follows freeglut's license strictly:

* `fg_teapot_data.h` is a **byte-identical copy** (SHA-256 recorded
  in `egl-shim/NOTICE.md`), including its data-provenance notes: the
  data derives from the teaset archive uploaded by Juhana Kouhia,
  who received the models from Philip Schneider in 1990.
* `fg_teapot.c` keeps freeglut's copyright notice and permission
  notice **verbatim** at the top of the file. The only changes are
  the ones the shim structurally needs — the freeglut includes
  replaced by plain `<GL/gl.h>` / `<math.h>` / `<string.h>`, the
  `FREEGLUT_EXIT_IF_NOT_INITIALISED` guards and `FGAPIENTRY` markers
  removed, and freeglut's geometry-submission helpers
  (`fghDrawGeometrySolid` / `fghDrawGeometryWire`, in freeglut's
  `fg_geometry.c`) implemented locally in immediate mode with the
  same geometry — and they are listed in a clearly marked "Shim
  modification note" inside the file, kept separate from the
  original notice.
* `egl-shim/NOTICE.md` records the attribution, reproduces the
  license text verbatim, and states that the freeglut name is used
  only to identify the source, not in promotion of this project.

Result: the shim build is **56/56**; `teapots` and `texgen` are
class A, verified against the Windows freeglut screenshots (the 24
material teapots match position for position; the texgen teapot
carries the same red stripes). `glutWireTeapot` — used by no sample —
was smoke-tested separately and renders the wireframe teapot.
`dof` now builds and runs but stays class C: it also requests
`GLUT_ACCUM`, so its frame is one jittered pass without the
accumulated depth-of-field blur.

The font samples turned out not to need GLUT font functions at all:
`font` and `drawf` carry their own bitmap data for `glBitmap()`, and
`stroke` carries its own stroke-letter segments — all three are
class A unmodified.

### SGI Advanced collections: 89 of 92 build against the shim (2026-12-03)

The `collections/` programs were trial-built one by one against the
shim; the 29 that initially failed were missing the entry points
listed under "Queries and registrations" above, the fonts, the
dodecahedron, or the cursor constants — all added. 26 of the 29 now
build and run (89 of 92 in total; the per-program result is the
`build_egl_shim` column of the collection manifests). The three
that stay out, by design:

* `zcomposite` (both the '96 and '97 copies) draws its picture into
  a GLUT **overlay plane** (`glutEstablishOverlay`,
  `glutUseLayer`, …). The shim has no overlay planes and does not
  fake them — a stub would silently change what the program draws.
* `videoresize` demonstrates the SGI **video-resize panel**
  (`glutSetupVideoResizing`, `glutVideoResize`, …). There is no
  video panel to resize offscreen.

Render checks on Ubuntu (llvmpipe) against the host freeglut
screenshots: 20 of the 26 produce frames that match the references
in composition. The remaining differences are the samples' own
first-frame states, not shim defects — `dissolve` (both copies) and
`warp` only build their picture after the first idle callback (a
second display pass of `dissolve`, run as an experiment, produces
the expected checkerboard), and `decal`'s green "T" sits on a
back-facing side at animation angle 0 and is culled exactly as the
sample sets it up. `bump` and `volume` build but exit on data files
the GLUT distribution does not ship — the same behaviour as the
host builds — and `occlude` exits because Mesa honestly lacks
`EXT_histogram` / `EXT_blend_logic_op`, again as on the host.

### NetBSD run priority (next batches)

NetBSD runs are slow (the first batch took 7–22 minutes per sample
on ix68k/softpipe), so the A-class samples are ordered in tiers —
static and cheap first, then by feature-verification value. Within a
tier, smaller windows go first.

* **Tier 1 — quick wins** (small windows, line/text/evaluator
  basics): aargb, drawf, font, stroke, list, picksquare, bezcurve,
  clip, torus, double, robot.
* **Tier 2 — the texture family** (the texture path is so far
  exercised on NetBSD only by checker): mipmap, texbind, texsub,
  wrap, texturesurf, texgen (texture generation on the imported
  freeglut teapot).
* **Tier 3 — lighting / NURBS / tessellation value**: scene, surface,
  trim, tess, tesswind, quadric, bezmesh, bezsurf, movelight, fog,
  alpha3D, stencil, polys, polyoff, image, varray, aapoly,
  pickdepth, select, teapots (the imported freeglut teapot at
  500×600 — the heaviest window of the set).

Not planned: class B (no picture to collect). Class D is now empty.
The five class-C samples (aaindex, fogindex, accanti, accpersp, dof)
could be run opportunistically at the lowest priority — the
approximation frames still document how far the RGB fallback goes on
NetBSD.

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
bisection test program. Files needed — exactly four from this repository
(two compile units, two headers), plus the unmodified sample sources:

| file | role | compile unit |
|---|---|---|
| `egl-shim/glut_shim.c` | the shim implementation | compile once, link into every sample (or archive as a library) |
| `egl-shim/fg_teapot.c` | freeglut teapot implementation, imported under freeglut's license (see `egl-shim/NOTICE.md`) | compile once, link into every sample alongside `glut_shim.o` |
| `egl-shim/fg_teapot_data.h` | freeglut teapot data (unmodified copy) | not compiled separately; `fg_teapot.c` `#include`s it by relative path, so keep it in the same directory as `fg_teapot.c` |
| `egl-shim/include/GL/glut.h` | shim header | not compiled; put `egl-shim/include` **first** on the include path |
| `<sample>.c` (from redbook.zip, patched copies are fine) | the sample | one per executable |

Native build inside the guest (NetBSD base has EGL/GL/GLU headers and
libraries under `/usr/X11R7`):

```sh
CC=cc
CFLAGS="-O2 -I/path/to/egl-shim/include -I/usr/X11R7/include"
LIBS="-L/usr/X11R7/lib -Wl,-R/usr/X11R7/lib -lEGL -lGL -lGLU -lm"

$CC $CFLAGS -c glut_shim.c -o glut_shim.o
$CC $CFLAGS -c fg_teapot.c -o fg_teapot.o
$CC $CFLAGS -o hello_egl  hello.c  glut_shim.o fg_teapot.o $LIBS
$CC $CFLAGS -o planet_egl planet.c glut_shim.o fg_teapot.o $LIBS
# … same pattern for lines, smooth, cube
```

The link line is unchanged by the teapot import (`-lEGL -lGL -lGLU
-lm`); `fg_teapot.o` only needs the C library and libm alongside the
GL calls it makes through the current context.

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
