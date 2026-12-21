# Příliv 0.7 I · přejímka arény

**Hratelný kandidát pro Windows.** Vývojová větev `dev/priliv-0.7-i`, sestavená revize `15b9c86f6f7e709dc0234247b73a1085520d2287`. Změny po této revizi se týkají zkoušek, protokolu a dokumentace. Žádná publikace I. Starší sestavy zůstaly oddělené.

## Nejdřív si zahraj

V celé složce **Windows** spusť **Tise.cmd** pro tichý zápas. Otevření **EternalArena.exe** používá normální zvuk. Tichá volba nemění uloženou hlasitost ani jiné programy. Obě cesty otevřou stejnou českou nabídku. Pro samotného hráče stačí ponechat tři boty a Cyklus. Šipky mění výběr, Enter potvrzuje, Esc otevře odchod ze zápasu. V zápase fungují WASD, myš, mezerník, obě tlačítka myši, výběr zbraně 1–4, H nebo F1 a Tab.

**Co se změnilo.** Na pozadí hlavní nabídky je vidět náboj rotoru. Kruh s bodem a trojúhelník spojují legendu s vlastní identitou v boji. Při vypnutém zvukovém zařízení hra ukazuje „BEZ ZVUKU“. Karta Příliv vysvětlí načasování výstrahy, obě cesty ven a rozdíl mezi zpomalením a poškozením. Cyklus trvá 120 sekund. Výstraha začíná po 55 sekundách aktivního kola. Pět sekund poté začne stoupat voda. V tréninku je sucho.

**Požadavky.** Testováno ve Windows x64 na D3D12 / SM5 v UE 5.9. Vzít celou složku s Engine, EternalArena a spouštěči. Je potřeba podporovaný 64bitový systém Windows, ovladač grafiky pro D3D12 a běhové knihovny Microsoft Visual C++ x64. Instalátor předpokladů není součástí tohoto vývojového balíčku. Na čistém druhém stroji zatím neověřeno. Při potížích ponechat pro srovnání samostatnou H. Obě strany LAN musí hrát ze stejné sestavy.

## Jak byl výsledek ověřen

Veškeré běhy I probíhaly **bez zvuku**. Vykreslené zkoušky běžely mimo obrazovku. NullRHI ověřuje simulaci a síť, z jeho výsledků nelze soudit na obraz ani výkon GPU. Lidské hráče v místních testech nahrazují automatizované klientské procesy. Zkoušky spojení používaly pouze 127.0.0.1. Vstupy jsou syntetické, bez ovládání cizího okna.

| Oblast | Výsledek ve finálním sestavení |
|---|---|
| Nový klon | 32 testů dat. Úspěšný překlad editoru a Win64 Development, sestavení mapy L_Priliv a zabalení pomocí UAT. EditorPlay včetně 40 kontrol kláves přes Slate a BotLayers uspěly. |
| Přenositelnost | 112 verzovaných vstupů. V seznamu UFS všech 13 aplikačních položek, tj. mapa, osm materiálů a čtyři soubory JSON. Všech 58 souborů přenosné složky se shoduje po SHA‑256 s archivem po přidání spouštěčů. Celkem 624 363 339 B (595,44 MiB). |
| Nabídka | Dva průchody přes spouštěcí EXE, 960 × 540 a 1 920 × 1 080. Pokaždé 55 týmových kontrol, 6 snímků, hostitel a připojený klient, dvě připojení téhož hosta, návrat, nová hra, týmový Cyklus a každý proti každému za sucha. Ověřená logika kliknutí a kláves, fyzickou myš posoudí hráč. |
| Pohyb a život | 1 033 kontrol bez chyby a samostatná kontrola vstupů. Vynucené časové kroky 60, 120 a 240 Hz, vždy 100 opakování. Suchá reference A se shodla v 30 průchodech s 9 752 kroky a 313 opravami. Zbytková odchylka i rozdíl přehrání jsou 0 mm. |
| Zbraně, postavy | 35 scénářů arzenálu, 16 obnovení. Sólo klient skutečně zvedl Píst na W2 a použil tři nálože. 191 424 kontrol postav, 24 variant ramp, 5 614 vzorků, 1 702 opor. Vykreslená prohlídka na 1 680 × 720 má 37 záběrů. Šetrný průchod zbraní na 960 × 540 má 49 snímků, 65 jedinečných událostí a 17 výstřelů. |
| Voda | 152 361 kontrol včetně 1 800 voleb bezpečného startu. V pěti obtížnostech 1 515 úniků. Voda ani vzhled nezměnily suchou referenci. |
| Dlouhý zápas | Jeden klient a tři boti úrovně 3, FFA, pouze zvýšen limit na 1 000 fragů. Skutečných 600,012 s na serveru, 36 000 kroků a pět celých cyklů. Shoda 602/602 kontrol tabulky. Každý bot prošel všechna tři patra. |
| Úzké místo | Minimum úhlopříčky obdélníku pohybu při sledování téhož života bylo 7,05 m za 6 s a 10,57 m za 12 s. Kontrola na 4 Hz hledá i přešlapování. Nikdo neklesl pod limity 3 a 8 m. |
| Běžná pravidla | Jednoho klienta doplnilo sedm botů. Týmový souboj skončil 31 ∶ 35 po 10 133 krocích. FFA dosáhl cíle 25 bodů po 11 416 krocích. Výkonnostní scénář je od těchto zápasů oddělen. |

