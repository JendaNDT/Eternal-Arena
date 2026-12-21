# Classic Deathmatch • Příliv 0.4

[Spuštění, pravidla a ovládání](../README.md) · [Arzenál](Arsenal.md) · [Další verze](Plan.md)

Verze 0.4 je určená pro 2–8 živých hráčů, na jednom PC případně jen pro sběr a střelbu v rozcvičení. Všichni mají stejné pohybové parametry, 100 zdraví, nulové brnění a Sponu. Devět individuálních tréninkových startů zůstává oddělených. Schopnosti se v Classic nepoužívají.

## Kolo

[Pravidla v datech](../Design/Classic.json) se při sestavení přibalí k mapě a [server](../Source/EternalArena/Classic.cpp) je načte při startu. Všechny herní časy počítá po krocích 1/60 s. Pauza při ztrátě hráče používá skutečný čas. V novém kole se vynulují výsledky, zmizí staré střely a zóny a obnoví se životy i všech 16 stanovišť.

| Fáze | Rozhodnutí serveru |
|---|---|
| Rozcvičení | Volná střelba bez bodů. Po potvrzení druhého hráče začne odpočet. |
| Odpočet 8 s | Při ztrátě druhého hráče návrat do rozcvičení. Poslední 3 s jsou všichni na čerstvých startech se zamčeným vstupem. |
| Boj | 25 bodů nebo 600 s. Příchozí má nulu. Vyřazení +1, vlastní smrt −1. Zásah či odstrčení v posledních 4 s před vlastní smrtí připíše bod poslednímu útočníkovi. |
| Shoda | Po dokončení všech zásahů kroku rozhodne jediný lídr. Při shodě na čele zůstává výbava a běží až 90 s navíc. Všichni pokračují do prvního samostatného vedení. Potom případně sdílená výhra. |
| Výsledky | Body a vítězové se uzamknou na 12 s. Následuje nové rozcvičení. Noví hráči v prodloužení a výsledcích čekají na další kolo. |
| Přerušení | Pod dvěma účastníky se zastaví boj i herní časovače. Po návratu proběhnou 3 s přípravy. Po vypršení 30 s čekání končí kolo bez vítěze. |

Odchozí živý hráč v boji zaznamená smrt. Už vystřelené střely pokračují s původním vlastníkem. Jeho body zůstávají evidované do konce kola, ve volbě vítěze se počítají přítomní účastníci. Pro návrat server rezervuje místo na 30 s. Při návratu do běžícího boje získá hráč nový život a své výsledky. Při přidělení místa jiné identitě se nepřevedou žádné staré zásahy, střely ani zóny.

Spouštěče používají číslo místního okna jako volbu soukromé náhodné identity v místní složce aplikace pro daného uživatele Windows. Ve hře se zobrazuje pouze číslo přidělené serverem. Při výpadku delším než 5 s server uvolní spojení. Běžící klient po 6 s bez odpovědi vyžádá novou relaci. Jedna identita může mít jen jedno současné připojení. Síť je určena pro důvěryhodné prostředí. Kód místnosti a místní identita neposkytují šifrování ani ověření uživatelským účtem.

## Přenos

[Definice](../Source/EternalArena/Duel.h) · [Zápis a čtení paketů](../Source/EternalArena/ArenaWire.cpp) · [Relace, vstupy a korekce](../Source/EternalArena/Duel.cpp)

Protokol `0x45410401` používá vlastní binární záznamy pro shodné sestavení Win64. Aplikační limit 1 200 B zahrnuje hlavičku hry. IP a UDP hlavičky jsou mimo tato čísla. Velikost omezuje překladová kontrola i kontrola při vysílání. Vnitřní pole mají kapacitu pro 16 hráčů, 128 projektilů a 16 zón. Přijetí do zápasu je omezeno na 8.

| Datagram | Obsah a obnova |
|---|---|
| Vstup | Čtyři poslední záměry s číslem života a pořadím. Server kontroluje rozsahy, duplicity, vlastnictví zbraně, rychlost střelby a zásoby. Za krok spotřebuje nejvýše jeden záměr na hráče. |
| Hráči | Samostatný úplný snímek každým krokem. Obsahuje i čas, výsledek, stav a generaci 16 stojanů. Pozice v krocích 0,25 cm, rychlost 0,25 cm/s, rotace 0,01°. Vlastní klient navíc dostane přesný stav integrace pro přehrání nepotvrzených vstupů. |
| Projektily a zóny | Až čtyři stránky po 40 pozicích. Klient sestaví vždy celý snímek stejného kroku. Po ztrátě stránky zůstane do dalšího úplného snímku předchozí obraz. Hitscan, let, škody i konec zóny vyhodnocuje server. |
| Události | Nejvýše 56 efektů v dávce, opakování do potvrzení, deduplikace podle pořadí. Při zaplnění historie 512 událostí se zapíše varování a přeskočí nejstarší efekty. Skóre, život a výbava vycházejí z plného snímku. |
| Odmítnutí | Při obsazení všech míst dostane klient odpověď a zobrazí důvod. |

