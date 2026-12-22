# Příliv 0.7 N · Demo pro Windows

**Stav** · Místní kandidát pro vyzkoušení na Windows x64, sestavený v Unreal Engine 5.9.0 v konfiguraci Shipping. Demo obsahuje jedinou arénu Příliv. V této etapě se změnilo balení a ověřování hry. Zůstává trénink, Classic, týmové zápasy s boty i LAN, stejný pohyb, arzenál a pravidla vody. Veřejné vydání čeká na rozhodnutí autora.

## První spuštění

1. Rozbal celý `Eternal-Arena-0.7-N-Demo-Windows.zip` do nové složky. Ponech pohromadě složky `Engine` a `EternalArena` i soubory vedle nich. Nepřepisuj starší sestavu.
2. V podsložce `Windows` spusť **Overit-soubory.cmd**. Při neshodě ověř SHA-256 archivu a rozbal ho znovu. Při chybějících knihovnách Visual C++ se řiď [návodem v balíčku](../Tools/Play/Jak-hrat.txt). Nic se samo neinstaluje.
3. Pro hraní spusť **EternalArena.exe**. Pro hraní bez zvuku použij **Tise.cmd**. Stiskni Enter pro rychlý týmový zápas 2 na 2. Nápovědu otevře H nebo F1. Ve vlastním zápase můžeš volit Classic, počet botů a příliv. Pro připojení v důvěryhodné LAN používejte na obou PC stejnou sestavu, viz [návod](../README.md#připojení-bez-skriptů).

### Zkouška bez zvuku za necelé dvě minuty

Otevři **Zkouska-dema.cmd**. Nech hru v popředí, port 28742 na tomto PC musí být volný. Můžeš hrát, přechody provádí hra. Esc zkoušku ukončí dřív. Automatika používá stejnou nabídku, zápas, místní UDP server a klienta jako hráč. Neurychluje čas a nepřepisuje skóre.

| Část | Co uvidíš | Podmínka úspěchu |
| --- | --- | --- |
| 1 · Trénink | Suchá mapa s rozběhem | Hra zobrazí nabídku, načte trénink a umí ho opustit. |
| 2 · Týmy | Tři boti, odpočet a výstraha po 55 s aktivního kola | Cyklus přejde přes výstrahu až k hladině 3 m. Po 72 s aktivní hry běží čtyři účastníci. |
| 3 · Classic | Druhý zápas bez zaplavování | Ve hře je sedm botů a jeden klient. Po návratu do nabídky se hra sama zavře. |

Výsledek najdeš v `%LOCALAPPDATA%\EternalArena\Zkouska\Saved\Priliv-demo.txt`. Úspěšný běh končí řádkem `PASS MENU`. Při předčasném ukončení ověř i čas změny souboru. Zkouška si ponechává vlastní složku a neukládá uživatelské volby. Na obrazovce je při ní stavová lišta. Běžné hraní ji nezobrazuje.

## Co bylo ověřeno

### Balíček Shipping

- Kód sestavení `8f295e2f627a44b5e78f0a0341d486aba9b0858f`. Čistý klon, nové sestavení editorového cíle a Win64 Shipping, samostatný cook mapy L_Priliv. Cook ohlásil 0 chyb a 0 varování.
- Inventář porovnal 132 vstupních souborů projektu, 14 souborů ve virtuálním systému UE a 49 souborů na disku včetně samotného seznamu. Kontrola přímo u hráče ověřuje ostatních 48 souborů proti seznamu. Ověření po rozbalení ZIPu i ve finální složce souhlasí. Ve zkušební poškozené kopii kontrola správně odhalila změněný návod a chybějící instalační soubor x64.
- DirectML i oba balíčky Visual C++ zkontrolovány proti použité instalaci enginu. Windows potvrdil platné podpisy Microsoftu u obou instalačních souborů. Žádný se nespouštěl. Cílem hry je x64. Přiložený další instalátor ARM64 je součástí výstupu UE. Samotné demo nebylo podepsáno. Kontrolní součty slouží ke kontrole přenosu.
- ZIP má 276 236 521 B, tedy o 46 406 148 B méně než sestava M. Rozbalený adresář má 432 822 227 B. SHA-256 ZIPu `a2021eb4e3d98f1145e66dde7ccf2ac1dec7a1988a49bd300c78db32b3a988fb`.
- Dva tiché průchody z rozbaleného ZIPu v cestě s mezerami a českými znaky. Hra v obou případech hlásila `audio=off`, zachovala testovací nastavení a vrátila se do nabídky. Snímky byly pořízeny z renderu UE mimo obrazovku. Přepínače vývojových zkoušek pohybu, vstupu, měření, starých kamer a nabídky samostatný průchod nepřevzaly.

| Win64 Shipping | Týmový zápas | První zachycená výstraha / plný příliv | Classic |
| --- | --- | --- | --- |
| D3D11 · 1280 × 720 | 2 procesy a 3 boti, druhý klient odešel po začátku kola, host pokračoval se třemi boty | krok 3 300 / 4 200 | 8 účastníků |
| D3D12 · 1920 × 1080 | Jeden klient a 3 boti | krok 3 300 / 4 201 | 8 účastníků |

Sledujeme stav při vykreslení klienta. Simulace běží na 60 Hz. První pozorovaný snímek může přijít o krok později, hranice na serveru zůstává 4 200. Poloha hráče při výstraze závisí na průběhu zápasu. Ze všech míst je vidět čas a hladina v HUD, z některých míst není vidět samotná jímka.

### Plynulost prohlídky bez boje

Po ukončení ostatních herních zkoušek běžela postupně dvě měření ve finálním adresáři Shipping na GeForce RTX 5080, 1920 × 1080, profil Plný, 100 % rozlišení, limit 240 FPS, bez zvuku. Vykreslování probíhalo mimo obrazovku. Úvodních 1,5 s se nezapočítává. Jde o čas mezi snímky v enginu, nikoli odezvu displeje. Výsledky nelze přenést na přestřelku plné arény nebo na jinou grafickou kartu.

| Režim | Snímků | Průměr FPS | 95 % do | 99 % do | Maximum | Nad 25 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Direct3D 11 | 7 200 | 239,98 | 4,178 ms | 4,204 ms | 4,314 ms | 0 |
| Direct3D 12 | 7 200 | 239,98 | 4,193 ms | 4,251 ms | 4,529 ms | 0 |

Oba průchody doporučily profil Plný. Vlastní měření spustíš přes `Kontrola-PC.cmd` a `Kontrola-DX12.cmd`. Ponech okno v popředí, neměň během měření rozlišení a ukonči přehled přes Esc. Měření nemění uložené volby.

## Regresní sestava Development

Druhý čistý klon stejné revize posloužil k samostatnému sestavení s interní diagnostikou. Nemícháme tyto počty se zkouškami dodávaného EXE. Prošlo 44 testů v Pythonu. V UE prošlo 1 033 kontrol tréninku, ovládání bez chyby a všech 27 navazujících běhů. V 82 zkontrolovaných herních protokolech byl zvuk vypnutý. Z toho bylo 31 běhů s vykreslováním mimo obrazovku a 51 bez grafiky (NullRHI).

| Oblast | Výsledek |
| --- | --- |
| Suché trasy a pohyb | 30 průchodů, 9 752 kroků, 313 oprav, zbytková odchylka 0 mm. |
| Voda a boti | 152 361 kontrol vody bez chyby, 1 515 úniků, pozdní příchody v pěti různých okamžicích a pauza v kroku 3 477. Týmový průchod měl 14 700 vzorků, Classic s pozdními příchody 15 213. |
| Arzenál a postavy | 35 scénářů, 16 obnovení stanovišť, 191 424 kontrol kloubů bez chyby. Zkouška zbraní v malém okně měla 49 snímků, postav v širokém okně 37. |
| Classic | Osm klientů, odmítnutí devátého a opětovné připojení. Simulace zahodila 874 z 87 371 paketů, průměrná doba odezvy 104,7 ms. |
| Týmový zápas | Čtyři klienti, čtyři boti, plná aréna a návrat klienta. Simulace zahodila 681 z 68 249 paketů, průměrná doba odezvy 105,12 ms. 42 startů bez náhradního výběru. |
| Přenos | V obou zatížených zápasech byl největší naměřený datagram 1 160 B z povolených 1 200 B. Testy běžely přes místní smyčku na jednom počítači, ztráty i zpoždění byly umělé. |
| Rozhraní | Dvě velikosti okna s druhým klientem, přenos starého profilu, neplatná nastavení, nouzový start a zobrazení od 960 × 540 přes širokoúhlé poměry stran až po 3840 × 2160. |

## Jak test zopakovat

Po [sestavení](../README.md#sestava-bez-editoru) spusť z kořene projektu následující příkazy. První kontrolu proveď až po rozbalení ZIPu. V příkladu je rozbalená složka Windows v adresáři Rozbaleno. Skript přečte parametry dodaných spouštěčů a spustí přímo herní proces s izolovanými profily, bez zvuku a s vykreslováním mimo obrazovku. Nepoužívá mikrofon ani záznam pracovní plochy. Ukládá výsledky do nové podsložky `Generated`. Obě měření grafiky spouštěj postupně bez jiné zátěže.

```powershell
$demo = '.\Rozbaleno\Windows\EternalArena.exe'
python -B Tools/Test-Demo.py $demo pair --api 11
python -B Tools/Test-Demo.py $demo solo --api 12 --size 1920x1080
python -B Tools/Test-Demo.py $demo probe --api 11
python -B Tools/Test-Demo.py $demo probe --api 12
```

Hlavní vývojové zkoušky vyžadují zvláštní cílovou složku pro Development a vývojový spustitelný soubor. Při testech do dema nekopíruj vývojové binárky.

```powershell
$dev = '.\Development\Windows\EternalArena\Binaries\Win64\EternalArena.exe'
python -B -m unittest discover -s Tools
pwsh -NoProfile -File Tools/Test-Priliv.ps1 -Game $dev
python -B Tools/Test-Duel.py $dev --render --split --impaired
python -B Tools/Test-Tide.py $dev --checks
python -B Tools/Test-Tide.py $dev --silent --render --quiet --teams
python -B Tools/Test-Tide.py $dev --impaired --late
python -B Tools/Test-Tide.py $dev --pause
python -B Tools/Test-Escape.py $dev
python -B Tools/Test-Classic.py $dev --players 8 --impaired
python -B Tools/Test-Bots.py $dev --clients 4 --bots 4 --teams --cycle --impaired --rejoin --seconds 75
```

## Před rozhodnutím o vydání

- [ ] Vyzkoušet ZIP na čistém druhém PC bez enginu a vývojových nástrojů. Ověřit první start, chybějící knihovny, chování Windows u nepodepsaného programu a cestu s diakritikou. Zde již knihovny byly přítomné.
- [ ] Ověřit skutečnou LAN přes dvě zařízení, běžnou fyzickou klávesnici, různé škálování plochy a čitelnost na monitoru. Automatizace používá oddělené procesy na jednom PC.
- [ ] Dle [listu pro hráče](Prijemka/README.md) získat zpětnou vazbu z hraní včetně poslechu kroků, výstrah a zbraní. Všechny zdejší zkoušky proběhly potichu.
