#!/bin/sh
# Manual alternative to the CMake FetchContent step: download the upstream
# Red Book sample archive into ./fetched/ and verify its SHA-256.
# The CMake build does this automatically; this script is only for
# inspecting the upstream sources by hand.
set -eu
URL="https://www.opengl.org/archives/resources/code/samples/redbook.zip"
SHA256="67823eb26d10ff3d0a8cea0e0bdbc463e0acaf310a6c56e5b89c0967045c1174"
mkdir -p fetched
curl -L -o fetched/redbook.zip "$URL"
echo "$SHA256  fetched/redbook.zip" | sha256sum -c -
unzip -o -q fetched/redbook.zip -d fetched
echo "Extracted to fetched/redbook/ (56 .c files + jitter.h)"
