# Příliv 0.3 • Zbraně a předměty

[Spuštění a ovládání](../README.md) · [Plán a souřadnice](../Design/Priliv.json) · [Síťový základ 0.2](Duel.md)

**Host.cmd** otevře arénu i pro jednoho hráče. Seber zbraň průchodem přes stojan, potom ji vyber číslem. Přepnutí trvá 0,30 s a nezkrátí delší prodlevu předchozího výstřelu. Q, kolečko a Y na ovladači procházejí získané zbraně. Prázdná zbraň zůstává v inventáři. Jedničkou se vždy vrátíš ke Sponě.

## Osm režimů

Levé tlačítko můžeš držet, pravé spouští jednotlivé výstřely. Cena je v nábojích dané zbraně. Údaje o poškození platí před brněním.

| Zbraň | Režim | Účinek | Cena | Prodleva |
|---|---|---|---:|---:|
| 1 Spona | A | Přímý zásah 14, do 48 m | 0 | 0,12 s |
| | B | Kotouč 38, 25 m/s, 1,6 s, jeden odraz od stěny | 0 | 0,65 s |
| 2 Píst | A | Střela 32 m/s, 2 s. Přímo 76 nebo exploze do 3,5 m, až 60 soupeři a 30 sobě | 1 | 0,82 s |
| | B | Vlna do 6 m v kuželu ±30°, 18 a odhoz. Na zemi při míření dolů od 55° přejde ve vlastní odraz za 8 zdraví | 2 | 0,95 s |
| 3 Hřeben | A | 9 × 11 do 24 m. Střed a osm paprsků po 45° na kuželu s poloúhlem 5° | 1 | 0,75 s |
| | B | Tři střely po 35 pod úhly −8°, 0°, +8°. Rychlost 16 m/s, doba letu 1,2 s | 2 | 1,05 s |
| 4 Vřeteno | A | Přímý zásah 70 do 80 m. Stopa ve vzduchu 0,35 s | 1 | 1,10 s |
| | B | Šipka 40 m/s, nejdéle 1 s. Přímo 40, nebo na povrchu zóna o poloměru 2,5 m na 1,4 s | 2 | 1,35 s |

Zóna testuje vzdálenost ke středu kapsle a volný výhled. Při vzniku i při pozdějším vstupu může odebrat 40 pouze jednou, včetně návratu. Nová zóna stejného střelce nahrazuje předchozí. Přímý zásah šipkou zónu nezaloží. Kryt zastavuje také výbuch, vlnu a jednotlivé paprsky. Projektily testují celý úsek svého pohybu v každém kroku.

**Příklad s brněním.** Všech devět paprsků Hřebenu dává dohromady 99. Z 75 brnění se spotřebuje 49, zůstane 26. Ze 100 zdraví zbývá 50. U tří samostatných střel B se brnění počítá pro každou zvlášť. Vlastní odraz Pístem vyžaduje více než 8 zdraví a brnění obchází.

## Kde co leží

Souřadnice jsou v metrech od severozápadu mapy směrem na východ, jih a nahoru. Pořadí zásob u zbraní je první sebrání / další dávka / maximum.

| Stojan | Pozice (x / y / z) | Obsah | Obnova |
|---|---|---|---:|
| W1, W2 | 61 / 28 / 4 · 10 / 9 / 4 | Píst 8 / +4 / 16 | 20 s |
| W3 | 46,5 / 28 / 8 | Vřeteno 5 / +2 / 10 | 20 s |
| W4, W5 | 10 / 47 / 4 · 36 / 16 / 0 | Hřeben 10 / +5 / 20 | 20 s |
| B1 | 26 / 28 / 0 | +50 brnění do 75 | 30 s |
| B2, B3 | 51 / 48 / 4 · 7 / 13 / 4 | +25 brnění do 75 | 20 s |
| H1, H2 | 27 / 47 / 4 · 41 / 4 / 4 | +25 zdraví do 100 | 15 s |
| H3, H4 | 63 / 18 / 4 · 23 / 36 / 0 | +25 zdraví do 100 | 15 s |
| M1, M2 | 31 / 53 / 4 · 28 / 3 / 4 | Jedna dávka do každé vlastněné zbraně s omezenou municí | 12 s |
| M3, M4 | 37 / 37 / 0 · 9 / 35 / 4 | Stejná dávka jako M1 | 12 s |

**Orientace za běhu.** Píst má oranžové tělo, Hřeben zelené hlavně a Vřeteno fialové prstence. Stanoviště po odběru zhasne. V poslední sekundě před obnovou tě do 14 metrů upozorní světlo a tón. Stojan se spotřebuje, jen když hráč něco získá. Návrat po smrti trvá dvě sekundy. Každý život začíná se Sponou, 100 zdraví a 0 brnění. Krátká ochrana skončí nejpozději po 0,9 s, výstřelem, sebráním nebo opuštěním okruhu 3 m.

