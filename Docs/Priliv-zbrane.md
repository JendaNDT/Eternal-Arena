# Příliv 0.7 G · Arzenál v Bílém proudu

## Co spustit

V balíčku Windows otevři **Zbrane.cmd**. Za 35 sekund projdeš střelbu, odraz, ponor a stojany. Esc prohlídku ukončí. Prohlídka používá mapu L_Priliv, běžné zbraně, kolize, účinky střel, modely a zvuk ve hře. Stříhá mezi připravenými pozicemi a mění vybavení i čas jímky. Vzniká pouze v samostatné místní instanci bez spojení s hostitelem. V zápase se tento vstup nepoužívá.

Pro vlastní zkoušku otevři **EternalArena.exe**, ponech **Cyklus** a stiskni **Spustit zápas**. S nulou botů můžeš v rozcvičení střílet bez soupeře. Pro vodu a živé cíle přidej boty. Devět skokových startů zůstává v samostatném suchém tréninku. **Poslech.cmd** provede původní trasou F. **Prohlidka.cmd** ukáže elektrárnu.

- **1–4**, česká horní řada i numerický blok, případně **Q** a kolečko vybírají z vlastněných zbraní. A je levé tlačítko s možností držení, B pravé na jednotlivý stisk. **H / F1** zobrazí pomoc.
- **Esc → Šetrný obraz** utlumí pohyb rukou, odstraní záblesky ústí a ponechá směry palby, obrys pole, tvar odměny a značky. Hlasitost výstrah řídí sirénu a nebezpečí. Hlasitost výstřelů se tím nemění.
- Pro síť použij na všech PC **stejnou verzi G**. Postup založení a připojení je v [návodu](../README.md). F se liší formátem událostí.

## Co sledovat

Časy jsou od začátku řízené trasy. Ve WAV je před ní zhruba 0,7 s na ustálení mixu.

| Čas | Co uvidíš | Co uslyšíš |
|---|---|---|
| 0–4 s | Spona, spojené čelisti a roztočený prstenec. B se odráží od žebrované stěny. | Krátké cvaknutí, rozběh kotouče a samostatné cinknutí v místě odrazu. |
| 4–8 s | Píst, válec s ventilem, krátké jádro výbuchu, dvě čela vlny před střelcem. | Nízký náraz a dozvuk exploze, u B únik vzduchu. |
| 8–12 s | Hřeben, tři posuvné zámky. A má devět paprsků, B tři samostatné hroty. | Jeden krátký akord, druhý režim má tři náběhy a jednotlivé dopady. |
| 12–16 s | Vřeteno, indukční cívka. A nechá 0,35 s tenkou stopu. U B vnější obrys hlídá dosah, vnitřní oblouky ukazují zbývající čas. | Vysoký tón A, stoupavý zvuk šipky a ukotvení pole. |
| 16–21 s | Píst při míření dolů, dvojitá ryska u zaměřovače a impuls u chodidel. Střih do vody u R1. | Hluboký impuls, potom tlumená palba a čisté potvrzení zásahu. |
| 21–35 s | W1, W4, W3, B2, H1, M1, B1. U B1 sleduj odběr, prázdný kruh, poslední sekundu, obnovu a ponoření. | Krátký signál sebrání a poté upozornění na obnovu. Samotné ponoření nepřidává odměnu ani zvuk sběru. |

**Kde sebrat vybavení.** W1 na východě a W2 na severozápadě nesou Píst, W4 na jihozápadě a W5 na dně Hřeben, W3 nahoře na mostě Vřeteno. Všechny zbraně na stojanech se obnovují za 20 s. B1 dole má dvě části štítu a přidá 50 bodů za 30 s, B2 a B3 jednu a 25 za 20 s. H1–4 s bílým křížem se vrátí za 15 s, M1–4 se třemi články za 12 s. Platí původní [dávky a limity](Arsenal.md) a [časy vody](Priliv-cyklus.md).

