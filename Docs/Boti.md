# Příliv 0.5 • Boti v Classic Deathmatch

**Rychlý start ve složce Windows** přes `Boti.cmd` přidá tři soupeře úrovně 3. Přes `Nastavit-boty.cmd` vyber 1 pro sólo, 2 pro dvě okna nebo 3 pro čtyři okna, pak počet botů a obtížnost. Zbývá nejvýše 7, 6 nebo 4 míst. Při volbě přes `LAN.cmd` může hostitel přidat 0–6 botů. Klienti nevolí boty. **Tab** zobrazí úroveň u každého bota, místo odezvy je pomlčka. **H** nebo **F1** ukáže ovládání. [Pravidla, zbraně a sestavení](../README.md)

## Co se děje na serveru

Po prvním potvrzeném připojení obsadí server poslední místa v osmičlenné sestavě. Počty jsou pro celou relaci pevné. Boti mají číslo, život, inventář, zranění, body a úmrtí jako lidé. Objeví se na stejných startech a berou předměty ze společných zásob. Bez připojených lidí místní server po ochranné lhůtě skončí. Bez `-Bots` zůstává Classic jen pro lidi. Pohybový trénink přes `EternalArena.exe` i Play v editoru je samostatný.

Při 60 krocích za sekundu vede jedna cesta od pozorování po zobrazení.

1. [BotServer.cpp](../Source/EternalArena/BotServer.cpp) vybírá živý nechráněný cíl v zorném poli 155° do 52 m. Přímku od očí ke středu protivníka musí nechat volnou geometrie. Paměť posledního spatření vydrží 2,4 s. Jakmile cíl zmizí, bot ho může hledat, palbu na něj už nezahájí. Rozhodování nedostává skryté zdraví protivníka ani čas do obnovy stojanu. Bot zná polohy stojanů. Do 20 m průběžně kontroluje viditelné stojany a pamatuje si sebrání.
2. [BotPlan.cpp](../Source/EternalArena/BotPlan.cpp) hledá cenu cest Dijkstrovým algoritmem. Přibližně po 0,65 s nebo při důležité změně znovu zváží hlídku, sběr, pronásledování a ústup. Při nejvýše 52 zdraví má přednost léčení a roste cena cesty kolem hrozby. Zblízka umí uhnout. Volba zbraně zohledňuje vzdálenost, náboje a prodlevu. Výstup [FAction](../Source/EternalArena/Bots.h) odděluje účel, druh přesunu, směr běhu a pohledu, zbraň a palbu. Bot tak může mířit při ústupu do strany.
3. [BotInput.cpp](../Source/EternalArena/BotInput.cpp) omezuje rychlost otočení, převádí směr na osy vůči skutečnému pohledu a tvoří běžný `FIntent` se skokem či spouští. Server ověří vstup, pořadí a život. Stejné `FDuel::Simulate` a `ARunner::Advance` řídí pohyb člověka i bota. Bot nikdy neposouvá postavu přímo. Pro jeho okamžitou střelbu platí současná poloha cíle, protože mezi pozorováním a serverem není síťový přenos. Klientům zůstala kompenzace latence.
4. [ArenaWire.cpp](../Source/EternalArena/ArenaWire.cpp) přenáší stupeň bota ve vyšších bitech stávajícího příznaku hráče. Nula patří člověku. Formát `0x45410501` vyžaduje verzi 0.5 na obou stranách. [DuelView.cpp](../Source/EternalArena/DuelView.cpp) čte z interpolovaného stavu přes [FAvatarMotion::Sample](../Source/EternalArena/AvatarMotion.h) polohu těla, pohyb nohou a fázi kroku. Bot ani server tuto vizuální fázi nepotřebují.

### Jak přidat klus nebo skluz

