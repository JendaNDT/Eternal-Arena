# Příliv 0.7 C • Jak boti reagují na vodu

**V zápase teď rozhoduje i cesta zpět.** Bot se může vydat pro B1 a po odlivu se vrátit. Když by se zdržel moc dlouho, zvolí jiný cíl. Při výstraze v jímce přeruší souboj, vybere rampu a vyjede na obvod. Když ho tam soupeř shodí za plného přílivu, stejná voda ho zpomalí i zraní.

**Zkus si to** ve Windows přes `EternalArena.exe` → **Na tomto PC** → **Cyklus / 2 min** → **Spustit zápas**. Enter z úvodní obrazovky založí týmovou hru se třemi boty. Pro víc příležitostí k pozorování nastav sedm botů. Z ochozu W3 sleduj při čase 9:05 prostor okolo turbíny a oba výjezdy. V 9:00 začne stoupat voda. V 8:00 je zase sucho. Bot může být venku už před sirénou. Zkus ho v 8:50 shodit vlnou Pístu. V nabídce můžeš kdykoliv založit i Sucho. Trénink zůstává suchý.

![Naměřené trasy z jímky a porovnání s předchozí verzí](Unik/unik.svg)

[Mapa ve velkém](Unik/unik.svg) · [Výsledky kol](Unik/mereni.json) · [Starty](Unik/starty.csv) · [Souřadnice výjezdů](Unik/trasy.jsonl) · [Řízené pokusy](Unik/pokusy.csv)

## Co se změnilo

- [Generátor](../Tools/navigation.py) ověřuje výšky spojnic vůči obdélníkům jímky a obou ramp. V [grafu](../Design/Priliv.nav.json) zůstávají všechny původní pozice a spoje. Ze 186 uzlů je 48 na dně a 138 vzájemně dostupných nahoře. Z 1 430 vodorovných směrů leží 414 dole. Pro každý dolní uzel jsou uložené oba následníky a zbývající délky až nahoru. Na R1 a R2 voda v maximu dosáhne 75 % výjezdu, hluboká část končí ve 45 %. U pádů D1–D3 jsou zaznamenané orientační časy průchodu výškami 3 a 1,8 m při volném pádu z hrany. Taktika vyhodnocuje skutečnou polohu a dopad.
- [Plánování](../Source/EternalArena/BotPlan.cpp) započítá připojení ke grafu, rozběh, změny směru podle rychlosti otáčení, přechod z 8 na 5 m/s, u pádu přirážku 0,3 s a na úkol 0,35 s. Pro návrat přidá otočku, cestu kratším výjezdem a rezervu 1,5 s. Část cesty po začátku stoupání počítá pro vstup konzervativně jako mokrou i do svahu. Nový dolní cíl musí stihnout před výstrahou a bezpečný návrat před krokem 3841. Jde o odhad. Střelba a odhoz ho mohou změnit.
- [Server](../Source/EternalArena/BotServer.cpp) při změně fáze vynutí nové rozhodnutí. Sleduje veřejnou hladinu, vlastní polohu a rychlost, terén pod nohama i před brzdící postavou. Kontrola dopadu brání bojovým skokům do zaplavené jímky. Vidění, paměť a obtížnosti zůstávají omezené [pěti profily](../Design/Bots.json). Zatopení neukazuje, kdo sebral předmět. V Suchu ani rozcvičení se tato omezení cest nepoužijí.
- [Únik](../Source/EternalArena/BotFlood.cpp) má přednost před útokem, úhybem i léčením. Pro cestu ven zůstane dno průchozí i po uzavření vstupu. Po pádu server hledá připojení na dolní síť s průchodem kapsle. Cena trasy zahrnuje čas, expozici hluboké vodě s vyšší vahou při ≤52 HP a viditelného soupeře poblíž rampy. Změna rampy stojí v odhadu 1 s. Na svahu bot pokračuje k horní hraně. Blokovaný přístup se přepočte hned. Po 1,25 s bez postupu dostane přednost jiný mezibod, po druhém pokusu jiný dostupný výjezd.
- Taktika vrací `FAction`. [BotInput](../Source/EternalArena/BotInput.cpp) dál tvoří standardní `FIntent`. Simulace, zbraně, účtování vody, kolize, čas i síťový formát zůstaly z B. Běžná hra nepoužívá zkušební vynucení výjezdu. Žádné teleporty, doplnění životů nebo zvláštní fyzika pro boty.

