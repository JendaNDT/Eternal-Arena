# Příliv 0.7 H · Posádka elektrárny

## Vyzkoušení ve Windows

- **Postavy.cmd** spustí tichou 36sekundovou prohlídku. Esc ji ukončí dřív. Hra vykresluje postavy a výstroj přímo v mapě L_Priliv. Pozice, události a střihy mezi pohledy jsou připravené. Tato prohlídka nemá síťové spojení.
- **Tise.cmd** otevře plnou nabídku hry s vypnutým zvukem jen pro tento běh. **EternalArena.exe** spustí běžnou ozvučenou hru. Změny hlasitosti Windows nejsou potřeba.
- V nabídce vyber **Týmový souboj**, tři boty a **Cyklus**. Potvrď **Spustit zápas**. Zkus sledovat postavy přes hranu z jímky na R1, na mostě i za krytem. V režimu každý proti každému mají protivníci červenou výstroj. Ovládání a připojení popisuje [návod](../README.md).
- Pro porovnání původní výstroje ze stejné kamery lze v adresáři Windows zadat `./EternalArena.exe -CrewWalk -LegacyCrew -NoSound`. Přepínač `-LegacyCrew` funguje také v zápase, ponechá aktuální server, mapu, zbraně a ověření viditelnosti značek.

| Čas ukázky | Co sledovat |
|---|---|
| 0–6 s | Modrý kruh s bodem a vodorovnou linkou u Vlny. Žár má oranžový trojúhelník a šikmý pás. Otočení ukazuje průzor, boční znak a zádovou výstroj. |
| 6–12 s | Běh v červené výstroji a úhyb do strany při sledování cíle. Trup a chodidla mohou mířit různými směry. |
| 12–18 s | Skok, přitažení nohou a dopad. Následuje delší odraz Pístem. |
| 18–27 s | Stoupání po R1, přechod na most po R3 a výběh přes hladinu u R1. |
| 27–33 s | Pohyb rukou při sběru, výměna za Hřeben a Vřeteno, zpětný ráz, zásah a vyřazení. |
| 33–36 s | Nový život se světlými oblouky ochrany a jejich zmizení. |

## Jak animace vzniká

[Oblek](../Source/EternalArena/CrewSuit.h) je složený z pevných dílů, manžet, spojů a těsnění. Má jednu [kostru](../Source/EternalArena/CrewRig.h) se 14 transformacemi včetně zbraně. [Řešič](../Source/EternalArena/AvatarMotion.cpp) pracuje v C++ s lokálním stavem pro každý zobrazený život. Jde o procedurální kloubovou animaci bez importovaných pohybových klipů, měkké deformace či simulace látky. Nevyžaduje externí modely ani nástroje při spuštění.

1. Pozici určuje dosavadní simulace. [Klient](../Source/EternalArena/Duel.cpp) mezi dvěma stavy stejného života vzorkuje i rychlost a kontakt se zemí. Stejná data se převádějí na postoj člověka i bota. Vstupy, rozhodování botů a server se o klouby neopírají.
2. [Póza](../Source/EternalArena/AvatarMotion.h) rozlišuje rychlost vpřed, stranou a svisle. Krok se řídí skutečně uraženou vzdáleností. Klidový dech, náklon, běh vzad, otočka, let, dopad a stažení po zásahu se skládají s pohybem rukou. Při opření chodidla se jeho bod drží ve světě. Sklon a výškový rozdíl před a za hráčem určují náklon boty a potřebné snížení pánve.
3. [Třetí osoba](../Source/EternalArena/CrewView.cpp) řeší polohu loktů mezi rameny a stejnými úchopy všech čtyř zbraní jako [vlastní rukávy](../Source/EternalArena/DuelView.cpp). Vlastní pohled používá předpovězený pohyb. Síťová oprava nepřidává nový impulz pro stejný život, vstup a režim. Model přijímá události, nerozhoduje o zásahu. Šetrný obraz utlumí pohyb v ruce a záblesky.
4. Odlišné barvy doplňuje tvar a umístění znaku. Klient kreslí značku nad živým hráčem jen při současném volném pohledu na tělo, výšku průzoru i značku. Ochrana čte skutečný stav. Po vyřazení následuje krátký pohyb k zemi a skrytí. Nový život začíná s čistou pózou.

## Kontroly v sestavě Win64 Development

UE 5.9, Příliv. Místní procesy na jediném PC, síť přes 127.0.0.1. Testy H běžely s `-NoSound`, obrazové testy mimo obrazovku. Při testech se neměnila uživatelská hlasitost.

