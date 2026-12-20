# Příliv • předpis pro greybox

Mapa [L_Priliv](../Content/Maps/L_Priliv.umap) obsahuje aktér APrilivArena s uloženým manifestem a odkazy na dva vlastní materiály. V editoru i ve hře aktér po registraci vytvoří kolize a vykreslované sítě. Tato podoba udržuje shodu editoru a hry bez stovek ručně umístěných objektů. Parametry i starty čte [ARunner](../Source/EternalArena/Practice.cpp) přímo z mapy.

## Souřadnice a data

**Zdroj.** [Priliv.json](../Design/Priliv.json) používá metry, počátek v severozápadním vnitřním rohu v úrovni jímky. X k východu, Y k moři, Z vzhůru. Rozsah `xyxy` udává dva protilehlé rohy. U krytů je pátá hodnota výška spodního líce, horní je Z 16. Body stojí na podlaze. Rampa vede od středu dolní k horní hraně. [Movement.json](../Design/Movement.json) používá sekundy, stupně a kladnou velikost tíže.

**Výstup.** [Generátor](../Tools/priliv.py) převádí bod i vektor na (−100Y, 100X, 100Z). Azimut od východu přičte k 90° a normalizuje do [−180°, 180°). Sklopení kamery vyjádří záporným pitch. V manifestu jsou již centimetry a čas zůstává v sekundách. Nepřevádět podruhé. Rychlost a zrychlení se také násobí 100.

| Kontrolní vzorek | Výstup v UE |
|---|---|
| S1, střed kapsle | (−400, 500, 496) cm, yaw −180° |
| Píst, střed kapsle na pruhu | (−2800, 5650, 496) cm, yaw −90°, pitch −60° |
| W3, chodidla | (−2800, 4650, 800) cm |
| K10, rozměr boxu v osách UE | 500 × 600 × 1200 cm |
| R1, dolní → horní hrana | (−1900, 1800, 0) → (−1900, 600, 400) cm |
| R3, dolní → horní hrana | (−1200, 4600, 400) → (−2000, 4600, 800) cm |

## Aktualizace geometrie

Po změně dat zavřít editor projektu a zkontrolovat změny v Gitu. Následující příkaz s `-ReplacePriliv` vytvoří celou mapu znovu včetně Player Start. Přepíše ruční změny v této jediné mapě. Stávající materiály zachová. Bez tohoto přepínače generátor odmítne přepsat existující mapu. Předpokládá sestavený editorový cíl a proměnné z [návodu](../README.md).

```powershell
python -B Tools/priliv.py
python -B -m unittest discover -s Tools -v
& "$ue\Binaries\Win64\UnrealEditor-Cmd.exe" $p -run=MakePriliv -ReplacePriliv -unattended -nullrhi -nop4 -NoSound
```

- [Generátor](../Tools/priliv.py) převádí rozsahy na lokální vrcholy a indexy trojúhelníků. [Příkaz editoru](../Source/EternalArena/Bake.cpp) ukládá obsah manifestu do mapy. Neupravovat JSON ve složce Generated ručně.
- [Kolize](../Source/EternalArena/PrilivArena.cpp) používají 33 boxů a čtyři konvexní rampy. Základna a plášť mají sedm dílů, obvod osm, dalšími díly jsou čtyři rampy, deska a 17 krytů včetně T. U boxů jsou poloviční rozsahy `size_cm / 2`. Vrcholy rampy jsou lokální vzhledem ke `center_cm`. R1 a R2 mají po šesti, R3 a R4 po osmi. Průchod pod horními rampami má minimálně 360 cm a pod deskou 760 cm.
- [Výtvarná vrstva](../Source/EternalArena/Station.cpp) má vlastní nekolizní sítě. Při změně půdorysu zkontrolovat především pevně umístěné rysky, dekorace, směry ramp a hrany jímky. Změny samotného vzhledu C++ nevyžadují nový zápis mapy.
- Znovu spustit kontroly podle [testovacího protokolu](Tests.md). Revidovat i ovládání devíti startů a zakrytí výhledů. Python kontroluje strukturu a výpočty, průjezdy v UE zkouší skutečné kolize.

## Referenční pohyb

