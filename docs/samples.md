# Sample list (56 programs)

English | [日本語](samples.ja.md)

Classified by scanning the upstream sources (feature macros / GLU entry points used).
★ = NetBSD/x68k candidate: basic fixed-function drawing only — no accumulation buffer,
texture, stencil, tessellation, NURBS or picking — and small enough for Mesa software
rendering on a 68030-class machine to be worth trying first.

NetBSD candidates: 30 of 56.

| Sample | Lines | Category | Interaction | NetBSD candidate |
|---|---:|---|---|:---:|
| aaindex | 153 | Color index (GLUT_INDEX) | keyboard |  |
| aapoly | 172 | Basic | keyboard | ★ |
| aargb | 149 | Basic | keyboard | ★ |
| accanti | 179 | Accumulation buffer | keyboard |  |
| accpersp | 245 | Accumulation buffer | keyboard |  |
| alpha | 143 | Basic | keyboard | ★ |
| alpha3D | 175 | Basic | idle animation, keyboard | ★ |
| bezcurve | 114 | NURBS / Evaluators | keyboard |  |
| bezmesh | 143 | NURBS / Evaluators | keyboard |  |
| bezsurf | 128 | NURBS / Evaluators | keyboard |  |
| checker | 160 | Texture | keyboard |  |
| clip | 108 | Basic | keyboard | ★ |
| colormat | 152 | Basic | keyboard, mouse | ★ |
| cube | 97 | Basic | keyboard | ★ |
| dof | 261 | Accumulation buffer | keyboard |  |
| double | 120 | Basic | idle animation, mouse | ★ |
| drawf | 103 | Basic | keyboard | ★ |
| feedback | 171 | Picking / Feedback | keyboard |  |
| fog | 173 | Fog | keyboard |  |
| fogindex | 141 | Fog | keyboard |  |
| font | 167 | Basic | keyboard | ★ |
| hello | 96 | Basic | — | ★ |
| image | 159 | Basic | keyboard | ★ |
| light | 113 | Basic | keyboard | ★ |
| lines | 138 | Basic | keyboard | ★ |
| list | 125 | Basic | keyboard | ★ |
| material | 299 | Basic | keyboard | ★ |
| mipmap | 195 | Texture | keyboard |  |
| model | 126 | Basic | keyboard | ★ |
| movelight | 147 | Basic | keyboard, mouse | ★ |
| pickdepth | 199 | Picking / Feedback | keyboard, mouse |  |
| picksquare | 197 | Picking / Feedback | keyboard, mouse |  |
| planet | 123 | Basic | keyboard | ★ |
| polyoff | 239 | Basic | keyboard, mouse | ★ |
| polys | 135 | Basic | keyboard | ★ |
| quadric | 188 | Basic | keyboard | ★ |
| robot | 132 | Basic | keyboard | ★ |
| scene | 136 | Basic | keyboard | ★ |
| select | 222 | Picking / Feedback | keyboard |  |
| smooth | 106 | Basic | keyboard | ★ |
| stencil | 177 | Stencil | keyboard |  |
| stroke | 190 | Basic | keyboard | ★ |
| surface | 193 | NURBS / Evaluators | keyboard |  |
| teapots | 206 | Basic | keyboard | ★ |
| tess | 229 | Tessellation (GLU) | keyboard |  |
| tesswind | 277 | Tessellation (GLU) | keyboard |  |
| texbind | 172 | Texture | keyboard |  |
| texgen | 207 | Texture | keyboard |  |
| texprox | 110 | Texture | — |  |
| texsub | 187 | Texture | keyboard |  |
| texturesurf | 151 | Texture | keyboard |  |
| torus | 149 | Basic | keyboard | ★ |
| trim | 185 | NURBS / Evaluators | keyboard |  |
| unproject | 126 | Basic | keyboard, mouse | ★ |
| varray | 193 | Basic | keyboard, mouse | ★ |
| wrap | 180 | Texture | keyboard |  |

Notes:
- `aaindex` and `fogindex` use color-index mode, which many modern GLUT/Mesa setups
  support only poorly; they are not marked as candidates.
- Accumulation-buffer samples (`accanti`, `accpersp`, `dof`) also need `jitter.h`,
  which is fetched together with the samples.
- No sample reads a data file, uses the old `aux` library, or depends on `M_PI`.
