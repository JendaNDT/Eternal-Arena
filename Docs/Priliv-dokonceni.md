# Příliv • plán dokončení první arény

**Eternal Arena · 0.7 · návrh k posouzení**<br>
[Interaktivní průvodce s mapou](Priliv-dokonceni.html) · [Výchozí plán](Plan.md) · [Návrh jímky](Priliv-zaplavovani.md) · [Pravidla 0.6](Tymy.md)

**Nejprve musí fungovat rozhodnutí, zda ještě seběhnout pro brnění.** Pět sekund před přílivem se rozsvítí rysky obou výjezdů. Z mostu vidíš soupeře u turbíny. Můžeš ho shodit vlnou, nebo mu přenechat jímku a vzít Vřeteno. Dole musí být z obrazu i zvuku jasné, kolik času zbývá na únik. Tohle je souboj, podle kterého bych hodnotil celý Příliv.

**Pořadí práce je schválené.** Nejprve ověřit suchou arénu a zaplavování. Potom dotáhnout jeden reprezentativní úsek, podle něj celou elektrárnu, zvuk, zbraně a postavy. Odstředivka i všechny další mapy počkají na přijetí Přílivu. Označení A–I jsou pracovní kroky uvnitř 0.7. Původní číslování 0.8 až 1.0 zůstává v plánu. CTF, schopnosti, postup, skluz i další arény jsou mimo tento rozsah.

**Jak dokument číst.** Výchozí stav pochází z místního commitu `be029c7c6b286ca445d80879fad99c0d333400b8`. Údaje z dat a starších protokolů jsou označené. Všechny nové prahy, rozpočty, jména budoucích souborů a zkoušky níže jsou doporučení. Zatím nebyla provedena žádná zkouška verze 0.7.

## 01 • Co už funguje

| Oblast | Doložený základ 0.6 | Co při dokončování hlídat |
|---|---|---|
| Příliv | [Mapa](../Design/Priliv.json) má 72 × 56 m, strop 16 m, dno 0, obvod 4, most 8 m. Čtrnáct startů, šestnáct společných stanovišť, čtyři rampy. | Zachovat měřítko, orientaci, pohledy, pohyb a 37 těles. Voda je zatím návrh. |
| Hráči | Classic každý proti všem do 25, Vlna proti Žáru do 35 bodů, 10 minut. Celkem 2–8 účastníků, pět úrovní botů, česká nabídka, LAN a devět tréninkových startů. | Jedna pravidlová sada pro místního hostitele, samostatný server i lidské a botí vstupy. Trénink zůstane suchý. |
| Pohyb | [Parametry](../Design/Movement.json) dávají běh 8 m/s, zrychlení 32, brzdění 28, řízení vzduchem 9 m/s², strop 12 m/s. Skok 7 m/s, tíže 20 m/s², hrana 60 ms, předstisk 100 ms. | Suchá varianta je kontrolní vzorek pro každý krok. Žádné zesílení skoku či změna hitboxu kvůli vizuálu. |
| Přenos | UE 5.9, vlastní C++ a UDP, server 60 Hz. Protokol `0x45410601`, úplný přehled 1 144 B, limit 1 200 B včetně vlastní hlavičky. | [Protokol 0.6](Tymy.md) uvádí 788 a 694 shodných přehledů v posledních dvou týmových zkouškách. Ani jedna neměřila vodu. |
| Výkon | Starší trénink 1920 × 1080 mimo obrazovku dosáhl při limitech 60 / 120 / 240 hodnot 60,00 / 120,00 / 239,98 FPS. | Výkon osmi hráčů, nové vody a finální scény teprve změřit. Dvě fyzická zařízení zůstávají otevřenou zkouškou. |

**Co přesně se nahrazuje.** [PrilivArena.cpp](../Source/EternalArena/PrilivArena.cpp) skládá skrytá kolizní tělesa. [Station.cpp](../Source/EternalArena/Station.cpp) kreslí dnešní elektrárnu a rotory. [DuelView.cpp](../Source/EternalArena/DuelView.cpp) staví postavy, výstřely a stojany. [Instruments.cpp](../Source/EternalArena/Instruments.cpp) kreslí HUD a syntetizuje zvuky. Každou novou vrstvu přepnout zvlášť, starou skrýt až po kontrole stejného záběru. Jedna aktivní podoba každého prvku v obraze i ve zvuku.

## 02 • Devět hratelných kroků

Náročnost je relativní. **1/5** znamená izolovanou úpravu, **3/5** změnu více částí hry, **5/5** výrobu mnoha aktiv s opakovaným laděním. Není to odhad kalendáře. Každý krok končí spustitelnou sestavou, protokolem s revizí dat a uloženou poslední funkční variantou. Při neúspěchu se vrací celý kompatibilní balíček.

### A • Suchá mapa a záznam výchozí hry

**Výstup** — srovnatelný záznam průchodů, pohledů a zápasů. **Vstup** — čistá 0.6. **Práce 2/5.**

- Ve složce [Tools](../Tools/) doplnit záznam kroků, vstupů a polohy chodidel. Využít `Trials.cpp`, `Test-Priliv.ps1` a `Test-Bots.py`. Zaměřit místa z oddílu 03, spustit stejnou trasu z obou stran a zachytit míření na kryty.
- **Přijmout**, když projde původní regrese, existují záznamy pro 2, 4 a 8 účastníků a jsou vyřešené sporné průchody. Uzavřít půdorys. Každou pozdější změnu kolize vrátit do A.
- **Návrat** — původní balíček 0.6 a původní data bez přegenerování mapy.

### B • Hladina a pravidla v síťovém zápase

**Výstup** — jednoduchá rovná voda, značky, provizorní siréna, zpomalení, zdraví, body, starty a předměty. **Po A · 4/5.**

- Přidat čistý výpočet `TideCycle.h`, data, serverový krok a přepočet klienta. Zasáhne `Classic.cpp`, `Duel.cpp`, `Duel.h`, `ArenaWire.cpp`, `Practice.cpp`, `Combat.cpp` a `Supplies.cpp`. Nejdřív bez botů.
- **Přijmout**, když na hranách z oddílů 04–05 souhlasí čas i stav, proběhne odpojení a návrat, každý sběr má jediného vítěze a přenos nepřekročí strop. Dva lidé musí z obou stran poznat únikovou trasu se ztlumeným zvukem.
- **Návrat** — serverový profil Sucho v téže sestavě. Při problému s formátem vrátit i klienty na A.

### C • Únik botů a vyvážení přílivu

**Výstup** — celý zápas s lidmi i boty ve střídajících se podmínkách. **Po B · 3/5.**

- Rozšířit `Tools/navigation.py`, `Priliv.nav.json`, `Bots.h`, `BotServer.cpp`, `BotPlan.cpp` a testy z oddílu 06. Srovnat dvojice suchých a mokrých kol z oddílu 09. Ověřit i pozdní příchod a nezvyklé směry po odhozu.
- **Přijmout**, když všechny obtížnosti vyjdou z dolních uzlů, projde pět cyklů v reálném čase a při výstraze neláká bota zatopená lékárna. Uzavřít pravidla i herní geometrii před modelováním.
- **Návrat** — ponechat verzi B pro zkoušky lidí, pro zápas s boty vrátit Sucho. Chybnou hranu opravit v datech a znovu prověřit celý graf.

