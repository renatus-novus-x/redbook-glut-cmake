# Build & screenshot report — 2026-12-02

English | [日本語](build-report.ja.md)

All 56 samples from the official Red Book (OpenGL Programming Guide 1.1)
archive. Sources are fetched at configure time (SHA-256 verified) and
patched with `patches/`; see README for the scaffolding design.

## Summary

| OS | Toolchain | GLUT | Build | Warnings | Screenshots |
|---|---|---|---|---|---|
| Ubuntu (Muse VM) | gcc 13.3, CMake 3.28, persistent freeglut prefix (`~/workspace/tools/freeglut`) | freeglut 3.4 (prefix) | **56 / 56** | 0 (after patches) | 47 ok / 3 blank / 6 no process |
| Windows 10 (DESKTOP-KC4KPMK) | MSVC 19.44 (VS 2022), CMake 3.24, vcpkg toolchain | freeglut 3.4.0 (vcpkg, already installed) | **56 / 56** | 5 × C4005 macro redefinition (upstream `near`/`far`/`NUMCOLORS` defines, harmless) | 52 ok / 3 blank / 1 no window |
| macOS 14.8.7 (Intel Mac mini) | Apple Clang, CMake 4.5.1 (Homebrew Cellar) | Apple GLUT framework | **56 / 56** | 7 × `-Wparentheses` (`^` vs `==` in the upstream checkerboard code, harmless) | 0 / 56 — blocked, see below |

## Patch findings (what actually broke, per OS)

1. `0001` GLUT include: all files include `<GL/glut.h>`; macOS needs
   `<GLUT/glut.h>`. Patched to an `#ifdef __APPLE__` branch in all 56.
2. `0002` GLU callbacks (found on Ubuntu, then refined twice):
   `tess`, `tesswind`, `surface`, `trim`, `quadric` pass typed function
   pointers to `gluTessCallback` / `gluNurbsCallback` /
   `gluQuadricCallback` — 16 incompatible-pointer warnings with Mesa GLU.
   First fix cast to `_GLUfuncptr`, which turned out to exist **only** in
   Mesa GLU headers: Apple GLU failed with "use of undeclared identifier
   '_GLUfuncptr'" (55/56 built), and the Windows SDK GLU failed the same
   way (51/56 built, error C2065). Final fix: the patch defines a
   project-local typedef `RBGLUfuncptr` (`void (CALLBACK *)(void)` on
   Windows, `void (*)(void)` elsewhere) in those 5 files and casts to it.
   After this, all three OSes build all 56.
3. `0003` `varray` calls `exit()` without `<stdlib.h>` — an error with
   modern Clang (macOS). One-line include added.
4. `0004` `tess` heap-buffer-overflow in `combineCallback` (upstream
   bug, crashes on macOS at runtime) — see the dedicated section
   below.

