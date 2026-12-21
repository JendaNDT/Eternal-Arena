# Příliv 0.7 E • Celá elektrárna Bílý proud

**Hratelná sestava pro Windows.** Západní rampa a hlavní rotor z [prvního vzorku D](Priliv-bily-proud.md) teď přecházejí do členěného obvodu, tří prosklených velínů a mostu s obslužným podhledem. Za obvodem je moře ze všech čtyř stran. V přímém souboji používá stejnou sadu součástí výzbroj v ruce, u soupeře i na stojanu. Herní mapa je pořád `L_Priliv`. Tato lokální etapa pokrývá vzhled celého prostoru a úpravu současných modelů hráčů a zbraní. Další části [plánu dokončení](Priliv-dokonceni.md) tím nejsou uzavřeny.

## Co vyzkoušet

- **Prohlídku** spustí `Hratelne-0.7-E\Windows\Prohlidka.cmd`. Během 48 sekund projde šestnáct třísekundových záběrů. Zvednutí hladiny je zkrácené na 6 s. Dále uvidíš rotor, značení rampy, ponor, palubu, podmostí, velíny, odvodnění, odliv a skaliska. Esc prohlídku ukončí.
- **Zápas** spustíš přes `Windows\EternalArena.exe` a Enter. Výchozí hra jsou týmy se třemi boty. Po odpočtu se při 9:05 ozve výstraha. V 9:00 se začne plnit jímka, v 8:50 má voda 3 m, v 8:10 klesá a v 8:00 je dno opět suché. Vyzkoušej nástup na R1 za výstrahy a na druhé straně jímky R2 při odlivu. Sleduj zachování světel a mokré stopy. Pro samostatné rozcvičení se zbraněmi bez cyklu zvol nula botů.
- **Volný běh** nabízí Trénink. Začni klávesou 8 u B1, otoč se k turbíně, po západní rampě vyběhni na ochoz a obejdi nejbližší velín. Ze startu 9 vystoupej na most a projdi kolem menšího rotoru ke skalám. Klávesa L vypne pomocné trasy. Trénink zůstává suchý.
- **Síť a ovládání** popisuje [návod](../README.md). Nabídka umožňuje přepnout režim, vypnout cyklus i založit hru na místním PC. Další PC vyžaduje samostatně zvolenou důvěryhodnou LAN. Pro přímé porovnání D a E použij příslušné samostatné balíčky. Přepínač `-ClassicLook` vrací starší prostředí před D, neobnovuje původní modely výstroje.

## Kde se změnil obraz

| Místo | Co má být vidět a jak je to vyřešeno |
|---|---|
| Ochoz a velín | K2, K10 a K12 mají prohnutý plášť, průsvitné sklo, tmavé jádro, stolky, podpěry monitorů a stropní světla. Při obcházení se posouvají proti rámům oken. Výšky, pevné kryty a výhledy pro střelbu určuje původní mapa. Do velínu se nevstupuje. |
| Obvod | Na okruhu se střídají technologické skříně, přívody vzduchu, servisní uzávěry a pobřežní zasklení s patkami. Vnější výztuhy jsou za hranicí hry. Typ pláště rozlišuje čerpadla, servisní věže a velíny. Zakončení u ramp nechává volný výběh. |
| Most a dno | Paluba a obě šikmé části mají vlastní podhled, postranní profily, podélná světla a úchyty. Pod východním rotorem jsou mezi svislými žebry světlé podpěry s provozními světly. U paty stěn zůstávají měrky, pěna a únikové značky. |
| Materiály | U paty plášťů vedou prostorové rošty se samostatnými boky, tmavou vanou a horními kovovými hranami. Boční trasy odvodnění končí před těmito rošty. Spáry, šrouby, protiskluz a mapy navlhnutí jsou převážně shaderové detaily. Odliv drží zvýšený lesk odkrytého dna do konce dané fáze. Jemná kresba se filtruje podle velikosti v obraze. |
| Moře a světlo | Dvě vrstvy prostorových hřebenů a 24 tvarovaných skalních těles. Lomové plochy, šum ve světových souřadnicích, sklon a výška rozdělují kámen a sníh. Obloha, pohyb moře a pásma příboje jsou počítané v materiálech. Směr denního světla je společný s oblohou. Žlutá a jantarová vedou k únikům, tyrkysová označuje zařízení. |
| Postava | Přilba má zakřivený štít, průzor, boční uzávěry a dvojici filtrů. Ramena, tlakové nádoby, opasek, lokty a chrániče jsou samostatně modelované části. Předloktí směřují od loktů k úchopům zbraně podle aktuálního zamíření a kopnutí. Vlna má modrou výstroj a kruh, Žár oranžovou a trojúhelník. V režimu každý proti všem je soupeř červený. |
| Výzbroj | **Spona** má dvě světlé čelisti a tyrkysové vedení. **Píst** má oranžové tlakové pouzdro a obruče. **Hřeben** má tři hlavně a zelené indikátory. **Vřeteno** má fialové indukční prstence a otevřené vedení jádra. Matná pryž, kování, lak a svítící díly mají samostatnou odezvu na světlo. Drobné šrouby a prvky závěru jsou vyhrazeny první osobě. |

