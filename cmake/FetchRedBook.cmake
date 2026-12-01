# Downloads the official Red Book sample archive, verifies its SHA-256,
# copies the sources into the build tree and applies patches/*.patch.
#
# Upstream: "Code samples for the OpenGL v1.1 Programming Guide (Redbook)",
# released by SGI with the OpenGL 1.1 distribution in 1997.
#   https://www.opengl.org/archives/resources/code/samples/redbook/
# The zip contains 56 .c files, jitter.h, a README and legacy Makefiles.
# It is stable (Last-Modified: 2022-03-07) and small (2,649,715 bytes).

include(FetchContent)

set(REDBOOK_URL
    "https://www.opengl.org/archives/resources/code/samples/redbook.zip")
set(REDBOOK_SHA256
    "67823eb26d10ff3d0a8cea0e0bdbc463e0acaf310a6c56e5b89c0967045c1174")

FetchContent_Declare(redbook_upstream
  URL      ${REDBOOK_URL}
  URL_HASH SHA256=${REDBOOK_SHA256}
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(redbook_upstream)

# The zip contains a top-level "redbook/" directory, but CMake's
# extraction may flatten a single top-level directory; accept both.
if(EXISTS ${redbook_upstream_SOURCE_DIR}/redbook/hello.c)
  set(REDBOOK_UPSTREAM_DIR ${redbook_upstream_SOURCE_DIR}/redbook)
else()
  set(REDBOOK_UPSTREAM_DIR ${redbook_upstream_SOURCE_DIR})
endif()
set(REDBOOK_PATCHED_DIR  ${CMAKE_BINARY_DIR}/redbook-patched
    CACHE INTERNAL "Directory holding the patched sample sources")

set(_stamp ${REDBOOK_PATCHED_DIR}/.patches-applied)
if(NOT EXISTS ${_stamp})
  file(REMOVE_RECURSE ${REDBOOK_PATCHED_DIR})
  file(MAKE_DIRECTORY ${REDBOOK_PATCHED_DIR})
  file(GLOB _srcs ${REDBOOK_UPSTREAM_DIR}/*.c ${REDBOOK_UPSTREAM_DIR}/*.h)
  file(COPY ${_srcs} DESTINATION ${REDBOOK_PATCHED_DIR})

  file(GLOB _patches ${CMAKE_CURRENT_SOURCE_DIR}/patches/*.patch)
  list(SORT _patches)
  find_program(PATCH_PROGRAM patch)
  find_program(GIT_PROGRAM git)
  # NOTE: plain `git apply` cannot be used inside the patched directory:
  # the build tree usually sits inside this repository, and git then
  # prefixes patch paths with the directory's path relative to the repo
  # root. Pointing GIT_DIR/GIT_WORK_TREE at a stub makes the patched
  # directory itself the work-tree root, so paths resolve as written.
  set(_stub ${CMAKE_BINARY_DIR}/git-apply-stub)
  if(NOT PATCH_PROGRAM AND GIT_PROGRAM AND NOT EXISTS ${_stub}/HEAD)
    execute_process(COMMAND ${GIT_PROGRAM} init -q ${_stub})
  endif()
  foreach(_patch IN LISTS _patches)
    if(PATCH_PROGRAM)
      execute_process(
        COMMAND ${PATCH_PROGRAM} -p1 -i ${_patch}
        WORKING_DIRECTORY ${REDBOOK_PATCHED_DIR}
        RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    elseif(GIT_PROGRAM)
      execute_process(
        COMMAND ${CMAKE_COMMAND} -E env
          GIT_DIR=${_stub} GIT_WORK_TREE=${REDBOOK_PATCHED_DIR}
          ${GIT_PROGRAM} apply --whitespace=nowarn ${_patch}
        WORKING_DIRECTORY ${REDBOOK_PATCHED_DIR}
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
  file(WRITE ${_stamp} "ok\n")
endif()
