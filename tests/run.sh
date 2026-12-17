#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
python3 - <<'PY'
from pathlib import Path
import re

count = 0
for path in sorted(Path("Db").glob("*.template")):
    for match in re.finditer(r'field\s*\(\s*DESC\s*,\s*"([^"]*)"\s*\)', path.read_text()):
        desc = match.group(1)
        if "$(" in desc or "${" in desc or len(desc.encode("utf-8")) > 39:
            raise SystemExit(f"{path}: unsafe DESC: {desc!r}")
        count += 1
if not count:
    raise SystemExit("No DESC fields found")
print(f"Checked {count} static EPICS DESC fields")
PY
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for mode in getter direct fallback; do
  flags=()
  case "$mode" in
    direct) flags=(-DECMC_SAFETY_DIRECT_STATUS -DEXPECT_DIRECT);;
    fallback) flags=(-DECMC_SAFETY_DIRECT_STATUS -DNO_AXIS_TABLE);;
  esac
  "${CXX:-c++}" -std=c++17 -O2 -Wall -Wextra "${flags[@]}" -Itests/stubs -Isrc tests/test_safety.cpp src/ecmcSS1SafetyGroup.cpp -o "$tmp/test"
  "$tmp/test"
done
