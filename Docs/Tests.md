# Ověření pohybového prototypu 0.1

**Sestava** Windows x64 Development, UE 5.9.0. Testováno na Windows 11, Ryzen 9 9950X3D a RTX 5080. Následující hodnoty patří jedné sestavě na jednom stroji.

## Jak zkoušky zopakovat

Z kořene projektu po [sestavení](../README.md) spusť v PowerShellu následující příkazy. První dva potřebují Python 3.10+ bez externích knihoven. Poslední spustí zkompilovanou hru. Použij skutečnou cestu k balíčku.

```powershell
python -B Tools/priliv.py
python -B -m unittest discover -s Tools -v
.\Tools\Test-Priliv.ps1 -Game .\Artifacts\Windows\EternalArena\Binaries\Win64\EternalArena.exe -Pictures -Measure
```

[Spouštěč testů](../Tools/Test-Priliv.ps1) uloží místní protokoly do Generated. Přepínač Pictures přidá devět herních pohledů do Saved/Shots sestavy. Measure přidá tři samostatné průchody s omezením FPS. Žádné z uvedených měření nevyžaduje připojení k cizímu editoru.

## Výsledky

| Vrstva | Výsledek |
|---|---|
| Referenční model Python | 18 testů prošlo. Mimo jiné uzavřené konvexní sítě, spojitost tras a shoda převodů. |
| Play v editoru | Test EternalArena.Priliv.EditorPlay uspěl. Editor i herní svět mají 37 těles. Ověřen nástup a přistání na W3. |
| Win64 bez vykreslování | 1 033 kontrol prošlo bez chyby. Skutečné dotazy na kolize ve světě UE, časování zadané testem. |
| Win64 s vykreslováním | Vstupy přes lokální PlayerController prošly, aktivní zvukový zdroj. Samostatně vyzkoušen i hlavní spouštěč. |
| Vizuální kontrola | Devět záběrů 1920 × 1080 z běžící hry včetně HUD, nápovědy, obou okruhů, výhledu na moře a letu. |

### Řízené kroky simulace

[Herní zkoušky](../Source/EternalArena/Trials.cpp) volají tentýž pohyb jako hráč. Při 60, 120 a 240 Hz se dlouhý krok dále dělí na úseky nejvýše po 1/120 s. V každé sadě se 100krát opakoval skok na rovině, řetězení z klidu přes R1 a Píst od W1. Rozběh na 8 m/s trvá 0,25 s. Vrchol běžného skoku byl 122,5 cm a dolet 5,60 m. U druhého skoku přes R1 bylo dosaženo 7,70 m. V obou případech byla maximální odchylka na čtyři desetinná místa nulová.

Píst přistál nahoře po 1,0833 s odvozených z vodorovné dráhy. Největší rozdíl dráhy oproti ideálnímu letu byl 3,6 cm. Zdraví kleslo ze 100 na 92 a nálože z 8 na 6. Na všech třech frekvencích prošly i seskoky D1 až D3 z hrany a při přeběhu, každá část obou okruhů v obou směrech, rampy, podchod pod mostem, klouzání podél zdi a návrat po pádu. Test tras nastavuje před každým úsekem příslušnou rychlost a směr. Nepředstavuje souvislý oběh člověka.

Mechanika předstisku a tolerance hrany má mezní kontroly v časech 99/100/101 a 59/60/61 ms. Tyto kontroly nastavují čas události přímo. Test vstupu zvlášť posílá WASD, pohyb myší, skok, pravé tlačítko, volbu všech devíti startů, reset, nápovědu a měření do řadiče hry. Neověřuje fyzická zařízení ani subjektivní dojem z citlivosti.

Při zkoušce čistého klonu se po stisku F1 zároveň s nápovědou aktivovalo drátové zobrazení vývojové sestavy. Projekt ruší tuto výchozí vazbu. Testovací skript nyní kontroluje i změnu režimu vykreslování na Wireframe.

### Klávesnice během Play

V editoru dokázala zkratka asistenta zachytit F1 před řadičem hráče. [Obsluha kláves](../Source/EternalArena/PracticeKeys.cpp) proto zpracuje samotnou F1 a horní řadu startů v aktivním herním okně před touto zkratkou. Po ukončení Play se odpojí. Na Windows čte čísla v horní řadě podle kódu klávesy, takže české + znamená start 1. H přepíná stejnou nápovědu jako F1.

[EditorPlay](../Source/EternalArena/EditorTrial.cpp) kontroluje 40 případů. Vstupy posílá přes Slate do okna Play včetně stisku a uvolnění během jediného snímku. Projde všech devět českých znaků, numerický blok se zapnutým Num Lock a číslice 1–9. Ověří také F1 včetně opakování, H, Tab, L, změnu citlivosti a R. Události mají klávesové kódy Windows a odpovídající znaky. Test nepřepíná jazyk systému. Samostatná sestava navíc kontroluje klávesy přes řadič hráče včetně zavření nápovědy klávesou Esc.

### Skutečná frekvence snímků

Samostatné běhy s DirectX 12, 1920 × 1080, 100 % rozlišení, vykreslování mimo obrazovku. Dvě sekundy zahřátí, poté 12 s běhu po trase R3–W3–R4 a zpět na každý limit. Měří se čas mezi herními snímky včetně čekání na limit.

| Limit | Vzorky | FPS | Medián | p95 | p99 |
|---|---:|---:|---:|---:|---:|
| 60 | 721 | 60,00 | 16,665 ms | 16,707 ms | 16,747 ms |
| 120 | 1 441 | 120,00 | 8,333 ms | 8,363 ms | 8,402 ms |
| 240 | 2 881 | 239,99 | 4,166 ms | 4,188 ms | 4,197 ms |

Hodnoty nejsou zárukou výkonu na jiném počítači, při zapnuté synchronizaci displeje ani v budoucím multiplayeru. Poslech, odezvu myši na konkrétním zařízení a čitelnost na různých monitorech je třeba posoudit při hraní.

### Kontrola přímo v editoru

V otevřené mapě L_Priliv se zastaveným Play spusť v automatizačním panelu test `EternalArena.Priliv.EditorPlay`. Pro samostatný proces lze použít i tento příkaz s proměnnými podle README.

```powershell
& "$ue\Binaries\Win64\UnrealEditor-Cmd.exe" $p /Game/Maps/L_Priliv -RenderOffscreen -unattended -nosplash -nop4 -NoLiveCoding -NoSound -stdout "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" '-ExecCmds=Automation RunTests EternalArena.Priliv.EditorPlay;Quit' '-TestExit=Automation Test Queue Empty'
```

Na testovaném stroji editor při inicializaci ještě před načtením mapy vypsal dvě obecné zprávy LogAutomationTest o nesplněné podmínce bez názvu testu. Výslovný test EditorPlay skončil výsledkem Success a návratovým kódem 0. V samostatné hře se tyto zprávy nevyskytly.
