# Příliv 0.7 L • Orientace a signály pro demo

**Nejkratší zkouška bez zvuku.** Rozbal celý ZIP, ve složce `Windows` spusť **Tise.cmd** a stiskni **Enter**. Hraješ se třemi boty ve dvojicích. Kruh značí Vlnu, trojúhelník Žár. Přes **Tab** zobrazíš pořadí, **Esc** otevře nabídku. Pro běžný start se zvukem slouží **EternalArena.exe**.

## Co sledovat v prvním kole

- **Na startu** se poslední tři sekundy odpočítávají v kruhu nad středem obrazu. Vedle vidíš svůj tým nebo údaj, že hraješ sám za sebe, a bodový cíl. V šetrném režimu se kruh mění po celých sekundách. Po startu zůstává mířidlo volné a vidíš zbývající ochranu v čase a metrech.
- **Za hry** rostou od hodin dvě linky podle podílu bodů na cíli. V týmech patří Vlně a Žáru. Při hře každý proti každému porovnáváš svoje body s nejvýše bodujícím soupeřem. Tvoje místo určuje počet aktivních hráčů, kteří mají více bodů. Hráči se stejnými body sdílejí místo, například 1., 2., 2., 4. Sloupce s úmrtími a čísla hráčů dál řadí řádky uvnitř shody.
- **Vlevo** ukazuje bílá ryska polohu v cyklu vody. Délky úseků odpovídají 55, 5, 10, 40 a 10 sekundám. Pod tím vidíš skutečnou výšku hladiny. Po výstraze zbývá pět sekund do začátku stoupání. V jímce najdi **R1 na západě** nebo **R2 na východě**. Z horního okraje vidíš číslo i při plném přílivu, pod hladinou tě vedou nápisy na stěnách, jantarová světla a šipky.
- **Nad jímkou** najdeš nájezdy na most podle označení R3 a R4 přímo na jejich povrchu. Strojní věže mají čísla 01 a 02 a znak tří vln. Poznáš je i při přiběhnutí z opačné strany.
- **Po vyřazení** odměřuje kruh čas do automatického návratu. Při přerušení zápasu se změní na symbol pauzy. Ve výsledcích se vedle celkového vítěze objeví i vlastní výsledek, počet fragů a úmrtí.

**Prohlídka** v souboru `Prohlidka.cmd` trvá 63 sekund. Od 12. do 33. sekundy ukáže postupně vstup R1, pohled po rampě, ponor, vstup R2, vysokou vodu, R3 a R4. Hladina je při prohlídce řízená pro jednotlivé záběry. V zápase běží podle serveru.

## Co se ozve při zapnutém zvuku

Nových jedenáct signálů tvoří tři odezvy nabídky, krátký úder pro poslední tři sekundy, otevření startu, pokračování, prodloužení a čtyři zakončení (výhra, shoda, prohra, nedohraný zápas). Při posouvání hodnot se zvuk opakuje nejdřív za 78 ms. Nastavení **Souboj a pohyb** řídí hlasitost těchto zvuků. **Výstrahy** zůstávají samostatné. Při siréně některé méně důležité hlasy na okamžik ustoupí. Zásah má stále přednost.

[Změny stavů](../Source/EternalArena/MatchSignals.h) vyhodnocuje klient mezi dvěma po sobě přijatými stavy téže relace. První snímek při připojení nepřehrává začátek už rozběhnutého kola. Propásnuté sekundy se hromadně nedohrávají. Rozhodnutí o vítězi přebírá klient ze serveru. Závěrečná znělka i [výsledková tabulka](../Source/EternalArena/Instruments.cpp) využívají stejnou funkci pro osobní výsledek.

[Zvukový mix](../Source/EternalArena/PlantAudio.cpp) používá 48 kHz, šest podkladových hlasů a 26 jednorázových. Čtyři místa v této skupině zůstávají vyhrazena výstrahám a zásahům. Nové tóny vznikají výpočtem při přípravě banky. [Značení](../Source/EternalArena/Pilotage.h) se skládá do stávajících vizuálních sítí. [Kamery pro porovnání](../Source/EternalArena/CurrentStudy.cpp) zachovávají původní čísla 01–47 a přidávají 48–52. Oproti [0.7 K](Priliv-nabidka.md) zůstávají beze změny `Content`, `Design`, kolize, výzbroj, ovládání, rozhodování botů a formát síťových zpráv. Pro LAN používej na všech strojích stejnou sestavu.

