# Příliv 0.7 D • Bílý proud

**Hratelný výtvarný vzorek na mapě L_Priliv.** Při schvalování rozhoduje pohled hráče z okraje jímky, průchod z B1 k západní rampě a průhled z mostu k moři. Zbytek elektrárny používá jednodušší společné prvky. [Plán dokončení](Priliv-dokonceni.md) pokračuje až po posouzení tohoto úseku.

## Kde začít

- **Půl minuty bez ovládání.** Ve složce Windows spusť `Prohlidka.cmd`. Hra v reálném čase vykreslí deset třísekundových záběrů. Začíná na ochozu a ukáže hladinu, rotor, rampu s výstrahou, stejnou cestu pod vodou, most, B1, podmostí a výhled na moře. Pro srovnání zkracuje napouštění na 6 s. Esc prohlídku ukončí.
- **Volný běh.** Spusť `EternalArena.exe` a vyber **Trénink**. Klávesou 8 začni dole u B1. Otoč se doprava a zvedni pohled na hlavní rotor. Znovu stiskni 8 a vyběhni na sever k ústí R1 po levé ruce. Klávesa 3 postaví hráče k výřezu R1, 9 na začátek cesty přes most. L skryje pomocné čáry. Tento režim je stále suchý.
- **Voda v zápase.** Po spuštění exe stiskni Enter. Ponech **Cyklus / 2 min** a tři boty. Po odpočtu začne skutečný čas kola. V 9:05 zazní siréna, od 9:00 voda stoupá, v 8:50 má 3 m, v 8:10 začne klesat a v 8:00 je dno opět suché. Rozcvičení bez soupeře je suché. Západní rampu hledej severozápadně od turbíny. Zespodu vedou ven bíložluté šipky a jantarové lampy.
- **Stejná hra se starším vzhledem.** Ukonči hru a v příkazovém řádku ze složky Windows spusť `EternalArena.exe -ClassicLook`. Přepínač platí jen pro tento proces. Příští obyčejné spuštění vrátí Bílý proud.

## Co je v enginu

| Část | Provedení |
|---|---|
| Turbína | Dvě čela jednoho stroje mají vlastní rotující díly. Západní rotor má průměr 10 m, východní u mostu 6,5 m. Každý má 18 kroucených lopatek, kužel ze soustružených profilů a prstenec šroubů. Osazení, úchyty a tyrkysové světlo zůstávají pevné. Úhlová rychlost 0,31 rad/s je čistě obrazová. |
| Jímka a rampy | Plocha přebírá tři obdélníky z `FBasin` a výšku ze stejného aktivního kroku jako dosavadní pohled klienta. Vlnění mění normály a průhlednost. Mokré povrchy, kaustika, pěna u stěn a odlesky používají polohu ve světě. Zespodu má plocha vlastní optiku. Nad vodou závisí krytí na rozdílu hloubek, úhlu pohledu a pěně. Obraz odraženého nebe, věže a hrany je počítaný přibližně. Pohyblivé postavy se v něm nezrcadlí. |
| Únik | Protiskluzové desky, zapuštěné žlaby, žluté pásy a šest dvojbarevných šipek na každé rampě. Světla reagují na výstrahu a hladinu. Původní směrová nápověda, účinky vody a zvukové signály zůstaly aktivní. |
| Ochoz a výhled | Zaoblené kryty, tmavá panoramatická skla, boční průduchy, lamely sání, měrky, spodní žebra mostu, světelné pásy. Směrové světlo vytváří stíny. PBR plášť odlišuje drsnost keramických, kovových a mokrých míst. Za jižním zasklením jsou samostatné moře, členité skály a dvě vrstvy horského pobřeží. |
| Pravidla | 37 původních kolizních těles, obě únikové rampy, data navigace, hráčů, výzbroje a sítě zůstaly stejné. Výzdoba nepřidává kolize ani navigační překážky. Server s NullRHI její geometrii nevytváří. |

**Rozdíly proti studii.** Půdorys a výšky určují existující herní data. Vysoké kryty včetně K13–K16 proto zůstávají, část výhledu přerušují. Společný pohled na celou turbínu a rampu má opačné uspořádání než koncept. Stejná kamera ve všech třech stavech dovoluje posoudit výšku vody proti měrce. Vzorek je čistší, s menší mírou opotřebení, jednodušším pobřežím a sklem bez interiéru. Zbraně, postavy a zvuk používají dosavadní herní provedení.

