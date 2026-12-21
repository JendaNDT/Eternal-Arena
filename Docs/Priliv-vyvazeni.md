# Příliv 0.7 J · návrat do souboje

[Mapa návratů](Prijemka/Vyvazeni.svg) · [Tabulka](Prijemka/Vyvazeni.csv) · [Měření po kolech](Prijemka/Vyvazeni.json) · [Návod](../README.md)

## Co zkusit v sestavě pro demo

V místní sestavě **Hratelne-0.7-J** otevři **Windows/Tise.cmd** pro tichou hru. **Windows/EternalArena.exe** spouští hru s běžným zvukem. Na prvních pár minut doporučuji **Na tomto PC → Týmový souboj → 3 boti → obtížnost 2 → Cyklus → Spustit zápas**. Pro největší tlak na starty zvol **Každý proti všem → 7 botů → obtížnost 3**. Na všech PC v LAN použij tutéž verzi J.

Po smrti máš dvě sekundy do návratu. Nahoře pod časem zápasu pak vidíš oba limity ochrany. Jeden ukazuje čas, druhý rezervu k hranici okruhu kolem startu. Tyrkysová čára ukazuje menší z obou zbývajících podílů. Můžeš se otočit a vběhnout za roh. První výstřel nebo úspěšný sběr ochranu okamžitě ukončí. Po opuštění okruhu ji návrat dovnitř neobnoví. Proud působí i při ochraně.

## Co se změnilo

- **Rozběh.** Čas zůstává 0,9 s. Okruh se zvětšil ze 3 na 6 m pro hráče i boty v obou režimech. Při běhu 8 m/s by 3 m bez rozběhu odpovídaly jen 0,375 s. Nová vzdálenost dává prostor pro první změnu směru. Počítá se prostorová vzdálenost od startu. Klient používá stejnou hranici při predikci a při opravách. Klient a hostitel potřebují stejnou verzi.
- **Výběr po smrti.** Server stále odmítá obsazená a brzy zaplavená místa. Zůstává výhoda chráněného startu, vlastní strany v týmech i kontrola střel, polí a poslední smrti. U kandidátů nově prověřuje dva body v prvních zatáčkách. Na S5 může být hráč schovaný za K4 a přesto vběhnout přímo do střelby u H3. Server sleduje tělo a oči u obou výběhů, nejsilnější příspěvek počítá od každého soupeře jen jednou. Spojenci a mrtví se do rizika nezapočítávají.
- **Váhy.** Do 30 m ubývá příspěvek s dálkou lineárně ze 17 bodů při míření do výběhu (skalární součin přes 0,87), jinak z 11 bodů. Součet má strop 22. Při siréně má ještě otevřený start na dně srážku 8 bodů. Zákaz S13 a S14 dvě sekundy před přítokem zůstává bez výjimky. Použitý start má šest sekund nižší pořadí podle 360 kroků simulace. Pauza ani rychlost počítače tuto dobu nezkrátí.
- **Obsazená aréna.** Jen ve volném souboji při nejméně šesti účastnících má S3, S4, S5, S9 a S14 malou srážku 5, 4, 3, 6 a 5 bodů. S3 a S14 mají dlouhou cestu ke zbrani, S4 a S5 sdílejí přístup přes K4, S9 má tři výchozí průhledy. V referenčních zápasech se na těchto cestách opakovaly rychlé ztráty. Žádné místo není kvůli vahám zakázané. Pořadí platí stejně pro všechny.
- **Rozsah.** [Body a váhy](../Design/Priliv.returns.json) se balí do hry a vstupují do kontroly shody pravidel v síti. [Výběr](../Source/EternalArena/Combat.cpp) používá aktuální stav serveru. Botům nepředává polohy skrytých protivníků. Mapa má nadále stejnou geometrii, fyziku, zbraně, zásoby, chování botů a cyklus vody. Zprávy nepřenášejí žádné nové údaje o ostatních hráčích.

## Výsledky

Soubor obsahuje 68 kol. Šest desetiminutových s původní I, 28 desetiminutových s J, deset dalších s J podle běžných herních limitů a 24 v oddělené simulaci srovnávající obě varianty. Žádného účastníka neovládal člověk. Přípravné běhy a opakované kontroly se do tabulek nepočítají.