## Řízené úniky ve Windows

[Zkouška v UE](../Source/EternalArena/EscapeChecks.cpp) nastaví výchozí podmínky, pak po 60Hz krocích volá rozhodnutí bota, běžnou simulaci s kolizemi, poškození vodou a sběr. Cílem je dosáhnout na zemi alespoň 3,96 m. Při vynucení směru se z výběru vyřadí druhý výjezd. Omezení platí jen v testu. Při siréně nesmí bot ztratit žádné HP. Při plné vodě musí přežít. V každém kroku se kontroluje úkol, vstup, pořadí, život a přerušení palby. Jde o skutečnou herní simulaci z řízených počátečních poloh, běží zrychleně bez klienta.

| Případ v CSV | Pokusy prošly | R1 / R2 | Nejdéle v krocích | Minimum HP |
|---|---:|---:|---:|---:|
| 0 · Siréna, čelem po cestě, každý výjezd zvlášť | 480/480 | 240 / 240 | 501 | 100 |
| 1 · Totéž otočený o 180° | 480/480 | 240 / 240 | 504 | 100 |
| 2 · Plné 3 m, volná volba | 240/240 | 105 / 135 | 493 | 30 |
| 3 · Siréna, volná volba | 240/240 | 102 / 138 | 326 | 100 |
| 4 · 18 HP u H4, soupeř, siréna | 5/5 | 5 / 0 | 287 | 18 |
| 5 · Odhoz vlnou Pístu z obou stran při 3 m | 10/10 | 5 / 5 | 317 | 41 |
| 6 · Pády D1, D2 a D3 do plné vody | 15/15 | 5 / 10 | 531 | 32 |
| 7 · Devět míst mimo uzly včetně rohů a krytů | 45/45 | 25 / 20 | 522 | 25 |

Každý profil absolvoval 303 pokusů, dohromady **1 515/1 515**. První čtyři případy začínají na všech 48 spodních uzlech včetně úpatí obou ramp. Ani jeden pokus nevyžadoval nouzový přepočet po uváznutí a v žádném se neopakoval předchozí mezibod po jednom jiném. Chování při záměrném zablokování kontroluje zvlášť [BotLayers](../Source/EternalArena/BotChecks.cpp) na malé zkušební síti. Při vývoji selhávalo napojení po pádech a volba výjezdu u zakázaného ústí. Po opravě se znovu projela celá matice včetně nejslabšího profilu.

## Deset minut v reálném čase

V každém řádku hrál jeden automatizovaný klient proti botům či s nimi. Ve FFA je skóre podle pořadí hráčů, v TDM podle stran Vlna / Žár. Limit bodů byl pro měření zvýšen na 1 000, čas a rychlost zůstaly stejné. Každý ze 12 zápasů dokončil 36 000 aktivních kroků za 599,986 až 600,011 s. V každé mokré variantě tedy proběhlo pět celých cyklů. Jedno PC, samostatný server a klient, místní UDP, zabalená hra bez vykreslování. Žádný člověk zápasy neřídil.

| Režim a počet včetně klienta | Podmínka | Skóre | Smrt do 3 s / návraty | Fragy z mostu / připsané | W3 v sekundách | B1 | R1 / R2 |
|---|---|---|---:|---:|---:|---:|---:|
| FFA 2 | Sucho | 4, 7 | 0/11 | 0/11 | 1,10 | 7 | — |
| FFA 2 | Cyklus | 1, 12 | 0/15 | 0/14 | 2,73 | 7 | 1 / 1 |
| TDM 2 | Sucho | 4 / 12 | 0/16 | 0/16 | 2,60 | 14 | — |
| TDM 2 | Cyklus | 2 / 6 | 0/12 | 1/10 | 2,85 | 6 | 6 / 0 |
| FFA 4 | Sucho | 20, 37, 26, 35 | 1/117 | 5/118 | 16,18 | 17 | — |
| FFA 4 | Cyklus | 34, 40, 29, 33 | 6/142 | 9/139 | 16,82 | 8 | 4 / 4 |
| TDM 4 | Sucho | 41 / 44 | 0/84 | 0/85 | 18,10 | 18 | — |
| TDM 4 | Cyklus | 20 / 37 | 2/69 | 3/63 | 14,77 | 10 | 5 / 2 |
| FFA 8 | Sucho | 61, 57, 53, 61, 57, 46, 53, 65 | 44/450 | 17/453 | 25,87 | 18 | — |
| FFA 8 | Cyklus | 56, 66, 58, 70, 56, 57, 62, 71 | 59/491 | 23/496 | 26,52 | 10 | 6 / 5 |
| TDM 8 | Sucho | 115 / 130 | 5/244 | 12/245 | 44,42 | 19 | — |
| TDM 8 | Cyklus | 83 / 97 | 5/178 | 10/180 | 52,53 | 10 | 11 / 5 |