**Pouze animace klusu.** Ve vizuální vrstvě odvoď z vodorovné rychlosti a kontaktu se zemí přechod mezi stojem, klusem a během. Fázi udržuj na zobrazeném modelu. Použij ji pro současné končetiny nebo budoucí kostru. Pro první osobu obdobně čti lokálně predikovaný pohyb. Stejná rychlost a stav mají dát stejnou pózu bez ohledu na ovládajícího. Plánovač, přenos ani fyzika se nemění.

**Skluz měnící rychlost nebo průřez.** Nejprve stanov společné podmínky, trvání, brzdění, kolizi a bezpečné vstávání pod překážkou. Přidej akci do lidského vstupu i masky `FIntent::Keys` včetně validátoru (dnes 0–15). Simuluj ji v jednotném kroku pro server a klientskou predikci, obnov stav a zbývající čas při opravě a přehrání vstupů. Změnu přenes přes stav hráče i přesnou část `Motion`, změň verzi protokolu, ohlídej 1 200 B a reset života. Pokud skluz otevře novou trasu, přidej podmíněnou hranu `ETravel` s cenou a kontrolou nájezdu a výjezdu. Převod na tlačítko řeš v `ToInput`. Ústup a pronásledování mohou dál vybírat cíl stejným způsobem. Otestuj shodu člověka a bota při stejném vstupu, nízký strop, opakování, smrt, korekce i ztráty paketů. Klus a skluz jsou zde příklady budoucí práce.

## Obtížnost a navigace

[Profily v Design/Bots.json](../Design/Bots.json) mění čas do první střelby, chybu v úhlu, otáčení, váhu pronásledování, předstih při pohybu cíle a předvídání návratu předmětu. Reakce se zaokrouhluje na celé kroky. Uvedená chyba je horní mez náhodné vodorovné odchylky, svislá je 60 %. Časování vychází z vlastního sběru nebo pozorované změny stojanu. Bot může vyrazit dříve, jestliže cestou uplyne odhadovaná doba obnovy.

| Úroveň | Reakce v krocích | Chyba | Otáčení za sekundu | Agresivita | Předstih střely | Výhled návratu předmětu |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 39 | 6,2° | 185° | 0,23 | 12 % | vypnutý |
| 2 | 28 | 4,3° | 235° | 0,39 | 31 % | vypnutý |
| 3 | 19 | 2,7° | 295° | 0,57 | 52 % | 1,2 s |
| 4 | 13 | 1,65° | 370° | 0,74 | 76 % | 2,6 s |
| 5 | 8 | 0,8° | 480° | 0,90 | 95 % | 4 s |

[Graf Přílivu](../Design/Priliv.nav.json) vzniká z [mapy](../Design/Priliv.json) a rozměrů kapsle. V souřadnicích mapy jde o metry na východ, jih a výšku chodidel. V UE je bod v cm `(-100·jih, 100·východ, 100·výška)`. [Generátor](../Tools/navigation.py) spojuje 14 startů, 16 stanovišť, okruhy a další body včetně ručně zvolených nájezdů. Celkem je 186 uzlů, 1 430 orientovaných běžeckých spojů, čtyři rampy v obou směrech a tři jednosměrné seskoky. Rovné spoje kontroluje po nejvýše 24 cm s boční rezervou a oporou. I bez seskoků lze z každého uzlu dojít do všech ostatních. Po úpravě mapy uprav nájezdy, spusť `python -B Tools/navigation.py`, otestuj a ulož i výsledný JSON. Server při načítání ověřuje polohy stanovišť.

Bot na rampě drží zvolený výjezd. To řeší kroužení u R2, kde se původně snažil přejít bokem na blízkou hranu. Pokud za 1,25 s nepostoupí o 1,35 m, vrátí se za 3,75 s do 3,3 m od starší pozice nebo déle nepostupuje k bodu, vybere dočasný náhradní směr a znevýhodní problémový uzel. K úniku dál potřebuje běžný pohyb. Profily 3–5 umějí na přehledné rovince za boje skočit. Pro běžný výstup na ochoz používají rampy.