### D • Jeden finální pohled na elektrárnu

**Výstup** — hratelný úsek od B1 přes R1 k turbíně, úpatí rampy ve vodě a pohled z W3 na jižní moře. **Po C · 3/5.**

- V Blenderu vyrobit první sadu z oddílu 07. V `Station.cpp` a novém katalogu vzhledu zapojit orientační světlo, materiál hladiny, jeden prostorový zvuk, hlášení a maketu protivníka. Pořídit shodné pohledy za sucha, varování a maxima.
- **Přijmout**, když hráč z obrazu rozliší oba týmy, výjezd a stav vody, žádný dekor nezakryje průstřel a měření nechá rezervu pro zbytek mapy. Před sériovou výrobou předložit tři páry snímků a záznam průchodu k výtvarnému schválení.
- **Návrat** — skrýt nový úsek, obnovit procedurální vzhled C. Ladit pouze vzorek.

### E • Celá pobřežní elektrárna

**Výstup** — dokončené zóny, vnější moře, světlo, počasí, materiály a úrovně detailu. **Po schválení D · 5/5.**

- Rozšiřovat `Content/Priliv/` po zónách, společné díly ukládat do `Content/Arena/`. Použít jeden katalog a stejný postup sestavení přes `PrilivArena.cpp`. Po každé zóně průchod, porovnání krytí a profil.
- **Přijmout**, když je hotový celý okruh, spodní patro i pohledy ze skoku, testy střel a kapsle dávají stejné výsledky, nevznikají mezery, propady výkonu ani nové zdánlivé průchody.
- **Návrat** — přepnout vadnou zónu na původní sítě, ponechat přijaté moduly v knihovně.

### F • Zvuk, voda a srozumitelné výstrahy

**Výstup** — prostorový zvuk, dynamika elektrárny, vodní efekty a dva nezávislé způsoby varování. **Po E, nahrávky lze připravovat od D · 3/5.**

- V `Instruments.cpp`, `DuelView.cpp` a `Station.cpp` napojit zdroje a přechody z oddílu 08. Ověřit odposlech v jímce, na mostě, za turbínou, pod vodou, přes reproduktory i bez zvuku.
- **Přijmout**, když výstraha nepřehluší zásah, každý přechod zazní nejvýše jednou, pod vodou je vidět protivník i východ a hráči projdou zkouškou rozpoznání.
- **Návrat** — zachovat pravidla C a jednoduché signály B. Vypínat jednotlivé vrstvy mixu a efektů.

### G • Čtyři zbraně a společné předměty

**Výstup** — čtyři dvojice modelů do ruky a pro pohled zvenku, osm odlišných výstřelů, sedm typů odměn na šestnácti stanovištích. **Po F, rozměry rukou ověřit už v D · 4/5.**

- Připojit nový vzhled v `DuelView.cpp` a `Instruments.cpp` na stávající události boje. Zkoušet každou zbraň zvlášť přes `Test-Duel.py`, v ruce, na protějšku i ve vodě.
- **Přijmout**, když projdou všechny režimy a obnovy, pohled z hlavně neovlivní zásah a podle zvuku i siluety lze poznat zbraň. Nutná čitelnost na 960 × 540.
- **Návrat** — nahradit konkrétní zbraň nebo stanoviště původním zobrazením bez úpravy `Combat.cpp`.

### H • Postavy a animace v obou týmech

**Výstup** — společná postava, ruce, výbava, týmové znaky, pohyb a boj ve všech pohledech. **Po G · 5/5.**

- Ověřit kostru a úchopy na první zbrani, potom rozšířit na čtyři. Zapojit `AvatarMotion.h`, `DuelView.cpp`, `BotChecks.cpp` a zkoušky přes ztrátový přenos.
- **Přijmout**, když stejné vstupy člověka a bota dávají stejný pohyb i postoj, po korekci se neopakuje výstřel, značka neprozradí krytého hráče a geometrie zásahu je shodná s C.
- **Návrat** — přepnout na původní model při zachování pohybu, stavu a síťových událostí.

### I • Převzetí arény a sestava pro hráče

**Výstup** — samostatná sestava Windows, ověřená knihovna, návod a přejímací protokol. **Po A–H · 3/5.**

- Uzavřít nabídku v `Harbor.cpp` a `HarborView.cpp`, otestovat vstupy, síť, výkon a sestavení z čistého klonu podle oddílů 09–10.
- **Přijmout**, až jsou splněny všechny podmínky vydání v oddílu 10. Uložit výsledky včetně neúspěšných pokusů a poslední ověřené opravy.
- **Návrat** — předat poslední plně ověřenou sestavu, označit nedokončenou oblast a vrátit ji do příslušného kroku. Další mapa počká.

## 03 • Suchá mapa jako měřítko

V [souřadnicích mapy](../Design/Priliv.json) jsou metry od severozápadu, X na východ, Y k moři, Z od dna. Výška bodu patří chodidlům. Turbína T zabírá X 30–42, Y 22–34 od dna až po strop. **Střed jímky leží uvnitř turbíny.** Čas úniku proto měřit z dosažitelných míst. Obdélník 36 × 32 m představuje 28,57 % půdorysu, skutečnou volnou plochu zmenšují kryty.

### Šest kontrolních průchodů

Čísla jsou součty délek úseků `routes_xyz` včetně sklonu dělené ustálenými 8 m/s. Nezahrnují zrychlování, zatáčení ani boj. Z klidu na rovině trvá rozběh 0,25 s a zabere 1 m. Na dlouhé rovince přičte k ideálnímu času 0,125 s.

| Záznam | Kontrolní body | Délka | Ideální čas |
|---|---|---:|---:|
| `outer` | Z (3, 9, 4) kolem vnějších krytů a zpět | 240,16 m | 30,02 s |
| `inner` | B1 → severně od T → pod mostem → jih → B1 | 76,00 m | 9,50 s |
| `west` | (4, 19, 4) → R1 → (26, 19, 0) → B1 | 31,65 m | 3,96 s |
| `east` | (68, 37, 4) → R2 → M3 | 31,65 m | 3,96 s |
| `bridge` | (46,5 / 8 / 4) → R3 → W3 → R4 → jižní obvod | 41,89 m | 5,24 s |
| `detour` | W1 → severní obchůzka → R3 → W3 | 51,44 m | 6,43 s |

**Záznam před každou úpravou.** Pro každou trasu uložit výchozí postoj, azimut, rychlost, vstupy po krocích, průchody branami, dotyky stěn, nejvyšší bod, konec a odchylku po opravě. Oba směry ověřit zvlášť. Snímky ze stejných míst při horizontálním FOV 105° a 16 : 9. Při shodných suchých vstupech požadovat stejné události a čas do jednoho kroku, rozdíl polohy proti referenci do 1 cm na stejném PC. Vlastní opakovací test Pístu ponechat s jeho stávající tolerancí.

**Pět pevných pohledů.** Od B1 (26, 28, 0) k západnímu čelu T. Z ústí R1 (18, 19, 0) vzhůru na západ. Z ústí R2 (54, 37, 0) vzhůru na východ. Pod mostem (46, 28, 0) k severu. Z W3 (46,5 / 28 / 8) k moři mezi K15 a K16. Přidat průlet z pruhu Pístu a dopady D1–D3. Porovnat síť kolizí, jednoduché podání a finální obraz stejnou kamerou.

