# Eternal Arena • plán po verzi 0.3

[Spuštění a ovládání](../README.md) · [Síťový základ 0.2](Duel.md) · [Arzenál 0.3](Arsenal.md) · [Návrh mapy Odstředivka](Odstredivka.md)

Tento dokument říká, kam hra míří po verzi 0.3 a v jakém pořadí. Je to návrh k diskusi, ne zadání jedné verze. Každý řádek tabulky verzí je jeden samostatný krok se zkouškami a zápisem výsledků, stejně jako 0.2 a 0.3. Všechna čísla jsou výchozí a ladí se hraním.

## Cíl

Rychlá sci-fi arena střílečka po LAN pro 2 až 8 hráčů. Hraje se i sólo proti botům. Tři módy: každý proti každému, týmy a vlajky. Arény se během zápasu mění. Každá postava má jednu schopnost. Dlouhodobá progrese odemyká vzhled, ne sílu.

## Pilíře

1. **Pohyb je zbraň.** Rychlost, skoky a znalost mapy rozhodují stejně jako míření.
2. **Stejné podmínky pro všechny.** Výbava leží na mapě. Progrese nedává výhodu v zápase.
3. **Aréna je třetí hráč.** Mapa se v průběhu zápasu mění a kdo změnu předvídá, vyhrává.
4. **Boti jsou plnohodnotní soupeři.** Hra musí bavit i jednoho člověka bez sítě.

## Co se nemění

- Autoritativní server po 1/60 s, klient předpovídá vlastní pohyb. Vlastní UDP protokol, vlastní pohybový výpočet. Replikace enginu, Character Movement Component ani Gameplay Ability System se nepoužívají.
- Logika je v C++. Blueprinty ne, protože jsou binární a nedají se číst ani porovnávat v Gitu.
- Čísla žijí v datech ve složce `Design`, ne v kódu.
- Každá verze přidá scénáře do zkoušek a zapíše naměřené výsledky do `Docs`.
- Projekt zůstává na UE 5.9.

## Pořadí verzí

| Verze | Obsah | Hotovo, když |
|---|---|---|
| 0.4 Protokol pro víc hráčů | Stav pro 2 až 8 hráčů, zápas každý proti každému s limitem času a fragů, tabulka výsledků | Čtyři klienti na jednom počítači projdou scénáře přímo i se ztrátami a stav osmi hráčů se vejde do limitu paketu |
| 0.5 Boti | Bot jako zdroj vstupů na serveru, navigace, boj, sbírání, pět obtížností | Zápas člověka se třemi boty běží deset minut bez zaseknutého bota |
| 0.6 Týmy a menu | Team Deathmatch, barvy týmů, týmové starty. Menu pro volbu módu, mapy, počtu a obtížnosti botů | Týmový zápas lidí a botů se založí z menu bez spouštěčů |
| 0.7 Proměnlivé arény | Stav arény odvozený z čísla kroku. [Zaplavování jímky v Přílivu](Priliv-zaplavovani.md) a nová mapa [Odstředivka](Odstredivka.md) | Předpověď pohybu se při změně stavu nerozejde a boti se po změně neztratí |
| 0.8 Vlajky | Capture the Flag, základny, role botů, souměrná mapa | Boti útočí, brání a vracejí vlajku |
| 0.9 Schopnosti a power-upy | Čtyři postavy po jedné schopnosti, tři power-upy | Každá schopnost funguje po síti a boti ji používají |
| 0.10 Progrese a nastavení | Zkušenosti, odemykání vzhledu, statistiky, nastavení ovládání a obrazu | Postup přežije restart hry |
| 1.0 Grafika a zvuk | Modely z Blenderu, materiály, světla, efekty, zvuky | První aréna vypadá hotově a drží 120 FPS |

### Proč začít protokolem

Stavový paket má ve verzi 0.3 velikost 1 376 B z limitu 1 400 B a nese právě dva hráče. Další hráč, zbraň ani stanoviště se do něj nevejde. Na počtu hráčů přitom stojí boti, týmy i vlajky. Proto je přestavba přenosu první krok a další obsah čeká na ni.

