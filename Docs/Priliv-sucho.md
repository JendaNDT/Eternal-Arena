# Příliv 0.7 A • Suchá mapa

**Co hráč pozná.** Základní hra, nabídka, vstupy, zbraně, rychlost, predikce, kolize i chování botů zůstaly z 0.6. Na W3 se stačí otočit, abys hlídal oba konce mostu. Západní výjezd z jímky je odtud krytý. Vodu v této sestavě nenajdeš.

**Rozhodnutí pro A.** Ponechat všech 37 těles a 14 startů v původních souřadnicích. Z posouzených tras žádná nevyžadovala posun krytu. Automatická část má opakovatelnou referenci. Před přijetím půdorysu zbývá lidský test na samostatných PC, popsaný na konci. [Plán dokončení](Priliv-dokonceni.md) · [interaktivní plán](Priliv-dokonceni.html) · [pravidla 0.6](Tymy.md).

## Co se porovnává

Výchozí [0.6](https://github.com/JendaNDT/Eternal-Arena/commit/be029c7c6b286ca445d80879fad99c0d333400b8), UE 5.9.0, Win64 Development, mapa `L_Priliv`, server 60 Hz. Sestavení z čistého exportu indexu. [Otisky SHA-256 a čísla průchodů](Sucho/summary.json) zahrnují `Priliv.json`, `Priliv.nav.json`, `Movement.json`, `Classic.json` a mapu `L_Priliv.umap`. Žádný z pěti souborů se proti 0.6 nezměnil. Manifest načtený z mapy v balíčku se po rozboru JSON shoduje s úplným výstupem `priliv.build`. Stejně dopadla kontrola s editorem.

### Průchody v obou směrech

[Každý krok a vstup](Sucho/steps.csv) · [souřadnice bran](../Design/Priliv.json) · [měření v C++](../Source/EternalArena/DrySurvey.cpp) · [ověření](../Tools/Test-Dry.py).

| Trasa | Brány | Vpřed, kroky / s | Zpět, kroky / s | Ideál 8 m/s |
|---|---:|---:|---:|---:|
| Vnější okruh `outer` | 20 | 1 891 / 31,517 | 1 894 / 31,567 | 30,02 |
| Vnitřní okruh `inner` | 5 | 604 / 10,067 | 604 / 10,067 | 9,50 |
| Západ `west` | 4 | 251 / 4,183 | 251 / 4,183 | 3,96 |
| Východ `east` | 3 | 242 / 4,033 | 242 / 4,033 | 3,96 |
| Most `bridge` | 6 | 319 / 5,317 | 319 / 5,317 | 5,24 |
| Obchůzka `detour` | 6 | 421 / 7,017 | 416 / 6,933 | 6,43 |

Znaménko + sleduje `routes_xyz`, − obrací pořadí bodů. Výchozí postoj je stoj na zemi, rychlost nula, směr na další bod. V režimu záznamu řídí vstup vpřed azimut k bráně s předstihem 0,07 s podle rychlosti. Měří se první konec kroku s vodorovnou vzdáleností ≤ 45 cm a svislou odchylkou < 32 cm od brány. Zastavení není součástí času. Ideál prochází přesně středy a ignoruje rozběh i zatáčení. Výsledky jsou časy tohoto způsobu řízení. Rozdíl pěti kroků mezi směry obchůzky je opakovatelný.

**Jak číst záznam.** Souřadnice v CSV jsou milimetry UE od počátku mapy. Pro metry návrhu použij `(y_mm, −x_mm, z_mm) / 1000`. Hodnota `yaw100` je azimut UE v setinách stupně, 0 sever, 90° východ. Řádek nula je před vstupem. `initial` v JSON nese sklon ve stupních, rychlost XYZ v cm/s a index zbraně. Bez bočního pohybu, sklon i zbraň jsou na dané trase konstantní. Bit 8 znamená alternativní výstřel. `peak` je krok prvního maxima a výška chodidel v mm. `gate` je pořadí právě dosažené brány, `wall` značí dotyk neschůdné plochy nebo počáteční průnik během pohybu kapsle. Běžný kontakt s podlahou či rampou je samostatně v `grounded`. Všech 30 průchodů bez dotyku stěny.

**Opakování.** V samostatném procesu bez socketu spouští test skutečné `FDuel::Simulate` a `ARunner::Advance`. Při přehrávání dostává jen úvodní stav a zaznamenané vstupy. Celkem 9 752 kroků přes 12 tras, 14 cest od startů a čtyři lety. Při shodných vstupech v editoru i balíčku bylo pořadí událostí shodné, rozdíl časů 0 kroků a maximální vzdálenost mezi uloženými polohami 0 mm při rozlišení 1 mm. Požadavek je nejvýše jeden krok a 10 mm. Každý třicátý krok je při samostatné zkoušce korekce lokální odhad vychýlen o 25 cm. Běžný `FDuel::Read` převezme stav starý čtyři vstupy a přehraje je. U všech 313 oprav zbylo 0 mm. Hodnota −1 značí krok bez měření. Skutečný síťový test zvlášť zaznamenal korekci 25 cm.

### Pět stanovišť a čtyři lety

Zleva herní scéna a vzdálenost první překážky po paprsku `ECC_Visibility`. Světlá barva je blízko, zlaté hrany zvýrazňují rozdíl sousedů nad 55 cm. Pro průchodnost rozhodují samostatné zkoušky kapslí. Dekorativní detaily se mohou od kolize lišit. Snímky jsou z herní kamery bez HUD a tras, s pozastaveným rotorem, vodorovné FOV 105°, 1920 × 1080. Kolizní měření má 480 × 270 vzorků na pohled. Surová data `.u16` uvádějí vzdálenosti v cm po řádcích, nejnižší bajt první, nula bez zásahu. Všech 17 otisků hloubky při opakování souhlasilo.

Pořadí řádků je B1 k turbíně, R1 na západ, R2 na východ, pod mostem na sever a W3 k moři. V `views` jsou přesné pozice oka XYZ v cm UE, sklon, azimut a FOV. Oko je 162,4 cm nad referencí chodidel včetně posunu 0,4 cm.

![Pět párů herního obrazu a kolizní vzdálenosti](Sucho/pohledy.jpg)

Řádky D1, D2, D3 a Píst. Sloupce ukazují začátek, polovinu a první dopad. Pohled při letu má jednotný dokumentační sklon −22°, samotný Píst se aktivuje pod úhlem −60°. Záběry vycházejí z pozic v simulaci.

![Tři seskoky a odraz na W3](Sucho/lety.jpg)

| Let | Start a vstup | První dopad v m | Krok / čas |
|---|---|---|---|
| D1 | (32, 12, 4), na jih 4,75 m/s | (32, 15,008, 0) | 38 / 0,633 s |
| D2 | (42, 35,2, 8), na západ 5 m/s | (37,5, 35,2, 0) | 54 / 0,900 s |
| D3 | (31, 44, 4), na sever 4,75 m/s | (31, 40,992, 0) | 38 / 0,633 s |
| Píst | (56,5, 28, 4), na západ z klidu | (46,479, 28, 8) | 65 / 1,083 s |

D1–D3 začínají na hraně ve vzduchu bez dalšího řízení. Původní sada kontroluje také překročení hran ze země. Vrchol Pístu byl 9,256 m nad dnem v kroku 43, zbývalo 92 zdraví a 6 náloží. Původní trénink při 60, 120 a 240 Hz vykonal 100 opakování na frekvenci s odchylkou nejvýše 0,036 m od ideální délky, limit < 0,15 m. Trénink integruje jinak dlouhé intervaly než síťový krok 1/60 s. Přesnost přehrání se vždy srovnává ve stejném režimu.

## Starty a riziko návratu

[Život po životě](Sucho/lives.csv) · [výsledky podle kola a místa](Sucho/matches.json) · [data startů](../Design/Priliv.json).

První část tabulky vychází z kontrolního průchodu bez soupeřů. Úhel mapy je po směru hodinových ručiček od východu. Uvádím počet z ostatních 13 pevných startů s výhledem na střed těla nebo oči hráče. Za lomítkem je počet takových směrů uvnitř vodorovných 105° před hráčem. Nezáleží na tom, kam se dívá protivník. Zkouška používá stejnou viditelnost jako hodnocení startu.

Pro kryt je protivníkem nejbližší z viditelných startů. Ze stoje testuji 24 směrů po 15°, vždy rovně 135 kroků, bez skoku. Čas označuje začátek nejčasnější série 15 kroků kryjících tělo i oči. Pomlčka znamená, že se v 2,25 s nepodařilo celou sérii najít. „Skrytý“ znamená nulovou výchozí viditelnost. U S4 stačí nepatrný pohyb za hranu, neznamená to bezpečí proti pohyblivému cíli. V JSON je `cover` krok a azimut UE, `on_path` navíc samostatně měří kryt při běhu ke zbrani. Nula značí chybějící sérii.

Pro první zbraň vede nejkratší nalezená cesta po hranách běhu a ramp [grafu](../Design/Priliv.nav.json) bez seskoku, Pístu či přestřelky. Měří se skutečné přidělení serverovou funkcí `Supplies` po pohybu, se všemi stanovišti na začátku připravenými. Čas není optimem pro zkušeného hráče. Poslední dva sloupce pocházejí ze zápasů.

| Start | Úhel | Výhled / vpředu | Hrozba | Kryt v s | Zbraň a čas v s | Odkryté návraty | Úmrtí ≤ 3 s |
|---|---:|---:|---|---:|---:|---:|---:|
| S1 | 90° | 1 / 1 | S12 | — | W2 · 0,917 | 0/56 | 1/56 |
| S2 | 90° | 2 / 2 | S12 | 0,233 | W2 · 1,700 | 0/32 | 2/32 |
| S3 | 0° | 1 / 0 | S7 | 0,333 | W2 · 3,800 | 1/18 | 1/18 |
| S4 | 90° | 1 / 1 | S7 | 0,017 | W1 · 3,317 | 3/41 | 1/41 |
| S5 | 90° | 0 / 0 | — | skrytý | W1 · 2,250 | 0/49 | 0/49 |
| S6 | 180° | 3 / 2 | S7 | 1,317 | W1 · 1,150 | 1/20 | 1/20 |
| S7 | 270° | 3 / 3 | S6 | — | W1 · 3,550 | 3/53 | 3/53 |
| S8 | 270° | 2 / 1 | S9 | 0,467 | W3 · 3,917 | 2/32 | 0/32 |
| S9 | 270° | 3 / 2 | S8 | 0,767 | W4 · 2,083 | 3/28 | 3/28 |
| S10 | 90° | 0 / 0 | — | skrytý | W4 · 1,017 | 0/54 | 2/54 |
| S11 | 270° | 4 / 2 | S12 | 0,833 | W4 · 2,150 | 0/7 | 0/7 |
| S12 | 270° | 5 / 2 | S11 | 0,533 | W2 · 2,117 | 1/23 | 0/23 |
| S13 | 90° | 1 / 0 | S12 | 0,200 | W5 · 1,967 | 1/13 | 2/13 |
| S14 | 180° | 2 / 1 | S11 | 1,367 | W5 · 4,417 | 0/8 | 3/8 |

**Jak číst jmenovatele.** Server zaznamenal 466 životů v aktivních kolech, z toho 437 návratů po smrti. Vyloučeno 29 úvodních nebo nově připojených životů a tři návraty živé při konci před 180. krokem. Smrt po odpojení je označená zvlášť. Z 434 hodnotitelných návratů mělo 15 alespoň jednu přímou hrozbu před prvním pohybem, u 13 byla hrozba vpředu. Novou zbraň získalo během života 177 z 434, pro tyto úspěchy byl medián 197 kroků, tedy 3,283 s. Výsledek zahrnuje volbu cesty, přestřelky i obsazená stanoviště.

**Na co se zaměřit.** Rychlá smrt nastala 19× ze 434 (4,38 %). Pouze u jednoho z těchto 19 měl soupeř přímý výhled v prvním kroku. Všech 19 bylo ve hře každý proti všem, z toho 15 v jediném osmičlenném kole. U řízených síťových klientů šlo o 9 ze 160, u botů 10 z 274. Závěr o lidském chování zatím nelze udělat.

- **S14** má nejdelší měřený přístup ke zbrani a 3 rychlá úmrtí z 8. Dvě byla v F8 a jedno v F4. V okamžiku návratu bez přímého výhledu při všech osmi pokusech. Při dalším hraní sledovat především první zatáčku a volbu směru z jímky.
- **S13** zaznamenal 2 ze 13, obě v F8. U **S9** byla 3 z 28 napříč třemi velikostmi FFA. Porovnat dostupnost W4 s tím, co hráč při návratu skutečně vidí.
- **S1 a S7** nenašly proti pevné hrozbě v krátké přímé zkoušce souvislý kryt. S1 má naopak nejrychlejší přístup k W2. **S12** má pět možných směrů ohrožení, ale žádnou rychlou smrt ve 23 návratech. Samotné počítání přímek nevystihuje riziko při hře.

### Co lze kontrolovat z W3

[Stopy z balíčku](Sucho/sight.csv) · [stopy editoru](Sucho/sight-editor.csv). Mřížka po 0,5 m do poloměru 1,5 m od W3 dává 29 přípustných postojů. Na každé ze čtyř ramp je 13 řezů od dolního po horní konec. Pět pruhů od −2 do +2 m je v ose Y u R1/R2 a v ose X u R3/R4. Viditelnost středu těla nebo očí dává jeden bit, od nejnižšího pro −2 m. Celkem 7 540 cílových bodů. Výjezd je pokryt, pokud lze vidět alespoň jeden z pěti bodů horního řezu, vždy ze stejného místa s možností otáčení.

- **Výjezdy z jímky R1 a R2** společně 0/29. R1 je ve všech 1 885 bodech zakrytá, na R2 je viditelných 209 z 1 885 bodů po celé délce, žádný na horní hraně. Tato definice nezahrnuje nepřímou střelbu.
- **Přístupy na most R3 a R4** společně 29/29. Hráč musí měnit směr pohledu. V balíčku bylo odkryto 1 197 a 951 cílových bodů. V editoru vyšel o jeden méně na R4. Z bodu (45,5 / 27,5) k pruhu X = 48 ve vzdálenosti 11/12 délky R4 prochází paprsek přesně rohem K16 (47 / 33). Rozdíl se opakoval, nedotýká se horního řezu ani průchodu kapsle. Obě sestavení mají vlastní úplný vzor pro kontrolu jediného rozdílu.
- **V zápasech** bylo v okolí W3 na podlaze celkem 3 069 hráčských kroků, tedy 51,15 hráčských sekund. V každém šlo po otočení vidět na obě horní hrany R3/R4, nikdy společně na R1/R2. Ani jednou tu hráč nezůstal půl sekundy při rychlosti do 0,1 m/s. Pro skutečné držení pozice proto nemáme vzorek. Při 6 ze 445 fragů stál připsaný střelec v půdorysu mostu do 10 cm od jeho podlahy v okamžiku smrti soupeře. U projektilu se místo může lišit od místa výstřelu. B1 se v šesti kolech sebralo 64×.

## Skutečné zápasy a regrese

Šest úplných kol z výsledné sestavy. Jeden server a samostatné klientské procesy na stejném PC, bez zrychlení. Všechny klientské vstupy byly automatizované. F znamená každý proti všem, T týmy. Úroveň botů 4 u dvojic, jinak 3. Ve větších kolech nastoupil jeden klient s boty a zbývající klienti se připojili po začátku. Počet je dosažené obsazení. Shoda je jeden porovnaný snímek výsledkové tabulky daného klienta se serverem. U F je uvedeno vítězné skóre, u T body Vlna ∶ Žár.

| Kolo | Klienti + boti | Kroky | Čas v s | Výsledek | Shody | Průměr RTT v ms | Úmrtí ≤ 3 s |
|---|---:|---:|---:|---:|---:|---:|---:|
| F2 | 1 + 1 | 36000 | 600,000 | 15 | 602 | 19,78 | 1/25 |
| T2 | 1 + 1 | 36000 | 600,000 | 12 ∶ 19 | 602 | 19,65 | 0/31 |
| F4 | 1 + 3 | 25775 | 429,583 | 25 | 431 | 19,87 | 3/91 |
| T4 | 1 + 3 | 26381 | 439,683 | 31 ∶ 35 | 441 | 19,7 | 0/64 |
| F8 | 4 + 4 | 13181 | 219,683 | 25 | 875 | 19,37 | 15/159 |
| T8 | 4 + 4 | 12803 | 213,383 | 35 ∶ 30 | 849 | 94,4 | 0/64 |

**Síť.** Celkem 3 800 porovnaných tabulek. Dvě kola po 36 000 krocích trvala podle hodin serveru 599,991 a 599,990 s. Protokol zůstává `0x45410601`. T8 přes místní simulaci sítě přeneslo 180 751 datagramů na vstupu simulátoru, ztraceno 1 808, duplikováno 1 641 a dodatečně zpožděno 2 524. Největší velikosti v pořadí vstup, hráči, svět, efekty, odmítnutí byly 144, 1 144, 348, 236 a 32 B. Ověřen návrat klienta do slotu s původním číslem a statistikami i odmítnutí devátého. Limit 1 200 B dodržen. Pro párový klientský test nebyla použita veřejná síť.

**Přehrání síťového vstupu.** [První život klienta v každém kole](Sucho/openings.csv) obsahuje až 300 kroků zpracovaných serverem. V T4 skončil první život po 208 krocích. Ze stejného startu se v izolaci přehrálo 1 708 kroků s nulovou odchylkou uložených mm a stejným kontaktem se zemí. Převzaté jsou vstupy včetně stranového pohybu a míření, žádná měřená poloha se nevkládá zpět do simulace. Tato zkouška reprodukuje pohyb zaznamenaných začátků. Úplná kola měří živý průběh, průběh boje se při novém spuštění může lišit.

| Zkouška | Výsledek |
|---|---|
| Python | 22 původních kontrol a 6 kontrol A včetně záměrného posunu o 11 mm, změny vstupu a falešného kontaktu |
| Editor | BotLayers a EditorPlay úspěšné, 40 kontrol klávesnice v Play |
| Pohyb a ovládání | 1 033 kontrol bez chyby, vstupní test bez chyby, aktivní zvuk, 5,60 m běžný skok a výška 1,225 m |
| Trénink 1920 × 1080 mimo obrazovku | Při limitech 60 / 120 / 240 bylo naměřeno 59,99 / 119,98 / 239,99 FPS. Z tohoto měření nelze odvodit výkon v plném zápase. |
| Nabídka | Hlavní EXE, 6 obrazovek, dvojice oken, pravidla týmů 55 kontrol bez chyby |
| Arzenál | 35 scénářů, 16 obnovení, zásahy, zóna a zhoršená síť. Průměr RTT 93,2 ms. Samostatně běžné vstupy, odmítnutí chybného kódu a sólo sběr W1 |
| Classic bez botů | Další 4 přímí klienti a 8 přes simulátor, maxima 22 a 46 živých projektilů. U osmi ztráta 862 z 86 141 datagramů, přehled 1 144 B a paket světa až 1 028 B |
| Boti | V šesti závěrečných kolech neporušili kontrolu pohybu ve vyhodnotitelných oknech 6 a 12 s. Test při 4 Hz hledá úhlopříčku obálky poloh pod 3 a 8 m v jednom životě. Navíc vykreslený týmový běh 4 klientů + 4 botů na přímé lince s opětovným připojením |

## Opakování na Windows

Použij Python 3 a vývojové sestavení podle [README](../README.md). Příkazy spouštěj z kořene projektu v PowerShellu. Výstupní adresáře měření musí být nové, aby se nesmazala původní reference. Pro čerstvý pokus zvol jiný název složky. Pro testy používej vnitřní binárku. Pro běžnou hru stačí dvojklik na hlavní `Windows\EternalArena.exe`.

```powershell
$win = (Resolve-Path '..\Hratelne-0.7-A\Windows').Path
$game = Join-Path $win 'EternalArena\Binaries\Win64\EternalArena.exe'
python -B -m unittest discover -s Tools
python -B Tools/Test-Dry.py $game Generated/kontrola --render
python -B Tools/Test-Dry.py $game Generated/novy-zaznam --record --render
./Tools/Test-Priliv.ps1 -Game $game -Measure
python -B Tools/Test-Harbor.py "$win\EternalArena.exe" --pair
python -B Tools/Test-Duel.py $game --normal
python -B Tools/Test-Duel.py $game --solo
python -B Tools/Test-Duel.py $game --impaired
python -B Tools/Test-Classic.py $game --players 4
python -B Tools/Test-Classic.py $game --players 8 --impaired
python -B Tools/Test-Bots.py $game --teams --clients 4 --bots 4 --level 3 --seconds 65 --rejoin --render --split
```

[Zkoušku tras](../Tools/Test-Dry.py) lze spustit i s cestou k `UnrealEditor-Cmd.exe` místo hry. Vyžaduje sestavený modul editoru. Pro Play spusť v automatizaci editoru `EternalArena.Priliv.`. Volba `--record` ukládá nový průchod řízený podle bran, bez této volby se čtou pevné vstupy z Git reference. Soubor `job.json` v adresáři měření uchovává brány a vstupy, `manifest.json` obsahuje data načtená z mapy. Při přidání nové varianty uchovej původní data. Porovnej nejdřív suchou variantu s původním vstupem, poté nový záznam, trasu i obraz. Rozdíly vysvětli před přijetím nového základu.

### Šest úplných zápasů

Ve Windows spusť tyto příkazy postupně. Lze použít i samostatné procesy s různými automaticky přidělenými porty na loopbacku. `--dry` je pasivní záznam pouze pro místní bezobslužný server ve vývojovém sestavení. Izolovaná zkouška kamery a pohybu při `-DrySurvey` nepřipojuje klienta do sítě. V běžné nabídce se ani jeden režim neaktivuje.

```powershell
$prefix = 'Generated/ref'
foreach ($mode in 'F','T') {
  foreach ($n in 2,4,8) {
    $clients = if ($n -eq 8) {4} else {1}
    $skill = if ($n -eq 2) {4} else {3}
    $extra = @()
    if ($mode -eq 'T') { $extra += '--teams' }
    if ($mode -eq 'T' -and $n -eq 8) { $extra += '--impaired','--rejoin' }
    python -B -u Tools/Test-Bots.py $game --complete --dry --bots ($n-$clients) --clients $clients --level $skill @extra |
      Tee-Object -FilePath "$prefix$mode$n.log"
    if ($LASTEXITCODE) {throw "Selhalo $mode$n"}
  }
}
python -B Tools/Dry-Matches.py $prefix Generated/kola
python -B Tools/Dry-Report.py Generated/kontrola Generated/kola Generated/prehled
```

[Vyhodnocení](../Tools/Dry-Matches.py) čte první řádek každého protokolu jako cestu k lokálním logům a ukládá jen anonymní údaje. PowerShell 5 může zapisovat UTF-16, podporována je i UTF-8. [Galerie](../Tools/Dry-Report.py) vytvoří `index.html` s posuvníkem pro obraz a kolize, tabulkami, podklady a odkazy. Nové živé zápasy budou mít jiné průběhy. Jejich vstupy zůstávají v novém výstupu, regresní přehrání používá archivované začátky.

## Příprava dalšího rozhodnutí

**Jen kontrola plánu mimo hru.** [Číselné zkoušky](../Tools/test_dry_reference.py) pokrývají hranice návrhu `tide_cycle`. Navržené položky jsou `phases_s = [55,5,10,40,10]`, `height_m = 3`, `slow_m_s = 5`, `deep_m = 1.2`, `damage_hp_s = 10`, `lookahead_s = 2`. Kredit zůstává jedinou hodnotou 4 s v Classic. Ve hře se žádný z nových údajů nepoužívá. Přesné intervaly a pravidla popisuje [oddíl 04 plánu](Priliv-dokonceni.md).

Pro kroky 0, 3300, 3480, 3600, 3840, 4200, 6600, 6960 a 7200 byly početně ověřeny i oba sousedé. Dno by bylo hluboké poprvé v kroku 3841. V plánu se S13 a S14 zavírají v 3480 a vracejí v 7200. Obě rampy mají při maximální hladině hranici 1,2 m hloubky 5,4 m vodorovně od spodní hrany. Z uzlu 97 je nejkratší součet úseků k hornímu konci rampy 41,82 m. B1 po sebrání v 54. sekundě má čas obnovy v 84. sekundě, znovu dostupné by bylo ve 120. sekundě. U návrhu dvou 32bitových polí vychází odhad 1 144 + 8 = 1 152 B. Skutečná velikost nové zprávy čeká na budoucí sestavení. Formát 0.6 zůstal beze změny.

**Lidské ověření před uzavřením půdorysu.** Nejdřív dva lidé ve stejné sestavě na dvou PC v důvěryhodné LAN. Jeden drží W3, druhý střídá B1, R1 a R2. Vyměnit strany, ověřit čitelnost cesty, možnost úniku, přechod R3/R4 a dopad Pístu. Pak 4 a 8 účastníků v obou režimech. Oddělit hráče bez botů od smíšených sestav a začátečníky od zkušených. Zaznamenat ke každému kolu režim, počet lidí, boty a úroveň, strany, úplnost, start, čas prvního krytu a zbraně, rychlou smrt, držení W3, zásahy a číslo problematického průchodu. Při opakování rizika nejprve porovnat výběr startu a čitelnost krytu. Rozměry měnit až po samostatném schválení a opakování celé reference. Dvojice Sucho / Cyklus přijdou na řadu až s hratelným cyklem.

**Návrat.** Původní balíček 0.6 zůstává vedle této verze. Pro srovnání stačí spustit jeho hlavní EXE. Zachovej vlastní složky obou verzí, nic nepřegenerovávej.