**Hratelnost před grafikou.** Proměřit všech 14 startů včetně natočení a viditelnosti soupeře, prvního krytu, času k první zbrani a smrti do tří sekund od návratu. Změřit, jak často hráč z W3 ovládá oba výjezdy bez nutnosti změnit polohu. Při opakovaném problému upravit nejdřív hodnocení startu nebo čitelnost cesty. Změnu rozměrů připustit jen po doloženém opakování a samostatném schválení, včetně nových testů a grafu. Jinak původní kolize uzamknout.

## 04 • Přesná pravidla jímky

**Jediný zdroj pravidel.** Přidat do [Priliv.json](../Design/Priliv.json) blok `tide_cycle` podle [návrhu](Priliv-zaplavovani.md) bez duplicitního `credit_s`. V [Tools/priliv.py](../Tools/priliv.py) převést fáze na celé kroky, výšky a rychlost na cm, přibalit obdélník jímky a obě ústí podle skutečných ramp. Ověřit součet, kladné časy, pořadí prahů, rozsah 0–3 m a schéma. Dnes `build()` nové pole samo nepřenese. [Bake.cpp](../Source/EternalArena/Bake.cpp) ukládá manifest do mapy. Při budoucí změně použít kopii a [kontrolovaný postup importu](Import.md), protože `-ReplacePriliv` vytváří celou mapu znovu. Katalog vizuálu musí jít připojit opakovaně bez ruční obnovy.

### Hodiny, hloubka a poškození

Doporučuji počítat `n` jako počet dokončených aktivních kroků kola. Před prvním pohybem je n = 0. Pro příští krok vyhodnotit `k = (n + 1) mod 7200`, po jeho dokončení zvýšit n. Snímek po kroku a ukazatel v průvodci používají `k = n mod 7200`. Fáze začíná vlevo včetně, pravý kraj patří další fázi. Výška v milimetrech je přesně celočíselná.

| Fáze | Čas | Krok k | Hladina v mm | Informace pro hráče |
|---|---|---|---|---|
| Odliv | 0–55 s | 0–3299 | 0 | Suché dno, klidná bílá ryska |
| Výstraha | 55–60 s | 3300–3599 | 0 | Dvojtón, směrové šipky, odpočet 5 s |
| Stoupání | 60–70 s | 3600–4199 | 5 × (k − 3600) | Stoupající pás a šum, odchod nahoru |
| Příliv | 70–110 s | 4200–6599 | 3000 | Stabilní značka proudu a hloubka |
| Klesání | 110–120 s | 6600–7199 | 5 × (7200 − k) | Pás klesá, odpočet do otevření dna |

**Objem vody** tvoří jímka X 18–54 a Y 12–44 plus výřezy R1 (X 6–18, Y 16–22) a R2 (X 54–66, Y 34–40). Vzít sjednocení, včetně společné hrany, bez dvojí dávky. Uvnitř spočítat `d = hladina_mm − round(10 × Feet().Z_cm)`. Mimo objem je vždy sucho. V 0.6 odpovídají chodidla `Pos.Z − Half − 0,4 cm`. Při nulové hladině vše vypnout i při numerické odchylce. U ramp rozhoduje skutečná poloha chodidel, nákres ukazuje ideální řez podlahou.

- **d ≤ 0** zachovává suchý pohyb. **0 < d ≤ 1 200 mm** znamená cílovou rychlost běhu 5 m/s. **d > 1 200 mm** navíc odečítá 10 zdraví za sekundu bez zásahu do brnění. Kontaktní bod pro běh vzorkovat na začátku každého podkroku, poškození jednou na konci serverového kroku.
- [Practice.cpp](../Source/EternalArena/Practice.cpp) má krok nejvýše 1/120 s. Měnit lokální cíl pohybu po zemi, zachovat zrychlení, brzdění, pořadí odrazu a suché nastavení. Neomezovat násilně let, odhoz ani odraz na 5 m/s. Při doskoku zpomalit podle stejného přiblížení k cíli. Zkontrolovat opakované skoky v hloubce. Pokud jimi půjde trvale obejít riziko, nejdřív porovnat čas expozice, změnu pohybu řešit samostatně.
- **Dávka** — server u každého života přičte v hloubce 10 jednotek za krok. Za každých 60 odečte 1 HP, zbytek ponechá i při krátkém vynoření. Mimo hloubku nepřičítá. Reset při novém životě a kole, při pauze zmrazit. Tím krátké ponoření mezi skoky neošidí dávku. Navrhuji nechránit před proudem startovním štítem, protože start je předem kontrolovaný. Štít proti střelám tím nezmizí.
- V [Combat.cpp](../Source/EternalArena/Combat.cpp) oddělit příčinu proudu od běžné rány. Odečet obejde absorpci, nepřidá útočníka, neukáže potvrzení vlastního zásahu. Smrt použije společnou evidenci, návrat, body a tým. **Doporučení jsou 4 s, tedy do 240 kroků včetně**, stejně jako [Classic.json](../Design/Classic.json). Starší návrh uváděl 3 s. Od kroku 241 jde o vlastní smrt. Změna týmu ruší starou zásluhu.
- V `HostFrame` doporučuji pořadí pohyb a běžné útoky → přímé zásahy → projektily → zóny → proud jen živým → sběr přeživších → rozhodnutí kola → návraty. Ze dvou smrtících příčin vznikne jediné vyřazení. Při útoku poslední ranou dostane bod střelec. Voda nemění dráhy, viditelnost pro zásah, kompenzaci, výbuchy ani zóny.

### Hranice, které mohou změnit hru

**Výstraha nezačíná poškozením.** V čase 60,000 s má hladina stále nulu, krok 3601 přidá 5 mm. Přesně 64,000 s je na dně 1,2 m bez zranění, první hluboký krok je 3841. Od sirény je tak přibližně devět sekund na útěk. První celý bod při čistém vstupu do hloubky padne v kroku 3846. Při poklesu je na dně přesně v kroku 6960 (116 s) opět bezpečná hloubka, zpomalení trvá do vyschnutí.

**Rampy jsou částečně pod hladinou už při běžném přílivu.** R1 i R2 stoupají o 4 m na 12 m půdorysu. Při výšce 3 m je mokrých prvních 9 m vodorovné délky, z toho prvních 5,4 m je hlouběji než 1,2 m. Na R1 jsou ideální hranice X 9 a 12,6 m, na R2 X 63 a 59,4 m. Za těmito body ověřit obě strany hranice, skok na hranu a klouzání podél stěny. Na obvod ve 4 m zbývá metr, most je v 8 m, R3 a R4 zůstávají suché.

**Píst jako únik.** V testovací scéně dát hráči legálně sebraný Píst, nechat ho seskočit na volnou jižní část dna do (31, 38, 0), natočit k jihu, sklopit o 60° a odrazit. Pro rychlosti 9,25 a 14,5 m/s platí výška `14,5t − 10t²`. Vodorovnou vzdálenost 6 m k hraně urazí za 0,649 s, výška je přibližně 5,19 m. Na sestupu protne 4 m v 1,079 s po 9,98 m. Očekávaný dopad poblíž (31, 48, 4) ověřit kapslí. Účet je 8 zdraví, dvě nálože a skutečná dávka za pobyt v hloubce. Zkusit také 8 a 9 HP, jednu nálož, úhel pod 55°, příliš blízkou stěnu a nízký strop. Při přílivu běžný skok dosáhne jen 1,225 m nad dnem, takže nevyvede chodidla z hluboké zóny.