**Měřítko.** Stejně jako v [suché referenci](Priliv-sucho.md) počítám pouze návraty po smrti. Nový život buď skončil smrtí, nebo trval aspoň 180 kroků. Úmrtí během prvních 180 kroků včetně přesné hranice je rychlé. První start a neukončený krátký život na konci kola do poměru nevstupují. Podíly jsou ze součtu čitatelů a jmenovatelů. Nad 10 % nebo při nárůstu při zaplavení přes 5 procentních bodů se podle [plánu](Priliv-dokonceni.md) prošetřuje výběr startu. Pod 30 návratů je výsledek jen orientační.

### Kontrolované srovnání

V zabaleném UE běželo 12 dvojic zrychlených kol bez síťových klientů, vždy osm botů úrovně 3. Šest nezávisle zvolených počátečních hodnot mimo ladicí sérii, každá na suchu a při cyklu. V obou ramenech každé dvojice souhlasilo všech osm počátečních míst i čísel životů. Vstupy se po začátku kola vyvíjely podle hry. Každé kolo zahrnuje 36 000 aktivních kroků a případné prodloužení. Kontrola I v této sérii používá staré pořadí a okruh 3 m uvnitř J. Obě varianty měří šest sekund od posledního použití startu v herních krocích. Jinak by zrychlený běh zkreslil staré měření podle hodin počítače.

| Stav | Kontrola I | J | Změna | Lepší dvojice |
|---|---:|---:|---:|---:|
| Sucho | 295 / 2 717 · 10,86 % | 264 / 2 718 · 9,71 % | −1,14 bodu | 4 / 6 |
| Cyklus | 410 / 2 931 · 13,99 % | 348 / 2 882 · 12,07 % | −1,91 bodu | 5 / 6 |

Rozdíly v tabulce počítám před zaokrouhlením. Zlepšení v součtu se neprojevilo v každém kole ani na každém místě. Při cyklu se počet rychlých úmrtí při přímé viditelnosti v okamžiku startu téměř nezměnil (85 ze 574 proti 86 z 591). Největší rozdíl je po startu za krytem (325 z 2 357 proti 262 z 2 291). V J má S4 stále 55 z 251, S9 29 ze 115 a S14 15 z 69. S14 vyšlo při zapnutém cyklu hůř než 14 ze 79 v kontrole. V plné aréně při hře každý proti každému tedy zůstává důvod ověřit první zatáčky s lidmi. Nedoporučuji dál prodlužovat ochranu bez zkoušky proti člověku, který by ji mohl využít k přiblížení.

Při zapnutém cyklu utrpěl bot v prvních třech sekundách zásah ještě před vlastním výstřelem v 265 z 2 931 návratů v kontrole a ve 196 z 2 882 v J. Ve stejném kroku se pořadí událostí neposuzuje. U 179 ze 348 krátkých životů v J bot vystřelil během prvních 54 kroků. Jen u 18 nedošlo ani k jednomu výstřelu, v kontrole jich bylo 16. Větší poloměr ochrany tedy sám o sobě nezaručí bezpečný start. Pořád má smysl už v prvních metrech hledat kryt.

**Jak probíhalo ladění.** Při prvním načtení nových dat se část pravidel četla z nesprávného souboru. Opraveno oddělením pořadí načítání. Samotné hodnocení výběhů s dosahem 21 m v prvních čtyřech zrychlených hrách dalo 250 rychlých ztrát z 1 861 proti 255 z 1 884 ve srovnání. Rozdíl byl malý. Ověřil jsem také okruh 6 m a různé dosahy hodnocení. Tyto pilotní běhy sloužily k volbě parametrů. První kontrolu po zabalení jsem vyřadil z párového hodnocení, protože se pravidla lišila už v rozcvičení a měnila pořadí startů. Oprava změnila výhradně zkušební srovnávací režim. Tabulka používá nové běhy po opravě.

### Co měřila hotová hra

Samostatné procesy Win64, server a jeden automatizovaný klient s jedním, třemi nebo sedmi boty na úrovni 3. Ve stejném testu běžely i skutečné binární soubory I pro osm účastníků. Kola běžela v reálném čase na jednom PC, několik souběžně, s vypnutou grafikou a zvukem. U těchto desetiminutových měření je záměrně vypnut konec na fragy, aby každá varianta prošla stejnou dobou. Skóre, zásahy, zásoby, starty i ochranu počítá běžná simulace. Každý sloupec znamená samostatnou sadu zápasů. Mezi verzemi se trasy i chování účastníků liší. Pro přímé rozhodování má vyšší váhu párové srovnání výše.

