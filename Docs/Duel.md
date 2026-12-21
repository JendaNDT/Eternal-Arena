# Příliv 0.2 • pravidla a protokol zkoušek

[Spuštění, ovládání a LAN](../README.md) · [Původní pohybový test](Tests.md) · [Geometrie](Import.md)

## Co platí v souboji

Oba začínají se stejnou Sponou a Pístem. Vyřazení přidá bod, vlastní smrt bod odebere. Skóre zůstává mezi životy a po odpojení hráče se jeho místo uvolní. Hraje se bez časového limitu. V mapě se zatím nesbírá výbava. Zbraně dostane každý hned, aby bylo možné vyzkoušet oba způsoby střelby na obou stranách.

| Režim | Účinek | Cena a prodleva |
|---|---|---|
| Spona A | Okamžitá střelba do 48 m, 14 bodů | Bez omezení munice, automat po 0,12 s |
| Spona B | Kotouč 25 m/s, 38 bodů, nejvýše 1,6 s letu. Jeden odraz od stěny, při dalším kontaktu s mapou zaniká. | Bez omezení munice, 0,65 s |
| Píst A | Střela 32 m/s, do 2 s letu. Přímý zásah 76, jinak až 60 plošně do 3,5 m. | 1 nálož, 0,82 s |
| Píst B | Kužel ±30° do 6 m, 18 bodů a odhoz. Na zemi při míření dolů alespoň 55° následuje vlastní odraz. | 2 nálože, 0,95 s. Odraz navíc stojí 8 zdraví, vyžaduje alespoň 9. |

Levé tlačítko lze držet. Pravé reaguje na nový stisk a při souběhu má přednost. Změna zbraně trvá 0,30 s a nezkrátí již běžící prodlevu. K vyřazení ze 100 zdraví potřebuje Spona osm přesných zásahů. Ideální čas od prvního do posledního je 7 × 0,12 = 0,84 s. Vykreslený test dal 53 kroků čili 0,883 s a průchod se ztrátami 51 kroků čili 0,850 s. Krokování, doručení vstupů a pořizování snímků mění skutečný čas.

**Výbuch.** Server změří vzdálenost k povrchu kapsle. Poškození klesá lineárně ze 60 na nulu. U sebe dostane střelec polovinu. Přímý cíl neobdrží ještě plošnou část. Překážka na trase od místa výbuchu ke středu kapsle zablokuje celou plošnou část. Oba projektily mají poloměr 10 cm, kontrolují celý úsek svého letu a nevstupují přímo do kolize se střelcem. Odražený kotouč může zasáhnout protivníka. Tlaková vlna uděluje vodorovný impuls 8,8 m/s a nastaví svislou rychlost alespoň 3,6 m/s. Vlastní odraz používá stejnou funkci jako trénink, včetně původních rychlostí 9,25 a 14,5 m/s.

**Život.** Po dvou sekundách server vybírá ze 14 startů v datech mapy. Odmítá překryv s mapou a vzdálenost pod 2 m od soupeře. Upřednostní skryté místo nejméně 10 m daleko bez blížící se střely. Hodnotí vzdálenost do 24 m, viditelnost očí a středu, dráhu střely na půl sekundy, užití startu v posledních šesti sekundách a blízkost předchozí smrti. Při úplném obsazení zopakuje výběr za 0,15 s. Ochrana po dobu 0,9 s blokuje i odhoz. Zruší ji palba, odraz nebo přesun přes 3 m. Pádem pod mapu hráč ztratí život. Nový život zahazuje vstupní frontu starého. Rozletěná střela zůstává ve světě do zásahu či konce životnosti. Odpojení odstraní střely daného hráče.

## Jak spolu běží procesy