## 05 • Stejný okamžik pro server a klienty

### Proč nestačí vzít zbytek z čísla paketu

V [Duel.cpp](../Source/EternalArena/Duel.cpp) roste `State.Tick` i při zmrazení. `State.Frame` přibývá také v rozcvičení a části odpočtu. [Classic.cpp](../Source/EternalArena/Classic.cpp) při resetu mění `Round` a fázi. `Remaining` při přerušení změní význam. `Age` používají zkušební scénáře. Pozdní klient tedy z jediného `Frame % 7200` začátek aktivního kola nezjistí.

**Doporučená úprava původního předpokladu o nulových bajtech.** Do úplného `FBoard` přidat 32bitový `ActiveSteps` a 32bitové `RulesId` s dohodnutou verzí dat a variantou Sucho / Cyklus. Fáze přílivu a výška se dopočítají na obou koncích. Rozpočet přehledu vychází na **1 152 B**, tedy rezerva 48 B. Je to odhad před sestavením. Skutečné zarovnání zjistit přes `sizeof` a zachycené datagramy všech typů. Pokud lze stejný výsledek doložit bez rozšíření na všech hranách včetně pauzy a předčasného prodloužení, lze zvolit menší variantu. Prioritou je jednoznačná obnova.

1. V [Duel.h](../Source/EternalArena/Duel.h) a [ArenaWire.cpp](../Source/EternalArena/ArenaWire.cpp) verzovat formát, například `0x45410701`. Zkontrolovat relaci, kolo, pořadí, profil a meze času. Odmítnout směs 0.6 a 0.7 s českou zprávou. Sucho lze volit při založení srovnávacího zápasu, klient pouze převezme pravidla. Při neznámé verzi dat zastavit vstup do zápasu.
2. Vynulovat počítadlo při novém kole. Rozcvičení, běžný odpočet i poslední uzamčené sekundy jsou suché. Přičítat jen při simulaci `Play` a `Extra`, včetně kroku ukončujícího hru. V pauze, při obnovení a výsledcích držet poslední hodnotu. Prodloužení pokračuje plynule. Po standardních 36 000 krocích vychází začátek cyklu, předčasná shoda na limitech může nastat jinde.
3. Stejnou funkci vzorkování předat do `FDuel::Simulate → ARunner::Advance → Step` jako neměnný kontext. Při `Read` vyjít z potvrzené přesné polohy, života, `Ack` a aktivního kroku. Přehrát každou zbylou položku `Pending` po jednom kroku od n + 1. Nový `ClientFrame` vezme další index. Sekvence vstupu neurčuje čas vody. Server může udělat krok i s prázdnou frontou. Další potvrzení proto vždy znovu ukotví odhad.
4. U opožděného připojení načíst z prvního platného přehledu také `Ready` a `Generation`. Při staré relaci, duplicitě nebo změně života nevracet lokální historii. Život resetuje osobní expozici, světové hodiny zůstávají. Po obnovení spojení použít poslední platný snímek před jakoukoli předpovědí.
5. Ostatní postavy zůstávají v interpolaci se zpožděním čtyř kroků. Jejich drobné cákance odvodit z času zobrazené polohy. Vlastní hladinu, odpočet a varování vázat na odhad aktivního kroku. Sirénu identifikovat relací, kolem, pořadím cyklu a přechodem. Nepouštět ji při každém přepočtu. Při vstupu uprostřed varování ukázat zbývající čas a přehrát jediný krátký signál.

### Starty a zásoby

- **[Spawn](../Source/EternalArena/Combat.cpp)** před hodnocením vyřadí S13 (21, 15, 0) a S14 (37, 41, 0) při stoupání, přílivu i klesání. Konzervativně zavřít už v kroku 3480, přesně dvě sekundy před začátkem stoupání. Navíc pro každý start prověřit celý následující interval 120 kroků proti vodě včetně hranice cyklu. Znovu otevřít při k = 0. Ověřit 3479/3480, 3599/3600 a 7199/0. Za přílivu zbude šest horních míst každému týmu. Filtr musí platit i při nouzovém výběru druhé strany. Bez místa zopakovat pokus podle 0.6.
- **[Supplies](../Source/EternalArena/Supplies.cpp)** nejprve dokončí splatný čas obnovy včetně zvýšení generace právě jednou. Potom přeskočí uchazeče, pokud je bod stanoviště pod hladinou. `Ready == 0` samo nestačí. Nepřepínat generaci při pouhém namočení. Stejná podmínka řídí zobrazení, místní zvuk poslední sekundy a vjemy botů. Při vyschnutí bez dalšího přídělu rovnou zobrazit připravený předmět. V první sekundě po vynoření neposílat opožděné zvuky.
- **Čtyři dotčená místa** — W5 (36, 16) Hřeben 20 s, B1 (26, 28) +50 brnění 30 s, H4 (23, 36) +25 zdraví 15 s, M3 (37, 37) munice 12 s. Ostatních dvanáct včetně W3 zůstává dostupných. Příklad pro B1 sebraný v 54. sekundě má obnovu v 84. sekundě. Ta proběhne skrytě. V čase 120 s smí uspět jeden ze dvou hráčů, i když ještě dobíhají staré pakety.

## 06 • Jak se boti dostanou ven

[Současný graf](../Design/Priliv.nav.json) má 186 uzlů, 1 430 orientovaných sousedství běhu, čtyři dvojice ramp a tři jednosměrné pády. Z dat jsem přepočítal dosažitelnost bez pádů. Horních 138 uzlů zůstane propojených i bez jímky. Všech 48 uzlů dna má cestu k oběma výjezdům. To je vlastnost grafu, průchod kapsle při zaplavení se musí teprve ověřit.

| Odkud | Kudy ven | Nejkratší cesta po grafu až na obvod | Při 8 m/s | Při 5 m/s |
|---|---|---:|---:|---:|
| W5 | R1 | 31,20 m | 3,90 s | 6,24 s |
| B1 | R1 | 27,19 m | 3,40 s | 5,44 s |
| H4 | R1 | 35,74 m | 4,47 s | 7,15 s |
| M3 | R2 | 29,65 m | 3,71 s | 5,93 s |
| Nejvzdálenější uzel 97 (22, 42, 0) | R1 | 41,82 m | 5,23 s | 8,36 s |

Jde o délku nejkratší cesty do bližšího ústí po hranách běhu na dně plus √160 m výjezdu. Oba časy předpokládají konstantní rychlost na celé trase. Nejsou zárukou úniku v boji.

