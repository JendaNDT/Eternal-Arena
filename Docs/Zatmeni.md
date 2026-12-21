# Zatmění • návrh mapy se střídáním světla a tmy

[Plán po verzi 0.3](Plan.md) · [Data návrhu](../Design/Zatmeni.json) · [Arzenál a stojany 0.3](Arsenal.md) · Další proměnlivé mapy: [Odstředivka](Odstredivka.md), [Příliv](Priliv-zaplavovani.md)

Solární relé na oběžné dráze. Středem haly prochází soustředěný sluneční paprsek do kolektoru. Stanice pravidelně vlétá do stínu planety, paprsek zhasne a hala potemní. Kolize se nemění. Mění se zóna poškození uprostřed a to, na jakou vzdálenost je vidět. Jde o návrh. Žádný nástroj ani kód tato data zatím nečte.

![Den, celek](Nahledy/Zatmeni-den.jpg)

![Zatmění, pohled ze západního křídla](Nahledy/Zatmeni-tma.jpg)

Soubor [Zatmeni-3D.html](Nahledy/Zatmeni-3D.html) je otáčivý model. Potřebuje připojení k internetu kvůli knihovně three.js. Hra ho nepoužívá.

## Cyklus

Jeden oběh trvá 110 s.

| Fáze | Délka | Paprsek | Viditelnost | Signál |
|---|---:|---|---|---|
| Den | 70 s | Zraňuje | Přes celou halu | Ostré teplé světlo |
| Stmívání | 5 s | Zraňuje | Klesá | Hrana stínu přejede podlahu, varovný tón |
| Zatmění | 30 s | Vypnutý | 25 m | Tma, svítí jen hrany pater, stojany a hledí |
| Rozednění | 5 s | Nabíhá, plná síla až na konci | Roste | Hrana světla se vrací, tón stoupá |

## Co se mění

| | Den | Zatmění |
|---|---|---|
| Střed haly | Paprsek 6 × 6 m, 25 zdraví za sekundu, brnění neplatí | Volný průchod |
| Velké brnění B1 | Leží v paprsku. Proběhnutí pro něj stojí 19 až 30 zdraví | Zadarmo, ale potmě |
| Průhledy | Lávka vidí přes celou halu | Nejvýš 25 m |
| Silné zbraně | Vřeteno | Hřeben a Píst |

## Jak funguje tma

- Soupeř je vidět podle svítícího hledí, podle záblesků výstřelů a letících střel. Tělo za hranicí 25 m splyne s tmou.
- Stojany svítí vlastní barvou. Hrany pater a ramp značí nouzové pásky.
- Kdo střílí, prozradí se. Kdo jde bez střelby, je na dálku skoro neviditelný.
- Boti za tmy vidí na 25 m a slyší výstřely.
- Tma je věc vykreslování na klientovi. Server ani zásahy se kvůli ní nemění. Na LAN mezi kamarády to stačí, proti zvýšení jasu monitoru to chráněné není.

## Rozvržení

Půdorys 72 × 48 m, strop 16 m. Souřadnice v metrech od severozápadního rohu na východ a na jih.

| Část | Rozsah (x / y) | Výška | Poznámka |
|---|---|---:|---|
| Podlaha kolektoru | 14 až 58 / 0 až 40 | 0 | Hřeben, munice u paprsku |
| Paprsek | 33 až 39 / 21 až 27 | celá výška | Zóna poškození, ne kolize |
| Kryty C1 až C4 | čtyři bloky 4 × 4 m kolem paprsku | 3 | Nedá se na ně vyskočit, jen odrazem Pístem |
| Západní a východní křídlo | 0 až 14 a 58 až 72 / 8 až 48 | 4 | Písty, zdraví |
| Jižní ochoz | 14 až 58 / 40 až 48 | 4 | Hřeben, munice. Spojuje křídla |
| Věže | severní rohy, 14 × 8 m | 8 | Brnění 25 |
| Lávka | 14 až 58 / 2 až 6 | 8 | Vřeteno uprostřed. Bez krytu |
| Rampy 0 → 4 | ze středu na obě křídla a na jižní ochoz | | 8 × 6 m |
| Rampy 4 → 8 | z křídel na věže | | 8 × 6 m |

### Předměty

| Stojan | Pozice (x / y / z) | Obsah |
|---|---|---|
| W1, W2 | 7 / 30 / 4 · 65 / 30 / 4 | Píst |
| W3 | 36 / 4 / 8 | Vřeteno |
| W4, W5 | 36 / 12 / 0 · 36 / 44 / 4 | Hřeben |
| B1 | 36 / 24 / 0 | +50 brnění, uprostřed paprsku |
| B2, B3 | 7 / 4 / 8 · 65 / 4 / 8 | +25 brnění |
| H1, H2 | 20 / 6 / 0 · 52 / 6 / 0 | +25 zdraví |
| H3, H4 | 7 / 42 / 4 · 65 / 42 / 4 | +25 zdraví |
| M1, M2 | 20 / 44 / 4 · 52 / 44 / 4 | Munice |
| M3, M4 | 27 / 24 / 0 · 45 / 24 / 0 | Munice |

Časy obnovy a obsah stojanů se přebírají z [arzenálu 0.3](Arsenal.md). Rozmístění je první odhad.

## Proč to má bavit

- Ve dne je střed zavřený a hraje se na dálku kolem něj. Lávka s Vřetenem vidí přes celou halu, ale nemá kryt.
- Za tmy se střed otevře a hráči se sbíhají pro brnění do místa, kde na sebe nevidí.
- Paprsek je ve dne drahá zkratka. Proběhnutí 6 m trvá 0,75 s a stojí 19 zdraví.
- Vlna Pístu umí soupeře do paprsku zatlačit. Smrt v paprsku do 3 s od zásahu se počítá střelci.
- Kdo stojí ve středu při rozednění, má 5 s na útěk, než paprsek naběhne naplno.

## Poznámky k implementaci

- Fáze je funkcí čísla serverového kroku. Do paketu nic nepřibývá.
- Paprsek je zóna poškození počítaná serverem, obdobně jako zóna šipky Vřetena. Pohyb neovlivňuje, takže předpověď pohybu zůstává beze změny.
- Stojan B1 funguje stále. Ve dne ho jen obklopuje zóna.
- Výběr startu nepotřebuje změnu, žádný start neleží v paprsku.
- Viditelnost je mlha a osvětlení na klientovi. Hledí, střely, záblesky a stojany se vykreslují bez mlhy.
- Generátor mapy potřebuje stejné zobecnění jako pro Odstředivku: plošiny s vlastní výškou, desky a rampy.

## Navržené zkoušky

| Scéna | Očekávání |
|---|---|
| Stání v paprsku ve dne po dobu 2 s | Ztráta 50 zdraví, brnění beze změny |
| Průběh paprskem rychlostí 8 m/s | Ztráta 18 až 19 zdraví |
| Stání ve středu za zatmění | Zdraví beze změny |
| Sebrání B1 ve dne | +50 brnění a ztráta zdraví podle času v zóně |
| Stání ve středu přes rozednění | Poškození začíná až s koncem fáze |
| Zatlačení vlnou do paprsku, smrt do 3 s | Bod pro střelce |
| Vykreslený snímek za zatmění | Soupeř ve 40 m je vidět jen jako hledí |

## K odladění hraním

- Dosah viditelnosti 25 m.
- Síla paprsku 25 zdraví za sekundu.
- Zda 30 s tmy stačí na boj o střed a zda není příliš dlouhá pro hráče, kterým tma nesedí.
- Zda lávka ve dne nedává příliš silný přehled.
