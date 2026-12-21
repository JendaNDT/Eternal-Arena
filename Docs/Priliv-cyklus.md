# Příliv 0.7 B • Voda v jímce

[Hraní a sestavení](../README.md) · [Pravidla návrhu](Priliv-dokonceni.md) · [Suchá reference](Priliv-sucho.md)

**Vyzkoušej si jeden cyklus.** Otevři `Windows\EternalArena.exe` a stiskni Enter. Předvolený týmový zápas na tomto PC má tři boty a režim **Cyklus**. Až po společném startu začíná běžet dvouminutový čas. Bez soupeře zůstane rozcvičení suché. Pro kontrolní zápas zvol **Sucho** vpravo nad kartou mapy. Při založení na LAN vybírá hostitel. Připojený hráč vždy přebírá jeho nastavení.

### Kam běžet

Od turbíny vede západní výjezd R1 na severní straně jímky a východní R2 na jižní. Vlevo nahoře je fáze, čas do změny a hladina nad dnem. V jímce je navíc šipka s názvem výjezdu a místní hloubkou. Žlutobílé značky lemují obě rampy. Šipka udává směr k ústí nebo mezibodu, nezaručuje průchod mezi každou dvojicí překážek. Ve větší hloubce se objeví blesk a ztráta zdraví. Při výstraze hraje dvojtón a před vzestupem krátký signál.

| Hodiny prvního kola | Aktivní kroky modulo 7 200 | Co se děje na dně |
|---|---:|---|
| 10:00 | 0–3299 | Odliv. Přístup ke všem 16 stanovištím. |
| 9:05 | 3300–3599 | Výstraha 5 s. Od 3480 jsou S13 a S14 zavřené. |
| 9:00 | 3600–4199 | Krok 3600 má 0 mm. Od dalšího přibývá 5 mm na krok. |
| 8:50 | 4200–6599 | Příliv, 3 m po dobu 40 s. Most a obvod jsou suché. |
| 8:10 | 6600–7199 | Klesání. Od 6960 přestane na dně ubírat proud. |
| 8:00 | 0 | Suché dno. Další cyklus začne okamžitě. |

## Jak hra rozhoduje

- [Data](../Design/Priliv.json) čte [FBasin](../Source/EternalArena/TideCycle.cpp) z balíčku přímo. [Kontrolní převod](../Tools/priliv.py) počítá stejné intervaly a obdélníky. Hra tak nepotřebuje přegenerovat uloženou scénu kvůli novému pravidlu. Soubor L_Priliv.umap zůstal bajtově stejný. Jediným novým materiálem je M_Tide. Připravuje se samostatně přes `-run=MakePriliv -WaterOnly` a je součástí zdrojů. Hladina, pěna a vyznačení úniků nemají kolizi.
- Objem je sjednocení X 18–54, Y 12–44 m s R1 (6–18, 16–22) a R2 (54–66, 34–40). Voda nezasahuje suchý obvod. Hloubka v mm vychází z polohy chodidel, tedy výšky středu kapsle minus polovina výšky a 0,4 cm. Vzorkuje se při každém podkroku pozemního pohybu. Kladná hloubka mění cílový běh z 8 na 5 m/s. Zůstává původní zrychlení, brzdění, skok, vzdušné řízení i odraz Pístem. Na svahu je vodorovná složka nižší.
- Na konci kroku po útocích, před sběrem přidá [server](../Source/EternalArena/Combat.cpp) živému hráči **nad** 1 200 mm dávku 10/60 života. Každých 60 jednotek odečte 1 HP i přes štít a brnění. Zbytek zůstává mezi ponořeními do konce života. Při souvislém pobytu na dně je první hluboký krok 3841 a první úbytek života 3846. Při plné hladině nepřeruší běžný skok expozici. Smrt použije společné skórování. Zásluha posledního soupeře platí do 240 kroků včetně podle [Classic](../Design/Classic.json), jinak je to vlastní smrt. Při změně týmu stará zásluha zaniká.
- Při výběru startu se ověřuje i výhled na 120 kroků. Po dobu kladné hladiny jsou skryté a nedostupné W5, B1, H4 a M3. Obnovy dobíhají dál. Generace se zvýší při dokončení obnovy. Samotné ponoření, vynoření a přidělení ji nemění. Znovu dostupný předmět může získat jediný hráč.
- Formát UDP `0x45410701` ověřuje verzi protokolu a shodu dat mapy i Classic. Značka CRC slouží ke kontrole kompatibility. Starší sestavu nelze připojit. Přehled přenáší vedle profilu, kola a života také počet dokončených aktivních kroků, poslední proudový zásah a zbytek dávky místního hráče. Zbývající vstupy se po potvrzení přehrávají od dalšího kroku. Autorita zdraví, skóre a sběru zůstává serveru.
- Hodiny běží pouze v zápase a prodloužení. Pauza, návratový odpočet a výsledky drží poslední čas. Nové kolo jej vynuluje. Siréna rozlišuje relaci, kolo a cyklus. Zpětná korekce znovu výstrahu nespustí.

