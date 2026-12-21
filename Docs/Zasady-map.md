# Zásady návrhu map

[Plán po verzi 0.3](Plan.md) · [Parametry pohybu](../Design/Movement.json) · Mapy navržené podle těchto zásad: [Souostroví](Souostrovi.md), [Poplach](Poplach.md), [Brána](Brana.md)

Kontrolní seznam pro každou novou mapu. Shrnuje zásady z rešerše o návrhu arén ve stylu Quake III Arena a Unreal Tournament a přepočítává je na pohyb této hry. Rešerše vychází z velké části z komunitních zdrojů a její tvrzení nebyla ověřena. Proto se odtud berou zásady, ne cizí čísla.

## Míry z pohybu této hry

Mapa se staví na míru pohybu. Hodnoty plynou z [Movement.json](../Design/Movement.json) a [arzenálu](Arsenal.md).

| Co | Hodnota | Použití |
|---|---:|---|
| Výška skoku | 1,23 m | Schod do 1 m se dá vyskočit, kryt od 2 m ne |
| Skok při 8 m/s | 5,6 m | Mezera do 4 m pro každého |
| Skok při 12 m/s | 8,4 m | Mezera 6 až 7 m jako dovednostní zkratka, nad 8,4 m nepřekonatelná |
| Odraz Pístem | 5,3 m vzhůru, asi 13 m do dálky | Placená zkratka za 8 zdraví a dvě nálože |
| Přímý zásah Vřetena | 80 m | Výhled delší než polovina haly potřebuje přerušit |
| Rampa | 8 m na 4 m výšky | Jedno patro |

## Oběh

- Základ jsou dvě smyčky se společným uzlem. Jediná smyčka se při víc hráčích snadno sevře z obou stran.
- Každé významné místo má dva, lépe tři východy. Slepá ulička smí být jen vědomá past s odměnou.
- Každá větev smyčky má lákadlo: zbraň, brnění nebo výhled. Větev bez lákadla se přestane používat.
- Dekorace nesmí vyčnívat do cesty. Hráč často couvá a o výstupek se zastaví.

## Tři patra

V jedné oblasti mapy právě tři výšky. Čtvrtá už nepřidává hru, jen ztěžuje orientaci.

| Patro | Role |
|---|---|
| Horní | Přehled a dlouhé výhledy. Musí mít druhý vstup zezadu a být bez krytu |
| Střední | Hlavní oběh. Přerušované výhledy, pravoúhlé rohy pro únik z palby |
| Spodní | Nejcennější předmět v riskantním místě. Ven vedou pomalé nebo viditelné cesty |

Dolů se dá seskočit hned a nevratně, nahoru to stojí čas. Tuhle nesouměrnost je dobré zachovat.

## Výhledy a kryt

- Čím lepší výhled, tím vyšší cena: žádný kryt, známý přístup zezadu, viditelnost z více míst.
- Méně krytu bývá víc. Hodně vysokých překážek skrývá pohyb a podporuje vyčkávání.
- Vyplácí-li se někde stát, lékem je další vstup nebo méně krytu, ne dekorace.

## Předměty

- Hlavní předměty patří na opačné strany mapy, ne podél jedné trasy a ne všechny do středu.
- Okolí cenného předmětu má trestat chamtivost: úzká lávka, jáma, zóna poškození.
- Hlavní předměty nemají mít stejnou ani soudělnou dobu obnovy. Jinak je vedoucí hráč obíhá ve stálém rytmu. Totéž platí pro dobu obnovy proti délce cyklu mapy.

## Starty

- Z místa startu nevede přímý výhled na jiný start ani na horní patro.
- Start má do 3 až 5 s běhu zbraň nebo únikovou cestu.
- Pro zápas dvou hráčů jsou v datech vyznačené dva výchozí starty se stejně dobrým přístupem k výbavě.

## Zvláštní prvek mapy

Každá mapa má jeden zapamatovatelný prvek. Musí splnit čtyři podmínky.

1. **Protihra.** Pozorný hráč má vždy možnost reagovat. Past bez úniku se změní v místo, kam nikdo nechodí.
2. **Ohlášení.** Změnu předchází zvuk i světlo s dostatečným předstihem.
3. **Vazba na výbavu nebo prostor.** Prvek, který nepřináší výhodu k vítězství, hráči ignorují.
4. **Každý stav je plnohodnotná aréna.** Proměna nesmí odebrat patro ani oběh bez náhrady.

Orientační body musí přežít každou proměnu. Hráč má z každého místa vědět, kde je, kam chce a jak se tam dostane.

## Technická pravidla

- Stav mapy je funkcí čísla serverového kroku. Spouští-li změnu hráč, posílá se jen čas spuštění.
- Klient i server berou stav podle kroku, ve kterém se vstup simuluje.
- Nejdřív zóny a změny pohybu, které nehýbou kolizemi. Pohyblivé kolize mají [vlastní pravidla](Pohyblive-kolize.md).
- Žádný stojan ani start neleží v kvádru v žádném stavu mapy. Hodí se na to test nad daty.

## Postup

1. Jedna věta: zážitek, režim, počet hráčů, zvláštní prvek.
2. Zvláštní prvek nejdřív samostatně v malé zkušební místnosti se zkouškami.
3. Náčrt smyček, pater a předmětů.
4. Hrubá stavba z kvádrů na mřížce. Klidně dvě odlišné varianty.
5. Hraní a měření. Teprve potom kolize, světla a grafika.
