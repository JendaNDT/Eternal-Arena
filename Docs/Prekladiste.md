# Překladiště • návrh mapy s přestavovanými kontejnery

[Plán po verzi 0.3](Plan.md) · [Data návrhu](../Design/Prekladiste.json) · [Společná pravidla pohyblivých kolizí](Pohyblive-kolize.md) · [Arzenál a stojany 0.3](Arsenal.md)

Nákladní dok se dvěma rampami ve 4 m a dvorem mezi nimi. Jeřáby ve dvoře přestavují šest kontejnerů mezi třemi rozestaveními. Kontejner je vysoký stejně jako dok, takže řada kontejnerů tvoří most přes dvůr. Jde o návrh. Žádný nástroj ani kód tato data zatím nečte.

![Rozestavení A](Nahledy/Prekladiste-A.jpg)

![Rozestavení B](Nahledy/Prekladiste-B.jpg)

![Rozestavení C](Nahledy/Prekladiste-C.jpg)

Soubor [Prekladiste-3D.html](Nahledy/Prekladiste-3D.html) je otáčivý model. Potřebuje připojení k internetu kvůli knihovně three.js. Hra ho nepoužívá.

## Cyklus

Každé rozestavení trvá 60 s, z toho posledních 5 s běží varování. Celý oběh A → B → C trvá 180 s.

| Rozestavení | Cesta mezi doky horem | Dvůr |
|---|---|---|
| A | Souvislý most na západě (x 18 až 22) | Tři volně stojící kontejnery jako kryt |
| B | Souvislý most na východě (x 50 až 54) | Tři kryty na západě a uprostřed |
| C | Žádný most. Čtyři mola a ostrov uprostřed | Průchody mezi moly |

V rozestavení C se dá přejít horem přes ostrov. Na východě dvěma skoky po 4 m, které zvládne každý. Na západě dvěma skoky po 6 m, na které je potřeba rychlost nad 8,6 m/s.

## Rozvržení

Půdorys 72 × 56 m, strop 16 m. Souřadnice v metrech od severozápadního rohu na východ a na jih.

| Část | Rozsah (x / y) | Výška | Poznámka |
|---|---|---:|---|
| Severní a jižní dok | celá šířka / 0 až 10 a 46 až 56 | 4 | Starty, Písty, zdraví, munice |
| Dvůr | celá šířka / 10 až 46 | 0 | Brnění 50, Hřebeny |
| Kontejnery | šest, 4 × 12 m | 0 až 4 | Pohyblivé, chodí se po nich |
| Jeřábová lávka | 6 až 66 / 26 až 30 | 8 | Vřeteno uprostřed |
| Věže jeřábu | západní a východní stěna | 8 | Brnění 25 |
| Rampy 0 → 4 | dvě u stěn, dvě podél doků | | Pevné |
| Rampy 4 → 8 | z doků na věže | | Pevné |

Tři kontejnery za sebou měří 36 m, přesně jako šířka dvora. Proto jejich řada spojí oba doky. Polohy pro všechny stavy jsou v [datech](../Design/Prekladiste.json).

## Proč to má bavit

- Stejné místo je jednou chodba, jednou zeď a jednou most. Znalost tří rozestavení a toho, které přijde, je hlavní dovednost.
- Most je nejkratší cesta mezi doky, ale je úzký (4 m) a vidět z lávky.
- Kontejner je i výtah: z jeho střechy dosáhne odraz Pístem na jeřábovou lávku (4 + 5,3 m proti 8 m).
- Velké brnění leží ve dvoře na místě, které žádný kontejner nikdy nezakryje, ale kryty kolem něj se mění.
- Kdo stojí na kontejneru, když odjíždí, spadne do dvora.

## Poznámky k implementaci

- Šest pohyblivých dílů, tři stavy, podle [společných pravidel](Pohyblive-kolize.md).
- Půdorys kontejneru je 4 × 12 m. Hráč uprostřed budoucího půdorysu má na nejbližší stranu 2 m, tedy víc než 1,5 m, a je vyřazen. Varovný obrys na podlaze musí být proto dobře vidět.
- Všechny stojany a starty jsou ověřené proti všem třem stavům. Žádný neleží v kvádru ani do půl metru od něj.
- Rampy podél doků končí ve 4 m vedle hrany doku a na dok se z nich přechází bokem.
- Rampy na věže začínají ve 4 m a ve dvoře pod nimi je volno. V datech jsou jako klíny od 4 m výš.

## Navržené zkoušky

| Scéna | Očekávání |
|---|---|
| Běh přes most v A ze severního doku na jižní | Souvislý přechod ve 4 m |
| Tentýž běh v B | Pád do dvora u prvního chybějícího kontejneru |
| Přechod přes ostrov v C na východě | Dva skoky po 4 m |
| Přechod přes ostrov v C na západě při 8 m/s | Pád do dvora |
| Stání na kontejneru při přepnutí | Pád, zdraví beze změny |
| Stání uprostřed budoucího půdorysu | Vyřazení |
| Odraz Pístem ze střechy kontejneru pod lávkou | Dopad na lávku v 8 m |

## K odladění hraním

- Délka rozestavení. Šedesát sekund má stačit na to, aby se dalo naučit a využít.
- Zda vyřazení v budoucím půdorysu není příliš přísné. Mírnější varianta je vynést hráče na střechu.
- Zda rozestavení C není příliš uzavřené pro hru ve dvou.
