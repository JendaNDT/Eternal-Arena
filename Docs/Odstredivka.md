# Odstředivka • návrh mapy s proměnlivou tíží

[Plán po verzi 0.3](Plan.md) · [Data návrhu](../Design/Odstredivka.json) · [Parametry pohybu](../Design/Movement.json)

Obytný prstenec stanice vytváří tíži rotací. Kvůli přistávání lodí pravidelně brzdí a tíže na chvíli klesne. Geometrie se nemění, mění se pouze tíže, světlo a zvuk. Jde o návrh. Žádný nástroj ani kód tato data zatím nečte.

![Plný chod, celek](Nahledy/Odstredivka-plny-chod.jpg)

![Volnoběh, pohled z osy](Nahledy/Odstredivka-volnobeh.jpg)

Soubor [Odstredivka-3D.html](Nahledy/Odstredivka-3D.html) je otáčivý model. Otevři ho v prohlížeči s připojením k internetu, knihovnu three.js si stahuje ze sítě. Hra ho nepoužívá.

## Cyklus

Jeden oběh trvá 100 s.

| Fáze | Délka | Tíže | Signál |
|---|---:|---:|---|
| Plný chod | 60 s | 20 m/s² | Studené světlo, hvězdy za okny se míhají |
| Brzdění | 5 s | 20 m/s² | Oranžové blikání, hukot klesá, pět tónů |
| Volnoběh | 30 s | 5,5 m/s² | Oranžové nouzové světlo, hvězdy stojí, vznáší se prach |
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

## Rozvržení

Půdorys 64 × 64 m, strop 16 m. Souřadnice v metrech od severozápadního rohu na východ a na jih, stejně jako u Přílivu.

| Část | Rozsah (x / y) | Výška | Poznámka |
|---|---|---:|---|
| Obvod | pás 10 m podél stěn | 0 | Starty, Hřeben, munice |
| Galerie | 10 až 54, mimo šachtu | 4 | Oba Písty |
| Šachta | 20 až 44 | bez dna | Pád je smrt |
| Sloup | 30 až 34 | 4 | Brnění 50 |
| Lávka | 31 až 33 / 20 až 30 | 4 | Jediná cesta na sloup za plného chodu |
| Věže | čtyři rohy galerie, 8 × 8 m | 8 | Brnění 25 na dvou z nich |
| Osa | rám 18 až 46, šířka 3 m | 12 | Vřeteno. Bez krytu a bez zdraví |
| Rampy 0 → 4 | čtyři, uprostřed stran, 8 × 6 m | | |
| Rampy 4 → 8 | čtyři, k věžím, 8 × 4 m | | |

### Předměty

| Stojan | Pozice (x / y / z) | Obsah |
|---|---|---|
| W1, W2 | 14 / 32 / 4 · 50 / 32 / 4 | Píst |
| W3 | 32 / 44,5 / 12 | Vřeteno |
| W4, W5 | 5 / 5 / 0 · 59 / 59 / 0 | Hřeben |
| B1 | 32 / 32 / 4 | +50 brnění |
| B2, B3 | 50 / 14 / 8 · 14 / 50 / 8 | +25 brnění |
| H1, H2 | 59 / 5 / 0 · 5 / 59 / 0 | +25 zdraví |
| H3, H4 | 32 / 13 / 4 · 32 / 51 / 4 | +25 zdraví |
| M1 až M4 | 20 / 5 / 0 · 44 / 59 / 0 · 5 / 44 / 0 · 59 / 20 / 0 | Munice |

Časy obnovy a obsah stojanů se přebírají z [arzenálu 0.3](Arsenal.md). Rozmístění je první odhad.

## Proč to má bavit

- Mezera mezi galerií a sloupem je 10 m. Za plného chodu doskočí rychlý hráč nejvýš 8,4 m, takže k velkému brnění vede jen úzká lávka. Odraz Pístem mezeru překoná (asi 13 m) a je to placená zkratka za 8 zdraví a dvě nálože.
- Za volnoběhu se šachta dá přeskočit. Skok při 8 m/s ale dopadne po 20,4 m, tedy za sloup a před protější galerii. Na celou šachtu je potřeba rozběh přes 9,4 m/s, jinak přes sloup.
- Kdo je nad šachtou ve chvíli návratu tíže, spadne. Čtení odpočtu je dovednost.
- Osa s Vřetenem je dostupná jen za volnoběhu skokem z věže. Dolů se dá kdykoli seskočit.
- Hráč ve vzduchu letí 2,5 s po čitelné dráze. Za volnoběhu proto vládnou přesné zbraně a výbuchy o podlahu ztrácejí smysl. Za plného chodu je to naopak.
- Vlna Pístu odhodí soupeře za volnoběhu zhruba na 11 m. Shození do šachty se stává hlavní taktikou.

## Poznámky k implementaci

- Fáze se počítá z čísla serverového kroku. Do paketu nic nepřibývá.
- Tíži berou klient i server podle kroku, ve kterém se vstup simuluje. Při přepočtu nepotvrzených vstupů po opravě musí klient použít tíži jejich kroků, ne aktuální.
- Zásahy ani kompenzace odezvy se nemění, geometrie stojí.
- Střely Pístu, kotouč a šipka na tíži nereagují a letí rovně jako dosud.
- Do dat mapy přibývá blok `gravity_cycle`. Generátor [priliv.py](../Tools/priliv.py) zná jen tvary Přílivu, pro tuto mapu potřebuje zobecnit na plošiny, rampy a šachtu.
- Dno šachty neexistuje, platí `kill_below`.

## Navržené zkoušky

| Scéna | Očekávání |
|---|---|
| Skok z místa v obou fázích | Vrchol 122,5 cm a 445,5 cm |
| Skok z hrany galerie při 8 m/s, plný chod | Pád do šachty, ztráta života |
| Skok z hrany galerie při 10,2 m/s, volnoběh | Dopad na protější galerii |
| Návrat tíže během letu nad šachtou | Klient i server se shodnou na dráze, oprava do běžné tolerance |
| Skok z věže na osu za volnoběhu | Dopad na rám ve 12 m |
| Vlna Pístu za volnoběhu | Posun soupeře přibližně 11 m |

## K odladění hraním

- Hodnota nízké tíže. Může působit příliš plovoucím dojmem.
- Poměr 60 : 30 s. Volnoběh má být událost, ne polovina zápasu.
- Zda osa nedává příliš silný přehled. Pojistkou je chybějící kryt a zdraví.
- Rozmístění stojanů a startů.
