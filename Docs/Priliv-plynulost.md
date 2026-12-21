# Příliv 0.7 I · oprava nepravidelných snímků

[Sestava před opravou a původní přejímka](Priliv-prevzeti.md) · [Časy a počty](Prijemka/Plynulost.json) · [Opakovací zkouška](../Tools/Test-Hitches.py)

Pro tichou hru použij **Windows/Tise.cmd** z balíčku **Hratelne-0.7-I-Plynulost**. Původní **Hratelne-0.7-I** je kontrolní verze. Každý běh při tomto ověření dostal `-NoSound`. Hlasitost ve Windows se neměnila.

## Kam se ztrácely snímky

Při první přejímce trval nejpomalejší snímek každého měřeného průchodu 66–89 ms. Problém šel zopakovat i po vypnutí WoW. V izolovaném zápase s hostitelem a sedmi boty jsem zaznamenal v Unreal Insights následující dvojici. Časy vláken se překrývají, nelze je sčítat.

| Od začátku běhu přibližně | Aktivní krok | Snímek hry | Uvolňování prostředků RHI | Čekání herního vlákna | Nejvyšší čas GPU za příslušný cyklus |
|---|---:|---:|---:|---:|---:|
| 120 s | 6 729 | 97,202 ms | 96,232 ms | 93,417 ms | 2,779 ms |
| 180 s | 10 327 | 72,954 ms | 72,237 ms | 69,681 ms | 2,799 ms |

- Podrobná stopa CPU a GPU ukázala dlouhý úsek `RHI_SubmitClose → DeleteRHIResources` a čekání `GameThreadWaitForTask`. Běžný úklid objektů hry v logu probíhal odděleně. Není důvod odkládat úklid, měnit čas přílivu nebo ubírat detaily turbíny.
- V místním zdroji UE 5.9 vytváří vykreslení silných čar v `BatchedElements.cpp` nový stav rasterizace. V `D3D12State.cpp` vzniká samostatný objekt. `PipelineStateCache.cpp` pracuje při hledání i s identitou tohoto objektu. Výchozí interval střídání generací mezipaměti je 60 s. Při dalším střídání se hromadně uvolní staré položky. Na běžném HUD se čáry kreslí stále.
- Kontrolní změna intervalu pouze v testu staré hry z 60 na 10 s přesunula špičky na kratší intervaly. V první půlsekundě po 20, 40 a 50 s naměřily herní snímky Insights 22,88 / 12,54 / 12,78 ms proti 2,13 / 5,00 / 2,42 ms při 60 s. Změna intervalu není součástí opravy.
- **Oprava** v [HudStroke.h](../Source/EternalArena/HudStroke.h) skládá čáru ze šesti vrcholů a čtyř trojúhelníků ve společné dávce s bílou texturou. Nabídka i herní HUD sdílejí stejnou cestu. Zachová se šířka, zakončení, barva a průhlednost. Kód enginu, pravidla, simulace, síť ani ovládání se nemění.
- Ověření přes CSV čítač **PSO/PSOMisses** při 120 FPS, dvě stejně spuštěná měření po 3 000 snímcích. Tento údaj znamená nenalezené připravené grafické stavy. Neříká, kolik shaderů se kompilovalo.

| Verze | 1–600 | 601–1 200 | 1 201–1 800 | 1 801–2 400 | 2 401–3 000 | Celkem |
|---|---:|---:|---:|---:|---:|---:|
| Původní I | 3 604 | 3 600 | 3 600 | 2 172 | 2 172 | 15 148 |
| Upravený HUD | 27 | 0 | 0 | 0 | 0 | 27 |

První pokus o CSV od startu procesu skončil chybou při ukončování. V tabulce jsou nová úspěšná měření obou verzí se stejnou délkou, startem z `ExecCmds` a volbou `-csvNoProcessingThread`. Čítač se sbíral odděleně od měření rychlosti.

## Druhá příčina a volba nastavení