Přenos rozlišuje relaci serveru, výzvu klienta, přidělený klíč spojení, místo, generaci arény, číslo síťového kroku a krok simulace. Při pauze síťové kroky pokračují. Změna života ruší staré vstupy. Změna generace zahodí předchozí stránky, vyrovnávací paměť a staré efekty. Zásahy paprsků používají historii kapslí, vybírají první cíl před překážkou a sčítají vějíř zvlášť za každého zasaženého. Projektily kontrolují celý úsek, vlna a výbuch mohou zasáhnout víc hráčů. Zóna eviduje zásah každého místa samostatně.


## Jak zkoušky zopakovat

Z kořene čistého klonu nejprve sestav Win64 Development a zkopíruj spouštěče podle [README](../README.md#sestavení-z-čistého-klonu). Následující příkazy používají PowerShell 7 a Python 3 se standardní knihovnou a zapnutými kontrolami `assert`. Proměnné `$ue` a `$p` jsou stejné jako při sestavení. Pro hotovou sestavu změň jen cestu `$win`. Použij vnitřní binární soubor hry.

```powershell
$win = (Resolve-Path .\Artifacts\Windows).Path
$game = Join-Path $win 'EternalArena\Binaries\Win64\EternalArena.exe'

python -B -m unittest discover -s Tools
& .\Tools\Test-Priliv.ps1 -Game $game -Measure
& "$ue\Binaries\Win64\UnrealEditor-Cmd.exe" $p /Game/Maps/L_Priliv -NoMessaging -RenderOffscreen -unattended -nosplash -nop4 -NoLiveCoding -NoSound -stdout '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=Automation RunTests EternalArena.Priliv.EditorPlay;Quit' '-TestExit=Automation Test Queue Empty'

foreach ($mode in 'Host','Souboj','Ctyri') {
    & "$win\Priliv.ps1" -Mode $mode -Verify
}
python -B Tools/Test-Duel.py "$game" --solo
python -B Tools/Test-Duel.py "$game" --normal
python -B Tools/Test-Duel.py "$game" --render --split
python -B Tools/Test-Duel.py "$game" --impaired
python -B Tools/Test-Classic.py "$game" --players 4 --render --split
python -B Tools/Test-Classic.py "$game" --players 4 --impaired
python -B Tools/Test-Classic.py "$game" --players 8 --render
python -B Tools/Test-Classic.py "$game" --players 8 --impaired
python -B Tools/Test-Classic.py "$game" --players 8 --impaired --render --split
python -B Tools/Test-Classic.py "$game" --outage
python -B Tools/Test-Classic.py "$game" --duration
```

[Zkouška zápasu](../Tools/Test-Classic.py) vypíše jako první řádek složku s logy procesů v `Generated`. Každý běh používá vlastní místní port. Hledej `CLASSIC PASS`, `OUTAGE PASS` a `DURATION PASS`. Ve zkouškách se ztrátami řádek `WIRE` udává počty paketů a nejvyšší velikosti v pořadí vstup, hráči, svět, efekty, odmítnutí. [Zkouška zbraní](../Tools/Test-Duel.py) končí řádky `ARSENAL PASS` a `DUEL PASS`. Samostatný sběr končí `SOLO PASS`. Spouštěče zapisují výsledky režimu `-Verify` do složek `EternalArena/Saved/Launch-*` v sestavě. Při chybě zastav vyhodnocení a podívej se na příslušný log.

## Výsledky 0.4 na Windows

Z čistého klonu zdrojů `3f7f831` se sestavil editor i samostatná hra v UE 5.9.0. Sestavení, příprava mapy L_Priliv do balíku a archivace Win64 prošly s kódem 0. Po této revizi se měnila jen dokumentace.

### Stejný zápas na všech klientech

V každém běhu fungoval samostatný autoritativní proces a čtyři nebo osm dalších procesů hry. V přímých bězích se vykreslovali první dva klienti mimo obrazovku, ve čtveřici při 960 × 540, v osmi při 1920 × 1080. Ostatní běželi bez vykreslování. V obou simulacích v tabulce byly všechny procesy bez grafiky. Klienti dostávali automatické vstupy. Celá komunikace běžela po místní smyčce IPv4.

| Klienti | Přenos | RTT min. / průměr / max. v ms | Ztraceno / celkem | Duplikáty | Dodatečně zpožděné | Vrchol dvou salv Hřebenu |
|---|---|---|---|---|---|---|
| 4 | Přímo | 8,4 / 10,5 / 16,7 | bez simulátoru | — | — | 22 z 24 střel |
| 4 | Simulace | 101,5 / 103,8 / 107,1 | 381 / 37 982 | 343 | 533 | 22 z 24 střel |
| 8 | Přímo | 8,4 / 12,6 / 16,7 | bez simulátoru | — | — | 46 ze 48 střel |
| 8 | Simulace | 103,6 / 107,2 / 112,5 | 881 / 88 000 | 796 | 1 231 | 46 ze 48 střel |

RTT je doba tam a zpět. Tabulka shrnuje vyhlazené hodnoty odečtené serverem jednou pro každého hráče po salvách. Simulátor v obou směrech přidával nejméně 40 ms, vybrané pakety zdržel o dalších 34 ms a posílal i opožděné kopie. Průměrná doba ve frontě byla 46,80 a 46,74 ms. Síť mimo tento počítač se nepoužila.

Při opakování s osmi hráči, simulací a dvěma vykreslovanými okny při 960 × 540 vypadlo 865 z 86 431 paketů. Průměrná RTT dosáhla 106,4 ms. V okně zůstaly čitelné i výsledky se dvěma vítězi a všemi osmi řádky.

V každém běhu osmi hráčů každý vystřelil dvakrát po třech střelách. Server zaznamenal vznik všech 48. Počet současně letících střel se mění s dobou letu a příjezdem vstupů. V samostatné zátěžové fázi obdržel každý klient celý snímek 128 projektilů a 16 zón ze serverem připravené situace. Kontrola uvnitř serveru obsadila 16 datových míst a vytvořila 96 střel dvěma salvami Hřebenu z každého místa. Zbytek do 128 doplnila testovací data. V běžném zápase se devátému klientovi zobrazí odmítnutí.

| Přenos včetně herní hlavičky | Nejvíc zachyceno při 8 klientech | Mez ověřená v kódu či plným zápisem |
|---|---:|---:|
| Vstup | 144 B | 144 B |
| Hráči, čas a stanoviště | 1 136 B | 1 136 B |
| Jedna stránka světa | 1 028 B | 1 028 B |
| Události | 316 B | 1 156 B |
| Odmítnutí | 32 B | 32 B |

Plná dávka 56 událostí se měřila v zapisovači bez odeslání. Všechny datagramy v simulátoru prošly kontrolou 1 200 B. Nejmenší naměřená vzdálenost mezi starty v kontrolovaném rozestavení činila 27,46 m pro čtyři a 12,81 m pro osm hráčů. Výběr ze 14 startů zohledňuje vzdálenost, výhled, poslední použití, místo smrti a blízké střely a zóny. Při chybějícím průchozím místě se pokus o spawn opakuje.

### Skóre, čas a výpadky

- [Scénáře zápasu](../Source/EternalArena/MatchTrials.cpp) používají řízené výchozí pozice a skóre. Urychlují čas do limitu i některé další fáze. Zkoušejí zrušení odpočtu, společný start, vstup během hry, shodný stav všech osmi hráčů se samotnou Sponou a odmítnutí devátého připojení. Čísla hráčů označují identity přidělené v průběhu běhu serveru, takže po odchodu může v řadě čísel vzniknout mezera.
- Všechny čtyři i všech osm instancí potvrdily stejné vítěze čtyř navazujících kol. První skončilo 25. bodem, druhé sdílenou výhrou po prodloužení, třetí vypršením času s jediným lídrem, čtvrté změnou vedení v prodloužení. Při dalším odchodu bez návratu zápas skončil bez vítěze a začalo rozcvičení. Zvlášť proběhla současná výměna posledních zásahů při 24 bodech na obou stranách. Výsledek 25 ku 25 vyvolal prodloužení.
- Server potvrdil jeden zásah prvního cíle v řadě, tři cíle tlakové vlny, přímý zásah raketou i poškození dvou dalších hráčů výbuchem a právě jeden zásah zóny na každého ze tří protivníků. Ověřil také připsání poslednímu útočníkovi při přesně 240 krocích a ztrátu vlastního bodu při 241.
- Po řízeném odchodu a novém připojení zůstalo hráči 7 bodů a jedna smrt. Vrátil se se 100 zdraví a Sponou. V samostatné zkoušce `--outage` se zablokovaly oba směry přenosu jednoho klienta na přibližně 7 s. Klient se připojil sám. Za odchod bez zásahu měl −1 bod a jednu smrt. Herní krok zůstal na 800 během 132 síťových kroků čekání i dalších 180 kroků přípravy. Boj pokračoval se zbývajícími 35 694 kroky.
- Zkouška s nezkrácenými časy na běžném serveru prošla od dvou připravených hráčů přes 480 kroků odpočtu, 36 000 kroků zápasu a 5 400 kroků prodloužení po 720 kroků výsledků. Klienti v tomto časovém testu nestříleli. Třetí přišel během prodloužení, čekal do konce sdílené výhry a v rozcvičení byli tři. Limit 25 bodů se zkoušel odděleně v připraveném stavu s 24 body.

### Starší funkce

- Regrese arzenálu v obou bězích prošla všemi 35 scénáři. Ověřila osm režimů, odraz kotouče, přímou a plošnou škodu, překážky, vyhodnocení z historie poloh, ochranu života, rozdělení škody mezi zdraví a brnění, výběr zbraní, souběh u stojanu, sběr ve správném patře a obnovu všech 16 stanovišť. Průměrná RTT činila 12,9 ms přímo a 105,9 ms se simulací. Po umělé chybě 25 cm byla v klidu odchylka 0,000 cm. Při simulaci viděl druhý klient vrchol skoku ve výšce 122,4 cm a odraz Pístem 525,5 cm nad nástupem.
- Na běžném serveru se klient s chybným kódem nepřipojil. Dva další prošli vstupní zkouškou pohybu, skoku, nápovědy, čísel, blokování tréninkových zkratek a palby. V samostatném rozcvičení hráč doběhl na W2, sebral Píst a po obou režimech mu zbylo 5 z 8 náloží. V režimu ověření spouštěče Host doběhl hráč z S8 na W3 a po obou režimech zbyly 2 z 5 nábojů Vřetena. Ověření Host, Souboj i Ctyri skončilo `LAUNCH PASS`.
- Prošlo 18 offline testů a všech 1 033 kontrol tréninku v sestavě. Řízené časové kroky 60, 120 a 240 Hz daly stejný vrchol 122,5 cm, délku 5,60 m, dopad za mezerou R1 a let na W3 za 1,0833 s. Spuštění přes hlavní `Windows/EternalArena.exe` rovněž načetlo L_Priliv a prošlo všemi 1 033 kontrolami. Samostatná kontrola kláves skončila s nulou chyb a aktivním zvukem.
- Při vykreslování tréninku mimo obrazovku v rozlišení 1920 × 1080 dosáhla místní sestava při limitech 60, 120 a 240 FPS průměrně 60,00 / 120,00 / 239,99 FPS. Devadesátý pátý percentil doby snímku byl 16,715 / 8,360 / 4,188 ms. Tyto hodnoty platí pro trénink v jednom procesu.
- [EditorPlay](../Source/EternalArena/EditorTrial.cpp) prošel v čistém klonu i hlavním projektu. Ověřil mapu s 37 tělesy, nástup, dopad na W3 a 40 vstupů přes Slate včetně české horní řady, numerického bloku, F1 a H. V protokolu při startu editoru s `cs-CZ` se před načtením mapy objevila dvě hlášení `Condition failed`. Podrobný výpis `-LogCmds="LogAutomationTest Verbose"` je přiřadil vestavěnému testu UE `FStructuredLogFormatTest`. V kontrolním běhu s `-NoSaveConfig -culture=en-US` tento test prošel. V obou případech skončil test hry výsledkem `Success` a proces kódem 0. Samostatná hra tyto chyby nevykázala.

### Meze ověření

Síťové zkoušky běžely s vypnutým zvukem. U vykreslených klientů byly zkontrolovány pohledy na soupeře, pořadí, odpočet, výsledky a nápověda. Zbývá lidské posouzení zvuku a odezvy ovládání, fyzický ovladač XInput a souboj na více samostatných počítačích v LAN. Testovací režimy s řízeným rozestavením vyžadují zvláštní spuštění vývojové sestavy na místní smyčce a shodný režim serveru. Z běžně připojeného klienta je nelze zapnout.
