# Reaktor • návrh mapy s otevíraným jádrem

[Plán po verzi 0.3](Plan.md) · [Data návrhu](../Design/Reaktor.json) · [Společná pravidla pohyblivých kolizí](Pohyblive-kolize.md) · [Arzenál a stojany 0.3](Arsenal.md)

Uprostřed haly je jádro elektrárny obehnané čtyřmi štíty. Většinu času je zavřené. V pravidelném cyklu štíty sjedou do podlahy a odkryjí velké brnění. Před zavřením projde jádrem puls. Jde o návrh. Žádný nástroj ani kód tato data zatím nečte.

![Jádro zavřené](Nahledy/Reaktor-zavreno.jpg)

![Jádro otevřené](Nahledy/Reaktor-otevreno.jpg)

Soubor [Reaktor-3D.html](Nahledy/Reaktor-3D.html) je otáčivý model. Potřebuje připojení k internetu kvůli knihovně three.js. Hra ho nepoužívá.

## Cyklus

Jeden oběh trvá 95 s.

| Fáze | Délka | Štíty | Signál |
|---|---:|---|---|
| Zavřeno | 70 s | Nahoře, výška 3,5 m | Studené světlo |
| Varování | 5 s | Nahoře | Tón, obrys štítů bliká |
| Otevřeno | 20 s | V podlaze | Oranžové světlo |
| z toho poslední | 5 s | V podlaze | Podlaha jádra bliká červeně, tón stoupá |
| Puls a zavření | 1 krok | Nahoře | Záblesk, 60 poškození všem v jádru |

## Rozvržení

Půdorys 64 × 64 m, strop 16 m. Souřadnice v metrech od severozápadního rohu na východ a na jih.

| Část | Rozsah (x / y) | Výška | Poznámka |
|---|---|---:|---|
| Podlaha | celá hala | 0 | Hřebeny, zdraví, munice |
| Jádro | 24 až 40 | 0 | Brnění 50 uprostřed |
| Štíty | čtyři stěny po obvodu jádra, tloušťka 1 m | 0 až 3,5 | Pohyblivé |
| Rohové sloupy | čtyři, 2 × 2 m | ke stropu | Pevné, kryt u vstupů |
| Západní a východní ochoz | 0 až 10 a 54 až 64 / 12 až 52 | 4 | Písty, munice |
| Severní a jižní plošina | 22 až 42 / 0 až 8 a 56 až 64 | 4 | Zdraví, brnění 25 |
| Lávka | 30 až 34 / 8 až 56 | 4 | Vede přímo nad jádrem |
| Věže | severozápad a jihovýchod | 8 | Vřeteno a brnění 25 |

Stojany a starty jsou v [datech](../Design/Reaktor.json). Rozmístění je první odhad.

## Proč to má bavit

- Otevření jádra je událost, ke které se oba hráči stahují. Dvacet sekund je dost na boj, málo na vyčkávání.
- Do zavřeného jádra se dá seskočit z lávky. Ven vede jen odraz Pístem (vrchol 5,3 m proti štítu 3,5 m) za 8 zdraví a dvě nálože. Kdo seskočí bez náloží, čeká na otevření a je vidět shora.
- Puls trestá toho, kdo se v jádru zdrží. Po něm navíc zůstane zavřený uvnitř.
- Lávka dává přehled o jádru, ale nemá kryt a je vidět z obou věží.
- Vlna Pístu umí soupeře shodit z lávky do jádra.

## Poznámky k implementaci

- Štíty jsou čtyři pohyblivé díly se dvěma stavy podle [společných pravidel](Pohyblive-kolize.md). Díl ve stavu „otevřeno" nemá výšku.
- Puls je jednorázové poškození v kroku zavření. Počítá ho server pro hráče, jejichž chodidla jsou v půdorysu jádra pod 3,5 m. Brnění platí.
- Hráč stojící v půdorysu štítu při zavření se řídí pravidlem o odsunu. Štít je široký 1 m, odsun do 1,5 m tedy vždy existuje.
- Stojan B1 funguje stále, i v zavřeném jádru.

## Navržené zkoušky

| Scéna | Očekávání |
|---|---|
| Běh do jádra při zavřených štítech | Zastavení o štít |
| Skok u štítu | Vrchol 1,23 m, štít nepřekoná |
| Odraz Pístem ze dna zavřeného jádra | Dopad mimo jádro, zdraví sníženo o 8 |
| Stání v jádru při zavření | Ztráta 60 před brněním, hráč zůstává uvnitř |
| Stání v půdorysu štítu při zavření | Odsun ven, zdraví beze změny |
| Seskok z lávky do zavřeného jádra | Dopad na podlahu jádra, sebrání B1 |

## K odladění hraním

- Poměr 70 : 20 s a síla pulsu.
- Zda je seskok do zavřeného jádra dobrá sázka, nebo jen past. Pojistkou může být nižší štít.
- Zda lávka nad jádrem není příliš silná pozice.