I po první opravě zůstávaly kratší prodlevy. **Při limitu 240 FPS** v podrobném záznamu CPU trval snímek Insights č. 21 159 celkem 34,68 ms. Z toho čekání `RHIGetRenderQueryResult_GPU_Wait` zabralo 32,08 ms. Ve snímku 28 546, opět kolem dvouminutové hranice, šlo o 24,57 ms čekání proti 0,075 ms uvolňování prostředků. Nejdelší jednotlivé uvolňování prostředků v celé této stopě mělo 5,844 ms. To vysvětluje, proč bylo nutné prověřit i druhou příčinu.

### Stejná trasa, upravený HUD, 240 FPS bez profilování

Hostitel a sedm botů, vždy 120 s. Měření přímo z hry. V každém řádku je jeden samostatný běh. Zkoušel jsem varianty ve sledu 2, 3, 1.

| Zpracování viditelnosti | Průměr FPS | p99,9 v ms | Maximum v ms | Nad 12,5 / 25 / 50 ms |
|---|---:|---:|---:|---:|
| 1 · Původní dotazy | 238,04 | 27,108 | 33,584 | 36 / 32 / 0 |
| 2 · Výsledky starší o jeden snímek | 238,45 | 12,910 | 28,022 | 30 / 4 / 0 |
| 3 · Bez hardwarových dotazů | 239,32 | 5,947 | 27,753 | 10 / 1 / 0 |

**Volba pro Příliv** v [DefaultEngine.ini](../Config/DefaultEngine.ini) je `r.AllowOcclusionQueries=False`. Kreslí se i část geometrie schované za překážkami. Hloubkový test, ořez zorným polem i pravidla viditelnosti pro hru zůstávají. U dvousnímkové varianty by se rychlé odkrytí objektu mohlo projevit se zpožděním. Nastavení je společné pro projekt. Pokud přibude rozlehlejší aréna nebo bude limitujícím článkem jiná grafická karta, srovnat znovu.

### Kontrola bez omezení FPS

Srovnání po jednom celém cyklu, lehký záznam `frame,bookmark`. První sloupce pocházejí z časování uvnitř hry. Poslední dva z celé stopy **Game Frames** v Insights. Hranice těchto dvou měření se liší. Časové okno začíná 20 ms před 120. sekundou od prvního snímku a končí 500 ms po ní.

| Verze | FPS | p95 / p99 v ms | Maximum v ms | Nad 50 ms v Insights | Maximum v okně v ms |
|---|---:|---:|---:|---:|---:|
| Původní I | 585,49 | 2,160 / 2,641 | 73,597 | 2 | 73,547 |
| Pouze oprava HUD | 540,37 | 2,335 / 3,003 | 39,191 | 0 | 10,659 |
| HUD a vypnuté dotazy z příkazové řádky | 539,29 | 2,352 / 2,945 | 27,007 | 0 | 2,969 |

Jde o odstranění výrazných propadů. Průměrné FPS v tomto srovnání klesly. Na upravené verzi stoupl průměrný počet vykreslovacích volání při vypnutí dotazů ze 171 na 186. GPU p95 se změnilo z 1,320 na 1,328 ms. Chování bez limitu na jiné sestavě nelze předjímat.

## Kontrola předávané hry

Samostatný server a osm samostatných klientů na jednom PC přes loopback. Jeden klient vykresloval ve Full HD bez omezení FPS, dalších sedm a server běželi s NullRHI. Stejná trasa a lehký záznam `frame,bookmark,counters,gpu` jako při původní přejímce. Čtyři dvouminutové cykly, v každém osm míst, 7 200 aktivních kroků a zátěžová salva 24 hrotů. První cyklus je pro zahřátí. Sloupec „Před“ je z původního měření uloženého u 0.7 I.