### Síť a návrat

Snímek stavu znamená přijatý síťový záznam, nikoli snímek obrazovky. Test páruje data podle kroku a hráče. Porovnává 23 polí včetně pozice, hloubky, zdraví, brnění, časovačů, generace B1, bodů a života. Zhoršený přenos přidává 40 ms v každém směru, zpožďuje vybrané pakety navíc a vnáší ztráty a duplikáty.

| Mód a klienti | Přenos | Shodné přijaté stavy | Medián RTT klienta 0 | Ztráty / datagramy |
|---|---|---:|---:|---:|
| FFA 2 | přímý | 14 700 | 15,7 ms | bez vložené poruchy |
| FFA 2 + pozdní příchody | zhoršený | 15 217 | 105,1 ms | 505 / 50 290 |
| Týmy 2 + pozdní příchody | zhoršený | 15 229 | 104,8 ms | 505 / 50 353 |
| FFA 4 | přímý | 29 400 | 16,7 ms | bez vložené poruchy |
| Týmy 4 | zhoršený | 28 700 | 105,7 ms | 945 / 94 540 |
| Týmy 8 | přímý | 58 800 | 8,4 ms | bez vložené poruchy |
| FFA 8 | zhoršený | 57 383 | 106,1 ms | 1 886 / 188 517 |

Ve vybraných dvojicích úseků na suchu a ve vodě byla p95 polohové opravy v logu 0,0 / 0,0 cm a odchylka po ustálení 0,0 cm. To platí pro tuto řízenou trasu. Během volného boje mohou nastat opravy.

- V obou režimech se nový klient připojil postupně ve všech pěti fázích. FFA v krocích 603, 3 330, 3 688, 4 616 a 6 691. Týmy v krocích 601, 3 323, 3 686, 4 618 a 6 684. První příjem výstrahy i čas záznamu musí ležet ve správném okně.
- Během zkoušky výpadku zůstal herní snímek 1 176 pozastaven po 140 kroků serveru. Týmová zkouška přerušení při výstraze se zastavila v aktivním kroku 3 482. Po návratu prošla shoda 14 339 záznamů při mediánu RTT 106,5 ms. V plné aréně se devátý účastník nedostal do hry. Nekompatibilní varianty byly odmítnuté.
- Čtyři připojení klienti a čtyři boti v režimu FFA přišli o 639 ze 63 846 paketů, průměrná RTT 105,25 ms. V týmech šlo o 595 z 59 428 a 105,48 ms. Po odpojení se vrátilo stejné číslo hráče. Žádný uvázlý bot. Přímé zápasy se čtyřmi klienty a čtyřmi boty i spojení jednoho klienta se třemi boty při ztrátách prošly v obou režimech. Při ztrátách se u jednoho hráče shodovalo 71/71 výsledkových tabulek v každém režimu. Průměrná RTT 105,28 ms ve FFA a 104,13 ms v týmech.
- Při zápase Classic osmi klientů s poruchami se ztratilo 1 044 ze 104 413 paketů. Průměrná RTT 106,1 ms, maximální datagramy po jednotlivých typech 144, 1 160, 1 028, 540 a 32 B. Největší se vešel do 1 200 B s rezervou 40 B. Špička 46 střel byla vynucená testem. Datové velikosti jsou maxima aplikačních paketů s vlastní hlavičkou, bez režie IP/UDP. Osm klientů na jednom stroji neprokazuje domácí LAN.

