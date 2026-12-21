# Příliv 0.7 F • Zvuk, voda a výstrahy

Příliv v Eternal Areně pro Windows, UE 5.9.0. Místní vývojová verze na základě [elektrárny 0.7 E](Priliv-elektrarna.md). F mění to, co hráč slyší a vidí. Rozměry, kolize, data arény, pohyb, zbraně, zdraví, taktika botů a síťová pravidla [cyklu](Priliv-cyklus.md) zůstávají stejné. Jedinou opravou mimo zvuk a obraz je dokončení přechodu z mostních ramp na rovinu. Níže je rozbor nálezu z první dlouhé hry i srovnání po opravě.

## Za půl minuty v aréně

**Nejrychlejší cesta je `Windows\Poslech.cmd`.** Spouštěč zapne hru s místní ukázkou. Nech okno v popředí, začni při pohodlné hlasitosti a sleduj titulky vpravo. Esc ukončí ukázku dřív. Pro vlastní zápas spusť **EternalArena.exe**, nech **Cyklus** a stiskni Enter. Příliv běží v týmovém režimu i ve hře každý proti každému. Trénink zůstává suchý.

| Od začátku trasy | Na co se zaměřit |
|---|---|
| 0–5 s | Dole je slyšet hlubší kovový úder a krátký odraz od mostu. Nahoře je kov ostřejší a dozvuk ustoupí. |
| 5–9 s | Střelec je na stejném místě za turbínou, 19 m od hráče. První dávku uslyšíš zprava. Po otočení o 180° přijde zleva. |
| 9–16 s | Odkrytý střelec u R1, pak dva tóny v 11. sekundě. Stroje ustoupí a půl sekundy před vzestupem zazní závěrečný vyšší impuls. |
| 16–23 s | Pěna u vpustí, dopad a brodění. Proud už bere zdraví, zatímco oči jsou ještě nad hladinou. Po ponoření se změní barva zvuku. Krátké potvrzení zásahu zůstane jasné. |
| 23–30 s | Výjezd po R1 a střih pod vodu k R2. Sleduj změnu od praskání proudu přes brodění po tvrdé kroky na suchu. |
| 30–35 s | Střih k odlivu. Vpusť mění zvuk a pěna směr. |

[Ukázka](../Source/EternalArena/SoundWalk.cpp) používá připravené pozice a události na mapě L_Priliv. Otevírá stejný zvukový a obrazový výstup jako klient. Nepřipojuje se k serveru. Pro krátký poslech vynechá většinu odlivu a vysoké vody. Ve složce **Snimky-0.7-F** je původní stereo nahrávka **Poslech-Priliv.wav**. Obsahuje i náběh zařízení. V ní hledej dvojtón kolem 11,7 s a poslední impuls v 16,2 s.

**Nastavení** najdeš vpravo v nabídce a při zápasu přes Esc. **Výstrahy** měníš po deseti procentech myší na − / + nebo šipkami, výchozí hodnota je 80 %. Nula vypne sirénu, závěrečný signál, záložní pípnutí i praskání proudu. Prostředí, boj a ovládání zůstávají slyšet. **Šetrný obraz** zastaví pohyb kamery v nabídce, ponechá stálá výstražná světla, odstraní pohupování zbraně, vodní kapky a pohyblivé světelné pásy a omezí záblesky a zpětný ráz modelu. Hráčovo míření se nemění. Volby se ukládají do `Saved/Priliv-audio.ini` v datech hry. Přepnutí v nabídce Esc nezastaví síťový zápas.

## Jak se skládá zvuk

