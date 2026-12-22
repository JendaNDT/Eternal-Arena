# Příliv 0.7 M · Kompatibilita dema pro Windows

## Jak začít

Rozbal celý ZIP do vlastní zapisovatelné složky. Ve `Windows` otevři `EternalArena.exe`. Pro tichou hru použij `Tise.cmd`. Enter spustí Týmy se třemi boty. Ve Vlastním zápase vybereš Classic, další boty nebo domácí LAN.

| Situace | Postup |
|---|---|
| Po stažení něco chybí | Spusť `Overit-soubory.cmd`. Zkontroluje SHA-256 ostatních 63 souborů podle místního seznamu `Soubory.json`. Při neshodě rozbal ZIP znovu do nové složky. |
| Hra má nevhodné rozlišení | `Bezpecny-obraz.cmd` otevře tiché okno 1280 × 720 přes DirectX 11 s úsporným nastavením. V Nastavení otevři Obraz a klikni na **Použít**, až budeš s obrazem spokojený. |
| Chci vybrat grafický profil | Spusť `Kontrola-PC.cmd`. Počkej na výsledek, ukonči jej klávesou Esc. V běžné hře vyber doporučený profil na kartě Obraz. Pokud máš v boji propady, zvol nižší profil nebo menší okno. |
| Chci porovnat DirectX 12 | Odděleně spusť `Kontrola-DX12.cmd`. Pro skutečné tiché hraní přes toto rozhraní slouží `DX12-Tise.cmd`. Základní volbou zůstává DirectX 11. |

Prohlídka načte tutéž arénu. Pro srovnání nech hru vpředu, nezmenšuj okno a neměň během měření velikost. Kontrola se snaží otevřít 1920 × 1080. Řiď se skutečným rozlišením na výsledkové kartě. Při změně velikosti nebo nedostatku vzorků doporučení nezobrazí. Lokální výsledek v `EternalArena/Saved/Kontrola-PC.txt` každá dokončená kontrola přepíše. Neobsahuje jméno hráče, síťové adresy ani identifikátory počítače. Hra výsledek nikam neodesílá.

## Co profil mění

| Profil | Strop FPS | Rozlišení 3D scény | Vyhlazování | Stíny |
|---|---:|---:|---|---|
| Úsporný | 60 | 70 % | FXAA | vypnuté |
| Vyvážený | 120 | 85 % | FXAA | střední |
| Plný | 240 | 100 % | TAA | vysoké |

Předvolby zachovávají velikost okna, vertikální synchronizaci, zorné pole, šetrný obraz, zvuk, myš i klávesy. Nastavení můžeš dále upravit ručně. Profil pak bude označený jako vlastní. Na řádku profilů funguje myš a šipky doleva a doprava. Přepnutí režimu okna musíš potvrdit do 15 sekund. V nouzovém režimu se dočasně vypíná i vertikální synchronizace. Změna citlivosti za hry v tomto režimu nepřepíše starý profil na disku. Výslovné uložení přes Použít ho nahradí.

### Jak číst kontrolu PC

Prohlídka běží bez zvuku v plné kvalitě s limitem 240 FPS. Měří rozestupy snímků na herním vlákně od konce prvních 1,5 s do konce 21 záběrů. Zahrnuje pohyb kamery a střihy. Ukazatel p95 udává čas, do kterého se vešlo 95 % snímků. Vedle průměru sleduj hlavně počet snímků nad 25 ms. Monitor, vstupní odezvu a výkon při střelbě tento průjezd neměří.

Orientační pravidlo dává rezervu pro zápas. Při p95 do 5,5 ms a průměru alespoň 180 FPS nabídne Plný. Při p95 do 10 ms a alespoň 90 FPS nabídne Vyvážený. Jinak nabídne Úsporný. Jde o konzervativní doporučení pro první hru, bez automatického přepisu nastavení. Na pomalém stroji může být potřeba vedle profilu snížit i rozlišení okna.

## Co bylo ověřeno

Sestavení Win64 Development z čistého lokálního klonu `a2c22b4c37cf555a68e60c7503faa1ccb8737ba3` v Unreal Enginu 5.9.0. Přeložen editorový modul i hra, zpracování obsahu hlásilo nula chyb a varování. Předání zahrnuje 130 kontrolovaných vstupů, 14 položek herních dat v UFS a 64 přenosných souborů. Testy hry běžely z rozbalené kopie v cestě s mezerami a českými znaky. Původní sestavy a uživatelský profil zůstaly oddělené.

[Nástroj pro zabalení](../Tools/Pack-Windows.py) ověřuje i shodu knihovny DirectML s instalací enginu. Uměle odlišný vstup odmítl před kopírováním. Při prvním opakování balení se všech 64 souborů shodovalo, ale čas vytvoření seznamu `Soubory.json` měnil SHA-256 ZIPu. Po převzetí časového razítka z EXE vznikly ze stejného archivu UAT dva po bajtech shodné ZIPy o 322 642 669 B. Shoda se týká opakovaného balení téhož sestavení.

