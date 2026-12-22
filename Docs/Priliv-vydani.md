# Příliv 0.7 O · Distribuce dema a zpětná vazba

**Místní kandidát pro hráče.** Etapa O navazuje na [první sestavu Shipping](Priliv-demo.md). Obsahuje jedinou arénu Příliv. Hru na různých počítačích, poslech a skutečnou LAN mají prověřit hráči během testování dema. Tato etapa nic sama nezveřejňuje.

## Co dostane hráč

Rozbal celý ZIP, přečti [0-START.txt](../Tools/Play/0-START.txt) a spusť `Windows\Overit-soubory.cmd`. Hra je v `Windows\EternalArena.exe`, tichá hra v `Tise.cmd`. Zkouška obou režimů v `Zkouska-dema.cmd` také běží potichu. Herní pravidla, síťový protokol, kolize a pohyb jsou shodné s N.

**F8** nebo tlačítko **Zpětná vazba** otevře přehled v hlavní nabídce, při zakládání a připojování i v zápase. V tréninku se čas zastaví. Na serveru hra pokračuje i s otevřeným formulářem. Údaje zůstanou vázané na okamžik otevření. Esc nebo F8 přehled zavře.

1. Vyber **Hratelnost**, **Plynulost**, **Obraz**, **Zvuk**, **Připojení** nebo **Námět**. U chyby vyber **Jednou**, **Občas** či **Vždy**. Přepínač technických údajů mění náhled i obsah exportu.
2. **Kopírovat podklad** slouží pro vložení přes Ctrl + V. **Uložit TXT** vytvoří novou kopii v `%LOCALAPPDATA%\EternalArena\Saved\Hlaseni` při běžném spuštění Shipping. Při vlastním `-UserDir` je složka pod tímto profilem. Pokud tam nelze zapisovat, hra upozorní a nabídne kopírování.
3. Doplň vlastní kroky, skutečné a očekávané chování nebo text námětu po vložení. **Otevřít GitHub** míří pouze na [prázdný formulář](https://github.com/JendaNDT/Eternal-Arena/issues/new). Adresa nemá dotaz s daty hráče. Obsah zveřejní až hráč na GitHubu pod svým účtem. Alternativou je předat uložené TXT vlastní cestou. Při problémech už při startu použij [Hlaseni.txt](../Tools/Play/Hlaseni.txt).

### Co je v podkladu

- Verze, mapa, téma a četnost u chyb. Podle aktuálního pohledu se doplní obrazovka, režim, role, počty lidí a botů, čas kola, fáze vody, zbraň a poloha v aréně. XYZ jsou herní metry.
- Volitelně grafické rozhraní, rozlišení, profil, stav zvuku a časy snímků. Při hraní drží klient v paměti posledních 300 intervalů mezi aktualizacemi. Po alespoň 30 vzorcích vypíše 95. percentil a maximum v ms. Čas v otevřených nabídkách se do okna nezapočítává. Při spuštění jiného zápasu se počítá od začátku. Snímek obrazovky nebo zatížení PC může maximum ovlivnit.
- Výstup vychází z vyjmenovaných polí. Nezahrnuje IP adresy, kód LAN, identitu hráče, cestu uživatelského profilu, logy, snímky ani parametry příkazové řádky. Běžné hraní samo žádný formulář neukládá. Ovládání včetně exportu zůstává na klientovi.

## Předání a obnova

| Položka | Hodnota |
| --- | --- |
| Herní zdroje a vstupy Win64 Shipping | `a11dd31f88b7b14f488b2d5d9315ec2f659daa13` |
| Verze projektu a mapa | `0.7.0.15` · UE 5.9.0 · `/Game/Maps/L_Priliv` |
| Soubor pro hráče | `Eternal-Arena-0.7-O-Demo-Windows.zip` · 276 258 922 B |
| SHA-256 archivu | `f96fc75fc17d8ba04a73fd99de85fed971788b83bb0239b91e2d120e697e1438` |
| Obsah po rozbalení | 51 souborů · 432 843 608 B |

[Český text k vydání](Demo-0.7-O.md) je připravený k použití. Při schváleném vydání přilož pouze označený ZIP pro hráče a `Windows.sha256`. Složky se snímky, výsledky testů a soupis zdrojů jsou oddělené. Archiv je nepodepsaný. Podpisy obou přibalených instalačních souborů Visual C++ ve výstupu UE jsou platné a patří Microsoftu. Na tomto PC už knihovny byly přítomné, nic se neinstalovalo.

Při výměně balíčku vytvoř nový archiv i kontrolní součet a aktualizuj text vydání. Původní ZIP zachovej. V případě zásadního problému přejdi celou skupinou na předchozí ověřenou verzi v samostatné složce. Nevkládej staré EXE do nových dat. Při třídění hlášení spoj stejné projevy u stejné sestavy. Nejdřív ověř pády, ztrátu dat a nemožnost spustit nebo dokončit zápas, potom plynulost a ovládání. Náměty eviduj zvlášť.

## Výsledky tichých zkoušek

### Distribuční sestava

Z čistého klonu se přeložil editorový cíl a samostatná hra Shipping. Příprava obsahu UE skončila bez chyb a varování. Před zipováním, po rozbalení a po předání souhlasilo 136 vstupů projektu, 14 souborů virtuálního systému UE a kompletní výstup. Hra prošla z cesty s mezerami a diakritikou. V oddělené kopii kontrola správně rozpoznala změněný `0-START.txt` i chybějící `Hlaseni.txt`.

| Režim | Zkouška v běžícím UE | Výsledek |
| --- | --- | --- |
| Direct3D 11, 1280 × 720 | Hostitel, druhý proces a tři boti. Host pokračoval po odpojení druhého klienta. | 4 TXT, výstraha v kroku 3 300, příliv 4 200, návrat z Classic s osmi účastníky. |
| Direct3D 12, 1920 × 1080 | Jeden klient a boti. Na jednom PC souběžně běžela kompilace, jiné testy a ukládání snímků. | 4 TXT, výstraha zachycena v kroku 3 302, příliv 4 200. Vzorkování při vykreslování může přeskočit krok. |
| Direct3D 11, 960 × 540 | Běžný tichý průchod bez vyvolání formuláře. | Oba režimy, automatický návrat, žádné hlášení. |
| Direct3D 11, 1280 × 720 | Dočasnému profilu blokoval složku pro TXT existující soubor. | Čtyři očekávané chyby zápisu, viditelné upozornění, obsah původního souboru zachován, hra prošla oběma režimy. |

V prvním pracovním průchodu v 960 × 540 test klikl při přechodu z námětu na chybu před překreslením voleb, takže v TXT zůstalo „Občas“ místo „Vždy“. Po rozdělení akcí do různých snímků prošla opakovaná zkouška v malém okně i oba exporty z hotové sestavy. Vždy se kontrolovala nabídka, námět z tréninku bez technické části, týmový zápas za přílivu a suchý Classic. Kontrola ověřila také nepřítomnost testovacího řetězce z příkazové řádky a zachování voleb profilu.

Testy využívají automatizované akce nad stejnými prvky nabídky a ukládání skutečných souborů. Snímky vznikly z vykreslování mimo obrazovku. Při automatizaci jsou zakázané zásahy do systémové schránky a otevření prohlížeče. Fyzický stisk F8, ruční vložení ze schránky a otevření webu ve výchozím prohlížeči čekají na hráče. V repozitáři jsou Issues povolené. Zkušební veřejné hlášení se nevytvářelo.

### Samostatná sestava Development

Druhý čistý klon stejného herního kódu sloužil k regresím, které potřebují diagnostiku. Prošlo 44 testů v Pythonu. V UE prošlo 1 033 kontrol tréninku a samostatná kontrola vstupů. Všech 27 navazujících zkoušek skončilo úspěšně. Audit 82 protokolů potvrdil vypnutý zvuk ve všech procesech. Z toho bylo 31 běhů s obrazem mimo obrazovku a 51 bez grafiky (NullRHI).

| Oblast | Výsledek |
| --- | --- |
| Pohyb a arzenál | 30 průchodů, 9 752 kroků a 313 oprav se zbytkovou odchylkou 0 mm. 35 scénářů arzenálu včetně 16 obnovení stanovišť. |
| Voda | 152 361 kontrol bez chyby a 1 515 úniků botů. Dva klienti v týmech, pozdní příchody v pěti časech v Classic a pauza v kroku 3 477. |
| Classic | Osm klientů, odmítnutí devátého, návrat klienta. Simulátor zahodil 866 z 86 601 paketů, průměrná odezva 108,8 ms. |
| Týmy | Čtyři klienti se čtyřmi boty, plná aréna a opětovné připojení. Simulátor zahodil 686 z 68 536 paketů, průměrná odezva 104,68 ms. Všech 38 startů bez náhradního výběru. |
| Síť | V obou zatížených zápasech maximum 1 160 B z povolených 1 200 B. Veškerý přenos pouze na jednom PC, umělé ztráty, duplicity a zpoždění. |
| Postavy a obraz | 191 424 kontrol kloubů bez chyby, 37 snímků postav a 49 zbraní. Zkoušky nastavení, přenosu profilu, nouzového režimu, nabídky, výsledků a rozložení včetně 960 × 540, 3840 × 1080 a 3840 × 2160. |

### Plynulost při oddělených zkouškách

V souběžném testu exportu na D3D12 obsahovalo jedno hlášení maximum 417,9 ms z posledních 300 snímků při přílivu. Současně se pořizovaly PNG a běželo více procesů včetně sestavování. Tento údaj zůstává v ukázkovém podkladu. Nelze z něj určit konkrétní příčinu ani jej vydávat za typickou dobu snímku. Proto následovala samostatná měření bez souběžného sestavování a ostatních herních zkoušek.

RTX 5080, 1920 × 1080, 100 % rozlišení, limit 240 FPS, bez zvuku, vykreslení mimo obrazovku. Prohlídka měří vždy 7 200 snímků po náběhu. Další průchod používá místo prohlídky autoritativní zápas proti sedmi botům v diagnostické sestavě. Výsledky popisují čas snímků v UE na jednom PC.

| Sestava a scéna | Průměr FPS | 95 % do | 99 % do | Maximum | Nad 25 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Shipping · D3D11 · prohlídka | 239,99 | 4,205 ms | 4,216 ms | 4,287 ms | 0 |
| Shipping · D3D12 · prohlídka | 239,99 | 4,173 ms | 4,184 ms | 4,375 ms | 0 |
| Development · D3D12 · zápas s 7 boty | 239,95 | 4,491 ms | 4,670 ms | 12,622 ms | 0 |

Za celý cyklus bylo v zápase zaznamenáno 28 790 snímků a 7 200 kroků serveru s osmi účastníky. Jeden snímek přesáhl 12,5 ms. Špička z exportu se v této zkoušce neopakovala. Měření bez ukládání PNG nevylučuje záseky při jiné zátěži ani na jiném zařízení.

## Opakování kontrol

Sestav [samostatný balíček](../README.md#sestava-bez-editoru) do nové složky. Pro testy použij rozbalenou hru. Z kořene repozitáře spusť v PowerShellu jednotlivé příkazy postupně. Cesty přizpůsob umístění svého výstupu.

```powershell
$demo = '.\Rozbaleno\Windows\EternalArena.exe'
$dev = '.\Development\Windows\EternalArena\Binaries\Win64\EternalArena.exe'
python -B Tools/Test-Demo.py $demo pair --feedback
python -B Tools/Test-Demo.py $demo solo --api 12 --size 1920x1080 --feedback
python -B Tools/Test-Demo.py $demo solo --size 960x540
python -B Tools/Test-Demo.py $demo solo --blocked
python -B Tools/Test-Demo.py $demo probe --api 11
python -B Tools/Test-Demo.py $demo probe --api 12
python -B Tools/Test-Hitches.py $dev --fps 240 --rhi d3d12 --trace off
```

[Exportní test](../Tools/Test-Demo.py) používá profily v dočasných podsložkách `Generated`. Volba `--feedback` kontroluje strukturu a výběr položek, výstup v češtině, očekávaný počet TXT, chybějící technické údaje při jejich vypnutí a rozměry PNG. Volba `--blocked` vytvoří před testem v dočasném profilu soubor místo cílové složky, ověří ho po testu a nezasahuje do oprávnění Windows. Parametry automatických scénářů se nezapínají při běžné hře. Pro opakování regresí vývojové sestavy použij také [příkazy z N](Priliv-demo.md#jak-test-zopakovat).

Pro hráče stačí [rychlý návod](../Tools/Play/0-START.txt). Doporučená první zkouška ve dvojici je na dvou počítačích se stejnou verzí. Založte zápas bez botů, připojte druhého hráče přes LAN, zkontrolujte výstrahu po 55 s a po odlivu se vraťte do nabídky. Pokud se chyba opakuje, zapište do hlášení i to, na které straně se objevila. Adresu ani kód místnosti nezveřejňujte.
