# Eternal Arena • Příliv 0.5

**Classic Deathmatch pro 2–8 hráčů.** Všichni proti všem, čtyři zbraně, osm způsobů střelby a 16 společných stanovišť. Odraz se pomocí Pístu na ochoz, vezmi Vřeteno a zajisti si rampu šipkou. Dole u turbíny tě může soupeř zaskočit vějířem Hřebenu. Vyhrává 25 bodů nebo nejlepší skóre po 10 minutách.

**První hra proti botům** se spustí přes **Boti.cmd**. Hraješ proti třem botům na úrovni 3 z 5. Odpočet začne po připojení. Rozběhni se ke zbrani, číslem ji vyber a sleduj soupeře u turbíny. Přes **Tab** vidíš skóre i úroveň botů. Na první seznámení zkus přes **Nastavit-boty.cmd** volby **1**, **2**, **1** pro jedno okno a dva začínající soupeře.

**Chceš si všechny zbraně vyzkoušet sám?** Spusť **Host.cmd**. Hned můžeš sbírat a střílet. Nápovědu otevřeš přes **H**. Samotné **EternalArena.exe** spouští původní pohybový trénink.

## Hraní ve Windows

V sestavené složce **Windows** vyber jeden ze spouštěčů. Pro dva lidi na jednom PC spusť **Souboj.cmd**. Otevře dvě okna a samostatný místní server. Klikni do levého okna pro myš a klávesnici. Pravé umí současně číst první ovladač XInput. Bez ovladače přepínej okna přes Alt + Tab. Číslo hráče určí pořadí připojení. Server skončí šest sekund po odchodu posledního hráče, při výpadku klienta připočti pět sekund. Před novým spuštěním počkej na uvolnění portu.

| Spuštění | K čemu slouží |
|---|---|
| `Boti.cmd` | Jeden hráč a tři boti, běžná pravidla Classic |
| `Nastavit-boty.cmd` | 1, 2 nebo 4 okna, dále počet botů a společná obtížnost 1–5. Míst zbývá postupně 7, 6 nebo 4. |
| `Souboj.cmd` | Dva pohledy na jednom počítači, každý s limitem 60 FPS |
| `Ctyri.cmd` | Čtyři okna na jednom PC. Myš ovládá aktivní okno, XInput přísluší pravému hornímu. |
| `Host.cmd` a poté `Pripojit.cmd` | Místní server s jedním hráčem a samostatné přidání nebo návrat druhého |
| `LAN.cmd` | 2–8 počítačů v důvěryhodné domácí síti podle postupu níže |
| `EternalArena.exe` nebo Play v editoru | Sólový trénink |

Spouštěče používají PowerShell 7 (`pwsh.exe`). Spouštěče Host, Souboj a Ctyri zachovávají hru bez botů. Pro ruční místní spuštění lze ve složce Windows otevřít Příkazový řádek a použít přímo hru.

```bat
start "" EternalArena.exe -DuelHost -nullrhi -NoSound -unattended -NoMessaging
start "" EternalArena.exe -DuelJoin -DuelSeat=1 -windowed -ResX=960 -ResY=540 -WinX=0 -WinY=80 -NoMessaging
start "" EternalArena.exe -DuelJoin -DuelSeat=2 -windowed -ResX=960 -ResY=540 -WinX=970 -WinY=80 -DuelPad -NoMessaging
```

Volby `-Bots=3 -BotLevel=3` na řádku s `-DuelHost` přidají tři boty. První klient může hrát rovnou, druhý se může připojit za běhu. Po odchodu posledního člověka se místní server vypne i s boty.

## Jak probíhá zápas

1. **Rozcvičení.** Před příchodem dalšího hráče můžeš běhat, sbírat a střílet. Skóre se zatím nepočítá. Připravenost potvrzuje hra po načtení.
2. **Odpočet 8 s.** Poslední 3 s stojí všichni na nových startech se stejnou výbavou. Pokud zůstane jediný hráč, odpočet se zruší.
3. **Zápas.** Za vyřazení získáš bod. Vlastní smrt stojí bod, ledaže tě v posledních 4 s zasáhl soupeř. Pak získá bod on. Klávesou **Tab** zobrazíš pořadí, body, fragy, úmrtí a odezvu. Nově příchozí mohou vstoupit do běžného kola.
4. **Shoda.** Při shodě na čele pokračují všichni. První samostatný lídr vítězí. Pokud shoda trvá i po dalších 90 s, všichni na čele vyhrávají společně.
5. **Výsledky.** Po 12 s se aréna vrátí do rozcvičení. Hráč připojený během prodloužení nebo výsledků nastoupí v dalším kole.

**Výpadek.** Při poklesu pod dva hráče se hra pozastaví až na 30 s. Po návratu zbývají 3 s do pokračování. Jinak se kolo uzavře bez vítěze. Běžící klient se pokusí obnovit spojení sám. Po zavření okna se připoj ze stejného PC se stejnou místní identitou, například přes `Pripojit.cmd` pro druhé okno. Pro ruční spuštění vyber stejné `-DuelSeat=1` až `-DuelSeat=8`. Po odchodu všech hráčů server skončí.

