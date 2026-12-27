#!/bin/sh
# Thin macOS/Linux convenience wrapper. The real implementation is the
# cross-platform CMake script apply-verovio-patches.cmake (works on
# Windows / macOS / Linux without git, patch, python or PowerShell):
#
#   cmake -DVEROVIO_ROOT=<dir> [-DREVERSE=ON] -P apply-verovio-patches.cmake
#
# mxl2jpg's CMake configure also applies the patches automatically.
#
# Usage:
#   tools/apply-verovio-patches.sh [verovio-src-dir] [--reverse]
# Default verovio-src-dir: ../verovio-version-6.5.0 next to the mxl2jpg tree.
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PROJ_DIR=$(dirname -- "$SCRIPT_DIR")
VEROVIO_ROOT="$PROJ_DIR/../verovio-version-6.5.0"
REVERSE=OFF

for arg in "$@"; do
    case "$arg" in
        --reverse|-r) REVERSE=ON ;;
        -h|--help)
            echo "Usage: $0 [verovio-src-dir] [--reverse]"
            exit 0 ;;
        -*)
            echo "Unknown option: $arg" >&2
            exit 1 ;;
        *) VEROVIO_ROOT="$arg" ;;
    esac
done

exec cmake -DVEROVIO_ROOT="$VEROVIO_ROOT" \
           -DPATCH_DIR="$PROJ_DIR/patches" \
           -DREVERSE="$REVERSE" \
           -P "$SCRIPT_DIR/apply-verovio-patches.cmake"