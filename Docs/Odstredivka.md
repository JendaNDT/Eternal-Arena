# Odstředivka • návrh mapy s proměnlivou tíží

[Plán po verzi 0.3](Plan.md) · [Data návrhu](../Design/Odstredivka.json) · [Parametry pohybu](../Design/Movement.json)

Tíži v hale vytváří velký setrvačník pod šachtou. Pravidelně brzdí a tíže na chvíli klesne. Kolem haly vede vnější plášť, kam setrvačník nedosáhne, takže je tam tíže nízká pořád. Geometrie se nemění, mění se pouze tíže, světlo a zvuk. Pro 4 až 8 hráčů. Jde o návrh. Žádný nástroj ani kód tato data zatím nečte.

![Plný chod, celek](Nahledy/Odstredivka-plny-chod.jpg)

![Půdorys](Nahledy/Odstredivka-shora.jpg)

![Volnoběh, šachta a setrvačník](Nahledy/Odstredivka-volnobeh.jpg)

![Vnější plášť, rozbitá lávka](Nahledy/Odstredivka-plast.jpg)

Soubor [Odstredivka-3D.html](Nahledy/Odstredivka-3D.html) je otáčivý model. Otevři ho v prohlížeči s připojením k internetu, knihovnu three.js si stahuje ze sítě. Hra ho nepoužívá.

## Co je nové proti prvnímu návrhu

- Půdorys vzrostl z 64 × 64 m na 96 × 80 m, tedy z 4 096 na 7 680 m² (asi 1,9×). Běh po delší straně trvá 12 s místo 8 s.
- Původní hala zůstala beze změny rozměrů, jen se posunula o 16 m na východ a 8 m na jih. Její mezery jsou spočítané na délku skoku.
- Přibyl vnější plášť se čtyřmi odlišnými stranami, šest průchodů, osm stojanů a šest startů.
- Tíže nově závisí i na místě, nejen na čase.
- Rotující prstenec nahradil setrvačník. Do rotující haly by nešly udělat pevné dveře z pláště.

## Cyklus

Platí jen v hale. Na plášti je vždy 5,5 m/s².

Jeden oběh trvá 100 s.

| Fáze | Délka | Tíže | Signál |
|---|---:|---:|---|
| Plný chod | 60 s | 20 m/s² | Studené světlo, setrvačník se točí |
| Brzdění | 5 s | 20 m/s² | Oranžové blikání, hukot klesá, pět tónů |
| Volnoběh | 30 s | 5,5 m/s² | Oranžové nouzové světlo, setrvačník stojí, vznáší se prach |
| Roztáčení | 5 s | náběh na 20 m/s² během posledních 1,5 s | Blikání, hukot stoupá, dunivý ráz |

## Co tíže dělá s pohybem

Spočítáno z [Movement.json](../Design/Movement.json): skok 7 m/s, běh 8 m/s, strop vodorovné rychlosti 12 m/s, odraz Pístem 14,5 m/s vzhůru.

| | Plný chod | Volnoběh |
|---|---:|---:|
| Výška skoku | 1,23 m | 4,45 m |
| Doba ve vzduchu | 0,70 s | 2,55 s |
| Délka skoku při 8 m/s | 5,6 m | 20,4 m |
| Délka skoku při 12 m/s | 8,4 m | 30,5 m |
| Odraz Pístem do výšky | 5,3 m | 19,1 m, omezí ho strop |

Hodnota 5,5 m/s² je nejnižší tíže, při které skok spolehlivě vynese o jedno patro (4 m).

Tabulka platí pro halu. Sloupec Volnoběh zároveň popisuje pohyb na plášti v kterékoli fázi.

## Rozvržení

Půdorys 96 × 80 m, strop 16 m i nad pláštěm. Souřadnice v metrech od severozápadního rohu na východ a na jih, stejně jako u Přílivu. Pod úrovní −6 m hráč umírá.

### Hala