### Co opravily průběžné kontroly

V první verzi byla z některých směrů za sklem vidět ostrá hrana stropní desky a vnitřek ztrácel hloubku. Zaoblení desek nyní sleduje fasádu a za pulty je navíc přepážka. Na západě se u K12 křížil liniový žlab a obloukový rošt. Úseky u K12, K6, K2 a K8 jsou rozdělené, boční osazení roštu dostalo skutečnou výšku. V prvním záběru skal se sníh skládal do pruhů kopírujících terén. Změnilo se vzorkování v prostoru, sklon lomů, tvar vrcholů i ukončení skal pod hladinou. Další průchod sjednotil úchopy s polohou zbraně a rozdělil původní lesklý povrch výstroje.

## Doklady a kontrola obrazu

Celkem 56 vybraných záběrů v **Snimky-0.7-E** vedle projektu jsou přímé PNG z běžící sestavy Win64. Hlavní snímky 01–17 ukazují prostor. V **Srovnani** je šest dvojic D/E včetně mostu, podmostí, moře a jímky. Všech 27 původních definic kamer se shoduje včetně FOV a kroku. Rotory, mraky a vlny mají vlastní čas. Ve **Voda** jsou pevné kamery, v **Hra** záběry z pohledu klienta s HUD. Čísla 01–06 v této složce pocházejí z řízených síťových situací s výzbrojí, které nastavují účastníky do konkrétních pozic. Běžný týmový zápas zachycují `Tymy-velin`, `Zar`, `Spoluhrac`, `Pod-rotorem` a `Vysledky`.

Dva čerstvé procesy hry uložily po 47 záběrech v 1920 × 1080. Pokaždé byl hotový materiál, připravený vykreslovací stav a aktivní komponenta vody bez kolizí. V prvních třech záběrech hlásila polohy −65, 120 a 300 cm. Záporná poloha při suchu schovává plochu pod podlahu. Po suchém pohledu 26 následuje okamžitý skok na 300 cm v pohledu 27 ze stejné kamery jako 03.

| Střední absolutní rozdíl RGB v kontrolní oblasti, škála 0–255 | Běh 1 | Běh 2 |
|---|---:|---:|
| Suchá jímka proti plné | 85,723 | 86,782 |
| Vlnění při opakovaném plném stavu | 29,285 | 27,770 |
| Rotující lopatky | 16,861 | 28,007 |
| Kontrolní plocha na pevné stěně | 0,145 | 0,145 |
| Rampa před ponořením a po něm | 43,871 | 43,608 |

Navíc **Kontrola.csv** srovnává všech 47 párů mezi běhy v rastru 16 px od bodu (7, 9), tedy v 8 040 bodech na obrázek. Rozsah je rozdíl nejvyššího a nejnižšího jasu s vahami 0,3 / 0,6 / 0,1. Stejná oblast scény ze dvou startů dala u detailu žlabu 36 změnu 0,000 a u podmostí 09 změnu 0,003. Hodnoty ukazují opakovatelnost pevných pohledů. Neprokazují absenci všech artefaktů za běhu.

## Ověření hratelnosti

Procesy v testech běžely na jediném počítači, síť používala jen loopback. Klientskou stranu ovládala automatizace. NullRHI ověřuje simulaci bez obrazu. Vykreslované zkoušky používaly skutečný grafický výstup UE mimo obrazovku.