| Cyklus | Max. před / po v ms | FPS po | p95 / p99 / p99,9 po v ms | Nad 12,5 / 25 / 50 ms po | Snímky po |
|---|---:|---:|---:|---:|---:|
| Zahřátí | 65,787 / 30,775 | 515,46 | 2,345 / 2,834 / 8,835 | 26 / 6 / 0 | 61 847 |
| První | 66,152 / 23,142 | 512,57 | 2,355 / 2,832 / 6,147 | 12 / 0 / 0 | 61 508 |
| Druhý | 72,963 / 26,651 | 514,95 | 2,361 / 2,880 / 9,052 | 28 / 2 / 0 | 61 797 |
| Třetí | 80,728 / 25,348 | 514,85 | 2,358 / 2,858 / 9,205 | 31 / 1 / 0 | 61 780 |

**Po zahřátí** ze 185 085 vzorků bylo 71 nad 12,5 ms, tři nad 25 ms a žádný nad 50 ms. Nejvyšší p99 serverového kroku 0,437 ms. Původní verze počty nad prahy nezaznamenávala. Maxima nevypovídají o tom, kolikrát se zásek opakoval. Všechny limity původního `Test-Review.py` zůstaly v platnosti a prošly. V této stopě už se minutové záseky dlouhé 66–89 ms neopakovaly. Kratší prodlevy zůstávají.

### Hostitel a sedm botů při běžném limitu

Jedna perioda 120 s z každé verze se záznamem `cpu,frame,bookmark,log`. Sloupce s počty a p99,9 jsou z jednotného odečtu Game Frames v Unreal Insights. První sloupec s maximem je vzorek ze hry.

| Sestava | Max. hry v ms | Max. Insights v ms | p99,9 v ms | Nad 12,5 / 25 / 50 ms |
|---|---:|---:|---:|---:|
| Původní I | 36,673 | 36,840 | 27,396 | 45 / 34 / 0 |
| Opravený HUD | 33,210 | 34,674 | 23,449 | 39 / 28 / 0 |
| Předávaná sestava | 21,103 | 23,552 | 10,307 | 20 / 0 / 0 |

Hra sama změřila v posledním řádku 28 689 vzorků, průměr **239,10 FPS**, p95 4,549 ms, p99 4,821 ms a p99,9 7,211 ms. Uvnitř hry bylo 15 vzorků přes 12,5 ms. Běžné p95 se proti původním 4,495 ms prakticky nezměnilo. Uvolnění prostředků v celé poslední stopě trvalo jednotlivě nejvýše 4,295 ms. Časovač čekání `RHIGetRenderQueryResult_GPU_Wait` se ve stopě už nevyskytl. To neznamená nulové čekání na GPU obecně.

### Funkce a obraz

- 36 testů dat a měřicích nástrojů. V UE prošlo 1 033 kontrol pohybu, vstupy bez chyby a 30 reprodukcí suchých tras včetně 313 korekcí v 9 752 krocích. Zbytková odchylka 0 mm.
- Dvojice oken při 1 920 × 1 080 a 960 × 540. V každém rozlišení 55 kontrol týmových pravidel, šest obrazů, připojení hosta a návrat do menu. Kontrola obrazu zahrnula čáry, zaměřovač, týmové symboly, ukazatele zdraví a brnění, šipky, odpočet a vodu. Na kontrolovaných záběrech zůstaly značky čitelné. K dispozici je výběr deseti původních PNG v předávací složce.
- Přehlídka zbraní v malém okně se 49 snímky. Kontrola postav se 191 424 ověřeními a širokoúhlá ukázka 1 680 × 720 s 37 snímky.
- Arzenál v síti prošel 35 scénáři včetně 16 obnov. Ve dvou klientech týmového cyklu prošlo 14 700 snímků síťového stavu se zapnutým šetrným zobrazením. Odchylka polohy p95 byla u obou 0 cm.
- Samostatný test osmi klientů každý proti každému včetně odmítnutí devátého a návratu hráče. Simulovaná ztráta 948 z 94 900 paketů, průměrná odezva 105,8 ms. Týmový zápas se čtyřmi klienty a čtyřmi boty včetně návratu. Ztráta 706 ze 70 525 paketů, průměrná odezva 105,09 ms, žádný bot označený za uvázlého. Největší datagram v obou zkouškách 1 160 B. Zkoušky funkčnosti probíhaly až po testech výkonu a nepoužívám je k hodnocení snímkování.

