# Mechaniky pôvodnej hry

Zdroj: `reference/manazer-panelaku.html`.

- **Dom:** 4 vchody (A–D), 7 poschodí, 2 byty na poschodí, spolu 56.
- **Obyvatelia:** senior (45 %), rodina s dieťaťom (30 %), mladí (25 %); spokojnosť,
  mrzutosť, láska ku koláčom, obľúbená fasáda (vidno až po návšteve).
- **Čas:** 1 mesiac = 18 s, 3 akčné body mesačne, začína sa v januári 2027.
- **Peniaze:** 9000 € na začiatku, mesačne 20 € za byt + výnosy projektov.
- **Akcie:** návšteva, sprostredkovanie sporu, úplatok z fondu (300 €), domový
  poriadok (nočný kľud, schvaľuje ho schôdza), pozvánka, káva a koláče (150 €).
- **Schôdza:** každých 6 mesiacov; treba 50 %, pri opakovaní o mesiac 30 %.
  Na tabuľu sa zmestia **spolu najviac 3 body**: projekty, želania susedov, nočný kľud, reklama aj nájomník.
  Petícia proti reklame je navyše.
- **Tabuľa:** každý sused každý bod chce alebo nechce (−0,45 až +0,5). Súčet za celú tabuľu (najviac ±0,6)
  mu mesačne mení spokojnosť (× 2,5), zvyšuje účasť (do +12 %) a posúva hlas pri ostatných bodoch
  (polovica súčtu, najviac ±25 %). Obľúbený bod tak potiahne neobľúbený, sporný uškodí všetkým.
- **Projekty:** výťah, dvere, strecha, solárne panely, balkóny, zateplenie s voľbou
  fasády (16 návrhov, 10 z nich má aj 3D časti: párok, trenky, krava, klaun, zlatý zub, dom naruby, chobotnica, Zamat, sveter, kačica), nepovinná anténa na Mars.
- **Susedia:** hluk dvíha napätie, sťažnosti, priateľstvá, predaj bytu (15 % mesačne).
- **Náhodné udalosti:** 8 druhov, 60 % šanca mesačne.
- **Koniec:** druhá schôdza bez kvóra, alebo priemerná spokojnosť pod 25 %.
- **3D:** dom, stromy, cesta s autami; okná sfarbené podľa spokojnosti; otáčanie,
  priblíženie, klik na okno.

## Čo robia projekty s nákladmi

| Projekt | Cena | Mesačne | Prečo |
|---|---|---|---|
| Výťahy | 3 500 € | −60 € | servis a svetielka |
| Strecha | 18 000 € | +120 € | menej zatekania a opráv |
| Solárne panely | 12 000 € | +350 € | vlastná elektrina |
| Balkóny | 6 000 € | +80 € | menej uniká teplo |
| Zateplenie | 45 000 € | +400 € | nižšie účty za kúrenie |
| Anténa na Mars | 9 000 € | 0 € | častejšie návštevy mimozemšťanov |

Povinné je len zateplenie, všetko ostatné je navyše.

## Návštevy mimozemšťanov

Bez antény priletia s 4 % šancou mesačne, s anténou s 50 %; keď bývajú v suteréne, je šanca o 25 % vyššia.
Náhodne spravia jedno z tohto: opravia všetko pokazené, odnesú neporiadok (čistota +40), unesú
najnespokojnejšieho suseda a vrátia ho so spokojnosťou 90, povozia deti (rodiny +6), vystrihajú trávnik
do kruhov (všetci +2) alebo majú žúrku na streche (mladí +5, seniori −4).

## Pridané oproti predlohe

**Logika:** hlasuje sa podľa vlastného záujmu (výťah chcú horné poschodia, strechu
najvyššie, dvere prízemie); neopravené veci kazia náladu tým, ktorých sa týkajú;
opravený výťah sa už nekazí; návšteva bytu raz za mesiac, úplatok jednému bytu raz za 6 mesiacov,
káva raz do schôdze; spor sa dá riešiť, len keď existuje; hluk medzi kamarátmi nevadí.