| Zkouška | Výsledek |
|---|---|
| Data a pohyb | 32 testů nástrojů. V balíčku 1 033 kontrol pohybu bez chyby a samostatná kontrola kláves se zvukovým zařízením. Řízené kroky 60/120/240 Hz daly shodně skok 5,60 m, vrchol 1,225 m a Píst 1,0833 s. |
| Suchá reference A | 30 běhů, 9 752 kroků, 313 kontrol oprav a 0 mm rozdílu přehrání. Shoda 17 kolizních obrazů, 29 měřicích míst u W3 a 1 708 kroků záznamů začátku zápasů. Manifest odpovídá geometrii a pohybu. |
| Voda B a úniky C | Bez obrazu 152 361 kontrol vody a 1 515 úniků botů na pěti obtížnostech. Žádné obrácení trasy ani záchranný zásah. |
| Dva klienti FFA | První s obrazem, druhý a server bez něj. 14 700 shodných stavů, medián odezvy 8,4 ms. Kontrola výstrahy, ponoru, R1, R2, položek, odlivu a úmrtí v kroku 5 146. |
| Osm klientů v týmech | Bez obrazu, devátý odmítnut, 57 212 shodných stavů. Ztraceno 1 819 ze 181 925 paketů, 1 652 duplicit a 2 544 dodatečných zpoždění. Medián odezvy 104,9 ms, největší datagram 1 160 B. V kontrolních oknech běhu na suchu a ve vodě p95 korekce 0 cm. |
| Čtyři klienti a čtyři boti FFA | Bez obrazu, při výpadku a návratu zůstala identita a bilance hráče. Ztraceno 645 ze 64 364 paketů, průměrná odezva 105,32 ms. Žádná neshoda ověřených tabulek. |
| Dva vykreslující klienti a šest botů | Týmy, úroveň 4. Každý klient porovnal se serverem 65 tabulek, 45 týmových startů, průměrná odezva 12,75 ms. |
| Nabídka a prohlídka | Přes hlavní exe prošlo 55 týmových pravidel, vstup z nabídky, připojení druhého klienta, přepnutí režimu a návrat. Šest kontrolních snímků. Hlavní exe s parametrem prohlídky proběhlo až do ukončení. |
| Editor UE 5.9 | Úspěch BotLayers a EditorPlay včetně 40 kontrol kláves v Play. |
| Classic FFA | Čtyři samostatní klienti, odchod a návrat, v jednu chvíli až 22 střel ve vzduchu. Průměrná odezva 8,3 ms. |
| Výzbroj | V každé z pěti úspěšných variant 35 situací, osm režimů, 16 obnovených stanovišť, průchod zónou a opětovné připojení. Přímý přenos s obrazem 12,9 ms, zhoršený bez obrazu 104,3 ms, s obrazem 960 × 540 včetně snímků 105,8 ms, Full HD bez snímků 105,4 ms a Full HD se snímky střelce 106,1 ms. Hodnoty jsou průměry RTT. |
| Běžný týmový zápas | Jeden vykreslující klient a sedm botů úrovně 3. Žár zvítězil 35 ku 34 po 14 192 krocích. Výsledek souhlasil na serveru i u klienta. Shoda 238 tabulek, 86 startů bez náhradního umístění. Snímky ve složce **Hra** zahrnují i výsledek. |
| Pět celých cyklů | Sedm botů a jeden vykreslující klient, 36 000 kroků za 599,985 s, skóre Vlna 91 a Žár 101. Shoda 602 z 602 tabulek, 209 startů bez náhradního umístění. Bez uvíznutí podle prostorového testu. Nejmenší úhlopříčka obálky pohybu při vzorkování 4× za sekundu v souvislých oknech stejného života byla 5,65 m za 6 s a 9,09 m za 12 s. |

**Při měření skoku záleželo na načasování snímání.** Dva pokusy s umělým zpožděním, ztrátou přibližně 1 % a současným ukládáním PNG na obou klientech ve Full HD neprošly. Druhý klient nahlásil vrchol 116,8 a 115,5 cm mimo pásmo 119–124 cm. Test žádal zápis jeho snímku v kroku 50 těsně před vrcholem. Při vykreslování bez zápisu naměřil 122,5 cm. Totéž vyšlo i se zápisem obou pohledů při 960 × 540. Přímo bez umělé ztráty vyšlo při záznamu obou pohledů ve Full HD 122,3 cm.

[Test souboje](../Tools/Test-Duel.py) proto v režimu Full HD se zhoršeným přenosem standardně ukládá snímky jen z klienta A. Klient B dál vykresluje a měří. V této kombinaci vyšlo 122,5 cm, u odrazu Pístem 525,5 cm. Přepínač `--both-shots` dovoluje zopakovat citlivou kombinaci. `--no-shots` vypíná pouze zápis PNG. Zůstala stejná simulace, pravidla sítě i tolerance testu. Snímky **Hra/01–06** zachycují původní běh se současným zápisem, neposuzuj podle nich výšku skoku.

