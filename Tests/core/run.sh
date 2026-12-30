#!/usr/bin/env bash
# Skompiluje a otestuje jadro hry bez Unrealu (g++ alebo clang++).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
PIDS=()
for F in "$ROOT"/Source/Panelak/Private/Core/*.cpp "$ROOT/Tests/core/test_sim.cpp"; do
  "${CXX:-g++}" -std=c++17 -O1 -Wall -Wextra -Wshadow -Werror -fsanitize=address,undefined \
    -DTEST_DIR="\"$ROOT/Tests/core\"" -I "$ROOT/Source/Panelak/Public" -c "$F" -o "$OUT/$(basename "$F").o" & PIDS+=($!)
done
for P in "${PIDS[@]}"; do wait "$P"; done
"${CXX:-g++}" -fsanitize=address,undefined "$OUT"/*.o -o "$OUT/test_sim"
"$OUT/test_sim"