**Jak číst stojan.** Barevný prstenec a model znamenají dostupnost. Po sběru zůstává prázdná mechanická obruč. V poslední sekundě se do 14 m sbíhá světelný kruh. Tón zazní u živého hráče s volným výhledem k přístupnému stojanu. Varování se neopakuje při dalších snímcích téhož termínu. Přeškrtnutá vlna označuje W5, B1, H4 a M3 pod vodou. Obnova na serveru dál běží. Po vyschnutí je první sekunda bez opožděného tónu. Při plných zásobách se nic nespotřebuje a sběr nevynutí přepnutí zbraně.

## Co se změnilo v programu

- [CurrentEquipment.h](../Source/EternalArena/CurrentEquipment.h) definuje společné úchopy, výstupy a pohyblivou část. Detailní varianta používá rukavice a manžety, světová část a stojany mají odlehčené díly. U stěny se model v ruce přiblíží po paprscích pohledu při zachování projekce. Kamera, pohyb a hodnoty v Design se nemění.
- [DuelView.cpp](../Source/EternalArena/DuelView.cpp) odděluje místní odezvu a potvrzenou událost. Při první prezentaci se stopa připojí ke skutečnému ústí modelu. Po otočení už konec necestuje s kamerou. Fyzika dál vychází z očí a směru hráče v [Combat.cpp](../Source/EternalArena/Combat.cpp). Osm vedlejších paprsků Hřebenu dostalo samostatné konce ze stejných serverových testů jako škoda. Poškození se nadále sčítá před brněním. Vedlejší paprsky nespouštějí zvuk výstřelu.
- [ArenaWire.cpp](../Source/EternalArena/ArenaWire.cpp) používá protokol `0x45410707`. Záznam efektu má 36 B včetně života střelce a příjemce, pořadí vstupu a kroku. Do zprávy se vejde 32 efektů, tedy nejvýše 1 188 B včetně hlavičky a počtu. Přenos opakuje nepotvrzené události podle ID. Klient přeskočí zpracovaná ID, staré životy a příliš staré efekty. Oprava pohybu přehrává vstupy potichu. Lokální ráz a zvuk se párují podle života, pořadí a režimu. Číslo zásahu vzniká až po zprávě serveru. Zóny přebírají platný stav a konec podle serverového kroku.
- [PlantAudio.cpp](../Source/EternalArena/PlantAudio.cpp) používá vlastní syntézu. Vzdálenost, překážky a ponoření ovlivňují prostorové zvuky. Potvrzení zásahu a siréna mají vyhrazenou rezervu v limitu 32 hlasů. Zvuk odrazu kotouče je oddělený od oznámení vyřazení.
- Při první prohlídce se statické symboly tréninku překrývaly s prázdnými stojany při startu přes menu. Oddělení značek v [Station.cpp](../Source/EternalArena/Station.cpp) odstranilo překryv. První vlna Pístu byla jednostranná. Po opravě je vidět z obou stran. Po úpravě prošly znovu všechny záběry.

## Ověření sestavy Win64

Testovalo se na jednom PC, v zabalené hře pro Windows v konfiguraci Development (UE 5.9). Samostatný server a klienti používali loopback. Zpoždění, ztráty, duplicity a změnu pořadí dodával testovací přenos. Žádné připojování na cizí stroj. V síťových průchodech hráče řídily připravené vstupy, v zápasech s boty hrála i běžná serverová inteligence.

