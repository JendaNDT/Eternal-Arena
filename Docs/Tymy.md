# Příliv 0.6 • týmy a nabídka

[Spuštění, sestavení a všechny klávesy](../README.md) · [Pravidla v datech](../Design/Classic.json) · [Boti](Boti.md) · [Plán](Plan.md)

## První zápas

Otevři `Windows\EternalArena.exe`. **Enter** spustí Týmový souboj na Přílivu. Hraješ s jedním botem proti dvěma, všichni tři boti mají obtížnost 3 z 5. Na horní liště hledej **TY**. Tab ukáže spoluhráče a soupeře. Protivníky lze rozeznat i podle tvaru značky. Značka se nezobrazuje přes zeď. Pod **O mapě** jsou tři tipy na zbraně pro jednotlivá patra. V této sestavě je hratelný jen Příliv.

| Volba | Co udělá |
|---|---|
| Na tomto PC | Založí místní hru s 0–7 boty. Bez botů můžeš v rozcvičení volně zkoušet zbraně. |
| Založit LAN | Zkontroluj vlastní privátní IPv4. Lze zvolit 0–6 botů, zbude místo pro dalšího člověka. Adresu a kód najdeš po startu pod Esc. |
| Připojit se | Na druhém PC zvol Domácí LAN, zadej svou adresu, adresu hostitele a 12 číslic. Pro druhé okno na stejném PC použij Na tomto PC a hostitele v místním režimu. Režim i obsazení přebíráš od serveru. |
| Trénink | Spustí samostatný pohybový trénink s devíti starty. R a čísla nemohou v zápase přemístit hráče. |
| Esc | Nejprve zavře nápovědu. Potom nabídne pokračování, návrat do hlavní nabídky a konec hry. V tréninku se čas zastaví. Zápas při otevřené nabídce pokračuje. |

Pro LAN použij na všech počítačích stejnou verzi v důvěryhodné privátní síti se shodnými prvními třemi čísly IPv4. Hra otevře UDP 28742 na vybrané adrese až po potvrzení hostitelem. Místní režim používá pouze loopback. Při chybě adresy nebo obsazeném portu lze volbu opravit. Kód omezuje náhodné připojení. Provoz je nešifrovaný. Nabídka nemění firewall ani směrovač.

**Návrat hostitele do nabídky ukončí relaci pro všechny.** Hostování je součástí tohoto procesu. Připojený hráč může odejít samostatně. Při výpadku se klient pokouší o obnovu. Při ručním návratu na stejném počítači nech otevřené původní okno hosta i klienta. Klient v místním režimu má identitu po dobu procesu. V LAN se používá místní identita pozice 1. Uvolnění účastníka v rozehraném kole ponechá jeho místo rezervované 30 sekund. Výsledky kola se zachovají i při odchodu.

## Pravidla Team Deathmatch

**Vlna** má modrý kruh a přednost na západních startech S1, S2, S9, S10, S11, S12 a S13. **Žár** má oranžový trojúhelník a východní starty S3 až S8 a S14. Při startu i po smrti zůstávají minimálně 2 metry mezi středy hráčů. Server kontroluje průchodnost kapsle, vzdálenost a výhled soupeřů, projektily, zóny i nedávno použitá místa. Když není volný domácí start, smí použít druhou stranu. Při úplném obsazení hledání zopakuje. Návrat po smrti trvá běžně 2 s. Krátká ochrana skončí nejpozději po 0,9 s.

- Server přidělí menší tým. Při shodě upřednostní dřívější tým vracejícího se hráče, jinak vyrovnává i počty lidí nebo botů. Na začátku kola rozdělí nejprve lidi, potom boty.
- Pokud je po odchodu rozdíl větší než jeden hráč, přemístí do druhého týmu přednostně bota. Bez bota zvolí hráče s nejvyšším pořadovým číslem. Zůstává mu pozice, zdraví, inventář i osobní body. Zruší se staré střely, zóna, zásluhy za předchozí zásah a čekající vstupy. Také při návratu do jiné strany nemohou staré střely nebo zásluhy přejít na nový tým.
- Spojencem projde přímá střelba i letící projektil. Výbuch, zóna ani tlaková vlna ho nezraní a vlna ho neodhodí. Vlastní poškození zůstává. Boti vnímají jako cíle pouze viditelné protivníky. Vyrábějí stejný vstup jako dříve. Pravidla pohybu, výzbroj, startovní výbava a stanoviště se nemění.
- Vyřazení přidá bod hráči i týmu. Vlastní smrt včetně odchodu živého hráče během boje odečte po bodu. Pokud v posledních 4 s zasáhl oběť soupeř, získá místo toho frag on a bod jeho tým. Týmové body se účtují v okamžiku události. Při odchodu nebo přesunu hráče se jeho předchozí body mezi týmy nestěhují. Součet současných členů se proto může od týmového výsledku lišit.
- Po rozcvičení následuje osm sekund odpočtu s novými starty v posledních třech sekundách. Vyhrává tým s 35 body nebo s náskokem po 10 minutách. Počítají se všechny události rozhodujícího kroku. Při shodě rozhodne první náskok v prodloužení, po dalších 90 s shody je vítězství společné. Výsledky trvají 12 s. Příchozí v prodloužení nebo ve výsledcích nastoupí v dalším kole. Každý proti všem zůstává na 25 bodech.