1. [Generátor](../Tools/navigation.py) má značit části hran dotčené vodou podle průsečíku s objemem a výškovým profilem. Pouhé vypnutí názvů `inner`, `west` a `east` vynechá řadu spojnic, oba směry ramp a dopady D1–D3. Přidat kontrolu dosažitelnosti pro sucho, zákaz vstupu i únik.
2. [BotServer.cpp](../Source/EternalArena/BotServer.cpp) předá aktivní krok, čas do nebezpečí, vlastní hloubku a veřejný signál. Pozorování předmětů zůstává omezené viditelností a [profilem](../Design/Bots.json). Zatopení nesmí prozradit, kdo či kdy zvedl B1.
3. [BotPlan.cpp](../Source/EternalArena/BotPlan.cpp) porovná čas vstupu, úkolu a výstupu s dosažením hluboké vody. Kalkulovat po úsecích podle očekávané výšky, přičíst čas otočení podle profilu a počáteční rezervu 1,5 s na vyhnutí. Vstup zamítnout, když chybí čas, nejpozději při siréně. Varování nebo odhození dolů vyvolá rozhodnutí hned, nečeká se na běžných 0,65 s.
4. V jímce použít úkol `Únik`. Dno pro odcházejícího zůstává průchozí i za přílivu, výjezdy směřují ven, návraty a pády dovnitř jsou zakázané. Počítat cenu podle času v hloubce, potom délky a hrozeb. Vybrat dostupné místo na obvodu, neotočit se v polovině rampy za odměnou. Při změně směru dát přednost stejné rampě, pokud druhá neušetří aspoň 1 s. Při zablokování přepočítat okamžitě.
5. Při nulovém pokroku 1,25 s změnit mezibod, po druhém pokusu druhý výjezd. Když bot spadne mimo graf, najít dosažitelnou spojnici stejného patra, prověřit kapsli a výšku. Nikdy ho nepřemístit. [BotInput.cpp](../Source/EternalArena/BotInput.cpp) stále převádí záměr na `FIntent`. Žádné znalosti animací, teleport ani povinný skok Pístem.
6. **Převzetí** vyžaduje 48 × 5 výchozích kombinací při siréně, zvlášť otočených od východu. Bez soupeře a bez Pístu musí všechny opustit dno před první ztrátou HP. Při pádu do plné vody s 100 HP musí všichni přežít cestu k suché části. Opakovat s odhozem, ze spodku obou ramp a s náhodným bojem. Zapisovat pokrok, opakování dvojic uzlů a úmrtí ve vodě. Převzít z [Test-Bots.py](../Tools/Test-Bots.py) okna 6/12 s s mezemi 3/8 m ve stejném životě. Každé porušení při úniku vyšetřit, opakované kroužení je důvod k opravě i při překročení těchto vzdáleností.

## 07 • Výtvarný vzor a výroba elektrárny

**Směr** — hráč se pohybuje v ohromné přílivové elektrárně těsně před bouří. Uvnitř matný světlý beton, tmavá ocel a měděné sběrnice. Sůl stéká od spár, gumové hrany poznamenal provoz, u dna zůstávají tři pruhy po vodě. Vnější světlo je chladné, strojovna má teplé pracovní lampy. Akcenty slouží orientaci. Čistá modrá a oranžová na pohyblivých siluetách zůstanou vyhrazené týmům.

### Nejdřív jeden průřez

V D postavit západní stěnu turbíny, podlahu B1, ústí R1, jeden výškoměr, spodní líc mostu a výhled na moře. Pro první porovnání stačí jedna finální zbraň v ruce, barevné zástupné siluety obou týmů a prototyp výstrahy. Předvést 30 s stejného pohybu při maximální rychlosti se zastavením v pěti kontrolních pohledech. Uložit i statickou dvojici jednoduchá / nová podoba a tepelné zobrazení nákladů vykreslení. Přijmout jen vzorek, který zvládne rozpočet níže a umožní alespoň čtyřem z pěti nových hráčů do dvou sekund ukázat východ a rozlišit strany.

### Zóny a stavebnice

| Zóna | Charakter a orientace | První výrobní seznam |
|---|---|---|
| Turbína T, střed | Měděný prstenec, rotující vnitřní věnec za mříží, bílá radiální čísla. Výřezy nesmějí vypadat průchozí. | Půdorys 12 × 12 m, horní hrana v 16 m. Segment věnce, kryt, žebra, náboj, lopatka a servisní dvířka. Rotace jen uvnitř obrysu. |
| Jímka a K13–14 | Tmavá keramika, světlé směrovky, stupnice 0 / 1,2 / 3 m, odtokové štěrbiny. Východy čitelné i zespodu. | Čtyřmetrová stěna, mokrý sokl, rohová výpusť, světelná lišta, štítek výšky a schránka B1. |
| R1 a R2 | Šikmé šipky a velké číslice na obou koncích, R1 s potrubím, R2 s kabelovými svazky. | Dvojice klínů šířky 6 m, běhu 12 m a převýšení 4 m. Dělení po 3 m v půdorysu. Pevně označit skok přes výřez R1. |
| Obvod a K1–12 | Západ je servisní dílna, sever rozvodna, východ výměníky, jih výhled do bouře. Odlišit i bez barvy. | Podlahy 4 × 4 a 4 × 2 m, panely 4 × 4, rohy, kryty, výplně 1, 2 a 3 m, spáry, průzory a tři druhy technických čel. Souvislou stěnu opticky neotevřít dveřmi. |
| R3, R4, W3 a K15–16 | Ocelová lávka se světlým spodkem. Jediná přímá osa k Vřetenu. | Deska mostu 8 × 16 × 0,4 m. Každá horní rampa šířky 6 m, běhu 8 m, převýšení 4 m. Atypické kryty 3 × 2 m. Hrany bez falešného zábradlí. |
| Jižní plášť a horizont | Bouřkové mraky, vzdálené stožáry, příboj na vlnolamu. Na jihu zůstává uzavřená kolize. | Rám průzoru, sklo s viditelnou spodní hranou, větrné clony, levný vzdálený povrch moře, siluety a mlha za halou. |

**Opakovaně použitelná knihovna.** Oddělit zdroje `ArtSource/Arena/` a `ArtSource/Priliv/` od herních assetů `Content/Arena/` a `Content/Priliv/`. Společné prvky nesmějí odkazovat zpět na konkrétní mapu. Každý díl má záznam o autorovi, původu, zdroji, exportním profilu, rozměrech, pivotu, materiálech, stupních detailu a příkladu použití. Vlastní originální tvary, textury, zvuky a nahrávky. U každé případné externí vstupní složky doložit oprávnění před zařazením. Velké zdroje ukládat v předem prověřeném verzovaném úložišti. Sestavení musí fungovat ze sledovaných herních souborů bez Blenderu.

1. V Blenderu modelovat v metrech. Osa dílu pro délku je lokální X. Pivot panelu dát do dolního spojovacího rohu, podlahy na horní roh nášlapu, rampy do středu dolní hrany, rotoru do osy a zbraně do úchopu. Aplikovat měřítko, ověřit orientaci normál a nepoužívat záporné měřítko pro zrcadlené značení.
2. Zkušební FBX s metrovou kostkou, směrovou šipkou a R1 musí mít v UE hranu 100 cm, správnou orientaci a scale 1. Pro umístění použít jednou převod z návrhu `(−100Y, 100X, 100Z)`. Například W3 má chodidla (−2800, 4650, 800) cm. Body už převedené v manifestu znovu nenásobit.
3. Připravit UV0 pro opakovaný povrch, společný pás hran a samostatné značky. Cíl 256 px/m pro běžné díly a 512 px/m v detailu. Není nutné vyrábět vlastní velkou texturu pro každou stěnu. UV1 bez překryvu pro případ pečeného osvětlení. Sdílet základní materiály ocel, beton, polymer, emise, sklo a voda, udržet 1–2 materiálové sloty na běžném dílu.
4. Jména například `SM_Arena_Panel_4x4_A`, `SM_Priliv_Rotor_A`, `MI_Arena_SteelWet`, `SK_Arena_Runner`. Vyrobit detailní, střední a vzdálenou podobu s výchozími 100/50/20 % trojúhelníků. Přepínat podle velikosti v obraze. Kritické obrysy hran a týmové znaky ponechat. Opakované rámy a žebra sdružovat po zónách, aby šly skrýt za kryty.
5. Importovat bez automatické kolize. Vizuální komponenty mají vypnutou kolizi i vliv na navigaci a střelecké dotazy. Spodní světlost horních ramp alespoň 3,60 m, pod mostem 7,60 m. Zachovat 33 boxů a čtyři konvexní rampy. Zkontrolovat kapslí o poloměru 42 a výšce 192 cm, sítí paprsků kolem rohů a pády z mostu. U nových zdrojů ověřit uvaření všech odkazů v čistém balíčku.