| Osm účastníků | I · rychlá úmrtí | J · rychlá úmrtí |
|---|---:|---:|
| Každý proti všem, Sucho | 93 / 907 · 10,25 % | 75 / 882 · 8,50 % |
| Každý proti všem, Cyklus | 129 / 974 · 13,24 % | 96 / 952 · 10,08 % |

U plné arény s přílivem připadlo v J na S9 celkem **13 ze 46** proti původním **15 ze 63**. S9 se používá méně, přesto je podíl rychlých úmrtí mezi tamními návraty vysoký. U S4 je to 15 z 88 proti 27 ze 104. U S5 na suchu se výsledek naopak zhoršil ze 16 ze 151 na 25 ze 142. Na S14 při cyklu nikdo rychle nezemřel, ale pouhých 17 návratů k závěru nestačí. Rozdíl mezi dvěma mokrými zápasy J je výrazný i v součtu (12,4 % a 7,8 %).

![Starty S1 až S14 a rychlé ztráty](Prijemka/Vyvazeni.svg)

V plné aréně při hře každý proti každému se hráči u W3 zdrželi na suchu v J celkem 44,0 hráčosekundy a při cyklu 54,9. Jde o čas s nohama na mostě do 1,5 m od stojanu, sčítaný přes všechny hráče v obou kolech. Se zapnutým cyklem odtud a z ostatních míst na mostě přišlo 38 z 952 připsaných fragů (3,99 %), na suchu 29 z 890 (3,26 %). Na W3 proběhlo 48 a 46 sběrů, u B1 na dně 19 a 36. Při zaplavení se 18 úniků botů dokončilo přes R1 a 17 přes R2. Na suchu není potřeba před vodou utíkat.

### Výsledky podle obsazení

| Účastníci v J | Kol na variantu | Do 3 s, Sucho | Do 3 s, Cyklus | Fragy z mostu, Sucho | Fragy z mostu, Cyklus |
|---|---:|---:|---:|---:|---:|
| Každý proti všem · 2 | 2 | 0 / 31 · 0,00 % | 0 / 36 · 0,00 % | 1 / 31 · 3,23 % | 0 / 25 · 0,00 % |
| Každý proti všem · 4 | 2 | 3 / 269 · 1,12 % | 3 / 245 · 1,22 % | 7 / 273 · 2,56 % | 16 / 235 · 6,81 % |
| Každý proti všem · 8 | 2 | 75 / 882 · 8,50 % | 96 / 952 · 10,08 % | 29 / 890 · 3,26 % | 38 / 952 · 3,99 % |
| Týmy · 2 | 4 | 0 / 65 · 0,00 % | 2 / 83 · 2,41 % | 1 / 65 · 1,54 % | 2 / 67 · 2,99 % |
| Týmy · 4 | 2 | 2 / 167 · 1,20 % | 3 / 139 · 2,16 % | 1 / 168 · 0,60 % | 9 / 126 · 7,14 % |
| Týmy · 8 | 2 | 2 / 425 · 0,47 % | 3 / 349 · 0,86 % | 10 / 433 · 2,31 % | 18 / 349 · 5,16 % |

Původní dvě dvojice týmových duelů daly jen 28 a 26 návratů. Po doplnění dalších dvou dvojic je každá z dvanácti podmínek nad 30. V 28 zápasech J bylo celkem **3 643 hodnocených návratů**, 3 119 u botů a 524 u klienta. Z nich 189 skončilo do tří sekund, z toho pět bez jediného výstřelu. Běžná doba zápasu se podle hodin serveru pohybovala mezi 599,976 a 599,991 s. U všech 16 856 kontrolovaných stavů seděla celá výsledková tabulka.