**Výsledky pro výběr tras.** Při cyklu se únik zapnul 78krát. Z toho bylo 33 výjezdů R1 a 17 výjezdů R2, 16 zachycení u horní hrany bez prokázaného výjezdu a 12 přerušení smrtí po zásahu soupeře. V 0 z 78 epizod se ve vzorcích objevila střídavá posloupnost mezibodů A–B–A–B. Žádné překročení limitu uváznutí v 29 284 oknech 6 s a 19 248 oknech 12 s. Nejmenší úhlopříčky prostoru průchodu byly 6,51 a 9,39 m. Počítají se souvislá okna jednoho života, 4 vzorky za sekundu, hranice 3 a 8 m. Kontrola odhalí i přešlapování, ale nemůže vyloučit každý krátký chybný krok.

**Co znamená graf.** Archivní B a nová C běžely vždy jeden zápas s jedním řízeným klientem a třemi boty. Při maximu od 70. do 110. sekundy každého cyklu počítám vzorky živých botů s chodidly níže než 180 cm. Výška je zaokrouhlená na cm. Ve FFA mělo B pod hranicí 240 z 2 140 vzorků a C 17 z 2 126. V TDM to bylo 465 z 2 241 a 24 z 2 240. Každý vzorek odpovídá 0,25 sekundy jednoho bota. Všechny tři postavy se mohou počítat zároveň. Celá expozice včetně růstu a poklesu je v datech `water.bot.deep` podle hloubky v mm. Kola nemají stejný náhodný průběh. Pokles je popis těchto konkrétních her.

**Jímka a předměty.** Pro pobyt v jímce beru chodidla ve výšce pod 3 m v obdélníku 18–54 × 12–44 m. Bez svahů R1/R2 a bez mostu. Z 46 274 živých vzorků botů na suchu jich bylo uvnitř 16 215 (35,0 %), s cyklem 7 006 ze 46 513 (15,1 %). Součet času v hluboké vodě všech šesti kol byl 32,5 s. Z 51 sběrů B1 při cyklu jich boti 39 provedli při dalších odlivech. Totéž platí pro 26/34 u W5, 34/45 u H4 a 20/25 u M3. Návrat znamená sběr od druhého cyklu v prvních 55 s. Nepředpokládám, že se vrátí stejná postava. Při kladné hladině se žádná z těchto čtyř položek nesebrala.

**Priorita přežití.** Všech 15 mokrých vzorků do pěti metrů od H4 mělo úkol Únik. Jeden byl při nejvýše 52 HP. Ve 14 doplňkových zrychlených hrách to bylo dalších 36/36, včetně 9/9 při nízkém zdraví. Samostatný pokus 4 v tabulce testuje pokušení sebrat ještě dostupnou lékárnu při siréně. Vzorky při plné vodě pokrývají už zatopený cíl.

## Rozhodnutí o vyvážení

**Ponechat 55/5/10/40/10 s, 10 HP/s i původní rozměry.** Technické podmínky úniku jsou splněné. Na konečné potvrzení čitelnosti a férovosti čekají hry lidí.