- [PlantAudio.cpp](../Source/EternalArena/PlantAudio.cpp) vytváří vlastní zvuk v 48 kHz. Dva nízké strojní zdroje, příboj na jihu, vítr a dvě vpusti používají průběžný šum, rezonance a pomalé změny amplitudy. Na začátku růstu se přítok plynule zesílí. Odtok má hlubší pulzující složku. Barva se mění podle polohy a směru pohledu.
- Šest průběžných zdrojů a 26 krátkých hlasů tvoří jeden stereofonní proud do mixu UE. Poslední čtyři místa v pružné části přijímají jen zásahy a nebezpečí. Při souběhu má potvrzení zásahu přednost. Zvuk stroje při výstraze míří na 0,501 původní amplitudy po 38 400 vzorků, tedy −6 dB na 0,8 s s měkkou hranou. Při zátěži má přednost výměna méně důležitého hlasu. Shodný omezovač pro oba kanály drží stereo obraz.
- Směr určuje spojnice očí se zdrojem ve vztahu k rotaci hlavy. Překážku zjišťuje paprsek přes skutečné kolize mapy. U prostředí se přepočítá zhruba každých 40 ms, u krátké události při vzniku. Zvuk za krytem zeslábne a přijde o část výšek. Pod deskou přibudou krátké kovové odrazy. Jde o stereofonní přiblížení prostorového poslechu. Výšku nad hráčem odlišuje hlavně materiál, filtr a dozvuk.
- [DuelView.cpp](../Source/EternalArena/DuelView.cpp) prostorově umístí střelbu dalších hráčů, odraz kotouče a výbuchy. [Wake.cpp](../Source/EternalArena/Wake.cpp) vyhodnotí rozestup kroků z výsledné polohy až po predikci a interpolaci. Vzdálený hráč i bot vysílají stejný zvuk podle povrchu. Sběr, vlastní zbraň, potvrzení zásahu a ovládání jsou místní. Přepočet vstupů je tichý. Server mix nepotřebuje.
- [SoundEdges.h](../Source/EternalArena/SoundEdges.h) uchovává hranice podle relace, kola a periody i při opravách nebo smrti. Dvojtón 660 a 880 Hz patří ke kroku 3 300, impuls 1 100 Hz ke kroku 3 570. Vstup bez předchozího odlivu po prvních šesti krocích poplachu obdrží jediný krátký tón. Chybějící signál zastoupí 960 Hz. Při nedostupnosti stereo komponenty může záložní tón přehrát zvláštní mono zdroj. Bez fungujícího výstupního zařízení zbývá obraz.
- [TideView.cpp](../Source/EternalArena/TideView.cpp) odvozuje ponoření z polohy očí vůči skutečné hladině. Pásmo ±3 cm brání přeskakování na hraně, směšování trvá 0,2 s. Proud se řídí hloubkou u chodidel nad 1,2 m a zprávou o poškození. Krátké elektrické zvuky se sdružují přibližně po půl sekundě. Střelba si ponechává vlastní reakci a směr.
- Změny vody jsou jen ve vykreslování. Nejvýše 24 stop od všech účastníků trvá do 0,82 s. Vznikají do 26,5 m, za 27,5 m už se nekreslí. Směr pohybu natahuje kruhy, dopad přidá rozstřik. Vynoření prozradí několik kapek při okraji. [Hladina](../Tools/WhiteCurrent/Lagoon.hlsl) mění směr pěny podle fáze. [Obklad](../Tools/WhiteCurrent/Shell.hlsl) a [ukazatele](../Source/EternalArena/Instruments.cpp) sdílejí čas předpovězený ze serverových kroků. Blesk, šrafy, zbývající sekundy, název výjezdu a šipka jsou nezávislé na zvuku.

## Kontroly ve Windows

Jde o automatizované běhy na jednom PC. První balíček F prošel celou sadou zvukových, síťových, herních a obrazových zkoušek popsaných níže s výjimkou uvíznutí u R3. Snímky 04, 09, 11 a 12 jsou z prvního přímého síťového běhu FFA bez botů. Zbylých šestnáct snímků a celý WAV jsou z předávané sestavy. Po opravě jsem znovu sestavil editorový cíl i Win64 Development a v novém balíčku zopakoval pohyb, ovládání, suché přehrání, vodu, týmové menu, úniky, mostní rampy, obě varianty zápasu s boty i nahrávku. Zvuk, voda a vykreslování se mezi oběma balíčky nezměnily. Kamera poslechu, řízené síťové situace a běžný zápas s testovacími vstupy mají každý jiný účel.

### Přímo ze stereo výstupu