- **Most.** Největší rozdíl mezi suchem a cyklem je u čtyř hráčů v týmech, přibližně 6,55 procentního bodu. Zůstává pod hranicí 15 bodů z plánu. Žádný z 15 373 vzorků na W3 při cyklu nedával přímý výhled na obě únikové rampy zároveň. Oba nástupy na most vidět byly. Vzorky vznikaly za pohybu, v těchto kolech se nikdo neudržel půl sekundy téměř v klidu přesně u W3. Stacionární kontrolu 29 pozic doplňuje suchá reference.
- **Proud.** Ve čtrnácti zápasech s vodou způsobil proud 4 z 1 528 úmrtí botů. Tři se připsala soupeři. Jediné úmrtí bota bez takové zásluhy způsobil proud. V `MT4W3b` vyběhl bot s 27 HP při výstraze přes R2, později spadl z východního okraje zpět. V kroku 11 151 začal nový únik s odhadem 7,65 s. Při hlubokém ponoření stačilo jeho zdraví jen na 2,7 s. Na posledních 2,25 s záznamu se posunul přibližně o 10,6 m, takže neuvízl. Z jediného takového případu nelze odvodit potřebnou úpravu poškození.
- **Řízený klient.** U něj šlo o 84 z 286 úmrtí, z toho 59 bez připsání soupeři. Těchto 59 zároveň představuje všechna jeho úmrtí bez zásluhy soupeře. [Vstupy testovacího klienta](../Source/EternalArena/BotTrial.cpp) sledují viditelný cíl a mění směr, na sirénu nereagují. Tyto výsledky jsou užitečné pro kontrolu proudu, skóre a návratů. Nevypovídají o tom, zda lidé varování pochopili.
- **Úniky.** Ze 183 zahájených úniků botů skončilo 56 na R1 a 71 na R2. Dalších 30 skončilo na horní hraně mimo potvrzený výjezd, 25 fragem soupeře a jeden vlastní smrtí. V 82 134 souvislých dvanáctisekundových oknech stejného života bota byla nejmenší úhlopříčka rozsahu poloh 8,86 m. Z 114 sběrů B1 boty v cyklických zápasech jich 87 přišlo během suchého intervalu po návratu vody na nulu.

**Rozhodnutí pro J.** Ponechat nové hodnocení startů a ochranu. Délku přílivu, poškození proudem, parametry střelby a polohy předmětů ponechat beze změny. Pro další test jsou prioritou S9 a přechod od krytu K4. Pro první seznámení doporučuji čtyři účastníky v týmech. Největší tlak po návratu lze vyzkoušet v plné aréně každý proti každému.

### Zápasy s běžnými limity

Čtyři účastníci, jeden řízený testovací klient a tři boti shodné úrovně, voda zapnutá. Ve volném souboji se hraje do 25, v týmech do 35 bodů, časový limit 10 minut. Čas je doba aktivního kola zaokrouhlená na sekundu.

| Obtížnost | Každý proti všem | Maximum | Týmy | Vlna / Žár |
|---|---:|---:|---:|---:|
| 1 | 6:38 | 25 | 10:00 | 19 / 15 |
| 2 | 8:54 | 25 | 10:00 | 25 / 28 |
| 3 | 7:01 | 25 | 10:00 | 25 / 32 |
| 4 | 4:31 | 25 | 6:31 | 25 / 35 |
| 5 | 4:09 | 25 | 7:13 | 31 / 35 |

Tabulka ukazuje vždy jeden zápas dané obtížnosti a režimu. Výsledek dokládá dohrání a počítání skóre. Rychlost, s jakou boti porazí opakující se testovací trasu, nepředpovídá obtížnost pro člověka.

### Co znamenají čísla pro arzenál

Na jeden stisk nebo opakování automatu připadá jeden potvrzený výstřel. Plošný výbuch nebo vějíř může zasáhnout víc hráčů, jeden kotouč může minout. Škoda sčítá skutečně odebraný život a brnění. Počítají se pouze úspěšné zásahy soupeře, včetně pozdějšího dopadu a pole. Zásluha za shození do proudu může dát bod bez smrtícího zásahu zbraní. Proto se poslední sloupec nemusí rovnat skóre. Vlastní odraz Pístem je v JSON zvlášť jako `boost`.