## Co rozhoduje server

- [Supplies.cpp](../Source/EternalArena/Supplies.cpp) načte pozice a doby obnovy z dat uložených v mapě. Server protne úsek pohybu chodidel s válcem o poloměru 85 cm a výšce ±45 cm. Kontroluje viditelnost a skutečný přínos. Mezi dvěma zájemci rozhodne dřívější vstup během kroku, pak menší vzdálenost a při naprosté shodě los. Jediný vítěz dostane předmět a spustí společné hodiny.
- [Combat.cpp](../Source/EternalArena/Combat.cpp) řeší volbu zbraně, kadenci, historii kapsle cíle pro přímou střelbu, let projektilů, brnění, život a návrat na jeden ze 14 startů. [Duel.cpp](../Source/EternalArena/Duel.cpp) zpracuje pohyb, střely, zóny a odběry při 60 krocích za sekundu. Klient posílá vstupy s číslem života a pořadím. Výsledek střetu i čas obnovení stanoví server.
- [Protokol 0x45410301](../Source/EternalArena/Duel.h) přenáší plný stav v 1 376 bajtech na Win64. Obsahuje oba hráče, až 12 projektilů, dvě zóny, časy návratu a generace všech 16 stanovišť a posledních 12 událostí. Novější snímek nahradí ztracený. Po připojení dostaneš okamžitý stav světa, po odpojení zaniknou vlastní střely a zóna. Obě strany musí používat shodné sestavení.
- [Zobrazení](../Source/EternalArena/DuelView.cpp) a [HUD a zvuky](../Source/EternalArena/Instruments.cpp) využívají předpověď místního pohybu a potvrzené změny zásob. Dostupná munice se přepočítá z potvrzeného stavu a dosud nevyřízených vstupů. Číslo zásahu udává sílu zásahu před brněním.

## Opakování zkoušek

