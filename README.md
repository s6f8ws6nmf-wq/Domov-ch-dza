# Správca paneláku

Hra v Unreal Engine 5 (C++). Plán je v [docs/PLAN.md](docs/PLAN.md).

## Overenie

Treba Unreal Engine 5 a kompilátor (Windows: Visual Studio, Mac: Xcode).

Mac / Linux:

    UE_ROOT="/cesta/k/UE_5.x" Scripts/verify.sh

Windows:

    set UE_ROOT=C:\Program Files\Epic Games\UE_5.x
    Scripts\verify.bat

## Verzia do prehliadača

`web/dist/spravca-panelaku.html` je hrateľná verzia. Pravidlá v nej sú preložené
priamo z C++ jadra. Po zmene pravidiel ju znova zloží `web/build.sh` (treba emscripten).

## Program pre Mac

`desktop/build-mac.sh` zabalí hru z prehliadača ako samostatný program (macOS 11 a novší,
internet netreba). Program nie je podpísaný účtom Apple, prvý raz sa otvára cez pravé tlačidlo → Otvoriť.