## Uspořádání kódu

[Harbor.cpp](../Source/EternalArena/Harbor.cpp) spravuje vstup, změny obrazovek a životnost hry. [HarborView.cpp](../Source/EternalArena/HarborView.cpp) kreslí nabídku nad skutečnou scénou. Hostitel vytváří místní autoritativní instanci a vlastního klienta, který také komunikuje přes UDP. Při návratu se odstraní vizuální objekty zápasu a zavřou se sockety. Samostatný server může dál běžet s `-DuelHost -TeamPlay`. Editor Play spouští trénink. Pro nabídku použij samostatnou hru nebo `-game`.

[Classic.cpp](../Source/EternalArena/Classic.cpp) řídí rozdělení, změny týmů a výsledek po kroku. [Combat.cpp](../Source/EternalArena/Combat.cpp) řeší start, kolize a zásluhy. [BotServer.cpp](../Source/EternalArena/BotServer.cpp) filtruje spojence před předáním vjemů taktice. Rozhodování, překlad vstupů a vizuální stav pohybu zůstávají oddělené.

[ArenaWire.cpp](../Source/EternalArena/ArenaWire.cpp) přenáší v každém plném přehledu příznak režimu, dvě týmová skóre a dva bity pro stranu každé ze 16 interních pozic. Aktivních je nejvýše osm. Do protokolu `0x45410601` klient neposílá vlastní volbu týmu ani body. Server počítá 60 kroků za sekundu. Přehled včetně hlavičky má 1 144 B z povolených 1 200 B.

## Protokol ověření Win64 Development, UE 5.9.0

Testy běžely na jednom PC. Každý síťový klient je samostatný proces hry s automatickými vstupy. Boti běží přímo v autoritativní simulaci. Scénáře s více klienty používají samostatný server. Průchod nabídkou ověřuje také hostitele uvnitř procesu hráče. Všechny přenosy proběhly přes loopback.

### Týmové zápasy do konce kola

Čtyři klienti a čtyři boti obtížnosti 4 hráli s běžným limitem 35 bodů a 10 minut. Součástí každého běhu je připojení za hry, odmítnutí devátého účastníka, odchod jednoho klienta a nové připojení pod jeho původním číslem. Test porovnává tým, číslo, obtížnost bota, body, fragy a úmrtí s konkrétním krokem serveru a vyžaduje shodu obou skóre i masky vítězů u všech klientů přítomných na konci.

| Běh | Vlna × Žár | Průměrná RTT | Ztraceno / odesláno | Shodné přehledy | Starty doma / celkem |
|---|---:|---:|---:|---:|---:|
| Přímý, vykreslení 1920 × 1080 | 32 × 35 | 13,52 ms | bez simulace | 1 049 | 81 / 81 |
| Zhoršený | 31 × 35 | 105,99 ms | 1 636 / 163 472 | 774 | 79 / 79 |
| Přímý po úpravě měření | 32 × 35 | 11,06 ms | bez simulace | 788 | 81 / 81 |
| Zhoršený po úpravě měření | 35 × 30 | 105,77 ms | 1 486 / 148 521 | 694 | 78 / 78 |

RTT je doba tam a zpět. Zhoršený přenos přidává nejméně 40 ms v každém směru, ztráty okolo 1 %, kopie a další zdržení části paketů. První zhoršený běh v tabulce zaznamenal 1 482 kopií a 2 283 dodatečných zdržení. Opakování přineslo 1 347 kopií a 2 074 dodatečných zdržení. Největší datagram měl 1 144 B. Počty přehledů zahrnují vzorky před odpojením i po návratu. Rozhoduje shoda ve stejném kroku, obraz může být na klientovi opožděný.

Test sleduje polohy botů čtyřikrát za sekundu. V rámci souvislého života označí i přešlapování, pokud úhlopříčka prostoru navštíveného za 6 s klesne pod 3 m nebo za 12 s pod 8 m. V uvedených bězích se žádný takový interval nevyskytl. Navíc proběhla výchozí hra dvou dvojic s jedním klientem a třemi boty po 90 s. Shodovalo se 91 přehledů, všech 14 startů bylo domácích.

### Další kontroly