Anticipated problems that did **not** exist in this distribution
(verified by scanning all 56 sources): no `aux` dependency, no `M_PI`
(the book's code already substitutes its own constant), no `near`/`far`
identifier clash (already ifdef'd upstream), no data-file reads.

Build-system note: plain `git apply` cannot apply the patches from
inside the build tree (git prefixes paths relative to the repo root
when the build dir is inside the clone), so `cmake/FetchRedBook.cmake`
prefers the `patch` program and falls back to `git apply` with a stub
`GIT_DIR`/`GIT_WORK_TREE`. Also, CMake's extraction flattens the zip's
single top-level `redbook/` directory; the fetch module accepts both
layouts.

## Update 2026-12-02 (later): `tess` crash on macOS — root cause and fix

The macOS screenshot run had in fact launched every sample, and one of
them crashed: the user supplied the macOS crash report for `tess`
(2026-12-02 06:46, SIGABRT). Stack: `tess` `init` →
`gluTessEndPolygon` → `__gl_computeInterior` → `WalkDirtyRegions` →
`CheckForIntersect` → `__gl_meshSplice` (all in Apple's
`libGLU.dylib`) → `nanov2_malloc` →
`nanov2_guard_corruption_detected` → `abort`. In other words the heap
corruption was *detected* inside Apple GLU, during a malloc made by
the tessellator.

Investigation and isolation:

- Reproduced on the Mac (LaunchAgent in the GUI session, same method
  as the screenshot run): the 0001–0003 patched build exits with
  rc=134 (SIGABRT) and produces a new crash report with the identical
  stack (`tess-2026-12-02-074903.ips`).
- Patch 0002 is **not** the cause: a Mac binary built from the
  upstream `tess.c` with patch 0001 only (original un-cast callback
  arguments, no `RBGLUfuncptr`) crashes the same way
  (`tess_orig-2026-12-02-075012.ips`). The callback signatures in
  `tess.c` also match the GLU specification (in particular
  `GLU_TESS_COMBINE`: `void (GLdouble coords[3], GLdouble
  *vertex_data[4], GLfloat weight[4], GLdouble **dataOut)`).
- Root cause is an **upstream bug in `tess.c`'s `combineCallback`**:
  the star's vertices carry 6 doubles (xyz + rgb) and the callback
  allocates `malloc(6 * sizeof(GLdouble))`, but its interpolation
  loop runs `for (i = 3; i < 7; i++)`, writing `vertex[6]` one
  element (8 bytes) past the allocation and reading
  `vertex_data[*][6]` out of bounds. AddressSanitizer on Ubuntu
  reports exactly this — heap-buffer-overflow, WRITE of size 8 in
  `combineCallback`, 0 bytes after the 48-byte region — for **both**
  the unpatched upstream source and the 0001–0003 patched source,
  via the same `gluTessEndPolygon` call path as the macOS crash.
  glibc and the Windows CRT tolerate the overwrite (chunk slack),
  which is why Ubuntu/Windows rendered `tess` fine; the macOS
  allocator's guard detects it, and the next malloc happens to be
  inside Apple GLU, which is why the crash *looks* like a libGLU bug.
- Fix: new patch `0004-tess-combine-heap-overflow.patch` changes the
  loop bound to `i < 6` (only the three colour components that
  actually exist are interpolated).
- Other GLU tessellation/NURBS/quadric samples do not have this bug
  (`tesswind`'s combine allocates and writes only 3 components;
  `surface`/`trim`/`quadric` register only an error callback) and
  none of them crashed on macOS before or after the fix.
- Re-verified after the fix, all three OSes:
  - Ubuntu: fresh build 56/56; ASan build of the fixed `tess` runs
    clean and stays in the main loop; `tess`, `tesswind`, `surface`,
    `trim`, `quadric` all stay alive under Xvfb.
  - Windows: full rebuild 56/56 (BUILD_RC=0); screenshot sweep
    re-run — `tess`, `tesswind`, `surface`, `trim`, `quadric` all
    captured with content (PrintWindow ok).
  - macOS: full rebuild 56/56 with all four patches; `tess` now
    **stays alive** (previously rc=134), as do `tesswind`,
    `surface`, `trim`, `quadric`; no new crash reports.

## Runtime check (Ubuntu VM, Xvfb :98, Mesa llvmpipe)

50 of 56 stayed in the GLUT main loop for 3 s. Exceptions:

- `aaindex`, `fogindex` — exit at startup: freeglut reports
  "FBConfig with necessary capabilities not found" (color-index visual
  not provided by llvmpipe).
- `accanti`, `accpersp`, `dof` — same error (no accumulation-buffer
  visual under llvmpipe). All three run fine on Windows (see its
  contact sheet).
- `texprox` — exits 0 by design after printing its texture-proxy test
  result to stdout; it has no real window content on any OS.

## Screenshots

Method: Ubuntu — Xvfb :98 + ffmpeg x11grab, auto-cropped
(`scripts/screenshot-vm.py`). Windows — scheduled task in the
interactive session, window-only capture via PrintWindow
(`scripts/screenshot-windows.ps1`). macOS — LaunchAgent in the GUI
session (`scripts/screenshot-macos.sh`).

- Ubuntu: `docs/screenshots/ubuntu/` (47) +
  `docs/screenshots/ubuntu-contact-sheet.png`
- Windows: `docs/screenshots/windows/` (52) +
  `docs/screenshots/windows-contact-sheet.png`
- Blank on **both** Ubuntu and Windows (so it is the samples' nature,
  not an environment fault): `feedback` (feedback-mode demo; its real
  output is the token list on stdout), `stencil` (initial frame renders
  black in this setup), `unproject` (draws only after a mouse click,
  by design).
- macOS: **blocked by the Screen Recording permission (TCC)**.
  Evidence: full-screen captures taken from the GUI-session LaunchAgent
  show the desktop wallpaper and the sample's menu bar (the app is
  frontmost), but never its window; window-ID capture
  (`screencapture -l`) fails with "could not create image from window".
  The windows themselves exist — CoreGraphics lists e.g. `hello` at
  (100, 72), 250×250. Granting the permission requires the user at the
  Mac (System Settings → Privacy & Security → Screen Recording), and
  it is tied to the capturing binary's signature. The Mac screenshot
  set is therefore left as a follow-up needing one user action at the
  Mac; the Ubuntu/Windows sets cover the visual verification.

## Per-sample table

Build = ✓ on all three OSes for every sample. Screenshot status:
ok = initial frame captured with content; blank = window captured but
initial frame black (see notes); no-process / no-window = program had
already exited or presented no capturable window; blocked-tcc = macOS
permission issue above.

| Sample | Ubuntu build | Ubuntu shot | Windows build | Windows shot | macOS build | macOS shot |
|---|:---:|---|:---:|---|:---:|---|
| aaindex | ✓ | no-process | ✓ | ok | ✓ | blocked-tcc |
| aapoly | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| aargb | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| accanti | ✓ | no-process | ✓ | ok | ✓ | blocked-tcc |
| accpersp | ✓ | no-process | ✓ | ok | ✓ | blocked-tcc |
| alpha | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| alpha3D | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| bezcurve | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| bezmesh | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| bezsurf | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| checker | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| clip | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| colormat | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| cube | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| dof | ✓ | no-process | ✓ | ok | ✓ | blocked-tcc |
| double | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| drawf | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| feedback | ✓ | blank | ✓ | blank | ✓ | blocked-tcc |
| fog | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| fogindex | ✓ | no-process | ✓ | ok | ✓ | blocked-tcc |
| font | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| hello | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| image | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| light | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| lines | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| list | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| material | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| mipmap | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| model | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| movelight | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| pickdepth | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| picksquare | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| planet | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| polyoff | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| polys | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| quadric | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| robot | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| scene | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| select | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| smooth | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| stencil | ✓ | blank | ✓ | blank | ✓ | blocked-tcc |
| stroke | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| surface | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| teapots | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| tess | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| tesswind | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| texbind | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| texgen | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| texprox | ✓ | no-process | ✓ | no-window | ✓ | blocked-tcc |
| texsub | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| texturesurf | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| torus | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| trim | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| unproject | ✓ | blank | ✓ | blank | ✓ | blocked-tcc |
| varray | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |
| wrap | ✓ | ok | ✓ | ok | ✓ | blocked-tcc |

## Remaining work

- macOS screenshots: needs the Screen Recording permission granted at
  the Mac, then re-run `scripts/screenshot-macos.sh` via the LaunchAgent.
- CI: the repository was published as
  <https://github.com/renatus-novus-x/redbook-glut-cmake> and all
  three GitHub Actions workflows (ubuntu / macos / windows) passed
  on the initial push (2026-12-02).
- Next stage (separate chat): pick light samples (★ in
  `docs/samples.md`) and try them on NetBSD/x68k with Mesa.
