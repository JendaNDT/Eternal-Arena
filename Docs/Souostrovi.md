# Souostroví • návrh mapy z plovoucích ostrovů

[Plán po verzi 0.3](Plan.md) · [Zásady návrhu map](Zasady-map.md) · [Data návrhu](../Design/Souostrovi.json) · [Arzenál a stojany 0.3](Arsenal.md)

Ostrovy ve třech výškách nad prázdnem. Mezi nimi vedou jen skoky, úzké lávky a schody z malých plošin. Pád je smrt. Mapa nemá žádný časovač ani spínač, jejím zvláštním prvkem je prázdno samo. Pro 2 až 8 hráčů. Jde o návrh. Žádný nástroj ani kód tato data zatím nečte.

![Celek](Nahledy/Souostrovi-celek.jpg)

![Půdorys](Nahledy/Souostrovi-shora.jpg)

Soubor [Souostrovi-3D.html](Nahledy/Souostrovi-3D.html) je otáčivý model. Potřebuje připojení k internetu kvůli knihovně three.js. Hra ho nepoužívá.

## Rozvržení

Půdorys 72 × 56 m, bez stěn a bez podlahy. Pod úrovní −6 m hráč umírá. Souřadnice v metrech od severozápadního rohu na východ a na jih.

| Část | Výška | Popis |
|---|---:|---|
| Střed | 4 | Ostrov 12 × 12 m se dvěma sloupy. Uzel obou smyček |
| Západní ostrov | 4 | Velký, 14 × 16 m, s krytem. Píst |
| Východní ostrovy | 4 | Dva menší, 10 × 7 m, s mezerou 2 m. Píst |
| Čtyři křídla | 4 | Ostrovy 14 × 12 m v rozích, na každém rampa do 8 m |
| Kameny | 4 | Malé plošiny mezi středem a ostatními ostrovy |
| Severní a jižní dolní ostrov | 0 | Hřeben na severu, brnění 50 na jihu |
| Schody | 1, 2, 3 | Plošiny 2 × 2 m z dolních ostrovů ke křídlům |
| Severní a jižní horní ostrov | 8 | Malý, 4 × 6 m. Vřeteno na severu, brnění 25 na jihu |

Dvě smyčky, západní a východní, se potkávají ve středu. Každý ostrov má aspoň dvě spojení.

## Skoky

| Spojení | Mezera | Kdo ji zvládne |
|---|---:|---|
| Střed ↔ kámen ↔ ostrov | 3 m | Každý |
| Křídlo ↔ ostrov vedle lávky | 4 m | Každý. Lávka široká 2 m je jistější, ale užší |
| Střed → dolní ostrov | seskok o 4 m | Každý, jednosměrně |
| Dolní ostrov → křídlo | tři schody po 1 m | Každý, ale pomalu a na očích |
| Rampa → horní ostrov | 7 m ve výšce 8 m | Jen s rychlostí od 10 m/s. Kdo nedoskočí, padá |
| Kámen u středu → horní ostrov | odraz Pístem | Za 8 zdraví a dvě nálože |

## Orientace

Mapa je záměrně nesouměrná, aby se v ní dalo vyznat.

- Na severovýchodním křídle stojí maják vysoký 14 m, viditelný z každého ostrova.
- Severní křídla svítí modře, jižní oranžově.
- Západ je jeden velký ostrov s krytem, východ dva malé.
- Sever má nahoře Vřeteno a dole Hřeben, jih nahoře malé brnění a dole velké.

## Proč to má bavit

- Každý skok je rozhodnutí. Ve vzduchu se nedá krýt a vlna Pístu shodí soupeře do prázdna.
- Vřeteno je za nejtěžším skokem mapy a horní ostrov nemá kryt. Dva sloupy na středu a kryt na západě lámou jeho výhled.
- Velké brnění leží dole. Dolů je to okamžik, nahoru tři pomalé skoky po schodech.
- Znalost toho, které mezery dám při jaké rychlosti, odděluje začátečníka od zkušeného.

## Poznámky k implementaci

- V simulaci není nic nového. Pád pod mapu už existuje, jen s jinou hranicí.
- Generátor mapy potřebuje ostrovy se spodní i horní plochou a halu bez stěn. V datech je to `plats_xyxyzz` a `arena.void`.
- Smrt pádem do 3 s od zásahu soupeře se počítá střelci.
- Boti potřebují v grafu tras hrany se skokem a nejmenší potřebnou rychlostí.
- Výchozí starty pro zápas dvou hráčů jsou na západním ostrově a na jižním z východních.

## Navržené zkoušky

| Scéna | Očekávání |
|---|---|
| Skok ze středu na kámen při 8 m/s | Dopad na kámen |
| Skok z rampy na horní ostrov při 8 m/s | Pád, ztráta života |
| Tentýž skok při 10,5 m/s | Dopad na horní ostrov |
| Odraz Pístem z kamene u středu | Dopad na horní ostrov, zdraví sníženo o 8 |
| Výstup po schodech z dolního ostrova | Tři skoky, dosažení křídla |
| Odhoz vlnou z okraje ostrova, pád | Bod pro střelce |

## K odladění hraním

- Zda otevřená mapa nenahrává Vřetenu víc, než sloupy vyrovnají.
- Podíl smrtí pádem. Má být znát, ne převládat.
- Mezera 7 m k Vřetenu. Může být příliš těžká, nebo po naučení příliš snadná.
