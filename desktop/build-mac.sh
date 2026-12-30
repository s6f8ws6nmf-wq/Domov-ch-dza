#!/usr/bin/env bash
# Zabali web/dist/spravca-panelaku.html ako program pre Mac (macOS 11 a novsi, Intel; na Apple Silicon cez Rosettu).
# Bezi na Linuxe aj na Macu. Treba node, curl, python3, zip a rcodesign (RCODESIGN=/cesta).
# Electron musi ostat na verzii 37: novsie uz nejdu na macOS 11.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CACHE="${CACHE:-$ROOT/desktop/build}"; ELECTRON=37.10.3
mkdir -p "$CACHE/zip" "$CACHE/app"
ZIP="electron-v$ELECTRON-darwin-x64.zip"; URL="https://github.com/electron/electron/releases/download/v$ELECTRON"
[ -f "$CACHE/zip/$ZIP" ] || curl -sfL "$URL/$ZIP" -o "$CACHE/zip/$ZIP"
[ -f "$CACHE/three.min.js" ] || curl -sfL https://cdnjs.cloudflare.com/ajax/libs/three.js/r128/three.min.js -o "$CACHE/three.min.js"
[ -d "$CACHE/font" ] || { mkdir "$CACHE/font"; curl -sfL https://registry.npmjs.org/@fontsource-variable/onest/-/onest-6.0.1.tgz | tar xz -C "$CACHE/font" --strip 1; }
curl -sfL "$URL/SHASUMS256.txt" | grep "\*$ZIP\$" | tr -d '*' | awk -v p="$CACHE/zip/" '{print $1"  "p$2}' | python3 -c "
import sys,hashlib
want,path=sys.stdin.read().split(maxsplit=1)
assert hashlib.sha256(open(path.strip(),'rb').read()).hexdigest()==want,'poskodeny Electron'"
rm -rf "$CACHE/app"; mkdir "$CACHE/app"
cp "$ROOT/desktop/main.js" "$ROOT/desktop/package.json" "$CACHE/three.min.js" "$CACHE/app/"
cp "$CACHE"/font/files/onest-latin{,-ext}-wght-normal.woff2 "$CACHE/font/LICENSE" "$CACHE/app/"
python3 - "$ROOT/web/dist/spravca-panelaku.html" "$CACHE/app/index.html" <<'PY'
import re, sys
s = open(sys.argv[1], encoding="utf-8").read()
face = "@font-face{font-family:Onest;font-weight:100 900;src:url(onest-%s-wght-normal.woff2) format('woff2');unicode-range:%s}"
css = "<style>" + face % ("latin-ext", "U+0100-02FF,U+1E00-1EFF,U+20A0-20AB,U+20AD-20CF") + face % ("latin", "U+0000-00FF,U+0131,U+0152-0153,U+02BB-02DC,U+2000-206F,U+20AC,U+2122,U+2190-2193,U+2212") + "</style>"
s, a = re.subn(r'<link rel="preconnect"[^>]*><link rel="stylesheet" href="https://fonts[^>]*>', css, s)
s, b = re.subn(r'https://cdnjs[^"]*three\.min\.js', "three.min.js", s)
assert a == 1 and b == 1 and "https://" not in s.split("<script>")[0]
open(sys.argv[2], "w", encoding="utf-8").write(s)
PY
npx -y @electron/packager@20 "$CACHE/app" "Spravca panelaku" --platform=darwin --arch=x64 --electron-version=$ELECTRON \
  --electron-zip-dir="$CACHE/zip" --icon="$ROOT/desktop/icon.icns" --app-bundle-id=sk.panelak.spravca \
  --app-category-type=public.app-category.simulation-games --out="$CACHE/out" --overwrite
"${RCODESIGN:-rcodesign}" sign "$CACHE/out/Spravca panelaku-darwin-x64/Spravca panelaku.app" 2>&1 | tail -2
cd "$CACHE/out/Spravca panelaku-darwin-x64"; rm -f "$CACHE/Spravca-panelaku-Mac.zip"
zip -qry "$CACHE/Spravca-panelaku-Mac.zip" "Spravca panelaku.app"
echo "Hotovo: $CACHE/Spravca-panelaku-Mac.zip"
