#!/usr/bin/env sh
set -eu

project_root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$project_root"

executable="${1:-build/dev/netwatch6}"
if [ ! -x "$executable" ]; then
  echo "NetWatch6 wurde nicht gefunden: $executable" >&2
  echo "Zuerst scripts/build-and-test.sh ausführen." >&2
  exit 2
fi

"$executable" --simulate --once
echo "Dashboard: $project_root/dashboard/index.html"