## Protokol ověření

Windows x64, UE 5.9.0, Development. Sestavení editoru a hry z prázdné pracovní složky naplněné pouze obsahem indexu Git. Nasazený balíček byl otestován zvlášť. Všechny síťové procesy běžely přes 127.0.0.1 na jednom PC. Klientské vstupy byly automatizované. Zápasy běžely v reálném čase. Cílené testy jednotlivých kroků, konců kol a kapacit jsou samostatné simulace.

### Cyklus se samostatnými klienty

Dvanáct běhů [Test-Tide.py](../Tools/Test-Tide.py) v balíčku. Každý měl vlastní serverový proces a 2, 4 nebo 8 samostatných klientů. Počítají se potvrzené stavy jednotlivých klientů včetně pozdních připojení. Uvedená odezva je medián RTT prvního klienta mezi kroky 200 a 7199.

| Hra | Klienti | Stavy přímo | RTT ms | Stavy se ztrátou | RTT ms |
|---|---:|---:|---:|---:|---:|
| Každý proti všem | 2 | 15 155 | 9,2 | 14 350 | 105,2 |
| Týmy | 2 | 14 699 | 16,7 | 14 763 | 105,0 |
| Každý proti všem | 4 | 29 400 | 8,3 | 28 697 | 105,9 |
| Týmy | 4 | 29 400 | 16,7 | 28 696 | 105,6 |
| Každý proti všem | 8 | 58 596 | 16,7 | 55 754 | 105,7 |
| Týmy | 8 | 57 510 | 8,3 | 57 020 | 105,2 |

**404 040 přijatých stavů, 0 rozdílů v kontrolovaných polích.** Klíčem je dvojice síťový krok a místo. Porovnává se kolo, aktivní čas, život, poloha v mm, rychlost v cm/s, voda a hloubka, HP, brnění, dávka, poslední proud, maska stanovišť, B1 a týmové body. Společný kontrolní součet pokrývá všechny generace, obnovy a výsledky hráčů. Python navíc nezávisle kontroluje výšku a hloubku sledované trasy. Přesná shoda se vztahuje ke stejnému potvrzenému kroku. Poloha při předpovědi může být před serverem.

- Do kroku 7350 uplynulo u prvního klienta 122,47–122,50 s bez pauzy a 129,44–129,50 s s pauzou. U varianty se ztrátami byl vložen základ 40 ms v každém směru. Z 643 610 datagramů ubylo 6 439 (1,0005 %), přibylo 5 844 kopií a 9 007 dostalo další zpoždění kvůli přehození pořadí. Průměrná doba v prostředníku v jednotlivých bězích byla 45,15–46,43 ms na směr.
- Ve dvojici FFA přímo byl na každou fázi připojen postupně třetí klient. První přijaté kroky byly 692, 3415, 3774, 4703 a 6776. V týmech se ztrátami to bylo 699, 3423, 3778, 4710 a 6781. Samostatně byl ověřen odchod a návrat stejné identity v kroku pauzy 3478 pro týmy a 3483 pro FFA. Hodiny se při čekání a odpočtu nepohnuly. Každé spojení přítomné při výstraze zaznamenalo jeden začátek sirény. Devátý hráč byl v plné aréně odmítnut. Zkoušelo se také odmítnutí značky předchozího protokolu a odlišné verze dat pomocí upraveného testovacího hlášení nového klienta.
- [Řízená trasa](../Source/EternalArena/TideTrial.cpp) staví prvního hráče na výchozí místa pouze na místním zkušebním serveru. Po zemi běží stejnými záměry jako hráč. Na rovině dosáhl 8 m/s a ve vodě 5 m/s. Pro kroky 245–306 a 4055–4116 vyšel 95. percentil délky korekce po přehrání 0,000 cm v obou úsecích. Ve stoji od 30 kroků po uvolnění vyšlo maximum odchylky 0,000 cm. Měření je v přesnosti výpisu. Přemístění mezi úseky a úmrtí nejsou v těchto oknech.
- Ve 3840 měl hráč 100 HP, v 3846 ztratil první bod a ve 3960 měl 80 HP, stále 75 brnění. Obě rampy prošel z hloubky až na suchý obvod. Po dalším ponoření došlo v kroku 5146 k jedinému vyřazení a následnému suchému návratu. Výpočet času smrti používá zbytek dávky a zdraví po útěcích. B1 sebraný v 3240 se v 5040 skrytě obnovil. V 7200 dostal brnění jediný ze dvou zájemců.
- U osmi hráčů ověřil také [Test-Classic.py](../Tools/Test-Classic.py) vnitřní kapacitu 16 pozic, 128 projektilů a 16 zón. Maximální rozměry zpráv v B včetně aplikační hlavičky jsou 144 B pro vstup, 1 160 B pro přehled, 1 028 B pro svět, 1 156 B pro stránku událostí a 32 B pro odmítnutí. Plná stránka událostí je z kapacitního testu. Největší velikosti zachycené prostředníkem v osmiklientovém Classic byly po řadě 144, 1 160, 1 028, 316 a 32 B. Strop 1 200 B zůstal dodržen. V protokolech cyklu nebylo hlášeno přetečení fronty efektů ani chyba odeslání.