### Kontrola vody při prvním spuštění

Po přegenerování materiálu v editoru šlo na prvním snímku vidět mokré dno bez přesvědčivého povrchu. Oprava ošetřuje načtení průsvitného materiálu v editoru, předpřípravu vykreslovacího stavu a obálku pro ořez kamery. Voda zůstává registrovaná. Za sucha parkuje 65 cm pod dnem, při napuštění se posune do skutečné výšky. Odchod ze zápasu ji vrátí pod dno. Snímkovací režim před první sérií vyčká na dokončení přípravy. Běžnou hru při změně hladiny nezastavuje.

V samostatné Win64 sestavě prošly dvě nové instance po 27 snímcích v 1920 × 1080. Skript vyžaduje viditelnou komponentu bez kolize, hotový materiál a první tři výšky −65, 120, 300 cm. Hodnota −65 je poloha plochy pod dnem při nulové herní hladině. Záběr 26 je suchý a 27 skočí přímo do maxima na původní kameru 03. V obou bězích měla obálka poloměr 3 910 cm.

| Oblast při opakovaném pohledu | Průměrná absolutní změna RGB ze 255 v prvním / druhém běhu |
|---|---:|
| Sucho proti přílivu na ochozu | 89,769 / 89,848 |
| Stejná výška, pohyb hladiny | 29,064 / 28,941 |
| Stejná výška, pohyb lopatek | 26,320 / 25,220 |
| Pevná stěna jako kontrola | 0,139 / 0,139 |
| Pohled z úpatí R1 před ponořením a po něm | 32,425 / 32,723 |

Změna pixelů sama neurčuje výtvarnou kvalitu. Doklady ve složce **Snimky-0.7-D** jsou přímé PNG z balíčku. Čísla 01–03 ukazují 0 / 1,2 / 3 m ze stejného vyvýšeného místa v 9,12 m. Číslo 12 je ze stejné půdorysné pozice ve výšce očí na ochozu 5,63 m s FOV 105°. Ve **Srovnani** jsou pohledy z ochozu včetně opakování a dvojice C/D z téhož síťového scénáře. U pohyblivých kamer může okamžik snímku kolísat o několik kroků. Ve **Zapasy** jsou snímky přímo z hráčovy kamery s HUD. Síťový test v závěru záměrně postaví oba hráče na totožnou pozici B1 kvůli ověření souběhu. V ten okamžik může druhá postava zakrýt výhled. Pro posouzení odlivu používej pevné kamery.

## Ověření hratelnosti

Místní Windows 11, Unreal Engine 5.9.0, editorový cíl a samostatná sestava Development. Sestavení i příprava obsahu pro Windows prošly. Unreal při přípravě obsahu hlásil 0 chyb a 0 varování. Zkoušky proběhly na jednom PC s automatizovanými vstupy přes loopback. Server a nevykreslující klienti používali NullRHI. Výkon níže se vztahuje pouze k vykreslujícím procesům.