| Režim | Výstřelů | Zásahů soupeře | Odebráno | Vyřazení |
|---|---:|---:|---:|---:|
| Spona A | 73 918 | 26 995 | 353 013 | 2 969 |
| Spona B | 996 | 204 | 6 806 | 44 |
| Píst A | 1 017 | 480 | 21 378 | 220 |
| Píst B | 65 | 66 | 1 161 | 4 |
| Hřeben A | 298 | 300 | 15 056 | 143 |
| Hřeben B | 284 | 80 | 2 386 | 24 |
| Vřeteno A | 941 | 366 | 20 112 | 159 |
| Vřeteno B | 114 | 68 | 2 260 | 23 |

V těchto 28 desetiminutových zápasech připadlo na Sponu 3 013 z 3 586 vyřazení zbraní (84,02 %). V oddělené zrychlené sérii J s osmi boty to bylo 5 041 z 5 645 (89,30 %). Na začátku každého života je Spona jedinou zbraní a na další se čeká u společných stojanů. Vyhodnocení výběru zbraně komplikují i předem dané vstupy klienta. Před změnou poškození má smysl porovnat zápasy lidí a sledovat, co zvolí po získání další zbraně. Zkouška všech režimů včetně vlastního odrazu proběhla i samostatně.

## Ověření sestavy

Základ je [stabilizovaná I](Priliv-stabilita.md). První místní export do úplné cesty enginu obsahoval uvnitř EXE jméno místního profilu. Předávací kontrola jej odmítla. Oba další exporty vznikly v čistých lokálních klonech přes dočasné neutrální cesty. Herní kód a data připravená pro Windows po opravě srovnávacího testu mají revizi `9159b1ecff391bb4b92a454905fab422ba803415`. [Kontrola](../Tools/Test-Handoff.py) ověřila 14 potřebných položek hry v manifestu UFS, zdroje, obsah balíčku a nepřítomnost cest k uživateli. Při kontrole návodu jsem našel jednu zmínku o verzi I pro LAN. Oprava `3b4cabfbdf5fc53950224c89755ef55545a38c40` mění pouze přiložený `Jak-hrat.txt`. Obsah ostatních 58 souborů je stejný. Všech 59 souborů po rozbalení ZIPu souhlasilo bajt po bajtu s předanou složkou. SHA-256 ZIPu je `b89a3b948670ca64c8d3f9aa7d71961bc0de9a7deb0279985a2b2650377f53aa`.

Všechny zde popsané hry běžely s vypnutým zvukem. U vykreslovaných testů běžel skutečný Win64 mimo obrazovku. Síť používala jen tento počítač a adresu 127.0.0.1. Kontroly běžely v rozbalené sestavě. Po opravě textu proběhlo ještě jednou spuštění z nového archivu přes nabídku, zápas, návrat a připojení.

| Zkouška | Výsledek |
|---|---|
| Pohyb a ovládání | 1 033 kontrol bez chyby, běžný skok 5,60 m, vrchol 1,225 m, Píst 1,0833 s. Opakování při krocích 60/120/240 Hz. Ovládání včetně českých číslic, F1/H a numerického bloku bez chyby. |
| Suchá reference | 30 běhů, 9 752 kroků, 313 oprav, odchylka reprodukce 0 mm a odchylka po opravě 0 mm. |
| Úniky, kryt, výběhy | 1 515 případů úniku na pěti úrovních obtížnosti. V každém průchodu nabídky 121 kontrol včetně podlahy a průchodnosti kapsle v 28 bodech, míření přes K4, spojenců, vypršení ochrany a návratu přes hranici. |
| Voda | 152 361 kontrol včetně 1 800 výběrů startu. V jednom běhu tester nestihl přečíst značku o spuštění serveru, která po výpisu startů opustila posledních 64 kB. Pro samostatné kontroly nyní čte celý dokončený záznam a vyžaduje i čistý konec. Opakování prošlo. |
| Síť a příliv | 14 700 vzorků FFA s přerušením v kroku 3 477. Při zhoršeném spojení 15 207 vzorků, 505 ztracených paketů z 50 341, RTT 104,7 ms a pozdní příchody v krocích 597, 3 331, 3 692, 4 625 a 6 692. V obou řízených trasách naměřená p95 korekce na suchu i ve vodě 0 cm. |
| Arzenál | 35 scénářů, 16 obnovení stanovišť, ověřený přechod hranice pole. Dva vykreslení klienti s RTT 99,8–111,8 ms. Na každém 101 unikátních událostí. Malá přehlídka 49 snímků, 65 událostí, 17 výstřelů a 18 paprsků. |
| Classic s poruchami přenosu | Osm samostatných klientů, odmítnutí devátého, návrat, prodloužení a přenos zátěžového stavu 128 střel a 16 zón. Ve volném průběhu zkoušky současně nejvýš 46 střel. 873 ztrát z 87 338, 791 duplikátů, 1 223 zpožděných, průměrná RTT 107,3 ms. |
| Týmy s poruchami přenosu | Čtyři klienti a čtyři boti, plná aréna a opětovné připojení. 687 ztrát z 68 647, 621 duplikátů a 961 zpožděných, průměrná RTT 106,55 ms. Ve všech 317 porovnaných stavech souhlasilo skóre. Všech 36 startů na vlastní straně. Maximum u obou síťových testů 1 160 B z limitu 1 200 B. |
| Menu a obraz | Průchody s hostem a hostujícím klientem ve Full HD a 960 × 540 včetně opětovného vstupu. Ve skutečné hře zkontrolovány obrazovky návratu, ochrany, přestřelky a výsledků. U postav prošlo 191 424 kontrol kloubů a 37 širokoúhlých záběrů. |