| Zkouška | Pozorování |
|---|---|
| Sestavení | Překlad editorového modulu, Win64 a balení včetně materiálů proběhly úspěšně. Příprava obsahu bez chyb a varování. 32 kontrol v Pythonu. Ověřen i vstup přes vnější EternalArena.exe. |
| [Přehlídka G](../Tools/Test-Gear.py) | 29 snímků 1920 × 1080 a 49 snímků 960 × 540 včetně dalších 20 připravených pozic. Malá verze bez zvuku a v šetrném režimu. Každý průchod zaznamenal 65 různých událostí a 17 místních výstřelů. Dvě salvy Hřebenu měly dohromady 18 paprsků. Záběry u stěny, při běhu, náklonu nahoru a dolů, na rampě, v jímce, po odrazu a s protějškem pomohly posoudit úchop i prostor kolem mířidel. |
| [Sběr a střelba](../Tools/Test-Duel.py) | Přímý i zhoršený přenos s vykreslováním a zvukem prošly 35/35 scénářů. V obou bězích se obnovilo všech 16 stanovišť. Kontrolovány též plné zásoby, souběh, smrt, opětovný vstup, odraz kotouče, exploze, všechny režimy a návrat do zóny. Samostatně běžný vstup a sólo s Pístem na W2 od 8 do 5 náložek. |
| Jedinečnost prezentace | Na každém z dvojice klientů přesně 101 různých událostí odpovídajících serveru. 27 a 5 místních výstřelů spárováno s potvrzením. Tóny potvrzených zásahů 16 a 5. Bez dvojího rázu, zvuku nebo potvrzení i po vložené opravě o 25 cm. RTT 13,4 ms a 106,1 ms, ve druhém běhu ztraceno 362 z 36 172 paketů. |
| Čas událostí | Ve zhoršeném běhu došlo ke sběru B1 v kroku 3 343 a obnovení v 5 143, přesně po 30 s. Pole z kroku 2 990 přepsala druhá šipka v 3 063. Konec v 3 147 odpovídá 84 krokům, tedy 1,4 s. V místní přehlídce jediný signál sběru, jediný signál před návratem a žádný další při ponoření. |
| [Klasický režim](../Tools/Test-Classic.py) | Osm klientů, odmítnutí devátého, návrat, prodloužení a nové kolo. RTT 105,0 ms, 870 z 87 001 ztraceno, 787 duplicit a 1 216 opožděných. Při střelbě až 46 projektilů. Syntetická zkouška přenosu odděleně naplnila 16 hráčů, 128 projektilů a 16 zón. Největší pozorovaná zpráva v tomto přenosu 1 160 B, limit 1 200 B. |
| [Zápasy s boty](../Tools/Test-Bots.py) | Týmy se čtyřmi klienty a čtyřmi boty, odchod, návrat i plná aréna. 34 týmových startů bez náhradního výběru, RTT 105,7 ms, ztraceno 586 z 58 551 paketů. Každý proti každému se dvěma vykreslovanými klienty a šesti boty, zvuk aktivní, RTT 13,31 ms. Až 30 hlasů, 4 nahrazení, žádný odmítnutý hlas ani ořez. |
| [Voda](../Tools/Test-Tide.py) | 152 361 vnitřních kontrol. Každý proti každému s pozdními příchody, 15 255 vzorků. Týmy s pauzou, návratem a poruchami přenosu, 14 339 vzorků. V obou bězích shoda záznamů se serverem včetně výšky hladiny a p95 oprav pozice na měřených úsecích na suchu i ve vodě 0 cm. |
| Pohyb, trasy a nabídka | 1 033 kontrol pohybu, vstupy bez chyb. Při řízeném kroku 60/120/240 Hz skok 5,60 m, na W3 Pístem za 1,0833 s. 30 suchých přehrání, 9 752 kroků, 313 oprav, zbytek 0 mm. Úniky 1 515 a 80 návratů u R3 a R4. Nabídka a dvojice klientů v týmech včetně 55 kontrol. Dvakrát 47 záběrů původní prohlídky. |

### Zvuk a záběry

Ve složce **Snimky-0.7-G** vedle repozitáře jsou tyto místní výstupy.

- **01–27** ukazují přímo běh hry v řízené přehlídce. Snímky 23 až 27 sledují stejné B1 s přídělem, bez něj, před návratem, po návratu a pod vodou.
- **28–33** pocházejí z kontroly u zdi a z pohledu na protější postavu. Jde o výběr z 960 × 540 v šetrném režimu. **34–38** ukazují síťové scény dvou klientů se simulovanou ztrátou. Průchod při běžné rychlosti lépe ukáže kadenci než jediná fotka.
- **Arzenal-Priliv.wav** je z hlavního stereofonního výstupu UE, bez mikrofonu nebo zvuků ostatních aplikací. Rozpis je v **Jak-poslouchat.txt**. Délka 35,648 s, PCM 48 kHz / 16 bitů, špička 0,599 z rozsahu 1, RMS −25,18 dBFS, změna po sloučení do mona −0,02 dB. Nejsilnější 40ms úseky kolem osmi útoků a odrazu byly o 22,1 až 29,7 dB nad místním 180ms pozadím. Je to měření celého mixu v jednotlivých oknech, nepředpovídá rozpoznání zbraně člověkem. V ukázce nejvýše 13 hlasů bez náhrady či odmítnutí.
- Původní poslech F spuštěný v G včetně podvodní odezvy a sirény prošel. Před otočením rozdíl L/R −6,93 dB, po otočení +7,10 dB. Uložení ztlumení a šetrného obrazu ověřil další proces.
- **Vykon.csv** obsahuje měření z týmového zápasu, **Srovnani.csv** krátké shodné úseky prohlídky F a G. Soubory a místní balíček zůstávají mimo zdrojový repozitář.