### Předání

Původní 0.7 I je uložena na `dev/priliv-0.7-i` ve stavu `99f526c`. Samostatná lokální větev `dev/priliv-0.7-i-plynulost` obsahuje změnu HUD `b938433` a konečné nastavení `0d83aa8`. Win64 je z čisté kopie druhého stavu. Kontrola sestavy porovnala 113 vstupních souborů, 13 herních souborů včetně mapy a 58 souborů přenosné hry. Po zkouškách zachytila kontrola nově vytvořené místní konfigurace UE v adresářích Saved. Po jejich oddělení znovu prošlo porovnání s původním manifestem. Přenosný ZIP má SHA-256 `7afe1f0dd07d2b30dc27300e59f4f58eb3e1f748c7a0f88c976f6b312922473f`. Opravená sestava zůstává na tomto PC.

## Jak měření zopakovat

UE 5.9.0, Win64 Development, Ryzen 9 9950X3D a RTX 5080, Direct3D 12 SM5. Všechny časové zkoušky proběhly s vykreslováním do obrazu mimo plochu, 1 920 × 1 080, 100 % rozlišení, bez vertikální synchronizace a dynamického rozlišení. Žádné souběžné zkoušky při měření. Všechny herní procesy při této kontrole běžely bez zvuku. Čas snímku vyjadřuje rozestup dvou vzorků téže fáze hry. P99,9 znamená, že 999 snímků z tisíce bylo nejvýše tak dlouhých. Krátké prodlevy se mohou objevit i s příznivým percentilem.

Z kořene repozitáře v PowerShellu spusť jednotlivé příkazy postupně. Proměnné ukazují na vlastní spustitelný soubor uvnitř balíčku. Pro ruční hraní stačí spouštěč v kořeni Windows.

```powershell
$bin = 'Windows\EternalArena\Binaries\Win64\EternalArena.exe'
$puvodni = Join-Path '..\Hratelne-0.7-I' $bin
$nova = Join-Path '..\Hratelne-0.7-I-Plynulost' $bin
python -B Tools/Test-Hitches.py $puvodni --psos
python -B Tools/Test-Hitches.py $nova --psos
python -B Tools/Test-Hitches.py $puvodni
python -B Tools/Test-Hitches.py $puvodni --eviction 10
python -B Tools/Test-Hitches.py $nova --fps 240 --trace off --visibility on
python -B Tools/Test-Hitches.py $nova --fps 240 --trace off --visibility buffer
python -B Tools/Test-Hitches.py $nova --fps 240 --trace off
python -B Tools/Test-Hitches.py $nova --fps 240 --trace cpu,frame,bookmark,log
python -B Tools/Test-Review.py $nova server
python -B -m unittest discover -s Tools
```

Nástroje vytisknou cestu v `Generated`. `Test-Hitches.py` vytvoří `hitches.json` nebo `counts.json`. Přepínač `--periods 2` umožňuje delší běh. Dočasné volby pro viditelnost a interval vyřazování platí jen v daném procesu. Bez parametru se použijí dotazy podle sestavy a interval 60 s. Pro odečty přímo ze stopy exportuj z Insights celou řadu Game Frames do CSV se sloupci ThreadName, TimerId, StartTime a Duration v sekundách. Přidej ke stejnému příkazu `--read <složka> --ticks <soubor.csv>`. Kontrola spáruje začátek podle času a čísla snímku, ověří počet vzorků a poslední snímek. Při neúplné stopě se ukončí chybou. Surové stopy mohou mít několik GB, nejsou součástí balíčku.

Původní přejímka vznikla jindy, při jiných souběžných procesech. Slouží pro srovnání stejné trasy. Přesná poloha soupeřů, zásahy a vytížení počítače se průchod od průchodu mění. Měření z jednoho počítače není zkouška dvou fyzických strojů v LAN ani měření odezvy monitoru či vlivu zvukového zařízení.