| Zkouška | Výsledek |
|---|---|
| [Klouby a rampa](../Source/EternalArena/CrewChecks.cpp) | 191 424 podmínek bez chyby. R1–R4 oběma směry při 60, 120 a 240 Hz, celkem 24 průchodů. Simulace běží na 60 Hz. Vyšší frekvence jsou řízené mezivzorky klienta. |
| Hráč a bot | 5 614 dvojic póz při shodných vstupech. Porovnání polohy, rychlosti, kontaktu a všech 14 transformací. Uspěl také test `EternalArena.Priliv.BotLayers` v editorovém procesu bez vykreslení. |
| Kontakt | 1 702 dvojic po sobě jdoucích opřených vzorků na sklonu. Největší posun opěrného bodu i odchylka od roviny rampy 0,0000 cm v přesnosti výpisu. Měří se bod pod kotníkem během opory, ne každý vrchol podrážky při švihu. |
| Úchopy a přechody | Všechny čtyři zbraně, sklony −85° až +85° po 5°, tři rychlosti. Chyba napojení zápěstí 0,000000 cm v přesnosti výpisu. Kontrola odrazu, dopadu, zániku a návratu. |
| Krytí | Přes T a K1–K16 se skrylo 17 ze 17 značek. V kontrolním volném směru zůstala značka viditelná. |
| Obraz | 37 momentů pro každý ze čtyř formátů 960 × 540 se šetrným obrazem, 1280 × 720, 1920 × 1080 a 1680 × 720. Dalších 37 ve starém provedení 1280 × 720. Uložení, rozměry a stavy se kontrolují automaticky, vybrané záběry také pohledem. |
| Pohyb a ovládání | 32 testů podkladů, 1 033 kontrol pohybu, vstupní test bez chyby. Suchý záznam A pokryl 30 běhů, 9 752 kroků a 313 oprav, výsledná odchylka 0 mm. |
| Voda a úniky | 152 361 kontrol cyklu, 1 515 únikových situací a 80 dopadů u náběhů na most bez selhání. |
| Zbraně | 49 záběrů G při 960 × 540, 65 jedinečných událostí a 17 výstřelů včetně vlastního odrazu. Obě síťové zkoušky prošly 35 scénáři a 16 obnovami. |
| Nabídka | 55 kontrol týmových pravidel, šest obrazovek včetně připojení a návratu druhého klienta. Založení týmové hry a po návratu hry každý proti každému. |

V prvním průchodu se při běhu prodlužoval bérec až na 1,187násobek. Po omezení dosahu se u zlomu rampy lišil trup mezi frekvencemi o 1,97 cm. Výsledné řešení vzorkuje přední i zadní část kroku a snižuje pánev. Nejvyšší měřítko bérce je 1,000 a odchylka trupu ve společných časových bodech 0,1143 cm. Limity zůstaly 1,001 a 1 cm.

### Síť a výkon

- Dva klienti a samostatný server, přímá zkouška bez obrazu s průměrným RTT 15,4 ms a vykreslená zkouška s přidaným zpožděním s průměrným RTT 104,9 ms. Při zhoršení spojení vypadlo 358 z 35 775 datagramů. Oba klienti v obou bězích zpracovali shodných 101 uspořádaných událostí bez duplicit. Při zhoršení měl první klient 28 lokálních impulzů a 27 serverem potvrzených výstřelů. Lokální předpověď může předběhnout server, poškození potvrzuje výhradně server.
- Každý proti každému, osm klientů bez vykreslení, připojení devátého odmítnuto. Při průměrném RTT 105,0 ms vypadlo 863 z 86 233 datagramů, 780 bylo zdvojeno a 1 207 dodatečně zpožděno. Největší paket měl 1 160 B.
- Vykreslený týmový běh ve Full HD s jedním automatickým klientem a sedmi boty po 81 s aktivní hry. Shoda 82 z 82 porovnaných tabulek, 43 týmových startů, žádný náhradní, žádné zjištěné uvíznutí. Průměrné RTT 12,1 ms.
- Týmový běh bez obrazu se čtyřmi klienty a čtyřmi boty. Ztráta 590 z 58 926 paketů, průměrné RTT 104,29 ms. Devátý zájemce odmítnut, návrat klienta se stejnou identitou a zachovaným skóre, 277 shodných tabulek napříč spojeními. Žádné zjištěné uvíznutí.
- Výpadek při výstraze, pauza na aktivním kroku 3 483, obnovení týmové hry a dokončení cyklu. Dva automatizovaní klienti bez vykreslení, 14 341 ověřených snímků síťového stavu, 491 ztracených paketů z 49 084. Medián RTT 105,7 ms. V měřených intervalech před vodou a ve vodě byla p95 odchylka 0,0 cm.

