# redbook-glut-cmake

English | [日本語](README.md)

CMake scaffolding to build the GLUT sample programs from the
*OpenGL Programming Guide* (the "Red Book", Version 1.1) on
Windows, macOS and Ubuntu — and, as the final goal, to try the lighter
samples on NetBSD/x68k with Mesa software rendering.

## What is (and is not) in this repository

This repository contains **only the scaffolding**: `CMakeLists.txt`,
the fetch logic, and small patches under `patches/`.
The sample sources themselves are **not** stored here. At configure
time CMake downloads them from the official archive, verifies a
pinned SHA-256, and applies the patches.

- Upstream: SGI's official sample archive for the OpenGL 1.1
  Programming Guide (1997), 56 C programs plus `jitter.h`
  - <https://www.opengl.org/archives/resources/code/samples/redbook/>
  - Archive: `redbook.zip`, 2,649,715 bytes,
    SHA-256 `67823eb26d10ff3d0a8cea0e0bdbc463e0acaf310a6c56e5b89c0967045c1174`

## GLUT implementation per platform

| Platform | GLUT |
|---|---|
| macOS | Apple GLUT framework |
| Windows | freeglut (via vcpkg) |
| Ubuntu | freeglut (`freeglut3-dev`) |
| NetBSD | freeglut (pkgsrc `graphics/freeglut`, planned) |

## Patches

| Patch | What it does |
|---|---|
| `0001-glut-include-apple-compat.patch` | All 56 files: include `<GLUT/glut.h>` on Apple platforms, `<GL/glut.h>` elsewhere. |
| `0002-glu-callback-function-pointer-cast.patch` | `tess`, `tesswind`, `surface`, `trim`, `quadric`: cast callbacks passed to a project-local `RBGLUfuncptr` typedef (Mesa GLU's `_GLUfuncptr` is not provided by the Apple or Windows SDK GLU headers) — cast callbacks passed to `gluTessCallback` / `gluNurbsCallback` / `gluQuadricCallback` (including `glVertex3dv`) to `_GLUfuncptr`. Silences incompatible-pointer warnings and is required by stricter compilers. |

| `0003-varray-include-stdlib.patch` | `varray`: add the missing `#include <stdlib.h>` for its `exit()` call. Modern Clang (macOS) rejects the implicit declaration. |

Nothing else needs patching: this distribution already replaces
`M_PI` with its own constant, avoids `near`/`far` as identifiers, has
no `aux` dependency and reads no data files.

## Build

Ubuntu:

```sh
sudo apt install freeglut3-dev libglu1-mesa-dev libgl1-mesa-dev
cmake -S . -B build
cmake --build build -j
```

macOS (Apple GLUT, nothing to install):

```sh
cmake -S . -B build
cmake --build build -j
```

Windows (freeglut from vcpkg):

```powershell
vcpkg install freeglut:x64-windows
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_INSTALLATION_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
```

Build a subset only:

```sh
cmake -S . -B build -DREDBOOK_SAMPLES_FILTER="hello;lines;cube;planet"
```

## NetBSD/x68k: EGL offscreen rendering (verified)

The windowed path is blocked on NetBSD/x68k: the `X68k` X server has
no GLX extension, so no GLUT implementation can open a window there.
Instead, the lighter samples are rendered **offscreen through EGL**
(surfaceless platform + pbuffer) using a minimal GLUT shim
([egl-shim/](egl-shim/), design in
[docs/egl-shim.md](docs/egl-shim.md)) that runs one frame and writes
it out as an image. The sample sources are used unchanged.

Verified on an ix68k guest (68030, Mesa 21.3.7 softpipe, ≈288 MB
swap): the first batch — `hello`, `lines`, `smooth`, `cube`,
`planet` — all render correctly, `cube` pixel-identical to the
Ubuntu reference. Details, timings and cautions (notably: context
creation resets pix68k, so pix68k is a build host only) are in
[docs/netbsd-egl.md](docs/netbsd-egl.md).

## SGI Advanced collection

The 92 demos from SGI's advanced course "Programming with
OpenGL: Advanced Graphics Programming Techniques" are also
scaffolded as a companion collection under
[collections/](collections/). Their NetBSD/x68k EGL offscreen
verification is in progress, with results in
[collections/docs/netbsd-egl.md](collections/docs/netbsd-egl.md).
See [collections/README.en.md](collections/README.en.md) for
details.

## Sample list

See [docs/samples.md](docs/samples.md) for all 56 samples with a
feature classification and the ones marked as NetBSD/x68k candidates.
The VM (Ubuntu) verification result is in
[docs/build-report.md](docs/build-report.md).