## Ověření Windows

UE 5.9, Win64 Development, sestavení z čistého místního klonu revize `7c6c86debbd5cc5eee38afdd1ef637c2e8dc668c`. Prošel překlad editorového modulu, překlad hry, zpracování obsahu a sestavení přenosné hry. Testy níže používají kopii znovu rozbalenou ze ZIP. Všechny zkušební herní procesy běžely s vypnutým zvukem. Verze L zůstává místní.

| Kontrola | Výsledek |
| --- | --- |
| [Obsah](../Tools/Test-Handoff.py) | 125 verzovaných vstupů, 14 povinných souborů v balíčku UE, 60 souborů pro Windows. Dva shodné soupisy před zabalením a po rozbalení včetně SHA-256. |
| Velikost | 624 489 602 B po rozbalení a 322 621 151 B v ZIP. SHA-256 archivu je `e82a42990d7e8e4c87bd6647d6a05f2632d0a878ef85ad711ae13c6886adf296`. |
| Samostatné kontroly | 44 testů v Pythonu pro geometrii, pohyb, boty, vodu, vyvážení, suché reference a vyhodnocení záseků. |
| [Pohyb a ovládání](../Tools/Test-Priliv.ps1) | 1 033 kontrol bez chyby včetně opakování při krocích 60, 120 a 240 Hz. Ověření vstupů přes ovladač hráče v UE prošlo s vypnutým zvukem. Tyto frekvence jsou řízené kroky simulace. |
| [Zvukové signály](../Source/EternalArena/PlantAudio.cpp) | 10 původních a 36 nových kontrol. Jedenáct různých průběhů. Vzorky lokálních signálů mají po sloučení do mona stejnou energii jako jeden kanál. Poměr amplitud pravá/levá pro zdroj vpravo 4,864 se po otočení stran zrcadlil. Se zakrytím klesla efektivní amplituda mono signálu na 42,9 %. |
| [Rezerva mixu](../Source/EternalArena/PlantAudio.cpp) | Při 22 souběžných hlasech střelby a 4 vyhrazených hlasech včetně sirény a potvrzení zásahu činila špička 29 206 z 32 767. Šest podkladových kanálů bylo přiděleno s nulovou hlasitostí. Zvlášť prošlo ztlumení celku, efektů i výstrah. Měření proběhlo v paměti před předáním zvukovému zařízení. |
| [Průchod nabídkou a výsledky](../Tools/Test-Presentation.py) | Čtyři zápasy v samostatných procesech. V obou rozlišeních 1 klient + 3 boti v týmech a 1 klient + 7 botů každý proti každému. Vždy tři impulsy, jeden start a jeden správný osobní výsledek. Z toho dvě prodloužení. 960 × 540 v šetrném režimu, 1 920 × 1 080 v běžném. |
| [Nastavení](../Tools/Test-Options.py) a [druhé okno](../Tools/Test-Harbor.py) | Převzetí původního profilu, neplatná data a bezpečný start v 1 280 × 720, další zkoušky v 960 × 540, 1 920 × 1 080 a 2 560 × 1 080. Dvojice oken v malém rozlišení i Full HD, v každé 121 kontrol týmů. |
| [Suchá reference](../Tools/Test-Dry.py) | Přehráno 30 běhů o 9 752 krocích, 313 oprav. Zbytková i opakovací odchylka 0 mm. Kontrola vložené geometrie a pohybu souhlasí s generátorem. |
| [Zbraně](../Tools/Test-Duel.py) a [vybavení](../Tools/Test-Gear.py) | Dva vykreslující klienti, 35 scénářů, 16 obnov, každý klient 101 jedinečných událostí. Průměrná odezva 105,8 ms při simulované ztrátě a zpoždění. Ve výstavní sekvenci 49 snímků při 960 × 540. |
| [Týmy s boty](../Tools/Test-Bots.py) | 4 klienti a 4 boti, 75 s, odmítnutí dalšího hráče, návrat původní identity. 47 startů bez náhradního umístění a bez zaznamenaného uváznutí. Průměrná odezva 104,92 ms, 698 uměle ztracených paketů z 69 836 a 632 duplikací. |
| [Voda](../Tools/Test-Tide.py) a [úniky](../Tools/Test-Escape.py) | 152 361 kontrol hranic cyklu a 1 515 únikových situací. Přímý týmový běh ve dvou procesech klientů s autoritativním serverem, 14 700 vzorků, 95. percentil oprav v měřených úsecích na suchu a ve vodě 0 cm. Snímky výstrahy, ponoru a obou úniků při nulové hlasitosti výstrah v šetrném režimu. |
| [Osm klientů](../Tools/Test-Classic.py) | 8 samostatných klientů, ověřené odmítnutí devátého, návrat, konce a opakování kol. Průměrná odezva 106,4 ms. Z 87 117 paketů 871 simulovaných ztrát, 788 duplikací. Největší přenesený datagram 1 160 B z limitu 1 200 B. Také 60 s s vykresleným klientem a sedmi boty, bez zaznamenaného uváznutí. |
| [Postavy](../Tools/Test-Crew.py) a prohlídka | 191 424 kontrol kloubů bez chyby a 37 širokoúhlých snímků postav. Dále 52 scén z pevných kamer v 1 920 × 1 080 a celý průchod prohlídkou za 65,91 s včetně spuštění a ukončení procesu. |
| Připojení během cyklu | Dva základní klienti FFA, 15 232 vzorků. Pět pozdních vstupů v aktivních krocích 596, 3 328, 3 690, 4 616 a 6 680. Ve výstraze proběhla jediná událost pozdního příchodu. Medián odezvy 105,0 ms při 505 simulovaných ztrátách z 50 375 paketů. |
| Přerušení při výstraze | 14 699 vzorků. Po odpojení zůstal aktivní krok 3 478 zachován po celou pauzu i odpočet návratu, server obnovil hráče se stejnou identitou. Původní klient vyhodnotil jednu výstrahu v kroku 3 300 a jeden závěrečný impuls v 3 570. |

