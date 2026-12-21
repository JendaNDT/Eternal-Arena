# Příliv 0.7 I · kratší záseky po první opravě

[První oprava](Priliv-plynulost.md) · [Časy a počty](Prijemka/Stabilita.json) · [Test hostitele](../Tools/Test-Hitches.py) · [Test serveru](../Tools/Test-Review.py)

## Spuštění a návrat

V balíčku **Hratelne-0.7-I-Stabilita** spusť **Windows/Tise.cmd** pro hru bez zvuku. Běžné **Windows/EternalArena.exe** má zvuk. Oba spouštěče používají na Windows ve výchozím stavu Direct3D 11. Pro přímé porovnání slouží **Windows/DX12-Tise.cmd**. Zapne Direct3D 12 jen pro tento běh. Tato volba nemění rozlišení, nastavení detailů ani strop 240 FPS. Obě cesty používají SM5.

Předchozí balíček **Hratelne-0.7-I-Plynulost** obsahuje první opravu a zůstal vedle nové sestavy. Jeho zdroje, nástroje a protokol jsou na [větvi první opravy](https://github.com/JendaNDT/Eternal-Arena/commit/4946356ea58e28cbd399ae71bbffa341b16afb3e). Při srovnávání použij vždy tutéž arénu, obsazení, režim a nastavení. Pro ruční zkoušku zvol Na tomto PC → Každý proti každému → 7 botů → Cyklus.

## Dva různé zdroje prodlev

1. **Čekání při předávání práce grafické kartě.** V původním záznamu CPU první opravy se 19 z 20 snímků nad 12,5 ms překrylo s voláním `FD3D12Queue::ExecuteCommandLists` trvajícím déle než 10 ms. V aktivním cyklu bylo takových volání 35. Nejdelší mělo 31,694 ms. Například v herním snímku č. 3 862 čekalo herní vlákno na vykreslení 19,1 ms, současné předání příkazů trvalo 25,7 ms. Tyto intervaly se nesčítají. Stopa ukazuje místo čekání, jeho hlubší příčinu v operačním systému, ovladači či hardwaru nedokáže rozlišit. V dalším běhu téhož programu bez profilování byl výskyt výrazně menší. Na tomto počítači měla alternativní cesta D3D11 při 240 FPS stabilnější výsledek, proto je v nové sestavě výchozí. Nejde o obecné doporučení pro všechny sestavy.
2. **Přestavování modelů při změně viditelnosti.** V obou původních průchodech bez profilování byla nejdelší prodleva v aktivním kroku 1 200. Tam se v zátěžové zkoušce připraví celá osmička k současné palbě Hřebenem. V běžném zápase se hráči vracejí a mění zbraně jednotlivě. V profilovaném běhu přes D3D11 trvala odložená aktualizace modelů na herním vlákně 10,284 ms. Z toho 38 úseků `ProceduralMeshComponent` zabralo dohromady 10,276 ms. Samotný krok serveru zůstal za celý průchod pod 1 ms.

Nový [přepínač viditelnosti](../Source/EternalArena/PrilivView.h) přepíná jedinou sekci připravené geometrie, když se stav skutečně změní. Udržuje tak vykreslovací reprezentaci mezi schováním a opětovným zobrazením. Používají ho části výstroje, zbraně a ruce, týmové a ochranné značky i odměny a kontrolky na stanovištích. Po odchodu ze zápasu se zdroje uvolní původní cestou. Nevýhodou může být vyšší průběžná spotřeba paměti skrytých dílů, kterou tato zkouška neizolovala. Mapa, kolize, AI, pohyb, síťová pravidla, zranění, čas simulace a scénář salvy jsou beze změny.

## Co se změnilo ve stejném snímku

V každé stopě je rozhodující číslo snímku z logu pro krok 1 200, spárované podle času se záznamem Game Frames v Unreal Insights. Herní čítač měří interval mezi vzorky uvnitř snímku, takže má jiné hranice. Zde jde o tři průchody po 120 s s limitem 240 FPS, hostitelem a sedmi boty, při zapnutém záznamu CPU.

| Sestava | Snímek ve stopě | Přezbrojení v ms | Nejdelší v okolí ±50 ms | Max. v celé stopě aktivního kola | Nad 12,5 ms | Max. ve hře |
|---|---:|---:|---:|---:|---:|---:|
| První oprava, D3D12 | 6 660 | 15,343 | 15,343 | 23,552 | 20 | 21,103 |
| První oprava, D3D11 | 6 650 | 15,529 | 15,529 | 15,529 | 1 | 11,424 |
| Nová verze, D3D11 | 6 678 | 5,554 | 5,554 | 8,109 | 0 | 6,652 |

Při stejném D3D11 klesl čas `DeferredRenderUpdates_GameThread` v kritickém snímku **z 10,2841 na 0,0127 ms**. V tomto úseku zbyl jediný záznam `ProceduralMeshComponent` s délkou 0,0112 ms. Snímek byl o 9,975 ms kratší a dlouhá aktualizace se v okolí výměny neobjevila. Hodnoty z přesného řezu obsahuje oddíl `swap_detail` v datech. Vztahují se k tomuto úseku, ne k ceně vykreslení všech postav.

### Hostitel se sedmi boty při běžném limitu, bez profilování

Měřeno přímo hrou. P99,9 udává čas, do kterého se vešlo přibližně 999 snímků z tisíce. Každý řádek představuje jeden dvouminutový cyklus. Poslední dva následovaly bez restartu.

| Sestava | FPS | p99,9 v ms | Max. v ms | Krok maxima | Nad 12,5 ms |
|---|---:|---:|---:|---:|---:|
| První oprava, D3D12 | 239,84 | 5,063 | 13,984 | 1 200 | 1 |
| První oprava, D3D11 | 239,89 | 5,000 | 10,246 | 1 200 | 0 |
| Nová verze, vynucený D3D12 | 239,85 | 5,183 | 23,555 | 3 | 3 |
| Nová verze, D3D11, první cyklus | 239,98 | 4,982 | 5,743 | 1 389 | 0 |
| Nová verze, D3D11, druhý cyklus | 239,98 | 4,938 | 6,230 | 8 589 | 0 |

Při výchozím nastavení mělo všech 57 591 snímků délku pod 6,24 ms. Samotné zachování geometrie nezaručilo stabilní D3D12. Výskyt delších prodlev se mezi průchody mění, ze tří výkyvů oproti jednomu nelze vyvodit zhoršení výkonu D3D12.

### Server a osm klientů bez omezení FPS

V každé verzi stejná trasa, lehká stopa `frame,bookmark,counters,gpu`, 4 × 120 s, 7 200 kroků a salva 24 hrotů v každém cyklu. První sloupce porovnávají [první opravu](Prijemka/Plynulost.json) přes D3D12 a novou sestavu přes D3D11. Jeden klient vykresloval obraz, sedm dalších a samostatný server běželi bez vykreslování s NullRHI. Spojení přes loopback.

| Cyklus | FPS před / po | Max. před / po v ms | Nad 12,5 ms před / po | p95 / p99 / p99,9 po v ms | Snímků po |
|---|---:|---:|---:|---:|---:|
| Zahřátí | 515,46 / 412,88 | 30,775 / 5,881 | 26 / 0 | 3,012 / 3,371 / 4,116 | 49 541 |
| První | 512,57 / 404,56 | 23,142 / 5,678 | 12 / 0 | 3,096 / 3,499 / 4,245 | 48 545 |
| Druhý | 514,95 / 413,56 | 26,651 / 5,014 | 28 / 0 | 2,999 / 3,354 / 4,213 | 49 628 |
| Třetí | 514,85 / 413,60 | 25,348 / 5,003 | 31 / 0 | 2,978 / 3,322 / 4,010 | 49 632 |

**Po zahřátí** bylo nad 12,5 ms dříve 71 ze 185 085 vzorků, nyní 0 ze 147 805. Nad 25 ms byl poměr 3 proti 0. Nejvyšší p99 serverového kroku po zahřátí činilo 0,3873 ms. Všechny původní limity zkoušky prošly.

**Kompromis** je dobře vidět v průměru bez stropu. Za stejných šest minut klesl z přibližně 514 na 411 FPS, tedy o 20 %. Také p95 se zvýšilo. Při běžném limitu 240 FPS má na tomto PC hra pořád rezervu a přednost dostala kratší maxima. Tyto výsledky platí pro celou novou sestavu. V osmiklientovém testu není cena změny grafického rozhraní oddělena od udržování skryté geometrie.

## Ověření hry a balíčku

- 37 testů podkladů a nástrojů. V UE prošlo 1 033 kontrol pohybu, ovládání bez chyby a 30 reprodukcí suchých tras včetně 313 síťových oprav v 9 752 krocích. Zbytková odchylka 0 mm.
- Vstup do týmového zápasu, připojení a návrat do menu v 1 920 × 1 080 a 960 × 540. V každém rozlišení 55 kontrol týmových pravidel a šest snímků. Přehlídka zbraní v menším okně má 49 snímků. Kontrola animací prošla se 191 424 ověřeními. Širokoúhlá ukázka má 37 záběrů v 1 680 × 720.
- Dvojice síťových klientů prošla 35 scénáři arzenálu včetně 16 obnov. Ve zkoušce přílivu v týmech se šetrným zobrazením prošlo 14 700 vzorků síťového stavu. Odchylka polohy p95 na suchu i ve vodě byla 0 cm.
- Osm klientů v režimu každý proti každému, odmítnutí devátého, návrat do zápasu a shoda výsledků. Ztraceno 862 z 86 117 paketů, průměrná odezva 105,2 ms. V týmech čtyři klienti se čtyřmi boty a opětovné připojení, ztraceno 656 z 65 634 paketů, průměrná odezva 106,06 ms. Žádný bot označený za uvázlého. V obou případech největší datagram 1 160 B. Zpoždění i ztráty byly umělé. Současné běhy funkčních zkoušek nebyly součástí výše uvedeného měření výkonu.
- Devět dvojic snímků tréninku z týchž stanovišť přes D3D11 a D3D12. Po zprůměrování absolutní odchylky přes všechny pixely a kanály RGB v jednom záběru byl nejvyšší rozdíl z devíti dvojic 1,683 ze 255. Čas rotace a vln nebyl uzamčen. Na vybraných záběrech jsou zachované materiály, stíny, postavy, zbraně, značky, hladina a oba výjezdy. Místní složka **Predani-0.7-I-Stabilita/Snimky** obsahuje deset snímků hry a dvojici stejného pohledu u rotoru. Samotná obrazová shoda tréninku neověřuje průběh zápasu.
- Zdroj hry pro místní sestavení je **93408d9** na větvi **dev/priliv-0.7-i-stabilita**. Po zkouškách se oddělily nově vzniklé konfigurace UE. Znovu souhlasí 115 vstupů čisté kopie, 13 herních souborů včetně mapy a 59 souborů sestavy s předávacím manifestem. Přenosný ZIP má SHA-256 `c13bcc275ce626d4f2428c37eca7c5e3607f7091edffe7d02927018d0bf8c56a`. Druhá oprava zůstává místní.

## Jak opakovat

PC s Ryzenem 9 9950X3D a RTX 5080, Windows, UE 5.9.0, Win64 Development. Pro měření 1 920 × 1 080, skutečné vykreslování mimo plochu, 100 % rozlišení, dynamické rozlišení a VSync vypnuté. Všechny testy s `-NoSound`. Výkonové průchody následovaly jeden za druhým. Tabulky zachycují konkrétní průchody, ne záruku na jiných počítačích. Hráče ovládaly skripty a hra. Rozdíly v pohybu soupeřů a zátěži systému mezi průchody zůstávají. Výsledky nepokrývají zvuk, odezvu fyzického displeje ani LAN mezi dvěma PC.

Z kořene repozitáře v PowerShellu, vždy jeden test po druhém.

```powershell
$bin = 'Windows\EternalArena\Binaries\Win64\EternalArena.exe'
$pred = Join-Path '..\Hratelne-0.7-I-Plynulost' $bin
$po = Join-Path '..\Hratelne-0.7-I-Stabilita' $bin
python -B Tools/Test-Hitches.py $pred --fps 240 --trace cpu,frame,bookmark,log
python -B Tools/Test-Hitches.py $pred --fps 240 --trace cpu,frame,bookmark,log --rhi d3d11
python -B Tools/Test-Hitches.py $pred --fps 240 --trace off --rhi d3d12
python -B Tools/Test-Hitches.py $pred --fps 240 --trace off --rhi d3d11
python -B Tools/Test-Hitches.py $po --fps 240 --trace cpu,frame,bookmark,log
python -B Tools/Test-Hitches.py $po --fps 240 --trace off --rhi d3d12
python -B Tools/Test-Hitches.py $po --fps 240 --trace off --periods 2
python -B Tools/Test-Review.py $po server
python -B -m unittest discover -s Tools
```

Nástroje vytisknou složku v `Generated`. Pro překryvy exportuj stopu CPU z Unreal Insights do CSV s úplnou řadou Game Frames a časovačem `FD3D12Queue::ExecuteCommandLists`. K odpovídajícímu příkazu přidej `--read <složka> --ticks <soubor.csv>`. Překryvy se počítají jen při přítomnosti tohoto časovače. Každý snímek se započte jednou, i při několika překryvech. Pro společný návrat vyhledej v logu `REVIEW line step=1200` a ve stejném snímku prohlédni `SendAllEndOfFrameUpdates → DeferredRenderUpdates_GameThread`. Položky `switch_frame` a `switch_ms` odečítají přesný snímek podle času a čítače v logu. `switch_nearby_max_ms` prochází i snímky začínající do 50 ms na obě strany. Pro kontrolu `swap_detail` v tomto snímku vyber na herním vlákně odloženou aktualizaci a sečti délky jejích vnořených úseků `ProceduralMeshComponent`. Surové stopy a osobní konfigurace UE se nepřibalují.
