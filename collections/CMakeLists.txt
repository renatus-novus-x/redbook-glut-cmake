cmake_minimum_required(VERSION 3.20)
project(redbook-advanced-collections C)

# ---------------------------------------------------------------------------
# SGI "Programming with OpenGL: Advanced Graphics Programming Techniques"
# course samples (SIGGRAPH '96/'97 demo sets, tracked as the advanced97
# and advanced99 collections -- see the manifest.tsv in each collection
# directory for the course-list correspondence).
#
# Standalone project: configure this directory on its own, e.g.
#   cmake -S collections -B build-advanced
# It does not affect the repository root project (Red Book samples).
#
# The sample sources themselves are NOT stored in this repository. They
# ship inside the GLUT 3.7 distribution and are downloaded at configure
# time (see cmake/FetchAdvanced.cmake and sources.lock), verified
# against pinned SHA-256 hashes, and patched with the diffs in
# advanced97/patches/ and advanced99/patches/.
#
# GLUT implementation (same policy as the root project):
#   macOS            -> Apple GLUT framework
#   Windows / Ubuntu / NetBSD -> freeglut
#
# Targets: adv_<name> for progs/advanced, adv97_<name> for
# progs/advanced97. Support modules (texture.c, sphere.c, ...) are
# compiled into the programs that use them, per the upstream Imakefiles.
# ---------------------------------------------------------------------------

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/FetchAdvanced.cmake)

# Several samples call EXT entry points directly (glBlendEquationEXT,
# glHistogramEXT, glCopyTexImage2DEXT, ...). Those are exported by the
# legacy libGL but not by the GLVND libOpenGL, so prefer LEGACY here
# (the root Red Book project does not need this).
set(OpenGL_GL_PREFERENCE LEGACY)
find_package(OpenGL REQUIRED)

if(APPLE)
  find_library(GLUT_FRAMEWORK NAMES GLUT REQUIRED)
  add_compile_definitions(GL_SILENCE_DEPRECATION)
  set(ADV_GLUT_LIBS ${GLUT_FRAMEWORK})
else()
  find_package(GLUT QUIET)
  if(TARGET GLUT::GLUT)
    set(ADV_GLUT_LIBS GLUT::GLUT)
  else()
    find_package(freeglut CONFIG QUIET)
    if(TARGET freeglut)
      set(ADV_GLUT_LIBS freeglut)
    elseif(TARGET freeglut::freeglut)
      set(ADV_GLUT_LIBS freeglut::freeglut)
    else()
      find_library(GLUT_LIBRARY NAMES glut freeglut REQUIRED)
      find_path(GLUT_INCLUDE_DIR NAMES GL/glut.h REQUIRED)
      set(ADV_GLUT_LIBS ${GLUT_LIBRARY})
      set(ADV_GLUT_INCLUDE ${GLUT_INCLUDE_DIR})
    endif()
  endif()
endif()

set(ADV_GL_LIBS OpenGL::GL)
if(TARGET OpenGL::GLU)
  list(APPEND ADV_GL_LIBS OpenGL::GLU)
elseif(NOT APPLE)
  find_library(GLU_LIBRARY NAMES GLU REQUIRED)
  list(APPEND ADV_GL_LIBS ${GLU_LIBRARY})
endif()

if(MSVC)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()


# Program tables: name -> support modules it links (from the upstream
# Imakefiles). adv97/accumaa is not in the upstream program lists but
# builds as-is, so it is included.

