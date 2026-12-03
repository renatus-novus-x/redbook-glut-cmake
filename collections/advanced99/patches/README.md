# Patch attribution for the advanced99 collection

The downloadable entity for the Advanced course samples is a single
archive, the GLUT 3.7 distribution (see ../sources.lock), which
contains two demo directories:

- `progs/advanced97/` -- the SIGGRAPH '97 course demos. Patches for
  these files live in `../advanced97/patches/`.
- `progs/advanced/` -- the SIGGRAPH '96 course demos. Most of them are
  carried verbatim into the 1997 and 1999 course demo lists (the 1999
  list in `../advanced99/manifest.tsv` is a superset of the 1997 list
  for this set: shadowmap, shadowvol, projshadow, softshadow,
  motionblur, field, ...), so this collection tracks them, and patches
  for these files live here in `advanced99/patches/`.

Patch file paths are relative to the `progs/` root
(`a/advanced/...`, `a/advanced97/...`); cmake/FetchAdvanced.cmake
applies both collections' patch sets in one pass over the copied tree.