Záznam ze závěrečného mixu UE přes `ISubmixBufferListener` zachycuje pouze tuto hru. Dva kanály, 48 kHz, 16 bitů, bez dodatečné normalizace. Mikrofon a výstup ostatních aplikací se nepoužívají. U běhů mimo obrazovku je jen pro daný proces povolen zvuk i bez fokusu. První zkouška bez této volby vracela samé nuly. Druhým nalezeným problémem byly světelné čáry kreslené bez průhlednosti. Nahradily je průsvitné pásy. Klient bez zvukového zařízení už neopakuje vytvoření hlasu každý snímek.

| Zkouška | Výsledek ve Windows |
|---|---|
| Hlavní ukázka z předávaného balíčku bez zápisu obrázků | 35,691 s, 1 713 152 stereo snímků, špička 0,540456 z 1 na výstupu UE, žádný oříznutý vzorek, nejvýše 9 hlasů |
| Levý kanál proti pravému | −7,80 dB před otočením a +7,85 dB po něm. Obě dávky byly za turbínou. Součet do mona dělený dvěma snížil průměrnou úroveň RMS o 0,05 dB. |
| Odstínění ve scéně | RMS obou vzdálených dávek −32,24 a −32,15 dBFS. Blízká odkrytá dávka s kroky −21,04 dBFS. Rozdíl zahrnuje vzdálenost, překážku i ostatní zvuky. |
| Časová kontrola WAV | V oknech 20 ms překročil tón 660 Hz práh −24 dBFS v 11,71 s, 880 Hz ve 12,05 s a 1 100 Hz v 16,19 s. Přechody pod a nad hladinu dvakrát v pořadí ponor, výstup. |
| Potvrzení zásahu pod vodou | V čase 23,06 s v jediném okně 20 ms zazněly obě složky 1 319 a 1 976 Hz. Slabší měla −16,48 dBFS, v předchozích oknech 40 až 200 ms před ní nejvýše −58,58 dBFS. |
| Porucha a ztišení | Při simulované poruše varovného zvuku se objevil náhradní tón 960 Hz, v obou měřeních −32,9 dBFS. Při nule i se simulovanou poruchou nezazněla zvuková výstraha. V obou zkouškách byla všechna čtyři sledovaná pásma pod −68 dBFS. |
| Nastavení a priorita | Test přes menu změnil obě hodnoty myší i klávesnicí a ověřil obnovení ve druhém procesu. Deset kontrol zahrnulo přetížení zásobníku, rezervaci míst, ztišení, novou relaci, pauzu, návrat přes hranici a další cyklus. |

Syntetické zvuky zůstávají stylizované. Kontrola signálu ani digitální poslech neměří rozpoznání směru člověkem na jeho sluchátkách nebo reproduktorech.

### Přenos a hratelnost

| Scénář | Zjištění |
|---|---|
| Každý proti každému, dva klienti přímo, pět dočasných vstupů | 15 185 porovnaných stavů, medián odezvy 8,4 ms. Klient vstoupil během poplachu v kroku 3 489 a přijal jedinou zkrácenou výstrahu. |
| Týmy, dva klienti, odchod a návrat během výstrahy | Po opravě přerušení v kroku 3 482. Celkem 14 349 stavů, 494 z 49 398 datagramů vynecháno, medián 105,7 ms. Původní klient měl po obnovení jen finální impuls. Klient při návratu v kroku 3 484 obdržel jediný pokyn ke krátké výstraze. Hlasitost výstrah byla nulová a obraz šetrný. |
| Týmy, osm klientů, zhoršená síť, bez grafiky a zvuku | 57 341 stavů, ztraceno 1 831 z 183 134 datagramů, 1 663 duplikátů, 2 560 dodatečně zpožděných. Medián 105,7 ms. Devátý klient odmítnut. |
| Každý proti každému, čtyři klienti, čtyři boti, znovupřipojení | V opraveném balíčku 637 z 63 725 datagramů vynecháno, 577 duplikátů, 892 dodatečně zpožděných. Průměrná odezva 106,30 ms. Shoda tabulek, návrat stejné identity a žádný zachycený případ uváznutí. |
| Každý proti každému, dva vykreslující klienti a šest botů | Po opravě při přímém spojení za 48 s průměrná odezva 12,61 ms. Oba klienti potvrdili 49 tabulek. První klient měl aktivní stereo, špička 0,610849 bez ořezu. Nejvýše 28 hlasů, žádná odmítnutí, žádné zjištěné uvíznutí. V prvním běhu před opravou na 65 s byl dosažen strop 32 hlasů, deset výměn, nula odmítnutí. |
| Regrese souboje s vykreslováním a ztrátami | 35 situací se zbraněmi, 16 obnovení předmětů a opětovné připojení. Průměrná odezva 105,0 ms. |
| Fyzika a voda | 32 testů v Pythonu. V UE 1 033 kontrol, vstupy včetně zvuku bez chyb. 30 suchých průchodů, 9 752 kroků, 313 oprav, zbytek i rozdíl přehrání 0 mm. Kontroly vody 152 361 bez chyb. Úniky botů 1 515 z 1 515 na pěti obtížnostech. |
| Menu a materiály | Dvě instance z balíčku včetně spouštěče, 55 kontrol týmů, připojení, odchod, návrat, přechod do suché hry a tréninku. V prvním balíčku dva průchody po 47 snímcích ověřily první napuštění, vlny, rotor a rampu. |