**Budoucí mapy.** Pro Souostroví bude třeba přidat skokové hrany s ověřeným rozběhem, mezerou a plochou dopadu. U zkratky Pístem vyžadovat vybavení, nálože a zdraví. Portál Brány potřebuje směrový přechod s potvrzením výstupu a přerušením interpolace. U Poplachu se do ceny cesty promítne nebezpečí v očekávaném čase průchodu. To jsou možnosti rozšíření grafu. Ve verzi 0.5 je zapojený pouze Příliv.

## Jak zkoušky zopakovat

V kořeni klonu po sestavení podle README spusť v PowerShellu 7 s Pythonem 3. Použij vnitřní soubor Development, který je skutečným procesem hry. Jednotlivé příkazy nech doběhnout. Ověření s vykreslením potřebuje funkční grafický adaptér. Projekty jiných uživatelů nejsou potřeba.

```powershell
$win = (Resolve-Path .\Artifacts\Windows).Path
$game = Join-Path $win 'EternalArena\Binaries\Win64\EternalArena.exe'
python -B -m unittest discover -s Tools
python -B Tools/Test-Bots.py $game --bots 3 --level 3 --complete --render
python -B Tools/Test-Bots.py $game --bots 3 --level 3 --endurance
python -B Tools/Test-Bots.py $game --bots 4 --clients 4 --level 4 --seconds 65 --rejoin --render --split
python -B Tools/Test-Bots.py $game --bots 4 --clients 4 --level 5 --seconds 65 --rejoin --impaired
python -B Tools/Test-Bots.py $game --bots 1 --level 2 --seconds 180
python -B Tools/Test-Bots.py $game --bots 7 --level 1 --seconds 65
foreach ($count in 7,3) {
    foreach ($level in 1..5) {
        python -B Tools/Test-Bots.py $game --exercise --bots $count --level $level
        if ($LASTEXITCODE) {throw "Počet $count, úroveň $level"}
    }
}
python -B Tools/Test-Classic.py $game --players 4 --render --split
python -B Tools/Test-Classic.py $game --players 8 --impaired
python -B Tools/Test-Classic.py $game --outage
python -B Tools/Test-Duel.py $game --render --split
python -B Tools/Test-Duel.py $game --impaired
& .\Tools\Test-Priliv.ps1 -Game $game -Measure
& "$win\Priliv.ps1" -Mode Host -Bots 3 -BotLevel 3 -Verify
& "$win\Priliv.ps1" -ConfigureBots -Verify
```

Poslednímu příkazu lze dát postupně 2, 4, 2. Pro editor po sestavení cíle EternalArenaEditor použij proměnné `$ue` a `$p` z README.

```powershell
& "$ue\Binaries\Win64\UnrealEditor-Cmd.exe" $p /Game/Maps/L_Priliv -unattended -NoMessaging -NoSaveConfig -NoLiveCoding -RenderOffscreen -NoSound -culture=en-US "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" "-ExecCmds=Automation RunTests EternalArena.Priliv.;Quit" "-TestExit=Automation Test Queue Empty"
```

[Test-Bots.py](../Tools/Test-Bots.py) vypíše cestu k protokolům v `Generated`. Pro opakované čtení nahraď cestu ke hře tečkou, přidej `--read` s adresářem a ponech odpovídající volby. Tím lze ověřit uložené stavy a tabulky, počty paketů měří síťový simulátor pouze za běhu. Klient [BotTrial.cpp](../Source/EternalArena/BotTrial.cpp) dodává pohyb, skoky a střelbu přes predikci a běžné síťové vstupy. Značka hráče v tabulce testu tedy označuje samostatný automatizovaný klientský proces. Zrychlená zkouška bez klientů nepřijímá pakety. Zvláštní přepínače pro měření délky a zrychlení vyžadují vývojové sestavení, místní server na loopbacku, automatický režim a záznam botů.

## Co prošlo na Windows