- [TeamChecks.cpp](../Source/EternalArena/TeamChecks.cpp) ověřil 55 podmínek bez chyby. Zahrnují všech 28 dvojic při úvodním rozmístění, zásahy přes spojence, tlakovou vlnu, výbuch, zónu, vlastní smrt, zásluhu, výměnu fragů ve stejném kroku, limit času, prodloužení, shodu, nový zápas a návrat na jinou stranu. Při kontrole se doplnilo zrušení starých útoků i zásluh po takovém návratu.
- [Test-Harbor.py](../Tools/Test-Harbor.py) prošel v 1920 × 1080 a 960 × 540. V zabalené hře prošla volba myší a klávesami, karta mapy, odmítnutí neplatné IPv4 bez založení LAN, start týmů, pořadí, odchod, nové založení hry každý proti všem, trénink a ukončení. Druhé okno se připojilo, odešlo a vrátilo pod číslem 5. Vykreslené snímky nabídky, zápasu a tabulky byly zkontrolovány vizuálně.
- Každý proti všem prošel s osmi samostatnými klienty při ztrátách (863 z 86 392 paketů, průměrná RTT 106,3 ms). Další běh jednoho klienta se třemi boty po 65 s dal 66 shodných přehledů. Prošly také ověřovací režimy spouštěčů Host, Souboj, Ctyri, Host se třemi boty a vlastní nastavení dvou oken se čtyřmi boty.
- Zkouška arzenálu prošla přímo i se ztrátami, pokaždé 35 scénářů a 16 obnov stanovišť. Průměrná RTT byla 12,5 a 106,2 ms. Při dřívějším běhu se v testu ztratil záznam korekce mezi dvěma aktualizacemi během snímku. Měření nyní probíhá při každém zpracování stavu. Původní podmínka zůstala zachována. Obě opakování doložila vnesenou odchylku 25 cm, korekci 25 cm a konečný rozdíl 0 cm.
- Prošlo 22 kontrol dat v Pythonu, testy UE BotLayers a EditorPlay včetně 40 kontrol klávesnice, 1 033 kontrol pohybu i test herních vstupů. Při řízených krocích 60/120/240 Hz vyšel skok 5,60 m, vrchol 1,225 m a odraz na ochoz 1,0833 s. Samostatné vykreslení tréninku mimo obrazovku v 1920 × 1080 při odpovídajících limitech dosáhlo 60,00 / 120,00 / 239,98 FPS. Jde o výsledek na jednom počítači, výkon plné arény se může lišit.

**Meze ověření.** Hra byla sestavena z čistého exportu souborů z Gitu. Běhy s vykreslením používají obraz mimo viditelnou plochu. Test nabídky předává klávesy a kliknutí hráčskému ovladači v UE a zadává polohu ukazatele uvnitř testovacího procesu. Fyzickou myš, gamepad, dvě různá zařízení, skutečnou LAN a subjektivní vyvážení týmů musí ověřit hraní s lidmi.

## Opakování

Po [sestavení podle návodu](../README.md) spusť z kořene projektu v PowerShellu 7. Použij Python bez přepínače `-O`, aby fungovaly kontroly. Skripty vytvářejí samostatné protokoly pod `Generated`. Čísla skóre, čas, počty paketů a chování botů se mezi zápasy liší.

```powershell
$win = (Resolve-Path .\Artifacts\Windows).Path
$game = "$win\EternalArena\Binaries\Win64\EternalArena.exe"
python -B -m unittest discover -s Tools
python -B Tools/Test-Harbor.py "$win\EternalArena.exe" --pair
python -B Tools/Test-Harbor.py $game --small
$teams = @('--teams','--clients','4','--bots','4','--level','4','--rejoin','--complete')
python -B Tools/Test-Bots.py $game @teams --render
python -B Tools/Test-Bots.py $game @teams
python -B Tools/Test-Bots.py $game @teams --impaired
python -B Tools/Test-Bots.py $game --teams --bots 3 --level 3 --seconds 90 --render --split
python -B Tools/Test-Bots.py $game --bots 3 --level 3 --seconds 65
python -B Tools/Test-Classic.py $game --players 8 --impaired
python -B Tools/Test-Duel.py $game
python -B Tools/Test-Duel.py $game --impaired
& .\Tools\Test-Priliv.ps1 -Game $game -Measure
& "$win\Priliv.ps1" -Mode Souboj -Verify
```

V editoru odpovídají kontrolám automatizační testy `EternalArena.Priliv.BotLayers` a `EternalArena.Priliv.EditorPlay`. Diagnostika týmových pravidel vyžaduje samostatný lokální testovací proces v režimu bez obsluhy a spouští se před čtením sítě. V běžné hře ji účastník přes síť vyvolat nemůže.