Síť byla místní přes 127.0.0.1. Největší pozorovaný aplikační datagram ve zhoršených testech cyklu měl 1 160 B z limitu 1 200 B. V kontrolních oknech přímého běhu i obou zhoršených zkoušek byl p95 opravy pohybu na suchu i ve vodě 0 cm. To není horní mez pro jinou síť. První klient v testu pozdního vstupu vykresloval 1 920 × 1 080 a v testu pauzy 960 × 540. Ostatní pomocní klienti běželi zpravidla bez grafiky. Klient přicházející do výstrahy vykresloval i zvučel podle nastavení. Na konci zkoušky cyklu test záměrně položí oba hráče na stejný předmět. V tomto záběru může kamera procházet modelem soupeře.

### Současná výstraha a palba

Doplňková situace na **dvou nezměněných zabalených klientech** používá proces editoru v režimu hry jako místní testovací server bez grafiky. [Pouze v editorovém cíli](../Source/EternalArena/TideTrial.cpp) a jen při výslovném místním testu umístí druhého účastníka před prvního a vyvolá dva přímé výstřely. Běžné serverové vyhodnocení posoudí průsečík, překážky, historii a poškození. Na klientovi se využívá normální přenos a příjem potvrzení. V obou průchodech prošlo všech 14 700 porovnaných stavů, medián odezvy byl 16,7 ms. Scénář nevyžaduje změnu klientského kódu.

Server vyhodnotil výstřely v kroku 3 309 (150 ms od začátku výstrahy) a v kroku 3 936. Klient zachytil první potvrzení během dvojtónu a druhé po ponoření očí. Záběr **20-Souper-pod-vodou.png** zachycuje soupeře, značku zásahu za 14, ztrátu života proudem i navigaci. U tohoto testu je důkazem souběh událostí a obraz. Poslech společné nahrávky těchto dvou konkrétních výstřelů součástí důkazu není.

Po sestavení cíle EternalArenaEditor spusť v prostředí s proměnnou `$ue` nastavenou na složku Engine a `$game` podle návodu níže.

```powershell
$ed = "$ue\Binaries\Win64\UnrealEditor-Cmd.exe"
python -B Tools/Test-Tide.py "$game" --render --sight-host "$ed"
```

### První měření a oprava přešlapování na mostě

**První dlouhý běh skončil chybou pohybu.** Hra dokončila týmový zápas 84 ku 80 v čase 599,991 s. Přišlo všech pět dvojtónů a pět posledních impulsů, bez ořezu. Test přesto správně selhal. Na suchém úpatí R3, kolem x = 46,5 m, y = 12 m, přešlapoval bot ve slotu 3. Původním cílem bylo W3, po zranění chtěl k H2. Záznam ukazuje opakované pokusy z uzlu 53. Ještě střílel, v kroku serveru 1 035 už měl nulu života. Následující život pokračoval na jiné části mapy. Případ nastal mezi druhou a třináctou sekundou kola, dávno před první sirénou.