## První souboj

Všichni začínáte se **Sponou**, 100 zdraví a nulovým brněním. Červená silueta se světlým hledím je soupeř. Doběhni přes zářící stojan a novou zbraň vyber ručně. Stisk čísla chybějící zbraně napoví její polohu.

| Volba | Kde ji vzít | Levé tlačítko | Pravé tlačítko |
|---|---|---|---|
| 1 · Spona | Od startu, bez omezení | Automat | Kotouč s jedním odrazem |
| 2 · Píst | W1 na východě u pruhu, W2 na severozápadě | Výbušná střela | Vlna, na zemi při pohledu aspoň 55° dolů vlastní odraz |
| 3 · Hřeben | W4 na jihozápadě, W5 v jímce severně od turbíny | Devět paprsků na krátko | Trojice pomalejších střel do šířky |
| 4 · Vřeteno | W3 uprostřed ochozu, po rampě R3 nebo R4 | Přesný paprsek | Šipka, na povrchu vytvoří zónu na 1,4 s |

**Trasa pro první sběr** začíná na W1. Vyber Píst, otoč se k ochozu, na světlém pruhu namiř dolů a stiskni pravé tlačítko. Na ochozu doběhni k W3. Sejdi po severní rampě a seskoč do jímky k zelenému W5 mezi severní stěnou a turbínou. Pro +50 brnění oběhni turbínu k B1 na její západní straně. Vyprázdněný stojan před návratem krátce blikne a ozve se.

| Akce | Klávesnice a myš | Ovladač v pravém okně |
|---|---|---|
| Běh a pohled | WASD a myš | Levá a pravá páčka |
| Skok nebo navazování | Mezerník krátce nebo držet | A |
| Výběr z vlastněných zbraní | 1–4 bez Shiftu i na české řadě, NumPad s Num Lock, Q nebo kolečko | Y střídá zbraně |
| Primární režim | Levé, lze držet | RT |
| Alternativní režim | Pravé, jednotlivý stisk | LT |
| Nápověda | H nebo F1 | Start |
| Tabulka / šipky / citlivost | Tab / L / numerické + a − | Použij klávesnici |
| Zavřít nápovědu nebo skončit | Esc | Zavři okno |

Bedna M doplní munici do všech nesených zbraní. Brnění B pohltí polovinu poškození zaokrouhlenou dolů, dokud vystačí. Odraz Pístem stojí 8 zdraví a dvě nálože. Lékárny H1–H4 přidají až 25 zdraví. R ani čísla v souboji nepřemístí hráče. Zásah potvrzuje zvuk, křížek a číslo. Červený oblouk ukazuje směr příchozího poškození. Po smrti následuje nový život za dvě sekundy. Tyrkysová ochrana trvá nejvýše 0,9 s a skončí i výstřelem, sebráním předmětu nebo vzdálením o více než 3 m od startu.

### Dva až osm počítačů v domácí síti

1. Přenes celou složku Windows na všechny herní počítače. Na každém zjisti místní IPv4 aktivního adaptéru přes `ipconfig`. Spouštěč přijme soukromé adresy se stejnými prvními třemi čísly, například `192.168.1.20` a `192.168.1.21`.
2. Na prvním PC spusť **LAN.cmd**, vyber **1** a zadej svou místní adresu. Enter zachová hru bez botů. Můžeš také přidat 1–6 botů a zvolit obtížnost. Počítej s nejvýše osmi místy včetně botů a používej všude verzi 0.5. Otevře se hra. Ostatním sděl adresu a vygenerovaný dvanáctimístný kód. Okno s kódem pak můžeš zavřít klávesou Enter.
3. Na každém dalším PC spusť **LAN.cmd**, vyber **2**, zadej vlastní adresu, adresu prvního PC a kód. Všichni hrajete myší a klávesnicí. Pro návrat zopakuj tento krok, dokud hostitel hraje.
4. Přenos používá UDP 28742. Kód omezuje náhodné připojení, přenos je nešifrovaný. Používej výhradně v důvěryhodné síti s již povoleným provozem. Spouštěč nemění firewall ani směrovač. Při blokovaném spojení zůstává dostupná místní dvojice. Dvě fyzická zařízení zatím nebyla ověřena.

## První minuta v tréninku

1. **Rozběh.** Pohybuj se myší a WASD. Po žlutých šipkách vede dlouhý obvod, tyrkysové vedou jímkou. Mezerník podrž pro opakované skoky. Rozhýbej pohled a boční vstup ve vzduchu.
2. **Přes R1.** Stiskni 3, potom mezerník. Zkus totéž po stisku 4. Místo je stejné, rychlost se liší. Start 5 umožní získat rychlost vlastními vstupy.
3. **Na ochoz.** Stiskni 7 a pravé tlačítko myši. Zvedni pohled během letu. Potom vyber 6, rozběhni se ke světlé rysce a zamiř alespoň 55° dolů. Odraz musí přijít ještě na zemi.
4. **Opakování.** R kdykoli obnoví pozici, směr, rychlost, zdraví i nálože. Tab ukáže výšku a délku posledního skoku, dobu a souřadnice. Rychloměr ukazuje vodorovnou rychlost.

