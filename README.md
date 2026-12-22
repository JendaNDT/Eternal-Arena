# Eternal Arena • Příliv 0.7 O

**Demo pro Windows x64** · [První spuštění](Tools/Play/0-START.txt) · [Hlášení chyb](Tools/Play/Hlaseni.txt) · [Distribuce a výsledky 0.7 O](Docs/Priliv-vydani.md)

Stiskem **F8** otevřeš Zpětnou vazbu v nabídce, při zakládání a připojování i během zápasu. Vyber téma, případně vypni technické údaje a zkopíruj podklad nebo si ho ulož jako TXT. Doplň vlastní popis. Hra nic sama neodesílá. [Formulář na GitHubu](https://github.com/JendaNDT/Eternal-Arena/issues/new) vyžaduje účet a odeslané hlášení je veřejné. Ve hře běží síťový zápas dál.

**První sestava Shipping** · [Obsah balíčku, tichá zkouška a výsledky](Docs/Priliv-demo.md)

Rozbal celý ZIP a ve složce **Windows** spusť **Overit-soubory.cmd**. Pak otevři **EternalArena.exe** a stiskni Enter pro týmovou hru se třemi boty. **Tise.cmd** otevře tutéž nabídku bez zvuku. **Zkouska-dema.cmd** projde za necelé dvě minuty trénink, týmový zápas s přílivem a Classic se sedmi boty. Běží bez zvuku a končí automaticky. Vše potřebné k hraní včetně návodu **Jak-hrat.txt** je v balíčku.

**Kompatibilita Windows** · [Profily, měření a ověření 0.7 M](Docs/Priliv-kompatibilita.md)

Otevři `Windows/EternalArena.exe` nebo použij `Tise.cmd`. Při potížích s obrazem pomůže `Bezpecny-obraz.cmd`. Pro porovnání DirectX 11 a 12 spusť jednotlivě `Kontrola-PC.cmd` a `Kontrola-DX12.cmd`. Obě kontroly běží bez zvuku. Po prohlídce zavři výsledek klávesou Esc. V nabídce **Nastavení → Obraz** vyber **Úsporný**, **Vyvážený** nebo **Plný** a klikni na **Použít**.

**Orientace, průběh zápasu a zvuk** · [Novinky a protokol 0.7 L](Docs/Priliv-signaly.md)

Z jímky tě vyvedou bíložluté šipky a velké nápisy **R1** a **R2**. Nájezdy **R3** a **R4** vedou na most. V **Prohlidka.cmd** jsou všechny čtyři trasy vidět mezi 12. a 33. sekundou. Výstraha před přílivem má vlastní hlasitost. Hru můžeš spustit i zcela potichu.

**Demo s jednou mapou** · [Nabídka, nastavení a kontroly](Docs/Priliv-nabidka.md)

Spusť **Windows\Tise.cmd** pro tichou hru nebo **Windows\EternalArena.exe** se zvukem. Stiskni **Enter** pro rychlý týmový zápas se třemi boty na úrovni 2 z 5. **F1** nebo **H** otevře přehled Jak hrát. Pod **Vlastní zápas** vybereš režim, boty, vodu a možnost založit LAN. **Trénink** zůstává suchý.

V **Nastavení** upravíš obraz, zvuk, citlivost, zorné pole, zaměřovač a osm herních kláves. Stiskni **Použít** pro uložení všech karet. Když změnu režimu obrazovky nepotvrdíš do 15 sekund, hra ji vrátí. Pro nouzový start v okně máš **Bezpecny-obraz.cmd**. Během zápasu otevři nabídku přes **Esc**. Síťová hra běží dál.

**Vyvážení pro demo s jedinou mapou** · [Návraty, střelba a výsledky](Docs/Priliv-vyvazeni.md) · [Riziko na mapě](Docs/Prijemka/Vyvazeni.svg) · [Měření](Docs/Prijemka/Vyvazeni.json)

Po návratu sleduj dva údaje pod časem zápasu. Máš nejvýš **0,9 sekundy a 6 metrů od startu**. První výstřel nebo úspěšný sběr ochranu ukončí dřív. Pokud před sebou vidíš soupeře, můžeš nejprve zaběhnout za roh. Server teď při výběru místa kontroluje také oba výběhy z každého startu.

**Druhá oprava plynulosti** · [Kratší záseky a dvě grafická rozhraní](Docs/Priliv-stabilita.md) · [Data](Docs/Prijemka/Stabilita.json)

**Oprava plynulosti** · [Příčiny záseků, měření a kontrola sestavy](Docs/Priliv-plynulost.md) · [Data](Docs/Prijemka/Plynulost.json)

**Kandidát k převzetí** · [Výsledky, výkon a opakování](Docs/Priliv-prevzeti.md) · [Knihovna dílů](Docs/Priliv-knihovna.md) · [Zkouška s hráči](Docs/Prijemka/README.md)

Kliknutím na kartu **Příliv** si zobrazíš průběh vody. Po 55 sekundách aktivního kola začíná pětisekundová výstraha. V jímce sleduj bíložluté šipky na rampy R1 a R2. Trojúhelník označuje Žár, kruh s bodem Vlnu.

Sestava je připravená na hraní a zkoušku v LAN. Zkoušky na různých počítačích a skutečnou LAN chceme provést s hráči přímo v demu.

**Postavy a animace** · [Přehlídka, řízení kostry a výsledky H](Docs/Priliv-postavy.md)

Spusť `Windows\Postavy.cmd` pro 36sekundovou tichou ukázku v aréně. Uvidíš obě týmové výstroje, červený oblek pro hru každý proti každému, pohyb po rampách, skoky, střelbu i návrat po zásahu. Esc ukázku ukončí.

Pro vlastní hru otevři `Windows\EternalArena.exe`, vyber **Vlastní zápas** a týmový souboj se třemi boty, nech zapnutý **Cyklus** a potvrď **Spustit zápas**. Vlna má kruh s bodem, Žár trojúhelník. Ledově bílé oblouky u postavy označují ochranu po návratu. Hra si zachovává zvuk. Pro hru zcela potichu otevři `Windows\Tise.cmd`. Použije parametr `-NoSound` pouze pro tento běh.

**Zbraně a předměty** · [Prohlídka, pravidla odezvy a zkoušky G](Docs/Priliv-zbrane.md)

Spusť `Windows\Zbrane.cmd`. Za 35 sekund si projdeš střelbu A i B u všech čtyř zbraní, vlastní odraz, souboj pod hladinou a sedm typů odměn. Esc prohlídku ukončí. Na konci se zkracuje čekání na velké brnění střihem na poslední sekundu. V zápase trvá obnova B1 celých 30 sekund.

Pro vlastní střelbu spusť `Windows\EternalArena.exe`, vyber **Vlastní zápas** a potvrď **Spustit zápas**. Když chceš klid, před spuštěním nastav nula botů. Začínáš se Sponou. Hledej oranžový Píst na W1 nebo W2, zelený Hřeben na W4 nebo dole na W5 a fialové Vřeteno na mostě W3. Zbraně volíš čísly 1–4, Q nebo kolečkem. Levé tlačítko můžeš držet, pravé funguje na stisk. Pod vodou přeškrtnutá vlna označuje dočasně uzavřený stojan.

**Poslechová trasa** · [Zvuk vody, výstrahy a měření](Docs/Priliv-poslech.md)

Spusť `Windows\Poslech.cmd`. Za 35 sekund uslyšíš hráče nad hlavou, střelbu za turbínou z obou stran, dvojtón před vzestupem, dopad do vody a výstup oběma výjezdy. Esc prohlídku ukončí. Pro nejčitelnější směr použij stereo a nech okno hry v popředí. Jde o předvedení zvuku v místní scéně bez připojení k zápasu.

V hlavní nabídce nebo během hry přes **Esc → Nastavení → Zvuk** nastav **Výstrahy** od ticha do 100 % a **Šetrný obraz**. Změny se ukládají na tomto PC. Ticho vypíná sirénu, poslední impuls a varovné praskání proudu. Střelba, potvrzené zásahy, prostředí a šipky zůstávají. Šetrný obraz nechá výstražná světla svítit trvale a omezí pohyb nabídky, záblesky a pohyb zbraně.

**Bílý proud** · [Celá elektrárna, výstroj, srovnání a testy](Docs/Priliv-elektrarna.md) · [Původní úsek 0.7 D](Docs/Priliv-bily-proud.md)

V balíčku spusť `Windows\Prohlidka.cmd`. Za 48 sekund uvidíš napouštění jímky, otáčející se lopatky, únik po rampě, prosklený velín, most, detail odvodnění a skaliska. Prohlídka běží v enginu a po skončení se zavře. Pro vlastní průchod a nové modely výstroje spusť hru podle návodu níže.

**Boti a příliv** · [Výsledky, vyvážení a opakování zkoušek](Docs/Priliv-unik.md) · [Mapa úniků](Docs/Unik/unik.svg) · [Voda 0.7 B](Docs/Priliv-cyklus.md) · [Suchá reference 0.7 A](Docs/Priliv-sucho.md) · [Plán dokončení](Docs/Priliv-dokonceni.md)

**Spusť `Windows\EternalArena.exe` a stiskni Enter.** Začne týmový zápas na Přílivu se třemi boty na obtížnosti 2 z 5. Hraješ ve dvojici proti dvojici. Pro volné prozkoumání zbraní ve **Vlastním zápase** nastav nula botů, pro devět skokových startů vyber **Trénink**. Pro hru bez týmů zvol **Každý proti všem**.

### Jak za dvě minuty vyzkoušet příliv

1. Spusť **Rychlou hru** nebo ve **Vlastním zápase** nech vpravo vybraný **Cyklus / 2 min**. Stačí výchozí tři boti. Odpočet před začátkem kola se do cyklu nepočítá. Při rozcvičení o samotě zůstává dno suché.
2. Najdi turbínu a sejdi do jímky. V čase **9:05** uslyšíš dvojtón. Uvidíš i odpočet a šipku k západní rampě R1 nebo východní R2. V **9:00** se začne zvedat voda. Běh po mokrém dně směřuje k 5 m/s. Nad 1,2 m od chodidel proud ubírá 10 zdraví za sekundu i přes brnění.
3. Uteč nahoru a z mostu sleduj hladinu. Při **8:50** dosáhne 3 m, v **8:10** začne klesat a v **8:00** se znovu otevře dno. Stejný cyklus se opakuje do konce kola. Běžný skok z hluboké vody nestačí. Píst může pomoci.
4. Pro srovnání zvol v nové hře **Sucho**. Nastavení hostitele platí pro oba režimy a převezmou ho všichni příchozí. Trénink a síťové spouštěče .cmd zůstávají suché.

**Kde uvidíš boty prchat**
Z ochozu u Vřetena se rozhlédni po dně kolem turbíny. Pro víc příležitostí můžeš ve volbě **Na tomto PC** nastavit sedm botů. Před sirénou si hlídají čas na cestu zpět, takže někdy vyklidí dno už předem. Při výstraze přeruší boj v jímce a vyjedou po R1 nebo R2. Zkus někoho shodit dolů tlakovou vlnou Pístu. Po odlivu mají znovu důvod běžet k B1 a pro další předměty.

## Hraní ve Windows

- **Nabídka** reaguje na myš i klávesnici. Nahoru, dolů nebo Tab vybírají řádek, vlevo a vpravo mění nastavení. Enter potvrzuje. Přes **O mapě** u Přílivu zjistíš, kam běžet pro první zbraň.
- **Týmový souboj** hrají Vlna (modrý kruh) a Žár (oranžový trojúhelník). Nahoře najdeš značku **TY** u svého týmu. Tab ukáže obě skóre a osobní výsledky. Střelba projde spoluhráčem, spojenci se navzájem nezraňují ani neodhazují. Za frag máš bod ty i tým, za vlastní smrt bez cizího přičinění jeden ztrácíte. Hraje se do 35 bodů nebo 10 minut. [Podrobná pravidla a testy 0.6](Docs/Tymy.md)
- **Každý proti všem** má limit 25 bodů nebo 10 minut. V obou režimech jsou k dispozici čtyři zbraně, osm způsobů střelby a 16 společných stanovišť. H nebo F1 otevře nápovědu.
- **Esc** nejprve zavře nápovědu. V rozehrané hře nabídne pokračování, nastavení, návrat do hlavní nabídky nebo ukončení hry. Síťový zápas běží dál, trénink se pozastaví. Když hostitel opustí zápas, relace končí všem.

### Připojení bez skriptů

1. Na každém PC spusť stejnou sestavu 0.7 O. Na prvním vyber **Vlastní zápas → Založit LAN**, režim, Sucho nebo Cyklus, 0–6 botů a obtížnost. Zkontroluj místní IPv4 a potvrď. V rozehraném zápase otevři **Esc** a předej spoluhráčům adresu a 12místný kód. Chcete-li začít společně bez rozběhnutého kola, založte hru bez botů.
2. Na dalším PC vyber **Připojit se → Domácí LAN**, zkontroluj vlastní IPv4 a zadej adresu hostitele a kód. Po výběru pole přepíšeš jeho hodnotu číslicemi. Delete vymaže pole. Backspace při zahájení přepisu smaže starou hodnotu, při zadávání odebere poslední číslici. Používej důvěryhodnou privátní síť se stejnými prvními třemi čísly IPv4 a průchozím UDP 28742. Přenos je nešifrovaný. Hra nemění firewall ani nastavení sítě.
3. Na jednom PC spusť první hru přes **Na tomto PC**. V druhém okně vyber **Připojit se → Na tomto PC**. Celkem je osm míst včetně botů. V oknech můžeš přepínat přes Alt + Tab.

### Volitelné spouštěče pro Classic každý proti všem

V sestavené složce **Windows** vyber jeden ze spouštěčů. Pro dva lidi na jednom PC spusť **Souboj.cmd**. Otevře dvě okna a samostatný místní server. Klikni do levého okna pro myš a klávesnici. Pravé umí současně číst první ovladač XInput. Bez ovladače přepínej okna přes Alt + Tab. Číslo hráče určí pořadí připojení. Server skončí šest sekund po odchodu posledního hráče, při výpadku klienta připočti pět sekund. Před novým spuštěním počkej na uvolnění portu.

| Spuštění | K čemu slouží |
|---|---|
| `Boti.cmd` | Jeden hráč a tři boti, běžná pravidla Classic |
| `Nastavit-boty.cmd` | 1, 2 nebo 4 okna, dále počet botů a společná obtížnost 1–5. Míst zbývá postupně 7, 6 nebo 4. |
| `Souboj.cmd` | Dva pohledy na jednom počítači, každý s limitem 60 FPS |
| `Ctyri.cmd` | Čtyři okna na jednom PC. Myš ovládá aktivní okno, XInput přísluší pravému hornímu. |
| `Host.cmd` a poté `Pripojit.cmd` | Místní server s jedním hráčem a samostatné přidání nebo návrat druhého |
| `LAN.cmd` | 2–8 počítačů v důvěryhodné domácí síti podle postupu níže |
| `EternalArena.exe` → Trénink nebo Play v editoru | Sólový trénink |

Spouštěče používají PowerShell 7 (`pwsh.exe`). Spouštěče Host, Souboj a Ctyri zachovávají hru bez botů. Pro ruční místní spuštění lze ve složce Windows otevřít Příkazový řádek a použít přímo hru.

```bat
start "" EternalArena.exe -DuelHost -nullrhi -NoSound -unattended -NoMessaging
start "" EternalArena.exe -DuelJoin -DuelSeat=1 -windowed -ResX=960 -ResY=540 -WinX=0 -WinY=80 -NoMessaging
start "" EternalArena.exe -DuelJoin -DuelSeat=2 -windowed -ResX=960 -ResY=540 -WinX=970 -WinY=80 -DuelPad -NoMessaging
```

Volby `-Bots=3 -BotLevel=3` na řádku s `-DuelHost` přidají tři boty. První klient může hrát rovnou, druhý se může připojit za běhu. Po odchodu posledního člověka se místní server vypne i s boty.

Pro týmovou hru ze samostatného serverového procesu doplň na řádek s `-DuelHost` ještě `-TeamPlay`. Klient přebírá pravidla ze serveru.

## Jak probíhá zápas

1. **Rozcvičení.** Před příchodem dalšího hráče můžeš běhat, sbírat a střílet. Skóre se zatím nepočítá. Připravenost potvrzuje hra po načtení.
2. **Odpočet 8 s.** Poslední 3 s stojí všichni na nových startech se stejnou výbavou. Pokud zůstane jediný hráč, odpočet se zruší.
3. **Zápas.** Za vyřazení získáš bod. Vlastní smrt stojí bod, ledaže tě v posledních 4 s zasáhl soupeř. Pak získá bod on. Klávesou **Tab** zobrazíš pořadí, body, fragy, úmrtí a odezvu. Nově příchozí mohou vstoupit do běžného kola.
4. **Shoda.** Při shodě na čele pokračují všichni. První samostatný lídr nebo vedoucí tým vítězí. Pokud shoda trvá i po dalších 90 s, všichni na čele vyhrávají společně.
5. **Výsledky.** Po 12 s se aréna vrátí do rozcvičení. Hráč připojený během prodloužení nebo výsledků nastoupí v dalším kole.

**Výpadek.** Při poklesu pod dva hráče se hra pozastaví až na 30 s. Po návratu zbývají 3 s do pokračování. Jinak se kolo uzavře bez vítěze. Běžící klient se pokusí obnovit spojení sám. V nabídce na jednom PC se vrať přes **Připojit se** ve stejném okně. LAN si místní identitu pamatuje i po zavření hry. U volitelných spouštěčů použij stejnou pozici, například `Pripojit.cmd` pro druhé okno. Pro ruční spuštění vyber stejné `-DuelSeat=1` až `-DuelSeat=8`. Po odchodu všech hráčů server skončí.

## První souboj

Všichni začínáte se **Sponou**, 100 zdraví a nulovým brněním. Ve hře každý proti všem poznáš soupeře podle červené siluety se světlým hledím. V týmovém souboji sleduj barvu a značku druhého týmu. Doběhni přes zářící stojan a novou zbraň vyber ručně. Stisk čísla chybějící zbraně napoví její polohu.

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
| Zavřít nápovědu, otevřít nabídku nebo ukončit hru ze spouštěče | Esc | Zavři okno |

Bedna M doplní munici do všech nesených zbraní. Brnění B pohltí polovinu poškození zaokrouhlenou dolů, dokud vystačí. Odraz Pístem stojí 8 zdraví a dvě nálože. Lékárny H1–H4 přidají až 25 zdraví. R ani čísla v souboji nepřemístí hráče. Zásah potvrzuje zvuk, křížek a číslo. Červený oblouk ukazuje směr příchozího poškození. Po smrti následuje nový život za dvě sekundy. Tyrkysová ochrana trvá nejvýše 0,9 s a skončí i výstřelem, sebráním předmětu nebo vzdálením o více než 6 m od startu. Uprostřed nahoře vidíš zbývající čas i rezervu k hranici. Elektrický proud působí dál. Pohyb, zbraně a tvar arény zůstaly stejné.

### Volitelný spouštěč LAN.cmd pro hru každý proti všem

1. Přenes celou složku Windows na všechny herní počítače. Na každém zjisti místní IPv4 aktivního adaptéru přes `ipconfig`. Spouštěč přijme soukromé adresy se stejnými prvními třemi čísly, například `192.168.1.20` a `192.168.1.21`.
2. Na prvním PC spusť **LAN.cmd**, vyber **1** a zadej svou místní adresu. Enter zachová hru bez botů. Můžeš také přidat 1–6 botů a zvolit obtížnost. Počítej s nejvýše osmi místy včetně botů a používej všude verzi 0.7 O. Otevře se hra. Ostatním sděl adresu a vygenerovaný dvanáctimístný kód. Okno s kódem pak můžeš zavřít klávesou Enter.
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
| Esc | Ukončení Play v editoru. V samostatné hře nejprve zavře otevřenou nápovědu, jinak se vrátíš do herní nabídky přes volbu Zpět. |

Po spuštění Play klikni do herního obrazu, pokud klávesnice ovládá editor. Na české klávesnici vybíráš starty **1–9 bez Shiftu** na klávesách `+ ě š č ř ž ý á í`. Na numerickém bloku zapni **Num Lock**. Horní české + tak zvolí start 1. K nastavení citlivosti použij + a − na numerickém bloku. Shift + F1 uvolní kurzor v editoru.

## Sestavení ze zdrojů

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
& "$ue\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$p" -nop4 -utf8output -unattended -platform=Win64 -clientconfig=Shipping -prereqs -build -cook -map=/Game/Maps/L_Priliv -stage -pak -iostore -archive "-archivedirectory=$out" -nocompileeditor -nosign "-AdditionalCookerOptions=-NoSound"
Copy-Item -Path .\Tools\Play\* -Destination "$out\Windows"
```

Pro předání si z čistého sestavení vytvoř ještě kontrolovaný balíček. Vol **novou** výstupní složku mimo archiv UAT. Zahrne kontrolní seznam pro `Overit-soubory.cmd`, ověří knihovnu DirectML a instalační soubory Visual C++ proti enginu a po rozbalení ZIPu znovu porovná obsah. Vyžaduje Python 3.11 nebo novější. Postup a meze najdeš v [protokolu O](Docs/Priliv-vydani.md).

```powershell
python -B Tools/Pack-Windows.py "$out\Windows" $ue "$out\Predani-O" --label Eternal-Arena-0.7-O-Demo-Windows
```

Pro herní regresní testy s interní diagnostikou vytvoř zvlášť sestavení `-clientconfig=Development` do jiné prázdné složky. Pro vydání Shipping používej `Tools/Test-Demo.py` podle [návodu k ověření](Docs/Priliv-vydani.md).

## Podklady a ověření

- [Týmy 0.6, nabídka a výsledky testů](Docs/Tymy.md)
- [Boti 0.5, navigace, rozhraní pohybu a výsledky testů](Docs/Boti.md)
- [Jak se mapa skládá a jak ji aktualizovat](Docs/Import.md)
- [Classic 0.4, protokol, opakování zkoušek a výsledky](Docs/Classic.md)
- [Plán dalších verzí a proměnlivých arén](Docs/Plan.md)
- [Arzenál, mapa předmětů a testy verze 0.3](Docs/Arsenal.md)
- [Původní síťová architektura a testy souboje 0.2](Docs/Duel.md)
- [Výsledky původního tréninku 0.1](Docs/Tests.md)
- [Geometrie, body a trasy](Design/Priliv.json) a [parametry pohybu](Design/Movement.json)
- [Pohyb](Source/EternalArena/Practice.cpp), [klávesy](Source/EternalArena/PracticeKeys.cpp), [výtvarná vrstva](Source/EternalArena/Station.cpp), [HUD a zvuk](Source/EternalArena/Instruments.cpp)

Geometrie je uložená v mapě. Pravidla vody čte hra z přibaleného souboru Design/Priliv.json. Pro běžné hraní ani první sestavení není třeba Python. Hra generuje vlastní geometrii a zvuky. Používá vestavěný plugin Procedural Mesh Component a písmo enginu. Žádné externí herní balíky.

### Rozsah verze

Hra podporuje až osm hráčů celkem včetně volitelných serverových botů a individuální trénink. Classic má schopnosti vypnuté. Další arény, vlajky a volitelný Enhanced patří do dalších verzí. Sestavuje se Příliv. Ostatní mapy ve složce Design jsou návrhy.