## Výkon

AMD Ryzen 9 9950X3D, NVIDIA GeForce RTX 5080, ovladač 621.47. 1 920 × 1 080, vnitřní rozlišení 100 %, dynamické rozlišení vypnuto, VSync vypnutý a bez stropu FPS na měřeném pohledu. D3D12 / SM5, vyhlazování 2, ShadowQuality 3, virtuální stínové mapy vypnuty. Počítač současně vykonával i regresní úlohy. Zátěž při startu a souběh procesů se mění. Čísla nevyjadřují výkon se zvukem nebo na slabším hardwaru.

Každá konfigurace má jeden celý zahřívací cyklus a **tři měřené cykly po 120 s**. První je hráč s integrovaným serverem a sedmi boty. Druhá používá samostatný server a osm samostatných klientů, z nichž jediný vykresluje. Testovací limit 1 000 fragů zamezuje předčasnému ukončení. Kamera po stejné trase projde R1, společnou salvou pod mostem, W3 s výhledem na moře, turbínou, ústím při výstraze a vzestupu, ponorem, výběhem a druhým pohledem z mostu. Osm účastníků včetně vlastního hráče při salvě používá skutečný Hřeben B. V jednom pohledu může být nejvýše sedm soupeřů. Pózy nejsou měřítkem zásahu. Boti mají seed `život × 71237 + slot × 3331 + kolo`, průběh života a přenos nejsou bitově opakovatelné.

Časy jsou v ms. [Naměřená data](Prijemka/Vykon.json) zahrnují i zahřívací běh, počty vzorků, vykreslená primitiva, dobu ve vodě a nejhorší krok.

| Profil | FPS | Snímek p95 / p99 | Nejhorší snímek a krok | Hra p95 | Vykreslení p95 | GPU p95 | Server p95 / p99 | Volání p95 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Hostitel 1 | 498,76 | 2,661 / 3,573 | 89,10 · 13899 | 1,701 | 2,527 | 1,543 | 0,387 / 0,486 | 319 |
| Hostitel 2 | 477,48 | 2,695 / 3,416 | 87,73 · 17499 | 1,680 | 2,566 | 1,462 | 0,400 / 0,528 | 305 |
| Hostitel 3 | 489,79 | 2,628 / 3,323 | 78,05 · 28298 | 1,675 | 2,496 | 1,464 | 0,384 / 0,502 | 301 |
| Klient 1 | 519,61 | 2,390 / 2,920 | 66,15 · 13807 | 1,342 | 2,345 | 1,405 | 0,300 / 0,397 | 297 |
| Klient 2 | 535,70 | 2,296 / 2,939 | 72,96 · 21008 | 1,355 | 2,235 | 1,413 | 0,289 / 0,385 | 310 |
| Klient 3 | 531,65 | 2,333 / 2,875 | 80,73 · 24609 | 1,281 | 2,279 | 1,405 | 0,304 / 0,423 | 333 |

Serverová metrika pokrývá HostFrame s AI a odesláním, nikoli předcházející příjem socketu. P95 a p99 používají nejbližší vyšší pořadí ve vzorku. Časy vláken a GPU jsou poslední dostupné vzorky jednotlivých snímků, mohou se překrývat. Nesčítat je. GPU v tabulce je údaj RHI. Počty vykreslovacích volání a primitiv nejsou počty objektů ve scéně.

