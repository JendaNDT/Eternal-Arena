# Poplach • návrh mapy s výbojem spouštěným hráčem

[Plán po verzi 0.3](Plan.md) · [Zásady návrhu map](Zasady-map.md) · [Data návrhu](../Design/Poplach.json) · [Arzenál a stojany 0.3](Arsenal.md)

Uprostřed haly je na mostě tlačítko. Kdo ho stiskne, spustí odpočet, po kterém halou projde výboj. Přežije jen ten, kdo stojí v jednom ze dvou krytů. Odpočet se dá zrušit pojistkou. Kolize se nemění. Pro 2 až 8 hráčů. Jde o návrh. Žádný nástroj ani kód tato data zatím nečte.

![Klid](Nahledy/Poplach-klid.jpg)

![Výboj](Nahledy/Poplach-vyboj.jpg)

Soubor [Poplach-3D.html](Nahledy/Poplach-3D.html) je otáčivý model. Potřebuje připojení k internetu kvůli knihovně three.js. Hra ho nepoužívá.

## Průběh události

| Krok | Délka | Co se děje |
|---|---:|---|
| Stisk tlačítka | 1 s stání na ploše | Tlačítko je na středu mostu, vidět odevšad |
| Odpočet | 20 s | Siréna, červené světlo, zrychlující se tón |
| Zrušení | 2 s stání na pojistce | Kdykoli během odpočtu. Pojistka je na severním ochozu |
| Výboj | 1 krok | 200 poškození každému mimo kryt |
| Prodleva | 90 s po výboji, 30 s po zrušení | Tlačítko je tmavé |

Vyřazení výbojem se počítají tomu, kdo tlačítko stiskl. Pokud ve výboji zemře sám, platí pravidlo vlastní smrti.

## Rozvržení

Půdorys 64 × 56 m, strop 16 m. Souřadnice v metrech od severozápadního rohu na východ a na jih.

| Část | Rozsah (x / y) | Výška | Poznámka |
|---|---|---:|---|
| Ochoz | pás 8 m podél všech stěn | 4 | Písty, zdraví, munice, pojistka |
| Hala | 8 až 56 / 8 až 48 | 0 | Brnění 50, Hřebeny |
| Most | 8 až 56 / 26 až 30 | 4 | Tlačítko uprostřed na pevném podstavci |
| Severozápadní kryt | 8 až 18 / 8 až 18 | 0 až 3,6 | Vnitřek 9 × 9 m, vchody z východu a z jihu |
| Jihovýchodní kryt | 46 až 56 / 38 až 48 | 0 až 3,6 | Vchody ze západu a ze severu |
| Horní plošiny | severovýchod a jihozápad | 8 | Vřeteno a brnění 25 |

Ochoz a most tvoří dvě smyčky. Střechy krytů jsou ve výšce ochozu a chodí se po nich. Bezpečný je jen vnitřek krytu pod 4 m, střecha ne.

## Proč to má bavit

- Z volného zápasu se na 20 s stane závod. Hráči mají tři možnosti: doběhnout do krytu, jít zrušit odpočet, nebo bránit pojistku, pokud tlačítko stiskli sami.
- Kryty jsou dva a každý má dva vchody. Bojuje se ve dveřích a uvnitř, kde vládne Hřeben a vlna Pístu.
- V krytech běžně nic neleží, ale vede jimi zkratka. Nevyplatí se v nich čekat a přitom nejsou mrtvým místem.
- Tlačítko i pojistka jsou na očích. Kdo na nich stojí, je snadný cíl pro Vřeteno z horní plošiny.
- Prodleva 90 s se nekryje s obnovou velkého brnění (30 s), takže výboj nejde pokaždé načasovat stejně.

## Poznámky k implementaci

- Stav události spouští hráč, nejde tedy spočítat z čísla kroku. Server posílá čas stisku a příznak zrušení. Jde o několik bajtů.
- Výboj je jednorázové poškození počítané serverem pro hráče, jejichž chodidla nejsou v půdorysu krytu pod 4 m.
- Tlačítko a pojistka jsou plochy. Server měří souvislý čas stání a přeruší ho opuštěním plochy nebo zásahem.
- Pohyb ani zásahy se nemění.
- Boti při odpočtu volí podle vzdálenosti kryt nebo pojistku.

## Navržené zkoušky

| Scéna | Očekávání |
|---|---|
| Stání na tlačítku 1 s | Odpočet běží, tlačítko zhasne |
| Opuštění tlačítka po 0,5 s | Nic se nespustí |
| Výboj, hráč v krytu | Zdraví beze změny |
| Výboj, hráč na střeše krytu | Vyřazení |
| Výboj, hráč ve dveřích krytu | Rozhoduje poloha chodidel vůči půdorysu |
| Stání na pojistce 2 s během odpočtu | Odpočet zrušen, prodleva 30 s |
| Stisk tlačítka během prodlevy | Nic se nespustí |
| Vyřazení výbojem | Bod pro toho, kdo stiskl |

## K odladění hraním

- Délka odpočtu. Dvacet sekund má stačit na doběh odkudkoli a na boj o kryt.
- Zda se pojistka dá reálně ubránit i dobýt.
- Prodleva 90 s. Výboj má být událost, ne rytmus zápasu.
- Chování při osmi hráčích. Dva kryty mohou být málo.