# --- progs/advanced ------------------------------------------------------
add_executable(adv_accumaa ${ADVANCED_PATCHED_DIR}/advanced/accumaa.c)
target_include_directories(adv_accumaa PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_accumaa PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_af_depthcue ${ADVANCED_PATCHED_DIR}/advanced/af_depthcue.c ${ADVANCED_PATCHED_DIR}/advanced/addfog.c)
target_include_directories(adv_af_depthcue PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_af_depthcue PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_af_teapots ${ADVANCED_PATCHED_DIR}/advanced/af_teapots.c ${ADVANCED_PATCHED_DIR}/advanced/addfog.c)
target_include_directories(adv_af_teapots PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_af_teapots PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_boundary ${ADVANCED_PATCHED_DIR}/advanced/boundary.c)
target_include_directories(adv_boundary PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_boundary PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_comp ${ADVANCED_PATCHED_DIR}/advanced/comp.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
target_include_directories(adv_comp PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_comp PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_convolve ${ADVANCED_PATCHED_DIR}/advanced/convolve.c)
target_include_directories(adv_convolve PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_convolve PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_csg ${ADVANCED_PATCHED_DIR}/advanced/csg.c)
target_include_directories(adv_csg PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_csg PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_decal ${ADVANCED_PATCHED_DIR}/advanced/decal.c)
target_include_directories(adv_decal PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_decal PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_dissolve ${ADVANCED_PATCHED_DIR}/advanced/dissolve.c)
target_include_directories(adv_dissolve PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_dissolve PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_envmap ${ADVANCED_PATCHED_DIR}/advanced/envmap.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
target_include_directories(adv_envmap PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_envmap PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_envphong ${ADVANCED_PATCHED_DIR}/advanced/envphong.c)
target_include_directories(adv_envphong PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_envphong PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_field ${ADVANCED_PATCHED_DIR}/advanced/field.c)
target_include_directories(adv_field PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_field PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_genmipmap ${ADVANCED_PATCHED_DIR}/advanced/genmipmap.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
target_include_directories(adv_genmipmap PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_genmipmap PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_haloed ${ADVANCED_PATCHED_DIR}/advanced/haloed.c)
target_include_directories(adv_haloed PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_haloed PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_hello2rts ${ADVANCED_PATCHED_DIR}/advanced/hello2rts.c ${ADVANCED_PATCHED_DIR}/advanced/rts.c)
target_include_directories(adv_hello2rts PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_hello2rts PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_hiddenline ${ADVANCED_PATCHED_DIR}/advanced/hiddenline.c)
target_include_directories(adv_hiddenline PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_hiddenline PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_imgproc ${ADVANCED_PATCHED_DIR}/advanced/imgproc.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
target_include_directories(adv_imgproc PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_imgproc PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_mipmap_lines ${ADVANCED_PATCHED_DIR}/advanced/mipmap_lines.c ${ADVANCED_PATCHED_DIR}/advanced/izoom.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
target_include_directories(adv_mipmap_lines PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_mipmap_lines PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_motionblur ${ADVANCED_PATCHED_DIR}/advanced/motionblur.c)
target_include_directories(adv_motionblur PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_motionblur PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_multilight ${ADVANCED_PATCHED_DIR}/advanced/multilight.c)
target_include_directories(adv_multilight PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_multilight PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_occlude ${ADVANCED_PATCHED_DIR}/advanced/occlude.c)
target_include_directories(adv_occlude PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_occlude PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_pointburst ${ADVANCED_PATCHED_DIR}/advanced/pointburst.c)
target_include_directories(adv_pointburst PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_pointburst PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_projshadow ${ADVANCED_PATCHED_DIR}/advanced/projshadow.c)
target_include_directories(adv_projshadow PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_projshadow PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_projtex ${ADVANCED_PATCHED_DIR}/advanced/projtex.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
target_include_directories(adv_projtex PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_projtex PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_rasonly ${ADVANCED_PATCHED_DIR}/advanced/rasonly.c)
target_include_directories(adv_rasonly PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_rasonly PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_redblue_stereo ${ADVANCED_PATCHED_DIR}/advanced/redblue_stereo.c)
target_include_directories(adv_redblue_stereo PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_redblue_stereo PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_sgiflag ${ADVANCED_PATCHED_DIR}/advanced/sgiflag.c)
target_include_directories(adv_sgiflag PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_sgiflag PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_shadowfun ${ADVANCED_PATCHED_DIR}/advanced/shadowfun.c)
target_include_directories(adv_shadowfun PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_shadowfun PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_shadowmap ${ADVANCED_PATCHED_DIR}/advanced/shadowmap.c)
target_include_directories(adv_shadowmap PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_shadowmap PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_shadowvol ${ADVANCED_PATCHED_DIR}/advanced/shadowvol.c)
target_include_directories(adv_shadowvol PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_shadowvol PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_silhouette ${ADVANCED_PATCHED_DIR}/advanced/silhouette.c)
target_include_directories(adv_silhouette PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_silhouette PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_softshadow ${ADVANCED_PATCHED_DIR}/advanced/softshadow.c)
target_include_directories(adv_softshadow PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_softshadow PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_tess ${ADVANCED_PATCHED_DIR}/advanced/tess.c ${ADVANCED_PATCHED_DIR}/advanced/sphere.c)
target_include_directories(adv_tess PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_tess PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_textext ${ADVANCED_PATCHED_DIR}/advanced/textext.c ${ADVANCED_PATCHED_DIR}/advanced/textmap.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
target_include_directories(adv_textext PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_textext PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_textile ${ADVANCED_PATCHED_DIR}/advanced/textile.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
target_include_directories(adv_textile PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_textile PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_textrim ${ADVANCED_PATCHED_DIR}/advanced/textrim.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
target_include_directories(adv_textrim PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_textrim PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_texwinalign ${ADVANCED_PATCHED_DIR}/advanced/texwinalign.c)
target_include_directories(adv_texwinalign PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_texwinalign PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_tvertex ${ADVANCED_PATCHED_DIR}/advanced/tvertex.c)
target_include_directories(adv_tvertex PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_tvertex PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_videoresize ${ADVANCED_PATCHED_DIR}/advanced/videoresize.c ${ADVANCED_PATCHED_DIR}/advanced/sphere.c)
target_include_directories(adv_videoresize PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_videoresize PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_vox ${ADVANCED_PATCHED_DIR}/advanced/vox.c)
target_include_directories(adv_vox PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_vox PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_warp ${ADVANCED_PATCHED_DIR}/advanced/warp.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
target_include_directories(adv_warp PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_warp PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv_zcomposite ${ADVANCED_PATCHED_DIR}/advanced/zcomposite.c)
target_include_directories(adv_zcomposite PRIVATE ${ADVANCED_PATCHED_DIR}/advanced ${ADV_GLUT_INCLUDE})
target_link_libraries(adv_zcomposite PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
set(ADV_TARGETS
  adv_accumaa
  adv_af_depthcue
  adv_af_teapots
  adv_boundary
  adv_comp
  adv_convolve
  adv_csg
  adv_decal
  adv_dissolve
  adv_envmap
  adv_envphong
  adv_field
  adv_genmipmap
  adv_haloed
  adv_hello2rts
  adv_hiddenline
  adv_imgproc
  adv_mipmap_lines
  adv_motionblur
  adv_multilight
  adv_occlude
  adv_pointburst
  adv_projshadow
  adv_projtex
  adv_rasonly
  adv_redblue_stereo
  adv_sgiflag
  adv_shadowfun
  adv_shadowmap
  adv_shadowvol
  adv_silhouette
  adv_softshadow
  adv_tess
  adv_textext
  adv_textile
  adv_textrim
  adv_texwinalign
  adv_tvertex
  adv_videoresize
  adv_vox
  adv_warp
  adv_zcomposite
  adv97_accconvolve
  adv97_accumaa
  adv97_alphablend
  adv97_alphablendnosort
  adv97_billboard
  adv97_bubble
  adv97_bump
  adv97_chromakey
  adv97_chromakey_fancy
  adv97_cloud
  adv97_cloudl
  adv97_complexity
  adv97_csg
  adv97_decal
  adv97_dissolve
  adv97_explode
  adv97_fire
  adv97_genspheremap
  adv97_highlight
  adv97_interp
  adv97_lightmap
  adv97_lightp
  adv97_line
  adv97_multiaccumaa
  adv97_multialphablend
  adv97_multialphablendnosort
  adv97_multimirror
  adv97_multiscreendoor
  adv97_multispheremap
  adv97_noise
  adv97_nthsurfdemo
  adv97_paint
  adv97_projtex
  adv97_sbias
  adv97_screendoor
  adv97_smoke
  adv97_softshadow2
  adv97_spectral
  adv97_tess
  adv97_texgen
  adv97_texmovie
  adv97_texpage
  adv97_textile
  adv97_underwater
  adv97_usespheremap
  adv97_vapor
  adv97_volume
  adv97_warp
  adv97_water
  adv97_zcomposite)


# --- progs/advanced97 ----------------------------------------------------
add_executable(adv97_accconvolve ${ADVANCED_PATCHED_DIR}/advanced97/accconvolve.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_accconvolve PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_accconvolve PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_accumaa ${ADVANCED_PATCHED_DIR}/advanced97/accumaa.c)
target_include_directories(adv97_accumaa PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_accumaa PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_alphablend ${ADVANCED_PATCHED_DIR}/advanced97/alphablend.c)
target_include_directories(adv97_alphablend PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_alphablend PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_alphablendnosort ${ADVANCED_PATCHED_DIR}/advanced97/alphablendnosort.c)
target_include_directories(adv97_alphablendnosort PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_alphablendnosort PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_billboard ${ADVANCED_PATCHED_DIR}/advanced97/billboard.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_billboard PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_billboard PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_bubble ${ADVANCED_PATCHED_DIR}/advanced97/bubble.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_bubble PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_bubble PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_bump ${ADVANCED_PATCHED_DIR}/advanced97/bump.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_bump PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_bump PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_chromakey ${ADVANCED_PATCHED_DIR}/advanced97/chromakey.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_chromakey PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_chromakey PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_chromakey_fancy ${ADVANCED_PATCHED_DIR}/advanced97/chromakey_fancy.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_chromakey_fancy PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_chromakey_fancy PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_cloud ${ADVANCED_PATCHED_DIR}/advanced97/cloud.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_cloud PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_cloud PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_cloudl ${ADVANCED_PATCHED_DIR}/advanced97/cloudl.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_cloudl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_cloudl PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_complexity ${ADVANCED_PATCHED_DIR}/advanced97/complexity.c)
target_include_directories(adv97_complexity PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_complexity PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_csg ${ADVANCED_PATCHED_DIR}/advanced97/csg.c)
target_include_directories(adv97_csg PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_csg PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_decal ${ADVANCED_PATCHED_DIR}/advanced97/decal.c)
target_include_directories(adv97_decal PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_decal PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_dissolve ${ADVANCED_PATCHED_DIR}/advanced97/dissolve.c)
target_include_directories(adv97_dissolve PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_dissolve PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_explode ${ADVANCED_PATCHED_DIR}/advanced97/explode.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_explode PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_explode PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_fire ${ADVANCED_PATCHED_DIR}/advanced97/fire.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c ${ADVANCED_PATCHED_DIR}/advanced97/sm.c ${ADVANCED_PATCHED_DIR}/advanced97/d.c)
target_include_directories(adv97_fire PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_fire PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_genspheremap ${ADVANCED_PATCHED_DIR}/advanced97/genspheremap.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_genspheremap PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_genspheremap PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_highlight ${ADVANCED_PATCHED_DIR}/advanced97/highlight.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_highlight PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_highlight PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_interp ${ADVANCED_PATCHED_DIR}/advanced97/interp.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_interp PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_interp PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_lightmap ${ADVANCED_PATCHED_DIR}/advanced97/lightmap.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_lightmap PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_lightmap PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_lightp ${ADVANCED_PATCHED_DIR}/advanced97/lightp.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_lightp PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_lightp PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_line ${ADVANCED_PATCHED_DIR}/advanced97/line.c)
target_include_directories(adv97_line PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_line PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_multiaccumaa ${ADVANCED_PATCHED_DIR}/advanced97/multiaccumaa.c)
target_include_directories(adv97_multiaccumaa PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_multiaccumaa PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_multialphablend ${ADVANCED_PATCHED_DIR}/advanced97/multialphablend.c)
target_include_directories(adv97_multialphablend PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_multialphablend PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_multialphablendnosort ${ADVANCED_PATCHED_DIR}/advanced97/multialphablendnosort.c)
target_include_directories(adv97_multialphablendnosort PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_multialphablendnosort PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_multimirror ${ADVANCED_PATCHED_DIR}/advanced97/multimirror.c)
target_include_directories(adv97_multimirror PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_multimirror PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_multiscreendoor ${ADVANCED_PATCHED_DIR}/advanced97/multiscreendoor.c)
target_include_directories(adv97_multiscreendoor PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_multiscreendoor PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_multispheremap ${ADVANCED_PATCHED_DIR}/advanced97/multispheremap.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_multispheremap PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_multispheremap PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_noise ${ADVANCED_PATCHED_DIR}/advanced97/noise.c)
target_include_directories(adv97_noise PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_noise PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_nthsurfdemo ${ADVANCED_PATCHED_DIR}/advanced97/nthsurfdemo.c)
target_include_directories(adv97_nthsurfdemo PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_nthsurfdemo PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_paint ${ADVANCED_PATCHED_DIR}/advanced97/paint.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_paint PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_paint PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_projtex ${ADVANCED_PATCHED_DIR}/advanced97/projtex.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_projtex PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_projtex PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_sbias ${ADVANCED_PATCHED_DIR}/advanced97/sbias.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_sbias PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_sbias PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_screendoor ${ADVANCED_PATCHED_DIR}/advanced97/screendoor.c)
target_include_directories(adv97_screendoor PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_screendoor PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_smoke ${ADVANCED_PATCHED_DIR}/advanced97/smoke.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_smoke PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_smoke PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_softshadow2 ${ADVANCED_PATCHED_DIR}/advanced97/softshadow2.c)
target_include_directories(adv97_softshadow2 PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_softshadow2 PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_spectral ${ADVANCED_PATCHED_DIR}/advanced97/spectral.c)
target_include_directories(adv97_spectral PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_spectral PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_tess ${ADVANCED_PATCHED_DIR}/advanced97/tess.c ${ADVANCED_PATCHED_DIR}/advanced97/sphere.c)
target_include_directories(adv97_tess PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_tess PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_texgen ${ADVANCED_PATCHED_DIR}/advanced97/texgen.c)
target_include_directories(adv97_texgen PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_texgen PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_texmovie ${ADVANCED_PATCHED_DIR}/advanced97/texmovie.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_texmovie PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_texmovie PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_texpage ${ADVANCED_PATCHED_DIR}/advanced97/texpage.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_texpage PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_texpage PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_textile ${ADVANCED_PATCHED_DIR}/advanced97/textile.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_textile PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_textile PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_underwater ${ADVANCED_PATCHED_DIR}/advanced97/underwater.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_underwater PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_underwater PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_usespheremap ${ADVANCED_PATCHED_DIR}/advanced97/usespheremap.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_usespheremap PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_usespheremap PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_vapor ${ADVANCED_PATCHED_DIR}/advanced97/vapor.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_vapor PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_vapor PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_volume ${ADVANCED_PATCHED_DIR}/advanced97/volume.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_volume PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_volume PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_warp ${ADVANCED_PATCHED_DIR}/advanced97/warp.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_warp PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_warp PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_water ${ADVANCED_PATCHED_DIR}/advanced97/water.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
target_include_directories(adv97_water PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_water PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})
add_executable(adv97_zcomposite ${ADVANCED_PATCHED_DIR}/advanced97/zcomposite.c)
target_include_directories(adv97_zcomposite PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97 ${ADV_GLUT_INCLUDE})
target_link_libraries(adv97_zcomposite PRIVATE ${ADV_GL_LIBS} ${ADV_GLUT_LIBS})

if(UNIX)
  foreach(_tgt IN LISTS ADV_TARGETS)
    target_link_libraries(${_tgt} PRIVATE m)
  endforeach()
endif()


# --- EGL offscreen shim (optional) ---------------------------------------
# Builds <target>_egl variants against ../egl-shim (the same GLUT
# replacement the Red Book samples use for NetBSD/x68k). The list
# below was derived by comparing each program's GLUT calls (including
# its support modules) against egl-shim/include/GL/glut.h and then
# trial-building every program against the shim. 89 of the 92
# programs build; the three that do not are the two zcomposite
# programs (their picture is drawn into a GLUT overlay plane, which
# the shim deliberately does not fake) and videoresize (its subject
# is the SGI GLUT video-resize panel, which has no offscreen
# meaning). Each exclusion is also noted at its place in the list.
option(ADVANCED_EGL_SHIM
  "Also build *_egl targets against the EGL offscreen GLUT shim" OFF)

if(ADVANCED_EGL_SHIM)
  find_library(EGL_LIBRARY NAMES EGL REQUIRED)
  find_path(EGL_INCLUDE_DIR NAMES EGL/egl.h REQUIRED)
  add_library(advglut_shim STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/glut_shim.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/fg_teapot.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/fg_font.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/fg_font_data.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/fg_stroke_roman.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/fg_stroke_mono_roman.c)
  target_include_directories(advglut_shim PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include ${EGL_INCLUDE_DIR})
  target_link_libraries(advglut_shim PUBLIC ${EGL_LIBRARY} ${ADV_GL_LIBS})

  add_executable(adv_accumaa_egl ${ADVANCED_PATCHED_DIR}/advanced/accumaa.c)
  target_include_directories(adv_accumaa_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_accumaa_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_accumaa_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_af_depthcue_egl ${ADVANCED_PATCHED_DIR}/advanced/af_depthcue.c ${ADVANCED_PATCHED_DIR}/advanced/addfog.c)
  target_include_directories(adv_af_depthcue_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_af_depthcue_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_af_depthcue_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_af_teapots_egl ${ADVANCED_PATCHED_DIR}/advanced/af_teapots.c ${ADVANCED_PATCHED_DIR}/advanced/addfog.c)
  target_include_directories(adv_af_teapots_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_af_teapots_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_af_teapots_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_boundary_egl ${ADVANCED_PATCHED_DIR}/advanced/boundary.c)
  target_include_directories(adv_boundary_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_boundary_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_boundary_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_comp_egl ${ADVANCED_PATCHED_DIR}/advanced/comp.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
  target_include_directories(adv_comp_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_comp_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_comp_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_convolve_egl ${ADVANCED_PATCHED_DIR}/advanced/convolve.c)
  target_include_directories(adv_convolve_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_convolve_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_convolve_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_csg_egl ${ADVANCED_PATCHED_DIR}/advanced/csg.c)
  target_include_directories(adv_csg_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_csg_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_csg_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_decal_egl ${ADVANCED_PATCHED_DIR}/advanced/decal.c)
  target_include_directories(adv_decal_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_decal_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_decal_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_dissolve_egl ${ADVANCED_PATCHED_DIR}/advanced/dissolve.c)
  target_include_directories(adv_dissolve_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_dissolve_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_dissolve_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_envmap_egl ${ADVANCED_PATCHED_DIR}/advanced/envmap.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
  target_include_directories(adv_envmap_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_envmap_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_envmap_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_envphong_egl ${ADVANCED_PATCHED_DIR}/advanced/envphong.c)
  target_include_directories(adv_envphong_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_envphong_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_envphong_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_field_egl ${ADVANCED_PATCHED_DIR}/advanced/field.c)
  target_include_directories(adv_field_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_field_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_field_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_genmipmap_egl ${ADVANCED_PATCHED_DIR}/advanced/genmipmap.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
  target_include_directories(adv_genmipmap_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_genmipmap_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_genmipmap_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_haloed_egl ${ADVANCED_PATCHED_DIR}/advanced/haloed.c)
  target_include_directories(adv_haloed_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_haloed_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_haloed_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_hello2rts_egl ${ADVANCED_PATCHED_DIR}/advanced/hello2rts.c ${ADVANCED_PATCHED_DIR}/advanced/rts.c)
  target_include_directories(adv_hello2rts_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_hello2rts_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_hello2rts_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_hiddenline_egl ${ADVANCED_PATCHED_DIR}/advanced/hiddenline.c)
  target_include_directories(adv_hiddenline_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_hiddenline_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_hiddenline_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_imgproc_egl ${ADVANCED_PATCHED_DIR}/advanced/imgproc.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
  target_include_directories(adv_imgproc_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_imgproc_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_imgproc_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_mipmap_lines_egl ${ADVANCED_PATCHED_DIR}/advanced/mipmap_lines.c ${ADVANCED_PATCHED_DIR}/advanced/izoom.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
  target_include_directories(adv_mipmap_lines_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_mipmap_lines_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_mipmap_lines_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_motionblur_egl ${ADVANCED_PATCHED_DIR}/advanced/motionblur.c)
  target_include_directories(adv_motionblur_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_motionblur_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_motionblur_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_multilight_egl ${ADVANCED_PATCHED_DIR}/advanced/multilight.c)
  target_include_directories(adv_multilight_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_multilight_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_multilight_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_occlude_egl ${ADVANCED_PATCHED_DIR}/advanced/occlude.c)
  target_include_directories(adv_occlude_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_occlude_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_occlude_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_pointburst_egl ${ADVANCED_PATCHED_DIR}/advanced/pointburst.c)
  target_include_directories(adv_pointburst_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_pointburst_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_pointburst_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_projshadow_egl ${ADVANCED_PATCHED_DIR}/advanced/projshadow.c)
  target_include_directories(adv_projshadow_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_projshadow_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_projshadow_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_projtex_egl ${ADVANCED_PATCHED_DIR}/advanced/projtex.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
  target_include_directories(adv_projtex_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_projtex_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_projtex_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_rasonly_egl ${ADVANCED_PATCHED_DIR}/advanced/rasonly.c)
  target_include_directories(adv_rasonly_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_rasonly_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_rasonly_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_redblue_stereo_egl ${ADVANCED_PATCHED_DIR}/advanced/redblue_stereo.c)
  target_include_directories(adv_redblue_stereo_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_redblue_stereo_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_redblue_stereo_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_sgiflag_egl ${ADVANCED_PATCHED_DIR}/advanced/sgiflag.c)
  target_include_directories(adv_sgiflag_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_sgiflag_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_sgiflag_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_shadowfun_egl ${ADVANCED_PATCHED_DIR}/advanced/shadowfun.c)
  target_include_directories(adv_shadowfun_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_shadowfun_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_shadowfun_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_shadowmap_egl ${ADVANCED_PATCHED_DIR}/advanced/shadowmap.c)
  target_include_directories(adv_shadowmap_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_shadowmap_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_shadowmap_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_shadowvol_egl ${ADVANCED_PATCHED_DIR}/advanced/shadowvol.c)
  target_include_directories(adv_shadowvol_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_shadowvol_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_shadowvol_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_silhouette_egl ${ADVANCED_PATCHED_DIR}/advanced/silhouette.c)
  target_include_directories(adv_silhouette_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_silhouette_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_silhouette_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_softshadow_egl ${ADVANCED_PATCHED_DIR}/advanced/softshadow.c)
  target_include_directories(adv_softshadow_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_softshadow_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_softshadow_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_tess_egl ${ADVANCED_PATCHED_DIR}/advanced/tess.c ${ADVANCED_PATCHED_DIR}/advanced/sphere.c)
  target_include_directories(adv_tess_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_tess_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_tess_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_textext_egl ${ADVANCED_PATCHED_DIR}/advanced/textext.c ${ADVANCED_PATCHED_DIR}/advanced/textmap.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
  target_include_directories(adv_textext_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_textext_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_textext_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_textile_egl ${ADVANCED_PATCHED_DIR}/advanced/textile.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
  target_include_directories(adv_textile_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_textile_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_textile_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_textrim_egl ${ADVANCED_PATCHED_DIR}/advanced/textrim.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
  target_include_directories(adv_textrim_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_textrim_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_textrim_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_texwinalign_egl ${ADVANCED_PATCHED_DIR}/advanced/texwinalign.c)
  target_include_directories(adv_texwinalign_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_texwinalign_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_texwinalign_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_tvertex_egl ${ADVANCED_PATCHED_DIR}/advanced/tvertex.c)
  target_include_directories(adv_tvertex_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_tvertex_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_tvertex_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  # adv_videoresize_egl omitted: the program demonstrates the SGI GLUT
  # video-resize panel (glutSetupVideoResizing / glutVideoResize);
  # there is no video panel to resize offscreen.

  add_executable(adv_vox_egl ${ADVANCED_PATCHED_DIR}/advanced/vox.c)
  target_include_directories(adv_vox_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_vox_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_vox_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv_warp_egl ${ADVANCED_PATCHED_DIR}/advanced/warp.c ${ADVANCED_PATCHED_DIR}/advanced/texture.c)
  target_include_directories(adv_warp_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv_warp_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced)
  target_link_libraries(adv_warp_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  # adv_zcomposite_egl omitted: the program draws into a GLUT overlay
  # plane (glutEstablishOverlay / glutUseLayer); the shim has no
  # overlay planes and does not fake them.

  add_executable(adv97_accconvolve_egl ${ADVANCED_PATCHED_DIR}/advanced97/accconvolve.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_accconvolve_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_accconvolve_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_accconvolve_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_accumaa_egl ${ADVANCED_PATCHED_DIR}/advanced97/accumaa.c)
  target_include_directories(adv97_accumaa_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_accumaa_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_accumaa_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_alphablend_egl ${ADVANCED_PATCHED_DIR}/advanced97/alphablend.c)
  target_include_directories(adv97_alphablend_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_alphablend_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_alphablend_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_alphablendnosort_egl ${ADVANCED_PATCHED_DIR}/advanced97/alphablendnosort.c)
  target_include_directories(adv97_alphablendnosort_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_alphablendnosort_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_alphablendnosort_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_billboard_egl ${ADVANCED_PATCHED_DIR}/advanced97/billboard.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_billboard_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_billboard_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_billboard_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_bubble_egl ${ADVANCED_PATCHED_DIR}/advanced97/bubble.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_bubble_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_bubble_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_bubble_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_bump_egl ${ADVANCED_PATCHED_DIR}/advanced97/bump.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_bump_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_bump_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_bump_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_chromakey_egl ${ADVANCED_PATCHED_DIR}/advanced97/chromakey.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_chromakey_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_chromakey_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_chromakey_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_chromakey_fancy_egl ${ADVANCED_PATCHED_DIR}/advanced97/chromakey_fancy.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_chromakey_fancy_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_chromakey_fancy_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_chromakey_fancy_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_cloud_egl ${ADVANCED_PATCHED_DIR}/advanced97/cloud.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_cloud_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_cloud_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_cloud_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_cloudl_egl ${ADVANCED_PATCHED_DIR}/advanced97/cloudl.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_cloudl_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_cloudl_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_cloudl_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_complexity_egl ${ADVANCED_PATCHED_DIR}/advanced97/complexity.c)
  target_include_directories(adv97_complexity_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_complexity_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_complexity_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_csg_egl ${ADVANCED_PATCHED_DIR}/advanced97/csg.c)
  target_include_directories(adv97_csg_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_csg_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_csg_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_decal_egl ${ADVANCED_PATCHED_DIR}/advanced97/decal.c)
  target_include_directories(adv97_decal_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_decal_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_decal_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_dissolve_egl ${ADVANCED_PATCHED_DIR}/advanced97/dissolve.c)
  target_include_directories(adv97_dissolve_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_dissolve_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_dissolve_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_explode_egl ${ADVANCED_PATCHED_DIR}/advanced97/explode.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_explode_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_explode_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_explode_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_fire_egl ${ADVANCED_PATCHED_DIR}/advanced97/fire.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c ${ADVANCED_PATCHED_DIR}/advanced97/sm.c ${ADVANCED_PATCHED_DIR}/advanced97/d.c)
  target_include_directories(adv97_fire_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_fire_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_fire_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_genspheremap_egl ${ADVANCED_PATCHED_DIR}/advanced97/genspheremap.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_genspheremap_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_genspheremap_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_genspheremap_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_highlight_egl ${ADVANCED_PATCHED_DIR}/advanced97/highlight.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_highlight_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_highlight_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_highlight_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_interp_egl ${ADVANCED_PATCHED_DIR}/advanced97/interp.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_interp_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_interp_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_interp_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_lightmap_egl ${ADVANCED_PATCHED_DIR}/advanced97/lightmap.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_lightmap_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_lightmap_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_lightmap_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_lightp_egl ${ADVANCED_PATCHED_DIR}/advanced97/lightp.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_lightp_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_lightp_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_lightp_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_line_egl ${ADVANCED_PATCHED_DIR}/advanced97/line.c)
  target_include_directories(adv97_line_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_line_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_line_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_multiaccumaa_egl ${ADVANCED_PATCHED_DIR}/advanced97/multiaccumaa.c)
  target_include_directories(adv97_multiaccumaa_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_multiaccumaa_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_multiaccumaa_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_multialphablend_egl ${ADVANCED_PATCHED_DIR}/advanced97/multialphablend.c)
  target_include_directories(adv97_multialphablend_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_multialphablend_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_multialphablend_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_multialphablendnosort_egl ${ADVANCED_PATCHED_DIR}/advanced97/multialphablendnosort.c)
  target_include_directories(adv97_multialphablendnosort_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_multialphablendnosort_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_multialphablendnosort_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_multimirror_egl ${ADVANCED_PATCHED_DIR}/advanced97/multimirror.c)
  target_include_directories(adv97_multimirror_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_multimirror_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_multimirror_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_multiscreendoor_egl ${ADVANCED_PATCHED_DIR}/advanced97/multiscreendoor.c)
  target_include_directories(adv97_multiscreendoor_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_multiscreendoor_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_multiscreendoor_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_multispheremap_egl ${ADVANCED_PATCHED_DIR}/advanced97/multispheremap.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_multispheremap_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_multispheremap_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_multispheremap_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_noise_egl ${ADVANCED_PATCHED_DIR}/advanced97/noise.c)
  target_include_directories(adv97_noise_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_noise_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_noise_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_nthsurfdemo_egl ${ADVANCED_PATCHED_DIR}/advanced97/nthsurfdemo.c)
  target_include_directories(adv97_nthsurfdemo_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_nthsurfdemo_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_nthsurfdemo_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_paint_egl ${ADVANCED_PATCHED_DIR}/advanced97/paint.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_paint_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_paint_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_paint_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_projtex_egl ${ADVANCED_PATCHED_DIR}/advanced97/projtex.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_projtex_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_projtex_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_projtex_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_sbias_egl ${ADVANCED_PATCHED_DIR}/advanced97/sbias.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_sbias_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_sbias_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_sbias_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_screendoor_egl ${ADVANCED_PATCHED_DIR}/advanced97/screendoor.c)
  target_include_directories(adv97_screendoor_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_screendoor_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_screendoor_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_smoke_egl ${ADVANCED_PATCHED_DIR}/advanced97/smoke.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_smoke_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_smoke_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_smoke_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_softshadow2_egl ${ADVANCED_PATCHED_DIR}/advanced97/softshadow2.c)
  target_include_directories(adv97_softshadow2_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_softshadow2_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_softshadow2_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_spectral_egl ${ADVANCED_PATCHED_DIR}/advanced97/spectral.c)
  target_include_directories(adv97_spectral_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_spectral_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_spectral_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_tess_egl ${ADVANCED_PATCHED_DIR}/advanced97/tess.c ${ADVANCED_PATCHED_DIR}/advanced97/sphere.c)
  target_include_directories(adv97_tess_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_tess_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_tess_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_texgen_egl ${ADVANCED_PATCHED_DIR}/advanced97/texgen.c)
  target_include_directories(adv97_texgen_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_texgen_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_texgen_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_texmovie_egl ${ADVANCED_PATCHED_DIR}/advanced97/texmovie.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_texmovie_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_texmovie_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_texmovie_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_texpage_egl ${ADVANCED_PATCHED_DIR}/advanced97/texpage.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_texpage_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_texpage_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_texpage_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_textile_egl ${ADVANCED_PATCHED_DIR}/advanced97/textile.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_textile_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_textile_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_textile_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_underwater_egl ${ADVANCED_PATCHED_DIR}/advanced97/underwater.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_underwater_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_underwater_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_underwater_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_usespheremap_egl ${ADVANCED_PATCHED_DIR}/advanced97/usespheremap.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_usespheremap_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_usespheremap_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_usespheremap_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_vapor_egl ${ADVANCED_PATCHED_DIR}/advanced97/vapor.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_vapor_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_vapor_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_vapor_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_volume_egl ${ADVANCED_PATCHED_DIR}/advanced97/volume.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_volume_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_volume_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_volume_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_warp_egl ${ADVANCED_PATCHED_DIR}/advanced97/warp.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_warp_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_warp_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_warp_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  add_executable(adv97_water_egl ${ADVANCED_PATCHED_DIR}/advanced97/water.c ${ADVANCED_PATCHED_DIR}/advanced97/texture.c)
  target_include_directories(adv97_water_egl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../egl-shim/include)
  target_include_directories(adv97_water_egl PRIVATE ${ADVANCED_PATCHED_DIR}/advanced97)
  target_link_libraries(adv97_water_egl PRIVATE advglut_shim ${ADV_GL_LIBS})

  # adv97_zcomposite_egl omitted: the program draws into a GLUT overlay
  # plane (glutEstablishOverlay / glutUseLayer); the shim has no
  # overlay planes and does not fake them.
  if(UNIX)
    foreach(_tgt IN LISTS ADV_TARGETS)
      if(TARGET ${_tgt}_egl)
        target_link_libraries(${_tgt}_egl PRIVATE m)
      endif()
    endforeach()
  endif()
endif()