## Výkon při plném obsazení

Windows 11 x64, Ryzen 9 9950X3D, RTX 5080, ovladač 621.47, UE 5.9.0, Win64 Development, D3D12 SM5, TAA, kvalita stínů 5, 1920 × 1080 při 100 %. VSync, dynamické rozlišení, zvuk a limit FPS vypnuty. Klient používal `-RenderOffscreen` bez pořizování snímků. Výstup má skutečné intervaly mezi snímky v enginu. Nejde o měření obnovovací frekvence monitoru.

Samostatný server 60 Hz a klient s běžnými vstupy řízenými testem. Sedm botů úrovně 3, týmový zápas s cyklem. Stejně jako u D je pro desetiminutovou zkoušku zvednutý limit fragů na 1 000, čas běží normálně. Seed bota vychází z čísla života, pozice v seznamu a čísla kola. Časování a průběh bojů mohou mezi běhy kolísat. První perioda byla zahřívací, poslední sloužila k dohrání. V těchto dvou periodách se překrývaly i jiné zkoušky. Pro srovnání s D beru předem určené tři prostřední cykly bez dalších herních testů. Každý trval 120 s.

| Cyklus E | Počet snímků | FPS | Medián ms | p95 ms | p99 ms | Maximum ms |
|---|---:|---:|---:|---:|---:|---:|
| 2 | 56 378 | 469,80 | 2,061 | 2,445 | 4,122 | 17,015 |
| 3 | 56 669 | 472,25 | 2,050 | 2,506 | 4,035 | 16,264 |
| 4 | 57 712 | 480,92 | 2,041 | 2,367 | 2,800 | 16,085 |

**170 759 snímků za 360,0045 s dává 474,32 FPS.** Ve stejné metodice na tomto stroji měla D 480,56 FPS. Rozdíl −1,30 % je malý v kontextu rozptylu jednotlivých průchodů. Nejvyšší p95 ze tří intervalů se změnil z 2,545 na 2,506 ms, nejvyšší p99 z 3,087 na 4,122 ms. Cíle 8,33 ms pro p95 a 12,5 ms pro p99 jsou splněné. Ojedinělé snímky byly delší. Tyto hodnoty nezaručují 120 FPS v každém okamžiku.

Při kladné hladině vychází nejvyšší p95 snímku 2,418 ms. Ze tří cyklů mělo herní vlákno klienta nejvýše 2,476 ms v p95, vykreslovací 2,016 ms a GPU 1,243 ms oproti 1,162 ms na GPU v D. Čítače běží souběžně a nesčítají se. Samostatnou cenu simulace na serveru, jednotlivých shaderů a zvuku jsem neměřil. Přesné čítače obsahuje **Vykon.csv** u snímků.

## Jak zkoušky zopakovat

Příkazy spouštěj v PowerShellu v kořeni projektu. Po [sestavení](../README.md) nastav první řádek podle umístění celého balíčku. Číselné kontroly a záznamy používají vývojovou sestavu a testovací přepínače. Pro reprodukci výkonu nech při druhém až čtvrtém cyklu běžet jen test se sedmi boty. Pro běžný zápas použij nabídku.

```powershell
$win = (Resolve-Path '..\Hratelne-0.7-E\Windows').Path
$game = "$win\EternalArena\Binaries\Win64\EternalArena.exe"
$run = Join-Path $PWD ('Generated\overeni-E-' + [guid]::NewGuid().ToString('N'))
python -B -m unittest discover -s Tools
.\Tools\Test-Priliv.ps1 -Game $game
python -B Tools/Test-Dry.py "$game" "$run\sucho" --render
python -B Tools/Test-Tide.py "$game" --checks
python -B Tools/Test-Escape.py "$game"
.\Tools\Test-Current.ps1 -Game $game -OutputRoot "$run\obrazy"
python -B Tools/Test-Harbor.py "$win\EternalArena.exe" --pair
python -B Tools/Test-Tide.py "$game" --render
python -B Tools/Test-Tide.py "$game" --clients 8 --teams --impaired
python -B Tools/Test-Bots.py "$game" --clients 4 --bots 4 --cycle --impaired --rejoin --seconds 65
python -B Tools/Test-Bots.py "$game" --clients 2 --bots 6 --teams --level 4 --cycle --render --seconds 64
python -B Tools/Test-Duel.py "$game" --render
python -B Tools/Test-Duel.py "$game" --impaired
python -B Tools/Test-Duel.py "$game" --render --impaired --split
python -B Tools/Test-Duel.py "$game" --render --impaired --no-shots
python -B Tools/Test-Duel.py "$game" --render --impaired
python -B Tools/Test-Classic.py "$game" --players 4
python -B Tools/Test-Bots.py "$game" --clients 1 --bots 7 --teams --cycle --render --profile --endurance
python -B Tools/Test-Bots.py "$game" --clients 1 --bots 7 --teams --cycle --render --complete
```

