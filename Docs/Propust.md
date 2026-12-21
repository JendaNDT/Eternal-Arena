# Propust • návrh souměrné mapy pro vlajky

[Plán po verzi 0.3](Plan.md) · [Data návrhu](../Design/Propust.json) · [Společná pravidla pohyblivých kolizí](Pohyblive-kolize.md) · [Arzenál a stojany 0.3](Arsenal.md)

Dvě základny na koncích dlouhé haly dělí přepážka se dvěma vraty. Horní vrata jsou na lávce v 8 m, dolní v kanálu v 0 m. Otevřená jsou vždy jen jedna. Mapa je určená pro mód Capture the Flag z verze 0.8. Jde o návrh. Žádný nástroj ani kód tato data zatím nečte.

![Horní cesta otevřená](Nahledy/Propust-horni.jpg)

![Dolní cesta otevřená](Nahledy/Propust-dolni.jpg)

Soubor [Propust-3D.html](Nahledy/Propust-3D.html) je otáčivý model. Potřebuje připojení k internetu kvůli knihovně three.js. Hra ho nepoužívá.

## Cyklus

Jeden oběh trvá 90 s.

| Fáze | Délka | Horní vrata | Dolní vrata |
|---|---:|---|---|
| Horní cesta | 45 s, posledních 5 s varování | Otevřená | Zavřená |
| Dolní cesta | 45 s, posledních 5 s varování | Zavřená | Otevřená |

Přepážka jinak halu dělí úplně. Mezi základnami tedy vede v každém okamžiku právě jedna cesta.

## Rozvržení

Půdorys 96 × 40 m, strop 16 m. Mapa je zrcadlově souměrná podle osy x = 48. Souřadnice v metrech od severozápadního rohu na východ a na jih.

| Část | Rozsah (x / y) | Výška | Poznámka |
|---|---|---:|---|
| Západní a východní základna | 0 až 20 a 76 až 96 / celá hloubka | 4 | Vlajka, starty týmu, Píst, brnění 25 |
| Kanál | 20 až 76 / celá hloubka | 0 | Šest krytů, Hřebeny, zdraví, munice |
| Lávka | 20 až 76 / 16 až 24 | 8 | Dvě Vřetena. Bez krytu |
| Přepážka | 47 až 49 / celá hloubka | ke stropu | Pevná, s otvory pro vrata |
| Horní vrata | 47 až 49 / 16 až 24 | 8 až 16 | Pohyblivá |
| Dolní vrata | 47 až 49 / 8 až 32 | 0 až 4 | Pohyblivá |
| Rampy 4 → 0 | dvě z každé základny do kanálu | | Pevné |
| Rampy 4 → 8 | jedna z každé základny na lávku | | Pevné, šířka 8 m |

Vlajky stojí 86 m od sebe. Běh 8 m/s tuto vzdálenost urazí zhruba za 11 s, řetězením skoků rychleji. Stojany a starty jsou v [datech](../Design/Propust.json).

## Navržená pravidla vlajek

- Vlajku soupeře sebereš dotykem a neseš ji viditelně.
- Bod získáš donesením na vlastní stanoviště, pokud je tam tvoje vlajka.
- Po vyřazení nosiče vlajka zůstane ležet. Vrátí se dotykem hráče jejího týmu nebo sama po 20 s.
- Hraje se na tři body nebo na čas.

## Proč to má bavit

- Nosič musí časovat útěk. Cesta, kterou přišel, může být při návratu zavřená, a druhá vede o patro jinde.
- Horní cesta je krátká a přímá, ale bez krytu a pod palbou z obou základen. Dolní je širší a má kryty, ale útočníci jsou v ní pod obránci.
- Pět sekund před přepnutím se obrana i útok přesouvají na druhé patro. Kdo se přesune dřív, má výhodu.
- Zavřená vrata zastaví i střelbu. Obránce má na chvíli jen jeden směr, který musí hlídat.

## Poznámky k implementaci

- Dva pohyblivé díly, dva stavy, podle [společných pravidel](Pohyblive-kolize.md). Horní vrata se při otevření zvednou ke stropu, dolní sjedou do podlahy.
- Vrata jsou tlustá 2 m. Hráč v jejich půdorysu při zavření má na bližší stranu nejvýš 1 m a je odsunut.
- Ležící vlajka v půdorysu vrat se při zavření odsune stejným pravidlem jako hráč.
- Starty jsou rozdělené podle týmu, sedm na každé straně.
- Boti potřebují trasy pro oba stavy a role: útok, obrana, doprovod nosiče.

## Navržené zkoušky

| Scéna | Očekávání |
|---|---|
| Běh po lávce při otevřených horních vratech | Průchod na druhou stranu |
| Tentýž běh při zavřených | Zastavení o vrata |
| Běh kanálem v obou stavech | Průchod jen při otevřených dolních vratech |
| Střelba skrz zavřená vrata | Zásah neprojde |
| Hráč v půdorysu vrat při zavření | Odsun na bližší stranu |
| Ležící vlajka v půdorysu vrat při zavření | Odsun, vlajka zůstává dosažitelná |
| Souměrnost dat | Každý stojan a start má zrcadlový protějšek |

## K odladění hraním

- Délka fáze 45 s proti době běhu mezi vlajkami.
- Zda jediná otevřená cesta nevede k zácpě u vrat. Pojistkou může být třetí, pomalá cesta, která je otevřená vždy.
- Počet hráčů. Mapa je navržená pro 3 proti 3 až 4 proti 4.