- **Most.** Podíl fragů z mostu ve smíšených kolech vzrostl ze 34/928 (3,7 %) na 46/902 (5,1 %). Jde o pozici útočníka v okamžiku připsání, v půdorysu mostu při výšce 8 m ± 10 cm. Ani jedna z šesti dvojic nedosáhla nárůstu o 15 procentních bodů. Nebyl důvod zkracovat maximum na 35 s. Pobyt na zemi do 1,5 m od W3 stoupl v součtu ze 108,27 na 116,22 s, sběry Vřetena z 93 na 99. Čas se sčítá za všechny hráče včetně souběhů.
- **Proud.** V mokrých smíšených kolech nezpůsobil poslední poškození při žádném ze 788 úmrtí botů. Všech 30 smrtí proudem ze 126 úmrtí zkušebního klienta připadlo na řízení, které vůbec nečte výstrahu. 18 se připsalo soupeři. Ze 12 vlastních smrtí bez připsání soupeři bylo všech 12 elektrických. To překračuje 15 % u zkušebního klienta. U botů je jmenovatel vlastních smrtí nulový. Tohle srovnání měří reakci programu na vodu. Lidské porozumění šipce nebo dobrovolný risk jím zjistit nelze. Neoslabuji proud podle chování testovacího ovladače.
- **Návraty.** Podle [suché metodiky](Priliv-sucho.md) vstupuje do jmenovatele jen nový život po smrti, který buď skončil smrtí, nebo trval aspoň 180 kroků. První start se nepočítá. Ve smíšené FFA pro osm jsem zkontroloval překročení 10 % (44/450 → 59/491, tedy 9,8 → 12,0 %). Nárůst o 2,2 bodu je pod druhým prahem +5. Z 59 rychlých úmrtí mělo 11 přímou viditelnost při startu. Vodu jako příčinu posledního poškození nemělo žádné.
- **S4 a S5.** S4 se změnilo ze 3/47 na 11/51, S5 z 11/75 na 20/89. Na S5 nebyl při žádném z 89 návratů v mokré variantě přímý výhled soupeře na tělo ani oči. Všech 20 rychlých úmrtí zde připadlo na boty, u 19 chyběl do smrti i první sběr zbraně. Poslední polohy leží až po výběhu kolem krytu K4. [Výběr startu](../Source/EternalArena/Combat.cpp) kontroluje odstup, pohled soupeře, hrozbu střel a nedávné použití. Odměňuje start aspoň 10 m daleko bez viditelnosti a hrozby. Nepředpovídá první zatáčku za krytem. Také ve zrychlené FFA sedmi botů stálo S4 v cyklu 10/45 a S5 13/77. Úprava startů naslepo by přesunula hráče z krytu jinam. Před modelováním je potřeba s lidmi porovnat výběh kolem K4 k W1 a cestu od S4 k mostu.
- **S14.** V plné FFA šlo o 3/18 na suchu a 1/9 při cyklu. Ve zrychleném zápase sedmi botů 11/20 a 3/8. Vzorky pro samotný start jsou pod 30 a zavření S13/S14 část kola mění výběr. Dalším místem ke sledování je proto první zatáčka od S14. Výsledky neprokazují zlepšení tohoto startu.

## Další hry a kontroly

**Druhá dvojice pro každou velikost a režim.** Místo lidí hrálo 2, 4 nebo 8 samostatných klientských procesů bez botů, vždy jedno kolo Sucho a jedno Cyklus. Standardní limit 25 bodů FFA, 35 TDM a 10 min plus případné prodloužení. Tyto sondy útočí Sponou a neplánují cestu k protivníkovi. Například ve dvou se v suché FFA ani jednou nevyřadily a ve dvou týmových hrách bylo 0:0. V osmi se FFA dohrála na 25 bodů na suchu po 11 449 krocích, s cyklem po 12 409. Tyto páry ověřují přenos, běžné ukončení a skóre. Pro úsudek o hratelnosti mají slabou vypovídací hodnotu.

**Doplnění malého vzorku.** Protože ve smíšené hře dvou bylo v každé podmínce méně než 30 návratů, přidal jsem zrychlené zápasy pouze serverových botů na stejné mapě. Ve FFA dvou bylo rychlých úmrtí 0/30 při Suchu a 0/34 při Cyklu, v TDM 1/37 a 0/32. Celkem bylo 12 kol pro 2, 4 a 7 botů na stupni 3 a dvě další mokré FFA čtyř botů na stupních 1 a 5. V osmi mokrých hrách dokončili 122 výjezdů, z toho 71 přes R1 a 51 přes R2. Ve 3 z 1 152 úmrtí byl poslední příčinou proud, ve všech třech případech se frag připsal soupeři. Na obtížnosti 5 měla čtyřčlenná FFA 35/228 rychlých úmrtí, z toho 5/22 na S4. Nevyvozuji z ní dopad vody bez stejného suchého páru. Žádné překročení limitu uváznutí. Zrychlené hry měří chování při stejných simulačních krocích bez skutečného síťového provozu.