### Obraz a vstupy

| Zkouška s vykreslováním mimo obrazovku | Výsledek |
|---|---|
| 960 × 540, 1280 × 720, 1920 × 1080 a 2560 × 1080 | Nabídka a ovládání prošly. Obnova z původního zvukového profilu, vadné hodnoty, nouzové spuštění a návrat režimu okna. |
| 960 × 540 a 3440 × 1440 na DX11, 2560 × 1440 a 3840 × 2160 na DX12 | Myš a klávesnice přes vstup hráče v UE, všechny tři profily, ruční změna a uložení. Ověřeny hodnoty na disku i nastavení vykreslování po potvrzení. |
| Týmy 960 × 540 v šetrném režimu a 1024 × 768 na DX11, 3840 × 2160 na DX12 | Spuštění přes nabídku, zápas, výsledky a kontrola rozměrů snímků. |
| Classic 3840 × 1080 na DX12 | Jeden automatizovaný hráč a sedm botů, tabulka a výsledek kola. Široký obraz zachovává vodorovné zorné pole a ukazuje menší výšku scény. |
| 1280 × 720 na integrovaném Radeonu | Úsporné nastavení, týmový zápas se třemi boty až po výsledek. Volba grafiky byla ověřená podle skutečně použitého zařízení v UE. |

Zkoušky českého menu používají zkrácená kola a izolovaný profil. U spouštěčů pro kontrolu a obnovu čte automatizace parametry z příslušného CMD a spustí s nimi přímo EXE s přidanou izolací, vypnutým zvukem a vykreslováním mimo obrazovku. Kontrola souborů se spustila přímo přes CMD. Samostatně byl ověřen odlišný obsah souboru a chybový návratový kód.

### Hratelnost a síť

- 44 offline testů. Ve hře 1 033 kontrol pohybu při řízených krocích 60, 120 a 240 Hz a samostatná kontrola vstupů bez chyb. Přehrání 30 suchých tras dalo 9 752 kroků, 313 oprav a nulovou odchylku po přepočtu.
- 35 scénářů arzenálu včetně všech 16 stanovišť. Kontrolní průchod výzbrojí v malém okně dal 49 záběrů. Kontrola postav měla 191 424 ověření bez chyby a 37 záběrů v širokém okně.
- 152 361 kontrol pravidel vody a 1 515 scénářů úniku botů. Při tichém týmovém cyklu 14 700 porovnaných snímků síťového stavu. Classic prošel i zastavením a návratem a samostatně pěti vstupy do rozehraného cyklu při zhoršeném spojení.
- Classic s osmi klienty odmítl devátého a přijal návrat. Ze 86 625 datagramů simulace zahodila 868, zdvojila 783 a zdržela 1 213. Průměrná zpáteční odezva 104,8 ms. V týmech se čtyřmi klienty a čtyřmi boty po návratu sedělo 76 záznamů skóre. Z 68 822 datagramů jich vypadlo 690, průměrná odezva byla 106,49 ms. Největší pozorovaný datagram v těchto zkouškách měl 1 160 B z limitu 1 200 B.
- Síť probíhala jen na místním počítači přes loopback. Zpoždění a ztráty dodal testovací prostředník. Část procesů běžela bez vykreslování přes NullRHI, měření FPS se jich netýká.

### Měření na grafických kartách

Windows 11 Pro x64, sestavení 26300. Na jednom PC je GeForce RTX 5080 (ovladač 32.0.16.2147) a integrovaná AMD Radeon Graphics (32.0.21044.64). Volba adaptéru platila jen po dobu běhu příslušného procesu. Podrobná [měření v JSON](Prijemka/Kompatibilita.json) obsahují také počty vzorků.

**Kontrola PC** běžela přes stejné záběry na obou kartách, vždy samostatně. Všechny tři běhy měly 1920 × 1080, scénu 100 %, plné nastavení, vypnutou vertikální synchronizaci a limit 240 FPS.

| Karta a rozhraní | Průměr FPS | p95 | p99 | Maximum | Nad 25 ms | Doporučení |
|---|---:|---:|---:|---:|---:|---|
| RTX 5080, DX11 | 239,98 | 4,187 ms | 4,227 ms | 4,342 ms | 0 | Plný |
| RTX 5080, DX12 | 239,99 | 4,190 ms | 4,223 ms | 4,402 ms | 0 | Plný |
| Radeon, DX11 | 18,38 | 63,579 ms | 134,002 ms | 1 257,840 ms | 476 | Úsporný |

U RTX narážejí oba průjezdy na strop FPS. Rozdíl setiny snímku za sekundu nevypovídá o rychlejším rozhraní. První souběžná kontrola na Radeonu dala 20,63 FPS s nejdelším snímkem 1 247,5 ms. Opakování bez ostatních herních procesů rovněž obsahovalo dlouhý zásek. Příčina tohoto jednotlivého maxima není z časů průjezdu určitelná. Pro tento Radeon proto doporučuji **Bezpecny-obraz.cmd**, následně **Nastavení → Obraz → Použít** pro uložení úsporného profilu v menším okně.

