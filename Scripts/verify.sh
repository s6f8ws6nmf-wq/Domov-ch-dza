#!/usr/bin/env bash
# Skompiluje projekt, spusti testy a Python skript (Mac / Linux).
# Pouzitie: UE_ROOT="/cesta/k/UE_5.x" Scripts/verify.sh
set -euo pipefail

: "${UE_ROOT:?Nastavte UE_ROOT na priecinok s Unreal Engine}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PROJECT="$ROOT/Panelak.uproject"

case "$(uname -s)" in
  Darwin) PLATFORM=Mac;   BUILD="$UE_ROOT/Engine/Build/BatchFiles/Mac/Build.sh" ;;
  Linux)  PLATFORM=Linux; BUILD="$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh" ;;
  *) echo "Na Windows pouzite Scripts\\verify.bat" >&2; exit 1 ;;
esac
EDITOR="$UE_ROOT/Engine/Binaries/$PLATFORM/UnrealEditor-Cmd"

echo "== Build =="
"$BUILD" PanelakEditor "$PLATFORM" Development -Project="$PROJECT" -WaitMutex

echo "== Testy =="
rm -rf "$ROOT/Saved/TestReport"
"$EDITOR" "$PROJECT" -ExecCmds="Automation RunTests Panelak;Quit" \
  -unattended -nullrhi -nosplash -stdout -ReportExportPath="$ROOT/Saved/TestReport"
# "failed": 0 a aspon jeden uspesny test
grep -Eq '"failed": *0[,}[:space:]]' "$ROOT/Saved/TestReport/index.json"
grep -Eq '"succeeded": *[1-9]' "$ROOT/Saved/TestReport/index.json"

echo "== Python =="
LOG="$ROOT/Saved/python.log"
"$EDITOR" "$PROJECT" -run=pythonscript -script="$ROOT/Scripts/editor/smoke.py" \
  -unattended -nullrhi -nosplash -stdout | tee "$LOG"
grep -q PANELAK_SMOKE_OK "$LOG"

echo "OK: vsetko preslo"