### Síť a návraty

- Čtyři samostatní klienti a čtyři boti, oba režimy s cyklem přímo i se zhoršením. Čtyři zkoušky po 141 s na hlavním klientovi, odpojení druhého klienta po 720 krocích a opětovný vstup do rozehraného kola. Souhlasilo 2 324 kontrol tabulky. Po návratu se ověřila totožnost a úmrtí. Přímé průměrné RTT bylo 13,04 ms pro FFA a 12,35 ms pro TDM. Přes zkušební přeposílání paketů bylo 105,25 a 105,26 ms. Z 259 591 paketů bylo vynecháno 2 598, přidáno 2 356 kopií a dalších 3 625 zpožděno. Maximum 1 160 B z povolených 1 200 B.
- Dva další zápasy čtyř klientů se čtyřmi boty měly běžné limity bez vynuceného odchodu. Přímá FFA skončila na 25 bodech po 10 693 krocích, týmová hra přes zhoršený přenos 33:35 po 14 794 krocích. V druhém případě chybělo 2 086 z 208 575 paketů, průměrné RTT bylo 105,42 ms. Výsledky souhlasily u všech klientů. U FFA mělo 13 ze 128 návratů rychlý konec. Také zde je třeba sledovat výběh ze startů v plné aréně.
- [Kontrola cyklu](../Tools/Test-Tide.py) zopakovala 152 361 vnitřních kontrol a 12 běhů serveru s 2, 4 a 8 klienty v obou režimech. Přímo i se ztrátou pro 4 a 8. Ve dvou byly opožděné příchody v pěti fázích zvlášť ve FFA přímo a TDM se ztrátami. Další dvojice zahrnuly přerušení a návrat v krocích 3478 a 3483. Shoda 406 056 přijatých stavů se serverem. První poškození v kroku 3846, po dvou výjezdech řízená smrt v 5146, obnova B1 a jeho zpřístupnění v 7200, testy chybné verze, devátého připojení a neopakování sirény prošly. V šesti zhoršených bězích se ztratilo 6 472 z 646 795 paketů. Maximum 1 160 B.
- Dvě samostatné zkoušky Classic se 4 a 8 klienty včetně zhoršené FFA s návratem a plnou arénou prošly. Při zhoršení 909 ztrát z 90 785 paketů, průměrné RTT 105,9 ms. Arzenál přímo i se ztrátami prošel 35 scénami v každém běhu, včetně 16 obnov předmětů. Navíc prošla samostatná hra s jedním klientem i normální vstupy ve dvojici.
- Síťový provoz byl výhradně přes místní smyčku. Zhoršení zajišťuje zkušební skript. Nejde o měření na internetu nebo dvou počítačích. Žádný nový síťový příkaz neovládá rozhodnutí bota.

### Suchá reference a ovládání

UE 5.9, Win64 Development z čistého exportu zdrojů. V editoru prošly BotLayers i EditorPlay včetně 40 kontrol klávesnice. Mimo engine prošlo 32 testů nástrojů. V balíčku prošlo 1 033 kontrol tréninku, 100 opakování na každý krok 60/120/240 Hz. Skok 5,60 m, vrchol 1,225 m, Píst 1,0833 s. Celkem 30 přehrání referenčních tras A, 9 752 kroků, 313 kontrol oprav, nulová odchylka na milimetrovém záznamu, 1 708 startů, 17 dvojic pohledů a 29 pozic na W3. Rozhraní v samostatné sestavě prošlo zkouškou ve dvou velikostech okna s připojením druhého klienta, přepnutím Cyklus / Sucho a návratem do nabídky. Vykreslování probíhalo mimo obrazovku. Snímky jsem kontroloval u nabídky, týmového zápasu, výstrahy, rampy i mostu.

## Jak měření opakovat