**Zápas** používá měření z [testu plynulosti](../Tools/Test-Hitches.py). Classic, sedm botů, jeden automatizovaný klient, 7 200 aktivních kroků a celý cyklus vody včetně odtoku. Obě zkoušky proběhly samostatně přes DirectX 11 bez synchronizace s displejem. Rozlišení, profil i limit jsou záměrně jiné podle použité karty. Jde o kontrolu hratelného nastavení pro každou z nich. Srovnání generací L a M je možné přímo na RTX při stejném nastavení.

| Verze a obraz | Průměr FPS | p95 | p99 | Maximum | Nad 25 ms |
|---|---:|---:|---:|---:|---:|
| [L](Priliv-signaly.md) · RTX 5080, 1080p, 100 %, strop 240 | 239,98 | 4,511 ms | 4,659 ms | 6,087 ms | 0 |
| M · RTX 5080, 1080p, 100 %, strop 240 | 239,99 | 4,462 ms | 4,589 ms | 5,352 ms | 0 |
| M · Radeon, 720p, 70 %, strop 60 | 60,00 | 16,916 ms | 17,120 ms | 17,685 ms | 0 |

Jde o skutečné vykreslování mimo obrazovku. Tabulka udává dobu mezi snímky na herním vlákně. Samostatný čítač času GPU není synchronní s těmito vzorky. U Radeonu má p95 GPU 21,358 ms, takže 60 FPS z herního vlákna nezaručuje stejný výsledek na fyzickém displeji. Výkonové údaje neobsahují spouštění programu. Ve všech případech byl zvuk vypnutý.

Při prvním spuštění rozšířeného testovacího skriptu zpracování nápovědy Pythonu odmítlo samostatný znak procenta. Hra v tomto pokusu ještě neběžela. Po opravě nápovědy proběhly oba samostatné zápasy. U 91 protokolů herních procesů z rozbalených sestav jsem ověřil parametr `-NoSound` i skutečně vypnutou inicializaci zvukového zařízení. 40 procesů vykreslovalo mimo obrazovku a 51 běželo s NullRHI. Ze závěrečného ZIPu jsem znovu ověřil 64 souborů, nouzový start a celý týmový zápas na Radeonu včetně prodloužení.

## Jak zkoušky zopakovat

Po sestavení podle [návodu](../README.md#sestava-bez-editoru) nastav v kořeni klonu cestu k rozbalené hře. Vyber vždy jen jednu z výkonových zkoušek. Skripty vyžadují běžný režim Pythonu se zapnutými kontrolami.

```powershell
$balik = Resolve-Path '.\Artifacts\Predani-M\Windows'
$start = "$balik\EternalArena.exe"
$hra = "$balik\EternalArena\Binaries\Win64\EternalArena.exe"
python -B -m unittest discover -s Tools
python -B Tools/Test-Compatibility.py $start safe
python -B Tools/Test-Compatibility.py $start menu --api 12 --size 3840x2160
python -B Tools/Test-Compatibility.py $start probe --api 11
python -B Tools/Test-Compatibility.py $start probe --api 12
python -B Tools/Test-Presentation.py $start --api 12 --ffa --size 3840x1080
python -B Tools/Test-Options.py $start --profiles --short --width 1280 --height 720
python -B Tools/Test-Hitches.py $hra --fps 240 --trace off
```

Druhá grafika se zvolí jen pro zkušební proces. Nejprve ověř číslo adaptéru D3D11 v místním logu. Na zkoušeném PC měl Radeon číslo 1. Na jiném stroji může být pořadí odlišné. Skripty kontrolují i model karty, kterou Unreal skutečně zvolil.

```powershell
python -B Tools/Test-Compatibility.py $start probe --adapter 1
python -B Tools/Test-Presentation.py $start --api 11 --adapter 1 --eco --size 1280x720
python -B Tools/Test-Hitches.py $hra --rhi d3d11 --eco --adapter 1 --trace off
```

Další [regrese L](Priliv-signaly.md) lze opakovat i na M. Pro vykreslovaný test přílivu použij `--render --silent --quiet --teams`. U zbraní použij pouze režim `--mode small`, pokud má test zůstat tichý.

## Meze a kontrola před vydáním

Balíček je vývojová verze pro Windows x64, bez instalátoru a podpisu vydavatele. Kontrolní seznam umí odhalit neúplné rozbalení nebo odlišný obsah. Původ balíčku tím ověřit nelze. Neobsahuje instalátor běhových knihoven. Přímé importy EXE zahrnují mimo jiné `MSVCP140.dll`, `VCRUNTIME140.dll` a `VCRUNTIME140_1.dll`.

Před veřejným demem zbývá vyzkoušet čistý počítač bez vývojářských nástrojů, dostupnost běhových knihoven, fyzické monitory a škálování Windows, dvě zařízení na LAN a poslech. Zkoušky na jednom počítači se dvěma grafikami neurčují minimální hardwarové požadavky. Žádné veřejné vydání M neproběhlo.
