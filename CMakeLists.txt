cmake_minimum_required(VERSION 3.20)
project(redbook-glut-cmake C)

# ---------------------------------------------------------------------------
# Red Book (OpenGL Programming Guide, Version 1.1) GLUT samples, built with
# CMake on Windows / macOS / Ubuntu (and later NetBSD).
#
# The sample sources themselves are NOT stored in this repository. They are
# downloaded at configure time (see cmake/FetchRedBook.cmake), verified
# against a pinned SHA-256, and patched with the diffs in patches/.
#
# GLUT implementation:
#   macOS            -> Apple GLUT framework
#   Windows / Ubuntu / NetBSD -> freeglut
# ---------------------------------------------------------------------------

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# --- Fetch + patch the upstream samples -----------------------------------
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/FetchRedBook.cmake)

# --- OpenGL / GLU ----------------------------------------------------------
find_package(OpenGL REQUIRED)

# --- GLUT ------------------------------------------------------------------
if(APPLE)
  # Apple GLUT framework (deprecated by Apple, but present on macOS and the
  # implementation requested for this platform).
  find_library(GLUT_FRAMEWORK NAMES GLUT REQUIRED)
  add_compile_definitions(GL_SILENCE_DEPRECATION)
  set(REDBOOK_GLUT_LIBS ${GLUT_FRAMEWORK})
else()
  # freeglut. On Windows this is expected to come from vcpkg
  # (vcpkg install freeglut, with the vcpkg toolchain file); on Ubuntu from
  # freeglut3-dev; on NetBSD from pkgsrc graphics/freeglut.
  find_package(GLUT QUIET)
  if(TARGET GLUT::GLUT)
    set(REDBOOK_GLUT_LIBS GLUT::GLUT)
  else()
    # vcpkg's freeglut port also ships a CMake package named "freeglut".
    find_package(freeglut CONFIG QUIET)
    if(TARGET freeglut)
      set(REDBOOK_GLUT_LIBS freeglut)
    elseif(TARGET freeglut::freeglut)
      set(REDBOOK_GLUT_LIBS freeglut::freeglut)
    else()
      find_library(GLUT_LIBRARY NAMES glut freeglut REQUIRED)
      find_path(GLUT_INCLUDE_DIR NAMES GL/glut.h REQUIRED)
      set(REDBOOK_GLUT_LIBS ${GLUT_LIBRARY})
      set(REDBOOK_GLUT_INCLUDE ${GLUT_INCLUDE_DIR})
    endif()
  endif()
endif()

set(REDBOOK_GL_LIBS OpenGL::GL)
if(TARGET OpenGL::GLU)
  list(APPEND REDBOOK_GL_LIBS OpenGL::GLU)
elseif(NOT APPLE)
  find_library(GLU_LIBRARY NAMES GLU REQUIRED)
  list(APPEND REDBOOK_GL_LIBS ${GLU_LIBRARY})
endif()

if(MSVC)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

# --- Samples ---------------------------------------------------------------
file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/samples.txt REDBOOK_SAMPLES)
set(REDBOOK_SAMPLES_FILTER "" CACHE STRING
    "Semicolon-separated subset of samples to build (empty = all)")

foreach(sample IN LISTS REDBOOK_SAMPLES)
  if(REDBOOK_SAMPLES_FILTER AND NOT sample IN_LIST REDBOOK_SAMPLES_FILTER)
    continue()
  endif()
  add_executable(${sample} ${REDBOOK_PATCHED_DIR}/${sample}.c)
  target_include_directories(${sample} PRIVATE
    ${REDBOOK_PATCHED_DIR} ${REDBOOK_GLUT_INCLUDE})
  target_link_libraries(${sample} PRIVATE
    ${REDBOOK_GL_LIBS} ${REDBOOK_GLUT_LIBS})
  if(UNIX)
    target_link_libraries(${sample} PRIVATE m)
  endif()
endforeach()

# --- EGL offscreen shim (optional) ------------------------------------------
# Builds selected samples against egl-shim/, a minimal GLUT replacement
# that renders one frame through EGL (surfaceless platform + pbuffer) and
# writes it out as a PPM image. This is the path used on NetBSD/x68k,
# whose X server has no GLX. The sample sources are used unchanged; the
# shim's include directory is placed FIRST so <GL/glut.h> resolves to the
# shim header. See docs/egl-shim.md.
option(REDBOOK_EGL_SHIM
  "Also build <sample>_egl targets against the EGL offscreen GLUT shim" OFF)
set(REDBOOK_EGL_SHIM_SAMPLES "" CACHE STRING
  "Samples to build with the EGL shim when REDBOOK_EGL_SHIM is ON (empty = all samples)")

if(REDBOOK_EGL_SHIM)
  set(_egl_shim_samples ${REDBOOK_EGL_SHIM_SAMPLES})
  if(NOT _egl_shim_samples)
    set(_egl_shim_samples ${REDBOOK_SAMPLES})
  endif()
  find_library(EGL_LIBRARY NAMES EGL REQUIRED)
  find_path(EGL_INCLUDE_DIR NAMES EGL/egl.h REQUIRED)

  # fg_teapot.c is freeglut 3.4.0's teapot implementation, imported
  # under freeglut's license (see egl-shim/NOTICE.md); it provides
  # glutSolidTeapot / glutWireTeapot on top of glut_shim.c.
  # fg_font.c / fg_font_data.c / fg_stroke_roman.c /
  # fg_stroke_mono_roman.c are freeglut 3.4.0's bitmap and stroke
  # fonts, imported the same way (see egl-shim/NOTICE.md); they
  # provide the glutBitmap* / glutStroke* entry points.
  add_library(rbglut_shim STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/egl-shim/glut_shim.c
    ${CMAKE_CURRENT_SOURCE_DIR}/egl-shim/fg_teapot.c
    ${CMAKE_CURRENT_SOURCE_DIR}/egl-shim/fg_font.c
    ${CMAKE_CURRENT_SOURCE_DIR}/egl-shim/fg_font_data.c
    ${CMAKE_CURRENT_SOURCE_DIR}/egl-shim/fg_stroke_roman.c
    ${CMAKE_CURRENT_SOURCE_DIR}/egl-shim/fg_stroke_mono_roman.c)
  target_include_directories(rbglut_shim PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/egl-shim/include ${EGL_INCLUDE_DIR})
  target_link_libraries(rbglut_shim PUBLIC ${EGL_LIBRARY} ${REDBOOK_GL_LIBS})

  foreach(sample IN LISTS _egl_shim_samples)
    if(REDBOOK_SAMPLES_FILTER AND NOT sample IN_LIST REDBOOK_SAMPLES_FILTER)
      continue()
    endif()
    add_executable(${sample}_egl ${REDBOOK_PATCHED_DIR}/${sample}.c)
    target_include_directories(${sample}_egl BEFORE PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/egl-shim/include)
    target_include_directories(${sample}_egl PRIVATE ${REDBOOK_PATCHED_DIR})
    target_link_libraries(${sample}_egl PRIVATE
      rbglut_shim ${REDBOOK_GL_LIBS})
    if(UNIX)
      target_link_libraries(${sample}_egl PRIVATE m)
    endif()
  endforeach()
endif()