- [Duel.cpp](../Source/EternalArena/Duel.cpp) spouští samostatnou autoritu jako instanci hry UE s `-DuelHost -nullrhi`. Oba hráči mají samostatný klientský proces `-DuelJoin`. Používají vlastní UDP protokol přes UE Sockets. Server je samostatný proces sestavený ze stejného cíle Game. Nepotřebuje sestavení ServerTarget ani otevřený editor.
- Server postupuje po 1/60 s. [Combat.cpp](../Source/EternalArena/Combat.cpp) vkládá stav obou hráčů postupně do stejného pohybového výpočtu [ARunner](../Source/EternalArena/Practice.cpp). Ten dělí simulaci na úseky nejvýše po 1/120 s a testuje původní kolize úrovně. Pohyb hráčů se vzájemně neblokuje. Střelba pracuje s matematickými kapslemi o poloměru 42 a poloviční výšce 96 cm. Pořadí hráčů se každý krok střídá.
- Každá zpráva klienta obsahuje poslední čtyři očíslované vstupy s identifikátorem života, požadovaným směrem, pohledem, tlačítky a volbou zbraně. Server kontroluje rozsahy, duplicity, stáří a limit fronty, provede nejvýš jeden vstup hráče za krok. Při výpadku simuluje neutrální povel. Zdraví, rozptyl škody, munici, polohu i přidělení bodů vyhodnocuje sám.
- [Stavový paket](../Source/EternalArena/Duel.h) má v této sestavě 1 064 B. Obsahuje poslední potvrzené pořadí, stav obou hráčů, až osm letících střel a kruhovou historii dvanácti událostí. Klient zahodí staré snímky. Po opravě přepočte dosud nepotvrzené povely bez opakovaných zvuků. Malé rozdíly vyhladí vizuálně. Pro soupeře interpoluje polohu a pohled přibližně čtyři kroky za posledním snímkem. Neinterpoluje přes změnu života.
- **Okamžitý zásah** vychází z očí střelce a jeho serverového směru. Server uchovává 17 stavů a pro druhou kapsli kompenzuje odezvu cesty tam i zpět, frontu a interpolaci nejvýše do 250 ms. Odezva vychází z času odeslání serverového snímku a přijetí ozvěny jeho čísla. Platí jen stejný život a ochrana se kontroluje v obou časech. Kryt se posuzuje vůči statické mapě. Projektil a tlaková vlna používají aktuální svět.
- [Obraz](../Source/EternalArena/DuelView.cpp) skládá oblek, zbraně a efekty z lokální geometrie. [HUD a zvuk](../Source/EternalArena/Instruments.cpp) rozlišují vlastní odezvu na stisk od potvrzené škody. Animace je procedurální a zvukové signály jsou syntetické, bez prostorové simulace zvuku.
- Výchozí vazba je výhradně `127.0.0.1`. Režim LAN vyžaduje výslovně adresu hostitele i místního rozhraní v soukromém rozsahu se stejnými horními 24 bity, adresy nekončící 0 ani 255 a kód relace. [Spouštěč](../Tools/Play/Priliv.ps1) předává kód prostředím procesu. Každé spojení navíc kontroluje protistranu, verzi, náhodné číslo klienta a přidělený identifikátor. Kontrolují se velikosti, konečnost čísel, režimy zbraní a meze stavů. Jde o shodné Win64 sestavy s přímým přenosem struktur v důvěryhodném prostředí. Přenos nemá šifrování ani silné ověření identity. Nepoužívej na veřejném rozhraní.
- Po pěti sekundách bez odezvy server uvolní místo. Při prázdném serveru po hře končí za šest sekund, bez prvního připojení za 90 s. Po ztrátě spojení spusť klienta znovu.

## Reprodukce

Z kořene projektu po [sestavení](../README.md) v PowerShellu 7. Python 3.10+ potřebuje pouze standardní knihovnu. Zavři předchozí testovací okna, ať mají měření srovnatelné podmínky.

