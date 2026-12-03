# Downloads the GLUT 3.7 source and data distributions, verifies their
# SHA-256 hashes (pinned in collections/sources.lock), copies the
# progs/advanced and progs/advanced97 sources into the build tree and
# applies the per-collection patches:
#   collections/advanced97/patches/*.patch  (files under progs/advanced97/)
#   collections/advanced99/patches/*.patch  (files under progs/advanced/)
# Patch paths are relative to the progs/ root (a/advanced/...,
# a/advanced97/...), so both patch sets apply in one pass over the
# copied tree.
#
# Upstream: GLUT 3.7 (Mark J. Kilgard / SGI, 1998),
#   https://www.opengl.org/resources/libraries/glut/glut-3.7.tar.gz
# The tarball is stable and was verified byte-identical against the
# Debian "glut" 3.7 source package on 2026-12-03.

include(FetchContent)

set(GLUT37_URL
    "https://www.opengl.org/resources/libraries/glut/glut-3.7.tar.gz")
set(GLUT37_SHA256
    "7dc4b890a42689bf4ef7d53af0f87c1597574a1bba139a9bc3c82602c6ca09cf")
set(GLUT_DATA_URL
    "https://snapshot.debian.org/archive/debian/20050315/pool/main/g/glut-data/glut-data_3.7.orig.tar.gz")
set(GLUT_DATA_SHA256
    "b7420725043d9bae984aee2e764d4443c7dba7201b84fd7ddbf472a9bcbd0f27")

FetchContent_Declare(glut37_upstream
  URL      ${GLUT37_URL}
  URL_HASH SHA256=${GLUT37_SHA256}
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_Declare(glut_data_upstream
  URL      ${GLUT_DATA_URL}
  URL_HASH SHA256=${GLUT_DATA_SHA256}
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(glut37_upstream glut_data_upstream)

set(ADVANCED_UPSTREAM_PROGS ${glut37_upstream_SOURCE_DIR}/progs)
set(ADVANCED_PATCHED_DIR ${CMAKE_BINARY_DIR}/advanced-patched
    CACHE INTERNAL "Directory holding the patched advanced sample sources")
# Run-time data (SGI .rgb/.bw images) for the samples that load textures
# through the texture helpers: ADVANCED_DATA_DIR for progs/advanced
# (expects ../../data relative to the program directory) and
# ADVANCED97_DATA_DIR for progs/advanced97 (expects ./data).
set(ADVANCED_DATA_DIR   ${glut_data_upstream_SOURCE_DIR}/data
    CACHE INTERNAL "Run-time image data for progs/advanced samples")
set(ADVANCED97_DATA_DIR ${glut_data_upstream_SOURCE_DIR}/progs/advanced97/data
    CACHE INTERNAL "Run-time image data for progs/advanced97 samples")

set(_stamp ${ADVANCED_PATCHED_DIR}/.patches-applied)
if(NOT EXISTS ${_stamp})
  file(REMOVE_RECURSE ${ADVANCED_PATCHED_DIR})
  foreach(_dir advanced advanced97)
    file(MAKE_DIRECTORY ${ADVANCED_PATCHED_DIR}/${_dir})
    file(GLOB _srcs ${ADVANCED_UPSTREAM_PROGS}/${_dir}/*.c
                    ${ADVANCED_UPSTREAM_PROGS}/${_dir}/*.h)
    file(COPY ${_srcs} DESTINATION ${ADVANCED_PATCHED_DIR}/${_dir})
    if(UNIX)
      # The tarball stores the sources read-only; make them writable so
      # patch application cannot trip over permissions.
      file(CHMOD ${_srcs} PERMISSIONS
        OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ)
      file(GLOB _copied ${ADVANCED_PATCHED_DIR}/${_dir}/*)
      file(CHMOD ${_copied} PERMISSIONS
        OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ)
    endif()
  endforeach()

  set(_patchdirs
    ${CMAKE_CURRENT_SOURCE_DIR}/advanced97/patches
    ${CMAKE_CURRENT_SOURCE_DIR}/advanced99/patches)
  find_program(PATCH_PROGRAM patch)
  find_program(GIT_PROGRAM git)
  # Same git-apply stub trick as cmake/FetchRedBook.cmake: make the
  # patched directory itself the work-tree root so patch paths resolve
  # as written even though the build tree sits inside this repository.
  set(_stub ${CMAKE_BINARY_DIR}/git-apply-stub)
  if(NOT PATCH_PROGRAM AND GIT_PROGRAM AND NOT EXISTS ${_stub}/HEAD)
    execute_process(COMMAND ${GIT_PROGRAM} init -q ${_stub})
  endif()
  foreach(_patchdir IN LISTS _patchdirs)
    file(GLOB _patches ${_patchdir}/*.patch)
    list(SORT _patches)
    foreach(_patch IN LISTS _patches)
      if(PATCH_PROGRAM)
        execute_process(
          COMMAND ${PATCH_PROGRAM} -p1 -i ${_patch}
          WORKING_DIRECTORY ${ADVANCED_PATCHED_DIR}
          RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
      elseif(GIT_PROGRAM)
        execute_process(
          COMMAND ${CMAKE_COMMAND} -E env
            GIT_DIR=${_stub} GIT_WORK_TREE=${ADVANCED_PATCHED_DIR}
            ${GIT_PROGRAM} apply --whitespace=nowarn ${_patch}
          WORKING_DIRECTORY ${ADVANCED_PATCHED_DIR}
          RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
      else()
        message(FATAL_ERROR
          "Neither patch nor git found; cannot apply ${_patch}")
      endif()
      if(NOT _rc EQUAL 0)
        message(FATAL_ERROR
          "Failed to apply patch ${_patch}:\n${_out}\n${_err}")
      endif()
      message(STATUS "Applied patch: ${_patch}")
    endforeach()
  endforeach()
  file(WRITE ${_stamp} "ok\n")
endif()