## 08 • Světlo, zvuk, boj a ovládání

### Dvě různé vody

Vnější moře žije vlastním pomalým rytmem mimo arénu. Pěna, déšť a dálkové výboje zůstávají za průzory, blesk nemění expozici celé obrazovky. V hale použít stabilní základní světlo, místní odlesky a omezený počet stínujících zdrojů. Tmavá silueta musí číst proti stěně, světlejší proti hloubce. U mostu podržet světlo i na spodní straně. Při špatné orientaci upravit jas pozadí dřív než přidat obrysy postav.

Herní hladina je rovina oříznutá na jímku a oba klíny výjezdů. Jemný pohyb normál, pěna u stěn a lokální kruhy při dopadu mají čistě vizuální význam. Bez plošné fyzikální simulace, změny gravitace nebo lomu posouvajícího cíl. Vizuální odchylku kontaktní čáry držet do 2 cm. Kamera má vlastní přechod při ponoření očí ve výšce 1,62 m nad chodidly, s hysterezí ±3 cm proti blikání. Varování o poškození stále používá chodidla. Cákance omezit počtem a vzdáleností, výstřel ani vlna nemění výšku vody.

### Zvuk a informace

[Instruments.cpp](../Source/EternalArena/Instruments.cpp) dnes vytváří krátké syntetické zvuky a dvourozměrnou atmosféru. Navrhuji oddělit lokální UI, vlastní zbraň, prostorové události a prostředí. Tři pevné vrstvy tvoří rotor u T, příboj na jihu a vpusti u výjezdů. U stěny zvuk tlumit podle stejné geometrie, pod mostem přidat krátký kovový dozvuk. Počáteční rozpočet 32 současných hlasů na klienta s rezervou pro rozhodující signály.

| Priorita | Zvuk a chování | Čtení bez zvuku |
|---|---|---|
| 1 · nebezpečí | V 55 s dva krátké odlišné tóny, potom pouze poslední impuls před růstem. Tlumení strojů o 6 dB na 0,8 s. Poškození proudem sdružit, přibližně dva impulsy za sekundu. | Bílo-jantarový šrafovaný pás, šipky nahoru, číslo výjezdu, odpočet a symbol výboje. Nezaměnit za oranžový trojúhelník Žáru. |
| 2 · boj | Nepřekrýt potvrzení zásahu ani směr nepřátelské rány. Výstřel cizí zbraně patří ke zdroji. Pod vodou tlumit hlavně prostředí. | Směrový ukazatel pro střelbu, odlišný spodní pruh pro proud. Zásah potvrzuje server. |
| 3 · orientace | Kovové kroky na mostě, beton na obvodu, mělké cákání dole. Lokální upozornění na obnovu jen u přístupného stojanu do 14 m. | Aktivní model, prázdný prstenec, poslední sekunda a přeškrtnutá ponořená značka. |
| 4 · atmosféra | Turbína, moře, déšť, odtok. Omezit při souběhu, vypnout vzdálené zdroje mimo doslech. | Pomalý rotor, změna lesku soklu a ústup pěny. |

Sluchátka, stereo reproduktory, mono i vypnutý zvuk. Porovnat odpočet kola a sirénu po obnovení hry. Dodat přepínač pro omezení záblesků a pohybu kamery, stálé značky bez blikání a samostatnou hlasitost výstrah. Případná chyba zvukového assetu nesmí umlčet záložní výstrahu.

### Zbraně a předměty

Pro každou zbraň vytvořit detail do ruky s pažemi, odlehčený světový model, náhled na stojanu a siluetu v HUD. Jedna sada kotev pro úchop, podpůrnou ruku, ústí a alternativní výstup. Oba modely vycházejí ze stejného tvaru. Výstřel řeší [Combat.cpp](../Source/EternalArena/Combat.cpp), obraz smí spojit ústí s potvrzeným bodem zásahu. Zpětný ráz je lokální, zásah se nepotvrdí před serverem. Při opakování vstupů potlačit druhý zvuk a záblesk pomocí života, čísla vstupu a potvrzené události.

| Model a zásoba | Levé tlačítko · A | Pravé tlačítko · B |
|---|---|---|
| Spona · dvě ploché čelisti, neomezená | 14 do 48 m, 0,12 s. Krátká bílá čárka a suché cvaknutí, bez trvalé světelné stěny. | 38, disk 25 m/s po 1,6 s, jediný odraz, 0,65 s. Roztočení prstence a ostrý zvuk v bodě odrazu. |
| Píst · masivní válec s bočním ventilem, 8 / +4 / 16 | 76 přímo nebo exploze do 3,5 m, až 60 soupeři a 30 sobě, 0,82 s. Střela 32 m/s, život 2 s. Krátké jádro a tlumený úder. | Vlna 18 do 6 m, ±30°, 0,95 s. Rozpínavý oblouk a odfuk. Na zemi při 55° dolů vlastní odraz, dvojitá ryska a pulz od chodidel. |
| Hřeben · vějíř zubů, 10 / +5 / 20 | Devět paprsků po 11, poloúhel 5°, dosah 24 m, 0,75 s. Krátký široký záblesk a jediný zvuk salvy. | Tři čitelné hroty po 35, směry −8/0/+8°, 16 m/s, 1,2 s, prodleva 1,05 s. Tři dozvuky podle dopadu. |
| Vřeteno · podélná cívka, 5 / +2 / 10 | 70 do 80 m, stopa 0,35 s, prodleva 1,10 s. Tenká linka a krátký vysoký tón. | Šipka 40 m/s až 1 s. Do těla jednou 40, na povrchu pole o poloměru 2,5 m na 1,4 s, jednou 40 na soupeře při viditelnosti. Prodleva 1,35 s. Kruh se uzavírá s koncem zóny. |

Čísla vycházejí z [arzenálu](Arsenal.md). Zásoba znamená první sběr / další dávku / maximum. U omezených zbraní A stojí jednu a B dvě. Přepnutí 0,30 s nesmí zkrátit starší prodlevu. Zachovat jeden součet vějíře před brněním, jediné poškození výbuchem a nahrazení staré zóny novou. W1–W5 mají obnovu 20 s. B1 použije dva segmenty štítu a B2–3 jeden, H1–4 bílý kříž ve výřezu, M1–4 trojici článků. Zachovat zdraví do 100, brnění do 75 a zamezit sběru bez přínosu. Síťová zkouška musí oddělit sebrání od pouhého zhasnutí ve vodě.

### Postava, pohyb a nabídka