```powershell
$g = '.\Artifacts\Windows\EternalArena\Binaries\Win64\EternalArena.exe'
python -B -m unittest discover -s Tools
.\Tools\Test-Priliv.ps1 -Game $g -Measure
python -B Tools/Test-Duel.py $g --render
python -B Tools/Test-Duel.py $g --impaired
python -B Tools/Test-Duel.py $g --normal
.\Artifacts\Windows\Priliv.ps1 -Verify
```

[Test-Duel.py](../Tools/Test-Duel.py) podporuje místo hry také cestu k UnrealEditor-Cmd.exe po překladu editoru. Zkoušky běží jen na loopbacku na zvoleném volném portu. Přepínač `--render` vykreslí oba herní pohledy mimo obrazovku a uloží 26 snímků do příslušného adresáře v Generated vedle protokolů. Režim `--impaired` vede provoz každého původního hráče přes vlastní frontu, v obou směrech zdrží paket nejméně o 40 ms a zahodí každý stý s rozdílným posunem. Návrat nového klienta je přímý. Ověřují se skutečné počty, zdržení a odezvy.

[Scénáře](../Source/EternalArena/DuelTrials.cpp) vyžadují sestavení Development a současně `-unattended -DuelLab` na obou stranách. Pozice nastavené na začátku scén vytváří testovací server. Klienti posílají běžné povely. Běžný server testovacího klienta nepřijme. Volba `--normal` používá skutečný režim bez testovacího rozestavení, chybné a správné kódy a události PlayerController. Přepínač spouštěče `-Verify` ověřuje samostatně místní dvojici bez zobrazení oken. Všechny testy lze spustit bez druhého člověka.

## Naměřeno v sestavě Windows Development 0.2

Údaje tabulky pocházejí z prvního úplného srovnání revize `fe7383c`. Po něm následovala oprava upozornění na munici a nový průchod z čistého klonu, popsaný níže.

| Scéna | Výsledek při místním spojení i při ztrátách |
|---|---|
| 1 • pohyb a oprava | Druhý hráč viděl běh, vrchol 122,5 cm a otočení na 125°. Po odchylce 25 cm přišla oprava, po zastavení rozdíl 0,000 cm. |
| 2 • vlastní odraz | Druhý klient viděl vrchol 525,6 cm nad startem. Hráč po dopadu na ochoz zůstal na úrovni 8 m, zdraví 92, nálože 6. |
| 3 • automat a návrat | Osm zásahů po 14, jediná smrt, skóre 1 ku 0. Vykreslený běh vrátil druhého na S10 po 1,983 s se 100 zdraví a osmi náložemi. Vstupy z minulého života server odmítl. |
| 4 • odraz kotouče | Jediný odraz od severní stěny, druhý hráč zasáhl prvního za 38. |
| 5 • přímá střela | 76 bodů právě jednou, soupeři zůstalo 24 zdraví. |
| 6 • vedlejší výbuch | Ve vzdálenosti 200,1 cm od povrchu kapsle odečet 26. |
| 7 • vlna | Odečet 18 a posun soupeře o 4,61 m. |
| 8 • kryt | Překážka zablokovala výbuch vzdálený 152,9 cm. Střelec na odkryté straně ztratil čtyři body. |
| 9 • vlastní výbuch | Druhý hráč po zásahu pod nohy přišel o 30 zdraví. |
| 10 • pohyblivý cíl | Paprsek míjel současnou kapsli a zasáhl historickou za 14. Návrat o 5 kroků místně a 10 se ztrátami. |
| 11 • přímá palba do krytu | Oba zůstali na 100 zdraví. |
| 12 • vyčerpání Pístu | Při pokusech po šesti krocích prošly jen čtyři vlny, mezi nimi minimálně 57 kroků. Nálože klesly na nulu. |
| 13 • ochrana | První střela ukončila ochranu střelce, chráněný cíl zůstal na 100. Další střela po vypršení ochrany snížila zdraví na 86. |