| Klávesy | Funkce |
|---|---|
| WASD, myš, mezerník | Běh, pohled, skok na stisk i držením |
| Pravé tlačítko | Píst za 8 zdraví a dvě nálože. Dvojitý klín u zaměřovače ukazuje připravenost. |
| 1 / 2 | Rozběh z klidu / skok při 8 m/s |
| 3 / 4 / 5 | Výřez R1 při 8 a 11 m/s / řetězení z klidu |
| 6 / 7 | Píst od W1 / přímo z pruhu |
| 8 / 9 | Jímka od B1 / oba výjezdy na ochoz |
| R / Tab / L | Návrat na start / měření / šipky |
| − a + na numerickém bloku nebo − a = | Snížení a zvýšení citlivosti myši |
| F1 nebo H | Otevření a zavření nápovědy |
| Esc | Ukončení Play v editoru. V samostatné hře nejprve zavře otevřenou nápovědu, jinak ukončí hru. |

Po spuštění Play klikni do herního obrazu, pokud klávesnice ovládá editor. Na české klávesnici vybíráš starty **1–9 bez Shiftu** na klávesách `+ ě š č ř ž ý á í`. Na numerickém bloku zapni **Num Lock**. Horní české + tak zvolí start 1. K nastavení citlivosti použij + a − na numerickém bloku. Shift + F1 uvolní kurzor v editoru.

## Sestavení z čistého klonu

Ověřovaná kombinace je Windows 11 x64, UE 5.9.0, Visual Studio s C++ toolchainem 14.50 a Windows SDK 10.0.26100. Spusť PowerShell v kořeni klonu. Uprav první řádek podle umístění své instalace.

```powershell
$ue = 'C:\Program Files\Epic Games\UE_5.9\Engine'
$p = (Resolve-Path .\EternalArena.uproject).Path
& "$ue\Build\BatchFiles\Build.bat" EternalArenaEditor Win64 Development "-Project=$p" -WaitMutex
& "$ue\Binaries\Win64\UnrealEditor.exe" $p -game -windowed -ResX=1600 -ResY=900
```

Bez `-game` se otevře editor s mapou `/Game/Maps/L_Priliv`. Zvol Play od Player Start. Pokud jiný editor používá lokální port MCP, přidej k příkazu pro tento proces `"-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False"`. Hra žádnou službu MCP nepotřebuje.

### Sestava bez editoru

Po prvním sestavení editorového cíle spusť ve stejném prostředí následující příkazy. Složka Artifacts se do Gitu neukládá. Ke spuštění použij celé vytvořené rozložení adresářů s podsložkami Engine a EternalArena.

```powershell
$out = Join-Path (Get-Location) 'Artifacts'
& "$ue\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$p" -nop4 -utf8output -unattended -platform=Win64 -clientconfig=Development -build -cook -map=/Game/Maps/L_Priliv -stage -pak -iostore -archive "-archivedirectory=$out" -nocompileeditor -nosign
Copy-Item -Path .\Tools\Play\* -Destination "$out\Windows"
& "$out\Windows\Boti.cmd"
```

## Podklady a ověření

- [Boti 0.5, navigace, rozhraní pohybu a výsledky testů](Docs/Boti.md)
- [Jak se mapa skládá a jak ji aktualizovat](Docs/Import.md)
- [Classic 0.4, protokol, opakování zkoušek a výsledky](Docs/Classic.md)
- [Plán dalších verzí a proměnlivých arén](Docs/Plan.md)
- [Arzenál, mapa předmětů a testy verze 0.3](Docs/Arsenal.md)
- [Původní síťová architektura a testy souboje 0.2](Docs/Duel.md)
- [Výsledky původního tréninku 0.1](Docs/Tests.md)
- [Geometrie, body a trasy](Design/Priliv.json) a [parametry pohybu](Design/Movement.json)
- [Pohyb](Source/EternalArena/Practice.cpp), [klávesy](Source/EternalArena/PracticeKeys.cpp), [výtvarná vrstva](Source/EternalArena/Station.cpp), [HUD a zvuk](Source/EternalArena/Instruments.cpp)

Mapa už obsahuje data. Pro běžné hraní ani první sestavení není třeba Python. Hra generuje vlastní geometrii a zvuky. Používá vestavěný plugin Procedural Mesh Component a písmo enginu. Žádné externí herní balíky.

### Rozsah verze

Hra podporuje až osm hráčů celkem včetně volitelných serverových botů a individuální trénink. Classic má schopnosti vypnuté. Týmy, menu, proměnlivé arény, vlajky a volitelný Enhanced patří do dalších verzí. Sestavuje se Příliv. Ostatní mapy ve složce Design jsou návrhy.