Z 11 747 kontrolovaných šestisekundových oken porušilo mez 3 m celkem 16 překrývajících se oken téhož života. Nejmenší úhlopříčka rozsahu poloh byla 0,82 m. Z 8 686 dvanáctisekundových oken žádné nekleslo pod 8 m. **Bot-R3.csv** ve složce snímků zachycuje polohy po 250 ms, první sloupec je krok serveru, druhý krok od začátku aktivního kola. Při kratších nových hrách se přirozeně měnily trasy. Proto jsem přidal [řízenou zkoušku](../Source/EternalArena/EscapeChecks.cpp) do stejné simulace UE.

Poloha vychází z měření, zbytek je záměrně řízená rekonstrukce. Zraněný bot má 16 životů, u paty rampy se pohybuje do strany rychlostí 2,45 m/s a sám vybírá léčbu. Osm výchozích kombinací na každé straně mostu mění natočení po 45°, polohu x = 46,4 nebo 46,8 m a znaménko bočního pohybu. Každá se opakuje na pěti obtížnostech. Test používá skutečné vstupy, kolize a sběr. Nikam nepřenáší bota po začátku pokusu. Podmínkou je doložený kontakt se svahem, potom rovný povrch aspoň 50 cm za spojem do 75 kroků. Na R3 musí bot navíc sám zvolit H2 a sebrat lékárnu před 240. krokem. R4 ověřuje druhou orientaci pohybu. Všechny pokusy proběhly na suchu.

| Stav | R3 | R4 | Bez výstupu na rovinu do 6 s | Aktivace navigační pojistky celkem |
|---|---:|---:|---:|---:|
| Původní kód, editorový cíl | 15/40 | 10/40 | 17/80 | 126 |
| Opravený kód, editorový cíl | 40/40 | 40/40 | 0/80 | 0 |
| Opravený balíček pro Windows | 40/40 | 40/40 | 0/80 | 0 |

**Příčina a zásah.** Kapsle může stát přesně nad uzlem na styku ploch a přitom se stále opírat o svah. Původní řízení mířilo na uzel, ale podmínka pro opuštění rampy vyžadovala už rovnou plochu. Po přejetí souřadnice se bot vracel ke spoji. [Řízení](../Source/EternalArena/BotPlan.cpp) nově vede poslední krok po ose mostní rampy na rovinu o stávající poloměr dosažení uzlu dále (77 cm). U paty respektuje odchozí úsek naplánované trasy i při bočním skluzu. Předání volnému běhu dál vyžaduje skutečný kontakt s rovinou. Změna se netýká únikových ramp R1 a R2. Nemění cíl, taktiku, fyziku, schopnosti ani prahy testů.

V balíčku byl nejdelší výstup na rovinu 14 kroků (0,233 s), nejdelší cesta k H2 82 kroků (1,367 s). Také na R4 všech 40 botů zvolilo H1 a sebralo ji nejpozději za 210 kroků. **R3-R4.csv** spojuje původní a výsledná měření podle obtížnosti, rampy a čísla pokusu. Hodnoty roviny a léčby udávají první krok od začátku pokusu, nula značí nedosažení. Sloupce svahu a vedení počítají kroky s šikmou oporou a kroky s navedením k patě. Originální výstupy [testu](../Tools/Test-Escape.py) jsou `escapes.csv` a `landings.csv`. Přísný test pohybu [zápasu](../Tools/Test-Bots.py) nyní vypíše i výsledek zvuku a výkonu před závěrečným vyhodnocením uvíznutí.

### Kontrola po opravě

V pěti samostatných zrychlených hrách bez klientů a bez vykreslování hrálo vždy sedm botů na jedné z pěti obtížností. Každý poskytl 2 400 vzorků. Ve všech pěti hrách prošla kontrola pohybu. Minimální úhlopříčky za 6 s byly podle obtížnosti 8,01 / 6,94 / 6,40 / 7,76 / 7,47 m, za 12 s pak 11,60 / 10,46 / 10,60 / 9,05 / 14,84 m. Níže uvedená desetiminutová hra běžela zvlášť, v reálném čase.