Číst hodnoty ze stejného manifestu při každém novém běhu. Kapsle má poloměr 42 cm a polovýšku 96 cm, oči jsou 66 cm nad středem. Použít jeden výpočet gravitace −2000 cm/s², žádné druhé přičítání tahu nebo brzdění. Pohyb dělit nejvýše po 1/120 s a také na hranách časovaných vstupů a kontaktů.

- Na zemi posunout rychlost k normalizovanému přání o nejvýše 32 m/s² krát krok, bez přání k nule tempem 28 m/s². Na svahu měřit rychlost po tečně. Z klidu do 8 m/s za 0,25 s po 1 m, brzdná dráha 1,143 m.
- Na novém kontaktu nejprve zpracovat odraz. Držený nebo nejvýše 100 ms starý skok zachová vodorovnou rychlost a nastaví Z rychlost 7 m/s. Po pouhém přeběhu hrany je k dispozici jedna možnost do 60 ms včetně. Skutečný odraz včetně Pístu tuto toleranci spotřebuje. Nepřevzít znovu kontakt ze stejného kroku. Při souběhu dát přednost platnému Pístu a zrušit uložený skok. To je návrh pro první test.
- Ve vzduchu přičíst ve směru jednotkového vstupu u nejvýše `min(9 Δt, max(0, 8 − v·u))` m/s, poté omezit vodorovnou velikost na 12. Bez směru nepřidávat. Do kontaktu integrovat Z jako `vz Δt − 10 Δt²` v metrech. V enginu kontrolovat celou dráhu kapsle, po střetu dořešit zbývající čas.
- Píst lze aktivovat na zemi při sklopení alespoň 55°, s více než 8 zdraví, dvěma náložemi a po uplynutí 0,95 s od použití. Odečíst 8 zdraví a dvě nálože, přepsat rychlost na 9,25 m/s po azimutu a 14,5 m/s vzhůru. Při pohledu kolmo dolů držet poslední azimut. Prvních 150 ms ignorovat řízení. Neplatný pokus pouze cvakne.

## Co odhalil výpočet

**R1.** Bezpečná vzdálenost ze značky (8 / 15,5) k Y 22,5 je 7 m. Stejnou výšku má hráč po 0,70 s. Minimální vodorovná rychlost pro tento cíl je 10 m/s. Při 8 m/s je v tu chvíli nad šikmou plochou na Y 21,1. Skutečný další kontakt závisí na řešení hrany. Tolerance dovoluje i pozdější odraz, proto při měření vždy uložit skutečné místo odlepení.

**Řetězení z klidu.** Start 5 běží 0,25 s k jihu, skáče z (7,580737 / 8,55). Prvních 0,25 s letu držet směr 41,8103°, dalších 0,25 s směr 138,1897° a posledních 0,20 s žádný směrový vstup. Jde o výsledné směry vstupu ve světě. Dvě opačné boční složky se vyruší a každá přidá 1,5 m/s k jihu. Dotyk nastane na (8 / 15,5) při 11 m/s. S požadavkem 90 ms před dopadem naváže druhý skok a bez řízení skončí na (8 / 23,2). Toto je opakovatelné testovací zadání, nikoli povinný rytmus hráče.

**Píst.** Bez řízení od X 56,5 je přelet na W3 dlouhý 1,079 s. Vrchol chodidel je Z 9,256 m, rezerva při přiblížení k hraně přibližně 1,21 m, dopad X 46,515 m. Čas 1,64 s z W1 v návrhu předpokládá již rozběhnutého hráče. Při startu 6 z klidu očekávat asi 1,77 s. Severní obchůzka trvá nejméně 6,43 s v ustáleném běhu bez ztrát v zatáčkách.

**Výhled.** Z očí na W3 k očím u B1 narazí paprsek nejprve na horní líc ochozu při X 42,349 m a dále na T při X 42. Návrh uváděl pouze turbínu. Výhled zůstává zavřený. W3 → W1 je volný, W3 → S3 přeruší K15 a W4 → B2 blok K8.

**Rozsah kontrol.** Testy sledují spojitost opory na osách, průniky těles, rozměry a uzavření konvexních sítí, vybrané průjezdy a vzorky letu. Neřeší přesný zaoblený kontakt kapsle s hranou, chování při skluzu po stěně, vnímání rychlosti, síť ani výkon. Časy smyček jsou délky dělené rychlostí. Hodnoty 60/120/240 v Pythonu označují rozdělení kroků modelu, skutečné FPS změří až hra.
