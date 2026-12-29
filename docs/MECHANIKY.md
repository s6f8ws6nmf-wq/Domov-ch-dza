# Mechaniky pôvodnej hry

Zdroj: `reference/manazer-panelaku.html`.

- **Dom:** 4 vchody (A–D), 7 poschodí, 2 byty na poschodí, spolu 56.
- **Obyvatelia:** senior (45 %), rodina s dieťaťom (30 %), mladí (25 %); spokojnosť,
  mrzutosť, láska ku koláčom, obľúbená fasáda (vidno až po návšteve).
- **Čas:** 1 mesiac = 18 s, 3 akčné body mesačne, začína sa v januári 2027.
- **Peniaze:** 9000 € na začiatku, mesačne 20 € za byt + výnosy projektov.
- **Akcie:** návšteva, sprostredkovanie sporu, pomoc seniorovi (300 €), domový
  poriadok (200 €), pozvánka, káva a koláče (150 €).
- **Schôdza:** každých 6 mesiacov; treba 50 %, pri opakovaní o mesiac 30 %.
  Program má najviac 3 body. Loggie schvaľuje len jeden vchod.
- **Projekty:** výťah, dvere, strecha, solárne panely, loggie, zateplenie s voľbou
  fasády (3 náhodné zo 6 návrhov).
- **Susedia:** hluk dvíha napätie, sťažnosti, priateľstvá, predaj bytu (15 % mesačne).
- **Náhodné udalosti:** 8 druhov, 60 % šanca mesačne.
- **Koniec:** druhá schôdza bez kvóra, alebo priemerná spokojnosť pod 25 %.
- **3D:** dom, stromy, cesta s autami; okná sfarbené podľa spokojnosti; otáčanie,
  priblíženie, klik na okno.

## Pridané oproti predlohe

**Logika:** hlasuje sa podľa vlastného záujmu (výťah chcú horné poschodia, strechu
najvyššie, dvere prízemie); neopravené veci kazia náladu tým, ktorých sa týkajú;
opravený výťah sa už nekazí; návšteva bytu raz za mesiac, pomoc seniorovi raz,
káva raz do schôdze; spor sa dá riešiť, len keď existuje; hluk medzi kamarátmi nevadí.

**Ročné obdobia:** zima, jar, leto, jeseň s vlastnými udalosťami; teplo sa platí
najviac v zime, zateplenie ho zníži o 30 %; strecha zateká hlavne na jeseň a v zime.

**Osobomesiace:** každý byt má skutočný a nahlásený počet osôb. Počty sa počas roka
menia a nie každý to nahlási. Správca dostáva podozrenia a môže byt preveriť
(1 akčný bod). V januári príde vyúčtovanie tepla, vody a odpadu podľa nahlásených
osobomesiacov: kto doplatil za iných, hnevá sa na správcu. Sadzby sú ilustračné.

## Rozdiel v menách

Pôvodná hra spája meno a priezvisko náhodne, takže vzniká napríklad „pán Jozef
Kováčová“. Jadro si preto pamätá pohlavie a tvar priezviska doplní UI. Rovnako
sa opravia tvary ako „pán … je vďačná“.