| Příliv v obraze | Týmový průchod oběma výjezdy, tichá siréna s jedním impulsem, šetrný obraz. 14 700 vzorků bez přidaných poruch a 14 345 s nimi. Ve druhém případě RTT 105,4 ms a 474 ztrát z 47 419. U obou variant p95 opravy 0 cm v měřených úsecích a smrt proudem v kroku 5 146. |
| Analýza výsledků | 44 automatických kontrol v Pythonu. Ověřená skladba účastníků podle záznamu startů, pořadí použití a dopadu zbraně, hranice vyhodnocení a počty startů v diagramu. |

**Oprava testu přílivu.** Při prvním vykresleném průchodu měli oba klienti poslední platný vzorek 7 350. Jeden ukončil spojení ještě před zpracováním tohoto vzorku druhým. Server správně přešel do pauzy v následujícím kroku, druhý klient tak nestihl zapsat dokončení a test po 180 sekundách vypršel. Místní testovací přenos nyní pozdrží o 250 ms jen tři závěrečné kopie zprávy o odchodu od každého končícího účastníka. Hra i úmyslné přerušení uprostřed kola jsou beze změny. Test dále vyžaduje platný poslední krok u obou, čistý konec a shodu přijatých vzorků se serverem. Ověřeno opakováním v obou režimech s pauzou, pozdním připojením nebo simulovanými poruchami podle tabulky.

### Plynulost při vykreslování

[Záznam ze hry](Prijemka/Vykon-J.json) zachycuje celých 7 200 kroků, přechody hladiny a souběh 24 střel. Hostitel a sedm botů, každý proti každému, řízená trasa, Ryzen 9 9950X3D a RTX 5080, 1 920 × 1 080, Direct3D 11, 100 % rozlišení, limit 240 FPS, bez vertikální synchronizace, bez zvuku a bez záznamu stopy CPU. Při měření běžela jen jedna testovací hra s vykreslováním mimo obrazovku.

| Snímků | FPS | p95 | p99 | p99,9 | Nejhorší snímek | Nad 12,5 ms |
|---:|---:|---:|---:|---:|---:|---:|
| 28 795 | 239,99 | 4,471 ms | 4,597 ms | 4,848 ms | 5,670 ms | 0 |

Nejdelší interval nastal v kroku 1 389. V prvním srovnatelném cyklu stabilizované I to bylo ve stejném kroku 5,743 ms při 239,98 FPS. V jednom průchodu J nevidím návrat dřívějších záseků. Výsledek neověřuje plynulost se zvukem, odezvu obrazovky, slabší grafické karty ani jiné počítače.

## Opakování

Z kořene pracovního klonu. `$adresar` zvol prázdný, spouštěč zakládá podsložky s výhradním zápisem. Zkoušky výkonu spouštěj samostatně až po ostatních bězích.

