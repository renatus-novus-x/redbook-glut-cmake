# NOTICE — third-party code in this directory

## Teapot implementation: `fg_teapot.c`, `fg_teapot_data.h`

The files `fg_teapot.c` and `fg_teapot_data.h` in this directory are
imported from **freeglut 3.4.0** (the files `src/fg_teapot.c` and
`src/fg_teapot_data.h` of that release). They provide
`glutSolidTeapot()` / `glutWireTeapot()` — plus freeglut's teacup and
teaspoon entry points, which the same file defines — for the EGL
offscreen shim.

* `fg_teapot_data.h` is an **unmodified copy** of the freeglut file
  (byte-identical, SHA-256
  `e0ae6c85628d5e2cf04c937c1dccd1d518188e76b194da007f3d14e993d7349e`).
* `fg_teapot.c` carries only the shim-side modifications listed in
  the "Shim modification note" at the top of that file: the freeglut
  includes were replaced by plain GL/math/string headers, freeglut's
  initialisation guards and calling-convention markers were removed,
  and freeglut's geometry-submission helpers (`fghDrawGeometrySolid`
  / `fghDrawGeometryWire`, in freeglut's `fg_geometry.c`) are
  implemented locally in immediate mode with the same geometry.
  No other code was altered.

The name "freeglut" appears in this repository only to identify the
source of this code. It is not used in advertising or otherwise to
promote this project.

### License

Copyright (c) 1999-2000 Pawel W. Olszta. All Rights Reserved.

The imported files are used under freeglut's license. The copyright
notice and permission notice are reproduced **verbatim** below, as
they appear at the top of `fg_teapot.c`:

> Copyright (c) 1999-2000 Pawel W. Olszta. All Rights Reserved.
> Written by Pawel W. Olszta, <olszta@sourceforge.net>
> Creation date: Fri Dec 24 1999
>
> Permission is hereby granted, free of charge, to any person obtaining a
> copy of this software and associated documentation files (the "Software"),
> to deal in the Software without restriction, including without limitation
> the rights to use, copy, modify, merge, publish, distribute, sublicense,
> and/or sell copies of the Software, and to permit persons to whom the
> Software is furnished to do so, subject to the following conditions:
>
> The above copyright notice and this permission notice shall be included
> in all copies or substantial portions of the Software.
>
> THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
> OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
> FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
> PAWEL W. OLSZTA BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
> IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
> CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

freeglut's `COPYING` file states that freeglut code without an
explicit copyright is covered by the same copyright and terms, and
adds (verbatim):

> Except as contained in this notice, the name of Pawel W. Olszta shall not be used in advertising or otherwise to promote the sale, use or other dealings in this Software without prior written authorization from Pawel W. Olszta.

### Provenance of the teapot data

As recorded in `fg_teapot_data.h` itself (kept verbatim in the
imported copy, including the original 1990 message): the data is
derived from an archive uploaded by Juhana Kouhia — the "teaset"
archive, `ftp://ftp.funet.fi/pub/sci/graphics/packages/objects/teasetorig.gz`
— and Juhana Kouhia received the models from Philip Schneider in
1990. In the freeglut data the control points have been deduplicated
(each control point is unique) and scaled to match freeglut's teapot
output; the patch structure expands 10 input patches to the full 32
Bézier patches by rotation and reflection.

## Font implementation and data: `fg_font.c`, `fg_font_data.c`, `fg_stroke_roman.c`, `fg_stroke_mono_roman.c`

The files `fg_font.c`, `fg_font_data.c`, `fg_stroke_roman.c` and
`fg_stroke_mono_roman.c` in this directory are imported from
**freeglut 3.4.0** (the files of the same names under `src/` in that
release). Together with the small type-definition header
`fg_font_internal.h` (the font structures copied from freeglut's
`src/fg_internal.h`) they provide the bitmap and stroke font entry
points — `glutBitmapCharacter()` / `glutBitmapWidth()` /
`glutBitmapLength()` and `glutStrokeCharacter()` /
`glutStrokeWidth()` / `glutStrokeLength()`, plus the
`glutBitmapHeight()` / `glutStrokeHeight()` helpers — for the EGL
offscreen shim. The SGI Advanced samples use them (multilight draws
bitmap labels; occlude draws stroke text).

* The three data files (`fg_font_data.c`, `fg_stroke_roman.c`,
  `fg_stroke_mono_roman.c`) carry the font glyph data **unmodified**;
  only their includes were replaced and a shim modification note was
  added at the top of each file. As recorded in `fg_font_data.c`
  itself, the bitmap font data originates from the XFree86 Project /
  OpenGLUT lineage and the Times Roman stroke data from the SDL
  project; the original notices are kept verbatim in the files.
* `fg_font.c` carries only the shim-side modifications listed in the
  "Shim modification note" at the top of that file: the freeglut
  includes and calling-convention markers were replaced, freeglut's
  fatal-error guards were replaced by local macros with the same
  semantics minus the initialisation check (the shim has no
  initialisation state), its warning helper became a plain
  `fprintf(stderr, ...)`, and one rendering block that freeglut
  itself compiles out (stroke-font line joins, disabled by default
  upstream) is kept compiled out. No rendering code was altered.

The fonts are freeglut code under the same license as the teapot
above (Copyright (c) 1999-2000 Pawel W. Olszta; the full license
text is reproduced in the teapot section and in each imported
file).

## Everything else in this directory

`glut_shim.c` and `include/GL/glut.h` are original to the
redbook-glut-cmake project and are not freeglut code. (The
dodecahedron vertex/face tables inside `glut_shim.c` are taken
from freeglut 3.4.0's `fg_geometry.c`, as noted in the comment at
that table; freeglut's license above covers them.)