- **Postava** — jeden původní pracovní oblek obsluhy elektrárny, kompaktní přilba se světlým průzorem ukazujícím směr, izolované rukávy a přezky. Vlna má modrý kruh s bodem a vodorovný pás, Žár oranžový trojúhelník a šikmý pás. FFA má samostatnou výraznou červenou variantu. Značky viditelné jen přes volný výhled, ne přes T ani K1–16.
- **Animace** — společná kostra, klid, rozběh, běh vpřed i vzad a do stran, zastavení, otočení, odraz, let, dopad, Píst, zásah, smrt, návrat, zvednutí zbraně, A/B a přepnutí. Vyrobit vrstvy trupu, rukou a nohou. Přidat masku ochrany po návratu. Animace na místě, posun vždy určuje simulace. Mezery v póze, plování chodidel a průnik rukou kontrolovat na všech rampách při 60/120/240 Hz.
- **Napojení** — rozšířit [FAvatarMotion::Sample](../Source/EternalArena/AvatarMotion.h) o směr pohybu vůči pohledu, kontakt, vertikální rychlost a potvrzenou akci. Vlastní ruce čtou predikci, ostatní postavy interpolovaný stav. Přechod do nového života vyčistí pózu. Server nepotřebuje kostru. [Rozdělení taktiky a vstupů](Boti.md) zůstává zachováno.
- **Nabídka a HUD** — v kartě Přílivu ukázat krátký výklad cyklu, start bez dalších kliknutí, osobní skóre v existující tabulce. Pod časem kola krátký stav jímky s ikonou a sekundami do přechodu, při pobytu dole navíc směr bližšího dosažitelného výjezdu. Priorita patří zaměřovači, zdraví, munici a týmu. Ověřit 960 × 540, 1280 × 720, 1920 × 1080 a široký formát, delší české názvy a odstíny šedi. Zachovat myš, WASD, držený skok, česká čísla bez Shiftu, NumPad, Q, kolečko, H/F1, Tab, Esc a volitelné XInput. R a devět startů pouze v tréninku.

## 09 • Jak poznáme, že změna pomáhá

### Síť a pravidla

Ponechat [původní postupy 0.6](Tymy.md) a přidat budoucí `Tools/test_tide.py` pro aritmetiku, `TideChecks.cpp` pro pravidla a `Tools/Test-Tide.py` pro samostatné procesy. Zkušební nastavení smí existovat jen v řízené místní zkoušce. Běžný klient nesmí posouvat příliv, hráče ani body.

| Zkouška | Důkaz pro přijetí |
|---|---|
| Hodiny | Prověřit krok před, v a po 0, 3300, 3480, 3600, 3840, 4200, 6600, 6960 a 7200. Navíc d = 0, 1, 1199, 1200 a 1201 mm na obou rampách a ve skoku. Stejná výška na serveru i u klientů pro stejný potvrzený krok. |
| Pohyb a život | Po ustálení při 0,6 m běh 5 m/s, bez zranění. Dvě sekundy hluboko odečtou 20 HP při 0 i 75 brnění. Vyzkoušet přerušované ponoření, odraz, úmrtí a návrat, zásah v krocích 239/240/241 po odhození i souběh poslední rány s proudem. |
| Předměty a starty | Zkusit všechny typy, souběh, plné zásoby, časovač pod hladinou a současné vynoření. Pro každou fázi alespoň 100 výběrů startu na stranu s různým obsazením. Nula mokrých startů, dvojích přídělů a škod spojenci. |
| Čas přes změnu kola | Vynutit přerušení dvě sekundy před vzestupem, návrat v limitu, propad pod dva, výsledky, nové kolo, shodu po 600 s i dřívější prodloužení. Kontrolovat stav po prvním platném přehledu. Žádné dvojí hlášení sirény. |
| Síť | Dva, čtyři a osm skutečných procesů klientů přes loopback, zvlášť 1+3 a 4+4 s boty. Oba módy přímo i s přidanými 40 ms v každém směru, přibližně 1 % ztrát, duplikacemi a přeházením. Odmítnout devátého, vrátit odpojeného a připojit nového ve všech pěti fázích. |
| Měření shody | Porovnat `Round/ActiveSteps`, hloubku ze stejné polohy, účinek, životy, skóre a generace. Nula neshod potvrzených událostí. Po ustálení do 0,5 s od posledního vstupu rozdíl stojícího hráče do 1 cm. Za pohybu p95 korekcí u vody nejvýše o 5 cm nad suchým párem. Zvlášť vyhodnotit úmyslné odhozy a návraty. |
| Maximální zátěž | Zvlášť otestovat interní kapacitu 16 pozic, 128 projektilů a 16 zón. Fyzicky nejvýše osm účastníků zápasu. Zaznamenat velikost každého typu datagramu včetně hlavičky, RTT, skutečné ztráty, čekající události a obnovu stavu. Nula nad 1 200 B a žádná ztracená platná akce po dorovnání. |

**Opakovat původní regrese.** Kontroly dat a navigace, `EternalArena.Priliv.EditorPlay`, `BotLayers`, [pohyb](../Tools/Test-Priliv.ps1), [zbraně](../Tools/Test-Duel.py), [FFA](../Tools/Test-Classic.py), [týmy a nabídka](../Tools/Test-Harbor.py) a [boti](../Tools/Test-Bots.py). Zahrnout 35 scénářů arzenálu, 55 týmových podmínek a 1 033 kontrol pohybu v suchém profilu. Přidat mokré varianty. Nadále vyžadovat 5,60 m, navázaných 7,70 m přes R1 a 1,0833 s z pruhu na W3 v původním [testu tréninku](Tests.md).

### Hraní s lidmi

Pro 2, 4 a 8 účastníků v obou módech připravit nejméně dva páry kol Sucho / Cyklus na velikost a mód. Vystřídat pořadí a strany. Jednu dvojici kol hrát výhradně s lidmi, druhou s boty tam, kde to počet dovolí. Pro dva zvlášť člověk proti člověku a člověk proti botovi. Pět obtížností dále vyzkoušet ve scénářích úniku. U sehrané skupiny i nováčků oddělit výsledky podle zkušenosti. Zapisovat počet skutečných lidí a botů, předčasně ukončená kola a počet pozorování.

- Alespoň čtyři z pěti nových hráčů do dvou sekund správně označí tým i únik při siréně bez zvuku. Při chybě upravit tvar, kontrast nebo polohu ukazatele.
- Při více než 10 % úmrtí do 3 s od návratu nebo nárůstu o více než 5 procentních bodů oproti suchu zkontrolovat přímé výhledy a výběr startů. Rozhodovat až po alespoň 30 návratech za podmínku, jinak přidat kola.
- Zapsat dobu na W3, podíl fragů z mostu, použití obou výjezdů, B1 a smrt proudem. Při opakovaném zvýšení podílu fragů z mostu o 15 procentních bodů nebo více zkusit nejprve kratší maximum 35 s a delší odliv 60 s. Celkem stále 120 s. Měnit jednu příčinu po druhé a přepočítat všechny hranice.
- Přesáhne-li proud 15 % úmrtí bez zásahu soupeře, rozlišit nepochopenou výstrahu, uváznutí a dobrovolný risk. Nejdříve zvýraznit šipky a čas, potom porovnat 8 proti 10 HP/s. U 8 HP/s přepočítat dávky. Pokud se po vyschnutí nikdo nevrací pro B1, prověřit čitelnost otevření a cestu z mostu.

