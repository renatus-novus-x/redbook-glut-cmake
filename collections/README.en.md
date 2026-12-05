# collections — SGI Advanced samples

English | [日本語](README.md)

CMake scaffolding to build the demo programs from SGI's course
"Programming with OpenGL: Advanced Graphics Programming
Techniques" (SIGGRAPH '96 / '97 / '99). This is the companion
collection to the Red Book samples at the repository root; see the
[root README](../README.en.md) for the overall picture.

## What is (and is not) in this collection

This collection contains **only the scaffolding**: `CMakeLists.txt`,
the fetch logic, a correspondence table (`manifest.tsv`) per
collection, and small patches under `patches/`.
The sample sources themselves are **not** stored here. At configure
time CMake downloads them from the GLUT 3.7 distribution, verifies a
pinned SHA-256, and applies the patches. See
[sources.lock](sources.lock) for the exact origins.

- GLUT 3.7 distribution: `glut-3.7.tar.gz`, 3,151,216 bytes,
  SHA-256 `7dc4b890a42689bf4ef7d53af0f87c1597574a1bba139a9bc3c82602c6ca09cf`
  - <https://www.opengl.org/resources/libraries/glut/glut-3.7.tar.gz>
- The image data some samples read at run time is fetched
  separately from Debian's `glut-data` package (not needed to
  build).

## Layout

| Directory | Contents |
|---|---|
| `advanced97/` | Correspondence to the SIGGRAPH '97 course demo list. The entities are `progs/advanced` ('96) and `progs/advanced97` ('97) in the GLUT 3.7 distribution. |
| `advanced99/` | Correspondence to the SIGGRAPH '99 course demo list. No separate 1999 source archive exists, so each listed demo is mapped to its entity in the GLUT 3.7 distribution. |

There are 92 programs in total (`progs/advanced` 42 +
`progs/advanced97` 50), with target names `adv_<name>` /
`adv97_<name>`. The course-list correspondence is in each
collection's `manifest.tsv`.

## Build

This is a standalone CMake project (it does not affect the Red
Book project at the root). GLUT follows the same policy as the
root project: the Apple GLUT framework on macOS, freeglut
elsewhere.

```sh
cmake -S collections -B build-advanced
cmake --build build-advanced -j
```

## NetBSD/x68k: EGL shim variants

`<target>_egl` variants against the same EGL shim
([../egl-shim/](../egl-shim/)) as the Red Book samples can be
built too:

```sh
cmake -S collections -B build-advanced -DADVANCED_EGL_SHIM=ON
cmake --build build-advanced -j
```

**89 of the 92** programs build against the shim. The three
exceptions are the two `zcomposite` programs (their whole picture
is drawn into a GLUT overlay plane) and `videoresize` (its subject
is the SGI video-resize panel itself, which has no offscreen
meaning).

## Verification results and images

- Field verification on NetBSD/x68k:
  [docs/netbsd-egl.md](docs/netbsd-egl.md) — 53 of the 89
  shim-buildable programs have records so far (50 passes, plus 3
  record-only entries where exiting exactly like the hosts is the
  expected result). Verification is ongoing. The rendered images
  are in
  [docs/screenshots/netbsd-egl/](docs/screenshots/netbsd-egl/).
- Host (Ubuntu / Windows / macOS) capture and build tallies:
  [docs/host-screenshots-report.md](docs/host-screenshots-report.md)
  (in Japanese). Captures are in
  [docs/screenshots/ubuntu/](docs/screenshots/ubuntu/) (67 images)
  and
  [docs/screenshots/windows/](docs/screenshots/windows/) (86
  images). On macOS all 92 programs build; capturing is waiting on
  a one-time screen-recording permission grant on the Mac itself.
