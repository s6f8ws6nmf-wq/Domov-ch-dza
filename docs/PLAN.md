# Správca paneláku: plán

Predloha: `reference/manazer-panelaku.html`, rozbor v `docs/MECHANIKY.md`.

Cieľová platforma: **Windows (Win64)**.

Milá, vtipná a absurdná 3D hra: hráč je správca starého panelákového domu a vidí
ho celý. Schôdza raz za pol roka, kvórum, obyvateľov treba presvedčiť, aby prišli
a mali správcu radi. Opravy, zateplenie so šialenými návrhmi fasád, schvaľovanie
prestavieb, predaje bytov, spory medzi starými a novými susedmi, občas priateľstvá.

| Krok | Čo pribudne | Čo potom vidno alebo sa overí |
|---|---|---|
| 0 | Rozbor HTML hry, prázdny C++ projekt, skript na overenie | zoznam mechaník, projekt sa skompiluje |
| 1 | Jadro: kalendár, fond opráv, obyvatelia s povahou, náladou a vzťahmi | automatické testy pravidiel |
| 2 | Celý panelák v 3D s priehľadom do bytov, kamera, svetlá, mapa cez Python | dom sa dá otáčať a približovať |
| 3 | Obyvatelia v bytoch, karta suseda, komiksové bubliny | dom ožije |
| 4 | Schôdza: presviedčanie, kvórum, hlasovanie | prvé hrateľné kolo |
| 5 | Poruchy a opravy: výťah, potrubie, strecha, pochybní majstri | rozhodnutia majú cenu a následky |
| 6 | Zateplenie a šialené návrhy fasád | víťazná fasáda sa objaví na dome |
| 7 | Prestavby, predaje bytov, noví susedia | zloženie domu sa mení |
| 8 | Spory starých a nových susedov, priateľstvá | príbehy medzi obyvateľmi |
| 9 | Vzhľad ovládania, ukladanie, zvuk, vyváženie, zabalená hra | spustiteľná verzia |

Kroky 1 až 8 sa upravia podľa HTML hry, aby sa z nej nič nestratilo.

## Stav

- Krok 0: rozbor hotový; kostra projektu **ešte neskompilovaná v Unreale**.
- Krok 1: pravidlá sú v `Source/Panelak/*/Core`, testy `Tests/core/run.sh` (g++).
  Build v Unreale (`Scripts\verify.bat`) **ešte nebežal**.
- Do jadra pribudli ročné obdobia, život v dome a osobomesiace s vyúčtovaním.
  V kroku 2 treba obdobia aj ukázať (sneh, lístie, stromy), v kroku 4 tabuľku
  osôb a vyúčtovanie.
- Krok 2 začať až po úspešnom `Scripts\verify.bat`.