**Ročné obdobia:** zima, jar, leto, jeseň s vlastnými udalosťami; teplo sa platí
najviac v zime, zateplenie ho zníži o 30 %; strecha zateká hlavne na jeseň a v zime.

**Osobomesiace:** každý byt má skutočný a nahlásený počet osôb. Počty sa počas roka
menia a nie každý to nahlási. Správca dostáva podozrenia a môže byt preveriť
(1 akčný bod). V januári príde vyúčtovanie tepla, vody a odpadu podľa nahlásených
osobomesiacov: kto doplatil za iných, hnevá sa na správcu. Sadzby sú ilustračné.

**Riadenie domu** (v duchu budovateľských manažérskych hier, obsah je vlastný):

- Výťah, dvere, strecha, potrubie a kúrenie sa opotrebúvajú a kazia; oprava stojí
  peniaze a akčný bod, veľký projekt zariadenie obnoví.
- Zamestnanci: údržbár 600 €/mes., upratovačka 400 €/mes. (pozri Poruchy a zamestnanci).
- Príspevok do fondu 10–50 € za byt: viac peňazí, menej spokojnosti. Znížiť ho môže správca hneď, zvýšenie schvaľuje schôdza (pozri Vyšší príspevok).
- Úver po 5000 € do 40 000 €, úrok 1 % mesačne.
- Hodnotenie domu 0–999, ročné ocenenia, myšlienky obyvateľov.
- **Bez dlhu:** hra sa dá vyhrať až vtedy, keď je splatený celý úver. Keď je zateplenie schválené načas, na splatenie už termín nie je.
- **Cieľ:** jediný cieľ je zatepliť dom (45 000 €, schôdza ho musí schváliť do januára 2031, inak správcu odvolajú)
  a splatiť úver. Výťahy, strecha, soláre, balkóny aj anténa sú navyše. Po výhre sa dá hrať ďalej.
- **Protinávrhy:** kým visí na tabuli projekt, každý mesiac je 40 % šanca (25 % priamo na schôdzi), že najmenej spokojný
  sused, ktorý ho nechce, vyvesí nezmysel: katapult, žraloky, atómová elektráreň, levy, alobal, delo.
  Láka nespokojných (do 70 %), vylobovaných za projekt vôbec. Autora sa dá prehovoriť (1 akcia).
  Ak dostane viac hlasov než projekt, dom ho postaví: každý mesiac kazí náladu a okrem elektrárne aj stojí peniaze.
  O mesiac je mimoriadna schôdza, na zrušenie treba 29 hlasov z 56; správca má 20 rozhovorov mesačne.
  Ak to neprejde, hlasuje sa každý mesiac znova a otrávených susedov pribúda.
- **Súťaž o fasádu:** schválené zateplenie otvorí na 3 mesiace súťaž so 16 návrhmi. Správca
  vedie 20 rozhovorov mesačne, zisťuje názory a presviedča; kto má obálku, súhlasí vždy a presviedča aj susedov okolo.
  Hlasuje všetkých 56 bytov. Výhra príde, keď je dom zateplený, fasáda vybraná a úver splatený;
  dom sa odhalí s konfetami.
- **Úplatok a odvolanie:** obálka z fondu (300 €) pridá bytu 25 bodov spokojnosti a 6 mesiacov z neho
  robí spojenca: hlasuje za všetko, na schôdzu príde na 95 %, reklama mu nevadí a pri odvolaní drží
  so správcom. Hneď aj každý mesiac prehovára susedov (rovnaký vchod, najviac o poschodie) za všetko,
  čo je na programe; šanca je polovica šance pri lobovaní. Každá obálka
  má 6 mesiacov riziko 6 % mesačne, že sa prevalí. Potom sa hneď koná schôdza o odvolaní:
  štyri tábory (seniori, rodiny, mladí, frflôši) majú každý svoju výčitku a správca vyberie
  4 skutočné činy. Tábor, ktorého výčitke čin odpovedá, je celý za neho; ostatní hlasujú
  podľa spokojnosti. Odvolá ho viac ako 28 hlasov. Tábory chcú len to, na čo má čím odpovedať.