Z kořene projektu v PowerShellu po sestavení podle [návodu](../README.md). Cestu k vnitřnímu EXE použij pro oddělené procesy. Balíčky A a B zůstávají samostatné. Pro hraní používej hlavní EXE v adresáři Windows.

```powershell
$game = '..\Hratelne-0.7-C\Windows\EternalArena\Binaries\Win64\EternalArena.exe'
$old = '..\Hratelne-0.7-B\Windows\EternalArena\Binaries\Win64\EternalArena.exe'
python -B -m unittest discover -s Tools
python -B Tools/Test-Escape.py $game
python -B Tools/Test-Bots.py $game --clients 1 --bots 3 --cycle --dry --complete --endurance
python -B Tools/Test-Bots.py $game --clients 4 --bots 4 --teams --cycle --rejoin --seconds 141 --impaired
python -B Tools/Test-Tide.py $game --clients 8 --teams --impaired
python -B Tools/Test-Harbor.py '..\Hratelne-0.7-C\Windows\EternalArena.exe' --pair
```

`--dry` zapíná záznam z etapy A. Vodu řídí výhradně `--cycle`. Přepínač `--endurance` zvyšuje limit skóre. Bez něj se při `--complete` hraje na běžný limit. Pro opakování druhého režimu vynech nebo přidej `--teams`. Přímý přenos je bez `--impaired`. Zkoušky návratu byly také bez zhoršení, u přímé týmové hry navíc s `--render --split`. Další příkazy jsou v [regresích B](Priliv-cyklus.md).

Pro celou srovnávací sérii použij níže uvedený příkaz. Běží postupně, proto počítej s několika hodinami. Původní běhy probíhaly v souběžných skupinách na oddělených portech. Vždy vytvoř nový adresář. Samotné zpracování stejných uložených logů lze zopakovat bez obou voleb pro EXE.

```powershell
$run = 'Generated/Serie-' + [guid]::NewGuid()
python -B Tools/Tide-Matches.py $run "$run/Souhrn" --game $game --before $old
```

- [Vyhodnocení](../Tools/Tide-Matches.py) používá [definice A](../Tools/Dry-Matches.py). M znamená jednoho řízeného klienta a ostatní boty, P výhradně automatizované klienty a S zrychlené boty. R označuje čtyři klienty se čtyřmi boty na běžný limit. F/T rozlišuje režim, číslo počet účastníků, D/W Sucho a Cyklus. Číslice za W určuje zvláštní obtížnost. Hodnoty `water` měří živé vzorky po 15 krocích nebo počty událostí. Nezapsané četnosti jsou nulové. Doba v okolí W3 v `deck.frames` je v krocích po 1/60 s.
- V `trasy.jsonl` je na řádek jeden dokončený výjezd, souřadnice v cm na východ a jih. Počátek a konec podle změny úkolu, mezi nimi vzorky 4 Hz. Graf zvýrazňuje nejdelší zaznamenanou cestu každým výjezdem ze skupiny M. Zachycení na hraně bez výjezdu, smrt, případně odliv na místě zůstávají samostatně v `escapes`. V [řízené zkoušce](../Tools/Test-Escape.py) je `required=-1` volná volba, 0 znamená R1 a 1 R2. `dry` označuje poslední výstup nad 3 m, `ticks` dojezd na horní hranu a `hp` minimum.
- Pro opakování a kontrolu jsou přiložené anonymní výsledky. Úplné pracovní logy, adresy a binární balíčky do repozitáře nepatří.

## Co zbývá před modelováním

Podle [plánu dokončení](Priliv-dokonceni.md) stále chybí páry s lidmi na dvou fyzických počítačích, vystřídání stran a pořadí, zkušených hráčů a nováčků. Ověřit, že aspoň čtyři z pěti nováčků do dvou sekund beze zvuku poznají tým i směr bezpečného výjezdu. Zaměřit se na S4, S5 a S14 a v malých vzorcích doplnit návraty. Pokud se v lidských zápasech opakovaně zvýší podíl fragů z mostu o 15 bodů, samostatně porovnat kratší maximum. Při vysokém podílu úmrtí proudem bez připsání nejdřív ověřit čitelnost výstrahy. K porovnání je k dispozici Sucho a původní sestava B. Výtvarná etapa D zatím nezačala.