| Zkouška | Výsledek |
|---|---|
| Nástroje, pohyb a klávesy | 32 testů nástrojů, 1 033 kontrol pohybu bez chyby, vstupy bez chyby včetně aktivního zvuku. Řízené kroky 60, 120 a 240 Hz, běžný skok 5,60 m, vrchol 1,225 m, Píst 1,0833 s. |
| [Suchá reference A](Priliv-sucho.md) | 30 běhů, 9 752 kroků, 313 korekcí. Po přehrání 0 mm odchylky. Shoda všech 17 kolizních obrazů, 29 pozic výhledu z W3 a 1 708 kroků záznamů začátku zápasů. Manifest odpovídá datům. |
| [Voda B](Priliv-cyklus.md) a [úniky C](Priliv-unik.md) | 152 361 kontrol vody včetně kontrol bezpečného startu. Všech 1 515 únikových scénářů pro pět obtížností prošlo bez záchranného zásahu nebo obrácení trasy. |
| Dva klienti, každý proti všem | Jeden vykreslující hráč se záznamem výstrahy, vstupu pod hladinu, výjezdů R1/R2 a mostu. 14 700 potvrzených stavů souhlasí. Medián odezvy 15,6 ms. Jediná očekávaná smrt v kroku 5 146. |
| Osm klientů, týmy | 57 419 shodných stavů, devátý odmítnut. Proxy ztratila 1 840 ze 183 893 datagramů, přidala 1 670 duplicit a 2 572 dodatečných zpoždění. Medián odezvy 101,6 ms, maximum 1 160 B. V kontrolních úsecích pro suchý a mokrý běh p95 korekce 0 cm. |
| Čtyři klienti a čtyři boti | Každý proti všem, ztraceno 639 ze 63 907 datagramů, průměrná odezva 96,07 ms. Odpojení a návrat se stejnou identitou a zachovanou bilancí, shodné tabulky, žádný případ uváznutí podle kontrolních oken. |
| Arzenál a menu | 35 síťových situací i se ztrátou, 16 obnovení stanovišť, průměrná odezva 93,7 ms. Z hlavního exe prošlo 55 týmových pravidel, vstup z nabídky, host a další okno, odchod, návrat, změna režimu i šest kontrolních snímků. Prohlídka přes hlavní exe doběhla a ukončila se. |

## Výkon

Windows 11 x64, Ryzen 9 9950X3D, RTX 5080, ovladač 621.47. Win64 Development, D3D12 SM5, 1920 × 1080 při 100 %, dynamické rozlišení, VSync a limit snímků vypnuté. TAA, kvalita stínů 5, vypnuté rozmazání pohybem a bloom. `-RenderOffscreen` vykresluje skutečné snímky na GPU bez zobrazení okna. Hodnoty popisují intervaly mezi snímky na klientovi. Obnovovací frekvence monitoru se měřením nezjišťovala. Vše na jednom stroji.

### Srovnatelné průchody

| Měření | Snímky | Průměr FPS | p95 ms | p99 ms |
|---|---:|---:|---:|---:|
| Suchý most 12 s, balíček C | 7 363 | 613,55 | 2,092 | 2,531 |
| Suchý most 12 s, D s volbou ClassicLook | 7 919 | 659,87 | 1,862 | 2,076 |
| Suchý most 12 s, D Bílý proud | 7 442 | 620,07 | 2,090 | 2,577 |
| Dva klienti, 120 s, D s volbou ClassicLook | 85 655 | 713,91 | 1,760 | 2,039 |
| Dva klienti, 120 s, D Bílý proud | 85 547 | 712,99 | 1,730 | 2,017 |

První tři běhy používají stejný pohyb z tréninkového startu 9 po dvou sekundách zahřátí. Parametr `-ArenaBench=500` zapíná záznam, skutečný limit byl `t.MaxFPS 0`. Rozdíl mezi dvěma měřeními starého vzhledu ukazuje, proč z krátkého srovnání nevyvozuji zrychlení. V páru z téhož exe na mostě stoupl p95 o 0,228 ms.

Ve dvouklientském scénáři se opakují stejné serverové pozice a vstupy. Při kladné výšce vody měl p95 celého snímku hodnotu 1,787 ms ve starém vzhledu a 1,782 ms v novém. Náklad na GPU přes celou periodu stoupl v p95 z 0,946 na 1,142 ms. Při těchto testech se ukládalo devět PNG a souběžně běžely i zkoušky bez vykreslování. Nejdelší snímky trvaly 134,895 a 182,397 ms. Do hlavního měření níže ukládání obrázků nezasahovalo.

### Osm účastníků pod zátěží

Samostatný server 60 Hz, sedm botů úrovně 3 a vykreslující klient s automatickým řízením. Klient pronásleduje viditelné protivníky, střílí, uhýbá a skáče běžnými vstupy. Na serveru se pro měření zvedne limit na 1 000 bodů. Čas a pravidla pohybu zůstávají stejné. Bot má při novém životě seed `Life × 71237 + slot × 3331 + Round`. Přesný průběh se podle načasování vstupů může mezi spuštěními lišit.