**Druhý dlouhý běh prošel celý.** Za 599,996 s server provedl 36 000 aktivních kroků. Klient i server skončily výsledkem Vlna 76 a Žár 90. Shodovalo se 602 z 602 porovnání tabulek. Všech 192 týmových startů proběhlo bez náhradního umístění. Průměrná odezva z 300 vzorků byla 10,51 ms.

- Všech 11 690 šestisekundových a 8 527 dvanáctisekundových oken splnilo požadavek na rozsah pohybu. Nejmenší naměřené rozsahy byly 5,69 m a 9,72 m. Přísnost kontroly je v obou bězích stejná.
- Pět dvojtónů přišlo v krocích 3 300, 10 500, 17 700, 24 900 a 32 100. Vždy po dalších 270 krocích následoval jeden impuls. Po celou dobu se zvukový zdroj vytvořil jen jednou.
- Výstup UE zaznamenal včetně náběhu a konce 29 274 112 stereo snímků, špičku 0,612102 a nulový ořez. Současně hrálo nejvýše 30 hlasů. Správa hlasů při souběhu vyměnila 14 běžících hlasů a jeden nový požadavek odmítla. Souhrnný čítač nezná jeho typ. První výpis s tímto odmítnutím byl mezi první a druhou sirénou. U všech pěti výstrah jsou ověřená rozhodnutí klienta, samostatný desetiminutový WAV se neukládal.

V adresáři **Snimky-0.7-F** je **Overeni.txt** s vybranými řádky z protokolů a kontrolními součty. **Vykon.csv** obsahuje první měření před opravou a **Vykon-po.csv** výslednou sestavu. Přechodem k výsledkům se ukončí záznam časů snímků dřív, než se vypíše páté období. V obou souborech jsou čtyři uzavřená období.

## Výkon s aktivním zvukem

Ryzen 9 9950X3D, RTX 5080, ovladač 621.47, Windows 11, D3D12 SM5, Win64 Development. Samostatný server 60 Hz na stejném PC, klient s vykreslováním mimo obrazovku, 1 920 × 1 080, 100 %, bez VSync, dynamického rozlišení a omezení FPS. Hráče ovládal test standardními vstupy. Sedm botů na úrovni 3, týmový zápas. Pro měření celých deseti minut je limit skóre ve zkoušce 1 000.

Po zahřívací periodě jsem stejně jako u E hodnotil prostřední tři celé cykly přílivu. V těchto třech cyklech neběžely další herní zkoušky ani sestavování. První a pátou periodu ovlivnily souběžné úlohy. Do hodnot níže jsem je nezahrnul.

| Cyklus | Snímky | FPS | Medián ms | p95 ms | p99 ms | Maximum ms |
|---|---:|---:|---:|---:|---:|---:|
| 2 | 76 803 | 640,04 | 1,510 | 1,936 | 2,249 | 27,223 |
| 3 | 76 142 | 634,52 | 1,530 | 1,951 | 2,274 | 37,244 |
| 4 | 76 960 | 641,33 | 1,506 | 1,940 | 2,233 | 39,348 |

**229 905 snímků za 359,9955 s, celkem 638,63 FPS.** Nejvyšší ze tří hodnot p95 snímku byla 1,951 ms, p99 nejvýše 2,274 ms. Během zaplavení dosáhla p95 snímku nejvýše 1,964 ms, pro herní vlákno klienta 1,053 ms, pro vykreslovací vlákno 1,924 ms a pro GPU 1,413 ms. Měření těchto souběžných částí nelze sčítat. Čas snímků zůstal pod plánovanými mezemi 8,33 ms pro p95 a 12,5 ms pro p99. Vyskytly se delší jednotlivé snímky. Samostatnou cenu zvuku, čas serveru ani odezvu monitoru tento test neurčuje. Srovnávací běh E měl 474,32 FPS s vypnutým zvukem. Trasy, výhledy i průběh souboje se liší, takže z rozdílu nelze vyčíslit vliv přidaného zvuku na výkon.