- Zmluvy: poistenie domu (−120 €/mes.), reklama na stene (+250 €), skúšobňa kapely
  v pivnici (+180 €); obe prenájmy kazia náladu.
- Účtovná kniha: každý pohyb fondu má kategóriu, drží sa 12 mesiacov dozadu.
- Vytopenie suseda: horný byt vytopí dolný, častejšie pri zlom potrubí. Zaplatí vinník
  (1 akcia, urazí sa), fond (800 €) alebo poistka (100 €, ak platila pred vytopením).
  Po 3 mesiacoch nečinnosti súd za 1 500 €.

**Požiadavky obyvateľov** sú absurdné. Obyvatelia ich sami podávajú, správca ich
zbiera (pri návšteve bytu alebo zo schránky), dáva na program (zaberajú miesto popri
projektoch) a schôdza hlasuje. Kto čaká rok, ten sa urazí.

| V kóde | Požiadavka | Cena | Následok po schválení |
|---|---|---|---|
| HeatedBench | Vyhrievaná lavička pre dôchodcovský parlament | 900 € | |
| LiftKaraoke | Karaoke vo výťahu | 1 200 € | seniorom stúpne napätie |
| LawnGoat | Koza namiesto kosačky | 500 € | klesne čistota |
| RoofBeach | Pláž na streche s dvoma tonami piesku | 3 500 € | strecha trpí |
| TrashSlide | Tobogan zo 7. poschodia ku kontajnerom | 4 000 € | |
| PigeonRadar | Protiholubí radar | 1 800 € | |
| BeerPipe | Pivovod z krčmy do pivnice | 6 000 € | |
| ManagerStatue | Socha správcu v nadživotnej veľkosti | 2 500 € | |
| SlipperPatrol | Papučová hliadka: po 20:00 len mäkké podrážky | 300 € | napätie klesne |
| TelenovelaDish | Parabola na telenovely zo zahraničia | 700 € | |

**Ukladanie:** `Game::Save` a `Game::Load` v C++ jadre. Webová verzia ukladá po každom
kroku do prehliadača, medzi zariadeniami sa hra prenáša kódom.

## Rozdiel v menách

Pôvodná hra spája meno a priezvisko náhodne, takže vzniká napríklad „pán Jozef
Kováčová“. Jadro si preto pamätá pohlavie a tvar priezviska doplní UI. Rovnako
sa opravia tvary ako „pán … je vďačná“.

## Reklama na bočnej stene

Visí vždy len jedna. Číslo je zmena spokojnosti za mesiac: seniori / rodiny / mladí / frflôši.
S pravdepodobnosťou 20 % mesačne sa niekto z nahnevaných sťažuje a klesne o 5.

| Reklama | Príjem mesačne | Nálada |
|---|---|---|
| Párky | 250 € | −0,2 / −0,2 / −0,2 / −0,3 |
| Auto | 320 € | −0,4 / −0,3 / −0,1 / −0,5 |
| Mlieko | 180 € | 0 / −0,1 / −0,4 / −0,2 |
| Tyčinka | 220 € | −0,1 / −0,6 / 0 / −0,3 |
| Spodné prádlo | 500 € | −1,2 / −0,7 / +0,2 / −0,6 |
| Záložňa | 420 € | −0,5 / −0,6 / −0,4 / −0,6 |
| Klauniáda | 300 € | −0,3 / −1,0 / +0,2 / −0,8 |
| Politická strana | 700 € | −1,0 / −0,8 / −0,9 / −1,6 |
| Kondómy | 600 € | −1,3 / −0,5 / +0,4 / −0,8 |
| Erotický salón | 900 € | −1,8 / −1,6 / +0,3 / −1,4 |
| Sexy sprejeri | 380 € | −0,9 / −0,3 / +0,4 / −0,9 |
| Poľovníci | 450 € | −0,1 / −0,8 / −0,8 / +0,2 |
| Štrajkujúce babičky | 350 € | +0,4 / −0,4 / −0,3 / −1,0 |