Všechny čtyři krátké hry v nové zkoušce prošly [testovací cestou v menu](../Source/EternalArena/TeamChecks.cpp). Týmy začínají klávesou Enter v nabídce, každý proti každému postupem přes vlastní nastavení. Během odpočtu se pouze v tomto testu zkrátí čas regulérní hry na 12 sekund u týmů nebo 18 sekund u hry bez týmů a prodloužení na čtyři sekundy. Pravidla zásahů, přidělování bodů a výběr vítěze zůstávají na serveru. Zkouška nemění čas zápasů spuštěných běžným hráčem.

### Plynulost

[Samostatný test](../Tools/Test-Hitches.py) běžel přes Direct3D 11 na RTX 5080, 1 920 × 1 080, při 100 % rozlišení scény, bez synchronizace s displejem, s limitem 240 FPS. Vykreslování mimo obrazovku, sedm botů, jeden automatizovaný klient, 7 200 aktivních kroků včetně přílivu, odtoku a salvy 24 střel. Během tohoto měření už ostatní herní zkoušky neběžely. Srovnání používá dříve zaznamenanou [verzi K](Priliv-nabidka.md) za stejných nastavení.

| Sestava | FPS | 95 % snímků do | 99 % do | 99,9 % do | Nejdéle | Nad 12,5 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 0.7 K | 239,98 | 4,477 ms | 4,619 ms | 4,886 ms | 6,254 ms | 0 |
| 0.7 L | 239,98 | 4,511 ms | 4,659 ms | 4,908 ms | 6,087 ms | 0 |

V L bylo zpracováno 28 794 snímků za 119,986 s. Jediný běh při nastaveném limitu ukazuje podobnou plynulost. Z rozdílu maxim nelze vyvodit zrychlení. Při zapnutém zvukovém zařízení, jiné sestavě nebo delším hraní se výsledek může lišit.

Kontrola 82 protokolů finální verze potvrdila u každého procesu parametr `-NoSound` i vypnutí zvukového zařízení v enginu. Celkem 30 běhů vykreslovalo mimo obrazovku a 52 běželo bez obrazu (NullRHI). Výsledky NullRHI do měření FPS nevstupují.

### Co odhalil první průchod

V prvním modelu tabule zasahovala do žluté měrky vody, označení na boku rampy vypadávalo z úhlu pohledu a nad třemi metry hladiny chyběla čitelná značka. Pět doplňujících kamer a původní kamera na rampě umožnily srovnat několik poloh. Na menší obrazovce jsem zkrátil také popisek skóre soupeře.

První automatizovaný průchod nabídkou ověřoval vznik hostitele ve stejném snímku, v němž vložil Enter. Hra klávesu zpracuje až v následující části snímku. Kontrola proto nyní pokračuje po zpracování vstupu. Po spuštění vyžaduje současně místního hostitele, klienta, připojené boty a odpočet.