Možné cesty, rozhodnutí patří do verze 0.4: úspornější zápis stavu hráče (menší typy, kvantizace), rozdělení na často a zřídka se měnící části, nebo posílání jen změn proti potvrzenému snímku. Pole `P[2]` a `Peers[2]` se mění na počet podle zápasu.

**Realizace 0.4.** [Classic Deathmatch a výsledky zkoušek](Classic.md) používá úplný stav hráčů, stránkované projektily se zónami a zvlášť potvrzované události. Datový formát má rezervu pro 16 hráčů. V zápase je dostupných 8 míst.

## Týmy a nabídka

Verze 0.6 přidává týmový souboj na Přílivu a nabídku přímo ve hře. [Týmové starty, bodování, připojení a protokol zkoušek](Tymy.md) popisují současné chování. Týmy pro vlajky a jejich specializované role zůstávají v plánu.

## Boti

Ve verzi 0.5 se na Přílivu hraje Classic s volitelnými boty na pěti úrovních. [Popis chování, rozhraní pro další pohybové akce a zkoušky](Boti.md) odlišuje hotovou část od dalších plánů. Role pro týmy, řetězené skoky a navigace odrazem Pístu zůstávají otevřené.

- Bot běží jen na serveru a vyrábí stejný vstup jako klient (`FIntent`). Simulace, zásahy ani pravidla se kvůli němu nemění.
- Navigace jde po grafu tras uloženém v datech mapy. `routes_xyz` v [Priliv.json](../Design/Priliv.json) je dobrý základ. Hrany nesou druh pohybu: běh, skok, pád, odraz Pístem.
- Rozhodování boduje možnosti: bojovat, ustoupit, jít pro zbraň, brnění, zdraví nebo vlajku. Vybere nejlepší a po chvíli hodnotí znovu.
- Obtížnost 1 až 5 mění reakční dobu, chybu míření, agresivitu a to, zda bot hlídá časy obnovy stanovišť.
- V týmových módech dostane roli: útok, obrana, doprovod nosiče vlajky.
- Řetězení skoků a odraz Pístem jako cesta nahoru patří až nejvyšší obtížnosti a mohou přijít později.

## Proměnlivé arény

Každá aréna má dva až tři stavy a v pevném intervalu mezi nimi přepíná.

- Stav se neposílá. Je funkcí čísla serverového kroku, které už v paketu je.
- Klient i server berou stav podle kroku, ve kterém se daný vstup simuluje. Jinak se předpověď pohybu rozejde.
- Změnu ohlásí zvuk a světlo pět sekund předem.
- Nejdřív změny, které nehýbou kolizemi: světlo, tíže, hladina. Zásahy a kompenzace odezvy počítají se statickou mapou, pohyblivé stěny jsou samostatný a větší krok.
- Pro pohyblivé kolize musí existovat pravidlo, co se stane hráči stojícímu v místě nové stěny.
- Boti potřebují trasy pro každý stav zvlášť.

| Mapa | Prostředí | Co se mění | Náročnost |
|---|---|---|---|
| [Zatmění](Zatmeni.md) | Solární relé | Den se zraňujícím paprskem uprostřed, za zatmění tma a volný střed | Zóna poškození a obraz |
| [Odstředivka](Odstredivka.md) | Rotační prstenec stanice | Běžná a nízká tíže | Jedno číslo v pohybu |
| [Příliv](Priliv-zaplavovani.md) | Pobřežní elektrárna, stávající mapa | Moře zaplavuje jímku, spodní patro je nedostupné nebo zraňuje | Jedna vodorovná plocha |
| [Reaktor](Reaktor.md) | Jádro elektrárny | Štíty kolem středu se na 20 s spustí a odkryjí velké brnění, při zavření projde puls | [Pohyblivé kolize](Pohyblive-kolize.md) |
| [Překladiště](Prekladiste.md) | Nákladní dok | Jeřáby přestavují šest kontejnerů mezi třemi rozestaveními, řada kontejnerů tvoří most | [Pohyblivé kolize](Pohyblive-kolize.md) |
| [Propust](Propust.md) | Souměrná mapa pro vlajky | Vrata otevírají střídavě horní a dolní cestu mezi základnami | [Pohyblivé kolize](Pohyblive-kolize.md) |