Čím viac reklama hnevá, tým skôr susedia spíšu **petíciu**. Najbližšia schôdza potom hlasuje
o zvesení; spokojní susedia hlasujú skôr proti. Keď schôdza
reklamu zvesí, 12 mesiacov nesmie visieť žiadna a potom o nej musí dom znova hlasovať.
Keď ju správca vymení pred schôdzou, petícia zaniká.

Reklamu musí najprv povoliť schôdza (návrh „Reklama na bočnej stene“), konkrétnu vyberá správca.

## Lobovanie

Po návšteve môže správca v tom byte lobovať za jednu tému: projekt, nočný kľud, reklamu alebo
nájomníka. Šanca je 30 % + 0,7 × spokojnosť (frflôš −15 %). Presvedčený sused aj jeho kamaráti
hlasujú za; presvedčeným o reklame reklama nekazí náladu a nehlasujú za jej zvesenie.

## Vyšší príspevok

- Správca navrhne sumu (+5, +10 alebo +15 €) a tá zaberie jedno miesto na tabuli. Hnevá všetkých, najviac seniorov a frflošov.
- O návrhu rozhoduje nadpolovičná väčšina prítomných na schôdzi. Bez presviedčania prejde len výnimočne.
- Presviedčať sa dá obchádzkou (10 rozhovorov mesačne, bez akcie) alebo ako téma lobovania pri návšteve. Šanca je o 10 % nižšia než pri inom lobovaní a s vyššou sumou ďalej klesá. Odmietnutie stojí 2 % spokojnosti, skúsiť sa dá znova o mesiac.
- Kto súhlasil s menšou sumou, o vyššej chce počuť znova.
- Po schválení sa nahnevajú tí, ktorých nikto nepresvedčil (0,4 % za každé euro).

## Suterén

Jeden nájomník, schvaľuje ho schôdza, vysťahovať ho môže správca hneď. Skúšobňa kapely musí preč.

| Nájomník | Mesačne | Čo robí |
|---|---|---|
| Mimozemšťania | 300 € | raz mesačne zadarmo opravia poruchu, zariadenia +2 %; UFO svieti: 6.–7. poschodie −0,8, ostatní −0,2 |
| Kuchyňa Maharadža | 1 000 € | vône na 1.–2. poschodí: −1,2 |
| Fotoklub z Japonska | 400 € | všetci −0,3; 35 % mesačne prelepí stenu fotkami: +0,8 všetkým, reklama nezarába, zloženie 1 akcia |
| Útulok | 0 € | čistota −6, upratovačka +250 €; pri nasťahovaní +5, mesačne +0,3 (frflôši −3 a −0,6) |

## Výhovorka na deti

Ak sa prevalí obálka pre rodinu s deťmi, správca môže tvrdiť, že peniaze boli na malé deti.
Dojme to seniorov aj rodiny bez ohľadu na ich výčitku.

## Poruchy a zamestnanci

Na začiatku nie je pokazené nič. Poruchy prichádzajú náhodne; k základu sa pripočíta
(60 − stav) / 200, keď je zariadenie opotrebované. Oprava vráti jednorazový pokles nálady.
Dvere sa už na schôdzi neschvaľujú, sú len častou poruchou.

| Zariadenie | Základ mesačne | Koho trápi | Hneď | Každý mesiac |
|---|---|---|---|---|
| Výťah (náhodný vchod) | 8 % | 3.–7. poschodie vchodu; na schôdzu prídu o 35 % menej | −6 | −3, seniori −5 |
| Dvere (náhodný vchod) | 22 % | celý vchod; čistota −8 mesačne | −4 | −2,5 |
| Strecha | 2 % | 6. a 7. poschodie | −6 | −4 v daždi a zime, inak −1,5 |
| Potrubie | 4 % | všetkých | −4 | −2 |
| Kúrenie | 4 % | všetkých | −4 | −3 na jeseň a v zime |

- **Nové výťahy a nová strecha** znížia šancu na poruchu na pätinu.
- **Údržbár:** šanca na poruchu tretinová, každú opraví v tom istom mesiaci za polovicu a bez akcie.
- **Upratovačka:** čistota +30 mesačne (bez nej −10). Nálada všetkých sa mení o (čistota − 50) / 40.

