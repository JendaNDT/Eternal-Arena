# Pohyblivé kolize • společná pravidla pro Reaktor, Překladiště a Propust

[Plán po verzi 0.3](Plan.md) · Mapy: [Reaktor](Reaktor.md), [Překladiště](Prekladiste.md), [Propust](Propust.md)

Tři navržené mapy mění geometrii, do které se naráží a kterou se kryje střelba. To je větší zásah do simulace než tíže, hladina nebo světlo. Tento dokument navrhuje jedno pravidlo pro všechny tři, aby se řešilo jen jednou. Jde o návrh k diskusi.

## Zásada: stavy, ne plynulý pohyb

- Mapa má dva nebo tři stavy. Každý pohyblivý díl má pro každý stav jeden pevný kvádr.
- Kolize se přepne celá v jednom serverovém kroku. Mezi stavy neexistuje pro simulaci žádná mezipoloha.
- Stav je funkcí čísla serverového kroku. Do paketu nic nepřibývá.
- Přejezd dílu je jen obraz. Trvá 2 s a končí přesně v kroku přepnutí. Po celou dobu přejezdu platí pro simulaci ještě stará poloha.
- Varování začíná 5 s před přepnutím: zvuk a světelný obrys budoucí polohy na podlaze.

Díky tomu zůstává pohybový výpočet i střelba u testů proti neměnné geometrii. Jen se pro každý krok vybere správná sada kvádrů.

## Co je potřeba v simulaci

| Oblast | Změna |
|---|---|
| Pohyb | Kolizní dotaz dostane číslo kroku a použije sadu kvádrů jeho stavu. Klient při přepočtu nepotvrzených vstupů bere stav jejich kroků |
| Okamžitý zásah | Kryt se posuzuje vůči stavu mapy v kompenzovaném čase, ne v aktuálním |
| Střely a výbuchy | Používají aktuální stav. Střela, která se v kroku přepnutí ocitne uvnitř kvádru, zaniká |
| Stojany a starty | Nesmí ležet v půdorysu žádného dílu v žádném stavu. Data návrhů to splňují a hodí se na to test |
| Boti | Graf tras pro každý stav zvlášť. Před přepnutím bot opouští budoucí půdorysy |

## Hráč v místě nového kvádru

V kroku přepnutí server zkontroluje kapsle všech hráčů proti novým kvádrům.

1. Překryv s volným místem do 1,5 m: hráč je odsunut nejkratší vodorovnou cestou ven a jeho rychlost se vynuluje.
2. Bez volného místa do 1,5 m: hráč je vyřazen. Do 3 s od zásahu soupeře se bod počítá střelci, jinak platí pravidlo vlastní smrti.
3. Hráč stojící na dílu, který odjíždí, zůstane ve vzduchu a spadne. Vézt se nedá.

Klient dostane odsun jako běžnou opravu polohy.

## Navržené zkoušky

| Scéna | Očekávání |
|---|---|
| Běh proti dílu těsně před přepnutím a po něm | Klient i server se shodnou, oprava v běžné toleranci |
| Hráč v budoucím půdorysu u okraje | Odsun ven, zdraví beze změny |
| Hráč uprostřed budoucího půdorysu širokého dílu | Vyřazení podle pravidla 2 |
| Okamžitý zásah na cíl, který byl před přepnutím za dílem | Při kompenzaci do času před přepnutím zásah neprojde |
| Střela letící místem, kam díl přijede | Zánik v kroku přepnutí |
| Všechny stojany a starty proti všem stavům | Žádný neleží v kvádru |

## Doporučené pořadí

Nejdřív [Reaktor](Reaktor.md): čtyři díly, dva stavy, díly jen mizí a vracejí se na stejné místo. Potom [Propust](Propust.md): dva díly, dva stavy, ale mód s vlajkami. Nakonec [Překladiště](Prekladiste.md): šest dílů, tři stavy a díly, po kterých se chodí.