### Hra s boty a regrese

- [Osm běhů s boty](../Tools/Test-Bots.py) po 141 s cílové délky sondy. Oba režimy přímo i se ztrátami, vždy jeden klient a tři boti nebo čtyři klienti a čtyři boti. Ve větší skupině se jeden klient odpojil a vrátil. Ve všech bězích byla doložena hladina 3 m v 4200 a nulová v 7200. Souhlasilo 2 892 porovnaných tabulek. Průměry RTT se pohybovaly mezi 12,96 a 14,97 ms přímo a 104,88 až 105,37 ms se ztrátami. Z 318 020 datagramů prostředník vynechal 3 181. Kontrola uváznutí v oknech 6 a 12 s neoznačila žádného bota. V B boti ignorují potopené cíle, pokročilé plánování úniku teprve přijde.
- 31 testů v Pythonu. V [TideChecks.cpp](../Source/EternalArena/TideChecks.cpp) prošlo v editorové i zabalené hře 152 361 vyhodnocení podmínek včetně 1 800 voleb startu. Počet zahrnuje opakované kontroly každého kroku. Hloubky na rampách zahrnuly 0, 1, 1199, 1200 a 1201 mm. Ověřen odchod útočníka, změna týmu, poslední rána, zásluha po 239, 240 a 241 krocích, pauza, propad času pro návrat, oba druhy prodloužení a nové kolo. Skrytá obnova se souběhem proběhla i pro W5, H4 a M3.
- Hráč po sebrání Pístu na W1 začal zkoušku odrazu na (31, 38, 0) při plné hladině. Po 65 krocích skončil na X 31 m, Y 48,021 m a Z 4 m s 91 HP a šesti náložemi. Vyzkoušeno i 8 a 9 HP, nedostatek munice, sklon 54°, zeď a nízký strop. Dvě sekundy opakovaných běžných skoků v plné hloubce odečetly 20 HP.
- [Suchá reference](Priliv-sucho.md) v balíčku prošla ve 30 jízdách, 9 752 krocích a 313 opravách. Maximální rozdíl proti A byl 0 mm. Souhlasilo 1 708 kroků z šesti začátků zápasů, 17 dvojic pohledů s kontrolou kolizních hloubek a výhledy z 29 pozic W3.
- Suchý trénink prošel 1 033 kontrolami a testem vstupů. Při řízených 60, 120 a 240 Hz vyšel skok 5,60 m, vrchol 1,225 m a let Pístem na W3 1,0833 s. Skutečné vykreslování tréninku mimo obrazovku v 1920 × 1080 dosáhlo při odpovídajících limitech 60,00 / 120,00 / 239,99 FPS. Z tohoto měření nelze vyvozovat výkon plného zápasu.
- Editor Play včetně 40 kontrol klávesnice a BotLayers uspěl. Suchý arzenál prošel 35 scénáři s 16 obnovami přímo i při ztrátách, dále samostatným sběrem a běžnými vstupy. Classic prošel se čtyřmi klienty přímo a osmi při zhoršeném spojení.
- Z hlavního EXE proběhlo 55 týmových kontrol a průchod nabídkou ve 1920 × 1080 a 960 × 540. Ověřen vstup myší i klávesnicí, týmový Cyklus, příchod a návrat druhého okna ve Full HD, odchod, nové FFA se Suchem a trénink. Na snímcích z obou rozlišení bylo zkontrolováno varování, voda, únik po R1 i R2 a pohled z mostu. Vykreslený klient zaznamenal aktivní zvukový výstup a vypnuté kolize vodní vrstvy.