Cíle ve všech šesti měřených průchodech vyšly. Nejvyšší p95 snímku 2,695 ms a p99 3,573 ms mají rezervu proti 8,33 a 12,5 ms. Herní i vykreslovací vlákno splnila 4 ms, GPU 7,5 ms a serverový krok 3 ms s p99 pod 6 ms. V každé periodě proběhlo 7 200 aktivních kroků, při salvě bylo najednou ve vzduchu 24 hrotů. Zahřívání zahrnuje i další souběžné grafické zkoušky. Časy inicializace enginu 3,14 s a 1,91 s jsou z logu procesů, bez čištění systémových cache.

**Ojedinělé záseky zůstávají.** Maxima měřených snímků 66–89 ms překračují dobu pro plynulých 120 FPS. Ve třech průchodech hostitele vycházejí na kroky cyklu 6 699, 3 099, 6 698. U klienta 6 607, 6 608, 3 009. Jde o pohled pod mostem nebo na věž. Odstup mezi špičkami odpovídá zhruba násobkům jedné minuty. Bez izolované zkoušky nelze připsat příčinu grafice konkrétní zóny. Pro další diagnostiku zopakovat bez souběhu ostatních testů, pak s časováním CPU a čekání vláken, porovnat s během bez záznamu. Nenastavovat nižší kvalitu nebo herní rychlost jen podle jediného maxima.

Obě lokální stopy Unreal Insights byly otevřeny a přečteny. V celých stopách včetně začátku a zahřátí bylo 80 z 237 392 a 77 z 243 093 herních snímků nad 30 ms. V samostatném časovém výřezu od 133. do 491. sekundy procesu vyšla sjednocená práce GPU přes fronty u hostitele na p95 1,51 ms a maximum 3,63 ms na 174 878 snímcích. U klienta p95 1,42 ms a maximum 2,83 ms na 189 371 snímcích. Ani jednou nad 7,5 ms. Výřez nekopíruje přesně hranice kola. Stopy neobsahují podrobné časování všech CPU funkcí ani náklady každé vrstvy scény. Záznam je velký a obsahuje technické informace o PC, proto zůstává mimo Git.


## Co bylo třeba opravit

1. Test EditorPlay s NullRHI nedoručil část vstupů do herního pohledu. V izolovaném editoru s vykreslováním mimo obrazovku prošlo stejných 40 kontrol. Není z toho vyvozena obecná chyba české klávesnice.
2. První verze zátěžové řady v revizi `71d59d8` mohla u postavy s Hřebenem ponechat náboje Pístu nebo Vřetena bez odpovídající zbraně. Validace stavu klienta oprávněně odmítla přehled. Následovalo nové připojení, mezera v měření 5 034 ms a chybných 7 201 vzorků. Oba původní profily byly vyřazeny. [Oprava](../Source/EternalArena/Review.cpp) vytváří čistý život se zachovaným účastníkem a skóre. Kroky se účtují pouze při posunu času kola. Třídění vzorků bylo přesunuto mimo herní vlákno. Síťová kontrola inventáře zůstala v platnosti. Nový klon, nové sestavení, znovu oba profily.
3. Při souběhu více testů nestihl dodatečný klient okno výstrahy. Při druhém pokusu se navíc za probíhajícím zápasem zpozdil zápis serverového logu. Ve čtyřčlenné zkoušce čekal proces na dopsání déle než 80 s a izolovaná kontrola vody nestihla 30 s. Testy nyní dovolí UE ukládat log do vyrovnávací paměti. Při simulaci spojení mohou klienti načíst program předem. Přenos až do dané fáze zcela blokuje místní testovací prostředník. Čas připojení se nadále kontroluje podle prvního skutečně přijatého stavu. Původní časové i herní meze zůstaly zachované.
4. První porovnání složky narazilo na obecný příklad cesty s doslovným zástupným jménem v UE a na rozdílné konce řádků mezi pracovní kopií a čistým klonem. Kontrola rozlišuje přesně tento příklad a porovnává spouštěče po bajtech se stromem, z něhož byly zkopírovány. Vlastní uživatelské cesty nepovoluje.