| Část | Rozsah (x / y) | Výška | Poznámka |
|---|---|---:|---|
| Obvod | 16 až 80 / 8 až 72, pás 10 m podél stěn | 0 | Starty, Hřeben, munice |
| Galerie | 26 až 70 / 18 až 62, mimo šachtu | 4 | Oba Písty |
| Šachta | 36 až 60 / 28 až 52 | bez dna | Pád je smrt |
| Sloup | 46 až 50 / 38 až 42 | 4 | Brnění 50 |
| Lávka | 47 až 49 / 28 až 38 | 4 | Jediná cesta na sloup za plného chodu |
| Věže | čtyři rohy galerie, 8 × 8 m | 8 | Brnění 25 na dvou z nich |
| Osa | rám 34 až 62 / 26 až 54, šířka 3 m | 12 | Vřeteno. Bez krytu a bez zdraví |
| Rampy 0 → 4 | čtyři, uprostřed stran, 8 × 6 m | | |
| Rampy 4 → 8 | čtyři, k věžím, 8 × 4 m | | |

### Plášť

| Strana | Rozsah (x / y) | Charakter | Lákadlo |
|---|---|---|---|
| Západ, dok | 0 až 16 / 0 až 80 | Přistavená loď 7 × 20 m. Dá se proběhnout i chodit po střeše ve 4 m. Čtyři bedny | Hřeben v lodi |
| Sever, rozbitá lávka | 16 až 80 / 0 až 8 | Chybí 16 m podlahy. Uprostřed mezery je ostrůvek 4 × 4 m | Brnění 50 na ostrůvku |
| Východ, antény | 80 až 96 / 0 až 80 | Dvě plošiny a mezi nimi ostrov ve 4 m. Solární panely jako kryt, vysoká anténa | Píst na ostrově |
| Jih, tunel | 16 až 80 / 72 až 80 | Krytý tunel dlouhý 32 m s otvorem ve střeše. Po střeše se chodí | Zdraví v tunelu, brnění 25 na střeše |

Zábradlí vysoké 1,2 m je jen na části okraje. Kde chybí, dá se spadnout do prázdna.

### Průchody

| Průchod | Kde | Výška otvoru | Kdo projde |
|---|---|---|---|
| Čtyři dveře | po jedněch na každé straně, šířka 6 m, mimo střed | 0 až 4 | Každý, kdykoli |
| Dva poklopy | uprostřed západní a východní stěny, šířka 6 m | 4 až 10,5 | Z pláště kdykoli. Z haly jen za volnoběhu nebo odrazem Pístem |

### Předměty

| Stojan | Pozice (x / y / z) | Obsah |
|---|---|---|
| W1, W2 | 30 / 40 / 4 · 66 / 40 / 4 | Píst |
| W3 | 48 / 52,5 / 12 | Vřeteno |
| W4, W5 | 21 / 13 / 0 · 75 / 67 / 0 | Hřeben |
| W6 | 6,5 / 36 / 0 | Hřeben, v lodi |
| W7 | 86 / 41 / 4 | Píst, na ostrově s anténou |
| B1 | 48 / 40 / 4 | +50 brnění |
| B2, B3 | 66 / 22 / 8 · 30 / 58 / 8 | +25 brnění |
| B4 | 48 / 3 / 0 | +50 brnění, na ostrůvku |
| B5 | 34 / 76,5 / 4 | +25 brnění, na střeše tunelu |
| H1, H2 | 75 / 13 / 0 · 21 / 67 / 0 | +25 zdraví |
| H3, H4 | 48 / 21 / 4 · 48 / 59 / 4 | +25 zdraví |
| H5, H6 | 44 / 76,5 / 0 · 88 / 7 / 0 | +25 zdraví |
| M1 až M4 | 36 / 13 / 0 · 60 / 67 / 0 · 21 / 52 / 0 · 75 / 28 / 0 | Munice |
| M5, M6 | 90 / 70,5 / 0 · 7 / 73 / 0 | Munice |

Časy obnovy a obsah stojanů se přebírají z [arzenálu 0.3](Arsenal.md). Rozmístění je první odhad.

## Proč to má bavit

- Mezera mezi galerií a sloupem je 10 m. Za plného chodu doskočí rychlý hráč nejvýš 8,4 m, takže k velkému brnění vede jen úzká lávka. Odraz Pístem mezeru překoná (asi 13 m) a je to placená zkratka za 8 zdraví a dvě nálože.
- Za volnoběhu se šachta dá přeskočit. Skok při 8 m/s ale dopadne po 20,4 m, tedy za sloup a před protější galerii. Na celou šachtu je potřeba rozběh přes 9,4 m/s, jinak přes sloup.
- Kdo je nad šachtou ve chvíli návratu tíže, spadne. Čtení odpočtu je dovednost.
- Osa s Vřetenem je dostupná jen za volnoběhu skokem z věže. Dolů se dá kdykoli seskočit.
- Hráč ve vzduchu letí 2,5 s po čitelné dráze. Za volnoběhu proto vládnou přesné zbraně a výbuchy o podlahu ztrácejí smysl. Za plného chodu je to naopak.
- Vlna Pístu odhodí soupeře za volnoběhu zhruba na 11 m. Shození do šachty se stává hlavní taktikou.