Z čistého výpisu Git indexu do oddělené složky se sestavil editorový cíl i Win64 Development v UE 5.9.0. Cook mapy L_Priliv hlásil 0 chyb a 0 varování. Po sestavení se zpřesnilo vyhodnocení délky života v Pythonu. Binární hru ani pravidla to nemění. Síťové zkoušky proběhly výhradně na jednom počítači přes loopback.

### Jak odhalit uvíznutí

Každých 250 ms ukládáme souřadnice chodidel. Pro každé souvislé šestisekundové a dvanáctisekundové okno jediného života spočítáme úhlopříčku obálky pozic ve třech osách. Selhání znamená méně než 3 m za 6 s nebo méně než 8 m za 12 s. Dlouhá cesta tam a zpět ve dvoumetrových dveřích tím neprojde. Smrt a obnovení života nesmějí zvětšit rozsah. Zkouška nezachytí každé krátké zadrhnutí ani obíhání větší smyčky. Počítadlo úniků zaznamenává zásah vlastní navigační pojistky, samo o sobě neznamená dlouhé uvíznutí.

Při první zrychlené zkoušce sedmi botů úrovně 5 žádný život jednoho z nich nepokryl 12 s. Nejdéle naměřeno 11,5 s. Zkouška nyní vypisuje počet použitelných úseků, chybějící označuje a jen v husté zrychlené hře vyžaduje i na nejdelším dostupném celosekundovém úseku alespoň 8 m (zde 20,46 m za 11 s). Při třech botech a při desetiminutové síťové zkoušce musí mít každý i dvanáctisekundový úsek.

### Běžná pravidla a síť

- **Jeden klient a tři boti úrovně 3, limit 25 bodů.** Od zahájení hry po výsledky 332,9 s. Bot 04 vyhrál s 25 body, dále Bot 03 se 17, klient se 16 a Bot 02 se 14. Shoda 334 kontrol tabulky. Zkontrolován záběr u turbíny, pořadí a vítěz v 1920 × 1080.
- **Čtyři klienti, čtyři boti.** Přímý běh na úrovni 4 měl průměrné RTT 19,43 ms. Se simulací na úrovni 5 dosáhlo průměrné RTT 96,72 ms. Z 62 734 paketů ztraceno 629 (1,00 %), 566 zduplikováno, 878 dodatečně zpožděno. Nastaveno nejméně 40 ms v každém směru, průměr jedním směrem 46,93 ms. Největší datagram 1 136 B. V obou bězích se připojili další hráči za hry, druhý klient skončil a nahradil ho nový proces se stejnou identitou a zachovanou bilancí včetně započítané smrti. Souhlasilo 277 přímých a 278 zpožděných kontrol tabulky ve shodném kroku včetně úrovní, skóre, fragů a smrtí. Osm řádků bylo čitelných v 960 × 540.
- **Zrychlené běhy** se třemi a se sedmi boty po jednom kole pro každou z pěti obtížností. Všech deset opakovaných zkoušek prošlo, všechny postavy navštívily všechna tři patra, minimální rozsah byl 6,76 m za 6 s a 9,82 m za 12 s. Ve hrách se třemi boty zaznamenal server postupně 51, 77, 95, 110 a 128 fragů celkem. Dokládá to rozdílné chování, vyvážení vůči lidem je třeba posoudit při hraní.
- **Jeden a sedm soupeřů.** Proti jedinému botovi úrovně 2 může být začátek klidný. V krátké 65s zkoušce bot nevystřelil, při samostatném tříminutovém běhu skončilo měření za stavu 2 ku 2, bot navštívil všechna patra a sebral 13 předmětů. Se sedmi boty úrovně 1 se shodlo všech 66 odečtů sestavy a skóre. Pro svižnější start doporučuji výchozí tři boty.

### Deset minut v reálném čase

