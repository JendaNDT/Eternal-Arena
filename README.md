# Eternal Arena • Příliv 0.2

Na pobřežní elektrárně se potkají dva hráči se stejnou výbavou. Sponou drž otevřenou chodbu, kotouč pošli od zdi za roh. Pístem vyžeň protivníka z krytu nebo se odraz na ochoz. Skóre se počítá průběžně. Pohyb, tři výšky mapy a devět tréninkových startů zůstávají z verze 0.1.

## Hraní ve Windows

V sestavené složce **Windows** spusť **Souboj.cmd**. Otevře dvě okna a samostatný místní server. Klikni do levého okna pro myš a klávesnici. Pravé umí současně číst první ovladač XInput. Bez ovladače přepínej okna přes Alt + Tab. Číslo hráče určí pořadí připojení. Server skončí šest sekund po odchodu obou hráčů, při výpadku klienta připočti pět sekund. Před novým spuštěním počkej na uvolnění portu.

| Spuštění | K čemu slouží |
|---|---|
| `Souboj.cmd` | Dva pohledy na jednom počítači, každý s limitem 60 FPS |
| `Host.cmd` a poté `Pripojit.cmd` | Místní server s jedním hráčem a samostatné přidání nebo návrat druhého |
| `LAN.cmd` | Dvě PC v důvěryhodné domácí síti podle postupu níže |
| `EternalArena.exe` nebo Play v editoru | Sólový trénink |

Spouštěče používají PowerShell 7 (`pwsh.exe`). Pro ruční místní spuštění lze ve složce Windows otevřít Příkazový řádek a použít přímo hru.

```bat
start "" EternalArena.exe -DuelHost -nullrhi -NoSound -unattended -NoMessaging
start "" EternalArena.exe -DuelJoin -windowed -ResX=960 -ResY=540 -WinX=0 -WinY=80 -NoMessaging
start "" EternalArena.exe -DuelJoin -windowed -ResX=960 -ResY=540 -WinX=970 -WinY=80 -DuelPad -NoMessaging
```

## První souboj

Dojděte oba k turbíně. Červená silueta se světlým hledím je soupeř. Postavte se proti sobě na rovné chodbě. Vyzkoušejte automat, přesun za kryt a odražený kotouč. Pak přepněte na Píst a zkuste odraz z pruhu u W1 k ochozu W3.

| Akce | Klávesnice a myš | Ovladač v pravém okně |
|---|---|---|
| Běh a pohled | WASD a myš | Levá a pravá páčka |
| Skok nebo navazování | Mezerník krátce nebo držet | A |
| Spona / Píst | 1 / 2 bez Shiftu i na české řadě, NumPad s Num Lock, Q nebo kolečko | Y střídá zbraně |
| Primární režim | Levé, lze držet | RT |
| Alternativní režim | Pravé, jednotlivý stisk | LT |
| Nápověda | H nebo F1 | Start |
| Síťové údaje / šipky / citlivost | Tab / L / numerické + a − | Použij klávesnici |
| Zavřít nápovědu nebo skončit | Esc | Zavři okno |

Každý život začíná se 100 zdraví, Sponou bez omezení a osmi náložemi Pístu. V souboji čísla 3 až 9 a R nevyvolají trénink. Zásah potvrzuje zvuk, křížek a číslo. Červený oblouk ukazuje směr příchozího poškození. Po smrti následuje nový život za dvě sekundy. Tyrkysová ochrana trvá nejvýše 0,9 s a skončí i výstřelem nebo vzdálením o více než 3 m od startu.

### Dva počítače v domácí síti

1. Přenes celou složku Windows na druhý počítač se stejnou verzí. Na obou zjisti místní IPv4 aktivního adaptéru přes `ipconfig`. Spouštěč přijme soukromé adresy se stejnými prvními třemi čísly, například `192.168.1.20` a `192.168.1.21`.
2. Na prvním PC spusť **LAN.cmd**, vyber **1** a zadej svou místní adresu. Otevře se hra. Soupeři sděl adresu a vygenerovaný dvanáctimístný kód. Okno s kódem pak můžeš zavřít klávesou Enter.
3. Na druhém PC spusť **LAN.cmd**, vyber **2**, zadej vlastní adresu, adresu prvního PC a kód. Oba hrajete myší a klávesnicí. Pro návrat zopakuj tento krok, dokud hostitel hraje.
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
& "$out\Windows\Souboj.cmd"
```

## Podklady a ověření

- [Jak se mapa skládá a jak ji aktualizovat](Docs/Import.md)
- [Pravidla, architektura a testy souboje 0.2](Docs/Duel.md)
- [Výsledky původního tréninku 0.1](Docs/Tests.md)
- [Geometrie, body a trasy](Design/Priliv.json) a [parametry pohybu](Design/Movement.json)
- [Pohyb](Source/EternalArena/Practice.cpp), [klávesy](Source/EternalArena/PracticeKeys.cpp), [výtvarná vrstva](Source/EternalArena/Station.cpp), [HUD a zvuk](Source/EternalArena/Instruments.cpp)

Mapa už obsahuje data. Pro běžné hraní ani první sestavení není třeba Python. Hra generuje vlastní geometrii a zvuky. Používá vestavěný plugin Procedural Mesh Component a písmo enginu. Žádné externí herní balíky.

### Rozsah verze

Hra je určena pro dva živé hráče nebo individuální trénink. Značky budoucí výbavy zatím slouží k orientaci. Další zbraně, sbírání předmětů a časově omezený zápas FFA patří do dalších verzí.