## Jak výsledky zopakovat

Po [sestavení](../README.md) otevři PowerShell v kořeni projektu. Proměnnou `$out` nastav na složku obsahující adresář Windows. Pro místní balíček vedle klonu použij následující příkazy. Skripty vytvářejí vlastní adresáře v ignorované složce Generated. Používají Python 3 bez volby -O. Přepínače scénáře vyžadují vývojovou sestavu, automatický režim a místní testovací proces. Běžný připojený hráč nedokáže posouvat hladinu nebo postavy.

```powershell
$out = (Resolve-Path '..\Hratelne-0.7-B').Path
$game = "$out\Windows\EternalArena\Binaries\Win64\EternalArena.exe"
python -B -m unittest discover -s Tools
python -B Tools/Test-Tide.py $game --checks
python -B Tools/Test-Tide.py $game --late --render
python -B Tools/Test-Tide.py $game --teams --late --render --small --impaired
python -B Tools/Test-Tide.py $game --pause --impaired
python -B Tools/Test-Tide.py $game --pause --teams
foreach ($mode in 'FFA','TDM') {
    foreach ($link in 'direct','impaired') {
        $flags = @()
        if ($mode -eq 'TDM') { $flags += '--teams' }
        if ($link -eq 'impaired') { $flags += '--impaired' }
        foreach ($n in 4,8) {
            python -B Tools/Test-Tide.py $game --clients $n @flags
            if ($LASTEXITCODE) { throw 'Tide' }
        }
        python -B Tools/Test-Bots.py $game --cycle --seconds 141 --clients 1 --bots 3 @flags
        if ($LASTEXITCODE) { throw 'Boti 1+3' }
        python -B Tools/Test-Bots.py $game --cycle --seconds 141 --clients 4 --bots 4 --rejoin @flags
        if ($LASTEXITCODE) { throw 'Boti 4+4' }
    }
}
```

První řádek výstupu síťové zkoušky je adresář protokolů. Stejné argumenty s přidaným `--read cesta` znovu porovnají uložené stavy bez spuštění hry. Počty přenesených a zahozených zpráv měří běžící prostředník. Čísla se mění s okamžikem připojení. Protokol rozlišuje řízené umístění hráče od pohybu vypočteného ze vstupů.

```powershell
python -B Tools/Test-Harbor.py "$out\Windows\EternalArena.exe" --pair
python -B Tools/Test-Harbor.py "$out\Windows\EternalArena.exe" --small
python -B Tools/Test-Dry.py $game ("Generated/Replay-" + [guid]::NewGuid()) --render
& ./Tools/Test-Priliv.ps1 -Game $game -Measure
python -B Tools/Test-Duel.py $game --render --split
python -B Tools/Test-Duel.py $game --impaired
python -B Tools/Test-Duel.py $game --normal
python -B Tools/Test-Duel.py $game --solo
python -B Tools/Test-Classic.py $game --players 4
python -B Tools/Test-Classic.py $game --players 8 --impaired
```

V editoru odpovídají kontrolám automatizační testy `EternalArena.Priliv.EditorPlay` a `EternalArena.Priliv.BotLayers`.

## Co zbývá ověřit s lidmi

Technické kontroly B prošly. **Lidská část přijetí B zůstává otevřená.** Nebyla dostupná dvojice lidí na dvou fyzických počítačích. Na důvěryhodné LAN založit Cyklus bez botů, připojit druhého hráče stejnou verzí, ztišit hru a při první výstraze nechat každého z jiné strany najít výjezd. Po výměně stran zopakovat. Zapsat, zda oba bez nápovědy rozeznali výstrahu, správnou rampu a směr, a čas do opuštění hluboké zóny. Při záměně upravit směrové značky. Se zvukem ještě porovnat slyšitelnost sirény a střelby. Fyzická LAN, poslech lidmi a vyvážení se z těchto automatických běhů nedají potvrdit. Pro srovnání lze bez výměny sestavy zvolit Sucho.