## Jak kontroly zopakovat

Po [sestavení hry pro Windows](../README.md) nastav první řádek podle složky balíčku. Pro testy použij Win64 Development a Python 3 se zapnutými kontrolami. Skripty ukládají dočasné výstupy do nových složek v `Generated`. Výkon měř samostatně. Výstup zvuku běžného klienta nijak nepřesměruj.

```powershell
$win = (Resolve-Path '..\Hratelne-0.7-F\Windows').Path
$game = "$win\EternalArena\Binaries\Win64\EternalArena.exe"
$run = Join-Path $PWD ('Generated\overeni-F-' + [guid]::NewGuid().ToString('N'))
python -B -m unittest discover -s Tools
.\Tools\Test-Priliv.ps1 -Game $game
python -B Tools/Test-Dry.py "$game" "$run\sucho" --render
python -B Tools/Test-Tide.py "$game" --checks
python -B Tools/Test-Escape.py "$game"
foreach ($level in 1..5) { python -B Tools/Test-Bots.py "$game" --exercise --bots 7 --level $level --cycle }
.\Tools\Test-Current.ps1 -Game $game -OutputRoot "$run\vzhled"
python -B Tools/Test-Harbor.py "$win\EternalArena.exe" --pair
python -B Tools/Test-Sound.py "$game"
python -B Tools/Test-Tide.py "$game" --render --late
python -B Tools/Test-Tide.py "$game" --render --teams --impaired --pause --small --quiet
python -B Tools/Test-Tide.py "$game" --clients 8 --teams --impaired
python -B Tools/Test-Duel.py "$game" --render --impaired
python -B Tools/Test-Bots.py "$game" --clients 4 --bots 4 --cycle --impaired --rejoin --seconds 65
python -B Tools/Test-Bots.py "$game" --clients 2 --bots 6 --cycle --render --audio --seconds 48
python -B Tools/Test-Bots.py "$game" --clients 1 --bots 7 --teams --cycle --render --audio --profile --endurance
```

[Zvuková zkouška](../Tools/Test-Sound.py) má volby `--mode menu`, `main`, `images`, `mute` a `backup`. Bez volby je projde postupně. Pro opakovanou analýzu použij např. `--mode main --read "Generated\sound-…\main"`. Analýza pracuje přímo s PCM, počítá rozdíl kanálů, úroveň po převodu do mona a složky výstrahy. Naproti tomu kontrola kroků cyklu sleduje čas rozhodnutí, nikoli výstup zvukového zařízení. Pro oddělení prostředí a stop na hladině při diagnostice lze přidat klientovi `-NoPlantBed` nebo `-NoWake`.

Při změně zdrojových shaderů stačí v editorovém cíli přegenerovat materiály Shell a Lagoon. Použij postup podle [verze D](Priliv-bily-proud.md) s `-run=MakePriliv -WhiteCurrent -RefreshWhite -TidalOnly`. Nepouštěj regenerování mapy. Běžné hraní i sestavení používá již uložené materiály.

## K přijetí hráči

- [ ] V samostatném zápase nechat pět nových hráčů bez předchozího vysvětlení ukázat tým a výjezd do dvou sekund od sirény s vypnutým zvukem. Cíl je alespoň čtyři správné odpovědi z pěti u obou údajů.
- [ ] Na sluchátkách i reproduktorech ověřit, že hráč pozná most shora i zespodu, směr střelby a při siréně nepřeslechne zásah. Opakovat s jiným pořadím a v monu. U malých reproduktorů zvlášť ověřit rozlišitelnost hlubokých strojů.
- [ ] Dva fyzické počítače v důvěryhodné LAN, vstup během varování, obě rampy, návrat, nová hra. Ověřit i návrat po ztrátě zvukového zařízení. Výpadek zařízení nebyl během zápasu fyzicky vyvolán.

Tyto lidské a hardwarové kontroly zůstávají otevřené. Bez výsledku nelze [přejímku F](Priliv-dokonceni.md) prohlásit za uzavřenou. Další modely, finální efekty zbraní, animace a jiné mapy sem nepatří.