5. Ověření šetrného zobrazení původně i při vypnutém zařízení požadovalo nenulovou amplitudu. Tichý režim teď výslovně kontroluje parametr `-NoSound`, nepřítomnost zvukového výstupu, logickou výstrahu bez přehrání a počet impulsů. Test se zvukem si ponechal původní kontrolu signálu a ořezu. Při opětovném vyhodnocení téhož záznamu se shodovalo 14 700 stavů. Nové spuštění v týmech potvrdilo 14 700 shodných stavů při mediánu RTT 8,4 ms. V řízené zkoušce na konci odlivu stojí kamera těsně u konstrukce B1. U dvou záběrů část výhledu zakrývá detail v popředí, pro orientaci slouží širší záběry mostu a obou výjezdů.
6. V prvním vykresleném souboji se ztrátami nový klient po odpojení druhého dorazil až za 21,85 s. Server mezitím v kroku 9 943 správně obnovil W2. Klient přijal generaci 3 v kroku 10 407, zatímco zkouška požadovala ještě nedostupný stojan generace 2. Při spouštění vykreslené zkoušky jsme odstranili vynucený synchronní zápis každého řádku logu. Herní doba obnovy a kontrola generace zůstaly stejné. Nový pokus potvrdil návrat za 2,72 s, generaci 2 a správnou nedostupnost W2. Prošlo všech 35 scénářů a 16 obnov. Každý klient zachytil 101 jedinečných událostí. Průměrná RTT 105,2 ms, ztraceno 357 z 35 544 datagramů. Připojení po odchodu probíhá přímo, oba původní hráči používají simulaci zhoršeného přenosu.

## Opakování

Použít PowerShell 7 z kořene projektu, Python 3.11 nebo novější. Postup pro [sestavení](../README.md) provést v novém čistém klonu. Pro samotné vaření mapy přidat do BuildCookRun volbu `-AdditionalCookerOptions=-NoSound`. Po zabalení přidat do archivované složky Windows celý obsah Tools/Play. Pro přenos kopírovat tuto složku bez symbolů, logů, Manifest_* a Saved. Zachovat archiv pro kontrolu. V níže uvedených příkazech je hra vedle repozitáře. Testy zapisují do Generated a do izolovaných logů. Spouštět postupně. Pro zkoušky na kopii zachovat přesné umístění vnitřního EXE vůči závislostem.

```powershell
$win = (Resolve-Path '..\Hratelne-0.7-I\Windows').Path
$exe = Join-Path $win 'EternalArena.exe'
$game = Join-Path $win 'EternalArena\Binaries\Win64\EternalArena.exe'
python -B -m unittest discover -s Tools
pwsh -NoProfile -File Tools/Test-Priliv.ps1 -Game $game
python -B Tools/Test-Dry.py $game "Generated/dry-$([guid]::NewGuid())"
python -B Tools/Test-Escape.py $game
python -B Tools/Test-Tide.py $game --checks
python -B Tools/Test-Crew.py $game
python -B Tools/Test-Crew.py $game --mode wide
python -B Tools/Test-Gear.py $game --mode small
python -B Tools/Test-Harbor.py $exe --pair --small
python -B Tools/Test-Harbor.py $exe --pair
python -B Tools/Test-Duel.py $game
python -B Tools/Test-Duel.py $game --solo
python -B Tools/Test-Duel.py $game --normal --impaired
python -B Tools/Test-Duel.py $game --impaired --render --split
python -B Tools/Test-Classic.py $game --outage --impaired
python -B Tools/Test-Classic.py $game --players 4 --impaired
python -B Tools/Test-Classic.py $game --players 8 --impaired
python -B Tools/Test-Bots.py $game --clients 1 --bots 3 --cycle --endurance
python -B Tools/Test-Bots.py $game --clients 1 --bots 7 --cycle --complete
python -B Tools/Test-Bots.py $game --clients 1 --bots 7 --cycle --complete --teams
python -B Tools/Test-Tide.py $game --clients 2
python -B Tools/Test-Tide.py $game --clients 4
python -B Tools/Test-Tide.py $game --clients 4 --teams --impaired
python -B Tools/Test-Tide.py $game --clients 8 --teams
python -B Tools/Test-Tide.py $game --clients 8 --impaired
python -B Tools/Test-Tide.py $game --teams --pause --impaired
python -B Tools/Test-Tide.py $game --teams --render --silent --quiet
foreach ($mode in 'FFA','TDM') {
    $team = @()
    if ($mode -eq 'TDM') { $team += '--teams' }
    python -B Tools/Test-Tide.py $game --late --impaired @team
    python -B Tools/Test-Bots.py $game --clients 1 --bots 3 --cycle --seconds 70 --impaired @team
    python -B Tools/Test-Bots.py $game --clients 4 --bots 4 --cycle --seconds 65 @team
    python -B Tools/Test-Bots.py $game --clients 4 --bots 4 --cycle --seconds 65 --rejoin --impaired @team
}
python -B Tools/Test-Review.py $game host
python -B Tools/Test-Review.py $game server
```

