# Eternal Arena • Příliv

Pohybový prototyp arénové FPS pro Windows v Unreal Engine 5.9. Oběhni zapuštěnou turbínu, přeskoč výřez nad rampou a zkus zkratku na ochoz. V této verzi trénuješ sám. Čtyři rampy, dvě barevné trasy a devět startů používají stejnou fyziku. Značky budoucí výbavy zatím slouží k orientaci.

## První minuta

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
& "$out\Windows\EternalArena.exe"
```

## Podklady a ověření

- [Jak se mapa skládá a jak ji aktualizovat](Docs/Import.md)
- [Výsledky, reprodukce a meze měření](Docs/Tests.md)
- [Geometrie, body a trasy](Design/Priliv.json) a [parametry pohybu](Design/Movement.json)
- [Pohyb](Source/EternalArena/Practice.cpp), [klávesy](Source/EternalArena/PracticeKeys.cpp), [výtvarná vrstva](Source/EternalArena/Station.cpp), [HUD a zvuk](Source/EternalArena/Instruments.cpp)

Mapa už obsahuje data. Pro běžné hraní ani první sestavení není třeba Python. Hra generuje vlastní geometrii a zvuky. Používá vestavěný plugin Procedural Mesh Component a písmo enginu. Žádné externí herní balíky.

### Další milník

Nejdřív změřit oběhy s lidmi a doladit čitelnost odrazu. Před síťovým FFA oddělit testovací starty od pravidel zápasu a převést vstupy a krok simulace do síťově předvídaného pohybu. Server musí autorizovat stejnou akci odrazu i její cenu jednou. Teprve poté přidat skóre, boj a další režimy zbraní.
