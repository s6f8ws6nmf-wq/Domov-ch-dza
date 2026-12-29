#!/usr/bin/env bash
# Skompiluje a otestuje jadro hry bez Unrealu (g++ alebo clang++).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Wshadow -Werror -fsanitize=address,undefined \
  -I "$ROOT/Source/Panelak/Public" \
  "$ROOT/Source/Panelak/Private/Core/PanelakSim.cpp" "$ROOT/Tests/core/test_sim.cpp" -o "$OUT/test_sim"
"$OUT/test_sim"