[Editorové kontroly](Boti.md) se spouštějí v samostatném procesu příkazem pro skupinu `EternalArena.Priliv.`. V testu přes Slate se klávesy posílají dovnitř vlastního testovacího okna. Test nepřepíná jazyk systému.

## Jak vzhled udržovat

- [Sestavení elektrárny](../Source/EternalArena/Current.cpp) používá rozměry z dosavadního manifestu. [Konstrukce](../Source/EternalArena/CurrentPlant.h), [profily](../Source/EternalArena/CurrentMesh.h), [rotor](../Source/EternalArena/CurrentRotor.cpp) a [pobřeží](../Source/EternalArena/CurrentCoast.cpp) jsou původní prostorová geometrie vytvářená při startu. V [mapě](../Content/Maps/L_Priliv.umap) ani v datech `Design` nebylo nutné nic měnit. Geometrie pro obraz nemá kolize. Server bez vykreslování ji vynechává.
- [Výstroj](../Source/EternalArena/CurrentEquipment.h) přebírá zobrazený stav přes [DuelView](../Source/EternalArena/DuelView.cpp). Směr hlavy určuje zamíření a rozkrok vychází z běžící simulace pohybu, stejně pro hráče i boty. Ruce a úchyty jsou čistě vizuální. Nedávají žádné údaje do míření, serverové střelby či pohybu. Potvrzený zásah se po krátkém zvýraznění vrací k materiálu obleku. Připojení grafiky nevyžaduje změny protokolu.
- [Pět materiálů](../Content/Art) má uvnitř společný i vlastní [zdrojový program](../Tools/WhiteCurrent). Ověřeno proti všem pěti souborům uasset. Při změně HLSL obnov jen označené materiály podle [postupu D](Priliv-bily-proud.md), včetně nového skla `M_CurrentGlass` ve verzi E. Generátor zachovává identifikační značku `Priliv.D.` také pro tuto verzi. V sestavě nejsou potřeba cesty ke zdrojům, obrázky studie, Blender či editor.
- [Kamery](../Source/EternalArena/CurrentStudy.cpp) a [kontrola vykreslení](../Tools/Test-Current.ps1) umožňují opakování. U [časů snímků](../Source/EternalArena/CurrentTiming.cpp) použij z klientského logu řádky `WHITE_STATS`. Průměr FPS je 1 000 krát součet počtu snímků dělený součtem časů v ms. Sloupec `flood` je podmnožina snímků při kladné hladině, nikoli doba samotného výpočtu vody.

## Otevřené kontroly a hranice

Geometrie má původní herní rozměry a vysoké kryty místy brání výhledu na rotor. Velíny jsou součástí pláště. Interiéry jsou zjednodušené, odrazy okolí a příboj jsou aproximace. Pěna nepoužívá hydrodynamickou simulaci a v hladině se přesně nezrcadlí pohybující se postavy. Různá úroveň detailu je řešena hlavně hustotou modelování podle vzdálenosti a účelu a filtrací jemných prvků v materiálu. Samostatná sada přepínaných modelů LOD pro každý objekt nevznikla.

Výstroj používá stávající procedurální pózy a samostatné tuhé díly. Úchop je zkontrolován na snímcích z obou stran. Při krajních úhlech nelze vyloučit průnik drobných částí. Plná kosterní animace a další práce na zvuku zůstávají pro další etapy.

K lidskému posouzení zůstává rozpoznání obou týmů a úniku do dvou sekund bez zvuku, vnímání lesku za sprintu, orientace u proskleného obvodu a hraní na dvou fyzických PC. Výsledky z jednoho stroje neukazují výkon jiné grafické karty ani chování skutečné LAN. Starší hratelná D a její snímky zůstávají oddělené.