### Deset minut se sedmi boty

Samostatný server 60 Hz, jeden automatizovaný klient a sedm skutečných herních botů v týmech. Pro zkoušku zvýšen pouze testovací limit skóre. Odehráno 36 000 aktivních kroků, pět cyklů, celkový čas klienta včetně ukončení 603,39 s. Monitor ve sledovaných 6s a 12s oknech neodhalil uvíznutí. Všech 204 týmových startů bez náhradního výběru. 602 spárovaných tabulek. Průměrná RTT 9,81 ms. Pět varování a pět posledních impulsů, první dvojice v kroku 3 300 a 3 570. V mixu nejvýše 30 z 32 hlasů, 17 nahrazení, 0 odmítnutí, špička 0,619 a 0 oříznutých vzorků.

RTX 5080, D3D12 SM5, 1920 × 1080 mimo obrazovku, stereo aktivní, rozlišení 100 %, dynamické rozlišení a VSync vypnuté. Použitá metodika z F bere tři prostřední cykly. Šlo o 115 815 snímků za 360,002 s, průměr **321,71 FPS**. Tabulka uvádí časy jednotlivých snímků. Hodnota p95 je čas, do kterého se vešlo 95 % snímků daného cyklu.

| Cyklus | FPS | p95 v ms | p99 v ms | Nejdelší snímek v ms |
|---|---:|---:|---:|---:|
| 2 | 322,14 | 4,726 | 5,645 | 39,884 |
| 3 | 327,25 | 4,699 | 5,853 | 47,754 |
| 4 | 315,73 | 4,814 | 5,785 | 49,105 |

Nejvyšší p95 GPU v těchto cyklech byl 3,754 ms. Při zaplavení byl nejvyšší p95 snímku 4,852 ms. Ve všech třech měřených cyklech vyšly p95 pod 8,33 ms i p99 pod 12,5 ms. Jednotlivé delší snímky zůstávají. První cyklus s dalšími souběžnými zkouškami měl p95 13,225 ms a tento cíl nesplnil. Poslední cyklus sloužil k dokončení zápasu. Předchozích 638,63 FPS u F nelze přímo srovnávat. Během měřených úseků G ukázal vzorek čítačů Windows přibližně polovinu vytížení grafiky mimo hru. Ostatní aplikace zůstaly spuštěné.

### Kontrolní srovnání F a G

Pro oddělení souběžné zátěže od rozdílné scény jsem stejnou zvukovou trasu spustil v pořadí **F, G, G, F** se zapnutým obrazem i zvukem. Na každé verzi dvakrát stejný pohyb kamery a stejné zvukové události. Průměr přes vybrané intervaly podle součtu snímků a dob vyšel **315,07 FPS ve F a 319,51 FPS v G**. Rozdíl přibližně 1,4 % je malý vzhledem ke kolísání mezi běhy. Ve společné scéně se neprojevil velký propad. Srovnání nepokrývá všechny efekty souběžné střelby sedmi botů.

| Verze a běh | Pod mostem a přes most | Střelba | Dopad do vody a ponor |
|---|---:|---:|---:|
| F první | 317,73 | 340,81 | 304,98 |
| G první | 332,00 | 347,89 | 307,30 |
| G druhý | 321,67 | 344,83 | 311,86 |
| F druhý | 321,00 | 333,83 | 311,99 |