Celkem proběhlo 36 000 kroků za 600,0 s skutečného času, tedy pět cyklů. Server i klient zaznamenali shodné konečné skóre 94 ku 92. Sedělo všech 602 porovnání tabulky. Zaznamenáno 212 týmových startů, žádný náhradní. Všech sedm botů navštívilo výšky 0 / 4 / 8 m. Kontrola uváznutí nenašla porušení. V rámci souvislého života činil nejmenší prostorový rozsah přes všechna hodnotitelná šestisekundová okna 6,72 m a přes dvanáctisekundová okna 10,03 m. Rozsah je délka úhlopříčky obálky vzorků, takže přešlapování na malé ploše nezvyšuje výsledek pouhým načítáním vzdálenosti.

První perioda sloužila k zahřátí. V jejím průběhu končily jiné kontroly balíčku. Následující tři celé periody jsou samostatná měření bez dalších herních testů. Každý řádek zahrnuje 120 s aktivního kola a podmnožinu přibližně 60 s s vodou v jímce, i když se klient sám nachází na suchu. P95 udává délku, do níž se vešlo 95 % snímků. Časy vláken a GPU se překrývají, nelze je sčítat.

| Perioda | Snímků | FPS | p95 ms | p99 ms | Maximum ms | S vodou p95 ms | Herní / vykreslovací vlákno / GPU p95 ms |
|---|---:|---:|---:|---:|---:|---:|---:|
| 2 | 57 896 | 482,48 | 2,505 | 3,087 | 14,380 | 2,448 | 2,455 / 2,016 / 1,120 |
| 3 | 57 602 | 480,01 | 2,500 | 3,083 | 19,290 | 2,481 | 2,451 / 1,980 / 1,154 |
| 4 | 57 502 | 479,20 | 2,545 | 2,974 | 16,970 | 2,534 | 2,506 / 1,997 / 1,162 |

**Výsledek** je 173 000 vykreslených snímků za 359,995 s, v průměru 480,56 FPS. Všechny tři periody splnily cíle p95 ≤ 8,33 ms a p99 ≤ 12,5 ms. Jednotlivé snímky limit 8,33 ms překročily. Nejdéle trval jeden snímek 19,29 ms. S vodou jsme získali 86 984 vzorků. Surové souhrny se všemi maximy jsou ve `Snimky-0.7-D/Vykon.csv`. Při prvním spuštění snímkovací zkoušky po sestavení hlásil D3D12 při načítání čekání na vytvoření grafického stavu až 200 ms. To do měřených úseků zápasu nespadá.

Počítá se doba mezi voláními herního klienta. Údaje z vláken a GPU jsou poslední dostupné vzorky, nemusí odpovídat přesně témuž snímku. Test se sedmi boty používá vypnutý zvuk a oddělený server na stejném PC. Samostatnou cenu serverového kroku, integrovaného hostitele se zvukem nebo monitoru s vertikální synchronizací z této tabulky odvodit nelze.

**Kontrola běžného kola.** V samostatném vykreslovaném týmovém zápase se standardním limitem 35 bodů a sedmi boty zvítězil Žár nad Vlnou 35 ku 27 po 11 973 krocích (199,55 s). Server i klient hlásily stejného vítěze. Shodovalo se všech 201 kontrol tabulky, 77 týmových startů proběhlo bez náhradního výběru. Ve složce `Zapasy` ukazují snímky `Tymy-turbina.png`, `Tymy-rampa.png` a `Tymy-vysledek.png` rozlišení postav, výhled na výjezdu a výsledek. První snímek je z pozice střelce a zachycuje oba týmy. Tato zkouška nebyla použita pro výkonové percentily.

## Opakování

