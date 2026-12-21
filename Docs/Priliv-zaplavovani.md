# Příliv • návrh zaplavované jímky

[Plán po verzi 0.3](Plan.md) · [Geometrie mapy](../Design/Priliv.json) · [Arzenál a stojany 0.3](Arsenal.md) · [Druhá proměnlivá mapa: Odstředivka](Odstredivka.md)

Moře v pravidelném cyklu zaplavuje jímku. Geometrie ani kolize se nemění, přibývá jen vodorovná hladina, která zpomaluje a v hloubce zraňuje. Jde o návrh. Stávající data mapy, kód ani zkoušky se jím nemění.

![Odliv](Nahledy/Priliv-odliv.jpg)

![Příliv, hladina 3 m](Nahledy/Priliv-priliv.jpg)

Soubor [Priliv-3D.html](Nahledy/Priliv-3D.html) je otáčivý model postavený ze současného [Priliv.json](../Design/Priliv.json). Kryty jsou v něm průhledné, aby bylo vidět do jímky. Potřebuje připojení k internetu kvůli knihovně three.js. Hra ho nepoužívá.

## Cyklus

Jeden oběh trvá 120 s.

| Fáze | Délka | Hladina | Signál |
|---|---:|---:|---|
| Odliv | 55 s | 0 m | Studené světlo kolem jímky |
| Varování | 5 s | 0 m | Siréna, světla u dna blikají oranžově |
| Stoupání | 10 s | 0 → 3 m | Oranžové světlo, šum vody |
| Příliv | 40 s | 3 m | Oranžové světlo, hladina metr pod ochozem |
| Klesání | 10 s | 3 → 0 m | Návrat ke studenému světlu |

## Co voda dělá

| Hloubka u chodidel | Účinek |
|---|---|
| do 1,2 m | Běh 5 m/s místo 8 |
| nad 1,2 m | Běh 5 m/s a 10 zdraví za sekundu, brnění neplatí |

- V jímce stojí turbína, voda je proto pod proudem. Odtud poškození.
- Stojany pod hladinou zhasnou a nedají se sebrat. Jejich čas obnovy běží dál. Týká se W5 (Hřeben), B1 (+50 brnění), H4 a M3.
- Starty S13 a S14 se při stoupání, přílivu a klesání vyřadí z výběru.
- Střely, paprsky a výbuchy voda neovlivňuje.
- Odraz Pístem funguje i ze dna pod vodou. Je to nouzový únik za 8 zdraví a dvě nálože.
- Smrt ve vodě do 3 s od zásahu soupeře se počítá jako jeho vyřazení. Jinak platí pravidlo vlastní smrti.

## Proč to má bavit

- Jímka tvoří 29 % plochy mapy (36 × 32 m ze 72 × 56 m). Za přílivu se hra stáhne na ochoz a most, boje jsou hustší a Vřeteno na mostě získává na síle.
- Velké brnění B1 je dostupné jen za odlivu. O jímku se bojuje ve vlnách, a kdo si brnění vezme těsně před sirénou, nese výhodu přes celý příliv.
- Od sirény do nebezpečné hloubky zbývá 9 s. Ze středu jímky je to k dolní hraně rampy R1 i R2 přibližně 20 m. Stihnout se to dá, ale kdo se zdrží bojem, zůstane ve vodě.
- Přeběhnutí jímky napříč (32 m) trvá ve vodě 6,4 s a stojí až 64 zdraví. Zkratka tedy existuje, jen je drahá.
- Vlna Pístu shodí soupeře z ochozu do vody.

## Poznámky k implementaci

- Hladina je funkcí čísla serverového kroku. Do paketu nic nepřibývá.
- Zpomalení patří do společného pohybového výpočtu. Klient i server berou hladinu podle kroku, ve kterém se vstup simuluje, i při přepočtu nepotvrzených vstupů po opravě.
- Poškození vodou počítá jen server, po celých bodech v pravidelném intervalu.
- Kolize se nemění. Zásahy a kompenzace odezvy zůstávají beze změny.
- Výběr startu dostane další podmínku: start nesmí ležet pod hladinou ani pod hladinou, která nastane do dvou sekund.
- Trasy botů vedoucí jímkou (`inner`, `west`, `east`) dostanou značku „jen za odlivu".
- Navržený blok do dat mapy:

```json
"tide_cycle": {"dry_s": 55, "warn_s": 5, "rise_s": 10, "high_s": 40, "fall_s": 10,
               "level": 3, "deep": 1.2, "slow_speed": 5, "damage_per_s": 10, "credit_s": 3}
```

## Navržené zkoušky

| Scéna | Očekávání |
|---|---|
| Běh po dně při hladině 0,6 m | Rychlost 5 m/s, zdraví beze změny |
| Stání na dně při hladině 3 m po dobu 2 s | Ztráta 20 zdraví, brnění beze změny |
| Sebrání B1 při hladině 3 m | Stojan nevydá nic a nespotřebuje se |
| Návrat po smrti za přílivu, opakovaně | Nikdy S13 ani S14 |
| Změna fáze během běhu v jímce | Klient i server se shodnou na poloze, oprava v běžné toleranci |
| Shození vlnou do vody, smrt do 3 s | Bod pro střelce |
| Odraz Pístem ze dna při hladině 3 m | Dopad na ochoz, zdraví sníženo o 8 a o čas strávený v hloubce |

## K odladění hraním

- Rychlost 5 m/s a 10 zdraví za sekundu.
- Zda 40 s přílivu není příliš dlouho bez velkého brnění.
- Pravidlo o připsání bodu za shození do vody.
- Zda hladina 3 m nenechává ochoz příliš bezpečný. Vyšší hladina by zaplavila i dolní části ramp R1 a R2.