**Dva skutečné počítače.** Se souhlasem účastníků použít stejnou sestavu na důvěryhodné privátní síti, stejná první tři čísla IPv4 a povolený UDP 28742. Založit přes menu, připojit kódem, vystřídat hostitele, vyzkoušet špatný kód, návrat během výstrahy, odchod hostitele a nový zápas. Ověřit skóre a čas bez sdílení kódu v protokolu. Žádný veřejný server. Když fyzická zkouška neproběhne, zůstává položka otevřená.

### Výkon při plném zápase

Cíl 120 FPS dává **8,33 ms na snímek**. Následující rozpočty jsou cíle pro vývojový počítač. Časy vláken a GPU se mohou překrývat. Nesčítat je do jedné hodnoty.

| Metrika | Cíl p95 | První zásah při překročení |
|---|---:|---|
| Celý snímek | ≤ 8,33 ms, p99 ≤ 12,5 ms | Rozlišit CPU, GPU, čekání a načítání. Vypsat i nejhorší snímky. |
| Herní vlákno hostitele včetně serveru | ≤ 4,0 ms | Měřit boty, kolize, aktualizaci kostry a zvukové dotazy zvlášť. |
| Vykreslovací vlákno | ≤ 4,0 ms | Seskupit stejné díly, omezit počet samostatných materiálů a dynamických komponent. |
| GPU celkem | ≤ 7,5 ms | Z toho předběžně 3,5 ms hala a světla, 1,2 voda a počasí, 1,1 postavy a zbraně, 0,9 efekty, 0,8 obrazové úpravy a HUD. |
| Serverová simulace včetně AI | ≤ 3,0 ms na provedený krok, p99 ≤ 6 ms | Maximálně 16,67 ms na periodu, hlídat frontu, žádné vynechané kroky ani změna fyziky. |

**Postup měření.** Win64 Development, 1920 × 1080, 100 % vnitřní rozlišení, bez dynamického rozlišení, VSync i limitu FPS. Zaznamenat GPU, CPU, ovladače, sestavu, kvalitu stínů, vyhlazování a seed scénáře. Po dokončení kompilace shaderů zahřát jednu periodu, poté třikrát zaznamenat 120 s v reálném čase. V zátěžovém scénáři prodloužit jen limit fragů, aby při měření neskončilo kolo. Vedle toho odehrát i nezměněný běžný zápas.

Na hostiteli nechat jeden vykreslovaný pohled a sedm serverových botů. Zopakovat s klientem proti samostatnému serveru a sedmi dalšími účastníky bez vykreslení na témže PC. Výsledky neslučovat. Stejnou kamerou projet R1, ústí vody v čase 55–70 s, osm postav a souběžné salvy pod mostem, přechod pod hladinu a pohled na moře z W3. Uložit časovou stopu z Unreal Insights, přehled GPU a počty vykreslovaných objektů. Při změně konkrétní zóny porovnat také cenu se skrytou novou vrstvou. Přijmout až po splnění limitů ve všech třech průchodech. Studený první start a případné škubnutí při prvním použití zvlášť.

## 10 • Předání a rozhodnutí o další mapě

### Kontrolní seznam dokončeného Přílivu

- [ ] **Hratelnost.** Oba režimy, všechny zbraně, předměty, starty i trénink fungují. Hráči rozumějí riziku vody a nemají neřešitelný start. Změny mají porovnání se suchou verzí.
- [ ] **Síť a boti.** Přímé i zhoršené spojení, nová hra, návrat a dvě fyzická PC mají uložený protokol. Alespoň jednou deset minut v reálném čase s jedním klientem a třemi boty bez uváznutí a chyb přechodu. Pět úplných cyklů doložit číslem kroku 36 000, případné zvýšení limitu pro tuto zkoušku výslovně zapsat.
- [ ] **Obraz a zvuk.** Schválený vzorek je dotažený ve všech zónách. Ruce, postavy, osm režimů, stanoviště, HUD, menu, zvuk i výstrahy mají finální podobu. Bez viditelných zástupných objektů, změněných zásahových objemů a nečitelných míst.
- [ ] **Výkon.** K dispozici jsou tři běhy na konfiguraci, percentily, nejhorší místo, velikost přenosů a přehled oprav. Zkouška prázdné mapy sama nestačí.
- [ ] **Čisté sestavení.** Z ověřeného klonu konkrétní revize sestavit editor i Win64 podle [návodu](../README.md), vytvořit balíček pro `/Game/Maps/L_Priliv`, zahrnout manifest, navigaci, nastavení, vazby na modely, materiály, animace, zvuk a české texty. Zkontrolovat [Build.cs](../Source/EternalArena/EternalArena.Build.cs) a [balení](../Config/DefaultGame.ini). Ověřit start bez lokálního Blenderu, pracovních cest a cache, myš, klávesy, návrat z LAN a nové kolo.
- [ ] **Předání.** Ponechat `Hratelne-0.6`. Novou složku navrhuji `Hratelne-0.7/Windows` se spuštěním přes `EternalArena.exe`, český stručný návod, plnou složku se závislostmi, snímky a protokol mimo balíček. Zapsat požadované systémové komponenty, velikost, revizi, známá omezení a přenosný seznam knihovny. Prověřit diff, původ aktiv, citlivé údaje a zálohu zdrojů. Vydání či publikaci řešit samostatně.

**Rozhodnutí.** Příliv je hotový po uzavření všech šesti bodů, schválení pohledu a hraní uživatelem a odstranění závad, které brání férovému dohrání. Pokud některý důkaz chybí, zůstane konkrétní bod otevřený. Potom lze vybrat další mapu a prokázat znovupoužití první sady dílů. Tím bude dokončena první aréna. Zbytek hry dál sleduje původní plán.

## 11 • První pracovní balíček na zítřek

**Cíl pro první předání** — opakovatelný záznam suchého zápasu a samostatná kontrola časové osy budoucí vody. Modelování může počkat na C.

1. Zkontrolovat aktuální větev, stav editoru a cizí změny. Vyjít z ověřené 0.6 v oddělené pracovní větvi. Zapsat SHA, verzi UE a otisky `Priliv.json`, `Priliv.nav.json`, `Movement.json`, `Classic.json` a `L_Priliv.umap`.
2. V čisté kopii zopakovat dle [protokolu](Tymy.md) testy dat, pohybu, menu, arzenálu a čtyř klientů s boty. Nejprve ověřit, že výchozí data souhlasí s balíčkem. Při odchylce ji vysvětlit před úpravou pravidel.
3. Připravit záznam šesti tras, pěti pohledů a matice 14 startů. Uložit vstupy, snímky, průchody a síťové statistiky odděleně od zdrojů. První lidské kolo zaměřit na W3 proti B1. Připravit další obsazení 4 a 8.
4. Sepsat schéma `tide_cycle`, pevné vzorky výšky a hranic a ověřit jejich výpočet mimo hru. Zahrnout i uzel 97, rampy, návrat S13/S14 a B1 sebraný v 54. sekundě. Připravit návrh změny formátu s měřením velikosti.
5. Předložit srovnávací záznam a seznam rozhodnutí o geometrii. Až po přijetí A připojit výpočet do hry, nejprve jako číselný ukazatel hladiny v místní zkoušce. Dalším malým výstupem B bude dvojice klientů se shodným průběhem celé periody.