[Sestav projekt pro Windows](../README.md#sestava-bez-editoru). Příkazy níže předpokládají PowerShell 7 v kořeni zdrojů, dostupný Python 3 a balíček v `Artifacts`. Pro již připravenou místní instalaci nastav první řádek na `$win = (Resolve-Path '..\Hratelne-0.7-D\Windows').Path`. Každé opakování používá novou cílovou složku. Výkonové zkoušky pouštěj postupně.

```powershell
$win = (Resolve-Path '.\Artifacts\Windows').Path
$game = Join-Path $win 'EternalArena\Binaries\Win64\EternalArena.exe'
$run = Join-Path $PWD ('Generated\proud-' + [guid]::NewGuid().ToString('N'))
python -B -m unittest discover -s Tools
.\Tools\Test-Current.ps1 -Game $game -OutputRoot "$run\pohledy"
.\Tools\Test-Priliv.ps1 -Game $game
python -B Tools/Test-Dry.py "$game" "$run\sucho" --render
python -B Tools/Test-Escape.py "$game"
python -B Tools/Test-Tide.py "$game" --checks
python -B Tools/Test-Tide.py "$game" --clients 8 --teams --impaired
python -B Tools/Test-Duel.py "$game" --impaired
python -B Tools/Test-Harbor.py "$win\EternalArena.exe" --pair
python -B Tools/Test-Bots.py "$game" --clients 4 --bots 4 --cycle --impaired --rejoin --seconds 65
python -B Tools/Test-Tide.py "$game" --render --profile --legacy
python -B Tools/Test-Tide.py "$game" --render --profile
python -B Tools/Test-Bots.py "$game" --clients 1 --bots 7 --teams --cycle --render --profile --endurance
python -B Tools/Test-Bots.py "$game" --clients 1 --bots 7 --teams --cycle --render --complete
```

Pro suchý most použij následující volby, postupně se starou sestavou, s novou sestavou a přidaným `-ClassicLook` a s novou sestavou bez přepínače. Záznam obsahuje řádky `EA_BENCH`, síťová měření ve výpisu klienta `WHITE_STATS`.

```powershell
& $game -ArenaBench=500 -RenderOffscreen -windowed -ForceRes -ResX=1920 -ResY=1080 -unattended -NoMessaging -NoSound -nosplash -NoScreenMessages '-ExecCmds=t.MaxFPS 0,r.Vsync 0,r.ScreenPercentage 100,r.DynamicRes.OperationMode 0' "-abslog=$run\most.log"
```

## Hranice mezi grafikou a pravidly

[Station.cpp](../Source/EternalArena/Station.cpp) volí vzhled a otáčí oběma rotory. [Current.cpp](../Source/EternalArena/Current.cpp) sestavuje úsek z rozměrů mapy. [CurrentMesh.h](../Source/EternalArena/CurrentMesh.h), [CurrentRotor.cpp](../Source/EternalArena/CurrentRotor.cpp) a [CurrentCoast.cpp](../Source/EternalArena/CurrentCoast.cpp) obsahují vlastní profily, plochy, lopatky a krajinu. Vznikají přímo v C++ UE, bez externí scény Blenderu či podkladového obrázku. [TideView.cpp](../Source/EternalArena/TideView.cpp) předává odhad výšky a výstrahu. Původní síťový protokol ani data mapy se nemění. [CurrentStudy.cpp](../Source/EternalArena/CurrentStudy.cpp) obsahuje kamery, [CurrentTiming.cpp](../Source/EternalArena/CurrentTiming.cpp) měří běžícího klienta.

[Zdrojové shadery](../Tools/WhiteCurrent) jsou uloženy také uvnitř čtyř materiálů `Content/Art/M_Current*`. Pro běžný build jsou připravené. Pouze při úpravě HLSL a po kontrole místních změn obnov materiály [příkazem pro výtvarnou vrstvu](../Source/EternalArena/CurrentBake.cpp) a opakuj balení. Tento vstup předčasně ukončí příkaz před generováním mapy. Přepis existujícího materiálu vyžaduje značku `Priliv.D.<jméno>` a výslovný přepínač pro obnovení. Proměnné `$ue` a `$p` odpovídají návodu pro sestavení.

```powershell
& "$ue\Binaries\Win64\UnrealEditor-Cmd.exe" "$p" -run=MakePriliv -WhiteCurrent -RefreshWhite -nullrhi -NoSound -nosplash -nop4 -NoMessaging -unattended
```

**K výtvarnému posouzení.** Zkontrolovat ze hry, zda kryty drží siluetu protivníka i ve stínu, zda je z hloubky okamžitě jasný směr ven a zda jsou odlesky snesitelné při rychlém otáčení. Prohlídka je řízená kamera. Plný sprint, vnímání zvuku a dvousekundové rozpoznání úniku a týmu pěti novými hráči potřebují lidský test. Další počítač v LAN, jiná GPU a samostatná tepelná mapa složitosti jednotlivých pixelů nejsou součástí tohoto měření. Před rozhodnutím o plošném zpracování zbytku mapy zůstává otevřené schválení samotného pohledu.