[EditorPlay a BotLayers](../Source/EternalArena/EditorTrial.cpp) spustit v samostatném procesu UnrealEditor-Cmd s cestou na .uproject, `-NoSound -RenderOffscreen -unattended -NoMessaging -NoSaveConfig -NoLiveCoding -culture=en-US "-ExecCmds=Automation RunTests EternalArena.Priliv" "-TestExit=Automation Test Queue Empty"`. Zkontrolovat oba řádky s výsledkem Success v logu. Nespokojit se s návratovým kódem editoru.

[Kontrolu předání](../Tools/Test-Handoff.py) spustit nad původním klonem použité revize. Proměnná `$archive` znamená archivovanou složku Windows s manifesty UAT, `$source` je kořen čisté kopie. Výsledný Manifest.json obsahuje pouze relativní cesty, velikosti a otisky. [Test výkonu](../Tools/Test-Review.py) tiskne cestu ke složce se stopou timing.utrace a výsledky results.json. Ověření uloženého profilu lze zopakovat bez spuštění hry s parametry `cesta_ke_složce read`.

```powershell
python -B Tools/Test-Handoff.py $win $archive Generated/Manifest.json --source $source --revision 15b9c86
```

## Rozhodnutí před další mapou

| Podmínka z [plánu](Priliv-dokonceni.md) | Stav |
|---|---|
| Hratelnost | Automatické regrese prošly. Otevřené jsou lidské páry Sucho / Cyklus pro 2, 4 a 8 účastníků. |
| Síť a boti | Loopback včetně simulovaných ztrát a deset minut botů doloženy. Dvě fyzická PC v domácí LAN čekají na ověření. |
| Obraz a zvuk | Prohlédnuté snímky v různých formátech. Při vypnutém zvukovém zařízení a zapnutém šetrném obrazu proběhla jedna výstraha v kroku 3 300 a jeden závěrečný impuls v kroku 3 570. Ověřeno devět záběrů včetně ramp R1 a R2. Nové poslechové zkoušky se záměrně nekonaly. Historické měření F nenahrazuje poslech I. |
| Výkon | Všechny tři měřené průchody obou konfigurací splnily rozpočty. Krátká zpomalení vyžadují pozornost při lidské zkoušce. |
| Sestavení | Doložen čistý lokální klon, editor, Win64, kontrola obsahu, start přes spouštěcí soubor a návrat. |
| Předání | Hra, návod, kontrolní součty, snímky, [knihovna](Priliv-knihovna.md) a [list pro účastníky](Prijemka/README.md) jsou připravené. |

**Další mapa zatím počká.** Ke konečnému přijetí chybí zejména zkouška ve skutečné LAN, lidské zápasy a ověření, že alespoň čtyři z pěti nových hráčů do dvou sekund určí tým i únik bez zvuku. Následuje posouzení vzhledu a hraní uživatelem. Výsledek I lze hrát už teď.