### Rychlost vykreslování s omezením zátěže

Jeden vykreslený klient, sedm botů, každý proti každému, skutečný Cyklus, 1920 × 1080 mimo obrazovku, RTX 5080, D3D12, limit 60 FPS, bez zvuku. Měření prvních 7 200 aktivních kroků kola trvalo dvě minuty. Zahrnuje zastropování i případný souběh s jinou zátěží. Samostatné čítače vláken a GPU se nesčítají.

| Veličina v ms | Vzorky | Průměr | 95. percentil | 99. percentil |
|---|---:|---:|---:|---:|
| Celý snímek | 7 199 | 16,667 | 16,785 | 16,877 |
| Snímek při vodě nad dnem | 3 599 | 16,667 | 16,794 | 16,888 |
| Herní vlákno | 7 199 | 1,420 | 2,235 | 4,988 |
| Vykreslovací vlákno | 7 199 | 2,440 | 2,913 | 3,218 |
| GPU | 7 199 | 1,258 | 1,444 | 1,615 |

Průměr odpovídá 60,00 FPS při zvoleném limitu. Klient v průběhu 135 s aktivní hry porovnal 136 tabulek se serverem bez rozdílu. Tento běh neurčuje maximální FPS ani dosažení výkonnostního cíle pro konečnou přejímku arény.

### Zopakování

Spusť v PowerShellu 7 z kořene projektu se sestavou vedle něj. Celou sadu prováděj postupně. Cesty k časovaným snímkům a logům nástroje vypisují pod `Generated`. Pro tichý test používej přesně tyto volby. Testy zvukového mixu a zvukové prohlídky mají jiný účel a zvuk zapínají.

```powershell
$win = (Resolve-Path '..\Hratelne-0.7-H\Windows').Path
$game = Join-Path $win 'EternalArena\Binaries\Win64\EternalArena.exe'
$start = Join-Path $win 'EternalArena.exe'
python -B -m unittest discover -s Tools
pwsh -NoProfile -File Tools/Test-Priliv.ps1 -Game $game
python -B Tools/Test-Crew.py $game
foreach ($mode in 'hd','narrow','wide','middle','legacy') {
    python -B Tools/Test-Crew.py $start --mode $mode
}
python -B Tools/Test-Dry.py $game ("Generated/dry-h-" + [guid]::NewGuid().ToString('N'))
python -B Tools/Test-Escape.py $game
python -B Tools/Test-Tide.py $game --checks
python -B Tools/Test-Gear.py $game --mode small
python -B Tools/Test-Harbor.py $start --pair --small
python -B Tools/Test-Duel.py $game
python -B Tools/Test-Duel.py $game --render --split --impaired
python -B Tools/Test-Classic.py $game --players 8 --impaired
python -B Tools/Test-Bots.py $game --teams --clients 1 --bots 7 --cycle --render --seconds 81
python -B Tools/Test-Bots.py $game --clients 4 --bots 4 --cycle --impaired --rejoin --seconds 65 --teams
python -B Tools/Test-Tide.py $game --teams --impaired --pause
python -B Tools/Test-Bots.py $game --clients 1 --bots 7 --cycle --render --profile --profile-cap 60 --seconds 135
```

U lokální složky se snímky lze otevřít dvojice 20/21 a 22/23. Porovnávají staré a nové zobrazení ve stejném programu H. Obrázky 24 až 26 pocházejí ze síťových zkoušek. Přehlídka a její kontrolní nástroj jsou [v projektu](../Tools/Test-Crew.py).

### Co zůstává k ověření lidmi

Při prvním spuštění s Windows PowerShellem systém nepovolil soubor PS1. Stejná zkouška uspěla přímo a následně i přes skript v PowerShellu 7 s původním nastavením systému. Editor před načtením hry dvakrát zapsal `Condition failed`, stejně jako [u dřívější kontroly lokalizace](Classic.md). Test BotLayers uspěl v obou bězích. Při kontrolním spuštění s `-NoSaveConfig -culture=en-US` se hlášení neobjevila.

Automatizace nehodnotí přirozenost gesta, každý úhel průniku pevných dílů, čitelnost na konkrétním displeji ani pohodlí při delším hraní. Stojí za to zkusit obě družstva na dvou strojích, s šetrným obrazem i bez něj. Ověřit rozlišení znaku v pohybu, úchop při prudkém otočení proti zdi a došlap po odrazu na hranu R3. Poslechový test H neproběhl. Dřívější [měření zvuku](Priliv-poslech.md) a [zkoušky zbraní](Priliv-zbrane.md) se týkají předchozích verzí.
