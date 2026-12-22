# Příliv 0.7 K • Nabídka a nastavení dema

Otevři **Windows\Tise.cmd** pro tichý start, nebo **Windows\EternalArena.exe** pro běžné hraní. V prvním okně stiskni **Enter** a hraješ. Pokud chceš nejdřív zjistit, co dělat, zvol **Jak hrát** nebo **F1 / H**. Na kartě **Příliv** si prohlédneš průběh přílivu.

## První zápas

- **Rychlá hra** spustí místní týmový souboj na Přílivu s vodním cyklem. Hraješ se spojencem proti dvěma soupeřům. Pro první hru jsem zvolil boty na úrovni 2 z 5. Na výhru potřebujete 35 bodů nebo vedení po 10 minutách.
- **Vlastní zápas** ponechává původní volby pro oba režimy, Sucho i Cyklus. Výchozí obtížnost je tu 3 z 5. Lze změnit počet botů z 0 na 7, pro hostitele LAN nejvýše na 6. Rychlá hra nijak nepřepíše rozpracovanou obtížnost, režim ani počty v této nabídce.
- **Připojit se** otevře přímo volbu domácí sítě nebo stejného PC. V LAN hostitel vybere **Vlastní zápas → Založit LAN**. Oba počítače musí být ve stejné důvěryhodné podsíti /24. Po založení najde hostitel údaje pod Esc. Připojující zadá vlastní IPv4, IPv4 hostitele a 12 číslic. [Pravidla připojení](../README.md#připojení-bez-skriptů)
- **Trénink** zachovává devět suchých startů. **Esc** ho pozastaví. V zápase pod Esc běží čas i ostatní hráči dál. Hostitel musí odchod ze zápasu potvrdit, protože tím odpojí i ostatní.
- **Ukončit hru** vyžaduje potvrzení. Při omylu stačí Esc.

## Nastavení na tomto počítači

Z hlavní nabídky nebo při hraní přes **Esc → Nastavení**. Šipky nahoru a dolů nebo Tab vybírají řádek, šipky doleva a doprava mění hodnotu. Na řádku s názvem karty přepínáš stránky. Lze také klikat a táhnout za posuvníky. **Použít** uloží všechny karty a nechá nastavení otevřené. **Zpět** zahodí dosud nepotvrzené změny. **Výchozí hodnoty** připraví obnovení všech karet včetně kláves, ještě je nutné stisknout **Použít**.

| Karta | Co můžeš změnit |
| --- | --- |
| Obraz | Automatický režim, okno nebo plocha bez okrajů. Osm velikostí okna od 960 × 540 do 3840 × 2160, automatická velikost, limit 60 až 360 FPS nebo bez omezení, VSync, rozlišení scény 60–100 %, vypnuté vyhlazování, FXAA nebo TAA a tři volby stínů. |
| Zvuk | Celková hlasitost, souboj a pohyb, prostředí a výstrahy po deseti procentech. Úplné ticho při startu přes Tise.cmd trvá i po změně posuvníků. Šetrný obraz omezí pohyb kamery a záblesky. |
| Myš a HUD | Citlivost 0,008–0,160, obrácená svislá osa, zorné pole 90–115°, kříž, bod nebo kruh, čtyři barvy a velikost 75–150 %. Náhled zaměřovače reaguje ihned. Volitelný měřič ukazuje vyhlazené FPS a milisekundy na snímek. |
| Klávesy | Čtyři směry, skok, hlavní i druhý výstřel a další zbraň. Klikni na akci, stiskni novou klávesu. Při konfliktu vyber jinou nebo stiskni Esc. |

Pro vazby lze použít písmena kromě H, L, R, šipky, levý Shift a Ctrl, mezerník a pět tlačítek myši. Pro výměnu dvou akcí použij třetí volnou klávesu. Čísla bez Shiftu na české klávesnici, NumPad s Num Lock, kolečko, R, L, Tab, F1/H a Esc zůstávají pevné. Rychlá změna citlivosti přes + a − se také ukládá. Přehled ovládání používá aktuální vazby.

### Když obraz nesedí

Změna rozlišení přepne hru do okna. Velké okno se zmenší podle dostupné plochy. Na potvrzení máš 15 sekund. Esc nebo vypršení času vrátí předchozí rozměry. Pokud po restartu potřebuješ bezpečný obraz, spusť **Bezpecny-obraz.cmd**. Hra požádá o okno 1280 × 720 bez zvuku a na startu přeskočí uložené volby grafiky. V nabídce zvol vhodné nastavení a ulož ho.

Profil je v souboru `Priliv-player.ini` ve složce Saved hry. Při prvním načtení bez profilu umí hra převzít výstrahy a šetrné zobrazení z `Priliv-audio.ini` ve stejné složce. Nekopíruje data ze starších adresářů. Hodnoty mimo rozsah se při načtení zahodí. Při neúplné nebo duplicitní sadě kláves se použije celá výchozí sada. Zápis jde přes dočasný soubor a při selhání se volby vrátí.

## Technický rozsah

Základem je [0.7 J](Priliv-vyvazeni.md). Změny jsou v místním rozhraní, jeho ovládání, zobrazení a řízení hlasitostí. Během nastavení má aktivní síťový hráč neutrální vstup. Zůstávají stejná data mapy, graf botů, limity zápasu, pohyb, výzbroj, server a protokol. Pro společnou hru používejte stejný balíček.

- [Navigace a stav](../Source/EternalArena/Harbor.cpp) a [použití voleb](../Source/EternalArena/HarborOptions.cpp)
- [Hlavní panely](../Source/EternalArena/HarborPanels.inl), [nastavení](../Source/EternalArena/HarborSettings.inl) a [stejná kresba mířidla pro náhled i hru](../Source/EternalArena/Sight.inl)
- [Profil a rozsahy](../Source/EternalArena/PlayerPrefs.cpp) a [zkoušky přes ovladač hráče v UE](../Source/EternalArena/TeamChecks.cpp)

## Ověření samostatné sestavy

Win64 Development z čistého lokálního klonu `1c5676b4cdfd07491e71ec678a41dc9e53cb9e89` na UE 5.9. Prošel překlad editorového modulu, překlad hry, cook i zabalení. Protokol, návod a přídavný test migrace profilu jsou vedené odděleně od sestavených zdrojů. Verze J zůstala v původní složce. Sestava K je místní.

| Kontrola | Skutečný výsledek |
| --- | --- |
| [Kontrola balíčku](../Tools/Test-Handoff.py) | 123 vstupních souborů, 14 povinných dat a obsahu v UFS a 60 souborů Win64. Porovnání s archivem UE, kontrola lokálních cest a druhé ověření po rozbalení ZIP dávají stejné SHA-256 jednotlivých souborů. |
| Velikost | 624 445 081 B po rozbalení, 322 602 511 B v ZIP. SHA-256 ZIP je `21ddd4845a591a0191f52d88bcc3d98483b86253e8cbd08a01ebd480dde86c7f`. |
| Profily v reálném UE | 960 × 540, 1280 × 720, 1920 × 1080 a 2560 × 1080. U každé velikosti přečtení profilu druhým procesem, odmítnutí konfliktu na W, změna na F, FOV 110°, tiché výstrahy a šetrné zobrazení. Pro každý zápis 1 596 převodů hodnot do textu a zpět. |
| Obraz a obnova | Odečteny skutečné hodnoty enginu 165 FPS jako nastavený limit, 80 % rozlišení scény, FXAA a kvalita stínů 3. Ve Full HD ověřen návrat po 15 s, potvrzení, obnovení výchozích voleb, vstup z rozehrané hry, přemapovaný skok v tréninku a rychlá hra. V režimu mimo obrazovku se fyzická změna okna záměrně neprovádí. |
| Přechod z dřívějšího nastavení | Tři další samostatná spuštění v 1280 × 720. Převzetí staršího formátu bez přepisu, návrat k výchozím hodnotám při neplatných údajích a start s parametrem SafeVideo při existujícím profilu. |
| Hostitel a druhé okno | 1920 × 1080 i 960 × 540, dva skutečné klientské procesy se třemi boty. Návrat účastníka se stejnou identitou a zachovanou smrtí, další hra bez týmů na suchu, trénink a potvrzené ukončení. 121 kontrol týmových pravidel bez chyby. |
| Pohyb a ovládání | 44 offline testů, 1 033 kontrol v enginu a samostatné automatické vstupy bez chyby. Řízené kroky 60/120/240 Hz, běžný skok 5,60 m, let Pístem 1,0833 s. Suchá reference 30 průchodů, 9 752 kroků, 313 oprav, největší odchylka 0 mm. |
| Vybavení a pohyb postav | 35 scénářů arzenálu včetně 16 obnov, dva vykreslující klienti se simulovanou ztrátou. Na každém klientovi 101 jedinečných událostí. Dále 49 záběrů zbraní v tichém režimu, 191 424 kontrol kloubů a 37 širokoúhlých záběrů postav. |
| Týmy s boty | Čtyři automatizovaní klienti a čtyři boti, 75 s, odmítnutí dalšího účastníka a návrat původního. 34 startů, žádný nouzový, žádné zjištěné uvíznutí. Průměrná odezva 105,2 ms, 667 ztrát a 603 duplikací při 66 749 paketech. |
| Každý proti každému | Osm samostatných klientů, čekání, vstupy, odmítnutí devátého, návrat a konce kol podle [testu Classic](../Tools/Test-Classic.py). Průměrná odezva 104,1 ms, 873 ztrát a 788 duplikací při 87 154 paketech. Největší datagram v tomto běhu 1 160 B z povolených 1 200 B. Také vykreslený hráč se sedmi boty na 60 s bez zaznamenaného uváznutí. |
| Voda | 152 361 kontrol hranic cyklu, 1 515 únikových situací. Přímý týmový běh na dvou klientech, 14 700 vzorků, 95. percentil korekce hlavního klienta v řízených úsecích na suchu i ve vodě 0 cm. Vizuální výstraha s vypnutým zvukem a šetrným zobrazením. |
| Vstup za běhu kola | Pět příchodů v odlivu, výstraze, vzestupu, přílivu a při poklesu. První kroky po přijetí 600, 3 328, 3 692, 4 621 a 6 688. Medián odezvy 103,6 ms při 505 ztrátách z 50 340 paketů, celkem 15 214 vzorků. |
| Přerušení zápasu | Kolo se zastavilo na aktivním kroku 3 478 během výstrahy. Hráč po návratu měl stejnou identitu, skóre a počet úmrtí. Odpočet i obnovení proběhly se zastaveným časem kola. Prošlo 14 699 vzorků. |

Při prvním vývojovém průchodu skončil test staré nabídky chybou v kroku 35. Kliknutí na původní pozici tlačítka pro odchod už nezavíralo hru. Zkouška teď prochází přes samostatné potvrzení, kontroluje typ dialogu i skutečné ukončení procesu. Původní kontroly týmů, připojení a průchodu oběma herními režimy zůstaly aktivní.

Samostatná kontrola 76 protokolů herních procesů ověřila parametr `-NoSound` i potvrzení enginu o vypnutí zvukového zařízení. Z toho bylo 52 běhů bez vykreslování (NullRHI) a 24 s vykreslováním mimo obrazovku (RenderOffscreen). Výkonnost z běhů bez obrazu neodvozuji.

## Plynulost v zápase

Samostatné měření běželo po ukončení ostatních herních zkoušek. Stejná trasa s osmi účastníky jako v [0.7 J](Priliv-vyvazeni.md), jeden automatizovaný pohled, sedm botů, dvě řízené salvy a celý cyklus vody. RTX 5080, 1920 × 1080, D3D11, rozlišení scény 100 %, VSync vypnutý, limit 240 FPS. Obraz se vykresloval mimo obrazovku. Vliv monitoru, myši, zvuku a jiného PC z tohoto měření nelze vyčíst.

| Verze | Snímků za 120 s | FPS | p95 | p99 | p99,9 | Maximum | Nad 12,5 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| J | 28 795 | 239,99 | 4,471 ms | 4,597 ms | 4,848 ms | 5,670 ms | 0 |
| K | 28 793 | 239,98 | 4,477 ms | 4,619 ms | 4,886 ms | 6,254 ms | 0 |

V autoritativní simulaci proběhlo 7 200 kroků pro osm účastníků. Serverový krok měl 95. percentil 0,364 ms a maximum 1,467 ms. Během zátěžové scény bylo aktivních až 24 hrotů.

Nejdelší interval snímku nastal v obou případech v kroku 1 389. Maximum K je o 0,584 ms vyšší. V tomto průchodu se delší zásek neobjevil. Jde o jeden cyklus pro každou verzi. Samotné maximum neprokazuje trvalou změnu výkonu.

## Jak kontroly zopakovat

V kořeni zdrojů s připravenou sestavou ve vedlejší složce spusť v PowerShellu následující příkazy. První spouštěč je běžné .exe hráče. Pro samostatné klienty a autoritativní proces používají skripty vnitřní binárku. Každý běh zakládá vlastní pracovní adresář pod Generated. Pro suchý záznam vyber novou prázdnou cestu. Měření výkonu nech až po ukončení ostatních kontrol.

```powershell
$balik = '..\Hratelne-0.7-K\Windows'
$start = Join-Path $balik 'EternalArena.exe'
$hra = Join-Path $balik 'EternalArena\Binaries\Win64\EternalArena.exe'
python -B -m unittest discover -s Tools
pwsh -NoProfile -File Tools/Test-Priliv.ps1 -Game $hra
python -B Tools/Test-Options.py $start
python -B Tools/Test-Options.py $start --short --width 960 --height 540
python -B Tools/Test-Options.py $start --short --width 1280 --height 720 --profiles
python -B Tools/Test-Options.py $start --short --width 2560 --height 1080
python -B Tools/Test-Harbor.py $start --pair
python -B Tools/Test-Harbor.py $start --pair --small
python -B Tools/Test-Dry.py $hra 'Generated\SuchoK'
python -B Tools/Test-Escape.py $hra
python -B Tools/Test-Duel.py $hra --render --split --impaired
python -B Tools/Test-Crew.py $hra
python -B Tools/Test-Crew.py $hra --mode wide
python -B Tools/Test-Gear.py $hra --mode small
python -B Tools/Test-Bots.py $hra --clients 1 --bots 7 --cycle --seconds 60 --render --dry
python -B Tools/Test-Bots.py $hra --clients 4 --bots 4 --teams --cycle --impaired --rejoin --seconds 75
python -B Tools/Test-Classic.py $hra --players 8 --impaired
python -B Tools/Test-Tide.py $hra --checks
python -B Tools/Test-Tide.py $hra --render --silent --quiet --teams
python -B Tools/Test-Tide.py $hra --impaired --late
python -B Tools/Test-Tide.py $hra --pause
python -B Tools/Test-Hitches.py $hra --fps 240 --trace off
```

[Spouštěč zkoušky nabídky](../Tools/Test-Options.py) vytváří samostatný profil pro druhé spuštění. Testy voleb v kódu jsou oddělené od běžné hry. Při automatickém běhu vyžadují parametry `-MenuCheck -unattended -OptionTrial -UserDir=…`. Veškeré uvedené herní zkoušky běžely s vypnutým zvukem. U kontroly výzbroje ponech `--mode small`, u vykreslené vody ponech `--silent`.

## Co ještě vyzkoušet osobně

1. Na skutečném monitoru přepnout režim okna a jednou nechat uplynout 15 s. Ověřit ostrost, polohu okna a velikost písma při vlastním škálování Windows.
2. Vybrat vlastní citlivost a zkusit přesnost při skoku i pocit z myši. Zkusit skutečný ovladač a případná boční tlačítka myši.
3. Až to bude vhodné, posoudit jednotlivé hlasitosti poslechem v zápase s výstrahou. Tichá kontrola ověřuje hodnoty a uložení, poslech zůstává otevřený.
4. Odehrát zápas na dvou fyzických počítačích a nechat nového hráče založit hru bez nápovědy vývojáře. Dosavadní síťové zkoušky používají samostatné procesy na jednom PC a místní simulaci zpoždění a ztrát.