## Výhrady susedov

Odmietnuté lobovanie má dôvod, prvý platný z tohto poradia. Rovnako vznikne výhrada voči reklame,
keď sa na ňu niekto sťažuje alebo spíše petíciu. Vidno ju v okne (červený okraj, po vyriešení zelený)
a v zozname Úlohy → Susedia. Hluk, poruchu a špinu treba najprv vyriešiť.
Potom sa dá k téme vrátiť raz za mesiac za 1 akciu podľa spokojnosti suseda:

| Spokojnosť | Akcia | Účinok |
|---|---|---|
| pod 40 % | Ospravedlniť sa | spokojnosť +8, súhlas až nabudúce |
| 40–69 % | Pomôcť s niečím doma | spokojnosť +6 a šanca na súhlas |
| od 70 % | Požiadať o láskavosť | šanca na súhlas; pri odmietnutí −2 |

Šanca je rovnaká ako pri lobovaní, o 30 % vyššia, keď dôvod pominul. Koláčom sa hlas získať nedá.

| Dôvod | Platí, kým | Riešenie |
|---|---|---|
| Hluk | napätie ≥ 25 | urovnať spor |
| Porucha | trápi ho pokazené zariadenie | opraviť |
| Špina | čistota < 40 | upratovačka |
| Nespokojnosť | spokojnosť < 50 | podľa spokojnosti |
| Zásada | vždy | podľa spokojnosti |

Kontrola počtu osôb suseda vždy urazí a zruší všetko, čo pri lobovaní sľúbil. V oknách je naraz najviac
5 ikon (na mobile 4), porucha má jednu za celý dom.

## Klebeta o obálke

Keď sa obálka má prevaliť, najprv vznikne klebeta. Kto ju šíri, sa správca dozvie pri návšteve
ktoréhokoľvek bytu. Svedok chce za mlčanie jednu absurdnú požiadavku (do 1 800 €). Do 2 mesiacov mu
ju treba sľúbiť, ide na najbližšiu schôdzu a nedá sa stiahnuť. Za jej schválenie sa lobuje na
návštevách. Keď prejde, je ticho; keď neprejde alebo na ňu nie sú peniaze, zvolá sa odvolanie.

## Zmluvy, levely a starnutie domu

**Údržbár a upratovačka** majú zmluvu na 12 mesiacov. Na každú službu prídu 3 ponuky (lacná, poctivá, špičková).
- Pri spokojnosti aspoň 50 % vyberá správca hneď. Novú zmluvu môže podpísať, keď žiadna nebeží alebo končí do 2 mesiacov.
- Pri nižšej spokojnosti vyberá firmu schôdza. Výber treba dať na tabuľu (najskôr 6 mesiacov pred koncom zmluvy). Dovtedy sa nič neopravuje ani neupratuje samo.
- Predčasná výpoveď stojí 2 mesačné platby.

**Levely** (10): zateplenie a fasáda, nadstavba, druhý blok, lanovka, akvapark, metro, hrad, kozmodróm, kuracie nohy, let na Mars.
Level je splnený, keď ho schváli schôdza a dom nemá dlh. Na každý ďalší je asi 36 mesiacov. Strop úveru rastie o 10 000 € za level.

**Starnutie**: opotrebovanie rastie každý mesiac, s vyšším levelom rýchlejšie. Čím je vyššie, tým častejšie poruchy a drahšie opravy. Generálna oprava ho zníži o 30 bodov.

**Obraz**: okná sledujú lúč do izby a odraz ulice priamo v grafickej karte, tieň balkónov sa vypočíta lúčmi raz pri štarte. Nehybné sídlisko sa nakreslí raz a ďalej sa dokresľuje len to, čo sa hýbe. Na pomalom počítači sa rozlíšenie zníži len počas otáčania kamery, v pokoji je Full HD (alebo rozlíšenie displeja). Nižšie je len v úspornom obraze, ktorý si hráč zapne sám.