Druhý klient se přidal za chodu. Po odpojení se v novém procesu připojil na uvolněné místo, první hráč zůstal připojený. Server po odchodu obou skončil. V běžném režimu nepřijal klienta s jiným kódem. U obou správných klientů prošly běh, skok, nápověda H, volba Pístu, primární a alternativní palba s poklesem náloží 8 → 7 → 5, návrat na Sponu z NumPadu a pokus o tréninkové R a 9 bez přemístění na start 9.

| Síťová zkouška | Odezva min / průměr / max | Skutečná ztráta v simulátoru |
|---|---|---|
| Windows, 2 × 1600 × 900, přímá | 8,3 / 13,8 / 16,7 ms | Bez přidané ztráty |
| Windows, dva klienti bez vykreslování | 99,8 / 105,3 / 108,8 ms | 81 z 7 968 paketů, přibližně 1,02 % |
| UnrealEditor-Cmd, dva klienti bez vykreslování | 102,7 / 105,6 / 107,3 ms | 91 z 9 011 paketů, přibližně 1,01 % |

Odezvy jsou souhrnem 26 vyhlazených serverových odečtů na koncích scén. V sestavě Windows čekaly pakety v prostřednících průměrně 46,25 a 41,59 ms na průchod. Cílových 80 ms představuje spodní mez cesty tam i zpět. Plánování vláken, simulace a čekání na příští vstup zvyšují naměřenou hodnotu.

**Regrese tréninku.** Prošlo 18 offline testů a 1 033 kontrol v UE při řízených krocích 60/120/240 Hz. Skok 5,600 m, odraz k W3 1,0833 s, sto opakování na frekvenci. Kontrola ovládání skončila bez chyby a s aktivním zdrojem zvuku. Vykreslený sólový průchod 1920 × 1080 mimo obrazovku naměřil 60,00 / 120,00 / 239,99 FPS při příslušných limitech. Tato čísla popisují pouze trénink.

### Závěrečný průchod z čistého klonu

Z revize `50dccbc` byl znovu sestaven editor a celý balíček Windows. Po vyprázdnění Pístu už při přechodu na nový život nezůstává upozornění na chybějící nálože. Kontrola proběhla i na snímku s viditelnou ochranou druhého hráče. Všechny scénáře 1–13 prošly v obou režimech. Při novém náhodném výběru se druhý hráč po smrti vrátil na S7 v přímé zkoušce a na S6 při zpoždění.

| Opakování | Výsledek |
|---|---|
| Dva vykreslené pohledy | Odezva 8,3 / 12,5 / 16,7 ms. Kompenzace u běžícího cíle 5 kroků. Uloženo 26 snímků. |
| Dva klienti se simulací | Odezva 99,4 / 106,6 / 111,8 ms. Kompenzace 11 kroků. Zahozeno 80 ze 7 946 paketů (1,01 %). Průměrné čekání v prostřednících 45,64 a 46,21 ms. |
| Běžná pravidla a spouštěč | Odmítnutí jiného kódu, vstupy obou klientů i kontrolní běh spouštěče prošly. |
| Trénink a editor | Znovu prošlo 18 testů dat, 1 033 kontrol pohybu, vstupy ve hře a 40 kontrol klávesnice v Play. Při inicializaci editoru před otevřením úrovně se dvakrát objevilo obecné hlášení `LogAutomationTest: Error: Condition failed`. Příčina není určená. Samotný test `EternalArena.Priliv.EditorPlay` skončil výsledkem Success a proces vrátil 0. |

**Meze.** Všechna měření jsou z jednoho počítače. Neproběhlo spojení dvou fyzických PC ani zkouška internetu, fyzického ovladače nebo poslechové srovnání. Síťové testy používají vypnutý zvuk. Prověřují reprodukovatelné vstupy, vybrané kolize, časování, připojení a pravidla. Při velkém kolísání časů snímků může dojít k odlišné dráze a korekcím. Test se ztrátami používá pravidelné jednotlivé výpadky, nikoli dlouhé výpadky celé trasy.