Jeden samostatný automatizovaný klient a tři boti úrovně 3. Server i klient v UE bez vykreslení. Pro tuto vytrvalostní zkoušku a izolované zrychlené běhy byl limit zvýšen na 1 000 bodů, aby kolo neskončilo před uplynutím času. Běžné spuštění ponechává 25. Od začátku aktivní hry po výsledky uběhlo podle hodin serveru **599,994 s**, přesně **36 000 kroků**. Shoda skóre ve všech 602 srovnáních včetně výsledků, průměrné RTT 20,0 ms ze 300 měření. Klient skončil s 35 body a 32 úmrtími.

| Bot | Body / úmrtí | Sběry | Lékárny při ústupu | W3 nahoře | Příkazy ke skoku | Zásahy navigační pojistky | Nejmenší rozsah za 6 s / 12 s |
|---|---:|---:|---:|---:|---:|---:|---:|
| 02 | 38 / 37 | 68 | 10 | 8 | 55 | 31 | 8,08 / 14,22 m |
| 03 | 34 / 33 | 79 | 19 | 8 | 53 | 21 | 9,44 / 18,01 m |
| 04 | 36 / 41 | 53 | 5 | 4 | 51 | 24 | 7,61 / 15,74 m |

Každý bot měl 2 400 vzorků. Kontrola zahrnula dohromady 3 737 šestisekundových a 1 924 dvanáctisekundových úseků, žádný pod prahem. Každý bot byl na podlahách 0, 4 i 8 m, sebral lékárnu při ústupu a Vřeteno na ochozu. Běh neohlásil spuštění palby bez viditelnosti cíle ani před uplynutím reakce.

### Další kontroly a meze

- 22 kontrol dat v Pythonu. V UE prošel `BotLayers` včetně ústupu při nízkém zdraví, souběžného míření a úskoku, reakce, zákazu palby po ztrátě výhledu, úniku, překladu skoku a shodné pózy člověka a bota bez zpětného vlivu na vstup. Play načetlo 37 těles a devět startů, prošlo 40 kontrol kláves. Pro editor byl použit jazyk procesu en-US jako v [kontrolách 0.4](Classic.md).
- Sestavená hra i vrchní spouštěcí EXE prošly 1 033 kontrolami pohybu, v samostatné zkoušce vstupů nula chyb a aktivní zvuk. Řízené kroky 60, 120 a 240 Hz daly skok 5,60 m, vrchol 1,225 m a let Pístem 1,0833 s. Samostatné vykreslení tréninku mimo obrazovku v 1920 × 1080 dosáhlo při odpovídajících limitech 60,00, 120,00 a 240,00 FPS. Jde o výsledky místní sestavy.
- Spouštěcí skript v režimu `-Verify` prošel pro Host, dvě a čtyři okna, výchozí tři boty a volby 2, 4, 2. Při kontrole běží okna mimo obrazovku. Hra bez botů prošla se čtyřmi klienty přímo a s osmi při ztrátách (854 z 85 465 paketů, průměrné RTT 101,1 ms, maximum 1 136 B). Zahrnuje odmítnutí devátého, umělou zátěž 128 projektilů a 16 zón, obnovení hry po výpadku, remízu i návrat do dalšího kola. Samostatná zkouška přerušení potvrdila stejný snímek 778 při pozastavení i pokračování.
- Arzenál prošel 35 scénáři včetně obnovy 16 stanovišť se ztrátami i s přímým vykreslením. V prvním souběžném vykresleném běhu chyběl v protokolu záznam okamžité korekce o 25 cm, ačkoli konečná odchylka byla nula. Při opakování beze změny hry i podmínek kontroly zaznamenán celý průběh včetně 25,0 cm a následných 0,000 cm. Při velké souběžné zátěži tak může tento starší test vyžadovat opakování.
- Fyzické počítače v LAN, skutečná vzdálená síť, ovladač v ruce, poslech a vyvážení proti lidskému hráči zůstávají neověřené. Boti nemají týmové role, řetězené skoky ani navigační zkratky vlastním odrazem.