Metoda pro reprodukci v balíčku Development vychází z `-SoundWalk -SoundCheck -unattended -RenderOffscreen -windowed -ForceRes -ResX=1920 -ResY=1080 -NoScreenMessages -ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0` a příkazu `-ExecCmds="t.MaxFPS 0,r.Vsync 0,r.ScreenPercentage 100,r.DynamicRes.OperationMode 0"`. Odděl uživatelské adresáře a protokol každého běhu pomocí `-UserDir` a `-abslog`. U řádků SOUND event vezmi rozdíl čísel snímků sousedních událostí modulo 1 000 a rozdíl časů v ms. Sečti zvlášť snímky a čas, vynásob počet snímků tisícem a vyděl časem. Použita jen krátká sousední okna do 0,87 s, v nichž nedojde k celému otočení čítače. První okno od prvního kovového kroku 37 do třetí rány 7, druhé dvě samostatné trojice dalších ran 7 bez mezery mezi dávkami v součtu, třetí od dopadu 31 do vynoření 34. Čítač 3D ostatních procesů ve Windows udával v kontrolních úsecích přibližně 47–51 %. Jde o orientační vzorky mimo UE.

Dva předchozí diagnostické pokusy s doplňkovým přepínačem `-csvCaptureFrames=6500` jsem do výsledků nezařadil. Po uzavření logu vracela F i G kód 777003, který místní zdroje UE přiřazují selhání vlákna hlášení pádů. Příčina uvnitř UE nebyla prokázána. Všechny čtyři běhy bez tohoto přepínače skončily s kódem 0. Zápasová měření používají vlastní počítadla hry.

## Jak opakovat

Z kořene repozitáře po sestavení balíčku. Příkazy používají PowerShell a již nainstalovaný Python. Testy spouštěj postupně, hlavně při měření výkonu. Prohlídky G se kontrolují přes vnější spouštěč nebo přímo vnitřní běhový soubor. Vygenerované protokoly zůstanou v lokální složce Generated.

```powershell
$win = (Resolve-Path '..\Hratelne-0.7-G\Windows').Path
$game = "$win\EternalArena\Binaries\Win64\EternalArena.exe"
python -B -m unittest discover -s Tools
python -B Tools/Test-Gear.py "$win\EternalArena.exe" --mode images
python -B Tools/Test-Gear.py "$game" --mode small
python -B Tools/Test-Gear.py "$game" --mode mix
python -B Tools/Test-Duel.py "$game" --render --audio --split
python -B Tools/Test-Duel.py "$game" --render --audio --impaired
python -B Tools/Test-Duel.py "$game" --normal
python -B Tools/Test-Duel.py "$game" --solo
python -B Tools/Test-Harbor.py "$win\EternalArena.exe" --pair
python -B Tools/Test-Classic.py "$game" --players 8 --impaired
python -B Tools/Test-Tide.py "$game" --checks
python -B Tools/Test-Tide.py "$game" --render --late
python -B Tools/Test-Tide.py "$game" --render --teams --impaired --pause --small --quiet
python -B Tools/Test-Sound.py "$game" --mode main
python -B Tools/Test-Sound.py "$game" --mode menu
.\Tools\Test-Priliv.ps1 -Game $game
python -B Tools/Test-Escape.py "$game"
$run = [guid]::NewGuid().ToString('N')
python -B Tools/Test-Dry.py "$game" "Generated/dry-$run" --render
.\Tools\Test-Current.ps1 -Game $game -OutputRoot "Generated/current-$run"
python -B Tools/Test-Bots.py "$game" --clients 4 --bots 4 --cycle --impaired --rejoin --seconds 65 --teams
python -B Tools/Test-Bots.py "$game" --clients 2 --bots 6 --cycle --render --audio --seconds 48
python -B Tools/Test-Bots.py "$game" --clients 1 --bots 7 --teams --cycle --render --audio --profile --endurance
```

**Meze ověření.** Na jednom počítači byly prověřeny časování, přenos, obraz, data zvuku a odezvy včetně šetrné varianty. Pro lidský test je užitečné nejprve schovat názvy a poznávat režimy jen sluchem, poté s vypnutým zvukem jen podle tvarů. Zvlášť vyzkoušet rychlé střídání zbraní těsně u stěny a únik před tlakem v osmi hráčích. Subjektivní rozeznatelnost u různých posluchačů, obraz na fyzickém displeji a LAN na dvou strojích zbývají k posouzení. Ruce jsou členěná geometrie se společnými úchopy. Úplná animace kostry zůstává pro H.
