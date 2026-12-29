#!/usr/bin/env bash
# Zlozi hratelnu stranku: C++ pravidla prelozene do JavaScriptu (emscripten) + web/page.html.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
emcc -std=c++17 -Oz -I "$ROOT/Source/Panelak/Public" \
  "$ROOT/Source/Panelak/Private/Core/PanelakSim.cpp" "$ROOT/web/bridge.cpp" \
  -s WASM=0 -s MODULARIZE=1 -s EXPORT_NAME=Panelak -s ENVIRONMENT=web -s FILESYSTEM=0 \
  -s EXPORTED_RUNTIME_METHODS=ccall --memory-init-file 0 -o "$TMP/core.js"
mkdir -p "$ROOT/web/dist"
python3 - "$ROOT/web/page.html" "$TMP/core.js" "$ROOT/web/dist/spravca-panelaku.html" <<'PY'
import sys
page, core, out = sys.argv[1:]
js = open(core, encoding="utf-8").read().replace("</script", "<\\/script")
open(out, "w", encoding="utf-8").write(open(page, encoding="utf-8").read().replace("/*CORE*/", js))
PY
echo "Hotovo: web/dist/spravca-panelaku.html"