```powershell
$bin = 'Windows\EternalArena\Binaries\Win64\EternalArena.exe'
$hra = Join-Path '..\Hratelne-0.7-J' $bin
$stara = Join-Path '..\Hratelne-0.7-I-Stabilita' $bin
$adresar = 'Generated\PorovnaniJ'
python -B -m unittest discover -s Tools
python -B Tools/Test-Balance.py $adresar --game $stara --batches I --jobs 2
python -B Tools/Test-Balance.py $adresar --game $hra --batches J rounds paired --jobs 2
python -B Tools/Test-Balance.py $adresar --report "$adresar\Vyvazeni" --batches I J rounds paired
pwsh -NoProfile -File Tools/Test-Priliv.ps1 -Game $hra
python -B Tools/Test-Dry.py $hra "$adresar\Sucho"
python -B Tools/Test-Escape.py $hra
python -B Tools/Test-Harbor.py '..\Hratelne-0.7-J\Windows\EternalArena.exe' --pair --small
python -B Tools/Test-Bots.py $hra --bots 7 --clients 1 --cycle --seconds 60 --render --dry
python -B Tools/Test-Bots.py $hra --bots 7 --clients 1 --cycle --seconds 60 --render --dry --teams --split
python -B Tools/Test-Bots.py $hra --bots 4 --clients 4 --teams --cycle --impaired --rejoin --seconds 75
python -B Tools/Test-Classic.py $hra --players 8 --impaired
python -B Tools/Test-Duel.py $hra --impaired --render --split
python -B Tools/Test-Tide.py $hra --checks
python -B Tools/Test-Tide.py $hra --impaired --late
python -B Tools/Test-Tide.py $hra --pause
python -B Tools/Test-Tide.py $hra --render --silent --quiet --teams
python -B Tools/Test-Tide.py $hra --render --silent --quiet --teams --impaired
python -B Tools/Test-Gear.py $hra --mode small
python -B Tools/Test-Crew.py $hra
python -B Tools/Test-Crew.py $hra --mode wide
python -B Tools/Test-Hitches.py $hra --fps 240 --trace off
```

[Vyhodnocení](../Tools/Test-Balance.py) čte výsledky [serverových běhů](../Tools/Test-Bots.py) stejným postupem jako [A](../Tools/Dry-Matches.py) a [C](../Tools/Tide-Matches.py). Přepínač `--dry` v těchto skriptech zapíná měření, `--cycle` zapíná vodu. V CSV označuje F volný souboj, T týmy, číslice počet účastníků, W cyklus a D sucho. V JSON jsou starty `pad` v pořadí S1–S14. Každá pětice udává počet hodnocených návratů, rychlých úmrtí, návratů na očích, rychlých úmrtí na očích a rychlých úmrtí před sebráním další zbraně. Přímá viditelnost znamená volnou přímku od očí protivníka k tělu či očím na začátku života bez ohledu na natočení. U střelby viz pořadí v poli `weapons`. Položky `pressure` popisují první výstřely, utrpěné zásahy a sběry v daném životě. `quick_trigger_54` a `quick_pickup_54` se mohou překrývat. Zápis `3b`, `3c` nebo `3d` rozlišuje opakování na úrovni 3. Opakování běžných zápasů dá jiná čísla. Semena určují rozstřel při výběru startu v izolovaných zkouškách.

**Před vydáním.** Pro porovnání navazuje [list pro hru s lidmi](Prijemka/README.md) z I. Vyplňovat kopii pro J, výsledky verzí držet odděleně. Uspořádat aspoň dva páry Sucho / Cyklus na velikost a režim se skutečnými lidmi včetně nováčků, vyměnit strany a hostitele, ověřit LAN na dvou strojích. U S4, S5, S9 a S14 sledovat pohled po návratu a průchod první zatáčkou. U každého krátkého života zapsat, jestli hráč vystřelil, zda poznal konec ochrany a jestli stihl zvolit cestu ke krytu. Při shodě času brát pořadí ze záznamu, pokud je k dispozici. Ověřit i opačný problém, zda lze doběhnout k soupeři pod ochranou příliš blízko. Stále chybí lidský test rozpoznání týmu a směru úniku do dvou sekund bez zvuku u čtyř z pěti nováčků, poslech, další sestavy PC a schválení demo verze.

**Pořadí práce pro demo s Přílivem.** Po vyvážení J počítáme s nabídkou a nastavením K, výtvarným a zvukovým dotažením L a kontrolou kompatibility M. Další mapy a režimy počkají. Tato sestava je lokální vývojový balíček pro testování.