- Dveře mezi halou a pláštěm mění pravidla pohybu. Kdo za plného chodu vyskočí ven, letí 20 m. Kdo skočí dovnitř, spadne po pár metrech.
- Za volnoběhu platí všude stejná tíže a otevřou se i poklopy z haly ven. Mapa se na 30 s propojí v jeden celek.
- Rozbitou lávku přeletíš běžným skokem. Pro brnění na ostrůvku musíš skok přibrzdit a dopadnout na 4 metry uprostřed prázdna.
- Plášť je delší cesta kolem haly, ale vlna Pístu tam soupeře pošle přes okraj. Loď a tunel jsou naopak těsné a patří Hřebenu.

## Poznámky k implementaci

- Fáze se počítá z čísla serverového kroku. Do paketu nic nepřibývá.
- Tíži berou klient i server podle kroku, ve kterém se vstup simuluje, a podle polohy chodidel na začátku pohybového kroku. Uvnitř `core_xyxy` platí cyklus, jinde hodnota `outside`. Při přepočtu nepotvrzených vstupů po opravě musí klient použít tíži jejich kroků, ne aktuální.
- Zásahy ani kompenzace odezvy se nemění, geometrie stojí.
- Střely Pístu, kotouč a šipka na tíži nereagují a letí rovně jako dosud.
- Stojanů je 24, kód a přenos jich znají 16 (`Sites` v [Duel.h](../Source/EternalArena/Duel.h)). Každý další zabere ve snímku hráčů asi 6 B, osm tedy 48 B. Z naměřených 1 136 B by bylo zhruba 1 184 B při limitu 1 200 B. Je to odhad ze zápisu, ne měření, a rezerva je malá.
- Plášť nemá vnější stěnu. Hala potřebuje obvod bez stěn (`arena.void`) stejně jako Souostroví.
- Do dat mapy přibývají bloky `gravity_cycle` a `gravity_zones`. Generátor [priliv.py](../Tools/priliv.py) zná jen tvary Přílivu, pro tuto mapu potřebuje zobecnit na plošiny, rampy a šachtu.
- Dno šachty neexistuje, platí `kill_below`.

## Navržené zkoušky

| Scéna | Očekávání |
|---|---|
| Skok z místa v obou fázích | Vrchol 122,5 cm a 445,5 cm |
| Skok z hrany galerie při 8 m/s, plný chod | Pád do šachty, ztráta života |
| Skok z hrany galerie při 10,2 m/s, volnoběh | Dopad na protější galerii |
| Návrat tíže během letu nad šachtou | Klient i server se shodnou na dráze, oprava do běžné tolerance |
| Skok z věže na osu za volnoběhu | Dopad na rám ve 12 m |
| Skok z rozbité lávky při 8 m/s, plný chod | Dopad na druhou stranu, asi 20,4 m |
| Tentýž skok při 3 m/s ve směru ostrůvku | Dopad na ostrůvek |
| Skok ze střechy lodi do západního poklopu | Průlet do haly, za plného chodu tíže za stěnou vzroste |
| Skok z haly do poklopu | Za volnoběhu dosáhne, za plného chodu ne |
| Průběh dveřmi v obou směrech při plném chodu | Klient i server se shodnou na dráze |
| Vlna Pístu za volnoběhu | Posun soupeře přibližně 11 m |

## K odladění hraním

- Hodnota nízké tíže. Může působit příliš plovoucím dojmem.
- Poměr 60 : 30 s. Volnoběh má být událost, ne polovina zápasu.
- Zda osa nedává příliš silný přehled. Pojistkou je chybějící kryt a zdraví.
- Rozmístění stojanů a startů. Některé původní starty v hale na sebe přímo vidí, což odporuje [zásadám](Zasady-map.md).
- Podíl pádů z pláště. Když jich bude moc, pomůže delší zábradlí.
- Zda se hráči na větší mapě potkávají dost často. Ve dvou bude nejspíš prázdná.