**Chyba při děleném prvenství.** Ve zkušebním zápase na revizi `d2fac7e` vedlo šest botů se dvěma body. Hráč s nulou byl osmý. Tabulka seřadila řádky správně, ale doprovodné hlášení a tón označovaly shodu i u tohoto hráče. Revize `7c6c86d` zkoumá příslušnost k vítězům dřív, než vybere signál dělené výhry. V týmech se při stejném skóre dál používá remíza. Přidal jsem dvě kontroly konkrétního případu i nezávislé vyhodnocení z pole vítězů, pozice klienta a rozdílu týmových bodů ve skriptu. V opravené sestavě se stejná situace zopakovala při 960 × 540. Maska vítězů 252 obsahovala šest botů a místní hráč v pozici 0 byl osmý. Tabulka ukázala sdílenou výhru, osobní panel prohru a klient zvolil odpovídající signál 53.

## Jak zkoušky zopakovat

Pro spouštění v PowerShellu je výchozí složkou kořen zdrojů. Cesta v prvním řádku míří na souběžně uloženou verzi L. Pro opakování na jiném místě ji uprav. `Test-Presentation.py` automaticky otevře samostatnou hru mimo obrazovku, založí místní zápas, uloží snímky v novém podadresáři `Generated` a skončí. Nepotřebuje existující profil, druhého člověka ani zapnutý zvuk.

```powershell
$balik = (Resolve-Path '..\Hratelne-0.7-L\Windows').Path
$hra = "$balik\EternalArena\Binaries\Win64\EternalArena.exe"
python -B Tools/Test-Presentation.py $hra
python -B Tools/Test-Presentation.py $hra --small
python -B Tools/Test-Presentation.py $hra --ffa
python -B Tools/Test-Presentation.py $hra --ffa --small
python -B -m unittest discover -s Tools
pwsh -NoProfile -File Tools/Test-Priliv.ps1 -Game $hra
python -B Tools/Test-Options.py "$balik\EternalArena.exe"
python -B Tools/Test-Options.py "$balik\EternalArena.exe" --width 1280 --height 720 --profiles --short
python -B Tools/Test-Harbor.py "$balik\EternalArena.exe" --pair
python -B Tools/Test-Dry.py $hra "Generated\sucho-$([guid]::NewGuid())"
python -B Tools/Test-Duel.py $hra --render --split --impaired
python -B Tools/Test-Gear.py $hra --mode small
python -B Tools/Test-Crew.py $hra
python -B Tools/Test-Crew.py $hra --mode wide
python -B Tools/Test-Escape.py $hra
python -B Tools/Test-Classic.py $hra --players 8 --impaired
python -B Tools/Test-Bots.py $hra --clients 4 --bots 4 --teams --cycle --impaired --rejoin --seconds 75
python -B Tools/Test-Bots.py $hra --bots 7 --clients 1 --cycle --seconds 60 --render --dry
python -B Tools/Test-Tide.py $hra --checks
python -B Tools/Test-Tide.py $hra --silent --render --quiet --teams
python -B Tools/Test-Tide.py $hra --impaired --late
python -B Tools/Test-Tide.py $hra --pause
python -B Tools/Test-Hitches.py $hra --fps 240 --trace off
```

Výkonnost měř samostatně. Při kontrole arzenálu ponech `--mode small`, při vykreslované vodě `--silent`. Pro přímé srovnání kamer lze přidat `-ArenaPhoto=7 -NoSound -RenderOffscreen -unattended -ForceRes -windowed -ResX=1920 -ResY=1080` a zvolit novou prázdnou složku pro `-UserDir`. Snímky pak budou v `Saved/Study` pod ní.

## Co musí posoudit hráči

Před veřejným demem zbývá zkusit na sluchátkách i reproduktorech poměr hlasitosti výstrah, znělek a běžícího boje. Zkoušky pracovaly s výpočtem vzorků v paměti bez zvukového zařízení. Nezahrnují fyzický výstup, akustiku ani subjektivní poslech. Čitelnost označení je zatím prověřena na snímcích a při automatickém pohybu. Užitečná lidská zkouška je zkusit při první siréně vyběhnout z jímky bez nápovědy a se ztlumeným zvukem. Na skutečné LAN mezi dvěma PC zbývá zkontrolovat spojení, různé displeje a ovladače. Všechny zdejší síťové běhy používaly jeden počítač a místní adresy.
