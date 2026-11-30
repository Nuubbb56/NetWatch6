#!/usr/bin/env sh
set -eu

preset="${1:-dev}"
case "$preset" in
  dev|release) ;;
  *) echo "Aufruf: $0 [dev|release]" >&2; exit 2 ;;
esac

project_root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$project_root"

cmake --preset "$preset"
cmake --build --preset "$preset"
ctest --preset "$preset"