## Další mapy

Tři mapy navržené podle [zásad návrhu map](Zasady-map.md). Žádná nehýbe kolizemi a každá stojí na jiném druhu zvláštního prvku.

| Mapa | Prostředí | Zvláštní prvek | Co potřebuje v kódu |
|---|---|---|---|
| [Souostroví](Souostrovi.md) | Plovoucí ostrovy nad prázdnem | Skoky odstupňované podle rychlosti, pád je smrt | Nic nového v simulaci, jen hala bez stěn |
| [Poplach](Poplach.md) | Hala s tlačítkem a dvěma kryty | Hráč spustí odpočet a výboj, který přežije jen ten v krytu. Odpočet jde zrušit | Čas stisku v přenosu, bezpečné zóny |
| [Brána](Brana.md) | Tři oddělené haly | Tři páry teleportů jako jediné spojení | Teleport ve společném pohybovém výpočtu |

## Schopnosti postav

**Rozhodnutí C pro 0.9.** Classic Deathmatch má schopnosti vždy vypnuté. V Enhanced Deathmatch je může hostitel povolit při založení zápasu. Stejná volba bude platit pro týmové režimy. Verze 0.4 obsahuje pouze Classic se stejnými možnostmi pohybu a výbavy pro všechny.

Jedna aktivní schopnost na postavu s prodlevou 20 až 30 s. Postavy se neliší zdravím, rychlostí ani zbraněmi. Stav schopnosti (prodleva, zbývající trvání) je součást stavu hráče na serveru.

| Postava | Schopnost | Účinek |
|---|---|---|
| Fáze | Blink | Krátký přesun ve směru pohybu |
| Kotva | Gravitační studna | Granát, který na pár sekund přitahuje hráče a střely |
| Bašta | Deflektor | Krátký čelní štít proti střelám |
| Sonda | Puls | Na 3 s ukáže soupeře za zdmi v okolí |

**Power-upy.** Jeden na mapu s dlouhou obnovou: čtyřnásobné poškození, zrychlení, energetický štít.

## Progrese

- Zkušenosti za odehrané zápasy a splněné výzvy.
- Odemyká se vzhled zbraní, barvy obleku, tituly a další postavy. Čtyři postavy jsou dostupné od začátku.
- Statistiky: vyřazení, přesnost podle zbraně, výhry podle módu.
- Ukládá se místně, bez účtu a bez serveru. Místní soubor lze ručně upravit, což u hry s kamarády po LAN nevadí.

## Grafika

Hra zůstává co nejdéle v procedurální geometrii. Výtvarná vrstva přichází až ve verzi 1.0, kdy je hra zábavná i bez ní.

- Kolize dál vznikají z dat mapy. Modely z Blenderu se přidávají jen jako obraz nad stejnou mřížkou.
- Modulární stavebnice na mřížce 4 m: stěny, podlahy, sloupy, rampy, mosty. Jedna sdílená sada materiálů.
- Export FBX, 1 m v Blenderu je 100 jednotek v UE, názvy s prefixem `SM_`.
- Blender se dá řídit skripty v Pythonu, takže sérii dílů může vygenerovat skript.
- Výkon se měří průběžně. Cíl je 120 FPS na vývojovém počítači.

## Rizika

| Riziko | Jak se mu bráníme |
|---|---|
| Rozsah projektu | Malé verze, každá hratelná a změřená |
| Přenos pro víc hráčů | Samostatná verze 0.4 před dalším obsahem |
| Boti v měnící se aréně | Proměnlivé arény až po stabilních botech, trasy pro každý stav |
| Pohyblivé kolize a kompenzace odezvy | Nejdřív mapy, které kolizemi nehýbou |
| Vyvážení schopností | Čísla v datech, ladění hraním |
| Unreal Engine 6 | Zůstat na 5.9 |