Sestav variantu **Development** podle [návodu](../README.md#sestava-bez-editoru). Příkazy spusť z kořene klonu v PowerShellu 7. Python potřebuje jen standardní knihovnu. Použij vnitřní spustitelný soubor, aby test mohl sledovat skutečný proces hry.

```powershell
$win = (Resolve-Path .\Artifacts\Windows).Path
$game = Join-Path $win 'EternalArena\Binaries\Win64\EternalArena.exe'
python -B -m unittest discover -s Tools
python -B Tools/Test-Duel.py "$game" --render
python -B Tools/Test-Duel.py "$game" --render --split
python -B Tools/Test-Duel.py "$game" --impaired
python -B Tools/Test-Duel.py "$game" --normal
python -B Tools/Test-Duel.py "$game" --solo
pwsh -NoProfile -File "$win\Priliv.ps1" -Mode Host -Verify
pwsh -NoProfile -File "$win\Priliv.ps1" -Mode Souboj -Verify
.\Tools\Test-Priliv.ps1 -Game $game -Measure
```

[Řídicí skript](../Tools/Test-Duel.py) vypíše složku s logy v `Generated`. Vykreslený průchod přidá 70 snímků ze dvou klientů. Parametr `--split` vyžaduje `--render`. Místo herní binárky lze předat `UnrealEditor-Cmd.exe`, skript doplní projekt a `-game`. Kontrolu v editoru reprodukuje test `EternalArena.Priliv.EditorPlay` popsaný v [protokolu tréninku](Tests.md). Spouštěče při kontrole využijí volný místní port a zapisují do `Windows/EternalArena/Saved/Launch-…`.

### Metoda a skutečné výsledky

Čistý klon revize `ba9fae4`, UE 5.9.0, Win64 Development. Sestavení cíle editoru i balení mapy L_Priliv proběhly úspěšně. Výsledky níže jsou ze sestavené hry s vlastními procesy autority a klientů. Testy používají výhradně smyčku 127.0.0.1.

| Síťová zkouška | Výsledek | RTT v ms, minimum / průměr / maximum |
|---|---|---|
| 1 server + 2 klienti, 1 920 × 1 080 | 35/35, všech 16 obnov | 8,3 / 12,0 / 16,7 |
| 1 server + 2 klienti, 960 × 540 | 35/35, všech 16 obnov | 8,3 / 13,0 / 17,0 |
| Zpoždění a ztráty, bez vykreslování | 35/35, všech 16 obnov | 100,3 / 105,5 / 112,8 |

Čísla RTT jsou vzorky serverového odhadu za oba hráče na konci scénářů. Dvě místní UDP spojky se zpožděním nejméně 40 ms za směr zaznamenaly průměrné zdržení paketu 46,01 a 46,38 ms. Zahodily 231 z 22 962 paketů, přibližně 1,01 %. Návrat po odpojení použil nový přímý místní spoj. Vývojové běhy v editoru s `-game` také prošly ve Full HD a se simulovanou ztrátou.

- **1–13.** Opakování původních střetů s novou výbavou. Druhý klient ve Full HD viděl výšku skoku 122,4 cm a odrazu 525,6 cm. Vložená chyba 25 cm po ustálení klesla na 0,000 cm. Po odrazu měl hráč 92 zdraví, stále 25 brnění a šest náloží, na W3 získal pět střel. Test ověřil také kotouč, přímou ránu, plošný výbuch a ochranu za krytem, vlnu, vyčerpání munice, odmítnutí vstupu minulého života, smrt, ochranu a přímý zásah, který by bez historie poloh minul pohybující se cíl.
- **14–20.** Vějíř za 99 sečetl zásahy před odečtem 49 brnění. Po třech zásazích po 35 zůstalo z 25 brnění a 100 zdraví přesně 0 a 20. Paprsek za 70, přímá šipka za 40, vypršení projektilů i náhrada zóny prošly. Vzdálenost protivníka od zóny dosáhla postupně 122, 346 a 106 cm ve Full HD, při ztrátách 122, 331 a 166 cm. Při odchodu a návratu zůstalo 60 zdraví. Zóna vypršela přesně po 84 krocích.
- **21–31.** Hráči se stejnou možností sebrat W1 dostali dohromady jeden Píst. U všech 16 míst se kontroloval skutečný návrat po 720, 900, 1 200 nebo 1 800 krocích bez urychlení hodin. Například B1 sebral hráč v kroku 3 138 a stojan se obnovil v kroku 4 938. Test zahrnuje limity, léčení, plné brnění, plnou munici, dávku pro více zbraní najednou a zrušení ochrany sběrem. U vykreslených klientů se spustilo místní varování u B1 i W2 v poslední sekundě.
- **32–35 a nové připojení.** Jeden hráč proběhl spodem 1 cm od osy W3. Stojan zůstal dostupný pro druhého, který vyběhl po R3 na ochoz. Druhý odběr všech typů zbraní přidal +4, +5 a +2. Při plných zásobách stanoviště zůstalo aktivní. Kontrola střídala horní čísla, NumPad, Q a oba směry kolečka. Při obnovení spojení přetrval čas W2 a nový hráč začal se Sponou bez brnění.
- **Běžný hostitel.** Samostatná kontrola odmítla nesprávný kód a následně připojila oba klienty. Ověřila vstupy pohybu, skoku, H, střelby a numerické klávesy. Nedostupná dvojka, R ani devítka hráče nepřemístily. Samostatný hráč ze S8 získal W3 bez automatického přepnutí a oběma výstřely klesla zásoba z 5 na 2. Kontrola spouštěče Host vedla ze S2 k W2 s výsledkem 8 → 5. Spouštěč Souboj připojil obě okna a server se po odchodu ukončil.

### Regrese pohybu a meze měření

- 18 kontrol geometrie a pohybu mimo engine a 1 033 kontrol v sestavené hře prošlo bez chyby. Při řízeném kroku 60, 120 i 240 Hz vyšla výška skoku 122,50 cm, délka 5,60 m a let Pístem 1,0833 s. Parametry pohybu i mapa zůstaly zachované.
- Samostatný vstupní test se zvukem prošel. Play v UE otevřel L_Priliv s 37 tělesy a devíti starty. Test EditorPlay provedl 40 kontrol včetně českých znaků horní řady, numerického bloku a F1/H. Výsledek Success, návratový kód 0. Před inicializací enginu a načtením mapy vypsal editor dvakrát `LogAutomationTest: Error: Condition failed`. Příčinu těchto dvou hlášení se nepodařilo určit. V provozních testech balené hry se neobjevila.
- Samostatné měření vykreslovaného tréninku mimo obrazovku v 1 920 × 1 080 dosáhlo při limitech 60 / 120 / 240 FPS průměrů 60,00 / 120,00 / 239,99 FPS. 95. percentil délky snímku vyšel 16,727 / 8,364 / 4,185 ms. Výsledky platí pro místní počítač s jedním oknem tréninku.
- [Síťové scénáře](../Source/EternalArena/DuelTrials.cpp) používají řízené starty a vstupy, stejnou simulaci i geometrii jako hra. Normální hostitel nepřijme testovací relaci. Kontroly Host, Souboj, `--normal` a `--solo` mají server bez scénářů. Vstupy klientů jsou automatizované. Síťové zkoušky běžely bez zvukového výstupu, zachytily vyvolání upozornění. Zbývá poslech při hraní, fyzický XInput a hra dvou lidí na samostatných PC v důvěryhodné LAN. Veřejný server ani přístup přes internet nejsou součástí 0.3.
