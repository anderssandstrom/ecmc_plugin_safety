#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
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
